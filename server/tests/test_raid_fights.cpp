// Phase 85: fights that ask a raid to act together. What they come down to (pure), and in a zone: a blow shared by all who
// stand in it, marks that want holding, a wound that weighs more each time, and two that fall together or not at all.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <set>

#include "game/spells.hpp"
#include "game/strikes.hpp"
#include "zone_support.hpp"

using namespace zt;
using Catch::Approx;

namespace {

ActiveBuff wound(const char* group) {
  ActiveBuff b;
  b.beneficial = false;
  b.ability_id = b.stack_group = group;
  b.mods.push_back({});
  b.mods.back().value = 25.0f;
  b.periodics.push_back({});
  b.periodics.back().amount = 10;
  return b;
}

// Any creature of the shipped content that only does the one thing asked about, and never tires of its foes.
struct Muster {
  Content c = content();
  ZoneDef def = test_zone();
  std::unique_ptr<Zone> zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  std::vector<EntityId> heroes;

  MobDef& only(const char* id, const std::function<bool(const MobSpecial&)>& keep) {
    auto it = std::find_if(c.mobs.begin(), c.mobs.end(), [&](const MobDef& m) { return m.id == id; });
    REQUIRE(it != c.mobs.end());
    std::erase_if(it->specials, [&](const MobSpecial& s) { return !keep(s); });
    for (auto& s : it->specials) s.from = 1.0f;
    return *it;
  }
  void open(std::vector<std::pair<float, float>> at_, int level = 60) {
    zone = std::make_unique<Zone>(def, c, kDt, 85);
    for (std::size_t i = 0; i < at_.size(); ++i) heroes.push_back(zone->add_player(at(at_[i].first, at_[i].second, ("Hero" + std::string(1, static_cast<char>('A' + i))).c_str(), level)));
  }
  EntityId foe(const char* id, Vec3 pos = {0, 0, 0}) {
    const EntityId e = zone->spawn_mob(*c.find_mob(id), pos);
    run(1);
    double threat = 1e6;
    for (EntityId h : heroes) {
      zone->find_mob(e)->threat.add(h, threat);
      threat = 10.0;
    }
    return e;
  }
  PlayerEntity& hero(std::size_t i) { return *zone->find(heroes[i]); }
  void run(int n, bool heal = true) {
    for (int i = 0; i < n; ++i) {
      if (heal)
        for (EntityId h : heroes) {
          zone->find(h)->stats.max_hp = 1'000'000;  // nobody falls, and every wound can be counted
          zone->find(h)->hp = 1'000'000;
          zone->find(h)->dead = false;
        }
      zone->tick(++t, sink);
    }
  }
  // The next strike of `m`: from its warning to the tick it lands, with `meanwhile` done once it is marked.
  proto::AreaWarning strike(EntityId m, const std::function<void(const proto::AreaWarning&)>& meanwhile) {
    for (int i = 0; i < 20 * 90 && zone->find_mob(m)->windup.id == 0; ++i) run(1);
    const auto w = sink.last<proto::AreaWarning>(heroes[0]);
    REQUIRE(w);
    REQUIRE(zone->find_mob(m)->windup.id == w->strike_id);
    meanwhile(*w);
    for (int i = 0; i < 20 * 15 && zone->find_mob(m)->windup.id != 0; ++i) run(1);
    return *w;
  }
  std::vector<int> hurt(std::size_t i, const std::string& ability) const {
    std::vector<int> out;
    for (const auto& e : sink.all<proto::CombatEvent>(heroes[i]))
      if (e.target_id == heroes[i] && e.ability == ability && e.kind == static_cast<std::uint8_t>(CombatKind::SpellHit)) out.push_back(static_cast<int>(e.amount));
    return out;
  }
};

bool kind_is(const MobSpecial& s, StrikeKind k) { return s.type == MobSpecialType::Aoe && s.kind == k; }

}  // namespace

