#include "net/tls_login_server.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <memory>
#include <system_error>

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/ssl.h>
#include <spdlog/spdlog.h>

#include "net/protocol.gen.hpp"
#include "net/proxy_protocol.hpp"

namespace ef::net {

namespace {

using Clock = std::chrono::steady_clock;

double now_seconds() { return std::chrono::duration<double>(Clock::now().time_since_epoch()).count(); }

std::string peer_ip(const sockaddr_storage& ss) {
  std::array<char, INET6_ADDRSTRLEN> buf{};
  if (ss.ss_family == AF_INET) {
    const auto* a = reinterpret_cast<const sockaddr_in*>(&ss);
    ::inet_ntop(AF_INET, &a->sin_addr, buf.data(), buf.size());
  } else if (ss.ss_family == AF_INET6) {
    const auto* a = reinterpret_cast<const sockaddr_in6*>(&ss);
    ::inet_ntop(AF_INET6, &a->sin6_addr, buf.data(), buf.size());
  }
  return buf.data();
}

struct SslFree {
  void operator()(SSL* s) const { SSL_free(s); }
};

// What poll reports when the client has hung up (or its socket failed).
constexpr short kHangUp = POLLRDHUP | POLLHUP | POLLERR | POLLNVAL;

// True when a hang-up is already pending on the socket (checked without waiting).
bool peer_hung_up(int fd) {
  pollfd p{fd, POLLRDHUP, 0};
  return ::poll(&p, 1, 0) > 0 && (p.revents & kHangUp) != 0;
}

}  // namespace

TlsLoginServer::TlsLoginServer(const TlsIdentity& identity, auth::AuthService& auth, TlsLoginConfig cfg)
    : auth_(auth), cfg_(std::move(cfg)) {
  SSL_CTX* ctx = SSL_CTX_new(TLS_server_method());
  if (!ctx) throw TlsError("SSL_CTX_new failed");
  ctx_ = ctx;
  SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);
  SSL_CTX_set_options(ctx, SSL_OP_NO_RENEGOTIATION | SSL_OP_NO_COMPRESSION);

  std::unique_ptr<BIO, decltype(&BIO_free)> cbio(BIO_new_mem_buf(identity.cert_pem.data(), static_cast<int>(identity.cert_pem.size())), &BIO_free);
  std::unique_ptr<BIO, decltype(&BIO_free)> kbio(BIO_new_mem_buf(identity.key_pem.data(), static_cast<int>(identity.key_pem.size())), &BIO_free);
  X509* cert = cbio ? PEM_read_bio_X509(cbio.get(), nullptr, nullptr, nullptr) : nullptr;
  EVP_PKEY* key = kbio ? PEM_read_bio_PrivateKey(kbio.get(), nullptr, nullptr, nullptr) : nullptr;
  const bool ok = cert && key && SSL_CTX_use_certificate(ctx, cert) == 1 && SSL_CTX_use_PrivateKey(ctx, key) == 1 &&
                  SSL_CTX_check_private_key(ctx) == 1;
  X509_free(cert);
  EVP_PKEY_free(key);
  if (!ok) {
    SSL_CTX_free(ctx);
    ctx_ = nullptr;
    throw TlsError("cannot load TLS identity into the login server");
  }
}

// One connection, driven by the I/O thread only.
struct TlsLoginServer::Conn {
  enum class State { Proxy, Handshake, Header, Body, Auth, Write, Done };
  std::uint64_t id = 0;
  int fd = -1;
  std::string ip;     // the player's address (from the PROXY header, for a trusted relay's connection)
  std::string relay;  // Phase 34: the trusted relay this came through ("" = straight from the player)
  bool counted = false;  // counted against its address's limits (allow_ip): released when it closes
  std::unique_ptr<SSL, SslFree> ssl;
  State state = State::Handshake;
  short want = POLLIN;
  std::vector<std::uint8_t> in;   // the frame being read (header, then body)
  std::size_t need = 2;
  std::vector<std::uint8_t> out;  // the framed answer
  std::size_t sent = 0;
  Clock::time_point deadline;
  // Phase 19 (PR #13 review): cancelled when this connection closes, so a worker already on its request
  // starts nothing more for it (no account creation, failed-login count or ticket).
  std::shared_ptr<auth::LoginCancel> gone = std::make_shared<auth::LoginCancel>();
  // The ticket in the answer being written: withdrawn if the connection closes before all of it is sent.
  std::string ticket;
};

