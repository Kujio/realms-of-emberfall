// Phase 39: wild camps. The zones' own peoples (brigands, skulks, mirefolk, the cult, the giant clans) keep camps
// round a fire (a spawn group marked "camp"). By day they wander about it as before; at night all but one turn in
// and sleep on their seats round the fire (social.json camp), noticing a player only close by, while the first
// keeps watch. A member who spots someone (or is set on) cries out, and the camp stays up a while.
// Phase 41: by day, now and then one member (never the watch) walks out from the fire on an errand, lingers a while
// and walks back. Phase 43: carrying something home. Phase 44: which is left by the fire a while, in piles.
// Phase 48: and put to use: a log on the fire, the deer skinned, a giant's rest on its rock.
// Phase 55: and at nightfall, what is food is cooked over the fire and eaten round it before they turn in.
// Phase 57: what supper leaves is kept by the fire; at dawn the watch warms it up, calls the others, and they breakfast.
#include <algorithm>
#include <cmath>

#include "game/zone.hpp"

namespace ef::game {

namespace {

float facing(float dx, float dz) { return std::atan2(-dx, -dz); }  // as zone_mobs.cpp's yaw_toward: forward is -Z at yaw 0

bool calm_state(AiState s) { return s == AiState::Idle || s == AiState::Wander; }

constexpr float kArrived = 0.5f;  // as the AI's own at_destination
constexpr float kCalledUp = 3.0f;  // Phase 57: seconds within which a camp called up at dawn is up
constexpr float kAtFire = 1.75f;  // where one stands to feed the fire (the campfire is solid, 0.9 m round)

}  // namespace

const Zone::SpawnGroup* Zone::camp_of(const MobEntity& m) const {
  if (m.camp_seat < 0 || m.owner != 0 || m.spawn_index >= groups_.size()) return nullptr;
  const SpawnGroup& g = groups_[m.spawn_index];
  return g.spawn.camp ? &g : nullptr;
}

// Phase 68: what goes over every creature of the zone is done twice a second, each camp (or member) in its own tick.
bool Zone::looks_about(std::size_t who) const { return (tick_ + who) % std::max<std::uint32_t>(1, ticks(0.5f)) == 0; }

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
  return dozing(m) ? m.def->aggro_radius * content_.social.camp_doze_aggro_mult : m.def->aggro_radius;
}

