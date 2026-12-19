// Phase 6a: world geometry (terrain, collision, line of sight), the seeded dungeon generator, the
// navigation grid, world content (zone files, lines, entries, reachability) and zone transfers.
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <deque>
#include <fstream>
#include <set>

#include "game/dungeon_gen.hpp"
#include "game/nav_grid.hpp"
#include "game/world_geom.hpp"
#include "zone_support.hpp"

using namespace zt;
using nlohmann::json;

namespace {

// Pinned: the client's dungeon_gen.gd must produce the same layouts (client/tests/test_runner.gd).
constexpr std::uint32_t kGoldenSeed = 12345;
constexpr int kGoldenRooms = 10;
// Phase 30: the same layout furnished with columns 100, alcoves 50 and a dais.
constexpr std::uint32_t kFurnishedGolden = 4086022425u;
// The smallest boss room's columns (seed 77, sector 8): the client pins the same.
constexpr std::uint32_t kSmallBossGolden = 2703125032u;

bool reachable_floor(const DungeonLayout& d, int from_x, int from_z, int to_x, int to_z) {
  const TileGrid& t = d.tiles;
  std::vector<std::uint8_t> seen(t.solid.size(), 0);
  std::deque<std::pair<int, int>> q{{from_x, from_z}};
  seen[static_cast<std::size_t>(from_z * t.w + from_x)] = 1;
  while (!q.empty()) {
    auto [x, z] = q.front();
    q.pop_front();
    if (x == to_x && z == to_z) return true;
    const int dx[4] = {1, -1, 0, 0};
    const int dz[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; ++k) {
      const int nx = x + dx[k];
      const int nz = z + dz[k];
      if (t.solid_cell(nx, nz)) continue;
      auto& s = seen[static_cast<std::size_t>(nz * t.w + nx)];
      if (s) continue;
      s = 1;
      q.emplace_back(nx, nz);
    }
  }
  return false;
}

}  // namespace

TEST_CASE("terrain: base plus round hills, nothing past a hill's edge", "[world][geom]") {
  Terrain t;
  t.base = 2.0f;
  CHECK(t.height(10, 10) == 2.0f);
  t.hills.push_back({0, 0, 10, 5});
  CHECK(t.height(0, 0) == 7.0f);
  CHECK(t.height(10, 0) == 2.0f);
  CHECK(t.height(20, 0) == 2.0f);
  CHECK(t.height(5, 0) > 2.0f);
  CHECK(t.height(5, 0) < 7.0f);
  t.hills.push_back({0, 0, 10, -5});  // a hollow cancels the hill
  CHECK(t.height(3, 4) == 2.0f);
}

TEST_CASE("terrain: rivers carve a channel, bridges carry walkers over it", "[world][geom][rivers]") {
  Terrain t;
  River r;
  r.points = {-50, 0, 50, 0};
  r.width = 10;
  r.bank = 5;
  r.level = -0.4f;
  r.depth = 1.2f;
  r.finish();
  t.rivers.push_back(r);
  const auto near = [](float a, float b) { return std::fabs(a - b) < 1e-4f; };
  // The bed: deepest in the middle, at the water's level at its edge (width / 2), the ground past the bank.
  CHECK(near(t.ground(0, 0), -1.6f));
  CHECK(near(t.ground(0, 2.5f), -1.3f));
  CHECK(near(t.ground(0, 5), -0.4f));
  CHECK(near(t.ground(0, 7.5f), -0.2f));  // halfway up the bank
  CHECK(t.ground(0, 10) == 0.0f);
  CHECK(t.ground(0, -40) == 0.0f);
  CHECK(near(t.ground(55, 0), -0.4f));  // past its last point the channel rounds off the same way
  CHECK(near(t.ground(57.5f, 0), -0.2f));
  CHECK(t.ground(61, 0) == 0.0f);
  // Ground already lower than the channel stays as it is.
  t.hills.push_back({0, 30, 8, -3});
  CHECK(near(t.ground(0, 30), -3.0f));
  // A bridge along +Z (yaw 0): walkers stand on its deck, the ground below is still the river bed.
  t.bridges.push_back({0, 0, 0, 20, 4, 0.3f});
  CHECK(near(t.height(0, 0), 0.3f));
  CHECK(near(t.ground(0, 0), -1.6f));
  CHECK(near(t.height(0, 9.9f), 0.3f));
  CHECK(t.height(0, 10.5f) == t.ground(0, 10.5f));
  CHECK(t.height(3, 0) == t.ground(3, 0));  // beside the deck
  // Turned a quarter, it runs along +X instead.
  Terrain q;
  q.bridges.push_back({0, 0, 1.5707964f, 20, 4, 2.0f});
  CHECK(near(q.height(9, 0), 2.0f));
  CHECK(q.height(0, 9) == 0.0f);
  // Far ground skips the river's box at once.
  CHECK(r.distance(500, 500) > 1e20f);
}

TEST_CASE("collision: bodies are pushed out of circles, rotated boxes and wall tiles", "[world][geom]") {
  SECTION("circle") {
    const CollisionMap map({{0, 0, 2}}, {}, {});
    const Vec3 out = map.resolve({1, 0, 0}, 0.5f);
    CHECK(std::fabs(out.x - 2.5f) < 1e-4f);
    CHECK(map.overlaps(2.4f, 0, 0.5f));
    CHECK_FALSE(map.overlaps(2.6f, 0, 0.5f));
  }
  SECTION("rotated box") {
    // A 10 x 2 wall turned 90 degrees runs along z.
    const CollisionMap map({}, {{0, 0, 5, 1, kPi / 2}}, {});
    CHECK(map.overlaps(0, 4, 0.4f));
    CHECK_FALSE(map.overlaps(4, 0, 0.4f));
    const Vec3 out = map.resolve({0.5f, 0, 3}, 0.4f);
    CHECK(std::fabs(out.x - 1.4f) < 1e-3f);  // out through the nearest face
    CHECK(std::fabs(out.z - 3.0f) < 1e-3f);
  }
  SECTION("tiles") {
    TileGrid t;
    t.w = 3;
    t.h = 3;
    t.cell = 2;
    t.solid = {1, 1, 1, 1, 0, 1, 1, 1, 1};
    const CollisionMap map({}, {}, t);
    const Vec3 out = map.resolve({2.1f, 0, 3}, 0.4f);  // centre cell spans x 2..4
    CHECK(out.x >= 2.4f - 1e-4f);
    CHECK_FALSE(map.overlaps(3, 3, 0.4f));
    CHECK(map.overlaps(1, 3, 0.4f));
    CHECK(map.overlaps(-5, -5, 0.1f));  // outside the grid counts as wall
  }
  SECTION("line of sight") {
    const CollisionMap map({{0, 0, 1}}, {{10, 0, 1, 5, 0}}, {});
    CHECK_FALSE(map.segment_clear({-5, 0, 0}, {5, 0, 0}));  // through the pillar
    CHECK(map.segment_clear({-5, 0, 3}, {5, 0, 3}));
    CHECK(map.segment_clear({0, 0, 0.5f}, {5, 0, 0.5f}));   // standing inside the pillar
    CHECK_FALSE(map.segment_clear({5, 0, 0}, {15, 0, 0}));  // through the wall
  }
  SECTION("a body walking a segment (Phase 35, patrol roads)") {
    // A thin post midway along a 10 m stretch: missed by samples a metre apart, but not by the sweep.
    const CollisionMap post({{5, 0, 0.1f}}, {}, {});
    CHECK_FALSE(post.sweep_clear(0, 0, 10, 0, 0.5f));
    CHECK_FALSE(post.sweep_clear(0, 0.55f, 10, 0.55f, 0.5f));  // grazing it: the body would touch
    CHECK(post.sweep_clear(0, 0.65f, 10, 0.65f, 0.5f));        // passing it with room to spare
    CHECK(post.sweep_clear(0, 0, 4.3f, 0, 0.5f));              // stopping short of it
    // A box turned 45 degrees: past its corner, then through its edge.
    const CollisionMap box({}, {{0, 0, 1, 1, 0.785398f}}, {});
    CHECK(box.sweep_clear(-5, 2.0f, 5, 2.0f, 0.5f));    // the corner reaches 1.414 m: 0.586 m of room
    CHECK_FALSE(box.sweep_clear(-5, 1.8f, 5, 1.8f, 0.5f));
    CHECK_FALSE(box.sweep_clear(-5, 0, 5, 0, 0.5f));
    CHECK(CollisionMap({}, {}, {}).sweep_clear(0, 0, 100, 100, 0.5f));
  }
}

