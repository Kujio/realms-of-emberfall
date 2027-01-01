// Phase 79: the lessons of each class: who teaches them, that they are open to those they are for, that a trainer talks of
// them before opening the scrolls, and each feat they ask for: what brings it off, and what does not.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <functional>
#include <tuple>

#include "zone_support.hpp"

using namespace zt;

namespace {

const QuestDef& quest(std::string_view id) {
  const QuestDef* q = content().find_quest(id);
  if (!q) throw std::runtime_error("no quest " + std::string(id));
  return *q;
}

MobDef foe(int level, float aggro = 0.0f, float hp_mult = 50.0f, float dmg = 0.01f) {
  MobDef m = mob("road_brigand");
  m.id = "test_foe";
  m.name = "a foe";
  m.level = level;
  m.hp_mult = hp_mult;
  m.damage_mult = dmg;
  m.aggro_radius = aggro;
  m.assist = false;
  m.flee_hp_pct = 0;
  m.wander_radius = 0;
  m.loot = "";
  m.resists = {0, 0, 0, 0, 0, 0};
  m.specials.clear();
  return m;
}

// A player on an empty field who is asked for one feat.
struct Field {
  Zone zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId me = 0;
  std::string asked;  // the lesson
  int at_step = 0;

  Field(const char* cls, int level, std::vector<std::string> gems, std::string_view feat, bool friendly = false, const Content& c = content(), bool armed = false,
        const char* who = "hale_brannock")
      : zone(test_zone(), c, kDt, 79) {
    auto init = with_spells(as_class(at(0, 0, "Pupil", level), cls), std::move(gems));
    if (armed) init = geared(std::move(init));
    if (friendly) init.companions = companions_to_json({{who, 7200.0f, 0.0f, 1.0f, CompanionMode::Follow}});
    me = zone.add_player(init);
    run(25);
    ask(feat);
  }
  void ask(std::string_view feat) {
    for (const auto& q : content().quests)
      for (std::size_t i = 0; i < q.steps.size(); ++i)
        if (q.steps[i].act == act::kFeat && q.steps[i].what == feat) {
          asked = q.id;
          at_step = static_cast<int>(i);
        }
    REQUIRE_FALSE(asked.empty());
    p().quests = QuestBook::from_json(R"({"active":[{"id":")" + asked + R"(","step":)" + std::to_string(at_step) + "}]}");
    p().journal_dirty = true;
    run(2);
    REQUIRE(p().feats);
  }
  PlayerEntity& p() { return *zone.find(me); }
  MobEntity& m(EntityId id) { return *zone.find_mob(id); }
  bool done() {
    const ActiveQuest* a = p().quests.find(asked);
    return a && (a->step > at_step || a->count > 0);
  }
  void run(int n) {
    for (int i = 0; i < n; ++i) zone.tick(++t, sink);
  }
  bool until(int most, const std::function<bool()>& so) {
    for (int i = 0; i < most && !so(); ++i) zone.tick(++t, sink);
    return so();
  }
  EntityId spawn(const MobDef& d, float x, float z) {
    const EntityId id = zone.spawn_mob(d, {x, 0, z});
    run(3);
    return id;
  }
  void ready(const std::string& ability) {
    until(20 * 90, [&] {
      if (p().cast.casting() || zone.now() < p().gcd_until) return false;
      return std::none_of(p().cooldowns.begin(), p().cooldowns.end(), [&](const auto& c) { return c.first == ability && zone.now() < c.second; });
    });
  }
  void cast(int gem, EntityId target) {
    p().mana = p().stats.max_mana;
    ready(p().gems[static_cast<std::size_t>(gem)]);
    zone.cast_spell(me, gem, target, sink);
    until(20 * 30, [&] { return !p().cast.casting(); });
  }
  void use(const std::string& ability, EntityId target) {
    ready(ability);
    p().endurance = p().stats.max_endurance;
    zone.use_ability(me, ability, target, sink);
  }
  EntityId companion() {
    REQUIRE_FALSE(p().companions.empty());
    REQUIRE(zone.find_mob(p().companions.front().entity));
    return p().companions.front().entity;
  }
  // Brings it down by my own hand (a spell or my fists, whatever `blow` is).
  void finish(EntityId id, const std::function<void()>& blow) {
    for (int i = 0; i < 40 && zone.find_mob(id) && m(id).alive(); ++i) {
      m(id).hp = 1;
      blow();
      run(2);
    }
    REQUIRE((!zone.find_mob(id) || !m(id).alive()));
  }
};

bool has_buff_of(const MobEntity& m, std::string_view id) {
  return std::any_of(m.buffs.begin(), m.buffs.end(), [&](const ActiveBuff& b) { return b.ability_id == id; });
}

struct City {
  Zone zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId me = 0;
  City(const std::string& city, const std::string& npc, ZonePlayerInit init) : zone(*content().find_zone(city), content(), kDt, 7) {
    const EntityId who = this->npc(npc);
    zone.for_each_npc([&](const NpcEntity& e) {
      if (e.id == who) init.pos = {e.pos.x + 1.5f, 0, e.pos.z};
    });
    zone.set_wall_clock(1767182400);  // (what is on offer goes by the day)
    me = zone.add_player(init);
    zone.send_initial_state(me, sink);
    run(25);
  }
  void run(int n) {
    for (int i = 0; i < n; ++i) zone.tick(++t, sink);
  }
  EntityId npc(const std::string& id) {
    EntityId out = 0;
    zone.for_each_npc([&](const NpcEntity& e) {
      if (e.def->id == id) out = e.id;
    });
    REQUIRE(out != 0);
    return out;
  }
  bool offers(const std::string& key) {
    const auto d = sink.last<proto::NpcDialog>(me);
    return d && std::any_of(d->options.begin(), d->options.end(), [&](const auto& o) { return o.key == key; });
  }
};

}  // namespace

TEST_CASE("lessons: three for every class and three times two more for later, taught wherever the class begins", "[lessons][content]") {
  for (const auto& cl : content().classes) {
    INFO(cl.id);
    std::vector<const QuestDef*> mine;
    for (const auto& q : content().quests)
      if (q.lesson() && q.classes.front() == cl.id) mine.push_back(&q);
    REQUIRE(mine.size() == 9);
    CHECK(mine.front()->min_level <= 4);
    CHECK(mine[1]->prereqs == std::vector<std::string>{mine[0]->id});
    CHECK(mine[2]->prereqs == std::vector<std::string>{mine[1]->id});
    for (const auto& race : content().races) {
      if (std::find(race.allowed_classes.begin(), race.allowed_classes.end(), cl.id) == race.allowed_classes.end()) continue;
      for (const auto& city_id : race.cities) {
        INFO(race.id << " in " << city_id);
        const CityDef* city = content().find_city(city_id);
        REQUIRE(city);
        CHECK(std::any_of(mine[0]->teachers.begin(), mine[0]->teachers.end(), [&](const std::string& t) { return content().find_npc(t)->zone == city->zone; }));
      }
    }
  }
}

