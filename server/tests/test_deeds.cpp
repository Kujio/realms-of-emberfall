// Phase 63: deeds. The record (counting, places, how it is saved) and how far along each kind of deed is.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <set>

#include <nlohmann/json.hpp>

#include "game/deeds.hpp"
#include "game/quests.hpp"
#include "zone_support.hpp"

using namespace zt;

TEST_CASE("deeds: the record counts, and never too far", "[deeds]") {
  DeedRecord r;
  CHECK(r.empty());
  r.add(tally::kKill);
  r.add(tally::kKill, 4);
  r.add("kill:undead", 2);
  r.add("", 3);
  r.add(tally::kCraft, 0);
  r.add(tally::kCraft, -5);
  CHECK(r.count(tally::kKill) == 5);
  CHECK(r.count("kill:undead") == 2);
  CHECK(r.count(tally::kCraft) == 0);
  r.add(tally::kKill, 2147483647);
  CHECK(r.count(tally::kKill) == DeedRecord::kMostCounted);
  for (std::size_t i = 0; i < DeedRecord::kMaxTallies + 20; ++i) r.add("t" + std::to_string(i));
  CHECK(r.to_json().at("tally").size() == DeedRecord::kMaxTallies);
  CHECK(r.visit("gloomfen"));
  CHECK_FALSE(r.visit("gloomfen"));
  CHECK_FALSE(r.visit(""));
  CHECK(r.been_to("gloomfen"));
}

TEST_CASE("deeds: the record is saved with the quest book, and what is malformed is left out", "[deeds]") {
  QuestBook b;
  CHECK(b.to_json().find("deeds") == std::string::npos);  // (nothing yet: books stay as they were)
  b.deeds().add("kill:undead", 7);
  b.deeds().visit("gloomfen");
  const QuestBook back = QuestBook::from_json(b.to_json());
  CHECK(back.deeds().count("kill:undead") == 7);
  CHECK(back.deeds().been_to("gloomfen"));
  const QuestBook odd = QuestBook::from_json(
      R"({"deeds":{"tally":{"kill":-4,"named":"six","craft":99999999999,"bounty":3.5,"hire":2},"places":["gloomfen",7,"","gloomfen",null]}})");
  CHECK(odd.deeds().count("kill") == 0);
  CHECK(odd.deeds().count("named") == 0);
  CHECK(odd.deeds().count("craft") == DeedRecord::kMostCounted);
  CHECK(odd.deeds().count("bounty") == 0);
  CHECK(odd.deeds().count("hire") == 2);
  CHECK(odd.deeds().to_json().at("places").size() == 1);
  for (const char* text : {R"({"deeds":[]})", R"({"deeds":4})", R"({"deeds":{"tally":[],"places":{}}})"}) CHECK(QuestBook::from_json(text).deeds().empty());
}

TEST_CASE("deeds: how far along one is", "[deeds]") {
  QuestBook b;
  DeedDef kills;
  kills.tally = "kill:undead";
  kills.count = 10;
  CHECK(deed_progress(kills, b, 1).have == 0);
  b.deeds().add("kill:undead", 25);
  CHECK(deed_progress(kills, b, 1).have == 10);  // (never "25 of 10")
  CHECK(deed_progress(kills, b, 1).done());

  DeedDef places;
  places.places = {"gloomfen", "hollowpine"};
  b.deeds().visit("gloomfen");
  CHECK(deed_progress(places, b, 1).have == 1);
  CHECK_FALSE(deed_progress(places, b, 1).done());
  b.deeds().visit("hollowpine");
  CHECK(deed_progress(places, b, 1).done());

  DeedDef bosses;
  bosses.slain = {"mirefang", "the_pale_abbot"};
  b.slay("mirefang");
  CHECK(deed_progress(bosses, b, 1).have == 1);
  CHECK(deed_progress(bosses, b, 1).want == 2);

  DeedDef level;
  level.level = 20;
  CHECK_FALSE(deed_progress(level, b, 19).done());
  CHECK(deed_progress(level, b, 60).have == 20);
  CHECK_FALSE(deed_progress(DeedDef{}, b, 60).done());  // one that asks for nothing is never done
}

TEST_CASE("deeds: the shipped ones can all be told apart, and none is done from the start", "[deeds][content]") {
  std::set<std::string> names;
  REQUIRE(content().deeds.size() >= 40);
  for (const DeedDef& d : content().deeds) {
    CAPTURE(d.id);
    CHECK(names.insert(d.name).second);
    CHECK_FALSE(deed_progress(d, QuestBook{}, 1).done());
  }
  // Every zone of the world but the test zone is part of a journey.
  for (const ZoneDef& z : content().zones) {
    CAPTURE(z.id);
    const bool named = std::any_of(content().deeds.begin(), content().deeds.end(), [&](const DeedDef& d) { return std::find(d.places.begin(), d.places.end(), z.id) != d.places.end(); });
    CHECK(named == (z.kind != "test"));
  }
}

