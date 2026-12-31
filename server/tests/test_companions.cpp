// Phase 62: hired companions. The rules (fees, places in a group, strength, what they cast, how they are saved), and
// in the world: hiring one, keeping up, orders, a fight each kind has its part in, strikes, falling, and their time.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>

#include "game/groups.hpp"
#include "game/raids.hpp"
#include "game/strikes.hpp"
#include "zone_support.hpp"

using namespace zt;

namespace {

const CompanionContent& cc() { return content().companions; }

std::string hired(std::vector<std::string> ids, float seconds = 7200.0f) {
  std::vector<SavedCompanion> list;
  for (auto& id : ids) list.push_back({std::move(id), seconds, 0.0f, 1.0f, CompanionMode::Follow});
  return companions_to_json(list);
}

// A player with companions on an empty field (or in `def`), who does nothing of their own accord.
struct Camp {
  Zone zone;
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId me = 0;

  explicit Camp(std::vector<std::string> ids, int level = 20, ZoneDef def = test_zone(), std::uint64_t seed = 62, float seconds = 7200.0f)
      : zone(def, content(), kDt, seed) {
    me = add("Hirer", level, std::move(ids), 0.0f, 0.0f, seconds);
    run(25);
  }
  EntityId add(const char* name, int level, std::vector<std::string> ids, float x, float z, float seconds = 7200.0f) {
    auto init = geared(at(x, z, name, level));
    init.companions = hired(std::move(ids), seconds);
    return zone.add_player(init);
  }
  void run(int n, const std::function<void()>& each = {}) {
    for (int i = 0; i < n; ++i) {
      if (each) each();
      zone.tick(++t, sink);
    }
  }
  bool until(int most, const std::function<bool()>& done) {
    for (int i = 0; i < most; ++i) {
      if (done()) return true;
      zone.tick(++t, sink);
    }
    return done();
  }
  PlayerEntity& p() { return *zone.find(me); }
  HiredCompanion& h(std::size_t i) { return p().companions.at(i); }
  MobEntity* c(std::size_t i) { return zone.find_mob(h(i).entity); }
  EntityId foe(const char* id, Vec3 where, int level, float hp = 1.0f, float dmg = 1.0f) {
    MobDef m = mob(id);
    m.level = level;
    m.aggro_radius = 0.0f;
    m.specials.clear();
    m.hp_mult = hp;
    m.damage_mult = dmg;
    const EntityId made = zone.spawn_mob(m, where);
    run(2);  // (nobody can target what they have not seen)
    return made;
  }
  // Me and the creature are at it (I hold nothing of it but its notice).
  void stir(EntityId m, double threat = 1.0) {
    zone.set_target(me, m, sink);
    zone.find_mob(m)->threat.add(me, threat);
    zone.find_mob(m)->state = AiState::Chase;
    zone.find_mob(m)->state_tick = zone.find_mob(m)->last_melee_tick = t;  // (or it has gone without a blow for too long already)
  }
};

ZoneDef hub() { return *content().find_zone("emberhold"); }
EntityId recruiter_of(const Zone& zone) {
  EntityId id = 0;
  zone.for_each_npc([&](const NpcEntity& n) {
    if (n.def->role == "recruiter") id = n.id;
  });
  return id;
}

}  // namespace

// ---------------------------------------------------------------- rules

TEST_CASE("companions: what they ask grows with the level", "[companions]") {
  CompanionRules r;
  r.fee_per_level = 20.0f;
  r.fee_quad = 6.0f;
  CHECK(companion_fee(r, 10) == 800);
  CHECK(companion_fee(r, 60) == 22800);
  for (int l = 2; l <= 60; ++l) CHECK(companion_fee(cc().rules, l) > companion_fee(cc().rules, l - 1));
}

TEST_CASE("companions: players come first, then a place each in turn", "[companions]") {
  using V = std::vector<int>;
  CHECK(companion_places(1, 6, {3}) == V{3});
  CHECK(companion_places(2, 6, {3, 3}) == V{2, 2});
  CHECK(companion_places(3, 6, {3, 0, 3}) == V{2, 0, 1});
  CHECK(companion_places(5, 6, {1, 1, 1, 1, 1}) == V{1, 0, 0, 0, 0});
  CHECK(companion_places(6, 6, {3, 3, 3, 3, 3, 3}) == V{0, 0, 0, 0, 0, 0});
  CHECK(companion_places(4, 6, {2}) == V{2});  // the others are elsewhere, and keep their places
  CHECK(companion_places(8, 6, {2}) == V{0});
  CHECK(companion_places(1, 6, {}).empty());
}

TEST_CASE("companions: each is somewhat less than a player of its class, and grows with its level", "[companions]") {
  for (const auto& d : cc().people) {
    const CompanionKindDef& k = *cc().find_kind(d.kind);
    INFO(d.id);
    int hp = 0;
    float hit = 0.0f;
    for (int l = cc().rules.min_level; l <= 60; l += 5) {
      const CompanionBody b = companion_body(content(), d, k, l);
      CHECK(b.level == l);
      CHECK(b.max_hp > hp);
      const float per_second = std::max(static_cast<float>(b.hit_max) / b.attack_delay, static_cast<float>(b.shot_max) / b.shot_delay);
      CHECK(per_second >= hit * 0.9f);  // (a new weapon's average may be a hair less than the old one's best)
      CHECK(b.hit_min <= b.hit_max);
      CHECK(b.attack_delay > 0.0f);
      CHECK((b.max_mana > 0) == (k.role == CompanionRole::Healer || k.role == CompanionRole::Caster || k.role == CompanionRole::Archer));
      CHECK((b.shot_max > 0) == (k.role == CompanionRole::Archer));
      hp = b.max_hp;
      hit = per_second;
      // Against a real player of that class in the same gear.
      Zone zone(test_zone(), content(), kDt, 1);
      auto init = as_class(at(0, 0, "Real", l), k.class_id.c_str());
      init.race = d.race;
      const auto p = zone.add_player(geared(init));
      const PlayerEntity& real = *zone.find(p);
      INFO("level " << l << ": " << b.max_hp << " of " << real.stats.max_hp << " health");
      CHECK(b.max_hp < real.stats.max_hp);
      CHECK(b.max_hp > real.stats.max_hp / 2);
    }
  }
}

TEST_CASE("companions: the heal fits the wound", "[companions]") {
  const CompanionKindDef& k = *cc().find_kind("mender");
  const AbilityDef* small = companion_heal(content(), k, 60, 1, false);
  const AbilityDef* large = companion_heal(content(), k, 60, 100000, false);
  REQUIRE((small && large));
  CHECK(small->id == k.heals.front());
  CHECK(large->level > small->level);
  CHECK(companion_heal(content(), k, 60, 1, true) == large);  // someone is dying: the greatest there is
  CHECK(companion_heal(content(), k, 1, 100000, true)->level <= 1);
  // By what each heals at the level, not by when it was learned.
  CompanionKindDef turned = k;
  std::reverse(turned.heals.begin(), turned.heals.end());
  for (const int missing : {1, 200, 800, 100000})
    for (const bool urgent : {false, true}) CHECK(companion_heal(content(), turned, 60, missing, urgent) == companion_heal(content(), k, 60, missing, urgent));
}

