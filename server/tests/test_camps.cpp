// Phase 39: wild camps. A camp's members sleep round its fire at night, all but the one keeping watch; asleep they
// notice a player only close by; one who spots someone cries out and the whole camp is up a while.
// Phase 41: by day one member at a time walks out on an errand, lingers, and walks back.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "zone_support.hpp"

using namespace zt;

namespace {

ZoneDef camp_zone(const char* mob, int count) {
  ZoneDef zd = test_zone();
  MobSpawn sp{mob, 0, 0, count, 10.0f};
  sp.camp = true;
  zd.spawns.push_back(sp);
  return zd;
}

// Phase 41: a camp with its fire solid in the middle, as the generated camps have (tools/world_props.py campfire).
ZoneDef fire_camp(const char* mob, int count) {
  ZoneDef zd = camp_zone(mob, count);
  zd.obstacles.push_back(Obstacle{0.0f, 0.0f, 0.9f});
  return zd;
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

void run(Zone& zone, RecordingSink& sink, std::uint32_t& t, float seconds) {
  for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) zone.tick(++t, sink);
}

// The flags the zone last told `to` about `who` (an EntitySpawn, or a snapshot entry after it); -1 = never told.
int flags_seen(const RecordingSink& sink, EntityId to, EntityId who) {
  int flags = -1;
  auto it = sink.packets.find(to);
  if (it == sink.packets.end()) return -1;
  for (const auto& pk : it->second) {
    proto::EntitySpawn sp;
    proto::Snapshot sn;
    if (proto::decode_packet(pk, sp)) {
      if (sp.entity_id == who) flags = sp.flags;
    } else if (proto::decode_packet(pk, sn)) {
      for (const auto& e : sn.entities)
        if (e.entity_id == who) flags = e.flags;
    }
  }
  return flags;
}

std::vector<std::string> said_by(const RecordingSink& sink, EntityId to, const std::string& who) {
  std::vector<std::string> out;
  for (const auto& m : sink.all<proto::ChatMessage>(to))
    if (m.channel == kChatSay && m.from_name == who) out.push_back(m.text);
  return out;
}

// Phase 41: the shipped content with errands due often (every 10-12 s after the last came home).
Content errand_content() {
  Content c = content();
  c.social.camp_errand_gap_min = 10.0f;
  c.social.camp_errand_gap_max = 12.0f;
  return c;
}

// Runs the zone until `done` holds (true) or `seconds` pass (false).
template <class F>
bool run_until(Zone& zone, RecordingSink& sink, std::uint32_t& t, float seconds, F done) {
  for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) {
    zone.tick(++t, sink);
    if (done()) return true;
  }
  return false;
}

// The member out on an errand (0 = none).
EntityId errand_goer(Zone& zone) {
  for (EntityId id : members(zone))
    if (zone.find_mob(id)->errand != CampErrand::None) return id;
  return 0;
}

const BarkSet& bark_set(const char* id) {
  const int i = content().social.find_barks(id);
  REQUIRE(i >= 0);
  return content().social.barks[static_cast<std::size_t>(i)];
}

}  // namespace

TEST_CASE("Phase 39: a camp's seats are round its fire, one to each member", "[zone][camp]") {
  const float r = content().social.camp_seat_radius;
  const MobSpawn sp{"bandit_raider", 10, -4, 4, 10.0f};
  for (int i = 0; i < 4; ++i) {
    const auto [x, z] = camp_seat(sp, i, r);
    CHECK(std::abs(std::hypot(x - 10.0f, z + 4.0f) - r) < 1e-4f);
  }
  const auto [x0, z0] = camp_seat(sp, 0, r);  // the first due east
  CHECK(std::abs(x0 - (10.0f + r)) < 1e-4f);
  CHECK(std::abs(z0 + 4.0f) < 1e-4f);
  const auto [x1, z1] = camp_seat(sp, 1, r);  // then round toward +z
  CHECK(std::abs(x1 - 10.0f) < 1e-4f);
  CHECK(std::abs(z1 - (-4.0f + r)) < 1e-4f);

  Zone zone(camp_zone("bandit_raider", 3), content(), kDt, 3901);
  std::set<int> seats;
  for (EntityId id : members(zone)) seats.insert(zone.find_mob(id)->camp_seat);
  CHECK(seats == std::set<int>{0, 1, 2});
  // A group that is not a camp has no seats.
  ZoneDef plain = test_zone();
  plain.spawns.push_back(MobSpawn{"bandit_raider", 0, 0, 3, 10.0f});
  Zone other(plain, content(), kDt, 3902);
  for (EntityId id : members(other)) CHECK(other.find_mob(id)->camp_seat == -1);
}

TEST_CASE("Phase 39: at night a camp sleeps round its fire, all but its watch, and by day it is up and about", "[zone][camp]") {
  Zone zone(camp_zone("bandit_raider", 3), content(), kDt, 3903);
  zone.set_night(true);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 60.0f);  // turning in takes up to 20 s, the walk to a seat a few more
  for (EntityId id : members(zone)) {
    const MobEntity& m = *zone.find_mob(id);
    INFO("seat " << m.camp_seat);
    if (m.camp_seat == 0) {
      CHECK_FALSE(m.sitting);  // the watch stays up
      continue;
    }
    CHECK(m.sitting);
    CHECK(m.state == AiState::Idle);
    CHECK(horizontal_distance(m.pos, seat_point(m.camp_seat, 3)) < 0.6f);
    // Facing the fire: forward (-Z at yaw 0) points back toward the middle.
    const Vec3 fwd{-std::sin(m.yaw), 0, -std::cos(m.yaw)};
    const float toward = (-m.pos.x * fwd.x - m.pos.z * fwd.z) / std::max(0.01f, std::hypot(m.pos.x, m.pos.z));
    CHECK(toward > 0.95f);
  }
  // A player who comes by (far above them: nobody turns on them) sees the sleepers sitting, the watch standing.
  const EntityId p = zone.add_player(at(0, 30, "Passerby", 60));
  run(zone, sink, t, 1.0f);
  for (EntityId id : members(zone)) {
    const int f = flags_seen(sink, p, id);
    REQUIRE(f >= 0);
    CHECK(((f & kFlagSitting) != 0) == (zone.find_mob(id)->camp_seat > 0));
  }
  // Still asleep a minute later: their own wandering waits.
  run(zone, sink, t, 60.0f);
  for (EntityId id : members(zone)) CHECK(zone.find_mob(id)->sitting == (zone.find_mob(id)->camp_seat > 0));
  // Dawn: within 20 s or so all are up, and soon wander off their seats.
  zone.set_night(false);
  run(zone, sink, t, 22.0f);
  for (EntityId id : members(zone)) CHECK_FALSE(zone.find_mob(id)->sitting);
  for (EntityId id : members(zone)) CHECK((flags_seen(sink, p, id) & kFlagSitting) == 0);
  bool wandered = false;
  for (int i = 0; i < 20 * 60 && !wandered; ++i) {
    zone.tick(++t, sink);
    for (EntityId id : members(zone)) {
      const MobEntity& m = *zone.find_mob(id);
      if (m.camp_seat > 0 && horizontal_distance(m.pos, seat_point(m.camp_seat, 3)) > 2.0f) wandered = true;
    }
  }
  CHECK(wandered);
}

TEST_CASE("Phase 39: a sleeper notices a player only close by, cries out, and the camp gets up", "[zone][camp]") {
  // Ogres: no assist, so only the cry gets the other sleeper up.
  Zone zone(camp_zone("redrock_ogre", 3), content(), kDt, 3904);
  zone.set_night(true);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 60.0f);
  const EntityId watch = seat_of(zone, 0);
  const EntityId one = seat_of(zone, 1);
  const EntityId two = seat_of(zone, 2);
  REQUIRE((watch && one && two));
  REQUIRE(zone.find_mob(one)->sitting);
  REQUIRE(zone.find_mob(two)->sitting);
  zone.find_mob(watch)->stunned_until = ~0u;  // the watch is out of it (a stunned mob notices nothing)
  const float aggro = zone.find_mob(one)->def->aggro_radius;
  const float doze = aggro * content().social.camp_doze_aggro_mult;
  REQUIRE(doze < aggro - 4.0f);
  // Out past seat 1, within its waking aggro radius but beyond its sleeping one.
  const Vec3 s1 = seat_point(1, 3);
  const Vec3 out{s1.x / std::hypot(s1.x, s1.z), 0, s1.z / std::hypot(s1.x, s1.z)};
  const float far_d = (doze + aggro) / 2.0f;
  const EntityId p = zone.add_player(at(s1.x + out.x * far_d, s1.z + out.z * far_d, "Sneaker", 25));
  REQUIRE(horizontal_distance(zone.find(p)->pos, seat_point(2, 3)) > doze);
  run(zone, sink, t, 10.0f);
  CHECK(zone.find_mob(one)->sitting);  // slept through it
  CHECK(zone.find_mob(one)->state == AiState::Idle);
  CHECK(said_by(sink, p, zone.find_mob(one)->def->name).empty());
  // Closer in: it wakes on them, crying out, and the other sleeper gets up too.
  const float near_d = doze - 1.5f;
  const EntityId q = zone.add_player(at(s1.x + out.x * near_d, s1.z + out.z * near_d, "Clumsy", 25));
  REQUIRE(horizontal_distance(zone.find(q)->pos, seat_point(2, 3)) > doze);
  run(zone, sink, t, 2.0f);
  const MobEntity& woke = *zone.find_mob(one);
  CHECK((woke.state == AiState::Chase || woke.state == AiState::Aggro));
  CHECK_FALSE(woke.sitting);
  const auto& alarm = bark_set("giant_camp").alarm;
  int cries = 0;
  for (const auto& line : said_by(sink, q, woke.def->name)) cries += std::find(alarm.begin(), alarm.end(), line) != alarm.end() ? 1 : 0;
  CHECK(cries == 1);                           // one cry (a second within alarm_gap_seconds would be noise)
  CHECK_FALSE(zone.find_mob(two)->sitting);  // roused, though nobody came near it (ogres do not assist)
  // The intruders gone, the camp stays up a while, then the sleepers turn in again.
  zone.remove_player(p, sink);
  zone.remove_player(q, sink);
  zone.find_mob(watch)->stunned_until = 0;
  run(zone, sink, t, content().social.camp_rouse_seconds - 5.0f);
  CHECK_FALSE(zone.find_mob(two)->sitting);
  bool back = false;
  for (int i = 0; i < 20 * 120 && !back; ++i) {
    zone.tick(++t, sink);
    back = zone.find_mob(one)->sitting && zone.find_mob(two)->sitting;
  }
  CHECK(back);
  CHECK_FALSE(zone.find_mob(watch)->sitting);
}

