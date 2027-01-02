#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <utility>
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>
#include <unistd.h>

#include <nlohmann/json.hpp>

#include "game/content.hpp"
#include "game/spells.hpp"
#include "game/world_geom.hpp"

using namespace ef::game;
using nlohmann::json;

TEST_CASE("repository content loads and validates", "[content]") {
  const Content c = load_content(EF_CONTENT_DIR);
  CHECK(c.rules.max_level == 60);
  CHECK(c.classes.size() == 14);
  CHECK(c.races.size() >= 3);
  CHECK(c.find_zone("proving_flats") != nullptr);
  for (const auto& r : c.races) {
    for (const auto& city : r.cities) CHECK(c.find_city(city) != nullptr);
  }
}

namespace {
json rules() { return json::parse(R"({"max_level":60,"max_characters_per_account":4,"movement":{"run_speed":7,"input_budget_max":4,"desync_tolerance":2,"teleport_tolerance":1.5},"world":{"weather_kinds":["clear"],"climates":{"mild":{"odds":{"clear":1}}}}})"); }
json classes() { return json::parse(R"({"classes":[{"id":"warrior","name":"Warrior","archetype":"tank"}]})"); }
json cities() { return json::parse(R"({"cities":[{"id":"town","name":"Town","zone":"z","spawn":{"x":0,"y":0,"z":0,"yaw":0}}]})"); }
json zones() { return json::parse(R"({"zones":[{"id":"z","name":"Z","bounds":{"min_x":-10,"min_z":-10,"max_x":10,"max_z":10},"ground_y":0,"safe_spawn":{"x":0,"y":0,"z":0,"yaw":0},"interest_radius":50,"say_radius":30,"climate":"mild"}]})"); }
json skills() { return json::parse(R"({"skills":[{"id":"offense","name":"Offense","kind":"weapon"},{"id":"defense","name":"Defense","kind":"defense"},{"id":"kick","name":"Kick","kind":"ability"}],"defaults":{"offense":{"level":1,"per_level":4,"max":200},"defense":{"level":1,"per_level":4,"max":200}}})"); }

ContentDocs docs(json races) {
  ContentDocs d;
  d.rules = rules();
  d.races = std::move(races);
  d.classes = classes();
  d.cities = cities();
  d.zones = zones();
  d.skills = skills();
  return d;
}
json good_races() { return json::parse(R"({"races":[{"id":"r","name":"R","allowed_classes":["warrior"],"cities":["town"]}]})"); }

std::string error_of(const ContentDocs& d) {
  try {
    parse_content(d);
  } catch (const ContentError& e) {
    return e.what();
  }
  return {};
}
}  // namespace

TEST_CASE("bad references fail fast", "[content]") {
  auto races = json::parse(R"({"races":[{"id":"r","name":"R","allowed_classes":["wizard"],"cities":["nowhere"]}]})");
  try {
    parse_content(docs(races));
    FAIL("expected ContentError");
  } catch (const ContentError& e) {
    const std::string msg = e.what();
    CHECK(msg.find("unknown class 'wizard'") != std::string::npos);
    CHECK(msg.find("unknown city 'nowhere'") != std::string::npos);
  }
}

TEST_CASE("valid minimal content parses", "[content]") {
  auto c = parse_content(docs(good_races()));
  CHECK(c.find_race("r") != nullptr);
  REQUIRE(c.find_class("warrior") != nullptr);
  CHECK(c.find_class("warrior")->skill("offense") != nullptr);  // defaults merged in
  CHECK(c.rules.xp.growth > 1.0);                                // rules sections default
}

TEST_CASE("structural errors are reported", "[content]") {
  auto races = json::parse(R"({"races":[{"id":"Bad Id","allowed_classes":"warrior","cities":["town"]}]})");
  CHECK_THROWS_AS(parse_content(docs(races)), ContentError);
  CHECK_THROWS_AS(parse_content(docs(json::object())), ContentError);
}

TEST_CASE("shipped combat content is consistent", "[content]") {
  const Content c = load_content(EF_CONTENT_DIR);
  CHECK(c.mobs.size() >= 25);
  int lo = 99, hi = 0;
  for (const auto& m : c.mobs) {
    lo = std::min(lo, m.level);
    hi = std::max(hi, m.level);
    if (m.civilian || m.practice)
      CHECK(m.loot.empty());  // Phase 36: townsfolk drop nothing (Phase 78: nor do straw dummies)
    else
      CHECK(c.find_loot(m.loot) != nullptr);
  }
  CHECK(lo == 1);
  CHECK(hi == 60);
  const auto warrior = c.abilities_for("warrior");
  REQUIRE(warrior.size() >= 10);
  CHECK(warrior.front()->level == 1);
  for (std::size_t i = 1; i < warrior.size(); ++i) CHECK(warrior[i - 1]->level <= warrior[i]->level);
  const auto* z = c.find_zone("proving_flats");
  REQUIRE(z != nullptr);
  CHECK(z->spawns.size() >= 25);
}

TEST_CASE("ability, mob, loot, and spawn references are checked", "[content]") {
  auto d = docs(good_races());
  d.abilities = json::parse(R"({"abilities":[
    {"id":"zap","name":"Zap","class":"wizard","level":1,"type":"nuke","resource":"mana","cost":5,"cast_time":0,"cooldown":1,"gcd":true,"range":10,"target":"enemy","effects":[{"type":"explode"}]},
    {"id":"kick2","name":"Kick","class":"warrior","level":1,"type":"passive","skill":"kick"}]})");
  d.items = json::parse(R"({"items":[{"id":"gem","name":"Gem","kind":"loot","stack":5,"value":1}]})");
  d.loot = json::parse(R"({"loot_tables":[{"id":"t","coin_min":5,"coin_max":1,"max_drops":1,"drops":[{"item":"nope","chance":2,"min":1,"max":1}]}]})");
  d.mobs = json::parse(R"({"mobs":[{"id":"m","name":"a m","level":99,"model":"rat","scale":1,"hp_mult":1,"damage_mult":1,"attack_delay":2,"run_speed":5,"aggro_radius":0,"assist":false,"assist_radius":0,"faction":"x","flee_hp_pct":0,"wander_radius":0,"leash_radius":50,"respawn_seconds":10,"stun_immune":false,"loot":"missing"}]})");
  d.zones["zones"][0]["spawns"] = json::parse(R"([{"mob":"ghost","x":0,"z":0}])");
  const std::string msg = error_of(d);
  CHECK(msg.find("unknown effect type") != std::string::npos);
  // The structural error stops parsing before cross-reference checks; fix it and look again.
  d.abilities["abilities"][0]["effects"][0]["type"] = "damage";
  const std::string msg2 = error_of(d);
  CHECK(msg2.find("unknown class 'wizard'") != std::string::npos);
  CHECK(msg2.find("lacks skill 'kick'") != std::string::npos);
  CHECK(msg2.find("coin_min <= coin_max") != std::string::npos);
  CHECK(msg2.find("unknown item 'nope'") != std::string::npos);
  CHECK(msg2.find("chance must be 0..1") != std::string::npos);
  CHECK(msg2.find("level must be 1..max_level") != std::string::npos);
  CHECK(msg2.find("unknown loot table 'missing'") != std::string::npos);
  CHECK(msg2.find("unknown mob 'ghost'") != std::string::npos);
}

