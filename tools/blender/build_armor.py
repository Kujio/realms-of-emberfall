"""Phase 72 and 73: the armour every player can be seen in: headgear, shoulders, gloves, belts and boots here, chests,
sleeves, bracers, leggings, cloaks and shawls in armor_body.py, veils and masks (Phase 75) in armor_masks.py; in cloth, leather, chain and plate, each in four grades
(one for every two tiers of gear). Runs inside Blender:

  blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_armor.py [-- plate cloth]

A piece is modelled once, round sockets of unit size (tools/blender/armor_parts.py), and bent to each of the 19 bodies by
the client from what tools/armor_fit.py measured. Writes client/data/armor_pieces.json. With names after `--` only those
kinds are made anew. All of it is our own work: no outside models."""
import base64
import json
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from mathutils import Vector  # noqa: E402

from armor_body import BODY, CLOTH  # noqa: E402
from armor_masks import MASKS  # noqa: E402
from armor_parts import DARK, GEM, MAIN, SECOND, SOFT, STRAP, TRIM, Part  # noqa: E402

OUT = Path(__file__).resolve().parents[2] / "client" / "data" / "armor_pieces.json"
GRADES = (1, 2, 3, 4)


def mirror_x(pts):
    return [(-p[0], *p[1:]) for p in pts]


def both(fn):
    """The same made for the left (+1) and the right (-1)."""
    fn(1), fn(-1)


def mail(i, j):
    return MAIN, (1.12, 0.8, 0.96)[(i + 2 * j) % 3]


# ------------------------------------------------------------------------------------------------ headgear

def edge_of(rows):
    """The line round the opening for the face: up one side and down the other."""
    return [r[0] for r in rows] + [r[-1] for r in reversed(rows)]


def curtain(p, slot, gap=72, low=-1.2, look=None, wide=1.12, n=12, flare=0.0):
    """What covers the sides and the back of the head and the nape: many of the bodies have no skull there."""
    rows = [p.ring(low, wide + flare, 0.9, wide + flare, gap, n), p.ring(-0.6, wide, 1.0, wide + 0.02, gap, n), p.ring(0.1, wide + 0.02, 1.05, wide + 0.05, gap, n),
            p.ring(0.62, wide - 0.02, 1.05, wide + 0.02, gap, n)]
    p.grid(rows, slot, False, look)
    return rows


def bowl(p, slot, y=0.42, dip=0.35, r=1.17, top=1.3, n=14, look=None, sharp=0.0):
    """The dome of a cap or a helmet; its lowest ring is returned."""
    rows = [p.ring(y, r, r + 0.03, r + 0.05, 0, n, 2.4, dip), p.ring(y + 0.32, r * 0.96, r, r, 0, n, 2.4, dip * 0.5),
            p.ring(y + 0.6, r * 0.76, r * 0.8, r * 0.82, 0, n, 2.3, dip * 0.15), p.ring(top - 0.08, r * 0.4, r * 0.42, r * 0.44, 0, n, 2.1)]
    p.grid(rows, slot, True, look)
    p.fan(rows[-1], (0, top + sharp, -0.05), slot, True, look=(lambda j: look(3, j)) if look else None)
    return rows


def head_cloth(g):
    p = Part("head")
    peak = {1: 1.24, 2: 1.3, 3: 1.38, 4: 1.5}[g]
    n = 14
    rows = [p.ring(-1.35, 1.32, 0.75, 1.3, 40, n), p.ring(-1.0, 1.12, 0.95, 1.15, 42, n), p.ring(-0.4, 1.2, 1.08, 1.24, 46, n), p.ring(0.25, 1.24, 1.16, 1.3, 46, n),
            p.ring(0.75, 1.16, 1.24, 1.28, 38, n), p.ring(1.08, 0.86, 1.2, 1.18, 22, n), p.ring(peak - 0.04, 0.42, 1.0, 0.95, 0.01, n)]
    fold = lambda i, j: (MAIN, 0.92 + 0.12 * (j % 2))  # noqa: E731
    p.grid(rows, MAIN, False, fold)
    tail = (0, peak + 0.05, -1.05) if g < 3 else (0, peak + 0.12, -1.35)
    p.fan(rows[-1], tail, MAIN, False)
    p.rim(edge_of(rows[:-1]) if g == 1 else edge_of(rows), 0.07 if g == 1 else 0.085, SECOND if g == 1 else TRIM, sides=4)
    if g >= 2:  # a yoke over the collar
        low = [p.ring(-1.62, 1.75, 1.35, 1.6, 0, n, 2.2), p.ring(-1.2, 1.2, 1.05, 1.22, 0, n, 2.3)]
        p.grid(low, SECOND, True, lambda i, j: (SECOND, 0.92 + 0.12 * (j % 2)))
        p.rim(low[0], 0.06, TRIM, True, 3)
    if g >= 3:  # a circlet over the brow
        band = [p.ring(0.62, 1.2, 1.34, 1.26, 0.01, 16, 2.4), p.ring(0.82, 1.17, 1.33, 1.24, 0.01, 16, 2.4)]
        p.grid(band, TRIM, False)
        p.gem((0, 0.74, 1.34), (0, 0.1, 1), 0.17 if g == 3 else 0.2, tall=1.35)
        p.sweep([(0, peak + 0.08, -1.2, 0.12), (0, 0.9, -1.75, 0.13), (0, 0.2, -1.8, 0.09), (0, -0.4, -1.65, 0.03)], SECOND, 5)
    if g == 4:  # a crown of points that stands clear of the hood
        for a in range(-60, 61, 30):
            t = math.radians(a)
            x, z = math.sin(t) * 1.2, math.cos(t) * 1.32
            high = 0.62 - abs(a) * 0.004
            p.hull([(x - math.cos(t) * 0.12, 0.8, z + math.sin(t) * 0.12), (x + math.cos(t) * 0.12, 0.8, z - math.sin(t) * 0.12),
                    (x * 0.94, 0.8, z * 0.94), (x * 1.04, 0.8 + high, z * 1.04)], TRIM)
        both(lambda s: p.gem((s * 0.72, 0.74, 1.1), (s * 0.62, 0.1, 0.8), 0.11, tall=1.2))
    return [p]


def head_leather(g):
    p = Part("head")
    curtain(p, SECOND if g > 1 else MAIN, 74 if g < 3 else 66, -1.15)
    seam = lambda i, j: (MAIN, 0.9 + 0.16 * (j % 2))  # noqa: E731
    rows = bowl(p, MAIN, 0.6, 0.5, 1.2, 1.34, look=seam)
    p.rim(rows[0], 0.085, STRAP if g == 1 else TRIM, True, 4)
    p.sweep([(0, 0.62, 1.26, 0.05), (0, 1.08, 0.95, 0.05), (0, 1.36, 0.1, 0.05), (0, 1.14, -0.9, 0.05), (0, 0.4, -1.29, 0.05)], STRAP, 3)

    def cheek(s):  # a flap over the cheek, its strap under the chin
        pts = [(s * 1.2, 0.42, 0.72), (s * 1.26, 0.42, 0.0), (s * 1.24, -0.35, -0.05), (s * 1.12, -0.95, 0.35), (s * 1.12, -0.5, 0.75)]
        p.blade(pts, MAIN if g < 3 else SECOND, 0.06, (s, 0, 0), ridge=0.09)
    both(cheek)
    if g >= 2:
        for a in range(-150, 180, 30):
            t = math.radians(a)
            back = max(0.0, -math.cos(t)) * 0.3
            p.stud((math.sin(t) * 1.22, 0.76 - back, math.cos(t) * (1.24 if abs(a) < 90 else 1.26)), (math.sin(t), 0, math.cos(t)), 0.07, 0.09, TRIM)
    if g == 2:  # a feather at the side
        p.blade([(1.2, 0.5, 0.35), (1.35, 0.95, 0.1), (1.42, 1.55, -0.55), (1.34, 1.75, -0.95), (1.3, 1.2, -0.65), (1.2, 0.6, -0.1)], SOFT, 0.02, (1, 0, 0), ridge=0.05)
    if g >= 3:  # a brow plate with a beast's nose, and horns swept back
        p.hull([(-0.5, 0.62, 1.2), (0.5, 0.62, 1.2), (0, 0.36, 1.34), (0, 0.58, 1.46), (-0.36, 1.0, 1.1), (0.36, 1.0, 1.1), (0, 1.08, 1.14)], SECOND)
        horn = 1.0 if g == 3 else 1.3

        def horns(s):
            p.sweep([(s * 0.8, 0.85, 0.55, 0.2), (s * 1.25, 1.2 * horn ** 0.5, 0.3, 0.17), (s * 1.5 * horn ** 0.5, 1.6 * horn, -0.25, 0.11), (s * 1.42 * horn, 2.0 * horn, -0.75, 0.0)],
                    TRIM, 5)
        both(horns)
    if g == 4:  # thorns down the crown and coals in the brow
        for y, z, h in ((1.02, 0.9, 0.35), (1.25, 0.4, 0.45), (1.27, -0.2, 0.45), (1.1, -0.75, 0.38), (0.7, -1.15, 0.32)):
            way = Vector((0, y, z)).normalized()
            p.stud(Vector((0, y, z)) * 0.98, way + Vector((0, 0.1, -0.35)), 0.12, h, SECOND, 5)
        p.gem((0, 0.78, 1.33), (0, 0.3, 1), 0.13, tall=1.3)
    return [p]


