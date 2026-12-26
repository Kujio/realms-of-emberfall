#include "auth/auth_service.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <future>
#include <optional>
#include <thread>

#include "auth/bans.hpp"
#include "auth/names.hpp"

namespace ef::auth {

namespace {
constexpr std::size_t kNonceMax = 64;

std::ptrdiff_t slots_for(unsigned requested) {
  if (requested > 0) return std::min<std::ptrdiff_t>(requested, 64);
  const unsigned cores = std::max(1u, std::thread::hardware_concurrency());
  return std::clamp<std::ptrdiff_t>(cores / 2, 1, 4);
}

// One of the server-wide hashing slots, held while a password is hashed or checked.
class HashSlot {
 public:
  HashSlot(std::counting_semaphore<64>& s, std::chrono::steady_clock::time_point deadline) : s_(s), held_(s.try_acquire_until(deadline)) {}
  ~HashSlot() {
    if (held_) s_.release();
  }
  HashSlot(const HashSlot&) = delete;
  HashSlot& operator=(const HashSlot&) = delete;
  bool held() const { return held_; }

 private:
  std::counting_semaphore<64>& s_;
  bool held_;
};

// Phase 19 (PR #13 review): one side effect of a login, started only while its connection is still open
// (always, with no connection to watch) and before its deadline; see LoginCancel. Both are checked inside the
// bracket, so neither a hang-up nor the deadline can slip in between the check and the effect's start.
class Effect {
 public:
  Effect(LoginCancel* c, std::chrono::steady_clock::time_point deadline) : c_(c), ok_(!c || c->begin()) {
    if (ok_ && std::chrono::steady_clock::now() >= deadline) {
      if (c_) c_->end();
      ok_ = false;
    }
  }
  ~Effect() {
    if (c_ && ok_) c_->end();
  }
  Effect(const Effect&) = delete;
  Effect& operator=(const Effect&) = delete;
  bool ok() const { return ok_; }