TEST_CASE("Phase 39: a camp talks in its own voice, but not in its sleep", "[zone][camp]") {
  Zone zone(camp_zone("bandit_raider", 3), content(), kDt, 3905);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 22, "Eavesdropper", 60));  // within earshot, and far above them
  run(zone, sink, t, 600.0f);
  const auto day = said_by(sink, p, "a bandit raider");
  CHECK(day.size() >= 3);
  // (Phase 41: or an errand line, from one setting out; Phase 43: or a home line, from one setting a find down.)
  const auto& bs = bark_set("brigand_camp");
  const auto home_line = [&](const std::string& line) {
    return std::any_of(bs.finds.begin(), bs.finds.end(), [&](const CampFind& f) { return std::find(f.home.begin(), f.home.end(), line) != f.home.end() || std::find(f.say.begin(), f.say.end(), line) != f.say.end(); });
  };  // (Phase 48: or a line on putting it to use)
  for (const auto& line : day)
    CHECK((std::find(bs.day.begin(), bs.day.end(), line) != bs.day.end() || std::find(bs.errand.begin(), bs.errand.end(), line) != bs.errand.end() ||
           home_line(line)));
  // At night only the watch talks, of the night (from dusk on: not the others on their way to bed either).
  zone.set_night(true);
  const std::size_t before = sink.all<proto::ChatMessage>(p).size();
  std::set<EntityId> talkers;
  for (int i = 0; i < 20 * 900; ++i) {
    zone.tick(++t, sink);
  }
  const auto all = sink.all<proto::ChatMessage>(p);
  // (Phase 55: or any of them over supper, before they turn in.)
  const auto supper_line = [&](const std::string& line) {
    return std::any_of(bs.finds.begin(), bs.finds.end(), [&](const CampFind& f) {
      return std::find(f.meal.serve.begin(), f.meal.serve.end(), line) != f.meal.serve.end() || std::find(f.meal.say.begin(), f.meal.say.end(), line) != f.meal.say.end();
    });
  };
  for (std::size_t i = before; i < all.size(); ++i) {
    if (all[i].channel != kChatSay) continue;
    if (supper_line(all[i].text)) continue;
    talkers.insert(all[i].speaker);
    CHECK((std::find(bark_set("brigand_camp").night.begin(), bark_set("brigand_camp").night.end(), all[i].text) != bark_set("brigand_camp").night.end() ||
           std::find(bs.stoke.begin(), bs.stoke.end(), all[i].text) != bs.stoke.end() ||  // (Phase 50: the watch builds the fire up at dusk)
           home_line(all[i].text)));  // (Phase 48: the watch may feed the fire)
  }
  CHECK(talkers == std::set<EntityId>{seat_of(zone, 0)});
  // Hailed in its sleep, it does not answer.
  zone.find(p)->pos = zone.find_mob(seat_of(zone, 1))->pos;
  zone.npc_talk(p, seat_of(zone, 1), sink);
  const auto last = sink.last<proto::ChatMessage>(p);
  REQUIRE(last);
  CHECK(last->text == "A bandit raider is asleep.");
}

TEST_CASE("Phase 39: a sleeper set on by someone it never noticed cries out too, and the camp gets up", "[zone][camp]") {
  Zone zone(camp_zone("redrock_ogre", 3), content(), kDt, 3906);
  zone.set_night(true);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 60.0f);
  const EntityId one = seat_of(zone, 1);
  const EntityId two = seat_of(zone, 2);
  REQUIRE((one && two));
  REQUIRE(zone.find_mob(one)->sitting);
  // Far above them (grey: no ogre ever turns on them by itself), right beside the sleeper.
  const Vec3 s1 = zone.find_mob(one)->pos;
  const EntityId p = zone.add_player(at(s1.x - 1.5f, s1.z, "Bully", 60));
  run(zone, sink, t, 3.0f);
  CHECK(zone.find_mob(one)->sitting);  // still asleep: it would never notice them
  // Stunned as it is set on, it cries out only once it comes to.
  zone.find_mob(one)->stunned_until = t + 40;
  zone.set_target(p, one, sink);
  zone.set_auto_attack(p, true, sink);
  const auto& giant_alarm = bark_set("giant_camp").alarm;
  const auto cries_heard = [&] {
    int n = 0;
    for (const auto& line : said_by(sink, p, zone.find_mob(one)->def->name)) n += std::find(giant_alarm.begin(), giant_alarm.end(), line) != giant_alarm.end() ? 1 : 0;
    return n;
  };
  run(zone, sink, t, 1.5f);
  CHECK(zone.find_mob(one)->state != AiState::Idle);  // set on...
  CHECK(cries_heard() == 0);                          // ...but out of it
  CHECK(zone.find_mob(two)->sitting);                 // and the camp sleeps on
  run(zone, sink, t, 3.0f);
  const MobEntity& woke = *zone.find_mob(one);
  CHECK_FALSE(woke.sitting);
  const auto& alarm = bark_set("giant_camp").alarm;
  int cries = 0;
  for (const auto& line : said_by(sink, p, woke.def->name)) cries += std::find(alarm.begin(), alarm.end(), line) != alarm.end() ? 1 : 0;
  CHECK(cries == 1);
  CHECK_FALSE(zone.find_mob(two)->sitting);  // the camp is up
}

TEST_CASE("Phase 39: a sleeper struck down by the first blow still wakes its camp", "[zone][camp]") {
  Zone zone(camp_zone("redrock_ogre", 3), content(), kDt, 3907);
  zone.set_night(true);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 60.0f);
  const EntityId one = seat_of(zone, 1);
  const EntityId two = seat_of(zone, 2);
  REQUIRE((one && two));
  REQUIRE(zone.find_mob(two)->sitting);
  // The first blow fells it (kept at 1 hit point while calm, below).
  const Vec3 s1 = zone.find_mob(one)->pos;
  const EntityId p = zone.add_player(at(s1.x - 1.5f, s1.z, "Assassin", 60));
  run(zone, sink, t, 0.5f);  // (it sees them before it can pick one out)
  zone.set_target(p, one, sink);
  zone.set_auto_attack(p, true, sink);
  bool dead = false;
  for (int i = 0; i < 20 * 6 && !dead; ++i) {
    if (MobEntity* o = zone.find_mob(one); o && o->alive() && o->state == AiState::Idle) o->hp = 1;  // (calm, it heals)
    zone.tick(++t, sink);
    dead = !zone.find_mob(one) || !zone.find_mob(one)->alive();
  }
  REQUIRE(dead);
  run(zone, sink, t, 0.5f);
  CHECK_FALSE(zone.find_mob(two)->sitting);  // the fall woke the camp
}

TEST_CASE("Phase 41: by day one member at a time walks out on an errand, says so, lingers and walks back", "[zone][camp][errand]") {
  const Content c = errand_content();
  const auto& rules = c.social;
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4101);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));  // by the fire (in earshot of all who set out), far above them
  std::set<EntityId> went;
  int max_out = 0;
  int completed = 0;
  bool lingered_out_there = false;
  bool watch_went = false;
  EntityId goer = 0;
  Vec3 own_home;
  for (int i = 0; i < 20 * 400; ++i) {
    zone.tick(++t, sink);
    int out = 0;
    for (EntityId id : members(zone)) {
      const MobEntity& m = *zone.find_mob(id);
      if (m.errand == CampErrand::None) continue;
      ++out;
      went.insert(id);
      if (m.camp_seat == 0) watch_went = true;
      if (goer != id) {
        goer = id;
        own_home = m.errand_home;
      }
      if (m.errand == CampErrand::Linger && horizontal_distance(m.pos, m.errand_point) < 1.0f) {  // (got there)
        const float d = std::hypot(m.pos.x, m.pos.z);  // the fire is at the origin
        if (d >= rules.camp_errand_min_distance - 1.0f && d <= rules.camp_errand_max_distance + 1.0f) lingered_out_there = true;
      }
    }
    max_out = std::max(max_out, out);
    if (goer != 0 && out == 0) {  // just came home: its own home is its own again, and it stands there
      const MobEntity& m = *zone.find_mob(goer);
      CHECK(horizontal_distance(m.home, own_home) < 1e-3f);
      CHECK(horizontal_distance(m.pos, own_home) < 1.0f);
      ++completed;
      goer = 0;
    }
  }
  CHECK(max_out == 1);  // one at a time
  CHECK_FALSE(watch_went);  // the watch stays by the fire
  CHECK(lingered_out_there);
  CHECK(completed >= 3);
  CHECK(went.size() == 2);  // both who may go have gone, over a few errands
  // Each set out with one of its camp's errand lines.
  const auto& errand = bark_set("brigand_camp").errand;
  int said = 0;
  for (const auto& line : said_by(sink, p, "a bandit raider")) said += std::find(errand.begin(), errand.end(), line) != errand.end() ? 1 : 0;
  CHECK(said >= completed);
}

