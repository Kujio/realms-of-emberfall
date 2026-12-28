// Phase 64: the group board. Its rules (who may post, ask and be let in; what comes down by itself), the board over the
// wire, the heralds who cry it, and hostile traffic.
#include <catch2/catch_test_macros.hpp>

#include <random>

#include "game/board.hpp"
#include "server_support.hpp"

using namespace ef;
using namespace ef::game;
using namespace wire;

namespace {

BoardRules rules() {
  BoardRules r;
  r.notice_seconds = 600.0f;
  r.ask_seconds = 60.0f;
  r.text_max = 40;
  r.roles[0] = {"warrior"};
  r.roles[1] = {"cleric", "shaman"};
  r.roles[2] = {"wizard"};
  r.roles[3] = {"shaman"};
  return r;
}

Notice notice(std::int64_t who, NoticeKind kind = NoticeKind::Hunting, int lo = 5, int hi = 15) {
  Notice n;
  n.owner = who;
  n.owner_name = "P" + std::to_string(who);
  n.kind = kind;
  n.min_level = lo;
  n.max_level = hi;
  return n;
}

// Players 1..; groups and raids to put them in, and a board.
struct Board {
  GroupRegistry groups{6};
  RaidRegistry raids{3};
  BoardRegistry board{rules(), 60};
  std::set<std::int64_t> offline;

  static std::string name(std::int64_t id) { return "P" + std::to_string(id); }
  void group(std::int64_t lead, std::initializer_list<std::int64_t> with) {
    for (const auto w : with) REQUIRE(groups.admit(lead, name(lead), w, name(w)).ok());
  }
  BoardError post(Notice n, double now = 0.0, bool* fresh = nullptr) { return board.post(groups, raids, std::move(n), now, fresh); }
  BoardError ask(std::int64_t who, std::int64_t owner, int level = 10, double now = 0.0) {
    const Notice* n = board.of(owner);
    return board.ask(groups, raids, n ? n->id : 0, who, name(who), level, now);
  }
  std::vector<BoardDrop> settle(double now = 1.0) {
    return board.reconcile(groups, raids, [this](std::int64_t id) { return !offline.contains(id); }, now);
  }
};

bool told(const Harness& h, const Client& c, const std::string& needle) {
  for (const auto& m : h.received<proto::ChatMessage>(c.peer))
    if (m.channel == chat_id(ChatChannel::System) && m.text.find(needle) != std::string::npos) return true;
  return false;
}

proto::BoardState board_of(const Harness& h, const Client& c) {
  const auto st = h.last<proto::BoardState>(c.peer);
  REQUIRE(st);
  return *st;
}

proto::BoardPost posting(NoticeKind kind, int lo = 1, int hi = 60, const std::string& text = "", const std::string& zone = "", int roles = 0) {
  proto::BoardPost p;
  p.kind = static_cast<std::uint8_t>(kind);
  p.zone = zone;
  p.min_level = static_cast<std::uint8_t>(lo);
  p.max_level = static_cast<std::uint8_t>(hi);
  p.roles = static_cast<std::uint8_t>(roles);
  p.text = text;
  return p;
}

}  // namespace

TEST_CASE("the board: one notice each, a group's leader posts for it, and it is within bounds", "[board]") {
  Board b;
  bool fresh = false;
  CHECK(b.post(notice(1), 0.0, &fresh) == BoardError::Ok);
  CHECK(fresh);
  const std::uint32_t id = b.board.of(1)->id;
  CHECK(b.post(notice(1, NoticeKind::Dungeon, 8, 12), 100.0, &fresh) == BoardError::Ok);  // changed, not another
  CHECK_FALSE(fresh);
  REQUIRE(b.board.all().size() == 1);
  CHECK(b.board.of(1)->id == id);
  CHECK(b.board.of(1)->kind == NoticeKind::Dungeon);
  CHECK(b.board.of(1)->expires_at == 700.0);  // and its time starts over
  b.group(2, {3});
  CHECK(b.post(notice(3)) == BoardError::NotLeader);
  CHECK(b.post(notice(2)) == BoardError::Ok);
  // Out of bounds.
  CHECK(b.post(notice(4, NoticeKind::Hunting, 0, 5)) == BoardError::BadNotice);
  CHECK(b.post(notice(4, NoticeKind::Hunting, 9, 8)) == BoardError::BadNotice);
  CHECK(b.post(notice(4, NoticeKind::Hunting, 5, 61)) == BoardError::BadNotice);
  CHECK(b.post(notice(4, static_cast<NoticeKind>(kNoticeKinds))) == BoardError::BadNotice);
  Notice n = notice(4);
  n.roles = 16;
  CHECK(b.post(n) == BoardError::BadNotice);
  n.roles = kBoardAllRoles;
  n.text = std::string(41, 'a');
  CHECK(b.post(n) == BoardError::BadNotice);
  n.text.pop_back();
  CHECK(b.post(n) == BoardError::Ok);
  CHECK(b.board.take_down(4));
  CHECK_FALSE(b.board.take_down(4));
  // The board holds so many.
  for (std::int64_t who = 100; b.board.all().size() < BoardRegistry::kMostNotices; ++who) REQUIRE(b.post(notice(who)) == BoardError::Ok);
  CHECK(b.post(notice(99)) == BoardError::BoardFull);
  CHECK(b.post(notice(1)) == BoardError::Ok);  // (changing one takes no room)
}

