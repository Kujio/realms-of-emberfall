// GameServer, Phase 70: the guild bank, kept by every banker. The rules of what fits are pure (guild_bank.hpp); this
// file checks who may, moves both sides at once on the game thread, and stores them in one transaction
// (flush_item_saves), so an item or a coin is in a pack or in the guild's bank, never both and never neither.
#include <algorithm>

#include <spdlog/spdlog.h>

#include "game/game_server.hpp"
#include "game/rules.hpp"

namespace ef::game {

namespace {
std::int64_t unix_now() { return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(); }

// How the wire says "no limit".
constexpr std::uint16_t kUnlimitedStacks = 0xFFFF;
constexpr std::uint64_t kUnlimitedCoin = ~std::uint64_t{0};
std::uint16_t wire_stacks(std::int64_t n) { return n < 0 ? kUnlimitedStacks : static_cast<std::uint16_t>(std::min<std::int64_t>(n, kUnlimitedStacks - 1)); }
std::uint64_t wire_coin(std::int64_t n) { return n < 0 ? kUnlimitedCoin : static_cast<std::uint64_t>(n); }

std::string stack_text(const ItemDef& d, int count) { return (count > 1 ? std::to_string(count) + " x " : std::string()) + d.name; }
}  // namespace

bool GameServer::guild_bank_holds(const Guild& g) const {
  if (g.bank.coin > 0) return true;
  if (g.hall.tier > 0 && !g.room.empty()) return true;  // Phase 86
  // Something whose item is no longer in the game can never be taken out, so it does not count.
  return std::any_of(g.bank.items.begin(), g.bank.items.end(), [&](const auto& kv) { return content_.find_item(kv.second.item_id) != nullptr; });
}

Guild* GameServer::guild_bank_for(Session& s, Zone& z, GuildPerm perm) {
  if (!z.at_banker(s.entity, *this)) return nullptr;
  if (!guilds_loaded_) return system_to(s, "Guilds are still being set up. Try again in a moment."), nullptr;
  Guild* g = guilds_.of(s.char_id);
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild)), nullptr;
  const GuildMember* me = g->member(s.char_id);
  if (!me || !guild_allows(content_.social, me->rank, perm)) {
    system_to(s, perm == GuildPerm::BankDeposit ? "Your guild rank may not put anything into the guild bank."
                                                : "Your guild rank may not take anything out of the guild bank.");
    return nullptr;
  }
  // While a change to the guild is being stored (it may be ending, or this member leaving) nothing moves.
  if (guild_busy(s, g->id)) return nullptr;
  return g;
}

Guild* GameServer::guild_bank_led_by(Session& s, Zone& z) {
  Guild* g = guild_bank_for(s, z, GuildPerm::BankWithdraw);
  if (!g) return nullptr;
  if (g->member(s.char_id)->rank != 0) return system_to(s, "Only the guild's leader may do that."), nullptr;
  return g;
}

void GameServer::send_guild_bank(Session& s) {
  proto::GuildBankWindow w;
  const Guild* g = guilds_.of(s.char_id);
  if (!g) {
    send(s.peer, w);  // in none (any more): the page says so, and fills if they join one while they look
    return;
  }
  w.guild_id = static_cast<std::uint32_t>(std::clamp<std::int64_t>(g->id, 0, 0xFFFFFFFFLL));
  w.coin = g->bank.coin;
  w.slots = static_cast<std::uint8_t>(guild_places(*g));
  const HallDef* hall = content_.halls.hall(g->hall.tier);  // Phase 77
  const int vault = hall ? hall->places : 0;
  w.hall_slots = static_cast<std::uint8_t>(std::clamp(vault, 0, 255));
  const std::int64_t now = unix_now();
  w.day_left = static_cast<std::uint32_t>(86400 - now % 86400);
  w.left_stacks = kUnlimitedStacks;
  w.left_coin = kUnlimitedCoin;
  if (const GuildMember* me = g->member(s.char_id)) {
    w.may_deposit = guild_allows(content_.social, me->rank, GuildPerm::BankDeposit);
    w.may_withdraw = guild_allows(content_.social, me->rank, GuildPerm::BankWithdraw);
    w.leads = me->rank == 0;
    const GuildBankLimit left = g->bank.left_today(me->rank, me->char_id, guild_bank_day(now));
    w.left_stacks = wire_stacks(left.stacks);
    w.left_coin = wire_coin(left.coin);
  }
  if (const auto* next = content_.social.guild_bank_next(g->bank.rooms)) {
    w.next_slots = static_cast<std::uint8_t>(std::clamp(next->slots + vault, 1, kGuildBankMostPlaces));
    w.next_cost = next->cost;
  }
  for (int rank = 1; rank < static_cast<int>(content_.social.guild_ranks.size()); ++rank) {
    if (!guild_allows(content_.social, rank, GuildPerm::BankWithdraw)) continue;
    const auto it = g->bank.limits.find(rank);
    const GuildBankLimit l = it == g->bank.limits.end() ? GuildBankLimit{} : it->second;
    w.limits.push_back({static_cast<std::uint8_t>(rank), rank_name(content_.social, rank), wire_stacks(l.stacks), wire_coin(l.coin)});
  }
  for (const auto& [slot, it] : g->bank.items) {
    if (w.items.size() >= static_cast<std::size_t>(kGuildBankMostPlaces)) break;  // what the message carries
    w.items.push_back({static_cast<std::uint8_t>(std::clamp(slot, 0, 255)), it.item_id, static_cast<std::uint16_t>(std::clamp(it.count, 1, 65535))});
  }
  constexpr std::size_t kShown = 100;  // all that is kept (social.guild.bank_log)
  for (auto it = g->bank.log.rbegin(); it != g->bank.log.rend() && w.log.size() < kShown; ++it)
    w.log.push_back({static_cast<std::uint32_t>(std::clamp<std::int64_t>(now - it->at, 0, 0xFFFFFFFFLL)), it->who, static_cast<std::uint8_t>(it->kind),
                     it->item_id, it->amount});
  send(s.peer, w);
}

