// TLS login service (TCP). Accepts one framed TlsLogin per connection, verifies or registers the
// account through AuthService, and answers with a TlsLoginResult carrying a single-use ticket.
// Phase 19: one I/O thread drives every connection without blocking (poll: the TLS handshake, the
// request and the reply), and a small pool of auth workers does only the slow part (the password hash
// and the database). An idle or slow client costs a socket, never a thread. Never touches game state.
#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "auth/auth_service.hpp"
#include "net/protocol.gen.hpp"
#include "net/rate_limiter.hpp"
#include "net/tls.hpp"

struct ssl_ctx_st;

namespace ef::net {

struct TlsLoginConfig {
  std::string bind_address = "0.0.0.0";
  std::uint16_t port = 7779;               // 0 = pick a free port (tests)
  std::size_t workers = 4;                 // auth workers: password checks and the database only
  std::size_t queue_capacity = 64;         // requests waiting for an auth worker (more: "busy")
  std::size_t max_connections = 1024;      // open at once, idle ones included (each costs a socket)
  std::chrono::milliseconds io_deadline{3000};     // handshake + request, and again for the response
  // Connections one address may hold at once (a household or LAN behind one address logs in together).
  std::size_t max_concurrent_per_ip = 8;
  std::chrono::milliseconds auth_timeout{15000};   // a request's wait for its answer
  double attempts_per_second_per_ip = 0.2;         // 12/min sustained
  double attempt_burst_per_ip = 10.0;
  // Phase 34: relays (in canonical form, net/proxy_protocol.hpp) whose connections start with a PROXY header
  // naming the player's address. The per-address limits and the login records then use that address.
  std::vector<std::string> trusted_proxies;
};

class TlsLoginServer {
 public:
  TlsLoginServer(const TlsIdentity& identity, auth::AuthService& auth, TlsLoginConfig cfg);
  ~TlsLoginServer();
  TlsLoginServer(const TlsLoginServer&) = delete;
  TlsLoginServer& operator=(const TlsLoginServer&) = delete;

  // Binds and starts threads. Throws TlsError on failure.
  void start();
  void stop();
  std::uint16_t port() const { return bound_port_; }

  std::uint64_t logins_ok() const { return ok_.load(); }
  std::uint64_t logins_failed() const { return failed_.load(); }
  std::size_t open_connections() const { return open_.load(); }

 private:
  struct Conn;
  struct AuthJob {
    std::uint64_t conn = 0;
    std::string ip;
    auth::LoginRequest request;
    std::chrono::steady_clock::time_point expires;  // the request's whole time, queue wait included
    auth::AuthService::GoneFlag gone;  // cancelled when the connection closes: nothing more is started for it
  };
  struct AuthDone {
    std::uint64_t conn = 0;
    proto::TlsLoginResult result;
  };
  void io_loop();
  void worker_loop();
  void accept_ready();
  void drive(Conn& c);                 // advance one connection as far as it goes without blocking
  void respond(Conn& c, const proto::TlsLoginResult& r);
  void close_conn(std::uint64_t id);
  void wake();
  bool allow_ip(const std::string& ip);
  void release_ip(const std::string& ip);

  ssl_ctx_st* ctx_ = nullptr;
  auth::AuthService& auth_;
  TlsLoginConfig cfg_;
  int listen_fd_ = -1;
  int wake_r_ = -1;  // a pipe the auth workers write to when an answer is ready
  int wake_w_ = -1;
  std::uint16_t bound_port_ = 0;
  std::atomic<bool> stop_{false};
  std::thread io_;
  std::vector<std::thread> workers_;

  // The I/O thread's own: the open connections.
  std::unordered_map<std::uint64_t, std::unique_ptr<Conn>> conns_;
  std::uint64_t next_conn_ = 1;
  std::atomic<std::size_t> open_{0};

  std::mutex q_mu_;  // jobs for the auth workers, and their answers
  std::condition_variable q_cv_;
  std::deque<AuthJob> jobs_;
  std::vector<AuthDone> done_;

  std::unordered_map<std::string, TokenBucket> per_ip_;  // the I/O thread's own
  std::unordered_map<std::string, std::size_t> active_per_ip_;
  double next_sweep_ = 0.0;                               // when per_ip_ may be looked through again
  std::chrono::steady_clock::time_point accept_again_{};  // out of file handles: no new connection until then

  std::atomic<std::uint64_t> ok_{0};
  std::atomic<std::uint64_t> failed_{0};
};

}  // namespace ef::net