TEST_CASE("companions: they use what they can pay for, on what it works on", "[companions]") {
  const CompanionKindDef& k = *cc().find_kind("mender");
  const auto cost = [](const AbilityDef* a) { return a ? a->cost : -1; };
  // Hurt to the death, and too little mana for the greatest: the next one down, not the least.
  const AbilityDef* rich = companion_heal(content(), k, 30, 100000, true);
  const AbilityDef* poor = companion_heal(content(), k, 30, 100000, true, cost(rich) - 1);
  const AbilityDef* least = companion_heal(content(), k, 30, 0, false);
  REQUIRE((rich && poor && least));
  CHECK(poor->level < rich->level);
  CHECK(poor->level > least->level);
  CHECK(companion_heal(content(), k, 30, 100000, true, cost(least) - 1) == nullptr);
  // A spell against the undead is for the undead.
  const AbilityDef* undead = companion_nuke(content(), k.nukes, 60, 10000, "undead");
  const AbilityDef* living = companion_nuke(content(), k.nukes, 60, 10000, "humanoid");
  REQUIRE((undead && living));
  CHECK(undead->requires_body == "undead");
  CHECK(living->requires_body.empty());
  const AbilityDef* cheaper = companion_nuke(content(), k.nukes, 60, cost(living) - 1, "humanoid");
  REQUIRE(cheaper);
  CHECK(cheaper->cost < living->cost);
  CHECK(companion_nuke(content(), k.nukes, 60, 0, "humanoid") == nullptr);
}

TEST_CASE("companions: saved and loaded, and nothing malformed gets in", "[companions]") {
  const std::vector<SavedCompanion> list{{"hale_brannock", 123.0f, 0.0f, 0.5f, CompanionMode::StandDown}, {"edda_corwen", 7200.0f, 45.0f, 1.0f, CompanionMode::Follow}};
  const auto back = companions_from_json(companions_to_json(list));
  REQUIRE(back.size() == 2);
  CHECK(back[0].id == "hale_brannock");
  CHECK(back[0].seconds_left == Catch::Approx(123.0f));
  CHECK(back[0].hp == Catch::Approx(0.5f));
  CHECK(back[0].mode == CompanionMode::StandDown);
  CHECK(back[1].away_seconds == Catch::Approx(45.0f));
  for (const char* bad : {"", "null", "{}", "[", "[1, \"x\", null, {}]", "[{\"id\": 5}]", "\xff\xfe"}) {
    INFO(bad);
    CHECK(companions_from_json(bad).empty());
  }
  // Someone who is not in the content any more, one twice, and more than one may have: left out.
  Camp camp({"nobody_at_all", "hale_brannock", "hale_brannock", "edda_corwen", "rhona_vale", "isolde_marr"});
  CHECK(camp.p().companions.size() == 3);
  for (const auto& s : camp.zone.saved_companions(camp.p())) CHECK(s.seconds_left <= 7200.0f);
}

TEST_CASE("companions: the way out of a strike is short and clear of all of them", "[companions][strikes]") {
  const auto anywhere = [](float, float) { return true; };
  std::vector<StrikeArea> one{{StrikeShape::Circle, 0, 0, 0, 8, 0}};
  float x = 0, z = 0;
  REQUIRE(step_out(one, 6, 0, 0.7f, 30, anywhere, x, z));
  CHECK_FALSE(strikes_cover(one, x, z, 0.0f));
  CHECK(std::hypot(x - 6.0f, z) < 4.0f);
  // Two side by side: not out of one into the other.
  std::vector<StrikeArea> two{{StrikeShape::Circle, 0, 0, 0, 8, 0}, {StrikeShape::Circle, 12, 0, 0, 8, 0}};
  REQUIRE(step_out(two, 6, 0, 0.7f, 30, anywhere, x, z));
  CHECK_FALSE(strikes_cover(two, x, z, 0.0f));
  // A wall on one side, and nowhere at all.
  REQUIRE(step_out(one, 6, 0, 0.7f, 30, [](float px, float) { return px < 0.0f; }, x, z));
  CHECK(x < 0.0f);
  CHECK_FALSE(step_out(one, 6, 0, 0.7f, 30, [](float, float) { return false; }, x, z));
}

// ---------------------------------------------------------------- hiring

TEST_CASE("companions: the camps nearest the dungeons have a recruiter too, with one of each kind", "[companions][zone]") {
  for (const char* camp : {"duskmere_shore", "redrock_badlands", "shattered_steppe"}) {
    CAPTURE(camp);
    Zone zone(*content().find_zone(camp), content(), kDt, 5);
    RecordingSink sink;
    const NpcEntity* n = zone.find_npc(recruiter_of(zone));
    REQUIRE(n);
    auto init = at(n->def->x + 2.0f, n->def->z, "Hirer", 30);
    const auto me = zone.add_player(init);
    zone.find(me)->coin = 100000;
    zone.tick(1, sink);
    zone.recruiter_open(me, n->id, sink);
    const auto offers = sink.last<proto::CompanionOffers>(me);
    REQUIRE(offers);
    std::set<std::string> kinds;
    for (const auto& o : offers->people) {
      const CompanionDef* d = cc().find(o.id);
      REQUIRE(d);
      CHECK(d->zone == camp);
      kinds.insert(d->kind);
    }
    REQUIRE(offers->people.size() == 4);
    CHECK(kinds.size() == cc().kinds.size());
    zone.companion_hire(me, n->id, offers->people.front().id, sink);
    CHECK(zone.find(me)->companions.size() == 1);
  }
}

