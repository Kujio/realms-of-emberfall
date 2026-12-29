"""The Ashtusk of tools/blender/build_beasts.py (Phase 76), who are met only in the delves: a raider with an axe, a hexer with
a staff, and Warlord Morgha Last-Banner, shield, banner and all. One body under three outfits, on the giants' skeleton, so that
tools/beast_big.py moves them as it does the giants."""
import math

from big_folk import face, fringe, knuckles, limbs
from mathutils import Vector
from workshop import BONE_WHITE, Creature, biped, hexa, mix

IRON, IRON2, RUST = "#5a5a60", "#8c8d94", "#6d4630"
LEATHER, LEATHER2 = "#4a3222", "#33231a"
RED, RED2 = "#8e2a20", "#5e1c18"
TUSK = "#ddd0ae"


def body(name, seed, skin, broad=1.0, belly=0.0, eye="#e8a53a", bust=0.0):
    """Heavy in the shoulder, long in the arm, the head carried low and forward."""
    c = Creature(name, seed)
    b = broad
    biped(c, (0, 0.92, 0), (0, 1.05, 0), (0, 1.27, -0.01), (0, 1.53, 0.06), (0, 1.6, 0.105), (0, 1.87, 0.12), (0, 1.62, 0.13), (0, 1.55, 0.25),
          (0.27 * b, 1.47, -0.01), (0.395 * b, 1.145, -0.04), (0.435 * b, 0.82, 0.05), (0.435 * b, 0.67, 0.08), (0.12, 0.9, 0), (0.155, 0.5, 0.035), (0.165, 0.1, -0.03), (0.175, 0.03, 0.18))
    c.tube([(0, 0.82, 0, 0.17 * b, 0.13), (0, 0.94, 0.012, 0.185 * b, 0.15 + belly * 0.5), (0, 1.08, 0.02 + belly * 0.4, 0.18 * b, 0.145 + belly), (0, 1.27, 0.012, 0.235 * b, 0.165),
            (0, 1.42, -0.01, 0.265 * b, 0.155), (0, 1.52, 0.015, 0.165 * b, 0.11), (0, 1.6, 0.06, 0.088, 0.088)], ["Hips", "Spine", "Chest", "Neck"], sides=16)
    c.ball((0.11 * b, 1.365, 0.098 + bust), (0.125 * b, 0.085 + bust * 0.4, 0.07 + bust), ["Chest"], True, (0, 18, 0))
    c.ball((0, 1.475, -0.09), (0.19 * b, 0.1, 0.09), ["Chest"])
    h, a = limbs(c, (0.1 * b, 0.09 * b, 0.064 * b, 0.077 * b, 0.052 * b), (0.128, 0.118, 0.08, 0.09, 0.062), 0.066 * b, 0.165)
    c.ball((0, 1.735, 0.105), (0.098, 0.118, 0.115), ["Head"])
    c.tube([(0, 1.65, 0.1, 0.1, 0.055), (0, 1.612, 0.17, 0.097, 0.05), (0, 1.605, 0.228, 0.062, 0.034)], ["Jaw"], sides=12)
    face(c, (0, 1.735, 0.2), None, eye, 0.062, 0.05, 0.9)
    # Tusks up out of the jaw, and ears laid back.
    c.spike([(0.052, 1.632, 0.222), (0.066, 1.675, 0.243), (0.068, 1.732, 0.235)], 0.0175, TUSK, "Jaw", True, tip=BONE_WHITE)
    c.spike([(0.088, 1.735, 0.1), (0.15, 1.765, 0.055), (0.215, 1.79, -0.005)], 0.036, skin, "Head", True, flat=0.4)
    knuckles(c, h, 0.066 * b, skin, skin)
    return c, h, a


