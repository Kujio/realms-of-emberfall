// Phase 78: the first hour. Steps that ask for something to be done, the chain a new character begins unasked (and may skip),
// the straw dummies of the practice yards, the first companion paid for, and what to do next.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>

#include "zone_support.hpp"

using namespace zt;

namespace {

const QuestDef& quest(std::string_view id) {
  const QuestDef* q = content().find_quest(id);
  if (!q) throw std::runtime_error("no quest " + std::string(id));
  return *q;
}

struct Place {
  Zone zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  explicit Place(const std::string& zone_id) : zone(*content().find_zone(zone_id), content(), kDt, 7) {}
  EntityId enter(ZonePlayerInit init) {
    const EntityId id = zone.add_player(init);
    zone.send_initial_state(id, sink);
    tick(2);
    return id;
  }
  void tick(int n = 1) {
    for (int i = 0; i < n; ++i) zone.tick(++t, sink);
  }
  PlayerEntity& p(EntityId id) { return *zone.find(id); }
  EntityId npc(const std::string& id) {
    EntityId out = 0;
    zone.for_each_npc([&](const NpcEntity& e) {
      if (e.def->id == id) out = e.id;
    });
    return out;
  }
  EntityId dummy() {
    EntityId out = 0;
    zone.for_each_mob([&](const MobEntity& m) {
      if (m.def->practice && m.alive() && out == 0) out = m.id;
    });
    return out;
  }
  int step(EntityId id, const std::string& q) {
    const ActiveQuest* a = p(id).quests.find(q);
    return a ? a->step : -1;
  }
  void fell(EntityId id, EntityId mob) {
    zone.find_mob(mob)->damage_by.emplace_back(p(id).char_id, 1);
    zone.set_target(id, mob, sink);
    zone.set_auto_attack(id, true, sink);
    for (int i = 0; i < 3000 && zone.find_mob(mob) && zone.find_mob(mob)->alive(); ++i) {
      MobEntity& m = *zone.find_mob(mob);
      m.hp = 1;
      p(id).hp = p(id).stats.max_hp;
      p(id).pos = {m.pos.x - 1.5f, 0, m.pos.z};
      p(id).yaw = -1.5708f;  // facing it
      tick();
    }
    zone.set_auto_attack(id, false, sink);
    REQUIRE((!zone.find_mob(mob) || !zone.find_mob(mob)->alive()));
  }
  proto::QuestGuide guide(EntityId id) {
    tick(21);
    const auto g = sink.last<proto::QuestGuide>(id);
    REQUIRE(g);
    return *g;
  }
};

ZonePlayerInit beside(const std::string& npc, const char* name, int level = 1, const char* cls = "warrior") {
  const NpcDef& n = *content().find_npc(npc);
  return as_class(at(n.x + 1.5f, n.z, name, level), cls);
}

}  // namespace

TEST_CASE("quest book: things to do, who has outgrown a quest, and the first steps kept", "[first][quests]") {
  QuestDef q;
  q.id = "try";
  q.level = q.min_level = 2;
  q.max_level = 4;
  QuestStepDef sit;
  sit.type = QuestStepType::Act;
  sit.act = act::kSit;
  sit.count = 2;
  QuestStepDef wear = sit;
  wear.act = act::kWear;
  wear.what = "chest";
  wear.count = 1;
  q.steps = {sit, wear};
  QuestBook b;
  CHECK(b.untouched());
  CHECK(b.can_accept(q, 1, "warrior", 0) == QuestRefusal::Level);
  CHECK(b.can_accept(q, 5, "warrior", 0) == QuestRefusal::Grown);
  CHECK(b.can_accept(q, 4, "warrior", 0) == QuestRefusal::None);
  b.accept(q);
  CHECK_FALSE(b.untouched());
  CHECK(b.on_act({&q}, act::kWear, "chest").empty());  // not yet asked for
  CHECK(b.on_act({&q}, act::kSit).size() == 1);
  CHECK(b.find("try")->count == 1);
  b.on_act({&q}, act::kSit);
  CHECK(b.find("try")->step == 1);
  CHECK(b.on_act({&q}, act::kWear, "legs").empty());
  CHECK(b.on_act({&q}, act::kWear, "chest").size() == 1);
  CHECK(b.find("try")->step == 2);
  CHECK(b.on_act({&q}, act::kSit).empty());  // all done

  CHECK(QuestBook::from_json(b.to_json()).first_steps() == QuestBook::FirstSteps::None);
  b.set_first_steps(QuestBook::FirstSteps::Skipped);
  CHECK(QuestBook::from_json(b.to_json()).first_steps() == QuestBook::FirstSteps::Skipped);
  CHECK(QuestBook::from_json(R"({"first_steps":99})").first_steps() == QuestBook::FirstSteps::Skipped);  // (no such thing: the nearest)
  CHECK(QuestBook::from_json(R"({"first_steps":"yes"})").first_steps() == QuestBook::FirstSteps::None);
}

