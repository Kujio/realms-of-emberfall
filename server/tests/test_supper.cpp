// Phase 55: supper by the fire. At nightfall a camp with food by its fire (a find with a meal) has supper before it
// turns in: once the watch has built the fire up, one member takes one from the pile to the fire and cooks it there
// (the meal's cook visual over the fire), serves it with a word, and all of them eat at their seats, each with its
// portion in hand; then they turn in. A cry, dawn or the cook struck down calls it off.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "zone_support.hpp"

using namespace zt;
using json = nlohmann::json;

namespace {

// A camp of `count` round a solid fire at the origin (as the generated camps have).
ZoneDef supper_camp(const char* mob, int count) {
  ZoneDef zd = test_zone();
  MobSpawn sp{mob, 0, 0, count, 10.0f};
  sp.camp = true;
  zd.spawns.push_back(sp);
  zd.obstacles.push_back(Obstacle{0.0f, 0.0f, 0.9f});
  return zd;
}

// Nobody off on errands or at day chores (unless a test asks), a short cook and a supper long enough to hear a word over.
Content supper_content() {
  Content c = content();
  c.social.camp_use_gap_min = c.social.camp_use_gap_max = 3000.0f;
  c.social.camp_errand_gap_min = c.social.camp_errand_gap_max = 3000.0f;
  c.social.camp_cook_min = c.social.camp_cook_max = 5.0f;
  c.social.camp_supper_min = c.social.camp_supper_max = 30.0f;
  return c;
}

void run(Zone& zone, RecordingSink& sink, std::uint32_t& t, float seconds) {
  for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) zone.tick(++t, sink);
}

template <class F>
bool run_until(Zone& zone, RecordingSink& sink, std::uint32_t& t, float seconds, F done) {
  for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) {
    zone.tick(++t, sink);
    if (done()) return true;
  }
  return false;
}

std::vector<EntityId> members(const Zone& zone) {
  std::vector<EntityId> out;
  zone.for_each_mob([&](const MobEntity& e) {
    if (e.alive()) out.push_back(e.id);
  });
  return out;
}

EntityId seat_of(Zone& zone, int seat) {
  for (EntityId id : members(zone))
    if (zone.find_mob(id)->camp_seat == seat) return id;
  return 0;
}

Vec3 seat_point(int seat, int count) {
  const auto [x, z] = camp_seat(MobSpawn{"", 0, 0, count, 0.0f}, seat, content().social.camp_seat_radius);
  return {x, 0, z};
}

const BarkSet& bark_set(const char* id) {
  const int i = content().social.find_barks(id);
  REQUIRE(i >= 0);
  return content().social.barks[static_cast<std::size_t>(i)];
}

int meal_find(const char* set) {
  const auto& finds = bark_set(set).finds;
  for (std::size_t i = 0; i < finds.size(); ++i)
    if (finds[i].has_meal()) return static_cast<int>(i);
  FAIL("no meal");
  return -1;
}

int find_without_meal(const char* set) {
  const auto& finds = bark_set(set).finds;
  for (std::size_t i = 0; i < finds.size(); ++i)
    if (!finds[i].has_meal() && !finds[i].left.empty()) return static_cast<int>(i);
  FAIL("every find is a meal");
  return -1;
}

// The cook: the one taking food to the fire or cooking it (0 = none).
EntityId cook_of(Zone& zone) {
  for (EntityId id : members(zone))
    if (zone.find_mob(id)->chore_meal) return id;
  return 0;
}

int eating(Zone& zone) {
  int n = 0;
  for (EntityId id : members(zone)) n += zone.find_mob(id)->eating ? 1 : 0;
  return n;
}

std::optional<std::vector<proto::CampPile>> stock_seen(const RecordingSink& sink, EntityId to) {
  std::optional<std::vector<proto::CampPile>> piles;
  for (const auto& m : sink.all<proto::CampStock>(to))
    if (m.camp == 0) piles = m.piles;
  return piles;
}