def hide(skin, dark, cloth, boot, extra=None):
    """Skin above the belt, breeches below it, boots to the shin."""
    s, d, k, b = hexa(skin), hexa(dark), hexa(cloth), hexa(boot)

    def paint(p, n):
        if extra:
            c0 = extra(p, n)
            if c0:
                return c0
        if abs(p.x) < 0.33 and p.y < 0.38:
            return mix(b, hexa("#1c1512"), 0.45 if n.y < -0.3 or p.y < 0.05 else 0.0)
        if abs(p.x) < 0.33 and p.y < 0.95 and not (abs(p.x) > 0.3 and p.y > 0.6):
            return mix(k, hexa("#1c1512"), 0.35 if n.y < -0.3 or n.z < -0.6 else 0.0)
        c0 = mix(s, d, 0.6 if n.y < -0.35 else (0.35 if n.z < -0.4 else 0.0))
        if p.z > 0.19 and 1.622 < p.y < 1.655 and abs(p.x) < 0.062:
            return hexa("#3d2320")
        if n.z > 0.4 and 1.05 < p.y < 1.4 and (abs(p.x) < 0.013 or abs(p.y - 1.285) < 0.013):
            c0 = mix(c0, d, 0.7)
        return mix(c0, hexa("#a9b07c"), 0.18 if n.y > 0.7 else 0.0)
    return paint


def grip(h, down=0.082):
    g = Vector((-h.x, h.y - down, h.z + 0.012))
    return g, lambda y, z, x=0.0: tuple(g + Vector((x, y, z)))


def cleaver(c, at, z0, long, high, colour=IRON2, edge="#c9ccd2", side=-1, bone="RightHand"):
    """An axe's blade: thick at the eye, thin at the edge, with a beard. It hangs to `side` of the haft."""
    row = [(0.02, z0 - long * 0.12), (0.4, z0 - long * 0.17), (0.72, z0 - long * 0.36), (0.88, z0 - long * 0.56), (0.98, z0 - long * 0.28), (1.02, z0), (0.98, z0 + long * 0.26), (0.86, z0 + long * 0.46), (0.45, z0 + long * 0.2), (0.02, z0 + long * 0.13)]
    out = [at(side * y * high, z) for y, z in row]
    mids = [at(side * high * 0.3, z0, 0.024), at(side * high * 0.3, z0, -0.024)]
    n = len(out)
    flip = side > 0
    faces = []
    for i in range(n):
        j = (i + 1) % n
        faces += [(i, j, n) if flip else (j, i, n), (j, i, n + 1) if flip else (i, j, n + 1)]
    y0 = at(0, 0)[1]
    c.piece(out + mids, faces, lambda p, _n: mix(hexa(colour), hexa(edge), (abs(p.y - y0) / high - 0.55) * 3), bone)