TEST_CASE("what suits a player: first steps, then their own level, then what is near", "[first][quests]") {
  QuestDef q;
  q.level = 5;
  CHECK(quest_suits(q, 3, 0) == kNoSuit);
  CHECK(quest_suits(q, 5, 0) < quest_suits(q, 6, 0));
  CHECK(quest_suits(q, 5, 0) < quest_suits(q, 4, 0));
  CHECK(quest_suits(q, 5, 0) < quest_suits(q, 5, 1));
  QuestDef first = q;
  first.level = 1;
  first.first_steps = true;
  CHECK(quest_suits(first, 5, 3) < quest_suits(q, 5, 0));
}

TEST_CASE("a new character is taken through the first steps of their city", "[first][zone]") {
  for (const CityDef& city : content().cities) {
    for (const char* cls : {"warrior", "wizard", "monk", "bard"}) {
      CAPTURE(city.id, cls);
      const QuestDef& q = quest(city.first_quest);
      Place town(city.zone);
      const EntityId me = town.enter(as_class(at(city.spawn.x, city.spawn.z, "Newcomer"), cls));
      REQUIRE(town.zone.begin_first_steps(me, q.id, town.sink));
      CHECK_FALSE(town.zone.begin_first_steps(me, q.id, town.sink));  // once
      town.tick();
      auto j = town.sink.last<proto::QuestJournal>(me);
      REQUIRE(j);
      REQUIRE(j->quests.size() == 1);
      CHECK(j->quests[0].first_steps);
      CHECK_FALSE(j->quests[0].how.empty());
      const auto g = town.guide(me);
      REQUIRE(g.goals.size() == 1);
      CHECK(g.next.empty());  // there is something on hand
      // The guide is in sight of where one wakes.
      const NpcDef& guide = *content().find_npc(q.giver);
      CHECK(std::hypot(guide.x - city.spawn.x, guide.z - city.spawn.z) < 20.0f);

      const EntityId npc = town.npc(q.giver);
      REQUIRE(npc);
      town.p(me).pos = {guide.x + 1.5f, 0, guide.z};
      town.tick(3);
      town.zone.npc_talk(me, npc, town.sink);
      CHECK(town.step(me, q.id) == 1);
      CHECK_FALSE(town.sink.last<proto::NpcDialog>(me));  // no window over the straw men
      const EntityId straw = town.dummy();
      REQUIRE(straw);
      const auto xp = town.p(me).xp;
      town.fell(me, straw);
      CHECK(town.p(me).xp == xp);  // nothing to be learned from straw
      CHECK(town.step(me, q.id) == 2);
      // An ability of one's own, whatever the class.
      const auto abilities = content().abilities_for(cls);
      const auto known = std::find_if(abilities.begin(), abilities.end(), [](const AbilityDef* a) { return a->level <= 1 && !a->passive(); });
      town.p(me).pos = town.zone.find_mob(straw)->pos;
      town.tick(140);  // it is stood up again
      const EntityId next = town.dummy();
      REQUIRE(next);
      town.p(me).pos = {town.zone.find_mob(next)->pos.x - 1.5f, 0, town.zone.find_mob(next)->pos.z};
      town.tick(2);
      town.zone.set_target(me, next, town.sink);
      if (known != abilities.end()) town.zone.use_ability(me, (*known)->id, next, town.sink);
      else town.zone.cast_spell(me, 0, next, town.sink);
      for (int i = 0; i < 200 && town.step(me, q.id) == 2; ++i) town.tick();
      CHECK(town.step(me, q.id) == 3);
      town.zone.set_sitting(me, true, town.sink);
      CHECK(town.step(me, q.id) == 4);
      town.tick();
      j = town.sink.last<proto::QuestJournal>(me);
      CHECK(j->quests[0].ready);
      CHECK_FALSE(j->quests[0].how.empty());

      town.p(me).pos = {guide.x + 1.5f, 0, guide.z};
      town.tick(3);
      town.zone.npc_talk(me, npc, town.sink);
      town.zone.npc_choose(me, npc, "complete:" + q.id, town.sink);
      CHECK(town.p(me).quests.is_done(q.id));
      const std::string given = town.p(me).class_def->armor + "_t1_chest";
      const SlotCode at_slot = slot_of(town.p(me), given);
      REQUIRE(at_slot != kNoSlot);
      // Then out of the gate: what one was given goes on first (or is on already: then it asks for nothing).
      const QuestDef& gate = quest(city.id + "_gate");
      town.zone.npc_choose(me, npc, "accept:" + gate.id, town.sink);
      REQUIRE(town.step(me, gate.id) == 0);
      town.zone.use_item(me, at_slot, 0, town.sink);
      CHECK(town.step(me, gate.id) == 1);
      town.tick();
      CHECK(town.guide(me).goals.at(0).kind == 3);  // the way out
      const std::string saved = town.p(me).quests.to_json();

      auto on = as_class(at(0, 0, "Newcomer"), cls);
      on.quests = saved;
      Place field(gate.steps[1].what);
      const EntityId out = field.enter(on);
      CHECK(field.step(out, gate.id) == 2);  // being there will do
      const EntityId prey = field.zone.spawn_mob(mob(gate.steps[3].mobs.front().c_str()), {1.5f, 0, 0});
      field.tick(3);
      field.zone.consider(out, field.sink);
      CHECK(field.step(out, gate.id) == 2);  // nobody to size up
      field.zone.set_target(out, prey, field.sink);
      CHECK(field.step(out, gate.id) == 2);
      field.zone.consider(out, field.sink);
      CHECK(field.step(out, gate.id) == 3);
      field.fell(out, prey);
      CHECK(field.step(out, gate.id) == 4);
      EntityId left = 0;
      field.zone.for_each_corpse([&](const CorpseEntity& c) { left = c.id; });
      REQUIRE(left);
      field.zone.loot_open(out, left, field.sink);
      CHECK(field.step(out, gate.id) == 5);
    }
  }
}