TEST_CASE("a shared blow is divided, marks are counted, and a raid's foes grow with it", "[raid][raidfight]") {
  CHECK(share_of(1) == 1.0f);
  CHECK(share_of(8) == 0.125f);
  CHECK(share_of(0) == 1.0f);
  CHECK(marks_unheld({2, 2, 3}, 2) == 0);
  CHECK(marks_unheld({2, 1, 0}, 2) == 2);
  CHECK(marks_unheld({}, 2) == 0);
  CHECK(raid_mult(6, 12, 0.08f) == 1.0f);
  CHECK(raid_mult(12, 12, 0.08f) == 1.0f);
  CHECK(raid_mult(24, 12, 0.08f) == Approx(1.96f));
  CHECK(strike_least_gathering(7.0f) == Approx(kStrikeNotice + kGatherFrom / 7.0f));
  CHECK(strike_least_gathering(0.0f) > 0.0f);
}

TEST_CASE("what stacks up weighs more each time, up to its most, and nothing cures it", "[raid][raidfight][spells]") {
  ActiveBuff first = wound("rot");
  stack_up(first, nullptr, 3);
  CHECK(first.stacks == 1);
  CHECK(first.mods[0].value == 25.0f);
  ActiveBuff second = wound("rot");
  stack_up(second, &first, 3);
  CHECK(second.stacks == 2);
  CHECK(second.mods[0].value == 50.0f);
  CHECK(second.periodics[0].amount == 20);
  ActiveBuff third = wound("rot");
  stack_up(third, &second, 3);
  ActiveBuff fourth = wound("rot");
  stack_up(fourth, &third, 3);
  CHECK(third.stacks == 3);
  CHECK(fourth.stacks == 3);
  CHECK(fourth.mods[0].value == 75.0f);
  ActiveBuff plain = wound("plague");
  CHECK(dispel_targets({plain, fourth}, false, 5) == std::vector<std::size_t>{0});
}

TEST_CASE("a shared strike is borne by all who stand in it, and by everybody whole when nobody does", "[raid][raidfight][zone]") {
  Muster r;
  const MobDef& m = r.only("old_ashback", [](const MobSpecial& s) { return kind_is(s, StrikeKind::Share); });
  const std::string name = r.c.find_mob_spell(m.specials.at(0).effect)->name;
  r.open({{3, 0}, {3, 1}, {0, 12}, {0, -12}});
  const EntityId b = r.foe("old_ashback");
  const auto w = r.strike(b, [&](const proto::AreaWarning& a) {
    CHECK(a.kind == static_cast<std::uint8_t>(StrikeKind::Share));
    REQUIRE(a.areas.size() == 1);
    for (std::size_t i = 0; i < 3; ++i) r.hero(i).pos = {a.areas[0].x, 0, a.areas[0].z};  // three of the four
  });
  CHECK(w.warn_ms >= static_cast<std::uint32_t>(strike_least_gathering(r.c.rules.movement.run_speed) * 1000.0f));
  for (std::size_t i = 0; i < 3; ++i) REQUIRE(r.hurt(i, name).size() == 1);
  CHECK(r.hurt(3, name).empty());  // who stays out of it takes nothing, and leaves more to the others
  CHECK(r.sink.last<proto::AreaWarningEnd>(r.heroes[0])->landed);
  const int shared = r.hurt(0, name)[0];

  r.sink.packets.clear();
  r.strike(b, [&](const proto::AreaWarning& a) {
    for (std::size_t i = 0; i < 4; ++i) r.hero(i).pos = {a.areas[0].x + 14.0f, 0, a.areas[0].z + static_cast<float>(i)};
  });
  for (std::size_t i = 0; i < 4; ++i) {
    REQUIRE(r.hurt(i, name).size() == 1);
    CHECK(r.hurt(i, name)[0] > shared * 2);
  }
}

