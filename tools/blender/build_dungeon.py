"""Model the dungeons' pieces (Phase 71) in Blender: arches, doors, columns, wall carvings, statues and stairs, a kit for each
kind of place.

  blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_dungeon.py -- [kit...]

It writes client/assets/dungeon/<kit>.glb, one mesh a piece, named as client/scripts/world/dungeon_architecture.gd asks for
them. The files are committed: neither a build nor CI needs Blender. Shapes and paint are original to this project.
tools/blender/stonework.py explains the axes, the paint and the shading.

Pieces keep the clearances the game counts on, and its tests measure them: below head height (2.6 m) nothing stands further
than 0.35 m out of a wall, into a doorway or past a pillar's circle (0.625 m), and nothing of a doorway stands in the room.
Pieces are for cells of 4 m; the game falls back on its generated shapes for any other."""
import math
import sys
from pathlib import Path

import bpy

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import carvings  # noqa: E402
from stonework import CEILING, EDGE, FACE, GLOW, FREE, GAP, WALL, Piece  # noqa: E402
from workshop import clear  # noqa: E402

OUT = HERE.parent.parent / "client" / "assets" / "dungeon"
CELL, HIGH, HEAD, REACH = 4.0, 6.0, 2.6, 0.35
IRON, RUST, OAK, PINE = "#50525d", "#6b432c", "#76533a", "#a57b52"
BRONZE, GOLD, BONE, BLOOD = "#86622f", "#c9993a", "#cfc4a6", "#7c2a24"

# ------------------------------------------------------------------------------------------------ masonry


def courses(p, x0, x1, z0, z1, y0, y1, stone=0.56, bevel=0.035, chip=0.0, step=0.0):
    """A pier of squared blocks laid one on another; every other one stands in by `step`."""
    n = max(1, round((y1 - y0) / stone))
    h = (y1 - y0) / n
    for i in range(n):
        k = step if i % 2 else 0.0
        p.box((x0 + k, y0 + i * h, z0 + k), (x1 - k, y0 + (i + 1) * h, z1 - k), None, bevel, FACE * p.rng.uniform(0.93, 1.05), chip)


def doorway(s, cells):
    """An arch in a corridor's mouth: all of it at z < 0 below head height."""
    p = Piece(f"arch{cells}", GAP)
    half = cells * CELL / 2
    a = half - 0.3
    crown = 5.3
    spring = max(HEAD + 0.27, min(crown - 0.6, crown - a * (0.75 if s["pointed"] else 0.55)))
    for side in (-1, 1):
        x0, x1 = sorted((side * a, side * half))
        courses(p, x0, x1, -0.56, 0.0, 0.42, spring - 0.2, chip=s["chip"], step=0.012)
        p.box((x0 - 0.045, 0, -0.6), (x1 + 0.045, 0.42, 0.0), None, 0.04, chip=s["chip"])
        p.box((x0 - 0.045, spring - 0.2, -0.62), (x1 + 0.045, spring, 0.07), None, 0.04, chip=s["chip"])
        p.box((x0, spring, -0.56), (x1, HIGH, 0.0))
    stones = {1: 11, 2: 17, 3: 23}[cells]
    crown_in, crown_out = p.arch(a, spring, crown, -0.56, 0.0, s["pointed"], 0.42, stones, 0.03, HIGH, 0.08, s["chip"], s["gone"] * 0.4, s["splay"])
    s["key"](p, crown_in[1], 0.09, 0.56)
    return p


def crossing(s, cells):
    """An arch across a corridor, seen from both sides."""
    p = Piece(f"rib{cells}", GAP)
    half = cells * CELL / 2
    a = half - 0.27
    crown = 5.05
    spring = max(HEAD + 0.27, min(crown - 0.6, crown - a * (0.75 if s["pointed"] else 0.55)))
    for side in (-1, 1):
        x0, x1 = sorted((side * a, side * half))
        courses(p, x0, x1, -0.24, 0.24, 0.34, spring - 0.18, 0.75, chip=s["chip"])
        p.box((x0 - 0.05, 0, -0.3), (x1 + 0.05, 0.34, 0.3), None, 0.04, chip=s["chip"])
        p.box((x0 - 0.05, spring - 0.18, -0.3), (x1 + 0.05, spring, 0.3), None, 0.04, chip=s["chip"])
        p.box((x0, spring, -0.22), (x1, crown + 0.5, 0.22))
    p.arch(a, spring, crown, -0.2, 0.2, s["pointed"], 0.36, {1: 9, 2: 15, 3: 21}[cells], 0.03, HIGH, 0.06, s["chip"], s["gone"], 0.0)
    p.hull([(sx * (0.27 if low else 0.34), crown - 0.1 if low else crown + 0.5, z) for sx in (-1, 1) for low in (0, 1) for z in (-0.3, 0.3)], worn=0.04)
    return p


def plinth(s):
    p = Piece("plinth", WALL)
    n = 3
    for i in range(n):
        x0 = -CELL / 2 + i * CELL / n
        p.box((x0 + 0.006, 0, -0.02), (x0 + CELL / n - 0.006, 0.34 + p.rng.uniform(-0.01, 0.01), 0.17), None, 0.045, FACE * p.rng.uniform(0.9, 1.04), s["chip"])
    p.slab([(-CELL / 2, 0.33), (CELL / 2, 0.33), (CELL / 2, 0.45), (-CELL / 2, 0.45)], -0.02, 0.085, None, 0.04)
    return p


def cornice(s, plain=False):
    """`plain`: for the corridors, the moulding alone."""
    p = Piece("cornice_hall" if plain else "cornice", WALL)
    h = CELL / 2
    # A run of moulding: its profile drawn along the whole cell, and what the style hangs under it.
    prof = [(5.42, 0.0), (5.42, 0.09), (5.5, 0.12), (5.56, 0.12), (5.66, 0.24), (5.76, 0.27), (5.8, 0.33), (HIGH, 0.33)]
    for (y0, z0), (y1, z1) in zip(prof, prof[1:]):
        p.face([(-h, y0, z0), (h, y0, z0), (h, y1, z1), (-h, y1, z1)], None, EDGE if abs(z1 - z0) > 0.05 else FACE)
    if not plain:
        s["dentils"](p, h)
    return p


def pilaster(s):
    p = Piece("pilaster", WALL)
    p.box((-0.46, 0, -0.02), (0.46, 0.42, 0.33), None, 0.05, chip=s["chip"])
    p.box((-0.4, 0.42, -0.02), (0.4, 0.6, 0.28), None, 0.05, chip=s["chip"])
    s["shaft"](p, 0.6, 4.55)
    p.box((-0.4, 4.55, -0.02), (0.4, 4.72, 0.3), None, 0.05, chip=s["chip"])
    s["capital"](p, 4.72, 5.44)
    return p


def pedestal(s):
    p = Piece("pedestal", FREE)
    p.box((-0.66, 0, -0.66), (0.66, 0.2, 0.66), None, 0.04, chip=s["chip"])
    p.box((-0.54, 0.2, -0.54), (0.54, 0.86, 0.54), None, 0.03, chip=s["chip"] * 0.5)
    p.box((-0.62, 0.86, -0.62), (0.62, 1.05, 0.62), None, 0.05, chip=s["chip"])
    s["plaque"](p)
    return p


def corbel(s):
    """What a ceiling rib rests on at the wall."""
    p = Piece("corbel", WALL)
    p.slab([(-0.3, 5.18), (0.3, 5.18), (0.34, 5.52), (-0.34, 5.52)], -0.02, 0.52, None, 0.05)
    p.hull([(x, y, z) for x in (-0.26, 0.26) for y, z in ((5.18, 0.44), (4.7, 0.05), (5.18, -0.02), (4.7, -0.02))], worn=0.04)
    s["corbel"](p)
    return p


