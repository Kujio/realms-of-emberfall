"""Phase 25: roads, rivers, bridges and gateways in zone files (tools/validate_content.py).

Rivers and bridges are terrain the server walks on (server/src/game/content_world.cpp parse_rivers
checks the same ranges at startup); roads and a zone line's gate are drawn by the client only
(client/scripts/world/routes.gd, zone_builder.gd). Here, beyond the shapes: rivers run only through
outdoor zones without still water, every bridge stands over a river it is long enough to cross, and no
one arrives, spawns or stands in a river's channel.
"""
from __future__ import annotations

import math

ROAD_KINDS = ("path", "street")
MAX_POINTS = 256
# The server stores coordinates as floats and refuses any beyond this (content_world.cpp).
COORD_MAX = 100000.0


def _num(v) -> bool:
    # An int is always finite (math.isfinite would overflow converting a huge one); ranges reject it.
    if isinstance(v, bool):
        return False
    return isinstance(v, int) or (isinstance(v, float) and math.isfinite(v))


def _points(c, where: str, pts, lo: int) -> list[tuple[float, float]] | None:
    if not isinstance(pts, list) or not lo <= len(pts) <= MAX_POINTS:
        c.err(f"{where}: points must be a list of {lo}..{MAX_POINTS} [x, z] pairs")
        return None
    out = []
    for p in pts:
        if not (isinstance(p, list) and len(p) == 2 and all(_num(v) and abs(v) <= COORD_MAX for v in p)):
            c.err(f"{where}: every point must be [x, z], two finite numbers within {COORD_MAX:g}")
            return None
        out.append((float(p[0]), float(p[1])))
    return out


def _range(c, where: str, d: dict, key: str, lo: float, hi: float, required: bool = False) -> float | None:
    if key not in d:
        if required:
            c.err(f"{where}: {key} is required")
        return None
    v = d[key]
    if not _num(v) or not lo <= v <= hi:
        c.err(f"{where}: {key} must be a number {lo}..{hi}")
        return None
    return float(v)


def line_distance(x: float, z: float, line: list[tuple[float, float]]) -> float:
    if len(line) == 1:
        return math.hypot(x - line[0][0], z - line[0][1])
    best = math.inf
    for (ax, az), (bx, bz) in zip(line, line[1:]):
        dx, dz = bx - ax, bz - az
        ll = dx * dx + dz * dz
        t = 0.0 if ll == 0 else max(0.0, min(1.0, ((x - ax) * dx + (z - az) * dz) / ll))
        best = min(best, math.hypot(ax + dx * t - x, az + dz * t - z))
    return best


def _spans(b: dict, x: float, z: float) -> bool:
    """Bridge::spans: (x, z) on the deck."""
    c, s = math.cos(b["yaw"]), math.sin(b["yaw"])
    dx, dz = x - b["x"], z - b["z"]
    return abs(dx * s + dz * c) <= b["length"] * 0.5 and abs(dx * c - dz * s) <= b["width"] * 0.5


def _inside(bounds: dict, x: float, z: float) -> bool:
    return bounds.get("min_x", 0) <= x <= bounds.get("max_x", 0) and bounds.get("min_z", 0) <= z <= bounds.get("max_z", 0)


def validate_routes(c, zones: list[dict], npcs: list[dict]) -> None:
    for z in zones:
        zid = z.get("id", "?")
        w = f"zone '{zid}'"
        kind = z.get("kind", "outdoor")
        bounds = z.get("bounds") if isinstance(z.get("bounds"), dict) else {}
        terrain = z.get("terrain") if isinstance(z.get("terrain"), dict) else {}
        rivers = _rivers(c, w, terrain.get("rivers", []))
        if rivers and kind != "outdoor":
            c.err(f"{w}: rivers run only through outdoor zones (this one is '{kind}')")
        theme = z.get("theme") if isinstance(z.get("theme"), dict) else {}
        if rivers and theme.get("water") is not None:
            c.err(f"{w}: a zone with still water (theme.water) may not also have rivers")
        spans = _bridges(c, w, terrain.get("bridges", []), rivers)
        _roads(c, w, z.get("roads", []), bounds)
        for i, ln in enumerate(z.get("zone_lines", []) if isinstance(z.get("zone_lines"), list) else []):
            if isinstance(ln, dict) and "gate" in ln:
                _gate(c, f"{w}: zone line '{ln.get('id', i)}'", ln["gate"], kind, bounds)
        if not rivers:
            continue

        def wet(x, zz) -> bool:
            return any(line_distance(x, zz, r["points"]) < r["width"] * 0.5 + 1.0 for r in rivers) and \
                not any(_spans(b, x, zz) for b in spans)
        spots = [("safe_spawn", z.get("safe_spawn"))]
        spots += [(f"entry '{e.get('id')}'", e) for e in z.get("entries", []) if isinstance(e, dict)]
        spots += [(f"zone line '{ln.get('id')}'", ln) for ln in z.get("zone_lines", []) if isinstance(ln, dict)]
        spots += [(f"spawn of '{s.get('mob')}'", s) for s in z.get("spawns", []) if isinstance(s, dict)]
        spots += [(f"npc '{n.get('id')}'", n) for n in npcs if isinstance(n, dict) and n.get("zone") == zid]
        for name, p in spots:
            if isinstance(p, dict) and _num(p.get("x")) and _num(p.get("z")) and wet(float(p["x"]), float(p["z"])):
                c.err(f"{w}: {name} stands in a river")