TEST_CASE("a content file on disk must be an object, not null", "[content]") {
  namespace fs = std::filesystem;
  const fs::path dir = fs::temp_directory_path() / ("emberfall_content_null_" + std::to_string(::getpid()));
  fs::remove_all(dir);
  fs::copy(EF_CONTENT_DIR, dir, fs::copy_options::recursive);
  std::ofstream(dir / "abilities.json") << "null";
  try {
    load_content(dir);
    FAIL("expected ContentError");
  } catch (const ContentError& e) {
    CHECK(std::string(e.what()).find("abilities.json: must be a JSON object") != std::string::npos);
  }
  fs::remove_all(dir);
}

TEST_CASE("XP curves whose total would overflow are rejected", "[content]") {
  auto d = docs(good_races());
  d.rules["xp"] = json::parse(R"({"base": 1000000000, "level_exponent": 4, "growth": 1.0})");
  d.rules["max_level"] = 255;
  CHECK(error_of(d).find("total XP to max_level must stay below 1e15") != std::string::npos);
  d.rules["max_level"] = 60;
  d.rules["xp"] = json::parse(R"({"base": 10, "level_exponent": 2, "growth": 1.0718})");
  CHECK(error_of(d).empty());
}

TEST_CASE("the experience curve stays where it was: characters keep their total, and their level with it", "[content][xp]") {
  const Content c = load_content(EF_CONTENT_DIR);
  for (const auto& [level, total] : {std::pair{42, std::uint64_t{2193324}}, std::pair{60, std::uint64_t{18595969}}}) {
    INFO(level);
    CHECK(total_xp_for_level(level, c.rules.xp) == total);
    CHECK(level_for_xp(total, c.rules.max_level, c.rules.xp) == level);
  }
}

TEST_CASE("the pace of levels may be a hundredth, and no less", "[content][pace]") {
  auto d = docs(good_races());
  for (const char* what : {"kills", "quests"}) {
    d.rules["xp"]["pace"] = {{"from_level", 5}, {"to_level", 15}, {"kills", 0.5}, {"quests", 0.5}};
    d.rules["xp"]["pace"][what] = 0.01;
    CHECK(error_of(d).empty());
    d.rules["xp"]["pace"][what] = 0.0099;
    CHECK(error_of(d).find("rules.xp.pace") != std::string::npos);
  }
}

TEST_CASE("a rules section that is present but not an object is an error", "[content]") {
  auto d = docs(good_races());
  d.rules["death"] = json::array();
  CHECK(error_of(d).find("rules: 'death' must be an object") != std::string::npos);
}

namespace {
// Every shipped content document, for tests that break one rule at a time.
ContentDocs shipped() { return read_content_docs(EF_CONTENT_DIR); }

json& spell_doc(ContentDocs& d, const std::string& id) {
  for (auto& s : d.spells["spells"])
    if (s["id"] == id) return s;
  throw std::runtime_error("no spell " + id);
}
}  // namespace

TEST_CASE("shipped spells: 25+ per caster, every one learnable, every level band covered", "[content][spells]") {
  const Content c = load_content(EF_CONTENT_DIR);
  for (const char* cls : {"cleric", "wizard"}) {
    const auto spells = c.spells_for(cls);
    REQUIRE(spells.size() >= 25);
    CHECK(spells.size() <= 40);
    CHECK(spells.front()->level == 1);
    for (const auto& [lo, hi] : kLevelBands)
      CHECK(std::any_of(spells.begin(), spells.end(), [&](const AbilityDef* a) { return a->level >= lo && a->level <= hi; }));
    // A new spell at least every three levels on average, with tiered ranks.
    CHECK(spells.back()->level >= 55);
    for (const AbilityDef* a : spells) {
      const ItemDef* scroll = c.scroll_for(a->id);
      REQUIRE(scroll != nullptr);
      CHECK(scroll->value > 0);
    }
    const ClassDef* cl = c.find_class(cls);
    REQUIRE(cl);
    CHECK(cl->starter_spells.size() == 2);
    CHECK(cl->skill("channeling") != nullptr);
  }
  CHECK(c.spells_for("warrior").empty());
  // One trainer per spell-using class, plus the practice lockbox.
  CHECK(std::count_if(c.npcs.begin(), c.npcs.end(), [](const NpcDef& n) { return n.role == "trainer" && n.zone == "proving_flats"; }) == 11);
  // Some spells have a higher rank in the same stack group.
  CHECK(std::count_if(c.spells.begin(), c.spells.end(), [](const AbilityDef& a) { return a.rank > 1; }) > 20);
}

