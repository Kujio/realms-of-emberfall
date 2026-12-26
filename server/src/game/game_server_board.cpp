// GameServer, Phase 64: the group board. What may go up, who may ask and who is let in are BoardRegistry's (board.hpp,
// pure); this file shows the board to whoever has it open, tells people what concerns them, and has the cities' heralds
// cry the notices.
#include <algorithm>
#include <chrono>
#include <cmath>

#include "auth/bans.hpp"
#include "auth/names.hpp"
#include "game/game_server.hpp"
#include "net/byte_buffer.hpp"

namespace ef::game {

namespace {

std::int64_t unix_now() {
  return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string put(std::string text, std::string_view hole, const std::string& with) {
  if (const std::size_t at = text.find(hole); at != std::string::npos) text.replace(at, hole.size(), with);
  return text;
}

std::uint16_t whole(double seconds, double per) { return static_cast<std::uint16_t>(std::clamp(std::ceil(seconds / per), 0.0, 65535.0)); }

std::uint8_t small(std::size_t n) { return static_cast<std::uint8_t>(std::min<std::size_t>(n, 255)); }

std::uint8_t level_byte(int level) { return static_cast<std::uint8_t>(std::clamp(level, 1, 255)); }

// SocialInvite.kind (the popup with Accept and Decline).
constexpr double kAskWindow = 60.0;           // Phase 68: in so many seconds...
constexpr int kAskTimes = 3;                  // ... the same notice may be asked at so often
constexpr std::uint8_t kInviteAsk = 4;       // someone asks to join you
constexpr std::uint8_t kInviteAskGroup = 5;  // a group's leader asks to bring it to your raid

}  // namespace

bool GameServer::board_action(Session& s, const char* what) {
  if (s.state != State::InWorld) {
    if (s.state != State::CharSelect) violation(s, what);
    return false;
  }
  if (!s.command_limiter.consume(1.0, now_)) {
    system_to(s, "You are sending commands too quickly.");
    return false;
  }
  if (!groups_loaded_ || !raids_loaded_) {
    system_to(s, "Groups and raids are still being restored. Try again in a moment.");
    return false;
  }
  board_reconcile();  // what is asked about is as things stand now
  return true;
}

// Someone either of the two is ignoring is not on the board, as far as the other can tell.
bool GameServer::board_shows(const Session& viewer, const Notice& n) {
  if (n.owner == viewer.char_id) return true;
  const Session* o = in_world_by_char(n.owner);
  return o && !viewer.social.ignores(n.owner_name) && !o->social.ignores(viewer.char_name);
}

void GameServer::board_reconcile() {
  if (board_.all().empty()) return;
  for (const BoardDrop& d : board_.reconcile(groups_, raids_, [this](std::int64_t id) { 
         const Session* o = in_world_by_char(id);
         return o && !o->lingering;  // (Phase 68: nobody is at the other end of one that is only still standing there)
       }, now_))
    if (Session* o = d.why.empty() ? nullptr : in_world_by_char(d.notice.owner)) system_to(*o, d.why);
  // One of the two has come to ignore the other: the ask is off, as if it had lapsed.
  board_.drop_asks_if([this](const Notice& n, const BoardAsk& a) {
    const Session* asker = in_world_by_char(a.who);
    return !asker || asker->lingering || !board_shows(*asker, n);
  });
}

void GameServer::board_tick() {
  if (!groups_loaded_ || !raids_loaded_) return;
  board_reconcile();
  board_close_popups();
  std::erase_if(board_told_, [&](const auto& kv) { return kv.second <= now_; });
  std::erase_if(board_asked_, [&](const auto& kv) { return kv.second.until <= now_; });
  // Those looking at it see it change at once, and what comes of people moving about and time passing a little later.
  const bool changed = board_.version() != board_seen_version_;
  if (changed || now_ >= board_refresh_at_) {
    board_seen_version_ = board_.version();
    board_refresh_at_ = now_ + 3.0;
    for (auto& [peer, s] : sessions_)
      if (s.board_open && s.state == State::InWorld) send_board(s, false);
  }
  heralds_cry();
}

// An ask answered in words, withdrawn or lapsed: whoever has its popup before them need not answer it any more.
void GameServer::board_close_popups() {
  std::erase_if(board_popups_, [this](const auto& kv) {
    const auto& [ask, who] = kv;
    const BoardAsk* a = board_.find_ask(ask);
    const Notice* n = a ? board_.find(a->notice) : nullptr;
    if (n && n->owner == who) return false;
    if (Session* o = in_world_by_char(who)) send(o->peer, proto::SocialInvite{kInviteAsk, "", "", 0, ask});
    return true;
  });
}

void GameServer::send_board(Session& s, bool force) {
  const PlayerEntity* me = player_of(s);
  if (!me) return;
  const BoardRules& R = board_.rules();
  proto::BoardState st;
  const BoardError mine = BoardRegistry::may_post(groups_, raids_, s.char_id, NoticeKind::Hunting);
  const BoardError raid = BoardRegistry::may_post(groups_, raids_, s.char_id, NoticeKind::Raid);
  st.may_post = mine == BoardError::Ok;
  st.may_post_raid = raid == BoardError::Ok;
  if (!st.may_post) st.why_not = board_error_text(mine);
  st.text_max = static_cast<std::uint8_t>(std::clamp(R.text_max, 0, 160));
  const Group* my_group = groups_.group_of(s.char_id);
  for (const auto& [id, n] : board_.all()) {
    if (!board_shows(s, n)) continue;
    Session* o = in_world_by_char(n.owner);
    const PlayerEntity* p = o ? player_of(*o) : nullptr;
    if (!p) continue;
    proto::BoardNotice b;
    b.id = id;
    b.rev = n.rev;
    b.name = n.owner_name;
    b.class_id = p->class_id;
    b.level = level_byte(p->level);
    b.kind = static_cast<std::uint8_t>(n.kind);
    b.zone_id = n.zone;
    if (!n.zone.empty()) b.zone = zone_display(n.zone);
    b.at = zone_display(o->zone_id);
    b.min_level = level_byte(n.min_level);
    b.max_level = level_byte(n.max_level);
    b.roles = n.roles;
    b.text = n.text;
    b.size = 1;
    if (const Group* g = groups_.group_of(n.owner)) {
      b.size = small(g->members.size());
      for (const auto& m : g->members)
        if (m.char_id != n.owner) {
          Session* mate = in_world_by_char(m.char_id);
          const PlayerEntity* q = mate ? player_of(*mate) : nullptr;
          b.others.push_back(q ? q->class_id : m.class_id);  // (else the last known, for those offline)
        }
      if (const Raid* r = raids_.raid_of_group(g->id)) b.raid_groups = small(r->groups.size());
      b.ours = my_group && my_group->id == g->id;
    }
    b.most = small(static_cast<std::size_t>(groups_.max_members()));
    b.minutes = whole(n.expires_at - now_, 60.0);
    b.mine = n.owner == s.char_id;
    b.asked = board_.asked(s.char_id, id);
    b.fits = !b.mine && !b.ours && notice_fits(n, R, me->level, me->class_id);
    st.notices.push_back(std::move(b));
  }
  if (const Notice* n = board_.of(s.char_id))
    for (const BoardAsk* a : board_.asks_on(n->id)) {
      Session* o = in_world_by_char(a->who);
      const PlayerEntity* p = o ? player_of(*o) : nullptr;
      if (!p) continue;
      proto::BoardAsker w;
      w.id = a->id;
      w.name = a->who_name;
      w.class_id = p->class_id;
      w.level = level_byte(p->level);
      if (const Group* g = a->group != 0 ? groups_.find(a->group) : nullptr) w.group_size = small(g->members.size());
      st.asks.push_back(std::move(w));
    }
  proto::encode_packet_into(st, send_buf_);
  const std::uint64_t h = bytes_hash(send_buf_);
  if (!force && h == s.board_hash) return;
  s.board_hash = h;
  transport_.send(s.peer, proto::BoardState::kChannel, send_buf_, true);
}

void GameServer::handle(Session& s, const proto::BoardOpen& m) {
  if (!m.open) {  // (closing it needs no leave)
    s.board_open = false;
    return;
  }
  if (!board_action(s, "board in wrong state")) return;
  s.board_open = true;
  send_board(s, true);
}

void GameServer::handle(Session& s, const proto::BoardPost& m) {
  if (!board_action(s, "board in wrong state")) return;
  if (m.kind >= kNoticeKinds) return system_to(s, board_error_text(BoardError::BadNotice));
  board_post(s, static_cast<NoticeKind>(m.kind), m.zone, m.min_level, m.max_level, m.roles, m.text);
}

void GameServer::board_post(Session& s, NoticeKind kind, const std::string& zone, int min_level, int max_level, std::uint8_t roles, const std::string& raw) {
  // Its words are read by everyone, as chat is: an account that may not speak may not post.
  if (auto mute = auth::mute_notice(s.muted_until, unix_now())) return system_to(s, *mute);
  Notice n;
  n.owner = s.char_id;
  n.owner_name = s.char_name;
  n.kind = kind;
  n.zone = zone;
  n.min_level = min_level;
  n.max_level = max_level;
  n.roles = roles;
  n.text = filter_->clean(auth::sanitize_chat(raw));
  if (!zone.empty() && !content_.find_zone(zone)) return system_to(s, board_error_text(BoardError::BadNotice));
  bool fresh = false;
  if (const BoardError e = board_.post(groups_, raids_, std::move(n), now_, &fresh); e != BoardError::Ok) return system_to(s, board_error_text(e));
  const Notice* up = board_.of(s.char_id);
  if (!up) return;
  system_to(s, std::string(fresh ? "Your notice is on the board: " : "Your notice now says: ") + board_line(*up) + ".");
  if (fresh) board_tell(s, *up);
  board_tick();
}

std::string GameServer::board_line(const Notice& n) const { return notice_summary(n, n.zone.empty() ? std::string() : zone_display(n.zone)); }

// A new notice is told to those it suits who have no company yet (and listen to out-of-character talk).
void GameServer::board_tell(const Session& s, const Notice& n) {
  if (const auto it = board_told_.find(s.char_id); it != board_told_.end() && it->second > now_) return;
  board_told_[s.char_id] = now_ + static_cast<double>(board_.rules().tell_seconds);
  std::string line = "On the group board: " + n.owner_name + " seeks company for " + board_line(n) + ".";
  if (n.roles != 0) line += " Wanted: " + board_roles_text(n.roles) + ".";
  for (auto& [peer, o] : sessions_) {
    if (&o == &s || o.state != State::InWorld || !o.social.hears(ChatChannel::Ooc) || groups_.group_of(o.char_id) || !board_shows(o, n)) continue;
    if (const PlayerEntity* p = player_of(o); p && notice_fits(n, board_.rules(), p->level, p->class_id)) {
      system_to(o, line);
      if (!n.text.empty()) system_to(o, n.owner_name + " writes: \"" + n.text + "\"");  // (a chat line holds 256 bytes)
    }
  }
}

void GameServer::handle(Session& s, const proto::BoardTakeDown&) {
  if (!board_action(s, "board in wrong state")) return;
  board_take_down(s);
}

void GameServer::board_take_down(Session& s) {
  system_to(s, board_.take_down(s.char_id) ? "You take your notice off the board." : "You have no notice on the board.");
  board_tick();
}

void GameServer::handle(Session& s, const proto::BoardJoin& m) {
  if (!board_action(s, "board in wrong state")) return;
  const Notice* n = board_.find(m.notice_id);
  if (!m.ask) {
    if (board_.withdraw(s.char_id, m.notice_id)) system_to(s, "You no longer ask to join" + (n ? " " + n->owner_name : std::string(" them")) + ".");
    return board_tick();
  }
  const PlayerEntity* me = player_of(s);
  if (!me) return;
  if (!n || !board_shows(s, *n)) {
    system_to(s, board_error_text(BoardError::NoNotice));
    return send_board(s, true);
  }
  const Group* mine = groups_.group_of(s.char_id);
  if (m.rev != n->rev || m.group_id != (mine ? mine->id : 0)) {  // not what they saw: neither they nor their group are taken anywhere by it
    system_to(s, board_error_text(m.rev != n->rev ? BoardError::Changed : BoardError::SelfChanged));
    return send_board(s, true);
  }
  // Phase 68: asking, thinking better of it and asking again would put a popup before them each time.
  if (const auto it = board_asked_.find({s.char_id, n->id}); it != board_asked_.end() && it->second.until > now_ && it->second.times >= kAskTimes) {
    system_to(s, "You have asked " + n->owner_name + " often enough for now. Give it a little while.");
    return send_board(s, true);
  }
  if (const BoardError e = board_.ask(groups_, raids_, n->id, s.char_id, s.char_name, me->level, now_); e != BoardError::Ok) {
    system_to(s, board_error_text(e));
    return send_board(s, true);
  }
  BoardAsked& asked = board_asked_[{s.char_id, n->id}];
  if (asked.until <= now_) asked = {now_ + kAskWindow, 0};
  ++asked.times;
  const Group* g = groups_.group_of(s.char_id);
  std::uint32_t ask = 0;
  for (const BoardAsk* a : board_.asks_on(n->id))
    if (a->who == s.char_id) ask = a->id;
  if (Session* o = in_world_by_char(n->owner)) {
    const ClassDef* cl = content_.find_class(me->class_id);
    const std::string who = "level " + std::to_string(me->level) + " " + (cl ? cl->name : me->class_id);
    send(o->peer, proto::SocialInvite{g ? kInviteAskGroup : kInviteAsk, s.char_name, g ? who + ", leading " + std::to_string(g->members.size()) : who,
                                      static_cast<std::uint32_t>(std::lround(static_cast<double>(board_.rules().ask_seconds) * 1000.0)), ask});
    board_popups_[ask] = o->char_id;
    system_to(*o, s.char_name + " (" + who + ") asks to " + (g ? "bring a group of " + std::to_string(g->members.size()) + " to your raid" : "join you") +
                      ". (/letin " + s.char_name + " or /turnaway " + s.char_name + ")");
  }
  system_to(s, "You ask to join " + n->owner_name + ". They will let you know.");
  board_tick();
}

void GameServer::handle(Session& s, const proto::BoardAnswer& m) {
  if (!board_action(s, "board in wrong state")) return;
  BoardAsk a;
  const BoardError found = board_.answer(s.char_id, m.ask_id, a);
  board_answer(s, found, a, m.accept);
}

void GameServer::board_answer(Session& s, BoardError found, const BoardAsk& a, bool accept) {
  if (found != BoardError::Ok) {
    system_to(s, board_error_text(found));
    return board_tick();
  }
  Session* o = in_world_by_char(a.who);
  if (!o) {
    system_to(s, a.who_name + " is no longer in the world.");
    return board_tick();
  }
  if (!accept) {
    system_to(s, "You turn " + a.who_name + " away.");
    system_to(*o, s.char_name + " has no place for you this time.");
    return board_tick();
  }
  if (a.group != 0) {
    const RaidChange c = raids_.admit(groups_, s.char_id, s.char_name, a.who, now_);
    if (!c.ok()) {
      system_to(s, raid_error_text(c.error));
      system_to(*o, "You could not join " + s.char_name + "'s raid after all.");
      return board_tick();
    }
    system_to(*o, s.char_name + " says yes: your group joins the raid.");
    raid_changed(c, a.who_name + "'s group has joined the raid.", a.who);
  } else {
    const GroupChange c = groups_.admit(s.char_id, s.char_name, a.who, a.who_name);
    if (!c.ok()) {
      system_to(s, group_error_text(c.error));
      system_to(*o, "You could not join " + s.char_name + " after all.");
      return board_tick();
    }
    system_to(*o, s.char_name + " says yes: you join the group.");
    group_changed(c, a.who_name + " has joined the group.", a.who);
  }
  board_.drop_asks_of(a.who);
  board_tick();
}

// /lfg: what is up, in words. /lfg off: yours down. /lfg TEXT: a notice for around your own level, wherever.
bool GameServer::board_command(Session& s, const Command& c) {
  const std::string& n = c.name;
  if (n != "lfg" && n != "board" && n != "letin" && n != "turnaway") return false;
  if (!groups_loaded_ || !raids_loaded_) return system_to(s, "Groups and raids are still being restored. Try again in a moment."), true;
  board_reconcile();
  if (n == "letin" || n == "turnaway") {
    if (c.arg(0).empty()) return system_to(s, "Whom? /" + n + " NAME"), true;
    BoardAsk a;
    const BoardError found = board_.answer(s.char_id, c.arg(0), a);
    return board_answer(s, found, a, n == "letin"), true;
  }
  if (c.args.size() == 1 && (c.arg(0) == "off" || c.arg(0) == "OFF")) return board_take_down(s), true;
  if (!c.rest.empty()) {
    const PlayerEntity* me = player_of(s);
    if (!me) return true;
    if (static_cast<int>(c.rest.size()) > board_.rules().text_max) return system_to(s, "Keep it to " + std::to_string(board_.rules().text_max) + " characters."), true;
    const SocialRules& R = content_.social;
    // Everyone who would share experience with them: down to the lowest their own level carries, up to the highest that carries them.
    const auto floor_of = [&R](int level) { return group_level_floor(level, R.group_level_window, R.group_level_fraction); };
    int high = me->level;
    while (high < content_.rules.max_level && floor_of(high + 1) <= me->level) ++high;
    return board_post(s, NoticeKind::Other, "", floor_of(me->level), high, 0, c.rest), true;
  }
  int shown = 0;
  for (const auto& [id, notice] : board_.all())
    if (board_shows(s, notice) && shown < 10) {
      system_to(s, notice.owner_name + ": " + board_line(notice) + "." + (notice.text.empty() ? "" : " \"" + notice.text + "\""));
      ++shown;
    }
  if (shown == 0) system_to(s, "The group board is empty. Post a notice there (N), or with /lfg and a few words.");
  return true;
}

// Each city's herald cries the notices in turn, one every so often, to whoever is there to hear.
void GameServer::heralds_cry() {
  const BoardRules& R = board_.rules();
  if (board_.all().empty() || R.cries.empty()) return;
  for (auto& [zone_id, zone] : zones_) {
    const NpcEntity* h = zone->herald();
    if (!h) continue;
    HeraldTurn& turn = heralds_[zone_id];
    if (now_ < turn.next_at) continue;
    turn.next_at = now_ + 2.0;  // (nobody here to hear it: look again shortly)
    std::vector<EntityId> near;
    zone->players_near(h->pos, content_.social.bark_radius, near);
    if (near.empty()) continue;
    auto it = board_.all().upper_bound(turn.last);
    if (it == board_.all().end()) it = board_.all().begin();
    const Notice& n = it->second;
    std::string text = put(put(R.cries[turn.cried % R.cries.size()], "{what}", board_line(n)), "{name}", n.owner_name);
    if (text.size() > 256) text.resize(256);
    const proto::ChatMessage msg{chat_id(ChatChannel::Say), h->def->name.substr(0, 32), text, h->id};
    bool heard = false;
    for (const EntityId id : near) {
      const PlayerEntity* p = zone->find(id);
      const Session* to = p ? find_session(p->session) : nullptr;
      if (!to || !to->social.hears(ChatChannel::Say) || !board_shows(*to, n)) continue;
      send(to->peer, msg);
      heard = true;
    }
    turn.last = it->first;  // (one that nobody here may see is passed over)
    if (!heard) continue;
    // Not always as long apart (without a dice roll: how long is of no consequence).
    const float spread = static_cast<float>((turn.cried * 7 + n.id * 3) % 10) / 9.0f;
    ++turn.cried;
    turn.next_at = now_ + static_cast<double>(R.cry_min + spread * (R.cry_max - R.cry_min));
  }
}

}  // namespace ef::game