int stock_count(const RecordingSink& sink, EntityId to, const std::string& visual) {
  int n = 0;
  if (const auto piles = stock_seen(sink, to))
    for (const auto& p : *piles)
      if (p.visual == visual) n += p.count;
  return n;
}

const proto::CampPile* pile_of(const std::optional<std::vector<proto::CampPile>>& piles, const std::string& visual) {
  if (piles)
    for (const auto& p : *piles)
      if (p.visual == visual) return &p;
  return nullptr;
}

// What `to` was last told `who` carries ("" = nothing; nullopt = never told).
std::optional<std::string> carry_seen(const RecordingSink& sink, EntityId to, EntityId who) {
  std::optional<std::string> carry;
  const auto it = sink.packets.find(to);
  if (it == sink.packets.end()) return carry;
  for (const auto& pk : it->second) {
    proto::EntitySpawn sp;
    proto::EntityEquipment eq;
    if (proto::decode_packet(pk, sp)) {
      if (sp.entity_id == who) carry = sp.carry;
    } else if (proto::decode_packet(pk, eq)) {
      if (eq.entity_id == who) carry = eq.carry;
    }
  }
  return carry;
}

bool says_one_of(const RecordingSink& sink, EntityId to, const std::string& who, const std::vector<std::string>& lines) {
  for (const auto& m : sink.all<proto::ChatMessage>(to))
    if (m.channel == kChatSay && m.from_name == who && std::find(lines.begin(), lines.end(), m.text) != lines.end()) return true;
  return false;
}

int said_of(const RecordingSink& sink, EntityId to, const std::vector<std::string>& lines) {
  int n = 0;
  for (const auto& m : sink.all<proto::ChatMessage>(to))
    if (m.channel == kChatSay && std::find(lines.begin(), lines.end(), m.text) != lines.end()) ++n;
  return n;
}

}  // namespace