def raider():
    skin, dark = "#6f7f4a", "#48552f"
    c, h, a = body("orc_raider", 91, skin)
    # Topknot, bound in red.
    c.rod((0, 1.84, 0.07), (0, 1.9, 0.04), 0.028, RED, "Head", sides=7)
    for i in range(11):
        t = math.tau * i / 11
        c.blade((0.014 * math.sin(t), 1.89, 0.045 + 0.014 * math.cos(t)), (0.085 * math.sin(t), 1.83 - 0.11 * abs(math.cos(t * 0.5)), -0.1 + 0.05 * math.cos(t)), 0.034, "#1f1a16", "Head",
                lift=(math.sin(t), 1, math.cos(t)), bend=0.45, blunt=0.1, thick=0.01)
    c.rod((0.158, 1.76, 0.045), (0.158, 1.735, 0.045), 0.026, "#b98a3a", "Head", sides=8)
    # Skirt of red strips under a broad belt, a skull for a buckle.
    fringe(c, 0.97, 0.19, 0.155, 0.008, 0.34, 0.1, (RED, RED2, LEATHER), "Hips", 18, 0.05, 0.05, 0.013)
    c.rod((0, 0.945, 0.01), (0, 1.015, 0.012), 0.198, LEATHER2, "Hips", sides=16, end=0.195)
    c.bead((0, 0.985, 0.205), 0.045, BONE_WHITE, "Hips", squash=(0.95, 1.05, 0.7))
    for x in (-0.017, 0.017):
        c.bead((x, 0.99, 0.236), 0.0115, "#1c1512", "Hips", squash=(1, 1, 0.6))
    # Iron on the right shoulder in three laps, spiked; hide on the left; a strap across.
    for i in range(3):
        c.bead((-0.29 - 0.034 * i, 1.525 - 0.055 * i, -0.01), 0.135 - 0.006 * i, (IRON, RUST, IRON)[i], "RightArm", False, 2, (0.95, 0.52, 1.02))
    for x, z in ((-0.27, 0.05), (-0.34, -0.03), (-0.28, -0.1)):
        c.spike([(x, 1.56, z), (x - 0.02, 1.62, z), (x - 0.045, 1.69, z)], 0.022, IRON2, "RightArm")
    for i in range(12):
        t = math.tau * i / 12
        c.blade((0.27 + 0.03 * math.sin(t), 1.56, 0.03 * math.cos(t) - 0.01), (0.31 + 0.13 * math.sin(t), 1.41, 0.135 * math.cos(t) - 0.01), 0.09, ("#5b4a38", "#77634a")[i % 2], "LeftArm",
                lift=(math.sin(t), 1, math.cos(t)), bend=0.25, thick=0.02)
    strap = [(0.2, 1.52, 0.09), (0.12, 1.42, 0.192), (0.0, 1.28, 0.2), (-0.11, 1.13, 0.185), (-0.17, 1.0, 0.13)]
    c.sheet([[(x + 0.028, y + 0.026, z + 0.012) for x, y, z in strap], [(x - 0.028, y - 0.026, z + 0.012) for x, y, z in strap]], LEATHER, None, thick=0.018)
    for i in range(3):
        c.rod((0.4 + 0.009 * i, 1.03 - 0.055 * i, -0.012 + 0.017 * i), (0.405 + 0.009 * i, 0.99 - 0.055 * i, 0.0 + 0.017 * i), 0.086 - 0.007 * i, (LEATHER, IRON)[i % 2], "LeftForeArm", True, 9)
    c.rod((0.158, 0.4, 0.02), (0.162, 0.34, 0.012), 0.103, LEATHER2, "LeftLeg", True, 10, 0.1)
    c.bead((0.155, 0.51, 0.095), 0.062, IRON, "LeftLeg", True, 1, (1, 1.15, 0.6))
    for i in range(3):  # and three strokes on the chest
        c.blade((-0.06 - 0.045 * i, 1.445, 0.165 - 0.012 * i), (-0.085 - 0.045 * i, 1.32, 0.176 - 0.014 * i), 0.024, RED, "Chest", lift=(-0.2, 0, 1), thick=0.012, blunt=0.6)
    # The axe.
    c.holding = True
    _g, at = grip(h)
    c.rod(at(0, -0.3), at(0, 0.66), 0.021, "#5d4128", "RightHand", sides=7)
    for z in (-0.28, 0.12, 0.6):
        c.rod(at(0, z), at(0, z + 0.045), 0.029, IRON, "RightHand", sides=7)
    cleaver(c, at, 0.53, 0.42, 0.25)
    c.spike([at(0.015, 0.53), at(0.08, 0.545), at(0.17, 0.56)], 0.032, IRON2, "RightHand")
    c.holding = False

    def war(p, n):
        # A hand's breadth of red across the eyes.
        if p.y > 1.7 and p.z > 0.1 and 1.728 < p.y < 1.775:
            return hexa(RED)
        return None
    return c, hide(skin, dark, "#3d3128", LEATHER, war), dict(triangles=3000, voxel=0.018, relax=3)