def boss(s):
    """The carved stone in the middle of a ceiling rib."""
    p = Piece("boss", CEILING)
    p.lathe([(5.56, 0.24), (5.6, 0.4), (5.72, 0.46), (5.98, 0.46)], 10)
    s["boss"](p)
    return p


def stairs(s, wood=False, rock=False):
    """The way out: a flight that climbs along x through a hole in the ceiling, inside the zone line's own box (6 m by 3 m),
    which nobody can walk into without leaving."""
    p = Piece("stairs", FREE)
    n = 18
    x0, x1, w = 2.85, -2.75, 1.2
    run, rise = (x1 - x0) / n, (HIGH + 0.3) / n
    for i in range(n):
        a, b, top = x0 + i * run, x0 + (i + 1) * run, (i + 1) * rise
        if top > HIGH + 0.02:
            break
        jag = p.rng.uniform(-0.05, 0.05) if rock else 0.0
        if wood:
            p.box((b - 0.04, top - 0.09, -w), (a + 0.03, top, w), PINE, 0.015, FACE * p.rng.uniform(0.85, 1.05))
        else:
            p.box((b - 0.02, 0.0, -w + jag), (a, top, w + jag), None, 0.04, FACE * p.rng.uniform(0.92, 1.05), 0.5 if rock else s["chip"])
    if wood:
        for z in (-w - 0.02, w + 0.02):
            p.hull([(x, y + d, z + k) for x, y in ((x0, 0.0), (x0 - 0.2, 0.0), (x1 + 0.1, HIGH), (x1 - 0.1, HIGH)) for d in (0.0,) for k in (-0.06, 0.06)], OAK)
            for x in (1.4, 0.0, -1.4, -2.6):
                y = (x0 - x) / (x0 - x1) * HIGH - 0.1
                p.box((x - 0.09, 0, z - 0.09), (x + 0.09, y + 1.0 if y + 1.0 < HIGH else HIGH, z + 0.09), OAK, 0.02)
            p.hull([(x, y + d, z + k) for x, y in ((1.4, 2.3), (-1.4, 5.4)) for d in (-0.05, 0.05) for k in (-0.05, 0.05)], OAK)
    else:
        # Under the steps the flight is walled in, course by course, with a low arch of shadow left in it.
        for side in (-1, 1):
            y = 0.0
            if rock:
                for i in range(46):
                    x, y = p.rng.uniform(x1 + 0.5, x0 - 0.6), p.rng.uniform(0.58, HIGH - 0.6)
                    if y < (x0 - 0.5 - x) / (x0 - x1) * HIGH:
                        p.rock((x, y, side * (w - 0.12)), (0.75, 0.62, 0.36), None, 12, 0.25)
                continue
            while y < HIGH - 0.1:
                h = 0.62
                edge = x0 - (y + h) / HIGH * (x0 - x1) + 0.05
                x = x1 - 0.1
                while x < edge - 0.12:
                    wide = min(edge - x, p.rng.uniform(0.8, 1.25))
                    if edge - x - wide < 0.35:
                        wide = edge - x
                    z = sorted((side * (w - 0.02), side * (w + 0.16)))
                    p.box((x, y, z[0]), (x + wide - 0.01, min(HIGH, y + h - 0.01), z[1]), None, 0.04, FACE * p.rng.uniform(0.9, 1.04), s["chip"])
                    x += wide
                y += h
        p.box((x1 - 0.2, 0, -w - 0.16), (x1 - 0.02, HIGH, w + 0.16), None, 0.0)
    # The rim of the hole it goes through, and the day beyond.
    p.face([(-3.0, HIGH - 0.02, -1.25), (0.2, HIGH - 0.02, -1.25), (0.2, HIGH - 0.02, 1.25), (-3.0, HIGH - 0.02, 1.25)], "#b9cfe0", GLOW)
    for lo, hi in (((-3.05, 5.72, -1.5), (0.45, HIGH, -1.22)), ((-3.05, 5.72, 1.22), (0.45, HIGH, 1.5)), ((0.15, 5.72, -1.22), (0.45, HIGH, 1.22))):
        p.box(lo, hi, OAK if wood else None, 0.05)
    return p


# ------------------------------------------------------------------------------------------------ what each style carves


def none(*_a, **_k):
    pass


def key_plain(p, y, out, deep, colour=None):
    p.hull([(sx * (0.3 if low else 0.38), y - 0.1 if low else y + 0.6, z) for sx in (-1, 1) for low in (0, 1) for z in (-deep - out - 0.05, out + 0.05)], colour, worn=0.05)


def key_skull(p, y, out, deep):
    key_plain(p, y, out, deep)
    p.skull((0, y + 0.05, out + 0.06), 0.24, BONE)


def key_sun(p, y, out, deep):
    key_plain(p, y, out, deep)
    sun(p, (0, y + 0.3, out + 0.06), 0.3, 12)


def key_spike(p, y, out, deep):
    key_plain(p, y, out, deep)
    p.hull([(-0.16, y + 0.5, out + 0.04), (0.16, y + 0.5, out + 0.04), (0, y + 0.5, out + 0.26), (0, y - 0.45, out + 0.1)], IRON)


def sun(p, at, r, rays, colour=GOLD, deep=0.05):
    """A disc with rays, facing +z."""
    p.push(at)
    n = 14
    for k, (r0, z) in enumerate(((r * 0.52, deep), (r * 0.36, deep * 1.7))):
        ring = [(math.cos(math.tau * i / n) * r0, math.sin(math.tau * i / n) * r0) for i in range(n)]
        p.slab(ring, 0 if k == 0 else deep, z, colour, 0.012, FACE if k == 0 else EDGE, back=False)
    for i in range(rays):
        a = math.tau * i / rays
        long = r if i % 2 == 0 else r * 0.8
        c, s = math.cos(a), math.sin(a)
        w = 0.42 * r * math.pi / rays
        base = r * 0.56
        q = [(c * base + s * w, s * base - c * w), (c * long, s * long), (c * base - s * w, s * base + c * w)]
        mid = (c * base * 1.15, s * base * 1.15, deep * 0.9)
        for a1, b1 in ((q[0], q[1]), (q[1], q[2])):
            p.face([(a1[0], a1[1], 0.0), (b1[0], b1[1], 0.0), mid], colour)
    p.pop()


def dentil_blocks(p, h):
    for i in range(8):
        x = -h + (i + 0.5) * h / 4
        p.slab([(x - 0.13, 5.52), (x + 0.13, 5.52), (x + 0.13, 5.68), (x - 0.13, 5.68)], 0.1, 0.235, None, 0.02, back=False)


def dentil_arcs(p, h):
    """A row of little pointed arches."""
    for i in range(6):
        x = -h + (i + 0.5) * h / 3
        for side in (-1, 1):
            p.hull([(x + side * a, y, z) for a, y in ((0.33, 5.2), (0.27, 5.2), (0.33, 5.5), (0.02, 5.5), (0.03, 5.46), (0.2, 5.36)) for z in (0.0, 0.1)], worn=0.0)


def dentil_spikes(p, h):
    for i in range(5):
        x = -h + (i + 0.5) * h / 2.5
        p.hull([(x - 0.1, 5.44, 0.0), (x + 0.1, 5.44, 0.0), (x, 5.44, 0.2), (x, 5.02, 0.04)], IRON)


def shaft_plain(p, y0, y1):
    courses(p, -0.32, 0.32, -0.02, 0.22, y0, y1, 0.66, 0.035, 0.1)


def shaft_ruin(p, y0, y1):
    courses(p, -0.33, 0.33, -0.02, 0.22, y0, y1, 0.66, 0.05, 0.55)


