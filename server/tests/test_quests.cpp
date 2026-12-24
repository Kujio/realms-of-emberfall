// Phase 6e: the quest book (pure), the shipped quests and epic chains, and quests played through a
// zone: dialogue, accepting, kill credit, quest items that drop only while needed, deliveries,
// rewards, abandoning, and progress that survives a save.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <string>

#include "zone_support.hpp"

using namespace zt;

namespace {

QuestDef kill_quest(const char* id, const char* mob, int count) {
  QuestDef q;
  q.id = id;
  q.name = id;
  q.giver = "giver";
  q.level = 5;
  q.min_level = 3;
  QuestStepDef s;
  s.type = QuestStepType::Kill;
  s.mobs = {mob};
  s.count = count;
  s.text = "kill";
  q.steps.push_back(s);
  return q;
}

}  // namespace

TEST_CASE("quest book: refusals, kills, collecting, talking, turning in, saving", "[quests]") {
  QuestBook b;
  QuestDef q = kill_quest("rats", "ember_rat", 2);
  CHECK(b.can_accept(q, 2, "warrior") == QuestRefusal::Level);
  QuestDef young = q;
  young.id = "young";
  young.prereqs = {"rats"};
  CHECK(b.can_accept(young, 2, "warrior") == QuestRefusal::Prereq);  // prerequisites before level
  QuestDef epic = q;
  epic.id = "epic";
  epic.classes = {"wizard"};
  CHECK(b.can_accept(epic, 10, "warrior") == QuestRefusal::Class);
  QuestDef chained = q;
  chained.id = "chained";
  chained.prereqs = {"rats"};
  CHECK(b.can_accept(chained, 10, "warrior") == QuestRefusal::Prereq);
  REQUIRE(b.can_accept(q, 5, "warrior") == QuestRefusal::None);
  REQUIRE(b.accept(q));
  CHECK(b.can_accept(q, 5, "warrior") == QuestRefusal::Active);
  const std::vector<const QuestDef*> defs{&q};
  CHECK(b.on_kill(defs, "dusk_beetle").empty());
  CHECK(b.on_kill(defs, "ember_rat").size() == 1);
  CHECK_FALSE(b.ready(q));
  b.on_kill(defs, "ember_rat");
  CHECK(b.ready(q));
  b.on_kill(defs, "ember_rat");  // a finished step takes no more
  CHECK(b.find("rats")->step == 1);
  REQUIRE(b.complete(q));
  CHECK(b.is_done("rats"));
  CHECK(b.can_accept(q, 5, "warrior") == QuestRefusal::Done);
  CHECK(b.can_accept(chained, 10, "warrior") == QuestRefusal::None);

  // Collect, then a delivery that needs the item.
  QuestDef fetch;
  fetch.id = "fetch";
  QuestStepDef c;
  c.type = QuestStepType::Collect;
  c.item = "rat_whisker";
  c.count = 3;
  c.text = "collect";
  QuestStepDef t;
  t.type = QuestStepType::Talk;
  t.npc = "bob";
  t.item = "sealed_letter";
  t.text = "deliver";
  fetch.steps = {c, t};
  REQUIRE(b.accept(fetch));
  CHECK_FALSE(b.try_collect(fetch, 2));
  CHECK(b.try_collect(fetch, 3));
  CHECK_FALSE(b.try_talk(fetch, "alice", true));
  CHECK_FALSE(b.try_talk(fetch, "bob", false));
  CHECK(b.try_talk(fetch, "bob", true));
  CHECK(b.ready(fetch));

  // Round trip, and garbage in.
  const QuestBook back = QuestBook::from_json(b.to_json());
  REQUIRE(back.find("fetch"));
  CHECK(back.find("fetch")->step == 2);
  CHECK(back.is_done("rats"));
  CHECK(QuestBook::from_json("not json").active().empty());
  CHECK(QuestBook::from_json(R"({"active":[{"id":7},{"id":"x","step":-5}],"done":[1,"y"]})").find("x")->step == 0);
  CHECK(QuestBook::from_json(R"({"active":[{"id":7},{"id":"x","step":-5}],"done":[1,"y"]})").is_done("y"));
  // A full book refuses more.
  QuestBook full;
  for (std::size_t i = 0; i < QuestBook::kMaxActive; ++i) {
    QuestDef f = kill_quest(("f" + std::to_string(i)).c_str(), "ember_rat", 1);
    REQUIRE(full.accept(f));
  }
  CHECK(full.can_accept(kill_quest("one_more", "ember_rat", 1), 10, "warrior") == QuestRefusal::Full);
  CHECK(quest_xp(0.5, 1000) == 500);
  CHECK(quest_xp(-1.0, 1000) == 0);
}

