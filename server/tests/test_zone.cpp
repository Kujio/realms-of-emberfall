#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <span>
#include <utility>

#include "game/items.hpp"
#include "game/spells.hpp"
#include "zone_support.hpp"

using Catch::Approx;

using namespace zt;

TEST_CASE("players in range see each other; far players do not", "[zone]") {
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  const auto b = zone.add_player(at(10, 0, "B"));
  const auto c = zone.add_player(at(300, 0, "C"));
  zone.tick(1, sink);
  CHECK(sink.spawned(a, b));
  CHECK(sink.spawned(b, a));
  CHECK_FALSE(sink.spawned(a, c));
  CHECK_FALSE(sink.spawned(c, a));
  REQUIRE(sink.last_snapshot.contains(a));
  CHECK(sink.last_snapshot[a].entities.size() == 1);
  CHECK(sink.last_snapshot[c].entities.empty());
}

TEST_CASE("interest uses hysteresis for despawn", "[zone]") {
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  const auto b = zone.add_player(at(45, 0, "B"));
  zone.tick(1, sink);
  REQUIRE(sink.spawned(a, b));
  // Walk B east until it is between r (50) and r*1.15 (57.5): still known.
  std::uint32_t seq = 0;
  auto* pb = zone.find(b);
  while (pb->pos.x < 54.0f) {
    zone.queue_input(b, ++seq, {1, 0, 0}, {pb->pos.x + 0.35f, 0, 0});
    zone.tick(seq + 1, sink);
  }
  CHECK_FALSE(sink.despawned(a, b));
  while (pb->pos.x < 60.0f) {
    zone.queue_input(b, ++seq, {1, 0, 0}, {pb->pos.x + 0.35f, 0, 0});
    zone.tick(seq + 1, sink);
  }
  CHECK(sink.despawned(a, b));
}

TEST_CASE("remove_player despawns for watchers", "[zone]") {
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  const auto b = zone.add_player(at(5, 5, "B"));
  zone.tick(1, sink);
  zone.remove_player(b, sink);
  CHECK(sink.despawned(a, b));
  CHECK(zone.player_count() == 1);
}

TEST_CASE("server simulates movement from intents and acks sequence numbers", "[zone]") {
  const MovementRules& rules = content().rules.movement;
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  float pred = 0;
  for (std::uint32_t s = 1; s <= 20; ++s) {
    pred += rules.run_speed * kDt;
    REQUIRE(zone.queue_input(a, s, {0, 1, 0}, {0, 0, pred}) == InputResult::Queued);
    zone.tick(s, sink);
  }
  CHECK(zone.find(a)->pos.z == Approx(rules.run_speed * 1.0f));
  CHECK(sink.last_snapshot[a].ack_seq == 20);
  CHECK(sink.corrections.empty());
  CHECK(sink.violations.empty());
  CHECK(zone.queue_input(a, 20, {0, 1, 0}, {}) == InputResult::Stale);
  CHECK(zone.queue_input(a, 3, {0, 1, 0}, {}) == InputResult::Stale);
}

TEST_CASE("flooding inputs cannot exceed run speed", "[zone]") {
  const MovementRules& rules = content().rules.movement;
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  std::uint32_t seq = 0;
  const int ticks = 100;
  for (int t = 0; t < ticks; ++t) {
    for (int i = 0; i < 10; ++i) zone.queue_input(a, ++seq, {0, 1, 0}, {0, 0, 0});
    zone.tick(static_cast<std::uint32_t>(t), sink);
  }
  const float max_legal = rules.run_speed * kDt * (ticks + static_cast<float>(rules.input_budget_max));
  CHECK(zone.find(a)->pos.z <= max_legal);
}

TEST_CASE("teleport claims are flagged and corrected", "[zone]") {
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  zone.queue_input(a, 1, {0, 1, 0}, {0, 0, 0.35f});
  zone.tick(1, sink);
  zone.queue_input(a, 2, {0, 1, 0}, {0, 0, 150.0f});  // claims to be 150 m away
  zone.tick(2, sink);
  REQUIRE(sink.violations.size() == 1);
  CHECK(sink.violations[0].second == "teleport");
  REQUIRE(sink.corrections.size() == 1);
  CHECK(zone.find(a)->pos.z == Approx(0.70f));  // server position is unaffected by the claim
}

TEST_CASE("Phase 21: an input lost in transit is stepped from the next one's recent list", "[zone][movement]") {
  const MovementRules& rules = content().rules.movement;
  const float step = rules.run_speed * kDt;
  // The client runs north for 60 inputs; every fifth packet is lost. Each packet repeats the three before it.
  auto run = [&](bool with_recent, RecordingSink& sink) {
    Zone zone(test_zone(), content(), kDt);
    const auto a = zone.add_player(at(0, 0, "A"));
    const MoveIntent north{0, 1, 0};
    const std::array<MoveIntent, 3> recent{north, north, north};
    float pred = 0;
    for (std::uint32_t s = 1; s <= 60; ++s) {
      pred += step;
      if (s % 5 != 0) {
        const std::span<const MoveIntent> r = with_recent ? std::span<const MoveIntent>(recent) : std::span<const MoveIntent>();
        zone.queue_input(a, s, north, {0, 0, pred}, r);
      }
      zone.tick(s, sink);
    }
    for (std::uint32_t s = 61; s <= 70; ++s) zone.tick(s, sink);  // let the queue drain
    return std::pair{zone.find(a)->pos.z, sink.last_snapshot[a].ack_seq};
  };
  RecordingSink with, without;
  const auto [z_with, ack_with] = run(true, with);
  CHECK(z_with == Approx(59 * step));  // every step but the last packet's (nothing came after it to repeat it)
  CHECK(ack_with == 59);               // the last input sent (the 60th was lost)
  CHECK(with.corrections.empty());
  CHECK(with.violations.empty());
  const auto [z_without, ack_without] = run(false, without);
  CHECK(z_without == Approx(48 * step));  // twelve steps short: the old snap-backs
}

TEST_CASE("Phase 21: recent inputs already received are not stepped twice", "[zone][movement]") {
  const float step = content().rules.movement.run_speed * kDt;
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  const MoveIntent north{0, 1, 0};
  const std::array<MoveIntent, 3> recent{north, north, north};
  zone.queue_input(a, 1, north, {0, 0, step});
  zone.tick(1, sink);
  zone.queue_input(a, 2, north, {0, 0, 2 * step}, std::span<const MoveIntent>(recent.data(), 1));
  zone.tick(2, sink);
  zone.queue_input(a, 3, north, {0, 0, 3 * step}, recent);  // claims three before it; only none are missing
  zone.tick(3, sink);
  CHECK(zone.find(a)->pos.z == Approx(3 * step));
  // The very first input has nothing before it to recover, whatever it claims.
  Zone z2(test_zone(), content(), kDt);
  const auto b = z2.add_player(at(0, 0, "B"));
  z2.queue_input(b, 50, north, {0, 0, step}, recent);
  z2.tick(1, sink);
  for (std::uint32_t t = 2; t <= 6; ++t) z2.tick(t, sink);
  CHECK(z2.find(b)->pos.z == Approx(step));
}

