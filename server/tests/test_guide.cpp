// Phase 60: quest guidance (marks over the people with a quest for you or waiting for you, goals for the maps) and
// sharing a quest with the group.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>

#include "game/groups.hpp"
#include "zone_support.hpp"

using namespace zt;

namespace {

constexpr std::uint8_t kOffer = 1, kBounty = 2, kWaiting = 3;
constexpr std::uint8_t kPerson = 1, kHunt = 2, kWayOut = 3;
constexpr std::int64_t kNoon = 20000 * std::int64_t{86400} + 12 * 3600;

struct Place {
  Zone zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  explicit Place(const char* zone_id) : zone(*content().find_zone(zone_id), content(), kDt, 7) { zone.set_wall_clock(kNoon); }
  EntityId enter(const char* name, int level, float x, float z) {
    const EntityId id = zone.add_player(at(x, z, name, level));
    tick();
    return id;
  }
  void tick(int n = 1) {
    for (int i = 0; i < n; ++i) zone.tick(++t, sink);
  }
  EntityId npc(const std::string& id) {
    EntityId out = 0;
    zone.for_each_npc([&](const NpcEntity& e) {
      if (e.def->id == id) out = e.id;
    });
    return out;
  }
  proto::QuestGuide guide(EntityId p) {
    tick(21);
    const auto g = sink.last<proto::QuestGuide>(p);
    REQUIRE(g);
    return *g;
  }
  static int mark(const proto::QuestGuide& g, EntityId npc) {
    for (const auto& m : g.marks)
      if (m.npc_id == npc) return m.kind;
    return 0;
  }
  static std::vector<proto::QuestGoal> goals(const proto::QuestGuide& g, const char* quest) {
    std::vector<proto::QuestGoal> out;
    for (const auto& x : g.goals)
      if (x.quest_id == quest) out.push_back(x);
    return out;
  }
  void finish(EntityId p, const QuestDef& q) {  // its kills, as if done
    QuestBook& b = zone.find(p)->quests;
    for (const auto& s : q.steps)
      for (int i = 0; i < s.count; ++i) b.on_kill({&q}, s.mobs.front());
    zone.find(p)->journal_dirty = true;
  }
};

const QuestDef& quest(const char* id) {
  const QuestDef* q = content().find_quest(id);
  if (!q) throw std::runtime_error(std::string("no quest ") + id);
  return *q;
}

}  // namespace

TEST_CASE("the guide marks who has a quest for you, and who is waiting", "[guide][zone]") {
  const QuestDef& q = quest("emberglade_vermin");
  const NpcDef& brack = *content().find_npc(q.giver);
  Place town(brack.zone.c_str());
  const EntityId low = town.enter("Lowly", q.min_level, brack.x + 2, brack.z);
  const EntityId npc = town.npc(brack.id);
  REQUIRE(npc);
  CHECK(Place::mark(town.guide(low), npc) == kOffer);

  // Taken: nothing more from him for now, and the way to the hunting ground shows.
  town.zone.find(low)->quests.accept(q);
  town.zone.find(low)->journal_dirty = true;
  auto g = town.guide(low);
  const auto out = Place::goals(g, q.id.c_str());
  REQUIRE_FALSE(out.empty());
  if (q.zone != brack.zone) {
    REQUIRE(out.size() == 1);
    CHECK(out[0].kind == kWayOut);
    CHECK(out[0].zone == q.zone);
    CHECK(out[0].label == content().find_zone(q.zone)->name);
    const auto& lines = town.zone.def().zone_lines;
    CHECK(std::any_of(lines.begin(), lines.end(), [&](const ZoneLineDef& l) { return l.x == out[0].x && l.z == out[0].z; }));
  }

  // Done: he waits, and the goal is him.
  town.finish(low, q);
  REQUIRE(town.zone.find(low)->quests.ready(q));
  g = town.guide(low);
  CHECK(Place::mark(g, npc) == kWaiting);
  const auto back = Place::goals(g, q.id.c_str());
  REQUIRE(back.size() == 1);
  CHECK(back[0].kind == kPerson);
  CHECK(back[0].npc_id == npc);
  CHECK(back[0].label == brack.name);

  // Nothing changed: nothing is sent again.
  town.sink.clear();
  town.tick(60);
  CHECK(town.sink.all<proto::QuestGuide>(low).empty());
}

