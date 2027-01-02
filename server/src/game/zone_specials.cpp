// Mob special abilities and boss mechanics (Phase 6): procs and casts through the spell engine,
// area attacks that punish a crowd, enrage below a health threshold, enrage timers, rampage,
// summoning a fleeing target, and add phases.
// Phase 61: fights in stages, and what is used only in part of a fight.
// Phase 60: strikes, the area attacks that show where they will land (shapes in strikes.hpp).
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

#include "game/zone.hpp"

namespace ef::game {

namespace {
constexpr float kStageOpens = 3.0f;   // Phase 61: after a stage begins, before the first of what it brings
constexpr float kUndoneReach = 60.0f; // Phase 85: how far what was left undone reaches
constexpr float kTwinReach = 80.0f;   // ... and how far off one it is bound to may be
constexpr float kStrikePause = 2.0f;  // and after one strike lands, before the next may be wound up

// A stun held for `ticks` whole ticks, in ms: what the target really waits (a longer stun it already had
// included), not the content's seconds.
std::uint32_t stun_ms(std::uint32_t ticks, float dt) { return static_cast<std::uint32_t>(std::lround(static_cast<float>(ticks) * dt * 1000.0f)); }
}  // namespace

void Zone::mob_say(const MobEntity& m, const std::string& text, ZoneSink& sink) {
  if (text.empty()) return;
  // Phase 60: what starts with a small letter is something it does ("inhales deeply."), not something it says.
  const bool does = text[0] >= 'a' && text[0] <= 'z';
  broadcast(m.pos, proto::ChatMessage{does ? static_cast<std::uint8_t>(ChatChannel::Emote) : kChatSay, m.def->name, text, m.id}, sink);
}

void Zone::mob_cast(MobEntity& m, const AbilityDef& a, PlayerEntity& p, ZoneSink& sink, float part, int stacks) {
  if (p.dead || !m.alive()) return;
  // Resisted like a player's spell, against the player's own resist and buffs.
  const auto rt = static_cast<std::size_t>(a.resist);
  const int resist = (rt < p.stats.resists.size() ? p.stats.resists[rt] : 0) + resist_bonus(p.buffs, a.resist);
  const bool deals = a.has(EffectType::Damage);
  const float chance = resist_chance(a.resist, resist, m.def->level, p.level, rules_.spells);
  const ResistRoll roll = roll_resist(chance, deals, rules_.spells, rng_);
  if (roll.resisted) {
    combat_event(p.pos, m.id, p.id, CombatKind::Resist, 0, a.name, sink, a.resist);
    return;
  }
  mark_combat(p);
  const EntityId pid = p.id;
  for (const auto& e : a.effects) {
    if (e.type != EffectType::Damage) continue;
    const int dmg = std::max(1, static_cast<int>(std::lround(static_cast<float>(effect_amount(e, m.def->level)) * m.stats.spells * roll.fraction * part)));
    combat_event(p.pos, m.id, p.id, CombatKind::SpellHit, static_cast<std::uint32_t>(dmg), a.name, sink, a.resist);
    damage_player(p, dmg, m.id, m.def->name, sink);
    if (!find(pid) || p.dead) return;
  }
  // Phase 20 (PR #14 review): a stun is no lasting effect (no buff line holds it), so it lands here, as a
  // player's stun on a mob does: a short stun never cuts a long one, and a cap on the target's level holds.
  for (const auto& e : a.effects) {
    if (e.type != EffectType::Stun) continue;
    if (e.max_target_level > 0 && p.level > e.max_target_level) {
      combat_event(p.pos, m.id, p.id, CombatKind::StunFail, 0, a.name, sink, a.resist);
      continue;
    }
    p.stunned_until = std::max(p.stunned_until, tick_ + ticks(e.duration));
    p.swing_ready_tick = std::max(p.swing_ready_tick, p.stunned_until);
    p.changed_tick = tick_;  // others see the stunned flag at once
    if (p.cast.casting()) interrupt_cast(p, CastResult::Interrupted, "You are stunned!", sink);
    combat_event(p.pos, m.id, p.id, CombatKind::Stun, stun_ms(p.stunned_until - tick_, dt_), a.name, sink, a.resist);
  }
  // Phase 18: lasting effects capped by the target's level (a root or fear that holds only lower levels)
  // pass over a player above the cap, as they do from a player's spell on a mob.
  const auto capped = [&](const EffectDef& e) { return is_lasting(e.type) && e.max_target_level > 0 && p.level > e.max_target_level; };
  std::optional<AbilityDef> eligible;
  if (std::any_of(a.effects.begin(), a.effects.end(), capped)) {
    eligible = a;
    std::erase_if(eligible->effects, capped);
  }
  if (const float times = m.stats.spells * part; times != 1.0f && a.has(EffectType::Dot)) {
    if (!eligible) eligible = a;
    scale_dots(*eligible, times);
  }
  const AbilityDef& lasting = eligible ? *eligible : a;
  ActiveBuff probe = build_buff(lasting, m.def->level, 0, 0, "", tick_, 1.0f / dt_, rules_.spells);
  if (!has_lasting_part(probe)) return;
  const StackAction act = force_effect(p.id, lasting, m.def->level, sink, m.id, m.def->name, stacks);
  if (act == StackAction::Add || act == StackAction::Replace) {
    CombatKind kind = CombatKind::Debuff;
    if (lasting.has(EffectType::Root)) kind = CombatKind::Root;
    else if (lasting.has(EffectType::Fear)) kind = CombatKind::Fear;
    else if (lasting.has(EffectType::Snare)) kind = CombatKind::Snare;
    const std::uint32_t ms = static_cast<std::uint32_t>(std::lround(lasting.lasting_seconds() * 1000.0f));
    combat_event(p.pos, m.id, p.id, kind, ms, a.name, sink, a.resist);
  }
}

// ------------------------------------------------------------------ Phase 85: what a raid does together

// Marks to be held, evenly round it: turned until each has floor under it and nothing between, and closer in if need be.
bool Zone::mark_ground(MobEntity& m, const MobSpecial& s, std::vector<StrikeArea>& areas) const {
  const Bounds b = bounds();
  for (int closer = 0; s.apart - static_cast<float>(closer) > s.range; ++closer) {
    const float out = s.apart - static_cast<float>(closer);
    for (int turn = 0; turn < 12; ++turn) {
      const float first = m.yaw + static_cast<float>(turn) * kPi / 6.0f / static_cast<float>(s.spots);
      areas.clear();
      for (int k = 0; k < s.spots; ++k) {
        const Vec3 f = forward_of(first + static_cast<float>(k) * 2.0f * kPi / static_cast<float>(s.spots));
        const Vec3 at{m.pos.x + f.x * out, m.pos.y, m.pos.z + f.z * out};
        if (at.x < b.min_x || at.x > b.max_x || at.z < b.min_z || at.z > b.max_z) break;
        if (!collision_.segment_clear(m.pos, at) || !collision_.sweep_clear(m.pos.x, m.pos.z, at.x, at.z, kMobBodyRadius)) break;
        areas.push_back({StrikeShape::Circle, at.x, at.z, 0.0f, s.range, 0.0f});
      }
      if (static_cast<int>(areas.size()) == s.spots) return true;
    }
  }
  areas.clear();
  return false;
}

MobEntity* Zone::bound_to(const MobEntity& m) {
  for (const MobSpecial& s : m.def->specials) {
    if (s.type != MobSpecialType::Bond || m.is_pet()) continue;
    for (auto& [id, o] : mobs_)
      if (id != m.id && o.alive() && !o.is_pet() && o.def->id == s.mob && (o.down_until != 0 || o.state == AiState::Chase || o.state == AiState::Aggro || o.state == AiState::Flee) &&
          horizontal_distance(o.pos, m.pos) <= kTwinReach)
        return &o;
  }
  return nullptr;
}

bool Zone::bond_holds(MobEntity& m, ZoneSink& sink) {
  if (m.down_until != 0) return false;  // (the other has fallen)
  const MobEntity* twin = bound_to(m);
  if (!twin || twin->down_until != 0) return false;
  const auto bond = std::find_if(m.def->specials.begin(), m.def->specials.end(), [](const MobSpecial& s) { return s.type == MobSpecialType::Bond; });
  m.hp = 1;
  m.down_until = tick_ + std::max<std::uint32_t>(1, ticks(bond->seconds));
  m.buffs.clear();
  m.buffs_dirty = true;
  m.changed_tick = tick_;
  stop_strike(m, sink);
  mob_say(m, bond->message.empty() ? "falls, but does not die!" : bond->message, sink);
  return true;
}

bool Zone::lies_down(MobEntity& m, ZoneSink& sink) {
  const MobEntity* twin = bound_to(m);
  if (twin && tick_ < m.down_until) return true;
  const auto bond = std::find_if(m.def->specials.begin(), m.def->specials.end(), [](const MobSpecial& s) { return s.type == MobSpecialType::Bond; });
  m.down_until = 0;
  m.hp = std::max(1, static_cast<int>(static_cast<float>(m.stats.max_hp) * (bond != m.def->specials.end() ? bond->value : 1.0f)));
  m.hurt_to = std::numeric_limits<int>::max();
  m.last_melee_tick = tick_;
  m.changed_tick = tick_;
  mob_say(m, "gets up again!", sink);
  return false;
}

// What is at rest is made for those who are there now; in a fight it only ever grows, as hurt as it was.
void Zone::raid_size() {
  const auto here = static_cast<int>(std::count_if(players_.begin(), players_.end(), [](const auto& e) { return !e.second.transferring; }));
  const SocialRules& so = content_.social;
  const float mult = raid_mult(here, kFewestRaiders, so.raid_health_per_extra);
  const float harm = std::min(raid_mult(here, kFewestRaiders, so.raid_damage_per_extra), 1.0f + so.raid_damage_most);
  for (auto& [id, m] : mobs_) {
    if (!m.alive() || m.is_pet() || m.def->civilian) continue;
    const MobStats made = mob_stats(*m.def, rules_.mob_scaling);
    const bool rests = (m.state == AiState::Idle || m.state == AiState::Wander) && m.hp == m.stats.max_hp;
    if (const float spells = made.spells * harm; rests || spells > m.stats.spells) {
      m.stats.spells = spells;
      m.stats.hit = {static_cast<int>(std::lround(static_cast<float>(made.hit.min) * harm)), static_cast<int>(std::lround(static_cast<float>(made.hit.max) * harm))};
    }
    const int now = static_cast<int>(std::lround(static_cast<float>(made.max_hp) * mult));
    if (now == m.stats.max_hp) continue;
    if (!rests && now < m.stats.max_hp) continue;
    m.hp = rests ? now : std::max(1, static_cast<int>(static_cast<double>(m.hp) * now / std::max(1, m.stats.max_hp)));
    if (!rests) m.hurt_to = std::numeric_limits<int>::max();
    m.stats.max_hp = now;
    m.changed_tick = tick_;
  }
}

void Zone::dismiss_adds(MobEntity& m, ZoneSink& sink) {
  for (EntityId add : m.adds)
    if (MobEntity* a = find_mob(add); a && a->alive() && a->add_of == m.id) remove_pet_entity(*a, sink);  // no corpse, off every hate list
  m.adds.clear();
}

void Zone::reset_specials(MobEntity& m, ZoneSink& sink) {
  m.special_ready.assign(m.def->specials.size(), 0);
  m.adds_fired.assign(m.def->specials.size(), 0);
  m.fight_start = 0;
  m.enrage_pct = 0.0f;
  m.enraged = false;
  m.timer_enraged = false;
  m.lowest = 1.0f;
  m.hurt_to = std::numeric_limits<int>::max();
  m.down_until = 0;
  if (std::exchange(m.stage, 1) != 1) tell_watchers(m.id, stage_msg(m), sink);
  stop_strike(m, sink);
  // A boss that resets takes its summoned helpers with it.
  dismiss_adds(m, sink);
}

void Zone::mob_specials(MobEntity& m, EntityId target, ZoneSink& sink) {
  const auto& specials = m.def->specials;
  if (specials.empty()) return;
  if (m.special_ready.size() != specials.size()) {
    m.special_ready.assign(specials.size(), 0);
    m.adds_fired.assign(specials.size(), 0);
  }
  if (m.fight_start == 0) {
    m.fight_start = tick_;
    // Timed abilities wait a first interval before they fire.
    for (std::size_t i = 0; i < specials.size(); ++i)
      if (specials[i].every > 0.0f) m.special_ready[i] = tick_ + ticks(specials[i].every);
  }
  PlayerEntity* tp = find(target);
  const float hp_frac = static_cast<float>(m.hp) / static_cast<float>(std::max(1, m.stats.max_hp));
  const float fight_s = static_cast<float>(tick_ - m.fight_start) * dt_;
  advance_stage(m, sink);
  for (std::size_t i = 0; i < specials.size(); ++i) {
    const MobSpecial& s = specials[i];
    if (!s.on_at(m.lowest)) continue;
    switch (s.type) {
      case MobSpecialType::Enrage:
        if (!m.enraged && hp_frac <= s.below) {
          m.enraged = true;
          m.enrage_pct += s.value;
          mob_say(m, s.message.empty() ? "becomes enraged!" : s.message, sink);
        }
        break;
      case MobSpecialType::EnrageTimer:
        if (!m.timer_enraged && fight_s >= s.seconds) {
          m.timer_enraged = true;
          m.enrage_pct += s.value;
          mob_say(m, s.message.empty() ? "grows impatient and strikes with terrible fury!" : s.message, sink);
        }
        break;
      case MobSpecialType::Adds: {
        // Each threshold fires once per fight.
        while (m.adds_fired[i] < static_cast<int>(s.at.size()) && hp_frac <= s.at[static_cast<std::size_t>(m.adds_fired[i])]) {
          ++m.adds_fired[i];
          const MobDef* add = content_.find_mob(s.mob);
          if (!add) break;
          mob_say(m, s.message.empty() ? "calls for aid!" : s.message, sink);
          for (int k = 0; k < s.count; ++k) {
            const float a = static_cast<float>(k) * 2.0f * kPi / static_cast<float>(std::max(1, s.count)) + static_cast<float>(m.adds_fired[i]);
            Vec3 at{m.pos.x + std::cos(a) * 4.0f, m.pos.y, m.pos.z + std::sin(a) * 4.0f};
            if (!collision_.segment_clear(m.pos, at)) at = m.pos;  // Phase 68: never behind a wall
            const EntityId id = spawn_mob(*add, at);
            if (MobEntity* am = find_mob(id)) {
              am->home = m.home;
              am->add_of = m.id;
              m.adds.push_back(id);
              if (target != 0) engage_id(*am, target, 1.0);
              set_mob_state(*am, AiState::Chase);
            }
          }
        }
        break;
      }
      case MobSpecialType::Cast:
      case MobSpecialType::Aoe:
      case MobSpecialType::Summon: {
        if (tick_ < m.special_ready[i]) break;
        // A blast around the mob needs no player target (a pet may be holding it); everything else does, or (Phase 62)
        // a hired companion's.
        const bool around_self = s.type == MobSpecialType::Aoe && s.on_self;
        const AbilityDef* a = s.type == MobSpecialType::Summon ? nullptr : content_.find_mob_spell(s.effect);
        // Phase 68: held by an ordinary pet, it casts past it at those who sent it; a summons is for whom it fights.
        EntityId victim = target;
        const float spell_reach = a && a->range > 0.0f ? a->range : 40.0f;
        const Vec3* aim = aim_at(target);
        if (!aim && s.type == MobSpecialType::Summon) {
          if (const MobEntity* pet = find_mob(target); pet && pet->alive() && pet->is_pet()) aim = &pet->pos;
        } else if (!aim && !around_self) {
          aim = aim_past_pet(m, victim, s.type == MobSpecialType::Cast && s.range > 0.0f ? s.range : spell_reach);
        }
        PlayerEntity* vp = find(victim);
        if (!around_self && !aim) break;
        const float d = aim ? horizontal_distance(m.pos, *aim) : 0.0f;
        if (s.type == MobSpecialType::Summon) {
          if (d <= s.range) break;  // close enough: no need
          m.special_ready[i] = tick_ + ticks(s.every);
          mob_say(m, s.message.empty() ? "You will not escape me!" : s.message, sink);
          const Vec3 f = forward_of(m.yaw);
          Vec3 to{m.pos.x + f.x * 2.0f, 0.0f, m.pos.z + f.z * 2.0f};
          if (!collision_.segment_clear(m.pos, to)) to = {m.pos.x, 0.0f, m.pos.z};  // Phase 68: never behind a wall
          if (tp) {
            relocate(*tp, to, tp->yaw, sink, "summoned");
          } else if (MobEntity* c = find_mob(target)) {
            c->pos = settle(to, kMobBodyRadius);
            grid_.update(c->id, c->pos.x, c->pos.z);
            c->path.clear();
            c->path_next = 0;
            c->changed_tick = tick_;
          }
          break;
        }
        if (!a) break;
        if (s.type == MobSpecialType::Aoe && s.warn > 0.0f) {
          if (!start_strike(m, i, aim, sink)) break;
          m.special_ready[i] = tick_ + ticks(s.every);
          return;  // the rest waits until it has landed
        }
        if (s.type == MobSpecialType::Cast) {
          if (s.range > 0.0f && d > s.range) break;
          if (!collision_.segment_clear(m.pos, *aim)) break;
          m.special_ready[i] = tick_ + ticks(s.every);
          mob_say(m, s.message, sink);
          if (vp) mob_cast(m, *a, *vp, sink, 1.0f, s.stacks);
          else if (MobEntity* c = find_mob(victim)) mob_cast_pet(m, *a, *c, sink, 1.0f, s.stacks);
          break;
        }
        // Area: everyone within `range` of the target (or of the mob). Phase 18: a blast aimed at a target
        // needs it within the spell's reach and in sight (not across the dungeon or through a wall), and
        // the blast itself does not go through walls.
        if (!around_self) {
          if (d > spell_reach || !collision_.segment_clear(m.pos, *aim)) break;
        }
        m.special_ready[i] = tick_ + ticks(s.every);
        const Vec3 centre = around_self ? m.pos : *aim;
        mob_say(m, s.message, sink);
        scratch_dead_.clear();
        grid_.query(centre.x, centre.z, s.range, scratch_dead_);
        const std::vector<EntityId> hit(scratch_dead_.begin(), scratch_dead_.end());
        for (EntityId id : hit)
          if (PlayerEntity* p = find(id); p && !p->dead && !p->transferring && !event_spares(m, *p) && horizontal_distance(p->pos, centre) <= s.range && collision_.segment_clear(centre, p->pos)) {
            if (!find_mob(m.id) || !m.alive()) return;
            mob_cast(m, *a, *p, sink);
          } else if (MobEntity* c = find_mob(id); c && c->companion && c->alive() && horizontal_distance(c->pos, centre) <= s.range && collision_.segment_clear(centre, c->pos)) {
            if (!find_mob(m.id) || !m.alive()) return;
            mob_cast_pet(m, *a, *c, sink);  // Phase 62 (ordinary pets are spared, as ever)
          }
        break;
      }
      case MobSpecialType::Support: {
        if (tick_ < m.special_ready[i]) break;
        const AbilityDef* a = content_.find_mob_spell(s.effect);
        if (!a) break;
        MobEntity* ally = support_target(m, *a, s);
        if (!ally) {
          m.special_ready[i] = tick_ + ticks(1.0f);  // nobody needs it yet: look again in a second
          break;
        }
        m.special_ready[i] = tick_ + ticks(s.every);
        mob_say(m, s.message, sink);
        mob_support(m, *a, *ally, sink);
        break;
      }
      case MobSpecialType::Proc:
      case MobSpecialType::Rampage:  // both on a landed hit (mob_swing)
      case MobSpecialType::Stage:    // advance_stage
      case MobSpecialType::Bond:     // bond_holds
        break;
    }
  }
}

// ------------------------------------------------------------------ stages (Phase 61)

void Zone::advance_stage(MobEntity& m, ZoneSink& sink) {
  if (!m.alive() || m.special_ready.size() != m.def->specials.size()) return;  // (its first thought of a fight sizes them)
  const int hurt_to = std::min(m.hp, std::exchange(m.hurt_to, std::numeric_limits<int>::max()));
  const float hp_frac = static_cast<float>(hurt_to) / static_cast<float>(std::max(1, m.stats.max_hp));
  if (hp_frac >= m.lowest) return;
  const float before = std::exchange(m.lowest, hp_frac);
  const auto& specials = m.def->specials;
  const MobSpecial* begun = nullptr;
  int stage = 1;
  for (std::size_t i = 0; i < specials.size(); ++i) {
    const MobSpecial& s = specials[i];
    if (s.type == MobSpecialType::Stage) {
      if (hp_frac > s.below) continue;
      ++stage;
      if (before > s.below) begun = &s;  // (a great blow may carry it past two: the last of them is the one it is in)
    } else if (s.from < 1.0f && before > s.from && hp_frac <= s.from) {
      m.special_ready[i] = tick_ + ticks(kStageOpens);
    }
  }
  if (!begun) return;
  m.stage = stage;
  mob_say(m, begun->message, sink);
  tell_watchers(m.id, stage_msg(m), sink);
}

proto::FightStage Zone::stage_msg(const MobEntity& m) const {
  proto::FightStage msg;
  msg.entity_id = m.id;
  msg.stage = static_cast<std::uint8_t>(m.stage);
  for (const MobSpecial& s : m.def->specials)
    if (s.type == MobSpecialType::Stage) msg.marks.push_back({static_cast<std::uint8_t>(std::lround(s.below * 100.0f)), s.name});
  return msg;
}

// ------------------------------------------------------------------ strikes (Phase 60)

bool Zone::still_winding(const MobEntity& m) const {
  // A charge needs its legs: rooted before it runs, it is called off.
  if (m.def->specials[m.windup.special].charge && (control_bits(m.buffs) & kControlRoot) != 0) return false;
  return m.alive() && !m.is_pet() && (m.state == AiState::Chase || m.state == AiState::Aggro) && m.stunned_until <= tick_ &&
         (control_bits(m.buffs) & (kControlMez | kControlFear)) == 0;
}

proto::AreaWarning Zone::strike_msg(const MobEntity& m) const {
  proto::AreaWarning msg;
  const MobSpecial& s = m.def->specials[m.windup.special];
  const AbilityDef* a = content_.find_mob_spell(s.effect);
  msg.strike_id = m.windup.id;
  msg.entity_id = m.id;
  msg.ability = a ? a->name : "";
  msg.school = a ? static_cast<std::uint8_t>(a->resist) : 0;
  msg.kind = static_cast<std::uint8_t>(s.kind);
  msg.need = static_cast<std::uint8_t>(s.need);
  const std::uint32_t left = m.windup.land_tick > tick_ ? m.windup.land_tick - tick_ : 0;
  msg.land_ms = static_cast<std::uint32_t>(std::lround(static_cast<float>(left) * dt_ * 1000.0f));
  msg.warn_ms = static_cast<std::uint32_t>(std::lround(s.warn * 1000.0f));
  for (const StrikeArea& r : m.windup.areas) msg.areas.push_back({static_cast<std::uint8_t>(r.shape), r.x, r.z, r.yaw, r.range, r.width});
  return msg;
}

bool Zone::start_strike(MobEntity& m, std::size_t special, const Vec3* target, ZoneSink& sink) {
  const MobSpecial& s = m.def->specials[special];
  const AbilityDef* a = content_.find_mob_spell(s.effect);
  if (!a) return false;
  std::vector<StrikeArea> areas;
  if (s.kind == StrikeKind::Hold) {
    if (!mark_ground(m, s, areas)) return false;
  } else if (s.on_self) {  // needs no player target: a pet may be holding it
    areas = strike_arms(s.shape, m.pos.x, m.pos.z, m.yaw, s.range, s.width, 1);
  } else {
    // At its target: within the spell's reach and in sight, as any spell it aims.
    const float reach_to = a->range > 0.0f ? a->range : 40.0f;
    const auto aims_at = [&](const Vec3& at) { return horizontal_distance(m.pos, at) <= reach_to && collision_.segment_clear(m.pos, at); };
    if (!target || !aims_at(*target)) return false;
    if (s.shape == StrikeShape::Circle) {
      areas.push_back({s.shape, target->x, target->z, 0.0f, s.range, 0.0f});
      for (const auto& entry : m.threat.entries()) {  // and under the feet of others it fights
        if (static_cast<int>(areas.size()) >= s.spots) break;
        const Vec3* at = aim_at(entry.id);  // (Phase 62: a companion's too)
        if (!at || at == target || !aims_at(*at)) continue;
        // Marks never overlap: several run together could be too wide to leave in time.
        const auto overlaps = [&](const StrikeArea& r) { return std::hypot(r.x - at->x, r.z - at->z) <= r.range + s.range; };
        if (std::none_of(areas.begin(), areas.end(), overlaps)) areas.push_back({s.shape, at->x, at->z, 0.0f, s.range, 0.0f});
      }
    } else {
      const float dx = target->x - m.pos.x;
      const float dz = target->z - m.pos.z;
      if (dx * dx + dz * dz > 1e-4f) m.yaw = std::atan2(-dx, -dz);
      m.changed_tick = tick_;
      float range = s.range;
      if (s.charge) {
        // It runs as far as nothing is in its way; a rooted one, or one with no room to run, does not charge.
        if ((control_bits(m.buffs) & kControlRoot) != 0) return false;
        const Vec3 f = forward_of(m.yaw);
        const Bounds b = bounds();
        range = 0.0f;
        for (int step = 1; static_cast<float>(step) <= s.range; ++step) {
          const float d = static_cast<float>(step);
          const Vec3 at{m.pos.x + f.x * d, m.pos.y, m.pos.z + f.z * d};
          if (at.x < b.min_x || at.x > b.max_x || at.z < b.min_z || at.z > b.max_z) break;
          // Phase 68: with room for its body all the way, and no further than it may go from its home (it would turn back at
          // once, whole again).
          if (!collision_.segment_clear(m.pos, at) || !collision_.sweep_clear(m.pos.x, m.pos.z, at.x, at.z, kMobBodyRadius)) break;
          if (const float out = horizontal_distance(at, m.home); out > m.def->leash_radius && out > horizontal_distance(m.pos, m.home)) break;
          range = d;
        }
        if (range < 4.0f) return false;
      }
      areas = strike_arms(s.shape, m.pos.x, m.pos.z, m.yaw, range, s.width, s.arms);
    }
  }
  // Nor does it mark ground another creature's strike may be about to hit: each can be left in time, both together
  // perhaps not. It waits until the other has landed.
  for (const auto& [id, o] : mobs_) {
    if (id == m.id || o.windup.id == 0) continue;
    for (const StrikeArea& theirs : o.windup.areas)
      if (std::any_of(areas.begin(), areas.end(), [&](const StrikeArea& r) { return strikes_may_touch(r, theirs); })) return false;
  }
  m.windup = {next_strike_++, special, tick_, tick_ + std::max<std::uint32_t>(1, ticks(s.warn)), std::move(areas)};
  if (next_strike_ == 0) next_strike_ = 1;
  mob_say(m, s.message, sink);
  tell_watchers(m.id, strike_msg(m), sink);
  if (s.kind == StrikeKind::Leave) warn_companions(m);  // Phase 62
  return true;
}

void Zone::stop_strike(MobEntity& m, ZoneSink& sink) {
  if (m.windup.id == 0) return;
  const std::uint32_t id = m.windup.id;
  m.windup = {};
  tell_watchers(m.id, proto::AreaWarningEnd{id, false}, sink);
}

void Zone::land_strike(MobEntity& m, ZoneSink& sink) {
  const MobEntity::Windup w = std::move(m.windup);
  m.windup = {};
  const EntityId mid = m.id;
  const MobSpecial& s = m.def->specials[w.special];
  if (s.kind == StrikeKind::Leave) tell_watchers(mid, proto::AreaWarningEnd{w.id, true}, sink);
  // Phase 61: time to look about before the next: a creature with several of them never runs one into another.
  for (std::size_t i = 0; i < m.def->specials.size() && i < m.special_ready.size(); ++i)
    if (m.def->specials[i].warn > 0.0f) m.special_ready[i] = std::max(m.special_ready[i], tick_ + ticks(kStrikePause));
  const AbilityDef* a = content_.find_mob_spell(s.effect);
  if (!a) return;
  // Everyone standing in it, once each; walls shelter from it. (Pets are spared: they cannot be told to step aside, as
  // hired companions, who know to, can. So
  // is whoever came into the zone after it began, and had less than the full warning, and whoever was never told, being
  // too far off to see the creature.)
  const auto warned = [&](const PlayerEntity& p) {
    return static_cast<std::int32_t>(p.arrived_tick - w.start_tick) < 0 && std::binary_search(p.known.begin(), p.known.end(), mid);
  };
  std::vector<EntityId> hit;
  std::vector<int> standing(w.areas.size(), 0);
  for (std::size_t k = 0; k < w.areas.size(); ++k) {
    const StrikeArea& r = w.areas[k];
    const Vec3 from{r.x, m.pos.y, r.z};
    scratch_near_.clear();
    grid_.query(r.x, r.z, strike_reach(r), scratch_near_);
    for (const EntityId id : scratch_near_) {
      const Vec3* at = nullptr;  // where someone it can hit stands
      if (const PlayerEntity* p = find(id); p && !p->dead && !p->transferring && warned(*p) && !event_spares(m, *p)) at = &p->pos;
      if (const MobEntity* c = find_mob(id); c && c->alive() && (s.kind == StrikeKind::Leave ? companion_warned(*c, w.id) : c->companion != nullptr)) at = &c->pos;
      if (!at || !in_strike(r, at->x, at->z)) continue;
      // (What people are to stand in counts whoever is in the circle, as they see it: no pillar takes them out again.)
      if (s.kind == StrikeKind::Leave && !collision_.segment_clear(from, *at)) continue;
      ++standing[k];
      if (std::find(hit.begin(), hit.end(), id) == hit.end()) hit.push_back(id);
    }
  }
  float part = 1.0f;
  if (s.kind != StrikeKind::Leave) {  // Phase 85: for people to stand in
    const int unheld = marks_unheld(standing, s.kind == StrikeKind::Hold ? s.need : 1);
    tell_watchers(mid, proto::AreaWarningEnd{w.id, s.kind == StrikeKind::Share || unheld > 0}, sink);
    if (s.kind == StrikeKind::Share && !hit.empty()) {
      part = share_of(static_cast<int>(hit.size()));
    } else {
      // Left undone, it comes down on everybody in the fight, wherever they stand: once for each mark that was not held.
      hit.clear();
      part = static_cast<float>(unheld);
      if (unheld > 0)
        for (const auto& [id, p] : players_)
          if (!p.dead && !p.transferring && warned(p) && !event_spares(m, p) && horizontal_distance(p.pos, m.pos) <= kUndoneReach) hit.push_back(id);
    }
  }
  if (s.charge && !w.areas.empty()) {
    const StrikeArea& r = w.areas.front();
    const Vec3 f = forward_of(r.yaw);
    m.pos = settle({r.x + f.x * r.range, m.pos.y, r.z + f.z * r.range}, kMobBodyRadius);
    m.path.clear();
    m.path_next = 0;
    m.changed_tick = tick_;
  }
  for (const EntityId id : hit) {
    const MobEntity* still = find_mob(mid);
    if (!still || !still->alive()) return;
    if (PlayerEntity* p = find(id)) mob_cast(m, *a, *p, sink, part);
    else if (MobEntity* c = find_mob(id)) mob_cast_pet(m, *a, *c, sink, part);
  }
}

MobEntity* Zone::support_target(const MobEntity& m, const AbilityDef& a, const MobSpecial& s) {
  const bool heals = a.has(EffectType::Heal) || a.has(EffectType::Hot);
  const bool instant = a.has(EffectType::Heal);
  const float below = s.below > 0.0f ? s.below : 1.0f;
  // What it would leave on the ally: one the stacking rules refuse (a stronger effect of its group) is no
  // help, unless the spell also heals at once.
  const ActiveBuff probe = build_buff(a, m.def->level, m.id, 0, m.def->name, tick_, 1.0f / dt_, rules_.spells);
  const bool lasting = has_lasting_part(probe);
  MobEntity* best = nullptr;
  float best_frac = 2.0f;
  scratch_dead_.clear();
  grid_.query(m.pos.x, m.pos.z, s.range, scratch_dead_);
  for (const EntityId id : scratch_dead_) {
    MobEntity* o = find_mob(id);
    // Allies: the caster itself, or a mob of its faction in a fight of its own (not a pet or a charmed mob).
    if (!o || !o->alive() || o->is_pet() || o->def->faction != m.def->faction) continue;
    if (o->id != m.id && o->threat.entries().empty()) continue;
    if (horizontal_distance(o->pos, m.pos) > s.range) continue;
    if (o->id != m.id && !collision_.segment_clear(m.pos, o->pos)) continue;
    // An effect it already carries from this spell is not cast again.
    if (std::any_of(o->buffs.begin(), o->buffs.end(), [&](const ActiveBuff& b) { return b.ability_id == a.id; })) continue;
    if (lasting && !instant) {
      const StackAction fit = decide_stacking(o->buffs, probe, rules_.spells.buff_slots, rules_.spells.debuff_slots).action;
      if (fit != StackAction::Add && fit != StackAction::Replace) continue;
    }
    const float frac = static_cast<float>(o->hp) / static_cast<float>(std::max(1, o->stats.max_hp));
    if (heals && frac >= below) continue;
    // A heal goes to the most hurt; a buff to the first who lacks it (the caster before the rest).
    const float rank = heals ? frac : (o->id == m.id ? -1.0f : 0.0f);
    if (rank < best_frac) {
      best_frac = rank;
      best = o;
    }
  }
  return best;
}

void Zone::mob_support(MobEntity& m, const AbilityDef& a, MobEntity& ally, ZoneSink& sink) {
  const EntityId aid = ally.id;
  for (const auto& e : a.effects) {
    if (e.type != EffectType::Heal) continue;
    const int healed = std::min(ally.stats.max_hp - ally.hp, std::max(1, effect_amount(e, m.def->level)));
    if (healed <= 0) continue;
    ally.hp += healed;
    ally.changed_tick = tick_;
    combat_event(ally.pos, m.id, aid, CombatKind::Heal, static_cast<std::uint32_t>(healed), a.name, sink, a.resist);
  }
  ActiveBuff probe = build_buff(a, m.def->level, 0, 0, "", tick_, 1.0f / dt_, rules_.spells);
  if (!has_lasting_part(probe)) return;
  const StackAction act = force_effect(aid, a, m.def->level, sink, m.id, m.def->name);
  if (act == StackAction::Add || act == StackAction::Replace) {
    const std::uint32_t ms = static_cast<std::uint32_t>(std::lround(a.lasting_seconds() * 1000.0f));
    combat_event(ally.pos, m.id, aid, CombatKind::Buff, ms, a.name, sink, a.resist);
  }
}

// Phase 61: whether a special of its blows may be used at the stage it is in (one that came with the stage waits a moment).
// Asked before each: the blow, or the one before it at somebody else, may have run into a shield that hurt it.
bool Zone::on_hit_ready(MobEntity& m, std::size_t special, ZoneSink& sink) {
  advance_stage(m, sink);
  const MobSpecial& s = m.def->specials[special];
  return s.on_at(m.lowest) && (s.from >= 1.0f || special >= m.special_ready.size() || tick_ >= m.special_ready[special]);
}

void Zone::mob_on_hit(MobEntity& m, PlayerEntity& p, ZoneSink& sink) {
  const EntityId pid = p.id;
  for (std::size_t i = 0; i < m.def->specials.size(); ++i) {
    const MobSpecial& s = m.def->specials[i];
    if (!m.alive() || m.down_until != 0 || !find(pid) || p.dead) return;  // (Phase 85: a shield may have laid it low)
    if (!on_hit_ready(m, i, sink)) continue;
    if (s.type == MobSpecialType::Proc && rng_.chance(s.chance)) {
      if (const AbilityDef* a = content_.find_mob_spell(s.effect)) {
        mob_say(m, s.message, sink);
        mob_cast(m, *a, p, sink, 1.0f, s.stacks);
      }
    } else if (s.type == MobSpecialType::Rampage && rng_.chance(s.chance)) {
      mob_rampage(m, pid, s.message, sink);
    }
  }
}

// Phase 20 (audit H10): the same on a pet's hit, so tanking a boss with a pet dodges none of its mechanics.
void Zone::mob_on_hit_pet(MobEntity& m, MobEntity& pet, ZoneSink& sink) {
  const EntityId pid = pet.id;  // `pet` may be gone after a proc: looked up again each time
  for (std::size_t i = 0; i < m.def->specials.size(); ++i) {
    const MobSpecial& s = m.def->specials[i];
    MobEntity* still = find_mob(pid);
    if (!m.alive() || m.down_until != 0 || !still || !still->alive() || !still->is_pet()) return;
    if (!on_hit_ready(m, i, sink)) continue;
    if (s.type == MobSpecialType::Proc && rng_.chance(s.chance)) {
      if (const AbilityDef* a = content_.find_mob_spell(s.effect)) {
        mob_say(m, s.message, sink);
        mob_cast_pet(m, *a, *still, sink, 1.0f, s.stacks);
      }
    } else if (s.type == MobSpecialType::Rampage && rng_.chance(s.chance)) {
      mob_rampage(m, pid, s.message, sink);
    }
  }
}

bool Zone::mob_rampage(MobEntity& m, EntityId except, const std::string& message, ZoneSink& sink) {
  // Another foe on its hate list, in reach and in sight (no swing through a wall): a player or a pet.
  const float r = reach(m);
  std::vector<EntityId> foes;
  for (const auto& entry : m.threat.entries())
    if (entry.id != except) foes.push_back(entry.id);
  for (const EntityId id : foes) {
    if (PlayerEntity* other = find(id)) {
      if (other->dead || horizontal_distance(other->pos, m.pos) > r || !collision_.segment_clear(m.pos, other->pos)) continue;
      mob_say(m, message.empty() ? "goes on a rampage!" : message, sink);
      mob_swing(m, *other, sink, true);
      return true;
    }
    if (MobEntity* pet = find_mob(id); pet && pet->alive() && pet->is_pet() && horizontal_distance(pet->pos, m.pos) <= r &&
                                       collision_.segment_clear(m.pos, pet->pos)) {
      mob_say(m, message.empty() ? "goes on a rampage!" : message, sink);
      mob_swing_pet(m, *pet, sink, true);
      return true;
    }
  }
  return false;
}

// Phase 20 (audit H10): a mob's spell on a pet: resisted against the pet's resists, its damage dealt to the
// pet, and its lasting part (a DoT, root, snare, stun or fear) placed on the pet with the mob as caster.
void Zone::mob_cast_pet(MobEntity& m, const AbilityDef& a, MobEntity& pet, ZoneSink& sink, float part, int stacks) {
  if (!m.alive() || !pet.alive() || !pet.is_pet()) return;
  const bool deals = a.has(EffectType::Damage);
  const float chance = resist_chance(a.resist, mob_resist(pet, a.resist), m.def->level, pet.def->level, rules_.spells);
  const ResistRoll roll = roll_resist(chance, deals, rules_.spells, rng_);
  if (roll.resisted) {
    combat_event(pet.pos, m.id, pet.id, CombatKind::Resist, 0, a.name, sink, a.resist);
    return;
  }
  const EntityId pid = pet.id;
  const EntityId mid = m.id;
  for (const auto& e : a.effects) {
    if (e.type != EffectType::Damage) continue;
    const int dmg = std::max(1, static_cast<int>(std::lround(static_cast<float>(effect_amount(e, m.def->level)) * m.stats.spells * roll.fraction * part)));
    combat_event(pet.pos, mid, pid, CombatKind::SpellHit, static_cast<std::uint32_t>(dmg), a.name, sink, a.resist);
    if (MobEntity* still = find_mob(pid); still && still->alive()) damage_pet(*still, dmg, mid, sink);
    const MobEntity* still = find_mob(pid);
    if (!still || !still->alive() || !m.alive()) return;
  }
  MobEntity* now = find_mob(pid);
  if (!now || !now->alive()) return;
  const int pet_level = now->def->level;
  // Phase 20 (PR #14 review): a stun lands as a player's stun on a mob does (see mob_cast): stun
  // immunity and the level cap hold, and a short stun never cuts a long one.
  for (const auto& e : a.effects) {
    if (e.type != EffectType::Stun) continue;
    if (now->def->stun_immune || (e.max_target_level > 0 && pet_level > e.max_target_level)) {
      combat_event(now->pos, mid, pid, CombatKind::StunFail, 0, a.name, sink, a.resist);
      continue;
    }
    now->stunned_until = std::max(now->stunned_until, tick_ + ticks(e.duration));
    now->swing_ready_tick = std::max(now->swing_ready_tick, now->stunned_until);
    now->changed_tick = tick_;
    combat_event(now->pos, mid, pid, CombatKind::Stun, stun_ms(now->stunned_until - tick_, dt_), a.name, sink, a.resist);
  }
  const auto capped = [&](const EffectDef& e) { return is_lasting(e.type) && e.max_target_level > 0 && pet_level > e.max_target_level; };
  std::optional<AbilityDef> eligible;
  if (std::any_of(a.effects.begin(), a.effects.end(), capped)) {
    eligible = a;
    std::erase_if(eligible->effects, capped);
  }
  if (const float times = m.stats.spells * part; times != 1.0f && a.has(EffectType::Dot)) {
    if (!eligible) eligible = a;
    scale_dots(*eligible, times);
  }
  const AbilityDef& lasting = eligible ? *eligible : a;
  ActiveBuff probe = build_buff(lasting, m.def->level, 0, 0, "", tick_, 1.0f / dt_, rules_.spells);
  if (!has_lasting_part(probe)) return;
  const StackAction act = force_effect(pid, lasting, m.def->level, sink, mid, m.def->name, stacks);
  if (act != StackAction::Add && act != StackAction::Replace) return;
  CombatKind kind = CombatKind::Debuff;
  if (lasting.has(EffectType::Root)) kind = CombatKind::Root;
  else if (lasting.has(EffectType::Fear)) kind = CombatKind::Fear;
  else if (lasting.has(EffectType::Snare)) kind = CombatKind::Snare;
  const std::uint32_t ms = static_cast<std::uint32_t>(std::lround(lasting.lasting_seconds() * 1000.0f));
  combat_event(now->pos, mid, pid, kind, ms, a.name, sink, a.resist);
}

}  // namespace ef::game
