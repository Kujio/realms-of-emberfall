// Phase 5: items, equipment, loot, vendors, bank and trade. Pure rules first, then zone behavior.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <random>
#include <set>

#include "game/auction.hpp"
#include "game/items.hpp"
#include "game/loot_rules.hpp"
#include "game/trade.hpp"
#include "zone_support.hpp"

using namespace zt;
using Catch::Approx;

namespace {

template <class F>
int run_until(Zone& z, RecordingSink& sink, std::uint32_t& t, int limit, F done) {
  for (int i = 0; i < limit; ++i) {
    if (done()) return i;
    z.tick(++t, sink);
  }
  return limit;
}

void run(Zone& z, RecordingSink& sink, std::uint32_t& t, int n) {
  for (int i = 0; i < n; ++i) z.tick(++t, sink);
}

const ItemDef& item(const char* id) {
  const ItemDef* it = content().find_item(id);
  if (!it) throw std::runtime_error(std::string("no item ") + id);
  return *it;
}

Wearer wearer(const char* race, const char* cls, int level) {
  const ClassDef* c = content().find_class(cls);
  const SkillCap* dw = c->skill("dual_wield");
  return {content().find_race(race), c, level, dw && skill_cap(*dw, level) > 0};
}

MoveContext ctx_for(const char* cls, int level, bool bank = false) {
  MoveContext m;
  m.wearer = wearer("highlander", cls, level);
  m.bank_open = bank;
  return m;
}

int total_of(const Inventory& inv, const std::string& id) { return count_item(inv, id); }

// Coin plus every stack, keyed by item id.
std::map<std::string, long long> holdings(const PlayerEntity& p) {
  std::map<std::string, long long> h;
  h["(coin)"] = static_cast<long long>(p.coin);
  p.inv.for_each([&](SlotCode, const ItemStackState& s) { h[s.item_id] += s.count; });
  return h;
}

std::map<std::string, long long> sum(std::map<std::string, long long> a, const std::map<std::string, long long>& b) {
  for (const auto& [k, v] : b) a[k] += v;
  for (auto it = a.begin(); it != a.end();) it = it->second == 0 ? a.erase(it) : std::next(it);
  return a;
}

const ZoneDef& flats() { return *content().find_zone("proving_flats"); }

EntityId npc_with_role(Zone& zone, const char* role) {
  EntityId id = 0;
  zone.for_each_npc([&](const NpcEntity& n) {
    if (id == 0 && n.def->role == role) id = n.id;
  });
  return id;
}

// Puts the player next to an NPC and lets interest catch up so it is "seen".
void walk_to(Zone& zone, RecordingSink& sink, std::uint32_t& t, EntityId p, EntityId npc) {
  const NpcEntity* n = zone.find_npc(npc);
  zone.find(p)->pos = {n->pos.x + 2.0f, 0, n->pos.z};
  for (int i = 0; i < 3; ++i) zone.tick(++t, sink);
}

}  // namespace

// ---------------------------------------------------------------- content

TEST_CASE("shipped itemization: 600+ items across every kind, armor progressions for each weight and slot", "[items][content]") {
  int non_scroll = 0;
  std::map<std::string, int> kinds;
  for (const auto& it : content().items)
    if (it.kind != "scroll") {
      ++non_scroll;
      ++kinds[it.kind];
    }
  CHECK(non_scroll >= 600);
  for (const char* k : {"weapon", "armor", "shield", "jewelry", "ammo", "consumable", "bag", "loot"}) CHECK(kinds[k] > 0);
  // Every armor weight has a piece for every armor slot at every tier.
  for (const char* w : kArmorTypes)
    for (const char* slot : {"head", "shoulders", "chest", "arms", "wrist", "hands", "waist", "legs", "feet"}) {
      std::set<int> levels;
      for (const auto& it : content().items)
        if (it.kind == "armor" && it.armor == w && it.source.empty() && std::find(it.slots.begin(), it.slots.end(), slot) != it.slots.end())
          levels.insert(it.req_level);
      CHECK(levels.size() >= 8);
    }
  int named = 0;
  for (const auto& it : content().items)
    if (it.source.rfind("dungeon:", 0) == 0) ++named;
  CHECK(named >= 40);
}

TEST_CASE("item content validation catches bad items", "[items][content]") {
  auto check = [](const char* patch, const char* expect) {
    Content c = content();
    ItemDef bad = item("longsword_t3");
    bad.id = "bad_item";
    if (std::string(patch) == "shield_primary") {
      bad = item("buckler_t1");
      bad.id = "bad_item";
      bad.slot_mask = 1u << static_cast<unsigned>(EquipSlot::Primary);
    } else if (std::string(patch) == "unknown_proc") {
      bad.proc = {"no_such_effect", 0.05f};
    } else if (std::string(patch) == "no_delay") {
      bad.delay = 0.0f;
    } else if (std::string(patch) == "bag_slots") {
      bad = item("cloth_pouch");
      bad.id = "bad_item";
      bad.bag_slots = 40;
    }
    c.items.push_back(bad);
    c.index_items();
    const auto errs = validate_content(c);
    const bool found = std::any_of(errs.begin(), errs.end(), [&](const std::string& e) { return e.find(expect) != std::string::npos; });
    CHECK(found);
  };
  check("shield_primary", "shields go in the secondary slot only");
  check("unknown_proc", "unknown proc effect");
  check("no_delay", "weapons need damage");
  check("bag_slots", "bag_slots must be 1..16");
}

// ---------------------------------------------------------------- restrictions and stats

TEST_CASE("wear restrictions: armor weight, weapon training, level, race and class lists, the off hand", "[items][rules]") {
  std::string why;
  CHECK(can_wear(item("plate_t1_chest"), EquipSlot::Chest, wearer("highlander", "warrior", 1), why));
  CHECK_FALSE(can_wear(item("plate_t1_chest"), EquipSlot::Chest, wearer("highlander", "wizard", 1), why));
  CHECK(why.find("plate") != std::string::npos);
  CHECK(can_wear(item("cloth_t1_chest"), EquipSlot::Chest, wearer("highlander", "warrior", 1), why));  // lighter is fine
  CHECK_FALSE(can_wear(item("plate_t1_chest"), EquipSlot::Legs, wearer("highlander", "warrior", 1), why));
  CHECK_FALSE(can_wear(item("greatsword_t1"), EquipSlot::Primary, wearer("highlander", "cleric", 1), why));  // no 2h slash training
  CHECK(why.find("not trained") != std::string::npos);
  CHECK_FALSE(can_wear(item("plate_t3_chest"), EquipSlot::Chest, wearer("highlander", "warrior", 10), why));
  CHECK(why.find("level 15") != std::string::npos);
  // A weapon in the off hand needs dual wield (warriors at 13).
  CHECK_FALSE(can_wear(item("longsword_t1"), EquipSlot::Secondary, wearer("highlander", "warrior", 5), why));
  CHECK(can_wear(item("longsword_t1"), EquipSlot::Secondary, wearer("highlander", "warrior", 13), why));
  CHECK(can_wear(item("buckler_t1"), EquipSlot::Secondary, wearer("highlander", "warrior", 1), why));
  ItemDef elvish = item("chain_t1_chest");
  elvish.races = {"vaelith"};
  elvish.classes = {"ranger"};
  CHECK_FALSE(can_wear(elvish, EquipSlot::Chest, wearer("highlander", "ranger", 5), why));
  CHECK(can_wear(elvish, EquipSlot::Chest, wearer("vaelith", "ranger", 5), why));
  CHECK_FALSE(can_wear(elvish, EquipSlot::Chest, wearer("vaelith", "warrior", 5), why));
}

TEST_CASE("worn gear adds AC, health, mana, stats and resists; the hastiest item counts", "[items][rules]") {
  Inventory inv;
  inv.equip[static_cast<std::size_t>(EquipSlot::Chest)] = {"plate_t5_chest", 1, 0};
  inv.equip[static_cast<std::size_t>(EquipSlot::Legs)] = {"plate_t5_legs", 1, 0};
  inv.equip[static_cast<std::size_t>(EquipSlot::Hands)] = {"plate_t8_hands", 1, 0};
  inv.equip[static_cast<std::size_t>(EquipSlot::Wrist1)] = {"plate_t7_wrist", 1, 0};
  const GearTotals g = gear_totals(inv, content());
  CHECK(g.ac == item("plate_t5_chest").ac + item("plate_t5_legs").ac + item("plate_t8_hands").ac + item("plate_t7_wrist").ac);
  CHECK(g.hp == item("plate_t5_chest").hp + item("plate_t5_legs").hp + item("plate_t8_hands").hp + item("plate_t7_wrist").hp);
  CHECK(g.haste == std::max(item("plate_t8_hands").haste, item("plate_t7_wrist").haste));
  CHECK(g.haste > 0);
  const DerivedStats base = derive_stats(*content().find_race("highlander"), *content().find_class("warrior"), 40);
  const DerivedStats d = apply_gear(base, g);
  CHECK(d.ac == base.ac + g.ac);
  CHECK(d.max_hp == base.max_hp + g.hp);
  CHECK(d.stats.sta == std::min(255, base.stats.sta + g.stats.sta));
  // Haste: item and spell haste do not stack (the larger wins), slows still apply.
  CHECK(swing_delay(3.0f, 20, 0.0f) == Approx(2.5f));
  CHECK(swing_delay(3.0f, 20, 40.0f) == Approx(3.0f / 1.4f));
  CHECK(swing_delay(3.0f, 20, -30.0f) == Approx(3.0f / 0.9f));
  // Procs: slower weapons proc more per swing.
  CHECK(proc_chance(0.05f, 3.0f) == Approx(0.05f));
  CHECK(proc_chance(0.05f, 4.5f) == Approx(0.075f));
}

TEST_CASE("an equipped weapon replaces bare fists, scaled by the class", "[items][rules][zone]") {
  Zone zone(test_zone(), content(), kDt, 11);
  ZonePlayerInit w = at(0, 0, "Fist", 20);
  const auto p = zone.add_player(w);
  const float fists = zone.find(p)->stats.weapon_damage;
  ZonePlayerInit armed = at(5, 0, "Armed", 20);
  armed.items.push_back({equip_code(EquipSlot::Primary), {"longsword_t5", 1, 0}});
  const auto q = zone.add_player(armed);
  CHECK(zone.find(q)->stats.weapon_damage == Approx(static_cast<float>(item("longsword_t5").damage) * content().find_class("warrior")->combat.weapon_mult));
  CHECK(zone.find(q)->stats.weapon_delay == Approx(item("longsword_t5").delay));
  CHECK(zone.find(q)->stats.weapon_damage > fists * 1.5f);
  // A monk's fists are a real weapon.
  const auto m = zone.add_player(as_class(at(-5, 0, "Monk", 20), "monk"));
  CHECK(zone.find(m)->stats.weapon_damage > fists * 2.0f);
  CHECK(zone.find(m)->stats.offhand_damage > 0.0f);
}

