// Phase 55: supper by the fire. At nightfall a camp with food by its fire (a find with a meal) has supper before it
// turns in: once the watch has built the fire up, one member takes one from the pile to the fire and cooks it there
// (the meal's cook visual over the fire), serves it with a word, and all of them eat at their seats, each with its
// portion in hand; then they turn in. A cry, dawn or the cook struck down calls it off.
// Phase 57: and breakfast at dawn. What supper left is kept by the fire; the watch warms it up while the others sleep on,
// calls them up, and all eat before the day begins. Without any, the watch only calls them up.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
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
  c.social.camp_breakfast_min = c.social.camp_breakfast_max = 25.0f;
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

// Phase 57: a camp at its game, through supper and into bed, with what is left of it by the fire.
void sup(Zone& zone, RecordingSink& sink, std::uint32_t& t, int members_in_bed) {
  zone.set_night(false);
  run(zone, sink, t, 0.1f);
  zone.leave_find(seat_of(zone, 0), meal_find("brigand_camp"));
  run(zone, sink, t, 2.0f);
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == members_in_bed + 1; }));
  REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return eating(zone) == 0; }));
  REQUIRE(run_until(zone, sink, t, 40.0f, [&] {
    int asleep = 0;
    for (EntityId id : members(zone)) asleep += zone.find_mob(id)->bedded && zone.find_mob(id)->sitting ? 1 : 0;
    return asleep == members_in_bed;
  }));
  run(zone, sink, t, 1.1f);
}

const CampFind& game_find() { return bark_set("brigand_camp").finds[static_cast<std::size_t>(meal_find("brigand_camp"))]; }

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
    // Phase 57: and breakfast of what is left.
    REQUIRE(meal->meal.has_breakfast());
    const ItemVisualDef* kept = content().find_item_visual(meal->meal.breakfast.kept);
    REQUIRE(kept != nullptr);
    CHECK(kept->slot == kStockSlot);
    CHECK_FALSE(meal->meal.breakfast.serve.empty());
    CHECK_FALSE(meal->meal.breakfast.say.empty());
  }
  // Phase 57: every camp's watch, the cult's too, has something to call the others up with.
  for (const auto& b : content().social.barks) CHECK(b.errand.empty() == b.wake.empty());
}

