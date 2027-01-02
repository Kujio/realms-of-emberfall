// Phase 86: homes and furniture. Where a piece may stand (pure), the content and its checks, and over the wire: bought, walked into,
// furnished from a pack, visited, chests, trophies, a larger one, a guild's hall, a restart, a deletion, and hostile traffic.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <numbers>

#include <unistd.h>

#include "game/homes.hpp"
#include "server_support.hpp"
#include "zone_support.hpp"

using namespace zt;

namespace {

const HomeContent& homes() { return content().homes; }

int told(const wire::Harness& h, const wire::Client& c, const std::string& needle) {
  int n = 0;
  for (const auto& m : h.received<proto::ChatMessage>(c.peer)) n += m.text.find(needle) != std::string::npos ? 1 : 0;
  return n;
}

// A room to furnish without a server: the garret (x -5..5, z -6..5; its door at z 5, one comes in at z 3.4).
struct Room {
  const HomeDef& def = *homes().home(1);
  RoomPlan plan = home_plan(def);
  FurnishedRoom r;
  std::vector<Vec3> people;
  std::string why;
  std::uint32_t put(const char* item, float x, float z, int turn = 0) {
    why.clear();
    return plan.place(r, homes(), item, static_cast<int>(std::lround(x * 100)), static_cast<int>(std::lround(z * 100)), turn, people, why) ? r.next - 1 : 0;
  }
  bool move(std::uint32_t uid, float x, float z, int turn = 0) {
    why.clear();
    return plan.move(r, homes(), uid, static_cast<int>(std::lround(x * 100)), static_cast<int>(std::lround(z * 100)), turn, people, why);
  }
};

}  // namespace

// ---------------------------------------------------------------- where things may stand

TEST_CASE("Furniture stands in the room, clear of walls, of the door, of people and of other furniture", "[homes]") {
  Room t;
  CHECK(t.plan.open(t.r, homes(), {}));
  const std::uint32_t table = t.put("plank_table", 0.0f, 0.0f);
  REQUIRE(table);
  CHECK_FALSE(t.put("plank_table", 1.0f, 0.0f));
  CHECK(t.why.find("already") != std::string::npos);
  CHECK(t.put("plank_table", 1.9f, 0.0f));             // side by side
  CHECK_FALSE(t.put("bookshelf", 0.0f, 0.6f, 6));      // turned across it
  CHECK_FALSE(t.put("plank_table", 4.9f, 2.0f));       // in the wall
  CHECK(t.why.find("wall") != std::string::npos);
  CHECK_FALSE(t.put("plank_table", 40.0f, 0.0f));
  CHECK_FALSE(t.put("plank_table", 0.0f, 3.4f));       // right where one comes in
  CHECK(t.why.find("door") != std::string::npos);
  t.people = {{-2.0f, 0.0f, 2.0f}};
  CHECK_FALSE(t.put("round_table", -2.3f, 2.0f));
  CHECK(t.why.find("Somebody") != std::string::npos);
  t.people.clear();
  CHECK_FALSE(t.put("rusty_sword", 0.0f, 2.0f));
  CHECK(t.r.pieces.size() == 2);
  CHECK_FALSE(t.move(99, 0.0f, 0.0f));
  CHECK(t.move(table, -1.0f, 0.0f, 12));               // onto part of where it was itself
  CHECK((t.r.find(table)->x == -100 && t.r.find(table)->turn == 12));
  CHECK(t.move(table, -1.0f, 0.0f, -1));
  CHECK(t.r.find(table)->turn == 23);
}

TEST_CASE("Chairs go under tables, but not into them", "[homes]") {
  Room t;
  REQUIRE(t.put("plank_table", 0.0f, 0.0f));
  CHECK(t.put("kitchen_chair", 0.0f, 0.55f));
  CHECK_FALSE(t.put("kitchen_chair", 0.5f, 0.2f));
  CHECK_FALSE(t.put("kitchen_chair", 0.3f, 0.55f));    // into the other chair
  REQUIRE(t.put("small_chest", -3.0f, 0.0f));          // too low to be a table
  CHECK_FALSE(t.put("kitchen_chair", -3.0f, 0.4f));
  Room u;                                              // and a table over a chair
  REQUIRE(u.put("kitchen_chair", 0.0f, 0.55f));
  CHECK(u.put("plank_table", 0.0f, 0.0f));
}

TEST_CASE("Small things stand on what is under them, go along with it, and are put away with it", "[homes]") {
  Room t;
  const std::uint32_t table = t.put("plank_table", 0.0f, 0.0f);
  const std::uint32_t candle = t.put("table_candle", 0.6f, 0.1f);
  const std::uint32_t vase = t.put("flower_vase", -0.5f, 0.0f, 3);
  REQUIRE((table && candle && vase));
  CHECK_FALSE(t.put("table_candle", 0.65f, 0.1f));
  CHECK(std::abs(t.plan.height(t.r, homes(), *t.r.find(candle)) - 0.8f) < 1e-4f);
  CHECK(t.plan.height(t.r, homes(), *t.r.find(table)) == 0.0f);
  const std::uint32_t floor = t.put("flower_vase", 2.5f, 0.0f);
  REQUIRE(floor);
  CHECK(t.plan.height(t.r, homes(), *t.r.find(floor)) == 0.0f);
  // A quarter turn against the clock: what was to the east of its middle is to the north.
  REQUIRE(t.move(table, -2.0f, 0.0f, 6));
  CHECK((t.r.find(candle)->x == -190 && t.r.find(candle)->z == -60 && t.r.find(candle)->turn == 6));
  CHECK((t.r.find(vase)->x == -200 && t.r.find(vase)->z == 50 && t.r.find(vase)->turn == 9));
  CHECK(std::abs(t.plan.height(t.r, homes(), *t.r.find(candle)) - 0.8f) < 1e-4f);
  const auto taken = RoomPlan::take(t.r, homes(), table);
  REQUIRE(taken.size() == 3);
  CHECK(taken.front().uid == table);
  CHECK(t.r.pieces.size() == 1);
  CHECK(RoomPlan::take(t.r, homes(), table).empty());
}