TEST_CASE("Phase 41: a camp of one, or a camp at night, sends nobody out", "[zone][camp][errand]") {
  const Content c = errand_content();
  Zone lone(fire_camp("bandit_raider", 1), c, kDt, 4102);
  lone.set_night(false);
  Zone dark(fire_camp("bandit_raider", 3), c, kDt, 4103);
  dark.set_night(true);
  RecordingSink sink;
  std::uint32_t t = 0;
  for (int i = 0; i < 20 * 120; ++i) {
    ++t;
    lone.tick(t, sink);
    dark.tick(t, sink);
    REQUIRE(errand_goer(lone) == 0);
    REQUIRE(errand_goer(dark) == 0);
  }
}

TEST_CASE("Phase 41: nightfall calls an errand-goer home to its seat", "[zone][camp][errand]") {
  const Content c = errand_content();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4104);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] {
    const EntityId g = errand_goer(zone);
    return g != 0 && zone.find_mob(g)->errand == CampErrand::Linger;
  }));
  const EntityId g = errand_goer(zone);
  const Vec3 own_home = zone.find_mob(g)->errand_home;
  zone.set_night(true);
  run(zone, sink, t, 1.0f);
  CHECK(zone.find_mob(g)->errand == CampErrand::None);
  CHECK(horizontal_distance(zone.find_mob(g)->home, own_home) < 1e-3f);
  // It turns in from out there: walks back to its seat and sleeps.
  CHECK(run_until(zone, sink, t, 90.0f, [&] { return zone.find_mob(g)->sitting; }));
  CHECK(horizontal_distance(zone.find_mob(g)->pos, seat_point(zone.find_mob(g)->camp_seat, 3)) < 0.6f);
}

TEST_CASE("Phase 41: a fight out on an errand leashes to where it began, then the member walks home", "[zone][camp][errand]") {
  const Content c = errand_content();
  // Ogres: no assist, so the fight out there is the errand-goer's alone.
  Zone zone(fire_camp("redrock_ogre", 2), c, kDt, 4105);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] {
    const EntityId g = errand_goer(zone);
    return g != 0 && zone.find_mob(g)->errand == CampErrand::Linger;
  }));
  const EntityId g = errand_goer(zone);
  const Vec3 own_home = zone.find_mob(g)->errand_home;
  const Vec3 there = zone.find_mob(g)->pos;
  REQUIRE(std::hypot(there.x, there.z) >= c.social.camp_errand_min_distance - 1.0f);
  // Someone it takes on comes by, from the far side (away from the fire).
  const float d = std::hypot(there.x, there.z);
  const Vec3 out{there.x / d, 0, there.z / d};
  const EntityId p = zone.add_player(at(there.x + out.x * 4.0f, there.z + out.z * 4.0f, "Wanderer", zone.find_mob(g)->def->level));
  REQUIRE(run_until(zone, sink, t, 5.0f, [&] {
    const AiState s = zone.find_mob(g)->state;
    return s == AiState::Chase || s == AiState::Aggro;
  }));
  CHECK(zone.find_mob(g)->errand == CampErrand::Back);
  // Measured from where the fight began, out there (not from its home by the fire).
  CHECK(horizontal_distance(zone.find_mob(g)->home, there) < 2.0f);
  // They go; it walks back to where the fight began, then home.
  zone.remove_player(p, sink);
  CHECK(run_until(zone, sink, t, 120.0f, [&] { return zone.find_mob(g)->errand == CampErrand::None; }));
  const MobEntity& m = *zone.find_mob(g);
  CHECK(horizontal_distance(m.home, own_home) < 1e-3f);
  CHECK(horizontal_distance(m.pos, own_home) < 1.0f);
  CHECK(m.hp == m.stats.max_hp);
}

TEST_CASE("Phase 41: a cry from the camp calls its errand-goer home", "[zone][camp][errand]") {
  const Content c = errand_content();
  Zone zone(fire_camp("redrock_ogre", 3), c, kDt, 4106);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] {
    const EntityId g = errand_goer(zone);
    return g != 0 && zone.find_mob(g)->errand == CampErrand::Linger;
  }));
  const EntityId g = errand_goer(zone);
  const Vec3 there = zone.find_mob(g)->pos;
  // Someone walks into camp on the far side of the fire from it.
  const float d = std::hypot(there.x, there.z);
  const EntityId p = zone.add_player(at(-there.x / d * 5.0f, -there.z / d * 5.0f, "Intruder", 25));
  REQUIRE(run_until(zone, sink, t, 5.0f, [&] {
    for (EntityId id : members(zone))
      if (zone.find_mob(id)->state == AiState::Chase || zone.find_mob(id)->state == AiState::Aggro) return true;
    return false;
  }));
  run(zone, sink, t, 1.0f);
  CHECK(zone.find_mob(g)->errand == CampErrand::Back);
  CHECK(zone.find_mob(g)->state == AiState::Wander);  // on its way, not waiting out its lingering
  zone.remove_player(p, sink);
}

TEST_CASE("Phase 41: nightfall mid-fight out on an errand keeps the fight's anchor, then the member turns in", "[zone][camp][errand]") {
  const Content c = errand_content();
  Zone zone(fire_camp("redrock_ogre", 2), c, kDt, 4107);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] {
    const EntityId g = errand_goer(zone);
    return g != 0 && zone.find_mob(g)->errand == CampErrand::Linger;
  }));
  const EntityId g = errand_goer(zone);
  const Vec3 own_home = zone.find_mob(g)->errand_home;
  const Vec3 there = zone.find_mob(g)->pos;
  const float d = std::hypot(there.x, there.z);
  const EntityId p = zone.add_player(at(there.x + there.x / d * 4.0f, there.z + there.z / d * 4.0f, "Latecomer", zone.find_mob(g)->def->level));
  REQUIRE(run_until(zone, sink, t, 5.0f, [&] {
    const AiState s = zone.find_mob(g)->state;
    return s == AiState::Chase || s == AiState::Aggro;
  }));
  zone.set_night(true);
  run(zone, sink, t, 1.0f);
  CHECK(horizontal_distance(zone.find_mob(g)->home, there) < 2.0f);  // still measured from out there
  zone.remove_player(p, sink);
  // The fight over, the errand ends (its own home back) and it turns in at its seat.
  CHECK(run_until(zone, sink, t, 120.0f, [&] { return zone.find_mob(g)->sitting; }));
  CHECK(zone.find_mob(g)->errand == CampErrand::None);
  CHECK(horizontal_distance(zone.find_mob(g)->home, own_home) < 1e-3f);
}

TEST_CASE("Phase 41: nobody sets out with nobody else about the fire", "[zone][camp][errand]") {
  const Content c = errand_content();
  Zone zone(fire_camp("redrock_ogre", 2), c, kDt, 4108);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId watch = seat_of(zone, 0);
  REQUIRE(watch != 0);
  // The watch is off well away from the fire (as after chasing someone off): the other stays put.
  const Vec3 away{c.social.camp_errand_max_distance + 20.0f, 0, 0};
  const auto keep_away = [&] {
    MobEntity& w = *zone.find_mob(watch);
    w.pos = w.home = w.dest = away;
  };
  for (int i = 0; i < 20 * 90; ++i) {
    keep_away();
    zone.tick(++t, sink);
    REQUIRE(errand_goer(zone) == 0);
  }
  // Back by the fire, and the other goes.
  zone.find_mob(watch)->pos = zone.find_mob(watch)->home = zone.find_mob(watch)->dest = Vec3{2, 0, 0};
  CHECK(run_until(zone, sink, t, 60.0f, [&] { return errand_goer(zone) != 0; }));
}

TEST_CASE("Phase 41: the generated camps, fires, tents and all, find somewhere to go", "[zone][camp][errand]") {
  const Content c = errand_content();
  for (const char* id : {"saltmarsh_fens", "redrock_badlands"}) {
    INFO(id);
    const ZoneDef* zd = c.find_zone(id);
    REQUIRE(zd != nullptr);
    std::set<std::size_t> camps;
    for (std::size_t i = 0; i < zd->spawns.size(); ++i)
      if (zd->spawns[i].camp) camps.insert(i);
    REQUIRE(camps.size() >= 4);
    Zone zone(*zd, c, kDt, 4109);
    zone.set_night(false);
    RecordingSink sink;
    std::uint32_t t = 0;
    std::set<std::size_t> sent;
    for (int i = 0; i < 20 * 150; ++i) {
      zone.tick(++t, sink);
      zone.for_each_mob([&](const MobEntity& m) {
        // (Lingering where it meant to go: a walk out that timed out short of it lingers too, and does not count.)
        if (m.errand == CampErrand::Linger && camps.count(m.spawn_index) && horizontal_distance(m.pos, m.errand_point) < 1.0f)
          sent.insert(m.spawn_index);
      });
    }
    CHECK(sent.size() * 4 >= camps.size() * 3);  // most camps have had someone out there (a fight may hold one up)
  }
}

