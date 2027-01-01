// Phase 61: weekly contracts (once a week, and only with enough of a group at each kill) and titles.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <memory>
#include <set>

#include "game/groups.hpp"
#include "zone_support.hpp"

using namespace zt;

namespace {

constexpr std::int64_t kDay = 86400;

QuestDef weekly_quest(const char* id) {
  QuestDef q;
  q.id = q.name = id;
  q.giver = "clerk";
  q.repeatable = q.weekly = true;
  QuestStepDef s;
  s.type = QuestStepType::Kill;
  s.mobs = {"ember_rat"};
  s.count = 1;
  q.steps.push_back(s);
  return q;
}

bool do_weekly(QuestBook& b, const QuestDef& q, std::int64_t day) {
  if (b.can_accept(q, 10, "warrior", day) != QuestRefusal::None || !b.accept(q)) return false;
  b.on_kill({&q}, "ember_rat");
  return b.complete(q, day);
}

const TitleDef& title(const char* id) {
  const TitleDef* t = content().find_title(id);
  if (!t) throw std::runtime_error(std::string("no title ") + id);
  return *t;
}

// Two in one group at a board, on the test zone's empty field, and one who is not.
struct Company {
  Content c = content();
  std::unique_ptr<Zone> zone;
  GroupRegistry reg;
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId a = 0, b = 0, alone = 0, clerk = 0;
  std::int64_t now = 20000 * kDay + 12 * 3600;

  Company() {
    for (auto& n : c.npcs)
      if (n.id == "bounty_redrock") {
        n.zone = "test";
        n.x = 3.0f;
        n.z = 0.0f;
      }
    zone = std::make_unique<Zone>(test_zone(), c, kDt, 41);
    a = zone->add_player(at(0, 0, "Anna", 27));
    b = zone->add_player(at(1, 0, "Berto", 27));
    alone = zone->add_player(at(-1, 0, "Dorn", 27));
    const PlayerEntity& lead = *zone->find(a);
    const PlayerEntity& other = *zone->find(b);
    REQUIRE(reg.invite(lead.char_id, lead.name, other.char_id, 1e9).ok());
    REQUIRE(reg.accept(other.char_id, other.name).ok());
    zone->set_groups(&reg);
    zone->set_wall_clock(now);
    tick();
    zone->for_each_npc([&](const NpcEntity& e) {
      if (e.def->id == "bounty_redrock") clerk = e.id;
    });
    REQUIRE(clerk);
  }
  void tick(int n = 1) {
    for (int i = 0; i < n; ++i) zone->tick(++t, sink);
  }
  void kill(const std::string& mob_id, EntityId by) {
    const Vec3 near = zone->find(by)->pos;
    const EntityId m = zone->spawn_mob(zt::mob(mob_id.c_str()), {near.x + 1.0f, 0, near.z});
    tick();  // (nobody can target what they have not seen)
    zone->find_mob(m)->damage_by.emplace_back(zone->find(by)->char_id, 1000000);
    zone->set_target(by, m, sink);
    zone->set_auto_attack(by, true, sink);
    const auto standing = [&] { return zone->find_mob(m) && zone->find_mob(m)->alive(); };
    for (int i = 0; i < 3000 && standing(); ++i) {
      zone->find_mob(m)->hp = 1;
      for (const EntityId p : {a, b, alone}) {
        PlayerEntity& e = *zone->find(p);
        e.hp = e.stats.max_hp;
        e.stunned_until = 0;
      }
      zone->find(by)->pos = near;
      tick();
    }
    REQUIRE_FALSE(standing());
  }
  bool option(EntityId p, const std::string& key) const {
    const auto d = sink.last<proto::NpcDialog>(p);
    return d && std::any_of(d->options.begin(), d->options.end(), [&](const auto& o) { return o.key == key; });
  }
};

}  // namespace

