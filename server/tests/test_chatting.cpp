// Phase 52: townsfolk who meet on their rounds stop for a word: one walks over, both stand face to face and talk turn
// about (a greeting each, a piece of news and its answer, a farewell each), then both go on with their rounds.
// Phase 53: news one of them saw happen (or heard of) is told in place of the town's gossip, and the other knows it after.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "zone_support.hpp"

using namespace zt;

namespace {

constexpr std::uint32_t kLater = 1u << 30;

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

bool one_of(const std::string& said, const std::vector<std::string>& lines) {
  return std::find(lines.begin(), lines.end(), said) != lines.end();
}

float yaw_to(const MobEntity& from, const MobEntity& to) {
  return std::atan2(-(to.pos.x - from.pos.x), -(to.pos.z - from.pos.z));
}

bool faces(const MobEntity& from, const MobEntity& to) {
  return std::abs(std::remainder(from.yaw - yaw_to(from, to), 2.0f * 3.14159265f)) < 0.05f;
}

struct City {
  RecordingSink sink;
  Zone zone;
  std::uint32_t t = 0;
  EntityId p = 0;

  explicit City(const char* id, std::uint64_t coin = 0) : zone(*content().find_zone(id), content(), kDt, 52) {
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
    me.pos = {at.x + 3.0f, at.y, at.z};
    me.hp = me.stats.max_hp;
  }
};

// Two townsfolk brought together: once the first stands resting at a stop of its round, the second is set down on the
// way the first came, a few metres back (open ground: it has just walked it), and both are due to look round for
// somebody to talk to. Nobody else in the city talks, or shops, meanwhile.
struct Pair {
  City& city;
  EntityId a = 0;
  EntityId b = 0;

  Pair(City& c, const char* first, const char* second) : city(c) {
    a = living(c.zone, first);
    b = living(c.zone, second);
    REQUIRE(a != 0);
    REQUIRE(b != 0);
  }
  MobEntity& one() { return *city.zone.find_mob(a); }
  MobEntity& other() { return *city.zone.find_mob(b); }
  void hush_the_rest() {
    city.zone.for_each_mob([&](const MobEntity& cm) {
      MobEntity& m = *city.zone.find_mob(cm.id);
      m.next_shop_tick = kLater;
      if (m.id != a && m.id != b) m.next_chat_tick = kLater;
    });
  }
  // Ticks until the two start a talk (false: they never did in `seconds`).
  bool bring_together(float seconds) {
    hush_the_rest();
    one().next_chat_tick = kLater;
    other().next_chat_tick = kLater;
    std::deque<Vec3> trail;
    for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) {
      MobEntity& s = one();
      if (s.chat != ChatStep::None) return true;
      if (trail.empty() || horizontal_distance(trail.back(), s.pos) > 0.5f) trail.push_back(s.pos);
      if (trail.size() > 40) trail.pop_front();
      if (s.state == AiState::Idle && trail.size() > 14) {
        MobEntity& o = other();
        const Vec3 back = trail[trail.size() - 13];  // ~6 m back along its way
        o.pos = back;
        o.home = back;
        o.dest = back;
        o.next_chat_tick = city.t + 1;
        s.next_chat_tick = city.t + 1;
        city.stand_by(s.pos);
        trail.clear();
      }
      city.tick();
    }
    return one().chat != ChatStep::None;
  }
};

}  // namespace

