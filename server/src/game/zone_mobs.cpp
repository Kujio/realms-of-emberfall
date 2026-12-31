// Zone mobs: spawning, respawning, and driving the AI state machine (mob_ai.hpp).
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include "game/zone.hpp"

namespace ef::game {

namespace {

float yaw_toward(float dx, float dz) { return std::atan2(-dx, -dz); }  // forward is -Z at yaw 0
constexpr float kStokeWithin = 20.0f;  // Phase 50: seconds after dusk within which every camp builds its fire up
constexpr float kSupperWait = 90.0f;   // Phase 55: seconds after dusk a camp's supper waits for its cook to start
constexpr float kWakeWithin = 10.0f;   // Phase 57: seconds after dawn within which every camp's watch calls it up

}  // namespace

// Phase 82 (the robot player waited an hour and more for one that comes one time in four): a named rare comes for sure
// where somebody in the zone has a quest for it, the next time its place is filled.
bool Zone::sought(const MobDef& m) const {
  return std::any_of(players_.begin(), players_.end(), [&](const auto& kv) {
    const QuestBook& book = kv.second.quests;
    return std::any_of(book.active().begin(), book.active().end(), [&](const ActiveQuest& a) {
      const QuestDef* q = content_.find_quest(a.id);
      if (!q || a.step < 0 || a.step >= static_cast<int>(q->steps.size())) return false;
      const QuestStepDef& s = q->steps[static_cast<std::size_t>(a.step)];
      if (s.type == QuestStepType::Collect && count_item(kv.second.inv, s.item) >= s.count) return false;  // (they have it)
      const std::vector<std::string>& ids = s.quarry();
      return std::find(ids.begin(), ids.end(), m.id) != ids.end();
    });
  });
}

EntityId Zone::spawn_group_member(std::size_t g) {
  auto& grp = groups_[g];
  const float ang = static_cast<float>(rng_.uniform()) * 2.0f * kPi;
  const float r = grp.spawn.radius * std::sqrt(static_cast<float>(rng_.uniform()));
  const Bounds b = bounds();
  MobEntity m;
  m.id = new_id();
  m.def = grp.def;
  if (grp.rare && !grp.rare_alive && rng_.chance(grp.rare_next || (!def_.raid && sought(*grp.rare)) ? 1.0f : grp.spawn.rare_chance)) {
    grp.rare_next = false;
    m.def = grp.rare;
    m.rare = true;
    grp.rare_alive = true;
  }
  m.spawn_index = g;
  m.camp_seat = free_camp_seat(g);  // Phase 39 (-1 unless a camp's)
  m.home = settle({std::clamp(grp.spawn.x + std::cos(ang) * r, b.min_x, b.max_x), 0.0f,
                   std::clamp(grp.spawn.z + std::sin(ang) * r, b.min_z, b.max_z)},
                  kMobBodyRadius);
  if (!grp.route.empty()) {  // Phase 35: a patrol starts somewhere along its way, going either way (a loop: onward)
    m.patrol_at = rng_.range(0, static_cast<int>(grp.route.size()) - 1);
    m.patrol_dir = grp.spawn.loop || rng_.chance(0.5) ? 1 : -1;
    m.home = patrol_point(grp, m.patrol_at);
  }
  m.pos = m.home;
  m.dest = m.home;
  m.yaw = static_cast<float>(rng_.uniform()) * 2.0f * kPi - kPi;
  if (grp.spawn.yaw) m.yaw = wrap_angle(*grp.spawn.yaw);  // Phase 78
  if (m.def->civilian) m.service = {m.id, content_.walking_npc(def_.id, m.def->id), m.pos, m.yaw};  // Phase 46
  if (m.service.def && m.service.def->tray_lines > 0) vendor_state(m.service).tray_changed = false;  // Phase 49: (the spawn says so)
  if (m.def->keeps_load) m.carry = m.carry_sent = 0;  // Phase 47: a hawker is never without the tray (the spawn says so)
  m.stats = mob_stats(*m.def, rules_.mob_scaling);
  m.hp = m.stats.max_hp;
  m.state_tick = tick_;
  m.changed_tick = tick_;
  m.next_wander_tick = tick_ + ticks(static_cast<float>(rng_.range(4, 15)));
  grid_.insert(m.id, m.pos.x, m.pos.z);
  ++grp.alive;
  const EntityId id = m.id;
  mobs_.emplace(id, std::move(m));
  return id;
}

EntityId Zone::spawn_mob(const MobDef& def, const Vec3& pos) {
  const Bounds b = bounds();
  MobEntity m;
  m.id = new_id();
  m.owned_def = std::make_shared<const MobDef>(def);  // the caller's definition may not outlive the mob
  m.def = m.owned_def.get();
  m.home = settle({std::clamp(pos.x, b.min_x, b.max_x), 0.0f, std::clamp(pos.z, b.min_z, b.max_z)}, kMobBodyRadius);
  m.pos = m.home;
  m.dest = m.home;
  if (m.def->keeps_load) m.carry = m.carry_sent = 0;  // Phase 47
  m.stats = mob_stats(def, rules_.mob_scaling);
  m.hp = m.stats.max_hp;
  m.state_tick = tick_;
  m.changed_tick = tick_;
  m.next_wander_tick = tick_ + ticks(10.0f);
  const EntityId id = m.id;
  grid_.insert(id, m.pos.x, m.pos.z);
  mobs_.emplace(id, std::move(m));
  return id;
}

const Zone::SpawnGroup* Zone::patrol_of(const MobEntity& m) const {
  if (m.patrol_at < 0 || m.owner != 0 || m.spawn_index >= groups_.size()) return nullptr;
  const SpawnGroup& g = groups_[m.spawn_index];
  return g.route.empty() ? nullptr : &g;
}

Vec3 Zone::patrol_point(const SpawnGroup& g, int i) {
  return g.route[static_cast<std::size_t>(std::clamp(i, 0, static_cast<int>(g.route.size()) - 1))];
}

void Zone::advance_patrol(MobEntity& m, const SpawnGroup& g) {
  // Back on its way after a fight (it leashed to where the fight began): first the point it was walking to.
  const Vec3 was_going = patrol_point(g, m.patrol_at);
  if (horizontal_distance(m.pos, was_going) >= 0.5f) {
    m.dest = was_going;
    return;
  }
  const int last = static_cast<int>(g.route.size()) - 1;
  if (g.spawn.loop) {
    m.patrol_at = next_loop_point(m.patrol_at, last + 1);
    m.patrol_dir = 1;  // a loop is walked forward (head_home reads the leg it is on from this)
  } else {
    m.patrol_at = next_patrol_point(m.patrol_at, m.patrol_dir, 0, last);
  }
  m.dest = patrol_point(g, m.patrol_at);
}

// ------------------------------------------------------------------ Phase 36: hours

// Out of its hours, a route walker goes home the way it came (its legs are known open ground; a straight line to its
// door may cross a house): back along a back-and-forth route, or round a loop whichever way is shorter.
void Zone::head_home(MobEntity& m, const SpawnGroup& g) {
  const int n = static_cast<int>(g.route.size());
  m.patrol_at = std::clamp(m.patrol_at, 0, n - 1);
  if (!m.homeward) {
    m.homeward = true;
    if (g.spawn.loop) {
      // It is walking the leg from `behind` to `ahead` (patrol_dir says which way round). Measure both ways home
      // to point 0: on round the way it is going, or back along the leg and round the other way.
      const int d = m.patrol_dir < 0 ? -1 : 1;
      const int ahead = m.patrol_at;
      const int behind = (ahead - d + n) % n;
      const auto way_home = [&](int from, int dir) {
        float len = 0.0f;
        for (int i = from; i != 0; i = (i + dir + n) % n)
          len += horizontal_distance(g.route[static_cast<std::size_t>(i)], g.route[static_cast<std::size_t>((i + dir + n) % n)]);
        return len;
      };
      const float on = horizontal_distance(m.pos, g.route[static_cast<std::size_t>(ahead)]) + way_home(ahead, d);
      const float back = horizontal_distance(m.pos, g.route[static_cast<std::size_t>(behind)]) + way_home(behind, -d);
      if (back < on) m.patrol_at = behind;
      m.patrol_dir = back < on ? -d : d;
    } else {
      if (m.patrol_dir > 0 && m.patrol_at > 0) --m.patrol_at;  // turn round on the leg it is walking
      m.patrol_dir = -1;
    }
  }
  if (m.patrol_at != 0 && horizontal_distance(m.pos, g.route[static_cast<std::size_t>(m.patrol_at)]) < 0.5f)
    m.patrol_at = g.spawn.loop ? (m.patrol_at + m.patrol_dir + n) % n : std::max(m.patrol_at - 1, 0);
  m.dest = g.route[static_cast<std::size_t>(m.patrol_at)];
}

bool Zone::on_duty(const SpawnGroup& g) const {
  return hours_open(g.spawn.hours == SpawnHours::Day, g.spawn.hours == SpawnHours::Night, night_);
}

Vec3 Zone::home_point(std::size_t g) const {
  const SpawnGroup& grp = groups_[g];
  if (!grp.route.empty()) return grp.route.front();
  const Bounds b = bounds();
  return settle({std::clamp(grp.spawn.x, b.min_x, b.max_x), 0.0f, std::clamp(grp.spawn.z, b.min_z, b.max_z)}, kMobBodyRadius);
}

void Zone::set_night(bool night) {
  if (!night_known_) indoors_at_once_ = true;  // just loaded: nobody is watching anyone walk home
  // Phase 50: at dusk each camp's watch builds its fire up (camp_chore), not every camp at the same moment.
  if (night_known_ && night != night_)
    for (auto& g : groups_) {
      g.stoke_tick = night && g.spawn.camp ? tick_ + std::max<std::uint32_t>(1, ticks(static_cast<float>(rng_.uniform()) * kStokeWithin)) : 0;
      // Phase 55: and has supper, if there is anything by it to eat (its cook looks: night falls on a camp with its
      // fire built up within kStokeWithin, and given up kSupperWait after dusk if nobody has started cooking by then).
      end_supper(g);
      if (night && camp_has_food(g)) {
        g.supper = Supper::Due;
        g.supper_until = tick_ + ticks(kSupperWait);
      }
      // Phase 57: at dawn what supper left makes breakfast; without any, the watch only calls the others up.
      g.called = false;
      g.wake_tick = 0;
      if (night && g.kept) {  // (a day too short to have seen to it)
        g.kept = nullptr;
        g.stock_dirty = true;
      } else if (!night && g.kept) {
        g.breakfast = true;
        g.supper = Supper::Due;
        g.supper_until = tick_ + ticks(kSupperWait);
      } else if (!night && g.spawn.camp) {
        g.wake_tick = tick_ + std::max<std::uint32_t>(1, ticks(static_cast<float>(rng_.uniform()) * kWakeWithin));
      }
    }
  night_known_ = true;
  night_ = night;
}

void Zone::go_indoors(MobEntity& m, ZoneSink& sink) {
  // Like a death without a corpse: the entity is unseen (clients see it despawn) until its hours begin again.
  m.threat.clear();
  m.forget_hurts();
  m.buffs.clear();
  m.buffs_dirty = false;
  m.stunned_until = 0;
  m.hp = m.stats.max_hp;
  m.away = true;
  m.bought = nullptr;  // Phase 51: taken in with it
  end_shop(m);
  end_chat(m);  // Phase 52
  end_task(m, false);  // Phase 78: and what it was at, if its door was right there
  // Phase 37: the frightened stay in a while (if their hours run on); the rest come out when their hours begin.
  const auto& town = content_.social;
  m.return_tick = m.frightened ? tick_ + std::max<std::uint32_t>(1, ticks(town.hide_min_seconds + static_cast<float>(rng_.uniform()) * (town.hide_max_seconds - town.hide_min_seconds))) : 0;
  set_mob_state(m, AiState::Respawn);
  grid_.remove(m.id);
  if (m.spawn_index < groups_.size()) --groups_[m.spawn_index].alive;
  for (auto& [oid, o] : mobs_) {  // nobody goes on fighting it, as for a death
    o.threat.remove(m.id);
    if (o.is_pet() && o.pet_target == m.id) o.pet_target = 0;
  }
  sink.zone_mob_died(def_.id, m.id);  // a raid mark on it clears
  for (auto& [id, p] : players_) {
    if (p.target != m.id) continue;
    p.target = 0;
    stop_attacks(p);
    send_target_info(p, sink);
  }
}

void Zone::set_mob_state(MobEntity& m, AiState s) {
  const AiState old = m.state;
  m.state = s;
  m.state_tick = tick_;
  m.changed_tick = tick_;
  // Phase 35: a patrol's fight is measured from where it began, however the fight starts (its own aggro, a
  // hit, an assist call), so the leash never pulls it back to where it stood before its last step.
  const bool calm_before = old == AiState::Idle || old == AiState::Wander;
  const bool calm_now = s == AiState::Idle || s == AiState::Wander;
  // Phase 41: so is a camp member's out on an errand.
  // Phase 65: and a world event's raider or giant on its way.
  if (calm_before && !calm_now && (patrol_of(m) || m.errand != CampErrand::None || m.event_pace > 0.0f)) m.home = m.pos;
  // Phase 39: a camp's member set to fighting (by its own aggro, a blow, or an ally's call) cries out when it next
  // thinks; recorded here, as it happens, so a fight that starts between two thoughts is not missed.
  if (calm_before && (s == AiState::Chase || s == AiState::Aggro) && camp_of(m)) m.cry_pending = true;
  switch (s) {
    case AiState::Idle: {
      // Phase 35: a patrol rests a little at either end of its way (or where a fight left it), then walks on;
      // Phase 36: townsfolk at their errands (a lingering route) a little longer at every stop.
      const SpawnGroup* pg = patrol_of(m);
      const int rest = pg ? (pg->spawn.linger ? rng_.range(4, 12) : rng_.range(3, 8)) : rng_.range(6, 18);
      m.next_wander_tick = tick_ + ticks(static_cast<float>(rest));
      m.dest = m.pos;
      if (old == AiState::Leash) {
        // Reset after evading home, unless its foes simply vanished (feign death, evade): then it
        // walked home as it was. Phase 18: a mob with specials (a boss) always resets whole: its enrage
        // and adds reset as it leashes, and keeping its wounds would let a feign death strip those for free.
        if (!m.forgot || !m.def->specials.empty()) m.hp = m.stats.max_hp;
        m.hurt_to = std::numeric_limits<int>::max();  // Phase 61: what still burned it on its way back is over too
        m.fled = false;
        m.forgot = false;
      }
      break;
    }
    case AiState::Wander: {
      if (off_duty(m)) {  // Phase 36: home (Phase 37: or frightened)
        if (const SpawnGroup* pg = patrol_of(m)) head_home(m, *pg);
        else m.dest = home_point(m.spawn_index);
        break;
      }
      if (const SpawnGroup* pg = patrol_of(m)) {
        advance_patrol(m, *pg);
        break;
      }
      const float ang = static_cast<float>(rng_.uniform()) * 2.0f * kPi;
      const float r = m.def->wander_radius * std::sqrt(static_cast<float>(rng_.uniform()));
      const Bounds b = bounds();
      m.dest = {std::clamp(m.home.x + std::cos(ang) * r, b.min_x, b.max_x), 0.0f,
                std::clamp(m.home.z + std::sin(ang) * r, b.min_z, b.max_z)};
      if (!nav_.walkable(m.dest.x, m.dest.z)) m.dest = m.home;  // wandering into a wall: stay put
      break;
    }
    case AiState::Leash:
      m.threat.clear();
      m.forget_hurts();
      m.npc_damage = 0;
      m.stunned_until = 0;
      m.dest = m.home;
      break;
    case AiState::Flee:
      m.fled = true;
      break;
    case AiState::Chase:
    case AiState::Aggro:
      if (old == AiState::Idle || old == AiState::Wander) m.swing_ready_tick = std::max(m.swing_ready_tick, tick_ + ticks(0.5f));
      break;
    case AiState::Dead:
      // Phase 39: struck down before it could cry out (the first blow killed it): its fall still wakes the camp.
      if (m.cry_pending) {
        m.cry_pending = false;
        rouse_camp(m);
      }
      break;
    case AiState::Respawn:
      break;
  }
}

EntityId Zone::mob_target(MobEntity& m) {
  for (;;) {
    const EntityId id = m.threat.top();
    if (id == 0) return 0;
    if (const PlayerEntity* p = find(id); p && !p->dead && !p->feigned) return id;
    if (const MobEntity* o = find_mob(id); o && o->alive() && o->id != m.id &&
                                           (o->is_pet() || (mobs_hostile(m, *o) && o->state != AiState::Leash)))
      return id;
    m.threat.remove(id);
  }
}

bool Zone::foe_position(EntityId id, Vec3& out) const {
  if (const PlayerEntity* p = find(id)) {
    out = p->pos;
    return true;
  }
  if (auto it = mobs_.find(id); it != mobs_.end() && it->second.alive()) {
    out = it->second.pos;
    return true;
  }
  return false;
}

void Zone::mob_move_toward(MobEntity& m, const Vec3& to, float speed, float stop_distance) {
  if ((control_bits(m.buffs) & kControlRoot) != 0) speed = 0.0f;  // rooted: turn to face, but stay put
  speed *= move_speed_multiplier(m.buffs);                          // snares
  Vec3 goal = to;
  float stop = stop_distance;
  // Walls in the way: follow a path (refreshed when the goal moves or it grows old), else go straight.
  if (!nav_.empty() && speed > 0.0f && horizontal_distance_sq(m.pos, to) > (stop_distance + 0.5f) * (stop_distance + 0.5f) &&
      !nav_.line_walkable(m.pos, to)) {
    const bool stale = m.path_next >= m.path.size() || horizontal_distance_sq(m.path_goal, to) > 9.0f || tick_ - m.path_tick > ticks(3.0f);
    if (stale && path_budget_ > 0) {
      --path_budget_;
      m.path_goal = to;
      m.path_tick = tick_;
      m.path_next = 0;
      if (!nav_.find_path(m.pos, to, m.path)) m.path.clear();
    }
    while (m.path_next < m.path.size() && horizontal_distance_sq(m.pos, m.path[m.path_next]) < 0.25f) ++m.path_next;
    if (m.path_next < m.path.size() && m.path_next + 1 < m.path.size()) {
      goal = m.path[m.path_next];
      stop = 0.0f;
    } else if (m.path_next < m.path.size()) {
      goal = m.path[m.path_next];
    }
  } else if (!m.path.empty()) {
    m.path.clear();
    m.path_next = 0;
  }
  const float dx = goal.x - m.pos.x;
  const float dz = goal.z - m.pos.z;
  const float d = std::sqrt(dx * dx + dz * dz);
  if (d > 1e-4f) m.yaw = yaw_toward(dx, dz);
  if (d <= stop + 1e-3f || speed <= 0.0f) return;
  const float step = std::min(speed * dt_, d - stop);
  m.pos = settle({m.pos.x + dx / d * step, 0.0f, m.pos.z + dz / d * step}, kMobBodyRadius);
  m.changed_tick = tick_;
}

void Zone::practice_rest(MobEntity& m) {
  constexpr float kForgets = 8.0f;  // seconds
  if (!m.alive() || tick_ - m.changed_tick <= ticks(kForgets) || (m.hp == m.stats.max_hp && m.threat.empty() && m.damage_by.empty())) return;
  m.threat.clear();
  m.forget_hurts();
  m.buffs.clear();
  m.buffs_dirty = true;
  m.hp = m.stats.max_hp;
  m.changed_tick = tick_;
}

void Zone::mob_think(MobEntity& m, ZoneSink& sink) {
  if (m.def->practice) return practice_rest(m);  // Phase 78
  if (m.inert()) return;  // Phase 65: a rift's shard only stands there (Phase 76: so does a delve's ward)
  const auto& sc = rules_.mob_scaling;
  const std::uint8_t ctl = control_bits(m.buffs);
  // Stunned and mesmerized mobs do nothing at all (and notice nothing).
  const bool stunned = m.stunned_until > tick_ || (ctl & kControlMez) != 0;
  const bool calm = m.state == AiState::Idle || m.state == AiState::Wander;
  // Phase 39: a camp's member that turned from calm to a fight since it last thought (it spotted someone, or was
  // set on) cries out.
  // Stunned or mesmerized, it cries out once it comes to (if it still has someone to fight then).
  if (m.cry_pending && !stunned) {
    m.cry_pending = false;
    if (!calm && mob_target(m) != 0) camp_cry(m, sink);
  }
  if (!calm) stand_up(m);  // a fight gets a sleeper up, whatever it is doing (feared, it runs from here)
  // Phase 43: an errand-goer drops what it carries to fight, or to run in fear (which returns before its errand
  // is thought about, PR #39 review).
  if (!calm || (ctl & kControlFear) != 0) {
    if (!m.def->keeps_load) m.carry = -1;
    stop_eating(m);  // Phase 55: and its supper
    m.bought = nullptr;  // Phase 51: and what it bought at the tray (and stops shopping)
    end_shop(m);
    end_chat(m);  // Phase 52: and talking
    end_chore(m);  // Phase 48: nor does it go on with what it was at by the fire
    end_task(m, false);  // Phase 54: nor with a task of its round (before fear runs it off)
  }

  // Proximity aggro (staggered): the first living, non-trivial player in range (Phase 39: nearer, asleep).
  const float aggro = aggro_reach(m);
  if (calm && !stunned && aggro > 0.0f && (tick_ + m.id) % static_cast<std::uint32_t>(sc.aggro_scan_ticks) == 0) {
    scratch_near_.clear();
    grid_.query(m.pos.x, m.pos.z, aggro, scratch_near_);
    PlayerEntity* pick = nullptr;
    PlayerEntity* to_warn = nullptr;  // Phase 40: the first a guard orders off instead (warned after the loop)
    const float sneak_r = aggro * rules_.stealth.sneak_aggro_mult;
    for (EntityId id : scratch_near_) {
      PlayerEntity* p = find(id);
      if (!p || p->dead || p->stealthed() || con_color(p->level, m.def->level, rules_.con) == Con::Grey) continue;
      if (event_spares(m, *p)) continue;  // Phase 69
      // Only foes: a faction that does not hate the player leaves them be (guards and the like).
      const bool faction_member = !m.def->faction.empty() && content_.find_faction(m.def->faction);
      const Regard r = faction_member ? regard(*p, m.def->faction) : Regard::Scowls;
      if (faction_member && !attacks_on_sight(r)) continue;
      // Sneaking players have to come closer before they are noticed.
      if (p->sneaking && horizontal_distance(p->pos, m.pos) > sneak_r) continue;
      if (!collision_.segment_clear(m.pos, p->pos)) continue;  // Phase 18: noticed only in sight, not through a wall
      // Phase 40: a guard orders off one its city only threatens, and gives them time to go.
      if (faction_member && m.def->guard && r == Regard::Threatening) {
        const GuardStance st = guard_stance(m, *p);
        if (st == GuardStance::Warn && !to_warn) to_warn = p;
        if (st != GuardStance::Attack) continue;
      }
      pick = p;
      break;
    }
    if (pick) engage(m, *pick, 1.0, sink);  // after the loop: engage() reuses scratch_near_
    else if (to_warn) guard_warn(m, *to_warn, sink);  // (and so does its say line)
    if (!pick && m.def->guard && !off_duty(m)) guard_scan(m, sink);  // (Phase 37: its watch over, it goes home)
  }
  // Phase 37: townsfolk keep an eye out for fights (staggered like aggro), and the talkative say a line now and then.
  if (calm && !stunned && m.def->civilian && (tick_ + m.id) % static_cast<std::uint32_t>(sc.aggro_scan_ticks) == 0) townsfolk_watch(m, sink);
  if (m.def->bark_set >= 0 && !stunned) mob_bark(m, sink);

  const EntityId tid = m.state == AiState::Leash ? 0 : mob_target(m);
  Vec3 tpos;
  const bool has_t = tid != 0 && foe_position(tid, tpos);
  const float r = reach(m);
  if (!stunned && (ctl & kControlFear) != 0) {
    // Feared: run from whoever cast it (or the top of the threat list), never attack, and keep
    // the current AI state for when the fear ends.
    Vec3 from = has_t ? tpos : m.home;
    for (const auto& b : m.buffs)
      if ((b.control() & kControlFear) != 0)
        if (const PlayerEntity* c = find(b.caster)) from = c->pos;
    const float dx = m.pos.x - from.x;
    const float dz = m.pos.z - from.z;
    const float d = std::max(0.001f, std::sqrt(dx * dx + dz * dz));
    // Phase 19 (audit M13f): fear never runs a mob past its leash: at the edge it cowers where it stands
    // (a fear cannot drag it across the zone, away from where it would reset).
    const Vec3 away{m.pos.x + dx / d * 5.0f, m.pos.y, m.pos.z + dz / d * 5.0f};
    const float step = m.def->run_speed * 0.6f * dt_;  // where this tick would take it, not the 5 m aim point
    const Vec3 next{m.pos.x + dx / d * step, m.pos.y, m.pos.z + dz / d * step};
    // A mob already past the leash (a chase carried it out) may still run back toward home: the limit is
    // the leash or where it stands now, whichever is farther (PR #13 review).
    const float limit = std::max(m.def->leash_radius, horizontal_distance(m.pos, m.home));
    if (m.def->leash_radius <= 0.0f || horizontal_distance(next, m.home) <= limit) {
      // A wall in the way sends it along a path whose waypoint may lie elsewhere: a step that would still
      // end farther out than that is taken back (PR #13 review).
      const Vec3 before = m.pos;
      const auto before_changed = m.changed_tick;
      mob_move_toward(m, away, m.def->run_speed * 0.6f, 0.0f);
      if (m.def->leash_radius > 0.0f && horizontal_distance(m.pos, m.home) > limit) {
        m.pos = before;
        m.changed_tick = before_changed;
      }
    }
    m.last_melee_tick = tick_;  // fleeing in fear is not being kited
    return;
  }
  // A rooted mob cannot close the distance; it waits rather than giving up the chase.
  if ((ctl & kControlRoot) != 0) m.last_melee_tick = tick_;
  AiInputs in;
  in.state = m.state;
  in.hp_fraction = static_cast<float>(m.hp) / static_cast<float>(std::max(1, m.stats.max_hp));
  in.has_target = has_t;
  in.target_distance = has_t ? horizontal_distance(m.pos, tpos) : 0.0f;
  // Phase 35: a calm patrol's leash is anchored where it walks, so a fight is measured from where it began (the
  // next point of its road may be farther off than its leash).
  const SpawnGroup* patrol = patrol_of(m);
  if (patrol && (m.state == AiState::Idle || m.state == AiState::Wander)) m.home = m.pos;
  const bool marching = event_walk(m);  // Phase 65: a world event's raider or giant keeps to its way
  // Phase 36: out of its group's hours, a calm member walks home and goes indoors (at once when the zone has only
  // just learned the hour).
  // Phase 37: so does a townsperson frightened by a fight, running.
  const bool going_home = off_duty(m);
  if (!going_home) m.homeward = false;  // its hours came round again before it was home: back to its round
  if (going_home && (m.state == AiState::Idle || m.state == AiState::Wander)) {
    const Vec3 door = home_point(m.spawn_index);
    if (indoors_at_once_ || horizontal_distance(m.pos, door) < 0.5f) return go_indoors(m, sink);
    if (m.state == AiState::Idle) {
      set_mob_state(m, AiState::Wander);  // sets off home
    } else if (patrol) {
      head_home(m, *patrol);  // on to the next point on the way
    } else {
      m.dest = door;
      m.home = door;
    }
    in.state = m.state;  // it may have just set off: the AI step below must see that, not the rest it left
  }
  // Phase 39: a camp's member turns in at night (walks to its seat round the fire and sleeps there) and gets up
  // at dawn; while turned in, its own wandering waits.
  // Phase 41: by day, a camp's member out on an errand (walking out, lingering, walking back): its own wandering
  // waits too. (First: nightfall ends an errand, and the evening then takes it to its seat.)
  const bool on_errand = camp_errand(m, sink);
  const bool turned_in = camp_evening(m);
  // Phase 48: or putting what lies by the fire to use (an errand, or bed, comes first).
  if ((on_errand || turned_in) && m.chore != CampChore::None) end_chore(m);
  const bool busy = !on_errand && !turned_in && camp_chore(m, sink);
  const bool shopping = !busy && town_shop(m, sink);  // Phase 51: a townsperson stopped at a hawker's tray
  const bool talking = !busy && !shopping && town_chat(m, sink);  // Phase 52: or for a word with another
  if (m.task_until != 0 && (tick_ >= m.task_until || m.state != AiState::Idle))  // Phase 54: done (or called off)
    end_task(m, m.state == AiState::Idle);
  if (m.serving != 0) {  // (a hawker whose customer is gone, killed or called off some other way, is free again)
    const MobEntity* b = find_mob(m.serving);
    if (!b || !b->alive() || b->shop == ShopStep::None || b->shop_at != m.id) m.serving = 0;
  }
  in.state = m.state;
  in.distance_from_spawn = horizontal_distance(m.pos, m.home);
  in.state_seconds = static_cast<float>(tick_ - m.state_tick) * dt_;
  // Phase 18: reach counts only in sight: a foe behind a wall is neither hit nor treated as in melee (the
  // mob walks round to it, and gives up the chase in time like any kited mob).
  const bool sight = has_t && in.target_distance <= r * 1.5f && collision_.segment_clear(m.pos, tpos);  // (only near matters)
  if (sight && in.target_distance <= r) m.last_melee_tick = tick_;
  in.seconds_since_melee = static_cast<float>(tick_ - m.last_melee_tick) * dt_;
  // Phase 35: a patrol walks on without stopping at the points along the way (only at either end).
  // Phase 36: a loop rests only at its first point, a lingering route at every one.
  if (patrol && !going_home && m.state == AiState::Wander && horizontal_distance(m.pos, m.dest) < 0.5f && !patrol->spawn.linger) {
    const int last = static_cast<int>(patrol->route.size()) - 1;
    const bool end = patrol->spawn.loop ? m.patrol_at == 0 : (m.patrol_at == 0 || m.patrol_at == last);
    if (!end) advance_patrol(m, *patrol);
  }
  // Phase 52: one waiting for another to come over for a word has not arrived anywhere (it puts nothing down meanwhile).
  in.at_destination = !talking && horizontal_distance(m.pos, m.dest) < 0.5f;
  in.wander_due = (m.def->wander_radius > 0.0f || patrol || going_home) && tick_ >= m.next_wander_tick && !marching && !turned_in && !on_errand && !busy && !shopping && !talking;
  in.fled_this_fight = m.fled;
  const AiParams params{r, m.def->leash_radius, m.def->flee_hp_pct, sc.flee_seconds, sc.chase_seconds, m.def->respawn_seconds};
  const AiState next = stunned ? m.state : next_ai_state(in, params);
  if (next == AiState::Leash && m.state != AiState::Leash && !m.def->specials.empty()) reset_specials(m, sink);
  if (next != m.state) {
    const AiState was = m.state;
    set_mob_state(m, next);
    if (patrol && patrol->spawn.linger && !m.def->loads.empty() && !m.def->keeps_load) {
      if (patrol->spawn.tasks.empty()) townsperson_load(m, was, sink);  // Phase 47
      else route_task(m, was, sink);  // Phase 54: its round has a task at each stop instead
    }
  }
  if (stunned) return;
  if (m.windup.id != 0) {  // Phase 60: it stands where it is until its strike lands (or, no longer fighting, is called off)
    if (!still_winding(m)) return stop_strike(m, sink);
    ++m.last_melee_tick;  // standing still by its own choice is not being kited
    if (tick_ >= m.windup.land_tick) land_strike(m, sink);
    return;
  }

  const float speed = m.def->run_speed;
  switch (m.state) {
    case AiState::Idle:
      if (m.hp < m.stats.max_hp) {  // calm mobs recover 1% per second
        m.hp_acc += 0.01f * static_cast<float>(m.stats.max_hp) * dt_;
        if (m.hp_acc >= 1.0f) {
          const int whole = static_cast<int>(m.hp_acc);
          m.hp = std::min(m.stats.max_hp, m.hp + whole);
          m.hp_acc -= static_cast<float>(whole);
          m.changed_tick = tick_;
        }
      }
      break;
    case AiState::Wander:
      // Phase 37: hailed, it stands a moment (Phase 51: or serves at its tray; Phase 52: or stops for a word)
      if ((tick_ < m.pause_until || m.serving != 0 || m.chat == ChatStep::Waiting || m.chat == ChatStep::Talking) && !going_home) break;
      mob_move_toward(m, m.dest, marching ? m.event_pace : speed * (m.frightened ? 1.0f : 0.4f), 0.0f);  // the frightened run
      break;
    case AiState::Chase:
      if (has_t) mob_move_toward(m, tpos, speed, r * 0.7f);
      if (has_t && !m.def->specials.empty()) mob_specials(m, tid, sink);  // casts and summons reach a kiter
      break;
    case AiState::Aggro:
      if (!has_t) break;
      mob_move_toward(m, tpos, speed, sight ? r * 0.7f : 0.0f);  // follow a target edging away (or round a wall)
      if (!m.def->specials.empty()) {
        const EntityId mid = m.id;
        mob_specials(m, tid, sink);
        if (!find_mob(mid) || !m.alive()) break;
        if (m.windup.id != 0) break;  // Phase 60: it has just begun to wind up: no swing on top of the warning
      }
      // Phase 18: no swings through walls, checked again where the mob now stands (it may have moved).
      if (tick_ >= m.swing_ready_tick && horizontal_distance(m.pos, tpos) <= r && collision_.segment_clear(m.pos, tpos)) {
        m.swing_ready_tick = tick_ + std::max<std::uint32_t>(1, ticks(m.def->attack_delay * attack_delay_multiplier(m.buffs)));
        if (PlayerEntity* tp = find(tid)) mob_swing(m, *tp, sink, false);
        else if (MobEntity* o = find_mob(tid); o && o->is_pet()) mob_swing_pet(m, *o, sink);
        else if (o) mob_swing_mob(m, *o, sink);
      }
      break;
    case AiState::Flee:
      if (has_t) {
        const float dx = m.pos.x - tpos.x;
        const float dz = m.pos.z - tpos.z;
        const float d = std::max(0.001f, std::sqrt(dx * dx + dz * dz));
        mob_move_toward(m, {m.pos.x + dx / d * 5.0f, m.pos.y, m.pos.z + dz / d * 5.0f}, speed * 0.6f, 0.0f);
      }
      break;
    case AiState::Leash:
      mob_move_toward(m, m.home, speed * 1.5f, 0.0f);
      break;
    case AiState::Dead:
    case AiState::Respawn:
      break;
  }
}

// ------------------------------------------------------------------ Phase 12: guards

bool Zone::mobs_hostile(const MobEntity& a, const MobEntity& b) {
  // A city guard and a wild monster (never a pet, never another guard), either way round.
  auto wild = [](const MobEntity& m) { return !m.is_pet() && !m.def->guard && !m.def->civilian; };  // Phase 36: not townsfolk
  return (a.def->guard && !a.is_pet() && wild(b)) || (b.def->guard && !b.is_pet() && wild(a));
}

void Zone::guard_scan(MobEntity& guard, ZoneSink& /*sink*/) {
  // A monster fighting in a guard's sight (chasing or hitting someone: a train led into town) is
  // attacked. Monsters minding their own business are left alone.
  scratch_near_.clear();
  grid_.query(guard.pos.x, guard.pos.z, guard.def->aggro_radius, scratch_near_);
  MobEntity* pick = nullptr;
  float best = 0.0f;
  for (EntityId id : scratch_near_) {
    MobEntity* o = find_mob(id);
    if (!o || o == &guard || !o->alive() || !mobs_hostile(guard, *o)) continue;
    // Phase 69: (those who come against the city are its business, whatever they are doing)
    if (o->state != AiState::Chase && o->state != AiState::Aggro && o->state != AiState::Flee && (o->state == AiState::Leash || !event_at_gate(guard, *o))) continue;
    const float d = horizontal_distance(o->pos, guard.pos);
    if (d > guard.def->aggro_radius || (pick && d >= best)) continue;
    pick = o;
    best = d;
  }
  if (pick) engage_id(guard, pick->id, 1.0);  // calls the other guards in (call_assist)
}

void Zone::process_respawns() {
  for (auto it = mobs_.begin(); it != mobs_.end();) {
    MobEntity& m = it->second;
    if (m.alive()) {
      ++it;
      continue;
    }
    if (m.spawn_index >= groups_.size()) {  // hand-placed: gone for good
      it = mobs_.erase(it);
      continue;
    }
    // Phase 37: the frightened stay in hide_seconds after the last fight seen by their door (looked for once a
    // second, and when they are due out), not just after they went in; out of their hours too, so a fight
    // that ends just before their hours begin still keeps them in a while.
    if (m.away && m.frightened && ((tick_ + m.id) % ticks(1.0f) == 0 || (m.return_tick != 0 && tick_ >= m.return_tick)) &&
        fight_near(home_point(m.spawn_index), content_.social.fear_radius) != 0) {
      const auto& town = content_.social;
      const float hide = town.hide_min_seconds + static_cast<float>(rng_.uniform()) * (town.hide_max_seconds - town.hide_min_seconds);
      m.return_tick = std::max(m.return_tick, tick_ + std::max<std::uint32_t>(1, ticks(hide)));
    }
    // Phase 36: nobody comes (back) out of doors before the group's hours; those who went indoors come back out
    // a few at a time once they begin, not all on the same tick (a fright still being sat out is kept).
    if (!on_duty(groups_[m.spawn_index])) {
      if (!m.frightened || m.return_tick < tick_) m.return_tick = 0;
      ++it;
      continue;
    }
    if (m.away && m.return_tick == 0) m.return_tick = tick_ + ticks(static_cast<float>(rng_.range(1, 30)));
    AiInputs in;
    in.state = m.state;
    in.state_seconds = static_cast<float>(tick_ - m.state_tick) * dt_;
    AiParams params;
    params.respawn_seconds = m.def->respawn_seconds;
    // Phase 82: a rare's place stays empty for long after it, but not for whoever has yet to find it.
    if (m.rare && m.state == AiState::Respawn && !def_.raid && m.spawn_index < groups_.size() && sought(*m.def))
      params.respawn_seconds = std::min(params.respawn_seconds, groups_[m.spawn_index].def->respawn_seconds);
    const AiState next = m.away ? (tick_ >= m.return_tick ? AiState::Idle : m.state) : next_ai_state(in, params);
    if (next == AiState::Idle) {
      // A respawn is a new entity: clients saw the old one despawn when it died.
      const std::size_t g = m.spawn_index;
      const bool was_away = m.away;
      MobEntity::News news = was_away ? std::move(m.news) : MobEntity::News{};  // Phase 53: what it saw before it went in
      if (m.rare) groups_[g].rare_alive = false;
      it = mobs_.erase(it);
      const EntityId nid = spawn_group_member(g);
      if (MobEntity* back = was_away ? find_mob(nid) : nullptr) {  // Phase 36: out of its own door, setting off
        back->news = std::move(news);
        back->home = back->pos = back->dest = back->service.pos = home_point(g);
        if (back->patrol_at >= 0) back->patrol_at = 0;
        if (back->patrol_dir < 0) back->patrol_dir = 1;
        grid_.update(nid, back->pos.x, back->pos.z);
      }
      continue;
    }
    if (next != m.state) set_mob_state(m, next);
    ++it;
  }
}

}  // namespace ef::game
