// Phase 34: the game's UDP traffic through a relay that passes on each player's address (nginx's stream
// proxy with proxy_protocol: a PROXY header on the first datagram of each relay session, never again).
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <thread>
#include <vector>

#include <arpa/inet.h>
#include <enet/enet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "net/enet_transport.hpp"

using namespace ef::net;

namespace {

// Relays UDP from its own port to `target` on 127.0.0.1, one upstream socket per client (as nginx does),
// putting `header(n)` (n = the client's number, from 0) in front of each session's first datagram.
class UdpRelay {
 public:
  UdpRelay(std::uint16_t target, std::function<std::string(int)> header) : target_(target), header_(std::move(header)) {
    front_ = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    ::inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    REQUIRE(::bind(front_, reinterpret_cast<sockaddr*>(&a), sizeof(a)) == 0);
    socklen_t len = sizeof(a);
    ::getsockname(front_, reinterpret_cast<sockaddr*>(&a), &len);
    port_ = ntohs(a.sin_port);
    thread_ = std::thread([this] { loop(); });
  }
  ~UdpRelay() {
    stop_ = true;
    thread_.join();
    for (auto& [port, s] : sessions_) ::close(s.fd);
    ::close(front_);
  }
  UdpRelay(const UdpRelay&) = delete;
  UdpRelay& operator=(const UdpRelay&) = delete;
  std::uint16_t port() const { return port_; }

 private:
  struct Session {
    int fd = -1;
    sockaddr_in client{};
    bool sent = false;
    int number = 0;
  };
  void loop() {
    std::array<std::uint8_t, 4096> buf{};
    while (!stop_) {
      std::vector<pollfd> p{{front_, POLLIN, 0}};
      std::vector<std::uint16_t> who{0};
      for (auto& [port, s] : sessions_) {
        p.push_back({s.fd, POLLIN, 0});
        who.push_back(port);
      }
      if (::poll(p.data(), p.size(), 20) <= 0) continue;
      if (p[0].revents != 0) {
        sockaddr_in from{};
        socklen_t flen = sizeof(from);
        const ssize_t n = ::recvfrom(front_, buf.data(), buf.size(), 0, reinterpret_cast<sockaddr*>(&from), &flen);
        if (n > 0) {
          auto [it, fresh] = sessions_.try_emplace(ntohs(from.sin_port));
          Session& s = it->second;
          if (fresh) {
            s.fd = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
            sockaddr_in to{};
            to.sin_family = AF_INET;
            to.sin_port = htons(target_);
            ::inet_pton(AF_INET, "127.0.0.1", &to.sin_addr);
            ::connect(s.fd, reinterpret_cast<sockaddr*>(&to), sizeof(to));
            s.client = from;
            s.number = next_++;
          }
          std::string out;
          if (!s.sent) out = header_(s.number);
          s.sent = true;
          out.append(reinterpret_cast<const char*>(buf.data()), static_cast<std::size_t>(n));
          ::send(s.fd, out.data(), out.size(), 0);
        }
      }
      for (std::size_t i = 1; i < p.size(); ++i) {
        if (p[i].revents == 0) continue;
        Session& s = sessions_[who[i]];
        const ssize_t n = ::recv(s.fd, buf.data(), buf.size(), 0);
        if (n > 0) ::sendto(front_, buf.data(), static_cast<std::size_t>(n), 0, reinterpret_cast<const sockaddr*>(&s.client), sizeof(s.client));
      }
    }
  }
  std::uint16_t target_;
  std::function<std::string(int)> header_;
  int front_ = -1;
  std::uint16_t port_ = 0;
  std::map<std::uint16_t, Session> sessions_;  // by client port (the relay thread's own)
  int next_ = 0;
  std::atomic<bool> stop_{false};
  std::thread thread_;
};

struct Recorder final : TransportHandler {
  std::vector<std::string> connects;
  int disconnects = 0;
  void on_connect(PeerId, const std::string& address) override { connects.push_back(address); }
  void on_disconnect(PeerId) override { ++disconnects; }
  void on_packet(PeerId, std::uint8_t, std::span<const std::uint8_t>) override {}
};

struct Client {
  ENetHost* host = nullptr;
  ENetPeer* peer = nullptr;
  bool connected = false;
  bool refused = false;
  explicit Client(std::uint16_t port) {
    host = enet_host_create(nullptr, 1, 2, 0, 0);
    REQUIRE(host != nullptr);
    ENetAddress a{};
    enet_address_set_host_ip(&a, "127.0.0.1");
    a.port = port;
    peer = enet_host_connect(host, &a, 2, 0);
    REQUIRE(peer != nullptr);
  }
  ~Client() { enet_host_destroy(host); }
  Client(const Client&) = delete;
  Client& operator=(const Client&) = delete;
  void service() {
    ENetEvent ev{};
    while (enet_host_service(host, &ev, 0) > 0) {
      if (ev.type == ENET_EVENT_TYPE_CONNECT) connected = true;
      if (ev.type == ENET_EVENT_TYPE_DISCONNECT) refused = true;
    }
  }
};

// Runs the server and the clients until `done` holds or a few seconds pass.
template <typename F>
void run(EnetTransport& server, Recorder& rec, std::vector<Client*> clients, F done, int ms = 4000) {
  const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
  while (!done() && std::chrono::steady_clock::now() < until) {
    server.poll(5, rec);
    for (Client* c : clients) c->service();
  }
}

EnetConfig relay_config(const char* trusted) {
  EnetConfig cfg;
  cfg.bind_address = "127.0.0.1";
  cfg.port = 0;
  cfg.max_peers = 16;
  cfg.trusted_proxies = {trusted};
  cfg.proxy_restart_grace = false;  // the relay here starts with the server
  return cfg;
}

}  // namespace

