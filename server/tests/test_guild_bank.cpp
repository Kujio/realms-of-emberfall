// Phase 70: the guild bank: what fits where (pure), and over the wire: ranks, two at once, a full bank, failed saves,
// restarts, and guilds that may not end with something in it.
#include <catch2/catch_test_macros.hpp>

#include <filesystem>

#include <unistd.h>

#include "game/guild_bank.hpp"
#include "server_support.hpp"

using namespace ef;
using namespace ef::game;
using namespace wire;

namespace {

constexpr const char* kItem = "rat_whisker";  // stacks to 20

bool told(const Harness& h, const Client& c, const std::string& needle) {
  for (const auto& m : h.received<proto::ChatMessage>(c.peer))
    if (m.text.find(needle) != std::string::npos) return true;
  return false;
}

struct Member {
  Client c;
  EntityId id = 0;
  std::int64_t char_id = 0;
  explicit Member(Harness& h) : c(h) {}
};

PlayerEntity& body(Harness& h, EntityId id) {
  PlayerEntity* p = h.server->zone("proving_flats")->find(id);
  REQUIRE(p);
  return *p;
}

EntityId banker(Harness& h) {
  EntityId id = 0;
  h.server->zone("proving_flats")->for_each_npc([&](const NpcEntity& n) {
    if (n.def->role == "banker") id = n.id;
  });
  REQUIRE(id != 0);
  return id;
}

// Stands them at the banker with the bank's window open.
void to_bank(Harness& h, Member& m) {
  const EntityId npc = banker(h);
  const Vec3 at = h.server->zone("proving_flats")->find_npc(npc)->pos;
  body(h, m.id).pos = {at.x + 1.5f, at.y, at.z};
  h.tick(25);
  m.c.send(proto::BankOpen{npc});
  REQUIRE(body(h, m.id).banking == npc);
}

int carried(Harness& h, const Member& m, const std::string& item) {
  int n = 0;
  body(h, m.id).inv.for_each([&](SlotCode, const ItemStackState& st) {
    if (st.item_id == item) n += st.count;
  });
  return n;
}

SlotCode slot_of(Harness& h, const Member& m, const std::string& item) {
  SlotCode at = 0xFFFF;
  body(h, m.id).inv.for_each([&](SlotCode code, const ItemStackState& st) {
    if (st.item_id == item && at == 0xFFFF) at = code;
  });
  return at;
}

const GuildBank& bank(Harness& h) {
  const Guild* g = h.server->guilds().by_name("The Iron Vow");
  REQUIRE(g);
  return g->bank;
}

int banked(Harness& h, const std::string& item) {
  int n = 0;
  for (const auto& [slot, it] : bank(h).items)
    if (it.item_id == item) n += it.count;
  return n;
}

// Aldric leads <The Iron Vow>; Brenna, a recruit, is in it; both are at the banker.
void found(Harness& h, Member& a, Member& b) {
  h.tick();
  a.id = a.c.login_and_enter("alice", "Aldric").entity_id;
  b.id = b.c.login_and_enter("bobby", "Brenna").entity_id;
  h.tick(2);
  a.c.cmd("guildcreate The Iron Vow");
  h.tick();
  a.c.cmd("guildinvite Brenna");
  b.c.cmd("guildjoin");
  h.tick(2);
  a.char_id = body(h, a.id).char_id;
  b.char_id = body(h, b.id).char_id;
  REQUIRE(h.server->guilds().of(b.char_id));
  to_bank(h, a);
  to_bank(h, b);
}

void promote(Harness& h, Member& leader, const char* who, int times) {
  for (int i = 0; i < times; ++i) {
    leader.c.cmd(std::string("guildpromote ") + who);
    h.tick(2);
  }
}

}  // namespace

