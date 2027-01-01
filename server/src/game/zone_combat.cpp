// Zone combat: targeting, auto-attack, abilities, damage, death, experience, regeneration, and
// skill-ups. The math itself lives in rules.cpp; this file applies it to entities.
#include <algorithm>
#include <cmath>

#include "game/zone.hpp"

namespace ef::game {

namespace {

CombatKind swing_kind(SwingResult r) {
  switch (r) {
    case SwingResult::Miss: return CombatKind::Miss;
    case SwingResult::Hit: return CombatKind::Hit;
    case SwingResult::Crit: return CombatKind::Crit;
    case SwingResult::Dodge: return CombatKind::Dodge;
    case SwingResult::Parry: return CombatKind::Parry;
    case SwingResult::Riposte: return CombatKind::Riposte;
  }
  return CombatKind::Miss;
}

std::uint32_t ms(std::uint32_t ticks, float dt) { return static_cast<std::uint32_t>(std::lround(static_cast<double>(ticks) * static_cast<double>(dt) * 1000.0)); }

std::uint8_t pct(int hp, int max_hp) {
  if (max_hp <= 0 || hp <= 0) return 0;
  return static_cast<std::uint8_t>(std::clamp((hp * 100 + max_hp - 1) / max_hp, 1, 100));
}

}  // namespace

// ---------------------------------------------------------------- helpers

// Melee reach grows with the mob's body (its model's collision radius, scaled with the mob).
float Zone::reach(const MobEntity& m) const { return rules_.combat.melee_range + m.def->collision_radius * m.def->scale; }

bool Zone::facing_ok(const PlayerEntity& p, const Vec3& target) const {
  return !p.moving || is_facing(p.pos, p.yaw, target, rules_.combat.facing_arc_degrees);
}

bool Zone::in_combat(const PlayerEntity& p) const {
  return p.ever_in_combat && tick_ - p.last_combat_tick <= ticks(rules_.combat.in_combat_seconds);
}

void Zone::mark_combat(PlayerEntity& p) {
  p.last_combat_tick = tick_;
  p.ever_in_combat = true;
}

void Zone::stand(PlayerEntity& p) {
  if (!p.sitting) return;
  p.sitting = false;
  p.changed_tick = tick_;
}

void Zone::combat_event(const Vec3& where, EntityId source, EntityId target, CombatKind kind, std::uint32_t amount,
                        std::string_view ability, ZoneSink& sink, ResistType school) {
  broadcast(where, proto::CombatEvent{source, target, static_cast<std::uint8_t>(kind), amount, std::string(ability), static_cast<std::uint8_t>(school)}, sink);
}

void Zone::combat_text(PlayerEntity& p, const std::string& text, ZoneSink& sink) {
  send(sink, p, proto::ChatMessage{kChatCombat, "", text});
}

std::uint32_t Zone::cooldown_ready(const PlayerEntity& p, std::string_view ability) const {
  for (const auto& [id, t] : p.cooldowns)
    if (id == ability) return t;
  return 0;
}

void Zone::set_cooldown(PlayerEntity& p, std::string_view ability, std::uint32_t ready) {
  for (auto& [id, t] : p.cooldowns)
    if (id == ability) {
      t = ready;
      return;
    }
  p.cooldowns.emplace_back(std::string(ability), ready);
}

void Zone::drop_from_threat(EntityId player) {
  for (auto& [id, m] : mobs_) {
    m.threat.remove(player);
    if (m.is_pet() && m.pet_target == player) m.pet_target = 0;
  }
}

void Zone::call_assist(MobEntity& m, EntityId target) {
  scratch_near_.clear();
  grid_.query(m.pos.x, m.pos.z, 100.0f, scratch_near_);
  for (EntityId id : scratch_near_) {
    if (id == m.id) continue;
    MobEntity* o = find_mob(id);
    if (!o || !o->alive() || o->is_pet() || !o->def->assist || o->def->faction != m.def->faction) continue;
    if (o->state != AiState::Idle && o->state != AiState::Wander) continue;
    if (off_duty(*o)) continue;  // Phase 37: on its way home at the end of its hours (or frightened), it keeps going
    if (horizontal_distance(o->pos, m.pos) > o->def->assist_radius) continue;
    if (!collision_.segment_clear(o->pos, m.pos)) continue;  // Phase 18: allies call for help, not through walls
    o->threat.add(target, 1.0);
    set_mob_state(*o, AiState::Chase);
    o->last_melee_tick = tick_;
  }
}

double Zone::scaled_threat(const PlayerEntity& p, double threat) const {
  return threat * threat_scale(p.class_def ? p.class_def->combat.threat_mult : 1.0f, p.buff_total(BuffStat::ThreatPct));
}

void Zone::engage(MobEntity& m, PlayerEntity& p, double threat, ZoneSink& /*sink*/) {
  if (!m.alive() || m.state == AiState::Leash || m.is_pet()) return;
  mark_combat(p);
  engage_id(m, p.id, scaled_threat(p, threat));
}

void Zone::engage_id(MobEntity& m, EntityId id, double threat) {
  if (!m.alive() || m.state == AiState::Leash || m.is_pet() || m.def->civilian) return;  // Phase 36: townsfolk never fight
  const bool was_calm = m.state == AiState::Idle || m.state == AiState::Wander;
  m.threat.add(id, std::max(threat, 0.01));
  if (m.def->practice) m.changed_tick = tick_;  // Phase 78: a miss, too, is somebody still at it (practice_rest)
  if (m.inert()) return;  // Phase 65: known to be fought (companions and pets go by that), it does nothing
  m.forgot = false;
  if (was_calm) {
    set_mob_state(m, AiState::Chase);
    m.last_melee_tick = tick_;
    call_assist(m, id);
    // Group-aware threat: a mob that turns on a group member notices the members standing with them, so
    // it goes for the next one when its target falls instead of walking home.
    // Phase 62: and hired companions, whoever of them it turned on.
    const PlayerEntity* p = find(id);
    if (!p)
      if (const MobEntity* c = find_mob(id); c && c->companion) p = find(c->owner);
    if (p && (group_of(*p) || !p->companions.empty())) {
      const float radius = std::max(m.def->aggro_radius, 30.0f);
      std::vector<EntityId> companions;
      for (PlayerEntity* o : allies_here(*p, m.pos, radius, true)) {
        add_companions(*o, companions);
        if (o->id != id && !o->dead && horizontal_distance(o->pos, m.pos) <= radius && !o->stealthed() && !m.threat.contains(o->id) && !guard_spares(m, *o) && !event_spares(m, *o)) {
          m.threat.add(o->id, 0.01);
          mark_combat(*o);
        }
      }
      for (const EntityId c : companions)
        if (c != id && horizontal_distance(find_mob(c)->pos, m.pos) <= radius && !m.threat.contains(c)) m.threat.add(c, 0.01);
    }
  }
}

// A damage shield burns a melee attacker that landed a hit. The defender (a player, or a pet on its
// owner's behalf) gets the credit and the threat.
void Zone::reflect_damage_shield(MobEntity& attacker, EntityId defender, int shield, ZoneSink& sink) {
  if (shield <= 0 || !attacker.alive()) return;
  if (PlayerEntity* p = find(defender)) {
    combat_event(attacker.pos, p->id, attacker.id, CombatKind::DamageShield, static_cast<std::uint32_t>(shield), "", sink);
    damage_mob(attacker, *p, shield, 0.0, sink, true);
    return;
  }
  MobEntity* pet = find_mob(defender);
  if (!pet || !pet->is_pet()) return;
  PlayerEntity* owner = find(pet->owner);
  if (!owner) return;
  combat_event(attacker.pos, pet->id, attacker.id, CombatKind::DamageShield, static_cast<std::uint32_t>(shield), "", sink);
  damage_mob(attacker, *owner, shield, 0.0, sink, true, pet);
}

// ---------------------------------------------------------------- skills

void Zone::unlock_skills(PlayerEntity& p) {
  for (const auto& [sid, cap] : p.class_def->skills) {
    if (skill_cap(cap, p.level) <= 0) continue;
    const bool have = std::any_of(p.skills.begin(), p.skills.end(), [&](const SkillState& s) { return s.id == sid; });
    if (!have) p.skills.push_back({sid, 1});
  }
}

void Zone::send_skills(PlayerEntity& p, ZoneSink& sink) {
  proto::SkillValues msg;
  msg.announce = false;
  for (const auto& s : p.skills) {
    const SkillCap* cap = p.class_def->skill(s.id);
    const int c = cap ? skill_cap(*cap, p.level) : 0;
    if (c <= 0) continue;
    const SkillDef* def = content_.find_skill(s.id);
    msg.skills.push_back({s.id, def ? def->name : s.id, static_cast<std::uint16_t>(std::clamp(s.value, 0, 65535)),
                          static_cast<std::uint16_t>(std::clamp(c, 0, 65535))});
  }
  send(sink, p, msg);
}

void Zone::try_skill_up(PlayerEntity& p, std::string_view skill, ZoneSink& sink, EntityId at) {
  const SkillCap* cap = p.class_def->skill(skill);
  if (!cap) return;
  const int c = skill_cap(*cap, p.level);
  // Phase 78: straw teaches the first of it and no more, however long one stands there.
  constexpr int kPracticeCap = 15;
  const MobEntity* t = at != 0 ? find_mob(at) : nullptr;
  const int teaches = t && t->def->practice ? std::min(c, kPracticeCap) : c;
  if (teaches <= 0) return;
  for (auto& s : p.skills) {
    if (s.id != skill) continue;
    if (!rng_.chance(skill_up_chance(s.value, teaches, rules_.combat))) return;
    ++s.value;
    const SkillDef* def = content_.find_skill(s.id);
    proto::SkillValues msg;
    msg.announce = true;
    msg.skills.push_back({s.id, def ? def->name : s.id, static_cast<std::uint16_t>(std::clamp(s.value, 0, 65535)),
                          static_cast<std::uint16_t>(std::clamp(c, 0, 65535))});
    send(sink, p, msg);
    return;
  }
}

// ---------------------------------------------------------------- inventory and target info

void Zone::send_inventory(PlayerEntity& p, ZoneSink& sink) {
  p.inv_dirty = false;
  proto::Inventory inv;
  inv.coin = p.coin;
  inv.bank_coin = p.bank_coin;
  inv.bank_slots = static_cast<std::uint8_t>(std::clamp(rules_.economy.bank_slots, 1, 16));
  p.inv.for_each([&](SlotCode code, const ItemStackState& s) {
    if (inv.items.size() >= 600) return;
    const std::uint32_t left = s.expires_tick > tick_ ? s.expires_tick - tick_ : 0;
    inv.items.push_back({code, s.item_id, static_cast<std::uint16_t>(std::clamp(s.count, 0, 65535)),
                         s.expires_tick == 0 ? 0u : std::max<std::uint32_t>(1, ms(left, dt_))});
  });
  send(sink, p, inv);
}

void Zone::send_target_info(PlayerEntity& p, ZoneSink& sink) {
  proto::TargetInfo t;
  t.entity_id = p.target;
  t.regard = kNoRegard;
  if (p.target == p.id) {
    t.con = static_cast<std::uint8_t>(Con::White);
    t.level = static_cast<std::uint8_t>(p.level);
    t.hp_pct = pct(p.hp, p.stats.max_hp);
    t.name = p.name;
  } else if (const MobEntity* m = find_mob(p.target); m && m->alive()) {
    t.con = static_cast<std::uint8_t>(m->is_pet() || m->def->civilian ? Con::White : con_color(p.level, m->def->level, rules_.con));
    t.level = static_cast<std::uint8_t>(m->def->level);
    t.hp_pct = pct(m->hp, m->stats.max_hp);
    t.name = m->def->name;
    if (const FactionDef* fd = m->is_pet() ? nullptr : content_.find_faction(m->def->faction)) {
      t.regard = static_cast<std::uint8_t>(regard(p, fd->id));
      t.faction = fd->name.substr(0, 48);
    }
  } else if (const PlayerEntity* o = find(p.target)) {
    t.con = static_cast<std::uint8_t>(con_color(p.level, o->level, rules_.con));
    t.level = static_cast<std::uint8_t>(o->level);
    t.hp_pct = pct(o->hp, o->stats.max_hp);
    t.name = o->name;
  } else if (const CorpseEntity* c = find_corpse(p.target)) {
    t.con = static_cast<std::uint8_t>(Con::Grey);
    t.level = static_cast<std::uint8_t>(std::clamp(c->level, 1, 255));
    t.hp_pct = 0;
    t.name = c->name;
  } else if (const NpcEntity* n = find_npc(p.target)) {
    t.con = static_cast<std::uint8_t>(Con::White);
    t.level = static_cast<std::uint8_t>(std::clamp(n->def->level, 1, 255));
    t.hp_pct = 100;
    t.name = n->def->name;
    if (const FactionDef* fd = content_.find_faction(n->def->faction)) {
      t.regard = static_cast<std::uint8_t>(regard(p, fd->id));
      t.faction = fd->name.substr(0, 48);
    }
  } else {
    p.target = 0;
    t.entity_id = 0;
  }
  send(sink, p, t);
}

// ---------------------------------------------------------------- intents

void Zone::set_target(EntityId player, EntityId target, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return;
  // Only things the client can see (or yourself) are targetable.
  const bool visible = target == 0 || target == p->id || std::binary_search(p->known.begin(), p->known.end(), target);
  p->target = visible ? target : 0;
  send_target_info(*p, sink);
  if (p->target != 0 && (find(p->target) || find_mob(p->target))) send_buff_list(*p, p->target, sink);
}

void Zone::consider(EntityId player, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return;
  if (const MobEntity* m = hostile_mob(p->target); m && !m->inert()) quest_on_act(*p, act::kConsider, sink);
}

void Zone::set_auto_attack(EntityId player, bool enabled, ZoneSink& sink, bool ranged) {
  PlayerEntity* p = find(player);
  if (!p) return;
  bool& mode = ranged ? p->auto_fire : p->auto_attack;
  const char* name = ranged ? "Ranged attack" : "Auto attack";
  if (!enabled) {
    if (mode) combat_text(*p, std::string(name) + " is off.", sink);
    mode = false;
    return;
  }
  if (p->dead) return;
  const MobEntity* m = hostile_mob(p->target);
  if (!m) {
    combat_text(*p, p->target == 0 ? "You need a target to attack." : "You can't attack that.", sink);
    mode = false;
    return;
  }
  if (ranged) {  // Phase 17: a bow with arrows that fit it, or a thrown weapon
    const RangedWeapon w = ranged_weapon(p->inv, *p->class_def, content_);
    if (const std::string why = ranged_problem(*p, w); !why.empty()) {
      combat_text(*p, why, sink);
      p->auto_fire = false;
      return;
    }
  }
  stand(*p);
  if (p->feigned) stand_from_feign(*p, sink);
  if (!mode) combat_text(*p, std::string(name) + " is on.", sink);
  stop_attacks(*p);  // the other one stops
  // One attack clock: switching modes waits out the delay of the last swing or shot, so alternating
  // between melee and ranged never adds attacks.
  // Remaining delays, not raw ticks, so a deadline from before the tick counter wrapped counts as due.
  // A signed difference: a deadline in the past (even before a wrap) is due; 0 means never attacked.
  const auto remaining = [this](std::uint32_t ready_at) {
    if (ready_at == 0) return 0u;
    const auto left = static_cast<std::int32_t>(ready_at - tick_);
    return left > 0 ? static_cast<std::uint32_t>(left) : 0u;
  };
  const std::uint32_t ready = tick_ + std::max(remaining(p->swing_ready_tick), remaining(p->fire_ready_tick));
  p->swing_ready_tick = p->fire_ready_tick = ready;
  mode = true;
}

std::string Zone::ranged_problem(const PlayerEntity& p, const RangedWeapon& w) const {
  if (!w.item) return "You need a bow or a thrown weapon in your ranged slot for a ranged attack.";
  switch (check_ammo(p.inv, content_, w.item->weapon)) {
    case AmmoCheck::Ok:
      return "";
    case AmmoCheck::NoWeapon:
      return "You need a bow or a thrown weapon in your ranged slot for a ranged attack.";
    case AmmoCheck::NoAmmo:
      return "You need arrows in your ammo slot to shoot your " + w.item->name + ".";
    case AmmoCheck::WrongAmmo:
      return "Those are not arrows: put arrows in your ammo slot to shoot your " + w.item->name + ".";
  }
  return "";
}

void Zone::set_sitting(EntityId player, bool sitting, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p || p->dead || p->sitting == sitting) return;
  p->sitting = sitting;
  if (sitting) {
    stop_attacks(*p);
    // Phase 19 (audit M13b): sitting down ends a cast and a song (no sitting regen while casting).
    if (p->cast.casting()) interrupt_cast(*p, CastResult::Interrupted, "You sit down and stop casting.", sink);
    if (p->song.active()) stop_song(*p, "You sit down and stop singing.", sink);
    dismount(*p, sink);  // at once, so standing before the next tick cannot keep the mount
    quest_on_act(*p, act::kSit, sink);  // Phase 78
  }
  p->changed_tick = tick_;
}

