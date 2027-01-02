// Homes and furniture (Phase 86), pure and unit-tested: which homes there are and what they cost, how large each piece of furniture is,
// and where in a room it may stand. content/homes.json (tools/gen_homes.py). A home is its owner's; a guild's hall is furnished by the
// same rules. Who comes and goes, and whose pack a piece comes out of, is the game server's (game_server_homes.cpp).
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "game/guild_bank.hpp"
#include "game/world_geom.hpp"

namespace ef::game {

struct Content;
struct ZoneDef;
struct HallDef;

inline constexpr int kPieceTurns = 24;                // a piece is turned by fifteen degrees at a time
inline constexpr int kMostPieces = 250;          // what RoomState carries
inline constexpr int kMostStored = 64;           // ... and HomeStore
inline constexpr std::string_view kTrophyPiece = "trophy:";  // a trophy on its plinth, in the home of who won it: no item

enum class PiecePlace : std::uint8_t { Stand, Rug, Top, Wall };

struct FurnitureDef {
  std::string item;
  PiecePlace place = PiecePlace::Stand;
  float radius = 0.0f;  // round, or else a box of these halves (hz: its depth, front to back)
  float hx = 0.0f;
  float hz = 0.0f;
  float top = 0.0f;   // how high what is put on it stands; 0 = nothing may be
  bool tuck = false;  // a chair: goes under a table
  int holds = 0;      // a chest: how many things
  float foot = 0.0f;  // on a wall: from here, this high
  float tall = 0.0f;
};

// Where a room's wall takes what hangs on it: a line, and which way it looks.
struct HangingDef {
  float x0 = 0.0f;
  float z0 = 0.0f;
  float x1 = 0.0f;
  float z1 = 0.0f;
  float yaw = 0.0f;
};

struct HomeDef {
  std::string id;
  std::string name;
  std::string text;
  std::uint64_t cost = 0;  // copper
  int pieces = 0;          // the most furniture in it
  int store = 0;           // the most its chests hold, all together
  std::shared_ptr<const ZoneDef> room;
  std::vector<HangingDef> hangings;
};

struct HallRoomDef {  // what a guild's hall takes
  std::string hall;
  int pieces = 0;
  std::vector<HangingDef> hangings;
};

struct HomeRules {
  int visitors = 24;
  float empty_seconds = 60.0f;
  int most_guests_listed = 24;
  int crate = 60;  // the most that may be put away
};

struct HomeContent {
  HomeRules rules;
  std::vector<HomeDef> homes;  // from the smallest
  std::vector<HallRoomDef> halls;
  std::map<std::string, FurnitureDef, std::less<>> furniture;  // by item
  // `tier`: 0 = none, 1 = the first of `homes`.
  const HomeDef* home(int tier) const { return tier >= 1 && tier <= static_cast<int>(homes.size()) ? &homes[static_cast<std::size_t>(tier) - 1] : nullptr; }
  int tier_of(std::string_view id) const;  // 0: no such home
  const HallRoomDef* hall(std::string_view id) const;
  // A piece of furniture, or a trophy on its plinth. nullptr: no such thing.
  const FurnitureDef* piece(std::string_view item) const;
};

// A piece in a room. Whole centimetres and turns, so that nothing shifts by being stored or sent.
struct Furnishing {
  std::uint32_t uid = 0;  // within its room
  std::string item;
  int x = 0;
  int z = 0;
  int turn = 0;  // 0 = its front looks north (-z), and on against the clock, as a yaw
  bool operator==(const Furnishing&) const = default;
};

// What is in a room: what stands there, in the order it was put there, and what is put away.
struct FurnishedRoom {
  std::vector<Furnishing> pieces;
  std::map<std::string, int, std::less<>> crate;
  std::uint32_t next = 1;
  const Furnishing* find(std::uint32_t uid) const;
  int crated() const;
  bool empty() const { return pieces.empty() && crate.empty(); }
  void stow(std::string_view item, int count);  // into the crate, however full
  bool unstow(std::string_view item, int count);
  void pack_up();  // everything into the crate (trophies stay with who won them)
  std::string to_json() const;
  // Never throws: what is malformed, or no furniture of this content, is left out.
  static FurnishedRoom from_json(std::string_view text, const HomeContent& c);
};

// A room as furniture finds it: made once for a room that is open.
class RoomPlan {
 public:
  RoomPlan() = default;
  // `keep`: who and what stands there already (a hall's people and plinths). Nothing is put on them, and they stay in reach.
  RoomPlan(const ZoneDef& room, std::vector<HangingDef> hangings, int most, std::vector<Obstacle> keep);

