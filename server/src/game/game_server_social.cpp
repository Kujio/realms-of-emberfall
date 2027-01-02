// GameServer, Phase 7 social systems: chat channels, slash commands, groups, guilds, friends, ignore
// lists and /who. Raids (Phase 14) are in game_server_raids.cpp. Game rules live in chat/groups/guilds/commands (pure); this file routes and persists.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <initializer_list>

#include <spdlog/spdlog.h>

#include "auth/bans.hpp"
#include "auth/names.hpp"
#include "game/game_server.hpp"
#include "net/byte_buffer.hpp"

namespace ef::game {

namespace {

std::string lower(std::string_view s) {
  std::string out(s);
  for (char& c : out)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return out;
}

std::int64_t unix_now() {
  return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::uint8_t pct(int v, int max) {
  if (max <= 0) return 0;
  return static_cast<std::uint8_t>(std::clamp(static_cast<long long>(v) * 100 / max, 0LL, 100LL));
}

std::uint32_t ms(float seconds) { return static_cast<std::uint32_t>(std::lround(static_cast<double>(seconds) * 1000.0)); }

// Each line fits one chat message (ChatMessage.text carries 256 bytes).
const char* const kHelp[] = {
    "Chat: /say /shout /ooc /tell NAME /reply /gsay /rsay /guildsay /emote.",
    "Groups: /invite [NAME] /join /decline /disband /kick NAME /makeleader NAME /lootrule ng|rr; a shared quest: /questaccept /questdecline.",
    "Group board: /board (or N) /lfg WORDS (post a notice) /lfg off /letin NAME /turnaway NAME (who asks to join you).",
    "World events: /events (what is on, and where) /events go (there, from a city).",
    "Delves: /delve (where you are, or how to begin) /delve join | deeper | leave.",
    "Guild halls: /hall (into your guild's, from any city) /hall GUILD (into another's, if its doors are open) /hall leave.",
    "Homes: /home (into your own, from any city) /home NAME (into another's, if they let you in) /home leave.",
    ("Raids (whole groups): /raidinvite [NAME] (a group leader) /raidaccept /raiddecline /raidleave /raidkick NAME /raidleader NAME "
     "/raidloot master|ng /raiddisband /raid /lockouts."),
    ("Raid roles: /raidassist [NAME|clear] /maintank [1-3] [NAME|clear] /puller [NAME|clear] /tmt [1-3] (target a main tank) "
     "/mark [1-3|clear] (the leader, main assist or a main tank)."),
    ("Guilds: /guildcreate NAME /guildinvite [NAME] /guildjoin /guilddecline /guildleave /guildremove NAME /guildpromote NAME "
     "/guilddemote NAME /guildleader NAME /guildmotd [TEXT] /guilddisband /guild."),
    "Social: /friend [NAME] /ignore [NAME] /channel NAME on|off /who [all] [NAME] [CLASS] [RACE] [N-M] [ZONE] [guild NAME].",
    "Other: /assist [NAME] (no name: your target, or the raid's main assist) /title [NAME|off] /helmet [on|off] /loc /time /sit /stand /con /target NAME.",
};

}  // namespace

// ------------------------------------------------------------------------- lookups and plumbing

std::uint64_t GameServer::bytes_hash(const std::vector<std::uint8_t>& b) {
  std::uint64_t h = 1469598103934665603ULL;
  for (const std::uint8_t x : b) h = (h ^ x) * 1099511628211ULL;
  return h | 1ULL;
}

GameServer::Session* GameServer::in_world_by_char(std::int64_t char_id) {
  auto it = online_chars_.find(char_id);
  if (it == online_chars_.end()) return nullptr;
  Session* s = find_session(it->second);
  return s && s->state == State::InWorld && s->char_id == char_id ? s : nullptr;
}

GameServer::Session* GameServer::in_world_by_name(std::string_view name) {
  auto it = online_names_.find(lower(name));
  return it == online_names_.end() ? nullptr : in_world_by_char(it->second);
}

PlayerEntity* GameServer::player_of(Session& s) {
  if (s.state != State::InWorld) return nullptr;
  Zone* z = zone_for(s);
  return z ? z->find(s.entity) : nullptr;
}

std::string GameServer::zone_display(const std::string& zone_id) const {
  const ZoneDef* z = content_.find_zone(zone_id);
  if (const auto it = delve_defs_.find(zone_id); !z && it != delve_defs_.end()) z = it->second.get();  // Phase 66
  if (const HallCopy* hall = z ? nullptr : hall_copy(zone_id)) z = hall->def.get();  // Phase 77
  return z ? z->name : zone_id;
}

void GameServer::system_to(Session& s, const std::string& text) { send(s.peer, proto::ChatMessage{chat_id(ChatChannel::System), "", text}); }

void GameServer::send_chat(const Session& to, ChatChannel channel, const std::string& from, const std::string& text) {
  send(to.peer, proto::ChatMessage{chat_id(channel), from, text});
}

std::string GameServer::name_or_target(Session& s, const Command& c, std::size_t arg) {
  if (c.args.size() > arg && !c.args[arg].empty()) return c.args[arg];
  PlayerEntity* p = player_of(s);
  Zone* z = zone_for(s);
  if (!p || !z || p->target == 0 || p->target == p->id) return {};
  if (const PlayerEntity* t = z->find(p->target)) return t->name;
  return {};
}

void GameServer::on_world_enter_social(Session& s) {
  online_chars_[s.char_id] = s.peer;
  online_names_[lower(s.char_name)] = s.char_id;
  s.group_hash = 0;
  home_friends(s);  // Phase 86
  if (auto note = auth::mute_notice(s.muted_until, unix_now())) system_to(s, *note);
  if (Guild* g = guilds_.of(s.char_id)) {
    if (GuildMember* m = g->member(s.char_id); m)
      if (const PlayerEntity* p = player_of(s)) {
        m->level = p->level;
        m->class_id = p->class_id;
      }
    if (!g->motd.empty()) send_chat(s, ChatChannel::Guild, "", "Guild message of the day: " + g->motd);
    guild_dirty(g->id);
  }
  send_guild_info(s);
  send_friends(s);
  notify_friends(s, true);
  // Back in the group they left when they went offline (Phase 12).
  if (groups_.group_of(s.char_id)) {
    const GroupChange c = groups_.come_online(s.char_id, s.char_name);
    if (const PlayerEntity* p = player_of(s)) groups_.set_member_info(s.char_id, p->class_id, p->level);
    if (c.ok()) {
      system_to(s, "You are back with your group.");
      group_changed(c, s.char_name + " is back.", s.char_id);
    }
  }
  send_group_state(s, true);
  // Phase 14: back with the raid their group is in (a leader who was offline may take the lead back
  // only by being handed it; reconcile passes it on if nobody else leads).
  s.raid_hash = 0;
  raids_reconcile();
  send_raid_state(s, true);
}

void GameServer::on_world_leave_social(Session& s) {
  if (content_.social.group_offline_grace_seconds > 0.0f && groups_.group_of(s.char_id)) {
    // Phase 12: they keep their place, offline, for the grace period.
    if (const PlayerEntity* p = player_of(s)) groups_.set_member_info(s.char_id, p->class_id, p->level);
    const GroupChange c = groups_.go_offline(s.char_id, now_);
    if (c.ok()) group_changed(c, s.char_name + " has gone offline.", s.char_id);
  } else {
    const GroupChange c = groups_.remove_character(s.char_id);
    if (!c.touched.empty()) group_changed(c, c.disbanded ? "Your group has disbanded." : s.char_name + " has left the group.", s.char_id);
  }
  raids_.drop_invites(s.char_id);
  raids_reconcile();  // a raid leader going offline hands the lead on
  guilds_.drop_invites_of(s.char_id);
  if (Guild* g = guilds_.of(s.char_id)) {
    if (GuildMember* m = g->member(s.char_id))
      if (const PlayerEntity* p = player_of(s)) m->level = p->level;
    guild_dirty(g->id);
  }
  notify_friends(s, false);
  online_chars_.erase(s.char_id);
  if (auto it = online_names_.find(lower(s.char_name)); it != online_names_.end() && it->second == s.char_id) online_names_.erase(it);
  s.group_hash = 0;
  s.raid_hash = 0;
  s.board_open = false;
  s.board_hash = 0;
  s.events_hash = 0;
  s.reply_to.clear();
  s.guild_pending = false;
  if (groups_loaded_ && raids_loaded_) board_reconcile();  // their notice goes with them, however soon they are back
}

void GameServer::social_tick() {
  // Group writes that failed are tried again, as the groups are now.
  if (!group_write_failed_.empty()) {
    const std::set<std::uint32_t> retry = std::move(group_write_failed_);
    group_write_failed_.clear();
    for (const std::uint32_t id : retry) persist_group(id);
  }
  // Members offline past the grace period leave their groups.
  if (groups_loaded_)
    for (const GroupChange& c : groups_.expire_offline(now_, static_cast<double>(content_.social.group_offline_grace_seconds)))
      group_changed(c, c.disbanded ? "Your group has disbanded." : c.removed_name + " has been offline too long and leaves the group.", c.removed);
  for (const auto& [to, inv] : groups_.expire_invites(now_)) {
    if (Session* t = in_world_by_char(to)) system_to(*t, "The group invitation from " + inv.from_name + " has expired.");
    if (Session* f = in_world_by_char(inv.from)) system_to(*f, "Your group invitation was not answered.");
  }
  for (const auto& [to, inv] : guilds_.expire_invites(now_)) {
    if (Session* t = in_world_by_char(to)) system_to(*t, "The guild invitation from " + inv.from_name + " has expired.");
    if (Session* f = in_world_by_char(inv.from)) system_to(*f, "Your guild invitation was not answered.");
  }
  raid_tick();
  board_tick();
  for (auto& [peer, s] : sessions_) {
    if (s.state != State::InWorld) continue;
    // Only members' bars move; leaving a group sends the empty state at once (group_changed).
    if (groups_.group_of(s.char_id)) send_group_state(s, false);
    if (s.friends_dirty) send_friends(s);
  }
  for (const std::int64_t id : dirty_guilds_)
    if (const Guild* g = guilds_.find(id))
      for (const auto& m : g->members)
        if (Session* ms = in_world_by_char(m.char_id)) send_guild_info(*ms);
  dirty_guilds_.clear();
}

// ------------------------------------------------------------------------- chat

void GameServer::handle(Session& s, const proto::ChatSend& m) {
  if (s.state != State::InWorld) {
    if (s.state != State::CharSelect) violation(s, "chat in wrong state");
    return;
  }
  const auto ch = sendable_channel(m.channel);
  if (!ch) return violation(s, "chat on an unknown channel");
  chat(s, *ch, m.target, m.text);
}

void GameServer::chat(Session& s, ChatChannel ch, const std::string& target, std::string_view raw) {
  if (s.state != State::InWorld) return;
  if (auto mute = auth::mute_notice(s.muted_until, unix_now())) return system_to(s, *mute);
  std::string text = auth::sanitize_chat(raw);
  if (text.empty()) return;
  Session* tell_to = nullptr;
  if (ch == ChatChannel::Tell) {
    if (target.empty()) return system_to(s, "Tell whom? /tell NAME message");
    tell_to = in_world_by_name(target);
    // Someone ignoring you looks offline to you.
    if (!tell_to || tell_to->social.ignores(s.char_name)) return system_to(s, auth::normalize_character_name(target) + " is not online.");
    if (tell_to == &s) return system_to(s, "You mutter to yourself.");
  }
  const Group* group = nullptr;
  const Guild* guild = nullptr;
  const Raid* raid = nullptr;
  if (ch == ChatChannel::Raid) {
    raid = raids_.raid_of(groups_, s.char_id);
    if (!raid) return system_to(s, "You are not in a raid.");
  }
  if (ch == ChatChannel::Group) {
    group = groups_.group_of(s.char_id);
    if (!group) return system_to(s, "You are not in a group.");
  }
  if (ch == ChatChannel::Guild) {
    guild = guilds_.of(s.char_id);
    if (!guild) return system_to(s, "You are not in a guild.");
    const GuildMember* gm = guild->member(s.char_id);
    if (!gm || !guild_allows(content_.social, gm->rank, GuildPerm::Speak)) return system_to(s, "Your guild rank may not speak in guild chat.");
  }
  if (const ChatVerdict v = s.chat.check(ch, text, now_); v != ChatVerdict::Ok) return system_to(s, chat_refusal(v));
  text = filter_->clean(text);
  Zone* zone = zone_for(s);
  const PlayerEntity* me = player_of(s);
  if (!zone || !me) return;

  // Say, shout and emote stay in the speaker's zone, where its entity id means something to the listener: the
  // client floats those lines over the speaker (Phase 38). Other channels reach other zones and carry none.
  const bool local = ch == ChatChannel::Say || ch == ChatChannel::Shout || ch == ChatChannel::Emote;
  const proto::ChatMessage msg{chat_id(ch), s.char_name, text, local ? me->id : EntityId{0}};
  proto::encode_packet_into(msg, send_buf_);
  auto deliver = [&](const Session& to) {
    if (&to != &s && (to.social.ignores(s.char_name) || !to.social.hears(ch))) return;
    transport_.send(to.peer, proto::ChatMessage::kChannel, send_buf_, true);
  };
  switch (ch) {
    case ChatChannel::Say:
    case ChatChannel::Emote: {
      std::vector<EntityId> near;
      zone->players_near(me->pos, ch == ChatChannel::Say ? zone->def().say_radius : content_.social.emote_radius, near);
      for (EntityId id : near)
        if (const PlayerEntity* p = zone->find(id))
          if (const Session* to = find_session(p->session)) deliver(*to);
      break;
    }
    case ChatChannel::Shout:
      for (const auto& [peer, o] : sessions_)
        if (o.state == State::InWorld && o.zone_id == s.zone_id) deliver(o);
      break;
    case ChatChannel::Ooc:
      for (const auto& [peer, o] : sessions_)
        if (o.state == State::InWorld) deliver(o);
      break;
    case ChatChannel::Tell:
      transport_.send(tell_to->peer, proto::ChatMessage::kChannel, send_buf_, true);
      tell_to->reply_to = s.char_name;
      send_chat(s, ChatChannel::TellEcho, tell_to->char_name, text);
      break;
    case ChatChannel::Group:
      for (const auto& m : group->members)
        if (const Session* to = in_world_by_char(m.char_id)) deliver(*to);
      break;
    case ChatChannel::Guild:
      for (const auto& m : guild->members)
        if (const Session* to = in_world_by_char(m.char_id)) deliver(*to);
      break;
    case ChatChannel::Raid:
      for (const std::int64_t cid : RaidRegistry::members(*raid, groups_))
        if (const Session* to = in_world_by_char(cid)) deliver(*to);
      break;
    default:
      return;
  }
  // Tells are private: the log keeps who wrote to whom, not what was said.
  if (ch == ChatChannel::Tell) spdlog::info("[tell] {} -> {} ({} bytes)", s.char_name, tell_to->char_name, text.size());
  else spdlog::info("[{}] {}: {}", channel_name(ch), s.char_name, text);
}

// ------------------------------------------------------------------------- slash commands

void GameServer::handle(Session& s, const proto::SlashCommand& m) {
  if (s.state != State::InWorld) {
    if (s.state != State::CharSelect) violation(s, "command in wrong state");
    return;
  }
  if (!s.command_limiter.consume(1.0, now_)) return system_to(s, "You are sending commands too quickly.");
  const auto c = parse_command(auth::sanitize_chat(m.text));
  if (c) command(s, *c);
}

void GameServer::command(Session& s, const Command& c) {
  const std::string& n = c.name;
  auto is = [&](std::initializer_list<const char*> names) {
    return std::any_of(names.begin(), names.end(), [&](const char* x) { return n == x; });
  };
  // Chat channels typed as commands.
  if (is({"say", "s"})) return chat(s, ChatChannel::Say, "", c.rest);
  if (is({"shout", "sh"})) return chat(s, ChatChannel::Shout, "", c.rest);
  if (is({"ooc"})) return chat(s, ChatChannel::Ooc, "", c.rest);
  if (is({"tell", "t", "msg", "whisper"})) return chat(s, ChatChannel::Tell, c.arg(0), c.rest_after(1));
  if (is({"reply", "r"})) {
    if (s.reply_to.empty()) return system_to(s, "Nobody has sent you a tell to reply to.");
    return chat(s, ChatChannel::Tell, s.reply_to, c.rest);
  }
  if (is({"gsay", "g", "groupsay"})) return chat(s, ChatChannel::Group, "", c.rest);
  if (is({"guildsay", "gu"})) return chat(s, ChatChannel::Guild, "", c.rest);
  if (is({"emote", "em", "me"})) return chat(s, ChatChannel::Emote, "", c.rest);
  // Groups.
  if (is({"invite", "inv"})) return group_invite(s, name_or_target(s, c));
  if (is({"join", "follow"})) return group_accept(s);
  if (is({"decline"})) return group_decline(s);
  if (is({"disband", "leave", "leavegroup"})) return group_leave(s);
  if (is({"kick"})) return group_kick(s, name_or_target(s, c));
  if (is({"makeleader", "ml"})) return group_make_leader(s, name_or_target(s, c));
  if (is({"lootrule"})) {
    const std::string r = lower(c.arg(0));
    if (r == "rr" || r == "roundrobin") return group_loot_rule(s, LootRule::RoundRobin);
    if (r == "ng" || r == "need" || r == "needgreed" || r == "greed") return group_loot_rule(s, LootRule::NeedGreed);
    return system_to(s, "Usage: /lootrule ng (need before greed) | rr (round robin)");
  }
  // Guilds.
  if (is({"guildcreate"})) return guild_create(s, c.rest);
  if (is({"guildinvite", "ginvite"})) return guild_invite(s, name_or_target(s, c));
  if (is({"guildjoin", "gjoin"})) return guild_accept(s);
  if (is({"guilddecline", "gdecline"})) return guild_decline(s);
  if (is({"guildleave", "gleave"})) return guild_leave(s);
  if (is({"guildremove", "gremove", "guildkick"})) return guild_remove(s, name_or_target(s, c));
  if (is({"guildpromote", "gpromote"})) return guild_rank(s, name_or_target(s, c), 1);
  if (is({"guilddemote", "gdemote"})) return guild_rank(s, name_or_target(s, c), -1);
  if (is({"guildleader", "gleader"})) return guild_rank(s, name_or_target(s, c), 0);
  if (is({"guildmotd", "gmotd"})) return guild_motd(s, c.rest);
  if (is({"guilddisband", "gdisband"})) return guild_disband(s);
  if (is({"guild", "guildinfo", "ginfo"})) {
    const Guild* g = guilds_.of(s.char_id);
    if (!g) return system_to(s, "You are not in a guild. Found one with /guildcreate NAME.");
    send_guild_info(s);
    return system_to(s, "<" + g->name + ">: " + std::to_string(g->members.size()) + " members. " +
                            (g->motd.empty() ? std::string("No message of the day.") : "Message of the day: " + g->motd));
  }
  // Friends, ignore, channels, /who, /assist.
  if (is({"friend", "friends"})) return friend_toggle(s, c.arg(0), 0);
  if (is({"addfriend"})) return friend_toggle(s, c.arg(0), 1);
  if (is({"removefriend", "delfriend"})) return friend_toggle(s, c.arg(0), -1);
  if (is({"ignore"})) return ignore_toggle(s, c.arg(0), 0);
  if (is({"unignore"})) return ignore_toggle(s, c.arg(0), -1);
  if (is({"channel", "chan"})) return channel_toggle(s, c);
  if (is({"who"})) return who(s, c);
  if (is({"assist"})) return assist(s, c);
  if (is({"questaccept", "questdecline"})) {  // Phase 60: a group mate's shared quest
    if (Zone* z = zone_for(s)) z->quest_share_answer(s.entity, is({"questaccept"}), *this);
    return;
  }
  if (is({"title", "titles"})) {  // Phase 61
    if (Zone* z = zone_for(s)) z->title_command(s.entity, c.rest, *this);
    return;
  }
  if (is({"helmet", "helm"})) {  // Phase 73
    const std::string want = lower(c.arg(0));
    if (!want.empty() && want != "on" && want != "off") return system_to(s, "Usage: /helmet on|off (whether anyone sees it)");
    return show_helmet(s, want.empty() ? s.social.hide_helmet : want == "on");
  }
  if (is({"time"})) return time_command(s);  // Phase 24
  if (is({"gm"})) return gm_command(s, c);
  if (raid_command(s, c) || board_command(s, c) || events_command(s, c) || delve_command(s, c) || hall_command(s, c) || home_command(s, c)) return;
  if (is({"help", "commands", "?"})) {
    for (const char* line : kHelp) system_to(s, line);
    return;
  }
  system_to(s, "Unknown command /" + n + ". Type /help for a list.");
}

// ------------------------------------------------------------------------- groups

void GameServer::group_invite(Session& s, const std::string& name) {
  if (name.empty()) return system_to(s, "Invite whom? Target a player or /invite NAME.");
  if (!groups_loaded_) return system_to(s, "Groups are still being restored. Try again in a moment.");
  Session* to = in_world_by_name(name);
  if (to && to->lingering) to = nullptr;  // Phase 68: dropped out: nobody to answer it
  if (!to || to->social.ignores(s.char_name)) return system_to(s, auth::normalize_character_name(name) + " is not online.");
  if (to == &s) return system_to(s, group_error_text(GroupError::InviteSelf));
  const GroupChange c = groups_.invite(s.char_id, s.char_name, to->char_id, now_ + static_cast<double>(content_.social.group_invite_seconds));
  if (!c.ok()) {
    if (c.error == GroupError::TargetGrouped) return system_to(s, to->char_name + " is already in a group.");
    return system_to(s, group_error_text(c.error));
  }
  send(to->peer, proto::SocialInvite{0, s.char_name, "", ms(content_.social.group_invite_seconds)});
  system_to(*to, s.char_name + " invites you to join a group. (/join to accept, /decline to refuse)");
  system_to(s, "You invite " + to->char_name + " to join your group.");
}

void GameServer::group_accept(Session& s) {
  const GroupInvite* inv = groups_.invite_for(s.char_id);
  if (!inv) return system_to(s, group_error_text(GroupError::NoInvite));
  Session* from = in_world_by_char(inv->from);
  if (!from) {
    groups_.decline(s.char_id);
    return system_to(s, "Whoever invited you is no longer in the world.");
  }
  const GroupChange c = groups_.accept(s.char_id, s.char_name);
  if (!c.ok()) return system_to(s, group_error_text(c.error));
  const Group* g = groups_.find(c.group);
  const GroupMemberRef* lead = g ? g->member(g->leader) : nullptr;
  system_to(s, "You join " + (lead ? lead->name : from->char_name) + "'s group.");
  group_changed(c, s.char_name + " has joined the group.", s.char_id);
}

void GameServer::group_decline(Session& s) {
  const std::int64_t from = groups_.decline(s.char_id);
  if (from == 0) return system_to(s, group_error_text(GroupError::NoInvite));
  system_to(s, "You decline the invitation.");
  if (Session* f = in_world_by_char(from)) system_to(*f, s.char_name + " declines your invitation.");
}

void GameServer::group_leave(Session& s) {
  const std::set<std::int64_t> group = group_ids(s.char_id);
  const GroupChange c = groups_.leave(s.char_id);
  if (!c.ok()) return system_to(s, group_error_text(c.error));
  delve_forsake(s.char_id, group);
  system_to(s, "You leave the group.");
  group_changed(c, c.disbanded ? "Your group has disbanded." : s.char_name + " has left the group.", s.char_id);
}

void GameServer::group_kick(Session& s, const std::string& name) {
  const Group* g = groups_.group_of(s.char_id);
  if (!g) return system_to(s, group_error_text(GroupError::NotInGroup));
  if (name.empty()) return system_to(s, "Remove whom? /kick NAME");
  std::int64_t target = 0;
  std::string target_name;
  for (const auto& m : g->members)
    if (lower(m.name) == lower(name)) {
      target = m.char_id;
      target_name = m.name;
    }
  if (target == 0) return system_to(s, group_error_text(GroupError::NotMember));
  const std::set<std::int64_t> group = group_ids(target);
  const GroupChange c = groups_.kick(s.char_id, target);
  if (!c.ok()) return system_to(s, group_error_text(c.error));
  delve_forsake(target, group);
  if (Session* t = in_world_by_char(target)) system_to(*t, "You have been removed from the group.");
  group_changed(c, c.disbanded ? "Your group has disbanded." : target_name + " has been removed from the group.", target);
}

void GameServer::group_make_leader(Session& s, const std::string& name) {
  const Group* g = groups_.group_of(s.char_id);
  if (!g) return system_to(s, group_error_text(GroupError::NotInGroup));
  std::int64_t target = 0;
  std::string target_name;
  for (const auto& m : g->members)
    if (lower(m.name) == lower(name)) {
      target = m.char_id;
      target_name = m.name;
    }
  if (target == 0) return system_to(s, group_error_text(GroupError::NotMember));
  const GroupChange c = groups_.make_leader(s.char_id, target);
  if (!c.ok()) return system_to(s, group_error_text(c.error));
  group_changed(c, target_name + " is now the group leader.");
}

void GameServer::group_loot_rule(Session& s, LootRule rule) {
  if (!groups_.group_of(s.char_id)) {
    if (Zone* z = zone_for(s)) z->set_loot_rule(s.entity, rule, *this);
    return;
  }
  const GroupChange c = groups_.set_loot_rule(s.char_id, rule);
  if (!c.ok()) return system_to(s, group_error_text(c.error));
  group_changed(c, rule == LootRule::RoundRobin ? "The group shares loot round robin." : "The group rolls need before greed for loot.");
}

void GameServer::group_changed(const GroupChange& c, const std::string& message, std::int64_t except) {
  if (c.ok()) persist_group(c.id());
  // Phase 14: a group change may change a raid (a group gone, its leader gone); everyone it touched
  // sees their raid as it is now (joining a group in a raid joins the raid; leaving it leaves).
  raids_reconcile();
  if (groups_loaded_ && raids_loaded_) board_reconcile();  // no group comes and goes without the board noticing
  for (const std::int64_t id : c.touched)
    if (Session* m = in_world_by_char(id)) {
      if (!message.empty() && id != except) system_to(*m, message);
      send_group_state(*m, true);
      send_raid_state(*m, true);
    }
}

void GameServer::send_group_state(Session& s, bool force) {
  proto::GroupState st;
  if (const Group* g = groups_.group_of(s.char_id)) {
    st.group_id = g->id;
    if (const GroupMemberRef* lead = g->member(g->leader)) st.leader = lead->name;
    st.loot_rule = static_cast<std::uint8_t>(g->loot_rule);
    for (const auto& m : g->members) {
      proto::GroupMember gm;
      gm.name = m.name;
      gm.mana_pct = 255;
      gm.online = m.online;
      gm.class_id = m.class_id;  // last known, for members who are offline
      gm.level = static_cast<std::uint8_t>(std::clamp(m.level, 0, 255));
      if (Session* ms = m.online ? in_world_by_char(m.char_id) : nullptr)
        if (const PlayerEntity* p = player_of(*ms)) {
          gm.class_id = p->class_id;
          gm.level = static_cast<std::uint8_t>(std::clamp(p->level, 1, 255));
          gm.zone = zone_display(ms->zone_id);
          gm.entity_id = ms->zone_id == s.zone_id ? p->id : 0;
          gm.hp_pct = p->dead ? 0 : pct(p->hp, p->stats.max_hp);
          gm.mana_pct = p->stats.max_mana > 0 ? pct(p->mana, p->stats.max_mana) : 255;
          gm.endurance_pct = pct(p->endurance, p->stats.max_endurance);
          gm.dead = p->dead;
        }
      st.members.push_back(std::move(gm));
    }
  }
  proto::encode_packet_into(st, send_buf_);
  const std::uint64_t h = bytes_hash(send_buf_);
  if (!force && h == s.group_hash) return;
  s.group_hash = h;
  transport_.send(s.peer, proto::GroupState::kChannel, send_buf_, true);
}

// ------------------------------------------------------------------------- guilds

void GameServer::load_guilds() {
  guilds_loading_ = true;
  db_.post([this](db::Repository& repo, db::DbWorker& w) {
    auto rows = repo.load_guilds();
    auto banks = repo.load_guild_banks();  // Phase 70: both, or neither: a guild without its bank would store it empty
    if (!banks) rows.reset();
    w.complete([this, rows = std::move(rows), banks = std::move(banks)] {
      guilds_loading_ = false;
      if (!rows) {
        spdlog::error("loading guilds failed; retrying in 10 s");
        guild_retry_tick_ = tick_ + 10 * std::max<std::uint32_t>(1, cfg_.tick_rate);
        return;
      }
      std::vector<Guild> all;
      all.reserve(rows->size());
      for (const auto& r : *rows) {
        Guild g;
        g.id = r.id;
        g.name = r.name;
        g.motd = r.motd;
        for (const auto& m : r.members) g.members.push_back({m.char_id, m.name, m.rank, m.level, m.class_id});
        for (const auto& b : *banks) {
          if (b.guild_id != r.id) continue;
          g.bank.coin = std::min(b.coin, kGuildBankMaxCoin);
          for (const auto& it : b.items) g.bank.items[it.slot] = {it.item_id, it.count};
          for (const auto& l : b.log) g.bank.log.push_back({l.seq, l.at, l.who, static_cast<GuildBankKind>(l.kind), l.item_id, l.amount});
          g.bank.rooms = b.rooms;
          for (const auto& l : b.limits) g.bank.limits[l.rank] = {std::max(kNoLimit, l.stacks), std::max(kNoLimit, l.coin)};
          for (const auto& t : b.taken) g.bank.taken[t.char_id] = {t.day, t.stacks, std::min(t.coin, kGuildBankMaxCoin)};
          g.hall.tier = std::clamp(b.hall, 0, static_cast<int>(content_.halls.halls.size()));  // Phase 77
          g.hall.open = b.hall_open;
          g.hall.crest = crest_allowed(content_.halls, b.crest) ? b.crest : 0;
          for (const auto& t : b.trophies) g.hall.trophies.push_back({t.id, t.who, t.at, t.place});
          g.room = FurnishedRoom::from_json(b.room, content_.homes);  // Phase 86
        }
        // Left over from a cleanup that did not finish: an empty guild is deleted (freeing its name) ...
        if (g.members.empty()) {
          const std::int64_t gid = g.id;
          spdlog::warn("guild <{}> has no members; deleting it", g.name);
          db_.post([gid](db::Repository& rp, db::DbWorker&) { rp.delete_guild(gid); });
          continue;
        }
        // ... and one without a leader gets one: the highest rank present.
        if (g.leader_count() == 0) {
          auto top = std::min_element(g.members.begin(), g.members.end(), [](const GuildMember& a, const GuildMember& b) { return a.rank < b.rank; });
          top->rank = 0;
          const std::int64_t gid = g.id;
          const std::int64_t cid = top->char_id;
          spdlog::warn("guild <{}> has no leader; {} takes over", g.name, top->name);
          db_.post([gid, cid](db::Repository& rp, db::DbWorker&) { rp.set_guild_member(gid, cid, 0); });
        }
        all.push_back(std::move(g));
      }
      guilds_.load(std::move(all));
      guilds_loaded_ = true;
      if (!rows->empty()) spdlog::info("restored {} guild(s)", rows->size());
      for (auto& [peer, s] : sessions_)
        if (s.state == State::InWorld)
          if (const Guild* g = guilds_.of(s.char_id)) {
            set_guild_tag(s, g->name);
            send_guild_info(s);
          }
    });
  });
}

void GameServer::set_guild_tag(Session& s, const std::string& tag) {
  const Guild* g = tag.empty() ? nullptr : guilds_.of(s.char_id);
  if (Zone* z = zone_for(s)) z->set_guild_tag(s.entity, tag, g ? g->hall.crest : 0, *this);
}

void GameServer::guild_dirty(std::int64_t guild_id) { dirty_guilds_.insert(guild_id); }

void GameServer::guild_broadcast(const Guild& g, const std::string& text) {
  for (const auto& m : g.members)
    if (Session* ms = in_world_by_char(m.char_id)) send_chat(*ms, ChatChannel::Guild, "", text);
}

void GameServer::send_guild_info(Session& s) {
  proto::GuildInfo info;
  const SocialRules& R = content_.social;
  for (const auto& r : R.guild_ranks) info.ranks.push_back({r.name, r.perms});
  if (const Guild* g = guilds_.of(s.char_id)) {
    info.guild_id = static_cast<std::uint32_t>(std::clamp<std::int64_t>(g->id, 0, 0xFFFFFFFFLL));
    info.name = g->name;
    info.motd = g->motd;
    info.crest = g->hall.crest;  // Phase 77
    if (const HallDef* h = content_.halls.hall(g->hall.tier)) info.hall = h->id;
    if (const GuildMember* me = g->member(s.char_id)) info.my_rank = static_cast<std::uint8_t>(std::clamp(me->rank, 0, 255));
    std::vector<const GuildMember*> order;
    order.reserve(g->members.size());
    for (const auto& m : g->members) order.push_back(&m);
    std::sort(order.begin(), order.end(), [](const GuildMember* a, const GuildMember* b) { return a->rank != b->rank ? a->rank < b->rank : a->name < b->name; });
    for (const GuildMember* m : order) {
      proto::GuildMemberInfo e;
      e.name = m->name;
      e.rank = static_cast<std::uint8_t>(std::clamp(m->rank, 0, 255));
      e.level = static_cast<std::uint8_t>(std::clamp(m->level, 1, 255));
      e.class_id = m->class_id;
      if (Session* ms = in_world_by_char(m->char_id)) {
        e.online = true;
        e.zone = zone_display(ms->zone_id);
        if (const PlayerEntity* p = player_of(*ms)) e.level = static_cast<std::uint8_t>(std::clamp(p->level, 1, 255));
      }
      info.members.push_back(std::move(e));
    }
  }
  send(s.peer, info);
  // Phase 70: a new rank may do other things, one put out sees no more, and one who joins sees it at once.
  if (s.guild_bank_open) {
    const Zone* z = zone_for(s);
    s.guild_bank_open = z && z->is_banking(s.entity);
    if (s.guild_bank_open) send_guild_bank(s);
  }
}

void GameServer::guild_create(Session& s, const std::string& raw_name) {
  if (!guilds_loaded_) return system_to(s, "Guilds are still being set up. Try again in a moment.");
  if (guilds_.of(s.char_id)) return system_to(s, "You are already in a guild.");
  if (s.guild_pending) return system_to(s, "Your guild is already being founded.");
  const std::string name = normalize_guild_name(raw_name);
  if (name.empty()) return system_to(s, "Usage: /guildcreate GUILD NAME");
  if (auto err = validate_guild_name(name, content_.social, filter_.get())) return system_to(s, *err);
  if (guilds_.by_name(name)) return system_to(s, "That guild name is already taken.");
  const PlayerEntity* p = player_of(s);
  if (!p) return;
  s.guild_pending = true;
  const net::PeerId peer = s.peer;
  const std::int64_t cid = s.char_id;
  const std::string cname = s.char_name;
  const int level = p->level;
  const std::string cls = p->class_id;
  db_.post([this, peer, cid, cname, level, cls, name](db::Repository& repo, db::DbWorker& w) {
    std::int64_t id = 0;
    const db::DbStatus st = repo.create_guild(name, cid, id);
    w.complete([this, peer, cid, cname, level, cls, name, st, id] {
      Session* sp = find_session(peer);
      if (sp && sp->char_id == cid) sp->guild_pending = false;
      if (st != db::DbStatus::Ok) {
        if (sp && sp->char_id == cid)
          system_to(*sp, st == db::DbStatus::Duplicate ? "That guild name is already taken." : "The guild could not be founded. Please try again.");
        return;
      }
      Guild g;
      g.id = id;
      g.name = name;
      g.members.push_back({cid, cname, 0, level, cls});
      guilds_.add(std::move(g));
      spdlog::info("'{}' founded the guild <{}> (id {})", cname, name, id);
      if (Session* m = in_world_by_char(cid)) {
        send_chat(*m, ChatChannel::Guild, "", "You found the guild <" + name + ">. Invite members with /guildinvite NAME.");
        set_guild_tag(*m, name);
        send_guild_info(*m);
      }
    });
  });
}

void GameServer::guild_invite(Session& s, const std::string& name) {
  const Guild* g = guilds_.of(s.char_id);
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild));
  if (const GuildError e = guild_can_invite(*g, content_.social, s.char_id); e != GuildError::Ok) return system_to(s, guild_error_text(e));
  if (name.empty()) return system_to(s, "Invite whom? Target a player or /guildinvite NAME.");
  Session* to = in_world_by_name(name);
  if (to && to->lingering) to = nullptr;  // Phase 68: dropped out: nobody to answer it
  if (!to || to->social.ignores(s.char_name)) return system_to(s, auth::normalize_character_name(name) + " is not online.");
  if (to == &s) return system_to(s, guild_error_text(GuildError::Self));
  if (guilds_.of(to->char_id) || to->guild_pending) return system_to(s, to->char_name + " is already in a guild.");
  if (guilds_.invite_for(to->char_id)) return system_to(s, to->char_name + " is considering another guild invitation.");
  guilds_.invite(to->char_id, {g->id, s.char_id, s.char_name, now_ + static_cast<double>(content_.social.guild_invite_seconds)});
  send(to->peer, proto::SocialInvite{1, s.char_name, g->name, ms(content_.social.guild_invite_seconds)});
  system_to(*to, s.char_name + " invites you to join the guild <" + g->name + ">. (/guildjoin to accept, /guilddecline to refuse)");
  system_to(s, "You invite " + to->char_name + " to join <" + g->name + ">.");
}

