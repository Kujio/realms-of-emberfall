// Phase 65: world events. Now and then a zone comes under attack, and everybody there may lend a hand, grouped or not:
//   march   raiders come down a road in waves; each that reaches the end of it takes from what the place can bear
//   rift    a rift held open by its shards, which keep letting creatures through until all of them are broken
//   giant   something huge walks a road, to be slain before it is through with its way
//   siege   (Phase 69) a march on a city's own gate, where more of its watch turn out to hold it beside the players
// One that is lost may lead to another (if_lost).
// This file is the content (content/events.json) and the pure, unit-tested rules: how big an event is for the players
// who came, what each of them did, what that is worth, and which event comes next. How one goes on in its zone is in
// zone_events.cpp, and who hears of it in game_server_events.cpp.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace ef::game {

class Rng;
struct Content;
struct ConRules;

// Wire values (EventState.kind, WorldEvents.kind).
enum class EventKind : std::uint8_t { March = 0, Rift = 1, Giant = 2, Siege = 3 };
bool parse_event_kind(std::string_view name, EventKind& out);
const char* event_kind_text(EventKind k);  // "raid", "rift", "wandering giant", "city attack"
// Whether raiders come in waves, some of whom getting through loses it.
constexpr bool event_has_waves(EventKind k) { return k == EventKind::March || k == EventKind::Siege; }

// Wire values. Muster: announced, and the first of it yet to come. Won and Lost: over, shown a little longer.
enum class EventPhase : std::uint8_t { None = 0, Muster = 1, Running = 2, Won = 3, Lost = 4 };

struct EventPoint {
  float x = 0.0f;
  float z = 0.0f;
};

// Who comes together: a wave of raiders, or what one shard lets through at a time.
struct EventPack {
  std::vector<std::string> mobs;  // one of each in turn, so many as `count` says
  int count = 0;
};

struct EventDef {
  std::string id;
  EventKind kind = EventKind::March;
  std::string name;
  std::string zone;
  std::string place;            // where in the zone, in words ("on the road to the ford")
  int min_level = 1;            // whom it suits (heralds call them; anybody it is not grey to is rewarded)
  int max_level = 1;
  float seconds = 600.0f;       // it is lost when so long has gone by since it began
  std::string call;             // what the heralds cry and the announcement says
  std::string goal;             // what to do about it, in the tracker ("Stop the raiders")
  std::string won;              // how it ends
  std::string lost;
  std::vector<EventPoint> way;  // march, giant: along it, first to last; rift: where its shards stand
  EventPoint muster;            // where those who come from a city arrive
  float muster_yaw = 0.0f;
  // march
  std::vector<EventPack> waves;
  float wave_seconds = 45.0f;   // from one wave to the next (sooner, once the last is dealt with)
  int bears = 0;                // so many raiders getting through lose the place
  // rift
  std::string shard;            // the mob that is one of its shards
  EventPack through;            // a shard lets through one of `mobs` at a time, while fewer than `count` of its own live
  float through_seconds = 12.0f;
  // march: comes with the last wave (""=nobody); rift: comes through when the last shard breaks (""=nobody); giant: itself
  std::string leader;
  // siege: who of the city's guards turn out for it, and where they stand
  std::string watch;
  std::vector<EventPoint> posts;
  // Phase 69: the event that comes of losing this one (""=none), and whether it comes no other way
  std::string if_lost;
  bool only_after = false;
};

struct EventRules {
  float first_seconds = 600.0f;    // from the server's start to the first
  float gap_min = 1500.0f;         // from the end of one to the call of the next
  float gap_max = 2400.0f;
  float muster_seconds = 180.0f;   // from the call to its beginning
  float linger_seconds = 25.0f;    // how long its end stays up
  float radius = 90.0f;            // near enough to one of its creatures (or its way's end) to be there
  float health_per_extra = 0.75f;  // a leader's and a shard's health, for each player's worth there after the first
  float pack_per_extra = 0.5f;     // the size of a wave or of what comes through, likewise
  int most_counted = 12;           // no more players' worth (event_company) than this makes it bigger
  float taken_share = 0.35f;       // damage taken from its creatures counts so much of what damage done does
  float heal_share = 0.8f;         // healing of those its creatures hurt, likewise
  float good_share = 0.25f;        // of an even share of the work
  float great_share = 0.75f;
  // By tier: helped, helped well, among the foremost. xp: of the level the player is in (or the event is for, if lower)
  float xp[3] = {0.05f, 0.09f, 0.13f};
  float coin[3] = {0.5f, 0.75f, 1.0f};  // of event_coin
  int tokens[3] = {1, 2, 3};
  float lost_share = 0.3f;         // of the xp and coin when it was lost (and no tokens)
  // Phase 69
  float follow_seconds = 60.0f;    // from the end of one that was lost to the call of what comes of it
  float watch_blow = 0.02f;        // a city guard's blow at a raider takes so much of the raider's health,
  float watch_blow_leader = 0.004f;  // ... at whoever leads them,
  float raider_blow = 0.02f;       // and a raider's blow at a guard so much of the guard's
  float watch_hits = 0.8f;         // so many of these blows land
  float arrive_grace = 10.0f;      // seconds in which someone who has just come through the gate is not set upon
};

