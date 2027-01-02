#include "game/homes.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <set>

#include <nlohmann/json.hpp>

#include "game/content.hpp"
#include "game/content_parser.hpp"

namespace ef::game {

namespace {

constexpr float kBody = 0.4f;          // a player's (zone.hpp kPlayerRadius)
constexpr float kStep = 0.25f;         // the grid the way is looked for on
constexpr int kFar = 20000;            // centimetres: no room reaches so far
constexpr bool far_off(std::int64_t cm) { return cm < -kFar || cm > kFar; }  // (not by std::abs: the least number has none)
constexpr float kTouch = 0.0199f;      // pieces may be pushed this far into one another (they stand on whole centimetres: 2 is refused, and alike in the client)
constexpr float kReach = 2.5f;         // from how near somebody is spoken to (well within rules.economy.npc_range)
constexpr float kWallReach = 1.2f;     // from how far a picture finds its wall
constexpr float kTableHigh = 0.6f;     // a chair goes under what is this high
constexpr float kDoorway = 0.9f;       // kept clear round where one comes in

float metres(int cm) { return static_cast<float>(cm) / 100.0f; }
int cm(float m) { return static_cast<int>(std::lround(m * 100.0f)); }
float turned(int turn) { return static_cast<float>(turn) * 2.0f * std::numbers::pi_v<float> / static_cast<float>(kPieceTurns); }
int whole_turn(int t) { return ((t % kPieceTurns) + kPieceTurns) % kPieceTurns; }

// What a piece covers of the floor: a circle (radius > 0) or a box.
struct Print {
  float x = 0.0f;
  float z = 0.0f;
  float radius = 0.0f;
  float hx = 0.0f;
  float hz = 0.0f;
  float yaw = 0.0f;
  float ax() const { return std::cos(yaw); }  // where its own x points to, as WallBox
  float az() const { return -std::sin(yaw); }
  float reach() const { return radius > 0.0f ? radius : std::hypot(hx, hz); }
};

Print print_of(const FurnitureDef& d, int x, int z, int turn) { return {metres(x), metres(z), d.radius, d.hx, d.hz, turned(turn)}; }
Print print_of(const FurnitureDef& d, const Furnishing& f) { return print_of(d, f.x, f.z, f.turn); }
Print print_of(const WallBox& b) { return {b.x, b.z, 0.0f, b.hx, b.hz, b.yaw}; }
Print print_of(const Obstacle& o) { return {o.x, o.z, o.radius, 0.0f, 0.0f, 0.0f}; }

std::array<std::pair<float, float>, 4> corners(const Print& p) {
  const float ax = p.ax() * p.hx, az = p.az() * p.hx;    // along its x
  const float bx = -p.az() * p.hz, bz = p.ax() * p.hz;  // along its z
  return {{{p.x + ax + bx, p.z + az + bz}, {p.x + ax - bx, p.z + az - bz}, {p.x - ax - bx, p.z - az - bz}, {p.x - ax + bx, p.z - az + bz}}};
}

bool covers(const Print& p, float x, float z, float more = 0.0f) {
  const float dx = x - p.x, dz = z - p.z;
  if (p.radius > 0.0f) return std::hypot(dx, dz) <= p.radius + more;
  return std::abs(dx * p.ax() + dz * p.az()) <= p.hx + more && std::abs(-dx * p.az() + dz * p.ax()) <= p.hz + more;
}

// How near a box comes to a point (0 inside it).
float box_gap(const Print& b, float x, float z) {
  const float dx = x - b.x, dz = z - b.z;
  const float u = std::max(0.0f, std::abs(dx * b.ax() + dz * b.az()) - b.hx);
  const float v = std::max(0.0f, std::abs(-dx * b.az() + dz * b.ax()) - b.hz);
  return std::hypot(u, v);
}

bool overlap(const Print& a, const Print& b) {
  if (std::hypot(a.x - b.x, a.z - b.z) >= a.reach() + b.reach()) return false;
  if (a.radius > 0.0f && b.radius > 0.0f) return std::hypot(a.x - b.x, a.z - b.z) < a.radius + b.radius - kTouch;
  if (a.radius > 0.0f) return box_gap(b, a.x, a.z) < a.radius - kTouch;
  if (b.radius > 0.0f) return box_gap(a, b.x, b.z) < b.radius - kTouch;
  // Two boxes are apart if they are along the side of either.
  for (const Print* q : {&a, &b})
    for (const auto& [ux, uz] : {std::pair{q->ax(), q->az()}, std::pair{-q->az(), q->ax()}}) {
      const auto half = [&, ux = ux, uz = uz](const Print& p) { return std::abs(p.ax() * ux + p.az() * uz) * p.hx + std::abs(-p.az() * ux + p.ax() * uz) * p.hz; };
      if (std::abs((a.x - b.x) * ux + (a.z - b.z) * uz) >= half(a) + half(b) - kTouch) return false;
    }
  return true;
}

// The piece something small at this place stands on: the last one put there.
const Furnishing* under(const FurnishedRoom& r, const HomeContent& c, int x, int z) {
  const Furnishing* found = nullptr;
  for (const Furnishing& q : r.pieces) {
    const FurnitureDef* d = c.piece(q.item);
    if (d && d->place == PiecePlace::Stand && d->top > 0.0f && covers(print_of(*d, q), metres(x), metres(z))) found = &q;
  }
  return found;
}

std::vector<std::uint32_t> on_top_of(const FurnishedRoom& r, const HomeContent& c, std::uint32_t uid) {
  std::vector<std::uint32_t> out;
  for (const Furnishing& q : r.pieces) {
    const FurnitureDef* d = c.piece(q.item);
    if (!d || d->place != PiecePlace::Top) continue;
    if (const Furnishing* on = under(r, c, q.x, q.z); on && on->uid == uid) out.push_back(q.uid);
  }
  return out;
}

Furnishing* at(FurnishedRoom& r, std::uint32_t uid) {
  const auto it = std::find_if(r.pieces.begin(), r.pieces.end(), [&](const Furnishing& f) { return f.uid == uid; });
  return it == r.pieces.end() ? nullptr : &*it;
}

}  // namespace

// ---------------------------------------------------------------- what there is

int HomeContent::tier_of(std::string_view id) const {
  const auto it = std::find_if(homes.begin(), homes.end(), [&](const HomeDef& h) { return h.id == id; });
  return it == homes.end() ? 0 : static_cast<int>(it - homes.begin()) + 1;
}

const HallRoomDef* HomeContent::hall(std::string_view id) const {
  const auto it = std::find_if(halls.begin(), halls.end(), [&](const HallRoomDef& h) { return h.hall == id; });
  return it == halls.end() ? nullptr : &*it;
}

const FurnitureDef* HomeContent::piece(std::string_view item) const {
  static const FurnitureDef kTrophy = [] {
    FurnitureDef d;
    d.hx = d.hz = 0.5f;  // (the plinths of build_halls.py)
    return d;
  }();
  if (item.starts_with(kTrophyPiece)) return &kTrophy;
  const auto it = furniture.find(item);
  return it == furniture.end() ? nullptr : &it->second;
}

// ---------------------------------------------------------------- what is in a room

const Furnishing* FurnishedRoom::find(std::uint32_t uid) const {
  const auto it = std::find_if(pieces.begin(), pieces.end(), [&](const Furnishing& f) { return f.uid == uid; });
  return it == pieces.end() ? nullptr : &*it;
}

int FurnishedRoom::crated() const {
  int n = 0;
  for (const auto& [item, count] : crate) n += count;
  return n;
}

void FurnishedRoom::stow(std::string_view item, int count) {
  if (count <= 0 || item.starts_with(kTrophyPiece)) return;
  const auto it = crate.find(item);
  if (it == crate.end()) crate.emplace(std::string(item), count);
  else it->second += count;
}

bool FurnishedRoom::unstow(std::string_view item, int count) {
  const auto it = crate.find(item);
  if (it == crate.end() || count <= 0 || it->second < count) return false;
  it->second -= count;
  if (it->second == 0) crate.erase(it);
  return true;
}

void FurnishedRoom::pack_up() {
  for (const Furnishing& f : pieces) stow(f.item, 1);
  pieces.clear();
}

std::string FurnishedRoom::to_json() const {
  nlohmann::json j;
  j["next"] = next;
  j["pieces"] = nlohmann::json::array();
  for (const Furnishing& f : pieces) j["pieces"].push_back({f.uid, f.item, f.x, f.z, f.turn});
  j["crate"] = nlohmann::json::object();
  for (const auto& [item, n] : crate) j["crate"][item] = n;
  return j.dump();
}

FurnishedRoom FurnishedRoom::from_json(std::string_view text, const HomeContent& c) {
  FurnishedRoom r;
  const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
  if (!j.is_object()) return r;
  std::set<std::uint32_t> uids;
  if (const auto it = j.find("pieces"); it != j.end() && it->is_array())
    for (const auto& e : *it) {
      if (!e.is_array() || e.size() != 5 || !e[0].is_number_unsigned() || !e[1].is_string() || !e[2].is_number_integer() || !e[3].is_number_integer() || !e[4].is_number_integer()) continue;
      const auto uid = e[0].get<std::uint64_t>();
      const auto x = e[2].get<std::int64_t>(), z = e[3].get<std::int64_t>(), turn = e[4].get<std::int64_t>();
      if (uid == 0 || uid > 0xFFFFFFF0u || far_off(x) || far_off(z) || turn < 0 || turn >= kPieceTurns) continue;
      Furnishing f{static_cast<std::uint32_t>(uid), e[1].get<std::string>(), static_cast<int>(x), static_cast<int>(z), static_cast<int>(turn)};
      if (!c.piece(f.item) || r.pieces.size() >= static_cast<std::size_t>(kMostPieces) || !uids.insert(f.uid).second) continue;
      r.next = std::max(r.next, f.uid + 1);
      r.pieces.push_back(std::move(f));
    }
  if (const auto it = j.find("crate"); it != j.end() && it->is_object())
    for (const auto& [item, n] : it->items())
      if (n.is_number_integer() && c.furniture.contains(item) && n.get<std::int64_t>() > 0) r.crate[item] = static_cast<int>(std::min<std::int64_t>(n.get<std::int64_t>(), 60000));
  if (const auto it = j.find("next"); it != j.end() && it->is_number_unsigned()) r.next = std::max(r.next, static_cast<std::uint32_t>(std::min<std::uint64_t>(it->get<std::uint64_t>(), 0xFFFFFFF0u)));
  return r;
}

// ---------------------------------------------------------------- where it may stand

RoomPlan::RoomPlan(const ZoneDef& room, std::vector<HangingDef> hangings, int most, std::vector<Obstacle> keep)
    : terrain_(room.terrain), solid_(room.obstacles, room.walls, {}), hangings_(std::move(hangings)), keep_(std::move(keep)), most_(std::min(most, kMostPieces)),
      min_x_(room.min_x), min_z_(room.min_z), max_x_(room.max_x), max_z_(room.max_z) {
  const ZoneEntryDef* in = room.find_entry("in");
  const SpawnPoint& from = in ? in->at : room.safe_spawn;
  in_ = {from.x, 0.0f, from.z};
  out_ = in_;
  if (!room.zone_lines.empty()) out_ = {room.zone_lines[0].x, 0.0f, room.zone_lines[0].z};
  w_ = std::max(1, static_cast<int>(std::ceil((max_x_ - min_x_) / kStep)));
  h_ = std::max(1, static_cast<int>(std::ceil((max_z_ - min_z_) / kStep)));
  walls_.assign(static_cast<std::size_t>(w_) * static_cast<std::size_t>(h_), 0);
  for (int iz = 0; iz < h_; ++iz)
    for (int ix = 0; ix < w_; ++ix) {
      const float x = min_x_ + (static_cast<float>(ix) + 0.5f) * kStep;
      const float z = min_z_ + (static_cast<float>(iz) + 0.5f) * kStep;
      if (solid_.overlaps(x, z, kBody)) walls_[static_cast<std::size_t>(iz) * static_cast<std::size_t>(w_) + static_cast<std::size_t>(ix)] = 1;
    }
}

void RoomPlan::blockers(const FurnishedRoom& r, const HomeContent& c, std::vector<Obstacle>& circles, std::vector<WallBox>& boxes) {
  for (const Furnishing& f : r.pieces) {
    const FurnitureDef* d = c.piece(f.item);
    if (!d || d->place != PiecePlace::Stand) continue;
    if (d->radius > 0.0f) circles.push_back({metres(f.x), metres(f.z), d->radius});
    else boxes.push_back({metres(f.x), metres(f.z), d->hx, d->hz, turned(f.turn)});
  }
}

bool RoomPlan::open(const FurnishedRoom& r, const HomeContent& c, const std::vector<Vec3>& people) const {
  const auto width = static_cast<std::size_t>(w_);
  std::vector<std::uint8_t> grid = walls_;  // 1 = blocked, 2 = reached
  for (const Furnishing& f : r.pieces) {
    const FurnitureDef* d = c.piece(f.item);
    if (!d || d->place != PiecePlace::Stand) continue;
    const Print p = print_of(*d, f);
    const float far = p.reach() + kBody;
    const int x0 = std::max(0, static_cast<int>((p.x - far - min_x_) / kStep) - 1), x1 = std::min(w_ - 1, static_cast<int>((p.x + far - min_x_) / kStep) + 1);
    const int z0 = std::max(0, static_cast<int>((p.z - far - min_z_) / kStep) - 1), z1 = std::min(h_ - 1, static_cast<int>((p.z + far - min_z_) / kStep) + 1);
    for (int iz = z0; iz <= z1; ++iz)
      for (int ix = x0; ix <= x1; ++ix) {
        const float x = min_x_ + (static_cast<float>(ix) + 0.5f) * kStep;
        const float z = min_z_ + (static_cast<float>(iz) + 0.5f) * kStep;
        if (p.radius > 0.0f ? std::hypot(x - p.x, z - p.z) < p.radius + kBody : box_gap(p, x, z) < kBody) grid[static_cast<std::size_t>(iz) * width + static_cast<std::size_t>(ix)] = 1;
      }
  }
  const int sx = std::clamp(static_cast<int>((in_.x - min_x_) / kStep), 0, w_ - 1);
  const int sz = std::clamp(static_cast<int>((in_.z - min_z_) / kStep), 0, h_ - 1);
  if (grid[static_cast<std::size_t>(sz) * width + static_cast<std::size_t>(sx)] != 0) return false;
  std::vector<std::pair<int, int>> todo{{sx, sz}};
  grid[static_cast<std::size_t>(sz) * width + static_cast<std::size_t>(sx)] = 2;
  while (!todo.empty()) {
    const auto [ix, iz] = todo.back();
    todo.pop_back();
    for (const auto& [dx, dz] : {std::pair{1, 0}, std::pair{-1, 0}, std::pair{0, 1}, std::pair{0, -1}}) {
      const int nx = ix + dx, nz = iz + dz;
      if (nx < 0 || nz < 0 || nx >= w_ || nz >= h_) continue;
      std::uint8_t& g = grid[static_cast<std::size_t>(nz) * width + static_cast<std::size_t>(nx)];
      if (g != 0) continue;
      g = 2;
      todo.emplace_back(nx, nz);
    }
  }
  const auto reached = [&](float x, float z, float within) {
    const int n = static_cast<int>(std::ceil(within / kStep));
    const int cx = static_cast<int>((x - min_x_) / kStep), cz = static_cast<int>((z - min_z_) / kStep);
    for (int iz = std::max(0, cz - n); iz <= std::min(h_ - 1, cz + n); ++iz)
      for (int ix = std::max(0, cx - n); ix <= std::min(w_ - 1, cx + n); ++ix)
        if (grid[static_cast<std::size_t>(iz) * width + static_cast<std::size_t>(ix)] == 2 &&
            std::hypot(min_x_ + (static_cast<float>(ix) + 0.5f) * kStep - x, min_z_ + (static_cast<float>(iz) + 0.5f) * kStep - z) <= within)
          return true;
    return false;
  };
  if (!reached(out_.x, out_.z, 0.6f)) return false;
  if (!std::all_of(keep_.begin(), keep_.end(), [&](const Obstacle& k) { return reached(k.x, k.z, kReach); })) return false;
  return std::all_of(people.begin(), people.end(), [&](const Vec3& p) { return reached(p.x, p.z, 0.6f); });
}

float RoomPlan::height(const FurnishedRoom& r, const HomeContent& c, const Furnishing& f) const {
  const FurnitureDef* d = c.piece(f.item);
  const float ground = terrain_.height(metres(f.x), metres(f.z));
  if (!d) return ground;
  if (d->place == PiecePlace::Wall) return ground + d->foot;
  if (d->place != PiecePlace::Top) return ground;
  const Furnishing* on = under(r, c, f.x, f.z);
  const FurnitureDef* table = on ? c.piece(on->item) : nullptr;
  return table ? terrain_.height(metres(on->x), metres(on->z)) + table->top : ground;
}

// Onto the nearest wall that has the room for it, looking out of it.
bool RoomPlan::hang(const FurnitureDef& d, Furnishing& f) const {
  float best = kWallReach;
  bool found = false;
  const float x = metres(f.x), z = metres(f.z);
  for (const HangingDef& w : hangings_) {
    const float dx = w.x1 - w.x0, dz = w.z1 - w.z0;
    const float length = std::hypot(dx, dz);
    if (length < 2.0f * d.hx) continue;
    const float along = std::clamp(((x - w.x0) * dx + (z - w.z0) * dz) / length, d.hx, length - d.hx);
    const float px = w.x0 + dx * along / length, pz = w.z0 + dz * along / length;
    const float gap = std::hypot(x - px, z - pz);
    // (The two sides of one wall are a hand apart: the side one stands on.)
    const float out = (x - px) * -std::sin(w.yaw) + (z - pz) * -std::cos(w.yaw);
    if (out < -0.05f || gap >= best) continue;
    best = gap;
    found = true;
    f.x = cm(px);
    f.z = cm(pz);
    f.turn = whole_turn(static_cast<int>(std::lround(w.yaw * static_cast<float>(kPieceTurns) / (2.0f * std::numbers::pi_v<float>))));
  }
  return found;
}

bool RoomPlan::put(FurnishedRoom& r, const HomeContent& c, Furnishing f, const std::vector<Vec3>& people, std::string& why) const {
  const FurnitureDef* d = c.piece(f.item);
  if (!d) return why = "That is no furniture.", false;
  const bool moved = f.uid != 0;
  if (!moved && static_cast<int>(r.pieces.size()) >= most_) return why = "There is as much in here as the room takes (" + std::to_string(most_) + " pieces).", false;
  if (far_off(f.x) || far_off(f.z)) return why = "That is outside the room.", false;
  f.turn = whole_turn(f.turn);
  if (d->place == PiecePlace::Wall && !hang(*d, f)) return why = "That hangs on a wall. There is none near enough with room for it.", false;
  const Print p = print_of(*d, f);

  if (d->place == PiecePlace::Wall) {
    for (const Furnishing& q : r.pieces) {
      const FurnitureDef* o = c.piece(q.item);
      if (!o || o->place != PiecePlace::Wall || q.uid == f.uid || q.turn != f.turn) continue;
      if (d->foot < o->foot + o->tall - kTouch && o->foot < d->foot + d->tall - kTouch && std::hypot(metres(q.x - f.x), metres(q.z - f.z)) < d->hx + o->hx - kTouch)
        return why = "Something hangs there already.", false;
    }
  } else {
    // Inside the room, on level ground, and through none of its walls.
    const auto edge = corners(p);
    float low = terrain_.height(p.x, p.z), high = low;
    const auto ground = [&](float x, float z) {
      const float y = terrain_.height(x, z);
      low = std::min(low, y);
      high = std::max(high, y);
      return x >= min_x_ && x <= max_x_ && z >= min_z_ && z <= max_z_;
    };
    bool in = true;
    if (p.radius > 0.0f)
      for (int i = 0; i < 8; ++i) in = ground(p.x + p.radius * std::cos(turned(i * 3)), p.z + p.radius * std::sin(turned(i * 3))) && in;
    else
      for (const auto& [x, z] : edge) in = ground(x, z) && in;
    if (!in) return why = "That is outside the room.", false;
    const Furnishing* on = d->place == PiecePlace::Top ? under(r, c, f.x, f.z) : nullptr;
    if (!on && high - low > 0.05f) return why = "The floor is not level there.", false;
    if (!on && (std::any_of(solid_.boxes().begin(), solid_.boxes().end(), [&](const WallBox& b) { return overlap(p, print_of(b)); }) ||
                std::any_of(solid_.circles().begin(), solid_.circles().end(), [&](const Obstacle& o) { return overlap(p, print_of(o)); })))
      return why = "There is a wall in the way.", false;
    if (d->place == PiecePlace::Stand) {
      if (std::any_of(keep_.begin(), keep_.end(), [&](const Obstacle& k) { return overlap(p, print_of(k)); })) return why = "Something stands there that has to stay.", false;
      if (overlap(p, {in_.x, in_.z, kDoorway, 0.0f, 0.0f, 0.0f})) return why = "That would be in everybody's way, right inside the door.", false;
      if (std::any_of(people.begin(), people.end(), [&](const Vec3& q) { return overlap(p, {q.x, q.z, kBody, 0.0f, 0.0f, 0.0f}); })) return why = "Somebody is standing there.", false;
    }
    if (d->place != PiecePlace::Rug)
      for (const Furnishing& q : r.pieces) {
        const FurnitureDef* o = c.piece(q.item);
        if (!o || q.uid == f.uid || o->place == PiecePlace::Rug || o->place == PiecePlace::Wall) continue;
        const Print pq = print_of(*o, q);
        const Furnishing* qon = o->place == PiecePlace::Top ? under(r, c, q.x, q.z) : nullptr;
        if (d->place == PiecePlace::Top) {
          // On a table only what else is on it is in the way; on the floor, whatever stands there.
          if (on ? qon != on : qon != nullptr) continue;
        } else {
          if (qon) continue;  // (it is on something else: that is what counts)
          const bool chair = d->tuck && o->top >= kTableHigh && !covers(pq, p.x, p.z);
          const bool table = o->tuck && d->top >= kTableHigh && !covers(p, pq.x, pq.z);
          if (chair || table) continue;
        }
        if (overlap(p, pq)) return why = "Something stands there already.", false;
      }
  }

  const auto piece = [&](std::uint32_t uid) { return std::find_if(r.pieces.begin(), r.pieces.end(), [&](const Furnishing& q) { return q.uid == uid; }); };
  const auto it = moved ? piece(f.uid) : r.pieces.end();
  if (it == r.pieces.end()) {
    f.uid = r.next++;
    r.pieces.push_back(std::move(f));
  } else if (d->place == PiecePlace::Rug) {  // over the others
    r.pieces.erase(it);
    r.pieces.push_back(std::move(f));
  } else {
    *it = std::move(f);
  }
  return true;
}

bool RoomPlan::place(FurnishedRoom& r, const HomeContent& c, std::string_view item, int x, int z, int turn, const std::vector<Vec3>& people, std::string& why) const {
  FurnishedRoom next = r;
  if (!put(next, c, {0, std::string(item), x, z, turn}, people, why)) return false;
  const FurnitureDef* d = c.piece(item);
  if (d && d->place == PiecePlace::Stand && !open(next, c, people)) return why = "That would shut off the door, or part of the room with somebody in it.", false;
  r = std::move(next);
  return true;
}

bool RoomPlan::move(FurnishedRoom& r, const HomeContent& c, std::uint32_t uid, int x, int z, int turn, const std::vector<Vec3>& people, std::string& why) const {
  const Furnishing* was = r.find(uid);
  if (!was) return why = "That is not there any more.", false;
  const Furnishing from = *was;
  const FurnitureDef* d = c.piece(from.item);
  // What stands on it is taken off while it is moved, and put back as it stood.
  std::vector<Furnishing> load;
  FurnishedRoom next = r;
  if (d && d->place == PiecePlace::Stand && d->top > 0.0f)
    for (const std::uint32_t on : on_top_of(r, c, uid)) {
      load.push_back(*r.find(on));
      std::erase_if(next.pieces, [&](const Furnishing& q) { return q.uid == on; });
    }
  if (!put(next, c, {uid, from.item, x, z, turn}, people, why)) return false;
  const Furnishing* there = next.find(uid);
  if (!there) return why = "That is not there any more.", false;
  const Furnishing to = *there;
  const float by = turned(to.turn - from.turn);
  for (Furnishing& q : load) {
    const float dx = metres(q.x - from.x), dz = metres(q.z - from.z);
    // (A yaw turns x towards -z.)
    q.x = to.x + cm(dx * std::cos(by) + dz * std::sin(by));
    q.z = to.z + cm(-dx * std::sin(by) + dz * std::cos(by));
    q.turn = whole_turn(q.turn + to.turn - from.turn);
    next.pieces.push_back(q);
  }
  if (d && d->place == PiecePlace::Stand && !open(next, c, people)) return why = "That would shut off the door, or part of the room with somebody in it.", false;
  r = std::move(next);
  return true;
}

std::vector<Furnishing> RoomPlan::take(FurnishedRoom& r, const HomeContent& c, std::uint32_t uid) {
  std::vector<Furnishing> out;
  const Furnishing* f = r.find(uid);
  if (!f) return out;
  std::vector<std::uint32_t> gone{uid};
  if (const FurnitureDef* d = c.piece(f->item); d && d->place == PiecePlace::Stand && d->top > 0.0f)
    for (const std::uint32_t on : on_top_of(r, c, uid)) gone.push_back(on);
  for (const std::uint32_t id : gone)
    if (Furnishing* q = at(r, id)) out.push_back(*q);
  std::erase_if(r.pieces, [&](const Furnishing& q) { return std::find(gone.begin(), gone.end(), q.uid) != gone.end(); });
  return out;
}

// ---------------------------------------------------------------- a home

int home_holds(const Home& h, const HomeContent& c) {
  const HomeDef* d = c.home(h.tier);
  int n = 0;
  for (const Furnishing& f : h.room.pieces)
    if (const FurnitureDef* q = c.piece(f.item)) n += q->holds;
  return d ? std::min({n, d->store, kMostStored}) : 0;
}

std::string home_store_to_json(const std::map<int, GuildBankStack>& store) {
  nlohmann::json j = nlohmann::json::array();
  for (const auto& [slot, s] : store) j.push_back({slot, s.item_id, s.count});
  return j.dump();
}

std::map<int, GuildBankStack> home_store_from_json(std::string_view text) {
  std::map<int, GuildBankStack> out;
  const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
  if (!j.is_array()) return out;
  for (const auto& e : j)
    if (e.is_array() && e.size() == 3 && e[0].is_number_integer() && e[1].is_string() && e[2].is_number_integer() && e[0].get<std::int64_t>() >= 0 && e[0].get<std::int64_t>() < kMostStored &&
        e[2].get<std::int64_t>() >= 1 && e[2].get<std::int64_t>() <= 65535)
      out.emplace(e[0].get<int>(), GuildBankStack{e[1].get<std::string>(), e[2].get<int>()});
  return out;
}

std::string home_friends_to_json(const std::vector<std::string>& friends) { return nlohmann::json(friends).dump(); }

std::vector<std::string> home_friends_from_json(std::string_view text) {
  std::vector<std::string> out;
  const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
  if (j.is_array())
    for (const auto& e : j)
      if (e.is_string() && out.size() < 500) out.push_back(e.get<std::string>());
  return out;
}

std::unique_ptr<ZoneDef> home_zone(const HomeDef& h, std::string id, std::string name) {
  if (!h.room) return nullptr;
  auto z = std::make_unique<ZoneDef>(*h.room);
  z->id = std::move(id);
  z->name = std::move(name);
  return z;
}

RoomPlan home_plan(const HomeDef& h) { return h.room ? RoomPlan(*h.room, h.hangings, h.pieces, {}) : RoomPlan(); }

std::unique_ptr<RoomPlan> hall_plan(const HomeContent& c, const HallDef& h) {
  const HallRoomDef* d = c.hall(h.id);
  if (!d || !h.room) return nullptr;
  std::vector<Obstacle> keep;
  keep.reserve(h.plinths.size() + h.npcs.size());
  for (const HallPlinth& p : h.plinths) keep.push_back({p.x, p.z, 0.75f});
  for (const NpcDef& n : h.npcs) keep.push_back({n.x, n.z, n.role == "station" ? 1.1f : 0.6f});
  return std::make_unique<RoomPlan>(*h.room, d->hangings, d->pieces, std::move(keep));
}

// ---------------------------------------------------------------- content/homes.json

namespace content_detail {

namespace {

const json* rows(Parser& p, const json& j, const char* key, const std::string& w) {
  if (j.is_object() && j.contains(key) && j.at(key).is_array()) return &j.at(key);
  p.error(w + ": '" + key + "' must be a list");
  return nullptr;
}

std::vector<HangingDef> parse_hangings(Parser& p, const json& j, const std::string& w) {
  std::vector<HangingDef> out;
  if (const json* list = rows(p, j, "hangings", w))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const json& e = (*list)[i];
      const std::string wh = w + ".hangings[" + std::to_string(i) + "]";
      out.push_back({p.num(e, "x0", wh, 0.0f), p.num(e, "z0", wh, 0.0f), p.num(e, "x1", wh, 0.0f), p.num(e, "z1", wh, 0.0f), p.num(e, "yaw", wh, 0.0f)});
    }
  return out;
}

constexpr std::pair<const char*, PiecePlace> kPlaces[] = {{"stand", PiecePlace::Stand}, {"rug", PiecePlace::Rug}, {"top", PiecePlace::Top}, {"wall", PiecePlace::Wall}};

FurnitureDef parse_piece(Parser& p, const json& j, const std::string& w) {
  FurnitureDef d;
  d.item = p.str(j, "item", w);
  const std::string place = p.str(j, "place", w);
  const auto it = std::find_if(std::begin(kPlaces), std::end(kPlaces), [&](const auto& k) { return place == k.first; });
  if (it == std::end(kPlaces)) p.error(w + ": place must be stand, rug, top or wall");
  else d.place = it->second;
  d.radius = p.opt(j, "radius", w, 0.0f);
  d.hx = p.opt(j, "hx", w, 0.0f);
  d.hz = p.opt(j, "hz", w, 0.0f);
  d.top = p.opt(j, "top", w, 0.0f);
  d.tuck = p.boolean(j, "tuck", w, false, false);
  if (j.is_object() && j.contains("holds")) d.holds = p.integer(j, "holds", w, 0);
  if (j.is_object() && j.contains("hang")) {
    d.foot = p.num(j.at("hang"), "foot", w + ".hang", 0.0f);
    d.tall = p.num(j.at("hang"), "tall", w + ".hang", 0.0f);
  }
  return d;
}

}  // namespace

void parse_homes(Parser& p, const ContentDocs& docs, Content& c) {
  if (docs.homes.is_null()) return;  // (partial test content)
  const json& d = docs.homes;
  if (!d.is_object() || !d.contains("rules") || !d.at("rules").is_object()) return p.error("homes.rules: must be an object");
  const json& r = d.at("rules");
  HomeContent& h = c.homes;
  h.rules.visitors = p.integer(r, "visitors", "homes.rules", 24);
  h.rules.empty_seconds = p.num(r, "empty_seconds", "homes.rules", 60.0f);
  h.rules.most_guests_listed = p.integer(r, "most_guests_listed", "homes.rules", 24);
  h.rules.crate = p.integer(r, "crate", "homes.rules", 60);
  if (const json* list = rows(p, d, "homes", "homes.json"))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const json& j = (*list)[i];
      const std::string w = "homes[" + std::to_string(i) + "]";
      HomeDef k;
      k.id = p.str(j, "id", w);
      k.name = p.str(j, "name", w);
      k.text = p.str(j, "text", w);
      k.cost = static_cast<std::uint64_t>(std::max(0, p.integer(j, "cost", w, 0)));
      k.pieces = p.integer(j, "pieces", w, 0);
      k.store = p.integer(j, "store", w, 0);
      if (j.is_object() && j.contains("zone")) {
        auto z = std::make_shared<ZoneDef>();
        z->id = "home_" + k.id;
        z->name = k.name;
        parse_room(p, j.at("zone"), w + ".zone", *z);
        k.room = std::move(z);
      } else {
        p.error(w + ": missing 'zone'");
      }
      k.hangings = parse_hangings(p, j, w);
      h.homes.push_back(std::move(k));
    }
  if (const json* list = rows(p, d, "halls", "homes.json"))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const std::string w = "homes.halls[" + std::to_string(i) + "]";
      h.halls.push_back({p.str((*list)[i], "hall", w), p.integer((*list)[i], "pieces", w, 0), parse_hangings(p, (*list)[i], w)});
    }
  if (const json* list = rows(p, d, "furniture", "homes.json"))
    for (std::size_t i = 0; i < list->size(); ++i) {
      FurnitureDef f = parse_piece(p, (*list)[i], "furniture[" + std::to_string(i) + "]");
      const std::string item = f.item;
      if (!h.furniture.emplace(item, std::move(f)).second) p.error("furniture '" + item + "': is listed twice");
    }
}

