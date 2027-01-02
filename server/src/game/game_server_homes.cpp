// GameServer, Phase 86: homes, and the furniture in them and in guild halls. What there is and where it may stand is homes.hpp's (pure).
// This file is the deed-keepers' side of it (selling homes, who may come in), and every move of a piece between a pack, a room and what
// is put away there. While somebody is in a home it is one of the hall copies (game_server_halls.cpp sees to those). A home is stored
// in one transaction with the pack its things came out of (flush_item_saves), a hall's furniture with its guild's bank.
#include <algorithm>
#include <cmath>

#include <spdlog/spdlog.h>

#include "game/game_server.hpp"
#include "game/rules.hpp"

namespace ef::game {

namespace {
constexpr float kChestReach = 4.0f;  // from how far a chest is opened (and it shuts a little further off)
std::string home_zone_id(const Home& h) { return "home:" + std::to_string(h.char_id) + ":" + std::to_string(h.tier); }
constexpr const char* kSettingUp = "Homes are still being set up. Try again in a moment.";

// Together again from the first place on, so that none lies beyond what fewer chests hold.
void close_up(std::map<int, GuildBankStack>& store) {
  std::map<int, GuildBankStack> next;
  for (auto& [slot, it] : store) next.emplace(static_cast<int>(next.size()), std::move(it));
  store = std::move(next);
}
}  // namespace

// ---------------------------------------------------------------- whose they are

db::HomeRecord GameServer::home_record(const Home& h) {
  db::HomeRecord r;
  r.char_id = h.char_id;
  r.owner = h.owner;
  r.tier = h.tier;
  r.door = static_cast<int>(h.door);
  r.friends = home_friends_to_json(h.friends);
  r.room = h.room.to_json();
  r.store = home_store_to_json(h.store);
  return r;
}

void GameServer::load_homes() {
  homes_loading_ = true;
  db_.post([this](db::Repository& repo, db::DbWorker& w) {
    auto rows = repo.load_homes();
    w.complete([this, rows = std::move(rows)] {
      homes_loading_ = false;
      if (!rows) {
        spdlog::error("loading homes failed; retrying in 10 s");
        home_retry_tick_ = tick_ + 10 * std::max<std::uint32_t>(1, cfg_.tick_rate);
        return;
      }
      for (const auto& r : *rows) {
        Home h;
        h.char_id = r.char_id;
        h.owner = r.owner;
        h.tier = std::clamp(r.tier, 0, static_cast<int>(content_.homes.homes.size()));
        h.door = static_cast<HomeDoor>(std::clamp(r.door, 0, 3));
        h.friends = home_friends_from_json(r.friends);
        h.room = FurnishedRoom::from_json(r.room, content_.homes);
        h.store = home_store_from_json(r.store);
        homes_[h.char_id] = std::move(h);
      }
      homes_loaded_ = true;
      if (!homes_.empty()) spdlog::info("restored {} home(s)", homes_.size());
      for (const auto& [peer, s] : sessions_)
        if (s.state == State::InWorld) home_friends(s);
    });
  });
}

Home* GameServer::home_of(std::int64_t char_id) {
  const auto it = homes_.find(char_id);
  return it == homes_.end() || it->second.tier <= 0 ? nullptr : &it->second;
}

bool GameServer::may_visit(const Home& h, const Session& s) const {
  if (h.tier <= 0) return false;
  if (h.char_id == s.char_id) return true;
  switch (h.door) {
    case HomeDoor::Nobody: return false;
    case HomeDoor::Friends: return std::find(h.friends.begin(), h.friends.end(), s.char_name) != h.friends.end();
    case HomeDoor::Guild: {
      const Guild* theirs = guilds_loaded_ ? guilds_.of(h.char_id) : nullptr;
      return theirs && theirs == guilds_.of(s.char_id);
    }
    case HomeDoor::Anyone: return true;
  }
  return false;
}

// Their friends as they are now: whoever comes while they are away is let in by this.
void GameServer::home_friends(const Session& s) {
  Home* h = home_of(s.char_id);
  if (!h || h->friends == s.social.friends) return;
  h->friends = s.social.friends;
  pending_homes_.insert(h->char_id);
}

// ---------------------------------------------------------------- the rooms themselves

Zone* GameServer::open_home(const Home& h) {
  const HomeDef* d = content_.homes.home(h.tier);
  if (!d) return nullptr;
  const std::string id = home_zone_id(h);
  if (Zone* z = zone(id)) return z;
  HallCopy copy;
  copy.home = h.char_id;
  copy.tier = h.tier;
  copy.def = home_zone(*d, id, h.owner + "'s Home");
  if (!copy.def) return nullptr;
  copy.plan = std::make_unique<RoomPlan>(home_plan(*d));
  const ZoneDef& zd = *copy.def;
  hall_copies_[id] = std::move(copy);
  Zone* z = add_zone(zd, event_rng_.next());
  furniture_stands(id);
  spdlog::info("home '{}' opened: {} of '{}'", id, d->id, h.owner);
  return z;
}

// The furniture of the room this zone is, and whether there is such a room.
FurnishedRoom* GameServer::room_in(const HallCopy& copy) {
  if (copy.home != 0) {
    Home* h = home_of(copy.home);
    return h && h->tier == copy.tier ? &h->room : nullptr;
  }
  Guild* g = guilds_.find(copy.guild);
  return g && g->hall.tier == copy.tier ? &g->room : nullptr;
}

// What stands there blocks the way from now on.
void GameServer::furniture_stands(const std::string& zone_id) {
  const HallCopy* copy = hall_copy(zone_id);
  Zone* z = copy ? zone(zone_id) : nullptr;
  const FurnishedRoom* r = z ? room_in(*copy) : nullptr;
  if (!r) return;
  std::vector<Obstacle> circles;
  std::vector<WallBox> boxes;
  RoomPlan::blockers(*r, content_.homes, circles, boxes);
  z->set_furniture(circles, boxes);
}

void GameServer::home_enter(Session& s, const Home& h) {
  Zone* here = zone_for(s);
  const PlayerEntity* p = player_of(s);
  if (!here || !p) return;
  const bool own = h.char_id == s.char_id;
  if (!may_visit(h, s)) return system_to(s, h.owner + "'s door is shut to you.");
  if (here->def().kind != "hub" && here->def().kind != "hall") return system_to(s, "Only from a city do the deed-keepers show anybody the way.");
  if (p->dead) return system_to(s, "You are dead.");
  if (p->transferring) return system_to(s, "You are on your way already.");
  if (here->player_in_combat(p->id)) return system_to(s, "Not in the middle of a fight.");
  if (s.zone_id == home_zone_id(h)) return system_to(s, "You are in it.");
  Zone* to = open_home(h);
  if (!to) return system_to(s, "That home cannot be opened just now.");
  std::size_t inside = 0;
  for (const auto& [id, copy] : hall_copies_)
    if (const Zone* z = copy.home == h.char_id ? zone(id) : nullptr) inside += z->player_count();
  if (!own && inside >= static_cast<std::size_t>(content_.homes.rules.visitors)) return system_to(s, "There are as many in there as there is room for.");
  if (here->def().kind == "hub") hall_from_[s.char_id] = {s.zone_id, p->pos, p->yaw};
  hall_move(s, *to);
  process_transfers();
}

// ---------------------------------------------------------------- what is shown of them

void GameServer::send_home_window(Session& s, const NpcEntity& keeper) {
  proto::HomeWindow w;
  w.npc_id = keeper.id;
  w.name = keeper.def->name;
  w.text = keeper.def->greeting;
  const Home* mine = home_of(s.char_id);
  if (const HomeDef* d = mine ? content_.homes.home(mine->tier) : nullptr) {
    w.home = d->id;
    w.door = static_cast<std::uint8_t>(mine->door);
    w.pieces = static_cast<std::uint16_t>(mine->room.pieces.size());
    w.stored = static_cast<std::uint16_t>(mine->store.size());
  }
  // The liveliest first, and then those who let in fewer than everybody.
  std::vector<std::pair<std::size_t, const Home*>> open;
  for (const auto& [id, h] : homes_) {
    if (id == s.char_id || !may_visit(h, s)) continue;
    const Zone* z = zone(home_zone_id(h));
    open.emplace_back(z ? z->player_count() : 0, &h);
  }
  std::stable_sort(open.begin(), open.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second->door < b.second->door; });
  if (const auto most = static_cast<std::size_t>(std::clamp(content_.homes.rules.most_guests_listed, 1, 24)); open.size() > most) open.resize(most);
  for (const auto& [inside, h] : open)
    if (const HomeDef* d = content_.homes.home(h->tier)) w.guests.push_back({h->owner.substr(0, 32), d->id, static_cast<std::uint8_t>(std::min<std::size_t>(inside, 255))});
  send(s.peer, w);
}