TEST_CASE("spell rules are validated: polarity, reachability, bands, gems, destinations", "[content][spells]") {
  SECTION("a beneficial spell cannot harm") {
    auto d = shipped();
    spell_doc(d, "blessed_ward")["effects"].push_back(json::parse(R"({"type":"damage","base":5})"));
    CHECK(error_of(d).find("a beneficial spell cannot carry harmful effects") != std::string::npos);
  }
  SECTION("a detrimental spell cannot heal") {
    auto d = shipped();
    spell_doc(d, "ember_dart")["effects"].push_back(json::parse(R"({"type":"heal","base":5})"));
    CHECK(error_of(d).find("a detrimental spell cannot heal") != std::string::npos);
    auto d2 = shipped();
    spell_doc(d2, "ember_dart")["effects"].push_back(json::parse(R"({"type":"heal_pct","value":25})"));
    CHECK(error_of(d2).find("a detrimental spell cannot heal") != std::string::npos);
  }
  SECTION("Phase 21 (PR #16 review): a spell cannot ask for facing; nothing checks it there") {
    auto d = shipped();
    spell_doc(d, "ember_dart")["facing"] = true;
    CHECK(error_of(d).find("'facing' applies only to enemy-target class abilities") != std::string::npos);
    auto d2 = shipped();
    spell_doc(d2, "ember_dart")["facing"] = false;  // turning it off is always fine
    CHECK(error_of(d2).empty());
    // Item click effects neither default to it nor may ask for it (use_item_effect does not check it).
    const Content shipped_content = parse_content(shipped());
    for (const auto& fx : shipped_content.item_effects) CHECK_FALSE(fx.facing);
    auto d3 = shipped();
    for (auto& fx : d3.item_effects["effects"])
      if (fx["id"] == "fx_conjured_flame") fx["facing"] = true;
    CHECK(error_of(d3).find("'facing' applies only to enemy-target class abilities") != std::string::npos);
  }
  SECTION("a spell no trainer, drop, or starter grant teaches is unreachable") {
    auto d = shipped();
    for (auto& n : d.npcs["npcs"]) {
      if (!n.contains("sells")) continue;
      auto& sells = n["sells"];
      sells.erase(std::remove(sells.begin(), sells.end(), json("scroll_sunflare")), sells.end());
    }
    // Scrolls also drop from loot pools (Phase 5): take those away too.
    for (auto& t : d.loot["loot_tables"])
      for (auto& pool : t["pools"]) {
        auto& es = pool["entries"];
        es.erase(std::remove_if(es.begin(), es.end(), [](const json& e) { return e.value("item", "") == "scroll_sunflare"; }), es.end());
      }
    CHECK(error_of(d).find("spell 'sunflare': not reachable") != std::string::npos);
  }
  SECTION("a class with abilities must cover every level band") {
    auto d = shipped();
    auto& list = d.spells["spells"];
    list.erase(std::remove_if(list.begin(), list.end(), [](const json& s) { return s["class"] == "wizard" && s["level"].get<int>() >= 45; }),
               list.end());
    auto& items = d.items["items"];
    items.erase(std::remove_if(items.begin(), items.end(),
                               [&](const json& it) {
                                 if (!it.contains("spell")) return false;
                                 return std::none_of(list.begin(), list.end(), [&](const json& s) { return s["id"] == it["spell"]; });
                               }),
                items.end());
    for (auto& n : d.npcs["npcs"]) {
      if (!n.contains("sells")) continue;
      auto& sells = n["sells"];
      sells.erase(std::remove_if(sells.begin(), sells.end(),
                                 [&](const json& id) { return std::none_of(items.begin(), items.end(), [&](const json& it) { return it["id"] == id; }); }),
                  sells.end());
    }
    CHECK(error_of(d).find("class 'wizard': no abilities in levels 45-60") != std::string::npos);
  }
  SECTION("gem unlocks must be a non-decreasing list of up to 8 levels") {
    auto d = shipped();
    d.rules["spells"]["gem_unlock_levels"] = json::parse("[1, 5, 3]");
    CHECK(error_of(d).find("gem_unlock_levels must be non-decreasing") != std::string::npos);
    d.rules["spells"]["gem_unlock_levels"] = json::parse("[1,1,1,1,1,1,1,1,1]");
    CHECK(error_of(d).find("needs 1..8 entries") != std::string::npos);
  }
  SECTION("teleports name a real destination; corpse targets resurrect") {
    auto d = shipped();
    spell_doc(d, "homeward_step")["effects"][0]["destination"] = "atlantis";
    spell_doc(d, "rite_of_return")["target"] = "friendly";
    const auto msg = error_of(d);
    CHECK(msg.find("unknown teleport destination 'atlantis'") != std::string::npos);
    CHECK(msg.find("corpse targets go with a resurrect effect") != std::string::npos);
  }
  SECTION("scrolls must teach a real spell; trainers only sell to classes they teach") {
    auto d = shipped();
    d.items["items"].push_back(json::parse(R"({"id":"scroll_bogus","name":"Spell: Bogus","kind":"scroll","stack":1,"value":5,"spell":"no_such_spell"})"));
    d.npcs["npcs"][0]["sells"].push_back("scroll_ember_dart");
    const auto msg = error_of(d);
    CHECK(msg.find("unknown spell 'no_such_spell'") != std::string::npos);
    CHECK(msg.find("to a class it does not teach") != std::string::npos);
  }
  SECTION("effects need sane numbers") {
    auto d = shipped();
    spell_doc(d, "frost_needle")["effects"][1]["value"] = 150;  // a 150% snare
    spell_doc(d, "smoldering_brand")["effects"][0]["duration"] = 0;
    const auto msg = error_of(d);
    CHECK(msg.find("slow/snare value is a percentage") != std::string::npos);
    CHECK(msg.find("lasting effects need a duration") != std::string::npos);
  }
  SECTION("corpse spells only resurrect; starters fit the level-1 gems and the book") {
    auto d = shipped();
    spell_doc(d, "rite_of_return")["effects"].push_back(json::parse(R"({"type":"teleport","destination":"safe_spot"})"));
    d.rules["spells"]["gem_unlock_levels"] = json::parse("[1, 4]");
    d.rules["spells"]["spellbook_size"] = 1;
    const auto msg = error_of(d);
    CHECK(msg.find("a corpse-target spell can only resurrect") != std::string::npos);
    CHECK(msg.find("more starter spells than gems open at level 1") != std::string::npos);
    CHECK(msg.find("starter spells do not fit the spellbook") != std::string::npos);
  }
  SECTION("a second scroll for the same spell is a valid route") {
    auto d = shipped();
    d.items["items"].push_back(json::parse(R"({"id":"scroll_sunflare_b","name":"Spell: Sunflare","kind":"scroll","stack":1,"value":5,"spell":"sunflare"})"));
    for (auto& n : d.npcs["npcs"])
      if (n.contains("sells"))
        for (auto& x : n["sells"])
        if (x == "scroll_sunflare") x = "scroll_sunflare_b";
    CHECK(error_of(d).empty());
  }
  SECTION("default gem levels fit a lower level cap") {
    auto d = docs(good_races());
    d.rules["max_level"] = 10;
    CHECK(error_of(d).empty());
    d.rules["spells"] = json::parse(R"({"gem_unlock_levels": [1, 1, 20]})");
    CHECK(error_of(d).find("gem_unlock_levels must be non-decreasing levels within 1..max_level") != std::string::npos);
  }
  SECTION("the unmodified documents are valid") { CHECK(error_of(shipped()).empty()); }
}

TEST_CASE("shipped models: every mob, npc, race and gender resolves; reach follows the model", "[content][models]") {
  const Content c = load_content(EF_CONTENT_DIR);
  REQUIRE(c.find_model("humanoid") != nullptr);
  for (const auto& m : c.mobs) {
    const ModelDef* md = c.find_model(m.model);
    REQUIRE(md != nullptr);
    CHECK(m.collision_radius == md->collision_radius);
  }
  for (const auto& r : c.races) {
    auto it = std::find_if(c.race_appearance.begin(), c.race_appearance.end(), [&](const RaceAppearance& a) { return a.race == r.id; });
    REQUIRE(it != c.race_appearance.end());
    for (const auto& model : it->models) CHECK(c.find_model(model) != nullptr);
  }
  const ItemDef* sword = c.find_item("training_sword");
  REQUIRE(sword != nullptr);
  REQUIRE(c.find_item_visual(sword->visual) != nullptr);
  CHECK(c.find_item_visual(sword->visual)->slot == "main_hand");
}

TEST_CASE("model and appearance references are checked", "[content][models]") {
  auto d = shipped();
  d.mobs["mobs"][0]["model"] = "no_such_model";
  d.npcs["npcs"][0]["model"] = "ghost_model";
  d.models["models"][0]["collision_radius"] = 0;
  d.models["models"][0]["animations"] = "no_map";
  d.appearance["races"].erase(d.appearance["races"].begin());  // highlander loses its look
  d.appearance["races"][0]["male"]["model"] = "nobody";
  d.appearance["classes"][0]["held"]["off_hand"] = "training_sword";  // a main-hand item
  d.appearance["classes"][1]["held"]["main_hand"] = "cracked_carapace";  // no visual
  d.items["items"][0]["visual"] = "nothing";
  const std::string msg = error_of(d);
  CHECK(msg.find("mob 'ember_rat': unknown model 'no_such_model'") != std::string::npos);
  CHECK(msg.find("unknown model 'ghost_model'") != std::string::npos);
  CHECK(msg.find("collision_radius must be 0.05..15") != std::string::npos);
  CHECK(msg.find("unknown animation map 'no_map'") != std::string::npos);
  CHECK(msg.find("race 'highlander': no entry in appearance.json") != std::string::npos);
  CHECK(msg.find("male uses unknown model 'nobody'") != std::string::npos);
  CHECK(msg.find("belongs in main_hand, not off_hand") != std::string::npos);
  CHECK(msg.find("holds item 'cracked_carapace', which has no visual") != std::string::npos);
  CHECK(msg.find("unknown visual 'nothing'") != std::string::npos);
}

