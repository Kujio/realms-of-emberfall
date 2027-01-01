// Phase 66: a floor of a delve, in the zone made for it: who is in its rooms, when its keeper wakes, what its twists do, and
// how it ends. The rules are in delves.hpp; who may open, join and leave a delve is the game server's (game_server_delves.cpp).
#include <algorithm>
#include <cmath>

#include "game/zone.hpp"

namespace ef::game {

namespace {
constexpr float kBurstWarn = 2.2f;    // seconds from a fall to the burst
constexpr float kBurstReach = 3.2f;   // metres
constexpr float kBurstBlows = 1.6f;   // as many of its hardest blows
// Phase 76
constexpr float kFreeReach = 7.0f;     // so near a captive, they are free (once nobody holds them)
constexpr float kHoldReach = 14.0f;    // so near the lamp, one is holding it
constexpr float kHoardReach = 7.0f;    // so near the hoard, one can look into it
constexpr float kWaveFrom = 26.0f;     // a wave begins about so far from the lamp, on the way to it
constexpr float kCaptiveStays = 9.0f;  // seconds, to say their thanks
constexpr float kWardForgets = 8.0f;   // a ward left alone so long is no longer fought

// "a grey wolf" -> "a monstrous grey wolf": the floor's champion.
std::string champion_name(std::string name) {
  for (const char* article : {"a ", "an ", "the "})
    if (name.starts_with(article)) {
      name.erase(0, std::string_view(article).size());
      break;
    }
  return "a monstrous " + name;
}

std::string counted(int n, const char* one, const char* many) { return std::to_string(n) + " " + (n == 1 ? one : many); }
}  // namespace

void Zone::start_delve(DelveSetup setup) {
  if (delve_ || !def_.layout || !setup.place) return;
  delve_ = std::make_unique<DelveFloor>();
  DelveFloor& f = *delve_;
  f.setup = std::move(setup);
  f.twist = delve_combine(f.setup.twists);
  f.company = std::clamp(f.setup.company, 1, kDelvePlayers);
  const DelveRules& R = content_.delves.rules;
  const DungeonLayout& d = *def_.layout;
  f.keeper_at = d.room_center(d.boss);
  if (const MobDef* k = delve_keeper(content_, *f.setup.place, f.setup.level, f.setup.elder)) f.keeper_name = k->name;
  f.hoard_at = d.vault >= 0 ? d.room_center(d.vault) : f.keeper_at;
  for (const DungeonDoor& at : dungeon_doors(d)) f.doors.push_back({at, false});
  delve_doors(true, true);

  f.folk = delve_folk(content_, *f.setup.place, f.setup.level, rng_);
  const std::vector<const MobDef*>& folk = f.folk;
  std::vector<int> rooms;
  for (int i = 1; i < static_cast<int>(d.rooms.size()); ++i)
    if (i != d.boss && i != d.vault) rooms.push_back(i);
  if (folk.empty() || rooms.empty()) return;
  const int pack = delve_pack(R, f.company, f.twist.crowd);
  // Phase 76: what a captive or a lamp is about happens in the room furthest in; with a captive, that is where the champion is.
  const int inmost = *std::max_element(rooms.begin(), rooms.end(), [&](int a, int b) { return d.rooms[static_cast<std::size_t>(a)].depth < d.rooms[static_cast<std::size_t>(b)].depth; });
  int with_champion = rooms[static_cast<std::size_t>(rng_.range(0, static_cast<int>(rooms.size()) - 1))];
  if (f.goal() == DelveGoalKind::Captive) with_champion = inmost;
  if (f.goal() == DelveGoalKind::Hold && with_champion == inmost) with_champion = rooms.front() != inmost || rooms.size() < 2 ? rooms.front() : rooms[1];
  for (const int room : rooms) {
    if (f.goal() == DelveGoalKind::Hold && room == inmost && rooms.size() > 1) continue;
    const Vec3 mid = d.room_center(room);
    const float reach = std::min(d.room_radius(room), 6.0f);
    const float turn = static_cast<float>(rng_.uniform()) * 6.2831853f;
    for (int i = 0; i < pack; ++i) {
      const float at = turn + 6.2831853f * static_cast<float>(i) / static_cast<float>(pack);
      const float out = reach * (0.45f + 0.5f * static_cast<float>(rng_.uniform()));
      const MobDef& kind = *folk[static_cast<std::size_t>(rng_.range(0, static_cast<int>(folk.size()) - 1))];
      const bool champion = room == with_champion && i == 0;
      const EntityId id = delve_spawn(kind, champion ? DelveRole::Champion : DelveRole::Folk, {mid.x + std::cos(at) * out, 0.0f, mid.z + std::sin(at) * out});
      if (champion) f.champion = id;
      if (room == inmost && f.goal() == DelveGoalKind::Captive) f.about.push_back(id);
    }
  }
  f.need = delve_need(R, static_cast<int>(f.creatures.size()));
  // Phase 76: something else than that may be asked for.
  const auto mark = [&](int room, const std::string& prop, bool ward) {
    const Vec3 at = d.room_center(room);
    const MobDef* base = ward ? delve_nearest(content_, content_.delves.wards, f.setup.level) : nullptr;
    f.marks.push_back({at, ward ? (base ? delve_spawn(*base, DelveRole::Ward, at) : 0) : delve_prop(prop, at), false});
  };
  switch (f.goal()) {
    case DelveGoalKind::Hunt: break;
    case DelveGoalKind::Wards: {
      std::vector<int> left = rooms;
      const std::size_t n = std::min({static_cast<std::size_t>(R.wards + (f.company >= 4 ? 1 : 0)), left.size(), static_cast<std::size_t>(kDelveMostMarks)});
      while (f.marks.size() < n) {
        const auto at = left.begin() + rng_.range(0, static_cast<int>(left.size()) - 1);
        mark(*at, {}, true);
        left.erase(at);
      }
      f.need = static_cast<int>(n);
      break;
    }
    case DelveGoalKind::Captive:
      mark(inmost, content_.delves.captives[static_cast<std::size_t>(rng_.range(0, static_cast<int>(content_.delves.captives.size()) - 1))], false);
      f.need = static_cast<int>(f.about.size()) + 1;
      break;
    case DelveGoalKind::Hold:
      mark(inmost, content_.delves.lamp, false);
      f.need = R.hold_waves;
      break;
  }
}

EntityId Zone::delve_prop(const std::string& mob, const Vec3& at) {
  const MobDef* base = content_.find_mob(mob);
  if (!base) return 0;
  MobDef d = *base;
  d.wander_radius = 0.0f;
  const EntityId id = spawn_mob(d, at);
  if (MobEntity* m = find_mob(id)) m->delve_role = DelveRole::Prop;
  return id;
}

// A shut door is a wall to bodies, to the paths mobs find and to sight.
void Zone::delve_doors(bool keeper_shut, bool vault_shut) {
  DelveFloor& f = *delve_;
  bool changed = false;
  std::vector<WallBox> walls = def_.walls;
  for (auto& door : f.doors) {
    const bool shut = door.at.vault ? vault_shut : keeper_shut;
    changed = changed || shut != door.shut;
    door.shut = shut;
    if (shut) walls.push_back(dungeon_door_box(*def_.layout, door.at));
  }
  if (!changed) return;
  collision_ = CollisionMap(def_.obstacles, std::move(walls), def_.layout->tiles);
  nav_.build(bounds(), def_.nav_cell, collision_, kMobBodyRadius + 0.1f);
}

bool Zone::delve_door_shut(bool vault) const {
  return delve_ && std::any_of(delve_->doors.begin(), delve_->doors.end(), [&](const auto& d) { return d.at.vault == vault && d.shut; });
}

EntityId Zone::delve_spawn(const MobDef& base, DelveRole role, const Vec3& at) {
  DelveFloor& f = *delve_;
  const DelveRules& R = content_.delves.rules;
  const bool ward = role == DelveRole::Ward;              // Phase 76: made as stout as a keeper for a party: it does not fight back
  const bool keeper = role == DelveRole::Keeper || ward;
  // Made for one player first: what it is then is what it grows from.
  MobDef d = delve_mob(base, f.setup.level, f.twist, delve_might(R, f.setup.depth, 1, keeper), keeper);
  if (role == DelveRole::Champion) {
    d.name = champion_name(d.name);
    d.scale *= 1.3f;
    d.hp_mult *= 2.2f;
    d.damage_mult *= 1.25f;
    d.spell_mult *= 1.25f;
    d.charm_immune = true;
  }
  if (ward) {
    d.aggro_radius = d.wander_radius = 0.0f;
    d.assist = false;
  }
  const EntityId id = spawn_mob(d, at);
  MobEntity* m = find_mob(id);
  if (!m) return 0;
  m->delve_role = role;
  f.creatures.push_back({id, role, m->stats.max_hp, m->stats.hit, m->stats.spells});
  const DelveMight all = delve_might(R, 1, f.company, keeper);
  m->stats.max_hp = m->hp = static_cast<int>(std::lround(static_cast<float>(m->stats.max_hp) * all.health));
  m->stats.hit.min = static_cast<int>(std::lround(static_cast<float>(m->stats.hit.min) * all.damage));
  m->stats.hit.max = static_cast<int>(std::lround(static_cast<float>(m->stats.hit.max) * all.damage));
  m->stats.spells *= all.damage;
  return id;
}

void Zone::delve_size() {
  DelveFloor& f = *delve_;
  int here = 0;
  int companions = 0;
  for (const auto& [id, p] : players_) {
    if (p.transferring) continue;
    ++here;
    companions += static_cast<int>(std::count_if(p.companions.begin(), p.companions.end(), [](const HiredCompanion& c) { return c.entity != 0; }));
  }
  const int company = std::clamp(event_company(here, companions), 1, kDelvePlayers);
  f.seen = std::max(f.seen, company);
  if (company <= f.company) return;
  f.company = company;
  const DelveRules& R = content_.delves.rules;
  for (const auto& c : f.creatures) {
    MobEntity* m = find_mob(c.id);
    if (!m || !m->alive()) continue;
    const DelveMight all = delve_might(R, 1, company, c.role == DelveRole::Keeper || c.role == DelveRole::Ward);
    const int now = std::max(m->stats.max_hp, static_cast<int>(std::lround(static_cast<float>(c.hp) * all.health)));
    m->hp = std::max(1, static_cast<int>(static_cast<double>(m->hp) * now / std::max(1, m->stats.max_hp)));  // as hurt as it was
    m->hurt_to = std::numeric_limits<int>::max();
    m->stats.max_hp = now;
    m->stats.hit.min = std::max(m->stats.hit.min, static_cast<int>(std::lround(static_cast<float>(c.hit.min) * all.damage)));
    m->stats.hit.max = std::max(m->stats.hit.max, static_cast<int>(std::lround(static_cast<float>(c.hit.max) * all.damage)));
    m->stats.spells = std::max(m->stats.spells, c.spells * all.damage);
    m->changed_tick = tick_;
  }
}

Vec3 Zone::delve_entrance() const {
  const ZoneEntryDef* in = def_.find_entry("in");
  const float x = in ? in->at.x : def_.safe_spawn.x;
  const float z = in ? in->at.z : def_.safe_spawn.z;
  return {x, def_.ground_at(x, z), z};
}

void Zone::delve_say(const std::string& text, ZoneSink& sink) {
  for (const auto& [id, p] : players_) send(sink, p, proto::ChatMessage{kChatSystem, "", text});
}

// ---------------------------------------------------------------- its course

void Zone::delve_tick(ZoneSink& sink) {
  DelveFloor& f = *delve_;
  if (players_.empty()) return;  // (it waits; the game server sees to one nobody comes back to)
  if (!f.begun) {
    f.begun = true;
    f.begun_tick = tick_;
    if (const int s = delve_seconds(f.twist, static_cast<int>(def_.layout->rooms.size())); s > 0) f.ends_tick = tick_ + ticks(static_cast<float>(s));
    f.note = f.setup.place->text;
  }
  for (const auto& [id, p] : players_) {
    if (p.transferring || !f.told.insert(p.char_id).second) continue;
    send(sink, p, proto::ChatMessage{kChatSystem, "", f.setup.place->text});
    for (const DelveTwist* t : f.setup.twists) send(sink, p, proto::ChatMessage{kChatSystem, "", t->name + ": " + t->text});
    if (f.goal() != DelveGoalKind::Hunt) send(sink, p, proto::ChatMessage{kChatSystem, "", f.setup.goal->name + ": " + f.setup.goal->text});
    if (f.setup.elder) send(sink, p, proto::ChatMessage{kChatSystem, "", "An elder keeper waits here: " + f.keeper_name + ". What it guards is shut away behind it."});
  }
  if (f.phase == DelvePhase::Folk || f.phase == DelvePhase::Keeper) {
    delve_size();
    bool keeper_gone = false;
    std::erase_if(f.creatures, [&](const DelveFloor::Creature& c) {
      if (const MobEntity* m = find_mob(c.id); m && m->alive()) return false;
      if (c.role == DelveRole::Keeper) keeper_gone = true;
      else if (c.role != DelveRole::Ward) ++f.slain;
      if (c.role == DelveRole::Champion) f.champion_slain = true;
      return true;
    });
    if (f.phase == DelvePhase::Folk && f.goal() != DelveGoalKind::Hunt) delve_goal_tick(sink);
    // (Won if the keeper has fallen, even if in the same second somebody died once too often or the time ran out.)
    if (keeper_gone) finish_delve(true, sink);
    else if (f.falls > delve_falls(content_.delves.rules, f.company) || (f.ends_tick != 0 && tick_ >= f.ends_tick)) finish_delve(false, sink);
    else if (f.phase == DelvePhase::Folk && (f.goal() == DelveGoalKind::Hunt ? f.slain : f.done) >= f.need) delve_wake_keeper(sink);
  } else if (f.phase == DelvePhase::Lost && tick_ >= f.ends_tick) {
    clear_delve(sink);
  }
  if (f.goal() == DelveGoalKind::Captive && f.next_tick != 0 && tick_ >= f.next_tick) {  // the captive makes for the stairs
    f.next_tick = 0;
    if (MobEntity* m = f.marks.empty() ? nullptr : find_mob(f.marks.front().id)) remove_pet_entity(*m, sink);
  }
  for (const auto& [id, p] : players_)
    if (!p.transferring) send_delve(p, sink);
}

// ---------------------------------------------------------------- Phase 76: what a floor may ask for

void Zone::delve_wave(const Vec3& from, int count, EntityId at_whom, ZoneSink& /*sink*/) {
  DelveFloor& f = *delve_;
  if (f.folk.empty()) return;
  const float turn = static_cast<float>(rng_.uniform()) * 6.2831853f;
  for (int i = 0; i < count; ++i) {
    const float at = turn + 6.2831853f * static_cast<float>(i) / static_cast<float>(count);
    const MobDef& kind = *f.folk[static_cast<std::size_t>(rng_.range(0, static_cast<int>(f.folk.size()) - 1))];
    const EntityId id = delve_spawn(kind, DelveRole::Folk, {from.x + std::cos(at) * 1.8f, 0.0f, from.z + std::sin(at) * 1.8f});
    if (id == 0) continue;
    f.about.push_back(id);
    if (MobEntity* m = find_mob(id); m && at_whom != 0) engage_id(*m, at_whom, 1.0);
  }
}

void Zone::delve_goal_tick(ZoneSink& sink) {
  DelveFloor& f = *delve_;
  const DelveRules& R = content_.delves.rules;
  const int pack = delve_pack(R, f.company, f.twist.crowd);
  // Whoever is nearest to a place, near enough and in sight of it.
  const auto by = [&](const Vec3& at, float reach) {
    EntityId best = 0;
    float d = reach;
    for (const auto& [id, p] : players_)
      if (const float to = horizontal_distance(p.pos, at); !p.dead && !p.transferring && to <= d && collision_.segment_clear(at, p.pos)) {
        best = id;
        d = to;
      }
    return best;
  };
  std::erase_if(f.about, [&](EntityId id) {
    const MobEntity* m = find_mob(id);
    return !m || !m->alive();
  });
  switch (f.goal()) {
    case DelveGoalKind::Hunt: break;
    case DelveGoalKind::Wards:
      for (std::size_t i = 0; i < f.marks.size(); ++i) {
        if (f.marks[i].done) continue;
        if (MobEntity* m = find_mob(f.marks[i].id); m && m->alive()) {
          if (tick_ - m->changed_tick > ticks(kWardForgets)) m->threat.clear();
          continue;
        }
        f.marks[i].done = true;
        ++f.done;
        const int left = f.need - f.done;
        if (left <= 0) continue;
        delve_say("The ward breaks, and what was bound in it is loose! " + counted(left, "more holds", "more hold") + " the door.", sink);
        delve_wave(f.marks[i].at, std::max(1, pack - 1), by(f.marks[i].at, 40.0f), sink);
      }
      break;
    case DelveGoalKind::Captive: {
      const int held = static_cast<int>(f.about.size());
      f.done = std::max(f.done, f.need - 1 - held);
      if (held > 0 || f.marks.empty() || f.marks.front().done || by(f.marks.front().at, kFreeReach) == 0) break;
      f.marks.front().done = true;
      f.done = f.need;
      f.next_tick = tick_ + ticks(kCaptiveStays);
      if (const MobEntity* m = find_mob(f.marks.front().id)) mob_say(*m, "I never thought to see a face with a lamp behind it! They made me open that door for them, every day. Here: it opens for you.", sink);
      break;
    }
    case DelveGoalKind::Hold: {
      if (f.marks.empty()) break;
      const Vec3 lamp = f.marks.front().at;
      if (f.waves > 0 && f.about.empty()) f.done = f.waves;
      if (f.done >= f.need) {
        f.marks.front().done = true;
        delve_say("The last of them is down, and the lamp still burns.", sink);
        break;
      }
      const EntityId holding = by(lamp, kHoldReach);
      if (holding == 0 || f.waves >= f.need || (f.waves > 0 && !f.about.empty() && tick_ < f.next_tick)) break;
      // They come up the way that leads here, from out of sight if it is long enough.
      const DungeonLayout& d = *def_.layout;
      Vec3 from = lamp;
      std::vector<Vec3> path;
      int room = 0;
      for (int i = 1; i < static_cast<int>(d.rooms.size()); ++i)
        if (horizontal_distance(d.room_center(i), lamp) < 0.5f) room = d.rooms[static_cast<std::size_t>(i)].parent;
      if (nav_.find_path(lamp, d.room_center(std::max(0, room)), path)) {
        float left = kWaveFrom;
        for (const Vec3& to : path) {
          const float leg = horizontal_distance(from, to);
          const float go = std::min(1.0f, left / std::max(0.01f, leg));
          from = {from.x + (to.x - from.x) * go, 0.0f, from.z + (to.z - from.z) * go};
          left -= leg;
          if (left <= 0.0f) break;
        }
      }
      ++f.waves;
      f.next_tick = tick_ + ticks(R.hold_seconds);
      delve_say(f.waves == 1 ? "The lamp catches, and something in the dark takes notice." : f.waves == f.need ? "Here come the last of them!" : "More of them are coming for the lamp!", sink);
      delve_wave(from, pack, holding, sink);
      break;
    }
  }
}

void Zone::delve_wake_keeper(ZoneSink& sink) {
  DelveFloor& f = *delve_;
  f.phase = DelvePhase::Keeper;
  delve_doors(false, true);  // Phase 76
  const MobDef* k = delve_keeper(content_, *f.setup.place, f.setup.level, f.setup.elder);
  if (k) f.keeper = delve_spawn(*k, DelveRole::Keeper, f.keeper_at);
  if (f.keeper == 0) return finish_delve(true, sink);  // (the content check rules it out)
  f.note = f.keeper_name + " is awake.";
  delve_say("A door opens at the far end of this place, and something stirs behind it: " + f.keeper_name + " is awake!", sink);
}

void Zone::delve_on_death(const MobEntity& m, ZoneSink& sink) {
  DelveFloor& f = *delve_;
  if (!f.twist.burst || (m.delve_role != DelveRole::Folk && m.delve_role != DelveRole::Champion) || f.bursts.size() >= 24) return;
  DelveFloor::Burst b;
  b.id = next_strike_++;
  if (next_strike_ == 0) next_strike_ = 1;
  b.at = m.pos;
  b.damage = std::max(1, static_cast<int>(std::lround(static_cast<float>(m.stats.hit.max) * kBurstBlows)));
  b.land_tick = tick_ + std::max<std::uint32_t>(1, ticks(kBurstWarn));
  proto::AreaWarning msg;
  msg.strike_id = b.id;
  msg.entity_id = 0;  // (nobody's blow: who fell cannot do anything any more)
  msg.ability = "Ill Humours";
  msg.school = static_cast<std::uint8_t>(ResistType::Poison);
  msg.land_ms = msg.warn_ms = static_cast<std::uint32_t>(std::lround(kBurstWarn * 1000.0f));
  msg.areas.push_back({static_cast<std::uint8_t>(StrikeShape::Circle), b.at.x, b.at.z, 0.0f, kBurstReach, 0.0f});
  for (const auto& [id, p] : players_)
    if (horizontal_distance(p.pos, b.at) <= def_.interest_radius) send(sink, p, msg);
  f.bursts.push_back(b);
}

// (Companions and pets are spared: nobody could tell them where not to stand.)
void Zone::delve_bursts(ZoneSink& sink) {
  std::vector<DelveFloor::Burst> landed;
  std::erase_if(delve_->bursts, [&](const DelveFloor::Burst& b) {
    if (tick_ < b.land_tick) return false;
    landed.push_back(b);
    return true;
  });
  for (const auto& b : landed) {
    std::vector<EntityId> hit;
    for (const auto& [id, p] : players_) {
      send(sink, p, proto::AreaWarningEnd{b.id, true});
      if (!p.dead && !p.transferring && horizontal_distance(p.pos, b.at) <= kBurstReach && collision_.segment_clear(b.at, p.pos)) hit.push_back(id);
    }
    for (const EntityId id : hit)
      if (PlayerEntity* p = find(id); p && !p->dead) {
        combat_event(p->pos, 0, p->id, CombatKind::Hit, static_cast<std::uint32_t>(b.damage), "Ill Humours", sink);
        mark_combat(*p);
        damage_player(*p, b.damage, 0, "a burst of ill humours", sink);
      }
  }
}

// ---------------------------------------------------------------- its end

void Zone::finish_delve(bool won, ZoneSink& sink) {
  if (!delve_ || delve_->phase == DelvePhase::Won || delve_->phase == DelvePhase::Lost) return;
  DelveFloor& f = *delve_;
  const bool in_time = f.ends_tick == 0 || tick_ < f.ends_tick;
  f.phase = won ? DelvePhase::Won : DelvePhase::Lost;
  f.took_seconds = static_cast<int>(static_cast<float>(tick_ - f.begun_tick) * dt_);
  f.ends_tick = won ? 0 : tick_ + std::max<std::uint32_t>(1, ticks(content_.delves.rules.linger_seconds));
  for (const auto& b : std::exchange(f.bursts, {}))
    for (const auto& [id, p] : players_) send(sink, p, proto::AreaWarningEnd{b.id, false});
  for (const auto& c : std::exchange(f.creatures, {})) {  // what is left of its people makes off
    MobEntity* m = find_mob(c.id);
    if (!m || !m->alive()) continue;
    for (auto& [pid, p] : players_)
      if (p.target == c.id) stop_attacks(p);
    remove_pet_entity(*m, sink);
  }
  if (!won) {
    f.note = in_time ? "Too many have fallen here." : "The roof is coming down.";
    return delve_say(f.note + " This floor is lost: you will be brought back up in " + counted(static_cast<int>(content_.delves.rules.linger_seconds), "second", "seconds") + ".", sink);
  }
  f.note = f.keeper_name + " is slain.";
  delve_say(f.keeper_name + " is slain, and floor " + std::to_string(f.setup.depth) + " is seen to its end! A stair leads further down.", sink);
  std::vector<EntityId> here;
  for (const auto& [id, p] : players_)
    if (!p.transferring) here.push_back(id);
  f.party = static_cast<int>(here.size());
  delve_doors(false, false);  // Phase 76
  for (const EntityId id : here)
    if (PlayerEntity* p = find(id)) delve_reward(*p, sink);
  if (f.setup.elder) {
    f.chest = delve_prop(content_.delves.chest, f.hoard_at);
    // (It faces whoever comes in to it. Forward is -Z at yaw 0.)
    if (MobEntity* m = find_mob(f.chest)) m->yaw = std::atan2(f.hoard_at.x - f.keeper_at.x, f.hoard_at.z - f.keeper_at.z);
    delve_say(def_.layout->vault >= 0 ? "Behind where it stood, a second door grinds open. There is a hoard in there." : "There is a hoard where it stood.", sink);
  }
  // (Saved together: the first of them brings all the others along.)
  for (const EntityId id : here)
    if (const PlayerEntity* p = find(id); p && p->save_dirty) sink.zone_character_changed(*p);
}

void Zone::delve_reward(PlayerEntity& p, ZoneSink& sink) {
  DelveFloor& f = *delve_;
  const DelveSetup& s = f.setup;
  const auto say = [&](const std::string& text) { send(sink, p, proto::ChatMessage{kChatSystem, "", text}); };
  if (con_color(p.level, s.level, rules_.con) == Con::Grey) return say("This floor was beneath you: it pays you nothing, and goes on no list.");
  const DelvePay pay = delve_pay(content_.delves.rules, s.level, s.depth, f.twist, f.champion_slain, s.elder);
  if (s.elder && p.class_def) {  // Phase 76
    f.hoard[p.char_id] = delve_hoard(content_, s.level, *p.class_def, [&](const ItemDef& it) { return lore_conflict(p.inv, it); }, rng_);
    count_deed(p, tally::kDelveElder);
  }
  f.cleared_by.emplace_back(p.char_id, p.name);
  std::uint64_t coin = pay.coin;
  const DelveTally* tally = content_.delves.tally_for(s.level);
  if (const ItemDef* item = tally ? content_.find_item(tally->item) : nullptr; item && pay.tallies > 0) {
    int got = 0;
    for (int i = 0; i < pay.tallies; ++i) got += give(p.id, item->id, 1, sink) ? 1 : 0;
    if (got > 0) {
      std::string many = item->name;
      if (many.ends_with("Tally")) many.replace(many.size() - 1, 1, "ies");
      say("You receive " + (got > 1 ? std::to_string(got) + " " + many : item->name) + ".");
      mark_inventory(p);
    }
    if (const int over = pay.tallies - got; over > 0) {
      coin += static_cast<std::uint64_t>(over) * vendor_sell_price(item->value, p.stats.stats.cha, rules_.economy);  // (Phase 68: what a vendor gives)
      say("Your pack is full: you are paid for " + counted(over, "tally", "tallies") + " instead.");
    }
  }
  if (coin > 0) add_coin(p.id, coin, sink);
  count_deed(p, tally::kDelve);
  int there = f.party;
  for (const auto& [id, o] : players_)
    if (!o.transferring) there += companions_near(o, o.pos);
  quest_on_act(p, act::kDelve, sink, {}, there);  // Phase 78
  if (const int before = p.quests.deeds().count(tally::kDelveDepth); s.depth > before) count_deed(p, tally::kDelveDepth, s.depth - before);
  // (Someone brought along by friends far above them learns what they can make sense of.)
  award_xp(p, static_cast<std::uint64_t>(std::llround(pay.kills * static_cast<double>(kill_xp(p.level, std::min(s.level, p.level + 3), rules_.xp, rules_.con)))), sink);
  p.save_dirty = true;
}

void Zone::clear_delve(ZoneSink& sink) {
  if (!delve_) return;
  std::vector<EntityId> here;
  for (const auto& [id, p] : players_)
    if (!p.transferring) here.push_back(id);
  if (delve_->phase != DelvePhase::Lost && delve_->phase != DelvePhase::Won) delve_->phase = DelvePhase::Lost;
  for (const EntityId id : here) {
    PlayerEntity* p = find(id);
    if (!p) continue;
    if (p->dead) {
      p->dead = false;
      p->hp = p->stats.max_hp;
      p->mana = p->stats.max_mana;
      p->endurance = p->stats.max_endurance;
    }
    move_player_to(*p, delve_->setup.door, sink, "delve over");
  }
}

bool Zone::leave_delve(EntityId player, ZoneSink& sink, std::string& why) {
  PlayerEntity* p = find(player);
  if (!p || !delve_) return why = "You are not in a delve.", false;
  if (p->dead) return why = "You are dead.", false;
  if (p->transferring) return why = "You are on your way already.", false;
  if (in_combat(*p)) return why = "Not in the middle of a fight.", false;
  move_player_to(*p, delve_->setup.door, sink, "delve left");
  return true;
}

bool Zone::delve_done(std::string& why) const {
  if (!delve_ || delve_->phase != DelvePhase::Won) return why = "There is no way further down yet.", false;
  for (const auto& [id, p] : players_)
    if (p.dead) return why = p.name + " lies dead: see to them first.", false;
  for (const auto& [id, c] : corpses_)
    if (c.player_corpse && !c.empty()) return why = "What " + c.owner_name + " carried still lies here, and nobody will come back for it.", false;
  return true;
}

std::vector<CorpseInit> Zone::take_player_corpses() {
  std::vector<CorpseInit> out;
  for (auto it = corpses_.begin(); it != corpses_.end();) {
    CorpseEntity& c = it->second;
    if (!c.player_corpse) {
      ++it;
      continue;
    }
    CorpseInit init;
    init.db_id = c.db_id;
    init.owner_char_id = c.owner_char_id;
    init.owner_name = c.owner_name;
    init.level = c.level;
    init.yaw = c.yaw;
    init.coin = c.coin;
    init.items = std::move(c.items);
    init.xp_lost = c.xp_lost;
    init.rezzed = c.rezzed;
    init.seconds_left = static_cast<float>(c.expires_tick > tick_ ? c.expires_tick - tick_ : 1) * dt_;
    out.push_back(std::move(init));
    grid_.remove(it->first);
    it = corpses_.erase(it);
  }
  return out;
}

// ---------------------------------------------------------------- Phase 76: the hoard

void Zone::hoard_open(EntityId player, ZoneSink& sink) {
  const PlayerEntity* p = find(player);
  if (!p) return;
  const auto no = [&](const char* text) { send(sink, *p, proto::ChatMessage{kChatSystem, "", text}); };
  if (!delve_ || delve_->chest == 0) return no("There is no hoard here to look into.");
  if (p->dead) return no("You are dead.");
  if (horizontal_distance(p->pos, delve_->hoard_at) > kHoardReach) return no("The hoard is too far away.");
  const auto it = delve_->hoard.find(p->char_id);
  if (it == delve_->hoard.end()) return no("There is nothing in it for you: you had no part in this.");
  proto::DelveHoard m;
  for (const DelveOffer& o : it->second) m.items.push_back({o.item, static_cast<std::uint16_t>(std::clamp(o.count, 1, 65535))});
  if (m.items.empty()) no("You have had what was in it for you.");
  send(sink, *p, m);
}

void Zone::hoard_take(EntityId player, std::string_view item, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return;
  const auto no = [&](const std::string& text) { send(sink, *p, proto::ChatMessage{kChatSystem, "", text}); };
  if (!delve_ || delve_->chest == 0) return no("There is no hoard here to take anything from.");
  if (p->dead) return no("You are dead.");
  if (p->transferring) return;
  if (horizontal_distance(p->pos, delve_->hoard_at) > kHoardReach) return no("The hoard is too far away.");
  const auto it = delve_->hoard.find(p->char_id);
  if (it == delve_->hoard.end() || it->second.empty()) return no("There is nothing in it for you.");
  const auto pick = std::find_if(it->second.begin(), it->second.end(), [&](const DelveOffer& o) { return o.item == item; });
  const ItemDef* d = pick == it->second.end() ? nullptr : content_.find_item(pick->item);
  if (!d) return no("That is not in it.");
  if (lore_conflict(p->inv, *d)) return no("You already have " + d->name + ", and there can be only one.");
  Inventory trial = p->inv;
  for (int left = pick->count; left > 0;) {
    ItemStackState st{d->id, std::min(left, std::max(1, d->stack)), 0};
    left -= st.count;
    if (!game::give_item(trial, content_, st)) return no("Make room in your pack first.");
  }
  p->inv = std::move(trial);
  const int count = pick->count;
  it->second.clear();
  mark_inventory(*p);
  p->save_dirty = true;
  no("You take " + (count > 1 ? std::to_string(count) + " of " : std::string()) + d->name + " from the hoard.");
  send_delve(*p, sink);
  sink.zone_character_changed(*p);
}

// Whoever goes without having chosen takes the tallies along, or what they are worth.
void Zone::delve_hoard_go(EntityId player, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p || !delve_) return;
  const auto it = delve_->hoard.find(p->char_id);
  if (it == delve_->hoard.end() || it->second.empty()) return;
  it->second.clear();
  const DelveTally* t = content_.delves.tally_for(delve_->setup.level);
  const DelveOffer last{t ? t->item : std::string(), content_.delves.rules.hoard_tallies};
  const ItemDef* d = content_.find_item(last.item);
  if (!d || last.count <= 0) return;  // (a hoard may be without)
  Inventory trial = p->inv;
  ItemStackState st{d->id, last.count, 0};
  if (!lore_conflict(p->inv, *d) && game::give_item(trial, content_, st)) {
    p->inv = std::move(trial);
    mark_inventory(*p);
    send(sink, *p, proto::ChatMessage{kChatSystem, "", "You did not choose from the hoard: " + (last.count > 1 ? std::to_string(last.count) + " of " : std::string()) + d->name + " go into your pack."});
  } else {
    add_coin(p->id, static_cast<std::uint64_t>(last.count) * vendor_sell_price(d->value, p->stats.stats.cha, rules_.economy), sink);
    send(sink, *p, proto::ChatMessage{kChatSystem, "", "You did not choose from the hoard, and your pack is full: you take some coin."});
  }
  p->save_dirty = true;
}