TEST_CASE("Rugs lie under anything and over one another", "[homes]") {
  Room t;
  const std::uint32_t a = t.put("woven_rug", 0.0f, 0.0f);
  const std::uint32_t b = t.put("woven_rug", 0.5f, 0.0f);
  REQUIRE((a && b));
  CHECK(t.put("plank_table", 0.0f, 0.0f));
  CHECK(t.put("woven_rug", 0.0f, 3.2f));               // even at the door
  CHECK_FALSE(t.put("woven_rug", 4.6f, 0.0f));
  CHECK(t.r.pieces.front().uid == a);
  REQUIRE(t.move(a, 0.1f, 0.0f));
  CHECK(t.r.pieces.back().uid == a);                   // the last one laid is on top
}

TEST_CASE("Pictures find the nearest wall, look out of it, and do not hang over each other", "[homes]") {
  Room t;
  const std::uint32_t a = t.put("forge_painting", -0.5f, -5.4f, 5);
  REQUIRE(a);
  CHECK((t.r.find(a)->x == -50 && t.r.find(a)->z == -600 && t.r.find(a)->turn == 12));
  CHECK(std::abs(t.plan.height(t.r, homes(), *t.r.find(a)) - homes().piece("forge_painting")->foot) < 1e-4f);
  CHECK_FALSE(t.put("sea_painting", -0.1f, -5.9f));
  CHECK_FALSE(t.put("sea_painting", 0.0f, 0.0f));
  CHECK(t.why.find("wall") != std::string::npos);
  CHECK(t.put("bookshelf", -4.3f, -5.7f, 12));         // (furniture under it is no matter)
  CHECK(t.put("sea_painting", 0.45f, -5.9f) == 0);     // the wall ends there
  REQUIRE(t.put("sea_painting", 4.0f, -5.5f));
  CHECK(t.move(a, 3.0f, -5.5f) == false);
}

TEST_CASE("Nothing shuts off the door, or anybody in the room", "[homes]") {
  Room t;
  // A fence of shelves across the room, from wall to wall: the last one would leave part of it behind them.
  int put = 0;
  for (float x = -4.3f; x < 4.9f; x += 1.3f) put += t.put("bookshelf", x, 2.0f) ? 1 : 0;
  CHECK(put >= 6);
  // (Nobody is behind it, so the back of the room may be shut off.)
  Room u;
  u.people = {{0.0f, 0.0f, -3.0f}};
  bool refused = false;
  for (float x = -4.3f; x < 4.9f; x += 1.3f) {
    if (!u.put("bookshelf", x, 2.0f)) refused = refused || u.why.find("shut off") != std::string::npos;
  }
  for (float x = -4.7f; x < 4.9f; x += 0.2f) {
    if (!u.put("plank_stool", x, 2.0f)) refused = refused || u.why.find("shut off") != std::string::npos;
  }
  CHECK(refused);
  CHECK(u.plan.open(u.r, homes(), u.people));
  // In front of the way out.
  Room v;
  CHECK_FALSE(v.put("plank_table", 0.0f, 4.5f));
}

TEST_CASE("A room takes only so many pieces, and keeps them as they are when it is stored", "[homes]") {
  Room t;
  for (int i = 0; i < t.def.pieces; ++i) REQUIRE(t.put("woven_rug", 0.0f, 0.0f, i));
  CHECK_FALSE(t.put("woven_rug", 0.0f, 0.0f));
  CHECK(t.why.find(std::to_string(t.def.pieces)) != std::string::npos);
  CHECK(t.move(3, 1.0f, 0.0f));                        // (what is in it still moves)
  t.r.stow("plank_stool", 3);
  t.r.stow("trophy:wyrm_skull", 1);
  const FurnishedRoom back = FurnishedRoom::from_json(t.r.to_json(), homes());
  CHECK(back.pieces == t.r.pieces);
  CHECK(back.crate == t.r.crate);
  CHECK(back.next == t.r.next);
  CHECK(back.crated() == 3);
  FurnishedRoom packed = back;
  packed.pack_up();
  CHECK(packed.pieces.empty());
  CHECK(packed.crated() == 3 + t.def.pieces);
  CHECK(packed.unstow("plank_stool", 3));
  CHECK_FALSE(packed.unstow("plank_stool", 1));
  // Whatever is no furniture, or no room at all, is left out.
  CHECK(FurnishedRoom::from_json("nonsense", homes()).empty());
  CHECK(FurnishedRoom::from_json(R"({"pieces":[[1,"rusty_sword",0,0,0],[2,"woven_rug",0,0,99],[3,"woven_rug",0,0],[-1,"woven_rug",0,0,0],["a"],7,[4,"woven_rug",0,0,0],[4,"woven_rug",0,0,0]],"crate":{"woven_rug":-4,"nope":2,"plank_stool":"x"}})", homes()).pieces.size() == 1);
  CHECK(home_store_from_json(R"([[0,"bread",5],[1,"bread"],[-1,"bread",1],[3,"bread",0],[900,"bread",1]])").size() == 1);
  CHECK(home_store_from_json("{").empty());
  CHECK(home_friends_from_json(R"(["Brenna",4,"Corin"])") == std::vector<std::string>{"Brenna", "Corin"});
}