TEST_CASE("marks that are all held do nothing; each one that is not hits everybody once more", "[raid][raidfight][zone]") {
  Muster r;
  const MobDef& m = r.only("broodwarden_sethra", [](const MobSpecial& s) { return kind_is(s, StrikeKind::Hold); });
  const MobSpecial s = m.specials.at(0);
  const std::string name = r.c.find_mob_spell(s.effect)->name;
  REQUIRE(s.spots == 3);
  REQUIRE(s.need == 2);
  r.open({{3, 0}, {3, 1}, {2, 2}, {1, 3}, {0, 3}, {-1, 3}, {-2, 2}});
  const EntityId b = r.foe("broodwarden_sethra");
  const auto hold = [&](int marks) {
    r.sink.packets.clear();
    r.strike(b, [&](const proto::AreaWarning& a) {
      CHECK(a.kind == static_cast<std::uint8_t>(StrikeKind::Hold));
      CHECK(a.need == 2);
      REQUIRE(a.areas.size() == 3);
      for (std::size_t i = 0; i < 3; ++i)  // none of them lies in another
        CHECK(std::hypot(a.areas[i].x - a.areas[(i + 1) % 3].x, a.areas[i].z - a.areas[(i + 1) % 3].z) > 2.0f * a.areas[i].range);
      for (std::size_t i = 0; i < 6; ++i) {
        const auto& k = a.areas[i / 2];
        const bool there = static_cast<int>(i / 2) < marks;
        r.hero(i).pos = {there ? k.x : 0.5f, 0, there ? k.z : 0.5f};
      }
    });
  };
  hold(3);
  for (std::size_t i = 0; i < 7; ++i) CHECK(r.hurt(i, name).empty());
  CHECK_FALSE(r.sink.last<proto::AreaWarningEnd>(r.heroes[0])->landed);
  hold(2);
  REQUIRE(r.hurt(6, name).size() == 1);
  CHECK(r.hurt(0, name).size() == 1);  // those who held theirs too
  CHECK(r.sink.last<proto::AreaWarningEnd>(r.heroes[0])->landed);
  const int one = r.hurt(6, name)[0];
  hold(0);
  REQUIRE(r.hurt(6, name).size() == 1);
  CHECK(r.hurt(6, name)[0] > one * 2);
}

TEST_CASE("a wound that stacks up is told of, and wears off whoever is left alone", "[raid][raidfight][zone]") {
  Muster r;
  r.only("gatewarden_korrum", [](const MobSpecial& s) { return s.stacks > 1; });
  r.open({{3, 0}, {4, 1}});
  const EntityId b = r.foe("gatewarden_korrum");
  const auto stacks = [&](std::size_t i) {
    for (const auto& x : r.hero(i).buffs)
      if (x.most_stacks > 1) return x.stacks;
    return 0;
  };
  for (int i = 0; i < 20 * 60 && stacks(0) < 3; ++i) r.run(1);
  REQUIRE(stacks(0) == 3);
  CHECK(stacks(1) == 0);
  r.run(2);
  const auto told = r.sink.last<proto::BuffList>(r.heroes[0]);
  REQUIRE(told);
  CHECK(std::any_of(told->buffs.begin(), told->buffs.end(), [](const proto::BuffInfo& x) { return x.stacks == 3; }));
  // Somebody else takes it over: theirs grows, and the first one's is gone in time.
  r.zone->find_mob(b)->threat.add(r.heroes[1], 1e9);
  r.run(20 * 26);
  CHECK(stacks(0) == 0);
  CHECK(stacks(1) >= 2);
}