TEST_CASE("models.json and appearance.json are required on disk", "[content][models]") {
  namespace fs = std::filesystem;
  const fs::path dir = fs::temp_directory_path() / ("emberfall_content_models_" + std::to_string(::getpid()));
  fs::remove_all(dir);
  fs::copy(EF_CONTENT_DIR, dir, fs::copy_options::recursive);
  fs::remove(dir / "appearance.json");
  try {
    load_content(dir);
    FAIL("expected ContentError");
  } catch (const ContentError& e) {
    CHECK(std::string(e.what()).find("appearance.json") != std::string::npos);
  }
  fs::copy_file(fs::path(EF_CONTENT_DIR) / "appearance.json", dir / "appearance.json");
  std::ofstream(dir / "models.json") << R"({"models": [], "animation_maps": [], "item_visuals": []})";
  try {
    load_content(dir);
    FAIL("expected ContentError for an empty model catalog");
  } catch (const ContentError& e) {
    CHECK(std::string(e.what()).find("at least one model") != std::string::npos);
  }
  fs::remove_all(dir);
}

TEST_CASE("rivers and bridges in a zone's terrain are parsed and range-checked", "[content][rivers]") {
  auto d = docs(good_races());
  const auto plain = parse_content(d);
  const std::uint32_t plain_hash = plain.find_zone("z")->layout_hash;
  d.zones["zones"][0]["terrain"] = json::parse(R"({"base":0,
    "rivers":[{"points":[[-20,0],[20,0]],"width":4,"bank":2,"level":-0.3,"depth":0.8}],
    "bridges":[{"x":0,"z":0,"yaw":0,"length":8,"width":3,"deck":0.2}]})");
  const auto c = parse_content(d);
  const ZoneDef* z = c.find_zone("z");
  REQUIRE(z != nullptr);
  REQUIRE(z->terrain.rivers.size() == 1);
  CHECK(z->terrain.rivers[0].points.size() == 4);
  REQUIRE(z->terrain.bridges.size() == 1);
  CHECK(z->terrain.ground(0.0f, 0.0f) == Catch::Approx(-1.1f));
  CHECK(z->ground_at(0.0f, 0.0f) == Catch::Approx(0.2f));  // walkers stand on the deck
  CHECK(z->ground_at(0.0f, 1.0f) == Catch::Approx(0.2f));
  CHECK(z->ground_at(6.0f, 0.0f) == Catch::Approx(z->terrain.ground(6.0f, 0.0f)));  // past the deck's end: the bed
  CHECK(z->layout_hash != plain_hash);  // the client must carve the same channel

  // Only a zone with rivers or bridges hashes them: an empty list leaves every other zone's hash alone.
  d.zones["zones"][0]["terrain"] = json::parse(R"({"base":0,"rivers":[],"bridges":[]})");
  CHECK(parse_content(d).find_zone("z")->layout_hash == plain_hash);

  const auto bad = [&](const char* terrain) {
    auto b = docs(good_races());
    b.zones["zones"][0]["terrain"] = json::parse(terrain);
    return error_of(b);
  };
  CHECK(bad(R"({"rivers":[{"points":[[0,0]]}]})").find("points must be 2..256") != std::string::npos);
  CHECK(bad(R"({"rivers":[{"points":[[0,0],[1,"x"]]}]})").find("each must be a finite [x, z]") != std::string::npos);
  CHECK(bad(R"({"rivers":[{"points":[[0,0],[1e39,0]]}]})").find("each must be a finite [x, z]") != std::string::npos);
  CHECK(bad(R"({"rivers":[{"points":[[0,0],[5,0]],"width":0}]})").find("width 2..60") != std::string::npos);
  CHECK(bad(R"({"rivers":{"points":[]}})").find("rivers must be an array") != std::string::npos);
  CHECK(bad(R"({"bridges":[{"x":0,"z":0,"deck":0,"length":500}]})").find("length 2..120") != std::string::npos);
  CHECK(bad(R"({"bridges":[{"x":0,"z":0}]})").find("deck") != std::string::npos);
  CHECK(bad(R"({"bridges":[7]})").find("must be an object") != std::string::npos);
}

TEST_CASE("a zone's roads are parsed, range-checked and hashed", "[content][roads]") {
  auto d = docs(good_races());
  const std::uint32_t plain_hash = parse_content(d).find_zone("z")->layout_hash;
  d.zones["zones"][0]["roads"] = json::parse(R"([{"kind":"street","width":6,"points":[[-8,0],[8,0]]},{"kind":"street","width":10,"points":[[0,5]]}])");
  const auto c = parse_content(d);
  const ZoneDef* z = c.find_zone("z");
  REQUIRE(z != nullptr);
  REQUIRE(z->roads.size() == 2);
  CHECK(z->roads[0].half_width == Catch::Approx(3.0f));
  CHECK(on_road(z->roads, 0.0f, 2.9f));
  CHECK(on_road(z->roads, 0.0f, 9.9f));  // the plaza
  CHECK_FALSE(on_road(z->roads, 9.0f, 9.0f));
  CHECK(z->layout_hash != plain_hash);  // the client must predict on the same roads
  d.zones["zones"][0]["roads"] = json::array();
  CHECK(parse_content(d).find_zone("z")->layout_hash == plain_hash);

  const auto bad = [&](const char* roads) {
    auto b = docs(good_races());
    b.zones["zones"][0]["roads"] = json::parse(roads);
    return error_of(b);
  };
  CHECK(bad(R"([{"width":0.5,"points":[[0,0]]}])").find("width must be 1..60") != std::string::npos);
  CHECK(bad(R"([{"width":4,"points":[]}])").find("points must be 1..256") != std::string::npos);
  CHECK(bad(R"([{"width":4,"points":[[0,"x"]]}])").find("each must be a finite [x, z]") != std::string::npos);
  CHECK(bad(R"([{"width":4,"points":[[1e39,0]]}])").find("each must be a finite [x, z]") != std::string::npos);
  CHECK(bad(R"({"width":4})").find("roads must be an array") != std::string::npos);
  CHECK(bad(R"([3])").find("must be an object") != std::string::npos);
}

