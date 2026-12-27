#include "game/guild_bank.hpp"

#include <algorithm>

namespace ef::game {

bool GuildBank::put(std::string_view item_id, int count, int stack_max, int slots) {
  if (count <= 0 || item_id.empty()) return false;
  stack_max = std::max(1, stack_max);
  std::map<int, GuildBankStack> next = items;
  for (auto& [slot, s] : next) {
    if (count == 0) break;
    if (s.item_id != item_id || s.count >= stack_max) continue;
    const int n = std::min(count, stack_max - s.count);
    s.count += n;
    count -= n;
  }
  for (int slot = 0; slot < slots && count > 0; ++slot) {
    if (next.contains(slot)) continue;
    const int n = std::min(count, stack_max);
    next.emplace(slot, GuildBankStack{std::string(item_id), n});
    count -= n;
  }
  if (count > 0) return false;
  items = std::move(next);
  return true;
}

GuildBankStack GuildBank::peek(int slot, std::string_view item_id, int count) const {
  const auto it = items.find(slot);
  if (it == items.end() || it->second.item_id != item_id) return {"", 0};
  return {it->second.item_id, count <= 0 ? it->second.count : std::min(count, it->second.count)};
}

void GuildBank::take(int slot, int count) {
  const auto it = items.find(slot);
  if (it == items.end() || count <= 0) return;
  it->second.count -= count;
  if (it->second.count <= 0) items.erase(it);
}

bool GuildBank::put_coin(std::uint64_t amount) {
  if (coin > kGuildBankMaxCoin || amount > kGuildBankMaxCoin - coin) return false;
  coin += amount;
  return true;
}

bool GuildBank::take_coin(std::uint64_t amount) {
  if (amount > coin) return false;
  coin -= amount;
  return true;
}

void GuildBank::note(std::int64_t at, std::string_view who, GuildBankKind kind, std::string_view item_id, std::uint64_t amount, int keep) {
  const std::int64_t seq = log.empty() ? 1 : log.back().seq + 1;
  if (!log.empty()) {
    const GuildBankEntry& last = log.back();
    if (last.who == who && last.kind == kind && last.item_id == item_id && at >= last.at && at - last.at <= 60 &&
        amount <= kGuildBankMaxCoin && last.amount <= kGuildBankMaxCoin - amount) {
      amount += last.amount;
      log.pop_back();  // told again under a new number, so the stored list follows
    }
  }
  log.push_back({seq, at, std::string(who), kind, std::string(item_id), amount});
  const auto most = static_cast<std::size_t>(std::max(1, keep));
  if (log.size() > most) log.erase(log.begin(), log.end() - static_cast<std::ptrdiff_t>(most));
}

}  // namespace ef::game