void GameServer::guild_bank_changed(Session& s, Guild& g) {
  pending_banks_.insert(g.id);
  mark_dirty(s);
  flush_item_saves();
  // Everyone of the guild who has its page open sees the change.
  for (const auto& m : g.members) {
    Session* ms = in_world_by_char(m.char_id);
    if (!ms || !ms->guild_bank_open) continue;
    const Zone* mz = zone_for(*ms);
    if (mz && mz->is_banking(ms->entity)) send_guild_bank(*ms);
    else ms->guild_bank_open = false;  // they walked away from the banker
  }
}

void GameServer::handle(Session& s, const proto::GuildBankOpen& m) {
  Zone* z = world_action(s, "guild bank in wrong state");
  if (!z) return;
  s.guild_bank_open = false;
  if (!m.open || !z->at_banker(s.entity, *this)) return;
  if (!guilds_loaded_) return system_to(s, "Guilds are still being set up. Try again in a moment.");
  s.guild_bank_open = true;
  send_guild_bank(s);
}

void GameServer::handle(Session& s, const proto::GuildBankMove& m) {
  Zone* z = item_action(s, "guild bank in wrong state");
  if (!z) return;
  Guild* g = guild_bank_for(s, *z, m.deposit ? GuildPerm::BankDeposit : GuildPerm::BankWithdraw);
  if (!g) return;
  const ItemDef* d = content_.find_item(m.item_id);
  if (!d) return system_to(s, "That item no longer exists.");
  GuildBankStack moved;
  if (m.deposit) {
    // Its place in the bank is made first; the pack is touched only once there is one.
    GuildBank next = g->bank;
    const int have = z->can_bank_for_guild(s.entity, m.slot, m.item_id, *this);
    if (have <= 0) return;  // told why
    moved = {d->id, m.count == 0 ? have : std::min<int>(m.count, have)};
    if (!next.put(moved.item_id, moved.count, d->stack, guild_places(*g))) return system_to(s, "The guild bank has no room for that.");
    if (!z->take_for_guild(s.entity, m.slot, moved.count)) return;
    g->bank = std::move(next);
  } else {
    moved = g->bank.peek(m.slot, m.item_id, m.count);
    if (moved.count <= 0) {
      system_to(s, "That is no longer in the guild bank.");
      return send_guild_bank(s);
    }
    const std::int64_t day = guild_bank_day(unix_now());  // (counted against the day that allowed it)
    if (g->bank.left_today(g->member(s.char_id)->rank, s.char_id, day).stacks == 0)
      return system_to(s, "You have taken out all that your rank may take today.");
    if (!z->give_from_auction(s.entity, {moved.item_id, moved.count, 0}, 0, *this)) return;  // told why (no room, lore)
    g->bank.take(m.slot, moved.count);
    g->bank.took(s.char_id, day, 1, 0);
  }
  g->bank.note(unix_now(), s.char_name, m.deposit ? GuildBankKind::ItemIn : GuildBankKind::ItemOut, moved.item_id,
               static_cast<std::uint64_t>(moved.count), content_.social.guild_bank_log);
  system_to(s, (m.deposit ? "You put " : "You take ") + stack_text(*d, moved.count) + (m.deposit ? " into" : " from") + " the guild bank.");
  guild_bank_changed(s, *g);
}