void validate_homes(const Content& c, std::vector<std::string>& e) {
  const HomeContent& h = c.homes;
  if (h.homes.empty() && h.furniture.empty()) return;
  if (h.rules.visitors < 2 || h.rules.visitors > 200) e.emplace_back("homes.rules: visitors is out of range");
  if (!(h.rules.empty_seconds >= 1.0f && h.rules.empty_seconds <= 3600.0f)) e.emplace_back("homes.rules: empty_seconds is out of range");
  if (h.rules.most_guests_listed < 1 || h.rules.most_guests_listed > 24) e.emplace_back("homes.rules: most_guests_listed is out of range");
  if (h.rules.crate < 10 || h.rules.crate > 500) e.emplace_back("homes.rules: crate is out of range");
  if (h.homes.empty() || h.homes.size() > 8) e.emplace_back("homes: there must be 1..8");
  const HomeDef* last = nullptr;
  for (const HomeDef& d : h.homes) {
    const std::string w = "home '" + d.id + "': ";
    if (d.id.empty() || d.id.size() > 24 || h.tier_of(d.id) != static_cast<int>(&d - h.homes.data()) + 1) e.push_back(w + "id must be 1..24 characters, and its own");
    if (d.name.empty() || d.name.size() > 40 || d.text.empty() || d.text.size() > 200) e.push_back(w + "needs a name (1..40 characters) and a text (1..200)");
    if (d.cost < 1 || d.cost > 1000000000ULL) e.push_back(w + "cost must be 1..1000000000 copper");
    if (d.pieces < 1 || d.pieces > kMostPieces) e.push_back(w + "pieces must be 1.." + std::to_string(kMostPieces));
    if (d.store < 0 || d.store > kMostStored) e.push_back(w + "store must be 0.." + std::to_string(kMostStored));
    if (last && (d.cost <= last->cost || d.pieces < last->pieces || d.store < last->store)) e.push_back(w + "must cost more than the one before it, and offer no less");
    last = &d;
    if (!d.room) continue;
    const ZoneEntryDef* in = d.room->find_entry("in");
    if (!in) e.push_back(w + "needs an entry 'in'");
    if (d.room->zone_lines.size() != 1 || d.room->zone_lines[0].id != kHallExit) e.push_back(w + "needs one way out, '" + kHallExit + "'");
    else if (in && !home_plan(d).open({}, h, {})) e.push_back(w + "there is no way from its entry to its door");
  }
  for (const HallRoomDef& d : h.halls) {
    const auto it = std::find_if(c.halls.halls.begin(), c.halls.halls.end(), [&](const HallDef& k) { return k.id == d.hall; });
    const std::string w = "homes.halls '" + d.hall + "': ";
    if (it == c.halls.halls.end()) e.push_back(w + "is no guild hall");
    else if (d.pieces < 1 || d.pieces > kMostPieces) e.push_back(w + "pieces must be 1.." + std::to_string(kMostPieces));
    else if (it->room && !hall_plan(h, *it)->open({}, h, {})) e.push_back(w + "not everybody in it can be reached even with nothing in the way");
  }
  for (const auto& [item, d] : h.furniture) {
    const std::string w = "furniture '" + item + "': ";
    const ItemDef* it = c.find_item(item);
    if (!it || it->kind != "furniture") e.push_back(w + "is no item of the kind 'furniture'");
    if ((d.radius > 0.0f) == (d.hx > 0.0f || d.hz > 0.0f) || d.radius > 3.0f || d.hx < 0.0f || d.hz < 0.0f || d.hx > 3.0f || d.hz > 3.0f || (d.radius <= 0.0f && (d.hx <= 0.0f || d.hz <= 0.0f)))
      e.push_back(w + "needs a radius, or hx and hz, of up to 3 metres");
    if ((d.top != 0.0f || d.holds != 0 || d.tuck) && d.place != PiecePlace::Stand) e.push_back(w + "only what stands on the floor has a top, holds things or is tucked away");
    if (d.top < 0.0f || d.top > 2.0f || d.holds < 0 || d.holds > kMostStored) e.push_back(w + "top or holds is out of range");
    if (d.place == PiecePlace::Wall && !(d.foot >= 0.0f && d.tall > 0.0f && d.foot + d.tall <= 4.0f && d.hx > 0.0f)) e.push_back(w + "what goes on a wall needs a foot and a height");
  }
  for (const ItemDef& it : c.items)
    if (it.kind == "furniture" && !h.furniture.contains(it.id)) e.push_back("item '" + it.id + "': is furniture, but homes.json does not say how large");
  if (std::none_of(c.npcs.begin(), c.npcs.end(), [](const NpcDef& n) { return n.role == "deedkeeper"; })) e.emplace_back("homes: no city has a deed-keeper");
}

}  // namespace content_detail

}  // namespace ef::game
