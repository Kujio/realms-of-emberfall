// Phase 65: world events. The rules (how big one is, who did what, what that is worth, what comes next), the content and
// its checks, each kind of event played out in a zone, and over the wire: called, gone to, won, and hostile traffic.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <set>

#include "game/events.hpp"
#include "server_support.hpp"
#include "zone_support.hpp"

using namespace zt;

namespace {

const EventContent& ec() { return content().events; }

EventDef basic(EventKind kind) {
  EventDef e;
  e.id = "drill";
  e.kind = kind;
  e.name = "The Drill";
  e.zone = "test";
  e.place = "on the drill ground";
  e.min_level = 15;
  e.max_level = 22;
  e.seconds = 120.0f;
  e.call = "To the drill ground!";
  e.goal = "Do as you were taught";
  e.won = "well drilled.";
  e.lost = "badly drilled.";
  e.way = {{-60, 0}, {-40, 0}, {-20, 0}, {0, 0}};
  e.muster = {10, 0};
  return e;
}
EventDef march() {
  EventDef e = basic(EventKind::March);
  e.waves = {{{"mirefolk_spearman"}, 1}, {{"mirefolk_spearman", "marsh_smuggler"}, 2}};
  e.wave_seconds = 30.0f;
  e.bears = 3;
  e.leader = "tidewarden_ulgo";
  return e;
}
EventDef rift() {
  EventDef e = basic(EventKind::Rift);
  e.way = {{10, 0}, {0, 10}, {-10, 0}};
  e.shard = "rift_shard_26";
  e.through = {{"riftling_24"}, 1};
  e.leader = "the_doorward";
  e.max_level = 28;
  return e;
}
EventDef giant() {
  EventDef e = basic(EventKind::Giant);
  e.leader = "the_drowned_reeve";
  return e;
}

EventDef siege() {
  EventDef e = march();
  e.kind = EventKind::Siege;
  e.watch = "emberhold_watchman";
  e.posts = {{-20, -3}, {-20, 3}};
  return e;
}

// A field with one player on it, and an event.
struct Field {
  EventDef def;
  Zone zone{test_zone(), content(), kDt, 65};
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId me = 0;

  explicit Field(EventDef d, int level = 20) : def(std::move(d)) {
    me = add("Aldric", level, 0.0f, 20.0f);
    run(2);
  }
  EntityId add(const char* name, int level, float x, float z, const char* class_id = "warrior") {
    return zone.add_player(geared(as_class(at(x, z, name, level), class_id)));
  }
  // Nobody dies here unless a test wants them to.
  void run(int n, const std::function<void()>& each = {}) {
    for (int i = 0; i < n; ++i) {
      if (each) each();
      zone.for_each_player([&](const PlayerEntity& p) { zone.find(p.id)->hp = zone.find(p.id)->stats.max_hp; });
      zone.tick(++t, sink);
    }
  }
  bool until(int seconds, const std::function<bool()>& done) {
    for (int i = 0; i < seconds * 20 && !done(); ++i) run(1);
    return done();
  }
  void begin() {
    REQUIRE(zone.start_event(def, 1.0f, sink));
    run(20 * 2);
    REQUIRE(event().phase == EventPhase::Running);
  }
  const ZoneEvent& event() {
    REQUIRE(zone.event());
    return *zone.event();
  }
  std::vector<EntityId> of(EventRole role) {
    std::vector<EntityId> out;
    zone.for_each_mob([&](const MobEntity& m) {
      if (m.event_role == role && m.alive()) out.push_back(m.id);
    });
    std::sort(out.begin(), out.end());
    return out;
  }
  // `who` puts it down, one blow away from it as it is.
  void slay(EntityId id, EntityId who = 0) {
    if (!who) who = me;
    REQUIRE(until(30, [&] {
      MobEntity* m = zone.find_mob(id);
      if (!m || !m->alive()) return true;
      PlayerEntity* p = zone.find(who);
      p->pos = {m->pos.x + 1.0f, m->pos.y, m->pos.z};
      p->yaw = static_cast<float>(std::atan2(m->pos.x - p->pos.x, p->pos.z - m->pos.z)) * -1.0f;
      m->hp = 1;
      if (p->target != id) zone.set_target(who, id, sink);
      if (!p->auto_attack) zone.set_auto_attack(who, true, sink);
      return false;
    }));
  }
};

std::string token_of(const EventDef& e) { return ec().token_for(e)->item; }

}  // namespace

// ---------------------------------------------------------------- the rules

TEST_CASE("events: they grow with those who come, up to a point", "[events]") {
  const EventRules R;
  CHECK(event_company(0, 4) == 0);
  CHECK(event_company(1, 0) == 1);
  CHECK(event_company(1, 1) == 1);
  CHECK(event_company(1, 3) == 2);
  CHECK(event_company(3, 6) == 6);
  CHECK(event_company(2, -5) == 2);
  CHECK(event_health_mult(R, 0) == 1.0f);
  CHECK(event_health_mult(R, 1) == 1.0f);
  CHECK(event_health_mult(R, 3) == Catch::Approx(2.5f));
  CHECK(event_health_mult(R, 500) == event_health_mult(R, R.most_counted));
  CHECK(event_pack_size(R, 2, 1) == 2);
  CHECK(event_pack_size(R, 2, 2) == 3);
  CHECK(event_pack_size(R, 3, 3) == 6);
  CHECK(event_pack_size(R, 1, 2) == 1);
  CHECK(event_pack_size(R, 0, 9) == 0);
  CHECK(event_pack_size(R, 3, -4) == 3);
  CHECK(event_pack_size(R, 4, 1000) == event_pack_size(R, 4, R.most_counted));
}

TEST_CASE("events: what one did is worth what it is of an even share", "[events]") {
  const EventRules R;
  CHECK(event_score(R, {}) == 0.0);
  CHECK(event_score(R, {"x", 100.0, 50.0, 100.0}) == Catch::Approx(100.0 + 40.0 + 35.0));
  CHECK(event_tier(R, 0.0, 100.0, 2) == 0);
  CHECK(event_tier(R, 10.0, 0.0, 2) == 0);
  CHECK(event_tier(R, 10.0, 10.0, 0) == 0);
  CHECK(event_tier(R, 100.0, 100.0, 1) == 3);  // alone, all of it
  CHECK(event_tier(R, 50.0, 100.0, 2) == 3);
  CHECK(event_tier(R, 15.0, 100.0, 2) == 2);
  CHECK(event_tier(R, 5.0, 100.0, 2) == 1);
  CHECK(std::string(event_tier_text(0)).empty());
  CHECK_FALSE(std::string(event_tier_text(3)).empty());

  const EventReward best = event_reward(R, 3, 30, true);
  const EventReward some = event_reward(R, 1, 30, true);
  const EventReward lost = event_reward(R, 3, 30, false);
  CHECK(best.tokens == 3);
  CHECK(some.tokens == 1);
  CHECK(lost.tokens == 0);
  CHECK(best.coin > some.coin);
  CHECK(some.coin > 0);
  CHECK(lost.coin < best.coin);
  CHECK(lost.coin > 0);
  CHECK(lost.xp_levels < best.xp_levels);
  CHECK(event_reward(R, 3, 50, true).coin > best.coin);
  CHECK(event_reward(R, 0, 30, true).coin == 0);
  CHECK(event_reward(R, 0, 30, true).xp_levels == 0.0);
  CHECK(event_reward(R, 9, 30, true).tokens == 3);

  CHECK(event_counts_for(30, 30, content().rules.con));
  CHECK(event_counts_for(30, 20, content().rules.con));
  CHECK_FALSE(event_counts_for(8, 60, content().rules.con));
}