void GameServer::handle(Session& s, const proto::GuildBankCoin& m) {
  Zone* z = item_action(s, "guild bank in wrong state");
  if (!z) return;
  Guild* g = guild_bank_for(s, *z, m.deposit ? GuildPerm::BankDeposit : GuildPerm::BankWithdraw);
  if (!g || m.amount == 0) return;
  PlayerEntity* p = z->find(s.entity);
  if (!p) return;
  if (m.deposit) {
    if (p->coin < m.amount) return system_to(s, "You do not carry that much.");
    if (!g->bank.put_coin(m.amount)) return system_to(s, "The guild bank cannot hold any more coin.");
    z->take_coin(s.entity, m.amount);
  } else {
    const std::int64_t day = guild_bank_day(unix_now());
    const std::int64_t left = g->bank.left_today(g->member(s.char_id)->rank, s.char_id, day).coin;
    if (left != kNoLimit && m.amount > static_cast<std::uint64_t>(left))
      return system_to(s, left == 0 ? "You have taken out all the coin that your rank may take today."
                                    : "Your rank may take out only " + format_coin(static_cast<std::uint64_t>(left)) + " more today.");
    if (!g->bank.take_coin(m.amount)) {
      system_to(s, "The guild bank does not hold that much.");
      return send_guild_bank(s);
    }
    g->bank.took(s.char_id, day, 0, m.amount);
    z->add_coin(s.entity, m.amount, *this);
  }
  g->bank.note(unix_now(), s.char_name, m.deposit ? GuildBankKind::CoinIn : GuildBankKind::CoinOut, "", m.amount, content_.social.guild_bank_log);
  system_to(s, (m.deposit ? "You put " : "You take ") + format_coin(m.amount) + (m.deposit ? " into" : " from") + " the guild bank.");
  guild_bank_changed(s, *g);
}

void GameServer::handle(Session& s, const proto::GuildBankRoom& m) {
  Zone* z = item_action(s, "guild bank in wrong state");
  if (!z) return;
  Guild* g = guild_bank_led_by(s, *z);
  if (!g) return;
  const auto* next = content_.social.guild_bank_next(g->bank.rooms);
  if (!next) return system_to(s, "The guild bank is as large as it can be.");
  // What they saw offered: a second click, or an old page, does not buy the next size too.
  const int places = guild_places(*g) - content_.social.guild_bank_places(g->bank.rooms) + next->slots;  // (with the hall's)
  if (places != m.slots) return send_guild_bank(s);
  if (!g->bank.take_coin(next->cost)) return system_to(s, "The guild bank does not hold the " + format_coin(next->cost) + " that more room costs.");
  ++g->bank.rooms;
  g->bank.note(unix_now(), s.char_name, GuildBankKind::Room, "", next->cost, content_.social.guild_bank_log);
  guild_broadcast(*g, s.char_name + " has bought more room for the guild bank: it now has " + std::to_string(places) + " places.");
  guild_bank_changed(s, *g);
}

void GameServer::handle(Session& s, const proto::GuildBankLimit& m) {
  Zone* z = item_action(s, "guild bank in wrong state");
  if (!z) return;
  Guild* g = guild_bank_led_by(s, *z);
  if (!g) return;
  if (m.rank == 0 || m.rank >= content_.social.guild_ranks.size() || !guild_allows(content_.social, m.rank, GuildPerm::BankWithdraw))
    return system_to(s, "That rank takes nothing out of the guild bank.");
  if (m.coin != kUnlimitedCoin && m.coin > kGuildBankMaxCoin) return system_to(s, "That is more than a guild bank can hold.");
  const GuildBankLimit l{m.stacks == kUnlimitedStacks ? kNoLimit : m.stacks, m.coin == kUnlimitedCoin ? kNoLimit : static_cast<std::int64_t>(m.coin)};
  if (l == GuildBankLimit{}) g->bank.limits.erase(m.rank);
  else g->bank.limits[m.rank] = l;
  const std::string& name = rank_name(content_.social, m.rank);
  if (l == GuildBankLimit{}) {
    system_to(s, name + ": no limit on what may be taken out in a day.");
  } else {
    system_to(s, name + ": " + (l.stacks == kNoLimit ? "any number of stacks" : std::to_string(l.stacks) + (l.stacks == 1 ? " stack" : " stacks")) + " and " +
                     (l.coin == kNoLimit ? "any amount of coin" : format_coin(static_cast<std::uint64_t>(l.coin))) + " a day.");
  }
  guild_bank_changed(s, *g);
}

}  // namespace ef::game