TEST_CASE("the guide shows the grounds of what a quest hunts", "[guide][zone]") {
  const QuestDef& q = quest("emberglade_vermin");
  Place wild(q.zone.c_str());
  const auto& safe = wild.zone.def().safe_spawn;
  const EntityId p = wild.enter("Hunter", q.min_level, safe.x, safe.z);
  wild.zone.find(p)->quests.accept(q);
  wild.zone.find(p)->journal_dirty = true;
  const auto goals = Place::goals(wild.guide(p), q.id.c_str());
  REQUIRE_FALSE(goals.empty());
  for (const auto& g : goals) {
    CHECK(g.kind == kHunt);
    CHECK(g.radius >= 6.0f);
    const auto& mobs = q.steps[0].mobs;
    CHECK(std::any_of(wild.zone.def().spawns.begin(), wild.zone.def().spawns.end(),
                      [&](const MobSpawn& s) { return s.x == g.x && s.z == g.z && std::find(mobs.begin(), mobs.end(), s.mob) != mobs.end(); }));
  }
}

TEST_CASE("every step of every quest leads somewhere", "[guide][content]") {
  // From the giver's own zone, each kill, collect-from-kills and talk step has a goal (made and traded goods have none).
  // Phase 82: so has what common creatures carry anyway.
  std::map<std::string, std::vector<const QuestDef*>> by_zone;
  for (const auto& q : content().quests)
    if (const NpcDef* n = content().find_npc(q.giver)) by_zone[n->zone].push_back(&q);
  for (const auto& [zone_id, quests] : by_zone) {
    Place at_home(zone_id.c_str());
    const auto& safe = at_home.zone.def().safe_spawn;
    const EntityId p = at_home.enter("Reader", 60, safe.x, safe.z);
    for (const QuestDef* q : quests)
      for (std::size_t step = 0; step <= q->steps.size(); ++step) {
        const bool talk = step < q->steps.size() && q->steps[step].type == QuestStepType::Talk;
        const bool hunt = step < q->steps.size() && (q->steps[step].type == QuestStepType::Kill || !q->steps[step].quarry().empty());
        if (step < q->steps.size() && !talk && !hunt) continue;
        if (talk && !q->steps[step].item.empty()) continue;  // (a delivery points at its receiver only while the goods are carried)
        // Whoever is seen on their rounds may be indoors at this hour.
        const NpcDef* who = content().find_npc(talk ? q->steps[step].npc : q->turn_in_npc());
        if (!hunt && who && !who->walks.empty()) continue;
        INFO(q->id << " step " << step << " from " << zone_id);
        PlayerEntity& pl = *at_home.zone.find(p);
        pl.quests = QuestBook::from_json(R"({"active":[{"id":")" + q->id + R"(","step":)" + std::to_string(step) + R"(,"count":0}],"done":[]})");
        REQUIRE(pl.quests.find(q->id));
        pl.journal_dirty = true;
        pl.guide_sent.clear();  // (the last step's may be the very same, and would not be sent again)
        at_home.tick();
        const auto g = at_home.sink.last<proto::QuestGuide>(p);
        REQUIRE(g);
        CHECK_FALSE(Place::goals(*g, q->id.c_str()).empty());
        at_home.sink.clear();
      }
  }
}