TEST_CASE("vendor prices never allow a buy-low, sell-high loop", "[items][rules]") {
  const auto& E = content().rules.economy;
  for (int value : {1, 2, 3, 7, 10, 99, 1000, 123457})
    for (int cha = 1; cha <= 255; cha += 7) {
      const auto buy = vendor_buy_price(value, cha, E);
      const auto sell = vendor_sell_price(value, cha, E);
      CHECK(buy >= 1);
      CHECK(sell < buy);
    }
  CHECK(vendor_sell_price(0, 75, E) == 0);
  CHECK(vendor_buy_price(1000, 200, E) < vendor_buy_price(1000, 75, E));  // charisma helps
  CHECK(auction_fee(1000, E) == 50);
  CHECK(auction_fee(1, E) == static_cast<std::uint64_t>(E.auction_min_fee));
}

// ---------------------------------------------------------------- moving items

TEST_CASE("moving items: equip, swap, stacks, two-handers, bags and the bank", "[items][inventory]") {
  Inventory inv;
  std::string why;
  const auto& C = content();
  auto warrior = ctx_for("warrior", 20);
  inv.general[0] = {"longsword_t3", 1, 0};
  inv.general[1] = {"greatsword_t3", 1, 0};
  inv.general[2] = {"buckler_t2", 1, 0};
  // Equip a sword and a shield.
  REQUIRE(move_item(inv, C, warrior, general_code(0), equip_code(EquipSlot::Primary), 0, why) == MoveOutcome::Moved);
  REQUIRE(move_item(inv, C, warrior, general_code(2), equip_code(EquipSlot::Secondary), 0, why) == MoveOutcome::Moved);
  // A two-hander cannot go in while the shield is worn.
  CHECK(move_item(inv, C, warrior, general_code(1), equip_code(EquipSlot::Primary), 0, why) == MoveOutcome::Refused);
  CHECK(why.find("off hand") != std::string::npos);
  CHECK(inv.equip[static_cast<std::size_t>(EquipSlot::Primary)].item_id == "longsword_t3");  // unchanged
  // Shield off, then the two-hander swaps with the sword.
  REQUIRE(move_item(inv, C, warrior, equip_code(EquipSlot::Secondary), general_code(5), 0, why) == MoveOutcome::Moved);
  REQUIRE(move_item(inv, C, warrior, general_code(1), equip_code(EquipSlot::Primary), 0, why) == MoveOutcome::Moved);
  CHECK(inv.general[1].item_id == "longsword_t3");
  // Now the shield cannot go back on.
  CHECK(move_item(inv, C, warrior, general_code(5), equip_code(EquipSlot::Secondary), 0, why) == MoveOutcome::Refused);
  // Armor in the wrong slot, or a scroll as a helmet.
  inv.general[3] = {"plate_t1_chest", 1, 0};
  CHECK(move_item(inv, C, warrior, general_code(3), equip_code(EquipSlot::Head), 0, why) == MoveOutcome::Refused);

  // Stacks split and merge.
  inv.general[4] = {"trail_rations", 15, 0};
  REQUIRE(move_item(inv, C, warrior, general_code(4), general_code(6), 5, why) == MoveOutcome::Moved);
  CHECK(inv.general[4].count == 10);
  CHECK(inv.general[6].count == 5);
  REQUIRE(move_item(inv, C, warrior, general_code(6), general_code(4), 0, why) == MoveOutcome::Moved);
  CHECK(inv.general[4].count == 15);
  CHECK(inv.general[6].empty());
  inv.general[6] = {"trail_rations", 10, 0};
  REQUIRE(move_item(inv, C, warrior, general_code(6), general_code(4), 0, why) == MoveOutcome::Moved);  // tops up to 20
  CHECK(inv.general[4].count == 20);
  CHECK(inv.general[6].count == 5);
  CHECK(total_of(inv, "trail_rations") == 25);

  // Bags: contents go with the bag; bags never nest; a bag cannot go inside itself.
  inv.general[7] = {"small_sack", 1, 0};
  REQUIRE(move_item(inv, C, warrior, general_code(6), bag_code(false, 7, 0), 0, why) == MoveOutcome::Moved);
  CHECK(inv.general_bags[7][0].item_id == "trail_rations");
  CHECK_FALSE(slot_valid(inv, bag_code(false, 7, 6), C, 16));  // a six-slot sack
  inv.general[0] = {"cloth_pouch", 1, 0};
  CHECK(move_item(inv, C, warrior, general_code(0), bag_code(false, 7, 1), 0, why) == MoveOutcome::Refused);
  CHECK(move_item(inv, C, warrior, general_code(7), bag_code(false, 7, 1), 0, why) == MoveOutcome::Refused);
  // The bank needs a banker.
  CHECK(move_item(inv, C, warrior, general_code(7), bank_code(0), 0, why) == MoveOutcome::Refused);
  auto at_bank = ctx_for("warrior", 20, true);
  REQUIRE(move_item(inv, C, at_bank, general_code(7), bank_code(0), 0, why) == MoveOutcome::Moved);
  CHECK(inv.bank[0].item_id == "small_sack");
  CHECK(inv.bank_bags[0][0].item_id == "trail_rations");
  CHECK(inv.general_bags[7][0].empty());
  CHECK(total_of(inv, "trail_rations") == 25);
}

TEST_CASE("give_item tops up stacks, then fills the pack, then bags; never a bag in a bag", "[items][inventory]") {
  Inventory inv;
  inv.general[0] = {"leather_satchel", 1, 0};
  for (std::size_t g = 1; g < kGeneralSlots; ++g) inv.general[g] = {"rat_whisker", 20, 0};
  ItemStackState food{"trail_rations", 30, 0};
  CHECK(give_item(inv, content(), food));
  CHECK(inv.general_bags[0][0].count == 20);
  CHECK(inv.general_bags[0][1].count == 10);
  ItemStackState bag{"cloth_pouch", 1, 0};
  CHECK_FALSE(can_give(inv, content(), bag));  // the pack is full and bags do not go in bags
  CHECK_FALSE(give_item(inv, content(), bag));
  CHECK(bag.count == 1);
}

// ---------------------------------------------------------------- loot rules

TEST_CASE("loot tables: weighted pools follow their weights, independent drops their chances, and max_drops caps", "[items][loot]") {
  LootTable t;
  t.max_drops = 3;
  t.drops = {{"rat_whisker", 0.3f, 1, 1}};
  LootPool pool;
  pool.chance = 1.0f;
  pool.entries = {{"a", 6.0f, 1, 1}, {"b", 3.0f, 1, 1}, {"c", 1.0f, 1, 1}};
  t.pools = {pool};
  Rng rng(42);
  std::map<std::string, int> seen;
  const int n = 20000;
  for (int i = 0; i < n; ++i)
    for (const auto& s : roll_loot(t, rng)) ++seen[s.item_id];
  CHECK(seen["rat_whisker"] == Approx(0.3 * n).epsilon(0.05));
  CHECK(seen["a"] == Approx(0.6 * n).epsilon(0.05));
  CHECK(seen["b"] == Approx(0.3 * n).epsilon(0.05));
  CHECK(seen["c"] == Approx(0.1 * n).epsilon(0.08));
  // "Nothing" entries and the cap.
  LootTable cap;
  cap.max_drops = 2;
  LootPool many;
  many.rolls = 5;
  many.entries = {{"x", 1.0f, 1, 1}, {"", 1.0f, 1, 1}};
  cap.pools = {many};
  int total = 0;
  int maxed = 0;
  for (int i = 0; i < 5000; ++i) {
    const auto got = roll_loot(cap, rng);
    REQUIRE(got.size() <= 2);
    total += static_cast<int>(got.size());
    if (got.size() == 2) ++maxed;
  }
  CHECK(maxed > 3000);  // five 50% rolls nearly always reach the cap of two
  CHECK(total > 0);
}

TEST_CASE("every shipped loot table drops level-appropriate gear", "[items][loot][content]") {
  Rng rng(7);
  for (const auto& m : content().mobs) {
    const LootTable* t = content().find_loot(m.loot);
    if (!t) continue;
    int gear = 0;
    for (int i = 0; i < 400; ++i)
      for (const auto& s : roll_loot(*t, rng)) {
        const ItemDef& d = item(s.item_id.c_str());
        if (d.equippable()) {
          ++gear;
          CHECK(d.req_level <= m.level);
          CHECK(d.req_level >= std::max(0, m.level - 8));
        }
        CHECK_FALSE(d.summoned);
      }
    CHECK(gear > 40);  // roughly a fifth of kills or better
  }
}

TEST_CASE("need beats greed, the highest roll wins, and all-pass leaves the item free", "[items][loot]") {
  Rng rng(3);
  for (int i = 0; i < 200; ++i) {
    std::vector<RollEntry> e{{1, RollChoice::Greed, 0}, {2, RollChoice::Need, 0}, {3, RollChoice::Greed, 0}, {4, RollChoice::Pass, 0}};
    const int w = resolve_rolls(e, rng);
    CHECK(w == 1);
    CHECK(e[3].roll == 0);
  }
  for (int i = 0; i < 200; ++i) {
    std::vector<RollEntry> e{{1, RollChoice::Greed, 0}, {2, RollChoice::Greed, 0}};
    const int w = resolve_rolls(e, rng);
    REQUIRE(w >= 0);
    CHECK(e[static_cast<std::size_t>(w)].roll >= e[static_cast<std::size_t>(1 - w)].roll);
  }
  std::vector<RollEntry> pass{{1, RollChoice::Pass, 0}, {2, RollChoice::Pass, 0}};
  CHECK(resolve_rolls(pass, rng) == -1);
  CHECK(round_robin(5, {10, 20, 30}, 1) == std::vector<std::int64_t>{20, 30, 10, 20, 30});
  CHECK(split_coin(10, 3) == std::vector<std::uint64_t>{4, 3, 3});
}

// ---------------------------------------------------------------- trade (pure)