TEST_CASE("Phase 21: recent lists cannot outrun the input budget", "[zone][movement]") {
  const MovementRules& rules = content().rules.movement;
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  const MoveIntent north{0, 1, 0};
  const std::array<MoveIntent, 3> recent{north, north, north};
  std::uint32_t seq = 0;
  const int ticks = 100;
  for (int t = 0; t < ticks; ++t) {
    // Ten packets a tick, each skipping three numbers and "recovering" them.
    for (int i = 0; i < 10; ++i) {
      seq += 4;
      zone.queue_input(a, seq, north, {0, 0, 0}, recent);
    }
    zone.tick(static_cast<std::uint32_t>(t), sink);
  }
  const float max_legal = rules.run_speed * kDt * (ticks + static_cast<float>(rules.input_budget_max));
  CHECK(zone.find(a)->pos.z <= max_legal);
}

TEST_CASE("jumping the input sequence number buys no distance", "[zone]") {
  // Phase 20 (audit, low): a far claim with a sequence number far ahead is still a teleport.
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  zone.queue_input(a, 1, {0, 1, 0}, {0, 0, 0.35f});
  zone.tick(1, sink);
  zone.queue_input(a, 100000, {0, 1, 0}, {0, 0, 150.0f});
  zone.tick(2, sink);
  REQUIRE(sink.violations.size() == 1);
  CHECK(sink.violations[0].second == "teleport");
  // Inputs lost in transit still cover the time that really passed: no violation.
  Zone z2(test_zone(), content(), kDt);
  RecordingSink s2;
  const auto b = z2.add_player(at(0, 0, "B"));
  z2.queue_input(b, 1, {0, 1, 0}, {0, 0, 0.35f});
  z2.tick(1, s2);
  for (std::uint32_t t = 2; t < 12; ++t) z2.tick(t, s2);
  const float far = 0.35f + content().rules.movement.run_speed * kDt * 11.0f;
  z2.queue_input(b, 12, {0, 1, 0}, {0, 0, far});
  z2.tick(12, s2);
  CHECK(s2.violations.empty());
}

TEST_CASE("gradual desync triggers a correction without a violation", "[zone]") {
  const MovementRules& rules = content().rules.movement;
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "A"));
  // Client predicts moving forward while sending zero intents (e.g. bad prediction code).
  float pred = 0;
  for (std::uint32_t s = 1; s <= 10; ++s) {
    pred += rules.run_speed * kDt;
    zone.queue_input(a, s, {0, 0, 0}, {0, 0, pred});
    zone.tick(s, sink);
  }
  CHECK(sink.violations.empty());
  REQUIRE_FALSE(sink.corrections.empty());
  CHECK(sink.corrections[0].second == "desync");
}

TEST_CASE("spawn positions are clamped into bounds", "[zone]") {
  Zone zone(test_zone(), content(), kDt);
  const auto a = zone.add_player(at(9999, -9999, "A"));
  CHECK(zone.find(a)->pos.x == 500.0f);
  CHECK(zone.find(a)->pos.z == -500.0f);
}

TEST_CASE("roads: walkers go faster on them out of combat, and the server predicts the same", "[zone][roads]") {
  ZoneDef z = test_zone();
  Road r;
  r.points = {-200, 0, 200, 0};
  r.half_width = 3.0f;
  r.finish();
  z.roads.push_back(r);
  Zone zone(z, content(), kDt);
  RecordingSink sink;
  const auto a = zone.add_player(at(0, 0, "Roadie"));
  const auto b = zone.add_player(at(0, 20, "Meadow"));
  std::uint32_t t = 1;
  zone.tick(t, sink);
  const float run = content().rules.movement.run_speed;
  const float road = run * (1.0f + content().rules.movement.road_speed_pct / 100.0f);
  REQUIRE(road > run);
  std::uint32_t seq = 0;
  const auto walk = [&](int steps, float a_speed) {
    for (int k = 0; k < steps; ++k) {
      ++seq;
      const PlayerEntity& pa = *zone.find(a);
      const PlayerEntity& pb = *zone.find(b);
      zone.queue_input(a, seq, {1, 0, 0}, {pa.pos.x + a_speed * kDt, 0, 0});
      zone.queue_input(b, seq, {1, 0, 0}, {pb.pos.x + run * kDt, 0, 20});
      zone.tick(++t, sink);
    }
  };
  walk(40, road);
  CHECK(zone.find(a)->pos.x == Approx(road * kDt * 40).margin(0.01));
  CHECK(zone.find(b)->pos.x == Approx(run * kDt * 40).margin(0.01));
  // In a fight the road gives nothing.
  zone.mark_in_combat(a);
  const float from = zone.find(a)->pos.x;
  walk(20, run);
  CHECK(zone.find(a)->pos.x - from == Approx(run * kDt * 20).margin(0.01));
  CHECK(sink.corrections.empty());
  CHECK(sink.violations.empty());
}

TEST_CASE("a slow-down (getting off a mount) forgives the inputs already in flight", "[zone][roads][anticheat]") {
  Zone zone(test_zone(), content(), kDt);
  RecordingSink sink;
  ZonePlayerInit i = at(0, 0, "Rider");
  i.items.push_back({general_code(0), {"stagshell_bridle", 1, 0}});
  const auto a = zone.add_player(i);
  std::uint32_t t = 1;
  zone.tick(t, sink);
  zone.force_effect(a, *content().find_item_effect("fx_stagshell_bridle"), 50, sink);
  const float fast = content().rules.movement.run_speed * move_speed_multiplier(zone.find(a)->buffs);
  REQUIRE(fast > content().rules.movement.run_speed * content().rules.movement.teleport_tolerance);
  std::uint32_t seq = 0;
  float predicted = 0.0f;
  const auto send = [&](int steps) {
    for (int k = 0; k < steps; ++k) {
      predicted += fast * kDt;
      zone.queue_input(a, ++seq, {1, 0, 0}, {predicted, 0, 0});
      zone.tick(++t, sink);
    }
  };
  send(20);
  REQUIRE(sink.violations.empty());
  zone.use_item(a, general_code(0), 0, sink);  // a click on the mount gets off
  REQUIRE(mount_of(zone.find(a)->buffs) == nullptr);
  send(6);  // the client has not heard yet: still predicting the mounted pace
  CHECK(sink.violations.empty());
  // The grace ends: a client that keeps the old pace is caught.
  for (std::uint32_t k = 0; k < Zone::kPaceHoldTicks; ++k) zone.tick(++t, sink);
  send(30);
  CHECK_FALSE(sink.violations.empty());
}

