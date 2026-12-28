// Phase 24: the world's clock and weather. Pure rules (world_time.hpp), the content that feeds them, and
// what the server tells players: the time on entry, weather changes, /time, /gm time and /gm weather.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <map>

#include "game/world_time.hpp"
#include "net/protocol.gen.hpp"
#include "server_support.hpp"

using namespace ef;
using namespace ef::game;

namespace {

const Content& shipped() {
  static const Content c = load_content(EF_CONTENT_DIR);
  return c;
}

bool heard_system(const wire::Harness& h, const wire::Client& c, const std::string& needle) {
  for (const auto& m : h.received<proto::ChatMessage>(c.peer))
    if (m.text.find(needle) != std::string::npos) return true;
  return false;
}

bool has_error(const std::vector<std::string>& errors, const std::string& needle) {
  return std::any_of(errors.begin(), errors.end(), [&](const std::string& e) { return e.find(needle) != std::string::npos; });
}

}  // namespace

TEST_CASE("game time runs on real time at the configured rate", "[world_time]") {
  WorldRules w;
  w.real_ms_per_game_minute = 3000;
  w.epoch_minute = 480;
  CHECK(game_minutes(0, w) == 480);
  CHECK(game_minutes(2, w) == 480);  // under one game minute
  CHECK(game_minutes(3, w) == 481);
  CHECK(game_minutes(72 * 60, w) == 480 + kMinutesPerDay);  // a day every 72 real minutes
  CHECK(game_minutes(-50, w) == 480);                       // a clock before 1970 is the epoch
  CHECK(game_minutes(0, w, 30) == 510);
  CHECK(game_minutes(0, w, -10000) == 0);  // never negative
  const std::int64_t now = 1'800'000'000;  // 2027
  const std::int64_t t = game_minutes(now, w);
  CHECK(minute_of_day(t) == t % kMinutesPerDay);
  CHECK(day_of(t) == t / kMinutesPerDay);
  CHECK(minute_of_day(t) >= 0);
  CHECK(minute_of_day(t) < kMinutesPerDay);
}

TEST_CASE("clock text and night follow the twelve-hour clock and the rules", "[world_time]") {
  CHECK(clock_text(0) == "12:00 AM");
  CHECK(clock_text(7 * 60 + 5) == "7:05 AM");
  CHECK(clock_text(12 * 60 + 5) == "12:05 PM");
  CHECK(clock_text(23 * 60 + 59) == "11:59 PM");
  CHECK(clock_text(kMinutesPerDay + 60) == "1:00 AM");
  const WorldRules& w = shipped().rules.world;
  CHECK(w.dawn_minute == 6 * 60);
  CHECK(w.dusk_minute == 20 * 60);
  CHECK(is_night(0, w));
  CHECK(is_night(6 * 60 - 1, w));
  CHECK_FALSE(is_night(6 * 60, w));
  CHECK_FALSE(is_night(20 * 60 - 1, w));
  CHECK(is_night(20 * 60, w));
}

TEST_CASE("weather is a pure roll per zone and spell, weighted by the climate", "[world_time]") {
  const WorldRules& w = shipped().rules.world;
  const Climate* temperate = w.find_climate("temperate");
  REQUIRE(temperate);
  REQUIRE(temperate->spell_minutes == 180);
  // The same answer all through a spell, for anyone who asks.
  const std::int64_t start = 1000 * 180;
  const Weather first = weather_at(*temperate, "emberglade", start);
  for (std::int64_t t = start; t < start + 180; t += 17) CHECK(weather_at(*temperate, "emberglade", t) == first);
  // Over many spells each kind turns up about as often as its weight says; clear has no strength.
  std::map<std::string, int> seen;
  int same_as_other_zone = 0;
  const int spells = 20000;
  for (int i = 0; i < spells; ++i) {
    const Weather x = weather_at(*temperate, "emberglade", static_cast<std::int64_t>(i) * 180);
    ++seen[x.kind];
    if (x.kind == "clear") CHECK(x.strength == 0);
    else CHECK((x.strength >= 35 && x.strength <= 100));
    if (weather_at(*temperate, "cragfoot_hills", static_cast<std::int64_t>(i) * 180) == x) ++same_as_other_zone;
  }
  int total_weight = 0;
  for (const auto& o : temperate->odds) total_weight += o.weight;
  for (const auto& o : temperate->odds) {
    const double expect = static_cast<double>(o.weight) / total_weight;
    const double got = static_cast<double>(seen[o.kind]) / spells;
    INFO(o.kind << ": expected " << expect << ", got " << got);
    CHECK(std::abs(got - expect) < 0.02);
  }
  CHECK(seen.size() == temperate->odds.size());  // nothing outside the climate
  CHECK(same_as_other_zone < spells / 2);       // neighbouring zones have their own weather
  // A kind with no weight never comes; a climate with no weight at all is clear.
  Climate dry{"test", 60, {{"clear", 0}, {"storm", 5}}};
  for (int i = 0; i < 200; ++i) CHECK(weather_at(dry, "z", i * 60).kind == "storm");
  Climate none{"none", 60, {}};
  CHECK(weather_at(none, "z", 0) == Weather{"clear", 0});
}