TEST_CASE("events: what comes next suits those who are on, and is not what was on lately", "[events]") {
  EventRules R;
  R.first_seconds = 100.0f;
  std::vector<EventDef> all;
  for (int i = 0; i < 7; ++i) {
    EventDef e = basic(EventKind::March);
    e.id = "e" + std::to_string(i);
    e.min_level = i < 6 ? 1 : 50;
    e.max_level = i < 6 ? 8 : 60;
    all.push_back(e);
  }
  Rng rng(5);
  EventDirector next(R);
  CHECK(next.pick(all, {5}, 99.0, rng, ConRules{}) == nullptr);
  CHECK(next.pick(all, {}, 100.0, rng, ConRules{}) == nullptr);
  CHECK(next.pick(all, {30}, 100.0, rng, ConRules{}) == nullptr);  // nothing for them
  REQUIRE(next.pick(all, {55}, 100.0, rng, ConRules{}) == &all[6]);
  double now = 100.0;
  std::vector<std::string> on;
  for (int i = 0; i < 60; ++i) {
    const EventDef* e = next.pick(all, {5, 6}, now, rng, ConRules{});
    REQUIRE(e);
    CHECK(e->max_level == 8);
    for (std::size_t k = on.size() > 4 ? on.size() - 4 : 0; k < on.size(); ++k) CHECK(on[k] != e->id);
    on.push_back(e->id);
    next.over(*e, now, rng);
    CHECK(next.next_at() >= now + static_cast<double>(R.gap_min));
    CHECK(next.next_at() <= now + static_cast<double>(R.gap_max));
    CHECK(next.pick(all, {5, 6}, next.next_at() - 1.0, rng, ConRules{}) == nullptr);
    now = next.next_at();
  }
  // The one there is comes again, when there is no other.
  next.over(all[6], now, rng);
  CHECK(next.pick(all, {55}, next.next_at(), rng, ConRules{}) == &all[6]);
  // More of those on are of its levels: it is likelier.
  EventDirector fresh(R);
  int high = 0;
  for (int i = 0; i < 400; ++i) high += fresh.pick({all[0], all[6]}, {5, 55, 56, 57}, 200.0, rng, ConRules{})->min_level == 50 ? 1 : 0;
  CHECK(high > 250);
  CHECK(high < 350);
}

TEST_CASE("events: what comes of losing one comes soon, before anything else, if it still suits anybody", "[events]") {
  EventRules R;
  R.first_seconds = 100.0f;
  std::vector<EventDef> all(3, basic(EventKind::March));
  all[0].id = "first";
  all[1].id = "worse";
  all[1].only_after = true;
  all[2].id = "other";
  Rng rng(5);
  EventDirector next(R);
  for (int i = 0; i < 40; ++i) CHECK(next.pick(all, {18}, 100.0, rng, ConRules{}) != &all[1]);  // it comes no other way
  next.over(all[0], 200.0, rng, &all[1]);
  CHECK(next.next_at() == Catch::Approx(200.0 + static_cast<double>(R.follow_seconds)));
  CHECK(next.pick(all, {18}, next.next_at() - 1.0, rng, ConRules{}) == nullptr);
  CHECK(next.pick(all, {18}, next.next_at(), rng, ConRules{}) == &all[1]);
  CHECK(next.pick(all, {18}, next.next_at(), rng, ConRules{}) != &all[1]);  // once
  // Whom it would have been for have gone.
  next.over(all[0], 1000.0, rng, &all[1]);
  const double due = next.next_at();
  CHECK(next.pick(all, {50}, due, rng, ConRules{}) == nullptr);
  CHECK(next.next_at() == Catch::Approx(due + static_cast<double>(R.gap_min)));
  CHECK(next.pick(all, {18}, next.next_at(), rng, ConRules{}) != &all[1]);
  // So does it if everybody has: it does not lie in wait for whoever comes on hours later.
  next.over(all[0], 3000.0, rng, &all[1]);
  const double unseen = next.next_at();
  CHECK(next.pick(all, {}, unseen, rng, ConRules{}) == nullptr);
  CHECK(next.next_at() == Catch::Approx(unseen + static_cast<double>(R.gap_min)));
  CHECK(next.pick(all, {18}, next.next_at(), rng, ConRules{}) != &all[1]);
  // One a little past its levels, to whom it is still worth something, is reason enough.
  next.over(all[0], 4000.0, rng, &all[1]);
  REQUIRE(event_open_to(all[1], all[1].max_level + 1, ConRules{}));
  CHECK(next.pick(all, {all[1].max_level + 1}, 4100.0, rng, ConRules{}) == &all[1]);
  // One a little short of its levels may still help, and it comes for them.
  next.over(all[0], 5000.0, rng, &all[1]);
  CHECK(next.pick(all, {all[1].min_level - kEventLevelsShort}, 5100.0, rng, ConRules{}) == &all[1]);
}

TEST_CASE("events: a guard's blow at the gate is a help, whatever the levels", "[events]") {
  const EventRules R;
  CHECK(siege_blow(R, 1000, true, false) == 20);
  CHECK(siege_blow(R, 1000, true, true) == 4);
  CHECK(siege_blow(R, 10000, false, false) == 200);
  CHECK(siege_blow(R, 3, true, true) == 1);
  CHECK(siege_blow(R, -5, false, false) == 1);
}

// ---------------------------------------------------------------- the content

TEST_CASE("events: every open land has them, and what they pay in", "[events][content]") {
  REQUIRE(ec().events.size() >= 20);
  std::set<EventKind> kinds;
  for (const ZoneDef& z : content().zones) {
    if (z.kind != "outdoor") continue;
    CHECK(std::count_if(ec().events.begin(), ec().events.end(), [&](const EventDef& e) { return e.zone == z.id; }) >= 1);
  }
  std::string last;
  for (const EventDef& e : ec().events) {
    kinds.insert(e.kind);
    CHECK(ec().find(e.id) == &e);
    const EventToken* t = ec().token_for(e);
    REQUIRE(t);
    CHECK(t->level <= e.max_level);
    const ItemDef* item = content().find_item(t->item);
    REQUIRE(item);
    CHECK(item->value > 0);  // (paid out as coin when there is no room for it)
    // There is somebody to trade them to.
    CHECK(std::any_of(content().quests.begin(), content().quests.end(), [&](const QuestDef& q) {
      return !q.steps.empty() && q.steps[0].item == t->item && !q.choices.empty();
    }));
    CHECK(event_counts_for(e.max_level, e.max_level, content().rules.con));
  }
  CHECK(kinds.size() == 4);
  // Phase 69: every city is attacked; and no rift is left open for nothing: something worse comes of it, and in the end it is over.
  for (const ZoneDef& z : content().zones)
    if (z.kind == "hub") CHECK(std::count_if(ec().events.begin(), ec().events.end(), [&](const EventDef& e) { return e.zone == z.id && e.kind == EventKind::Siege; }) >= 1);
  for (const EventDef& e : ec().events) {
    if (e.kind == EventKind::Rift) CHECK_FALSE(e.if_lost.empty());
    int more = 0;
    for (const EventDef* at = &e; !at->if_lost.empty(); ++more) {
      const EventDef* next = ec().find(at->if_lost);
      REQUIRE(next);
      REQUIRE(more < 5);
      // Those who lost one can stand up to what comes of it.
      CHECK(next->min_level - kEventLevelsShort <= at->max_level);
      CHECK(next->max_level >= at->min_level);
      at = next;
    }
  }
  CHECK(ec().find("no such") == nullptr);
  CHECK(std::string(event_kind_text(EventKind::Rift)) == "rift");
}