TEST_CASE("line of sight through wall tiles: every cell crossed, and no gap at a corner", "[world][geom][audit]") {
  // Phase 20 (audit, low): 4 x 4 cells of 4 m. Walls at (1,1) and (2,2) touch only at the point (8, 8).
  TileGrid t;
  t.w = 4;
  t.h = 4;
  t.cell = 4;
  t.solid.assign(16, 0);
  t.solid[1 * 4 + 1] = 1;
  t.solid[2 * 4 + 2] = 1;
  const CollisionMap map({}, {}, t);
  CHECK_FALSE(map.segment_clear({2, 0, 14}, {14, 0, 2}));   // through the corner where the walls touch
  CHECK(map.segment_clear({2, 0, 2}, {2, 0, 14}));          // down the first column: open
  CHECK_FALSE(map.segment_clear({2, 0, 6}, {14, 0, 6}));    // straight through (1,1)
  // A line clipping 7 cm of a tile's corner, between two of the old quarter-cell samples.
  CHECK_FALSE(map.segment_clear({3.95f, 0, 12}, {13, 0, 2.95f}));
  CHECK(map.segment_clear({0.5f, 0, 0.5f}, {15.5f, 0, 0.5f}));  // along the open first row
  CHECK(map.segment_clear({5, 0, 13}, {5, 0, 13}));            // a point in an open cell
  CHECK_FALSE(tiles_clear(t, {-1, 0, 2}, {2, 0, 2}));           // outside the grid counts as wall
  // A crossing that rounding puts just past the segment's end is no corner (CodeRabbit's case).
  TileGrid open;
  open.w = 2;
  open.h = 2;
  open.cell = 1;
  open.solid.assign(4, 0);
  CHECK(tiles_clear(open, {0.5f, 0, 0.5f}, {1.000000238418579f, 0, 0.9999997615814209f}));
  // A wall in the end cell blocks even when rounding stops the walk short of it (CodeRabbit's case: ten
  // steps of 0.1 add up to a hair past 1), from either end; an open end cell before that wall does not.
  TileGrid row;
  row.w = 12;
  row.h = 1;
  row.cell = 1;
  row.solid.assign(12, 0);
  row.solid[10] = 1;
  CHECK_FALSE(tiles_clear(row, {0, 0, 0.5f}, {10, 0, 0.5f}));
  CHECK_FALSE(tiles_clear(row, {10, 0, 0.5f}, {0, 0, 0.5f}));
  CHECK(tiles_clear(row, {0, 0, 0.5f}, {9.5f, 0, 0.5f}));
}

TEST_CASE("stepping into a wall slides along it and follows the terrain", "[world][geom][movement]") {
  const CollisionMap map({}, {{5, 0, 1, 10, 0}}, {});
  Terrain terrain;
  terrain.hills.push_back({0, 0, 50, 4});
  const Bounds b{-100, -100, 100, 100};
  Vec3 p{0, 0, 0};
  for (int i = 0; i < 40; ++i) p = step_position(p, MoveIntent{0.8f, 0.6f, 0}, 7.0f, 0.05f, b, map, terrain, 0.4f);
  CHECK(p.x <= 3.6f + 1e-3f);  // stopped at the wall's face (x = 4 minus the body)
  CHECK(p.z > 5.0f);           // but kept sliding along it
  CHECK(std::fabs(p.y - terrain.height(p.x, p.z)) < 1e-4f);
}

TEST_CASE("dungeons: deterministic, exact room count, all connected, deepest room is the boss", "[world][dungeon]") {
  DungeonParams p;
  p.seed = 777;
  p.rooms = 12;
  const DungeonLayout a = generate_dungeon(p);
  const DungeonLayout b = generate_dungeon(p);
  REQUIRE(a.rooms.size() == 12);
  CHECK(dungeon_hash(a) == dungeon_hash(b));
  p.seed = 778;
  CHECK(dungeon_hash(generate_dungeon(p)) != dungeon_hash(a));
  const auto& e = a.rooms[0];
  for (std::size_t i = 0; i < a.rooms.size(); ++i) {
    const auto& r = a.rooms[i];
    CHECK(reachable_floor(a, e.x + e.w / 2, e.z + e.h / 2, r.x + r.w / 2, r.z + r.h / 2));
    CHECK(r.depth <= a.rooms[static_cast<std::size_t>(a.boss)].depth);
    CHECK(a.room_radius(static_cast<int>(i)) > 0.0f);
    const Vec3 c = a.room_center(static_cast<int>(i));
    CHECK_FALSE(CollisionMap({}, {}, a.tiles).overlaps(c.x, c.z, 0.5f));
  }
  CHECK(a.rooms[static_cast<std::size_t>(a.boss)].w == p.sector - 2);
  // The border is always wall.
  for (int x = 0; x < a.tiles.w; ++x) CHECK(a.tiles.solid_cell(x, 0));
  CHECK(check_dungeon_params(DungeonParams{1, 1}).find("rooms") != std::string::npos);
  CHECK(generate_dungeon(DungeonParams{1, 1}).rooms.empty());  // invalid parameters build nothing
}