TEST_CASE("the board: a raid's notice is for its leader, and a full group has nothing to post", "[board]") {
  Board b;
  CHECK(b.post(notice(1, NoticeKind::Raid)) == BoardError::RaidNeedsGroup);
  b.group(1, {2, 3, 4, 5, 6});
  CHECK(b.post(notice(1)) == BoardError::Full);
  CHECK(b.post(notice(2, NoticeKind::Raid)) == BoardError::NotLeader);
  CHECK(b.post(notice(1, NoticeKind::Raid)) == BoardError::Ok);  // the group is full, a raid has room
  b.group(11, {12});
  REQUIRE(b.raids.admit(b.groups, 1, "P1", 11, 0.0).ok());
  CHECK(b.post(notice(11, NoticeKind::Raid)) == BoardError::NotRaidLeader);
  CHECK(b.post(notice(11)) == BoardError::Ok);  // but for their own group, which has room
  b.group(21, {22});
  REQUIRE(b.raids.admit(b.groups, 1, "P1", 21, 0.0).ok());
  CHECK(b.post(notice(1, NoticeKind::Raid)) == BoardError::Full);
}

TEST_CASE("the board: asking to join, alone or with a group", "[board]") {
  Board b;
  REQUIRE(b.post(notice(1)) == BoardError::Ok);
  CHECK(b.ask(1, 1) == BoardError::OwnNotice);
  CHECK(b.ask(2, 1, 4) == BoardError::WrongLevel);
  CHECK(b.ask(2, 1, 16) == BoardError::WrongLevel);
  CHECK(b.ask(2, 9) == BoardError::NoNotice);
  CHECK(b.ask(2, 1, 5) == BoardError::Ok);
  CHECK(b.ask(2, 1, 5) == BoardError::AlreadyAsked);
  CHECK(b.board.asked(2, b.board.of(1)->id));
  b.group(3, {4});
  CHECK(b.ask(3, 1) == BoardError::Grouped);
  // The owner answers, by name.
  BoardAsk a;
  CHECK(b.board.answer(1, "nobody", a) == BoardError::NoAsk);
  CHECK(b.board.answer(9, "P2", a) == BoardError::NoAsk);
  CHECK(b.board.answer(1, "p2", a) == BoardError::Ok);
  CHECK(a.who == 2);
  CHECK(a.group == 0);
  CHECK(b.board.answer(1, "P2", a) == BoardError::NoAsk);  // once
  CHECK(b.ask(2, 1) == BoardError::Ok);
  CHECK(b.board.withdraw(2, b.board.of(1)->id));
  CHECK(b.board.asks_on(b.board.of(1)->id).empty());

  SECTION("a raid takes groups, from their leaders") {
    b.group(1, {31, 32, 33, 34, 35});
    REQUIRE(b.post(notice(1, NoticeKind::Raid)) == BoardError::Ok);
    CHECK(b.ask(4, 1) == BoardError::NotYourGroup);
    CHECK(b.ask(31, 1) == BoardError::OwnNotice);
    CHECK(b.ask(3, 1) == BoardError::Ok);
    CHECK(b.board.asks_on(b.board.of(1)->id).front()->group == b.groups.group_of(3)->id);
    CHECK(b.ask(5, 1) == BoardError::NoRoom);  // one on their own fits in the leader's group only
    b.group(6, {7});
    REQUIRE(b.raids.admit(b.groups, 1, "P1", 6, 0.0).ok());
    CHECK(b.ask(6, 1) == BoardError::InRaid);
    // The raid fills up: no more groups, and those who had asked asked in vain.
    b.group(8, {9});
    REQUIRE(b.raids.admit(b.groups, 1, "P1", 8, 0.0).ok());
    REQUIRE(b.groups.leave(34).ok());
    b.settle();
    CHECK_FALSE(b.board.asked(3, b.board.of(1)->id));
    CHECK(b.ask(3, 1) == BoardError::RaidFull);
    CHECK(b.ask(5, 1) == BoardError::Ok);  // there is a place in the leader's own group
    // The lead goes to one who leads no group: nobody on their own can be taken in.
    REQUIRE(b.raids.make_leader(b.groups, 1, 7).ok());
    CHECK(b.settle().size() == 1);  // and with no room for groups, nothing is left to post
    CHECK(b.post(notice(7, NoticeKind::Raid)) == BoardError::Full);
    REQUIRE(b.raids.leave(b.groups, 8).ok());
    REQUIRE(b.post(notice(7, NoticeKind::Raid)) == BoardError::Ok);
    CHECK(b.ask(5, 7) == BoardError::WholeGroups);
    CHECK(b.ask(3, 7) == BoardError::Ok);
    REQUIRE(b.raids.make_leader(b.groups, 7, 1).ok());
    b.settle();
    REQUIRE(b.post(notice(1, NoticeKind::Raid)) == BoardError::Ok);
    // What it is for changes: those who asked did not ask for that.
    REQUIRE(b.groups.leave(35).ok());
    REQUIRE(b.post(notice(1, NoticeKind::Dungeon)) == BoardError::Ok);
    CHECK(b.board.asks_on(b.board.of(1)->id).empty());
  }
  SECTION("an answer is to the ask that was shown, and not to a later one") {
    REQUIRE(b.ask(2, 1) == BoardError::Ok);
    const std::uint32_t id = b.board.of(1)->id;
    const std::uint32_t first = b.board.asks_on(id).front()->id;
    REQUIRE(b.board.withdraw(2, id));
    REQUIRE(b.ask(2, 1) == BoardError::Ok);
    CHECK(b.board.answer(1, first, a) == BoardError::AskGone);
    CHECK(b.board.answer(9, b.board.asks_on(id).front()->id, a) == BoardError::AskGone);
    CHECK(b.board.answer(1, b.board.asks_on(id).front()->id, a) == BoardError::Ok);
    CHECK(a.who == 2);
  }
  SECTION("asking to join a raid is asking for that raid") {
    b.group(1, {31});
    b.group(6, {7});
    b.group(8, {9});
    REQUIRE(b.post(notice(1, NoticeKind::Raid)) == BoardError::Ok);
    REQUIRE(b.ask(3, 1) == BoardError::Ok);  // while there is none yet
    const std::uint32_t seen = b.board.of(1)->rev;
    REQUIRE(b.raids.admit(b.groups, 1, "P1", 6, 0.0).ok());
    b.settle();
    CHECK(b.board.asked(3, b.board.of(1)->id));  // the one they asked for has formed
    CHECK(b.board.of(1)->rev == seen);
    REQUIRE(b.raids.disband(b.groups, 1).ok());
    b.settle();
    REQUIRE(b.board.of(1));
    CHECK_FALSE(b.board.asked(3, b.board.of(1)->id));  // and is gone
    CHECK(b.board.of(1)->rev != seen);                 // so one who still sees the old notice does not ask by it
  }
  SECTION("asking alone, for a place in the raid leader's group, is not asking for another group of the raid") {
    b.group(1, {31, 32});
    b.group(6, {7});
    REQUIRE(b.raids.admit(b.groups, 1, "P1", 6, 0.0).ok());
    b.group(8, {9});
    REQUIRE(b.post(notice(1, NoticeKind::Raid)) == BoardError::Ok);
    const std::uint32_t seen = b.board.of(1)->rev;
    REQUIRE(b.ask(2, 1) == BoardError::Ok);
    REQUIRE(b.ask(8, 1) == BoardError::Ok);
    // The lead of the raid and of the group both to a mate: the same company still.
    REQUIRE(b.raids.make_leader(b.groups, 1, 31).ok());
    REQUIRE(b.groups.make_leader(1, 31).ok());
    b.settle();
    REQUIRE(b.board.of(31));
    const std::uint32_t id = b.board.of(31)->id;
    CHECK(b.board.asked(2, id));
    CHECK(b.board.of(31)->rev == seen);
    // To the leader of the other group: the raid is the same, the group is not.
    REQUIRE(b.raids.make_leader(b.groups, 31, 6).ok());
    b.settle();
    REQUIRE(b.board.of(6));
    CHECK(b.board.of(6)->id == id);
    CHECK(b.board.of(6)->rev != seen);
    CHECK_FALSE(b.board.asked(2, id));
    CHECK(b.board.asked(8, id));  // (who brings a group joins the raid)
  }
  SECTION("asking alone is asking for the group the owner has, or is about to form") {
    REQUIRE(b.ask(2, 1) == BoardError::Ok);
    const std::uint32_t seen = b.board.of(1)->rev;
    b.group(1, {5});
    b.settle();
    CHECK(b.board.asked(2, b.board.of(1)->id));
    CHECK(b.board.of(1)->rev == seen);
    // That one breaks up, and its leader starts another.
    REQUIRE(b.groups.leave(5).ok());
    b.group(1, {50});
    b.settle();
    REQUIRE(b.board.of(1));
    CHECK_FALSE(b.board.asked(2, b.board.of(1)->id));
    CHECK(b.board.of(1)->rev != seen);
  }
  SECTION("asking to join a group is not asking for a raid it comes to be in") {
    b.group(1, {31});
    b.group(6, {7});
    b.settle();
    const std::uint32_t seen = b.board.of(1)->rev;
    REQUIRE(b.ask(2, 1) == BoardError::Ok);
    b.settle();
    CHECK(b.board.asked(2, b.board.of(1)->id));
    REQUIRE(b.raids.admit(b.groups, 6, "P6", 1, 0.0).ok());
    b.settle();
    REQUIRE(b.board.of(1));  // they hunt on, and look for company still
    CHECK_FALSE(b.board.asked(2, b.board.of(1)->id));
    CHECK(b.board.of(1)->rev != seen);
    CHECK(b.ask(2, 1) == BoardError::Ok);  // knowing of the raid, they may
    b.settle();
    CHECK(b.board.asked(2, b.board.of(1)->id));
    REQUIRE(b.post(notice(1, NoticeKind::Quests)) == BoardError::Ok);  // other words for the same company
    b.settle();
    CHECK(b.board.asked(2, b.board.of(1)->id));
    REQUIRE(b.raids.leave(b.groups, 1).ok());
    b.settle();
    CHECK_FALSE(b.board.asked(2, b.board.of(1)->id));
  }
  SECTION("only so many asks at once") {
    for (std::int64_t who = 50; who < 56; ++who) REQUIRE(b.post(notice(who)) == BoardError::Ok);
    for (std::int64_t who = 50; who < 55; ++who) CHECK(b.ask(2, who) == BoardError::Ok);
    CHECK(b.ask(2, 55) == BoardError::TooManyAsks);
    for (std::int64_t who = 0; who < static_cast<std::int64_t>(BoardRegistry::kMostAsks); ++who) CHECK(b.ask(200 + who, 1) == BoardError::Ok);
    CHECK(b.ask(300, 1) == BoardError::TooManyAsks);
  }
}