TEST_CASE("Phase 41: a stunned member does not set out, nor say it will", "[zone][camp][errand]") {
  const Content c = errand_content();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4110);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 3, "Onlooker", 60));
  for (EntityId id : members(zone))
    if (zone.find_mob(id)->camp_seat > 0) zone.find_mob(id)->stunned_until = ~0u;
  for (int i = 0; i < 20 * 90; ++i) {
    zone.tick(++t, sink);
    REQUIRE(errand_goer(zone) == 0);
  }
  const auto& errand = bark_set("brigand_camp").errand;
  for (const auto& line : said_by(sink, p, "a bandit raider")) CHECK(std::find(errand.begin(), errand.end(), line) == errand.end());
  // Come to, they go about their errands again.
  for (EntityId id : members(zone)) zone.find_mob(id)->stunned_until = 0;
  CHECK(run_until(zone, sink, t, 60.0f, [&] { return errand_goer(zone) != 0; }));
}

TEST_CASE("Phase 41: a fight far out on an errand is not heard at camp", "[zone][camp][errand]") {
  Content c = errand_content();
  c.social.camp_rouse_seconds = 300.0f;  // (roused, nobody would turn in for five minutes)
  Zone zone(fire_camp("redrock_ogre", 3), c, kDt, 4111);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] {
    const EntityId g = errand_goer(zone);
    return g != 0 && zone.find_mob(g)->errand == CampErrand::Linger && horizontal_distance(zone.find_mob(g)->pos, zone.find_mob(g)->errand_point) < 1.0f;
  }));
  const EntityId g = errand_goer(zone);
  const Vec3 there = zone.find_mob(g)->pos;
  const float d = std::hypot(there.x, there.z);
  REQUIRE(d > c.social.camp_errand_min_distance);
  const EntityId p = zone.add_player(at(there.x + there.x / d * 4.0f, there.z + there.z / d * 4.0f, "Ambusher", 25));
  REQUIRE(run_until(zone, sink, t, 5.0f, [&] {
    const AiState s = zone.find_mob(g)->state;
    return s == AiState::Chase || s == AiState::Aggro;
  }));
  run(zone, sink, t, 1.0f);  // (it has cried out by now)
  // Night falls: the one at home who sleeps turns in as usual, the camp never roused.
  zone.set_night(true);
  EntityId sleeper = 0;
  for (EntityId id : members(zone))
    if (id != g && zone.find_mob(id)->camp_seat > 0) sleeper = id;
  REQUIRE(sleeper != 0);
  CHECK(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(sleeper)->sitting; }));
  zone.remove_player(p, sink);
}

TEST_CASE("Phase 41: a walk out that takes too long is given up", "[zone][camp][errand]") {
  const Content c = errand_content();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4112);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] {  // well on its way out
    const EntityId e = errand_goer(zone);
    return e != 0 && zone.find_mob(e)->errand == CampErrand::Out && horizontal_distance(zone.find_mob(e)->pos, zone.find_mob(e)->errand_home) > 5.0f;
  }));
  const EntityId g = errand_goer(zone);
  REQUIRE(zone.find_mob(g)->errand == CampErrand::Out);
  const Vec3 own_home = zone.find_mob(g)->errand_home;
  zone.find_mob(g)->errand_until = t + 1;  // (as if held up on its way far past its time)
  run(zone, sink, t, 0.25f);
  const MobEntity& m = *zone.find_mob(g);
  CHECK(m.errand == CampErrand::None);  // not lingering where it never got
  CHECK(horizontal_distance(m.home, own_home) < 1e-3f);
  CHECK(m.state == AiState::Wander);  // on its way home
  CHECK(horizontal_distance(m.dest, own_home) < 1e-3f);
  // The camp sends another (or the same) after a gap.
  CHECK(run_until(zone, sink, t, 60.0f, [&] { return errand_goer(zone) != 0; }));
}

TEST_CASE("Phase 41: a very slow walker is given all the time its walk takes", "[zone][camp][errand]") {
  Content c = errand_content();
  for (auto& d : c.mobs)
    if (d.id == "bandit_raider") d.run_speed = 0.01f;  // the slowest content allows: 0.004 m/s at its wandering pace
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4113);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] { return errand_goer(zone) != 0; }));
  const MobEntity& m = *zone.find_mob(errand_goer(zone));
  REQUIRE(m.errand == CampErrand::Out);
  const float walk = horizontal_distance(m.pos, m.errand_point) / (0.01f * 0.4f);  // seconds, straight there
  const float deadline = static_cast<float>(m.errand_until - t) * kDt;
  CHECK(deadline >= 2.0f * walk);         // all its walk takes, twice over
  CHECK(deadline <= 2.0f * walk + 31.0f);  // and the half minute more, not some fixed long wait (a tick's rounding)
  CHECK(2.0f * walk + 30.0f < 86400.0f);   // (within the day's cap)
}

TEST_CASE("Phase 41: a member that never wanders still walks home from a walk it gave up", "[zone][camp][errand]") {
  Content c = errand_content();
  for (auto& d : c.mobs)
    if (d.id == "bandit_raider") d.wander_radius = 0.0f;
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4114);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  // Given up on the way out...
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] {
    const EntityId g = errand_goer(zone);
    return g != 0 && horizontal_distance(zone.find_mob(g)->pos, zone.find_mob(g)->errand_home) > 5.0f;
  }));
  const EntityId g = errand_goer(zone);
  const Vec3 own_home = zone.find_mob(g)->errand_home;
  zone.find_mob(g)->errand_until = t + 1;
  CHECK(run_until(zone, sink, t, 60.0f, [&] { return horizontal_distance(zone.find_mob(g)->pos, own_home) < 0.6f; }));
  CHECK(zone.find_mob(g)->errand == CampErrand::None);
  // ...and on the way back.
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] {
    const EntityId h = errand_goer(zone);
    return h != 0 && zone.find_mob(h)->errand == CampErrand::Back && horizontal_distance(zone.find_mob(h)->pos, zone.find_mob(h)->errand_home) > 5.0f;
  }));
  const EntityId h = errand_goer(zone);
  const Vec3 h_home = zone.find_mob(h)->errand_home;
  zone.find_mob(h)->errand_until = t + 1;
  CHECK(run_until(zone, sink, t, 60.0f, [&] { return horizontal_distance(zone.find_mob(h)->pos, h_home) < 0.6f; }));
  CHECK(zone.find_mob(h)->errand == CampErrand::None);
}

namespace {

// Phase 43: what `to` was last told `who` carries ("" = nothing; nullopt = never told), from its EntitySpawn and the
// EntityEquipment after it.
std::optional<std::string> carry_seen(const RecordingSink& sink, EntityId to, EntityId who) {
  std::optional<std::string> carry;
  const auto it = sink.packets.find(to);
  if (it == sink.packets.end()) return carry;
  for (const auto& pk : it->second) {
    proto::EntitySpawn sp;
    proto::EntityEquipment eq;
    if (proto::decode_packet(pk, sp)) {
      if (sp.entity_id == who) carry = sp.carry;
    } else if (proto::decode_packet(pk, eq)) {
      if (eq.entity_id == who) carry = eq.carry;
    }
  }
  return carry;
}

// Runs until an errand-goer is on its way home carrying something (its id; 0 = none within `seconds`).
EntityId carrier(Zone& zone, RecordingSink& sink, std::uint32_t& t, float seconds) {
  EntityId g = 0;
  run_until(zone, sink, t, seconds, [&] {
    g = errand_goer(zone);
    return g != 0 && zone.find_mob(g)->errand == CampErrand::Back && zone.find_mob(g)->carry >= 0;
  });
  return g != 0 && zone.find_mob(g)->carry >= 0 ? g : 0;
}

}  // namespace

TEST_CASE("Phase 43: an errand-goer carries one of its camp's finds home and sets it down with a word", "[zone][camp][errand][carry]") {
  const Content c = errand_content();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4301);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));  // by the fire, far above them
  const EntityId g = carrier(zone, sink, t, 200.0f);
  REQUIRE(g != 0);
  const auto& finds = bark_set("brigand_camp").finds;
  const int k = zone.find_mob(g)->carry;
  REQUIRE(k >= 0);
  REQUIRE(static_cast<std::size_t>(k) < finds.size());
  const std::string& visual = finds[static_cast<std::size_t>(k)].carry;
  const auto& home = finds[static_cast<std::size_t>(k)].home;
  // Those about see it carried (told once it picked it up)...
  CHECK(carry_seen(sink, p, g) == std::optional<std::string>(visual));
  // ...and so does someone who comes by while it is on its way (in what it looks like when it comes into view).
  const EntityId late = zone.add_player(at(1, 0, "Latecomer", 60));
  run(zone, sink, t, 0.5f);
  if (zone.find_mob(g)->carry == k) CHECK(carry_seen(sink, late, g) == std::optional<std::string>(visual));
  // Home: it sets it down, saying one of that find's home lines.
  const std::size_t heard = said_by(sink, p, "a bandit raider").size();
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] { return zone.find_mob(g)->errand == CampErrand::None; }));
  run(zone, sink, t, 0.1f);
  CHECK(zone.find_mob(g)->carry == -1);
  CHECK(carry_seen(sink, p, g) == std::optional<std::string>(""));
  const auto said = said_by(sink, p, "a bandit raider");
  bool set_down = false;
  for (std::size_t i = heard; i < said.size(); ++i) set_down = set_down || std::find(home.begin(), home.end(), said[i]) != home.end();
  CHECK(set_down);
}