TEST_CASE("guild bank: stacks fill up first, then free slots, all or nothing", "[guild][bank]") {
  GuildBank b;
  REQUIRE(b.put("a", 15, 20, 3));
  REQUIRE(b.put("a", 10, 20, 3));  // 5 onto the first, 5 in the next
  CHECK(b.items == std::map<int, GuildBankStack>{{0, {"a", 20}}, {1, {"a", 5}}});
  REQUIRE(b.put("sword", 1, 1, 3));
  const auto before = b.items;
  CHECK_FALSE(b.put("a", 16, 20, 3));  // only 15 fit
  CHECK(b.items == before);
  CHECK(b.put("a", 15, 20, 3));
  CHECK_FALSE(b.put("sword", 1, 1, 3));
  CHECK_FALSE(b.put("a", 0, 20, 3));
  CHECK_FALSE(b.put("a", -4, 20, 3));
  CHECK_FALSE(b.put("", 1, 20, 9));

  CHECK(b.peek(0, "sword", 1).count == 0);  // something else lies there
  CHECK(b.peek(9, "a", 1).count == 0);
  CHECK(b.peek(0, "a", 0).count == 20);
  CHECK(b.peek(0, "a", 500).count == 20);
  b.take(0, 7);
  CHECK(b.items.at(0).count == 13);
  b.take(0, 13);
  CHECK_FALSE(b.items.contains(0));
  b.take(0, 1);  // nothing there: nothing happens
  REQUIRE(b.put("b", 1, 20, 3));
  CHECK(b.items.at(0).item_id == "b");  // the freed slot is used again
}

TEST_CASE("guild bank: coin neither overflows nor goes below nothing", "[guild][bank]") {
  GuildBank b;
  CHECK_FALSE(b.take_coin(1));
  REQUIRE(b.put_coin(kGuildBankMaxCoin));
  CHECK_FALSE(b.put_coin(1));
  CHECK_FALSE(b.put_coin(~std::uint64_t{0}));
  CHECK(b.take_coin(kGuildBankMaxCoin));
  CHECK(b.coin == 0);
}

TEST_CASE("guild bank: the list joins a run of the same move, keeps the newest, and numbers only go up", "[guild][bank]") {
  GuildBank b;
  b.note(100, "Aldric", GuildBankKind::ItemIn, "a", 5, 3);
  b.note(130, "Aldric", GuildBankKind::ItemIn, "a", 7, 3);
  REQUIRE(b.log.size() == 1);
  CHECK(b.log[0].amount == 12);
  CHECK(b.log[0].seq == 2);  // the joined line is a new one to the database
  b.note(191, "Aldric", GuildBankKind::ItemIn, "a", 1, 3);  // more than a minute after
  CHECK(b.log.size() == 2);
  b.note(191, "Brenna", GuildBankKind::ItemIn, "a", 1, 3);
  b.note(191, "Brenna", GuildBankKind::ItemOut, "a", 1, 3);
  REQUIRE(b.log.size() == 3);
  CHECK(b.log.front().at == 191);
  for (std::size_t i = 1; i < b.log.size(); ++i) CHECK(b.log[i].seq > b.log[i - 1].seq);
}

TEST_CASE("guild bank: a rank's day: what is left, counted for each, and whole again the next day", "[guild][bank]") {
  GuildBank b;
  CHECK(b.left_today(1, 7, 100) == GuildBankLimit{kNoLimit, kNoLimit});  // nobody has set any
  b.took(7, 100, 2, 300);  // counted all the same: a limit set later today knows of it
  b.limits[1] = {3, 1000};
  CHECK(b.left_today(1, 7, 100) == GuildBankLimit{1, 700});
  CHECK(b.left_today(1, 8, 100) == GuildBankLimit{3, 1000});  // another of the rank has their own
  CHECK(b.left_today(0, 7, 100) == GuildBankLimit{});
  b.took(7, 100, 5, 5000);
  CHECK(b.left_today(1, 7, 100) == GuildBankLimit{0, 0});
  b.limits[1] = {kNoLimit, 0};
  CHECK(b.left_today(1, 8, 100) == GuildBankLimit{kNoLimit, 0});
  b.limits[1] = {3, 1000};
  CHECK(b.left_today(1, 7, 101) == GuildBankLimit{3, 1000});
  b.took(8, 101, 1, 0);
  CHECK(b.taken.size() == 1);  // yesterday is forgotten
  b.took(8, 101, 1, ~std::uint64_t{0});
  CHECK(b.taken.at(8).coin == kGuildBankMaxCoin);
  CHECK(guild_bank_day(86399) == 0);
  CHECK(guild_bank_day(86400) == 1);
}

