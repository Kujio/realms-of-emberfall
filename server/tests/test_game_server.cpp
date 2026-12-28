// End-to-end session tests: real GameServer + in-memory SQLite + a fake transport.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstdint>
#include <map>
#include <random>
#include <set>

#include "server_support.hpp"

using namespace ef;
using namespace ef::game;
using namespace wire;

TEST_CASE("protocol version mismatch is rejected with a clear message", "[server]") {
  Harness h;
  Client c(h);
  c.send(proto::Hello{static_cast<std::uint16_t>(proto::kProtocolVersion + 1), "future"});
  auto r = h.last<proto::HelloResult>(c.peer);
  REQUIRE(r);
  CHECK_FALSE(r->ok);
  CHECK(r->server_protocol_version == proto::kProtocolVersion);
  CHECK(r->message.find("v" + std::to_string(proto::kProtocolVersion)) != std::string::npos);
  h.tick();
  CHECK(h.transport.disconnecting.contains(c.peer));

  CHECK(protocol_mismatch_message(1, 2)->find("Please update your client") != std::string::npos);
  CHECK_FALSE(protocol_mismatch_message(3, 3).has_value());
  // Phase 35: an out-of-date client is told where the new one is (a newer one has nothing to download).
  const std::string url = "https://example.org/releases/latest";
  const auto old = protocol_mismatch_message(18, 27, url);
  REQUIRE(old);
  CHECK(old->ends_with("Download the new one at " + url));
  CHECK(old->size() <= 256);  // fits HelloResult.message, in every client that ever shipped
  // The longest link the config accepts, with the longest version numbers, still fits.
  const std::string longest = "https://example.org/" + std::string(100, 'a');
  REQUIRE(valid_download_url(longest));
  CHECK(protocol_mismatch_message(65534, 65535, longest)->size() <= 256);
  CHECK(protocol_mismatch_message(28, 27, url)->find(url) == std::string::npos);
  CHECK(protocol_mismatch_message(18, 27, "")->find("Download") == std::string::npos);
  // The default link fits too, and the server names it when it turns an old client away.
  CHECK(valid_download_url(Config{}.client_download_url));
  CHECK(protocol_mismatch_message(18, 27, Config{}.client_download_url)->size() <= 256);
  Client old_client(h);
  old_client.send(proto::Hello{static_cast<std::uint16_t>(proto::kProtocolVersion - 1), "past"});
  auto refused = h.last<proto::HelloResult>(old_client.peer);
  REQUIRE(refused);
  CHECK_FALSE(refused->ok);
  CHECK(refused->message.find(Config{}.client_download_url) != std::string::npos);
}

TEST_CASE("register, create, enter world, and see each other move", "[server]") {
  Harness h;
  Client a(h);
  Client b(h);
  auto ea = a.login_and_enter("alice", "Aldric");
  auto eb = b.login_and_enter("bobby", "Brenna");
  h.tick();

  // The starting area also has mobs in view; look at players only.
  auto players_spawned = [&](net::PeerId peer) {
    std::vector<proto::EntitySpawn> out;
    for (auto& sp : h.received<proto::EntitySpawn>(peer))
      if (sp.kind == static_cast<std::uint8_t>(EntityKind::Player)) out.push_back(sp);
    return out;
  };
  auto spawns_a = players_spawned(a.peer);
  REQUIRE(spawns_a.size() == 1);
  CHECK(spawns_a[0].name == "Brenna");
  CHECK(spawns_a[0].entity_id == eb.entity_id);
  REQUIRE(players_spawned(b.peer).size() == 1);

  // Alice walks north for one second.
  float pz = ea.z;
  for (std::uint32_t s = 1; s <= 20; ++s) {
    pz += ea.run_speed / static_cast<float>(ea.tick_rate);
    a.send(proto::MoveInput{s, 0.0f, 1.0f, 0.0f, ea.x, 0.0f, pz, {}});
    h.tick();
  }
  auto snap_b = h.last<proto::Snapshot>(b.peer);
  REQUIRE(snap_b);
  auto alice = std::find_if(snap_b->entities.begin(), snap_b->entities.end(), [&](const auto& e) { return e.entity_id == ea.entity_id; });
  REQUIRE(alice != snap_b->entities.end());
  CHECK(alice->z > ea.z + 6.5f);
  auto snap_a = h.last<proto::Snapshot>(a.peer);
  CHECK(snap_a->ack_seq == 20);
  CHECK(h.received<proto::MoveCorrection>(a.peer).empty());

  // Say chat reaches the nearby player.
  a.send(proto::ChatSay{"  well met  "});
  auto chat = h.received<proto::ChatMessage>(b.peer);
  REQUIRE_FALSE(chat.empty());
  CHECK(chat.back().from_name == "Aldric");
  CHECK(chat.back().text == "well met");

  // Logout despawns for the other player.
  a.send(proto::Logout{});
  h.tick();
  auto despawns = h.received<proto::EntityDespawn>(b.peer);
  REQUIRE(std::count_if(despawns.begin(), despawns.end(), [&](const auto& d) { return d.entity_id == ea.entity_id; }) == 1);
  CHECK(h.server->players_in_world() == 1);
}

TEST_CASE("position persists across logout and re-login", "[server]") {
  Harness h;
  Client a(h);
  auto ea = a.login_and_enter("persist", "Pellam");
  for (std::uint32_t s = 1; s <= 10; ++s) {
    a.send(proto::MoveInput{s, 1.0f, 0.0f, 0.0f, ea.x + 0.35f * static_cast<float>(s), 0.0f, ea.z, {}});
    h.tick();
  }
  a.send(proto::Logout{});
  h.tick();
  auto list = h.last<proto::CharList>(a.peer);
  REQUIRE(list);
  a.send(proto::EnterWorld{list->characters.at(0).id});
  h.tick();
  auto again = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(again->ok);
  CHECK(again->x > ea.x + 3.0f);
}