TEST_CASE("a road patrol walks its stretch of road, turns at the ends, and walks on after a fight", "[zone][ai][patrol]") {
  ZoneDef zd = test_zone();
  Road road;
  road.points = {-60, 40, -40, 40, -20, 40, 0, 40, 20, 40, 40, 40, 60, 40};
  road.half_width = 2.5f;
  road.finish();
  zd.roads.push_back(road);
  MobSpawn sp{"road_brigand", -20, 40, 1, 0.0f};
  sp.road = 0;
  sp.road_from = 1;
  sp.road_to = 5;
  zd.spawns.push_back(sp);
  Zone zone(zd, content(), kDt, 135);
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId m = 0;
  zone.for_each_mob([&](const MobEntity& e) { m = e.id; });
  REQUIRE(m != 0);
  const MobEntity& mob = *zone.find_mob(m);
  CHECK(mob.patrol_at >= 0);  // an index into its stretch's five points (road points 1..5)
  CHECK(mob.patrol_at <= 4);
  CHECK(mob.pos.z == Catch::Approx(40.0f));  // it starts on the road
  // Walking for a few minutes it stays on the road, between its two points, and reaches both ends.
  float lo = 1e9f;
  float hi = -1e9f;
  for (int i = 0; i < 20 * 240; ++i) {
    zone.tick(++t, sink);
    const MobEntity& e = *zone.find_mob(m);
    CHECK(std::fabs(e.pos.z - 40.0f) < 0.5f);
    lo = std::min(lo, e.pos.x);
    hi = std::max(hi, e.pos.x);
  }
  CHECK(lo == Catch::Approx(-40.0f).margin(0.6f));
  CHECK(hi == Catch::Approx(40.0f).margin(0.6f));
  CHECK(lo > -40.6f);
  CHECK(hi < 40.6f);
  // A fight off the road: the patrol chases, loses its foe, goes back to the road and walks on.
  const Vec3 was = zone.find_mob(m)->pos;
  const EntityId p = zone.add_player(at(was.x, was.z - 7.0f, "Bait", 5));  // inside its aggro radius
  for (int i = 0; i < 20 * 3; ++i) {
    zone.tick(++t, sink);
    zone.find(p)->hp = zone.find(p)->stats.max_hp;  // the bait lives through it
  }
  CHECK(std::fabs(zone.find_mob(m)->pos.z - 40.0f) > 2.0f);  // it left the road after its foe
  zone.remove_player(p, sink);
  for (int i = 0; i < 20 * 60; ++i) zone.tick(++t, sink);
  const MobEntity& back = *zone.find_mob(m);
  CHECK(std::fabs(back.pos.z - 40.0f) < 0.5f);
  CHECK(back.patrol_at >= 0);
  CHECK(back.patrol_at <= 4);
  float moved = 0.0f;
  Vec3 last = back.pos;
  for (int i = 0; i < 20 * 30; ++i) {
    zone.tick(++t, sink);
    moved += std::fabs(zone.find_mob(m)->pos.x - last.x);
    last = zone.find_mob(m)->pos;
  }
  CHECK(moved > 20.0f);  // patrolling again
}

namespace {
// Phase 36: the distance from a point to the nearest leg of a route (closing the loop if it loops).
float off_route(const Vec3& p, const std::vector<Vec3>& pts, bool loop) {
  float best = 1e9f;
  const std::size_t n = pts.size();
  for (std::size_t i = 0; i + (loop ? 0 : 1) < n; ++i) {
    const Vec3& a = pts[i];
    const Vec3& b = pts[(i + 1) % n];
    const float dx = b.x - a.x, dz = b.z - a.z;
    const float len2 = dx * dx + dz * dz;
    const float t = len2 > 0 ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / len2, 0.0f, 1.0f) : 0.0f;
    best = std::min(best, std::hypot(p.x - (a.x + dx * t), p.z - (a.z + dz * t)));
  }
  return best;
}

MobSpawn route_spawn(const char* mob_id, std::vector<float> route, bool loop, bool linger, SpawnHours hours = SpawnHours::Any) {
  MobSpawn sp{mob_id, route[0], route[1], 1, 0.0f};
  sp.route = std::move(route);
  sp.loop = loop;
  sp.linger = linger;
  sp.hours = hours;
  return sp;
}

template <class F>
int run_until_cond(Zone& z, RecordingSink& sink, std::uint32_t& t, int limit, F done) {
  for (int i = 0; i < limit; ++i) {
    if (done()) return i;
    z.tick(++t, sink);
  }
  return limit;
}

EntityId only_mob(const Zone& zone) {
  EntityId m = 0;
  zone.for_each_mob([&](const MobEntity& e) {
    if (e.alive()) m = e.id;
  });
  return m;
}
}  // namespace

TEST_CASE("Phase 36: a looping route walks round and round its waypoints, resting only at its start", "[zone][ai][patrol]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_watchman", {0, 0, 24, 0, 24, 24, 0, 24}, true, false));
  Zone zone(zd, content(), kDt, 3601);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId m = only_mob(zone);
  REQUIRE(m != 0);
  const std::vector<Vec3> pts{{0, 0, 0}, {24, 0, 0}, {24, 0, 24}, {0, 0, 24}};
  int laps = 0;
  int last = zone.find_mob(m)->patrol_at;
  CHECK(last >= 0);
  CHECK(last <= 3);
  bool rested_midway = false;
  for (int i = 0; i < 20 * 240; ++i) {
    zone.tick(++t, sink);
    const MobEntity& e = *zone.find_mob(m);
    CHECK(off_route(e.pos, pts, true) < 0.6f);  // never off its loop
    if (e.patrol_at != last) {
      CHECK(e.patrol_at == (last + 1) % 4);  // always on round the same way
      if (e.patrol_at == 1) ++laps;
      last = e.patrol_at;
    }
    if (e.state == AiState::Idle && horizontal_distance(e.pos, pts[0]) > 1.0f && horizontal_distance(e.pos, pts[2]) < 1.0f)
      rested_midway = true;
  }
  CHECK(laps >= 2);
  CHECK_FALSE(rested_midway);  // it walks straight past the corners
}

TEST_CASE("Phase 36: a lingering route walks out and back, resting at every stop", "[zone][ai][patrol]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 16, 0, 16, 16}, false, true));
  Zone zone(zd, content(), kDt, 3602);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId m = only_mob(zone);
  REQUIRE(m != 0);
  const std::vector<Vec3> pts{{0, 0, 0}, {16, 0, 0}, {16, 0, 16}};
  std::vector<int> seen;
  bool rested_mid = false;
  for (int i = 0; i < 20 * 300; ++i) {
    zone.tick(++t, sink);
    const MobEntity& e = *zone.find_mob(m);
    CHECK(off_route(e.pos, pts, false) < 0.6f);
    if (seen.empty() || seen.back() != e.patrol_at) seen.push_back(e.patrol_at);
    if (e.state == AiState::Idle && horizontal_distance(e.pos, pts[1]) < 0.6f) rested_mid = true;
  }
  CHECK(rested_mid);  // a stop on the way is a stop
  // Out and back: 0 1 2 1 0 1 2 ..., turning at each end, never round from the last point to the first.
  REQUIRE(seen.size() >= 5);
  for (std::size_t i = 1; i < seen.size(); ++i) CHECK(std::abs(seen[i] - seen[i - 1]) == 1);
  CHECK(std::find(seen.begin(), seen.end(), 2) != seen.end());
}

