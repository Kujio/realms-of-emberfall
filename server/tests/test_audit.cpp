// Phase 18: fixes from an external codebase audit (kept outside the repository; IDs as in docs/PROGRESS.md),
// one test case (or a few) per finding.
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <atomic>
#include <filesystem>
#include <future>
#include <thread>

#include <sqlite3.h>

#include "auth/auth_service.hpp"
#include "auth/tickets.hpp"
#include "db/sqlite_repository.hpp"
#include "game/trade.hpp"
#include "net/enet_transport.hpp"
#include "net/packet_crypto.hpp"
#include "net/protocol.gen.hpp"
#include "server_support.hpp"
#include "zone_support.hpp"

using namespace ef;
using namespace ef::game;
using namespace zt;

namespace {
const AbilityDef* first_spell(const char* cls, bool (*pick)(const AbilityDef&)) {
  for (const AbilityDef* a : content().spells_for(cls))
    if (pick(*a)) return a;
  return nullptr;
}
}  // namespace

// C3: a zone loaded while the server runs used to start its clock at 0, so whatever was restored into it
// before its first tick (a waiting corpse, saved buffs, recast timers) expired on that first tick.
TEST_CASE("a zone loaded late keeps the deadlines of what is restored into it", "[audit][zone]") {
  Zone zone(test_zone(), content(), kDt, 101);
  RecordingSink sink;
  std::uint32_t t = 20 * 3600 * 5;  // the server has been up five hours
  zone.set_tick(t);
  CorpseInit corpse;
  corpse.db_id = 9;
  corpse.owner_char_id = 77;
  corpse.owner_name = "Fallen";
  corpse.seconds_left = 600.0f;
  zone.add_corpse(corpse);
  ZonePlayerInit init = with_spells(as_class(at(0, 0, "Restored", 60), "cleric"));
  const AbilityDef* buff = first_spell("cleric", [](const AbilityDef& a) { return a.beneficial() && a.type == "buff"; });
  const auto longest = std::max_element(content().spells.begin(), content().spells.end(),
                                        [](const AbilityDef& a, const AbilityDef& b) { return a.cooldown < b.cooldown; });
  const AbilityDef* timed = longest != content().spells.end() && longest->cooldown >= 60.0f ? &*longest : nullptr;
  REQUIRE(buff);
  REQUIRE(timed);
  init.buffs.push_back({buff->id, 60, "Restored", 300.0f, 0.0f});
  init.timers.push_back({timed->id, 50.0f});
  const EntityId p = zone.add_player(init);
  zone.tick(++t, sink);
  zone.tick(++t, sink);
  CHECK(zone.corpse_count() == 1);  // still waiting for its owner
  const PlayerEntity* pp = zone.find(p);
  REQUIRE(pp);
  const auto buffs = zone.saved_buffs(*pp);
  REQUIRE(buffs.size() == 1);
  CHECK(buffs[0].seconds_left > 290.0f);
  const auto timers = zone.saved_timers(*pp);
  REQUIRE(timers.size() == 1);
  CHECK(timers[0].seconds_left > 45.0f);  // not ready at once
}

// Phase 73: the select screen shows what a character wears, and a helmet they hide stays hidden there, in the
// world and after coming back.
TEST_CASE("a hidden helmet stays hidden over a relog, and the character list shows the gear", "[audit][server][items]") {
  using namespace wire;
  Harness h;
  Client a(h);
  const auto e = a.login_and_enter("vain_one", "Vain").entity_id;
  Zone* z = h.server->zone("proving_flats");
  auto& equip = z->find(e)->inv.equip;
  equip[static_cast<std::size_t>(EquipSlot::Head)] = {"cloth_t1_head", 1, 0};
  equip[static_cast<std::size_t>(EquipSlot::Legs)] = {"cloth_t1_legs", 1, 0};
  a.send(proto::HelmetShow{false});
  h.tick();
  CHECK(z->find(e)->hide_helmet);
  REQUIRE(h.last<proto::CharacterSheet>(a.peer));
  CHECK(h.last<proto::CharacterSheet>(a.peer)->helmet_hidden);
  a.send(proto::Logout{});
  h.tick(3);
  auto list = h.last<proto::CharList>(a.peer);
  REQUIRE(list);
  REQUIRE(list->characters.size() == 1);
  CHECK(list->characters[0].head.empty());
  CHECK(list->characters[0].legs == "cloth_t1_legs");
  a.send(proto::EnterWorld{list->characters[0].id});
  h.tick(2);
  const auto back = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(back);
  REQUIRE(back->ok);
  CHECK(z->find(back->entity_id)->hide_helmet);
  a.send(proto::HelmetShow{true});
  h.tick();
  a.send(proto::Logout{});
  h.tick(3);
  list = h.last<proto::CharList>(a.peer);
  REQUIRE(list);
  CHECK(list->characters[0].head == "cloth_t1_head");
}

// H1: ENet applied the 4 KiB client limit to the server's own packets too, and a refused reliable packet
// closes the connection. A full spellbook is well over 4 KiB for several classes, so those characters could
// no longer enter the world.
TEST_CASE("every class's full spellbook fits in what the server may send", "[audit][net]") {
  const net::EnetConfig ncfg;
  std::size_t largest = 0;
  std::string largest_class;
  for (const auto& cls : content().classes) {
    Zone zone(test_zone(), content(), kDt, 103);
    RecordingSink sink;
    const EntityId p = zone.add_player(with_spells(as_class(at(0, 0, "Scholar", 60), cls.id.c_str())));
    zone.send_initial_state(p, sink);
    const auto book = sink.last<proto::SpellBook>(p);
    if (!book) continue;  // no spells (a warrior)
    const std::size_t size = proto::encode_packet(*book).size() + net::kSealOverhead;
    if (size > largest) {
      largest = size;
      largest_class = cls.id;
    }
    CHECK(size <= ncfg.max_send_size);
  }
  INFO("largest spellbook: " << largest_class << ", " << largest << " bytes");
  CHECK(largest > ncfg.max_packet_size);  // the old shared limit really was too small
}