TEST_CASE("passwords are checked by the TLS login service; bogus tickets lock out", "[server]") {
  Harness h;
  Client a(h);
  a.login("carol");

  Client b(h);
  b.hello();
  auto bad = b.tls_login("carol", "wrongpassword", false);
  CHECK_FALSE(bad.ok);
  CHECK(bad.ticket.empty());
  CHECK(bad.message == "Invalid username or password.");
  CHECK_FALSE(b.tls_login("nobody", "password123", false).ok);
  CHECK_FALSE(b.tls_login("carol", "password123", true).ok);  // already taken

  for (int i = 0; i < 5; ++i) {
    b.send(proto::TicketLogin{"not-a-real-ticket"});
    h.tick();
    CHECK_FALSE(h.last<proto::AuthResult>(b.peer)->ok);
  }
  CHECK(h.transport.disconnecting.contains(b.peer));
}

TEST_CASE("tickets are single-use and bound to the connection they were issued for", "[server]") {
  Harness h;
  Client a(h);
  Client thief(h);
  a.hello();
  thief.hello();
  auto out = a.tls_login("victim", "password123", true);
  REQUIRE(out.ok);

  thief.send(proto::TicketLogin{out.ticket});  // sniffed ticket, wrong connection
  h.tick();
  CHECK_FALSE(h.last<proto::AuthResult>(thief.peer)->ok);

  a.send(proto::TicketLogin{out.ticket});  // still valid for its owner
  h.tick();
  CHECK(h.last<proto::AuthResult>(a.peer)->ok);

  Client again(h);
  again.hello();
  again.send(proto::TicketLogin{out.ticket});  // already consumed
  h.tick();
  CHECK_FALSE(h.last<proto::AuthResult>(again.peer)->ok);
}

TEST_CASE("duplicate login kicks the older session", "[server]") {
  Harness h;
  Client a(h);
  a.login_and_enter("dupe", "Dorian");
  Client b(h);
  b.login("dupe", "password123", false);
  CHECK(h.transport.disconnecting.contains(a.peer));
  CHECK(h.last<proto::Kick>(a.peer)->reason.find("another location") != std::string::npos);
  CHECK(h.server->players_in_world() == 0);  // old character saved and removed
}

TEST_CASE("character rules are enforced server-side", "[server]") {
  Harness h;
  Client a(h);
  a.login("eve_1");

  a.send(proto::CharCreate{"Gorm", "deepkin", "wizard", "cragmouth", 0, 0});  // class not allowed for race
  h.tick();
  CHECK_FALSE(h.last<proto::CharCreateResult>(a.peer)->ok);
  a.send(proto::CharCreate{"Gorm", "deepkin", "warrior", "emberhold", 0, 0});  // city not allowed for race
  h.tick();
  CHECK_FALSE(h.last<proto::CharCreateResult>(a.peer)->ok);
  a.send(proto::CharCreate{"X1", "deepkin", "warrior", "cragmouth", 0, 0});  // bad name
  h.tick();
  CHECK_FALSE(h.last<proto::CharCreateResult>(a.peer)->ok);
  a.send(proto::CharCreate{"clear", "deepkin", "warrior", "cragmouth", 0, 0});  // a command keyword
  h.tick();
  CHECK(h.last<proto::CharCreateResult>(a.peer)->message == "That name is reserved.");

  const char* names[] = {"Aone", "Atwo", "Athree", "Afour", "Afive"};
  for (const char* n : names) {
    a.send(proto::CharCreate{n, "highlander", "monk", "emberhold", 0, 0});
    h.tick();
  }
  auto last = h.last<proto::CharCreateResult>(a.peer);
  CHECK_FALSE(last->ok);
  CHECK(last->message.find("4 characters") != std::string::npos);
  CHECK(h.last<proto::CharList>(a.peer)->characters.size() == 4);

  // Delete, and someone else's id is not deletable.
  const auto id = h.last<proto::CharList>(a.peer)->characters[0].id;
  a.send(proto::CharDelete{id + 1000});
  h.tick();
  CHECK_FALSE(h.last<proto::CharDeleteResult>(a.peer)->ok);
  a.send(proto::CharDelete{id});
  h.tick();
  CHECK(h.last<proto::CharDeleteResult>(a.peer)->ok);
  CHECK(h.last<proto::CharList>(a.peer)->characters.size() == 3);
}

TEST_CASE("messages in the wrong state or direction are violations", "[server]") {
  Harness h;
  Client a(h);
  a.send(proto::EnterWorld{1});  // before hello
  a.send(proto::Snapshot{});     // server->client type
  a.send(proto::Hello{proto::kProtocolVersion, "t"});
  a.send(proto::Hello{proto::kProtocolVersion, "t"});  // duplicate
  // Correct id but wrong channel.
  h.server->on_packet(a.peer, 0, proto::encode_packet(proto::MoveInput{}));
  CHECK_FALSE(h.transport.disconnecting.contains(a.peer));
  for (int i = 0; i < 10; ++i) a.send(proto::EnterWorld{1});
  h.tick();
  CHECK(h.transport.disconnecting.contains(a.peer));
}

TEST_CASE("malformed packet storm never crashes the server", "[server][fuzz]") {
  Harness h;
  Client good(h);
  auto e = good.login_and_enter("steady", "Steady");
  std::mt19937 rng(4242);

  // Many hostile peers in every state blast garbage and mutated packets.
  for (int round = 0; round < 60; ++round) {
    Client bad(h);
    const int stage = round % 3;
    if (stage == 1) bad.hello();
    if (stage == 2) bad.login("bad" + std::to_string(round));
    for (int i = 0; i < 400; ++i) {
      std::vector<std::uint8_t> pkt(rng() % 80);
      for (auto& b : pkt) b = static_cast<std::uint8_t>(rng());
      if (pkt.size() >= 2 && (i & 1)) {
        static const std::uint16_t ids[] = {1, 10, 11, 20, 23, 25, 27, 29, 42, 50};
        const auto id = ids[rng() % std::size(ids)];
        pkt[0] = static_cast<std::uint8_t>(id);
        pkt[1] = static_cast<std::uint8_t>(id >> 8);
      }
      h.server->on_packet(bad.peer, static_cast<std::uint8_t>(rng() % 3), pkt);
      h.tick();  // one intent per tick: under the packet rate limit, so every one is processed
    }
    h.tick();
    CHECK(h.transport.disconnecting.contains(bad.peer));
    h.server->on_disconnect(bad.peer);
  }
  h.server->on_packet(999999, 0, std::vector<std::uint8_t>{1, 2, 3});  // unknown peer

  // The honest player is unaffected and still simulated.
  CHECK_FALSE(h.transport.disconnecting.contains(good.peer));
  good.send(proto::MoveInput{1, 1.0f, 0.0f, 0.0f, e.x + 0.35f, 0.0f, e.z, {}});
  h.tick(2);
  CHECK(h.last<proto::Snapshot>(good.peer)->ack_seq == 1);
}