void Zone::ability_fail(PlayerEntity& p, const AbilityDef& a, const std::string& message, ZoneSink& sink) {
  const std::uint32_t cd = cooldown_ready(p, a.id);
  const std::uint32_t cd_left = cd > tick_ ? cd - tick_ : 0;
  const std::uint32_t gcd_left = a.gcd && p.gcd_until > tick_ ? p.gcd_until - tick_ : 0;
  send(sink, p, proto::AbilityResult{false, a.id, message, ms(cd_left, dt_), ms(gcd_left, dt_)});
}

void Zone::use_ability(EntityId player, std::string_view ability_id, EntityId target, ZoneSink& sink) {
  PlayerEntity* pp = find(player);
  if (!pp) return;
  PlayerEntity& p = *pp;
  const AbilityDef* a = content_.find_ability(ability_id);
  if (!a || a->class_id != p.class_id) {
    send(sink, p, proto::AbilityResult{false, std::string(ability_id), "You do not know that ability.", 0, 0});
    return;
  }
  if (a->passive()) return ability_fail(p, *a, a->name + " is passive; it works on its own.", sink);
  if (!can_act(p, *a, sink)) return;
  EntityId tid = 0;
  std::string why;
  if (!resolve_target(p, *a, target, tid, why, false)) return ability_fail(p, *a, why, sink);
  if (std::string w = weapon_problem(p, *a); !w.empty()) return ability_fail(p, *a, w, sink);
  if (a->facing) {
    const MobEntity* m = find_mob(tid);
    if (m && !facing_ok(p, m->pos)) return ability_fail(p, *a, "You must face your target to use " + a->name + ".", sink);
  }
  if (a->position == "behind") {
    const MobEntity* m = find_mob(tid);
    if (m && !is_behind(m->pos, m->yaw, p.pos, rules_.combat.behind_arc_degrees))
      return ability_fail(p, *a, "You must be behind your target to use " + a->name + ".", sink);
  }
  // Any action but feigning stands a feigning player up; acting against an enemy ends hiding.
  if (p.feigned && !a->has(EffectType::FeignDeath)) stand_from_feign(p, sink);
  if (!a->has(EffectType::Hide) && !a->has(EffectType::Sneak)) break_stealth(p, !a->beneficial(), sink);
  if (a->cast_time > 0.0f) {  // abilities with a cast time go through the cast bar (no gem)
    const std::uint32_t cast_ticks = ticks(a->cast_time);
    interrupt_work(p, sink);  // Phase 16: a cast begun stops a combine (even one cancelled before the next tick)
    p.cast = begin_cast(*a, tid, -1, tick_, cast_ticks, p.pos);
    stand(p);
    broadcast(p.pos, proto::CastStart{p.id, tid, a->id, a->name, ms(cast_ticks, dt_), static_cast<std::uint8_t>(a->resist)}, sink);
    return;
  }
  pay_and_lock(p, *a, tid, sink);
  if (!a->beneficial()) mark_combat(p);
  loose_ammo(p, *a, sink);
  resolve_ability(p, *a, tid, sink);
  if (PlayerEntity* still = find(player)) still->shot_ammo_damage = -1;
  const std::uint32_t gcd_ticks = a->gcd ? ticks(rules_.combat.gcd_seconds) : 0;
  send(sink, p, proto::AbilityResult{true, a->id, "", ms(ticks(a->cooldown), dt_), ms(gcd_ticks, dt_)});
}