// C2: deleting a character dropped its listings from the database (ON DELETE CASCADE) but not from the
// board, so buying one or letting it expire wrote a listing whose seller was gone. That write failed on
// the foreign key and was retried with every later save, so nothing on the server was saved any more.
TEST_CASE("deleting a character takes its listings off the board, and saves keep working", "[audit][server][auction]") {
  using namespace wire;
  Harness h;
  Client s(h);
  Client b(h);
  const auto es = s.login_and_enter("del_seller", "Vanisher").entity_id;
  const auto eb = b.login_and_enter("del_buyer", "Stayer").entity_id;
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
  REQUIRE(z->give(es, "plate_t2_chest", 1, *h.server));
  h.tick(25);
  s.send(proto::AuctionOpen{auctioneer});
  std::uint16_t slot = 0xFFFF;
  const auto inv = h.last<proto::Inventory>(s.peer);
  REQUIRE(inv);
  for (const auto& it : inv->items)
    if (it.item_id == "plate_t2_chest") slot = it.slot;
  s.send(proto::AuctionPost{auctioneer, slot, "plate_t2_chest", 1000});
  h.tick();
  REQUIRE(h.server->auctions().size() == 1);
  // The seller logs out and deletes the character.
  s.send(proto::Logout{});
  h.tick();
  const auto list = h.last<proto::CharList>(s.peer);
  REQUIRE(list);
  REQUIRE(list->characters.size() == 1);
  s.send(proto::CharDelete{list->characters[0].id});
  h.tick();
  REQUIRE(h.last<proto::CharDeleteResult>(s.peer)->ok);
  CHECK(h.server->auctions().size() == 0);  // off the board with the character
  // Saves still go through: the buyer's coin survives a relog.
  z->find(eb)->coin = 4321;
  b.send(proto::Logout{});
  h.tick(3);
  const auto blist = h.last<proto::CharList>(b.peer);
  REQUIRE(blist);
  b.send(proto::EnterWorld{blist->characters.at(0).id});
  h.tick();
  const auto back = h.last<proto::EnterWorldResult>(b.peer);
  REQUIRE(back);
  REQUIRE(back->ok);
  CHECK(h.server->zone("proving_flats")->find(back->entity_id)->coin == 4321);
}

// C4: a corpse write that came while earlier saves were failing was dropped ("a corpse write was
// skipped"), and the stripped character was stored later anyway: the gear on the corpse was lost. The
// corpse now goes in the same transaction as the character and is kept and retried with it.
TEST_CASE("logging out dead, bound in another zone: no zone change is sent, and the bind is saved", "[audit][server]") {
  // Phase 20 (audit, low): the move to the bind used to send an EnterWorldResult and save twice.
  using namespace wire;
  Harness h(200, false, "proving_flats");
  Client a(h);
  auto ew = a.login_and_enter("camper", "Camper");
  Zone* z = h.server->zone(ew.zone_id);
  REQUIRE(z);
  // Bound at Emberhold's soulbinder.
  const std::string bind = "emberhold";
  REQUIRE(bind != ew.zone_id);
  z->find(ew.entity_id)->bind_zone = bind;
  z->find(ew.entity_id)->bind_pos = {0.0f, 0.0f, 0.0f};
  h.tick();
  z->find(ew.entity_id)->hp = 1;
  z->spawn_mob(*h.content.find_mob("grimjaw"), {ew.x + 2.0f, 0.0f, ew.z + 1.0f});
  for (int i = 0; i < 20 * 60 && !h.last<proto::PlayerDied>(a.peer); ++i) h.tick();
  REQUIRE(h.last<proto::PlayerDied>(a.peer));
  const std::size_t enters = h.received<proto::EnterWorldResult>(a.peer).size();
  a.send(proto::Logout{});
  h.tick(3);
  REQUIRE(h.last<proto::LogoutResult>(a.peer));
  CHECK(h.last<proto::LogoutResult>(a.peer)->ok);
  CHECK(h.received<proto::EnterWorldResult>(a.peer).size() == enters);
  a.send(proto::CharListRequest{});
  h.tick(3);
  const auto list = h.last<proto::CharList>(a.peer);
  REQUIRE(list);
  REQUIRE(list->characters.size() == 1);
  CHECK(list->characters[0].zone == bind);
}

TEST_CASE("a death while saves are failing keeps the corpse for the retry", "[audit][server][corpse]") {
  using namespace wire;
  Harness h(200, true);  // a database whose saves can be made to fail
  Client a(h);
  auto ew = a.login_and_enter("unlucky", "Unlucky");
  Zone* z = h.server->zone(ew.zone_id);
  REQUIRE(z);
  REQUIRE(z->give(ew.entity_id, "plate_t2_chest", 1, *h.server));
  h.tick();
  h.flaky->fail = 1000;  // every save fails from here
  z->find(ew.entity_id)->hp = 1;
  z->spawn_mob(*h.content.find_mob("grimjaw"), {ew.x + 2.0f, 0.0f, ew.z + 1.0f});
  for (int i = 0; i < 20 * 60 && !h.last<proto::PlayerDied>(a.peer); ++i) h.tick();
  const auto died = h.last<proto::PlayerDied>(a.peer);
  REQUIRE(died);
  h.flaky->fail = 0;  // the database recovers: the next save takes everything that waited
  a.send(proto::Logout{});
  h.tick(3);
  // A fresh server on the same database: the corpse is there, with the gear.
  h.server = std::make_unique<GameServer>(h.cfg, h.content, h.transport, h.db, h.tickets, 7779, "test-cert");
  h.tick();
  Zone* z2 = h.server->zone(ew.zone_id);
  REQUIRE(z2);
  REQUIRE(z2->corpse_count() == 1);
  bool has_chest = false;
  z2->for_each_corpse([&](const CorpseEntity& c) {
    for (const auto& it : c.items) has_chest = has_chest || it.stack.item_id == "plate_t2_chest";
  });
  CHECK(has_chest);
}

