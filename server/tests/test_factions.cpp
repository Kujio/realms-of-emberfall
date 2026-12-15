// Phase 6d: faction standing, regard tiers, guards that attack only foes, kill consequences,
// service NPCs refusing the disliked, illusions fooling a faction, and standings that persist.
#include <catch2/catch_test_macros.hpp>

#include "db/sqlite_repository.hpp"
#include "game/factions.hpp"
#include "zone_support.hpp"

using namespace zt;

TEST_CASE("regard tiers, attack-on-sight and refusal thresholds", "[factions]") {
  CHECK(regard_of(2000) == Regard::Ally);
  CHECK(regard_of(1100) == Regard::Ally);
  CHECK(regard_of(1099) == Regard::Warmly);
  CHECK(regard_of(0) == Regard::Indifferent);
  CHECK(regard_of(-99) == Regard::Indifferent);
  CHECK(regard_of(-100) == Regard::Apprehensive);
  CHECK(regard_of(-500) == Regard::Dubious);
  CHECK(regard_of(-750) == Regard::Threatening);
  CHECK(regard_of(-1000) == Regard::Scowls);
  CHECK_FALSE(attacks_on_sight(Regard::Dubious));
  CHECK(attacks_on_sight(Regard::Threatening));
  CHECK(refuses_service(Regard::Dubious));
  CHECK_FALSE(refuses_service(Regard::Apprehensive));
  CHECK(std::string(regard_text(Regard::Scowls)).find("ready to attack") != std::string::npos);
  FactionStandings fs;
  CHECK(fs.earned("x") == 0);
  CHECK(fs.add("x", 30) == 30);
  CHECK(fs.add("x", -50) == -20);
  CHECK(fs.add("x", -100000) == 2 * kFactionMin);
  CHECK(clamp_standing(5000) == kFactionMax);
}

TEST_CASE("shipped factions: every mob has one, citizens start liked by their city", "[factions][content]") {
  const Content& c = content();
  for (const auto& m : c.mobs) CHECK(c.find_faction(m.faction));
  for (const auto& city : c.cities) {
    INFO(city.id);
    const ZoneDef* z = c.find_zone(city.zone);
    REQUIRE(z);
    // The hub's services belong to its watch, and its races start out amiable with it.
    std::string watch;
    for (const auto& n : c.npcs)
      if (n.zone == z->id && n.role == "banker") watch = n.faction;
    REQUIRE_FALSE(watch.empty());
    const FactionDef* f = c.find_faction(watch);
    REQUIRE(f);
    for (const auto& r : c.races)
      if (std::find(r.cities.begin(), r.cities.end(), city.id) != r.cities.end()) CHECK(regard_of(f->standing_for(r.id, 0)) == Regard::Amiably);
    // And it has guards.
    bool guards = false;
    for (const auto& sp : z->spawns)
      if (const MobDef* m = c.find_mob(sp.mob); m && m->faction == watch) guards = true;
    CHECK(guards);
  }
}

TEST_CASE("guards leave friends alone and attack those their city hates", "[factions][zone]") {
  Zone zone(test_zone(), content(), kDt, 31);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId guard = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId friendly = zone.add_player(as_class(at(10, 0, "Citizen", 20), "warrior"));
  auto villain_init = as_class(at(-10, 0, "Villain", 20), "warrior");
  villain_init.factions = {{"emberhold_watch", -1500}};
  const EntityId villain = zone.add_player(villain_init);
  for (int i = 0; i < 40; ++i) zone.tick(++t, sink);
  CHECK_FALSE(zone.find_mob(guard)->threat.contains(friendly));
  CHECK(zone.find_mob(guard)->threat.contains(villain));
  // Considering shows the regard.
  zone.set_target(villain, guard, sink);
  auto info = sink.last<proto::TargetInfo>(villain);
  REQUIRE(info);
  CHECK(info->regard == static_cast<std::uint8_t>(Regard::Scowls));
  CHECK(info->faction == "The Emberhold Watch");
  zone.set_target(friendly, guard, sink);
  CHECK(sink.last<proto::TargetInfo>(friendly)->regard == static_cast<std::uint8_t>(Regard::Amiably));  // a Highlander: +300
}