void GameServer::send_room_state(Session& s) {
  const HallCopy* copy = hall_copy(s.zone_id);
  const FurnishedRoom* r = copy && copy->plan ? room_in(*copy) : nullptr;
  if (!r) return;
  proto::RoomState m;
  const Home* home = copy->home != 0 ? home_of(copy->home) : nullptr;
  const Guild* g = home ? nullptr : guilds_.find(copy->guild);
  m.owner = home ? home->owner.substr(0, 32) : g ? g->name : "";
  if (home) {
    m.may = m.may_take = home->char_id == s.char_id;
  } else if (const GuildMember* me = g ? g->member(s.char_id) : nullptr) {
    m.may = guild_allows(content_.social, me->rank, GuildPerm::Hall);
    m.may_take = me->rank == 0;
  }
  m.most = static_cast<std::uint8_t>(std::clamp(copy->plan->most(), 0, 255));
  std::map<std::string_view, std::uint8_t> kinds;
  for (const Furnishing& f : r->pieces) {
    if (m.pieces.size() >= static_cast<std::size_t>(kMostPieces)) break;
    const auto [it, added] = kinds.emplace(f.item, static_cast<std::uint8_t>(m.items.size()));
    if (added) m.items.push_back(f.item);
    m.pieces.push_back({f.uid, it->second, f.x, static_cast<std::int32_t>(std::lround(copy->plan->height(*r, content_.homes, f) * 100.0f)), f.z, static_cast<std::uint8_t>(f.turn)});
  }
  if (m.may) {
    m.crate_most = static_cast<std::uint16_t>(content_.homes.rules.crate);
    for (const auto& [item, n] : r->crate)
      if (m.crate.size() < 200) m.crate.push_back({item, static_cast<std::uint16_t>(std::clamp(n, 1, 65535))});
  }
  if (home && m.may) {
    m.door = static_cast<std::uint8_t>(home->door);
    m.holds = static_cast<std::uint8_t>(home_holds(*home, content_.homes));
    if (const PlayerEntity* p = player_of(s))
      for (const TrophyDef& t : content_.halls.trophies) {
        const std::string id = std::string(kTrophyPiece) + t.id;
        if (m.trophies.size() < 64 && has_won(*p, t) && std::none_of(r->pieces.begin(), r->pieces.end(), [&](const Furnishing& f) { return f.item == id; })) m.trophies.push_back(t.id);
      }
  }
  send(s.peer, m);
}