// H4: a ticket carries the account as it was when issued, so a ban or mute placed in the up to 30 s
// before it was redeemed did not count.
TEST_CASE("a ban or mute reaches a login ticket that is still waiting", "[audit][auth]") {
  auth::TicketStore tickets;
  db::AccountRecord acct;
  acct.id = 42;
  acct.username = "waiting";
  const auto now = auth::TicketStore::Clock::now();
  const auto a = tickets.issue(acct, "nonce-a", now);
  const auto b = tickets.issue(acct, "nonce-b", now);
  db::AccountRecord other = acct;
  other.id = 43;
  const auto c = tickets.issue(other, "nonce-c", now);
  tickets.restrict_account(42, auth::TicketStore::BanState{999, "griefing"}, std::nullopt);
  tickets.restrict_account(42, std::nullopt, 555);  // a mute too: both stay
  const auto ra = tickets.redeem(a.ticket, "nonce-a", now);
  REQUIRE(ra);
  CHECK(ra->account.banned_until == 999);
  CHECK(ra->account.ban_reason == "griefing");
  const auto rb = tickets.redeem(b.ticket, "nonce-b", now);
  REQUIRE(rb);
  CHECK(rb->account.muted_until == 555);
  const auto rc = tickets.redeem(c.ticket, "nonce-c", now);
  REQUIRE(rc);
  CHECK(rc->account.banned_until == 0);  // another account is untouched
}

// H6: shutdown retried failed group and raid writes but not character saves, and still logged "all
// characters saved". A fighter kicked by the shutdown must not linger either (Phase 18's linger on kick).
TEST_CASE("shutdown retries failed character saves and lets nobody linger", "[audit][server]") {
  using namespace wire;
  Harness h(200, true);
  Client a(h);
  const auto ew = a.login_and_enter("closing", "Closer");
  Zone* z = h.server->zone(ew.zone_id);
  REQUIRE(z);
  z->find(ew.entity_id)->coin = 777;
  h.flaky->fail = 3;  // the shutdown's own save fails three times (one full try), then the database recovers
  CHECK(h.server->shutdown("bye"));
  CHECK(h.server->lingering_count() == 0);
  CHECK(h.server->players_in_world() == 0);
  h.server = std::make_unique<GameServer>(h.cfg, h.content, h.transport, h.db, h.tickets, 7779, "test-cert");
  h.tick();
  Client b(h);
  b.login("closing", "password123", false);
  const auto list = h.last<proto::CharList>(b.peer);
  REQUIRE(list);
  REQUIRE(list->characters.size() == 1);
  b.send(proto::EnterWorld{list->characters[0].id});
  h.tick();
  const auto back = h.last<proto::EnterWorldResult>(b.peer);
  REQUIRE(back);
  REQUIRE(back->ok);
  CHECK(h.server->zone(back->zone_id)->find(back->entity_id)->coin == 777);
}

// H7: when a guild's leader was deleted while the member about to be promoted was leaving, the promotion
// (an insert-or-update) put them back into a guild that was already gone from memory.
TEST_CASE("promoting a new guild leader never re-adds someone who has left", "[audit][db][guild]") {
  db::SqliteRepository repo(":memory:");
  std::int64_t acct = 0;
  REQUIRE(repo.create_account("guildhall", "hash", acct) == db::DbStatus::Ok);
  const auto make = [&](const char* name) {
    db::CharacterRecord r;
    r.account_id = acct;
    r.name = name;
    r.race = "highlander";
    r.class_id = "warrior";
    r.city = "emberhold";
    r.zone = "proving_flats";
    REQUIRE(repo.create_character(r, 4) == db::DbStatus::Ok);
    return r.id;
  };
  const std::int64_t leader = make("Leader");
  const std::int64_t member = make("Member");
  std::int64_t gid = 0;
  REQUIRE(repo.create_guild("The Short Lived", leader, gid) == db::DbStatus::Ok);
  REQUIRE(repo.set_guild_member(gid, member, 3) == db::DbStatus::Ok);
  REQUIRE(repo.remove_guild_member(member) == db::DbStatus::Ok);  // the member's /guildleave lands first
  CHECK(repo.set_guild_ranks(gid, {{member, 0}}) == db::DbStatus::NotFound);  // then the promotion
  const auto guilds = repo.load_guilds();
  REQUIRE(guilds);
  for (const auto& g : *guilds)
    for (const auto& m : g.members) CHECK(m.char_id != member);
}

// H16: faction refusal was checked only when the vendor or trainer window opened; a client that sent the
// buy, sell or train request straight away was served anyway.
TEST_CASE("a refused customer cannot buy, sell or train by sending the request directly", "[audit][factions][zone]") {
  const ZoneDef* hub = content().find_zone("thornwood");
  REQUIRE(hub);
  Zone zone(*hub, content(), kDt, 107);
  RecordingSink sink;
  std::uint32_t t = 0;
  const NpcEntity* vendor = nullptr;
  zone.for_each_npc([&](const NpcEntity& n) {
    if (n.def->role == "vendor" && !n.def->stock.empty() && !vendor) vendor = &n;
  });
  REQUIRE(vendor);
  const EntityId vid = vendor->id;
  const std::string ware = vendor->def->stock.front().item;
  auto init = as_class(at(vendor->pos.x + 2, vendor->pos.z, "Outcast", 20), "warrior");
  init.race = "morrok";
  init.factions = {{"thornwood_wardens", -300}};  // dubious: refused service
  const EntityId p = zone.add_player(init);
  zone.find(p)->coin = 100000;
  zone.find(p)->inv.general[0] = {"plate_t2_chest", 1, 0};
  zone.tick(++t, sink);
  const auto coin = zone.find(p)->coin;
  zone.vendor_buy(p, vid, ware, 1, false, sink);
  CHECK(zone.find(p)->coin == coin);
  zone.vendor_sell(p, vid, general_code(0), 1, sink);
  CHECK(zone.find(p)->inv.general[0].item_id == "plate_t2_chest");
  CHECK(zone.find(p)->coin == coin);
  CHECK(sink.chat_count(p, "I will not deal with the likes of you.") == 2);
}

// H16: a negative max_level crashed the loader (a huge table) instead of being reported.
TEST_CASE("a broken max_level is reported, not a crash", "[audit][content]") {
  Content c = content();
  c.rules.max_level = -5;
  std::vector<std::string> errors;
  CHECK_NOTHROW(errors = validate_content(c));
  CHECK_FALSE(errors.empty());
}