TEST_CASE("Phase 43: a fight, a fear, or nightfall, makes an errand-goer drop what it carries", "[zone][camp][errand][carry]") {
  const Content c = errand_content();
  SECTION("a fight") {
    // Ogres: no assist, so the fight out there is the carrier's alone.
    Zone zone(fire_camp("redrock_ogre", 2), c, kDt, 4302);
    zone.set_night(false);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId g = carrier(zone, sink, t, 200.0f);
    REQUIRE(g != 0);
    const Vec3 there = zone.find_mob(g)->pos;
    const EntityId p = zone.add_player(at(there.x + 3.0f, there.z, "Wanderer", zone.find_mob(g)->def->level));
    REQUIRE(run_until(zone, sink, t, 5.0f, [&] {
      const AiState s = zone.find_mob(g)->state;
      return s == AiState::Chase || s == AiState::Aggro;
    }));
    run(zone, sink, t, 0.1f);
    CHECK(zone.find_mob(g)->carry == -1);
    CHECK(carry_seen(sink, p, g) == std::optional<std::string>(""));
    // Once the fight is over it walks home empty-handed, with nothing to say of it.
    zone.remove_player(p, sink);
    CHECK(run_until(zone, sink, t, 120.0f, [&] { return zone.find_mob(g)->errand == CampErrand::None; }));
    CHECK(zone.find_mob(g)->carry == -1);
  }
  SECTION("fear") {
    // A fear drops it at once (fear runs a mob before its errand is thought about, PR #39 review).
    Zone zone(fire_camp("redrock_ogre", 2), c, kDt, 4304);
    zone.set_night(false);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId g = carrier(zone, sink, t, 200.0f);
    REQUIRE(g != 0);
    const Vec3 there = zone.find_mob(g)->pos;
    const EntityId p = zone.add_player(at(there.x + 30.0f, there.z, "Scarer", 1));  // far off, and grey to it
    run(zone, sink, t, 0.1f);
    REQUIRE(zone.find_mob(g)->carry >= 0);
    AbilityDef fear;
    fear.id = fear.name = fear.stack_group = "test_fear";
    fear.spell = true;
    fear.target = TargetType::Enemy;
    EffectDef e;
    e.type = EffectType::Fear;
    e.duration = 6.0f;
    fear.effects.push_back(e);
    zone.force_effect(g, fear, 60, sink, p);
    run(zone, sink, t, 0.1f);
    CHECK((control_bits(zone.find_mob(g)->buffs) & kControlFear) != 0);
    CHECK(zone.find_mob(g)->carry == -1);
    CHECK(carry_seen(sink, p, g) == std::optional<std::string>(""));
  }
  SECTION("nightfall") {
    Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4303);
    zone.set_night(false);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
    const EntityId g = carrier(zone, sink, t, 200.0f);
    REQUIRE(g != 0);
    zone.set_night(true);
    run(zone, sink, t, 0.2f);
    CHECK(zone.find_mob(g)->errand == CampErrand::None);
    CHECK(zone.find_mob(g)->carry == -1);
    CHECK(carry_seen(sink, p, g) == std::optional<std::string>(""));
  }
}

TEST_CASE("Phase 43: a camp whose set has no finds walks home empty-handed, saying nothing of it", "[zone][camp][errand][carry]") {
  Content c = errand_content();
  const int i = c.social.find_barks("brigand_camp");
  REQUIRE(i >= 0);
  c.social.barks[static_cast<std::size_t>(i)].finds.clear();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4304);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
  bool carried = false;
  int back = 0;
  run_until(zone, sink, t, 300.0f, [&] {
    for (EntityId id : members(zone)) carried = carried || zone.find_mob(id)->carry >= 0;
    const EntityId g = errand_goer(zone);
    if (g != 0 && zone.find_mob(g)->errand == CampErrand::Back) ++back;
    return false;
  });
  CHECK(back > 0);
  CHECK_FALSE(carried);
  for (EntityId id : members(zone)) CHECK(carry_seen(sink, p, id).value_or("") == "");
}

namespace {

// Phase 44: what `to` was last told lies by camp `camp`'s fire (nullopt = never told).
std::optional<std::vector<proto::CampPile>> stock_seen(const RecordingSink& sink, EntityId to, int camp = 0) {
  std::optional<std::vector<proto::CampPile>> piles;
  for (const auto& m : sink.all<proto::CampStock>(to))
    if (m.camp == camp) piles = m.piles;
  return piles;
}

int stock_count(const std::optional<std::vector<proto::CampPile>>& piles, const std::string& visual) {
  int n = 0;
  if (piles)
    for (const auto& p : *piles)
      if (p.visual == visual) n += p.count;
  return n;
}

// The camp's first member (any will do to leave a find).
EntityId any_member(Zone& zone) {
  const auto ids = members(zone);
  return ids.empty() ? 0 : ids.front();
}

}  // namespace

TEST_CASE("Phase 44: what an errand-goer sets down is left by the fire, in a pile on the ring, and goes in time", "[zone][camp][errand][stock]") {
  Content c = errand_content();
  c.social.camp_stock_min = c.social.camp_stock_max = 40.0f;
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4401);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
  run(zone, sink, t, 1.1f);
  CHECK_FALSE(stock_seen(sink, p).has_value());  // nothing by the fire yet: nothing said
  const EntityId g = carrier(zone, sink, t, 200.0f);
  REQUIRE(g != 0);
  const auto& find = bark_set("brigand_camp").finds[static_cast<std::size_t>(zone.find_mob(g)->carry)];
  REQUIRE_FALSE(find.left.empty());
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] { return zone.find_mob(g)->errand == CampErrand::None; }));
  run(zone, sink, t, 1.1f);
  const auto piles = stock_seen(sink, p);
  REQUIRE(piles.has_value());
  REQUIRE(piles->size() == 1);
  const proto::CampPile& pile = piles->front();
  CHECK(pile.visual == find.left);
  CHECK(pile.count == 1);
  // On the ring round the fire, facing it (+Z toward the fire).
  CHECK(std::abs(std::hypot(pile.x, pile.z) - c.social.camp_stock_radius) < 1e-3f);
  CHECK(std::abs(std::sin(pile.yaw) * pile.x + std::cos(pile.yaw) * pile.z + c.social.camp_stock_radius) < 1e-3f);
  // It lies there through the night (when no more errands come home), and in time it is gone, the ground bare again.
  zone.set_night(true);
  run(zone, sink, t, 30.0f);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 1);
  run(zone, sink, t, 11.0f);
  const auto later = stock_seen(sink, p);
  REQUIRE(later.has_value());
  CHECK(stock_count(later, find.left) == 0);
}

TEST_CASE("Phase 44: a newcomer is told what lies by every fire, and so is a reconnect", "[zone][camp][stock]") {
  ZoneDef zd = fire_camp("bandit_raider", 3);
  MobSpawn far{"bandit_raider", 150, 150, 2, 6.0f};
  far.camp = true;
  zd.spawns.push_back(far);
  zd.obstacles.push_back(Obstacle{150.0f, 150.0f, 0.9f});
  Zone zone(zd, content(), kDt, 4402);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 0.1f);
  const auto& finds = bark_set("brigand_camp").finds;
  EntityId far_member = 0;
  for (EntityId id : members(zone))
    if (zone.find_mob(id)->spawn_index == 1) far_member = id;
  REQUIRE(far_member != 0);
  zone.leave_find(far_member, 0);  // only the far camp has anything by its fire
  run(zone, sink, t, 1.1f);
  const EntityId p = zone.add_player(at(-100, -100, "Newcomer", 60));  // far from both
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(stock_seen(sink, p, 1), finds[0].left) == 1);
  CHECK_FALSE(stock_seen(sink, p, 0).has_value());  // a bare fire is not mentioned
  // A reconnect is told again.
  sink.packets.clear();
  zone.reset_interest(p);
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(stock_seen(sink, p, 1), finds[0].left) == 1);
}