TEST_CASE("guards attack a monster led into town, call each other, and claim the kill", "[factions][zone][guards]") {
  Zone zone(test_zone(), content(), kDt, 41);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId g1 = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId g2 = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 20});
  const EntityId p = zone.add_player(as_class(at(12, 0, "Runner", 15), "warrior"));
  const EntityId w = zone.spawn_mob(mob("bandit_raider"), {24, 0, 0});
  zone.tick(++t, sink);
  // The bandit chases the player (who hit it once) toward the guards.
  MobEntity* bandit = zone.find_mob(w);
  REQUIRE(bandit);
  bandit->threat.add(p, 50.0);
  bandit->damage_by.emplace_back(zone.find(p)->char_id, 1);
  const std::uint64_t xp_before = zone.find(p)->xp;
  const std::size_t corpses_before = zone.corpse_count();
  bool engaged = false;
  bool helped = false;
  for (int i = 0; i < 20 * 60 && zone.find_mob(w) && zone.find_mob(w)->alive(); ++i) {
    zone.tick(++t, sink);
    if (const MobEntity* gm = zone.find_mob(g1); gm && gm->threat.contains(w)) engaged = true;
    if (const MobEntity* gm = zone.find_mob(g2); gm && gm->threat.contains(w)) helped = true;
  }
  CHECK(engaged);
  CHECK(helped);  // the second guard answered the call
  const MobEntity* dead = zone.find_mob(w);  // a hand-placed mob is gone once dead
  CHECK((dead == nullptr || !dead->alive()));
  // The guards did the work: no experience, and the corpse holds nothing.
  CHECK(zone.find(p)->xp == xp_before);
  CHECK(sink.chat_count(p, "The guards claim the kill.") == 1);
  REQUIRE(zone.corpse_count() == corpses_before + 1);
  for (const auto& [id, c] : zone.corpses()) {
    CHECK(c.items.empty());
    CHECK(c.coin == 0);
  }
  if (dead) CHECK(dead->npc_damage == 0);  // reset for its next life
}

TEST_CASE("the city's gate wardens catch a monster led toward town in the shipped Emberglade", "[factions][zone][guards]") {
  // Monsters never cross a zone line, so the guards that meet a train stand on the outdoor side of
  // the gate (tools/gen_world.py).
  const Content& c = content();
  const ZoneDef* glade = c.find_zone("emberglade");
  REQUIRE(glade);
  Zone zone(*glade, c, kDt, 43);
  RecordingSink sink;
  std::uint32_t t = 0;
  std::vector<EntityId> wardens;
  zone.for_each_mob([&](const MobEntity& m) {
    if (m.def->guard) wardens.push_back(m.id);
  });
  REQUIRE(wardens.size() == 2);
  const ZoneLineDef* gate = nullptr;
  for (const auto& l : glade->zone_lines)
    if (l.to == "emberhold") gate = &l;
  REQUIRE(gate);
  // A player runs for the gate with a bandit at their heels.
  const EntityId p = zone.add_player(as_class(at(gate->x + 14.0f, gate->z, "Fleeing", 6), "warrior"));
  const EntityId b = zone.spawn_mob(mob("bandit_raider"), {gate->x + 40.0f, 0.0f, gate->z});
  zone.find_mob(b)->threat.add(p, 50.0);
  bool caught = false;
  for (int i = 0; i < 20 * 30 && !caught; ++i) {
    zone.tick(++t, sink);
    for (EntityId w : wardens)
      if (const MobEntity* wm = zone.find_mob(w); wm && wm->threat.contains(b)) caught = true;
  }
  CHECK(caught);
}

TEST_CASE("guards leave a monster minding its own business alone, and never fight pets or each other", "[factions][zone][guards]") {
  Zone zone(test_zone(), content(), kDt, 42);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId g = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId w = zone.spawn_mob(mob("moss_golem"), {10, 0, 0});
  for (int i = 0; i < 20 * 20; ++i) zone.tick(++t, sink);
  CHECK_FALSE(zone.find_mob(g)->threat.contains(w));
  CHECK(zone.find_mob(w)->alive());
  const MobEntity& guard = *zone.find_mob(g);
  const MobEntity& golem = *zone.find_mob(w);
  CHECK(Zone::mobs_hostile(guard, golem));
  CHECK(Zone::mobs_hostile(golem, guard));
  CHECK_FALSE(Zone::mobs_hostile(guard, guard));
  MobEntity pet = golem;
  pet.owner = 99;
  CHECK_FALSE(Zone::mobs_hostile(guard, pet));
  CHECK_FALSE(Zone::mobs_hostile(golem, golem));
  // A monster walking home (leashing) is not a guard's target.
  MobEntity* g2 = zone.find_mob(g);
  g2->threat.add(w, 5.0);
  zone.find_mob(w)->state = AiState::Leash;
  const int hp = zone.find_mob(w)->hp;
  for (int i = 0; i < 20 * 5; ++i) zone.tick(++t, sink);
  CHECK(zone.find_mob(w)->hp >= hp);
}