TEST_CASE("road patrols are checked: a real road, a stretch of its points, open ground, a small group", "[content][patrol]") {
  // The shipped zones' patrols load (the generator gives every zone past the starter band some).
  const Content c = load_content(EF_CONTENT_DIR);
  const ZoneDef* fens = c.find_zone("saltmarsh_fens");
  REQUIRE(fens != nullptr);
  CHECK(std::any_of(fens->spawns.begin(), fens->spawns.end(), [](const MobSpawn& sp) { return sp.road >= 0 && sp.road_from < sp.road_to; }));
  CHECK(std::none_of(c.find_zone("emberglade")->spawns.begin(), c.find_zone("emberglade")->spawns.end(),
                     [](const MobSpawn& sp) { return sp.road >= 0; }));  // a starter zone's roads stay safe
  // Broken ones are refused.
  const auto bad = [&](const char* patrol, int count = 2) {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == "saltmarsh_fens") {
        json sp = z["spawns"][0];
        sp["count"] = count;
        sp["patrol"] = json::parse(patrol);
        z["spawns"].push_back(sp);
      }
    return error_of(d);
  };
  CHECK(bad(R"({"road":0,"from":10,"to":28})").empty());
  CHECK(bad(R"({"road":99,"from":0,"to":2})").find("names road 99, which the zone does not have") != std::string::npos);
  CHECK(bad(R"({"road":0,"from":2,"to":1})").find("needs 0 <= from < to") != std::string::npos);
  CHECK(bad(R"({"road":-1,"from":0,"to":1})").find("road must be one of the zone's roads") != std::string::npos);
  CHECK(bad(R"({"road":0,"from":0,"to":999})").find("needs 0 <= from < to") != std::string::npos);
  CHECK(bad(R"({"road":0,"from":10,"to":28})", 6).find("at most 4 strong") != std::string::npos);
  CHECK(bad(R"([0,10,28])").find("patrol must be {road, from, to}") != std::string::npos);
  // A rock between two of its points (both clear) blocks the way: every stretch between points is checked.
  {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == "saltmarsh_fens") {
        const auto& pts = z["roads"][0]["points"];
        const float mx = (pts[10][0].get<float>() + pts[11][0].get<float>()) / 2.0f;
        const float mz = (pts[10][1].get<float>() + pts[11][1].get<float>()) / 2.0f;
        z["obstacles"].push_back({{"x", mx}, {"z", mz}, {"radius", 1.5}});
        json sp = z["spawns"][0];
        sp["patrol"] = json::parse(R"({"road":0,"from":10,"to":28})");
        z["spawns"].push_back(sp);
      }
    CHECK(error_of(d).find("crosses a wall, an obstacle or the zone's edge after point 10") != std::string::npos);
  }
  // A thin post beside the way, close enough that a mob's body would brush it, blocks it too.
  {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == "saltmarsh_fens") {
        const auto& pts = z["roads"][0]["points"];
        const float ax = pts[12][0].get<float>(), az = pts[12][1].get<float>();
        const float bx = pts[13][0].get<float>(), bz = pts[13][1].get<float>();
        const float len = std::hypot(bx - ax, bz - az);
        // 0.3 m to the side of the stretch's middle, a post of 0.1 m: within a mob's 0.5 m body.
        const float mx = (ax + bx) / 2.0f - (bz - az) / len * 0.3f;
        const float mz = (az + bz) / 2.0f + (bx - ax) / len * 0.3f;
        z["obstacles"].push_back({{"x", mx}, {"z", mz}, {"radius", 0.1}});
        json sp = z["spawns"][0];
        sp["patrol"] = json::parse(R"({"road":0,"from":10,"to":28})");
        z["spawns"].push_back(sp);
      }
    CHECK(error_of(d).find("crosses a wall, an obstacle or the zone's edge after point 12") != std::string::npos);
  }
  // A dungeon has no patrols, even one given a road.
  {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == "emberwyrm_lair") {
        z["roads"] = json::array({{{"points", json::array({json::array({0, 0}), json::array({5, 0})})}, {"width", 4}}});
        json sp = z["spawns"][0];
        sp.erase("room");
        sp.erase("except");
        sp["x"] = 0;
        sp["z"] = 0;
        sp["patrol"] = json::parse(R"({"road":0,"from":0,"to":1})");
        z["spawns"].push_back(sp);
      }
    CHECK(error_of(d).find("is outdoors only") != std::string::npos);
  }
}

TEST_CASE("Phase 85: what a raid is to do together has to be possible", "[content][raidfight]") {
  CHECK(error_of(shipped()).empty());
  const auto bad = [](const char* mob, const char* what, const char* key, const json& value) {
    auto d = shipped();
    for (auto& m : d.mobs["mobs"])
      if (m["id"] == mob)
        for (auto& s : m["specials"])
          if (s.value("kind", "") == what || s["type"] == what || s.contains(what)) {
            s[key] = value;
            return error_of(d);
          }
    return std::string("nothing to change");
  };
  const auto has = [](const std::string& err, const char* what) {
    INFO(err);
    CHECK(err.find(what) != std::string::npos);
  };
  has(bad("old_ashback", "share", "kind", "weep"), "unknown kind 'weep'");
  has(bad("old_ashback", "share", "shape", "cone"), "what people are to stand in is a circle");
  has(bad("old_ashback", "share", "spots", 3), "a shared strike is one circle at its target");
  has(bad("old_ashback", "share", "warn", 2.0), "nobody could get there in time");
  has(bad("old_ashback", "share", "need", 2), "'need' and 'apart' are for marks to hold");
  has(bad("broodwarden_sethra", "hold", "need", 7), "marks to hold need 'need' of 1..6 people in each");
  has(bad("broodwarden_sethra", "hold", "need", 5), "its marks need more people than the smallest raid has");
  has(bad("broodwarden_sethra", "hold", "apart", 2.0), "marks to hold lie 'apart' metres off");
  has(bad("broodwarden_sethra", "hold", "apart", 3.5), "its marks would run into each other");
  has(bad("gatewarden_korrum", "stacks", "stacks", 21), "stacks must be 2..20");
  has(bad("gatewarden_korrum", "stacks", "effect", "kiln_breath_55"), "what stacks up has to last");
  has(bad("old_ashback", "share", "stacks", 3), "only a proc or cast lays its effect on again and again");
  has(bad("mason_orrek", "bond", "mob", "nobody"), "its bond is with unknown mob 'nobody'");
  has(bad("mason_orrek", "bond", "mob", "old_ashback"), "'old_ashback' is not bound to it in turn");
  has(bad("mason_orrek", "bond", "seconds", 3), "a bond needs 'seconds' of 5..60");
  has(bad("mason_orrek", "bond", "value", 0), "a bond needs the 'value' of its health");
  auto d = shipped();
  for (auto& m : d.mobs["mobs"])
    if (m["id"] == "old_ashback") m["spell_mult"] = 11;
  has(error_of(d), "spell_mult must be over 0, and 10 at the most");
  d = shipped();
  for (auto& z : d.zones["zones"])
    if (z["id"] == "emberwyrm_lair")
      for (auto& s : z["spawns"])
        if (s.contains("except")) s["except"] = "six";
  has(error_of(d), "'except' is a list of room numbers");
  for (auto& z : d.zones["zones"])
    if (z["id"] == "emberwyrm_lair")
      for (auto& s : z["spawns"])
        if (s.contains("except")) s["except"] = nlohmann::json::array({4294967297LL});  // (no room 1)
  has(error_of(d), "'except' is a list of room numbers");
}

