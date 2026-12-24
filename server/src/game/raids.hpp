// Raids (Phase 14), pure and unit-tested: several groups joined into one force for the raid dungeons.
// A raid is made of whole groups (up to SocialRules::raid_max_groups); a player is in a raid through
// their group, so joining or leaving a group in a raid joins or leaves the raid. Invitations go from the
// raid leader (or a group leader founding a raid) to the leader of another group, whose whole group
// joins. The raid leader is a character in one of its groups; when they leave, go offline or their
// group goes, the lead passes to the first member online (reconcile). A raid of one group dissolves.
// The game server owns one registry beside the groups and saves every raid, so raids survive restarts.
#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "game/groups.hpp"

namespace ef::game {

// How a raid's kills are looted. Wire values (RaidState.loot_rule, /raidloot).
enum class RaidLoot : std::uint8_t {
  Master = 0,     // the raid leader takes every item and hands each to a raider who was at the kill
  NeedGreed = 1,  // everyone at the kill rolls need before greed, as a group does
};

// Phase 15: a marked target (a mob in one zone) for the raid to focus on.
struct RaidMark {
  std::string zone;
  std::uint32_t entity = 0;  // 0 = unmarked
};
inline constexpr int kRaidMarks = 3;
// Phase 20: main tanks 1..3, in the order the raid falls back on them.
inline constexpr int kRaidTanks = 3;

struct Raid {
  std::uint32_t id = 0;
  std::int64_t leader = 0;
  std::vector<std::uint32_t> groups;  // in joining order (group 1 first)
  RaidLoot loot = RaidLoot::Master;
  // Phase 15: the main assist (0 = none), whom `/assist` with no name follows; saved with the raid.
  std::int64_t assist = 0;
  // Phase 20: main tanks 1..3 (index 0..2; 0 = an empty slot) and the puller (0 = none); saved with the raid.
  std::array<std::int64_t, kRaidTanks> tanks{};
  std::int64_t puller = 0;
  // Phase 15: marks 1..3 (index 0..2), set by the leader, main assist or a main tank (Phase 20); not saved
  // (they name entities).
  std::array<RaidMark, kRaidMarks> marks{};
  bool has_group(std::uint32_t g) const;
};

enum class RaidError : std::uint8_t {
  Ok,
  NotInGroup,        // you are not in a group (raids are made of groups)
  NotGroupLeader,    // only a group leader can do that (invite to found a raid, take the group out)
  NotInRaid,         // you are not in a raid
  NotRaidLeader,     // only the raid leader can do that
  Full,              // the raid already has the most groups
  TargetNotGrouped,  // they are not in a group
  TargetNotLeader,   // invite their group's leader instead
  TargetInRaid,      // their group is already in a raid
  SameGroup,         // they are in your own group
  AlreadyInvited,    // they are considering another raid invitation
  NoInvite,          // nothing to accept, or it is no longer good
  NotMember,         // they are not in your raid
  TargetOffline,     // the lead cannot go to someone offline
  NotMarker,         // Phase 15: only the raid leader, main assist or a main tank marks targets
  BadMark,           // Phase 15: marks are numbered 1..3
  BadTankSlot,       // Phase 20: main tanks are numbered 1..3
  TanksFull,         // Phase 20: all three main tank slots are taken
};

const char* raid_error_text(RaidError e);

struct RaidInvite {
  std::int64_t from = 0;
  std::string from_name;
  double expires_at = 0.0;
  std::uint32_t raid = 0;   // the raid it invites to (0 = founding one with the inviter's group)
  std::uint32_t group = 0;  // the group invited: its leader must still lead it to accept
};

// What a change touched: every group whose view of the raid changed (before and after), so the game
// server can refresh their members.
struct RaidChange {
  RaidError error = RaidError::Ok;
  std::uint32_t raid = 0;               // the raid involved (0 if it is gone)
  std::vector<std::uint32_t> groups;    // groups to refresh, including any that left
  bool disbanded = false;
  std::uint32_t gone = 0;               // a raid that dissolved (to forget it in the database)
  bool new_leader = false;              // Phase 20: reconcile passed the lead on (announce it only then)
  bool ok() const { return error == RaidError::Ok; }
  std::uint32_t id() const { return raid != 0 ? raid : gone; }
};

class RaidRegistry {
 public:
  // A raid always has room for two groups (a smaller limit could never form one).
  explicit RaidRegistry(int max_groups = 12) : max_(max_groups < 2 ? 2 : max_groups) {}