TEST_CASE("events: a broken events.json is refused, with what is wrong with it", "[events][content]") {
  const ContentDocs good = read_content_docs(EF_CONTENT_DIR);
  using json = nlohmann::json;
  const auto one = [](json& d, const char* id) -> json& {
    for (auto& e : d["events"])
      if (e["id"] == id) return e;
    FAIL("no event " << id);
    return d;
  };
  const std::vector<std::pair<std::function<void(json&)>, const char*>> broken = {
      {[](json& d) { d.erase("rules"); }, "a 'rules' object is required"},
      {[](json& d) { d = json::array(); }, "a 'rules' object is required"},
      {[](json& d) { d["rules"]["xp"] = {1, 2}; }, "events.rules.xp"},
      {[](json& d) { d["rules"]["tokens"] = {1, 2, 2.5}; }, "events.rules.tokens"},
      {[](json& d) { d["rules"]["gap_max"] = 1; }, "gap_max is out of range"},
      {[](json& d) { d["rules"]["most_counted"] = 0; }, "most_counted is out of range"},
      {[](json& d) { d["tokens"][0]["item"] = "epic_bard"; }, "must be a quest item"},
      {[](json& d) { d["tokens"][0]["item"] = "nothing"; }, "unknown item 'nothing'"},
      {[](json& d) { d["events"] = 5; }, "events"},
      {[](json& d) { d["events"][0] = "x"; }, "events[0]"},
      {[](json& d) { d["events"].push_back(d["events"][0]); }, "defined twice"},
      {[&](json& d) { one(d, "raid_steppe")["kind"] = "parade"; }, "kind must be march, rift, giant or siege"},
      {[&](json& d) { one(d, "raid_steppe")["zone"] = "emberhold"; }, "events are for the open country"},
      {[&](json& d) { one(d, "raid_steppe")["zone"] = "atlantis"; }, "unknown zone 'atlantis'"},
      {[&](json& d) { one(d, "raid_steppe")["way"].push_back({1}); }, "a point must be [x, z]"},
      {[&](json& d) { one(d, "raid_steppe")["way"] = 3; }, "'way' must be a list"},
      {[&](json& d) { one(d, "raid_steppe")["way"].push_back({99999, 0}); }, "outside the zone"},
      {[&](json& d) { one(d, "raid_steppe")["waves"] = 3; }, "'waves' must be a list"},
      {[&](json& d) { one(d, "raid_steppe")["waves"][0]["count"] = 99; }, "needs mobs and a count"},
      {[&](json& d) { one(d, "raid_steppe")["waves"][0]["mobs"] = {"nobody"}; }, "unknown mob 'nobody'"},
      {[&](json& d) { one(d, "raid_steppe")["bears"] = 0; }, "'bears' of 1..100"},
      {[&](json& d) { one(d, "raid_steppe")["seconds"] = 1; }, "seconds must be 60..3600"},
      {[&](json& d) { one(d, "raid_steppe")["name"] = std::string(49, 'x'); }, "name must be 1..48"},
      {[&](json& d) { one(d, "giant_redrock").erase("leader"); }, "a giant needs a leader"},
      {[&](json& d) { one(d, "rift_steppe").erase("shard"); }, "has a shard"},
      {[&](json& d) { one(d, "rift_steppe")["way"] = json::array(); }, "a rift has 1..8 shards"},
      // Phase 69
      {[](json& d) { d["rules"]["raider_blow"] = 0.9; }, "raider_blow is out of range"},
      {[&](json& d) { one(d, "siege_emberhold")["zone"] = "emberglade"; }, "only a city's gate is attacked"},
      {[&](json& d) { one(d, "siege_emberhold").erase("watch"); }, "has a watch"},
      {[&](json& d) { one(d, "siege_emberhold")["watch"] = 7; }, "'posts' must be a list"},
      {[&](json& d) { one(d, "siege_emberhold")["watch"]["mob"] = "field_rat"; }, "which is no guard"},
      {[&](json& d) { one(d, "siege_emberhold")["watch"]["posts"] = json::array(); }, "its watch needs 1..12 posts"},
      {[&](json& d) { one(d, "siege_emberhold")["watch"]["posts"][0] = {9000, 0}; }, "a post of its watch is outside"},
      {[&](json& d) { one(d, "rift_steppe")["if_lost"] = "nothing"; }, "if_lost names unknown event 'nothing'"},
      {[&](json& d) { one(d, "raid_steppe")["if_lost"] = "rift_steppe"; }, "round in a circle"},
      {[&](json& d) { one(d, "giant_hollowpine").erase("if_lost"); }, "none leads to it"},
      {[&](json& d) { one(d, "siege_emberhold")["only_after"] = "yes"; }, "only_after"},
  };
  for (const auto& [spoil, want] : broken) {
    ContentDocs docs = good;
    spoil(docs.events);
    INFO(want);
    std::string said;
    try {
      const Content c = parse_content(docs);
      for (const auto& e : validate_content(c)) said += e + "\n";
    } catch (const std::exception& e) {
      said = e.what();
    }
    CHECK(said.find(want) != std::string::npos);
  }
}

// ---------------------------------------------------------------- at a city's gate (Phase 69)

TEST_CASE("events: the watch turn out for an attack on their city, and fight beside us", "[events][siege][zone]") {
  Field f(siege());
  REQUIRE(f.zone.start_event(f.def, 3.0f, f.sink));
  f.run(1);
  const auto watch = f.of(EventRole::Watch);
  REQUIRE(watch.size() == 2);  // at their posts while the city waits
  auto st = f.sink.last<proto::EventState>(f.me);
  CHECK(st->kind == 3);
  CHECK(st->watch == 2);
  CHECK(st->watch_of == 2);
  CHECK(st->stakes.empty());
  REQUIRE(f.until(5, [&] { return f.event().phase == EventPhase::Running; }));
  f.run(20);
  const EntityId raider = f.of(EventRole::Raider).at(0);
  // They go for it by themselves, and it for them: neither falls in a blow or two.
  REQUIRE(f.until(30, [&] { return f.zone.find_mob(raider)->npc_damage > 0; }));
  f.run(20 * 4);
  const MobEntity* m = f.zone.find_mob(raider);
  REQUIRE(m);
  CHECK(m->hp > m->stats.max_hp / 2);
  REQUIRE(f.until(30, [&] {
    const MobEntity* a = f.zone.find_mob(watch[0]);
    const MobEntity* b = f.zone.find_mob(watch[1]);
    return a->hp < a->stats.max_hp || b->hp < b->stats.max_hp;
  }));
  // Theirs may be the last blow: we did most of it, and it is ours all the same.
  MobEntity* mine = f.zone.find_mob(raider);
  REQUIRE(mine);
  mine->npc_damage = 5;
  mine->damage_by = {{f.zone.find(f.me)->char_id, 50}};
  f.zone.find(f.me)->pos = {mine->pos.x + 6.0f, 0, mine->pos.z};
  const auto xp = f.zone.find(f.me)->xp;
  const auto slain = f.zone.find(f.me)->quests.deeds().count(tally::kKill);
  REQUIRE(f.until(20, [&] {
    MobEntity* o = f.zone.find_mob(raider);
    if (!o || !o->alive()) return true;
    o->hp = 1;
    return false;
  }));
  CHECK(f.zone.find(f.me)->xp > xp);
  CHECK(f.zone.find(f.me)->quests.deeds().count(tally::kKill) == slain + 1);
  // Over, they go again.
  f.zone.find(f.me)->pos = {40, 0, 0};
  f.zone.stop_event(f.sink);
  CHECK(f.of(EventRole::Watch).empty());
}

TEST_CASE("events: a gate held counts as one, and what the guards did alone is nobody's", "[events][siege][zone]") {
  Field f(siege());
  f.def.if_lost = "siege_cragmouth";
  f.begin();
  f.run(25);
  CHECK(f.sink.last<proto::EventState>(f.me)->stakes == "If it is lost, Cragmouth is next.");
  MobEntity* m = f.zone.find_mob(f.of(EventRole::Raider).at(0));
  m->npc_damage = m->stats.max_hp;
  const auto xp = f.zone.find(f.me)->xp;
  f.slay(m->id);
  CHECK(f.zone.find(f.me)->xp == xp);
  REQUIRE(f.until(5, [&] { return !f.of(EventRole::Leader).empty(); }));
  for (const auto id : f.of(EventRole::Raider)) f.slay(id);
  f.slay(f.of(EventRole::Leader).at(0));
  REQUIRE(f.until(3, [&] { return f.event().phase == EventPhase::Won; }));
  CHECK(f.zone.find(f.me)->quests.deeds().count(tally::kEventSiege) == 1);
  CHECK(f.zone.find(f.me)->quests.deeds().count(tally::kEventRaid) == 0);
  CHECK(f.sink.chat_count(f.me, "does not end here") == 0);
  REQUIRE(f.until(40, [&] { return f.zone.event() == nullptr; }));
  CHECK(f.of(EventRole::Watch).empty());
}

TEST_CASE("events: nobody is set upon for living in a city, or for coming through its gate", "[events][siege][zone]") {
  EventDef d = siege();
  d.posts = {{60, 60}};  // (out of the way)
  d.way = {{-160, 0}, {-80, 0}, {0, 0}};
  Field f(d);
  f.zone.find(f.me)->pos = {-300, 0, 300};
  f.begin();
  f.run(20);
  const EntityId raider = f.of(EventRole::Raider).at(0);
  const auto beside = [&](EntityId id, float off) {
    const MobEntity* m = f.zone.find_mob(raider);
    f.zone.find(id)->pos = {m->pos.x + 3.0f, 0, m->pos.z + off};
  };
  const EntityId young = f.add("Newcomer", 5, -300, 300);  // far too young for it
  f.run(20 * 11);
  f.run(20 * 5, [&] { beside(young, 3.0f); });
  CHECK_FALSE(f.zone.find_mob(raider)->threat.contains(young));
  // One it is for, who has just come in, is let be a moment, and no longer.
  const EntityId late = f.add("Latecomer", 20, -300, 300);
  f.run(20 * 5, [&] { beside(late, -3.0f); });
  CHECK_FALSE(f.zone.find_mob(raider)->threat.contains(late));
  bool noticed = false;
  f.run(20 * 8, [&] {
    const MobEntity* m = f.zone.find_mob(raider);
    noticed = noticed || (m && m->threat.contains(late));
    if (m && !noticed) beside(late, -3.0f);
  });
  CHECK(noticed);
  // Whoever strikes one has only themselves to blame.
  REQUIRE(f.zone.find_mob(raider));
  beside(young, 0.0f);
  f.zone.set_target(young, raider, f.sink);
  f.zone.set_auto_attack(young, true, f.sink);
  bool turned = false;
  f.run(20 * 15, [&] {
    const MobEntity* m = f.zone.find_mob(raider);
    turned = turned || (m && m->threat.contains(young));
    if (!m || turned) return;
    beside(young, 0.0f);
    PlayerEntity* p = f.zone.find(young);
    p->yaw = static_cast<float>(std::atan2(p->pos.x - m->pos.x, p->pos.z - m->pos.z));
  });
  CHECK(turned);
}