TEST_CASE("companions: hired from the recruiter of a city", "[companions][zone]") {
  Zone zone(hub(), content(), kDt, 5);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId npc = recruiter_of(zone);
  REQUIRE(npc != 0);
  auto init = at(-4.0f, 39.0f, "Hirer", 20);
  init.bind_zone = "emberhold";
  const auto me = zone.add_player(init);
  PlayerEntity& p = *zone.find(me);
  p.coin = 100000;
  zone.tick(++t, sink);
  zone.recruiter_open(me, npc, sink);
  const auto offers = sink.last<proto::CompanionOffers>(me);
  REQUIRE(offers);
  CHECK(offers->people.size() == 8);
  CHECK(offers->fee == companion_fee(cc().rules, 20));
  CHECK(offers->min_level == cc().rules.min_level);

  zone.companion_hire(me, npc, "hale_brannock", sink);
  REQUIRE(p.companions.size() == 1);
  CHECK(p.coin == 100000 - companion_fee(cc().rules, 20));
  const MobEntity* c = zone.find_mob(p.companions[0].entity);
  REQUIRE(c);
  CHECK(c->owner == me);
  CHECK(horizontal_distance(c->pos, p.pos) < 6.0f);
  CHECK(sink.last<proto::CompanionOffers>(me)->people[0].hired);
  for (int i = 0; i < 3; ++i) zone.tick(++t, sink);
  const auto spawns = sink.all<proto::EntitySpawn>(me);
  const auto it = std::find_if(spawns.begin(), spawns.end(), [&](const auto& s) { return s.entity_id == c->id; });
  REQUIRE(it != spawns.end());
  CHECK(it->name == "Hale Brannock");
  CHECK(it->race == "highlander");
  CHECK(it->class_id == "warrior");
  CHECK(it->look == p.companions[0].def->look);  // Phase 75
  CHECK(it->look != 0);
  CHECK(it->owner_id == me);
  CHECK(it->guild == "Hirer's companion");
  CHECK_FALSE(it->main_hand.empty());
  for (const std::string* worn : {&it->head, &it->shoulders, &it->hands, &it->waist, &it->feet, &it->legs, &it->arms, &it->wrist1, &it->wrist2, &it->back, &it->face})  // Phase 72, 73: what it wears shows
    CHECK(content().find_item(*worn));
  const auto state = sink.last<proto::CompanionState>(me);
  REQUIRE(state);
  REQUIRE(state->companions.size() == 1);
  CHECK(state->companions[0].entity_id == c->id);
  CHECK(state->companions[0].hp_pct == 100);
  CHECK(state->companions[0].mana_pct == 255);  // a fighter has none

  // Not twice, not a stranger to this town, not one too many, and not without the coin.
  const auto coin = p.coin;
  zone.companion_hire(me, npc, "hale_brannock", sink);
  zone.companion_hire(me, npc, "saelith", sink);
  zone.companion_hire(me, npc, "", sink);
  CHECK(p.companions.size() == 1);
  CHECK(p.coin == coin);
  zone.companion_hire(me, npc, "edda_corwen", sink);
  p.coin = 10;
  zone.companion_hire(me, npc, "isolde_marr", sink);
  CHECK(p.companions.size() == 2);
  p.coin = coin;
  zone.companion_hire(me, npc, "isolde_marr", sink);
  zone.companion_hire(me, npc, "rhona_vale", sink);
  CHECK(p.companions.size() == static_cast<std::size_t>(cc().rules.max_hired));
}

TEST_CASE("companions: no hiring from afar, for beginners, or from someone else", "[companions][zone]") {
  Zone zone(hub(), content(), kDt, 5);
  RecordingSink sink;
  const EntityId npc = recruiter_of(zone);
  const auto far = zone.add_player(at(40.0f, 39.0f, "Far", 20));
  const auto novice = zone.add_player(at(-4.0f, 39.0f, "Novice", cc().rules.min_level - 1));
  const auto dead = zone.add_player(at(-4.0f, 38.0f, "Dead", 20));
  for (const auto id : {far, novice, dead}) zone.find(id)->coin = 100000;
  zone.find(dead)->dead = true;
  EntityId other = 0;
  zone.for_each_npc([&](const NpcEntity& n) {
    if (n.def->role == "banker") other = n.id;
  });
  for (const auto id : {far, novice, dead})
    for (const auto n : {npc, other, id, EntityId{0}, EntityId{999999}}) {
      zone.companion_hire(id, n, "hale_brannock", sink);
      zone.recruiter_open(id, n, sink);
    }
  for (const auto id : {far, novice, dead}) {
    CHECK(zone.find(id)->companions.empty());
    CHECK(zone.find(id)->coin == 100000);
  }
  CHECK(sink.all<proto::CompanionOffers>(far).empty());
}

// ---------------------------------------------------------------- at one's side

TEST_CASE("companions: they keep up, wait where they are told, and sit when one sits", "[companions][zone]") {
  Camp camp({"hale_brannock", "edda_corwen", "rhona_vale"});
  REQUIRE((camp.c(0) && camp.c(1) && camp.c(2)));
  const float step = content().rules.movement.run_speed * kDt;
  camp.run(400, [&] { camp.p().pos.x += step; });
  for (std::size_t i = 0; i < 3; ++i) CHECK(horizontal_distance(camp.c(i)->pos, camp.p().pos) < 10.0f);
  camp.run(60);
  for (std::size_t i = 0; i < 3; ++i) CHECK(horizontal_distance(camp.c(i)->pos, camp.p().pos) < 5.5f);
  // They do not stand in one another.
  CHECK(horizontal_distance(camp.c(0)->pos, camp.c(1)->pos) > 0.8f);
  camp.p().sitting = true;
  camp.run(5);
  CHECK(camp.c(0)->sitting);
  camp.p().sitting = false;
  // One waits, the others come along.
  camp.zone.companion_command(camp.me, CompanionOrder::Hold, "hale_brannock", 0, camp.sink);
  const Vec3 spot = camp.c(0)->pos;
  camp.run(200, [&] { camp.p().pos.x += step; });
  camp.run(60);
  CHECK(horizontal_distance(camp.c(0)->pos, spot) < 1.0f);
  CHECK(horizontal_distance(camp.c(1)->pos, camp.p().pos) < 6.0f);
  CHECK(camp.sink.last<proto::CompanionState>(camp.me)->companions[0].mode == 1);
  // Called again, it comes; and left far behind it is simply there.
  camp.zone.companion_command(camp.me, CompanionOrder::Follow, "", 0, camp.sink);
  camp.run(400);
  CHECK(horizontal_distance(camp.c(0)->pos, camp.p().pos) < 6.0f);
  camp.p().pos.z += 300.0f;
  camp.run(40);
  for (std::size_t i = 0; i < 3; ++i) CHECK(horizontal_distance(camp.c(i)->pos, camp.p().pos) < 8.0f);
}

TEST_CASE("companions: they fight what fights their player, and leave the rest alone", "[companions][zone]") {
  Camp camp({"hale_brannock", "isolde_marr", "rhona_vale"});
  const auto idle = camp.foe("road_brigand", {10, 0, 0}, 18);
  camp.run(80);
  CHECK(camp.zone.find_mob(idle)->threat.empty());
  const auto m = camp.foe("road_brigand", {6, 0, 4}, 18, 3.0f, 0.2f);
  camp.stir(m);
  const auto xp = camp.p().xp;
  REQUIRE(camp.until(20 * 60, [&] {
    const MobEntity* x = camp.zone.find_mob(m);
    return !x || !x->alive();
  }));
  CHECK(camp.p().xp > xp);  // their player's kill, though they struck every blow
  CHECK(camp.zone.find_mob(idle)->threat.empty());
  // Told to stand down, they let themselves be asked.
  camp.zone.companion_command(camp.me, CompanionOrder::StandDown, "", 0, camp.sink);
  const auto n = camp.foe("road_brigand", {6, 0, 4}, 18, 3.0f, 0.2f);
  camp.stir(n);
  camp.run(20 * 5);
  CHECK(camp.zone.find_mob(n)->hp == camp.zone.find_mob(n)->stats.max_hp);
  // And sent at one that has done nothing.
  camp.zone.set_target(camp.me, idle, camp.sink);
  camp.zone.companion_command(camp.me, CompanionOrder::Attack, "", 0, camp.sink);
  REQUIRE(camp.until(20 * 20, [&] {
    const MobEntity* x = camp.zone.find_mob(idle);
    return !x || !x->alive() || x->hp < x->stats.max_hp;
  }));
}

