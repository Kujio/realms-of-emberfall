// GameServer, Phase 77: guild halls. What there is to buy, win and wear is halls.hpp's (pure). This file is the stewards' side
// of it: selling halls out of the guild bank, making a guild's own copy of one while somebody is in it, who may come in and
// where they come out again, its trophies, and the crest. It is all stored with the guild's bank (bank_record).
#include <algorithm>
#include <chrono>

#include <spdlog/spdlog.h>

#include "game/game_server.hpp"

namespace ef::game {

namespace {

std::int64_t unix_now() { return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(); }

proto::HallTrophy row_of(const GuildTrophy& t) {
  return {t.id, t.who.substr(0, 32), static_cast<std::uint32_t>(std::clamp<std::int64_t>(t.at, 0, 0xFFFFFFFFLL)), static_cast<std::uint8_t>(std::clamp(t.place, 0, 255))};
}

std::string hall_zone_id(const Guild& g) { return "hall:" + std::to_string(g.id) + ":" + std::to_string(g.hall.tier); }

}  // namespace

int GameServer::guild_places(const Guild& g) const {
  const HallDef* h = content_.halls.hall(g.hall.tier);
  return std::clamp(content_.social.guild_bank_places(g.bank.rooms) + (h ? h->places : 0), 1, kGuildBankMostPlaces);
}

// ---------------------------------------------------------------- the halls themselves

const GameServer::HallCopy* GameServer::hall_copy(const std::string& zone_id) const {
  const auto it = hall_copies_.find(zone_id);
  return it == hall_copies_.end() ? nullptr : &it->second;
}

Destination GameServer::hall_door(std::int64_t char_id) const {
  if (const auto it = hall_from_.find(char_id); it != hall_from_.end()) return it->second;
  // (A game master who went to somebody in one: to the first city.)
  const CityDef& city = content_.cities.front();
  return {city.zone, {city.spawn.x, city.spawn.y, city.spawn.z}, city.spawn.yaw};
}

Zone* GameServer::open_hall(const Guild& g) {
  const HallDef* h = content_.halls.hall(g.hall.tier);
  if (!h) return nullptr;
  const std::string id = hall_zone_id(g);
  if (Zone* z = zone(id)) return z;
  HallCopy copy;
  copy.guild = g.id;
  copy.tier = g.hall.tier;
  copy.def = hall_zone(*h, id, h->name + " of " + g.name);
  if (!copy.def) return nullptr;
  copy.plan = hall_plan(content_.homes, *h);
  const ZoneDef& zd = *copy.def;
  hall_copies_[id] = std::move(copy);
  Zone* z = add_zone(zd, event_rng_.next());
  furniture_stands(id);  // Phase 86
  spdlog::info("guild hall '{}' opened: {} of <{}>", id, h->id, g.name);
  return z;
}

void GameServer::close_hall(const std::string& zone_id) {
  if (const auto it = zones_.find(zone_id); it != zones_.end()) {
    Zone* const closing = it->second.get();  // (ensure_zone() may add a zone, after which `it` is good for nothing)
    std::vector<db::CorpseRecord> moved;
    // Whatever lies here lies by its owner's door from now on (as it is stored: corpse_record()).
    for (CorpseInit& c : closing->take_player_corpses()) {
      const Destination door = hall_door(c.owner_char_id);
      c.pos = door.pos;
      Zone* const to = ensure_zone(door.zone);
      const CorpseEntity* lies = to ? to->find_corpse(to->add_corpse(c)) : nullptr;
      // (Stored at once: the door may be another city's than when they fell, and nothing else stores it again.)
      if (lies && lies->db_id != 0) moved.push_back(corpse_record(door.zone, *lies, *to));
    }
    if (!moved.empty()) flush_item_saves(false, std::move(moved));
    for (std::size_t i = 0; i < kTickPhaseCount; ++i) unloaded_phases_[i] += closing->tick_phases()[i];
    raids_.forget_zone_marks(zone_id);
    zones_.erase(zone_id);
  }
  zone_empty_since_.erase(zone_id);
  zone_weather_.erase(zone_id);
  hall_copies_.erase(zone_id);
  spdlog::info("'{}' closed", zone_id);
}

void GameServer::hall_enter(Session& s, const Guild& g) {
  Zone* here = zone_for(s);
  const PlayerEntity* p = player_of(s);
  if (!here || !p) return;
  const bool member = g.member(s.char_id) != nullptr;
  if (g.hall.tier <= 0) return system_to(s, member ? "Your guild has no hall yet. Its leader can buy one from any hall-steward." : "<" + g.name + "> has no hall.");
  if (!member && !g.hall.open) return system_to(s, "The doors of <" + g.name + "> are shut to all but its members.");
  if (here->def().kind != "hub" && here->def().kind != "hall") return system_to(s, "Only from a city do the hall-stewards show anybody the way.");
  if (p->dead) return system_to(s, "You are dead.");
  if (p->transferring) return system_to(s, "You are on your way already.");
  if (here->player_in_combat(p->id)) return system_to(s, "Not in the middle of a fight.");
  if (s.zone_id == hall_zone_id(g)) return system_to(s, "You are in it.");
  Zone* to = open_hall(g);
  if (!to) return system_to(s, "That hall cannot be opened just now.");
  // (Those still in the hall this one takes the place of count too: they are about to be moved here.)
  std::size_t inside = 0;
  for (const auto& [id, copy] : hall_copies_)
    if (const Zone* z = copy.guild == g.id ? zone(id) : nullptr) inside += z->player_count();
  if (inside >= static_cast<std::size_t>(content_.halls.rules.visitors)) return system_to(s, "There are as many in there as there is room for.");
  if (here->def().kind == "hub") hall_from_[s.char_id] = {s.zone_id, p->pos, p->yaw};
  hall_move(s, *to);
  process_transfers();  // (at once, so that whoever asks next is counted after them)
}

void GameServer::hall_move(Session& s, const Zone& to) {
  Zone* from = zone_for(s);
  const ZoneEntryDef* in = to.def().find_entry("in");
  const SpawnPoint at = in ? in->at : to.def().safe_spawn;
  if (from) from->gm_move(s.entity, {to.def().id, {at.x, to.def().ground_at(at.x, at.z), at.z}, at.yaw}, *this, "guild hall");
}

void GameServer::hall_leave(Session& s) {
  Zone* z = zone_for(s);
  std::string why = "You are not in a home or a guild hall.";
  if (!z || !z->leave_hall(s.entity, hall_door(s.char_id), *this, why)) return system_to(s, why);
  process_transfers();
}

void GameServer::zone_hall_exit(const PlayerEntity& p) {
  Session* s = find_session(p.session);
  Zone* z = s && s->state == State::InWorld && s->char_id == p.char_id ? zone_for(*s) : nullptr;
  std::string why;
  if (z) z->leave_hall(p.id, hall_door(p.char_id), *this, why);  // (moved after the zone's tick, as by any zone line)
}

void GameServer::halls_tick() {
  if (hall_copies_.empty()) return;
  for (auto& [peer, s] : sessions_) {
    if (s.state != State::InWorld) continue;
    const HallCopy* copy = hall_copy(s.zone_id);
    const PlayerEntity* p = copy ? player_of(s) : nullptr;
    if (!p || p->dead || p->transferring) continue;
    if (copy->home != 0) {  // Phase 86
      const Home* h = home_of(copy->home);
      if (h && (may_visit(*h, s) || s.is_admin)) {
        if (h->tier != copy->tier)
          if (const Zone* to = open_home(*h)) hall_move(s, *to);
        continue;
      }
      system_to(s, h ? h->owner + "'s door is shut to you now. You are shown out." : "This home is nobody's any more. You are shown out.");
      std::string why;
      if (Zone* z = zone_for(s)) z->leave_hall(s.entity, hall_door(s.char_id), *this, why);
      continue;
    }
    const Guild* g = guilds_.find(copy->guild);
    if (g && g->hall.tier > 0 && (g->hall.open || g->member(s.char_id) || s.is_admin)) {
      // The guild has a better one since: they are in that now.
      if (g->hall.tier != copy->tier)
        if (const Zone* to = open_hall(*g)) hall_move(s, *to);
      continue;
    }
    system_to(s, g && g->hall.tier > 0 ? "The doors of <" + g->name + "> are shut to all but its members. You are shown out." : "This hall is nobody's any more. You are shown out.");
    std::string why;
    if (Zone* z = zone_for(s)) z->leave_hall(s.entity, hall_door(s.char_id), *this, why);
  }
  process_transfers();
  std::vector<std::string> done;
  for (auto& [id, copy] : hall_copies_) {
    const Zone* z = zone(id);
    if (z && z->player_count() > 0) {
      copy.empty_since = -1.0;
      continue;
    }
    if (copy.empty_since < 0.0) copy.empty_since = now_;
    const Home* h = copy.home != 0 ? home_of(copy.home) : nullptr;  // Phase 86
    const Guild* g = copy.home != 0 ? nullptr : guilds_.find(copy.guild);
    const bool stands = h ? h->tier == copy.tier : g && g->hall.tier == copy.tier;
    if (!z || !stands || now_ - copy.empty_since >= static_cast<double>(h ? content_.homes.rules.empty_seconds : content_.halls.rules.empty_seconds)) done.push_back(id);
  }
  for (const std::string& id : done) close_hall(id);
}

// ---------------------------------------------------------------- what is shown of them

void GameServer::send_hall_state(Session& s) {
  const HallCopy* copy = hall_copy(s.zone_id);
  const Guild* g = copy ? guilds_.find(copy->guild) : nullptr;
  if (!g) return;
  proto::HallState m;
  m.guild = g->name;
  m.crest = g->hall.crest;
  for (const GuildTrophy& t : g->hall.trophies)
    if (t.place > 0 && content_.halls.trophy(t.id)) m.trophies.push_back(row_of(t));
  send(s.peer, m);
}

void GameServer::send_hall_window(Session& s, const NpcEntity& steward) {
  const PlayerEntity* p = player_of(s);
  if (!p) return;
  proto::HallWindow w;
  w.npc_id = steward.id;
  w.name = steward.def->name;
  w.text = steward.def->greeting;
  w.inside = hall_copy(s.zone_id) != nullptr;
  const Guild* mine = guilds_.of(s.char_id);
  const HallDef* first = content_.halls.hall(1);
  if (first) w.next = first->id;
  if (mine) {
    const GuildMember* me = mine->member(s.char_id);
    w.guild = mine->name;
    const HallDef* has = content_.halls.hall(mine->hall.tier);
    const HallDef* next = content_.halls.hall(mine->hall.tier + 1);
    w.hall = has ? has->id : "";
    w.next = next ? next->id : "";
    w.coin = mine->bank.coin;
    w.leads = me && me->rank == 0;
    w.keeps = me && guild_allows(content_.social, me->rank, GuildPerm::Hall);
    w.open = mine->hall.open;
    w.crest = mine->hall.crest;
    for (const GuildTrophy& t : mine->hall.trophies)
      if (content_.halls.trophy(t.id) && w.trophies.size() < static_cast<std::size_t>(kMostTrophies)) w.trophies.push_back(row_of(t));
  }
  for (const auto& [id, g] : guilds_.all()) {
    const HallDef* h = content_.halls.hall(g.hall.tier);
    if (!h || !g.hall.open || &g == mine) continue;
    const Zone* z = zone(hall_zone_id(g));
    w.guests.push_back({g.name, h->id, static_cast<std::uint8_t>(std::min<std::size_t>(z ? z->player_count() : 0, 255))});
  }
  // The liveliest first.
  std::stable_sort(w.guests.begin(), w.guests.end(), [](const proto::HallGuest& a, const proto::HallGuest& b) { return a.inside > b.inside; });
  if (const auto most = static_cast<std::size_t>(std::clamp(content_.halls.rules.most_guests_listed, 1, 32)); w.guests.size() > most) w.guests.resize(most);
  send(s.peer, w);
}

// The guild's hall, doors, crest or trophies are other than they were: stored, and shown to whoever is in the hall.
void GameServer::hall_changed(const Guild& g) {
  pending_banks_.insert(g.id);
  const std::string id = hall_zone_id(g);
  for (auto& [peer, s] : sessions_)
    if (s.state == State::InWorld && s.zone_id == id) send_hall_state(s);
}

void GameServer::zone_trophy_won(const PlayerEntity& p, const TrophyDef& t) {
  Guild* g = guilds_.of(p.char_id);
  if (!g) return;
  const HallDef* h = content_.halls.hall(g->hall.tier);
  if (!g->hall.win(t.id, p.name, unix_now() + wall_offset_, h ? static_cast<int>(h->plinths.size()) : 0)) return;
  spdlog::info("guild <{}> won the trophy '{}' by '{}'", g->name, t.id, p.name);
  guild_broadcast(*g, p.name + " has won the guild a trophy: " + t.name + "." +
                          (!h ? " A hall would have a place for it." : g->hall.find(t.id)->place > 0 ? " It stands in the hall." : " The hall's plinths are all taken: a steward can make room."));
  hall_changed(*g);
}

// ---------------------------------------------------------------- what players ask for

void GameServer::handle(Session& s, const proto::HallOpen& m) {
  Zone* z = world_action(s, "guild hall in wrong state");
  if (!z) return;
  if (!guilds_loaded_) return system_to(s, "Guilds are still being set up. Try again in a moment.");
  if (const NpcEntity* n = z->steward_open(s.entity, m.npc_id, *this)) send_hall_window(s, *n);
}

void GameServer::handle(Session& s, const proto::HallAct& m) {
  if (s.state != State::InWorld) {
    if (s.state != State::CharSelect) violation(s, "guild hall in wrong state");
    return;
  }
  if (!s.command_limiter.consume(1.0, now_)) return system_to(s, "You are sending commands too quickly.");
  if (m.act == 2) return hall_leave(s);
  if (m.act > 6) return system_to(s, "There is no such thing to do about a hall.");
  Zone* z = zone_for(s);
  const NpcEntity* n = z ? z->steward_open(s.entity, m.npc_id, *this) : nullptr;
  if (!n) return;
  if (!guilds_loaded_) return system_to(s, "Guilds are still being set up. Try again in a moment.");
  if (m.act == 1) {
    const Guild* theirs = guilds_.by_name(m.what);
    if (!theirs) return system_to(s, "There is no guild of that name.");
    return hall_enter(s, *theirs);
  }
  Guild* g = guilds_.of(s.char_id);
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild));
  if (m.act == 0) return hall_enter(s, *g);
  // While a change to the guild is being stored (it may be ending, or this member leaving) nothing else changes.
  if (guild_busy(s, g->id)) return;
  const GuildMember* me = g->member(s.char_id);
  if (m.act == 3) {
    if (!me || me->rank != 0) return system_to(s, "Only the guild's leader may buy a hall.");
    hall_buy(s, *g, m.what);
  } else {
    if (!me || !guild_allows(content_.social, me->rank, GuildPerm::Hall)) return system_to(s, "Your guild rank may not see to the hall.");
    if (m.act == 4) hall_doors(s, *g, m.value != 0);
    else if (m.act == 5) hall_crest(s, *g, m.value);
    else hall_trophy(s, *g, m.what, m.value);
  }
  send_hall_window(s, *n);
}

