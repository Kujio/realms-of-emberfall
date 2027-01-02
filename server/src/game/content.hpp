// Data-driven game content loaded from /content JSON. Validated at startup (fail fast).
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include <memory>

#include <nlohmann/json.hpp>

#include "game/dungeon_gen.hpp"
#include "game/quests.hpp"
#include "game/strikes.hpp"
#include "game/companions.hpp"
#include "game/looks.hpp"
#include "game/delves.hpp"
#include "game/halls.hpp"
#include "game/homes.hpp"
#include "game/events.hpp"
#include "game/craft_types.hpp"
#include "game/social_types.hpp"
#include "game/world_geom.hpp"
#include "game/world_time.hpp"

namespace ef::game {

struct SpawnPoint {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
};

// The seven primary attributes.
struct StatBlock {
  int str = 0;
  int sta = 0;
  int agi = 0;
  int dex = 0;
  int wis = 0;
  int intel = 0;
  int cha = 0;
};

// Cap for a skill: min(max, per_level * level + 5) once level >= unlock level.
struct SkillCap {
  int level = 1;
  float per_level = 5.0f;
  int max = 250;
};

struct RaceDef {
  std::string id;
  std::string name;
  std::string description;
  std::vector<std::string> allowed_classes;
  std::vector<std::string> cities;
  StatBlock stats{75, 75, 75, 75, 75, 75, 75};
};

// Per-class numbers for derived stats and the placeholder weapon used until items exist.
struct ClassCombat {
  float hp_base = 20.0f;
  float hp_per_level = 15.0f;
  float mana_base = 0.0f;
  float mana_per_level = 0.0f;
  float endurance_base = 15.0f;
  float endurance_per_level = 4.0f;
  float ac_per_level = 2.0f;
  float weapon_damage_base = 4.0f;
  float weapon_damage_per_level = 0.4f;
  float weapon_delay = 3.0f;
  float crit_chance = 0.0f;
  float threat_mult = 1.0f;  // scales every point of threat the class generates (tanks hold aggro)
  // Phase 5: an equipped weapon hits for its damage x weapon_mult; bare fists hit for
  // (weapon_damage_base + weapon_damage_per_level x level) x unarmed_mult (Monks fight unarmed).
  float weapon_mult = 1.0f;
  float unarmed_mult = 0.4f;
  StatBlock stats;  // bonuses added to the race's base stats
};

// Armor weights, lightest first. A class wears its own weight and anything lighter.
inline constexpr std::array<const char*, 4> kArmorTypes{"cloth", "leather", "chain", "plate"};
// Weapon categories a class may be proficient with (items name one in Phase 5).
inline constexpr std::array<const char*, 10> kWeaponTypes{"1h_slash", "2h_slash", "1h_pierce", "2h_pierce", "1h_blunt",
                                                          "2h_blunt", "hand_to_hand", "archery", "throwing", "shield"};

struct ClassDef {
  std::string id;
  std::string name;
  std::string archetype;
  std::string description;
  ClassCombat combat;
  std::vector<std::pair<std::string, SkillCap>> skills;  // skills.json defaults merged with overrides
  std::vector<std::string> starter_spells;  // scribed and memorized for new casters
  std::string armor = "plate";              // heaviest armor weight (kArmorTypes)
  std::vector<std::string> weapons;          // weapon proficiencies (kWeaponTypes)
  // Phase 5: given at character creation (equip = put on if it fits).
  struct StartingItem {
    std::string item;
    int count = 1;
    bool equip = false;
  };
  std::vector<StartingItem> starting_items;