def shaft_cluster(p, y0, y1):
    """Three thin round shafts before a flat strip."""
    p.box((-0.34, y0, -0.02), (0.34, y1, 0.08))
    for x, r in ((-0.22, 0.09), (0.0, 0.125), (0.22, 0.09)):
        p.lathe([(y0, r + 0.03), (y0 + 0.1, r), (2.6, r), (2.66, r + 0.03), (2.74, r + 0.03), (2.8, r), (y1 - 0.1, r), (y1, r + 0.03)], 6, None, (x, 0.13), cap=False)


def shaft_gilt(p, y0, y1):
    p.box((-0.34, y0, -0.02), (0.34, y1, 0.16), None, 0.05)
    p.box((-0.2, y0 + 0.25, 0.1), (0.2, y1 - 0.25, 0.2), None, 0.03, FACE * 0.9)
    for y in (y0 + 0.08, 2.5, y1 - 0.16):
        p.box((-0.37, y, -0.02), (0.37, y + 0.09, 0.23), GOLD, 0.02)


def shaft_blade(p, y0, y1):
    """A sharp-edged fin of black stone."""
    p.box((-0.36, y0, -0.02), (0.36, y1, 0.09))
    p.hull([(-0.24, y, 0.08) for y in (y0, y1)] + [(0.24, y, 0.08) for y in (y0, y1)] + [(0, y0, 0.32), (0, y1, 0.32)], shade=EDGE * 0.95)


def capital_block(p, y0, y1):
    p.hull([(sx * (0.3 if low else 0.46), y0 if low else y1 - 0.2, z) for sx in (-1, 1) for low in (0, 1) for z in (-0.02, 0.26 if low else 0.42)], worn=0.0)
    p.box((-0.5, y1 - 0.2, -0.02), (0.5, y1, 0.46), None, 0.04)


def capital_skulls(p, y0, y1):
    p.box((-0.34, y0, -0.02), (0.34, y1 - 0.2, 0.2))
    for x in (-0.24, 0.0, 0.24):
        p.skull((x, y0 + 0.06, 0.2), 0.14, BONE, small=True)
    p.box((-0.5, y1 - 0.2, -0.02), (0.5, y1, 0.44), None, 0.04)


def capital_gilt(p, y0, y1):
    capital_block(p, y0, y1)
    sun(p, (0, (y0 + y1) / 2 - 0.08, 0.34), 0.2, 10)


def capital_horns(p, y0, y1):
    capital_block(p, y0, y1)
    for side in (-1, 1):
        p.tube([(side * 0.34, y0 + 0.1, 0.2, 0.08), (side * 0.52, y0 + 0.05, 0.42, 0.065), (side * 0.5, y0 + 0.34, 0.6, 0.035), (side * 0.42, y0 + 0.52, 0.56, 0.006)], IRON, 5)


def plaque(colour):
    def make(p):
        p.box((-0.36, 0.34, 0.52), (0.36, 0.72, 0.575), colour, 0.02)
        for i in range(3):
            p.box((-0.27, 0.42 + i * 0.09, 0.57), (0.27 - 0.13 * (i == 0), 0.45 + i * 0.09, 0.583), colour, 0.0, 0.5)
    return make


def corbel_skull(p):
    p.skull((0, 4.86, 0.26), 0.24, BONE)


def corbel_sun(p):
    sun(p, (0, 5.35, 0.52), 0.19, 10)


def corbel_face(p):
    """A weathered face that holds the rib up."""
    p.ball((0, 5.0, 0.26), (0.18, 0.24, 0.14), None, 1)
    for x in (-0.075, 0.075):
        p.ball((x, 5.05, 0.37), (0.045, 0.035, 0.03), "#2a2622", 0)
    p.hull([(-0.03, 5.08, 0.38), (0.03, 5.08, 0.38), (0, 4.95, 0.45), (-0.045, 4.93, 0.38), (0.045, 4.93, 0.38)])


def corbel_claw(p):
    for x in (-0.18, 0, 0.18):
        p.tube([(x, 5.2, 0.4, 0.07), (x, 4.95, 0.5, 0.06), (x * 0.9, 4.65, 0.36, 0.01)], IRON, 5)


def boss_skull(p):
    p.push((0, 5.57, 0), (90, 0, 0))
    p.skull((0, -0.16, 0), 0.2, BONE)
    p.pop()


def boss_sun(p):
    p.push((0, 5.6, 0), (90, 0, 0))
    sun(p, (0, 0, 0), 0.42, 16)
    p.pop()


def boss_rose(p):
    for i in range(6):
        a = math.tau * i / 6
        p.ball((math.cos(a) * 0.22, 5.6, math.sin(a) * 0.22), (0.13, 0.07, 0.13), None, 1)
    p.ball((0, 5.58, 0), (0.12, 0.08, 0.12), None, 1)


def boss_spike(p):
    p.lathe([(5.5, 0.01), (5.62, 0.16), (5.72, 0.2)], 6, IRON)


# ------------------------------------------------------------------------------------------------ columns


def column_cluster(s):
    """A round pier with eight thin shafts about it, and skulls under the capital."""
    p = Piece("column", FREE)
    p.lathe([(0, 0.95), (0.2, 0.95), (0.26, 0.88), (0.42, 0.84), (0.5, 0.74)], 8, turn=0.5)
    p.lathe([(0.45, 0.5), (4.75, 0.48)], 12, cap=False)
    for i in range(8):
        a = math.tau * (i + 0.5) / 8
        at = (math.cos(a) * 0.52, math.sin(a) * 0.52)
        p.lathe([(0.45, 0.15), (0.58, 0.11), (2.5, 0.11), (2.56, 0.15), (2.66, 0.15), (2.72, 0.11), (4.6, 0.11), (4.72, 0.16)], 6, None, at, cap=False)
    p.lathe([(4.72, 0.68), (4.8, 0.72), (4.88, 0.66), (5.2, 0.7), (5.46, 0.95), (5.5, 1.02)], 8, turn=0.5)
    for i in range(8):
        a = math.tau * i / 8
        p.push((math.cos(a) * 0.66, 4.9, math.sin(a) * 0.66), (0, 90 - math.degrees(a), 0))
        p.skull((0, 0, 0), 0.17, BONE)
        p.pop()
    p.box((-1.0, 5.6, -1.0), (1.0, HIGH, 1.0), None, 0.07)
    p.lathe([(5.5, 1.02), (5.62, 1.1)], 8, turn=0.5, cap=False)
    return p


def column_fluted(s):
    """A fluted drum column, cracked and chipped."""
    p = Piece("column", FREE)
    p.box((-0.68, 0, -0.68), (0.68, 0.26, 0.68), None, 0.06, chip=0.6)
    p.lathe([(0.26, 0.8), (0.34, 0.86), (0.42, 0.8), (0.48, 0.7)], 16)
    y = 0.48
    for i in range(5):
        h = (4.95 - 0.48) / 5
        r = 0.64 - 0.012 * i
        p.lathe([(y + 0.01, r * 0.97), (y + 0.05, r), (y + h - 0.05, r - 0.01), (y + h - 0.01, r * 0.96)], 20, None, (p.rng.uniform(-0.015, 0.015), p.rng.uniform(-0.015, 0.015)), flute=0.1, turn=0.0, rough=0.02)
        y += h
    p.lathe([(4.95, 0.62), (5.02, 0.7), (5.1, 0.66), (5.24, 0.74), (5.5, 1.0)], 16)
    p.box((-1.04, 5.5, -1.04), (1.04, HIGH, 1.04), None, 0.09, chip=0.5)
    return p