TEST_CASE("shipped quests: 30+, givers in the world, an epic chain per class ending in its weapon", "[quests][content]") {
  const Content& c = content();
  int regular = 0;
  std::set<std::string> boss_quests;
  for (const auto& q : c.quests) {
    INFO(q.id);
    const NpcDef* g = c.find_npc(q.giver);
    REQUIRE(g);
    CHECK(c.find_zone(g->zone));
    if (!q.epic) ++regular;
    for (const auto& s : q.steps)
      if (s.type == QuestStepType::Kill)
        for (const auto& m : s.mobs) {
          // Every mob a quest asks for spawns somewhere.
          bool spawns = false;
          for (const auto& z : c.zones)
            for (const auto& sp : z.spawns) spawns = spawns || sp.mob == m || sp.rare == m;
          CHECK(spawns);
          if (const MobDef* md = c.find_mob(m); md && md->boss) boss_quests.insert(m);
        }
  }
  CHECK(regular >= 30);
  CHECK(boss_quests.size() >= 8);  // most dungeon bosses have a quest
  for (const auto& cl : c.classes) {
    INFO(cl.id);
    const QuestDef* last = nullptr;
    for (const auto& q : c.quests)
      if (q.epic && q.classes.size() == 1 && q.classes[0] == cl.id && !q.items.empty()) last = &q;
    REQUIRE(last);
    CHECK(last->prereqs.size() == 1);
    const ItemDef* weapon = c.find_item(last->items.front().item);
    REQUIRE(weapon);
    CHECK(weapon->rarity == "epic");
    CHECK(weapon->req_level >= 46);
    CHECK(weapon->req_level <= 50);
    CHECK(weapon->classes == std::vector<std::string>{cl.id});
    // The class can wear it.
    CHECK(std::find(cl.weapons.begin(), cl.weapons.end(), weapon->weapon) != cl.weapons.end());
    // And the chain can be walked back to a quest with no prerequisites.
    const QuestDef* q = last;
    int depth = 0;
    while (q && !q->prereqs.empty() && depth < 10) {
      q = c.find_quest(q->prereqs.front());
      ++depth;
    }
    CHECK(depth >= 2);
    REQUIRE(q);
    CHECK(q->prereqs.empty());  // it reached a real first quest, not a loop or a missing link
  }
}

namespace {

// A zone with every quest giver of the shipped content standing beside the player.
struct QuestTown {
  Content c = content();
  std::unique_ptr<Zone> zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId p = 0;

  explicit QuestTown(int level = 10) {
    for (auto& n : c.npcs)
      if (n.role == "questgiver") {
        n.zone = "test";
        n.x = 3.0f;
        n.z = 0.0f;
      }
    zone = std::make_unique<Zone>(test_zone(), c, kDt, 41);
    p = zone->add_player(as_class(at(0, 0, "Questor", level), "warrior"));
    tick();
  }
  void tick(int n = 1) {
    for (int i = 0; i < n; ++i) zone->tick(++t, sink);
  }
  EntityId npc(const char* id) {
    EntityId out = 0;
    zone->for_each_npc([&](const NpcEntity& e) {
      if (e.def->id == id) out = e.id;
    });
    return out;
  }
  bool option(const char* key) {
    auto d = sink.last<proto::NpcDialog>(p);
    if (!d) return false;
    for (const auto& o : d->options)
      if (o.key == key) return true;
    return false;
  }
  // Kills one mob of this id next to the player, credited to them.
  void kill(const char* mob_id) {
    const EntityId m = zone->spawn_mob(zt::mob(mob_id), {1.5f, 0, 0});
    tick();
    zone->find_mob(m)->damage_by.emplace_back(zone->find(p)->char_id, 1);
    AbilityDef root;
    root.id = root.name = root.stack_group = "test_root";
    root.target = TargetType::Enemy;
    EffectDef held;
    held.type = EffectType::Root;
    held.duration = 600;
    root.effects.push_back(held);
    zone->force_effect(m, root, 60, sink);
    zone->set_target(p, m, sink);
    zone->set_auto_attack(p, true, sink);
    for (int i = 0; i < 3000 && zone->find_mob(m) && zone->find_mob(m)->alive(); ++i) {
      zone->find_mob(m)->hp = 1;
      zone->find(p)->hp = zone->find(p)->stats.max_hp;
      tick();
    }
    REQUIRE((!zone->find_mob(m) || !zone->find_mob(m)->alive()));
  }
};

}  // namespace