TEST_CASE("Phase 36: city life: the watch walks rounds, townsfolk run errands by day, and both are checked", "[content][patrol][civilian]") {
  const Content c = load_content(EF_CONTENT_DIR);
  for (const char* hub : {"emberhold", "thornwood", "cragmouth"}) {
    const ZoneDef* z = c.find_zone(hub);
    REQUIRE(z != nullptr);
    int rounds = 0, night_watch = 0, folk = 0, posts = 0;
    for (const auto& sp : z->spawns) {
      const MobDef* m = c.find_mob(sp.mob);
      REQUIRE(m != nullptr);
      if (m->civilian) {
        ++folk;
        CHECK(sp.hours == SpawnHours::Day);
        CHECK(sp.linger);
        CHECK(sp.route.size() / 2 >= 3);  // (x, z) pairs: three stops or more
      } else if (!sp.route.empty()) {
        ++rounds;
        night_watch += sp.hours == SpawnHours::Night ? 1 : 0;
      } else {
        ++posts;
      }
    }
    CHECK(rounds >= 3);
    CHECK(night_watch >= 1);
    CHECK(folk >= 5);
    CHECK(posts >= 2);  // the gate pair keeps its post
  }
  // A townsperson never fights and drops nothing.
  const MobDef* folk = c.find_mob("emberhold_townsman");
  REQUIRE(folk != nullptr);
  CHECK(folk->civilian);
  CHECK(folk->aggro_radius == 0.0f);
  CHECK(folk->loot.empty());

  // Broken routes are refused.
  const auto bad = [&](const char* patrol, const char* extra = nullptr, const char* zone = "saltmarsh_fens") {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == zone) {
        json sp = z["spawns"][0];
        sp.erase("room");
        sp.erase("except");
        sp["x"] = 0;
        sp["z"] = 0;
        sp["count"] = 1;
        if (patrol) sp["patrol"] = json::parse(patrol);
        if (extra) sp.update(json::parse(extra));
        z["spawns"].push_back(sp);
      }
    return error_of(d);
  };
  const auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  CHECK(bad(R"({"route":[[0,0],[3,0],[3,3]],"loop":true})").empty());
  CHECK(has(bad(R"({"route":[[0,0],[3,0]],"road":0})"), "a patrol follows a road or a route, not both"));
  CHECK(has(bad(R"({"route":5})"), "route must be an array of [x, z] points"));
  CHECK(has(bad(R"({"route":[[0,0],[1]]})"), ".route[1]: must be [x, z]"));
  CHECK(has(bad(R"({"route":[]})"), "route has no points"));
  CHECK(has(bad(R"({"route":[[0,0]]})"), "needs 2..24 points"));
  CHECK(has(bad(R"({"route":[[0,0],[3,0]],"loop":true})"), "needs 3 or more points to loop"));
  CHECK(has(bad(R"({"route":[[0,0],[99999,0]]})"), "point 1 is outside bounds"));
  CHECK(has(bad(R"({"route":[[0,0],[1e20,0],[5,5]],"loop":true})"), "point 1 is outside bounds"));  // never swept
  CHECK(has(bad(R"({"road":0,"from":10,"to":28,"linger":true})"), "sets loop or linger with no route"));
  CHECK(has(bad(nullptr, R"({"hours":"dusk"})"), "hours must be any, day or night"));
  CHECK(has(bad(R"({"route":[[0,0],[3,0]]})", R"({"count":6})"), "is at most 4 strong"));
  CHECK(has(bad(R"({"route":[[0,0],[3,0]]})", nullptr, "emberwyrm_lair"), "is outdoors only"));
  // A route through a house is refused (each leg is swept with a mob's body, the loop's closing leg too).
  {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == "saltmarsh_fens") {
        z["obstacles"].push_back({{"x", -5}, {"z", 10}, {"radius", 1.0}});
        json sp = z["spawns"][0];
        sp["x"] = -10;
        sp["z"] = 0;
        sp["patrol"] = json::parse(R"({"route":[[-10,0],[10,0],[0,20]],"loop":true})");
        z["spawns"].push_back(sp);
        json sp2 = sp;
        sp2["patrol"] = json::parse(R"({"route":[[-10,0],[10,0],[0,20]]})");  // not a loop: no closing leg
        z["spawns"].push_back(sp2);
      }
    const std::string err = error_of(d);
    INFO(err);
    CHECK(err.find("crosses a wall or an obstacle after point 2") != std::string::npos);  // (0,20) back to (-10,0)
    CHECK(err.find("after point 1") == std::string::npos);  // (10,0) to (0,20) clears the rock
  }
  // A townsperson with a fight in it, or a monster in a city, is refused.
  {
    auto d = shipped();
    for (auto& m : d.mobs["mobs"])
      if (m["id"] == "emberhold_townsman") m["aggro_radius"] = 12;
    CHECK(error_of(d).find("a civilian has no aggro, assist, specials or loot") != std::string::npos);
  }
  {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == "emberhold") z["spawns"].push_back({{"mob", "warren_rat"}, {"x", 0}, {"z", 30}, {"count", 1}, {"radius", 0}});
    CHECK(error_of(d).find("hubs hold only guards and townsfolk, not 'warren_rat'") != std::string::npos);
  }
}

TEST_CASE("Phase 37: townsfolk and guards have things to say, and broken barks are refused", "[content][town]") {
  const Content c = load_content(EF_CONTENT_DIR);
  for (const auto& m : c.mobs) {
    if ((!m.civilian && !m.guard) || c.delves.stands_about(m.id)) continue;
    INFO(m.id);
    REQUIRE(m.bark_set >= 0);  // every townsperson and guard talks
    const BarkSet& b = c.social.barks[static_cast<std::size_t>(m.bark_set)];
    CHECK(b.id == m.barks);
    CHECK_FALSE(b.day.empty());
    CHECK_FALSE(b.hail.empty());
    CHECK_FALSE(b.alarm.empty());  // a townsperson cries out, a guard answers
    CHECK_FALSE(b.homeward.empty());
    if (m.guard) CHECK_FALSE(b.night.empty());  // the night watch talks too
    if (m.guard) CHECK_FALSE(b.warn.empty());   // Phase 40: and orders off those its city threatens
  }
  CHECK(c.social.fear_radius < c.social.call_radius);  // the watch is called from farther off than the fight is seen
  CHECK(c.social.hide_min_seconds <= c.social.hide_max_seconds);

  const auto with_town = [&](const std::function<void(json&)>& change) {
    auto d = shipped();
    change(d.social["town"]);
    return error_of(d);
  };
  const auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  CHECK(with_town([](json&) {}).empty());
  CHECK(has(with_town([](json& t) { t["fear_radius"] = 0; }), "social.town.fear_radius must be 1..100"));
  CHECK(has(with_town([](json& t) { t["hide_seconds"] = json::array({60, 30}); }), "social.town.hide_seconds must be [min, max]"));
  CHECK(has(with_town([](json& t) { t["hide_seconds"] = 30; }), "'hide_seconds' must be [min, max] seconds"));
  CHECK(has(with_town([](json& t) { t["barks"][0]["every"] = json::array({5, 10}); }), "every must be [min, max] seconds with 10 <= min"));
  CHECK(has(with_town([](json& t) { t["barks"][0]["hail"].push_back("Hello, {name}."); }), "may hold no placeholder but {player}"));
  CHECK(has(with_town([](json& t) { t["barks"][0]["hail"].push_back("Hi {pla{player}yer}."); }), "may hold no placeholder but {player}"));
  CHECK(with_town([](json& t) { t["barks"][0]["hail"].push_back("{player}, {player}!"); }).empty());
  CHECK(has(with_town([](json& t) { t["barks"][0]["day"].push_back("Hello, {player}."); }), "only hail and warn lines name the player"));
  // Phase 40: guards warn off.
  CHECK(with_town([](json& t) { t["barks"][0]["warn"] = json::array({"Off with you, {player}."}); }).empty());
  CHECK(has(with_town([](json& t) { t["barks"][0]["warn"] = json::array({"Off with you, {name}."}); }), "may hold no placeholder but {player}"));
  CHECK(has(with_town([](json& t) { t["warn_seconds"] = 1; }), "social.town.warn_seconds must be 2..60"));
  CHECK(has(with_town([](json& t) { t["warn_forget_seconds"] = 4000; }), "social.town.warn_forget_seconds must be 0..3600"));
  CHECK(has(with_town([](json& t) { t["barks"][0]["day"].push_back(std::string(201, 'x')); }), "must be 1-200 characters"));
  CHECK(has(with_town([](json& t) { t["barks"][0]["day"].push_back("tab\there"); }), "must not hold control characters"));
  CHECK(has(with_town([](json& t) { t["barks"].push_back(t["barks"][0]); }), "is listed twice"));
  CHECK(has(with_town([](json& t) { t["barks"][0]["dusk"] = json::array({"Evening."}); }), "unknown key 'dusk'"));
  CHECK(has(with_town([](json& t) { t["barks"].push_back({{"id", "mute"}, {"every", json::array({60, 90})}}); }), "'mute': has no lines"));
  {
    auto d = shipped();
    for (auto& m : d.mobs["mobs"])
      if (m["id"] == "emberhold_townsman") m["barks"] = "nobody";
    CHECK(has(error_of(d), "unknown barks 'nobody'"));
  }
}