TEST_CASE("a trade either completes entirely or changes nothing", "[items][trade]") {
  const auto& C = content();
  Inventory a;
  Inventory b;
  std::uint64_t ca = 100;
  std::uint64_t cb = 50;
  a.general[0] = {"longsword_t2", 1, 0};
  a.general[1] = {"trail_rations", 5, 0};
  b.general[0] = {"plate_t1_chest", 1, 0};
  TradeSide sa;
  TradeSide sb;
  std::string why;
  REQUIRE(can_offer(a, C, sa, general_code(0), why));
  sa.slots[0] = general_code(0);
  sa.offered[0] = a.general[0];
  sa.coin = 30;
  sb.slots[0] = general_code(0);
  sb.offered[0] = b.general[0];
  CHECK_FALSE(execute_trade(a, ca, sa, b, cb, sb, C, why));  // not accepted yet
  sa.accepted = sb.accepted = true;
  // B's pack is full of junk except the offered slot: A's sword fits in the freed slot.
  for (std::size_t g = 1; g < kGeneralSlots; ++g) b.general[g] = {"rat_whisker", 20, 0};
  REQUIRE(execute_trade(a, ca, sa, b, cb, sb, C, why));
  CHECK(ca == 70);
  CHECK(cb == 80);
  CHECK(total_of(a, "plate_t1_chest") == 1);
  CHECK(total_of(b, "longsword_t2") == 1);
  CHECK(total_of(a, "longsword_t2") == 0);
  // Two stacks into a pack with no room for both: refused, and nothing moves.
  const Inventory a_before = a;
  const Inventory b_before = b;
  TradeSide two;
  two.slots[0] = general_code(0);
  two.offered[0] = a.general[0];
  two.slots[1] = general_code(1);
  two.offered[1] = a.general[1];
  two.accepted = true;
  for (std::size_t g = 0; g < kGeneralSlots; ++g)
    if (b.general[g].empty()) b.general[g] = {"bone_chips", 20, 0};
  const Inventory b_full = b;
  TradeSide none;
  none.accepted = true;
  ca = 70;
  cb = 80;
  CHECK_FALSE(execute_trade(a, ca, two, b, cb, none, C, why));
  CHECK(why.find("room") != std::string::npos);
  CHECK(total_of(a, "plate_t1_chest") == total_of(a_before, "plate_t1_chest"));
  CHECK(total_of(a, "trail_rations") == 5);
  CHECK(total_of(b, "bone_chips") == total_of(b_full, "bone_chips"));
  CHECK(ca == 70);
  CHECK(cb == 80);
  (void)b_before;
  // An offer that no longer matches the pack is refused.
  TradeSide stale = two;
  stale.offered[1].count = 99;
  CHECK_FALSE(execute_trade(a, ca, stale, b, cb, none, C, why));
  // No-trade items and bags with things in them cannot be offered.
  Inventory c;
  c.general[0] = {"rattlebone_ring", 1, 0};
  TradeSide sc;
  if (item("obsidian_ring").no_trade) {
    c.general[0] = {"obsidian_ring", 1, 0};
    CHECK_FALSE(can_offer(c, C, sc, general_code(0), why));
  }
  c.general[1] = {"small_sack", 1, 0};
  c.general_bags[1][0] = {"rat_whisker", 1, 0};
  CHECK_FALSE(can_offer(c, C, sc, general_code(1), why));
  c.equip[static_cast<std::size_t>(EquipSlot::Chest)] = {"plate_t1_chest", 1, 0};
  CHECK_FALSE(can_offer(c, C, sc, equip_code(EquipSlot::Chest), why));
}

TEST_CASE("lore items: one per character, enforced on trades", "[items][trade]") {
  const auto& C = content();
  const ItemDef& lore = item("rattlebone_blade");
  REQUIRE(lore.lore);
  Inventory a;
  Inventory b;
  a.general[0] = {lore.id, 1, 0};
  b.general[0] = {lore.id, 1, 0};
  std::uint64_t ca = 0, cb = 0;
  TradeSide sa;
  sa.slots[0] = general_code(0);
  sa.offered[0] = a.general[0];
  sa.accepted = true;
  TradeSide sb;
  sb.accepted = true;
  std::string why;
  CHECK_FALSE(execute_trade(a, ca, sa, b, cb, sb, C, why));
  CHECK(why.find("lore") != std::string::npos);
  CHECK(total_of(a, lore.id) == 1);
}

// ---------------------------------------------------------------- zone: trade, fuzzed

TEST_CASE("trading never creates or destroys items or coin, under random offers, cancels, moves and disconnects", "[items][trade][fuzz][zone]") {
  const std::vector<std::string> pool{"longsword_t2", "trail_rations", "plate_t1_chest", "small_sack", "rat_whisker", "minor_draught", "cloth_pouch"};
  std::mt19937 rng(2024);
  for (int round = 0; round < 60; ++round) {
    Zone zone(test_zone(), content(), kDt, 500 + static_cast<std::uint64_t>(round));
    RecordingSink sink;
    std::uint32_t t = 0;
    auto make = [&](const char* name, float x) {
      ZonePlayerInit i = at(x, 0, name, 10);
      i.coin = 1000;
      for (std::size_t g = 0; g < kGeneralSlots; ++g)
        if (rng() % 3 != 0) {
          const std::string& id = pool[rng() % pool.size()];
          const ItemDef& d = item(id.c_str());
          i.items.push_back({general_code(g), {id, 1 + static_cast<int>(rng() % static_cast<unsigned>(d.stack)), 0}});
        }
      return zone.add_player(i);
    };
    EntityId a = make("Alpha", 0);
    EntityId b = make("Beta", 3);
    zone.tick(++t, sink);
    const auto start = sum(holdings(*zone.find(a)), holdings(*zone.find(b)));
    std::map<std::string, long long> gone;  // what a disconnected player took with them
    int completed = 0;
    for (int step = 0; step < 80; ++step) {
      PlayerEntity* pa = zone.find(a);
      PlayerEntity* pb = zone.find(b);
      if (!pa || !pb) break;
      const EntityId who = rng() % 2 ? a : b;
      const EntityId other = who == a ? b : a;
      switch (rng() % 12) {
        case 0: zone.trade_request(who, other, sink); break;
        case 1: zone.trade_respond(who, other, rng() % 4 != 0, sink); break;
        case 2:
        case 3: zone.trade_set_item(who, static_cast<int>(rng() % kTradeSlots), general_code(rng() % kGeneralSlots), sink); break;
        case 4: zone.trade_set_coin(who, rng() % 1500, sink); break;
        case 5:
        case 6:
        case 7: {
          const bool before = zone.in_trade(a);
          zone.trade_accept(who, rng() % 5 != 0, sink);
          if (before && !zone.in_trade(a) && sink.last<proto::TradeClosed>(a) && sink.last<proto::TradeClosed>(a)->completed) ++completed;
          break;
        }
        case 8: zone.trade_cancel(who, "", sink); break;
        case 9: zone.move_item(who, general_code(rng() % kGeneralSlots), general_code(rng() % kGeneralSlots), 0, sink); break;
        case 10: zone.trade_set_item(who, static_cast<int>(rng() % kTradeSlots), kNoSlot, sink); break;
        case 11:
          if (rng() % 6 == 0) {  // disconnect mid-whatever
            gone = sum(gone, holdings(*zone.find(who)));
            zone.remove_player(who, sink);
          }
          break;
      }
      zone.tick(++t, sink);
      std::map<std::string, long long> now = gone;
      if (const PlayerEntity* x = zone.find(a)) now = sum(now, holdings(*x));
      if (const PlayerEntity* x = zone.find(b)) now = sum(now, holdings(*x));
      REQUIRE(now == start);
    }
    (void)completed;
  }
}

TEST_CASE("a trade over the zone: both accept, items and coin swap, and both are saved together", "[items][trade][zone]") {
  struct TradeSink final : ZoneSink {
    RecordingSink inner;
    int trades = 0;
    void zone_send(const PlayerEntity& to, std::uint8_t ch, std::span<const std::uint8_t> p) override { inner.zone_send(to, ch, p); }
    void zone_correction(const PlayerEntity&, const char*) override {}
    void zone_violation(const PlayerEntity&, const char*) override {}
    void zone_trade_completed(const PlayerEntity&, const PlayerEntity&) override { ++trades; }
  } sink;
  Zone zone(test_zone(), content(), kDt, 77);
  std::uint32_t t = 0;
  ZonePlayerInit ia = at(0, 0, "Seller", 10);
  ia.coin = 10;
  ia.items.push_back({general_code(0), {"longsword_t2", 1, 0}});
  ZonePlayerInit ib = at(4, 0, "Buyer", 10);
  ib.coin = 500;
  const auto a = zone.add_player(ia);
  const auto b = zone.add_player(ib);
  zone.tick(++t, sink);
  zone.trade_request(a, b, sink);
  REQUIRE(sink.inner.last<proto::TradeInvite>(b));
  zone.trade_respond(b, a, true, sink);
  CHECK(zone.in_trade(a));
  CHECK(zone.in_trade(b));
  // Items are locked while trading.
  zone.move_item(a, general_code(0), general_code(3), 0, sink);
  CHECK(zone.find(a)->inv.general[0].item_id == "longsword_t2");
  zone.trade_set_item(a, 0, general_code(0), sink);
  zone.trade_set_coin(b, 300, sink);
  zone.trade_accept(a, true, sink);
  // Changing the offer clears both accepts.
  zone.trade_set_coin(b, 250, sink);
  auto st = sink.inner.last<proto::TradeState>(a);
  REQUIRE(st);
  CHECK_FALSE(st->my_accept);
  CHECK(st->their_coin == 250);
  zone.trade_accept(a, true, sink);
  zone.trade_accept(b, true, sink);
  CHECK(sink.trades == 1);
  CHECK_FALSE(zone.in_trade(a));
  CHECK(zone.find(a)->coin == 260);
  CHECK(zone.find(b)->coin == 250);
  CHECK(count_of(*zone.find(b), "longsword_t2") == 1);
  CHECK(count_of(*zone.find(a), "longsword_t2") == 0);
  // Walking away cancels an open trade.
  zone.trade_request(a, b, sink);
  zone.trade_respond(b, a, true, sink);
  REQUIRE(zone.in_trade(a));
  zone.find(b)->pos = {200, 0, 0};
  for (int i = 0; i < 12; ++i) zone.tick(++t, sink);
  CHECK_FALSE(zone.in_trade(a));
  CHECK(sink.inner.chat_count(a, "too far") + static_cast<int>(sink.inner.all<proto::TradeClosed>(a).size()) >= 1);
}

// ---------------------------------------------------------------- zone: equipment, use, procs, archery