TEST_CASE("the board: what comes down by itself, and who a notice passes to", "[board]") {
  Board b;
  SECTION("its time is up") {
    REQUIRE(b.post(notice(1)) == BoardError::Ok);
    CHECK(b.settle(599.0).empty());
    const auto gone = b.settle(600.0);
    REQUIRE(gone.size() == 1);
    CHECK_FALSE(gone[0].why.empty());
    CHECK(b.board.all().empty());
  }
  SECTION("its owner leaves the world, alone: gone without a word") {
    REQUIRE(b.post(notice(1)) == BoardError::Ok);
    REQUIRE(b.ask(2, 1) == BoardError::Ok);
    b.offline.insert(1);
    const auto gone = b.settle();
    REQUIRE(gone.size() == 1);
    CHECK(gone[0].why.empty());
    CHECK(b.board.asked(2, gone[0].notice.id) == false);
  }
  SECTION("someone who joins another's group has found company; one who starts a group has not") {
    REQUIRE(b.post(notice(1)) == BoardError::Ok);
    REQUIRE(b.post(notice(2)) == BoardError::Ok);
    b.group(1, {2});
    const auto gone = b.settle();
    REQUIRE(gone.size() == 1);
    CHECK(gone[0].notice.owner == 2);
    REQUIRE(b.board.of(1));
    CHECK(b.board.of(1)->group == b.groups.group_of(1)->id);
  }
  SECTION("a group's notice goes with its lead, stays when the group breaks up, and comes down when it is full") {
    b.group(1, {2, 3});
    Notice said = notice(1);
    said.text = "P2 is a fool";
    REQUIRE(b.post(said) == BoardError::Ok);
    CHECK(b.settle().empty());
    CHECK(b.board.of(1)->text == "P2 is a fool");
    REQUIRE(b.groups.make_leader(1, 2).ok());
    CHECK(b.settle().empty());
    REQUIRE(b.board.of(2));
    CHECK(b.board.of(2)->owner_name == "P2");
    CHECK(b.board.of(2)->text.empty());  // not in their name
    CHECK_FALSE(b.board.of(1));
    REQUIRE(b.groups.leave(1).ok());
    CHECK(b.settle().empty());
    REQUIRE(b.groups.leave(3).ok());  // nobody left but its leader
    CHECK(b.settle().empty());
    REQUIRE(b.board.of(2));
    CHECK(b.board.of(2)->group == 0);
    b.group(2, {4, 5, 6, 7, 8});
    CHECK(b.settle().size() == 1);
  }
  SECTION("a raid's notice goes with the raid's lead, but not to a raid its owner joins") {
    b.group(1, {2});
    b.group(11, {12});
    REQUIRE(b.post(notice(1, NoticeKind::Raid)) == BoardError::Ok);
    REQUIRE(b.raids.admit(b.groups, 1, "P1", 11, 0.0).ok());
    CHECK(b.settle().empty());
    REQUIRE(b.raids.make_leader(b.groups, 1, 11).ok());
    CHECK(b.settle().empty());
    CHECK_FALSE(b.board.of(1));
    REQUIRE(b.board.of(11));
    b.group(21, {22});
    REQUIRE(b.post(notice(21, NoticeKind::Raid)) == BoardError::Ok);
    REQUIRE(b.raids.admit(b.groups, 11, "P11", 21, 0.0).ok());  // full now (three groups)
    const auto gone = b.settle();
    REQUIRE(gone.size() == 1);
    CHECK(gone[0].notice.owner == 21);
    CHECK(b.board.of(11));  // (its leader's own group has room for one more)
    CHECK_FALSE(b.board.of(21));
  }
  SECTION("a raid's notice stays with the raid when its poster's group leaves it") {
    b.group(1, {2});
    b.group(11, {12});
    b.group(21, {22});
    REQUIRE(b.post(notice(1, NoticeKind::Raid)) == BoardError::Ok);
    REQUIRE(b.raids.admit(b.groups, 1, "P1", 11, 0.0).ok());
    const auto before = b.board.version();
    CHECK(b.settle().empty());
    CHECK(b.board.version() != before);  // it is a raid's now
    REQUIRE(b.raids.admit(b.groups, 1, "P1", 21, 0.0).ok());
    REQUIRE(b.raids.leave(b.groups, 1).ok());
    CHECK(b.settle().empty());
    CHECK_FALSE(b.board.of(1));
    REQUIRE(b.board.all().size() == 1);
    const Raid* left = b.raids.raid_of_group(b.groups.group_of(11)->id);
    REQUIRE(left);
    CHECK(b.board.all().begin()->second.owner == left->leader);
  }
  SECTION("asks lapse: too old, their asker gone, or in company") {
    REQUIRE(b.post(notice(1)) == BoardError::Ok);
    const std::uint32_t id = b.board.of(1)->id;
    REQUIRE(b.ask(2, 1, 10, 0.0) == BoardError::Ok);
    REQUIRE(b.ask(3, 1, 10, 30.0) == BoardError::Ok);
    REQUIRE(b.ask(4, 1, 10, 30.0) == BoardError::Ok);
    REQUIRE(b.ask(5, 1, 10, 30.0) == BoardError::Ok);
    b.offline.insert(3);
    b.group(9, {4});
    b.settle(60.0);
    REQUIRE(b.board.asks_on(id).size() == 1);
    CHECK(b.board.asks_on(id).front()->who == 5);
  }
}

