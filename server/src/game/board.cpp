#include "game/board.hpp"

#include <algorithm>

namespace ef::game {

namespace {

bool same_name(const std::string& a, const std::string& b) {
  const auto low = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [&](char x, char y) { return low(x) == low(y); });
}

}  // namespace

const char* notice_kind_text(NoticeKind k) {
  switch (k) {
    case NoticeKind::Hunting: return "hunting";
    case NoticeKind::Quests: return "quests";
    case NoticeKind::Contract: return "a contract";
    case NoticeKind::Dungeon: return "a dungeon";
    case NoticeKind::Raid: return "a raid";
    case NoticeKind::Other: return "an undertaking";
  }
  return "an undertaking";
}

const char* board_error_text(BoardError e) {
  switch (e) {
    case BoardError::Ok: return "";
    case BoardError::NotLeader: return "Only your group's leader can post for it.";
    case BoardError::NotRaidLeader: return "Only the raid's leader can post for the raid.";
    case BoardError::RaidNeedsGroup: return "Raids are made of whole groups: form one first, then post for a raid.";
    case BoardError::Full: return "There is no room for anyone else.";
    case BoardError::BadNotice: return "That notice cannot go up as it is. Check its levels and its place.";
    case BoardError::BoardFull: return "The board is full. Try again a little later.";
    case BoardError::NoNotice: return "That notice is no longer on the board.";
    case BoardError::OwnNotice: return "That is your own notice.";
    case BoardError::WrongLevel: return "That notice is for other levels than yours.";
    case BoardError::Grouped: return "You are in a group. Leave it before you ask to join another.";
    case BoardError::NotYourGroup: return "Only your group's leader can ask for the group.";
    case BoardError::InRaid: return "Your group is in a raid already.";
    case BoardError::NoRoom: return "Their own group is full, but the raid has room: bring a group of yours.";
    case BoardError::AlreadyAsked: return "You have asked already. They have yet to answer.";
    case BoardError::TooManyAsks: return "Too many are waiting for an answer already. Try again in a moment.";
    case BoardError::RaidFull: return "The raid has no room for another group.";
    case BoardError::WholeGroups: return "They lead the raid, but no group of their own: only whole groups can join them.";
    case BoardError::Changed: return "That notice is not what it was when you saw it. Look again before you ask.";
    case BoardError::SelfChanged: return "Your own group is not what it was. Look again before you ask.";
    case BoardError::AskGone: return "That request no longer stands.";
    case BoardError::NoAsk: return "Nobody of that name is asking to join you.";
  }
  return "";
}

BoardError BoardRegistry::may_post(const GroupRegistry& groups, const RaidRegistry& raids, std::int64_t who, NoticeKind kind) {
  const Group* g = groups.group_of(who);
  if (kind == NoticeKind::Raid) {
    if (!g) return BoardError::RaidNeedsGroup;
    if (const Raid* r = raids.raid_of_group(g->id)) {
      if (r->leader != who) return BoardError::NotRaidLeader;
    } else if (g->leader != who) {
      return BoardError::NotLeader;
    }
  } else if (g && g->leader != who) {
    return BoardError::NotLeader;
  }
  return has_room(groups, raids, who, kind) ? BoardError::Ok : BoardError::Full;
}

bool BoardRegistry::has_room(const GroupRegistry& groups, const RaidRegistry& raids, std::int64_t owner, NoticeKind kind) {
  const Group* g = groups.group_of(owner);
  if (!g) return true;
  if (g->leader == owner && static_cast<int>(g->members.size()) < groups.max_members()) return true;  // (only a group's leader takes anyone in)
  if (kind != NoticeKind::Raid) return false;
  const Raid* r = raids.raid_of_group(g->id);
  return !r || static_cast<int>(r->groups.size()) < raids.max_groups();
}

BoardError BoardRegistry::room_for(const GroupRegistry& groups, const RaidRegistry& raids, const Notice& n, bool whole_group) {
  const Group* theirs = groups.group_of(n.owner);
  if (!theirs) return BoardError::Ok;
  if (whole_group) {
    const Raid* r = raids.raid_of_group(theirs->id);
    return r && static_cast<int>(r->groups.size()) >= raids.max_groups() ? BoardError::RaidFull : BoardError::Ok;
  }
  if (theirs->leader != n.owner) return BoardError::WholeGroups;
  if (static_cast<int>(theirs->members.size()) < groups.max_members()) return BoardError::Ok;
  return n.kind == NoticeKind::Raid ? BoardError::NoRoom : BoardError::Full;
}