TEST_CASE("Phase 55: at nightfall a camp cooks what it brought home, eats at its seats, then turns in", "[zone][camp][supper]") {
  const Content c = supper_content();
  Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5501);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
  run(zone, sink, t, 0.1f);
  const int game = meal_find("brigand_camp");
  const CampFind& food = bark_set("brigand_camp").finds[static_cast<std::size_t>(game)];
  zone.leave_find(seat_of(zone, 1), game);
  zone.leave_find(seat_of(zone, 1), game);
  run(zone, sink, t, 2.0f);
  REQUIRE(stock_count(sink, p, food.left) == 2);
  run(zone, sink, t, 20.0f);
  CHECK(cook_of(zone) == 0);  // not by day

  zone.set_night(true);
  // The watch builds the fire up first; then another goes for the food.
  REQUIRE(run_until(zone, sink, t, 120.0f, [&] { return cook_of(zone) != 0; }));
  const EntityId cook = cook_of(zone);
  CHECK(zone.find_mob(cook)->camp_seat != 0);
  CHECK(said_of(sink, p, bark_set("brigand_camp").stoke) == 1);
  // It takes one from the pile, carries it to the fire, and cooks it there: the spit is over the fire.
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return pile_of(stock_seen(sink, p), food.meal.cook) != nullptr; }));
  CHECK(stock_count(sink, p, food.left) == 1);
  const auto cooking = stock_seen(sink, p);  // (kept: spit points into it)
  const proto::CampPile* spit = pile_of(cooking, food.meal.cook);
  REQUIRE(spit != nullptr);
  CHECK(std::hypot(spit->x, spit->z) < 0.01f);
  CHECK(spit->count == 1);
  const MobEntity& at_fire = *zone.find_mob(cook);
  CHECK(std::hypot(at_fire.pos.x, at_fire.pos.z) < 2.4f);
  CHECK(at_fire.working);
  CHECK(at_fire.carry < 0);  // (it is on the spit)
  // Cooked: served with a word, and every one of them sits at its own seat with its portion in hand.
  REQUIRE(run_until(zone, sink, t, 30.0f, [&] { return eating(zone) == 3; }));
  CHECK(says_one_of(sink, p, zone.find_mob(cook)->def->name, food.meal.serve));
  run(zone, sink, t, 1.1f);
  for (EntityId id : members(zone)) {
    const MobEntity& m = *zone.find_mob(id);
    INFO("seat " << m.camp_seat);
    CHECK(m.sitting);
    CHECK_FALSE(m.bedded);  // awake (it notices as far off as by day)
    CHECK(m.working);
    CHECK(horizontal_distance(m.pos, seat_point(m.camp_seat, 3)) < 0.6f);
    CHECK(carry_seen(sink, p, id) == food.meal.portion);
  }
  CHECK(pile_of(stock_seen(sink, p), food.meal.cook) != nullptr);  // still on the spit while they eat
  // Now and then one of them says something over it.
  REQUIRE(run_until(zone, sink, t, 20.0f, [&] { return said_of(sink, p, food.meal.say) > 0; }));
  // Supper over: the spit is bare, hands are empty, and all but the watch turn in.
  REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return eating(zone) == 0; }));
  run(zone, sink, t, 1.1f);
  CHECK(pile_of(stock_seen(sink, p), food.meal.cook) == nullptr);
  CHECK(stock_count(sink, p, food.left) == 1);  // one supper a night
  for (EntityId id : members(zone)) CHECK(carry_seen(sink, p, id) == "");
  REQUIRE(run_until(zone, sink, t, 30.0f, [&] { return zone.find_mob(seat_of(zone, 1))->bedded && zone.find_mob(seat_of(zone, 2))->bedded; }));
  run(zone, sink, t, 2.0f);
  CHECK(zone.find_mob(seat_of(zone, 1))->sitting);
  CHECK(zone.find_mob(seat_of(zone, 2))->sitting);
  CHECK_FALSE(zone.find_mob(seat_of(zone, 0))->bedded);
  CHECK_FALSE(zone.find_mob(seat_of(zone, 0))->sitting);  // the watch is up and about
  CHECK_FALSE(run_until(zone, sink, t, 120.0f, [&] { return cook_of(zone) != 0; }));
}

TEST_CASE("Phase 55: with nothing to eat by the fire a camp turns in as before", "[zone][camp][supper]") {
  const Content c = supper_content();
  Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5502);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 0.1f);
  zone.leave_find(seat_of(zone, 1), find_without_meal("brigand_camp"));  // firewood: no meal
  run(zone, sink, t, 2.0f);
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return zone.find_mob(seat_of(zone, 1))->bedded && zone.find_mob(seat_of(zone, 2))->bedded; }));
  CHECK_FALSE(run_until(zone, sink, t, 60.0f, [&] { return cook_of(zone) != 0 || eating(zone) > 0; }));

  // The cult keeps its offerings for the flame: no supper from them.
  const auto& finds = bark_set("cult_camp").finds;
  CHECK(std::none_of(finds.begin(), finds.end(), [](const CampFind& f) { return f.has_meal(); }));
}