TEST_CASE("a raid that has no room after all leaves the invitation a group already had", "[board][raid]") {
  Board b;
  for (const std::int64_t lead : {1, 11, 21, 31, 41}) b.group(lead, {lead + 1});
  REQUIRE(b.raids.admit(b.groups, 1, "P1", 11, 0.0).ok());
  REQUIRE(b.raids.admit(b.groups, 1, "P1", 21, 0.0).ok());
  REQUIRE(b.raids.invite(b.groups, 41, "P41", 31, 100.0).ok());
  CHECK(b.raids.admit(b.groups, 1, "P1", 31, 1.0).error == RaidError::Full);
  CHECK(b.raids.accept(b.groups, 31, 2.0).ok());  // P41's stands
}

TEST_CASE("the board: a raid's notice whose owner joins another's raid comes down", "[board]") {
  Board b;
  b.group(1, {2});
  b.group(11, {12});
  REQUIRE(b.post(notice(1, NoticeKind::Raid)) == BoardError::Ok);
  REQUIRE(b.raids.admit(b.groups, 11, "P11", 1, 0.0).ok());
  const auto gone = b.settle();
  REQUIRE(gone.size() == 1);
  CHECK(gone[0].notice.owner == 1);
  CHECK(b.board.all().empty());
}

TEST_CASE("the board: what a notice says, and whom it suits", "[board]") {
  const BoardRules r = rules();
  Notice n = notice(1, NoticeKind::Dungeon, 8, 12);
  CHECK(notice_summary(n, "The Pit") == "a dungeon in The Pit, levels 8 to 12");
  n.min_level = 12;
  CHECK(notice_summary(n, "") == "a dungeon, level 12");
  n.min_level = 8;
  CHECK(notice_fits(n, r, 8, "wizard"));
  CHECK_FALSE(notice_fits(n, r, 13, "wizard"));
  n.roles = 2 | 8;
  CHECK_FALSE(notice_fits(n, r, 8, "wizard"));
  CHECK(notice_fits(n, r, 8, "shaman"));
  CHECK(board_roles_of(r, "shaman") == (2 | 8));
  CHECK(board_roles_text(1 | 4) == "tank, damage");
  // In the game's own content, every class has a part to take.
  const Content c = load_content(EF_CONTENT_DIR);
  for (const auto& cl : c.classes) CHECK(board_roles_of(c.social.board, cl.id) != 0);
}