TEST_CASE("equipping through the zone updates stats, the character sheet and what others see held", "[items][zone]") {
  Zone zone(test_zone(), content(), kDt, 21);
  RecordingSink sink;
  std::uint32_t t = 0;
  ZonePlayerInit i = at(0, 0, "Gear", 20);
  i.items.push_back({general_code(0), {"plate_t3_chest", 1, 0}});
  i.items.push_back({general_code(1), {"longsword_t5", 1, 0}});
  i.items.push_back({general_code(2), {"wizard_robe_nonexistent", 1, 0}});  // unknown items are dropped on load
  i.items.push_back({general_code(3), {"plate_t3_shoulders", 1, 0}});
  i.items.push_back({general_code(4), {"plate_t3_hands", 1, 0}});
  i.items.push_back({general_code(5), {"plate_t3_waist", 1, 0}});
  i.items.push_back({general_code(6), {"plate_t3_feet", 1, 0}});
  i.items.push_back({equip_code(EquipSlot::Head), {"plate_t3_head", 1, 0}});
  i.items.push_back({equip_code(EquipSlot::Legs), {"plate_t3_legs", 1, 0}});
  i.items.push_back({equip_code(EquipSlot::Arms), {"plate_t3_arms", 1, 0}});
  i.items.push_back({equip_code(EquipSlot::Wrist2), {"plate_t3_wrist", 1, 0}});
  i.items.push_back({equip_code(EquipSlot::Back), {"martial_back_t3", 1, 0}});
  const auto p = zone.add_player(i);
  const auto watcher = zone.add_player(at(3, 0, "Watcher", 20));
  zone.tick(++t, sink);
  const int ac0 = zone.find(p)->stats.ac;
  zone.use_item(p, general_code(0), 0, sink);  // "use" on armor equips it
  CHECK(zone.find(p)->inv.equip[static_cast<std::size_t>(EquipSlot::Chest)].item_id == "plate_t3_chest");
  CHECK(zone.find(p)->stats.ac == ac0 + item("plate_t3_chest").ac);
  zone.move_item(p, general_code(1), equip_code(EquipSlot::Primary), 0, sink);
  zone.tick(++t, sink);
  auto sheet = sink.last<proto::CharacterSheet>(p);
  REQUIRE(sheet);
  CHECK(sheet->ac == zone.find(p)->stats.ac);
  CHECK(sheet->weapon_damage == static_cast<int>(std::lround(zone.find(p)->stats.weapon_damage)));
  auto held = sink.last<proto::EntityEquipment>(watcher);
  REQUIRE(held);
  CHECK(held->entity_id == p);
  CHECK(held->main_hand == "longsword_t5");
  CHECK(held->chest == "plate_t3_chest");  // the chest piece picks the outfit others see (v14)
  CHECK(held->head == "plate_t3_head");
  CHECK(held->shoulders.empty());
  // Phase 73: and the legs, the arms, each wrist by itself, and the cloak.
  CHECK(held->legs == "plate_t3_legs");
  CHECK(held->arms == "plate_t3_arms");
  CHECK(held->wrist1.empty());
  CHECK(held->wrist2 == "plate_t3_wrist");
  CHECK(held->back == "martial_back_t3");
  // Phase 72: the shoulders, gloves, belt and boots show too, each as it is put on.
  for (std::size_t bag = 3; bag <= 6; ++bag) zone.use_item(p, general_code(bag), 0, sink);
  zone.tick(++t, sink);
  held = sink.last<proto::EntityEquipment>(watcher);
  REQUIRE(held);
  CHECK(held->shoulders == "plate_t3_shoulders");
  CHECK(held->hands == "plate_t3_hands");
  CHECK(held->waist == "plate_t3_waist");
  CHECK(held->feet == "plate_t3_feet");
  const auto late = zone.add_player(at(2, 2, "Latecomer", 20));  // a new watcher learns it from the spawn
  zone.tick(++t, sink);
  bool seen = false;
  for (const auto& sp : sink.all<proto::EntitySpawn>(late))
    if (sp.entity_id == p) seen = sp.chest == "plate_t3_chest" && sp.main_hand == "longsword_t5" && sp.shoulders == "plate_t3_shoulders" &&
                                sp.hands == "plate_t3_hands" && sp.waist == "plate_t3_waist" && sp.feet == "plate_t3_feet" && sp.legs == "plate_t3_legs" &&
                                sp.arms == "plate_t3_arms" && sp.wrist1.empty() && sp.wrist2 == "plate_t3_wrist" && sp.back == "martial_back_t3";
  CHECK(seen);
  // Phase 73: a hidden helmet is worn, but told to nobody, neither those who saw it nor those who come later.
  const int ac_on = zone.find(p)->stats.ac;
  zone.find(p)->save_dirty = false;
  CHECK_FALSE(sink.last<proto::CharacterSheet>(p)->helmet_hidden);
  zone.show_helmet(p, false, sink);
  CHECK(sink.last<proto::EntityEquipment>(watcher)->head.empty());
  CHECK(sink.last<proto::EntityEquipment>(p)->head.empty());
  CHECK(sink.last<proto::CharacterSheet>(p)->helmet_hidden);
  CHECK(zone.find(p)->stats.ac == ac_on);
  CHECK(zone.find(p)->save_dirty);
  const auto later = zone.add_player(at(2, 3, "Later", 20));
  zone.tick(++t, sink);
  bool met = false;
  for (const auto& sp : sink.all<proto::EntitySpawn>(later))
    if (sp.entity_id == p) met = sp.head.empty() && sp.legs == "plate_t3_legs";
  CHECK(met);
  zone.show_helmet(p, true, sink);
  CHECK(sink.last<proto::EntityEquipment>(later)->head == "plate_t3_head");
  CHECK(sink.last<proto::Inventory>(p));
  CHECK(zone.find(p)->save_dirty);
  CHECK(count_of(*zone.find(p), "wizard_robe_nonexistent") == 0);
}

TEST_CASE("consumables: a potion heals and is used up, food is a lasting buff, bandages take a cast", "[items][zone]") {
  Zone zone(test_zone(), content(), kDt, 23);
  RecordingSink sink;
  std::uint32_t t = 0;
  ZonePlayerInit i = at(0, 0, "Thirsty", 30);
  i.items.push_back({general_code(0), {"greater_draught", 3, 0}});
  i.items.push_back({general_code(1), {"hearty_stew", 2, 0}});
  i.items.push_back({general_code(2), {"silk_bandage", 2, 0}});
  const auto p = zone.add_player(i);
  zone.tick(++t, sink);
  PlayerEntity& u = *zone.find(p);
  u.hp = 10;
  zone.use_item(p, general_code(0), 0, sink);
  CHECK(zone.find(p)->hp > 10);
  CHECK(zone.find(p)->inv.general[0].count == 2);
  zone.use_item(p, general_code(0), 0, sink);  // recast
  CHECK(zone.find(p)->inv.general[0].count == 2);
  zone.use_item(p, general_code(1), 0, sink);
  CHECK(std::any_of(zone.find(p)->buffs.begin(), zone.find(p)->buffs.end(), [](const ActiveBuff& b) { return b.stack_group == "well_fed"; }));
  CHECK(zone.find(p)->inv.general[1].count == 1);
  run(zone, sink, t, 40);
  zone.find(p)->hp = 10;
  zone.use_item(p, general_code(2), 0, sink);
  CHECK(zone.find(p)->cast.casting());
  CHECK(zone.find(p)->inv.general[2].count == 2);  // used up when the cast lands
  run_until(zone, sink, t, 200, [&] { return !zone.find(p)->cast.casting(); });
  CHECK(zone.find(p)->inv.general[2].count == 1);
  CHECK(zone.find(p)->hp > 10);
}

TEST_CASE("weapon procs fire on landed hits through the spell engine", "[items][zone]") {
  Content c = content();
  for (auto& it : c.items)
    if (it.id == "longsword_t10") it.proc = {"proc_fire_45", 0.5f};
  c.index_items();
  REQUIRE(c.find_item_effect("proc_fire_45"));
  Zone zone(test_zone(), c, kDt, 29);
  RecordingSink sink;
  std::uint32_t t = 0;
  ZonePlayerInit i = at(0, 0, "Procer", 45);
  i.items.push_back({equip_code(EquipSlot::Primary), {"longsword_t10", 1, 0}});
  const auto p = zone.add_player(i);
  MobDef dummy_mob = mob("road_brigand");
  dummy_mob.level = 45;
  dummy_mob.hp_mult = 50.0f;
  dummy_mob.damage_mult = 0.01f;
  dummy_mob.aggro_radius = 0;
  dummy_mob.loot.clear();
  const auto m = zone.spawn_mob(dummy_mob, {2, 0, 0});
  zone.tick(++t, sink);
  zone.set_target(p, m, sink);
  zone.set_auto_attack(p, true, sink);
  run(zone, sink, t, 20 * 60);
  int procs = 0;
  int hits = 0;
  for (const auto& e : sink.all<proto::CombatEvent>(p)) {
    if (e.source_id == p && e.ability.empty() && (e.kind == static_cast<std::uint8_t>(CombatKind::Hit) || e.kind == static_cast<std::uint8_t>(CombatKind::Crit))) ++hits;
    if (e.ability == "Searing Burst") ++procs;
  }
  UNSCOPED_INFO("hits " << hits << " procs " << procs);
  CHECK(hits >= 6);
  CHECK(procs >= hits / 5);
  CHECK(procs <= hits);
}

TEST_CASE("archery shots need a bow, and the bow adds to them", "[items][zone]") {
  Zone zone(test_zone(), content(), kDt, 31);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto p = zone.add_player(as_class(at(0, 0, "Archer", 10), "ranger"));
  MobDef target = mob("road_brigand");
  target.level = 10;
  target.aggro_radius = 0;
  target.hp_mult = 50.0f;
  const auto m = zone.spawn_mob(target, {20, 0, 0});
  zone.tick(++t, sink);
  zone.use_ability(p, "quick_shot", m, sink);
  CHECK(sink.last<proto::AbilityResult>(p)->message.find("need a bow") != std::string::npos);
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ranged)) = {"shortbow_t3", 1, 0};
  // Phase 16: a bow alone is not enough; every shot uses an arrow.
  zone.use_ability(p, "quick_shot", m, sink);
  CHECK(sink.last<proto::AbilityResult>(p)->message == "You need arrows in your ammo slot to use Quick Shot.");
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ammo)) = {"training_sword", 1, 0};
  zone.use_ability(p, "quick_shot", m, sink);
  CHECK(sink.last<proto::AbilityResult>(p)->message.find("not arrows") != std::string::npos);
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ammo)) = {"rough_arrows", 2, 0};
  zone.use_ability(p, "quick_shot", m, sink);
  CHECK(sink.last<proto::AbilityResult>(p)->ok);
  CHECK(zone.find(p)->inv.at(equip_code(EquipSlot::Ammo))->count == 1);
  for (int i = 0; i < 200; ++i) zone.tick(++t, sink);  // the cooldown
  zone.use_ability(p, "quick_shot", m, sink);
  CHECK(sink.last<proto::AbilityResult>(p)->ok);
  CHECK(zone.find(p)->inv.at(equip_code(EquipSlot::Ammo))->empty());
  CHECK(sink.chat_count(p, "You have loosed your last Rough Arrows.") == 1);
  for (int i = 0; i < 200; ++i) zone.tick(++t, sink);
  zone.use_ability(p, "quick_shot", m, sink);
  CHECK(sink.last<proto::AbilityResult>(p)->message.find("need arrows") != std::string::npos);
}

