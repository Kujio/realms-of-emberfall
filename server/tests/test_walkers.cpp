// Phase 46: townsfolk who are somebody: a hawker whose tray changes every day, and a porter who gives quests, both
// walking their townsperson's rounds; and quest steps at a city's merchant, banker and soulbinder.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <set>

#include "zone_support.hpp"

using namespace zt;
using nlohmann::json;

namespace {

const ZoneDef& emberhold() { return *content().find_zone("emberhold"); }

// The living townsperson of this mob id (0 = indoors).
EntityId about(const Zone& zone, const char* mob) {
  EntityId id = 0;
  zone.for_each_mob([&](const MobEntity& m) {
    if (m.alive() && m.def->id == mob) id = m.id;
  });
  return id;
}

EntityId standing(const Zone& zone, const std::string& npc) {
  EntityId id = 0;
  zone.for_each_npc([&](const NpcEntity& n) {
    if (n.def->id == npc) id = n.id;
  });
  return id;
}

struct Town {
  RecordingSink sink;
  Zone zone{emberhold(), content(), kDt, 46};
  std::uint32_t t = 0;
  EntityId p = 0;

  explicit Town(std::uint64_t coin = 0) {
    zone.set_night(false);
    zone.set_day(7);
    ZonePlayerInit i = at(0, 15, "Caller", 5);
    i.coin = coin;
    p = zone.add_player(i);
    tick();
  }
  void tick(int n = 1) {
    while (n-- > 0) zone.tick(++t, sink);
  }
  void stand_by(const Vec3& at) {
    PlayerEntity& me = *zone.find(p);
    me.pos = {at.x + 2.0f, at.y, at.z};
    me.hp = me.stats.max_hp;
    tick(2);
  }
  // Beside the townsperson, wherever it has got to.
  EntityId catch_up(const char* mob) {
    const EntityId id = about(zone, mob);
    REQUIRE(id != 0);
    stand_by(zone.find_mob(id)->pos);
    return id;
  }
  std::vector<proto::VendorEntry> wares() const {
    const auto w = sink.last<proto::VendorWindow>(p);
    REQUIRE(w);
    return w->entries;
  }
};

std::set<std::string> ids(const std::vector<proto::VendorEntry>& entries) {
  std::set<std::string> out;
  for (const auto& e : entries)
    if (!e.buyback) out.insert(e.item_id);
  return out;
}

std::string error_of(const ContentDocs& d) {
  try {
    (void)parse_content(d);
  } catch (const std::exception& e) {
    return e.what();
  }
  return {};
}

json& row(json& list, const std::string& id) {
  for (auto& j : list)
    if (j["id"] == id) return j;
  throw std::runtime_error("no row " + id);
}

}  // namespace

TEST_CASE("Phase 46: a tray is the same all day, new the next, and every ware comes round in turn", "[items][tray]") {
  CHECK(tray_picks(0, 4, "h", 1).empty());
  CHECK(tray_picks(12, 0, "h", 1).empty());
  CHECK(tray_picks(3, 8, "h", 1) == std::vector<std::size_t>{0, 1, 2});  // fewer wares than lines: all of them
  for (std::int64_t round = 0; round < 50; ++round) {
    std::set<std::size_t> seen;
    for (std::int64_t day = round * 3; day < round * 3 + 3; ++day) {
      const auto picks = tray_picks(12, 4, "emberhold_peddler", day);
      CHECK(picks == tray_picks(12, 4, "emberhold_peddler", day));
      REQUIRE(picks.size() == 4);
      CHECK(std::is_sorted(picks.begin(), picks.end()));
      for (const std::size_t i : picks) {
        CHECK(i < 12);
        CHECK(seen.insert(i).second);  // nothing twice in a round
      }
    }
    CHECK(seen.size() == 12);
  }
  // Uneven: the last day is filled up, still with four different wares, and all have been out.
  for (std::int64_t round = 0; round < 20; ++round) {
    std::set<std::size_t> seen;
    for (std::int64_t day = round * 3; day < round * 3 + 3; ++day) {
      const auto picks = tray_picks(10, 4, "x", day);
      CHECK(std::set<std::size_t>(picks.begin(), picks.end()).size() == 4);
      seen.insert(picks.begin(), picks.end());
    }
    CHECK(seen.size() == 10);
  }
  // Two hawkers with as many wares do not go round together; rounds differ; a day before the first is the first.
  int same = 0;
  int repeat = 0;
  for (std::int64_t day = 0; day < 60; ++day) {
    same += tray_picks(12, 4, "a", day) == tray_picks(12, 4, "b", day) ? 1 : 0;
    repeat += tray_picks(12, 4, "a", day) == tray_picks(12, 4, "a", day + 3) ? 1 : 0;
  }
  CHECK(same < 10);
  CHECK(repeat < 10);
  CHECK(tray_picks(12, 4, "a", -5) == tray_picks(12, 4, "a", 0));
}