TEST_CASE("quest weeks turn on Mondays at the reset hour", "[quests][weekly]") {
  // 2026-12-21 was a Monday: 20808 days after 1970-01-01.
  constexpr std::int64_t monday = 20808 * kDay;
  const auto week = [](std::int64_t at) { return quest_week(quest_day(at, 8)); };
  CHECK(week(monday + 8 * 3600) == week(monday + 8 * 3600 - 1) + 1);
  CHECK(week(monday + 8 * 3600) == week(monday + 7 * kDay + 8 * 3600 - 1));
  CHECK(quest_week_left(monday + 8 * 3600, 8) == 7 * kDay);
  CHECK(quest_week_left(monday + 8 * 3600 - 1, 8) == 1);
  CHECK(quest_week_left(monday + 3 * kDay + 8 * 3600, 8) == 4 * kDay);
  CHECK(quest_week(-4) == quest_week(-3) - 1);  // before 1970 too: day -3 was a Monday
}

TEST_CASE("a weekly quest can be done once a week, and the book remembers across a save", "[quests][weekly]") {
  const QuestDef q = weekly_quest("mines");
  const std::int64_t monday = 20808;
  QuestBook b;
  REQUIRE(do_weekly(b, q, monday));
  CHECK_FALSE(b.is_done("mines"));
  CHECK(b.contracts() == 1);
  for (const std::int64_t d : {monday, monday + 6, monday - 1}) CHECK(b.can_accept(q, 10, "warrior", d) == QuestRefusal::Week);  // (nor with the clock set back)
  QuestBook back = QuestBook::from_json(b.to_json());
  CHECK(back.contracts() == 1);
  CHECK(back.can_accept(q, 10, "warrior", monday + 6) == QuestRefusal::Week);
  REQUIRE(back.accept(q));  // one in hand waits for the next week too
  back.on_kill({&q}, "ember_rat");
  CHECK_FALSE(back.complete(q, monday + 6));
  CHECK(back.complete(q, monday + 7));
  CHECK(back.contracts() == 2);
  // Garbage is dropped.
  const QuestBook odd = QuestBook::from_json(R"({"weekly":{"":5,"a":"x","c":7},"contracts":-4,"slain":[1,"","mirefang","mirefang"],"title":7})");
  CHECK(odd.done_in("c", 7));
  CHECK_FALSE(odd.done_in("a", 7));
  CHECK(odd.contracts() == 0);
  CHECK(odd.has_slain("mirefang"));
  CHECK_FALSE(odd.has_slain(""));
  CHECK(odd.title().empty());
  for (const char* key : {"weekly", "contracts", "slain", "title"}) CHECK(QuestBook{}.to_json().find(key) == std::string::npos);
}

TEST_CASE("the shipped contracts: one at each board, for a group, paid in its seals", "[quests][weekly][content]") {
  std::set<std::string> boards;
  std::set<std::string> with;
  for (const auto& q : content().quests) {
    if (q.daily) boards.insert(q.giver);
    if (!q.weekly) {
      if (q.repeatable || q.daily) CHECK(q.group == 1);  // (Phase 80: a story may take company, once)
      continue;
    }
    INFO(q.id);
    CHECK(with.insert(q.giver).second);
    CHECK(q.repeatable);
    CHECK(q.group >= 2);
    CHECK(q.group <= content().rules.economy.loot_party_max);  // (or no group's kill could count)
    CHECK(q.steps.size() == 3);
    REQUIRE(q.items.size() == 1);
    CHECK(q.items[0].item.starts_with("bounty_seal_"));
  }
  CHECK(boards == with);
}