std::string Zone::weapon_problem(const PlayerEntity& p, const AbilityDef& a) const {
  if (a.requires_weapon != "archery") return "";
  switch (check_ammo(p.inv, content_, a.requires_weapon)) {
    case AmmoCheck::Ok:
      return "";
    case AmmoCheck::NoWeapon:
      return "You need a bow in your ranged slot to use " + a.name + ".";
    case AmmoCheck::NoAmmo:
      return "You need arrows in your ammo slot to use " + a.name + ".";
    case AmmoCheck::WrongAmmo:
      return "Those are not arrows: put arrows in your ammo slot to use " + a.name + ".";
  }
  return "";
}

void Zone::loose_ammo(PlayerEntity& p, const AbilityDef& a, ZoneSink& sink) {
  if (a.requires_weapon != "archery") return;
  const ItemDef* ammo = worn(p, EquipSlot::Ammo);
  p.shot_ammo_damage = ammo ? ammo->damage : 0;  // the shot still flies with this arrow, even the last one
  spend_shot(p, EquipSlot::Ammo, ammo ? ammo->name : std::string("arrows"), sink);
}

int Zone::spend_shot(PlayerEntity& p, EquipSlot slot, const std::string& name, ZoneSink& sink) {
  const int left = spend_ammo(p.inv, slot);
  if (left < 0) return left;
  mark_inventory(p);
  const bool thrown = slot == EquipSlot::Ranged;
  if (left == 0) send(sink, p, proto::ChatMessage{kChatSystem, "", std::string(thrown ? "You have thrown your last " : "You have loosed your last ") + name + "."});
  else if (left == 10) send(sink, p, proto::ChatMessage{kChatSystem, "", "You have 10 " + name + " left."});
  if (thrown && left == 0) gear_changed(p, sink);  // the ranged slot is empty now (its stats and look go)
  return left;
}