TEST_CASE("a kill quest from offer to reward", "[quests][zone]") {
  QuestTown town(5);
  const EntityId brack = town.npc("captain_brack");
  REQUIRE(brack);
  town.zone->npc_talk(town.p, brack, town.sink);
  REQUIRE(town.option("offer:emberglade_vermin"));
  CHECK_FALSE(town.option("offer:the_rattle_king"));  // needs warren_bones first
  town.zone->npc_choose(town.p, brack, "offer:emberglade_vermin", town.sink);
  REQUIRE(town.option("accept:emberglade_vermin"));
  town.zone->npc_choose(town.p, brack, "accept:emberglade_vermin", town.sink);
  CHECK(town.sink.chat_count(town.p, "You have accepted the quest: Vermin in the Glade.") == 1);
  const QuestDef* q = town.c.find_quest("emberglade_vermin");
  REQUIRE(q);
  town.tick();
  auto j = town.sink.last<proto::QuestJournal>(town.p);
  REQUIRE(j);
  REQUIRE(j->quests.size() == 1);
  CHECK(j->quests[0].need == static_cast<std::uint16_t>(q->steps[0].count));
  // Turning in early: not offered.
  town.zone->npc_talk(town.p, brack, town.sink);
  CHECK(town.option("status:emberglade_vermin"));
  CHECK_FALSE(town.option("complete:emberglade_vermin"));
  const auto xp_before = town.zone->find(town.p)->xp;
  const auto coin_before = town.zone->find(town.p)->coin;
  const int watch_before = town.zone->standing(*town.zone->find(town.p), "emberhold_watch");
  for (int i = 0; i < q->steps[0].count; ++i) town.kill(q->steps[0].mobs.front().c_str());
  town.tick();
  CHECK(town.sink.last<proto::QuestJournal>(town.p)->quests[0].ready);
  town.zone->npc_talk(town.p, brack, town.sink);
  REQUIRE(town.option("complete:emberglade_vermin"));
  town.zone->npc_choose(town.p, brack, "complete:emberglade_vermin", town.sink);
  CHECK(town.sink.chat_count(town.p, "You have completed the quest: Vermin in the Glade!") == 1);
  CHECK(town.zone->find(town.p)->xp > xp_before);
  CHECK(town.zone->find(town.p)->coin >= coin_before + static_cast<std::uint64_t>(q->coin));
  CHECK(town.zone->standing(*town.zone->find(town.p), "emberhold_watch") > watch_before);
  CHECK(town.zone->find(town.p)->quests.is_done("emberglade_vermin"));
  town.zone->npc_talk(town.p, brack, town.sink);
  CHECK_FALSE(town.option("offer:emberglade_vermin"));  // done once
}

TEST_CASE("a delivery chain: the giver hands over a letter, and the next NPC takes it", "[quests][zone]") {
  QuestTown town(5);
  const EntityId wenlow = town.npc("scholar_wenlow");
  const EntityId mirrin = town.npc("elder_mirrin");
  REQUIRE(wenlow);
  REQUIRE(mirrin);
  town.zone->npc_choose(town.p, wenlow, "accept:letter_to_thornwood", town.sink);
  CHECK(town.zone->carried(*town.zone->find(town.p), "sealed_letter") == 1);
  town.zone->npc_talk(town.p, mirrin, town.sink);  // the delivery: the letter is taken
  CHECK(town.zone->carried(*town.zone->find(town.p), "sealed_letter") == 0);
  REQUIRE(town.option("complete:letter_to_thornwood"));
  town.zone->npc_choose(town.p, mirrin, "complete:letter_to_thornwood", town.sink);
  CHECK(town.zone->find(town.p)->quests.is_done("letter_to_thornwood"));
  // The next link of the chain opens at Mirrin.
  town.zone->npc_talk(town.p, mirrin, town.sink);
  CHECK(town.option("offer:reply_from_thornwood"));
}

TEST_CASE("quest items drop only while needed, and abandoning forgets the quest", "[quests][zone]") {
  QuestTown town(14);
  const QuestDef* q = town.c.find_quest("fen_idols");
  REQUIRE(q);
  const QuestStepDef& s = q->steps[0];
  REQUIRE_FALSE(s.drops_from.empty());
  // Before accepting: no idols, however many die.
  for (int i = 0; i < 6; ++i) town.kill(s.drops_from.front().c_str());
  CHECK(town.zone->carried(*town.zone->find(town.p), s.item) == 0);
  const EntityId orla = town.npc("fenwatcher_orla");
  town.zone->npc_choose(town.p, orla, "accept:fen_idols", town.sink);
  for (int i = 0; i < 60 && town.zone->carried(*town.zone->find(town.p), s.item) < s.count; ++i) town.kill(s.drops_from.front().c_str());
  CHECK(town.zone->carried(*town.zone->find(town.p), s.item) == s.count);
  // No more once enough are carried.
  for (int i = 0; i < 6; ++i) town.kill(s.drops_from.front().c_str());
  CHECK(town.zone->carried(*town.zone->find(town.p), s.item) == s.count);
  town.zone->npc_talk(town.p, orla, town.sink);
  REQUIRE(town.option("complete:fen_idols"));
  CHECK(town.zone->carried(*town.zone->find(town.p), s.item) == 0);  // handed over
  // Abandon: a fresh quest, then gone from the journal.
  town.zone->npc_choose(town.p, orla, "accept:fen_mirefolk", town.sink);
  REQUIRE(town.zone->find(town.p)->quests.find("fen_mirefolk"));
  town.zone->quest_abandon(town.p, "fen_mirefolk", town.sink);
  CHECK_FALSE(town.zone->find(town.p)->quests.find("fen_mirefolk"));
}