bool GameServer::guild_busy(Session& s, std::int64_t guild_id) {
  if (!guild_busy_.contains(guild_id)) return false;
  system_to(s, "Your guild's roster is being updated. Try again in a moment.");
  return true;
}

db::DbStatus GameServer::end_guild(db::Repository& repo, std::int64_t guild_id) {
  // Phase 70: the bank is empty as far as the game knows, but what was last taken out of it may be among the saves that
  // failed and wait for a retry. It must be in a pack for good before the stored bank goes with the guild.
  if (!commit_with_carry(repo, {}, {}, {})) return db::DbStatus::Error;
  return repo.delete_guild(guild_id);
}

void GameServer::guild_write(std::int64_t guild_id, net::PeerId actor, std::function<db::DbStatus(db::Repository&)> write,
                             std::function<void()> apply, std::function<void()> failed) {
  // Changes reach the database first; the roster in memory and the announcement follow once they are
  // stored. One change per guild at a time, so `apply` finds the guild as it was checked.
  guild_busy_.insert(guild_id);
  db_.post([this, guild_id, actor, write = std::move(write), apply = std::move(apply), failed = std::move(failed)](db::Repository& repo,
                                                                                                                db::DbWorker& w) mutable {
    const db::DbStatus st = write(repo);
    w.complete([this, guild_id, actor, st, apply = std::move(apply), failed = std::move(failed)] {
      guild_busy_.erase(guild_id);
      // Phase 18: a leader promotion that waited for this change runs once it is stored or refused.
      const bool promote = guild_promote_pending_.erase(guild_id) > 0;
      if (st == db::DbStatus::Ok) {
        apply();
      } else {
        spdlog::error("a change to guild {} could not be saved", guild_id);
        if (failed) failed();
        if (Session* a = find_session(actor); a && a->state == State::InWorld) system_to(*a, "That could not be saved. Please try again.");
      }
      if (promote) guild_promote_if_leaderless(guild_id);
    });
  });
}

