// Phase 6c: dungeons, bosses and their mechanics (adds, enrage timers, area attacks that punish a crowd,
// fear, summoning), mob specials (procs, casts, enrage, rampage), named rares, and the named loot.
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <set>

#include "zone_support.hpp"

using namespace zt;

namespace {

// Keeps the test's players alive and on the boss's hate list while the boss fights.
struct Fight {
  Zone zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId boss = 0;
  std::vector<EntityId> players;

  // The heroes are the boss's level, so its spells land as often as they would in play.
  Fight(const char* boss_id, std::vector<std::pair<float, float>> spots, std::uint64_t seed = 21) : zone(test_zone(), content(), kDt, seed) {
    for (std::size_t i = 0; i < spots.size(); ++i) {
      auto init = at(spots[i].first, spots[i].second, ("Hero" + std::string(1, static_cast<char>('A' + i))).c_str(), mob(boss_id).level);
      players.push_back(zone.add_player(init));
    }
    boss = zone.spawn_mob(mob(boss_id), {0, 0, 0});
    zone.tick(++t, sink);
    for (EntityId p : players) zone.find_mob(boss)->threat.add(p, 10.0);
  }
  MobEntity& b() { return *zone.find_mob(boss); }
  int T(float seconds) const { return static_cast<int>(zone.ticks(seconds)); }
  void run(int ticks_n) {
    for (int i = 0; i < ticks_n; ++i) {
      for (EntityId p : players)
        if (PlayerEntity* pl = zone.find(p)) {
          pl->hp = pl->stats.max_hp;  // the healers are very good
          pl->dead = false;
        }
      zone.tick(++t, sink);
    }
  }
  int adds() {
    int n = 0;
    zone.for_each_mob([&](const MobEntity& m) { n += (m.add_of == boss && m.alive()) ? 1 : 0; });
    return n;
  }
  int hits_on(EntityId p, const char* ability) {
    int n = 0;
    for (const auto& e : sink.all<proto::CombatEvent>(p))
      if (e.target_id == p && e.ability == ability) ++n;
    return n;
  }
};

const MobSpecial* special(const MobDef& m, MobSpecialType t) {
  for (const auto& s : m.specials)
    if (s.type == t) return &s;
  return nullptr;
}

}  // namespace

TEST_CASE("every dungeon: one boss with a mechanic in the boss room, named rares, and the named loot", "[dungeons][content]") {
  const Content& c = content();
  int dungeons = 0;
  std::map<int, int> per_band;
  std::map<std::string, int> captains;
  for (const auto& z : c.zones) {
    if (!z.has_dungeon) continue;
    ++dungeons;
    INFO(z.id);
    for (std::size_t b = 0; b < kLevelBands.size(); ++b)
      if (z.level_min >= kLevelBands[b].first && (z.level_min < kLevelBands[b].second || b + 1 == kLevelBands.size())) {
        ++per_band[static_cast<int>(b)];
        break;
      }
    std::vector<const MobDef*> bosses;
    std::set<std::string> rares;
    for (const auto& sp : z.spawns) {
      const MobDef* m = c.find_mob(sp.mob);
      REQUIRE(m);
      // Phase 85: a raid meets others on its way to the one at the end; they have gear of their own.
      const LootTable* own = c.find_loot(m->loot);
      const auto of_its_own = [&](const LootDrop& d) { const ItemDef* it = c.find_item(d.item); return it && it->source == "boss:" + m->id; };
      if (m->boss && own && std::any_of(own->drops.begin(), own->drops.end(), of_its_own)) {
        CHECK(z.raid);
        CHECK(std::count_if(own->drops.begin(), own->drops.end(), of_its_own) >= 3);
        ++captains[z.id];
        continue;
      }
      if (m->boss) bosses.push_back(m);
      if (!sp.rare.empty()) rares.insert(sp.rare);
      CHECK_FALSE(CollisionMap({}, {}, z.layout->tiles).overlaps(sp.x, sp.z, 0.5f));
    }
    REQUIRE(bosses.size() == 1);
    const MobDef& boss = *bosses.front();
    CHECK(boss.named);
    CHECK(boss.level <= z.level_max);
    CHECK(boss.level >= z.level_min);
    const bool mechanic = special(boss, MobSpecialType::Adds) || special(boss, MobSpecialType::EnrageTimer) ||
                          special(boss, MobSpecialType::Aoe) || special(boss, MobSpecialType::Summon);
    CHECK(mechanic);
    CHECK_FALSE(rares.empty());
    // The boss carries the dungeon's named items.
    const LootTable* lt = c.find_loot(boss.loot);
    REQUIRE(lt);
    int named = 0;
    for (const auto& d : lt->drops)
      if (const ItemDef* it = c.find_item(d.item); it && it->source == "dungeon:" + z.id) ++named;
    CHECK(named >= 6);
  }
  CHECK(dungeons >= 8);
  CHECK(captains.size() == 2);
  for (const auto& [zone, n] : captains) CHECK(n >= 2);
  CHECK(per_band[0] >= 2);
  CHECK(per_band[1] >= 2);
  CHECK(per_band[2] >= 2);
  CHECK(per_band[3] >= 2);
  // No named item is left without a source of drops.
  std::set<std::string> dropped;
  for (const auto& t : c.loot_tables)
    for (const auto& d : t.drops) dropped.insert(d.item);
  for (const auto& it : c.items)
    if (it.source.rfind("dungeon:", 0) == 0) CHECK(dropped.contains(it.id));
}