TEST_CASE("lessons: a trainer speaks of them first, sells scrolls as before, and any teacher will hear the end of one", "[lessons][zone]") {
  City c("emberhold", "emberhold_archmage_torvan", as_class(at(0, 0, "Pupil", 3), "wizard"));
  const EntityId torvan = c.npc("emberhold_archmage_torvan");
  const auto guide = c.sink.last<proto::QuestGuide>(c.me);
  REQUIRE(guide);
  CHECK(std::any_of(guide->marks.begin(), guide->marks.end(), [&](const auto& m) { return m.npc_id == torvan; }));
  c.zone.trainer_open(c.me, torvan, c.sink);
  CHECK(c.sink.all<proto::TrainerWindow>(c.me).empty());
  REQUIRE(c.offers("offer:lesson_wizard_distance"));
  REQUIRE(c.offers("train"));
  c.zone.npc_choose(c.me, torvan, "train", c.sink);
  REQUIRE(c.sink.last<proto::TrainerWindow>(c.me));
  CHECK_FALSE(c.sink.last<proto::TrainerWindow>(c.me)->entries.empty());

  c.zone.npc_choose(c.me, torvan, "accept:lesson_wizard_distance", c.sink);
  REQUIRE(c.zone.find(c.me)->quests.find("lesson_wizard_distance"));
  c.run(25);
  const auto way = c.sink.last<proto::QuestGuide>(c.me);  // its scroll is to be had right here
  CHECK(std::any_of(way->goals.begin(), way->goals.end(), [&](const auto& g) { return g.quest_id == "lesson_wizard_distance" && g.npc_id == torvan; }));
  // As far off as they may be spoken to, their answers are heard too.
  c.sink.clear();
  c.zone.for_each_npc([&](const NpcEntity& e) {
    if (e.id == torvan) c.zone.find(c.me)->pos = {e.pos.x + 13.0f, 0, e.pos.z};
  });
  c.zone.npc_choose(c.me, torvan, "train", c.sink);
  CHECK(c.sink.last<proto::TrainerWindow>(c.me));
  // Learned, and the step is done.
  PlayerEntity& p = *c.zone.find(c.me);
  ItemStackState scroll{"scroll_attune_the_weave", 1, 0};
  give_item(p.inv, content(), scroll);
  c.zone.scribe_spell(c.me, slot_of(p, "scroll_attune_the_weave"), c.sink);
  CHECK(p.quests.find("lesson_wizard_distance")->step == 1);

  // Finished, in another city, with another teacher.
  auto init = as_class(at(0, 0, "Traveller", 3), "wizard");
  init.quests = R"({"active":[{"id":"lesson_wizard_distance","step":)" + std::to_string(quest("lesson_wizard_distance").steps.size()) + "}]}";
  City far("cragmouth", "cragmouth_archmage_torvan", init);
  const EntityId kezzik = far.npc("cragmouth_archmage_torvan");
  CHECK(far.sink.last<proto::QuestJournal>(far.me)->quests.front().turn_in == "Runemaster Kezzik");
  far.zone.trainer_open(far.me, kezzik, far.sink);
  REQUIRE(far.offers("complete:lesson_wizard_distance"));
  far.zone.npc_choose(far.me, kezzik, "complete:lesson_wizard_distance", far.sink);
  CHECK(far.zone.find(far.me)->quests.is_done("lesson_wizard_distance"));
  CHECK(count_of(*far.zone.find(far.me), "cloth_t1_hands") == 1);

  // With nothing to teach them now, straight to the scrolls; and nothing for another class, whatever they ask.
  far.sink.clear();
  far.zone.trainer_open(far.me, kezzik, far.sink);
  CHECK(far.sink.last<proto::TrainerWindow>(far.me));
  City wrong("emberhold", "emberhold_archmage_torvan", as_class(at(0, 0, "Stranger", 3), "cleric"));
  wrong.zone.npc_choose(wrong.me, wrong.npc("emberhold_archmage_torvan"), "train", wrong.sink);
  wrong.zone.npc_choose(wrong.me, wrong.npc("emberhold_archmage_torvan"), "accept:lesson_wizard_distance", wrong.sink);
  CHECK_FALSE(wrong.sink.last<proto::TrainerWindow>(wrong.me));
  CHECK(wrong.zone.find(wrong.me)->quests.active().empty());
}

TEST_CASE("lessons: those without scrolls have teachers too, and a new level tells of what it opens", "[lessons][zone]") {
  City c("emberhold", "teach_warrior_emberhold", at(0, 0, "Pupil", 2));
  c.zone.grant_xp(c.me, total_xp_for_level(3, content().rules.xp) - c.zone.find(c.me)->xp, c.sink);
  CHECK(c.zone.find(c.me)->level == 3);
  CHECK(c.sink.chat_count(c.me, "Weaponmaster Joss Harrow in Emberhold has a lesson for you: Look at Me.") == 1);
  const EntityId joss = c.npc("teach_warrior_emberhold");
  c.zone.npc_talk(c.me, joss, c.sink);
  CHECK(c.offers("offer:lesson_warrior_eyes"));
  CHECK_FALSE(c.offers("train"));
  c.zone.npc_choose(c.me, joss, "accept:lesson_warrior_eyes", c.sink);
  // Only the ability it names counts, and it may be used on straw.
  const EntityId straw = [&] {
    EntityId id = 0;
    c.zone.for_each_mob([&](const MobEntity& m) {
      if (m.def->practice && id == 0) id = m.id;
    });
    return id;
  }();
  c.zone.find(c.me)->pos = {c.zone.find_mob(straw)->pos.x + 1.5f, 0, c.zone.find_mob(straw)->pos.z};
  c.zone.find(c.me)->yaw = 1.5708f;
  c.run(3);
  c.zone.use_ability(c.me, "rising_kick", straw, c.sink);
  CHECK(c.zone.find(c.me)->quests.find("lesson_warrior_eyes")->count == 0);
  c.run(60);
  c.zone.use_ability(c.me, "iron_challenge", straw, c.sink);
  CHECK(c.zone.find(c.me)->quests.find("lesson_warrior_eyes")->count == 1);
}

TEST_CASE("feats: a creature drawn off a companion, and one shaken off onto them", "[lessons][feats]") {
  Field f("warrior", 10, {}, feat::kGuard, true);
  const EntityId m = f.spawn(foe(10), 0, -3);
  for (int i = 0; i < 30 && f.m(m).threat.top() != f.me; ++i) f.use("iron_challenge", m);
  CHECK_FALSE(f.done());  // it was after nobody else
  const EntityId friendly = f.companion();
  for (int i = 0; i < 30 && !f.done(); ++i) {
    f.m(m).threat.add(friendly, f.m(m).threat.threat_of(f.me) + 500.0);
    f.use("iron_challenge", m);
  }
  CHECK(f.done());

  Field r("rogue", 10, {}, feat::kShed, true);
  const EntityId o = r.spawn(foe(10), 0, -3);
  r.m(o).threat.add(r.me, 100.0);
  r.use("evade", o);
  CHECK_FALSE(r.done());  // nobody else for it to turn to
  r.m(o).threat.add(r.companion(), 60.0);
  r.m(o).threat.add(r.me, 100.0 - r.m(o).threat.threat_of(r.me));
  r.ready("evade");
  r.m(o).threat.clear();
  r.m(o).threat.add(r.me, 100.0);
  r.m(o).threat.add(r.companion(), 60.0);
  r.use("evade", o);
  CHECK(r.done());
}

TEST_CASE("feats: two at once, and none that are beneath them", "[lessons][feats]") {
  Field f("warrior", 10, {}, feat::kHoldTwo);
  const EntityId a = f.spawn(foe(10), 0, -3);
  const EntityId grey = f.spawn(foe(1), 3, 0);
  f.m(a).threat.add(f.me, 50.0);
  f.m(grey).threat.add(f.me, 50.0);
  f.run(30);
  CHECK_FALSE(f.done());
  f.m(f.spawn(foe(10), -3, 0)).threat.add(f.me, 50.0);
  f.run(30);
  CHECK(f.done());
}

TEST_CASE("feats: a fight begun from afar", "[lessons][feats]") {
  Field f("wizard", 6, {"ember_dart"}, feat::kPull);
  f.cast(0, f.spawn(foe(6), 0, -6));
  CHECK_FALSE(f.done());
  const EntityId far = f.spawn(foe(6), 0, -25);
  f.m(far).threat.add(f.me, 1.0);
  f.cast(0, far);
  CHECK_FALSE(f.done());  // it was at it already
  f.cast(0, f.spawn(foe(6), 10, -25));
  CHECK(f.done());

  Field r("ranger", 10, {}, feat::kPull, false, content(), true);  // with the bow alone
  const EntityId m = r.spawn(foe(10), 0, -20);
  r.zone.set_target(r.me, m, r.sink);
  r.zone.set_auto_attack(r.me, true, r.sink, true);
  CHECK(r.until(20 * 10, [&] { return r.done(); }));
}