  // `from` invites the leader of another group. `from` must be the raid leader, or (not in a raid) the
  // leader of their group, which founds the raid on acceptance with `from` as its leader.
  RaidChange invite(const GroupRegistry& groups, std::int64_t from, const std::string& from_name, std::int64_t to, double expires_at);
  // `who`'s group joins the inviter's raid (founding it if needed). An invitation past its deadline
  // (`expires_at` at or before `now`) is gone, even before the periodic expiry removes it.
  RaidChange accept(const GroupRegistry& groups, std::int64_t who, double now);
  // Phase 64: `who` asked to bring the group they lead to `lead`'s raid (or to found one with their group), and has been
  // told yes: as an invitation accepted at once. One that `who` had waiting from anyone else is dropped.
  RaidChange admit(const GroupRegistry& groups, std::int64_t lead, const std::string& lead_name, std::int64_t who, double now);
  // Drops the invitation; returns the inviter (0 if there was none).
  std::int64_t decline(std::int64_t who);
  // A group leader takes their group out of the raid.
  RaidChange leave(const GroupRegistry& groups, std::int64_t who);
  // The raid leader removes a group (not their own: they disband or leave instead).
  RaidChange kick(const GroupRegistry& groups, std::int64_t leader, std::uint32_t group);
  RaidChange make_leader(const GroupRegistry& groups, std::int64_t leader, std::int64_t target);
  RaidChange set_loot(const GroupRegistry& groups, std::int64_t leader, RaidLoot loot);
  RaidChange disband(const GroupRegistry& groups, std::int64_t leader);
  // Phase 15: the raid leader names the main assist (a member; 0 clears it).
  RaidChange set_assist(const GroupRegistry& groups, std::int64_t leader, std::int64_t target);
  // Phase 20: the raid leader puts `target` (a member) in main tank slot `slot` (1..3); 0 clears that slot.
  // Slot 0 means the first free slot. Someone already in another slot moves to this one.
  RaidChange set_tank(const GroupRegistry& groups, std::int64_t leader, int slot, std::int64_t target);
  // Phase 20: the raid leader clears every main tank slot.
  RaidChange clear_tanks(const GroupRegistry& groups, std::int64_t leader);
  // Phase 20: the raid leader names the puller (a member; 0 clears it).
  RaidChange set_puller(const GroupRegistry& groups, std::int64_t leader, std::int64_t target);
  // Phase 15: the raid leader, main assist or (Phase 20) a main tank puts mark `slot` (1..3) on `entity` in `zone` (0 clears it).
  // A target already carrying another mark moves to this one.
  RaidChange set_mark(const GroupRegistry& groups, std::int64_t who, int slot, const std::string& zone, std::uint32_t entity);
  // Phase 15: clears every mark (the raid leader, main assist or a main tank).
  RaidChange clear_marks(const GroupRegistry& groups, std::int64_t who);
  // A zone unloading: every mark in it is dropped (a reloaded zone numbers its entities afresh, so an
  // old mark would land on a stranger). Returns how many marks went.
  std::size_t forget_zone_marks(const std::string& zone);
  // Phase 17: marks on one monster that died clear; the raids that changed.
  std::vector<RaidChange> forget_marks_on(const std::string& zone, std::uint32_t entity);
  // After any group change: groups that are gone leave their raid, a leader who is no longer in the raid
  // or is offline hands the lead to the first member online, a main assist, main tank or puller no longer
  // in it is dropped, and a raid left with one group dissolves.
  std::vector<RaidChange> reconcile(const GroupRegistry& groups);
  // Puts back a saved raid. Groups that no longer exist (or are in another raid) are dropped; refused
  // (false) if fewer than two remain, there are more than the maximum, or the id is taken. A leader who
  // is no longer in it is replaced by the first member; a main assist, main tank or puller no longer in it
  // is dropped.
  bool restore(Raid r, const GroupRegistry& groups);
  // Invitations older than `now`, removed (invitee, invitation).
  std::vector<std::pair<std::int64_t, RaidInvite>> expire_invites(double now);
  // A character leaving the world: every invitation to or from them is dropped.
  void drop_invites(std::int64_t who);
  // Drops every invitation that no longer stands: the invitee no longer leads the group invited, or the
  // inviter no longer leads the raid invited to (or, founding one, no longer leads a group outside any
  // raid). Run after every group or raid change, so regaining a lead never revives an old invitation.
  void prune_invites(const GroupRegistry& groups);

  const Raid* raid_of_group(std::uint32_t group) const;
  const Raid* raid_of(const GroupRegistry& groups, std::int64_t char_id) const;
  const Raid* find(std::uint32_t id) const;
  const RaidInvite* invite_for(std::int64_t char_id) const;
  const std::map<std::uint32_t, Raid>& all() const { return raids_; }
  int max_groups() const { return max_; }

  // Every member of the raid's groups, group by group in joining order.
  static std::vector<std::int64_t> members(const Raid& r, const GroupRegistry& groups);

 private:
  Raid* mutable_raid_of_group(std::uint32_t group);
  Raid* marker_raid(const GroupRegistry& groups, std::int64_t who, RaidError& error);
  RaidChange remove_group(Raid& r, std::uint32_t group, const GroupRegistry& groups);
  RaidChange dissolve(Raid& r);
  static std::int64_t first_online(const Raid& r, const GroupRegistry& groups);
  static bool in_raid(const Raid& r, const GroupRegistry& groups, std::int64_t char_id);
  // Clears every role (main assist, main tanks, puller) held by someone no longer in the raid.
  static bool drop_roles_outside(Raid& r, const GroupRegistry& groups);
  Raid* led_raid(const GroupRegistry& groups, std::int64_t leader, RaidError& error);

  int max_;
  std::uint32_t next_id_ = 1;
  std::map<std::uint32_t, Raid> raids_;
  std::map<std::uint32_t, std::uint32_t> raid_of_;  // group id -> raid id
  std::map<std::int64_t, RaidInvite> invites_;      // invitee -> invitation
};

// Phase 20 (PR #14 review): /raidassist, /maintank and /puller take `clear` (any case) where a name goes.
// "=NAME" always means the raider NAME, never the keyword (names are letters only), so the raid window can
// name a raider called Clear who was made before that name was reserved.
bool role_arg_is_clear(std::string_view arg);
std::string_view role_arg_name(std::string_view arg);  // "=Clear" -> "Clear"; anything else as it is

}  // namespace ef::game
