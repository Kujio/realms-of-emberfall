#include "game/world_geom.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ef::game {

namespace {

constexpr float kEps = 1e-4f;
constexpr int kMaxBuckets = 512;  // per axis

void box_local(const WallBox& b, float x, float z, float& lx, float& lz) {
  const float c = std::cos(b.yaw);
  const float s = std::sin(b.yaw);
  const float dx = x - b.x;
  const float dz = z - b.z;
  lx = dx * c - dz * s;
  lz = dx * s + dz * c;
}

void box_world(const WallBox& b, float lx, float lz, float& x, float& z) {
  const float c = std::cos(b.yaw);
  const float s = std::sin(b.yaw);
  x = b.x + lx * c + lz * s;
  z = b.z - lx * s + lz * c;
}

float box_reach(const WallBox& b) { return std::sqrt(b.hx * b.hx + b.hz * b.hz); }

// Segment (in the box's frame) against an axis-aligned box: slab test.
bool segment_hits_aabb(float ax, float az, float bx, float bz, float hx, float hz) {
  float t0 = 0.0f;
  float t1 = 1.0f;
  const float d[2] = {bx - ax, bz - az};
  const float o[2] = {ax, az};
  const float h[2] = {hx, hz};
  for (int i = 0; i < 2; ++i) {
    if (std::fabs(d[i]) < 1e-9f) {
      if (o[i] < -h[i] || o[i] > h[i]) return false;
      continue;
    }
    float ta = (-h[i] - o[i]) / d[i];
    float tb = (h[i] - o[i]) / d[i];
    if (ta > tb) std::swap(ta, tb);
    t0 = std::max(t0, ta);
    t1 = std::min(t1, tb);
    if (t0 > t1) return false;
  }
  return true;
}

}  // namespace

float Terrain::ground(float x, float z) const {
  float y = base;
  for (const auto& h : hills) {
    const float dx = x - h.x;
    const float dz = z - h.z;
    const float r2 = h.radius * h.radius;
    const float d2 = dx * dx + dz * dz;
    if (d2 >= r2) continue;
    const float t = 1.0f - d2 / r2;
    y += h.height * t * t;
  }
  for (const auto& r : rivers) y = r.carve(y, x, z);
  return y;
}

float Dais::lift(float px, float pz) const {
  const float dx = px - x;
  const float dz = pz - z;
  const float d2 = dx * dx + dz * dz;
  if (!(d2 < radius * radius)) return 0.0f;
  return rise * std::min(1.0f, (radius - std::sqrt(d2)) / rim);
}

float Terrain::height(float x, float z) const {
  float y = ground(x, z);
  float lift = 0.0f;
  for (const auto& d : daises) lift = std::max(lift, d.lift(x, z));
  y += lift;
  for (const auto& b : bridges)
    if (b.spans(x, z)) y = std::max(y, b.deck);
  return y;
}

void River::finish() {
  const float reach = width * 0.5f + bank;
  min_x = min_z = 1e30f;
  max_x = max_z = -1e30f;
  for (std::size_t i = 0; i + 1 < points.size(); i += 2) {
    min_x = std::min(min_x, points[i] - reach);
    max_x = std::max(max_x, points[i] + reach);
    min_z = std::min(min_z, points[i + 1] - reach);
    max_z = std::max(max_z, points[i + 1] + reach);
  }
}

void Road::finish() {
  min_x = min_z = 1e30f;
  max_x = max_z = -1e30f;
  for (std::size_t i = 0; i + 1 < points.size(); i += 2) {
    min_x = std::min(min_x, points[i] - half_width);
    max_x = std::max(max_x, points[i] + half_width);
    min_z = std::min(min_z, points[i + 1] - half_width);
    max_z = std::max(max_z, points[i + 1] + half_width);
  }
}

bool Road::covers(float x, float z) const {
  if (points.size() < 2 || x < min_x || x > max_x || z < min_z || z > max_z) return false;
  const float hh = half_width * half_width;
  if (points.size() < 4) {  // a plaza
    const float ex = points[0] - x, ez = points[1] - z;
    return ex * ex + ez * ez <= hh;
  }
  for (std::size_t i = 0; i + 3 < points.size(); i += 2) {
    const float ax = points[i], az = points[i + 1];
    const float dx = points[i + 2] - ax, dz = points[i + 3] - az;
    const float ll = dx * dx + dz * dz;
    float t = ll > 0.0f ? ((x - ax) * dx + (z - az) * dz) / ll : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    const float ex = ax + dx * t - x, ez = az + dz * t - z;
    if (ex * ex + ez * ez <= hh) return true;
  }
  return false;
}