// The client shows at once whether a piece may stand somewhere (client/scripts/world/room_rules.gd), and has to come to the same answer.
// Here the server fills each home at random and writes down what it said to every try; client/tests/test_runner.gd says it again.
// After a change of the rules or of the furniture: EMBERFALL_WRITE_PLACEMENTS=1, run this, and commit the file.
TEST_CASE("The client's furniture stands where the server lets it", "[homes][content]") {
  std::uint32_t dice = 20260;
  const auto roll = [&](int below) {
    dice = dice * 1664525u + 1013904223u;
    return static_cast<int>((dice >> 8) % static_cast<std::uint32_t>(below));
  };
  std::vector<std::string> kinds{"trophy:rattle_crown"};
  for (const auto& [item, d] : homes().furniture) kinds.push_back(item);
  nlohmann::json doc = nlohmann::json::object();
  int stood = 0, refused = 0;
  for (const HomeDef& h : homes().homes) {
    const RoomPlan plan = home_plan(h);
    FurnishedRoom r;
    nlohmann::json& tries = doc[h.id] = nlohmann::json::array();
    const int w = static_cast<int>(h.room->max_x * 100.0f) + 60, d = static_cast<int>(h.room->max_z * 100.0f) + 60;
    for (int i = 0; i < 500; ++i) {
      const std::string item = kinds[static_cast<std::size_t>(roll(static_cast<int>(kinds.size())))];
      const int x = roll(2 * w) - w, z = roll(2 * d) - d, turn = roll(kPieceTurns);
      std::string why;
      const std::uint32_t uid = r.next;
      const bool ok = plan.place(r, homes(), item, x, z, turn, {}, why);
      if (!ok && why.starts_with("There is as much")) {  // (the room is full: begin again with an empty one)
        r.pieces.clear();
        tries.push_back({"", 0, 0, 0});
        continue;
      }
      nlohmann::json row = {item, x, z, turn};
      if (ok) {
        const Furnishing& f = *r.find(uid);
        row.insert(row.end(), {uid, f.x, f.z, f.turn, static_cast<int>(std::lround(plan.height(r, homes(), f) * 100.0f))});
        ++stood;
      } else {
        row.push_back(why);
        ++refused;
      }
      tries.push_back(row);
    }
  }
  CHECK(stood > 100);
  CHECK(refused > 100);
  std::string text = "{\n";
  for (const auto& [id, tries] : doc.items()) {
    text += (text.size() > 2 ? "],\n\"" : "\"") + id + "\": [";
    for (std::size_t i = 0; i < tries.size(); ++i) text += (i ? ",\n " : "\n ") + tries[i].dump();
    text += "\n";
  }
  text += "]}\n";
  const std::filesystem::path file = std::filesystem::path(EF_CONTENT_DIR).parent_path() / "client" / "tests" / "placements.json";
  if (!std::filesystem::exists(file.parent_path())) SKIP("there is no client here (a Docker build)");
  if (std::getenv("EMBERFALL_WRITE_PLACEMENTS")) std::ofstream(file, std::ios::binary) << text;
  std::ifstream in(file, std::ios::binary);
  const std::string was{std::istreambuf_iterator<char>(in), {}};
  std::string plain;
  std::copy_if(was.begin(), was.end(), std::back_inserter(plain), [](char c) { return c != '\r'; });
  CHECK((plain == text));  // (not shown: it is long)
}

TEST_CASE("The homes in the content", "[homes][content]") {
  REQUIRE(homes().homes.size() == 3);
  CHECK(homes().home(0) == nullptr);
  CHECK(homes().home(4) == nullptr);
  CHECK(homes().tier_of("cottage") == 2);
  CHECK(homes().tier_of("castle") == 0);
  CHECK(homes().furniture.size() >= 60);
  // The client lays them out the same (client/tests/test_runner.gd PINNED_HOMES). Move a wall, and both change.
  const std::map<std::string, std::uint32_t> pinned = {{"garret", 253090493U}, {"cottage", 3712667081U}, {"townhouse", 2323428292U}};
  for (const HomeDef& h : homes().homes) {
    const auto z = home_zone(h, "home:9:1", "Somebody's");
    REQUIRE(z);
    INFO(h.id << " layout hash " << z->layout_hash);
    CHECK(z->layout_hash == pinned.at(h.id));
    CHECK(z->indoors());
    CHECK(z->kind == "hall");
    CHECK(home_plan(h).open({}, homes(), {}));
  }
  for (const HallDef& h : content().halls.halls) REQUIRE(hall_plan(homes(), h));
  // No piece of furniture makes anybody stronger.
  for (const auto& [item, d] : homes().furniture) {
    const ItemDef* it = content().find_item(item);
    REQUIRE(it);
    CHECK_FALSE(it->equippable());
    CHECK(it->click.effect.empty());
  }
}

TEST_CASE("What the server refuses in homes.json", "[homes][content]") {
  using J = nlohmann::json;
  const auto refused = [](const std::function<void(J&)>& spoil) {
    ContentDocs docs = read_content_docs(EF_CONTENT_DIR);
    spoil(docs.homes);
    try {
      (void)parse_content(docs);
    } catch (const std::exception& e) {
      return std::string(e.what());
    }
    return std::string();
  };
  const auto has = [&](const std::function<void(J&)>& spoil, const char* what) {
    const std::string e = refused(spoil);
    INFO(what << " in: " << e);
    CHECK(e.find(what) != std::string::npos);
  };
  CHECK(refused([](J&) {}).empty());
  has([](J& d) { d["rules"]["visitors"] = 1; }, "visitors");
  has([](J& d) { d["rules"] = 3; }, "homes.rules");
  has([](J& d) { d["homes"] = J::array(); }, "there must be");
  has([](J& d) { d["homes"][1]["cost"] = 1; }, "must cost more");
  has([](J& d) { d["homes"][2]["pieces"] = 900; }, "pieces must be");
  has([](J& d) { d["homes"][0]["zone"]["zone_lines"] = J::array(); }, "hall_exit");
  has([](J& d) { d["homes"][0]["zone"]["walls"].push_back({{"x", 0}, {"z", 4.2}, {"hx", 5}, {"hz", 0.1}, {"yaw", 0}}); }, "no way");
  has([](J& d) { d["halls"][0]["hall"] = "shed"; }, "no guild hall");
  has([](J& d) { d["furniture"][0]["item"] = "rusty_sword"; }, "no item of the kind");
  has([](J& d) { d["furniture"].erase(0); }, "does not say how large");
  has([](J& d) { d["furniture"][1] = d["furniture"][0]; }, "listed twice");
  has([](J& d) { d["furniture"][0]["place"] = "ceiling"; }, "place must be");
}