TEST_CASE("events: a raider struck does not turn on a newcomer of the same group", "[events][siege][zone]") {
  EventDef d = siege();
  d.posts = {{60, 60}};
  Field f(d);
  f.begin();
  f.run(20 * 11);
  const EntityId young = f.add("Newcomer", 5, -300, 300);
  f.run(20 * 11);
  GroupRegistry reg;
  REQUIRE(reg.invite(f.zone.find(f.me)->char_id, "Aldric", f.zone.find(young)->char_id, 1e9).ok());
  REQUIRE(reg.accept(f.zone.find(young)->char_id, "Newcomer").ok());
  f.zone.set_groups(&reg);
  const EntityId raider = f.of(EventRole::Raider).at(0);
  bool fought = false;
  bool pulled_in = false;
  f.run(20 * 6, [&] {
    const MobEntity* m = f.zone.find_mob(raider);
    if (!m) return;
    f.zone.find(f.me)->pos = {m->pos.x + 1.5f, 0, m->pos.z};
    f.zone.find(young)->pos = {m->pos.x + 4.0f, 0, m->pos.z};
    fought = fought || m->threat.contains(f.me);
    pulled_in = pulled_in || m->threat.contains(young);
  });
  CHECK(fought);
  CHECK_FALSE(pulled_in);
}

TEST_CASE("events: falling at a city's gate costs nothing learned", "[events][siege][zone]") {
  for (const bool city : {true, false}) {
    Field f(city ? siege() : march());
    if (city) f.def.posts = {{60, 60}};
    f.begin();
    f.run(20 * 11);
    const EntityId raider = f.of(EventRole::Raider).at(0);
    PlayerEntity* p = f.zone.find(f.me);
    f.zone.grant_xp(f.me, 5000, f.sink);
    const auto xp = p->xp;
    for (int i = 0; i < 20 * 40 && !f.zone.find(f.me)->dead; ++i) {
      p = f.zone.find(f.me);
      const MobEntity* m = f.zone.find_mob(raider);
      REQUIRE(m);
      p->pos = {m->pos.x + 1.5f, 0, m->pos.z};
      p->hp = 1;
      f.zone.tick(++f.t, f.sink);
    }
    REQUIRE(f.zone.find(f.me)->dead);
    if (city) CHECK(f.zone.find(f.me)->xp == xp);
    else CHECK(f.zone.find(f.me)->xp < xp);
  }
}

TEST_CASE("events: nor does the poison of a raider who fell first", "[events][siege][zone]") {
  Field f(siege());
  f.def.posts = {{60, 60}};
  f.begin();
  f.zone.grant_xp(f.me, 5000, f.sink);
  const EntityId raider = f.of(EventRole::Raider).at(0);
  f.zone.force_effect(f.me, spell("rotting_grip"), 20, f.sink, raider);
  f.zone.gm_kill_mob(raider, f.sink);
  f.run(20 * 2);
  REQUIRE_FALSE(f.zone.find_mob(raider));
  const auto xp = f.zone.find(f.me)->xp;
  for (int i = 0; i < 20 * 30 && !f.zone.find(f.me)->dead; ++i) {
    f.zone.find(f.me)->hp = 1;
    f.zone.tick(++f.t, f.sink);
  }
  REQUIRE(f.zone.find(f.me)->dead);
  CHECK(f.zone.find(f.me)->xp == xp);
}

TEST_CASE("events: whoever only shops in a city does not make it harder", "[events][siege][zone][content]") {
  for (const EventDef& e : ec().events) {
    if (e.kind != EventKind::Siege) continue;
    INFO(e.id);
    Zone city(*content().find_zone(e.zone), content(), kDt, 70);
    RecordingSink sink;
    std::uint32_t t = 0;
    std::vector<EntityId> shoppers;
    for (int i = 0; i < 4; ++i) shoppers.push_back(city.add_player(geared(as_class(at(static_cast<float>(i) * 2.0f, 5.0f, std::array{"Asta", "Bram", "Cilla", "Dorn"}[static_cast<std::size_t>(i)], e.max_level), "warrior"))));
    city.tick(++t, sink);
    REQUIRE(city.start_event(e, 2.0f, sink));
    for (int i = 0; i < 20 * 40; ++i) city.tick(++t, sink);
    REQUIRE(city.event());
    CHECK(city.event()->players <= 1);
    for (std::size_t i = 0; i < 3; ++i) city.find(shoppers[i])->pos = {e.posts[0].x + static_cast<float>(i), 0, e.posts[0].z};
    for (int i = 0; i < 20; ++i) city.tick(++t, sink);  // (looked at now and then, not every tick)
    CHECK(city.event()->players == 3);
  }
}

TEST_CASE("events: every city falls if nobody comes, and its watch does not give it up cheaply", "[events][siege][zone][content]") {
  int fallen = 0;
  for (std::uint64_t seed = 69; seed < 72; ++seed)  // (one fight may go lightly for them)
    for (const EventDef& e : ec().events) {
      if (e.kind != EventKind::Siege) continue;
      INFO(e.id << ", seed " << seed);
      Zone city(*content().find_zone(e.zone), content(), kDt, seed);
      RecordingSink sink;
      std::uint32_t t = 0;
      for (int i = 0; i < 40; ++i) city.tick(++t, sink);
      REQUIRE(city.start_event(e, 2.0f, sink));
      int fell = 0;
      std::size_t stood = city.event()->watch.size();
      CHECK(stood == e.posts.size());
      const int most = static_cast<int>(e.seconds + 10.0f) * 20;
      int folk_hurt = 0;
      for (int i = 0; i < most && city.event()->phase <= EventPhase::Running; ++i) {
        city.tick(++t, sink);
        if (city.event()->watch.size() < stood) {
          fell += static_cast<int>(stood - city.event()->watch.size());
          stood = city.event()->watch.size();
        }
        city.for_each_mob([&](const MobEntity& m) { folk_hurt += m.def->civilian && !m.away && m.hp < m.stats.max_hp ? 1 : 0; });
      }
      CHECK(city.event()->phase == EventPhase::Lost);
      CHECK(city.event()->got_through >= e.bears);  // (not by the clock: they got in)
      CHECK(city.event()->slain >= 3);
      CHECK(folk_hurt == 0);
      fallen += fell;
    }
  CHECK(fallen >= 6);
}

// ---------------------------------------------------------------- in the world