bool on_road(const std::vector<Road>& roads, float x, float z) {
  return std::any_of(roads.begin(), roads.end(), [&](const Road& r) { return r.covers(x, z); });
}

float River::distance(float x, float z) const {
  if (x < min_x || x > max_x || z < min_z || z > max_z) return 1e30f;
  float best = 1e30f;
  for (std::size_t i = 0; i + 3 < points.size(); i += 2) {
    const float ax = points[i], az = points[i + 1];
    const float dx = points[i + 2] - ax, dz = points[i + 3] - az;
    const float ll = dx * dx + dz * dz;
    float t = ll > 0.0f ? ((x - ax) * dx + (z - az) * dz) / ll : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    const float ex = ax + dx * t - x, ez = az + dz * t - z;
    best = std::min(best, ex * ex + ez * ez);
  }
  return std::sqrt(best);
}

float River::carve(float ground, float x, float z) const {
  const float half = width * 0.5f;
  const float d = distance(x, z);
  if (d >= half + bank) return ground;
  if (d <= half) {
    const float u = d / half;  // the bed: level - depth in the middle, level at the water's edge
    return std::min(ground, level - depth * (1.0f - u * u));
  }
  const float t = (d - half) / bank;  // the bank: from the water's edge up to the ground's own height
  const float s = t * t * (3.0f - 2.0f * t);
  return std::min(ground, level + (ground - level) * s);
}

bool Bridge::spans(float px, float pz) const {
  const float c = std::cos(yaw), s = std::sin(yaw);
  const float dx = px - x, dz = pz - z;
  const float across = dx * c - dz * s;  // along local +X
  const float along = dx * s + dz * c;   // along local +Z
  return std::fabs(along) <= length * 0.5f && std::fabs(across) <= width * 0.5f;
}

bool TileGrid::solid_cell(int ix, int iz) const {
  if (ix < 0 || iz < 0 || ix >= w || iz >= h) return true;
  return solid[static_cast<std::size_t>(iz) * static_cast<std::size_t>(w) + static_cast<std::size_t>(ix)] != 0;
}

int TileGrid::cell_x(float x) const { return static_cast<int>(std::floor((x - origin_x) / cell)); }
int TileGrid::cell_z(float z) const { return static_cast<int>(std::floor((z - origin_z) / cell)); }

bool push_out_circle(float& x, float& z, float radius, const Obstacle& o) {
  const float dx = x - o.x;
  const float dz = z - o.z;
  const float need = o.radius + radius;
  const float d2 = dx * dx + dz * dz;
  if (d2 >= need * need) return false;
  const float d = std::sqrt(d2);
  if (d < kEps) {
    x = o.x + need;  // dead centre: out along +x
    return true;
  }
  x = o.x + dx / d * need;
  z = o.z + dz / d * need;
  return true;
}

bool push_out_box(float& x, float& z, float radius, const WallBox& b) {
  float lx = 0.0f;
  float lz = 0.0f;
  box_local(b, x, z, lx, lz);
  const float cx = std::clamp(lx, -b.hx, b.hx);
  const float cz = std::clamp(lz, -b.hz, b.hz);
  const float dx = lx - cx;
  const float dz = lz - cz;
  const float d2 = dx * dx + dz * dz;
  if (d2 >= radius * radius) return false;
  if (d2 > kEps * kEps) {
    const float d = std::sqrt(d2);
    lx = cx + dx / d * radius;
    lz = cz + dz / d * radius;
  } else {
    // The centre is inside the box: leave by the nearest face.
    const float px = b.hx - std::fabs(lx);
    const float pz = b.hz - std::fabs(lz);
    if (px < pz) lx = (lx < 0.0f ? -1.0f : 1.0f) * (b.hx + radius);
    else lz = (lz < 0.0f ? -1.0f : 1.0f) * (b.hz + radius);
  }
  box_world(b, lx, lz, x, z);
  return true;
}