void GameServer::guild_accept(Session& s) {
  const GuildInvite* pending = guilds_.invite_for(s.char_id);
  if (!pending) return system_to(s, "You have not been invited to a guild.");
  if (guild_busy(s, pending->guild)) return;  // the invitation stays for the retry
  if (guilds_.of(s.char_id) || s.guild_pending) return system_to(s, "You are already in a guild.");
  const GuildInvite inv = *pending;
  const Guild* g = guilds_.find(inv.guild);
  if (!g) {
    guilds_.take_invite(s.char_id);
    return system_to(s, "That guild no longer exists.");
  }
  if (static_cast<int>(g->members.size()) >= content_.social.guild_max_members) return system_to(s, guild_error_text(GuildError::Full));
  const PlayerEntity* p = player_of(s);
  if (!p) return;
  const int rank = lowest_rank(content_.social);
  const std::int64_t gid = g->id;
  const std::int64_t cid = s.char_id;
  GuildMember m{cid, s.char_name, rank, p->level, p->class_id};
  s.guild_pending = true;  // no founding or second joining meanwhile
  guild_write(
      gid, s.peer, [gid, cid, rank](db::Repository& repo) { return repo.set_guild_member(gid, cid, rank); },
      [this, gid, cid, m = std::move(m)] {
        Session* me = in_world_by_char(cid);
        if (me) me->guild_pending = false;
        if (const GuildInvite* left = guilds_.invite_for(cid); left && left->guild == gid) guilds_.take_invite(cid);
        Guild* gg = guilds_.find(gid);
        if (!gg) return;
        gg->members.push_back(m);
        guilds_.joined(gid, cid);
        guild_broadcast(*gg, m.name + " has joined the guild.");
        if (me) set_guild_tag(*me, gg->name);
        guild_dirty(gid);
      },
      [this, cid] {
        // Nothing was stored: the invitation (if it has not run out) is still there to accept again.
        if (Session* me = in_world_by_char(cid)) me->guild_pending = false;
      });
}