TEST_CASE("boss adds: helpers join at each health threshold and leave when the boss resets", "[dungeons][specials]") {
  Fight f("the_rattle_king", {{2, 0}});
  f.run(10);
  REQUIRE(f.b().state == AiState::Aggro);
  CHECK(f.adds() == 0);
  f.b().hp = f.b().stats.max_hp * 60 / 100;
  f.run(2);
  CHECK(f.adds() == 2);
  CHECK(f.sink.chat_count(f.players[0], "Rise, my subjects") == 1);
  f.run(5);
  CHECK(f.adds() == 2);  // each threshold once
  f.b().hp = f.b().stats.max_hp * 30 / 100;
  f.run(2);
  CHECK(f.adds() == 4);
  // The adds fight too.
  int engaged = 0;
  f.zone.for_each_mob([&](const MobEntity& m) { engaged += (m.add_of == f.boss && m.threat.contains(f.players[0])) ? 1 : 0; });
  CHECK(engaged == 4);
  // Everyone runs: the boss leashes, its adds are gone, and the next fight starts fresh.
  f.zone.find(f.players[0])->pos = {450, 0, 450};
  for (int i = 0; i < 2000 && f.b().state != AiState::Leash; ++i) f.run(1);
  REQUIRE(f.b().state == AiState::Leash);
  f.run(2);
  CHECK(f.adds() == 0);
}

TEST_CASE("enrage timers and low-health enrage raise a mob's damage", "[dungeons][specials]") {
  Fight f("the_cinder_foreman", {{2, 0}});
  const MobSpecial* timer = special(mob("the_cinder_foreman"), MobSpecialType::EnrageTimer);
  REQUIRE(timer);
  f.run(20);
  CHECK(f.b().enrage_pct == 0.0f);
  f.run(f.T(timer->seconds));
  CHECK(f.b().enrage_pct >= timer->value);
  CHECK(f.sink.chat_count(f.players[0], "Back to work") == 1);

  Fight g("the_storm_herald", {{2, 0}});
  g.run(10);
  CHECK(g.b().enrage_pct == 0.0f);
  g.b().hp = g.b().stats.max_hp / 10;
  g.run(2);
  CHECK(g.b().enraged);
  CHECK(g.b().enrage_pct > 0.0f);
}