BoardError BoardRegistry::post(const GroupRegistry& groups, const RaidRegistry& raids, Notice n, double now, bool* fresh) {
  if (fresh) *fresh = false;
  if (static_cast<std::uint8_t>(n.kind) >= kNoticeKinds || n.min_level < 1 || n.max_level > max_level_ || n.min_level > n.max_level ||
      (n.roles & ~kBoardAllRoles) != 0 || n.text.size() > static_cast<std::size_t>(rules_.text_max) || n.owner == 0)
    return BoardError::BadNotice;
  if (const BoardError e = may_post(groups, raids, n.owner, n.kind); e != BoardError::Ok) return e;
  const Group* g = groups.group_of(n.owner);
  n.group = g ? g->id : 0;
  const Raid* r = g ? raids.raid_of_group(g->id) : nullptr;
  n.raid = r ? r->id : 0;
  n.posted_at = now;
  n.expires_at = now + static_cast<double>(rules_.notice_seconds);
  for (auto& [id, old] : notices_)
    if (old.owner == n.owner) {
      n.id = id;
      // Those who asked did so for what it said: a raid takes groups, anything else does not.
      n.rev = old.rev;
      if ((old.kind == NoticeKind::Raid) != (n.kind == NoticeKind::Raid)) {
        ++n.rev;
        std::erase_if(asks_, [&](const BoardAsk& a) { return a.notice == n.id; });
      }
      old = std::move(n);
      ++version_;
      return BoardError::Ok;
    }
  if (notices_.size() >= kMostNotices) return BoardError::BoardFull;
  while (next_id_ == 0 || notices_.contains(next_id_)) ++next_id_;
  n.id = next_id_++;
  const std::uint32_t id = n.id;
  notices_.emplace(id, std::move(n));
  ++version_;
  if (fresh) *fresh = true;
  return BoardError::Ok;
}

void BoardRegistry::drop(std::uint32_t id) {
  std::erase_if(asks_, [&](const BoardAsk& a) { return a.notice == id; });
  notices_.erase(id);
  ++version_;
}

bool BoardRegistry::take_down(std::int64_t owner) {
  const Notice* n = of(owner);
  if (!n) return false;
  drop(n->id);
  return true;
}

BoardError BoardRegistry::ask(const GroupRegistry& groups, const RaidRegistry& raids, std::uint32_t notice, std::int64_t who, const std::string& name, int level,
                              double now) {
  const Notice* n = find(notice);
  if (!n) return BoardError::NoNotice;
  if (n->owner == who) return BoardError::OwnNotice;
  const Group* mine = groups.group_of(who);
  const Group* theirs = groups.group_of(n->owner);
  if (mine) {
    if (theirs && theirs->id == mine->id) return BoardError::OwnNotice;
    if (n->kind != NoticeKind::Raid) return BoardError::Grouped;
    if (mine->leader != who) return BoardError::NotYourGroup;
    if (raids.raid_of_group(mine->id)) return BoardError::InRaid;
  }
  if (const BoardError e = room_for(groups, raids, *n, mine != nullptr); e != BoardError::Ok) return e;
  if (level < n->min_level || level > n->max_level) return BoardError::WrongLevel;
  if (asked(who, notice)) return BoardError::AlreadyAsked;
  const auto out = std::count_if(asks_.begin(), asks_.end(), [&](const BoardAsk& a) { return a.who == who; });
  if (out >= kMostAsksOut || asks_on(notice).size() >= kMostAsks) return BoardError::TooManyAsks;
  if (next_ask_ == 0) ++next_ask_;
  asks_.push_back({next_ask_++, notice, who, name, mine ? mine->id : 0, n->raid, n->group, now + static_cast<double>(rules_.ask_seconds)});
  ++version_;
  return BoardError::Ok;
}

bool BoardRegistry::withdraw(std::int64_t who, std::uint32_t notice) {
  const auto gone = std::erase_if(asks_, [&](const BoardAsk& a) { return a.who == who && a.notice == notice; });
  if (gone > 0) ++version_;
  return gone > 0;
}