bool GameServer::has_won(const PlayerEntity& p, const TrophyDef& t) const {
  if (!t.by_event) return std::any_of(t.mobs.begin(), t.mobs.end(), [&](const std::string& m) { return p.quests.has_slain(m); });
  std::string_view of = tally::kEventRaid;
  if (t.event == EventKind::Rift) of = tally::kEventRift;
  else if (t.event == EventKind::Giant) of = tally::kEventGiant;
  else if (t.event == EventKind::Siege) of = tally::kEventSiege;
  return p.quests.deeds().count(of) > 0;
}

// The furniture is other than it was: in the way or not, stored, and shown to whoever is in there.
void GameServer::room_changed(const HallCopy& copy, const std::string& zone_id) {
  if (copy.home != 0) pending_homes_.insert(copy.home);
  else pending_banks_.insert(copy.guild);
  furniture_stands(zone_id);
  for (auto& [peer, s] : sessions_)
    if (s.state == State::InWorld && s.zone_id == zone_id) send_room_state(s);
}

// ---------------------------------------------------------------- what players ask for

void GameServer::handle(Session& s, const proto::HomeOpen& m) {
  Zone* z = world_action(s, "home in wrong state");
  if (!z) return;
  if (!homes_loaded_) return system_to(s, kSettingUp);
  if (const NpcEntity* n = z->deedkeeper_open(s.entity, m.npc_id, *this)) send_home_window(s, *n);
}