// H14: looting one's own corpse skipped the LORE check, so a second copy picked up while the first lay
// on the corpse made two.
TEST_CASE("a lore item on one's own corpse is refused while another copy is carried", "[audit][items][loot]") {
  Zone zone(test_zone(), content(), kDt, 109);
  RecordingSink sink;
  std::uint32_t t = 0;
  const ZonePlayerInit init = at(0, 0, "Twice", 20);
  const EntityId p = zone.add_player(init);
  zone.find(p)->inv.general[0] = {"rattlebone_blade", 1, 0};
  CorpseInit ci;
  ci.db_id = 5;
  ci.owner_char_id = init.char_id;
  ci.owner_name = "Twice";
  ci.pos = {1, 0, 0};
  ci.items.push_back({{"rattlebone_blade", 1, 0}, equip_code(EquipSlot::Primary), 0, 0, false});
  const EntityId corpse = zone.add_corpse(ci);
  zone.tick(++t, sink);
  zone.loot_open(p, corpse, sink);
  zone.loot_take(p, corpse, 0, sink);
  CHECK(sink.chat_count(p, "is lore: you already have one.") == 1);
  int blades = 0;
  for (const auto& s : zone.find(p)->inv.general) blades += s.item_id == "rattlebone_blade" ? s.count : 0;
  const auto* worn = zone.find(p)->inv.at(equip_code(EquipSlot::Primary));
  if (worn && worn->item_id == "rattlebone_blade") ++blades;
  CHECK(blades == 1);
}

// H15: a bag offered empty and filled before the trade completed (a quest reward or a summoned item
// landing in it) went to the partner while its contents stayed behind under an empty pack slot.
TEST_CASE("a bag that was filled after it was offered stops the trade", "[audit][items][trade]") {
  const Content& c = content();
  Inventory a;
  Inventory b;
  a.general[0] = {"cloth_pouch", 1, 0};
  TradeSide offer_a;
  offer_a.slots[0] = general_code(0);
  offer_a.offered[0] = a.general[0];
  offer_a.accepted = true;
  TradeSide offer_b;
  offer_b.accepted = true;
  a.general_bags[0][0] = {"rough_arrows", 5, 0};  // landed in the bag after the offer
  std::uint64_t coin_a = 0;
  std::uint64_t coin_b = 0;
  std::string why;
  CHECK_FALSE(execute_trade(a, coin_a, offer_a, b, coin_b, offer_b, c, why));
  CHECK(why == "The trade changed; please check it again.");
  CHECK(a.general[0].item_id == "cloth_pouch");
  CHECK(a.general_bags[0][0].item_id == "rough_arrows");
  a.general_bags[0][0] = {};  // emptied again: it goes through
  CHECK(execute_trade(a, coin_a, offer_a, b, coin_b, offer_b, c, why));
}

// H13: proximity aggro and melee ignored walls (melee reach is longer than a dungeon wall is thick).
TEST_CASE("a monster does not notice or hit a player through a wall", "[audit][ai][zone]") {
  ZoneDef zd = test_zone();
  zd.obstacles.push_back({5, 0, 1.5f});  // a pillar between them
  Zone zone(zd, content(), kDt, 111);
  RecordingSink sink;
  std::uint32_t t = 0;
  MobDef watcher = mob("road_brigand");
  watcher.level = 20;
  watcher.aggro_radius = 20.0f;
  watcher.run_speed = 0.0f;  // it stays put
  watcher.wander_radius = 0.0f;
  const EntityId m = zone.spawn_mob(watcher, {10, 0, 0});
  const EntityId p = zone.add_player(at(0, 0, "Hidden", 20));
  for (int i = 0; i < 20 * 3; ++i) zone.tick(++t, sink);
  CHECK(zone.find_mob(m)->state != AiState::Chase);
  CHECK(zone.find_mob(m)->state != AiState::Aggro);
  // Round the pillar, in plain sight: it notices.
  zone.find(p)->pos = {10, 0, 8};
  for (int i = 0; i < 20 * 3; ++i) zone.tick(++t, sink);
  const AiState s = zone.find_mob(m)->state;
  CHECK((s == AiState::Chase || s == AiState::Aggro));
}

// H3: Argon2id ran on the database worker that every game save goes through, and a registration that
// timed out ("The server is busy") still created the account later. Hashing now runs on the caller's
// thread, and a timed-out job does nothing when it finally runs.
TEST_CASE("a registration that timed out does not create the account later", "[audit][auth]") {
  REQUIRE(auth::init_crypto());
  db::DbWorker db{std::make_unique<db::SqliteRepository>(":memory:"), db::DbWorker::Mode::Threaded};
  auth::TicketStore tickets;
  auth::AuthService svc{db, tickets, auth::PasswordParams::minimum()};
  // A busy worker: it holds until the registration below has given up, whatever the timing.
  std::promise<void> release;
  auto released = release.get_future().share();
  db.post([released](db::Repository&, db::DbWorker&) { released.wait(); });
  const auto out = svc.authenticate({"latecomer", "password123", true, "nonce", "127.0.0.1"}, std::chrono::milliseconds(50));
  CHECK_FALSE(out.ok);
  CHECK(out.message == "The server is busy. Please try again.");
  release.set_value();  // now the queued registration runs (and must do nothing)
  bool exists = true;
  std::promise<void> checked;
  db.post([&](db::Repository& repo, db::DbWorker&) {
    exists = repo.find_account("latecomer").has_value();
    checked.set_value();
  });
  checked.get_future().wait();
  CHECK_FALSE(exists);
  // And a later attempt registers normally.
  CHECK(svc.authenticate({"latecomer", "password123", true, "nonce", "127.0.0.1"}, std::chrono::seconds(5)).ok);
  db.stop_and_flush();
}