void Zone::respawn(EntityId player, ZoneSink& sink) {
  PlayerEntity* pp = find(player);
  if (!pp || !pp->dead) return;
  PlayerEntity& p = *pp;
  p.dead = false;
  p.hp = p.stats.max_hp;
  p.mana = p.stats.max_mana;
  p.endurance = p.stats.max_endurance;
  p.hp_acc = p.mana_acc = p.end_acc = 0.0f;
  if (delve_) {  // Phase 66: at the foot of its stairs, while there is still something to be done here
    const bool lost = delve_->phase == DelvePhase::Lost;
    send(sink, p, proto::ChatMessage{kChatSystem, "", lost ? "You are carried back up." : "You wake at the foot of the stairs."});
    return move_player_to(p, lost ? delve_->setup.door : Destination{def_.id, delve_entrance(), 0.0f}, sink, "respawn");
  }
  Destination dest;
  if (!resolve_destination(p, "bind", dest)) dest = {def_.id, {def_.safe_spawn.x, def_.ground_at(def_.safe_spawn.x, def_.safe_spawn.z), def_.safe_spawn.z}, def_.safe_spawn.yaw};
  send(sink, p, proto::ChatMessage{kChatSystem, "", "You return to your bind point."});
  move_player_to(p, dest, sink, "respawn");
}

// ---------------------------------------------------------------- the combat round

void Zone::player_combat(PlayerEntity& p, ZoneSink& sink) {
  if (p.dead || !(p.auto_attack || p.auto_fire) || p.stunned_until > tick_) return;
  if (p.cast.casting() || (control_bits(p.buffs) & (kControlMez | kControlFear)) != 0) return;  // no swings while casting or held
  MobEntity* m = hostile_mob(p.target);
  if (!m) {
    stop_attacks(p);
    return;
  }
  if (p.auto_fire) return player_fire(p, *m, sink);
  if (tick_ < p.swing_ready_tick) return;
  if (horizontal_distance(p.pos, m->pos) > reach(*m)) {
    if (tick_ - p.range_warn_tick >= ticks(3.0f) || p.range_warn_tick == 0) {
      combat_text(p, "Your target is too far away, get closer!", sink);
      p.range_warn_tick = tick_;
    }
    return;
  }
  if (!collision_.segment_clear(p.pos, m->pos)) {  // Phase 18: no swings through a wall, however close
    if (tick_ - p.range_warn_tick >= ticks(3.0f) || p.range_warn_tick == 0) {
      combat_text(p, "You cannot see your target.", sink);
      p.range_warn_tick = tick_;
    }
    return;
  }
  if (!facing_ok(p, m->pos)) {  // Phase 21: no swings at what is behind you as you run
    if (tick_ - p.range_warn_tick >= ticks(3.0f) || p.range_warn_tick == 0) {
      combat_text(p, "You must face your target.", sink);
      p.range_warn_tick = tick_;
    }
    return;
  }
  stand(p);
  if (p.feigned) stand_from_feign(p, sink);
  break_stealth(p, true, sink);
  const float buff_speed = p.buff_total(BuffStat::AttackSpeedPct);
  p.swing_ready_tick = tick_ + std::max<std::uint32_t>(1, ticks(swing_delay(p.stats.weapon_delay, p.stats.haste, buff_speed)));
  const EntityId mid = m->id;
  const ItemDef* main_weapon = worn(p, EquipSlot::Primary);
  player_swing(p, *m, sink, false, 1.0f, main_weapon);
  const int da = p.skill("double_attack");
  if (da > 0 && hostile_mob(mid) && !p.dead) {
    try_skill_up(p, "double_attack", sink, mid);
    if (rng_.chance(double_attack_chance(da, rules_.combat))) player_swing(p, *m, sink, false, 1.0f, main_weapon);
  }
  // Dual wield: the off-hand weapon (or a second fist) swings too, for its share of a main-hand hit.
  const int dw = p.skill("dual_wield");
  if (dw > 0 && p.stats.offhand_damage > 0.0f && hostile_mob(mid) && !p.dead) {
    try_skill_up(p, "dual_wield", sink, mid);
    if (rng_.chance(dual_wield_chance(dw, rules_.combat))) {
      const float share = rules_.combat.offhand_damage_mult * p.stats.offhand_damage / std::max(1.0f, p.stats.weapon_damage);
      player_swing(p, *m, sink, false, share, worn(p, EquipSlot::Secondary));
    }
  }
}