TlsLoginServer::~TlsLoginServer() {
  stop();
  SSL_CTX_free(ctx_);
}

void TlsLoginServer::start() {
  listen_fd_ = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
  if (listen_fd_ < 0) throw TlsError("login: socket() failed");
  const int one = 1;
  ::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(cfg_.port);
  if (::inet_pton(AF_INET, cfg_.bind_address.c_str(), &addr.sin_addr) != 1) {
    ::close(listen_fd_);
    listen_fd_ = -1;
    throw TlsError("login: invalid bind address " + cfg_.bind_address);
  }
  if (::bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 || ::listen(listen_fd_, 128) != 0) {
    const std::string err = std::system_category().message(errno);
    ::close(listen_fd_);
    listen_fd_ = -1;
    throw TlsError("login: cannot listen on " + cfg_.bind_address + ":" + std::to_string(cfg_.port) + ": " + err);
  }
  for (const std::string& ip : cfg_.trusted_proxies) {
    in_addr a{};
    if (::inet_pton(AF_INET, ip.c_str(), &a) != 1) spdlog::warn("TLS login: trusted proxy {} is not an IPv4 address: logins cannot come through it", ip);
  }
  sockaddr_in bound{};
  socklen_t blen = sizeof(bound);
  ::getsockname(listen_fd_, reinterpret_cast<sockaddr*>(&bound), &blen);
  bound_port_ = ntohs(bound.sin_port);
  int fds[2] = {-1, -1};
  if (::pipe2(fds, O_CLOEXEC | O_NONBLOCK) != 0) {
    ::close(listen_fd_);
    listen_fd_ = -1;
    throw TlsError("login: pipe() failed");
  }
  wake_r_ = fds[0];
  wake_w_ = fds[1];
  stop_ = false;
  for (std::size_t i = 0; i < std::max<std::size_t>(1, cfg_.workers); ++i) workers_.emplace_back([this] { worker_loop(); });
  io_ = std::thread([this] { io_loop(); });
  spdlog::info("TLS login service listening on tcp://{}:{}", cfg_.bind_address, bound_port_);
}

void TlsLoginServer::stop() {
  {
    // Set the flag under the queue mutex: a worker that has checked the predicate but not yet
    // started waiting would otherwise miss the notification and block join() forever.
    std::lock_guard lock(q_mu_);
    stop_ = true;
  }
  q_cv_.notify_all();
  wake();
  if (io_.joinable()) io_.join();
  for (auto& w : workers_)
    if (w.joinable()) w.join();
  workers_.clear();
  {
    std::lock_guard lock(q_mu_);
    jobs_.clear();
    for (const auto& d : done_)  // answers never sent
      if (!d.result.ticket.empty()) auth_.withdraw(d.result.ticket);
    done_.clear();
  }
  for (const int fd : {listen_fd_, wake_r_, wake_w_})
    if (fd >= 0) ::close(fd);
  listen_fd_ = wake_r_ = wake_w_ = -1;
}

void TlsLoginServer::wake() {
  if (wake_w_ < 0) return;
  const char b = 1;
  [[maybe_unused]] const auto n = ::write(wake_w_, &b, 1);  // a full pipe already means "wake up"
}