TEST_CASE("Phase 57: what supper leaves is kept by the fire, and at dawn the watch warms it up and wakes the camp to it", "[zone][camp][supper][breakfast]") {
  const Content c = supper_content();
  Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5701);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
  const CampFind& food = game_find();
  const std::string& kept = food.meal.breakfast.kept;
  sup(zone, sink, t, 2);
  // Put by as supper ends, once (not one to a head), off to the side of the fire between two seats.
  CHECK(stock_count(sink, p, kept) == 1);
  const auto night = stock_seen(sink, p);
  const proto::CampPile* bundle = pile_of(night, kept);
  REQUIRE(bundle != nullptr);
  const float out = std::hypot(bundle->x, bundle->z);
  CHECK(out > 2.0f);
  CHECK(out < 4.0f);
  for (int s = 0; s < 3; ++s) CHECK(horizontal_distance(Vec3{bundle->x, 0, bundle->z}, seat_point(s, 3)) > 1.0f);
  // It keeps all night, however long the piles' own finds last; and someone who comes by then is told of it.
  run(zone, sink, t, c.social.camp_stock_max + 60.0f);
  CHECK(stock_count(sink, p, food.left) == 0);
  const EntityId late = zone.add_player(at(0, 9, "Latecomer", 60));
  run(zone, sink, t, 1.1f);
  CHECK(stock_count(sink, late, kept) == 1);
  CHECK(cook_of(zone) == 0);

  zone.set_night(false);
  const EntityId watch = seat_of(zone, 0);
  REQUIRE(run_until(zone, sink, t, 20.0f, [&] { return cook_of(zone) != 0; }));
  CHECK(cook_of(zone) == watch);
  // It is warmed the way it was cooked, and the others sleep on meanwhile.
  REQUIRE(run_until(zone, sink, t, 30.0f, [&] { return pile_of(stock_seen(sink, p), food.meal.cook) != nullptr; }));
  CHECK(pile_of(stock_seen(sink, p), kept) == nullptr);
  CHECK(zone.find_mob(watch)->working);
  for (int s : {1, 2}) {
    CHECK(zone.find_mob(seat_of(zone, s))->bedded);
    CHECK(zone.find_mob(seat_of(zone, s))->sitting);
  }
  // Warm: it calls them, and they are up and eating within moments, at their seats.
  REQUIRE(run_until(zone, sink, t, 10.0f, [&] { return said_of(sink, p, food.meal.breakfast.serve) == 1; }));
  REQUIRE(run_until(zone, sink, t, 12.0f, [&] { return eating(zone) == 3; }));
  run(zone, sink, t, 0.5f);
  for (EntityId id : members(zone)) {
    const MobEntity& m = *zone.find_mob(id);
    INFO("seat " << m.camp_seat);
    CHECK(m.sitting);
    CHECK_FALSE(m.bedded);
    CHECK(horizontal_distance(m.pos, seat_point(m.camp_seat, 3)) < 0.6f);
    CHECK(carry_seen(sink, p, id) == food.meal.portion);
  }
  CHECK(said_of(sink, p, bark_set("brigand_camp").wake) == 0);  // (the one call is enough)
  REQUIRE(run_until(zone, sink, t, 20.0f, [&] { return said_of(sink, p, food.meal.breakfast.say) > 0; }));
  CHECK(said_of(sink, p, food.meal.serve) == 1);  // (supper's own lines were last night's)
  // And up to the day: nothing in hand, nothing over the fire, nothing kept.
  REQUIRE(run_until(zone, sink, t, 30.0f, [&] { return eating(zone) == 0; }));
  run(zone, sink, t, 1.1f);
  CHECK(pile_of(stock_seen(sink, p), food.meal.cook) == nullptr);
  CHECK(pile_of(stock_seen(sink, p), kept) == nullptr);
  for (EntityId id : members(zone)) {
    CHECK_FALSE(zone.find_mob(id)->sitting);
    CHECK_FALSE(zone.find_mob(id)->working);
    CHECK(carry_seen(sink, p, id) == "");
  }
  CHECK_FALSE(run_until(zone, sink, t, 120.0f, [&] { return cook_of(zone) != 0 || eating(zone) > 0; }));
}

TEST_CASE("Phase 57: without leftovers the watch calls the camp up at dawn, and they rise together", "[zone][camp][breakfast]") {
  const Content c = supper_content();
  Zone zone(supper_camp("bandit_raider", 4), c, kDt, 5702);
  zone.set_night(false);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
  run(zone, sink, t, 1.0f);
  const auto asleep = [&] {
    int n = 0;
    for (EntityId id : members(zone)) n += zone.find_mob(id)->bedded ? 1 : 0;
    return n;
  };
  const auto& wake = bark_set("brigand_camp").wake;
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return asleep() == 3; }));
  zone.set_night(false);
  while (said_of(sink, p, wake) == 0 && asleep() == 3 && t < 20 * 200) zone.tick(++t, sink);
  CHECK(said_of(sink, p, wake) == 1);
  CHECK(asleep() == 3);  // nobody is up before the call
  CHECK(says_one_of(sink, p, zone.find_mob(seat_of(zone, 0))->def->name, wake));
  REQUIRE(run_until(zone, sink, t, 4.0f, [&] { return asleep() == 0; }));
  CHECK_FALSE(run_until(zone, sink, t, 60.0f, [&] { return cook_of(zone) != 0 || eating(zone) > 0; }));
  CHECK(said_of(sink, p, wake) == 1);

  // The watch held fast (or struck down) calls nobody: they get up in their own time.
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return asleep() == 3; }));
  zone.find_mob(seat_of(zone, 0))->stunned_until = t + 20 * 60;
  zone.set_night(false);
  REQUIRE(run_until(zone, sink, t, 25.0f, [&] { return asleep() == 0; }));
  CHECK(said_of(sink, p, wake) == 1);

  // A camp of one has nobody to call.
  Zone lone(supper_camp("bandit_raider", 1), c, kDt, 5703);
  RecordingSink alone;
  std::uint32_t u = 0;
  lone.set_night(false);
  const EntityId q = lone.add_player(at(0, 8, "Birdwatcher", 60));
  run(lone, alone, u, 1.0f);
  lone.set_night(true);
  run(lone, alone, u, 40.0f);
  lone.set_night(false);
  run(lone, alone, u, 30.0f);
  CHECK(said_of(alone, q, wake) == 0);
}

