// Phase 54: each starting city's groom sees to the mounts at the stablemaster's rail by day, round and round: fills a
// bucket at the water butt, waters the two troughs, takes a brush from the stand and brushes each mount in turn, with
// what each task holds in its hand, turned to what it works at, now and then saying so (a route's `tasks`).
// Phase 58: and each city's smith and washer work rounds of their own the same way (by the crafting yard; by the well).
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "zone_support.hpp"

using namespace zt;
using json = nlohmann::json;

namespace {

constexpr std::uint32_t kLater = 1u << 30;
const char* const kCities[] = {"emberhold", "thornwood", "cragmouth"};
const char* const kTrades[] = {"groom", "smith", "washer"};  // Phase 58: the smith and the washer

EntityId groom_of(const Zone& zone, const std::string& city, const std::string& kind = "groom") {
  EntityId id = 0;
  zone.for_each_mob([&](const MobEntity& m) {
    if (m.alive() && !m.away && m.def->id == city + "_" + kind) id = m.id;
  });
  return id;
}

// (By pointer: a reference returned from a call given a temporary string reads as dangling to the compiler.)
const MobSpawn* round_of(const std::string& city, const std::string& kind = "groom") {
  const ZoneDef* z = content().find_zone(city);
  REQUIRE(z != nullptr);
  for (const auto& sp : z->spawns)
    if (sp.mob == city + "_" + kind) return &sp;
  FAIL("no " << kind << " in " << city);
  return nullptr;
}

const BarkSet* barks_of(const std::string& mob) {
  const int i = content().social.find_barks(content().find_mob(mob)->barks);
  REQUIRE(i >= 0);
  return &content().social.barks[static_cast<std::size_t>(i)];
}

Vec3 point(const MobSpawn& sp, int i) {
  const auto k = static_cast<std::size_t>(2 * i);
  return {sp.route[k], 0.0f, sp.route[k + 1]};
}

bool faces(const MobEntity& m, float x, float z) {
  const float want = std::atan2(-(x - m.pos.x), -(z - m.pos.z));
  return std::abs(std::remainder(m.yaw - want, 2.0f * 3.14159265f)) < 0.05f;
}

std::string held(const MobEntity& m) {
  return m.carry < 0 ? std::string{} : m.def->loads.at(static_cast<std::size_t>(m.carry));
}

struct Stable {
  RecordingSink sink;
  Zone zone;
  std::uint32_t t = 0;
  EntityId p = 0;
  std::string city;
  std::string kind;

  explicit Stable(const std::string& id, std::string trade = "groom")
      : zone(*content().find_zone(id), content(), kDt, 54), city(id), kind(std::move(trade)) {
    zone.set_night(false);
    zone.set_day(7);
    const MobSpawn& sp = *round_of(id, kind);
    p = zone.add_player(at(sp.route[0], sp.route[1] - 4.0f, "Onlooker", 5));  // (on the road side of the rail)
    tick();
  }
  void tick(int n = 1) {
    while (n-- > 0) zone.tick(++t, sink);
  }
  bool until(int limit, const std::function<bool()>& done) {
    for (int i = 0; i < limit; ++i) {
      tick();
      sink.clear();
      if (done()) return true;
    }
    return false;
  }
  MobEntity& groom() {
    const EntityId id = groom_of(zone, city, kind);
    REQUIRE(id != 0);
    return *zone.find_mob(id);
  }
  // Near enough to hear it, wherever it has got to (and never in its way).
  void keep_near() {
    PlayerEntity& me = *zone.find(p);
    const MobEntity& g = groom();
    // (On the road side of the rail: -z in Emberhold, whose stable faces the road that way; -x in the others.)
    me.pos = city == "emberhold" ? Vec3{g.pos.x, 0.0f, g.pos.z - 4.0f} : Vec3{g.pos.x - 4.0f, 0.0f, g.pos.z};
    me.hp = me.stats.max_hp;
  }
};

}  // namespace

