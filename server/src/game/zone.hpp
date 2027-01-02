// A single zone instance: owns its players, mobs, and corpses; simulates movement, mob AI, and
// combat; and computes interest sets. Networking and persistence are abstracted behind ZoneSink so
// the zone is testable without sockets or a database. Game rules live in rules.hpp (pure).
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "game/class_rules.hpp"
#include "game/content.hpp"
#include "game/factions.hpp"
#include "game/groups.hpp"
#include "game/lockouts.hpp"
#include "game/raids.hpp"
#include "game/items.hpp"
#include "game/loot_rules.hpp"
#include "game/mob_ai.hpp"
#include "game/movement.hpp"
#include "game/nav_grid.hpp"
#include "game/rules.hpp"
#include "game/spatial_hash.hpp"
#include "game/spells.hpp"
#include "game/threat.hpp"
#include "game/trade.hpp"
#include "net/protocol.gen.hpp"

namespace ef::game {

// Phase 8: cumulative time per part of the zone tick.
inline constexpr std::size_t kTickPhaseCount = 7;
inline constexpr const char* kTickPhaseNames[kTickPhaseCount] = {"players", "mobs", "combat", "world", "interest", "snapshots", "state"};
using TickPhases = std::array<std::uint64_t, kTickPhaseCount>;


enum class EntityKind : std::uint8_t { Player = 0, Mob = 1, Corpse = 2, Npc = 3 };

// Bits in EntityState.flags / EntitySpawn.flags / PlayerStats.flags.
inline constexpr std::uint8_t kFlagDead = 1;
inline constexpr std::uint8_t kFlagInCombat = 2;
inline constexpr std::uint8_t kFlagSitting = 4;
inline constexpr std::uint8_t kFlagStunned = 8;
inline constexpr std::uint8_t kFlagFleeing = 16;
inline constexpr std::uint8_t kFlagEvading = 32;
inline constexpr std::uint8_t kFlagMezzed = 64;
inline constexpr std::uint8_t kFlagRooted = 128;
// Bits in EntityState.flags2 / EntitySpawn.flags2 / PlayerStats.flags2 (Phase 4).
inline constexpr std::uint8_t kFlag2Feigned = 1;    // lying still, playing dead
inline constexpr std::uint8_t kFlag2Hidden = 2;     // hidden or invisible
inline constexpr std::uint8_t kFlag2Sneaking = 4;
inline constexpr std::uint8_t kFlag2Singing = 8;
inline constexpr std::uint8_t kFlag2Pet = 16;       // a mob that belongs to a player
inline constexpr std::uint8_t kFlag2Charmed = 32;   // ...because it is charmed
inline constexpr std::uint8_t kFlag2Working = 64;   // Phase 17: a player at work on a combine
inline constexpr std::uint8_t kFlag2Civilian = 128; // Phase 36: a townsperson (never attacked, never fights)

// CombatEvent.kind values. The client turns these into combat-log lines and floating text.
enum class CombatKind : std::uint8_t {
  Hit = 0, Miss, Dodge, Parry, Riposte, Crit, AbilityHit, AbilityMiss, Taunt, TauntFail,
  Stun, StunFail, Heal, Buff, BuffFade, Death, Evade,
  // Phase 3: spells. amount is damage/healing, or a duration in ms for lasting effects.
  SpellHit, Resist, DotTick, HotTick, Mez, MezBreak, Root, RootBreak, Snare, Slow, Fear, Debuff,
  Dispel, Resurrect, Teleport, ManaRestore, Immune,
  // Phase 4. amount: damage for DamageShield/Lifetap/DrainTick, healing for LifetapHeal, a duration in
  // ms for Charm/Illusion, percent of threat dropped for ThreatDrop.
  DamageShield, Lifetap, DrainTick, Charm, CharmBreak, Feign, FeignFail, Hide, HideFail, Summon,
  ThreatDrop, Illusion, SongPulse, PetDeath, Backstab,
  // Phase 17: a ranged auto-attack's shot (ability: the weapon's name; amount: damage).
  Shot, ShotMiss
};

// Chat channel ids carried in ChatMessage.channel.
inline constexpr std::uint8_t kChatSay = 0;
inline constexpr std::uint8_t kChatSystem = 1;
inline constexpr std::uint8_t kChatCombat = 2;

// LootTake.slot value meaning "everything".
inline constexpr std::uint8_t kLootAll = 255;
inline constexpr std::size_t kMaxBuffs = 15;
inline constexpr std::size_t kMaxGems = 8;
inline constexpr std::size_t kMaxBooks = 64;  // Phase 16: recipe books a character can have read
inline constexpr float kWorkDrift = 0.5f;      // Phase 16: metres a crafter may shift before the combine stops
// Body radii for movement collision (players match the client's prediction).
inline constexpr float kPlayerRadius = 0.4f;
inline constexpr float kMobBodyRadius = 0.5f;

struct SkillState {
  std::string id;
  int value = 0;
};

// A beneficial effect or a recast timer saved with the character (seconds left).
struct SavedBuff {
  std::string ability_id;
  int caster_level = 1;
  std::string caster_name;
  float seconds_left = 0.0f;
  float next_tick_seconds = 0.0f;  // periodic effects: time until the next tick (0 = none)
};
struct SavedTimer {
  std::string ability_id;
  float seconds_left = 0.0f;
};

// A resurrection waiting for the dead player's answer.
struct RezOffer {
  std::uint32_t id = 0;  // unique per offer: a reply must name the offer it answers
  EntityId corpse = 0;   // 0 = none
  float pct = 0.0f;
  EntityId caster = 0;
  std::string caster_name;
  std::uint32_t expires_tick = 0;
};

// A Bard's current song: pulses its effects until stopped or replaced.
struct SongState {
  const AbilityDef* ability = nullptr;
  int gem = -1;
  EntityId target = 0;
  std::uint32_t next_pulse = 0;
  bool active() const { return ability != nullptr; }
};

struct PendingInput {
  std::uint32_t seq = 0;
  MoveIntent intent;
  Vec3 predicted;
  bool recovered = false;  // Phase 21: rebuilt from a later input's `recent` list: stepped, but carries no prediction
};

struct PlayerEntity;
struct MobEntity;

// Phase 65, 68: when somebody was last hurt by a world event's creature (0 = never), and how much of that is not healed yet:
// healing counts for the event only as far as there is something of the event's to heal.
struct EventHurt {
  std::uint32_t tick = 0;
  double wounds = 0.0;
};

// Phase 62: one of a player's hired companions, here or not.
struct HiredCompanion {
  const CompanionDef* def = nullptr;
  const CompanionKindDef* kind = nullptr;
  EntityId entity = 0;         // 0 = not in the world now
  float seconds_left = 0.0f;   // of its time (runs only while it is here)
  float away_seconds = 0.0f;   // > 0: fallen, and back after so long out of a fight
  float hp = 1.0f;             // the share of its health it left with
  float mana = 1.0f;           // ... and of its mana
  std::vector<std::pair<const AbilityDef*, std::uint32_t>> cooldowns;  // ... and what it had used (Companion::cooldowns)
  CompanionMode mode = CompanionMode::Follow;
  bool warned = false;     // said that its time is nearly up
  bool aside = false;      // told to stand aside (no room)
  bool returning = false;  // comes back from having fallen
  const ItemDef* keepsake = nullptr;  // Phase 63: what it was given to carry (Zone::dress_bonds)
};

// ... and what one in the world (a MobEntity with an owner) is about.
struct Companion {
  const CompanionDef* def = nullptr;
  const CompanionKindDef* kind = nullptr;
  CompanionBody body;
  CompanionMode hired_mode = CompanionMode::Follow;  // (HiredCompanion::mode, as of its last thought)
  int mana = 0;
  float mana_acc = 0.0f;
  std::uint32_t gcd_until = 0;
  std::vector<std::pair<const AbilityDef*, std::uint32_t>> cooldowns;  // until when
  const AbilityDef* casting = nullptr;
  EntityId cast_at = 0;
  std::uint32_t cast_done = 0;
  std::uint32_t next_look = 0;    // for someone to heal, or something to fight
  std::uint32_t fought_tick = 0;  // when it was last in a fight (0 = never)
  bool ordered = false;           // its foe is the one it was sent at
  bool following = false;         // on its way to its player's side
  struct Seen {  // a strike being wound up near it, and when it takes that in
    EntityId mob = 0;
    std::uint32_t strike = 0;
    std::uint32_t notice_tick = 0;
  };
  std::vector<Seen> seen;
  bool clear_spot = false;  // it has found somewhere out of them to stand (spot)
  Vec3 spot;
};

// What a watcher knows about one entity it has been shown (Phase 8 perf): when its state last went out,
// and the entity itself (players and living mobs; null for corpses and NPCs, whose spawn is enough).
// Entries live as long as the entity is in the watcher's interest set, which only ever holds entities
// still in the zone's grid, so the pointers stay valid.
struct KnownRef {
  std::uint32_t sent_tick = 0;  // 0 = never
  PlayerEntity* player = nullptr;
  MobEntity* mob = nullptr;
};

struct PlayerEntity {
  EntityId id = 0;
  std::uint32_t session = 0;
  std::int64_t char_id = 0;
  std::string name;
  std::string race;
  std::string class_id;
  std::uint8_t gender = 0;  // 0 = female, 1 = male: picks the model
  std::uint32_t look = 0;   // Phase 75: face, hair, beard, marking and colours (game/looks.hpp)
  int free_restyles = 0;    // Phase 75: visits to a barber that cost nothing
  const RaceDef* race_def = nullptr;
  const ClassDef* class_def = nullptr;
  int level = 1;
  Vec3 pos;
  float yaw = 0.0f;

  // Movement input state
  static constexpr std::size_t kQueueCap = 8;
  std::array<PendingInput, kQueueCap> queue{};
  std::size_t queue_head = 0;
  std::size_t queue_size = 0;
  InputBudget budget{4};
  std::uint32_t last_queued_seq = 0;
  std::uint32_t last_applied_seq = 0;
  bool has_seq = false;
  Vec3 last_pred;
  std::uint32_t last_pred_seq = 0;
  std::uint32_t last_pred_tick = 0;  // Phase 20: the server tick that input arrived on
  bool has_pred = false;
  // Phase 33 (PR #29 review): after a slow-down (a dismount, a run-speed buff fading) the inputs already in
  // flight were predicted at the old pace; the plausibility check allows it for a short while.
  float last_pace = 1.0f;
  float held_pace = 1.0f;
  std::uint32_t held_pace_until = 0;
  std::uint32_t check_cooldown = 0;  // ticks to skip teleport/desync checks after a correction

  // Character state (persisted)
  std::uint64_t xp = 0;  // total experience
  DerivedStats base_stats;  // race, class, and level
  DerivedStats stats;       // base_stats plus buffs (refresh_stats)
  int hp = 1;
  int mana = 0;
  int endurance = 0;
  std::uint64_t coin = 0;  // copper
  std::uint64_t bank_coin = 0;
  Inventory inv;  // worn gear, pack, bags, and bank (Phase 5)
  std::vector<SkillState> skills;
  std::vector<SkillState> crafts;  // Phase 13: tradeskill values (saved in the same map as the skills)
  std::string bind_zone;
  Vec3 bind_pos;
  float bind_yaw = 0.0f;
  std::vector<std::string> spellbook;             // spell ids, in the order scribed
  std::array<std::string, kMaxGems> gems{};       // memorized spell ids ("" = empty)

  // Combat state (not persisted)
  float hp_acc = 0.0f;  // fractional regeneration
  float mana_acc = 0.0f;
  float end_acc = 0.0f;
  EntityId target = 0;
  bool auto_attack = false;
  bool sitting = false;
  bool dead = false;
  std::uint32_t swing_ready_tick = 0;
  std::uint32_t gcd_until = 0;
  std::uint32_t stunned_until = 0;
  std::uint32_t last_combat_tick = 0;
  std::uint32_t next_hail_tick = 0;  // Phase 37: the first tick they may hail a townsperson or guard again
  bool ever_in_combat = false;
  std::uint32_t range_warn_tick = 0;
  std::vector<std::pair<std::string, std::uint32_t>> cooldowns;  // ability id -> ready tick
  std::vector<ActiveBuff> buffs;
  bool buffs_dirty = false;
  std::array<std::uint32_t, kMaxGems> gem_ready{};  // memorizing: not castable before this tick
  CastState cast;
  RezOffer rez;
  EntityId looting = 0;
  // Phase 4
  EntityId pet = 0;       // the player's pet (summoned or charmed), 0 = none
  SongState song;
  bool hidden = false;    // hide: proximity aggro ignores the player; moving ends it unless sneaking
  bool sneaking = false;  // slower, quieter movement
  bool feigned = false;   // feign death: lying still until the player acts or moves
  std::uint64_t pet_hash = 0;
  std::uint32_t pet_sent_tick = 0;
  // Phase 5
  EntityId banking = 0;        // the banker whose window is open (bank slots usable while in range)
  EntityId vendor = 0;         // the vendor whose window is open
  EntityId crafting = 0;       // Phase 13: the station whose window is open
  std::uint32_t trade = 0;     // the trade session this player is in (0 = none)
  LootRule loot_rule = LootRule::NeedGreed;
  bool inv_dirty = false;      // send the inventory at the end of the tick
  bool save_dirty = false;     // the game server saves the character soon (items moved)
  std::uint64_t sheet_hash = 0;
  std::string held_sig;        // main|off|ranged item ids last broadcast
  int unplaced_items = 0;      // stacks that found no slot when loading (the character must not enter)
  // Phase 6
  std::uint32_t arrived_tick = 0;  // zone lines ignore a player who has only just arrived
  bool transferring = false;       // leaving for another zone at the end of this tick
  EntityId traveling_npc = 0;      // a ferry this player is waiting on (0 = none)
  FactionStandings factions;       // earned standing (persisted)
  bool factions_dirty = false;     // send FactionStandings at the end of the tick
  QuestBook quests;                // quest progress (persisted as JSON)
  bool journal_dirty = false;      // send QuestJournal at the end of the tick
  std::ptrdiff_t goods_lost = 0;   // Phase 82: of how many quests they had lost what they were given, when it was last sent
  bool hide_helmet = false;        // Phase 73: nobody is told of the helmet they wear (saved with their social lists)
  bool titles_dirty = true;        // Phase 61: look at which titles they have earned at the end of the tick
  std::optional<std::vector<const TitleDef*>> titles;  // ... those they had when last looked (none yet: just arrived)
  bool ties_dirty = true;          // Phase 63: send CompanionTies at the end of the tick
  bool deeds_dirty = false;        // Phase 63: look at which deeds are done at the end of the tick
  int deed_mark = 0;               // Phase 69: what their deeds' points show on their name plate (deeds.hpp deed_mark)
  std::vector<const DeedDef*> deeds;  // ... those they had when last looked
  std::optional<std::string> title_shown;  // ... and what those who see them were last told of the one they go by
  int mark_shown = -1;             // ... and of their mark
  bool guide_dirty = true;         // Phase 60: work out the QuestGuide at the end of the tick (else once a second)
  std::vector<std::uint8_t> guide_sent;  // the QuestGuide packet last sent
  const QuestDef* next_quest = nullptr;  // Phase 78: what would suit them, with nothing on hand (looked for again now and then)
  std::uint32_t next_quest_tick = 0;
  std::vector<std::string> bodies;  // Phase 78: the zones their bodies lie in, as last looked up
  bool feats = false;               // Phase 79: the step they are on in some quest is a feat (refresh_feats)
  bool counts_slain = false;        // Phase 83: ... and the feat is several slain in a short time (refresh_feats)
  std::array<std::uint32_t, 2> slain_at{};  // when they slew the last two since they were asked for it (0: no such one)
  std::uint32_t slain_last = 0;             // Phase 84: ... and the last, for two at once
  std::uint32_t pressed_since = 0;          // Phase 84: since when something has been after them without a break (0: nothing is)
  bool sank = false;                        // ... and they were all but beaten meanwhile
  struct SharedQuest {             // Phase 60: a quest a group mate has offered (quest nullptr = none)
    const QuestDef* quest = nullptr;
    std::int64_t from_char = 0;
    std::uint32_t expires_tick = 0;
  } shared;
  std::vector<HiredCompanion> companions;  // Phase 62: hired, whether here or not (persisted)
  CompanionTalk companion_talk;  // Phase 64
  std::vector<SavedCompanion> companions_kept;  // paid for, but not for hire under the content of today: saved again as they were
  std::uint64_t companions_hash = 0;       // ... what they were last told of them (CompanionState)
  std::uint32_t companions_sent_tick = 0;
  std::uint8_t companions_gone = 0;        // how many times it is still to be said that there are none any more
  // Phase 7
  std::string guild_tag;           // the guild name others see under this player ("" = none)
  std::uint32_t guild_crest = 0;   // Phase 77: and its crest, on their cloak
  // Phase 15
  Lockouts lockouts;                  // raid bosses whose treasure this character is locked out of (persisted)
  std::vector<std::string> books;     // Phase 16: recipe books read (item ids, sorted; persisted)
  int shot_ammo_damage = -1;          // Phase 16: the arrow a shot just used (-1 = none): its damage counts, slot emptied or not
  // Phase 16: the combine being worked on (recipe == nullptr: none). It lands at done_tick unless the
  // crafter moves, fights, casts or leaves the station first.
  struct CombineWork {
    const RecipeDef* recipe = nullptr;
    EntityId npc = 0;
    std::uint16_t request = 0;
    std::uint32_t started_tick = 0;
    std::uint32_t done_tick = 0;
    Vec3 at{};
  } work;
  bool fleeing = false;               // running in fear: the server steers (flee_yaw), inputs only pace it
  bool moving = false;                // Phase 21: the last input applied moved them (facing counts on the move)
  std::uint32_t input_tick = 0;       // Phase 21: when an input was last applied (a stream that stops is not moving)
  float flee_yaw = 0.0f;
  std::uint32_t flee_aim_tick = 0;    // when to aim away from the fear's caster again
  std::uint32_t line_refused_tick = 0;  // a raid dungeon's zone line last turned this player away
  // Phase 17
  bool auto_fire = false;               // ranged auto-attack (never on with auto_attack)
  std::uint32_t fire_ready_tick = 0;    // the next ranged shot
  std::uint32_t fire_warn_tick = 0;     // a range or sight warning last said
  bool gm = false;                      // a game master's account (may stay in a raid dungeon alone)
  std::uint32_t raid_evict_tick = 0;    // in a raid dungeon without a raid: moved out at this tick (0 = not)
  EventHurt event_hurt;                 // Phase 65: by a world event's creatures