TEST_CASE("guild bank: the leader buys room out of its coin, a size at a time", "[guild][bank][server]") {
  Harness h;
  h.content.social.guild_bank_slots = 1;
  h.content.social.guild_bank_more = {{2, 100}, {4, 300}};
  Member a(h);
  Member b(h);
  found(h, a, b);
  promote(h, a, "Brenna", 2);  // an officer
  body(h, a.id).coin = 1000;
  a.c.send(proto::GuildBankOpen{true});
  auto w = h.last<proto::GuildBankWindow>(a.c.peer);
  REQUIRE(w);
  CHECK(w->slots == 1);
  CHECK(w->next_slots == 2);
  CHECK(w->next_cost == 100);
  CHECK(w->leads);
  a.c.send(proto::GuildBankRoom{2});
  CHECK(told(h, a.c, "does not hold the"));
  CHECK(bank(h).rooms == 0);
  a.c.send(proto::GuildBankCoin{true, 450});
  b.c.send(proto::GuildBankRoom{2});
  CHECK(told(h, b.c, "Only the guild's leader"));
  CHECK(bank(h).coin == 450);
  a.c.send(proto::GuildBankRoom{2});
  a.c.send(proto::GuildBankRoom{2});  // the second click of a double click buys nothing
  CHECK(bank(h).rooms == 1);
  CHECK(bank(h).coin == 350);
  CHECK(told(h, b.c, "now has 2 places"));
  CHECK(bank(h).log.back().kind == GuildBankKind::Room);
  Zone* z = h.server->zone("proving_flats");
  REQUIRE(z->give(a.id, kItem, 20, *h.server));
  a.c.send(proto::GuildBankMove{true, slot_of(h, a, kItem), kItem, 0});
  REQUIRE(z->give(a.id, kItem, 20, *h.server));
  a.c.send(proto::GuildBankMove{true, slot_of(h, a, kItem), kItem, 0});
  CHECK(banked(h, kItem) == 40);  // the second place is there
  a.c.send(proto::GuildBankRoom{4});
  w = h.last<proto::GuildBankWindow>(a.c.peer);
  CHECK(w->slots == 4);
  CHECK(w->next_slots == 0);
  a.c.send(proto::GuildBankRoom{0});
  CHECK(told(h, a.c, "as large as it can be"));
  CHECK(bank(h).coin == 50);
}