TEST_CASE("Phase 39: the wild peoples keep camps round their fires, and broken camps are refused", "[content][camp]") {
  const Content c = load_content(EF_CONTENT_DIR);
  int camps = 0;
  std::set<std::string> peoples;
  for (const auto& z : c.zones)
    for (const auto& sp : z.spawns) {
      if (!sp.camp) continue;
      ++camps;
      INFO(z.id << " camp of " << sp.mob);
      CHECK(z.kind == "outdoor");
      CHECK_FALSE(sp.patrols());
      CHECK(sp.count >= 2);  // a watch and at least one sleeper
      const MobDef* m = c.find_mob(sp.mob);
      REQUIRE(m != nullptr);
      REQUIRE(m->bark_set >= 0);  // each people talks in its own voice
      const BarkSet& b = c.social.barks[static_cast<std::size_t>(m->bark_set)];
      peoples.insert(b.id);
      CHECK_FALSE(b.day.empty());
      CHECK_FALSE(b.night.empty());  // the watch talks of the night
      CHECK_FALSE(b.alarm.empty());  // and anyone who spots an intruder cries out
      CHECK_FALSE(b.errand.empty());  // Phase 41: and one setting out on an errand says so
      // Phase 43: and comes home with something, held in both arms.
      CHECK(b.finds.size() >= 2);
      for (const auto& f : b.finds) {
        const ItemVisualDef* v = c.find_item_visual(f.carry);
        REQUIRE(v != nullptr);
        CHECK(v->slot == "carry");
        CHECK_FALSE(f.home.empty());
      }
      CHECK(m->aggro_radius > 0.0f);
    }
  CHECK(camps >= 40);
  CHECK(peoples.size() == 5);  // brigands, skulks, mirefolk, the cult and the giant clans
  CHECK(c.social.camp_doze_aggro_mult < 1.0f);

  const auto has = [](const std::string& err, const char* what) {
    INFO(err);
    return err.find(what) != std::string::npos;
  };
  const auto with_camp = [&](const std::function<void(json&)>& change) {
    auto d = shipped();
    change(d.social["camp"]);
    return error_of(d);
  };
  CHECK(with_camp([](json&) {}).empty());
  CHECK(has(with_camp([](json& k) { k["seat_radius"] = 0.5; }), "social.camp.seat_radius must be 1.5..8"));
  CHECK(has(with_camp([](json& k) { k["doze_aggro_mult"] = 2; }), "social.camp.doze_aggro_mult must be 0..1"));
  CHECK(has(with_camp([](json& k) { k["rouse_seconds"] = -1; }), "social.camp.rouse_seconds must be 0..600"));
  CHECK(has(with_camp([](json& k) { k["snore"] = true; }), "social.camp: unknown key 'snore'"));
  // Phase 41: day errands.
  CHECK(c.social.camp_errand_min_distance > c.social.camp_seat_radius + 10.0f);  // out of the camp, not round it
  CHECK(has(with_camp([](json& k) { k["errand_gap_seconds"] = json::array({5, 60}); }), "social.camp.errand_gap_seconds must be [min, max] with 10"));
  CHECK(has(with_camp([](json& k) { k["errand_gap_seconds"] = 60; }), "'errand_gap_seconds' must be [min, max] seconds"));
  CHECK(has(with_camp([](json& k) { k["errand_distance"] = json::array({30, 20}); }), "social.camp.errand_distance must be [min, max] with 8"));
  CHECK(has(with_camp([](json& k) { k["errand_distance"] = json::array({20, 70}); }), "social.camp.errand_distance must be [min, max] with 8"));
  CHECK(has(with_camp([](json& k) { k.erase("errand_distance"); }), "'errand_distance' must be [min, max] metres"));
  CHECK(has(with_camp([](json& k) { k["errand_linger_seconds"] = json::array({-1, 5}); }), "social.camp.errand_linger_seconds must be [min, max] with 0"));
  {
    auto d = shipped();
    for (auto& b : d.social["town"]["barks"])
      if (b["id"] == "brigand_camp") b["errand"].push_back("Off to rob {player}.");
    CHECK(has(error_of(d), "only hail and warn lines name the player"));
  }
  // Phase 43: what an errand-goer brings home.
  const auto with_brigands = [&](const std::function<void(json&)>& change) {
    auto d = shipped();
    for (auto& b : d.social["town"]["barks"])
      if (b["id"] == "brigand_camp") change(b);
    return error_of(d);
  };
  CHECK(has(with_brigands([](json& b) { b["finds"][0]["carry"] = "carry_anvil"; }), "find 'carry_anvil': unknown item visual"));
  CHECK(has(with_brigands([](json& b) { b["finds"][0]["carry"] = "sword_basic"; }), "find 'sword_basic': its visual's slot must be carry"));
  CHECK(has(with_brigands([](json& b) { b["finds"][0]["home"] = json::array(); }), "needs at least one home line"));
  CHECK(has(with_brigands([](json& b) { b["finds"][1]["home"].push_back("For you, {player}."); }), "only hail and warn lines name the player"));
  CHECK(has(with_brigands([](json& b) { b["finds"].push_back(b["finds"][0]); }), "is listed twice"));
  CHECK(has(with_brigands([](json& b) { b.erase("errand"); }), "has finds but no errand lines"));
  CHECK(has(with_brigands([](json& b) { b["finds"][0]["weight"] = 3; }), "unknown key 'weight'"));
  CHECK(has(with_brigands([](json& b) { b["finds"] = "firewood"; }), "finds: must be an array"));
  {
    auto d = shipped();
    for (auto& v : d.models["item_visuals"])
      if (v["id"] == "carry_rock") v["slot"] = "arms";
    CHECK(has(error_of(d), "item visual 'carry_rock': slot must be main_hand, off_hand, back, head, carry, stock, ware or cook"));
    auto d2 = shipped();
    for (auto& it : d2.items["items"])
      if (it.contains("visual")) {
        it["visual"] = "carry_sack";
        break;
      }
    CHECK(has(error_of(d2), "is carried in the arms, not worn"));
  }
  // Phase 44: what a find leaves by the fire, and where.
  CHECK(has(with_brigands([](json& b) { b["finds"][0]["left"] = "stock_anvil"; }), "find 'carry_firewood': unknown left visual 'stock_anvil'"));
  CHECK(has(with_brigands([](json& b) { b["finds"][0]["left"] = "carry_sack"; }), "find 'carry_firewood': its left visual's slot must be stock"));
  CHECK(with_brigands([](json& b) { b["finds"][0] = {{"carry", b["finds"][0]["carry"]}, {"home", b["finds"][0]["home"]}}; }).empty());  // (it leaves nothing)
  {
    auto d = shipped();
    for (auto& it : d.items["items"])
      if (it.contains("visual")) {
        it["visual"] = "stock_sack";
        break;
      }
    CHECK(has(error_of(d), "is left by a camp's fire, not worn"));
  }
  CHECK(c.social.camp_stock_radius >= c.social.camp_seat_radius + 1.5f);
  CHECK(c.social.camp_stock_piles >= 2);
  CHECK(has(with_camp([](json& k) { k["stock_seconds"] = json::array({900, 480}); }), "social.camp.stock_seconds must be [min, max] with 10"));
  CHECK(has(with_camp([](json& k) { k["stock_piles"] = 8; }), "social.camp.stock_piles must be 0..7"));
  CHECK(has(with_camp([](json& k) { k["stock_pile_max"] = 0; }), "social.camp.stock_pile_max must be 1..5"));
  CHECK(has(with_camp([](json& k) { k["stock_radius"] = 3.5; }), "social.camp.stock_radius must be at least seat_radius + 1.5"));
  // A camp out in the open ground of a zone, changed one way or another.
  const auto camp = [&](const char* extra, const char* zone = "saltmarsh_fens") {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == zone) {
        json sp = {{"mob", "marsh_smuggler"}, {"x", 0}, {"z", 0}, {"count", 3}, {"radius", 10}, {"camp", true}};
        if (extra) sp.update(json::parse(extra));
        z["spawns"].push_back(sp);
        z["obstacles"] = json::array();  // (nothing in the way but what a test puts there)
        z["walls"] = json::array();
      }
    return error_of(d);
  };
  CHECK(camp(nullptr).empty());
  CHECK(has(camp(R"({"patrol":{"route":[[0,0],[5,0]]}})"), "stays at its fire (no patrol)"));
  CHECK(has(camp(R"({"hours":"night"})"), "is out at every hour (hours any)"));
  CHECK(has(camp(R"({"count":9})"), "sleeps at most 8 round its fire"));
  CHECK(has(camp(R"({"camp":"yes"})"), "'camp'"));
  {
    auto d = shipped();
    for (auto& z : d.zones["zones"])
      if (z["id"] == "saltmarsh_fens") {
        z["obstacles"] = json::array({{{"x", 0.0}, {"z", 2.8}, {"radius", 0.6}}});  // on seat 1 of four (seat 0 is due east, seat 1 due +z)
        z["walls"] = json::array();
        z["spawns"].push_back({{"mob", "marsh_smuggler"}, {"x", 0}, {"z", 0}, {"count", 4}, {"radius", 10}, {"camp", true}});
      }
    CHECK(has(error_of(d), "seat 1 is outside the zone or inside a wall or obstacle"));
  }
  CHECK(has(camp(R"({"x":-449})"), "seat 1 is outside the zone"));  // (seat 0, due east, is inside)
}

