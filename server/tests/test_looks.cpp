// Phase 75: looks. The numbers they are kept as, what is on offer to whom, what a barber asks, and in the world: who sees
// them, what an illusion hides, and a visit to the barber.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <functional>

#include "game/looks.hpp"
#include "server_support.hpp"
#include "zone_support.hpp"

namespace {

using namespace ef::game;
namespace proto = ef::proto;

const LooksContent& looks() { return zt::content().looks; }

std::uint32_t with(LookPart part, int v) {
  Look l{};
  l[static_cast<std::size_t>(part)] = static_cast<std::uint8_t>(v);
  return pack_look(l);
}

}  // namespace

TEST_CASE("a look is packed four bits to a part", "[looks][rules]") {
  const Look l{1, 2, 3, 4, 5, 6, 15};
  CHECK(pack_look(l) == 0x0F654321u);
  CHECK(unpack_look(0x0F654321u) == l);
  CHECK(pack_look(Look{}) == 0u);
  CHECK(unpack_look(0xF0000000u) == Look{});  // (the last four bits are nobody's)
}

TEST_CASE("only what a people has to choose from is allowed", "[looks][content]") {
  REQUIRE(looks().peoples.size() == zt::content().races.size() * 2);
  CHECK(look_allowed(looks(), "highlander", 1, 0));
  CHECK(look_allowed(looks(), "no_such_race", 1, 0));  // (0 is what anyone looks like)
  CHECK_FALSE(look_allowed(looks(), "no_such_race", 1, 1));
  CHECK_FALSE(look_allowed(looks(), "highlander", 1, 0x10000000u));
  for (const auto& p : looks().peoples)
    for (std::size_t i = 0; i < kLookParts; ++i) {
      const auto part = static_cast<LookPart>(i);
      if (p.count[i] > 1) CHECK(look_allowed(looks(), p.race, p.gender, with(part, p.count[i] - 1)));
      if (p.count[i] < kMostLooks) CHECK_FALSE(look_allowed(looks(), p.race, p.gender, with(part, std::max(1, p.count[i]))));
    }
  CHECK_FALSE(look_allowed(looks(), "deepkin", 0, with(LookPart::Beard, 1)));  // no women's beards
  CHECK(look_allowed(looks(), "deepkin", 1, with(LookPart::Beard, 1)));
}

TEST_CASE("a barber asks by the level, and never too little", "[looks][rules]") {
  LooksContent c;
  c.coin_per_level = 50;
  c.coin_least = 100;
  CHECK(restyle_cost(c, 1) == 100);
  CHECK(restyle_cost(c, 2) == 100);
  CHECK(restyle_cost(c, 60) == 3000);
  CHECK(restyle_cost(c, -4) == 100);
}

TEST_CASE("looks.json is checked when it is read", "[looks][content]") {
  const auto docs = read_content_docs(EF_CONTENT_DIR);
  const auto fails = [&](const std::function<void(nlohmann::json&)>& change, const std::string& says) {
    ContentDocs d = docs;
    change(d.looks);
    try {
      parse_content(d);
    } catch (const ContentError& e) {
      return std::string(e.what()).find(says) != std::string::npos;
    }
    return false;
  };
  CHECK(fails([](nlohmann::json& j) { j.erase("peoples"); }, "'peoples' must be an object"));
  CHECK(fails([](nlohmann::json& j) { j["peoples"] = nlohmann::json::object(); }, "'peoples' is empty"));
  CHECK(fails([](nlohmann::json& j) { j.erase("restyle"); }, "missing 'restyle'"));
  CHECK(fails([](nlohmann::json& j) { j["restyle"]["coin_least"] = -1; }, "coin must be 0..1000000"));
  CHECK(fails([](nlohmann::json& j) { j["peoples"].erase("vaelith_male"); }, "race 'vaelith': no male looks"));
  CHECK(fails([](nlohmann::json& j) { j["peoples"]["vaelith_child"] = j["peoples"]["vaelith_male"]; }, "must be named <race>_female"));
  CHECK(fails([](nlohmann::json& j) { j["peoples"]["troll_male"] = j["peoples"]["vaelith_male"]; }, "unknown race 'troll'"));
  CHECK(fails([](nlohmann::json& j) { j["peoples"]["vaelith_male"]["faces"] = 17; }, "'faces' must hold 1..16"));
  CHECK(fails([](nlohmann::json& j) { j["peoples"]["vaelith_male"]["skin"] = nlohmann::json::array(); }, "'skin' must hold 1..16"));
  CHECK(fails([](nlohmann::json& j) { j["peoples"]["vaelith_male"]["skin"] = 4; }, "'skin' must be a list"));
  CHECK(fails([](nlohmann::json& j) { j["peoples"]["vaelith_male"]["skin"][0] = 4; }, "must be two texts"));
  ContentDocs d = docs;
  d.companions["people"][0]["look"] = {15, 0, 0, 0, 0, 0, 0};
  CHECK_THROWS_AS(parse_content(d), ContentError);
  d.companions["people"][0]["look"] = {1, 0};
  CHECK_THROWS_AS(parse_content(d), ContentError);
}