// ---------------------------------------------------------------- over the wire

namespace {

std::int64_t enter(wire::Harness& h, wire::Client& c, const std::string& user, const std::string& name, bool known = false) {
  c.login(user, "password123", !known);
  c.send(proto::CharCreate{name, "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  const std::uint64_t id = h.last<proto::CharCreateResult>(c.peer)->character.id;
  c.send(proto::EnterWorld{id});
  h.tick(2);
  return static_cast<std::int64_t>(id);
}

// Aldric, Brenna and Corin, by the deed-keeper of Emberhold.
struct Street {
  wire::Harness h;
  wire::Client a{h}, b{h}, c{h};
  std::int64_t ia = 0, ib = 0, ic = 0;
  EntityId keeper = 0;
  explicit Street(const std::string& db = ":memory:") : h(200, false, "", 1, db) {
    ia = enter(h, a, "alice", "Aldric");
    ib = enter(h, b, "bobby", "Brenna");
    ic = enter(h, c, "carol", "Corin");
    for (const std::int64_t who : {ia, ib, ic}) keeper = beside(who, "deedkeeper");
    h.tick(3);
  }
  PlayerEntity* in(const std::string& zone, std::int64_t who) {
    Zone* z = h.server->zone(zone);
    return z ? z->find_by_char(who) : nullptr;
  }
  EntityId beside(std::int64_t who, const std::string& role, const std::string& zone = "emberhold") {
    const NpcEntity* npc = nullptr;
    Zone* z = h.server->zone(zone);
    REQUIRE(z);
    z->for_each_npc([&](const NpcEntity& n) { if (n.def->role == role) npc = &n; });
    REQUIRE(npc);
    PlayerEntity* p = in(zone, who);
    REQUIRE(p);
    if (!p || !npc) return 0;
    p->pos = {npc->pos.x + 1.5f, npc->pos.y, npc->pos.z};
    return npc->id;
  }
  static std::string home(std::int64_t who, int tier = 1) { return "home:" + std::to_string(who) + ":" + std::to_string(tier); }
  void act(wire::Client& who, int what, const std::string& arg = "", std::uint32_t value = 0) {
    who.send(proto::HomeAct{static_cast<std::uint8_t>(what), keeper, arg, value});
    h.tick(6);
  }
  void buy(wire::Client& who, std::int64_t id, const std::string& kind) {
    if (PlayerEntity* p = in("emberhold", id)) p->coin += homes().homes[static_cast<std::size_t>(homes().tier_of(kind)) - 1].cost;
    act(who, 3, kind);
    REQUIRE(told(h, who, "is yours, for good") >= 1);
  }
  void go_in(wire::Client& who, std::int64_t id, int tier = 1) {
    act(who, 0);
    h.tick(8);
    REQUIRE(in(home(id, tier), id));
  }
  SlotCode give(std::int64_t id, const std::string& zone, const std::string& item, int n = 1) {
    PlayerEntity* p = in(zone, id);
    REQUIRE(p);
    if (!p) return kNoSlot;
    REQUIRE(h.server->zone(zone)->give(p->id, item, n, *h.server));
    for (std::size_t i = 0; i < kGeneralSlots; ++i)
      if (const SlotCode s = general_code(i); p->inv.general[i].item_id == item) return s;
    FAIL("it is not in the pack");
    return kNoSlot;
  }
  void furnish(wire::Client& who, int what, const std::string& item, SlotCode slot, float x, float z, std::uint32_t uid = 0, int turn = 0) {
    who.send(proto::Furnish{static_cast<std::uint8_t>(what), uid, slot, item, static_cast<std::int32_t>(std::lround(x * 100)), static_cast<std::int32_t>(std::lround(z * 100)),
                            static_cast<std::uint8_t>(turn)});
    h.tick(5);
  }
  proto::RoomState room(wire::Client& who) {
    const auto r = h.last<proto::RoomState>(who.peer);
    REQUIRE(r);
    return *r;
  }
  int carried(std::int64_t id, const std::string& zone, const std::string& item) {
    const PlayerEntity* p = in(zone, id);
    int n = 0;
    for (std::size_t i = 0; p && i < kGeneralSlots; ++i)
      if (const ItemStackState* s = p->inv.at(general_code(i)); s && s->item_id == item) n += s->count;
    return n;
  }
};

}  // namespace

TEST_CASE("A home is bought from a deed-keeper, gone into and come out of again", "[homes][server]") {
  Street t;
  t.a.send(proto::HomeOpen{t.keeper});
  t.h.tick(3);
  auto w = t.h.last<proto::HomeWindow>(t.a.peer);
  REQUIRE(w);
  CHECK((w->home.empty() && w->guests.empty() && w->name == "Deed-Keeper Tamsin Holloway"));
  t.act(t.a, 0);
  CHECK(told(t.h, t.a, "You have no home yet") == 1);
  t.a.cmd("home");
  t.h.tick(2);
  CHECK(told(t.h, t.a, "You have no home yet") == 2);
  t.act(t.a, 3, "garret");
  CHECK(told(t.h, t.a, "which you do not carry") == 1);
  t.in("emberhold", t.ia)->coin = homes().home(1)->cost + 7;
  t.a.send(proto::HomeAct{3, t.keeper, "garret", 0});
  t.act(t.a, 3, "garret");  // a second click
  CHECK(t.in("emberhold", t.ia)->coin == 7);
  w = t.h.last<proto::HomeWindow>(t.a.peer);
  CHECK((w->home == "garret" && w->door == 0));
  const Vec3 stood = t.in("emberhold", t.ia)->pos;
  t.go_in(t.a, t.ia);
  const auto r = t.h.last<proto::EnterWorldResult>(t.a.peer);
  CHECK((r->home == "garret" && r->hall.empty() && r->zone_name == "Aldric's Home"));
  const auto room = t.room(t.a);
  CHECK((room.owner == "Aldric" && room.may && room.may_take && room.most == homes().homes.front().pieces && room.pieces.empty()));
  // Out by the door, and in again with the command.
  const HomeDef& garret = homes().homes.front();
  REQUIRE((garret.room && !garret.room->zone_lines.empty()));
  const ZoneLineDef out = garret.room->zone_lines.front();
  PlayerEntity* p = t.in(Street::home(t.ia), t.ia);
  p->pos = {out.x, p->pos.y, out.z};
  t.h.tick(15);
  p = t.in("emberhold", t.ia);
  REQUIRE(p);
  CHECK(std::hypot(p->pos.x - stood.x, p->pos.z - stood.z) < 1.0f);
  CHECK(t.h.last<proto::EnterWorldResult>(t.a.peer)->home.empty());
  t.a.cmd("home");
  t.h.tick(10);
  REQUIRE(t.in(Street::home(t.ia), t.ia));
  t.a.cmd("home leave");
  t.h.tick(10);
  CHECK(t.in("emberhold", t.ia));
  t.h.tick(20 * (static_cast<int>(homes().rules.empty_seconds) + 3));
  CHECK(t.h.server->zone(Street::home(t.ia)) == nullptr);
}

TEST_CASE("A home is furnished out of the pack, and packs it up again", "[homes][server]") {
  Street t;
  t.buy(t.a, t.ia, "garret");
  t.furnish(t.a, 0, "plank_table", 0, 0, 0);
  CHECK(told(t.h, t.a, "Furniture goes into your home") == 1);
  t.go_in(t.a, t.ia);
  const std::string home = Street::home(t.ia);
  const SlotCode slot = t.give(t.ia, home, "plank_table");
  t.furnish(t.a, 0, "plank_table", slot, 0.0f, 0.0f);
  auto room = t.room(t.a);
  REQUIRE(room.pieces.size() == 1);
  CHECK(room.items.at(room.pieces[0].item) == "plank_table");
  CHECK(t.carried(t.ia, home, "plank_table") == 0);
  // It is in the way now.
  Zone* z = t.h.server->zone(home);
  CHECK(z->collision().overlaps(0.0f, 0.0f, 0.1f));
  const std::uint32_t uid = room.pieces[0].uid;
  t.furnish(t.a, 2, "", 0, -2.0f, 0.0f, uid, 6);
  CHECK_FALSE(z->collision().overlaps(0.0f, 0.0f, 0.1f));
  CHECK(z->collision().overlaps(-2.0f, 0.8f, 0.1f));
  // Put away, out again, away again, and into the pack.
  t.furnish(t.a, 3, "", 0, 0, 0, uid);
  room = t.room(t.a);
  CHECK((room.pieces.empty() && room.crate.size() == 1 && room.crate[0].item_id == "plank_table" && room.crate[0].count == 1));
  t.furnish(t.a, 1, "plank_table", 0, 0.0f, 0.0f);
  room = t.room(t.a);
  REQUIRE((room.pieces.size() == 1 && room.crate.empty()));
  t.furnish(t.a, 1, "plank_table", 0, 3.0f, 0.0f);
  CHECK(told(t.h, t.a, "not put away here any more") == 1);
  t.furnish(t.a, 3, "", 0, 0, 0, room.pieces[0].uid);
  t.furnish(t.a, 4, "plank_table", 0, 0, 0);
  CHECK(t.carried(t.ia, home, "plank_table") == 1);
  CHECK(t.room(t.a).crate.empty());
  t.furnish(t.a, 4, "plank_table", 0, 0, 0);
  CHECK(t.carried(t.ia, home, "plank_table") == 1);
  // A piece that cannot stand there stays in the pack; so does what is no furniture.
  t.furnish(t.a, 0, "plank_table", slot, 0.0f, 3.4f);
  CHECK(t.carried(t.ia, home, "plank_table") == 1);
  const SlotCode bread = t.give(t.ia, home, "bread_dough", 3);
  t.furnish(t.a, 0, "bread_dough", bread, 2.0f, 0.0f);
  t.furnish(t.a, 5, "bread_dough", bread, 0, 0);
  CHECK(t.carried(t.ia, home, "bread_dough") == 3);
  t.furnish(t.a, 5, "plank_table", slot, 0, 0);
  CHECK(t.room(t.a).crate.size() == 1);
}

TEST_CASE("Who may come in: nobody, friends, the guild, anybody", "[homes][server]") {
  Street t;
  t.buy(t.a, t.ia, "garret");
  t.act(t.b, 1, "Aldric");
  CHECK(told(t.h, t.b, "door is shut to you") == 1);
  t.act(t.b, 1, "Corin");
  CHECK(told(t.h, t.b, "has no home that anybody knows of") == 1);
  t.act(t.a, 4, "", 1);
  t.act(t.b, 1, "Aldric");
  CHECK(told(t.h, t.b, "door is shut to you") == 2);
  t.a.cmd("friend Brenna");
  t.h.tick(2);
  t.b.send(proto::HomeOpen{t.keeper});
  t.c.send(proto::HomeOpen{t.keeper});
  t.h.tick(3);
  REQUIRE(t.h.last<proto::HomeWindow>(t.b.peer)->guests.size() == 1);
  CHECK(t.h.last<proto::HomeWindow>(t.b.peer)->guests[0].owner == "Aldric");
  CHECK(t.h.last<proto::HomeWindow>(t.c.peer)->guests.empty());
  t.b.cmd("home aldric");
  t.h.tick(10);
  const std::string home = Street::home(t.ia);
  REQUIRE(t.in(home, t.ib));
  // A guest looks, and touches nothing.
  const auto seen = t.room(t.b);
  CHECK((seen.owner == "Aldric" && !seen.may && !seen.may_take && seen.crate.empty() && seen.trophies.empty()));
  const SlotCode slot = t.give(t.ib, home, "plank_stool");
  t.furnish(t.b, 0, "plank_stool", slot, 0.0f, 0.0f);
  CHECK(told(t.h, t.b, "Only Aldric furnishes this home") == 1);
  CHECK(t.carried(t.ib, home, "plank_stool") == 1);
  // No friend any more: shown out.
  t.a.cmd("friend Brenna");
  t.h.tick(50);
  CHECK(t.in("emberhold", t.ib));
  CHECK(told(t.h, t.b, "You are shown out") == 1);
  t.act(t.a, 4, "", 3);
  t.c.cmd("home Aldric");
  t.h.tick(10);
  CHECK(t.in(home, t.ic));
  t.act(t.a, 4, "", 2);  // the guild: there is none
  t.h.tick(50);
  CHECK(t.in("emberhold", t.ic));
  t.a.cmd("guildcreate The Iron Vow");
  t.h.tick(2);
  t.a.cmd("guildinvite Corin");
  t.c.cmd("guildjoin");
  t.h.tick(3);
  t.c.cmd("home Aldric");
  t.h.tick(10);
  CHECK(t.in(home, t.ic));
  // From within one's own home the door is seen to as well.
  t.go_in(t.a, t.ia);
  t.a.send(proto::HomeAct{4, 0, "", 0});
  t.h.tick(50);
  CHECK(t.room(t.a).door == 0);
  CHECK(t.in("emberhold", t.ic));
  CHECK(t.in(home, t.ia));
}

TEST_CASE("Chests in a home hold things, for its owner alone", "[homes][server]") {
  Street t;
  t.buy(t.a, t.ia, "garret");
  t.act(t.a, 4, "", 3);
  t.go_in(t.a, t.ia);
  const std::string home = Street::home(t.ia);
  t.furnish(t.a, 0, "small_chest", t.give(t.ia, home, "small_chest"), 0.0f, 0.0f);
  auto room = t.room(t.a);
  REQUIRE(room.pieces.size() == 1);
  CHECK(room.holds == 4);
  const std::uint32_t chest = room.pieces[0].uid;
  const SlotCode bread = t.give(t.ia, home, "bread_dough", 5);
  t.in(home, t.ia)->pos = {4.0f, 0.0f, 3.0f};
  t.a.send(proto::HomeStoreOpen{chest});
  t.h.tick(2);
  CHECK(told(t.h, t.a, "not near enough to a chest") == 1);
  t.in(home, t.ia)->pos = {0.0f, 0.0f, 1.2f};
  t.a.send(proto::HomeStoreOpen{chest});
  t.h.tick(2);
  auto store = t.h.last<proto::HomeStore>(t.a.peer);
  REQUIRE(store);
  CHECK((store->places == 4 && store->items.empty()));
  t.a.send(proto::HomeStoreMove{true, bread, "bread_dough", 2});
  t.h.tick(2);
  store = t.h.last<proto::HomeStore>(t.a.peer);
  REQUIRE(store->items.size() == 1);
  CHECK(store->items[0].count == 2);
  CHECK(t.carried(t.ia, home, "bread_dough") == 3);
  t.a.send(proto::HomeStoreMove{true, bread, "water_flask", 0});  // what is not there
  t.a.send(proto::HomeStoreMove{false, 9, "bread_dough", 1});
  t.a.send(proto::HomeStoreMove{false, 0, "water_flask", 1});
  t.h.tick(3);
  CHECK(t.carried(t.ia, home, "bread_dough") == 3);
  // The chest stays while it is needed.
  t.furnish(t.a, 3, "", 0, 0, 0, chest);
  CHECK(told(t.h, t.a, "There are things in your chests") == 1);
  // A guest cannot look into it.
  t.b.cmd("home Aldric");
  t.h.tick(10);
  REQUIRE(t.in(home, t.ib));
  t.in(home, t.ib)->pos = {0.0f, 0.0f, 1.2f};
  t.b.send(proto::HomeStoreOpen{chest});
  t.b.send(proto::HomeStoreMove{false, 0, "bread_dough", 1});
  t.h.tick(3);
  for (const auto& seen : t.h.received<proto::HomeStore>(t.b.peer)) CHECK((seen.places == 0 && seen.items.empty()));
  CHECK(t.carried(t.ib, home, "bread_dough") == 0);
  // A larger home: everything is put away in it, and what the chest held waits for it.
  t.a.cmd("home leave");
  t.h.tick(10);
  t.in("emberhold", t.ia)->coin = homes().home(2)->cost - homes().home(1)->cost;
  t.beside(t.ia, "deedkeeper");
  t.act(t.a, 3, "cottage");
  CHECK(t.in("emberhold", t.ia)->coin == 0);
  t.h.tick(40);
  CHECK(t.in(Street::home(t.ia, 2), t.ib));  // (who was inside is in the new one)
  t.go_in(t.a, t.ia, 2);
  room = t.room(t.a);
  CHECK((room.pieces.empty() && room.crate.size() == 1 && room.holds == 0));
  t.furnish(t.a, 1, "small_chest", 0, 0.0f, 0.0f);
  room = t.room(t.a);
  REQUIRE(room.pieces.size() == 1);
  const std::string cottage = Street::home(t.ia, 2);
  t.in(cottage, t.ia)->pos = {0.0f, 0.0f, 1.2f};
  t.a.send(proto::HomeStoreOpen{room.pieces[0].uid});
  t.a.send(proto::HomeStoreMove{false, 0, "bread_dough", 0});
  t.h.tick(3);
  CHECK(t.carried(t.ia, cottage, "bread_dough") == 5);
  t.furnish(t.a, 3, "", 0, 0, 0, room.pieces[0].uid);
  CHECK(t.room(t.a).pieces.empty());
}

TEST_CASE("One's own trophies stand in one's own home", "[homes][server]") {
  Street t;
  const TrophyDef* trophy = nullptr;
  for (const TrophyDef& k : content().halls.trophies)
    if (!trophy && !k.by_event && !k.mobs.empty()) trophy = &k;
  REQUIRE(trophy);
  t.buy(t.a, t.ia, "garret");
  t.go_in(t.a, t.ia);
  CHECK(t.room(t.a).trophies.empty());
  t.furnish(t.a, 6, trophy->id, 0, 0.0f, 0.0f);
  CHECK(told(t.h, t.a, "won no such trophy") == 1);
  t.in(Street::home(t.ia), t.ia)->quests.slay(trophy->mobs.front());
  t.furnish(t.a, 6, trophy->id, 0, 0.0f, 0.0f);
  auto room = t.room(t.a);
  REQUIRE(room.pieces.size() == 1);
  CHECK(room.items.at(0) == "trophy:" + trophy->id);
  CHECK(std::find(room.trophies.begin(), room.trophies.end(), trophy->id) == room.trophies.end());
  t.furnish(t.a, 6, trophy->id, 0, 2.0f, 0.0f);
  CHECK(told(t.h, t.a, "It stands here already") == 1);
  t.furnish(t.a, 3, "", 0, 0, 0, room.pieces[0].uid);
  room = t.room(t.a);
  CHECK((room.pieces.empty() && room.crate.empty()));
  CHECK(std::find(room.trophies.begin(), room.trophies.end(), trophy->id) != room.trophies.end());
}

TEST_CASE("Homes are as they were after a restart, and go with their owner", "[homes][server]") {
  const auto path = std::filesystem::temp_directory_path() / ("emberfall_test_homes_" + std::to_string(::getpid()) + ".db");
  std::filesystem::remove(path);
  std::int64_t ia = 0;
  {
    Street t(path.string());
    ia = t.ia;
    t.buy(t.a, t.ia, "garret");
    t.a.cmd("friend Brenna");
    t.act(t.a, 4, "", 1);
    t.go_in(t.a, t.ia);
    const std::string home = Street::home(t.ia);
    t.furnish(t.a, 0, "travel_trunk", t.give(t.ia, home, "travel_trunk"), -2.0f, 0.0f, 0, 5);
    t.furnish(t.a, 5, "plank_stool", t.give(t.ia, home, "plank_stool"), 0, 0);
    t.in(home, t.ia)->pos = {-2.0f, 0.0f, 1.2f};
    const SlotCode bread = t.give(t.ia, home, "bread_dough", 4);
    t.a.send(proto::HomeStoreOpen{t.room(t.a).pieces.at(0).uid});
    t.a.send(proto::HomeStoreMove{true, bread, "bread_dough", 0});
    t.h.tick(25);
    CHECK(t.carried(t.ia, home, "bread_dough") == 0);
  }
  {
    ef::db::SqliteRepository repo(path.string());
    const auto rows = repo.load_homes();
    REQUIRE(rows);
    REQUIRE(rows->size() == 1);
    CHECK((rows->front().owner == "Aldric" && rows->front().tier == 1 && rows->front().door == 1 && rows->front().friends == R"(["Brenna"])"));
    CHECK(home_store_from_json(rows->front().store).at(0).count == 4);
  }
  {
    wire::Harness h(200, false, "", 1, path.string());
    wire::Client b(h);
    b.login("bobby", "password123", false);
    const auto list = h.last<proto::CharList>(b.peer);
    REQUIRE((list && !list->characters.empty()));
    b.send(proto::EnterWorld{list->characters.front().id});
    h.tick(3);
    b.cmd("home Aldric");  // (its owner is not even here)
    h.tick(10);
    Zone* z = h.server->zone(Street::home(ia));
    REQUIRE(z);
    CHECK(z->player_count() == 1);
    const auto room = h.last<proto::RoomState>(b.peer);
    REQUIRE((room && room->pieces.size() == 1));
    CHECK((room->items.at(0) == "travel_trunk" && room->pieces[0].x == -200 && room->pieces[0].turn == 5));
    CHECK(z->collision().overlaps(-2.0f, 0.0f, 0.1f));
    // The owner is deleted: the home is nobody's.
    wire::Client a(h);
    a.login("alice", "password123", false);
    a.send(proto::CharDelete{static_cast<std::uint64_t>(ia)});
    h.tick(50);
    REQUIRE(h.last<proto::CharDeleteResult>(a.peer)->ok);
    CHECK(told(h, b, "This home is nobody's any more") == 1);
    CHECK(h.server->zone(Street::home(ia)) == nullptr);
  }
  ef::db::SqliteRepository repo(path.string());
  CHECK(repo.load_homes()->empty());
  std::filesystem::remove(path);
}

TEST_CASE("A guild's hall is furnished by those who see to it, and only its leader takes anything out", "[homes][halls][server]") {
  Street t;
  wire::Client first(t.h);
  t.h.server->on_disconnect(first.peer);
  t.a.cmd("guildcreate The Iron Vow");
  t.h.tick(2);
  for (const char* who : {"Brenna", "Corin"}) t.a.cmd(std::string("guildinvite ") + who), t.h.tick(1), (who[0] == 'B' ? t.b : t.c).cmd("guildjoin"), t.h.tick(3);
  t.a.cmd("guildpromote Brenna");
  t.h.tick(2);
  const Guild* g = t.h.server->guilds().by_name("The Iron Vow");
  REQUIRE((g && g->members.size() == 3));
  // (Bought out of the bank, as a guild does.)
  const std::uint64_t cost = content().halls.hall(1)->cost;
  t.in("emberhold", t.ia)->coin = cost;
  const EntityId banker = t.beside(t.ia, "banker");
  t.h.tick(2);
  t.a.send(proto::BankOpen{banker});
  t.a.send(proto::GuildBankOpen{true});
  t.a.send(proto::GuildBankCoin{true, cost});
  t.h.tick(2);
  const EntityId steward = t.beside(t.ia, "steward");
  t.h.tick(2);
  t.a.send(proto::HallAct{3, steward, "lodge", 0});
  t.h.tick(3);
  REQUIRE(g->hall.tier == 1);
  for (wire::Client* who : {&t.a, &t.b, &t.c}) who->cmd("hall");
  t.h.tick(12);
  const std::string hall = "hall:" + std::to_string(g->id) + ":1";
  REQUIRE((t.in(hall, t.ia) && t.in(hall, t.ib) && t.in(hall, t.ic)));
  auto room = t.room(t.b);
  const GuildMember* second = g->member(t.ib);
  REQUIRE(second);
  const bool officer = guild_allows(content().social, second->rank, GuildPerm::Hall);  // (as content/social.json has it)
  CHECK(room.may == officer);
  CHECK((room.owner == "The Iron Vow" && !room.may_take));
  CHECK_FALSE(t.room(t.c).may);
  CHECK((t.room(t.a).may && t.room(t.a).may_take));
  // Somewhere it fits: in the lodge people and plinths are in the way in places.
  const SlotCode slot = t.give(t.ia, hall, "plank_stool");
  for (float z = -6.0f; z < 6.0f && t.room(t.a).pieces.empty(); z += 1.0f)
    for (float x = -5.0f; x < 5.0f && t.room(t.a).pieces.empty(); x += 1.0f) t.furnish(t.a, 0, "plank_stool", slot, x, z), t.h.tick(5);
  room = t.room(t.c);
  REQUIRE(room.pieces.size() == 1);
  CHECK(g->room.pieces.size() == 1);
  const std::uint32_t uid = room.pieces[0].uid;
  t.furnish(t.c, 3, "", 0, 0, 0, uid);
  CHECK(told(t.h, t.c, "may not see to the hall") == 1);
  if (officer) {
    t.furnish(t.b, 3, "", 0, 0, 0, uid);
    CHECK(g->room.crated() == 1);
    t.furnish(t.b, 4, "plank_stool", 0, 0, 0);
    CHECK(told(t.h, t.b, "Only the guild's leader may take") == 1);
  } else {
    t.furnish(t.a, 3, "", 0, 0, 0, uid);
  }
  CHECK(g->room.crated() == 1);
  // The guild does not end while there is furniture in its hall.
  t.a.cmd("guilddisband");
  t.h.tick(3);
  CHECK(told(t.h, t.a, "furniture in the hall") == 1);
  t.furnish(t.a, 4, "plank_stool", 0, 0, 0);
  CHECK(t.carried(t.ia, hall, "plank_stool") == 1);
  CHECK(g->room.empty());
  // Nobody's own trophy goes into a hall this way.
  t.furnish(t.a, 6, content().halls.trophies.front().id, 0, 0, 0);
  CHECK(told(t.h, t.a, "won no such trophy") == 1);
}

TEST_CASE("Homes: nothing a client sends does any harm", "[homes][server]") {
  Street t;
  wire::Client early(t.h);
  early.hello();
  early.send(proto::HomeOpen{1});
  early.send(proto::Furnish{0, 0, 0, "plank_stool", 0, 0, 0});
  t.h.tick(3);
  t.act(t.a, 250, "garret", 0xFFFFFFFFu);
  t.act(t.a, 3, "castle");
  t.act(t.a, 4, "", 1);
  CHECK(told(t.h, t.a, "You have no home yet") == 1);
  t.a.send(proto::HomeStoreOpen{0xFFFFFFFFu});
  t.a.send(proto::HomeStoreMove{true, 0xFFFF, "", 0xFFFF});
  t.a.send(proto::HomeAct{0, 0xFFFFFFFFu, "", 0});
  t.h.tick(10);
  t.buy(t.a, t.ia, "garret");
  t.act(t.a, 4, "", 99);
  t.go_in(t.a, t.ia);
  const std::string home = Street::home(t.ia);
  const SlotCode slot = t.give(t.ia, home, "plank_stool");
  const std::int32_t far = 2147483647;
  for (int act = 0; act < 9; ++act) {
    t.a.send(proto::Furnish{static_cast<std::uint8_t>(act), 0xFFFFFFFFu, slot, "plank_stool", far, -far - 1, 255});
    t.a.send(proto::Furnish{static_cast<std::uint8_t>(act), 1, 0xFFFF, "trophy:x", -far, far, 200});
    t.h.tick(10);
  }
  // (Act 5 put it away, as it should.)
  CHECK(t.carried(t.ia, home, "plank_stool") + (t.room(t.a).crate.empty() ? 0 : t.room(t.a).crate[0].count) == 1);
  CHECK(t.room(t.a).pieces.empty());
  for (int i = 0; i < 40; ++i) t.a.send(proto::Furnish{2, 1, 0, "", 0, 0, 0});
  t.h.tick(3);
  CHECK(told(t.h, t.a, "One piece after the other") >= 1);
  CHECK(t.in(home, t.ia));
}
