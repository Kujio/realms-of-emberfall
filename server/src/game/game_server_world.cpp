// GameServer, Phase 24: the world's clock and weather. The rules are pure (world_time.hpp); here the server
// tells each player the time and their zone's weather when they enter, at every game hour, and when the
// weather changes, and answers /time and the GM's /gm time and /gm weather.
#include <algorithm>
#include <charconv>
#include <chrono>
#include <limits>
#include <optional>
#include <unordered_set>

#include <spdlog/spdlog.h>

#include "game/game_server.hpp"

namespace ef::game {

namespace {

std::int64_t unix_now() {
  return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string lower(std::string_view s) {
  std::string out(s);
  for (char& c : out)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return out;
}

std::optional<int> small_int(std::string_view s) {
  int v = 0;
  if (s.empty() || s.size() > 3) return std::nullopt;
  const auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
  if (ec != std::errc() || p != s.data() + s.size()) return std::nullopt;
  return v;
}

// "19", "7:30", "07:05" -> the minute of the day; anything else (or out of range) -> nothing.
std::optional<int> read_clock(std::string_view s) {
  const std::size_t colon = s.find(':');
  const auto h = small_int(s.substr(0, colon));
  if (!h || *h < 0 || *h > 23) return std::nullopt;
  if (colon == std::string_view::npos) return *h * 60;
  const std::string_view mm = s.substr(colon + 1);
  const auto m = small_int(mm);
  if (mm.size() != 2 || !m || *m < 0 || *m > 59) return std::nullopt;
  return *h * 60 + *m;
}

}  // namespace

std::int64_t GameServer::game_now() const {
  return game_minutes(frozen_unix_.value_or(unix_now()) + wall_offset_, content_.rules.world, clock_offset_minutes_);
}

Weather GameServer::zone_weather(const ZoneDef& zd, std::int64_t total) const {
  if (const auto it = weather_override_.find(zd.id); it != weather_override_.end()) return it->second;
  if (zd.climate.empty()) return {};
  const Climate* c = content_.rules.world.find_climate(zd.climate);
  return c ? weather_at(*c, zd.id, total) : Weather{};
}

void GameServer::send_world_time(const Session& s, const ZoneDef& zd, std::int64_t total, bool fade) {
  // What the zone's players were last told, so a newcomer sees the same sky until the next change is announced.
  auto it = zone_weather_.find(zd.id);
  if (it == zone_weather_.end()) it = zone_weather_.emplace(zd.id, zone_weather(zd, total)).first;
  proto::WorldTime m;
  m.day = static_cast<std::uint32_t>(std::clamp<std::int64_t>(day_of(total), 0, std::numeric_limits<std::uint32_t>::max()));
  m.minute = static_cast<std::uint16_t>(minute_of_day(total));
  m.ms_per_minute = static_cast<std::uint16_t>(std::clamp(content_.rules.world.real_ms_per_game_minute, 1, 65535));
  m.weather = it->second.kind;
  m.strength = static_cast<std::uint8_t>(std::clamp(it->second.strength, 0, 100));
  m.fade = fade;
  send(s.peer, m);
}

void GameServer::world_time_tick() {
  const std::int64_t total = game_now();
  const std::int64_t hour = total / 60;
  const bool jumped = clock_dirty_;  // a GM moved the clock: everything shows at once, nothing fades
  const bool resync = hour != clock_hour_ || jumped;
  clock_hour_ = hour;
  clock_dirty_ = false;
  std::unordered_set<std::string> changed;
  const bool night = is_night(minute_of_day(total), content_.rules.world);
  const float part = night_part(minute_of_day(total), content_.rules.world);
  for (const auto& [id, zone] : zones_) {
    zone->set_night(night);  // Phase 36: townsfolk go indoors at dusk, the night watch comes out
    zone->set_night_part(part);  // Phase 58: late in it, a camp's watch nods off now and then
    zone->set_day(day_of(total));  // Phase 46: the hawkers' goods of the day
    const Weather now = zone_weather(zone->def(), total);
    const auto it = zone_weather_.find(id);
    if (it == zone_weather_.end()) {
      zone_weather_.emplace(id, now);  // nobody here was told anything yet
    } else if (it->second != now) {
      spdlog::debug("zone '{}': weather {} -> {} ({})", id, it->second.kind, now.kind, now.strength);
      it->second = now;
      changed.insert(id);
    }
  }
  std::erase_if(zone_weather_, [&](const auto& e) { return !zones_.contains(e.first); });
  if (!resync && changed.empty()) return;
  for (const auto& [peer, s] : sessions_) {
    if (s.state != State::InWorld || s.closing || s.lingering) continue;
    const bool weather_changed = changed.contains(s.zone_id);
    if (!resync && !weather_changed) continue;
    const bool fade = weather_changed && !jumped;
    if (const auto z = zones_.find(s.zone_id); z != zones_.end()) send_world_time(s, z->second->def(), total, fade);
  }
}

void GameServer::time_command(Session& s) {
  const std::int64_t total = game_now();
  const int minute = minute_of_day(total);
  Weather w;
  if (const auto z = zones_.find(s.zone_id); z != zones_.end()) {
    const auto it = zone_weather_.find(s.zone_id);
    w = it != zone_weather_.end() ? it->second : zone_weather(z->second->def(), total);
  }
  const std::string when = is_night(minute, content_.rules.world) ? " (night)" : "";
  system_to(s, "It is " + clock_text(minute) + when + ", day " + std::to_string(day_of(total)) + " of the world. " + weather_text(w));
}

void GameServer::gm_time(Session& s, const Command& c) {
  const std::string arg = lower(c.arg(1));
  const std::int64_t before = game_now();
  if (arg == "reset") {
    clock_offset_minutes_ = 0;
  } else if (const auto want = read_clock(arg)) {
    // Always forward to that time (today's or tomorrow's), so the day count never runs backwards.
    clock_offset_minutes_ += (*want - minute_of_day(before) + kMinutesPerDay) % kMinutesPerDay;
  } else {
    return system_to(s, "Usage: /gm time H[:MM] (0-23, moves the clock forward to it) | reset");
  }
  clock_dirty_ = true;
  const std::int64_t now = game_now();
  audit(s, "time", "world", clock_text(minute_of_day(now)) + " (offset " + std::to_string(clock_offset_minutes_) + " min)");
  system_to(s, "The world's clock now reads " + clock_text(minute_of_day(now)) + ", day " + std::to_string(day_of(now)) + ".");
}

void GameServer::gm_weather(Session& s, const Command& c) {
  const auto z = zones_.find(s.zone_id);
  if (z == zones_.end()) return;
  const ZoneDef& zd = z->second->def();
  const std::string kind = lower(c.arg(1));
  const auto& W = content_.rules.world;
  if (kind == "auto" || kind == "reset") {
    weather_override_.erase(zd.id);
  } else if (W.known_kind(kind)) {
    if (zd.climate.empty() && (zd.kind == "dungeon" || zd.has_dungeon)) return system_to(s, "There is no sky in " + zd.name + ".");
    const auto strength = small_int(c.arg(2));
    if (!c.arg(2).empty() && (!strength || *strength < 0 || *strength > 100)) return system_to(s, "Strength is 0-100.");
    weather_override_[zd.id] = Weather{kind, kind == "clear" ? 0 : strength.value_or(70)};
  } else {
    std::string kinds;
    for (const std::string& k : W.weather_kinds) kinds += (kinds.empty() ? "" : "|") + k;
    return system_to(s, "Usage: /gm weather " + kinds + " [0-100] | auto");
  }
  audit(s, "weather", zd.id, kind + (c.arg(2).empty() ? "" : " " + c.arg(2)));
  const Weather now = zone_weather(zd, game_now());
  system_to(s, zd.name + ": " + (now.kind.empty() ? std::string("no weather") : now.kind) +
                   (weather_override_.contains(zd.id) ? " (held by a GM; /gm weather auto lets it change)" : " (by its climate)") + ".");
}

}  // namespace ef::game