TEST_CASE("an epic chain is refused to other classes and to the too-young", "[quests][zone]") {
  QuestTown town(30);
  const EntityId hagen = town.npc("epic_warlord_hagen");
  REQUIRE(hagen);
  town.zone->npc_talk(town.p, hagen, town.sink);
  CHECK_FALSE(town.option("offer:epic_warrior_1"));  // level 30: not yet, not even a hint
  QuestTown vet(44);
  vet.zone->npc_talk(vet.p, vet.npc("epic_warlord_hagen"), vet.sink);
  CHECK(vet.option("offer:epic_warrior_1"));
  vet.zone->npc_talk(vet.p, vet.npc("epic_archmagus_quill"), vet.sink);
  CHECK_FALSE(vet.option("offer:epic_wizard_1"));  // a warrior is no wizard
}

TEST_CASE("a repeatable quest cannot be a prerequisite (it never counts as done)", "[quests][content]") {
  auto d = read_content_docs(EF_CONTENT_DIR);
  auto& qs = d.quests["quests"];
  qs[0]["repeatable"] = true;
  qs[1]["prereqs"] = nlohmann::json::array({qs[0]["id"]});
  std::string msg;
  try {
    (void)parse_content(d);
  } catch (const ContentError& e) {
    msg = e.what();
  }
  CHECK(msg.find("is repeatable, which never counts as done") != std::string::npos);
}

// Phase 19 (audit M11): abandoning an errand hands back what its giver gave, so accepting and abandoning
// again cannot mint copies.
TEST_CASE("abandoning a quest hands back what its giver gave", "[quests][zone][audit]") {
  QuestTown town(5);
  const EntityId wenlow = town.npc("scholar_wenlow");
  REQUIRE(wenlow);
  for (int round = 0; round < 3; ++round) {
    town.zone->npc_choose(town.p, wenlow, "accept:letter_to_thornwood", town.sink);
    CHECK(town.zone->carried(*town.zone->find(town.p), "sealed_letter") == 1);
    town.zone->quest_abandon(town.p, "letter_to_thornwood", town.sink);
    CHECK(town.zone->carried(*town.zone->find(town.p), "sealed_letter") == 0);  // never piles up
  }
  // Banked first: it is taken from the bank (PR #13 review).
  town.zone->npc_choose(town.p, wenlow, "accept:letter_to_thornwood", town.sink);
  Inventory& inv = town.zone->find(town.p)->inv;
  for (auto& st : inv.general)
    if (st.item_id == "sealed_letter") std::swap(st, inv.bank[0]);
  REQUIRE(inv.bank[0].item_id == "sealed_letter");
  town.zone->quest_abandon(town.p, "letter_to_thornwood", town.sink);
  CHECK(inv.bank[0].empty());
  CHECK(town.zone->carried(*town.zone->find(town.p), "sealed_letter") == 0);
}

// ------------------------------------------------------------------ Phase 59: bounties and rewards to choose from

namespace {

constexpr std::int64_t kDay = 86400;

QuestDef daily_quest(const char* id, const char* giver) {
  QuestDef q = kill_quest(id, "ember_rat", 1);
  q.giver = giver;
  q.daily = q.repeatable = true;
  return q;
}

// Accepts, does and turns in `q` on `day`; false if any of it was refused.
bool do_daily(QuestBook& b, const QuestDef& q, std::int64_t day) {
  if (b.can_accept(q, 10, "warrior", day) != QuestRefusal::None || !b.accept(q)) return false;
  b.on_kill({&q}, "ember_rat");
  return b.complete(q, day);
}

}  // namespace