bool TlsLoginServer::allow_ip(const std::string& ip) {
  const double now = now_seconds();
  // One address may hold only a few connections at once, and open them only so fast.
  if (auto a = active_per_ip_.find(ip); a != active_per_ip_.end() && a->second >= cfg_.max_concurrent_per_ip) return false;
  if (per_ip_.size() > 10000) {
    // Forget addresses whose budget has refilled (idle ones), not every limit at once. Phase 68 (audit H9): once a
    // second at most, whatever comes in.
    if (now >= next_sweep_) {
      next_sweep_ = now + 1.0;
      for (auto it = per_ip_.begin(); it != per_ip_.end();) {  // (a loop: refilling a bucket changes it)
        if (!active_per_ip_.contains(it->first) && it->second.tokens(now) >= cfg_.attempt_burst_per_ip) it = per_ip_.erase(it);
        else ++it;
      }
    }
    // Still flooded: some address with nothing open is forgotten for a new one, which is not shut out for the flood's
    // sake. (Few have anything open: max_connections, so this looks at few.)
    if (per_ip_.size() > 10000 && !per_ip_.contains(ip)) {
      const auto idle = std::find_if(per_ip_.begin(), per_ip_.end(), [&](const auto& e) { return !active_per_ip_.contains(e.first); });
      if (idle == per_ip_.end()) return false;
      per_ip_.erase(idle);
    }
  }
  auto it = per_ip_.try_emplace(ip, cfg_.attempts_per_second_per_ip, cfg_.attempt_burst_per_ip).first;
  if (!it->second.consume(1.0, now)) return false;
  ++active_per_ip_[ip];
  return true;
}

void TlsLoginServer::release_ip(const std::string& ip) {
  auto it = active_per_ip_.find(ip);
  if (it == active_per_ip_.end()) return;
  if (it->second <= 1) active_per_ip_.erase(it);
  else --it->second;
}

void TlsLoginServer::accept_ready() {
  // A bounded batch per round (and none during shutdown), so a flood of connections cannot starve the
  // connections already open, the answers or the deadlines.
  for (int batch = 0; batch < 64 && !stop_; ++batch) {
    sockaddr_storage ss{};
    socklen_t slen = sizeof(ss);
    const int fd = ::accept4(listen_fd_, reinterpret_cast<sockaddr*>(&ss), &slen, SOCK_CLOEXEC | SOCK_NONBLOCK);
    if (fd < 0) {
      // Phase 68: out of file handles, the connection stays in the queue and poll would report it again at once,
      // for ever: leave the door shut for a moment. (Anything else: nothing more waiting, or a transient error.)
      if (errno == EMFILE || errno == ENFILE || errno == ENOBUFS || errno == ENOMEM) {
        accept_again_ = Clock::now() + std::chrono::milliseconds(200);
        spdlog::warn("TLS login: cannot accept a connection: {}", std::system_category().message(errno));
      }
      return;
    }
    std::string ip = peer_ip(ss);
    if (conns_.size() >= cfg_.max_connections) {
      ::close(fd);  // full: shed load
      continue;
    }
    // Phase 34: a trusted relay's connection is counted once its PROXY header names the player.
    const bool relayed = std::find(cfg_.trusted_proxies.begin(), cfg_.trusted_proxies.end(), ip) != cfg_.trusted_proxies.end();
    if (!relayed && !allow_ip(ip)) {
      spdlog::warn("TLS login: connection limit hit for {}", ip);
      ::close(fd);
      continue;
    }
    std::unique_ptr<SSL, SslFree> ssl(SSL_new(ctx_));
    if (!ssl || SSL_set_fd(ssl.get(), fd) != 1) {
      if (!relayed) release_ip(ip);
      ::close(fd);
      continue;
    }
    auto c = std::make_unique<Conn>();
    c->id = next_conn_++;
    c->fd = fd;
    c->counted = !relayed;
    c->state = relayed ? Conn::State::Proxy : Conn::State::Handshake;
    if (relayed) c->relay = ip;
    c->ip = std::move(ip);
    c->ssl = std::move(ssl);
    c->deadline = Clock::now() + cfg_.io_deadline;
    Conn& ref = *c;
    conns_.emplace(c->id, std::move(c));
    open_ = conns_.size();
    drive(ref);
  }
}

