// Phase 60: strikes, the boss attacks that show where they will land. The shapes and the walk out of them (pure), and
// a fight: the warning, standing in it, stepping out of it, and what calls it off.
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <optional>
#include <set>
#include <utility>

#include "game/strikes.hpp"
#include "zone_support.hpp"

using namespace zt;

namespace {

const MobSpecial* strike_of(const MobDef& m) {
  for (const auto& s : m.specials)
    if (s.type == MobSpecialType::Aoe && s.warn > 0.0f) return &s;
  return nullptr;
}

// One boss at the middle of an empty field and heroes of its level round it, who neither die nor fight back.
struct Duel {
  Zone zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId boss = 0;
  std::vector<EntityId> heroes;
  const MobSpecial& strike;
  std::string name;  // what its strike is called

  Duel(const char* id, std::vector<std::pair<float, float>> spots, ZoneDef def = test_zone(), std::uint64_t seed = 60)
      : zone(def, content(), kDt, seed), strike(*strike_of(mob(id))), name(content().find_mob_spell(strike.effect)->name) {
    for (std::size_t i = 0; i < spots.size(); ++i)
      heroes.push_back(zone.add_player(at(spots[i].first, spots[i].second, ("Hero" + std::string(1, static_cast<char>('A' + i))).c_str(), mob(id).level)));
    boss = zone.spawn_mob(mob(id), {0, 0, 0});
    run(1);
    double threat = 1000.0;  // the first holds it
    for (EntityId h : heroes) {
      b().threat.add(h, threat);
      threat = 10.0;
    }
  }
  MobEntity& b() { return *zone.find_mob(boss); }
  PlayerEntity& hero(std::size_t i) { return *zone.find(heroes[i]); }
  void run(int n) {
    for (int i = 0; i < n; ++i) {
      for (EntityId h : heroes)
        if (PlayerEntity* p = zone.find(h)) {
          p->hp = p->stats.max_hp;
          p->dead = false;
        }
      zone.tick(++t, sink);
    }
  }
  // Runs until the boss winds up its first strike; the warning the first hero got.
  proto::AreaWarning wind_up() {
    for (int i = 0; i < static_cast<int>(zone.ticks(strike.every)) + 40 && b().windup.id == 0; ++i) run(1);
    const auto w = sink.last<proto::AreaWarning>(heroes[0]);
    REQUIRE(w);
    REQUIRE(b().windup.id == w->strike_id);
    return *w;
  }
  std::optional<proto::AreaWarningEnd> run_out() {  // until this strike has landed or been called off
    for (int i = 0; i < 200 && zone.find_mob(boss) && b().windup.id != 0; ++i) run(1);
    return sink.last<proto::AreaWarningEnd>(heroes[0]);
  }
  int struck(std::size_t i) const {  // hit or resisted: it reached them (its stun, fear or venom tells of itself besides)
    int n = 0;
    for (const auto& e : sink.all<proto::CombatEvent>(heroes[i]))
      if (e.target_id == heroes[i] && e.ability == name &&
          (e.kind == static_cast<std::uint8_t>(CombatKind::SpellHit) || e.kind == static_cast<std::uint8_t>(CombatKind::Resist)))
        ++n;
    return n;
  }
};

}  // namespace