  const SkillCap* skill(std::string_view skill_id) const;
};

struct CityDef {
  std::string id;
  std::string name;
  std::string description;
  std::string zone;
  SpawnPoint spawn;
  std::string first_quest;  // Phase 78: begun for a new character who arrives there ("" = none)
};

enum class SpawnHours : std::uint8_t { Any, Day, Night };

struct MobSpawn {
  std::string mob;
  float x = 0.0f;
  float z = 0.0f;
  int count = 1;
  float radius = 0.0f;
  // Dungeons: place the group in a room instead ("entrance", "boss", "all", or a room index). Resolved
  // to x/z/radius when the content loads ("all" becomes one group per room besides entrance and boss).
  std::string room{};
  std::vector<int> except{};  // Phase 85: ... but for these ("all"): somebody else holds them
  // A named rare: when a member respawns, `rare_chance` of the time it is `rare` instead (one at a time).
  std::string rare{};
  float rare_chance = 0.0f;
  std::optional<float> yaw{};  // Phase 78: which way it looks when it appears (else any)
  // Phase 35: a patrol: the group walks back and forth along one of the zone's roads, between two of its points
  // (indices into the road's points, from < to). road -1 = no patrol; the group then wanders as usual.
  int road = -1;
  int road_from = 0;
  int road_to = 0;
  // Phase 36: or a route of its own: waypoints (x, z pairs) walked in turn. loop: from the last back to the first
  // (else back and forth); linger: a rest at every waypoint (townsfolk at their errands), not only at the ends.
  std::vector<float> route{};
  bool loop = false;
  bool linger = false;
  // Phase 54: something to do at a waypoint of a lingering route (a groom at the stablemaster's pen), one for each
  // waypoint (or none at all): face (face_x, face_z), hold one of the mob's loads (`hold`; "" = empty-handed), and work at
  // it for `work` seconds, now and then saying a line of its barks' chores.<say> ("" = nothing); then go on carrying
  // `then` (one of its loads, or "" for nothing; unset = what it held). set = false: an ordinary stop.
  struct RouteTask {
    bool set = false;
    float face_x = 0.0f;
    float face_z = 0.0f;
    float work = 0.0f;
    std::string hold;
    std::string say;
    std::string then;
    bool has_then = false;
  };
  std::vector<RouteTask> tasks{};
  // Phase 36: when the group is out (day: dawn to dusk; night: dusk to dawn). Out of its hours a calm member
  // walks home (its first waypoint, or the spawn point) and goes indoors, and comes back when its hours begin.
  SpawnHours hours = SpawnHours::Any;
  // Phase 39: a wild camp round a fire at (x, z): by day its members wander as usual; at night they sleep on
  // seats round the fire (social.json camp), all but the first, who keeps watch.
  bool camp = false;
  bool patrols() const { return road >= 0 || !route.empty(); }
};

// Phase 39: where seat i of a camp sleeps: on a ring seat_radius out from its fire, the seats evenly spaced
// (one per member, seat 0 due east, +x) and counted round toward +z. tools/gen_world.py lays the bedrolls there.
inline std::pair<float, float> camp_seat(const MobSpawn& s, int i, float seat_radius) {
  const float a = 6.28318530718f * static_cast<float>(i) / static_cast<float>(s.count < 1 ? 1 : s.count);
  return {s.x + std::cos(a) * seat_radius, s.z + std::sin(a) * seat_radius};
}

// A region that moves a player into another zone, arriving at one of that zone's entries.
struct ZoneLineDef {
  std::string id;
  float x = 0.0f;
  float z = 0.0f;
  float hx = 4.0f;  // half extents of the trigger box (axis-aligned unless yaw)
  float hz = 4.0f;
  float yaw = 0.0f;
  std::string to;     // destination zone
  std::string entry;  // entry id in the destination zone
  std::string room;   // dungeons: centre the line in this room ("entrance")
  bool contains(float px, float pz) const;
};

// A named arrival point (zone lines, travel and portals land here).
struct ZoneEntryDef {
  std::string id;
  SpawnPoint at;
  std::string room;  // dungeons: the room centre
};

// Where a scene (Godot) placed an NPC; it overrides npcs.json's position.
struct NpcPlacement {
  std::string npc;
  float x = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
};

// Zone kinds: hub (safe starting city), outdoor, dungeon, test.
struct ZoneDef {
  std::string id;
  std::string name;
  std::string description;
  std::string kind = "outdoor";
  int level_min = 1;
  int level_max = 60;
  bool persistent = false;  // kept loaded while empty (hubs and the test zone)
  bool raid = false;        // Phase 15: a raid dungeon (only a raid may enter; its bosses lock out their loot)
  float min_x = 0.0f;
  float min_z = 0.0f;
  float max_x = 0.0f;
  float max_z = 0.0f;
  float ground_y = 0.0f;  // = terrain.base
  Terrain terrain;
  SpawnPoint safe_spawn;
  float interest_radius = 80.0f;
  float say_radius = 60.0f;
  float nav_cell = 2.0f;
  std::vector<MobSpawn> spawns;
  std::vector<Obstacle> obstacles;  // round blockers: movement collision and line of sight
  std::vector<WallBox> walls;       // box blockers
  std::vector<ZoneLineDef> zone_lines;
  std::vector<ZoneEntryDef> entries;
  std::vector<NpcPlacement> npc_placements;  // from the scene export
  std::vector<Road> roads;  // Phase 33: paths and streets, faster to walk out of combat (rules.movement.road_speed_pct)
  std::string scene;                         // client scene (hand-authored zones), e.g. res://zones/x.tscn
  std::string biome;    // Phase 24: theme.biome (the client draws by it; the server picks a climate by it)
  std::string climate;  // Phase 24: rules.json world.climates id (zone "climate", else by biome); "" = no weather
  bool has_dungeon = false;
  DungeonParams dungeon;
  std::shared_ptr<const DungeonLayout> layout;  // generated from `dungeon` at load
  std::uint32_t layout_hash = 0;                // the client checks its own copy against this
  std::vector<const NpcDef*> residents;         // Phase 77: a guild hall's people (the content's halls); a zone of the map has its NPCs by their `zone`
  float ground_at(float x, float z) const { return terrain.height(x, z); }
  const ZoneEntryDef* find_entry(std::string_view entry_id) const;
  bool is_dungeon() const { return has_dungeon || kind == "dungeon"; }  // a walled one may have no layout
  bool indoors() const { return is_dungeon() || kind == "hall"; }       // Phase 77: under a roof: no mounts, no sky
};

// A faction (content/factions.json): what killing its members does to your standings, and where a
// character starts with it (default plus a race adjustment).
struct FactionDef {
  std::string id;
  std::string name;
  std::string description;
  int base = 0;                                         // default standing
  std::vector<std::pair<std::string, int>> race_mods;  // race -> added to the default
  std::vector<std::pair<std::string, int>> hits;       // killing a member: faction -> change
  int standing_for(std::string_view race, int earned) const;
};

// A named place travel can reach: teleporters, ferries and portal spells.
struct TravelPointDef {
  std::string id;
  std::string name;
  std::string zone;
  SpawnPoint at;
};

struct SkillDef {
  std::string id;
  std::string name;
  std::string kind;
  std::string description;
};

// Effect types shared by abilities and spells. Instant effects resolve when the ability lands;
// lasting ones (buff, debuff, slow, snare, root, mez, fear, dot, hot) become one ActiveBuff on
// the target that holds every lasting line of that spell.
enum class EffectType : std::uint8_t {
  Damage, Stun, Threat, Taunt, Buff, HealPct, RestoreEndurancePct, AreaThreat,  // Phase 2
  Heal, Dot, Hot, Debuff, Slow, Snare, Root, Mez, Fear, Dispel, Resurrect, Teleport, RestoreManaPct,  // Phase 3
  // Phase 4. summon_pet: a pet (ref = pets.json id) of level effect_amount(). charm: a lasting control that
  // makes the target mob the caster's pet. illusion: a lasting cosmetic look (ref = race or model id).
  // summon_item: `value` copies of an item (ref) that vanish after `duration` s (0 = never). lifetap: damage
  // that heals the caster by `value`% of it (default 100). drain: a DoT whose ticks heal the caster by `value`%.
  // feign_death/hide/sneak: stealth states. threat_drop: lowers the user's threat by `value`% on the target
  // (self-targeted with a radius: on every mob around). track: lists nearby creatures. pick_lock: opens a
  // lockbox. hp_to_mana: converts effect_amount() health into mana.
  SummonPet, Charm, Illusion, SummonItem, Lifetap, Drain, FeignDeath, Hide, Sneak, ThreatDrop, Track, PickLock, HpToMana,
  // Phase 33. mount: a lasting ride (ref = the mount's model id) that adds `value`% to run speed; it ends on
  // combat, on sitting and in a dungeon.
  Mount
};

// Stats a buff or debuff can modify. *_pct values are percentages (+30 = 30% more).
enum class BuffStat : std::uint8_t {
  DamageTakenPct, MeleeDamagePct, CritChancePct, Ac, MaxHp, MaxMana, HpRegen, ManaRegen,
  Str, Sta, Agi, Dex, Wis, Int, Cha, AttackSpeedPct, MoveSpeedPct,
  ResistMagic, ResistFire, ResistCold, ResistPoison, ResistDisease, ResistAll,
  // Phase 4: damage dealt back to each melee attacker that lands a hit; threat generated (+100 = double);
  // invisibility (> 0 hides from proximity aggro until the bearer acts against an enemy).
  DamageShield, ThreatPct, Invisible,
  // Phase 33: a mount's speed (the mount effect): the fastest mount or run-speed buff counts, not their sum.
  MountSpeedPct
};

// enemy: one hostile mob. self: the caster. friendly: the targeted player or pet, or the caster.
// group: the caster, its pet, and nearby group members. area: every hostile mob
// within the radius of the target (range > 0) or of the caster (range 0). corpse: a player corpse.
// pet: the caster's own pet.
enum class TargetType : std::uint8_t { Enemy, Self, Friendly, Group, Area, Corpse, Pet };
enum class Resource : std::uint8_t { None, Endurance, Mana };
// Resist types. None cannot be resisted (heals, buffs, physical abilities).
enum class ResistType : std::uint8_t { None, Magic, Fire, Cold, Poison, Disease };
inline constexpr std::size_t kResistCount = 6;

struct EffectDef {
  EffectType type = EffectType::Damage;
  float base = 0.0f;       // amount at level 0 (damage, heal, threat, per-tick amount)
  float per_level = 0.0f;  // added per caster level
  float max = 0.0f;        // cap on base + per_level * level (0 = uncapped)
  float value = 0.0f;      // buff magnitude, percentage, dispel count, or XP-restore percent
  float duration = 0.0f;   // seconds (stun and every lasting effect)
  float radius = 0.0f;     // area effects
  float tick = 0.0f;       // dot/hot interval in seconds (0 = rules.spells.tick_seconds)
  int max_target_level = 0;  // stun/mez/fear: no effect on targets above this level (0 = any)
  std::string destination;   // teleport: "safe_spot", "bind", or a city id
  std::string ref;           // summon_pet: pet id; summon_item: item id; illusion: race or model id
  BuffStat stat = BuffStat::DamageTakenPct;
  // Phase 35, mount only: a travel form. The user takes the model's shape (drawn as it, like an illusion)
  // instead of riding it; every mount rule (speed, outdoors, ends in a fight) applies the same.
  bool form = false;
};

struct AbilityDef {
  std::string id;
  std::string name;
  std::string class_id;
  int level = 1;
  std::string type;  // display category: nuke, heal, cc, utility, discipline, passive, ...
  Resource resource = Resource::None;
  int cost = 0;
  float cast_time = 0.0f;
  float cooldown = 0.0f;  // recast timer
  bool gcd = true;
  float range = 0.0f;
  TargetType target = TargetType::Enemy;
  ResistType resist = ResistType::None;
  int resist_adjust = 0;  // added to the target's resist (negative = harder to resist)
  std::string skill;  // skill that improves on use (actives) or that the passive represents
  std::string description;
  std::vector<EffectDef> effects;
  // Spells (spells.json): learned from scrolls and cast from memorized gems.
  bool spell = false;
  std::string stack_group;  // same group = same buff line; defaults to the id
  int rank = 1;             // a higher rank overwrites a lower one in the same group
  float radius = 0.0f;      // area spells
  int max_targets = 0;      // area spells (0 = rules.spells.max_area_targets)
  std::string requires_body;  // e.g. "undead": only works on mobs of that body type
  // Bard songs: no cast time and no mana. Once started a song pulses its effects every
  // rules.songs.pulse_seconds until the bard stops, starts another, or is silenced.
  bool song = false;
  std::string position;  // "behind": the user must stand behind the target (backstab)
  // Phase 21: a weapon attack: a user on the move must have the target in front (rules.combat.facing_arc_degrees).
  // Defaults to true for enemy-target nukes, CC, debuffs and DoTs that are not spells or songs; "facing" overrides.
  bool facing = false;
  // Phase 5: the ranged slot must hold a weapon of this type (archery shots need a bow), and
  // rules.combat.ranged_weapon_share of its damage adds to the ability's damage.
  std::string requires_weapon;
  bool item_effect = false;  // content/item_effects.json: cast by items, never learned
  bool outdoors = false;     // Phase 33: cannot be used in a dungeon (mounts)

