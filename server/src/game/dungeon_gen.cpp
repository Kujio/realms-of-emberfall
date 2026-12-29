#include "game/dungeon_gen.hpp"

#include <algorithm>
#include <cmath>

namespace ef::game {

namespace {

constexpr int kDx[4] = {0, 1, 0, -1};
constexpr int kDz[4] = {-1, 0, 1, 0};

// A carved corridor leg, inclusive and with x0 <= x1, z0 <= z1.
struct Leg {
  int x0, z0, x1, z1;
  bool holds(int x, int z) const { return x >= x0 && x <= x1 && z >= z0 && z <= z1; }
};

// The wall tile k cells along side s of room r (just outside it).
void wall_tile(const DungeonRoom& r, int s, int k, int& x, int& z) {
  switch (s) {
    case 0: x = r.x + k; z = r.z - 1; break;
    case 1: x = r.x + r.w; z = r.z + k; break;
    case 2: x = r.x + k; z = r.z + r.h; break;
    default: x = r.x - 1; z = r.z + k; break;
  }
}

// Phase 30: alcoves, columns and the dais. Alcoves and columns each draw from their own stream of the
// seed, so the rooms and corridors stay as they were and one setting never moves the other's pieces.
// The client's copy (dungeon_gen.gd furnish) must match line for line.
void furnish(DungeonLayout& d, const DungeonParams& p, const std::vector<Leg>& legs) {
  if (p.columns <= 0 && p.alcoves <= 0 && !p.dais) return;
  XorShift32 rng(p.seed ^ 0x5BD1E995u);
  TileGrid& t = d.tiles;
  const int rooms = static_cast<int>(d.rooms.size());
  // Alcoves: at most one per wall, a cell deep, away from the room's corners, with solid wall on both
  // hands and behind (so it never opens into anything), each with a statue half a metre past its middle.
  std::vector<int> spots;
  for (int i = 0; i < rooms; ++i) {
    const DungeonRoom& r = d.rooms[static_cast<std::size_t>(i)];
    for (int s = 0; s < 4; ++s) {
      const int roll = rng.below(100);
      const int len = s % 2 == 0 ? r.w : r.h;
      const int lx = s % 2 == 0 ? 1 : 0;  // along the wall
      const int lz = 1 - lx;
      spots.clear();
      for (int k = 1; k + 1 < len; ++k) {
        int x = 0;
        int z = 0;
        wall_tile(r, s, k, x, z);
        if (x < 1 || z < 1 || x > t.w - 2 || z > t.h - 2) continue;
        bool ok = true;
        for (int b = 0; b <= 1 && ok; ++b)
          for (int l = -1; l <= 1 && ok; ++l) ok = t.solid_cell(x + kDx[s] * b + lx * l, z + kDz[s] * b + lz * l);
        if (ok) spots.push_back(k);
      }
      if (spots.empty()) continue;
      const int pick = rng.below(static_cast<int>(spots.size()));
      if (roll >= p.alcoves) continue;
      int x = 0;
      int z = 0;
      wall_tile(r, s, spots[static_cast<std::size_t>(pick)], x, z);
      t.solid[static_cast<std::size_t>(z) * static_cast<std::size_t>(t.w) + static_cast<std::size_t>(x)] = 0;
      d.pillars.push_back({8 * x + 4 + kDx[s], 8 * z + 4 + kDz[s], i, DungeonPillar::kStatue, s});
    }
  }
  // Columns: four in a room at least seven cells each way, set symmetrically two cells in from its middle
  // on each axis or, where a corridor runs there, further out (never against the wall). The boss room is
  // always tried when columns are on at all, even at its smallest (six cells, sector 8), from one cell in;
  // it goes without only where a corridor crosses every spot.
  XorShift32 crng(p.seed ^ 0x27D4EB2Fu);
  for (int i = 0; i < rooms; ++i) {
    const DungeonRoom& r = d.rooms[static_cast<std::size_t>(i)];
    const int roll = crng.below(100);
    if (p.columns <= 0 || (i != d.boss && roll >= p.columns)) continue;
    const auto clear = [&](int x, int z) {
      if (t.solid_cell(x, z)) return false;
      for (const Leg& l : legs)
        if (l.holds(x, z)) return false;
      return true;
    };
    bool placed = false;
    const int least = i == d.boss ? 1 : 0;
    for (int a = std::max(least, (r.w - 1) / 2 - 2); a >= 1 && !placed; --a)
      for (int b = std::max(least, (r.h - 1) / 2 - 2); b >= 1 && !placed; --b) {
        const int xs[2] = {r.x + a, r.x + r.w - 1 - a};
        const int zs[2] = {r.z + b, r.z + r.h - 1 - b};
        if (!clear(xs[0], zs[0]) || !clear(xs[1], zs[0]) || !clear(xs[0], zs[1]) || !clear(xs[1], zs[1])) continue;
        for (int zi = 0; zi < 2; ++zi)
          for (int xi = 0; xi < 2; ++xi) d.pillars.push_back({8 * xs[xi] + 4, 8 * zs[zi] + 4, i, DungeonPillar::kColumn, 0});
        placed = true;
      }
  }
  // The dais: three cells across (a cell and a half in radius) in the boss room's middle, its last quarter
  // cell a slope.
  if (p.dais) {
    const DungeonRoom& r = d.rooms[static_cast<std::size_t>(d.boss)];
    d.has_dais = true;
    d.dais = {8 * r.x + 4 * r.w, 8 * r.z + 4 * r.h, 12, 2};
  }
}

}  // namespace

std::string check_dungeon_params(const DungeonParams& p) {
  if (p.rooms < 2 || p.rooms > 64) return "rooms must be 2..64";
  if (!(p.cell >= 1.0f && p.cell <= 16.0f)) return "cell must be 1..16";
  if (p.sector < 8 || p.sector > 32) return "sector must be 8..32";
  if (p.min_room < 3 || p.max_room < p.min_room || p.max_room > p.sector - 2) return "room sizes must satisfy 3 <= min_room <= max_room <= sector - 2";
  if (p.corridor < 1 || p.corridor > p.min_room) return "corridor must be 1..min_room";
  if (p.columns < 0 || p.columns > 100) return "columns must be 0..100 (percent)";
  if (p.alcoves < 0 || p.alcoves > 100) return "alcoves must be 0..100 (percent)";
  return {};
}

Vec3 DungeonLayout::room_center(int i) const {
  const auto& r = rooms.at(static_cast<std::size_t>(i));
  return {tiles.origin_x + (static_cast<float>(r.x) + static_cast<float>(r.w) * 0.5f) * tiles.cell, 0.0f,
          tiles.origin_z + (static_cast<float>(r.z) + static_cast<float>(r.h) * 0.5f) * tiles.cell};
}

float DungeonLayout::room_radius(int i) const {
  const auto& r = rooms.at(static_cast<std::size_t>(i));
  return std::max(0.0f, (static_cast<float>(std::min(r.w, r.h)) * 0.5f - 1.0f) * tiles.cell);
}

DungeonLayout generate_dungeon(const DungeonParams& p) {
  DungeonLayout d;
  if (!check_dungeon_params(p).empty()) return d;
  XorShift32 rng(p.seed);
  int g = 1;
  while (g * g < p.rooms) ++g;
  g += 1;  // room to branch
  const int S = p.sector;

  // Grow a tree of sectors from the bottom middle: each step attaches a free neighbour of a placed one.
  std::vector<int> owner(static_cast<std::size_t>(g * g), -1);  // sector -> room index
  struct Placed {
    int sx, sz;
  };
  std::vector<Placed> placed;
  const int start_x = g / 2;
  const int start_z = g - 1;
  placed.push_back({start_x, start_z});
  owner[static_cast<std::size_t>(start_z) * static_cast<std::size_t>(g) + static_cast<std::size_t>(start_x)] = 0;
  d.rooms.push_back({0, 0, 1, 1, 0, -1});
  struct Cand {
    int from, sx, sz;
  };
  std::vector<Cand> cands;
  while (static_cast<int>(placed.size()) < p.rooms) {
    cands.clear();
    for (int i = 0; i < static_cast<int>(placed.size()); ++i)
      for (int k = 0; k < 4; ++k) {
        const int nx = placed[static_cast<std::size_t>(i)].sx + kDx[k];
        const int nz = placed[static_cast<std::size_t>(i)].sz + kDz[k];
        if (nx < 0 || nz < 0 || nx >= g || nz >= g) continue;
        if (owner[static_cast<std::size_t>(nz) * static_cast<std::size_t>(g) + static_cast<std::size_t>(nx)] >= 0) continue;
        cands.push_back({i, nx, nz});
      }
    if (cands.empty()) break;  // cannot happen with g*g > rooms, but never loop forever
    const Cand c = cands[static_cast<std::size_t>(rng.below(static_cast<int>(cands.size())))];
    owner[static_cast<std::size_t>(c.sz) * static_cast<std::size_t>(g) + static_cast<std::size_t>(c.sx)] = static_cast<int>(placed.size());
    placed.push_back({c.sx, c.sz});
    d.rooms.push_back({0, 0, 1, 1, d.rooms[static_cast<std::size_t>(c.from)].depth + 1, c.from});
  }
  // The boss room: the deepest (first on ties), and it fills its sector.
  for (int i = 1; i < static_cast<int>(d.rooms.size()); ++i)
    if (d.rooms[static_cast<std::size_t>(i)].depth > d.rooms[static_cast<std::size_t>(d.boss)].depth) d.boss = i;
  if (p.vault) {
    // Phase 76: a room behind the boss room: that is the deepest dead end with a free sector beside it, then.
    const int rooms = static_cast<int>(d.rooms.size());
    std::vector<Cand> best;
    for (int i = 1; i < rooms; ++i) {
      const bool dead_end = std::none_of(d.rooms.begin(), d.rooms.end(), [&](const DungeonRoom& r) { return r.parent == i; });
      if (!dead_end || (!best.empty() && d.rooms[static_cast<std::size_t>(i)].depth <= d.rooms[static_cast<std::size_t>(best.front().from)].depth)) continue;
      cands.clear();
      for (int k = 0; k < 4; ++k) {
        const int nx = placed[static_cast<std::size_t>(i)].sx + kDx[k];
        const int nz = placed[static_cast<std::size_t>(i)].sz + kDz[k];
        if (nx < 0 || nz < 0 || nx >= g || nz >= g) continue;
        if (owner[static_cast<std::size_t>(nz) * static_cast<std::size_t>(g) + static_cast<std::size_t>(nx)] < 0) cands.push_back({i, nx, nz});
      }
      if (!cands.empty()) best = cands;
    }
    if (!best.empty()) {
      const Cand c = best[static_cast<std::size_t>(rng.below(static_cast<int>(best.size())))];
      d.boss = c.from;
      d.vault = rooms;
      placed.push_back({c.sx, c.sz});
      d.rooms.push_back({0, 0, 1, 1, d.rooms[static_cast<std::size_t>(c.from)].depth + 1, c.from});
    }
  }
  const int span = p.max_room - p.min_room + 1;
  for (int i = 0; i < static_cast<int>(d.rooms.size()); ++i) {
    auto& r = d.rooms[static_cast<std::size_t>(i)];
    const int ox = placed[static_cast<std::size_t>(i)].sx * S;
    const int oz = placed[static_cast<std::size_t>(i)].sz * S;
    if (i == d.boss) {
      r.w = S - 2;
      r.h = S - 2;
      r.x = ox + 1;
      r.z = oz + 1;
      continue;
    }
    r.w = i == d.vault ? std::min(p.max_room, p.min_room + 1) : p.min_room + rng.below(span);
    r.h = i == d.vault ? r.w : p.min_room + rng.below(span);
    r.x = ox + 1 + rng.below(S - 2 - r.w + 1);
    r.z = oz + 1 + rng.below(S - 2 - r.h + 1);
  }

  TileGrid& t = d.tiles;
  t.w = g * S;
  t.h = g * S;
  t.cell = p.cell;
  t.origin_x = -static_cast<float>(t.w) * p.cell * 0.5f;
  t.origin_z = -static_cast<float>(t.h) * p.cell * 0.5f;
  t.solid.assign(static_cast<std::size_t>(t.w) * static_cast<std::size_t>(t.h), 1);
  std::vector<Leg> legs;
  auto carve = [&](int x0, int z0, int x1, int z1) {
    if (x0 > x1) std::swap(x0, x1);
    if (z0 > z1) std::swap(z0, z1);
    for (int z = std::max(1, z0); z <= std::min(t.h - 2, z1); ++z)
      for (int x = std::max(1, x0); x <= std::min(t.w - 2, x1); ++x)
        t.solid[static_cast<std::size_t>(z) * static_cast<std::size_t>(t.w) + static_cast<std::size_t>(x)] = 0;
  };
  for (const auto& r : d.rooms) carve(r.x, r.z, r.x + r.w - 1, r.z + r.h - 1);
  // Corridors: an L from the parent's centre to the child's, horizontal or vertical leg first.
  const int cw = p.corridor;
  for (int i = 1; i < static_cast<int>(d.rooms.size()); ++i) {
    const auto& a = d.rooms[static_cast<std::size_t>(d.rooms[static_cast<std::size_t>(i)].parent)];
    const auto& b = d.rooms[static_cast<std::size_t>(i)];
    const int ax = a.x + a.w / 2;
    const int az = a.z + a.h / 2;
    const int bx = b.x + b.w / 2;
    const int bz = b.z + b.h / 2;
    const auto leg = [&](int x0, int z0, int x1, int z1) {
      carve(x0, z0, x1, z1);
      legs.push_back({std::min(x0, x1), std::min(z0, z1), std::max(x0, x1), std::max(z0, z1)});
    };
    if (rng.below(2) == 0) {
      leg(ax, az, bx, az + cw - 1);
      leg(bx, az, bx + cw - 1, bz);
    } else {
      leg(ax, az, ax + cw - 1, bz);
      leg(ax, bz, bx, bz + cw - 1);
    }
  }
  furnish(d, p, legs);
  return d;
}

std::vector<DungeonDoor> dungeon_doors(const DungeonLayout& d) {
  std::vector<DungeonDoor> out;
  if (d.rooms.empty()) return out;
  const DungeonRoom& boss = d.rooms[static_cast<std::size_t>(d.boss)];
  // A corridor leaves by the wall its other room lies beyond (rooms joined to it are in the sectors beside its own).
  const auto way = [&](int other, bool vault) {
    if (other < 0 || other >= static_cast<int>(d.rooms.size())) return;
    const DungeonRoom& r = d.rooms[static_cast<std::size_t>(other)];
    const int side = r.x >= boss.x + boss.w ? 1 : r.x + r.w <= boss.x ? 3 : r.z >= boss.z + boss.h ? 2 : 0;
    const int len = side % 2 == 0 ? boss.w : boss.h;
    int k = 0;
    while (k < len) {
      int n = 0;
      int x = 0;
      int z = 0;
      for (; k + n < len; ++n) {
        wall_tile(boss, side, k + n, x, z);
        if (d.tiles.solid_cell(x, z)) break;
      }
      // (An alcove is an opening too, a cell wide with a statue in it.)
      wall_tile(boss, side, k, x, z);
      const bool alcove = n == 1 && std::any_of(d.pillars.begin(), d.pillars.end(), [&](const DungeonPillar& p) { return p.kind == DungeonPillar::kStatue && p.u / 8 == x && p.v / 8 == z; });
      if (n > 0 && !alcove) {
        out.push_back({side, (side % 2 == 0 ? boss.x : boss.z) + k, n, vault});
        return;
      }
      k += n + 1;
    }
  };
  way(boss.parent, false);
  way(d.vault, true);
  return out;
}

WallBox dungeon_door_box(const DungeonLayout& d, const DungeonDoor& door) {
  const DungeonRoom& r = d.rooms[static_cast<std::size_t>(d.boss)];
  const float cell = d.tiles.cell;
  const float mid = static_cast<float>(door.start) + static_cast<float>(door.cells) * 0.5f;
  const float half = static_cast<float>(door.cells) * 0.5f * cell;
  const float thick = cell * 0.0625f;  // half of it: a quarter of a metre at 4 m cells, all of it in the corridor's mouth
  WallBox b;
  if (door.side % 2 == 0) {
    b.x = d.tiles.origin_x + mid * cell;
    b.z = d.tiles.origin_z + static_cast<float>(door.side == 0 ? r.z : r.z + r.h) * cell + (door.side == 0 ? -thick : thick);
    b.hx = half;
    b.hz = thick;
  } else {
    b.x = d.tiles.origin_x + static_cast<float>(door.side == 3 ? r.x : r.x + r.w) * cell + (door.side == 3 ? -thick : thick);
    b.z = d.tiles.origin_z + mid * cell;
    b.hx = thick;
    b.hz = half;
  }
  return b;
}

std::uint32_t dungeon_hash(const DungeonLayout& d) {
  LayoutHash h;
  h.add(d.tiles.w);
  h.add(d.tiles.h);
  for (std::uint8_t c : d.tiles.solid) h.add(c);
  h.add(static_cast<std::int64_t>(d.rooms.size()));
  for (const auto& r : d.rooms) {
    h.add(r.x);
    h.add(r.z);
    h.add(r.w);
    h.add(r.h);
    h.add(r.depth);
    h.add(r.parent);
  }
  h.add(d.boss);
  if (d.vault >= 0) h.add(d.vault);  // Phase 76 (likewise only where there is one)
  // Phase 30: only a furnished layout hashes its furnishing, so the plain layouts keep their hashes.
  if (!d.pillars.empty() || d.has_dais) {
    h.add(static_cast<std::int64_t>(d.pillars.size()));
    for (const auto& pl : d.pillars) {
      h.add(pl.u);
      h.add(pl.v);
      h.add(pl.room);
      h.add(static_cast<int>(pl.kind));
      h.add(pl.side);
    }
    h.add(d.has_dais ? 1 : 0);
    if (d.has_dais) {
      h.add(d.dais.u);
      h.add(d.dais.v);
      h.add(d.dais.radius);
      h.add(d.dais.rim);
    }
  }
  return h.value();
}

}  // namespace ef::game