TEST_CASE("Phase 57: breakfast is called off by a cry, the cook struck down, or nightfall; and is made without a watch", "[zone][camp][supper][breakfast]") {
  const Content c = supper_content();
  const CampFind& food = game_find();
  const std::string& kept = food.meal.breakfast.kept;
  // A cry while it warms: everyone is up at once, and nothing is left of it.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5704);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    sup(zone, sink, t, 2);
    zone.set_night(false);
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return pile_of(stock_seen(sink, p), food.meal.cook) != nullptr; }));
    const EntityId watch = seat_of(zone, 0);
    zone.add_player(at(zone.find_mob(watch)->pos.x + 2.0f, zone.find_mob(watch)->pos.z, "Intruder", 5));
    REQUIRE(run_until(zone, sink, t, 5.0f, [&] { return !zone.find_mob(seat_of(zone, 1))->sitting && !zone.find_mob(seat_of(zone, 2))->sitting; }));
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), food.meal.cook) == nullptr);
    CHECK(pile_of(stock_seen(sink, p), kept) == nullptr);
    CHECK(eating(zone) == 0);
  }
  // A cry in the night does not spoil it; one that still has them up at dawn does: they have no stomach for it.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5705);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    sup(zone, sink, t, 2);
    const Vec3 near = zone.find_mob(seat_of(zone, 0))->pos;
    const EntityId q = zone.add_player(at(near.x + 1.5f, near.z, "Intruder", 5));
    REQUIRE(run_until(zone, sink, t, 5.0f, [&] { return said_of(sink, p, bark_set("brigand_camp").alarm) > 0; }));
    zone.remove_player(q, sink);
    run(zone, sink, t, 5.0f);
    CHECK(pile_of(stock_seen(sink, p), kept) != nullptr);
    zone.set_night(false);
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), kept) == nullptr);
    CHECK_FALSE(run_until(zone, sink, t, 60.0f, [&] { return cook_of(zone) != 0 || eating(zone) > 0; }));
  }
  // The watch struck down in the night: whoever is first of the others gets up at dawn to warm it.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5706);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    sup(zone, sink, t, 2);
    zone.gm_kill_mob(seat_of(zone, 0), sink);
    run(zone, sink, t, 1.0f);
    REQUIRE(seat_of(zone, 0) == 0);
    zone.set_night(false);
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return cook_of(zone) != 0; }));
    CHECK(zone.find_mob(cook_of(zone))->camp_seat == 1);
    REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return eating(zone) >= 2; }));
    CHECK(says_one_of(sink, p, zone.find_mob(seat_of(zone, 1))->def->name, food.meal.breakfast.serve));
  }
  // The cook struck down over it.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5707);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    sup(zone, sink, t, 2);
    zone.set_night(false);
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return pile_of(stock_seen(sink, p), food.meal.cook) != nullptr; }));
    zone.gm_kill_mob(cook_of(zone), sink);
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), food.meal.cook) == nullptr);
    CHECK_FALSE(run_until(zone, sink, t, 40.0f, [&] { return eating(zone) > 0; }));
    CHECK_FALSE(zone.find_mob(seat_of(zone, 1))->bedded);
  }
  // Night again (a GM's clock) before anyone has seen to it: gone, and the camp sleeps.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5708);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    sup(zone, sink, t, 2);
    zone.set_night(false);
    run(zone, sink, t, 0.1f);
    zone.set_night(true);
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), kept) == nullptr);
    CHECK(zone.find_mob(seat_of(zone, 1))->bedded);
    CHECK_FALSE(run_until(zone, sink, t, 60.0f, [&] { return cook_of(zone) != 0 || eating(zone) > 0; }));
  }
  // Supper called off leaves nothing: dawn comes before it is eaten up.
  {
    Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5709);
    zone.set_night(false);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    run(zone, sink, t, 0.1f);
    zone.leave_find(seat_of(zone, 1), meal_find("brigand_camp"));
    run(zone, sink, t, 2.0f);
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == 3; }));
    zone.set_night(false);
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), kept) == nullptr);
    CHECK_FALSE(run_until(zone, sink, t, 60.0f, [&] { return cook_of(zone) != 0 || eating(zone) > 0; }));
  }
}