def hexer():
    skin, dark = "#66735a", "#3f4a3a"
    c, h, a = body("orc_hexer", 92, skin, 0.88, 0.0, "#ffb02e")
    # A beast's skull for a hood, antlers and all, with a mane of feathers down the back.
    c.bead((0, 1.835, 0.095), 0.128, "#cfc3a0", "Head", detail=2, squash=(0.98, 0.62, 1.12))
    c.spike([(0, 1.845, 0.17), (0, 1.83, 0.27), (0, 1.79, 0.355)], 0.058, "#d8ccaa", "Head", sides=6, flat=1.15)
    for x in (0.05,):
        c.bead((x, 1.835, 0.207), 0.024, "#1a1311", "Head", True, 1, (1, 0.8, 0.7))
        for i in range(4):
            c.spike([(x + 0.01 - 0.006 * i, 1.805, 0.2 + 0.035 * i), (x + 0.012 - 0.006 * i, 1.785, 0.205 + 0.035 * i), (x + 0.012 - 0.006 * i, 1.762, 0.205 + 0.034 * i)], 0.009, BONE_WHITE, "Head", True, 4)
    horn = "#a4906a"
    c.spike([(0.075, 1.89, 0.08), (0.16, 1.98, 0.06), (0.2, 2.1, 0.02), (0.185, 2.22, 0.03)], 0.026, horn, "Head", True, tip="#e6d9b4")
    c.spike([(0.16, 1.985, 0.06), (0.235, 2.03, 0.085), (0.275, 2.1, 0.1)], 0.018, horn, "Head", True, tip="#e6d9b4")
    c.spike([(0.196, 2.09, 0.022), (0.26, 2.14, -0.01), (0.285, 2.21, -0.02)], 0.015, horn, "Head", True, tip="#e6d9b4")
    for i in range(22):
        t = c.rng.uniform(-1.5, 1.5)
        y0 = c.rng.uniform(1.62, 1.86)
        s, k = math.sin(t), -math.cos(t)
        c.blade((0.095 * s, y0, 0.06 + 0.11 * k), (0.2 * s, y0 - 0.25, -0.02 + 0.17 * k), 0.055, ("#2b2621", "#4a2a22", "#3b352c")[i % 3], "Head", lift=(s, 0.4, k), bend=0.12, tip_colour=RED, thick=0.01)
    # A mantle of hides, and a robe of rags to the shin.
    fringe(c, 1.55, 0.13, 0.12, 0.0, 0.24, 0.12, ("#4d4032", "#6a5742", "#3b3027"), "Chest", 18, 0.2, 0.05, 0.022)
    fringe(c, 0.97, 0.168, 0.14, 0.01, 0.62, 0.095, ("#4f3a2c", RED2, "#3c2d24"), "Hips", 20, 0.12, 0.07, 0.012)
    fringe(c, 0.985, 0.178, 0.15, 0.01, 0.36, 0.085, (RED, "#5a4333"), "Hips", 14, 0.09, 0.08, 0.012)
    c.rod((0, 0.95, 0.01), (0, 1.0, 0.012), 0.182, LEATHER2, "Hips", sides=16)
    # Little skulls and teeth, on strings.
    for x, y0, r in ((-0.12, 0.9, 0.032), (0.0, 0.87, 0.038), (0.12, 0.9, 0.032)):
        c.bead((x, y0, 0.215), r, BONE_WHITE, "Hips", squash=(0.95, 1.1, 0.8))
        for s in (-1, 1):
            c.bead((x + s * r * 0.36, y0 + 0.004, 0.215 + r * 0.72), r * 0.26, "#1c1512", "Hips", squash=(1, 1, 0.5))
    for i in range(9):
        t = (i - 4) / 4
        p0 = (0.13 * t, 1.42 - 0.12 * (1 - t * t), 0.19 - 0.05 * t * t)
        c.spike([p0, (p0[0], p0[1] - 0.03, p0[2] + 0.012), (p0[0], p0[1] - 0.075, p0[2] + 0.004)], 0.015, TUSK, "Chest", sides=4)
    for i in range(4):
        c.rod((0.35 + 0.008 * i, 1.03 - 0.05 * i, -0.012 + 0.015 * i), (0.353 + 0.008 * i, 1.008 - 0.05 * i, -0.005 + 0.015 * i), 0.074 - 0.006 * i, ("#6a5742", BONE_WHITE)[i % 2], "LeftForeArm", True, 9)
    # The staff: crooked wood, a skull at the top with a coal in it, and feathers.
    c.holding = True
    _g, at = grip(h, 0.072)
    wood = "#4d3a2a"
    for (y0, z0), (y1, z1) in zip(((0.0, -0.86), (0.02, -0.3), (0.0, 0.1), (-0.02, 0.45)), ((0.02, -0.3), (0.0, 0.1), (-0.02, 0.45), (0.015, 0.78))):
        c.rod(at(y0, z0), at(y1, z1), 0.022, wood, "RightHand", sides=7)
    for s in (-1, 1):
        c.spike([at(0.015, 0.74), at(0.015 + s * 0.09, 0.85), at(0.015 + s * 0.07, 1.0)], 0.022, wood, "RightHand", tip="#7a5f45")
    c.bead(at(0.015, 0.86), 0.062, BONE_WHITE, "RightHand", detail=2, squash=(0.95, 0.95, 1.15))
    c.bead(at(-0.035, 0.89), 0.03, "#ff8a2a", "RightHand", detail=1)
    c.spike([at(0.015, 0.92), at(0.01, 1.0), at(0.015, 1.09)], 0.034, "#ff7a22", "RightHand", sides=6, tip="#ffe08a")
    for s in (-1, 1):
        for i in range(2):
            c.blade(at(-0.02, 0.7 - 0.05 * i, s * 0.018), at(-0.24 - 0.04 * i, 0.64 - 0.08 * i, s * 0.06), 0.04, RED2, "RightHand", lift=(s, 0, 0.2), tip_colour="#cbbf9d", thick=0.008)
    c.holding = False

    def ash(p, n):
        # A white hand over the mouth, and white rings round the arms.
        if p.z > 0.17 and 1.56 < p.y < 1.68 and abs(p.x) < 0.085 and not (1.622 < p.y < 1.655 and abs(p.x) < 0.062) and abs((p.x + 0.01) % 0.04 - 0.02) < 0.012:
            return hexa("#d5cdb8")
        if abs(p.x) > 0.27 and 1.2 < p.y < 1.4 and (p.y % 0.07) < 0.022:
            return hexa("#d5cdb8")
        return None
    return c, hide(skin, dark, "#33291f", LEATHER2, ash), dict(triangles=2600, voxel=0.018, relax=3)