TEST_CASE("an area attack at the target hits those beside it too, and no one far away", "[dungeons][specials]") {
  // Mirefang sprays venom at its target (Phase 60: a strike they do not step out of): the two standing together are both hit.
  Fight f("mirefang", {{2, 0}, {3.5f, 1}, {2, 25}});
  const MobSpecial* spray = special(mob("mirefang"), MobSpecialType::Aoe);
  REQUIRE(spray);
  CHECK_FALSE(spray->on_self);
  f.zone.find_mob(f.boss)->threat.add(f.players[0], 1000.0);  // the tank holds it
  const AbilityDef* a = content().find_mob_spell(spray->effect);
  REQUIRE(a);
  f.run(f.T(spray->every * 3.0f) + 10);
  const int tank = f.hits_on(f.players[0], a->name.c_str());
  const int next_to_tank = f.hits_on(f.players[1], a->name.c_str());
  const int far = f.hits_on(f.players[2], a->name.c_str());
  CHECK(tank >= 2);
  CHECK(next_to_tank >= 1);  // landed or resisted, it reached them
  CHECK(far == 0);
}

TEST_CASE("a boss's dread pulse frightens everyone close to it", "[dungeons][specials]") {
  Fight f("the_pale_abbot", {{8, 0}, {30, 0}});  // (Phase 60: a ring: close in is safe, and he stands while he calls it)
  const MobSpecial* pulse = special(mob("the_pale_abbot"), MobSpecialType::Aoe);
  REQUIRE(pulse);
  CHECK(pulse->on_self);
  f.zone.find_mob(f.boss)->threat.add(f.players[0], 1000.0);
  bool feared = false;
  for (int i = 0; i < f.T(pulse->every * 4.0f) && !feared; ++i) {
    if (f.b().windup.id != 0) f.zone.find(f.players[0])->pos = {f.b().pos.x + 10.0f, 0, f.b().pos.z};
    f.run(1);
    feared = (control_bits(f.zone.find(f.players[0])->buffs) & kControlFear) != 0;
  }
  CHECK(feared);  // (a resist can save you once; four pulses never all miss with this seed)
  CHECK((control_bits(f.zone.find(f.players[1])->buffs) & kControlFear) == 0);
}

TEST_CASE("a summoning boss pulls a target that runs too far back to it", "[dungeons][specials]") {
  Fight f("admiral_grell", {{2, 0}});
  const MobSpecial* summon = special(mob("admiral_grell"), MobSpecialType::Summon);
  REQUIRE(summon);
  f.run(10);
  // The target runs, and the boss is rooted so it cannot follow.
  AbilityDef root;
  root.id = root.name = root.stack_group = "test_root";
  root.target = TargetType::Enemy;
  EffectDef held;
  held.type = EffectType::Root;
  held.duration = 600;
  root.effects.push_back(held);
  f.zone.force_effect(f.boss, root, 60, f.sink);
  f.zone.find(f.players[0])->pos = {summon->range + 15.0f, 0, 0};
  bool pulled = false;
  for (int i = 0; i < f.T(summon->every * 2.0f) && !pulled; ++i) {
    f.run(1);
    pulled = horizontal_distance(f.zone.find(f.players[0])->pos, f.b().pos) < 4.0f;
  }
  CHECK(pulled);
  CHECK(f.sink.chat_count(f.players[0], "None leave my ship") >= 1);
}

TEST_CASE("procs cast through the spell engine: a venomous bite poisons", "[dungeons][specials]") {
  Fight f("venomfang_cobra", {{1.5f, 0}});
  const MobSpecial* proc = special(mob("venomfang_cobra"), MobSpecialType::Proc);
  REQUIRE(proc);
  const AbilityDef* venom = content().find_mob_spell(proc->effect);
  REQUIRE(venom);
  bool poisoned = false;
  for (int i = 0; i < 20 * 120 && !poisoned; ++i) {
    f.run(1);
    for (const auto& b : f.zone.find(f.players[0])->buffs) poisoned = poisoned || b.ability_id == venom->id;
  }
  CHECK(poisoned);
  int ticks_seen = 0;
  for (const auto& e : f.sink.all<proto::CombatEvent>(f.players[0]))
    if (e.kind == static_cast<std::uint8_t>(CombatKind::DotTick) && e.ability == venom->name) ++ticks_seen;
  f.run(f.T(6.0f));
  for (const auto& e : f.sink.all<proto::CombatEvent>(f.players[0]))
    if (e.kind == static_cast<std::uint8_t>(CombatKind::DotTick) && e.ability == venom->name) --ticks_seen;
  CHECK(ticks_seen < 0);  // it keeps ticking
}