void GameServer::guild_decline(Session& s) {
  const auto inv = guilds_.take_invite(s.char_id);
  if (!inv) return system_to(s, "You have not been invited to a guild.");
  system_to(s, "You decline the guild invitation.");
  if (Session* f = in_world_by_char(inv->from)) system_to(*f, s.char_name + " declines your guild invitation.");
}

void GameServer::guild_leave(Session& s) {
  const Guild* g = guilds_.of(s.char_id);
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild));
  if (guild_busy(s, g->id)) return;
  Guild check = *g;
  if (const GuildError e = game::guild_leave(check, s.char_id); e != GuildError::Ok) return system_to(s, guild_error_text(e));
  const std::int64_t gid = g->id;
  const std::int64_t cid = s.char_id;
  const bool empty = check.members.empty();
  if (empty && guild_bank_holds(*g)) return system_to(s, "You are the last of your guild, and its bank is not empty, or there is furniture in its hall. Empty them first.");
  guild_write(
      gid, s.peer,
      [this, cid, gid, empty](db::Repository& repo) {
        // The last member out takes the guild with them: one transaction removes the roster and the guild.
        return empty ? end_guild(repo, gid) : repo.remove_guild_member(cid);
      },
      [this, gid, cid] {
        Guild* gg = guilds_.find(gid);
        if (!gg || game::guild_leave(*gg, cid) != GuildError::Ok) return;
        guilds_.left(cid);
        const std::string gname = gg->name;
        std::string who = "Someone";
        if (Session* me = in_world_by_char(cid)) {
          who = me->char_name;
          send_chat(*me, ChatChannel::Guild, "", "You leave <" + gname + ">.");
          set_guild_tag(*me, "");
          send_guild_info(*me);
        }
        if (gg->members.empty()) {
          spdlog::info("guild <{}> disbanded (its last member left)", gname);
          guilds_.remove(gid);
          return;
        }
        guild_broadcast(*gg, who + " has left the guild.");
        guild_dirty(gid);
      });
}