TEST_CASE("the board over the wire: posted, asked, let in, and off the board when full of company", "[board][server]") {
  Harness h;
  Client a(h), b(h), c(h), d(h);
  a.login_and_enter("alice", "Aldric");
  b.login_and_enter("bobby", "Brenna", "cleric");
  c.login_and_enter("corvy", "Corvin", "wizard");
  d.login_and_enter("doris", "Dorana");
  h.tick(3);
  b.send(proto::BoardOpen{true});
  CHECK(board_of(h, b).notices.empty());
  CHECK(board_of(h, b).may_post);
  CHECK_FALSE(board_of(h, b).may_post_raid);

  a.send(posting(NoticeKind::Dungeon, 1, 5, "Bring torches, no fucking whiners", "rattlebone_warren", 2));
  CHECK(told(h, a, "Your notice is on the board: a dungeon in"));
  // Those it suits hear of it: a healer does, a wizard does not.
  CHECK(told(h, b, "Aldric seeks company for a dungeon in"));
  CHECK(told(h, b, "Bring torches"));
  CHECK_FALSE(told(h, c, "Aldric seeks company"));
  auto st = board_of(h, b);
  REQUIRE(st.notices.size() == 1);
  CHECK(st.notices[0].name == "Aldric");
  CHECK(st.notices[0].class_id == "warrior");
  CHECK(st.notices[0].text == "Bring torches, no ******* whiners");  // read by all, so filtered as chat is
  CHECK(st.notices[0].fits);
  CHECK_FALSE(st.notices[0].mine);
  CHECK(st.notices[0].size == 1);
  CHECK(st.notices[0].minutes == 60);
  a.cmd("who");
  h.tick();
  const auto who = h.last<proto::WhoResults>(a.peer);
  REQUIRE(who);
  for (const auto& e : who->entries) CHECK(e.seeking == (e.name == "Aldric"));

  // Asking, thinking better of it, asking again.
  const std::uint32_t id = st.notices[0].id;
  b.send(proto::BoardJoin{id, 1, true});
  h.tick();
  CHECK(board_of(h, b).notices[0].asked);
  b.send(proto::BoardJoin{id, 1, false});
  h.tick();
  CHECK_FALSE(board_of(h, b).notices[0].asked);
  b.send(proto::BoardJoin{id, 1, true});
  c.send(proto::BoardJoin{id, 1, true});  // (what is wanted is a wish, not a rule)
  const auto inv = h.last<proto::SocialInvite>(a.peer);
  REQUIRE(inv);
  CHECK(inv->kind == 4);
  CHECK(inv->from_name == "Corvin");
  CHECK(inv->guild_name == "level 1 Wizard");
  a.send(proto::BoardOpen{true});
  REQUIRE(board_of(h, a).asks.size() == 2);
  CHECK(board_of(h, a).asks[0].name == "Brenna");
  CHECK(board_of(h, a).asks[1].id == inv->ask_id);
  a.send(proto::BoardAnswer{inv->ask_id, false});
  CHECK(told(h, c, "Aldric has no place for you this time."));
  a.cmd("letin brenna");
  h.tick(2);
  REQUIRE(h.server->groups().group_count() == 1);
  CHECK(told(h, b, "you join the group"));
  const auto gs = h.last<proto::GroupState>(b.peer);
  REQUIRE(gs);
  CHECK(gs->leader == "Aldric");
  st = board_of(h, b);
  REQUIRE(st.notices.size() == 1);  // there is room for more
  CHECK(st.notices[0].ours);
  CHECK(st.notices[0].size == 2);
  CHECK(st.notices[0].others == std::vector<std::string>{"cleric"});
  CHECK_FALSE(st.may_post);
  CHECK_FALSE(st.why_not.empty());
  b.send(posting(NoticeKind::Quests));
  CHECK(told(h, b, "Only your group's leader can post for it."));

  // Ignoring someone takes their notices off your board, and yours off theirs.
  d.send(proto::BoardOpen{true});
  REQUIRE(board_of(h, d).notices.size() == 1);
  d.send(proto::BoardJoin{id, 1, true});
  h.tick();
  const auto from_d = h.last<proto::SocialInvite>(a.peer);
  REQUIRE(from_d);
  CHECK(from_d->from_name == "Dorana");
  CHECK(board_of(h, a).asks.size() == 1);
  d.cmd("ignore Aldric");
  d.cmd("unignore Aldric");  // (which does not bring it back)
  CHECK(h.server->board().asks_on(id).empty());
  d.cmd("ignore Aldric");
  a.send(proto::BoardAnswer{from_d->ask_id, true});  // too late: they want nothing to do with each other
  CHECK(told(h, a, "That request no longer stands."));
  h.tick(12);
  const auto closed = h.last<proto::SocialInvite>(a.peer);  // and its popup goes
  REQUIRE(closed);
  CHECK(closed->ask_id == from_d->ask_id);
  CHECK(closed->expires_ms == 0);
  CHECK(board_of(h, a).asks.empty());
  CHECK(h.server->groups().group_count() == 1);
  CHECK(h.last<proto::GroupState>(b.peer)->members.size() == 2);
  h.tick(70);
  CHECK(board_of(h, d).notices.empty());
  d.cmd("who");
  h.tick();
  const auto ignored = h.last<proto::WhoResults>(d.peer);
  REQUIRE(ignored);
  CHECK(ignored->entries.size() >= 4);
  for (const auto& e : ignored->entries) CHECK_FALSE(e.seeking);  // nor does /who tell
  d.send(proto::BoardJoin{id, 1, true});
  CHECK(told(h, d, "no longer on the board"));

  a.send(proto::BoardTakeDown{});
  h.tick(2);
  CHECK(h.server->board().all().empty());
  CHECK(board_of(h, b).notices.empty());
  // Closed, it is no longer sent.
  b.send(proto::BoardOpen{false});
  const auto before = h.received<proto::BoardState>(b.peer).size();
  a.send(posting(NoticeKind::Quests));
  h.tick(80);
  REQUIRE(h.server->board().all().size() == 1);
  CHECK(h.received<proto::BoardState>(b.peer).size() == before);
}