TEST_CASE("feats: slain while held, unhurt, or with bare hands", "[lessons][feats]") {
  Field f("wizard", 8, {"binding_frost", "ember_dart"}, feat::kCaught);
  EntityId m = f.spawn(foe(8), 0, -20);
  f.finish(m, [&] { f.cast(1, m); });
  CHECK_FALSE(f.done());
  m = f.spawn(foe(8), 0, -20);
  for (int i = 0; i < 20 && !has_buff_of(f.m(m), "binding_frost"); ++i) f.cast(0, m);
  f.finish(m, [&] {
    if (!has_buff_of(f.m(m), "binding_frost")) f.cast(0, m);
    f.cast(1, m);
  });
  CHECK(f.done());

  Content brittle = content();  // the blow that kills it breaks no root
  brittle.rules.spells.root_break_chance = 1.0f;
  Field k("wizard", 8, {"binding_frost", "ember_dart"}, feat::kCaught, false, brittle);
  m = k.spawn(foe(8), 0, -20);
  k.finish(m, [&] {
    for (int i = 0; i < 20 && !has_buff_of(k.m(m), "binding_frost"); ++i) k.cast(0, m);
    k.m(m).hp = 1;
    k.cast(1, m);
  });
  CHECK(k.done());

  Field u("wizard", 9, {"ember_dart"}, feat::kUntouched);
  m = u.spawn(foe(9), 0, -20);
  u.zone.find_mob(m)->note(u.p().char_id, MobEntity::kHurtThem);
  u.finish(m, [&] { u.cast(0, m); });
  CHECK_FALSE(u.done());
  m = u.spawn(foe(9), 0, -29);
  u.finish(m, [&] { u.cast(0, m); });
  CHECK(u.done());

  // What hurts them is remembered, until it has gone home and forgotten.
  Field h("monk", 9, {}, feat::kUntouched);
  m = h.spawn(foe(12, 0.0f, 50.0f, 0.2f), 0, -2);
  h.m(m).threat.add(h.me, 100.0);
  CHECK(h.until(20 * 60, [&] { return h.m(m).noted(h.p().char_id, MobEntity::kHurtThem); }));

  Field b("monk", 9, {}, feat::kBareWin);
  CHECK(b.p().inv.equip[static_cast<std::size_t>(EquipSlot::Primary)].empty());
  m = b.spawn(foe(9), 0, -2);
  b.finish(m, [&] { b.use("crane_strike", m); });
  CHECK(b.done());
}

TEST_CASE("feats: a servant takes the blows", "[lessons][feats]") {
  Field f("magician", 9, {"call_ember_servant", "flame_bolt"}, feat::kPetWin);
  EntityId m = f.spawn(foe(9), 0, -20);
  f.finish(m, [&] { f.cast(1, m); });
  CHECK_FALSE(f.done());  // alone
  f.cast(0, 0);
  REQUIRE(f.p().pet != 0);
  m = f.spawn(foe(9), 0, -20);
  f.zone.set_target(f.me, m, f.sink);
  f.zone.pet_command(f.me, PetOrder::Attack, m, f.sink);
  REQUIRE(f.until(20 * 60, [&] { return f.m(m).noted(f.p().char_id, MobEntity::kPetAtIt); }));
  f.finish(m, [&] { f.cast(1, m); });
  CHECK(f.done());
}

TEST_CASE("feats: healing and blessing somebody else, not oneself", "[lessons][feats]") {
  Field f("cleric", 9, {"mending_light", "blessed_ward"}, feat::kMend, true);
  f.p().hp = 1;
  f.cast(0, f.me);
  CHECK_FALSE(f.done());
  f.cast(0, f.companion());
  CHECK_FALSE(f.done());  // not hurt
  f.m(f.companion()).hp = 1;
  f.cast(0, f.companion());
  CHECK(f.done());
  f.ask(feat::kWardOther);
  f.cast(1, f.me);
  CHECK_FALSE(f.done());
  f.cast(1, f.companion());
  CHECK(f.done());
}

TEST_CASE("feats: two ills on one creature, and not one on each of two", "[lessons][feats]") {
  Field f("necromancer", 8, {"creeping_blight", "venom_mist"}, feat::kTwoIlls);
  const EntityId a = f.spawn(foe(8), 0, -20);
  const EntityId b = f.spawn(foe(8), 6, -20);
  for (int i = 0; i < 20 && !has_buff_of(f.m(a), "creeping_blight"); ++i) f.cast(0, a);
  for (int i = 0; i < 20 && !has_buff_of(f.m(b), "venom_mist"); ++i) f.cast(1, b);
  CHECK_FALSE(f.done());
  for (int i = 0; i < 20 && !f.done(); ++i) f.cast(has_buff_of(f.m(a), "creeping_blight") ? 1 : 0, a);
  CHECK(f.done());
}

TEST_CASE("feats: two songs at once, then three", "[lessons][feats]") {
  Field f("bard", 8, {"hymn_of_mending", "anthem_of_swiftblades", "ballad_of_the_road"}, feat::kTwist);
  f.cast(0, 0);
  f.run(20 * 10);
  CHECK_FALSE(f.done());  // the one song, over and over
  f.cast(1, 0);
  CHECK(f.done());
  Field g("bard", 8, {"hymn_of_mending", "anthem_of_swiftblades", "ballad_of_the_road"}, feat::kThreeSongs);
  g.cast(0, 0);
  g.cast(1, 0);
  CHECK_FALSE(g.done());
  g.cast(2, 0);
  CHECK(g.done());
  // The song that ends the step before counts at once, and so does one sung over again.
  Field h("bard", 8, {"hymn_of_mending", "anthem_of_swiftblades", "ballad_of_the_road"}, feat::kThreeSongs);
  h.p().quests = QuestBook::from_json(R"({"active":[{"id":"lesson_bard_road","step":1}]})");
  h.p().journal_dirty = true;
  h.run(2);
  REQUIRE_FALSE(h.p().feats);
  h.cast(0, 0);
  h.cast(1, 0);
  h.cast(2, 0);
  CHECK(h.p().quests.ready(quest("lesson_bard_road")));
  // All three going already when it is asked for: one of them renewed will do.
  h.ask(feat::kThreeSongs);
  CHECK_FALSE(h.done());
  h.cast(0, 0);
  CHECK(h.done());
}

TEST_CASE("feats: a sleep left alone, and a fight won beside a sleeper", "[lessons][feats]") {
  Field f("enchanter", 10, {"soothing_trance", "mind_spike", "mind_lull"}, feat::kSlept);
  EntityId m = f.spawn(foe(10), 0, -20);
  const auto asleep = [&](EntityId id) { return (control_bits(f.m(id).buffs) & kControlMez) != 0; };
  for (int i = 0; i < 20 && !asleep(m); ++i) f.cast(0, m);
  REQUIRE(asleep(m));
  for (int i = 0; i < 20 && asleep(m); ++i) f.cast(1, m);  // woken
  f.run(20 * 30);
  CHECK_FALSE(f.done());
  m = f.spawn(foe(10), 5, -20);
  for (int i = 0; i < 20 && !asleep(m); ++i) f.cast(0, m);
  CHECK(f.until(20 * 40, [&] { return f.done(); }));

  f.ask(feat::kAsleepWin);
  const EntityId other = f.spawn(foe(10), -5, -20);
  f.finish(other, [&] { f.cast(1, other); });
  CHECK_FALSE(f.done());
  const EntityId third = f.spawn(foe(10), -5, -20);
  for (int i = 0; i < 20 && !asleep(m); ++i) f.cast(2, m);
  f.finish(third, [&] {
    if (!asleep(m)) f.cast(2, m);
    f.cast(1, third);
  });
  CHECK(f.done());
}

TEST_CASE("feats: beside a creature unseen, and playing dead before one that believes it", "[lessons][feats]") {
  Field f("rogue", 10, {}, feat::kUnseen);
  f.spawn(foe(10), 0, -4);  // (it minds nobody)
  for (int i = 0; i < 40 && !f.p().hidden; ++i) f.use("melt_away", 0);
  REQUIRE(f.p().hidden);
  f.run(30);
  CHECK_FALSE(f.done());
  MobDef guard = foe(55, 15.0f);  // (nor would the watch of a city that thinks well of them attack)
  guard.faction = "emberhold_watch";
  f.spawn(guard, -4, 0);
  f.run(30);
  CHECK_FALSE(f.done());
  f.spawn(foe(10, 15.0f), 4, 0);
  CHECK(f.until(20 * 5, [&] { return f.done(); }));

  Field d("monk", 20, {}, feat::kFeigned);
  for (int i = 0; i < 40 && !d.p().feigned; ++i) d.use("still_as_death", 0);
  REQUIRE(d.p().feigned);
  CHECK_FALSE(d.done());  // there was nobody to fool
  const EntityId m = d.spawn(foe(20), 0, -3);
  for (int i = 0; i < 40 && !d.done(); ++i) {
    d.ready("still_as_death");
    d.m(m).threat.add(d.me, 50.0);
    d.use("still_as_death", 0);
  }
  CHECK(d.done());
}