TEST_CASE("Phase 57: a camp of one keeps and warms its own breakfast, and no errand starts before it is eaten", "[zone][camp][supper][breakfast]") {
  Content c = supper_content();
  {
    Zone zone(supper_camp("bandit_raider", 1), c, kDt, 5710);
    RecordingSink sink;
    std::uint32_t t = 0;
    sup(zone, sink, t, 0);
    zone.set_night(false);
    const EntityId watch = seat_of(zone, 0);
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(watch)->eating; }));
    REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return !zone.find_mob(watch)->eating; }));
  }
  // The shortest breakfast the content allows is still long enough for everyone to get up to it.
  {
    Content brief = c;
    brief.social.camp_breakfast_min = brief.social.camp_breakfast_max = 1.0f;
    for (std::uint64_t seed = 5720; seed < 5726; ++seed) {
      Zone zone(supper_camp("bandit_raider", 4), brief, kDt, seed);
      RecordingSink sink;
      std::uint32_t t = 0;
      sup(zone, sink, t, 3);
      zone.set_night(false);
      std::set<EntityId> ate;
      run_until(zone, sink, t, 40.0f, [&] {
        for (EntityId id : members(zone))
          if (zone.find_mob(id)->eating) ate.insert(id);
        return ate.size() == 4;
      });
      CHECK(ate.size() == 4);
    }
    // And for a slow cook to get back to its seat from the far side of the fire, at supper (PR #53 review) as at dawn.
    brief.social.camp_supper_min = brief.social.camp_supper_max = 1.0f;
    const auto slow = std::find_if(brief.mobs.begin(), brief.mobs.end(), [](const MobDef& d) { return d.id == "bandit_raider"; });
    REQUIRE(slow != brief.mobs.end());
    for (const float speed : {1.0f, 0.1f}) {
      INFO("run_speed " << speed);
      slow->run_speed = speed;
      Zone zone(supper_camp("bandit_raider", 1), brief, kDt, 5726);
      RecordingSink sink;
      std::uint32_t t = 0;
      zone.set_night(false);
      run(zone, sink, t, 0.1f);
      const EntityId one = seat_of(zone, 0);
      const auto put = [&](float x) {  // (set by the fire: a stroll there would outlast the 90 s a meal waits for its cook)
        zone.find_mob(one)->pos = {x, 0.0f, 0.0f};
        zone.find_mob(one)->home = {x, 0.0f, 0.0f};
      };
      zone.leave_find(one, meal_find("brigand_camp"));
      run(zone, sink, t, 2.0f);
      put(-1.8f);
      zone.set_night(true);
      REQUIRE(run_until(zone, sink, t, 900.0f, [&] { return eating(zone) == 1; }));
      REQUIRE(run_until(zone, sink, t, 900.0f, [&] { return eating(zone) == 0; }));
      run(zone, sink, t, 2.0f);
      put(2.6f);  // by its seat, east of the fire; what was kept lies west of it, and it warms it there
      zone.set_night(false);
      CHECK(run_until(zone, sink, t, 900.0f, [&] { return eating(zone) == 1; }));
    }
  }
  // Or for one held up on its way there (stunned as it serves); drawn off, it is not waited for.
  for (const bool drawn_off : {false, true}) {
    INFO("drawn off " << drawn_off);
    Content brief = c;
    brief.social.camp_breakfast_min = brief.social.camp_breakfast_max = 1.0f;
    Zone zone(supper_camp("bandit_raider", 2), brief, kDt, 5728);
    RecordingSink sink;
    std::uint32_t t = 0;
    sup(zone, sink, t, 1);
    zone.set_night(false);
    const EntityId watch = seat_of(zone, 0);
    const EntityId other = seat_of(zone, 1);
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(watch)->chore_meal; }));
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return !zone.find_mob(watch)->chore_meal; }));  // served
    zone.find_mob(watch)->stunned_until = t + 400;  // 20 s
    REQUIRE(run_until(zone, sink, t, 10.0f, [&] { return zone.find_mob(other)->eating; }));
    run(zone, sink, t, 8.0f);
    CHECK(zone.find_mob(other)->eating);  // (a second's meal, and the 3 s for getting up, long gone)
    CHECK_FALSE(zone.find_mob(watch)->eating);
    if (drawn_off) {
      zone.find_mob(watch)->state = AiState::Leash;  // (back from a chase: neither calm nor at the meal)
      CHECK(run_until(zone, sink, t, 6.0f, [&] { return !zone.find_mob(other)->eating; }));
    } else {
      CHECK(run_until(zone, sink, t, 40.0f, [&] { return zone.find_mob(watch)->eating; }));
      CHECK(run_until(zone, sink, t, 6.0f, [&] { return eating(zone) == 0; }));  // and then it is over as ever
    }
  }
  // Two finds that look alike by the fire: what is kept is of the meal they ate, and that one leaves nothing.
  {
    Content twins = c;
    for (auto& b : twins.social.barks)
      if (b.id == "brigand_camp") {
        CampFind plain = b.finds[static_cast<std::size_t>(meal_find("brigand_camp"))];
        plain.meal.breakfast = {};
        b.finds.insert(b.finds.begin(), plain);
      }
    Zone zone(supper_camp("bandit_raider", 2), twins, kDt, 5727);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    zone.set_night(false);
    run(zone, sink, t, 0.1f);
    zone.leave_find(seat_of(zone, 0), 0);
    run(zone, sink, t, 2.0f);
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == 2; }));
    REQUIRE(run_until(zone, sink, t, 40.0f, [&] { return eating(zone) == 0; }));
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), game_find().meal.breakfast.kept) == nullptr);
  }
  // A named rare with lines (and meals) of its own cooks: what is kept is of its meal, not of the one its camp would have
  // made of the same food. If it is gone by morning and nobody else has a breakfast of that, the camp just gets up.
  for (const bool rares : {false, true}) {
    INFO("the rare's own meal has a breakfast: " << rares);
    Content mixed = c;
    const auto base = std::find_if(mixed.social.barks.begin(), mixed.social.barks.end(), [](const BarkSet& b) { return b.id == "brigand_camp"; });
    REQUIRE(base != mixed.social.barks.end());
    BarkSet own = *base;
    own.id = "rare_camp";
    (rares ? *base : own).finds[static_cast<std::size_t>(meal_find("brigand_camp"))].meal.breakfast = {};
    mixed.social.barks.push_back(own);  // (base is not used after this)
    const auto raider = std::find_if(mixed.mobs.begin(), mixed.mobs.end(), [](const MobDef& d) { return d.id == "bandit_raider"; });
    const auto named = std::find_if(mixed.mobs.begin(), mixed.mobs.end(), [](const MobDef& d) { return d.id != "bandit_raider"; });
    REQUIRE(raider != mixed.mobs.end());
    const std::string id = named->id;
    *named = *raider;
    named->id = id;
    named->bark_set = static_cast<int>(mixed.social.barks.size()) - 1;
    ZoneDef zd = supper_camp("bandit_raider", 1);
    zd.spawns.back().rare = id;
    zd.spawns.back().rare_chance = 1.0f;
    Zone zone(zd, mixed, kDt, 5729);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(at(0, 8, "Birdwatcher", 60));
    zone.set_night(false);
    run(zone, sink, t, 0.1f);
    const EntityId one = seat_of(zone, 0);
    REQUIRE(zone.find_mob(one)->rare);
    zone.leave_find(one, meal_find("brigand_camp"));
    run(zone, sink, t, 2.0f);
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == 1; }));
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return eating(zone) == 0; }));
    run(zone, sink, t, 1.1f);
    const std::string& kept = game_find().meal.breakfast.kept;
    CHECK((pile_of(stock_seen(sink, p), kept) != nullptr) == rares);
    if (!rares) continue;
    zone.find_mob(one)->def = &*raider;  // another of the camp in its place, whose people make no breakfast of it
    zone.set_night(false);
    run(zone, sink, t, 1.1f);
    CHECK(pile_of(stock_seen(sink, p), kept) == nullptr);
    CHECK_FALSE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(one)->chore_meal || eating(zone) != 0; }));
  }
  // The one member who could make it is charmed away, before dawn or as it warms it: the watch calls the others up at once.
  for (const bool at_it : {false, true}) {
    INFO("charmed as it warms it: " << at_it);
    Content mixed = c;
    const auto base = std::find_if(mixed.social.barks.begin(), mixed.social.barks.end(), [](const BarkSet& b) { return b.id == "brigand_camp"; });
    REQUIRE(base != mixed.social.barks.end());
    BarkSet own = *base;
    own.id = "rare_camp";
    const auto food = static_cast<std::size_t>(meal_find("brigand_camp"));
    base->finds[food].meal.breakfast = {};
    mixed.social.barks.push_back(own);  // (base is not used after this)
    const auto raider = std::find_if(mixed.mobs.begin(), mixed.mobs.end(), [](const MobDef& d) { return d.id == "bandit_raider"; });
    const auto named = std::find_if(mixed.mobs.begin(), mixed.mobs.end(), [](const MobDef& d) { return d.id != "bandit_raider"; });
    REQUIRE(raider != mixed.mobs.end());
    const std::string id = named->id;
    *named = *raider;
    named->id = id;
    named->bark_set = static_cast<int>(mixed.social.barks.size()) - 1;
    // A charm that takes, holds, and is over the caster's lips before the food is warm.
    const auto spell = std::find_if(mixed.spells.begin(), mixed.spells.end(), [](const AbilityDef& a) { return a.id == "coax_will"; });
    REQUIRE(spell != mixed.spells.end());
    spell->cast_time = 1.0f;
    for (auto& e : spell->effects) e.max_target_level = 0;
    mixed.rules.pets.charm_break_base = mixed.rules.pets.min_charm_break = mixed.rules.pets.max_charm_break = 0.0f;
    Zone zone(supper_camp("bandit_raider", 3), mixed, kDt, 5730);
    RecordingSink sink;
    std::uint32_t t = 0;
    const EntityId p = zone.add_player(with_spells(as_class(at(0, 8, "Birdwatcher", 60), "enchanter"), {"coax_will"}));
    zone.set_night(false);
    run(zone, sink, t, 0.1f);
    const EntityId cook = seat_of(zone, 1);  // (the first of those who are not the watch cooks supper)
    zone.find_mob(cook)->def = &*named;
    zone.leave_find(cook, static_cast<int>(food));
    run(zone, sink, t, 2.0f);
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == 3; }));
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return eating(zone) == 0; }));
    run(zone, sink, t, 30.0f);
    REQUIRE(zone.find_mob(seat_of(zone, 2))->bedded);
    REQUIRE(pile_of(stock_seen(sink, p), game_find().meal.breakfast.kept) != nullptr);
    const auto charm = [&] {  // the spell itself: what it ends of a camp's doings is half of what is tested here
      zone.set_target(p, cook, sink);
      zone.cast_spell(p, 0, cook, sink);
      run_until(zone, sink, t, 3.0f, [&] { return zone.find_mob(cook)->charmed; });
      REQUIRE(zone.find_mob(cook)->charmed);
    };
    if (!at_it) charm();
    zone.set_night(false);
    if (at_it) {
      REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return zone.find_mob(cook)->chore_meal; }));
      CHECK(zone.find_mob(seat_of(zone, 2))->bedded);
      charm();
    }
    run(zone, sink, t, 7.0f);  // (3 s to be called in, and 3 to get up)
    CHECK(said_of(sink, p, bark_set("brigand_camp").wake) == 1);
    CHECK_FALSE(zone.find_mob(seat_of(zone, 2))->bedded);
    CHECK(pile_of(stock_seen(sink, p), game_find().meal.breakfast.kept) == nullptr);
    CHECK(eating(zone) == 0);
    CHECK(zone.find_mob(cook)->alive());
    CHECK(zone.find_mob(cook)->owner == p);  // (charmed all along)
  }
  // A camp whose set has two meals that look alike, the first without a breakfast, still makes one of what another left it.
  {
    Content twins = c;
    BarkSet own;
    for (auto& b : twins.social.barks)
      if (b.id == "brigand_camp") {
        own = b;
        CampFind plain = b.finds[static_cast<std::size_t>(meal_find("brigand_camp"))];
        plain.meal.breakfast = {};
        b.finds.insert(b.finds.begin(), plain);
      }
    own.id = "rare_camp";
    twins.social.barks.push_back(own);
    const auto raider = std::find_if(twins.mobs.begin(), twins.mobs.end(), [](const MobDef& d) { return d.id == "bandit_raider"; });
    REQUIRE(raider != twins.mobs.end());
    MobDef named = *raider;
    named.bark_set = static_cast<int>(twins.social.barks.size()) - 1;
    Zone zone(supper_camp("bandit_raider", 1), twins, kDt, 5731);
    RecordingSink sink;
    std::uint32_t t = 0;
    zone.set_night(false);
    run(zone, sink, t, 0.1f);
    const EntityId one = seat_of(zone, 0);
    zone.find_mob(one)->def = &named;
    zone.leave_find(one, meal_find("brigand_camp"));
    zone.set_night(true);
    REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == 1; }));
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return eating(zone) == 0; }));
    zone.find_mob(one)->def = &*raider;
    zone.set_night(false);
    REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return eating(zone) == 1; }));
    CHECK(twins.social.barks[static_cast<std::size_t>(raider->bark_set)].finds[static_cast<std::size_t>(zone.find_mob(one)->carry)].meal.has_breakfast());
  }
  c.social.camp_errand_gap_min = c.social.camp_errand_gap_max = 1.0f;
  Zone zone(supper_camp("bandit_raider", 3), c, kDt, 5711);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.set_night(false);
  run(zone, sink, t, 0.1f);
  zone.leave_find(seat_of(zone, 0), meal_find("brigand_camp"));
  zone.set_night(true);
  REQUIRE(run_until(zone, sink, t, 150.0f, [&] { return eating(zone) == 3; }));
  run(zone, sink, t, 60.0f);
  zone.set_night(false);
  const auto out = [&] {
    for (EntityId id : members(zone))
      if (zone.find_mob(id)->errand != CampErrand::None) return true;
    return false;
  };
  REQUIRE(run_until(zone, sink, t, 60.0f, [&] { return out() || eating(zone) == 3; }));
  CHECK_FALSE(out());
  CHECK(eating(zone) == 3);
  CHECK_FALSE(run_until(zone, sink, t, 15.0f, out));
  CHECK(run_until(zone, sink, t, 90.0f, out));
}