TEST_CASE("the board over the wire: a group's leader brings the group to a raid", "[board][raid][server]") {
  Harness h;
  Client a1(h), a2(h), b1(h), b2(h);
  a1.login_and_enter("ra1", "Ravel");
  a2.login_and_enter("ra2", "Rhona", "cleric");
  b1.login_and_enter("rb1", "Borin");
  b2.login_and_enter("rb2", "Brisa", "wizard");
  h.tick(3);
  a1.send(posting(NoticeKind::Raid));
  CHECK(told(h, a1, "Raids are made of whole groups"));
  a1.cmd("invite Rhona");
  a2.cmd("join");
  b1.cmd("invite Brisa");
  b2.cmd("join");
  h.tick(5);
  a1.send(posting(NoticeKind::Raid, 1, 60, "", "emberwyrm_lair"));
  h.tick();
  REQUIRE(h.server->board().all().size() == 1);
  const std::uint32_t id = h.server->board().all().begin()->first;
  const auto theirs = h.last<proto::GroupState>(b1.peer);
  REQUIRE(theirs);
  b2.send(proto::BoardJoin{id, 1, true, theirs->group_id});
  CHECK(told(h, b2, "Only your group's leader can ask for the group."));
  b1.send(proto::BoardJoin{id, 1, true, 0});  // chosen while still alone: that is not for the whole group
  CHECK(told(h, b1, "Your own group is not what it was."));
  CHECK(h.server->board().asks_on(id).empty());
  b1.send(proto::BoardJoin{id, 1, true, theirs->group_id});
  const auto inv = h.last<proto::SocialInvite>(a1.peer);
  REQUIRE(inv);
  CHECK(inv->kind == 5);
  a1.send(proto::BoardAnswer{inv->ask_id, true});
  h.tick(5);
  REQUIRE(h.server->raids().all().size() == 1);
  const auto rs = h.last<proto::RaidState>(b2.peer);
  REQUIRE(rs);
  CHECK(rs->leader == "Ravel");
  CHECK(rs->members.size() == 4);
  a1.send(proto::BoardOpen{true});
  REQUIRE(board_of(h, a1).notices.size() == 1);
  CHECK(board_of(h, a1).notices[0].raid_groups == 2);
}