void Zone::player_fire(PlayerEntity& p, MobEntity& m, ZoneSink& sink) {
  if (tick_ < p.fire_ready_tick) return;
  const RangedWeapon w = ranged_weapon(p.inv, *p.class_def, content_);
  if (const std::string why = ranged_problem(p, w); !why.empty()) {
    combat_text(p, why + " Ranged attack is off.", sink);
    p.auto_fire = false;
    return;
  }
  auto warn = [&](const char* text) {
    if (p.fire_warn_tick == 0 || tick_ - p.fire_warn_tick >= ticks(3.0f)) {
      combat_text(p, text, sink);
      p.fire_warn_tick = tick_;
    }
  };
  if (horizontal_distance(p.pos, m.pos) > w.range) return warn("Your target is out of range.");
  if (!collision_.segment_clear(p.pos, m.pos)) return warn("You cannot see your target.");
  if (!facing_ok(p, m.pos)) return warn("You must face your target.");
  stand(p);
  if (p.feigned) stand_from_feign(p, sink);
  break_stealth(p, true, sink);
  const float buff_speed = p.buff_total(BuffStat::AttackSpeedPct);
  p.fire_ready_tick = tick_ + std::max<std::uint32_t>(1, ticks(swing_delay(w.delay, p.stats.haste, buff_speed)));
  const std::string weapon_name = w.item->name;
  const ItemDef* weapon = w.item;
  const char* skill = w.thrown() ? "throwing" : "archery";
  // Read the shooter's stats first: throwing the last blade empties the ranged slot and drops its bonuses.
  const int dex = p.stats.stats.dex;
  const float crit = p.stats.crit_chance;
  // The shot flies with the arrow (or thrown weapon) it spends, even the last one.
  if (spend_shot(p, w.slot, w.ammo ? w.ammo->name : weapon_name, sink) == 0) {
    p.auto_fire = false;
    combat_text(p, "Ranged attack is off.", sink);
  }
  mark_combat(p);
  if (m.untouchable()) {
    combat_event(m.pos, p.id, m.id, CombatKind::Evade, 0, "", sink);
    return;
  }
  feat_pull(p, m, sink);  // Phase 79
  try_skill_up(p, skill, sink, m.id);
  const AttackerView a{p.level, p.skill(skill), ranged_hit_range(w.damage, dex, p.level),
                       crit + p.buff_total(BuffStat::CritChancePct) / 100.0f,
                       std::max(0.05f, 1.0f + p.buff_total(BuffStat::MeleeDamagePct) / 100.0f)};
  // Arrows and thrown blades cannot be dodged, parried or riposted: only the hit roll and armour count.
  const DefenderView d{m.def->level, m.stats.defense, mob_ac(m), 0, 0, 0, 1.0f};
  const SwingOutcome out = resolve_swing(a, d, rules_.combat, rng_);
  combat_event(m.pos, p.id, m.id, out.damage > 0 ? CombatKind::Shot : CombatKind::ShotMiss, static_cast<std::uint32_t>(out.damage), weapon_name, sink);
  if (out.damage <= 0) {
    engage(m, p, 1.0, sink);
    return;
  }
  const EntityId mid = m.id;
  damage_mob(m, p, out.damage, 0.0, sink);
  if (MobEntity* still = find_mob(mid); still && still->alive() && find(p.id)) try_proc(p, weapon, *still, sink);
}

void Zone::player_swing(PlayerEntity& p, MobEntity& m, ZoneSink& sink, bool counter, float weapon_mult, const ItemDef* weapon) {
  if (!m.alive() || p.dead || m.is_pet() || m.def->civilian) return;
  mark_combat(p);
  if (m.untouchable()) {
    combat_event(m.pos, p.id, m.id, CombatKind::Evade, 0, "", sink);
    return;
  }
  const int ed = p.skill("enhanced_damage");
  if (ed > 0) try_skill_up(p, "enhanced_damage", sink, m.id);
  const AttackerView a{p.level, p.skill("offense"), player_hit_range(p.stats, p.level),
                       p.stats.crit_chance + p.buff_total(BuffStat::CritChancePct) / 100.0f,
                       std::max(0.05f, (1.0f + p.buff_total(BuffStat::MeleeDamagePct) / 100.0f) * enhanced_damage_mult(ed, rules_.combat) * weapon_mult)};
  const int avoid = m.avoid_skill();
  // A counter-swing can be dodged or parried but not riposted again.
  const DefenderView d{m.def->level, m.stats.defense, mob_ac(m), avoid, avoid, counter ? 0 : avoid / 2, 1.0f};
  try_skill_up(p, "offense", sink, m.id);
  const SwingOutcome out = resolve_swing(a, d, rules_.combat, rng_);
  combat_event(m.pos, p.id, m.id, swing_kind(out.result), static_cast<std::uint32_t>(out.damage), "", sink);
  if (out.damage > 0) {
    const EntityId mid = m.id;
    damage_mob(m, p, out.damage, 0.0, sink);
    if (MobEntity* still = find_mob(mid); still && still->alive() && find(p.id)) try_proc(p, weapon, *still, sink);
    if (!find_mob(mid) || !m.alive()) return;
  } else {
    engage(m, p, 1.0, sink);
  }
  if (out.result == SwingResult::Riposte && !counter && m.alive() && m.stunned_until <= tick_ && m.windup.id == 0 &&
      (control_bits(m.buffs) & (kControlMez | kControlFear)) == 0)  // Phase 68
    mob_swing(m, p, sink, true);  // (Phase 60: nor does it strike back while it winds up)
}

void Zone::mob_swing(MobEntity& m, PlayerEntity& p, ZoneSink& sink, bool counter) {
  if (!m.alive() || m.down_until != 0 || p.dead) return;
  // Weakening debuffs (melee_damage_pct below 0) shrink the mob's hits.
  const AttackerView a{m.def->level, m.stats.offense, m.stats.hit, 0.0f,
                       std::max(0.1f, 1.0f + stat_total(m.buffs, BuffStat::MeleeDamagePct) / 100.0f) * (1.0f + m.enrage_pct / 100.0f)};
  const DefenderView d{p.level, p.skill("defense"), p.stats.ac, p.skill("dodge"), p.skill("parry"), counter ? 0 : p.skill("riposte"),
                       std::max(0.0f, 1.0f + p.buff_total(BuffStat::DamageTakenPct) / 100.0f)};
  try_skill_up(p, "defense", sink);
  for (const char* s : {"dodge", "parry", "riposte"})
    if (p.skill(s) > 0) try_skill_up(p, s, sink);
  const SwingOutcome out = resolve_swing(a, d, rules_.combat, rng_);
  mark_combat(p);
  stand(p);
  combat_event(p.pos, m.id, p.id, swing_kind(out.result), static_cast<std::uint32_t>(out.damage), "", sink);
  const EntityId mid = m.id;
  if (out.damage > 0) {
    const int shield = static_cast<int>(std::lround(p.buff_total(BuffStat::DamageShield)));
    damage_player(p, out.damage, m.id, m.def->name, sink);
    MobEntity* still = find_mob(mid);
    if (shield > 0 && still && still->alive() && find(p.id)) reflect_damage_shield(*still, p.id, shield, sink);
    if (!still || !still->alive()) return;
    if (!counter && !still->def->specials.empty() && find(p.id) && !p.dead) {
      mob_on_hit(*still, p, sink);
      if (!find_mob(mid) || !find_mob(mid)->alive()) return;
    }
  }
  // The counter needs a player free to swing: not dead, stunned, casting, mesmerized, or afraid.
  if (out.result == SwingResult::Riposte && !counter && !p.dead && p.stunned_until <= tick_ && !p.cast.casting() &&
      (control_bits(p.buffs) & (kControlMez | kControlFear)) == 0)
    player_swing(p, m, sink, true);
}