  // Replication
  std::uint32_t changed_tick = 0;   // last tick position/hp/flags changed (snapshot filter)
  std::uint64_t stats_hash = 0;
  std::uint32_t stats_sent_tick = 0;
  std::vector<EntityId> known;      // sorted ids this player has spawned on its client
  std::vector<KnownRef> known_ref;  // parallel to `known`
  bool stock_known = false;         // Phase 44: sent the piles by every camp's fire (CampStock) since entering
  proto::EntityState snap_state;        // this tick's snapshot entry, built once for every watcher
  std::uint32_t snap_state_tick = 0;    // tick snap_state was built (0 = never)

  // Effective skill: 0 if locked at the current level, else min(trained, cap).
  int skill(std::string_view skill_id) const;
  float buff_total(BuffStat stat) const;
  bool knows_spell(std::string_view spell_id) const;
  // Hidden, invisible, or feigning: mobs do not notice the player on their own.
  bool stealthed() const;
};

enum class CampErrand : std::uint8_t { None, Out, Linger, Back };  // Phase 41
enum class CampChore : std::uint8_t { None, ToPile, AtPile, ToFire, AtFire };  // Phase 48
enum class Supper : std::uint8_t { None, Due, Cooking, Eating };              // Phase 55
enum class ShopStep : std::uint8_t { None, ToTray, Asking, Handed };  // Phase 51
enum class ChatStep : std::uint8_t { None, ToMeet, Waiting, Talking };  // Phase 52

// A place in the world: a zone and a spot in it.
struct Destination {
  std::string zone;
  Vec3 pos;
  float yaw = 0.0f;
};

// Phase 65: what a creature is to the zone's world event (events.hpp).
enum class EventRole : std::uint8_t { None, Raider, Leader, Shard, Through, Watch };
// One of those it brought against us (Watch: a guard who turned out for it).
constexpr bool event_foe(EventRole r) { return r != EventRole::None && r != EventRole::Watch; }

// The world event going on in a zone.
struct ZoneEvent {
  const EventDef* def = nullptr;
  EventPhase phase = EventPhase::Muster;
  std::uint32_t until = 0;       // the tick it begins (Muster), is lost (Running), or is no longer shown
  std::uint32_t next_wave = 0;   // march: when the next wave comes at the latest
  std::size_t waves = 0;         // ... and how many have come
  int players = 1;               // how many it is sized for: the most there have been at once
  int slain = 0;                 // march: raiders stopped
  int got_through = 0;
  bool leader_came = false;
  bool leader_slain = false;
  EntityId leader = 0;
  int leader_hp = 1;             // the leader's (and each shard's) full health with one player there
  int shard_hp = 1;
  struct Shard {
    EntityId id = 0;
    std::uint32_t next_through = 0;
    bool broken = false;
  };
  std::vector<Shard> shards;
  std::vector<EntityId> creatures;         // all it brought that are still there
  std::vector<EntityId> watch;             // Phase 69, siege: the guards who turned out for it, while they stand
  std::map<std::int64_t, EventPart> parts;  // by character id
  std::pair<double, int> settled;           // once over: what it was paid by (event_done_by_all as it ended)
};

// Phase 66: what a creature is to the delve's floor (delves.hpp).
// Phase 76: a Ward is to be broken and does nothing; Prop is what nobody fights: a captive, the lamp, the hoard's chest.
enum class DelveRole : std::uint8_t { None, Folk, Champion, Keeper, Ward, Prop };
// Wire values (DelveState.phase). Folk: its people are to be slain; Keeper: it is awake; Won and Lost: over.
enum class DelvePhase : std::uint8_t { None = 0, Folk = 1, Keeper = 2, Won = 3, Lost = 4 };

// What a zone needs to be a floor of a delve.
struct DelveSetup {
  const DelvePlace* place = nullptr;
  std::vector<const DelveTwist*> twists;
  int depth = 1;
  int level = 1;      // of its creatures
  int company = 1;    // how many it is made for: event_company()
  std::int64_t leader = 0;  // who opened it, by character id
  Destination door;   // where the way back up comes out
  const DelveGoal* goal = nullptr;  // Phase 76 (nullptr: the hunt)
  bool elder = false;               // an elder keeper, with its hoard
};

// A floor of a delve, in the zone that is it.
struct DelveFloor {
  DelveSetup setup;
  DelveTwist twist;               // all of its twists as one
  DelvePhase phase = DelvePhase::Folk;
  int company = 1;                // the most there have been at once
  int seen = 0;                   // Phase 68: the same, but only of those really here (company begins with who was expected)
  struct Creature {
    EntityId id = 0;
    DelveRole role = DelveRole::Folk;
    int hp = 1;                   // its full health and blows for one player
    HitRange hit;
    float spells = 1.0f;
  };
  std::vector<Creature> creatures;  // the living
  int slain = 0;
  int need = 0;
  EntityId champion = 0;
  bool champion_slain = false;
  EntityId keeper = 0;
  std::string keeper_name;
  Vec3 keeper_at;
  int falls = 0;                  // deaths of players so far
  bool begun = false;             // somebody has been here
  std::uint32_t begun_tick = 0;
  std::uint32_t ends_tick = 0;    // the clock's end, or when a lost floor puts everyone out (0 = none)
  int took_seconds = 0;           // once won
  struct Burst {
    std::uint32_t id = 0;
    Vec3 at;
    int damage = 0;
    std::uint32_t land_tick = 0;
  };
  std::vector<Burst> bursts;
  std::set<std::int64_t> told;    // who has heard what is odd about it
  std::vector<std::pair<std::int64_t, std::string>> cleared_by;  // once won: who was there (but for those it was beneath)
  int party = 0;                  // ... and how many players in all
  std::string note;
  // Phase 76
  struct Door {
    DungeonDoor at;
    bool shut = true;
  };
  std::vector<Door> doors;        // into the keeper's room, and out of it into the hoard's
  int done = 0;                   // of the goal, where it is not the hunt (as `need`)
  struct Mark {                   // a place it is about
    Vec3 at;
    EntityId id = 0;              // the ward, the captive or the lamp
    bool done = false;
  };
  std::vector<Mark> marks;
  std::vector<const MobDef*> folk;  // the kinds of creature there are here
  std::vector<EntityId> about;    // those who hold the captive, or the wave that came for the lamp
  int waves = 0;                  // so many have come
  std::uint32_t next_tick = 0;    // when the next wave comes, or the captive has gone
  EntityId chest = 0;             // the hoard, once it is open
  Vec3 hoard_at;
  std::map<std::int64_t, std::vector<DelveOffer>> hoard;  // what there is in it for each who won it (none: they have had theirs)
  DelveGoalKind goal() const { return setup.goal ? setup.goal->kind : DelveGoalKind::Hunt; }
};

struct NpcEntity {
  EntityId id = 0;
  const NpcDef* def = nullptr;
  Vec3 pos;
  float yaw = 0.0f;
};

struct MobEntity {
  EntityId id = 0;
  const MobDef* def = nullptr;
  std::shared_ptr<const MobDef> owned_def;  // hand-placed mobs own a copy of their definition
  std::size_t spawn_index = SIZE_MAX;  // SIZE_MAX = placed by hand (never respawns)
  Vec3 home;
  Vec3 pos;
  float yaw = 0.0f;
  MobStats stats;
  int hp = 1;
  float hp_acc = 0.0f;
  AiState state = AiState::Idle;
  std::uint32_t state_tick = 0;
  ThreatTable threat;
  std::vector<std::pair<std::int64_t, int>> damage_by;  // char id -> damage dealt (loot/XP rights)
  // Phase 79: by char id, what there has been between it and them in this fight, for the lessons (zone_lessons.cpp). Phase 80:
  // and between it and those who are with them (`Mate...`: hired companions; other players have notes of their own).
  enum Fought : std::uint8_t { kHurtThem = 1, kPetAtIt = 2, kMateHurt = 4, kMateAtIt = 8, kStruckIt = 16, kMendedAgainstIt = 32, kMateMended = 64, kMateFell = 128 };  // (the last: Phase 84)
  std::vector<std::pair<std::int64_t, std::uint8_t>> fought;
  std::vector<EntityId> hurt_hired;  // which hired companions it has hurt
  void note(std::int64_t char_id, Fought what) {
    for (auto& [cid, had] : fought)
      if (cid == char_id) {
        had = static_cast<std::uint8_t>(had | what);
        return;
      }
    fought.emplace_back(char_id, static_cast<std::uint8_t>(what));
  }
  bool noted(std::int64_t char_id, Fought what) const {
    for (const auto& [cid, had] : fought)
      if (cid == char_id) return (had & what) != 0;
    return false;
  }
  void note_hired_hurt(std::int64_t owner_char_id, EntityId companion_id) {
    note(owner_char_id, kMateHurt);
    if (std::find(hurt_hired.begin(), hurt_hired.end(), companion_id) == hurt_hired.end()) hurt_hired.push_back(companion_id);
  }
  void forget_hurts() {
    hurt_hired.clear();
    damage_by.clear();
    fought.clear();
  }
  std::uint32_t swing_ready_tick = 0;
  std::uint32_t stunned_until = 0;
  std::uint32_t last_melee_tick = 0;
  std::uint32_t next_wander_tick = 0;
  std::uint32_t changed_tick = 0;
  proto::EntityState snap_state;      // this tick's snapshot entry, built once for every watcher
  std::uint32_t snap_state_tick = 0;  // tick snap_state was built (0 = never)
  Vec3 dest;
  bool fled = false;
  // Phase 35: a patrol (its spawn group's road stretch or, Phase 36, route): the point it walks toward or rests
  // at (-1 = none) and which way it is going (+1 or -1; a loop always goes +1).
  int patrol_at = -1;
  int patrol_dir = 1;
  // Phase 36: gone indoors for the hours its spawn group is not out (state Respawn, unseen), and the tick it
  // comes back out once they begin (0 = not yet chosen).
  bool away = false;
  bool homeward = false;  // Phase 36: out of its hours, walking its route back to its door
  std::uint32_t return_tick = 0;
  // Phase 37: a townsperson running indoors from a fight (off duty until it comes back out), and when this mob
  // may next say a line (0 = not yet chosen).
  bool frightened = false;
  std::uint32_t next_bark_tick = 0;
  std::uint32_t pause_until = 0;  // Phase 37: hailed: stands a moment (keeping its walk) before going on
  // Phase 39: a wild camp's member: its seat round the fire (-1 = not in a camp; seat 0 keeps watch at night),
  // whether it has turned in for the night (walking to its seat or sitting on it), whether it sits there asleep,
  // the tick it turns in or gets up once the hour has turned (0 = not yet chosen), and whether it went from calm to
  // a fight since it last thought (it cries out then).
  int camp_seat = -1;
  bool bedded = false;
  bool sitting = false;
  std::uint32_t camp_turn_tick = 0;
  std::uint32_t nod_until = 0;  // Phase 58: the watch nodding off at its seat till then (0 = awake)
  bool cry_pending = false;
  // Phase 41: a camp member's day errand: walking out to errand_point, lingering there, or walking back to
  // errand_home (its own home, which it takes up again once back; meanwhile its leash is anchored where it walks).
  // errand_until: when the lingering ends (Linger), or when it gives up the walk (Out, Back).
  CampErrand errand = CampErrand::None;
  Vec3 errand_point;
  Vec3 errand_home;
  std::uint32_t errand_until = 0;
  // Phase 43: what it carries home from its errand (an index into its bark set's finds; -1 = nothing; Phase 47: a
  // townsperson's, into its definition's loads), and what the
  // players near it were last told it carries (EntityEquipment.carry).
  int carry = -1;
  int carry_sent = -1;
  // Phase 48: a camp member putting one of the piles by its fire to use: walking to it, busy at it (or sitting on it),
  // or carrying a piece of it to the fire and putting it on. chore_find: which of its bark set's finds it is (how it is used);
  // chore_place: the pile's place on the ring; chore_at: where it stands or sits; chore_until: when it gives up the
  // walk, or is done; chore_count: how many lay there as it sat down. working: told as kFlag2Working.
  CampChore chore = CampChore::None;
  int chore_find = -1;
  std::size_t chore_place = 0;
  std::size_t chore_count = 0;
  Vec3 chore_at;
  std::uint32_t chore_until = 0;
  bool working = false;
  // Phase 55: a camp's cook (its chore is the supper: from the pile to the fire, cooking there); one sat at its seat for
  // supper (supping), and eating there (eating: its carry is the find whose meal it eats, shown as the meal's portion),
  // and what the players near it were last told of that.
  bool chore_meal = false;
  bool supping = false;
  bool eating = false;
  bool eating_sent = false;
  // Phase 54: a townsperson at a task of its round (MobSpawn::RouteTask): working until then (0 = not at one), at the
  // task of that point of its route (kept: the route's point may change before the task is ended, on the way home).
  std::uint32_t task_until = 0;
  int task_at = -1;
  // Phase 51: a townsperson stopping at a hawker's tray: walking to it, asking for one of its goods (shop_item), or
  // just handed it; shop_at: the hawker; shop_until: when it gives up the walk, or the next step comes. bought: the
  // ware's item visual it carries off in its hands (nullptr = none; told as EntityEquipment.carry while it carries
  // nothing else), and bought_sent what the players near it were last told. next_shop_tick: the first tick it may stop
  // at a tray again (0 = not yet chosen). serving: a hawker: the townsperson it is serving (0 = none).
  ShopStep shop = ShopStep::None;
  EntityId shop_at = 0;
  const ItemDef* shop_item = nullptr;
  Vec3 shop_spot;  // where it stands at the tray
  std::uint32_t shop_until = 0;
  const std::string* bought = nullptr;
  const std::string* bought_sent = nullptr;
  std::uint32_t next_shop_tick = 0;
  std::uint32_t hail_until = 0;  // Phase 68: how much of pause_until a player asked for (the rest: a customer on the way)
  EntityId serving = 0;
  // Phase 52: two townsfolk stopping for a word on their rounds. The one who goes over (chat_leads) walks to chat_spot,
  // beside the other (ToMeet), who stands and waits for it (Waiting); then both stand face to face and talk (Talking),
  // the one who came over keeping the turns: chat_line the next line (0-5: a greeting each, a piece of news and its
  // answer, a farewell each), due at chat_until (or, walking over, the walk given up then). chat_with: the other.
  // next_chat_tick: the first tick it may stop for a word again (0 = not yet chosen).
  ChatStep chat = ChatStep::None;
  bool chat_leads = false;
  std::uint8_t chat_line = 0;
  EntityId chat_with = 0;
  Vec3 chat_spot;
  std::uint32_t chat_until = 0;
  std::uint32_t next_chat_tick = 0;
  const std::string* chat_said = nullptr;  // the line said last (the other does not just say it back)
  std::uint8_t chat_news = 0;  // Phase 53: which of the two tells the other news (0 neither, 1 the one who came over, 2 the other)
  // Phase 53: the latest thing it saw happen in its city, or heard of from another (known false: nothing).
  struct News {
    bool known = false;
    bool saw = false;  // saw it, rather than heard of it
    NewsKind kind = NewsKind::Fight;
    EntityId about = 0;  // the monster or player it was about
    std::string name;    // their name
    std::string ware;    // sold_out: what they bought the last of
    std::uint32_t tick = 0;  // when it happened (a story heard keeps its first teller's)
    std::int64_t about_char = 0;  // a player's character (their entity changes when they come back into the zone)
    std::uint64_t occurred = 0;   // which time it happened: a fight, the monster's entity; else the zone's count of them
    bool same(const News& o) const {
      return known && o.known && kind == o.kind && occurred == o.occurred && about == o.about && about_char == o.about_char && ware == o.ware;
    }
    bool about_player(const PlayerEntity& p) const { return about_char != 0 ? about_char == p.char_id : about == p.id; }
  };
  News news;
  // Phase 46: the vendor or quest giver this townsperson is (def null = neither), under this mob's entity id and
  // kept where the mob is.
  NpcEntity service;
  std::vector<ActiveBuff> buffs;  // spell effects on the mob (debuffs, DoTs, crowd control)
  bool buffs_dirty = false;
  bool forgot = false;  // its foes vanished (feign death, evade): walks home without resetting
  // Pets (Phase 4): a summoned pet (owned_def from a pets.json template) or a charmed mob.
  EntityId owner = 0;  // the player it obeys, 0 = wild
  std::int64_t owner_char = 0;
  bool charmed = false;
  const PetDef* pet_def = nullptr;  // summoned pets: their template
  std::shared_ptr<Companion> companion;  // Phase 62: a hired companion (null = not one)
  PetMode pet_mode = PetMode::Follow;
  EntityId pet_target = 0;  // what the pet attacks (ordered, or defending)
  Vec3 guard_pos;
  std::uint32_t passive_until = 0;  // "back off": ignore attackers until then
  std::uint32_t next_charm_check = 0;
  // Phase 65: what it is to the zone's world event; on the march: the point of the event's way it makes for, and how
  // fast it goes; let through by a rift: by which of its shards. event_hurt: a companion or pet hurt by such.
  EventRole event_role = EventRole::None;
  DelveRole delve_role = DelveRole::None;  // Phase 66
  std::size_t event_at = 0;
  float event_pace = 0.0f;
  EventHurt event_hurt;
  // Phase 6: the path a mob follows around walls (empty = walking straight).
  std::vector<Vec3> path;
  std::size_t path_next = 0;
  Vec3 path_goal;
  std::uint32_t path_tick = 0;
  // Phase 6: special abilities and boss mechanics (reset when the fight ends).
  std::vector<std::uint32_t> special_ready;  // per special: tick it may fire again
  std::vector<int> adds_fired;               // per adds special: thresholds already passed
  std::uint32_t fight_start = 0;             // 0 = not fighting
  float enrage_pct = 0.0f;                   // extra melee damage from enrages
  bool enraged = false;
  bool timer_enraged = false;
  float lowest = 1.0f;                       // Phase 61: the lowest its health has been this fight (a fraction) ...
  int stage = 1;                             // ... and the stage it is in
  int hurt_to = std::numeric_limits<int>::max();  // its health after the worst blow since its stages were last looked at
  std::vector<EntityId> adds;                // helpers it called (they leave if it resets)
  EntityId add_of = 0;                       // the boss that called this one
  // Phase 60: the strike it is winding up (id 0 = none): which of its specials, where it will land, and when.
  struct Windup {
    std::uint32_t id = 0;
    std::size_t special = 0;
    std::uint32_t start_tick = 0;
    std::uint32_t land_tick = 0;
    std::vector<StrikeArea> areas;
  };
  Windup windup;
  // Phase 85: brought down while the one it is bound to still stands (MobSpecialType::Bond): it lies there until then.
  std::uint32_t down_until = 0;
  bool untouchable() const { return state == AiState::Leash || down_until != 0; }  // on its way home, or down
  bool rare = false;                         // a named rare in its spawn group's place
  // Phase 12: guards. Damage the city guards dealt this fight, and whether a guard (or another
  // monster) landed the killing blow: either way, the guards may claim the kill (no XP or loot).
  int npc_damage = 0;
  bool npc_kill = false;
  bool alive() const { return state != AiState::Dead && state != AiState::Respawn; }
  bool is_pet() const { return owner != 0; }
  bool inert() const { return event_role == EventRole::Shard || delve_role == DelveRole::Ward || def->practice; }  // there to be broken: it does nothing itself
  int avoid_skill() const { return inert() ? 0 : stats.avoid_skill; }  // (nor does it dodge, or strike back)
};

// One stack on a corpse. Player corpses remember where each item was (looting it back re-equips);
// mob corpses may reserve an item for one party member (round robin or a won roll).
struct CorpseItem {
  ItemStackState stack;
  SlotCode origin = kNoSlot;
  std::int64_t owner = 0;    // char id that may take it (0 = anyone allowed to loot the corpse)
  std::uint32_t roll = 0;    // a need/greed roll in progress
  bool won = false;          // owner won it in a roll: the reservation never lapses
  bool empty() const { return stack.empty(); }
};

struct CorpseEntity {
  EntityId id = 0;
  std::int64_t db_id = 0;          // player corpses only (persisted)
  bool player_corpse = false;
  std::int64_t owner_char_id = 0;  // player corpses: the dead character
  std::int64_t loot_char_id = 0;   // who may loot (owner, or the mob's killer); 0 = anyone
  std::string name;
  std::string owner_name;
  std::string model;
  std::string class_id;     // live player corpses: the owner's class, so clients draw the right appearance
  std::uint8_t gender = 0;  // live player corpses: the owner's gender
  std::uint32_t look = 0;   // and look (Phase 75)
  float scale = 1.0f;
  int level = 1;
  Vec3 pos;
  float yaw = 0.0f;
  std::uint64_t coin = 0;
  std::vector<CorpseItem> items;
  std::uint64_t xp_lost = 0;
  std::uint32_t expires_tick = 0;
  EntityId opened_by = 0;
  bool rezzed = false;  // a resurrection was accepted (not persisted: xp_lost is 0 by then)
  // Group loot (mob corpses): who shares it, and when round-robin items become free for all of them.
  std::vector<std::int64_t> party;
  std::uint32_t free_tick = 0;
  // Phase 14: a raid kill under master loot: the raider who holds every item and hands each out.
  std::int64_t master = 0;
  bool empty() const;
  bool shared_with(std::int64_t char_id) const;
};

struct ZonePlayerInit {
  std::uint32_t session = 0;
  std::int64_t char_id = 0;
  std::string name;
  std::string race;
  std::string class_id;
  int gender = 0;  // 0 = female, 1 = male
  std::uint32_t look = 0;  // Phase 75
  int free_restyles = 0;
  int level = 1;
  Vec3 pos;
  float yaw = 0.0f;
  std::uint64_t xp = 0;
  int hp = -1;  // -1 = full
  int mana = -1;
  int endurance = -1;
  std::uint64_t coin = 0;
  std::uint64_t bank_coin = 0;
  std::vector<std::pair<int, ItemStackState>> items;  // slot code -> stack
  std::vector<std::pair<int, float>> item_seconds;    // slot -> seconds a summoned item has left
  std::vector<SkillState> skills;
  std::string bind_zone;
  Vec3 bind_pos;
  float bind_yaw = 0.0f;
  std::vector<std::string> spellbook;  // empty for a new caster: the class starter spells are granted
  std::vector<std::string> gems;       // up to kMaxGems ("" = empty)
  std::vector<SavedBuff> buffs;
  std::vector<SavedTimer> timers;
  std::vector<std::pair<std::string, int>> factions;  // earned standing
  std::string quests = "{}";
  std::string guild_tag;  // Phase 7: shown under the name
  std::uint32_t guild_crest = 0;  // Phase 77: drawn on a cloak (halls.hpp)
  std::string lockouts = "{}";  // Phase 15: Lockouts::to_json
  std::vector<std::string> books;  // Phase 16: recipe books read
  bool hide_helmet = false;        // Phase 73
  std::string companions = "[]";   // Phase 62: companions_to_json
  bool gm = false;                 // Phase 17: the account is a game master's
};

// A persisted player corpse being placed back into the world (server start).
struct CorpseInit {
  std::int64_t db_id = 0;
  std::int64_t owner_char_id = 0;
  std::string owner_name;
  int level = 1;
  Vec3 pos;
  float yaw = 0.0f;
  std::uint64_t coin = 0;
  std::vector<CorpseItem> items;  // origin = the slot code each came from
  std::uint64_t xp_lost = 0;
  bool rezzed = false;            // Phase 66: only for one moved to another zone (it is not stored)
  float seconds_left = 3600.0f;
};

class ZoneSink {
 public:
  virtual ~ZoneSink() = default;
  ZoneSink() = default;
  ZoneSink(const ZoneSink&) = delete;
  ZoneSink& operator=(const ZoneSink&) = delete;