TEST_CASE("Phase 36: townsfolk walk home and go indoors at night, and come back out of their door by day", "[zone][ai][patrol][hours]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 30, 0, 30, 20}, false, true, SpawnHours::Day));
  Zone zone(zd, content(), kDt, 3603);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.set_night(false);
  const EntityId p = zone.add_player(at(10, 8, "Watcher", 5));
  EntityId m = only_mob(zone);
  REQUIRE(m != 0);
  // By day it goes about its errands, well away from its door at times.
  float farthest = 0.0f;
  for (int i = 0; i < 20 * 60; ++i) {
    zone.tick(++t, sink);
    farthest = std::max(farthest, horizontal_distance(zone.find_mob(m)->pos, {0, 0, 0}));
  }
  CHECK(farthest > 20.0f);
  REQUIRE(sink.spawned(p, m));
  // Dusk falls while it rests at a stop far from its door: it sets off home at once, not after its rest.
  run_until_cond(zone, sink, t, 20 * 120, [&] {
    const MobEntity& e = *zone.find_mob(m);
    return e.state == AiState::Idle && horizontal_distance(e.pos, {0, 0, 0}) > 20.0f;
  });
  REQUIRE(zone.find_mob(m)->state == AiState::Idle);
  const Vec3 rested = zone.find_mob(m)->pos;
  zone.set_night(true);
  zone.tick(++t, sink);
  CHECK(zone.find_mob(m)->alive());  // it does not vanish where it stands
  CHECK_FALSE(sink.despawned(p, m));
  for (int i = 0; i < 20 * 2; ++i) zone.tick(++t, sink);
  CHECK(horizontal_distance(zone.find_mob(m)->pos, rested) > 2.0f);
  const std::vector<Vec3> pts{{0, 0, 0}, {30, 0, 0}, {30, 0, 20}};
  run_until_cond(zone, sink, t, 20 * 60, [&] {
    CHECK(off_route(zone.find_mob(m)->pos, pts, false) < 0.6f);  // home the way it came, not across the houses
    return !zone.find_mob(m)->alive();
  });
  const MobEntity& in = *zone.find_mob(m);
  CHECK(in.away);
  CHECK(horizontal_distance(in.pos, {0, 0, 0}) < 0.6f);  // gone in at its own door
  CHECK(in.hp == in.stats.max_hp);
  zone.tick(++t, sink);
  CHECK(sink.despawned(p, m));
  // All night it stays in, however long the night.
  for (int i = 0; i < 20 * 300; ++i) zone.tick(++t, sink);
  CHECK(only_mob(zone) == 0);
  // At dawn it comes back out of its door within half a minute, setting off on its round.
  zone.set_night(false);
  const int waited = run_until_cond(zone, sink, t, 20 * 40, [&] { return only_mob(zone) != 0; });
  CHECK(waited <= 20 * 31);
  m = only_mob(zone);
  REQUIRE(m != 0);
  CHECK(horizontal_distance(zone.find_mob(m)->pos, {0, 0, 0}) < 0.6f);
  CHECK(zone.find_mob(m)->patrol_at == 0);
}

TEST_CASE("Phase 36: a loop walker turned for home, sent back out and turned again keeps to its legs", "[zone][ai][patrol][hours]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 60, 0, 60, 60, 0, 60}, true, false, SpawnHours::Day));
  Zone zone(zd, content(), kDt, 3605);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.set_night(false);
  const EntityId m = only_mob(zone);
  REQUIRE(m != 0);
  const std::vector<Vec3> pts{{0, 0, 0}, {60, 0, 0}, {60, 0, 60}, {0, 0, 60}};
  // On the leg from point 1 to point 2, a little way along: home is shorter back the way it came.
  run_until_cond(zone, sink, t, 20 * 400, [&] {
    const MobEntity& e = *zone.find_mob(m);
    return e.patrol_at == 2 && e.pos.x > 59.0f && e.pos.z > 15.0f && e.pos.z < 25.0f;
  });
  REQUIRE(zone.find_mob(m)->patrol_at == 2);
  zone.set_night(true);
  for (int i = 0; i < 20; ++i) zone.tick(++t, sink);
  CHECK(zone.find_mob(m)->patrol_at == 1);  // turned back along its leg
  // Dawn (a GM's clock) before it is home, then dusk again: still on its leg, home the short way.
  zone.set_night(false);
  for (int i = 0; i < 20; ++i) zone.tick(++t, sink);
  zone.set_night(true);
  run_until_cond(zone, sink, t, 20 * 90, [&] {
    if (!zone.find_mob(m)->alive()) return true;
    CHECK(off_route(zone.find_mob(m)->pos, pts, true) < 0.6f);  // never across the middle of the loop
    return false;
  });
  CHECK_FALSE(zone.find_mob(m)->alive());
  CHECK(horizontal_distance(zone.find_mob(m)->pos, pts[0]) < 0.6f);
}

TEST_CASE("Phase 36: a zone that learns the hour as it loads sends those out of their hours in at once", "[zone][ai][patrol][hours]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {40, 0, 60, 0, 60, 20}, false, true, SpawnHours::Day));
  zd.spawns.push_back(route_spawn("emberhold_watchman", {0, 0, 10, 0, 10, 10, 0, 10}, true, false, SpawnHours::Night));
  Zone zone(zd, content(), kDt, 3604);
  RecordingSink sink;
  std::uint32_t t = 0;
  int out = 0;
  zone.for_each_mob([&](const MobEntity& e) { out += e.alive() ? 1 : 0; });
  REQUIRE(out == 2);
  zone.set_night(true);  // the first hour it hears: night
  zone.tick(++t, sink);
  // The townsman is in at once (nobody sees him walk home); the night watch is out.
  std::vector<std::string> alive;
  zone.for_each_mob([&](const MobEntity& e) {
    if (e.alive()) alive.push_back(e.def->id);
  });
  REQUIRE(alive.size() == 1);
  CHECK(alive[0] == "emberhold_watchman");
  // Later hours are walked home, not vanished: by day the watch first walks back to its post (once it is out on
  // its round, away from its door).
  run_until_cond(zone, sink, t, 20 * 60, [&] {
    bool far = false;
    zone.for_each_mob([&](const MobEntity& e) { far = far || (e.alive() && horizontal_distance(e.pos, {0, 0, 0}) > 4.0f); });
    return far;
  });
  zone.set_night(false);
  zone.tick(++t, sink);
  bool watch_out = false;
  zone.for_each_mob([&](const MobEntity& e) { watch_out = watch_out || (e.alive() && e.def->id == "emberhold_watchman"); });
  CHECK(watch_out);
  run_until_cond(zone, sink, t, 20 * 60, [&] {
    bool any = false;
    zone.for_each_mob([&](const MobEntity& e) { any = any || (e.alive() && e.def->id == "emberhold_watchman"); });
    return !any;
  });
  bool still = false;
  zone.for_each_mob([&](const MobEntity& e) { still = still || (e.alive() && e.def->id == "emberhold_watchman"); });
  CHECK_FALSE(still);
}

