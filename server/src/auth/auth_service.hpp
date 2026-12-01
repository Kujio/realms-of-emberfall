// Password verification and registration for the TLS login service. Blocking: callers are TLS
// worker threads. Phase 18: hashing runs on the caller's thread, at most hash_slots at a time across all of
// them (each Argon2id run takes tens of milliseconds and 64 MiB); the DB worker only reads and stores accounts.
#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <deque>
#include <mutex>
#include <semaphore>
#include <unordered_map>
#include <string>

#include "auth/password.hpp"
#include "auth/tickets.hpp"
#include "db/db_worker.hpp"

namespace ef::auth {

struct LoginRequest {
  std::string username;
  std::string password;
  bool is_register = false;
  std::string session_nonce;
  std::string ip;  // Phase 19: where it came from (failed-login backoff is per address and account)
};

struct LoginOutcome {
  bool ok = false;
  std::string message;
  std::string ticket;
  std::string session_key;  // 64 hex digits (Phase 10): seals the game connection after the ticket login
  std::string username;  // normalized, for logging
};

class AuthService {
 public:
  // hash_slots: password hashes computed at once, server-wide (0 = from the CPU count: half the cores,
  // 1 to 4). A login that cannot get one within its timeout is told the server is busy.
  AuthService(db::DbWorker& db, TicketStore& tickets, PasswordParams params, unsigned hash_slots = 0);

  // Set by the caller when nobody is waiting for the answer any more (the connection closed).
  using GoneFlag = std::shared_ptr<const std::atomic<bool>>;

  // Phase 19 (PR #13 review): nothing new is started once `timeout` has run out or `gone` is set: no hashing,
  // no account creation, no ticket. A database write already under way finishes, and its result is reported.
  LoginOutcome authenticate(const LoginRequest& req, std::chrono::milliseconds timeout, GoneFlag gone = nullptr);

 private:
  db::DbWorker& db_;
  TicketStore& tickets_;
  PasswordParams params_;
  std::shared_ptr<const std::string> dummy_hash_;  // equalizes timing for unknown usernames
  std::counting_semaphore<64> hash_slots_;

  // Phase 19: failed logins per (address, account name): 5 within 10 minutes lock that pair for 60 s.
  struct Failures {
    std::deque<std::chrono::steady_clock::time_point> times;  // the latest failures (at most 5)
    std::chrono::steady_clock::time_point locked_until;
  };
  int locked_for(const std::string& username);  // seconds left (0: not locked)
  void note_failed_login(const std::string& username);
  void clear_failed_logins(const std::string& username);
  std::mutex fail_mu_;
  std::unordered_map<std::string, Failures> failures_;
};

}  // namespace ef::auth