TEST_CASE("every zone with a sky has a climate, and dungeons have none", "[world_time][content]") {
  const Content& c = shipped();
  REQUIRE_FALSE(c.rules.world.weather_kinds.empty());
  CHECK(c.rules.world.weather_kinds.front() == "clear");
  for (const ZoneDef& z : c.zones) {
    INFO(z.id);
    if (z.is_dungeon() || z.kind == "dungeon") {
      CHECK(z.climate.empty());
    } else {
      CHECK_FALSE(z.climate.empty());
      CHECK(c.rules.world.find_climate(z.climate));
    }
  }
  CHECK(c.find_zone("proving_flats")->climate == "temperate");
  CHECK(c.find_zone("frostveil_tundra")->climate == "cold");
}

TEST_CASE("broken world rules are caught at startup", "[world_time][content]") {
  auto check = [](auto&& breakit, const std::string& needle) {
    Content c = shipped();
    breakit(c.rules.world);
    INFO(needle);
    CHECK(has_error(validate_content(c), needle));
  };
  check([](WorldRules& w) { w.climates.front().odds.push_back({"hail", 5}); }, "unknown weather 'hail'");
  check([](WorldRules& w) { w.biomes.emplace_back("lava", "volcanic"); }, "unknown climate 'volcanic'");
  check([](WorldRules& w) { w.dawn_minute = w.dusk_minute; }, "dawn_hour and dusk_hour");
  check([](WorldRules& w) { w.real_ms_per_game_minute = 0; }, "real_ms_per_game_minute");
  check([](WorldRules& w) { std::swap(w.weather_kinds[0], w.weather_kinds[1]); }, "must start with \"clear\"");
  check([](WorldRules& w) { w.weather_kinds.emplace_back("rain"); }, "listed twice");
  check([](WorldRules& w) { w.weather_kinds.emplace_back("Sleet storm"); }, "lowercase");
  check([](WorldRules& w) { w.climates.front().spell_minutes = 0; }, "spell_hours");
  check([](WorldRules& w) { w.weather_kinds.clear(); }, "must list the weather kinds");
  check([](WorldRules& w) { w.climates.clear(); }, "at least one climate");
  check([](WorldRules& w) { w.climates.front().id.clear(); }, "a climate id must not be empty");
  {
    Content c = shipped();
    for (ZoneDef& z : c.zones)
      if (z.id == "frostveil_tundra") z.climate.clear();
    CHECK(has_error(validate_content(c), "zone 'frostveil_tundra': no climate"));
  }
  check([](WorldRules& w) {
    for (auto& o : w.climates.front().odds) o.weight = 0;
  }, "some weather a weight");
  CHECK(validate_content(shipped()).empty());

  // A weight past int's range is caught as JSON, not wrapped into 0..1000 (4294967297 would become 1).
  ContentDocs docs = read_content_docs(EF_CONTENT_DIR);
  docs.rules["world"]["climates"]["temperate"]["odds"]["rain"] = 4294967297ULL;
  bool caught = false;
  try {
    parse_content(docs);
  } catch (const ContentError& e) {
    caught = std::string(e.what()).find("temperate.odds.rain must be a whole number 0..1000") != std::string::npos;
  }
  CHECK(caught);

  // Hours too big for minutes are refused, not wrapped into a small number.
  auto refused = [](auto&& breakit, const std::string& needle) {
    ContentDocs d = read_content_docs(EF_CONTENT_DIR);
    breakit(d);
    try {
      parse_content(d);
    } catch (const ContentError& e) {
      return std::string(e.what()).find(needle) != std::string::npos;
    }
    return false;
  };
  CHECK(refused([](ContentDocs& d) { d.rules["world"]["climates"]["temperate"]["spell_hours"] = 357913942; }, "temperate.spell_hours must be 1..48"));
  CHECK(refused([](ContentDocs& d) { d.rules["world"]["dusk_hour"] = 35791395; }, "dawn_hour and dusk_hour"));
  CHECK(refused([](ContentDocs& d) { d.rules["world"]["climates"][""] = d.rules["world"]["climates"]["temperate"]; }, "a climate id must not be empty"));
  CHECK(refused([](ContentDocs& d) {
    for (auto& z : d.zones["zones"])
      if (z.value("id", "") == "emberglade") z["climate"] = "";
  }, "unknown climate ''"));
}