TEST_CASE("guild bank: what a rank may take out in a day holds over moves and a new login", "[guild][bank][server]") {
  Harness h;
  Member a(h);
  Member b(h);
  found(h, a, b);
  promote(h, a, "Brenna", 2);
  Zone* z = h.server->zone("proving_flats");
  REQUIRE(z->give(a.id, kItem, 20, *h.server));
  body(h, a.id).coin = 1000;
  body(h, b.id).coin = 0;
  a.c.send(proto::GuildBankMove{true, slot_of(h, a, kItem), kItem, 0});
  a.c.send(proto::GuildBankCoin{true, 1000});

  b.c.send(proto::GuildBankLimit{1, 65535, ~std::uint64_t{0}});  // not theirs to set
  CHECK(told(h, b.c, "Only the guild's leader"));
  a.c.send(proto::GuildBankLimit{0, 1, 1});    // the leader has none
  a.c.send(proto::GuildBankLimit{2, 1, 1});    // members take nothing out as it is
  a.c.send(proto::GuildBankLimit{200, 1, 1});  // no such rank
  a.c.send(proto::GuildBankLimit{1, 1, kGuildBankMaxCoin + 1});
  CHECK(bank(h).limits.empty());
  a.c.send(proto::GuildBankLimit{1, 2, 300});
  REQUIRE(bank(h).limits.size() == 1);

  b.c.send(proto::GuildBankOpen{true});
  auto w = h.last<proto::GuildBankWindow>(b.c.peer);
  REQUIRE(w);
  CHECK_FALSE(w->leads);
  CHECK(w->left_stacks == 2);
  CHECK(w->left_coin == 300);
  CHECK(w->day_left > 0);
  CHECK(w->day_left <= 86400);
  REQUIRE(w->limits.size() == 1);
  CHECK(w->limits[0].name == "Officer");
  CHECK(w->limits[0].stacks == 2);

  b.c.send(proto::GuildBankCoin{false, 301});
  CHECK(told(h, b.c, "more today"));
  b.c.send(proto::GuildBankCoin{false, 200});
  b.c.send(proto::GuildBankCoin{false, 101});
  CHECK(body(h, b.id).coin == 200);
  b.c.send(proto::GuildBankMove{false, 0, kItem, 3});
  b.c.send(proto::GuildBankMove{false, 0, kItem, 3});
  b.c.send(proto::GuildBankMove{false, 0, kItem, 3});  // the third time
  CHECK(told(h, b.c, "all that your rank may take today"));
  CHECK(carried(h, b, kItem) == 6);
  w = h.last<proto::GuildBankWindow>(b.c.peer);
  CHECK(w->left_stacks == 0);
  CHECK(w->left_coin == 100);
  a.c.send(proto::GuildBankMove{false, 0, kItem, 3});  // the leader is not held to it
  a.c.send(proto::GuildBankCoin{false, 700});
  CHECK(body(h, a.id).coin == 700);

  // Coming back does not make the day new, nor does leaving the guild and being asked back.
  b.c.cmd("guildleave");
  h.tick(2);
  a.c.cmd("guildinvite Brenna");
  b.c.cmd("guildjoin");
  h.tick(2);
  promote(h, a, "Brenna", 2);
  b.c.send(proto::GuildBankMove{false, 0, kItem, 1});
  b.c.send(proto::GuildBankCoin{false, 101});
  CHECK(carried(h, b, kItem) == 6);
  CHECK(body(h, b.id).coin == 200);

  a.c.send(proto::GuildBankLimit{1, 65535, ~std::uint64_t{0}});
  CHECK(bank(h).limits.empty());
  b.c.send(proto::GuildBankMove{false, 0, kItem, 1});
  CHECK(carried(h, b, kItem) == 7);
}

