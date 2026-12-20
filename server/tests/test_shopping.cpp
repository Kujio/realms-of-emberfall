// Phase 51: townsfolk who stop at a hawker's tray and buy one of its goods, carry it off and put it away at the next
// stop of their rounds.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "zone_support.hpp"

using namespace zt;

namespace {

EntityId living(const Zone& zone, const std::string& mob) {
  EntityId id = 0;
  zone.for_each_mob([&](const MobEntity& m) {
    if (m.alive() && m.def->id == mob) id = m.id;
  });
  return id;
}

const BarkSet& barks(const std::string& id) {
  const int i = content().social.find_barks(id);
  REQUIRE(i >= 0);
  return content().social.barks[static_cast<std::size_t>(i)];
}

// Whether `said` is one of `lines` with "{ware}" made some ware's name (the ware's name returned, "" = not one).
std::string ware_in(const std::string& said, const std::vector<std::string>& lines) {
  for (const auto& l : lines) {
    const std::size_t at = l.find("{ware}");
    if (at == std::string::npos) continue;
    const std::string head = l.substr(0, at);
    const std::string tail = l.substr(at + 6);
    if (said.size() > head.size() + tail.size() && said.starts_with(head) && said.ends_with(tail))
      return said.substr(head.size(), said.size() - head.size() - tail.size());
  }
  return {};
}

struct City {
  RecordingSink sink;
  Zone zone;
  std::uint32_t t = 0;
  EntityId p = 0;

  explicit City(const char* id, std::uint64_t coin = 0) : zone(*content().find_zone(id), content(), kDt, 51) {
    zone.set_night(false);
    zone.set_day(7);
    ZonePlayerInit i = at(0, 15, "Onlooker", 5);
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
  }
  // The hawker's tray lines in its window: item id -> how many are left.
  std::map<std::string, int> tray(EntityId hawker) {
    stand_by(zone.find_mob(hawker)->pos);
    tick(2);
    sink.clear();
    zone.vendor_open(p, hawker, sink);
    const auto w = sink.last<proto::VendorWindow>(p);
    REQUIRE(w);
    std::map<std::string, int> out;
    for (const auto& e : w->entries)
      if (!e.buyback) out[e.item_id] = e.stock;
    return out;
  }
};

// The merchant (a townsperson of the traders' set, who buys) and the hawker brought together: once the merchant
// stands resting at a stop of its round, the hawker is set down on the way it came, a few metres back (open
// ground: it has just walked it), and the merchant is due to look round for one.
struct Meeting {
  City& city;
  EntityId shopper = 0;
  EntityId hawker = 0;

  Meeting(City& c, const char* shopper_mob, const char* hawker_mob) : city(c) {
    shopper = living(c.zone, shopper_mob);
    hawker = living(c.zone, hawker_mob);
    REQUIRE(shopper != 0);
    REQUIRE(hawker != 0);
    // Nobody else in town buys from it meanwhile (Phase 58: the smith and the washer work by its rounds, and may).
    std::vector<EntityId> others;
    c.zone.for_each_mob([&](const MobEntity& m) {
      if (m.id != shopper && m.id != hawker) others.push_back(m.id);
    });
    for (const EntityId id : others) c.zone.find_mob(id)->next_shop_tick = std::numeric_limits<std::uint32_t>::max();
  }
  // Ticks until the shopper sets off for the tray (false: it never did in `seconds`).
  bool bring_together(float seconds) {
    std::deque<Vec3> trail;
    for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) {
      MobEntity& s = *city.zone.find_mob(shopper);
      if (s.shop != ShopStep::None) return true;
      if (trail.empty() || horizontal_distance(trail.back(), s.pos) > 0.5f) trail.push_back(s.pos);
      if (trail.size() > 40) trail.pop_front();
      if (s.state == AiState::Idle && s.carry < 0 && !s.bought && trail.size() > 14) {
        MobEntity& h = *city.zone.find_mob(hawker);
        const Vec3 back = trail[trail.size() - 13];  // ~6 m back along its way
        h.pos = back;
        h.home = back;
        h.dest = back;
        h.next_shop_tick = 0;
        s.next_shop_tick = city.t + 1;
        city.stand_by(s.pos);
        trail.clear();
      }
      city.tick();
    }
    return city.zone.find_mob(shopper)->shop != ShopStep::None;
  }
};

}  // namespace