TEST_CASE("a patrol on a long stretch fights where it is met, not from the next point of its road", "[zone][ai][patrol]") {
  ZoneDef zd = test_zone();
  Road road;
  road.points = {-150, 40, 150, 40};  // one stretch far longer than the patrol's 80 m leash
  road.half_width = 2.5f;
  road.finish();
  zd.roads.push_back(road);
  MobSpawn sp{"road_brigand", 0, 40, 1, 0.0f};
  sp.road = 0;
  sp.road_from = 0;
  sp.road_to = 1;
  zd.spawns.push_back(sp);
  Zone zone(zd, content(), kDt, 77);
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId m = 0;
  zone.for_each_mob([&](const MobEntity& e) { m = e.id; });
  REQUIRE(m != 0);
  const Vec3 start = zone.find_mob(m)->pos;
  // It sets off along the stretch; met 30 m from its end, the next point is 270 m away.
  for (int i = 0; i < 20 * 60 && horizontal_distance(zone.find_mob(m)->pos, start) < 30.0f; ++i) zone.tick(++t, sink);
  REQUIRE(horizontal_distance(zone.find_mob(m)->pos, start) >= 30.0f);
  const Vec3 met = zone.find_mob(m)->pos;
  const EntityId p = zone.add_player(at(met.x, met.z - 7.0f, "Bait", 5));
  bool leashed = false;
  for (int i = 0; i < 20 * 5; ++i) {
    zone.tick(++t, sink);
    zone.find(p)->hp = zone.find(p)->stats.max_hp;
    leashed = leashed || zone.find_mob(m)->state == AiState::Leash;
  }
  CHECK_FALSE(leashed);  // it fights rather than giving up at once
  CHECK(horizontal_distance(zone.find_mob(m)->home, met) < 10.0f);
  CHECK(zone.find_mob(m)->threat.top() == p);
  // Its foe gone, it goes back to where it was met, then on to the end it was walking toward.
  zone.remove_player(p, sink);
  for (int i = 0; i < 20 * 80; ++i) zone.tick(++t, sink);
  CHECK(std::fabs(zone.find_mob(m)->pos.z - 40.0f) < 0.5f);
  CHECK(horizontal_distance(zone.find_mob(m)->pos, start) > 100.0f);
}

TEST_CASE("a patrol struck as it walks measures its fight from where it was struck", "[zone][ai][patrol]") {
  ZoneDef zd = test_zone();
  Road road;
  road.points = {-150, 40, 150, 40};
  road.half_width = 2.5f;
  road.finish();
  zd.roads.push_back(road);
  MobSpawn sp{"road_brigand", 0, 40, 1, 0.0f};
  sp.road = 0;
  sp.road_from = 0;
  sp.road_to = 1;
  zd.spawns.push_back(sp);
  Zone zone(zd, content(), kDt, 78);
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId m = 0;
  zone.for_each_mob([&](const MobEntity& e) { m = e.id; });
  REQUIRE(m != 0);
  // A player far above it (it does not turn on them) waits beside the road, swinging at it as it comes by.
  const EntityId p = zone.add_player(at(0, 38.8f, "Ambusher", 60));
  bool struck = false;
  for (int i = 0; i < 20 * 200 && !struck; ++i) {
    zone.tick(++t, sink);
    const MobEntity& e = *zone.find_mob(m);
    if (zone.find(p)->target != m && horizontal_distance(e.pos, zone.find(p)->pos) < 20.0f) {
      zone.set_target(p, m, sink);
      zone.set_auto_attack(p, true, sink);
    }
    struck = e.state != AiState::Idle && e.state != AiState::Wander;
    if (struck) CHECK(horizontal_distance(e.home, e.pos) < 0.001f);  // its leash starts where the blow landed
  }
  CHECK(struck);
}

namespace {
// Phase 37: say lines heard by `to`, as (speaker, text).
std::vector<std::pair<std::string, std::string>> says(const RecordingSink& sink, EntityId to) {
  std::vector<std::pair<std::string, std::string>> out;
  for (const auto& m : sink.all<proto::ChatMessage>(to))
    if (m.channel == kChatSay) out.emplace_back(m.from_name, m.text);
  return out;
}

// Phase 53: `lines` as said, about `name` (and `ware`): filled in, one starting a sentence with a capital.
std::vector<std::string> news_lines(const std::vector<std::string>& lines, const std::string& name, const std::string& ware) {
  std::vector<std::string> out;
  for (std::string l : lines) {
    for (const auto& [hole, with] : {std::pair<std::string, std::string>{"{name}", name}, {"{ware}", ware}})
      for (auto at = l.find(hole); at != std::string::npos; at = l.find(hole, at + with.size())) {
        l.replace(at, hole.size(), with);
        auto before = at;
        while (before > 0 && l[before - 1] == ' ') --before;
        if ((before == 0 || std::string(".?!").find(l[before - 1]) != std::string::npos) && l[at] >= 'a' && l[at] <= 'z') l[at] = static_cast<char>(l[at] - 'a' + 'A');
      }
    out.push_back(l);
  }
  return out;
}

const BarkSet& bark_set(const char* id) {
  const int i = content().social.find_barks(id);
  REQUIRE(i >= 0);
  return content().social.barks[static_cast<std::size_t>(i)];
}

bool one_of(const std::vector<std::string>& lines, const std::string& text) { return std::find(lines.begin(), lines.end(), text) != lines.end(); }

EntityId mob_of(const Zone& zone, const char* def_id) {
  EntityId m = 0;
  zone.for_each_mob([&](const MobEntity& e) {
    if (e.alive() && e.def->id == def_id) m = e.id;
  });
  return m;
}

// A brigand that stands where it is put (no wandering), to start a fight at a known spot.
EntityId place_brigand(Zone& zone, float x, float z) {
  MobDef d = *content().find_mob("road_brigand");
  d.wander_radius = 0.0f;
  return zone.spawn_mob(d, {x, 0.0f, z});
}
}  // namespace

