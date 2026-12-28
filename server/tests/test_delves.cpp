// Phase 66: delves. The rules (which ways down there are, how a floor is made, what it pays, the week's list), the content
// and its checks, a floor played out in its zone, and over the wire: opened, joined, gone deeper, left, lost, and hostile traffic.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "game/delves.hpp"
#include "server_support.hpp"
#include "zone_support.hpp"

using namespace zt;
using Catch::Approx;

namespace {

const DelveContent& dc() { return content().delves; }

// Something that kills whoever stands there, wherever that is.
MobDef reaper() {
  MobDef d = mob("mirefolk_spearman");
  d.name = "a reaper";
  d.level = 60;
  d.damage_mult = 30.0f;
  d.aggro_radius = 20.0f;
  return d;
}
const MobDef& the_reaper() {
  static const MobDef d = reaper();
  return d;
}

// A floor with players on it, as the game server makes one.
struct Floor {
  std::unique_ptr<ZoneDef> def;
  std::unique_ptr<Zone> zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId me = 0;

  explicit Floor(std::vector<const char*> twists = {}, int depth = 1, int level = 20, int company = 1, const char* place = "beast_pits") {
    const DelvePlace* where = dc().place(place);
    REQUIRE(where);
    DelveSetup s;
    s.place = where;
    for (const char* id : twists) {
      REQUIRE(dc().twist(id));
      s.twists.push_back(dc().twist(id));
    }
    s.depth = depth;
    s.level = delve_level(dc().rules, level, depth, content().rules.max_level);
    s.company = company;
    s.door = {"emberhold", {3.0f, 0.0f, 4.0f}, 0.0f};
    def = delve_zone(*where, "delve:1:1", "The Floor", delve_rooms(dc().rules, depth), 4242, s.level);
    REQUIRE(def);
    zone = std::make_unique<Zone>(*def, content(), kDt, 66);
    zone->start_delve(std::move(s));
    REQUIRE(zone->delve());
    me = add("Aldric", level);
  }
  EntityId add(const char* name, int level) {
    const ZoneEntryDef* in = def->find_entry("in");
    REQUIRE(in);
    return zone->add_player(geared(as_class(at(in->at.x, in->at.z, name, level), "warrior")));
  }
  const DelveFloor& f() { return *zone->delve(); }
  void run(int n, bool safe = true) {
    for (int i = 0; i < n; ++i) {
      if (safe) zone->for_each_player([&](const PlayerEntity& p) { if (!p.dead) zone->find(p.id)->hp = zone->find(p.id)->stats.max_hp; });
      zone->tick(++t, sink);
    }
  }
  std::vector<EntityId> of(DelveRole role) {
    std::vector<EntityId> out;
    zone->for_each_mob([&](const MobEntity& m) { if (m.delve_role == role && m.alive()) out.push_back(m.id); });
    std::sort(out.begin(), out.end());
    return out;
  }
  void slay(EntityId id) {
    for (int i = 0; i < 600; ++i) {
      MobEntity* m = zone->find_mob(id);
      if (!m || !m->alive()) return;
      PlayerEntity* p = zone->find(me);
      p->pos = {m->pos.x + 1.0f, m->pos.y, m->pos.z};
      p->yaw = -static_cast<float>(std::atan2(m->pos.x - p->pos.x, p->pos.z - m->pos.z));
      m->hp = 1;
      if (p->target != id) zone->set_target(me, id, sink);
      if (!p->auto_attack) zone->set_auto_attack(me, true, sink);
      run(1);
    }
    FAIL("it would not die");
  }
  void die() {
    PlayerEntity* p = zone->find(me);
    const EntityId killer = zone->spawn_mob(the_reaper(), {p->pos.x + 1.0f, 0.0f, p->pos.z});
    for (int i = 0; i < 1200 && !p->dead; ++i) run(1, false);
    REQUIRE(p->dead);
    zone->gm_kill_mob(killer, sink);
  }
  void slay_folk() {
    for (int i = 0; i < 100 && f().phase == DelvePhase::Folk; ++i) {
      const auto left = of(DelveRole::Folk);
      if (left.empty()) break;
      slay(left.front());
      run(21);
    }
    REQUIRE(f().phase == DelvePhase::Keeper);
  }
};

void make_admin(wire::Harness& h, const std::string& user) {
  wire::Client first(h);
  first.hello();
  REQUIRE(first.tls_login(user, "password123", true).ok);
  h.server->on_disconnect(first.peer);
  h.db.post([user](ef::db::Repository& repo, ef::db::DbWorker&) { REQUIRE(repo.set_account_admin(user, true) == ef::db::DbStatus::Ok); });
}

std::uint64_t enter(wire::Harness& h, wire::Client& c, const std::string& user, const std::string& name, bool known = false) {
  c.login(user, "password123", !known);
  c.send(proto::CharCreate{name, "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  const std::uint64_t id = h.last<proto::CharCreateResult>(c.peer)->character.id;
  c.send(proto::EnterWorld{id});
  h.tick(2);
  return id;
}

int told(const wire::Harness& h, const wire::Client& c, const std::string& needle) {
  int n = 0;
  for (const auto& m : h.received<proto::ChatMessage>(c.peer)) n += m.text.find(needle) != std::string::npos ? 1 : 0;
  return n;
}

// The zone somebody is in, and them in it.
std::pair<Zone*, PlayerEntity*> where_is(wire::Harness& h, const std::vector<std::string>& zones, const std::string& name) {
  for (const auto& id : zones)
    if (Zone* z = h.server->zone(id)) {
      PlayerEntity* found = nullptr;
      z->for_each_player([&](const PlayerEntity& p) { if (p.name == name) found = z->find(p.id); });
      if (found) return {z, found};
    }
  return {nullptr, nullptr};
}

EntityId by_the_warden(wire::Harness& h, const std::string& name, float beside = 2.0f) {
  Zone* city = h.server->zone("emberhold");
  REQUIRE(city);
  const NpcEntity* warden = nullptr;
  city->for_each_npc([&](const NpcEntity& n) { if (n.def->role == "delver") warden = &n; });
  REQUIRE(warden);
  auto [z, p] = where_is(h, {"emberhold"}, name);
  REQUIRE(p);
  p->pos = {warden->pos.x + beside, warden->pos.y, warden->pos.z};
  return warden->id;
}

}  // namespace

TEST_CASE("Delve ways: three places, each with its twists, the same from the same seed", "[delves]") {
  std::set<std::string> places;
  std::set<std::string> twists;
  for (std::uint64_t seed = 1; seed <= 200; ++seed) {
    for (const int depth : {1, 5, 10}) {
      const auto ways = delve_ways(dc(), depth, seed, "beast_pits");
      REQUIRE(ways.size() == static_cast<std::size_t>(kDelveWays));
      std::set<std::string> here;
      std::set<std::string> first;
      for (const DelveWay& w : ways) {
        here.insert(w.place->id);
        CHECK(w.place->id != "beast_pits");
        CHECK(static_cast<int>(w.twists.size()) == delve_twist_count(dc().rules, depth));
        std::set<const DelveTwist*> own(w.twists.begin(), w.twists.end());
        CHECK(own.size() == w.twists.size());  // no twist twice
        first.insert(w.twists.front()->id);
        for (const DelveTwist* t : w.twists) twists.insert(t->id);
        CHECK(w.seed != 0);
        CHECK(w.seed < 0x80000000u);
      }
      CHECK(here.size() == ways.size());
      CHECK(first.size() == ways.size());
      places.insert(here.begin(), here.end());
      const auto again = delve_ways(dc(), depth, seed, "beast_pits");
      for (std::size_t i = 0; i < ways.size(); ++i) {
        CHECK(again[i].place == ways[i].place);
        CHECK(again[i].twists == ways[i].twists);
        CHECK(again[i].seed == ways[i].seed);
      }
    }
  }
  CHECK(places.size() == dc().places.size() - 1);
  CHECK(twists.size() == dc().twists.size());
  CHECK(delve_ways(dc(), 1, 7)[0].seed != delve_ways(dc(), 2, 7)[0].seed);
  CHECK(delve_ways(DelveContent{}, 1, 7).empty());
}

TEST_CASE("Delve rules: a floor's level, size, strength and pay", "[delves]") {
  const DelveRules& r = dc().rules;
  CHECK(delve_twist_count(r, 1) == 1);
  CHECK(delve_twist_count(r, 4) == 1);
  CHECK(delve_twist_count(r, 5) == 2);
  CHECK(delve_twist_count(r, 99) == 3);
  CHECK(delve_level(r, 1, 1, 60) == r.min_level);
  CHECK(delve_level(r, 20, 1, 60) == 20);
  CHECK(delve_level(r, 20, 5, 60) == 21);
  CHECK(delve_level(r, 20, 99, 60) == 20 + r.most_levels);
  CHECK(delve_level(r, 99, 1, 60) == 60);
  CHECK(delve_rooms(r, 1) == r.rooms);
  CHECK(delve_rooms(r, 4) == r.rooms + 1);
  CHECK(delve_rooms(r, 99) == r.most_rooms);
  CHECK(delve_pack(r, 1, 0) == r.pack);
  CHECK(delve_pack(r, 3, 1) == r.pack + 2);
  CHECK(delve_pack(r, 6, 0) == r.pack + 2);
  CHECK(delve_need(r, 10) == 6);
  CHECK(delve_need(r, 1) == 1);
  CHECK(delve_need(r, 0) == 0);
  CHECK(delve_falls(r, 0) == r.falls + 1);
  CHECK(delve_falls(r, 40) == r.falls + kDelvePlayers);

  const DelveMight one = delve_might(r, 1, 1, false);
  CHECK(one.health == Approx(1.0f));
  CHECK(one.damage == Approx(1.0f));
  const DelveMight deep = delve_might(r, 11, 1, false);
  CHECK(deep.health == Approx(1.0f + 10.0f * r.health_per_depth));
  CHECK(delve_might(r, 1, 6, true).health > delve_might(r, 1, 6, false).health);
  CHECK(delve_might(r, 1, 60, true).health == Approx(delve_might(r, 1, 6, true).health));

  const DelveTwist plain;
  CHECK(delve_seconds(plain, 7) == 0);
  CHECK(delve_seconds(*dc().twist("falling_roof"), 7) == 560);
  const DelvePay first = delve_pay(r, 30, 1, plain, false);
  CHECK(first.kills == Approx(8.0));
  CHECK(first.tallies == 2);
  CHECK(first.coin == 728);
  const DelvePay fourth = delve_pay(r, 30, 4, *dc().twist("gilded"), true);
  CHECK(fourth.tallies == 4);  // one more for the depth, one for the champion
  CHECK(fourth.coin > first.coin * 2);
  const DelvePay last = delve_pay(r, 60, 99, plain, false);
  CHECK(last.kills == Approx(24.0));
  CHECK(last.tallies == r.most_tallies);
  double before = 0.0;
  for (int d = 1; d <= kDelveDeepest; ++d) {  // deeper never pays worse
    const DelvePay p = delve_pay(r, 40, d, plain, false);
    CHECK(p.kills >= before);
    before = p.kills;
  }
}

TEST_CASE("Delve twists add up", "[delves]") {
  const DelveTwist t = delve_combine({dc().twist("crowded"), dc().twist("stonehide"), dc().twist("falling_roof"), dc().twist("lightless")});
  CHECK(t.health == Approx(0.85f * 1.4f));
  CHECK(t.crowd == 1);
  CHECK(t.clock == Approx(80.0f));
  CHECK(t.dark);
  CHECK_FALSE(t.burst);
  CHECK(t.pay == Approx(1.1f * 1.1f * 1.15f * 1.05f));
  DelveTwist quick;
  quick.clock = 60.0f;
  CHECK(delve_combine({dc().twist("falling_roof"), &quick}).clock == Approx(60.0f));  // the shorter of two
  CHECK(delve_combine({}).pay == Approx(1.0f));
}

TEST_CASE("Every kind of place has people and a keeper at every level, and lays out", "[delves]") {
  Rng rng(5);
  for (const DelvePlace& p : dc().places) {
    for (int level = dc().rules.min_level; level <= 63; ++level) {
      INFO(p.id << " at " << level);
      const auto folk = delve_folk(content(), p, level, rng);
      REQUIRE(folk.size() == 3);
      std::set<std::string> looks;
      for (const MobDef* m : folk) {
        looks.insert(m->model);
        CHECK(std::abs(m->level - level) <= 15);
      }
      CHECK(looks.size() == 3);
      const MobDef* k = delve_keeper(content(), p, level);
      REQUIRE(k);
      CHECK(std::abs(k->level - level) <= 7);
      CHECK(k->named);
      CHECK_FALSE(k->specials.empty());
    }
    for (std::uint32_t seed = 1; seed <= 40; ++seed) {
      const int rooms = 7 + static_cast<int>(seed % 6);
      const auto z = delve_zone(p, "delve:1", p.name, rooms, seed, 20);
      REQUIRE(z);
      REQUIRE(z->layout);
      CHECK(static_cast<int>(z->layout->rooms.size()) == rooms);
      CHECK(z->layout_hash != 0);
      CHECK(z->is_dungeon());
      REQUIRE(z->zone_lines.size() == 1);
      const ZoneEntryDef* in = z->find_entry("in");
      REQUIRE(in);
      CHECK_FALSE(z->zone_lines[0].contains(in->at.x, in->at.z));
      CHECK_FALSE(z->zone_lines[0].contains(z->safe_spawn.x, z->safe_spawn.z));
    }
  }
  CHECK_FALSE(delve_zone(dc().places[0], "x", "x", 500, 1, 20));
}

TEST_CASE("A creature made over for a floor", "[delves]") {
  const MobDef& rat = *content().find_mob("field_rat");
  const DelveMight might = delve_might(dc().rules, 6, 3, false);
  const MobDef m = delve_mob(rat, 33, *dc().twist("quickened"), might, false);
  CHECK(m.level == 33);
  CHECK(m.hp_mult == Approx(rat.hp_mult * might.health));
  CHECK(m.damage_mult == Approx(rat.damage_mult * might.damage));
  CHECK(m.run_speed == Approx(rat.run_speed * 1.2f));
  CHECK(m.attack_delay == Approx(rat.attack_delay / 1.2f));
  CHECK(m.aggro_radius >= 4.0f);
  CHECK(m.assist);
  CHECK(m.flee_hp_pct == 0.0f);
  CHECK(m.faction.empty());
  CHECK(mob_stats(m, content().rules.mob_scaling).max_hp > mob_stats(rat, content().rules.mob_scaling).max_hp * 5);
  const MobDef dim = delve_mob(rat, 33, *dc().twist("lightless"), {}, false);
  CHECK(dim.aggro_radius < m.aggro_radius);
  const MobDef& keeper = *content().find_mob("the_bonewright_32");
  const MobDef k = delve_mob(keeper, 35, delve_combine({}), {2.0f, 1.0f}, true);
  CHECK(k.named);
  CHECK(k.wander_radius == 0.0f);
  CHECK(k.leash_radius > 100.0f);
  CHECK(k.specials.size() == keeper.specials.size());
}

TEST_CASE("The week's list keeps each character's best", "[delves]") {
  DelveList l;
  CHECK(l.record({10, 1, "Anna", 3, 500, 1, 100}));
  CHECK_FALSE(l.record({10, 1, "Anna", 2, 100, 1, 110}));  // less deep
  CHECK_FALSE(l.record({10, 1, "Anna", 3, 500, 1, 120}));  // no quicker
  CHECK(l.record({10, 1, "Anna", 3, 400, 2, 130}));
  CHECK(l.record({10, 2, "Bero", 5, 900, 4, 140}));
  CHECK(l.record({10, 3, "Cyra", 3, 400, 1, 125}));  // as good as the first, and there before
  CHECK(l.record({9, 1, "Anna", 7, 900, 1, 50}));    // (the week before is its own)
  const auto top = l.top(10, 10);
  REQUIRE(top.size() == 3);
  CHECK(top[0].name == "Bero");
  CHECK(top[1].name == "Cyra");
  CHECK(top[2].name == "Anna");
  CHECK(top[2].party == 2);
  CHECK(l.top(10, 2).size() == 2);
  CHECK(l.top(11, 2).empty());
  CHECK(l.place(10, 2) == 1);
  CHECK(l.place(10, 1) == 3);
  CHECK(l.place(10, 9) == 0);
  l.forget(2);
  CHECK(l.place(10, 1) == 2);
  l.drop_before(10);
  CHECK(l.size() == 2);
  CHECK_FALSE(l.find(9, 1));
}

// ---------------------------------------------------------------- a floor

TEST_CASE("A floor seen to its end: its people, its keeper, and what it pays", "[delves][zone]") {
  Floor f;
  const int rooms = delve_rooms(dc().rules, 1);
  const auto folk = f.of(DelveRole::Folk);
  CHECK(static_cast<int>(folk.size()) == (rooms - 2) * delve_pack(dc().rules, 1, 0) - 1);
  REQUIRE(f.of(DelveRole::Champion).size() == 1);
  CHECK(f.of(DelveRole::Keeper).empty());
  CHECK(f.f().need == delve_need(dc().rules, static_cast<int>(folk.size()) + 1));
  const MobEntity* champion = f.zone->find_mob(f.of(DelveRole::Champion)[0]);
  CHECK(champion->def->name.starts_with("a monstrous "));
  // Nobody stands in the first room, where they would be on whoever comes down.
  const ZoneEntryDef* in = f.def->find_entry("in");
  f.zone->for_each_mob([&](const MobEntity& m) { CHECK(horizontal_distance(m.pos, {in->at.x, 0, in->at.z}) > 12.0f); });
  // It waits for somebody; the clock and the word about it start with them.
  f.run(21);
  auto st = f.sink.last<proto::DelveState>(f.me);
  REQUIRE(st);
  CHECK(st->phase == 1);
  CHECK(st->depth == 1);
  CHECK(st->level == 20);
  CHECK(st->need == f.f().need);
  CHECK(st->slain == 0);
  CHECK(st->champion == 1);
  CHECK(st->seconds == 0);
  CHECK(st->keeper_pct == 100);
  CHECK_FALSE(st->keeper.empty());
  CHECK_FALSE(st->may_lead);
  CHECK(f.sink.chat_count(f.me, dc().place("beast_pits")->text) == 1);
  std::string why;
  CHECK_FALSE(f.zone->delve_done(why));
  CHECK_FALSE(why.empty());

  f.slay(f.of(DelveRole::Champion)[0]);
  f.slay_folk();
  const auto keeper = f.of(DelveRole::Keeper);
  REQUIRE(keeper.size() == 1);
  CHECK(f.sink.chat_count(f.me, "is awake!") == 1);
  CHECK(horizontal_distance(f.zone->find_mob(keeper[0])->pos, f.def->layout->room_center(f.def->layout->boss)) < 8.0f);
  f.run(20);
  CHECK(f.sink.last<proto::DelveState>(f.me)->phase == 2);
  const std::uint64_t coin = f.zone->find(f.me)->coin;
  const std::string tally = dc().tally_for(20)->item;
  f.slay(keeper[0]);
  f.run(21);
  CHECK(f.f().phase == DelvePhase::Won);
  CHECK(f.of(DelveRole::Folk).empty());  // what was left of them made off
  REQUIRE(f.f().cleared_by.size() == 1);
  const PlayerEntity& p = *f.zone->find(f.me);
  CHECK(p.coin > coin);
  CHECK(count_of(p, tally) == delve_pay(dc().rules, 20, 1, {}, true).tallies);
  CHECK(p.quests.deeds().count(tally::kDelve) == 1);
  CHECK(p.quests.deeds().count(tally::kDelveDepth) == 1);
  st = f.sink.last<proto::DelveState>(f.me);
  CHECK(st->phase == 3);
  CHECK(st->champion == 2);
  CHECK(st->may_lead);
  CHECK(f.zone->delve_done(why));
  // It is won once.
  f.zone->finish_delve(false, f.sink);
  f.zone->finish_delve(true, f.sink);
  CHECK(f.f().phase == DelvePhase::Won);
  CHECK(count_of(p, tally) == delve_pay(dc().rules, 20, 1, {}, true).tallies);
}

TEST_CASE("Each kind of place is laid out as the client lays it out", "[delves]") {
  // PINNED_DELVES in client/tests/test_runner.gd: 8 rooms, seed 4242.
  const std::map<std::string, std::uint32_t> pinned{
      {"bonewright_cellars", 3320540570u},
      {"drowned_galleries", 584547164u},
      {"old_slagworks", 132779189u},
      {"hungry_roots", 132779189u},
      {"whispering_chapel", 3152517957u},
      {"beast_pits", 132779189u},
      {"black_stockade", 1033598846u},
  };
  CHECK(pinned.size() == dc().places.size());
  for (const DelvePlace& p : dc().places) {
    const auto z = delve_zone(p, "delve:1:3", "Somewhere, floor 3", 8, 4242, 20);
    REQUIRE(z);
    INFO(p.id << " layout hash " << z->layout_hash);
    REQUIRE(pinned.contains(p.id));
    CHECK(z->layout_hash == pinned.at(p.id));
  }
}

TEST_CASE("What a spell does over time is scaled apart from the rest of it", "[delves]") {
  AbilityDef a;
  EffectDef hit, dot;
  hit.type = EffectType::Damage;
  hit.base = 10.0f;
  dot.type = EffectType::Dot;
  dot.base = 10.0f;
  dot.per_level = 1.0f;
  dot.max = 25.0f;
  a.effects = {hit, dot};
  scale_dots(a, 2.0f);
  CHECK(effect_amount(a.effects[0], 5) == 10);
  CHECK(effect_amount(a.effects[1], 5) == 30);
  CHECK(effect_amount(a.effects[1], 50) == 50);
}

TEST_CASE("A floor grows with those who come down to it", "[delves][zone]") {
  Floor one;
  Floor three({}, 1, 20, 3);
  const auto hp = [](Floor& f) {
    const MobEntity* m = f.zone->find_mob(f.of(DelveRole::Champion)[0]);
    return m->stats.max_hp;
  };
  const int alone = hp(one);
  CHECK(three.of(DelveRole::Folk).size() > one.of(DelveRole::Folk).size());
  one.run(21);
  one.zone->find_mob(one.of(DelveRole::Champion)[0])->hp = alone / 2;
  one.add("Brenna", 20);
  one.add("Corin", 20);
  one.run(21);
  CHECK(one.f().company == 3);
  {
    // What it casts grows as its blows do, by depth, twist and company.
    Floor deep({"bloodthirst"}, 11, 20, 1);
    const DelveMight m1 = delve_might(dc().rules, 11, 1, false);
    CHECK(std::abs(deep.zone->find_mob(deep.of(DelveRole::Folk)[0])->stats.spells - m1.damage * dc().twist("bloodthirst")->damage) < 0.001f);
    CHECK(std::abs(three.zone->find_mob(three.of(DelveRole::Folk)[0])->stats.spells - delve_might(dc().rules, 1, 3, false).damage) < 0.001f);
  }
  const float grown = delve_might(dc().rules, 1, 3, false).health;
  CHECK(grown > 1.0f);
  CHECK(std::abs(static_cast<float>(hp(one)) - static_cast<float>(alone) * grown) <= 1.0f);
  const MobEntity* m = one.zone->find_mob(one.of(DelveRole::Champion)[0]);
  CHECK(m->hp < m->stats.max_hp * 3 / 5);  // as hurt as it was
  // It does not shrink again: they were here.
  one.zone->for_each_player([&](const PlayerEntity&) {});
  const int most = hp(one);
  one.zone->remove_player(one.me, one.sink);
  one.run(21);
  CHECK(hp(one) == most);
}

TEST_CASE("A floor is lost to its clock, or to too many deaths, and puts everybody out", "[delves][zone]") {
  Floor late({"falling_roof"});
  late.run(21);
  const int seconds = delve_seconds(late.f().twist, static_cast<int>(late.def->layout->rooms.size()));
  REQUIRE(seconds > 60);
  CHECK(late.sink.last<proto::DelveState>(late.me)->seconds > seconds - 5);
  late.run(20 * seconds + 20);
  CHECK(late.f().phase == DelvePhase::Lost);
  CHECK(late.of(DelveRole::Folk).empty());
  CHECK(late.f().cleared_by.empty());
  CHECK(late.sink.chat_count(late.me, "This floor is lost") == 1);
  CHECK_FALSE(late.zone->find(late.me)->transferring);
  late.run(20 * (static_cast<int>(dc().rules.linger_seconds) + 2));
  CHECK(late.zone->find(late.me)->transferring);
  const auto out = late.zone->take_transfers();
  REQUIRE(out.size() == 1);
  CHECK(out[0].to.zone == "emberhold");

  Floor deadly;
  deadly.run(21);
  const int falls = delve_falls(dc().rules, 1);
  for (int i = 0; i <= falls; ++i) {
    CHECK(deadly.f().phase == DelvePhase::Folk);
    deadly.die();
    std::string why;
    CHECK_FALSE(deadly.zone->leave_delve(deadly.me, deadly.sink, why));
    if (i < falls) {
      deadly.zone->respawn(deadly.me, deadly.sink);
      const PlayerEntity& p = *deadly.zone->find(deadly.me);
      CHECK_FALSE(p.dead);
      CHECK_FALSE(p.transferring);  // at the foot of the stairs, not at their bind point
      const ZoneEntryDef* in = deadly.def->find_entry("in");
      CHECK(horizontal_distance(p.pos, {in->at.x, 0, in->at.z}) < 2.0f);
    }
    deadly.run(21);
  }
  CHECK(deadly.f().phase == DelvePhase::Lost);
  deadly.run(20 * (static_cast<int>(dc().rules.linger_seconds) + 2));
  const PlayerEntity& p = *deadly.zone->find(deadly.me);
  CHECK(p.transferring);  // dead or not
  CHECK_FALSE(p.dead);
  CHECK(deadly.zone->take_player_corpses().size() == static_cast<std::size_t>(falls) + 1);
  CHECK(deadly.zone->take_player_corpses().empty());
}

TEST_CASE("The fallen burst, on whoever stands by them", "[delves][zone]") {
  Floor f({"bursting"});
  f.run(21);
  const EntityId one = f.of(DelveRole::Folk).front();
  f.sink.clear();
  f.slay(one);
  const auto warning = f.sink.last<proto::AreaWarning>(f.me);
  REQUIRE(warning);
  REQUIRE(warning->areas.size() == 1);
  CHECK(warning->areas[0].shape == 0);
  CHECK(f.f().bursts.size() == 1);
  PlayerEntity* p = f.zone->find(f.me);
  p->pos = {warning->areas[0].x, 0.0f, warning->areas[0].z};
  p->hp = p->stats.max_hp;
  bool hurt = false;
  for (int i = 0; i < 80 && !hurt; ++i) {
    f.run(1, false);
    for (const auto& e : f.sink.all<proto::CombatEvent>(f.me)) hurt = hurt || e.ability == "Ill Humours";
  }
  CHECK(hurt);
  CHECK(f.f().bursts.empty());
  CHECK(f.sink.last<proto::AreaWarningEnd>(f.me)->strike_id == warning->strike_id);
}

TEST_CASE("The way out, and what may not be done in a delve", "[delves][zone]") {
  Floor f;
  f.run(21);
  std::string why;
  CHECK(f.zone->leave_delve(f.me, f.sink, why));
  CHECK(f.zone->find(f.me)->transferring);
  CHECK(f.zone->take_transfers().at(0).to.zone == "emberhold");
  CHECK_FALSE(f.zone->leave_delve(f.me, f.sink, why));
  CHECK_FALSE(f.zone->leave_delve(999, f.sink, why));
  // One far above it gets nothing for it.
  Floor low;
  low.zone->find(low.me)->level = 50;
  low.run(21);
  low.zone->finish_delve(true, low.sink);
  CHECK(low.f().cleared_by.empty());
  CHECK(low.sink.chat_count(low.me, "beneath you") == 1);
}

// ---------------------------------------------------------------- over the wire

TEST_CASE("Delves over the wire: opened with a group, gone deeper, left, joined again, and on the list", "[delves][server]") {
  wire::Harness h(200, false, "");
  make_admin(h, "alice");
  wire::Client a(h), b(h), c(h);
  enter(h, a, "alice", "Aldric", true);
  enter(h, b, "bobby", "Brenna");
  enter(h, c, "carol", "Corin");
  h.tick(25);
  a.cmd("invite Brenna");
  h.tick(2);
  b.cmd("join");
  h.tick(2);
  a.cmd("delve");
  CHECK(told(h, a, "delve-wardens") == 1);
  const EntityId warden = by_the_warden(h, "Aldric");
  by_the_warden(h, "Brenna", 3.0f);
  a.send(proto::DelveOpen{warden, 0});
  h.tick();
  auto offers = h.last<proto::DelveOffers>(a.peer);
  REQUIRE(offers);
  CHECK(offers->ways.size() == 3);
  CHECK(offers->depth == 1);
  CHECK(offers->most == 1);
  CHECK(offers->party == 2);
  CHECK(offers->open.empty());
  CHECK(offers->week.empty());
  CHECK(offers->week_left > 0);
  CHECK_FALSE(offers->tally.empty());
  // The same are on offer until one is taken.
  a.send(proto::DelveOpen{warden, 9});
  h.tick();
  CHECK(h.last<proto::DelveOffers>(a.peer)->depth == 1);
  CHECK(h.last<proto::DelveOffers>(a.peer)->ways[0].place == offers->ways[0].place);
  a.send(proto::DelveBegin{warden, 2, 0});
  h.tick();
  CHECK(told(h, a, "not been deep enough") == 1);
  a.send(proto::DelveBegin{warden, 1, 7});
  h.tick();
  CHECK(told(h, a, "no such way") == 1);
  a.send(proto::DelveAct{0});
  a.send(proto::DelveAct{1});
  a.send(proto::DelveAct{2});
  a.send(proto::DelveAct{77});
  h.tick();
  CHECK(told(h, a, "no delve open to you") == 1);
  CHECK(told(h, a, "You are not in a delve.") == 2);

  h.tick(40);
  a.send(proto::DelveBegin{warden, 1, 1});
  h.tick(30);
  const std::vector<std::string> first{"delve:1:1"};
  for (const wire::Client* w : {&a, &b}) {
    const auto in = h.last<proto::EnterWorldResult>(w->peer);
    CHECK(in->delve == offers->ways[1].place);
    CHECK(in->rooms == delve_rooms(h.content.delves.rules, 1));
    CHECK(in->seed != 0);
    CHECK(in->zone_name == offers->ways[1].name + ", floor 1");
    REQUIRE(h.last<proto::DelveState>(w->peer));
  }
  Zone* floor = h.server->zone("delve:1:1");
  REQUIRE(floor);
  CHECK(floor->player_count() == 2);
  // Nobody else gets in; those who belong to it may come back.
  by_the_warden(h, "Corin");
  c.send(proto::DelveAct{0});
  h.tick(5);
  CHECK(told(h, c, "no delve open to you") == 1);
  c.cmd("gm delve win");
  a.cmd("gm delve win");
  h.tick(25);
  CHECK(floor->delve()->phase == DelvePhase::Won);
  CHECK_FALSE(h.last<proto::DelveState>(b.peer)->may_lead);
  CHECK(h.last<proto::DelveState>(a.peer)->may_lead);
  b.cmd("delve deeper");
  h.tick(2);
  CHECK(told(h, b, "It is for Aldric to say") == 1);
  b.cmd("delve leave");
  h.tick(30);
  REQUIRE(where_is(h, {"emberhold"}, "Brenna").second);
  CHECK(h.last<proto::EnterWorldResult>(b.peer)->delve.empty());
  a.cmd("delve deeper");
  h.tick(60);
  CHECK(h.server->zone("delve:1:1") == nullptr);  // the first floor is gone
  REQUIRE(h.server->zone("delve:1:2"));
  CHECK(h.last<proto::DelveState>(a.peer)->depth == 2);
  CHECK(h.last<proto::EnterWorldResult>(a.peer)->delve != offers->ways[1].place);
  // Brenna is shown the list, and that Aldric is still down there.
  by_the_warden(h, "Brenna");
  b.send(proto::DelveOpen{warden, 0});
  h.tick();
  offers = h.last<proto::DelveOffers>(b.peer);
  REQUIRE(offers);
  CHECK(offers->most == 2);
  CHECK(offers->week.size() == 2);
  CHECK(offers->place >= 1);
  REQUIRE(offers->own.size() == 1);
  CHECK(offers->own[0].depth == 1);
  CHECK(offers->own[0].party == 2);
  CHECK_FALSE(offers->open.empty());
  b.send(proto::DelveAct{0});
  h.tick(30);
  CHECK(h.server->zone("delve:1:2")->player_count() == 2);
  // And it was stored.
  h.db.post([](ef::db::Repository& repo, ef::db::DbWorker&) {
    const auto rows = repo.load_delve_marks(0);
    REQUIRE(rows);
    CHECK(rows->size() == 2);
  });
  // Everybody out: the floor stands for a while, then it is gone.
  a.cmd("delve leave");
  b.cmd("delve leave");
  h.tick(40);
  CHECK(h.server->zone("delve:1:2"));
  h.now += static_cast<double>(h.content.delves.rules.empty_seconds) + 5.0;
  h.tick(30);
  CHECK(h.server->zone("delve:1:2") == nullptr);
}

TEST_CASE("Whoever leaves the world in a delve comes back to it, or to its door", "[delves][server]") {
  wire::Harness h(200, false, "");
  make_admin(h, "alice");
  wire::Client a(h);
  const std::uint64_t id = enter(h, a, "alice", "Aldric", true);
  h.tick(25);
  by_the_warden(h, "Aldric");
  const Vec3 door = where_is(h, {"emberhold"}, "Aldric").second->pos;
  a.cmd("gm delve open 7 beast_pits lightless quickened");
  h.tick(30);
  CHECK(h.last<proto::EnterWorldResult>(a.peer)->dark);
  CHECK(h.last<proto::DelveState>(a.peer)->twists.size() == 2);
  REQUIRE(h.server->zone("delve:1:7"));
  const auto stored = [&](const char* what) {
    INFO(what);
    h.db.post([id, door](ef::db::Repository& repo, ef::db::DbWorker&) {
      const auto who = repo.find_account("alice");
      REQUIRE(who);
      const auto rec = repo.load_character(who->id, static_cast<std::int64_t>(id));
      REQUIRE(rec);
      CHECK(rec->zone == "emberhold");
      CHECK(std::abs(rec->x - door.x) < 0.1f);
    });
  };
  const auto gone = [&](wire::Client& c) {
    c.send(proto::Logout{});
    h.tick(5);
    h.server->on_disconnect(c.peer);
    h.tick(20 * 40);
  };
  gone(a);
  stored("left in the delve");
  REQUIRE(h.server->zone("delve:1:7"));
  wire::Client again(h);
  again.login("alice", "password123", false);
  again.send(proto::EnterWorld{id});
  h.tick(25);
  CHECK(h.last<proto::EnterWorldResult>(again.peer)->delve == "beast_pits");
  CHECK(h.server->zone("delve:1:7")->player_count() == 1);
  gone(again);
  h.now += static_cast<double>(h.content.delves.rules.empty_seconds) + 5.0;
  h.tick(30);
  CHECK(h.server->zone("delve:1:7") == nullptr);
  wire::Client late(h);
  late.login("alice", "password123", false);
  late.send(proto::EnterWorld{id});
  h.tick(25);
  CHECK(h.last<proto::EnterWorldResult>(late.peer)->delve.empty());
  const auto [z, p] = where_is(h, {"emberhold"}, "Aldric");
  REQUIRE(p);
  CHECK(horizontal_distance(p->pos, door) < 3.0f);
}

TEST_CASE("A delve is open to its party, not to a group one of them joins later, and its opener's leader decides", "[delves][server]") {
  wire::Harness h(200, false, "");
  make_admin(h, "alice");
  wire::Client a(h), b(h), c(h), d(h);
  enter(h, a, "alice", "Aldric", true);
  enter(h, b, "bobby", "Brenna");
  enter(h, c, "carol", "Corin");
  enter(h, d, "david", "Dagny");
  h.tick(25);
  a.cmd("invite Brenna");
  h.tick(2);
  b.cmd("join");
  h.tick(2);
  by_the_warden(h, "Aldric");
  by_the_warden(h, "Brenna", 3.0f);
  a.cmd("gm delve open 1 beast_pits stonehide");
  h.tick(30);
  Zone* floor = h.server->zone("delve:1:1");
  REQUIRE(floor);
  REQUIRE(floor->player_count() == 2);
  // Brenna leaves the party but stays: it is still for the one who opened it to say when they go on.
  b.cmd("leave");
  h.tick(2);
  a.cmd("gm delve win");
  h.tick(25);
  b.send(proto::DelveAct{1});
  h.tick(5);
  CHECK(told(h, b, "It is for Aldric to say") == 1);
  CHECK_FALSE(h.last<proto::DelveState>(b.peer)->may_lead);
  CHECK(h.last<proto::DelveState>(a.peer)->may_lead);
  CHECK(h.server->zone("delve:1:2") == nullptr);
  a.send(proto::DelveAct{1});
  h.tick(30);
  REQUIRE(h.server->zone("delve:1:2"));
  CHECK(h.server->zone("delve:1:2")->player_count() == 2);
  // Back up, in a new group with Corin: Brenna may still go back, Corin may not.
  b.cmd("delve leave");
  h.tick(30);
  b.cmd("invite Corin");
  h.tick(2);
  c.cmd("join");
  h.tick(2);
  const EntityId warden = by_the_warden(h, "Corin");
  c.send(proto::DelveOpen{warden, 0});
  h.tick();
  REQUIRE(h.last<proto::DelveOffers>(c.peer));
  CHECK(h.last<proto::DelveOffers>(c.peer)->open.empty());
  CHECK(h.last<proto::DelveOffers>(c.peer)->run == 0);
  CHECK(h.last<proto::DelveOffers>(c.peer)->list_ready);
  c.send(proto::DelveAct{0, 1});
  h.tick(10);
  CHECK(told(h, c, "not open to you any more") == 1);
  by_the_warden(h, "Brenna", 3.0f);
  b.send(proto::DelveOpen{warden, 0});
  h.tick();
  CHECK(h.last<proto::DelveOffers>(b.peer)->run == 1);
  b.send(proto::DelveAct{0, 2});  // (there is no such one)
  h.tick(10);
  CHECK(h.server->zone("delve:1:2")->player_count() == 1);
  b.send(proto::DelveAct{0, 1});
  h.tick(10);
  CHECK(h.server->zone("delve:1:2")->player_count() == 2);
  // A new friend of the one who opened it may follow them.
  a.cmd("invite Dagny");
  h.tick(2);
  d.cmd("join");
  h.tick(2);
  by_the_warden(h, "Dagny");
  d.cmd("delve join");
  h.tick(10);
  CHECK(h.server->zone("delve:1:2")->player_count() == 3);
  // With the opener and theirs gone up, Brenna may go on; it is the opener's friends it stays open to all the same.
  wire::Client e(h);
  enter(h, e, "erica", "Edda");
  a.cmd("invite Edda");
  h.tick(2);
  e.cmd("join");
  h.tick(2);
  a.cmd("gm delve win");
  h.tick(25);
  a.cmd("delve leave");
  d.cmd("delve leave");
  h.tick(30);
  REQUIRE(h.server->zone("delve:1:2")->player_count() == 1);
  b.send(proto::DelveAct{1});
  h.tick(30);
  REQUIRE(h.server->zone("delve:1:3"));
  c.send(proto::DelveAct{0, 1});
  h.tick(10);
  CHECK(h.server->zone("delve:1:3")->player_count() == 1);
  e.send(proto::DelveAct{0, 1});
  h.tick(10);
  CHECK(h.server->zone("delve:1:3")->player_count() == 2);
}

TEST_CASE("A way down that is refused does not cost the way back to one still open", "[delves][server]") {
  wire::Harness h(200, false, "");
  make_admin(h, "alice");
  wire::Client a(h), b(h);
  enter(h, a, "alice", "Aldric", true);
  enter(h, b, "bobby", "Brenna");
  h.tick(25);
  a.cmd("invite Brenna");
  h.tick(2);
  b.cmd("join");
  h.tick(2);
  by_the_warden(h, "Aldric");
  by_the_warden(h, "Brenna", 3.0f);
  a.cmd("gm delve open 1 beast_pits stonehide");
  h.tick(30);
  REQUIRE(h.server->zone("delve:1:1"));
  CHECK(h.server->zone("delve:1:1")->player_count() == 2);
  // Brenna goes up, the group breaks up (Phase 68: whoever leaves one gives up the way back into its delves; Aldric, whose
  // delve it is, does the leaving), and Brenna asks for a way of their own when there is none to be had.
  h.tick(20 * 16);
  b.cmd("delve leave");
  h.tick(30);
  a.cmd("leave");
  h.tick(2);
  h.content.delves.rules.most_open = 1;
  const EntityId warden = by_the_warden(h, "Brenna");
  b.send(proto::DelveOpen{warden, 1});
  h.tick();
  REQUIRE(h.last<proto::DelveOffers>(b.peer));
  b.send(proto::DelveBegin{warden, 1, 0});
  h.tick(30);
  CHECK(told(h, b, "Every stair there is is taken") == 1);
  b.cmd("delve join");
  h.tick(30);
  CHECK(h.server->zone("delve:1:1")->player_count() == 2);
}

TEST_CASE("The wardens trade what floors pay in for gear", "[delves][zone]") {
  wire::Harness h(200, false, "");
  wire::Client a(h);
  enter(h, a, "alice", "Aldric");
  h.tick(25);
  const EntityId warden = by_the_warden(h, "Aldric");
  auto [z, p] = where_is(h, {"emberhold"}, "Aldric");
  REQUIRE(p);
  const EntityId me = p->id;
  const QuestDef* q = nullptr;
  for (const QuestDef& o : h.content.quests)
    if (!q && o.giver == "emberhold_delver" && o.repeatable && !o.choices.empty()) q = &o;
  REQUIRE(q);
  RecordingSink sink;
  z->gm_set_level(me, std::max(1, q->level), sink);
  REQUIRE(z->give(me, q->steps[0].item, q->steps[0].count, sink));
  z->npc_choose(me, warden, "accept:" + q->id, sink);
  z->npc_choose(me, warden, "complete:" + q->id, sink);
  z->npc_choose(me, warden, quest_choice_key(q->id, q->choices[0]), sink);
  CHECK(z->carried(*z->find(me), q->choices[0]) == 1);
  CHECK(z->carried(*z->find(me), q->steps[0].item) == 0);
}

TEST_CASE("What the dead left in a delve lies by its door once it is gone", "[delves][server]") {
  wire::Harness h(200, false, "");
  make_admin(h, "alice");
  wire::Client a(h);
  enter(h, a, "alice", "Aldric", true);
  h.tick(25);
  by_the_warden(h, "Aldric");
  a.cmd("gm delve open 1 old_slagworks");
  h.tick(30);
  auto [z, p] = where_is(h, {"delve:1:1"}, "Aldric");
  REQUIRE(p);
  const EntityId killer = z->spawn_mob(the_reaper(), {p->pos.x + 1.0f, 0.0f, p->pos.z});
  for (int i = 0; i < 1200 && !p->dead; ++i) h.tick();
  REQUIRE(p->dead);
  z->gm_kill_mob(killer, *h.server);
  a.cmd("gm delve win");
  h.tick(25);
  a.cmd("delve deeper");
  h.tick(2);
  CHECK(told(h, a, "lies dead") == 1);
  a.send(proto::RespawnRequest{});
  h.tick(25);
  a.cmd("delve deeper");
  h.tick(2);
  CHECK(told(h, a, "still lies here") == 1);
  h.tick(20 * 15);  // (not in the middle of a fight)
  a.cmd("delve leave");
  h.tick(60);
  CHECK(h.server->zone("delve:1:1") == nullptr);
  Zone* city = h.server->zone("emberhold");
  int corpses = 0;
  city->for_each_corpse([&](const CorpseEntity& c) { corpses += c.player_corpse && c.owner_name == "Aldric" ? 1 : 0; });
  CHECK(corpses == 1);
}

TEST_CASE("A corpse carried up to the door is no fresher than it was", "[delves][zone]") {
  Floor f;
  for (const bool used : {false, true}) {
    CorpseInit c;
    c.db_id = 5;
    c.owner_char_id = 77;
    c.owner_name = "Aldric";
    c.coin = 12;
    c.xp_lost = 34;
    c.rezzed = used;
    c.seconds_left = 100.0f;
    f.zone->add_corpse(c);
    const auto left = f.zone->take_player_corpses();
    REQUIRE(left.size() == 1);
    CHECK(left[0].rezzed == used);
    CHECK(left[0].db_id == 5);
    CHECK(left[0].owner_char_id == 77);
    CHECK(left[0].coin == 12);
    CHECK(left[0].xp_lost == 34);
    CHECK(std::abs(left[0].seconds_left - 100.0f) < 1.0f);
    CHECK(f.zone->take_player_corpses().empty());
  }
}

TEST_CASE("Hostile delve traffic never crashes the server", "[delves][server][fuzz]") {
  wire::Harness h(200, false, "");
  make_admin(h, "alice");
  wire::Client a(h), b(h), stranger(h);
  stranger.send(proto::DelveAct{0});
  stranger.send(proto::DelveBegin{1, 1, 0});
  enter(h, a, "alice", "Aldric", true);
  enter(h, b, "bobby", "Brenna");
  h.tick(25);
  const EntityId warden = by_the_warden(h, "Aldric");
  for (const EntityId npc : {EntityId{0}, EntityId{1}, EntityId{0xFFFFFFFF}}) {
    b.send(proto::DelveOpen{npc, 255});
    b.send(proto::DelveBegin{npc, 1, 0});
  }
  h.tick(40);
  CHECK(h.last<proto::DelveOffers>(b.peer) == std::nullopt);
  for (const char* line : {"gm delve", "gm delve open", "gm delve open x", "gm delve open 0", "gm delve open 100", "gm delve open 99999999999999", "gm delve open 1 nowhere",
                           "gm delve open 1 beast_pits nothing", "gm delve win", "gm delve lose", "gm delve list"}) {
    a.cmd(line);
    h.tick(10);
  }
  CHECK(h.server->zone("delve:1:1") == nullptr);
  a.cmd("gm delve open 99");
  h.tick(30);
  REQUIRE(h.server->zone("delve:1:99"));
  a.cmd("gm delve open 1");
  a.cmd("gm delve win");
  h.tick(25);
  a.cmd("delve deeper");
  h.tick(10);
  CHECK(told(h, a, "nothing further down") == 1);
  a.cmd("gm tp emberglade 0 0");  // out by another way
  h.tick(60);
  CHECK(h.server->zone("delve:1:99") == nullptr);
  a.cmd("gm tp emberhold 0 0");
  h.tick(30);
  by_the_warden(h, "Aldric");
  Rng rng(66);
  for (int i = 0; i < 400; ++i) {
    std::vector<std::uint8_t> pkt = i % 3 == 0 ? proto::encode_packet(proto::DelveOpen{warden, 1})
                                    : i % 3 == 1 ? proto::encode_packet(proto::DelveBegin{warden, 1, 0})
                                                 : proto::encode_packet(proto::DelveAct{static_cast<std::uint8_t>(i % 4)});
    pkt.resize(static_cast<std::size_t>(rng.range(1, static_cast<int>(pkt.size()))));
    for (std::size_t k = 1; k < pkt.size(); ++k)
      if (rng.chance(0.2)) pkt[k] = static_cast<std::uint8_t>(rng.range(0, 255));
    h.server->on_packet(a.peer, 0, pkt);
    if (i % 10 == 0) h.tick(5);
  }
  h.tick(40);
  CHECK(h.server->zone("emberhold"));
}

// Phase 68 (audit H1, H2): a floor made for weak feet was won by strong hands that came late.
TEST_CASE("Nobody comes down to a floor far beneath them, or in at its keeper", "[delves][server][audit]") {
  wire::Harness h(200, false, "");
  make_admin(h, "alice");
  wire::Client a(h), b(h);
  enter(h, a, "alice", "Aldric", true);
  const std::uint64_t brenna = enter(h, b, "bobby", "Brenna");
  h.tick(25);
  by_the_warden(h, "Aldric");
  a.cmd("gm delve open 1 beast_pits stonehide");
  h.tick(30);
  a.cmd("invite Brenna");  // (who was not there when it began)
  h.tick(2);
  b.cmd("join");
  h.tick(2);
  Zone* floor = h.server->zone("delve:1:1");
  REQUIRE(floor);
  REQUIRE(floor->player_count() == 1);
  where_is(h, {"emberhold"}, "Brenna").second->level = 60;
  b.cmd("delve join");
  h.tick(30);
  CHECK(told(h, b, "far beneath you") == 1);
  CHECK(floor->player_count() == 1);
  where_is(h, {"emberhold"}, "Brenna").second->level = where_is(h, {"delve:1:1"}, "Aldric").second->level;
  b.cmd("delve join");
  h.tick(30);
  CHECK(floor->player_count() == 2);
  // Brenna's line drops, and Aldric goes on without them, to a floor that is far beneath what Brenna has become: Brenna waits at the door.
  where_is(h, {"delve:1:1"}, "Brenna").second->level = 60;
  b.send(proto::Logout{});
  h.tick(5);
  h.server->on_disconnect(b.peer);
  h.tick(20 * 40);
  a.cmd("gm delve win");
  h.tick(25);
  a.send(proto::DelveAct{1});
  h.tick(30);
  Zone* next = h.server->zone("delve:1:2");
  REQUIRE(next);
  REQUIRE(next->player_count() == 1);
  wire::Client back(h);
  back.login("bobby", "password123", false);
  back.send(proto::EnterWorld{brenna});
  h.tick(25);
  CHECK(told(h, back, "gone on without you") == 1);
  CHECK(next->player_count() == 1);
}

TEST_CASE("Whoever was sent away from the group does not come back to its delve by logging in again", "[delves][server][audit]") {
  wire::Harness h(200, false, "");
  make_admin(h, "alice");
  wire::Client a(h), b(h);
  enter(h, a, "alice", "Aldric", true);
  const std::uint64_t brenna = enter(h, b, "bobby", "Brenna");
  h.tick(25);
  a.cmd("invite Brenna");
  h.tick(2);
  b.cmd("join");
  h.tick(2);
  by_the_warden(h, "Aldric");
  a.cmd("gm delve open 1 beast_pits stonehide");
  h.tick(30);
  Zone* floor = h.server->zone("delve:1:1");
  REQUIRE(floor);
  REQUIRE(floor->player_count() == 2);
  a.cmd("kick Brenna");
  h.tick(5);
  CHECK(floor->player_count() == 2);  // they may finish it with the others
  b.send(proto::Logout{});
  h.tick(5);
  h.server->on_disconnect(b.peer);
  h.tick(20 * 40);
  wire::Client back(h);
  back.login("bobby", "password123", false);
  back.send(proto::EnterWorld{brenna});
  h.tick(25);
  CHECK(h.last<proto::EnterWorldResult>(back.peer)->delve.empty());
  CHECK(floor->player_count() == 1);
}
