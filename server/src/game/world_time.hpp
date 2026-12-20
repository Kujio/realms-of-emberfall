// The world's clock and weather (Phase 24), pure and unit-tested. Game time runs on real time
// (unix seconds) at rules.json world.real_ms_per_game_minute, so it needs no saving, every zone and
// every restart agrees on it, and a GM can shift it with an offset. A zone's weather is a pure
// function of its climate, its id and the game time: the day is cut into spells of
// climate.spell_minutes, and each spell's kind and strength come from a hash of (zone, spell), picked
// by the climate's odds. So weather needs no state either, and neighbouring zones differ.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ef::game {

inline constexpr int kMinutesPerDay = 24 * 60;

// One kind of weather a climate can roll, and how likely it is (weights need not sum to anything).
struct WeatherOdds {
  std::string kind;
  int weight = 0;
};

// A climate (rules.json world.climates): how long a spell of weather lasts and what it may be.
struct Climate {
  std::string id;
  int spell_minutes = 180;  // game minutes per spell of weather
  std::vector<WeatherOdds> odds;
};

// rules.json "world".
struct WorldRules {
  int real_ms_per_game_minute = 3000;  // 3 s: a game hour is 3 real minutes, a day 72
  int epoch_minute = 0;                // the clock at unix time 0, in game minutes (where in the day it began)
  int dawn_minute = 6 * 60;            // night ends (for /time; the client draws its own sky)
  int dusk_minute = 20 * 60;           // night begins
  std::vector<std::string> weather_kinds;                      // "clear" first; the rest any order
  std::vector<Climate> climates;                               // by id
  std::vector<std::pair<std::string, std::string>> biomes;     // zone biome -> climate id
  const Climate* find_climate(std::string_view id) const;
  // The climate a zone with this biome has by default ("" if the biome has none).
  std::string climate_for_biome(std::string_view biome) const;
  bool known_kind(std::string_view kind) const;
};

// Game minutes since the world began at unix time `unix_seconds` (offset by a GM's shift in game
// minutes). Never negative.
std::int64_t game_minutes(std::int64_t unix_seconds, const WorldRules& w, std::int64_t offset_minutes = 0);
inline int minute_of_day(std::int64_t total) { return static_cast<int>(total % kMinutesPerDay); }
inline std::int64_t day_of(std::int64_t total) { return total / kMinutesPerDay; }
bool is_night(int minute, const WorldRules& w);
// Phase 58: how far through the night it is at `minute` (0 at dusk .. 1 at dawn; 0 by day).
float night_part(int minute, const WorldRules& w);

// "7:05 AM", "12:00 PM", "12:30 AM".
std::string clock_text(int minute);

struct Weather {
  std::string kind;  // "" = none (no climate: indoors)
  int strength = 0;  // 0..100; 0 for "clear"
  bool operator==(const Weather&) const = default;
};

// The weather of the zone `zone_id` with climate `c` at game minute `total`.
Weather weather_at(const Climate& c, std::string_view zone_id, std::int64_t total);
// Which spell of weather `total` falls in (a change of spell is when the weather may change).
inline std::int64_t weather_spell(const Climate& c, std::int64_t total) { return total / (c.spell_minutes > 0 ? c.spell_minutes : 1); }

// The sky in words for /time: "The sky is clear.", "It is raining.", "A storm rages." ...
std::string weather_text(const Weather& w);

}  // namespace ef::game