def _rivers(c, w: str, raw) -> list[dict]:
    if not isinstance(raw, list):
        c.err(f"{w}: terrain.rivers must be a list")
        return []
    out = []
    for i, r in enumerate(raw):
        where = f"{w}: terrain.rivers[{i}]"
        if not isinstance(r, dict):
            c.err(f"{where} must be an object")
            continue
        pts = _points(c, where, r.get("points"), 2)
        width = _range(c, where, r, "width", 2.0, 60.0)
        bank = _range(c, where, r, "bank", 0.5, 40.0)
        depth = _range(c, where, r, "depth", 0.2, 10.0)
        level = _range(c, where, r, "level", -50.0, 50.0)
        if pts is not None:
            out.append({"points": pts, "width": width if width is not None else 10.0, "bank": bank if bank is not None else 5.0,
                        "depth": depth, "level": level})
    return out


def _bridges(c, w: str, raw, rivers: list[dict]) -> list[dict]:
    if not isinstance(raw, list):
        c.err(f"{w}: terrain.bridges must be a list")
        return []
    out = []
    for i, b in enumerate(raw):
        where = f"{w}: terrain.bridges[{i}]"
        if not isinstance(b, dict):
            c.err(f"{where} must be an object")
            continue
        vals = {k: _range(c, where, b, k, lo, hi, required=k in ("x", "z", "deck"))
                for k, lo, hi in (("x", -1e5, 1e5), ("z", -1e5, 1e5), ("deck", -50.0, 50.0), ("yaw", -7.0, 7.0),
                                  ("length", 2.0, 120.0), ("width", 1.0, 20.0))}
        if vals["x"] is None or vals["z"] is None or vals["deck"] is None:
            continue
        br = {"x": vals["x"], "z": vals["z"], "deck": vals["deck"], "yaw": vals["yaw"] if vals["yaw"] is not None else 0.0,
              "length": vals["length"] if vals["length"] is not None else 10.0, "width": vals["width"] if vals["width"] is not None else 4.0}
        under = [r for r in rivers if line_distance(br["x"], br["z"], r["points"]) <= r["width"] * 0.5]
        if not under:
            c.err(f"{where}: stands over no river")
        else:
            # Both ends of the deck, along its yaw, must be out of the water: a bridge laid along a river,
            # or too short for the angle it crosses at, reaches no bank.
            fx, fz = math.sin(br["yaw"]) * br["length"] * 0.5, math.cos(br["yaw"]) * br["length"] * 0.5
            ends = ((br["x"] + fx, br["z"] + fz), (br["x"] - fx, br["z"] - fz))
            if any(line_distance(ex, ez, r["points"]) < r["width"] * 0.5 for ex, ez in ends for r in under):
                c.err(f"{where}: does not reach across the river to both banks")
            if any(r["level"] is not None and br["deck"] <= r["level"] for r in under):
                c.err(f"{where}: its deck is under the river's water")
                continue
        out.append(br)
    return out


def _roads(c, w: str, raw, bounds: dict) -> None:
    if not isinstance(raw, list):
        c.err(f"{w}: roads must be a list")
        return
    for i, rd in enumerate(raw):
        where = f"{w}: roads[{i}]"
        if not isinstance(rd, dict):
            c.err(f"{where} must be an object")
            continue
        if rd.get("kind") not in ROAD_KINDS:
            c.err(f"{where}: kind must be one of {', '.join(ROAD_KINDS)}")
        _range(c, where, rd, "width", 1.0, 60.0, required=True)
        pts = _points(c, where, rd.get("points"), 1)
        if pts and bounds and not all(_inside(bounds, x, zz) for x, zz in pts):
            c.err(f"{where}: runs outside the zone's bounds")


def _gate(c, where: str, g, kind: str, bounds: dict) -> None:
    if kind != "outdoor":
        c.err(f"{where}: only an outdoor zone's lines have a gate")
    if not isinstance(g, dict) or not all(_num(g.get(k)) for k in ("x", "z", "yaw")):
        c.err(f"{where}: gate must be {{x, z, yaw}}, finite numbers")
        return
    if bounds and not _inside(bounds, float(g["x"]), float(g["z"])):
        c.err(f"{where}: gate is outside the zone's bounds")