TEST_CASE("Phase 54: each city's groom fills a bucket, waters the troughs, then brushes each mount, round and round", "[zone][town][grooms]") {
  // (Phase 58: and its smith and washer work their rounds the same way.)
  for (const char* city : kCities)
  for (const char* kind : kTrades) {
    INFO(city << " " << kind);
    Stable s(city, kind);
    const MobSpawn& sp = *round_of(city, kind);
    const BarkSet& b = *barks_of(std::string(city) + "_" + kind);
    REQUIRE(sp.tasks.size() == sp.route.size() / 2);
    std::map<int, int> done;  // stop -> times worked at
    std::map<int, float> lasted;  // stop -> seconds worked, the last time
    std::set<std::string> lines_said;
    int working_told = 0;
    int start_tick = -1;
    int at = -1;
    std::string carried;
    bool was_working = false;
    for (int i = 0; i < 20 * 60 * 8; ++i) {
      if (i % 40 == 0) s.keep_near();
      s.tick();
      MobEntity& g = s.groom();
      CHECK_FALSE((g.working && g.chat != ChatStep::None));  // never talking at its work
      CHECK(g.shop == ShopStep::None);  // (Phase 58: at its work or between, it never goes to a hawker's tray)
      if (g.working && !was_working) {
        at = g.patrol_at;
        REQUIRE(at >= 0);
        const auto& task = sp.tasks.at(static_cast<std::size_t>(at));
        CHECK(task.set);
        CHECK(held(g) == task.hold);
        CHECK(faces(g, task.face_x, task.face_z));
        CHECK(horizontal_distance(g.pos, point(sp, at)) < 0.6f);
        start_tick = i;
        ++done[at];
      } else if (!g.working && was_working) {
        lasted[at] = static_cast<float>(i - start_tick) / 20.0f;
        carried = held(g);
      } else if (!g.working && g.state == AiState::Wander && !carried.empty()) {
        CHECK(held(g) == carried);  // what it worked with, carried on to the next stop
      }
      if (g.working) CHECK(horizontal_distance(g.pos, point(sp, g.patrol_at)) < 0.6f);
      was_working = g.working;
      for (const auto& sn : s.sink.all<proto::Snapshot>(s.p))
        for (const auto& e : sn.entities)
          if (e.entity_id == g.id && (e.flags2 & kFlag2Working) != 0) ++working_told;
      for (const auto& e : s.sink.all<proto::EntityEquipment>(s.p))
        if (e.entity_id == g.id) CHECK(e.carry == held(g));
      for (const auto& c : s.sink.all<proto::ChatMessage>(s.p))
        if (c.from_name == g.def->name) lines_said.insert(c.text);
      s.sink.clear();
    }
    // Every stop's task, more than once in eight minutes, for as long as it says.
    for (std::size_t k = 0; k < sp.tasks.size(); ++k) {
      INFO("stop " << k);
      CHECK(done[static_cast<int>(k)] >= 3);
      CHECK(std::abs(lasted[static_cast<int>(k)] - sp.tasks[k].work) < 0.2f);
    }
    CHECK(working_told > 0);
    // It said something at its work, and every chore line it said is one of its own.
    int chores = 0;
    for (const auto& line : lines_said)
      for (const auto& [key, list] : b.chores)
        if (std::find(list.begin(), list.end(), line) != list.end()) ++chores;
    CHECK(chores >= 2);
  }
}

TEST_CASE("Phase 54: the groom holds a bucket at the butt and troughs and a brush at the mounts", "[content][town][grooms]") {
  for (const char* city : kCities) {
    INFO(city);
    const MobSpawn& sp = *round_of(city);
    const MobDef& def = *content().find_mob(std::string(city) + "_groom");
    CHECK(def.civilian);
    CHECK(def.loads == std::vector<std::string>{"carry_bucket", "carry_brush"});
    CHECK(sp.linger);
    CHECK(sp.loop);
    CHECK(sp.hours == SpawnHours::Day);
    int buckets = 0;
    int brushes = 0;
    int takes_brush = 0;
    for (const auto& task : sp.tasks) {
      REQUIRE(task.set);
      buckets += task.hold == "carry_bucket" ? 1 : 0;
      brushes += task.hold == "carry_brush" ? 1 : 0;
      takes_brush += task.hold.empty() && task.has_then && task.then == "carry_brush" ? 1 : 0;
    }
    CHECK(buckets == 3);  // the butt, and each trough
    CHECK(takes_brush == 1);  // at the stand, empty-handed (the bucket left by the butt)
    CHECK(brushes == 4);  // each of the four mounts
    // A mount at the rail, before each place it brushes.
    int mounts = 0;
    for (const auto& n : content().npcs)
      if (n.role == "mount" && n.zone == city)
        for (std::size_t k = 0; k < sp.tasks.size(); ++k)
          if (sp.tasks[k].say == "brush" && std::hypot(sp.tasks[k].face_x - n.x, sp.tasks[k].face_z - n.z) < 1.6f) ++mounts;
    CHECK(mounts == 4);
  }
}