TEST_CASE("a letter that is lost is given again, and the guide leads back to who has it", "[guide][quests][zone]") {
  const QuestDef& q = quest("letter_to_thornwood");
  const NpcDef& giver = *content().find_npc(q.giver);
  const std::string letter = q.steps[0].item;
  Place town(giver.zone.c_str());
  const EntityId id = town.enter("Courier", 5, giver.x + 2, giver.z);
  const EntityId npc = town.npc(giver.id);
  REQUIRE(npc);
  const auto asks = [&] {
    town.zone.npc_talk(id, npc, town.sink);
    const auto d = town.sink.last<proto::NpcDialog>(id);
    REQUIRE(d);
    return std::any_of(d->options.begin(), d->options.end(), [&](const proto::DialogOption& o) { return o.key == "again:" + q.id; });
  };
  const auto led_back = [&] {
    town.zone.find(id)->journal_dirty = true;
    const auto goals = Place::goals(town.guide(id), q.id.c_str());
    return std::any_of(goals.begin(), goals.end(), [&](const proto::QuestGoal& g) { return g.kind == kPerson && g.npc_id == npc; });
  };
  const auto carries = [&] { return town.zone.carried(*town.zone.find(id), letter); };
  town.zone.npc_choose(id, npc, "accept:" + q.id, town.sink);
  REQUIRE(carries() == 1);
  CHECK_FALSE(asks());
  town.zone.npc_choose(id, npc, "again:" + q.id, town.sink);  // (not for one who still has it)
  CHECK(carries() == 1);
  CHECK_FALSE(led_back());

  SlotCode at = kNoSlot;
  town.zone.find(id)->inv.for_each([&](SlotCode slot, const ItemStackState& st) {
    if (st.item_id == letter) at = slot;
  });
  town.sink.clear();
  town.zone.destroy_item(id, at, letter, town.sink);
  REQUIRE(carries() == 0);
  town.tick();
  const auto j = town.sink.last<proto::QuestJournal>(id);
  REQUIRE(j);
  CHECK(j->quests[0].text.find(giver.name) != std::string::npos);  // (told at once, without anything else happening)
  CHECK(led_back());
  CHECK(asks());
  town.zone.npc_choose(id, npc, "again:" + q.id, town.sink);
  CHECK(carries() == 1);
  CHECK_FALSE(asks());
  CHECK_FALSE(led_back());
}

TEST_CASE("what a quest collects from common creatures is shown where they live", "[guide][content]") {
  // (A robot player found twelve such quests that showed nothing at all.)
  for (const char* id : {"shore_skins", "tansys_carapaces", "tansys_whiskers", "briar_charms", "cragfoot_shells", "tavish_trinkets", "gills_shells", "redrock_skins", "redrock_golems",
                         "hollowpine_silk", "gloomfen_ichor", "steppe_sigils"}) {
    const QuestDef& q = quest(id);
    INFO(id);
    REQUIRE_FALSE(q.steps[0].carried_by.empty());
    for (const auto& m : q.steps[0].carried_by) {
      const MobDef* mob = content().find_mob(m);
      REQUIRE(mob);
      CHECK_FALSE(mob->named);
      CHECK(mob->level <= q.level + 3);
    }
  }
  // In the zone itself where they live there, and not when enough are carried: then it is back to who asked.
  const QuestDef& q = quest("tansys_whiskers");
  Place glade(q.zone.c_str());
  const auto& safe = glade.zone.def().safe_spawn;
  const EntityId p = glade.enter("Ratter", 3, safe.x, safe.z);
  glade.zone.find(p)->quests.accept(q);
  glade.zone.find(p)->journal_dirty = true;
  const auto goals = Place::goals(glade.guide(p), q.id.c_str());
  REQUIRE_FALSE(goals.empty());
  for (const auto& g : goals) CHECK(g.kind == kHunt);
}

