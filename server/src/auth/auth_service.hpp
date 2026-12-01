// Password verification and registration for the TLS login service. Blocking: callers are TLS
// worker threads. Phase 18: hashing runs on the caller's thread, at most hash_slots at a time across all of
// them (each Argon2id run takes tens of milliseconds and 64 MiB); the DB worker only reads and stores accounts.
#pragma once

#include <chrono>
#include <memory>
#include <semaphore>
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

  LoginOutcome authenticate(const LoginRequest& req, std::chrono::milliseconds timeout);

 private:
  db::DbWorker& db_;
  TicketStore& tickets_;
  PasswordParams params_;
  std::shared_ptr<const std::string> dummy_hash_;  // equalizes timing for unknown usernames
  std::counting_semaphore<64> hash_slots_;
};

}  // namespace ef::auth