void TlsLoginServer::close_conn(std::uint64_t id) {
  auto it = conns_.find(id);
  if (it == conns_.end()) return;
  Conn& c = *it->second;
  c.gone->cancel();
  if (!c.ticket.empty()) auth_.withdraw(c.ticket);  // its answer was never sent in full
  {  // a request still queued is dropped: nothing is done for a closed connection. Whatever its state now (a
     // hang-up marks it Done first), so not only while it waits in Auth (PR #13 review).
    std::lock_guard lock(q_mu_);
    std::erase_if(jobs_, [id](const AuthJob& j) { return j.conn == id; });
  }
  if (c.counted) release_ip(c.ip);
  c.ssl.reset();
  ::close(c.fd);
  conns_.erase(it);
  open_ = conns_.size();
}

void TlsLoginServer::respond(Conn& c, const proto::TlsLoginResult& r) {
  c.out = frame(proto::encode_packet(r));
  c.sent = 0;
  c.state = Conn::State::Write;
  c.want = POLLOUT;
  c.deadline = Clock::now() + cfg_.io_deadline;  // the answer gets its own time
}

void TlsLoginServer::drive(Conn& c) {
  SSL* ssl = c.ssl.get();
  // On a would-block, note what the connection waits for and stop; anything else ends it.
  const auto blocked = [&](int rc) {
    const int e = SSL_get_error(ssl, rc);
    if (e == SSL_ERROR_WANT_READ) {
      c.want = POLLIN;
      return true;
    }
    if (e == SSL_ERROR_WANT_WRITE) {
      c.want = POLLOUT;
      return true;
    }
    ERR_clear_error();
    c.state = Conn::State::Done;
    return false;
  };
  for (;;) {
    // Every connection shares this thread's error queue: start each step with it empty, so a leftover
    // (an ignored SSL_shutdown, another connection) never reads as this call's failure (PR #13 review).
    ERR_clear_error();
    switch (c.state) {
      case Conn::State::Proxy: {
        // Phase 34: the relay's PROXY header, read a piece at a time and never past its end (the TLS
        // handshake follows it on the same stream).
        ProxyHeader h;
        std::size_t n = 0;
        const ProxyParse r = parse_proxy_header(c.in, h, n);
        if (r == ProxyParse::Incomplete) {
          std::array<std::uint8_t, kMaxProxyHeader> buf{};
          const ssize_t got = ::recv(c.fd, buf.data(), std::min(n, buf.size()), 0);
          if (got > 0) {
            c.in.insert(c.in.end(), buf.begin(), buf.begin() + got);
            continue;
          }
          if (got < 0 && errno == EINTR) continue;
          if (got < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            c.want = POLLIN;
            return;
          }
          c.state = Conn::State::Done;  // closed (or failed) before the header ended
          return;
        }
        if (r == ProxyParse::Invalid) {
          spdlog::warn("TLS login: relay {} sent no valid PROXY header; closing", c.relay);
          c.state = Conn::State::Done;
          return;
        }
        if (h.has_address) c.ip = h.source_ip;  // otherwise (UNKNOWN, LOCAL) the relay's own address stands
        if (!allow_ip(c.ip)) {
          spdlog::warn("TLS login: connection limit hit for {} (via {})", c.ip, c.relay);
          c.state = Conn::State::Done;
          return;
        }
        c.counted = true;
        c.in.clear();
        c.state = Conn::State::Handshake;
        continue;
      }
      case Conn::State::Handshake: {
        const int rc = SSL_accept(ssl);
        if (rc <= 0) {
          if (!blocked(rc)) spdlog::debug("TLS login: handshake with {} failed", c.ip);
          return;
        }
        c.state = Conn::State::Header;
        c.in.clear();
        c.need = 2;
        continue;
      }
      case Conn::State::Header:
      case Conn::State::Body: {
        std::array<std::uint8_t, 512> buf{};
        const std::size_t want = std::min(buf.size(), c.need - c.in.size());
        const int rc = SSL_read(ssl, buf.data(), static_cast<int>(want));
        if (rc <= 0) {
          blocked(rc);
          return;
        }
        c.in.insert(c.in.end(), buf.begin(), buf.begin() + rc);
        if (c.in.size() < c.need) continue;
        if (c.state == Conn::State::Header) {
          const std::size_t len = static_cast<std::size_t>(c.in[0]) | (static_cast<std::size_t>(c.in[1]) << 8);
          if (len == 0 || len > kMaxTlsFrame) {
            spdlog::warn("TLS login: bad frame length {} from {}", len, c.ip);
            c.state = Conn::State::Done;
            return;
          }
          c.state = Conn::State::Body;
          c.in.clear();
          c.need = len;
          continue;
        }
        proto::TlsLogin req;
        if (!proto::decode_packet(c.in, req)) {
          spdlog::warn("TLS login: malformed request from {}", c.ip);
          respond(c, {false, "Malformed login request.", "", ""});
          continue;
        }
        bool queued = false;
        // Phase 19 (PR #13 review): the auth time runs from here, the wait in the queue included; a worker
        // that reaches the job late gets only what is left of it, and none once it is gone.
        const auto expires = Clock::now() + cfg_.auth_timeout;
        {
          std::lock_guard lock(q_mu_);
          if (jobs_.size() < cfg_.queue_capacity) {
            jobs_.push_back({c.id, c.ip, {req.username, req.password, req.is_register, req.session_nonce, c.ip}, expires, c.gone});
            queued = true;
          }
        }
        if (!queued) {
          respond(c, {false, "The server is busy. Please try again.", "", ""});
          continue;
        }
        q_cv_.notify_one();
        c.state = Conn::State::Auth;
        c.want = POLLRDHUP;  // nothing to read until the answer comes, but a hang-up is noticed at once
        c.deadline = expires + cfg_.io_deadline;
        return;
      }
      case Conn::State::Auth:
        return;
      case Conn::State::Write: {
        // A client that has already hung up never reads the answer: it is not written, and close_conn withdraws
        // its ticket. A write that succeeds into the socket buffer is no proof the client is still there
        // (PR #13 review). TCP cannot tell a closed client from one that only shut its sending side until a
        // write fails, so the login stream's rule is that a client keeps both sides open until it has read
        // its answer (ours do); a half-close counts as hanging up.
        if (peer_hung_up(c.fd)) {
          c.state = Conn::State::Done;
          return;
        }
        while (c.sent < c.out.size()) {
          const int rc = SSL_write(ssl, c.out.data() + c.sent, static_cast<int>(c.out.size() - c.sent));
          if (rc <= 0) {
            blocked(rc);
            return;
          }
          c.sent += static_cast<std::size_t>(rc);
        }
        SSL_shutdown(ssl);  // one try: the answer is sent either way
        c.ticket.clear();  // delivered: the client holds it now
        c.state = Conn::State::Done;
        return;
      }
      case Conn::State::Done:
        return;
    }
  }
}

