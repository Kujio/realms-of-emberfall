// Phase 62: hired companions. A recruiter in each city offers its people; whoever is hired fills an empty place in the
// group for a while. This file is the content (content/companions.json) and the pure, unit-tested rules: what one costs,
// who has a place in the group, how strong one is, and how a player's hired companions are saved. How they behave in the
// world is in zone_companions.cpp.
#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace ef::game {

struct Content;
struct AbilityDef;
struct MobDef;
struct MobStats;

enum class CompanionRole : std::uint8_t { Tank, Healer, Caster, Archer };
bool parse_companion_role(std::string_view name, CompanionRole& out);

struct CompanionRules {
  int min_level = 5;
  int max_hired = 3;               // at once, by one player
  float contract_seconds = 7200;   // of time in the world with the companion at one's side
  float warn_seconds = 600;        // says so when this much is left
  float fee_per_level = 20.0f;     // copper: fee_per_level * L + fee_quad * L^2
  float fee_quad = 6.0f;
  float xp_weight = 0.6f;          // of a member, when a kill's experience is split
  float recover_seconds = 90;      // a fallen one is away this long (out of a fight)
  float react_min = 0.5f;          // seconds before it steps out of a strike
  float react_max = 1.1f;
  float slow_chance = 0.1f;        // of the times it is slow_extra later still
  float slow_extra = 0.9f;
  float heal_below = 0.75f;        // a healer heals who has less than this share of their health
  float nuke_mana = 0.5f;          // and fights along while it has more than this share of its mana
  float teleport_distance = 60.0f; // left this far behind, out of a fight, it is simply there again
};

struct CompanionKindDef {
  std::string id;
  std::string name;
  CompanionRole role = CompanionRole::Tank;
  std::string class_id;  // whose stats, common gear and abilities it has
  std::string description;
  std::string seen_in;  // the chest piece it is drawn in, whatever it fights in ("" = that one)
  float hp_mult = 1.0f;  // shares of a player's
  float damage_mult = 1.0f;
  float heal_mult = 1.0f;
  float threat_mult = 1.0f;
  float range = 0.0f;  // how far off it fights (0 = hand to hand)
  // What it uses, weakest first: the best its level allows (strikes: each as it is ready).
  std::vector<std::string> taunts, roars, strikes, heals, nukes;
};

struct CompanionDef {
  std::string id;
  std::string name;
  std::string kind;
  std::string race;
  std::uint8_t gender = 0;  // 0 = female, 1 = male
  std::string zone;         // whose recruiter offers them
  std::string text;
  std::string greeting;
};

enum class CompanionLine : std::uint8_t { Attack, Follow, Hold, StandDown, Back, Warn, Renew, Farewell };
inline constexpr std::array<const char*, 8> kCompanionLineNames{"attack", "follow", "hold", "stand_down", "back", "warn", "renew", "farewell"};

struct CompanionContent {
  CompanionRules rules;
  std::vector<CompanionKindDef> kinds;
  std::vector<CompanionDef> people;
  std::array<std::vector<std::string>, kCompanionLineNames.size()> lines;

  const CompanionKindDef* find_kind(std::string_view id) const;
  const CompanionDef* find(std::string_view id) const;
};

// CompanionCommand.command values, and how one stands (CompanionInfo.mode).
enum class CompanionOrder : std::uint8_t { Attack = 0, Follow = 1, Hold = 2, StandDown = 3, Dismiss = 4, Renew = 5 };
enum class CompanionMode : std::uint8_t { Follow = 0, Hold = 1, StandDown = 2 };

// What hiring (or keeping on) one costs at a level, in copper.
std::uint64_t companion_fee(const CompanionRules& r, int level);

// Who has a place: a group's players come first (all of them, wherever they are), then the companions of those here,
// dealt out one each in turn, `wants` being how many each player here has ready. Returns how many of each come along.
std::vector<int> companion_places(int group_size, int group_max, const std::vector<int>& wants);

// One as it stands in the world at a level: a player of its class and race in common gear, times its kind's shares.
struct CompanionBody {
  int level = 1;
  int max_hp = 1;
  int max_mana = 0;
  int hit_min = 1;
  int hit_max = 1;
  int ac = 0;
  int offense = 0;
  int defense = 0;
  int avoid = 0;
  float crit = 0.0f;
  float attack_delay = 3.0f;
  float double_attack = 0.0f;  // the chance of a second blow
  int shot_min = 0;            // an archer's arrows (0 = no bow)
  int shot_max = 0;
  float shot_delay = 3.0f;
  float shot_extra = 0.0f;     // what bow and arrow add to an archery ability
  int taunt = 0;
  int channeling = 0;
  int meditate = 0;
  std::array<int, 6> resists{};
  std::array<std::string, 5> held;  // item ids: main hand, off hand, ranged, chest, head
};
CompanionBody companion_body(const Content& c, const CompanionDef& who, const CompanionKindDef& kind, int level);

// The best of these (weakest first) that a level allows (nullptr = none).
const AbilityDef* companion_best(const Content& c, const std::vector<std::string>& ids, int level);
// The heal for someone who lacks `missing` health: the greatest that is not mostly wasted, or the greatest there is
// when `urgent`.
// Only what `mana` pays for (nullptr: nothing).
const AbilityDef* companion_heal(const Content& c, const CompanionKindDef& kind, int level, int missing, bool urgent, int mana = std::numeric_limits<int>::max());
// The best of `ids` for its level that `mana` pays for and that works on a creature of that body ("undead", ...).
const AbilityDef* companion_nuke(const Content& c, const std::vector<std::string>& ids, int level, int mana, std::string_view body);

// A hired companion as saved with its player.
struct SavedCompanion {
  std::string id;
  float seconds_left = 0.0f;
  float away_seconds = 0.0f;  // > 0: fallen, back after so long
  float hp = 1.0f;            // share of its health
  CompanionMode mode = CompanionMode::Follow;
  float mana = 1.0f;          // and of its mana
};
inline constexpr std::size_t kMostSavedCompanions = 16;  // as many as are read back
std::string companions_to_json(const std::vector<SavedCompanion>& list);
std::vector<SavedCompanion> companions_from_json(std::string_view text);  // never throws; what is malformed is left out

}  // namespace ef::game
