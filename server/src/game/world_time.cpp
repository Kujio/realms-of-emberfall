#include "game/world_time.hpp"

#include <algorithm>

namespace ef::game {

namespace {

// FNV-1a over the zone id, mixed with the spell number by splitmix64: the same on every platform.
std::uint64_t mix(std::string_view zone_id, std::int64_t spell, std::uint64_t salt) {
  std::uint64_t h = 1469598103934665603ULL;
  for (const char ch : zone_id) {
    h ^= static_cast<unsigned char>(ch);
    h *= 1099511628211ULL;
  }
  std::uint64_t x = h ^ (static_cast<std::uint64_t>(spell) * 0x9E3779B97F4A7C15ULL) ^ salt;
  x += 0x9E3779B97F4A7C15ULL;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
  return x ^ (x >> 31);
}

}  // namespace

const Climate* WorldRules::find_climate(std::string_view id) const {
  for (const Climate& c : climates)
    if (c.id == id) return &c;
  return nullptr;
}

std::string WorldRules::climate_for_biome(std::string_view biome) const {
  for (const auto& [b, c] : biomes)
    if (b == biome) return c;
  return {};
}

bool WorldRules::known_kind(std::string_view kind) const {
  return std::find(weather_kinds.begin(), weather_kinds.end(), kind) != weather_kinds.end();
}

std::int64_t game_minutes(std::int64_t unix_seconds, const WorldRules& w, std::int64_t offset_minutes) {
  const std::int64_t per = std::max(1, w.real_ms_per_game_minute);
  const std::int64_t secs = std::max<std::int64_t>(0, unix_seconds);
  // Whole seconds into minutes without overflow for any realistic clock (unix seconds x 1000 fits easily).
  const std::int64_t total = secs * 1000 / per + w.epoch_minute + offset_minutes;
  return std::max<std::int64_t>(0, total);
}

bool is_night(int minute, const WorldRules& w) {
  const int m = ((minute % kMinutesPerDay) + kMinutesPerDay) % kMinutesPerDay;
  return m < w.dawn_minute || m >= w.dusk_minute;  // content checks 0 <= dawn < dusk < 1440
}

float night_part(int minute, const WorldRules& w) {
  if (!is_night(minute, w)) return 0.0f;
  const int m = ((minute % kMinutesPerDay) + kMinutesPerDay) % kMinutesPerDay;
  const int since = (m - w.dusk_minute + kMinutesPerDay) % kMinutesPerDay;
  const int length = (w.dawn_minute - w.dusk_minute + kMinutesPerDay) % kMinutesPerDay;
  return length > 0 ? std::min(1.0f, static_cast<float>(since) / static_cast<float>(length)) : 0.0f;
}

std::string clock_text(int minute) {
  const int m = ((minute % kMinutesPerDay) + kMinutesPerDay) % kMinutesPerDay;
  const int h24 = m / 60;
  const int mm = m % 60;
  const int h12 = h24 % 12 == 0 ? 12 : h24 % 12;
  std::string out = std::to_string(h12) + ":";
  if (mm < 10) out += '0';
  out += std::to_string(mm);
  out += h24 < 12 ? " AM" : " PM";
  return out;
}

Weather weather_at(const Climate& c, std::string_view zone_id, std::int64_t total) {
  int sum = 0;
  for (const WeatherOdds& o : c.odds) sum += std::max(0, o.weight);
  if (sum <= 0) return {"clear", 0};
  const std::int64_t spell = weather_spell(c, total);
  const std::uint64_t pick = mix(zone_id, spell, 0x5EA7) % static_cast<std::uint64_t>(sum);
  std::uint64_t acc = 0;
  std::string kind = "clear";
  for (const WeatherOdds& o : c.odds) {
    acc += static_cast<std::uint64_t>(std::max(0, o.weight));
    if (pick < acc) {
      kind = o.kind;
      break;
    }
  }
  if (kind == "clear") return {kind, 0};
  const int strength = 35 + static_cast<int>(mix(zone_id, spell, 0x57E6) % 66);  // 35..100
  return {kind, strength};
}

std::string weather_text(const Weather& w) {
  const bool hard = w.strength >= 75;
  if (w.kind.empty()) return "You cannot see the sky from here.";
  if (w.kind == "clear") return "The sky is clear.";
  if (w.kind == "overcast") return "Clouds cover the sky.";
  if (w.kind == "rain") return hard ? "It is raining hard." : "It is raining.";
  if (w.kind == "storm") return "A storm rages overhead.";
  if (w.kind == "snow") return hard ? "Snow is falling thickly." : "Snow is falling.";
  if (w.kind == "blizzard") return "A blizzard howls around you.";
  if (w.kind == "mist") return "A mist hangs in the air.";
  if (w.kind == "ashfall") return "Ash drifts down from the sky.";
  return "The weather is " + w.kind + ".";
}

}  // namespace ef::game