CollisionMap::CollisionMap(std::vector<Obstacle> circles, std::vector<WallBox> boxes, TileGrid tiles)
    : circles_(std::move(circles)), boxes_(std::move(boxes)), tiles_(std::move(tiles)) {
  const std::size_t n = circles_.size() + boxes_.size();
  stamp_.assign(n, 0);
  if (n == 0) return;
  float x0 = 1e30f, z0 = 1e30f, x1 = -1e30f, z1 = -1e30f;
  auto grow = [&](float x, float z, float r) {
    x0 = std::min(x0, x - r);
    z0 = std::min(z0, z - r);
    x1 = std::max(x1, x + r);
    z1 = std::max(z1, z + r);
  };
  for (const auto& c : circles_) grow(c.x, c.z, c.radius);
  for (const auto& b : boxes_) grow(b.x, b.z, box_reach(b));
  bx0_ = x0;
  bz0_ = z0;
  bucket_ = std::max(16.0f, std::max(x1 - x0, z1 - z0) / static_cast<float>(kMaxBuckets));
  bw_ = std::max(1, static_cast<int>(std::ceil((x1 - x0) / bucket_)) + 1);
  bh_ = std::max(1, static_cast<int>(std::ceil((z1 - z0) / bucket_)) + 1);
  buckets_.assign(static_cast<std::size_t>(bw_) * static_cast<std::size_t>(bh_), {});
  auto insert = [&](std::uint32_t idx, float x, float z, float r) {
    const int ix0 = static_cast<int>(std::floor((x - r - bx0_) / bucket_));
    const int iz0 = static_cast<int>(std::floor((z - r - bz0_) / bucket_));
    const int ix1 = static_cast<int>(std::floor((x + r - bx0_) / bucket_));
    const int iz1 = static_cast<int>(std::floor((z + r - bz0_) / bucket_));
    if ((ix1 - ix0 + 1) * (iz1 - iz0 + 1) > 64) {
      unbucketed_.push_back(idx);
      return;
    }
    for (int iz = std::max(0, iz0); iz <= std::min(bh_ - 1, iz1); ++iz)
      for (int ix = std::max(0, ix0); ix <= std::min(bw_ - 1, ix1); ++ix)
        buckets_[static_cast<std::size_t>(iz) * static_cast<std::size_t>(bw_) + static_cast<std::size_t>(ix)].push_back(idx);
  };
  for (std::size_t i = 0; i < circles_.size(); ++i) insert(static_cast<std::uint32_t>(i), circles_[i].x, circles_[i].z, circles_[i].radius);
  for (std::size_t i = 0; i < boxes_.size(); ++i)
    insert(static_cast<std::uint32_t>(circles_.size() + i), boxes_[i].x, boxes_[i].z, box_reach(boxes_[i]));
}

void CollisionMap::candidates(float x, float z, float reach) const {
  scratch_.clear();
  if (circles_.empty() && boxes_.empty()) return;
  if (++stamp_gen_ == 0) {
    std::fill(stamp_.begin(), stamp_.end(), 0);
    stamp_gen_ = 1;
  }
  auto take = [&](std::uint32_t idx) {
    if (stamp_[idx] == stamp_gen_) return;
    stamp_[idx] = stamp_gen_;
    scratch_.push_back(idx);
  };
  for (std::uint32_t idx : unbucketed_) take(idx);
  const int ix0 = std::max(0, static_cast<int>(std::floor((x - reach - bx0_) / bucket_)));
  const int iz0 = std::max(0, static_cast<int>(std::floor((z - reach - bz0_) / bucket_)));
  const int ix1 = std::min(bw_ - 1, static_cast<int>(std::floor((x + reach - bx0_) / bucket_)));
  const int iz1 = std::min(bh_ - 1, static_cast<int>(std::floor((z + reach - bz0_) / bucket_)));
  for (int iz = iz0; iz <= iz1; ++iz)
    for (int ix = ix0; ix <= ix1; ++ix)
      for (std::uint32_t idx : buckets_[static_cast<std::size_t>(iz) * static_cast<std::size_t>(bw_) + static_cast<std::size_t>(ix)]) take(idx);
  // Same order as the client, which simply walks every shape: circles, then boxes, by index.
  std::sort(scratch_.begin(), scratch_.end());
}

Vec3 CollisionMap::resolve(Vec3 p, float radius) const {
  if (empty() || !std::isfinite(p.x) || !std::isfinite(p.z)) return p;
  const std::uint32_t nc = static_cast<std::uint32_t>(circles_.size());
  for (int pass = 0; pass < 2; ++pass) {
    candidates(p.x, p.z, radius + 2.0f);
    for (std::uint32_t idx : scratch_) {
      if (idx < nc) push_out_circle(p.x, p.z, radius, circles_[idx]);
      else push_out_box(p.x, p.z, radius, boxes_[idx - nc]);
    }
    if (!tiles_.empty()) {
      const int ix0 = tiles_.cell_x(p.x - radius);
      const int ix1 = tiles_.cell_x(p.x + radius);
      const int iz0 = tiles_.cell_z(p.z - radius);
      const int iz1 = tiles_.cell_z(p.z + radius);
      const float half = tiles_.cell * 0.5f;
      for (int iz = iz0; iz <= iz1; ++iz)
        for (int ix = ix0; ix <= ix1; ++ix) {
          if (!tiles_.solid_cell(ix, iz)) continue;
          const WallBox b{tiles_.origin_x + (static_cast<float>(ix) + 0.5f) * tiles_.cell,
                          tiles_.origin_z + (static_cast<float>(iz) + 0.5f) * tiles_.cell, half, half, 0.0f};
          push_out_box(p.x, p.z, radius, b);
        }
    }
  }
  return p;
}