TEST_CASE("events: a raid is stopped wave by wave", "[events][zone]") {
  Field f(march());
  REQUIRE(f.zone.start_event(f.def, 3.0f, f.sink));
  CHECK_FALSE(f.zone.start_event(f.def, 3.0f, f.sink));  // one at a time
  f.run(1);
  auto st = f.sink.last<proto::EventState>(f.me);
  REQUIRE(st);
  CHECK(st->phase == 1);
  CHECK(st->name == "The Drill");
  CHECK(st->note == f.def.call);
  CHECK(st->counts);
  CHECK(f.of(EventRole::Raider).empty());
  REQUIRE(f.until(5, [&] { return f.event().phase == EventPhase::Running; }));
  f.run(20);
  auto first = f.of(EventRole::Raider);
  REQUIRE(first.size() == 1);
  // It walks, and has not come far.
  const Vec3 from = f.zone.find_mob(first[0])->pos;
  f.run(20 * 4);
  CHECK(f.zone.find_mob(first[0])->pos.x > from.x + 4.0f);
  f.slay(first[0]);
  // The next wave comes at once, its leader with it.
  REQUIRE(f.until(3, [&] { return f.of(EventRole::Raider).size() == 2; }));
  REQUIRE(f.of(EventRole::Leader).size() == 1);
  CHECK(f.sink.chat_count(f.me, "comes with the last of them") == 1);
  f.run(20);
  st = f.sink.last<proto::EventState>(f.me);
  CHECK(st->phase == 2);
  CHECK(st->done == 1);
  CHECK(st->want == 4);
  CHECK(st->marks.size() == 4);  // three of them, and where they make for
  CHECK(st->tier == 3);
  const auto xp = f.zone.find(f.me)->xp;
  const auto coin = f.zone.find(f.me)->coin;
  for (const auto id : f.of(EventRole::Raider)) f.slay(id);
  f.slay(f.of(EventRole::Leader).at(0));
  REQUIRE(f.until(3, [&] { return f.event().phase == EventPhase::Won; }));
  const PlayerEntity& p = *f.zone.find(f.me);
  CHECK(p.xp > xp);
  CHECK(p.coin > coin);
  CHECK(count_of(p, token_of(f.def)) == 3);
  CHECK(p.quests.deeds().count(tally::kEvent) == 1);
  CHECK(p.quests.deeds().count(tally::kEventRaid) == 1);
  CHECK(p.quests.deeds().count(tally::kEventForemost) == 0);  // nobody else was there
  CHECK(f.sink.chat_count(f.me, "well drilled") == 1);
  f.run(20);
  CHECK(f.sink.last<proto::EventState>(f.me)->phase == 3);
  // And then it is gone, and the next may come.
  REQUIRE(f.until(40, [&] { return f.zone.event() == nullptr; }));
  f.run(1);
  CHECK(f.sink.last<proto::EventState>(f.me)->phase == 0);
  CHECK(f.zone.start_event(f.def, 3.0f, f.sink));
}

TEST_CASE("events: raiders nobody stops get through, and the place is lost", "[events][zone]") {
  Field f(march());
  f.zone.find(f.me)->pos = {300, 0, 300};
  f.def.seconds = 300.0f;
  f.begin();
  REQUIRE(f.until(200, [&] { return f.event().phase == EventPhase::Lost; }));
  CHECK(f.sink.chat_count(f.me, "through!") >= 1);
  CHECK(f.sink.chat_count(f.me, "badly drilled") == 1);
  CHECK(f.of(EventRole::Raider).empty());
  CHECK(f.of(EventRole::Leader).empty());
  CHECK(count_of(*f.zone.find(f.me), token_of(f.def)) == 0);
  CHECK(f.zone.find(f.me)->quests.deeds().count(tally::kEvent) == 0);
}

TEST_CASE("events: a raider drawn off its way goes back to it", "[events][zone]") {
  Field f(march());
  f.begin();
  f.run(20);
  const EntityId id = f.of(EventRole::Raider).at(0);
  MobEntity* m = f.zone.find_mob(id);
  f.zone.find(f.me)->pos = {m->pos.x + 2.0f, 0.0f, 10.0f};
  m->threat.add(f.me, 5.0);
  REQUIRE(f.until(10, [&] { return f.zone.find_mob(id)->state == AiState::Chase; }));
  // They are gone: it forgets them, and marches on to the end of its way.
  f.zone.find(f.me)->pos = {-450, 0, 450};
  f.zone.find_mob(id)->threat.clear();
  REQUIRE(f.until(80, [&] { return f.event().got_through > 0; }));
}

TEST_CASE("events: a rift lets them through until its shards are broken", "[events][zone]") {
  Field f(rift(), 24);
  f.begin();
  auto shards = f.of(EventRole::Shard);
  REQUIRE(shards.size() == 3);
  REQUIRE(f.until(10, [&] { return f.of(EventRole::Through).size() == 3; }));
  f.run(20 * 5);
  CHECK(f.of(EventRole::Through).size() == 3);  // one for each at a time
  auto st = f.sink.last<proto::EventState>(f.me);
  CHECK(st->want == 3);
  CHECK(st->done == 0);
  CHECK(std::count_if(st->marks.begin(), st->marks.end(), [](const auto& m) { return m.what == 2; }) == 3);
  // A shard does nothing to those who strike it.
  MobEntity* struck = f.zone.find_mob(shards[0]);
  struck->threat.add(f.me, 500.0);
  struck->hp -= 10;
  f.zone.find(f.me)->pos = {struck->pos.x + 1.0f, 0, struck->pos.z};
  f.zone.find(f.me)->yaw = 1.5708f;  // (yaw 0 is -z, this is -x)
  f.zone.set_target(f.me, shards[0], f.sink);
  f.zone.set_auto_attack(f.me, true, f.sink);
  REQUIRE(f.until(30, [&] {
    f.zone.find_mob(shards[0])->hp = std::max(f.zone.find_mob(shards[0])->hp, 200);
    const auto it = f.event().parts.find(f.zone.find(f.me)->char_id);
    return it != f.event().parts.end() && it->second.dealt > 0.0;
  }));
  f.run(20 * 4, [&] { f.zone.find_mob(shards[0])->hp = std::max(f.zone.find_mob(shards[0])->hp, 200); });
  f.zone.set_auto_attack(f.me, false, f.sink);
  struck = f.zone.find_mob(shards[0]);
  REQUIRE(struck);
  CHECK(struck->alive());
  CHECK(horizontal_distance(struck->pos, {10, 0, 0}) < 0.5f);
  const auto blows = f.sink.all<proto::CombatEvent>(f.me);
  CHECK(std::none_of(blows.begin(), blows.end(), [&](const auto& e) { return e.source_id == shards[0]; }));
  f.slay(shards[0]);
  REQUIRE(f.until(3, [&] { return f.sink.last<proto::EventState>(f.me)->done == 1; }));
  CHECK(f.sink.chat_count(f.me, "2 still hold") == 1);
  f.slay(shards[1]);
  f.slay(shards[2]);
  // Something forces its way through; nothing else does.
  REQUIRE(f.until(3, [&] { return f.of(EventRole::Leader).size() == 1; }));
  CHECK(f.event().phase == EventPhase::Running);
  f.run(20);
  CHECK(f.sink.last<proto::EventState>(f.me)->goal.find("Slay") == 0);
  f.slay(f.of(EventRole::Leader)[0]);
  REQUIRE(f.until(3, [&] { return f.event().phase == EventPhase::Won; }));
  CHECK(f.of(EventRole::Through).empty());  // what came through is gone with it
  CHECK(f.zone.find(f.me)->quests.deeds().count(tally::kEventRift) == 1);
}

TEST_CASE("events: a giant walks its way, and is lost at the end of it", "[events][zone]") {
  Field f(giant());
  f.zone.find(f.me)->pos = {300, 0, 300};
  f.begin();
  const EntityId id = f.of(EventRole::Leader).at(0);
  f.run(20 * 20);
  const float x = f.zone.find_mob(id)->pos.x;
  CHECK(x > -60.0f);
  CHECK(x < -30.0f);  // in no hurry: three quarters of the time there is
  REQUIRE(f.until(110, [&] { return f.event().phase == EventPhase::Lost; }));
  CHECK_FALSE(f.zone.find_mob(id));

  Field g(giant());
  g.begin();
  g.slay(g.of(EventRole::Leader).at(0));
  REQUIRE(g.until(3, [&] { return g.event().phase == EventPhase::Won; }));
  CHECK(g.sink.last<proto::EventState>(g.me)->done == 100);
  CHECK(g.zone.find(g.me)->quests.deeds().count(tally::kEventGiant) == 1);
}

TEST_CASE("events: time runs out on one, and one can be called off", "[events][zone]") {
  Field f(rift(), 24);
  f.def.seconds = 60.0f;
  f.begin();
  REQUIRE(f.until(70, [&] { return f.event().phase == EventPhase::Lost; }));
  CHECK(f.of(EventRole::Shard).empty());
  Field g(rift(), 24);
  g.begin();
  g.zone.stop_event(g.sink);
  CHECK(g.zone.event() == nullptr);
  CHECK(g.of(EventRole::Shard).empty());
  CHECK(g.sink.last<proto::EventState>(g.me)->phase == 0);
  g.zone.stop_event(g.sink);  // (nothing to stop)
  g.run(40);
  CHECK(count_of(*g.zone.find(g.me), token_of(g.def)) == 0);
}