void GameServer::handle(Session& s, const proto::HomeAct& m) {
  if (s.state != State::InWorld) {
    if (s.state != State::CharSelect) violation(s, "home in wrong state");
    return;
  }
  if (!s.command_limiter.consume(1.0, now_)) return system_to(s, "You are sending commands too quickly.");
  if (m.act == 2) return hall_leave(s);
  if (m.act > 4) return system_to(s, "There is no such thing to do about a home.");
  if (!homes_loaded_) return system_to(s, kSettingUp);
  Home* mine = home_of(s.char_id);
  if (const HallCopy* here = hall_copy(s.zone_id); m.act == 4 && mine && here && here->home == s.char_id) {
    home_door(s, *mine, m.value);
    return send_room_state(s);
  }
  Zone* z = zone_for(s);
  const NpcEntity* n = z ? z->deedkeeper_open(s.entity, m.npc_id, *this) : nullptr;
  if (!n) return;
  if (m.act == 1) return home_visit(s, m.what);
  if (m.act == 3) {
    home_buy(s, m.what);
  } else {
    if (!mine) return system_to(s, "You have no home yet.");
    if (m.act == 0) return home_enter(s, *mine);
    home_door(s, *mine, m.value);
  }
  send_home_window(s, *n);
}

void GameServer::home_visit(Session& s, const std::string& who) {
  for (const auto& [id, h] : homes_)
    if (h.tier > 0 && h.owner == who) return home_enter(s, h);
  system_to(s, who + " has no home that anybody knows of.");
}

void GameServer::home_buy(Session& s, const std::string& what) {
  Zone* z = zone_for(s);
  const PlayerEntity* p = player_of(s);
  const int tier = content_.homes.tier_of(what);
  const Home* has = home_of(s.char_id);
  const HomeDef* next = content_.homes.home(tier);
  if (!z || !p || !next || tier <= (has ? has->tier : 0)) return;  // (an old window, or a second click)
  const HomeDef& d = *next;
  const HomeDef* old = has ? content_.homes.home(has->tier) : nullptr;
  const std::uint64_t cost = d.cost - std::min(d.cost, old ? old->cost : 0);  // what the old one cost counts
  if (p->trade != 0) return system_to(s, "Finish your trade first.");
  if (p->coin < cost) return system_to(s, d.name + " costs " + format_coin(cost) + ", which you do not carry.");
  z->take_coin(s.entity, cost);
  Home& h = homes_[s.char_id];
  const bool first = h.tier == 0;
  h.char_id = s.char_id;
  h.owner = s.char_name;
  h.tier = tier;
  h.friends = s.social.friends;
  const bool had = !h.room.pieces.empty();
  h.room.pack_up();
  close_up(h.store);
  pending_homes_.insert(s.char_id);
  mark_dirty(s);
  flush_item_saves();
  spdlog::info("'{}' bought the home '{}' for {} copper", s.char_name, d.id, cost);
  system_to(s, d.name + " is yours, for good: there is no rent. Any deed-keeper shows you in, and so does /home in any city.");
  if (first) system_to(s, "Furniture out of your pack goes wherever you like in it. Nobody else may come in until you say so.");
  else if (had) system_to(s, "Your furniture was carried over: it is put away there, and waits for its new places." + std::string(h.store.empty() ? "" : " What your chests held is safe: stand one up to get at it."));
}

void GameServer::home_door(Session& s, Home& h, std::uint32_t who) {
  if (who > 3) return;
  if (h.door == static_cast<HomeDoor>(who)) return;
  h.door = static_cast<HomeDoor>(who);
  h.friends = s.social.friends;
  pending_homes_.insert(h.char_id);
  constexpr const char* kSays[] = {"Nobody but you may come into your home now.", "Your friends may come into your home now.", "Your guild may come into your home now.",
                                   "Anybody may come into your home now."};
  system_to(s, kSays[who]);
}

// /home: into your own, from any city. /home NAME: into another's. /home leave
bool GameServer::home_command(Session& s, const Command& c) {
  if (c.name != "home" && c.name != "house") return false;
  if (!homes_loaded_) return system_to(s, kSettingUp), true;
  if (c.arg(0) == "leave" || c.arg(0) == "exit") return hall_leave(s), true;
  if (const std::string who = list_name(c.arg(0)); !who.empty()) return home_visit(s, who), true;
  const Home* h = home_of(s.char_id);
  if (!h) return system_to(s, "You have no home yet. The deed-keepers in the cities sell them."), true;
  home_enter(s, *h);
  return true;
}

// /gm home 0-3: of the game master's own.
void GameServer::gm_home(Session& s, const Command& c) {
  const std::string& arg = c.arg(1);
  const int most = static_cast<int>(content_.homes.homes.size());
  if (!homes_loaded_ || arg.size() != 1 || arg[0] < '0' || arg[0] > '0' + static_cast<char>(most)) return system_to(s, "Usage: /gm home 0-" + std::to_string(most));
  Home& h = homes_[s.char_id];
  h.char_id = s.char_id;
  h.owner = s.char_name;
  h.tier = arg[0] - '0';
  h.friends = s.social.friends;
  h.room.pack_up();
  close_up(h.store);
  pending_homes_.insert(s.char_id);
  audit(s, "home", s.char_name, arg);
  system_to(s, "Done.");
}