TEST_CASE("a daily quest can be done once a day, and the book remembers across a save", "[quests][daily]") {
  const QuestDef q = daily_quest("rats", "clerk");
  const QuestDef other = daily_quest("bats", "clerk");
  QuestBook b;
  REQUIRE(do_daily(b, q, 100));
  CHECK_FALSE(b.is_done("rats"));  // never among the finished ones
  CHECK(b.done().empty());
  CHECK(b.can_accept(q, 10, "warrior", 100) == QuestRefusal::Today);
  CHECK(b.can_accept(q, 10, "warrior", 99) == QuestRefusal::Today);  // a clock set back gives no second go
  CHECK(b.can_accept(other, 10, "warrior", 100) == QuestRefusal::None);
  QuestBook back = QuestBook::from_json(b.to_json());
  CHECK(back.done_on("rats", 100));
  CHECK(back.can_accept(q, 10, "warrior", 100) == QuestRefusal::Today);
  CHECK(back.can_accept(q, 10, "warrior", 101) == QuestRefusal::None);
  // Taken yesterday, turned in today: today's is used up.
  REQUIRE(back.accept(q));
  back.on_kill({&q}, "ember_rat");
  REQUIRE(back.complete(q, 102));
  CHECK(back.can_accept(q, 10, "warrior", 102) == QuestRefusal::Today);
  // Another day's are forgotten once a later one is done, and a day gone by stays closed: to this one, to others, and to
  // one already in hand.
  REQUIRE(back.can_accept(q, 10, "warrior", 103) == QuestRefusal::None);
  REQUIRE(back.accept(q));
  back.on_kill({&q}, "ember_rat");
  CHECK_FALSE(back.complete(q, 102));
  CHECK(back.ready(q));  // kept, for a later day
  REQUIRE(do_daily(back, other, 103));
  CHECK(back.can_accept(other, 10, "warrior", 102) == QuestRefusal::Today);
  CHECK(QuestBook::from_json(back.to_json()).done_on("never_done", 102));
  CHECK_FALSE(back.complete(q, 102));
  REQUIRE(back.abandon("rats"));
  CHECK(back.to_json().find("rats") == std::string::npos);
  // However many there are, none is done without being remembered.
  QuestBook busy;
  for (int i = 0; i < 300; ++i) {
    const QuestDef d = daily_quest(("b" + std::to_string(i)).c_str(), "clerk");
    REQUIRE(do_daily(busy, d, 7));
    REQUIRE(busy.done_on(d.id, 7));
  }
  CHECK(QuestBook::from_json(busy.to_json()).done_on("b299", 7));
  // A book with none says nothing about them, and garbage is dropped.
  CHECK(QuestBook{}.to_json().find("daily") == std::string::npos);
  const QuestBook odd = QuestBook::from_json(R"({"daily":{"":5,"a":"x","b":1.5,"c":7}})");
  CHECK(odd.done_on("c", 7));
  CHECK_FALSE(odd.done_on("a", 7));
  CHECK_FALSE(odd.done_on("b", 7));
  CHECK_FALSE(QuestBook::from_json(R"({"daily":[1,2]})").done_on("c", 0));
}

TEST_CASE("quest days turn at the reset hour, before 1970 too", "[quests][daily]") {
  CHECK(quest_day(8 * 3600 - 1, 8) == -1);
  CHECK(quest_day(8 * 3600, 8) == 0);
  CHECK(quest_day(8 * 3600 + kDay - 1, 8) == 0);
  CHECK(quest_day(8 * 3600 + kDay, 8) == 1);
  CHECK(quest_day(-1, 0) == -1);
  CHECK(quest_day_left(8 * 3600 - 1, 8) == 1);
  CHECK(quest_day_left(8 * 3600, 8) == kDay);
  CHECK(quest_day_left(-1, 0) == 1);
}

TEST_CASE("a giver's dailies come round in turn, a few a day", "[quests][daily]") {
  std::vector<QuestDef> quests;
  for (int i = 0; i < 7; ++i) quests.push_back(daily_quest(("d" + std::to_string(i)).c_str(), "clerk"));
  quests.push_back(kill_quest("plain", "ember_rat", 1));
  quests.back().giver = "clerk";
  quests.push_back(daily_quest("elsewhere", "other"));
  std::map<std::string, int> seen;
  for (std::int64_t day = -3; day < 4; ++day) {  // seven days running
    const auto up = daily_offers(quests, "clerk", day, 3);
    REQUIRE(up.size() == 3);
    CHECK(std::set<const QuestDef*>(up.begin(), up.end()).size() == 3);
    CHECK(up == daily_offers(quests, "clerk", day, 3));  // the same for everyone, all day
    CHECK(up != daily_offers(quests, "clerk", day + 1, 3));
    for (const auto* q : up) ++seen[q->id];
  }
  CHECK(seen.size() == 7);  // every one of them, equally often
  for (const auto& [id, n] : seen) CHECK(n == 3);
  CHECK(daily_offers(quests, "other", 5, 3).size() == 1);
  CHECK(daily_offers(quests, "nobody", 5, 3).empty());
}

TEST_CASE("the shipped boards: full, paid in seals that buy something every class can use", "[quests][daily][content]") {
  const Content& c = content();
  std::map<std::string, std::vector<const QuestDef*>> boards;
  std::set<std::string> paid;
  for (const auto& q : c.quests)
    if (q.daily) {
      INFO(q.id);
      boards[q.giver].push_back(&q);
      CHECK(q.repeatable);
      REQUIRE(q.items.size() == 1);
      const ItemDef* seal = c.find_item(q.items[0].item);
      REQUIRE(seal);
      CHECK(seal->no_trade);
      paid.insert(seal->id);
    }
  CHECK(boards.size() == 8);
  CHECK(paid.size() == 3);
  for (const auto& [giver, pool] : boards) {
    INFO(giver);
    CHECK(static_cast<int>(pool.size()) > c.rules.quests.daily_offers);  // so that the board changes
    // The clerk takes back the seal they pay.
    CHECK(std::any_of(c.quests.begin(), c.quests.end(), [&, g = giver, seal = pool.front()->items[0].item](const QuestDef& q) {
      return q.giver == g && q.repeatable && !q.daily && !q.choices.empty() && q.steps.size() == 1 && q.steps[0].item == seal;
    }));
  }
  int with_choice = 0;
  for (const auto& q : c.quests) {
    if (q.choices.empty()) continue;
    if (std::all_of(q.choices.begin(), q.choices.end(), [&](const std::string& id) { return c.find_item(id)->kind == "keepsake"; })) continue;  // (for a companion)
    ++with_choice;
    for (const auto& cl : c.classes) {
      if (!q.classes.empty() && std::find(q.classes.begin(), q.classes.end(), cl.id) == q.classes.end()) continue;
      INFO(q.id << " for a " << cl.id);
      bool any = false;
      for (const auto& r : c.races)
        for (const auto& id : q.choices) any = any || usable_by(*c.find_item(id), r, cl);
      CHECK(any);
    }
  }
  CHECK(with_choice >= 30);
}