 private:
  LoginCancel* c_;
  bool ok_;
};
}  // namespace

AuthService::AuthService(db::DbWorker& db, TicketStore& tickets, PasswordParams params, unsigned hash_slots)
    : db_(db), tickets_(tickets), params_(params), hash_slots_(slots_for(hash_slots)) {
  auto dummy = hash_password("not-a-real-password-just-timing", params_);
  dummy_hash_ = std::make_shared<const std::string>(dummy.value_or(std::string()));
}

LoginOutcome AuthService::authenticate(const LoginRequest& req, std::chrono::milliseconds timeout, const GoneFlag& gone) {
  LoginOutcome out;
  // One deadline for the whole request: waiting for a hashing slot and for the database both count.
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  // A slot is waited for at most a second: under a flood of logins the server says it is busy at once and
  // frees this worker, rather than holding it until the whole timeout runs out.
  const auto slot_wait = [&] { return std::min(deadline, std::chrono::steady_clock::now() + std::chrono::seconds(1)); };
  // Phase 19 (PR #13 review): past the deadline, or with nobody left to answer, nothing new is started.
  const auto too_late = [deadline, gone] { return std::chrono::steady_clock::now() >= deadline || (gone && gone->cancelled()); };
  const std::string username = normalize_username(req.username);
  out.username = username;
  if (auto err = validate_username(username)) {
    out.username = "(invalid name)";  // Phase 19 (audit, low): never logged as sent (no line breaks or junk in the log)
    out.message = *err;
    return out;
  }
  if (auto err = validate_password(req.password)) {
    out.message = *err;
    return out;
  }
  if (req.session_nonce.empty() || req.session_nonce.size() > kNonceMax) {
    out.message = "Invalid session. Please reconnect.";
    return out;
  }
  // Phase 19: the login must be for a live game connection of this server still waiting to log in (no
  // password work for a made-up or stale one).
  if (!tickets_.nonce_live(req.session_nonce)) {
    out.message = "Your game connection was lost. Please reconnect.";
    return out;
  }
  // Phase 19: an address with many failed logins on this account just now is refused for a while, before
  // any hashing. Keyed by address and account, so nobody can lock someone else out from elsewhere.
  if (!req.is_register)
    if (const auto wait = locked_for(req.ip + "|" + username); wait > 0) {
      out.message = "Too many failed logins. Try again in " + std::to_string(wait) + " seconds.";
      return out;
    }
  if (!tickets_.use_nonce(req.session_nonce)) {  // Phase 68 (audit H9)
    out.message = "Too many tries on this connection. Please reconnect.";
    return out;
  }

  // Phase 18: the slow part (Argon2id, tens of milliseconds and 64 MiB) runs here, on the login
  // service's own thread. The database worker that every game save goes through only looks the account
  // up or stores it, so a stream of logins (even made-up ones) cannot hold back the game's saves.
  struct Result {
    bool done = false;  // the job ran (a timed-out job may still be queued)
    db::DbStatus status = db::DbStatus::Error;
    std::optional<db::AccountRecord> account;
    std::int64_t id = 0;
  };
  const bool is_register = req.is_register;
  // Phase 19 (PR #13 review): a login already cancelled or out of time asks nothing of the database worker.
  if (too_late()) {
    out.message = "The server is busy. Please try again.";
    return out;
  }
  // Asks the database worker for one thing, and waits for it (an answer not `done`: there was no time for it).
  enum class Ask { Read, Create };
  const auto ask = [&](Ask what, const std::string& hash) {
    auto promise = std::make_shared<std::promise<Result>>();
    auto future = promise->get_future();
    // Whoever gets here first decides: the job claims the request (and then always runs it to the end), or
    // the waiter gives up on it (and the job then does nothing). So an account is never created for a client
    // that was told the server is busy.
    enum : int { kWaiting = 0, kClaimed = 1, kGivenUp = 2 };
    auto claim = std::make_shared<std::atomic<int>>(kWaiting);
    db_.post([promise, claim, deadline, gone, username, hash, what](db::Repository& repo, db::DbWorker&) {
      Result r;  // not done unless it is claimed (not given up on) and still wanted
      int expected = kWaiting;
      if (claim->compare_exchange_strong(expected, kClaimed)) {
        // Claimed: it runs unless it is past its time or the connection closed just now.
        if (const Effect effect(gone.get(), deadline); effect.ok()) {
          r.done = true;
          r.status = what == Ask::Create ? repo.create_account(username, hash, r.id) : repo.read_account(username, r.account);
        }
      }
      promise->set_value(std::move(r));
    });
    if (future.wait_until(deadline) != std::future_status::ready) {
      int expected = kWaiting;
      if (claim->compare_exchange_strong(expected, kGivenUp)) return Result{};
      future.wait();  // the job already started its one statement: its result stands
    }
    try {
      return future.get();
    } catch (const std::future_error&) {  // job dropped (shutdown) or threw before answering
      return Result{};
    }
  };
  std::string hash;
  if (is_register) {
    // Phase 68 (audit H9): a name that is taken costs no hashing. (create_account has the last word.)
    const Result taken = ask(Ask::Read, {});
    if (!taken.done || taken.status != db::DbStatus::Ok) {
      out.message = "The server is busy. Please try again.";
      return out;
    }
    if (taken.account) {
      out.message = "That username is already taken.";
      return out;
    }
    const HashSlot slot(hash_slots_, slot_wait());
    if (!slot.held()) {
      out.message = "The server is busy. Please try again.";
      return out;
    }
    if (too_late()) {
      out.message = "The server is busy. Please try again.";
      return out;
    }
    const auto made = hash_password(req.password, params_);
    if (!made) {
      out.message = "Registration failed. Please try again.";
      return out;
    }
    hash = *made;
  }
  const Result r = ask(is_register ? Ask::Create : Ask::Read, hash);
  if (!r.done) {
    out.message = "The server is busy. Please try again.";
    return out;
  }
  db::AccountRecord account;
  if (is_register) {
    if (r.status != db::DbStatus::Ok) {
      out.message = r.status == db::DbStatus::Duplicate ? "That username is already taken." : "Registration failed. Please try again.";
      return out;
    }
    account = {r.id, username, {}, false, 0, {}, 0};
  } else {
    // Phase 19 (PR #13 review): a failed read is the server's trouble, not a wrong password (no backoff).
    if (r.status != db::DbStatus::Ok) {
      out.message = "The server is busy. Please try again.";
      return out;
    }
    const HashSlot slot(hash_slots_, slot_wait());
    if (!slot.held() || too_late()) {
      out.message = "The server is busy. Please try again.";
      return out;
    }
    if (!r.account || !verify_password(r.account->password_hash, req.password)) {
      if (!r.account) verify_password(*dummy_hash_, req.password);  // the same time either way
      // Counted even past the deadline (DECISIONS.md: a flood that slows logins must not buy uncounted guesses).
      if (const Effect effect(gone.get(), std::chrono::steady_clock::time_point::max()); effect.ok())
        note_failed_login(req.ip + "|" + username);
      out.message = "Invalid username or password.";
      return out;
    }
    // A banned account is told so (only once the password is right, so a ban reveals nothing to guessers).
    const auto now = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    if (auto refusal = ban_refusal(r.account->banned_until, r.account->ban_reason, now)) {
      out.message = *refusal;
      return out;
    }
    account = *r.account;
  }
  // No ticket so late, or for a connection that closed (an account just made is kept: the client logs in).
  // The failure count is wiped and the ticket issued inside this one bracket.
  const Effect effect(gone.get(), deadline);
  if (!effect.ok()) {
    out.message = is_register ? "Account created. Please log in." : "The server is busy. Please try again.";
    return out;
  }
  // Only a login that goes through wipes the failure count: one refused as too late or cancelled leaves the
  // backoff in place (PR #13 review).
  if (!is_register) clear_failed_logins(req.ip + "|" + username);
  out.ok = true;
  out.message = is_register ? "Account created." : "Signed in.";
  auto issued = tickets_.issue(account, req.session_nonce, TicketStore::Clock::now());
  out.ticket = std::move(issued.ticket);
  out.session_key = net::session_key_hex(issued.session_key);
  return out;
}


int AuthService::locked_for(const std::string& username) {
  std::lock_guard lock(fail_mu_);
  const auto it = failures_.find(username);
  if (it == failures_.end()) return 0;
  const auto left = it->second.locked_until - std::chrono::steady_clock::now();
  if (left <= std::chrono::steady_clock::duration::zero()) return 0;
  return static_cast<int>(std::chrono::ceil<std::chrono::seconds>(left).count());  // a last half second still counts
}

void AuthService::note_failed_login(const std::string& username) {
  constexpr std::size_t kMaxFailures = 5;
  const auto window = std::chrono::minutes(10);
  const auto lockout = std::chrono::seconds(60);
  std::lock_guard lock(fail_mu_);
  const auto now = std::chrono::steady_clock::now();
  // Bounded: forget records with no failure in the window and no lock. Phase 68 (audit M1): looked through once a
  // second at most, and if every one of them still counts, one of them goes for the new one.
  constexpr std::size_t kMostKept = 10000;
  if (failures_.size() >= kMostKept && !failures_.contains(username)) {
    if (now >= next_sweep_) {
      next_sweep_ = now + std::chrono::seconds(1);
      std::erase_if(failures_, [&](const auto& e) {
        return (e.second.times.empty() || now - e.second.times.back() > window) && e.second.locked_until <= now;
      });
    }
    if (failures_.size() >= kMostKept) failures_.erase(failures_.begin());
  }
  Failures& f = failures_[username];
  // Five failures within any ten minutes lock it (a sliding window of the latest five).
  f.times.push_back(now);
  while (!f.times.empty() && now - f.times.front() > window) f.times.pop_front();
  while (f.times.size() > kMaxFailures) f.times.pop_front();
  if (f.times.size() >= kMaxFailures) {
    f.locked_until = now + lockout;
    f.times.clear();  // a fresh count after the lock
  }
}

void AuthService::clear_failed_logins(const std::string& username) {
  std::lock_guard lock(fail_mu_);
  failures_.erase(username);
}

}  // namespace ef::auth
