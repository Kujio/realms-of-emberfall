// Phase 85: what each of a raid of robots does, by its trade.
#include <algorithm>
#include <cmath>

#include "game/rules.hpp"
#include "game/spells.hpp"
#include "raid.hpp"

namespace ef::playthrough {

using namespace ef::game;

namespace {

float frac(int have, int most) { return most > 0 ? static_cast<float>(have) / static_cast<float>(most) : 1.0f; }
float hp_of(const MobEntity& m) { return frac(m.hp, m.stats.max_hp); }
float hp_of(const PlayerEntity& p) { return frac(p.hp, p.stats.max_hp); }
bool asleep(const MobEntity& m) { return (control_bits(m.buffs) & kControlMez) != 0; }
bool carries(const std::vector<ActiveBuff>& buffs, const AbilityDef& a, std::uint32_t until) {
  return std::any_of(buffs.begin(), buffs.end(), [&](const ActiveBuff& b) { return b.stack_group == a.stack_group && b.expires_tick > until; });
}
bool threatens(const AbilityDef& a) { return a.target == TargetType::Enemy && a.has(EffectType::Threat); }
bool heals_group(const AbilityDef& a) { return a.target == TargetType::Group && !a.song && (a.has(EffectType::Heal) || a.has(EffectType::Hot)); }
bool wears_down(const AbilityDef& a) { return a.target == TargetType::Enemy && a.has(EffectType::Debuff); }
int healing_of(const AbilityDef& a, int level) {
  int n = 0;
  for (const auto& e : a.effects)
    if (e.type == EffectType::Heal) n += effect_amount(e, level);
  return n;
}

}  // namespace

// ---------------------------------------------------------------- the means

int Raiders::gem_of(const Raider& r, const AbilityDef& a) const {
  for (std::size_t g = 0; g < kMaxGems; ++g)
    if (r.me->gems[g] == a.id) return static_cast<int>(g);
  return -1;
}

bool Raiders::ready(const Raider& r, const AbilityDef& a) const {
  const PlayerEntity& p = *r.me;
  if (p.cast.casting() || p.stunned_until > zone_->now() || (a.gcd && zone_->now() < p.gcd_until)) return false;
  for (const auto& [id, at] : p.cooldowns)
    if (id == a.id && zone_->now() < at) return false;
  if (a.resource == Resource::Mana && p.mana < a.cost) return false;
  if (a.resource == Resource::Endurance && p.endurance < a.cost) return false;
  if (content_.find_spell(a.id)) {
    const int g = gem_of(r, a);
    if (g < 0 || zone_->now() < p.gem_ready[static_cast<std::size_t>(g)]) return false;
  }
  return true;
}

bool Raiders::have_gem(Raider& r, const AbilityDef& a) {
  if (gem_of(r, a) >= 0) return true;
  if (now() < r.tried["gem"]) return false;
  r.tried["gem"] = now() + 2.5;
  send(r, proto::MemorizeSpell{static_cast<std::uint8_t>(gem_count(r.me->level, content_.rules.spells) - 1), a.id});
  return false;
}

bool Raiders::cast(Raider& r, const AbilityDef* a, EntityId target) {
  if (!a || !ready(r, *a)) return false;
  const int g = gem_of(r, *a);
  if (g < 0) return false;
  const Vec3* at = nullptr;
  if (const MobEntity* m = mob(target)) at = &m->pos;
  else if (const PlayerEntity* p = zone_->find(target)) at = target != r.id ? &p->pos : nullptr;
  else if (const CorpseEntity* c = zone_->find_corpse(target)) at = &c->pos;
  if (at && a->range > 0.0f) {
    const bool clear = sees(r, *at) && (now() >= r.blind_until || horizontal_distance(r.me->pos, *at) < 5.0f);
    if (horizontal_distance(r.me->pos, *at) > a->range * 0.95f || !clear) {
      go(r, *at, clear ? a->range * 0.85f : 4.0f);
      r.coming = now();
      return false;
    }
    face(r, *at);
  }
  if (a->cast_time > 0.0f) halt(r);
  if (r.me->sitting) send(r, proto::SetSitting{false});
  send(r, proto::CastSpell{static_cast<std::uint8_t>(g), target});
  return true;
}

bool Raiders::press(Raider& r, const AbilityDef* a, EntityId target) {
  if (!a) return false;
  if (content_.find_spell(a->id)) return gem_of(r, *a) >= 0 && cast(r, a, target);
  if (!ready(r, *a)) return false;
  if (a->target == TargetType::Enemy) {
    const MobEntity* m = mob(target);
    if (!m || horizontal_distance(r.me->pos, m->pos) > std::max(2.5f, a->range * 0.95f) || !sees(r, m->pos)) return false;
    if (a->position == "behind" && !is_behind(m->pos, m->yaw, r.me->pos, content_.rules.combat.behind_arc_degrees * 0.8f)) return false;
    if (!a->requires_weapon.empty() && !r.me->inv.equip[static_cast<std::size_t>(EquipSlot::Ammo)].count) return false;
    face(r, m->pos);
  }
  if (r.me->sitting) send(r, proto::SetSitting{false});
  send(r, proto::UseAbility{a->id, target});
  return true;
}

void Raiders::aim(Raider& r, EntityId id) {
  if (r.me->target != id) send(r, proto::SetTarget{id});
}

void Raiders::swing(Raider& r, bool on) {
  if (r.me->auto_attack != on) send(r, proto::AutoAttack{on, false});
}

void Raiders::send_pet(Raider& r, EntityId at) {
  const MobEntity* pet = mob(r.me->pet);
  if (!pet || pet->pet_target == at || now() < r.tried["pet"]) return;
  r.tried["pet"] = now() + 2.0;
  send(r, proto::PetCommand{static_cast<std::uint8_t>(PetOrder::Attack), at});
}

int Raiders::on_the_way(EntityId to) const {
  int n = 0;
  for (const auto& r : who_)
    if (r.me->cast.casting() && r.me->cast.target == to) n += healing_of(*r.me->cast.ability, r.me->level);
  return n;
}

// The first seconds are the tank's, and nobody goes past it after that.
bool Raiders::held_back(const Raider& r, const MobEntity& m) const {
  const EntityId top = m.threat.top();
  if (top == r.id) return true;
  if (!is_tank(top)) return m.def->named && hp_of(m) > 0.97f;
  const double lead = m.threat.threat_of(top);
  if (hp_of(m) > 0.97f && lead < 600.0) return true;
  return m.threat.threat_of(r.id) > 0.8 * lead;
}

// ---------------------------------------------------------------- one of them, five times a second

void Raiders::learn_set(Raider& r) {
  r.kit = kit_of(content_, *r.me);
  r.set.clear();
  const auto add = [&](const AbilityDef* a) {
    if (a && std::find(r.set.begin(), r.set.end(), a) == r.set.end()) r.set.push_back(a);
  };
  const auto all = [&](Use u, std::size_t most) {
    const auto of = r.kit.of(u);
    for (std::size_t i = 0; i < of.size() && i < most; ++i) add(of[i]);
  };
  all(Use::Heal, 3);
  for (const AbilityDef* a : r.kit.spells)
    if (heals_group(*a)) add(a);
  for (const AbilityDef* a : r.kit.spells)
    if (r.role == Role::Tank && (threatens(*a) || a->has(EffectType::AreaThreat))) add(a);
  if (r.class_id == "bard") all(Use::Song, 3);
  all(Use::Mez, r.class_id == "enchanter" ? 1 : 0);
  all(Use::Slow, 1);
  for (const AbilityDef* a : r.kit.spells)
    if (!r.kit.melee && wears_down(*a)) add(a);
  all(Use::Nuke, 2);
  all(Use::Dot, 3);
  all(Use::Tap, 1);
  for (const AbilityDef* a : r.kit.spells)
    if (a->has(EffectType::HpToMana) || a->has(EffectType::RestoreManaPct)) add(a);
  const std::size_t room = static_cast<std::size_t>(gem_count(r.me->level, content_.rules.spells)) - 1;  // (the last is for whatever is wanted once)
  if (r.set.size() > room) r.set.resize(room);
  for (std::size_t g = 0; g < r.set.size(); ++g)
    if (gem_of(r, *r.set[g]) < 0) {
      for (std::size_t at = 0; at < room; ++at)
        if (std::none_of(r.set.begin(), r.set.end(), [&](const AbilityDef* a) { return a->id == r.me->gems[at]; })) {
          send(r, proto::MemorizeSpell{static_cast<std::uint8_t>(at), r.set[g]->id});
          return;  // (one at a time)
        }
    }
}

void Raiders::think(Raider& r) {
  const PlayerEntity& p = *r.me;
  if (p.dead) {
    halt(r);
    r.own = 0;
    return;
  }
  if (now() - r.kit_at > (foes_.empty() ? 0.5 : 5.0)) {
    learn_set(r);
    r.kit_at = now();
  }
  if (p.stunned_until > zone_->now() || (control_bits(p.buffs) & (kControlMez | kControlFear)) != 0) return;
  r.pinned = false;
  if (!foes_.empty() && dodge(r)) return;
  if (p.cast.casting()) return;
  if (foes_.empty()) {
    r.own = 0;
    if (p.auto_attack) swing(r, false);
    return between(r);
  }
  if (p.sitting) send(r, proto::SetSitting{false});
  if (save_self(r)) return;
  switch (r.role) {
    case Role::Tank: return tank(r);
    case Role::Healer: return heal(r);
    case Role::Melee: return melee(r);
    case Role::Caster: return caster(r);
  }
}

// Whether they miss this one, as people do (RaidOptions::clumsy): each strike is its own chance, and it holds for all of it.
bool Raiders::slips(const Raider& r, std::uint32_t strike) const {
  Rng lot((static_cast<std::uint64_t>(strike) << 20) ^ (static_cast<std::uint64_t>(r.peer) << 8) ^ opt_.seed);
  lot.uniform();
  return lot.uniform() < static_cast<double>(opt_.clumsy);
}

bool Raiders::dodge(Raider& r) {
  for (const MobEntity* m : foes_) {
    const auto& w = m->windup;
    if (w.id == 0 || zone_->now() - w.start_tick < zone_->ticks(kStrikeNotice) || slips(r, w.id)) continue;
    const MobSpecial& s = m->def->specials[w.special];
    if (s.kind != StrikeKind::Leave) {  // Phase 85: to stand in, together or in so many places
      if (gather(r, *m, s)) return true;
      continue;
    }
    if (!strikes_cover(w.areas, r.me->pos.x, r.me->pos.z, 0.4f)) continue;
    float x = 0.0f, z = 0.0f;
    if (!step_out(w.areas, r.me->pos.x, r.me->pos.z, 0.8f, 40.0f, [&](float px, float pz) { return zone_->nav().empty() || (zone_->nav().walkable(px, pz) && zone_->nav().line_walkable(r.me->pos, {px, 0.0f, pz})); }, x, z)) continue;
    if (r.me->cast.casting()) send(r, proto::StopCast{});
    go(r, {x, 0.0f, z}, 0.2f);
    return true;
  }
  return false;
}

// Everybody into the one mark; or, of several, so many to each, settled once as they are marked: first those whom nothing keeps
// where they are, the nearest to each.
bool Raiders::gather(Raider& r, const MobEntity& m, const MobSpecial& s) {
  const auto& areas = m.windup.areas;
  if (s.kind == StrikeKind::Hold && sent_for_ != m.windup.id) {
    sent_for_ = m.windup.id;
    sent_.clear();
    const auto busy = [&](const Raider& o) { return std::any_of(foes_.begin(), foes_.end(), [&](const MobEntity* f) { return f->threat.top() == o.id; }); };
    for (int round = 0; round < s.need + 1; ++round)
      for (std::size_t k = 0; k < areas.size(); ++k) {
        const Raider* best = nullptr;
        float best_off = 0.0f;
        for (const auto& o : who_) {
          if (o.me->dead || busy(o) || sent_.contains(o.id)) continue;
          const float off = std::hypot(o.me->pos.x - areas[k].x, o.me->pos.z - areas[k].z);
          if (!best || off < best_off) best = &o, best_off = off;
        }
        if (best) sent_[best->id] = k;
      }
  }
  const StrikeArea* to = s.kind == StrikeKind::Share ? &areas.front() : nullptr;
  if (const auto it = sent_.find(r.id); s.kind == StrikeKind::Hold && it != sent_.end()) to = &areas[it->second];
  if (!to) return false;
  const Vec3 at{to->x, 0.0f, to->z};
  r.pinned = false;
  if (horizontal_distance(r.me->pos, at) <= to->range * 0.6f) {
    halt(r);
    r.pinned = true;  // there: they go on with what they do, but for walking
    return false;
  }
  if (r.me->cast.casting()) send(r, proto::StopCast{});
  go(r, at, to->range * 0.4f);
  return true;
}

// How often what wears a tank down lies on them by now.
int Raiders::worn(const Raider& r) const {
  int n = 0;
  for (const auto& b : r.me->buffs)
    if (b.most_stacks > 1) n = std::max(n, b.stacks);
  return n;
}

bool Raiders::save_self(Raider& r) {
  const float left = hp_of(*r.me);
  if (left > 0.35f) return false;
  for (const AbilityDef* a : r.kit.abilities)
    if (a->target == TargetType::Self && a->has(EffectType::HealPct) && press(r, a, r.id)) return true;
  if (left < 0.3f && r.role != Role::Tank)
    for (const MobEntity* m : foes_)
      if (m->threat.top() == r.id)
        for (const AbilityDef* a : r.kit.abilities)
          if (a->has(EffectType::ThreatDrop) && press(r, a, m->id)) return true;
  return false;
}

// Hand to hand, with whatever can be pressed.
void Raiders::hit(Raider& r, const MobEntity& m) {
  aim(r, m.id);
  const float d = horizontal_distance(r.me->pos, m.pos);
  const bool mine = m.threat.top() == r.id;
  if (r.role == Role::Melee && !mine) {  // from behind it
    const Vec3 f = forward_of(m.yaw);
    const float off = 1.6f + 0.4f * m.def->scale;
    const Vec3 at{m.pos.x - f.x * off, 0.0f, m.pos.z - f.z * off};
    if (zone_->nav().empty() || zone_->nav().walkable(at.x, at.z) ? !go(r, at, 0.8f) && d > 2.4f + 0.5f * m.def->scale : !go(r, m.pos, 1.9f)) {
      swing(r, true);
      return;
    }
  } else if (d > 2.4f) {
    go(r, m.pos, 1.9f);
  } else {
    halt(r);
  }
  face(r, m.pos);
  swing(r, true);
  const float worn = hp_of(m);
  for (const AbilityDef* a : r.kit.abilities) {
    if (a->has(EffectType::FeignDeath) || a->has(EffectType::Hide) || a->has(EffectType::Sneak) || a->has(EffectType::Track) || a->has(EffectType::PickLock) || a->has(EffectType::Taunt) || a->has(EffectType::ThreatDrop)) continue;
    if (a->target == TargetType::Enemy) {
      if (press(r, a, m.id) && a->gcd) return;
    } else if (a->target == TargetType::Self && a->type == "discipline") {
      const bool shields = std::any_of(a->effects.begin(), a->effects.end(), [](const EffectDef& e) { return e.stat == BuffStat::DamageTakenPct; });
      if (shields ? mine && m.def->named && hp_of(*r.me) < 0.6f : m.def->named && worn < 0.95f) press(r, a, r.id);
    } else if (a->has(EffectType::RestoreEndurancePct) && frac(r.me->endurance, r.me->stats.max_endurance) < 0.35f) {
      press(r, a, r.id);
    }
  }
}

void Raiders::tank(Raider& r) {
  const bool first = first_tank() == &r;
  // Somebody else has one on them: that is what a tank is for. (One of them each.)
  const auto taken = [&](EntityId id) { return std::any_of(who_.begin(), who_.end(), [&](const Raider& o) { return &o != &r && o.role == Role::Tank && !o.me->dead && o.own == id; }); };
  const MobEntity* loose = nullptr;
  int mine = 0, near = 0;
  for (const MobEntity* m : foes_) {
    mine += m->threat.top() == r.id;
    near += horizontal_distance(m->pos, r.me->pos) < 12.0f;
    if (asleep(*m) || m->down_until != 0) continue;
    // Phase 85: one who is worn down by it is relieved by one who is not.
    const Raider* has = by_id(m->threat.top());
    const bool relieve = has && has != &r && has->role == Role::Tank && worn(*has) >= 3 && worn(r) == 0;
    if (!relieve && (is_tank(m->threat.top()) || taken(m->id))) continue;
    const float d = horizontal_distance(m->pos, r.me->pos) - (m->def->named && first ? 1000.0f : 0.0f);
    if (!loose || d < horizontal_distance(loose->pos, r.me->pos)) loose = m;
  }
  if (loose) {
    if (r.own != loose->id && loose->def->boss) say(r.name + " goes for " + loose->def->id + ", worn " + std::to_string(worn(r)));
    r.own = loose->id;
    aim(r, loose->id);
    if (near >= 2 && near > mine)
      for (const auto* list : {&r.kit.abilities, &r.set})
        for (const AbilityDef* a : *list)
          if (a->has(EffectType::AreaThreat) && press(r, a, r.id)) return;
    for (const AbilityDef* a : r.kit.abilities)
      if (a->has(EffectType::Taunt) && press(r, a, loose->id)) return;
    for (const AbilityDef* a : r.kit.abilities)
      if (threatens(*a) && a->range > 8.0f && press(r, a, loose->id)) return;
    for (const AbilityDef* a : r.set)
      if (threatens(*a) && horizontal_distance(loose->pos, r.me->pos) < a->range && cast(r, a, loose->id)) return;
    return hit(r, *loose);
  }
  // Else what they have on them, or the one everybody is at.
  const MobEntity* m = mob(kill_);
  if (!m || (m->threat.top() != r.id && mine > 0) || (first && boss_id_ != 0)) {
    for (const MobEntity* o : foes_)
      if (o->threat.top() == r.id && (!m || m->threat.top() != r.id || o->def->named)) m = o;
  }
  if (!m) return;
  r.own = m->threat.top() == r.id ? m->id : 0;
  if (worn(r) > 0 && m->threat.top() != r.id && is_tank(m->threat.top())) {  // relieved: nothing that would bring it back before it has worn off
    swing(r, false);
    aim(r, m->id);
    if (horizontal_distance(r.me->pos, m->pos) > 9.0f) go(r, m->pos, 7.0f);
    return;
  }
  if (m->threat.top() == r.id) {
    // Back to where the others stand, and it comes along.
    if (horizontal_distance(r.me->pos, camp_) > 6.0f && !m->def->boss && now() - phase_since_ < 12.0) {
      swing(r, true);
      go(r, camp_, 1.5f);
      return;
    }
    for (const AbilityDef* a : r.kit.abilities)
      if (a->target == TargetType::Self && m->def->named && std::any_of(a->effects.begin(), a->effects.end(), [](const EffectDef& e) { return e.stat == BuffStat::ThreatPct; })) press(r, a, r.id);
    for (const AbilityDef* a : r.set)
      if ((threatens(*a) || use_of(*a) == Use::Tap) && frac(r.me->mana, r.me->stats.max_mana) > 0.2f && horizontal_distance(m->pos, r.me->pos) < 5.0f && cast(r, a, m->id)) return;
  }
  hit(r, *m);
}

// Whoever needs it most, unless somebody is at it already.
bool Raiders::mend(Raider& r, bool fighting) {
  const auto heals = r.kit.of(Use::Heal);
  if (heals.empty()) return false;
  const PlayerEntity* worst = nullptr;
  float need = 0.0f;
  int low_by = 0;
  for (const auto& o : who_) {
    const PlayerEntity& p = *o.me;
    if (p.dead || horizontal_distance(p.pos, r.me->pos) > 75.0f) continue;
    const bool tanks = std::any_of(foes_.begin(), foes_.end(), [&](const MobEntity* m) { return m->threat.top() == o.id; });
    const float left = frac(std::min(p.stats.max_hp, p.hp + on_the_way(o.id)), p.stats.max_hp);
    if (o.group == r.group && left < 0.7f && horizontal_distance(p.pos, r.me->pos) < 25.0f) ++low_by;
    const float line = fighting ? (tanks ? 0.85f : 0.6f) : 0.85f;
    if (left >= line) continue;
    const float n = (1.0f - left) * (tanks ? 1.6f : 1.0f) + (o.id == r.id ? 0.1f : 0.0f);
    if (n > need) need = n, worst = &p;
  }
  if (low_by >= 3)
    for (const AbilityDef* a : r.set)
      if (heals_group(*a) && cast(r, a, r.id)) return true;
  if (!worst) return false;
  const AbilityDef* big = nullptr;
  const AbilityDef* slow = nullptr;
  for (const AbilityDef* a : heals) {
    if (gem_of(r, *a) < 0) continue;
    if (a->has(EffectType::Heal) && (!big || healing_of(*a, r.me->level) > healing_of(*big, r.me->level))) big = a;
    if (!a->has(EffectType::Heal) && a->has(EffectType::Hot)) slow = a;
  }
  if (slow && hp_of(*worst) > 0.65f && !carries(worst->buffs, *slow, zone_->now() + 40) && cast(r, slow, worst->id)) return true;
  return big && (cast(r, big, worst->id) || r.coming == now());  // (or is on the way to them)
}

void Raiders::heal(Raider& r) {
  if (mend(r, true)) return;
  const MobEntity* k = mob(kill_);
  if (!k) return;
  const float mana = frac(r.me->mana, r.me->stats.max_mana);
  if (mana < 0.5f)
    for (const AbilityDef* a : r.set)
      if (a->has(EffectType::HpToMana) && hp_of(*r.me) > 0.7f && press(r, a, r.id)) return;
  send_pet(r, k->id);
  // What makes it slow of hand comes first; then, with mana to spare, a little harm.
  for (const MobEntity* m : foes_)
    if (const AbilityDef* a = r.kit.best(Use::Slow); a && !asleep(*m) && is_tank(m->threat.top()) && hp_of(*m) > 0.4f && !carries(m->buffs, *a, zone_->now() + 60) && now() >= r.tried["slow " + std::to_string(m->id)] && cast(r, a, m->id)) {
      r.tried["slow " + std::to_string(m->id)] = now() + 8.0;
      return;
    }
  const float d = horizontal_distance(r.me->pos, k->pos);
  if (d > 30.0f || !sees(r, k->pos)) go(r, k->pos, 20.0f);
  else if (d < 12.0f && k->threat.top() != r.id) go(r, camp_, 3.0f);
  else halt(r);
  if (mana > 0.75f && !held_back(r, *k)) burn(r, *k);
}

bool Raiders::burn(Raider& r, const MobEntity& m) {
  const float worn = hp_of(m), mana = frac(r.me->mana, r.me->stats.max_mana);
  const bool lasts = m.hp > 1500 && worn > 0.15f;
  for (const AbilityDef* a : r.set) {
    const Use u = use_of(*a);
    if (wears_down(*a) || (u == Use::Slow && !a->song) || u == Use::Dot) {
      if (!lasts || carries(m.buffs, *a, zone_->now() + 20) || now() < r.tried[a->id + std::to_string(m.id)]) continue;
      if (cast(r, a, m.id)) return r.tried[a->id + std::to_string(m.id)] = now() + (u == Use::Dot ? 3.0 : 10.0), true;
    }
  }
  if (const AbilityDef* a = r.kit.best(Use::Tap); a && hp_of(*r.me) < 0.8f && cast(r, a, m.id)) return true;
  if (mana < 0.08f) return false;
  for (const AbilityDef* a : r.kit.of(Use::Nuke))
    if (cast(r, a, m.id)) return true;
  return false;
}

void Raiders::sing(Raider& r, const MobEntity* at) {
  std::vector<const AbilityDef*> songs;
  for (const AbilityDef* a : r.set)
    if (a->song && (a->beneficial() || (at && use_of(*a) != Use::Mez))) songs.push_back(a);
  if (songs.empty() || now() < r.song_at) return;
  const AbilityDef* a = songs[r.song++ % songs.size()];
  if (r.me->song.ability != a) send(r, proto::CastSpell{static_cast<std::uint8_t>(gem_of(r, *a)), a->beneficial() ? r.id : at->id});
  r.song_at = now() + static_cast<double>(content_.rules.songs.pulse_seconds);
}

void Raiders::melee(Raider& r) {
  const MobEntity* m = mob(kill_);
  if (!m) return;
  if (r.class_id == "bard") sing(r, m);
  if (held_back(r, *m)) {
    swing(r, false);
    aim(r, m->id);
    if (m->threat.top() == r.id)
      for (const AbilityDef* a : r.kit.abilities)
        if (a->has(EffectType::ThreatDrop) && press(r, a, m->id)) return;
    if (const Raider* t = first_tank(); t && m->threat.top() == r.id) go(r, t->me->pos, 2.0f);  // to where it can be taken off them
    else if (horizontal_distance(r.me->pos, m->pos) > 8.0f) go(r, m->pos, 7.0f);
    else halt(r);
    return;
  }
  hit(r, *m);
}

// The surplus to sleep: what is neither being killed nor in a tank's hands, and then whatever is beyond the tanks.
bool Raiders::sleep_one(Raider& r) {
  const AbilityDef* a = r.kit.best(Use::Mez);
  if (!a || a->song || gem_of(r, *a) < 0) return false;
  int most = 0;
  for (const auto& e : a->effects)
    if (e.type == EffectType::Mez) most = e.max_target_level;
  const auto tanks = std::count_if(who_.begin(), who_.end(), [](const Raider& o) { return o.role == Role::Tank && !o.me->dead; });
  const auto awake = std::count_if(foes_.begin(), foes_.end(), [](const MobEntity* m) { return !asleep(*m); });
  for (const MobEntity* m : foes_) {
    if (m->id == kill_ || m->def->named || (most > 0 && m->def->level > most) || horizontal_distance(m->pos, r.me->pos) > a->range * 1.2f) continue;
    const bool fading = asleep(*m) && !std::any_of(m->buffs.begin(), m->buffs.end(), [&](const ActiveBuff& b) { return (b.control() & kControlMez) != 0 && b.expires_tick > zone_->now() + 120; });
    if (!fading && (asleep(*m) || awake <= tanks)) continue;
    if (now() < r.tried["sleep " + std::to_string(m->id)]) continue;
    if (!cast(r, a, m->id)) return ready(r, *a);
    r.tried["sleep " + std::to_string(m->id)] = now() + 4.0;
    return true;
  }
  return false;
}

void Raiders::caster(Raider& r) {
  if (sleep_one(r)) return;
  const MobEntity* m = mob(kill_);
  if (!m) return;
  aim(r, m->id);
  if (!held_back(r, *m)) send_pet(r, m->id);
  const float d = horizontal_distance(r.me->pos, m->pos), mana = frac(r.me->mana, r.me->stats.max_mana);
  if (m->threat.top() == r.id) {
    if (const Raider* t = first_tank()) go(r, t->me->pos, 2.0f);
    return;
  }
  if (mana < 0.4f)
    for (const AbilityDef* a : r.set)
      if (((a->has(EffectType::HpToMana) && hp_of(*r.me) > 0.7f) || a->has(EffectType::RestoreManaPct)) && press(r, a, r.id)) return;
  if (d > 32.0f || !sees(r, m->pos) || now() < r.blind_until) go(r, m->pos, now() < r.blind_until ? 6.0f : 22.0f);
  else if (d < 10.0f && horizontal_distance(camp_, m->pos) > 6.0f) go(r, camp_, 3.0f);
  else halt(r);
  if (!held_back(r, *m)) burn(r, *m);
}

// ---------------------------------------------------------------- between fights

bool Raiders::raise(Raider& r) {
  const AbilityDef* a = nullptr;
  for (const AbilityDef* s : r.kit.spells)
    if (s->has(EffectType::Resurrect)) a = s;
  if (!a) return false;
  const CorpseEntity* body = nullptr;
  zone_->for_each_corpse([&](const CorpseEntity& c) {
    if (body || !c.player_corpse || c.rezzed) return;
    const auto owner = std::find_if(who_.begin(), who_.end(), [&](const Raider& o) { return o.char_id == c.owner_char_id; });
    if (owner == who_.end() || !owner->me->dead || owner->me->rez.corpse != 0) return;
    if (std::any_of(who_.begin(), who_.end(), [&](const Raider& o) { return o.me->cast.casting() && o.me->cast.target == c.id; })) return;
    body = &c;
  });
  if (!body) return false;
  if (r.me->sitting && r.me->mana < a->cost) return true;  // (soon)
  if (r.me->mana < a->cost) return send(r, proto::SetSitting{true}), true;
  if (!have_gem(r, *a)) return true;
  cast(r, a, body->id);
  return true;
}

bool Raiders::bless(Raider& r) {
  if (frac(r.me->mana, r.me->stats.max_mana) < 0.35f || now() < r.tried["bless"]) return false;
  const std::uint32_t soon = zone_->now() + 20 * 240;
  const auto lay = [&](const AbilityDef* a, const std::vector<ActiveBuff>& has, EntityId on) {
    const std::string once = a->id + " " + std::to_string(on);
    if (carries(has, *a, soon) || now() < r.tried[once]) return false;
    if (!have_gem(r, *a)) return true;
    if (!ready(r, *a)) return true;
    if (cast(r, a, on)) r.tried[once] = now() + 240.0;
    return true;
  };
  if (const AbilityDef* a = r.kit.best(Use::Pet); a && (r.me->pet == 0 || !mob(r.me->pet))) {
    if (now() >= r.tried["call"]) {
      if (!have_gem(r, *a) || !ready(r, *a)) return true;
      if (cast(r, a, r.id)) r.tried["call"] = now() + 15.0;
      return true;
    }
  } else if (const MobEntity* pet = a ? mob(r.me->pet) : nullptr) {
    for (const AbilityDef* b : r.kit.of(Use::PetBuff))
      if (lay(b, pet->buffs, pet->id)) return true;
  }
  for (const AbilityDef* a : r.kit.of(Use::SelfBuff))
    if (a->lasting_seconds() > 400.0f && lay(a, r.me->buffs, r.id)) return true;
  for (const AbilityDef* a : r.kit.of(Use::FriendBuff)) {
    if (a->lasting_seconds() < 400.0f) continue;
    const auto gives = [&](BuffStat s) { return std::any_of(a->effects.begin(), a->effects.end(), [&](const EffectDef& e) { return e.type == EffectType::Buff && e.stat == s; }); };
    for (const auto& o : who_) {
      if (o.me->dead || horizontal_distance(o.me->pos, r.me->pos) > 25.0f) continue;
      const bool hands = o.role == Role::Tank || o.role == Role::Melee;
      if (gives(BuffStat::DamageShield) && o.role != Role::Tank) continue;
      if ((gives(BuffStat::AttackSpeedPct) || gives(BuffStat::Str) || gives(BuffStat::Agi)) && !hands) continue;
      if (gives(BuffStat::ManaRegen) && (o.me->stats.max_mana == 0 || hands)) continue;
      // (Two who know the same blessing do not both give it.)
      if (std::any_of(who_.begin(), who_.end(), [&](const Raider& x) { return &x != &r && x.me->cast.casting() && x.me->cast.target == o.id && x.me->cast.ability->stack_group == a->stack_group; })) continue;
      if (lay(a, o.me->buffs, o.id)) return true;
    }
  }
  r.tried["bless"] = now() + 5.0;
  return false;
}

void Raiders::between(Raider& r) {
  Raider* t = first_tank();
  const bool leads = t == &r;
  // Their own things back first, if they have just been raised.
  const CorpseEntity* body = nullptr;
  zone_->for_each_corpse([&](const CorpseEntity& c) {
    if (c.player_corpse && c.owner_char_id == r.char_id && !c.empty()) body = &c;
  });
  if (body && now() >= r.tried["body"]) {
    if (!go(r, body->pos, 4.0f)) return;
    send(r, proto::LootOpen{body->id});
    send(r, proto::LootTake{body->id, kLootAll});
    send(r, proto::LootClose{body->id});
    r.tried["body"] = now() + 5.0;
    return;
  }
  if (phase_ == Phase::Pull) {
    if (!leads) {
      if (horizontal_distance(r.me->pos, t->me->pos) > 30.0f) go(r, t->me->pos, 24.0f);
      return;
    }
    const MobEntity* m = mob(prey_);
    if (!m) return;
    aim(r, m->id);
    for (const AbilityDef* a : r.kit.abilities)
      if (a->target == TargetType::Enemy && a->range > 15.0f && a->requires_weapon.empty() && press(r, a, m->id)) return;
    go(r, m->pos, 1.9f);
    return;
  }
  if (r.class_id == "bard") sing(r, nullptr);
  if (phase_ == Phase::Advance) {
    if (!leads) {  // behind the tank, by their trade
      if (r.me->sitting) send(r, proto::SetSitting{false});
      go(r, t->me->pos, r.role == Role::Tank ? 5.0f : r.role == Role::Melee ? 8.0f : 11.0f);
    }
    if (r.me->sitting) send(r, proto::SetSitting{false});
    return;
  }
  if (!leads && horizontal_distance(r.me->pos, t->me->pos) > 12.0f) {
    if (r.me->sitting) send(r, proto::SetSitting{false});
    go(r, t->me->pos, 9.0f);
    return;
  }
  halt(r);
  if (raise(r)) return;
  if (mend(r, false)) return;
  if (bless(r)) return;
  const float hp = hp_of(*r.me), mana = frac(r.me->mana, r.me->stats.max_mana);
  const bool low = hp < 0.95f || (r.me->stats.max_mana > 0 && mana < 0.95f);
  if (low != r.me->sitting) send(r, proto::SetSitting{low});
}

}  // namespace ef::playthrough