void GameServer::guild_remove(Session& s, const std::string& name) {
  const Guild* g = guilds_.of(s.char_id);
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild));
  if (guild_busy(s, g->id)) return;
  const GuildMember* t = g->member_named(name);
  if (!t) return system_to(s, guild_error_text(GuildError::NotMember));
  const std::int64_t target = t->char_id;
  const std::string target_name = t->name;
  const std::int64_t actor = s.char_id;
  const std::string actor_name = s.char_name;
  Guild check = *g;
  if (const GuildError e = game::guild_remove(check, content_.social, actor, target); e != GuildError::Ok) return system_to(s, guild_error_text(e));
  const std::int64_t gid = g->id;
  guild_write(gid, s.peer, [target](db::Repository& repo) { return repo.remove_guild_member(target); },
              [this, gid, actor, target, target_name, actor_name] {
                Guild* gg = guilds_.find(gid);
                if (!gg || game::guild_remove(*gg, content_.social, actor, target) != GuildError::Ok) return;
                guilds_.left(target);
                if (Session* ts = in_world_by_char(target)) {
                  send_chat(*ts, ChatChannel::Guild, "", "You have been removed from <" + gg->name + ">.");
                  set_guild_tag(*ts, "");
                  send_guild_info(*ts);
                }
                guild_broadcast(*gg, target_name + " has been removed from the guild by " + actor_name + ".");
                guild_dirty(gid);
              });
}