TEST_CASE("Phase 58: the smith heats, hammers and quenches at its smithy; the washer draws, fills, scrubs and hangs out", "[content][town][grooms]") {
  for (const char* city : kCities) {
    INFO(city);
    {
      const MobSpawn& sp = *round_of(city, "smith");
      const MobDef& def = *content().find_mob(std::string(city) + "_smith");
      CHECK(def.civilian);
      CHECK(def.model == "pf_black_smith");
      CHECK(def.loads == std::vector<std::string>{"carry_tongs", "carry_hammer"});
      CHECK((sp.linger && sp.loop && sp.hours == SpawnHours::Day));
      std::vector<std::string> says;
      for (const auto& task : sp.tasks) {
        REQUIRE(task.set);
        CHECK(task.hold == (task.say == "hammer" ? "carry_hammer" : "carry_tongs"));
        says.push_back(task.say);
      }
      CHECK(says == std::vector<std::string>{"heat", "hammer", "heat", "hammer", "quench"});
    }
    {
      const MobSpawn& sp = *round_of(city, "washer");
      const MobDef& def = *content().find_mob(std::string(city) + "_washer");
      CHECK(def.civilian);
      CHECK(def.loads == std::vector<std::string>{"carry_bucket", "carry_washboard", "carry_linen"});
      CHECK((sp.linger && sp.loop && sp.hours == SpawnHours::Day));
      std::vector<std::string> says;
      std::vector<std::string> holds;
      for (const auto& task : sp.tasks) {
        REQUIRE(task.set);
        says.push_back(task.say);
        holds.push_back(task.hold);
      }
      CHECK(says == std::vector<std::string>{"draw", "tub", "scrub", "hang", "hang"});
      CHECK(holds == std::vector<std::string>{"carry_bucket", "carry_bucket", "carry_washboard", "carry_linen", "carry_linen"});
      CHECK((sp.tasks[1].has_then && sp.tasks[1].then == "carry_washboard"));  // (the bucket left by the tub, the board taken up)
      CHECK((sp.tasks[2].has_then && sp.tasks[2].then == "carry_linen"));
      CHECK((sp.tasks[4].has_then && sp.tasks[4].then.empty()));  // (back to the well with nothing: the bucket is there)
      // It draws its water at the city's well: the first task faces the well's wall.
      bool at_well = false;
      for (const auto& o : content().find_zone(city)->obstacles)
        if (std::abs(o.radius - 1.4f) < 0.01f && std::hypot(sp.tasks[0].face_x - o.x, sp.tasks[0].face_z - o.z) < o.radius) at_well = true;
      CHECK(at_well);
    }
  }
}

TEST_CASE("Phase 54: hailed at its work, the groom stops to answer, then goes on with its round", "[zone][town][grooms]") {
  Stable s("emberhold");
  REQUIRE(s.until(20 * 120, [&] { return s.groom().working; }));
  MobEntity& g = s.groom();
  const int stop = g.patrol_at;
  PlayerEntity& me = *s.zone.find(s.p);
  me.pos = {g.pos.x, 0.0f, g.pos.z - 2.0f};
  s.zone.npc_talk(s.p, g.id, s.sink);
  CHECK_FALSE(g.working);
  CHECK(g.task_until == 0);
  CHECK(faces(g, me.pos.x, me.pos.z));
  // It goes on: the next stop's task, there.
  me.pos = {g.pos.x, 0.0f, g.pos.z - 6.0f};
  REQUIRE(s.until(20 * 60, [&] { return s.groom().working; }));
  CHECK(s.groom().patrol_at != stop);
}