TEST_CASE("what lies inside a strike's shapes", "[strikes]") {
  // Yaw 0 looks along -Z.
  const StrikeArea circle{StrikeShape::Circle, 10, 5, 0, 4, 0};
  CHECK(in_strike(circle, 10, 5));
  CHECK(in_strike(circle, 14, 5));
  CHECK_FALSE(in_strike(circle, 14.1f, 5));
  const StrikeArea ring{StrikeShape::Ring, 0, 0, 0, 12, 5};
  CHECK_FALSE(in_strike(ring, 0, 0));
  CHECK_FALSE(in_strike(ring, 4.9f, 0));
  CHECK(in_strike(ring, 0, 5.1f));
  CHECK_FALSE(in_strike(ring, 0, 12.1f));
  const StrikeArea cone{StrikeShape::Cone, 0, 0, 0, 10, 90};
  CHECK(in_strike(cone, 0, -9));
  CHECK(in_strike(cone, 4, -4.1f));
  CHECK_FALSE(in_strike(cone, 4.2f, -4));
  CHECK_FALSE(in_strike(cone, 0, 3));  // behind it
  CHECK_FALSE(in_strike(cone, 0, -10.1f));
  const StrikeArea line{StrikeShape::Line, 0, 0, -kPi / 2.0f, 20, 4};  // towards +X
  CHECK(in_strike(line, 19, 1.9f));
  CHECK(in_strike(line, 1, -1.9f));
  CHECK_FALSE(in_strike(line, 10, 2.1f));
  CHECK_FALSE(in_strike(line, -1, 0));
  CHECK_FALSE(in_strike(line, 20.5f, 0));
  // Arms go evenly round.
  const auto cross = strike_arms(StrikeShape::Line, 0, 0, 0, 10, 2, 4);
  REQUIRE(cross.size() == 4);
  for (const auto& [x, z] : {std::pair{8.0f, 0.0f}, {-8.0f, 0.0f}, {0.0f, 8.0f}, {0.0f, -8.0f}})
    CHECK(std::count_if(cross.begin(), cross.end(), [&, px = x, pz = z](const StrikeArea& a) { return in_strike(a, px, pz); }) == 1);
  CHECK(std::none_of(cross.begin(), cross.end(), [](const StrikeArea& a) { return in_strike(a, 4, 4); }));
}

TEST_CASE("every shipped strike can be walked out of, from anywhere in it, before it lands", "[strikes][content]") {
  int strikes = 0;
  for (const auto& m : content().mobs) {
    if (m.boss) CHECK(strike_of(m) != nullptr);  // each has a move of its own
    for (const auto& s : m.specials) {
      if (s.warn <= 0.0f) continue;
      ++strikes;
      INFO(m.id << " " << s.effect);
      const auto areas = strike_arms(s.shape, 0, 0, 0, s.range, s.width, s.arms);
      const float walk = strike_escape(s.shape, s.range, s.width, s.arms);
      CHECK(kStrikeNotice + walk / content().rules.movement.run_speed <= s.warn + 0.01f);
      // Tried on foot: from a grid of points inside it, some way straight out is no longer than that.
      const auto inside = [&](float x, float z) { return std::any_of(areas.begin(), areas.end(), [&](const StrikeArea& a) { return in_strike(a, x, z); }); };
      int stuck = 0;
      const float cell = std::max(0.5f, s.range / 16.0f);
      for (float x = -s.range; x <= s.range; x += cell)
        for (float z = -s.range; z <= s.range; z += cell) {
          if (!inside(x, z)) continue;
          bool out = false;
          for (int k = 0; k < 72 && !out; ++k) {
            const float a = static_cast<float>(k) * kPi / 36.0f;
            out = !inside(x + std::cos(a) * (walk + 0.3f), z + std::sin(a) * (walk + 0.3f));
            for (float d = 0.5f; d < walk && !out; d += 0.5f) out = !inside(x + std::cos(a) * d, z + std::sin(a) * d);
          }
          if (!out) ++stuck;
        }
      CHECK(stuck == 0);
    }
  }
  CHECK(strikes >= 48);  // Phase 61: every named creature, every boss twice, and one kind in each dungeon
}