TEST_CASE("Phase 37: townsfolk say a line now and then when someone is near, one line at a time in a zone", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 10, 0}, false, true, SpawnHours::Day));
  zd.spawns.push_back(route_spawn("emberhold_merchant", {0, 4, 10, 4}, false, true, SpawnHours::Day));
  Zone zone(zd, content(), kDt, 37);
  zone.set_night(false);
  // (Phase 52: these two keep their talk with each other for another day: here, only what each says on its own.)
  zone.for_each_mob([&](const MobEntity& m) { zone.find_mob(m.id)->next_chat_tick = 1u << 30; });
  RecordingSink sink;
  std::uint32_t t = 0;
  // With nobody near enough to hear, nothing is said.
  const EntityId far = zone.add_player(at(200, 200, "Faraway", 5));
  for (int i = 0; i < 20 * 300; ++i) zone.tick(++t, sink);
  CHECK(says(sink, far).empty());
  const EntityId p = zone.add_player(at(5, 10, "Listener", 5));
  const EntityId quiet = zone.add_player(at(5, 9, "Quiet", 5));
  sink.say_off.insert(quiet);  // Say switched off: no town chatter
  const std::uint32_t arrived = t;
  std::vector<std::uint32_t> when;
  std::size_t seen = 0;  // packets to the listener looked at so far (only new ones are decoded each tick)
  for (int i = 0; i < 20 * 600; ++i) {
    zone.tick(++t, sink);
    const auto& pk = sink.packets[p];
    for (; seen < pk.size(); ++seen) {
      proto::ChatMessage msg;
      if (!proto::decode_packet(pk[seen], msg) || msg.channel != kChatSay) continue;
      when.push_back(t);
      // Phase 38: each line names the townsperson who said it, for the bubble over their head.
      const MobEntity* who = zone.find_mob(msg.speaker);
      CHECK((who && who->def->name == msg.from_name));
    }
  }
  const auto lines = says(sink, p);
  CHECK(lines.size() >= 4);  // two talkers, a line every minute or two each, over ten minutes
  REQUIRE_FALSE(when.empty());
  CHECK(when.front() - arrived <= 3 * 20);  // a line kept while nobody listened comes soon after someone does
  bool townsman = false, merchant = false;
  // Their own set: the day's lines, or (Phase 47) those for setting down what they carried.
  const auto fits = [](const BarkSet& b, const std::string& text) { return one_of(b.day, text) || one_of(b.set_down, text); };
  for (const auto& [who, text] : lines) {
    INFO(who << ": " << text);
    if (who == "an Emberhold townsman") {
      townsman = true;
      CHECK(fits(bark_set("emberhold_folk"), text));
    } else {
      CHECK(who == "an Emberhold merchant");
      merchant = true;
      CHECK(fits(bark_set("emberhold_traders"), text));
    }
  }
  CHECK(townsman);
  CHECK(merchant);
  for (std::size_t i = 1; i < when.size(); ++i) CHECK(when[i] - when[i - 1] >= static_cast<std::uint32_t>(content().social.bark_gap_seconds * 20.0f));
  CHECK(says(sink, far).empty());  // 200 m off, still nothing
  CHECK(says(sink, quiet).empty());
}

TEST_CASE("Phase 37: the watch talks of the night by night", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(MobSpawn{"emberhold_watchman", 0, 0, 1, 0.0f});
  Zone zone(zd, content(), kDt, 38);
  zone.set_night(true);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(6, 6, "Nightowl", 5));
  for (int i = 0; i < 20 * 900; ++i) zone.tick(++t, sink);
  const auto lines = says(sink, p);
  CHECK_FALSE(lines.empty());
  for (const auto& [who, text] : lines) {
    INFO(text);
    CHECK(one_of(bark_set("emberhold_watch").night, text));
  }
}

TEST_CASE("Phase 37: a hailed townsperson answers by name, stands a moment and walks on", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 30, 0}, false, false, SpawnHours::Day));
  Zone zone(zd, content(), kDt, 39);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(15, 3, "Hailer", 5));
  sink.say_off.insert(p);  // with Say off they hear no chatter, but still the answer to their own hail
  const EntityId m = mob_of(zone, "emberhold_townsman");
  REQUIRE(m != 0);
  // Catch it walking past.
  Vec3 last = zone.find_mob(m)->pos;
  run_until_cond(zone, sink, t, 20 * 120, [&] {
    const MobEntity& e = *zone.find_mob(m);
    const bool walking = e.state == AiState::Wander && horizontal_distance(e.pos, last) > 0.01f;
    last = e.pos;
    return walking && horizontal_distance(e.pos, zone.find(p)->pos) < 8.0f;
  });
  REQUIRE(zone.find_mob(m)->state == AiState::Wander);
  const Vec3 before = zone.find_mob(m)->pos;
  const int walking_to = zone.find_mob(m)->patrol_at;
  const std::size_t said = says(sink, p).size();
  CHECK(said == 0);
  zone.npc_talk(p, m, sink);
  auto lines = says(sink, p);
  REQUIRE(lines.size() == said + 1);
  std::vector<std::string> answers;
  for (std::string a : bark_set("emberhold_folk").hail) {
    if (const auto at_name = a.find("{player}"); at_name != std::string::npos) a.replace(at_name, 8, "Hailer");
    answers.push_back(a);
  }
  CHECK(lines.back().first == "an Emberhold townsman");
  CHECK(one_of(answers, lines.back().second));
  CHECK(sink.last<proto::ChatMessage>(p)->speaker == m);  // Phase 38: the answer comes from the one hailed
  CHECK(lines.back().second.find("{player}") == std::string::npos);
  const Vec3 me = zone.find(p)->pos;
  CHECK(zone.find_mob(m)->yaw == Approx(std::atan2(-(me.x - before.x), -(me.z - before.z))));  // it turns to them
  // Hailing again so soon gets nothing; it stands a moment, keeping the point it was walking to.
  zone.tick(++t, sink);
  zone.npc_talk(p, m, sink);
  CHECK(says(sink, p).size() == said + 1);
  for (int i = 0; i < 20 * 3; ++i) zone.tick(++t, sink);
  CHECK(horizontal_distance(zone.find_mob(m)->pos, before) < 0.01f);
  CHECK(zone.find_mob(m)->patrol_at == walking_to);
  // Then walks on.
  for (int i = 0; i < 20 * 3; ++i) zone.tick(++t, sink);
  CHECK(horizontal_distance(zone.find_mob(m)->pos, before) > 1.0f);
  // Stunned, it notices nothing: no answer.
  zone.find_mob(m)->stunned_until = t + 40;
  const std::size_t now_said = says(sink, p).size();
  zone.npc_talk(p, m, sink);
  CHECK(says(sink, p).size() == now_said);
  CHECK(sink.chat_count(p, "does not answer") == 1);
  // Too far off to talk to, or a monster with nothing to say: told so, privately.
  const EntityId shy = zone.add_player(at(15, 30, "Shy", 5));
  zone.tick(++t, sink);
  zone.npc_talk(shy, m, sink);
  CHECK(sink.chat_count(shy, "too far away") == 1);
  MobDef rat = *content().find_mob("ember_rat");
  rat.wander_radius = 0.0f;
  const EntityId r = zone.spawn_mob(rat, {15.0f, 0.0f, 6.0f});
  zone.tick(++t, sink);
  zone.npc_talk(p, r, sink);
  CHECK(sink.chat_count(p, "has nothing to say to you") == 1);
}