TEST_CASE("Phase 52: two townsfolk stop for a word, face to face, talk turn about and go on with their rounds", "[zone][town]") {
  City city("emberhold");
  Pair pair(city, "emberhold_townsman", "emberhold_merchant");
  REQUIRE(pair.bring_together(900.0f));
  // One walks over; the other stops where it is, turned to it.
  MobEntity& lead = pair.one().chat_leads ? pair.one() : pair.other();
  MobEntity& waits = &lead == &pair.one() ? pair.other() : pair.one();
  CHECK(lead.chat == ChatStep::ToMeet);
  CHECK(waits.chat == ChatStep::Waiting);
  CHECK(lead.chat_with == waits.id);
  CHECK(waits.chat_with == lead.id);
  CHECK(faces(waits, lead));
  const Vec3 waits_at = waits.pos;
  const int lead_bound = lead.patrol_at;  // the stop of its round it goes on to afterward
  const int waits_bound = waits.patrol_at;
  const int lead_carry = lead.carry;
  const int waits_carry = waits.carry;
  // They talk: six lines turn about, each of the right kind from its own set, a few seconds apart.
  struct Said {
    EntityId who;
    std::string text;
    std::uint32_t at;
  };
  std::vector<Said> said;
  city.sink.clear();  // (only what is said from here on)
  bool talked_face_to_face = false;
  for (int i = 0; i < 20 * 60 && (lead.chat != ChatStep::None || said.empty()); ++i) {
    city.stand_by(lead.pos);
    city.tick();
    for (const auto& c : city.sink.all<proto::ChatMessage>(city.p))
      if (c.channel == kChatSay && (c.speaker == lead.id || c.speaker == waits.id)) said.push_back({c.speaker, c.text, city.t});
    city.sink.clear();
    if (lead.chat == ChatStep::Talking) {
      CHECK(waits.chat == ChatStep::Talking);
      CHECK(horizontal_distance(lead.pos, waits.pos) < 1.9f);
      talked_face_to_face = talked_face_to_face || (faces(lead, waits) && faces(waits, lead));
      CHECK(lead.carry == lead_carry);  // (nothing put down to talk)
      CHECK(waits.carry == waits_carry);
    }
    if (waits.chat != ChatStep::None) CHECK(horizontal_distance(waits.pos, waits_at) < 0.01f);  // it stands for it
  }
  CHECK(talked_face_to_face);
  REQUIRE(said.size() == 6);
  const BarkSet& lb = barks(lead.def->barks);
  const BarkSet& wb = barks(waits.def->barks);
  const std::vector<std::string>* expect[6] = {&lb.greet, &wb.greet, &lb.gossip, &wb.answer, &lb.part, &wb.part};
  for (std::size_t i = 0; i < said.size(); ++i) {
    INFO("line " << i << ": " << said[i].text);
    CHECK(said[i].who == (i % 2 == 0 ? lead.id : waits.id));
    CHECK(one_of(said[i].text, *expect[i]));
    if (i > 0) CHECK(said[i].at - said[i - 1].at >= 50);  // 2.5 s at least between lines
  }
  // Both go on: the one who came over to the stop it was bound for, the other on its way, neither soon talking again.
  CHECK(lead.chat == ChatStep::None);
  CHECK(waits.chat == ChatStep::None);
  CHECK(lead.next_chat_tick > city.t + 20 * 100);
  CHECK(waits.next_chat_tick > city.t + 20 * 100);
  CHECK(lead.patrol_at == lead_bound);
  CHECK(waits.patrol_at == waits_bound);
  const Vec3 lead_left = lead.pos;
  const Vec3 waits_left = waits.pos;
  city.tick(20 * 20);
  CHECK(horizontal_distance(lead.pos, lead_left) > 2.0f);
  CHECK(horizontal_distance(waits.pos, waits_left) > 2.0f);
}

TEST_CASE("Phase 52: two of the same set do not just say each other's line back", "[zone][town]") {
  City city("emberhold");
  Pair pair(city, "emberhold_townsman", "emberhold_gardener");
  REQUIRE(barks("emberhold_folk").greet.size() > 1);
  for (int talk = 0; talk < 4; ++talk) {
    REQUIRE(pair.bring_together(900.0f));
    city.sink.clear();  // (only what is said from here on)
    std::vector<std::string> said;
    for (int i = 0; i < 20 * 60 && (pair.one().chat != ChatStep::None || said.empty()); ++i) {
      city.stand_by(pair.one().pos);
      city.tick();
      for (const auto& c : city.sink.all<proto::ChatMessage>(city.p))
        if (c.channel == kChatSay && (c.speaker == pair.a || c.speaker == pair.b)) said.push_back(c.text);
      city.sink.clear();
    }
    std::string all;
    for (const auto& s : said) all += " | " + s;
    INFO("talk " << talk << ":" << all);
    REQUIRE(said.size() == 6);
    CHECK(said[0] != said[1]);  // a greeting each
    CHECK(said[4] != said[5]);  // a farewell each
  }
}