void GameServer::guild_rank(Session& s, const std::string& name, int how) {
  const Guild* g = guilds_.of(s.char_id);
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild));
  if (guild_busy(s, g->id)) return;
  const GuildMember* t = g->member_named(name);
  if (!t) return system_to(s, guild_error_text(GuildError::NotMember));
  const std::int64_t target = t->char_id;
  const std::int64_t actor = s.char_id;
  const SocialRules& R = content_.social;
  auto change = [&R, how, actor, target](Guild& gg) {
    if (how > 0) return guild_promote(gg, R, actor, target);
    if (how < 0) return guild_demote(gg, R, actor, target);
    return guild_pass_leadership(gg, actor, target);
  };
  Guild check = *g;
  if (const GuildError e = change(check); e != GuildError::Ok) return system_to(s, guild_error_text(e));
  const std::int64_t gid = g->id;
  std::vector<std::pair<std::int64_t, int>> ranks{{target, check.member(target)->rank}};
  if (how == 0) ranks.emplace_back(actor, check.member(actor)->rank);
  guild_write(
      gid, s.peer,
      [gid, ranks](db::Repository& repo) { return repo.set_guild_ranks(gid, ranks); },
      [this, gid, how, target, change] {
        Guild* gg = guilds_.find(gid);
        if (!gg || change(*gg) != GuildError::Ok) return;
        const GuildMember* now = gg->member(target);
        if (how == 0) guild_broadcast(*gg, now->name + " now leads the guild.");
        else guild_broadcast(*gg, now->name + " is now " + (how > 0 ? "promoted to " : "demoted to ") + rank_name(content_.social, now->rank) + ".");
        guild_dirty(gid);
      });
}

void GameServer::guild_motd(Session& s, const std::string& text) {
  const Guild* g = guilds_.of(s.char_id);
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild));
  std::string motd = filter_->clean(auth::sanitize_chat(text));
  if (motd.empty()) return send_chat(s, ChatChannel::Guild, "", g->motd.empty() ? "Your guild has no message of the day." : "Guild message of the day: " + g->motd);
  if (auto mute = auth::mute_notice(s.muted_until, unix_now())) return system_to(s, *mute);  // a MOTD is speech too
  if (guild_busy(s, g->id)) return;
  motd.resize(net::utf8_truncate_len(motd, static_cast<std::size_t>(std::max(1, content_.social.motd_max))));
  Guild check = *g;
  if (const GuildError e = guild_set_motd(check, content_.social, s.char_id, motd); e != GuildError::Ok) return system_to(s, guild_error_text(e));
  const std::int64_t gid = g->id;
  const std::int64_t actor = s.char_id;
  const std::string actor_name = s.char_name;
  guild_write(gid, s.peer, [gid, motd](db::Repository& repo) { return repo.set_guild_motd(gid, motd); },
              [this, gid, actor, actor_name, motd] {
                Guild* gg = guilds_.find(gid);
                if (!gg || guild_set_motd(*gg, content_.social, actor, motd) != GuildError::Ok) return;
                guild_broadcast(*gg, "Guild message of the day (" + actor_name + "): " + motd);
                guild_dirty(gid);
              });
}