TEST_CASE("Phase 46: a hawker on its rounds shows its tray, stands for a customer, and sells", "[zone][town][vendor]") {
  Town town(5000000);
  const NpcDef& def = *content().find_npc("emberhold_peddler");
  const EntityId h = town.catch_up("emberhold_hawker");
  CHECK(standing(town.zone, "emberhold_peddler") == 0);  // not also at a fixed place
  // Its role goes with it, as an NPC's does; a townsperson who is nobody has none.
  for (const auto& s : town.sink.all<proto::EntitySpawn>(town.p)) {
    if (s.entity_id == h) CHECK(s.class_id == "vendor");
    if (s.name == "an Emberhold townsman") CHECK(s.class_id.empty());
  }
  // Talk (what a client sends for any townsperson) opens the tray: today's goods and nothing else.
  town.zone.npc_talk(town.p, h, town.sink);
  auto w = town.sink.last<proto::VendorWindow>(town.p);
  REQUIRE(w);
  CHECK(w->npc_id == h);
  CHECK(w->name == def.name);
  std::set<std::string> today;
  for (const std::size_t i : tray_picks(def.wares.size(), def.tray_lines, def.id, 7)) today.insert(def.wares[i].item);
  CHECK(ids(w->entries) == today);
  // It turned to the customer and stands, past the moment a hail is worth, then goes on its way.
  const MobEntity* m = town.zone.find_mob(h);
  const Vec3 before = m->pos;
  const Vec3 me = town.zone.find(town.p)->pos;
  CHECK(std::fabs(wrap_angle(m->yaw - std::atan2(-(me.x - before.x), -(me.z - before.z)))) < 0.01f);
  town.tick(20 * 40);
  CHECK(horizontal_distance(town.zone.find_mob(h)->pos, before) < 0.01f);
  // Buying keeps it standing longer; a line sold out is sold out.
  const proto::VendorEntry line = town.wares().front();
  for (int i = 0; i < line.stock + 1; ++i) town.zone.vendor_buy(town.p, h, line.item_id, 1, false, town.sink);
  CHECK(town.sink.chat_count(town.p, "You buy") == line.stock);
  CHECK(town.sink.chat_count(town.p, "sold out") == 1);
  town.tick(20 * 40);
  CHECK(horizontal_distance(town.zone.find_mob(h)->pos, before) < 0.01f);
  CHECK(town.zone.find(town.p)->vendor == h);
  town.tick(20 * 40);
  CHECK(horizontal_distance(town.zone.find_mob(h)->pos, before) > 1.0f);
  // Left behind, its window closes; and it deals with nobody from afar.
  town.zone.find(town.p)->pos = {0.0f, 0.0f, 100.0f};
  town.tick(3);
  CHECK(town.zone.find(town.p)->vendor == 0);
  town.sink.clear();
  town.zone.vendor_buy(town.p, h, line.item_id, 1, false, town.sink);
  CHECK(town.sink.chat_count(town.p, "too far away") == 1);
}

TEST_CASE("Phase 49: the day's goods lie on the tray for all to see, and what is sold out is gone from it", "[zone][town][vendor][tray]") {
  Town town(5000000);
  const NpcDef& def = *content().find_npc("emberhold_peddler");
  EntityId h = town.catch_up("emberhold_hawker");
  auto shown = [&](std::int64_t day) {
    std::vector<std::string> out;
    for (const std::size_t i : tray_picks(def.wares.size(), def.tray_lines, def.id, day)) out.push_back(def.wares[i].shows);
    return out;
  };
  auto told = [&] {  // what the last word about the hawker said lies on the tray (and that it still has the tray)
    const auto all = town.sink.all<proto::EntityEquipment>(town.p);
    const auto it = std::find_if(all.rbegin(), all.rend(), [&](const auto& e) { return e.entity_id == h; });
    if (it == all.rend()) return std::vector<std::string>{"untold"};
    CHECK(it->carry == "carry_tray");
    return it->wares;
  };
  // It comes into view with the goods on the tray, a place for each; nobody else has any.
  bool seen = false;
  for (const auto& s : town.sink.all<proto::EntitySpawn>(town.p)) {
    if (s.entity_id != h) {
      CHECK(s.wares.empty());
      continue;
    }
    seen = true;
    CHECK(s.wares == shown(7));
  }
  CHECK(seen);
  town.sink.clear();
  town.tick(20 * 5);
  CHECK(told() == std::vector<std::string>{"untold"});  // (nothing changed: nothing said)
  // Bought down to the last one, its place is bare; one bought of many changes nothing.
  town.zone.npc_talk(town.p, h, town.sink);
  const proto::VendorEntry line = town.wares().front();
  auto after = shown(7);
  for (const auto& w : def.wares)
    if (w.item == line.item_id) std::replace(after.begin(), after.end(), w.shows, std::string{});
  for (int i = 0; i < line.stock; ++i) {
    CHECK(told() == std::vector<std::string>{"untold"});
    town.zone.vendor_buy(town.p, h, line.item_id, 1, false, town.sink);
    town.tick(1);
  }
  CHECK(told() == after);
  // Someone who comes by now sees it so too.
  const Vec3 here = town.zone.find(town.p)->pos;
  town.zone.find(town.p)->pos = {0.0f, 0.0f, here.z > 0.0f ? -115.0f : 115.0f};
  town.tick(20);
  town.sink.clear();
  town.zone.find(town.p)->pos = town.zone.find_mob(h)->pos;
  town.tick(5);
  std::vector<std::string> met{"unseen"};
  for (const auto& s : town.sink.all<proto::EntitySpawn>(town.p))
    if (s.entity_id == h) met = s.wares;
  CHECK(met == after);
  // Restocked, it is back.
  town.sink.clear();
  town.tick(20 * 3601);
  CHECK(told() == shown(7));
  // A new day while it is out: new goods.
  town.sink.clear();
  town.zone.set_day(8);
  town.tick(1);
  CHECK(shown(8) != shown(7));
  CHECK(told() == shown(8));
}