TEST_CASE("a strike is shown, then hits who stayed and spares who stepped out", "[strikes][zone]") {
  Duel d("the_rattle_king", {{2, 0}, {0, 5}, {0, 12}});
  const auto w = d.wind_up();
  CHECK(w.entity_id == d.boss);
  CHECK(w.ability == d.name);
  CHECK(w.warn_ms == static_cast<std::uint32_t>(std::lround(d.strike.warn * 1000.0f)));
  CHECK(w.land_ms == w.warn_ms);
  REQUIRE(w.areas.size() == 1);
  CHECK(w.areas[0].shape == static_cast<std::uint8_t>(StrikeShape::Circle));
  CHECK(w.areas[0].range == d.strike.range);
  CHECK(d.sink.all<proto::AreaWarning>(d.heroes[2]).size() == 1);  // those outside it see it too
  const auto told = d.sink.last<proto::ChatMessage>(d.heroes[2]);
  REQUIRE(told);
  CHECK(told->text == d.strike.message);
  CHECK(told->channel == static_cast<std::uint8_t>(ChatChannel::Emote));  // "The Rattle King calls...", not "says, 'calls...'"
  // It stands still and does not swing while it winds up.
  const Vec3 stood = d.b().pos;
  const auto swings = [&] {
    int n = 0;
    for (const auto& e : d.sink.all<proto::CombatEvent>(d.heroes[0]))
      if (e.source_id == d.boss && e.ability.empty()) ++n;
    return n;
  };
  const int before = swings();
  d.run(static_cast<int>(d.zone.ticks(d.strike.warn)) / 2);
  CHECK(d.struck(0) == 0);
  CHECK(d.b().windup.id == w.strike_id);
  d.hero(0).pos = {10, 0, 0};  // the first steps out; the second stays
  const auto end = d.run_out();
  REQUIRE(end);
  CHECK(end->strike_id == w.strike_id);
  CHECK(end->landed);
  CHECK(horizontal_distance(d.b().pos, stood) < 0.01f);
  CHECK(swings() == before);
  CHECK(d.struck(0) == 0);
  CHECK(d.struck(1) == 1);
  CHECK(d.struck(2) == 0);
  // And it fights on: another comes in its time.
  const auto next = d.wind_up();
  CHECK(next.strike_id != w.strike_id);
}

TEST_CASE("a ring spares who stands close, and a cone who stands behind", "[strikes][zone]") {
  Duel abbot("the_pale_abbot", {{2, 0}, {0, 10}});
  abbot.wind_up();
  abbot.run_out();
  CHECK(abbot.struck(0) == 0);
  CHECK(abbot.struck(1) == 1);

  Duel wyrm("mirefang", {{4, 0}, {-4, 0}, {4, 1}});
  const auto w = wyrm.wind_up();
  REQUIRE(w.areas.size() == 1);
  CHECK(w.areas[0].width == wyrm.strike.width);
  wyrm.run_out();
  CHECK(wyrm.struck(0) == 1);
  CHECK(wyrm.struck(1) == 0);
  CHECK(wyrm.struck(2) == 1);
}

TEST_CASE("spots mark the ground under each foe, and one hit is all anyone takes", "[strikes][zone]") {
  Duel d("the_storm_herald", {{2, 0}, {3, 0}, {0, 20}, {20, 20}});
  const auto w = d.wind_up();
  CHECK(w.areas.size() == 3);  // (it may mark five, but fights four, and two of them stand together)
  d.hero(3).pos = {30, 0, 20};
  d.run_out();
  CHECK(d.struck(0) == 1);
  CHECK(d.struck(1) == 1);
  CHECK(d.struck(2) == 1);
  CHECK(d.struck(3) == 0);

  // However its foes stand, no two marks overlap: each can be left on its own.
  std::vector<std::pair<float, float>> round{{0.5f, 0}};
  for (int i = 0; i < 6; ++i) round.push_back({8.0f * std::cos(static_cast<float>(i)), 8.0f * std::sin(static_cast<float>(i))});
  round.push_back({18, 0});
  round.push_back({-18, 0});
  Duel wide("the_obsidian_tyrant", round);
  wide.wind_up();
  const auto marks = wide.sink.last<proto::AreaWarning>(wide.heroes[0]);
  REQUIRE(marks);
  CHECK(marks->areas.size() > 1);
  for (std::size_t i = 0; i < marks->areas.size(); ++i)
    for (std::size_t j = i + 1; j < marks->areas.size(); ++j)
      CHECK(std::hypot(marks->areas[i].x - marks->areas[j].x, marks->areas[i].z - marks->areas[j].z) >= marks->areas[i].range + marks->areas[j].range - 0.01f);
}