void GameServer::hall_buy(Session& s, Guild& g, const std::string& what) {
  const HallDef* next = content_.halls.hall(g.hall.tier + 1);
  if (!next) return system_to(s, "There is no better hall to be had.");
  if (next->id != what) return;  // what they saw offered: a second click, or an old window, does not buy the next one too
  if (!g.bank.take_coin(next->cost)) return system_to(s, "The guild bank does not hold the " + format_coin(next->cost) + " that " + next->name + " costs.");
  ++g.hall.tier;
  const bool furnished = !g.room.pieces.empty();
  g.room.pack_up();  // Phase 86: for its new places
  g.hall.fill(static_cast<int>(next->plinths.size()));
  g.bank.note(unix_now(), s.char_name, GuildBankKind::Hall, "", next->cost, content_.social.guild_bank_log);
  spdlog::info("'{}' bought the hall '{}' for the guild <{}>", s.char_name, next->id, g.name);
  guild_broadcast(g, s.char_name + " has bought the guild a hall: " + next->name + ". Any hall-steward shows you in, and the guild bank now has " +
                         std::to_string(guild_places(g)) + " places.");
  if (furnished) guild_broadcast(g, "The furniture was carried over: it is put away in the new hall.");
  hall_changed(g);
  guild_dirty(g.id);
  guild_bank_changed(s, g);
}