void Zone::damage_mob(MobEntity& m, PlayerEntity& attacker, int damage, double bonus_threat, ZoneSink& sink, bool direct,
                      MobEntity* via_pet) {
  if (!m.alive() || damage <= 0) return;
  if (m.untouchable()) return;  // Phase 68: on its way home nothing hurts it (a lasting spell still on it neither)
  if (m.is_pet() || m.def->civilian) return;  // players and their pets never hurt pets (Phase 36: nor townsfolk)
  if (damage < m.hp) on_mob_damaged(m, direct, sink);  // damage breaks mez (and sometimes root; Phase 79: what kills it breaks nothing)
  // Loot and XP rights count only the HP actually removed, so an overkill finishing blow
  // cannot outweigh the player who did the real work.
  const int credited = std::min(damage, m.hp);
  m.hp -= damage;
  m.hurt_to = std::min(m.hurt_to, m.hp);  // Phase 61 (its helpers may have healed it before it next thinks)
  m.changed_tick = tick_;
  auto it = std::find_if(m.damage_by.begin(), m.damage_by.end(), [&](const auto& e) { return e.first == attacker.char_id; });
  if (it != m.damage_by.end()) it->second += credited;
  else m.damage_by.emplace_back(attacker.char_id, credited);
  if (event_foe(m.event_role)) event_note_dealt(attacker, m, credited);  // Phase 65
  if (via_pet) {
    m.note(attacker.char_id, via_pet->companion ? MobEntity::kMateAtIt : MobEntity::kPetAtIt);  // Phase 79
    mark_combat(attacker);
    engage_id(m, via_pet->id, (static_cast<double>(damage) + bonus_threat) * pet_threat_mult(*via_pet));
    if (via_pet->pet_target == 0) via_pet->pet_target = m.id;
  } else {
    m.note(attacker.char_id, MobEntity::kStruckIt);  // Phase 80
    engage(m, attacker, static_cast<double>(damage) + bonus_threat, sink);
  }
  if (m.hp <= 0) kill_mob(m, &attacker, sink);
}

void Zone::damage_player(PlayerEntity& p, int damage, EntityId source, const std::string& source_name, ZoneSink& sink) {
  if (p.dead || damage <= 0) return;
  event_note_taken(p, p.event_hurt, source, std::min(damage, p.hp));  // Phase 65
  if (MobEntity* by = find_mob(source)) by->note(p.char_id, MobEntity::kHurtThem);  // Phase 79
  p.hp -= damage;
  p.changed_tick = tick_;
  if (p.feats) feat_sank(p);  // Phase 84
  // Damage breaks mez on players too (only the mez line; the rest of that spell stays).
  bool woke = false;
  for (auto& b : p.buffs) woke |= strip_control(b, kControlMez);
  if (woke) {
    std::erase_if(p.buffs, [](const ActiveBuff& b) { return !has_lasting_part(b); });
    p.buffs_dirty = true;
    refresh_stats(p);
  }
  if (p.hp <= 0) {
    kill_player(p, source, source_name, sink);
    return;
  }
  // A hit while casting needs a concentration check (channeling improves it).
  if (p.cast.casting()) {
    try_skill_up(p, "channeling", sink);
    if (rng_.chance(concentration_chance(p.skill("channeling"), damage, p.stats.max_hp, rules_.spells)))
      combat_text(p, "You keep your concentration.", sink);
    else
      interrupt_cast(p, CastResult::Interrupted, "Your spell is interrupted.", sink);
  }
}