TEST_CASE("a pet tanking a mob still takes its procs, and its rampage reaches the players beside it", "[dungeons][specials][pets]") {
  // Phase 20 (audit H10): a venomous bite poisons the pet tanking the cobra, and the poison keeps ticking.
  Fight f("venomfang_cobra", {{3.0f, 0}});
  f.zone.restore_pet(f.players[0], content().pets.front().id, mob("venomfang_cobra").level, 1.0f, f.sink);
  const EntityId pet = f.zone.find(f.players[0])->pet;
  REQUIRE(pet != 0);
  f.zone.find_mob(pet)->pos = {1.0f, 0.0f, 0.0f};
  f.b().threat.add(pet, 100000.0);
  const MobSpecial* proc = special(mob("venomfang_cobra"), MobSpecialType::Proc);
  REQUIRE(proc);
  const AbilityDef* venom = content().find_mob_spell(proc->effect);
  REQUIRE(venom);
  const auto keep_pet = [&] {  // neither the pet nor the cobra dies while we watch
    if (MobEntity* p = f.zone.find_mob(pet); p && p->alive()) p->hp = p->stats.max_hp;
    if (MobEntity* c = f.zone.find_mob(f.boss); c && c->alive()) c->hp = c->stats.max_hp;
  };
  bool poisoned = false;
  for (int i = 0; i < 20 * 120 && !poisoned; ++i) {
    keep_pet();
    f.run(1);
    REQUIRE(f.zone.find_mob(pet));
    for (const auto& b : f.zone.find_mob(pet)->buffs) poisoned = poisoned || b.ability_id == venom->id;
  }
  CHECK(poisoned);
  const auto pet_ticks = [&] {
    int n = 0;
    for (const auto& e : f.sink.all<proto::CombatEvent>(f.players[0]))
      if (e.kind == static_cast<std::uint8_t>(CombatKind::DotTick) && e.target_id == pet && e.ability == venom->name) ++n;
    return n;
  };
  const int before = pet_ticks();
  for (int i = 0; i < f.T(7.0f); ++i) {
    keep_pet();
    f.run(1);
  }
  CHECK(pet_ticks() > before);  // the poison ticks on the pet
  // A pet tanking an ogre: its rampage still swings at a player beside it.
  Fight g("mine_ogre", {{2.0f, 0}});
  g.zone.restore_pet(g.players[0], content().pets.front().id, mob("mine_ogre").level, 1.0f, g.sink);
  const EntityId gpet = g.zone.find(g.players[0])->pet;
  REQUIRE(gpet != 0);
  g.zone.find_mob(gpet)->pos = {1.0f, 0.0f, 0.0f};
  g.b().threat.add(gpet, 100000.0);
  const auto swings_at_player = [&] {
    int n = 0;
    for (const auto& e : g.sink.all<proto::CombatEvent>(g.players[0]))
      if (e.source_id == g.boss && e.target_id == g.players[0] && e.ability.empty()) ++n;
    return n;
  };
  for (int i = 0; i < 20 * 120 && swings_at_player() == 0; ++i) {
    if (MobEntity* p = g.zone.find_mob(gpet); p && p->alive()) p->hp = p->stats.max_hp;
    if (MobEntity* o = g.zone.find_mob(g.boss); o && o->alive()) o->hp = o->stats.max_hp;
    g.run(1);
  }
  CHECK(swings_at_player() > 0);
  REQUIRE(g.zone.find_mob(g.boss));
  CHECK(g.b().threat.top() == gpet);  // the pet still holds it: the player was hit by rampage
}