TEST_CASE("rate limiting drops floods and eventually kicks", "[server]") {
  Harness h;
  Client a(h);
  a.login("flooder");
  // CharListRequest is legal in this state, so only the rate limiter can stop it.
  for (int i = 0; i < 5000; ++i) a.send(proto::CharListRequest{});
  CHECK(h.transport.disconnecting.empty());  // kick is applied at end of tick
  h.tick();
  CHECK(h.transport.disconnecting.contains(a.peer));
}

TEST_CASE("max_players caps how many characters are in the world", "[server]") {
  Harness h(1);
  Client a(h);
  a.login_and_enter("first", "Firstin");
  Client b(h);
  b.login("second");
  b.send(proto::CharCreate{"Secondin", "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  b.send(proto::EnterWorld{h.last<proto::CharCreateResult>(b.peer)->character.id});
  h.tick();
  auto r = h.last<proto::EnterWorldResult>(b.peer);
  REQUIRE(r);
  CHECK_FALSE(r->ok);
  CHECK(r->message.find("full") != std::string::npos);
  CHECK(h.server->players_in_world() == 1);

  a.send(proto::Logout{});  // a slot frees up
  h.tick();
  b.send(proto::EnterWorld{h.last<proto::CharCreateResult>(b.peer)->character.id});
  h.tick();
  CHECK(h.last<proto::EnterWorldResult>(b.peer)->ok);
}

TEST_CASE("shutdown kicks everyone and saves", "[server]") {
  Harness h;
  Client a(h);
  a.login_and_enter("closer", "Closer");
  h.server->shutdown("bye");
  CHECK(h.last<proto::Kick>(a.peer)->reason == "bye");
  CHECK(h.server->players_in_world() == 0);
}

TEST_CASE("entering the world sends abilities, skills, inventory, and stats", "[server][combat]") {
  Harness h;
  Client a(h);
  a.login_and_enter("fighter", "Fighter");
  auto abilities = h.last<proto::AbilityList>(a.peer);
  REQUIRE(abilities);
  CHECK(abilities->abilities.size() >= 10);
  CHECK(abilities->abilities.front().level == 1);
  REQUIRE(h.last<proto::SkillValues>(a.peer));
  auto inv = h.last<proto::Inventory>(a.peer);
  REQUIRE(inv);
  CHECK(inv->bank_slots == 16);
  auto stats = h.last<proto::PlayerStats>(a.peer);
  REQUIRE(stats);
  CHECK(stats->level == 1);
  CHECK(stats->hp == stats->max_hp);
  CHECK(stats->max_hp > 0);
}

TEST_CASE("combat over the wire: target, fight, die, respawn, recover the corpse", "[server][combat]") {
  Harness h;
  Client a(h);
  auto ew = a.login_and_enter("warrior", "Warbold");
  Zone* z = h.server->zone(ew.zone_id);
  REQUIRE(z);
  // A rat right next to us.
  const EntityId rat = z->spawn_mob(*h.content.find_mob("ember_rat"), {ew.x + 2.0f, 0.0f, ew.z});
  h.tick();
  a.send(proto::SetTarget{rat});
  auto ti = h.last<proto::TargetInfo>(a.peer);
  REQUIRE(ti);
  CHECK(ti->entity_id == rat);
  CHECK(ti->name == "an ember rat");
  a.send(proto::UseAbility{"rising_kick", 0});
  CHECK(h.last<proto::AbilityResult>(a.peer)->ok);
  a.send(proto::AutoAttack{true});
  for (int i = 0; i < 20 * 120; ++i) {
    const MobEntity* m = z->find_mob(rat);
    if (!m || !m->alive()) break;
    h.tick();
  }
  const MobEntity* m = z->find_mob(rat);
  REQUIRE((!m || !m->alive()));
  CHECK_FALSE(h.received<proto::CombatEvent>(a.peer).empty());
  CHECK(h.last<proto::PlayerStats>(a.peer)->xp > 0);

  // Now something we cannot beat.
  const EntityId boss = z->spawn_mob(*h.content.find_mob("grimjaw"), {ew.x + 2.0f, 0.0f, ew.z + 1.0f});
  for (int i = 0; i < 20 * 60 && !h.last<proto::PlayerDied>(a.peer); ++i) h.tick();
  auto died = h.last<proto::PlayerDied>(a.peer);
  REQUIRE(died);
  CHECK(died->killer == "Grimjaw the Ancient");
  // Camping while dead revives at the bind point; the corpse stays behind (and is in the database).
  a.send(proto::Logout{});
  h.tick();
  CHECK(z->find_corpse(died->corpse_id) != nullptr);
  (void)boss;

  // A fresh server on the same database restores the corpse.
  h.server = std::make_unique<GameServer>(h.cfg, h.content, h.transport, h.db, h.tickets, 7779, "test-cert");
  h.tick();
  Zone* z2 = h.server->zone(ew.zone_id);
  REQUIRE(z2->corpse_count() == 1);
  std::string owner;
  z2->for_each_corpse([&](const CorpseEntity& c) { owner = c.owner_name; });
  CHECK(owner == "Warbold");
}

TEST_CASE("combat intents outside the world are violations; spam is dropped", "[server][combat]") {
  Harness h;
  Client a(h);
  a.hello();
  a.send(proto::SetTarget{1});
  a.send(proto::LootOpen{1});
  CHECK(h.server->session_count() == 1);
  Client b(h);
  b.login_and_enter("spammer", "Spammer");
  for (int i = 0; i < 200; ++i) b.send(proto::UseAbility{"rising_kick", 12345});
  h.tick();
  const auto results = h.received<proto::AbilityResult>(b.peer);
  CHECK(results.size() < 50);  // the action limiter dropped most of them
  CHECK_FALSE(h.transport.disconnecting.contains(b.peer));
}

namespace {
// The id of the character this client is playing (from the list it saw at character select).
std::uint64_t list_before_logout(Harness& h, Client& a) {
  const auto ew = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(ew);
  const auto lists = h.received<proto::CharList>(a.peer);
  REQUIRE_FALSE(lists.empty());
  REQUIRE_FALSE(lists.back().characters.empty());
  return lists.back().characters.front().id;
}
}  // namespace

TEST_CASE("a wizard over the wire: cast, buy, scribe, memorize, and keep it all across a relog", "[server][spells]") {
  Harness h;
  Client a(h);
  auto ew = a.login_and_enter("caster", "Magewin", "wizard");
  Zone* z = h.server->zone(ew.zone_id);
  REQUIRE(z);
  auto book = h.last<proto::SpellBook>(a.peer);
  REQUIRE(book);
  CHECK(book->spells.size() == 2);
  auto bar = h.last<proto::GemBar>(a.peer);
  REQUIRE(bar);
  CHECK(bar->unlocked == 2);
  REQUIRE(bar->gems.size() == 8);
  CHECK(bar->gems[0].spell_id == "ember_dart");
  CHECK(h.last<proto::BuffList>(a.peer));

  const EntityId rat = z->spawn_mob(*h.content.find_mob("ember_rat"), {ew.x + 15.0f, 0.0f, ew.z});
  h.tick();
  a.send(proto::SetTarget{rat});
  a.send(proto::CastSpell{0, 0});
  auto start = h.last<proto::CastStart>(a.peer);
  REQUIRE(start);
  CHECK(start->spell_id == "ember_dart");
  h.tick(60);
  auto end = h.last<proto::CastEnd>(a.peer);
  REQUIRE(end);
  CHECK(end->result == static_cast<std::uint8_t>(CastResult::Completed));
  // Ward of Glass on ourselves. The rat is biting, so a cast can be interrupted (a failed concentration
  // check): try again a few times.
  bool warded = false;
  for (int attempt = 0; attempt < 4 && !warded; ++attempt) {
    h.tick(40);  // past the global cooldown
    a.send(proto::CastSpell{1, 0});
    h.tick(80);
    for (const auto& bl : h.received<proto::BuffList>(a.peer))
      if (bl.entity_id == ew.entity_id)
        for (const auto& b : bl.buffs) warded = warded || b.spell_id == "ward_of_glass";
  }
  CHECK(warded);

  // Hold the rat (it is fighting us) so we can leave combat and memorize.
  if (z->find_mob(rat) && z->find_mob(rat)->alive()) {
    AbilityDef hold;
    hold.id = hold.name = hold.stack_group = "test_hold";
    hold.target = TargetType::Enemy;
    EffectDef mez;
    mez.type = EffectType::Mez;
    mez.duration = 600;
    hold.effects.push_back(mez);
    z->force_effect(rat, hold, 60, *h.server);
  }
  // Level up, buy and scribe a scroll from the trainer, and memorize it.
  PlayerEntity* me = nullptr;
  z->for_each_player([&](const PlayerEntity& p) { me = z->find(p.id); });
  REQUIRE(me);
  z->grant_xp(me->id, total_xp_for_level(5, h.content.rules.xp), *h.server);
  me->coin = 500;
  EntityId trainer = 0;
  z->for_each_npc([&](const NpcEntity& n) {
    if (n.def->id == "archmage_torvan") trainer = n.id;
  });
  REQUIRE(trainer != 0);
  h.tick(30);  // wait out combat before memorizing
  a.send(proto::TrainerOpen{trainer});
  auto win = h.last<proto::TrainerWindow>(a.peer);
  REQUIRE(win);
  CHECK(win->name == "Archmage Torvan Quill");
  a.send(proto::TrainerBuy{trainer, "scroll_frost_needle"});
  int slot = -1;
  const auto inv = h.last<proto::Inventory>(a.peer);
  REQUIRE(inv);
  for (const auto& it : inv->items)
    if (it.item_id == "scroll_frost_needle") slot = it.slot;
  REQUIRE(slot >= 0);
  a.send(proto::ScribeSpell{static_cast<std::uint16_t>(slot)});
  CHECK(h.last<proto::SpellBook>(a.peer)->spells.size() == 3);
  h.tick(20 * 7);
  a.send(proto::MemorizeSpell{2, "frost_needle"});
  {
    const auto bar_now = h.last<proto::GemBar>(a.peer);
    REQUIRE(bar_now);
    REQUIRE(bar_now->gems.size() >= 3);
    CHECK(bar_now->gems[2].spell_id == "frost_needle");
  }

  const std::uint64_t my_id = list_before_logout(h, a);
  h.transport.sent.clear();  // only what logging out sends counts below
  a.send(proto::Logout{});
  h.tick();
  auto list = h.last<proto::CharList>(a.peer);
  REQUIRE(list);  // logging out returns us to character select with a fresh list
  REQUIRE(std::any_of(list->characters.begin(), list->characters.end(), [&](const auto& c) { return c.id == my_id; }));
  h.transport.sent.clear();  // only what re-entering sends counts below
  a.send(proto::EnterWorld{my_id});
  h.tick();
  const auto again = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(again);
  REQUIRE(again->ok);
  REQUIRE(h.last<proto::SpellBook>(a.peer));
  REQUIRE(h.last<proto::GemBar>(a.peer));
  CHECK(h.last<proto::SpellBook>(a.peer)->spells.size() == 3);
  {
    const auto bar_now = h.last<proto::GemBar>(a.peer);
    REQUIRE(bar_now);
    REQUIRE(bar_now->gems.size() >= 3);
    CHECK(bar_now->gems[2].spell_id == "frost_needle");
  }
  bool kept = false;
  const auto buffs = h.last<proto::BuffList>(a.peer);
  REQUIRE(buffs);
  for (const auto& b : buffs->buffs) kept = kept || b.spell_id == "ward_of_glass";
  CHECK(kept);
  // A bad gem is refused with a message.
  h.transport.sent.clear();
  a.send(proto::CastSpell{200, 0});
  const auto refused = h.last<proto::AbilityResult>(a.peer);
  REQUIRE(refused);
  CHECK(refused->message == "You have no spell memorized there.");
}

TEST_CASE("Phase 21: a recast timer runs on while the character is logged out", "[server][spells][db]") {
  Harness h;
  Client a(h);
  auto ew = a.login_and_enter("stalwart", "Stalwen");
  Zone* z = h.server->zone(ew.zone_id);
  REQUIRE(z);
  EntityId me = 0;
  z->for_each_player([&](const PlayerEntity& p) { me = p.id; });
  z->grant_xp(me, total_xp_for_level(40, h.content.rules.xp), *h.server);
  h.tick(20 * 7);  // out of combat
  a.send(proto::UseAbility{"stalwart_resolve", 0});  // 15 minutes to recast
  h.tick();
  REQUIRE(h.last<proto::AbilityResult>(a.peer));
  REQUIRE(h.last<proto::AbilityResult>(a.peer)->ok);
  std::string zone_id = ew.zone_id;
  auto left_now = [&]() -> float {
    Zone* zz = h.server->zone(zone_id);
    REQUIRE(zz);
    int players = 0;
    float left = 0.0f;
    zz->for_each_player([&](const PlayerEntity& p) {
      ++players;
      for (const auto& t : zz->saved_timers(p))
        if (t.ability_id == "stalwart_resolve") left = t.seconds_left;
    });
    REQUIRE(players == 1);  // back in the world, not a stale answer
    return left;
  };
  auto away = [&](std::int64_t seconds) {
    a.send(proto::Logout{});
    h.tick();
    const auto list = h.last<proto::CharList>(a.peer);
    REQUIRE(list);
    h.server->advance_wall_clock(seconds);
    const std::size_t entered = h.received<proto::EnterWorldResult>(a.peer).size();
    a.send(proto::EnterWorld{list->characters.at(0).id});
    h.tick();
    const auto results = h.received<proto::EnterWorldResult>(a.peer);
    REQUIRE(results.size() == entered + 1);  // a fresh answer to this entry
    REQUIRE(results.back().ok);
    zone_id = results.back().zone_id;
  };
  away(600);  // ten minutes logged out: five left
  CHECK(left_now() == Catch::Approx(300.0f).margin(5.0f));
  away(200);  // counted from the last save, not the first: three more minutes gone, about 100 s left
  CHECK(left_now() == Catch::Approx(100.0f).margin(5.0f));
  away(200);  // ready
  CHECK(left_now() == 0.0f);
}

TEST_CASE("gender is validated, stored, and shown to other players", "[server][models]") {
  Harness h;
  Client a(h);
  a.login("gwen_g");
  a.send(proto::CharCreate{"Gwenna", "highlander", "warrior", "emberhold", 2, 0});  // no such gender
  h.tick();
  CHECK_FALSE(h.last<proto::CharCreateResult>(a.peer)->ok);
  a.send(proto::CharCreate{"Gorrik", "deepkin", "warrior", "cragmouth", 1, 0});
  h.tick();
  auto created = h.last<proto::CharCreateResult>(a.peer);
  REQUIRE(created->ok);
  CHECK(created->character.gender == 1);
  REQUIRE(h.last<proto::CharList>(a.peer)->characters.size() == 1);
  CHECK(h.last<proto::CharList>(a.peer)->characters[0].gender == 1);
  a.send(proto::EnterWorld{created->character.id});
  h.tick();
  REQUIRE(h.last<proto::EnterWorldResult>(a.peer)->ok);

  Client b(h);
  b.login_and_enter("brin_g", "Brinna");  // gender 0
  h.tick();
  bool saw = false;
  for (const auto& sp : h.received<proto::EntitySpawn>(b.peer)) {
    if (sp.name != "Gorrik") continue;
    saw = true;
    CHECK(sp.gender == 1);
    CHECK(sp.race == "deepkin");
  }
  CHECK(saw);
  for (const auto& sp : h.received<proto::EntitySpawn>(a.peer))
    if (sp.name == "Brinna") CHECK(sp.gender == 0);
}

// ---------------------------------------------------------------- Phase 5: items over the wire

namespace {

int carried(const proto::Inventory& inv, const std::string& id) {
  int n = 0;
  for (const auto& s : inv.items)
    if (s.item_id == id) n += s.count;
  return n;
}

std::uint16_t slot_of(const proto::Inventory& inv, const std::string& id) {
  for (const auto& s : inv.items)
    if (s.item_id == id) return s.slot;
  return 0xFFFF;
}

// Logs an existing account back in and enters the world with its first character.
proto::EnterWorldResult relog(Harness& h, Client& c, const std::string& user) {
  c.login(user, "password123", false);
  auto list = h.last<proto::CharList>(c.peer);
  REQUIRE(list);
  REQUIRE_FALSE(list->characters.empty());
  c.send(proto::EnterWorld{list->characters.front().id});
  h.tick();
  auto ew = h.last<proto::EnterWorldResult>(c.peer);
  REQUIRE(ew);
  REQUIRE(ew->ok);
  return *ew;
}

}  // namespace

TEST_CASE("a new character starts with its class kit worn and packed", "[server][items]") {
  Harness h;
  Client a(h);
  a.login_and_enter("kitted", "Kitted", "warrior");
  auto inv = h.last<proto::Inventory>(a.peer);
  REQUIRE(inv);
  CHECK(slot_of(*inv, "training_sword") == equip_code(EquipSlot::Primary));
  CHECK(slot_of(*inv, "training_shield") == equip_code(EquipSlot::Secondary));
  CHECK(carried(*inv, "trail_rations") == 5);
  CHECK(slot_of(*inv, "cloth_pouch") == general_code(0));
  auto sheet = h.last<proto::CharacterSheet>(a.peer);
  REQUIRE(sheet);
  CHECK(sheet->weapon_damage >= 6);
}

TEST_CASE("trades over the wire are saved for both sides at once; a disconnect mid-trade moves nothing", "[server][items][trade]") {
  Harness h;
  Client a(h);
  Client b(h);
  const auto ea = a.login_and_enter("trader_a", "Traderone").entity_id;
  const auto eb = b.login_and_enter("trader_b", "Tradertwo").entity_id;
  Zone* z = h.server->zone("proving_flats");
  REQUIRE(z);
  z->find(ea)->pos = {0, 0, 0};
  z->find(eb)->pos = {3, 0, 0};
  REQUIRE(z->give(ea, "longsword_t2", 1, *h.server));
  z->find(eb)->coin = 400;
  h.tick(25);
  const auto sword = slot_of(*h.last<proto::Inventory>(a.peer), "longsword_t2");
  REQUIRE(sword != 0xFFFF);
  a.send(proto::TradeRequest{eb});
  REQUIRE(h.last<proto::TradeInvite>(b.peer));
  b.send(proto::TradeRespond{ea, true});
  a.send(proto::TradeSetItem{0, sword});
  const auto seen = h.last<proto::TradeState>(a.peer);  // what A looks at before B adds coin
  REQUIRE(seen);
  b.send(proto::TradeSetCoin{150});
  // A's accept names the offer it saw; B's coin changed it since, so it does not count.
  a.send(proto::TradeAccept{true, seen->trade_id, seen->revision});
  CHECK_FALSE(h.last<proto::TradeState>(b.peer)->their_accept);
  const auto now = h.last<proto::TradeState>(a.peer);
  a.send(proto::TradeAccept{true, now->trade_id, now->revision});
  b.send(proto::TradeAccept{true, now->trade_id, now->revision});
  h.tick();
  auto closed = h.last<proto::TradeClosed>(a.peer);
  REQUIRE(closed);
  CHECK(closed->completed);
  // Both leave at once; what was saved is what they log back in with.
  h.server->on_disconnect(a.peer);
  h.server->on_disconnect(b.peer);
  h.tick();
  Client a2(h);
  Client b2(h);
  const auto ea2 = relog(h, a2, "trader_a").entity_id;
  const auto eb2 = relog(h, b2, "trader_b").entity_id;
  CHECK(carried(*h.last<proto::Inventory>(a2.peer), "longsword_t2") == 0);
  CHECK(carried(*h.last<proto::Inventory>(b2.peer), "longsword_t2") == 1);
  CHECK(h.last<proto::Inventory>(b2.peer)->coin == 250);
  CHECK(h.last<proto::Inventory>(a2.peer)->coin >= 150);
  // Second trade: B offers the sword back, A accepts, B vanishes before accepting.
  z->find(ea2)->pos = {0, 0, 0};
  z->find(eb2)->pos = {3, 0, 0};
  h.tick(25);
  const auto back = slot_of(*h.last<proto::Inventory>(b2.peer), "longsword_t2");
  b2.send(proto::TradeRequest{ea2});
  a2.send(proto::TradeRespond{eb2, true});
  b2.send(proto::TradeSetItem{0, back});
  const auto st2 = h.last<proto::TradeState>(a2.peer);
  REQUIRE(st2);
  a2.send(proto::TradeAccept{true, st2->trade_id, st2->revision});
  h.server->on_disconnect(b2.peer);
  h.tick(2);
  auto gone = h.last<proto::TradeClosed>(a2.peer);
  REQUIRE(gone);
  CHECK_FALSE(gone->completed);
  CHECK(z->find(ea2)->trade == 0);
  CHECK(carried(*h.last<proto::Inventory>(a2.peer), "longsword_t2") == 0);
  Client b3(h);
  relog(h, b3, "trader_b");
  CHECK(carried(*h.last<proto::Inventory>(b3.peer), "longsword_t2") == 1);
}

TEST_CASE("the auction board over the wire: list with a fee, find, buy, and collect the proceeds", "[server][items][auction]") {
  Harness h;
  Client s(h);
  Client b(h);
  const auto es = s.login_and_enter("auc_seller", "Sellsword").entity_id;
  const auto eb = b.login_and_enter("auc_buyer", "Buyerling").entity_id;
  h.tick();  // auctions load
  Zone* z = h.server->zone("proving_flats");
  EntityId auctioneer = 0;
  z->for_each_npc([&](const NpcEntity& n) {
    if (n.def->role == "auctioneer") auctioneer = n.id;
  });
  REQUIRE(auctioneer != 0);
  const Vec3 at_npc = z->find_npc(auctioneer)->pos;
  z->find(es)->pos = {at_npc.x + 2, 0, at_npc.z};
  z->find(eb)->pos = {at_npc.x - 2, 0, at_npc.z};
  z->find(es)->coin = 100;
  z->find(eb)->coin = 5000;
  REQUIRE(z->give(es, "plate_t2_chest", 1, *h.server));
  h.tick(25);
  s.send(proto::AuctionOpen{auctioneer});
  REQUIRE(h.last<proto::AuctionWindow>(s.peer));
  const auto slot = slot_of(*h.last<proto::Inventory>(s.peer), "plate_t2_chest");
  s.send(proto::AuctionPost{auctioneer, slot, "longsword_t2", 1000});  // not what is in that slot: refused
  CHECK(h.server->auctions().size() == 0);
  s.send(proto::AuctionPost{auctioneer, slot, "plate_t2_chest", 1000});
  h.tick();
  CHECK(z->find(es)->coin == 50);  // 5% fee
  CHECK(carried(*h.last<proto::Inventory>(s.peer), "plate_t2_chest") == 0);
  REQUIRE(h.server->auctions().size() == 1);
  b.send(proto::AuctionSearch{auctioneer, "breastplate", "", 0, 0, 0, false});
  auto found = h.last<proto::AuctionResults>(b.peer);
  REQUIRE(found);
  REQUIRE(found->entries.size() == 1);
  CHECK(found->entries[0].seller == "Sellsword");
  b.send(proto::AuctionBuy{auctioneer, found->entries[0].id, 999});  // the listed price changed: refused
  CHECK(z->find(eb)->coin == 5000);
  b.send(proto::AuctionBuy{auctioneer, found->entries[0].id, 1000});
  h.tick();
  CHECK(z->find(eb)->coin == 4000);
  CHECK(carried(*h.last<proto::Inventory>(b.peer), "plate_t2_chest") == 1);
  s.send(proto::AuctionOpen{auctioneer});  // collects the sale
  h.tick();
  CHECK(z->find(es)->coin == 1050);
  CHECK(h.server->auctions().size() == 0);
  // Too far from the auctioneer: refused.
  z->find(eb)->pos = {at_npc.x + 100, 0, at_npc.z};
  h.tick(25);
  b.send(proto::AuctionPost{auctioneer, slot_of(*h.last<proto::Inventory>(b.peer), "plate_t2_chest"), "plate_t2_chest", 10});
  CHECK(h.server->auctions().size() == 0);
}

TEST_CASE("item intents from a hostile client are refused without harm", "[server][items][fuzz]") {
  Harness h;
  Client a(h);
  const auto ea = a.login_and_enter("prober", "Prober").entity_id;
  std::mt19937 rng(9);
  Zone* z = h.server->zone("proving_flats");
  for (int i = 0; i < 1500; ++i) {
    const auto s1 = static_cast<std::uint16_t>(rng());
    const auto s2 = static_cast<std::uint16_t>(rng() % 3 ? rng() % 0x300 : rng());
    switch (rng() % 8) {
      case 0: a.send(proto::MoveItem{s1, s2, static_cast<std::uint16_t>(rng())}); break;
      case 1: a.send(proto::DestroyItem{s1, "training_sword"}); break;
      case 2: a.send(proto::UseItem{s2, static_cast<std::uint32_t>(rng())}); break;
      case 3: a.send(proto::VendorSell{static_cast<std::uint32_t>(rng()), s2, 0}); break;
      case 4: a.send(proto::TradeSetItem{static_cast<std::uint8_t>(rng()), s2}); break;
      case 5: a.send(proto::BankCoin{rng() % 2 == 0, rng()}); break;
      case 6: a.send(proto::AuctionBuy{static_cast<std::uint32_t>(rng()), rng(), rng()}); break;
      case 7: a.send(proto::LootRollChoice{static_cast<std::uint32_t>(rng()), static_cast<std::uint8_t>(rng() % 3)}); break;
    }
    h.tick();  // one intent per tick: under the packet rate limit, so every one is processed
  }
  REQUIRE(z->find(ea));
  // The kit is still all there (moves may rearrange it, never duplicate it).
  int swords = 0;
  z->find(ea)->inv.for_each([&](SlotCode, const ItemStackState& st) {
    if (st.item_id == "training_sword") ++swords;
  });
  CHECK(swords <= 1);
}

TEST_CASE("a trade whose save fails is retried with both sides together, even after a logout", "[server][items][trade][db]") {
  Harness h(200, true);
  REQUIRE(h.flaky);
  Client a(h);
  Client b(h);
  const auto ea = a.login_and_enter("flaky_a", "Flakyone").entity_id;
  const auto eb = b.login_and_enter("flaky_b", "Flakytwo").entity_id;
  Zone* z = h.server->zone("proving_flats");
  z->find(ea)->pos = {0, 0, 0};
  z->find(eb)->pos = {3, 0, 0};
  REQUIRE(z->give(ea, "longsword_t2", 1, *h.server));
  h.tick(25);
  const auto sword = slot_of(*h.last<proto::Inventory>(a.peer), "longsword_t2");
  a.send(proto::TradeRequest{eb});
  b.send(proto::TradeRespond{ea, true});
  a.send(proto::TradeSetItem{0, sword});
  const auto st = h.last<proto::TradeState>(a.peer);
  REQUIRE(st);
  h.flaky->fail = 6;  // the trade save and its two retries fail, and so does the logout save below
  a.send(proto::TradeAccept{true, st->trade_id, st->revision});
  b.send(proto::TradeAccept{true, st->trade_id, st->revision});
  REQUIRE(h.last<proto::TradeClosed>(a.peer)->completed);
  h.tick();  // the failure comes back to the game thread: both sides are queued again
  h.server->on_disconnect(a.peer);  // A leaves while saves still fail: kept in memory for the retry
  h.tick();
  CHECK(h.flaky->fail == 0);
  h.tick(25);  // the next flush stores A (offline) and B together
  h.server->on_disconnect(b.peer);
  h.tick();
  Client a2(h);
  Client b2(h);
  relog(h, a2, "flaky_a");
  relog(h, b2, "flaky_b");
  CHECK(carried(*h.last<proto::Inventory>(a2.peer), "longsword_t2") == 0);
  CHECK(carried(*h.last<proto::Inventory>(b2.peer), "longsword_t2") == 1);
}

TEST_CASE("zone changes over the wire: travel, zone lines, binding, saving, unloading", "[server][world]") {
  Harness h(200, false, "");  // no test start zone: Emberhold citizens start in Emberhold
  Client a(h);
  auto ew = a.login_and_enter("wanderer", "Wanda");
  CHECK(ew.zone_id == "emberhold");
  CHECK(ew.zone_kind == "hub");
  CHECK_FALSE(ew.zone_change);
  CHECK(ew.layout_hash == h.content.find_zone("emberhold")->layout_hash);
  Zone* hub = h.server->zone("emberhold");
  REQUIRE(hub);
  h.tick(2);

  // The waystone keeper: a paid hop to Thornwood.
  EntityId stone = 0;
  hub->for_each_npc([&](const NpcEntity& n) {
    if (n.def->role == "teleporter") stone = n.id;
  });
  REQUIRE(stone);
  a.send(proto::TravelOpen{stone});
  h.tick();
  CHECK_FALSE(h.last<proto::TravelOptions>(a.peer));  // too far away
  {
    PlayerEntity* me = hub->find(ew.entity_id);
    NpcEntity* sn = hub->find_npc(stone);
    me->pos = {sn->pos.x, 0.0f, sn->pos.z + 3.0f};
  }
  h.tick(2);
  a.send(proto::TravelOpen{stone});
  h.tick();
  auto opts = h.last<proto::TravelOptions>(a.peer);
  REQUIRE(opts);
  REQUIRE_FALSE(opts->options.empty());
  CHECK(opts->options[0].fee == 50);
  hub->find(ew.entity_id)->coin = 10;
  a.send(proto::TravelChoose{stone, opts->options[0].id});
  h.tick();
  CHECK(h.server->zone("emberhold")->find(ew.entity_id));  // too poor: still here
  hub->find(ew.entity_id)->coin = 80;
  a.send(proto::TravelChoose{stone, opts->options[0].id});
  h.tick();
  auto moved = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(moved);
  CHECK(moved->zone_change);
  CHECK(moved->zone_id == "thornwood");
  CHECK_FALSE(hub->find(ew.entity_id));
  Zone* flats = h.server->zone("thornwood");
  REQUIRE(flats);
  const PlayerEntity* p = flats->find(moved->entity_id);
  REQUIRE(p);
  CHECK(p->coin == 30);
  CHECK(p->bind_zone == "emberhold");  // still bound at home

  // Log out and back in: the zone change was saved.
  a.send(proto::Logout{});
  h.tick();
  a.send(proto::CharListRequest{});
  h.tick();
  auto list = h.last<proto::CharList>(a.peer);
  REQUIRE(list);
  REQUIRE(list->characters.size() == 1);
  CHECK(list->characters[0].zone == "thornwood");
  a.send(proto::EnterWorld{list->characters[0].id});
  h.tick();
  auto back = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(back);
  CHECK(back->zone_id == "thornwood");
  CHECK(h.server->zone("thornwood")->find(back->entity_id)->coin == 30);
}

TEST_CASE("zone lines over the wire, and empty zones unload", "[server][world]") {
  Harness h(200, false, "");
  Client a(h);
  auto ew = a.login_and_enter("liner", "Lina");
  REQUIRE(ew.zone_id == "emberhold");
  h.tick(30);  // past the arrival grace
  Zone* hub = h.server->zone("emberhold");
  // Stand at the east road's zone line and take a step.
  PlayerEntity* p = hub->find(ew.entity_id);
  p->pos = {186.0f, 0.0f, 0.0f};
  a.send(proto::MoveInput{1, 1.0f, 0.0f, 0.0f, 186.35f, 0.0f, 0.0f, {}});
  h.tick();
  auto glade = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(glade);
  CHECK(glade->zone_id == "emberglade");
  CHECK(glade->zone_change);
  const ZoneEntryDef* road = h.content.find_zone("emberglade")->find_entry("from_emberhold");
  REQUIRE(road);
  CHECK(std::fabs(glade->x - road->at.x) < 1.0f);
  REQUIRE(h.server->zone("emberglade"));
  // And back again through the glade's west line.
  h.tick(30);
  Zone* g = h.server->zone("emberglade");
  PlayerEntity* gp = g->find(glade->entity_id);
  REQUIRE(gp);
  gp->pos = {-388.5f, g->ground_at(-388.5f, 0), 0.0f};
  a.send(proto::MoveInput{2, -1.0f, 0.0f, 0.0f, -388.85f, 0.0f, 0.0f, {}});
  h.tick();
  auto home = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(home);
  CHECK(home->zone_id == "emberhold");
  // The glade is empty now: it unloads after the idle time (the hub never does).
  h.tick(static_cast<int>(h.cfg.zone_idle_seconds * h.cfg.tick_rate) + 6 * static_cast<int>(h.cfg.tick_rate));
  CHECK_FALSE(h.server->zone("emberglade"));
  CHECK(h.server->zone("emberhold"));
}

TEST_CASE("inputs the old zone sent after a zone change are dropped, and the new count is taken at once", "[server][world][movement]") {
  // The client continues its input counter kZoneChangeSeqGap above the old world's after a zone change.
  // An input sent by the old world before the client heard of the move must neither move the character
  // nor raise the new zone's sequence (which froze players until the restarted counter caught up).
  Harness h(200, false, "");
  Client a(h);
  auto ew = a.login_and_enter("seqlines", "Seqline");
  h.tick(30);
  Zone* hub = h.server->zone("emberhold");
  hub->find(ew.entity_id)->pos = {186.0f, 0.0f, 0.0f};
  a.send(proto::MoveInput{40, 1.0f, 0.0f, 0.0f, 186.35f, 0.0f, 0.0f, {}});
  h.tick();
  auto glade = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(glade);
  REQUIRE(glade->zone_change);
  Zone* z = h.server->zone("emberglade");
  REQUIRE(z);
  const Vec3 arrived = z->find(glade->entity_id)->pos;
  // In flight from the old world: dropped, nothing moves.
  for (std::uint32_t seq = 41; seq <= 43; ++seq) a.send(proto::MoveInput{seq, 0.0f, -1.0f, 0.0f, arrived.x, 0.0f, arrived.z - 0.35f, {}});
  h.tick(3);
  CHECK(horizontal_distance(z->find(glade->entity_id)->pos, arrived) < 0.01f);
  // The new world's first input (old count + gap + 1) moves at once.
  const std::uint32_t first = 43 + Zone::kZoneChangeSeqGap + 1;
  float pz = arrived.z;
  for (std::uint32_t i = 0; i < 5; ++i) {
    pz -= 0.35f;
    a.send(proto::MoveInput{first + i, 0.0f, -1.0f, 0.0f, arrived.x, 0.0f, pz, {}});
    h.tick();
  }
  CHECK(horizontal_distance(z->find(glade->entity_id)->pos, arrived) > 1.0f);
}