TEST_CASE("Phase 52: one waiting at a stop of its round for the other to come over puts nothing down meanwhile", "[zone][town]") {
  City city("emberhold");
  Pair pair(city, "emberhold_townsman", "emberhold_gardener");
  REQUIRE(pair.bring_together(900.0f));
  MobEntity& waits = pair.one().chat == ChatStep::Waiting ? pair.one() : pair.other();
  REQUIRE(waits.chat == ChatStep::Waiting);
  // Just come to its stop with a load in its arms as the other looked round (it was on its way: Wander, there).
  waits.state = AiState::Wander;
  waits.dest = waits.pos;
  waits.carry = 0;
  bool talked = false;
  for (int i = 0; i < 20 * 60 && waits.chat != ChatStep::None; ++i) {
    city.stand_by(waits.pos);
    city.tick();
    talked = talked || waits.chat == ChatStep::Talking;
    CHECK(waits.carry == 0);
    if (waits.chat == ChatStep::Waiting) CHECK(waits.state == AiState::Wander);
  }
  CHECK(talked);
  CHECK(waits.chat == ChatStep::None);
}

TEST_CASE("Phase 52: a hail, a fright, a stun or a death breaks off a talk, and the other goes on", "[zone][town]") {
  City city("emberhold");
  Pair pair(city, "emberhold_townsman", "emberhold_merchant");
  REQUIRE(pair.bring_together(900.0f));
  MobEntity& lead = pair.one().chat_leads ? pair.one() : pair.other();
  MobEntity& waits = &lead == &pair.one() ? pair.other() : pair.one();
  for (int i = 0; i < 20 * 30 && lead.chat != ChatStep::Talking; ++i) city.tick();
  REQUIRE(lead.chat == ChatStep::Talking);
  city.tick(20 * 4);  // a line or two in
  REQUIRE(lead.chat == ChatStep::Talking);
  const auto lines_after = [&](int seconds) {
    city.sink.clear();
    int n = 0;
    for (int i = 0; i < seconds * 20; ++i) {
      city.stand_by(lead.pos);
      city.tick();
      for (const auto& c : city.sink.all<proto::ChatMessage>(city.p))
        if (c.channel == kChatSay && (c.speaker == lead.id || c.speaker == waits.id)) ++n;
      city.sink.clear();
    }
    return n;
  };
  const auto other_goes_on = [&](MobEntity& o) {
    CHECK(o.chat == ChatStep::None);
    const Vec3 was = o.pos;
    city.tick(20 * 20);
    CHECK(horizontal_distance(o.pos, was) > 2.0f);
  };
  SECTION("a player hails the one who came over: it turns to them, and the other goes on") {
    city.stand_by(lead.pos);
    city.tick();
    city.zone.npc_talk(city.p, lead.id, city.sink);
    city.tick();
    CHECK(lead.chat == ChatStep::None);
    CHECK(waits.chat == ChatStep::None);
    CHECK(lines_after(5) == 0);
    other_goes_on(waits);
  }
  SECTION("a player hails the other: the same") {
    city.stand_by(waits.pos);
    city.tick();
    city.zone.npc_talk(city.p, waits.id, city.sink);
    city.tick();
    CHECK(waits.chat == ChatStep::None);
    CHECK(lead.chat == ChatStep::None);
    CHECK(lines_after(5) == 0);
    other_goes_on(lead);
  }
  SECTION("frightened, it runs, and the other goes on") {
    waits.frightened = true;
    city.tick(2);
    CHECK(lead.chat == ChatStep::None);
    CHECK(lines_after(5) == 0);
    other_goes_on(lead);
  }
  SECTION("stunned, nothing more is said") {
    lead.stunned_until = city.t + 20 * 10;
    city.tick(2);
    CHECK(waits.chat == ChatStep::None);
    CHECK(lines_after(5) == 0);
  }
  SECTION("killed, the other goes on") {
    city.zone.gm_kill_mob(lead.id, city.sink);
    city.tick(2);
    other_goes_on(waits);
  }
}

TEST_CASE("Phase 52: stunned on its way over, it goes on with its round after, not over to talk", "[zone][town]") {
  City city("emberhold");
  Pair pair(city, "emberhold_townsman", "emberhold_merchant");
  REQUIRE(pair.bring_together(900.0f));
  MobEntity& lead = pair.one().chat_leads ? pair.one() : pair.other();
  REQUIRE(lead.chat == ChatStep::ToMeet);
  REQUIRE(lead.state == AiState::Wander);
  const Vec3 spot = lead.chat_spot;
  lead.stunned_until = city.t + 20 * 3;
  city.tick(2);
  CHECK(lead.chat == ChatStep::None);
  CHECK(horizontal_distance(lead.dest, spot) > 0.5f);  // (bound for the stop of its round again)
  city.tick(20 * 10);
  CHECK(lead.chat == ChatStep::None);
  CHECK(horizontal_distance(lead.pos, spot) > 0.5f);
}