TEST_CASE("dungeon golden layout (the client must match)", "[world][dungeon]") {
  DungeonParams p;
  p.seed = kGoldenSeed;
  p.rooms = kGoldenRooms;
  const DungeonLayout d = generate_dungeon(p);
  XorShift32 r(1);
  CHECK(r.next() == 270369u);  // xorshift32 from 1, the first value every implementation agrees on
  INFO("golden hash " << dungeon_hash(d));
  CHECK(dungeon_hash(d) == 3734157024u);
}

// Phase 30: the furnishing pass.
TEST_CASE("dungeon furnishing: off by default, deterministic, statues in sealed alcoves, columns clear of walls", "[world][dungeon]") {
  DungeonParams p;
  p.seed = kGoldenSeed;
  p.rooms = kGoldenRooms;
  const DungeonLayout plain = generate_dungeon(p);
  CHECK(plain.pillars.empty());
  CHECK_FALSE(plain.has_dais);
  p.columns = 100;
  p.alcoves = 50;
  p.dais = true;
  const DungeonLayout a = generate_dungeon(p);
  CHECK(dungeon_hash(a) == dungeon_hash(generate_dungeon(p)));
  INFO("furnished golden hash " << dungeon_hash(a));
  CHECK(dungeon_hash(a) == kFurnishedGolden);
  // The rooms are as they were; the only tiles that changed are the alcoves, opened.
  REQUIRE(a.rooms.size() == plain.rooms.size());
  for (std::size_t i = 0; i < a.rooms.size(); ++i) {
    CHECK(a.rooms[i].x == plain.rooms[i].x);
    CHECK(a.rooms[i].w == plain.rooms[i].w);
  }
  int opened = 0;
  for (std::size_t k = 0; k < a.tiles.solid.size(); ++k) {
    CHECK_FALSE((a.tiles.solid[k] != 0 && plain.tiles.solid[k] == 0));
    if (a.tiles.solid[k] == 0 && plain.tiles.solid[k] != 0) ++opened;
  }
  static constexpr int kDx[4] = {0, 1, 0, -1};
  static constexpr int kDz[4] = {-1, 0, 1, 0};
  int statues = 0;
  int boss_columns = 0;
  for (const auto& pl : a.pillars) {
    const int x = pl.u / 8;
    const int z = pl.v / 8;
    const auto& r = a.rooms[static_cast<std::size_t>(pl.room)];
    INFO("pillar at tile " << x << "," << z << " kind " << static_cast<int>(pl.kind));
    REQUIRE_FALSE(a.tiles.solid_cell(x, z));
    if (pl.kind == DungeonPillar::kStatue) {
      ++statues;
      const int s = pl.side;
      const int lx = s % 2 == 0 ? 1 : 0;
      const int lz = 1 - lx;
      // Walled on both hands and behind; the room in front.
      CHECK(a.tiles.solid_cell(x + kDx[s], z + kDz[s]));
      CHECK(a.tiles.solid_cell(x + lx, z + lz));
      CHECK(a.tiles.solid_cell(x - lx, z - lz));
      const int fx = x - kDx[s];
      const int fz = z - kDz[s];
      CHECK((fx >= r.x && fx < r.x + r.w && fz >= r.z && fz < r.z + r.h));
      CHECK_FALSE(a.tiles.solid_cell(fx, fz));
    } else {
      if (pl.room == a.boss) ++boss_columns;
      CHECK((x >= r.x + 1 && x <= r.x + r.w - 2 && z >= r.z + 1 && z <= r.z + r.h - 2));  // never against a wall
      for (int dz = -1; dz <= 1; ++dz)
        for (int dx = -1; dx <= 1; ++dx) CHECK_FALSE(a.tiles.solid_cell(x + dx, z + dz));
    }
  }
  CHECK(statues == opened);
  CHECK(statues > 0);
  CHECK(boss_columns == 4);
  REQUIRE(a.has_dais);
  const Vec3 bc = a.room_center(a.boss);
  CHECK(a.eighth_x(a.dais.u) == bc.x);
  CHECK(a.eighth_z(a.dais.v) == bc.z);
  // Alcoves and columns draw from their own streams: turning columns off leaves the alcoves alone.
  p.columns = 0;
  const DungeonLayout no_columns = generate_dungeon(p);
  CHECK(no_columns.tiles.solid == a.tiles.solid);
  p.columns = 101;
  CHECK(check_dungeon_params(p).find("columns") != std::string::npos);
  p.columns = 0;
  p.alcoves = -1;
  CHECK(check_dungeon_params(p).find("alcoves") != std::string::npos);
}

TEST_CASE("dungeon furnishing: the smallest boss room (sector 8, six cells) still gets its columns", "[world][dungeon]") {
  DungeonParams p;
  p.rooms = 6;
  p.sector = 8;
  p.min_room = 3;
  p.max_room = 6;
  p.corridor = 1;
  p.columns = 100;
  int with = 0;
  for (std::uint32_t seed = 1; seed <= 20; ++seed) {
    p.seed = seed;
    const DungeonLayout d = generate_dungeon(p);
    REQUIRE(d.rooms.size() == 6u);
    const DungeonRoom& b = d.rooms[static_cast<std::size_t>(d.boss)];
    REQUIRE(b.w == 6);
    int n = 0;
    for (const DungeonPillar& q : d.pillars) {
      if (q.room != d.boss) continue;
      ++n;
      const int x = q.u / 8;
      const int z = q.v / 8;
      CHECK(x > b.x);  // never against the wall
      CHECK(x < b.x + b.w - 1);
      CHECK(z > b.z);
      CHECK(z < b.z + b.h - 1);
    }
    CHECK((n == 0 || n == 4));
    if (n == 4) ++with;
  }
  CHECK(with >= 18);
  p.seed = 77;
  CHECK(dungeon_hash(generate_dungeon(p)) == kSmallBossGolden);
}

TEST_CASE("a dais lifts the ground: flat on top, an even slope to its edge", "[world][geom]") {
  Terrain t;
  t.base = 1.0f;
  t.daises.push_back({10.0f, 0.0f, 6.0f, 1.0f, 0.5f});
  CHECK(t.height(10.0f, 0.0f) == 1.5f);
  CHECK(std::fabs(t.height(14.9f, 0.0f) - 1.5f) < 1e-5f);
  CHECK(std::fabs(t.height(15.5f, 0.0f) - 1.25f) < 1e-5f);
  CHECK(t.height(16.5f, 0.0f) == 1.0f);
  CHECK(t.ground(10.0f, 0.0f) == 1.0f);  // the ground itself is not drawn raised; bodies stand on the dais
}