  bool passive() const { return type == "passive"; }
  // Helps its target (self, friendly, group, corpse) rather than harming it.
  bool beneficial() const { return target != TargetType::Enemy && target != TargetType::Area; }
  // Longest lasting effect (0 if it only has instant effects).
  float lasting_seconds() const;
  bool has(EffectType t) const;
};

bool is_lasting(EffectType t);

// Equipment slots (index = the slot's number inside the equipment container; see items.hpp).
enum class EquipSlot : std::uint8_t {
  Head, Face, Neck, Shoulders, Back, Chest, Arms, Wrist1, Wrist2, Hands, Finger1, Finger2, Waist, Legs, Feet,
  Primary, Secondary, Ranged, Ammo, Ear1, Ear2
};
inline constexpr std::size_t kEquipSlotCount = 21;
inline constexpr std::array<const char*, kEquipSlotCount> kEquipSlotNames{
    "head", "face", "neck", "shoulders", "back", "chest", "arms", "wrist1", "wrist2", "hands", "finger1",
    "finger2", "waist", "legs", "feet", "primary", "secondary", "ranged", "ammo", "ear1", "ear2"};
bool equip_slot_from(std::string_view name, EquipSlot& out);  // by its name above; false: there is no such slot
// Names content uses in an item's "slots" list ("wrist", "finger" and "ear" fit either of a pair).
inline constexpr std::array<const char*, 18> kItemSlotNames{"head", "face", "neck", "shoulders", "back", "chest",
                                                            "arms", "wrist", "hands", "finger", "waist", "legs",
                                                            "feet", "primary", "secondary", "ranged", "ammo", "ear"};
inline constexpr std::array<const char*, 4> kRarities{"common", "uncommon", "rare", "epic"};
// Item kinds. weapon/armor/shield/jewelry/ammo are worn; consumables are used up; bags hold items.
// Phase 16: books teach a tradeskill's recipes when read.
// Phase 33: mounts are ridden by clicking them.
inline constexpr std::array<const char*, 15> kItemKinds{"weapon", "armor", "shield", "jewelry", "ammo", "consumable",
                                                        "scroll", "bag", "loot", "quest", "tradeskill", "book", "mount", "keepsake", "furniture"};

// A spell effect an item carries (content/item_effects.json ids).
struct ItemProc {
  std::string effect;  // fires on a landed melee hit with this weapon
  float rate = 0.0f;   // chance per hit for a 3.0 s weapon; slower weapons proc more often per hit
};
struct ItemClick {
  std::string effect;  // used from the inventory (consumables are used up)
  float cast_time = 0.0f;
  float recast = 0.0f;  // seconds before any item with the same effect can be used again
};

// Phase 63: what a keepsake adds to the companion who carries it, as shares (0.06 = 6% more).
struct KeepsakeBonus {
  float hp = 0.0f;
  float damage = 0.0f;
  float heal = 0.0f;
  bool any() const { return hp > 0.0f || damage > 0.0f || heal > 0.0f; }
};

struct ItemDef {
  std::string id;
  std::string name;
  std::string kind;  // kItemKinds
  int stack = 1;
  int value = 0;  // copper: what a vendor charges before markup
  std::string rarity = "common";
  std::string description;
  std::string spell;   // scrolls: the spell they teach
  std::string tradeskill;  // Phase 16: books: the tradeskill whose recipes they teach
  std::string visual;  // item_visuals id shown when the item is held (optional)
  bool summoned = false;  // conjured by a spell: never loot, dissolves on its owner's death
  // Phase 5: equipment.
  std::uint32_t slot_mask = 0;     // bit per EquipSlot it can be worn in
  std::vector<std::string> slots;  // as written (kItemSlotNames)
  std::string armor;   // cloth, leather, chain, plate (armor only)
  std::string weapon;  // kWeaponTypes (weapons, shields, bows)
  int damage = 0;
  float delay = 0.0f;  // seconds (weapons)
  float range = 0.0f;  // bows and thrown weapons
  int ac = 0;
  int hp = 0;
  int mana = 0;
  int endurance = 0;
  StatBlock stats{0, 0, 0, 0, 0, 0, 0};    // bonuses
  std::array<int, kResistCount> resists{};  // index = ResistType (None unused)
  int haste = 0;  // percent; only the hastiest worn item counts
  ItemProc proc;
  ItemClick click;
  KeepsakeBonus keepsake;  // kind "keepsake"
  bool no_trade = false;
  bool lore = false;  // at most one per character (worn, packed or banked)
  bool magic = false;
  std::vector<std::string> classes;  // empty = every class
  std::vector<std::string> races;    // empty = every race
  int req_level = 0;
  int bag_slots = 0;   // bags: how many items they hold
  std::string source;  // where it comes from, for named placeholders ("dungeon:<name>")