void Zone::kill_mob(MobEntity& m, PlayerEntity* killer, ZoneSink& sink) {
  if (bond_holds(m, sink)) return;  // Phase 85
  const MobEntity* twin = bound_to(m);
  const EntityId falls_too = twin && twin->down_until != 0 ? twin->id : 0;
  const EntityId by = killer ? killer->id : 0;
  m.down_until = 0;
  if (m.is_pet() && !m.charmed) return kill_pet(m, sink);
  if (m.is_pet()) {
    // A charmed mob that dies stays dead like any other (its charmer gets no experience for it).
    if (PlayerEntity* owner = find(m.owner); owner && owner->pet == m.id) {
      owner->pet = 0;
      send_pet_status(*owner, sink, true);
    }
    m.owner = 0;
    m.owner_char = 0;
    m.charmed = false;
    m.pet_target = 0;
    killer = nullptr;
    m.forget_hurts();
  }
  for (auto& [oid, o] : mobs_) {
    o.threat.remove(m.id);
    if (o.is_pet() && o.pet_target == m.id) o.pet_target = 0;
  }
  if (!m.adds.empty()) dismiss_adds(m, sink);  // with the boss dead, its helpers flee
  stop_strike(m, sink);
  if (event_foe(m.event_role)) event_on_death(m);  // Phase 65
  if (m.delve_role != DelveRole::None) delve_on_death(m, sink);  // Phase 66
  sink.zone_mob_died(def_.id, m.id);           // Phase 17: raid marks on it clear
  // Loot and XP go to the group (or solo player) that did the most damage and still has someone here,
  // unless the city guards claim the kill (Phase 12): they landed the killing blow or did more damage
  // than every player together, so leading monsters to the guards earns nothing.
  int player_damage = 0;
  for (const auto& [cid, dmg] : m.damage_by) player_damage += dmg;
  // Phase 69: at a city's gate the watch fight beside the players, not for them: whose blow was the last says nothing there.
  const bool at_gate = event_ && event_->def->kind == EventKind::Siege && event_foe(m.event_role);
  const bool claimed = (m.npc_kill && !(at_gate && player_damage > 0)) || m.npc_damage > player_damage;
  if (claimed && !m.def->guard)
    for (const auto& [cid, dmg] : m.damage_by)
      if (PlayerEntity* pp = find_by_char(cid)) combat_text(*pp, "The guards claim the kill.", sink);
  PlayerEntity* winner = claimed ? nullptr : kill_credit(m, killer);
  combat_event(m.pos, killer ? killer->id : 0, m.id, CombatKind::Death, 0, "", sink);
  m.hp = 0;
  m.threat.clear();
  std::vector<std::int64_t> party = loot_party(m, winner ? winner->char_id : 0);
  feats_on_kill(m, party, sink);  // Phase 79: (while it still has what they did to it)
  m.forget_hurts();
  m.stunned_until = 0;
  m.buffs.clear();
  m.buffs_dirty = false;
  set_mob_state(m, AiState::Dead);
  grid_.remove(m.id);
  if (m.spawn_index < groups_.size()) {
    SpawnGroup& grp = groups_[m.spawn_index];
    --grp.alive;
    if (grp.rare && !m.rare && !def_.raid && sought(*grp.rare)) grp.rare_next = true;  // (even if they step out meanwhile)
  }
  for (auto& [id, p] : players_) {
    if (p.target != m.id) continue;
    p.target = 0;
    stop_attacks(p);
    send_target_info(p, sink);
  }
  // Faction consequences for everyone who shares the kill.
  if (const FactionDef* fd = content_.find_faction(m.def->faction); fd && !fd->hits.empty())
    for (std::int64_t cid : party)
      if (PlayerEntity* pp = find_by_char(cid)) faction_hits(*pp, *fd, sink);
  // Quest credit (and quest item drops) for everyone who shares the kill.
  // Phase 61: a contract counts who was there. (The winner shares a kill from afar too: their spell may finish it.)
  // Phase 62: so are their hired companions.
  int there = 0;
  for (const std::int64_t cid : party) {
    const PlayerEntity* pp = find_by_char(cid);
    if (!pp) continue;
    if (!pp->dead && horizontal_distance(pp->pos, m.pos) <= content_.social.group_xp_range) ++there;
    there += companions_near(*pp, m.pos);
  }
  for (std::int64_t cid : party)
    if (PlayerEntity* pp = find_by_char(cid)) {
      quest_on_kill(*pp, *m.def, there, sink);
      if (m.def->practice) continue;  // Phase 78: a dummy is no deed
      deeds_on_kill(*pp, *m.def, sink);  // Phase 63
      errands_on_kill(*pp, *m.def, m.pos, sink);
      if (m.def->boss && pp->quests.slay(m.def->id)) pp->titles_dirty = pp->save_dirty = true;  // Phase 61: titles ask for them
    }
  // Phase 14: a raid's winner who was too far from the kill is not in its party; whoever is loots it.
  // With nobody from the raid at the kill (a damage-over-time effect finishing it after everyone left),
  // nobody earns it: like the experience and the credit, the loot is not dropped.
  // Phase 15: a raid dungeon's boss locks its treasure: it goes only to those at the kill who were not
  // locked out of it already, and they are locked out now.
  // A raid boss with nobody at its kill (a damage-over-time effect finishing it) drops nothing either:
  // its treasure is never left for anyone to pick up unchecked.
  const bool raid_boss = m.def->boss && def_.raid;
  bool locked_out = raid_boss && party.empty();
  if (raid_boss && !claimed && !party.empty() && content_.social.raid_lockout_hours > 0.0f) {
    party = lock_out(m, party, sink);
    locked_out = party.empty();
  }
  std::int64_t looter = winner ? winner->char_id : 0;
  if (!party.empty() && std::find(party.begin(), party.end(), looter) == party.end()) looter = party.front();
  const bool unearned = winner && party.empty() && raid_of(*winner);
  CorpseEntity& corpse = make_mob_corpse(m, looter, !claimed && !unearned && !locked_out);
  m.npc_damage = 0;
  m.npc_kill = false;
  corpse.party = std::move(party);
  if (m.def->practice) corpse.expires_tick = tick_ + ticks(3.0f);  // Phase 78: somebody stands it up again
  start_rolls(corpse, sink);
  if (winner && !m.def->practice) award_kill_xp(m, *winner, sink);
  if (MobEntity* o = falls_too != 0 ? find_mob(falls_too) : nullptr; o && o->alive()) kill_mob(*o, find(by), sink);  // Phase 85: both, then
}

std::vector<std::int64_t> Zone::lock_out(const MobEntity& m, const std::vector<std::int64_t>& party, ZoneSink& sink) {
  const std::int64_t now = wall_now_;
  const auto span = static_cast<std::int64_t>(std::llround(static_cast<double>(content_.social.raid_lockout_hours) * 3600.0));
  std::vector<std::int64_t> open;
  for (const std::int64_t cid : party) {
    PlayerEntity* p = find_by_char(cid);
    if (!p) continue;
    if (const std::int64_t until = p->lockouts.until(m.def->id, now); until != 0) {
      send(sink, *p, proto::ChatMessage{kChatSystem, "", "You are still locked out of " + m.def->name + "'s treasure (" + format_span(until - now) +
                                                             " left): none of it is yours."});
      continue;
    }
    open.push_back(cid);
    if (p->lockouts.lock(m.def->id, now + span, now)) {
      p->save_dirty = true;
      send(sink, *p, proto::ChatMessage{kChatSystem, "", "You are locked out of " + m.def->name + "'s treasure for " + format_span(span) + "."});
    }
  }
  return open;
}