TEST_CASE("quests for every level from 20 to 60, and every outdoor zone past the starters has a camp", "[quests][content]") {
  const Content& c = content();
  for (int band = 20; band < 60; band += 5) {
    INFO("levels " << band << " to " << band + 5);
    int n = 0;
    for (const auto& q : c.quests)
      if (!q.epic && !q.repeatable && q.level >= band && q.level <= band + 5) ++n;
    CHECK(n >= 6);
  }
  for (const auto& z : c.zones) {
    if (z.kind != "outdoor" || z.level_min < 8) continue;
    INFO(z.id);
    std::set<std::string> roles;
    for (const auto& n : c.npcs)
      if (n.zone == z.id) roles.insert(n.role);
    CHECK(roles.contains("binder"));
    CHECK(roles.contains("vendor"));
    CHECK(roles.contains("questgiver"));
  }
}

TEST_CASE("a bounty from the board to its pay, once a day", "[quests][daily][zone]") {
  QuestTown town(26);
  const std::int64_t noon = 20000 * kDay + 12 * 3600;
  town.zone->set_wall_clock(noon);
  const int hour = town.c.rules.quests.daily_reset_hour;
  const EntityId clerk = town.npc("bounty_redrock");
  REQUIRE(clerk);
  // The first day on which the outlaws are up.
  std::int64_t now = noon;
  const QuestDef* q = town.c.find_quest("bounty_redrock_outlaws");
  REQUIRE(q);
  const auto up = [&] {
    const auto offers = daily_offers(town.c.quests, "bounty_redrock", quest_day(now, hour), town.c.rules.quests.daily_offers);
    return std::find(offers.begin(), offers.end(), q) != offers.end();
  };
  // A day without them first: neither shown nor to be had by asking.
  while (up()) now += kDay;
  town.zone->set_wall_clock(now);
  town.zone->npc_talk(town.p, clerk, town.sink);
  CHECK_FALSE(town.option("offer:bounty_redrock_outlaws"));
  town.zone->npc_choose(town.p, clerk, "accept:bounty_redrock_outlaws", town.sink);
  CHECK_FALSE(town.zone->find(town.p)->quests.find(q->id));
  while (!up()) now += kDay;
  town.zone->set_wall_clock(now);
  town.zone->npc_talk(town.p, clerk, town.sink);
  REQUIRE(town.option("offer:bounty_redrock_outlaws"));
  const auto board = town.sink.last<proto::NpcDialog>(town.p);
  INFO(board->text);
  CHECK(board->text.find("New bounties go up in 20h") != std::string::npos);  // noon to 8 the next day
  int shown = 0;
  for (const auto& o : board->options) shown += o.key.starts_with("offer:bounty_") ? 1 : 0;
  CHECK(shown == town.c.rules.quests.daily_offers);
  town.zone->npc_choose(town.p, clerk, "accept:bounty_redrock_outlaws", town.sink);
  REQUIRE(town.zone->find(town.p)->quests.find(q->id));
  for (int i = 0; i < q->steps[0].count; ++i) town.kill(q->steps[0].mobs.front().c_str());
  town.zone->npc_choose(town.p, clerk, "complete:bounty_redrock_outlaws", town.sink);
  CHECK(town.zone->carried(*town.zone->find(town.p), "bounty_seal_copper") == q->items[0].count);
  // Done for today: it says so, and is not given again.
  town.zone->npc_talk(town.p, clerk, town.sink);
  REQUIRE(town.option("offer:bounty_redrock_outlaws"));
  const auto d = town.sink.last<proto::NpcDialog>(town.p);
  CHECK(std::any_of(d->options.begin(), d->options.end(), [](const auto& o) { return o.label.starts_with("[Done today]"); }));
  town.zone->npc_choose(town.p, clerk, "offer:bounty_redrock_outlaws", town.sink);
  CHECK_FALSE(town.option("accept:bounty_redrock_outlaws"));
  town.zone->npc_choose(town.p, clerk, "accept:bounty_redrock_outlaws", town.sink);
  CHECK_FALSE(town.zone->find(town.p)->quests.find(q->id));
  // And up again another day.
  do now += kDay;
  while (!up());
  town.zone->set_wall_clock(now);
  town.zone->npc_choose(town.p, clerk, "accept:bounty_redrock_outlaws", town.sink);
  CHECK(town.zone->find(town.p)->quests.find(q->id));
}