TEST_CASE("shipped dungeons: furnished, every room reachable around the columns, nothing set inside one", "[world][dungeon][content]") {
  const Content& c = content();
  int furnished = 0;
  int daises = 0;
  for (const auto& z : c.zones) {
    if (!z.layout) continue;
    const DungeonLayout& d = *z.layout;
    INFO("zone " << z.id);
    if (!d.pillars.empty()) ++furnished;
    const CollisionMap map(z.obstacles, z.walls, d.tiles);
    // Every room's middle is walkable for a mob and reached from the entrance's.
    NavGrid nav;
    const Bounds b{z.min_x, z.min_z, z.max_x, z.max_z};
    nav.build(b, z.nav_cell, map, kMobBodyRadius + 0.1f);
    REQUIRE_FALSE(nav.empty());
    const auto cell_of = [&](const Vec3& v) {
      return std::pair<int, int>{static_cast<int>(std::floor((v.x - b.min_x) / nav.cell())), static_cast<int>(std::floor((v.z - b.min_z) / nav.cell()))};
    };
    std::vector<std::uint8_t> seen(static_cast<std::size_t>(nav.width() * nav.height()), 0);
    std::deque<std::pair<int, int>> q{cell_of(d.room_center(0))};
    REQUIRE(nav.walkable_cell(q.front().first, q.front().second));
    seen[static_cast<std::size_t>(q.front().second * nav.width() + q.front().first)] = 1;
    while (!q.empty()) {
      const auto [x, zz] = q.front();
      q.pop_front();
      const int dx[4] = {1, -1, 0, 0};
      const int dz[4] = {0, 0, 1, -1};
      for (int k = 0; k < 4; ++k) {
        const int nx = x + dx[k];
        const int nz = zz + dz[k];
        if (!nav.walkable_cell(nx, nz)) continue;
        auto& s = seen[static_cast<std::size_t>(nz * nav.width() + nx)];
        if (s) continue;
        s = 1;
        q.push_back({nx, nz});
      }
    }
    for (int i = 0; i < static_cast<int>(d.rooms.size()); ++i) {
      const auto [x, zz] = cell_of(d.room_center(i));
      INFO("room " << i);
      CHECK(seen[static_cast<std::size_t>(zz * nav.width() + x)] == 1);
    }
    // Nothing the content places stands inside a column or statue.
    for (const auto& sp : z.spawns) CHECK_FALSE(map.overlaps(sp.x, sp.z, kMobBodyRadius));
    for (const auto& e : z.entries) CHECK_FALSE(map.overlaps(e.at.x, e.at.z, kMobBodyRadius));
    for (const auto& l : z.zone_lines) CHECK_FALSE(map.overlaps(l.x, l.z, kMobBodyRadius));
    CHECK_FALSE(map.overlaps(z.safe_spawn.x, z.safe_spawn.z, kMobBodyRadius));
    for (const auto& n : c.npcs)
      if (n.zone == z.id) CHECK_FALSE(map.overlaps(n.x, n.z, kMobBodyRadius));
    // A column blocks the line of sight through it, and a body walks around it.
    for (const auto& pl : d.pillars) {
      const float px = d.eighth_x(pl.u);
      const float pz = d.eighth_z(pl.v);
      if (pl.kind == DungeonPillar::kColumn) CHECK_FALSE(map.segment_clear({px - 2.0f, 0.0f, pz}, {px + 2.0f, 0.0f, pz}));
      CHECK(map.overlaps(px, pz, 0.4f));
    }
    if (d.has_dais) {
      ++daises;
      const Vec3 bc = d.room_center(d.boss);
      CHECK(std::fabs(z.ground_at(bc.x, bc.z) - (z.terrain.base + d.dais_rise())) < 1e-4f);
      CHECK(z.ground_at(bc.x + d.room_radius(d.boss), bc.z) == z.terrain.base);
    }
  }
  CHECK(furnished >= 10);
  CHECK(daises >= 7);
}

// The client pins the same numbers (client/tests/test_runner.gd _test_dungeon_rooms): a dungeon the two
// sides lay out differently fails here and there, not only as a warning in the game.
TEST_CASE("shipped dungeons: layout hashes pinned for the client", "[world][dungeon][content]") {
  const std::vector<std::pair<std::string, std::uint32_t>> pinned = {
      {"cinderdeep_mines", 1437422251u},  {"deathless_sanctum", 2042300537u}, {"emberwyrm_lair", 3130560777u},    {"gloomroot_caverns", 4219443024u},
      {"hollowmere_crypts", 918391351u}, {"mirefang_hollow", 1769175475u},   {"obsidian_citadel", 2808755050u},  {"rattlebone_warren", 3283761421u},
      {"stormspire_ruins", 3286878913u},  {"sunken_bastion", 3240801332u}};
  for (const auto& [id, hash] : pinned) {
    const ZoneDef* z = content().find_zone(id);
    REQUIRE(z != nullptr);
    INFO(id << " layout hash " << z->layout_hash);
    CHECK(z->layout_hash == hash);
  }
}

TEST_CASE("nav grid: paths go around walls; enclosed goals are not reached", "[world][nav]") {
  // A wall from z = -20 to 20 at x = 0, with open ends.
  const CollisionMap map({}, {{0, 0, 1, 20, 0}}, {});
  NavGrid nav;
  nav.build({-50, -50, 50, 50}, 1.0f, map, 0.5f);
  REQUIRE_FALSE(nav.empty());
  CHECK(nav.blocked_count() > 0);
  CHECK_FALSE(nav.walkable(0, 0));
  CHECK(nav.walkable(-10, 0));
  CHECK_FALSE(nav.line_walkable({-10, 0, 0}, {10, 0, 0}));
  std::vector<Vec3> path;
  REQUIRE(nav.find_path({-10, 0, 0}, {10, 0, 0}, path));
  CHECK(std::fabs(path.back().x - 10.0f) < 1e-4f);
  Vec3 at{-10, 0, 0};
  for (const auto& w : path) {
    CHECK(nav.line_walkable(at, w));
    at = w;
  }
  // A box around the goal: no way in.
  const CollisionMap boxed({}, {{20, 0, 6, 0.5f, 0}, {20, 6, 6, 0.5f, 0}, {14, 3, 0.5f, 3.5f, 0}, {26, 3, 0.5f, 3.5f, 0}}, {});
  NavGrid nav2;
  nav2.build({-50, -50, 50, 50}, 1.0f, boxed, 0.5f);
  REQUIRE(nav2.find_path({-10, 0, 3}, {20, 0, 3}, path));  // gets as close as it can
  CHECK(horizontal_distance(path.back(), {20, 0, 3}) > 2.0f);
  NavGrid none;
  none.build({-50, -50, 50, 50}, 1.0f, CollisionMap{}, 0.5f);
  CHECK(none.empty());  // nothing to avoid: mobs walk straight
}