TEST_CASE("a charge carries the creature to its far end, and no wall lets it through", "[strikes][zone]") {
  Duel d("the_glass_marshal", {{4, 0}, {15, 1}, {15, 6}});
  const auto w = d.wind_up();
  REQUIRE(w.areas.size() == 1);
  CHECK(w.areas[0].range == d.strike.range);
  const float from = d.b().pos.x;
  d.run_out();
  CHECK(d.b().pos.x > from + d.strike.range - 2.0f);
  CHECK(d.struck(0) == 1);
  CHECK(d.struck(1) == 1);
  CHECK(d.struck(2) == 0);

  ZoneDef hall = test_zone();
  WallBox wall;
  wall.x = 12.0f;
  wall.hx = 0.5f;
  wall.hz = 40.0f;
  hall.walls.push_back(wall);
  Duel h("the_glass_marshal", {{4, 0}, {15, 0}}, hall);
  const auto short_run = h.wind_up();
  REQUIRE(short_run.areas.size() == 1);
  CHECK(short_run.areas[0].range < 12.0f);
  h.run_out();
  CHECK(h.b().pos.x < 12.0f);
  CHECK(h.struck(1) == 0);  // behind the wall
}

TEST_CASE("a strike is called off when the creature dies, is stopped, or gives up", "[strikes][zone]") {
  SECTION("killed") {
    Duel d("the_rattle_king", {{2, 0}});
    const auto w = d.wind_up();
    d.zone.set_target(d.heroes[0], d.boss, d.sink);
    d.zone.set_auto_attack(d.heroes[0], true, d.sink);
    for (int i = 0; i < 45 && d.zone.find_mob(d.boss) && d.b().alive(); ++i) {
      d.b().hp = 1;
      d.run(1);
    }
    REQUIRE((!d.zone.find_mob(d.boss) || !d.b().alive()));
    const auto end = d.sink.last<proto::AreaWarningEnd>(d.heroes[0]);
    REQUIRE(end);
    CHECK(end->strike_id == w.strike_id);
    CHECK_FALSE(end->landed);
    d.run(60);
    CHECK(d.struck(0) == 0);
  }
  SECTION("stunned") {
    Duel d("the_tunnel_queen", {{2, 0}});
    d.wind_up();
    d.b().stunned_until = d.t + 40;
    const auto end = d.run_out();
    REQUIRE(end);
    CHECK_FALSE(end->landed);
    CHECK(d.struck(0) == 0);
  }
  SECTION("rooted before it could charge") {
    Duel d("the_glass_marshal", {{6, 0}});
    AbilityDef root;
    root.id = root.name = root.stack_group = "test_root";
    root.spell = true;
    root.target = TargetType::Enemy;
    EffectDef hold;
    hold.type = EffectType::Root;
    hold.duration = 30.0f;
    root.effects.push_back(hold);
    d.wind_up();
    const float x = d.b().pos.x;
    d.zone.force_effect(d.boss, root, 60, d.sink);
    REQUIRE((control_bits(d.b().buffs) & kControlRoot) != 0);
    const auto end = d.run_out();
    REQUIRE(end);
    CHECK_FALSE(end->landed);
    CHECK(d.b().pos.x == x);
    CHECK(d.struck(0) == 0);
  }
  SECTION("its foe is gone") {
    Duel d("the_rattle_king", {{2, 0}});
    d.wind_up();
    d.b().threat.clear();
    d.hero(0).pos = {200, 0, 0};
    const auto end = d.run_out();
    REQUIRE(end);
    CHECK_FALSE(end->landed);
  }
}