TEST_CASE("guild bank over the wire: ranks, items, coin, and those looking see it change", "[guild][bank][server]") {
  Harness h;
  Member a(h);
  Member b(h);
  found(h, a, b);
  Zone* z = h.server->zone("proving_flats");
  REQUIRE(z->give(a.id, kItem, 18, *h.server));
  REQUIRE(z->give(b.id, kItem, 4, *h.server));
  body(h, a.id).coin = 5000;
  a.c.send(proto::GuildBankOpen{true});
  b.c.send(proto::GuildBankOpen{true});
  auto wa = h.last<proto::GuildBankWindow>(a.c.peer);
  auto wb = h.last<proto::GuildBankWindow>(b.c.peer);
  REQUIRE(wa);
  REQUIRE(wb);
  CHECK(wa->guild_id != 0);
  CHECK(wa->slots == 48);
  CHECK(wa->may_withdraw);
  CHECK_FALSE(wb->may_deposit);  // a recruit only looks
  CHECK_FALSE(wb->may_withdraw);

  a.c.send(proto::GuildBankMove{true, slot_of(h, a, kItem), kItem, 10});
  CHECK(banked(h, kItem) == 10);
  CHECK(carried(h, a, kItem) == 8);
  wb = h.last<proto::GuildBankWindow>(b.c.peer);
  REQUIRE(wb->items.size() == 1);  // the recruit was shown it
  CHECK(wb->items[0].count == 10);
  REQUIRE(wb->log.size() == 1);
  CHECK(wb->log[0].who == "Aldric");
  CHECK(wb->log[0].amount == 10);

  // A recruit's moves are refused, both ways.
  b.c.send(proto::GuildBankMove{false, 0, kItem, 0});
  b.c.send(proto::GuildBankMove{true, slot_of(h, b, kItem), kItem, 0});
  b.c.send(proto::GuildBankCoin{false, 1});
  CHECK(told(h, b.c, "may not take"));
  CHECK(told(h, b.c, "may not put"));
  CHECK(banked(h, kItem) == 10);
  CHECK(carried(h, b, kItem) == 4);

  // A member puts in but does not take out; the page follows the new rank.
  promote(h, a, "Brenna", 1);
  h.tick(20);
  wb = h.last<proto::GuildBankWindow>(b.c.peer);
  CHECK(wb->may_deposit);
  CHECK_FALSE(wb->may_withdraw);
  b.c.send(proto::GuildBankMove{true, slot_of(h, b, kItem), kItem, 0});
  CHECK(banked(h, kItem) == 14);
  CHECK(bank(h).items.size() == 1);  // onto the same stack
  b.c.send(proto::GuildBankMove{false, 0, kItem, 0});
  CHECK(banked(h, kItem) == 14);

  a.c.send(proto::GuildBankCoin{true, 5001});
  CHECK(told(h, a.c, "do not carry that much"));
  a.c.send(proto::GuildBankCoin{true, 3000});
  a.c.send(proto::GuildBankCoin{false, 3001});
  CHECK(told(h, a.c, "does not hold that much"));
  a.c.send(proto::GuildBankCoin{false, 500});
  a.c.send(proto::GuildBankCoin{false, 0});
  CHECK(bank(h).coin == 2500);
  CHECK(body(h, a.id).coin == 2500);

  // The other's page is a moment old: what is there no more is given to nobody.
  promote(h, a, "Brenna", 1);
  a.c.send(proto::GuildBankMove{false, 0, kItem, 0});
  b.c.send(proto::GuildBankMove{false, 0, kItem, 0});
  CHECK(told(h, b.c, "no longer in the guild bank"));
  CHECK(carried(h, a, kItem) + carried(h, b, kItem) + banked(h, kItem) == 22);
  CHECK(carried(h, b, kItem) == 0);

  // Put out of the guild, the page closes and nothing more moves.
  a.c.cmd("guildremove Brenna");
  h.tick(2);
  CHECK(h.last<proto::GuildBankWindow>(b.c.peer)->guild_id == 0);
  b.c.send(proto::GuildBankCoin{false, 100});
  CHECK(bank(h).coin == 2500);
}

TEST_CASE("guild bank: only at a banker, only from the pack, and not what cannot be given away", "[guild][bank][server]") {
  Harness h;
  Member a(h);
  Member b(h);
  found(h, a, b);
  Zone* z = h.server->zone("proving_flats");
  REQUIRE(z->give(a.id, kItem, 5, *h.server));
  const SlotCode slot = slot_of(h, a, kItem);
  a.c.send(proto::GuildBankMove{true, slot, "cracked_carapace", 1});  // not what lies there
  a.c.send(proto::GuildBankMove{true, 0xFFFF, kItem, 1});
  a.c.send(proto::GuildBankMove{true, 0x0200, kItem, 1});  // their own bank
  a.c.send(proto::GuildBankMove{true, 0x000F, kItem, 1});  // worn
  a.c.send(proto::GuildBankMove{false, 0xFFFF, kItem, 1});
  a.c.send(proto::GuildBankMove{true, slot, "no_such_item", 1});
  CHECK(bank(h).items.empty());
  CHECK(carried(h, a, kItem) == 5);

  const ItemDef* bound = nullptr;
  for (const auto& d : h.content.items)
    if (d.no_trade && !d.is_bag() && !d.summoned) {
      bound = &d;
      break;
    }
  REQUIRE(bound);
  REQUIRE(z->give(a.id, bound->id, 1, *h.server));
  a.c.send(proto::GuildBankMove{true, slot_of(h, a, bound->id), bound->id, 1});
  CHECK(told(h, a.c, "cannot go into the guild bank"));
  CHECK(bank(h).items.empty());

  // Away from the banker nothing moves, and nothing is shown.
  const auto windows = h.received<proto::GuildBankWindow>(a.c.peer).size();
  body(h, a.id).pos.x += 60.0f;
  h.tick(25);
  a.c.send(proto::GuildBankMove{true, slot, kItem, 1});
  a.c.send(proto::GuildBankOpen{true});
  CHECK(told(h, a.c, "must be at a banker"));
  CHECK(h.received<proto::GuildBankWindow>(a.c.peer).size() == windows);
  CHECK(bank(h).items.empty());
}