TEST_CASE("Phase 46: a new day puts new goods on the tray, and what it bought stays to be bought back", "[zone][town][vendor]") {
  Town town(5000000);
  const NpcDef& def = *content().find_npc("emberhold_peddler");
  EntityId h = town.catch_up("emberhold_hawker");
  REQUIRE(town.zone.give(town.p, "rat_whisker", 5, town.sink));
  SlotCode slot = 0;
  town.zone.find(town.p)->inv.for_each([&](SlotCode code, const ItemStackState& s) {
    if (s.item_id == "rat_whisker") slot = code;
  });
  town.zone.vendor_open(town.p, h, town.sink);
  const auto first = ids(town.wares());
  town.zone.vendor_sell(town.p, h, slot, 5, town.sink);
  // Night: it goes home, and is gone.
  town.zone.set_night(true);
  town.tick(20 * 300);
  REQUIRE(about(town.zone, "emberhold_hawker") == 0);
  town.sink.clear();
  town.zone.npc_talk(town.p, h, town.sink);
  CHECK(town.sink.all<proto::VendorWindow>(town.p).empty());
  // Morning: a new entity, the same hawker.
  town.zone.set_day(8);
  town.zone.set_night(false);
  town.tick(20 * 40);
  h = town.catch_up("emberhold_hawker");
  town.zone.npc_talk(town.p, h, town.sink);
  const auto second = ids(town.wares());
  CHECK(second.size() == static_cast<std::size_t>(def.tray_lines));
  CHECK(second != first);
  const auto wares = town.wares();
  CHECK(std::any_of(wares.begin(), wares.end(), [](const proto::VendorEntry& e) { return e.buyback && e.item_id == "rat_whisker" && e.stock == 5; }));
  // Yesterday's goods are not for sale today.
  for (const auto& id : first) {
    if (second.contains(id)) continue;
    town.sink.clear();
    town.zone.vendor_buy(town.p, h, id, 1, false, town.sink);
    CHECK(town.sink.chat_count(town.p, "does not sell that") == 1);
  }
}

TEST_CASE("Phase 46: a hawker going home, frightened, stunned or hostile does not deal", "[zone][town][vendor]") {
  Town town(5000000);
  const EntityId h = town.catch_up("emberhold_hawker");
  const std::string ware = [&] {
    town.zone.vendor_open(town.p, h, town.sink);
    return town.wares().front().item_id;
  }();
  auto refused = [&](const char* why) {
    INFO(why);
    town.sink.clear();
    town.zone.npc_talk(town.p, h, town.sink);
    town.zone.vendor_open(town.p, h, town.sink);
    town.zone.vendor_buy(town.p, h, ware, 1, false, town.sink);
    CHECK(town.sink.all<proto::VendorWindow>(town.p).empty());
    CHECK(town.sink.chat_count(town.p, why) == 3);
    CHECK(town.sink.chat_count(town.p, "You buy") == 0);
  };
  MobEntity& m = *town.zone.find_mob(h);
  m.stunned_until = town.t + 100;
  refused("does not answer");
  m.stunned_until = 0;
  m.frightened = true;
  refused("has no time to talk now");
  m.frightened = false;
  town.zone.set_night(true);
  refused("is on the way home. Come back by day.");
  town.zone.set_night(false);
  town.zone.find(town.p)->factions.set("emberhold_watch", -1500);
  refused("glares at you");
  town.zone.find(town.p)->factions.set("emberhold_watch", 0);
  town.sink.clear();
  town.zone.npc_talk(town.p, h, town.sink);
  CHECK(town.sink.all<proto::VendorWindow>(town.p).size() == 1);
  // Dead, or no such entity: nothing happens.
  town.zone.npc_talk(town.p, 999999, town.sink);
  town.zone.npc_choose(town.p, h, "offer:emberhold_rounds", town.sink);  // a hawker gives no quests
  CHECK(town.sink.all<proto::NpcDialog>(town.p).empty());
}

TEST_CASE("Phase 46: a hawker cries what is on its tray; nobody else does", "[zone][town]") {
  Town town;
  const NpcDef& def = *content().find_npc("emberhold_peddler");
  std::set<std::string> today;
  for (const std::size_t i : tray_picks(def.wares.size(), def.tray_lines, def.id, 7)) today.insert(content().find_item(def.wares[i].item)->name);
  const BarkSet& b = content().social.barks[static_cast<std::size_t>(content().social.find_barks("emberhold_traders"))];
  std::set<std::string> cries;
  for (const auto& line : b.hawk)
    for (const auto& name : today) {
      std::string s = line;
      s.replace(s.find("{ware}"), 6, name);
      cries.insert(s);
    }
  int cried = 0;
  int other = 0;
  for (int i = 0; i < 60 * 40; ++i) {
    if (i % 5 == 0) {
      const MobEntity* m = town.zone.find_mob(about(town.zone, i % 600 < 300 ? "emberhold_hawker" : "emberhold_merchant"));
      REQUIRE(m);
      town.stand_by(m->pos);
    }
    town.tick(20);
    for (const auto& c : town.sink.all<proto::ChatMessage>(town.p)) {
      if (c.channel != kChatSay) continue;
      CHECK(c.text.find('{') == std::string::npos);
      if (cries.contains(c.text)) {
        CHECK(c.from_name == def.name);
        ++cried;
      } else if (c.from_name == def.name) {
        ++other;
      }
    }
    town.sink.clear();
  }
  CHECK(cried > 0);
  CHECK(other > 0);  // and its trade's other lines as before
}