TEST_CASE("players are told the time and weather on entry, at changes, and by /time", "[world_time][server]") {
  using namespace wire;
  Harness h;
  Client a(h);
  const auto ew = a.login_and_enter("clockwatcher", "Watcher");
  REQUIRE(ew.ok);
  // The WorldTime comes right after the EnterWorldResult, before anything about the zone.
  bool after_enter = false;
  bool ordered = false;
  for (const auto& s : h.transport.sent) {
    if (s.peer != a.peer) continue;
    proto::EnterWorldResult e;
    proto::WorldTime t;
    if (proto::decode_packet(s.data, e)) after_enter = true;
    else if (after_enter) {
      ordered = proto::decode_packet(s.data, t);
      break;
    }
  }
  CHECK(ordered);
  const auto first = h.last<proto::WorldTime>(a.peer);
  REQUIRE(first);
  CHECK_FALSE(first->fade);
  CHECK(first->minute < kMinutesPerDay);
  CHECK(first->ms_per_minute == 3000);
  CHECK(h.content.rules.world.known_kind(first->weather));  // the test zone is temperate
  if (first->weather == "clear") CHECK(first->strength == 0);

  a.cmd("time");
  h.tick();
  CHECK(heard_system(h, a, "It is "));
  CHECK(heard_system(h, a, " of the world."));

  // A player is not a GM.
  a.cmd("gm weather storm");
  h.tick();
  CHECK(heard_system(h, a, "You are not a game master."));

  // Time passes: within a few spells the weather changes, and everyone in the zone hears it with a fade.
  const std::size_t before = h.received<proto::WorldTime>(a.peer).size();
  bool faded = false;
  for (int spell = 0; spell < 40 && !faded; ++spell) {
    h.server->advance_wall_clock(3 * 60 * 3);  // one spell: three game hours, nine real minutes
    h.tick(20);
    for (const auto& t : h.received<proto::WorldTime>(a.peer))
      if (t.fade) faded = true;
  }
  CHECK(faded);
  CHECK(h.received<proto::WorldTime>(a.peer).size() > before);  // and the hourly resyncs
}

TEST_CASE("game masters hold the weather and move the clock, audited", "[world_time][server][admin]") {
  using namespace wire;
  Harness h;
  // The clock checks below expect an exact minute: no real minute may pass while they run.
  h.server->freeze_world_clock(1'800'000'000);
  {
    Client setup(h);
    setup.login("weatherman");
    h.server->on_disconnect(setup.peer);
  }
  h.db.post([](db::Repository& repo, db::DbWorker&) { REQUIRE(repo.set_account_admin("weatherman", true) == db::DbStatus::Ok); });
  Client gm(h);
  gm.login("weatherman", "password123", false);
  gm.send(proto::CharCreate{"Stormcaller", "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  gm.send(proto::EnterWorld{h.last<proto::CharCreateResult>(gm.peer)->character.id});
  h.tick();
  REQUIRE(h.last<proto::EnterWorldResult>(gm.peer)->ok);
  Client a(h);
  a.login_and_enter("onlooker", "Onlooker");
  h.tick(20);

  gm.cmd("gm weather storm 90");
  h.tick(20);
  auto seen = h.last<proto::WorldTime>(a.peer);
  REQUIRE(seen);
  CHECK(seen->weather == "storm");
  CHECK(seen->strength == 90);
  CHECK(seen->fade);
  CHECK(heard_system(h, gm, "held by a GM"));
  // Held through any number of spells.
  h.server->advance_wall_clock(60 * 60);
  h.tick(20);
  CHECK(h.last<proto::WorldTime>(a.peer)->weather == "storm");
  // A newcomer sees the held weather at once.
  Client b(h);
  b.login_and_enter("latecomer", "Latecomer");
  CHECK(h.last<proto::WorldTime>(b.peer)->weather == "storm");
  CHECK_FALSE(h.last<proto::WorldTime>(b.peer)->fade);

  gm.cmd("gm weather hail");
  h.tick();
  CHECK(heard_system(h, gm, "Usage: /gm weather clear|overcast|rain"));
  gm.cmd("gm weather rain 101");
  h.tick();
  CHECK(heard_system(h, gm, "Strength is 0-100."));
  gm.cmd("gm weather auto");
  h.tick(20);
  CHECK(heard_system(h, gm, "(by its climate)"));

  // The clock moves forward to the hour asked for, and everyone is told at once (no fade).
  const std::uint32_t day_before = h.last<proto::WorldTime>(a.peer)->day;
  gm.cmd("gm time 21:30");
  h.tick(20);
  const auto t = h.last<proto::WorldTime>(a.peer);
  REQUIRE(t);
  CHECK(t->minute == 21 * 60 + 30);
  CHECK_FALSE(t->fade);
  CHECK(t->day >= day_before);
  a.cmd("time");
  h.tick();
  CHECK(heard_system(h, a, "It is 9:30 PM (night)"));
  gm.cmd("gm time 25");
  h.tick();
  CHECK(heard_system(h, gm, "Usage: /gm time"));
  gm.cmd("gm time 7:5");
  h.tick();
  gm.cmd("gm time reset");
  h.tick(20);
  CHECK(heard_system(h, gm, "The world's clock now reads"));
}