TEST_CASE("guild bank: a full bank and a full pack refuse without losing anything", "[guild][bank][server]") {
  Harness h;
  h.content.social.guild_bank_slots = 1;
  Member a(h);
  Member b(h);
  found(h, a, b);
  Zone* z = h.server->zone("proving_flats");
  REQUIRE(z->give(a.id, kItem, 20, *h.server));
  a.c.send(proto::GuildBankMove{true, slot_of(h, a, kItem), kItem, 0});
  REQUIRE(banked(h, kItem) == 20);
  REQUIRE(z->give(a.id, kItem, 3, *h.server));
  a.c.send(proto::GuildBankMove{true, slot_of(h, a, kItem), kItem, 0});
  CHECK(told(h, a.c, "has no room"));
  CHECK(carried(h, a, kItem) == 3);
  while (z->give(a.id, "cracked_carapace", 20, *h.server)) {
  }
  a.c.send(proto::GuildBankMove{false, 0, kItem, 0});
  CHECK(told(h, a.c, "do not have room"));
  CHECK(banked(h, kItem) == 20);
  CHECK(carried(h, a, kItem) == 3);
}

TEST_CASE("guild bank: a guild does not end with something in its bank", "[guild][bank][server]") {
  Harness h;
  Member a(h);
  Member b(h);
  found(h, a, b);
  body(h, a.id).coin = 50;
  a.c.send(proto::GuildBankCoin{true, 50});
  a.c.cmd("guilddisband");
  h.tick(2);
  CHECK(told(h, a.c, "bank is not empty"));
  REQUIRE(h.server->guilds().of(a.char_id));
  b.c.cmd("guildleave");
  h.tick(2);
  a.c.cmd("guildleave");
  h.tick(2);
  CHECK(told(h, a.c, "last of your guild"));
  REQUIRE(h.server->guilds().of(a.char_id));
  // Nor by deleting its last member.
  a.c.send(proto::Logout{});
  h.tick(2);
  a.c.send(proto::CharDelete{static_cast<std::uint64_t>(a.char_id)});
  h.tick(2);
  REQUIRE(h.last<proto::CharDeleteResult>(a.c.peer));
  CHECK_FALSE(h.last<proto::CharDeleteResult>(a.c.peer)->ok);
  a.c.send(proto::EnterWorld{static_cast<std::uint64_t>(a.char_id)});
  h.tick();
  a.id = h.last<proto::EnterWorldResult>(a.c.peer)->entity_id;
  to_bank(h, a);
  a.c.send(proto::GuildBankCoin{false, 50});
  CHECK(body(h, a.id).coin == 50);
  // While the guild is ending nothing goes in.
  a.c.cmd("guilddisband");
  a.c.send(proto::GuildBankCoin{true, 50});
  h.tick(2);
  CHECK_FALSE(h.server->guilds().of(a.char_id));
  CHECK(body(h, a.id).coin == 50);
}