TEST_CASE("Phase 46: a hawker with nothing but cries still cries, until it is sold out", "[zone][town]") {
  ContentDocs docs = read_content_docs(EF_CONTENT_DIR);
  for (auto& b : docs.social["town"]["barks"])
    if (b["id"] == "emberhold_traders") b = {{"id", "emberhold_traders"}, {"every", {10, 11}}, {"hawk", {"Buy {ware}!"}}, {"buy", b["buy"]}, {"sell", b["sell"]},
               {"greet", b["greet"]}, {"gossip", b["gossip"]}, {"answer", b["answer"]}, {"part", b["part"]},
               {"news", b["news"]}};  // (Phase 51: its merchant buys, its hawker sells; 52: talks; 53: tells news)
  const Content c = parse_content(docs);
  Zone zone(*c.find_zone("emberhold"), c, kDt, 46);
  RecordingSink sink;
  std::uint32_t t = 0;
  zone.set_night(false);
  zone.set_day(7);
  const EntityId p = zone.add_player(at(0, 15, "Caller", 5));
  zone.tick(++t, sink);
  const EntityId h = about(zone, "emberhold_hawker");
  REQUIRE(h != 0);
  auto cries = [&](int seconds) {
    int n = 0;
    for (int i = 0; i < seconds; ++i) {
      zone.find(p)->pos = zone.find_mob(h)->pos;
      for (int k = 0; k < 20; ++k) zone.tick(++t, sink);
      for (const auto& m : sink.all<proto::ChatMessage>(p)) n += m.from_name == "Jory Pepperday" && m.text.starts_with("Buy ") ? 1 : 0;
      sink.clear();
    }
    return n;
  };
  CHECK(cries(120) > 3);
  zone.find(p)->coin = 100000000;
  zone.find(p)->pos = zone.find_mob(h)->pos;
  zone.tick(++t, sink);
  zone.vendor_open(p, h, sink);
  const auto w = sink.last<proto::VendorWindow>(p);
  REQUIRE(w);
  for (const auto& e : w->entries)
    for (int i = 0; i < e.stock; ++i) zone.vendor_buy(p, h, e.item_id, 1, false, sink);
  zone.vendor_open(p, h, sink);
  const auto sold_out = sink.last<proto::VendorWindow>(p);
  REQUIRE(sold_out);
  for (const auto& e : sold_out->entries) REQUIRE(e.stock == 0);
  sink.clear();
  CHECK(cries(120) == 0);
}

TEST_CASE("Phase 46: a porter's errand, from the street round the city's merchant, banker and soulbinder and back", "[quests][zone][town]") {
  Town town;
  const EntityId porter = town.catch_up("emberhold_porter");
  town.zone.npc_talk(town.p, porter, town.sink);
  auto d = town.sink.last<proto::NpcDialog>(town.p);
  REQUIRE(d);
  CHECK(d->npc_id == porter);
  REQUIRE(d->options.size() == 1);  // the parcels wait for the rounds
  CHECK(d->options[0].key == "offer:emberhold_rounds");
  const Vec3 met = town.zone.find_mob(porter)->pos;
  town.tick(20 * 30);
  CHECK(horizontal_distance(town.zone.find_mob(porter)->pos, met) < 0.01f);  // it waits while they read
  town.zone.npc_choose(town.p, porter, "offer:emberhold_rounds", town.sink);
  town.zone.npc_choose(town.p, porter, "accept:emberhold_rounds", town.sink);
  const QuestDef& q = *content().find_quest("emberhold_rounds");
  REQUIRE(town.zone.find(town.p)->quests.find(q.id));
  auto step = [&] { return town.zone.find(town.p)->quests.find(q.id)->step; };
  // Out of turn is no use; in turn each says its line and opens its window as ever.
  auto call = [&](const std::string& npc, const std::function<void(EntityId)>& open) {
    const EntityId id = standing(town.zone, npc);
    REQUIRE(id != 0);
    town.stand_by(town.zone.find_npc(id)->pos);
    town.sink.clear();
    open(id);
    town.tick();
  };
  const auto bank = [&](EntityId id) { town.zone.bank_open(town.p, id, town.sink); };
  call("emberhold_banker_odell", bank);
  CHECK(step() == 0);
  call("emberhold_provisioner_brannigan", [&](EntityId id) { town.zone.vendor_open(town.p, id, town.sink); });
  CHECK(step() == 1);
  CHECK(town.sink.chat_count(town.p, q.steps[0].say) == 1);
  CHECK(town.sink.all<proto::VendorWindow>(town.p).size() == 1);
  call("emberhold_banker_odell", bank);
  CHECK(step() == 2);
  CHECK(town.sink.all<proto::BankWindow>(town.p).size() == 1);
  CHECK(town.sink.chat_count(town.p, q.steps[1].say) == 1);
  call("emberhold_soulbinder", [&](EntityId id) { town.zone.travel_open(town.p, id, town.sink); });
  CHECK(step() == 3);
  CHECK(town.sink.all<proto::TravelOptions>(town.p).size() == 1);
  // The journal says the porter is about by day.
  const auto j = town.sink.last<proto::QuestJournal>(town.p);
  REQUIRE(j);
  REQUIRE(j->quests.size() == 1);
  CHECK(j->quests[0].ready);
  CHECK(j->quests[0].text == "Return to Bram Tolliver. (Out and about by day.)");
  CHECK(j->quests[0].turn_in == "Bram Tolliver");
  const EntityId again = town.catch_up("emberhold_porter");
  town.zone.npc_choose(town.p, again, "complete:emberhold_rounds", town.sink);
  CHECK(town.zone.find(town.p)->quests.is_done("emberhold_rounds"));
  CHECK(town.zone.carried(*town.zone.find(town.p), "linen_bandage") >= 5);
  // The next errand is open now.
  town.zone.npc_talk(town.p, again, town.sink);
  d = town.sink.last<proto::NpcDialog>(town.p);
  REQUIRE(d);
  REQUIRE(d->options.size() == 1);
  CHECK(d->options[0].key == "offer:emberhold_parcels");
}

