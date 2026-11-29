#include "auth/tickets.hpp"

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
    if (it->second.expires <= now) it = tickets_.erase(it);
    else ++it;
  }
}

TicketStore::Issued TicketStore::issue(const db::AccountRecord& account, const std::string& session_nonce, Clock::time_point now) {
  std::lock_guard lock(mu_);
  if (tickets_.size() >= kMaxTickets / 2) purge_expired_locked(now);
  if (tickets_.size() >= kMaxTickets) tickets_.erase(tickets_.begin());  // hard cap under abuse
  Issued out{random_hex_token(), net::random_session_key()};
  db::AccountRecord copy = account;
  // Changes stored in the last minute: this account may have been read before one of them landed.
  if (auto r = recent_.find(account.id); r != recent_.end()) {
    std::erase_if(r->second, [&](const Change& c) { return c.until <= now; });
    for (const auto& c : r->second) c.apply(copy);
    if (r->second.empty()) recent_.erase(r);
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

void TicketStore::update_account(std::int64_t account_id, const std::function<void(db::AccountRecord&)>& change) {
  std::lock_guard lock(mu_);
  const auto now = Clock::now();
  auto& list = recent_[account_id];
  std::erase_if(list, [&](const Change& c) { return c.until <= now; });
  list.push_back({change, now + std::chrono::seconds(60)});
  if (recent_.size() > kMaxTickets)  // bounded: drop what has run out everywhere (never a live change)
    for (auto it = recent_.begin(); it != recent_.end();) {
      std::erase_if(it->second, [&](const Change& c) { return c.until <= now; });
      it = it->second.empty() ? recent_.erase(it) : std::next(it);
    }
  for (auto& [ticket, e] : tickets_)
    if (e.account.id == account_id) change(e.account);
}

std::size_t TicketStore::size() const {
  std::lock_guard lock(mu_);
  return tickets_.size();
}

}  // namespace ef::auth