TEST_CASE("shipped world: zones parse, lines land on entries, dungeons have layouts", "[world][content]") {
  const Content& c = content();
  REQUIRE_FALSE(c.zones.empty());
  for (const auto& z : c.zones) {
    INFO(z.id);
    CHECK(z.layout_hash != 0);
    if (z.has_dungeon) {
      REQUIRE(z.layout);
      CHECK(z.layout->rooms.size() == static_cast<std::size_t>(z.dungeon.rooms));
      for (const auto& sp : z.spawns) CHECK_FALSE(CollisionMap({}, {}, z.layout->tiles).overlaps(sp.x, sp.z, 0.4f));
    }
    for (const auto& l : z.zone_lines) {
      const ZoneDef* to = c.find_zone(l.to);
      REQUIRE(to);
      CHECK(to->find_entry(l.entry));
    }
  }
  for (const auto& n : c.npcs) CHECK(c.find_zone(n.zone));
}

namespace {

std::string world_error(const ContentDocs& d) {
  try {
    (void)parse_content(d);
  } catch (const ContentError& e) {
    return e.what();
  }
  return {};
}

json small_zone(const std::string& id, const std::string& kind = "outdoor") {
  return json::parse(R"({"id": ")" + id + R"(", "name": "Z", "kind": ")" + kind + R"(", "levels": {"min": 1, "max": 10},
    "bounds": {"min_x": -100, "min_z": -100, "max_x": 100, "max_z": 100},
    "safe_spawn": {"x": 0, "y": 0, "z": 0, "yaw": 0},
    "entries": [{"id": "west", "x": -80, "z": 0, "yaw": 0}, {"id": "east", "x": 80, "z": 0, "yaw": 0}]})");
}

}  // namespace

TEST_CASE("world content checks: lines, entries, reachability, dungeons, travel", "[world][content]") {
  auto base = read_content_docs(EF_CONTENT_DIR);
  REQUIRE(world_error(base).empty());
  SECTION("a line to a zone or entry that does not exist") {
    auto d = base;
    auto z = small_zone("lonely");
    z["zone_lines"] = json::parse(R"([{"id": "out", "x": 95, "z": 0, "hx": 4, "hz": 4, "to": "nowhere", "entry": "x"}])");
    d.zones["zones"].push_back(z);
    const auto msg = world_error(d);
    CHECK_THAT(msg, Catch::Matchers::ContainsSubstring("leads to unknown zone 'nowhere'"));
    CHECK_THAT(msg, Catch::Matchers::ContainsSubstring("zone 'lonely' cannot be reached from any starting city"));
  }
  SECTION("an entry inside a zone line would bounce players") {
    auto d = base;
    auto z = small_zone("bouncy", "test");
    z["zone_lines"] = json::parse(R"([{"id": "out", "x": 80, "z": 0, "hx": 4, "hz": 4, "to": "bouncy", "entry": "west"}])");
    d.zones["zones"].push_back(z);
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("entry 'east' lies inside zone line 'out'"));
  }
  SECTION("dungeon parameters and rooms are checked") {
    auto d = base;
    auto z = json::parse(R"({"id": "pit", "name": "Pit", "kind": "dungeon", "dungeon": {"seed": 5, "rooms": 1},
      "spawns": [{"mob": "ember_rat", "room": "boss"}]})");
    d.zones["zones"].push_back(z);
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("dungeon rooms must be 2..64"));
    d.zones["zones"].back()["dungeon"]["rooms"] = 4;
    d.zones["zones"].back()["spawns"] = json::parse(R"([{"mob": "ember_rat", "room": 9}])");
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("names room '9', which the layout does not have"));
  }
  SECTION("travel destinations and roles") {
    auto d = base;
    d.npcs["npcs"].push_back(json::parse(R"({"id": "bad_stone", "name": "Stone", "role": "teleporter", "zone": "proving_flats", "x": 5, "z": 5,
      "travel": [{"dest": "atlantis", "fee": 10}]})"));
    d.npcs["npcs"].push_back(json::parse(R"({"id": "bad_binder", "name": "Binder", "role": "binder", "zone": "proving_flats", "x": 6, "z": 5,
      "travel": [{"dest": "emberhold"}]})"));
    const auto msg = world_error(d);
    CHECK_THAT(msg, Catch::Matchers::ContainsSubstring("travels to unknown destination 'atlantis'"));
    CHECK_THAT(msg, Catch::Matchers::ContainsSubstring("a binder offers exactly one option"));
  }
}

TEST_CASE("walking into a zone line asks to leave for the entry it names", "[world][zone]") {
  ZoneDef z = test_zone();
  z.zone_lines.push_back({"edge", 40, 0, 4, 10, 0, "proving_flats", "emberhold", ""});
  Zone zone(z, content(), kDt, 3);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId p = zone.add_player(at(30, 0, "Walker"));
  std::uint32_t seq = 1;
  std::vector<ZoneTransfer> moves;
  int steps = 0;
  for (; steps < 80 && moves.empty(); ++steps) {
    const PlayerEntity* pl = zone.find(p);
    const Vec3 next = step_position(pl->pos, MoveIntent{1, 0, 0}, content().rules.movement.run_speed, kDt, zone.bounds(),
                                    zone.collision(), z.terrain, kPlayerRadius);
    zone.queue_input(p, seq++, MoveIntent{1, 0, 0}, next);
    zone.tick(++t, sink);
    moves = zone.take_transfers();
  }
  REQUIRE(moves.size() == 1);
  CHECK(moves[0].player == p);
  CHECK(moves[0].to.zone == "proving_flats");
  const ZoneEntryDef* e = content().find_zone("proving_flats")->find_entry("emberhold");
  CHECK(horizontal_distance(moves[0].to.pos, {e->at.x, 0, e->at.z}) < 0.01f);
  CHECK(zone.find(p)->transferring);
  zone.tick(++t, sink);
  CHECK(zone.take_transfers().empty());  // asked once
  // Someone arriving inside a line is not sent straight back.
  Zone zone2(z, content(), kDt, 4);
  const EntityId q = zone2.add_player(at(40, 0, "Arrival"));
  zone2.queue_input(q, 1, MoveIntent{0, 0, 0}, zone2.find(q)->pos);
  zone2.tick(1, sink);
  CHECK(zone2.take_transfers().empty());
}