TEST_CASE("Phase 46: each city has its hawker and porter, and the hawkers sell what no shop does", "[content][town]") {
  const Content& c = content();
  std::set<std::string> shops;
  for (const auto& n : c.npcs)
    for (const auto& s : n.stock) shops.insert(s.item);
  for (const auto& city : c.cities) {
    INFO(city.id);
    int hawkers = 0;
    int porters = 0;
    for (const auto& n : c.npcs) {
      if (n.walks.empty() || n.zone != city.zone) continue;
      const MobDef* m = c.find_mob(n.walks);
      REQUIRE(m);
      CHECK(m->name == n.name);
      CHECK(m->faction == n.faction);
      CHECK(c.npc_hours(n) == SpawnHours::Day);
      CHECK(c.walking_npc(city.zone, n.walks) == &n);
      if (n.role == "questgiver") {
        ++porters;
        CHECK(std::count_if(c.quests.begin(), c.quests.end(), [&](const QuestDef& q) { return q.giver == n.id; }) == 2);
        continue;
      }
      ++hawkers;
      CHECK(n.stock.empty());
      CHECK(n.wares.size() % static_cast<std::size_t>(n.tray_lines) == 0);  // every round full, nothing out twice
      for (const auto& w : n.wares) {
        INFO(w.item);
        CHECK_FALSE(shops.contains(w.item));
        CHECK(w.count > 0);
      }
      REQUIRE(m->bark_set >= 0);
      CHECK_FALSE(c.social.barks[static_cast<std::size_t>(m->bark_set)].hawk.empty());
    }
    CHECK(hawkers == 1);
    CHECK(porters == 1);
  }
  CHECK(c.walking_npc("thornwood", "emberhold_hawker") == nullptr);
  CHECK(c.npc_hours(*c.find_npc("captain_brack")) == SpawnHours::Any);
}

TEST_CASE("Phase 46: broken walkers, trays and talk steps are refused", "[content][town]") {
  auto with = [](const std::function<void(ContentDocs&)>& change) {
    ContentDocs d = read_content_docs(EF_CONTENT_DIR);
    change(d);
    return error_of(d);
  };
  auto hawker = [&](const std::function<void(json&)>& change) { return with([&](ContentDocs& d) { change(row(d.npcs["npcs"], "emberhold_peddler")); }); };
  auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  CHECK(with([](ContentDocs&) {}).empty());
  CHECK(has(hawker([](json& n) { n["walks"] = "nobody"; }), "walks as unknown mob 'nobody'"));
  CHECK(has(hawker([](json& n) { n["walks"] = "emberhold_watchman"; }), "which is not a townsperson"));
  CHECK(has(hawker([](json& n) { n["name"] = "Somebody Else"; }), "must have the name of 'emberhold_hawker'"));
  CHECK(has(hawker([](json& n) { n["zone"] = "thornwood"; }), "its zone must have exactly one 'emberhold_hawker'"));
  CHECK(has(with([](ContentDocs& d) { row(d.npcs["npcs"], "emberhold_banker_odell")["walks"] = "emberhold_merchant"; }), "only vendors and quest givers walk"));
  CHECK(has(with([](ContentDocs& d) {
              json& n = row(d.npcs["npcs"], "emberhold_carrier");
              n["walks"] = "emberhold_hawker";
              n["name"] = "Jory Pepperday";
            }),
            "is already another NPC of its zone"));
  CHECK(has(hawker([](json& n) { n["tray"]["lines"] = 0; }), "a tray shows 1..16 lines"));
  CHECK(has(hawker([](json& n) { n["tray"]["lines"] = 13; }), "a tray shows 1..16 lines"));
  CHECK(has(hawker([](json& n) { n["tray"] = 4; }), "tray must be an object with 'lines' and 'wares'"));
  CHECK(has(hawker([](json& n) { n["tray"]["wares"] = 4; }), "tray.wares must be an array"));
  CHECK(has(hawker([](json& n) { n["tray"]["wares"][0]["item"] = "no_such"; }), "stocks unknown item 'no_such'"));
  // Phase 49: what each shows on the tray.
  CHECK(has(hawker([](json& n) { n["tray"]["wares"][0].erase("shows"); }), "shows must be an item visual id"));
  CHECK(has(hawker([](json& n) { n["tray"]["wares"][0]["shows"] = "ware_anvil"; }), "shows unknown item visual 'ware_anvil'"));
  CHECK(has(hawker([](json& n) { n["tray"]["wares"][0]["shows"] = "carry_tray"; }), "shows 'carry_tray', whose slot is not ware"));
  CHECK(has(hawker([](json& n) { n["tray"]["wares"][0]["shows"] = 4; }), "shows"));
  CHECK(has(hawker([](json& n) { n["tray"]["wares"][1] = n["tray"]["wares"][0]; }), "twice"));
  CHECK(has(hawker([](json& n) { n["stock"] = json::array({n["tray"]["wares"][0]}); }), "twice"));
  CHECK(has(hawker([](json& n) { n["tray"]["wares"][0]["restock"] = 0; }), "limited stock needs a restock time"));
  CHECK(has(hawker([](json& n) { n.erase("tray"); }), "a vendor needs 1..128 stock lines"));
  CHECK(hawker([](json& n) { n["stock"] = json::array({{{"item", "trail_rations"}}}); }).empty());  // a few things always, besides
  CHECK(has(with([](ContentDocs& d) { row(d.npcs["npcs"], "captain_brack")["tray"] = row(d.npcs["npcs"], "emberhold_peddler")["tray"]; }), "only vendors carry a tray"));
  auto talk = [&](const char* npc) { return with([&](ContentDocs& d) { row(d.quests["quests"], "emberhold_rounds")["steps"][0]["npc"] = npc; }); };
  CHECK(talk("captain_brack").empty());
  CHECK(has(talk("emberhold_auctioneer_mirabel"), "must have role questgiver, vendor, banker or binder"));
  for (const char* bag : {"small_sack", "cloth_pouch"})  // what is in it would be lost
    CHECK(has(with([&](ContentDocs& d) { row(d.quests["quests"], "emberhold_rounds")["steps"][0]["item"] = bag; }), "a quest cannot ask for a bag"));
  CHECK(has(with([](ContentDocs& d) {
              json& s = row(d.quests["quests"], "emberhold_rounds")["steps"][0];
              s = {{"type", "collect"}, {"item", "small_sack"}, {"count", 1}, {"text", "Bring a sack"}};
            }),
            "a quest cannot ask for a bag"));
  CHECK(has(talk("nobody"), "talk step npc 'nobody' is not an NPC"));
  CHECK(has(with([](ContentDocs& d) { row(d.quests["quests"], "emberhold_rounds")["giver"] = "emberhold_peddler"; }), "must have role questgiver"));
  auto town = [&](const std::function<void(json&)>& change) { return with([&](ContentDocs& d) { change(d.social["town"]); }); };
  CHECK(has(town([](json& t) { t["deal_seconds"] = 0; }), "social.town.deal_seconds must be 1..300"));
  CHECK(has(town([](json& t) { t["barks"][1]["hawk"].push_back("Buy it, {player}!"); }), "may hold no placeholder but {ware}"));
  CHECK(has(town([](json& t) { t["barks"][1]["day"].push_back("Buy {ware}!"); }), "may hold no placeholder (only"));
}