TEST_CASE("a bounty has a mark of its own, gone once it is done for the day", "[guide][daily][zone]") {
  const QuestDef* bounty = nullptr;
  for (const auto& q : content().quests)
    if (q.daily && !bounty) bounty = &q;
  REQUIRE(bounty);
  const NpcDef& giver = *content().find_npc(bounty->giver);
  Place out(giver.zone.c_str());
  const EntityId p = out.enter("Hunter", 60, giver.x + 2, giver.z);
  const EntityId npc = out.npc(giver.id);
  REQUIRE(npc);
  // Every other quest of the giver's behind them: only the board is left.
  std::string done;
  for (const auto& q : content().quests)
    if (!q.daily) done += (done.empty() ? "\"" : ",\"") + q.id + "\"";
  out.zone.find(p)->quests = QuestBook::from_json(R"({"active":[],"done":[)" + done + "]}");
  out.zone.find(p)->journal_dirty = true;
  CHECK(Place::mark(out.guide(p), npc) == kBounty);
  const std::int64_t today = quest_day(kNoon, content().rules.quests.daily_reset_hour);
  std::string daily;
  std::string weekly;
  for (const auto& q : content().quests)
    if (q.weekly) weekly += (weekly.empty() ? "\"" : ",\"") + q.id + "\":" + std::to_string(quest_week(today));
  for (const auto& q : content().quests)
    if (q.daily) daily += (daily.empty() ? "\"" : ",\"") + q.id + "\":" + std::to_string(today);
  out.zone.find(p)->quests = QuestBook::from_json(R"({"active":[],"done":[)" + done + R"(],"daily":{)" + daily + "}}");
  out.zone.find(p)->journal_dirty = true;
  CHECK(Place::mark(out.guide(p), npc) == kBounty);  // Phase 61: the week's contract is still up
  out.zone.find(p)->quests = QuestBook::from_json(R"({"active":[],"done":[)" + done + R"(],"daily":{)" + daily + R"(},"weekly":{)" + weekly + "}}");
  out.zone.find(p)->journal_dirty = true;
  CHECK(Place::mark(out.guide(p), npc) == 0);  // (nor for the trade in seals, always open...)
  // ...until there are enough of them in hand.
  const auto trade = std::find_if(content().quests.begin(), content().quests.end(), [&](const QuestDef& q) { return q.repeatable && !q.daily && !q.weekly && q.giver == giver.id; });
  REQUIRE(trade != content().quests.end());
  REQUIRE(out.zone.give(p, trade->steps[0].item, trade->steps[0].count, out.sink));
  CHECK(Place::mark(out.guide(p), npc) == kBounty);
}