TEST_CASE("companions: a shieldbearer takes what goes for the others", "[companions][zone]") {
  Camp camp({"hale_brannock"}, 30);
  const auto a = camp.foe("road_brigand", {5, 0, 0}, 30, 20.0f, 0.1f);
  const auto b = camp.foe("road_brigand", {-5, 0, 0}, 30, 20.0f, 0.1f);
  camp.stir(b, 20.0);
  camp.stir(a, 20.0);
  const EntityId tank = camp.h(0).entity;
  CHECK(camp.until(20 * 30, [&] { return camp.zone.find_mob(a)->threat.top() == tank && camp.zone.find_mob(b)->threat.top() == tank; }));
}

TEST_CASE("companions: a mender told to stand down heals nobody, and is as spent when it comes back", "[companions][zone]") {
  Camp camp({"edda_corwen"}, 30);
  PlayerEntity& p = camp.p();
  camp.zone.companion_command(camp.me, CompanionOrder::StandDown, "", 0, camp.sink);
  camp.run(20 * 8, [&] { p.hp = p.stats.max_hp / 3; });
  CHECK(camp.sink.all<proto::CastStart>(camp.me).empty());
  camp.zone.companion_command(camp.me, CompanionOrder::Follow, "", 0, camp.sink);
  camp.run(20 * 4, [&] { p.hp = p.stats.max_hp / 3; });
  CHECK_FALSE(camp.sink.all<proto::CastStart>(camp.me).empty());
  p.hp = p.stats.max_hp;
  camp.c(0)->companion->mana = 0;
  const auto saved = companions_from_json(companions_to_json(camp.zone.saved_companions(p)));
  REQUIRE(saved.size() == 1);
  CHECK(saved[0].mana == 0.0f);
  auto init = geared(at(5, 5, "Traveller", 30));
  init.companions = companions_to_json(saved);
  const auto other = camp.zone.add_player(init);
  camp.run(25);
  const MobEntity* back = camp.zone.find_mob(camp.zone.find(other)->companions.at(0).entity);
  REQUIRE(back != nullptr);
  CHECK(back->companion->mana < back->companion->body.max_mana / 4);
}

TEST_CASE("companions: what turns on one of them does not notice a player who is far away", "[companions][zone]") {
  for (const float off : {10.0f, 40.0f}) {
    Camp camp({"hale_brannock"}, 20);
    const auto m = camp.foe("road_brigand", {2, 0, 0}, 20, 5000.0f, 0.05f);
    camp.p().pos.x = 2.0f - off;  // (it was told to wait here, say)
    const auto who = camp.h(0).entity;
    camp.sink.packets.clear();
    camp.zone.companion_command(camp.me, CompanionOrder::Attack, "", m, camp.sink);
    int answers = 0;
    for (const auto& pkt : camp.sink.packets[camp.me]) {  // "A boar? Gladly.", never "a boar?"
      proto::ChatMessage said;
      if (proto::decode_packet(pkt, said) && said.channel == kChatSay) {
        ++answers;
        CHECK_FALSE((said.text.empty() || (said.text[0] >= 'a' && said.text[0] <= 'z')));
      }
    }
    CHECK(answers > 0);
    REQUIRE(camp.until(20 * 10, [&] { return camp.zone.find_mob(m)->threat.contains(who); }));
    CHECK(camp.zone.find_mob(m)->threat.contains(camp.me) == (off < 30.0f));
  }
}

TEST_CASE("companions: a mender heals its player and its fellows, and does not waste itself", "[companions][zone]") {
  Camp camp({"edda_corwen", "hale_brannock"}, 30);
  camp.run(40);
  CHECK(camp.sink.all<proto::CastStart>(camp.me).empty());  // nobody is hurt
  PlayerEntity& p = camp.p();
  p.hp = p.stats.max_hp / 3;
  const int before = p.hp;
  const int mana = camp.c(0)->companion->mana;
  REQUIRE(camp.until(20 * 10, [&] { return p.hp > before + p.stats.max_hp / 20; }));
  CHECK(camp.c(0)->companion->mana < mana);
  camp.run(20 * 30, [&] { p.hp = p.stats.max_hp; });
  camp.c(1)->hp = camp.c(1)->stats.max_hp / 3;
  const int fellow = camp.c(1)->hp;
  CHECK(camp.until(20 * 8, [&] { return camp.c(1)->hp > fellow + camp.c(1)->stats.max_hp / 20; }));
  // Its mana comes back at rest.
  camp.run(20 * 20, [&] {
    p.hp = p.stats.max_hp;
    camp.c(1)->hp = camp.c(1)->stats.max_hp;
  });
  const int spent = camp.c(0)->companion->mana = 10;
  camp.run(20 * 10);
  CHECK(camp.c(0)->companion->mana > spent + 20);
  // Healing one who is being fought is taking part in the fight, for the healer and for whoever hired them.
  CHECK_FALSE(p.ever_in_combat);
  const auto m = camp.foe("road_brigand", {40, 0, 0}, 30, 5000.0f, 0.01f);  // (the heal lands before it is here)
  camp.c(0)->companion->mana = camp.c(0)->companion->body.max_mana;
  p.hp = p.stats.max_hp / 3;
  const int hurt = p.hp;
  camp.stir(m);
  REQUIRE(camp.until(20 * 10, [&] { return p.hp > hurt + p.stats.max_hp / 20; }));
  REQUIRE(horizontal_distance(camp.zone.find_mob(m)->pos, p.pos) > 5.0f);
  CHECK(camp.c(0)->companion->fought_tick != 0);
  CHECK(p.ever_in_combat);
}

// ---------------------------------------------------------------- groups

TEST_CASE("companions: they fill the empty places of a group, and make way for players", "[companions][group][zone]") {
  Camp camp({"hale_brannock", "edda_corwen", "rhona_vale"});
  GroupRegistry reg;
  camp.zone.set_groups(&reg);
  std::vector<EntityId> mates;
  const auto join = [&](const char* name, std::vector<std::string> ids) {
    const auto m = camp.add(name, 20, std::move(ids), 3.0f, 3.0f);
    REQUIRE(reg.invite(camp.p().char_id, camp.p().name, camp.zone.find(m)->char_id, 1e9).ok());
    REQUIRE(reg.accept(camp.zone.find(m)->char_id, name).ok());
    mates.push_back(m);
    camp.run(45);
    return m;
  };
  const auto here = [&](EntityId who) {
    const auto& list = camp.zone.find(who)->companions;
    return std::count_if(list.begin(), list.end(), [](const HiredCompanion& h) { return h.entity != 0; });
  };
  CHECK(here(camp.me) == 3);
  const auto mate = join("Matea", {"saelith", "ilvaren"});  // 2 players and 5 companions for 4 places
  CHECK(here(camp.me) == 2);
  CHECK(here(mate) == 2);
  // Each sees the other's too.
  const auto seen = camp.sink.last<proto::CompanionState>(mate);
  REQUIRE(seen);
  CHECK(std::count_if(seen->companions.begin(), seen->companions.end(), [](const auto& c) { return c.owner == "Hirer"; }) == 2);
  join("Mateb", {});
  join("Matec", {});
  CHECK(here(camp.me) + here(mate) == 2);
  join("Mated", {});
  join("Matee", {});
  CHECK(here(camp.me) + here(mate) == 0);
  CHECK(camp.p().companions.size() == 3);  // hired still, and their time stands still
  const float left = camp.h(0).seconds_left;
  camp.run(100);
  CHECK(camp.h(0).seconds_left == left);
}

