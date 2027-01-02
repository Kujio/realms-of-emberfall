// Phase 82: how the robot player fights: whom it goes for, what it casts and presses, and how it brings off the feats its
// class's lessons ask for.
#include <algorithm>
#include <cmath>

#include "game/rules.hpp"
#include "game/spells.hpp"
#include "robot.hpp"

namespace ef::playthrough {

using namespace ef::game;

namespace {

constexpr double kEndless = 1200.0;  // seconds: no fight of one player and two hired hands takes as long
constexpr float kSight = 75.0f;  // metres: creatures further off are not on its screen

float frac(int have, int most) { return most > 0 ? static_cast<float>(have) / static_cast<float>(most) : 1.0f; }
float hp_of(const MobEntity& m) { return frac(m.hp, m.stats.max_hp); }
bool asleep(const MobEntity& m) {
  return std::any_of(m.buffs.begin(), m.buffs.end(), [](const ActiveBuff& b) { return (b.control() & kControlMez) != 0; });
}
bool can_fight(const MobEntity& m) {
  return m.alive() && !m.away && !m.is_pet() && !m.def->civilian && !m.def->guard && m.state != AiState::Dead && m.state != AiState::Respawn && m.state != AiState::Leash;
}

}  // namespace

const MobEntity* Robot::mob(EntityId id) { return id != 0 ? zone_->find_mob(id) : nullptr; }

std::vector<EntityId> Robot::mates() {
  std::vector<EntityId> out;
  if (me_->pet != 0 && mob(me_->pet)) out.push_back(me_->pet);
  for (const auto& h : me_->companions)
    if (h.entity != 0 && mob(h.entity)) out.push_back(h.entity);
  return out;
}

std::vector<const MobEntity*> Robot::foes() {
  std::vector<const MobEntity*> out;
  const auto with = mates();
  zone_->for_each_mob([&](const MobEntity& m) {
    if (!can_fight(m) || m.def->practice || horizontal_distance(m.pos, me_->pos) > kSight) return;
    if (m.threat.contains(id_) || std::any_of(with.begin(), with.end(), [&](EntityId id) { return m.threat.contains(id); })) out.push_back(&m);
  });
  return out;
}

int Robot::crowd(const MobEntity& m, float radius) {
  int n = 0;
  zone_->for_each_mob([&](const MobEntity& o) {
    if (o.id != m.id && can_fight(o) && !o.def->practice && o.def->aggro_radius > 0.0f && horizontal_distance(o.pos, m.pos) <= radius &&
        con_color(me_->level, o.def->level, content_.rules.con) != Con::Grey)
      ++n;
  });
  return n;
}

bool Robot::fit(const MobEntity& m, bool asked_for) {
  if (!can_fight(m) || (m.def->practice && !asked_for) || horizontal_distance(m.pos, me_->pos) > kSight) return false;
  if (const auto it = leave_be_.find(m.id); it != leave_be_.end() && now() < it->second) return false;
  if (!m.threat.empty() && !m.threat.contains(id_)) {
    const auto with = mates();
    if (std::none_of(with.begin(), with.end(), [&](EntityId id) { return m.threat.contains(id); })) return false;
  }
  const int over = m.def->level - me_->level;
  if (feat_ == feat::kBested && !asked_for) return !m.def->boss && !m.def->named && m.def->level >= better_than_me() && over <= 3;
  if (asked_for) return over <= 4;
  if (by_themselves() && over > (feat_ == feat::kStandFast ? -3 : -1)) return false;  // (something that they can bear for a while)
  return !m.def->boss && !m.def->named && over <= 1 && !dreads(m.def->id) && con_color(me_->level, m.def->level, content_.rules.con) != Con::Grey;
}

// ---------------------------------------------------------------- acting

int Robot::gem_of(const AbilityDef& a) {
  for (std::size_t g = 0; g < kMaxGems; ++g)
    if (me_->gems[g] == a.id) return static_cast<int>(g);
  return -1;
}

bool Robot::ready(const AbilityDef& a) {
  if (me_->cast.casting() || me_->stunned_until > zone_->now() || (a.gcd && zone_->now() < me_->gcd_until)) return false;
  for (const auto& [id, at] : me_->cooldowns)
    if (id == a.id && zone_->now() < at) return false;
  if (a.resource == Resource::Mana && me_->mana < a.cost) return false;
  if (a.resource == Resource::Endurance && me_->endurance < a.cost) return false;
  if (a.spell || content_.find_spell(a.id)) {
    const int g = gem_of(a);
    if (g < 0 || zone_->now() < me_->gem_ready[static_cast<std::size_t>(g)]) return false;
  }
  return true;
}

bool Robot::cast(const AbilityDef* a, EntityId target, float slack) {
  if (!a || !ready(*a)) return false;
  const int g = gem_of(*a);
  if (g < 0) return false;
  if (a->target == TargetType::Enemy || (a->target == TargetType::Area && a->range > 0.0f) || (target != id_ && target != 0 && a->range > 0.0f)) {
    if (const MobEntity* m = mob(target)) {
      const bool sees = (zone_->nav().empty() || zone_->nav().line_walkable(me_->pos, m->pos)) && (now() >= blind_until_ || horizontal_distance(me_->pos, m->pos) <= 4.0f);
      if (horizontal_distance(me_->pos, m->pos) > a->range * 0.9f * slack || !sees) {
        go(m->pos, sees ? a->range * 0.8f * slack : 4.0f);
        return false;
      }
      face(m->pos);
    }
  }
  if (a->cast_time > 0.0f || a->song) halt();
  if (me_->sitting) send(proto::SetSitting{false});
  send(proto::CastSpell{static_cast<std::uint8_t>(g), target});
  return true;
}

bool Robot::press(const AbilityDef* a, EntityId target) {
  if (!a) return false;
  if (content_.find_spell(a->id)) return cast(a, target);
  if (!ready(*a)) return false;
  if (a->target == TargetType::Enemy) {
    const MobEntity* m = mob(target);
    if (!m) return false;
    const float d = horizontal_distance(me_->pos, m->pos);
    if (d > std::max(2.0f, a->range * 0.95f) || (d > 3.0f && now() < blind_until_)) return false;
    if (a->position == "behind" && !is_behind(m->pos, m->yaw, me_->pos, content_.rules.combat.behind_arc_degrees * 0.8f)) return false;
    face(m->pos);
  }
  send(proto::UseAbility{a->id, target});
  return true;
}

void Robot::aim(EntityId id) {
  if (me_->target != id) send(proto::SetTarget{id});
}

void Robot::swing(bool on) {
  if (me_->auto_attack != on) send(proto::AutoAttack{on, false});
}

bool Robot::by_themselves() const { return feat_ == feat::kStandFast || feat_ == feat::kRallied; }

void Robot::send_mates(EntityId at) {
  if (now() < tried_["send"]) return;
  tried_["send"] = now() + 2.0;
  if (by_themselves()) {
    if (mob(me_->pet)) send(proto::PetCommand{static_cast<std::uint8_t>(PetOrder::Dismiss), 0});
    if (std::any_of(me_->companions.begin(), me_->companions.end(), [](const HiredCompanion& h) { return h.mode != CompanionMode::StandDown; }))
      send(proto::CompanionCommand{static_cast<std::uint8_t>(CompanionOrder::StandDown), "", 0});
    return;
  }
  if (std::any_of(me_->companions.begin(), me_->companions.end(), [](const HiredCompanion& h) { return h.mode == CompanionMode::StandDown; }))
    send(proto::CompanionCommand{static_cast<std::uint8_t>(CompanionOrder::Follow), "", 0});
  if (const MobEntity* pet = mob(me_->pet); pet && pet->pet_target != at) send(proto::PetCommand{static_cast<std::uint8_t>(PetOrder::Attack), at});
  if (!me_->companions.empty()) send(proto::CompanionCommand{static_cast<std::uint8_t>(CompanionOrder::Attack), "", at});
}

bool Robot::has_ill(const MobEntity& m, const AbilityDef& a) {
  return std::any_of(m.buffs.begin(), m.buffs.end(), [&](const ActiveBuff& b) { return b.stack_group == a.stack_group && b.caster == id_ && b.expires_tick > zone_->now() + 20; });
}

// Which song now: the first of those that matter that is about to fade, or else the one that hurts with every beat.
// After three in a row for the creature there is one for themselves, or those would keep each other going for good.
const AbilityDef* Robot::next_song(const MobEntity& m) {
  const auto over = [&](const AbilityDef& a, const auto& buffs) {
    const auto soon = zone_->now() + zone_->ticks(content_.rules.songs.pulse_seconds);
    return std::none_of(buffs.begin(), buffs.end(), [&](const ActiveBuff& b) { return b.stack_group == a.stack_group && b.expires_tick > soon; });
  };
  const bool sleepers = std::any_of(last_foes_.begin(), last_foes_.end(), [&](EntityId id) { return mob(id) && asleep(*mob(id)); });
  const AbilityDef* beat = nullptr;
  const auto of_use = [&](Use u, bool area) -> const AbilityDef* {
    for (const AbilityDef* a : kit_.of(u))
      if (a->song && gem_of(*a) >= 0 && (a->target == TargetType::Area) == area) {
        if (a->has(EffectType::Damage)) beat = a;
        else if (over(*a, m.buffs)) return a;
      }
    return nullptr;
  };
  const auto for_us = [&]() -> const AbilityDef* {  // (the one sung the longest ago, so that each gets its turn)
    const AbilityDef* due = nullptr;
    for (const AbilityDef* a : kit_.of(Use::Song))
      if (gem_of(*a) >= 0 && over(*a, me_->buffs) && (!due || sung_[a] < sung_[due])) due = a;
    return due;
  };
  if (++songs_at_foe_ > 3) {
    songs_at_foe_ = 0;
    if (const AbilityDef* a = for_us()) return a;
  }
  const bool long_yet = hp_of(m) > 0.25f;
  const auto near = std::count_if(last_foes_.begin(), last_foes_.end(), [&](EntityId id) { return mob(id) && horizontal_distance(mob(id)->pos, me_->pos) < 9.0f; });
  if (!sleepers && near >= 2 && crowd(m, 14.0f) < static_cast<int>(last_foes_.size()))  // (nobody near who is not in it yet)
    if (const AbilityDef* a = of_use(Use::SongDot, true)) return a;
  if (long_yet)
    if (const AbilityDef* a = of_use(Use::Slow, false)) return a;
  if (const AbilityDef* a = of_use(Use::SongDot, false); a && long_yet) return a;
  if (const AbilityDef* a = for_us()) return songs_at_foe_ = 0, a;
  return beat ? beat : of_use(Use::SongDot, false);
}

// Out of what is about to land, once it has had the time to notice.
bool Robot::dodge(const std::vector<const MobEntity*>& all) {
  for (const MobEntity* m : all) {
    const auto& w = m->windup;
    if (w.id == 0 || zone_->now() - w.start_tick < zone_->ticks(kStrikeNotice)) continue;
    if (!strikes_cover(w.areas, me_->pos.x, me_->pos.z, 0.3f)) continue;
    float x = 0.0f, z = 0.0f;
    if (!step_out(w.areas, me_->pos.x, me_->pos.z, 0.6f, 40.0f, [&](float px, float pz) { return zone_->nav().empty() || zone_->nav().walkable(px, pz); }, x, z)) continue;
    if (me_->cast.casting()) send(proto::StopCast{});
    go({x, 0.0f, z}, 0.2f);
    return true;
  }
  return false;
}

// ---------------------------------------------------------------- a fight

// From a fight that is being lost, back the way it came, until nothing is after it.
bool Robot::flee(const std::vector<const MobEntity*>& all) {
  if ((control_bits(me_->buffs) & (kControlRoot | kControlMez)) != 0) return false;
  if (now() >= flee_until_) {
    if (now() < tried_["flee"]) return false;
    const float mine = frac(me_->hp, me_->stats.max_hp);
    float theirs = 0.0f;
    bool upon_me = false;
    for (const MobEntity* m : all) {
      theirs += hp_of(*m);
      upon_me |= m->threat.top() == id_;
    }
    if (!upon_me || mine > (all.size() > 1 ? 0.4f : 0.25f) || theirs < mine * 1.2f) return false;
    if (feat_ == feat::kRallied && all.size() == 1 && mine > 0.12f) return false;  // (that low is where they want to be)
    flee_until_ = now() + 25.0;
    say("runs from " + std::to_string(all.size()));
  }
  doing("runs");
  swing(false);
  if (me_->cast.casting()) send(proto::StopCast{});
  // The place on its way here furthest from all of them, though not by way of them.
  const Vec3* to = nullptr;
  float most = 0.0f;
  for (const Vec3& p : trail_) {
    float near = 1e9f;
    for (const MobEntity* m : all) near = std::min(near, horizontal_distance(p, m->pos));
    if (near > most) most = near, to = &p;
  }
  Vec3 aside;
  if ((!to || horizontal_distance(*to, me_->pos) < 5.0f) && now() < away_until_) {  // (they have only just come here)
    to = nullptr;
    trail_.clear();  // (or a few steps on it would lead them back)
    for (int i = 0; i < 16; ++i) {
      const float a = static_cast<float>(i) * 0.3927f;
      const Vec3 at{me_->pos.x + std::sin(a) * 30.0f, 0.0f, me_->pos.z + std::cos(a) * 30.0f};
      if (!zone_->nav().empty() && !zone_->nav().walkable(at.x, at.z)) continue;
      float near = 1e9f;
      for (const MobEntity* m : all) near = std::min(near, horizontal_distance(at, m->pos));
      if (!to || near > most) most = near, aside = at, to = &aside;
    }
  }
  if (!to || horizontal_distance(*to, me_->pos) < 5.0f) {
    flee_until_ = 0.0;
    tried_["flee"] = now() + 60.0;
    return false;
  }
  go(*to, 2.0f);
  return true;
}

bool Robot::lull(const MobEntity& m, const std::vector<const MobEntity*>& all) {
  const AbilityDef* sleep = kit_.best(Use::Mez);
  if (!sleep || gem_of(*sleep) < 0 || all.size() < 2 || !ready(*sleep)) return false;
  const std::uint32_t soon = zone_->now() + 60;
  const auto holds = std::find_if(sleep->effects.begin(), sleep->effects.end(), [](const EffectDef& e) { return e.type == EffectType::Mez; });
  if (holds == sleep->effects.end()) return false;
  for (const MobEntity* o : all) {
    if (o == &m || o->threat.top() != id_ || (holds->max_target_level > 0 && o->def->level > holds->max_target_level)) continue;
    if (std::any_of(o->buffs.begin(), o->buffs.end(), [&](const ActiveBuff& b) { return (b.control() & kControlMez) != 0 && b.expires_tick > soon; })) continue;
    if (now() < tried_["lull " + std::to_string(o->id)]) continue;
    if (horizontal_distance(o->pos, me_->pos) > sleep->range * 0.9f) continue;
    tried_["lull " + std::to_string(o->id)] = now() + 4.0;
    if (!sleep->song) return cast(sleep, o->id);
    if (me_->song.ability == sleep) {  // (the same song once more would only end it)
      if (me_->song.target == o->id) return false;
      send(proto::StopCast{});
    }
    send(proto::CastSpell{static_cast<std::uint8_t>(gem_of(*sleep)), o->id});  // one verse of it lasts a while
    song_at_ = now() + 1.0;
    return true;
  }
  return false;
}

bool Robot::fight() {
  auto all = foes();
  last_foes_.clear();
  for (const MobEntity* m : all) last_foes_.push_back(m->id);
  const MobEntity* m = mob(quarry_);
  if (m && (!can_fight(*m) || (m->def->practice && quarry_for_ != where_in_quest()))) m = nullptr;
  if (!m) quarry_ = 0;
  if (now() < feigned_until_) {  // lying still
    halt();
    return true;
  }
  if (all.empty()) fight_since_ = -1.0;
  else if (fight_since_ < 0.0) fight_since_ = now();
  if (all.empty() && !m) return false;
  doing("fights");
  const bool begun = !all.empty();
  if (m && !begun && now() - quarry_since_ > (m->def->practice ? 180.0 : 40.0)) {  // it cannot be got at
    leave_be_[m->id] = now() + 180.0;
    quarry_ = 0;
    swing(false);
    return false;
  }
  if (!m || (begun && std::find(all.begin(), all.end(), m) == all.end())) {
    // Set upon by something else than what they were after: that first.
    m = nullptr;
    for (const MobEntity* o : all) {
      if (asleep(*o) && all.size() > 1 && std::any_of(all.begin(), all.end(), [](const MobEntity* x) { return !asleep(*x); })) continue;
      if (!m || o->hp < m->hp) m = o;
    }
    if (!m) return false;
    if (quarry_ != m->id) quarry_since_ = now();
    quarry_ = m->id;
  }
  if (me_->sitting) send(proto::SetSitting{false});
  if (begun && now() - fight_since_ > kEndless) {  // nobody wins this
    std::string who;
    for (const MobEntity* o : all) who += " " + o->def->id + (o == m ? "*" : "") + (asleep(*o) ? "(asleep)" : "") + " at " + std::to_string(static_cast<int>(horizontal_distance(o->pos, me_->pos))) + " m,";
    note("a fight without end at " + zone_id_ + ", " + quest_ + " " + feat_ + (to_use_ ? " to use " + to_use_->id : "") + ":" + who);
    fight_since_ = now();
    if (!quest_.empty())
      if (const QuestDef* q = content_.find_quest(quest_)) set_aside(*q, "a fight without end");
    for (const MobEntity* o : all) leave_be_[o->id] = now() + 600.0;
    flee_until_ = away_until_ = now() + 40.0;  // (however well they are)
  }
  if (begun && dodge(all)) return true;
  if (begun && flee(all)) return true;
  if (look_after()) return true;
  if (!feat_.empty() && feat_play(*m, all)) return true;
  if (lull(*m, all)) return true;
  if (to_use_) {
    const EntityId on = to_use_->target == TargetType::Enemy || to_use_->target == TargetType::Area ? m->id : to_use_->target == TargetType::Pet ? me_->pet : id_;
    if (to_use_->position == "behind" && ready(*to_use_)) {
      const Vec3 f = forward_of(m->yaw);
      const Vec3 at{m->pos.x - f.x * 2.0f, 0.0f, m->pos.z - f.z * 2.0f};
      if (go(at, 0.7f) && press(to_use_, on)) return true;
      if (m->threat.top() != id_) return true;
    } else if (press(to_use_, on)) {
      return true;
    }
    if (m->def->practice && to_use_->position.empty()) {
      aim(m->id);
      go(m->pos, now() < blind_until_ ? 2.0f : std::max(2.0f, to_use_->range * 0.7f));
      return true;
    }
  }
  attack(*m, false);
  return true;
}

// Heals themselves, and whoever is with them, when it is time to.
bool Robot::look_after() {
  const AbilityDef* heal = kit_.best(Use::Heal);
  const bool healer = me_->class_def->archetype == "healer";
  const float mine = frac(me_->hp, me_->stats.max_hp);
  if (feat_ == feat::kRallied && fight_since_ >= 0.0) {
    if (!me_->sank) return false;  // not yet: first they are to be all but beaten
    if (mine < 0.55f) {            // and now with everything they have
      if (heal && cast(heal, id_)) return true;
      if (const AbilityDef* tap = kit_.best(Use::Tap); tap && quarry_ != 0 && cast(tap, quarry_)) return true;
      for (const AbilityDef* a : kit_.abilities)
        if (a->target == TargetType::Self && (a->has(EffectType::HealPct) || a->has(EffectType::Heal)) && press(a, id_)) return true;
    }
  }
  if (mine < 0.5f)
    for (const AbilityDef* a : kit_.abilities)
      if (a->target == TargetType::Self && (a->has(EffectType::HealPct) || std::any_of(a->effects.begin(), a->effects.end(), [](const EffectDef& e) { return e.stat == BuffStat::DamageTakenPct && e.base < 0; })) && press(a, id_)) return true;
  if (heal && mine < (healer ? 0.6f : 0.45f) && cast(heal, id_)) return true;
  if (const AbilityDef* h = kit_.best(Use::PetHeal); h && me_->pet != 0 && mine >= 0.45f)
    if (const MobEntity* pet = mob(me_->pet); pet && hp_of(*pet) < 0.5f && cast(h, pet->id)) return true;
  if (!heal || (!healer && mine < 0.6f)) return false;
  const bool brink = feat_ == feat::kBrink, kept = feat_ == feat::kKeptUp || feat_ == feat::kWhole || feat_ == feat::kMend;
  for (const EntityId id : mates()) {
    const MobEntity* m = mob(id);
    if (!m) continue;
    const float left = hp_of(*m);
    if (left < (brink ? 0.29f : kept ? 0.93f : 0.55f) && cast(heal, id)) return true;
  }
  if (feat_ == feat::kWhole && mine < 0.93f) return cast(heal, id_);  // (they themselves count, too)
  return false;
}

void Robot::attack(const MobEntity& m, bool gently) {
  aim(m.id);
  send_mates(m.id);
  const float d = horizontal_distance(me_->pos, m.pos);
  const float mana = frac(me_->mana, me_->stats.max_mana);
  if (kit_.mana && !kit_.melee) {
    bool cast_one = false;
    const bool worth_it = hp_of(m) > 0.25f;
    const auto dots = kit_.of(Use::Dot);
    if (worth_it && !gently)
      for (const AbilityDef* a : kit_.of(Use::Slow))
        if (!cast_one && m.def->level >= me_->level - 1 && !has_ill(m, *a)) cast_one = cast(a, m.id);
    if (worth_it)
      for (const AbilityDef* a : dots)
        if (!cast_one && gem_of(*a) >= 0 && !has_ill(m, *a)) cast_one = cast(a, m.id);
    if (!cast_one && !gently && frac(me_->hp, me_->stats.max_hp) < 0.8f) cast_one = cast(kit_.best(Use::Tap), m.id);
    if (!cast_one) cast_one = cast(kit_.best(Use::Nuke), m.id);
    if (!cast_one && !kit_.best(Use::Nuke)) cast_one = cast(kit_.best(Use::Tap), m.id);
    if (cast_one || me_->cast.casting()) return;
    if (d > 4.0f && mana > 0.1f && zone_->now() < me_->gcd_until + 20) return;
    if (gently) return;
  } else {
    // Their songs, one after another.
    if (now() >= song_at_ && d < 25.0f)
      if (const AbilityDef* a = next_song(m)) {
        if (me_->song.ability != a) send(proto::CastSpell{static_cast<std::uint8_t>(gem_of(*a)), a->beneficial() ? id_ : m.id});
        sung_[a] = now();
        song_at_ = now() + static_cast<double>(content_.rules.songs.pulse_seconds);
      }
    if (kit_.mana && !gently && mana > 0.2f && hp_of(m) > 0.3f) {
      for (const AbilityDef* a : kit_.of(Use::Dot))
        if (gem_of(*a) >= 0 && d < a->range * 0.8f && !has_ill(m, *a) && cast(a, m.id)) return;
      if (const AbilityDef* a = kit_.best(Use::Nuke); a && d < a->range * 0.8f && mana > 0.4f && cast(a, m.id)) return;
      if (const AbilityDef* a = kit_.best(Use::Tap); a && d < a->range * 0.8f && cast(a, m.id)) return;
    }
  }
  // Hand to hand.
  if (d > 2.4f) go(m.pos, 1.8f);
  else {
    halt();
    face(m.pos);
  }
  if (d < 8.0f) swing(true);
  if (gently) return;
  for (const AbilityDef* a : kit_.abilities) {
    if (a->has(EffectType::FeignDeath) || a->has(EffectType::Hide) || a->has(EffectType::Sneak) || a->has(EffectType::Track) || a->has(EffectType::PickLock)) continue;
    if (a->target == TargetType::Enemy) {
      if (a->has(EffectType::ThreatDrop) || (a->has(EffectType::Taunt) && m.threat.top() == id_)) continue;
      if (!a->requires_weapon.empty() && !me_->inv.equip[static_cast<std::size_t>(EquipSlot::Ammo)].count) continue;
      if (press(a, m.id) && a->gcd) return;
    } else if ((a->target == TargetType::Self && hp_of(m) > 0.5f && m.def->level >= me_->level && a->type == "discipline") ||
               (a->has(EffectType::RestoreEndurancePct) && frac(me_->endurance, me_->stats.max_endurance) < 0.4f)) {
      press(a, id_);
    }
  }
}

// What a feat asks for that is not simply to fight. False: fight on as ever.
bool Robot::feat_play(const MobEntity& m, const std::vector<const MobEntity*>& all) {
  const float d = horizontal_distance(me_->pos, m.pos);
  const auto with = mates();
  const bool begun = std::find(all.begin(), all.end(), &m) != all.end();
  const EntityId top = m.threat.top();
  const bool mine = top == id_;
  const auto wait_by = [&](float at) {  // stands off, and lets the others do it
    swing(false);
    aim(m.id);
    send_mates(m.id);
    if (d > at + 4.0f) go(m.pos, at);
    else halt(), face(m.pos);
    return true;
  };
  const auto reach_out = [&](const MobEntity& at) {  // something that reaches it from afar
    for (const Use u : {Use::Nuke, Use::Dot, Use::Tap, Use::Slow, Use::Snare, Use::Root})
      if (const AbilityDef* a = kit_.best(u); a && gem_of(*a) >= 0 && a->range >= 20.0f && ready(*a)) return cast(a, at.id, 0.9f), true;
    for (const AbilityDef* a : kit_.abilities)
      if (a->target == TargetType::Enemy && a->range >= 15.0f && ready(*a)) {
        if (horizontal_distance(me_->pos, at.pos) > a->range * 0.9f) return go(at.pos, a->range * 0.85f), true;
        if (press(a, at.id)) return true;
      }
    return false;
  };
  const auto another = [&](float within, bool awake) {  // one more, near this one
    const MobEntity* best = nullptr;
    zone_->for_each_mob([&](const MobEntity& o) {
      if (o.id == m.id || !can_fight(o) || o.def->practice || horizontal_distance(o.pos, m.pos) > within || o.def->level > me_->level + 3 || (by_themselves() && !fit(o, false))) return;
      if (con_color(me_->level, o.def->level, content_.rules.con) == Con::Grey || (awake && asleep(o))) return;
      if (!best || horizontal_distance(o.pos, m.pos) < horizontal_distance(best->pos, m.pos)) best = &o;
    });
    return best;
  };

  if (feat_ == feat::kPull) {
    if (begun) return false;
    if (d < 13.0f) return leave_be_[m.id] = now() + 20.0, quarry_ = 0, true;
    aim(m.id);
    return reach_out(m);
  }
  if (feat_ == feat::kGuard) {
    const AbilityDef* taunt = kit_.ability_with(EffectType::Taunt);
    if (!begun) return false;
    if (mine) {  // hands off until it turns on them
      if (frac(me_->hp, me_->stats.max_hp) < 0.4f) return false;
      return wait_by(3.0f);
    }
    if (top != 0 && taunt && ready(*taunt)) {
      if (d > taunt->range * 0.9f) return go(m.pos, 3.0f), true;
      return press(taunt, m.id);
    }
    return wait_by(3.0f);
  }
  if (feat_ == feat::kShed) {
    if (!begun || !mine) return false;
    for (const AbilityDef* a : kit_.abilities)
      for (const EffectDef& e : a->effects)
        if (e.type == EffectType::ThreatDrop && ready(*a)) {  // once what it leaves them is less than what somebody else has done
          const double left = 1.0 - static_cast<double>(e.value) / 100.0;
          if (std::any_of(with.begin(), with.end(), [&](EntityId id) { return m.threat.threat_of(id) > 1.15 * left * m.threat.threat_of(id_); })) return press(a, m.id);
        }
    return false;
  }
  if (feat_ == feat::kFront) {
    const AbilityDef* taunt = kit_.ability_with(EffectType::Taunt);
    if (!begun) {
      if (d > 25.0f) return false;
      return attack(m, true), true;
    }
    if (!mine && taunt && d <= taunt->range && press(taunt, m.id)) return true;
    return false;
  }
  if (feat_ == feat::kBehind || feat_ == feat::kPetWin || (feat_ == feat::kUntouched && !with.empty())) {
    if (mine) return frac(me_->hp, me_->stats.max_hp) < 0.5f ? false : wait_by(kit_.melee ? 3.0f : 18.0f);
    if (!begun || hp_of(m) > (feat_ == feat::kBehind ? 0.7f : 0.6f)) return wait_by(kit_.melee ? 4.0f : 20.0f);
    const double lead = top != 0 ? m.threat.threat_of(top) : 0.0;
    if (m.threat.threat_of(id_) > 0.55 * lead && hp_of(m) > 0.12f) return wait_by(kit_.melee ? 3.0f : 18.0f);
    return attack(m, !kit_.melee), true;
  }
  if (feat_ == feat::kKeptUp || feat_ == feat::kWhole || feat_ == feat::kBrink || feat_ == feat::kMend) {
    if (with.empty()) return false;
    if (mine && begun && frac(me_->hp, me_->stats.max_hp) < 0.6f) return false;
    return wait_by(15.0f);  // (look_after does the rest)
  }
  if (const AbilityDef* fall = feat_ == feat::kManyStruck ? kit_.best(Use::AreaNuke) : nullptr; fall && fall->range >= 20.0f && gem_of(*fall) >= 0) {
    // What falls from the sky: on the thick of them, wherever that is; else each is called over from where it stands.
    if (me_->cast.casting()) return true;
    const auto worth = [&](const MobEntity& o) { return can_fight(o) && !o.def->practice && o.def->level <= me_->level + 3 && con_color(me_->level, o.def->level, content_.rules.con) != Con::Grey; };
    const MobEntity* thick = nullptr;
    zone_->for_each_mob([&](const MobEntity& o) {
      if (thick || !worth(o) || horizontal_distance(o.pos, me_->pos) > 45.0f) return;
      int by = 0;
      zone_->for_each_mob([&](const MobEntity& x) { by += worth(x) && horizontal_distance(x.pos, o.pos) < fall->radius - 1.0f; });
      if (by >= 3) thick = &o;  // (itself among them)
    });
    if (thick && ready(*fall)) return aim(thick->id), swing(false), cast(fall, thick->id), true;
    if (thick && (me_->mana >= fall->cost || !begun) && frac(me_->hp, me_->stats.max_hp) > 0.45f) return swing(false), true;  // (in a moment)
    if (thick || frac(me_->hp, me_->stats.max_hp) < 0.6f || (begun && me_->mana < fall->cost)) return false;
    if (all.size() < 3) {
      const MobEntity* next = begun ? nullptr : &m;
      if (begun)
        zone_->for_each_mob([&](const MobEntity& o) {
          if (!worth(o) || o.threat.contains(id_) || horizontal_distance(o.pos, me_->pos) > 45.0f) return;
          if (!next || horizontal_distance(o.pos, me_->pos) < horizontal_distance(next->pos, me_->pos)) next = &o;
        });
      if (next) return aim(next->id), reach_out(*next);
    }
    return false;
  }
  if (feat_ == feat::kHoldTwo || feat_ == feat::kHoldThree || feat_ == feat::kManyStruck) {
    const std::size_t want = feat_ == feat::kHoldTwo ? 2 : 3;
    const std::size_t at_me = static_cast<std::size_t>(std::count_if(all.begin(), all.end(), [&](const MobEntity* o) { return o->threat.top() == id_ && horizontal_distance(o->pos, me_->pos) < 18.0f; }));
    if (at_me < want) {
      if (const AbilityDef* roar = kit_.ability_with(EffectType::AreaThreat); roar && begun && all.size() >= want && press(roar, id_)) return true;
      const MobEntity* next = nullptr;
      if (!begun) return false;
      zone_->for_each_mob([&](const MobEntity& o) {
        if (!can_fight(o) || o.def->practice || o.threat.contains(id_) || horizontal_distance(o.pos, me_->pos) > 30.0f || o.def->level > me_->level + 3) return;
        if (con_color(me_->level, o.def->level, content_.rules.con) == Con::Grey) return;
        if (!next || horizontal_distance(o.pos, me_->pos) < horizontal_distance(next->pos, me_->pos)) next = &o;
      });
      if (!next || frac(me_->hp, me_->stats.max_hp) < 0.5f) return false;
      aim(next->id);
      const AbilityDef* taunt = kit_.ability_with(EffectType::Taunt);
      if (taunt && horizontal_distance(next->pos, me_->pos) <= taunt->range * 0.9f && press(taunt, next->id)) return true;
      go(next->pos, 1.8f);
      swing(true);
      return true;
    }
    if (feat_ != feat::kManyStruck) return false;
    for (const Use u : {Use::AreaNuke, Use::SongDot})
      for (const AbilityDef* a : kit_.of(u))
        if (a->target == TargetType::Area && cast(a, m.id)) return true;
    return false;
  }
  if (feat_ == feat::kCaught) {
    if (!begun || hp_of(m) > (kit_.melee ? 0.45f : 0.6f)) return false;
    for (const Use u : {Use::Root, Use::Snare})
      if (const AbilityDef* a = kit_.best(u); a && gem_of(*a) >= 0) {
        if (has_ill(m, *a)) return false;
        if (a->song) {
          if (me_->song.ability != a || me_->song.target != m.id) {
            if (me_->song.ability == a) send(proto::StopCast{});  // (the same song once more would only end it)
            cast(a, m.id);
          } else if (horizontal_distance(me_->pos, m.pos) > a->range * 0.8f) {
            go(m.pos, 1.8f);
          }
          song_at_ = now() + 2.0 * static_cast<double>(content_.rules.songs.pulse_seconds);  // (no other song meanwhile)
          if (hp_of(m) < 0.3f) swing(false);
          return hp_of(m) < 0.3f;
        }
        return cast(a, m.id) || hp_of(m) < 0.4f;  // (it holds back rather than kill it loose)
      }
    if (const AbilityDef* a = kit_.ability_with(EffectType::Snare); a && !has_ill(m, *a)) return press(a, m.id) || hp_of(m) < 0.3f;
    return false;
  }
  if (feat_ == feat::kUntouched) {  // alone: held at arm's length
    const AbilityDef* root = kit_.best(Use::Root);
    if (!root || gem_of(*root) < 0) return false;
    const bool held = std::any_of(m.buffs.begin(), m.buffs.end(), [&](const ActiveBuff& b) { return (b.control() & kControlRoot) != 0 && b.expires_tick > zone_->now() + 30; });
    if (!held) {
      if (cast(root, m.id)) return true;
      if (d > 8.0f && ready(*root)) return true;
    }
    if (d < 9.0f && begun) {  // out of its reach
      const float dx = me_->pos.x - m.pos.x, dz = me_->pos.z - m.pos.z, l = std::max(0.1f, std::hypot(dx, dz));
      go({me_->pos.x + dx / l * 14.0f, 0.0f, me_->pos.z + dz / l * 14.0f}, 1.0f);
      return true;
    }
    aim(m.id);
    if (!cast(kit_.best(Use::Nuke), m.id)) {
      for (const AbilityDef* a : kit_.of(Use::Dot))
        if (!has_ill(m, *a) && cast(a, m.id)) return true;
      for (const AbilityDef* a : kit_.abilities)
        if (a->target == TargetType::Enemy && a->range >= 15.0f && press(a, m.id)) return true;
    }
    return true;
  }
  if (feat_ == feat::kTwoIlls || feat_ == feat::kThreeIlls) {
    for (const AbilityDef* a : kit_.of(Use::Dot))
      if (gem_of(*a) >= 0 && !has_ill(m, *a)) return cast(a, m.id) || me_->cast.casting() || me_->mana >= a->cost;
    return false;
  }
  if (feat_ == feat::kSlept) {
    const AbilityDef* sleep = kit_.best(Use::Mez);
    if (!sleep || gem_of(*sleep) < 0) return false;
    if (asleep(m)) return swing(false), halt(), true;
    if (begun && now() < tried_["slept"]) return false;  // it has woken: now it may be fought
    if (cast(sleep, m.id)) {
      tried_["slept"] = now() + 60.0;
      swing(false);
    }
    return true;
  }
  if (feat_ == feat::kAsleepWin || feat_ == feat::kTwoAsleep) {
    const AbilityDef* sleep = kit_.best(Use::Mez);
    if (!sleep || gem_of(*sleep) < 0) return false;
    const auto lasts = [&](const MobEntity& o) {
      return std::any_of(o.buffs.begin(), o.buffs.end(), [&](const ActiveBuff& b) { return (b.control() & kControlMez) != 0 && b.expires_tick > zone_->now() + 80; });
    };
    if (const MobEntity* other = another(35.0f, false)) {
      if (!lasts(*other)) return cast(sleep, other->id) || ready(*sleep) || hp_of(m) < 0.4f;
      if (feat_ == feat::kTwoAsleep && !lasts(m)) return cast(sleep, m.id), true;
      if (feat_ == feat::kTwoAsleep) return swing(false), true;
    }
    return false;
  }
  if (feat_ == feat::kThreeAsleep) {  // into the midst of them, and up with the lights
    const AbilityDef* lights = kit_.best(Use::AreaMez);
    const AbilityDef* sleep = kit_.best(Use::Mez);
    if (!lights || gem_of(*lights) < 0) return false;
    int awake = 0, sleeping = 0;
    const MobEntity* stirs = nullptr;
    zone_->for_each_mob([&](const MobEntity& o) {
      if (!can_fight(o) || o.def->practice || horizontal_distance(o.pos, me_->pos) > 11.0f || con_color(me_->level, o.def->level, content_.rules.con) == Con::Grey) return;
      if (asleep(o)) ++sleeping;
      else ++awake, stirs = &o;
    });
    if (sleeping >= 3 || (sleeping > 0 && awake == 0)) return swing(false), halt(), true;
    if (ready(*lights) && sleeping + awake >= 3) return swing(false), cast(lights, m.id), true;
    if (sleeping > 0 && stirs && sleep && gem_of(*sleep) >= 0) return swing(false), cast(sleep, stirs->id), true;
    if (!ready(*lights) || frac(me_->hp, me_->stats.max_hp) < 0.5f || crowd(m, 22.0f) < 2) return false;
    if (d <= 4.0f && all.size() < 3) return false;  // (the others stay where they are: this one alone, then)
    aim(m.id);
    swing(false);
    if (d > 4.0f) go(m.pos, 3.0f);
    return true;
  }
  if (feat_ == feat::kWearied) {  // slow of hand at the end, whatever else happens
    if (!begun || hp_of(m) > 0.5f) return false;
    const AbilityDef* slow = kit_.best(Use::Slow);
    if (slow && gem_of(*slow) >= 0) {
      if (has_ill(m, *slow)) return false;
      if (!slow->song) return cast(slow, m.id) || (!mine && hp_of(m) < 0.3f);
      if (me_->song.ability != slow && ready(*slow)) send(proto::CastSpell{static_cast<std::uint8_t>(gem_of(*slow)), m.id});
      song_at_ = now() + 2.0 * static_cast<double>(content_.rules.songs.pulse_seconds);  // (no other song meanwhile)
      return false;
    }
    if (const AbilityDef* a = kit_.ability_with(EffectType::Slow); a && !has_ill(m, *a)) return press(a, m.id);
    return false;
  }
  if (feat_ == feat::kFeigned) {
    const AbilityDef* feign = kit_.ability_with(EffectType::FeignDeath);
    if (!feign || !begun || !mine || d > 12.0f) return false;
    if (!ready(*feign)) return false;
    swing(false);
    halt();
    if (press(feign, id_)) feigned_until_ = now() + 9.0 + static_cast<double>(feign->cast_time);
    return true;
  }
  if (feat_ == feat::kFled) {
    const AbilityDef* fear = kit_.best(Use::Fear);
    if (!fear || gem_of(*fear) < 0 || hp_of(m) > 0.4f) return false;
    if (!has_ill(m, *fear)) return cast(fear, m.id) || hp_of(m) < 0.3f;
    return false;
  }
  if (by_themselves()) {  // no hurry to end it
    if (!begun) return false;
    send_mates(m.id);  // (keeps them out of it)
    const float left = frac(me_->hp, me_->stats.max_hp);
    if (feat_ == feat::kStandFast ? left < 0.4f || me_->pressed_since == 0 : me_->sank && left > 0.55f) return false;
    if (me_->song.ability && hp_of(m) < 0.25f) send(proto::StopCast{});
    if (hp_of(m) < 0.5f && all.size() == 1 && left > 0.5f && !me_->sank)  // what shields them wears it down: the next one, then, before it falls
      if (const MobEntity* o = another(35.0f, false)) {
        aim(o->id);
        if (reach_out(*o)) return true;
        go(o->pos, 1.8f);
        return true;
      }
    swing(hp_of(m) > 0.75f);  // (and no slow poison, which would end it)
    aim(m.id);
    if (d > 2.4f) go(m.pos, 1.8f);
    else halt(), face(m.pos);
    return true;
  }
  if (feat_ == feat::kTwoAtOnce) {  // both worn down together, and then one straight after the other
    const MobEntity* other = nullptr;
    for (const MobEntity* o : all)
      if (o != &m && (!other || o->hp < other->hp)) other = o;
    if (!other && begun && hp_of(m) > 0.35f && frac(me_->hp, me_->stats.max_hp) > 0.5f)
      if (const MobEntity* o = another(35.0f, false)) {
        aim(o->id);
        if (reach_out(*o)) return true;
        go(o->pos, kit_.melee ? 1.8f : 15.0f);
        return true;
      }
    if (other && hp_of(m) < 0.25f && hp_of(*other) > 0.25f) return attack(*other, false), true;
    return false;
  }
  if (feat_ == feat::kOneDown) {
    const MobEntity* other = nullptr;
    for (const MobEntity* o : all)
      if (o != &m) other = o;
    if (!other && begun)
      if (const MobEntity* o = another(30.0f, false)) {  // wakes a second one, with a touch
        aim(o->id);
        if (reach_out(*o)) return true;
        go(o->pos, 1.8f);
        swing(true);
        return true;
      }
    return false;
  }
  return false;
}

// ---------------------------------------------------------------- the hunt

// Goes for one of `which` that is in sight, else to where they live. False: nowhere to go.
bool Robot::hunt(const std::function<bool(const MobEntity&)>& which, const std::vector<Spot>& spots, bool asked_for, int together) {
  const MobEntity* best = nullptr;
  float least = 1e9f;
  zone_->for_each_mob([&](const MobEntity& m) {
    if (!which(m) || !fit(m, asked_for)) return;
    const int by = crowd(m, 14.0f);
    float cost = horizontal_distance(m.pos, me_->pos) + 18.0f * static_cast<float>(std::max(0, by + 1 - together)) + 12.0f * static_cast<float>(std::max(0, m.def->level - me_->level));
    if (by + 1 < together) cost += 60.0f * static_cast<float>(together - by - 1);
    if (cost < least) {
      least = cost;
      best = &m;
    }
  });
  if (best) {
    quarry_ = best->id;
    quarry_since_ = now();
    quarry_for_ = where_in_quest();
    spot_since_ = -1.0;
    if (kit_.melee && feat_ != feat::kPull) go(best->pos, 1.8f);
    return true;
  }
  if (spots.empty()) return false;
  doing("seeks");
  const Spot& s = spots[spot_ % spots.size()];
  const Vec3 at{s.x, 0.0f, s.z};
  if (spot_since_ < 0.0) {
    if (go(at, std::max(4.0f, std::min(12.0f, s.radius))) || stuck_ > 6) {
      stuck_ = 0;
      spot_since_ = now();
    }
  } else if (now() - spot_since_ > (spots.size() > 1 ? 12.0 : 45.0)) {
    ++spot_;
    spot_since_ = -1.0;
  }
  return true;
}

// Nobody goes back a third time, of their own accord, to what has killed them twice; a level later they may.
bool Robot::dreads(const std::string& mob) const {
  const auto it = dreads_.find(mob);
  return it != dreads_.end() && it->second.deaths >= 2 && me_->level <= it->second.level;
}

// Nothing to be done but to fight whatever suits them.
bool Robot::grind() {
  // It goes badly: with somebody at their side, then, if they can pay for it.
  if (me_->level >= content_.companions.rules.min_level && std::any_of(dreads_.begin(), dreads_.end(), [&](const auto& d) { return dreads(d.first); }) && me_->coin > 3 * companion_fee(content_.companions.rules, me_->level) && !company(1, me_->class_def->archetype != "healer")) return true;
  const auto suits = [&](const MobSpawn& s) {
    const MobDef* d = content_.find_mob(s.mob);
    const int under = feat_ == feat::kStandFast ? 3 : by_themselves() ? 1 : 0;  // (as in fit)
    return d && !d->civilian && !d->guard && !d->practice && !d->boss && d->level <= me_->level - under && d->level >= me_->level - 4 - under && (under == 0 || con_color(me_->level, d->level, content_.rules.con) != Con::Grey) && !dreads(d->id);
  };
  const ZoneDef* best = nullptr;
  float least = 1e9f;
  for (const auto& z : content_.zones) {
    if (z.kind != "outdoor" || me_->level < z.level_min - 1 || std::none_of(z.spawns.begin(), z.spawns.end(), suits)) continue;
    const int off = zones_off(z.id);
    if (off > 90) continue;
    const float cost = static_cast<float>(off) * 2.0f + 3.0f * static_cast<float>(std::max(0, me_->level - z.level_max)) + 0.5f * static_cast<float>(std::max(0, z.level_min - me_->level));
    if (cost < least) {
      least = cost;
      best = &z;
    }
  }
  if (!best) return false;
  if (!go_zone(best->id)) return true;
  std::vector<Spot> spots;
  for (const auto& s : best->spawns)
    if (suits(s)) spots.push_back({s.x, s.z, std::max(6.0f, s.radius)});
  if (spots.empty()) return false;
  if (spot_for_ != "grind " + zone_id_) {
    spot_for_ = "grind " + zone_id_;
    std::size_t near = 0;
    for (std::size_t i = 1; i < spots.size(); ++i)
      if (std::hypot(spots[i].x - me_->pos.x, spots[i].z - me_->pos.z) < std::hypot(spots[near].x - me_->pos.x, spots[near].z - me_->pos.z)) near = i;
    spot_ = near;
    spot_since_ = -1.0;
  }
  return hunt([](const MobEntity&) { return true; }, spots, false);
}

}  // namespace ef::playthrough