// ---------------------------------------------------------------- Phase 80: in company

TEST_CASE("feats: a kill side by side takes two", "[lessons][feats][company]") {
  Field f("wizard", 10, {"ember_dart"}, feat::kTogether, true);
  EntityId m = f.spawn(foe(10), 0, -8);
  for (int i = 0; i < 20 && !f.m(m).noted(f.p().char_id, MobEntity::kStruckIt); ++i) f.cast(0, m);
  REQUIRE(f.until(20 * 60, [&] { return f.m(m).noted(f.p().char_id, MobEntity::kMateAtIt); }));  // the hired one joins in by themselves
  CHECK_FALSE(f.done());
  CHECK(f.until(20 * 60, [&] {
    if (f.zone.find_mob(m) && f.m(m).alive()) f.m(m).hp = 1;
    return f.done();
  }));
  Field alone("wizard", 10, {"ember_dart"}, feat::kTogether);
  m = alone.spawn(foe(10), 0, -20);
  alone.m(m).note(alone.p().char_id, MobEntity::kPetAtIt);  // (a servant of one's own is no company)
  alone.finish(m, [&] { alone.cast(0, m); });
  CHECK_FALSE(alone.done());
}

TEST_CASE("feats: who was hurt says who stood in front", "[lessons][feats][company]") {
  using Who = MobEntity::Fought;
  struct Row {
    std::string_view feat;
    std::vector<Who> notes;
    bool counts;
  };
  const Row rows[] = {
      {feat::kFront, {MobEntity::kMateAtIt, MobEntity::kHurtThem}, true},
      {feat::kFront, {MobEntity::kMateAtIt, MobEntity::kHurtThem, MobEntity::kMateHurt}, false},
      {feat::kFront, {MobEntity::kMateAtIt}, false},
      {feat::kFront, {MobEntity::kMateMended, MobEntity::kHurtThem}, true},  // a healer who never struck
      {feat::kTogether, {MobEntity::kMateMended, MobEntity::kHurtThem}, false},
      {feat::kFront, {MobEntity::kHurtThem}, false},  // alone
      {feat::kBehind, {MobEntity::kMateAtIt, MobEntity::kMateHurt}, true},
      {feat::kBehind, {MobEntity::kMateAtIt, MobEntity::kMateHurt, MobEntity::kHurtThem}, false},
      {feat::kBehind, {MobEntity::kMateAtIt}, false},
      {feat::kKeptUp, {MobEntity::kMateHurt, MobEntity::kMendedAgainstIt}, true},
      {feat::kKeptUp, {MobEntity::kMendedAgainstIt}, false},
      {feat::kKeptUp, {MobEntity::kMateHurt}, false},
  };
  for (const Row& row : rows) {
    Field f("wizard", 10, {"ember_dart"}, row.feat);
    const EntityId m = f.spawn(foe(10), 0, -20);
    f.m(m).stunned_until = f.zone.now() + 100000;  // (it hurts nobody but as the notes say)
    for (const Who w : row.notes) f.m(m).note(f.p().char_id, w);
    f.finish(m, [&] { f.cast(0, m); });
    INFO(row.feat << " with " << row.notes.size() << " notes");
    CHECK(f.done() == row.counts);
  }
}

TEST_CASE("feats: behind a hired shieldbearer, and healing them through it", "[lessons][feats][company]") {
  Field f("wizard", 10, {"ember_dart"}, feat::kBehind, true);
  EntityId m = f.spawn(foe(10, 0.0f, 50.0f, 0.3f), 0, -8);
  f.m(m).threat.add(f.companion(), 1e6);
  REQUIRE(f.until(20 * 60, [&] { return f.m(m).noted(f.p().char_id, MobEntity::kMateHurt) && f.m(m).noted(f.p().char_id, MobEntity::kMateAtIt); }));
  for (int i = 0; i < 20 && !f.m(m).noted(f.p().char_id, MobEntity::kStruckIt); ++i) f.cast(0, m);
  CHECK_FALSE(f.m(m).noted(f.p().char_id, MobEntity::kHurtThem));
  CHECK(f.until(20 * 60, [&] {  // whoever strikes the last blow
    if (f.zone.find_mob(m) && f.m(m).alive()) f.m(m).hp = 1;
    return f.done();
  }));

  Field h("cleric", 10, {"mending_light"}, feat::kKeptUp, true);
  m = h.spawn(foe(10, 0.0f, 50.0f, 0.3f), 0, -8);
  h.m(m).threat.add(h.companion(), 1e6);
  REQUIRE(h.until(20 * 60, [&] { return h.m(m).noted(h.p().char_id, MobEntity::kMateHurt); }));
  CHECK_FALSE(h.m(m).noted(h.p().char_id, MobEntity::kMendedAgainstIt));
  h.m(h.companion()).hp = h.m(h.companion()).stats.max_hp / 2;  // (enough to live until it lands)
  h.cast(0, h.companion());
  CHECK(h.m(m).noted(h.p().char_id, MobEntity::kMendedAgainstIt));
  // It is the companion who ends it: the healer need not have struck a blow.
  CHECK(h.until(20 * 60, [&] {
    if (h.zone.find_mob(m) && h.m(m).alive()) h.m(m).hp = 1;
    return h.done();
  }));
}

TEST_CASE("feats: two players in a group are company to each other, and strangers are not", "[lessons][feats][company]") {
  for (const bool grouped : {true, false}) {
    Field f("wizard", 10, {"ember_dart"}, feat::kBehind);
    ZonePlayerInit init = as_class(at(3, 0, "Shieldmate", 10), "warrior");
    const EntityId mate = f.zone.add_player(init);
    GroupRegistry groups{6};
    f.zone.set_groups(&groups);
    PlayerEntity& w = *f.zone.find(mate);
    if (grouped) {
      REQUIRE(groups.invite(f.p().char_id, f.p().name, w.char_id, 1e9).ok());
      REQUIRE(groups.accept(w.char_id, w.name).ok());
    }
    const EntityId m = f.spawn(foe(10), 0, -20);
    f.m(m).stunned_until = f.zone.now() + 100000;
    f.m(m).note(w.char_id, MobEntity::kStruckIt);
    f.m(m).note(w.char_id, MobEntity::kHurtThem);
    f.finish(m, [&] { f.cast(0, m); });
    INFO((grouped ? "grouped" : "strangers"));
    CHECK(f.done() == grouped);
    f.zone.set_groups(nullptr);
  }
}

TEST_CASE("feats: healing a stranger is no part of a fight in company", "[lessons][feats][company]") {
  for (const bool grouped : {true, false}) {
    Field f("cleric", 10, {"mending_light"}, feat::kKeptUp);
    const EntityId mate = f.zone.add_player(as_class(at(3, 0, "Shieldmate", 10), "warrior"));
    GroupRegistry groups{6};
    f.zone.set_groups(&groups);
    PlayerEntity& w = *f.zone.find(mate);
    if (grouped) {
      REQUIRE(groups.invite(f.p().char_id, f.p().name, w.char_id, 1e9).ok());
      REQUIRE(groups.accept(w.char_id, w.name).ok());
    }
    const EntityId m = f.spawn(foe(10), 0, -10);
    f.m(m).stunned_until = f.zone.now() + 100000;
    const EntityId other = f.spawn(foe(10), 6, -10);
    f.m(other).stunned_until = f.zone.now() + 100000;
    f.m(other).threat.add(mate, 10.0);  // (after them, but it has not touched them)
    f.m(m).threat.add(mate, 10.0);
    f.m(m).note(w.char_id, MobEntity::kHurtThem);
    w.hp = 1;
    f.cast(0, mate);
    REQUIRE(w.hp > 1);
    INFO((grouped ? "grouped" : "strangers"));
    CHECK(f.m(m).noted(f.p().char_id, MobEntity::kMendedAgainstIt) == grouped);
    CHECK_FALSE(f.m(other).noted(f.p().char_id, MobEntity::kMendedAgainstIt));
    f.zone.set_groups(nullptr);
  }
}