// H4 (review): a login that read the account just before a ban was stored issues its ticket after the
// change reached the waiting tickets; the change applies to that ticket too.
TEST_CASE("a ban stored during a login reaches the ticket it issues", "[audit][auth]") {
  auth::TicketStore tickets;
  db::AccountRecord read_before;  // read before the ban landed
  read_before.id = 77;
  read_before.username = "midway";
  tickets.restrict_account(77, auth::TicketStore::BanState{1234, "caught"}, std::nullopt);
  const auto now = auth::TicketStore::Clock::now();
  const auto t = tickets.issue(read_before, "nonce", now);
  const auto got = tickets.redeem(t.ticket, "nonce", now);
  REQUIRE(got);
  CHECK(got->account.banned_until == 1234);
  CHECK(got->account.ban_reason == "caught");
}

// H3 (review): with hashing on the login threads, every worker could run a 64 MiB Argon2id at once. The
// hashes computed at the same time are capped server-wide; a login that cannot get a slot within its
// timeout is told the server is busy instead of piling on.
TEST_CASE("password hashing is capped server-wide", "[audit][auth]") {
  REQUIRE(auth::init_crypto());
  db::DbWorker db{std::make_unique<db::SqliteRepository>(":memory:"), db::DbWorker::Mode::Threaded};
  auth::TicketStore tickets;
  const auth::PasswordParams slow{4, 64u * 1024u * 1024u};  // a few hundred milliseconds per hash
  auth::AuthService svc{db, tickets, slow, 1};               // one hash at a time
  std::atomic<bool> started = false;
  auth::LoginOutcome first;
  std::thread a([&] {
    started = true;
    first = svc.authenticate({"firstcomer", "password123", true, "n1", "127.0.0.1"}, std::chrono::seconds(10));
  });
  while (!started) std::this_thread::yield();
  std::this_thread::sleep_for(std::chrono::milliseconds(30));  // the first one holds the only slot
  const auto second = svc.authenticate({"secondcomer", "password123", true, "n2", "127.0.0.1"}, std::chrono::milliseconds(20));
  a.join();
  CHECK(first.ok);
  CHECK_FALSE(second.ok);
  CHECK(second.message == "The server is busy. Please try again.");
  CHECK(svc.authenticate({"secondcomer", "password123", true, "n2", "127.0.0.1"}, std::chrono::seconds(10)).ok);  // free again
  db.stop_and_flush();
}

