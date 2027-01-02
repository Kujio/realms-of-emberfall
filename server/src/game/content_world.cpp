// World content (Phase 6): zone files, scene exports, dungeon layouts, zone lines, entries, travel
// points, and the checks that tie them together (every zone reachable, every line landing somewhere).
#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <memory>
#include <set>
#include <unordered_map>

#include "game/content.hpp"
#include "game/content_parser.hpp"
#include "game/factions.hpp"

namespace ef::game {

namespace {

using content_detail::Parser;
using nlohmann::json;

// Phase 35: a patrol's road must leave room for a mob's body (kMobBodyRadius in zone.hpp) all the way.
constexpr float kPatrolBody = 0.5f;

bool known_zone_kind(std::string_view k) { return k == "hub" || k == "outdoor" || k == "dungeon" || k == "test"; }

bool has(const json& j, const char* key) { return j.is_object() && j.contains(key); }

std::string room_of(Parser& p, const json& j, const std::string& w) {
  if (!has(j, "room")) return {};
  const auto& r = j.at("room");
  if (r.is_number_integer()) return std::to_string(r.get<long long>());
  if (r.is_string()) return r.get<std::string>();
  p.error(w + ": 'room' must be a room index or entrance/boss/all");
  return {};
}

void parse_obstacles(Parser& p, const json& j, const std::string& w, std::vector<Obstacle>& out) {
  if (!has(j, "obstacles")) return;
  if (!j.at("obstacles").is_array()) return p.error(w + ": obstacles must be an array");
  const auto& ob = j.at("obstacles");
  for (std::size_t k = 0; k < ob.size(); ++k) {
    const std::string wo = w + ".obstacles[" + std::to_string(k) + "]";
    Obstacle o;
    o.x = p.num(ob[k], "x", wo, 0.0f);
    o.z = p.num(ob[k], "z", wo, 0.0f);
    o.radius = p.num(ob[k], "radius", wo, 1.0f);
    out.push_back(o);
  }
}

void parse_walls(Parser& p, const json& j, const std::string& w, std::vector<WallBox>& out) {
  if (!has(j, "walls")) return;
  if (!j.at("walls").is_array()) return p.error(w + ": walls must be an array");
  const auto& wl = j.at("walls");
  for (std::size_t k = 0; k < wl.size(); ++k) {
    const std::string ww = w + ".walls[" + std::to_string(k) + "]";
    WallBox b;
    b.x = p.num(wl[k], "x", ww, 0.0f);
    b.z = p.num(wl[k], "z", ww, 0.0f);
    b.hx = p.num(wl[k], "hx", ww, 0.5f);
    b.hz = p.num(wl[k], "hz", ww, 0.5f);
    b.yaw = p.opt(wl[k], "yaw", ww, 0.0f);
    out.push_back(b);
  }
}

void parse_spawns(Parser& p, const json& j, const std::string& w, std::vector<MobSpawn>& out) {
  if (!has(j, "spawns")) return;
  if (!j.at("spawns").is_array()) return p.error(w + ": spawns must be an array");
  const auto& sp = j.at("spawns");
  for (std::size_t k = 0; k < sp.size(); ++k) {
    const std::string ws = w + ".spawns[" + std::to_string(k) + "]";
    MobSpawn s;
    s.mob = p.str(sp[k], "mob", ws);
    s.room = room_of(p, sp[k], ws);
    const bool in_room = !s.room.empty();
    if (has(sp[k], "except")) {  // Phase 85
      const auto& but = sp[k].at("except");
      if (s.room != "all" || !but.is_array()) p.error(ws + ": 'except' is a list of room numbers, for room \"all\"");
      else
        for (const auto& i : but) {
          // (Not narrowed unseen: 2^32 + 1 is no room 1.)
          if (i.is_number_integer() && i >= 0 && i <= 1000) s.except.push_back(i.get<int>());
          else p.error(ws + ": 'except' is a list of room numbers, for room \"all\"");
        }
    }
    s.x = p.num(sp[k], "x", ws, 0.0f, !in_room);
    s.z = p.num(sp[k], "z", ws, 0.0f, !in_room);
    s.count = p.integer(sp[k], "count", ws, 1, false);
    s.radius = p.opt(sp[k], "radius", ws, 0.0f);
    s.rare = p.str(sp[k], "rare", ws, false);
    if (sp[k].is_object() && sp[k].contains("yaw")) {  // Phase 78
      s.yaw = p.opt(sp[k], "yaw", ws, 0.0f);
      if (!(*s.yaw >= -7.0f && *s.yaw <= 7.0f)) p.error(ws + ": yaw must be -7..7");
    }
    s.rare_chance = p.opt(sp[k], "rare_chance", ws, s.rare.empty() ? 0.0f : 0.1f);
    if (has(sp[k], "patrol")) {  // Phase 35
      const auto& pt = sp[k].at("patrol");
      const std::string wp = ws + ".patrol";
      if (!pt.is_object()) {
        p.error(wp + ": patrol must be {road, from, to} or {route, loop, linger}");
      } else if (has(pt, "route")) {  // Phase 36: waypoints of its own
        const auto& rt = pt.at("route");
        if (has(pt, "road")) p.error(wp + ": a patrol follows a road or a route, not both");
        if (!rt.is_array()) {
          p.error(wp + ": route must be an array of [x, z] points");
        } else {
          for (std::size_t i = 0; i < rt.size(); ++i) {
            if (!rt[i].is_array() || rt[i].size() != 2 || !rt[i][0].is_number() || !rt[i][1].is_number()) {
              p.error(wp + ".route[" + std::to_string(i) + "]: must be [x, z]");
              continue;
            }
            s.route.push_back(rt[i][0].get<float>());
            s.route.push_back(rt[i][1].get<float>());
          }
          if (s.route.empty()) p.error(wp + ": route has no points");
        }
        s.loop = p.boolean(pt, "loop", wp, false, false);
        s.linger = p.boolean(pt, "linger", wp, false, false);
        // Phase 54: [null | {face: [x, z], work, hold, say?}, ...], one for each waypoint.
        if (has(pt, "tasks")) {
          const auto& tl = pt.at("tasks");
          if (!tl.is_array()) {
            p.error(wp + ".tasks: must be an array, one task (or null) for each waypoint");
          } else {
            for (std::size_t i = 0; i < tl.size(); ++i) {
              const std::string wt = wp + ".tasks[" + std::to_string(i) + "]";
              MobSpawn::RouteTask t;
              if (tl[i].is_null()) {
                s.tasks.push_back(t);
                continue;
              }
              if (!tl[i].is_object()) {
                p.error(wt + ": must be null or {face, work, hold, say, then}");
                s.tasks.push_back(t);
                continue;
              }
              const auto& tj = tl[i];
              t.set = true;
              if (!has(tj, "face") || !tj.at("face").is_array() || tj.at("face").size() != 2 || !tj.at("face")[0].is_number() ||
                  !tj.at("face")[1].is_number()) {
                p.error(wt + ".face: must be [x, z]");
              } else {
                t.face_x = tj.at("face")[0].get<float>();
                t.face_z = tj.at("face")[1].get<float>();
              }
              t.work = p.num(tj, "work", wt, 0.0f);
              t.hold = p.str(tj, "hold", wt, false);
              if (has(tj, "say")) t.say = p.str(tj, "say", wt);
              t.has_then = has(tj, "then");
              if (t.has_then) t.then = p.str(tj, "then", wt, false);
              for (const auto& [tk, tv] : tj.items())
                if (tk != "face" && tk != "work" && tk != "hold" && tk != "say" && tk != "then" && tk != "_comment") p.error(wt + ": unknown key '" + tk + "'");
              s.tasks.push_back(std::move(t));
            }
          }
        }
      } else {
        s.road = p.integer(pt, "road", wp, -1);
        s.road_from = p.integer(pt, "from", wp, 0);
        s.road_to = p.integer(pt, "to", wp, 0);
        if (s.road < 0) p.error(wp + ": road must be one of the zone's roads (0 or more)");
        if (has(pt, "loop") || has(pt, "linger")) p.error(wp + ": a road patrol sets loop or linger with no route");
        if (has(pt, "tasks")) p.error(wp + ": has tasks but no route (a task goes with a route's waypoint)");
      }
    }
    if (has(sp[k], "hours")) {  // Phase 36
      const std::string h = p.str(sp[k], "hours", ws);
      if (h == "day") s.hours = SpawnHours::Day;
      else if (h == "night") s.hours = SpawnHours::Night;
      else if (h != "any") p.error(ws + ": hours must be any, day or night");
    }
    s.camp = p.boolean(sp[k], "camp", ws, false, false);  // Phase 39
    out.push_back(std::move(s));
  }
}

void parse_lines(Parser& p, const json& j, const std::string& w, std::vector<ZoneLineDef>& out, bool lead = true) {
  if (!has(j, "zone_lines")) return;
  if (!j.at("zone_lines").is_array()) return p.error(w + ": zone_lines must be an array");
  const auto& zl = j.at("zone_lines");
  for (std::size_t k = 0; k < zl.size(); ++k) {
    const std::string wl = w + ".zone_lines[" + std::to_string(k) + "]";
    ZoneLineDef l;
    l.id = p.str(zl[k], "id", wl);
    l.room = room_of(p, zl[k], wl);
    l.x = p.num(zl[k], "x", wl, 0.0f, l.room.empty());
    l.z = p.num(zl[k], "z", wl, 0.0f, l.room.empty());
    l.hx = p.opt(zl[k], "hx", wl, 4.0f);
    l.hz = p.opt(zl[k], "hz", wl, 4.0f);
    l.yaw = p.opt(zl[k], "yaw", wl, 0.0f);
    l.to = p.str(zl[k], "to", wl, lead);  // (Phase 77: a guild hall's leads nowhere by itself)
    l.entry = p.str(zl[k], "entry", wl, lead);
    out.push_back(std::move(l));
  }
}

void parse_entries(Parser& p, const json& j, const std::string& w, std::vector<ZoneEntryDef>& out) {
  if (!has(j, "entries")) return;
  if (!j.at("entries").is_array()) return p.error(w + ": entries must be an array");
  const auto& en = j.at("entries");
  for (std::size_t k = 0; k < en.size(); ++k) {
    const std::string we = w + ".entries[" + std::to_string(k) + "]";
    ZoneEntryDef e;
    e.id = p.str(en[k], "id", we);
    e.room = room_of(p, en[k], we);
    e.at.x = p.num(en[k], "x", we, 0.0f, e.room.empty());
    e.at.z = p.num(en[k], "z", we, 0.0f, e.room.empty());
    e.at.yaw = p.opt(en[k], "yaw", we, 0.0f);
    out.push_back(std::move(e));
  }
}

// Room "entrance", "boss" or an index -> room index; -1 if none.
int room_index(const DungeonLayout& d, const std::string& room) {
  if (room == "entrance") return 0;
  if (room == "boss") return d.boss;
  if (room.empty() || room.size() > 3 || !std::all_of(room.begin(), room.end(), [](char ch) { return ch >= '0' && ch <= '9'; })) return -1;
  const int i = std::stoi(room);
  return i < static_cast<int>(d.rooms.size()) ? i : -1;
}

void build_dungeon(ZoneDef& z, std::vector<std::string>& errors) {
  const std::string w = "zone '" + z.id + "': ";
  if (const std::string why = check_dungeon_params(z.dungeon); !why.empty()) {
    errors.push_back(w + "dungeon " + why);
    return;
  }
  auto layout = std::make_shared<DungeonLayout>(generate_dungeon(z.dungeon));
  const DungeonLayout& d = *layout;
  z.min_x = d.min_x();
  z.min_z = d.min_z();
  z.max_x = d.max_x();
  z.max_z = d.max_z();
  const Vec3 entrance = d.room_center(0);
  if (z.safe_spawn.x == 0.0f && z.safe_spawn.z == 0.0f) z.safe_spawn = {entrance.x, 0.0f, entrance.z, 0.0f};
  // Rooms in spawns, entries and zone lines become positions.
  std::vector<MobSpawn> spawns;
  for (auto& s : z.spawns) {
    if (s.room.empty()) {
      spawns.push_back(s);
      continue;
    }
    std::vector<int> rooms;
    for (const int i : s.except)
      if (i < 0 || i >= static_cast<int>(d.rooms.size())) errors.push_back(w + "spawn for '" + s.mob + "' leaves out room " + std::to_string(i) + ", which the layout does not have");
    if (s.room == "all") {
      for (int i = 1; i < static_cast<int>(d.rooms.size()); ++i)
        if (i != d.boss && std::find(s.except.begin(), s.except.end(), i) == s.except.end()) rooms.push_back(i);
    } else if (const int i = room_index(d, s.room); i >= 0) {
      rooms.push_back(i);
    } else {
      errors.push_back(w + "spawn for '" + s.mob + "' names room '" + s.room + "', which the layout does not have");
    }
    for (int i : rooms) {
      MobSpawn r = s;
      const Vec3 c = d.room_center(i);
      r.x = c.x;
      r.z = c.z;
      r.radius = std::min(s.radius > 0.0f ? s.radius : 100.0f, d.room_radius(i));
      spawns.push_back(r);
    }
  }
  z.spawns = std::move(spawns);
  for (auto& e : z.entries) {
    if (e.room.empty()) continue;
    const int i = room_index(d, e.room);
    if (i < 0) {
      errors.push_back(w + "entry '" + e.id + "' names room '" + e.room + "', which the layout does not have");
      continue;
    }
    // Arrive a little to the side of the centre, where the room's exit line is not.
    const Vec3 c = d.room_center(i);
    e.at.x = c.x;
    e.at.z = c.z + d.room_radius(i) * 0.6f;
  }
  for (auto& l : z.zone_lines) {
    if (l.room.empty()) continue;
    const int i = room_index(d, l.room);
    if (i < 0) {
      errors.push_back(w + "zone line '" + l.id + "' names room '" + l.room + "', which the layout does not have");
      continue;
    }
    const Vec3 c = d.room_center(i);
    l.x = c.x;
    l.z = c.z - d.room_radius(i) * 0.6f;
    l.hx = std::min(l.hx, d.tiles.cell);
    l.hz = std::min(l.hz, d.tiles.cell * 0.5f);
  }
  // Phase 30: the furnishing's columns and statues block like any obstacle (after the zone's own, as the
  // client appends them), and the dais raises the ground under it.
  for (const auto& pl : d.pillars) z.obstacles.push_back({d.eighth_x(pl.u), d.eighth_z(pl.v), d.pillar_radius()});
  if (d.has_dais) {
    const float e = d.tiles.cell * 0.125f;
    z.terrain.daises.push_back({d.eighth_x(d.dais.u), d.eighth_z(d.dais.v), static_cast<float>(d.dais.radius) * e,
                                static_cast<float>(d.dais.rim) * e, d.dais_rise()});
  }
  z.layout = std::move(layout);
}

// Phase 33: the zone's roads and streets, which walkers move faster on (tools/route_check.py checks the same
// ranges). Only their lines and widths matter here: the kind (path or street) is the client's to draw.
void parse_roads(Parser& p, const json& j, const std::string& w, std::vector<Road>& out) {
  if (!has(j, "roads")) return;
  const auto& rl = j.at("roads");
  if (!rl.is_array()) return p.error(w + ": roads must be an array of {kind, width, points}");
  const auto sane = [](float v) { return std::isfinite(v) && std::fabs(v) <= 100000.0f; };
  for (std::size_t k = 0; k < rl.size(); ++k) {
    const std::string rw = w + ".roads[" + std::to_string(k) + "]";
    const json& rj = rl[k];
    if (!rj.is_object()) {
      p.error(rw + " must be an object");
      continue;
    }
    Road r;
    const float width = p.num(rj, "width", rw, 5.0f);
    if (!std::isfinite(width) || width < 1.0f || width > 60.0f) {
      p.error(rw + ": width must be 1..60");
      continue;
    }
    r.half_width = width * 0.5f;
    const json& pts = has(rj, "points") ? rj.at("points") : json();
    if (!pts.is_array() || pts.empty() || pts.size() > 256) {
      p.error(rw + ".points must be 1..256 [x, z] pairs");
      continue;
    }
    bool ok = true;
    for (const json& pt : pts) {
      if (!pt.is_array() || pt.size() != 2 || !pt[0].is_number() || !pt[1].is_number() || !sane(pt[0].get<float>()) || !sane(pt[1].get<float>())) {
        p.error(rw + ".points: each must be a finite [x, z]");
        ok = false;
        break;
      }
      r.points.push_back(pt[0].get<float>());
      r.points.push_back(pt[1].get<float>());
    }
    if (!ok) continue;
    r.finish();
    out.push_back(std::move(r));
  }
}

// Phase 25: terrain.rivers and terrain.bridges. Every number finite and of a sane size, as the hills.
void parse_rivers(Parser& p, const json& t, const std::string& w, Terrain& terrain) {
  const auto sane = [](float v) { return std::isfinite(v) && std::fabs(v) <= 100000.0f; };
  const auto in = [](float v, float lo, float hi) { return std::isfinite(v) && v >= lo && v <= hi; };
  if (has(t, "rivers")) {
    const auto& rl = t.at("rivers");
    if (!rl.is_array()) p.error(w + ": rivers must be an array of {points, width, bank, level, depth}");
    for (std::size_t k = 0; rl.is_array() && k < rl.size(); ++k) {
      const std::string rw = w + ".rivers[" + std::to_string(k) + "]";
      const json& rj = rl[k];
      if (!rj.is_object()) {
        p.error(rw + " must be an object");
        continue;
      }
      River r;
      r.width = p.opt(rj, "width", rw, r.width);
      r.bank = p.opt(rj, "bank", rw, r.bank);
      r.level = p.opt(rj, "level", rw, r.level);
      r.depth = p.opt(rj, "depth", rw, r.depth);
      bool ok = in(r.width, 2.0f, 60.0f) && in(r.bank, 0.5f, 40.0f) && sane(r.level) && in(r.depth, 0.2f, 10.0f);
      if (!ok) p.error(rw + ": width 2..60, bank 0.5..40, depth 0.2..10 and a finite level");
      const json& pts = has(rj, "points") ? rj.at("points") : json();
      if (!pts.is_array() || pts.size() < 2 || pts.size() > 256) {
        p.error(rw + ".points must be 2..256 [x, z] pairs");
        continue;
      }
      for (const json& pt : pts) {
        if (!pt.is_array() || pt.size() != 2 || !pt[0].is_number() || !pt[1].is_number() || !sane(pt[0].get<float>()) || !sane(pt[1].get<float>())) {
          p.error(rw + ".points: each must be a finite [x, z]");
          ok = false;
          break;
        }
        r.points.push_back(pt[0].get<float>());
        r.points.push_back(pt[1].get<float>());
      }
      if (!ok) continue;
      r.finish();
      terrain.rivers.push_back(std::move(r));
    }
  }
  if (has(t, "bridges")) {
    const auto& bl = t.at("bridges");
    if (!bl.is_array()) p.error(w + ": bridges must be an array of {x, z, yaw, length, width, deck}");
    for (std::size_t k = 0; bl.is_array() && k < bl.size(); ++k) {
      const std::string bw = w + ".bridges[" + std::to_string(k) + "]";
      const json& bj = bl[k];
      if (!bj.is_object()) {
        p.error(bw + " must be an object");
        continue;
      }
      Bridge b;
      b.x = p.num(bj, "x", bw, 0.0f);
      b.z = p.num(bj, "z", bw, 0.0f);
      b.yaw = p.opt(bj, "yaw", bw, 0.0f);
      b.length = p.opt(bj, "length", bw, b.length);
      b.width = p.opt(bj, "width", bw, b.width);
      b.deck = p.num(bj, "deck", bw, 0.0f);
      if (!sane(b.x) || !sane(b.z) || !in(b.yaw, -7.0f, 7.0f) || !in(b.length, 2.0f, 120.0f) || !in(b.width, 1.0f, 20.0f) || !sane(b.deck)) {
        p.error(bw + ": finite x, z and deck, yaw -7..7, length 2..120, width 1..20");
        continue;
      }
      terrain.bridges.push_back(b);
    }
  }
}

void hash_zone(ZoneDef& z) {
  LayoutHash h;
  h.add_cm(z.min_x);
  h.add_cm(z.min_z);
  h.add_cm(z.max_x);
  h.add_cm(z.max_z);
  h.add_cm(z.terrain.base);
  h.add(static_cast<std::int64_t>(z.terrain.hills.size()));
  for (const auto& hl : z.terrain.hills) {
    h.add_cm(hl.x);
    h.add_cm(hl.z);
    h.add_cm(hl.radius);
    h.add_cm(hl.height);
  }
  // Phase 25: only zones with rivers or bridges hash them, so every other zone's hash is as it was.
  if (!z.terrain.rivers.empty() || !z.terrain.bridges.empty()) {
    h.add(static_cast<std::int64_t>(z.terrain.rivers.size()));
    for (const auto& r : z.terrain.rivers) {
      h.add(static_cast<std::int64_t>(r.points.size()));
      for (const float v : r.points) h.add_cm(v);
      h.add_cm(r.width);
      h.add_cm(r.bank);
      h.add_cm(r.level);
      h.add_cm(r.depth);
    }
    h.add(static_cast<std::int64_t>(z.terrain.bridges.size()));
    for (const auto& b : z.terrain.bridges) {
      h.add_cm(b.x);
      h.add_cm(b.z);
      h.add_q(b.yaw, 10000.0);
      h.add_cm(b.length);
      h.add_cm(b.width);
      h.add_cm(b.deck);
    }
  }
  // Phase 33: roads now change how fast walkers move, so a zone with roads hashes them (the others' hashes are
  // as they were).
  if (!z.roads.empty()) {
    h.add(static_cast<std::int64_t>(z.roads.size()));
    for (const auto& r : z.roads) {
      h.add(static_cast<std::int64_t>(r.points.size()));
      for (const float v : r.points) h.add_cm(v);
      h.add_cm(r.half_width);
    }
  }
  // Phase 30: only zones with a dais hash it.
  if (!z.terrain.daises.empty()) {
    h.add(static_cast<std::int64_t>(z.terrain.daises.size()));
    for (const auto& d : z.terrain.daises) {
      h.add_cm(d.x);
      h.add_cm(d.z);
      h.add_cm(d.radius);
      h.add_cm(d.rim);
      h.add_cm(d.rise);
    }
  }
  h.add(static_cast<std::int64_t>(z.obstacles.size()));
  for (const auto& o : z.obstacles) {
    h.add_cm(o.x);
    h.add_cm(o.z);
    h.add_cm(o.radius);
  }
  h.add(static_cast<std::int64_t>(z.walls.size()));
  for (const auto& b : z.walls) {
    h.add_cm(b.x);
    h.add_cm(b.z);
    h.add_cm(b.hx);
    h.add_cm(b.hz);
    h.add_q(b.yaw, 10000.0);
  }
  h.add(z.layout ? static_cast<std::int64_t>(dungeon_hash(*z.layout)) : 0);
  z.layout_hash = h.value();
}

}  // namespace

bool ZoneLineDef::contains(float px, float pz) const {
  const float c = std::cos(yaw);
  const float s = std::sin(yaw);
  const float dx = px - x;
  const float dz = pz - z;
  const float lx = dx * c - dz * s;
  const float lz = dx * s + dz * c;
  return std::fabs(lx) <= hx && std::fabs(lz) <= hz;
}

const ZoneEntryDef* ZoneDef::find_entry(std::string_view entry_id) const {
  for (const auto& e : entries)
    if (e.id == entry_id) return &e;
  return nullptr;
}

const TravelPointDef* Content::find_travel_point(std::string_view id) const {
  for (const auto& t : travel_points)
    if (t.id == id) return &t;
  return nullptr;
}

namespace content_detail {

void parse_room(Parser& p, const json& j, const std::string& w, ZoneDef& z) {
  z.kind = "hall";
  if (!has(j, "bounds")) p.error(w + ": missing 'bounds'");
  else {
    const auto& b = j.at("bounds");
    z.min_x = p.num(b, "min_x", w + ".bounds", 0.0f);
    z.min_z = p.num(b, "min_z", w + ".bounds", 0.0f);
    z.max_x = p.num(b, "max_x", w + ".bounds", 0.0f);
    z.max_z = p.num(b, "max_z", w + ".bounds", 0.0f);
    if (!(z.min_x < z.max_x && z.min_z < z.max_z) || z.max_x - z.min_x > 200.0f || z.max_z - z.min_z > 200.0f) p.error(w + ".bounds: must be 0..200 metres each way");
  }
  z.safe_spawn = p.spawn(j, "safe_spawn", w);
  z.nav_cell = 1.0f;
  if (has(j, "dais")) {
    const auto& d = j.at("dais");
    Dais dais;
    dais.x = p.num(d, "x", w + ".dais", 0.0f);
    dais.z = p.num(d, "z", w + ".dais", 0.0f);
    dais.radius = p.num(d, "radius", w + ".dais", dais.radius);
    dais.rim = p.num(d, "rim", w + ".dais", dais.rim);
    dais.rise = p.num(d, "rise", w + ".dais", dais.rise);
    if (!(dais.rim >= 0.1f && dais.rim < dais.radius && dais.rise >= 0.0f && dais.rise <= 2.0f)) p.error(w + ".dais: rim must be 0.1 up to its radius, rise 0..2");
    else z.terrain.daises.push_back(dais);
  }
  parse_obstacles(p, j, w, z.obstacles);
  parse_walls(p, j, w, z.walls);
  parse_lines(p, j, w, z.zone_lines, false);
  parse_entries(p, j, w, z.entries);
  hash_zone(z);
}

void parse_zones(Parser& p, const ContentDocs& docs, Content& c) {
  // Scene exports first, keyed by zone, merged after the zone's own lists.
  std::map<std::string, const json*, std::less<>> scenes;
  if (const auto* list = p.list(docs.zone_scenes, "scenes", "zones/scenes")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const std::string zid = p.str((*list)[i], "zone", "scenes[" + std::to_string(i) + "]");
      if (!zid.empty() && !scenes.emplace(zid, &(*list)[i]).second) p.error("zones/scenes: two scene exports for zone '" + zid + "'");
    }
  }
  const auto* list = p.list(docs.zones, "zones", "zones");
  if (!list) return;
  for (std::size_t i = 0; i < list->size(); ++i) {
    const auto& j = (*list)[i];
    const std::string w = "zones[" + std::to_string(i) + "]";
    ZoneDef z;
    z.id = p.str(j, "id", w);
    z.name = p.str(j, "name", w);
    z.description = p.str(j, "description", w, false);
    z.kind = p.str(j, "kind", w, false, "outdoor");
    z.persistent = p.boolean(j, "persistent", w, z.kind == "hub" || z.kind == "test", false);
    z.raid = p.boolean(j, "raid", w, false, false);
    // Phase 24: the zone's climate, from its own "climate" or its theme's biome; dungeons have no sky.
    if (has(j, "theme") && j.at("theme").is_object()) z.biome = p.str(j.at("theme"), "biome", w + ".theme", false);
    const bool underground = z.kind == "dungeon" || has(j, "dungeon");
    if (has(j, "climate")) {
      z.climate = p.str(j, "climate", w, false);
      if (underground) p.error(w + ": a dungeon has no weather (drop 'climate')");
      else if (!c.rules.world.find_climate(z.climate)) p.error(w + ": unknown climate '" + z.climate + "' (rules.json world.climates)");
    } else if (!underground) {
      z.climate = c.rules.world.climate_for_biome(z.biome);
    }
    if (underground) z.climate.clear();
    z.level_max = c.rules.max_level;
    if (has(j, "levels")) {
      z.level_min = p.integer(j.at("levels"), "min", w + ".levels", 1);
      z.level_max = p.integer(j.at("levels"), "max", w + ".levels", c.rules.max_level);
    }
    z.has_dungeon = has(j, "dungeon");
    if (z.has_dungeon) {
      const auto& d = j.at("dungeon");
      const std::string wd = w + ".dungeon";
      const int seed = p.integer(d, "seed", wd, 1);
      z.dungeon.seed = static_cast<std::uint32_t>(seed < 0 ? 1 : seed);
      z.dungeon.rooms = p.integer(d, "rooms", wd, 8);
      z.dungeon.cell = p.opt(d, "cell", wd, z.dungeon.cell);
      z.dungeon.sector = p.integer(d, "sector", wd, z.dungeon.sector, false);
      z.dungeon.min_room = p.integer(d, "min_room", wd, z.dungeon.min_room, false);
      z.dungeon.max_room = p.integer(d, "max_room", wd, z.dungeon.max_room, false);
      z.dungeon.corridor = p.integer(d, "corridor", wd, z.dungeon.corridor, false);
      z.dungeon.columns = p.integer(d, "columns", wd, z.dungeon.columns, false);
      z.dungeon.alcoves = p.integer(d, "alcoves", wd, z.dungeon.alcoves, false);
      if (has(d, "dais")) {
        if (!d.at("dais").is_boolean()) p.error(wd + ".dais must be true or false");
        else z.dungeon.dais = d.at("dais").get<bool>();
      }
    } else if (has(j, "bounds")) {
      const auto& b = j.at("bounds");
      z.min_x = p.num(b, "min_x", w + ".bounds", 0.0f);
      z.min_z = p.num(b, "min_z", w + ".bounds", 0.0f);
      z.max_x = p.num(b, "max_x", w + ".bounds", 0.0f);
      z.max_z = p.num(b, "max_z", w + ".bounds", 0.0f);
    } else {
      p.error(w + ": missing 'bounds'");
    }
    z.ground_y = p.num(j, "ground_y", w, 0.0f, false);
    z.terrain.base = z.ground_y;
    if (has(j, "terrain")) {
      const auto& t = j.at("terrain");
      z.terrain.base = p.opt(t, "base", w + ".terrain", z.ground_y);
      z.ground_y = z.terrain.base;
      if (has(t, "hills")) {
        const auto& hl = t.at("hills");
        if (!hl.is_array()) p.error(w + ".terrain: hills must be an array of [x, z, radius, height]");
        for (std::size_t k = 0; hl.is_array() && k < hl.size(); ++k) {
          const auto& h = hl[k];
          if (!h.is_array() || h.size() != 4 || !std::all_of(h.begin(), h.end(), [](const json& v) { return v.is_number(); })) {
            p.error(w + ".terrain.hills[" + std::to_string(k) + "]: must be [x, z, radius, height]");
            continue;
          }
          const Hill hill{h[0].get<float>(), h[1].get<float>(), h[2].get<float>(), h[3].get<float>()};
          // Phase 19 (audit M12): finite and of a sane size (a huge number becomes inf, which hashing and
          // the ground height cannot take).
          const auto sane = [](float v) { return std::isfinite(v) && std::fabs(v) <= 100000.0f; };
          if (!sane(hill.x) || !sane(hill.z) || !sane(hill.radius) || !sane(hill.height) || hill.radius <= 0.0f) {
            p.error(w + ".terrain.hills[" + std::to_string(k) + "]: values must be finite, radius above 0");
            continue;
          }
          z.terrain.hills.push_back(hill);
        }
      }
      parse_rivers(p, t, w + ".terrain", z.terrain);
    }
    if (has(j, "safe_spawn") || !z.has_dungeon) z.safe_spawn = p.spawn(j, "safe_spawn", w);
    z.interest_radius = p.opt(j, "interest_radius", w, 80.0f);
    z.say_radius = p.opt(j, "say_radius", w, 60.0f);
    z.nav_cell = p.opt(j, "nav_cell", w, 2.0f);
    z.scene = p.str(j, "scene", w, false);
    parse_spawns(p, j, w, z.spawns);
    parse_obstacles(p, j, w, z.obstacles);
    parse_roads(p, j, w, z.roads);
    parse_walls(p, j, w, z.walls);
    parse_lines(p, j, w, z.zone_lines);
    parse_entries(p, j, w, z.entries);
    if (auto it = scenes.find(z.id); it != scenes.end()) {
      const json& sj = *it->second;
      const std::string ws = "scene '" + z.id + "'";
      parse_spawns(p, sj, ws, z.spawns);
      parse_obstacles(p, sj, ws, z.obstacles);
      parse_walls(p, sj, ws, z.walls);
      parse_lines(p, sj, ws, z.zone_lines);
      parse_entries(p, sj, ws, z.entries);
      if (has(sj, "npcs") && sj.at("npcs").is_array()) {
        for (const auto& n : sj.at("npcs")) {
          NpcPlacement pl;
          pl.npc = p.str(n, "id", ws + ".npcs");
          pl.x = p.num(n, "x", ws + ".npcs", 0.0f);
          pl.z = p.num(n, "z", ws + ".npcs", 0.0f);
          pl.yaw = p.opt(n, "yaw", ws + ".npcs", 0.0f);
          z.npc_placements.push_back(std::move(pl));
        }
      }
      scenes.erase(it);
    } else if (!z.scene.empty() && !docs.zone_scenes.is_null()) {
      p.error(w + ": scene '" + z.scene + "' has no export in zones/scenes (run tools/export_zones.sh)");
    }
    c.zones.push_back(std::move(z));
  }
  for (const auto& [zid, sj] : scenes) p.error("zones/scenes: export for unknown zone '" + zid + "'");
}

void parse_travel(Parser& p, const ContentDocs& docs, Content& c) {
  const auto* list = p.list(docs.travel, "points", "travel.json");
  if (!list) return;
  for (std::size_t i = 0; i < list->size(); ++i) {
    const auto& j = (*list)[i];
    const std::string w = "travel.points[" + std::to_string(i) + "]";
    TravelPointDef t;
    t.id = p.str(j, "id", w);
    t.name = p.str(j, "name", w);
    t.zone = p.str(j, "zone", w);
    t.at.x = p.num(j, "x", w, 0.0f);
    t.at.z = p.num(j, "z", w, 0.0f);
    t.at.yaw = p.opt(j, "yaw", w, 0.0f);
    c.travel_points.push_back(std::move(t));
  }
}

void finish_dungeon(ZoneDef& z, std::vector<std::string>& errors) {
  if (z.has_dungeon) build_dungeon(z, errors);
  // Ground height everywhere from the terrain.
  z.safe_spawn.y = z.ground_at(z.safe_spawn.x, z.safe_spawn.z);
  hash_zone(z);
}

void finalize_world(Content& c, std::vector<std::string>& errors) {
  for (auto& z : c.zones) {
    finish_dungeon(z, errors);
  }
  // Scene placements move their NPCs into that zone; an NPC stands in one place only.
  std::map<std::string, std::string, std::less<>> placed_in;
  for (const auto& z : c.zones)
    for (const auto& pl : z.npc_placements) {
      if (auto [it, fresh] = placed_in.emplace(pl.npc, z.id); !fresh) {
        errors.push_back("zone '" + z.id + "': scene places npc '" + pl.npc + "', which the scene of '" + it->second + "' already places");
        continue;
      }
      auto it = std::find_if(c.npcs.begin(), c.npcs.end(), [&](const NpcDef& n) { return n.id == pl.npc; });
      if (it == c.npcs.end()) {
        errors.push_back("zone '" + z.id + "': scene places unknown npc '" + pl.npc + "'");
        continue;
      }
      it->zone = z.id;
      it->x = pl.x;
      it->z = pl.z;
      it->yaw = pl.yaw;
    }
}

void validate_world(const Content& c, std::vector<std::string>& e) {
  auto inside = [](const ZoneDef& z, float x, float zz) { return x >= z.min_x && x <= z.max_x && zz >= z.min_z && zz <= z.max_z; };
  // Each zone's collision is built once, on first use (Phase 35: a patrol's road is checked every metre).
  std::unordered_map<const ZoneDef*, std::unique_ptr<CollisionMap>> maps;
  auto map_of = [&maps](const ZoneDef& z) -> const CollisionMap& {
    auto& map = maps[&z];
    if (!map) map = std::make_unique<CollisionMap>(z.obstacles, z.walls, z.layout ? z.layout->tiles : TileGrid{});
    return *map;
  };
  auto blocked = [&map_of](const ZoneDef& z, float x, float zz) { return map_of(z).overlaps(x, zz, 0.3f); };
  for (const auto& z : c.zones) {
    const std::string w = "zone '" + z.id + "': ";
    if (!known_zone_kind(z.kind)) e.push_back(w + "kind must be hub, outdoor, dungeon or test");
    if (z.kind == "dungeon" && !z.has_dungeon && z.walls.empty()) e.push_back(w + "a dungeon needs a 'dungeon' layout or walls");
    if (!z.has_dungeon) {
      // A room only means something in a generated layout (it would silently become (0, 0) elsewhere).
      for (const auto& sp : z.spawns)
        if (!sp.room.empty()) e.push_back(w + "spawn for '" + sp.mob + "' names a room, but the zone has no dungeon layout");
      for (const auto& en : z.entries)
        if (!en.room.empty()) e.push_back(w + "entry '" + en.id + "' names a room, but the zone has no dungeon layout");
      for (const auto& l : z.zone_lines)
        if (!l.room.empty()) e.push_back(w + "zone line '" + l.id + "' names a room, but the zone has no dungeon layout");
    }
    if (z.level_min < 1 || z.level_max < z.level_min || z.level_max > c.rules.max_level) e.push_back(w + "levels must satisfy 1 <= min <= max <= max_level");
    if (!(z.min_x < z.max_x && z.min_z < z.max_z)) e.push_back(w + "bounds min must be < max");
    if ((z.max_x - z.min_x) > 4000.0f || (z.max_z - z.min_z) > 4000.0f) e.push_back(w + "a zone may be at most 4 km across");
    if (z.interest_radius < 10.0f || z.interest_radius > 500.0f) e.push_back(w + "interest_radius must be 10..500");
    if (z.say_radius <= 0.0f) e.push_back(w + "say_radius must be > 0");
    if (z.nav_cell < 0.5f || z.nav_cell > 8.0f) e.push_back(w + "nav_cell must be 0.5..8");
    const auto& s = z.safe_spawn;
    if (!inside(z, s.x, s.z)) e.push_back(w + "safe_spawn is outside bounds");
    else if (blocked(z, s.x, s.z)) e.push_back(w + "safe_spawn is inside a wall or obstacle");
    if (z.obstacles.size() > 4000) e.push_back(w + "at most 4000 obstacles");
    if (z.walls.size() > 2000) e.push_back(w + "at most 2000 walls");
    if (z.terrain.hills.size() > 256) e.push_back(w + "at most 256 hills");
    for (const auto& h : z.terrain.hills)
      if (h.radius < 1.0f || h.radius > 2000.0f || std::fabs(h.height) > 200.0f) e.push_back(w + "hill radius must be 1..2000 and |height| <= 200");
    for (const auto& o : z.obstacles)
      if (o.radius <= 0.0f || o.radius > 100.0f) e.push_back(w + "obstacle radius must be (0, 100]");
    for (const auto& b : z.walls)
      if (b.hx <= 0.0f || b.hz <= 0.0f || b.hx > 500.0f || b.hz > 500.0f) e.push_back(w + "wall half extents must be (0, 500]");
    for (const auto& sp : z.spawns) {
      if (!c.find_mob(sp.mob)) e.push_back(w + "spawn references unknown mob '" + sp.mob + "'");
      if (sp.count < 1 || sp.count > 20) e.push_back(w + "spawn count for '" + sp.mob + "' must be 1..20");
      if (sp.radius < 0.0f || sp.radius > 100.0f) e.push_back(w + "spawn radius for '" + sp.mob + "' must be 0..100");
      if (!inside(z, sp.x, sp.z)) e.push_back(w + "spawn for '" + sp.mob + "' is outside bounds");
      if (!sp.rare.empty()) {
        const MobDef* r = c.find_mob(sp.rare);
        if (!r) e.push_back(w + "spawn for '" + sp.mob + "' has unknown rare '" + sp.rare + "'");
        else if (!r->named) e.push_back(w + "rare '" + sp.rare + "' must be marked named");
        if (sp.rare_chance <= 0.0f || sp.rare_chance > 1.0f) e.push_back(w + "rare_chance must be in (0, 1]");
      }
      // Phase 35: a patrol walks a stretch of one of the zone's roads, every point of it open ground.
      if (sp.road != -1) {
        const std::string wp = w + "patrol of '" + sp.mob + "' ";
        if (sp.road < 0 || static_cast<std::size_t>(sp.road) >= z.roads.size()) {
          e.push_back(wp + "names road " + std::to_string(sp.road) + ", which the zone does not have");
        } else {
          const Road& r = z.roads[static_cast<std::size_t>(sp.road)];
          const int n = static_cast<int>(r.points.size() / 2);
          if (sp.road_from < 0 || sp.road_to >= n || sp.road_from >= sp.road_to) {
            e.push_back(wp + "needs 0 <= from < to < " + std::to_string(n) + " (the road's points)");
          } else {
            // Every point is inside the zone, and a mob's body walks the whole way between them touching
            // nothing (the zone is convex, so two points inside keep the stretch between them inside).
            for (int i = sp.road_from; i <= sp.road_to; ++i) {
              const std::size_t k = 2 * static_cast<std::size_t>(i);
              const float px = r.points[k];
              const float pz = r.points[k + 1];
              const float qx = i < sp.road_to ? r.points[k + 2] : px;
              const float qz = i < sp.road_to ? r.points[k + 3] : pz;
              if (!inside(z, px, pz) || !inside(z, qx, qz) || !map_of(z).sweep_clear(px, pz, qx, qz, kPatrolBody)) {
                e.push_back(wp + "crosses a wall, an obstacle or the zone's edge after point " + std::to_string(i));
                break;
              }
            }
          }
        }
        if (sp.count > 4) e.push_back(wp + "is at most 4 strong");
        if (z.is_dungeon() || !sp.room.empty()) e.push_back(wp + "is outdoors only (dungeons have no roads)");
      }
      // Phase 36: a route of its own: 2..24 waypoints inside the zone, every leg (and the loop's closing one) open
      // ground for a mob's body, as for a road.
      if (!sp.route.empty()) {
        const std::string wp = w + "route of '" + sp.mob + "' ";
        const int n = static_cast<int>(sp.route.size() / 2);
        if (n < 2 || n > 24) e.push_back(wp + "needs 2..24 points");
        else if (sp.loop && n < 3) e.push_back(wp + "needs 3 or more points to loop");
        // Every point inside the zone before any leg is swept (a wild coordinate never reaches the sweep).
        bool points_ok = n <= 24;
        for (int i = 0; i < n && points_ok; ++i) {
          const std::size_t k = 2 * static_cast<std::size_t>(i);
          if (!inside(z, sp.route[k], sp.route[k + 1])) {
            e.push_back(wp + "point " + std::to_string(i) + " is outside bounds");
            points_ok = false;
          }
        }
        for (int i = 0; i < n && points_ok; ++i) {
          const std::size_t k = 2 * static_cast<std::size_t>(i);
          const float px = sp.route[k];
          const float pz = sp.route[k + 1];
          const bool last = i + 1 == n;
          if (last && !sp.loop) break;
          const float qx = last ? sp.route[0] : sp.route[k + 2];
          const float qz = last ? sp.route[1] : sp.route[k + 3];
          if (!map_of(z).sweep_clear(px, pz, qx, qz, kPatrolBody)) {
            e.push_back(wp + "crosses a wall or an obstacle after point " + std::to_string(i));
            break;
          }
        }
        if (sp.count > 4) e.push_back(wp + "is at most 4 strong");
        if (z.is_dungeon() || !sp.room.empty()) e.push_back(wp + "is outdoors only");
        // Phase 54: tasks at its waypoints: one for each, on a lingering route of one townsperson, which holds one of its
        // own loads at each (it carries nothing else about), faces something within reach and says its own chores.
        if (!sp.tasks.empty()) {
          const MobDef* md = c.find_mob(sp.mob);
          const int bi = md ? c.social.find_barks(md->barks) : -1;
          const BarkSet* bs = bi >= 0 ? &c.social.barks[static_cast<std::size_t>(bi)] : nullptr;
          if (sp.tasks.size() != static_cast<std::size_t>(n)) e.push_back(wp + "needs one task (or null) for each of its " + std::to_string(n) + " points");
          if (!sp.linger) e.push_back(wp + "has tasks: it must linger at its points");
          if (sp.count != 1) e.push_back(wp + "has tasks: it is walked by one alone");
          if (md && (md->loads.empty() || md->keeps_load)) e.push_back(wp + "has tasks: its mob must carry loads about (and not keep one)");
          for (std::size_t i = 0; i < sp.tasks.size() && i < static_cast<std::size_t>(n); ++i) {
            const auto& t = sp.tasks[i];
            if (!t.set) continue;
            const std::string wt = wp + "task " + std::to_string(i) + " ";
            const float d = std::hypot(t.face_x - sp.route[2 * i], t.face_z - sp.route[2 * i + 1]);
            if (!std::isfinite(d) || d < 0.3f || d > 3.0f) e.push_back(wt + "must face something 0.3..3 m from its point");
            else if (map_of(z).sweep_clear(t.face_x, t.face_z, t.face_x, t.face_z, 0.3f))
              e.push_back(wt + "faces nothing solid (a wall or an obstacle within 0.3 m of where it looks)");
            if (!std::isfinite(t.work) || t.work < 1.0f || t.work > 60.0f) e.push_back(wt + "work must be 1..60 seconds");
            const auto a_load = [&](const std::string& v) { return v.empty() || (md && std::find(md->loads.begin(), md->loads.end(), v) != md->loads.end()); };
            if (!a_load(t.hold)) e.push_back(wt + "holds '" + t.hold + "', which is not one of '" + sp.mob + "''s loads");
            if (!a_load(t.then)) e.push_back(wt + "then carries '" + t.then + "', which is not one of '" + sp.mob + "''s loads");
            if (!t.say.empty() && (!bs || !bs->chore(t.say))) e.push_back(wt + "says '" + t.say + "', which its barks have no chores list for");
          }
        }
      }
      // Phase 39: a camp sleeps round its fire: outdoors, staying put (no patrol), out at every hour, at most eight
      // round one fire, and every seat open ground for a body inside the zone.
      if (sp.camp) {
        const std::string wc = w + "camp of '" + sp.mob + "' ";
        if (z.is_dungeon() || !sp.room.empty()) e.push_back(wc + "is outdoors only");
        if (sp.patrols()) e.push_back(wc + "stays at its fire (no patrol)");
        if (sp.hours != SpawnHours::Any) e.push_back(wc + "is out at every hour (hours any)");
        if (sp.count > 8) e.push_back(wc + "sleeps at most 8 round its fire");
        else
          for (int i = 0; i < sp.count; ++i) {
            const auto [sx, sz] = camp_seat(sp, i, c.social.camp_seat_radius);
            if (!inside(z, sx, sz) || !map_of(z).sweep_clear(sx, sz, sx, sz, kPatrolBody)) {
              e.push_back(wc + "seat " + std::to_string(i) + " is outside the zone or inside a wall or obstacle");
              break;
            }
          }
      }
    }
    std::set<std::string> ids;
    for (const auto& en : z.entries) {
      if (!ids.insert(en.id).second) e.push_back(w + "entry '" + en.id + "' is defined twice");
      if (!inside(z, en.at.x, en.at.z)) e.push_back(w + "entry '" + en.id + "' is outside bounds");
      else if (blocked(z, en.at.x, en.at.z)) e.push_back(w + "entry '" + en.id + "' is inside a wall or obstacle");
      for (const auto& l : z.zone_lines)
        if (l.contains(en.at.x, en.at.z)) e.push_back(w + "entry '" + en.id + "' lies inside zone line '" + l.id + "' (players would bounce)");
    }
    ids.clear();
    for (const auto& l : z.zone_lines) {
      if (!ids.insert(l.id).second) e.push_back(w + "zone line '" + l.id + "' is defined twice");
      if (l.hx <= 0.0f || l.hz <= 0.0f || l.hx > 200.0f || l.hz > 200.0f) e.push_back(w + "zone line '" + l.id + "' half extents must be (0, 200]");
      if (!inside(z, l.x, l.z)) e.push_back(w + "zone line '" + l.id + "' is outside bounds");
      const ZoneDef* to = c.find_zone(l.to);
      if (!to) e.push_back(w + "zone line '" + l.id + "' leads to unknown zone '" + l.to + "'");
      else if (!to->find_entry(l.entry)) e.push_back(w + "zone line '" + l.id + "' arrives at unknown entry '" + l.entry + "' in '" + l.to + "'");
      if (l.contains(z.safe_spawn.x, z.safe_spawn.z)) e.push_back(w + "safe_spawn lies inside zone line '" + l.id + "'");
    }
  }
  // Factions: every mob's and service NPC's faction exists; hits and race adjustments name real things.
  std::set<std::string> f_ids;
  for (const auto& f : c.factions) {
    const std::string w = "faction '" + f.id + "': ";
    if (!f_ids.insert(f.id).second) e.push_back(w + "defined twice");
    if (f.base < kFactionMin || f.base > kFactionMax) e.push_back(w + "default must be within -2000..2000");
    for (const auto& [race, v] : f.race_mods) {
      if (!c.find_race(race)) e.push_back(w + "race_mods names unknown race '" + race + "'");
      if (v < -2000 || v > 2000) e.push_back(w + "race_mods must be within -2000..2000");
    }
    for (const auto& [other, v] : f.hits) {
      if (!c.find_faction(other)) e.push_back(w + "hits name unknown faction '" + other + "'");
      if (v < -500 || v > 500) e.push_back(w + "a hit must be within -500..500");
    }
  }
  if (!c.factions.empty()) {
    for (const auto& m : c.mobs)
      if (!c.find_faction(m.faction)) e.push_back("mob '" + m.id + "': unknown faction '" + m.faction + "'");
  }
  for (const auto& n : c.npcs) {
    if (!n.faction.empty() && !c.find_faction(n.faction)) e.push_back("npc '" + n.id + "': unknown faction '" + n.faction + "'");
    // Phase 15: only a raid enters a raid dungeon, so nobody may bind there (a bind is a way back in).
    const ZoneDef* home = c.find_zone(n.zone);
    if (home && home->raid && std::any_of(n.travel.begin(), n.travel.end(), [](const TravelOptionDef& t) { return t.dest == "bind"; }))
      e.push_back("npc '" + n.id + "': nobody may bind in a raid dungeon ('" + n.zone + "')");
  }
  // Mob spells: cast at players (target enemy), or at the caster's allies (target friendly, Phase 15:
  // heals and buffs that support specials cast); never learned. Specials name them and their adds.
  std::set<std::string> ms_ids;
  for (const auto& a : c.mob_spells) {
    const std::string w = "mob spell '" + a.id + "': ";
    if (!ms_ids.insert(a.id).second) e.push_back(w + "defined twice");
    if (c.find_spell(a.id) || c.find_ability(a.id) || c.find_item_effect(a.id)) e.push_back(w + "id is also a spell, ability or item effect id");
    const bool friendly = a.target == TargetType::Friendly;
    if (a.target != TargetType::Enemy && !friendly)
      e.push_back(w + "target must be enemy (cast at players) or friendly (cast at the mob's allies)");
    if (a.effects.empty()) e.push_back(w + "needs at least one effect");
    for (const auto& ef : a.effects) {
      bool fits = false;
      switch (ef.type) {
        case EffectType::Damage:
        case EffectType::Dot:
        case EffectType::Debuff:
        case EffectType::Slow:
        case EffectType::Snare:
        case EffectType::Root:
        case EffectType::Stun:
        case EffectType::Fear:
        case EffectType::Mez:
          fits = !friendly;
          break;
        case EffectType::Heal:
        case EffectType::Hot:
        case EffectType::Buff:
          fits = friendly;
          break;
        default:
          break;
      }
      if (!fits)
        e.push_back(w + (friendly ? "friendly mob spells only heal, heal over time or buff"
                                  : "mob spells only damage, damage over time, debuff, slow, snare, root, stun, fear or mesmerize"));
      if (ef.type == EffectType::Damage && (ef.base <= 0.0f || ef.base > 100000.0f)) e.push_back(w + "damage must be 1..100000");
      if ((ef.type == EffectType::Heal || ef.type == EffectType::Hot) && (ef.base <= 0.0f || ef.base > 100000.0f))
        e.push_back(w + "healing must be 1..100000");
    }
  }
  for (const auto& m : c.mobs) {
    const std::string w = "mob '" + m.id + "': ";
    if (m.specials.size() > kMaxMobSpecials) e.push_back(w + "at most " + std::to_string(kMaxMobSpecials) + " specials");
    if (m.boss && !m.named) e.push_back(w + "a boss must also be named");
    if (!(m.spell_mult > 0.0f && m.spell_mult <= 10.0f)) e.push_back(w + "spell_mult must be over 0, and 10 at the most");
    float last_stage = 1.0f;
    std::size_t stages = 0;
    for (const auto& s : m.specials) {
      // Phase 61: stages, in the order they come, and what is used only in part of the fight.
      if (s.type == MobSpecialType::Stage) {
        if (!(s.below > 0.0f && s.below < last_stage)) e.push_back(w + "stages need 'below' falling from under 1 toward 0, in the order listed");
        else last_stage = s.below;
        if (s.name.empty() || s.name.size() > 48) e.push_back(w + "a stage needs a name of at most 48 characters");
        if (++stages == kMaxFightStages + 1) e.push_back(w + "at most " + std::to_string(kMaxFightStages) + " stages");
      } else if (!s.name.empty()) {
        e.push_back(w + "only a stage has a name");
      }
      if (s.from != 1.0f || s.until != 0.0f) {
        if (s.type == MobSpecialType::Stage || s.type == MobSpecialType::Adds || s.type == MobSpecialType::Enrage || s.type == MobSpecialType::EnrageTimer || s.type == MobSpecialType::Bond)
          e.push_back(w + "'from' and 'until' are for what it does over and over (not stage, adds, enrage, enrage_timer or bond)");
        if (!(s.until >= 0.0f && s.until < s.from && s.from <= 1.0f)) e.push_back(w + "'from' and 'until' must satisfy 0 <= until < from <= 1");
      }
      const bool supports = s.type == MobSpecialType::Support;
      const bool casts = s.type == MobSpecialType::Proc || s.type == MobSpecialType::Cast || s.type == MobSpecialType::Aoe || supports;
      const AbilityDef* spell = casts ? c.find_mob_spell(s.effect) : nullptr;
      if (casts && !spell) e.push_back(w + "special names unknown mob spell '" + s.effect + "'");
      if (spell && supports != (spell->target == TargetType::Friendly))
        e.push_back(w + (supports ? "support casts a friendly mob spell (a heal or buff)" : "proc, cast and aoe cast enemy mob spells"));
      if (!casts && !s.effect.empty()) e.push_back(w + "only proc, cast, aoe and support specials name an effect");
      if (supports && (s.every < 2.0f || s.every > 600.0f)) e.push_back(w + "support needs 'every' of 2..600 seconds");
      if (supports && (s.range <= 0.0f || s.range > 100.0f)) e.push_back(w + "support needs a range of (0, 100]");
      if (supports && (s.below < 0.0f || s.below >= 1.0f)) e.push_back(w + "support 'below' (heal allies under this health) must be in [0, 1)");
      if ((s.type == MobSpecialType::Proc || s.type == MobSpecialType::Rampage) && (s.chance <= 0.0f || s.chance > 1.0f))
        e.push_back(w + "proc and rampage need a chance in (0, 1]");
      if ((s.type == MobSpecialType::Cast || s.type == MobSpecialType::Aoe || s.type == MobSpecialType::Summon) && (s.every < 2.0f || s.every > 600.0f))
        e.push_back(w + "cast, aoe and summon need 'every' of 2..600 seconds");
      if ((s.type == MobSpecialType::Aoe || s.type == MobSpecialType::Summon) && (s.range <= 0.0f || s.range > 100.0f))
        e.push_back(w + "aoe and summon need a range of (0, 100]");
      // Phase 60: a strike (an aoe with a wind-up) is one everybody can walk out of.
      const bool plain = s.shape == StrikeShape::Circle && s.width == 0.0f && s.arms == 1 && s.spots == 1 && !s.charge;
      if (s.warn == 0.0f && !plain) e.push_back(w + "shape, width, arms, spots and charge need a wind-up ('warn')");
      if (s.warn != 0.0f) {
        const bool round = s.shape == StrikeShape::Circle || s.shape == StrikeShape::Ring;
        const bool armed = s.shape == StrikeShape::Cone || s.shape == StrikeShape::Line;
        if (s.type != MobSpecialType::Aoe) e.push_back(w + "only an aoe special has a wind-up ('warn')");
        const bool gathers = s.kind != StrikeKind::Leave;  // Phase 85: more time to come from further off
        if (!(s.warn >= 1.0f && s.warn <= (gathers ? 9.0f : 6.0f))) e.push_back(w + (gathers ? "warn must be 1..9 seconds" : "warn must be 1..6 seconds"));
        else if (s.warn >= s.every) e.push_back(w + "warn must be shorter than 'every'");
        if (s.shape == StrikeShape::Circle && s.width != 0.0f) e.push_back(w + "a circle has no width");
        if (s.shape == StrikeShape::Ring && !(s.width >= 2.0f && s.width < s.range)) e.push_back(w + "a ring's width (its safe middle) must be 2 metres or more and under its range");
        if (s.shape == StrikeShape::Cone && !(s.width >= 10.0f && s.width <= 180.0f)) e.push_back(w + "a cone's width must be 10..180 degrees");
        if (s.shape == StrikeShape::Cone && s.width * static_cast<float>(s.arms) > 270.0f) e.push_back(w + "cones may cover at most 270 degrees together");
        if (s.shape == StrikeShape::Line && !(s.width >= 1.0f && s.width <= 20.0f)) e.push_back(w + "a line's width must be 1..20 metres");
        if (s.arms < 1 || s.arms > kMaxStrikeAreas || (round && s.arms != 1)) e.push_back(w + "a cone or line may have 1..8 arms, other shapes one");
        if (s.spots < 1 || s.spots > kMaxStrikeAreas || (s.spots != 1 && s.kind != StrikeKind::Hold && (s.shape != StrikeShape::Circle || s.on_self)))
          e.push_back(w + "a circle round the target may mark 1..8 spots, other strikes one");
        if (s.charge && (s.shape != StrikeShape::Line || s.arms != 1)) e.push_back(w + "a charge is a line with one arm");
        if (armed && s.on_self) e.push_back(w + "a cone or line starts at the mob and goes for its target: it has no center");
        if (s.shape == StrikeShape::Ring && !s.on_self) e.push_back(w + "a ring lies round the mob (center self)");
        if (gathers) {
          if (s.shape != StrikeShape::Circle) e.push_back(w + "what people are to stand in is a circle");
          if (s.kind == StrikeKind::Share && (s.on_self || s.spots != 1)) e.push_back(w + "a shared strike is one circle at its target");
          if (s.kind == StrikeKind::Hold && !s.on_self) e.push_back(w + "marks to hold lie round the mob (center self)");
          if (s.kind == StrikeKind::Hold && !(s.need >= 1 && s.need <= 6)) e.push_back(w + "marks to hold need 'need' of 1..6 people in each");
          if (s.kind == StrikeKind::Hold && static_cast<std::int64_t>(s.need) * s.spots > kFewestRaiders) e.push_back(w + "its marks need more people than the smallest raid has");
          if (s.kind == StrikeKind::Hold && !(s.apart > s.range && s.apart <= 25.0f)) e.push_back(w + "marks to hold lie 'apart' metres off: more than their range, 25 at the most");
          if (s.kind == StrikeKind::Hold && s.spots > 1 && 2.0f * s.apart * std::sin(kPi / static_cast<float>(s.spots)) < 2.0f * s.range + 1.0f)
            e.push_back(w + "its marks would run into each other: further apart, or fewer, or smaller");
          if (const float least = strike_least_gathering(c.rules.movement.run_speed); s.warn < least - 0.005f)
            e.push_back(w + "nobody could get there in time: warn must be at least " + std::to_string(least).substr(0, 4) + " seconds");
        } else if (const float least = strike_least_warning(s.shape, s.range, s.width, std::max(1, s.arms), c.rules.movement.run_speed); s.warn < least - 0.005f)
          e.push_back(w + "nobody could walk out of this strike in time: warn must be at least " + std::to_string(least).substr(0, 4) + " seconds");
      }
      if (s.warn == 0.0f && s.kind != StrikeKind::Leave) e.push_back(w + "a kind of strike needs a wind-up ('warn')");
      if (s.kind != StrikeKind::Hold && (s.need != 0 || s.apart != 0.0f)) e.push_back(w + "'need' and 'apart' are for marks to hold");
      if (s.stacks != 1) {
        if (s.type != MobSpecialType::Proc && s.type != MobSpecialType::Cast) e.push_back(w + "only a proc or cast lays its effect on again and again ('stacks')");
        if (s.stacks < 2 || s.stacks > 20) e.push_back(w + "stacks must be 2..20");
        if (spell && std::any_of(spell->effects.begin(), spell->effects.end(), [](const EffectDef& x) { return x.type != EffectType::Debuff && x.type != EffectType::Dot && x.type != EffectType::Damage; }))
          e.push_back(w + "what stacks up is a debuff or damage over time");
        if (spell && !spell->has(EffectType::Debuff) && !spell->has(EffectType::Dot)) e.push_back(w + "what stacks up has to last");
      }
      if (s.type == MobSpecialType::Bond) {  // Phase 85
        const MobDef* twin = c.find_mob(s.mob);
        if (!twin || twin == &m) e.push_back(w + "its bond is with unknown mob '" + s.mob + "'");
        else if (std::none_of(twin->specials.begin(), twin->specials.end(), [&](const MobSpecial& x) { return x.type == MobSpecialType::Bond && x.mob == m.id; }))
          e.push_back(w + "'" + s.mob + "' is not bound to it in turn");
        if (!(s.seconds >= 5.0f && s.seconds <= 60.0f)) e.push_back(w + "a bond needs 'seconds' of 5..60");
        if (!(s.value > 0.0f && s.value <= 1.0f)) e.push_back(w + "a bond needs the 'value' of its health (0, 1] it gets up with");
      }
      if (s.type == MobSpecialType::Enrage && (s.below <= 0.0f || s.below >= 1.0f)) e.push_back(w + "enrage needs 'below' in (0, 1)");
      if ((s.type == MobSpecialType::Enrage || s.type == MobSpecialType::EnrageTimer) && (s.value <= 0.0f || s.value > 1000.0f))
        e.push_back(w + "enrage value (extra damage %) must be (0, 1000]");
      if (s.type == MobSpecialType::EnrageTimer && (s.seconds < 10.0f || s.seconds > 3600.0f)) e.push_back(w + "enrage_timer needs 'seconds' of 10..3600");
      if (s.type == MobSpecialType::Adds) {
        const MobDef* add = c.find_mob(s.mob);
        if (!add) e.push_back(w + "adds name unknown mob '" + s.mob + "'");
        else if (add->boss || std::any_of(add->specials.begin(), add->specials.end(), [](const MobSpecial& x) { return x.type == MobSpecialType::Adds; }))
          e.push_back(w + "adds cannot be bosses or call adds themselves");
        // Phase 61: creatures wait for each other's strikes, so a helper's would hold up its caller's.
        else if (std::any_of(add->specials.begin(), add->specials.end(), [](const MobSpecial& x) { return x.warn != 0.0f; }))
          e.push_back(w + "its helper '" + s.mob + "' has a strike of its own, which would hold up this one's");
        if (s.count < 1 || s.count > 8) e.push_back(w + "adds count must be 1..8");
        if (s.at.empty() || s.at.size() > 6) e.push_back(w + "adds need 1..6 health thresholds in 'at'");
        for (std::size_t k = 0; k < s.at.size(); ++k)
          if (s.at[k] <= 0.0f || s.at[k] >= 1.0f || (k > 0 && s.at[k] >= s.at[k - 1])) e.push_back(w + "adds 'at' must fall from below 1 toward 0");
      }
      if (s.message.size() > 200) e.push_back(w + "special message must be at most 200 chars");
    }
  }
  // Mob levels fit their zone's band (within 2), hubs hold only guards, and some outdoor zone or dungeon
  // covers every level from 1 to max_level: no dead end on the way to 60.
  {
    // Phase 18: max_level is checked elsewhere; an out-of-range one must not size this table (a negative
    // value used to wrap to a huge size and throw instead of being reported).
    const int top = std::clamp(c.rules.max_level, 0, 1000);
    std::vector<bool> covered(static_cast<std::size_t>(top) + 2, false);
    bool any_real = false;
    for (const auto& z : c.zones) {
      if (z.kind == "test") continue;
      any_real = true;
      if (z.kind == "outdoor" || z.kind == "dungeon")
        for (int L = std::max(1, z.level_min); L <= std::min(z.level_max, top); ++L) covered[static_cast<std::size_t>(L)] = true;
      for (const auto& sp : z.spawns)
        for (const std::string* mid : {&sp.mob, &sp.rare}) {
          const MobDef* m = mid->empty() ? nullptr : c.find_mob(*mid);
          if (!m) continue;
          const bool guard = m->guard || m->faction == "emberhold_watch" || m->faction == "thornwood_wardens" ||
                             m->faction == "cragmouth_guard" || (c.find_faction(m->faction) && c.find_faction(m->faction)->base >= 0);
          if (z.kind == "hub") {
            if (!guard && !m->civilian && !m->practice) e.push_back("zone '" + z.id + "': hubs hold only guards and townsfolk, not '" + m->id + "'");
            continue;
          }
          if (m->civilian || m->practice) continue;  // Phase 36: townsfolk have no level band
          if (m->guard) continue;  // Phase 12: a city's gate wardens stand in the zone outside its gate
          if (m->level < z.level_min - 2 || m->level > z.level_max + 2)
            e.push_back("zone '" + z.id + "': mob '" + m->id + "' (level " + std::to_string(m->level) + ") is outside the zone's levels");
        }
    }
    if (any_real)
      for (int L = 1; L <= top; ++L)
        if (!covered[static_cast<std::size_t>(L)]) {
          e.push_back("no outdoor zone or dungeon covers level " + std::to_string(L) + " (a dead end on the way to max_level)");
          break;
        }
  }
  std::set<std::string> tp_ids;
  for (const auto& t : c.travel_points) {
    const std::string w = "travel point '" + t.id + "': ";
    if (!tp_ids.insert(t.id).second) e.push_back(w + "defined twice");
    if (c.find_city(t.id)) e.push_back(w + "shares its id with a city");
    const ZoneDef* z = c.find_zone(t.zone);
    if (!z) e.push_back(w + "unknown zone '" + t.zone + "'");
    else if (!inside(*z, t.at.x, t.at.z)) e.push_back(w + "outside its zone");
    else if (blocked(*z, t.at.x, t.at.z)) e.push_back(w + "inside a wall or obstacle");
  }
  // Every zone (but the test zone) can be reached from a starting city's zone by zone lines, and
  // every zone has a way back to one.
  std::set<std::string> starts;
  for (const auto& city : c.cities)
    if (const ZoneDef* z = c.find_zone(city.zone); z && z->kind != "test") starts.insert(z->id);
  if (starts.empty()) return;
  std::map<std::string, std::set<std::string>> fwd;
  std::map<std::string, std::set<std::string>> back;
  for (const auto& z : c.zones)
    for (const auto& l : z.zone_lines) {
      fwd[z.id].insert(l.to);
      back[l.to].insert(z.id);
    }
  auto reach = [&](std::map<std::string, std::set<std::string>>& g) {
    std::set<std::string> seen(starts.begin(), starts.end());
    std::deque<std::string> q(starts.begin(), starts.end());
    while (!q.empty()) {
      const std::string at = q.front();
      q.pop_front();
      for (const auto& n : g[at])
        if (seen.insert(n).second) q.push_back(n);
    }
    return seen;
  };
  const auto from_city = reach(fwd);
  const auto to_city = reach(back);
  for (const auto& z : c.zones) {
    if (z.kind == "test") continue;
    if (!from_city.contains(z.id)) e.push_back("zone '" + z.id + "' cannot be reached from any starting city by zone lines");
    if (!to_city.contains(z.id)) e.push_back("zone '" + z.id + "' has no way back to a starting city by zone lines");
  }
}

}  // namespace content_detail

}  // namespace ef::game
