#!/usr/bin/env python3
"""Writes content/events.json: the world events (tools/world_events.py) laid out in their zones. A raid and a giant walk one of
the zone's own roads towards (or away from) the crossroads; a rift opens off a road, its shards round it on open ground;
those the heralds send arrive a safe way off. An attack on a city comes in by its gate, where more of the watch are posted. Run it after tools/gen_world.py, whose roads and obstacles it reads.

  py tools/gen_events.py          # write
  py tools/gen_events.py --check  # exit 1 if the committed file is stale
"""
from __future__ import annotations

import json
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import event_check  # noqa: E402
from world_events import GATES, GIANTS, GOALS, IF_LOST, MARCHES, ONLY_AFTER, RIFTS, SECONDS, SIEGES, TOKENS, WATCH_ACROSS  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CONTENT = ROOT / "content"
OUT = CONTENT / "events.json"

SPACING = 14.0       # metres between the points of a way, at most
SHARD_RING = 11.0    # metres from a rift's middle to each of its shards
SHARDS = 3
CLEAR = 1.6          # metres of open ground round a shard, and round where people arrive
MUSTER_OFF = 45.0    # metres from where it happens to where the heralds' riders set people down
SAFE_FROM_SPAWN = 24.0  # no closer to a camp of the zone's own creatures than this, beyond its radius

RULES = {
    "first_seconds": 600, "gap_min": 1500, "gap_max": 2400, "muster_seconds": 180, "linger_seconds": 25, "radius": 90,
    "health_per_extra": 0.75, "pack_per_extra": 0.5, "most_counted": 12, "taken_share": 0.35, "heal_share": 0.8, "good_share": 0.25, "great_share": 0.75,
    "xp": [0.05, 0.09, 0.13], "coin": [0.5, 0.75, 1.0], "tokens": [1, 2, 3], "lost_share": 0.3,
    "follow_seconds": 60, "watch_blow": 0.02, "watch_blow_leader": 0.004, "raider_blow": 0.02, "watch_hits": 0.8, "arrive_grace": 10,
}


def road_out(zone: dict, index: int) -> list[tuple[float, float]]:
    """A road's points from the crossroads (0, 0) outwards."""
    pts = [(float(x), float(z)) for x, z in zone["roads"][index]["points"]]
    if math.hypot(*pts[0]) > math.hypot(*pts[-1]):
        pts.reverse()
    if math.hypot(*pts[0]) > 1.0:
        raise SystemExit(f"gen_events: road {index} of {zone['id']} does not reach the crossroads")
    return pts


def gate_road(zone: dict) -> list[tuple[float, float]]:
    """A city's road from its middle out through its gate (its first that runs to the edge)."""
    b = zone["bounds"]
    for r in zone["roads"]:
        pts = [(float(x), float(z)) for x, z in r["points"]]
        if len(pts) > 1 and math.hypot(*pts[0]) > math.hypot(*pts[-1]):
            pts.reverse()
        x, z = pts[-1]
        if len(pts) > 1 and min(x - b["min_x"], b["max_x"] - x, z - b["min_z"], b["max_z"] - z) < 20:
            return ([(0.0, 0.0)] if math.hypot(*pts[0]) > 5.0 else []) + pts
    raise SystemExit(f"gen_events: {zone['id']} has no road out")


def at(road: list[tuple[float, float]], metres: float) -> tuple[float, float]:
    """The point so many metres along `road`."""
    left = metres
    for a, b in zip(road, road[1:]):
        step = math.dist(a, b)
        if left <= step:
            t = left / step
            return a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
        left -= step
    raise SystemExit(f"gen_events: a road of {metres - left:.0f} m has no point at {metres:.0f} m")


def stretch(road: list[tuple[float, float]], start: float, end: float) -> list[list[float]]:
    n = max(1, math.ceil(abs(end - start) / SPACING))
    return [[round(v, 1) for v in at(road, start + (end - start) * i / n)] for i in range(n + 1)]


def blocked(zone: dict, x: float, z: float, room: float) -> bool:
    b = zone["bounds"]
    if not (b["min_x"] + 12 < x < b["max_x"] - 12 and b["min_z"] + 12 < z < b["max_z"] - 12):
        return True
    if any(math.hypot(x - o["x"], z - o["z"]) < o["radius"] + room for o in zone.get("obstacles", [])):
        return True
    return event_check.walled(zone, x, z, room)


def camped(zone: dict, x: float, z: float) -> bool:
    return any(math.hypot(x - s["x"], z - s["z"]) < s.get("radius", 0) + SAFE_FROM_SPAWN for s in zone.get("spawns", []))