TEST_CASE("a look is chosen at creation, checked, kept and seen by others", "[looks][server]") {
  wire::Harness h;
  wire::Client a(h);
  a.login("looks_a");
  const std::uint32_t look = pack_look({2, 3, 1, 1, 4, 5, 3});
  a.send(proto::CharCreate{"Wigless", "highlander", "warrior", "emberhold", 1, with(LookPart::Face, 15)});
  h.tick();
  CHECK_FALSE(h.last<proto::CharCreateResult>(a.peer)->ok);
  a.send(proto::CharCreate{"Bearded", "highlander", "warrior", "emberhold", 0, look});  // a woman's beard
  h.tick();
  CHECK_FALSE(h.last<proto::CharCreateResult>(a.peer)->ok);
  a.send(proto::CharCreate{"Fairface", "highlander", "warrior", "emberhold", 1, look});
  h.tick();
  const auto made = h.last<proto::CharCreateResult>(a.peer);
  REQUIRE(made->ok);
  CHECK(made->character.look == look);
  CHECK(h.last<proto::CharList>(a.peer)->characters.at(0).look == look);
  a.send(proto::EnterWorld{made->character.id});
  h.tick();
  REQUIRE(h.last<proto::EnterWorldResult>(a.peer)->ok);
  wire::Client b(h);
  b.login_and_enter("looks_b", "Plainface");
  h.tick();
  bool saw = false;
  for (const auto& sp : h.received<proto::EntitySpawn>(b.peer))
    if (sp.name == "Fairface") {
      saw = true;
      CHECK(sp.look == look);
    }
  CHECK(saw);
  for (const auto& sp : h.received<proto::EntitySpawn>(a.peer))
    if (sp.name == "Plainface") CHECK(sp.look == 0);
}

namespace {

// A customer at the barber's in Emberhold, and somebody looking on.
struct Shop {
  Zone zone{*zt::content().find_zone("emberhold"), zt::content(), zt::kDt, 75};
  zt::RecordingSink sink;
  std::uint32_t t = 0;
  EntityId me = 0;
  EntityId other = 0;
  EntityId barber = 0;

  explicit Shop(int free, std::uint64_t coin, int level = 10) {
    const auto person = [&](const char* name, float x) {
      auto init = zt::at(x, 43.5f, name, level);
      init.gender = 1;
      init.bind_zone = "emberhold";
      init.free_restyles = free;
      return zone.add_player(init);
    };
    me = person("Customer", -4.0f);
    other = person("Onlooker", -2.0f);
    p().coin = coin;
    run(3);
    for (const auto& s : sink.all<proto::EntitySpawn>(me))
      if (s.class_id == "barber") barber = s.entity_id;
    REQUIRE(barber != 0);
  }
  void run(int n) {
    for (int i = 0; i < n; ++i) zone.tick(++t, sink);
  }
  PlayerEntity& p() { return *zone.find(me); }
};

}  // namespace