  // An encoded protocol message for one player (reliable when channel == 0).
  virtual void zone_send(const PlayerEntity& to, std::uint8_t channel, std::span<const std::uint8_t> packet) = 0;
  // A MoveCorrection has been decided for `to` (the sink sends it).
  virtual void zone_correction(const PlayerEntity& to, const char* reason) = 0;
  virtual void zone_violation(const PlayerEntity& who, const char* reason) = 0;
  // Persistence hooks. The zone's in-memory state is authoritative; these record it.
  virtual void zone_player_died(const PlayerEntity& /*p*/, const CorpseEntity& /*corpse*/) {}
  virtual void zone_corpse_looted(const CorpseEntity& /*corpse*/, const PlayerEntity& /*looter*/) {}
  virtual void zone_corpse_removed(const CorpseEntity& /*corpse*/) {}
  // Phase 78: the zones (their ids) in which a character's bodies lie, with something still on them.
  virtual std::vector<std::string> zone_bodies_of(std::int64_t /*char_id*/) const { return {}; }
  virtual void zone_character_changed(const PlayerEntity& /*p*/) {}
  // A resurrection was accepted: the corpse (no XP left to restore) and the owner together.
  virtual void zone_corpse_resurrected(const CorpseEntity& /*corpse*/, const PlayerEntity& /*owner*/) {}
  // A trade completed: both characters must be saved together, in one transaction.
  virtual void zone_trade_completed(const PlayerEntity& /*a*/, const PlayerEntity& /*b*/) {}
  // Items moved between two players' reach (a loot roll won straight into a pack, etc.): save both now.
  virtual void zone_items_awarded(const PlayerEntity& /*p*/) {}
  // Phase 17: a monster died (raid marks on it clear).
  virtual void zone_mob_died(const std::string& /*zone*/, EntityId /*mob*/) {}
  // Phase 37: whether the player listens on a chat channel (/channel say off silences town chatter too).
  virtual bool zone_hears(const PlayerEntity& /*to*/, std::uint8_t /*channel*/) const { return true; }
  // Phase 60: whether the player ignores the other: then nothing the other shares reaches them.
  virtual bool zone_ignores(const PlayerEntity& /*to*/, const PlayerEntity& /*from*/) const { return false; }
  // Phase 77: the player walked out of the guild hall this zone is; where that comes out is the game server's to say.
  virtual void zone_hall_exit(const PlayerEntity& /*p*/) {}
  // Phase 77: the player had their share in something a guild wins a trophy for.
  virtual void zone_trophy_won(const PlayerEntity& /*p*/, const TrophyDef& /*trophy*/) {}
};

enum class InputResult { Queued, Stale, QueueFull, UnknownEntity };

// A player leaving this zone (zone line, travel, a portal, respawning at a bind elsewhere). The game
// server moves them after the zone's tick.
struct ZoneTransfer {
  EntityId player = 0;
  std::int64_t char_id = 0;
  Destination to;
  std::string reason;
};

// Phase 17: when each character not in a raid must leave a raid dungeon (by character id). The game server
// owns it, so it outlives a zone that unloads, and logging out and back in resumes the countdown.
struct RaidEvictDue {
  std::string zone;
  std::uint32_t due = 0;  // server tick
};
using RaidEvictTable = std::unordered_map<std::int64_t, RaidEvictDue>;

class Zone {
 public:
  static constexpr std::uint32_t kMaxInputsPerTick = 2;
  static constexpr std::uint32_t kMovingGraceTicks = 4;  // Phase 21: ticks without input before a mover counts as standing
  static constexpr std::uint32_t kCorrectionCooldownTicks = 10;
  static constexpr std::uint32_t kPaceHoldTicks = 40;  // 2 s: inputs predicted before a slow-down still arriving
  static constexpr float kInterestHysteresis = 1.15f;
  static constexpr std::uint32_t kHeartbeatTicks = 20;

  Zone(const ZoneDef& def, const Content& content, float dt, std::uint64_t seed = 1);

  const ZoneDef& def() const { return def_; }
  Bounds bounds() const { return {def_.min_x, def_.min_z, def_.max_x, def_.max_z}; }
  std::size_t player_count() const { return players_.size(); }
  std::size_t mob_count() const { return mobs_.size(); }
  std::size_t corpse_count() const { return corpses_.size(); }
  // Phase 19 (audit, low): a deleted character's corpses go with it (their rows went with the character).
  void remove_corpses_of(std::int64_t char_id, ZoneSink& sink);
  const std::map<EntityId, CorpseEntity>& corpses() const { return corpses_; }
  // Phase 12: whether two monsters fight each other: a city guard and a wild monster (no pets, no
  // two guards), either way round.
  static bool mobs_hostile(const MobEntity& a, const MobEntity& b);
  std::size_t npc_count() const { return npcs_.size(); }
  std::uint32_t now() const { return tick_; }
  std::uint32_t ticks(float seconds) const;

  // Clamps the spawn position into bounds. Returns the new entity id.
  EntityId add_player(const ZonePlayerInit& init);
  // Closes loot, drops threat, and despawns for watchers. Dead players are revived at their
  // bind point first (their corpse stays), so what gets saved afterwards is a living character.
  void remove_player(EntityId id, ZoneSink& sink);
  // Sends ability list, skills, inventory, and stats (on entering the world).
  void send_initial_state(EntityId id, ZoneSink& sink);