TEST_CASE("no swing comes with a strike's warning, and two creatures never mark the same ground", "[strikes][zone]") {
  Duel d("the_rattle_king", {{2, 0}});
  const auto swings = [&] {
    const auto all = d.sink.all<proto::CombatEvent>(d.heroes[0]);
    return std::count_if(all.begin(), all.end(), [&](const auto& e) { return e.source_id == d.boss && e.ability.empty(); });
  };
  d.zone.set_target(d.heroes[0], d.boss, d.sink);
  d.zone.set_auto_attack(d.heroes[0], true, d.sink);  // (it ripostes, too)
  int wound = 0;
  for (int i = 0; i < 900; ++i) {
    d.b().hp = d.b().stats.max_hp;
    d.b().swing_ready_tick = d.t;  // always ready to swing
    const auto before = swings();
    d.run(1);
    if (d.b().windup.id == 0) continue;
    ++wound;
    CHECK(swings() == before);
  }
  CHECK(wound > 0);
  CHECK(swings() > 0);

  Duel two("the_rattle_king", {{2, 0}});
  const EntityId other = two.zone.spawn_mob(mob("the_rattle_king"), {4, 0, 0});
  two.zone.find_mob(other)->threat.add(two.heroes[0], 1000.0);
  int first = 0;
  int second = 0;
  for (int i = 0; i < 1200; ++i) {
    two.run(1);
    const bool a = two.b().windup.id != 0;
    const bool b = two.zone.find_mob(other)->windup.id != 0;
    CHECK_FALSE((a && b));
    first += a ? 1 : 0;
    second += b ? 1 : 0;
  }
  CHECK(first > 0);  // each has its turn
  CHECK(second > 0);
}

TEST_CASE("a line reaches its far corners, and spares who came into the zone too late for the warning", "[strikes][zone]") {
  const StrikeArea line{StrikeShape::Line, 0, 0, -kPi / 2.0f, 30, 7};
  CHECK(in_strike(line, 29.9f, 3));
  CHECK(strike_reach(line) >= std::hypot(29.9f, 3.0f));
  CHECK(strikes_may_touch(line, {StrikeShape::Circle, 33, 0, 0, 4, 0}));
  CHECK(strikes_may_touch({StrikeShape::Circle, 0, 0, 0, 1, 0}, {StrikeShape::Circle, 2, 0, 0, 1, 0}));  // one point in common
  CHECK_FALSE(strikes_may_touch(line, {StrikeShape::Circle, 40, 0, 0, 4, 0}));

  Duel d("the_rattle_king", {{2, 0}});
  const auto w = d.wind_up();
  d.heroes.push_back(d.zone.add_player(at(w.areas[0].x, w.areas[0].z, "Latecomer", 11)));
  d.run_out();
  CHECK(d.struck(0) == 1);
  CHECK(d.struck(1) == 0);

  // Nor does it hit one who does not see the creature, and so was never told.
  Duel far("the_rattle_king", {{2, 0}});
  far.wind_up();
  while (far.b().windup.land_tick != far.t + 1) far.run(1);
  far.zone.reset_interest(far.heroes[0]);
  far.run(1);
  CHECK(far.b().windup.id == 0);
  CHECK(far.struck(0) == 0);
}

TEST_CASE("who comes to see the creature mid-strike is told of it, with the time left", "[strikes][zone]") {
  Duel d("the_rattle_king", {{2, 0}});
  d.wind_up();
  d.run(20);
  const EntityId late = d.zone.add_player(at(0, 20, "Latecomer", 11));
  d.run(1);
  const auto w = d.sink.last<proto::AreaWarning>(late);
  REQUIRE(w);
  CHECK(w->strike_id == d.b().windup.id);
  CHECK(w->land_ms < w->warn_ms);
  CHECK(w->land_ms > 0);
}

// ------------------------------------------------------------------ Phase 61: fights in stages