def warlord():
    skin, dark = "#7a7f4d", "#4f5430"
    c, h, a = body("orc_warlord", 93, skin, 1.12, 0.02, "#ffd23f", 0.022)
    # An iron cap with a crest of red bristle, horned at the temples; two grey braids.
    c.bead((0, 1.815, 0.09), 0.127, IRON, "Head", detail=2, squash=(1.0, 0.72, 1.12))
    c.rod((0, 1.775, 0.09), (0, 1.8, 0.09), 0.137, IRON2, "Head", sides=14, end=0.135)
    c.spike([(0, 1.8, 0.225), (0, 1.755, 0.247), (0, 1.7, 0.24)], 0.026, IRON2, "Head", sides=4)
    c.spike([(0.115, 1.83, 0.09), (0.21, 1.86, 0.1), (0.27, 1.95, 0.12), (0.265, 2.06, 0.17)], 0.04, "#8d7a58", "Head", True, 7, tip="#eadfbe")
    for i in range(13):
        t = -0.5 + 0.2 * i
        y0, z0 = 1.815 + 0.09 * math.cos(t - 0.1), 0.09 + 0.14 * math.sin(-t + 0.75)
        c.blade((0, y0, z0), (0, y0 + 0.16 * math.cos(t * 0.8), z0 - 0.05 - 0.12 * math.sin(max(0.0, t) * 0.7)), 0.05, RED, "Head", lift=(1, 0, 0), tip_colour="#c2402f", thick=0.018, blunt=0.3)
    for i in range(6):
        c.bead((0.13 + 0.006 * i, 1.69 - 0.044 * i, 0.12 + 0.02 * min(i, 3)), 0.036 - 0.002 * i, "#8b8880", "Head", True, 1, (0.9, 1.05, 0.9))
    c.rod((0.164, 1.44, 0.18), (0.166, 1.405, 0.18), 0.026, "#b98a3a", "Head", True, 7)
    # Breastplate of riveted laps, a gorget, great shoulders, tassets over a red skirt.
    for i, (w, d) in enumerate(((0.24, 0.195), (0.268, 0.21), (0.292, 0.222), (0.3, 0.205))):
        y0, bone = 1.1 + 0.092 * i, "Chest" if i > 1 else "Spine"
        ring = [[(w * k * math.sin(t), y0 + dy, 0.012 + d * k * math.cos(t)) for t in [math.tau * j / 20 for j in range(21)]] for dy, k in ((0.0, 1.06), (0.108, 1.0))]
        c.sheet(ring, (IRON, "#4b4a50")[i % 2], bone, thick=0.012)
        for j in (-2, -1, 1, 2):
            t = j * 0.42
            c.bead((w * 1.065 * math.sin(t), y0 + 0.02, 0.012 + d * 1.065 * math.cos(t)), 0.0135, "#b98a3a", bone)
    c.rod((0, 1.47, 0.02), (0, 1.555, 0.045), 0.2, IRON2, "Chest", sides=14, end=0.125)
    for i in range(4):
        c.bead((0.31 + 0.036 * i, 1.55 - 0.058 * i, -0.01), 0.165 - 0.01 * i, (IRON2, IRON, RUST, IRON)[i], "LeftArm", True, 2, (0.95, 0.5, 1.02))
    for z in (-0.09, 0.0, 0.09):
        c.spike([(0.3, 1.6, z), (0.34, 1.68, z), (0.36, 1.78, z)], 0.026, "#8d7a58", "LeftArm", True, tip="#eadfbe")
    fringe(c, 1.0, 0.21, 0.175, 0.012, 0.5, 0.11, (RED, RED2), "Hips", 18, 0.08, 0.05, 0.013)
    fringe(c, 1.0, 0.228, 0.19, 0.012, 0.25, 0.13, (IRON, "#4b4a50"), "Hips", 12, 0.06, 0.01, 0.016)
    c.rod((0, 0.975, 0.012), (0, 1.045, 0.014), 0.236, LEATHER2, "Hips", sides=16, end=0.232)
    c.bead((0, 1.01, 0.245), 0.06, "#b98a3a", "Hips", detail=2, squash=(1, 1, 0.45))
    c.rod((0.445, 1.07, -0.02), (0.475, 0.9, 0.028), 0.098, IRON, "LeftForeArm", True, 10, 0.078)
    c.rod((0.155, 0.47, 0.03), (0.163, 0.16, -0.015), 0.108, IRON, "LeftLeg", True, 10, 0.08)
    c.spike([(0.155, 0.47, 0.12), (0.155, 0.55, 0.14), (0.155, 0.62, 0.125)], 0.04, IRON2, "LeftLeg", True, 5)
    # The last banner, on a pole behind her shoulder.
    c.rod((-0.1, 1.05, -0.215), (-0.16, 2.62, -0.3), 0.02, "#5d4128", "Chest", sides=7)
    c.spike([(-0.16, 2.6, -0.3), (-0.163, 2.69, -0.304), (-0.166, 2.8, -0.31)], 0.034, IRON2, "Chest", sides=4)
    c.rod((-0.47, 2.52, -0.3), (0.17, 2.52, -0.292), 0.014, "#5d4128", "Chest", sides=6)
    rows = []
    for i in range(6):
        y0 = 2.51 - 0.15 * i
        wave = lambda x, i=i: -0.31 - 0.03 * i + 0.022 * math.sin(x * 9 + i * 1.3)  # noqa: E731
        rows.append([(x, y0 - (0.07 * ((j * 7) % 3) if i == 5 else 0.0), wave(x)) for j, x in enumerate([-0.45 + 0.6 * j / 7 for j in range(8)])])

    def cloth(p, _n):
        return mix(hexa("#9a2c20"), hexa(RED2), (2.5 - p.y) * 0.9)

    # A tusk on red, broken off short, on either side of the cloth.
    def on(x, y0, off):
        i = (2.51 - y0) / 0.15
        return (x, y0, -0.31 - 0.03 * i + 0.022 * math.sin(x * 9 + i * 1.3) + off)
    arc = [math.radians(200 + 170 * k / 9) for k in range(10)]
    for off in (0.012, -0.024):
        rows2 = [[on(-0.15 + (0.105 + side * 0.045 * (1 - 0.85 * k / 9)) * math.cos(t), 2.24 + (0.105 + side * 0.045 * (1 - 0.85 * k / 9)) * math.sin(t) * 1.25, off) for k, t in enumerate(arc)] for side in (-1, 1)]
        c.sheet(rows2, "#ddd0ae", "Chest", thick=0.006)
    c.sheet(rows, cloth, "Chest", thick=0.01)
    # A round shield on the left arm, beaten iron over planks.
    s0 = Vector((0.445 * 1.12 + 0.062, 0.98, 0.02))
    n = 16
    disc = [tuple(s0 + Vector((x, r * math.cos(math.tau * i / n), r * math.sin(math.tau * i / n)))) for r, x in ((0.31, 0.0), (0.27, 0.035), (0.1, 0.07)) for i in range(n)]
    faces = [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(2) for i in range(n)]
    c.piece(disc + [tuple(s0 + Vector((0.1, 0, 0))), tuple(s0 + Vector((-0.02, 0, 0)))], faces + [(2 * n + i, 2 * n + (i + 1) % n, 3 * n) for i in range(n)] + [((i + 1) % n, i, 3 * n + 1) for i in range(n)],
            lambda p, _n: hexa(IRON2) if math.hypot(p.y - s0.y, p.z - s0.z) > 0.255 or math.hypot(p.y - s0.y, p.z - s0.z) < 0.1 else mix(hexa(RED), hexa("#3b2419"), 0.5 if int((p.z - s0.z + 1) / 0.085) % 2 else 0.0), "LeftForeArm")
    c.spike([tuple(s0 + Vector((0.09, 0, 0))), tuple(s0 + Vector((0.14, 0, 0))), tuple(s0 + Vector((0.21, 0, 0)))], 0.04, IRON2, "LeftForeArm")
    # And an axe to go with it, two-bitted.
    c.holding = True
    _g, at = grip(h, 0.09)
    c.rod(at(0, -0.34), at(0, 0.86), 0.026, "#3f2c1e", "RightHand", sides=8)
    for z in (-0.32, 0.14, 0.52, 0.8):
        c.rod(at(0, z), at(0, z + 0.05), 0.036, "#b98a3a" if z in (0.52, 0.8) else IRON, "RightHand", sides=8)
    cleaver(c, at, 0.69, 0.5, 0.3)
    cleaver(c, at, 0.69, 0.44, 0.24, side=1)
    c.spike([at(0, 0.85), at(0, 0.93), at(0, 1.04)], 0.03, IRON2, "RightHand", sides=4)
    c.holding = False

    def scar(p, n):
        if p.y > 1.66 and p.z > 0.12 and abs(p.x - 0.052 - (p.y - 1.73) * 0.25) < 0.0085:
            return hexa("#b98f7a")
        return None
    return c, hide(skin, dark, "#33261f", "#33302f", scar), dict(triangles=3100, voxel=0.019, relax=3)


CREATURES = {"orc_raider": raider, "orc_hexer": hexer, "orc_warlord": warlord}