  // Puts a piece there, or moves one that is there; what stands on it comes along. Something for a wall goes onto the nearest.
  // False, with nothing changed: not there (`why` says it).
  bool place(FurnishedRoom& r, const HomeContent& c, std::string_view item, int x, int z, int turn, const std::vector<Vec3>& people, std::string& why) const;
  bool move(FurnishedRoom& r, const HomeContent& c, std::uint32_t uid, int x, int z, int turn, const std::vector<Vec3>& people, std::string& why) const;
  // Takes it out of the room, with what stands on it. The pieces taken; none: there is no such piece.
  static std::vector<Furnishing> take(FurnishedRoom& r, const HomeContent& c, std::uint32_t uid);

  // How high a piece's foot is, in metres.
  float height(const FurnishedRoom& r, const HomeContent& c, const Furnishing& f) const;
  // What blocks the way.
  static void blockers(const FurnishedRoom& r, const HomeContent& c, std::vector<Obstacle>& circles, std::vector<WallBox>& boxes);
  // The way out, those who are kept and `people` can all be reached from the door.
  bool open(const FurnishedRoom& r, const HomeContent& c, const std::vector<Vec3>& people) const;
  int most() const { return most_; }

 private:
  bool put(FurnishedRoom& r, const HomeContent& c, Furnishing f, const std::vector<Vec3>& people, std::string& why) const;
  bool hang(const FurnitureDef& d, Furnishing& f) const;

  Terrain terrain_;
  CollisionMap solid_;
  std::vector<HangingDef> hangings_;
  std::vector<Obstacle> keep_;
  int most_ = 0;
  float min_x_ = 0.0f;
  float min_z_ = 0.0f;
  float max_x_ = 0.0f;
  float max_z_ = 0.0f;
  Vec3 in_;
  Vec3 out_;
  int w_ = 0;
  int h_ = 0;
  std::vector<std::uint8_t> walls_;  // the grid the way is looked for on: 1 = a wall, or too near to one
};

enum class HomeDoor : std::uint8_t { Nobody = 0, Friends = 1, Guild = 2, Anyone = 3 };

struct Home {
  std::int64_t char_id = 0;
  std::string owner;
  int tier = 0;  // 0 = none yet
  HomeDoor door = HomeDoor::Nobody;
  std::vector<std::string> friends;  // the owner's, as they were when they were last here to say
  FurnishedRoom room;
  std::map<int, GuildBankStack> store;
};
// How much the chests that stand in it hold.
int home_holds(const Home& h, const HomeContent& c);
std::string home_store_to_json(const std::map<int, GuildBankStack>& store);
std::map<int, GuildBankStack> home_store_from_json(std::string_view text);
std::string home_friends_to_json(const std::vector<std::string>& friends);
std::vector<std::string> home_friends_from_json(std::string_view text);

// An owner's own copy of a home (as hall_zone).
std::unique_ptr<ZoneDef> home_zone(const HomeDef& h, std::string id, std::string name);
RoomPlan home_plan(const HomeDef& h);
// nullptr when nothing is said of furniture in that hall.
std::unique_ptr<RoomPlan> hall_plan(const HomeContent& c, const HallDef& h);

}  // namespace ef::game