TEST_CASE("ENet behind a trusted relay: each player's own address; the relay keeps the per-address limit", "[net][proxy][enet]") {
  EnetConfig cfg = relay_config("127.0.0.1");
  cfg.max_connections_per_ip = 1;
  EnetTransport server(cfg);
  Recorder rec;
  const std::vector<std::string> ips = {"203.0.113.5", "203.0.113.6", "203.0.113.5"};
  UdpRelay relay(server.port(), [&](int n) {
    return "PROXY TCP4 " + ips[static_cast<std::size_t>(n) % ips.size()] + " 149.56.47.141 " + std::to_string(40000 + n) + " 7777\r\n";
  });
  // (A client counts itself connected a round trip before the server's own connect event: wait for that.)
  Client a(relay.port());
  run(server, rec, {&a}, [&] { return rec.connects.size() == 1; });
  Client b(relay.port());
  run(server, rec, {&a, &b}, [&] { return rec.connects.size() == 2; });
  REQUIRE(a.connected);
  REQUIRE(b.connected);
  CHECK(rec.connects == std::vector<std::string>{"203.0.113.5:40000", "203.0.113.6:40001"});
  CHECK(server.relay_sessions() == 2);
  // A second player at 203.0.113.5 is let in: a UDP header can be forged (by a player whose session's first
  // datagram never arrived), so the server leaves per-address game limits for relayed players to the relay
  // (nginx's limit_conn), which counts their real addresses. The relay's address itself is not limited to 1.
  Client c(relay.port());
  run(server, rec, {&a, &b, &c}, [&] { return rec.connects.size() == 3; });
  CHECK(c.connected);
  CHECK(rec.connects.size() == 3);
  CHECK(rec.connects.back() == "203.0.113.5:40002");
  CHECK(server.peer_count() == 3);
  CHECK_FALSE(a.refused);
  CHECK_FALSE(b.refused);
}

TEST_CASE("ENet: a PROXY header from an address that is not a trusted relay is never believed", "[net][proxy][enet]") {
  EnetTransport server(relay_config("10.9.9.9"));
  Recorder rec;
  UdpRelay relay(server.port(), [](int) { return std::string("PROXY TCP4 203.0.113.66 149.56.47.141 1 7777\r\n"); });
  Client a(relay.port());
  run(server, rec, {&a}, [&] { return !rec.connects.empty(); });  // ENet resends the connect, now without a header
  REQUIRE(a.connected);
  REQUIRE(rec.connects.size() == 1);
  CHECK(rec.connects[0].starts_with("127.0.0.1:"));
  CHECK(server.relay_sessions() == 0);
}

