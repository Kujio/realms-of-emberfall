// Phase 39: wild camps. The zones' own peoples (brigands, skulks, mirefolk, the cult, the giant clans) keep camps
// round a fire (a spawn group marked "camp"). By day they wander about it as before; at night all but one turn in
// and sleep on their seats round the fire (social.json camp), noticing a player only close by, while the first
// keeps watch. A member who spots someone (or is set on) cries out, and the camp stays up a while.
#include <algorithm>
#include <cmath>

#include "game/zone.hpp"

namespace ef::game {

namespace {

float facing(float dx, float dz) { return std::atan2(-dx, -dz); }  // as zone_mobs.cpp's yaw_toward: forward is -Z at yaw 0

bool calm_state(AiState s) { return s == AiState::Idle || s == AiState::Wander; }

}  // namespace

const Zone::SpawnGroup* Zone::camp_of(const MobEntity& m) const {
  if (m.camp_seat < 0 || m.owner != 0 || m.spawn_index >= groups_.size()) return nullptr;
  const SpawnGroup& g = groups_[m.spawn_index];
  return g.spawn.camp ? &g : nullptr;
}

int Zone::free_camp_seat(std::size_t group) const {
  if (group >= groups_.size()) return -1;
  const SpawnGroup& g = groups_[group];
  if (!g.spawn.camp) return -1;
  std::uint32_t taken = 0;  // a camp has at most 8 seats (content validation)
  for (const auto& [id, o] : mobs_)
    if (o.spawn_index == group && o.alive() && o.camp_seat >= 0 && o.camp_seat < 32) taken |= 1u << static_cast<unsigned>(o.camp_seat);
  for (int i = 0; i < std::min(g.spawn.count, 32); ++i)
    if ((taken & (1u << static_cast<unsigned>(i))) == 0) return i;
  return -1;  // (no more living members than seats, so never)
}

Vec3 Zone::camp_seat_point(const SpawnGroup& g, int seat) const {
  const auto [x, z] = camp_seat(g.spawn, seat, content_.social.camp_seat_radius);
  const Bounds b = bounds();
  return settle({std::clamp(x, b.min_x, b.max_x), 0.0f, std::clamp(z, b.min_z, b.max_z)}, kMobBodyRadius);
}

void Zone::stand_up(MobEntity& m) {
  if (!m.sitting) return;
  m.sitting = false;
  m.changed_tick = tick_;
}

float Zone::aggro_reach(const MobEntity& m) const {
  return m.sitting ? m.def->aggro_radius * content_.social.camp_doze_aggro_mult : m.def->aggro_radius;
}

bool Zone::camp_evening(MobEntity& m) {
  const SpawnGroup* g = camp_of(m);
  if (!g) {  // not a camp's (or charmed away from it)
    stand_up(m);
    return false;
  }
  if (!calm_state(m.state)) {  // a fight gets it up; still turned in, it goes back to its seat after
    stand_up(m);
    m.camp_turn_tick = 0;
    return false;
  }
  // Night, the camp not roused, and not the one keeping watch: it turns in.
  const bool roused = tick_ < g->roused_until;
  const bool bed = night_ && m.camp_seat > 0 && !roused;
  if (bed != m.bedded) {
    // The hour turned: each turns in (or gets up) a little apart from the others. A roused camp is up at once.
    if (roused) {
      m.camp_turn_tick = tick_;
    } else if (m.camp_turn_tick == 0) {
      m.camp_turn_tick = tick_ + std::max<std::uint32_t>(1, ticks(1.0f + 19.0f * static_cast<float>(rng_.uniform())));
    }
    if (tick_ >= m.camp_turn_tick) {
      m.bedded = bed;
      m.camp_turn_tick = 0;
      if (!bed) {
        stand_up(m);
        if (m.state == AiState::Idle) m.next_wander_tick = tick_ + ticks(static_cast<float>(rng_.range(2, 10)));
      }
    }
  } else {
    m.camp_turn_tick = 0;  // the hour turned back before it got round to it
  }
  if (!m.bedded) return false;
  const Vec3 seat = camp_seat_point(*g, m.camp_seat);
  if (horizontal_distance(m.pos, seat) < 0.5f) {
    if (m.state != AiState::Idle) set_mob_state(m, AiState::Idle);
    if (!m.sitting) {  // down on its seat, facing the fire
      m.sitting = true;
      const float dx = g->spawn.x - m.pos.x;
      const float dz = g->spawn.z - m.pos.z;
      if (dx * dx + dz * dz > 1e-6f) m.yaw = facing(dx, dz);
      m.changed_tick = tick_;
    }
  } else {
    stand_up(m);
    if (m.state != AiState::Wander) set_mob_state(m, AiState::Wander);
    m.dest = seat;  // (set_mob_state picked a wander point of its own)
  }
  return true;
}

void Zone::rouse_camp(const MobEntity& m) {
  if (!camp_of(m)) return;
  // (Past the next think even for a rouse of 0 s: a death lands after the mobs have thought this tick.)
  groups_[m.spawn_index].roused_until = tick_ + 1 + std::max<std::uint32_t>(1, ticks(content_.social.camp_rouse_seconds));
}

void Zone::camp_cry(MobEntity& m, ZoneSink& sink) {
  if (!camp_of(m)) return;
  rouse_camp(m);
  if (tick_ < alarm_quiet_until_) return;  // another cry a moment ago is enough
  const BarkSet* b = barks_of(m);
  if (!b || b->alarm.empty()) return;
  say_near(m, b->alarm[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->alarm.size()) - 1))], sink);
  alarm_quiet_until_ = tick_ + ticks(content_.social.alarm_gap_seconds);
}

}  // namespace ef::game