TEST_CASE("feats: a healer behind the one in front, and which of two companions was healed", "[lessons][feats][company]") {
  // A hired healer mends the one in front: that is company, though they strike nothing.
  Field f("warrior", 20, {}, feat::kFront);
  f.p().companions = {};
  const EntityId m = f.spawn(foe(20), 0, -3);
  f.m(m).stunned_until = f.zone.now() + 100000;
  f.m(m).note(f.p().char_id, MobEntity::kHurtThem);
  const EntityId healer = f.zone.add_player(with_spells(as_class(at(3, 0, "Menda", 20), "cleric"), {"mending_light"}));
  GroupRegistry groups{6};
  f.zone.set_groups(&groups);
  REQUIRE(groups.invite(f.p().char_id, f.p().name, f.zone.find(healer)->char_id, 1e9).ok());
  REQUIRE(groups.accept(f.zone.find(healer)->char_id, "Menda").ok());
  f.p().hp = f.p().stats.max_hp / 2;
  f.run(25);
  f.zone.cast_spell(healer, 0, f.me, f.sink);
  f.run(100);
  CHECK(f.m(m).noted(f.zone.find(healer)->char_id, MobEntity::kMendedAgainstIt));  // (it is the other one who is asked for a feat)
  f.zone.set_target(f.me, m, f.sink);
  f.zone.set_auto_attack(f.me, true, f.sink);
  f.finish(m, [&] { f.run(20); });
  CHECK(f.done());
  f.zone.set_groups(nullptr);

  // Two companions, two creatures: healing the one tells the other's creature nothing.
  Field h("cleric", 10, {"mending_light"}, feat::kKeptUp, true);
  const EntityId a = h.spawn(foe(10), 0, -10), b = h.spawn(foe(10), 6, -10);
  for (const EntityId x : {a, b}) h.m(x).stunned_until = h.zone.now() + 100000;
  h.m(a).note_hired_hurt(h.p().char_id, h.companion());
  h.m(b).note_hired_hurt(h.p().char_id, h.companion() + 100000);
  h.m(h.companion()).hp = h.m(h.companion()).stats.max_hp / 2;
  h.cast(0, h.companion());
  CHECK(h.m(a).noted(h.p().char_id, MobEntity::kMendedAgainstIt));
  CHECK_FALSE(h.m(b).noted(h.p().char_id, MobEntity::kMendedAgainstIt));
}

TEST_CASE("feats: a slow poison on a companion hurts them too", "[lessons][feats][company]") {
  Field f("wizard", 10, {"ember_dart"}, feat::kBehind, true);
  const EntityId m = f.spawn(foe(10), 0, -20);
  f.m(m).stunned_until = f.zone.now() + 100000;
  const AbilityDef* venom = content().find_spell("creeping_blight");
  REQUIRE(venom);
  const ActiveBuff b = build_buff(*venom, 10, m, 0, "a foe", f.zone.now(), 1.0f / kDt, content().rules.spells);
  f.m(f.companion()).buffs.push_back(b);
  CHECK(f.until(20 * 30, [&] { return f.m(m).noted(f.p().char_id, MobEntity::kMateHurt); }));
  CHECK(f.m(m).hurt_hired == std::vector<EntityId>{f.companion()});
}

TEST_CASE("feats: a companion hurt by the very blow that its shield answers", "[lessons][feats][company]") {
  Field f("wizard", 10, {"ember_dart"}, feat::kBehind, true);
  MobEntity& hired = f.m(f.companion());
  hired.stunned_until = f.zone.now() + 100000;
  const AbilityDef* thorns = content().find_spell("thorncoat");
  REQUIRE(thorns);
  hired.buffs.push_back(build_buff(*thorns, 60, hired.id, 0, "a friend", f.zone.now(), 1.0f / kDt, content().rules.spells));
  const EntityId m = f.spawn(foe(10), 0, -20);
  f.m(m).pos = {hired.pos.x + 1.0f, 0, hired.pos.z};
  f.m(m).hp = 1;
  f.m(m).note(f.p().char_id, MobEntity::kStruckIt);
  f.m(m).note(f.p().char_id, MobEntity::kMateAtIt);
  f.m(m).threat.add(hired.id, 1e6);
  REQUIRE(f.until(20 * 60, [&] { return !f.zone.find_mob(m) || !f.m(m).alive(); }));
  CHECK(f.done());
}

TEST_CASE("feats: a hired healer near the fight, and whoever hired them far from it", "[lessons][feats][company]") {
  Field f("warrior", 10, {}, feat::kFront, true, content(), false, "edda_corwen");
  const EntityId mate = f.zone.add_player(as_class(at(3, 0, "Shieldmate", 10), "warrior"));
  GroupRegistry groups{6};
  f.zone.set_groups(&groups);
  PlayerEntity& w = *f.zone.find(mate);
  REQUIRE(groups.invite(f.p().char_id, f.p().name, w.char_id, 1e9).ok());
  REQUIRE(groups.accept(w.char_id, w.name).ok());
  const EntityId m = f.spawn(foe(10), 65, 0);
  f.m(m).stunned_until = f.zone.now() + 100000;
  f.m(m).note(w.char_id, MobEntity::kHurtThem);
  f.p().companions.front().mode = CompanionMode::Hold;
  f.m(f.companion()).pos = f.m(f.companion()).guard_pos = {10, 0, 0};
  w.hp = w.stats.max_hp / 3;
  REQUIRE(f.until(20 * 60, [&] { return w.hp > w.stats.max_hp * 2 / 3; }));
  CHECK(f.m(m).noted(f.p().char_id, MobEntity::kMateMended));
  f.zone.set_groups(nullptr);
}

TEST_CASE("feats: one brought down while another waits", "[lessons][feats][company]") {
  Field f("wizard", 12, {"ember_dart"}, feat::kOneDown);
  auto fight = [&](int worn, bool after) {
    const EntityId other = f.spawn(foe(12), 5, -20);
    if (after) f.m(other).threat.add(f.me, 1.0);
    f.m(other).stunned_until = f.zone.now() + 100000;
    if (worn > 0) f.m(other).damage_by.emplace_back(f.p().char_id, f.m(other).stats.max_hp * worn / 100);
    const EntityId m = f.spawn(foe(12), 0, -20);
    f.m(m).note(f.p().char_id, MobEntity::kMateAtIt);
    f.finish(m, [&] { f.cast(0, m); });
    const bool done = f.done();
    f.zone.find_mob(other)->threat.clear();
    f.finish(other, [&] { f.cast(0, other); });
    return done;
  };
  CHECK_FALSE(fight(0, false));  // it was after nobody
  CHECK_FALSE(fight(60, true));  // both worn down together
  CHECK(fight(10, true));
}

TEST_CASE("the middle road: each city's story leads on from quest to quest, and all three light the lamp", "[lessons][quests]") {
  for (const auto& [first, last, steps] : {std::tuple{"ninth_patrol", "ninth_found", 5}, std::tuple{"tongue_reeds", "tongue_choir", 5}, std::tuple{"bell_bronze", "bell_silent", 5}}) {
    int n = 1;
    for (const QuestDef* q = &quest(last); q->id != first; ++n) {
      REQUIRE(q->prereqs.size() == 1);
      const QuestDef* before = &quest(q->prereqs.front());
      // Whoever hears the end of one gives the next, so that nobody is sent looking.
      CHECK((before->turn_in.empty() ? before->giver : before->turn_in) == q->giver);
      CHECK(before->level <= q->level);
      q = before;
    }
    CHECK(n == steps);
    CHECK(quest(last).group == 2);
    CHECK(quest(last).choices.size() == 2);
    const auto& lamp = quest("three_shores").prereqs;
    CHECK(std::find(lamp.begin(), lamp.end(), last) != lamp.end());
  }
  // Each class has one lesson of its own among the campaigner's.
  for (const auto& cls : content().classes) {
    int own = 0;
    for (const char* id : {"group_front", "group_mend", "group_behind"}) {
      const auto& of = quest(id).classes;
      own += std::find(of.begin(), of.end(), cls.id) != of.end();
    }
    INFO(cls.id);
    CHECK(own == 1);
  }
}