// C2 (review): the characters a session may delete are the ones it has been shown. A list read that
// failed part way must not drop one (here: the list after a creation comes back empty).
TEST_CASE("a character stays deletable when a list read comes back short", "[audit][server]") {
  using namespace wire;
  Harness h(200, true);
  Client a(h);
  a.login("shortlist", "password123", true);
  h.flaky->empty_lists = 1;  // the list sent after the creation is short
  a.send(proto::CharCreate{"Fleeting", "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  const auto made = h.last<proto::CharCreateResult>(a.peer);
  REQUIRE(made);
  REQUIRE(made->ok);
  a.send(proto::CharDelete{made->character.id});
  h.tick();
  const auto del = h.last<proto::CharDeleteResult>(a.peer);
  REQUIRE(del);
  CHECK(del->ok);
}

// H4 (review): the recent-restriction table keeps one entry per account (the latest state, not every
// change) and stays bounded however many accounts are moderated in a minute.
TEST_CASE("the recent-restriction table stays bounded", "[audit][auth]") {
  auth::TicketStore tickets;
  for (std::int64_t id = 1; id <= 6000; ++id) tickets.restrict_account(id, auth::TicketStore::BanState{id, "spam"}, std::nullopt);
  for (int i = 0; i < 50; ++i) tickets.restrict_account(6000, std::nullopt, i);  // repeats overwrite
  db::AccountRecord last;
  last.id = 6000;
  const auto now = auth::TicketStore::Clock::now();
  const auto t = tickets.issue(last, "n", now);
  const auto got = tickets.redeem(t.ticket, "n", now);
  REQUIRE(got);
  CHECK(got->account.banned_until == 6000);  // the newest are kept
  CHECK(got->account.muted_until == 49);
}

// H4 (review): the login re-reads the account when its ticket is redeemed, so a ban stored after the
// TLS login read the account counts even when nothing updated the waiting ticket.
TEST_CASE("redeeming a ticket re-reads the account's restrictions", "[audit][server][auth]") {
  using namespace wire;
  Harness h;
  Client a(h);
  a.hello();
  const auto out = a.tls_login("stale", "password123", true);
  REQUIRE(out.ok);
  // A ban lands in the database directly (as if stored between the TLS read and the ticket), with no
  // update to the waiting ticket.
  h.db.post([](db::Repository& repo, db::DbWorker&) {
    const auto acct = repo.find_account("stale");
    REQUIRE(acct);
    REQUIRE(repo.set_account_ban(acct->id, std::int64_t{4102444800}, "caught late") == db::DbStatus::Ok);
  });
  a.send(proto::TicketLogin{out.ticket});
  h.tick();
  const auto res = h.last<proto::AuthResult>(a.peer);
  REQUIRE(res);
  CHECK_FALSE(res->ok);
  CHECK(res->message.find("caught late") != std::string::npos);
}

// Phase 19 (audit H3, rest): a TLS login must name a live game connection of this server that is still
// waiting to log in; anything else is refused before any password work.
TEST_CASE("a TLS login for no live connection is refused before hashing", "[audit][server][auth]") {
  using namespace wire;
  Harness h;
  CHECK(h.auth->authenticate({"ghost", "password123", true, "made-up-nonce", "127.0.0.1"}, std::chrono::seconds(5)).message ==
        "Your game connection was lost. Please reconnect.");
  Client a(h);
  a.hello();
  const auto first = a.tls_login("living", "password123", true);  // its nonce is live
  REQUIRE(first.ok);
  a.send(proto::TicketLogin{first.ticket});
  h.tick();
  REQUIRE(h.last<proto::AuthResult>(a.peer)->ok);
  // Logged in: the connection's nonce is no longer open for another TLS login.
  CHECK_FALSE(a.tls_login("living", "password123", false).ok);
}

// Phase 19 (audit H3, rest): failed logins on one account lock it for a while.
TEST_CASE("repeated failed logins lock the account for a minute", "[audit][auth]") {
  REQUIRE(auth::init_crypto());
  db::DbWorker db{std::make_unique<db::SqliteRepository>(":memory:"), db::DbWorker::Mode::Inline};
  auth::TicketStore tickets;
  auth::AuthService svc{db, tickets, auth::PasswordParams::minimum()};
  REQUIRE(svc.authenticate({"guarded", "password123", true, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);
  for (int i = 0; i < 5; ++i)
    CHECK(svc.authenticate({"guarded", "wrongpass99", false, "n", "127.0.0.1"}, std::chrono::seconds(5)).message == "Invalid username or password.");
  const auto locked = svc.authenticate({"guarded", "password123", false, "n", "127.0.0.1"}, std::chrono::seconds(5));  // even the right one
  CHECK_FALSE(locked.ok);
  CHECK(locked.message.find("Too many failed logins") != std::string::npos);
  CHECK(svc.authenticate({"otheracct", "password123", true, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);  // others are untouched
  // The lock is for the address the failures came from: the owner elsewhere still gets in.
  CHECK(svc.authenticate({"guarded", "password123", false, "n", "10.0.0.2"}, std::chrono::seconds(5)).ok);
}

// Phase 19 (PR #13 review): only a login that goes through (a ticket issued) wipes the failure count; the
// wipe sits behind the same cancel and deadline check as the ticket.
TEST_CASE("a login that goes through starts the failure count afresh", "[audit][auth]") {
  REQUIRE(auth::init_crypto());
  db::DbWorker db{std::make_unique<db::SqliteRepository>(":memory:"), db::DbWorker::Mode::Inline};
  auth::TicketStore tickets;
  auth::AuthService svc{db, tickets, auth::PasswordParams::minimum()};
  REQUIRE(svc.authenticate({"fumbler", "password123", true, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);
  const auto wrong = [&] {
    for (int i = 0; i < 4; ++i) svc.authenticate({"fumbler", "wrongpass99", false, "n", "127.0.0.1"}, std::chrono::seconds(5));
  };
  wrong();
  REQUIRE(svc.authenticate({"fumbler", "password123", false, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);
  wrong();  // four more: eight in all, but only four since the login
  CHECK(svc.authenticate({"fumbler", "password123", false, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);
}

// Phase 19 (PR #12 follow-up): a character-list read that fails is never sent half-empty; the list is
// read again a moment later.
TEST_CASE("a failed character-list read is retried, not sent short", "[audit][server]") {
  using namespace wire;
  Harness h(200, true);
  Client a(h);
  a.login("retried", "password123", true);
  a.send(proto::CharCreate{"Kept", "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  REQUIRE(h.last<proto::CharCreateResult>(a.peer)->ok);
  const auto lists_before = h.received<proto::CharList>(a.peer).size();
  h.flaky->failed_lists = 1;
  a.send(proto::CharListRequest{});
  h.tick();
  CHECK(h.received<proto::CharList>(a.peer).size() == lists_before);  // nothing sent for the failed read
  h.tick(static_cast<int>(h.cfg.tick_rate) + 1);
  const auto lists = h.received<proto::CharList>(a.peer);
  REQUIRE(lists.size() == lists_before + 1);
  CHECK(lists.back().characters.size() == 1);  // the retry found the character
}

// Phase 19 (PR #13 review): an account read that fails says the server is busy and never counts as a
// failed login (no lock for the owner from the server's own trouble).
TEST_CASE("a failed account read is busy, not a failed login", "[audit][auth]") {
  REQUIRE(auth::init_crypto());
  auto repo = std::make_unique<wire::FlakyRepository>();
  wire::FlakyRepository* flaky = repo.get();
  db::DbWorker db{std::move(repo), db::DbWorker::Mode::Inline};
  auth::TicketStore tickets;
  auth::AuthService svc{db, tickets, auth::PasswordParams::minimum()};
  REQUIRE(svc.authenticate({"steady", "password123", true, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);
  flaky->failed_account_reads = 6;
  for (int i = 0; i < 6; ++i)
    CHECK(svc.authenticate({"steady", "password123", false, "n", "127.0.0.1"}, std::chrono::seconds(5)).message ==
          "The server is busy. Please try again.");
  CHECK(svc.authenticate({"steady", "password123", false, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);  // not locked
}

// Phase 19 (PR #13 review): a login whose connection is gone, or whose time ran out, starts nothing more:
// no account is created and no ticket is issued (and nothing counts as a failed login).
TEST_CASE("a login with nobody waiting or no time left starts nothing", "[audit][auth]") {
  REQUIRE(auth::init_crypto());
  db::DbWorker db{std::make_unique<db::SqliteRepository>(":memory:"), db::DbWorker::Mode::Inline};
  auth::TicketStore tickets;
  auth::AuthService svc{db, tickets, auth::PasswordParams::minimum()};
  const auto gone = std::make_shared<auth::LoginCancel>();
  gone->cancel();
  const std::string busy = "The server is busy. Please try again.";

  auto out = svc.authenticate({"latecomer", "password123", true, "n", "127.0.0.1"}, std::chrono::seconds(5), gone);
  CHECK_FALSE(out.ok);
  CHECK(out.ticket.empty());
  CHECK(out.message == busy);
  out = svc.authenticate({"latecomer", "password123", true, "n", "127.0.0.1"}, std::chrono::milliseconds(0));
  CHECK_FALSE(out.ok);
  CHECK(out.ticket.empty());
  CHECK(out.message == busy);
  REQUIRE(svc.authenticate({"latecomer", "password123", true, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);  // never made

  for (int i = 0; i < 6; ++i) {
    out = svc.authenticate({"latecomer", "password123", false, "n", "127.0.0.1"}, std::chrono::seconds(5), gone);
    CHECK_FALSE(out.ok);
    CHECK(out.ticket.empty());
    CHECK(out.message == busy);
  }
  CHECK(svc.authenticate({"latecomer", "password123", false, "n", "127.0.0.1"}, std::chrono::seconds(5)).ok);  // not locked
}

// Phase 19 (PR #13 review): a close and a side effect race for one atomic: a close first means the effect
// never starts; a close during it lets it finish (and stays).
TEST_CASE("a login's cancel and its side effects take turns", "[audit][auth]") {
  auth::LoginCancel open;
  REQUIRE(open.begin());
  open.cancel();  // lands while the effect runs
  open.end();
  CHECK(open.cancelled());
  CHECK_FALSE(open.begin());
  auth::LoginCancel twice;
  REQUIRE(twice.begin());
  twice.end();
  CHECK(twice.begin());  // effects one after another
  twice.end();
  CHECK_FALSE(twice.cancelled());
}

// Phase 19 (PR #13 review): a ticket whose answer never reached its client (the connection closed or ran
// out of time first) is withdrawn by the login service: it cannot be redeemed, and others are untouched.
TEST_CASE("a withdrawn ticket cannot be redeemed", "[audit][auth]") {
  REQUIRE(auth::init_crypto());
  db::DbWorker db{std::make_unique<db::SqliteRepository>(":memory:"), db::DbWorker::Mode::Inline};
  auth::TicketStore tickets;
  auth::AuthService svc{db, tickets, auth::PasswordParams::minimum()};
  const auto lost = svc.authenticate({"unlucky", "password123", true, "n1", "127.0.0.1"}, std::chrono::seconds(5));
  REQUIRE(lost.ok);
  const auto kept = svc.authenticate({"unlucky", "password123", false, "n2", "127.0.0.1"}, std::chrono::seconds(5));
  REQUIRE(kept.ok);
  REQUIRE(tickets.size() == 2);
  svc.withdraw(lost.ticket);
  svc.withdraw(lost.ticket);  // again: nothing there, nothing happens
  svc.withdraw("not-a-ticket");
  CHECK(tickets.size() == 1);
  const auto now = auth::TicketStore::Clock::now();
  CHECK_FALSE(tickets.redeem(lost.ticket, "n1", now));
  CHECK(tickets.redeem(kept.ticket, "n2", now));
}

// Phase 19 (PR #13 review): a failed corpse load keeps the world closed (a corpse left out would hide its
// owner's gear all run long) and is read again; the world opens once it is in.
TEST_CASE("a failed corpse load keeps the world closed until the retry", "[audit][server]") {
  using namespace wire;
  Harness h(200, true);
  h.tick();  // the first server's load is done
  h.server.reset();
  h.flaky->failed_corpse_loads = 1;
  h.server = std::make_unique<GameServer>(h.cfg, h.content, h.transport, h.db, h.tickets, 7779, "test-cert");
  Client a(h);
  a.login("patient");
  a.send(proto::CharCreate{"Waiter", "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  const auto created = h.last<proto::CharCreateResult>(a.peer);
  REQUIRE(created);
  REQUIRE(created->ok);
  a.send(proto::EnterWorld{created->character.id});
  h.tick();
  auto ew = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(ew);
  CHECK_FALSE(ew->ok);
  CHECK(ew->message.find("still being set up") != std::string::npos);
  h.tick(10 * static_cast<int>(h.cfg.tick_rate) + 2);  // the retry
  a.send(proto::EnterWorld{created->character.id});
  h.tick();
  ew = h.last<proto::EnterWorldResult>(a.peer);
  REQUIRE(ew);
  CHECK(ew->ok);
}

// ---------------------------------------------------------------- Phase 68: a second audit (IDs as in docs/PROGRESS.md)

namespace {

// A creature that has nothing special about it, and does not come at anybody by itself.
EntityId plain_foe(Zone& zone, Vec3 where, int level, float hp = 100.0f) {
  MobDef m = mob("road_brigand");
  m.level = level;
  m.aggro_radius = 0.0f;
  m.specials.clear();
  m.hp_mult = hp;
  return zone.spawn_mob(m, where);
}

}  // namespace

// H9: one game connection could ask for password hashing without end.
TEST_CASE("a connection has only so many tries at logging in", "[audit][auth]") {
  auth::TicketStore tickets;
  tickets.track_nonces(true);
  tickets.open_nonce("mine");
  tickets.open_nonce("theirs");
  for (int i = 0; i < auth::TicketStore::kMostTries; ++i) CHECK(tickets.use_nonce("mine"));
  CHECK_FALSE(tickets.use_nonce("mine"));
  CHECK(tickets.use_nonce("theirs"));
  CHECK_FALSE(tickets.use_nonce("nobody's"));
  tickets.close_nonce("mine");
  tickets.open_nonce("mine");  // (a new connection)
  CHECK(tickets.use_nonce("mine"));
  // And logging in does ask it.
  REQUIRE(auth::init_crypto());
  db::DbWorker db{std::make_unique<db::SqliteRepository>(":memory:"), db::DbWorker::Mode::Inline};
  auth::AuthService svc{db, tickets, auth::PasswordParams::minimum()};
  const auto login = [&](const char* nonce, bool fresh) { return svc.authenticate({"insistent", "password123", fresh, nonce, "127.0.0.1"}, std::chrono::seconds(5)); };
  tickets.open_nonce("game");
  for (int i = 0; i < auth::TicketStore::kMostTries; ++i) CHECK(login("game", i == 0).ok);
  CHECK(login("game", false).message.find("Too many tries on this connection") != std::string::npos);
  tickets.open_nonce("another");
  CHECK(login("another", false).ok);
}

// H8: whoever lingered after a kick could not be sent away again, not even by a server that was stopping.
TEST_CASE("a fighter kicked twice is gone, and a server that stops leaves nobody lingering", "[audit][server][reconnect]") {
  using namespace wire;
  Harness h;
  Client a(h);
  const auto ew = a.login_and_enter("fighter", "Lingerer");
  Zone* z = h.server->zone(ew.zone_id);
  REQUIRE(z);
  const EntityId m = plain_foe(*z, {z->find(ew.entity_id)->pos.x + 1.5f, 0.0f, z->find(ew.entity_id)->pos.z}, 1, 5000.0f);
  h.tick(2);
  z->find_mob(m)->threat.add(ew.entity_id, 100.0);
  z->find_mob(m)->state = AiState::Chase;
  for (int i = 0; i < 200 && !z->player_in_combat(ew.entity_id); ++i) h.tick();
  REQUIRE(z->player_in_combat(ew.entity_id));
  Client b(h);
  b.login("fighter", "password123", false);  // (a second login on the account kicks the first)
  h.tick(2);
  REQUIRE(h.server->lingering_count() == 1);
  CHECK(h.server->shutdown("bye"));
  CHECK(h.server->lingering_count() == 0);
  CHECK(h.server->players_in_world() == 0);
}

// H3: hired companions fought on, and won, for a player who was dead.
TEST_CASE("companions break off when their player falls", "[audit][companions][zone]") {
  Zone zone(test_zone(), content(), kDt, 680);
  RecordingSink sink;
  std::uint32_t t = 0;
  auto init = geared(at(0, 0, "Hirer", 20));
  init.companions = companions_to_json({{"hale_brannock", 7200.0f, 0.0f, 1.0f, CompanionMode::Follow}});
  const EntityId me = zone.add_player(init);
  for (int i = 0; i < 25; ++i) zone.tick(++t, sink);
  REQUIRE(zone.find(me)->companions.at(0).entity != 0);
  MobDef killer = mob("road_brigand");
  killer.level = 60;
  killer.damage_mult = 50.0f;
  killer.specials.clear();
  const EntityId m = zone.spawn_mob(killer, {1.5f, 0, 0});
  zone.find_mob(m)->threat.add(me, 1.0e6);
  zone.find_mob(m)->state = AiState::Chase;
  for (int i = 0; i < 20 * 60 && !zone.find(me)->dead; ++i) zone.tick(++t, sink);
  REQUIRE(zone.find(me)->dead);
  CHECK(zone.find(me)->companions.size() == 1);  // still hired
  for (int i = 0; i < 20 * 10; ++i) {
    zone.tick(++t, sink);
    REQUIRE(zone.find(me)->companions.at(0).entity == 0);
  }
  CHECK(sink.chat_count(me, "Your companions break off") == 1);
}

// H5: a creature on its way home, which cannot be hurt, was worn down by the spells still on it.
TEST_CASE("nothing hurts a creature on its way home", "[audit][zone][spells]") {
  Zone zone(test_zone(), content(), kDt, 681);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId me = zone.add_player(geared(at(0, 0, "Chaser", 20)));
  const EntityId m = plain_foe(zone, {30, 0, 0}, 20);
  zone.tick(++t, sink);
  const AbilityDef* dot = &spell("rotting_grip");
  zone.force_effect(m, *dot, 20, sink, me);
  REQUIRE_FALSE(zone.find_mob(m)->buffs.empty());
  MobEntity* mob = zone.find_mob(m);
  const auto bites = [&] {
    int n = 0;
    for (const auto& e : sink.all<proto::CombatEvent>(me)) n += e.target_id == m && e.kind == static_cast<std::uint8_t>(CombatKind::DotTick) ? 1 : 0;
    return n;
  };
  for (int i = 0; i < 20 * 12; ++i) {  // on the field it bites
    zone.find(me)->hp = zone.find(me)->stats.max_hp;
    zone.tick(++t, sink);
  }
  CHECK(bites() > 0);
  zone.force_effect(m, *dot, 20, sink, me);
  mob = zone.find_mob(m);
  zone.find(me)->pos = {30, 0, 30};  // (where they see it all the way)
  mob->state = AiState::Leash;
  const int before = bites();
  int ticks_home = 0;
  for (int i = 0; i < 20 * 12; ++i) {
    zone.find_mob(m)->pos = {30, 0, 40};  // (it never gets there)
    zone.tick(++t, sink);
    ticks_home += zone.find_mob(m)->state == AiState::Leash ? 1 : 0;
  }
  CHECK(ticks_home == 20 * 12);
  CHECK(bites() == before);
}

// M7: one scratch was paid as a part in it, and so was standing about ten levels short of it.
TEST_CASE("a world event pays those who had a part in it", "[audit][events]") {
  const EventRules R;
  CHECK(event_tier(R, 2.0, 100.0, 1) == 0);
  CHECK(event_tier(R, 6.0, 100.0, 1) == 1);
  EventDef e;
  e.min_level = 30;
  e.max_level = 38;
  const ConRules& con = content().rules.con;
  CHECK(event_open_to(e, 34, con));
  CHECK(event_open_to(e, 30 - kEventLevelsShort, con));
  CHECK_FALSE(event_open_to(e, 30 - kEventLevelsShort - 1, con));
  CHECK_FALSE(event_open_to(e, 60, con));
}

// M13: poisoned and at a safe distance, one was out of the fight (to rest, to log out, to travel).
TEST_CASE("a spell that wears one down keeps one in the fight", "[audit][zone][spells]") {
  Zone zone(test_zone(), content(), kDt, 682);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId me = zone.add_player(geared(at(0, 0, "Poisoned", 60)));
  const EntityId m = plain_foe(zone, {200, 0, 0}, 20);
  zone.tick(++t, sink);
  const AbilityDef* dot = &spell("rotting_grip");
  zone.force_effect(me, *dot, 5, sink, m);
  REQUIRE_FALSE(zone.find(me)->buffs.empty());
  bool in = false;
  for (int i = 0; i < 20 * 10; ++i) {
    zone.tick(++t, sink);
    in = in || zone.player_in_combat(me);
  }
  CHECK(in);
}

// H7: a statement that could not even be prepared threw through the database worker.
TEST_CASE("a broken database is a failed call, not an exception", "[audit][db]") {
  const auto path = std::filesystem::temp_directory_path() / "emberfall_audit_broken.db";
  std::filesystem::remove(path);
  {
    db::SqliteRepository repo(path.string());
    sqlite3* raw = nullptr;
    REQUIRE(sqlite3_open(path.string().c_str(), &raw) == SQLITE_OK);
    REQUIRE(sqlite3_exec(raw, "ALTER TABLE accounts RENAME TO gone; ALTER TABLE audit_log RENAME TO gone_too;", nullptr, nullptr, nullptr) == SQLITE_OK);
    sqlite3_close(raw);
    CHECK(repo.set_account_ban(1, 5, "x") == db::DbStatus::Error);
    CHECK(repo.set_account_mute(1, 5) == db::DbStatus::Error);
    CHECK(repo.set_account_admin("x", true) == db::DbStatus::Error);
    CHECK(repo.append_audit({}) == db::DbStatus::Error);
    CHECK_FALSE(repo.recent_audit(5));
  }
  std::filesystem::remove(path);
}