// ------------------------------------------------------------------ Phase 47: trays and loads

TEST_CASE("Phase 47: a porter carries loads between stops, sets them down, and never has one at a stop", "[zone][town][loads]") {
  Town town;
  const MobDef& def = *content().find_mob("emberhold_porter");
  const BarkSet& b = content().social.barks[static_cast<std::size_t>(content().social.find_barks("emberhold_folk"))];
  REQUIRE(def.loads.size() >= 2);
  std::set<std::string> seen;
  int loaded = 0;
  int empty = 0;
  int said = 0;
  int told = 0;
  AiState was = AiState::Idle;
  std::string held;
  for (int i = 0; i < 20 * 60 * 25; ++i) {
    const EntityId id = about(town.zone, "emberhold_porter");
    REQUIRE(id != 0);
    if (i % 100 == 0) town.stand_by(town.zone.find_mob(id)->pos);
    town.tick();
    const MobEntity& m = *town.zone.find_mob(id);
    const std::string now = m.carry < 0 ? "" : def.loads.at(static_cast<std::size_t>(m.carry));
    if (m.state == AiState::Idle) CHECK(now.empty());
    if (m.state == AiState::Wander && was == AiState::Idle) {
      (now.empty() ? empty : loaded) += 1;
      if (!now.empty()) seen.insert(now);
    } else if (m.state == AiState::Wander && i % 100 != 0) {
      CHECK(now == held);  // the same all the way
    }
    was = m.state;
    held = now;
    for (const auto& e : town.sink.all<proto::EntityEquipment>(town.p))
      if (e.entity_id == id) {
        ++told;
        CHECK(e.carry == now);
      }
    for (const auto& c : town.sink.all<proto::ChatMessage>(town.p))
      if (c.from_name == def.name && std::find(b.set_down.begin(), b.set_down.end(), c.text) != b.set_down.end()) ++said;
    town.sink.clear();
  }
  CHECK(loaded > 10);
  CHECK(empty > 3);
  CHECK(seen.size() == def.loads.size());
  CHECK(told >= 2 * loaded - 1);  // each taking up and setting down is told
  CHECK(said > 0);
  CHECK(said < loaded);
}

TEST_CASE("Phase 47: a hawker always has the tray, and a watcher is told with the spawn", "[zone][town][loads]") {
  Town town;
  const EntityId h = town.catch_up("emberhold_hawker");
  bool told = false;
  for (const auto& s : town.sink.all<proto::EntitySpawn>(town.p))
    if (s.entity_id == h) {
      told = true;
      CHECK(s.carry == "carry_tray");
    }
  CHECK(told);
  town.zone.npc_talk(town.p, h, town.sink);  // standing for a customer too
  for (int i = 0; i < 20 * 120; ++i) {
    town.tick();
    REQUIRE(town.zone.find_mob(h)->carry == 0);
  }
  // One placed by hand (/gm spawn) has a tray as well; a porter so placed has free hands.
  CHECK(town.zone.find_mob(town.zone.spawn_mob(*content().find_mob("emberhold_hawker"), {0, 0, 0}))->carry == 0);
  CHECK(town.zone.find_mob(town.zone.spawn_mob(*content().find_mob("emberhold_porter"), {0, 0, 0}))->carry == -1);
  town.zone.find_mob(h)->frightened = true;  // and running from a fight
  town.tick(20);
  if (const MobEntity* m = town.zone.find_mob(h); m && m->alive()) CHECK(m->carry == 0);
}