TEST_CASE("companions: they take a share of the experience, and count as company", "[companions][group][zone]") {
  const auto gain = [](std::vector<std::string> ids) {
    Camp camp(std::move(ids), 20);
    const auto m = camp.foe("road_brigand", {3, 0, 0}, 20, 1.0f, 0.1f);
    camp.stir(m);
    camp.zone.set_auto_attack(camp.me, true, camp.sink);
    const auto xp = camp.p().xp;
    REQUIRE(camp.until(20 * 120, [&] {
      const MobEntity* x = camp.zone.find_mob(m);
      return !x || !x->alive();
    }));
    return camp.p().xp - xp;
  };
  const auto alone = gain({});
  const auto one = gain({"hale_brannock"});
  const auto three = gain({"hale_brannock", "edda_corwen", "rhona_vale"});
  REQUIRE(alone > 0);
  INFO(alone << " alone, " << one << " with one, " << three << " with three");
  CHECK(static_cast<double>(one) == Catch::Approx(static_cast<double>(alone) / (1.0 + static_cast<double>(cc().rules.xp_weight))).margin(2.0));
  CHECK(static_cast<double>(three) == Catch::Approx(static_cast<double>(alone) / (1.0 + 3.0 * static_cast<double>(cc().rules.xp_weight))).margin(2.0));
}

TEST_CASE("companions: spells for the group reach them", "[companions][group][zone][spells]") {
  Zone zone(test_zone(), content(), kDt, 73);
  RecordingSink sink;
  auto init = with_spells(as_class(at(0, 0, "Singer", 20), "bard"), {"anthem_of_swiftblades"});
  init.companions = hired({"hale_brannock"});
  const auto bard = zone.add_player(init);
  std::uint32_t t = 0;
  for (int i = 0; i < 25; ++i) zone.tick(++t, sink);
  zone.cast_spell(bard, 0, 0, sink);
  for (int i = 0; i < 160; ++i) zone.tick(++t, sink);
  const MobEntity* c = zone.find_mob(zone.find(bard)->companions.at(0).entity);
  REQUIRE(c);
  CHECK(std::any_of(c->buffs.begin(), c->buffs.end(), [](const ActiveBuff& b) { return b.ability_id == "anthem_of_swiftblades"; }));
}

TEST_CASE("companions: a raid is no place for them", "[companions][zone][raid]") {
  Camp camp({"hale_brannock"}, 60, *content().find_zone("obsidian_citadel"));
  CHECK(camp.h(0).entity == 0);
  CHECK(camp.p().companions.size() == 1);
  CHECK(camp.sink.last<proto::CompanionState>(camp.me)->companions[0].state == 1);
  // Nor when groups join for one out of doors.
  Camp field({"hale_brannock"});
  GroupRegistry groups;
  RaidRegistry raids(12);
  const std::int64_t mine = field.p().char_id;
  for (const auto& [a, b] : {std::pair<std::int64_t, std::int64_t>{mine, 902}, {903, 904}}) {
    groups.invite(a, "A" + std::to_string(a), b, 1e18);
    groups.accept(b, "B" + std::to_string(b));
  }
  field.zone.set_groups(&groups);
  field.zone.set_raids(&raids);
  field.run(25);
  CHECK(field.h(0).entity != 0);
  Raid r;
  r.id = 1;
  r.leader = mine;
  r.groups = {groups.group_of(mine)->id, groups.group_of(903)->id};
  REQUIRE(raids.restore(r, groups));
  field.run(25);
  CHECK(field.h(0).entity == 0);
  CHECK(field.sink.chat_count(field.me, "a raid is no place for hired hands") == 1);
}

TEST_CASE("companions: what was paid for outlasts a change of who is for hire", "[companions][zone]") {
  Camp camp({"hale_brannock", "someone_retired", "edda_corwen", "rhona_vale", "isolde_marr"});  // (one gone from the list, one too many)
  CHECK(camp.p().companions.size() == 3);
  const auto saved = companions_from_json(companions_to_json(camp.zone.saved_companions(camp.p())));
  REQUIRE(saved.size() == 5);
  CHECK(std::count_if(saved.begin(), saved.end(), [](const SavedCompanion& s) { return s.id == "someone_retired" && s.seconds_left == 7200.0f; }) == 1);
  // One of those kept is not paid for twice.
  Camp town({"hale_brannock", "edda_corwen", "rhona_vale", "isolde_marr"}, 20, hub(), 62, 600.0f);
  const NpcEntity* n = nullptr;
  town.zone.for_each_npc([&](const NpcEntity& o) {
    if (o.def->role == "recruiter") n = &o;
  });
  REQUIRE(n);
  town.p().pos = {n->pos.x + 1.0f, n->pos.y, n->pos.z + 1.0f};
  town.p().coin = 100000;
  town.zone.companion_command(town.me, CompanionOrder::Dismiss, "hale_brannock", 0, town.sink);
  REQUIRE(town.p().companions_kept.size() == 1);  // (it fell, and had been told to leave things alone)
  town.p().companions_kept[0].away_seconds = 90.0f;
  town.p().companions_kept[0].mana = 0.6f;
  town.p().companions_kept[0].mode = CompanionMode::StandDown;
  town.zone.companion_hire(town.me, n->id, "isolde_marr", town.sink);
  CHECK(town.p().companions.back().away_seconds > 80.0f);
  CHECK(town.p().companions.back().entity == 0);
  CHECK(town.p().companions.back().mana == 0.6f);
  CHECK(town.p().companions.back().mode == CompanionMode::StandDown);
  CHECK(town.p().coin == 100000);
  CHECK(town.p().companions.size() == 3);
  CHECK(town.p().companions.back().seconds_left <= 600.0f);
  CHECK(town.p().companions_kept.empty());
  // An order that lasts is saved at once.
  camp.p().save_dirty = false;
  camp.zone.companion_command(camp.me, CompanionOrder::StandDown, "", 0, camp.sink);
  CHECK(camp.p().save_dirty);
  // Orders to nobody tell a panel that missed it that there is nobody.
  const auto lone = camp.zone.add_player(at(5, 5, "Lone", 20));
  camp.run(25);
  const auto told = camp.sink.all<proto::CompanionState>(lone).size();
  camp.zone.companion_command(lone, CompanionOrder::Hold, "", 0, camp.sink);
  CHECK(camp.sink.all<proto::CompanionState>(lone).size() == told + 1);
}

// ---------------------------------------------------------------- strikes, falling, and the end of it

