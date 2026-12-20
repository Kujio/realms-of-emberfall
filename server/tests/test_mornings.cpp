// Phase 58: camp mornings. Late in the night a camp's watch nods off at its seat now and then (noticing a player only
// as the sleepers do), and wakes with a start, saying so; a fight, a cry or the dawn has it up at once, without a word.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include "zone_support.hpp"

using namespace zt;
using json = nlohmann::json;

namespace {

ZoneDef morning_camp(const char* mob, int count) {
  ZoneDef zd = test_zone();
  MobSpawn sp{mob, 0, 0, count, 10.0f};
  sp.camp = true;
  zd.spawns.push_back(sp);
  zd.obstacles.push_back(Obstacle{0.0f, 0.0f, 0.9f});
  return zd;
}

// Short nods and gaps (from half the night on), and nobody off on errands or at chores.
Content morning_content() {
  Content c = content();
  c.social.camp_use_gap_min = c.social.camp_use_gap_max = 3000.0f;
  c.social.camp_errand_gap_min = c.social.camp_errand_gap_max = 3000.0f;
  c.social.camp_nod_from = 0.5f;
  c.social.camp_nod_min = c.social.camp_nod_max = 8.0f;
  c.social.camp_nod_gap_min = c.social.camp_nod_gap_max = 5.0f;
  return c;
}

void run(Zone& zone, RecordingSink& sink, std::uint32_t& t, float seconds) {
  for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) zone.tick(++t, sink);
}

bool run_until(Zone& zone, RecordingSink& sink, std::uint32_t& t, float seconds, const std::function<bool()>& done) {
  for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) {
    zone.tick(++t, sink);
    if (done()) return true;
  }
  return false;
}

std::vector<EntityId> members(const Zone& zone) {
  std::vector<EntityId> out;
  zone.for_each_mob([&](const MobEntity& e) {
    if (e.alive()) out.push_back(e.id);
  });
  return out;
}

EntityId seat_of(Zone& zone, int seat) {
  for (EntityId id : members(zone))
    if (zone.find_mob(id)->camp_seat == seat) return id;
  return 0;
}

Vec3 seat_point(int seat, int count) {
  const auto [x, z] = camp_seat(MobSpawn{"", 0, 0, count, 0.0f}, seat, content().social.camp_seat_radius);
  return {x, 0, z};
}

const BarkSet& bark_set(const char* id) {
  const int i = content().social.find_barks(id);
  REQUIRE(i >= 0);
  return content().social.barks[static_cast<std::size_t>(i)];
}

int said_of(const RecordingSink& sink, EntityId to, const std::vector<std::string>& lines) {
  int n = 0;
  for (const auto& m : sink.all<proto::ChatMessage>(to))
    if (m.channel == kChatSay && std::find(lines.begin(), lines.end(), m.text) != lines.end()) ++n;
  return n;
}

int asleep(Zone& zone) {
  int n = 0;
  for (EntityId id : members(zone)) n += zone.find_mob(id)->bedded && zone.find_mob(id)->sitting ? 1 : 0;
  return n;
}

bool nodding(Zone& zone, std::uint32_t t) {
  const MobEntity* w = zone.find_mob(seat_of(zone, 0));
  return w && w->nod_until > t && w->sitting;
}

}  // namespace

TEST_CASE("Phase 58: late in the night the watch nods off at its seat now and then, and wakes with a start", "[zone][camp][morning]") {
  const Content c = morning_content();
  Zone zone(morning_camp("bandit_raider", 4), c, kDt, 5801);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.set_night(false);
  const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
  run(zone, sink, t, 1.0f);
  const auto& startle = bark_set("brigand_camp").startle;
  const auto& wake = bark_set("brigand_camp").wake;
  REQUIRE_FALSE(startle.empty());
  zone.set_night(true);
  zone.set_night_part(0.1f);
  REQUIRE(run_until(zone, sink, t, 25.0f, [&] { return asleep(zone) == 3; }));
  // Not before half the night is gone (and a gap after).
  CHECK_FALSE(run_until(zone, sink, t, 30.0f, [&] { return zone.find_mob(seat_of(zone, 0))->nod_until != 0; }));
  zone.set_night_part(0.6f);
  CHECK_FALSE(run_until(zone, sink, t, 4.5f, [&] { return zone.find_mob(seat_of(zone, 0))->nod_until != 0; }));
  REQUIRE(run_until(zone, sink, t, 25.0f, [&] { return nodding(zone, t); }));
  const EntityId w = seat_of(zone, 0);
  CHECK(horizontal_distance(zone.find_mob(w)->pos, seat_point(0, 4)) < 0.6f);  // at its own seat
  CHECK(asleep(zone) == 3);  // (the others sleep on)
  // Hailed, it does not answer: it is asleep.
  const Vec3 by = zone.find_mob(w)->pos;
  zone.find(p)->pos = {by.x, 0.0f, by.z + 1.5f};
  zone.npc_talk(p, w, sink);
  const auto last = sink.last<proto::ChatMessage>(p);
  REQUIRE(last);
  CHECK(last->text.ends_with(" is asleep."));
  zone.find(p)->pos = {0, 0, 8};
  // It wakes with a start, saying so, and is up again.
  sink.clear();
  REQUIRE(run_until(zone, sink, t, 10.0f, [&] { return !zone.find_mob(w)->sitting; }));
  run(zone, sink, t, 0.2f);
  CHECK(said_of(sink, p, startle) == 1);
  CHECK(zone.find_mob(w)->nod_until == 0);
  CHECK(asleep(zone) == 3);
  // And nods off again a while after.
  CHECK_FALSE(run_until(zone, sink, t, 4.0f, [&] { return nodding(zone, t); }));
  REQUIRE(run_until(zone, sink, t, 25.0f, [&] { return nodding(zone, t); }));
  // Dawn while it nods: up at once, without a start, and calls the others up as ever.
  sink.clear();
  zone.set_night(false);
  zone.set_night_part(0.0f);
  REQUIRE(run_until(zone, sink, t, 1.0f, [&] { return !zone.find_mob(w)->sitting; }));
  REQUIRE(run_until(zone, sink, t, 30.0f, [&] { return asleep(zone) == 0; }));
  CHECK(said_of(sink, p, startle) == 0);
  CHECK(said_of(sink, p, wake) == 1);
  CHECK_FALSE(run_until(zone, sink, t, 40.0f, [&] { return zone.find_mob(w)->nod_until != 0; }));  // never by day
}