TEST_CASE("the first steps are for the new, and can be left alone", "[first][zone]") {
  Place town("emberhold");
  const EntityId grown = town.enter(beside("guide_emberhold", "Grown", 3));
  CHECK_FALSE(town.zone.begin_first_steps(grown, "emberhold_first", town.sink));
  auto busy_init = beside("guide_emberhold", "Busy");
  busy_init.quests = R"({"done":["emberhold_rounds"]})";
  const EntityId busy = town.enter(busy_init);
  CHECK_FALSE(town.zone.begin_first_steps(busy, "emberhold_first", town.sink));
  CHECK_FALSE(town.zone.begin_first_steps(busy, "no_such_quest", town.sink));
  CHECK_FALSE(town.zone.begin_first_steps(9999999, "emberhold_first", town.sink));

  const EntityId me = town.enter(beside("guide_emberhold", "Knowing"));
  REQUIRE(town.zone.begin_first_steps(me, "emberhold_first", town.sink));
  town.zone.quest_abandon(me, "emberhold_first", town.sink);
  CHECK(town.p(me).quests.active().empty());
  CHECK(town.p(me).quests.first_steps() == QuestBook::FirstSteps::Skipped);
  CHECK(town.sink.chat_count(me, "find your own way") == 1);
  CHECK_FALSE(town.zone.begin_first_steps(me, "emberhold_first", town.sink));  // never pressed on anybody twice
  const auto g = town.guide(me);
  REQUIRE(g.next.size() == 1);
  CHECK_FALSE(quest(g.next[0].quest_id).first_steps);  // something else is suggested
  // But the guide still has it, for one who thinks better of it.
  const EntityId npc = town.npc("guide_emberhold");
  town.zone.npc_talk(me, npc, town.sink);
  town.zone.npc_choose(me, npc, "accept:emberhold_first", town.sink);
  CHECK(town.step(me, "emberhold_first") >= 0);
  CHECK(town.p(me).quests.first_steps() == QuestBook::FirstSteps::Begun);
}