void GameServer::hall_doors(Session& s, Guild& g, bool open) {
  if (g.hall.tier <= 0) return system_to(s, "Your guild has no hall yet.");
  if (g.hall.open == open) return;
  g.hall.open = open;
  guild_broadcast(g, s.char_name + (open ? " has opened the hall's doors to everybody." : " has shut the hall's doors to all but members."));
  hall_changed(g);
}

void GameServer::hall_crest(Session& s, Guild& g, std::uint32_t crest) {
  if (!crest_allowed(content_.halls, crest)) return system_to(s, "Nobody could sew that.");
  if (g.hall.crest == crest) return;
  g.hall.crest = crest;
  guild_broadcast(g, s.char_name + (crest == 0 ? " has laid down the guild's crest." : " has given the guild a crest. It is on every member's cloak."));
  for (const auto& m : g.members)
    if (Session* ms = in_world_by_char(m.char_id)) set_guild_tag(*ms, g.name);
  hall_changed(g);
  guild_dirty(g.id);
}

void GameServer::hall_trophy(Session& s, Guild& g, const std::string& what, std::uint32_t place) {
  const HallDef* h = content_.halls.hall(g.hall.tier);
  if (!h) return system_to(s, "Your guild has no hall yet.");
  const int plinths = static_cast<int>(h->plinths.size());
  if (place > static_cast<std::uint32_t>(plinths) || !g.hall.stand(what, static_cast<int>(place), plinths)) return system_to(s, "That cannot stand there.");
  hall_changed(g);
}

