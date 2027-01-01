// Phase 82: what the robot player makes of what its character knows: which spells to have in the gems, what each is for,
// which abilities to press, and which of two things to wear is the better.
#pragma once

#include <string>
#include <vector>

#include "game/zone.hpp"

namespace ef::playthrough {

using game::AbilityDef;
using game::Content;
using game::PlayerEntity;

// A spell by what one wants of it.
enum class Use : std::uint8_t { Nuke, Dot, Heal, PetHeal, Tap, Slow, Root, Snare, Mez, AreaMez, Fear, Charm, Pet, SelfBuff, FriendBuff, PetBuff, Song, SongDot, AreaNuke, Feign, Other };
Use use_of(const AbilityDef& a);

// Everything the character can do now, spells and abilities alike, the best rank of each line.
struct Kit {
  std::vector<const AbilityDef*> spells;     // known, the best of each line, highest level first
  std::vector<const AbilityDef*> abilities;  // pressed, not cast
  bool melee = false;   // fights hand to hand by trade
  bool mana = false;    // lives by it
  std::vector<const AbilityDef*> of(Use u) const;  // the spells for it
  const AbilityDef* best(Use u) const;
  const AbilityDef* ability_with(game::EffectType t) const;
};
// It asks for something that lives only where a raid may go.
bool for_raids(const game::Content& c, const game::QuestDef& q);

Kit kit_of(const Content& c, const PlayerEntity& p);

// Which spells to memorize: what is asked for first, then the bread and butter.
std::vector<const AbilityDef*> gems_for(const Content& c, const PlayerEntity& p, const Kit& k, const std::vector<const AbilityDef*>& wanted);

// How good a thing is to this character in that slot (0: of no use).
float worth(const PlayerEntity& p, const game::ItemDef& it, game::EquipSlot slot);

}  // namespace ef::playthrough