TEST_CASE("a contract moves only with a group at the kill, and is paid once a week", "[quests][weekly][zone]") {
  Company f;
  const QuestDef& q = *f.c.find_quest("contract_redrock_mines");
  const std::string offer = "offer:" + q.id, accept = "accept:" + q.id, complete = "complete:" + q.id;
  for (const EntityId p : {f.a, f.b, f.alone}) {
    f.zone->npc_talk(p, f.clerk, f.sink);
    REQUIRE(f.option(p, offer));
    CHECK(f.sink.last<proto::NpcDialog>(p)->text.find("contracts in ") != std::string::npos);
    f.zone->npc_choose(p, f.clerk, offer, f.sink);
    CHECK(f.sink.last<proto::NpcDialog>(p)->text.find("2 or more of your group") != std::string::npos);
    f.zone->npc_choose(p, f.clerk, accept, f.sink);
    REQUIRE(f.zone->find(p)->quests.find(q.id));
  }
  f.tick();
  CHECK(f.sink.last<proto::QuestJournal>(f.a)->quests.at(0).group == 2);
  const auto count = [&](EntityId p) { return f.zone->find(p)->quests.find(q.id)->count; };
  f.kill(q.steps[0].mobs.front(), f.alone);
  CHECK(count(f.alone) == 0);
  CHECK(f.sink.chat_count(f.alone, "this does not count, it takes 2 of a group") == 1);
  f.kill("redrock_ogre", f.alone);  // not one it wants: nothing to say
  CHECK(f.sink.chat_count(f.alone, "this does not count") == 1);
  f.kill(q.steps[0].mobs.front(), f.a);
  CHECK(count(f.a) == 1);
  CHECK(count(f.b) == 1);
  f.zone->find(f.b)->pos = {400, 0, 400};  // out of reach: Anna is as good as alone
  f.kill(q.steps[0].mobs.front(), f.a);
  CHECK(count(f.a) == 1);
  // Nor does the one who strikes the blow count from afar; but a quest of their own moves all the same.
  {
    const QuestDef* own = nullptr;
    for (const QuestDef& d : f.c.quests)
      if (!own && !d.weekly && d.group == 1 && !d.steps.empty() && d.steps[0].type == QuestStepType::Kill && d.steps[0].count > 1 &&
          std::find(d.steps[0].mobs.begin(), d.steps[0].mobs.end(), q.steps[0].mobs.front()) != d.steps[0].mobs.end())
        own = &d;
    REQUIRE(own);
    f.zone->find(f.a)->quests.accept(*own);
    const EntityId m = f.zone->spawn_mob(zt::mob(q.steps[0].mobs.front().c_str()), {400, 0, 401});
    f.tick();
    AbilityDef bane;
    bane.id = bane.name = bane.stack_group = "test_bane";
    bane.target = TargetType::Enemy;
    EffectDef burn;
    burn.type = EffectType::Dot;
    burn.base = 90000;
    burn.duration = 12;
    burn.tick = 1;
    bane.effects.push_back(burn);
    f.zone->force_effect(m, bane, 27, f.sink, f.a);
    f.tick(60);
    REQUIRE((!f.zone->find_mob(m) || !f.zone->find_mob(m)->alive()));
    CHECK(count(f.a) == 1);
    CHECK(count(f.b) == 1);
    CHECK(f.zone->find(f.a)->quests.find(own->id)->count == 1);
  }
  f.zone->find(f.b)->pos = {1, 0, 0};
  for (const auto& s : q.steps)
    for (int i = 0; i < s.count; ++i) f.kill(s.mobs.front(), f.a);
  for (const EntityId p : {f.a, f.b}) {
    f.zone->npc_choose(p, f.clerk, complete, f.sink);
    CHECK(f.zone->carried(*f.zone->find(p), "bounty_seal_copper") == q.items[0].count);
    CHECK(f.zone->find(p)->quests.contracts() == 1);
    f.zone->npc_talk(p, f.clerk, f.sink);
    const auto d = f.sink.last<proto::NpcDialog>(p);
    CHECK(std::any_of(d->options.begin(), d->options.end(), [](const auto& o) { return o.label.starts_with("[Done this week]"); }));
    f.zone->npc_choose(p, f.clerk, accept, f.sink);
    CHECK_FALSE(f.zone->find(p)->quests.find(q.id));
  }
  f.tick();
  CHECK(f.sink.chat_count(f.a, "You have earned a title: Anna the Contractor") == 1);
  CHECK(f.sink.chat_count(f.a, "You have earned a title: Anna the Strike-Breaker") == 1);  // the foreman was the last of it
  CHECK(f.sink.chat_count(f.alone, "You have earned a title") == 0);
  f.zone->set_wall_clock(f.now + 7 * kDay);
  f.zone->npc_choose(f.a, f.clerk, accept, f.sink);
  CHECK(f.zone->find(f.a)->quests.find(q.id));
}