def column_gilt(s):
    """An eight-sided temple pillar, banded with gold, a sun on each broad face."""
    p = Piece("column", FREE)
    p.lathe([(0, 0.96), (0.16, 0.96), (0.2, 0.88), (0.36, 0.86), (0.46, 0.74), (0.52, 0.72)], 8, turn=0.5)
    p.lathe([(0.5, 0.66), (4.8, 0.62)], 8, turn=0.5, cap=False)
    for y, h in ((0.62, 0.12), (2.7, 0.1), (3.5, 0.1), (4.62, 0.14)):
        p.lathe([(y, 0.67), (y + 0.02, 0.71), (y + h - 0.02, 0.71), (y + h, 0.66)], 8, GOLD, turn=0.5, cap=False)
    for i in range(4):
        a = math.tau * i / 4
        r = 0.645 * math.cos(math.pi / 8)
        p.push((math.cos(a) * r, 3.15, math.sin(a) * r), (0, 90 - math.degrees(a), 0))
        sun(p, (0, 0, 0), 0.24, 10)
        p.pop()
    p.lathe([(4.8, 0.62), (4.9, 0.7), (5.05, 0.7), (5.5, 1.06)], 8, turn=0.5)
    for i in range(8):  # leaves that curl out under the slab
        a = math.tau * (i + 0.5) / 8
        p.push((0, 0, 0), (0, 90 - math.degrees(a), 0))
        p.hull([(-0.16, 4.92, 0.66), (0.16, 4.92, 0.66), (-0.2, 5.3, 0.9), (0.2, 5.3, 0.9), (0, 5.42, 1.08), (0, 5.2, 1.02), (0, 5.0, 0.72)], GOLD)
        p.pop()
    p.box((-1.08, 5.5, -1.08), (1.08, HIGH, 1.08), None, 0.07)
    return p


def column_twist(s):
    """A pillar of black stone, sharp-edged and wrung round itself, with spikes that hold the roof."""
    p = Piece("column", FREE)
    p.lathe([(0, 0.95), (0.22, 0.95), (0.3, 0.8), (0.5, 0.78), (0.6, 0.66)], 4, turn=0.5)
    rows = [(0.55 + 0.42 * i, 0.7 if i in (0, 10) else 0.66) for i in range(11)]
    p.lathe(rows, 12, flute=0.17, twist=24, cap=False)
    for y in (2.62, 3.0):
        p.lathe([(y, 0.7), (y + 0.03, 0.75), (y + 0.09, 0.75), (y + 0.12, 0.7)], 12, IRON, cap=False)
    p.lathe([(4.7, 0.68), (4.85, 0.78), (5.0, 0.72), (5.5, 1.05)], 8, turn=0.5)
    for i in range(8):
        a = math.tau * i / 8
        c, n = math.cos(a), math.sin(a)
        p.tube([(c * 0.66, 4.86, n * 0.66, 0.08), (c * 1.02, 4.9, n * 1.02, 0.07), (c * 1.2, 5.24, n * 1.2, 0.045), (c * 1.12, 5.6, n * 1.12, 0.006)], IRON, 5, 2)
    p.box((-1.0, 5.5, -1.0), (1.0, HIGH, 1.0), None, 0.08)
    return p


def column_timber(s):
    p = Piece("column", FREE)
    p.box((-0.68, 0, -0.68), (0.68, 0.16, 0.68), OAK, 0.04)
    p.box((-0.6, 0.16, -0.6), (0.6, 0.3, 0.6), OAK, 0.04)
    for x in (-0.28, 0.28):  # four trunks strapped together
        for z in (-0.28, 0.28):
            p.lathe([(0.3, 0.31), (1.6, 0.3), (3.2, 0.29), (5.4, 0.27)], 9, PINE, (x, z), FACE * p.rng.uniform(0.8, 1.05), rough=0.06, cap=False)
    for y in (0.9, 2.3, 4.2):
        p.box((-0.59, y, -0.59), (0.59, y + 0.13, 0.59), IRON, 0.05)
        for i in range(4):
            p.push(turn=(0, 90 * i, 0))
            for x in (-0.35, 0, 0.35):
                p.ball((x, y + 0.065, 0.6), 0.035, RUST, 0)
            p.pop()
    for i in range(2):
        p.push(turn=(0, 90 * i, 0))
        p.box((-1.6, 5.56 - 0.0 * i, -0.26), (1.6, HIGH, 0.26), OAK, 0.05)
        for side in (-1, 1):
            p.hull([(side * x, y, z) for x, y in ((0.5, 4.3), (0.5, 4.62), (1.45, 5.58), (1.12, 5.58)) for z in (-0.12, 0.12)], PINE)
        p.pop()
    return p


def column_rock(s, v):
    """Flowstone: a stalagmite and a stalactite grown together, ribbed and ringed."""
    p = Piece(f"column{v}", FREE, seed=v + 1)
    n = 14
    lobes = [p.rng.uniform(0.86, 1.0) for _ in range(n)]
    k = lobes.index(max(lobes))
    lobes[k] = 1.0
    rows, y = [], 0.0
    while y < HIGH + 0.01:
        waist = 0.7 + 0.24 * max(0.0, 1 - y / 1.0) ** 1.5 + (max(0.0, y - 3.0) / 3.0) ** 2.2 * (0.7 + 0.25 * v)
        rows.append((min(y, HIGH), waist + p.rng.uniform(-0.03, 0.03)))
        y += 0.5
    rings = []
    for i, (y, r) in enumerate(rows):
        rings.append([(math.cos(math.tau * (s2 + 0.1 * math.sin(y + v)) / n) * r * lobes[s2] * (1 if y < 2.8 else p.rng.uniform(0.94, 1.03)), y,
                       math.sin(math.tau * (s2 + 0.1 * math.sin(y + v)) / n) * r * lobes[s2] * (1 if y < 2.8 else p.rng.uniform(0.94, 1.03))) for s2 in range(n)])
    for i in range(len(rings) - 1):
        for a in range(n):
            q = (a + 1) % n
            p.face([rings[i][q], rings[i][a], rings[i + 1][a]])
            p.face([rings[i][q], rings[i + 1][a], rings[i + 1][q]])
    for i in range(5 + v):  # drips beside it, overhead
        a = p.rng.uniform(0, math.tau)
        r = p.rng.uniform(1.0, 1.35)
        long = p.rng.uniform(0.5, 1.5)
        p.tube([(math.cos(a) * r, HIGH, math.sin(a) * r, 0.2), (math.cos(a) * r, HIGH - long * 0.5, math.sin(a) * r, 0.1), (math.cos(a) * r, HIGH - long, math.sin(a) * r, 0.012)], None, 6, 2, rough=0.2)
    s["grow"](p)
    return p


# ------------------------------------------------------------------------------------------------ doors


def leaf(make, both=("l", "r")):
    """A door leaf standing open, folded back on the corridor's wall: hinged at x = 0, its free edge at x = 3.2 (`l`), or the
    mirror image of it (`r`)."""
    out = []
    for hand in both:
        p = Piece(f"leaf_{hand}", WALL)
        p.push(scale=(1 if hand == "l" else -1, 1, 1))
        make(p)
        p.pop()
        out.append(p)
    return out


def leaf_top(x, wide=3.2, low=2.95, high=4.95):
    u = max(0.0, min(1.0, x / wide))
    return low + (high - low) * (1 - (1 - u) ** 1.9)


def planks(p, n, wide, top, colour, z0=0.17, z1=0.265, skip=()):
    w = wide / n
    for i in range(n):
        if i in skip:
            continue
        a, b = i * w + 0.008, (i + 1) * w - 0.008
        p.hull([(x, y, z) for x in (a, b) for y in (0.05, top(x)) for z in (z0, z1 - 0.012)] + [(x, y, z1) for x in (a + 0.012, b - 0.012) for y in (0.06, top(x) - 0.012)],
               colour, FACE * p.rng.uniform(0.8, 1.06), 0.014)