TEST_CASE("Phase 44: a pile grows to its most, then its oldest makes room; a new kind takes the place soonest bare", "[zone][camp][stock]") {
  Content c = content();
  c.social.camp_stock_piles = 1;
  c.social.camp_use_gap_min = c.social.camp_use_gap_max = 3000.0f;  // (Phase 48: nobody uses any of it up)
  c.social.camp_stock_pile_max = 2;
  c.social.camp_stock_min = 100.0f;
  c.social.camp_stock_max = 100.0f;
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4403);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
  run(zone, sink, t, 0.1f);
  const auto& finds = bark_set("brigand_camp").finds;
  REQUIRE(finds.size() >= 2);
  REQUIRE(finds[0].left != finds[1].left);
  const EntityId m = any_member(zone);
  zone.leave_find(m, 0);
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(stock_seen(sink, p), finds[0].left) == 1);
  run(zone, sink, t, 10.0f);
  zone.leave_find(m, 0);
  zone.leave_find(m, 0);  // the pile is full: the first one left makes room
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(stock_seen(sink, p), finds[0].left) == 2);
  // The oldest went to make room: the pile lasts until the newer two go, not one fewer from the first's time.
  run(zone, sink, t, 92.0f);  // past the first's time (about 101 s after it was left), short of the others'
  CHECK(stock_count(stock_seen(sink, p), finds[0].left) == 2);
  // Another kind, with the one place taken: it takes it.
  zone.leave_find(m, 1);
  run(zone, sink, t, 1.1f);
  const auto piles = stock_seen(sink, p);
  CHECK(stock_count(piles, finds[0].left) == 0);
  CHECK(stock_count(piles, finds[1].left) == 1);
}

TEST_CASE("Phase 44: a full pile makes room by its oldest find, however long the others last", "[zone][camp][stock]") {
  // (Local CodeRabbit review: the first left goes, not the one that would go soonest.)
  Content c = content();
  c.social.camp_stock_piles = 1;
  c.social.camp_use_gap_min = c.social.camp_use_gap_max = 3000.0f;  // (Phase 48: nobody uses any of it up)
  c.social.camp_stock_pile_max = 2;
  c.social.camp_stock_min = c.social.camp_stock_max = 200.0f;
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4407);  // (holds `c` by reference: its times change below)
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
  run(zone, sink, t, 0.1f);
  const auto& left = bark_set("brigand_camp").finds[0].left;
  const EntityId m = any_member(zone);
  zone.leave_find(m, 0);  // the oldest, lasting long
  c.social.camp_stock_min = c.social.camp_stock_max = 20.0f;
  run(zone, sink, t, 1.0f);
  zone.leave_find(m, 0);
  zone.leave_find(m, 0);  // full: the long-lasting first one makes room
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(stock_seen(sink, p), left) == 2);
  run(zone, sink, t, 21.0f);
  CHECK(stock_count(stock_seen(sink, p), left) == 0);  // both short ones gone, and nothing left of the first
}

TEST_CASE("Phase 44: a find whose time is up makes room before the oldest still there", "[zone][camp][stock]") {
  // (Local CodeRabbit review: one gone since the last once-a-second sweep must not push out one still there.)
  Content c = content();
  c.social.camp_stock_piles = 1;
  c.social.camp_use_gap_min = c.social.camp_use_gap_max = 3000.0f;  // (Phase 48: nobody uses any of it up)
  c.social.camp_stock_pile_max = 2;
  c.social.camp_stock_min = c.social.camp_stock_max = 200.0f;
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4408);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
  run(zone, sink, t, 0.1f);
  const auto& left = bark_set("brigand_camp").finds[0].left;
  const EntityId m = any_member(zone);
  // Past a sweep (once a second, on ticks a multiple of 20), so the next sweep is a second away.
  while (t % 20 != 0) zone.tick(++t, sink);
  zone.leave_find(m, 0);  // A: lasts long
  c.social.camp_stock_min = c.social.camp_stock_max = 0.5f;  // (shorter than any content allows: between sweeps)
  zone.leave_find(m, 0);  // B: gone in half a second
  zone.tick(++t, sink);
  for (int i = 0; i < 12; ++i) zone.tick(++t, sink);  // B's time is up, the next sweep not yet come
  c.social.camp_stock_min = c.social.camp_stock_max = 200.0f;
  zone.leave_find(m, 0);  // C (lasting long too): B makes room, not A
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(stock_seen(sink, p), left) == 2);
}

TEST_CASE("Phase 44: nothing is left by the fire of a find that leaves nothing, nor with no places for piles", "[zone][camp][stock]") {
  SECTION("a find with no left visual") {
    Content c = content();
    const int i = c.social.find_barks("brigand_camp");
    REQUIRE(i >= 0);
    for (auto& f : c.social.barks[static_cast<std::size_t>(i)].finds) f.left.clear();
    Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4404);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
    run(zone, sink, t, 0.1f);
    zone.leave_find(any_member(zone), 0);
    run(zone, sink, t, 1.1f);
    CHECK_FALSE(stock_seen(sink, p).has_value());
  }
  SECTION("no piles") {
    Content c = content();
    c.social.camp_stock_piles = 0;
    Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4405);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
    run(zone, sink, t, 0.1f);
    zone.leave_find(any_member(zone), 0);
    run(zone, sink, t, 1.1f);
    CHECK_FALSE(stock_seen(sink, p).has_value());
  }
}

TEST_CASE("Phase 44: what is left stays by the fire when the camp is struck down", "[zone][camp][stock]") {
  Zone zone(fire_camp("bandit_raider", 2), content(), kDt, 4406);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 0.1f);
  const auto& finds = bark_set("brigand_camp").finds;
  zone.leave_find(any_member(zone), 1);
  for (EntityId id : members(zone)) zone.gm_kill_mob(id, sink);
  const EntityId p = zone.add_player(at(40, 0, "Scavenger", 60));
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(stock_seen(sink, p), finds[1].left) == 1);
}

TEST_CASE("Phase 44: one setting off across a zone line is still told of the piles (the crossing may be called off)", "[zone][camp][stock]") {
  // (PR #40 review: a transfer called off clears `transferring` without telling it again.)
  Zone zone(fire_camp("bandit_raider", 3), content(), kDt, 4409);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 0, "Birdwatcher", 60));
  run(zone, sink, t, 1.1f);
  const auto& left = bark_set("brigand_camp").finds[0].left;
  zone.find(p)->transferring = true;
  zone.leave_find(any_member(zone), 0);
  for (int i = 0; i < 25; ++i) zone.tick(++t, sink);  // past the next once-a-second sweep
  zone.find(p)->transferring = false;  // called off: it stays
  CHECK(stock_count(stock_seen(sink, p), left) == 1);
}

// ------------------------------------------------------------------ Phase 48: what lies by the fire, put to use

namespace {

// Uses only when a test asks for one (hurry_chore), nobody off on errands, and short work of it.
Content chore_content() {
  Content c = content();
  c.social.camp_use_gap_min = c.social.camp_use_gap_max = 3000.0f;
  c.social.camp_errand_gap_min = c.social.camp_errand_gap_max = 3000.0f;
  c.social.camp_use_min = c.social.camp_use_max = 6.0f;
  c.social.camp_fire_high = 20.0f;
  return c;
}

EntityId busy_one(Zone& zone) {
  for (EntityId id : members(zone))
    if (zone.find_mob(id)->chore != CampChore::None) return id;
  return 0;
}

std::optional<proto::CampStock> stock_msg(const RecordingSink& sink, EntityId to, int camp = 0) {
  std::optional<proto::CampStock> last;
  for (const auto& m : sink.all<proto::CampStock>(to))
    if (m.camp == camp) last = m;
  return last;
}

int find_of(const char* set, CampUse use) {
  const auto& finds = bark_set(set).finds;
  for (std::size_t i = 0; i < finds.size(); ++i)
    if (finds[i].use == use) return static_cast<int>(i);
  FAIL("no such find");
  return -1;
}

// Someone at the camp sets about using the pile (0 = nobody did).
EntityId set_to(Zone& zone, RecordingSink& sink, std::uint32_t& t) {
  zone.hurry_chore(any_member(zone));
  run_until(zone, sink, t, 60.0f, [&] { return busy_one(zone) != 0; });
  return busy_one(zone);
}

bool says_one_of(const RecordingSink& sink, EntityId to, const std::string& who, const std::vector<std::string>& lines) {
  for (const auto& l : said_by(sink, to, who))
    if (std::find(lines.begin(), lines.end(), l) != lines.end()) return true;
  return false;
}

}  // namespace

TEST_CASE("Phase 48: a log from the woodpile feeds the fire, which burns high a while", "[zone][camp][chore]") {
  const Content c = chore_content();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4801);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
  run(zone, sink, t, 0.1f);
  const int wood = find_of("brigand_camp", CampUse::Feed);
  const CampFind& find = bark_set("brigand_camp").finds[static_cast<std::size_t>(wood)];
  zone.leave_find(any_member(zone), wood);
  zone.leave_find(any_member(zone), wood);
  run(zone, sink, t, 1.1f);
  REQUIRE(stock_msg(sink, p));
  CHECK_FALSE(stock_msg(sink, p)->fire_high);
  CHECK(std::abs(stock_msg(sink, p)->fire_x) + std::abs(stock_msg(sink, p)->fire_z) < 1e-3f);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 2);
  const EntityId who = set_to(zone, sink, t);
  REQUIRE(who != 0);
  // It takes one up at the pile and carries it to the fire.
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(who)->chore == CampChore::ToFire; }));
  const Vec3 at_pile = zone.find_mob(who)->pos;
  CHECK(std::abs(std::hypot(at_pile.x, at_pile.z) - (c.social.camp_stock_radius - 0.95f)) < 0.6f);
  run(zone, sink, t, 1.1f);
  CHECK(zone.find_mob(who)->carry == wood);
  CHECK(carry_seen(sink, p, who).value_or("") == find.carry);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 1);
  REQUIRE(run_until(zone, sink, t, 30.0f, [&] { return zone.find_mob(who)->chore == CampChore::None; }));
  const MobEntity& m = *zone.find_mob(who);
  CHECK(std::hypot(m.pos.x, m.pos.z) < 2.4f);
  CHECK(std::sin(m.yaw) * m.pos.x + std::cos(m.yaw) * m.pos.z > 1.0f);  // facing it (forward is -Z at yaw 0)
  run(zone, sink, t, 1.1f);
  CHECK(carry_seen(sink, p, who).value_or("") == "");
  CHECK(says_one_of(sink, p, m.def->name, find.say));
  CHECK(stock_msg(sink, p)->fire_high);
  // While it burns high no more wood goes on it.
  zone.hurry_chore(who);
  run(zone, sink, t, 10.0f);
  CHECK(busy_one(zone) == 0);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 1);
  // A newcomer sees it too; then it burns down.
  const EntityId late = zone.add_player(at(60, 60, "Newcomer", 60));
  run(zone, sink, t, 1.1f);
  REQUIRE(stock_msg(sink, late));
  CHECK(stock_msg(sink, late)->fire_high);
  run(zone, sink, t, 10.0f);
  CHECK_FALSE(stock_msg(sink, late)->fire_high);
}