TEST_CASE("every shipped boss fights in stages, and every dungeon has its strikes", "[strikes][stages][content]") {
  for (const auto& z : content().zones) {
    if (z.kind != "dungeon") continue;
    INFO(z.id);
    CHECK(std::any_of(z.spawns.begin(), z.spawns.end(), [](const MobSpawn& s) {
      const MobDef* m = content().find_mob(s.mob);
      return m && !m->named && strike_of(*m) != nullptr;
    }));
  }
  for (const auto& m : content().mobs) {
    INFO(m.id);
    if (m.named) CHECK(strike_of(m) != nullptr);
    std::vector<float> marks;
    for (const auto& s : m.specials)
      if (s.type == MobSpecialType::Stage) marks.push_back(s.below);
    // (Phase 65: a wandering giant is a crowd's fight, and has them too but for the smallest.)
    const auto& events = content().events.events;
    const bool giant = std::any_of(events.begin(), events.end(), [&](const EventDef& e) { return e.kind == EventKind::Giant && e.leader == m.id; });
    // (Phase 66: so does the keeper of a delve, for whoever comes.)
    const auto& places = content().delves.places;
    const bool keeper = std::any_of(places.begin(), places.end(), [&](const DelvePlace& p) { 
      return std::find(p.keepers.begin(), p.keepers.end(), m.id) != p.keepers.end() || std::find(p.elders.begin(), p.elders.end(), m.id) != p.elders.end();
    });
    if (!m.boss && !giant && !keeper) {
      CHECK(marks.empty());
      continue;
    }
    // (Phase 85: of two that fall together, the other is what the fight is about.)
    const bool bound = std::any_of(m.specials.begin(), m.specials.end(), [](const MobSpecial& s) { return s.type == MobSpecialType::Bond; });
    CHECK((giant || bound || !marks.empty()));
    // Each brings something: some special begins with it, and nothing begins or ends but with a stage.
    for (const float b : marks) CHECK(std::any_of(m.specials.begin(), m.specials.end(), [&](const MobSpecial& s) { return s.type != MobSpecialType::Stage && s.from == b; }));
    for (const auto& s : m.specials) {
      if (s.from != 1.0f) CHECK(std::find(marks.begin(), marks.end(), s.from) != marks.end());
      if (s.until != 0.0f) CHECK(std::find(marks.begin(), marks.end(), s.until) != marks.end());
    }
  }
}