  bool equippable() const { return slot_mask != 0; }
  bool fits(EquipSlot s) const { return ((slot_mask >> static_cast<unsigned>(s)) & 1u) != 0; }
  bool is_bag() const { return kind == "bag"; }
  bool two_handed() const { return weapon.size() > 2 && weapon[0] == '2' && weapon[1] == 'h'; }
  // Phase 17: worn as a stack, used up one at a time (ammunition, and thrown weapons in the ranged slot).
  bool stacks_when_worn() const { return kind == "ammo" || (kind == "weapon" && weapon == "throwing"); }
  bool stackable() const { return stack > 1; }
};

struct LootDrop {
  std::string item;
  float chance = 0.0f;
  int min = 1;
  int max = 1;
};

// A weighted pool: rolled `rolls` times; each roll first passes `chance`, then picks one entry by weight
// (an entry with no item is "nothing").
struct LootPoolEntry {
  std::string item;
  float weight = 1.0f;
  int min = 1;
  int max = 1;
};
struct LootPool {
  int rolls = 1;
  float chance = 1.0f;
  std::vector<LootPoolEntry> entries;
};

struct LootTable {
  std::string id;
  int coin_min = 0;
  int coin_max = 0;
  int max_drops = 1;            // cap on items from drops and pools together
  std::vector<LootDrop> drops;  // independent chances
  std::vector<LootPool> pools;  // weighted picks (Phase 5)
};

// A mob's special ability (Phase 6). Every field but `type` is optional; which ones matter depends on it:
//   proc         a landed melee hit casts `effect` on the target, `chance` of the time
//   cast         every `every` seconds in a fight, cast `effect` on the target within `range`
//   aoe          every `every` seconds, `effect` on every player within `range` of the target (center
//                "target", punishing a crowd) or of the mob (center "self"): spread out or step back.
//                Phase 60: with `warn` seconds of wind-up it is a strike (strikes.hpp): the mob stands still while
//                its `shape` shows on the ground, and only who still stands in it is hit. ring, cone and line start
//                at the mob; `width` is a ring's safe middle, a cone's degrees or a line's metres; `arms` of a cone or
//                line go evenly round it; a circle round the target marks up to `spots` foes; a `charge` along a
//                line takes the mob to its end
//   enrage       below `below` health, melee damage +`value`%
//   enrage_timer after `seconds` of fighting, melee damage +`value`% (a fight that runs long is lost)
//   rampage      a landed hit also strikes another foe in reach, `chance` of the time
//   summon       every `every` seconds, a target farther than `range` is pulled to the mob
//   adds         at each health fraction in `at`, `count` of mob `mob` join the fight beside it
//   stage        Phase 61: when its health first falls to `below`, the fight's next stage begins: `name` is announced
//                and shown on its health bar. What changes with it are the specials below that name the same health
// Phase 61: any but enrages, adds and stages may hold only for part of the fight: from when its health first falls to
// `from`, until it first falls to `until`. (By the lowest its health has been: healed up again, it does not go back.)
// `message` is said aloud when it fires.
// Phase 15: Support heals or buffs an ally in the fight (a friendly mob spell).
//   bond         Phase 85: it and mob `mob` fall together or not at all: brought down while the other still stands, it lies
//                there and nothing touches it; if the other is not brought down within `seconds`, it gets up again with
//                `value` of its health
// Phase 85: a strike of another `kind` (strikes.hpp StrikeKind) is for people to stand in: together, or `need` in each of
// `spots` marks `apart` metres from the creature. A proc or cast with `stacks` lays its effect on ever more heavily, so
// many times at the most.
enum class MobSpecialType : std::uint8_t { Proc, Cast, Aoe, Enrage, EnrageTimer, Rampage, Summon, Adds, Support, Stage, Bond };
struct MobSpecial {
  MobSpecialType type = MobSpecialType::Proc;
  std::string effect;  // content/mob_spells.json id
  float chance = 0.0f;
  float every = 0.0f;
  float range = 0.0f;
  float below = 0.0f;
  float value = 0.0f;
  float seconds = 0.0f;
  std::vector<float> at;
  std::string mob;
  int count = 1;
  bool on_self = false;  // aoe centred on the mob instead of its target
  // Phase 60: strikes (aoe with a wind-up)
  float warn = 0.0f;
  StrikeShape shape = StrikeShape::Circle;
  float width = 0.0f;
  int arms = 1;
  int spots = 1;
  bool charge = false;
  // Phase 85: for a raid to do together
  StrikeKind kind = StrikeKind::Leave;
  int need = 0;
  float apart = 0.0f;
  int stacks = 1;
  std::string message;
  // Phase 61: fights in stages
  std::string name;    // stage: what it is called
  float from = 1.0f;   // the special is used once health has been this low ...
  float until = 0.0f;  // ... and until it has been this low
  bool on_at(float lowest) const { return lowest <= from && lowest > until; }
};
inline constexpr std::size_t kMaxMobSpecials = 12;
inline constexpr std::size_t kMaxFightStages = 6;  // after the first (FightStage carries as many)

struct MobDef {
  std::string id;
  std::string name;
  int level = 1;
  std::string model;
  float scale = 1.0f;
  float hp_mult = 1.0f;
  float damage_mult = 1.0f;
  float spell_mult = 1.0f;     // Phase 66: of its spells and strikes (a delve makes it more; Phase 85: a raid's have more of their own)
  float attack_delay = 2.5f;
  float run_speed = 6.0f;
  float aggro_radius = 0.0f;
  bool assist = false;
  float assist_radius = 0.0f;
  std::string faction;
  float flee_hp_pct = 0.0f;
  float wander_radius = 0.0f;
  float leash_radius = 80.0f;
  float respawn_seconds = 60.0f;
  bool stun_immune = false;
  bool charm_immune = false;  // named and boss mobs
  // Phase 12: a city guard. Guards attack monsters fighting in their sight (a train led into town),
  // call the other guards, and claim the kill when they did most of the damage.
  bool guard = false;
  // Phase 36: a townsperson going about the day: never attacked, never fights, ignored by guards and pets.
  bool civilian = false;
  // Phase 78: a dummy to practise on: it can be hit and does nothing, and there is nothing to be had for it.
  bool practice = false;
  // Phase 47: what a townsperson on a lingering route carries in both arms between stops (item visuals whose slot is
  // "carry"): now one of these, now nothing; or, if it keeps its load (a hawker's tray), the first of them always.
  std::vector<std::string> loads;
  bool keeps_load = false;
  // Phase 37: what it says (a social.json town.barks set id; empty = nothing), resolved to an index after parsing.
  std::string barks;
  int bark_set = -1;
  std::string loot;
  // Resolved from the model after parsing: the mob's body radius at scale 1 (models.json collision_radius).
  float collision_radius = 0.5f;
  std::string body = "humanoid";  // humanoid, animal, insect, undead, construct, elemental, ...
  // Per-type resist values (index = ResistType); -1 = rules.mob_scaling.resist_base + resist_per_level * level.
  std::array<int, kResistCount> resists{-1, -1, -1, -1, -1, -1};
  // Phase 6
  std::vector<MobSpecial> specials;
  bool named = false;  // a named rare (unique name, better loot)
  bool boss = false;   // a dungeon boss
};

// Pet templates (content/pets.json). A summoned pet is a mob of this template at the level its spell
// gives, owned by the caster; its numbers scale like any mob's (rules.mob_scaling).
struct PetDef {
  std::string id;
  std::string name;      // shown as "<owner>'s <name>"
  std::string variant;   // elemental, undead, spirit, animated, beast
  std::string model;
  std::string body = "elemental";
  float scale = 1.0f;
  float hp_mult = 1.0f;
  float damage_mult = 1.0f;
  float attack_delay = 2.5f;
  float run_speed = 7.5f;
  float threat_mult = 1.0f;              // earth servants hold a mob's attention
  float damage_shield_per_level = 0.0f;  // fire servants burn whoever strikes them
  std::array<int, kResistCount> resists{-1, -1, -1, -1, -1, -1};
  std::string description;
};

// Visual models (content/models.json). The server only needs the gameplay-relevant numbers and the ids
// for reference checks; scene paths, animation maps, attachment bones and parts are client data
// (checked by tools/validate_content.py).
struct ModelDef {
  std::string id;
  float scale = 1.0f;             // multiplies the entity's own scale
  float nameplate_height = 2.2f;  // metres above the feet at scale 1
  float collision_radius = 0.5f;  // body radius at scale 1: melee reach and click picking
  std::string animations;         // animation map id ("" = none: placeholder motion)
};

struct AnimationMapDef {
  std::string id;
};

// A mesh that attaches to a skeleton slot when an item is held (weapon, shield).
struct ItemVisualDef {
  std::string id;
  std::string slot;  // main_hand, off_hand, back, head; or carry (Phase 43), stock (Phase 44), ware (Phase 49) or cook (Phase 55)
  float scale = 1.0f;  // Phase 48: how large it is drawn (read for a stock visual only: where each copy in a pile stands)
  float seat = 0.0f;   // Phase 48: a stock visual one may sit on: how high its top is, at scale 1 (0 = not a seat)
};

inline constexpr std::array<const char*, 4> kAttachSlots{"main_hand", "off_hand", "back", "head"};
inline constexpr const char* kCarrySlot = "carry";  // Phase 43: an item visual held in both arms (camp finds only)
inline constexpr const char* kStockSlot = "stock";  // Phase 44: a camp find left on the ground by the fire
inline constexpr const char* kWareSlot = "ware";    // Phase 49: one of a hawker's goods, as it lies on the tray
inline constexpr const char* kCookSlot = "cook";    // Phase 55: a camp's supper, cooking over its fire
inline constexpr float kStockSpacing = 0.68f;  // Phase 48: metres between a pile's copies at scale 1 (client camp_stock.gd SPACING)
inline constexpr std::array<const char*, 2> kGenders{"female", "male"};  // index = wire gender

// content/appearance.json: which model each race and gender uses, and what each class holds by default.
struct RaceAppearance {
  std::string race;
  std::array<std::string, kGenders.size()> models;  // per gender
  // Per gender and armour type, the model an outfit switches to ("" = keeps the gender's model).
  std::array<std::array<std::string, kArmorTypes.size()>, kGenders.size()> outfit_models;
};

struct ClassAppearance {
  std::string class_id;
  std::vector<std::pair<std::string, std::string>> held;  // slot -> item id
};

// Non-combat characters placed in a zone. Trainers sell spell scrolls to their classes.
// A vendor's stock line: count -1 = never runs out; otherwise one comes back every `restock` seconds.
struct VendorStock {
  std::string item;
  int count = -1;
  float restock = 0.0f;
  std::string shows;  // Phase 49: a tray's ware: the item visual (slot ware) that lies on the tray for it
};

// One destination an NPC offers: a travel point or city id, or "bind" for a soulbinder.
struct TravelOptionDef {
  std::string dest;
  int fee = 0;          // copper
  float delay = 0.0f;   // seconds before departure (ferries)
};

struct NpcDef {
  std::string id;
  std::string name;
  std::string role;  // trainer, lockbox, vendor, banker, auctioneer, teleporter, ferry, binder, questgiver, station, mount, recruiter, herald, delver, barber, steward, deedkeeper
  std::string model = "humanoid";
  int level = 50;
  std::string zone;
  float x = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
  std::vector<std::string> classes;  // whom a trainer teaches
  std::vector<std::string> sells;    // item ids (scrolls)
  std::string greeting;
  int lock_level = 0;  // lockboxes: the pick lock difficulty
  std::vector<VendorStock> stock;  // vendors
  std::vector<TravelOptionDef> travel;  // teleporters, ferries, binders
  std::string faction;  // whose standing decides whether it serves you ("" = serves everyone)
  std::string station;  // stations (Phase 13): the station kind a tradeskill works at (content/crafts.json)
  // Phase 46: the townsperson (a civilian mob's id) this vendor or quest giver is, out and about in its zone on
  // that mob's route and hours ("" = stands at its place).
  std::string walks;
  // Phase 46: a hawker's tray: each game day it holds tray_lines of its wares (items.hpp tray_picks), besides `stock`.
  int tray_lines = 0;
  std::vector<VendorStock> wares;
  // Phase 50: a mount for sale, tacked up at the rail (role "mount"): the item that calls it, and the vendor of its zone
  // who sells that item.
  std::string offers;
  std::string keeper;
  int band_min = 0;  // vendors: the level band they serve (display)
  int band_max = 0;
};

struct MovementRules {
  float run_speed = 7.0f;            // metres/second
  std::uint32_t input_budget_max = 4;  // max banked movement inputs (jitter absorption)
  float desync_tolerance = 2.0f;     // metres between client prediction and server before a hard correction
  float teleport_tolerance = 1.5f;   // multiplier on max legal per-input displacement
  float road_speed_pct = 0.0f;       // Phase 33: added to run speed on a road or street, out of combat
};

// Consider colors, ordered from trivial to dangerous.
enum class Con : std::uint8_t { Grey = 0, Green, Blue, White, Yellow, Red };
inline constexpr std::size_t kConCount = 6;

struct XpRules {
  double base = 10.0;
  double level_exponent = 2.0;
  double growth = 1.0718;
  double kill_base = 1.5;
  std::array<double, kConCount> con_multipliers{0.0, 0.5, 0.85, 1.0, 1.15, 1.3};
  double group_bonus_per_member = 0.1;
  // Phase 8: tougher mobs are worth more. Kill XP x clamp(1 + toughness_weight x (hp_mult - 1), min, max).
  double toughness_weight = 0.75;
  double toughness_min = 1.0;
  double toughness_max = 6.0;
  // Phase 83: how fast levels come. What kills and quests give is worth its full measure up to level `pace_from`, and
  // `kill_pace` and `quest_pace` of it from `pace_to` on, going evenly from the one to the other. (The curve itself stays, so
  // that nobody's level changes with these.)
  int pace_from = 5;
  int pace_to = 15;
  double kill_pace = 1.0;
  double quest_pace = 1.0;
};

struct ConRules {
  int blue_divisor = 7;
  int green_divisor = 6;
};

struct RegenRules {
  float hp_base = 0.5f;
  float hp_per_level = 0.06f;
  float endurance_base = 1.0f;
  float endurance_per_level = 0.05f;
  float mana_base = 0.5f;
  float mana_per_level = 0.05f;
  float out_of_combat_multiplier = 3.0f;
  float sitting_multiplier = 2.0f;
};

struct CombatRules {
  float gcd_seconds = 1.5f;
  float melee_range = 4.0f;
  float loot_range = 10.0f;
  float event_radius = 60.0f;
  float in_combat_seconds = 6.0f;
  float base_hit_chance = 0.72f;
  float hit_per_skill_point = 0.0015f;
  float hit_per_level = 0.015f;
  float min_hit_chance = 0.05f;
  float max_hit_chance = 0.95f;
  float crit_multiplier = 2.0f;
  float mitigation_base = 50.0f;
  float mitigation_per_level = 25.0f;
  float max_mitigation = 0.75f;
  float avoid_skill_divisor = 10.0f;
  float avoid_level_scale = 5.0f;
  float avoid_base = 50.0f;
  float max_avoid_chance = 0.25f;
  float riposte_scale = 0.6f;
  float double_attack_divisor = 500.0f;
  int stun_level_margin = 2;
  float taunt_base_chance = 0.7f;
  float taunt_per_level = 0.08f;
  float skill_up_base = 0.025f;
  float skill_up_scale = 0.2f;
  float ranged_weapon_share = 0.5f;  // archery: share of the bow's damage added to each shot (Phase 5)
  // Phase 4
  float behind_arc_degrees = 120.0f;   // positional attacks: the arc behind the target that counts
  float facing_arc_degrees = 180.0f;   // Phase 21: weapon attacks on the move: the arc in front that counts
  float offhand_damage_mult = 0.6f;    // dual wield: the off-hand swing's share of a main-hand hit
  float dual_wield_divisor = 250.0f;   // chance = min(max_dual_wield_chance, skill / divisor)
  float max_dual_wield_chance = 0.85f;
  float enhanced_damage_max = 0.25f;   // enhanced damage at skill 250: +25% melee damage
  RegenRules regen;
};

struct DeathRules {
  float xp_loss_fraction = 0.1f;
  int min_level_for_xp_loss = 6;
  float player_corpse_seconds = 3600.0f;
  float mob_corpse_seconds = 300.0f;
  float empty_mob_corpse_seconds = 30.0f;
};

struct MobScaling {
  float hp_base = 15.0f;
  float hp_per_level = 8.0f;
  float hp_quad = 0.08f;
  float max_hit_base = 3.0f;
  float max_hit_per_level = 1.4f;
  float max_hit_quad = 0.006f;
  float ac_per_level = 3.0f;
  float skill_per_level = 5.0f;
  float avoid_skill_per_level = 3.0f;
  float chase_seconds = 30.0f;
  float flee_seconds = 6.0f;
  int aggro_scan_ticks = 4;
  float resist_base = 5.0f;
  float resist_per_level = 0.5f;
};

// The spell engine's tunables (rules.json "spells").
struct SpellRules {
  float tick_seconds = 3.0f;          // default dot/hot interval
  int buff_slots = 15;                // beneficial effects on one target
  int debuff_slots = 10;              // detrimental effects on one target
  int spellbook_size = 120;
  std::vector<int> gem_unlock_levels{1, 1, 4, 9, 16, 25, 35, 45};  // one entry per gem (max 8)
  float memorize_seconds = 2.0f;      // a newly memorized gem is ready after this long
  float move_interrupt_distance = 0.5f;
  float range_slack = 1.1f;           // target may drift this far past range before the spell lands
  float damage_spread = 0.1f;         // +-10% on spell damage and heals
  // Resists: chance = clamp(eff / (eff + scale_base + scale_per_level * caster level)
  //                         + (target level - caster level) * per_level_diff, min, max)
  float resist_scale_base = 100.0f;
  float resist_scale_per_level = 5.0f;
  float resist_per_level_diff = 0.03f;
  float min_resist = 0.02f;
  float max_resist = 0.95f;
  float partial_resist_min = 0.25f;   // a partial resist keeps at least this fraction of damage
  // Concentration when hit while casting: keep = clamp(base + channeling bonus - damage penalty).
  float concentration_base = 0.5f;
  float concentration_skill_bonus = 0.45f;
  float concentration_skill_scale = 100.0f;
  float concentration_damage_scale = 0.6f;
  float min_concentration = 0.05f;
  float max_concentration = 0.97f;
  float root_break_chance = 0.05f;    // per direct-damage hit on a rooted mob
  float heal_aggro_radius = 60.0f;    // mobs this close to a healer notice heals on their targets
  float buff_threat_per_level = 2.0f; // threat per spell level for buffing someone in combat
  float rez_offer_seconds = 60.0f;
  float rez_hp_pct = 0.2f;            // a resurrected player returns with this much health
  int max_area_targets = 8;
  float meditate_bonus = 0.5f;        // sitting mana regen x (1 + bonus * meditate / cap)
};

// Pets and charm (rules.json "pets").
struct PetRules {
  float follow_distance = 3.0f;      // a following pet stays about this close to its owner
  float leash_distance = 120.0f;     // a pet this far from its owner drops its target and comes back
  float assist_radius = 40.0f;       // pets defend their owner against mobs this close
  float back_off_seconds = 6.0f;     // after "back off" a pet ignores attackers this long
  float charm_check_seconds = 6.0f;  // a charm rolls to break this often
  // Break chance per check: clamp(base + per_level * (target level - caster level) - cha_scale * (cha - 75), min, max)
  float charm_break_base = 0.08f;
  float charm_break_per_level = 0.025f;
  float charm_break_cha_scale = 0.0008f;
  float min_charm_break = 0.02f;
  float max_charm_break = 0.6f;
};

// Bard songs (rules.json "songs").
struct SongRules {
  float pulse_seconds = 6.0f;  // a song applies its effects when started and then this often
};

// Sneak, hide, feign death, pick lock (rules.json "stealth").
struct StealthRules {
  float sneak_speed_mult = 0.5f;  // sneaking movement speed
  float sneak_aggro_mult = 0.5f;  // proximity aggro radius against a sneaking player
  // success = clamp(base + per_skill * skill - per_level * max(0, level difference), min, max)
  float hide_base = 0.35f;
  float hide_per_skill = 0.003f;
  float feign_base = 0.4f;
  float feign_per_skill = 0.0028f;
  float feign_per_level = 0.02f;
  float pick_base = 0.3f;
  float pick_per_skill = 0.004f;
  float pick_per_level = 0.02f;
  float min_chance = 0.05f;
  float max_chance = 0.97f;
};

// Vendors, bank, trade, auctions and group loot (rules.json "economy").
struct EconomyRules {
  // Vendor prices: buy = value x clamp(buy_base - buy_per_cha x (cha - 75), min_buy, max_buy);
  // sell = value x clamp(sell_base + sell_per_cha x (cha - 75), min_sell, max_sell). max_sell < min_buy.
  float buy_base = 1.3f;
  float buy_per_cha = 0.002f;
  float min_buy = 1.05f;
  float max_buy = 1.6f;
  float sell_base = 0.25f;
  float sell_per_cha = 0.001f;
  float min_sell = 0.1f;
  float max_sell = 0.4f;
  int buyback_slots = 20;   // a vendor resells this many of the items players sold it
  float npc_range = 12.0f;  // vendors, bankers and auctioneers
  int bank_slots = 16;
  float trade_range = 15.0f;
  float trade_invite_seconds = 30.0f;
  float auction_fee_pct = 5.0f;  // paid when listing, not refunded
  int auction_min_fee = 10;      // copper
  float auction_hours = 48.0f;
  int auction_max_listings = 20;  // per character, sold and expired ones included until collected
  int auction_page_size = 20;
  float loot_roll_seconds = 30.0f;
  float round_robin_free_seconds = 120.0f;  // round-robin items anyone in the party may take after this
  int loot_party_max = 6;
};

// Phase 59: daily quests (bounties).
struct QuestRules {
  int daily_offers = 3;      // how many of a giver's dailies are up each day
  int daily_reset_hour = 8;  // the hour (UTC) a new day's go up
};

// Content-shape requirements checked at load (0 = off; content/rules.json turns them on).
struct ContentRules {
  int min_class_abilities = 0;  // every class with content has at least this many abilities + spells
  int max_level_gap = 0;        // ...and gains a new one at least every this many levels from level 1
  int min_items = 0;            // at least this many items that are not spell scrolls (Phase 5)
};

struct Rules {
  int max_level = 60;
  int max_characters_per_account = 4;
  int starting_coin = 0;  // copper given to a new character
  MovementRules movement;
  XpRules xp;
  ConRules con;
  CombatRules combat;
  DeathRules death;
  MobScaling mob_scaling;
  SpellRules spells;
  PetRules pets;
  SongRules songs;
  StealthRules stealth;
  EconomyRules economy;
  ContentRules content;
  WorldRules world;  // Phase 24: the clock and the weather
  QuestRules quests;  // Phase 59
};

struct Content {
  Rules rules;
  std::vector<RaceDef> races;
  std::vector<ClassDef> classes;
  std::vector<CityDef> cities;
  std::vector<ZoneDef> zones;
  std::vector<SkillDef> skills;
  std::vector<AbilityDef> abilities;
  std::vector<ItemDef> items;
  std::vector<LootTable> loot_tables;
  std::vector<MobDef> mobs;
  std::vector<AbilityDef> spells;
  std::vector<NpcDef> npcs;
  std::vector<PetDef> pets;
  std::vector<ModelDef> models;
  std::vector<AnimationMapDef> animation_maps;
  std::vector<ItemVisualDef> item_visuals;
  std::vector<RaceAppearance> race_appearance;
  std::vector<ClassAppearance> class_appearance;
  std::vector<AbilityDef> item_effects;  // content/item_effects.json
  std::vector<TravelPointDef> travel_points;  // content/travel.json
  std::vector<AbilityDef> mob_spells;         // content/mob_spells.json: what mob specials cast
  std::vector<FactionDef> factions;           // content/factions.json
  std::vector<QuestDef> quests;               // content/quests.json
  std::vector<TitleDef> titles;               // Phase 61: the same file's "titles"
  SocialRules social;                         // content/social.json (Phase 7)
  CraftContent crafts;                        // content/crafts.json (Phase 13)
  std::vector<DeedDef> deeds;                 // Phase 63: and its "deeds"
  std::vector<DeedMark> deed_marks;           // Phase 69: and its "deed_marks", by rising points
  CompanionContent companions;                // content/companions.json (Phase 62)
  LooksContent looks;                         // content/looks.json (Phase 75)
  EventContent events;                        // content/events.json (Phase 65)
  DelveContent delves;                        // content/delves.json (Phase 66)
  HallContent halls;                          // content/halls.json (Phase 77)
  HomeContent homes;                          // content/homes.json (Phase 86)