TEST_CASE("killing a faction's members moves standing with it and its enemies", "[factions][zone]") {
  Zone zone(test_zone(), content(), kDt, 32);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(as_class(at(0, 0, "Hunter", 30), "warrior"));
  zone.tick(++t, sink);
  const int before = zone.standing(*zone.find(p), "emberhold_watch");
  const EntityId b = zone.spawn_mob(mob("bandit_raider"), {2, 0, 0});
  zone.find_mob(b)->damage_by.emplace_back(zone.find(p)->char_id, 1);
  zone.find_mob(b)->hp = 1;
  AbilityDef root;  // so it cannot run off at low health
  root.id = root.name = root.stack_group = "test_root";
  root.target = TargetType::Enemy;
  EffectDef held;
  held.type = EffectType::Root;
  held.duration = 600;
  root.effects.push_back(held);
  zone.force_effect(b, root, 60, sink);
  zone.tick(++t, sink);  // the player sees it
  zone.set_target(p, b, sink);
  zone.set_auto_attack(p, true, sink);
  for (int i = 0; i < 2000 && zone.find_mob(b) && zone.find_mob(b)->alive(); ++i) {
    zone.find_mob(b)->hp = 1;  // one landed blow ends it
    zone.tick(++t, sink);
  }
  REQUIRE((!zone.find_mob(b) || !zone.find_mob(b)->alive()));
  CHECK(zone.standing(*zone.find(p), "emberhold_watch") == before + 3);
  CHECK(sink.chat_count(p, "Your standing with The Emberhold Watch got better.") == 1);
  zone.tick(++t, sink);
  auto list = sink.last<proto::FactionStandings>(p);
  REQUIRE(list);
  bool listed = false;
  for (const auto& f : list->factions) listed = listed || (f.id == "emberhold_watch" && f.standing == before + 3);
  CHECK(listed);
}

TEST_CASE("service NPCs refuse the disliked; an illusion of a liked race fools them", "[factions][zone]") {
  const Content& c = content();
  const ZoneDef* hub = c.find_zone("thornwood");
  REQUIRE(hub);
  Zone zone(*hub, c, kDt, 33);
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId vendor = 0;
  zone.for_each_npc([&](const NpcEntity& n) {
    if (n.def->role == "vendor" && vendor == 0) vendor = n.id;
  });
  REQUIRE(vendor);
  const Vec3 at_v = zone.find_npc(vendor)->pos;
  auto init = as_class(at(at_v.x + 2, at_v.z, "Outcast", 20), "warrior");
  init.race = "morrok";  // -250 with the wardens: apprehensive, still served
  init.factions = {{"thornwood_wardens", -300}};  // now dubious
  const EntityId p = zone.add_player(init);
  zone.tick(++t, sink);
  zone.vendor_open(p, vendor, sink);
  CHECK_FALSE(sink.last<proto::VendorWindow>(p));
  CHECK(sink.chat_count(p, "I will not deal with the likes of you.") == 1);
  CHECK(sink.last<proto::ChatMessage>(p)->speaker == vendor);  // Phase 38: said by the vendor, over their head
  // Disguised as a Vaelith (+300 with the wardens), the vendor serves.
  AbilityDef disguise;
  disguise.id = disguise.name = disguise.stack_group = "test_disguise";
  disguise.target = TargetType::Self;
  EffectDef ill;
  ill.type = EffectType::Illusion;
  ill.duration = 600;
  ill.ref = "vaelith";
  disguise.effects.push_back(ill);
  zone.force_effect(p, disguise, 30, sink);
  zone.vendor_open(p, vendor, sink);
  CHECK(sink.last<proto::VendorWindow>(p));
}

TEST_CASE("faction standing and quest progress survive a save (schema v7)", "[factions][db]") {
  ef::db::SqliteRepository repo(":memory:");
  std::int64_t acct = 0;
  REQUIRE(repo.create_account("loyal", "h", acct) == ef::db::DbStatus::Ok);
  ef::db::CharacterRecord c;
  c.account_id = acct;
  c.name = "Loyal";
  c.race = "highlander";
  c.class_id = "warrior";
  c.city = "emberhold";
  c.zone = "emberhold";
  REQUIRE(repo.create_character(c, 4) == ef::db::DbStatus::Ok);
  c.factions = {{"emberhold_watch", 250}, {"brigands", -40}};
  c.quests = R"({"active":{"q":1}})";
  REQUIRE(repo.save_characters({c}) == ef::db::DbStatus::Ok);
  auto back = repo.load_character(acct, c.id);
  REQUIRE(back);
  REQUIRE(back->factions.size() == 2);
  CHECK(back->factions[0].first == "brigands");
  CHECK(back->factions[0].second == -40);
  CHECK(back->quests == R"({"active":{"q":1}})");
}