TEST_CASE("a boss's stun proc stuns the player it hits, and the pet that tanks it", "[dungeons][specials][pets]") {
  // Phase 20 (PR #14 review): a stun is no lasting effect, so a mob spell's stun used to be dropped. The
  // cobra's venom gains a 3 s stun here (no shipped mob spell stuns yet; content may add one).
  Content c = content();
  const MobSpecial* proc = special(*c.find_mob("venomfang_cobra"), MobSpecialType::Proc);
  REQUIRE(proc);
  AbilityDef* venom = nullptr;
  for (auto& s : c.mob_spells)
    if (s.id == proc->effect) venom = &s;
  REQUIRE(venom);
  EffectDef stun;
  stun.type = EffectType::Stun;
  stun.duration = 3.0f;
  venom->effects.push_back(stun);
  const int level = c.find_mob("venomfang_cobra")->level;
  Zone zone(test_zone(), c, kDt, 21);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId hero = zone.add_player(at(1.5f, 0, "Stunned", level));
  const EntityId cobra = zone.spawn_mob(*c.find_mob("venomfang_cobra"), {0, 0, 0});
  zone.tick(++t, sink);
  zone.find_mob(cobra)->threat.add(hero, 10.0);
  const auto stun_events = [&](EntityId on) {
    int n = 0;
    for (const auto& e : sink.all<proto::CombatEvent>(hero))
      if (e.kind == static_cast<std::uint8_t>(CombatKind::Stun) && e.target_id == on && e.ability == venom->name) ++n;
    return n;
  };
  bool stunned = false;
  for (int i = 0; i < 20 * 120 && !stunned; ++i) {
    zone.find(hero)->hp = zone.find(hero)->stats.max_hp;
    zone.find_mob(cobra)->hp = zone.find_mob(cobra)->stats.max_hp;
    zone.tick(++t, sink);
    stunned = zone.find(hero)->stunned_until > t;
  }
  REQUIRE(stunned);
  CHECK(stun_events(hero) >= 1);
  CHECK(zone.find(hero)->stunned_until <= t + zone.ticks(3.0f));
  // A short stun on a long one leaves the long one standing, and the event reports what stands.
  zone.find(hero)->stunned_until = t + zone.ticks(300.0f);
  const int stuns = stun_events(hero);
  for (int i = 0; i < 20 * 120 && stun_events(hero) == stuns; ++i) {
    zone.find(hero)->hp = zone.find(hero)->stats.max_hp;
    zone.find_mob(cobra)->hp = zone.find_mob(cobra)->stats.max_hp;
    zone.tick(++t, sink);
  }
  REQUIRE(stun_events(hero) > stuns);
  std::uint32_t reported = 0;
  for (const auto& e : sink.all<proto::CombatEvent>(hero))
    if (e.kind == static_cast<std::uint8_t>(CombatKind::Stun) && e.target_id == hero) reported = e.amount;
  CHECK(reported > 3000);  // the long stun's remainder, not the bite's 3 s
  zone.find(hero)->stunned_until = 0;
  // The same bite on a pet holding the cobra stuns the pet.
  zone.restore_pet(hero, c.pets.front().id, level, 1.0f, sink);
  const EntityId pet = zone.find(hero)->pet;
  REQUIRE(pet != 0);
  zone.find_mob(pet)->pos = {1.0f, 0.0f, 0.0f};
  zone.find(hero)->pos = {30.0f, 0.0f, 0.0f};
  zone.find_mob(cobra)->threat.add(pet, 100000.0);
  bool pet_stunned = false;
  for (int i = 0; i < 20 * 120 && !pet_stunned; ++i) {
    zone.find(hero)->hp = zone.find(hero)->stats.max_hp;
    if (MobEntity* p = zone.find_mob(pet); p && p->alive()) p->hp = p->stats.max_hp;
    zone.find_mob(cobra)->hp = zone.find_mob(cobra)->stats.max_hp;
    zone.tick(++t, sink);
    REQUIRE(zone.find_mob(pet));
    pet_stunned = zone.find_mob(pet)->stunned_until > t;
  }
  CHECK(pet_stunned);
  CHECK(stun_events(pet) >= 1);
}

