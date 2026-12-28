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

#include <nlohmann/json_fwd.hpp>

namespace ef::game {

struct Content;
struct AbilityDef;
struct MobDef;
struct MobStats;
struct ItemDef;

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
  float friend_fee = 0.7f;         // Phase 63: the share of the fee asked by one whose errand is done
  float teleport_distance = 60.0f; // left this far behind, out of a fight, it is simply there again
  // Phase 64: two of them have a word on the road, now and then.
  float talk_min = 240.0f;         // seconds from one talk to the next
  float talk_max = 480.0f;
  float talk_line_seconds = 3.5f;  // from one line to its answer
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

// Phase 63: something one of them wants seen to, done with them at one's side. After it they ask less, and carry a keepsake.
struct CompanionErrand {
  std::string text;               // what it is, in their own words
  std::vector<std::string> mobs;  // any of these
  int count = 0;
  std::string thanks;
};

struct CompanionDef {
  std::string id;
  std::string name;
  std::string kind;
  std::string race;
  std::uint8_t gender = 0;  // 0 = female, 1 = male
  std::uint32_t look = 0;   // Phase 75: as a player's (game/looks.hpp)
  std::string zone;         // whose recruiter offers them
  std::string text;
  std::string greeting;
  CompanionErrand errand;
};

enum class CompanionLine : std::uint8_t { Attack, Follow, Hold, StandDown, Back, Warn, Renew, Farewell };
inline constexpr std::array<const char*, 8> kCompanionLineNames{"attack", "follow", "hold", "stand_down", "back", "warn", "renew", "farewell"};

// Phase 64: what two companions of one player say to each other on the road.
enum class TalkPlace : std::uint8_t { Any, Wild, Dungeon, Town, Night };
inline constexpr std::array<const char*, 5> kTalkPlaceNames{"any", "wild", "dungeon", "town", "night"};
struct CompanionExchange {
  std::array<std::string, 2> who;  // the first and the second speaker: a kind, one of the people, or "" (anyone)
  TalkPlace place = TalkPlace::Any;
  std::vector<std::string> lines;  // 2..4, turn about
};

struct CompanionContent {
  std::vector<CompanionExchange> talk;
  CompanionRules rules;
  std::vector<CompanionKindDef> kinds;
  std::vector<CompanionDef> people;
  std::array<std::vector<std::string>, kCompanionLineNames.size()> lines;

  const CompanionKindDef* find_kind(std::string_view id) const;
  const CompanionDef* find(std::string_view id) const;
};

// The exchanges `first` may open with `second` at a place (Wild, Dungeon or Town), by day or by night (nights are out of
// doors), without those among `said` unless nothing else is left.
std::vector<const CompanionExchange*> companion_exchanges(const CompanionContent& c, const CompanionDef& first, const CompanionDef& second, TalkPlace here, bool night,
                                                          const std::vector<const CompanionExchange*>& said);

// A talk going on among one player's companions, and when the next may begin.
struct CompanionTalk {
  float wait = 0.0f;  // seconds to the next line, or the next talk (0 at first: a wait is then rolled)
  const CompanionExchange* now = nullptr;
  std::size_t line = 0;
  std::array<std::string, 2> who;  // person ids
  std::vector<const CompanionExchange*> said;  // the latest, oldest first
};

// CompanionCommand.command values, and how one stands (CompanionInfo.mode).
enum class CompanionOrder : std::uint8_t { Attack = 0, Follow = 1, Hold = 2, StandDown = 3, Dismiss = 4, Renew = 5 };
enum class CompanionMode : std::uint8_t { Follow = 0, Hold = 1, StandDown = 2 };

// What hiring (or keeping on) one costs at a level, in copper.
std::uint64_t companion_fee(const CompanionRules& r, int level, bool is_friend = false);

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
  float damage_mult = 1.0f;    // of its abilities: its kind's share, and what a keepsake adds
  float heal_mult = 1.0f;
  std::array<int, 6> resists{};
  std::array<std::string, 15> held;  // item ids, in EntityEquipment's order: main hand, off hand, ranged, chest, head, shoulders, hands, waist, feet, legs, arms, wrists, back, face
};
// `keepsake`: what it was given to carry (nullptr = nothing); one above its level does nothing yet.
CompanionBody companion_body(const Content& c, const CompanionDef& who, const CompanionKindDef& kind, int level, const ItemDef* keepsake = nullptr);

// The best of these (weakest first) that a level allows (nullptr = none).
const AbilityDef* companion_best(const Content& c, const std::vector<std::string>& ids, int level);
// The heal for someone who lacks `missing` health: the greatest that is not mostly wasted, or the greatest there is
// when `urgent`.
// Only what `mana` pays for (nullptr: nothing).
const AbilityDef* companion_heal(const Content& c, const CompanionKindDef& kind, int level, int missing, bool urgent, int mana = std::numeric_limits<int>::max(),
                                 float heal_mult = 0.0f);  // (0: its kind's, without what a keepsake adds)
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

// Phase 63: what there is between a player and the people they have hired, for good: how far their errands are, and what
// they were given to carry. Kept in the quest book (quests.hpp), so it outlasts any hire.
struct CompanionBond {
  std::string person;
  int count = 0;         // of the errand
  bool done = false;
  std::string keepsake;  // an item id ("" = none)
};
class CompanionBonds {
 public:
  static constexpr std::size_t kMost = 128;
  const CompanionBond* find(std::string_view person) const;
  bool is_friend(std::string_view person) const;  // their errand is done
  // A kill of `mob` with them there: true if it moved their errand on.
  bool on_kill(const CompanionDef& who, std::string_view mob);
  void set_keepsake(std::string_view person, std::string_view item);
  bool empty() const { return bonds_.empty(); }
  nlohmann::json to_json() const;  // {"hale_brannock":{"count":3,"done":true,"keepsake":".."}}
  static CompanionBonds from_json(const nlohmann::json& j);  // never throws; what is malformed is left out

 private:
  CompanionBond* at(std::string_view person);  // made if there is none yet (nullptr: no room)
  std::vector<CompanionBond> bonds_;
};

}  // namespace ef::game