def open_spot(zone: dict, x: float, z: float, room: float, reach: float, what: str, safe: bool = False) -> tuple[float, float]:
    """The free spot nearest (x, z), no more than `reach` metres off."""
    for ring in range(int(reach) + 1):
        for k in range(max(1, ring * 6)):
            a = k * math.tau / max(1, ring * 6)
            px, pz = round(x + ring * math.cos(a), 1), round(z + ring * math.sin(a), 1)
            if not blocked(zone, px, pz, room) and not (safe and camped(zone, px, pz)):
                return px, pz
    raise SystemExit(f"gen_events: no open ground for {what} within {reach:.0f} m of ({x:.0f}, {z:.0f}) in {zone['id']}")


def muster(zone: dict, road: list[tuple[float, float]], metres: float, towards: tuple[float, float], what: str) -> dict:
    """Where people arrive: on the road so far from the crossroads, facing `towards`; nowhere near anything's camp."""
    for off in (0, 6, -6, 12, -12, 18, -18, 24, -24, 32, -32, 40, -40):
        if metres + off < 4:
            continue
        x, z = at(road, metres + off)
        if not blocked(zone, x, z, CLEAR) and not camped(zone, x, z):
            return {"x": round(x, 1), "y": 0.0, "z": round(z, 1), "yaw": round(math.atan2(-(towards[0] - x), -(towards[1] - z)), 3)}
    raise SystemExit(f"gen_events: {what}: nowhere safe to arrive near {metres:.0f} m out")


def build(zones: dict[str, dict], mobs: dict[str, dict]) -> list[dict]:
    out = []

    def head(eid: str, kind: str, zid: str, name: str, place: str, call: str, goal: str, won: str, lost: str, way: list, arrive: dict) -> dict:
        lv = zones[zid]["levels"]
        return {"id": eid, "kind": kind, "name": name, "zone": zid, "place": place, "min_level": lv["min"], "max_level": lv["max"], "seconds": SECONDS[kind],
                "call": call, "goal": goal, "won": won, "lost": lost, "way": way, "muster": arrive}

    for eid, zid, name, road_i, far, near, place, call, won, lost, waves, bears, every, leader in MARCHES:
        road = road_out(zones[zid], road_i)
        end = at(road, near)
        # They arrive behind the place to be held: between the raiders and what these want.
        arrive = muster(zones[zid], road, near - 25 if near < far else near + 25, at(road, far), eid)
        out.append(head(eid, "march", zid, name, place, call, GOALS["march"] if near < far else "Stop the raiders before the camp", won, lost,
                        stretch(road, far, near), arrive) |
                   {"waves": [{"mobs": m, "count": n} for m, n in waves], "wave_seconds": every, "bears": bears, "leader": leader[0]})
        assert math.hypot(*end) > 0
    for eid, zid, name, road_i, along, aside, place, call, won, lost, shard, each, through, leader in RIFTS:
        zone, road = zones[zid], road_out(zones[zid], road_i)
        mid = shards = None
        for side in (1.0, -1.0):
            for more in (0, 8, -8, 16, -16, 24, -24, 32, -32):
                a, b = at(road, along + more - 1), at(road, along + more + 1)
                nx, nz = -(b[1] - a[1]) / math.dist(a, b), (b[0] - a[0]) / math.dist(a, b)
                x, z = a[0] + nx * side * aside, a[1] + nz * side * aside
                if blocked(zone, x, z, 3.0) or camped(zone, x, z):
                    continue
                ring = [(x + SHARD_RING * math.cos(math.tau * k / SHARDS + 0.4), z + SHARD_RING * math.sin(math.tau * k / SHARDS + 0.4)) for k in range(SHARDS)]
                try:
                    shards = [open_spot(zone, px, pz, CLEAR, 4, eid) for px, pz in ring]
                except SystemExit:
                    continue
                mid = (x, z)
                break
            if mid:
                break
        if not mid:
            raise SystemExit(f"gen_events: {eid}: no open ground off road {road_i} of {zid} near {along} m")
        out.append(head(eid, "rift", zid, name, place, call, GOALS["rift"], won, lost, [list(s) for s in shards],
                        muster(zone, road, along - MUSTER_OFF, mid, eid)) |
                   {"shard": f"rift_shard_{shard}", "through": {"mobs": through, "count": each}, "through_seconds": 12, "leader": leader[0]})
    for eid, zid, name, road_i, far, near, place, call, won, lost, giant in GIANTS:
        road = road_out(zones[zid], road_i)
        out.append(head(eid, "giant", zid, name, place, call, f"Slay {giant[1]} on the road", won, lost, stretch(road, far, near),
                        muster(zones[zid], road, far - MUSTER_OFF - 20, at(road, far), eid)) | {"leader": giant[0]})
    for eid, zid, name, lo, hi, place, call, won, lost, waves, bears, every, leader in SIEGES:  # Phase 69
        zone, road = zones[zid], gate_road(zones[zid])
        far, near, post, watch = GATES[zid]
        (ax, az), (bx, bz) = at(road, post - 1), at(road, post + 1)
        nx, nz = -(bz - az) / math.dist((ax, az), (bx, bz)), (bx - ax) / math.dist((ax, az), (bx, bz))
        mx, mz = at(road, post)
        posts = [list(open_spot(zone, mx + nx * s, mz + nz * s, 0.8, 3, eid)) for s in WATCH_ACROSS]
        mux, muz = open_spot(zone, *at(road, near - 14), CLEAR, 6, eid)
        fx, fz = at(road, far)
        arrive = {"x": mux, "y": 0.0, "z": muz, "yaw": round(math.atan2(-(fx - mux), -(fz - muz)), 3)}
        out.append(head(eid, "siege", zid, name, place, call, GOALS["siege"], won, lost, stretch(road, far, near), arrive) |
                   {"min_level": lo, "max_level": hi, "waves": [{"mobs": m, "count": n} for m, n in waves], "wave_seconds": every, "bears": bears, "leader": leader[0],
                    "watch": {"mob": watch, "posts": posts}})
    ids = {e["id"] for e in out}
    if unknown := (IF_LOST.keys() | set(IF_LOST.values()) | ONLY_AFTER) - ids:
        raise SystemExit(f"gen_events: IF_LOST names unknown events: {sorted(unknown)}")
    for e in out:
        if e["id"] in IF_LOST:
            e["if_lost"] = IF_LOST[e["id"]]
        if e["id"] in ONLY_AFTER:
            e["only_after"] = True
        for mid in [e.get("leader"), e.get("shard")] + e.get("through", {}).get("mobs", []) + [m for w in e.get("waves", []) for m in w["mobs"]]:
            if mid and mid not in mobs:
                raise SystemExit(f"gen_events: {e['id']} names unknown creature '{mid}' (run tools/gen_mobs.py)")
    return sorted(out, key=lambda e: (e["min_level"], e["max_level"], e["id"]))