TEST_CASE("a quest shared with the group is taken by whoever says yes", "[guide][quests][group]") {
  const auto first = std::find_if(content().quests.begin(), content().quests.end(), [](const QuestDef& x) {
    return !x.daily && !x.epic && !x.repeatable && x.min_level > 1 && x.prereqs.empty() && x.classes.empty();
  });
  REQUIRE(first != content().quests.end());
  const QuestDef& q = *first;
  Place wild(q.zone.c_str());
  const auto& safe = wild.zone.def().safe_spawn;
  const EntityId a = wild.enter("Anna", q.min_level, safe.x, safe.z);
  const EntityId b = wild.enter("Berto", q.min_level, safe.x + 1, safe.z);
  const EntityId c = wild.enter("Carla", 1, safe.x + 2, safe.z);
  const EntityId stranger = wild.enter("Dorn", q.min_level, safe.x + 3, safe.z);
  wild.zone.quest_share(a, q.id, wild.sink);  // not on it: nothing happens
  CHECK(wild.sink.all<proto::SocialInvite>(b).empty());
  wild.zone.find(a)->quests.accept(q);
  wild.zone.quest_share(a, q.id, wild.sink);
  CHECK(wild.sink.chat_count(a, "You are not in a group") == 1);

  GroupRegistry reg;
  const auto join = [&](EntityId who) {
    const PlayerEntity& lead = *wild.zone.find(a);
    const PlayerEntity& p = *wild.zone.find(who);
    REQUIRE(reg.invite(lead.char_id, lead.name, p.char_id, 1e9).ok());
    REQUIRE(reg.accept(p.char_id, p.name).ok());
  };
  join(b);
  join(c);
  wild.zone.set_groups(&reg);
  wild.zone.quest_share(a, q.id, wild.sink);
  const auto inv = wild.sink.last<proto::SocialInvite>(b);
  REQUIRE(inv);
  CHECK(inv->kind == 3);
  CHECK(inv->from_name == "Anna");
  CHECK(inv->guild_name == q.name);
  CHECK(wild.sink.all<proto::SocialInvite>(c).empty());  // too low for it
  CHECK(wild.sink.all<proto::SocialInvite>(stranger).empty());
  wild.zone.quest_share(a, q.id, wild.sink);  // asked twice, told once
  CHECK(wild.sink.all<proto::SocialInvite>(b).size() == 1);
  // A second quest does not take the place of one still waiting for its answer (the yes below is to the first).
  const auto second = std::find_if(content().quests.begin(), content().quests.end(), [&](const QuestDef& x) {
    return &x != &q && !x.daily && !x.epic && x.min_level <= q.min_level && x.prereqs.empty() && x.classes.empty();
  });
  REQUIRE(second != content().quests.end());
  wild.zone.find(a)->quests.accept(*second);
  wild.zone.quest_share(a, second->id, wild.sink);
  CHECK(wild.sink.all<proto::SocialInvite>(b).size() == 1);
  CHECK(wild.sink.chat_count(a, "Berto is still thinking over another quest") == 1);

  wild.zone.quest_share_answer(stranger, true, wild.sink);
  CHECK_FALSE(wild.zone.find(stranger)->quests.find(q.id));
  wild.zone.quest_share_answer(b, true, wild.sink);
  CHECK(wild.zone.find(b)->quests.find(q.id));
  CHECK(wild.sink.chat_count(a, "Berto takes on") == 1);
  wild.zone.quest_share_answer(b, true, wild.sink);  // answered already
  CHECK(wild.sink.chat_count(b, "Nobody is sharing a quest with you") == 1);
  // Berto has it now: nobody is left to ask.
  wild.zone.quest_share(a, q.id, wild.sink);
  CHECK(wild.sink.chat_count(a, "Nobody else of your group here could take on") == 1);

  // Nor may one take it on whom its giver's people have come to hate.
  const NpcDef* giver = content().find_npc(q.giver);
  REQUIRE(giver);
  REQUIRE(wild.zone.find(b)->quests.abandon(q.id));
  if (content().find_faction(giver->faction)) {
    wild.zone.adjust_faction(b, giver->faction, -9000, wild.sink);
    wild.zone.quest_share(a, q.id, wild.sink);
    CHECK(wild.sink.chat_count(a, "Nobody else of your group here could take on") == 2);
    wild.zone.adjust_faction(b, giver->faction, 9000, wild.sink);
  }

  // Whoever ignores the one who shares it is not asked.
  wild.sink.ignoring.insert(b);
  const auto asked = wild.sink.all<proto::SocialInvite>(b).size();
  wild.zone.quest_share(a, q.id, wild.sink);
  CHECK(wild.sink.all<proto::SocialInvite>(b).size() == asked);
  wild.sink.ignoring.clear();

  // Refused, and run out.
  wild.zone.quest_share(a, q.id, wild.sink);
  wild.zone.quest_share_answer(b, false, wild.sink);
  CHECK_FALSE(wild.zone.find(b)->quests.find(q.id));
  CHECK(wild.sink.chat_count(a, "Berto does not take on") == 1);
  wild.zone.quest_share(a, q.id, wild.sink);
  wild.tick(static_cast<int>(wild.zone.ticks(content().social.group_invite_seconds)) + 1);
  wild.zone.quest_share_answer(b, true, wild.sink);
  CHECK_FALSE(wild.zone.find(b)->quests.find(q.id));
}
