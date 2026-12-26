#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "net/proxy_protocol.hpp"
#include "net/transport.hpp"

struct _ENetHost;  // NOLINT(bugprone-reserved-identifier): ENet's own type names
struct _ENetPeer;  // NOLINT(bugprone-reserved-identifier)
struct _ENetEvent;  // NOLINT(bugprone-reserved-identifier)

namespace ef::net {

struct EnetConfig {
  std::string bind_address = "0.0.0.0";
  std::uint16_t port = 7777;
  std::uint32_t max_peers = 256;
  std::uint32_t max_packet_size = 4096;  // the largest packet a client may send (the game server checks it too)
  // Phase 18: the largest packet the server sends. ENet applies one limit to both directions, so it is
  // raised to this: a full spellbook, inventory or guild roster is well over 4 KiB. As a result ENet reassembles an
  // incoming packet up to this size before the transport drops it (over max_packet_size: the connection
  // closes); what one peer may buffer is capped by maximumWaitingData (64 x max_packet_size).
  std::uint32_t max_send_size = 128 * 1024;
  std::uint32_t max_connections_per_ip = 8;
  std::uint8_t channels = 2;
  // Phase 34: relays (canonical IPv4 addresses; ENet is IPv4 only) whose first datagram of each session
  // carries a PROXY header naming the player. Their sessions end after `proxy_session_seconds` of quiet
  // For one session timeout after start, headers on sessions not seen yet are not believed (relay sessions
  // outlive a restart). Tests that start a fresh relay with the server turn this off.
  bool proxy_restart_grace = true;
  // (set it a little above the relay's own UDP timeout: nginx's proxy_timeout).
  std::vector<std::string> trusted_proxies;
  double proxy_session_seconds = 65.0;
};

class EnetTransport final : public Transport {
 public:
  // Throws std::runtime_error if ENet cannot initialize or bind.
  explicit EnetTransport(const EnetConfig& cfg);
  ~EnetTransport() override;

  void send(PeerId peer, std::uint8_t channel, std::span<const std::uint8_t> data, bool reliable) override;
  void disconnect_later(PeerId peer) override;
  // ENet itself does not encrypt: the game server talks to it through SecureTransport, which
  // seals packets before they get here. Called directly, this fails closed (disconnects the peer).
  void enable_encryption(PeerId peer, const std::array<std::uint8_t, 32>& session_key) override;

  // Waits up to timeout_ms for the first event, then drains every pending event.
  void poll(std::uint32_t timeout_ms, TransportHandler& handler);
  void flush();
  std::size_t peer_count() const { return peers_.size(); }
  std::size_t relay_sessions() const { return sessions_.size(); }
  std::uint16_t port() const;  // the bound port (config port 0 = any free one, for tests)
  // Bytes on the wire (ENet headers, acknowledgements and resends included) since the start.
  std::uint64_t bytes_sent() const { return bytes_sent_; }
  std::uint64_t bytes_received() const { return bytes_received_; }

 private:
  bool dispatch(void* raw, TransportHandler& handler);
  void harvest_counters();  // moves ENet's 32-bit counters into our 64-bit totals
  // Phase 34: ENet's raw-datagram hook. Strips a trusted relay's PROXY header (or drops a broken one).
  static int intercept(_ENetHost* host, _ENetEvent* event);
  int on_raw_datagram();
  // The player's address for a peer ("ip:port"; a relay session's as its header named it).
  std::string peer_address(const _ENetPeer* peer) const;
  // Peers ENet holds for a source address (network byte order), half-open ones included.
  std::uint32_t connections_from(std::uint32_t host) const;

  _ENetHost* host_ = nullptr;
  std::uint8_t channels_;
  std::uint32_t max_recv_;  // incoming packets larger than this close the connection (ENet's own limit is the send limit)
  PeerId next_id_ = 1;
  std::uint64_t bytes_sent_ = 0;
  std::uint64_t bytes_received_ = 0;
  std::unordered_map<PeerId, _ENetPeer*> peers_;
  std::unordered_map<const _ENetPeer*, PeerId> ids_;
  std::unordered_set<PeerId> closing_;  // Phase 68: on their way out; nothing they send counts any more
  // Phase 34: relays and their sessions. With relays, ENet's own per-address limit (which would count all
  // of a relay's players as one) is lifted and kept here for direct players; the relay keeps its own, and
  // each relay session (one player's socket) may hold one connection.
  std::unordered_set<std::uint32_t> trusted_;  // network byte order, as ENetAddress.host
  ProxySessions sessions_;
  double next_expire_ = 0.0;
  double next_touch_ = 0.0;
  // Whether to log a refused connect (rate-limited: per source, and for all of them together).
  bool should_log_refusal(std::uint32_t host, std::uint16_t port, double now);
  std::uint32_t last_refused_ = 0;  // the last refusal logged: its address, and when (so retries log once)
  std::uint16_t last_refused_port_ = 0;  // and its port, for a relay session (0 for a direct address)
  double last_refused_at_ = -1e9;
  std::uint32_t max_per_ip_;
};

}  // namespace ef::net