void TlsLoginServer::io_loop() {
  const SigpipeGuard no_sigpipe;  // writing to a client that hung up is an error, not a signal
  std::vector<pollfd> pfds;
  std::vector<std::uint64_t> ids;
  while (!stop_) {
    pfds.clear();
    ids.clear();
    const bool shut = Clock::now() < accept_again_;  // (poll passes over a negative descriptor)
    pfds.push_back({shut ? -1 : listen_fd_, POLLIN, 0});
    pfds.push_back({wake_r_, POLLIN, 0});
    auto soonest = Clock::now() + std::chrono::milliseconds(500);
    if (shut) soonest = std::min(soonest, accept_again_);
    for (auto& [id, c] : conns_) {
      soonest = std::min(soonest, c->deadline);
      if (c->want == 0) continue;
      pfds.push_back({c->fd, c->want, 0});
      ids.push_back(id);
    }
    const auto wait = std::chrono::duration_cast<std::chrono::milliseconds>(soonest - Clock::now()).count();
    const int rc = ::poll(pfds.data(), pfds.size(), static_cast<int>(std::clamp<long long>(wait, 0, 500)));
    if (stop_) break;
    if (rc < 0 && errno != EINTR) {
      spdlog::error("TLS login: poll failed: {}", std::system_category().message(errno));
      continue;
    }
    if (pfds[1].revents != 0) {
      std::array<char, 64> drain{};
      while (::read(wake_r_, drain.data(), drain.size()) > 0) {
      }
    }
    // Phase 19 (PR #13 review): hang-ups first. A client that hangs up while its login runs is closed now
    // (cancelling the worker's remaining steps), not at the deadline, and an answer for it that arrives in this
    // same cycle is withdrawn below instead of being written to a socket nobody reads.
    for (std::size_t i = 2; i < pfds.size(); ++i)
      if ((pfds[i].revents & kHangUp) != 0)
        if (auto it = conns_.find(ids[i - 2]); it != conns_.end() && it->second->state == Conn::State::Auth) {
          it->second->state = Conn::State::Done;
          it->second->gone->cancel();
        }
    // Answers from the auth workers.
    std::vector<AuthDone> done;
    {
      std::lock_guard lock(q_mu_);
      done.swap(done_);
    }
    // An answer that comes after its connection's time is up is not sent (the connection closes below), and
    // a ticket in an answer that is never sent is withdrawn (PR #13 review).
    const auto answered_at = Clock::now();
    for (auto& d : done)
      if (auto it = conns_.find(d.conn);
          it != conns_.end() && it->second->state == Conn::State::Auth && it->second->deadline > answered_at) {
        it->second->ticket = d.result.ticket;
        respond(*it->second, d.result);
        drive(*it->second);
      } else if (!d.result.ticket.empty()) {
        auth_.withdraw(d.result.ticket);
      }
    // Sockets that are ready.
    for (std::size_t i = 2; i < pfds.size(); ++i)
      if (pfds[i].revents != 0)
        if (auto it = conns_.find(ids[i - 2]); it != conns_.end()) {
          Conn& c = *it->second;
          // A waiting login polls only for a hang-up, and those were handled above.
          if (c.state == Conn::State::Auth || c.state == Conn::State::Done) continue;
          drive(c);
        }
    if (pfds[0].revents != 0) accept_ready();
    // Finished, failed and timed-out connections close.
    const auto now = Clock::now();
    std::vector<std::uint64_t> gone;
    for (auto& [id, c] : conns_)
      if (c->state == Conn::State::Done || c->deadline <= now) gone.push_back(id);
    for (const std::uint64_t id : gone) close_conn(id);
  }
  std::vector<std::uint64_t> all;
  all.reserve(conns_.size());
  for (auto& [id, c] : conns_) all.push_back(id);
  for (const std::uint64_t id : all) close_conn(id);
}