TEST_CASE("a barber's first visit is free for those who never had the choice, and the next costs coin", "[looks][zone]") {
  Shop s(1, 1000);
  s.zone.barber_open(s.me, s.barber, s.sink);
  auto w = s.sink.last<proto::BarberWindow>(s.me);
  REQUIRE(w);
  CHECK(w->free == 1);
  CHECK(w->cost == 500);
  CHECK(w->look == 0);
  CHECK_FALSE(w->text.empty());

  const std::uint32_t first = with(LookPart::Hair, 2);
  s.zone.barber_restyle(s.me, s.barber, first, 0, s.sink);
  CHECK(s.p().look == first);
  CHECK(s.p().coin == 1000);
  CHECK(s.p().free_restyles == 0);
  CHECK(s.p().save_dirty);
  for (const EntityId who : {s.me, s.other}) {
    const auto told = s.sink.last<proto::EntityLook>(who);
    REQUIRE(told);
    CHECK(told->entity_id == s.me);
    CHECK(told->look == first);
  }
  w = s.sink.last<proto::BarberWindow>(s.me);
  CHECK(w->free == 0);
  CHECK(w->look == first);

  // The window still said "free": nothing is taken, and the price is told again.
  const std::uint32_t second = with(LookPart::Beard, 3);
  s.sink.clear();
  s.zone.barber_restyle(s.me, s.barber, second, 0, s.sink);
  CHECK(s.p().look == first);
  CHECK(s.p().coin == 1000);
  CHECK(s.sink.last<proto::BarberWindow>(s.me));
  s.zone.barber_restyle(s.me, s.barber, second, 500, s.sink);
  CHECK(s.p().look == second);
  CHECK(s.p().coin == 500);
}

TEST_CASE("a barber turns away what cannot be", "[looks][zone]") {
  Shop s(0, 499);
  const std::uint32_t look = with(LookPart::Face, 1);
  const auto refused = [&](EntityId npc, std::uint32_t l, std::uint64_t cost, const char* says) {
    s.sink.clear();
    const auto coin = s.p().coin;
    s.zone.barber_restyle(s.me, npc, l, cost, s.sink);
    return s.p().look == 0 && s.p().coin == coin && s.sink.chat_count(s.me, says) == 1;
  };
  CHECK(refused(s.barber, look, 500, "you do not have"));
  s.p().coin = 100000;
  CHECK(refused(s.barber, 0, 500, "like that already"));
  CHECK(refused(s.barber, with(LookPart::Face, 15), 500, "beyond any barber"));
  CHECK(refused(s.barber, 0xF0000000u, 500, "beyond any barber"));
  CHECK(refused(s.other, look, 500, "too far away"));
  CHECK(refused(424242, look, 500, "too far away"));
  s.p().pos.x += 40.0f;
  CHECK(refused(s.barber, look, 500, "too far away"));
  s.sink.clear();
  s.zone.barber_open(s.me, s.barber, s.sink);
  CHECK_FALSE(s.sink.last<proto::BarberWindow>(s.me));
  s.p().pos.x -= 40.0f;
  s.p().dead = true;
  CHECK(refused(s.barber, look, 500, "You are dead."));
  s.p().dead = false;
  ActiveBuff mask;
  mask.illusion = "vaelith";
  mask.expires_tick = mask.illusion_expires = s.zone.now() + 1000;
  s.p().buffs.push_back(mask);
  CHECK(refused(s.barber, look, 500, "not your own face"));
  s.p().buffs.clear();
  s.zone.barber_restyle(s.me, s.barber, look, 500, s.sink);
  CHECK(s.p().look == look);
  s.zone.barber_open(4242, s.barber, s.sink);  // (nobody)
  s.zone.barber_restyle(4242, s.barber, look, 500, s.sink);
}

TEST_CASE("masks show, unless they are hidden with the helmet", "[looks][zone]") {
  Zone zone(zt::test_zone(), zt::content(), zt::kDt, 75);
  zt::RecordingSink sink;
  const EntityId me = zone.add_player(zt::geared(zt::at(0, 0, "Masked", 20)));
  const EntityId other = zone.add_player(zt::at(3, 0, "Onlooker", 20));
  std::uint32_t t = 0;
  const auto run = [&] { for (int i = 0; i < 3; ++i) zone.tick(++t, sink); };
  run();
  const auto spawns = sink.all<proto::EntitySpawn>(other);
  const auto it = std::find_if(spawns.begin(), spawns.end(), [&](const auto& s) { return s.entity_id == me; });
  REQUIRE(it != spawns.end());
  CHECK_FALSE(it->face.empty());
  zone.show_helmet(me, false, sink);
  run();
  auto worn = sink.last<proto::EntityEquipment>(other);
  REQUIRE(worn);
  CHECK(worn->face.empty());
  zone.show_helmet(me, true, sink);
  run();
  CHECK(sink.last<proto::EntityEquipment>(other)->face == it->face);
}