TEST_CASE("Phase 47: a fight nearby makes a townsperson drop its load; nightfall has it carried home", "[zone][town][loads]") {
  auto loaded = [](Town& town) {
    for (int i = 0; i < 20 * 600; ++i) {
      const EntityId id = about(town.zone, "emberhold_porter");
      REQUIRE(id != 0);
      if (const MobEntity* m = town.zone.find_mob(id); m->carry >= 0 && m->state == AiState::Wander) return id;
      town.tick();
    }
    FAIL("never took a load");
    return EntityId{0};
  };
  {
    Town town;
    const EntityId id = loaded(town);
    const int had = town.zone.find_mob(id)->carry;
    town.zone.set_night(true);
    for (int i = 0; i < 20 * 400 && town.zone.find_mob(id) && town.zone.find_mob(id)->alive(); ++i) {
      REQUIRE(town.zone.find_mob(id)->carry == had);
      town.tick();
    }
    CHECK(about(town.zone, "emberhold_porter") == 0);
  }
  {
    Town town;
    const EntityId id = loaded(town);
    const Vec3 at_porter = town.zone.find_mob(id)->pos;
    // A brigand set on a player right there.
    MobDef d = *content().find_mob("road_brigand");
    d.wander_radius = 0.0f;
    town.zone.spawn_mob(d, {at_porter.x + 3.0f, 0.0f, at_porter.z});
    for (int i = 0; i < 20 * 10 && !town.zone.find_mob(id)->frightened; ++i) {
      town.zone.find(town.p)->pos = {at_porter.x + 4.0f, at_porter.y, at_porter.z};
      town.zone.find(town.p)->hp = town.zone.find(town.p)->stats.max_hp;
      town.tick();
    }
    REQUIRE(town.zone.find_mob(id)->frightened);
    CHECK(town.zone.find_mob(id)->carry == -1);
    for (int i = 0; i < 20 * 5 && town.zone.find_mob(id) && town.zone.find_mob(id)->alive(); ++i) {
      town.tick();
      CHECK(town.zone.find_mob(id)->carry == -1);  // and takes nothing up as it runs
    }
  }
}

TEST_CASE("Phase 47: townsfolk's loads are checked", "[content][town][loads]") {
  const Content& c = content();
  for (const auto& m : c.mobs) {
    INFO(m.id);
    if (!m.civilian || c.delves.stands_about(m.id)) {
      CHECK(m.loads.empty());
      continue;
    }
    CHECK_FALSE(m.loads.empty());
    CHECK(m.keeps_load == m.id.ends_with("_hawker"));
  }
  auto with = [](const char* mob, const std::function<void(json&)>& change) {
    ContentDocs d = read_content_docs(EF_CONTENT_DIR);
    change(row(d.mobs["mobs"], mob));
    return error_of(d);
  };
  auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  CHECK(has(with("emberhold_porter", [](json& m) { m["loads"] = {"carry_anvil"}; }), "load 'carry_anvil': unknown item visual"));
  CHECK(has(with("emberhold_porter", [](json& m) { m["loads"] = {"sword_basic"}; }), "its visual's slot must be carry"));
  CHECK(has(with("emberhold_porter", [](json& m) { m["loads"] = {"carry_sack", "carry_sack"}; }), "each listed once"));
  CHECK(has(with("emberhold_porter", [](json& m) { m["loads"] = {""}; }), "item visual id of 1-32 characters"));
  CHECK(has(with("emberhold_porter", [](json& m) { m["loads"] = 4; }), "loads"));
  CHECK(has(with("emberhold_porter", [](json& m) { m["keeps_load"] = true; }), "keeps_load needs exactly one load"));
  CHECK(has(with("emberhold_watchman", [](json& m) { m["loads"] = {"carry_sack"}; }), "only townsfolk (civilian) carry loads"));
  CHECK(has(with("emberhold_porter", [](json& m) { m["barks"] = "brigand_camp"; }), "it may carry only one kind"));
  CHECK(with("emberhold_porter", [](json& m) { m.erase("loads"); }).empty());  // none is fine
}

namespace {

// Phase 48: what the player was last told lies along the round of the townsperson `who`.
std::vector<proto::CampPile> lying(Town& town, EntityId to, EntityId who) {
  std::vector<proto::CampPile> piles;
  for (const auto& m : town.sink.all<proto::CampStock>(to))
    if (m.camp == town.zone.find_mob(who)->spawn_index) piles = m.piles;
  return piles;
}

}  // namespace