TEST_CASE("Phase 52: one talking does not go to the tray, nor one shopping stop to talk", "[zone][town]") {
  City city("emberhold");
  Pair pair(city, "emberhold_townsman", "emberhold_merchant");
  REQUIRE(pair.bring_together(900.0f));
  const EntityId hawker = living(city.zone, "emberhold_hawker");
  REQUIRE(hawker != 0);
  // The hawker set down a few metres from them, and kept there and free; both empty-handed and looking for a tray every
  // chance they get. Neither goes over while they talk; once done, one does.
  MobEntity& h = *city.zone.find_mob(hawker);
  const Vec3 near{pair.other().pos.x, pair.other().pos.y, pair.other().pos.z};
  bool shopped = false;
  for (int i = 0; i < 20 * 90 && !shopped; ++i) {
    for (MobEntity* m : {&pair.one(), &pair.other()}) {
      if (m->shop == ShopStep::None) {
        m->next_shop_tick = city.t;
        m->carry = -1;
        m->bought = nullptr;
      }
    }
    if (h.serving == 0) {
      h.pos = {near.x + 4.0f, near.y, near.z};
      h.home = h.pos;
      h.dest = h.pos;
      h.next_shop_tick = city.t;
    }
    city.tick();
    CHECK(((pair.one().chat == ChatStep::None) || (pair.one().shop == ShopStep::None)));
    CHECK(((pair.other().chat == ChatStep::None) || (pair.other().shop == ShopStep::None)));
    shopped = pair.one().shop != ShopStep::None || pair.other().shop != ShopStep::None;
    if (shopped) CHECK((pair.one().chat == ChatStep::None && pair.other().chat == ChatStep::None));  // (only once the talk is over)
  }
  CHECK(shopped);
}

TEST_CASE("Phase 52: in each starting city the townsfolk stop for a word on their own, never two talks near at once", "[zone][town]") {
  // Their rounds cross: over 40 minutes of a day, several talks, between more than one pair of townsfolk; and no two
  // talks so near each other that their lines would run together.
  for (const char* id : {"emberhold", "thornwood", "cragmouth"}) {
    City city(id);
    std::set<std::pair<std::string, std::string>> pairs;
    int talks = 0;
    std::map<EntityId, ChatStep> was;
    for (int sec = 0; sec < 60 * 40; ++sec) {
      city.tick(20);
      std::vector<const MobEntity*> talking;
      city.zone.for_each_mob([&](const MobEntity& m) {
        if (m.chat == ChatStep::Talking) talking.push_back(&m);
        if (m.chat_leads && m.chat == ChatStep::Talking && was[m.id] != ChatStep::Talking) {  // (a talk begun, not just a walk over)
          ++talks;
          if (const MobEntity* o = city.zone.find_mob(m.chat_with)) pairs.insert(std::minmax(m.def->id, o->def->id));
        }
        was[m.id] = m.chat_leads ? m.chat : ChatStep::None;
      });
      for (const MobEntity* x : talking)
        for (const MobEntity* y : talking)
          if (x != y && x->chat_with != y->id) CHECK(horizontal_distance(x->pos, y->pos) > 24.0f);
    }
    std::string names;
    for (const auto& [x, y] : pairs) names += " " + x + "/" + y;
    INFO(id << ": " << talks << " talks between " << pairs.size() << " pairs:" << names);
    CHECK(talks >= 4);
    CHECK(pairs.size() >= 2);
  }
}

// ---------------------------------------------------------------------------------------------------------------------
// Phase 53: talk of the town.