  const RaceDef* find_race(std::string_view id) const;
  const ClassDef* find_class(std::string_view id) const;
  const CityDef* find_city(std::string_view id) const;
  const ZoneDef* find_zone(std::string_view id) const;
  const SkillDef* find_skill(std::string_view id) const;
  const AbilityDef* find_ability(std::string_view id) const;
  const ItemDef* find_item(std::string_view id) const;
  const LootTable* find_loot(std::string_view id) const;
  const MobDef* find_mob(std::string_view id) const;
  const AbilityDef* find_spell(std::string_view id) const;
  const NpcDef* find_npc(std::string_view id) const;
  // Phase 46: the vendor or quest giver this zone's townsperson `mob` is (nullptr = just a townsperson).
  const NpcDef* walking_npc(std::string_view zone, std::string_view mob) const;
  // The hours an NPC is about: its townsperson's spawn's (any, for one who stands at its place).
  SpawnHours npc_hours(const NpcDef& n) const;
  const PetDef* find_pet(std::string_view id) const;
  const ModelDef* find_model(std::string_view id) const;
  const ItemVisualDef* find_item_visual(std::string_view id) const;
  const AbilityDef* find_item_effect(std::string_view id) const;
  const TravelPointDef* find_travel_point(std::string_view id) const;
  const AbilityDef* find_mob_spell(std::string_view id) const;
  const FactionDef* find_faction(std::string_view id) const;
  const QuestDef* find_quest(std::string_view id) const;
  const TitleDef* find_title(std::string_view id) const;
  // Rebuilds the id index find_item uses (parse_content calls it; tests that edit `items` may too).
  void index_items();
  // Abilities of one class, ordered by level then file order.
  std::vector<const AbilityDef*> abilities_for(std::string_view class_id) const;
  std::vector<const AbilityDef*> spells_for(std::string_view class_id) const;
  // The scroll item that teaches a spell (nullptr if none).
  const ItemDef* scroll_for(std::string_view spell_id) const;