// /hall: into your guild's, from any city. /hall GUILD: into another's. /hall leave
bool GameServer::hall_command(Session& s, const Command& c) {
  if (c.name != "hall" && c.name != "guildhall") return false;
  if (!guilds_loaded_) return system_to(s, "Guilds are still being set up. Try again in a moment."), true;
  if (c.arg(0) == "leave" || c.arg(0) == "exit") return hall_leave(s), true;
  const std::string who = normalize_guild_name(c.rest);
  const Guild* g = who.empty() ? guilds_.of(s.char_id) : guilds_.by_name(who);
  if (!g) return system_to(s, who.empty() ? std::string(guild_error_text(GuildError::NotInGuild)) : "There is no guild of that name."), true;
  hall_enter(s, *g);
  return true;
}

// /gm hall set 0-3 | trophy ID|all : of the game master's own guild.
void GameServer::gm_hall(Session& s, const Command& c) {
  Guild* g = guilds_loaded_ ? guilds_.of(s.char_id) : nullptr;
  if (!g) return system_to(s, guild_error_text(GuildError::NotInGuild));
  const std::string& what = c.arg(1);
  const std::string& arg = c.arg(2);
  const auto plinths = [&] {
    const HallDef* h = content_.halls.hall(g->hall.tier);
    return h ? static_cast<int>(h->plinths.size()) : 0;
  };
  if (what == "set" && arg.size() == 1 && arg[0] >= '0' && arg[0] <= '0' + static_cast<char>(content_.halls.halls.size())) {
    // (Not to a smaller one with more in the bank than it would hold.)
    const int tier = arg[0] - '0';
    Guild as = *g;
    as.hall.tier = tier;
    if (!g->bank.items.empty() && g->bank.items.rbegin()->first >= guild_places(as)) return system_to(s, "There are things in the bank beyond what that hall has places for.");
    if (tier != g->hall.tier) g->room.pack_up();
    g->hall.tier = tier;
    for (GuildTrophy& t : g->hall.trophies)
      if (t.place > plinths()) t.place = 0;
    g->hall.fill(plinths());
  } else if (what == "trophy" && (arg == "all" || content_.halls.trophy(arg))) {
    for (const TrophyDef& t : content_.halls.trophies)
      if (arg == "all" || arg == t.id) g->hall.win(t.id, s.char_name, unix_now() + wall_offset_, plinths());
  } else {
    std::string ids;
    for (const TrophyDef& t : content_.halls.trophies) ids += (ids.empty() ? "" : ", ") + t.id;
    return system_to(s, "Usage: /gm hall set 0-" + std::to_string(content_.halls.halls.size()) + " | trophy ID or all. Trophies: " + ids);
  }
  audit(s, "hall", g->name, what + " " + arg);
  hall_changed(*g);
  guild_dirty(g->id);
  system_to(s, "Done.");
}

}  // namespace ef::game