  // `recent` (Phase 21): the inputs sent just before this one, newest first (seq-1, seq-2, ...). Any of them
  // never received are queued first, so a lost packet costs no step and the client is not snapped back.
  InputResult queue_input(EntityId id, std::uint32_t seq, const MoveIntent& intent, const Vec3& predicted,
                          std::span<const MoveIntent> recent = {});

  // Player intents (validated here; failures answer the client, they are not violations).
  void set_target(EntityId player, EntityId target, ZoneSink& sink);
  void consider(EntityId player, ZoneSink& sink);  // Phase 78
  // Phase 17: `ranged` names the ranged auto-attack (auto fire); turning one on turns the other off, and
  // turning one off leaves the other as it is.
  void set_auto_attack(EntityId player, bool enabled, ZoneSink& sink, bool ranged = false);
  void use_ability(EntityId player, std::string_view ability_id, EntityId target, ZoneSink& sink);
  void set_sitting(EntityId player, bool sitting, ZoneSink& sink);
  void respawn(EntityId player, ZoneSink& sink);
  void loot_open(EntityId player, EntityId corpse, ZoneSink& sink);
  void loot_take(EntityId player, EntityId corpse, std::uint8_t slot, ZoneSink& sink);
  // Phase 14: the master looter of a raid kill hands item `slot` to `to`, a raider who was at the kill.
  void loot_give(EntityId player, EntityId corpse, std::uint8_t slot, const std::string& to, ZoneSink& sink);
  void loot_close(EntityId player, EntityId corpse, ZoneSink& sink);
  // Spells (zone_spells.cpp).
  void cast_spell(EntityId player, int gem, EntityId target, ZoneSink& sink);
  void stop_cast(EntityId player, ZoneSink& sink);
  void memorize_spell(EntityId player, int gem, std::string_view spell_id, ZoneSink& sink);
  void scribe_spell(EntityId player, int slot, ZoneSink& sink);
  void trainer_open(EntityId player, EntityId npc, ZoneSink& sink);
  void trainer_buy(EntityId player, EntityId npc, std::string_view item_id, ZoneSink& sink);
  // Answers the pending offer with this id; replies to an older (replaced) offer are ignored.
  void rez_response(EntityId player, std::uint32_t offer_id, bool accept, ZoneSink& sink);
  // Pets (zone_pets.cpp).
  void pet_command(EntityId player, PetOrder order, EntityId target, ZoneSink& sink);
  // Items, vendors, bank, trade, loot rolls (zone_items.cpp, zone_trade.cpp).
  void move_item(EntityId player, SlotCode from, SlotCode to, int count, ZoneSink& sink);
  void destroy_item(EntityId player, SlotCode slot, std::string_view item_id, ZoneSink& sink);
  void use_item(EntityId player, SlotCode slot, EntityId target, ZoneSink& sink);
  void vendor_open(EntityId player, EntityId npc, ZoneSink& sink);
  void vendor_buy(EntityId player, EntityId npc, std::string_view item_id, int count, bool buyback, ZoneSink& sink);
  void vendor_sell(EntityId player, EntityId npc, SlotCode slot, int count, ZoneSink& sink);
  void bank_open(EntityId player, EntityId npc, ZoneSink& sink);
  void bank_coin(EntityId player, bool deposit, std::uint64_t amount, ZoneSink& sink);
  // Tradeskills (zone_crafts.cpp, Phase 13): use a station, combine a recipe there.
  void craft_open(EntityId player, EntityId npc, ZoneSink& sink);
  void craft_combine(EntityId player, EntityId npc, std::string_view recipe_id, ZoneSink& sink, std::uint16_t request = 0);
  int craft_skill(const PlayerEntity& p, std::string_view tradeskill) const;
  // Phase 16: the recipe is known (it needs no book, or its book has been read).
  bool knows_recipe(const PlayerEntity& p, const RecipeDef& r) const;
  void trade_request(EntityId player, EntityId target, ZoneSink& sink);
  void trade_respond(EntityId player, EntityId from, bool accept, ZoneSink& sink);
  void trade_set_item(EntityId player, int index, SlotCode slot, ZoneSink& sink);
  void trade_set_coin(EntityId player, std::uint64_t coin, ZoneSink& sink);
  // trade_id and revision (from TradeState) must match: accepting an offer that changed since is ignored.
  void trade_accept(EntityId player, bool accept, ZoneSink& sink, std::uint32_t trade_id = 0, std::uint32_t revision = 0);
  void trade_cancel(EntityId player, const std::string& message, ZoneSink& sink);
  void loot_roll_choice(EntityId player, std::uint32_t roll_id, RollChoice choice, ZoneSink& sink);
  // Travel NPCs (zone_travel.cpp): teleporters, ferries and binders.
  void travel_open(EntityId player, EntityId npc, ZoneSink& sink);
  void travel_choose(EntityId player, EntityId npc, std::string_view dest, ZoneSink& sink);
  // Barbers (zone_barber.cpp, Phase 75).
  void barber_open(EntityId player, EntityId npc, ZoneSink& sink);
  void barber_restyle(EntityId player, EntityId npc, std::uint32_t look, std::uint64_t cost, ZoneSink& sink);
  // Hired companions (zone_companions.cpp, Phase 62).
  void recruiter_open(EntityId player, EntityId npc, ZoneSink& sink);
  void companion_hire(EntityId player, EntityId npc, std::string_view person, ZoneSink& sink);
  void companion_command(EntityId player, CompanionOrder order, std::string_view person, EntityId target, ZoneSink& sink);
  std::vector<SavedCompanion> saved_companions(const PlayerEntity& p) const;
  // Players leaving this zone since the last call (the game server moves them).
  std::vector<ZoneTransfer> take_transfers();
  // Where a destination ("bind", "safe_spot", a city or travel point id) is for this player.
  bool resolve_destination(const PlayerEntity& p, const std::string& destination, Destination& out) const;
  // Re-summons a pet that followed its owner here from another zone.
  void restore_pet(EntityId player, const std::string& pet_id, int level, float hp_fraction, ZoneSink& sink);
  const CollisionMap& collision() const { return collision_; }
  const NavGrid& nav() const { return nav_; }
  float ground_at(float x, float z) const { return def_.ground_at(x, z); }
  // The zone line a point is inside, if any.
  const ZoneLineDef* zone_line_at(float x, float z) const;
  bool has_player_corpses() const;
  bool rare_on_its_way() const;  // Phase 82: one promised to somebody's quest has yet to come
  // Factions (zone_factions.cpp).
  int standing(const PlayerEntity& p, std::string_view faction) const;
  Regard regard(const PlayerEntity& p, std::string_view faction) const;
  // Adds earned standing (a quest reward, a GM tool) and tells the player.
  void adjust_faction(EntityId player, std::string_view faction, int delta, ZoneSink& sink);
  // Quests (zone_quests.cpp).
  void npc_talk(EntityId player, EntityId npc, ZoneSink& sink);
  void npc_choose(EntityId player, EntityId npc, std::string_view key, ZoneSink& sink);
  // Phase 78: begins `quest` for a character who has done nothing yet and was not asked before; true if it did.
  bool begin_first_steps(EntityId player, std::string_view quest, ZoneSink& sink);
  void quest_abandon(EntityId player, std::string_view quest_id, ZoneSink& sink);
  // Phase 60: offers a quest the player is on to their group mates in the zone who could take it, and a mate's answer.
  void quest_share(EntityId player, std::string_view quest_id, ZoneSink& sink);
  void quest_share_answer(EntityId player, bool accept, ZoneSink& sink);
  // Phase 61 (zone_titles.cpp): go by a title one has earned ("" = none); "/title ..."; the text after a player's name.
  // Phase 73: whether anyone sees the helmet they wear.
  void show_helmet(EntityId player, bool show, ZoneSink& sink);
  void title_choose(EntityId player, std::string_view title_id, ZoneSink& sink);
  void companion_gift(EntityId player, std::string_view person, std::string_view item, ZoneSink& sink);  // Phase 63
  void deeds_open(EntityId player, ZoneSink& sink);  // Phase 63: the list, for the journal
  void title_command(EntityId player, std::string_view what, ZoneSink& sink);
  std::string title_of(const PlayerEntity& p) const;
  // How many of an item the player carries in the pack and its bags.
  int carried(const PlayerEntity& p, std::string_view item_id) const;
  void set_loot_rule(EntityId player, LootRule rule, ZoneSink& sink);
  // Auctions (the board itself lives in the game server). Checks the player is alive, not trading,
  // and near an auctioneer; on failure answers the player and returns false.
  bool at_auctioneer(EntityId player, EntityId npc, ZoneSink& sink);
  // Removes a pack item for a listing after charging the fee. Returns false (and answers) if refused.
  bool take_for_auction(EntityId player, SlotCode slot, std::string_view item_id, std::uint64_t fee, ItemStackState& out, ZoneSink& sink);
  // Gives an auction item to a player's pack (and optionally charges `price`). False if no room/coin.
  bool give_from_auction(EntityId player, const ItemStackState& stack, std::uint64_t price, ZoneSink& sink);
  // Phase 70, for the guild bank: a banker's window is open and they stand in reach of them (is_banking), and are free to
  // move things (at_banker, which tells them if not).
  bool is_banking(EntityId player) const;
  bool at_banker(EntityId player, ZoneSink& sink);
  // How many of this pack stack may go into a guild's bank: 0 when it may not, and they are told why.
  int can_bank_for_guild(EntityId player, SlotCode slot, std::string_view item_id, ZoneSink& sink);
  // Phase 86: likewise into a chest of their own home, but for what one may have only once.
  int can_store_at_home(EntityId player, SlotCode slot, std::string_view item_id, ZoneSink& sink);
  bool take_for_guild(EntityId player, SlotCode slot, int count);  // right after can_bank_for_guild allowed it
  void take_coin(EntityId player, std::uint64_t amount);
  void add_coin(EntityId player, std::uint64_t amount, ZoneSink& sink);
  // Messages the player through the zone's system channel.
  void tell(EntityId player, const std::string& text, ZoneSink& sink);
  // Gives a stack to a player's pack (tests and GM tools). Returns false if it did not all fit.
  bool give(EntityId player, const std::string& item_id, int count, ZoneSink& sink);
  bool in_trade(EntityId player) const;
  // Seconds a summoned item has left (0 = permanent), for saving.
  float item_seconds_left(const ItemStackState& s) const;

  // What a player's beneficial effects and recast timers look like for saving.
  std::vector<SavedBuff> saved_buffs(const PlayerEntity& p) const;
  std::vector<SavedTimer> saved_timers(const PlayerEntity& p) const;

  // Places a persisted player corpse (server start).
  EntityId add_corpse(const CorpseInit& init);
  // Places a mob outside any spawn group (tests and future GM commands). It never respawns.
  // The zone keeps its own copy of `def`.
  EntityId spawn_mob(const MobDef& def, const Vec3& pos);

  void tick(std::uint32_t server_tick, ZoneSink& sink);
  // Phase 8: where the tick time goes, cumulative nanoseconds per phase (the health endpoint and the
  // load test read it). Names in kTickPhaseNames.
  const TickPhases& tick_phases() const { return phases_; }

  PlayerEntity* find(EntityId id);
  const PlayerEntity* find(EntityId id) const;
  PlayerEntity* find_by_char(std::int64_t char_id);
  MobEntity* find_mob(EntityId id);
  CorpseEntity* find_corpse(EntityId id);
  void for_each_player(const std::function<void(const PlayerEntity&)>& fn) const;
  void for_each_mob(const std::function<void(const MobEntity&)>& fn) const;
  void for_each_corpse(const std::function<void(const CorpseEntity&)>& fn) const;
  // Appends ids of entities (any kind) within radius (inclusive) of pos.
  void players_near(const Vec3& pos, float radius, std::vector<EntityId>& out) const;
  const NpcEntity* herald() const;  // Phase 64: who cries the group board's notices here (nullptr = nobody)
  // Phase 65 (zone_events.cpp): the world event here. It begins `muster_seconds` from now; false: there is one already.
  // `def` must outlive it (it is the content's). `stop_event` ends it at once, for nobody's gain.
  bool start_event(const EventDef& def, float muster_seconds, ZoneSink& sink);
  void stop_event(ZoneSink& sink);
  const ZoneEvent* event() const { return event_.get(); }
  // Phase 66 (zone_delves.cpp): makes this zone, which delve_zone() laid out, a floor of a delve, and puts its people in it.
  // What the setup points to is the content's, and outlives it.
  void start_delve(DelveSetup setup);
  const DelveFloor* delve() const { return delve_.get(); }
  // Everyone still here is set down at its door, the dead too; for one nobody goes on from.
  void clear_delve(ZoneSink& sink);
  // Out of it by their own choice: not dead, nor in a fight. `why`: the reason, if not.
  bool leave_delve(EntityId player, ZoneSink& sink, std::string& why);
  // Whether all here may go on to the next floor: it is won, nobody lies dead, and nobody's things are left behind.
  bool delve_done(std::string& why) const;
  // Phase 76: the hoard of an elder keeper, once it is open: what there is in it for a player who stands by it, and taking one of
  // those. Whoever goes without looking takes the tallies (delve_hoard_go).
  void hoard_open(EntityId player, ZoneSink& sink);
  void hoard_take(EntityId player, std::string_view item, ZoneSink& sink);
  void delve_hoard_go(EntityId player, ZoneSink& sink);
  bool delve_door_shut(bool vault) const;
  std::int64_t delve_speaker() const;  // the character who says when they go deeper (0 = anybody)
  void finish_delve(bool won, ZoneSink& sink);  // (it does so by itself; /gm delve)
  // The delve-warden `npc`, if they are within reach of the player and will have to do with them (else says why not).
  const NpcEntity* delver_open(EntityId player, EntityId npc, ZoneSink& sink);
  std::vector<CorpseInit> take_player_corpses();  // out of the zone, to be put somewhere else
  int event_seconds_left() const;
  // Test hook: the player counts as fighting from now (as if they had just struck or been struck).
  void mark_in_combat(EntityId player) {
    if (PlayerEntity* p = find(player)) mark_combat(*p);
  }
  // Test hook: gives a player XP (level-ups included).
  void grant_xp(EntityId player, std::uint64_t amount, ZoneSink& sink);
  // GM/test hook (and the path mob spells will use): puts a spell's lasting part on a player or
  // mob as if a level `caster_level` caster with no entity had cast it. Skips resists. Returns
  // what the stacking rules decided.
  // `caster` and `caster_name` (a mob casting it, Phase 15) are recorded on the effect: a fear runs from
  // its caster.
  StackAction force_effect(EntityId target, const AbilityDef& spell, int caster_level, ZoneSink& sink, EntityId caster = 0,
                           const std::string& caster_name = "", int stacks = 1);
  NpcEntity* find_npc(EntityId id);
  void for_each_npc(const std::function<void(const NpcEntity&)>& fn) const;

