#include "net/enet_transport.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstring>
#include <stdexcept>

#include <arpa/inet.h>
#include <enet/enet.h>
#include <spdlog/spdlog.h>

namespace ef::net {

namespace {
std::string format_ip(const ENetAddress& a) {
  std::array<char, 64> buf{};
  if (enet_address_get_host_ip(&a, buf.data(), buf.size()) != 0) return "unknown";
  return buf.data();
}
std::string format_address(const ENetAddress& a) { return format_ip(a) + ":" + std::to_string(a.port); }

std::uint64_t session_key(const ENetAddress& a) { return (static_cast<std::uint64_t>(a.host) << 16) | a.port; }

double now_seconds() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// True if ENet would read this datagram as a connect (a CONNECT command to no peer yet): ENet takes the
// first command of a datagram for an unknown peer only if it is a CONNECT.
// Where a datagram's CONNECT command starts, or 0 if the datagram is not a connect (peer ID 0xFFF, no
// compression, a CONNECT first).
std::size_t connect_command_at(const std::uint8_t* d, std::size_t n, bool checksum) {
  if (n < 2) return 0;
  const unsigned raw = (static_cast<unsigned>(d[0]) << 8) | d[1];
  if ((raw & ENET_PROTOCOL_HEADER_FLAG_COMPRESSED) != 0) return 0;  // no compressor here: ENet drops it
  const unsigned peer = raw & ~static_cast<unsigned>(ENET_PROTOCOL_HEADER_FLAG_MASK | ENET_PROTOCOL_HEADER_SESSION_MASK);
  if (peer != ENET_PROTOCOL_MAXIMUM_PEER_ID) return 0;
  std::size_t at = (raw & ENET_PROTOCOL_HEADER_FLAG_SENT_TIME) != 0 ? 4 : 2;
  if (checksum) at += 4;
  return n > at && (d[at] & ENET_PROTOCOL_COMMAND_MASK) == ENET_PROTOCOL_COMMAND_CONNECT ? at : 0;
}

// ENet's intercept hook has no user pointer: the transport being polled on this thread is the one it serves.
thread_local EnetTransport* t_polling = nullptr;
}  // namespace

EnetTransport::EnetTransport(const EnetConfig& cfg)
    : channels_(cfg.channels),
      max_recv_(cfg.max_packet_size),
      sessions_(cfg.proxy_session_seconds, 65536, cfg.proxy_restart_grace ? now_seconds() : -1e18),
      max_per_ip_(cfg.max_connections_per_ip) {
  if (enet_initialize() != 0) throw std::runtime_error("enet_initialize failed");
  ENetAddress addr{};
  if (enet_address_set_host_ip(&addr, cfg.bind_address.c_str()) != 0) {
    enet_deinitialize();
    throw std::runtime_error("invalid bind address: " + cfg.bind_address);
  }
  addr.port = cfg.port;
  host_ = enet_host_create(&addr, cfg.max_peers, cfg.channels, 0, 0);
  if (host_ == nullptr) {
    enet_deinitialize();
    throw std::runtime_error("cannot bind UDP " + cfg.bind_address + ":" + std::to_string(cfg.port));
  }
  host_->maximumPacketSize = std::max(cfg.max_packet_size, cfg.max_send_size);
  host_->maximumWaitingData = static_cast<std::size_t>(cfg.max_packet_size) * 64u;
  host_->duplicatePeers = cfg.max_connections_per_ip;
  for (const std::string& ip : cfg.trusted_proxies) {
    in_addr a{};
    if (::inet_pton(AF_INET, ip.c_str(), &a) == 1) trusted_.insert(a.s_addr);
    else spdlog::warn("trusted proxy {} is not an IPv4 address: the game's UDP traffic cannot come through it", ip);
  }
  if (!trusted_.empty()) {
    // Every player behind a relay shares its address: ENet's own per-address limit would count them all as
    // one. It is kept for direct players on each connect datagram instead (on_raw_datagram).
    host_->duplicatePeers = cfg.max_peers;
    host_->intercept = &EnetTransport::intercept;
  }
}

int EnetTransport::intercept(_ENetHost* /*host*/, _ENetEvent* /*event*/) {
  return t_polling != nullptr ? t_polling->on_raw_datagram() : 0;
}

int EnetTransport::on_raw_datagram() {
  const ENetAddress& from = host_->receivedAddress;
  if (trusted_.contains(from.host)) {
    const auto r = sessions_.on_datagram(session_key(from), std::span<const std::uint8_t>(host_->receivedData, host_->receivedDataLength),
                                         now_seconds());
    if (r.verdict == ProxySessions::Verdict::Drop) return 1;  // consumed: ENet never sees it
    host_->receivedData += r.strip;
    host_->receivedDataLength -= r.strip;
  }
  const std::size_t at = connect_command_at(host_->receivedData, host_->receivedDataLength, host_->checksum != nullptr);
  if (at == 0) return 0;
  const double now = now_seconds();
  if (trusted_.contains(from.host)) {
    // A relay's players are limited per address by the relay itself (nginx's limit_conn): a UDP header can be
    // forged (by a player whose session's first datagram never arrives), so it is not counted on here. But
    // one relay session is one player's socket, and a client makes one connection per socket: a second
    // connect on a session while its first connection is still held is refused, or one player could fill
    // every peer slot from one socket with connects of their own. ENet's resends of the same connect (the
    // same connect ID) are let through; ENet itself ignores them. (After a stall, the relay may reopen a
    // port whose old peer is still held: the new player's connect waits, resent by ENet, until that peer,
    // whose pings now go unanswered, times out. Two peers never share one relay session.)
    enet_uint32 id = 0;
    if (host_->receivedDataLength >= at + sizeof(ENetProtocolConnect))
      std::memcpy(&id, host_->receivedData + at + offsetof(ENetProtocolConnect, connectID), sizeof(id));
    const ENetPeer* held = nullptr;
    for (std::size_t i = 0; i < host_->peerCount; ++i) {
      const ENetPeer& p = host_->peers[i];
      if (p.state == ENET_PEER_STATE_DISCONNECTED || p.address.host != from.host || p.address.port != from.port) continue;
      if (p.connectID == id) return 0;
      held = &p;
    }
    if (held == nullptr) return 0;
    if (should_log_refusal(from.host, from.port, now))
      spdlog::warn("refusing a second connection on one relay session ({}): one is held there already", peer_address(held));
    return 1;
  }
  // A direct player's address is its own: ENet's limit, lifted for the relays' sake, is applied to it here,
  // to the connect itself, before ENet gives it a peer slot (half-open connections count, as in ENet).
  const std::uint32_t held = connections_from(from.host);
  if (held < max_per_ip_) return 0;
  if (should_log_refusal(from.host, 0, now)) spdlog::warn("refusing a connection from {}: {} from that address already", format_ip(from), held);
  return 1;
}

bool EnetTransport::should_log_refusal(std::uint32_t host, std::uint16_t port, double now) {
  // ENet resends a refused connect: the same source logs once per 10 s. And whatever the sources (a flood
  // alternating between them, say), at most one warning a second reaches the log from the game loop.
  const bool same = host == last_refused_ && port == last_refused_port_;
  if (now - last_refused_at_ < (same ? 10.0 : 1.0)) return false;
  last_refused_ = host;
  last_refused_port_ = port;
  last_refused_at_ = now;
  return true;
}

std::uint32_t EnetTransport::connections_from(std::uint32_t host) const {
  std::uint32_t n = 0;
  for (std::size_t i = 0; i < host_->peerCount; ++i) {
    const ENetPeer& p = host_->peers[i];
    if (p.state != ENET_PEER_STATE_DISCONNECTED && p.address.host == host) ++n;
  }
  return n;
}

std::string EnetTransport::peer_address(const _ENetPeer* peer) const {
  const ENetAddress& a = peer->address;
  if (trusted_.contains(a.host)) {
    if (std::string addr = sessions_.client_address(session_key(a)); !addr.empty()) return addr;
    return format_address(a) + " (relay; player address unknown)";  // the session's first datagram was lost
  }
  return format_address(a);
}

EnetTransport::~EnetTransport() {
  if (host_) {
    for (auto& [id, peer] : peers_) enet_peer_reset(peer);
    enet_host_destroy(host_);
  }
  enet_deinitialize();
}

void EnetTransport::send(PeerId peer, std::uint8_t channel, std::span<const std::uint8_t> data, bool reliable) {
  auto it = peers_.find(peer);
  if (it == peers_.end() || channel >= channels_ || closing_.contains(peer)) return;
  const enet_uint32 flags = reliable ? ENET_PACKET_FLAG_RELIABLE : ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT;
  ENetPacket* pkt = enet_packet_create(data.data(), data.size(), flags);
  if (pkt != nullptr && enet_peer_send(it->second, channel, pkt) == 0) return;
  if (pkt != nullptr) enet_packet_destroy(pkt);
  // A lost reliable packet leaves the client out of step (and, once sealed, off its counter),
  // so the connection cannot go on.
  if (reliable) {
    spdlog::warn("peer {}: ENet refused a reliable packet of {} bytes; closing the connection", peer, data.size());
    disconnect_later(peer);
  }
}

void EnetTransport::disconnect_later(PeerId peer) {
  auto it = peers_.find(peer);
  if (it == peers_.end()) return;
  // Phase 68 (audit M3): ENet holds the peer until what was sent to it is acknowledged (a client that acknowledges
  // nothing: until it times out). Meanwhile nothing it sends is listened to any more.
  closing_.insert(peer);
  enet_peer_disconnect_later(it->second, 0);
}

void EnetTransport::enable_encryption(PeerId peer, const std::array<std::uint8_t, 32>& /*session_key*/) {
  spdlog::critical("peer {}: encryption was asked of the raw ENet transport; wrap it in SecureTransport", peer);
  disconnect_later(peer);
}

bool EnetTransport::dispatch(void* raw, TransportHandler& handler) {
  auto& ev = *static_cast<ENetEvent*>(raw);
  switch (ev.type) {
    case ENET_EVENT_TYPE_CONNECT: {
      const std::string address = peer_address(ev.peer);
      const PeerId id = next_id_++;
      if (next_id_ == 0) next_id_ = 1;
      enet_peer_timeout(ev.peer, 0, 5000, 15000);
      peers_[id] = ev.peer;
      ids_[ev.peer] = id;
      handler.on_connect(id, address);
      return true;
    }
    case ENET_EVENT_TYPE_DISCONNECT: {
      auto it = ids_.find(ev.peer);
      if (it == ids_.end()) return true;
      const PeerId id = it->second;
      ids_.erase(it);
      peers_.erase(id);
      closing_.erase(id);
      handler.on_disconnect(id);
      return true;
    }
    case ENET_EVENT_TYPE_RECEIVE: {
      auto it = ids_.find(ev.peer);
      if (it != ids_.end() && !closing_.contains(it->second)) {
        if (ev.packet->dataLength > max_recv_) {  // no client sends this much: drop it and the connection
          spdlog::warn("peer {}: incoming packet of {} bytes is over the limit; closing the connection", it->second,
                       ev.packet->dataLength);
          disconnect_later(it->second);
        } else {
          handler.on_packet(it->second, ev.channelID, std::span<const std::uint8_t>(ev.packet->data, ev.packet->dataLength));
        }
      }
      enet_packet_destroy(ev.packet);
      return true;
    }
    case ENET_EVENT_TYPE_NONE:
      return false;
  }
  return false;
}

void EnetTransport::poll(std::uint32_t timeout_ms, TransportHandler& handler) {
  struct Polling {  // the intercept hook serves this transport while it polls
    explicit Polling(EnetTransport* t) : prev(t_polling) { t_polling = t; }
    ~Polling() { t_polling = prev; }
    Polling(const Polling&) = delete;
    Polling& operator=(const Polling&) = delete;
    EnetTransport* prev;
  } polling(this);
  if (!trusted_.empty()) {
    const double now = now_seconds();
    // The relay's session timeout counts the server's traffic to the player too: while ENet holds a peer
    // it keeps sending to it (pings at least), so its relay session is alive.
    // Once a second is plenty: the session timeout is at least 5 s over the relay's.
    if (now >= next_touch_) {
      next_touch_ = now + 1.0;
      for (std::size_t i = 0; i < host_->peerCount; ++i) {
        const ENetPeer& p = host_->peers[i];
        if (p.state != ENET_PEER_STATE_DISCONNECTED && trusted_.contains(p.address.host)) sessions_.touch(session_key(p.address), now);
      }
    }
    if (now >= next_expire_) {
      sessions_.expire(now);
      next_expire_ = now + 5.0;
    }
  }
  ENetEvent ev{};
  int rc = enet_host_service(host_, &ev, timeout_ms);
  // Bound the drain so a flood can't starve the tick; leftovers are handled next poll.
  for (int n = 0; rc > 0 && n < 4096; ++n) {
    dispatch(&ev, handler);
    rc = enet_host_service(host_, &ev, 0);
  }
  if (rc > 0) dispatch(&ev, handler);
  if (rc < 0) spdlog::warn("enet_host_service reported a socket error");
  harvest_counters();
}

std::uint16_t EnetTransport::port() const { return host_->address.port; }

void EnetTransport::flush() {
  enet_host_flush(host_);
  harvest_counters();
}

void EnetTransport::harvest_counters() {
  bytes_sent_ += host_->totalSentData;
  bytes_received_ += host_->totalReceivedData;
  host_->totalSentData = 0;
  host_->totalReceivedData = 0;
}

}  // namespace ef::net
