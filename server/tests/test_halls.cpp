// Phase 77: guild halls. The rules (crests, trophies, what stands where), the content and its checks, and over the wire: bought,
// walked into and out of, opened to guests, an upgrade under people's feet, crests on cloaks, trophies, a restart, and hostile traffic.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <functional>
#include <map>

#include <unistd.h>

#include "game/halls.hpp"
#include "server_support.hpp"
#include "zone_support.hpp"

using namespace zt;

namespace {

const HallContent& hc() { return content().halls; }

int told(const wire::Harness& h, const wire::Client& c, const std::string& needle) {
  int n = 0;
  for (const auto& m : h.received<proto::ChatMessage>(c.peer)) n += m.text.find(needle) != std::string::npos ? 1 : 0;
  return n;
}

void make_admin(wire::Harness& h, const std::string& user) {
  wire::Client first(h);
  first.hello();
  REQUIRE(first.tls_login(user, "password123", true).ok);
  h.server->on_disconnect(first.peer);
  h.db.post([user](ef::db::Repository& repo, ef::db::DbWorker&) { REQUIRE(repo.set_account_admin(user, true) == ef::db::DbStatus::Ok); });
}

std::int64_t enter(wire::Harness& h, wire::Client& c, const std::string& user, const std::string& name, bool known = false) {
  c.login(user, "password123", !known);
  c.send(proto::CharCreate{name, "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  const std::uint64_t id = h.last<proto::CharCreateResult>(c.peer)->character.id;
  c.send(proto::EnterWorld{id});
  h.tick(2);
  return static_cast<std::int64_t>(id);
}

PlayerEntity* in(wire::Harness& h, const std::string& zone, std::int64_t who) {
  Zone* z = h.server->zone(zone);
  return z ? z->find_by_char(who) : nullptr;
}

// Stands them by whoever has that role there.
EntityId beside(wire::Harness& h, const std::string& zone, std::int64_t who, const std::string& role) {
  const NpcEntity* npc = nullptr;
  Zone* z = h.server->zone(zone);
  REQUIRE(z);
  z->for_each_npc([&](const NpcEntity& n) { if (n.def->role == role) npc = &n; });
  REQUIRE(npc);
  PlayerEntity* p = in(h, zone, who);
  REQUIRE(p);
  p->pos = {npc->pos.x + 1.5f, npc->pos.y, npc->pos.z};
  return npc->id;
}

ZoneSink& sink_of(wire::Harness& h) { return *h.server; }

const Guild& guild(wire::Harness& h, const std::string& name = "The Iron Vow") {
  const Guild* g = h.server->guilds().by_name(name);
  REQUIRE(g);
  return *g;
}

// Aldric (a game master) leads The Iron Vow; Brenna is a recruit of it; Corin is in no guild. All are in Emberhold.
struct Hall {
  wire::Harness h;
  wire::Client a{h}, b{h}, c{h};
  std::int64_t ia = 0, ib = 0, ic = 0;
  EntityId steward = 0;
  explicit Hall(const std::string& db = ":memory:") : h(200, false, "", 1, db) {
    make_admin(h, "alice");
    ia = enter(h, a, "alice", "Aldric", true);
    ib = enter(h, b, "bobby", "Brenna");
    ic = enter(h, c, "carol", "Corin");
    h.tick(25);
    a.cmd("guildcreate The Iron Vow");
    h.tick(2);
    a.cmd("guildinvite Brenna");
    b.cmd("guildjoin");
    h.tick(2);
    REQUIRE(h.server->guilds().of(ib));
    steward = beside(h, "emberhold", ia, "steward");
    beside(h, "emberhold", ib, "steward");
    beside(h, "emberhold", ic, "steward");
    h.tick(2);
  }
  void act(wire::Client& who, int what, const std::string& arg = "", std::uint32_t value = 0, EntityId npc = 0) {
    who.send(proto::HallAct{static_cast<std::uint8_t>(what), npc ? npc : steward, arg, value});
    h.tick(6);
  }
  void pay(std::uint64_t coin) {
    in(h, "emberhold", ia)->coin = coin;
    const EntityId banker = beside(h, "emberhold", ia, "banker");
    h.tick(2);
    a.send(proto::BankOpen{banker});
    a.send(proto::GuildBankOpen{true});
    a.send(proto::GuildBankCoin{true, coin});
    h.tick(2);
    REQUIRE(guild(h).bank.coin >= coin);
    beside(h, "emberhold", ia, "steward");
    h.tick(2);
  }
  std::string zone_id(int tier) { return "hall:" + std::to_string(guild(h).id) + ":" + std::to_string(tier); }
  proto::HallWindow window(wire::Client& who, EntityId npc = 0) {
    who.send(proto::HallOpen{npc ? npc : steward});
    h.tick(6);
    const auto w = h.last<proto::HallWindow>(who.peer);
    REQUIRE(w);
    return *w;
  }
};

}  // namespace

// ---------------------------------------------------------------- the rules

TEST_CASE("A crest is one number, and only what the lists hold can be sewn", "[halls]") {
  const Crest c{3, 7, 11, 2, 14};
  const std::uint32_t packed = pack_crest(c);
  const Crest back = unpack_crest(packed);
  CHECK(packed != 0);
  CHECK((back.pattern == 3 && back.symbol == 7 && back.field == 11 && back.second == 2 && back.mark == 14));
  CHECK(crest_allowed(hc(), packed));
  CHECK(crest_allowed(hc(), 0));                       // none
  CHECK(pack_crest({}) != 0);                          // the first of everything is still a crest
  CHECK_FALSE(crest_allowed(hc(), packed & 0x7FFFFFFFu));  // not marked as one
  CHECK_FALSE(crest_allowed(hc(), packed | (1u << 25)));   // something in it that means nothing
  CHECK_FALSE(crest_allowed(hc(), pack_crest({hc().patterns, 0, 0, 0, 0})));
  CHECK_FALSE(crest_allowed(hc(), pack_crest({0, hc().symbols, 0, 0, 0})));
  HallContent few = hc();
  few.colours = 4;
  CHECK_FALSE(crest_allowed(few, pack_crest({0, 0, 4, 0, 0})));
  CHECK_FALSE(crest_allowed(few, pack_crest({0, 0, 0, 4, 0})));
  CHECK_FALSE(crest_allowed(few, pack_crest({0, 0, 0, 0, 4})));
}

TEST_CASE("Trophies: one of each, onto the first empty plinth, swapped, put away and filled in again", "[halls]") {
  GuildHall g;
  CHECK(g.win("a", "Aldric", 5, 0));  // no hall yet: put away
  CHECK(g.find("a")->place == 0);
  CHECK_FALSE(g.win("a", "Brenna", 9, 3));
  CHECK(g.find("a")->who == "Aldric");
  g.fill(2);
  CHECK(g.find("a")->place == 1);
  CHECK(g.win("b", "Brenna", 6, 2));
  CHECK(g.find("b")->place == 2);
  CHECK(g.win("c", "Corin", 7, 2));  // nowhere left
  CHECK(g.find("c")->place == 0);
  CHECK(g.stand("c", 1, 2));
  CHECK(g.find("c")->place == 1);
  CHECK(g.find("a")->place == 0);
  CHECK_FALSE(g.stand("c", 3, 2));
  CHECK_FALSE(g.stand("c", -1, 2));
  CHECK_FALSE(g.stand("nothing", 1, 2));
  CHECK(g.find("c")->place == 1);
  CHECK(g.stand("c", 0, 2));
  g.fill(2);
  CHECK(g.find("a")->place == 1);  // (the first won goes first)
  CHECK(g.find("c")->place == 0);
}

TEST_CASE("The halls in the content: each better than the last, with room for the bank and all it is won for", "[halls][content]") {
  REQUIRE(hc().halls.size() == 3);
  CHECK(hc().hall(0) == nullptr);
  CHECK(hc().hall(4) == nullptr);
  CHECK(hc().hall(1)->id == "lodge");
  // The client lays them out the same (client/tests/test_runner.gd PINNED_HALLS). Move a wall, and both change.
  const std::map<std::string, std::uint32_t> pinned = {{"lodge", 2948542986U}, {"great_hall", 4086916673U}, {"keep", 1536497388U}};
  int most = content().social.guild_bank_slots;
  for (const auto& r : content().social.guild_bank_more) most = std::max(most, r.slots);
  for (const HallDef& h : hc().halls) {
    CHECK(most + h.places <= kGuildBankMostPlaces);
    const auto z = hall_zone(h, "hall:9:1", "Somebody's");
    REQUIRE(z);
    INFO(h.id << " layout hash " << z->layout_hash);
    CHECK(z->layout_hash == pinned.at(h.id));
    CHECK(z->id == "hall:9:1");
    CHECK(z->name == "Somebody's");
    CHECK(z->indoors());
    CHECK_FALSE(z->is_dungeon());
    CHECK(z->residents.size() == h.npcs.size());
    CHECK(z->find_entry("in"));
  }
  // What one sees one bumps into: a chest, a barrel, a bench and the shelves of the keep and the lodge.
  const auto solid = [](int tier, float x, float zz) {
    const HallDef* h = hc().hall(tier);
    REQUIRE(h);
    const ZoneDef* d = h->room.get();
    REQUIRE(d);
    return CollisionMap(d->obstacles, d->walls, {}).overlaps(x, zz, 0.1f);
  };
  CHECK(solid(3, -12.3f, -31.2f));
  CHECK(solid(3, 6.9f, -31.9f));
  CHECK(solid(3, 15.0f, -32.7f));
  CHECK(solid(1, -3.4f + 0.8f, 6.2f));
  CHECK_FALSE(solid(1, 0.0f, 9.5f));
  CHECK(hc().trophy_for_mob("nobody") == nullptr);
  for (const TrophyDef& t : hc().trophies) {
    if (t.by_event) CHECK(hc().trophy_for_event(t.event) == &t);
    for (const std::string& m : t.mobs) CHECK(hc().trophy_for_mob(m) == &t);
  }
}

TEST_CASE("What the server refuses in halls.json", "[halls][content]") {
  const auto refused = [](const std::function<void(nlohmann::json&)>& spoil) {
    ContentDocs docs = read_content_docs(EF_CONTENT_DIR);
    spoil(docs.halls);
    try {
      (void)parse_content(docs);
    } catch (const std::exception& e) {
      return std::string(e.what());
    }
    return std::string();
  };
  using J = nlohmann::json;
  const auto has = [&](const std::function<void(J&)>& spoil, const char* what) {
    const std::string e = refused(spoil);
    INFO(what << " in: " << e);
    CHECK(e.find(what) != std::string::npos);
  };
  CHECK(refused([](J&) {}).empty());
  has([](J& d) { d["rules"]["visitors"] = 1; }, "visitors");
  has([](J& d) { d["halls"] = J::array(); }, "halls");
  has([](J& d) { d["halls"][1]["cost"] = 1; }, "must cost more");
  has([](J& d) { d["halls"][2]["places"] = 200; }, "240");
  has([](J& d) { d["halls"][0]["npcs"].erase(0); }, "steward");
  has([](J& d) { d["halls"][0]["zone"]["zone_lines"] = J::array(); }, "hall_exit");
  has([](J& d) { d["halls"][0]["plinths"] = J::array(); }, "plinths");
  has([](J& d) { d["halls"][1]["npcs"][2]["stock"][0]["count"] = 3; }, "runs out");
  has([](J& d) { d["halls"][1]["npcs"][3]["station"] = "kiln"; }, "got 'kiln'");
  has([](J& d) { d["trophies"][0]["mobs"] = J::array({"nobody"}); }, "unknown mob");
  has([](J& d) { d["trophies"][0]["mobs"] = J::array({"field_rat"}); }, "field_rat");
  has([](J& d) { d["trophies"][1]["id"] = d["trophies"][0]["id"]; }, "duplicate");
  has([](J& d) { d["crest"]["symbols"] = J::array(); }, "symbols");
}

// ---------------------------------------------------------------- over the wire

TEST_CASE("A hall is bought by the leader out of the bank, and adds to its places", "[halls][server]") {
  Hall t;
  auto w = t.window(t.a);
  CHECK(w.guild == "The Iron Vow");
  CHECK(w.hall.empty());
  CHECK(w.next == "lodge");
  CHECK((w.leads && w.keeps));
  CHECK_FALSE(w.inside);
  CHECK_FALSE(t.window(t.b).leads);
  CHECK(t.window(t.c).guild.empty());
  t.act(t.a, 0);
  CHECK(told(t.h, t.a, "Your guild has no hall yet") == 1);
  t.act(t.a, 3, "lodge");
  CHECK(told(t.h, t.a, "does not hold the") == 1);
  const HallDef& lodge = *hc().hall(1);
  t.pay(lodge.cost + 7);
  const auto before = t.h.last<proto::GuildBankWindow>(t.a.peer);
  REQUIRE(before);
  CHECK(before->hall_slots == 0);
  t.act(t.b, 3, "lodge");
  CHECK(told(t.h, t.b, "Only the guild's leader") == 1);
  t.act(t.c, 3, "lodge");
  CHECK(told(t.h, t.c, "not in a guild") == 1);
  t.act(t.a, 3, "keep");  // not the next one
  CHECK(guild(t.h).hall.tier == 0);
  t.a.send(proto::HallAct{3, t.steward, "lodge", 0});
  t.act(t.a, 3, "lodge");  // the second click of a double click
  CHECK(guild(t.h).hall.tier == 1);
  CHECK(guild(t.h).bank.coin == 7);
  CHECK(guild(t.h).bank.log.back().kind == GuildBankKind::Hall);
  CHECK(told(t.h, t.b, "has bought the guild a hall") == 1);
  CHECK(t.h.last<proto::GuildInfo>(t.b.peer)->hall == "lodge");
  const EntityId banker = beside(t.h, "emberhold", t.ia, "banker");
  t.h.tick(2);
  t.a.send(proto::BankOpen{banker});
  t.a.send(proto::GuildBankOpen{true});
  t.h.tick(2);
  const auto after = t.h.last<proto::GuildBankWindow>(t.a.peer);
  CHECK(after->slots == before->slots + lodge.places);
  CHECK(after->next_slots == before->next_slots + lodge.places);
  CHECK(after->hall_slots == lodge.places);
  // What it buys next at the bank counts the vault too.
  in(t.h, "emberhold", t.ia)->coin = after->next_cost;
  t.a.send(proto::GuildBankCoin{true, after->next_cost});
  t.a.send(proto::GuildBankRoom{static_cast<std::uint8_t>(before->next_slots)});  // (an old window)
  t.h.tick(2);
  CHECK(guild(t.h).bank.rooms == 0);
  t.a.send(proto::GuildBankRoom{static_cast<std::uint8_t>(after->next_slots)});
  t.h.tick(2);
  CHECK(guild(t.h).bank.rooms == 1);
}

TEST_CASE("In and out of a hall: from the city and back to it, by the door, by asking, and by logging out", "[halls][server]") {
  Hall t;
  t.a.cmd("gm hall set 1");
  t.h.tick(2);
  const Vec3 stood = in(t.h, "emberhold", t.ib)->pos;
  t.act(t.b, 0);
  t.h.tick(10);
  PlayerEntity* b = in(t.h, t.zone_id(1), t.ib);
  REQUIRE(b);
  const auto r = t.h.last<proto::EnterWorldResult>(t.b.peer);
  CHECK(r->hall == "lodge");
  CHECK(r->zone_name.find("The Iron Vow") != std::string::npos);
  CHECK(t.h.last<proto::HallState>(t.b.peer)->guild == "The Iron Vow");
  t.b.cmd("hall");
  t.h.tick(2);
  CHECK(told(t.h, t.b, "You are in it.") == 1);
  // Its banker banks, and its steward knows where they are.
  const EntityId inside = beside(t.h, t.zone_id(1), t.ib, "steward");
  t.h.tick(2);
  CHECK(t.window(t.b, inside).inside);
  // Out by the door.
  const HallDef* lodge = hc().hall(1);
  REQUIRE((lodge && lodge->room));
  const ZoneLineDef out = lodge->room->zone_lines.front();
  b->pos = {out.x, b->pos.y, out.z};
  t.h.tick(15);
  b = in(t.h, "emberhold", t.ib);
  REQUIRE(b);
  CHECK(std::hypot(b->pos.x - stood.x, b->pos.z - stood.z) < 1.0f);
  CHECK(t.h.last<proto::EnterWorldResult>(t.b.peer)->hall.empty());
  // By asking.
  t.b.cmd("hall leave");
  t.h.tick(2);
  CHECK(told(t.h, t.b, "You are not in a home or a guild hall.") == 1);
  t.b.cmd("hall");
  t.h.tick(10);
  REQUIRE(in(t.h, t.zone_id(1), t.ib));
  t.act(t.b, 2);
  t.h.tick(10);
  CHECK(in(t.h, "emberhold", t.ib));
  // Logged out inside: back in the city.
  t.b.cmd("hall");
  t.h.tick(10);
  REQUIRE(in(t.h, t.zone_id(1), t.ib));
  t.h.server->on_disconnect(t.b.peer);
  t.h.tick(20 * 40);
  wire::Client again(t.h);
  again.login("bobby", "password123", false);
  again.send(proto::EnterWorld{static_cast<std::uint64_t>(t.ib)});
  t.h.tick(3);
  CHECK(in(t.h, "emberhold", t.ib));
  // Nobody is in it: after a while it is put away.
  t.h.tick(20 * (static_cast<int>(hc().rules.empty_seconds) + 3));
  CHECK(t.h.server->zone(t.zone_id(1)) == nullptr);
}

TEST_CASE("Guests come in while the doors are open, and are shown out when they shut", "[halls][server]") {
  Hall t;
  t.pay(5000);
  t.a.cmd("gm hall set 1");
  t.h.tick(2);
  t.act(t.c, 0);
  CHECK(told(t.h, t.c, "not in a guild") == 1);
  t.act(t.c, 1, "The Iron Vow");
  CHECK(told(t.h, t.c, "are shut to all but its members") == 1);
  t.act(t.c, 1, "Nobody At All");
  CHECK(told(t.h, t.c, "There is no guild of that name.") == 1);
  t.act(t.b, 4, "", 1);
  CHECK(told(t.h, t.b, "may not see to the hall") == 1);
  t.act(t.a, 4, "", 1);
  CHECK(guild(t.h).hall.open);
  const auto w = t.window(t.c);
  REQUIRE(w.guests.size() == 1);
  CHECK(w.guests[0].guild == "The Iron Vow");
  t.act(t.c, 1, "the iron vow");
  t.h.tick(10);
  REQUIRE(in(t.h, t.zone_id(1), t.ic));
  CHECK(t.window(t.a).guests.empty());  // (one's own is not among them)
  // The banker in there shows a guest nothing of the host's, whether they are in no guild or in one of their own.
  const std::string hall = t.zone_id(1);
  const std::uint64_t had = guild(t.h).bank.coin;
  const EntityId banker = beside(t.h, hall, t.ic, "banker");
  const auto try_bank = [&] {
    t.h.tick(2);
    t.c.send(proto::BankOpen{banker});
    t.c.send(proto::GuildBankOpen{true});
    t.c.send(proto::GuildBankCoin{false, 1});
    t.h.tick(4);
  };
  REQUIRE(had >= 5000);
  try_bank();
  if (const auto none = t.h.last<proto::GuildBankWindow>(t.c.peer)) CHECK((none->guild_id == 0 && none->coin == 0 && none->items.empty()));
  CHECK(guild(t.h).bank.coin == had);
  t.c.cmd("guildcreate Lantern Watch");
  try_bank();
  const auto own = t.h.last<proto::GuildBankWindow>(t.c.peer);
  REQUIRE(own);
  CHECK((own->guild_id == guild(t.h, "Lantern Watch").id && own->coin == 0 && own->hall_slots == 0));
  CHECK(guild(t.h).bank.coin == had);
  t.act(t.a, 4, "", 0);
  t.h.tick(40);
  CHECK(told(t.h, t.c, "You are shown out") == 1);
  CHECK(in(t.h, "emberhold", t.ic));
  // Somebody who is out of the guild is no longer let stay either.
  t.act(t.b, 0);
  t.h.tick(10);
  REQUIRE(in(t.h, t.zone_id(1), t.ib));
  t.a.cmd("guildkick Brenna");
  t.h.tick(40);
  CHECK(in(t.h, "emberhold", t.ib));
  CHECK(in(t.h, "emberhold", t.ib)->guild_tag.empty());
}

TEST_CASE("No more people in a hall than there is room for", "[halls][server]") {
  Hall t;
  t.h.content.halls.rules.visitors = 1;
  t.a.cmd("gm hall set 1");
  t.h.tick(2);
  t.act(t.a, 0);
  t.act(t.b, 0);
  CHECK(told(t.h, t.b, "as many in there as there is room for") == 1);
  CHECK(in(t.h, "emberhold", t.ib));
  // Nor by slipping into a new hall before those in the old one have been moved over.
  t.a.cmd("gm hall set 2");
  t.act(t.b, 0);
  t.h.tick(60);
  CHECK(in(t.h, "emberhold", t.ib));
  CHECK(in(t.h, t.zone_id(2), t.ia));
}

TEST_CASE("A better hall is bought while people are in the old one: they are in the new one", "[halls][server]") {
  Hall t;
  t.a.cmd("gm hall set 1");
  t.h.tick(2);
  t.pay(hc().hall(2)->cost);
  const Vec3 stood = in(t.h, "emberhold", t.ib)->pos;
  t.act(t.b, 0);
  t.h.tick(10);
  REQUIRE(in(t.h, t.zone_id(1), t.ib));
  const std::string old = t.zone_id(1);
  t.act(t.a, 3, "great_hall");
  t.h.tick(60);
  CHECK(guild(t.h).hall.tier == 2);
  REQUIRE(in(t.h, t.zone_id(2), t.ib));
  CHECK(t.h.server->zone(old) == nullptr);
  CHECK(t.h.last<proto::EnterWorldResult>(t.b.peer)->hall == "great_hall");
  t.b.cmd("hall leave");
  t.h.tick(10);
  PlayerEntity* b = in(t.h, "emberhold", t.ib);  // where they first went in
  REQUIRE(b);
  CHECK(std::hypot(b->pos.x - stood.x, b->pos.z - stood.z) < 1.0f);
}

TEST_CASE("A hall that is taken away again shows everybody out", "[halls][server]") {
  Hall t;
  t.a.cmd("gm hall set 1");
  t.h.tick(2);
  t.act(t.b, 0);
  t.h.tick(10);
  const std::string id = t.zone_id(1);
  REQUIRE(in(t.h, id, t.ib));
  t.a.cmd("gm hall set 0");
  t.h.tick(60);
  CHECK(guild(t.h).hall.tier == 0);
  CHECK(in(t.h, "emberhold", t.ib));
  CHECK(told(t.h, t.b, "nobody's any more") == 1);
  CHECK(t.h.server->zone(id) == nullptr);
}

TEST_CASE("A guild that ends takes its hall along, and whoever is in it stands outside", "[halls][server]") {
  Hall t;
  t.a.cmd("gm hall set 1");
  t.h.tick(2);
  t.act(t.a, 4, "", 1);
  t.act(t.c, 1, "The Iron Vow");
  t.h.tick(10);
  const std::string id = t.zone_id(1);
  REQUIRE(in(t.h, id, t.ic));
  t.a.cmd("guilddisband");
  t.h.tick(60);
  REQUIRE(t.h.server->guilds().by_name("The Iron Vow") == nullptr);
  CHECK(in(t.h, "emberhold", t.ic));
  CHECK(told(t.h, t.c, "nobody's any more") == 1);
  CHECK(t.h.server->zone(id) == nullptr);
}

TEST_CASE("What lies in a hall that is put away lies by its owner's door", "[halls][server]") {
  const auto path = std::filesystem::temp_directory_path() / ("emberfall_test_hall_corpse_" + std::to_string(::getpid()) + ".db");
  std::filesystem::remove(path);
  {
    Hall t(path.string());
    t.a.cmd("gm hall set 1");
    t.h.tick(2);
    t.act(t.b, 0);
    t.h.tick(10);
    Zone* z = t.h.server->zone(t.zone_id(1));
    REQUIRE(z);
    CorpseInit c;
    c.db_id = 77;
    c.owner_char_id = t.ib;
    c.owner_name = "Brenna";
    c.level = 1;
    c.coin = 5;
    c.seconds_left = 3000.0f;
    z->add_corpse(c);
    t.b.cmd("hall leave");
    t.h.tick(20 * (static_cast<int>(hc().rules.empty_seconds) + 3));
    REQUIRE(t.h.server->zone(t.zone_id(1)) == nullptr);
    CHECK(t.h.server->zone("emberhold")->has_player_corpses());
  }
  // And is stored as lying there: nothing had stored this one before.
  ef::db::SqliteRepository repo(path.string());
  const auto stored = repo.load_corpses(0);
  REQUIRE(stored);
  REQUIRE(stored->size() == 1);
  CHECK((stored->front().zone == "emberhold" && stored->front().owner_name == "Brenna" && stored->front().coin == 5));
  std::filesystem::remove(path);
}

TEST_CASE("A crest is given by those who may, and everybody sees it", "[halls][server]") {
  Hall t;
  const std::uint32_t crest = pack_crest({2, 5, 1, 9, 3});
  t.act(t.b, 5, "", crest);
  CHECK(told(t.h, t.b, "may not see to the hall") == 1);
  t.act(t.a, 5, "", 0x7FFFFFFFu);
  t.act(t.a, 5, "", 0xFFFFFFFFu);
  CHECK(told(t.h, t.a, "Nobody could sew that.") == 2);
  t.act(t.a, 5, "", crest);  // (no hall is needed for one)
  CHECK(guild(t.h).hall.crest == crest);
  CHECK(in(t.h, "emberhold", t.ib)->guild_crest == crest);
  t.h.tick(20);  // (the guild's news goes out once a second)
  CHECK(t.h.last<proto::GuildInfo>(t.b.peer)->crest == crest);
  // Corin, who stands by, sees it on both of them.
  int seen = 0;
  for (const auto& m : t.h.received<proto::EntityCrest>(t.c.peer)) seen += m.crest == crest ? 1 : 0;
  CHECK(seen == 2);
  // Somewhere else, their own is said again at once: their client starts anew there.
  t.a.cmd("gm hall set 1");
  t.h.tick(6);
  t.act(t.b, 0);
  const auto own = t.h.last<proto::EntityCrest>(t.b.peer);
  REQUIRE(own);
  CHECK(own->crest == crest);
  CHECK(own->entity_id == in(t.h, t.zone_id(1), t.ib)->id);
  t.b.cmd("hall leave");
  t.h.tick(6);
  // Out of the guild, it is off their cloak.
  t.a.cmd("guildkick Brenna");
  t.h.tick(6);
  CHECK(in(t.h, "emberhold", t.ib)->guild_crest == 0);
  // Somebody who comes later sees it as they first see them.
  wire::Client d(t.h);
  const std::int64_t id = enter(t.h, d, "doran", "Doran");
  beside(t.h, "emberhold", id, "steward");
  t.h.tick(15);
  bool found = false;
  for (const auto& s : t.h.received<proto::EntitySpawn>(d.peer)) found = found || (s.name == "Aldric" && s.crest == crest);
  CHECK(found);
  t.act(t.a, 5, "", 0);
  CHECK(guild(t.h).hall.crest == 0);
}

TEST_CASE("Trophies are won by what is slain, stand in the hall, and are moved about by those who may", "[halls][server]") {
  Hall t;
  const TrophyDef* won = nullptr;
  for (const TrophyDef& d : hc().trophies)
    if (!won && !d.mobs.empty()) won = &d;
  REQUIRE(won);
  PlayerEntity* b = in(t.h, "emberhold", t.ib);
  sink_of(t.h).zone_trophy_won(*b, *won);
  sink_of(t.h).zone_trophy_won(*in(t.h, "emberhold", t.ia), *won);  // a second is none
  sink_of(t.h).zone_trophy_won(*in(t.h, "emberhold", t.ic), *won);  // nobody's
  t.h.tick(2);
  CHECK(told(t.h, t.a, "has won the guild a trophy") == 1);
  REQUIRE(guild(t.h).hall.trophies.size() == 1);
  CHECK(guild(t.h).hall.trophies[0].who == "Brenna");
  CHECK(guild(t.h).hall.trophies[0].place == 0);
  t.act(t.a, 6, won->id, 1);
  CHECK(told(t.h, t.a, "Your guild has no hall yet") == 1);
  t.a.cmd("gm hall set 1");
  t.h.tick(2);
  CHECK(guild(t.h).hall.trophies[0].place == 1);  // a new hall is not empty of what was won before
  t.act(t.b, 0);
  t.h.tick(10);
  REQUIRE(t.h.last<proto::HallState>(t.b.peer)->trophies.size() == 1);
  t.act(t.a, 6, won->id, 3);
  CHECK(guild(t.h).hall.trophies[0].place == 3);
  CHECK(t.h.last<proto::HallState>(t.b.peer)->trophies.at(0).place == 3);
  t.act(t.a, 6, won->id, 200);
  t.act(t.a, 6, "nothing", 1);
  CHECK(told(t.h, t.a, "That cannot stand there.") == 2);
  t.act(t.a, 6, won->id, 0);
  CHECK(t.h.last<proto::HallState>(t.b.peer)->trophies.empty());
  t.a.cmd("gm hall trophy all");
  t.h.tick(2);
  CHECK(guild(t.h).hall.trophies.size() == hc().trophies.size());
  t.act(t.b, 6, won->id, 1);
  CHECK(told(t.h, t.b, "There is no hall-steward within reach.") == 1);  // (they are in the hall, not by the city's)
}

TEST_CASE("Slaying a boss wins its trophy for the guilds of all who had a share in it", "[halls][zone]") {
  struct Sink final : RecordingSink {
    std::vector<std::pair<std::int64_t, std::string>> won;
    void zone_trophy_won(const PlayerEntity& p, const TrophyDef& t) override { won.emplace_back(p.char_id, t.id); }
  };
  const TrophyDef* first = nullptr;
  for (const TrophyDef& d : hc().trophies)
    if (!first && !d.mobs.empty()) first = &d;
  REQUIRE(first);
  Zone zone(test_zone(), content(), kDt, 3);
  Sink sink;
  ZonePlayerInit init = at(0, 0, "Slayer", 60);
  const std::int64_t me = init.char_id;
  const EntityId p = zone.add_player(init);
  ZonePlayerInit other = at(0, 1.0f, "Helper", 60);  // of the same group
  other.char_id = me + 1;
  zone.add_player(other);
  ZonePlayerInit idle = at(3.0f, 1.0f, "Onlooker", 60);  // not of it: no share, no trophy
  idle.char_id = me + 2;
  zone.add_player(idle);
  GroupRegistry reg;
  REQUIRE(reg.invite(me, "Slayer", me + 1, 1e9).ok());
  REQUIRE(reg.accept(me + 1, "Helper").ok());
  zone.set_groups(&reg);
  const EntityId m = zone.spawn_mob(mob(first->mobs.front().c_str()), {1.5f, 0, 0});
  std::uint32_t t = 0;
  zone.tick(++t, sink);
  zone.set_target(p, m, sink);
  zone.set_auto_attack(p, true, sink);
  for (int i = 0; i < 3000 && zone.find_mob(m) && zone.find_mob(m)->alive(); ++i) {
    zone.find(p)->hp = zone.find(p)->stats.max_hp;
    zone.find_mob(m)->hp = 1;
    zone.tick(++t, sink);
  }
  std::sort(sink.won.begin(), sink.won.end());
  REQUIRE(sink.won.size() == 2);
  CHECK(sink.won[0] == std::pair{me, first->id});
  CHECK(sink.won[1] == std::pair{me + 1, first->id});
}

TEST_CASE("A guild's hall, crest and trophies are there after a restart", "[halls][server][db]") {
  const auto path = std::filesystem::temp_directory_path() / ("emberfall_test_halls_" + std::to_string(::getpid()) + ".db");
  std::filesystem::remove(path);
  const std::uint32_t crest = pack_crest({1, 2, 3, 4, 5});
  std::vector<GuildTrophy> had;
  {
    Hall t(path.string());
    t.a.cmd("gm hall set 2");
    t.a.cmd("gm hall trophy all");
    t.h.tick(2);
    t.act(t.a, 4, "", 1);
    t.act(t.a, 5, "", crest);
    had = guild(t.h).hall.trophies;
    t.h.server->shutdown("bye");
  }
  {
    wire::Harness h(200, false, "", 1, path.string());
    h.tick(3);
    const GuildHall& g = guild(h).hall;
    CHECK(g.tier == 2);
    CHECK(g.open);
    CHECK(g.crest == crest);
    REQUIRE(g.trophies.size() == had.size());
    for (const GuildTrophy& x : had) {
      const GuildTrophy* y = g.find(x.id);
      REQUIRE(y);
      CHECK(*y == x);
    }
  }
  std::filesystem::remove(path);
}

TEST_CASE("Nonsense sent about halls changes nothing", "[halls][server]") {
  Hall t;
  for (int act = 0; act < 256; act += act < 8 ? 1 : 31) {
    t.a.send(proto::HallAct{static_cast<std::uint8_t>(act), 0xFFFFFFFFu, std::string(24, 'x'), 0xFFFFFFFFu});
    t.a.send(proto::HallAct{static_cast<std::uint8_t>(act), t.steward, std::string(24, 'x'), 0xFFFFFFFFu});
    t.h.tick(10);
  }
  t.a.send(proto::HallOpen{0});
  t.h.tick(10);
  CHECK(guild(t.h).hall.tier == 0);
  CHECK_FALSE(guild(t.h).hall.open);
  CHECK(guild(t.h).hall.crest == 0);
  // Before entering the world, and a hall that is far away.
  wire::Client d(t.h);
  d.login("doran", "password123", true);
  d.send(proto::HallAct{0, 1, "", 0});
  d.send(proto::HallOpen{1});
  t.h.tick(2);
  in(t.h, "emberhold", t.ia)->pos.x += 40.0f;
  t.h.tick(10);
  const auto before = t.h.received<proto::HallWindow>(t.a.peer).size();
  t.a.send(proto::HallOpen{t.steward});
  t.h.tick(2);
  CHECK(t.h.received<proto::HallWindow>(t.a.peer).size() == before);
  t.b.cmd("gm hall set 3");
  t.h.tick(2);
  CHECK(guild(t.h).hall.tier == 0);
}