  // --- Phase 7: social (zone_social.cpp)
  // The game server's groups: shared XP, the loot party, quest and faction credit, group spells and
  // group-aware threat. nullptr (tests, or before the server sets it) = everyone is on their own.
  void set_groups(const GroupRegistry* groups) { player_groups_ = groups; }
  const Group* group_of(const PlayerEntity& p) const;
  // Phase 14: the game server's raids (whole groups joined together). A raid shares experience, kill
  // credit and loot as one party; group spells stay with the group.
  void set_raids(const RaidRegistry* raids) { player_raids_ = raids; }
  // Phase 17: the game server's raid-dungeon eviction deadlines (without one, the zone keeps its own).
  void set_raid_evictions(RaidEvictTable* table) { shared_evict_due_ = table; }
  // Phase 18: off until the game server has loaded its groups and raids after a start (until then nobody
  // looks to be in a raid, and raiders logging in would be counted down to eviction).
  void set_raid_entry_checks(bool on) { raid_entry_checks_ = on; }
  const Raid* raid_of(const PlayerEntity& p) const;
  // Phase 15: real time (unix seconds) for raid lockouts; the game server sets it every tick.
  void set_wall_clock(std::int64_t unix_seconds) { wall_now_ = unix_seconds; }
  // Phase 36: whether it is night (the game server tells each zone once a second). The first call, when the zone has
  // just loaded, sends anyone out of their hours indoors at once instead of walking home.
  void set_night(bool night);
  void set_night_part(float part) { night_part_ = std::clamp(part, 0.0f, 1.0f); }  // Phase 58: how far through the night (0..1)
  bool night() const { return night_; }
  // Phase 46: which day of the world it is (told along with the hour): a new day's goods are on the hawkers' trays.
  void set_day(std::int64_t day);
  // Phase 18: a zone loaded while the server runs starts on the server's tick, so the deadlines of what is
  // restored into it before its first tick (corpses, buffs, recast timers) are not measured from 0.
  void set_tick(std::uint32_t server_tick) { tick_ = server_tick; }
  std::int64_t wall_clock() const { return wall_now_; }
  // Like group_here, over the whole raid when `p` is in one (the loot party, group-aware threat).
  std::vector<PlayerEntity*> allies_here(const PlayerEntity& p, const Vec3& where, float range, bool alive_only);
  // `p` and the members of its group who are in this zone and within `range` of `where` (living only
  // when `alive_only`). `p` comes first. Solo players get just themselves.
  std::vector<PlayerEntity*> group_here(const PlayerEntity& p, const Vec3& where, float range, bool alive_only);
  // The guild name others see under the player; re-sent to everyone who can see them.
  void set_guild_tag(EntityId player, const std::string& tag, std::uint32_t crest, ZoneSink& sink);
  // Phase 77 (zone_social.cpp): the hall-steward `npc`, if they are within reach of the player and will have to do with them (else
  // says why not); and out of a guild's hall by their own choice, to `door`.
  const NpcEntity* steward_open(EntityId player, EntityId npc, ZoneSink& sink);
  const NpcEntity* deedkeeper_open(EntityId player, EntityId npc, ZoneSink& sink);  // Phase 86: the same
  // Phase 86: what furniture stands in the way here, besides the room's own walls (a home's or a hall's: homes.hpp).
  void set_furniture(const std::vector<Obstacle>& circles, const std::vector<WallBox>& boxes);
  // Where everybody in here stands, and those who follow them.
  std::vector<Vec3> standing() const;
  bool leave_hall(EntityId player, const Destination& door, ZoneSink& sink, std::string& why);
  // /assist: targets what `helped` (a player here) is targeting. False (and answers) when there is nothing.
  bool assist(EntityId player, EntityId helped, ZoneSink& sink);
  // GM tools: set a level (XP to the start of it), and move someone (here, or queued to another zone).
  void gm_set_level(EntityId player, int level, ZoneSink& sink);
  void gm_move(EntityId player, const Destination& to, ZoneSink& sink, const char* why = "gm");
  // Movement input sequence after a zone change: the client continues its counter kZoneChangeSeqGap
  // above where it was, and the new zone drops anything at or below that floor (inputs the old world
  // sent before the client heard of the move). Shared with client/scripts/world/world.gd.
  static constexpr std::uint32_t kZoneChangeSeqGap = 200;
  // `floor` set: only inputs newer than it are taken. Unset: the next input starts a fresh sequence.
  void reset_input_seq(EntityId player, bool has_floor, std::uint32_t floor);
  // Phase 8: whether a player hit or was hit within rules.combat.in_combat_seconds.
  bool player_in_combat(EntityId player) const;
  // Forgets what a player's client has been shown, so everything nearby is spawned again (a reconnect).
  void reset_interest(EntityId player);
  // GM/test hook: kills a mob outright, with no experience or loot credit for anyone.
  void gm_kill_mob(EntityId mob, ZoneSink& sink);
  // Phase 44 test hook: a camp member sets find `find` (of its bark set) down by its fire, as if home from an errand.
  void leave_find(EntityId member, int find);
  // Phase 48 test hook: the member's camp may put a pile to use from now on.
  void hurry_chore(EntityId member);

 private:
  TickPhases phases_{};
  struct SpawnGroup {
    const MobDef* def = nullptr;
    MobSpawn spawn;
    int alive = 0;
    const MobDef* rare = nullptr;  // the named rare that sometimes takes a member's place
    bool rare_alive = false;
    bool rare_next = false;  // Phase 82: one of the place fell while somebody there had a quest for the rare: it is next
    // Phase 36: the patrol's points, settled on open ground once when the zone loads (a road stretch's points, or
    // the spawn's own route); empty = no patrol.
    std::vector<Vec3> route{};
    std::uint32_t roused_until = 0;  // Phase 39: a camp that cried out stays up (nobody turns in) until this tick
    // Phase 41: a camp's day errands: the member out on one (0 = none) and when the next may set out (0 = not yet
    // chosen).
    EntityId errand_member = 0;
    EntityId last_errand_member = 0;  // who went last (another goes next, if the camp has another to send)
    std::uint32_t next_errand_tick = 0;
    // Phase 44: the piles by the fire, one per kind of find left there (its stock visual, in the content; nullptr =
    // an empty place), each find in it going at its own tick (oldest left first); changed since the zone's
    // players were told.
    struct StockPile {
      const std::string* left = nullptr;
      std::vector<std::uint32_t> until{};
    };
    std::vector<StockPile> stock{};
    bool stock_dirty = false;
    // Phase 48: the camp member putting a pile to use (0 = none), when the next may (0 = not yet chosen), and the tick
    // until which the fed fire burns high (0 = it does not).
    EntityId chore_member = 0;
    std::uint32_t next_chore_tick = 0;
    std::uint32_t fire_high_until = 0;
    std::uint32_t stoke_tick = 0;  // Phase 50: when the watch is to build the fire up for the night (0 = it need not)
    // Phase 55: supper at nightfall: due (waiting for the fire to be built up, then for its cook), cooking or being
    // eaten; its cook (0 = not chosen yet); what cooks over the fire (a cook visual, nullptr = nothing) and the find
    // it was made from, in its cook's own set (the eaters' portions are of what looks like that); when the step ends (Due: given up
    // waiting; Eating: supper is over); when the next line is said over it.
    Supper supper = Supper::None;
    EntityId cook = 0;
    EntityId server = 0;  // (Eating) the cook that served it, till it sits down to it too: the meal's time runs from then
    const std::string* cooking = nullptr;
    const CampFind* meal = nullptr;
    std::uint32_t supper_until = 0;
    std::uint32_t supper_say_tick = 0;
    // Phase 57: what supper left, kept by the fire till morning (the find it was made of, in the content; nullptr = none);
    // whether the meal going on (supper, above) is breakfast, made of it at dawn; when the watch calls the camp up of a
    // morning without one (0 = it need not); and whether it has been called up (they rise together, not in their own time).
    const CampFind* kept = nullptr;
    bool breakfast = false;
    std::uint32_t wake_tick = 0;
    std::uint32_t cook_look = 0;  // Phase 68: nobody could cook: not looked for again before this tick
    bool called = false;
    // Phase 58: when its watch may next nod off (0 = not yet timed tonight), the one nodding now (0 = none), how long
    // its nod lasts once it is down on its seat, and till when it may take getting there.
    std::uint32_t nod_tick = 0;
    EntityId nodder = 0;
    std::uint32_t nod_ticks = 0;
    std::uint32_t nod_seat_by = 0;
    // Phase 48: townsfolk: the loads set down along the route, oldest first (load: an index into the group's
    // definition's loads). fresh: set down on the visit its bearer is still making, so not the one taken up next.
    struct LaidLoad {
      int load = 0;
      Vec3 pos{};
      float yaw = 0.0f;
      std::uint32_t until = 0;
      bool fresh = false;
    };
    std::vector<LaidLoad> laid{};
  };
  // Phase 35: a patrolling mob's spawn group (nullptr when it does not patrol), and a point of its patrol.
  const SpawnGroup* patrol_of(const MobEntity& m) const;
  static Vec3 patrol_point(const SpawnGroup& g, int i);
  // Phase 35: moves a patrol's destination on to its next point, or back to the one it was walking to when a
  // fight took it off its way.
  void advance_patrol(MobEntity& m, const SpawnGroup& g);
  void head_home(MobEntity& m, const SpawnGroup& g);
  // Phase 36: whether a spawn group is out at this hour, where its members go home to, and a calm member going
  // indoors out of its hours (unseen until they begin again).
  bool on_duty(const SpawnGroup& g) const;
  Vec3 home_point(std::size_t g) const;
  void go_indoors(MobEntity& m, ZoneSink& sink);
  // Phase 37 (zone_town.cpp): barks, hails and townsfolk who run from fights.
  bool off_duty(const MobEntity& m) const;  // out of its group's hours, or frightened: on its way indoors
  const BarkSet* barks_of(const MobEntity& m) const;
  // A say line to the players within bark_radius who listen on Say, and always to `asked` (a hailer) wherever.
  void say_near(const MobEntity& m, const std::string& text, ZoneSink& sink, EntityId asked = 0);
  void mob_bark(MobEntity& m, ZoneSink& sink);
  bool heard_near(const MobEntity& m, ZoneSink& sink);  // whether a player near enough listens on Say
  // The nearest mob fighting in sight (0 = none); for the watch, not a player's pet (it goes for what the pet
  // fights, which is fighting too).
  EntityId fight_near(const Vec3& at, float radius, bool for_watch = false);
  void townsfolk_watch(MobEntity& m, ZoneSink& sink);   // a calm townsperson notices a fight: flees and calls the watch
  void call_the_watch(const Vec3& at, EntityId fighter, ZoneSink& sink);
  void hail_mob(PlayerEntity& p, MobEntity& m, ZoneSink& sink);
  // Phase 46: whether hailed `m` will talk to `p` at all (not in a fight or frightened, stunned, asleep or their foe);
  // if not, tells `p` why.
  bool mob_listens(PlayerEntity& p, const MobEntity& m, ZoneSink& sink);
  // It turns to `p` and stands `seconds` (not on its way home: then it only turns).
  void mob_attend(MobEntity& m, const PlayerEntity& p, float seconds);
  // The NPC under this entity id: one standing at its place, or a townsperson out on its rounds (nullptr = neither).
  const NpcEntity* service_npc(EntityId id) const;
  // Whether a townsperson who is an NPC has time for `p` now (anyone else always has); if not, tells `p` why.
  bool walker_receives(PlayerEntity& p, EntityId npc, ZoneSink& sink);
  // Someone deals with this NPC: a townsperson stands for them deal_seconds more.
  void walker_attend(EntityId npc, const PlayerEntity& p);
  // Phase 39 (zone_camps.cpp): wild camps. The camp a calm-or-not member belongs to (nullptr: none, or charmed
  // away from it), the first seat none of its living members holds, where a seat is, and a member's evening:
  // true while it has turned in (its walk to its seat, or asleep there), when the AI's own wandering waits.
  const SpawnGroup* camp_of(const MobEntity& m) const;
  bool looks_about(std::size_t who) const;
  int free_camp_seat(std::size_t group) const;
  Vec3 camp_seat_point(const SpawnGroup& g, int seat) const;
  bool camp_evening(MobEntity& m);
  void stand_up(MobEntity& m);
  void camp_cry(MobEntity& m, ZoneSink& sink);  // it spotted (or was set on by) someone: a cry, and the camp is up
  void rouse_camp(const MobEntity& m);          // the camp is up (no line: a member struck down before it could cry)
  float aggro_reach(const MobEntity& m) const;  // its aggro radius, shorter asleep
  // (Phase 58: or the watch nodding off at its seat)
  bool dozing(const MobEntity& m) const { return m.sitting && (m.bedded || m.nod_until > tick_); }  // Phase 48: one on a sitting rock is awake
  // Phase 41 (zone_camps.cpp): a camp member's day errand. camp_errand sends one out when its camp is due one and
  // walks it there, lingers and back: true while it is out (the AI's own wandering waits). end_errand: home again
  // (or called home by nightfall, or charmed away), its own home taken up again and the camp's next errand timed.
  bool camp_errand(MobEntity& m, ZoneSink& sink);
  bool start_errand(MobEntity& m, SpawnGroup& g, ZoneSink& sink);
  void end_errand(MobEntity& m);
  float errand_walk_seconds(const MobEntity& m, const Vec3& to) const;  // how long it may take walking there
  // Phase 43: what a camp member carries home (an item visual id, "" = nothing), and telling the players who know
  // of it when that changes (EntityEquipment; once a tick at most, from the mob update).
  std::string carry_visual(const MobEntity& m) const;
  void townsperson_load(MobEntity& m, AiState was, ZoneSink& sink);  // Phase 47: at a stop, or setting off from one
  void route_task(MobEntity& m, AiState was, ZoneSink& sink);  // Phase 54: at a stop of a round with tasks
  // Done (finished = true: at its end, or broken off for a word with a player) it takes up what the task then carries;
  // called off (a fight, fear, nightfall) it keeps what it has (or has dropped).
  void end_task(MobEntity& m, bool finished);
  // Phase 51 (zone_town.cpp): a townsperson with empty hands, resting at a stop or passing by, may walk over to a hawker
  // in sight and buy one of its goods. town_shop sees it through: true while it is shopping (the AI's own wandering waits).
  // start_shop: a hawker near enough to buy from, and the walk over begun. end_shop: done, or called off (the hawker
  // freed). shop_line (declared below): a tray line it may take one from.
  bool town_shop(MobEntity& m, ZoneSink& sink);
  bool start_shop(MobEntity& m);
  bool held_still(const MobEntity& m) const;  // stunned or mesmerized
  void end_shop(MobEntity& m);
  // Phase 52 (zone_town.cpp): two townsfolk about their errands, meeting on their rounds, may stop for a word.
  // town_chat sees it through, for either of them: true while it talks, or waits for the other (the AI's own
  // wandering waits). about_town: a townsperson on its rounds (who shops and talks), whatever it is doing now.
  // free_to_talk: and calm, on duty, not held still, nor shopping, with lines for it. start_chat: one near, the walk
  // over begun. end_chat: done, or called off (both go on with their rounds).
  bool town_chat(MobEntity& m, ZoneSink& sink);
  bool about_town(const MobEntity& m) const;
  bool free_to_talk(const MobEntity& m) const;
  bool start_chat(MobEntity& m);
  void end_chat(MobEntity& m);
  // Phase 53 (zone_town.cpp): townsfolk about their errands who see `what` happen at `at` (in sight, within bark_radius)
  // remember it; `m` learns `n` (saw or heard) unless it knows something newer; whether news is still talked of; the
  // line `teller` tells it with ("" when its set has none).
  void witness(const MobEntity::News& what, const Vec3& at);
  void learn(MobEntity& m, const MobEntity::News& n, bool saw);
  bool fresh(const MobEntity::News& n) const;
  bool has_news_for(const MobEntity& teller, const MobEntity& listener) const;  // fresh, and the listener has not heard it
  std::string news_line(const MobEntity& teller, const MobEntity::News& n);
  void send_carry(MobEntity& m, ZoneSink& sink);
  // Phase 44 (zone_camps.cpp): a find set down by the fire joins its camp's piles (when it leaves anything); the
  // piles' finds go in time. tick_camp_stock (once a second) clears what has gone and tells the zone's players of a
  // camp whose piles changed, and a newcomer of every camp's that has any; camp_stock_msg is what they are sent.
  void leave_by_fire(SpawnGroup& g, const MobEntity& m);
  // Phase 48: putting a pile to use. camp_chore sends an idle member to one when its camp is due and sees it through:
  // true while it is busy (the AI's own wandering waits). end_chore: done, or called off (it drops what it carried).
  // use_at: where it stands at the pile, or sits on it. pile_point: a pile's place on the ring.
  bool camp_chore(MobEntity& m, ZoneSink& sink);
  bool start_chore(MobEntity& m, SpawnGroup& g);
  // Phase 50: the camp's watch (seat 0) goes to build up the fire, once it is due after dusk.
  bool start_stoking(MobEntity& m, SpawnGroup& g);
  // Phase 55: supper. tick_suppers (every tick) calls a camp's supper off (dawn, a cry, nobody cooked in time, its cook
  // fallen), picks its cook, has the eaters say a line now and then, and ends it. start_cooking: the cook, once the fire
  // is built up, sets off for a pile with food in it. end_supper: over (or called off); the eaters stop as they next
  // think. start_eating / stop_eating: a member sat at its seat is served (its portion in hand), or done.
  void tick_suppers(ZoneSink& sink);
  bool camp_has_food(const SpawnGroup& g) const;  // a camp's piles hold something its people make a meal of
  bool start_cooking(MobEntity& m, SpawnGroup& g);
  void end_supper(SpawnGroup& g);
  // Phase 57: breakfast, a supper of what the last one left (SpawnGroup::kept), at dawn while the others sleep on.
  // keep_leftovers: supper is eaten, and what is left of it put by. call_up: the watch calls the camp up of a morning
  // without one, once it is time. pile_holds: something a find `left` lies at a pile's place (or is kept: kKeptPlace).
  static constexpr std::size_t kKeptPlace = static_cast<std::size_t>(-1);
  void keep_leftovers(SpawnGroup& g);
  void call_up(std::size_t group, ZoneSink& sink);
  // Phase 58: the watch nods off at its seat now and then late in the night, and wakes with a start.
  void tick_nod(std::size_t group, ZoneSink& sink);
  static bool pile_holds(const SpawnGroup& g, std::size_t place, const std::string& left);
  // can_breakfast: whether any living member still of the camp makes a breakfast of what was kept. give_up_meal: nobody
  // can (or would) see to the meal; a camp still lying in for its breakfast is called up instead.
  bool can_breakfast(std::size_t group) const;
  void give_up_meal(SpawnGroup& g);
  static int breakfast_find(const BarkSet& set, const SpawnGroup& g);  // which of a set's finds was kept (-1: none of them)
  void start_eating(MobEntity& m, const SpawnGroup& g);
  void stop_eating(MobEntity& m);
  void end_chore(MobEntity& m);
  Vec3 pile_point(const SpawnGroup& g, std::size_t place) const;
  void take_from_pile(SpawnGroup& g, std::size_t place);
  // Phase 48 (zone_town.cpp): a townsperson's load, lying beside where it was set down (nothing when there is no
  // room), and the one it takes up as it sets off again (-1 = none waits there).
  void lay_load(MobEntity& m, const Vec3& by, bool fresh);
  int take_up_load(const MobEntity& m);
  void prune_stock(SpawnGroup& g);  // drops the finds whose time is up (marking the camp changed)
  void tick_camp_stock(ZoneSink& sink);
  proto::CampStock camp_stock_msg(std::size_t group) const;
  std::uint32_t bark_quiet_until_ = 0;   // no bark in the zone before this tick (social.town.bark_gap_seconds)
  std::uint32_t alarm_quiet_until_ = 0;  // nor another alarm
  // Phase 40: a guard orders off a player its city threatens (but does not yet scowl at) before it attacks: the
  // player has social.town.warn_seconds to get out of the guards' sight. One warning a faction: every guard of the
  // city keeps to it, and one who comes back before warn_forget_seconds more is not warned again.
  struct GuardWarning {
    EntityId player = 0;
    std::string faction;
    std::uint32_t until = 0;   // the grace ends (then any guard of the faction that sees them attacks)
    std::uint32_t forget = 0;  // the warning is forgotten (a player seen after this is warned afresh)
  };
  std::vector<GuardWarning> guard_warnings_;
  std::uint64_t news_seen_ = 0;  // Phase 53: how many warnings and sales townsfolk have seen (each one's own MobEntity::News::occurred)
  // What guard `g` does about `p`, whom its faction threatens: attacks (no warn lines, or their grace is over),
  // holds off (warned, still in their grace) or warns them (not warned yet, or long ago). Says nothing itself.
  enum class GuardStance : std::uint8_t { Attack, Hold, Warn };
  GuardStance guard_stance(const MobEntity& g, const PlayerEntity& p);
  // Whether guard `g` must leave `p` out of a fight for now: its city threatens them and they are in their grace or
  // not yet warned (so a fight with a groupmate it hates outright does not pull them in early).
  bool guard_spares(const MobEntity& g, const PlayerEntity& p);
  // Warns `p` off (a warn line and how long they have) and starts their grace. Uses scratch_near_ (say_near).
  void guard_warn(const MobEntity& g, const PlayerEntity& p, ZoneSink& sink);
  bool night_ = false;
  bool night_known_ = false;
  float night_part_ = 0.0f;  // Phase 58: how far through the night it is (0 by day; the game server says)
  std::int64_t day_ = 0;  // Phase 46: the day of the world (the hawkers' trays)
  bool indoors_at_once_ = false;  // the zone just learned the hour: the off-duty go indoors without walking home