TEST_CASE("a boss's next stage is announced, brings its new strike, and does not go back while the fight lasts", "[strikes][stages][zone]") {
  Duel d("mirefang", {{3, 0}});
  const auto stage = [&] { return d.sink.last<proto::FightStage>(d.heroes[0]); };
  REQUIRE(stage());  // told on seeing it
  CHECK(stage()->entity_id == d.boss);
  CHECK(stage()->stage == 1);
  REQUIRE(stage()->marks.size() == 1);
  CHECK(stage()->marks[0].at_pct == 50);
  CHECK(stage()->marks[0].name == "Maddened by Pain");
  const auto health = [&](int pct) { d.b().hp = d.b().stats.max_hp * pct / 100; };
  const auto tails = [&] {
    int n = 0;
    std::set<std::uint32_t> seen;
    for (const auto& w : d.sink.all<proto::AreaWarning>(d.heroes[0]))
      if (w.ability == "Thrashing Tail" && seen.insert(w.strike_id).second) ++n;
    return n;
  };
  for (int i = 0; i < 1200; ++i) {  // a minute of the first stage: only the first stage's strike
    health(80);
    d.run(1);
  }
  CHECK(tails() == 0);
  CHECK(d.sink.all<proto::FightStage>(d.heroes[0]).size() == 1);
  health(49);
  d.run(2);
  CHECK(stage()->stage == 2);
  CHECK(d.b().stage == 2);
  CHECK(d.sink.chat_count(d.heroes[0], "thrashes until the hollow shakes") == 1);
  CHECK(tails() == 0);  // not at once
  // A blow healed again before the creature next thinks has been struck all the same.
  d.b().hurt_to = d.b().stats.max_hp * 40 / 100;
  health(90);
  d.run(1);
  CHECK(d.b().lowest < 0.41f);
  for (int i = 0; i < 1200; ++i) {
    health(90);  // healed back up: it is no calmer for that
    d.run(1);
  }
  CHECK(tails() >= 2);
  CHECK(d.b().stage == 2);
  CHECK(d.sink.all<proto::FightStage>(d.heroes[0]).size() == 2);
  // Who comes to see it now is told where the fight stands.
  const EntityId late = d.zone.add_player(at(0, 6, "Late", 17));
  d.run(2);
  REQUIRE(d.sink.last<proto::FightStage>(late));
  CHECK(d.sink.last<proto::FightStage>(late)->stage == 2);
  d.zone.remove_player(late, d.sink);
  // It gives up: from the beginning again.
  d.hero(0).pos = {450, 0, 450};
  for (int i = 0; i < 2000 && d.b().state != AiState::Leash; ++i) d.run(1);
  REQUIRE(d.b().state == AiState::Leash);
  d.run(2);
  CHECK(d.b().stage == 1);
  CHECK(d.b().lowest == 1.0f);
  d.b().hurt_to = 1;  // a spell still on it burns it all but dead on its way
  for (int i = 0; i < 4000 && d.b().state == AiState::Leash; ++i) d.run(1);
  REQUIRE(d.b().state != AiState::Leash);
  CHECK(d.b().hurt_to > d.b().stats.max_hp);
  d.hero(0).pos = d.b().pos;  // (come back to see it)
  d.run(2);
  CHECK(stage()->stage == 1);
}

TEST_CASE("one blow through two stages ends up in the last, and what ends with a stage ends", "[strikes][stages][zone]") {
  Duel d("high_priest_vaurn", {{3, 0}});
  d.run(20);
  d.b().hp = d.b().stats.max_hp / 5;
  d.run(2);
  CHECK(d.b().stage == 3);
  const auto st = d.sink.last<proto::FightStage>(d.heroes[0]);
  REQUIRE(st);
  CHECK(st->stage == 3);
  CHECK(st->marks.size() == 2);
  CHECK(d.sink.chat_count(d.heroes[0], "lend me all of it") == 1);
  CHECK(d.sink.chat_count(d.heroes[0], "mask of flesh") == 0);
  d.run(100);  // (one begun before may still land)
  d.sink.clear();
  std::set<std::size_t> arms;
  for (int i = 0; i < 1600; ++i) {
    d.b().hp = d.b().stats.max_hp / 5;
    d.run(1);
  }
  for (const auto& w : d.sink.all<proto::AreaWarning>(d.heroes[0]))
    if (w.ability == "Deathless Judgement") arms.insert(w.areas.size());
  CHECK(arms == std::set<std::size_t>{6});  // the cross of four is over
}

TEST_CASE("a creature with several strikes leaves a moment between one and the next", "[strikes][stages][zone]") {
  Duel d("the_emberwyrm", {{6, 0}});
  std::uint32_t landed = 0;
  std::uint32_t last = 0;  // the strike it wound up last
  int pairs = 0;
  for (int i = 0; i < 4000; ++i) {
    d.b().hp = d.b().stats.max_hp / 4;
    const std::uint32_t before = d.b().windup.id;
    d.run(1);
    const std::uint32_t now = d.b().windup.id;
    if (before != 0 && now != before) landed = d.t;  // (even if another took its place at once)
    if (now != 0 && std::exchange(last, now) != now && landed != 0) {
      ++pairs;
      CHECK(d.t - landed >= d.zone.ticks(1.9f));
    }
  }
  CHECK(pairs >= 8);
}