TEST_CASE("a mob's stun reports the time it really holds, and a level cap fails it out loud", "[dungeons][specials]") {
  // Phase 20 (PR #14 review). The cobra's venom gains a stun of `seconds`, capped at `cap` (0 = none).
  const int level = mob("venomfang_cobra").level;
  const auto bite = [&](float seconds, int cap, CombatKind want, std::uint32_t& amount, bool& stunned) {
    Content c = content();
    const MobSpecial* proc = special(*c.find_mob("venomfang_cobra"), MobSpecialType::Proc);
    REQUIRE(proc);
    AbilityDef* venom = nullptr;
    for (auto& s : c.mob_spells)
      if (s.id == proc->effect) venom = &s;
    REQUIRE(venom);
    EffectDef stun;
    stun.type = EffectType::Stun;
    stun.duration = seconds;
    stun.max_target_level = cap;
    venom->effects.push_back(stun);
    Zone zone(test_zone(), c, kDt, 21);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId hero = zone.add_player(at(1.5f, 0, "Bitten", level));
    const EntityId cobra = zone.spawn_mob(*c.find_mob("venomfang_cobra"), {0, 0, 0});
    zone.tick(++t, sink);
    zone.find_mob(cobra)->threat.add(hero, 10.0);
    stunned = false;
    bool seen = false;
    for (int i = 0; i < 20 * 120 && !seen; ++i) {
      zone.find(hero)->hp = zone.find(hero)->stats.max_hp;
      zone.find_mob(cobra)->hp = zone.find_mob(cobra)->stats.max_hp;
      zone.tick(++t, sink);
      stunned = stunned || zone.find(hero)->stunned_until > t;
      for (const auto& e : sink.all<proto::CombatEvent>(hero))
        if (e.kind == static_cast<std::uint8_t>(want) && e.target_id == hero && e.ability == venom->name) {
          seen = true;
          amount = e.amount;
        }
    }
    REQUIRE(seen);
    return zone.ticks(seconds);
  };
  std::uint32_t amount = 0;
  bool stunned = false;
  const std::uint32_t held = bite(0.12f, 0, CombatKind::Stun, amount, stunned);  // not a whole number of ticks
  CHECK(stunned);
  CHECK(amount == static_cast<std::uint32_t>(std::lround(static_cast<float>(held) * kDt * 1000.0f)));
  bite(3.0f, level - 1, CombatKind::StunFail, amount, stunned);  // the hero is above the cap
  CHECK_FALSE(stunned);
}

TEST_CASE("named rares take their trash type's place, one at a time", "[dungeons][spawns]") {
  ZoneDef z = test_zone();
  MobSpawn sp;
  sp.mob = "warren_rat";
  sp.x = 100;
  sp.z = 100;
  sp.count = 4;
  sp.radius = 10;
  sp.rare = "gnawbone";
  sp.rare_chance = 1.0f;
  z.spawns.push_back(sp);
  Zone zone(z, content(), kDt, 5);
  int rare = 0, plain = 0;
  zone.for_each_mob([&](const MobEntity& m) {
    if (m.def->id == "gnawbone") ++rare;
    if (m.def->id == "warren_rat") ++plain;
  });
  CHECK(rare == 1);
  CHECK(plain == 3);
}

TEST_CASE("a named rare comes for whoever has a quest for it", "[dungeons][spawns][quests]") {
  const QuestDef& q = *content().find_quest("hollowpine_captain");
  const std::string& captain = q.steps[0].mobs[0];
  ZoneDef z = test_zone();
  MobSpawn sp;
  sp.mob = "drowned_sailor";
  sp.x = 100;
  sp.z = 100;
  sp.count = 1;
  sp.radius = 1;
  sp.rare = captain;
  sp.rare_chance = 0.0001f;
  z.spawns.push_back(sp);
  const auto comes = [&](bool asked, bool raid, bool leaves = false) {
    z.raid = raid;
    Zone zone(z, content(), kDt, 5);
    RecordingSink sink;
    const EntityId p = zone.add_player(at(10, 10, "Seeker", 60));
    if (asked) zone.find(p)->quests.accept(q);
    EntityId there = 0;
    zone.for_each_mob([&](const MobEntity& m) { there = m.id; });
    REQUIRE(zone.find_mob(there)->def->id == "drowned_sailor");
    zone.gm_kill_mob(there, sink);
    if (leaves) zone.remove_player(p, sink);
    for (std::uint32_t t = 1; t <= 20 * 700; ++t) zone.tick(t, sink);
    bool come = false;
    zone.for_each_mob([&](const MobEntity& m) { come = come || m.def->id == captain; });
    return come;
  };
  CHECK(comes(true, false));
  CHECK(comes(true, false, true));  // (settled when the one in its place fell: they may step out meanwhile)
  CHECK_FALSE(comes(false, false));
  CHECK_FALSE(comes(true, true));  // (not in a raid's dungeon: there it is a matter of luck)
}