  // --- movement and interest (zone.cpp)
  void apply_inputs(PlayerEntity& p, ZoneSink& sink);
  void update_interest(PlayerEntity& p, ZoneSink& sink);
  bool entity_position(EntityId id, Vec3& out) const;
  bool spawn_message(EntityId id, proto::EntitySpawn& s) const;
  void send_snapshots(ZoneSink& sink);
  void send_player_stats(PlayerEntity& p, ZoneSink& sink, bool force);
  void respawn_spot_watchers(EntityId who, ZoneSink& sink);

  // --- combat (zone_combat.cpp)
  void player_combat(PlayerEntity& p, ZoneSink& sink);
  // Phase 17: the ranged auto-attack's shot, when one is due (from player_combat).
  void player_fire(PlayerEntity& p, MobEntity& m, ZoneSink& sink);
  // Phase 17: both auto-attacks stop (no message).
  static void stop_attacks(PlayerEntity& p) { p.auto_attack = p.auto_fire = false; }
  // Phase 17: a raid dungeon moves out anyone who is not in a raid (after rules' raid evict_seconds).
  void raid_entry_step(PlayerEntity& p, ZoneSink& sink);
  // Where a raid dungeon sends someone out: the far side of its first zone line into a zone that is not
  // a raid dungeon, else their bind point.
  bool raid_exit(const PlayerEntity& p, Destination& out);
  // `counter` marks a riposte's return swing, which cannot itself be riposted. `weapon_mult` scales
  // the hit (the off hand's share for a dual-wield swing).
  void player_swing(PlayerEntity& p, MobEntity& m, ZoneSink& sink, bool counter, float weapon_mult = 1.0f, const ItemDef* weapon = nullptr);
  void mob_swing(MobEntity& m, PlayerEntity& p, ZoneSink& sink, bool counter);
  // `direct` is false for damage over time (it still breaks mez, but never roots). Damage dealt by
  // `via_pet` credits its owner (`attacker`) for loot and XP, while the threat goes to the pet.
  void damage_mob(MobEntity& m, PlayerEntity& attacker, int damage, double bonus_threat, ZoneSink& sink, bool direct = true,
                  MobEntity* via_pet = nullptr);
  void damage_player(PlayerEntity& p, int damage, EntityId source, const std::string& source_name, ZoneSink& sink);
  void kill_mob(MobEntity& m, PlayerEntity* killer, ZoneSink& sink);
  void kill_player(PlayerEntity& p, EntityId killer, const std::string& killer_name, ZoneSink& sink);
  void award_xp(PlayerEntity& p, std::uint64_t amount, ZoneSink& sink);
  // `save` = false inside a death, whose corpse write saves the character atomically.
  void recompute_level(PlayerEntity& p, ZoneSink& sink, bool announce, bool save = true);
  void regen(PlayerEntity& p);
  void try_skill_up(PlayerEntity& p, std::string_view skill, ZoneSink& sink, EntityId at = 0);  // at: what it was used on (Phase 78: a dummy teaches little)
  void unlock_skills(PlayerEntity& p);
  void send_skills(PlayerEntity& p, ZoneSink& sink);
  void send_inventory(PlayerEntity& p, ZoneSink& sink);
  void send_target_info(PlayerEntity& p, ZoneSink& sink);
  void ability_fail(PlayerEntity& p, const AbilityDef& a, const std::string& message, ZoneSink& sink);
  bool in_combat(const PlayerEntity& p) const;
  void mark_combat(PlayerEntity& p);
  void stand(PlayerEntity& p);
  void combat_event(const Vec3& where, EntityId source, EntityId target, CombatKind kind, std::uint32_t amount,
                    std::string_view ability, ZoneSink& sink, ResistType school = ResistType::None);
  void combat_text(PlayerEntity& p, const std::string& text, ZoneSink& sink);
  void engage(MobEntity& m, PlayerEntity& p, double threat, ZoneSink& sink);
  // Threat a player generates is scaled by its class and threat_pct buffs.
  double scaled_threat(const PlayerEntity& p, double threat) const;
  // Puts `id` (a player or pet) on the mob's hate list.
  void engage_id(MobEntity& m, EntityId id, double threat);
  // The melee damage-shield answer to an attacker that landed a hit on `defender` (player or pet).
  void reflect_damage_shield(MobEntity& attacker, EntityId defender, int shield, ZoneSink& sink);
  struct {
    EntityId who = 0;
    int damage = 0;
  } landing_;  // Phase 84: a blow at a servant that its shield answers before it is taken off their health
  void call_assist(MobEntity& m, EntityId target);
  void drop_from_threat(EntityId player);
  std::uint32_t cooldown_ready(const PlayerEntity& p, std::string_view ability) const;
  void set_cooldown(PlayerEntity& p, std::string_view ability, std::uint32_t ready);
  float reach(const MobEntity& m) const;
  // Phase 21: may this player strike at `target` as they stand or move? Standing, they turn to face it (every
  // client draws that); on the move they face the way they go, so it must lie in front.
  bool facing_ok(const PlayerEntity& p, const Vec3& target) const;
  int mob_ac(const MobEntity& m) const;
  void refresh_stats(PlayerEntity& p);
  void relocate(PlayerEntity& p, const Vec3& pos, float yaw, ZoneSink& sink, const char* reason);
  // Relocates within this zone, or queues a transfer when the destination is elsewhere.
  void move_player_to(PlayerEntity& p, const Destination& to, ZoneSink& sink, const char* reason);
  void check_zone_lines(PlayerEntity& p, ZoneSink& sink);
  // Phase 15: a feared player runs; aims (again, when due or `force`d) away from the fear's caster, along
  // the first open heading near that.
  void aim_flee(PlayerEntity& p, float speed, bool force);
  // Phase 15: a raid boss's kill locks out everyone in `party` who was not already locked out of it;
  // returns those who were not (the ones its treasure goes to).
  std::vector<std::int64_t> lock_out(const MobEntity& m, const std::vector<std::int64_t>& party, ZoneSink& sink);
  void tick_travel(ZoneSink& sink);
  MobEntity* spawn_pet_for(PlayerEntity& p, const PetDef& def, int level);
  // A body position pushed out of walls and onto the ground.
  Vec3 settle(Vec3 pos, float radius) const;

  // --- spells (zone_spells.cpp)
  // Checks shared by abilities and spells; on failure answers the client and returns false.
  bool can_act(PlayerEntity& p, const AbilityDef& a, ZoneSink& sink);
  // Resolves and validates the target; returns the entity the ability will land on (0 = none needed).
  bool resolve_target(PlayerEntity& p, const AbilityDef& a, EntityId requested, EntityId& out, std::string& why, bool landing);
  void pay_and_lock(PlayerEntity& p, const AbilityDef& a, EntityId target, ZoneSink& sink);
  // Phase 16: an ability needing a weapon (archery) can be used: the bow is worn and arrows fit it ("" = yes).
  std::string weapon_problem(const PlayerEntity& p, const AbilityDef& a) const;
  // Phase 16: a shot fired: one arrow from the ammo slot is used up (saying so when it was the last).
  void loose_ammo(PlayerEntity& p, const AbilityDef& a, ZoneSink& sink);
  // Phase 17: one arrow or thrown weapon from `slot` is used up, saying so at ten left and at the last.
  // Returns how many are left (-1 = none were there).
  int spend_shot(PlayerEntity& p, EquipSlot slot, const std::string& name, ZoneSink& sink);
  // Phase 17: why a ranged auto-attack cannot shoot with `w` ("" = it can).
  std::string ranged_problem(const PlayerEntity& p, const RangedWeapon& w) const;
  void resolve_ability(PlayerEntity& p, const AbilityDef& a, EntityId target, ZoneSink& sink);
  void apply_detrimental(PlayerEntity& p, const AbilityDef& a, MobEntity& m, ZoneSink& sink);
  void apply_beneficial(PlayerEntity& caster, const AbilityDef& a, PlayerEntity& t, ZoneSink& sink);
  void heal(PlayerEntity& healer, PlayerEntity& t, int amount, const AbilityDef& a, CombatKind kind, ZoneSink& sink);
  void healer_threat(PlayerEntity& healer, PlayerEntity& t, double amount, bool split, ZoneSink& sink);
  StackAction place_buff(std::vector<ActiveBuff>& host, ActiveBuff&& b);
  void resurrect(PlayerEntity& caster, const AbilityDef& a, EntityId corpse, ZoneSink& sink);
  void teleport(PlayerEntity& p, const std::string& destination, ZoneSink& sink);

  void cast_tick(PlayerEntity& p, ZoneSink& sink);
  void finish_cast(PlayerEntity& p, ZoneSink& sink);
  void interrupt_cast(PlayerEntity& p, CastResult result, const std::string& message, ZoneSink& sink);
  void tick_player_effects(PlayerEntity& p, ZoneSink& sink);
  void dismount(PlayerEntity& p, ZoneSink& sink);
  void tick_mob_effects(MobEntity& m, ZoneSink& sink);
  void on_mob_damaged(MobEntity& m, bool direct, ZoneSink& sink);
  void send_buff_list(const PlayerEntity& to, EntityId of, ZoneSink& sink);
  void flush_buff_lists(ZoneSink& sink);
  void send_spellbook(PlayerEntity& p, ZoneSink& sink);
  void send_gems(PlayerEntity& p, ZoneSink& sink);
  void restore_saved(PlayerEntity& p, const ZonePlayerInit& init);
  const AbilityDef* any_ability(std::string_view id) const;  // spell or ability
  int mob_resist(const MobEntity& m, ResistType type) const;