TEST_CASE("a straw dummy takes it all and gives nothing", "[first][zone]") {
  Place town("emberhold");
  const EntityId me = town.enter(beside("guide_emberhold", "Swinger", 30));
  EntityId id = town.dummy();
  REQUIRE(id);
  CHECK(town.zone.find_mob(id)->inert());
  const Vec3 stand = town.zone.find_mob(id)->pos;
  town.p(me).pos = {stand.x - 1.5f, 0, stand.z};
  town.tick(2);
  const int hp = town.p(me).hp;
  for (auto& s : town.p(me).skills)
    if (s.id == "offense") s.value = 14;
  town.zone.set_target(me, id, town.sink);
  town.zone.set_auto_attack(me, true, town.sink);
  for (int i = 0; i < 20 * 120; ++i) {
    if (MobEntity* at = town.zone.find_mob(id); at && at->alive()) at->hp = at->stats.max_hp;
    town.tick();
  }
  CHECK(town.p(me).hp == hp);                  // it does not hit back
  CHECK(town.p(me).skill("offense") <= 15);    // and there is an end to what it teaches
  bool watch = false;                          // nor does anybody come running for it
  town.zone.for_each_mob([&](const MobEntity& o) { watch = watch || (o.def->guard && o.threat.contains(id)) || o.frightened; });
  CHECK_FALSE(watch);
  // Left alone, it is whole again.
  town.zone.set_auto_attack(me, false, town.sink);
  town.tick(20 * 9);  // (one felled by a hard blow stands again as another)
  id = town.dummy();
  REQUIRE(id);
  town.zone.find_mob(id)->hp = 1;
  town.tick(20 * 9);
  REQUIRE(town.zone.find_mob(id));
  CHECK(town.zone.find_mob(id)->hp == town.zone.find_mob(id)->stats.max_hp);
  CHECK(town.zone.find_mob(id)->threat.empty());
  // Knocked down, it is no deed, no booty and no experience.
  const auto deeds = town.p(me).quests.deeds().count(tally::kKill);
  const auto xp = town.p(me).xp;
  town.fell(me, id);
  CHECK(town.p(me).quests.deeds().count(tally::kKill) == deeds);
  CHECK(town.p(me).xp == xp);
  town.zone.for_each_corpse([&](const CorpseEntity& c) { CHECK(c.empty()); });
  town.tick(20 * 7);
  CHECK(town.dummy() != 0);
}

TEST_CASE("the first companion is paid for, and only the first", "[first][companions][zone]") {
  for (const CityDef& city : content().cities) {
    CAPTURE(city.id);
    const QuestDef& q = quest(city.id + "_hire");
    const std::string recruiter = q.steps[0].npc;
    Place town(city.zone);
    const EntityId me = town.enter(beside(recruiter, "Hirer", 5));
    const EntityId npc = town.npc(recruiter);
    REQUIRE(npc);
    town.zone.recruiter_open(me, npc, town.sink);
    auto offers = town.sink.last<proto::CompanionOffers>(me);
    REQUIRE(offers);
    REQUIRE(offers->people.size() >= 2);
    CHECK(offers->people[0].fee > 0);  // nobody has sent them yet
    QuestBook book;
    book.accept(q);
    town.p(me).quests = book;
    town.p(me).coin = 0;
    town.zone.recruiter_open(me, npc, town.sink);
    offers = town.sink.last<proto::CompanionOffers>(me);
    CHECK(offers->people[0].fee == 0);
    town.zone.companion_hire(me, npc, offers->people[0].id, town.sink);
    CHECK(town.p(me).companions.size() == 1);
    CHECK(town.p(me).coin == 0);
    CHECK(town.step(me, q.id) == 1);
    town.zone.companion_hire(me, npc, offers->people[1].id, town.sink);  // the next one is not
    CHECK(town.p(me).companions.size() == 1);
    // Sent again (abandoned, and taken on once more), they have had their gift: and with company already, the step is done.
    town.zone.quest_abandon(me, q.id, town.sink);
    town.p(me).quests.accept(q);
    town.p(me).journal_dirty = true;
    town.tick();
    CHECK(town.step(me, q.id) == 1);
  }
}