TEST_CASE("Phase 57: every camp in the world that has supper has its breakfast too", "[content][zone][camp][breakfast][world]") {
  Content c = supper_content();
  c.social.camp_supper_min = c.social.camp_supper_max = 10.0f;
  int camps = 0;
  std::uint64_t seed = 5750;
  for (const auto& zd : c.zones) {
    if (std::none_of(zd.spawns.begin(), zd.spawns.end(), [](const MobSpawn& s) { return s.camp; })) continue;
    ZoneDef only = zd;  // (its camps alone: nobody passing through to pick a fight, and quicker)
    std::erase_if(only.spawns, [](const MobSpawn& s) { return !s.camp; });
    Zone zone(only, c, kDt, seed++);
    RecordingSink sink;
    std::uint32_t t = 0;
    zone.set_night(false);
    run(zone, sink, t, 0.1f);
    std::set<std::size_t> fed;
    std::map<std::size_t, std::set<EntityId>> everyone, supped, breakfasted;  // by camp
    zone.for_each_mob([&](const MobEntity& e) {
      if (e.camp_seat < 0 || fed.count(e.spawn_index) != 0) return;
      const int bi = e.def->bark_set;
      if (bi < 0) return;
      const auto& finds = c.social.barks[static_cast<std::size_t>(bi)].finds;
      for (std::size_t f = 0; f < finds.size(); ++f)
        if (finds[f].meal.has_breakfast()) {
          fed.insert(e.spawn_index);
          zone.leave_find(e.id, static_cast<int>(f));
          return;
        }
    });
    zone.for_each_mob([&](const MobEntity& e) {
      if (e.alive() && fed.count(e.spawn_index) != 0) everyone[e.spawn_index].insert(e.id);
    });
    const auto watch_them = [&](float seconds, std::map<std::size_t, std::set<EntityId>>& who) {
      run_until(zone, sink, t, seconds, [&] {
        zone.for_each_mob([&](const MobEntity& e) {
          if (e.eating) who[e.spawn_index].insert(e.id);
        });
        return false;
      });
    };
    zone.set_night(true);
    watch_them(130.0f, supped);
    zone.set_night(false);
    watch_them(60.0f, breakfasted);
    INFO(zd.id << ": " << fed.size() << " camps with food, " << supped.size() << " had supper, " << breakfasted.size() << " breakfast");
    CHECK(everyone.size() == fed.size());
    CHECK(supped == everyone);  // every member of every camp, not just some of it
    CHECK(breakfasted == everyone);
    camps += static_cast<int>(fed.size());
  }
  CHECK(camps > 30);
}