TEST_CASE("the board over the wire: who asks, asks for what they saw", "[board][raid][server]") {
  Harness h;
  Client a1(h), a2(h), b1(h), b2(h), c1(h), c2(h);
  a1.login_and_enter("ra1", "Ravel");
  a2.login_and_enter("ra2", "Rhona", "cleric");
  b1.login_and_enter("rb1", "Borin");
  b2.login_and_enter("rb2", "Brisa", "wizard");
  c1.login_and_enter("rc1", "Corvin");
  c2.login_and_enter("rc2", "Celia", "wizard");
  h.tick(3);
  a1.cmd("invite Rhona");
  a2.cmd("join");
  b1.cmd("invite Brisa");
  b2.cmd("join");
  c1.cmd("invite Celia");
  c2.cmd("join");
  h.tick(5);
  a1.send(posting(NoticeKind::Raid));
  c1.send(proto::BoardOpen{true});
  REQUIRE(board_of(h, c1).notices.size() == 1);
  const auto seen = board_of(h, c1).notices[0];
  const auto own = h.last<proto::GroupState>(c1.peer);
  REQUIRE(own);
  c1.send(proto::BoardJoin{seen.id, seen.rev, true, own->group_id});
  const auto inv = h.last<proto::SocialInvite>(a1.peer);
  REQUIRE(inv);
  CHECK(inv->ask_id != 0);
  // A raid forms and is gone again, all between two ticks.
  a1.cmd("raidinvite Borin");
  b1.cmd("raidaccept");
  REQUIRE(h.server->raids().all().size() == 1);
  b1.cmd("raidleave");
  REQUIRE(h.server->raids().all().empty());
  a1.send(proto::BoardAnswer{inv->ask_id, true});  // it was that raid they asked to join
  CHECK(told(h, a1, "That request no longer stands."));
  CHECK(h.server->raids().all().empty());
  c1.send(proto::BoardJoin{seen.id, seen.rev, true, own->group_id});  // by the notice as it was
  CHECK(told(h, c1, "Look again before you ask."));
  CHECK(h.server->board().asks_on(seen.id).empty());
  const auto now = board_of(h, c1).notices[0];
  CHECK(now.rev != seen.rev);
  c1.send(proto::BoardJoin{seen.id, now.rev, true, own->group_id});
  CHECK(h.server->board().asks_on(seen.id).size() == 1);
}

TEST_CASE("the board: /lfg posts, lists and takes down; a notice goes with its owner's logout", "[board][server]") {
  Harness h;
  Client a(h), b(h);
  a.login_and_enter("alice", "Aldric");
  b.login_and_enter("bobby", "Brenna");
  h.tick(3);
  b.cmd("lfg");
  CHECK(told(h, b, "The group board is empty."));
  a.cmd("lfg anyone for the rats?");
  b.cmd("board");
  CHECK(told(h, b, "Aldric: an undertaking, levels 1 to"));
  CHECK(told(h, b, "anyone for the rats?"));
  a.cmd("lfg off");
  CHECK(h.server->board().all().empty());
  h.tick(60);
  a.cmd("lfg " + std::string(200, 'x'));
  CHECK(told(h, a, "Keep it to"));
  a.cmd("lfg again");
  REQUIRE(h.server->board().all().size() == 1);
  a.send(proto::Logout{});
  CHECK(h.server->board().all().empty());  // at once: they may be back before anyone looks
  h.tick(30);
  CHECK(h.server->board().all().empty());
}