BoardError BoardRegistry::answer(std::int64_t owner, const std::string& name, BoardAsk& out) {
  const Notice* n = of(owner);
  if (!n) return BoardError::NoAsk;
  const auto it = std::find_if(asks_.begin(), asks_.end(), [&](const BoardAsk& a) { return a.notice == n->id && same_name(a.who_name, name); });
  if (it == asks_.end()) return BoardError::NoAsk;
  out = *it;
  asks_.erase(it);
  ++version_;
  return BoardError::Ok;
}

BoardError BoardRegistry::answer(std::int64_t owner, std::uint32_t ask, BoardAsk& out) {
  const Notice* n = of(owner);
  const auto it = std::find_if(asks_.begin(), asks_.end(), [&](const BoardAsk& a) { return n && a.id == ask && a.notice == n->id; });
  if (it == asks_.end()) return BoardError::AskGone;
  out = *it;
  asks_.erase(it);
  ++version_;
  return BoardError::Ok;
}

void BoardRegistry::drop_asks_if(const std::function<bool(const Notice&, const BoardAsk&)>& unwanted) {
  const auto gone = std::erase_if(asks_, [&](const BoardAsk& a) {
    const Notice* n = find(a.notice);
    return !n || unwanted(*n, a);
  });
  if (gone > 0) ++version_;
}

void BoardRegistry::drop_asks_of(std::int64_t who) {
  if (std::erase_if(asks_, [&](const BoardAsk& a) { return a.who == who; }) > 0) ++version_;
}

std::vector<BoardDrop> BoardRegistry::reconcile(const GroupRegistry& groups, const RaidRegistry& raids, const std::function<bool(std::int64_t)>& online, double now) {
  std::vector<BoardDrop> gone;
  std::vector<std::uint32_t> ids;
  ids.reserve(notices_.size());
  for (const auto& [id, n] : notices_) ids.push_back(id);
  for (const std::uint32_t id : ids) {
    Notice& n = notices_.at(id);
    const auto take = [&](const char* why) {
      gone.push_back({n, why});
      drop(id);
    };
    if (now >= n.expires_at) {
      take("Your notice has been up long enough, and comes off the board. Post it again if you still want company.");
      continue;
    }
    const std::uint32_t was_raid = n.raid;
    const std::uint32_t was_group = n.group;
    // Whose it is now: the leader of the group (or raid) it was posted for, if that still stands.
    const Group* g = n.group != 0 ? groups.find(n.group) : nullptr;
    const Raid* standing = n.kind == NoticeKind::Raid && n.raid != 0 ? raids.find(n.raid) : nullptr;  // (its poster's group may have left it)
    if (g || standing) {
      const Raid* r = standing ? standing : n.kind == NoticeKind::Raid ? raids.raid_of_group(g->id) : nullptr;
      const std::int64_t lead = r ? r->leader : g->leader;
      if (r && r->id != n.raid) {
        if (r->leader != n.owner) {  // they have joined someone else's raid
          take("You have found company: your notice comes off the board.");
          continue;
        }
        n.raid = r->id;
      } else if (!r) {
        n.raid = 0;
      }
      if (lead != n.owner) {
        const Group* theirs = groups.group_of(lead);
        const GroupMemberRef* m = theirs ? theirs->member(lead) : nullptr;
        if (!m || of(lead)) {  // (they have one of their own up)
          take("");
          continue;
        }
        n.owner = lead;
        n.owner_name = m->name;
        n.text.clear();  // the words were another's: not theirs to be shown as saying, nor for those who ignore the one who did
        n.group = theirs->id;
        ++version_;
      }
    } else {
      // Posted by someone on their own (or their group is no more): theirs still, unless they have joined another's.
      const Group* now_in = groups.group_of(n.owner);
      if (now_in && now_in->leader != n.owner) {
        take("You have found company: your notice comes off the board.");
        continue;
      }
      if (!now_in && n.kind == NoticeKind::Raid) {
        take("Your group is no more: the raid's notice comes off the board.");
        continue;
      }
      const std::uint32_t grp = now_in ? now_in->id : 0;
      if (grp != n.group) {
        n.group = grp;
        ++version_;
      }
      n.raid = 0;  // (gone with its groups)
    }
    const bool for_raid = n.kind == NoticeKind::Raid;
    if (!for_raid) {
      const Raid* in = n.group != 0 ? raids.raid_of_group(n.group) : nullptr;
      n.raid = in ? in->id : 0;
    }
    if (n.raid != was_raid) ++version_;
    // A raid yet to be formed, or a group, is what was asked for once it is there. A raid nobody mentioned is not.
    if (((was_raid != 0 || !for_raid) && n.raid != was_raid) || (was_group != 0 && n.group != was_group)) {
      ++n.rev;
      ++version_;
    }
    if (!online(n.owner)) {
      take("");
      continue;
    }
    if (!has_room(groups, raids, n.owner, n.kind))
      take(n.kind == NoticeKind::Raid ? "The raid is full: its notice comes off the board." : "Your group is full: its notice comes off the board.");
  }
  const auto before = asks_.size();
  // They asked to join the raid as it stood: a yes does not put them into another. One yet to be formed is theirs once it is.
  // The same goes for the group of one who asks alone.
  for (BoardAsk& a : asks_)
    if (const Notice* n = find(a.notice)) {
      if (a.raid == 0 && n->kind == NoticeKind::Raid) a.raid = n->raid;
      if (a.into == 0) a.into = n->group;
    }
  std::erase_if(asks_, [&](const BoardAsk& a) {
    if (now >= a.expires_at || !notices_.contains(a.notice) || !online(a.who)) return true;
    const Notice& n = notices_.at(a.notice);
    if (a.raid != n.raid || (a.group == 0 && a.into != n.group) || room_for(groups, raids, n, a.group != 0) != BoardError::Ok) return true;
    const Group* g = groups.group_of(a.who);
    if (a.group == 0) return g != nullptr;  // they have found company
    return !g || g->id != a.group || g->leader != a.who || raids.raid_of_group(g->id) != nullptr;
  });
  if (asks_.size() != before) ++version_;
  return gone;
}