TEST_CASE("Phase 37: a fight sends townsfolk running indoors crying for the watch, and the watch comes", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 12, 0}, false, true, SpawnHours::Day));
  zd.spawns.push_back(MobSpawn{"emberhold_watchman", -20, 0, 1, 0.0f});
  Zone zone(zd, content(), kDt, 40);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId witness = zone.add_player(at(0, 8, "Witness", 5));
  const EntityId folk = mob_of(zone, "emberhold_townsman");
  const EntityId guard = mob_of(zone, "emberhold_watchman");
  REQUIRE(folk != 0);
  REQUIRE(guard != 0);
  // It is at the far end of its errands when a brigand jumps someone nearby.
  run_until_cond(zone, sink, t, 20 * 120, [&] {
    const MobEntity& e = *zone.find_mob(folk);
    return e.state == AiState::Idle && e.pos.x > 10.0f;
  });
  REQUIRE(zone.find_mob(folk)->pos.x > 10.0f);
  const EntityId brigand = place_brigand(zone, 14, -8);  // 35 m from the guard: beyond its own sight
  const EntityId bait = zone.add_player(at(14, -14, "Bait", 5));
  auto keep_alive = [&] {
    if (PlayerEntity* b = zone.find(bait)) b->hp = b->stats.max_hp;
  };
  run_until_cond(zone, sink, t, 20 * 5, [&] {
    keep_alive();
    return zone.find_mob(folk)->frightened;
  });
  REQUIRE(zone.find_mob(folk)->frightened);
  // It cries out, and the guard (out of sight of the fight, but within call) comes, answering the cry.
  bool cried = false, answered = false;
  for (const auto& [who, text] : says(sink, witness)) {
    if (who == "an Emberhold townsman") cried = cried || one_of(bark_set("emberhold_folk").alarm, text);
    if (who == "an Emberhold watchman") answered = answered || one_of(bark_set("emberhold_watch").alarm, text);
  }
  CHECK(cried);
  CHECK(answered);
  CHECK(zone.find_mob(guard)->threat.contains(brigand));
  CHECK(zone.find_mob(guard)->state != AiState::Idle);
  // It runs home (12 m in well under the time a walk would take) and goes indoors.
  const int ran = run_until_cond(zone, sink, t, 20 * 10, [&] {
    keep_alive();
    return !zone.find_mob(folk)->alive();
  });
  CHECK(ran <= 20 * 7 / 2);
  CHECK(zone.find_mob(folk)->away);
  const std::uint32_t in_at = t;
  // The watch puts the brigand down; once it has been indoors a while, it comes back out of its door.
  run_until_cond(zone, sink, t, 20 * 60, [&] {
    keep_alive();
    const MobEntity* b = zone.find_mob(brigand);
    return b == nullptr || !b->alive();
  });
  const int out = run_until_cond(zone, sink, t, 20 * 90, [&] { return mob_of(zone, "emberhold_townsman") != 0; });
  REQUIRE(out < 20 * 90);
  CHECK(t - in_at >= static_cast<std::uint32_t>(content().social.hide_min_seconds * 20.0f));
  const MobEntity& back = *zone.find_mob(mob_of(zone, "emberhold_townsman"));
  CHECK_FALSE(back.frightened);
  CHECK(horizontal_distance(back.pos, {0, 0, 0}) < 0.6f);
  // Phase 53: it saw the brigand, and is full of it after: hailed, it tells of it now and then (as one who saw it).
  REQUIRE(back.news.known);
  CHECK(back.news.kind == NewsKind::Fight);
  CHECK(back.news.about == brigand);
  CHECK(back.news.name == "a road brigand");
  CHECK(back.news.saw);
  const std::vector<std::string> told = news_lines(bark_set("emberhold_folk").news[static_cast<std::size_t>(NewsKind::Fight)].saw, "a road brigand", "");
  int heard = 0;
  for (int hail = 0; hail < 12; ++hail) {
    zone.find(witness)->pos = {back.pos.x + 2.0f, back.pos.y, back.pos.z};
    sink.clear();
    zone.npc_talk(witness, back.id, sink);
    for (const auto& [who, text] : says(sink, witness))
      if (who == "an Emberhold townsman" && one_of(told, text)) ++heard;
    run_until_cond(zone, sink, t, static_cast<int>(content().social.hail_seconds * 20.0f) + 1, [] { return false; });
  }
  CHECK(heard >= 2);
}

TEST_CASE("Phase 53: townsfolk who see the watch order a stranger off talk of it, but never to that stranger", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 12, 0}, false, true, SpawnHours::Day));
  zd.spawns.push_back(MobSpawn{"emberhold_watchman", -6, 6, 1, 0.0f});
  Zone zone(zd, content(), kDt, 53);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId folk = mob_of(zone, "emberhold_townsman");
  REQUIRE(folk != 0);
  run_until_cond(zone, sink, t, 20 * 2, [] { return false; });
  CHECK_FALSE(zone.find_mob(folk)->news.known);
  // A stranger the Watch threatens (but does not yet scowl at) comes up the street, in sight of both.
  ZonePlayerInit i = as_class(at(2, 8, "Outcast", 20), "warrior");
  const FactionDef* f = content().find_faction("emberhold_watch");
  REQUIRE(f);
  i.factions = {{"emberhold_watch", -850 - f->standing_for(i.race, 0)}};
  const EntityId outcast = zone.add_player(i);
  const EntityId friend_ = zone.add_player(at(4, 4, "Neighbour", 5));
  run_until_cond(zone, sink, t, 20 * 2, [&] { return zone.find_mob(folk)->news.known; });
  const MobEntity& m = *zone.find_mob(folk);
  REQUIRE(m.news.known);
  CHECK(m.news.kind == NewsKind::Warned);
  CHECK(m.news.about == outcast);
  CHECK(m.news.name == "Outcast");
  CHECK(m.news.saw);
  // Hailed by another, it tells of it now and then; hailed by the stranger themself, never.
  const std::vector<std::string> told = news_lines(bark_set("emberhold_folk").news[static_cast<std::size_t>(NewsKind::Warned)].saw, "Outcast", "");
  int to_friend = 0;
  int to_outcast = 0;
  for (int hail = 0; hail < 12; ++hail) {
    for (const EntityId who : {friend_, outcast}) {
      PlayerEntity& p = *zone.find(who);
      p.pos = {m.pos.x + 2.0f, m.pos.y, m.pos.z};
      p.hp = p.stats.max_hp;
      sink.clear();
      zone.npc_talk(who, folk, sink);
      for (const auto& [name, text] : says(sink, who))
        if (name == "an Emberhold townsman" && one_of(told, text)) ++(who == friend_ ? to_friend : to_outcast);
    }
    zone.find(outcast)->pos = {40, 0, 40};  // (out of the guard's sight between hails)
    run_until_cond(zone, sink, t, static_cast<int>(content().social.hail_seconds * 20.0f) + 1, [] { return false; });
  }
  CHECK(to_friend >= 2);
  CHECK(to_outcast == 0);
  // Nor once they have left and come back (a new entity in the zone, the same character).
  zone.remove_player(outcast, sink);
  i.pos = {40, 0, 40};
  const EntityId again = zone.add_player(i);
  for (int hail = 0; hail < 12; ++hail) {
    PlayerEntity& p = *zone.find(again);
    p.pos = {m.pos.x + 2.0f, m.pos.y, m.pos.z};
    sink.clear();
    zone.npc_talk(again, folk, sink);
    for (const auto& [name, text] : says(sink, again))
      if (name == "an Emberhold townsman" && one_of(told, text)) ++to_outcast;
    p.pos = {40, 0, 40};
    run_until_cond(zone, sink, t, static_cast<int>(content().social.hail_seconds * 20.0f) + 1, [] { return false; });
  }
  CHECK(to_outcast == 0);
}