TEST_CASE("the last arrow hits as hard as any other", "[items][zone]") {
  // Two identical fights (same seed), one archer down to a single arrow: the shots land for the same damage.
  auto shot = [](int arrows) {
    Zone zone(test_zone(), content(), kDt, 33);
    RecordingSink sink;
    std::uint32_t t = 0;
    const auto p = zone.add_player(as_class(at(0, 0, "Archer", 20), "ranger"));
    MobDef target = mob("road_brigand");
    target.level = 1;  // always hit
    target.aggro_radius = 0;
    target.hp_mult = 50.0f;
    const auto m = zone.spawn_mob(target, {20, 0, 0});
    *zone.find(p)->inv.at(equip_code(EquipSlot::Ranged)) = {"shortbow_t3", 1, 0};
    *zone.find(p)->inv.at(equip_code(EquipSlot::Ammo)) = {"steelhead_arrows", arrows, 0};
    zone.tick(++t, sink);
    const int before = zone.find_mob(m)->hp;
    zone.use_ability(p, "quick_shot", m, sink);
    REQUIRE(sink.last<proto::AbilityResult>(p)->ok);
    CHECK(zone.find(p)->shot_ammo_damage == -1);  // only for the shot itself
    return before - zone.find_mob(m)->hp;
  };
  const int last = shot(1);
  CHECK(last > 0);
  CHECK(last == shot(2));
}

namespace {
// Phase 17: shots a player's ranged auto-attack loosed at `m`: hits, misses, and shots a monster that cannot
// reach its attacker evades (it leashes).
int shots_at(const RecordingSink& sink, EntityId p, EntityId m) {
  int n = 0;
  for (const auto& e : sink.all<proto::CombatEvent>(p))
    if (e.source_id == p && e.target_id == m &&
        (e.kind == static_cast<std::uint8_t>(CombatKind::Shot) || e.kind == static_cast<std::uint8_t>(CombatKind::ShotMiss) ||
         e.kind == static_cast<std::uint8_t>(CombatKind::Evade)))
      ++n;
  return n;
}
}  // namespace

TEST_CASE("the ranged auto-attack shoots on the bow's delay and uses arrows", "[items][zone][ranged]") {
  Zone zone(test_zone(), content(), kDt, 41);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto p = zone.add_player(as_class(at(0, 0, "Archer", 20), "ranger"));
  MobDef target = mob("road_brigand");
  target.level = 1;
  target.aggro_radius = 0;
  target.hp_mult = 400.0f;
  target.damage_mult = 0.0f;
  target.run_speed = 0.0f;  // it stays where it stands
  const auto m = zone.spawn_mob(target, {20, 0, 0});
  zone.tick(++t, sink);
  zone.set_target(p, m, sink);
  // No bow: refused, and it stays off.
  zone.set_auto_attack(p, true, sink, true);
  CHECK_FALSE(zone.find(p)->auto_fire);
  CHECK(sink.chat_count(p, "You need a bow or a thrown weapon in your ranged slot") == 1);
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ranged)) = {"shortbow_t3", 1, 0};
  zone.set_auto_attack(p, true, sink, true);
  CHECK_FALSE(zone.find(p)->auto_fire);
  CHECK(sink.chat_count(p, "You need arrows in your ammo slot to shoot your Elmwood Shortbow.") == 1);
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ammo)) = {"rough_arrows", 12, 0};
  // Melee first: turning the ranged attack on turns it off.
  zone.set_auto_attack(p, true, sink);
  REQUIRE(zone.find(p)->auto_attack);
  zone.set_auto_attack(p, true, sink, true);
  CHECK(zone.find(p)->auto_fire);
  CHECK_FALSE(zone.find(p)->auto_attack);
  CHECK(sink.chat_count(p, "Ranged attack is on.") == 1);
  // 20 m off, inside the bow's 30 m: a shot every 3 s (60 ticks), each using an arrow.
  for (int i = 0; i < 60 * 3; ++i) zone.tick(++t, sink);
  CHECK(shots_at(sink, p, m) == 3);
  CHECK(zone.find(p)->inv.at(equip_code(EquipSlot::Ammo))->count == 9);
  CHECK(zone.find(p)->skill("archery") > 0);
  // Out of range: no shots (a warning instead), nothing used.
  zone.find(p)->pos = {-20, 0, 0};
  const int before = shots_at(sink, p, m);
  for (int i = 0; i < 60 * 2; ++i) zone.tick(++t, sink);
  CHECK(shots_at(sink, p, m) == before);
  CHECK(sink.chat_count(p, "Your target is out of range.") >= 1);
  CHECK(zone.find(p)->inv.at(equip_code(EquipSlot::Ammo))->count == 9);
  // Back in range, the quiver runs dry: the last arrow still flies, then the ranged attack stops.
  zone.find(p)->pos = {0, 0, 0};
  for (int i = 0; i < 60 * 12; ++i) zone.tick(++t, sink);
  CHECK(shots_at(sink, p, m) == before + 9);
  CHECK(zone.find(p)->inv.at(equip_code(EquipSlot::Ammo))->empty());
  CHECK(sink.chat_count(p, "You have loosed your last Rough Arrows.") == 1);
  CHECK_FALSE(zone.find(p)->auto_fire);
}

TEST_CASE("thrown weapons are their own ammunition", "[items][zone][ranged]") {
  Zone zone(test_zone(), content(), kDt, 43);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto p = zone.add_player(at(0, 0, "Hurler", 20));  // a warrior
  MobDef target = mob("road_brigand");
  target.level = 1;
  target.aggro_radius = 0;
  target.hp_mult = 400.0f;
  target.damage_mult = 0.0f;
  target.run_speed = 0.0f;
  const auto m = zone.spawn_mob(target, {12, 0, 0});
  const ItemDef* axes = content().find_item("throwing_axe_t2");
  REQUIRE(axes);
  CHECK(axes->stack > 1);
  zone.find(p)->inv.general[0] = {"throwing_axe_t2", 2, 0};
  zone.tick(++t, sink);
  zone.move_item(p, general_code(0), equip_code(EquipSlot::Ranged), 0, sink);  // worn as a stack
  REQUIRE(zone.find(p)->inv.at(equip_code(EquipSlot::Ranged))->count == 2);
  REQUIRE(sink.last<proto::EntityEquipment>(p));
  CHECK(sink.last<proto::EntityEquipment>(p)->ranged == "throwing_axe_t2");
  zone.set_target(p, m, sink);
  zone.set_auto_attack(p, true, sink, true);  // no arrows needed
  REQUIRE(zone.find(p)->auto_fire);
  for (int i = 0; i < 20 * 8; ++i) zone.tick(++t, sink);
  CHECK(shots_at(sink, p, m) == 2);
  CHECK(zone.find(p)->inv.at(equip_code(EquipSlot::Ranged))->empty());
  CHECK(sink.chat_count(p, "You have thrown your last Bronze Throwing Axes.") == 1);
  CHECK_FALSE(zone.find(p)->auto_fire);
  CHECK(zone.find(p)->skill("throwing") > 0);
  REQUIRE(sink.last<proto::EntityEquipment>(p));
  CHECK(sink.last<proto::EntityEquipment>(p)->ranged.empty());  // the empty hand shows
}

TEST_CASE("switching between melee and ranged attack adds no attacks", "[items][zone][ranged]") {
  Zone zone(test_zone(), content(), kDt, 47);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto p = zone.add_player(as_class(at(0, 0, "Switcher", 1), "ranger"));
  MobDef target = mob("road_brigand");
  target.level = 1;
  target.aggro_radius = 0;
  target.hp_mult = 400.0f;
  target.damage_mult = 0.0f;
  target.run_speed = 0.0f;
  const auto m = zone.spawn_mob(target, {1.5f, 0, 0});  // in melee reach and bow range
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ranged)) = {"shortbow_t3", 1, 0};
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ammo)) = {"rough_arrows", 20, 0};
  zone.tick(++t, sink);
  zone.set_target(p, m, sink);
  const float quickest = std::min(zone.find(p)->stats.weapon_delay, 3.0f);  // fists or the bow's 3 s
  // Flip the mode every tick for 12 s and count the ticks that hold an attack of either kind.
  int rounds = 0;
  int last = 0;
  for (int i = 0; i < 20 * 12; ++i) {
    zone.set_auto_attack(p, true, sink, i % 2 == 0);
    zone.tick(++t, sink);
    int now = 0;
    for (const auto& e : sink.all<proto::CombatEvent>(p))
      if (e.source_id == p && e.target_id == m) ++now;
    if (now > last) ++rounds;
    last = now;
  }
  CHECK(rounds >= 2);
  CHECK(rounds <= static_cast<int>(12.0f / quickest) + 1);  // one attack clock, not one per mode
  CHECK(zone.find(p)->inv.at(equip_code(EquipSlot::Ammo))->count < 20);  // the bow did shoot
}

TEST_CASE("switching modes waits out even a heavily slowed swing", "[items][zone][ranged]") {
  Zone zone(test_zone(), content(), kDt, 51);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto p = zone.add_player(as_class(at(0, 0, "Slowed", 1), "ranger"));
  MobDef target = mob("road_brigand");
  target.level = 1;
  target.aggro_radius = 0;
  target.hp_mult = 400.0f;
  target.damage_mult = 0.0f;
  target.run_speed = 0.0f;
  const auto m = zone.spawn_mob(target, {10, 0, 0});
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ranged)) = {"shortbow_t3", 1, 0};
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ammo)) = {"rough_arrows", 20, 0};
  zone.tick(++t, sink);
  zone.set_target(p, m, sink);
  zone.find(p)->swing_ready_tick = t + 20 * 90;  // a melee swing slowed to 90 s
  zone.set_auto_attack(p, true, sink, true);
  REQUIRE(zone.find(p)->auto_fire);
  for (int i = 0; i < 20 * 85; ++i) zone.tick(++t, sink);
  CHECK(shots_at(sink, p, m) == 0);
  for (int i = 0; i < 20 * 10; ++i) zone.tick(++t, sink);
  CHECK(shots_at(sink, p, m) >= 1);
}

TEST_CASE("switching to melee after the tick counter wraps does not freeze it", "[items][zone][ranged]") {
  Zone zone(test_zone(), content(), kDt, 49);
  RecordingSink sink;
  std::uint32_t t = std::numeric_limits<std::uint32_t>::max() - 100;
  const auto p = zone.add_player(as_class(at(0, 0, "Wrapper", 1), "ranger"));
  MobDef target = mob("road_brigand");
  target.level = 1;
  target.aggro_radius = 0;
  target.hp_mult = 400.0f;
  target.damage_mult = 0.0f;
  target.run_speed = 0.0f;
  const auto m = zone.spawn_mob(target, {1.5f, 0, 0});
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ranged)) = {"shortbow_t3", 1, 0};
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ammo)) = {"rough_arrows", 20, 0};
  zone.tick(++t, sink);
  zone.set_target(p, m, sink);
  zone.set_auto_attack(p, true, sink, true);
  zone.tick(++t, sink);
  REQUIRE(shots_at(sink, p, m) == 1);  // the next shot is due just before the counter wraps
  zone.find(p)->pos = {-40, 0, 0};    // out of bow range until the counter has wrapped
  for (int i = 0; i < 120; ++i) zone.tick(++t, sink);
  REQUIRE(t < 100);
  zone.find(p)->pos = {0, 0, 0};
  zone.set_auto_attack(p, true, sink);  // melee
  const auto attacks = [&] {
    int n = 0;
    for (const auto& e : sink.all<proto::CombatEvent>(p))
      if (e.source_id == p && e.target_id == m) ++n;
    return n;
  };
  const int before = attacks();
  for (int i = 0; i < 20 * 5; ++i) zone.tick(++t, sink);
  CHECK(attacks() > before);
}

