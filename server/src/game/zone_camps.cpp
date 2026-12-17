// Phase 39: wild camps. The zones' own peoples (brigands, skulks, mirefolk, the cult, the giant clans) keep camps
// round a fire (a spawn group marked "camp"). By day they wander about it as before; at night all but one turn in
// and sleep on their seats round the fire (social.json camp), noticing a player only close by, while the first
// keeps watch. A member who spots someone (or is set on) cries out, and the camp stays up a while.
// Phase 41: by day, now and then one member (never the watch) walks out from the fire on an errand, lingers a while
// and walks back. Phase 43: carrying something home. Phase 44: which is left by the fire a while, in piles.
#include <algorithm>
#include <cmath>

#include "game/zone.hpp"

namespace ef::game {

namespace {

float facing(float dx, float dz) { return std::atan2(-dx, -dz); }  // as zone_mobs.cpp's yaw_toward: forward is -Z at yaw 0

bool calm_state(AiState s) { return s == AiState::Idle || s == AiState::Wander; }

constexpr float kArrived = 0.5f;  // as the AI's own at_destination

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
  if (!m.def->loads.empty())  // Phase 47: townsfolk
    return m.carry >= 0 && static_cast<std::size_t>(m.carry) < m.def->loads.size() ? m.def->loads[static_cast<std::size_t>(m.carry)] : std::string{};
  const BarkSet* bs = m.carry >= 0 ? barks_of(m) : nullptr;
  return bs && static_cast<std::size_t>(m.carry) < bs->finds.size() ? bs->finds[static_cast<std::size_t>(m.carry)].carry : std::string{};
}

void Zone::send_carry(MobEntity& m, ZoneSink& sink) {
  m.carry_sent = m.carry;
  const proto::EntityEquipment msg{m.id, "", "", "", "", "", carry_visual(m)};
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
  // Who goes: one up and about by day (never the watch), with someone left by the fire, the camp not roused.
  if (night_ || m.camp_seat <= 0 || m.bedded || m.sitting || m.state != AiState::Idle || tick_ < g.roused_until || g.alive < 2) return false;
  if (m.stunned_until > tick_ || (control_bits(m.buffs) & kControlMez) != 0) return false;  // (and says nothing)
  // Someone else of the camp is about the fire, calm (not off after someone, nor charmed away); and members take
  // turns: the one who went last waits while another (not the watch, not charmed) could go instead.
  const Vec3 fire{g.spawn.x, 0.0f, g.spawn.z};
  const float near_fire = c.camp_errand_min_distance;  // (nearer than any errand takes one)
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
  const float radius = content_.social.camp_stock_radius;
  const std::size_t places = g.stock.size();
  for (std::size_t k = 0; k < places; ++k) {
    const SpawnGroup::StockPile& s = g.stock[k];
    if (!s.left || s.until.empty()) continue;
    // Its place on the ring: evenly round the fire, the first a half step on from due east (+x, seat 0's way).
    const float a = 2.0f * kPi * (static_cast<float>(k) + 0.5f) / static_cast<float>(places);
    proto::CampPile p;
    p.visual = *s.left;
    p.x = g.spawn.x + std::cos(a) * radius;
    p.z = g.spawn.z + std::sin(a) * radius;
    p.yaw = std::atan2(g.spawn.x - p.x, g.spawn.z - p.z);  // its +Z toward the fire
    p.count = static_cast<std::uint8_t>(std::min<std::size_t>(s.until.size(), 255));
    msg.piles.push_back(std::move(p));
  }
  return msg;
}

void Zone::prune_stock(SpawnGroup& g) {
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
  // Newcomers (and a reconnect): every camp with anything by its fire.
  for (auto& [pid, p] : players_) {
    if (p.stock_known) continue;
    p.stock_known = true;
    for (std::size_t gi = 0; gi < groups_.size(); ++gi) {
      if (std::none_of(groups_[gi].stock.begin(), groups_[gi].stock.end(), [](const SpawnGroup::StockPile& s) { return s.left != nullptr; })) continue;
      proto::encode_packet_into(camp_stock_msg(gi), send_buf_);
      sink.zone_send(p, proto::CampStock::kChannel, send_buf_);
    }
  }
}

}  // namespace ef::game