void GameServer::guild_disband(Session& s) {
  const Guild* g = guilds_.of(s.char_id);
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild));
  if (guild_busy(s, g->id)) return;
  const GuildMember* me = g->member(s.char_id);
  if (!me || !guild_allows(content_.social, me->rank, GuildPerm::Disband)) return system_to(s, guild_error_text(GuildError::NoPermission));
  if (guild_bank_holds(*g)) return system_to(s, "The guild bank is not empty, or there is furniture in the hall. Empty them before you disband the guild.");
  const std::int64_t gid = g->id;
  const std::string actor_name = s.char_name;
  guild_write(gid, s.peer, [this, gid](db::Repository& repo) { return end_guild(repo, gid); },
              [this, gid, actor_name] {
                const Guild* gg = guilds_.find(gid);
                if (!gg) return;
                const std::string gname = gg->name;
                const std::vector<GuildMember> members = gg->members;
                guilds_.remove(gid);
                spdlog::info("'{}' disbanded the guild <{}>", actor_name, gname);
                for (const auto& m : members)
                  if (Session* ms = in_world_by_char(m.char_id)) {
                    send_chat(*ms, ChatChannel::Guild, "", "<" + gname + "> has been disbanded.");
                    set_guild_tag(*ms, "");
                    send_guild_info(*ms);
                  }
              });
}

void GameServer::persist_group(std::uint32_t id) {
  if (id == 0) return;
  const Group* g = groups_.find(id);
  group_write_failed_.erase(id);
  // A failed write is retried with the next social tick, from the group as it is by then (a deletion
  // if it has gone): never an older snapshot over a newer one.
  if (!g) {
    db_.post([this, id](db::Repository& repo, db::DbWorker& w) {
      if (repo.delete_group(id) != db::DbStatus::Error) return;
      spdlog::error("forgetting group {} failed; retrying", id);
      w.complete([this, id] { group_write_failed_.insert(id); });
    });
    return;
  }
  db::GroupRecord rec;
  rec.id = g->id;
  rec.leader = g->leader;
  rec.loot_rule = static_cast<int>(g->loot_rule);
  for (const auto& m : g->members) rec.members.push_back({m.char_id, m.name, m.level, m.class_id});
  db_.post([this, rec = std::move(rec)](db::Repository& repo, db::DbWorker& w) {
    if (repo.save_group(rec) != db::DbStatus::Error) return;
    spdlog::error("saving group {} failed; retrying", rec.id);
    w.complete([this, id = static_cast<std::uint32_t>(rec.id)] { group_write_failed_.insert(id); });
  });
}

void GameServer::load_groups() {
  groups_loading_ = true;
  db_.post([this](db::Repository& repo, db::DbWorker& w) {
    std::optional<std::vector<db::GroupRecord>> rows;
    try {
      rows = repo.load_groups();
    } catch (const std::exception& e) {
      spdlog::error("load_groups: {}", e.what());
    }
    w.complete([this, rows = std::move(rows)] {
      groups_loading_ = false;
      if (!rows) {
        spdlog::error("loading groups failed; retrying in 10 s");
        group_retry_tick_ = tick_ + 10 * std::max<std::uint32_t>(1, cfg_.tick_rate);
        return;
      }
      groups_loaded_ = true;
      int restored = 0;
      for (const auto& r : *rows) {
        Group g;
        g.id = static_cast<std::uint32_t>(r.id);
        g.leader = r.leader;
        g.loot_rule = r.loot_rule == static_cast<int>(LootRule::RoundRobin) ? LootRule::RoundRobin : LootRule::NeedGreed;
        for (const auto& m : r.members) g.members.push_back({m.char_id, m.name, m.class_id, m.level, false, 0.0});
        // Left over (members deleted, or the grace period off): a group that cannot stand is forgotten.
        if (content_.social.group_offline_grace_seconds <= 0.0f || r.id <= 0 || r.id > 0xFFFFFFFFLL || !groups_.restore(std::move(g), now_)) {
          const std::int64_t gid = r.id;
          db_.post([gid](db::Repository& rp, db::DbWorker&) { rp.delete_group(gid); });
          continue;
        }
        ++restored;
      }
      if (restored > 0) spdlog::info("restored {} group(s); their members rejoin as they log in", restored);
      // Anyone already in the world (they logged in during the load) is online in their group: the
      // saved leaders first, so a leader who is here keeps the lead.
      for (const bool leaders : {true, false})
        for (auto& [peer, s] : sessions_) {
          const Group* g = s.state == State::InWorld ? groups_.group_of(s.char_id) : nullptr;
          if (!g || (g->leader == s.char_id) != leaders) continue;
          const GroupChange c = groups_.come_online(s.char_id, s.char_name);
          if (c.ok()) group_changed(c, s.char_name + " is back.", s.char_id);
          send_group_state(s, true);
        }
      // Phase 14: the raids, once their groups are back.
      load_raids();
    });
  });
}

void GameServer::guild_after_character_deleted(std::int64_t char_id) {
  // Phase 12: out of their group too (the database row went with the character).
  if (groups_.group_of(char_id)) {
    const GroupChange c = groups_.remove_character(char_id);
    group_changed(c, c.disbanded ? "Your group has disbanded." : "A member of your group is no more.", char_id);
  }
  // The character's roster row went with it (ON DELETE CASCADE); what follows tidies the guild. If one of
  // these writes fails, load_guilds puts it right at the next start (empty guilds are deleted, a
  // leaderless one gets a leader).
  Guild* g = guilds_.of(char_id);
  if (!g) return;
  std::erase_if(g->members, [&](const GuildMember& m) { return m.char_id == char_id; });
  guilds_.left(char_id);
  const std::int64_t gid = g->id;
  if (g->members.empty()) {
    db_.post([gid](db::Repository& repo, db::DbWorker&) {
      if (repo.delete_guild(gid) == db::DbStatus::Error) spdlog::error("deleting the empty guild {} failed; it is retried at the next start", gid);
    });
    guilds_.remove(gid);
    return;
  }
  if (g->leader_count() == 0) {
    // Phase 18: a change to this guild still being stored (a member's /guildleave, say) goes first; the
    // promotion waits for it, so it never picks someone who is just leaving.
    if (guild_busy_.contains(gid)) guild_promote_pending_.insert(gid);
    else guild_promote_if_leaderless(gid);
  }
  guild_dirty(gid);
}

void GameServer::guild_promote_if_leaderless(std::int64_t gid) {
  Guild* g = guilds_.find(gid);
  if (!g || g->members.empty() || g->leader_count() > 0) return;
  auto top = std::min_element(g->members.begin(), g->members.end(), [](const GuildMember& a, const GuildMember& b) { return a.rank < b.rank; });
  top->rank = 0;
  const std::int64_t cid = top->char_id;
  // An update, never an insert (a member gone from the table stays gone). If it fails, the next start
  // chooses a leader again.
  db_.post([gid, cid](db::Repository& repo, db::DbWorker&) {
    if (repo.set_guild_ranks(gid, {{cid, 0}}) != db::DbStatus::Ok)
      spdlog::error("saving guild {}'s new leader failed; it is chosen again at the next start", gid);
  });
  guild_broadcast(*g, top->name + " now leads the guild.");
  guild_dirty(gid);
}

// ------------------------------------------------------------------------- friends, ignore, channels