TEST_CASE("Phase 54: a fight sends the groom running from its work, and nightfall sends it home", "[zone][town][grooms]") {
  {
    Stable s("thornwood");
    REQUIRE(s.until(20 * 120, [&] { return s.groom().working; }));
    s.groom().frightened = true;
    s.tick();
    CHECK_FALSE(s.groom().working);
    bool worked = false;
    for (int i = 0; i < 20 * 20; ++i) {  // not at any task on its way home
      const EntityId id = groom_of(s.zone, "thornwood");
      if (id == 0) break;  // indoors
      worked = worked || s.zone.find_mob(id)->working;
      s.tick();
    }
    CHECK_FALSE(worked);
  }
  {
    Stable s("cragmouth");
    REQUIRE(s.until(20 * 120, [&] { return s.groom().working; }));
    s.zone.set_night(true);
    s.tick();
    bool worked = false;
    for (int i = 0; i < 20 * 60; ++i) {
      const EntityId id = groom_of(s.zone, "cragmouth");
      if (id == 0) break;  // indoors
      worked = worked || s.zone.find_mob(id)->working;
      s.tick();
    }
    CHECK_FALSE(worked);
    CHECK(groom_of(s.zone, "cragmouth") == 0);  // home, and indoors
  }
}

TEST_CASE("Phase 54: at the brush stand the groom takes up a brush when done, but not when called off", "[zone][town][grooms]") {
  Stable s("emberhold");
  const MobSpawn& sp = *round_of("emberhold");
  int stand = -1;
  for (std::size_t i = 0; i < sp.tasks.size(); ++i)
    if (sp.tasks[i].has_then) stand = static_cast<int>(i);
  REQUIRE(stand >= 0);
  REQUIRE(s.until(20 * 240, [&] { return s.groom().working && s.groom().patrol_at == stand; }));
  CHECK(held(s.groom()).empty());  // (the bucket left by the butt)
  SECTION("done") {
    REQUIRE(s.until(20 * 10, [&] { return !s.groom().working; }));
    CHECK(held(s.groom()) == "carry_brush");
  }
  SECTION("feared") {
    // (Fear runs a mob before the rest of its thinking: the task is called off first, and leaves it empty-handed.)
    AbilityDef fear;
    fear.id = fear.name = fear.stack_group = "test_fear";
    fear.spell = true;
    fear.target = TargetType::Enemy;
    EffectDef e;
    e.type = EffectType::Fear;
    e.duration = 6.0f;
    fear.effects.push_back(e);
    s.zone.force_effect(s.groom().id, fear, 60, s.sink, s.p);
    s.tick(2);
    CHECK_FALSE(s.groom().working);
    CHECK(s.groom().task_until == 0);
    CHECK(held(s.groom()).empty());
  }
  SECTION("nightfall") {
    const EntityId id = s.groom().id;
    s.zone.set_night(true);
    s.tick();
    const MobEntity* g = s.zone.find_mob(id);  // (it may be indoors already: away, though still found)
    REQUIRE(g != nullptr);
    CHECK_FALSE(g->working);
    CHECK(g->task_until == 0);
    CHECK(held(*g).empty());
  }
}