TEST_CASE("companions: they step out of strikes, now and then too late", "[companions][strikes][zone]") {
  const char* boss = GENERATE("mirefang", "the_storm_herald", "the_root_mother");
  Camp camp({"hale_brannock", "edda_corwen", "rhona_vale"}, mob(boss).level, test_zone(), 9);
  const MobSpecial* strike = nullptr;
  for (const auto& s : mob(boss).specials)
    if (s.type == MobSpecialType::Aoe && s.warn > 0.0f) strike = &s;
  REQUIRE(strike);
  MobDef def = mob(boss);
  def.hp_mult = 5000.0f;
  def.damage_mult = 0.05f;
  const auto m = camp.zone.spawn_mob(def, {5, 0, 0});
  camp.stir(m, 1.0);
  int strikes = 0, in_it = 0, struck = 0;
  std::uint32_t last = 0;
  std::vector<EntityId> under;
  for (int i = 0; i < 20 * 150; ++i) {
    camp.p().hp = camp.p().stats.max_hp;
    camp.p().dead = false;
    for (std::size_t k = 0; k < 3; ++k)
      if (MobEntity* c = camp.c(k)) c->hp = c->stats.max_hp;
    const MobEntity* b = camp.zone.find_mob(m);
    REQUIRE(b);
    const auto areas = b->windup.areas;
    const std::uint32_t id = b->windup.id;
    if (id != 0 && id != last) {
      last = id;
      ++strikes;
      for (std::size_t k = 0; k < 3; ++k)
        if (camp.c(k) && strikes_cover(areas, camp.c(k)->pos.x, camp.c(k)->pos.z, 0.0f)) ++in_it;
    }
    std::vector<Vec3> at;
    for (std::size_t k = 0; k < 3; ++k)
      if (camp.c(k)) at.push_back(camp.c(k)->pos);
    camp.run(1);
    if (id != 0 && camp.zone.find_mob(m)->windup.id != id)
      for (const Vec3& v : at)
        if (strikes_cover(areas, v.x, v.z, 0.0f)) ++struck;
  }
  INFO(boss << ": " << strikes << " strikes, " << in_it << " times one stood in it at first, " << struck << " when it landed");
  CHECK(strikes >= 5);
  CHECK(in_it >= 3);
  CHECK(struck * 3 <= in_it);  // most are walked out of
}

TEST_CASE("companions: one that falls comes back when the fight is over", "[companions][zone]") {
  Camp camp({"hale_brannock"}, 20);
  const auto m = camp.foe("road_brigand", {5, 0, 0}, 20, 5000.0f, 0.5f);
  camp.stir(m);
  REQUIRE(camp.until(20 * 20, [&] { return camp.c(0) && camp.zone.find_mob(m)->threat.top() == camp.h(0).entity; }));
  REQUIRE(camp.until(20 * 40, [&] {
    if (MobEntity* c = camp.c(0); c && c->hp > 0) c->hp = 1;
    return camp.h(0).entity == 0;
  }));
  CHECK(camp.h(0).away_seconds > 0.0f);
  CHECK(camp.sink.chat_count(camp.me, "has fallen") >= 1);
  int corpses = 0;
  camp.zone.for_each_corpse([&](const CorpseEntity&) { ++corpses; });
  CHECK(corpses == 0);
  // Not while the fight goes on.
  const float wait = camp.h(0).away_seconds;
  camp.run(20 * 10, [&] { camp.p().hp = camp.p().stats.max_hp; });
  CHECK(camp.h(0).away_seconds == wait);
  camp.zone.find_mob(m)->hp = 1;
  camp.zone.set_auto_attack(camp.me, true, camp.sink);
  REQUIRE(camp.until(20 * 60, [&] { return !camp.zone.find_mob(m) || !camp.zone.find_mob(m)->alive(); }));
  CHECK(camp.until(static_cast<int>((cc().rules.recover_seconds + content().rules.combat.in_combat_seconds + 5) * 20), [&] { return camp.c(0) != nullptr; }));
  REQUIRE(camp.c(0));
  CHECK(camp.c(0)->hp < camp.c(0)->stats.max_hp);
}

TEST_CASE("companions: their time runs out, and can be paid on", "[companions][zone]") {
  Camp camp({"hale_brannock", "edda_corwen"}, 20, test_zone(), 62, 20.0f);
  CHECK(camp.sink.last<proto::CompanionState>(camp.me)->companions[0].seconds <= 20);
  // Nothing to pay with, then enough.
  camp.p().coin = 0;
  camp.zone.companion_command(camp.me, CompanionOrder::Renew, "hale_brannock", 0, camp.sink);
  CHECK(camp.h(0).seconds_left < 30.0f);
  camp.p().coin = 100000;
  camp.zone.companion_command(camp.me, CompanionOrder::Renew, "", 0, camp.sink);  // (whom?)
  CHECK(camp.p().coin == 100000);
  camp.zone.companion_command(camp.me, CompanionOrder::Renew, "hale_brannock", 0, camp.sink);
  CHECK(camp.h(0).seconds_left > cc().rules.contract_seconds);
  CHECK(camp.p().coin == 100000 - companion_fee(cc().rules, 20));
  camp.zone.companion_command(camp.me, CompanionOrder::Renew, "hale_brannock", 0, camp.sink);  // enough is enough
  CHECK(camp.p().coin == 100000 - companion_fee(cc().rules, 20));
  // The other's runs out in a fight: it sees that through first.
  const auto m = camp.foe("road_brigand", {5, 0, 0}, 20, 5000.0f, 0.05f);
  camp.stir(m);
  camp.run(20 * 40, [&] { camp.p().hp = camp.p().stats.max_hp; });
  CHECK(camp.p().companions.size() == 2);
  camp.zone.find_mob(m)->hp = 1;
  REQUIRE(camp.until(20 * 60, [&] { return !camp.zone.find_mob(m) || !camp.zone.find_mob(m)->alive(); }));
  CHECK(camp.until(20 * 30, [&] { return camp.p().companions.size() == 1; }));
  CHECK(camp.h(0).def->id == "hale_brannock");
  CHECK(camp.sink.chat_count(camp.me, "time with you is over") == 1);
  // Sent home.
  const EntityId last = camp.h(0).entity;
  camp.zone.companion_command(camp.me, CompanionOrder::Dismiss, "hale_brannock", 0, camp.sink);
  CHECK(camp.p().companions.empty());
  camp.run(2);
  CHECK(camp.zone.find_mob(last) == nullptr);
  CHECK(camp.sink.last<proto::CompanionState>(camp.me)->companions.empty());
  // The news may be lost on the way: it is told again, a few times, and then no more.
  const auto told = camp.sink.all<proto::CompanionState>(camp.me).size();
  camp.run(20 * 10);
  CHECK(camp.sink.all<proto::CompanionState>(camp.me).size() == told + 2);
  CHECK(camp.sink.last<proto::CompanionState>(camp.me)->companions.empty());
}