const Notice* BoardRegistry::find(std::uint32_t id) const {
  const auto it = notices_.find(id);
  return it == notices_.end() ? nullptr : &it->second;
}

const Notice* BoardRegistry::of(std::int64_t owner) const {
  const auto it = std::find_if(notices_.begin(), notices_.end(), [&](const auto& kv) { return kv.second.owner == owner; });
  return it == notices_.end() ? nullptr : &it->second;
}

std::vector<const BoardAsk*> BoardRegistry::asks_on(std::uint32_t notice) const {
  std::vector<const BoardAsk*> out;
  for (const auto& a : asks_)
    if (a.notice == notice) out.push_back(&a);
  return out;
}

const BoardAsk* BoardRegistry::find_ask(std::uint32_t id) const {
  const auto it = std::find_if(asks_.begin(), asks_.end(), [&](const BoardAsk& a) { return a.id == id; });
  return it == asks_.end() ? nullptr : &*it;
}

bool BoardRegistry::asked(std::int64_t who, std::uint32_t notice) const {
  return std::any_of(asks_.begin(), asks_.end(), [&](const BoardAsk& a) { return a.who == who && a.notice == notice; });
}

std::string notice_summary(const Notice& n, const std::string& place) {
  std::string s = notice_kind_text(n.kind);
  if (!place.empty()) s += " in " + place;
  s += n.min_level == n.max_level ? ", level " + std::to_string(n.min_level) : ", levels " + std::to_string(n.min_level) + " to " + std::to_string(n.max_level);
  return s;
}

std::uint8_t board_roles_of(const BoardRules& r, const std::string& class_id) {
  std::uint8_t bits = 0;
  for (std::size_t i = 0; i < kBoardRoles; ++i)
    if (std::find(r.roles[i].begin(), r.roles[i].end(), class_id) != r.roles[i].end()) bits = static_cast<std::uint8_t>(bits | (1u << i));
  return bits;
}

std::string board_roles_text(std::uint8_t roles) {
  std::string s;
  for (std::size_t i = 0; i < kBoardRoles; ++i)
    if ((roles & (1u << i)) != 0) s += (s.empty() ? "" : ", ") + std::string(kBoardRoleNames[i]);
  return s;
}

bool notice_fits(const Notice& n, const BoardRules& r, int level, const std::string& class_id) {
  return level >= n.min_level && level <= n.max_level && (n.roles == 0 || (n.roles & board_roles_of(r, class_id)) != 0);
}

}  // namespace ef::game