TEST_CASE("Phase 51: a townsperson stops at the hawker's tray, buys one, carries it off and puts it away", "[zone][town]") {
  City city("emberhold");
  Meeting meet(city, "emberhold_merchant", "emberhold_hawker");
  const auto before = city.tray(meet.hawker);
  city.sink.clear();
  REQUIRE(meet.bring_together(600.0f));
  city.sink.clear();  // (Phase 58: what it carried about before, told on the way here, is not what it buys)
  const MobEntity& s = *city.zone.find_mob(meet.shopper);
  const MobEntity& h = *city.zone.find_mob(meet.hawker);
  CHECK(h.serving == meet.shopper);
  // The hawker turns to it at once, as it sets off.
  CHECK(std::abs(std::remainder(h.yaw - std::atan2(-(s.pos.x - h.pos.x), -(s.pos.z - h.pos.z)), 2.0f * 3.14159265f)) < 0.05f);
  const Vec3 hawker_at = h.pos;
  const int bound = s.patrol_at;  // the next stop of its round, chosen as it set off for the tray
  // It walks over and asks for one of the goods by name; the hawker stands, turned to it, and hands it over.
  std::string asked, handed, carried;
  bool faced = false;
  for (int i = 0; i < 20 * 40 && carried.empty(); ++i) {
    city.stand_by(s.pos);
    city.tick();
    for (const auto& c : city.sink.all<proto::ChatMessage>(city.p)) {
      if (c.channel != kChatSay) continue;
      CHECK(c.text.find('{') == std::string::npos);
      if (c.from_name == s.def->name && asked.empty()) asked = ware_in(c.text, barks("emberhold_traders").buy);
      if (c.from_name == "Jory Pepperday" && handed.empty()) handed = ware_in(c.text, barks("emberhold_traders").sell);
    }
    for (const auto& e : city.sink.all<proto::EntityEquipment>(city.p))
      if (e.entity_id == meet.shopper && !e.carry.empty()) carried = e.carry;
    city.sink.clear();
    if (s.shop == ShopStep::Asking) {
      faced = faced || std::abs(std::remainder(h.yaw - std::atan2(-(s.pos.x - h.pos.x), -(s.pos.z - h.pos.z)), 2.0f * 3.14159265f)) < 0.05f;
      CHECK(horizontal_distance(s.pos, h.pos) < 1.9f);  // at the tray
    }
    CHECK(horizontal_distance(h.pos, hawker_at) < 0.01f);  // it stands for them
  }
  CHECK(faced);
  REQUIRE_FALSE(asked.empty());
  CHECK(handed == asked);
  REQUIRE_FALSE(carried.empty());
  const ItemVisualDef* v = content().find_item_visual(carried);
  REQUIRE(v);
  CHECK(v->slot == "ware");
  // One fewer of that ware on the tray, and only of that one.
  const auto after = city.tray(meet.hawker);
  int fewer = 0;
  for (const auto& [item, n] : before) {
    const ItemDef* d = content().find_item(item);
    REQUIRE(d);
    REQUIRE(after.contains(item));
    if (d->name == asked) {
      CHECK(after.at(item) == n - 1);
      ++fewer;
    } else {
      CHECK(after.at(item) == n);
    }
  }
  CHECK(fewer == 1);
  // It goes on with its round, carrying it, and puts it away at its next stop (the hawker goes on too).
  for (int i = 0; i < 20 * 10 && s.shop != ShopStep::None; ++i) city.tick();
  REQUIRE(s.shop == ShopStep::None);
  CHECK(h.serving == 0);
  bool walked = false;
  bool put_away = false;
  for (int i = 0; i < 20 * 120 && !put_away; ++i) {
    city.stand_by(s.pos);
    city.tick();
    walked = walked || (s.state == AiState::Wander && s.bought);
    for (const auto& e : city.sink.all<proto::EntityEquipment>(city.p))
      if (e.entity_id == meet.shopper) {
        put_away = e.carry.empty();
        CHECK((put_away || e.carry == carried));
      }
    city.sink.clear();
    if (put_away) {
      CHECK(s.state == AiState::Idle);  // at a stop: the one it was bound for, none skipped
      CHECK(s.patrol_at == bound);
    }
  }
  CHECK(walked);
  CHECK(put_away);
  for (int i = 0; i < 20 * 60 && horizontal_distance(h.pos, hawker_at) <= 0.5f; ++i) city.tick();
  CHECK(horizontal_distance(h.pos, hawker_at) > 0.5f);  // the hawker was free to walk on
}