// Phase 19 (audit M9): standing cannot be banked past what shows. Earned standing stops where the shown
// standing tops out (Ally, 2000), so a later loss shows at once instead of eating an unseen reserve.
TEST_CASE("faction standing has no hidden reserve beyond the visible range", "[factions][zone][audit]") {
  const Content& c = content();
  Zone zone(test_zone(), c, kDt, 37);
  RecordingSink sink;
  auto init = at(0, 0, "Banker", 20);
  const EntityId p = zone.add_player(init);
  zone.tick(1, sink);
  const std::string faction = "emberhold_watch";
  REQUIRE(c.find_faction(faction));
  zone.adjust_faction(p, faction, 5000, sink);  // far past Ally
  CHECK(zone.standing(*zone.find(p), faction) == kFactionMax);
  zone.adjust_faction(p, faction, -10, sink);
  CHECK(zone.standing(*zone.find(p), faction) == kFactionMax - 10);  // the loss shows at once
  zone.adjust_faction(p, faction, -9000, sink);
  CHECK(zone.standing(*zone.find(p), faction) == kFactionMin);
  zone.adjust_faction(p, faction, 10, sink);
  CHECK(zone.standing(*zone.find(p), faction) == kFactionMin + 10);
}

// Phase 40: guards warn off a player their city threatens (but does not yet scowl at) before they attack.
namespace {

// A player whose standing with the Emberhold Watch comes out at `standing` in all.
ZonePlayerInit watch_standing(ZonePlayerInit i, int standing) {
  const FactionDef* f = content().find_faction("emberhold_watch");
  REQUIRE(f);
  i.factions = {{"emberhold_watch", standing - f->standing_for(i.race, 0)}};
  return i;
}

void run_for(Zone& zone, RecordingSink& sink, std::uint32_t& t, float seconds) {
  for (int i = 0; i < static_cast<int>(seconds * 20.0f); ++i) zone.tick(++t, sink);
}

// The guards' warn lines `to` has heard.
int warnings_heard(const RecordingSink& sink, EntityId to) {
  const int set = content().social.find_barks("emberhold_watch");
  REQUIRE(set >= 0);
  const auto& warn = content().social.barks[static_cast<std::size_t>(set)].warn;
  int n = 0;
  for (const auto& m : sink.all<proto::ChatMessage>(to))
    for (std::string line : warn) {
      const auto at = line.find("{player}");
      if (at != std::string::npos) line = line.substr(0, at);  // (the part before the name)
      if (m.channel == kChatSay && m.from_name == "an Emberhold watchman" && m.text.rfind(line, 0) == 0) {
        ++n;
        break;
      }
    }
  return n;
}

bool fights(Zone& zone, EntityId guard, EntityId p) { return zone.find_mob(guard)->threat.contains(p); }

}  // namespace

TEST_CASE("Phase 40: a guard orders off one its city threatens, and attacks only if they stay", "[factions][zone][guards][warn]") {
  REQUIRE(regard_of(-850) == Regard::Threatening);
  Zone zone(test_zone(), content(), kDt, 4001);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId g1 = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId g2 = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, -6});
  const EntityId p = zone.add_player(watch_standing(as_class(at(12, 0, "Outcast", 20), "warrior"), -850));
  sink.say_off.insert(p);  // Say switched off: the warning is meant for them, and they hear it all the same
  run_for(zone, sink, t, 1.0f);
  // One warning for the city, from whichever guard saw them first, naming them; and how long they have.
  CHECK(warnings_heard(sink, p) == 1);
  CHECK(sink.chat_count(p, "Outcast") >= 1);
  CHECK(sink.chat_count(p, "orders you off. You have 8 seconds to get out of the guards' sight.") == 1);
  CHECK_FALSE(fights(zone, g1, p));
  CHECK_FALSE(fights(zone, g2, p));
  run_for(zone, sink, t, 6.0f);  // 7 s in: still their grace
  CHECK_FALSE(fights(zone, g1, p));
  CHECK_FALSE(fights(zone, g2, p));
  CHECK(warnings_heard(sink, p) == 1);
  run_for(zone, sink, t, 3.0f);  // 10 s in: they stayed
  CHECK((fights(zone, g1, p) || fights(zone, g2, p)));
  CHECK(warnings_heard(sink, p) == 1);
}

