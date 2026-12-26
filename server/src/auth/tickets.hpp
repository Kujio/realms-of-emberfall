// Single-use login tickets. The TLS login service issues a ticket after verifying a password;
// the client then presents it on its ENet connection. A ticket is bound to the session nonce the
// server gave that ENet connection, so a ticket sniffed off the wire cannot be used from another
// connection. Thread-safe: issued on TLS worker threads, redeemed on the game thread.
// Phase 10: each ticket also carries a random session key. The client receives it over TLS with
// the ticket, and the game connection seals every packet with it once the ticket is redeemed.
#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "db/repository.hpp"
#include "net/packet_crypto.hpp"

namespace ef::auth {

// 32 random bytes as 64 lowercase hex chars (libsodium CSPRNG).
std::string random_hex_token(std::size_t bytes = 32);

class TicketStore {
 public:
  using Clock = std::chrono::steady_clock;
  static constexpr std::chrono::seconds kTtl{30};
  static constexpr std::size_t kMaxTickets = 10000;

  struct Issued {
    std::string ticket;
    net::SessionKey session_key{};
  };
  struct Redeemed {
    db::AccountRecord account;
    net::SessionKey session_key{};
  };

  // Returns the new ticket and its session key. Expired tickets are purged opportunistically.
  Issued issue(const db::AccountRecord& account, const std::string& session_nonce, Clock::time_point now);

  // Consumes the ticket if it exists, has not expired, and was issued for `session_nonce`.
  // A nonce mismatch does not consume the ticket (so a sniffer can't burn a legitimate login).
  std::optional<Redeemed> redeem(const std::string& ticket, const std::string& session_nonce, Clock::time_point now);

  // Phase 18: a ban or mute placed while a ticket waits applies to it too (the ticket carries a snapshot
  // of the account taken when it was issued), and so to a ticket issued in the next minute from an
  // account read just before the change was stored (a login under way at that moment). `ban` is
  // {until, reason} (until 0 lifts it); `muted_until` likewise. Either may be left out.
  struct BanState {
    std::int64_t until = 0;
    std::string reason;
  };
  void restrict_account(std::int64_t account_id, const std::optional<BanState>& ban, std::optional<std::int64_t> muted_until);

  // Phase 19: session nonces of live game connections still waiting to log in. While tracking is on (the
  // game server turns it on), a TLS login is checked against them before any password work: a login
  // for no live connection is refused at once.
  void track_nonces(bool on);
  void open_nonce(const std::string& nonce);
  void close_nonce(const std::string& nonce);
  bool nonce_live(const std::string& nonce) const;  // true when tracking is off
  // Phase 68 (audit H9): one more login is tried for this connection. False if it is not a live one, or has had all
  // its tries: one game connection must not pay for password hashing without end. (Always true when tracking is off.)
  static constexpr int kMostTries = 8;
  bool use_nonce(const std::string& nonce);

  // Phase 19 (PR #13 review): drops a ticket whose answer never reached its client (wiped; unknown: no-op).
  void revoke(const std::string& ticket);

  std::size_t size() const;

 private:
  struct Entry {
    db::AccountRecord account;
    std::string nonce;
    net::SessionKey session_key{};
    Clock::time_point expires;
  };
  void purge_expired_locked(Clock::time_point now);
  // The latest restriction state per account (not a history: one entry each), kept a minute.
  struct Recent {
    std::optional<BanState> ban;
    std::optional<std::int64_t> muted_until;
    Clock::time_point until;
  };
  static void apply(const Recent& r, db::AccountRecord& a);
  std::unordered_map<std::int64_t, Recent> recent_;  // at most kMaxRecent entries
  static constexpr std::size_t kMaxRecent = 4096;

  mutable std::mutex mu_;
  std::unordered_map<std::string, Entry> tickets_;
  bool track_nonces_ = false;
  std::unordered_map<std::string, int> open_nonces_;  // and how many logins each has tried
};

// Phase 19: a session's hold on its nonce in the ticket store's live set, given back when the session is
// done waiting to log in (its login completed) or goes. Move-only.
class NonceLease {
 public:
  NonceLease() = default;
  NonceLease(TicketStore& store, std::string nonce);
  NonceLease(NonceLease&& o) noexcept;
  NonceLease& operator=(NonceLease&& o) noexcept;
  NonceLease(const NonceLease&) = delete;
  NonceLease& operator=(const NonceLease&) = delete;
  ~NonceLease() { release(); }
  void release();

 private:
  TicketStore* store_ = nullptr;
  std::string nonce_;
};

}  // namespace ef::auth