bool CollisionMap::overlaps(float x, float z, float radius) const {
  if (empty()) return false;
  radius -= 1e-3f;  // touching is not overlapping (a pushed-out body sits exactly at the surface)
  const std::uint32_t nc = static_cast<std::uint32_t>(circles_.size());
  candidates(x, z, radius + 2.0f);
  for (std::uint32_t idx : scratch_) {
    float px = x;
    float pz = z;
    if (idx < nc ? push_out_circle(px, pz, radius, circles_[idx]) : push_out_box(px, pz, radius, boxes_[idx - nc])) return true;
  }
  if (!tiles_.empty()) {
    const float half = tiles_.cell * 0.5f;
    for (int iz = tiles_.cell_z(z - radius); iz <= tiles_.cell_z(z + radius); ++iz)
      for (int ix = tiles_.cell_x(x - radius); ix <= tiles_.cell_x(x + radius); ++ix) {
        if (!tiles_.solid_cell(ix, iz)) continue;
        float px = x;
        float pz = z;
        const WallBox b{tiles_.origin_x + (static_cast<float>(ix) + 0.5f) * tiles_.cell,
                        tiles_.origin_z + (static_cast<float>(iz) + 0.5f) * tiles_.cell, half, half, 0.0f};
        if (push_out_box(px, pz, radius, b)) return true;
      }
  }
  return false;
}

bool CollisionMap::segment_clear(const Vec3& a, const Vec3& b) const {
  if (empty()) return true;
  const float dx = b.x - a.x;
  const float dz = b.z - a.z;
  const float len_sq = dx * dx + dz * dz;
  for (const auto& o : circles_) {
    const float r2 = o.radius * o.radius;
    const auto inside = [&](const Vec3& p) { return (p.x - o.x) * (p.x - o.x) + (p.z - o.z) * (p.z - o.z) <= r2; };
    if (inside(a) || inside(b)) continue;
    float t = len_sq > 0.0f ? ((o.x - a.x) * dx + (o.z - a.z) * dz) / len_sq : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    const float cx = a.x + dx * t - o.x;
    const float cz = a.z + dz * t - o.z;
    if (cx * cx + cz * cz < r2) return false;
  }
  for (const auto& w : boxes_) {
    float ax = 0.0f, az = 0.0f, bx = 0.0f, bz = 0.0f;
    box_local(w, a.x, a.z, ax, az);
    box_local(w, b.x, b.z, bx, bz);
    if (segment_hits_aabb(ax, az, bx, bz, w.hx, w.hz)) return false;
  }
  if (!tiles_.empty() && !tiles_clear(tiles_, a, b)) return false;
  return true;
}

namespace {

float point_segment_distance_sq(float px, float pz, float ax, float az, float bx, float bz) {
  const float dx = bx - ax;
  const float dz = bz - az;
  const float len_sq = dx * dx + dz * dz;
  float t = len_sq > 0.0f ? ((px - ax) * dx + (pz - az) * dz) / len_sq : 0.0f;
  t = std::clamp(t, 0.0f, 1.0f);
  const float cx = ax + dx * t - px;
  const float cz = az + dz * t - pz;
  return cx * cx + cz * cz;
}

float point_aabb_distance_sq(float px, float pz, float hx, float hz) {
  const float ox = std::max(std::fabs(px) - hx, 0.0f);
  const float oz = std::max(std::fabs(pz) - hz, 0.0f);
  return ox * ox + oz * oz;
}

// A segment (in the box's frame) and an axis-aligned box that it does not cross are nearest at one of the
// segment's ends or at one of the box's corners.
float segment_aabb_distance_sq(float ax, float az, float bx, float bz, float hx, float hz) {
  if (segment_hits_aabb(ax, az, bx, bz, hx, hz)) return 0.0f;
  float best = std::min(point_aabb_distance_sq(ax, az, hx, hz), point_aabb_distance_sq(bx, bz, hx, hz));
  for (const float cx : {-hx, hx})
    for (const float cz : {-hz, hz}) best = std::min(best, point_segment_distance_sq(cx, cz, ax, az, bx, bz));
  return best;
}

}  // namespace