  // --- pets (zone_pets.cpp)
  void summon_pet(PlayerEntity& p, const AbilityDef& a, const EffectDef& e, ZoneSink& sink);
  bool make_charmed(PlayerEntity& p, MobEntity& m, ZoneSink& sink);
  // Ends a charm: the mob is wild again and, if `hostile` and its charmer is here, attacks them.
  void break_charm(MobEntity& m, bool hostile, ZoneSink& sink);
  // Dismisses a summoned pet (it vanishes) or breaks a charm.
  void release_pet(MobEntity& m, bool hostile, const char* message, ZoneSink& sink);
  void pet_think(MobEntity& m, ZoneSink& sink);
  void pet_flee(MobEntity& m, const PlayerEntity& owner);
  float owner_pace(const PlayerEntity& owner, float at_least) const;
  // Phase 62 (zone_companions.cpp)
  HiredCompanion* find_hired(PlayerEntity& p, std::string_view person);
  void send_offers(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink);
  void restore_companions(PlayerEntity& p, const std::string& saved);
  void companions_hush(PlayerEntity& p);  // no more of what they were saying: the next talk is a full wait away
  void companions_left(PlayerEntity& p, const std::string& person);  // one is gone from the roster, maybe in the middle of a word
  void companions_talk(PlayerEntity& p, float seconds, ZoneSink& sink);  // Phase 64: two of them have a word on the road
  void companion_say(PlayerEntity& p, const HiredCompanion& h, CompanionLine line, ZoneSink& sink, const std::string& hole = "", const std::string& with = "");
  void dress_companion(MobEntity& m, const HiredCompanion& h, int level);
  Vec3 companion_spot(const PlayerEntity& p, std::size_t place) const;
  void call_companion(PlayerEntity& p, HiredCompanion& h, std::size_t place);
  void send_away(HiredCompanion& h, ZoneSink& sink);
  void companion_falls(MobEntity& m, ZoneSink& sink);
  int companion_room(const PlayerEntity& p);
  void tick_companions(PlayerEntity& p, float seconds, ZoneSink& sink);
  void send_companions(PlayerEntity& p, ZoneSink& sink, bool force);
  void add_companions(const PlayerEntity& p, std::vector<EntityId>& out) const;
  int companions_near(const PlayerEntity& p, const Vec3& where) const;  // of theirs, within a kill's experience range
  void companion_party(const PlayerEntity& owner, std::vector<EntityId>& out);
  double pet_threat_mult(const MobEntity& pet) const;
  void warn_companions(const MobEntity& m);
  bool companion_warned(const MobEntity& m, std::uint32_t strike) const;
  void noticed_strikes(MobEntity& m, std::vector<StrikeArea>& out);
  void companion_move(MobEntity& m, const Vec3& to, float speed, float stop, const std::vector<StrikeArea>& strikes);
  bool companion_dodge(MobEntity& m, const std::vector<StrikeArea>& strikes, ZoneSink& sink);
  void companion_stop_cast(MobEntity& m, ZoneSink& sink);
  bool companion_ready(const MobEntity& m, const AbilityDef& a) const;
  void companion_pay(MobEntity& m, const AbilityDef& a);
  void companion_cast(MobEntity& m, const AbilityDef& a, EntityId target, ZoneSink& sink);
  bool companion_casting(MobEntity& m, ZoneSink& sink);
  void companion_land(MobEntity& m, const AbilityDef& a, EntityId target, ZoneSink& sink);
  float health_of(EntityId id) const;
  MobEntity* companion_foe(MobEntity& m, const PlayerEntity& owner, const std::vector<EntityId>& party);
  EntityId companion_patient(const MobEntity& m, const std::vector<EntityId>& party);
  void companion_recover(MobEntity& m, bool resting);
  void companion_think(MobEntity& m, ZoneSink& sink);
  void companion_fight(MobEntity& m, MobEntity& foe, const std::vector<StrikeArea>& strikes, ZoneSink& sink);
  void companion_strike(MobEntity& m, EntityId foe, ZoneSink& sink);
  void companion_shot(MobEntity& m, MobEntity& foe, ZoneSink& sink);
  // Whom a creature's specials aim at: a player, or a companion holding it (an ordinary pet: neither).
  const Vec3* aim_at(EntityId id) const;
  const Vec3* aim_past_pet(const MobEntity& m, EntityId& target, float reach) const;  // Phase 68
  static bool fights_any_of(const MobEntity& m, const std::vector<EntityId>& party);  // Phase 68: somebody of it is on its hate list
  void pet_swing(MobEntity& pet, MobEntity& target, ZoneSink& sink);
  // `extra`: a rampage swing (no on-hit effects of its own).
  void mob_swing_pet(MobEntity& m, MobEntity& pet, ZoneSink& sink, bool extra = false);
  // Phase 12: a guard and a wild monster fighting each other.
  void guard_scan(MobEntity& guard, ZoneSink& sink);
  void mob_swing_mob(MobEntity& m, MobEntity& target, ZoneSink& sink);
  void damage_mob_by_mob(MobEntity& victim, MobEntity& attacker, int damage, ZoneSink& sink);
  // `direct`: a hit (false for a tick, which never breaks a root). `source` 0: no one to remember.
  void damage_pet(MobEntity& pet, int damage, EntityId source, ZoneSink& sink, bool direct = true);
  void kill_pet(MobEntity& pet, ZoneSink& sink);
  // Takes a summoned pet out of the world (no corpse) and out of every hate list.
  void remove_pet_entity(MobEntity& pet, ZoneSink& sink);
  // A wild, living mob a player may attack (pets are never valid enemies).
  MobEntity* hostile_mob(EntityId id);
  void send_pet_status(PlayerEntity& p, ZoneSink& sink, bool force);
  void apply_to_pet(PlayerEntity& caster, const AbilityDef& a, MobEntity& pet, ZoneSink& sink);

  // --- class mechanics (zone_classes.cpp): songs, stealth, summons, tracking, locks
  void start_song(PlayerEntity& p, const AbilityDef& a, int gem, EntityId target, ZoneSink& sink);
  void stop_song(PlayerEntity& p, const std::string& message, ZoneSink& sink);
  void song_tick(PlayerEntity& p, ZoneSink& sink);
  // Ends hide and sneak (and, when `offensive`, invisibility) because the player acted.
  void break_stealth(PlayerEntity& p, bool offensive, ZoneSink& sink);
  void stand_from_feign(PlayerEntity& p, ZoneSink& sink);
  void feign_death(PlayerEntity& p, const AbilityDef& a, const EffectDef& e, ZoneSink& sink);
  void try_hide(PlayerEntity& p, const AbilityDef& a, ZoneSink& sink);
  void toggle_sneak(PlayerEntity& p, ZoneSink& sink);
  void threat_drop(PlayerEntity& p, const AbilityDef& a, const EffectDef& e, MobEntity* target, ZoneSink& sink);
  void track(PlayerEntity& p, const EffectDef& e, ZoneSink& sink);
  void pick_lock(PlayerEntity& p, const AbilityDef& a, EntityId npc, ZoneSink& sink);
  void summon_item(PlayerEntity& p, const EffectDef& e, ZoneSink& sink);
  void expire_items(PlayerEntity& p, ZoneSink& sink);
  // The race or model a player currently looks like ("" = their own).
  const std::string* illusion_of(const PlayerEntity& p) const;
  std::uint8_t player_flags2(const PlayerEntity& p) const;
  std::uint8_t mob_flags2(const MobEntity& m) const;

  // --- quests (zone_quests.cpp)
  bool take_carried(PlayerEntity& p, std::string_view item_id, int count);
  std::vector<const QuestDef*> active_quest_defs(const PlayerEntity& p) const;
  void quest_say(PlayerEntity& p, const NpcEntity& n, const std::string& text, ZoneSink& sink);
  // `chosen`: the quest they came about, which has first call on what several of them want.
  void advance_at_npc(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink, const QuestDef* chosen = nullptr);
  void send_dialog(PlayerEntity& p, const NpcEntity& n, const std::string& text, ZoneSink& sink);
  // Phase 50: a mount at the rail is asked about: what it is, and its keeper's goods if they are near enough to trade.
  void mount_look(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink);
  // Phase 59: `choice` is the item picked where the quest offers one ("" = none to pick).
  void complete_quest(PlayerEntity& p, const NpcEntity& n, const QuestDef& q, std::string_view choice, ZoneSink& sink);
  std::vector<const ItemDef*> quest_choices(const PlayerEntity& p, const QuestDef& q) const;
  std::int64_t today() const { return quest_day(wall_now_, rules_.quests.daily_reset_hour); }
  bool quest_on_offer(const QuestDef& q) const;
  std::string bounties_change_in() const;
  void quest_on_kill(PlayerEntity& p, const MobDef& m, int party, ZoneSink& sink);  // `party`: how many of theirs were at it
  std::string contracts_change_in() const;  // Phase 61
  void refresh_titles(PlayerEntity& p, ZoneSink& sink);
  // Phase 63 (zone_bonds.cpp)
  std::uint64_t companion_asks(const PlayerEntity& p, std::string_view person) const;  // what one costs this player
  void errands_on_kill(PlayerEntity& p, const MobDef& m, const Vec3& where, ZoneSink& sink);
  void dress_bonds(PlayerEntity& p);  // what each companion carries, after a change of who there is or what they have
  void send_ties(PlayerEntity& p, ZoneSink& sink);
  // Phase 63 (zone_deeds.cpp)
  void count_deed(PlayerEntity& p, std::string_view what, int n = 1);
  void deeds_on_kill(PlayerEntity& p, const MobDef& m, ZoneSink& sink);
  // Phase 66 (zone_delves.cpp)
  void delve_tick(ZoneSink& sink);    // once a second
  void delve_bursts(ZoneSink& sink);  // every tick
  EntityId delve_spawn(const MobDef& base, DelveRole role, const Vec3& at);
  void delve_size();                  // counts who is there, and grows with them
  void delve_wake_keeper(ZoneSink& sink);
  void delve_on_death(const MobEntity& m, ZoneSink& sink);
  void delve_reward(PlayerEntity& p, ZoneSink& sink);
  void delve_say(const std::string& text, ZoneSink& sink);
  void send_delve(const PlayerEntity& p, ZoneSink& sink);
  Vec3 delve_entrance() const;
  // Phase 76
  void delve_doors(bool keeper_shut, bool vault_shut);  // hangs them so, for bodies, paths and sight alike
  void delve_goal_tick(ZoneSink& sink);
  EntityId delve_prop(const std::string& mob, const Vec3& at);
  void delve_wave(const Vec3& from, int count, EntityId at_whom, ZoneSink& sink);
  // Phase 65 (zone_events.cpp)
  void event_tick(ZoneSink& sink);  // once a second
  MobEntity* event_spawn(const std::string& mob, EventRole role, const Vec3& at, ZoneSink& sink);
  void event_size(ZoneSink& sink);  // counts who is there, and grows with them
  void event_march(ZoneSink& sink);
  void event_rift(ZoneSink& sink);
  void event_giant(ZoneSink& sink);
  void event_over(bool won, ZoneSink& sink);
  void event_clear_creatures(ZoneSink& sink);
  // Phase 69: a city under attack.
  void event_turn_out(ZoneSink& sink);    // its watch come to their posts,
  void event_stand_down(ZoneSink& sink);  // and go, once it is over
  // Whether `m`, at the gate, leaves `p` alone: nobody the event is not for is set upon for being there.
  bool event_spares(const MobEntity& m, const PlayerEntity& p) const;
  bool event_at_gate(const MobEntity& a, const MobEntity& b) const;  // a guard and one of the attackers, either way round
  bool event_fell_at_gate(EntityId killer) const;
  void event_reward_all(bool won, ZoneSink& sink);
  std::pair<double, int> event_done_by_all() const;
  bool event_arrived(const MobEntity& m) const;
  void event_say(const std::string& text, ZoneSink& sink);  // to everybody in the zone
  void send_event(const PlayerEntity& p, ZoneSink& sink);
  bool event_walk(MobEntity& m);          // keeps a calm one on its way; false: it is not on one
  void event_on_death(const MobEntity& m);
  EventPart* event_part(PlayerEntity& p);  // what it did so far (nullptr: there is nothing to count)
  void event_note_dealt(PlayerEntity& p, const MobEntity& m, int amount);
  void event_note_healed(PlayerEntity& healer, EventHurt& hurt, double amount);
  void event_note_taken(PlayerEntity& p, EventHurt& hurt, EntityId source, int amount);
  std::vector<const DeedDef*> deeds_done(const PlayerEntity& p) const;
  void refresh_deeds(PlayerEntity& p, ZoneSink& sink);
  int mark_of(const PlayerEntity& p) const;  // Phase 69: by the deeds in p.deeds
  void send_deeds(PlayerEntity& p, ZoneSink& sink);
  void quest_on_craft(PlayerEntity& p, const RecipeDef& r, ZoneSink& sink);  // Phase 16
  void quest_progress(PlayerEntity& p, const std::vector<std::string>& moved, ZoneSink& sink);
  // Phase 78: `p` has done `act` (quests.hpp); and the acts that are already so: they are there, wear it, have company.
  // `party`: how many were at it, where that matters (0: it does not). A quest for more of a group does not move with fewer.
  void quest_on_act(PlayerEntity& p, std::string_view act, ZoneSink& sink, std::string_view what = {}, int party = 0);
  void quest_settle_acts(PlayerEntity& p, ZoneSink& sink);
  // Phase 79 (zone_lessons.cpp): the lessons of a class, and the feats they ask for.
  void feat_done(PlayerEntity& p, std::string_view what, ZoneSink& sink);
  void feat_pull(PlayerEntity& p, const MobEntity& m, ZoneSink& sink);  // about to be harmed by them: a fight begun from afar?
  void feat_mended(PlayerEntity& healer, EntityId whom, ZoneSink& sink);  // they healed somebody else who was hurt
  void feat_brink(PlayerEntity& healer, int hp_before, int max_hp, ZoneSink& sink);  // Phase 81: ... who was all but dead
  // Phase 80: they (or their hired companion: `what`) healed somebody of their company, standing at `from`: noted by whatever near there had hurt that one.
  void note_mended(const PlayerEntity& healer, const Vec3& from, EntityId whom, MobEntity::Fought what);
  void company_feats(PlayerEntity& p, const MobEntity& m, ZoneSink& sink);  // Phase 80: a kill in company, and who did what for it
  void refresh_feats(PlayerEntity& p) const;                            // PlayerEntity::feats, whenever a step has changed
  bool feat_counts(const PlayerEntity& p, const MobEntity& m) const;  // worth the trouble: no dummy, pet or townsperson, nor grey
  void feats_on_kill(const MobEntity& m, const std::vector<std::int64_t>& party, ZoneSink& sink);
  void feats_each_second(PlayerEntity& p, ZoneSink& sink);
  static void feat_sank(PlayerEntity& p);  // Phase 84: with every blow too: a healer may be quicker than the look each second
  void feat_songs(PlayerEntity& p, ZoneSink& sink);
  bool lesson_waits(const PlayerEntity& p, const NpcDef& n) const;    // `n` has one for them, or hears how theirs goes
  void tell_of_lessons(PlayerEntity& p, int from_level, ZoneSink& sink);  // ... that their new level has opened
  void send_trainer_window(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink);
  // Who gives (or hears the end of) a quest: for a lesson, the nearest of its teachers.
  const NpcDef* quest_person(const QuestDef& q, bool ending);
  const NpcDef* nearest_npc(const std::vector<const NpcDef*>& of);
  void practice_rest(MobEntity& m);  // a dummy nobody has hit for a while is whole again
  void send_journal(PlayerEntity& p, ZoneSink& sink);
  // Phase 60: takes a quest on (whatever the giver hands over with it included). "" = taken, else why not.
  std::string take_quest(PlayerEntity& p, const QuestDef& q, ZoneSink& sink);
  // Whether the quest's giver would let them take it on today, wherever the giver is (sharing asks only those).
  // Phase 82: the step they are on needs what the giver handed over, and they have it nowhere any more (it went with a
  // body, or was thrown away): that step, else nullptr. The giver has another.
  const QuestStepDef* quest_goods_lost(const PlayerEntity& p, const QuestDef& q) const;
  std::ptrdiff_t count_goods_lost(const PlayerEntity& p) const;
  void quest_goods_again(PlayerEntity& p, const NpcEntity& n, const QuestDef& q, ZoneSink& sink);
  bool could_take(const PlayerEntity& p, const QuestDef& q) const;
  // Phase 60 (zone_guide.cpp): the marks and goals a player's maps and name plates show.
  struct GuidePerson {
    const NpcDef* def = nullptr;
    EntityId id = 0;
    Vec3 pos;
  };
  struct Hunt {  // where a kill or collect step is hunted: in this zone, or (none here) in another
    struct Spot {
      float x = 0.0f;
      float z = 0.0f;
      float radius = 0.0f;
    };
    std::vector<Spot> spots;
    std::string elsewhere;
  };
  struct WayOut {
    std::size_t line = 0;  // index of the zone line to take
    int steps = 0;         // how many zones off
  };
  void refresh_guide_people();
  const Hunt& hunt_for(const QuestDef& q, const QuestStepDef& s);
  const WayOut* way_out(const std::string& zone);
  proto::QuestGuide quest_guide(const PlayerEntity& p);
  const QuestDef* find_next_quest(const PlayerEntity& p);  // Phase 78
  void send_quest_guide(PlayerEntity& p, ZoneSink& sink);

  // --- factions (zone_factions.cpp)
  void faction_hits(PlayerEntity& p, const FactionDef& f, ZoneSink& sink);
  // A service NPC of a faction that thinks too little of the player says so and refuses.
  bool npc_refuses(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink);
  // One of this role, near enough to ask and willing (nullptr: they were told why not).
  const NpcEntity* counsel(EntityId player, EntityId npc, const char* role, const char* nobody, ZoneSink& sink);
  void send_barber(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink);  // Phase 75
  void send_factions(PlayerEntity& p, ZoneSink& sink);