// What winning pays in, by the event's levels: a token (an item) from `level` up.
struct EventToken {
  int level = 1;
  std::string item;
};

struct EventContent {
  EventRules rules;
  std::vector<EventToken> tokens;  // by rising level
  std::vector<EventDef> events;
  const EventDef* find(std::string_view id) const;
  const EventToken* token_for(const EventDef& e) const;  // (nullptr: none that low)
};

// ---------------------------------------------------------------- how big it is

// How many players' worth is there: two hired companions weigh as much as one player, about what they add to a fight.
int event_company(int players, int companions);
// How many times a leader's or shard's health, with so many players' worth there.
float event_health_mult(const EventRules& r, int players);
// How many come in a wave (or live at a time of one shard's).
int event_pack_size(const EventRules& r, int base, int players);

// Phase 69: what a blow between a city's guard and one of those at its gate takes. The guards are far above any of them, so that
// nobody troubles a city: here they are only a help, and may fall, whatever the levels of those who came.
int siege_blow(const EventRules& r, int full_health, bool by_guard, bool at_leader);

// ---------------------------------------------------------------- who did what

// What one did, in hit points: dealt to its creatures, healed on those they hurt, and (in part) taken from them.
struct EventPart {
  std::string name;
  double dealt = 0.0;
  double healed = 0.0;
  double taken = 0.0;
};
double event_score(const EventRules& r, const EventPart& p);

// 0 nothing, 1 helped, 2 helped well, 3 among the foremost: by how `score` stands to an even share of `total` among
// the `players` who did anything.
int event_tier(const EventRules& r, double score, double total, int players);
const char* event_tier_text(int tier);  // "You helped." ...

struct EventReward {
  double xp_levels = 0.0;
  int coin = 0;
  int tokens = 0;
};
EventReward event_reward(const EventRules& r, int tier, int level, bool won);

// Whether an event with creatures up to `max_level` is anything to one of `level` (grey pays nothing, as with kills).
bool event_counts_for(int max_level, int level, const ConRules& con);
// Phase 68: ... and it is worth nothing either to someone further short of its lowest level than this: they could not
// have stood against anything in it.
inline constexpr int kEventLevelsShort = 3;
bool event_open_to(const EventDef& e, int level, const ConRules& con);

// ---------------------------------------------------------------- what comes next

// What there is to lose besides, for the tracker: "If it is lost, they march on Emberhold."
std::string event_stakes(const EventDef& next, const Content& c);

// Picks which event is next and when; the game server owns one. Times are in seconds of the server's own clock.
class EventDirector {
 public:
  explicit EventDirector(EventRules rules = {}) : rules_(rules), next_at_(static_cast<double>(rules.first_seconds)) {}

  double next_at() const { return next_at_; }
  // One is over (or could not be): the next is a while off. `next`: what comes of it, soon, if it still suits somebody then.
  void over(const EventDef& e, double now, Rng& rng, const EventDef* next = nullptr);
  void put_off(double until) { next_at_ = until; }
  // The next event for players of these `levels`, or nullptr when it is not yet time, or suits nobody. More likely the more
  // of them it suits, and not one of the last few unless there is no other. What comes of the last goes before all that.
  const EventDef* pick(const std::vector<EventDef>& events, const std::vector<int>& levels, double now, Rng& rng, const ConRules& con);

 private:
  static constexpr std::size_t kRemembered = 4;
  EventRules rules_;
  double next_at_ = 0.0;
  std::vector<std::string> last_;  // newest last
  const EventDef* follows_ = nullptr;  // (the content's)
};

}  // namespace ef::game