TEST_CASE("a notice stays up as its owner goes to another zone, whose windows start closed", "[board][server]") {
  Harness h;
  {
    Client first(h);
    first.hello();
    REQUIRE(first.tls_login("alice", "password123", true).ok);
    h.server->on_disconnect(first.peer);
  }
  h.db.post([](db::Repository& repo, db::DbWorker&) { REQUIRE(repo.set_account_admin("alice", true) == db::DbStatus::Ok); });
  Client a(h), b(h);
  a.login("alice", "password123", false);
  a.send(proto::CharCreate{"Aldric", "highlander", "warrior", "emberhold", 0, 0});
  h.tick();
  a.send(proto::EnterWorld{h.last<proto::CharCreateResult>(a.peer)->character.id});
  b.login_and_enter("bobby", "Brenna");
  h.tick(3);
  a.send(posting(NoticeKind::Hunting));
  a.send(proto::BoardOpen{true});
  b.send(proto::BoardOpen{true});
  a.cmd("gm tp emberglade");
  h.tick(5);
  REQUIRE(h.last<proto::EnterWorldResult>(a.peer)->zone_change);
  const auto sent = h.received<proto::BoardState>(a.peer).size();
  h.tick(80);
  REQUIRE(h.server->board().all().size() == 1);
  CHECK(board_of(h, b).notices[0].at == h.content.find_zone("emberglade")->name);
  CHECK(h.received<proto::BoardState>(a.peer).size() == sent);
}

TEST_CASE("the heralds of the cities cry the notices to those near, and open the board's talk", "[board][server]") {
  Harness h(200, false, "");
  Client a(h), b(h);
  a.login_and_enter("alice", "Aldric");
  b.login_and_enter("bobby", "Brenna");
  h.tick(3);
  Zone* city = h.server->zone("emberhold");
  REQUIRE(city);
  const NpcEntity* herald = city->herald();
  REQUIRE(herald);
  const auto cries = [&](const Client& c) {
    int n = 0;
    for (const auto& m : h.received<proto::ChatMessage>(c.peer))
      if (m.speaker == herald->id && m.text.find("Aldric") != std::string::npos) ++n;
    return n;
  };
  EntityId near = 0;
  EntityId far = 0;
  city->for_each_player([&](const PlayerEntity& p) { (p.name == "Brenna" ? near : far) = p.id; });
  city->find(near)->pos = {herald->pos.x + 3.0f, herald->pos.y, herald->pos.z};
  city->find(far)->pos = {herald->pos.x + 60.0f, herald->pos.y, herald->pos.z};
  h.tick(20 * 10);
  CHECK(cries(b) == 0);  // nothing on the board
  a.send(posting(NoticeKind::Hunting, 1, 60, "", "emberglade"));
  h.tick(20 * 5);
  CHECK(cries(b) == 1);
  CHECK(cries(a) == 0);  // too far off
  h.tick(20 * 200);
  CHECK(cries(b) >= 2);
  CHECK(cries(b) <= 5);
  // Someone who ignores the one it is about hears nothing of it.
  b.cmd("ignore Aldric");
  const int before = cries(b);
  h.tick(20 * 200);
  CHECK(cries(b) == before);
  b.send(proto::NpcTalk{herald->id});
  h.tick();
  const auto lines = h.received<proto::ChatMessage>(b.peer);
  CHECK(std::any_of(lines.begin(), lines.end(), [&](const auto& m) { return m.speaker == herald->id && m.text == herald->def->greeting; }));
}

TEST_CASE("hostile board traffic never crashes the server", "[board][server][fuzz]") {
  Harness h;
  Client a(h), b(h), c(h);
  a.login_and_enter("alice", "Aldric");
  b.login_and_enter("bobby", "Brenna");
  c.login_and_enter("corvy", "Corvin");
  std::mt19937 rng(64);
  const std::vector<std::string> zones{"", "emberglade", "nowhere", "../x"};
  const std::vector<std::string> words{"lfg", "lfg off", "lfg x", "board", "letin Brenna", "turnaway Aldric", "letin", "disband", "invite Corvin", "join",
                                       "raidinvite Brenna", "raidaccept", "raidleave", "makeleader Brenna"};
  for (int i = 0; i < 4000; ++i) {
    Client& who = i % 3 == 0 ? a : i % 3 == 1 ? b : c;
    switch (rng() % 6) {
      case 0: who.send(proto::BoardOpen{rng() % 2 == 0}); break;
      case 1: who.send(posting(static_cast<NoticeKind>(rng() % 8), static_cast<int>(rng() % 70), static_cast<int>(rng() % 256), std::string(rng() % 160, 'w'), zones[rng() % zones.size()], static_cast<int>(rng() % 20))); break;
      case 2: who.send(proto::BoardTakeDown{}); break;
      case 3: who.send(proto::BoardJoin{static_cast<std::uint32_t>(rng() % 40), static_cast<std::uint32_t>(rng() % 8 == 0 ? rng() : 1), rng() % 4 != 0, static_cast<std::uint32_t>(rng() % 5)}); break;
      case 4: who.send(proto::BoardAnswer{static_cast<std::uint32_t>(rng() % 60), rng() % 3 != 0}); break;
      default: who.cmd(words[rng() % words.size()]); break;
    }
    if (i % 4 == 0) {
      h.now += 1.0;
      h.tick();
    }
  }
  h.tick(40);
  for (const Client* x : {&a, &b, &c}) CHECK_FALSE(h.transport.disconnecting.contains(x->peer));
}
