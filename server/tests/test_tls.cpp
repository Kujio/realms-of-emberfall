// Ticket store, TLS identity, and the TLS login service over real loopback sockets.
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <atomic>
#include <cerrno>
#include <filesystem>
#include <functional>
#include <mutex>
#include <future>
#include <optional>
#include <span>
#include <thread>
#include <utility>
#include <vector>

#include <openssl/err.h>
#include <openssl/ssl.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "auth/auth_service.hpp"
#include "db/sqlite_repository.hpp"
#include "net/protocol.gen.hpp"
#include "net/tls.hpp"
#include "net/tls_login_server.hpp"

using namespace ef;
using Clock = auth::TicketStore::Clock;

namespace {

std::filesystem::path temp_dir(const char* name) {
  // ctest runs cases in parallel processes; keep each one's files apart.
  auto p = std::filesystem::temp_directory_path() / (std::string(name) + "_" + std::to_string(::getpid()));
  std::filesystem::remove_all(p);
  std::filesystem::create_directories(p);
  return p;
}

struct RawResult {
  std::string data;
  bool server_closed = false;  // true = the server closed/reset us; false = our receive timed out
};

// Opens a plain TCP connection, writes raw bytes, and reads until the connection ends.
RawResult raw_exchange(std::uint16_t port, const std::string& bytes) {
  const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  ::inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
  timeval tv{3, 0};
  ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  RawResult out;
  if (::connect(fd, reinterpret_cast<sockaddr*>(&a), sizeof(a)) == 0) {
    if (!bytes.empty()) ::send(fd, bytes.data(), bytes.size(), MSG_NOSIGNAL);
    char buf[512];
    for (;;) {
      const ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
      if (n > 0) {
        out.data.append(buf, static_cast<std::size_t>(n));
        continue;
      }
      out.server_closed = n == 0 || errno == ECONNRESET;  // EAGAIN = our 3 s timeout fired instead
      break;
    }
  }
  ::close(fd);
  return out;
}

// A raw TLS client (no certificate check) that has sent one login request and keeps its socket open.
struct SentLogin {
  SSL* ssl = nullptr;
  int fd = -1;
};

SentLogin send_login(SSL_CTX* ctx, std::uint16_t port, const proto::TlsLogin& login) {
  SentLogin s;
  s.fd = ::socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  ::inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
  REQUIRE(::connect(s.fd, reinterpret_cast<sockaddr*>(&a), sizeof(a)) == 0);
  s.ssl = SSL_new(ctx);
  SSL_set_fd(s.ssl, s.fd);
  REQUIRE(SSL_connect(s.ssl) == 1);
  const auto req = net::frame(proto::encode_packet(login));
  REQUIRE(SSL_write(s.ssl, req.data(), static_cast<int>(req.size())) == static_cast<int>(req.size()));
  return s;
}

// Reads whatever answer the server wrote to `s` before it closed (call once the server has closed it). A
// half-closed client can still read: the answer, if one was written, is waiting in its socket.
std::optional<proto::TlsLoginResult> read_answer(const SentLogin& s) {
  // A read that meets the server's close without a close_notify makes OpenSSL send an alert, and our side is
  // shut for writing: that write must fail, not raise SIGPIPE.
  const net::SigpipeGuard no_sigpipe;
  timeval tv{3, 0};
  ::setsockopt(s.fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  std::vector<std::uint8_t> in;
  std::array<std::uint8_t, 512> buf{};
  for (;;) {
    const int rc = SSL_read(s.ssl, buf.data(), static_cast<int>(buf.size()));
    if (rc <= 0) break;  // the server's close (or our timeout)
    in.insert(in.end(), buf.begin(), buf.begin() + rc);
  }
  ERR_clear_error();
  if (in.size() < 2) return std::nullopt;
  const std::size_t len = static_cast<std::size_t>(in[0]) | (static_cast<std::size_t>(in[1]) << 8);
  if (in.size() < 2 + len) return std::nullopt;  // cut short: not delivered
  proto::TlsLoginResult r;
  if (!proto::decode_packet(std::span<const std::uint8_t>(in).subspan(2, len), r)) return std::nullopt;
  return r;
}

void free_login(const SentLogin& s) {
  SSL_free(s.ssl);
  ::close(s.fd);
}

// Phase 34: a stand-in for nginx's stream proxy. Each connection to it is relayed to `target` on
// 127.0.0.1, preceded by the bytes `header()` returns (a PROXY header, or anything a test wants).
class TcpRelay {
 public:
  TcpRelay(std::uint16_t target, std::function<std::string()> header) : target_(target), header_(std::move(header)) {
    listen_ = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    ::inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    REQUIRE(::bind(listen_, reinterpret_cast<sockaddr*>(&a), sizeof(a)) == 0);
    REQUIRE(::listen(listen_, 16) == 0);
    socklen_t len = sizeof(a);
    ::getsockname(listen_, reinterpret_cast<sockaddr*>(&a), &len);
    port_ = ntohs(a.sin_port);
    accept_ = std::thread([this] { accept_loop(); });
  }
  ~TcpRelay() {
    stop_ = true;
    accept_.join();
    std::lock_guard lock(mu_);
    for (auto& t : pipes_) t.join();
    ::close(listen_);
  }
  TcpRelay(const TcpRelay&) = delete;
  TcpRelay& operator=(const TcpRelay&) = delete;
  std::uint16_t port() const { return port_; }

 private:
  void accept_loop() {
    while (!stop_) {
      pollfd p{listen_, POLLIN, 0};
      if (::poll(&p, 1, 50) <= 0) continue;
      const int client = ::accept4(listen_, nullptr, nullptr, SOCK_CLOEXEC);
      if (client < 0) continue;
      const int server = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
      sockaddr_in a{};
      a.sin_family = AF_INET;
      a.sin_port = htons(target_);
      ::inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
      if (::connect(server, reinterpret_cast<sockaddr*>(&a), sizeof(a)) != 0) {
        ::close(client);
        ::close(server);
        continue;
      }
      const std::string h = header_();
      if (!h.empty()) ::send(server, h.data(), h.size(), MSG_NOSIGNAL);
      std::lock_guard lock(mu_);
      pipes_.emplace_back([this, client, server] { pipe(client, server); });
    }
  }
  void pipe(int a, int b) {  // copies both ways until either side closes
    std::array<char, 4096> buf{};
    while (!stop_) {
      std::array<pollfd, 2> p{{{a, POLLIN, 0}, {b, POLLIN, 0}}};
      if (::poll(p.data(), p.size(), 50) <= 0) continue;
      bool done = false;
      for (int i = 0; i < 2 && !done; ++i) {
        if (p[static_cast<std::size_t>(i)].revents == 0) continue;
        const int from = i == 0 ? a : b;
        const int to = i == 0 ? b : a;
        const ssize_t n = ::recv(from, buf.data(), buf.size(), 0);
        if (n <= 0 || ::send(to, buf.data(), static_cast<std::size_t>(n), MSG_NOSIGNAL) != n) done = true;
      }
      if (done) break;
    }
    ::close(a);
    ::close(b);
  }

  std::uint16_t target_;
  std::function<std::string()> header_;
  int listen_ = -1;
  std::uint16_t port_ = 0;
  std::atomic<bool> stop_{false};
  std::thread accept_;
  std::mutex mu_;
  std::vector<std::thread> pipes_;
};

// Waits up to `limit` for `done` to hold.
template <typename F>
void wait_for(F done, std::chrono::milliseconds limit) {
  const auto start = std::chrono::steady_clock::now();
  while (!done() && std::chrono::steady_clock::now() - start < limit) std::this_thread::sleep_for(std::chrono::milliseconds(10));
}

struct LoginFixture {
  std::filesystem::path dir = temp_dir("emberfall_tls_test");
  net::TlsIdentity identity = net::load_or_create_tls_identity((dir / "c.crt").string(), (dir / "c.key").string());
  db::DbWorker db{std::make_unique<db::SqliteRepository>(":memory:"), db::DbWorker::Mode::Threaded};
  auth::TicketStore tickets;
  auth::AuthService auth{db, tickets, auth::PasswordParams::minimum()};
  std::unique_ptr<net::TlsLoginServer> server;

  explicit LoginFixture(net::TlsLoginConfig cfg = {}) {
    REQUIRE(auth::init_crypto());
    cfg.bind_address = "127.0.0.1";
    cfg.port = 0;
    cfg.io_deadline = std::chrono::milliseconds(2000);
    server = std::make_unique<net::TlsLoginServer>(identity, auth, cfg);
    server->start();
  }
  ~LoginFixture() {
    server->stop();
    db.stop_and_flush();
    std::filesystem::remove_all(dir);
  }

  proto::TlsLoginResult login(const std::string& user, const std::string& pass, bool reg, const std::string& nonce) {
    const auto req = proto::encode_packet(proto::TlsLogin{user, pass, reg, nonce});
    const auto resp = net::tls_request("127.0.0.1", server->port(), identity.cert_pem, req, std::chrono::seconds(5));
    proto::TlsLoginResult r;
    REQUIRE(proto::decode_packet(resp, r));
    return r;
  }
};

}  // namespace

TEST_CASE("ticket store: single use, nonce bound, expiring", "[tls]") {
  REQUIRE(auth::init_crypto());
  auth::TicketStore store;
  const auto t0 = Clock::now();
  const db::AccountRecord acct{7, "alice", "secret-hash", false, 0, {}, 0};
  const auto issued = store.issue(acct, "nonce-a", t0);
  const auto& ticket = issued.ticket;
  CHECK(ticket.size() == 64);
  CHECK_FALSE(store.redeem(ticket, "nonce-b", t0).has_value());  // wrong connection
  auto got = store.redeem(ticket, "nonce-a", t0);                 // mismatch did not burn it
  REQUIRE(got.has_value());
  CHECK(got->account.id == 7);
  CHECK(got->account.password_hash.empty());
  CHECK(got->session_key == issued.session_key);  // Phase 10: the key the TLS reply carried
  CHECK_FALSE(store.redeem(ticket, "nonce-a", t0).has_value());  // single use

  const auto other = store.issue(acct, "x", t0);
  CHECK(other.session_key != issued.session_key);  // a fresh key per ticket
  CHECK(store.redeem(other.ticket, "x", t0).has_value());
  const auto old = store.issue(acct, "n", t0).ticket;
  CHECK_FALSE(store.redeem(old, "n", t0 + auth::TicketStore::kTtl + std::chrono::seconds(1)).has_value());
  CHECK(store.size() == 0);
  CHECK(auth::random_hex_token() != auth::random_hex_token());
}

TEST_CASE("TLS identity is generated once, persisted, and reloaded", "[tls]") {
  const auto dir = temp_dir("emberfall_tls_identity");
  const auto cert = (dir / "tls" / "server.crt").string();
  const auto key = (dir / "tls" / "server.key").string();
  const auto first = net::load_or_create_tls_identity(cert, key);
  CHECK(first.fingerprint.size() == 95);  // 32 bytes as AB:CD:...
  CHECK(net::cert_fingerprint(first.cert_pem) == first.fingerprint);
  struct stat st {};
  REQUIRE(::stat(key.c_str(), &st) == 0);
  CHECK((st.st_mode & 0777) == 0600);

  const auto again = net::load_or_create_tls_identity(cert, key);
  CHECK(again.fingerprint == first.fingerprint);

  std::filesystem::remove(key);  // half an identity must not be silently replaced
  CHECK_THROWS_AS(net::load_or_create_tls_identity(cert, key), net::TlsError);
  std::filesystem::remove_all(dir);
  CHECK(net::cert_fingerprint("not a cert").empty());
}

TEST_CASE("TLS login service registers, signs in, and issues bound tickets", "[tls]") {
  LoginFixture f;
  auto reg = f.login("tlsuser", "password123", true, "nonce-1");
  REQUIRE(reg.ok);
  CHECK(reg.ticket.size() == 64);
  net::SessionKey key{};
  REQUIRE(net::parse_session_key_hex(reg.session_key, key));
  const auto redeemed = f.tickets.redeem(reg.ticket, "nonce-1", Clock::now());
  REQUIRE(redeemed.has_value());
  CHECK(redeemed->session_key == key);

  auto dup = f.login("tlsuser", "password123", true, "nonce-2");
  CHECK_FALSE(dup.ok);
  CHECK(dup.message.find("taken") != std::string::npos);

  auto bad = f.login("tlsuser", "wrong-password", false, "nonce-3");
  CHECK_FALSE(bad.ok);
  CHECK(bad.ticket.empty());

  auto good = f.login("TLSUSER", "password123", false, "nonce-4");
  CHECK(good.ok);

  auto invalid = f.login("x", "password123", false, "nonce-5");
  CHECK_FALSE(invalid.ok);
  CHECK(f.server->logins_ok() == 2);
}

// Phase 19 (PR #13 review): a client that hangs up while its login waits is noticed at once (not at the
// deadline), and the login's remaining steps are cancelled: no account is made and no ticket issued.
TEST_CASE("TLS login service cancels the login of a client that hangs up", "[tls]") {
  LoginFixture f;
  // Hold the database so the login is still waiting on it when the client goes.
  std::promise<void> holding;
  f.db.post([&holding](db::Repository&, db::DbWorker&) {
    holding.set_value();
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
  });
  holding.get_future().wait();

  SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
  REQUIRE(ctx);
  const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(f.server->port());
  ::inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
  REQUIRE(::connect(fd, reinterpret_cast<sockaddr*>(&a), sizeof(a)) == 0);
  SSL* ssl = SSL_new(ctx);
  SSL_set_fd(ssl, fd);
  REQUIRE(SSL_connect(ssl) == 1);
  const auto req = net::frame(proto::encode_packet(proto::TlsLogin{"quitter", "password123", true, "nonce-q"}));
  REQUIRE(SSL_write(ssl, req.data(), static_cast<int>(req.size())) == static_cast<int>(req.size()));
  // Hang up only once a worker is inside the login, its database job queued behind the held one (a request
  // still in the auth queue would just be dropped; the next test covers that).
  wait_for([&] { return f.db.queued_jobs() == 1; }, std::chrono::seconds(1));
  REQUIRE(f.db.queued_jobs() == 1);
  ::shutdown(fd, SHUT_WR);  // hang up (a FIN; the socket stays open on our side)

  // Closed on the server long before the database is free again.
  const auto start = std::chrono::steady_clock::now();
  while (f.server->open_connections() > 0 && std::chrono::steady_clock::now() - start < std::chrono::milliseconds(1000))
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  CHECK(f.server->open_connections() == 0);

  f.db.wait_idle();  // the held job, then the login's own (cancelled)
  const auto settle = std::chrono::steady_clock::now();
  while (f.server->logins_failed() == 0 && std::chrono::steady_clock::now() - settle < std::chrono::seconds(3))
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  CHECK(f.server->logins_failed() == 1);
  CHECK(f.server->logins_ok() == 0);
  CHECK(f.tickets.size() == 0);
  CHECK(f.login("quitter", "password123", true, "nonce-r").ok);  // the name was never taken

  SSL_free(ssl);
  ::close(fd);
  SSL_CTX_free(ctx);
}

// Phase 19 (PR #13 review): a client that hangs up straight after its request never leaves a ticket behind,
// however its answer and its hang-up fall across the I/O thread's poll cycles: the hang-up is handled before
// the answers of the same cycle, and an answer is not written once a hang-up is pending.
// Flake fix (after Phase 21): "straight after" is up to the scheduler. A client thread paused between its
// request and its hang-up lets the whole login finish first, and its answer (ticket included) is written to a
// client still open both ways: delivered, not leaked. So the rule checked is that every ticket left in the
// store is one a client received (and can redeem); none was issued for an answer that was never delivered.
TEST_CASE("TLS login service leaves no ticket for clients that hang up", "[tls]") {
  net::TlsLoginConfig cfg;
  cfg.max_concurrent_per_ip = 64;  // every client comes from 127.0.0.1
  cfg.attempt_burst_per_ip = 64.0;
  LoginFixture f(cfg);
  SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
  REQUIRE(ctx);
  constexpr int kClients = 16;
  // Half-closed (a FIN), not closed: a close with the server's unread session tickets would be a reset instead.
  std::vector<SentLogin> clients;
  for (int i = 0; i < kClients; ++i) {
    const std::string n = std::to_string(i);
    clients.push_back(send_login(ctx, f.server->port(), {"leaver" + n, "password123", true, "nonce-" + n}));
    ::shutdown(clients.back().fd, SHUT_WR);
  }
  // Every connection closes. Once it has, whatever answer it got is in its socket.
  wait_for([&] { return f.server->open_connections() == 0; }, std::chrono::seconds(10));
  REQUIRE(f.server->open_connections() == 0);
  // A ticket a client received was delivered: it must still be good (the server took back no delivered
  // ticket). Redeeming them leaves only tickets nobody received, and those must all go. A ticket that slipped
  // out would live for its whole 30 s TTL, far past this wait; one issued just before its connection closed is
  // withdrawn when its answer reaches the I/O thread, so the store is given a moment to settle.
  int delivered = 0;
  for (int i = 0; i < kClients; ++i) {
    const auto answer = read_answer(clients[static_cast<std::size_t>(i)]);
    if (!answer || !answer->ok) continue;
    ++delivered;
    CHECK(f.tickets.redeem(answer->ticket, "nonce-" + std::to_string(i), Clock::now()).has_value());
  }
  wait_for([&] { return f.tickets.size() == 0; }, std::chrono::seconds(10));
  INFO("answers delivered before the hang-up: " << delivered);
  CHECK(f.tickets.size() == 0);
  for (const auto& c : clients) free_login(c);
  SSL_CTX_free(ctx);
}

// The interleaving behind that test's one CI failure, made certain: the client hangs up only after its whole
// answer was written. The server cannot tell this from a client that will still read (a half-closed client
// can), so the ticket was delivered and stays good, as for any client that is sent its ticket.
TEST_CASE("TLS login service keeps the ticket of a client that hangs up after its answer", "[tls]") {
  LoginFixture f;
  SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
  REQUIRE(ctx);
  const SentLogin late = send_login(ctx, f.server->port(), {"lateleaver", "password123", true, "nonce-l"});
  // The answer is written and the server closes its side (its client was open both ways the whole time).
  wait_for([&] { return f.server->open_connections() == 0; }, std::chrono::seconds(5));
  REQUIRE(f.server->open_connections() == 0);
  CHECK(f.server->logins_ok() == 1);
  ::shutdown(late.fd, SHUT_WR);  // only now the hang-up
  const auto answer = read_answer(late);
  REQUIRE(answer.has_value());
  REQUIRE(answer->ok);
  CHECK(f.tickets.size() == 1);
  CHECK(f.tickets.redeem(answer->ticket, "nonce-l", Clock::now()).has_value());
  free_login(late);
  SSL_CTX_free(ctx);
}

// Phase 19 (PR #13 review): a request still queued for an auth worker when its client hangs up is dropped
// from the queue: no worker, hashing or database work is spent on it.
TEST_CASE("TLS login service drops the queued request of a client that hangs up", "[tls]") {
  net::TlsLoginConfig cfg;
  cfg.workers = 1;  // one worker, kept busy by the first login
  LoginFixture f(cfg);
  std::promise<void> holding;
  f.db.post([&holding](db::Repository&, db::DbWorker&) {
    holding.set_value();
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
  });
  holding.get_future().wait();
  SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
  REQUIRE(ctx);
  const SentLogin first = send_login(ctx, f.server->port(), {"holder", "password123", true, "nonce-h"});
  const SentLogin queued = send_login(ctx, f.server->port(), {"queued", "password123", true, "nonce-q"});
  ::shutdown(queued.fd, SHUT_WR);
  wait_for([&] { return f.server->open_connections() == 1; }, std::chrono::seconds(1));
  CHECK(f.server->open_connections() == 1);  // the queued one closed while the worker was still busy

  wait_for([&] { return f.server->logins_ok() == 1; }, std::chrono::seconds(5));
  f.db.wait_idle();
  CHECK(f.server->logins_ok() == 1);      // the first login went through
  CHECK(f.server->logins_failed() == 0);  // the queued one never reached the worker
  CHECK(f.login("queued", "password123", true, "nonce-r").ok);  // and made no account
  free_login(first);
  free_login(queued);
  SSL_CTX_free(ctx);
}

TEST_CASE("TLS client refuses a server whose certificate is not the pinned one", "[tls]") {
  LoginFixture f;
  const auto other_dir = temp_dir("emberfall_tls_other");
  const auto other = net::load_or_create_tls_identity((other_dir / "o.crt").string(), (other_dir / "o.key").string());
  const auto req = proto::encode_packet(proto::TlsLogin{"someone", "password123", true, "n"});
  CHECK_THROWS_AS(net::tls_request("127.0.0.1", f.server->port(), other.cert_pem, req, std::chrono::seconds(3)), net::TlsError);
  std::filesystem::remove_all(other_dir);
}

TEST_CASE("TLS login service survives garbage, oversized frames, and silent clients", "[tls][fuzz]") {
  LoginFixture f;
  const auto http = raw_exchange(f.server->port(), "GET / HTTP/1.0\r\n\r\n");
  CHECK(http.data.find("HTTP") == std::string::npos);
  CHECK(http.server_closed);
  const auto bad_handshake = raw_exchange(f.server->port(), std::string(5000, '\x16'));
  CHECK(bad_handshake.data.empty());
  CHECK(bad_handshake.server_closed);
  // Connect and say nothing: the server must close us at its 2 s I/O deadline, before our own
  // 3 s receive timeout ends the wait (which would report server_closed == false).
  CHECK(raw_exchange(f.server->port(), "").server_closed);
  // An oversized frame inside a valid TLS session is rejected without a response.
  std::vector<std::uint8_t> huge(net::kMaxTlsFrame + 10, 0x41);
  CHECK_THROWS_AS(net::tls_request("127.0.0.1", f.server->port(), f.identity.cert_pem, huge, std::chrono::seconds(3)), net::TlsError);
  // A malformed (but small) request gets a clear refusal.
  std::vector<std::uint8_t> junk{10, 0, 1, 2, 3};
  auto resp = net::tls_request("127.0.0.1", f.server->port(), f.identity.cert_pem, junk, std::chrono::seconds(3));
  proto::TlsLoginResult r;
  REQUIRE(proto::decode_packet(resp, r));
  CHECK_FALSE(r.ok);
  // And it still serves real logins afterwards.
  CHECK(f.login("survivor", "password123", true, "n").ok);
}

TEST_CASE("TLS login service rate-limits per IP", "[tls]") {
  net::TlsLoginConfig cfg;
  cfg.attempt_burst_per_ip = 3;
  cfg.attempts_per_second_per_ip = 0.001;
  LoginFixture f(cfg);
  int ok = 0;
  int refused = 0;
  for (int i = 0; i < 6; ++i) {
    try {
      f.login("ratelimited", "password123", true, "n");
      ++ok;
    } catch (const net::TlsError&) {
      ++refused;
    }
  }
  CHECK(ok == 3);
  CHECK(refused == 3);
}

// Phase 18 (audit H2): idle connections held open from one address used to occupy every worker until
// their deadline, so two addresses could keep anyone from logging in. One address now holds at most
// max_concurrent_per_ip at a time; a further one is closed at once, and logins from elsewhere go on.
TEST_CASE("TLS login service caps the connections one address holds at once", "[tls]") {
  net::TlsLoginConfig cfg;
  cfg.max_concurrent_per_ip = 2;
  LoginFixture f(cfg);
  const auto open_idle = [&] {
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(f.server->port());
    ::inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    REQUIRE(::connect(fd, reinterpret_cast<sockaddr*>(&a), sizeof(a)) == 0);
    return fd;
  };
  const int a = open_idle();
  const int b = open_idle();
  std::this_thread::sleep_for(std::chrono::milliseconds(300));  // both accepted and being served (idle)
  const auto asked = std::chrono::steady_clock::now();
  const RawResult third = raw_exchange(f.server->port(), "");
  // Closed well inside the 2 s handshake deadline: refused on arrival, not served and timed out.
  CHECK(std::chrono::steady_clock::now() - asked < std::chrono::milliseconds(1000));
  CHECK(third.server_closed);  // refused at once, not after the deadline
  CHECK(third.data.empty());
  ::close(a);
  ::close(b);
  std::this_thread::sleep_for(std::chrono::milliseconds(2500));  // their workers time out and let go
  CHECK(f.login("capped", "password123", true, "n").ok);  // the address may connect again
}

// Phase 19: the login service no longer gives each connection a thread. Idle connections (sockets
// that never finish a handshake) cost a socket each and hold nothing up: a real login still goes
// through at once, even with a single auth worker.
TEST_CASE("idle login connections do not hold up a real login", "[tls]") {
  net::TlsLoginConfig cfg;
  cfg.workers = 1;
  cfg.max_concurrent_per_ip = 64;
  cfg.attempt_burst_per_ip = 64;
  LoginFixture f(cfg);
  std::vector<int> idle;
  for (int i = 0; i < 40; ++i) {
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(f.server->port());
    ::inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    REQUIRE(::connect(fd, reinterpret_cast<sockaddr*>(&a), sizeof(a)) == 0);
    idle.push_back(fd);
  }
  // Wait (up to a few seconds on a loaded or ASan build) until the I/O thread has taken all 40.
  const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  while (f.server->open_connections() < 40 && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(20));
  CHECK(f.server->open_connections() == 40);
  const auto t0 = std::chrono::steady_clock::now();
  CHECK(f.login("notblocked", "password123", true, "n").ok);
  CHECK(std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(1800));  // inside the idle ones' 2 s deadline
  for (const int fd : idle) ::close(fd);
}

// Phase 34: behind a relay that passes on each player's address (the PROXY protocol), the per-address
// limits count the players' addresses, not the relay's.
TEST_CASE("TLS login service reads the player's address from a trusted relay's PROXY header", "[tls][proxy]") {
  net::TlsLoginConfig cfg;
  cfg.attempt_burst_per_ip = 1;  // one login per address
  cfg.attempts_per_second_per_ip = 0.001;
  cfg.trusted_proxies = {"127.0.0.1"};
  LoginFixture f(cfg);
  std::mutex mu;
  std::string next_ip;
  TcpRelay relay(f.server->port(), [&] {
    std::lock_guard lock(mu);
    const bool v6 = next_ip.find(':') != std::string::npos;
    return std::string(v6 ? "PROXY TCP6 " : "PROXY TCP4 ") + next_ip + (v6 ? " ::1" : " 127.0.0.1") + " 40000 7779\r\n";
  });
  const auto login_as = [&](const std::string& ip, const std::string& user) {
    {
      std::lock_guard lock(mu);
      next_ip = ip;
    }
    try {
      const auto req = proto::encode_packet(proto::TlsLogin{user, "password123", true, "n"});
      const auto resp = net::tls_request("127.0.0.1", relay.port(), f.identity.cert_pem, req, std::chrono::seconds(5));
      proto::TlsLoginResult r;
      return proto::decode_packet(resp, r) && r.ok;
    } catch (const net::TlsError&) {
      return false;
    }
  };
  // Three players behind the same relay each get their own budget...
  CHECK(login_as("203.0.113.1", "relayed1"));
  CHECK(login_as("203.0.113.2", "relayed2"));
  CHECK(login_as("2001:db8::7", "relayed3"));
  // ...and one of them is held to its own.
  CHECK_FALSE(login_as("203.0.113.1", "relayed4"));
}

TEST_CASE("TLS login service: a trusted relay must send a valid header; nobody else's is believed", "[tls][proxy]") {
  SECTION("the trusted relay's connection without a header is closed") {
    net::TlsLoginConfig cfg;
    cfg.trusted_proxies = {"127.0.0.1"};
    LoginFixture f(cfg);
    CHECK_THROWS_AS(f.login("noheader", "password123", true, "n"), net::TlsError);  // TLS straight away
    const RawResult garbage = raw_exchange(f.server->port(), "PROXY TCP4 999.0.0.1 127.0.0.1 1 2\r\n");
    CHECK(garbage.server_closed);
    CHECK(garbage.data.empty());
    // A v1 UNKNOWN header (the relay vouches for no address) is allowed: the relay's own address counts.
    TcpRelay relay(f.server->port(), [] { return std::string("PROXY UNKNOWN\r\n"); });
    const auto req = proto::encode_packet(proto::TlsLogin{"unknownaddr", "password123", true, "n"});
    const auto resp = net::tls_request("127.0.0.1", relay.port(), f.identity.cert_pem, req, std::chrono::seconds(5));
    proto::TlsLoginResult r;
    REQUIRE(proto::decode_packet(resp, r));
    CHECK(r.ok);
  }
  SECTION("a header from an address that is not a trusted relay is not read as one") {
    net::TlsLoginConfig cfg;
    cfg.trusted_proxies = {"10.9.9.9"};  // not us
    LoginFixture f(cfg);
    TcpRelay relay(f.server->port(), [] { return std::string("PROXY TCP4 203.0.113.1 127.0.0.1 1 2\r\n"); });
    const auto req = proto::encode_packet(proto::TlsLogin{"spoofer", "password123", true, "n"});
    CHECK_THROWS_AS(net::tls_request("127.0.0.1", relay.port(), f.identity.cert_pem, req, std::chrono::seconds(5)), net::TlsError);
    CHECK(f.login("direct", "password123", true, "n").ok);  // a direct client is unaffected
  }
}
