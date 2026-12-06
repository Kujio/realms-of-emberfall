"""Phase 25: rivers, roads and bridges for the world generator (tools/gen_world.py).

Pure geometry, no I/O. Rivers carve the terrain the way the server does (server/src/game/world_geom.cpp
River::carve, mirrored in client/scripts/world/zone_geom.gd), so a bridge's deck can be set to the height
of the banks it joins.
"""
from __future__ import annotations

import math
import random

# How a river is drawn and carved unless its spec says otherwise (metres).
RIVER_DEFAULTS = {"width": 12.0, "bank": 6.0, "level": -0.4, "depth": 1.3}
# Roads: dirt paths outdoors, cobbled streets in the cities.
PATH_WIDTH = 5.0
STREET_WIDTH = 7.0
# A bridge reaches past the river's banks by this much on each side, and is this wide.
BRIDGE_MARGIN = 2.0
BRIDGE_WIDTH = 5.0
# Its deck stands this far above the higher of the two banks it joins.
DECK_RISE = 0.25
# Roads cross rivers at no shallower than this (sin of the angle, about 27 degrees): the bridge's length
# grows as 1 / sin and stays within the server's 120 m.
MIN_CROSSING_SIN = 0.45


def r1(v: float) -> float:
    return round(v, 1)


def catmull_rom(points: list[tuple[float, float]], step: float) -> list[tuple[float, float]]:
    """A smooth line through `points`, sampled about every `step` metres (ends kept exactly)."""
    if len(points) < 3:
        return [(r1(x), r1(z)) for x, z in points]
    pts = [points[0], *points, points[-1]]
    out: list[tuple[float, float]] = []
    for i in range(1, len(pts) - 2):
        p0, p1, p2, p3 = pts[i - 1], pts[i], pts[i + 1], pts[i + 2]
        n = max(1, int(math.hypot(p2[0] - p1[0], p2[1] - p1[1]) / step))
        for k in range(n):
            t = k / n
            t2, t3 = t * t, t * t * t
            out.append(tuple(0.5 * (2 * p1[j] + (-p0[j] + p2[j]) * t + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t2
                                    + (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t3) for j in (0, 1)))
    out.append(points[-1])
    return [(r1(x), r1(z)) for x, z in out]


def segment_distance(x: float, z: float, ax: float, az: float, bx: float, bz: float) -> float:
    dx, dz = bx - ax, bz - az
    ll = dx * dx + dz * dz
    t = 0.0 if ll == 0 else max(0.0, min(1.0, ((x - ax) * dx + (z - az) * dz) / ll))
    return math.hypot(ax + dx * t - x, az + dz * t - z)


def line_distance(x: float, z: float, line: list) -> float:
    """Distance from (x, z) to a polyline of [x, z] points."""
    if len(line) == 1:
        return math.hypot(x - line[0][0], z - line[0][1])
    return min(segment_distance(x, z, *line[i], *line[i + 1]) for i in range(len(line) - 1))


def hill_height(hills: list, base: float, x: float, z: float) -> float:
    y = base
    for hx, hz, radius, height in hills:
        d2 = (x - hx) ** 2 + (z - hz) ** 2
        if d2 < radius * radius:
            t = 1.0 - d2 / (radius * radius)
            y += height * t * t
    return y


def carve(river: dict, ground: float, x: float, z: float) -> float:
    """River::carve: the ground with this river's channel cut into it."""
    half = river["width"] * 0.5
    d = line_distance(x, z, river["points"])
    if d >= half + river["bank"]:
        return ground
    if d <= half:
        u = d / half
        y = river["level"] - river["depth"] * (1.0 - u * u)
    else:
        t = (d - half) / river["bank"]
        y = river["level"] + (ground - river["level"]) * t * t * (3.0 - 2.0 * t)
    return min(ground, y)


def ground(base: float, hills: list, rivers: list, x: float, z: float) -> float:
    y = hill_height(hills, base, x, z)
    for r in rivers:
        y = carve(r, y, x, z)
    return y


def reach(river: dict) -> float:
    return river["width"] * 0.5 + river["bank"]


def make_river(spec: dict) -> dict:
    """A river from its spec: hand-placed bends smoothed into points about 12 m apart."""
    r = {k: float(spec.get(k, v)) for k, v in RIVER_DEFAULTS.items()}
    r["points"] = [list(p) for p in catmull_rom([tuple(p) for p in spec["points"]], 12.0)]
    return {"points": r["points"], "width": r["width"], "bank": r["bank"], "level": r["level"], "depth": r["depth"]}


def out_of_river(x: float, z: float, river: dict, keep: float) -> tuple[float, float]:
    """(x, z), or if it is nearer than `keep` to the river's line, moved straight away from it to `keep`."""
    pts = river["points"]
    best = None
    for i in range(len(pts) - 1):
        (ax, az), (bx, bz) = pts[i], pts[i + 1]
        dx, dz = bx - ax, bz - az
        ll = dx * dx + dz * dz
        t = 0.0 if ll == 0 else max(0.0, min(1.0, ((x - ax) * dx + (z - az) * dz) / ll))
        px, pz = ax + dx * t, az + dz * t
        d = math.hypot(x - px, z - pz)
        if best is None or d < best[0]:
            best = (d, px, pz, dx, dz)
    d, px, pz, dx, dz = best
    if d >= keep:
        return x, z
    if d > 1e-6:
        ux, uz = (x - px) / d, (z - pz) / d
    else:
        ll = math.hypot(dx, dz) or 1.0
        ux, uz = -dz / ll, dx / ll
    return r1(px + ux * keep), r1(pz + uz * keep)


def clear_of_rivers(hills: list, rivers: list) -> list:
    """The hills, less those whose rise would reach a river's channel (rivers run through low ground)."""
    return [h for h in hills if all(line_distance(h[0], h[1], r["points"]) > h[2] + reach(r) for r in rivers)]


def road(start: tuple[float, float], end: tuple[float, float], rng: random.Random, bend: float = 0.08) -> list[list[float]]:
    """A road from start to end that wanders a little: two bends set aside by up to `bend` of its length."""
    sx, sz = start
    ex, ez = end
    length = math.hypot(ex - sx, ez - sz)
    if length < 1.0:
        return [[r1(sx), r1(sz)]]
    nx, nz = -(ez - sz) / length, (ex - sx) / length  # sideways
    pts = [(sx, sz)]
    for t in (1 / 3, 2 / 3):
        off = rng.uniform(-bend, bend) * length
        pts.append((sx + (ex - sx) * t + nx * off, sz + (ez - sz) * t + nz * off))
    pts.append((ex, ez))
    return [list(p) for p in catmull_rom(pts, 10.0)]


def _cross(a, b, c, d):
    """Where segment ab crosses segment cd: (x, z, t along ab) or None."""
    rx, rz = b[0] - a[0], b[1] - a[1]
    sx, sz = d[0] - c[0], d[1] - c[1]
    den = rx * sz - rz * sx
    if abs(den) < 1e-9:
        return None
    t = ((c[0] - a[0]) * sz - (c[1] - a[1]) * sx) / den
    u = ((c[0] - a[0]) * rz - (c[1] - a[1]) * rx) / den
    if 0.0 <= t <= 1.0 and 0.0 <= u <= 1.0:
        return a[0] + rx * t, a[1] + rz * t, (rx, rz), (sx, sz)
    return None


def bridges(roads: list[dict], rivers: list, base: float, hills: list) -> list[dict]:
    """A bridge wherever a road crosses a river: along the road, long enough to clear both banks at the
    crossing's angle, its deck a little above the higher bank."""
    out = []
    for ri, rd in enumerate(roads):
        pts = rd["points"]
        for river in rivers:
            rp = river["points"]
            for i in range(len(pts) - 1):
                for j in range(len(rp) - 1):
                    hit = _cross(pts[i], pts[i + 1], rp[j], rp[j + 1])
                    if hit is None:
                        continue
                    x, z, (ax, az), (bx, bz) = hit
                    la, lb = math.hypot(ax, az), math.hypot(bx, bz)
                    sin = abs(ax * bz - az * bx) / max(la * lb, 1e-9)
                    if sin < MIN_CROSSING_SIN:
                        # A bridge this oblique would be too long to reach both banks: move the road.
                        raise ValueError(f"a road crosses a river at {math.degrees(math.asin(sin)):.0f} degrees near "
                                         f"({x:.0f}, {z:.0f}); roads must cross at {math.degrees(math.asin(MIN_CROSSING_SIN)):.0f} or more")
                    length = 2.0 * reach(river) / sin + 2.0 * BRIDGE_MARGIN
                    fx, fz = ax / la, az / la  # along the road
                    ends = [ground(base, hills, rivers, x + fx * s * length * 0.5, z + fz * s * length * 0.5) for s in (-1, 1)]
                    out.append((ri, {"x": r1(x), "z": r1(z), "yaw": round(math.atan2(fx, fz), 4), "length": r1(length),
                                     "width": BRIDGE_WIDTH, "deck": round(max(ends) + DECK_RISE, 2)}))
    # One bridge per crossing: a road's points can meet one river twice where two of its segments join
    # on the water. Only the same road's hits merge; another road crossing nearby keeps its own bridge.
    kept: list[tuple[int, dict]] = []
    for ri, b in out:
        if all(kr != ri or math.hypot(b["x"] - k["x"], b["z"] - k["z"]) > 10.0 for kr, k in kept):
            kept.append((ri, b))
    return [b for _, b in kept]