TEST_CASE("events: it grows as more come, as hurt as it was, and never shrinks", "[events][zone]") {
  Field f(giant());
  f.begin();
  MobEntity* m = f.zone.find_mob(f.of(EventRole::Leader).at(0));
  f.zone.find(f.me)->pos = {m->pos.x, 0, 40};
  f.run(20);
  const int full = m->stats.max_hp;
  m->hp = full / 2;
  const EntityId b = f.add("Brenna", 20, m->pos.x, 42);
  f.add("Tiny", 60, m->pos.x, 44);  // (it is grey to them)
  f.run(20);
  CHECK(f.event().players == 2);
  CHECK(m->stats.max_hp == Catch::Approx(full * 1.75).margin(2));
  CHECK(m->hp == Catch::Approx(m->stats.max_hp / 2).margin(m->stats.max_hp / 20));
  f.zone.remove_player(b, f.sink);
  f.run(20);
  CHECK(m->stats.max_hp == Catch::Approx(full * 1.75).margin(2));
}

TEST_CASE("events: everybody is paid for what they did, and those it is beneath are not", "[events][zone]") {
  Field f(giant());
  const EntityId b = f.add("Brenna", 20, 0, 22);
  const EntityId idle = f.add("Idler", 20, 0, 24);
  const EntityId big = f.add("Bigfoot", 60, 0, 26);
  f.begin();
  const EntityId id = f.of(EventRole::Leader).at(0);
  MobEntity* m = f.zone.find_mob(id);
  m->threat.add(f.me, 1.0);
  const auto hit = [&](EntityId who, int seconds) {
    f.run(20 * seconds, [&] {
      MobEntity* g = f.zone.find_mob(id);
      g->hp = g->stats.max_hp;
      PlayerEntity* p = f.zone.find(who);
      p->pos = {g->pos.x + 1.0f, 0, g->pos.z};
      p->yaw = 1.5708f;
      if (p->target != id) f.zone.set_target(who, id, f.sink);
      if (!p->auto_attack) f.zone.set_auto_attack(who, true, f.sink);
    });
    f.zone.set_auto_attack(who, false, f.sink);
  };
  hit(f.me, 25);
  hit(b, 25);
  hit(big, 8);
  const auto& parts = f.event().parts;
  REQUIRE(parts.count(f.zone.find(f.me)->char_id));
  REQUIRE(parts.count(f.zone.find(b)->char_id));
  CHECK(parts.at(f.zone.find(f.me)->char_id).dealt > 0.0);
  CHECK_FALSE(parts.count(f.zone.find(idle)->char_id));
  CHECK_FALSE(parts.count(f.zone.find(big)->char_id));
  const auto xp_b = f.zone.find(b)->xp;
  f.slay(id);
  REQUIRE(f.until(3, [&] { return f.event().phase == EventPhase::Won; }));
  CHECK(count_of(*f.zone.find(b), token_of(f.def)) >= 2);
  CHECK(f.zone.find(b)->xp > xp_b);
  CHECK(count_of(*f.zone.find(idle), token_of(f.def)) == 0);
  CHECK(count_of(*f.zone.find(big), token_of(f.def)) == 0);
  CHECK(f.zone.find(idle)->quests.deeds().count(tally::kEvent) == 0);
}

TEST_CASE("events: a healer who strikes no blow has done their share", "[events][zone]") {
  Field f(giant());
  auto init = with_spells(as_class(at(4, 20, "Mercy", 20), "cleric"), {"minor_mending"});
  const EntityId healer = f.zone.add_player(geared(init));
  f.begin();
  const EntityId id = f.of(EventRole::Leader).at(0);
  f.zone.find_mob(id)->threat.add(f.me, 1000.0);
  for (int i = 0; i < 20 * 30; ++i) {
    PlayerEntity* p = f.zone.find(f.me);
    MobEntity* g = f.zone.find_mob(id);
    p->pos = {g->pos.x + 1.0f, 0, g->pos.z};
    PlayerEntity* h = f.zone.find(healer);
    h->pos = {g->pos.x + 8.0f, 0, g->pos.z + 8.0f};
    h->mana = h->stats.max_mana;
    p->hp = std::max(p->hp, p->stats.max_hp / 4);
    if (h->cast.phase == CastPhase::Idle) {
      f.zone.set_target(healer, f.me, f.sink);
      f.zone.cast_spell(healer, 0, f.me, f.sink);
    }
    f.zone.tick(++f.t, f.sink);
  }
  const auto& parts = f.event().parts;
  REQUIRE(parts.count(f.zone.find(healer)->char_id));
  CHECK(parts.at(f.zone.find(healer)->char_id).healed > 0.0);
  CHECK(parts.at(f.zone.find(healer)->char_id).dealt == 0.0);
  CHECK(parts.at(f.zone.find(f.me)->char_id).taken > 0.0);
  f.slay(id);
  REQUIRE(f.until(3, [&] { return f.event().phase == EventPhase::Won; }));
  CHECK(count_of(*f.zone.find(healer), token_of(f.def)) >= 1);
  // Healing with no event on, or somebody no creature of it hurt, is nothing to it.
  for (const bool on : {false, true}) {
    Field g(giant());
    const EntityId mercy = g.zone.add_player(geared(init));
    if (on) g.begin();
    int back = 0;
    for (int i = 0; i < 20 * 20 && back == 0; ++i) {
      PlayerEntity* p = g.zone.find(g.me);
      PlayerEntity* h = g.zone.find(mercy);
      p->pos = {60, 0, 60};
      h->pos = {63, 0, 60};
      h->mana = h->stats.max_mana;
      if (h->cast.phase == CastPhase::Idle) {
        p->hp = p->stats.max_hp / 4;
        g.zone.set_target(mercy, g.me, g.sink);
        g.zone.cast_spell(mercy, 0, g.me, g.sink);
      }
      g.zone.tick(++g.t, g.sink);
      for (const auto& e : g.sink.all<proto::CombatEvent>(g.me))
        if (e.source_id == mercy) back += static_cast<int>(e.amount);
    }
    CHECK(back > 0);  // it did heal
    if (on) CHECK(g.event().parts.empty());
    else CHECK_FALSE(g.zone.event());
  }
}

TEST_CASE("events: a raid too large for the road comes in parts, and never without its leader", "[events][zone]") {
  EventDef d = march();
  d.waves = {{{"mirefolk_spearman"}, 12}, {{"mirefolk_spearman"}, 12}};
  d.wave_seconds = 5.0f;
  d.bears = 100;
  Field f(d);
  f.zone.find(f.me)->pos = {80, 0, 0};  // near enough to count, too far to be fought
  for (int i = 0; i < 11; ++i) f.add(("Hand" + std::string(1, static_cast<char>('a' + i))).c_str(), 20, 80.0f, static_cast<float>(i - 5));
  f.begin();
  CHECK(f.event().players == 12);
  CHECK(f.of(EventRole::Raider).size() == 60);
  f.run(20 * 10);
  CHECK(f.of(EventRole::Leader).empty());  // the second wave waits for room
  REQUIRE(f.until(90, [&] { return !f.of(EventRole::Leader).empty(); }));
  CHECK(f.of(EventRole::Raider).size() <= 60);
  CHECK(f.event().phase == EventPhase::Running);
}

TEST_CASE("events: companions fight in one for whoever hired them", "[events][companions][zone]") {
  Field f(giant());
  auto init = geared(at(0, 22, "Hirer", 20));
  init.companions = companions_to_json({{"hale_brannock", 7200.0f, 0.0f, 1.0f, CompanionMode::Follow}, {"rhona_vale", 7200.0f, 0.0f, 1.0f, CompanionMode::Follow}});
  const EntityId hirer = f.zone.add_player(init);
  f.run(30);
  f.begin();
  const EntityId id = f.of(EventRole::Leader).at(0);
  f.zone.find(hirer)->pos = {f.zone.find_mob(id)->pos.x + 6.0f, 0, 6};
  f.run(20 * 3);
  f.zone.set_target(hirer, id, f.sink);
  f.zone.companion_command(hirer, CompanionOrder::Attack, "", 0, f.sink);
  REQUIRE(f.until(40, [&] {
    const auto it = f.event().parts.find(f.zone.find(hirer)->char_id);
    return it != f.event().parts.end() && it->second.dealt > 0.0;
  }));
  CHECK(f.event().players == 3);  // two players, and two companions who count as one
  // At a rift, they break the shard they are sent at.
  Field g(rift(), 24);
  init = geared(at(8, 4, "Hirer", 24));
  init.companions = companions_to_json({{"hale_brannock", 7200.0f, 0.0f, 1.0f, CompanionMode::Follow}, {"rhona_vale", 7200.0f, 0.0f, 1.0f, CompanionMode::Follow}});
  const EntityId other = g.zone.add_player(init);
  g.run(30);
  g.begin();
  const EntityId shard = g.of(EventRole::Shard).at(0);
  g.zone.set_target(other, shard, g.sink);
  g.zone.companion_command(other, CompanionOrder::Attack, "", 0, g.sink);
  REQUIRE(g.until(60, [&] {
    const MobEntity* m = g.zone.find_mob(shard);
    return !m || !m->alive() || m->hp < m->stats.max_hp * 9 / 10;
  }));
}