TEST_CASE("mobs path around walls to reach a player", "[world][zone][nav]") {
  ZoneDef z = test_zone();
  z.walls.push_back({0, 0, 1, 30, 0});  // a wall between the mob and its foe
  Zone zone(z, content(), kDt, 4);
  RecordingSink sink;
  std::uint32_t t = 0;
  REQUIRE_FALSE(zone.nav().empty());
  const EntityId p = zone.add_player(at(10, 0, "Bait", 1));
  MobDef def = mob("ember_rat");
  def.aggro_radius = 0;
  def.leash_radius = 300;
  def.run_speed = 8;
  const EntityId m = zone.spawn_mob(def, {-10, 0, 0});
  zone.tick(++t, sink);
  zone.set_target(p, m, sink);
  zone.use_ability(p, "iron_challenge", m, sink);  // a taunt from across the wall pulls it
  if (!zone.find_mob(m)->threat.contains(p)) {
    zone.find_mob(m)->threat.add(p, 100.0);
  }
  float best = 1e9f;
  for (int i = 0; i < 400; ++i) {
    zone.tick(++t, sink);
    const MobEntity* mm = zone.find_mob(m);
    REQUIRE(mm);
    CHECK_FALSE(zone.collision().overlaps(mm->pos.x, mm->pos.z, 0.45f));  // never inside the wall
    best = std::min(best, horizontal_distance(mm->pos, zone.find(p)->pos));
  }
  CHECK(best < 5.0f);  // it got round
}

TEST_CASE("travel NPCs: soulbinders bind, waystones charge, ferries sail after boarding", "[world][zone][travel]") {
  Content c = content();  // a copy with a ferry added
  NpcDef ferry;
  ferry.id = "test_ferry";
  ferry.name = "Ferryman Test";
  ferry.role = "ferry";
  ferry.zone = "emberhold";
  ferry.x = 150;
  ferry.z = 140;
  ferry.travel.push_back({"cragmouth", 30, 2.0f});
  c.npcs.push_back(ferry);
  Zone zone(*c.find_zone("emberhold"), c, kDt, 9);
  RecordingSink sink;
  std::uint32_t t = 0;
  EntityId binder = 0, stone = 0, boat = 0;
  zone.for_each_npc([&](const NpcEntity& n) {
    if (n.def->role == "binder") binder = n.id;
    if (n.def->role == "teleporter") stone = n.id;
    if (n.def->role == "ferry") boat = n.id;
  });
  REQUIRE(binder);
  REQUIRE(stone);
  REQUIRE(boat);
  const Vec3 bpos = zone.find_npc(binder)->pos;
  const EntityId p = zone.add_player(at(bpos.x, bpos.z + 3, "Traveller", 10));
  zone.tick(++t, sink);
  zone.travel_open(p, binder, sink);
  REQUIRE(sink.last<proto::TravelOptions>(p));
  CHECK(sink.last<proto::TravelOptions>(p)->options.size() == 1);
  const int saves = sink.saves;
  zone.travel_choose(p, binder, "bind", sink);
  CHECK(zone.find(p)->bind_zone == "emberhold");
  CHECK(horizontal_distance(zone.find(p)->bind_pos, zone.find(p)->pos) < 0.01f);
  CHECK(sink.saves == saves + 1);
  zone.travel_choose(p, stone, "thornwood", sink);  // out of reach of the stone
  CHECK(zone.take_transfers().empty());

  // The waystone: costs coin, then leaves for the destination's zone.
  const Vec3 spos = zone.find_npc(stone)->pos;
  const EntityId q = zone.add_player(at(spos.x + 2, spos.z + 2, "Hopper", 10));
  zone.tick(++t, sink);
  zone.find(q)->coin = 49;
  zone.travel_choose(q, stone, "thornwood", sink);
  CHECK(zone.take_transfers().empty());
  zone.find(q)->coin = 60;
  zone.travel_choose(q, stone, "thornwood", sink);
  auto moves = zone.take_transfers();
  REQUIRE(moves.size() == 1);
  CHECK(moves[0].to.zone == c.find_city("thornwood")->zone);
  CHECK(zone.find(q)->coin == 10);

  // The ferry: board, wait, then sail (paying on departure); walking off the dock misses it.
  const Vec3 fpos = zone.find_npc(boat)->pos;
  const EntityId f1 = zone.add_player(at(fpos.x + 1, fpos.z, "Sailor", 10));
  const EntityId f2 = zone.add_player(at(fpos.x - 1, fpos.z, "Lubber", 10));
  const EntityId f3 = zone.add_player(at(fpos.x, fpos.z + 1, "Dozer", 10));
  zone.tick(++t, sink);
  zone.find(f1)->coin = 100;
  zone.find(f2)->coin = 100;
  zone.find(f3)->coin = 100;
  zone.travel_choose(f1, boat, "cragmouth", sink);
  zone.travel_choose(f2, boat, "cragmouth", sink);
  zone.travel_choose(f3, boat, "cragmouth", sink);
  CHECK(zone.take_transfers().empty());
  zone.find(f2)->pos = {fpos.x - 60, 0, fpos.z};
  zone.find(f3)->stunned_until = t + 1000;  // Phase 19 (PR #13 review): stunned on the dock misses it too
  for (int i = 0; i < 45; ++i) zone.tick(++t, sink);
  moves = zone.take_transfers();
  REQUIRE(moves.size() == 1);
  CHECK(moves[0].player == f1);
  CHECK(zone.find(f1)->coin == 70);
  CHECK(zone.find(f2)->coin == 100);
  CHECK(sink.chat_count(f2, "sails without you") == 1);
  CHECK(zone.find(f3)->coin == 100);
  CHECK(sink.chat_count(f3, "sails without you") == 1);
}

TEST_CASE("a summoned pet follows its owner into the next zone", "[world][zone][pets]") {
  Zone zone(test_zone(), content(), kDt, 10);
  RecordingSink sink;
  const EntityId p = zone.add_player(at(0, 0, "Petkeeper", 20));
  zone.tick(1, sink);
  const PetDef& def = content().pets.front();
  zone.restore_pet(p, def.id, 20, 0.5f, sink);
  const PlayerEntity* pl = zone.find(p);
  REQUIRE(pl->pet != 0);
  const MobEntity* pet = zone.find_mob(pl->pet);
  REQUIRE(pet);
  CHECK(pet->pet_def == &def);
  CHECK(std::abs(pet->hp - pet->stats.max_hp / 2) <= 1);
  zone.restore_pet(p, def.id, 20, 1.0f, sink);  // never a second one
  std::size_t pets = 0;
  zone.for_each_mob([&](const MobEntity& m) { pets += m.owner == p ? 1 : 0; });
  CHECK(pets == 1);
}