TEST_CASE("one with nothing on hand is told what would suit them", "[first][guide][zone]") {
  Place town("thornwood");
  for (int level = 1; level <= 10; ++level) {
    CAPTURE(level);
    auto init = beside("guide_thornwood", "Idle", level);
    init.quests = R"({"done":["thornwood_first","thornwood_gate","thornwood_work"]})";
    const EntityId me = town.enter(init);
    const auto g = town.guide(me);
    REQUIRE(g.next.size() == 1);
    const QuestDef& q = quest(g.next[0].quest_id);
    CHECK(std::abs(q.level - level) <= 1);
    if (q.lesson()) {  // (any of those who teach it: the nearest)
      CHECK(std::any_of(q.teachers.begin(), q.teachers.end(), [&](const std::string& id) { return content().find_npc(id)->name == g.next[0].who; }));
    } else {
      CHECK(g.next[0].who == content().find_npc(q.giver)->name);
    }
    CHECK_FALSE(g.next[0].zone.empty());
    CHECK(q.epic == false);
    // With something on hand, nothing: and nothing they have said no to is lost by that.
    town.p(me).quests.accept(q);
    town.p(me).journal_dirty = true;
    CHECK(town.guide(me).next.empty());
    town.zone.quest_abandon(me, q.id, town.sink);
    CHECK(town.guide(me).next.size() == 1);
  }
}

TEST_CASE("the guide shows one where they fell", "[first][guide][zone]") {
  Place field("emberglade");
  auto init = at(0, 0, "Fallen", 3);
  init.items.push_back({0, ItemStackState{"trail_rations", 3, 0}});
  init.bind_zone = "emberglade";
  init.bind_pos = {-300, 0, 0};
  const EntityId me = field.enter(init);
  field.p(me).coin = 5;
  field.zone.spawn_mob(mob("the_rattle_king"), {3, 0, 0});
  for (int i = 0; i < 20 * 60 && !field.p(me).dead; ++i) field.tick();
  REQUIRE(field.p(me).dead);
  field.zone.respawn(me, field.sink);
  const auto g = field.guide(me);
  const auto body = std::find_if(g.goals.begin(), g.goals.end(), [](const auto& x) { return x.kind == 4; });
  REQUIRE(body != g.goals.end());
  CHECK(std::hypot(body->x, body->z) < 3.0f);
  const EntityId other = field.enter(at(2, 0, "Passerby", 3));
  for (const auto& x : field.guide(other).goals) CHECK(x.kind != 4);  // nobody else's business

  // From the city they woke in, the way back to it.
  struct Knows : RecordingSink {
    std::vector<std::string> zone_bodies_of(std::int64_t) const override { return {"emberglade"}; }
  };
  Zone town(*content().find_zone("emberhold"), content(), kDt, 7);
  Knows sink;
  const EntityId back = town.add_player(at(0, 0, "Fallen", 3));
  town.send_initial_state(back, sink);
  std::uint32_t t = 0;
  for (int i = 0; i < 60; ++i) town.tick(++t, sink);
  const auto guide = sink.last<proto::QuestGuide>(back);
  REQUIRE(guide);
  const auto way = std::find_if(guide->goals.begin(), guide->goals.end(), [](const auto& x) { return x.kind == 4; });
  REQUIRE(way != guide->goals.end());
  CHECK(way->zone == "emberglade");
  CHECK(way->npc_id == 0);
}
