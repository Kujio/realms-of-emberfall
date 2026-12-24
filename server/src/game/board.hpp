// The group board (Phase 64), pure and unit-tested: notices from players who want company, and who has asked to join
// them. One notice to a player, or to a group (its leader posts it; the lead passing on takes the notice along). A raid's
// notice is its leader's, and is for whole groups as well as single players. Notices live in memory only: they are about
// now, and a restart clears the board. The game server owns one registry beside the groups and the raids.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "game/groups.hpp"
#include "game/raids.hpp"
#include "game/social_types.hpp"

namespace ef::game {

// What the company is wanted for. Wire values (BoardPost.kind).
enum class NoticeKind : std::uint8_t { Hunting = 0, Quests = 1, Contract = 2, Dungeon = 3, Raid = 4, Other = 5 };
inline constexpr std::uint8_t kNoticeKinds = 6;
const char* notice_kind_text(NoticeKind k);  // "hunting", "a dungeon"...

struct Notice {
  std::uint32_t id = 0;
  std::uint32_t rev = 1;    // moves on when joining by it would lead somewhere else: another raid, another group
  std::int64_t owner = 0;
  std::string owner_name;
  std::uint32_t group = 0;  // the owner's group (0 = alone)
  std::uint32_t raid = 0;   // a raid's notice: the raid it stands for (0 = the owner's group has yet to form one); any
                            // other: the raid the owner's group is in, as whoever joins the group is in it too (0 = none)
  NoticeKind kind = NoticeKind::Hunting;
  std::string zone;         // zone id ("" = anywhere)
  int min_level = 1;
  int max_level = 60;
  std::uint8_t roles = 0;   // BoardRole bits wanted (0 = anyone)
  std::string text;
  double posted_at = 0.0;
  double expires_at = 0.0;
};

struct BoardAsk {
  std::uint32_t id = 0;     // an answer is to this ask, not to a later one by the same person
  std::uint32_t notice = 0;
  std::int64_t who = 0;
  std::string who_name;
  std::uint32_t group = 0;  // the group they lead and bring to a raid (0 = just themselves)
  std::uint32_t raid = 0;   // the raid they would be in (0 = a raid's notice: one yet to be formed; any other: none)
  std::uint32_t into = 0;   // asking alone: the group they would be in (0 = one yet to be formed)
  double expires_at = 0.0;
};

enum class BoardError : std::uint8_t {
  Ok,
  NotLeader,      // posting: only the group's leader posts for it
  NotRaidLeader,  // posting for the raid you are in: only its leader does
  RaidNeedsGroup, // a raid's notice is a group leader's
  Full,           // posting: there is no room to fill
  BadNotice,      // levels, kind, roles, place or text out of bounds
  BoardFull,
  NoNotice,       // it is gone, or you have none
  OwnNotice,
  WrongLevel,
  Grouped,        // asking: you are in a group already (and it is not a raid's notice)
  NotYourGroup,   // asking for your group: only its leader does
  InRaid,         // asking: your group is in a raid already
  NoRoom,         // asking: their group is full (a raid may still take your group)
  AlreadyAsked,
  TooManyAsks,    // as many of your asks are waiting as may, or nobody more may ask here
  RaidFull,       // asking for a group: the raid has all the groups it may
  WholeGroups,    // asking alone: the raid's leader does not lead a group of their own to take you into
  NoAsk,          // nobody of that name is asking
  Changed,        // asking: the notice leads somewhere else than when they saw it
  SelfChanged,    // asking: they are no longer alone, or no longer in the group they would have brought
  AskGone,        // the ask that was answered no longer stands
};
const char* board_error_text(BoardError e);

// A notice that came down by itself, and why (told to its owner).
struct BoardDrop {
  Notice notice;
  std::string why;
};

class BoardRegistry {
 public:
  static constexpr std::size_t kMostNotices = 64;  // BoardState.notices
  static constexpr std::size_t kMostAsks = 16;     // waiting on one notice (BoardState.asks)
  static constexpr int kMostAsksOut = 5;           // of one player's, waiting at once