TEST_CASE("what a creature's blows do in its next stage waits a moment too", "[strikes][stages][zone]") {
  MobDef m = mob("the_rattle_king");
  m.attack_delay = 0.5f;
  m.damage_mult = 0.01f;
  MobSpecial stage;
  stage.type = MobSpecialType::Stage;
  stage.name = "Test";
  stage.below = 0.5f;
  MobSpecial proc;
  proc.type = MobSpecialType::Proc;
  proc.effect = "plague_8";
  proc.chance = 1.0f;
  proc.message = "always";
  MobSpecial late = proc;
  late.from = 0.5f;
  late.message = "only later";
  m.specials = {stage, proc, late};
  Zone zone(test_zone(), content(), kDt, 61);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId hero = zone.add_player(at(2, 0, "Hero", 11));
  const EntityId id = zone.spawn_mob(m, {0, 0, 0});
  const auto run = [&](int n) {
    for (int i = 0; i < n; ++i) {
      zone.find(hero)->hp = zone.find(hero)->stats.max_hp;
      zone.tick(++t, sink);
    }
  };
  run(1);
  zone.find_mob(id)->threat.add(hero, 1000.0);
  run(200);
  CHECK(sink.chat_count(hero, "always") > 0);
  CHECK(sink.chat_count(hero, "only later") == 0);
  zone.find_mob(id)->hp = zone.find_mob(id)->stats.max_hp / 4;
  sink.clear();
  run(55);
  CHECK(sink.chat_count(hero, "always") > 0);  // (this one was there before)
  CHECK(sink.chat_count(hero, "only later") == 0);
  run(200);
  CHECK(sink.chat_count(hero, "only later") > 0);
}

TEST_CASE("a shield that burns a creature into its next stage counts before what its blow does", "[strikes][stages][zone]") {
  // Whoever's shield it is: the one its blow is for, or another its sweep reaches first.
  const bool sweep = GENERATE(false, true);
  MobDef m = mob("the_rattle_king");
  m.attack_delay = 0.5f;
  m.damage_mult = 0.01f;
  MobSpecial proc;
  proc.type = MobSpecialType::Proc;
  proc.effect = "plague_8";
  proc.chance = 1.0f;
  proc.message = "only before";
  proc.until = 0.5f;
  MobSpecial rampage;
  rampage.type = MobSpecialType::Rampage;
  rampage.chance = 1.0f;
  if (sweep) m.specials = {rampage, proc};
  else m.specials = {proc};
  Zone zone(test_zone(), content(), kDt, 62);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId hero = zone.add_player(at(2, 0, "Hero", 11));
  const EntityId other = zone.add_player(at(2, sweep ? 1.0f : 200.0f, "Other", 11));
  const EntityId id = zone.spawn_mob(m, {0, 0, 0});
  AbilityDef thorns;
  thorns.id = thorns.name = thorns.stack_group = "test_thorns";
  EffectDef e;
  e.type = EffectType::Buff;
  e.stat = BuffStat::DamageShield;
  e.duration = 600;
  thorns.effects.push_back(e);
  zone.tick(++t, sink);
  MobEntity& b = *zone.find_mob(id);
  const int half = b.stats.max_hp / 2;
  thorns.effects[0].value = static_cast<float>(half);  // the first blow that lands costs it more than half
  zone.force_effect(sweep ? other : hero, thorns, 11, sink, hero);
  b.hp = b.stats.max_hp - 1;
  b.threat.add(hero, 1000.0);
  if (sweep) b.threat.add(other, 10.0);
  int said = 0;  // before the blow that did it (a sweep that misses burns nothing, and the first stage goes on)
  for (int i = 0; i < 400 && b.hp > half; ++i) {
    said = sink.chat_count(hero, "only before");
    zone.tick(++t, sink);
  }
  REQUIRE(b.hp <= half);
  CHECK(b.lowest <= 0.5f);
  CHECK(sink.chat_count(hero, "only before") == said);
  if (!sweep) CHECK(said == 0);
}