TEST_CASE("ENet: a relay session whose first datagram named nobody counts as the relay", "[net][proxy][enet]") {
  EnetTransport server(relay_config("127.0.0.1"));
  Recorder rec;
  UdpRelay relay(server.port(), [](int) { return std::string(); });  // no header at all
  Client a(relay.port());
  run(server, rec, {&a}, [&] { return !rec.connects.empty(); });
  REQUIRE(a.connected);
  REQUIRE(rec.connects.size() == 1);
  CHECK(rec.connects[0].find("player address unknown") != std::string::npos);
}

TEST_CASE("ENet with relays: half-open connections count against the per-address limit", "[net][proxy][enet]") {
  // ENet's own limit is lifted once relays are trusted; it must still hold for players who connect directly,
  // and count connections that never finish the handshake (or one address could fill every peer slot).
  EnetConfig cfg = relay_config("10.9.9.9");
  cfg.max_connections_per_ip = 2;
  EnetTransport server(cfg);
  Recorder rec;
  std::vector<std::unique_ptr<Client>> half;
  for (int i = 0; i < 2; ++i) {
    half.push_back(std::make_unique<Client>(server.port()));
    enet_host_flush(half.back()->host);  // the connect goes out; the client then never answers
  }
  run(server, rec, {}, [] { return false; }, 300);
  CHECK(server.peer_count() == 0);  // half-open: no connect event yet
  Client late(server.port());
  run(server, rec, {&late}, [&] { return late.connected; }, 1500);
  CHECK_FALSE(late.connected);
  CHECK(rec.connects.empty());
  // The half-open ones finish their handshake and are let in.
  std::vector<Client*> all;
  for (auto& c : half) all.push_back(c.get());
  run(server, rec, all, [&] { return rec.connects.size() == 2; });
  CHECK(rec.connects.size() == 2);
}

TEST_CASE("ENet just after a restart: a relay session's header is not believed yet", "[net][proxy][enet]") {
  EnetConfig cfg = relay_config("127.0.0.1");
  cfg.proxy_restart_grace = true;
  EnetTransport server(cfg);
  Recorder rec;
  UdpRelay relay(server.port(), [](int) { return std::string("PROXY TCP4 203.0.113.9 149.56.47.141 9 7777\r\n"); });
  Client a(relay.port());
  run(server, rec, {&a}, [&] { return !rec.connects.empty(); });  // ENet resends the connect without the header
  REQUIRE(rec.connects.size() == 1);
  CHECK(rec.connects[0].find("player address unknown") != std::string::npos);
}

TEST_CASE("ENet behind a relay: one relay session holds one connection", "[net][proxy][enet]") {
  // One relay session is one player's socket. A second connect on it (a new connect ID) while the first
  // connection is held would let one socket fill every peer slot: it is refused. ENet's resends of the
  // first connect still get through (the handshake below completes over them).
  EnetTransport server(relay_config("127.0.0.1"));
  Recorder rec;
  UdpRelay relay(server.port(), [](int n) { return "PROXY TCP4 203.0.113.5 149.56.47.141 " + std::to_string(40000 + n) + " 7777\r\n"; });
  Client a(relay.port());
  run(server, rec, {&a}, [&] { return rec.connects.size() == 1; });
  REQUIRE(rec.connects.size() == 1);
  // The client forgets its connection without a word to the server and connects again from the same socket.
  enet_peer_reset(a.peer);
  a.connected = false;
  ENetAddress to{};
  enet_address_set_host_ip(&to, "127.0.0.1");
  to.port = relay.port();
  a.peer = enet_host_connect(a.host, &to, 2, 0);
  REQUIRE(a.peer != nullptr);
  run(server, rec, {&a}, [&] { return a.connected; }, 1500);
  CHECK_FALSE(a.connected);
  CHECK(rec.connects.size() == 1);
  CHECK(server.peer_count() == 1);
  // Another player, on a session of their own, is let in.
  Client b(relay.port());
  run(server, rec, {&a, &b}, [&] { return rec.connects.size() == 2; });
  CHECK(rec.connects.size() == 2);
}