TEST_CASE("two bound together fall together, or one of them gets up again", "[raid][raidfight][zone]") {
  Muster r;
  const auto bond = [](const MobSpecial& s) { return s.type == MobSpecialType::Bond; };
  const MobSpecial tie = r.only("mason_orrek", bond).specials.at(0);
  r.only("mason_ildra", bond);
  r.open({{3, 0}, {3, 2}});
  const EntityId orrek = r.foe("mason_orrek");
  const auto fell = [&](EntityId id) {  // a blow that would be its last
    r.zone->find_mob(id)->hp = 1;
    for (int i = 0; i < 20 * 20; ++i) {
      const MobEntity* m = r.zone->find_mob(id);
      if (!m || !m->alive() || m->down_until != 0) return;
      r.zone->find_mob(id)->hp = 1;
      r.hero(0).pos = {m->pos.x + 1.5f, 0, m->pos.z};
      r.hero(0).yaw = std::atan2(m->pos.x - r.hero(0).pos.x, -(m->pos.z - r.hero(0).pos.z));
      r.hero(0).target = id;
      r.hero(0).auto_attack = true;
      r.run(1);
    }
  };
  SECTION("alone, one falls as anything does") {
    fell(orrek);
    const MobEntity* m = r.zone->find_mob(orrek);
    CHECK((!m || !m->alive()));
    return;
  }
  const EntityId ildra = r.foe("mason_ildra", {0, 0, 5});
  r.run(5);
  SECTION("one brought down by itself gets up with part of its health, and nothing can be done to it meanwhile") {
    fell(orrek);
    const MobEntity* m = r.zone->find_mob(orrek);
    REQUIRE(m);
    REQUIRE(m->down_until != 0);
    CHECK(m->untouchable());
    CHECK(m->hp == 1);
    r.run(static_cast<int>(r.zone->ticks(tie.seconds)) - 20);
    REQUIRE(r.zone->find_mob(orrek));
    CHECK(r.zone->find_mob(orrek)->down_until != 0);
    r.hero(0).auto_attack = false;
    r.run(40);
    REQUIRE(r.zone->find_mob(orrek));
    CHECK(r.zone->find_mob(orrek)->down_until == 0);
    CHECK(r.zone->find_mob(orrek)->hp == Approx(static_cast<float>(r.zone->find_mob(orrek)->stats.max_hp) * tie.value).epsilon(0.02));
    CHECK(r.zone->find_mob(ildra)->alive());
  }
  SECTION("the blow that lays one down leaves nothing on it") {
    // (At 60 and with any skill a warrior's Sundering Blow hurts, and then weakens the armour for half a minute.)
    for (int i = 0; i < 40 && r.zone->find_mob(orrek)->down_until == 0; ++i) {
      const Vec3 by = r.zone->find_mob(orrek)->pos;
      r.hero(0).pos = {by.x + 1.5f, 0, by.z};
      r.hero(0).yaw = std::atan2(by.x - r.hero(0).pos.x, -(by.z - r.hero(0).pos.z));
      r.hero(0).target = orrek;
      r.hero(0).endurance = r.hero(0).stats.max_endurance;
      r.hero(0).cooldowns.clear();
      r.zone->find_mob(orrek)->hp = 1;
      r.zone->find_mob(orrek)->buffs.clear();
      r.zone->use_ability(r.heroes[0], "sundering_blow", orrek, r.sink);
      if (r.zone->find_mob(orrek)->down_until == 0) r.run(40);
    }
    REQUIRE(r.zone->find_mob(orrek)->down_until != 0);
    CHECK(r.zone->find_mob(orrek)->buffs.empty());
  }
  SECTION("both in time, and it is over for both") {
    fell(orrek);
    REQUIRE(r.zone->find_mob(orrek)->down_until != 0);
    fell(ildra);
    r.run(2);
    const auto gone = [&](EntityId id) { const MobEntity* m = r.zone->find_mob(id); return !m || !m->alive(); };
    CHECK(gone(orrek));
    CHECK(gone(ildra));
  }
}