TEST_CASE("seals are traded for a reward of the player's choosing, one they can use", "[quests][zone]") {
  QuestTown town(30);
  town.zone->set_wall_clock(20000 * kDay);
  const EntityId clerk = town.npc("bounty_redrock");
  const QuestDef* q = town.c.find_quest("seals_redrock");
  REQUIRE(q);
  const int price = q->steps[0].count;
  auto pay = [&](int n) { REQUIRE(town.zone->give(town.p, "bounty_seal_copper", n, town.sink)); };
  auto has = [&](const std::string& id) { return town.zone->carried(*town.zone->find(town.p), id); };
  pay(price - 1);
  town.zone->npc_choose(town.p, clerk, "accept:seals_redrock", town.sink);
  CHECK(town.option("status:seals_redrock"));  // one short: nothing taken
  CHECK(has("bounty_seal_copper") == price - 1);
  pay(3);
  town.zone->npc_talk(town.p, clerk, town.sink);
  CHECK(has("bounty_seal_copper") == 2);
  REQUIRE(town.option("complete:seals_redrock"));
  // Which one? Nothing is given before it is said, and nothing that is not on offer is.
  town.zone->npc_choose(town.p, clerk, "complete:seals_redrock", town.sink);
  for (const auto& id : q->choices) CHECK(town.option(quest_choice_key(q->id, id).c_str()));
  CHECK(town.zone->find(town.p)->quests.find(q->id));
  for (const char* bad : {"choose:seals_redrock:epic_warrior", "choose:seals_redrock:", "choose:seals_redrock", "choose::", "choose:"})
    town.zone->npc_choose(town.p, clerk, bad, town.sink);
  CHECK(town.zone->find(town.p)->quests.find(q->id));
  CHECK(has("epic_warrior") == 0);
  const std::string pick = q->choices[1];
  town.zone->npc_choose(town.p, clerk, quest_choice_key(q->id, pick), town.sink);
  CHECK(has(pick) == 1);
  CHECK(has(q->choices[0]) == 0);
  CHECK_FALSE(town.zone->find(town.p)->quests.find(q->id));
  town.zone->npc_choose(town.p, clerk, quest_choice_key(q->id, q->choices[0]), town.sink);  // not twice for one payment
  CHECK(has(q->choices[0]) == 0);
  // Again, with more seals: the one they hold is refused (there is only one), and another is given.
  pay(price);
  town.zone->npc_choose(town.p, clerk, "accept:seals_redrock", town.sink);
  town.zone->npc_choose(town.p, clerk, quest_choice_key(q->id, pick), town.sink);
  CHECK(has(pick) == 1);
  REQUIRE(town.zone->find(town.p)->quests.find(q->id));
  // Thought better of: the seals come back, once.
  const int left = has("bounty_seal_copper");
  town.zone->quest_abandon(town.p, q->id, town.sink);
  CHECK(has("bounty_seal_copper") == left + price);
  town.zone->quest_abandon(town.p, q->id, town.sink);
  CHECK(has("bounty_seal_copper") == left + price);
  town.zone->npc_choose(town.p, clerk, "accept:seals_redrock", town.sink);
  CHECK(has("bounty_seal_copper") == left);
  // With no room for them the trade stands.
  Inventory& inv = town.zone->find(town.p)->inv;
  const Inventory before = inv;
  for (auto& st : inv.general)
    if (st.empty() || st.item_id == "bounty_seal_copper") st = {pick, 1, 0};
  town.zone->quest_abandon(town.p, q->id, town.sink);
  CHECK(town.zone->find(town.p)->quests.find(q->id));
  inv = before;
  town.zone->npc_choose(town.p, clerk, quest_choice_key(q->id, q->choices[3]), town.sink);
  CHECK(has(q->choices[3]) == 1);
}