TEST_CASE("deeds: counted in the zone, told once, and listed when asked", "[deeds][zone]") {
  Zone zone(test_zone(), content(), kDt, 63);
  RecordingSink sink;
  std::uint32_t t = 0;
  auto init = at(0, 0, "Doer", 9);
  QuestBook before;
  before.deeds().add("kill", 99);
  before.deeds().add("kill:undead", 400);
  init.quests = before.to_json();
  const EntityId me = zone.add_player(init);
  zone.tick(++t, sink);
  // What was done before is no news.
  CHECK(sink.chat_count(me, "Deed done") == 0);
  PlayerEntity& p = *zone.find(me);
  CHECK(p.quests.deeds().been_to(test_zone().id) == (test_zone().kind != "test"));

  const auto rat = zone.spawn_mob(mob("ember_rat"), {2.0f, 0.0f, 0.0f});
  zone.find_mob(rat)->hp = 1;
  p.target = rat;
  zone.set_auto_attack(me, true, sink);
  for (int i = 0; i < 400 && zone.find_mob(rat) && zone.find_mob(rat)->alive(); ++i) zone.tick(++t, sink);
  zone.tick(++t, sink);
  CHECK(p.quests.deeds().count("kill") == 100);
  CHECK(p.quests.deeds().count("kill:" + mob("ember_rat").body) == 1);
  CHECK(sink.chat_count(me, "Deed done: Blooded") == 1);
  CHECK(p.save_dirty);
  for (int i = 0; i < 40; ++i) zone.tick(++t, sink);
  CHECK(sink.chat_count(me, "Deed done") == 1);

  const auto lists = sink.all<proto::DeedList>(me).size();
  zone.deeds_open(me, sink);
  REQUIRE(sink.all<proto::DeedList>(me).size() == lists + 1);
  const auto list = *sink.last<proto::DeedList>(me);
  REQUIRE(list.deeds.size() == content().deeds.size());
  const auto it = std::find_if(list.deeds.begin(), list.deeds.end(), [](const auto& d) { return d.id == "undead_500"; });
  REQUIRE(it != list.deeds.end());
  CHECK(it->have == 400);
  CHECK(it->want == 500);
  zone.deeds_open(9999, sink);  // (nobody)
}

TEST_CASE("deeds: what their points earn", "[deeds]") {
  const std::vector<DeedMark> marks = {{25, "Spark"}, {100, "Candle"}, {250, "Torch"}};
  CHECK(deed_mark(marks, 0) == 0);
  CHECK(deed_mark(marks, 24) == 0);
  CHECK(deed_mark(marks, 25) == 1);
  CHECK(deed_mark(marks, 249) == 2);
  CHECK(deed_mark(marks, 99999) == 3);
  CHECK(deed_mark({}, 99999) == 0);
  REQUIRE(content().deed_marks.size() == 5);
}

TEST_CASE("deeds: a mark is worn for all to see, and told of once", "[deeds][zone]") {
  Zone zone(test_zone(), content(), kDt, 9);
  RecordingSink sink;
  const EntityId me = zone.add_player(geared(as_class(at(0, 0, "Aldric", 30), "warrior")));
  const EntityId other = zone.add_player(geared(as_class(at(3, 0, "Brenna", 30), "warrior")));
  std::uint32_t t = 0;
  for (int i = 0; i < 5; ++i) zone.tick(++t, sink);
  const auto seen = [&] {
    int mark = -1;
    for (const auto& s : sink.all<proto::EntitySpawn>(other))
      if (s.entity_id == me) mark = s.mark;
    return mark;
  };
  const int before = zone.find(me)->deed_mark;
  CHECK(seen() == before);
  // One earned by arriving is news to those already there as well.
  auto init = geared(as_class(at(1, 1, "Corin", 30), "warrior"));
  const EntityId third = zone.add_player(std::move(init));
  zone.find(third)->quests.deeds().add("kill", 5000);
  zone.find(third)->quests.deeds().add("named", 100);
  for (int i = 0; i < 5; ++i) zone.tick(++t, sink);
  REQUIRE(zone.find(third)->deed_mark > 0);
  int told = -1;
  for (const auto& s : sink.all<proto::EntitySpawn>(other))
    if (s.entity_id == third) told = s.mark;
  CHECK(told == zone.find(third)->deed_mark);
  zone.find(me)->quests.deeds().add("kill", 5000);
  zone.find(me)->quests.deeds().add("named", 100);
  zone.find(me)->quests.deeds().add("event", 50);
  zone.find(me)->deeds_dirty = true;
  for (int i = 0; i < 5; ++i) zone.tick(++t, sink);
  const int now = zone.find(me)->deed_mark;
  CHECK(now > before);
  CHECK(seen() == now);
  CHECK(sink.last<proto::TitleList>(me)->mark == now);
  CHECK(sink.chat_count(me, "earned you a mark") == 1);
  zone.deeds_open(me, sink);
  CHECK(sink.last<proto::DeedList>(me)->marks.size() == content().deed_marks.size());
}