TEST_CASE("a raid dungeon's creatures are as hard as there are people, and a fight never gets easier", "[raid][raidfight][zone]") {
  Muster r;
  r.def.raid = true;
  std::vector<std::pair<float, float>> crowd;
  for (int i = 0; i < 12; ++i) crowd.emplace_back(200.0f + static_cast<float>(i), 200.0f);
  r.open(crowd);
  const EntityId b = r.zone->spawn_mob(*r.c.find_mob("old_ashback"), {0, 0, 0});
  r.run(30);
  const int usual = r.zone->find_mob(b)->stats.max_hp;
  std::vector<EntityId> more;
  for (int i = 0; i < 6; ++i) more.push_back(r.zone->add_player(at(210.0f, 205.0f + static_cast<float>(i), ("More" + std::string(1, static_cast<char>('A' + i))).c_str(), 60)));
  r.run(30);
  const int with_more = r.zone->find_mob(b)->stats.max_hp;
  CHECK(with_more == Approx(static_cast<float>(usual) * raid_mult(18, kFewestRaiders, r.c.social.raid_health_per_extra)).epsilon(0.001));
  const MobStats made = mob_stats(*r.c.find_mob("old_ashback"), r.c.rules.mob_scaling);
  const float harm = raid_mult(18, kFewestRaiders, r.c.social.raid_damage_per_extra);
  CHECK(harm > 1.0f);
  CHECK(r.zone->find_mob(b)->stats.spells == Approx(made.spells * harm));
  CHECK(r.zone->find_mob(b)->stats.hit.max == Approx(static_cast<float>(made.hit.max) * harm).margin(0.51));
  CHECK(r.zone->find_mob(b)->hp == with_more);
  // Hurt, it stays as it is when some go home.
  r.hero(0).pos = {3, 0, 0};
  r.zone->find_mob(b)->threat.add(r.heroes[0], 1e6);
  r.run(20);
  r.zone->find_mob(b)->hp = with_more / 2;
  for (EntityId id : more) r.zone->remove_player(id, r.sink);
  r.run(30);
  CHECK(r.zone->find_mob(b)->stats.max_hp == with_more);
  CHECK(r.zone->find_mob(b)->stats.spells == Approx(made.spells * harm));
}

TEST_CASE("the harm a raid's creatures do grows only so far, however many come", "[raid][raidfight][zone]") {
  Muster r;
  r.def.raid = true;
  std::vector<std::pair<float, float>> crowd;
  for (int i = 0; i < 72; ++i) crowd.emplace_back(200.0f + static_cast<float>(i % 12), 200.0f + static_cast<float>(i / 12));
  r.open(crowd);
  const EntityId b = r.zone->spawn_mob(*r.c.find_mob("old_ashback"), {0, 0, 0});
  r.run(30);
  const SocialRules& so = r.c.social;
  REQUIRE(raid_mult(72, kFewestRaiders, so.raid_damage_per_extra) > 1.0f + so.raid_damage_most);
  const MobStats made = mob_stats(*r.c.find_mob("old_ashback"), r.c.rules.mob_scaling);
  CHECK(r.zone->find_mob(b)->stats.spells == Approx(made.spells * (1.0f + so.raid_damage_most)));
  CHECK(r.zone->find_mob(b)->stats.max_hp == Approx(static_cast<float>(made.max_hp) * raid_mult(72, kFewestRaiders, so.raid_health_per_extra)).epsilon(0.001));
}

TEST_CASE("every strike to stand in leaves time to come, and can be done by the smallest raid", "[raid][raidfight][content]") {
  const Content& c = content();
  int share = 0, hold = 0, stacking = 0, bound = 0;
  std::set<std::string> in_raids;
  for (const auto& z : c.zones)
    if (z.raid)
      for (const auto& s : z.spawns) in_raids.insert(s.mob);
  for (const auto& m : c.mobs)
    for (const auto& s : m.specials) {
      INFO(m.id << " " << s.effect);
      if (s.kind != StrikeKind::Leave) {
        CHECK(in_raids.contains(m.id));
        CHECK(s.warn >= strike_least_gathering(c.rules.movement.run_speed) - 0.01f);
        ++(s.kind == StrikeKind::Share ? share : hold);
        if (s.kind == StrikeKind::Hold) CHECK(s.need * s.spots <= kFewestRaiders - 2);  // somebody has to keep it busy
      }
      if (s.stacks > 1) ++stacking;
      if (s.type == MobSpecialType::Bond) {
        ++bound;
        const MobDef* other = c.find_mob(s.mob);
        REQUIRE(other);
        CHECK(std::any_of(other->specials.begin(), other->specials.end(), [&](const MobSpecial& o) { return o.type == MobSpecialType::Bond && o.mob == m.id; }));
      }
    }
  CHECK(share >= 2);
  CHECK(hold >= 2);
  CHECK(stacking >= 3);
  CHECK(bound == 2);
}