TEST_CASE("mounts: the shipped mounts ride outdoors, and the rules hold a road bonus", "[content][mounts]") {
  const Content c = load_content(EF_CONTENT_DIR);
  CHECK(c.rules.movement.road_speed_pct > 0.0f);
  int mounts = 0;
  for (const auto& it : c.items) {
    if (it.kind != "mount") continue;
    ++mounts;
    const AbilityDef* a = c.find_item_effect(it.click.effect);
    REQUIRE(a != nullptr);
    CHECK(a->outdoors);
    CHECK(grants_mount(*a));
    CHECK(it.click.cast_time > 0.0f);
    for (const auto& e : a->effects)
      if (e.type == EffectType::Mount) CHECK(c.find_model(e.ref) != nullptr);
  }
  CHECK(mounts >= 3);
  // Each city's stablemaster sells them.
  for (const char* hub : {"emberhold", "thornwood", "cragmouth"}) {
    const auto it = std::find_if(c.npcs.begin(), c.npcs.end(), [&](const NpcDef& n) { return n.id == std::string(hub) + "_stablemaster_corran"; });
    REQUIRE(it != c.npcs.end());
    CHECK(it->zone == hub);
    CHECK(std::any_of(it->stock.begin(), it->stock.end(), [&](const auto& s) { return c.find_item(s.item)->kind == "mount"; }));
  }
  // Phase 35: mounts found, not bought: rare boss drops (rolled before anything else on the table, so the drop cap
  // never cuts them) and a quest's reward.
  for (const auto& [boss, item] : {std::pair{"the_cinder_foreman", "cinderhound_collar"}, {"the_root_mother", "gloomweaver_saddle"},
                                   {"the_emberwyrm", "obsidian_carapace_bridle"}}) {
    const MobDef* m = c.find_mob(boss);
    REQUIRE(m != nullptr);
    const LootTable* t = c.find_loot(m->loot);
    REQUIRE(t != nullptr);
    REQUIRE_FALSE(t->drops.empty());
    CHECK(t->drops.front().item == item);
    CHECK(t->drops.front().chance > 0.0f);
    CHECK(t->drops.front().chance <= 0.1f);
    CHECK(c.find_item(item)->kind == "mount");
  }
  const QuestDef* q = c.find_quest("drakeling_eggs");
  REQUIRE(q != nullptr);
  CHECK(std::any_of(q->items.begin(), q->items.end(), [](const QuestRewardItem& r) { return r.item == "steppe_drakeling_harness"; }));
  CHECK(c.find_item("steppe_drakeling_harness")->no_trade);
  // Travel forms: Druid and Shaman spells, a mount effect marked as a form.
  for (const char* id : {"thornhide_form", "greypelt_form", "ghostpelt_form", "rimepelt_form"}) {
    const AbilityDef* a = c.find_spell(id);
    REQUIRE(a != nullptr);
    CHECK(grants_form(*a));
    CHECK(a->outdoors);
    CHECK(a->target == TargetType::Self);
    CHECK((a->class_id == "druid" || a->class_id == "shaman"));
  }
}
