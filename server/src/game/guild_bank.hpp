// The guild bank (Phase 70), pure and unit-tested: a guild's shared slots and coin, what fits where, and the list
// of who put in and took out what. Every move is all or nothing. The game server checks ranks, moves the other side
// in the player's pack, and stores both in one transaction (db::Repository::apply_batch).
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace ef::game {

struct GuildBankStack {
  std::string item_id;
  int count = 1;
  bool operator==(const GuildBankStack&) const = default;
};

enum class GuildBankKind : std::uint8_t { ItemIn = 0, ItemOut = 1, CoinIn = 2, CoinOut = 3, Room = 4, Hall = 5 };  // Room (Phase 71): coin spent on more places; Hall (Phase 77): on a hall

struct GuildBankEntry {
  std::int64_t seq = 0;  // counts up within the guild
  std::int64_t at = 0;   // unix seconds
  std::string who;
  GuildBankKind kind = GuildBankKind::ItemIn;
  std::string item_id;      // items only
  std::uint64_t amount = 0;  // how many of the item, or copper
  bool operator==(const GuildBankEntry&) const = default;
};

// The most copper a guild bank holds: far beyond any fortune, and safe in the database's signed 64 bits.
inline constexpr std::uint64_t kGuildBankMaxCoin = 1'000'000'000'000'000'000ULL;

// Phase 71: what a rank may take out in a day (kNoLimit = as much as it likes), and what a member has taken today.
inline constexpr std::int64_t kNoLimit = -1;
struct GuildBankLimit {
  std::int64_t stacks = kNoLimit;
  std::int64_t coin = kNoLimit;
  bool operator==(const GuildBankLimit&) const = default;
};
struct GuildBankTaken {
  std::int64_t day = 0;  // guild_bank_day
  int stacks = 0;        // each time something is taken out counts as one, however much of a stack it was
  std::uint64_t coin = 0;
  bool operator==(const GuildBankTaken&) const = default;
};
// Days since 1970, UTC: the allowance is whole again at midnight UTC.
constexpr std::int64_t guild_bank_day(std::int64_t unix_seconds) { return unix_seconds / 86400; }

// Stacks by slot, as a guild's bank and a home's chests (homes.hpp) hold them: what GuildBank's put, peek and take do.
bool put_stacks(std::map<int, GuildBankStack>& items, std::string_view item_id, int count, int stack_max, int slots);
GuildBankStack peek_stack(const std::map<int, GuildBankStack>& items, int slot, std::string_view item_id, int count);
void take_stack(std::map<int, GuildBankStack>& items, int slot, int count);

struct GuildBank {
  std::uint64_t coin = 0;
  int rooms = 0;  // Phase 71: how many of social.guild.bank_more were bought
  std::map<int, GuildBankLimit> limits;          // by rank; a rank without one has no limit
  std::map<std::int64_t, GuildBankTaken> taken;  // by character; one from another day counts for nothing
  std::map<int, GuildBankStack> items;  // by slot; never an empty stack
  std::vector<GuildBankEntry> log;      // oldest first

  // Puts the whole stack in: first onto stacks of the same item, then into free slots below `slots`.
  // False, with nothing changed, when it does not all fit. `stack_max`: how many of the item make a full stack.
  bool put(std::string_view item_id, int count, int stack_max, int slots);
  // What `take` would hand over: the stack in `slot` if it still holds `item_id`, with `count` clamped to it
  // (0 = all of it). An empty result (count 0) when the slot holds something else, or nothing.
  GuildBankStack peek(int slot, std::string_view item_id, int count) const;
  void take(int slot, int count);

  bool put_coin(std::uint64_t amount);   // false when it would hold too much
  bool take_coin(std::uint64_t amount);  // false when it holds less

  // What `who`, of `rank`, may still take out today; kNoLimit when nothing holds them back.
  GuildBankLimit left_today(int rank, std::int64_t who, std::int64_t day) const;
  // Counts what was taken against today, and forgets the days before it.
  void took(std::int64_t who, std::int64_t day, int stacks, std::uint64_t amount);

  // Notes a move, keeping the newest `keep`. A run of the same person moving the same thing the same way within
  // a minute is one line, so that emptying a bag does not push everything else off the list.
  void note(std::int64_t at, std::string_view who, GuildBankKind kind, std::string_view item_id, std::uint64_t amount, int keep);
};

}  // namespace ef::game