TEST_CASE("Phase 57: broken breakfasts are refused", "[content][camp][breakfast]") {
  auto with = [](const std::function<void(json& social, json& breakfast)>& change) {
    ContentDocs d = read_content_docs(EF_CONTENT_DIR);
    for (auto& b : d.social["town"]["barks"])
      if (b["id"] == "brigand_camp")
        for (auto& f : b["finds"])
          if (f.contains("meal")) change(d.social, f["meal"]["breakfast"]);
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
  CHECK(with([](json&, json&) {}).empty());
  CHECK(has(with([](json&, json& b) { b["kept"] = "stock_crumbs"; }), "meal breakfast kept: unknown item visual 'stock_crumbs'"));
  CHECK(has(with([](json&, json& b) { b["kept"] = "portion_meat"; }), "meal breakfast kept 'portion_meat': its slot must be stock"));
  CHECK(has(with([](json&, json& b) { b["kept"] = ""; }), "breakfast: kept must not be empty"));
  CHECK(has(with([](json&, json& b) { b["serve"] = json::array(); }), "meal breakfast serve needs at least one line"));
  CHECK(has(with([](json&, json& b) { b["say"] = {"Morning, {player}."}; }), "meal breakfast say line 'Morning, {player}.'"));
  CHECK(has(with([](json&, json& b) { b["eggs"] = 2; }), "unknown key 'eggs'"));
  CHECK(has(with([](json&, json& b) { b = "eggs"; }), "breakfast: must be an object"));
  CHECK(has(with([](json& s, json&) { s["camp"]["breakfast_seconds"] = {50, 20}; }), "social.camp.breakfast_seconds must be [min, max] with 1"));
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