  // --- mob specials (zone_specials.cpp)
  void mob_specials(MobEntity& m, EntityId target, ZoneSink& sink);
  bool on_hit_ready(MobEntity& m, std::size_t special, ZoneSink& sink);
  void mob_on_hit(MobEntity& m, PlayerEntity& p, ZoneSink& sink);
  // Phase 85: `part` of its damage (a shared strike), and its effect laid on up to `stacks` times.
  void mob_cast(MobEntity& m, const AbilityDef& a, PlayerEntity& p, ZoneSink& sink, float part = 1.0f, int stacks = 1);
  // Phase 20 (audit H10): a mob's on-hit procs and rampage after a hit on a pet, and a proc's spell on a pet.
  void mob_on_hit_pet(MobEntity& m, MobEntity& pet, ZoneSink& sink);
  void mob_cast_pet(MobEntity& m, const AbilityDef& a, MobEntity& pet, ZoneSink& sink, float part = 1.0f, int stacks = 1);
  // Phase 85: the one it is bound to (null = none, or it is not in the fight); whether it goes down instead of dying; whether
  // it still lies there (else it has got up).
  MobEntity* bound_to(const MobEntity& m);
  bool bond_holds(MobEntity& m, ZoneSink& sink);
  bool lies_down(MobEntity& m, ZoneSink& sink);
  bool mark_ground(MobEntity& m, const MobSpecial& s, std::vector<StrikeArea>& areas) const;
  void raid_size();  // a raid dungeon's creatures are as hard to bring down as there are people to do it
  // Rampage: one extra swing at another foe on the mob's hate list in reach (a player or a pet), never at
  // `except`. True if it swung.
  bool mob_rampage(MobEntity& m, EntityId except, const std::string& message, ZoneSink& sink);
  // Phase 15: support specials. The ally a friendly mob spell would help most (nullptr = nobody needs it),
  // and casting it on them.
  MobEntity* support_target(const MobEntity& m, const AbilityDef& a, const MobSpecial& s);
  void mob_support(MobEntity& m, const AbilityDef& a, MobEntity& ally, ZoneSink& sink);
  void mob_say(const MobEntity& m, const std::string& text, ZoneSink& sink);
  void reset_specials(MobEntity& m, ZoneSink& sink);
  // Phase 60: strikes. start_strike marks the ground (false: it cannot go off now, nothing begun); the mob stands
  // while it winds up, and land_strike hits whoever is still inside. stop_strike calls it off: `m` died, reset, or
  // was stunned, mesmerized, frightened or charmed (still_winding is false).
  bool start_strike(MobEntity& m, std::size_t special, const Vec3* target, ZoneSink& sink);
  void land_strike(MobEntity& m, ZoneSink& sink);
  void stop_strike(MobEntity& m, ZoneSink& sink);
  bool still_winding(const MobEntity& m) const;
  proto::AreaWarning strike_msg(const MobEntity& m) const;
  // Phase 61: a fight in stages: `lowest` fell; what it does from here on opens, and a new stage is announced.
  void advance_stage(MobEntity& m, ZoneSink& sink);
  proto::FightStage stage_msg(const MobEntity& m) const;
  template <class M>
  void tell_watchers(EntityId who, const M& msg, ZoneSink& sink) {  // everyone who sees `who`
    proto::encode_packet_into(msg, send_buf_);
    for (const auto& [id, p] : players_)
      if (std::binary_search(p.known.begin(), p.known.end(), who)) sink.zone_send(p, M::kChannel, send_buf_);
  }
  // A boss's adds leave with it (it died or reset). Safe inside the mob loop: nothing is erased.
  void dismiss_adds(MobEntity& m, ZoneSink& sink);

  // --- mobs (zone_mobs.cpp)
  EntityId spawn_group_member(std::size_t group);
  // Phase 82: somebody in the zone is on a quest's step that asks for this creature.
  bool sought(const MobDef& m) const;
  void mob_think(MobEntity& m, ZoneSink& sink);
  void mob_move_toward(MobEntity& m, const Vec3& to, float speed, float stop_distance);
  void set_mob_state(MobEntity& m, AiState s);
  // The top of the mob's hate list that it can still fight (a living player or pet), or 0.
  EntityId mob_target(MobEntity& m);
  bool foe_position(EntityId id, Vec3& out) const;
  void process_respawns();

  // --- items (zone_items.cpp)
  struct VendorStockState {
    const ItemDef* item = nullptr;
    int count = -1;  // -1 = unlimited
    int max = -1;
    std::uint32_t restock_ticks = 0;
    std::uint32_t next_restock = 0;
    bool tray = false;  // Phase 46: one of a hawker's goods of the day
    const std::string* shows = nullptr;  // Phase 49: its item visual on the tray
  };
  struct VendorState {
    const NpcDef* def = nullptr;
    std::vector<VendorStockState> stock;
    std::vector<ItemStackState> buyback;  // newest last
    bool tray_changed = false;  // Phase 49: what lies on the tray is not what was last told
  };
  // Phase 51: the line of a hawker's tray a townsperson may take one of: `item`'s, or (nullptr) any (picked at
  // random); only one with more than one left, so a townsperson never sells a line out. nullptr = none.
  VendorStockState* shop_line(const MobEntity& hawker, const ItemDef* item);
  struct LootRollState {
    std::uint32_t id = 0;
    EntityId corpse = 0;
    std::size_t index = 0;  // item on the corpse
    std::vector<RollEntry> entries;
    std::vector<bool> answered;
    std::uint32_t deadline = 0;
  };
  struct TradeSession {
    std::uint32_t id = 0;
    std::array<EntityId, 2> who{};
    std::array<TradeSide, 2> side{};
    bool open = false;  // false = invited, waiting for an answer
    std::uint32_t invite_expires = 0;
    std::uint32_t revision = 1;  // bumped on every offer change; an accept names the revision it saw
  };
  Wearer wearer_of(const PlayerEntity& p) const;
  MoveContext move_context(const PlayerEntity& p) const;
  void mark_inventory(PlayerEntity& p);
  // A worn item changed: stats, the character sheet, and what others see held.
  void gear_changed(PlayerEntity& p, ZoneSink& sink);
  void send_character_sheet(PlayerEntity& p, ZoneSink& sink, bool force);
  void broadcast_equipment(PlayerEntity& p, ZoneSink& sink);
  // What other players see a player wear (EntityEquipment), as one string to spot changes.
  std::string equipment_sig(const PlayerEntity& p) const;
  std::string held_item(const PlayerEntity& p, EquipSlot slot) const;
  const NpcEntity* npc_in_reach(const PlayerEntity& p, EntityId npc, const char* role) const;
  VendorState& vendor_state(const NpcEntity& n);
  void lay_tray(VendorState& v);  // Phase 46: the tray's goods of day_ in place of the old
  // Phase 49: what lies on the tray a hawker carries, a place for each of the day's goods ("" = sold out); none for
  // anyone else. (Its VendorState is made as it spawns.)
  std::vector<std::string> tray_wares(const MobEntity& m) const;
  bool tray_changed(const MobEntity& m) const;  // since it was last told (send_carry)
  void restock_vendors();
  void send_vendor_window(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink);
  bool items_locked(PlayerEntity& p, ZoneSink& sink);  // trading or dead: answers and returns true
  void check_windows(PlayerEntity& p, ZoneSink& sink);  // closes vendor/bank/station/trade out of range
  // Every tradeskill's value (or only `only`), announced when one just rose.
  void send_craft_skills(PlayerEntity& p, ZoneSink& sink, bool announce, std::string_view only = {});
  // Phase 16: reading a recipe book from `slot` (spent, its recipes learned); the combine in progress.
  void read_book(PlayerEntity& p, SlotCode slot, const ItemDef& book, ZoneSink& sink);
  std::string combine_problem(const PlayerEntity& p, const RecipeDef& r) const;  // "" = the pack holds it all
  void work_step(PlayerEntity& p, ZoneSink& sink);
  void stop_work(PlayerEntity& p, const std::string& why, ZoneSink& sink);
  void interrupt_work(PlayerEntity& p, ZoneSink& sink);  // an action taken: the combine stops
  void use_item_effect(PlayerEntity& p, const ItemDef& item, SlotCode slot, EntityId target, ZoneSink& sink);
  // Fires a weapon's proc on a mob it just hit.
  void try_proc(PlayerEntity& p, const ItemDef* weapon, MobEntity& m, ZoneSink& sink);
  const ItemDef* worn(const PlayerEntity& p, EquipSlot slot) const;

  // --- trade (zone_trade.cpp)
  TradeSession* trade_of(const PlayerEntity& p);
  void send_trade_state(TradeSession& t, ZoneSink& sink);
  void close_trade(TradeSession& t, bool completed, const std::string& message, ZoneSink& sink);
  void complete_trade(TradeSession& t, ZoneSink& sink);
  void tick_trades(ZoneSink& sink);

  // --- loot (zone_loot.cpp)
  CorpseEntity& make_mob_corpse(const MobEntity& m, std::int64_t loot_char, bool with_loot = true);
  // Who earned a kill (Phase 7): damage counts per group (or solo player); the group that did the most
  // and still has someone alive here wins, and its top living damager here leads the loot.
  PlayerEntity* kill_credit(const MobEntity& m, PlayerEntity* killer);
  // The players sharing a kill's loot, quest and faction credit: the winner and their group members alive
  // here within social.group.xp_range of the kill, the winner first, at most rules.economy.loot_party_max.
  std::vector<std::int64_t> loot_party(const MobEntity& m, std::int64_t top);
  // Shares the kill's experience among the winner's group (group_xp_shares).
  void award_kill_xp(const MobEntity& m, PlayerEntity& winner, ZoneSink& sink);
  void start_rolls(CorpseEntity& c, ZoneSink& sink);
  void finish_roll(std::uint32_t roll_id, ZoneSink& sink);
  void tick_rolls(ZoneSink& sink);
  bool may_take(const PlayerEntity& p, const CorpseEntity& c, const CorpseItem& it) const;
  // Owner looting their own corpse: put an item back where it was worn (or the pack).
  bool restore_item(PlayerEntity& p, CorpseItem& it);
  void send_loot_window(PlayerEntity& p, const CorpseEntity& c, ZoneSink& sink);
  void close_loot(PlayerEntity& p, ZoneSink& sink, const std::string& message);
  // Phase 14: a raid kill's master looter who is no longer in this zone hands the job (and the items
  // they still hold) to the raid's leader if they were at the kill, else to the first raider still here.
  void refresh_master(CorpseEntity& c);
  void remove_corpse(EntityId id, ZoneSink& sink);
  void expire_corpses(ZoneSink& sink);
  bool give_item(PlayerEntity& p, ItemStackState& stack);
  std::string item_name(const std::string& id) const;

  // Sends to every player within the combat event radius of `where`. Reuses scratch_near_.
  template <class M>
  void broadcast(const Vec3& where, const M& msg, ZoneSink& sink) {
    scratch_near_.clear();
    grid_.query(where.x, where.z, rules_.combat.event_radius, scratch_near_);
    proto::encode_packet_into(msg, send_buf_);
    for (EntityId id : scratch_near_)
      if (const PlayerEntity* p = find(id)) sink.zone_send(*p, M::kChannel, send_buf_);
  }
  template <class M>
  void send(ZoneSink& sink, const PlayerEntity& to, const M& msg) {
    proto::encode_packet_into(msg, send_buf_);
    sink.zone_send(to, M::kChannel, send_buf_);
  }

  EntityId new_id();

  ZoneDef def_;
  const Content& content_;
  const Rules& rules_;
  float dt_;
  Rng rng_;
  std::uint32_t tick_ = 0;
  EntityId next_id_ = 1;
  std::uint32_t next_rez_offer_ = 1;
  std::uint32_t next_strike_ = 1;  // Phase 60
  // Phase 60: what every player's quest guide is worked out from (zone_guide.cpp).
  std::vector<GuidePerson> guide_people_;
  struct GuideFallen {  // Phase 78: a player's body with something on it
    std::int64_t owner = 0;
    EntityId id = 0;
    Vec3 pos;
  };
  std::vector<GuideFallen> guide_fallen_;
  std::uint32_t guide_people_tick_ = 0;
  std::int64_t guide_day_ = -1;  // none yet
  std::unordered_map<const NpcDef*, std::vector<const QuestDef*>> guide_offers_;
  std::unordered_map<const QuestStepDef*, Hunt> guide_hunts_;
  std::unordered_map<std::string, WayOut> guide_ways_;
  bool guide_ways_known_ = false;
  std::unordered_map<EntityId, PlayerEntity> players_;
  std::map<EntityId, MobEntity> mobs_;  // ordered: deterministic AI iteration under test
  std::map<EntityId, CorpseEntity> corpses_;
  std::map<EntityId, NpcEntity> npcs_;
  std::map<std::string, VendorState, std::less<>> vendors_;  // by NPC id (a hawker is a new entity each morning)
  std::map<std::uint32_t, TradeSession> trades_;
  std::uint32_t next_trade_ = 1;
  std::map<std::uint32_t, LootRollState> rolls_;
  std::uint32_t next_roll_ = 1;
  std::vector<SpawnGroup> groups_;
  SpatialHash grid_;
  CollisionMap collision_;
  NavGrid nav_;
  std::vector<ZoneTransfer> transfers_;
  struct Departure {
    EntityId player = 0;
    EntityId npc = 0;
    std::string dest;
    int fee = 0;
    std::uint32_t at_tick = 0;
  };
  std::vector<Departure> departures_;  // ferries waiting to sail
  int path_budget_ = 0;                // path searches left this tick

  // Scratch buffers reused every tick to keep the loop allocation-light.
  std::vector<SpatialHash::Hit> scratch_candidates_;
  std::vector<EntityId> scratch_known_;
  std::vector<KnownRef> scratch_known_ref_;
  std::vector<EntityId> scratch_diff_;
  std::vector<EntityId> scratch_near_;
  std::vector<EntityId> scratch_scan_;  // Phase 19: nearby-mob lookups (healer threat, a pet's next foe)
  std::vector<EntityId> scratch_dead_;
  std::vector<StrikeArea> scratch_strikes_;  // Phase 62: a companion's thoughts
  std::vector<EntityId> scratch_party_;
  // A snapshot entry due for one watcher: when it last went out, the entry, and where to stamp the send.
  struct DueEntity {
    std::uint32_t last;
    const proto::EntityState* state;
    KnownRef* ref;
    bool operator<(const DueEntity& o) const { return last < o.last; }
  };
  std::vector<DueEntity> scratch_due_;
  const proto::EntityState& snapshot_state(PlayerEntity& o);
  const proto::EntityState& snapshot_state(MobEntity& m);
  proto::Snapshot scratch_snapshot_;
  std::vector<std::uint8_t> send_buf_;
  const GroupRegistry* player_groups_ = nullptr;  // Phase 7 (owned by the game server)
  const RaidRegistry* player_raids_ = nullptr;    // Phase 14 (owned by the game server)
  RaidEvictTable* shared_evict_due_ = nullptr;  // Phase 17 (owned by the game server)
  RaidEvictTable own_evict_due_;                // used when there is no shared table (bare test zones)
  bool raid_entry_checks_ = true;
  RaidEvictTable& evict_due() { return shared_evict_due_ ? *shared_evict_due_ : own_evict_due_; }
  std::int64_t wall_now_ = 0;                     // Phase 15: unix seconds (set_wall_clock)
  std::unique_ptr<ZoneEvent> event_;              // Phase 65
  std::unique_ptr<DelveFloor> delve_;             // Phase 66
};

// "1 platinum, 2 gold, 3 silver, 4 copper" (10 of each makes one of the next).
std::string format_coin(std::uint64_t copper);

}  // namespace ef::game