TEST_CASE("a wall against the zone's edge never traps a body inside it", "[world][geom][movement]") {
  // Bounds [0, 10], a wall filling x 0..1: settling or stepping at its far side must not clamp into it.
  const CollisionMap map({}, {{0.5f, 5.0f, 0.5f, 5.0f, 0.0f}}, {});
  const Bounds b{0, 0, 10, 10};
  Terrain flat;
  Vec3 p{1.5f, 0, 5};
  for (int i = 0; i < 20; ++i) {
    p = step_position(p, MoveIntent{-1, 0, 0}, 7.0f, 0.05f, b, map, flat, 0.4f);
    CHECK_FALSE(map.overlaps(p.x, p.z, 0.4f));
  }
  // Inside the wall to begin with: walking out works.
  Vec3 q{0.25f, 0, 5};
  for (int i = 0; i < 20; ++i) q = step_position(q, MoveIntent{1, 0, 0}, 7.0f, 0.05f, b, map, flat, 0.4f);
  CHECK(q.x > 1.4f);
  CHECK_FALSE(map.overlaps(q.x, q.z, 0.4f));
  ZoneDef z = test_zone();
  z.min_x = 0;
  z.max_x = 10;
  z.min_z = 0;
  z.max_z = 10;
  z.walls.push_back({0.5f, 5.0f, 0.5f, 5.0f, 0.0f});
  Zone zone(z, content(), kDt, 11);
  const EntityId id = zone.add_player(at(0.25f, 5, "Wedged"));
  const Vec3 placed = zone.find(id)->pos;
  CHECK_FALSE(zone.collision().overlaps(placed.x, placed.z, kPlayerRadius));
}

TEST_CASE("world content checks: rooms only in dungeons, one placement per NPC", "[world][content]") {
  auto base = read_content_docs(EF_CONTENT_DIR);
  SECTION("a room selector outside a dungeon layout") {
    auto d = base;
    auto z = small_zone("roomy", "test");
    z["entries"].push_back(json::parse(R"({"id": "nowhere", "room": "entrance"})"));
    z["spawns"] = json::parse(R"([{"mob": "ember_rat", "room": "boss"}])");
    d.zones["zones"].push_back(z);
    const auto msg = world_error(d);
    CHECK_THAT(msg, Catch::Matchers::ContainsSubstring("entry 'nowhere' names a room, but the zone has no dungeon layout"));
    CHECK_THAT(msg, Catch::Matchers::ContainsSubstring("spawn for 'ember_rat' names a room"));
  }
  SECTION("two scenes placing the same NPC") {
    auto d = base;
    auto scene = json::parse(R"({"zone": "proving_flats", "npcs": [{"id": "emberhold_soulbinder", "x": 1, "z": 1}]})");
    d.zone_scenes["scenes"].push_back(scene);
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("scene places npc 'emberhold_soulbinder', which the scene of"));
  }
}

TEST_CASE("the shipped world: three hubs with services, outdoor zones in every band, travel between them", "[world][content]") {
  const Content& c = content();
  int hubs = 0;
  std::map<int, int> outdoor_by_band;  // band index -> zones
  for (const auto& z : c.zones) {
    if (z.kind == "hub") ++hubs;
    if (z.kind != "outdoor") continue;
    for (std::size_t b = 0; b < kLevelBands.size(); ++b)
      if (z.level_min >= kLevelBands[b].first && z.level_min < kLevelBands[b].second + (b + 1 == kLevelBands.size() ? 1 : 0)) {
        ++outdoor_by_band[static_cast<int>(b)];
        break;
      }
  }
  CHECK(hubs == 3);
  int outdoor = 0;
  for (const auto& [b, n] : outdoor_by_band) {
    INFO("band " << b);
    CHECK(n >= 2);
    outdoor += n;
  }
  CHECK(outdoor >= 12);
  for (const auto& city : c.cities) {
    INFO(city.id);
    const ZoneDef* z = c.find_zone(city.zone);
    REQUIRE(z);
    CHECK(z->kind == "hub");
    // Every hub has a bank, a trade board, a bind point, a waystone, vendors, and trainers for the
    // spell-using classes its races can be.
    std::set<std::string> roles;
    std::set<std::string> taught;
    for (const auto& n : c.npcs)
      if (n.zone == z->id) {
        roles.insert(n.role);
        for (const auto& cl : n.classes) taught.insert(cl);
      }
    for (const char* r : {"banker", "auctioneer", "binder", "teleporter", "vendor", "trainer"}) CHECK(roles.contains(r));
    for (const auto& race : c.races)
      if (std::find(race.cities.begin(), race.cities.end(), city.id) != race.cities.end())
        for (const auto& cl : race.allowed_classes)
          if (!c.spells_for(cl).empty()) CHECK(taught.contains(cl));
  }
  // Ferries reach the docks; every travel point is somewhere a portal spell or a ferry goes.
  std::set<std::string> reached;
  for (const auto& n : c.npcs)
    for (const auto& t : n.travel) reached.insert(t.dest);
  for (const auto& s : c.spells)
    for (const auto& e : s.effects)
      if (e.type == EffectType::Teleport) reached.insert(e.destination);
  for (const auto& t : c.travel_points) {
    INFO(t.id);
    CHECK(reached.contains(t.id));
  }
  CHECK(std::count_if(c.npcs.begin(), c.npcs.end(), [](const NpcDef& n) { return n.role == "ferry"; }) >= 2);
}

TEST_CASE("a Druid's ringwalk carries the caster to a ring in another zone", "[world][zone][spells]") {
  const AbilityDef* ring = content().find_spell("ringwalk_emberglade");
  REQUIRE(ring);
  Zone zone(test_zone(), content(), kDt, 12);
  RecordingSink sink;
  std::uint32_t t = 0;
  const EntityId d = zone.add_player(with_spells(as_class(at(0, 0, "Ringer", 30), "druid"), {"ringwalk_emberglade"}));
  zone.tick(++t, sink);
  for (int i = 0; i < 200 && zone.take_transfers().empty(); ++i) {
    if (i == 0) zone.cast_spell(d, 0, 0, sink);
    zone.tick(++t, sink);
    if (zone.find(d)->transferring) break;
  }
  REQUIRE(zone.find(d)->transferring);
}

TEST_CASE("world checks: mob levels fit their zone, and every level 1-60 has somewhere to go", "[world][content]") {
  auto base = read_content_docs(EF_CONTENT_DIR);
  SECTION("a level 60 boss camped in a starter zone") {
    auto d = base;
    for (auto& z : d.zones["zones"])
      if (z["id"] == "emberglade") z["spawns"].push_back(json::parse(R"({"mob": "the_emberwyrm", "x": 0, "z": 0, "count": 1})"));
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("mob 'the_emberwyrm' (level 60) is outside the zone's levels"));
  }
  SECTION("a gap at the top of the level range") {
    auto d = base;
    for (auto& z : d.zones["zones"])
      if (z["id"] == "stormcrown_peaks" || z["id"] == "emberwyrm_lair") {
        z["levels"]["max"] = 57;
        if (z["id"] == "emberwyrm_lair") z["levels"]["min"] = 55;
        json kept = json::array();
        for (const auto& sp : z["spawns"])
          if (sp.contains("mob") && sp["mob"].get<std::string>().find("storm") == std::string::npos && sp["mob"] != "the_emberwyrm" &&
              sp["mob"] != "emberwyrm_brood" && sp["mob"] != "lair_drake" && sp["mob"] != "wyrm_cultist")
            kept.push_back(sp);
        z["spawns"] = kept;
      }
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("covers level 59"));
  }
}