void TlsLoginServer::worker_loop() {
  for (;;) {
    AuthJob job;
    {
      std::unique_lock lock(q_mu_);
      q_cv_.wait(lock, [this] { return stop_ || !jobs_.empty(); });
      if (stop_) return;
      job = std::move(jobs_.front());
      jobs_.pop_front();
    }
    const bool is_register = job.request.is_register;
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(job.expires - Clock::now());
    if (left <= std::chrono::milliseconds::zero()) {  // waited out its time in the queue: no hashing or database work
      ++failed_;
      spdlog::info("TLS login: request from {} expired in the queue", job.ip);
      continue;  // its connection times out (and is closed) on the I/O thread
    }
    if (job.gone && job.gone->cancelled()) {  // its client left while it was queued: nothing to do (PR #13 review)
      ++failed_;
      spdlog::info("TLS login: request from {} dropped, the client hung up", job.ip);
      continue;
    }
    auto outcome = auth_.authenticate(job.request, left, job.gone);
    if (outcome.ok) {
      ++ok_;
      spdlog::info("TLS login: '{}' {} from {}", outcome.username, is_register ? "registered" : "signed in", job.ip);
    } else {
      ++failed_;
      spdlog::info("TLS login: failed for '{}' from {}: {}", outcome.username, job.ip, outcome.message);
    }
    {
      std::lock_guard lock(q_mu_);
      done_.push_back({job.conn, {outcome.ok, outcome.message, outcome.ticket, outcome.session_key}});
    }
    wake();
  }
}

}  // namespace ef::net