void Zone::kill_player(PlayerEntity& p, EntityId killer, const std::string& killer_name, ZoneSink& sink) {
  if (p.looting != 0) close_loot(p, sink, "");
  trade_cancel(p.id, "The trade ends: " + p.name + " died.", sink);
  interrupt_cast(p, CastResult::Interrupted, "", sink);
  stop_song(p, "", sink);
  p.feigned = p.hidden = p.sneaking = false;
  if (p.pet != 0)
    if (MobEntity* pet = find_mob(p.pet)) release_pet(*pet, false, "Your pet fades away as you die.", sink);
  p.pet = 0;
  // Phase 68: so do their companions, or they would win the fight for someone who is dead. They are back once their
  // player is up again.
  bool left = false;
  for (HiredCompanion& h : p.companions) {
    left = left || h.entity != 0;
    send_away(h, sink);
  }
  if (left) combat_text(p, "Your companions break off as you fall.", sink);
  p.dead = true;
  p.pressed_since = 0;  // Phase 84: (they may be up again before the next look)
  p.sank = false;
  p.hp = 0;
  stop_attacks(p);
  p.sitting = false;
  p.stunned_until = 0;
  p.target = 0;
  dismount(p, sink);  // watchers redraw the body without its mount
  p.buffs.clear();  // death strips every effect
  p.buffs_dirty = true;
  refresh_stats(p);
  p.changed_tick = tick_;
  drop_from_threat(p.id);
  combat_event(p.pos, killer, p.id, CombatKind::Death, 0, "", sink);

  // Phase 69: nobody loses anything learned by falling at a city's gate.
  const bool at_gate = event_fell_at_gate(killer);
  const std::uint64_t loss = at_gate ? 0 : death_xp_loss(p.xp, p.level, rules_.death, rules_.xp);
  if (at_gate) combat_text(p, "You fell holding the gate: it costs you no experience.", sink);
  p.xp -= loss;
  recompute_level(p, sink, true, false);  // zone_player_died below saves character and corpse together

  CorpseEntity c;
  c.id = new_id();
  c.db_id = static_cast<std::int64_t>((rng_.next() >> 2) | 1ULL);
  c.player_corpse = true;
  c.owner_char_id = p.char_id;
  c.loot_char_id = p.char_id;
  c.name = p.name + "'s corpse";
  c.owner_name = p.name;
  // A fresh player corpse looks like its owner (race model + class appearance). Corpses restored from
  // the database after a restart keep the generic humanoid model (the corpses table has no appearance).
  c.model = p.race;
  c.class_id = p.class_id;
  c.gender = p.gender;
  c.look = p.look;
  c.level = p.level;
  c.pos = p.pos;
  c.yaw = p.yaw;
  c.coin = p.coin;
  bool dissolved = false;
  // Worn gear, the pack and its bags go onto the corpse (each remembering its slot); the bank stays.
  p.inv.for_each_mut([&](SlotCode code, ItemStackState& s) {
    if (in_bank(code)) return;
    // Summoned items do not outlive their owner's death. Only stacks positively known to be summoned
    // dissolve; anything else (even an item whose definition has since left the content) stays on the corpse.
    const ItemDef* def = content_.find_item(s.item_id);
    if (def && def->summoned) dissolved = true;
    else c.items.push_back({s, code, 0, 0});
    s = {};
  });
  if (dissolved) combat_text(p, "Your summoned items dissolve.", sink);
  c.xp_lost = loss;
  c.expires_tick = tick_ + ticks(rules_.death.player_corpse_seconds);
  p.coin = 0;
  const EntityId cid = c.id;
  grid_.insert(cid, c.pos.x, c.pos.z);
  auto& corpse = corpses_.emplace(cid, std::move(c)).first->second;

  send(sink, p, proto::PlayerDied{killer_name, static_cast<std::uint32_t>(std::min<std::uint64_t>(loss, 0xFFFFFFFFu)), cid});
  gear_changed(p, sink);
  p.save_dirty = false;  // the corpse write saves the stripped character
  send_inventory(p, sink);
  send_target_info(p, sink);
  sink.zone_player_died(p, corpse);
  if (delve_) ++delve_->falls;  // Phase 66
}

// ---------------------------------------------------------------- experience and levels

void Zone::grant_xp(EntityId player, std::uint64_t amount, ZoneSink& sink) {
  if (PlayerEntity* p = find(player)) award_xp(*p, amount, sink);
}

void Zone::award_xp(PlayerEntity& p, std::uint64_t amount, ZoneSink& sink) {
  const std::uint64_t cap = total_xp_for_level(rules_.max_level, rules_.xp);
  if (amount == 0 || p.xp >= cap) return;
  const std::uint64_t gained = std::min(amount, cap - p.xp);
  p.xp += gained;
  combat_text(p, "You gain experience! (" + std::to_string(gained) + " XP)", sink);
  recompute_level(p, sink, true);
}

void Zone::recompute_level(PlayerEntity& p, ZoneSink& sink, bool announce, bool save) {
  const int level = level_for_xp(p.xp, rules_.max_level, rules_.xp);
  if (level == p.level) return;
  const int old = p.level;
  p.level = level;
  p.base_stats = derive_stats(*p.race_def, *p.class_def, p.level);
  refresh_stats(p);
  p.endurance = std::min(p.endurance, p.stats.max_endurance);
  unlock_skills(p);
  // Losing a level can lock gems; their spells stay in the book.
  for (std::size_t g = static_cast<std::size_t>(std::max(0, gem_count(p.level, rules_.spells))); g < kMaxGems; ++g) p.gems[g].clear();
  p.changed_tick = tick_;
  p.titles_dirty = p.deeds_dirty = p.ties_dirty = true;  // Phase 61, 63
  if (announce) {
    if (level > old) {
      send(sink, p, proto::ChatMessage{kChatSystem, "", "You have gained a level! Welcome to level " + std::to_string(level) + "!"});
      for (const AbilityDef* a : content_.abilities_for(p.class_id))
        if (a->level > old && a->level <= level)
          send(sink, p, proto::ChatMessage{kChatSystem, "", "You have learned " + a->name + (a->passive() ? " (passive)." : "!")});
      if (gem_count(level, rules_.spells) > gem_count(old, rules_.spells) && !content_.spells_for(p.class_id).empty())
        send(sink, p, proto::ChatMessage{kChatSystem, "", "You can now memorize " + std::to_string(gem_count(level, rules_.spells)) + " spells."});
      tell_of_lessons(p, old, sink);  // Phase 79
    } else {
      send(sink, p, proto::ChatMessage{kChatSystem, "", "You have lost a level. You are now level " + std::to_string(level) + "."});
    }
  }
  send_skills(p, sink);
  send_gems(p, sink);
  respawn_spot_watchers(p.id, sink);
  if (save) sink.zone_character_changed(p);
}

// ---------------------------------------------------------------- upkeep

void Zone::regen(PlayerEntity& p) {
  if (p.dead) return;
  const bool ic = in_combat(p);
  const auto& r = rules_.combat.regen;
  const float rest = delve_ ? delve_->twist.rest : 1.0f;  // Phase 66
  auto step = [&](int& value, int max, float& acc, float per_second) {
    if (value >= max) {
      acc = 0.0f;
      return;
    }
    acc += per_second * dt_;
    if (acc >= 1.0f) {
      const int whole = static_cast<int>(acc);
      value = std::min(max, value + whole);
      acc -= static_cast<float>(whole);
      p.changed_tick = tick_;
    }
  };
  step(p.hp, p.stats.max_hp, p.hp_acc, std::max(0.0f, hp_regen(p.level, ic, p.sitting, r) * rest + p.buff_total(BuffStat::HpRegen)));
  step(p.endurance, p.stats.max_endurance, p.end_acc, endurance_regen(p.level, ic, p.sitting, r) * rest);
  if (p.stats.max_mana > 0) {
    // Meditating (sitting with the meditate skill) speeds mana regeneration, and practice improves it.
    float mana = mana_regen(p.level, ic, p.sitting, r) * rest;
    if (p.sitting) {
      const SkillCap* cap = p.class_def->skill("meditate");
      mana *= meditate_multiplier(p.skill("meditate"), cap ? skill_cap(*cap, p.level) : 0, rules_.spells);
    }
    step(p.mana, p.stats.max_mana, p.mana_acc, std::max(0.0f, mana + p.buff_total(BuffStat::ManaRegen)));
  }
}

}  // namespace ef::game