bool Zone::camp_evening(MobEntity& m) {
  const SpawnGroup* g = camp_of(m);
  if (!g) {  // not a camp's (or charmed away from it)
    stop_eating(m);
    m.supping = false;
    stand_up(m);
    return false;
  }
  if (m.eating && g->supper != Supper::Eating) stop_eating(m);  // Phase 55: supper is over (or called off)
  if (!calm_state(m.state)) {  // a fight gets it up; still turned in, it goes back to its seat after
    m.nod_until = 0;  // (Phase 58: and wide awake)
    m.supping = false;
    stand_up(m);
    m.camp_turn_tick = 0;
    return false;
  }
  // Night, the camp not roused, and not the one keeping watch: it turns in (Phase 55: once supper is over).
  const bool roused = tick_ < g->roused_until;
  // Phase 57: and it sleeps on at dawn until the watch calls it up (once breakfast is warm, if there is any).
  const bool lies_in = m.bedded && !night_ && m.id != g->cook && (g->wake_tick != 0 || (g->breakfast && g->supper != Supper::None && g->supper != Supper::Eating));
  const bool bed = m.camp_seat > 0 && !roused && ((night_ && g->supper == Supper::None) || lies_in);
  // Phase 58: the watch nodding off goes and sits at its seat (a cry or the hour turning has it up: tick_nod).
  const bool nodding = m.nod_until > tick_ && night_ && !roused && m.camp_seat == 0;
  if (bed != m.bedded) {
    // The hour turned: each turns in (or gets up) a little apart from the others. A roused camp is up at once.
    if (roused) {
      m.camp_turn_tick = tick_;
    } else if (m.camp_turn_tick == 0) {
      const float within = !bed && g->called ? kCalledUp - 1.0f : 19.0f;  // (called up, they are up one right after another)
      m.camp_turn_tick = tick_ + std::max<std::uint32_t>(1, ticks(1.0f + within * static_cast<float>(rng_.uniform())));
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
  // Phase 55: at supper every member but its cook sits at its seat (the watch once it has built the fire up), awake,
  // and eats once it is served.
  const bool at_supper = !m.bedded && g->supper != Supper::None && !roused && m.chore == CampChore::None && m.id != g->cook &&
                         m.errand == CampErrand::None && !(m.camp_seat == 0 && g->stoke_tick != 0);
  if (!m.bedded && !at_supper && !nodding) {
    if (!m.supping) return false;
    if (bed) return true;  // (sat at supper, it stays on its seat to turn in)
    m.supping = false;
    stand_up(m);
    if (m.state == AiState::Idle) m.next_wander_tick = tick_ + ticks(static_cast<float>(rng_.range(2, 10)));
    return false;
  }
  if (m.bedded) m.supping = false;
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
    if (at_supper) {
      m.supping = true;
      if (g->supper == Supper::Eating && !m.eating) start_eating(m, *g);
    }
  } else {
    stop_eating(m);  // (it is not where it ate: walked off, or pushed)
    stand_up(m);
    if (m.state != AiState::Wander) set_mob_state(m, AiState::Wander);
    m.dest = seat;  // (set_mob_state picked a wander point of its own)
  }
  return true;
}

void Zone::rouse_camp(const MobEntity& m) {
  const SpawnGroup* g = camp_of(m);
  if (!g) return;
  // Phase 41: out on an errand beyond the camp, its cry (or its fall) is not heard there.
  if (m.errand != CampErrand::None && horizontal_distance(m.pos, Vec3{g->spawn.x, 0.0f, g->spawn.z}) > content_.social.camp_errand_min_distance)
    return;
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

// ------------------------------------------------------------------ Phase 41: day errands

float Zone::errand_walk_seconds(const MobEntity& m, const Vec3& to) const {
  // At its wandering pace (0.4 of its run, as mob_think walks it), twice over for the way round anything in the
  // road, and half a minute more.
  // Its own pace however slow (content allows a run of 0.01 m/s); capped at a day, which keeps the tick count in
  // range (nightfall ends an errand long before).
  const float pace = std::max(1e-4f, m.def->run_speed * 0.4f);
  return std::min(86400.0f, 2.0f * horizontal_distance(m.pos, to) / pace + 30.0f);
}

std::string Zone::carry_visual(const MobEntity& m) const {
  if (!m.def->loads.empty()) {  // Phase 47: townsfolk
    if (m.carry < 0 && m.bought) return *m.bought;  // Phase 51: what it just bought at a hawker's tray
    return m.carry >= 0 && static_cast<std::size_t>(m.carry) < m.def->loads.size() ? m.def->loads[static_cast<std::size_t>(m.carry)] : std::string{};
  }
  const BarkSet* bs = m.carry >= 0 ? barks_of(m) : nullptr;
  if (!bs || static_cast<std::size_t>(m.carry) >= bs->finds.size()) return {};
  const CampFind& f = bs->finds[static_cast<std::size_t>(m.carry)];
  return m.eating ? f.meal.portion : f.carry;  // Phase 55: at supper, its portion of it
}

void Zone::send_carry(MobEntity& m, ZoneSink& sink) {
  m.carry_sent = m.carry;
  m.eating_sent = m.eating;  // Phase 55
  m.bought_sent = m.bought;  // Phase 51
  if (m.service.def && m.service.def->tray_lines > 0) vendor_state(m.service).tray_changed = false;  // Phase 49
  const proto::EntityEquipment msg{m.id, "", "", "", "", "", carry_visual(m), tray_wares(m), "", "", "", "", "", "", "", "", "", ""};
  proto::encode_packet_into(msg, send_buf_);
  for (auto& [oid, o] : players_)
    if (std::binary_search(o.known.begin(), o.known.end(), m.id)) sink.zone_send(o, proto::EntityEquipment::kChannel, send_buf_);
}

void Zone::end_errand(MobEntity& m) {
  if (m.errand == CampErrand::None) return;  // (every mob outside a camp comes through here: a townsperson keeps its load)
  m.carry = -1;  // Phase 43: whatever it carried is set down (by the fire) or dropped (called away)
  m.errand = CampErrand::None;
  m.errand_until = 0;
  m.home = m.errand_home;  // its own again (where it wanders about, and leashes to)
  if (m.spawn_index < groups_.size()) {
    SpawnGroup& g = groups_[m.spawn_index];
    if (g.errand_member == m.id) {
      g.errand_member = 0;
      const auto& c = content_.social;
      g.next_errand_tick = tick_ + std::max<std::uint32_t>(1, ticks(c.camp_errand_gap_min + static_cast<float>(rng_.uniform()) * (c.camp_errand_gap_max - c.camp_errand_gap_min)));
    }
  }
}

bool Zone::start_errand(MobEntity& m, SpawnGroup& g, ZoneSink& sink) {
  const auto& c = content_.social;
  const auto next_try = [&] {
    g.next_errand_tick = tick_ + std::max<std::uint32_t>(1, ticks(c.camp_errand_gap_min + static_cast<float>(rng_.uniform()) * (c.camp_errand_gap_max - c.camp_errand_gap_min)));
  };
  // The camp's last errand-goer died or was charmed away out there: the camp waits a while before sending another.
  if (g.errand_member != 0) {
    const MobEntity* o = find_mob(g.errand_member);
    if (o && o->alive() && o->errand != CampErrand::None) return false;
    g.errand_member = 0;
    next_try();
    return false;
  }
  if (g.next_errand_tick == 0) {  // just loaded: the first errands are spread out, not all at once
    next_try();
    return false;
  }
  if (tick_ < g.next_errand_tick) return false;
  if (g.supper != Supper::None) return false;  // Phase 57: not before breakfast
  // Who goes: one up and about by day (never the watch), with someone left by the fire, the camp not roused.
  if (m.chore != CampChore::None) return false;  // Phase 48: busy by the fire
  if (night_ || m.camp_seat <= 0 || m.bedded || m.sitting || m.state != AiState::Idle || tick_ < g.roused_until || g.alive < 2) return false;
  if (m.stunned_until > tick_ || (control_bits(m.buffs) & kControlMez) != 0) return false;  // (and says nothing)
  // Someone else of the camp is about the fire, calm (not off after someone, nor charmed away); and members take
  // turns: the one who went last waits while another (not the watch, not charmed) could go instead.
  const Vec3 fire{g.spawn.x, 0.0f, g.spawn.z};
  const float near_fire = c.camp_errand_min_distance;  // (nearer than any errand takes one)
  if (!looks_about(m.id)) return false;  // Phase 68
  bool kept = false;
  bool another_could_go = false;
  for (const auto& [oid, o] : mobs_) {
    if (oid == m.id || o.spawn_index != m.spawn_index || !o.alive() || o.owner != 0) continue;
    if (o.camp_seat > 0) another_could_go = true;
    if (calm_state(o.state) && o.errand == CampErrand::None && horizontal_distance(o.pos, fire) <= near_fire) kept = true;
  }
  if (!kept || (m.id == g.last_errand_member && another_could_go)) return false;
  // Where: out on open ground, a straight walk from where it stands and back to its home (never round a wall).
  // (Not measured from the fire itself: the campfire is solid.)
  const Bounds b = bounds();
  for (int attempt = 0; attempt < 8; ++attempt) {
    const float ang = static_cast<float>(rng_.uniform()) * 2.0f * kPi;
    const float d = c.camp_errand_min_distance + static_cast<float>(rng_.uniform()) * (c.camp_errand_max_distance - c.camp_errand_min_distance);
    const Vec3 aim{g.spawn.x + std::cos(ang) * d, 0.0f, g.spawn.z + std::sin(ang) * d};
    if (aim.x < b.min_x || aim.x > b.max_x || aim.z < b.min_z || aim.z > b.max_z) continue;
    // Where it would stand there (clear of anything solid): every check is of that point.
    const Vec3 at = settle(aim, kMobBodyRadius);
    const float out = horizontal_distance(at, fire);
    if (out < c.camp_errand_min_distance || out > c.camp_errand_max_distance) continue;
    if (at.x < b.min_x || at.x > b.max_x || at.z < b.min_z || at.z > b.max_z) continue;
    if (!nav_.walkable(at.x, at.z) || !nav_.line_walkable(m.pos, at) || !nav_.line_walkable(m.home, at) || !collision_.segment_clear(m.pos, at) ||
        !collision_.segment_clear(m.home, at))
      continue;
    m.errand = CampErrand::Out;
    m.errand_point = at;
    m.errand_home = m.home;
    m.errand_until = tick_ + std::max<std::uint32_t>(1, ticks(errand_walk_seconds(m, m.errand_point)));
    g.errand_member = m.id;
    g.last_errand_member = m.id;
    if (const BarkSet* bs = barks_of(m); bs && !bs->errand.empty())
      say_near(m, bs->errand[static_cast<std::size_t>(rng_.range(0, static_cast<int>(bs->errand.size()) - 1))], sink);
    return true;
  }
  next_try();  // nowhere open this time
  return false;
}

bool Zone::camp_errand(MobEntity& m, ZoneSink& sink) {
  const SpawnGroup* cg = camp_of(m);
  if (!cg) {  // charmed away from its camp
    end_errand(m);
    return false;
  }
  if (m.errand == CampErrand::None && !start_errand(m, groups_[m.spawn_index], sink)) return false;
  if (!calm_state(m.state)) {  // a fight ends the errand; once it is over, it walks home (timed from there)
    m.errand = CampErrand::Back;
    m.errand_until = 0;
    m.carry = -1;  // Phase 43: it drops what it carried to fight
    return false;  // (its leash stays anchored where the fight began, night or day)
  }
  if (night_) {  // nightfall calls it home: it turns in from wherever it is (camp_evening walks it to its seat)
    end_errand(m);
    return false;
  }
  if (tick_ < cg->roused_until && m.errand != CampErrand::Back) {  // the camp cried out: back to it
    m.errand = CampErrand::Back;
    m.errand_until = tick_ + std::max<std::uint32_t>(1, ticks(errand_walk_seconds(m, m.errand_home)));
  }
  m.home = m.pos;  // a fight out here is measured from where it began (as a patrol's)
  const auto walk_to = [&](const Vec3& to) {
    if (m.state != AiState::Wander) set_mob_state(m, AiState::Wander);
    m.dest = to;  // (set_mob_state picked a wander point of its own)
  };
  const auto stand = [&] {
    if (m.state != AiState::Idle) set_mob_state(m, AiState::Idle);
  };
  // A walk given up (out or back, past its time): the errand ends, and it heads straight home (its own wandering
  // may never take it there: a member that does not wander).
  const auto give_up = [&] {
    end_errand(m);
    walk_to(m.home);
  };
  switch (m.errand) {
    case CampErrand::Out:
      if (tick_ >= m.errand_until && horizontal_distance(m.pos, m.errand_point) >= kArrived) {
        give_up();  // it never got there (held up, or no way through)
        return false;
      }
      if (horizontal_distance(m.pos, m.errand_point) < kArrived) {
        const auto& c = content_.social;
        m.errand = CampErrand::Linger;
        m.errand_until = tick_ + ticks(c.camp_errand_linger_min + static_cast<float>(rng_.uniform()) * (c.camp_errand_linger_max - c.camp_errand_linger_min));
        stand();
      } else {
        walk_to(m.errand_point);
      }
      break;
    case CampErrand::Linger:
      if (tick_ >= m.errand_until) {
        // Phase 43: it picks up what it came for (when its camp's set has anything to find) and carries it home.
        if (const BarkSet* bs = barks_of(m); bs && !bs->finds.empty())
          m.carry = rng_.range(0, static_cast<int>(bs->finds.size()) - 1);
        m.errand = CampErrand::Back;
        m.errand_until = tick_ + std::max<std::uint32_t>(1, ticks(errand_walk_seconds(m, m.errand_home)));
        walk_to(m.errand_home);
      } else {
        stand();
      }
      break;
    case CampErrand::Back:
      if (m.errand_until == 0) m.errand_until = tick_ + std::max<std::uint32_t>(1, ticks(errand_walk_seconds(m, m.errand_home)));
      if (horizontal_distance(m.pos, m.errand_home) < kArrived) {
        // Phase 43: home with what it found: it says so as it sets it down.
        if (const BarkSet* bs = barks_of(m); bs && m.carry >= 0 && static_cast<std::size_t>(m.carry) < bs->finds.size()) {
          const auto& home = bs->finds[static_cast<std::size_t>(m.carry)].home;
          if (!home.empty()) say_near(m, home[static_cast<std::size_t>(rng_.range(0, static_cast<int>(home.size()) - 1))], sink);
          leave_by_fire(groups_[m.spawn_index], m);  // Phase 44
        }
        end_errand(m);
        stand();
        return false;
      }
      if (tick_ >= m.errand_until) {
        give_up();
        return false;
      }
      walk_to(m.errand_home);
      break;
    case CampErrand::None:
      return false;
  }
  return true;
}

// ------------------------------------------------------------------ Phase 44: left by the fire

void Zone::leave_by_fire(SpawnGroup& g, const MobEntity& m) {
  const BarkSet* bs = barks_of(m);
  if (!bs || m.carry < 0 || static_cast<std::size_t>(m.carry) >= bs->finds.size()) return;
  const std::string& left = bs->finds[static_cast<std::size_t>(m.carry)].left;
  if (left.empty()) return;  // nothing of it stays
  const auto& c = content_.social;
  if (c.camp_stock_piles <= 0) return;
  if (g.stock.size() != static_cast<std::size_t>(c.camp_stock_piles)) g.stock.resize(static_cast<std::size_t>(c.camp_stock_piles));
  prune_stock(g);  // what has gone (since the last once-a-second sweep) neither fills a pile nor holds a place
  const std::uint32_t until = tick_ + std::max<std::uint32_t>(1, ticks(c.camp_stock_min + static_cast<float>(rng_.uniform()) * (c.camp_stock_max - c.camp_stock_min)));
  // Its own kind's pile; else an empty place; else the place of the pile that would be gone soonest.
  using Pile = SpawnGroup::StockPile;
  auto pile = std::find_if(g.stock.begin(), g.stock.end(), [&](const Pile& s) { return s.left && *s.left == left; });
  if (pile == g.stock.end()) pile = std::find_if(g.stock.begin(), g.stock.end(), [](const Pile& s) { return !s.left; });
  if (pile == g.stock.end()) {
    const auto last = [](const Pile& s) { return s.until.empty() ? 0u : *std::max_element(s.until.begin(), s.until.end()); };
    pile = std::min_element(g.stock.begin(), g.stock.end(), [&](const Pile& a, const Pile& b) { return last(a) < last(b); });
    pile->until.clear();
  }
  pile->left = &left;
  // The oldest makes room (`until` is in the order they were left: finds are only ever added at the end, and
  // tick_camp_stock's erase_if keeps the order of the rest).
  if (pile->until.size() >= static_cast<std::size_t>(c.camp_stock_pile_max)) pile->until.erase(pile->until.begin());
  pile->until.push_back(until);
  g.stock_dirty = true;
}

void Zone::leave_find(EntityId member, int find) {
  MobEntity* m = find_mob(member);
  if (!m || !camp_of(*m)) return;
  const int carried = m->carry;
  m->carry = find;
  leave_by_fire(groups_[m->spawn_index], *m);
  m->carry = carried;
}

proto::CampStock Zone::camp_stock_msg(std::size_t group) const {
  proto::CampStock msg;
  msg.camp = static_cast<std::uint16_t>(group);
  const SpawnGroup& g = groups_[group];
  msg.fire_x = g.spawn.x;
  msg.fire_z = g.spawn.z;
  msg.fire_high = tick_ < g.fire_high_until;
  for (const auto& l : g.laid)  // Phase 48: a townsperson's loads along its round
    msg.piles.push_back({g.def->loads[static_cast<std::size_t>(l.load)], l.pos.x, l.pos.z, l.yaw, 1});
  if (g.cooking) msg.piles.push_back({*g.cooking, g.spawn.x, g.spawn.z, 0.0f, 1});  // Phase 55: over the fire
  if (g.kept) {  // Phase 57: what supper left (never while something cooks: a camp has one place for the two of them)
    const Vec3 at = pile_point(g, kKeptPlace);
    msg.piles.push_back({g.kept->meal.breakfast.kept, at.x, at.z, std::atan2(g.spawn.x - at.x, g.spawn.z - at.z), 1});
  }
  const std::size_t places = g.stock.size();
  for (std::size_t k = 0; k < places; ++k) {
    const SpawnGroup::StockPile& s = g.stock[k];
    if (!s.left || s.until.empty()) continue;
    const Vec3 at = pile_point(g, k);
    proto::CampPile p;
    p.visual = *s.left;
    p.x = at.x;
    p.z = at.z;
    p.yaw = std::atan2(g.spawn.x - p.x, g.spawn.z - p.z);  // its +Z toward the fire
    p.count = static_cast<std::uint8_t>(std::min<std::size_t>(s.until.size(), 255));
    msg.piles.push_back(std::move(p));
  }
  return msg;
}

Vec3 Zone::pile_point(const SpawnGroup& g, std::size_t place) const {
  if (place == kKeptPlace) {  // Phase 57: between the watch's seat and the last one, a little behind them
    const float half = kPi / static_cast<float>(std::max(1, g.spawn.count));
    const float out = content_.social.camp_seat_radius + 0.4f;
    return {g.spawn.x + std::cos(half) * out, 0.0f, g.spawn.z - std::sin(half) * out};
  }
  // Its place on the ring: evenly round the fire, the first a half step on from due east (+x, seat 0's way).
  const float a = 2.0f * kPi * (static_cast<float>(place) + 0.5f) / static_cast<float>(std::max<std::size_t>(1, g.stock.size()));
  const float radius = content_.social.camp_stock_radius;
  return {g.spawn.x + std::cos(a) * radius, 0.0f, g.spawn.z + std::sin(a) * radius};
}

void Zone::prune_stock(SpawnGroup& g) {
  if (g.fire_high_until != 0 && tick_ >= g.fire_high_until) {  // Phase 48: the fire has burned down again
    g.fire_high_until = 0;
    g.stock_dirty = true;
  }
  if (std::erase_if(g.laid, [&](const auto& l) { return l.until <= tick_; }) > 0) g.stock_dirty = true;  // taken in by someone
  for (auto& s : g.stock) {
    if (!s.left) continue;
    const auto before = s.until.size();
    std::erase_if(s.until, [&](std::uint32_t t) { return t <= tick_; });  // (keeps the rest in the order left)
    if (s.until.size() != before) g.stock_dirty = true;
    if (s.until.empty()) s.left = nullptr;
  }
}

void Zone::tick_camp_stock(ZoneSink& sink) {
  if (tick_ % 20 != 0) return;  // once a second is soon enough
  for (std::size_t gi = 0; gi < groups_.size(); ++gi) {
    SpawnGroup& g = groups_[gi];
    prune_stock(g);
    if (!g.stock_dirty) continue;
    g.stock_dirty = false;
    proto::encode_packet_into(camp_stock_msg(gi), send_buf_);
    // (One about to cross a zone line is told too: its transfer may yet be called off, PR #40 review, and the
    // client's next zone starts bare anyway.)
    for (auto& [pid, p] : players_)
      if (p.stock_known) sink.zone_send(p, proto::CampStock::kChannel, send_buf_);
  }
  // Newcomers (and a reconnect): every camp with anything by its fire (Phase 48: or a fire burning high, and every
  // townsperson's round with a load lying on it).
  for (auto& [pid, p] : players_) {
    if (p.stock_known) continue;
    p.stock_known = true;
    for (std::size_t gi = 0; gi < groups_.size(); ++gi) {
      const SpawnGroup& g = groups_[gi];
      if (g.laid.empty() && g.fire_high_until == 0 && !g.cooking && !g.kept &&
          std::none_of(g.stock.begin(), g.stock.end(), [](const SpawnGroup::StockPile& s) { return s.left != nullptr; }))
        continue;
      proto::encode_packet_into(camp_stock_msg(gi), send_buf_);
      sink.zone_send(p, proto::CampStock::kChannel, send_buf_);
    }
  }
}

// ------------------------------------------------------------------ Phase 48: put to use

void Zone::take_from_pile(SpawnGroup& g, std::size_t place) {
  if (place == kKeptPlace) {  // Phase 57
    if (g.kept) g.stock_dirty = true;
    g.kept = nullptr;
    return;
  }
  if (place >= g.stock.size() || g.stock[place].until.empty()) return;
  auto& s = g.stock[place];
  s.until.erase(s.until.begin());  // the oldest
  if (s.until.empty()) s.left = nullptr;
  g.stock_dirty = true;
}

void Zone::hurry_chore(EntityId member) {
  if (const MobEntity* m = find_mob(member); m && camp_of(*m)) groups_[m->spawn_index].next_chore_tick = tick_ + 1;
}

void Zone::end_chore(MobEntity& m) {
  if (m.chore == CampChore::None) return;
  if (m.chore == CampChore::ToFire || m.chore == CampChore::AtFire) m.carry = -1;  // on the fire, or dropped
  m.chore = CampChore::None;
  m.chore_find = -1;
  m.chore_until = 0;
  if (m.working) {
    m.working = false;
    m.changed_tick = tick_;
  }
  if (!m.bedded) stand_up(m);
  if (m.spawn_index >= groups_.size()) return;
  SpawnGroup& g = groups_[m.spawn_index];
  if (m.chore_meal) {  // Phase 55: the cook called away before it was cooked: no supper tonight (or breakfast: Phase 57)
    m.chore_meal = false;
    if (g.supper == Supper::Cooking && g.cook == m.id) give_up_meal(g);
  }
  if (g.chore_member != m.id) return;
  g.chore_member = 0;
  const auto& c = content_.social;
  g.next_chore_tick = tick_ + std::max<std::uint32_t>(1, ticks(c.camp_use_gap_min + static_cast<float>(rng_.uniform()) * (c.camp_use_gap_max - c.camp_use_gap_min)));
}

bool Zone::start_stoking(MobEntity& m, SpawnGroup& g) {
  if (g.stoke_tick == 0 || tick_ < g.stoke_tick || !night_ || m.camp_seat != 0) return false;
  if (m.errand != CampErrand::None || m.bedded || m.state != AiState::Idle || tick_ < g.roused_until) return false;
  if (g.chore_member != 0 && g.chore_member != m.id) {  // (whoever else was at something has been called to bed)
    const MobEntity* o = find_mob(g.chore_member);
    if (o && o->alive() && o->chore != CampChore::None) return false;
  }
  // From where it stands to the nearest side of the fire.
  const float dx = m.pos.x - g.spawn.x;
  const float dz = m.pos.z - g.spawn.z;
  const float d = std::sqrt(dx * dx + dz * dz);
  const Vec3 at = d > 0.01f ? Vec3{g.spawn.x + dx / d * kAtFire, 0.0f, g.spawn.z + dz / d * kAtFire} : Vec3{g.spawn.x + kAtFire, 0.0f, g.spawn.z};
  g.stoke_tick = 0;
  stand_up(m);
  m.chore = CampChore::ToFire;
  m.chore_find = -1;  // (nothing from the piles: there is always wood enough for the night's first fire)
  m.chore_at = at;
  m.chore_until = tick_ + std::max<std::uint32_t>(1, ticks(errand_walk_seconds(m, at)));
  g.chore_member = m.id;
  return true;
}

// ------------------------------------------------------------------ Phase 55: supper

void Zone::end_supper(SpawnGroup& g) {
  if (g.supper == Supper::None) return;
  if (g.cooking || (g.breakfast && g.kept)) g.stock_dirty = true;
  if (g.breakfast) g.kept = nullptr;  // Phase 57: called off, nobody eats it later
  g.breakfast = false;
  g.supper = Supper::None;
  g.cook = 0;
  g.server = 0;
  g.cooking = nullptr;
  g.meal = nullptr;
  g.supper_until = 0;
  g.supper_say_tick = 0;
}

// ------------------------------------------------------------------ Phase 57: breakfast

bool Zone::pile_holds(const SpawnGroup& g, std::size_t place, const std::string& left) {
  if (place == kKeptPlace) return g.kept && g.kept->left == left;
  return place < g.stock.size() && g.stock[place].left && *g.stock[place].left == left;
}

int Zone::breakfast_find(const BarkSet& set, const SpawnGroup& g) {
  if (!g.kept) return -1;
  int like = -1;  // (the first that looks like it, for a member whose set is not its cook's)
  for (std::size_t f = 0; f < set.finds.size(); ++f) {
    const CampFind& find = set.finds[f];
    if (&find == g.kept) return static_cast<int>(f);
    if (like < 0 && find.has_meal() && find.meal.has_breakfast() && find.left == g.kept->left) like = static_cast<int>(f);
  }
  return like;
}

void Zone::keep_leftovers(SpawnGroup& g) {
  if (!g.meal || !g.meal->meal.has_breakfast()) return;  // (the very meal its cook made, whichever set that came from)
  g.kept = g.meal;
  g.stock_dirty = true;
}

bool Zone::can_breakfast(std::size_t group) const {
  for (const auto& [id, o] : mobs_) {
    if (o.spawn_index != group || !o.alive() || !camp_of(o)) continue;  // (one charmed away from it makes it nothing)
    const BarkSet* bs = barks_of(o);
    if (bs && breakfast_find(*bs, groups_[group]) >= 0) return true;
  }
  return false;
}

void Zone::give_up_meal(SpawnGroup& g) {
  const bool morning = g.breakfast;
  end_supper(g);
  if (morning) g.wake_tick = tick_ + std::max<std::uint32_t>(1, ticks(static_cast<float>(rng_.uniform()) * kCalledUp));
}

void Zone::tick_nod(std::size_t group, ZoneSink& sink) {
  SpawnGroup& g = groups_[group];
  if (!g.spawn.camp) return;
  const auto& c = content_.social;
  const auto gap = [&] { return ticks(c.camp_nod_gap_min + static_cast<float>(rng_.uniform()) * (c.camp_nod_gap_max - c.camp_nod_gap_min)); };
  if (g.nodder != 0) {
    MobEntity* w = find_mob(g.nodder);
    const bool woken = !w || !w->alive() || !camp_of(*w) || w->nod_until == 0;  // (struck, charmed, or up for a fight or a cry)
    if (!woken && night_ && tick_ < w->nod_until && tick_ >= g.roused_until) {
      if (!w->sitting && tick_ < g.nod_seat_by) w->nod_until = tick_ + g.nod_ticks + 1;  // (its nod begins on its seat)
      return;
    }
    g.nodder = 0;
    g.nod_tick = night_ ? tick_ + gap() : 0;
    if (!w || !w->alive()) return;
    const bool startled = !woken && night_ && tick_ >= w->nod_until && tick_ >= g.roused_until;  // (up with the dawn or a cry, it is just up)
    w->nod_until = 0;
    if (w->camp_seat == 0 && camp_of(*w) && calm_state(w->state)) {
      stand_up(*w);
      if (w->state == AiState::Idle) w->next_wander_tick = tick_ + ticks(static_cast<float>(rng_.range(2, 6)));
    }
    if (const BarkSet* bs = barks_of(*w); startled && bs && !bs->startle.empty())
      say_near(*w, bs->startle[static_cast<std::size_t>(rng_.range(0, static_cast<int>(bs->startle.size()) - 1))], sink);
    return;
  }
  if (!night_ || night_part_ < c.camp_nod_from) {  // (not yet so late)
    g.nod_tick = 0;
    return;
  }
  if (g.nod_tick == 0) g.nod_tick = tick_ + gap();
  if (tick_ < g.nod_tick) return;
  MobEntity* w = nullptr;
  for (auto& [id, o] : mobs_)
    if (o.spawn_index == group && o.alive() && o.camp_seat == 0 && camp_of(o)) w = &o;
  // Only one at peace with the camp asleep about it: no supper, chore or errand, the fire built up, nobody stirred.
  const bool able = w && w->state == AiState::Idle && w->chore == CampChore::None && w->errand == CampErrand::None && !w->bedded &&
                    g.supper == Supper::None && g.stoke_tick == 0 && tick_ >= g.roused_until && w->stunned_until <= tick_ &&
                    (control_bits(w->buffs) & kControlMez) == 0;
  if (!able) {
    g.nod_tick = tick_ + ticks(5.0f);  // (it looks again in a moment)
    return;
  }
  const float nod = c.camp_nod_min + static_cast<float>(rng_.uniform()) * (c.camp_nod_max - c.camp_nod_min);
  g.nod_ticks = std::max<std::uint32_t>(1, ticks(nod));
  g.nod_seat_by = tick_ + ticks(errand_walk_seconds(*w, camp_seat_point(g, 0)));  // (kept from its seat that long, it nods where it is)
  w->nod_until = tick_ + g.nod_ticks + 1;
  g.nodder = w->id;
}

void Zone::call_up(std::size_t group, ZoneSink& sink) {
  SpawnGroup& g = groups_[group];
  if (g.wake_tick == 0) return;
  if (tick_ < g.wake_tick && !looks_about(group)) return;  // Phase 68
  MobEntity* watch = nullptr;
  for (auto& [id, o] : mobs_)
    if (o.spawn_index == group && o.alive() && o.camp_seat == 0 && camp_of(o)) watch = &o;
  const BarkSet* bs = watch ? barks_of(*watch) : nullptr;
  const bool able = watch && bs && !bs->wake.empty() && calm_state(watch->state) && tick_ >= g.roused_until && watch->stunned_until <= tick_ &&
                    (control_bits(watch->buffs) & kControlMez) == 0;
  if (!able) {  // nobody to call them (or they are up already): each gets up in its own time
    g.wake_tick = 0;
    return;
  }
  if (tick_ < g.wake_tick) return;
  g.wake_tick = 0;
  g.called = true;
  for (const auto& [id, o] : mobs_)
    if (o.spawn_index == group && o.alive() && o.bedded) {  // (a camp of one has nobody to call)
      say_near(*watch, bs->wake[static_cast<std::size_t>(rng_.range(0, static_cast<int>(bs->wake.size()) - 1))], sink);
      return;
    }
}

bool Zone::camp_has_food(const SpawnGroup& g) const {
  if (!g.spawn.camp || !g.def) return false;
  const auto& sets = content_.social.barks;
  const int i = g.def->bark_set;  // (its rare speaks from its own set: start_cooking looks again, by the cook's)
  if (i < 0 || static_cast<std::size_t>(i) >= sets.size()) return false;
  for (const auto& s : g.stock)
    if (s.left && !s.until.empty())
      for (const CampFind& f : sets[static_cast<std::size_t>(i)].finds)
        if (f.has_meal() && f.left == *s.left) return true;
  return false;
}

void Zone::start_eating(MobEntity& m, const SpawnGroup& g) {
  const BarkSet* bs = barks_of(m);
  if (!bs || !g.meal) return;
  // Its own share of what was cooked (a rare member may speak from another set: then of whatever meal its own set has).
  int pick = -1;
  int best = -1;
  for (std::size_t f = 0; f < bs->finds.size(); ++f) {
    const CampFind& find = bs->finds[f];
    if (!find.has_meal()) continue;
    const bool like = find.left == g.meal->left;  // (and at breakfast better one with something to say over it)
    const int fits = &find == g.meal ? 3 : like && (!g.breakfast || find.meal.has_breakfast()) ? 2 : like ? 1 : 0;
    if (fits > best) {
      best = fits;
      pick = static_cast<int>(f);
    }
  }
  if (pick < 0) return;  // (nothing it eats: it sits with the others)
  m.carry = pick;
  m.eating = true;
  m.working = true;
  m.changed_tick = tick_;
}

void Zone::stop_eating(MobEntity& m) {
  if (!m.eating) return;
  m.eating = false;
  m.carry = -1;
  if (m.chore == CampChore::None) m.working = false;
  m.changed_tick = tick_;
}

bool Zone::start_cooking(MobEntity& m, SpawnGroup& g) {
  if (g.supper != Supper::Due || g.cook != m.id || g.stoke_tick != 0 || night_ == g.breakfast) return false;
  if (m.errand != CampErrand::None || m.bedded || m.state != AiState::Idle || tick_ < g.roused_until) return false;
  if (g.chore_member != 0 && g.chore_member != m.id) {
    const MobEntity* o = find_mob(g.chore_member);
    if (o && o->alive() && o->chore != CampChore::None) return false;  // (the fire is still being built up)
  }
  const BarkSet* bs = barks_of(m);
  if (!bs) return false;
  // Which pile: any with something its people make a meal of.
  std::array<std::pair<std::size_t, int>, 8> choices{};
  int n = 0;
  if (g.breakfast) {  // Phase 57: what was kept of last night's supper
    if (const int f = breakfast_find(*bs, g); f >= 0) choices[static_cast<std::size_t>(n++)] = {kKeptPlace, f};
  }
  for (std::size_t k = 0; !g.breakfast && k < g.stock.size(); ++k) {
    const auto& s = g.stock[k];
    if (!s.left || s.until.empty()) continue;
    for (std::size_t f = 0; f < bs->finds.size(); ++f)
      if (bs->finds[f].has_meal() && bs->finds[f].left == *s.left) {
        if (n < static_cast<int>(choices.size())) choices[static_cast<std::size_t>(n++)] = {k, static_cast<int>(f)};
        break;
      }
  }
  if (n == 0) {  // nothing to eat after all (gone stale since dusk, or nothing its people cook)
    give_up_meal(g);
    return false;
  }
  const auto [place, find] = choices[static_cast<std::size_t>(rng_.range(0, n - 1))];
  Vec3 at = pile_point(g, place);
  const float dx = g.spawn.x - at.x;
  const float dz = g.spawn.z - at.z;
  const float d = std::max(0.001f, std::sqrt(dx * dx + dz * dz));
  constexpr float kStands = 0.95f;  // between it and the fire (as start_chore)
  const Vec3 pile = at;
  at.x += dx / d * kStands;
  at.z += dz / d * kStands;
  // Phase 57: what was kept lies nearer the fire than the piles do, where the (coarse) nav grid may call that side of it
  // blocked: then from wherever beside it there is room.
  for (int turn = 1; place == kKeptPlace && turn < 8 && !nav_.walkable(at.x, at.z); ++turn) {
    const float a = std::atan2(dz, dx) + static_cast<float>(turn % 2 == 1 ? (turn + 1) / 2 : -turn / 2) * kPi / 4.0f;
    at = {pile.x + std::cos(a) * kStands, 0.0f, pile.z + std::sin(a) * kStands};
  }
  if (!nav_.walkable(at.x, at.z)) {
    give_up_meal(g);  // (something stands there: no supper tonight rather than a cook stuck trying)
    return false;
  }
  stand_up(m);
  m.supping = false;
  m.chore = CampChore::ToPile;
  m.chore_meal = true;
  m.chore_find = find;
  m.chore_place = place;
  m.chore_count = 0;  // (only one on a sitting rock counts them)
  m.chore_at = at;
  m.chore_until = tick_ + std::max<std::uint32_t>(1, ticks(errand_walk_seconds(m, at)));
  g.chore_member = m.id;
  g.supper = Supper::Cooking;
  return true;
}

void Zone::tick_suppers(ZoneSink& sink) {
  for (std::size_t gi = 0; gi < groups_.size(); ++gi) {
    SpawnGroup& g = groups_[gi];
    tick_nod(gi, sink);  // Phase 58
    if (g.supper == Supper::None) {
      call_up(gi, sink);
      continue;
    }
    // The meal's time stands still until the cook that served it sits down to it, however long it is on the way (slow, or
    // held up); struck down or off to a fight, it is not waited for.
    if (g.supper == Supper::Eating && g.server != 0) {
      const MobEntity* c = find_mob(g.server);
      if (c && c->alive() && !c->eating && c->spawn_index == gi && calm_state(c->state) && camp_of(*c)) {
        ++g.supper_until;
      } else {
        g.server = 0;
      }
    }
    // Called off: day (or, at breakfast, night), a cry from the camp, nobody started cooking in time, or supper is over.
    const bool off = night_ == g.breakfast || tick_ < g.roused_until;
    if (off || (g.supper != Supper::Cooking && tick_ >= g.supper_until)) {
      if (!off && g.supper == Supper::Eating && !g.breakfast) keep_leftovers(g);  // Phase 57
      if (!off && g.supper == Supper::Due) {
        give_up_meal(g);
      } else {
        end_supper(g);
      }
      continue;
    }
    if (g.supper == Supper::Cooking) {  // its cook struck down (or charmed away) at it
      const MobEntity* c = find_mob(g.cook);
      if (!c || !c->alive() || !c->chore_meal || c->spawn_index != gi) give_up_meal(g);
      continue;
    }
    if (g.supper == Supper::Due) {
      if (g.stoke_tick != 0) continue;  // the fire is built up first
      const MobEntity* c = g.cook ? find_mob(g.cook) : nullptr;
      if (c && c->alive() && c->spawn_index == gi && calm_state(c->state) && camp_of(*c)) continue;
      // The cook: whoever is calm and awake, not the watch if another can (the watch keeps an eye out meanwhile).
      g.cook = 0;
      if (tick_ < g.cook_look) continue;  // Phase 68: nobody could a moment ago
      int best = 1 << 30;
      for (const auto& [id, o] : mobs_) {
        if (o.spawn_index != gi || !o.alive() || o.camp_seat < 0 || !camp_of(o) || !calm_state(o.state)) continue;
        if (o.chore != CampChore::None || o.errand != CampErrand::None) continue;
        // Phase 57: at dawn it is the watch that is up (without one, whoever is first gets up to see to it).
        const BarkSet* bs = barks_of(o);
        if (g.breakfast ? !bs || breakfast_find(*bs, g) < 0 : o.bedded) continue;
        const int rank = o.camp_seat == 0 && !g.breakfast ? 1 << 20 : o.camp_seat;
        if (rank < best) {
          best = rank;
          g.cook = id;
        }
      }
      if (g.cook == 0) g.cook_look = tick_ + ticks(0.5f);
      if (g.breakfast && g.cook == 0 && !can_breakfast(gi)) give_up_meal(g);  // (a rare cooked it, and has gone: no use waiting)
      continue;
    }
    // Eating: now and then one of them says something over it.
    if (tick_ < g.supper_say_tick) continue;
    g.supper_say_tick = tick_ + ticks(static_cast<float>(rng_.range(8, 14)));
    MobEntity* speaker = nullptr;
    int seen = 0;
    for (auto& [id, o] : mobs_)
      if (o.spawn_index == gi && o.alive() && o.eating && rng_.range(0, seen++) == 0) speaker = &o;  // (one of them at random)
    if (!speaker) continue;
    const BarkSet* bs = barks_of(*speaker);
    if (!bs || static_cast<std::size_t>(speaker->carry) >= bs->finds.size()) continue;
    const CampMeal& meal = bs->finds[static_cast<std::size_t>(speaker->carry)].meal;
    const auto& lines = g.breakfast ? meal.breakfast.say : meal.say;
    if (!lines.empty()) say_near(*speaker, lines[static_cast<std::size_t>(rng_.range(0, static_cast<int>(lines.size()) - 1))], sink);
  }
}

bool Zone::start_chore(MobEntity& m, SpawnGroup& g) {
  const auto& c = content_.social;
  const auto next_try = [&](float lo, float hi) {
    g.next_chore_tick = tick_ + std::max<std::uint32_t>(1, ticks(lo + static_cast<float>(rng_.uniform()) * (hi - lo)));
  };
  if (g.chore_member != 0) {
    const MobEntity* o = find_mob(g.chore_member);
    if (o && o->alive() && o->chore != CampChore::None) return false;
    g.chore_member = 0;  // it was struck down at it
    next_try(c.camp_use_gap_min, c.camp_use_gap_max);
    return false;
  }
  if (g.next_chore_tick == 0) {
    next_try(c.camp_use_gap_min, c.camp_use_gap_max);
    return false;
  }
  if (tick_ < g.next_chore_tick || m.errand != CampErrand::None || m.bedded || m.sitting || m.state != AiState::Idle || tick_ < g.roused_until) return false;
  if (g.supper != Supper::None) return false;  // Phase 55: nothing else at supper
  const BarkSet* bs = barks_of(m);
  if (!bs || !rng_.chance(0.1)) return false;  // (whoever is about, not always the first asked)
  // Which pile: any its people have a use for (no more wood on a fire that burns high already).
  struct Choice {
    std::size_t place;
    int find;
  };
  std::array<Choice, 8> choices{};  // (at most 8 places: content validation)
  int n = 0;
  for (std::size_t k = 0; k < g.stock.size(); ++k) {
    const auto& s = g.stock[k];
    if (!s.left || s.until.empty()) continue;
    for (std::size_t f = 0; f < bs->finds.size(); ++f) {
      const CampFind& find = bs->finds[f];
      if (find.left != *s.left || find.use == CampUse::None || (find.use == CampUse::Feed && g.fire_high_until != 0)) continue;
      if (find.has_meal() && s.until.size() <= 1) break;  // Phase 55: the last of the food is kept for supper
      if (n < static_cast<int>(choices.size())) choices[static_cast<std::size_t>(n++)] = {k, static_cast<int>(f)};
      break;
    }
  }
  if (n == 0) {
    next_try(1.0f, 3.0f);  // nothing to do yet: it looks again in a moment
    return false;
  }
  const Choice pick = choices[static_cast<std::size_t>(rng_.range(0, n - 1))];
  const auto& pile = g.stock[pick.place];
  Vec3 at = pile_point(g, pick.place);
  const float dx = g.spawn.x - at.x;
  const float dz = g.spawn.z - at.z;
  const float d = std::max(0.001f, std::sqrt(dx * dx + dz * dz));
  if (bs->finds[static_cast<std::size_t>(pick.find)].use == CampUse::Sit) {
    // On one of them: the copies stand side by side across the way to the fire (client camp_stock.gd).
    const ItemVisualDef* v = content_.find_item_visual(*pile.left);
    const float gap = kStockSpacing * (v ? v->scale : 1.0f);
    const int copies = static_cast<int>(pile.until.size());
    const float off = (static_cast<float>(rng_.range(0, copies - 1)) - static_cast<float>(copies - 1) / 2.0f) * gap;
    at.x += dz / d * off;  // (the pile's X: its yaw's Basis * RIGHT)
    at.z -= dx / d * off;
  } else {
    constexpr float kStands = 0.95f;  // between it and the fire
    at.x += dx / d * kStands;
    at.z += dz / d * kStands;
  }
  if (!nav_.walkable(at.x, at.z)) {  // (something stands there after all)
    next_try(1.0f, 3.0f);
    return false;
  }
  m.chore = CampChore::ToPile;
  m.chore_find = pick.find;
  m.chore_place = pick.place;
  m.chore_count = pile.until.size();
  m.chore_at = at;
  m.chore_until = tick_ + std::max<std::uint32_t>(1, ticks(errand_walk_seconds(m, at)));
  g.chore_member = m.id;
  return true;
}

bool Zone::camp_chore(MobEntity& m, ZoneSink& sink) {
  if (!camp_of(m)) {
    end_chore(m);
    return false;
  }
  SpawnGroup& g = groups_[m.spawn_index];
  const bool dawned = m.chore != CampChore::None && m.chore_find < 0 && !night_;  // Phase 50: too late to build the fire up
  if (dawned) end_chore(m);
  if (m.chore != CampChore::None && m.chore_find >= 0 && !m.chore_meal && g.supper != Supper::None) end_chore(m);  // Phase 55: supper first
  if (m.chore_meal && (g.supper != Supper::Cooking || g.cook != m.id)) end_chore(m);  // (and no cooking once it is called off)
  if (m.stunned_until > tick_ || (control_bits(m.buffs) & kControlMez) != 0) return m.chore != CampChore::None;  // (it goes on after)
  if (m.chore == CampChore::None && !start_stoking(m, g) && !start_cooking(m, g) && !start_chore(m, g)) return false;
  const BarkSet* bs = barks_of(m);
  // A fight, or a cry from the camp, ends it.
  const bool stoking = m.chore_find < 0;  // Phase 50: at dusk, with nothing from the piles
  if (!calm_state(m.state) || tick_ < g.roused_until || !bs || (!stoking && static_cast<std::size_t>(m.chore_find) >= bs->finds.size())) {
    end_chore(m);
    return false;
  }
  static const CampFind kNoFind{};
  const CampFind& find = stoking ? kNoFind : bs->finds[static_cast<std::size_t>(m.chore_find)];
  const auto say = [&] {
    const auto& lines = stoking ? bs->stoke : find.say;
    if (!lines.empty()) say_near(m, lines[static_cast<std::size_t>(rng_.range(0, static_cast<int>(lines.size()) - 1))], sink);
  };
  const auto stand = [&] {
    if (m.state != AiState::Idle) set_mob_state(m, AiState::Idle);
  };
  const auto walk_to = [&](const Vec3& to) {
    if (m.state != AiState::Wander) set_mob_state(m, AiState::Wander);
    m.dest = to;  // (set_mob_state picked a wander point of its own)
  };
  const auto face = [&](const Vec3& to) {
    const float dx = to.x - m.pos.x;
    const float dz = to.z - m.pos.z;
    if (dx * dx + dz * dz > 1e-6f) m.yaw = facing(dx, dz);
    m.changed_tick = tick_;
  };
  const Vec3 fire{g.spawn.x, 0.0f, g.spawn.z};
  const auto& c = content_.social;
  // The pile it is at (or going to) has gone, or another kind lies in its place.
  const bool there = pile_holds(g, m.chore_place, find.left);
  if ((m.chore == CampChore::ToPile || m.chore == CampChore::AtPile) && !there) {
    end_chore(m);
    stand();
    return false;
  }
  switch (m.chore) {
    case CampChore::ToPile: {
      const float left = horizontal_distance(m.pos, m.chore_at);
      if (left >= kArrived) {
        if (tick_ >= m.chore_until) {  // held up on the way
          end_chore(m);
          stand();
          return false;
        }
        walk_to(m.chore_at);
        break;
      }
      stand();
      if (find.use == CampUse::Sit && g.stock[m.chore_place].until.size() != m.chore_count) {
        end_chore(m);  // (a rock more, or one less: they have moved, and none is where it was going)
        return false;
      }
      if (find.use == CampUse::Sit && left > 0.05f && tick_ < m.chore_until) {  // the last of the way, onto the seat itself
        mob_move_toward(m, m.chore_at, m.def->run_speed * 0.4f, 0.0f);
        break;
      }
      m.chore = CampChore::AtPile;
      if (find.use == CampUse::Feed || m.chore_meal) {  // (Phase 55: or one taken up to cook)
        m.chore_until = tick_ + ticks(1.5f);  // it bends to take one up
        face(pile_point(g, m.chore_place));
        break;
      }
      m.chore_until = tick_ + std::max<std::uint32_t>(1, ticks(c.camp_use_min + static_cast<float>(rng_.uniform()) * (c.camp_use_max - c.camp_use_min)));
      face(find.use == CampUse::Sit ? fire : pile_point(g, m.chore_place));
      (find.use == CampUse::Sit ? m.sitting : m.working) = true;
      say();
      break;
    }
    case CampChore::AtPile:
      stand();
      if (find.use == CampUse::Sit) {
        // Up again when it has rested enough, or when one of the rocks has gone (those left have closed up).
        if (tick_ < m.chore_until && g.stock[m.chore_place].until.size() == m.chore_count) break;
        end_chore(m);
        return false;
      }
      if (tick_ < m.chore_until) break;
      // Phase 55: the last of the food is kept for supper, even if the rest of the pile went off while this one worked.
      if (!m.chore_meal && find.has_meal() && g.stock[m.chore_place].until.size() <= 1) {
        end_chore(m);
        return false;
      }
      take_from_pile(g, m.chore_place);
      if (find.use == CampUse::Work && !m.chore_meal) {  // used up
        end_chore(m);
        return false;
      }
      m.carry = m.chore_find;
      m.chore = CampChore::ToFire;
      {
        const Vec3 pile = pile_point(g, m.chore_place);
        const float d = std::max(0.001f, horizontal_distance(pile, fire));
        m.chore_at = {fire.x + (pile.x - fire.x) / d * kAtFire, 0.0f, fire.z + (pile.z - fire.z) / d * kAtFire};
      }
      m.chore_until = tick_ + std::max<std::uint32_t>(1, ticks(errand_walk_seconds(m, m.chore_at)));
      walk_to(m.chore_at);
      break;
    case CampChore::ToFire:
      if (horizontal_distance(m.pos, m.chore_at) >= kArrived) {
        if (tick_ >= m.chore_until) {
          end_chore(m);
          stand();
          return false;
        }
        walk_to(m.chore_at);
        break;
      }
      stand();
      face(fire);
      m.chore = CampChore::AtFire;
      if (m.chore_meal) {  // Phase 55: on to cook (its line comes when it is cooked)
        m.carry = -1;
        m.working = true;
        g.supper = Supper::Cooking;  // (still)
        g.cooking = &find.meal.cook;
        g.meal = &find;
        g.stock_dirty = true;
        m.chore_until = tick_ + std::max<std::uint32_t>(1, ticks(c.camp_cook_min + static_cast<float>(rng_.uniform()) * (c.camp_cook_max - c.camp_cook_min)));
        break;
      }
      say();
      m.chore_until = tick_ + ticks(1.5f);  // it bends to the fire with it
      break;
    case CampChore::AtFire:
      stand();
      if (tick_ < m.chore_until) break;
      if (m.chore_meal) {  // Phase 55: cooked: supper is served, and the cook sits down to it with the rest
        const auto& serve = g.breakfast ? find.meal.breakfast.serve : find.meal.serve;
        if (!serve.empty()) say_near(m, serve[static_cast<std::size_t>(rng_.range(0, static_cast<int>(serve.size()) - 1))], sink);
        g.supper = Supper::Eating;
        g.called = g.breakfast;  // Phase 57: (and calls the others up to it)
        const float eat_min = g.breakfast ? c.camp_breakfast_min : c.camp_supper_min;
        const float eat_max = g.breakfast ? c.camp_breakfast_max : c.camp_supper_max;
        g.supper_until = tick_ + std::max<std::uint32_t>(1, ticks(eat_min + static_cast<float>(rng_.uniform()) * (eat_max - eat_min)));
        // However short the meal, everyone gets to it: the last of those called up at dawn, and the cook, whose walk back
        // round the fire does not count (tick_suppers; PR #53 review).
        if (g.breakfast) g.supper_until += ticks(kCalledUp);
        g.server = m.id;
        g.supper_say_tick = tick_ + ticks(static_cast<float>(rng_.range(6, 12)));
        g.cook = 0;  // (it eats with the others now)
        m.chore_meal = false;
        end_chore(m);
        return false;
      }
      g.fire_high_until = tick_ + std::max<std::uint32_t>(1, ticks(c.camp_fire_high));
      g.stock_dirty = true;
      end_chore(m);
      return false;
    case CampChore::None:
      return false;
  }
  return true;
}

}  // namespace ef::game