TEST_CASE("guild bank: the last two members cannot both go at once and leave it behind", "[guild][bank][server]") {
  Harness h;
  Member a(h);
  Member b(h);
  found(h, a, b);
  body(h, a.id).coin = 50;
  a.c.send(proto::GuildBankCoin{true, 50});
  const auto refused = [&](const Member& m) {
    const auto r = h.last<proto::CharDeleteResult>(m.c.peer);
    return r && !r->ok;
  };
  a.c.send(proto::Logout{});
  h.tick(2);
  SECTION("one leaves while the other is deleted") {
    b.c.cmd("guildleave");  // being stored until the next tick
    a.c.send(proto::CharDelete{static_cast<std::uint64_t>(a.char_id)});
    h.tick(2);
    CHECK(refused(a));
    CHECK_FALSE(h.server->guilds().of(b.char_id));
    REQUIRE(h.server->guilds().of(a.char_id));
  }
  SECTION("one is deleted while the other leaves") {
    a.c.send(proto::CharDelete{static_cast<std::uint64_t>(a.char_id)});
    b.c.cmd("guildleave");
    h.tick(2);
    CHECK(h.last<proto::CharDeleteResult>(a.c.peer)->ok);
    REQUIRE(h.server->guilds().of(b.char_id));
    CHECK(h.server->guilds().of(b.char_id)->member(b.char_id)->rank == 0);  // it is theirs now
  }
  SECTION("both are deleted") {
    b.c.send(proto::Logout{});
    h.tick(2);
    a.c.send(proto::CharDelete{static_cast<std::uint64_t>(a.char_id)});
    b.c.send(proto::CharDelete{static_cast<std::uint64_t>(b.char_id)});
    h.tick(2);
    CHECK(h.last<proto::CharDeleteResult>(a.c.peer)->ok);
    CHECK(refused(b));
    b.c.send(proto::CharDelete{static_cast<std::uint64_t>(b.char_id)});  // and is now the last
    h.tick(2);
    CHECK(refused(b));
  }
  CHECK(bank(h).coin == 50);
}

TEST_CASE("guild bank: a guild does not end while what was taken out of its bank is not stored", "[guild][bank][server]") {
  Harness h(200, true);
  Member a(h);
  Member b(h);
  found(h, a, b);
  body(h, a.id).coin = 50;
  a.c.send(proto::GuildBankCoin{true, 50});
  b.c.cmd("guildleave");
  h.tick(2);
  h.flaky->fail = 6;  // the withdrawal's three tries, and three more when the guild is to end
  a.c.send(proto::GuildBankCoin{false, 50});
  REQUIRE(body(h, a.id).coin == 50);
  const auto stored = [&] { return h.flaky->real.load_guild_banks(); };
  SECTION("disbanding") {
    a.c.cmd("guilddisband");
    h.tick(2);
    CHECK(told(h, a.c, "could not be saved"));
    REQUIRE(h.server->guilds().of(a.char_id));
    REQUIRE(stored());
    REQUIRE(stored()->size() == 1);  // the coin is still in the stored bank, not lost
    CHECK(stored()->front().coin == 50);
    a.c.cmd("guilddisband");  // now it can be saved
  }
  SECTION("the last member leaving") {
    a.c.cmd("guildleave");
    h.tick(2);
    REQUIRE(h.server->guilds().of(a.char_id));
    a.c.cmd("guildleave");
  }
  h.tick(2);
  CHECK_FALSE(h.server->guilds().of(a.char_id));
  const auto chars = h.flaky->real.list_characters(1);
  REQUIRE(chars);
  REQUIRE(chars->size() == 1);
  CHECK(chars->front().coin == 50);
}

TEST_CASE("guild bank: only a deletion that ends the guild waits for saves that failed", "[guild][bank][server]") {
  Harness h(200, true);
  Member a(h);
  Member b(h);
  found(h, a, b);
  b.c.send(proto::Logout{});
  h.tick(2);
  body(h, a.id).coin = 50;
  h.flaky->fail = 6;
  a.c.send(proto::GuildBankCoin{true, 50});  // not stored
  b.c.send(proto::CharDelete{static_cast<std::uint64_t>(b.char_id)});  // Aldric stays, and so does the guild
  h.tick(2);
  REQUIRE(h.last<proto::CharDeleteResult>(b.c.peer));
  CHECK(h.last<proto::CharDeleteResult>(b.c.peer)->ok);
  CHECK(bank(h).coin == 50);
}

