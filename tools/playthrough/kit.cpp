#include "kit.hpp"

#include <algorithm>
#include <map>

#include "game/spells.hpp"

namespace ef::playthrough {

using namespace ef::game;

Use use_of(const AbilityDef& a) {
  const auto buffs = [&] {
    return !a.effects.empty() && std::all_of(a.effects.begin(), a.effects.end(), [](const EffectDef& e) {
      return e.type == EffectType::Buff && e.stat != BuffStat::Invisible && e.stat != BuffStat::MoveSpeedPct && e.stat != BuffStat::MountSpeedPct;
    });
  };
  if (a.has(EffectType::SummonPet)) return Use::Pet;
  if (a.has(EffectType::Charm)) return Use::Charm;
  if (a.has(EffectType::Mez)) return a.target == TargetType::Area ? Use::AreaMez : Use::Mez;
  if (a.has(EffectType::FeignDeath)) return Use::Feign;
  if (a.target == TargetType::Area && a.has(EffectType::Damage)) return Use::AreaNuke;
  if (a.target == TargetType::Enemy) {
    if (!a.requires_body.empty()) return Use::Other;
    if (a.song) return a.has(EffectType::Dot) || a.has(EffectType::Damage) ? Use::SongDot : a.has(EffectType::Slow) ? Use::Slow : a.has(EffectType::Snare) ? Use::Snare : Use::Other;
    if (a.has(EffectType::Fear)) return Use::Fear;
    if (a.has(EffectType::Lifetap)) return Use::Tap;
    if (a.has(EffectType::Dot) || a.has(EffectType::Drain)) return Use::Dot;
    if (a.has(EffectType::Damage) && a.type == "nuke") return Use::Nuke;
    if (a.has(EffectType::Slow)) return Use::Slow;
    if (a.has(EffectType::Root)) return Use::Root;
    if (a.has(EffectType::Snare)) return Use::Snare;
    return Use::Other;
  }
  if (a.song) return a.has(EffectType::Buff) || a.has(EffectType::Hot) ? Use::Song : a.target == TargetType::Area ? Use::SongDot : Use::Other;
  if (a.has(EffectType::Heal) || a.has(EffectType::Hot)) return a.target == TargetType::Pet ? Use::PetHeal : a.target == TargetType::Friendly || a.target == TargetType::Self ? Use::Heal : Use::Other;
  if (buffs() && a.lasting_seconds() >= 60.0f) return a.target == TargetType::Pet ? Use::PetBuff : a.target == TargetType::Friendly ? Use::FriendBuff : a.target == TargetType::Self ? Use::SelfBuff : Use::Other;
  return Use::Other;
}

std::vector<const AbilityDef*> Kit::of(Use u) const {
  std::vector<const AbilityDef*> out;
  for (const AbilityDef* a : spells)
    if (use_of(*a) == u) out.push_back(a);
  return out;
}

const AbilityDef* Kit::best(Use u) const {
  const AbilityDef* out = nullptr;
  for (const AbilityDef* a : spells) {
    if (use_of(*a) != u) continue;
    // Of heals a direct one comes before one that takes its time.
    if (!out || (u == Use::Heal && a->has(EffectType::Heal) && !out->has(EffectType::Heal))) out = a;
  }
  return out;
}

const AbilityDef* Kit::ability_with(EffectType t) const {
  for (const auto* list : {&abilities, &spells})
    for (const AbilityDef* a : *list)
      if (a->has(t)) return a;
  return nullptr;
}

bool for_raids(const Content& c, const QuestDef& q) {
  return std::any_of(q.steps.begin(), q.steps.end(), [&](const QuestStepDef& s) {
    bool raid = false, elsewhere = false;
    for (const auto& z : c.zones)
      for (const auto& at : z.spawns)
        for (const auto& mob : s.quarry())
          if (at.mob == mob || at.rare == mob) (z.raid ? raid : elsewhere) = true;
    return raid && !elsewhere;
  });
}

Kit kit_of(const Content& c, const PlayerEntity& p) {
  Kit k;
  const ClassDef& cd = *p.class_def;
  k.melee = cd.archetype == "tank" || cd.archetype == "hybrid" || cd.archetype == "melee";
  k.mana = p.stats.max_mana > 0;
  std::map<std::string, const AbilityDef*> best;
  for (const auto& id : p.spellbook) {
    const AbilityDef* a = c.find_spell(id);
    if (!a || a->level > p.level) continue;
    const AbilityDef*& slot = best[a->stack_group];
    if (!slot || a->rank > slot->rank || (a->rank == slot->rank && a->level > slot->level)) slot = a;
  }
  for (const auto& [group, a] : best) k.spells.push_back(a);
  std::stable_sort(k.spells.begin(), k.spells.end(), [](const AbilityDef* a, const AbilityDef* b) { return a->level > b->level; });
  for (const AbilityDef* a : c.abilities_for(p.class_id))
    if (a->level <= p.level && !a->passive()) k.abilities.push_back(a);
  std::stable_sort(k.abilities.begin(), k.abilities.end(), [](const AbilityDef* a, const AbilityDef* b) { return a->level > b->level; });
  return k;
}

std::vector<const AbilityDef*> gems_for(const Content& c, const PlayerEntity& p, const Kit& k, const std::vector<const AbilityDef*>& wanted) {
  const auto room = static_cast<std::size_t>(std::min<int>(gem_count(p.level, c.rules.spells), static_cast<int>(kMaxGems)));
  std::vector<const AbilityDef*> out;
  const auto add = [&](const AbilityDef* a) {
    if (a && out.size() < room && std::find(out.begin(), out.end(), a) == out.end()) out.push_back(a);
  };
  for (const AbilityDef* a : wanted)
    if (std::find(p.spellbook.begin(), p.spellbook.end(), a->id) != p.spellbook.end()) add(a);
  const auto songs = k.of(Use::Song);
  add(k.best(Use::SongDot));
  if (!songs.empty()) {
    // What a Bard alone lives by: what slows the other's hand, what mends their own wounds, what quickens their blade,
    // and the songs that hurt (one of them everybody near).
    if (const AbilityDef* slow = k.best(Use::Slow); slow && slow->song) add(slow);
    for (const BuffStat s : {BuffStat::HpRegen, BuffStat::AttackSpeedPct})
      if (const auto it = std::find_if(songs.begin(), songs.end(), [&](const AbilityDef* a) { return std::any_of(a->effects.begin(), a->effects.end(), [&](const EffectDef& e) { return e.type == EffectType::Buff && e.stat == s; }); }); it != songs.end()) add(*it);
    for (const AbilityDef* a : k.of(Use::SongDot)) add(a);
    add(songs.front());
  }
  add(k.best(Use::Pet));
  add(k.best(Use::Heal));
  add(k.best(Use::Nuke));
  add(k.best(Use::Mez));
  const auto dots = k.of(Use::Dot);
  if (!dots.empty()) add(dots.front());
  add(k.best(Use::Tap));
  if (!k.melee) add(k.best(Use::Root));
  add(k.best(Use::Slow));
  if (dots.size() > 1) add(dots[1]);
  if (songs.size() > 1) add(songs[1]);
  if (k.best(Use::Pet)) add(k.best(Use::PetHeal));
  for (const Use u : {Use::SelfBuff, Use::FriendBuff})
    for (const AbilityDef* a : k.of(u)) add(a);
  if (k.best(Use::Pet))
    for (const AbilityDef* a : k.of(Use::PetBuff)) add(a);
  return out;
}

float worth(const PlayerEntity& p, const ItemDef& it, EquipSlot slot) {
  const bool melee = p.class_def->archetype == "tank" || p.class_def->archetype == "hybrid" || p.class_def->archetype == "melee";
  const bool mana = p.stats.max_mana > 0;
  const StatBlock& s = it.stats;
  float v = static_cast<float>(it.ac) + 0.4f * static_cast<float>(it.hp) + (mana ? 0.4f * static_cast<float>(it.mana) : 0.0f);
  v += static_cast<float>(s.sta) + (melee ? static_cast<float>(s.str + s.dex + s.agi) : 0.0f) + (mana ? static_cast<float>(s.wis + s.intel) : 0.0f) + static_cast<float>(it.haste);
  if (it.damage > 0 && it.delay > 0.0f) {
    const float dps = static_cast<float>(it.damage) / it.delay;
    v += dps * (slot == EquipSlot::Primary ? (melee ? 12.0f : 2.0f) : slot == EquipSlot::Secondary ? (melee ? 5.0f : 0.0f) : 1.0f);
  }
  return v;
}

}  // namespace ef::playthrough