TEST_CASE("companions: they go where their player goes, as they were", "[companions][zone]") {
  Camp camp({"hale_brannock"});
  camp.run(25);
  camp.c(0)->hp = camp.c(0)->stats.max_hp / 2;
  const EntityId id = camp.h(0).entity;
  const auto saved = companions_from_json(companions_to_json(camp.zone.saved_companions(camp.p())));
  REQUIRE(saved.size() == 1);
  CHECK(saved[0].hp == Catch::Approx(0.5f).margin(0.03f));
  CHECK(saved[0].seconds_left < 7200.0f);
  camp.zone.remove_player(camp.me, camp.sink);
  camp.run(1);
  CHECK(camp.zone.find_mob(id) == nullptr);
  // A level gained: as strong as their player again, and as hurt as before.
  Camp next({"hale_brannock"}, 20);
  next.c(0)->hp = next.c(0)->stats.max_hp / 2;
  const int before = next.c(0)->stats.max_hp;
  next.p().level = 25;
  next.run(25);
  CHECK(next.c(0)->stats.max_hp > before);
  CHECK(static_cast<float>(next.c(0)->hp) / static_cast<float>(next.c(0)->stats.max_hp) < 0.7f);
}

TEST_CASE("companions: orders from those who have none, are dead, or name a stranger do nothing", "[companions][zone]") {
  Camp camp({"hale_brannock"});
  const auto lone = camp.zone.add_player(at(5, 5, "Lone", 20));
  camp.run(2);
  for (const auto o : {CompanionOrder::Attack, CompanionOrder::Follow, CompanionOrder::Hold, CompanionOrder::StandDown, CompanionOrder::Dismiss, CompanionOrder::Renew}) {
    camp.zone.companion_command(lone, o, "hale_brannock", camp.me, camp.sink);
    camp.zone.companion_command(camp.me, o, "nobody", 12345, camp.sink);
    camp.zone.companion_command(999999, o, "", 0, camp.sink);
  }
  for (const EntityId target : {camp.me, lone, camp.h(0).entity, EntityId{0}, EntityId{77777}}) camp.zone.companion_command(camp.me, CompanionOrder::Attack, "", target, camp.sink);
  CHECK(camp.c(0)->pet_target == 0);
  CHECK(camp.h(0).mode == CompanionMode::Follow);
  camp.p().dead = true;
  camp.zone.companion_command(camp.me, CompanionOrder::Dismiss, "hale_brannock", 0, camp.sink);
  CHECK(camp.p().companions.size() == 1);
}

// ---------------------------------------------------------------- Phase 63: errands and keepsakes

TEST_CASE("bonds: an errand is counted to its end, and saved with the quest book", "[companions][bonds]") {
  CompanionDef who;
  who.id = "hale";
  who.errand = {"Rats.", {"ember_rat"}, 2, "Thanks."};
  QuestBook b;
  CHECK(b.to_json().find("bonds") == std::string::npos);
  CHECK_FALSE(b.bonds().on_kill(who, "grey_wolf"));
  CHECK(b.bonds().on_kill(who, "ember_rat"));
  CHECK_FALSE(b.bonds().is_friend("hale"));
  CHECK(b.bonds().on_kill(who, "ember_rat"));
  CHECK(b.bonds().is_friend("hale"));
  CHECK_FALSE(b.bonds().on_kill(who, "ember_rat"));  // done is done
  b.bonds().set_keepsake("hale", "keepsake_hawk_feather");
  const QuestBook back = QuestBook::from_json(b.to_json());
  REQUIRE(back.bonds().find("hale"));
  CHECK(back.bonds().is_friend("hale"));
  CHECK(back.bonds().find("hale")->keepsake == "keepsake_hawk_feather");
  const QuestBook odd = QuestBook::from_json(R"({"bonds":{"a":4,"b":{"count":-3,"done":"yes","keepsake":7},"":{"done":true}}})");
  CHECK_FALSE(odd.bonds().find("a"));
  REQUIRE(odd.bonds().find("b"));
  CHECK(odd.bonds().find("b")->count == 0);
  CHECK_FALSE(odd.bonds().is_friend("b"));
  CHECK_FALSE(odd.bonds().is_friend(""));
}

TEST_CASE("bonds: a friend asks less, and a keepsake adds its share", "[companions][bonds][content]") {
  CHECK(companion_fee(cc().rules, 20, true) < companion_fee(cc().rules, 20));
  const auto body = [](const char* person, const char* item, int level) {
    const CompanionDef& d = *cc().find(person);
    return companion_body(content(), d, *cc().find_kind(d.kind), level, item ? content().find_item(item) : nullptr);
  };
  REQUIRE(content().find_item("keepsake_wardens_button"));
  CHECK(body("hale_brannock", "keepsake_wardens_button", 30).max_hp > body("hale_brannock", nullptr, 30).max_hp);
  CHECK(body("hale_brannock", "keepsake_wardens_button", 30).hit_max == body("hale_brannock", nullptr, 30).hit_max);
  CHECK(body("rhona_vale", "keepsake_whetstone_charm", 30).shot_max > body("rhona_vale", nullptr, 30).shot_max);
  CHECK(body("edda_corwen", "keepsake_willow_whistle", 30).heal_mult > body("edda_corwen", nullptr, 30).heal_mult);
  // Not before its level.
  CHECK(body("hale_brannock", "keepsake_vigil_medal", 49).max_hp == body("hale_brannock", nullptr, 49).max_hp);
  CHECK(body("hale_brannock", "keepsake_vigil_medal", 50).max_hp > body("hale_brannock", nullptr, 50).max_hp);
  for (const CompanionDef& d : cc().people) {
    CAPTURE(d.id);
    CHECK(d.errand.count > 0);
  }
}