TEST_CASE("Phase 40: one who leaves in time is let be, and is not warned twice", "[factions][zone][guards][warn]") {
  Zone zone(test_zone(), content(), kDt, 4002);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId g = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId p = zone.add_player(watch_standing(as_class(at(12, 0, "Drifter", 20), "warrior"), -850));
  run_for(zone, sink, t, 1.0f);
  REQUIRE(warnings_heard(sink, p) == 1);
  zone.gm_move(p, {"test", {120, 0, 0}, 0.0f}, sink);  // they go
  run_for(zone, sink, t, 12.0f);
  CHECK_FALSE(fights(zone, g, p));
  // Back within the minute: no second warning, and the guard attacks.
  zone.gm_move(p, {"test", {12, 0, 0}, 0.0f}, sink);
  run_for(zone, sink, t, 1.0f);
  CHECK(fights(zone, g, p));
  CHECK(warnings_heard(sink, p) == 1);

}

TEST_CASE("Phase 40: one back long after their warning is warned afresh", "[factions][zone][guards][warn]") {
  Zone zone(test_zone(), content(), kDt, 4004);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId g = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId q = zone.add_player(watch_standing(as_class(at(-12, 0, "Wanderer", 20), "warrior"), -850));
  run_for(zone, sink, t, 1.0f);
  REQUIRE(warnings_heard(sink, q) == 1);
  zone.gm_move(q, {"test", {-120, 0, 0}, 0.0f}, sink);
  run_for(zone, sink, t, 75.0f);  // past warn_seconds + warn_forget_seconds
  CHECK_FALSE(fights(zone, g, q));
  zone.gm_move(q, {"test", {-12, 0, 0}, 0.0f}, sink);
  run_for(zone, sink, t, 1.0f);
  CHECK(warnings_heard(sink, q) == 2);
  CHECK_FALSE(fights(zone, g, q));
}

TEST_CASE("Phase 40: one the city scowls at gets no warning", "[factions][zone][guards][warn]") {
  REQUIRE(regard_of(-1200) == Regard::Scowls);
  Zone zone(test_zone(), content(), kDt, 4003);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId g = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId p = zone.add_player(watch_standing(as_class(at(12, 0, "Renegade", 20), "warrior"), -1200));
  run_for(zone, sink, t, 1.0f);
  CHECK(fights(zone, g, p));
  CHECK(warnings_heard(sink, p) == 0);
  CHECK(sink.chat_count(p, "orders you off") == 0);
}

TEST_CASE("Phase 40: an odd grace with no memory still ends in an attack, and the seconds told are the seconds given", "[factions][zone][guards][warn]") {
  Content c = content();
  c.social.warn_seconds = 2.25f;      // 45 ticks: the grace ends between two of a guard's looks
  c.social.warn_forget_seconds = 0.0f;  // and nothing more is remembered
  Zone zone(test_zone(), c, kDt, 4005);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId g = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId p = zone.add_player(watch_standing(as_class(at(12, 0, "Loiterer", 20), "warrior"), -850));
  run_for(zone, sink, t, 1.0f);
  REQUIRE(warnings_heard(sink, p) == 1);
  CHECK(sink.chat_count(p, "You have 2 seconds to get out of the guards' sight.") == 1);  // (2.25 s: told 2, never 3)
  run_for(zone, sink, t, 3.0f);
  CHECK(fights(zone, g, p));
  CHECK(warnings_heard(sink, p) == 1);  // not warned over again
}

TEST_CASE("Phase 40: a fight with a hated groupmate does not pull in one the guard has not finished warning", "[factions][zone][guards][warn]") {
  Zone zone(test_zone(), content(), kDt, 4006);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId g = zone.spawn_mob(mob("emberhold_watchman"), {0, 0, 0});
  const EntityId villain = zone.add_player(watch_standing(as_class(at(12, 0, "Villain", 20), "warrior"), -1200));
  const EntityId mate = zone.add_player(watch_standing(as_class(at(13, 1, "Hanger", 20), "warrior"), -850));
  GroupRegistry reg;
  REQUIRE(reg.invite(zone.find(villain)->char_id, "Villain", zone.find(mate)->char_id, 1e9).ok());
  REQUIRE(reg.accept(zone.find(mate)->char_id, "Hanger").ok());
  zone.set_groups(&reg);
  run_for(zone, sink, t, 1.0f);
  REQUIRE(fights(zone, g, villain));  // hated outright: attacked at once
  CHECK_FALSE(fights(zone, g, mate));  // threatened only: not pulled into it unwarned
}