void GameServer::send_friends(Session& s) {
  s.friends_dirty = false;
  proto::FriendsList fl;
  for (const auto& name : s.social.friends) {
    proto::FriendInfo f;
    f.name = name;
    if (friend_visible(s, name)) {
      Session* o = in_world_by_name(name);
      f.online = true;
      if (const PlayerEntity* p = player_of(*o)) {
        f.level = static_cast<std::uint8_t>(std::clamp(p->level, 1, 255));
        f.class_id = p->class_id;
      }
      f.zone = zone_display(o->zone_id);
    }
    fl.friends.push_back(std::move(f));
  }
  fl.ignored = s.social.ignored;
  fl.muted_channels = s.social.muted;
  send(s.peer, fl);
}

void GameServer::notify_friends(const Session& s, bool online) {
  for (auto& [peer, o] : sessions_) {
    if (&o == &s || o.state != State::InWorld || !has_name(o.social.friends, s.char_name) || s.social.ignores(o.char_name)) continue;
    system_to(o, "Your friend " + s.char_name + (online ? " has entered the world." : " has left the world."));
    o.friends_dirty = true;
  }
}

bool GameServer::friend_visible(const Session& viewer, const std::string& name) {
  const Session* o = in_world_by_name(name);
  return o && !o->social.ignores(viewer.char_name);
}

void GameServer::friend_toggle(Session& s, const std::string& raw, int mode) {
  if (raw.empty()) {
    send_friends(s);
    std::string text = s.social.friends.empty() ? "Your friends list is empty. Add someone with /friend NAME." : "Friends:";
    for (const auto& f : s.social.friends) text += " " + f + (friend_visible(s, f) ? " (online)" : "");
    return system_to(s, text);
  }
  const std::string name = list_name(raw);
  if (name.empty()) return system_to(s, "That is not a character name.");
  if (name == s.char_name) return system_to(s, "You are always your own friend.");
  const bool listed = has_name(s.social.friends, name);
  if ((mode > 0 && listed) || (mode < 0 && !listed))
    return system_to(s, listed ? name + " is already on your friends list." : name + " is not on your friends list.");
  bool added = false;
  if (!toggle_name(s.social.friends, name, content_.social.max_friends, added))
    return system_to(s, "Your friends list is full (" + std::to_string(content_.social.max_friends) + ").");
  system_to(s, added ? name + " is now on your friends list." : name + " is no longer on your friends list.");
  mark_dirty(s);
  home_friends(s);  // Phase 86
  send_friends(s);
}

void GameServer::ignore_toggle(Session& s, const std::string& raw, int mode) {
  if (raw.empty()) {
    send_friends(s);
    std::string text = s.social.ignored.empty() ? "You are not ignoring anyone." : "Ignoring:";
    for (const auto& n : s.social.ignored) text += " " + n;
    return system_to(s, text);
  }
  const std::string name = list_name(raw);
  if (name.empty()) return system_to(s, "That is not a character name.");
  if (name == s.char_name) return system_to(s, "You cannot ignore yourself.");
  const bool listed = s.social.ignores(name);
  if ((mode > 0 && listed) || (mode < 0 && !listed))
    return system_to(s, listed ? "You are already ignoring " + name + "." : "You are not ignoring " + name + ".");
  bool added = false;
  if (!toggle_name(s.social.ignored, name, content_.social.max_ignored, added))
    return system_to(s, "Your ignore list is full (" + std::to_string(content_.social.max_ignored) + ").");
  system_to(s, added ? "You are now ignoring " + name + "." : "You are no longer ignoring " + name + ".");
  mark_dirty(s);
  send_friends(s);
  board_refresh_at_ = 0.0;  // an open board shows it at once
  board_tick();             // and asks between the two lapse, not to come back with a change of heart
  if (Session* o = in_world_by_name(name)) o->friends_dirty = true;  // their friend list shows you offline now
}

void GameServer::channel_toggle(Session& s, const Command& c) {
  if (c.args.empty()) {
    std::string text = "Channels:";
    for (ChatChannel ch : {ChatChannel::Say, ChatChannel::Shout, ChatChannel::Ooc, ChatChannel::Emote, ChatChannel::Guild})
      text += std::string(" ") + channel_name(ch) + (s.social.hears(ch) ? " on" : " off");
    return system_to(s, text + ". Turn one off with /channel NAME off.");
  }
  const auto ch = channel_by_name(c.arg(0));
  if (!ch || !mutable_channel(*ch)) return system_to(s, "You can turn say, shout, ooc, emote and guild on or off.");
  const std::string want = lower(c.arg(1));
  bool on = !s.social.hears(*ch);
  if (want == "on") on = true;
  else if (want == "off") on = false;
  else if (!want.empty()) return system_to(s, "Usage: /channel NAME on|off");
  if (on) s.social.muted = static_cast<std::uint16_t>(s.social.muted & ~chat_bit(*ch));
  else s.social.muted = static_cast<std::uint16_t>(s.social.muted | chat_bit(*ch));
  system_to(s, std::string("You turn ") + channel_name(*ch) + (on ? " on." : " off."));
  mark_dirty(s);
  send_friends(s);
}

// ------------------------------------------------------------------------- /who and /assist

void GameServer::who(Session& s, const Command& c) {
  WhoQuery q;
  if (auto err = parse_who(c.args, content_, q)) return system_to(s, *err);
  std::vector<proto::WhoEntry> found;
  std::size_t total = 0;
  for (auto& [peer, o] : sessions_) {
    if (o.state != State::InWorld) continue;
    const PlayerEntity* p = player_of(o);
    if (!p) continue;
    const Guild* g = guilds_.of(o.char_id);
    WhoCandidate cand{o.char_name, p->level, p->class_id, o.race, o.zone_id, g ? g->name : std::string(), o.is_admin};
    if (!who_matches(q, cand, s.zone_id)) continue;
    ++total;
    const Group* grp = groups_.group_of(o.char_id);
    const Zone* z = zone_for(o);
    const Notice* up = board_.of(o.char_id);  // Phase 64
    const bool seeks = up && up->expires_at > now_ && board_shows(s, *up);
    found.push_back({o.char_name, static_cast<std::uint8_t>(std::clamp(p->level, 1, 255)), p->class_id, o.race, zone_display(o.zone_id), cand.guild,
                     o.is_admin, static_cast<std::uint8_t>(grp ? grp->members.size() : 0), z ? z->title_of(*p) : std::string(), seeks});
  }
  std::sort(found.begin(), found.end(), [](const proto::WhoEntry& a, const proto::WhoEntry& b) { return a.name < b.name; });
  if (found.size() > static_cast<std::size_t>(content_.social.who_max_results)) found.resize(static_cast<std::size_t>(content_.social.who_max_results));
  proto::WhoResults r;
  r.query = q.describe();
  r.total = static_cast<std::uint16_t>(std::min<std::size_t>(total, 0xFFFF));
  r.entries = std::move(found);
  const std::size_t shown = r.entries.size();
  send(s.peer, r);
  std::string where = q.all ? "in the world" : "in " + zone_display(s.zone_id);
  system_to(s, std::to_string(total) + " player" + (total == 1 ? "" : "s") + " found " + where +
                   (shown < total ? " (showing " + std::to_string(shown) + ")." : "."));
}

void GameServer::assist(Session& s, const Command& c) {
  Zone* z = zone_for(s);
  PlayerEntity* me = player_of(s);
  if (!z || !me) return;
  EntityId helped = 0;
  if (!c.args.empty()) {
    const std::string want = lower(c.arg(0));
    z->for_each_player([&](const PlayerEntity& p) {
      if (lower(p.name) == want) helped = p.id;
    });
    if (helped == 0) return system_to(s, auth::normalize_character_name(c.arg(0)) + " is not here.");
  } else if (me->target != 0 && z->find(me->target)) {
    helped = me->target;
  } else if (const Raid* r = raids_.raid_of(groups_, s.char_id); r && r->assist != 0 && r->assist != s.char_id) {
    // Phase 15: with no name and no player targeted, a raider assists the raid's main assist.
    Session* ma = in_world_by_char(r->assist);
    if (!ma || ma->zone_id != s.zone_id) return system_to(s, "Your raid's main assist is not here.");
    helped = ma->entity;
  }
  z->assist(s.entity, helped, *this);
}

}  // namespace ef::game