TEST_CASE("Phase 54: at an ordinary stop of a round with tasks, what was bought at a tray is put away", "[zone][town][grooms]") {
  // (A copy of Emberhold whose groom's first stop has no task.)
  ZoneDef def = *content().find_zone("emberhold");
  MobSpawn* sp = nullptr;
  for (auto& x : def.spawns)
    if (x.mob == "emberhold_groom") sp = &x;
  REQUIRE(sp != nullptr);
  sp->tasks[0] = MobSpawn::RouteTask{};
  const Vec3 first = point(*sp, 0);
  RecordingSink sink;
  Zone zone(def, content(), kDt, 54);
  zone.set_night(false);
  zone.set_day(7);
  zone.add_player(at(first.x, first.z - 4.0f, "Onlooker", 5));
  static const std::string ware = "carry_bucket";
  std::uint32_t t = 0;
  bool away = false;  // (gone from the first stop on its round, then on its way back to it)
  bool given = false;
  bool put = false;
  for (int i = 0; i < 20 * 600 && !put; ++i) {
    zone.tick(++t, sink);
    sink.clear();
    const EntityId id = groom_of(zone, "emberhold");
    REQUIRE(id != 0);
    MobEntity& g = *zone.find_mob(id);
    const float d = horizontal_distance(g.pos, first);
    away = away || d > 4.0f;
    if (away && !given && g.state == AiState::Wander && d < 3.0f) {
      g.bought = &ware;  // as if handed it at a tray on the way (after the stops with tasks, which put it away too)
      given = true;
    }
    if (given && g.state == AiState::Idle && d < 0.6f) {
      CHECK(g.bought == nullptr);
      CHECK_FALSE(g.working);  // (and it does nothing there)
      put = true;
    }
  }
  CHECK(put);
}

TEST_CASE("Phase 54: broken tasks and chores are refused", "[content][town][grooms]") {
  auto with = [](const std::function<void(ContentDocs&, json&)>& change) {
    ContentDocs d = read_content_docs(EF_CONTENT_DIR);
    for (auto& z : d.zones["zones"])
      if (z["id"] == "emberhold")
        for (auto& sp : z["spawns"])
          if (sp["mob"] == "emberhold_groom") change(d, sp["patrol"]);
    try {
      (void)parse_content(d);
    } catch (const std::exception& e) {
      return std::string(e.what());
    }
    return std::string{};
  };
  auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  CHECK(with([](ContentDocs&, json&) {}).empty());
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"].erase(pt["tasks"].size() - 1); }), "needs one task (or null) for each of its 8 points"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["linger"] = false; }), "has tasks: it must linger at its points"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"][0]["hold"] = "carry_keg"; }), "holds 'carry_keg', which is not one of"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"][3]["then"] = "carry_keg"; }), "then carries 'carry_keg', which is not one of"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"][0]["say"] = "sing"; }), "says 'sing', which its barks have no chores list for"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"][0]["work"] = 0.5; }), "work must be 1..60 seconds"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"][0]["face"] = {pt["route"][0][0], pt["route"][0][1].get<float>() - 5.0f}; }),
            "must face something 0.3..3 m from its point"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"][0]["face"] = {pt["route"][0][0], pt["route"][0][1].get<float>() - 1.0f}; }),
            "faces nothing solid"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"][1]["sing"] = true; }), "unknown key 'sing'"));
  CHECK(has(with([](ContentDocs&, json& pt) { pt["tasks"][1] = 3; }), "must be null or {face, work, hold, say, then}"));
  CHECK(with([](ContentDocs&, json& pt) { pt["tasks"][1] = nullptr; }).empty());  // an ordinary stop
  CHECK(has(with([](ContentDocs&, json& pt) { pt.erase("route"); pt["road"] = 0; pt["from"] = 0; pt["to"] = 1; pt.erase("loop"); pt.erase("linger"); }),
            "has tasks but no route"));
  CHECK(has(with([](ContentDocs& d, json&) {
              for (auto& b : d.social["town"]["barks"])
                if (b["id"] == "emberhold_folk") b["chores"]["fill"] = json::array();
            }),
            "chores.fill must hold 1..32 lines"));
  CHECK(has(with([](ContentDocs& d, json&) {
              for (auto& b : d.social["town"]["barks"])
                if (b["id"] == "emberhold_folk") b["chores"]["fill"].push_back("Fill it for {player}.");
            }),
            "chores.fill line"));
  CHECK(has(with([](ContentDocs& d, json&) {
              for (auto& b : d.social["town"]["barks"])
                if (b["id"] == "emberhold_folk") b["chores"]["Fill Up"] = {"Up it comes."};
            }),
            "chores key 'Fill Up' must be"));
}