TEST_CASE("Phase 48: a fire burning high over bare ground is told to a newcomer", "[zone][camp][chore]") {
  const Content c = chore_content();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4802);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 0.1f);
  zone.leave_find(any_member(zone), find_of("brigand_camp", CampUse::Feed));
  const EntityId who = set_to(zone, sink, t);
  REQUIRE(who != 0);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(who)->chore == CampChore::None; }));
  const EntityId p = zone.add_player(at(50, 50, "Newcomer", 60));
  run(zone, sink, t, 1.1f);
  REQUIRE(stock_msg(sink, p));
  CHECK(stock_msg(sink, p)->piles.empty());
  CHECK(stock_msg(sink, p)->fire_high);
}

TEST_CASE("Phase 48: someone works at the game by the fire till it is used up", "[zone][camp][chore]") {
  const Content c = chore_content();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4803);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
  run(zone, sink, t, 0.1f);
  const int game = find_of("brigand_camp", CampUse::Work);
  const CampFind& find = bark_set("brigand_camp").finds[static_cast<std::size_t>(game)];
  zone.leave_find(any_member(zone), game);
  zone.leave_find(any_member(zone), game);  // (Phase 55: the last of it is kept for supper)
  const EntityId who = set_to(zone, sink, t);
  REQUIRE(who != 0);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(who)->chore == CampChore::AtPile; }));
  const Vec3 stands = zone.find_mob(who)->pos;
  run(zone, sink, t, 4.0f);
  CHECK(zone.find_mob(who)->working);
  int flags2 = 0;  // as the player was last told
  for (const auto& sn : sink.all<proto::Snapshot>(p))
    for (const auto& e : sn.entities)
      if (e.entity_id == who) flags2 = e.flags2;
  CHECK((flags2 & kFlag2Working) != 0);
  CHECK(horizontal_distance(zone.find_mob(who)->pos, stands) < 0.01f);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 2);  // not yet
  CHECK(says_one_of(sink, p, zone.find_mob(who)->def->name, find.say));
  run(zone, sink, t, 4.0f);
  CHECK(zone.find_mob(who)->chore == CampChore::None);
  CHECK_FALSE(zone.find_mob(who)->working);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 1);
  // Phase 55: the last of the food is left for supper: nobody works at it by day.
  CHECK(set_to(zone, sink, t) == 0);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 1);
}

TEST_CASE("Phase 48: a giant sits on its rock, awake, and gets up again", "[zone][camp][chore]") {
  const Content c = chore_content();
  Zone zone(fire_camp("ogre_brute", 3), c, kDt, 4804);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 9, "Birdwatcher", 60));
  run(zone, sink, t, 0.1f);
  const int rock = find_of("giant_camp", CampUse::Sit);
  const CampFind& find = bark_set("giant_camp").finds[static_cast<std::size_t>(rock)];
  const ItemVisualDef& v = *content().find_item_visual(find.left);
  CHECK(v.seat > 0.0f);
  zone.leave_find(any_member(zone), rock);
  zone.leave_find(any_member(zone), rock);
  run(zone, sink, t, 1.1f);
  REQUIRE(stock_seen(sink, p)->size() == 1);
  const proto::CampPile pile = stock_seen(sink, p)->front();
  const EntityId who = set_to(zone, sink, t);
  REQUIRE(who != 0);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(who)->sitting; }));
  run(zone, sink, t, 1.1f);
  const MobEntity& m = *zone.find_mob(who);
  CHECK((flags_seen(sink, p, who) & kFlagSitting) != 0);
  // On one of the two, half a place to either side of the pile's middle along its X.
  const float dx = m.pos.x - pile.x;
  const float dz = m.pos.z - pile.z;
  const float along = dx * std::cos(pile.yaw) - dz * std::sin(pile.yaw);
  CHECK(std::abs(std::abs(along) - kStockSpacing * v.scale / 2.0f) < 0.1f);
  CHECK(std::abs(std::hypot(dx, dz) - std::abs(along)) < 0.1f);
  CHECK(std::sin(m.yaw) * m.pos.x + std::cos(m.yaw) * m.pos.z > 3.0f);  // facing the fire
  // Awake: it notices someone from as far off as any of them does.
  CHECK_FALSE(m.bedded);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 2);  // a rock is not used up
  REQUIRE(run_until(zone, sink, t, 10.0f, [&] { return zone.find_mob(who)->chore == CampChore::None; }));
  CHECK_FALSE(zone.find_mob(who)->sitting);
  CHECK(stock_count(stock_seen(sink, p), find.left) == 2);
}

TEST_CASE("Phase 48: one on its way to a rock gives it up when the rocks move", "[zone][camp][chore]") {
  Content c = chore_content();
  Zone zone(fire_camp("redrock_ogre", 2), c, kDt, 4816);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.add_player(at(40, 0, "Onlooker", 60));
  run(zone, sink, t, 1.1f);
  const int rock = find_of("giant_camp", CampUse::Sit);
  zone.leave_find(any_member(zone), rock);
  const EntityId who = set_to(zone, sink, t);
  REQUIRE(who != 0);
  REQUIRE(zone.find_mob(who)->chore == CampChore::ToPile);
  zone.leave_find(any_member(zone), rock);  // a second beside it: the first has moved over
  bool sat = false;
  run_until(zone, sink, t, 60.0f, [&] {
    sat = sat || zone.find_mob(who)->sitting;
    return busy_one(zone) == 0;
  });
  CHECK(busy_one(zone) == 0);
  CHECK_FALSE(sat);
}

TEST_CASE("Phase 48: one on its rock gets up when a rock goes, and notices a foe from afar", "[zone][camp][chore]") {
  Content c = chore_content();
  c.social.camp_use_min = c.social.camp_use_max = 100.0f;
  c.social.camp_stock_min = c.social.camp_stock_max = 60.0f;
  Zone zone(fire_camp("ogre_brute", 2), c, kDt, 4805);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 0.1f);
  const int rock = find_of("giant_camp", CampUse::Sit);
  zone.leave_find(any_member(zone), rock);
  EntityId who = set_to(zone, sink, t);
  REQUIRE(who != 0);
  REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return zone.find_mob(who)->sitting; }));
  REQUIRE(run_until(zone, sink, t, 70.0f, [&] { return !zone.find_mob(who)->sitting; }));  // (the rock's 60 s are up)
  CHECK(zone.find_mob(who)->chore == CampChore::None);
  // Sat down again: a player just inside its full reach, well outside a sleeper's, is set on.
  zone.leave_find(any_member(zone), rock);
  who = set_to(zone, sink, t);
  REQUIRE(who != 0);
  REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return zone.find_mob(who)->sitting; }));
  for (EntityId id : members(zone))
    if (id != who) zone.gm_kill_mob(id, sink);
  const MobEntity& m = *zone.find_mob(who);
  const float d = std::hypot(m.pos.x, m.pos.z);
  const float reach = m.def->aggro_radius * 0.85f;
  REQUIRE(reach > m.def->aggro_radius * c.social.camp_doze_aggro_mult + 1.0f);
  (void)zone.add_player(at(m.pos.x + m.pos.x / d * reach, m.pos.z + m.pos.z / d * reach, "Intruder", m.def->level));
  REQUIRE(run_until(zone, sink, t, 3.0f, [&] { return zone.find_mob(who)->state == AiState::Chase || zone.find_mob(who)->state == AiState::Aggro; }));
  run(zone, sink, t, 0.1f);
  CHECK_FALSE(zone.find_mob(who)->sitting);
  CHECK(zone.find_mob(who)->chore == CampChore::None);
}