  BoardRegistry(const BoardRules& rules, int max_level) : rules_(rules), max_level_(max_level) {}

  // May `who` post at all, for this? (Ok, or why not.)
  static BoardError may_post(const GroupRegistry& groups, const RaidRegistry& raids, std::int64_t who, NoticeKind kind);
  // Puts up `n` (owner, owner_name, kind, zone, levels, roles and text filled in), or changes the owner's notice, which
  // keeps its id and, unless what it is for changes between a raid and anything else, those who asked.
  // `fresh`: a notice that was not there before.
  BoardError post(const GroupRegistry& groups, const RaidRegistry& raids, Notice n, double now, bool* fresh = nullptr);
  bool take_down(std::int64_t owner);

  // `who` (of `level`) asks to join, alone or, answering a raid's notice, with the group they lead.
  BoardError ask(const GroupRegistry& groups, const RaidRegistry& raids, std::uint32_t notice, std::int64_t who, const std::string& name, int level, double now);
  bool withdraw(std::int64_t who, std::uint32_t notice);
  // The owner answers the one of that name (any case): the ask is taken off the board. NoAsk if there is none.
  BoardError answer(std::int64_t owner, const std::string& name, BoardAsk& out);
  BoardError answer(std::int64_t owner, std::uint32_t ask, BoardAsk& out);  // that very ask; AskGone if it no longer stands
  // Asks that may not stand for a reason of the caller's (people who ignore each other).
  void drop_asks_if(const std::function<bool(const Notice&, const BoardAsk&)>& unwanted);
  // Someone has found company: whatever else they asked for is moot.
  void drop_asks_of(std::int64_t who);

  // Keeps the board in step with the world: notices whose time is up, whose owner is gone, has joined someone else or has
  // no room left come down; a group's or raid's notice follows its leader. Asks that no longer stand go quietly.
  std::vector<BoardDrop> reconcile(const GroupRegistry& groups, const RaidRegistry& raids, const std::function<bool(std::int64_t)>& online, double now);

  const Notice* find(std::uint32_t id) const;
  const Notice* of(std::int64_t owner) const;
  std::vector<const BoardAsk*> asks_on(std::uint32_t notice) const;  // oldest first
  const BoardAsk* find_ask(std::uint32_t id) const;
  bool asked(std::int64_t who, std::uint32_t notice) const;
  const std::map<std::uint32_t, Notice>& all() const { return notices_; }  // oldest first
  // Moves on with every change to notices or asks.
  std::uint64_t version() const { return version_; }
  const BoardRules& rules() const { return rules_; }

 private:
  static bool has_room(const GroupRegistry& groups, const RaidRegistry& raids, std::int64_t owner, NoticeKind kind);
  // Whether the notice's owner could take in one more person, or (`whole_group`) a group.
  static BoardError room_for(const GroupRegistry& groups, const RaidRegistry& raids, const Notice& n, bool whole_group);
  void drop(std::uint32_t id);

  BoardRules rules_;
  int max_level_;
  std::uint32_t next_id_ = 1;
  std::uint32_t next_ask_ = 1;
  std::uint64_t version_ = 1;
  std::map<std::uint32_t, Notice> notices_;
  std::vector<BoardAsk> asks_;
};

// "a dungeon in Rattlebone Warren, levels 8 to 12" (place: the zone's name, "" = anywhere).
std::string notice_summary(const Notice& n, const std::string& place);
// The BoardRole bits a class can take (0 = none listed), and what the bits are called ("tank, healer").
std::uint8_t board_roles_of(const BoardRules& r, const std::string& class_id);
std::string board_roles_text(std::uint8_t roles);
// Whether a notice is for someone of this level and class.
bool notice_fits(const Notice& n, const BoardRules& r, int level, const std::string& class_id);

}  // namespace ef::game
