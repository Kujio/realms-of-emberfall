// Phase 66: delves. A delve is a dungeon made for one party, floor by floor: a kind of place laid out anew from a seed, with
// creatures of the party's level, a keeper that wakes once most of them are slain, and a twist or more. Every floor seen to
// its end opens the next, a little worse and a little better paid; the deepest each character got to in a week goes on a list.
// This file is the content (content/delves.json) and the pure, unit-tested rules: which ways down there are, how hard a floor
// is for who came, what it pays, and the week's list. How a floor goes on is in zone_delves.cpp; who may open, join and leave
// one in game_server_delves.cpp.
//
// Phase 76: a floor may ask for something else than its people put down (DelveGoal) before the door to its keeper opens. Every
// few floors an elder keeper waits instead, a fight in more stages, with a hoard shut away behind it. And whoever goes down
// alone has a week's list of their own.
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "game/dungeon_gen.hpp"

namespace ef::game {

class Rng;
struct ClassDef;
struct Content;
struct ItemDef;
struct MobDef;
struct ZoneDef;

// Phase 76: what opens the way to a floor's keeper. Wire values (DelveState.goal).
//   Hunt     enough of its people slain
//   Wards    the wards that hold the door shut broken, wherever they stand; whoever is near comes running
//   Captive  somebody held here set free, once those who hold them are slain
//   Hold     a lamp lit in one of its rooms, and kept from those who come to put it out
enum class DelveGoalKind : std::uint8_t { Hunt = 0, Wards = 1, Captive = 2, Hold = 3 };
struct DelveGoal {
  DelveGoalKind kind = DelveGoalKind::Hunt;
  std::string id;
  std::string name;
  std::string text;
};

// What is odd about a floor. The numbers multiply, but for `crowd`, which adds to every pack.
struct DelveTwist {
  std::string id;
  std::string name;
  std::string text;
  float health = 1.0f;
  float damage = 1.0f;
  float speed = 1.0f;   // of foot
  float pace = 1.0f;    // of their blows
  float sight = 1.0f;   // from how far they come at one, and call each other
  float rest = 1.0f;    // how well players recover
  float coin = 1.0f;
  float pay = 1.0f;     // what the trouble is worth, on experience and coin
  int crowd = 0;
  float clock = 0.0f;   // seconds to do it in, for each room (0 = no hurry)
  bool dark = false;
  bool burst = false;   // the fallen burst
  bool roam = false;    // they walk about
};

// A kind of place, and who is found in it.
struct DelvePlace {
  std::string id;
  std::string name;
  std::string text;
  std::string biome;
  int columns = 0;  // see DungeonParams
  int alcoves = 0;
  bool dais = false;
  std::vector<std::string> folk;     // mob ids; a floor picks some near its level
  std::vector<std::string> keepers;  // the same one, made for several levels
  std::vector<std::string> elders;   // Phase 76: and its elder
};

// Phase 76: what lies in the hoard of a floor of `level` or more, up to the next one's: gear for those who cast and those who fight.
struct DelveHoard {
  int level = 1;
  std::vector<std::string> mystic;
  std::vector<std::string> martial;
};

// What a floor of `level` or more pays in, up to the next one's.
struct DelveTally {
  int level = 1;
  std::string item;
};

struct DelveRules {
  int min_level = 5;           // the least a floor's creatures are, whoever comes
  int depths_per_level = 4;    // so many floors down, they are a level above the party...
  int most_levels = 3;         // ...and so many at most
  float health_per_depth = 0.1f;
  float damage_per_depth = 0.06f;
  float health_per_extra = 0.15f;  // for each player past the first (two companions count as one)
  float keeper_per_extra = 0.75f;
  float damage_per_extra = 0.06f;
  int rooms = 7;               // the first and the keeper's among them
  int depths_per_room = 3;
  int most_rooms = 12;
  int pack = 2;                // in each room between
  float need_share = 0.6f;     // so many of them slain wake the keeper
  int falls = 3;               // deaths a floor forgives, and one more for each player
  float linger_seconds = 45.0f;  // how long a lost floor stands
  std::vector<int> twists_at;  // from which depths there is one twist, two, three
  float xp = 8.0f;             // what so many of its creatures are worth, for a floor seen to its end
  float xp_per_depth = 0.8f;
  float xp_most = 24.0f;       // (before what its twists are worth)
  float coin = 0.8f;           // of delve_coin
  float coin_per_depth = 0.08f;
  int tallies = 2;
  int depths_per_tally = 3;
  int most_tallies = 6;
  int most_open = 24;          // delves at a time, on the whole server
  float empty_seconds = 300.0f;  // one nobody is in is gone after so long
  int list_size = 10;
  // Phase 76
  int goals_from = 2;          // from which depth a floor may ask for something else than its people slain ...
  float goal_share = 0.6f;     // ... and how many do
  int wards = 3;               // so many wards stand about
  int hold_waves = 3;          // so many come for the lamp ...
  float hold_seconds = 40.0f;  // ... the next no later than this after the last
  int elder_every = 5;         // each so many floors an elder keeper and its hoard (0 = never)
  float elder_xp = 1.5f;       // such a floor is worth so much more
  int elder_tallies = 2;       // and so many tallies more
  int hoard_tallies = 8;       // what one may take out of a hoard instead of gear
};

inline constexpr int kDelveDeepest = 99;  // (what the window can show; nobody gets there)
inline constexpr int kDelvePlayers = 6;
inline constexpr int kDelveWays = 3;
inline constexpr int kDelveMostMarks = 8;  // places a goal is about (DelveState.marks)

struct DelveContent {
  DelveRules rules;
  std::vector<DelveTally> tallies;  // by rising level
  std::vector<DelveTwist> twists;
  std::vector<DelvePlace> places;
  // Phase 76. Goals: the first is the hunt. Then the mobs that are no foes: wards (made for several levels), those held captive,
  // the lamp and the hoard's chest.
  std::vector<DelveGoal> goals;
  std::vector<std::string> wards;
  std::vector<std::string> captives;
  std::string lamp;
  std::string chest;
  std::vector<DelveHoard> hoards;  // by rising level
  bool stands_about(std::string_view mob) const;  // a captive, the lamp or the chest: nobody of a town
  const DelveGoal* goal(std::string_view id) const;
  const DelveHoard* hoard_for(int level) const;
  const DelvePlace* place(std::string_view id) const;
  const DelveTwist* twist(std::string_view id) const;
  const DelveTally* tally_for(int level) const;
};

// One way down: where it leads, with which twists, and the seed all the rest of it comes from.
struct DelveWay {
  const DelvePlace* place = nullptr;
  std::vector<const DelveTwist*> twists;
  std::uint32_t seed = 1;
  const DelveGoal* goal = nullptr;  // Phase 76 (nullptr: the hunt)
  bool elder = false;
};

bool delve_elder(const DelveRules& r, int depth);  // Phase 76: whether an elder keeper waits on that floor
int delve_twist_count(const DelveRules& r, int depth);

// The ways down to floor `depth`, all to different places, none to `not_place` (where one just was). The same seed gives the same.
std::vector<DelveWay> delve_ways(const DelveContent& c, int depth, std::uint64_t seed, std::string_view not_place = {}, int count = kDelveWays);

DelveTwist delve_combine(const std::vector<const DelveTwist*>& twists);  // all of them as one

// How a floor is made.
int delve_level(const DelveRules& r, int party_level, int depth, int max_level);  // of its creatures
int delve_rooms(const DelveRules& r, int depth);
int delve_pack(const DelveRules& r, int company, int crowd);  // company: event_company()
int delve_need(const DelveRules& r, int creatures);           // so many slain wake the keeper
int delve_falls(const DelveRules& r, int players);
int delve_seconds(const DelveTwist& t, int rooms);  // 0 = no hurry
DungeonParams delve_layout(const DelvePlace& p, int rooms, std::uint32_t seed);

// The floor as a zone, laid out and ready (null if its numbers make none, which the content check rules out). Phase 76: with a
// `vault`, the seed is moved on until a layout has room for one (its ZoneDef says which it became).
inline constexpr const char* kDelveExit = "delve_exit";  // the zone line back up
std::unique_ptr<ZoneDef> delve_zone(const DelvePlace& p, std::string id, std::string name, int rooms, std::uint32_t seed, int level, bool vault = false);

// How much stronger than its kind a creature is, or the keeper: first health, then damage.
struct DelveMight {
  float health = 1.0f;
  float damage = 1.0f;
};
DelveMight delve_might(const DelveRules& r, int depth, int company, bool keeper);

// `count` kinds of creature for a floor, from those of the place nearest its level.
std::vector<const MobDef*> delve_folk(const Content& c, const DelvePlace& p, int level, Rng& rng, int count = 3);
const MobDef* delve_keeper(const Content& c, const DelvePlace& p, int level, bool elder = false);
const MobDef* delve_nearest(const Content& c, const std::vector<std::string>& mobs, int level);  // Phase 76: the one made for the level nearest

// A creature made over for a floor: of its level and might, never running, never far from where it stands.
MobDef delve_mob(const MobDef& base, int level, const DelveTwist& t, const DelveMight& might, bool keeper);

// What a floor seen to its end pays each who is there.
struct DelvePay {
  double kills = 0.0;  // experience, as so many creatures of its level put down alone
  std::uint32_t coin = 0;
  int tallies = 0;
};
std::uint32_t delve_coin(int level);
DelvePay delve_pay(const DelveRules& r, int level, int depth, const DelveTwist& t, bool champion, bool elder = false);

// Phase 76: what a hoard offers somebody: two pieces of gear for them (of those they do not have: `has`), and tallies.
struct DelveOffer {
  std::string item;
  int count = 1;
};
bool delve_mystic(const ClassDef& c);  // gear for those who cast, rather than for those who fight
std::vector<DelveOffer> delve_hoard(const Content& c, int level, const ClassDef& cls, const std::function<bool(const ItemDef&)>& has, Rng& rng);

// ---------------------------------------------------------------- the week's list

struct DelveMark {
  std::int64_t week = 0;
  std::int64_t char_id = 0;
  std::string name;
  int depth = 0;
  int seconds = 0;     // what that floor took
  int party = 1;       // players, as it ended
  std::int64_t cleared_at = 0;
};

// The best of each character, this week and the one before.
class DelveList {
 public:
  void load(std::vector<DelveMark> marks) { marks_ = std::move(marks); }
  // Whether `m` is better than what the character has for that week; it takes its place if so.
  bool record(const DelveMark& m);
  void forget(std::int64_t char_id);
  void drop_before(std::int64_t week);
  std::vector<DelveMark> top(std::int64_t week, int count) const;  // deepest first, then quickest, then earliest
  const DelveMark* find(std::int64_t week, std::int64_t char_id) const;
  int place(std::int64_t week, std::int64_t char_id) const;  // from 1; 0 = not on it
  std::size_t size() const { return marks_.size(); }

 private:
  std::vector<DelveMark> marks_;
};

}  // namespace ef::game