TEST_CASE("feats: three at once, and one of them out of reach is one too few", "[lessons][feats][higher]") {
  Field f("warrior", 24, {}, feat::kHoldThree);
  for (const float x : {-3.0f, 3.0f}) f.m(f.spawn(foe(24), x, 0)).threat.add(f.me, 50.0);
  const EntityId far = f.spawn(foe(24), 0, -30);  // (slept at such a distance a creature counts, held it does not)
  f.m(far).stunned_until = f.zone.now() + 100000;
  f.m(far).threat.add(f.me, 50.0);
  f.run(30);
  CHECK_FALSE(f.done());
  f.m(f.spawn(foe(24), 0, 3)).threat.add(f.me, 50.0);
  f.run(30);
  CHECK(f.done());
}

TEST_CASE("feats: three ills on one creature, a slow drain among them", "[lessons][feats][higher]") {
  const std::vector<std::string> gems{"marrow_decay", "black_venom", "soul_siphon"};
  Field f("necromancer", 25, gems, feat::kThreeIlls);
  const EntityId a = f.spawn(foe(25), 0, -20);
  const auto ail = [&](int gem) {
    for (int i = 0; i < 20 && !has_buff_of(f.m(a), gems[static_cast<std::size_t>(gem)]); ++i) f.cast(gem, a);
  };
  ail(0);
  ail(1);
  REQUIRE((has_buff_of(f.m(a), gems[0]) && has_buff_of(f.m(a), gems[1])));
  CHECK_FALSE(f.done());
  for (int i = 0; i < 20 && !f.done(); ++i) {
    ail(0);
    ail(1);
    f.cast(2, a);
  }
  CHECK(f.done());
}

TEST_CASE("feats: two asleep at once", "[lessons][feats][higher]") {
  Field f("enchanter", 34, {"deep_trance"}, feat::kTwoAsleep);
  const EntityId a = f.spawn(foe(34), -6, -24), b = f.spawn(foe(34), 6, -24);
  const auto asleep = [&](EntityId id) { return (control_bits(f.m(id).buffs) & kControlMez) != 0; };
  for (int i = 0; i < 20 && !asleep(a); ++i) f.cast(0, a);
  f.run(30);
  CHECK_FALSE(f.done());
  for (int i = 0; i < 20 && !(asleep(a) && asleep(b)); ++i) f.cast(0, asleep(a) ? b : a);
  f.run(30);
  CHECK(f.done());
}

TEST_CASE("feats: slain on the run, and not after the fright has worn off", "[lessons][feats][higher]") {
  for (const bool afraid : {false, true}) {
    Field f("necromancer", 34, {"dread_of_the_tomb", "black_venom"}, feat::kFled);
    const EntityId m = f.spawn(foe(34), 0, -10);
    const auto runs = [&] { return (control_bits(f.m(m).buffs) & kControlFear) != 0; };
    for (int i = 0; i < 20 && !runs(); ++i) f.cast(0, m);
    REQUIRE(runs());
    if (!afraid) {
      f.run(20 * 20);
      REQUIRE_FALSE(runs());
    }
    f.m(m).hp = 1;
    f.m(m).buffs.push_back(build_buff(*content().find_spell("black_venom"), 34, f.me, f.p().char_id, "Pupil", f.zone.now(), 1.0f / kDt, content().rules.spells));
    REQUIRE(f.until(20 * 10, [&] { return !f.zone.find_mob(m) || !f.m(m).alive(); }));
    INFO((afraid ? "afraid" : "no longer afraid"));
    CHECK(f.done() == afraid);
  }
}

TEST_CASE("feats: slain in the very moment the fright ends is not slain on the run", "[lessons][feats][higher]") {
  for (const bool ending : {true, false}) {
    Field f("monk", 34, {}, feat::kFled);
    const EntityId m = f.spawn(foe(34), 0, -2);
    f.m(m).stunned_until = f.zone.now() + 100000;
    for (int i = 0; i < 40 && f.zone.find_mob(m) && f.m(m).alive(); ++i) {
      ActiveBuff dread = build_buff(*content().find_spell("dread_of_the_tomb"), 34, f.me, f.p().char_id, "Pupil", f.zone.now(), 1.0f / kDt, content().rules.spells);
      REQUIRE((dread.control() & kControlFear) != 0);
      for (ControlLine& c : dread.controls) c.expires_tick = f.zone.now() + (ending ? 0 : 1000);
      f.m(m).buffs = {dread};
      f.m(m).hp = 1;
      f.use("crane_strike", m);
    }
    REQUIRE((!f.zone.find_mob(m) || !f.m(m).alive()));
    INFO((ending ? "ending" : "still afraid"));
    CHECK(f.done() != ending);
  }
}

TEST_CASE("feats: three caught by one spell, whether it burns at once or for a while", "[lessons][feats][higher]") {
  for (const auto& [cls, level, spell] : {std::tuple{"wizard", 32, "firestorm_halo"}, std::tuple{"bard", 33, "canticle_of_cinders"}}) {
    Field f(cls, level, {spell}, feat::kManyStruck);
    const EntityId grey = f.spawn(foe(1), 0, 4);
    f.m(grey).stunned_until = f.zone.now() + 100000;
    for (const float x : {-4.0f, 4.0f}) f.m(f.spawn(foe(level), x, 0)).stunned_until = f.zone.now() + 100000;
    INFO(spell);
    for (int i = 0; i < 6; ++i) f.cast(0, 0);
    f.run(20 * 7);
    CHECK_FALSE(f.done());  // two, and one beneath them
    f.m(f.spawn(foe(level), 0, -4)).stunned_until = f.zone.now() + 100000;
    for (int i = 0; i < 20 && !f.done(); ++i) {
      f.cast(0, 0);
      f.run(20 * 7);
    }
    CHECK(f.done());
  }
}

TEST_CASE("feats: what an earlier spell left on a creature is not caught again by one it shakes off", "[lessons][feats][higher]") {
  for (const bool shaken_off : {true, false}) {
    Content c = content();
    c.rules.spells.min_resist = c.rules.spells.max_resist = shaken_off ? 1.0f : 0.0f;
    Field f("bard", 33, {"canticle_of_cinders"}, feat::kManyStruck, false, c);
    for (const float x : {-4.0f, 0.0f, 4.0f}) {
      MobEntity& m = f.m(f.spawn(foe(33), x, -4));
      m.stunned_until = f.zone.now() + 100000;
      m.buffs.push_back(build_buff(*content().find_spell("canticle_of_cinders"), 33, f.me, f.p().char_id, "Pupil", f.zone.now(), 1.0f / kDt, c.rules.spells));
    }
    f.run(5);
    f.cast(0, 0);
    INFO((shaken_off ? "shaken off" : "taken"));
    CHECK(f.done() != shaken_off);
  }
}

TEST_CASE("feats: healed from the brink, and not before", "[lessons][feats][higher]") {
  Field f("cleric", 22, {"greater_restoration"}, feat::kBrink, true);
  const EntityId friendly = f.companion();
  f.m(friendly).hp = f.m(friendly).stats.max_hp / 2;
  f.cast(0, friendly);
  CHECK_FALSE(f.done());
  f.p().hp = 1;
  f.cast(0, f.me);
  CHECK_FALSE(f.done());  // oneself
  // The line itself, on the hair: not at three tenths, but one short of it.
  const auto heal_from = [&](int hp) {  // (it mends by itself while the prayer is said: so held there until it lands)
    f.p().mana = f.p().stats.max_mana;
    f.ready("greater_restoration");
    f.m(friendly).stats.max_hp = 100;
    f.m(friendly).hp = hp;
    f.zone.cast_spell(f.me, 0, friendly, f.sink);
    REQUIRE(f.p().cast.casting());
    REQUIRE(f.until(20 * 30, [&] {
      if (f.p().cast.casting()) f.m(friendly).hp = hp;
      return !f.p().cast.casting();
    }));
    CHECK(f.m(friendly).hp > hp + 50);
  };
  heal_from(30);
  CHECK_FALSE(f.done());
  heal_from(29);
  CHECK(f.done());

  Field h("cleric", 28, {"mending_aura"}, feat::kBrink, true);  // a slow healing counts by where it finds them
  h.m(h.companion()).hp = h.m(h.companion()).stats.max_hp / 10;
  h.cast(0, h.companion());
  CHECK(h.until(20 * 10, [&] { return h.done(); }));

  Field g("cleric", 22, {"greater_restoration"}, feat::kBrink);  // and so with another player
  const EntityId mate = g.zone.add_player(as_class(at(3, 0, "Shieldmate", 22), "warrior"));
  g.zone.find(mate)->hp = 1;
  g.cast(0, mate);
  CHECK(g.done());
}