TEST_CASE("bonds: an errand done together, and a keepsake given, taken back and kept", "[companions][bonds][zone]") {
  Camp camp({"rhona_vale"}, 30);
  REQUIRE(camp.c(0));
  const int left = cc().find("rhona_vale")->errand.count;
  for (int i = 0; i < left; ++i) {
    const EntityId pig = camp.foe("wild_piglet", {2.0f, 0.0f, 0.0f}, 1);
    camp.zone.find_mob(pig)->hp = 1;
    camp.p().target = pig;
    camp.zone.set_auto_attack(camp.me, true, camp.sink);
    REQUIRE(camp.until(600, [&] { const MobEntity* m = camp.zone.find_mob(pig); return !m || !m->alive(); }));
    if (i == 0) {
      // Not yet a friend: no present is taken, not even one that would suit them.
      camp.run(200);  // (the fight is over)
      REQUIRE_FALSE(camp.zone.player_in_combat(camp.me));
      REQUIRE(camp.zone.give(camp.me, "keepsake_willow_whistle", 1, camp.sink));
      REQUIRE(content().find_item("keepsake_willow_whistle")->req_level <= 30);
      camp.zone.companion_gift(camp.me, "rhona_vale", "keepsake_willow_whistle", camp.sink);
      CHECK(camp.h(0).keepsake == nullptr);
      CHECK(count_item(camp.p().inv, "keepsake_willow_whistle") == 1);
      REQUIRE(camp.zone.give(camp.me, "keepsake_hawk_feather", 1, camp.sink));
      camp.zone.companion_gift(camp.me, "rhona_vale", "keepsake_hawk_feather", camp.sink);
      CHECK(camp.h(0).keepsake == nullptr);
    }
  }
  camp.run(200);  // (the fight is over)
  CHECK(camp.p().quests.bonds().is_friend("rhona_vale"));
  CHECK(camp.p().quests.deeds().count("errand") == 1);
  CHECK(camp.sink.last<proto::CompanionTies>(camp.me)->ties[0].done);
  CHECK(camp.sink.last<proto::CompanionTies>(camp.me)->ties[0].fee == companion_fee(cc().rules, 30, true));
  // Something they do not have, too high for them, or for nobody.
  camp.zone.companion_gift(camp.me, "rhona_vale", "keepsake_frost_lily", camp.sink);
  camp.zone.companion_gift(camp.me, "rhona_vale", "no_such_item", camp.sink);
  camp.zone.companion_gift(camp.me, "nobody", "keepsake_hawk_feather", camp.sink);
  camp.zone.companion_gift(camp.me, "rhona_vale", "keepsake_hawk_feather", camp.sink);  // (level 36)
  CHECK(camp.h(0).keepsake == nullptr);
  REQUIRE(camp.zone.give(camp.me, "keepsake_whetstone_charm", 1, camp.sink));
  const int before = camp.c(0)->companion->body.shot_max;
  camp.zone.companion_gift(camp.me, "rhona_vale", "keepsake_whetstone_charm", camp.sink);
  REQUIRE(camp.h(0).keepsake);
  CHECK(count_item(camp.p().inv, "keepsake_whetstone_charm") == 0);
  CHECK(camp.c(0)->companion->body.shot_max > before);
  // Sent home and hired again elsewhere, she has it still.
  const QuestBook kept = QuestBook::from_json(camp.p().quests.to_json());
  CHECK(kept.bonds().find("rhona_vale")->keepsake == "keepsake_whetstone_charm");
  // Asked for, it comes back, once.
  camp.zone.companion_gift(camp.me, "rhona_vale", "", camp.sink);
  camp.zone.companion_gift(camp.me, "rhona_vale", "", camp.sink);
  CHECK(count_item(camp.p().inv, "keepsake_whetstone_charm") == 1);
  CHECK(camp.c(0)->companion->body.shot_max == before);
}

TEST_CASE("companions: what two may say to each other depends on who and where they are", "[companions]") {
  CompanionContent c;
  const auto person = [](const char* id, const char* kind) {
    CompanionDef d;
    d.id = id;
    d.kind = kind;
    return d;
  };
  const CompanionDef hale = person("hale", "shield");
  const CompanionDef edda = person("edda", "mend");
  c.talk = {{{"shield", "mend"}, TalkPlace::Any, {"a", "b"}}, {{"", ""}, TalkPlace::Dungeon, {"a", "b"}}, {{"", "hale"}, TalkPlace::Night, {"a", "b"}}};
  const auto at = [&](const CompanionDef& a, const CompanionDef& b, TalkPlace p, bool night, std::vector<const CompanionExchange*> said = {}) {
    std::vector<std::size_t> out;
    for (const auto* x : companion_exchanges(c, a, b, p, night, said)) out.push_back(static_cast<std::size_t>(x - c.talk.data()));
    return out;
  };
  using V = std::vector<std::size_t>;
  CHECK(at(hale, edda, TalkPlace::Wild, false) == V{0});
  CHECK(at(hale, edda, TalkPlace::Dungeon, false) == V{0, 1});
  CHECK(at(edda, hale, TalkPlace::Wild, true) == V{2});
  CHECK(at(edda, hale, TalkPlace::Dungeon, true) == V{1});  // no night down there
  CHECK(at(edda, hale, TalkPlace::Town, false).empty());
  CHECK(at(hale, edda, TalkPlace::Dungeon, false, {&c.talk[0]}) == V{1});  // not the same again
  CHECK(at(hale, edda, TalkPlace::Wild, false, {&c.talk[0]}) == V{0});     // unless there is nothing else
  // The game's own: any two of one city always find something to say, wherever they are.
  for (const auto& a : cc().people)
    for (const auto& b : cc().people)
      if (a.id != b.id && a.zone == b.zone)
        for (const TalkPlace p : {TalkPlace::Wild, TalkPlace::Dungeon, TalkPlace::Town}) CHECK(companion_exchanges(cc(), a, b, p, false, {}).size() >= 5);
}

TEST_CASE("companions: two of them have a word on the road, and a fight ends it", "[companions][zone]") {
  Camp f({"hale_brannock", "edda_corwen"});
  const auto lines = [&] {
    std::vector<proto::ChatMessage> out;
    for (const auto& m : f.sink.all<proto::ChatMessage>(f.me))
      if (m.speaker != 0 && (m.speaker == f.h(0).entity || m.speaker == f.h(1).entity)) out.push_back(m);
    return out;
  };
  const int second = static_cast<int>(std::lround(1.0f / kDt));
  f.run(second * static_cast<int>(cc().rules.talk_min - 10.0f));
  CHECK(lines().empty());
  REQUIRE(f.until(second * static_cast<int>(cc().rules.talk_max), [&] { return !lines().empty(); }));
  const CompanionExchange* x = f.p().companion_talk.now;
  REQUIRE(x);
  SECTION("line and answer, turn about") {
    f.run(second * 20);
    const auto said = lines();
    REQUIRE(said.size() == x->lines.size());
    for (std::size_t i = 0; i < said.size(); ++i) {
      CHECK(said[i].text == x->lines[i]);
      if (i > 0) CHECK(said[i].speaker != said[i - 1].speaker);
    }
    CHECK(f.p().companion_talk.now == nullptr);
    CHECK(f.p().companion_talk.wait > 0.0f);
  }
  SECTION("a fight") {
    const EntityId m = f.foe("field_rat", {f.p().pos.x + 5.0f, 0.0f, f.p().pos.z}, 10, 50.0f);
    f.stir(m);
    f.run(second * 6);
    CHECK(f.p().companion_talk.now == nullptr);
    CHECK(lines().size() < x->lines.size());
  }
}

TEST_CASE("companions: one who leaves ends their own talk, and nobody else's", "[companions][zone]") {
  Camp f({"hale_brannock", "edda_corwen", "rhona_vale"});
  const int second = static_cast<int>(std::lround(1.0f / kDt));
  const CompanionTalk& t = f.p().companion_talk;
  REQUIRE(f.until(second * static_cast<int>(cc().rules.talk_max + 60.0f), [&] { return t.now != nullptr; }));
  const CompanionExchange* x = t.now;
  const auto who = t.who;
  std::string third;
  for (const auto& h : f.p().companions)
    if (h.def->id != who[0] && h.def->id != who[1]) third = h.def->id;
  f.zone.companion_command(f.me, CompanionOrder::Dismiss, third, 0, f.sink);
  REQUIRE(f.p().companions.size() == 2);
  CHECK(t.now == x);
  f.zone.companion_command(f.me, CompanionOrder::Dismiss, who[1], 0, f.sink);
  CHECK(t.now == nullptr);
  CHECK(t.wait >= cc().rules.talk_min);
}
