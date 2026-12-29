// Guild halls (Phase 77), pure and unit-tested: which halls there are, what they cost and add to the guild's bank, the
// trophies a guild may win and stand in its hall, and crests. content/halls.json (tools/gen_halls.py). Who comes and goes is
// the game server's (game_server_halls.cpp); a guild's own share of it is in Guild (guilds.hpp).
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "game/events.hpp"

namespace ef::game {

struct Content;
struct NpcDef;
struct ZoneDef;

// The way out of a hall: its zone line's id. It leads nowhere by itself (the game server knows where each came from).
inline constexpr const char* kHallExit = "hall_exit";
// The most places a guild's bank has, hall and all: what GuildBankWindow carries.
inline constexpr int kGuildBankMostPlaces = 240;
inline constexpr int kMostTrophies = 64;

struct HallPlinth {
  float x = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
};

struct HallDef {
  std::string id;
  std::string name;
  std::string text;
  std::uint64_t cost = 0;  // copper, out of the guild bank
  int places = 0;          // more in the guild bank than what was bought there
  std::shared_ptr<const ZoneDef> room;  // the zone every guild's copy is made from
  std::vector<HallPlinth> plinths;
  std::vector<NpcDef> npcs;
};

struct TrophyDef {
  std::string id;
  std::string name;
  std::string text;
  std::vector<std::string> mobs;  // won with any of these slain ...
  bool by_event = false;          // ... or, instead, with a world event of this kind won
  EventKind event = EventKind::March;
};

struct HallRules {
  int visitors = 60;           // the most in one hall at a time
  float empty_seconds = 60.0f;  // how long an empty hall is kept as it is
  int most_guests_listed = 24;
};

struct HallContent {
  HallRules rules;
  std::vector<HallDef> halls;  // in the order they are bought in
  std::vector<TrophyDef> trophies;
  int patterns = 0;  // how many of each a crest may be made of
  int symbols = 0;
  int colours = 0;
  // `tier`: 0 = none, 1 = the first of `halls`.
  const HallDef* hall(int tier) const { return tier >= 1 && tier <= static_cast<int>(halls.size()) ? &halls[static_cast<std::size_t>(tier) - 1] : nullptr; }
  const TrophyDef* trophy(std::string_view id) const;
  const TrophyDef* trophy_for_mob(std::string_view mob) const;
  const TrophyDef* trophy_for_event(EventKind kind) const;
};

// A crest in one number: bits 0-3 the pattern, 4-9 the symbol, 10-13 the field's colour, 14-17 the pattern's, 18-21 the
// symbol's, and bit 31 for "there is one". 0 = none.
struct Crest {
  int pattern = 0;
  int symbol = 0;
  int field = 0;
  int second = 0;
  int mark = 0;
};
std::uint32_t pack_crest(const Crest& c);
Crest unpack_crest(std::uint32_t crest);
bool crest_allowed(const HallContent& c, std::uint32_t crest);

struct GuildTrophy {
  std::string id;
  std::string who;
  std::int64_t at = 0;  // unix seconds
  int place = 0;        // the plinth it stands on, from 1; 0 = put away
  bool operator==(const GuildTrophy&) const = default;
};

// A guild's hall and what goes with it.
struct GuildHall {
  int tier = 0;  // 0 = none, 1 = HallContent::halls[0], ...
  bool open = false;
  std::uint32_t crest = 0;
  std::vector<GuildTrophy> trophies;  // in the order they were won
  const GuildTrophy* find(std::string_view id) const;
  // The first of its kind goes onto the first empty plinth of `plinths`. False: it has one already.
  bool win(std::string_view id, std::string_view who, std::int64_t at, int plinths);
  // Everything put away goes onto what plinths are empty.
  void fill(int plinths);
  // Stands it on plinth `place` (from 1; 0 = away); what stood there is put away. False, with nothing changed: no such trophy
  // or plinth.
  bool stand(std::string_view id, int place, int plinths);
};

// A guild's own copy of a hall: the room itself, under another id and name. Its people are the content's (they outlive it).
std::unique_ptr<ZoneDef> hall_zone(const HallDef& h, std::string id, std::string name);

}  // namespace ef::game