TEST_CASE("Phase 37: a guard walking home off duty is not called into a fight by the watch on duty", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_watchman", {0, 0, 10, 0, 10, 10, 0, 10}, true, false, SpawnHours::Night));
  zd.spawns.push_back(MobSpawn{"emberhold_watchman", 25, 0, 1, 0.0f});  // on duty at all hours
  Zone zone(zd, content(), kDt, 43);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.set_night(true);
  zone.tick(++t, sink);
  EntityId night = 0, day = 0;
  zone.for_each_mob([&](const MobEntity& e) {
    if (e.alive()) (horizontal_distance(e.pos, {25, 0, 0}) < 1.0f ? day : night) = e.id;
  });
  REQUIRE(night != 0);
  REQUIRE(day != 0);
  // Out on its round, then dawn: it turns for home.
  run_until_cond(zone, sink, t, 20 * 60, [&] { return horizontal_distance(zone.find_mob(night)->pos, {0, 0, 0}) > 6.0f; });
  zone.set_night(false);
  zone.tick(++t, sink);
  REQUIRE(zone.find_mob(night) != nullptr);
  // A brigand shows itself to the guard on duty (beyond the other's own sight); the one going home keeps going.
  const EntityId brigand = place_brigand(zone, 50, 0);
  const EntityId bait = zone.add_player(at(54, 0, "Bait", 5));  // (a guard takes on a monster that is fighting)
  bool joined = false, engaged = false;
  for (int i = 0; i < 20 * 5; ++i) {
    if (PlayerEntity* b = zone.find(bait)) b->hp = b->stats.max_hp;
    zone.tick(++t, sink);
    engaged = engaged || zone.find_mob(day)->threat.contains(brigand);
    const MobEntity* n = zone.find_mob(night);
    if (n == nullptr || !n->alive()) continue;  // home and indoors
    joined = joined || n->state == AiState::Chase || n->state == AiState::Aggro || n->threat.contains(brigand);
  }
  CHECK(engaged);
  CHECK_FALSE(joined);
}

TEST_CASE("Phase 37: a guard walking home off duty leaves a fight it passes to the watch on duty", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_watchman", {0, 0, 10, 0, 10, 10, 0, 10}, true, false, SpawnHours::Night));
  Zone zone(zd, content(), kDt, 44);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.set_night(true);
  zone.tick(++t, sink);
  const EntityId night = mob_of(zone, "emberhold_watchman");
  REQUIRE(night != 0);
  run_until_cond(zone, sink, t, 20 * 60, [&] { return horizontal_distance(zone.find_mob(night)->pos, {0, 0, 0}) > 6.0f; });
  zone.set_night(false);
  zone.tick(++t, sink);
  REQUIRE(zone.find_mob(night) != nullptr);
  // A brigand fights someone well within its sight, but it keeps walking home and goes indoors.
  const EntityId brigand = place_brigand(zone, 14, 18);
  const EntityId bait = zone.add_player(at(16, 20, "Bait", 5));
  bool joined = false, fighting = false;
  const int in = run_until_cond(zone, sink, t, 20 * 30, [&] {
    if (PlayerEntity* b = zone.find(bait)) b->hp = b->stats.max_hp;
    const MobEntity* g = zone.find_mob(brigand);
    fighting = fighting || (g && (g->state == AiState::Chase || g->state == AiState::Aggro));
    const MobEntity* n = zone.find_mob(night);
    if (n == nullptr || !n->alive()) return true;
    joined = joined || n->state == AiState::Chase || n->state == AiState::Aggro || n->threat.contains(brigand);
    return false;
  });
  CHECK(fighting);
  CHECK_FALSE(joined);
  CHECK(in < 20 * 30);
}

TEST_CASE("Phase 37: the frightened stay indoors while the fight goes on by their door", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 4, 0}, false, true, SpawnHours::Day));
  Zone zone(zd, content(), kDt, 41);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId folk = mob_of(zone, "emberhold_townsman");
  REQUIRE(folk != 0);
  place_brigand(zone, 8, 6);  // 10 m from its door
  const EntityId bait = zone.add_player(at(8, 12, "Bait", 5));
  auto keep_alive = [&] {
    if (PlayerEntity* b = zone.find(bait)) b->hp = b->stats.max_hp;
  };
  run_until_cond(zone, sink, t, 20 * 10, [&] {
    keep_alive();
    const MobEntity* e = zone.find_mob(folk);
    return e && !e->alive();
  });
  REQUIRE(zone.find_mob(folk)->away);
  // Two minutes of fighting by its door, twice the longest it would otherwise hide: it stays in.
  for (int i = 0; i < 20 * 120; ++i) {
    keep_alive();
    zone.tick(++t, sink);
    REQUIRE(mob_of(zone, "emberhold_townsman") == 0);
  }
  // The fight ends (its foe gone, the brigand walks home): it comes back out once it has hidden a while after.
  zone.remove_player(bait, sink);
  const int out = run_until_cond(zone, sink, t, 20 * 90, [&] { return mob_of(zone, "emberhold_townsman") != 0; });
  CHECK(out >= static_cast<int>(content().social.hide_min_seconds * 20.0f) - 20);  // counted from the fight's end
  CHECK(out < 20 * 90);
}

TEST_CASE("Phase 37: a fright sat out overnight still keeps them in a while after a fight that ends at dawn", "[zone][town]") {
  ZoneDef zd = test_zone();
  zd.spawns.push_back(route_spawn("emberhold_townsman", {0, 0, 4, 0}, false, true, SpawnHours::Day));
  Zone zone(zd, content(), kDt, 42);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId folk = mob_of(zone, "emberhold_townsman");
  REQUIRE(folk != 0);
  place_brigand(zone, 8, 6);  // 10 m from its door
  const EntityId bait = zone.add_player(at(8, 12, "Bait", 5));
  auto keep_alive = [&] {
    if (PlayerEntity* b = zone.find(bait)) b->hp = b->stats.max_hp;
  };
  run_until_cond(zone, sink, t, 20 * 10, [&] {
    keep_alive();
    const MobEntity* e = zone.find_mob(folk);
    return e && !e->alive();
  });
  REQUIRE(zone.find_mob(folk)->away);
  // Night falls while the fight goes on by its door; the fight ends a second before dawn.
  zone.set_night(true);
  for (int i = 0; i < 20 * 120; ++i) {
    keep_alive();
    zone.tick(++t, sink);
  }
  zone.remove_player(bait, sink);
  for (int i = 0; i < 20; ++i) zone.tick(++t, sink);
  zone.set_night(false);
  const int out = run_until_cond(zone, sink, t, 20 * 120, [&] { return mob_of(zone, "emberhold_townsman") != 0; });
  CHECK(out >= static_cast<int>(content().social.hide_min_seconds * 20.0f) - 2 * 20);  // not the dawn stagger alone
  CHECK(out < 20 * 120);
}