def strap(p, y, wide, colour=IRON, z=0.262, h=0.1, scroll=True):
    p.box((0.0, y - h / 2, z), (wide * 0.92, y + h / 2, z + 0.035), colour, 0.012)
    if scroll:
        for side in (-1, 1):
            p.tube([(wide * 0.82, y, z + 0.015, 0.03), (wide * 0.92, y + side * 0.14, z + 0.015, 0.028), (wide * 0.84, y + side * 0.26, z + 0.015, 0.022), (wide * 0.76, y + side * 0.2, z + 0.015, 0.014)], colour, 3, 1)
    for i in range(6):
        p.stud((0.18 + i * wide * 0.14, y, z + 0.035), 0.034, 0.02, RUST)


def ring_pull(p, x, y, colour=IRON, r=0.13, z=0.3):
    n = 8
    pts = [(x + math.cos(math.tau * i / n) * r, y + math.sin(math.tau * i / n) * r, z, 0.02) for i in range(n + 1)]
    p.tube(pts, colour, 5, 1)


def leaf_oak(p):
    planks(p, 8, 3.2, leaf_top, "#80583a")
    for y in (0.7, 2.0, 3.0):
        strap(p, y, 3.2)
    p.skull((2.85, 1.55, 0.265), 0.085, IRON)
    ring_pull(p, 2.85, 1.42)


def leaf_broken(p):
    planks(p, 8, 3.2, lambda x: leaf_top(x) - (0.0 if x < 1.3 else 0.5 + 0.35 * math.sin(x * 9)), "#6f6350", skip=(4, 6))
    strap(p, 0.8, 2.2, RUST, scroll=False)
    strap(p, 2.1, 3.2, RUST, scroll=False)


def leaf_bronze(p):
    p.hull([(x, y, z) for x, y in [(0, 0.05), (3.2, 0.05)] + [(3.2 * i / 8, leaf_top(3.2 * i / 8)) for i in range(9)] for z in (0.17, 0.25)], BRONZE, worn=0.0)
    for i in range(4):
        x = 0.42 + i * 0.79
        for j in range(5):
            y = 0.5 + j * 0.86
            if y + 0.36 > leaf_top(x - 0.36):
                continue
            p.slab([(x - 0.33, y - 0.36), (x + 0.33, y - 0.36), (x + 0.33, y + 0.36), (x - 0.33, y + 0.36)], 0.24, 0.27, "#6e4f26", 0.02, back=False)
            if i == 2 and j in (1, 3):
                sun(p, (x, y, 0.268), 0.27, 8, GOLD, 0.03)
            else:
                p.stud((x, y, 0.27), 0.17, 0.07, GOLD, 8)


def leaf_iron(p):
    p.hull([(x, y, z) for x, y in [(0, 0.05), (3.2, 0.05)] + [(3.2 * i / 8, leaf_top(3.2 * i / 8)) for i in range(9)] for z in (0.17, 0.235)], "#454652", worn=0.0)
    for i in range(5):
        x = 0.06 + i * 0.77
        p.hull([(x + dx, y, z) for dx, z in ((-0.06, 0.225), (0.06, 0.225), (0, 0.285)) for y in (0.05, leaf_top(x) - 0.05)], IRON)
    for y in (0.5, 1.5, 2.5, 3.5):
        x0 = 0.0 if y < 2.9 else 0.7
        p.box((x0, y - 0.06, 0.225), (3.2, y + 0.06, 0.262), IRON, 0.015)
        for i in range(4):
            x = 0.445 + i * 0.77
            if y + 0.5 < leaf_top(x) - 0.2:
                p.hull([(x - 0.1, y + 0.5, 0.23), (x + 0.1, y + 0.5, 0.23), (x, y + 0.6, 0.23), (x, y + 0.4, 0.23), (x, y + 0.5, 0.34)], "#747684")


def leaf_gate(p):
    """The mine's gate: rough planks on a crossed frame."""
    planks(p, 9, 3.2, lambda x: 3.0 + 0.12 * math.sin(x * 13), PINE, 0.17, 0.235)
    for y in (0.35, 1.6, 2.75):
        p.box((0.02, y - 0.11, 0.23), (3.18, y + 0.11, 0.3), OAK, 0.02)
    for a, b in (((0.1, 0.45), (3.1, 1.5)), ((0.1, 2.65), (3.1, 1.7))):
        p.hull([(a[0], a[1] + d, z) for d in (-0.1, 0.1) for z in (0.23, 0.285)] + [(b[0], b[1] + d, z) for d in (-0.1, 0.1) for z in (0.23, 0.285)], OAK)
    for y in (0.35, 2.75):
        p.box((0.0, y - 0.05, 0.295), (1.0, y + 0.05, 0.32), RUST, 0.01)


# ------------------------------------------------------------------------------------------------ carvings on the walls


def frame(p, x, y0, y1, deep=0.24, wide=0.18, colour=None, chip=0.0):
    for side in (-1, 1):
        a, b = sorted((side * x, side * (x - wide)))
        courses(p, a, b, -0.02, deep, y0, y1, 0.7, 0.03, chip)
    p.box((-x - 0.06, y0 - 0.16, -0.02), (x + 0.06, y0, deep + 0.05), colour, 0.035, chip=chip)
    p.box((-x - 0.06, y1, -0.02), (x + 0.06, y1 + 0.18, deep + 0.05), colour, 0.035, chip=chip)
    p.face([(-x + wide, y0, 0.012), (x - wide, y0, 0.012), (x - wide, y1, 0.012), (-x + wide, y1, 0.012)], None, 0.34)


def panel_shelves(s):
    """Shelves of the dead: skulls in rows, long bones in stacks, and one still in a winding sheet."""
    p = Piece("panel", WALL)
    x, y0, y1 = 1.35, 0.66, 3.5
    frame(p, x, y0, y1, 0.27)
    inner = x - 0.18
    for k in (1, 2):
        y = y0 + (y1 - y0) * k / 3
        p.box((-inner, y - 0.05, 0.0), (inner, y + 0.05, 0.25), None, 0.02)
    shelf = (y1 - y0) / 3
    for i in range(9):  # the lowest: ends of long bones, stacked
        for j in range(3):
            bx = -inner + 0.16 + i * 0.255 + (0.12 if j % 2 else 0)
            if bx < inner - 0.1:
                p.stud((bx, y0 + 0.12 + j * 0.2, 0.12), (0.1, 0.09), 0.1, BONE, 5, FACE * p.rng.uniform(0.75, 1.0))
    y = y0 + shelf + 0.05  # the middle: a wrapped body
    p.tube([(-inner + 0.1, y + 0.13, 0.13, 0.07), (-inner + 0.4, y + 0.17, 0.13, 0.12), (-0.2, y + 0.2, 0.13, 0.12), (0.45, y + 0.2, 0.13, 0.12), (0.72, y + 0.17, 0.13, 0.075), (0.92, y + 0.18, 0.13, 0.11), (1.08, y + 0.16, 0.13, 0.06)],
           "#a69a80", 7, 1, rough=0.08)
    for bx in (-0.75, -0.25, 0.3):
        p.tube([(bx, y + 0.02, 0.25, 0.018), (bx + 0.03, y + 0.24, 0.255, 0.018), (bx + 0.05, y + 0.34, 0.14, 0.018)], "#6d5f4a", 4, 1)
    y += shelf
    for i in range(7):  # the highest: skulls
        if i != 4:
            p.skull((-inner + 0.2 + i * 0.32, y, 0.1), 0.15, BONE, (0, p.rng.uniform(-25, 25), 0), True)
    p.lathe([(y, 0.05), (y + 0.2, 0.045)], 6, "#d8cba0", (-inner + 0.2 + 4 * 0.32, 0.16))
    return p