TEST_CASE("Phase 58: nodding, the watch notices an intruder only as near as a sleeper would, and wakes to a fight without a start", "[zone][camp][morning]") {
  const Content c = morning_content();
  Zone zone(morning_camp("redrock_ogre", 3), c, kDt, 5802);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.set_night(true);
  zone.set_night_part(0.8f);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return asleep(zone) == 2 && nodding(zone, t); }));
  const EntityId w = seat_of(zone, 0);
  const float aggro = zone.find_mob(w)->def->aggro_radius;
  const float doze = aggro * c.social.camp_doze_aggro_mult;
  REQUIRE(doze < aggro - 4.0f);
  // Out past seat 0, within its waking aggro radius but beyond its sleeping one (and beyond the sleepers').
  const Vec3 s0 = seat_point(0, 3);
  const Vec3 out{s0.x / std::hypot(s0.x, s0.z), 0, s0.z / std::hypot(s0.x, s0.z)};
  const float far_d = (doze + aggro) / 2.0f;
  const EntityId p = zone.add_player(at(s0.x + out.x * far_d, s0.z + out.z * far_d, "Sneaker", 25));
  for (int seat = 1; seat < 3; ++seat) REQUIRE(horizontal_distance(zone.find(p)->pos, seat_point(seat, 3)) > doze);
  zone.find_mob(w)->nod_until = t + 20 * 60;  // (a long nod, for this)
  run(zone, sink, t, 4.0f);
  CHECK(zone.find_mob(w)->sitting);  // nodded through it
  CHECK(zone.find_mob(w)->state == AiState::Idle);
  // Closer in: it wakes on them, into a fight, with no start.
  zone.find(p)->pos = {s0.x + out.x * (doze - 1.5f), 0, s0.z + out.z * (doze - 1.5f)};
  sink.clear();
  run(zone, sink, t, 2.0f);
  const MobEntity& woke = *zone.find_mob(w);
  CHECK((woke.state == AiState::Chase || woke.state == AiState::Aggro));
  CHECK_FALSE(woke.sitting);
  CHECK(woke.nod_until == 0);
  CHECK(said_of(sink, p, bark_set("giant_camp").startle) == 0);
}

TEST_CASE("Phase 58: how far through the night it is", "[world][morning]") {
  WorldRules w;  // (night 20:00 to 6:00)
  CHECK(night_part(12 * 60, w) == 0.0f);
  CHECK(night_part(20 * 60, w) == 0.0f);
  CHECK(night_part(1 * 60, w) == 0.5f);
  CHECK(night_part(23 * 60, w) == 0.3f);
  CHECK(night_part(6 * 60 - 1, w) > 0.99f);
  CHECK(night_part(6 * 60, w) == 0.0f);
}

TEST_CASE("Phase 58: every camp's watch has a start to wake with, and broken nod settings are refused", "[content][camp][morning]") {
  for (const auto& b : content().social.barks)
    if (!b.errand.empty()) {
      INFO(b.id);
      CHECK_FALSE(b.startle.empty());
    }
  const auto& s = content().social;
  CHECK((s.camp_nod_from > 0.0f && s.camp_nod_from < 1.0f));
  CHECK(s.camp_nod_max >= s.camp_nod_min);
  CHECK(s.camp_nod_gap_min > s.camp_nod_max);  // (awake more than asleep)
  auto with = [](const std::function<void(json& social)>& change) {
    ContentDocs d = read_content_docs(EF_CONTENT_DIR);
    change(d.social);
    try {
      (void)parse_content(d);
    } catch (const std::exception& e) {
      return std::string(e.what());
    }
    return std::string{};
  };
  auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  CHECK(with([](json&) {}).empty());
  CHECK(has(with([](json& j) { j["camp"]["nod_from"] = 1.5; }), "social.camp.nod_from must be 0..1"));
  CHECK(has(with([](json& j) { j["camp"]["nod_seconds"] = {30, 10}; }), "social.camp.nod_seconds must be [min, max] with 1"));
  CHECK(has(with([](json& j) { j["camp"]["nod_seconds"] = {10, 500}; }), "social.camp.nod_seconds must be [min, max] with 1"));
  CHECK(has(with([](json& j) { j["camp"]["nod_gap_seconds"] = {1, 4000}; }), "social.camp.nod_gap_seconds must be [min, max] with 5"));
  CHECK(has(with([](json& j) { j["camp"]["nodding"] = true; }), "unknown key 'nodding'"));
  CHECK(has(with([](json& j) {
          for (auto& b : j["town"]["barks"])
            if (b["id"] == "brigand_camp") b["startle"] = {"Wha-- {player}?"};
        }),
        "startle"));
}