TEST_CASE("Phase 55: a cry calls supper off, and so does the cook struck down, or dawn", "[zone][camp][supper]") {
  const Content c = supper_content();
  RecordingSink sink;
  std::uint32_t t = 0;
  const int game = meal_find("brigand_camp");
  const CampFind& food = bark_set("brigand_camp").finds[static_cast<std::size_t>(game)];
  // A cry while they eat: portions dropped, the spit taken off, everyone up.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5504);
    zone.set_night(false);
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    run(zone, sink, t, 0.1f);
    zone.leave_find(seat_of(zone, 1), game);
    run(zone, sink, t, 2.0f);
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == 3; }));
    const EntityId eater = seat_of(zone, 2);
    zone.add_player(at(zone.find_mob(eater)->pos.x + 2.0f, zone.find_mob(eater)->pos.z, "Intruder", 5));
    REQUIRE(run_until(zone, sink, t, 5.0f, [&] { return eating(zone) == 0; }));
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), food.meal.cook) == nullptr);
    for (EntityId id : members(zone)) CHECK(carry_seen(sink, p, id) == "");
  }
  // The cook struck down at the fire: no supper, and the rest turn in.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5505);
    zone.set_night(false);
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    run(zone, sink, t, 0.1f);
    zone.leave_find(seat_of(zone, 1), game);
    run(zone, sink, t, 2.0f);
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return pile_of(stock_seen(sink, p), food.meal.cook) != nullptr; }));
    const EntityId cook = cook_of(zone);
    REQUIRE(cook != 0);
    const int seat = zone.find_mob(cook)->camp_seat;
    zone.gm_kill_mob(cook, sink);
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), food.meal.cook) == nullptr);
    const int other = seat == 1 ? 2 : 1;
    REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return seat_of(zone, other) != 0 && zone.find_mob(seat_of(zone, other))->bedded; }));
    CHECK(eating(zone) == 0);
  }
  // An eater charmed away from its supper puts its portion down and follows its new master empty-handed.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5508);
    zone.set_night(false);
    const EntityId p = zone.add_player(with_spells(as_class(at(0, 8, "Charmer", 60), "enchanter"), {"coax_will"}));
    run(zone, sink, t, 0.1f);
    zone.leave_find(seat_of(zone, 1), game);
    run(zone, sink, t, 2.0f);
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == 3; }));
    const EntityId eater = seat_of(zone, 2);
    const Vec3 sits = zone.find_mob(eater)->pos;
    zone.find(p)->pos = {sits.x * 1.6f, sits.y, sits.z * 1.6f};  // (beside it, out from the fire, which is in the way)
    zone.set_target(p, eater, sink);
    for (int tries = 0; tries < 10 && zone.find_mob(eater)->owner != p; ++tries) {
      run_until(zone, sink, t, 10.0f, [&] { return zone.now() >= zone.find(p)->gcd_until && !zone.find(p)->cast.casting(); });
      zone.cast_spell(p, 0, eater, sink);
      run_until(zone, sink, t, 5.0f, [&] { return !zone.find(p)->cast.casting(); });
    }
    REQUIRE(zone.find_mob(eater)->owner == p);
    const MobEntity& pet = *zone.find_mob(eater);
    CHECK_FALSE(pet.eating);
    CHECK_FALSE(pet.supping);
    CHECK_FALSE(pet.working);
    run(zone, sink, t, 1.1f);
    CHECK(carry_seen(sink, p, eater) == "");
  }
  // Dawn while it cooks.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5506);
    zone.set_night(false);
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    run(zone, sink, t, 0.1f);
    zone.leave_find(seat_of(zone, 1), game);
    run(zone, sink, t, 2.0f);
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return pile_of(stock_seen(sink, p), food.meal.cook) != nullptr; }));
    zone.set_night(false);
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), food.meal.cook) == nullptr);
    CHECK(cook_of(zone) == 0);
    CHECK_FALSE(run_until(zone, sink, t, 30.0f, [&] { return eating(zone) > 0; }));
  }
}

TEST_CASE("Phase 55: a camp of one cooks for itself, eats, and keeps watch after", "[zone][camp][supper]") {
  const Content c = supper_content();
  Zone zone(supper_camp("bandit_raider", 1), c, kDt, 5507);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  run(zone, sink, t, 0.1f);
  const EntityId watch = seat_of(zone, 0);
  zone.leave_find(watch, meal_find("brigand_camp"));
  run(zone, sink, t, 2.0f);
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return cook_of(zone) == watch; }));
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(watch)->eating; }));
  CHECK(zone.find_mob(watch)->sitting);
  CHECK(horizontal_distance(zone.find_mob(watch)->pos, seat_point(0, 1)) < 0.6f);
  REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return !zone.find_mob(watch)->eating; }));
  run(zone, sink, t, 1.0f);
  CHECK_FALSE(zone.find_mob(watch)->sitting);
  CHECK_FALSE(zone.find_mob(watch)->bedded);
}