TEST_CASE("a choice shows only what the player's class can wear, and a lone one is simply given", "[quests][zone]") {
  QuestTown town(30);
  Content& c = town.c;
  QuestDef* q = nullptr;
  for (auto& it : c.quests)
    if (it.id == "redrock_orders") q = &it;
  REQUIRE(q);
  q->prereqs.clear();
  q->steps = {kill_quest("x", q->steps[0].drops_from.front().c_str(), 1).steps[0]};
  // The zone holds its own view of the content: a second one, with the quest as changed.
  Zone zone(test_zone(), c, kDt, 43);
  RecordingSink sink;
  const EntityId warrior = zone.add_player(as_class(at(0, 0, "Plated", 30), "warrior"));
  const EntityId wizard = zone.add_player(as_class(at(0, 0, "Robed", 30), "wizard"));
  std::uint32_t t = 0;
  zone.tick(++t, sink);
  EntityId imke = 0;
  zone.for_each_npc([&](const NpcEntity& e) {
    if (e.def->id == q->giver) imke = e.id;
  });
  REQUIRE(imke);
  const MobDef* dead = c.find_mob(q->steps[0].mobs.front());
  for (EntityId who : {warrior, wizard}) {
    zone.npc_choose(who, imke, "accept:redrock_orders", sink);
    REQUIRE(zone.find(who)->quests.find(q->id));
    zone.find(who)->quests.on_kill({q}, dead->id);
    zone.npc_choose(who, imke, "complete:redrock_orders", sink);
  }
  // The wizard can wear the cloth piece only, so there was nothing to ask.
  CHECK(zone.carried(*zone.find(wizard), "cloth_t4_legs") == 1);
  // The warrior is asked, about what warriors wear.
  const auto d = sink.last<proto::NpcDialog>(warrior);
  REQUIRE(d);
  std::set<std::string> offered;
  for (const auto& o : d->options)
    if (o.key.starts_with("choose:")) offered.insert(o.key.substr(std::string("choose:redrock_orders:").size()));
  std::set<std::string> can;
  const PlayerEntity& w = *zone.find(warrior);
  for (const auto& id : q->choices)
    if (usable_by(*c.find_item(id), *w.race_def, *w.class_def)) can.insert(id);
  REQUIRE(can.size() >= 2);
  CHECK(offered == can);
}

TEST_CASE("two trades for the same seals: the clerk takes them for the one the player means", "[quests][zone]") {
  const std::string seal = "bounty_seal_copper";
  const auto start = [&](QuestTown& town, int seals) {
    const EntityId clerk = town.npc("bounty_redrock");
    REQUIRE(clerk);
    for (const char* id : {"accept:seals_redrock", "accept:keepsakes_redrock"}) town.zone->npc_choose(town.p, clerk, id, town.sink);
    REQUIRE(town.zone->find(town.p)->quests.find("seals_redrock"));
    REQUIRE(town.zone->find(town.p)->quests.find("keepsakes_redrock"));
    REQUIRE(town.zone->give(town.p, seal, seals, town.sink));
    town.zone->npc_talk(town.p, clerk, town.sink);
    return clerk;
  };
  const auto seals = [&](QuestTown& town) { return town.zone->carried(*town.zone->find(town.p), seal); };
  const auto label = [](QuestTown& town, const std::string& key) {
    const auto d = town.sink.last<proto::NpcDialog>(town.p);
    for (const auto& o : d->options)
      if (o.key == key) return o.label;
    return std::string();
  };
  SECTION("not enough for both: nothing is taken for talking") {
    QuestTown town(26);
    const EntityId clerk = start(town, 12);
    CHECK(seals(town) == 12);
    CHECK(label(town, "status:seals_redrock").starts_with("[Hand over]"));
    CHECK(label(town, "status:keepsakes_redrock").starts_with("[Hand over]"));
    // Asked about, the drawer opens; the chest stays shut, with nothing left for it.
    town.zone->npc_choose(town.p, clerk, "status:keepsakes_redrock", town.sink);
    CHECK(seals(town) == 0);
    REQUIRE(town.option("choose:keepsakes_redrock:keepsake_whetstone_charm"));
    town.zone->npc_choose(town.p, clerk, "choose:keepsakes_redrock:keepsake_whetstone_charm", town.sink);
    CHECK(town.zone->carried(*town.zone->find(town.p), "keepsake_whetstone_charm") == 1);
    town.zone->npc_talk(town.p, clerk, town.sink);
    CHECK(label(town, "status:seals_redrock").starts_with("[In progress]"));
  }
  SECTION("enough for one only: that one can be had, the other says what it takes") {
    QuestTown town(26);
    const EntityId clerk = start(town, 8);
    CHECK(seals(town) == 8);
    town.zone->npc_choose(town.p, clerk, "status:keepsakes_redrock", town.sink);
    CHECK(seals(town) == 8);
    CHECK(town.sink.last<proto::NpcDialog>(town.p)->text == town.c.find_quest("keepsakes_redrock")->progress);
    town.zone->npc_choose(town.p, clerk, "status:seals_redrock", town.sink);
    CHECK(seals(town) == 0);
    CHECK(town.zone->find(town.p)->quests.ready(*town.c.find_quest("seals_redrock")));
  }
  SECTION("enough for both: both are taken, as ever") {
    QuestTown town(26);
    REQUIRE(start(town, 21));
    CHECK(seals(town) == 1);
    CHECK(town.option("complete:seals_redrock"));
    CHECK(town.option("complete:keepsakes_redrock"));
  }
  SECTION("the one just taken on has first call on them") {
    QuestTown town(26);
    const EntityId clerk = town.npc("bounty_redrock");
    town.zone->npc_choose(town.p, clerk, "accept:keepsakes_redrock", town.sink);
    REQUIRE(town.zone->give(town.p, seal, 8, town.sink));
    town.zone->npc_choose(town.p, clerk, "accept:seals_redrock", town.sink);
    CHECK(seals(town) == 0);
    CHECK(town.option("complete:seals_redrock"));
  }
}