TEST_CASE("guild bank: someone at the page as they join a guild sees its bank", "[guild][bank][server]") {
  Harness h;
  Member a(h);
  h.tick();
  a.id = a.c.login_and_enter("alice", "Aldric").entity_id;
  h.tick(2);
  to_bank(h, a);
  a.c.send(proto::GuildBankOpen{true});
  REQUIRE(h.last<proto::GuildBankWindow>(a.c.peer));
  CHECK(h.last<proto::GuildBankWindow>(a.c.peer)->guild_id == 0);
  a.c.cmd("guildcreate The Iron Vow");
  h.tick(2);
  CHECK(h.last<proto::GuildBankWindow>(a.c.peer)->guild_id != 0);
}

TEST_CASE("guild bank: a save that fails keeps both sides for the retry", "[guild][bank][server]") {
  Harness h(200, true);
  Member a(h);
  Member b(h);
  found(h, a, b);
  body(h, a.id).coin = 900;
  h.flaky->fail = 3;  // one batch, every attempt
  a.c.send(proto::GuildBankCoin{true, 400});
  // Nothing of it is stored yet, on either side.
  auto banks = h.flaky->real.load_guild_banks();
  REQUIRE(banks);
  REQUIRE(banks->size() == 1);
  CHECK(banks->at(0).coin == 0);
  h.tick(45);
  banks = h.flaky->real.load_guild_banks();
  REQUIRE(banks);
  CHECK(banks->at(0).coin == 400);
  REQUIRE(banks->at(0).log.size() == 1);
  const auto chars = h.flaky->real.find_account_by_character("Aldric");
  REQUIRE(chars);
  const auto rec = h.flaky->real.load_character(chars->id, a.char_id);
  REQUIRE(rec);
  CHECK(rec->coin == 500);
}

TEST_CASE("guild bank: what is in it survives a restart, and a failed read is tried again", "[guild][bank][server]") {
  const auto path = std::filesystem::temp_directory_path() / ("emberfall_gbank_" + std::to_string(::getpid()) + ".db");
  std::filesystem::remove(path);
  {
    Harness h(200, false, "proving_flats", 1, path.string());
    Member a(h);
    Member b(h);
    found(h, a, b);
    REQUIRE(h.server->zone("proving_flats")->give(a.id, kItem, 9, *h.server));
    body(h, a.id).coin = 70;
    a.c.send(proto::GuildBankMove{true, slot_of(h, a, kItem), kItem, 6});
    a.c.send(proto::GuildBankCoin{true, 30});
    a.c.send(proto::GuildBankCoin{false, 10});
    h.content.social.guild_bank_more = {{60, 5}};
    a.c.send(proto::GuildBankRoom{60});
    a.c.send(proto::GuildBankLimit{1, 4, ~std::uint64_t{0}});
    // No clean shutdown: the moves were stored as they happened.
  }
  {
    Harness h(200, false, "proving_flats", 1, path.string());
    h.tick();
    CHECK(banked(h, kItem) == 6);
    CHECK(bank(h).coin == 15);
    CHECK(bank(h).rooms == 1);
    CHECK(bank(h).limits == std::map<int, GuildBankLimit>{{1, {4, kNoLimit}}});
    REQUIRE(bank(h).taken.size() == 1);  // who took what today is remembered too
    CHECK(bank(h).taken.begin()->second.coin == 10);
    REQUIRE(bank(h).log.size() == 4);
    CHECK(bank(h).log[0].who == "Aldric");
    CHECK(bank(h).log[1].kind == GuildBankKind::CoinIn);
  }
  std::filesystem::remove(path);

  Harness h(200, true);
  h.flaky->failed_bank_loads = 1;
  // The first read is asked for when the server starts, before the count could be set, so a second server reads it.
  GameServer again(h.cfg, h.content, h.transport, h.db, h.tickets, 7779, "test-cert");
  again.tick();
  CHECK_FALSE(again.guilds_loaded());  // never loaded without its bank
  for (int i = 0; i < 250 && !again.guilds_loaded(); ++i) again.tick();
  CHECK(again.guilds_loaded());  // it tries again after ten seconds
}