void GameServer::handle(Session& s, const proto::Furnish& m) {
  Zone* z = item_action(s, "furniture in wrong state");
  if (!z) return;
  if (!s.furnish_limiter.consume(1.0, now_)) return system_to(s, "One piece after the other.");
  const std::string zone_id = s.zone_id;
  const HallCopy* copy = hall_copy(zone_id);
  FurnishedRoom* room = copy && copy->plan ? room_in(*copy) : nullptr;
  const PlayerEntity* p = player_of(s);
  if (!room || !p) return system_to(s, "Furniture goes into your home, or into your guild's hall.");
  if (p->dead || p->transferring) return;
  Home* home = copy->home != 0 ? home_of(copy->home) : nullptr;
  Guild* g = home ? nullptr : guilds_.find(copy->guild);
  bool takes = home != nullptr;
  if (home) {
    if (home->char_id != s.char_id) return system_to(s, "Only " + home->owner + " furnishes this home.");
  } else {
    const GuildMember* me = g ? g->member(s.char_id) : nullptr;
    if (!me || !guild_allows(content_.social, me->rank, GuildPerm::Hall)) return system_to(s, "Your guild rank may not see to the hall.");
    if (guild_busy(s, g->id)) return;
    takes = me->rank == 0;
  }
  const HomeContent& H = content_.homes;
  const std::string what = m.item_id;
  const ItemDef* d = content_.find_item(what);
  const std::vector<Vec3> people = z->standing();
  const int most_put_away = H.rules.crate;
  const int turn = m.turn % kPieceTurns;
  std::string why;
  const auto no = [&] { system_to(s, why); };
  const auto in_pack = [&]() -> int {  // how many of it lie in that slot, if they may go in here (else says why not)
    if (!d || d->kind != "furniture") return system_to(s, "That is no furniture."), 0;
    return home ? z->can_store_at_home(s.entity, m.slot, what, *this) : z->can_bank_for_guild(s.entity, m.slot, what, *this);
  };
  bool packs = false;  // a pack changed too
  switch (m.act) {
    case 0: {
      if (in_pack() <= 0) return;
      FurnishedRoom next = *room;
      if (!copy->plan->place(next, H, what, m.x, m.z, turn, people, why)) return no();
      if (!z->take_for_guild(s.entity, m.slot, 1)) return;
      *room = std::move(next);
      packs = true;
      break;
    }
    case 1: {
      FurnishedRoom next = *room;
      if (!next.unstow(what, 1)) return system_to(s, "That is not put away here any more.");
      if (!copy->plan->place(next, H, what, m.x, m.z, turn, people, why)) return no();
      *room = std::move(next);
      break;
    }
    case 2:
      if (!copy->plan->move(*room, H, m.uid, m.x, m.z, turn, people, why)) return no();
      break;
    case 3: {
      FurnishedRoom next = *room;
      const std::vector<Furnishing> taken = RoomPlan::take(next, H, m.uid);
      if (taken.empty()) return system_to(s, "That is not there any more.");
      for (const Furnishing& f : taken) next.stow(f.item, 1);
      if (next.crated() > most_put_away && next.crated() > room->crated())
        return system_to(s, "There is no more room for what is put away here (" + std::to_string(most_put_away) + " pieces).");
      if (home && !home->store.empty()) {
        Home as = *home;
        as.room = next;
        if (static_cast<int>(home->store.size()) > home_holds(as, H)) return system_to(s, "There are things in your chests that the others would have no room for. Take some out first.");
        close_up(home->store);
      }
      *room = std::move(next);
      break;
    }
    case 4:
      if (!takes) return system_to(s, "Only the guild's leader may take furniture out of the hall.");
      if (!room->crate.contains(what)) return system_to(s, "That is not put away here any more.");
      if (!z->give_from_auction(s.entity, {what, 1, 0}, 0, *this)) return;  // told why
      room->unstow(what, 1);
      packs = true;
      break;
    case 5: {
      const int n = std::min(in_pack(), most_put_away - room->crated());
      if (n <= 0) {
        if (most_put_away <= room->crated()) system_to(s, "There is no more room for what is put away here (" + std::to_string(most_put_away) + " pieces).");
        return;
      }
      if (!z->take_for_guild(s.entity, m.slot, n)) return;
      room->stow(what, n);
      packs = true;
      break;
    }
    case 6: {
      const TrophyDef* t = content_.halls.trophy(what);
      const std::string piece = std::string(kTrophyPiece) + what;
      if (!home || !t || !has_won(*p, *t)) return system_to(s, "You have won no such trophy.");
      if (std::any_of(room->pieces.begin(), room->pieces.end(), [&](const Furnishing& f) { return f.item == piece; })) return system_to(s, "It stands here already.");
      if (!copy->plan->place(*room, H, piece, m.x, m.z, turn, people, why)) return no();
      break;
    }
    default: return system_to(s, "There is no such thing to do with furniture.");
  }
  if (packs) mark_dirty(s);
  room_changed(*copy, zone_id);
  if (packs) flush_item_saves();  // (both sides of it at once; what only moves about is stored within the second)
}