def head_chain(g):
    p = Part("head")
    n = 24
    rows = [p.ring(y, rx, zf, zb, gap, n) for y, rx, zf, zb, gap in ((-1.45, 1.5, 1.05, 1.4, 20), (-1.12, 1.18, 1.08, 1.2, 34), (-0.75, 1.12, 1.06, 1.16, 46), (-0.3, 1.13, 1.06, 1.18, 50),
                                                                 (0.15, 1.15, 1.08, 1.2, 50), (0.55, 1.13, 1.15, 1.18, 42))]
    top = [p.ring(0.85, 1.02, 1.08, 1.08, 0.01, n), p.ring(1.08, 0.72, 0.78, 0.8, 0.01, n), p.ring(1.2, 0.36, 0.4, 0.42, 0.01, n)]
    p.grid(rows + (top if g == 1 else top[:1]), MAIN, False, mail)
    if g == 1:
        p.fan(top[-1], (0, 1.24, 0), MAIN)
        p.rim(edge_of(rows), 0.06, STRAP, sides=3)
        return [p]
    p.rim(edge_of(rows), 0.06, STRAP if g == 2 else TRIM, sides=3)
    panels = lambda i, j: (SECOND, 0.94 + 0.12 * ((j // 2) % 2))  # noqa: E731
    dome = bowl(p, SECOND, 0.62, 0.35, 1.21, 1.4, look=panels, sharp=0.0 if g == 2 else 0.2)
    p.grid([[v * 1.03 + Vector((0, -0.05, 0)) for v in dome[0]], [v * 1.05 + Vector((0, 0.12, 0)) for v in dome[0]]], TRIM, True)
    p.hull([(-0.12, 0.62, 1.24), (0.12, 0.62, 1.24), (-0.1, 0.62, 1.34), (0.1, 0.62, 1.34), (-0.13, -0.18, 1.42), (0.13, -0.18, 1.42), (0, -0.1, 1.5), (-0.1, -0.18, 1.34), (0.1, -0.18, 1.34)],
           TRIM)  # the bar over the nose
    if g >= 3:
        for a in (0, 90, 180, 270):  # ribs up to the point
            t = math.radians(a)
            p.sweep([(math.sin(t) * 1.2, 0.62, math.cos(t) * 1.25, 0.07), (math.sin(t) * 1.0, 1.0, math.cos(t) * 1.02, 0.07), (math.sin(t) * 0.5, 1.32, math.cos(t) * 0.5, 0.06), (0, 1.56, -0.05, 0.05)],
                    TRIM, 3)

        def cheek(s):
            p.blade([(s * 1.2, 0.5, 0.75), (s * 1.27, 0.5, 0.05), (s * 1.24, -0.4, 0.1), (s * 1.0, -0.85, 0.7), (s * 1.05, -0.3, 0.95)], SECOND, 0.05, (s, 0, 0.25), ridge=0.1)
        both(cheek)
    if g == 3:
        p.sweep([(0, 1.5, -0.05, 0.1), (0, 1.85, -0.25, 0.15), (0, 1.8, -0.8, 0.13), (0, 1.3, -1.35, 0.08), (0, 0.8, -1.5, 0.0)], SOFT, 5)
    if g == 4:  # wings
        def wing(s):
            for k, (up, back) in enumerate(((1.05, 0.55), (0.82, 0.85), (0.5, 1.0))):
                root = Vector((s * 1.24, 0.62 - 0.12 * k, 0.45 - 0.1 * k))
                tip = root + Vector((s * (0.42 + 0.1 * k), up, -back))
                half = Vector((0, 0.1, 0.16))
                p.blade([root + half, root + (tip - root) * 0.6 + half * 1.1, tip, root + (tip - root) * 0.55 - half * 1.1, root - half], TRIM if k % 2 == 0 else SECOND, 0.03, (s, 0.1, 0.3), ridge=0.06)
            p.gem((s * 1.28, 0.58, 0.42), (s, 0, 0.35), 0.14)
        both(wing)
        p.gem((0, 0.78, 1.28), (0, 0.15, 1), 0.15, tall=1.3)
    return [p]


def head_plate(g):
    p = Part("head")
    if g <= 2:
        curtain(p, MAIN, 62 if g == 1 else 48, -1.12, wide=1.16, flare=0.12)
        rows = bowl(p, MAIN, 0.62, 0.4, 1.23, 1.4, look=lambda i, j: (MAIN, 0.96 + 0.08 * (j % 2)))
        p.rim(rows[0], 0.08, SECOND if g == 1 else TRIM, True)
        low = p.ring(-1.12, 1.28, 0.9, 1.28, 62 if g == 1 else 48, 12)
        p.rim(low, 0.06, SECOND, sides=3)

        def cheek(s):
            p.blade([(s * 1.22, 0.6, 0.8), (s * 1.28, 0.6, 0.1), (s * 1.26, -0.8, 0.1), (s * 1.0, -1.15, 0.75), (s * 0.95, -0.55, 1.08)], MAIN, 0.05, (s, 0, 0.35), ridge=0.12)
            for y in (0.2, -0.5):
                p.stud((s * 1.32, y, 0.4), (s, 0, 0.2), 0.07, 0.07, SECOND)
        both(cheek)
        if g == 1:  # a brim
            p.grid([rows[0], [Vector((v.x * 1.16, v.y - 0.02, v.z * 1.18)) for v in rows[0]]], SECOND, True)
        else:  # bands over the dome and a visor pushed up
            for a, slot in ((0, TRIM), (90, TRIM)):
                t = math.radians(a)
                d = Vector((math.sin(t), 0, math.cos(t)))
                line = [(d * 1.27 + Vector((0, 0.64, 0))), d * 1.19 + Vector((0, 0.95, 0)), d * 0.9 + Vector((0, 1.24, 0)), Vector((0, 1.44, 0)), d * -0.9 + Vector((0, 1.2, 0)), d * -1.2 + Vector((0, 0.8, 0)),
                        d * -1.28 + Vector((0, 0.3, 0))]
                p.sweep([(*v, 0.09) for v in line], slot, 4)
            up = [p.ring(0.78, 1.3, 1.42, 1.0, 0, 16, 2.1), p.ring(1.12, 1.16, 1.6, 1.0, 0, 16, 2.0), p.ring(1.42, 0.85, 1.25, 1.0, 0, 16, 2.0)]
            front = [[v for k, v in enumerate(r[-4:] + r[:5])] for r in up]
            slit = lambda i, j: ((DARK, 0.6) if i == 0 and 1 <= j <= 6 and j % 2 else (SECOND, 1.05))  # noqa: E731
            p.grid(front, SECOND, False, slit)
            p.rim(front[-1], 0.05, TRIM, sides=3)
            both(lambda s: p.stud((s * 1.3, 0.74, 0.1), (s, 0, 0), 0.16, 0.12, TRIM, 6))
        return [p]
    # Closed: a face of steel with a slit to see through.
    n = 16
    keel = 1.62
    rows = [p.ring(-1.3, 1.3, 1.3, 1.32, 0, n, 2.2), p.ring(-0.95, 1.14, 1.34, 1.16, 0, n, 2.1), p.ring(-0.35, 1.18, keel, 1.18, 0, n, 1.9), p.ring(0.08, 1.2, 1.5, 1.2, 0, n, 2.0),
            p.ring(0.32, 1.21, 1.46, 1.21, 0, n, 2.0), p.ring(0.72, 1.18, 1.34, 1.2, 0, n, 2.2), p.ring(1.08, 0.9, 0.98, 0.98, 0, n, 2.3), p.ring(1.3, 0.45, 0.5, 0.52, 0, n, 2.2)]
    seen = (n - 3, n - 2, n - 1, 0, 1, 2)

    def look(i, j):
        if i == 3 and j in seen:
            return (GEM, 1.0) if g == 4 else (DARK, 0.5)
        if i == 2 and j in (n - 2, 1) or i == 1 and j in (n - 2, 1):
            return DARK, 0.7  # breaths
        return (SECOND if i in (1, 2) and (j < 4 or j >= n - 4) else MAIN), 1.0
    p.grid(rows, MAIN, True, look)
    p.fan(rows[-1], (0, 1.38, 0), MAIN, True)
    p.rim(rows[0], 0.07, TRIM, True)
    for r, k in ((rows[3], 1.03), (rows[4], 1.03)):
        p.rim([Vector((v.x * k, v.y, v.z * k)) for v in r[-5:] + r[:6]], 0.05, TRIM, sides=3)
    p.sweep([(0, 0.32, 1.5, 0.08), (0, 0.8, 1.34, 0.09), (0, 1.15, 0.95, 0.09), (0, 1.42, 0.0, 0.09), (0, 1.15, -0.95, 0.09), (0, 0.4, -1.26, 0.08), (0, -0.9, -1.2, 0.06)], TRIM, 4)
    p.sweep([(0, 0.06, 1.54, 0.07), (0, -0.35, 1.66, 0.08), (0, -0.95, 1.38, 0.06)], TRIM, 4)
    if g == 3:  # a plume in a holder
        p.hull([(-0.12, 1.36, 0.2), (0.12, 1.36, 0.2), (-0.12, 1.36, -0.35), (0.12, 1.36, -0.35), (-0.08, 1.66, 0.1), (0.08, 1.66, 0.1), (-0.08, 1.66, -0.3), (0.08, 1.66, -0.3)], TRIM)
        for k, (h, back) in enumerate(((2.45, -0.5), (2.35, -1.05), (2.0, -1.5), (1.4, -1.85))):
            p.blade([(0, 1.6, 0.12 - 0.12 * k), (0, (1.6 + h) / 2 + 0.25, back * 0.35), (0, h, back), (0, (1.5 + h) / 2 - 0.2, back * 0.75), (0, 1.5, -0.3 - 0.05 * k)], SOFT, 0.09, (1, 0, 0), 0.9 + 0.1 * (k % 2))
    else:  # great horns and a crest of blades
        def horn(s):
            p.sweep([(s * 1.1, 0.75, 0.1, 0.27), (s * 1.6, 0.95, 0.15, 0.24), (s * 1.98, 1.45, 0.2, 0.18), (s * 1.95, 2.05, 0.3, 0.1), (s * 1.7, 2.45, 0.45, 0.0)], SECOND, 6)
            p.sweep([(s * 1.14, 0.76, 0.1, 0.31), (s * 1.3, 0.82, 0.12, 0.3)], TRIM, 6)
            p.stud((s * 1.22, -0.45, 0.75), (s, -0.1, 0.5), 0.12, 0.35, TRIM, 4)
        both(horn)
        for y, z, h in ((1.2, 0.85, 0.35), (1.42, 0.3, 0.5), (1.42, -0.3, 0.5), (1.15, -0.9, 0.4)):
            p.hull([(-0.06, y - 0.05, z + 0.24), (0.06, y - 0.05, z + 0.24), (-0.06, y - 0.05, z - 0.24), (0.06, y - 0.05, z - 0.24), (0, y + h, z - 0.3)], SECOND)
        p.gem((0, 0.68, 1.46), (0, 0.2, 1), 0.14, tall=1.5)
    return [p]


# ------------------------------------------------------------------------------------------------ shoulders

def lame(p, slot, y1, y0, r1, r0, span=100, trim=None, n=8, rz=1.0, droop=0.25, thick=0.08, look=None, cx=0.0):
    """One curved strip of a shoulder, from its upper edge (y1, r1) down to its lower (y0, r0)."""
    rows = [p.cap(y1, r1, r1 * rz, span, n, cx, droop), p.cap((y0 + y1) / 2, (r0 + r1) / 2 + thick, ((r0 + r1) / 2 + thick) * rz, span, n, cx, droop), p.cap(y0, r0, r0 * rz, span, n, cx, droop)]
    p.grid(rows, slot, False, look, (-0.6, (y0 + y1) / 2 - 0.4, 0))
    if trim is not None:
        p.rim(rows[-1], thick * 0.7, trim, sides=3)
    return rows


def dome(p, slot, high=1.18, r=1.22, y0=-0.1, span=112, rz=1.05, n=8, look=None, trim=None, inward=-0.45):
    """The cap over the ball of the shoulder, closed at the top."""
    rows = [p.cap(high * 0.93, r * 0.52, r * 0.55 * rz, span, n, -0.12, 0.05), p.cap(high * 0.66, r * 0.86, r * 0.88 * rz, span, n, 0, 0.12), p.cap((high * 0.66 + y0) / 2 + 0.05, r, r * rz, span, n, 0, 0.18),
            p.cap(y0, r * 1.02, r * 1.02 * rz, span, n, 0, 0.25)]
    away = (-0.3, -0.3, 0)
    p.grid(rows, slot, False, look, away)
    p.fan(rows[0], (-0.15, high, 0), slot, False, away, (lambda j: look(4, j)) if look else None)
    ends = [rows[0][0], rows[0][-1], Vector((-0.15, high, 0))]  # over the top toward the neck
    p.face([ends[0], ends[1], (inward - 0.2, high * 0.8, 0)], slot, 0.95, away)
    if trim is not None:
        p.rim(rows[-1], 0.07, trim, sides=4)
    return rows


def shoulder_cloth(g):
    p = Part("shoulder")
    fold = lambda i, j: (MAIN, 0.9 + 0.16 * (j % 2))  # noqa: E731
    second = lambda i, j: (SECOND, 0.9 + 0.16 * (j % 2))  # noqa: E731
    if g >= 2:
        lame(p, SECOND, 0.2, -0.95 if g == 2 else -1.25, 1.12, 1.32, 104, TRIM, droop=0.1, look=second)
    dome(p, MAIN, 1.16, 1.24, -0.35 if g > 1 else -0.6, 114, trim=SECOND if g == 1 else TRIM, look=fold)
    if g >= 3:  # an upturned wing of stiff cloth over it
        out = 1.0 if g == 3 else 1.35
        for k, a in enumerate((-46, 0, 46)):
            t = math.radians(a)
            d = Vector((math.cos(t), 0, math.sin(t)))
            s = Vector((-d.z, 0, d.x)) * 0.5
            base = d * 0.95 + Vector((0, 0.62, 0))
            p.blade([base - s, base + s, d * (1.55 * out) + s * 0.75 + Vector((0, 0.72 * out, 0)), d * (1.85 * out) + Vector((0, 1.0 * out, 0)), d * (1.55 * out) - s * 0.75 + Vector((0, 0.72 * out, 0))],
                    SECOND if k != 1 else MAIN, 0.03, (-d.x * 0.4, 1, -d.z * 0.4), ridge=0.07)
            p.sweep([(*(base + s * 0.9), 0.04), (*(d * (1.57 * out) + s * 0.75 + Vector((0, 0.74 * out, 0))), 0.05), (*(d * (1.88 * out) + Vector((0, 1.02 * out, 0))), 0.05),
                     (*(d * (1.57 * out) - s * 0.75 + Vector((0, 0.74 * out, 0))), 0.05), (*(base - s * 0.9), 0.04)], TRIM, 3)
        p.gem((0.88, 0.95, 0), (0.7, 0.8, 0), 0.24 if g == 3 else 0.3)
    if g == 4:
        for a in (-70, -24, 24, 70):  # tassels
            t = math.radians(a)
            x, z = math.cos(t) * 1.36, math.sin(t) * 1.36
            p.sweep([(x, -1.25, z, 0.05), (x * 1.02, -1.5, z * 1.02, 0.1), (x * 1.02, -1.9, z * 1.02, 0.0)], TRIM, 4)
    return [p]


def shoulder_leather(g):
    p = Part("shoulder")
    panel = lambda i, j: (MAIN, 0.92 + 0.13 * (j % 2))  # noqa: E731
    if g >= 2:
        lame(p, SECOND, 0.05, -0.62, 1.16, 1.3, 98, STRAP)
    if g >= 3:
        lame(p, MAIN, -0.45, -1.1, 1.2, 1.34, 90, STRAP)
    if g >= 3:  # fur under the upper pad
        for k in range(9):
            t = math.radians(-104 + 26 * k)
            x, z = math.cos(t), math.sin(t)
            p.sweep([(x * 1.2, 0.2, z * 1.24, 0.22), (x * 1.42, -0.05, z * 1.46, 0.16), (x * 1.5, -0.38, z * 1.52, 0.0)], SOFT, 4, 0.9 + 0.15 * (k % 2))
    dome(p, MAIN, 1.2, 1.28, 0.05 if g > 1 else -0.45, 112, trim=STRAP if g == 1 else TRIM, look=panel)
    if g >= 2:
        for a in range(-90, 91, 36):
            t = math.radians(a)
            p.stud((math.cos(t) * 1.27, 0.3, math.sin(t) * 1.33), (math.cos(t), 0.3, math.sin(t)), 0.09, 0.12, TRIM)
    if g >= 3:  # claws, then thorns
        many = ((-40, 1.0), (0, 1.15), (40, 1.0)) if g == 3 else ((-62, 1.05), (-32, 1.3), (0, 1.5), (32, 1.3), (62, 1.05))
        for a, k in many:
            t = math.radians(a)
            x, z = math.cos(t), math.sin(t)
            p.sweep([(x * 0.95, 0.82, z, 0.17), (x * 1.32, 1.05 * k, z * 1.3, 0.14), (x * 1.55 * k ** 0.5, 1.45 * k, z * 1.45, 0.07), (x * 1.5 * k ** 0.5, 1.75 * k, z * 1.45, 0.0)], TRIM if g == 3 else SECOND, 5)
    if g == 4:
        p.gem((1.2, 0.42, 0), (1, 0.35, 0), 0.22)
    return [p]


def shoulder_chain(g):
    p = Part("shoulder")
    n = 12
    links = lambda i, j: mail(i, j)  # noqa: E731
    fall = -0.85 if g < 3 else -1.15
    rows = [p.cap(y, r, r * 1.05, 112, n, 0, 0.2) for y, r in ((0.72, 1.02), (0.4, 1.16), (0.05, 1.2), (-0.3, 1.22), (-0.6, 1.24), (fall, 1.27))]
    p.grid(rows, MAIN, False, links, (-0.4, -0.3, 0))
    p.rim(rows[-1], 0.06, STRAP if g < 3 else TRIM, sides=3)
    if g == 1:
        top = p.cap(1.02, 0.62, 0.66, 112, n, -0.1, 0.05)
        p.grid([top, rows[0]], MAIN, False, links, (-0.4, -0.3, 0))
        p.fan(top, (-0.15, 1.16, 0), MAIN, False, (-0.4, -0.3, 0))
        p.face([top[0], top[-1], (-0.65, 0.9, 0)], MAIN, 0.95, (-0.4, -0.3, 0))
        return [p]
    dome(p, SECOND, 1.24, 1.26, 0.3, 112, trim=TRIM, look=lambda i, j: (SECOND, 0.95 + 0.1 * (j % 2)))
    if g >= 3:
        lame(p, SECOND, 0.28, -0.25, 1.26, 1.4, 92, TRIM)
        p.gem((1.12, 0.72, 0), (0.85, 0.5, 0), 0.2) if g == 4 else p.stud((1.1, 0.74, 0), (0.85, 0.5, 0), 0.26, 0.24, TRIM, 6)
    if g == 4:  # a small wing that lies back
        for k in range(4):
            root = Vector((0.75 - 0.05 * k, 1.05 - 0.16 * k, -0.15 - 0.2 * k))
            tip = root + Vector((0.75 - 0.05 * k, 1.05 - 0.27 * k, -0.75 - 0.12 * k))
            half = Vector((0.12, -0.08, 0.16))
            p.blade([root + half, root + (tip - root) * 0.6 + half, tip, root + (tip - root) * 0.55 - half, root - half], TRIM if k % 2 == 0 else SECOND, 0.03, (0.5, 0.2, 0.9), ridge=0.06)
    return [p]


def shoulder_plate(g):
    p = Part("shoulder")
    if g >= 2:
        lame(p, SECOND if g == 2 else MAIN, 0.1, -0.52, 1.2, 1.36, 98, TRIM if g > 2 else SECOND)
        lame(p, MAIN, -0.38, -0.98, 1.2, 1.34, 92, TRIM if g > 2 else SECOND)
    big = {1: 1.24, 2: 1.3, 3: 1.4, 4: 1.46}[g]
    dome(p, MAIN, 1.22 if g < 3 else 1.32, big, -0.35 if g == 1 else 0.05, 114, trim=SECOND if g == 1 else TRIM, look=lambda i, j: (MAIN, 0.97 + 0.06 * (j % 2)))
    if g == 1:
        for a in (-60, 0, 60):
            t = math.radians(a)
            p.stud((math.cos(t) * 1.26, -0.12, math.sin(t) * 1.3), (math.cos(t), 0, math.sin(t)), 0.09, 0.09, SECOND)
    if g == 2:
        p.sweep([(1.34, 0.1, 0, 0.09), (1.18, 0.75, 0, 0.09), (0.6, 1.2, 0, 0.09), (-0.2, 1.28, 0, 0.08)], TRIM, 4)
    if g >= 3:  # a guard that stands up toward the neck, and a ridge over the cap
        high = 1.95 if g == 3 else 2.25
        rows = []
        for y, x in ((0.95, 0.2), (1.45, 0.02), (high, 0.02)):
            rows.append([Vector((x + 0.32 * math.cos(math.radians(a)) - 0.3, y - (0.5 if y == high else 0.12) * abs(a / 70) ** 2, 1.05 * math.sin(math.radians(a)) * (1.0 if y < high else 0.92))) for a in range(-70, 71, 28)])
        p.grid(rows, SECOND, False, None, (-1.2, 1.2, 0))
        p.rim(rows[-1], 0.07, TRIM, sides=4)
        for a in (-52, 0, 52):
            t = math.radians(a)
            x, z = math.cos(t), math.sin(t)
            p.sweep([(x * big * 1.03, 0.08, z * big * 1.06, 0.07), (x * big * 0.92, 0.82, z * big * 0.97, 0.08), (x * big * 0.5, 1.26, z * big * 0.54, 0.07)], TRIM, 4)
    if g == 4:
        for a, k in ((-42, 1.0), (0, 1.25), (42, 1.0)):
            t = math.radians(a)
            x, z = math.cos(t), math.sin(t)
            p.sweep([(x * 1.2, 0.72, z * 1.25, 0.24), (x * 1.72 * k ** 0.5, 1.0, z * 1.65, 0.17), (x * 2.0 * k ** 0.5, 1.45 * k, z * 1.85, 0.08), (x * 2.0 * k ** 0.5, 1.8 * k, z * 1.9, 0.0)], SECOND, 5)
        p.gem((1.42, 0.35, 0.0), (1, 0.2, 0), 0.26)
    return [p]


# ------------------------------------------------------------------------------------------------ gloves (cuffs)

def hands_cloth(g):
    c = Part("cuff")
    wrap = lambda i, j: (MAIN if g > 1 else SECOND, 0.9 + 0.14 * (j % 2))  # noqa: E731
    if g == 1:
        for k in range(4):
            c.lathe([(0.42 + 0.17 * k, 1.12), (0.5 + 0.17 * k, 1.22), (0.6 + 0.17 * k, 1.12)], MAIN, 9, look=lambda i, j: (MAIN, 0.95 + 0.1 * ((i + j) % 2)))
        return [c]
    wide = {2: 1.3, 3: 1.48, 4: 1.64}[g]
    point = (lambda a, i: -0.32 * max(0.0, math.cos(math.radians(a))) ** 2 if i == 0 else 0.0) if g > 2 else None
    rows = c.lathe([(0.12 if g < 4 else -0.02, wide), (0.5, (wide + 1.15) / 2), (0.95, 1.13)], MAIN, 12, look=wrap, wave=point)
    c.rim(rows[0], 0.12, TRIM, True)
    c.lathe([(0.84, 1.2), (0.88, 1.32), (1.0, 1.3), (1.04, 1.16)], TRIM if g > 2 else SECOND, 10)
    if g >= 3:
        at, way = c.at(0, 0.42, (wide + 1.15) / 2 + 0.06)
        c.gem(at, way, 0.3 if g == 3 else 0.38, tall=0.75)
    if g == 4:
        for a in (-60, 60, 180):
            at, _w = c.at(a, 0.05, wide)
            out = Vector((at.x, 0, at.z)).normalized()
            c.sweep([(*(at * 0.98), 0.12), (*(at + out * 0.35 + Vector((0, -0.12, 0))), 0.08), (*(at + out * 0.5 + Vector((0, -0.3, 0))), 0.0)], TRIM, 4)
    return [c]


def knuckles(g, slot, spike):
    h = Part("hand")
    h.hull([(-0.85, 0.85, -0.6), (-0.85, 0.85, 0.6), (0.05, 0.95, -0.72), (0.05, 0.95, 0.72), (-0.8, 1.25, -0.4), (-0.8, 1.25, 0.4), (0.0, 1.38, -0.5), (0.0, 1.38, 0.5)], slot)
    for z in (-0.55, -0.18, 0.18, 0.55):
        if spike:
            h.sweep([(0.12, 1.1, z, 0.17), (0.3, 1.5, z, 0.12), (0.5, 1.85 if g == 4 else 1.65, z, 0.0)], TRIM, 4)
        else:
            h.stud((0.08, 1.2, z), (0.25, 1, 0), 0.17, 0.2, TRIM)
    return h


def hands_leather(g):
    c = Part("cuff")
    panel = lambda i, j: (MAIN, 0.92 + 0.13 * (j % 2))  # noqa: E731
    rows = c.lathe([(0.05, 1.24), (0.5, 1.2), (0.98, 1.12)], MAIN, 10, look=panel)
    c.rim(rows[0], 0.09, STRAP, True)
    for y in ((0.3, 0.72) if g < 3 else (0.72,)):
        c.lathe([(y - 0.06, 1.18), (y - 0.05, 1.32), (y + 0.05, 1.32), (y + 0.06, 1.18)], STRAP, 10)
        at, way = c.at(180, y, 1.32)
        c.stud(at, way, 0.2, 0.14, TRIM)
    if g == 1:
        return [c]
    c.plate(0, 120, 0.08, 0.95, 1.34, 1.24, SECOND, n=3, trim=TRIM if g > 2 else None, tip=0.12)
    for y in (0.28, 0.55, 0.82):
        for a in (-38, 38):
            at, way = c.at(a, y, 1.38)
            c.stud(at, way, 0.12, 0.14, TRIM)
    out = [c]
    if g >= 3:
        for k in range(6):  # fur at the elbow end
            a = 60 * k
            at, way = c.at(a, 0.06, 1.2)
            c.sweep([(*at, 0.3), (*(at + way * 0.35 + Vector((0, -0.1, 0))), 0.22), (*(at + way * 0.45 + Vector((0, -0.32, 0))), 0.0)], SOFT, 4, 0.9 + 0.15 * (k % 2))
        out.append(knuckles(g, SECOND, g == 4))
    if g == 4:
        for y, k in ((0.2, 1.0), (0.48, 1.2), (0.76, 0.9)):
            at, way = c.at(0, y, 1.35)
            c.sweep([(*at, 0.24), (*(at + way * 0.5 * k + Vector((0, -0.05, 0))), 0.15), (*(at + way * 0.95 * k + Vector((0, -0.2, 0))), 0.0)], TRIM, 4)
    return out


def hands_chain(g):
    c = Part("cuff")
    rows = c.lathe([(y, r) for y, r in ((0.0, 1.24), (0.2, 1.22), (0.4, 1.2), (0.6, 1.17), (0.8, 1.14), (1.0, 1.12))], MAIN, 14, look=mail)
    c.rim(rows[0], 0.09, STRAP if g < 3 else TRIM, True, 3)
    if g == 1:
        return [c]
    c.plate(0, 130 if g < 4 else 170, -0.02 if g > 2 else 0.12, 0.92, 1.42, 1.28, SECOND, n=4, trim=TRIM, tip=0.0 if g == 2 else 0.18)
    c.lathe([(0.86, 1.16), (0.88, 1.3), (0.99, 1.3), (1.01, 1.16)], TRIM, 10)
    if g >= 3:
        for a in (-40, 0, 40):
            lo, w = c.at(a, 0.1, 1.46)
            hi, _w = c.at(a, 0.8, 1.36)
            c.sweep([(*lo, 0.08), (*hi, 0.06)], TRIM, 3)
    if g == 4:
        at, way = c.at(0, 0.4, 1.46)
        c.gem(at, way, 0.32, tall=0.8)
    return [c, knuckles(g, SECOND, False)] if g > 2 else [c]


def hands_plate(g):
    c = Part("cuff")
    wide = {1: 1.24, 2: 1.4, 3: 1.48, 4: 1.56}[g]
    point = (lambda a, i: -0.3 * max(0.0, math.cos(math.radians(a))) ** 2 if i == 0 else 0.0) if g > 2 else None
    rows = c.lathe([(0.02, wide), (0.45, (wide + 1.2) / 2 - 0.05), (0.8, 1.17), (0.98, 1.2)], MAIN, 12, look=lambda i, j: (MAIN, 0.96 + 0.08 * (j % 2)), wave=point)
    c.rim(rows[0], 0.11, SECOND if g == 1 else TRIM, True)
    c.lathe([(0.8, 1.2), (0.83, 1.34), (0.96, 1.34), (0.99, 1.2)], SECOND, 10)
    if g >= 2:
        for a in (0, 120, 240):
            lo, _w = c.at(a, 0.06 if g < 3 else -0.05, wide + 0.05)
            hi, _w = c.at(a, 0.8, 1.24)
            mid, _w = c.at(a, 0.45, (wide + 1.2) / 2)
            c.sweep([(*lo, 0.09), (*mid, 0.09), (*hi, 0.06)], TRIM if g > 2 else SECOND, 3)
    if g == 4:
        for a in (-48, 0, 48):
            at, way = c.at(a, 0.22, wide - 0.15)
            c.sweep([(*at, 0.26), (*(at + way * 0.55 + Vector((0, -0.08, 0))), 0.17), (*(at + way * 1.0 + Vector((0, -0.3, 0))), 0.0)], SECOND, 5)
        at, way = c.at(0, 0.62, 1.36)
        c.gem(at, way, 0.27, tall=0.8)
    return [c, knuckles(g, MAIN if g < 3 else SECOND, g == 4)]


# ------------------------------------------------------------------------------------------------ belts

def buckle(w, y=0.5, wide=0.2, tall=0.55, r=1.12, slot=TRIM, pin=True):
    """A frame buckle at the front. The tube's radius is about 16 cm and its height 10 cm."""
    z = r + 0.02
    pts = [(-wide, y - tall, z), (wide, y - tall, z), (wide, y + tall, z), (-wide, y + tall, z)]
    w.sweep([(*p, 0.035) for p in pts], slot, 4, loop=True)
    if pin:
        w.sweep([(-wide * 0.9, y, z + 0.02, 0.025), (wide * 0.95, y, z + 0.03, 0.02)], slot, 3)


def band(w, slot, y0, y1, r=1.06, thick=0.05, n=20, look=None):
    return w.lathe([(y0, r - 0.05), (y0 + 0.04, r + thick), (y1 - 0.04, r + thick), (y1, r - 0.05)], slot, n, look=look)


def pouch(w, a, slot, y=0.0, k=1.0):
    at, d = w.at(a, y, 1.12)
    s = Vector((-d.z, 0, d.x))
    pts = []
    for u, v, o in ((-1, 0.55, 0.0), (1, 0.55, 0.0), (-1.1, -0.65, 0.0), (1.1, -0.65, 0.0), (-0.9, 0.45, 0.85), (0.9, 0.45, 0.85), (-0.95, -0.5, 1.0), (0.95, -0.5, 1.0)):
        pts.append(at + s * (0.16 * k * u) + Vector((0, 0.75 * k * v, 0)) + d * (0.17 * k * o))
    w.hull(pts, slot)
    w.stud(at + d * (0.175 * k) + Vector((0, 0.12, 0)), d, 0.045, 0.04, TRIM)


def tail(w, a, wide, y0, y1, slot, r=1.12, flare=0.1, trim=None, split=0.0):
    """A strip of cloth, mail or leather that hangs from the belt."""
    def row(y, k, rr):
        return [Vector((math.cos(math.radians(a + wide * k * (s - 0.5))) * rr, y, math.sin(math.radians(a + wide * k * (s - 0.5))) * rr)) for s in (0, 0.5, 1)]
    rows = [row(y0, 1.0, r), row((y0 + y1) / 2, 1.05, r + flare * 0.7), row(y1, 1.1, r + flare)]
    rows[-1][1].y -= split
    w.grid(rows, slot, False, lambda i, j: (slot, 0.92 + 0.14 * j), "axis")
    back = [[v * 0.985 for v in q] for q in rows]
    w.grid(back, slot, False, lambda i, j: (slot, 0.75), (0, 0, 0))
    if trim is not None:
        w.rim(rows[-1], 0.022, trim, sides=3)


def waist_cloth(g):
    w = Part("waist")
    fold = lambda i, j: (MAIN, 0.88 + 0.1 * ((i + j) % 3))  # noqa: E731
    tall = 1.0 if g < 3 else 1.35
    w.lathe([(-0.1, 1.02), (0.05, 1.09), (0.35, 1.07), (0.6, 1.1), (0.9, 1.08), (tall, 1.02)], MAIN, 20, look=fold)
    if g == 1:  # a knot and its ends
        w.stud((0.3, 0.45, 1.02), (0.3, 0, 1), 0.13, 0.13, SECOND, 6)
        tail(w, 68, 9, 0.35, -1.7, MAIN)
        tail(w, 80, 8, 0.35, -1.2, SECOND)
        return [w]
    for y in (0.0, tall - 0.08):
        w.rim(w.lathe([(y, 1.1), (y + 0.001, 1.1)], TRIM, 20)[0], 0.025 if g == 2 else 0.03, TRIM, True, 3)
    tail(w, 90, 17, 0.1, -2.6, SECOND, trim=TRIM, split=0.35)
    if g == 2:
        w.stud((0, 0.5, 1.1), (0, 0, 1), 0.15, 0.08, TRIM, 6)
        return [w]
    both(lambda s: tail(w, 90 + 22 * s, 13, 0.1, -1.9, MAIN, trim=TRIM, split=0.3))
    w.hull([(-0.24, 0.6, 1.1), (0.24, 0.6, 1.1), (0, -0.25, 1.1), (0, 1.45, 1.1), (-0.14, 0.6, 1.2), (0.14, 0.6, 1.2), (0, 0.15, 1.2), (0, 1.05, 1.2)], TRIM)
    w.gem((0, 0.6, 1.19), (0, 0, 1), 0.085, tall=1.0, set_in=None)
    if g == 4:  # chains from the clasp to the hips
        def chain(s):
            pts = []
            for k in range(7):
                t = k / 6
                at, _d = w.at(90 - s * (12 + 62 * t), 0.1 - 1.6 * math.sin(math.pi * t) * 0.6, 1.16)
                pts.append((*at, 0.022))
            w.sweep(pts, TRIM, 3)
            at, d = w.at(90 - s * 74, 0.45, 1.12)
            w.gem(at, d, 0.075, tall=1.0)
        both(chain)
    return [w]


def waist_leather(g):
    w = Part("waist")
    band(w, MAIN, 0.05, 0.95)
    buckle(w, 0.5, 0.15 if g < 3 else 0.19, 0.5)
    if g >= 2:
        pouch(w, 38, SECOND, 0.1)
        pouch(w, 142, SECOND, 0.1, 0.9)
        for a in list(range(-60, 20, 20)) + list(range(180, 260, 20)):
            at, d = w.at(a, 0.5, 1.12)
            w.stud(at, d, 0.04, 0.04, TRIM)
    else:
        tail(w, 74, 7, 0.55, -1.0, MAIN, flare=0.05)
    if g >= 3:  # a second belt, slung low, and hide at the hips
        w.lathe([(-0.55, 1.08), (-0.52, 1.15), (0.0, 1.15), (0.03, 1.08)], STRAP, 20, wave=lambda a, i: -0.35 * math.cos(math.radians(a)))
        for s in (-1, 1):
            for k in range(3):
                a = 90 - s * (62 + 22 * k)
                w.plate(a, 24, -1.75 + 0.2 * k, 0.1, 1.3, 1.12, SECOND if k % 2 else MAIN, tip=0.35, n=2, thick=0.03, trim=TRIM if g == 4 else STRAP)
    if g == 4:
        w.gem((0, 0.5, 1.15), (0, 0, 1), 0.085, tall=1.0)
        both(lambda s: w.sweep([(s * 0.26, 0.5, 1.12, 0.06), (s * 0.42, 0.75, 1.14, 0.045), (s * 0.5, 1.35, 1.1, 0.0)], TRIM, 4))
    return [w]


def waist_chain(g):
    w = Part("waist")
    band(w, SECOND if g > 1 else STRAP, 0.1, 0.9)
    skirt = {1: -0.9, 2: -1.3, 3: -1.6, 4: -1.8}[g]
    rows = [(0.12, 1.07)] + [(0.12 + (skirt - 0.12) * k / 4, 1.07 + 0.045 * k) for k in range(1, 5)]
    w.lathe(rows, MAIN, 28, look=mail, wave=(lambda a, i: -0.22 * (int(round(a / 12.857)) % 2) if i == 4 else 0.0))
    buckle(w, 0.5, 0.15, 0.5) if g < 3 else None
    if g >= 2:
        for a in range(0, 360, 30):
            if a != 90:
                at, d = w.at(a, 0.5, 1.11)
                w.stud(at, d, 0.05, 0.05, TRIM)
    if g >= 3:
        both(lambda s: w.plate(90 - s * 52, 34, skirt - 0.15, 0.15, 1.36, 1.14, SECOND, tip=0.35, n=3, thick=0.035, trim=TRIM))
        w.hull([(-0.27, 0.5, 1.1), (0.27, 0.5, 1.1), (-0.15, -0.2, 1.1), (0.15, -0.2, 1.1), (-0.15, 1.2, 1.1), (0.15, 1.2, 1.1), (-0.14, 0.5, 1.2), (0.14, 0.5, 1.2), (0, 0.05, 1.2), (0, 0.95, 1.2)], TRIM)
        w.gem((0, 0.5, 1.19), (0, 0, 1), 0.085, set_in=None) if g == 4 else w.stud((0, 0.5, 1.19), (0, 0, 1), 0.09, 0.06, SECOND, 6)
    if g == 4:
        both(lambda s: w.plate(90 - s * 92, 34, skirt + 0.1, 0.15, 1.33, 1.13, SECOND, tip=0.3, n=3, thick=0.035, trim=TRIM))
    return [w]


def waist_plate(g):
    w = Part("waist")
    band(w, STRAP if g == 1 else MAIN, 0.05, 0.95, thick=0.06)
    if g == 1:
        buckle(w, 0.5, 0.16, 0.5, slot=SECOND)
        both(lambda s: w.plate(90 - s * 50, 36, -0.95, 0.12, 1.2, 1.1, MAIN, n=3, thick=0.035, trim=SECOND))
        return [w]
    # Hoops below the belt, each under the one above.
    for k in range(1 if g == 2 else 2):
        y = 0.1 - 0.5 * k
        rows = w.lathe([(y - 0.62, 1.17 + 0.06 * k), (y - 0.3, 1.16 + 0.05 * k), (y, 1.08 + 0.04 * k)], MAIN if k == 0 else SECOND, 20, look=lambda i, j: (MAIN, 0.97 + 0.06 * (j % 2)))
        w.rim(rows[0], 0.026, TRIM if g > 2 else SECOND, True, 3)
    low = -0.5 if g == 2 else -0.95
    long = {2: -1.7, 3: -2.2, 4: -2.4}[g]
    both(lambda s: w.plate(90 - s * 40, 38, long, low + 0.15, 1.36, 1.2, MAIN, tip=0.2 if g == 2 else 0.4, n=3, thick=0.04, trim=TRIM if g > 2 else SECOND))
    if g >= 3:
        both(lambda s: w.plate(90 - s * 84, 38, long + 0.3, low + 0.15, 1.34, 1.2, SECOND, tip=0.4, n=3, thick=0.04, trim=TRIM))
        for y in (0.08, 0.92):
            w.rim(w.lathe([(y, 1.13), (y + 0.001, 1.13)], TRIM, 20)[0], 0.026, TRIM, True, 3)
        w.hull([(-0.3, 0.75, 1.1), (0.3, 0.75, 1.1), (0, -0.55, 1.12), (-0.2, 1.3, 1.1), (0.2, 1.3, 1.1), (-0.16, 0.7, 1.24), (0.16, 0.7, 1.24), (0, 0.05, 1.24), (0, 1.05, 1.24)], TRIM)
        w.stud((0, 0.62, 1.22), (0, 0, 1), 0.1, 0.07, SECOND, 6) if g == 3 else w.gem((0, 0.62, 1.22), (0, 0, 1), 0.095, set_in=None)
    else:
        buckle(w, 0.5, 0.18, 0.55)
    if g == 4:
        both(lambda s: w.sweep([(s * 0.3, 0.9, 1.12, 0.07), (s * 0.5, 1.15, 1.12, 0.05), (s * 0.56, 1.75, 1.05, 0.0)], SECOND, 4))
    return [w]


# ------------------------------------------------------------------------------------------------ boots

def toe_cap(slot, trim=None, spike=0.0, long=1.12):
    f = Part("foot")
    rows = []
    for z, high, wide in ((0.1, 0.62, 1.06), (0.5, 0.42, 1.12), (0.86, 0.1, 0.98)):
        rows.append([Vector((math.cos(math.radians(a)) * wide, -0.95 + (high + 0.95 + 0.12) * math.sin(math.radians(a)) ** 0.8, z)) for a in range(0, 181, 30)])
    f.grid(rows, slot, False, None, (0, -0.7, 0.2))
    f.fan(rows[-1], (0, -0.72, long), slot, False, (0, -0.7, 0.2))
    if trim is not None:
        f.rim(rows[0], 0.1, trim, sides=3)
    if spike:
        f.sweep([(0, -0.55, long - 0.1, 0.2), (0, -0.35, long + spike * 0.5, 0.13), (0, 0.05, long + spike, 0.0)], TRIM, 4)
    return f


def feet_cloth(g):
    s = Part("shin")
    f = Part("foot")
    fold = lambda i, j: (MAIN, 0.9 + 0.13 * (j % 2))  # noqa: E731
    top = 1.0
    s.lathe([(-0.12, 1.14), (0.15, 1.08), (0.6, 1.08), (top, 1.16)], MAIN, 10, look=fold)
    if g == 1:
        s.lathe([(top - 0.12, 1.12), (top - 0.08, 1.26), (top + 0.06, 1.24), (top + 0.08, 1.08)], SECOND, 10)
        return [s]
    point = (lambda a, i: 0.2 * max(0.0, math.sin(math.radians(a))) ** 2 if i == 2 else 0.0) if g > 2 else None
    rows = s.lathe([(top - 0.3, 1.14), (top - 0.1, 1.34), (top + 0.06, 1.42 if g > 2 else 1.3)], SECOND, 12, look=lambda i, j: (SECOND, 0.92 + 0.12 * (j % 2)), wave=point)
    s.rim(rows[-1], 0.09, TRIM, True, 3)
    s.lathe([(0.02, 1.12), (0.05, 1.24), (0.14, 1.24), (0.17, 1.1)], TRIM if g > 2 else SECOND, 10)
    if g >= 3:  # a toe that curls up
        f.sweep([(0, -0.6, 0.75, 0.42), (0, -0.62, 1.1, 0.3), (0, -0.3, 1.38, 0.16), (0, 0.1, 1.36, 0.0)], MAIN, 5)
        at, way = s.at(90, 0.82, 1.3)
        s.gem(at, way, 0.24 if g == 3 else 0.3, tall=0.5)
    if g == 4:  # little wings at the ankle
        for k in range(3):
            root = Vector((1.15, 0.02 + 0.09 * k, -0.35 - 0.1 * k))
            tip = root + Vector((0.45, 0.2 + 0.12 * k, -1.1 + 0.18 * k))
            half = Vector((0.0, 0.045, 0.14))
            s.blade([root + half, root + (tip - root) * 0.6 + half, tip, root + (tip - root) * 0.5 - half, root - half], TRIM if k % 2 == 0 else SECOND, 0.03, (1, 0, 0.3), ridge=0.07)
    return [s, f] if g >= 3 else [s]


def feet_leather(g):
    s = Part("shin")
    panel = lambda i, j: (MAIN, 0.92 + 0.13 * (j % 2))  # noqa: E731
    s.lathe([(-0.12, 1.16), (0.12, 1.08), (0.55, 1.1), (1.0, 1.18)], MAIN, 10, look=panel)
    if g < 3:
        rows = s.lathe([(0.72, 1.18), (0.75, 1.36), (1.04, 1.4), (1.07, 1.16)], SECOND, 10)
        s.rim(rows[1], 0.06, STRAP, True, 3)
    for y in ((0.2,) if g == 1 else (0.15, 0.45)):
        s.lathe([(y - 0.05, 1.1), (y - 0.04, 1.24), (y + 0.04, 1.24), (y + 0.05, 1.1)], STRAP, 10)
        at, way = s.at(0, y, 1.24)
        s.stud(at, way, 0.17, 0.12, TRIM)
    if g < 3:
        return [s] if g == 1 else [s, toe_cap(SECOND, STRAP)]
    s.plate(90, 120, 0.1, 1.1, 1.24, 1.34, SECOND, n=4, trim=None)
    for k in range(8):
        a = 45 * k
        at, way = s.at(a, 0.98, 1.2)
        s.sweep([(*at, 0.26), (*(at + way * 0.32 + Vector((0, -0.04, 0))), 0.2), (*(at + way * 0.4 + Vector((0, -0.18, 0))), 0.0)], SOFT, 4, 0.9 + 0.15 * (k % 2))
    if g == 4:
        for y, k in ((0.3, 0.7), (0.55, 0.9), (0.8, 1.1)):
            at, way = s.at(90, y, 1.32)
            s.sweep([(*at, 0.2), (*(at + way * 0.4 * k + Vector((0, 0.03, 0))), 0.13), (*(at + way * 0.75 * k + Vector((0, 0.12, 0))), 0.0)], TRIM, 4)
    else:
        for y in (0.3, 0.55, 0.8):
            for a in (62, 118):
                at, way = s.at(a, y, 1.36)
                s.stud(at, way, 0.1, 0.1, TRIM)
    return [s, toe_cap(SECOND, TRIM, 0.35 if g == 4 else 0.0)]


def feet_chain(g):
    s = Part("shin")
    s.lathe([(-0.14, 1.18), (0.06, 1.12), (0.25, 1.1), (0.44, 1.11), (0.62, 1.13), (0.81, 1.16), (1.0, 1.18)], MAIN, 14, look=mail)
    s.lathe([(0.92, 1.18), (0.94, 1.32), (1.04, 1.32), (1.06, 1.16)], STRAP if g < 3 else TRIM, 12)
    if g == 1:
        return [s]
    s.plate(90, 130 if g < 4 else 180, 0.05, 1.0 if g == 2 else 1.12, 1.24, 1.38, SECOND, n=4, trim=TRIM)
    if g >= 3:
        s.sweep([(*s.at(90, 0.05, 1.3)[0], 0.07), (*s.at(90, 0.55, 1.42)[0], 0.09), (*s.at(90, 1.1, 1.44)[0], 0.07)], TRIM, 4)
        knee(s, SECOND, TRIM, 1.0)
    if g == 4:
        at, way = s.at(90, 0.75, 1.42)
        s.gem(at, way, 0.24, tall=0.5)
        for k in range(3):
            root = Vector((1.2, 0.06 + 0.1 * k, -0.3 - 0.1 * k))
            tip = root + Vector((0.45, 0.22 + 0.12 * k, -1.05 + 0.18 * k))
            half = Vector((0.0, 0.05, 0.14))
            s.blade([root + half, root + (tip - root) * 0.6 + half, tip, root + (tip - root) * 0.5 - half, root - half], TRIM if k % 2 == 0 else SECOND, 0.03, (1, 0, 0.3), ridge=0.07)
    return [s, toe_cap(SECOND, TRIM if g > 2 else STRAP)]


def knee(s, slot, trim, k=1.0, spike=False):
    """A cop that stands up from the top of the greave over the knee."""
    rows = []
    for y, r, wide in ((1.0, 1.36, 100), (1.16, 1.5 * k, 110), (1.32, 1.42 * k, 80)):
        rows.append([Vector((math.cos(math.radians(90 - wide / 2 + wide * j / 4)) * r, y + (0.07 * (1 - abs(j - 2) / 2) if y > 1.3 else 0), math.sin(math.radians(90 - wide / 2 + wide * j / 4)) * r)) for j in range(5)])
    s.grid(rows, slot, False, None, "axis")
    s.rim(rows[-1], 0.07, trim, sides=3)
    if spike:
        s.sweep([(0, 1.16, 1.4 * k, 0.22), (0, 1.22, 1.85 * k, 0.13), (0, 1.32, 2.25 * k, 0.0)], TRIM, 5)


def feet_plate(g):
    s = Part("shin")
    s.lathe([(-0.14, 1.24), (0.06, 1.14), (0.5, 1.2), (0.85, 1.2), (1.02, 1.24)], MAIN, 12, look=lambda i, j: (MAIN, 0.96 + 0.08 * (j % 2)))
    for y, r in ((0.02, 1.16), (0.98, 1.24)):
        s.lathe([(y - 0.04, r - 0.04), (y - 0.03, r + 0.1), (y + 0.05, r + 0.1), (y + 0.06, r - 0.04)], SECOND if g == 1 else TRIM, 12)
    if g >= 2:
        s.sweep([(*s.at(90, 0.08, 1.2)[0], 0.07), (*s.at(90, 0.5, 1.3)[0], 0.1), (*s.at(90, 0.95, 1.3)[0], 0.08)], SECOND if g == 2 else TRIM, 4)
        knee(s, SECOND, TRIM, 1.0 if g < 4 else 1.08, g == 4)
    if g >= 3:
        s.plate(0, 80, 0.2, 0.85, 1.3, 1.32, SECOND, n=2, trim=None, tip=0.06)
    if g == 4:
        at, way = s.at(90, 0.62, 1.34)
        s.gem(at, way, 0.24, tall=0.55)
        for y in (0.35, 0.7):
            at, way = s.at(-10, y, 1.36)
            s.sweep([(*at, 0.2), (*(at + way * 0.4 + Vector((0, 0.05, 0))), 0.13), (*(at + way * 0.7 + Vector((0, 0.18, 0))), 0.0)], SECOND, 4)
    f = toe_cap(MAIN if g < 3 else SECOND, SECOND if g == 1 else TRIM, 0.45 if g == 4 else 0.0)
    if g >= 2:  # plates over the instep
        for k in range(2):
            z, y = -0.28 + 0.24 * k, 0.86 - 0.18 * k
            f.hull([(-0.92, y - 0.5, z - 0.1), (0.92, y - 0.5, z - 0.1), (-0.92, y - 0.62, z + 0.3), (0.92, y - 0.62, z + 0.3), (-0.45, y + 0.12, z - 0.08), (0.45, y + 0.12, z - 0.08), (-0.45, y - 0.04, z + 0.32), (0.45, y - 0.04, z + 0.32)],
                   MAIN, 1.0 - 0.06 * k)
    return [s, f]


# ------------------------------------------------------------------------------------------------ the lot

PIECES = {
    "cloth": {"head": head_cloth, "shoulders": shoulder_cloth, "hands": hands_cloth, "waist": waist_cloth, "feet": feet_cloth},
    "leather": {"head": head_leather, "shoulders": shoulder_leather, "hands": hands_leather, "waist": waist_leather, "feet": feet_leather},
    "chain": {"head": head_chain, "shoulders": shoulder_chain, "hands": hands_chain, "waist": waist_chain, "feet": feet_chain},
    "plate": {"head": head_plate, "shoulders": shoulder_plate, "hands": hands_plate, "waist": waist_plate, "feet": feet_plate},
}
for _kind, _made in (*BODY.items(), *MASKS.items()):
    PIECES.setdefault(_kind, {}).update(_made)
# The palette slot a glove's or a shoe's own skin is painted in.
SKINS = {"cloth": MAIN, "leather": STRAP, "chain": MAIN, "plate": SECOND}


def packed(kind, values):
    return base64.b64encode(struct.pack(f"<{len(values)}{kind}", *values)).decode()


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    pieces = {}
    if args and OUT.exists():
        pieces = json.loads(OUT.read_text(encoding="utf-8"))["pieces"]
    for kind in args or PIECES:
        for slot, make in PIECES[kind].items():
            for g in GRADES:
                parts, count = [], 0
                for p in make(g):
                    points, corners, slots, shades = p.bake()
                    if p.socket == "shoulder":  # (a shoulder piece stands well clear of the shoulder)
                        points = [(q[0] * 1.14 + 0.02, q[1] * 1.14 + 0.04, q[2] * 1.12) for q in points]
                    count += len(slots)
                    parts.append({"socket": p.socket, "points": packed("f", [c for q in points for c in q]), "corners": packed("i", corners),
                                  "slots": packed("B", slots), "shades": packed("B", shades)})
                pieces[f"{kind}_{slot}_{g}"] = {"parts": parts, "skin": (CLOTH if slot in ("arms", "legs") else SKINS).get(kind, MAIN), "closed": kind == "veil" or (kind == "plate" and slot == "head" and g >= 3)}
                pair = 1 if slot in ("head", "face", "waist", "chest", "back", "wrist") else 2
                print(f"[armor] {kind}_{slot}_{g}: {count * pair} triangles")
    text = '{\n"_comment": "GENERATED by tools/blender/build_armor.py in Blender. Do not edit.",\n"pieces": {\n' + ",\n".join(
        f"{json.dumps(k)}: {json.dumps(pieces[k], separators=(',', ':'), sort_keys=True)}" for k in sorted(pieces)) + "\n}\n}\n"
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"[armor] {len(pieces)} pieces, {len(text) // 1024} KiB")


if __name__ == "__main__":
    main()