def panel_relief(s):
    """A worn relief: a ship over waves under a broken pediment."""
    p = Piece("panel", WALL)
    frame(p, 1.35, 0.7, 3.2, 0.2, chip=0.5)
    for j in range(4):
        y = 0.95 + j * 0.24
        pts = [(-1.15 + i * 0.115, y + 0.07 * math.sin(i * 1.05 + j * 1.6), 0.05, 0.05) for i in range(21)]
        p.tube(pts, None, 5, 1)
    p.hull([(-0.75, 1.95, 0.02), (0.8, 1.95, 0.02), (-0.5, 1.72, 0.02), (0.5, 1.72, 0.02), (-0.7, 1.92, 0.15), (0.72, 1.92, 0.15), (-0.45, 1.72, 0.12), (0.45, 1.72, 0.12)])
    p.tube([(0, 1.9, 0.07, 0.035), (0, 2.5, 0.07, 0.03), (0, 3.05, 0.07, 0.025)], None, 5, 1)
    p.hull([(-0.02, 2.9, 0.03), (-0.6, 2.2, 0.03), (-0.05, 2.12, 0.03), (-0.25, 2.4, 0.15)])
    p.hull([(0.06, 2.95, 0.03), (0.62, 2.25, 0.03), (0.06, 2.12, 0.03), (0.28, 2.4, 0.15)])
    p.hull([(x, y, z) for x, y in ((-1.4, 3.38), (0.35, 3.38), (0.1, 3.72), (-0.15, 3.86)) for z in (0.0, 0.22)])
    p.hull([(x, y, z) for x, y in ((0.75, 3.38), (1.4, 3.38), (0.85, 3.58)) for z in (0.0, 0.2)])
    return p


def panel_sun(s):
    """A blind arch with the sun in it, gilded, over two rows of candles."""
    p = Piece("panel", WALL)
    p.box((-1.35, 0.5, -0.02), (1.35, 0.68, 0.3), None, 0.04)
    p.face([(-1.05, 0.68, 0.012), (1.05, 0.68, 0.012), (1.05, 3.0, 0.012), (0.6, 3.75, 0.012), (0.0, 4.2, 0.012), (-0.6, 3.75, 0.012), (-1.05, 3.0, 0.012)], None, 0.42)
    for side in (-1, 1):
        p.lathe([(0.68, 0.15), (0.78, 0.11), (2.72, 0.1), (2.8, 0.15), (2.92, 0.16)], 8, None, (side * 1.18, 0.12), cap=False)
        p.lathe([(1.7, 0.12), (1.72, 0.14), (1.78, 0.14), (1.8, 0.12)], 8, GOLD, (side * 1.18, 0.12), cap=False)
    p.arch(1.05, 2.92, 4.25, 0.0, 0.16, True, 0.24, 13, 0.02, None, 0.04)
    p.hull([(sx * 0.12, y, z) for sx in (-1, 1) for y in (4.12, 4.62) for z in (0.0, 0.26)], GOLD, worn=0.0)
    sun(p, (0, 2.55, 0.02), 0.82, 24, GOLD, 0.09)
    for i in range(7):
        x = -0.75 + i * 0.25
        h = p.rng.uniform(0.14, 0.34)
        p.lathe([(0.68, 0.045), (0.68 + h, 0.04)], 6, "#d9cfae", (x, 0.17 + 0.06 * (i % 2)))
    return p


def panel_shield(s):
    """A black shield hung on chains, with spears crossed behind it."""
    p = Piece("panel", WALL)
    for side in (-1, 1):
        p.push((0, 2.45, 0.06), (0, 0, side * 38))
        p.box((-0.035, -1.75, -0.03), (0.035, 1.7, 0.04), "#3b2a22", 0.0)
        p.hull([(-0.13, 1.7, 0), (0.13, 1.7, 0), (0, 2.2, 0), (0, 1.62, 0), (0, 1.75, 0.05)], "#5b5c66")
        p.pop()
    outline = [(-0.72, 3.35), (-0.78, 2.6), (-0.55, 1.75), (0, 1.15), (0.55, 1.75), (0.78, 2.6), (0.72, 3.35), (0.3, 3.2), (0, 3.4), (-0.3, 3.2)]
    p.slab(outline, 0.1, 0.2, "#454652", 0.05)
    p.slab([(x * 0.78, 2.42 + (y - 2.42) * 0.78) for x, y in outline], 0.19, 0.235, BLOOD, 0.02, back=False)
    p.hull([(-0.12, 2.5, 0.22), (0.12, 2.5, 0.22), (0, 2.95, 0.22), (0, 1.8, 0.22), (0, 2.5, 0.34)], IRON)
    p.hull([(-0.42, 2.62, 0.22), (0.42, 2.62, 0.22), (0, 2.5, 0.22), (0, 2.74, 0.22), (0, 2.62, 0.3)], IRON)
    for side in (-1, 1):
        for i in range(9):
            y = 3.3 + i * 0.2
            wide = (0.05, 0.03) if i % 2 else (0.028, 0.05)
            p.hull([(side * 0.6 + a * wide[0], y + b * 0.12, 0.09 + c * wide[1]) for a, b, c in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1))], IRON)
    return p


def panel_tools(s):
    """The miners' rack: picks, a shovel, coils of rope and a lamp."""
    p = Piece("panel", WALL)
    for x in (-1.25, 1.25):
        p.box((x - 0.1, 0.0, 0.0), (x + 0.1, 3.4, 0.12), OAK, 0.02)
    for y in (1.0, 2.3, 3.15):
        p.box((-1.45, y - 0.1, 0.1), (1.45, y + 0.1, 0.17), PINE, 0.02)
    for x, tilt in ((-0.95, 6), (-0.45, -5)):
        p.push((x, 1.6, 0.21), (0, 0, tilt))
        p.box((-0.03, -1.0, -0.03), (0.03, 1.05, 0.03), "#7a5636", 0.01)
        p.tube([(-0.42, 0.72, 0, 0.012), (-0.2, 0.9, 0, 0.04), (0, 0.96, 0, 0.055), (0.2, 0.9, 0, 0.04), (0.42, 0.72, 0, 0.012)], IRON, 5, 2)
        p.pop()
    p.push((0.15, 1.6, 0.21), (0, 0, 3))
    p.box((-0.028, -0.45, -0.028), (0.028, 1.2, 0.028), "#7a5636", 0.01)
    p.hull([(x, y, z) for x, y in ((-0.17, -0.4), (0.17, -0.4), (0.15, -0.85), (-0.15, -0.85), (0, -1.02)) for z in (-0.02, 0.02)], RUST)
    p.pop()
    for k in range(3):
        n = 10
        r = 0.27 - k * 0.035
        p.tube([(0.85 + math.cos(math.tau * i / n) * r, 1.95 + math.sin(math.tau * i / n) * r * 1.25, 0.2 + 0.035 * k, 0.035) for i in range(n + 1)], "#a08a5c", 5, 1)
    p.box((0.72, 2.55, 0.17), (1.0, 2.6, 0.33), IRON, 0.01)
    p.box((0.77, 2.6, 0.2), (0.95, 2.85, 0.31), "#ffcf78", 0.02, GLOW)
    p.lathe([(2.85, 0.1), (2.95, 0.03)], 6, IRON, (0.86, 0.25))
    return p