namespace {

// `lines` as said, about `name` (and `ware`): filled in, one starting a sentence with a capital.
std::vector<std::string> news_lines(const std::vector<std::string>& lines, const std::string& name, const std::string& ware) {
  std::vector<std::string> out;
  for (std::string l : lines) {
    for (const auto& [hole, with] : {std::pair<std::string, std::string>{"{name}", name}, {"{ware}", ware}})
      for (auto at = l.find(hole); at != std::string::npos; at = l.find(hole, at + with.size())) {
        l.replace(at, hole.size(), with);
        auto before = at;
        while (before > 0 && l[before - 1] == ' ') --before;
        if ((before == 0 || std::string(".?!").find(l[before - 1]) != std::string::npos) && l[at] >= 'a' && l[at] <= 'z') l[at] = static_cast<char>(l[at] - 'a' + 'A');
      }
    out.push_back(l);
  }
  return out;
}

const NewsLines& news_of(const MobEntity& m, NewsKind k) { return barks(m.def->barks).news[static_cast<std::size_t>(k)]; }

struct Line {
  EntityId speaker;
  std::string text;
};

// Every say line from `a` or `b` until their talk is over.
std::vector<Line> follow_talk(City& city, Pair& pair) {
  std::vector<Line> said;
  for (int i = 0; i < 20 * 60 && pair.one().chat != ChatStep::None; ++i) {
    city.stand_by(pair.one().pos);
    city.tick();
    for (const auto& c : city.sink.all<proto::ChatMessage>(city.p))
      if (c.channel == kChatSay && (c.speaker == pair.a || c.speaker == pair.b)) said.push_back({c.speaker, c.text});
    city.sink.clear();
  }
  return said;
}

}  // namespace

TEST_CASE("Phase 53: news one of them has is told in a word, by whichever has it, and the other knows it after", "[zone][town]") {
  for (const bool leader_knows : {true, false}) {
    CAPTURE(leader_knows);
    City city("emberhold");
    Pair pair(city, "emberhold_townsman", "emberhold_gardener");
    REQUIRE(pair.bring_together(900.0f));
    MobEntity& lead = pair.one().chat_leads ? pair.one() : pair.other();
    MobEntity& other = &lead == &pair.one() ? pair.other() : pair.one();
    REQUIRE(lead.chat == ChatStep::ToMeet);
    MobEntity& teller = leader_knows ? lead : other;
    MobEntity& listener = leader_knows ? other : lead;
    teller.news = MobEntity::News{true, true, NewsKind::SoldOut, 4242, "Tamsin", "Feast Loaf", city.t, 77, 1};
    listener.news = {};
    city.sink.clear();
    const std::vector<Line> said = follow_talk(city, pair);
    REQUIRE(said.size() == 6);
    CHECK(said[2].speaker == teller.id);
    CHECK(one_of(said[2].text, news_lines(news_of(teller, NewsKind::SoldOut).saw, "Tamsin", "Feast Loaf")));
    CHECK(said[3].speaker == listener.id);
    CHECK(one_of(said[3].text, barks(listener.def->barks).answer));
    // The listener knows it now, as one who heard of it; it happened when it happened.
    CHECK(listener.news.same(teller.news));
    CHECK_FALSE(listener.news.saw);
    CHECK(listener.news.tick == teller.news.tick);
    CHECK(teller.news.saw);
  }
}