TEST_CASE("a ranged shot needs a clear line to the target", "[items][zone][ranged]") {
  ZoneDef zd = test_zone();
  zd.obstacles.push_back({10, 0, 1.5f});
  Zone zone(zd, content(), kDt, 45);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto p = zone.add_player(as_class(at(0, 0, "Archer", 20), "ranger"));
  MobDef target = mob("road_brigand");
  target.level = 1;
  target.aggro_radius = 0;
  target.damage_mult = 0.0f;
  target.run_speed = 0.0f;
  const auto m = zone.spawn_mob(target, {20, 0, 0});
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ranged)) = {"shortbow_t3", 1, 0};
  *zone.find(p)->inv.at(equip_code(EquipSlot::Ammo)) = {"rough_arrows", 5, 0};
  zone.tick(++t, sink);
  zone.set_target(p, m, sink);
  zone.set_auto_attack(p, true, sink, true);
  for (int i = 0; i < 20 * 5; ++i) zone.tick(++t, sink);
  CHECK(shots_at(sink, p, m) == 0);
  CHECK(sink.chat_count(p, "You cannot see your target.") >= 1);
  CHECK(zone.find(p)->inv.at(equip_code(EquipSlot::Ammo))->count == 5);
}

TEST_CASE("a stack of thrown weapons is worn whole, and split into the ranged slot", "[items][inventory][ranged]") {
  Inventory inv;
  std::string why;
  const auto& C = content();
  auto warrior = ctx_for("warrior", 20);
  inv.general[0] = {"throwing_axe_t2", 12, 0};
  REQUIRE(move_item(inv, C, warrior, general_code(0), equip_code(EquipSlot::Ranged), 0, why) == MoveOutcome::Moved);
  CHECK(inv.at(equip_code(EquipSlot::Ranged))->count == 12);
  // More of them merge onto the worn stack; part of a stack splits off into an empty ranged slot.
  inv.general[1] = {"throwing_axe_t2", 5, 0};
  REQUIRE(move_item(inv, C, warrior, general_code(1), equip_code(EquipSlot::Ranged), 0, why) == MoveOutcome::Moved);
  CHECK(inv.at(equip_code(EquipSlot::Ranged))->count == 17);
  REQUIRE(move_item(inv, C, warrior, equip_code(EquipSlot::Ranged), general_code(2), 0, why) == MoveOutcome::Moved);
  REQUIRE(move_item(inv, C, warrior, general_code(2), equip_code(EquipSlot::Ranged), 4, why) == MoveOutcome::Moved);
  CHECK(inv.at(equip_code(EquipSlot::Ranged))->count == 4);
  CHECK(inv.general[2].count == 13);
}

TEST_CASE("ranged_weapon and ranged_hit_range (pure)", "[items][rules][ranged]") {
  const Content& c = content();
  const ClassDef* ranger = c.find_class("ranger");
  REQUIRE(ranger);
  Inventory inv;
  CHECK(ranged_weapon(inv, *ranger, c).item == nullptr);
  *inv.at(equip_code(EquipSlot::Ranged)) = {"shortbow_t3", 1, 0};
  RangedWeapon bare = ranged_weapon(inv, *ranger, c);
  REQUIRE(bare.item);
  CHECK_FALSE(bare.thrown());
  CHECK(bare.ammo == nullptr);
  *inv.at(equip_code(EquipSlot::Ammo)) = {"steelhead_arrows", 3, 0};
  const RangedWeapon w = ranged_weapon(inv, *ranger, c);
  CHECK(w.ammo != nullptr);
  CHECK(w.damage > bare.damage);  // the arrow adds its damage
  CHECK(w.range == bare.item->range);
  CHECK(w.slot == EquipSlot::Ammo);
  *inv.at(equip_code(EquipSlot::Ranged)) = {"throwing_axe_t1", 5, 0};
  const RangedWeapon th = ranged_weapon(inv, *ranger, c);
  CHECK(th.thrown());
  CHECK(th.ammo == th.item);
  CHECK(check_ammo(inv, c, "throwing") == AmmoCheck::Ok);
  CHECK(spend_ammo(inv, EquipSlot::Ranged) == 4);
  const HitRange lo = ranged_hit_range(10.0f, 75, 1);
  const HitRange hi = ranged_hit_range(10.0f, 175, 1);
  CHECK(lo.min >= 1);
  CHECK(lo.max >= lo.min);
  CHECK(hi.max > lo.max);  // dexterity helps
}

TEST_CASE("check_ammo and spend_ammo (pure)", "[items][rules]") {
  const Content& c = content();
  Inventory inv;
  CHECK(check_ammo(inv, c, "archery") == AmmoCheck::NoWeapon);
  inv.equip[static_cast<std::size_t>(EquipSlot::Ranged)] = {"shortbow_t3", 1, 0};
  CHECK(check_ammo(inv, c, "archery") == AmmoCheck::NoAmmo);
  CHECK(check_ammo(inv, c, "throwing") == AmmoCheck::NoWeapon);
  inv.equip[static_cast<std::size_t>(EquipSlot::Ammo)] = {"fletched_arrows", 3, 0};
  CHECK(check_ammo(inv, c, "archery") == AmmoCheck::Ok);
  CHECK(spend_ammo(inv) == 2);
  CHECK(spend_ammo(inv) == 1);
  CHECK(spend_ammo(inv) == 0);
  CHECK(inv.equip[static_cast<std::size_t>(EquipSlot::Ammo)].empty());
  CHECK(spend_ammo(inv) == -1);
  CHECK(check_ammo(inv, c, "archery") == AmmoCheck::NoAmmo);
}

// ---------------------------------------------------------------- zone: death and corpses

TEST_CASE("death puts worn gear and the pack on the corpse; the owner loots it back into place", "[items][zone][death]") {
  Zone zone(test_zone(), content(), kDt, 37);
  RecordingSink sink;
  std::uint32_t t = 0;
  ZonePlayerInit i = at(0, 0, "Fallen", 5);  // below the XP-loss level: no level lost to compare against
  i.items.push_back({equip_code(EquipSlot::Chest), {"plate_t1_chest", 1, 0}});
  i.items.push_back({equip_code(EquipSlot::Primary), {"longsword_t2", 1, 0}});
  i.items.push_back({general_code(0), {"small_sack", 1, 0}});
  i.items.push_back({bag_code(false, 0, 2), {"trail_rations", 7, 0}});
  i.items.push_back({bank_code(0), {"rat_whisker", 3, 0}});
  const auto p = zone.add_player(i);
  const int ac_dressed = zone.find(p)->stats.ac;
  MobDef killer = mob("road_brigand");
  killer.level = 40;
  killer.damage_mult = 30.0f;
  zone.spawn_mob(killer, {0, 0, -2});
  run_until(zone, sink, t, 20 * 60, [&] { return zone.find(p)->dead; });
  REQUIRE(zone.find(p)->dead);
  CHECK(zone.find(p)->inv.equip[static_cast<std::size_t>(EquipSlot::Chest)].empty());
  CHECK(zone.find(p)->stats.ac < ac_dressed);
  CHECK(count_of(*zone.find(p), "rat_whisker") == 3);  // the bank stays
  EntityId corpse = 0;
  zone.for_each_corpse([&](const CorpseEntity& c) {
    if (c.player_corpse) corpse = c.id;
  });
  REQUIRE(corpse != 0);
  zone.respawn(p, sink);
  zone.find(p)->pos = zone.find_corpse(corpse)->pos;
  zone.for_each_mob([&](const MobEntity&) {});
  zone.tick(++t, sink);
  zone.loot_open(p, corpse, sink);
  zone.loot_take(p, corpse, kLootAll, sink);
  CHECK(zone.find(p)->inv.equip[static_cast<std::size_t>(EquipSlot::Chest)].item_id == "plate_t1_chest");
  CHECK(zone.find(p)->inv.equip[static_cast<std::size_t>(EquipSlot::Primary)].item_id == "longsword_t2");
  CHECK(zone.find(p)->inv.general[0].item_id == "small_sack");
  CHECK(zone.find(p)->inv.general_bags[0][2].item_id == "trail_rations");
  CHECK(zone.find(p)->stats.ac == ac_dressed);
}

// ---------------------------------------------------------------- zone: group loot

namespace {
// Two players in one group (Phase 7: loot is shared by groups, not by everyone who hit the mob).
void group_up(Zone& zone, GroupRegistry& reg, EntityId lead, EntityId other) {
  const PlayerEntity* a = zone.find(lead);
  const PlayerEntity* b = zone.find(other);
  REQUIRE(reg.invite(a->char_id, a->name, b->char_id, 1e9).ok());
  REQUIRE(reg.accept(b->char_id, b->name).ok());
  zone.set_groups(&reg);
}
}  // namespace

TEST_CASE("group loot: two contributors split the coin and roll need before greed on gear", "[items][zone][loot]") {
  Content c = content();
  for (auto& t : c.loot_tables)
    if (t.id == "road_brigand_loot") {
      t.coin_min = t.coin_max = 101;
      t.drops.clear();
      t.pools = {LootPool{1, 1.0f, {{"plate_t1_chest", 1.0f, 1, 1}}}};
    }
  Zone zone(test_zone(), c, kDt, 41);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto war = zone.add_player(at(0, 0, "Tank", 10));
  const auto wiz = zone.add_player(as_class(at(1, 0, "Caster", 10), "wizard"));
  GroupRegistry groups;
  group_up(zone, groups, war, wiz);
  MobDef foe = mob("road_brigand");
  foe.level = 6;
  foe.aggro_radius = 0;
  foe.damage_mult = 0.1f;
  const auto m = zone.spawn_mob(foe, {2, 0, 0});
  zone.tick(++t, sink);
  for (EntityId who : {war, wiz}) {
    zone.set_target(who, m, sink);
    zone.set_auto_attack(who, true, sink);
  }
  zone.find(wiz)->pos = {2, 0, 1};
  run_until(zone, sink, t, 20 * 120, [&] { const MobEntity* x = zone.find_mob(m); return !x || !x->alive(); });
  const auto coin_w = zone.find(war)->coin;
  const auto coin_z = zone.find(wiz)->coin;
  CHECK(coin_w + coin_z == 101);
  CHECK(std::max(coin_w, coin_z) - std::min(coin_w, coin_z) <= 1);
  auto roll_w = sink.last<proto::LootRoll>(war);
  auto roll_z = sink.last<proto::LootRoll>(wiz);
  REQUIRE(roll_w);
  REQUIRE(roll_z);
  CHECK(roll_w->can_need);         // plate: the warrior can wear it
  CHECK_FALSE(roll_z->can_need);   // the wizard cannot
  zone.loot_roll_choice(wiz, roll_z->roll_id, RollChoice::Need, sink);  // downgraded to greed
  zone.loot_roll_choice(war, roll_w->roll_id, RollChoice::Need, sink);
  CHECK(count_of(*zone.find(war), "plate_t1_chest") == 1);
  CHECK(count_of(*zone.find(wiz), "plate_t1_chest") == 0);
  CHECK(sink.chat_count(wiz, "Tank wins") == 1);
}