 private:
  std::unordered_map<std::string, std::size_t> item_index_;  // id -> position in `items` (verified on use)
};

class ContentError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

// The JSON documents, one per content file. A null document counts as an empty list (handy in
// tests); load_content() requires every file to exist.
struct ContentDocs {
  nlohmann::json rules;
  nlohmann::json races;
  nlohmann::json classes;
  nlohmann::json cities;
  nlohmann::json zones;
  nlohmann::json skills;
  nlohmann::json abilities;
  nlohmann::json items;
  nlohmann::json loot;
  nlohmann::json mobs;
  nlohmann::json spells;
  nlohmann::json npcs;
  nlohmann::json pets;
  nlohmann::json models;
  nlohmann::json appearance;
  nlohmann::json item_effects;
  nlohmann::json zone_scenes;  // {"scenes": [...]}: content/zones/scenes/*.json (scene exports)
  nlohmann::json travel;       // content/travel.json
  nlohmann::json mob_spells;   // content/mob_spells.json
  nlohmann::json factions;     // content/factions.json
  nlohmann::json quests;       // content/quests.json
  nlohmann::json social;       // content/social.json
  nlohmann::json crafts;       // content/crafts.json (Phase 13)
  nlohmann::json companions;   // content/companions.json (Phase 62)
  nlohmann::json looks;        // content/looks.json (Phase 75)
  nlohmann::json events;       // content/events.json (Phase 65)
  nlohmann::json delves;       // content/delves.json (Phase 66)
  nlohmann::json halls;        // content/halls.json (Phase 77)
  nlohmann::json homes;        // content/homes.json (Phase 86)
};

const char* resist_name(ResistType r);
// Level bands used by content validation: every class with abilities has some in each band.
inline constexpr std::array<std::pair<int, int>, 4> kLevelBands{{{1, 15}, {15, 30}, {30, 45}, {45, 60}}};

// Reads every content file in `dir` (zones from dir/zones/*.json, scene exports from dir/zones/scenes).
ContentDocs read_content_docs(const std::filesystem::path& dir);

// Parses the documents. Throws ContentError listing every problem found.
Content parse_content(const ContentDocs& docs);

// Cross-reference and range checks. Returns all problems (empty = valid).
std::vector<std::string> validate_content(const Content& c);

// Loads every <dir>/*.json content file, parses, and validates. Throws ContentError.
Content load_content(const std::filesystem::path& dir);

}  // namespace ef::game
