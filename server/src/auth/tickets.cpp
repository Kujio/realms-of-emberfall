#include "auth/tickets.hpp"

#include <algorithm>
#include <iterator>
#include <vector>

#include <sodium.h>

namespace ef::auth {

std::string random_hex_token(std::size_t bytes) {
  std::vector<unsigned char> raw(bytes);
  randombytes_buf(raw.data(), raw.size());
  std::string hex(bytes * 2 + 1, '\0');
  sodium_bin2hex(hex.data(), hex.size(), raw.data(), raw.size());
  hex.pop_back();  // drop the terminating NUL
  return hex;
}

void TicketStore::purge_expired_locked(Clock::time_point now) {
  for (auto it = tickets_.begin(); it != tickets_.end();) {
    if (it->second.expires <= now) {
      sodium_memzero(it->second.session_key.data(), it->second.session_key.size());  // Phase 19: wiped, not just dropped
      it = tickets_.erase(it);
    }
    else ++it;
  }
}

TicketStore::Issued TicketStore::issue(const db::AccountRecord& account, const std::string& session_nonce, Clock::time_point now) {
  std::lock_guard lock(mu_);
  if (tickets_.size() >= kMaxTickets / 2) purge_expired_locked(now);
  if (tickets_.size() >= kMaxTickets) {  // hard cap under abuse
    sodium_memzero(tickets_.begin()->second.session_key.data(), tickets_.begin()->second.session_key.size());
    tickets_.erase(tickets_.begin());
  }
  Issued out{random_hex_token(), net::random_session_key()};
  db::AccountRecord copy = account;
  // Changes stored in the last minute: this account may have been read before one of them landed.
  if (auto r = recent_.find(account.id); r != recent_.end()) {
    if (r->second.until <= now) recent_.erase(r);
    else apply(r->second, copy);
  }
  copy.password_hash.clear();  // never keep hashes around longer than needed
  tickets_[out.ticket] = Entry{std::move(copy), session_nonce, out.session_key, now + kTtl};
  return out;
}

std::optional<TicketStore::Redeemed> TicketStore::redeem(const std::string& ticket, const std::string& session_nonce,
                                                     Clock::time_point now) {
  std::lock_guard lock(mu_);
  auto it = tickets_.find(ticket);
  if (it == tickets_.end()) return std::nullopt;
  if (it->second.expires <= now) {
    sodium_memzero(it->second.session_key.data(), it->second.session_key.size());
    tickets_.erase(it);
    return std::nullopt;
  }
  const auto& expected = it->second.nonce;
  if (expected.size() != session_nonce.size() || sodium_memcmp(expected.data(), session_nonce.data(), expected.size()) != 0) {
    return std::nullopt;
  }
  Redeemed out{std::move(it->second.account), it->second.session_key};
  sodium_memzero(it->second.session_key.data(), it->second.session_key.size());
  tickets_.erase(it);
  return out;
}

void TicketStore::apply(const Recent& r, db::AccountRecord& a) {
  if (r.ban) {
    a.banned_until = r.ban->until;
    a.ban_reason = r.ban->reason;
  }
  if (r.muted_until) a.muted_until = *r.muted_until;
}

void TicketStore::restrict_account(std::int64_t account_id, const std::optional<BanState>& ban, std::optional<std::int64_t> muted_until) {
  std::lock_guard lock(mu_);
  const auto now = Clock::now();
  auto it = recent_.find(account_id);
  if (it == recent_.end() && recent_.size() >= kMaxRecent) {
    // Bounded: drop what has run out, and if every entry is still live, the one closest to running out.
    std::erase_if(recent_, [&](const auto& e) { return e.second.until <= now; });
    if (recent_.size() >= kMaxRecent)
      recent_.erase(std::min_element(recent_.begin(), recent_.end(), [](const auto& x, const auto& y) { return x.second.until < y.second.until; }));
  }
  if (it != recent_.end() && it->second.until <= now) it->second = {};  // an old entry starts afresh (it was found: no eviction ran)
  Recent& r = recent_[account_id];  // the latest state: a later change overwrites, never piles up
  if (ban) r.ban = ban;
  if (muted_until) r.muted_until = muted_until;
  r.until = now + std::chrono::seconds(60);
  for (auto& [ticket, e] : tickets_)
    if (e.account.id == account_id) apply(r, e.account);
}

void TicketStore::revoke(const std::string& ticket) {
  std::lock_guard lock(mu_);
  const auto it = tickets_.find(ticket);
  if (it == tickets_.end()) return;
  sodium_memzero(it->second.session_key.data(), it->second.session_key.size());
  tickets_.erase(it);
}

std::size_t TicketStore::size() const {
  std::lock_guard lock(mu_);
  return tickets_.size();
}


void TicketStore::track_nonces(bool on) {
  std::lock_guard lock(mu_);
  track_nonces_ = on;
}

void TicketStore::open_nonce(const std::string& nonce) {
  std::lock_guard lock(mu_);
  if (!nonce.empty()) open_nonces_.emplace(nonce, 0);
}

void TicketStore::close_nonce(const std::string& nonce) {
  std::lock_guard lock(mu_);
  open_nonces_.erase(nonce);
}

bool TicketStore::nonce_live(const std::string& nonce) const {
  std::lock_guard lock(mu_);
  return !track_nonces_ || open_nonces_.contains(nonce);
}

bool TicketStore::use_nonce(const std::string& nonce) {
  std::lock_guard lock(mu_);
  if (!track_nonces_) return true;
  const auto it = open_nonces_.find(nonce);
  if (it == open_nonces_.end() || it->second >= kMostTries) return false;
  ++it->second;
  return true;
}

NonceLease::NonceLease(TicketStore& store, std::string nonce) : store_(&store), nonce_(std::move(nonce)) { store_->open_nonce(nonce_); }

NonceLease::NonceLease(NonceLease&& o) noexcept : store_(o.store_), nonce_(std::move(o.nonce_)) { o.store_ = nullptr; }

NonceLease& NonceLease::operator=(NonceLease&& o) noexcept {
  if (this != &o) {
    release();
    store_ = o.store_;
    nonce_ = std::move(o.nonce_);
    o.store_ = nullptr;
  }
  return *this;
}

void NonceLease::release() {
  if (store_) store_->close_nonce(nonce_);
  store_ = nullptr;
}

}  // namespace ef::auth