const NpcEntity* Zone::delver_open(EntityId player, EntityId npc, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return nullptr;
  const auto no = [&](const char* text) -> const NpcEntity* {
    send(sink, *p, proto::ChatMessage{kChatSystem, "", text});
    return nullptr;
  };
  if (p->dead) return no("You are dead.");
  const NpcEntity* n = npc_in_reach(*p, npc, "delver");
  if (!n) return no("There is no delve-warden within reach.");
  if (npc_refuses(*p, *n, sink)) return nullptr;
  advance_at_npc(*p, *n, sink);
  return n;
}

// ---------------------------------------------------------------- what is shown of it

// Whoever leads the group of the one who opened it decides, or else the one who opened it. If neither is here, the leader of a
// group that is; else anybody.
std::int64_t Zone::delve_speaker() const {
  if (!delve_) return 0;
  std::set<std::int64_t> here;
  for (const auto& [id, p] : players_)
    if (!p.transferring) here.insert(p.char_id);
  const auto group = [&](std::int64_t c) { return player_groups_ ? player_groups_->group_of(c) : nullptr; };
  const std::int64_t opener = delve_->setup.leader;
  if (const Group* g = group(opener); g && here.contains(g->leader)) return g->leader;
  if (here.contains(opener)) return opener;
  for (const std::int64_t c : here) {
    const Group* g = group(c);
    if (g && g->leader == c && std::any_of(g->members.begin(), g->members.end(), [&](const auto& m) { return m.char_id != c && here.contains(m.char_id); })) return c;
  }
  return 0;
}

