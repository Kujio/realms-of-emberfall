// Seeded procedural dungeons: rooms in a grid of sectors, joined by corridors into a tree. Integer
// math only (xorshift32), so the client's copy (client/scripts/world/dungeon_gen.gd) builds the
// identical layout from the same seed. Pure and unit-tested; a golden hash pins the output.
//
// Phase 30: a second pass furnishes the rooms from a second stream of the same seed: alcoves carved a
// cell deep into room walls, each holding a statue; free-standing columns in the larger rooms; and a
// raised dais in the boss room. Columns and statues are round blockers (movement, mob paths and line
// of sight), the dais lifts the ground. All of it is off unless the zone asks for it.
//
// Phase 76: a layout may have a vault, a small room behind the boss room and reached only through it; and
// dungeon_doors() says where the ways into the boss room and the vault are, for doors to be hung there.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "game/math.hpp"
#include "game/world_geom.hpp"

namespace ef::game {

struct DungeonParams {
  std::uint32_t seed = 1;
  int rooms = 8;        // exact number of rooms (2..64)
  float cell = 4.0f;    // metres per tile
  int sector = 12;      // tiles per sector side (one room per sector)
  int min_room = 4;     // room side in tiles
  int max_room = 8;
  int corridor = 2;     // corridor width in tiles
  // Phase 30 furnishing (all off by default, so a layout without them is unchanged):
  int columns = 0;      // percent of the rooms large enough for columns that get them (the boss room always)
  int alcoves = 0;      // percent of room walls with room for one that get an alcove
  bool dais = false;    // a raised dais in the middle of the boss room
  bool vault = false;   // Phase 76: one more room, behind the boss room (a layout without room for it has none)
};

// The validator and the server reject parameters outside these.
std::string check_dungeon_params(const DungeonParams& p);

struct DungeonRoom {
  int x = 0;  // first tile
  int z = 0;
  int w = 1;
  int h = 1;
  int depth = 0;   // corridor steps from the entrance
  int parent = -1; // the room it branches from (-1 = the entrance)
};

// A round blocker the furnishing placed. Positions are in eighths of a cell from the grid's origin, so
// both sides hold the same integers; x()/z() turn them into metres.
struct DungeonPillar {
  enum Kind : std::uint8_t { kColumn = 0, kStatue = 1 };
  int u = 0;
  int v = 0;
  int room = -1;
  Kind kind = kColumn;
  int side = 0;  // statues: the wall of the room their alcove opens from (0 -z, 1 +x, 2 +z, 3 -x)
};

// The boss room's dais, in eighths of a cell: flat on top out to radius - rim, sloping down to the
// floor at radius; `rise` metres high.
struct DungeonDais {
  int u = 0;
  int v = 0;
  int radius = 0;
  int rim = 0;
};

struct DungeonLayout {
  TileGrid tiles;
  std::vector<DungeonRoom> rooms;  // [0] is the entrance
  int boss = 0;                    // the deepest room (it is also made the largest); with a vault, the deepest that has room behind it
  int vault = -1;                  // Phase 76: the room behind it (-1 = none)
  std::vector<DungeonPillar> pillars;  // Phase 30: alcove statues, then columns
  bool has_dais = false;
  DungeonDais dais;
  Vec3 room_center(int i) const;
  // Phase 30: metres from the eighth-cell units the furnishing uses.
  float eighth_x(int u) const { return tiles.origin_x + static_cast<float>(u) * tiles.cell * 0.125f; }
  float eighth_z(int v) const { return tiles.origin_z + static_cast<float>(v) * tiles.cell * 0.125f; }
  float pillar_radius() const { return tiles.cell * 0.15625f; }  // 5/32 of a cell: 0.625 m at 4 m cells
  float dais_rise() const { return tiles.cell * 0.125f; }        // half a metre at 4 m cells
  // Radius of a circle that fits inside the room with a tile of margin.
  float room_radius(int i) const;
  float min_x() const { return tiles.origin_x; }
  float min_z() const { return tiles.origin_z; }
  float max_x() const { return tiles.origin_x + static_cast<float>(tiles.w) * tiles.cell; }
  float max_z() const { return tiles.origin_z + static_cast<float>(tiles.h) * tiles.cell; }
};

// xorshift32: identical on every platform and in GDScript.
class XorShift32 {
 public:
  explicit XorShift32(std::uint32_t seed) : s_(seed == 0 ? 0x9E3779B9u : seed) {}
  std::uint32_t next() {
    s_ ^= s_ << 13;
    s_ ^= s_ >> 17;
    s_ ^= s_ << 5;
    return s_;
  }
  int below(int n) { return n <= 1 ? 0 : static_cast<int>(next() % static_cast<std::uint32_t>(n)); }

 private:
  std::uint32_t s_;
};

// Phase 76: a way into the boss room, `cells` wide from `start` (x for a north or south wall, z for east or west) along that
// room's wall `side` (0 -z, 1 +x, 2 +z, 3 -x). There is one from the rooms before it and, with a vault, one on to that.
struct DungeonDoor {
  int side = 0;
  int start = 0;
  int cells = 0;
  bool vault = false;
};
std::vector<DungeonDoor> dungeon_doors(const DungeonLayout& d);
WallBox dungeon_door_box(const DungeonLayout& d, const DungeonDoor& door);  // what a door blocks while it is shut

DungeonLayout generate_dungeon(const DungeonParams& p);
std::uint32_t dungeon_hash(const DungeonLayout& d);

}  // namespace ef::game