def render(events: list[dict]) -> str:
    tokens = [{"level": t[3], "item": t[0]} for t in sorted(TOKENS.values(), key=lambda t: t[3])]
    lines = ["{", '  "_comment": ' + json.dumps("World events (generated by tools/gen_events.py from tools/world_events.py): raids along a road in waves, rifts held "
                                             "open by shards, wandering giants, attacks on a city's gate. 'way': where they walk, or where the shards stand. 'muster': where the heralds send "
                                             "people. rules: see server/src/game/events.hpp. tokens: what winning pays in, by the event's highest level. if_lost: what comes of losing it; only_after: it comes no other way.") + ",",
             '  "rules": ' + json.dumps(RULES) + ",", '  "tokens": ' + json.dumps(tokens) + ",", '  "events": [']
    lines += ["    " + json.dumps(e, ensure_ascii=False) + ("," if i < len(events) - 1 else "") for i, e in enumerate(events)]
    return "\n".join(lines + ["  ]", "}", ""])


def main() -> int:
    check = "--check" in sys.argv
    zones = {}
    for p in sorted((CONTENT / "zones").glob("*.json")):
        z = json.loads(p.read_text(encoding="utf-8"))
        scene = CONTENT / "zones" / "scenes" / p.name  # a city's walls and props are in its scene
        if scene.is_file():
            z = z | {k: v for k, v in json.loads(scene.read_text(encoding="utf-8")).items() if k in ("walls", "obstacles")}
        zones[z["id"]] = z
    mobs = {m["id"]: m for m in json.loads((CONTENT / "mobs.json").read_text(encoding="utf-8"))["mobs"]}
    events = build(zones, mobs)
    text = render(events)
    if check:
        if not OUT.is_file() or OUT.read_text(encoding="utf-8") != text:
            print("content/events.json is stale: run tools/gen_events.py", file=sys.stderr)
            return 1
        print(f"content/events.json is up to date ({len(events)} world events)")
        return 0
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {len(events)} world events to {OUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