TEST_CASE("Phase 51: never the last of a line, never while a player deals with the hawker, and a fright ends it", "[zone][town]") {
  SECTION("a line with one left is never bought") {
    City city("emberhold", 100000000);
    Meeting meet(city, "emberhold_merchant", "emberhold_hawker");
    // Buy every line down to its last.
    for (const auto& [item, n] : city.tray(meet.hawker)) {
      if (n < 0) continue;  // (never: tray lines are counted)
      city.stand_by(city.zone.find_mob(meet.hawker)->pos);
      for (int i = 1; i < n; ++i) city.zone.vendor_buy(city.p, meet.hawker, item, 1, false, city.sink);
    }
    for (const auto& [item, n] : city.tray(meet.hawker)) CHECK(n == 1);
    for (int round = 0; round < 4; ++round) CHECK_FALSE(meet.bring_together(120.0f));
    for (const auto& [item, n] : city.tray(meet.hawker)) CHECK(n == 1);
  }
  SECTION("a hawker a player is dealing with serves nobody else") {
    City city("emberhold");
    Meeting meet(city, "emberhold_merchant", "emberhold_hawker");
    for (int round = 0; round < 4; ++round) {
      // (The player keeps the hawker's goods open: every deal has it stand for them a while.)
      std::deque<Vec3> trail;
      bool met = false;
      for (int i = 0; i < 20 * 120 && !met; ++i) {
        MobEntity& s = *city.zone.find_mob(meet.shopper);
        MobEntity& h = *city.zone.find_mob(meet.hawker);
        if (trail.empty() || horizontal_distance(trail.back(), s.pos) > 0.5f) trail.push_back(s.pos);
        if (trail.size() > 40) trail.pop_front();
        if (s.state == AiState::Idle && trail.size() > 14) {
          h.pos = h.home = h.dest = trail[trail.size() - 13];
          s.next_shop_tick = city.t + 1;
          met = true;
        }
        city.tick();
      }
      for (int i = 0; i < 20 * 20; ++i) {
        MobEntity& h = *city.zone.find_mob(meet.hawker);
        city.stand_by(h.pos);
        if (i % 20 == 0) city.zone.vendor_open(city.p, meet.hawker, city.sink);  // (each look has it stand a while)
        city.tick();
        CHECK(city.zone.find_mob(meet.shopper)->shop == ShopStep::None);
        CHECK(h.serving == 0);
      }
    }
  }
  SECTION("frightened on the way, it runs and the hawker is freed") {
    City city("emberhold");
    Meeting meet(city, "emberhold_merchant", "emberhold_hawker");
    REQUIRE(meet.bring_together(600.0f));
    MobEntity& s = *city.zone.find_mob(meet.shopper);
    city.tick(10);
    REQUIRE(s.shop != ShopStep::None);
    s.frightened = true;
    city.tick();
    CHECK(s.shop == ShopStep::None);
    CHECK_FALSE(s.bought);
    CHECK(city.zone.find_mob(meet.hawker)->serving == 0);
  }
  SECTION("a player hailing the hawker meanwhile does not send it on its way") {
    City city("emberhold");
    Meeting meet(city, "emberhold_merchant", "emberhold_hawker");
    REQUIRE(meet.bring_together(600.0f));
    const MobEntity& s = *city.zone.find_mob(meet.shopper);
    MobEntity& h = *city.zone.find_mob(meet.hawker);
    const Vec3 at = h.pos;
    h.pause_until = city.t + 1;  // (as though its wait were nearly over: a hail must not cut it short either)
    for (int i = 0; i < 20 * 30 && s.shop != ShopStep::None; ++i) {
      if (i == 5) {
        city.stand_by(h.pos);
        city.tick(2);
        city.zone.npc_talk(city.p, meet.hawker, city.sink);
      }
      city.tick();
      CHECK(horizontal_distance(h.pos, at) < 0.01f);
    }
    CHECK(s.bought);
  }
  SECTION("stunned as it asks, nothing changes hands") {
    City city("emberhold");
    Meeting meet(city, "emberhold_merchant", "emberhold_hawker");
    const auto before = city.tray(meet.hawker);
    REQUIRE(meet.bring_together(600.0f));
    MobEntity& s = *city.zone.find_mob(meet.shopper);
    for (int i = 0; i < 20 * 30 && s.shop != ShopStep::Asking; ++i) city.tick();
    REQUIRE(s.shop == ShopStep::Asking);
    s.stunned_until = city.t + 20 * 10;
    city.tick(20 * 5);
    CHECK(s.shop == ShopStep::None);
    CHECK_FALSE(s.bought);
    CHECK(city.zone.find_mob(meet.hawker)->serving == 0);
    CHECK(city.tray(meet.hawker) == before);
  }
  SECTION("a player looking at the goods sees one fewer; a buyer killed on the way frees the hawker") {
    City city("emberhold");
    Meeting meet(city, "emberhold_merchant", "emberhold_hawker");
    REQUIRE(meet.bring_together(600.0f));
    MobEntity& s = *city.zone.find_mob(meet.shopper);
    for (int i = 0; i < 20 * 30 && s.shop != ShopStep::Asking; ++i) city.tick();
    REQUIRE(s.shop == ShopStep::Asking);
    const auto before = city.tray(meet.hawker);  // (its goods open, and left open)
    city.sink.clear();
    for (int i = 0; i < 20 * 5 && !s.bought; ++i) {
      city.stand_by(city.zone.find_mob(meet.hawker)->pos);
      city.tick();
    }
    REQUIRE(s.bought);
    const auto w = city.sink.last<proto::VendorWindow>(city.p);
    REQUIRE(w);
    int fewer = 0;
    for (const auto& e : w->entries)
      if (!e.buyback && before.contains(e.item_id)) fewer += before.at(e.item_id) - e.stock;
    CHECK(fewer == 1);
    // Another buyer, killed by a game master on its way: the hawker serves nobody and walks on.
    city.tick(20 * 60);
    REQUIRE(meet.bring_together(900.0f));
    city.tick(2);
    REQUIRE(city.zone.find_mob(meet.hawker)->serving == meet.shopper);
    city.zone.gm_kill_mob(meet.shopper, city.sink);
    city.tick(2);
    CHECK(city.zone.find_mob(meet.hawker)->serving == 0);
  }
  SECTION("the hawker called away, it goes on with its round, not to the tray") {
    City city("emberhold");
    Meeting meet(city, "emberhold_merchant", "emberhold_hawker");
    REQUIRE(meet.bring_together(600.0f));
    MobEntity& s = *city.zone.find_mob(meet.shopper);
    city.tick(2);
    REQUIRE(s.shop == ShopStep::ToTray);
    const Vec3 spot = s.shop_spot;
    city.zone.find_mob(meet.hawker)->frightened = true;  // (off duty: it runs home)
    city.tick();
    CHECK(s.shop == ShopStep::None);
    CHECK(s.state == AiState::Wander);
    CHECK(horizontal_distance(s.dest, spot) > 0.5f);
  }
}

TEST_CASE("Phase 51: in each starting city the townsfolk buy at the tray on their own", "[zone][town]") {
  // Its hawker's round passes their stops: over 40 minutes of a day, a few of them buy something, and more than one
  // kind of townsperson does.
  for (const char* id : {"emberhold", "thornwood", "cragmouth"}) {
    City city(id);
    std::map<EntityId, const std::string*> had;
    std::set<std::string> who;
    int bought = 0;
    for (int sec = 0; sec < 60 * 40; ++sec) {
      city.tick(20);
      city.zone.for_each_mob([&](const MobEntity& m) {
        if (m.bought && had[m.id] != m.bought) {
          ++bought;
          who.insert(m.def->id);
          const ItemVisualDef* v = content().find_item_visual(*m.bought);
          CHECK((v && v->slot == "ware"));
        }
        had[m.id] = m.bought;
      });
    }
    INFO(id << ": " << bought << " bought");
    CHECK(bought >= 4);
    CHECK(who.size() >= 2);
  }
}