TEST_CASE("a rare slain too early is not half an hour away for whoever needs it next", "[dungeons][spawns][quests]") {
  const QuestDef& q = *content().find_quest("hollowpine_captain");
  ZoneDef z = test_zone();
  MobSpawn sp;
  sp.mob = "drowned_sailor";
  sp.x = 100;
  sp.z = 100;
  sp.count = 1;
  sp.radius = 1;
  sp.rare = q.steps[0].mobs[0];
  sp.rare_chance = 1.0f;
  z.spawns.push_back(sp);
  const MobDef& captain = *content().find_mob(sp.rare);
  const int common = static_cast<int>(content().find_mob(sp.mob)->respawn_seconds);
  REQUIRE(captain.respawn_seconds > static_cast<float>(2 * common));
  const auto back_by = [&](bool asked) {
    Zone zone(z, content(), kDt, 5);
    RecordingSink sink;
    const EntityId p = zone.add_player(at(10, 10, "Seeker", 60));
    const auto there = [&] {
      EntityId id = 0;
      zone.for_each_mob([&](const MobEntity& m) {
        if (m.def == &captain && m.state != AiState::Dead && m.state != AiState::Respawn) id = m.id;
      });
      return id;
    };
    REQUIRE(there() != 0);
    zone.gm_kill_mob(there(), sink);
    if (asked) zone.find(p)->quests.accept(q);  // taken on only afterwards
    for (std::uint32_t t = 1; t <= 20u * static_cast<std::uint32_t>(common + 20); ++t) zone.tick(t, sink);
    return there() != 0;
  };
  CHECK(back_by(true));
  CHECK_FALSE(back_by(false));
}

TEST_CASE("a boss's adds leave when it dies, and a blast around it lands even while a pet tanks", "[dungeons][specials]") {
  Fight f("the_rattle_king", {{1.5f, 0}});
  f.run(10);
  f.b().hp = f.b().stats.max_hp * 60 / 100;
  f.run(2);
  REQUIRE(f.adds() == 2);
  // Finish the king: his skeletons go with him.
  f.zone.set_target(f.players[0], f.boss, f.sink);
  f.zone.set_auto_attack(f.players[0], true, f.sink);
  for (int i = 0; i < 4000 && f.zone.find_mob(f.boss) && f.b().alive(); ++i) {
    f.b().hp = 1;
    f.run(1);
  }
  REQUIRE((!f.zone.find_mob(f.boss) || !f.b().alive()));
  f.run(1);
  CHECK(f.adds() == 0);

  // The Pale Abbot's dread pulse is centred on himself: it fires with a pet on top of his hate list.
  Fight g("the_pale_abbot", {{9, 0}});
  g.zone.restore_pet(g.players[0], content().pets.front().id, 33, 1.0f, g.sink);
  const EntityId pet = g.zone.find(g.players[0])->pet;
  REQUIRE(pet != 0);
  g.zone.find_mob(g.boss)->threat.add(pet, 100000.0);
  const MobSpecial* pulse = special(mob("the_pale_abbot"), MobSpecialType::Aoe);
  REQUIRE(pulse);
  const AbilityDef* a = content().find_mob_spell(pulse->effect);
  REQUIRE(a);
  std::uint32_t pulses = 0;  // the last one's id
  for (int i = 0; i < g.T(pulse->every * 3.0f) + 10; ++i) {
    g.run(1);
    if (g.b().windup.id == 0) continue;
    pulses = g.b().windup.id;
    // (Phase 60: a ring that spares whoever stands close, as the pet's owner does; here the owner stands in it.)
    g.zone.find(g.players[0])->pos = {g.b().pos.x + 9.0f, 0, g.b().pos.z};
  }
  CHECK(pulses != 0);
  CHECK(g.hits_on(g.players[0], a->name.c_str()) >= 1);
}