bool CollisionMap::sweep_clear(float ax, float az, float bx, float bz, float radius) const {
  if (empty()) return true;
  for (const auto& o : circles_) {
    const float reach = std::max(o.radius + radius - 0.001f, 0.0f);
    if (point_segment_distance_sq(o.x, o.z, ax, az, bx, bz) < reach * reach) return false;
  }
  const float reach = std::max(radius - 0.001f, 0.0f);
  for (const auto& w : boxes_) {
    float lax = 0.0f, laz = 0.0f, lbx = 0.0f, lbz = 0.0f;
    box_local(w, ax, az, lax, laz);
    box_local(w, bx, bz, lbx, lbz);
    const float d2 = segment_aabb_distance_sq(lax, laz, lbx, lbz, w.hx, w.hz);
    if (d2 < reach * reach || (reach <= 0.0f && d2 <= 0.0f)) return false;
  }
  if (!tiles_.empty()) {
    const float step = std::max(radius * 0.2f, 0.05f);
    const int steps = 1 + static_cast<int>(std::hypot(bx - ax, bz - az) / step);
    for (int i = 0; i <= steps; ++i) {
      const float f = static_cast<float>(i) / static_cast<float>(steps);
      if (overlaps(ax + (bx - ax) * f, az + (bz - az) * f, radius)) return false;
    }
  }
  return true;
}

// Phase 20 (audit, low): every wall tile the segment crosses, found exactly by walking the grid cell by cell
// (it used to sample points a quarter cell apart, which could slip past the corner of a tile). A segment
// through the very point where two wall tiles touch corner to corner is blocked too: no seeing through a
// gap of zero width.
bool tiles_clear(const TileGrid& g, const Vec3& a, const Vec3& b) {
  int ix = g.cell_x(a.x);
  int iz = g.cell_z(a.z);
  const int x1 = g.cell_x(b.x);
  const int z1 = g.cell_z(b.z);
  // Both end cells first: rounding can end the walk a hair short of the last one (PR #14 review).
  if (g.solid_cell(ix, iz) || g.solid_cell(x1, z1)) return false;
  const float dx = b.x - a.x;
  const float dz = b.z - a.z;
  const int sx = dx > 0.0f ? 1 : (dx < 0.0f ? -1 : 0);
  const int sz = dz > 0.0f ? 1 : (dz < 0.0f ? -1 : 0);
  constexpr float kNever = std::numeric_limits<float>::infinity();
  // Along the segment (t from 0 to 1): where the next cell boundary on each axis is, and a cell's width.
  const auto first = [&](float from, float d, int i, int s_, float origin) {
    if (s_ == 0) return kNever;
    const float edge = origin + static_cast<float>(s_ > 0 ? i + 1 : i) * g.cell;
    return (edge - from) / d;
  };
  float tx = first(a.x, dx, ix, sx, g.origin_x);
  float tz = first(a.z, dz, iz, sz, g.origin_z);
  const float step_x = sx != 0 ? g.cell / std::fabs(dx) : kNever;
  const float step_z = sz != 0 ? g.cell / std::fabs(dz) : kNever;
  constexpr float kTie = 1e-6f;
  // Never more cells than the walk between the end cells needs (a guard against rounding).
  for (int left = std::abs(x1 - ix) + std::abs(z1 - iz) + 2; (ix != x1 || iz != z1) && left > 0; --left) {
    // A crossing past the end of the segment is never taken (rounding can leave the end cell a hair away).
    if (std::min(tx, tz) > 1.0f) break;
    // A corner only where both crossings fall within the segment.
    const bool corner = std::fabs(tx - tz) <= kTie && tx <= 1.0f && tz <= 1.0f;
    if (!corner && tx < tz) {
      ix += sx;
      tx += step_x;
    } else if (!corner) {
      iz += sz;
      tz += step_z;
    } else {  // through a corner: both side cells count
      if (g.solid_cell(ix + sx, iz) || g.solid_cell(ix, iz + sz)) return false;
      ix += sx;
      iz += sz;
      tx += step_x;
      tz += step_z;
    }
    if (g.solid_cell(ix, iz)) return false;
  }
  return true;
}

void LayoutHash::add(std::int64_t v) {
  const auto u = static_cast<std::uint64_t>(v);
  for (int i = 0; i < 8; ++i) {
    h_ ^= static_cast<std::uint32_t>((u >> (8 * i)) & 0xFFu);
    h_ *= 16777619u;
  }
}

}  // namespace ef::game