TEST_CASE("Phase 55: every camp's people but the cult make a meal of something they bring home", "[content][camp][supper]") {
  for (const char* set : {"brigand_camp", "skulk_camp", "mirefolk_camp", "giant_camp"}) {
    INFO(set);
    const auto& finds = bark_set(set).finds;
    const auto meal = std::find_if(finds.begin(), finds.end(), [](const CampFind& f) { return f.has_meal(); });
    REQUIRE(meal != finds.end());
    CHECK_FALSE(meal->left.empty());
    const ItemVisualDef* cook = content().find_item_visual(meal->meal.cook);
    const ItemVisualDef* portion = content().find_item_visual(meal->meal.portion);
    REQUIRE(cook != nullptr);
    REQUIRE(portion != nullptr);
    CHECK(cook->slot == kCookSlot);
    CHECK(portion->slot == kCarrySlot);
    CHECK_FALSE(meal->meal.serve.empty());
    CHECK_FALSE(meal->meal.say.empty());
  }
}

TEST_CASE("Phase 55: broken meals are refused", "[content][camp][supper]") {
  auto with = [](const std::function<void(json& social)>& change) {
    ContentDocs d = read_content_docs(EF_CONTENT_DIR);
    change(d.social);
    try {
      (void)parse_content(d);
    } catch (const std::exception& e) {
      return std::string(e.what());
    }
    return std::string{};
  };
  auto meal = [](json& social) -> json& {
    for (auto& b : social["town"]["barks"])
      if (b["id"] == "brigand_camp")
        for (auto& f : b["finds"])
          if (f.contains("meal")) return f;
    throw std::runtime_error("no meal");
  };
  auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  CHECK(with([](json&) {}).empty());
  CHECK(has(with([&](json& s) { meal(s)["meal"]["cook"] = "cook_stew"; }), "meal cook: unknown item visual 'cook_stew'"));
  CHECK(has(with([&](json& s) { meal(s)["meal"]["cook"] = "stock_game"; }), "meal cook 'stock_game': its slot must be cook"));
  CHECK(has(with([&](json& s) { meal(s)["meal"]["portion"] = "stock_game"; }), "meal portion 'stock_game': its slot must be carry"));
  CHECK(has(with([&](json& s) { meal(s)["meal"]["portion"] = ""; }), "meal portion must be an item visual id of 1-32 characters"));
  CHECK(has(with([&](json& s) { meal(s)["meal"]["serve"] = json::array(); }), "meal serve needs at least one line"));
  CHECK(has(with([&](json& s) { meal(s)["meal"]["say"] = {"Supper for {player}."}; }), "meal say line 'Supper for {player}.'"));
  CHECK(has(with([&](json& s) { meal(s)["meal"]["taste"] = "salty"; }), "unknown key 'taste'"));
  CHECK(has(with([&](json& s) { meal(s)["meal"] = json::array({"cook_spit"}); }), "meal: must be an object"));
  CHECK(has(with([&](json& s) { meal(s).erase("left"); }), "meal needs a left visual"));
  CHECK(has(with([&](json& s) { meal(s)["use"] = "sit"; }), "a find one sits on is no meal"));
  CHECK(has(with([](json& s) { s["camp"]["cook_seconds"] = {30, 10}; }), "social.camp.cook_seconds must be [min, max] with 1"));
  CHECK(has(with([](json& s) { s["camp"]["supper_seconds"] = {0, 700}; }), "social.camp.supper_seconds must be [min, max] with 1"));
  CHECK(has(with([](json& s) { s["camp"]["stock_piles"] = 8; }), "social.camp.stock_piles must be 0..7"));
}