def panel_flow(s):
    """A curtain of flowstone down the cave's wall, with roots over it."""
    p = Piece("panel", WALL)
    n = 9
    for i in range(n):
        x = -1.6 + 3.2 * i / (n - 1)
        top = 5.6 - 0.9 * abs(math.sin(i * 1.7))
        foot = 0.0 if i % 3 else p.rng.uniform(1.0, 2.4)
        r = p.rng.uniform(0.15, 0.2)
        p.tube([(x, top + 0.4, 0.02, r * 0.4), (x + 0.04, top, 0.09, r), (x, (top + foot) / 2, 0.1, r * p.rng.uniform(0.85, 1.1)), (x + 0.03, foot + 0.3, 0.09, r * 0.8), (x, foot, 0.08, 0.02 if foot else r)], None, 6, 1, rough=0.12)
    for i in range(4):
        x = p.rng.uniform(-1.3, 1.3)
        p.tube([(x, HIGH, 0.12, 0.09), (x + p.rng.uniform(-0.4, 0.4), 4.6, 0.3, 0.07), (x + p.rng.uniform(-0.6, 0.6), 3.4, 0.24, 0.04), (x + p.rng.uniform(-0.7, 0.7), 2.3, 0.22, 0.01)], "#5a4630", 4, 2)
    return p


