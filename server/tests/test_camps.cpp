// Phase 39: wild camps. A camp's members sleep round its fire at night, all but the one keeping watch; asleep they
// notice a player only close by; one who spots someone cries out and the whole camp is up a while.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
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
  for (const auto& line : day) CHECK(std::find(bark_set("brigand_camp").day.begin(), bark_set("brigand_camp").day.end(), line) != bark_set("brigand_camp").day.end());
  // At night only the watch talks, of the night (from dusk on: not the others on their way to bed either).
  zone.set_night(true);
  const std::size_t before = sink.all<proto::ChatMessage>(p).size();
  std::set<EntityId> talkers;
  for (int i = 0; i < 20 * 900; ++i) {
    zone.tick(++t, sink);
  }
  const auto all = sink.all<proto::ChatMessage>(p);
  for (std::size_t i = before; i < all.size(); ++i) {
    if (all[i].channel != kChatSay) continue;
    talkers.insert(all[i].speaker);
    CHECK(std::find(bark_set("brigand_camp").night.begin(), bark_set("brigand_camp").night.end(), all[i].text) != bark_set("brigand_camp").night.end());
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