TEST_CASE("mob support specials cast friendly spells; raid zones parse their flag", "[world][content][raid]") {
  auto base = read_content_docs(EF_CONTENT_DIR);
  // The shipped content: support specials exist, cast friendly spells, and the raid dungeons are flagged.
  const Content c = parse_content(base);
  int supports = 0;
  for (const auto& m : c.mobs)
    for (const auto& s : m.specials)
      if (s.type == MobSpecialType::Support) {
        ++supports;
        const AbilityDef* a = c.find_mob_spell(s.effect);
        REQUIRE(a);
        CHECK(a->target == TargetType::Friendly);
      }
  CHECK(supports >= 4);
  CHECK(c.find_zone("emberwyrm_lair")->raid);
  CHECK(c.find_zone("obsidian_citadel")->raid);
  CHECK_FALSE(c.find_zone("emberglade")->raid);
  auto with_special = [&](const json& special) {
    auto d = base;
    for (auto& m : d.mobs["mobs"])
      if (m["id"] == "ashen_acolyte") m["specials"] = json::array({special});
    return world_error(d);
  };
  SECTION("support naming an enemy spell") {
    CHECK_THAT(with_special(json::parse(R"({"type": "support", "effect": "firebolt_30", "every": 10, "range": 20})")),
               Catch::Matchers::ContainsSubstring("support casts a friendly mob spell"));
  }
  SECTION("a cast naming a friendly spell") {
    CHECK_THAT(with_special(json::parse(R"({"type": "cast", "effect": "mend_30", "every": 10, "range": 20})")),
               Catch::Matchers::ContainsSubstring("proc, cast and aoe cast enemy mob spells"));
  }
  SECTION("support without a range, or healing at full health") {
    CHECK_THAT(with_special(json::parse(R"({"type": "support", "effect": "mend_30", "every": 10})")),
               Catch::Matchers::ContainsSubstring("support needs a range"));
    CHECK_THAT(with_special(json::parse(R"({"type": "support", "effect": "mend_30", "every": 10, "range": 20, "below": 1.0})")),
               Catch::Matchers::ContainsSubstring("support 'below'"));
  }
  SECTION("a friendly mob spell that does harm") {
    auto d = base;
    for (auto& s : d.mob_spells["spells"])
      if (s["id"] == "mend_30") s["effects"] = json::parse(R"([{"type": "damage", "base": 50}])");
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("friendly mob spells only heal, heal over time or buff"));
  }
  SECTION("an enemy mob spell that heals") {
    auto d = base;
    for (auto& s : d.mob_spells["spells"])
      if (s["id"] == "firebolt_30") s["effects"] = json::parse(R"([{"type": "heal", "base": 50}])");
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("mob spells only damage"));
  }
  SECTION("a binder inside a raid dungeon") {
    auto d = base;
    std::set<std::string> hubs;  // a hub's scene places its own NPCs (and so their zone)
    for (const auto& z : d.zones["zones"])
      if (z.value("kind", "") == "hub") hubs.insert(z.value("id", ""));
    for (auto& n : d.npcs["npcs"])
      if (n.value("role", "") == "binder" && !hubs.contains(n.value("zone", ""))) {
        n["zone"] = "emberwyrm_lair";
        break;
      }
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("nobody may bind in a raid dungeon"));
  }
  SECTION("a lockout longer than two weeks") {
    auto d = base;
    d.social["raid"]["lockout_hours"] = 400;
    CHECK_THAT(world_error(d), Catch::Matchers::ContainsSubstring("social.raid.lockout_hours must be 0..336"));
  }
}

// Phase 19 (audit M14): start and goal further apart than one search window (160 cells) used to fail
// outright. The search now returns the part of the way its window covers, heading for the goal.
TEST_CASE("nav grid: a far goal gives a path that heads toward it", "[world][nav][audit]") {
  const CollisionMap map({}, {{0, 100, 1, 10, 0}}, {});  // something to avoid, far off the route
  NavGrid nav;
  nav.build({-300, -50, 300, 150}, 1.0f, map, 0.5f);
  REQUIRE_FALSE(nav.empty());
  std::vector<Vec3> path;
  REQUIRE(nav.find_path({-280, 0, 0}, {280, 0, 0}, path));
  REQUIRE_FALSE(path.empty());
  CHECK(path.back().x > -280.0f + 30.0f);  // a good way toward the goal
  Vec3 at{-280, 0, 0};
  for (const auto& w : path) {
    CHECK(nav.line_walkable(at, w));
    at = w;
  }
}

TEST_CASE("roads: a walker is on one within half its width; one point is a plaza", "[world][geom][roads]") {
  Road street;
  street.points = {0, 0, 40, 0, 40, 30};
  street.half_width = 3.5f;
  street.finish();
  Road plaza;
  plaza.points = {-50, -50};
  plaza.half_width = 10.0f;
  plaza.finish();
  const std::vector<Road> roads{street, plaza};
  CHECK(on_road(roads, 20, 0));
  CHECK(on_road(roads, 20, 3.4f));
  CHECK_FALSE(on_road(roads, 20, 3.6f));
  CHECK(on_road(roads, -3.0f, 1.0f));  // past an end, the road rounds off
  CHECK_FALSE(on_road(roads, -3.0f, 2.0f));
  CHECK(on_road(roads, 42, 15));  // the second leg
  CHECK_FALSE(on_road(roads, 20, 20));  // inside the bend's box, off both legs
  CHECK(on_road(roads, -50, -41));
  CHECK(on_road(roads, -43, -43));        // 9.9 m from its middle
  CHECK_FALSE(on_road(roads, -42, -42));  // 11.3 m: the plaza is round
  CHECK_FALSE(on_road({}, 0, 0));
  Road none;  // no points: nowhere
  none.finish();
  CHECK_FALSE(none.covers(0, 0));
}

// Phase 33: zones with roads hash them (walkers are faster on them); the client pins the same numbers
// (client/tests/test_runner.gd _test_roads_speed), so the two sides read the roads alike.
TEST_CASE("shipped roads: layout hashes pinned for the client", "[world][roads][content]") {
  const std::vector<std::pair<std::string, std::uint32_t>> pinned = {
      {"emberhold", 1011607569u}, {"thornwood", 3783393319u}, {"cragmouth", 2381766171u}, {"emberglade", 1654745890u}};
  for (const auto& [id, hash] : pinned) {
    const ZoneDef* z = content().find_zone(id);
    REQUIRE(z != nullptr);
    CHECK_FALSE(z->roads.empty());
    INFO(id << " layout hash " << z->layout_hash);
    CHECK(z->layout_hash == hash);
  }
}