def panel_claws(s):
    """Where something great has sharpened its claws, and left a tooth and a rib in the rock."""
    p = Piece("panel", WALL)
    for i in range(14):
        p.rock((-1.5 + (i % 7) * 0.5, 0.7 + 1.5 * (i // 7) + 0.35 * math.sin(i * 2.3), 0.0), (0.52, 1.1, 0.23), None, 14, 0.35)
    for i in range(4):
        x = -0.75 + i * 0.42
        p.push((x, 2.5, 0.2), (0, 0, -16))
        p.hull([(-0.07, -0.9, 0.06), (0.07, -0.9, 0.06), (0, 1.0, 0.06), (0, 0.9, 0.0), (-0.12, 0.1, 0.075), (0.12, 0.1, 0.075), (0, 0, 0.0)], "#1c100c")
        p.pop()
    for x, h, lean in ((-1.35, 1.9, 0.2), (1.15, 2.4, -0.25), (1.45, 1.6, -0.1)):
        p.tube([(x, 0, 0.14, 0.13), (x + lean * 0.3, h * 0.5, 0.2, 0.1), (x + lean, h * 0.85, 0.22, 0.055), (x + lean * 1.7, h, 0.16, 0.01)], BONE, 6, 3)
    return p


# ------------------------------------------------------------------------------------------------ mine, cave and lair


def frame_timber(s, cells, name="arch"):
    """A timber set: two round posts, a cap beam, braces and iron at the joints."""
    p = Piece(f"{name}{cells}", GAP)
    half = cells * CELL / 2
    for side in (-1, 1):
        x = side * (half - 0.165)
        p.lathe([(0, 0.165), (1.5, 0.16), (3.0, 0.155), (4.4, 0.15)], 8, PINE, (x, 0), FACE * p.rng.uniform(0.85, 1.05), rough=0.05, cap=False)
        p.box((x - 0.18, 0, -0.18), (x + 0.18, 0.2, 0.18), OAK, 0.03)
        p.hull([(side * a, y, z) for a, y in ((half - 0.3, 3.35), (half - 0.3, 3.62), (half - 1.4, 4.44), (half - 1.12, 4.44)) for z in (-0.09, 0.09)], PINE, worn=0.0)
        p.box((min(x - 0.17, x + 0.17), 4.1, -0.19), (max(x - 0.17, x + 0.17), 4.2, 0.19), IRON, 0.01)
        p.box((x - 0.24, 4.4, -0.26), (x + 0.24, 4.92, 0.26), IRON, 0.02)
        for z in (-0.27, 0.27):
            for dx in (-0.13, 0.13):
                p.ball((x + dx, 4.66, z), 0.045, RUST, 0)
    p.box((-half, 4.42, -0.22), (half, 4.9, 0.22), OAK, 0.05)
    n = cells * 5
    for i in range(n):  # lagging: planks laid across the tops, up to the roof
        x = -half + (i + 0.5) * 2 * half / n
        if p.rng.random() < 0.85:
            p.box((x - half / n + 0.02, 4.9, -0.12 + p.rng.uniform(-0.04, 0.04)), (x + half / n - 0.02, HIGH - p.rng.uniform(0.0, 0.25), 0.1), PINE, 0.0, FACE * p.rng.uniform(0.6, 0.95))
    return p


def post_timber(s):
    p = Piece("post", WALL)
    p.lathe([(0, 0.17), (2.3, 0.16), (4.4, 0.15)], 8, PINE, (0, 0.16), rough=0.05, cap=False)
    p.box((-0.24, 0, -0.02), (0.24, 0.16, 0.34), OAK, 0.03)
    p.box((-0.34, 4.38, -0.02), (0.34, 4.62, 0.34), OAK, 0.04)
    for y in (1.2, 3.6):
        p.box((-0.18, y, -0.02), (0.18, y + 0.08, 0.335), IRON, 0.01)
    return p


def plate_timber(s):
    p = Piece("plate", WALL)
    p.box((-CELL / 2, 4.62, -0.02), (CELL / 2, 4.96, 0.27), OAK, 0.045)
    n = 9
    for i in range(n):  # boards behind it, up to the roof
        x = -CELL / 2 + (i + 0.5) * CELL / n
        p.box((x - 0.2, 4.9, 0.02), (x + 0.2, HIGH - p.rng.uniform(0, 0.2), 0.1), PINE, 0.0, FACE * p.rng.uniform(0.6, 0.95))
    return p


def pedestal_crates(s):
    p = Piece("pedestal", FREE)
    for lo, hi in (((-0.66, 0.0, -0.66), (0.66, 0.52, 0.66)), ((-0.55, 0.52, -0.55), (0.55, 0.9, 0.55))):
        p.box([v * 0.95 for v in lo[:1]] + [lo[1]] + [lo[2] * 0.95], (hi[0] * 0.95, hi[1], hi[2] * 0.95), PINE, 0.0, FACE * 0.8)
        for i in range(4):
            p.push(turn=(0, 90 * i, 0))
            w, z = hi[0], hi[2]
            for y in (lo[1], hi[1] - 0.1):
                p.box((-w, y, z * 0.93), (w, y + 0.1, z), OAK, 0.01)
            for x in (-w, w - 0.1):
                p.box((x, lo[1] + 0.1, z * 0.93), (x + 0.1, hi[1] - 0.1, z), OAK, 0.01)
            p.pop()
    return p


def brace_timber(s):
    """The mine's corbel: a strut from the wall plate to the beam."""
    p = Piece("corbel", WALL)
    p.hull([(x, y, z) for x in (-0.11, 0.11) for y, z in ((4.55, 0.02), (4.85, 0.02), (5.6, 0.95), (5.6, 0.7))], PINE)
    p.box((-0.15, 4.5, -0.02), (0.15, 4.72, 0.2), IRON, 0.02)
    return p


def mouth_rock(s, cells):
    """A cave mouth: leaning boulders, a rough lintel and what hangs from it."""
    p = Piece(f"arch{cells}", GAP)
    half = cells * CELL / 2
    for side in (-1, 1):
        y = 0.0
        while y < 4.6:
            h = p.rng.uniform(1.0, 1.5)
            r = 0.33 if y + h < 3.4 else 0.33 + max(0.0, y + h * 0.5 - 2.9) * 0.4
            p.rock((side * half, y + h * 0.5, -0.36), (r, h * 0.8, 0.34), None, 16, 0.45)
            y += h * 0.8
    n = cells * 4
    for i in range(n):
        u = (i + 0.5) / n * 2 - 1
        y = 5.55 - 0.75 * abs(u) ** 2.5
        p.rock((u * half, y, -0.3 + p.rng.uniform(-0.08, 0.08)), (half / n * 1.45, p.rng.uniform(0.5, 0.72), 0.5), None, 12)
        if p.rng.random() < 0.7:
            x = u * half + p.rng.uniform(-0.2, 0.2)
            long = p.rng.uniform(0.35, 1.0)
            p.tube([(x, y - 0.3, -0.3, 0.15), (x, y - 0.3 - long * 0.5, -0.3, 0.08), (x, max(3.0, y - 0.3 - long), -0.3, 0.01)], None, 6, 2, rough=0.15)
    s["mouth"](p, half)
    return p


def mouth_roots(p, half):
    for i in range(int(half)):
        for side in (-1, 1):
            x = side * (half - 0.4 - i * 0.7)
            p.tube([(x, 5.7, 0.12, 0.13), (x + side * 0.35, 4.7, 0.24, 0.1), (x + side * 0.2, 3.9, 0.12, 0.06), (x + side * 0.4, 3.1, 0.18, 0.015)], "#5a4630", 5, 2)
    for side in (-1, 1):
        for y, r in ((3.3, 0.24), (3.75, 0.17)):
            p.lathe([(y, 0.05), (y + 0.05, r), (y + 0.14, r * 0.6)], 8, "#7fb5a4", (side * (half - 0.5), 0.02))


def mouth_teeth(p, half):
    n = int(half * 2)
    for i in range(n):
        u = (i + 0.5) / n * 2 - 1
        y = 5.2 - 0.75 * abs(u) ** 2.5
        long = 0.75 + 0.55 * abs(u)
        p.tube([(u * half * 0.94, y, -0.05, 0.17), (u * half * 0.93, y - long * 0.55, 0.1, 0.11), (u * half * 0.9, max(2.75, y - long), 0.02, 0.012)], BONE, 6, 3)


def buttress_rock(s, v):
    p = Piece(f"buttress{v}", WALL, seed=v + 3)
    y = 0.0
    top = 4.2 + 0.4 * v
    while y < top:
        h = p.rng.uniform(1.3, 2.0)
        k = 1 - 0.55 * y / top
        p.rock((p.rng.uniform(-0.2, 0.2), y + h * 0.4, 0.0), (0.75 * k + 0.12, h * 0.85, 0.3 * k + 0.03), None, 15, 0.3)
        y += h * 0.6
    return p


def pedestal_rock(s):
    p = Piece("pedestal", FREE)
    p.rock((0, 0.38, 0), (0.92, 0.5, 0.92), None, 20, 0.35)
    p.rock((0, 0.72, 0), (0.66, 0.16, 0.66), None, 14, 0.4)
    for i in range(6):
        a = math.tau * i / 6 + 0.3
        p.rock((math.cos(a) * 0.76, 0.12, math.sin(a) * 0.76), (0.17, 0.16, 0.17), None, 10)
    return p


def rubble(s, v):
    p = Piece(f"rubble{v}", WALL, seed=v + 9)
    for i in range(4 + v):
        r = p.rng.uniform(0.07, 0.17)
        p.rock((p.rng.uniform(-0.8, 0.8), r * 0.6, p.rng.uniform(0.04, 0.33 - r)), (r, r * 0.8, r), None, 10, 0.5)
    return p


def grow_nothing(p):
    pass


def grow_shelves(p):
    """Fungus on the columns, out of anyone's way."""
    for i in range(5):
        a, y = i * 2.4, 2.75 + i * 0.33
        r = 0.2 + 0.03 * i
        p.push((math.cos(a) * 0.72, y, math.sin(a) * 0.72))
        p.lathe([(0, 0.06), (0.05, r), (0.12, r * 0.65)], 8, "#7fb5a4")
        p.pop()


# ------------------------------------------------------------------------------------------------ the kits

CRYPT = dict(pointed=True, chip=0.06, gone=0.0, splay=0.0, key=key_skull, dentils=dentil_arcs, shaft=shaft_cluster, capital=capital_skulls,
             plaque=plaque(IRON), corbel=corbel_skull, boss=boss_skull)
RUIN = dict(pointed=False, chip=0.5, gone=0.12, splay=0.0, key=key_plain, dentils=dentil_blocks, shaft=shaft_ruin, capital=capital_block,
            plaque=none, corbel=corbel_face, boss=boss_rose)
TEMPLE = dict(pointed=True, chip=0.0, gone=0.0, splay=0.0, key=key_sun, dentils=dentil_blocks, shaft=shaft_gilt, capital=capital_gilt,
              plaque=plaque(GOLD), corbel=corbel_sun, boss=boss_sun)
CITADEL = dict(pointed=True, chip=0.0, gone=0.0, splay=0.35, key=key_spike, dentils=dentil_spikes, shaft=shaft_blade, capital=capital_horns,
               plaque=plaque(IRON), corbel=corbel_claw, boss=boss_spike)
MINE = dict(chip=0.1)
CAVE = dict(chip=0.5, mouth=mouth_roots, grow=grow_shelves)
LAIR = dict(chip=0.5, mouth=mouth_teeth, grow=grow_nothing)


def masonry(s, column, door, panel, statues):
    out = [doorway(s, n) for n in (1, 2, 3)] + [crossing(s, n) for n in (1, 2, 3)]
    out += [plinth(s), cornice(s), cornice(s, True), pilaster(s), pedestal(s), corbel(s), boss(s), stairs(s), column(s), panel(s)]
    return out + leaf(door) + [make() for make in statues]


def caves(s, panel, statues):
    out = [mouth_rock(s, n) for n in (1, 2, 3)] + [column_rock(s, v) for v in range(4)] + [buttress_rock(s, v) for v in range(4)]
    out += [pedestal_rock(s), panel(s), stairs(s, rock=True)] + [rubble(s, v) for v in range(3)]
    return out + [make() for make in statues]


KITS = {
    "crypt": lambda: masonry(CRYPT, column_cluster, leaf_oak, panel_shelves, (carvings.mourner, carvings.lantern_bearer)),
    "ruin": lambda: masonry(RUIN, column_fluted, leaf_broken, panel_relief, (carvings.headless, carvings.tide_mother)) + [rubble(RUIN, v) for v in range(3)],
    "temple": lambda: masonry(TEMPLE, column_gilt, leaf_bronze, panel_sun, (carvings.sun_priest, carvings.winged_guardian)),
    "citadel": lambda: masonry(CITADEL, column_twist, leaf_iron, panel_shield, (carvings.black_knight, carvings.gargoyle)),
    "mine": lambda: [frame_timber(MINE, n) for n in (1, 2, 3)] + [post_timber(MINE), plate_timber(MINE), column_timber(MINE), pedestal_crates(MINE),
                                                                  brace_timber(MINE), panel_tools(MINE), stairs(MINE, wood=True)]
    + [rubble(MINE, v) for v in range(3)] + leaf(leaf_gate) + [carvings.old_miner(), carvings.canary_post()],
    "cave": lambda: caves(CAVE, panel_flow, (carvings.squat_idol, carvings.spiral_stone)),
    "lair": lambda: caves(LAIR, panel_claws, (carvings.dragon_idol, carvings.egg_nest)),
}


def write(path, objects):
    for ob in bpy.data.objects:
        ob.select_set(ob in objects)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.gltf(filepath=str(path), export_format="GLB", use_selection=True, export_animations=False, export_yup=True,
                              export_texcoords=True, export_normals=True, export_vertex_color="MATERIAL", export_extras=False, export_apply=False)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    OUT.mkdir(parents=True, exist_ok=True)
    for kit in args or KITS:
        clear()
        made = []
        for p in KITS[kit]():
            ob, count = p.bake()
            made.append(ob)
            print(f"[dungeon] {kit} {p.name}: {count} triangles")
        write(OUT / f"{kit}.glb", made)
        print(f"[dungeon] wrote {kit}: {len(made)} pieces, {(OUT / f'{kit}.glb').stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