TEST_CASE("Phase 53: what both know already, or is long past, is not told", "[zone][town]") {
  City city("emberhold");
  Pair pair(city, "emberhold_townsman", "emberhold_gardener");
  const auto gossip_said = [&](const MobEntity::News& a, const MobEntity::News& b) {
    REQUIRE(pair.bring_together(900.0f));
    pair.one().news = a;
    pair.other().news = b;
    city.sink.clear();
    const std::vector<Line> said = follow_talk(city, pair);
    REQUIRE(said.size() == 6);
    const MobEntity& s = *city.zone.find_mob(said[2].speaker);
    return one_of(said[2].text, barks(s.def->barks).gossip);
  };
  const MobEntity::News fight{true, true, NewsKind::Fight, 77, "an ember rat", {}, city.t, 0, 77};
  MobEntity::News heard = fight;
  heard.saw = false;
  CHECK(gossip_said(fight, heard));  // (both know of it)
  // The same player warned off again, a second time: that is news to one who knows only of the first.
  const MobEntity::News first{true, true, NewsKind::Warned, 4242, "Tamsin", {}, city.t, 77, 1};
  MobEntity::News again = first;
  again.occurred = 2;
  CHECK_FALSE(gossip_said(again, first));
  // Both see the same thing happen after they meet, before the news turn: neither tells the other of it.
  {
    REQUIRE(pair.bring_together(900.0f));
    pair.one().news = {};
    pair.other().news = {};
    bool seen = false;
    city.sink.clear();
    std::vector<Line> said;
    for (int i = 0; i < 20 * 60 && pair.one().chat != ChatStep::None; ++i) {
      city.stand_by(pair.one().pos);
      city.tick();
      const MobEntity& lead = pair.one().chat_leads ? pair.one() : pair.other();
      if (!seen && lead.chat == ChatStep::Talking && lead.chat_line == 1) {  // (greeted, the news turn still to come)
        const MobEntity::News sale{true, true, NewsKind::SoldOut, 99, "Tamsin", "Feast Loaf", city.t, 77, 3};
        pair.one().news = sale;
        pair.other().news = sale;
        seen = true;
      }
      for (const auto& c : city.sink.all<proto::ChatMessage>(city.p))
        if (c.channel == kChatSay && (c.speaker == pair.a || c.speaker == pair.b)) said.push_back({c.speaker, c.text});
      city.sink.clear();
    }
    REQUIRE(seen);
    REQUIRE(said.size() == 6);
    CHECK(one_of(said[2].text, barks(city.zone.find_mob(said[2].speaker)->def->barks).gossip));
  }
  // Twenty minutes and more on, it is old news.
  city.tick(static_cast<int>(content().social.news_seconds * 20.0f) + 20);
  CHECK(gossip_said(fight, {}));
}

TEST_CASE("Phase 53: townsfolk who see a player buy the last of something know it; those out of sight do not", "[zone][town]") {
  City city("emberhold", 100000000);
  const EntityId hawker = living(city.zone, "emberhold_hawker");
  const EntityId near = living(city.zone, "emberhold_townsman");
  const EntityId far = living(city.zone, "emberhold_gardener");
  REQUIRE(hawker != 0);
  REQUIRE(near != 0);
  REQUIRE(far != 0);
  MobEntity& h = *city.zone.find_mob(hawker);
  h.next_shop_tick = kLater;
  // The tray's lines: one with a few left.
  city.stand_by(h.pos);
  city.tick(2);
  city.sink.clear();
  city.zone.vendor_open(city.p, hawker, city.sink);
  const auto w = city.sink.last<proto::VendorWindow>(city.p);
  REQUIRE(w);
  std::string item;
  int left = 0;
  for (const auto& e : w->entries)
    if (!e.buyback && e.stock > 1 && item.empty()) {
      item = e.item_id;
      left = e.stock;
    }
  REQUIRE(!item.empty());
  const ItemDef* d = content().find_item(item);
  REQUIRE(d);
  for (int i = 1; i < left; ++i) city.zone.vendor_buy(city.p, hawker, item, 1, false, city.sink);
  MobEntity& n = *city.zone.find_mob(near);
  MobEntity& f = *city.zone.find_mob(far);
  const auto place = [&]() {
    const Vec3 me = city.zone.find(city.p)->pos;
    n.pos = {me.x - 3.0f, me.y, me.z + 1.0f};
    f.pos = {me.x + 80.0f, me.y, me.z};
    n.news = {};
    f.news = {};
  };
  place();
  city.tick();  // (where they now stand)
  CHECK_FALSE(n.news.known);  // (none of the rest was the last)
  CHECK_FALSE(f.news.known);
  // A third, near too, but on its way home (frightened off by something else): it sees nothing.
  const EntityId homeward = living(city.zone, "emberhold_townswoman");
  REQUIRE(homeward != 0);
  MobEntity& o = *city.zone.find_mob(homeward);
  o.pos = {n.pos.x, n.pos.y, n.pos.z - 1.5f};
  o.news = {};
  city.tick();
  o.frightened = true;
  city.zone.vendor_buy(city.p, hawker, item, 1, false, city.sink);
  REQUIRE(n.news.known);
  CHECK(n.news.kind == NewsKind::SoldOut);
  CHECK(n.news.about == city.p);
  CHECK(n.news.name == "Onlooker");
  CHECK(n.news.ware == d->name);
  CHECK(n.news.saw);
  CHECK(n.news.about_char != 0);
  CHECK_FALSE(f.news.known);
  CHECK_FALSE(o.news.known);
}