TEST_CASE("Phase 48: by night only the watch tends the fire; a cry ends whatever is being done", "[zone][camp][chore]") {
  Content c = chore_content();
  c.social.camp_use_min = c.social.camp_use_max = 100.0f;
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 4806);
  zone.set_night(true);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 60.0f);  // all turned in
  const int game = find_of("brigand_camp", CampUse::Work);
  zone.leave_find(any_member(zone), game);
  zone.leave_find(any_member(zone), game);  // (Phase 55: the last of it is kept for supper)
  const EntityId who = set_to(zone, sink, t);
  REQUIRE(who != 0);
  CHECK(zone.find_mob(who)->camp_seat == 0);
  REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return zone.find_mob(who)->working; }));
  for (EntityId id : members(zone))
    if (id != who) CHECK(zone.find_mob(id)->sitting);
  // Someone walks up: the watch cries out and goes for them, the work forgotten and the game left.
  const EntityId p = zone.add_player(at(zone.find_mob(who)->pos.x + 3.0f, zone.find_mob(who)->pos.z, "Intruder", 5));
  REQUIRE(run_until(zone, sink, t, 3.0f, [&] { return zone.find_mob(who)->chore == CampChore::None; }));
  CHECK_FALSE(zone.find_mob(who)->working);
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(stock_seen(sink, p), bark_set("brigand_camp").finds[static_cast<std::size_t>(game)].left) == 2);
}

TEST_CASE("Phase 48: nightfall sends one busy by the fire to bed, and one struck down at it leaves it to another", "[zone][camp][chore]") {
  Content c = chore_content();
  c.social.camp_use_min = c.social.camp_use_max = 200.0f;
  c.social.camp_use_gap_min = c.social.camp_use_gap_max = 5.0f;
  Zone zone(fire_camp("ogre_brute", 3), c, kDt, 4807);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 0.1f);
  zone.leave_find(any_member(zone), find_of("giant_camp", CampUse::Sit));
  // Whoever sits there is struck down until it is not the watch (which would stay up).
  EntityId who = 0;
  for (int i = 0; i < 4; ++i) {
    REQUIRE(run_until(zone, sink, t, 120.0f, [&] {
      who = busy_one(zone);
      return who != 0 && zone.find_mob(who)->sitting;
    }));
    if (zone.find_mob(who)->camp_seat != 0) break;
    zone.gm_kill_mob(who, sink);
  }
  REQUIRE(zone.find_mob(who)->camp_seat > 0);
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(who)->bedded && zone.find_mob(who)->sitting && zone.find_mob(who)->state == AiState::Idle; }));
  CHECK(zone.find_mob(who)->chore == CampChore::None);
  CHECK(horizontal_distance(zone.find_mob(who)->pos, seat_point(zone.find_mob(who)->camp_seat, 3)) < 0.6f);
}

// ------------------------------------------------------------------ Phase 50: the fire built up at dusk

TEST_CASE("Phase 50: at dusk the watch builds the fire up, with a word and nothing from the piles", "[zone][camp][chore]") {
  const Content c = chore_content();
  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 5001);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
  run(zone, sink, t, 0.1f);
  const int wood = find_of("brigand_camp", CampUse::Feed);
  const std::string& pile = bark_set("brigand_camp").finds[static_cast<std::size_t>(wood)].left;
  zone.leave_find(any_member(zone), wood);
  run(zone, sink, t, 30.0f);
  CHECK(busy_one(zone) == 0);  // not by day
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return busy_one(zone) != 0; }));
  const EntityId who = busy_one(zone);
  CHECK(zone.find_mob(who)->camp_seat == 0);
  REQUIRE(run_until(zone, sink, t, 30.0f, [&] { return zone.find_mob(who)->chore == CampChore::None; }));
  const MobEntity& m = *zone.find_mob(who);
  CHECK(std::hypot(m.pos.x, m.pos.z) < 2.4f);
  CHECK(std::hypot(m.pos.x, m.pos.z) > 1.0f);  // beside it, not in it
  CHECK(std::sin(m.yaw) * m.pos.x + std::cos(m.yaw) * m.pos.z > 1.0f);  // facing it
  run(zone, sink, t, 1.1f);
  REQUIRE(stock_msg(sink, p));
  CHECK(stock_msg(sink, p)->fire_high);
  CHECK(says_one_of(sink, p, m.def->name, bark_set("brigand_camp").stoke));
  CHECK(stock_count(stock_seen(sink, p), pile) == 1);  // the woodpile is as it was
  // Once a night: it burns down, and is not built up again till the next dusk.
  run(zone, sink, t, 21.0f);
  CHECK_FALSE(stock_msg(sink, p)->fire_high);
  run(zone, sink, t, 60.0f);
  CHECK(busy_one(zone) == 0);
  CHECK_FALSE(stock_msg(sink, p)->fire_high);
  zone.set_night(false);
  run(zone, sink, t, 30.0f);
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return busy_one(zone) != 0; }));
}

TEST_CASE("Phase 50: a camp loaded by night has its fire going; dawn, or a fight, calls the watch off", "[zone][camp][chore]") {
  const Content c = chore_content();
  RecordingSink sink;
  std::uint32_t t = 0;
  Zone dark(fire_camp("bandit_raider", 3), c, kDt, 5002);
  dark.set_night(true);
  CHECK_FALSE(run_until(dark, sink, t, 40.0f, [&] { return busy_one(dark) != 0; }));

  Zone zone(fire_camp("bandit_raider", 3), c, kDt, 5003);
  zone.set_night(false);
  t = 0;
  run(zone, sink, t, 0.1f);
  zone.set_night(true);
  zone.set_night(false);  // (the hour turned back before it got round to it)
  CHECK_FALSE(run_until(zone, sink, t, 40.0f, [&] { return busy_one(zone) != 0; }));
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return busy_one(zone) != 0; }));
  zone.set_night(false);  // (or once it had set off)
  zone.tick(++t, sink);
  CHECK(busy_one(zone) == 0);
  CHECK_FALSE(run_until(zone, sink, t, 40.0f, [&] { return busy_one(zone) != 0; }));
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return busy_one(zone) != 0; }));
  const EntityId who = busy_one(zone);
  zone.add_player(at(zone.find_mob(who)->pos.x + 2.0f, zone.find_mob(who)->pos.z, "Intruder", 5));
  REQUIRE(run_until(zone, sink, t, 3.0f, [&] { return zone.find_mob(who)->chore == CampChore::None; }));
  CHECK(zone.find_mob(who)->state != AiState::Idle);
  CHECK(zone.find_mob(who)->state != AiState::Wander);
}

TEST_CASE("Phase 50: every camp's people have a word for building up the fire", "[content][camp][chore]") {
  int camps = 0;
  for (const auto& z : content().zones)
    for (const auto& sp : z.spawns) {
      if (!sp.camp) continue;
      const MobDef* m = content().find_mob(sp.mob);
      REQUIRE(m != nullptr);
      INFO(z.id << " " << sp.mob);
      CHECK_FALSE(bark_set(m->barks.c_str()).stoke.empty());
      ++camps;
    }
  CHECK(camps > 0);
}

TEST_CASE("Phase 48: every find the camps leave by their fires has a use, with something said", "[content][camp][chore]") {
  std::set<CampUse> uses;
  for (const auto& b : content().social.barks)
    for (const auto& f : b.finds) {
      INFO(b.id << " " << f.carry);
      CHECK(f.use != CampUse::None);
      CHECK_FALSE(f.say.empty());
      uses.insert(f.use);
    }
  CHECK(uses.size() == 3);
}

TEST_CASE("Phase 48: broken uses, seats and load times are refused", "[content][camp][chore]") {
  using nlohmann::json;
  const auto error_with = [](const std::function<void(ContentDocs&)>& change) {
    ContentDocs d = read_content_docs(EF_CONTENT_DIR);
    change(d);
    try {
      (void)parse_content(d);
    } catch (const std::exception& e) {
      return std::string(e.what());
    }
    return std::string{};
  };
  const auto find0 = [](ContentDocs& d) -> json& {
    for (auto& b : d.social["town"]["barks"])
      if (b.contains("finds")) return b["finds"][0];
    throw std::runtime_error("no finds");
  };
  const auto visual = [](ContentDocs& d, const char* id) -> json& {
    for (auto& v : d.models["item_visuals"])
      if (v["id"] == id) return v;
    throw std::runtime_error("no visual");
  };
  const auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  CHECK(error_with([](ContentDocs&) {}).empty());
  CHECK(has(error_with([&](ContentDocs& d) { find0(d)["use"] = "burn"; }), "use must be feed, work or sit"));
  CHECK(has(error_with([&](ContentDocs& d) { find0(d)["use"] = "sit"; }), "has no seat to sit on"));
  CHECK(has(error_with([&](ContentDocs& d) { find0(d).erase("left"); }), "use needs a left visual"));
  CHECK(has(error_with([&](ContentDocs& d) { find0(d).erase("use"); }), "say needs a use"));
  CHECK(has(error_with([&](ContentDocs& d) { find0(d)["say"].push_back("For {player}."); }), "say line"));
  CHECK(has(error_with([](ContentDocs& d) { d.social["camp"]["use_gap_seconds"] = {1, 5}; }), "use_gap_seconds must be"));
  CHECK(has(error_with([](ContentDocs& d) { d.social["camp"]["use_seconds"] = {20, 10}; }), "use_seconds must be"));
  CHECK(has(error_with([](ContentDocs& d) { d.social["camp"]["fire_high_seconds"] = 0; }), "fire_high_seconds must be"));
  CHECK(has(error_with([](ContentDocs& d) { d.social["town"]["load_seconds"] = {0, 540}; }), "load_seconds must be"));
  CHECK(has(error_with([&](ContentDocs& d) { visual(d, "stock_rock")["seat"] = -1; }), "seat must be 0..3"));
  CHECK(has(error_with([&](ContentDocs& d) { visual(d, "carry_sack")["seat"] = 0.4; }), "only a stock visual has a seat"));
}