TEST_CASE("group loot: round robin reserves each item for one member until it frees up", "[items][zone][loot]") {
  Content c = content();
  for (auto& t : c.loot_tables)
    if (t.id == "road_brigand_loot") {
      t.drops = {{"rat_whisker", 1.0f, 1, 1}, {"bone_chips", 1.0f, 1, 1}};
      t.pools.clear();
    }
  Zone zone(test_zone(), c, kDt, 43);
  RecordingSink sink;
  std::uint32_t t = 0;
  const auto a = zone.add_player(at(0, 0, "Lead", 10));
  const auto b = zone.add_player(at(1, 0, "Second", 10));
  GroupRegistry groups;
  group_up(zone, groups, a, b);
  REQUIRE(groups.set_loot_rule(zone.find(a)->char_id, LootRule::RoundRobin).ok());  // the leader's choice
  MobDef foe = mob("road_brigand");
  foe.level = 5;
  foe.aggro_radius = 0;
  foe.damage_mult = 0.1f;
  const auto m = zone.spawn_mob(foe, {2, 0, 0});
  zone.tick(++t, sink);
  // The lead does most of the damage.
  zone.set_target(a, m, sink);
  zone.set_auto_attack(a, true, sink);
  zone.set_target(b, m, sink);
  zone.set_auto_attack(b, true, sink);
  run_until(zone, sink, t, 20 * 120, [&] { const MobEntity* x = zone.find_mob(m); return !x || !x->alive(); });
  EntityId corpse = 0;
  zone.for_each_corpse([&](const CorpseEntity& cc) { corpse = cc.id; });
  REQUIRE(corpse != 0);
  zone.loot_open(a, corpse, sink);
  zone.loot_take(a, corpse, kLootAll, sink);
  zone.loot_close(a, corpse, sink);
  // One stack each: the lead could only take its own.
  CHECK(count_of(*zone.find(a), "rat_whisker") + count_of(*zone.find(a), "bone_chips") == 1);
  zone.loot_open(b, corpse, sink);
  zone.loot_take(b, corpse, kLootAll, sink);
  CHECK(count_of(*zone.find(b), "rat_whisker") + count_of(*zone.find(b), "bone_chips") == 1);
}

// ---------------------------------------------------------------- zone: vendors and bank

TEST_CASE("Phase 50: a mount at the rail says what it is, and shows its keeper's goods", "[items][zone][vendor][mount]") {
  const Content& c = content();
  for (const char* city : {"emberhold", "thornwood", "cragmouth"}) {
    INFO(city);
    const ZoneDef* hub = c.find_zone(city);
    REQUIRE(hub);
    Zone zone(*hub, c, kDt, 50);
    RecordingSink sink;
    std::uint32_t t = 0;
    std::vector<EntityId> mounts;
    EntityId keeper = 0;
    zone.for_each_npc([&](const NpcEntity& n) {
      if (n.def->role == "mount") mounts.push_back(n.id);
      if (n.def->id == std::string(city) + "_stablemaster_corran") keeper = n.id;
    });
    REQUIRE(keeper != 0);
    CHECK(mounts.size() == zone.find_npc(keeper)->def->stock.size());  // each one it sells stands there
    // From the road, in front of each: the keeper is near enough too.
    for (EntityId id : mounts) {
      const NpcEntity& n = *zone.find_npc(id);
      const EntityId p = zone.add_player(at(n.pos.x - std::sin(n.yaw) * 2.5f, n.pos.z - std::cos(n.yaw) * 2.5f, "Buyer", 20));
      zone.tick(++t, sink);
      const auto spawns = sink.all<proto::EntitySpawn>(p);
      const auto seen = std::find_if(spawns.begin(), spawns.end(), [&](const proto::EntitySpawn& s) { return s.entity_id == id; });
      REQUIRE(seen != spawns.end());
      CHECK(seen->class_id == "mount");
      CHECK(seen->race == n.def->model);
      zone.npc_talk(p, id, sink);
      const ItemDef& it = item(n.def->offers.c_str());
      const auto price = vendor_buy_price(it.value, zone.find(p)->stats.stats.cha, c.rules.economy);
      CHECK(sink.chat_count(p, (n.def->name + ": +").c_str()) == 1);
      CHECK(sink.chat_count(p, ("level " + std::to_string(it.req_level) + " and up. " + zone.find_npc(keeper)->def->name + " asks " + format_coin(price)).c_str()) == 1);
      const auto w = sink.last<proto::VendorWindow>(p);
      REQUIRE(w);
      CHECK(w->npc_id == keeper);
      CHECK(std::any_of(w->entries.begin(), w->entries.end(), [&](const proto::VendorEntry& e) { return e.item_id == it.id && e.price == price; }));
      // It is no merchant, trainer or banker itself, and gives nothing away to one too far off.
      zone.vendor_open(p, id, sink);
      CHECK(sink.chat_count(p, "not a merchant") == 1);
      zone.remove_player(p, sink);
    }
    const NpcEntity& first = *zone.find_npc(mounts.front());
    const EntityId far = zone.add_player(at(first.pos.x - std::sin(first.yaw) * 20.0f, first.pos.z - std::cos(first.yaw) * 20.0f, "Passer", 20));
    zone.tick(++t, sink);
    zone.npc_talk(far, first.id, sink);
    CHECK(sink.chat_count(far, "too far away to look") == 1);
    CHECK_FALSE(sink.last<proto::VendorWindow>(far));
  }
}

TEST_CASE("Phase 50: broken mounts at the rail are refused", "[content][mount]") {
  const auto problems = [](const std::function<void(NpcDef&, Content&)>& spoil) {
    Content c = content();
    const auto it = std::find_if(c.npcs.begin(), c.npcs.end(), [](const NpcDef& n) { return n.id == "emberhold_bristleback"; });
    REQUIRE(it != c.npcs.end());
    spoil(*it, c);
    std::string all;
    for (const auto& e : validate_content(c)) all += e + "\n";
    return all;
  };
  const auto has = [](const std::string& all, const char* what) { return all.find(what) != std::string::npos; };
  CHECK(problems([](NpcDef&, Content&) {}).empty());
  CHECK(has(problems([](NpcDef& n, Content&) { n.offers = "cloth_cap"; }), "which is not a mount's item"));
  CHECK(has(problems([](NpcDef& n, Content&) { n.model = "pf_wolf"; }), "must have the model of the mount"));
  CHECK(has(problems([](NpcDef& n, Content&) { n.keeper = "nobody"; }), "must be a vendor who stands in its zone"));
  CHECK(has(problems([](NpcDef& n, Content&) { n.keeper = "thornwood_stablemaster_corran"; }), "must be a vendor who stands in its zone"));
  CHECK(has(problems([](NpcDef& n, Content&) { n.keeper = "emberhold_provisioner_brannigan"; }), "does not sell"));
  CHECK(has(problems([](NpcDef& n, Content&) { n.sells = {"rat_whisker"}; }), "a mount teaches, sells"));
  CHECK(has(problems([](NpcDef& n, Content&) { n.role = "banker"; }), "only a mount for sale names"));
}

TEST_CASE("vendors: buy at the markup, sell for less, limited stock restocks, sold items can be bought back", "[items][zone][vendor]") {
  Zone zone(flats(), content(), kDt, 51);
  RecordingSink sink;
  std::uint32_t t = 0;
  ZonePlayerInit i = at(0, 0, "Shopper", 30);
  i.coin = 2000000;
  i.items.push_back({general_code(0), {"rat_whisker", 10, 0}});
  const auto p = zone.add_player(i);
  const EntityId varra = [&] {
    EntityId id = 0;
    zone.for_each_npc([&](const NpcEntity& n) {
      if (n.def->id == "armorer_varra") id = n.id;
    });
    return id;
  }();
  REQUIRE(varra != 0);
  zone.vendor_open(p, varra, sink);
  CHECK(sink.chat_count(p, "too far") + sink.chat_count(p, "not a merchant") == 1);
  walk_to(zone, sink, t, p, varra);
  zone.vendor_open(p, varra, sink);
  auto w = sink.last<proto::VendorWindow>(p);
  REQUIRE(w);
  REQUIRE_FALSE(w->entries.empty());
  const auto line = std::find_if(w->entries.begin(), w->entries.end(), [](const proto::VendorEntry& e) { return e.item_id == "plate_t5_chest"; });
  REQUIRE(line != w->entries.end());
  CHECK(line->stock == 2);
  const int cha = zone.find(p)->stats.stats.cha;
  CHECK(line->price == vendor_buy_price(item("plate_t5_chest").value, cha, content().rules.economy));
  const auto coin0 = zone.find(p)->coin;
  zone.vendor_buy(p, varra, "plate_t5_chest", 1, false, sink);
  zone.vendor_buy(p, varra, "plate_t5_chest", 1, false, sink);
  zone.vendor_buy(p, varra, "plate_t5_chest", 1, false, sink);
  CHECK(count_of(*zone.find(p), "plate_t5_chest") == 2);
  CHECK(sink.chat_count(p, "sold out") == 1);
  CHECK(zone.find(p)->coin == coin0 - 2 * line->price);
  // Restock: one every ten minutes.
  run(zone, sink, t, static_cast<int>(601.0f / kDt));
  zone.vendor_open(p, varra, sink);
  w = sink.last<proto::VendorWindow>(p);
  const auto again = std::find_if(w->entries.begin(), w->entries.end(), [](const proto::VendorEntry& e) { return e.item_id == "plate_t5_chest" && !e.buyback; });
  CHECK(again->stock == 1);
  // Sell whiskers, then buy one back at the vendor's price.
  const auto coin1 = zone.find(p)->coin;
  zone.vendor_sell(p, varra, general_code(0), 4, sink);
  CHECK(count_of(*zone.find(p), "rat_whisker") == 6);
  CHECK(zone.find(p)->coin == coin1 + 4 * vendor_sell_price(item("rat_whisker").value, cha, content().rules.economy));
  w = sink.last<proto::VendorWindow>(p);
  CHECK(std::any_of(w->entries.begin(), w->entries.end(), [](const proto::VendorEntry& e) { return e.item_id == "rat_whisker" && e.buyback && e.stock == 4; }));
  zone.vendor_buy(p, varra, "rat_whisker", 1, true, sink);
  CHECK(count_of(*zone.find(p), "rat_whisker") == 7);
  // Worn items cannot be sold straight off the body.
  zone.move_item(p, slot_of(*zone.find(p), "plate_t5_chest"), equip_code(EquipSlot::Chest), 0, sink);
  zone.vendor_sell(p, varra, equip_code(EquipSlot::Chest), 0, sink);
  CHECK(zone.find(p)->inv.equip[static_cast<std::size_t>(EquipSlot::Chest)].item_id == "plate_t5_chest");
}