TEST_CASE("Phase 48: a load set down lies by the stop, out of the way, till it is taken up again or taken in", "[zone][town][loads]") {
  Town town;
  const MobDef& def = *content().find_mob("emberhold_porter");
  const EntityId id = about(town.zone, "emberhold_porter");
  REQUIRE(id != 0);
  int laid = 0;
  int taken_up = 0;
  std::size_t most = 0;
  int was = town.zone.find_mob(id)->carry;
  std::vector<proto::CampPile> before;
  for (int i = 0; i < 20 * 60 * 40; ++i) {
    town.tick();
    const MobEntity& m = *town.zone.find_mob(id);
    if (was >= 0 && m.carry < 0) {
      // Just set down: told within the second, close by it, its own kind, clear of the way it walks.
      const std::string what = def.loads[static_cast<std::size_t>(was)];
      const Vec3 here = m.pos;
      town.tick(21);
      const auto now = lying(town, town.p, id);
      const auto it = std::find_if(now.begin(), now.end(), [&](const auto& p) { return std::hypot(p.x - here.x, p.z - here.z) < 1.2f && p.visual == what; });
      if (it != now.end()) {
        ++laid;
        CHECK(it->count == 1);
        CHECK(std::hypot(it->x - here.x, it->z - here.z) > 0.5f);
        // (Of nobody's route in the city does any leg pass over it.)
        for (const MobSpawn& s : emberhold().spawns) {
          const std::size_t n = s.route.size() / 2;
          for (std::size_t k = 0; k + 1 < n + (s.loop ? 1 : 0); ++k) {
            const std::size_t j = (k + 1) % n;
            const float ux = s.route[2 * k], uz = s.route[2 * k + 1], dx = s.route[2 * j] - ux, dz = s.route[2 * j + 1] - uz;
            const float len2 = dx * dx + dz * dz;
            const float w = len2 > 0.0f ? std::clamp(((it->x - ux) * dx + (it->z - uz) * dz) / len2, 0.0f, 1.0f) : 0.0f;
            CHECK(std::hypot(it->x - (ux + dx * w), it->z - (uz + dz * w)) > 0.5f);
          }
        }
      }
    }
    if (was < 0 && town.zone.find_mob(id)->carry >= 0) {
      const std::string what = def.loads[static_cast<std::size_t>(town.zone.find_mob(id)->carry)];
      const Vec3 here = town.zone.find_mob(id)->pos;
      before = lying(town, town.p, id);
      town.tick(21);
      const auto now = lying(town, town.p, id);
      const auto near = [&](const std::vector<proto::CampPile>& v) {
        return std::count_if(v.begin(), v.end(), [&](const auto& p) { return p.visual == what && std::hypot(p.x - here.x, p.z - here.z) < 2.6f; });
      };
      if (near(now) < near(before)) ++taken_up;
    }
    was = town.zone.find_mob(id)->carry;
    most = std::max(most, lying(town, town.p, id).size());
    if (i % 2000 == 0) {
      const auto keep = lying(town, town.p, id);
      town.sink.clear();
      town.zone.reset_interest(town.p);  // (a reconnect: told again, if anything lies there)
      town.tick(21);
      CHECK(lying(town, town.p, id).size() + 1 >= keep.size());
      was = town.zone.find_mob(id)->carry;
    }
  }
  INFO("laid " << laid << " taken up " << taken_up << " most " << most);
  CHECK(laid > 10);
  CHECK(taken_up > 2);
  CHECK(most >= 2);
  CHECK(most <= 3);
}

TEST_CASE("Phase 48: a load is not set down on somebody", "[zone][town][loads]") {
  // The same city twice over: the second time a player stands where the porter put its load the first time.
  std::optional<proto::CampPile> first;
  for (int round = 0; round < 2; ++round) {
    Town town;
    const EntityId id = about(town.zone, "emberhold_porter");
    REQUIRE(id != 0);
    EntityId stander = 0;
    std::optional<proto::CampPile> got;
    int was = town.zone.find_mob(id)->carry;
    for (int i = 0; i < 20 * 60 * 10 && !got; ++i) {
      if (first) {
        const Vec3 spot{first->x, 0.0f, first->z};
        if (stander == 0) stander = town.p;
        town.zone.find(stander)->pos = spot;
      }
      town.tick();
      const int now = town.zone.find_mob(id)->carry;
      if (was >= 0 && now < 0) {
        town.tick(21);
        const auto piles = lying(town, town.p, id);
        if (!piles.empty()) got = piles.back();
      }
      was = town.zone.find_mob(id)->carry;
    }
    REQUIRE(got);
    if (first) CHECK(std::hypot(got->x - first->x, got->z - first->z) >= 0.9f);
    first = got;
  }
}

TEST_CASE("Phase 48: what a frightened townsperson drops lies where it ran from, and goes in time", "[zone][town][loads]") {
  Town town;
  EntityId id = 0;
  for (int i = 0; i < 20 * 600 && id == 0; ++i) {
    town.tick();
    const EntityId q = about(town.zone, "emberhold_porter");
    if (q != 0 && town.zone.find_mob(q)->carry >= 0 && town.zone.find_mob(q)->state == AiState::Wander) id = q;
  }
  REQUIRE(id != 0);
  const std::string had = content().find_mob("emberhold_porter")->loads[static_cast<std::size_t>(town.zone.find_mob(id)->carry)];
  const Vec3 spot = town.zone.find_mob(id)->pos;
  MobDef d = *content().find_mob("road_brigand");
  d.wander_radius = 0.0f;
  town.zone.spawn_mob(d, {spot.x + 3.0f, 0.0f, spot.z});
  for (int i = 0; i < 20 * 10 && !town.zone.find_mob(id)->frightened; ++i) {
    town.zone.find(town.p)->pos = {spot.x + 4.0f, spot.y, spot.z};
    town.zone.find(town.p)->hp = town.zone.find(town.p)->stats.max_hp;
    town.tick();
  }
  REQUIRE(town.zone.find_mob(id)->frightened);
  const Vec3 fled = town.zone.find_mob(id)->pos;
  town.tick(21);
  const auto now = lying(town, town.p, id);
  CHECK(std::any_of(now.begin(), now.end(), [&](const auto& p) { return p.visual == had && std::hypot(p.x - fled.x, p.z - fled.z) < 1.5f; }));
  // By night nobody is about, and what still lies there is taken in.
  town.zone.set_night(true);
  town.tick(static_cast<int>(20.0f * (content().social.load_max_seconds + 5.0f)));
  CHECK(lying(town, town.p, id).empty());
}