TEST_CASE("events: who has gone takes nothing from the shares of those who stay", "[events][zone]") {
  Field f(giant());
  const EntityId b = f.add("Brenna", 20, 0, 22);
  f.begin();
  const EntityId id = f.of(EventRole::Leader).at(0);
  f.zone.find_mob(id)->threat.add(b, 100000.0);
  const auto hit = [&](EntityId who, int seconds) {
    f.run(20 * seconds, [&] {
      MobEntity* g = f.zone.find_mob(id);
      g->hp = g->stats.max_hp;
      PlayerEntity* p = f.zone.find(who);
      p->pos = {g->pos.x + 1.0f, 0, g->pos.z};
      p->yaw = 1.5708f;
      if (p->target != id) f.zone.set_target(who, id, f.sink);
      if (!p->auto_attack) f.zone.set_auto_attack(who, true, f.sink);
    });
    f.zone.set_auto_attack(who, false, f.sink);
  };
  const EntityId c = f.add("Corin", 20, 0, 24);
  hit(b, 40);
  f.zone.find(b)->pos = {60, 0, 60};
  hit(c, 3);
  f.zone.find(c)->pos = {60, 0, 60};
  hit(f.me, 12);
  f.run(25);
  REQUIRE(f.event().parts.size() == 3);
  CHECK(f.sink.last<proto::EventState>(f.me)->tier < 3);
  f.zone.remove_player(b, f.sink);
  f.run(25);
  CHECK(f.event().parts.size() == 3);  // (kept for her, should she be back in time)
  CHECK(f.sink.last<proto::EventState>(f.me)->tier == 3);
  f.slay(id);
  REQUIRE(f.until(3, [&] { return f.event().phase == EventPhase::Won; }));
  CHECK(f.sink.chat_count(f.me, "You were among the foremost.") == 1);
  CHECK(f.zone.find(f.me)->quests.deeds().count(tally::kEventForemost) == 1);
  // Once it is over, what one was paid for is what one is shown, whoever leaves then.
  f.run(25);
  const int paid = f.sink.last<proto::EventState>(c)->tier;
  CHECK(paid > 0);
  CHECK(paid < 3);
  f.zone.remove_player(f.me, f.sink);
  f.run(25);
  CHECK(f.event().phase == EventPhase::Won);
  CHECK(f.sink.last<proto::EventState>(c)->tier == paid);
}

TEST_CASE("events: what works slowly counts too, and wounds from an earlier one do not", "[events][companions][zone]") {
  const auto spell = [](const char* id) -> const AbilityDef& {
    const AbilityDef* a = content().find_spell(id);
    REQUIRE(a);
    return *a;
  };
  Field f(giant());
  auto init = geared(at(60, 60, "Hirer", 20));
  init.companions = companions_to_json({{"hale_brannock", 7200.0f, 0.0f, 1.0f, CompanionMode::Follow}});
  const EntityId hirer = f.zone.add_player(init);
  const EntityId healer = f.add("Mercy", 20, 62, 60, "cleric");
  f.run(30);
  f.zone.find(f.me)->event_hurt = {f.t, 50.0};
  f.begin();
  CHECK(f.zone.find(f.me)->event_hurt.tick == 0);
  CHECK(f.zone.find(f.me)->event_hurt.wounds == 0.0);
  const EntityId giant_id = f.of(EventRole::Leader).at(0);
  MobEntity* leader = f.zone.find_mob(giant_id);
  MobEntity* pet = nullptr;
  f.zone.for_each_mob([&](const MobEntity& m) {
    if (m.owner == hirer) pet = f.zone.find_mob(m.id);
  });
  REQUIRE(pet);
  const EntityId pet_id = pet->id;
  const auto part = [&](EntityId who) {
    const auto it = f.event().parts.find(f.zone.find(who)->char_id);
    return it == f.event().parts.end() ? EventPart{} : it->second;
  };
  // Poison of the giant's in a companion is a blow taken, for whoever hired them...
  f.zone.force_effect(pet_id, spell("venom_mist"), 20, f.sink, giant_id);
  f.run(20 * 7);
  CHECK(part(hirer).taken > 0.0);
  // ... and what a lasting spell heals of it counts for its caster: as much as it healed.
  pet = f.zone.find_mob(pet_id);
  REQUIRE(pet);
  CHECK(pet->event_hurt.tick > 0);
  pet->hp = pet->stats.max_hp / 2;
  f.zone.force_effect(pet_id, spell("soothing_glow"), 20, f.sink, healer);
  f.run(20 * 7);
  CHECK(part(healer).healed > 0.0);
  const double full = part(healer).healed;
  for (int i = 0; i < 20 * 7; ++i) {
    pet = f.zone.find_mob(pet_id);
    pet->hp = pet->stats.max_hp;
    f.run(1);
  }
  CHECK(part(healer).healed < full * 1.5);
  // A drain's ticks heal its caster, if the event's creatures hurt them.
  for (const bool hurt : {false, true}) {
    f.zone.force_effect(giant_id, spell("soul_siphon"), 20, f.sink, f.me);
    for (int i = 0; i < 20 * 7; ++i) {
      PlayerEntity* p = f.zone.find(f.me);
      p->pos = {-60, 0, -60};
      p->hp = p->stats.max_hp / 2;
      p->event_hurt = hurt ? EventHurt{f.t, 1.0e6} : EventHurt{};
      leader = f.zone.find_mob(giant_id);
      leader->hp = leader->stats.max_hp;
      f.zone.tick(++f.t, f.sink);
    }
    CHECK(part(f.me).dealt > 0.0);
    CHECK((part(f.me).healed > 0.0) == hurt);
  }
}

TEST_CASE("events: with no room for a token, it is paid in coin", "[events][zone]") {
  Field f(giant());
  PlayerEntity& p = *f.zone.find(f.me);
  while (f.zone.give(f.me, "training_sword", 1, f.sink)) {}
  f.begin();
  const auto coin = p.coin;
  f.slay(f.of(EventRole::Leader).at(0));
  REQUIRE(f.until(3, [&] { return f.event().phase == EventPhase::Won; }));
  CHECK(count_of(p, token_of(f.def)) == 0);
  CHECK(p.coin >= coin + static_cast<std::uint64_t>(3 * vendor_sell_price(content().find_item(token_of(f.def))->value, p.stats.stats.cha, content().rules.economy)));
  CHECK(f.sink.chat_count(f.me, "Your pack is full") >= 1);
}

// ---------------------------------------------------------------- over the wire

