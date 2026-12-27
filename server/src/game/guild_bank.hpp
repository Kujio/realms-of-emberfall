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

enum class GuildBankKind : std::uint8_t { ItemIn = 0, ItemOut = 1, CoinIn = 2, CoinOut = 3 };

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

struct GuildBank {
  std::uint64_t coin = 0;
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

  // Notes a move, keeping the newest `keep`. A run of the same person moving the same thing the same way within
  // a minute is one line, so that emptying a bag does not push everything else off the list.
  void note(std::int64_t at, std::string_view who, GuildBankKind kind, std::string_view item_id, std::uint64_t amount, int keep);
};

}  // namespace ef::game