void Zone::send_delve(const PlayerEntity& p, ZoneSink& sink) {
  const DelveFloor& f = *delve_;
  const auto word = [](int n) { return static_cast<std::uint16_t>(std::clamp(n, 0, 65535)); };
  const auto byte = [](int n) { return static_cast<std::uint8_t>(std::clamp(n, 0, 255)); };
  proto::DelveState st;
  st.phase = static_cast<std::uint8_t>(f.phase);
  st.name = f.setup.place->name;
  st.depth = byte(f.setup.depth);
  st.level = byte(f.setup.level);
  st.keeper = f.keeper_name;
  st.keeper_x = f.keeper_at.x;
  st.keeper_z = f.keeper_at.z;
  if (const MobEntity* k = find_mob(f.keeper); k && k->alive()) {
    st.keeper_x = k->pos.x;
    st.keeper_z = k->pos.z;
    st.keeper_pct = byte(static_cast<int>(std::ceil(100.0 * k->hp / std::max(1, k->stats.max_hp))));
  } else if (f.phase == DelvePhase::Folk) {
    st.keeper_pct = 100;
  }
  st.slain = word(std::min(f.goal() == DelveGoalKind::Hunt ? f.slain : f.done, f.need));
  st.need = word(f.need);
  st.champion = f.champion_slain ? 2 : f.champion != 0 ? 1 : 0;
  if (f.ends_tick > tick_) st.seconds = word(static_cast<int>(std::ceil(static_cast<float>(f.ends_tick - tick_) * dt_)));
  st.falls = byte(delve_falls(content_.delves.rules, f.company) - f.falls);
  if (f.phase == DelvePhase::Won && f.setup.depth < kDelveDeepest) {
    const std::int64_t speaker = delve_speaker();
    st.may_lead = speaker == 0 || speaker == p.char_id;
  }
  st.note = f.note;
  for (const DelveTwist* t : f.setup.twists) st.twists.push_back({t->name, t->text});
  // Phase 76
  st.goal = static_cast<std::uint8_t>(f.goal());
  st.elder = f.setup.elder;
  st.doors = static_cast<std::uint8_t>((delve_door_shut(false) ? 1 : 0) | (delve_door_shut(true) ? 2 : 0));
  for (const auto& m : f.marks) st.marks.push_back({m.at.x, m.at.z, m.done});
  if (const auto it = f.hoard.find(p.char_id); f.chest != 0 && it != f.hoard.end()) st.hoard = it->second.empty() ? 2 : 1;
  st.hoard_x = f.hoard_at.x;
  st.hoard_z = f.hoard_at.z;
  send(sink, p, st);
}

}  // namespace ef::game