namespace {

using wire::Client;
using wire::Harness;

void make_admin(Harness& h, const std::string& user) {
  Client first(h);
  first.hello();
  REQUIRE(first.tls_login(user, "password123", true).ok);
  h.server->on_disconnect(first.peer);
  h.db.post([user](ef::db::Repository& repo, ef::db::DbWorker&) { REQUIRE(repo.set_account_admin(user, true) == ef::db::DbStatus::Ok); });
}

void enter(Harness& h, Client& c, const std::string& user, const std::string& name) {
  c.login(user, "password123", false);
  c.send(proto::CharCreate{name, "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  c.send(proto::EnterWorld{h.last<proto::CharCreateResult>(c.peer)->character.id});
  h.tick(2);
}

int told(const Harness& h, const Client& c, const std::string& needle) {
  int n = 0;
  for (const auto& m : h.received<proto::ChatMessage>(c.peer)) n += m.text.find(needle) != std::string::npos ? 1 : 0;
  return n;
}

}  // namespace

TEST_CASE("events over the wire: called, cried by the herald, gone to, and over", "[events][server]") {
  Harness h(200, false, "");
  make_admin(h, "alice");
  Client a(h), b(h);
  enter(h, a, "alice", "Aldric");
  b.login_and_enter("bobby", "Brenna");
  h.tick(25);
  REQUIRE(h.last<proto::WorldEvents>(b.peer));
  CHECK(h.last<proto::WorldEvents>(b.peer)->events.empty());
  b.cmd("events");
  CHECK(told(h, b, "All is quiet") == 1);
  b.cmd("gm event start raid_emberglade");
  h.tick();
  CHECK(h.last<proto::WorldEvents>(b.peer)->events.empty());  // not everybody's to call
  a.cmd("gm event list");
  CHECK(told(h, a, "raid_emberglade (1-8)") == 1);
  a.cmd("gm event start nothing");
  CHECK(told(h, a, "unknown event 'nothing'") == 1);

  Zone* city = h.server->zone("emberhold");
  REQUIRE(city);
  const NpcEntity* herald = city->herald();
  REQUIRE(herald);
  EntityId bid = 0;
  city->for_each_player([&](const PlayerEntity& p) { if (p.name == "Brenna") bid = p.id; });
  city->find(bid)->pos = {herald->pos.x + 3.0f, herald->pos.y, herald->pos.z};
  a.cmd("gm event start raid_emberglade");
  h.tick(25);
  const EventDef* e = h.content.events.find("raid_emberglade");
  REQUIRE(e);
  auto on = h.last<proto::WorldEvents>(b.peer);
  REQUIRE(on->events.size() == 1);
  CHECK(on->events[0].id == e->id);
  CHECK(on->events[0].suits);
  CHECK(on->events[0].may_go);
  CHECK(on->events[0].seconds > 100);
  const auto lines = h.received<proto::ChatMessage>(b.peer);
  CHECK(std::any_of(lines.begin(), lines.end(), [&](const auto& m) { return m.speaker == herald->id && m.text == e->call; }));
  CHECK(told(h, b, "/events go") >= 1);
  // It is news once, not every second.
  const auto news = h.received<proto::WorldEvents>(b.peer).size();
  h.tick(100);
  CHECK(h.received<proto::WorldEvents>(b.peer).size() == news);
  a.cmd("gm event start rift_emberglade");
  CHECK(told(h, a, "is on already") == 1);

  b.send(proto::EventGo{"rift_emberglade"});
  CHECK(told(h, b, "That is over.") == 1);
  b.send(proto::EventGo{e->id});
  h.tick(30);
  REQUIRE(h.last<proto::EnterWorldResult>(b.peer)->zone_change);
  Zone* field = h.server->zone("emberglade");
  REQUIRE(field);
  const PlayerEntity* there = nullptr;
  field->for_each_player([&](const PlayerEntity& p) { if (p.name == "Brenna") there = &p; });
  REQUIRE(there);
  CHECK(horizontal_distance(there->pos, {e->muster.x, 0, e->muster.z}) < 3.0f);
  h.tick(25);
  REQUIRE(h.last<proto::EventState>(b.peer));
  CHECK(h.last<proto::EventState>(b.peer)->id == e->id);
  CHECK_FALSE(h.last<proto::WorldEvents>(b.peer)->events.at(0).may_go);
  b.cmd("events go");
  CHECK(told(h, b, "already") >= 1);
  // Whoever goes on to another zone is told again, though nothing about it has changed for them.
  for (const char* where : {"gm tp saltmarsh_fens 0 0", "gm tp briarwatch_wood 0 0"}) {
    const auto before = h.received<proto::WorldEvents>(a.peer).size();
    a.cmd(where);
    h.tick(30);
    CHECK(h.received<proto::WorldEvents>(a.peer).size() == before + 1);
    CHECK(h.last<proto::WorldEvents>(a.peer)->events.size() == 1);
  }

  a.cmd("gm event stop");
  h.tick(25);
  CHECK(h.last<proto::WorldEvents>(b.peer)->events.empty());
  CHECK(h.last<proto::EventState>(b.peer)->phase == 0);
  a.cmd("gm event stop");
  CHECK(told(h, a, "No world event is on") == 1);
  a.cmd("gm event");
  CHECK(told(h, a, "Usage: /gm event list") == 1);
}

TEST_CASE("events over the wire: they come by themselves, to a land nobody was in", "[events][server]") {
  Harness h(200, false, "", 1);
  Client a(h);
  a.login_and_enter("alice", "Aldric");
  h.tick(25);
  const auto first = static_cast<int>(h.content.events.rules.first_seconds);
  h.now += first - 30;
  h.tick(20);
  CHECK(h.last<proto::WorldEvents>(a.peer)->events.empty());
  h.now += 40;
  h.tick(40);
  const auto on = h.last<proto::WorldEvents>(a.peer);
  REQUIRE(on->events.size() == 1);
  CHECK(on->events[0].min_level == 1);
  CHECK(on->events[0].suits);
  // Its zone stays up for it, with nobody there.
  const std::string zid = on->events[0].zone_id;
  h.tick(20 * 30);
  REQUIRE(h.server->zone(zid));
  CHECK(h.server->zone(zid)->event());
}

TEST_CASE("events over the wire: one that is lost leads to the next", "[events][siege][server]") {
  Harness h(200, false, "");
  make_admin(h, "alice");
  Client a(h);
  enter(h, a, "alice", "Aldric");
  a.cmd("gm setlevel 6");
  a.cmd("gm event start rift_emberglade now");
  h.tick(25);
  auto on = h.last<proto::WorldEvents>(a.peer);
  REQUIRE(on->events.size() == 1);
  CHECK(on->events[0].stakes == "If it is lost, Emberhold is next.");
  // Nobody goes: its time runs out.
  const EventDef* rift = h.content.events.find("rift_emberglade");
  h.tick(static_cast<int>(rift->seconds + h.content.events.rules.linger_seconds + 10.0f) * 20);
  CHECK(told(h, a, "Word from") == 1);
  CHECK(h.last<proto::WorldEvents>(a.peer)->events.empty());
  h.now += static_cast<double>(h.content.events.rules.follow_seconds) + 5.0;
  h.tick(40);
  on = h.last<proto::WorldEvents>(a.peer);
  REQUIRE(on->events.size() == 1);
  CHECK(on->events[0].id == "siege_emberhold");
  CHECK(on->events[0].kind == 3);
  CHECK(on->events[0].stakes.empty());
  // One called off leads to nothing.
  a.cmd("gm event stop");
  h.now += static_cast<double>(h.content.events.rules.follow_seconds) + 5.0;
  h.tick(40);
  CHECK(h.last<proto::WorldEvents>(a.peer)->events.empty());
  // Nor does one called off when it was lost already, and is still being told of.
  a.cmd("gm event start rift_emberglade now");
  h.tick(static_cast<int>(rift->seconds + 10.0f) * 20);
  CHECK(told(h, a, "Word from") == 2);
  a.cmd("gm event stop");
  h.now += static_cast<double>(h.content.events.rules.follow_seconds) + 5.0;
  h.tick(40);
  CHECK(h.last<proto::WorldEvents>(a.peer)->events.empty());
}

TEST_CASE("hostile event traffic never crashes the server", "[events][server][fuzz]") {
  Harness h(200, false, "");
  make_admin(h, "alice");
  Client a(h), b(h), c(h);
  c.send(proto::EventGo{"raid_emberglade"});  // before saying hello
  enter(h, a, "alice", "Aldric");
  b.login_and_enter("bobby", "Brenna");
  b.send(proto::EventGo{""});
  b.send(proto::EventGo{std::string(32, '\xff')});
  a.cmd("gm event start raid_emberglade now");
  a.cmd("gm event start");
  a.cmd("gm event " + std::string(200, 'z'));
  h.tick(30);
  for (int i = 0; i < 60; ++i) b.send(proto::EventGo{"raid_emberglade"});  // more often than anybody clicks
  h.tick(40);
  Rng rng(9);
  for (int i = 0; i < 300; ++i) {
    std::vector<std::uint8_t> pkt = proto::encode_packet(proto::EventGo{"raid_emberglade"});
    pkt.resize(static_cast<std::size_t>(rng.range(1, static_cast<int>(pkt.size()))));
    for (std::size_t k = 1; k < pkt.size(); ++k)
      if (rng.chance(0.3)) pkt[k] = static_cast<std::uint8_t>(rng.range(0, 255));
    h.server->on_packet(a.peer, 0, pkt);
    if (i % 20 == 0) h.tick();
  }
  h.tick(20);
  CHECK(h.server->zone("emberhold"));
}