// How many quests there are from `first` to `last`, each given by whoever the one before it ends with.
int handed_on(std::string_view last, std::string_view first) {
  int n = 1;
  for (const QuestDef* q = &quest(last); q->id != first; ++n) {
    INFO(q->id);
    REQUIRE(q->prereqs.size() == 1);
    const QuestDef* before = &quest(q->prereqs.front());
    CHECK((before->turn_in.empty() ? before->giver : before->turn_in) == q->giver);
    CHECK(before->level <= q->level);
    CHECK(before->min_level <= q->min_level);
    q = before;
  }
  return n;
}

TEST_CASE("the far road: one story from the badlands to the tower and home again, handed on from one to the next", "[lessons][quests]") {
  CHECK(handed_on("crown_home", "crown_tin") == 11);
  CHECK(quest("crown_throne").choices.size() == 2);
  // Each class has two lessons more for what it learns after level 20, the second behind the first, two after level 35, and two after 50.
  for (const auto& cls : content().classes) {
    std::vector<const QuestDef*> own;
    for (const QuestDef& q : content().quests)
      if (!q.teachers.empty() && q.level >= 20 && q.classes == std::vector<std::string>{cls.id}) own.push_back(&q);
    INFO(cls.id);
    REQUIRE(own.size() == 6);
    for (const std::size_t i : {0u, 2u, 4u}) {
      CHECK(own[i]->prereqs.empty());
      CHECK(own[i + 1]->prereqs == std::vector<std::string>{own[i]->id});
      CHECK(own[i]->level < own[i + 1]->level);
      CHECK((own[i]->level > 35) == (i >= 2));
      CHECK((own[i]->level > 50) == (i == 4));
    }
  }
}

TEST_CASE("the late road: one story from the ice to the ashes and back, and its last letter is delivered", "[lessons][quests]") {
  CHECK(handed_on("post_delivered", "post_bag") == 12);
  CHECK(quest("post_delivered").turn_in == quest("post_bag").giver);
  CHECK(quest("post_singer").choices.size() == 2);
}

TEST_CASE("the last road: one story from an empty nest to a full one", "[lessons][quests]") {
  CHECK(handed_on("seven_home", "seven_shells") == 12);
  CHECK(quest("seven_home").choices.size() == 2);
  CHECK(quest("seven_home").level == content().rules.max_level);
}

TEST_CASE("feats: three caught by what falls from the sky on one of them", "[lessons][feats][higher]") {
  for (const auto& [cls, level, spell] : {std::tuple{"wizard", 36, "hailstorm"}, std::tuple{"druid", 42, "call_lightning"}, std::tuple{"magician", 47, "rain_of_cinders"}}) {
    Field f(cls, level, {spell}, feat::kManyStruck);
    const EntityId on = f.spawn(foe(level), 0, -25);
    f.m(on).stunned_until = f.zone.now() + 100000;
    for (const float x : {-4.0f, 4.0f}) f.m(f.spawn(foe(level), x, -25)).stunned_until = f.zone.now() + 100000;
    INFO(spell);
    for (int i = 0; i < 6 && !f.done(); ++i) f.cast(0, on);
    CHECK(f.done());
  }
}

TEST_CASE("feats: straw dummies teach no feats", "[lessons][feats]") {
  Field f("wizard", 6, {"ember_dart"}, feat::kPull);
  MobDef straw = mob("straw_dummy");
  straw.level = 6;
  f.cast(0, f.spawn(straw, 0, -25));
  CHECK_FALSE(f.done());
}

// ---------------------------------------------------------------- Phase 83: after level 35

TEST_CASE("feats: three asleep at once, and two are one too few", "[lessons][feats][highest]") {
  Field f("enchanter", 36, {"deep_trance"}, feat::kThreeAsleep);
  const EntityId all[] = {f.spawn(foe(36), -8, -22), f.spawn(foe(36), 0, -24), f.spawn(foe(36), 8, -22)};
  const auto dream = [&](EntityId id) {
    f.m(id).buffs = {build_buff(*content().find_spell("deep_trance"), 36, f.me, f.p().char_id, "Pupil", f.zone.now(), 1.0f / kDt, content().rules.spells)};
    REQUIRE((control_bits(f.m(id).buffs) & kControlMez) != 0);
  };
  dream(all[0]);
  dream(all[1]);
  f.run(30);
  CHECK_FALSE(f.done());
  dream(all[2]);
  f.run(30);
  CHECK(f.done());
}

TEST_CASE("feats: a creature two levels above them, not one", "[lessons][feats][highest]") {
  for (const int over : {1, 2}) {
    Field f("warrior", 38, {}, feat::kBested);
    const EntityId m = f.spawn(foe(38 + over), 0, -2);
    f.m(m).stunned_until = f.zone.now() + 100000;
    f.finish(m, [&] { f.use("rising_kick", m); });
    INFO(over);
    CHECK(f.done() == (over == 2));
  }
}

TEST_CASE("feats: near the top, where nothing is two levels above them, one of the last level but one will do", "[lessons][feats][highest]") {
  const int top = content().rules.max_level;
  for (const auto& [mine, theirs, enough] : {std::tuple{top - 3, top - 2, false}, std::tuple{top - 3, top - 1, true}, std::tuple{top - 1, top - 2, false},
                                             std::tuple{top - 1, top - 1, true}, std::tuple{top, top - 1, true}}) {
    Field f("warrior", mine, {}, feat::kBested);
    const EntityId m = f.spawn(foe(theirs), 0, -2);
    f.m(m).stunned_until = f.zone.now() + 100000;
    f.finish(m, [&] { f.use("rising_kick", m); });
    INFO(mine << " against " << theirs);
    CHECK(f.done() == enough);
  }
  // And there is such a one, neither named nor a boss.
  CHECK(std::any_of(content().mobs.begin(), content().mobs.end(), [&](const MobDef& d) { return d.level == top - 1 && !d.named && !d.boss; }));
}

TEST_CASE("feats: those slain before they were asked for three are none of the three", "[lessons][feats][highest]") {
  Field f("warrior", 38, {}, feat::kPull);
  const auto slay = [&] {
    const EntityId m = f.spawn(foe(38), 0, -2);
    f.m(m).stunned_until = f.zone.now() + 100000;
    f.finish(m, [&] { f.use("rising_kick", m); });
    f.run(5);
  };
  slay();
  slay();
  f.ask(feat::kThreeDown);
  slay();
  CHECK_FALSE(f.done());
  slay();
  CHECK_FALSE(f.done());
  slay();
  CHECK(f.done());
}

TEST_CASE("feats: the third within a minute and a half, and three slow ones are none", "[lessons][feats][highest]") {
  for (const bool brisk : {false, true}) {
    Field f("warrior", 38, {}, feat::kThreeDown);
    for (int i = 0; i < 3; ++i) {
      CHECK_FALSE(f.done());
      const EntityId m = f.spawn(foe(38), 0, -2);
      f.m(m).stunned_until = f.zone.now() + 100000;
      f.finish(m, [&] { f.use("rising_kick", m); });
      f.run(5);
      if (!brisk) f.run(20 * 50);
    }
    INFO((brisk ? "brisk" : "slow"));
    CHECK(f.done() == brisk);
  }
}