TEST_CASE("what each kind of title asks for", "[titles]") {
  QuestBook b;
  CHECK(title_earned(title("seasoned"), b, 20));
  CHECK_FALSE(title_earned(title("seasoned"), b, 19));
  CHECK_FALSE(title_earned(title("fang_taker"), b, 60));
  CHECK(b.slay("mirefang"));
  CHECK_FALSE(b.slay("mirefang"));
  CHECK(title_earned(title("fang_taker"), b, 1));
  CHECK_FALSE(title_earned(title("deep_delver"), b, 60));
  for (const auto& id : title("deep_delver").slain) b.slay(id);
  CHECK(title_earned(title("deep_delver"), b, 60));
  // All of one giver's, or any one of several.
  std::string done;
  for (const auto& id : title("road_warden").quests) {
    CHECK_FALSE(title_earned(title("road_warden"), QuestBook::from_json(R"({"done":[)" + done + "]}"), 60));
    done += (done.empty() ? "\"" : ",\"") + id + "\"";
  }
  CHECK(title_earned(title("road_warden"), QuestBook::from_json(R"({"done":[)" + done + "]}"), 1));
  CHECK_FALSE(title_earned(title("heir"), b, 60));
  CHECK(title_earned(title("heir"), QuestBook::from_json(R"({"done":["epic_monk_3"]})"), 1));
}

TEST_CASE("the shipped titles: every boss and every outpost's giver has one, and no two are alike", "[titles][content]") {
  std::set<std::string> texts;
  std::set<std::string> slain;
  for (const auto& t : content().titles) {
    CHECK(texts.insert(t.text).second);
    if (t.slain.size() == 1) slain.insert(t.slain[0]);
    if (t.id == "long_way_in") slain.insert(t.slain.begin(), t.slain.end());  // (Phase 85: those on the way through a raid, together)
    // Whoever sees it on a plate reads it after a name.
    CHECK((t.text.starts_with("the ") || t.text.starts_with("of ")));
  }
  for (const auto& m : content().mobs)
    if (m.boss) CHECK(slain.contains(m.id));
  CHECK(content().titles.size() >= 20);
}

TEST_CASE("a title for doing something often comes as it is done", "[titles][zone]") {
  Content c = content();
  TitleDef d;
  d.id = "ratter";
  d.text = "the Ratter";
  d.how = "Slay 2 creatures.";
  d.tally = "kill";
  d.count = 2;
  c.titles.push_back(d);
  Zone zone(test_zone(), c, kDt, 65);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId a = zone.add_player(at(0, 0, "Asha", 19));
  zone.tick(++t, sink);
  for (int kills = 1; kills <= 3; ++kills) {
    sink.clear();
    MobDef rat = *c.find_mob("ember_rat");
    const EntityId id = zone.spawn_mob(rat, {1, 0, 0});
    for (int i = 0; i < 20 * 30 && zone.find_mob(id) && zone.find_mob(id)->alive(); ++i) {
      MobEntity* m = zone.find_mob(id);
      m->hp = 1;
      PlayerEntity* p = zone.find(a);
      p->pos = {m->pos.x + 1.0f, 0, m->pos.z};
      p->yaw = 1.5708f;
      if (p->target != id) zone.set_target(a, id, sink);
      if (!p->auto_attack) zone.set_auto_attack(a, true, sink);
      zone.tick(++t, sink);
    }
    REQUIRE(zone.find(a)->quests.deeds().count("kill") == kills);
    zone.tick(++t, sink);
    CHECK(sink.chat_count(a, "You have earned a title: Asha the Ratter") == (kills == 2 ? 1 : 0));
    CHECK(sink.all<proto::TitleList>(a).size() == (kills == 2 ? 1u : 0u));  // (the whole list, only when there is news)
  }
}