TEST_CASE("the bank: only at a banker, holds items and coin, and closes when you walk away", "[items][zone][bank]") {
  Zone zone(flats(), content(), kDt, 53);
  RecordingSink sink;
  std::uint32_t t = 0;
  ZonePlayerInit i = at(0, 0, "Saver", 10);
  i.coin = 500;
  i.items.push_back({general_code(0), {"longsword_t2", 1, 0}});
  const auto p = zone.add_player(i);
  const EntityId banker = npc_with_role(zone, "banker");
  REQUIRE(banker != 0);
  zone.tick(++t, sink);
  zone.move_item(p, general_code(0), bank_code(0), 0, sink);
  CHECK(zone.find(p)->inv.bank[0].empty());
  CHECK(sink.chat_count(p, "banker") >= 1);
  walk_to(zone, sink, t, p, banker);
  zone.bank_open(p, banker, sink);
  REQUIRE(sink.last<proto::BankWindow>(p));
  CHECK(sink.last<proto::BankWindow>(p)->slots == 16);
  zone.move_item(p, general_code(0), bank_code(0), 0, sink);
  CHECK(zone.find(p)->inv.bank[0].item_id == "longsword_t2");
  zone.bank_coin(p, true, 300, sink);
  CHECK(zone.find(p)->coin == 200);
  CHECK(zone.find(p)->bank_coin == 300);
  zone.bank_coin(p, false, 1000, sink);  // clamps to what is there
  CHECK(zone.find(p)->coin == 500);
  zone.bank_coin(p, true, 100, sink);
  zone.find(p)->pos = {0, 0, 0};
  run(zone, sink, t, 20);
  CHECK(sink.last<proto::BankWindow>(p)->npc_id == 0);
  zone.move_item(p, bank_code(0), general_code(1), 0, sink);
  CHECK(zone.find(p)->inv.bank[0].item_id == "longsword_t2");
}

// ---------------------------------------------------------------- auction house (pure)

TEST_CASE("the auction board: search filters and sorts, expiry, and collection", "[items][auction]") {
  AuctionHouse ah;
  auto add = [&](std::int64_t id, std::int64_t seller, const char* item_id, std::uint64_t price, std::int64_t expires) {
    AuctionListing l;
    l.id = id;
    l.seller_char = seller;
    l.seller_name = "S" + std::to_string(seller);
    l.item_id = item_id;
    l.price = price;
    l.expires_at = expires;
    ah.add(l);
  };
  add(1, 10, "longsword_t2", 500, 100);
  add(2, 10, "longsword_t3", 300, 100);
  add(3, 11, "plate_t1_chest", 50, 100);
  add(4, 11, "trail_rations", 5, 50);
  AuctionQuery q;
  q.text = "LONGSWORD";
  auto page = ah.search(q, content(), 20);
  REQUIRE(page.total == 2);
  CHECK(page.rows[0]->id == 2);  // cheapest first
  q = {};
  q.kind = "armor";
  CHECK(ah.search(q, content(), 20).total == 1);
  q = {};
  q.min_level = 5;
  CHECK(ah.search(q, content(), 20).total == 2);  // longswords t2 (5) and t3 (10)
  q = {};
  q.page = 1;
  CHECK(ah.search(q, content(), 3).rows.size() == 1);
  CHECK(ah.count_for(10) == 2);
  const auto expired = ah.expire(60);
  REQUIRE(expired.size() == 1);
  CHECK(expired[0]->id == 4);
  q = {};
  CHECK(ah.search(q, content(), 20).total == 3);  // expired listings leave the board
  ah.find(1)->state = ListingState::Sold;
  CHECK(ah.collectable(10).size() == 1);
  CHECK(ah.collectable(11).size() == 1);
  q = {};
  q.mine = 10;
  CHECK(ah.search(q, content(), 20).total == 2);  // your own, any state
}


TEST_CASE("mounts: a call to ride, faster, and off in a fight, on sitting, on a click and in a dungeon", "[items][zone][mounts]") {
  Zone zone(test_zone(), content(), kDt, 31);
  RecordingSink sink;
  std::uint32_t t = 0;
  ZonePlayerInit i = at(0, 0, "Rider", 30);
  i.items.push_back({general_code(0), {"duskrunner_harness", 1, 0}});
  const auto p = zone.add_player(i);
  const auto w = zone.add_player(at(5, 0, "Watcher", 30));
  zone.tick(++t, sink);
  const float on_foot = content().rules.movement.run_speed;
  const auto ride = [&] {
    zone.use_item(p, general_code(0), 0, sink);
    REQUIRE(zone.find(p)->cast.casting());
    run_until(zone, sink, t, 200, [&] { return !zone.find(p)->cast.casting(); });
    zone.tick(++t, sink);
  };
  ride();
  REQUIRE(mount_of(zone.find(p)->buffs) != nullptr);
  CHECK(*mount_of(zone.find(p)->buffs) == "pf_wolf");
  CHECK(count_of(*zone.find(p), "duskrunner_harness") == 1);  // kept: a mount is not used up
  REQUIRE(sink.last<proto::PlayerStats>(p));
  CHECK(sink.last<proto::PlayerStats>(p)->run_speed == Approx(on_foot * 1.45f));
  // Watchers redraw the rider on the mount.
  const auto spawns = sink.all<proto::EntitySpawn>(w);
  CHECK(std::any_of(spawns.begin(), spawns.end(), [&](const proto::EntitySpawn& s) { return s.entity_id == p && s.mount == "pf_wolf"; }));

  // A second click gets off at once, and watchers redraw the rider on foot.
  sink.clear();
  zone.use_item(p, general_code(0), 0, sink);
  CHECK(mount_of(zone.find(p)->buffs) == nullptr);
  CHECK_FALSE(zone.find(p)->cast.casting());
  CHECK(sink.chat_count(p, "You dismount.") == 1);
  zone.tick(++t, sink);
  const auto after = sink.all<proto::EntitySpawn>(w);
  CHECK(std::any_of(after.begin(), after.end(), [&](const proto::EntitySpawn& s) { return s.entity_id == p && s.mount.empty(); }));
  CHECK(std::all_of(after.begin(), after.end(), [&](const proto::EntitySpawn& s) { return s.entity_id != p || s.mount.empty(); }));

  // Sitting down gets off at once: standing again before the next tick keeps nothing.
  ride();
  zone.set_sitting(p, true, sink);
  zone.set_sitting(p, false, sink);
  zone.tick(++t, sink);
  CHECK(mount_of(zone.find(p)->buffs) == nullptr);


  // A fight that starts during the call stops it (nothing is ridden).
  zone.use_item(p, general_code(0), 0, sink);
  REQUIRE(zone.find(p)->cast.casting());
  zone.mark_in_combat(p);
  run_until(zone, sink, t, 200, [&] { return !zone.find(p)->cast.casting(); });
  CHECK(mount_of(zone.find(p)->buffs) == nullptr);
  const auto ends = sink.all<proto::CastEnd>(p);
  CHECK(std::any_of(ends.begin(), ends.end(), [](const proto::CastEnd& e) { return e.message.find("cannot mount while in combat") != std::string::npos; }));
  run(zone, sink, t, static_cast<int>(content().rules.combat.in_combat_seconds * 20.0f) + 5);  // the fight wears off

  // So does a fight, and nobody mounts in one.
  ride();
  zone.mark_in_combat(p);
  zone.tick(++t, sink);
  CHECK(mount_of(zone.find(p)->buffs) == nullptr);
  sink.clear();
  zone.use_item(p, general_code(0), 0, sink);
  CHECK_FALSE(zone.find(p)->cast.casting());
  REQUIRE(sink.last<proto::AbilityResult>(p));
  CHECK(sink.last<proto::AbilityResult>(p)->message.find("cannot mount while in combat") != std::string::npos);

  // A rider killed in one blow is redrawn without the mount.
  run(zone, sink, t, static_cast<int>(content().rules.combat.in_combat_seconds * 20.0f) + 5);
  ride();
  REQUIRE(mount_of(zone.find(p)->buffs) != nullptr);
  MobDef brute = mob("road_brigand");
  brute.level = 60;
  brute.damage_mult = 500.0f;
  const Vec3 at_p = zone.find(p)->pos;
  zone.spawn_mob(brute, {at_p.x, 0, at_p.z - 2});
  sink.clear();
  run_until(zone, sink, t, 20 * 30, [&] { return zone.find(p)->dead; });
  REQUIRE(zone.find(p)->dead);
  const auto fallen = sink.all<proto::EntitySpawn>(w);
  CHECK(std::any_of(fallen.begin(), fallen.end(), [&](const proto::EntitySpawn& s) { return s.entity_id == p && s.mount.empty(); }));
}

TEST_CASE("mounts: never in a dungeon, and a rider who arrives in one comes in on foot", "[items][zone][mounts]") {
  const ZoneDef& dz = *content().find_zone("rattlebone_warren");
  Zone zone(dz, content(), kDt, 32);
  RecordingSink sink;
  std::uint32_t t = 0;
  ZonePlayerInit i = at(dz.safe_spawn.x, dz.safe_spawn.z, "Delver", 30);
  i.items.push_back({general_code(0), {"bristleback_saddle", 1, 0}});
  i.buffs.push_back({"fx_bristleback_saddle", 30, "Delver", 600.0f, 0.0f});  // saved while riding outside
  const auto p = zone.add_player(i);
  CHECK(mount_of(zone.find(p)->buffs) == nullptr);  // not even for the first tick
  CHECK(zone.find(p)->save_dirty);  // saved soon without it
  CHECK(move_speed_multiplier(zone.find(p)->buffs) == Catch::Approx(1.0f));
  zone.tick(++t, sink);
  CHECK(mount_of(zone.find(p)->buffs) == nullptr);
  zone.use_item(p, general_code(0), 0, sink);
  CHECK_FALSE(zone.find(p)->cast.casting());
  REQUIRE(sink.last<proto::AbilityResult>(p));
  CHECK(sink.last<proto::AbilityResult>(p)->message.find("outdoors") != std::string::npos);
}
