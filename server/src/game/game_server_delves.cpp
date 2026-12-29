// GameServer, Phase 66: delves. How a floor is made and what it pays is delves.hpp's (pure), and how one goes on is its
// zone's (zone_delves.cpp). This file is the wardens' side of it: which ways down they offer to whom, making the floors and
// taking them away again, who may join, go deeper and leave, and the week's list of who went deepest.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>

#include <spdlog/spdlog.h>

#include "game/game_server.hpp"

namespace ef::game {

namespace {

std::int64_t unix_now() { return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(); }

constexpr float kTogether = 40.0f;  // metres: so near the one who opens it, the rest of the group comes along

db::DelveMarkRecord row_of(const DelveMark& m, bool solo) { return {m.week, m.char_id, m.name, m.depth, m.seconds, m.party, m.cleared_at, solo}; }

std::string floor_words(const std::string& place, int depth) { return place + ", floor " + std::to_string(depth); }

proto::DelveRank rank_of(const DelveMark& m) {
  return {m.name.substr(0, 32), static_cast<std::uint8_t>(std::clamp(m.depth, 0, 255)), static_cast<std::uint16_t>(std::clamp(m.seconds, 0, 65535)),
          static_cast<std::uint8_t>(std::clamp(m.party, 1, 255))};
}

}  // namespace

// ---------------------------------------------------------------- what there is to choose from

int GameServer::delve_most(const PlayerEntity& p) const { return std::clamp(p.quests.deeds().count(tally::kDelveDepth) + 1, 1, kDelveDeepest); }

GameServer::DelveChoice& GameServer::delve_choice(std::int64_t char_id) {
  DelveChoice& c = delve_choices_[char_id];
  if (c.seed == 0) c.seed = event_rng_.next() | 1;
  return c;
}

std::vector<GameServer::Session*> GameServer::delve_party(Session& s) {
  std::vector<Session*> out{&s};
  Zone* z = zone_for(s);
  const PlayerEntity* me = z ? z->find(s.entity) : nullptr;
  const Group* g = groups_.group_of(s.char_id);
  if (!me || !g || g->leader != s.char_id) return out;  // (Phase 68: only whoever leads a group takes it anywhere; the others may follow)
  for (const auto& m : g->members) {
    Session* o = m.char_id == s.char_id ? nullptr : session_of_char(m.char_id);
    const PlayerEntity* p = o && !o->lingering && o->zone_id == s.zone_id ? z->find(o->entity) : nullptr;
    if (p && !p->dead && !p->transferring && !z->player_in_combat(p->id) && horizontal_distance(p->pos, me->pos) <= kTogether) out.push_back(o);
  }
  if (out.size() > static_cast<std::size_t>(kDelvePlayers)) out.resize(static_cast<std::size_t>(kDelvePlayers));
  return out;
}

int GameServer::delve_company(const std::vector<Session*>& party) {
  int companions = 0;
  for (Session* s : party)
    if (const PlayerEntity* p = player_of(*s)) companions += static_cast<int>(p->companions.size());
  return std::clamp(event_company(static_cast<int>(party.size()), companions), 1, kDelvePlayers);
}

std::int64_t GameServer::delve_week() const { return quest_week(quest_day(unix_now() + wall_offset_, content_.rules.quests.daily_reset_hour)); }

void GameServer::send_delve_offers(Session& s, const NpcEntity& warden, int depth) {
  const PlayerEntity* p = player_of(s);
  if (!p) return;
  const DelveContent& dc = content_.delves;
  const int most = delve_most(*p);
  depth = depth <= 0 ? most : std::min(depth, most);
  const std::vector<Session*> party = delve_party(s);
  int level = p->level;
  for (Session* o : party)
    if (const PlayerEntity* q = player_of(*o)) level = std::max(level, q->level);
  proto::DelveOffers m;
  m.npc_id = warden.id;
  m.title = warden.def->name;
  m.text = warden.def->greeting;
  m.depth = static_cast<std::uint8_t>(depth);
  m.most = static_cast<std::uint8_t>(most);
  const int at = delve_level(dc.rules, level, depth, content_.rules.max_level);
  m.level = static_cast<std::uint8_t>(std::clamp(at, 1, 255));
  m.party = static_cast<std::uint8_t>(party.size());
  if (const DelveTally* t = dc.tally_for(at)) m.tally = t->item;
  m.tallies = static_cast<std::uint8_t>(std::clamp(delve_pay(dc.rules, at, depth, {}, false, delve_elder(dc.rules, depth)).tallies, 0, 255));
  const DelveChoice& c = delve_choice(s.char_id);
  for (const DelveWay& w : delve_ways(dc, depth, c.seed, c.last_place)) {
    proto::DelveWay out;
    out.place = w.place->id;
    out.name = w.place->name;
    out.text = w.place->text;
    for (const DelveTwist* t : w.twists) out.twists.push_back({t->name, t->text});
    if (w.goal) {  // Phase 76
      out.goal = static_cast<std::uint8_t>(w.goal->kind);
      out.goal_name = w.goal->name;
      out.goal_text = w.goal->text;
    }
    if (const MobDef* k = w.elder ? delve_keeper(content_, *w.place, at, true) : nullptr) out.elder = k->name.substr(0, 48);
    m.ways.push_back(std::move(out));
  }
  if (const DelveRun* run = delve_open_to(s)) {
    m.open = zone_display(run->zone);
    m.run = run->id;
  }
  m.list_ready = delve_marks_loaded_;
  const std::int64_t week = delve_week();
  for (const DelveMark& r : delve_list_.top(week, dc.rules.list_size)) m.week.push_back(rank_of(r));
  for (const DelveMark& r : delve_list_.top(week - 1, 3)) m.last_week.push_back(rank_of(r));
  m.place = static_cast<std::uint16_t>(std::clamp(delve_list_.place(week, s.char_id), 0, 65535));
  if (const DelveMark* own = delve_list_.find(week, s.char_id)) m.own.push_back(rank_of(*own));
  for (const DelveMark& r : delve_solo_.top(week, dc.rules.list_size)) m.solo.push_back(rank_of(r));  // Phase 76
  m.solo_place = static_cast<std::uint16_t>(std::clamp(delve_solo_.place(week, s.char_id), 0, 65535));
  if (const DelveMark* own = delve_solo_.find(week, s.char_id)) m.solo_own.push_back(rank_of(*own));
  m.week_left = static_cast<std::uint32_t>(std::max<std::int64_t>(0, quest_week_left(unix_now() + wall_offset_, content_.rules.quests.daily_reset_hour)));
  send(s.peer, m);
}

// ---------------------------------------------------------------- floors

GameServer::DelveRun* GameServer::delve_run_of(const std::string& zone_id) {
  const auto it = std::find_if(delves_.begin(), delves_.end(), [&](const auto& r) { return r->zone == zone_id; });
  return it == delves_.end() ? nullptr : it->get();
}

const Destination* GameServer::delve_door(const std::string& zone_id) const {
  if (!delve_defs_.contains(zone_id)) return nullptr;
  const auto it = zones_.find(zone_id);
  return it == zones_.end() || !it->second->delve() ? nullptr : &it->second->delve()->setup.door;
}

Zone* GameServer::add_delve_floor(DelveRun& run, const DelveWay& way, int depth, int party_level, int company) {
  const DelveRules& R = content_.delves.rules;
  DelveSetup setup;
  setup.place = way.place;
  setup.twists = way.twists;
  setup.depth = depth;
  setup.level = delve_level(R, party_level, depth, content_.rules.max_level);
  setup.company = company;
  setup.leader = run.leader;
  setup.door = run.door;
  setup.goal = way.goal;
  setup.elder = way.elder;
  const std::string id = "delve:" + std::to_string(run.id) + ":" + std::to_string(depth);
  std::unique_ptr<ZoneDef> def = delve_zone(*way.place, id, floor_words(way.place->name, depth), delve_rooms(R, depth), way.seed, setup.level, way.elder);
  if (!def || zones_.contains(id)) {
    spdlog::error("delve floor '{}' ({}) could not be made", id, way.place->id);
    return nullptr;
  }
  const ZoneDef& zd = *def;
  delve_defs_[id] = std::move(def);
  Zone* z = add_zone(zd, event_rng_.next());
  z->start_delve(std::move(setup));
  run.zone = id;
  run.depth = depth;
  run.on_floor.clear();
  run.shared = false;
  run.settled = false;
  run.empty_since = -1.0;
  spdlog::info("delve floor '{}' opened: {} (seed {}, level {}, company {}, {} mobs)", id, way.place->id, way.seed, z->delve()->setup.level, company, z->mob_count());
  return z;
}

void GameServer::delve_enter(Session& s, DelveRun& run) {
  Zone* z = zone_for(s);
  Zone* to = zone(run.zone);
  if (!z || !to) return;
  const ZoneEntryDef* in = to->def().find_entry("in");
  const SpawnPoint at = in ? in->at : to->def().safe_spawn;
  run.been.insert(s.char_id);
  run.away.erase(s.char_id);
  if (const PlayerEntity* p = z->find(s.entity)) run.on_floor[s.char_id] = p->level;
  run.shared = run.shared || run.on_floor.size() > 1;
  z->gm_move(s.entity, {run.zone, {at.x, to->def().ground_at(at.x, at.z), at.z}, 0.0f}, *this, "delve");
}

bool GameServer::begin_delve(Session& s, const DelveWay& way, int depth) {
  const PlayerEntity* p = player_of(s);
  if (!p) return false;
  // What they had open before is let go: at once, if nobody is in it. (If nothing comes of this one, the way back to what others still
  // hold open is theirs again.)
  std::vector<std::uint32_t> had;
  for (const auto& run : delves_) {
    if (run->been.erase(s.char_id) > 0) had.push_back(run->id);
    run->away.erase(s.char_id);
  }
  delves_tick();
  const auto refuse = [&](const char* why) {
    for (const auto& run : delves_)
      if (std::find(had.begin(), had.end(), run->id) != had.end()) run->been.insert(s.char_id);
    system_to(s, why);
    return false;
  };
  if (delves_.size() >= static_cast<std::size_t>(std::max(1, content_.delves.rules.most_open))) return refuse("Every stair there is is taken just now. Try again in a little while.");
  const std::vector<Session*> party = delve_party(s);
  int level = 1;
  for (Session* o : party)
    if (const PlayerEntity* q = player_of(*o)) level = std::max(level, q->level);
  auto run = std::make_unique<DelveRun>();
  run->id = next_delve_++;
  run->leader = s.char_id;
  run->door = {s.zone_id, p->pos, p->yaw};
  if (!add_delve_floor(*run, way, depth, level, delve_company(party))) return refuse("That way has fallen in. Ask for another.");
  DelveRun& r = *run;
  delves_.push_back(std::move(run));
  delve_choices_[s.char_id] = {0, way.place->id};  // others the next time
  const std::string where = zone_display(r.zone);
  for (Session* o : party) {
    if (o != &s) system_to(*o, s.char_name + " leads the way down: " + where + ".");
    delve_enter(*o, r);
  }
  process_transfers();
  if (const Group* g = groups_.group_of(s.char_id))
    for (const auto& m : g->members)
      if (Session* o = session_of_char(m.char_id); o && std::find(party.begin(), party.end(), o) == party.end())
        system_to(*o, s.char_name + " has gone down into " + where + ". From any city, a delve-warden (or /delve join) shows you the way after them.");
  return true;
}

// Open to those who have been in it, and to the group of whoever opened it. (Not to any group one of them has joined since.)
GameServer::DelveRun* GameServer::delve_open_to(const Session& s, std::uint32_t id) {
  const Group* g = groups_.group_of(s.char_id);
  for (auto it = delves_.rbegin(); it != delves_.rend(); ++it) {  // the latest first
    const auto& run = *it;
    if (run->zone == s.zone_id || (id != 0 && run->id != id)) continue;
    const Zone* z = zone(run->zone);
    if (!z || !z->delve() || z->delve()->phase == DelvePhase::Lost) continue;
    const bool mine = run->been.contains(s.char_id);
    const bool ours = g && std::any_of(g->members.begin(), g->members.end(), [&](const auto& m) { return m.char_id == run->leader; });
    if (mine || ours) return run.get();
  }
  return nullptr;
}

void GameServer::delve_join(Session& s, std::uint32_t id) {
  const PlayerEntity* p = player_of(s);
  Zone* here = zone_for(s);
  if (!p || !here) return;
  if (here->delve()) return system_to(s, "You are in a delve already.");
  if (here->def().kind != "hub") return system_to(s, "Only from a city do the delve-wardens show anybody the way down.");
  DelveRun* run = delve_open_to(s, id);
  if (!run && id != 0) return system_to(s, "That delve is not open to you any more. Ask the warden again.");
  if (!run) return system_to(s, "There is no delve open to you: neither you nor anybody in your group has begun one.");
  if (p->dead) return system_to(s, "You are dead.");
  if (p->transferring) return system_to(s, "You are on your way already.");
  if (here->player_in_combat(p->id)) return system_to(s, "Not in the middle of a fight.");
  if (const Zone* z = zone(run->zone); !z || z->player_count() >= static_cast<std::size_t>(kDelvePlayers)) return system_to(s, "There are as many down there as there is room for.");
  // Phase 68: a floor is won by those it was made for. Whoever has been on it may come back to it as they like.
  if (const std::string why = delve_shut_to(*run, s.char_id, p->level); !why.empty()) return system_to(s, why);
  system_to(s, "You go down after them: " + zone_display(run->zone) + ".");
  delve_enter(s, *run);
  process_transfers();  // (at once, so that whoever asks next is counted after them)
}

void GameServer::delve_deeper(Session& s) {
  Zone* z = zone_for(s);
  DelveRun* run = delve_run_of(s.zone_id);
  if (!z || !z->delve() || !run) return system_to(s, "You are not in a delve.");
  std::string why;
  if (const PlayerEntity* p = player_of(s); !p || p->transferring) return system_to(s, "You are on your way already.");
  if (!z->delve_done(why)) return system_to(s, why);
  if (run->depth >= kDelveDeepest) return system_to(s, "There is nothing further down. There is nothing at all.");
  if (const std::int64_t speaker = z->delve_speaker(); speaker != 0 && speaker != s.char_id) {
    const Session* lead = session_of_char(speaker);
    return system_to(s, "It is for " + (lead ? lead->char_name : std::string("another")) + " to say when you go on.");
  }
  settle_delve(*run, *z);
  std::vector<Session*> all;
  int level = 1;
  for (auto& [peer, o] : sessions_) {
    const PlayerEntity* p = o.state == State::InWorld && o.zone_id == s.zone_id ? player_of(o) : nullptr;
    if (!p || p->transferring) continue;
    all.push_back(&o);
    level = std::max(level, p->level);
  }
  if (all.empty()) return;
  // Phase 68: the next floor is made for all who were at this one, or the strongest would step out for a moment and come
  // down after. (Whoever has really gone is counted once more, and not again.)
  for (const auto& [cid, lvl] : run->on_floor) level = std::max(level, lvl);
  const int company = std::max(delve_company(all), std::clamp(z->delve()->seen, 1, kDelvePlayers));
  const int depth = run->depth + 1;
  const std::vector<DelveWay> ways = delve_ways(content_.delves, depth, event_rng_.next(), z->delve()->setup.place->id, 1);
  if (ways.empty() || !add_delve_floor(*run, ways.front(), depth, level, company)) return system_to(s, "The way down has fallen in.");
  for (Session* o : all) {
    system_to(*o, "The stair leads down to " + zone_display(run->zone) + ".");
    delve_enter(*o, *run);
  }
  process_transfers();  // (as in delve_join)
}

void GameServer::delve_leave(Session& s) {
  Zone* z = zone_for(s);
  if (!z || !z->delve()) return system_to(s, "You are not in a delve.");
  std::string why;
  if (!z->leave_delve(s.entity, *this, why)) return system_to(s, why);
  process_transfers();  // (as in delve_join)
}

std::string GameServer::delve_shut_to(const DelveRun& run, std::int64_t char_id, int level) {
  const Zone* z = zone(run.zone);
  if (!z || !z->delve()) return "That delve is gone.";
  const DelveFloor& f = *z->delve();
  if (f.phase == DelvePhase::Won || run.on_floor.contains(char_id)) return {};
  if (con_color(level, f.setup.level, content_.rules.con) == Con::Grey) return "That floor is far beneath you. Join them when they are done with it.";
  if (f.phase == DelvePhase::Keeper) return "Its keeper is awake, and the stair is shut until that is settled. Join them after.";
  return {};
}

std::set<std::int64_t> GameServer::group_ids(std::int64_t char_id) const {
  std::set<std::int64_t> out;
  if (const Group* g = groups_.group_of(char_id))
    for (const auto& m : g->members) out.insert(m.char_id);
  return out;
}

void GameServer::delve_forsake(std::int64_t char_id, const std::set<std::int64_t>& openers) {
  for (const auto& run : delves_) {
    if (run->leader == char_id || !openers.contains(run->leader)) continue;  // (what they opened stays theirs, and so does what others let them into)
    run->been.erase(char_id);
    run->away.erase(char_id);
  }
}

// Puts what a won floor is worth on the week's list, once.
void GameServer::settle_delve(DelveRun& run, const Zone& z) {
  const DelveFloor* f = z.delve();
  if (run.settled || !f || f->phase != DelvePhase::Won) return;
  run.settled = true;
  std::vector<db::DelveMarkRecord> rows;
  const std::int64_t week = delve_week();
  delve_list_.drop_before(week - 1);
  delve_solo_.drop_before(week - 1);
  // Phase 76: nobody but them has set foot on it (hired companions are no players): that goes on the list of those who go alone too.
  const bool alone = !run.shared && run.on_floor.size() == 1 && f->cleared_by.size() == 1;
  for (const auto& [cid, name] : f->cleared_by) {
    const DelveMark m{week, cid, name, f->setup.depth, f->took_seconds, f->party, unix_now() + wall_offset_};
    if (delve_list_.record(m)) rows.push_back(row_of(m, false));
    if (alone && delve_solo_.record(m)) rows.push_back(row_of(m, true));
  }
  spdlog::info("delve floor '{}' cleared in {} s by {} player(s)", run.zone, f->took_seconds, f->cleared_by.size());
  save_delve_marks(std::move(rows));
}

void GameServer::save_delve_marks(std::vector<db::DelveMarkRecord> rows) {
  if (rows.empty()) return;
  db_.post([this, rows = std::move(rows)](db::Repository& repo, db::DbWorker& w) {
    for (int attempt = 0; attempt < 3; ++attempt) {
      if (attempt > 0) std::this_thread::sleep_for(std::chrono::milliseconds(50 * attempt));
      if (repo.save_delve_marks(rows) == db::DbStatus::Ok) return;
    }
    spdlog::error("the week's list of the delves could not be saved ({} rows); it is tried again", rows.size());
    w.complete([this, rows] {
      for (const auto& row : rows) delve_marks_failed_.emplace(row.week, row.char_id, row.solo);
      delve_marks_retry_tick_ = tick_ + 10 * std::max<std::uint32_t>(1, cfg_.tick_rate);
    });
  });
}

void GameServer::retry_delve_marks() {
  std::vector<db::DelveMarkRecord> rows;
  for (const auto& [week, cid, solo] : std::exchange(delve_marks_failed_, {}))
    if (const DelveMark* m = (solo ? delve_solo_ : delve_list_).find(week, cid)) rows.push_back(row_of(*m, solo));
  save_delve_marks(std::move(rows));
}

void GameServer::close_delve_floor(const std::string& zone_id) {
  const auto it = zones_.find(zone_id);
  if (it != zones_.end()) {
    Zone& z = *it->second;
    if (z.delve()) {
      // Whatever its dead left behind lies by its door from now on (as it is stored: snapshot(), corpse_record()).
      const Destination door = z.delve()->setup.door;
      std::vector<CorpseInit> left = z.take_player_corpses();
      if (!left.empty())
        if (Zone* to = ensure_zone(door.zone))
          for (CorpseInit& c : left) {
            c.pos = door.pos;
            to->add_corpse(c);
          }
    }
    for (std::size_t i = 0; i < kTickPhaseCount; ++i) unloaded_phases_[i] += z.tick_phases()[i];
    raids_.forget_zone_marks(zone_id);
    zones_.erase(zone_id);
  }
  zone_empty_since_.erase(zone_id);
  zone_weather_.erase(zone_id);
  delve_defs_.erase(zone_id);
  spdlog::info("delve floor '{}' closed", zone_id);
}

void GameServer::delves_tick() {
  const DelveRules& R = content_.delves.rules;
  for (const auto& run : delves_) {
    const Zone* z = zone(run->zone);
    if (!z || !z->delve()) {
      run->zone.clear();
      continue;
    }
    settle_delve(*run, *z);
    if (z->player_count() > 0) {
      run->empty_since = -1.0;
      continue;
    }
    if (run->empty_since < 0.0) run->empty_since = now_;
    // Nobody is in it: a floor that is done with goes at once, and so does one nobody has a claim to any more.
    const DelvePhase phase = z->delve()->phase;
    const bool done = phase == DelvePhase::Lost || (phase == DelvePhase::Won && run->away.empty()) || run->been.empty();
    if ((done && (z->delve()->begun || run->been.empty())) || now_ - run->empty_since >= static_cast<double>(R.empty_seconds)) run->zone.clear();
  }
  if (!delve_marks_failed_.empty() && tick_ >= delve_marks_retry_tick_) retry_delve_marks();
  std::erase_if(delves_, [](const auto& run) { return run->zone.empty(); });
  // Floors no delve is at any more: gone on from, or given up.
  std::vector<std::string> old;
  for (const auto& [id, def] : delve_defs_)
    if (!delve_run_of(id)) old.push_back(id);
  for (const std::string& id : old) {
    Zone* z = zone(id);
    if (z && z->player_count() > 0) z->clear_delve(*this);  // (somebody was left behind)
    else close_delve_floor(id);
  }
}

void GameServer::load_delve_marks() {
  delve_marks_loading_ = true;
  db_.post([this, from = delve_week() - 1](db::Repository& repo, db::DbWorker& w) {
    auto rows = repo.load_delve_marks(from);
    w.complete([this, rows = std::move(rows)] {
      delve_marks_loading_ = false;
      if (!rows) {
        spdlog::error("loading the delves' weekly lists failed; retrying in 10 s");
        delve_marks_retry_tick_ = tick_ + 10 * std::max<std::uint32_t>(1, cfg_.tick_rate);
        return;
      }
      delve_marks_loaded_ = true;
      for (const auto& r : *rows) (r.solo ? delve_solo_ : delve_list_).record({r.week, r.char_id, r.name, r.depth, r.seconds, r.party, r.cleared_at});  // (beside what came since)
    });
  });
}

// ---------------------------------------------------------------- what players ask for

void GameServer::handle(Session& s, const proto::DelveOpen& m) {
  Zone* z = world_action(s, "delve in wrong state");
  if (!z) return;
  if (const NpcEntity* n = z->delver_open(s.entity, m.npc_id, *this)) send_delve_offers(s, *n, m.depth);
}

void GameServer::handle(Session& s, const proto::DelveBegin& m) {
  if (s.state != State::InWorld) {
    if (s.state != State::CharSelect) violation(s, "delve in wrong state");
    return;
  }
  if (!s.command_limiter.consume(1.0, now_)) return system_to(s, "You are sending commands too quickly.");
  Zone* z = zone_for(s);
  const PlayerEntity* p = player_of(s);
  if (!z || !p || !z->delver_open(s.entity, m.npc_id, *this)) return;
  if (p->transferring) return;
  if (z->player_in_combat(p->id)) return system_to(s, "Not in the middle of a fight.");
  if (m.depth < 1 || m.depth > delve_most(*p)) return system_to(s, "You have not been deep enough to begin there.");
  const DelveChoice& c = delve_choice(s.char_id);
  const std::vector<DelveWay> ways = delve_ways(content_.delves, m.depth, c.seed, c.last_place);
  if (m.way >= ways.size()) return system_to(s, "There is no such way down.");
  begin_delve(s, ways[m.way], m.depth);
}

void GameServer::handle(Session& s, const proto::DelveAct& m) {
  if (s.state != State::InWorld) {
    if (s.state != State::CharSelect) violation(s, "delve in wrong state");
    return;
  }
  if (!s.command_limiter.consume(1.0, now_)) return system_to(s, "You are sending commands too quickly.");
  Zone* z = zone_for(s);
  switch (m.act) {
    case 0: return delve_join(s, m.run);
    case 1: return delve_deeper(s);
    case 2: return delve_leave(s);
    case 3: return z ? z->hoard_open(s.entity, *this) : void();
    case 4: return z ? z->hoard_take(s.entity, m.item, *this) : void();
    default: return system_to(s, "There is no such thing to do in a delve.");
  }
}

// /delve: where one is, or how to begin. /delve join | deeper | leave
bool GameServer::delve_command(Session& s, const Command& c) {
  if (c.name != "delve" && c.name != "delves") return false;
  const std::string& what = c.arg(0);
  if (what == "join") return delve_join(s), true;
  if (what == "deeper" || what == "next") return delve_deeper(s), true;
  if (what == "leave" || what == "exit") return delve_leave(s), true;
  const Zone* z = zone_for(s);
  if (z && z->delve()) {
    const DelveFloor& f = *z->delve();
    system_to(s, z->def().name + ", level " + std::to_string(f.setup.level) + ". " + f.note + " (/delve deeper, /delve leave)");
    return true;
  }
  const DelveRun* run = delve_open_to(s);
  system_to(s, run ? zone_display(run->zone) + " is open to you: /delve join, from any city." : "The delve-wardens in Emberhold, Cragmouth and Thornwood know the ways down: talk to one of them.");
  return true;
}

// /gm delve list | open DEPTH [PLACE] [TWIST or GOAL...] | win | lose
void GameServer::gm_delve(Session& s, const Command& c) {
  const std::string& what = c.arg(1);
  const DelveContent& dc = content_.delves;
  if (what == "win" || what == "lose") {
    Zone* z = zone_for(s);
    if (!z || !z->delve()) return system_to(s, "You are not in a delve.");
    audit(s, "delve", s.zone_id, what);
    z->finish_delve(what == "win", *this);
    return;
  }
  if (what == "open") {
    int depth = 0;
    for (const char ch : c.arg(2)) depth = ch >= '0' && ch <= '9' && depth < 1000 ? depth * 10 + (ch - '0') : 1000;
    if (depth < 1 || depth > kDelveDeepest) return system_to(s, "Usage: /gm delve open 1-" + std::to_string(kDelveDeepest) + " [PLACE] [TWIST or GOAL...] (/gm delve list)");
    const Zone* z = zone_for(s);
    if (!z || z->delve()) return system_to(s, "Leave this delve first (/delve leave).");
    if (!content_.find_zone(s.zone_id)) return system_to(s, "Not from here.");
    std::vector<DelveWay> ways = delve_ways(dc, depth, event_rng_.next(), {}, 1);
    if (ways.empty()) return system_to(s, "There are no delves.");
    DelveWay& w = ways.front();
    if (!c.arg(3).empty()) {
      w.place = dc.place(c.arg(3));
      if (!w.place) return system_to(s, "Unknown place '" + c.arg(3) + "' (/gm delve list).");
      w.twists.clear();
      if (!dc.goals.empty()) w.goal = &dc.goals.front();
      for (std::size_t i = 4; i < 10 && !c.arg(i).empty(); ++i) {
        if (const DelveGoal* g = dc.goal(c.arg(i))) {  // Phase 76
          w.goal = g;
          continue;
        }
        const DelveTwist* t = dc.twist(c.arg(i));
        if (!t) return system_to(s, "Unknown twist or goal '" + c.arg(i) + "' (/gm delve list).");
        if (std::find(w.twists.begin(), w.twists.end(), t) == w.twists.end()) w.twists.push_back(t);
      }
    }
    audit(s, "delve", w.place->id, std::to_string(depth));
    begin_delve(s, w, depth);
    return;
  }
  if (what != "list") return system_to(s, "Usage: /gm delve list | open DEPTH [PLACE] [TWIST or GOAL...] | win | lose");
  const auto tell = [&](const std::string& head, const auto& rows) {
    std::string line = head;
    for (const auto& r : rows) line += (line == head ? " " : ", ") + r.id;
    system_to(s, line);
  };
  tell("Places:", dc.places);
  tell("Twists:", dc.twists);
  tell("Goals:", dc.goals);
  for (const auto& run : delves_)
    if (const Zone* z = zone(run->zone)) system_to(s, run->zone + ": " + z->def().name + ", " + std::to_string(z->player_count()) + " in it.");
}

}  // namespace ef::game