TEST_CASE("feats: slain while its blows are slow, and by whose doing", "[lessons][feats][highest]") {
  enum class By { Nobody, Them, Another, AStep };
  for (const By by : {By::Nobody, By::Them, By::Another, By::AStep}) {
    Field f("monk", 39, {}, feat::kWearied);
    const EntityId m = f.spawn(foe(39), 0, -2);
    f.m(m).stunned_until = f.zone.now() + 100000;
    const char* ill = by == By::AStep ? "ensnaring_thorns" : "forgetful_haze";  // (slow feet are not slow hands)
    if (by != By::Nobody)
      f.m(m).buffs = {build_buff(*content().find_spell(ill), 44, by == By::Another ? f.me + 1000 : f.me, f.p().char_id, "Pupil", f.zone.now(), 1.0f / kDt, content().rules.spells)};
    f.finish(m, [&] { f.use("crane_strike", m); });
    INFO(static_cast<int>(by));
    CHECK(f.done() == (by == By::Them));
  }
}

// ---------------------------------------------------------------- Phase 84: after level 50

TEST_CASE("feats: two slain at once, and one some time after the other", "[lessons][feats][last]") {
  for (const float apart : {2.0f, 12.0f}) {
    Field f("monk", 52, {}, feat::kTwoAtOnce);
    const char* blows[] = {"crane_strike", "whirlwind_strike", "leg_sweep", "hawk_strike"};  // (any may miss, and then there is another at hand)
    int next = 0;
    for (int i = 0; i < 2; ++i) {
      CHECK_FALSE(f.done());
      const EntityId m = f.spawn(foe(52), 0, -2);
      f.m(m).stunned_until = f.zone.now() + 100000;
      if (i > 0) f.run(static_cast<int>(20 * apart));
      f.finish(m, [&] { f.use(blows[static_cast<std::size_t>(next++) % std::size(blows)], m); });
    }
    INFO(apart);
    CHECK(f.done() == (apart < 10.0f));
  }
}

TEST_CASE("feats: a minute with something after them, without a break", "[lessons][feats][last]") {
  Field f("warrior", 52, {}, feat::kStandFast);
  const EntityId m = f.spawn(foe(52), 0, -2);
  f.run(20 * 62);
  CHECK_FALSE(f.done());  // it is after nobody
  const auto press = [&](int seconds) {
    f.m(m).stunned_until = f.zone.now() + 100000;
    f.m(m).threat.add(f.me, 1e6);
    f.run(20 * seconds);
  };
  press(40);
  f.m(m).threat.clear();
  f.run(40);
  press(40);
  CHECK_FALSE(f.done());  // twice forty seconds are no minute
  f.run(20 * 23);
  CHECK(f.done());
}

TEST_CASE("feats: all but beaten, and back on their feet before it is over", "[lessons][feats][last]") {
  struct Row {
    int down, up;
    bool pressed, counts;
  };
  for (const Row& row : {Row{20, 70, true, true}, Row{20, 70, false, false}, Row{40, 70, true, false}, Row{20, 45, true, false}}) {
    Field f("paladin", 56, {}, feat::kRallied);
    const EntityId m = f.spawn(foe(56), 0, -2);
    f.m(m).stunned_until = f.zone.now() + 100000;
    if (row.pressed) f.m(m).threat.add(f.me, 1e6);
    f.run(25);
    f.p().hp = f.p().stats.max_hp * row.down / 100;
    f.run(25);
    CHECK_FALSE(f.done());
    f.p().hp = f.p().stats.max_hp * row.up / 100;
    f.run(25);
    INFO(row.down << " to " << row.up << (row.pressed ? " pressed" : " left alone"));
    CHECK(f.done() == row.counts);
  }
}

TEST_CASE("feats: all but beaten counts even if a healer is quick", "[lessons][feats][last]") {
  Field f("paladin", 56, {}, feat::kRallied);
  const EntityId m = f.spawn(foe(56, 0.0f, 50.0f, 1.0f), 0, -2);
  f.m(m).threat.add(f.me, 1e6);
  // One blow takes them below the mark, and within the same second they are whole again.
  const int mark = f.p().stats.max_hp * 33 / 100 + 1;
  f.p().hp = mark;
  bool struck = false;
  CHECK(f.until(20 * 60, [&] {
    struck = struck || f.p().hp * 100 < f.p().stats.max_hp * 33;
    f.p().hp = struck ? f.p().stats.max_hp : mark;  // (at once, before anybody looks)
    return struck;
  }));
  CHECK_FALSE(f.done());
  f.m(m).stunned_until = f.zone.now() + 100000;
  f.run(25);
  CHECK(f.done());
}

TEST_CASE("feats: whoever dies has not come back on their feet", "[lessons][feats][last]") {
  Field f("paladin", 56, {}, feat::kRallied);
  const EntityId m = f.spawn(foe(56, 0.0f, 50.0f, 1.0f), 0, -2);
  f.m(m).threat.add(f.me, 1e6);
  REQUIRE(f.until(20 * 60, [&] {
    if (f.p().dead) return true;
    f.p().hp = 1;
    return false;
  }));
  CHECK_FALSE(f.p().sank);
  CHECK(f.p().pressed_since == 0);
}

TEST_CASE("feats: a blow that the companion's shield answers still counts against them", "[lessons][feats][last]") {
  for (const bool hard : {false, true}) {
    Field f("cleric", 53, {"mending_light"}, feat::kWhole, true);
    const EntityId m = f.spawn(foe(53, 0.0f, 50.0f, hard ? 3.0f : 0.01f), 0, -2);
    f.m(m).threat.add(f.companion(), 1e6);
    ActiveBuff thorns;
    thorns.ability_id = "test_thorns";
    thorns.expires_tick = 1000000;
    thorns.mods = {{BuffStat::DamageShield, 500.0f, 1000000}};
    f.until(20 * 60, [&] {
      if (!f.zone.find_mob(m) || !f.m(m).alive()) return true;
      f.m(m).note(f.p().char_id, MobEntity::kMateHurt);
      f.m(m).note(f.p().char_id, MobEntity::kMendedAgainstIt);
      auto& c = f.m(f.companion());
      c.stunned_until = f.zone.now() + 100000;  // only the shield may end it
      if (c.buffs.empty()) c.buffs.push_back(thorns);
      c.hp = c.stats.max_hp;
      f.m(m).hp = 1;
      return false;
    });
    INFO(hard);
    REQUIRE((!f.zone.find_mob(m) || !f.m(m).alive()));
    CHECK(f.done() == !hard);
  }
}

TEST_CASE("feats: a companion who fell is remembered by the fight, even once sent off", "[lessons][feats][last]") {
  Field f("cleric", 53, {"mending_light"}, feat::kWhole, true);
  const EntityId m = f.spawn(foe(53, 0.0f, 50.0f, 3.0f), 0, -2);
  const EntityId other = f.spawn(foe(53), 0, -40);
  f.m(m).threat.add(f.companion(), 1e6);
  REQUIRE(f.until(20 * 60, [&] {
    if (f.p().companions.front().away_seconds > 0.0f) return true;
    f.m(f.companion()).hp = 1;
    return false;
  }));
  f.p().companions.clear();
  CHECK(f.m(m).noted(f.p().char_id, MobEntity::kMateFell));
  CHECK_FALSE(f.m(other).noted(f.p().char_id, MobEntity::kMateFell));
}

TEST_CASE("feats: nobody the worse for a fight, by their doing", "[lessons][feats][last]") {
  enum class Left { Whole, Hurt, Fallen, Unmended };
  for (const Left left : {Left::Whole, Left::Hurt, Left::Fallen, Left::Unmended}) {
    Field f("cleric", 53, {"mending_light"}, feat::kWhole, true);
    const EntityId m = f.spawn(foe(53), 0, -20);
    f.m(m).stunned_until = f.zone.now() + 100000;
    f.m(m).note(f.p().char_id, MobEntity::kMateHurt);
    if (left != Left::Unmended) f.m(m).note(f.p().char_id, MobEntity::kMendedAgainstIt);
    if (left == Left::Fallen) f.m(m).note(f.p().char_id, MobEntity::kMateFell);
    f.m(m).threat.add(f.companion(), 1e6);
    f.until(20 * 60, [&] {  // it is the companion who ends it
      if (!f.zone.find_mob(m) || !f.m(m).alive()) return true;
      f.m(m).hp = 1;
      auto& c = f.m(f.companion());
      c.hp = left == Left::Hurt ? c.stats.max_hp * 8 / 10 : c.stats.max_hp;
      return false;
    });
    INFO(static_cast<int>(left));
    CHECK(f.done() == (left == Left::Whole));
  }
}