// The home they are in, if it is theirs and the chest they have open stands there and is near.
Home* GameServer::home_chest(Session& s, std::uint32_t uid, float reach) {
  const HallCopy* copy = hall_copy(s.zone_id);
  Home* h = copy && copy->home == s.char_id ? home_of(s.char_id) : nullptr;
  const PlayerEntity* p = player_of(s);
  const Furnishing* f = h && p && !p->dead && h->tier == copy->tier ? h->room.find(uid) : nullptr;
  const FurnitureDef* d = f ? content_.homes.piece(f->item) : nullptr;
  if (!d || d->holds <= 0) return nullptr;
  return std::hypot(p->pos.x - static_cast<float>(f->x) / 100.0f, p->pos.z - static_cast<float>(f->z) / 100.0f) <= reach ? h : nullptr;
}

void GameServer::send_home_store(Session& s, const Home& h) {
  proto::HomeStore m;
  m.places = static_cast<std::uint8_t>(home_holds(h, content_.homes));
  for (const auto& [slot, it] : h.store)
    if (m.items.size() < static_cast<std::size_t>(kMostStored)) m.items.push_back({static_cast<std::uint8_t>(slot), it.item_id, static_cast<std::uint16_t>(it.count)});
  send(s.peer, m);
}

void GameServer::handle(Session& s, const proto::HomeStoreOpen& m) {
  if (!world_action(s, "chest in wrong state")) return;
  s.chest_open = 0;
  if (m.uid == 0) return;
  const Home* h = home_chest(s, m.uid, kChestReach);
  if (!h) return system_to(s, "You are not near enough to a chest of your own.");
  s.chest_open = m.uid;
  send_home_store(s, *h);
}

void GameServer::handle(Session& s, const proto::HomeStoreMove& m) {
  Zone* z = item_action(s, "chest in wrong state");
  if (!z) return;
  Home* h = s.chest_open != 0 ? home_chest(s, s.chest_open, kChestReach + 1.5f) : nullptr;
  if (!h) {
    s.chest_open = 0;
    send(s.peer, proto::HomeStore{});
    return system_to(s, "You are not near enough to a chest of your own.");
  }
  const ItemDef* d = content_.find_item(m.item_id);
  if (!d) return system_to(s, "That item no longer exists.");
  if (m.deposit) {
    const int have = z->can_store_at_home(s.entity, m.slot, m.item_id, *this);
    if (have <= 0) return;  // told why
    const int n = m.count == 0 ? have : std::min<int>(m.count, have);
    std::map<int, GuildBankStack> next = h->store;
    if (static_cast<int>(next.size()) > home_holds(*h, content_.homes) || !put_stacks(next, d->id, n, d->stack, home_holds(*h, content_.homes))) return system_to(s, "Your chests have no room for that.");
    if (!z->take_for_guild(s.entity, m.slot, n)) return;
    h->store = std::move(next);
  } else {
    const GuildBankStack moved = peek_stack(h->store, m.slot, m.item_id, m.count);
    if (moved.count <= 0) return send_home_store(s, *h);
    if (!z->give_from_auction(s.entity, {moved.item_id, moved.count, 0}, 0, *this)) return;  // told why
    take_stack(h->store, m.slot, moved.count);
  }
  pending_homes_.insert(h->char_id);
  mark_dirty(s);
  flush_item_saves();
  send_home_store(s, *h);
}

}  // namespace ef::game