TEST_CASE("a title is earned, chosen, seen by others, kept, and lost with what earned it", "[titles][zone]") {
  Zone zone(test_zone(), content(), kDt, 61);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto tick = [&] { zone.tick(++t, sink); };
  const EntityId a = zone.add_player(at(0, 0, "Asha", 19));
  const EntityId b = zone.add_player(at(2, 0, "Bram", 19));
  tick();
  auto list = sink.last<proto::TitleList>(a);
  REQUIRE(list);
  CHECK(list->titles.size() == content().titles.size());
  CHECK(list->chosen.empty());
  CHECK(std::none_of(list->titles.begin(), list->titles.end(), [](const auto& x) { return x.earned; }));
  zone.title_choose(a, "seasoned", sink);
  CHECK(sink.chat_count(a, "You have not earned that title.") == 1);
  zone.title_choose(a, "no such title", sink);
  CHECK(sink.chat_count(a, "You have not earned that title.") == 2);
  CHECK(zone.title_of(*zone.find(a)).empty());

  zone.gm_set_level(a, 20, sink);
  tick();
  CHECK(sink.chat_count(a, "You have earned a title: Asha the Seasoned") == 1);
  zone.title_command(a, "SEASONED", sink);  // with or without its "the", in any case
  CHECK(sink.chat_count(a, "You are now known as Asha the Seasoned.") == 1);
  tick();
  CHECK(sink.last<proto::TitleList>(a)->chosen == "seasoned");
  const auto seen = sink.last<proto::EntitySpawn>(b);
  REQUIRE(seen);
  CHECK(seen->entity_id == a);
  CHECK(seen->title == "the Seasoned");
  CHECK(QuestBook::from_json(zone.find(a)->quests.to_json()).title() == "seasoned");
  sink.clear();
  zone.title_choose(a, "seasoned", sink);  // already: nothing is sent
  CHECK(sink.packets.empty());

  // One who comes in with some already is not told of them again.
  ZonePlayerInit init = at(4, 0, "Cato", 45);
  init.quests = R"({"slain":["mirefang"],"title":"fang_taker"})";
  const EntityId c = zone.add_player(init);
  tick();
  CHECK(sink.chat_count(c, "You have earned a title") == 0);
  CHECK(sink.last<proto::TitleList>(c)->chosen == "fang_taker");
  zone.title_command(c, "", sink);
  CHECK(sink.chat_count(c, "Cato the Fang-Taker  (chosen)") == 1);
  CHECK(sink.chat_count(c, "Cato the Proven") == 1);
  zone.title_command(c, "the unheard-of", sink);
  CHECK(sink.chat_count(c, "There is no such title.") == 1);
  zone.title_command(c, "off", sink);
  CHECK(zone.title_of(*zone.find(c)).empty());

  // A level lost takes its title off the plate (and gives it back with the level).
  zone.gm_set_level(a, 19, sink);
  tick();
  CHECK(zone.title_of(*zone.find(a)).empty());
  CHECK(sink.last<proto::TitleList>(a)->chosen.empty());
  CHECK(sink.last<proto::EntitySpawn>(b)->title.empty());
  zone.gm_set_level(a, 20, sink);
  tick();
  CHECK(zone.title_of(*zone.find(a)) == "the Seasoned");
  CHECK(sink.last<proto::EntitySpawn>(b)->title == "the Seasoned");
}
