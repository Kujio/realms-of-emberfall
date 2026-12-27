"""The big folk of tools/blender/build_beasts.py (Phase 70): two giants, an ogre and two golems. The giants and the ogre
are one skin over a skeleton like the ghoul's, with what they wear and wield laid on; the golems are loose stones, each
tied to one bone, so that they can come apart (tools/beast_big.py)."""
import math

from mathutils import Vector
from workshop import BONE_WHITE, CLAW, Creature, biped, hexa, mix, near


def limbs(c, arm, leg, hand, foot):
    """Arms and legs along the bones: radii at shoulder, upper arm, elbow, forearm, wrist; at hip, thigh, knee, calf,
    ankle. Then fists that can hold a shaft, and broad feet."""
    s, e, h = (c.bones["Left" + b][1] for b in ("Arm", "ForeArm", "Hand"))
    names = ["Chest", "LeftArm", "LeftForeArm", "LeftHand"]
    inner = Vector((s.x * 0.5, s.y - 0.01, s.z))
    row = [(inner, arm[0]), (s, arm[0] * 1.12), ((s + e) / 2, arm[1]), (e, arm[2]), (e.lerp(h, 0.35), arm[3]), (h, arm[4])]
    c.tube([(*p, r, r) for p, r in row], names, True, 12)
    c.ball((h.x + 0.004, h.y - hand * 0.75, h.z + 0.012), (hand * 0.85, hand * 1.05, hand), ["LeftHand"], True)
    p, k, a = (c.bones["Left" + b][1] for b in ("UpLeg", "Leg", "Foot"))
    row = [(p, leg[0]), (p.lerp(k, 0.45) + Vector((0.01, 0, 0.012)), leg[1]), (k, leg[2]), (k.lerp(a, 0.35) - Vector((0, 0, 0.02)), leg[3]), (a, leg[4])]
    c.tube([(*q, r, r * 1.06) for q, r in row], ["Hips", "LeftUpLeg", "LeftLeg", "LeftFoot"], True, 12)
    c.tube([(a.x, a.y * 0.72, a.z - foot * 0.35, foot * 0.4, a.y * 0.62), (a.x + 0.004, a.y * 0.62, a.z + foot * 0.4, foot * 0.5, a.y * 0.55),
            (a.x + 0.012, a.y * 0.38, a.z + foot * 1.1, foot * 0.56, a.y * 0.34)], ["LeftFoot"], True, 12)
    return h, a


def knuckles(c, h, hand, colour, thumb):
    """Four fingers round whatever it holds, and the thumb over them."""
    for i in range(4):
        x = h.x + (i - 1.5) * hand * 0.46
        c.spike([(x, h.y - hand * 1.15, h.z + hand * 0.75), (x, h.y - hand * 1.75, h.z + hand * 0.55), (x, h.y - hand * 1.85, h.z - hand * 0.1),
                 (x, h.y - hand * 1.45, h.z - hand * 0.4)], hand * 0.33, colour, "LeftHand", True)
    c.spike([(h.x - hand * 0.7, h.y - hand * 0.55, h.z + hand * 0.4), (h.x - hand * 0.75, h.y - hand * 1.15, h.z + hand * 0.95),
             (h.x - hand * 0.1, h.y - hand * 1.35, h.z + hand * 1.15)], hand * 0.34, thumb, "LeftHand", True)


def toes(c, a, foot, colour, n=4):
    for i in range(n):
        x = a.x + 0.012 + (i - (n - 1) / 2) * foot * 0.29
        z = a.z + foot * 1.12 - 0.012 * abs(i - 1)
        c.bead((x, a.y * 0.3, z), foot * 0.17, colour, "LeftFoot", True, 1, (1, 0.9, 1.25))


def kilt_bone(s, k):
    """Which bone a strip of a kilt hangs from: before and beside a leg, that leg (it is lifted by the knee); behind, the hips."""
    return "Hips" if k < -0.35 or abs(s) < 0.12 else ("LeftUpLeg" if s > 0 else "RightUpLeg")


def fringe(c, y, rx, rz, z0, long, wide, colours, bone, n=20, flare=0.05, ragged=0.05, thick=0.012):
    """A kilt, a mantle or a ruff: strips hanging from a ring."""
    for i in range(n):
        a = math.tau * (i + 0.5) / n
        s, k = math.sin(a), math.cos(a)
        drop = long + c.rng.uniform(-ragged, ragged)
        c.blade((rx * s, y + c.rng.uniform(-0.01, 0.01), z0 + rz * k), ((rx + flare) * s, y - drop, z0 + (rz + flare) * k), wide, colours[i % len(colours)],
                kilt_bone(s, k) if bone == "Hips" else bone, lift=(s, 0.2, k), tip_colour=colours[(i + 1) % len(colours)], thick=thick)


def face(c, h, skin, eye, brow=0.05, nose=0.05, wide=1.0):
    """Brow, nose and eyes, set against the front of the head at `h`."""
    x, y, z = h
    c.ball((x + 0.045 * wide, y + 0.045, z - 0.012), (0.05 * wide, 0.02 + brow * 0.12, brow * 0.75), ["Head"], True, (18, 0, -9))
    c.tube([(0, y + 0.03, z - 0.01, 0.018, 0.02), (0, y - 0.01, z + nose * 0.55, 0.026, 0.026), (0, y - 0.035, z + nose * 0.6, 0.036, 0.022)], ["Head"], sides=8)
    c.eye((x + 0.046 * wide, y + 0.012, z + 0.002), 0.0165, eye, out=(0.25, 0, 1))


# ------------------------------------------------------------------------------------------------ giants


def frost_giant():
    """Broad as a barn door, furred at shoulder and hip, ice in the beard, with an axe of it."""
    c = Creature("frost_giant", 71)
    biped(c, (0, 0.92, 0), (0, 1.06, 0), (0, 1.27, 0), (0, 1.58, 0.05), (0, 1.67, 0.09), (0, 1.98, 0.1), (0, 1.7, 0.13), (0, 1.62, 0.25),
          (0.335, 1.5, 0.0), (0.47, 1.17, -0.03), (0.5, 0.84, 0.05), (0.5, 0.68, 0.08), (0.145, 0.9, 0), (0.18, 0.5, 0.03), (0.19, 0.11, -0.03), (0.2, 0.03, 0.2))
    trunk = ["Hips", "Spine", "Chest", "Neck"]
    c.tube([(0, 0.82, 0, 0.2, 0.15), (0, 0.95, 0.01, 0.23, 0.18), (0, 1.1, 0.025, 0.235, 0.185), (0, 1.3, 0.02, 0.29, 0.2), (0, 1.46, 0.0, 0.32, 0.185), (0, 1.57, 0.02, 0.2, 0.13), (0, 1.66, 0.06, 0.1, 0.1)],
           trunk, sides=16)
    c.ball((0.13, 1.4, 0.125), (0.15, 0.1, 0.085), ["Chest"], True, (0, 18, 0))
    h, a = limbs(c, (0.115, 0.105, 0.078, 0.09, 0.062), (0.15, 0.14, 0.095, 0.105, 0.075), 0.078, 0.19)
    c.ball((0, 1.8, 0.1), (0.112, 0.135, 0.125), ["Head"])
    c.tube([(0, 1.72, 0.1, 0.1, 0.055), (0, 1.685, 0.17, 0.082, 0.05), (0, 1.675, 0.225, 0.045, 0.03)], ["Jaw"], sides=12)
    face(c, (0, 1.8, 0.205), None, "#dff6ff", 0.06, 0.06)
    skin, deep, rime = hexa("#a6bccd"), hexa("#7089a0"), hexa("#e4f1f8")
    knuckles(c, h, 0.078, "#9cb3c5", "#9cb3c5")
    toes(c, a, 0.19, "#9cb3c5")
    fur, fur2, ice, ice2 = "#cfd3d2", "#8d9599", "#9fd8f2", "#eefaff"
    fringe(c, 1.63, 0.15, 0.13, 0.02, 0.16, 0.13, (fur, fur2, "#b4babb"), "Chest", 16, 0.27, 0.03, 0.03)
    fringe(c, 1.59, 0.27, 0.16, -0.01, 0.17, 0.13, (fur2, fur, "#a8aeb0"), "Chest", 18, 0.13, 0.04, 0.03)
    fringe(c, 0.99, 0.235, 0.19, 0.01, 0.36, 0.12, (fur2, "#6e7a82", fur), "Hips", 20, 0.07, 0.05, 0.02)
    c.rod((0, 0.965, 0.01), (0, 1.03, 0.012), 0.252, "#4a3a30", "Hips", sides=16, end=0.248)
    c.bead((0, 1.0, 0.255), 0.05, ice, "Hips", detail=1, squash=(1, 1, 0.5))
    # Beard and hair, the long braids ending in ice.
    for i in range(17):
        t = (i - 8) / 8
        root = (0.095 * math.sin(t * 1.5), 1.715 - 0.03 * (1 - abs(t)), 0.12 + 0.1 * math.cos(t * 1.5))
        c.blade(root, (root[0] * 1.35, 1.46 - 0.12 * (1 - abs(t)) + c.rng.uniform(-0.03, 0.03), root[2] + 0.075), 0.05, "#e9eef0", "Jaw", lift=(math.sin(t), 0, math.cos(t)), tip_colour="#a9cfe4", thick=0.014, blunt=0.15)
    for x in (0.075,):
        for i in range(4):
            c.bead((x + 0.008 * i, 1.6 - 0.055 * i, 0.245 + 0.008 * i), 0.036 - 0.003 * i, "#dfe6e8", "Jaw", True)
        c.spike([(x + 0.034, 1.41, 0.272), (x + 0.036, 1.36, 0.272), (x + 0.036, 1.27, 0.265)], 0.026, ice, "Jaw", True, tip=ice2)
    c.blade((0.02, 1.752, 0.235), (0.12, 1.69, 0.225), 0.042, "#f1f4f5", "Head", True, lift=(0, 0.2, 1), thick=0.014, blunt=0.1)
    for i in range(18):
        t = c.rng.uniform(-1.9, 1.9)
        y0 = c.rng.uniform(1.84, 1.93)
        c.blade((0.085 * math.sin(t), y0, 0.09 - 0.09 * math.cos(t)), (0.16 * math.sin(t), y0 - 0.3, 0.04 - 0.13 * math.cos(t)), 0.06, "#e3e9ec", "Head", lift=(math.sin(t), 0.4, -math.cos(t)), bend=0.18, tip_colour="#b9d3e2", thick=0.012)
    # A crown of ice that grew there.
    for i in range(7):
        t = (i - 3) * 0.42
        tall = 0.2 - 0.035 * abs(i - 3) + (0.03 if i % 2 else 0)
        b = (0.1 * math.sin(t), 1.885, 0.1 + 0.095 * math.cos(t))
        c.spike([b, (b[0] * 1.12, b[1] + tall * 0.55, b[2] + 0.004), (b[0] * 1.3, b[1] + tall, b[2] - 0.012)], 0.026, ice, "Head", tip=ice2)
    for y0, r in ((1.0, 0.095), (0.93, 0.09)):
        c.rod((0.485, y0, 0.008), (0.49, y0 - 0.045, 0.02), r, "#5b6670", "LeftForeArm", True, 9)
    for i in range(10):
        t = math.tau * i / 10
        c.blade((0.185 + 0.09 * math.sin(t), 0.44, 0.02 + 0.09 * math.cos(t)), (0.19 + 0.12 * math.sin(t), 0.22, -0.005 + 0.12 * math.cos(t)), 0.075, (fur, fur2)[i % 2], "LeftLeg", True, lift=(math.sin(t), 0, math.cos(t)), thick=0.016)
    # The axe: a haft as thick as a rail, a blade of ice on either side of its end.
    c.holding = True
    g = Vector((-h.x, h.y - 0.095, h.z + 0.012))
    at = lambda y, z, x=0.0: tuple(g + Vector((x, y, z)))  # noqa: E731
    c.rod(at(0, -0.42), at(0, 0.98), 0.028, "#5a4433", "RightHand", sides=7)
    for z in (0.12, 0.62, 0.76):
        c.rod(at(0, z), at(0, z + 0.05), 0.037, "#5b6670", "RightHand", sides=7)
    shine = lambda p, n: mix(hexa(ice), hexa(ice2), abs(p.y - g.y) * 2.4 + 0.25 * n.x)  # noqa: E731
    for s, k in ((-1, 1.0), (1, 0.62)):
        edge = [(0.03, 0.68), (0.2, 0.56), (0.36, 0.5), (0.42, 0.76), (0.37, 1.04), (0.2, 0.98), (0.03, 0.9)]
        out = [at(s * y * k, 0.78 + (z - 0.78) * (0.55 + 0.45 * k)) for y, z in edge]
        mid = (at(s * 0.1 * k, 0.78, 0.045), at(s * 0.1 * k, 0.78, -0.045))
        n = len(out)
        rim = [(i, (i + 1) % n) for i in range(n)]
        c.piece(out + list(mid), [(i, j, n) if s > 0 else (j, i, n) for i, j in rim] + [(j, i, n + 1) if s > 0 else (i, j, n + 1) for i, j in rim], shine, "RightHand")
    c.spike([at(0, 0.96), at(0, 1.1), at(0, 1.24)], 0.05, ice, "RightHand", tip=ice2)

    def paint(p, n):
        if p.z > 0.17 and 1.69 < p.y < 1.745 and abs(p.x) < 0.07:
            return hexa("#46566e")
        c0 = mix(skin, deep, 0.55 if n.y < -0.35 else (0.3 if n.z < -0.4 else 0.0))
        if p.y < 0.5 or (abs(p.x) > 0.44 and p.y < 0.95):
            c0 = mix(c0, deep, 0.4)
        # Muscle: a dark seam down the front and under the ribs, and rime where the snow would lie.
        if n.z > 0.4 and 1.02 < p.y < 1.45 and (abs(p.x) < 0.018 or abs(p.y - 1.29) < 0.018):
            c0 = mix(c0, deep, 0.6)
        return mix(c0, rime, 0.75 if n.y > 0.72 and p.y > 1.0 else 0.0)
    return c, paint, dict(triangles=3400, voxel=0.021, relax=3)


def storm_giant():
    """Tall and spare, dusk-coloured, marked with lightning, hair standing off as if the wind never let go of it."""
    c = Creature("storm_giant", 72)
    biped(c, (0, 1.08, 0), (0, 1.2, 0), (0, 1.41, 0), (0, 1.71, 0.02), (0, 1.8, 0.05), (0, 2.08, 0.06), (0, 1.82, 0.08), (0, 1.75, 0.18),
          (0.275, 1.62, -0.01), (0.385, 1.27, -0.04), (0.42, 0.93, 0.05), (0.42, 0.78, 0.08), (0.115, 1.06, 0), (0.14, 0.58, 0.035), (0.15, 0.1, -0.03), (0.16, 0.03, 0.17))
    c.tube([(0, 0.98, 0, 0.155, 0.12), (0, 1.09, 0.005, 0.165, 0.125), (0, 1.23, 0.01, 0.15, 0.115), (0, 1.42, 0.01, 0.215, 0.145), (0, 1.58, -0.005, 0.25, 0.135), (0, 1.69, 0.0, 0.14, 0.095), (0, 1.8, 0.03, 0.075, 0.078)],
           ["Hips", "Spine", "Chest", "Neck"], sides=16)
    c.ball((0.1, 1.53, 0.085), (0.115, 0.08, 0.065), ["Chest"], True, (0, 18, 0))
    h, a = limbs(c, (0.085, 0.078, 0.056, 0.066, 0.046), (0.115, 0.108, 0.072, 0.083, 0.052), 0.062, 0.155)
    c.ball((0, 1.915, 0.055), (0.092, 0.125, 0.108), ["Head"])
    c.tube([(0, 1.845, 0.06, 0.08, 0.05), (0, 1.81, 0.12, 0.062, 0.042), (0, 1.8, 0.165, 0.036, 0.026)], ["Jaw"], sides=12)
    face(c, (0, 1.915, 0.147), None, "#fff6b8", 0.045, 0.055, 0.85)
    skin, deep = hexa("#9893b3"), hexa("#635e85")
    knuckles(c, h, 0.062, "#86819f", "#86819f")
    toes(c, a, 0.155, "#86819f")
    bronze, dark, cloth, cloth2 = "#b98a45", "#7c5628", "#2f3f6e", "#22305a"
    fringe(c, 1.1, 0.172, 0.135, 0.005, 0.46, 0.085, (cloth, cloth2), "Hips", 18, 0.085, 0.02, 0.012)
    for i in range(12):  # bronze-shod straps over the cloth
        t = math.tau * i / 12
        s, k = math.sin(t), math.cos(t)
        c.blade((0.185 * s, 1.1, 0.005 + 0.145 * k), (0.245 * s, 0.82, 0.005 + 0.205 * k), 0.052, bronze, kilt_bone(s, k), lift=(s, 0, k), tip_colour=dark, thick=0.012, blunt=0.9)
    c.rod((0, 1.075, 0.005), (0, 1.14, 0.008), 0.185, dark, "Hips", sides=16, end=0.178)
    c.bead((0, 1.105, 0.17), 0.045, "#f2d684", "Hips", squash=(1, 1, 0.5))
    # Shoulder plates in three laps, a horn on the topmost.
    for i in range(3):
        y0, x0 = 1.71 - 0.055 * i, 0.27 + 0.034 * i
        c.bead((x0, y0, -0.01), 0.135 - 0.008 * i, (bronze, "#a87a3a", dark)[i], "LeftArm", True, 2, (0.95, 0.5, 1.0))
    c.spike([(0.3, 1.75, -0.01), (0.37, 1.85, -0.02), (0.4, 1.97, -0.05)], 0.035, bronze, "LeftArm", True, tip="#f4e3b0")
    c.rod((0.402, 1.13, -0.003), (0.418, 0.99, 0.034), 0.076, bronze, "LeftForeArm", True, 9, 0.06)
    c.rod((0.14, 0.52, 0.026), (0.148, 0.22, -0.01), 0.098, bronze, "LeftLeg", True, 9, 0.07)
    c.spike([(0.14, 0.52, 0.12), (0.14, 0.6, 0.14), (0.14, 0.68, 0.13)], 0.04, bronze, "LeftLeg", True, tip="#f4e3b0")
    # The hair streams up and back; the beard is cropped to a point.
    for i in range(34):
        t = c.rng.uniform(-2.2, 2.2)
        y0 = c.rng.uniform(1.9, 2.02)
        r = 0.09 if y0 < 1.97 else 0.06
        long = c.rng.uniform(0.2, 0.34)
        root = Vector((r * math.sin(t), y0, 0.045 - r * math.cos(t) * 1.05))
        out = Vector((math.sin(t) * 0.7, 0.55 + c.rng.uniform(-0.25, 0.3), -1.0)).normalized()
        c.blade(root, root + out * long, 0.05, "#e8ebff", "Head", lift=(0, 1, 0.3), bend=c.rng.uniform(-0.05, 0.22), tip_colour="#9fb4f0", thick=0.011, blunt=0.08)
    for i in range(9):
        t = (i - 4) / 4
        root = (0.07 * math.sin(t * 1.5), 1.83 - 0.022 * (1 - abs(t)), 0.07 + 0.09 * math.cos(t * 1.4))
        c.blade(root, (root[0] * 0.4, 1.66 + 0.09 * abs(t), root[2] + 0.055), 0.036, "#dfe3fa", "Jaw", lift=(math.sin(t), 0, math.cos(t)), tip_colour="#9fb4f0", thick=0.012, blunt=0.1)
    c.spike([(0.045, 1.945, 0.15), (0.09, 1.975, 0.12), (0.14, 2.02, 0.05)], 0.014, "#e8ebff", "Head", True, 4)
    # The spear: a bronze shaft and a bolt for a head.
    c.holding = True
    g = Vector((-h.x, h.y - 0.075, h.z + 0.012))
    at = lambda y, z, x=0.0: tuple(g + Vector((x, y, z)))  # noqa: E731
    c.rod(at(0, -1.02), at(0, 0.82), 0.019, dark, "RightHand", sides=7)
    c.spike([at(0, -1.0), at(0, -1.08), at(0, -1.16)], 0.03, bronze, "RightHand")
    for z in (-0.12, 0.1, 0.74):
        c.rod(at(0, z), at(0, z + 0.05), 0.027, bronze, "RightHand", sides=7)
    c.spike([at(0.02, 0.8), at(0.13, 0.85), at(0.2, 0.96)], 0.024, bronze, "RightHand")
    c.spike([at(-0.02, 0.8), at(-0.13, 0.85), at(-0.2, 0.96)], 0.024, bronze, "RightHand")
    bolt = [(-0.045, 0.8), (0.055, 0.98), (0.012, 0.99), (0.07, 1.14), (0.02, 1.15), (0.03, 1.42), (-0.045, 1.1), (0.0, 1.09), (-0.07, 0.94), (-0.02, 0.93)]
    n = len(bolt)
    verts = [at(y, z, 0.016) for y, z in bolt] + [at(y, z, -0.016) for y, z in bolt]
    tris = [(0, 1, 9), (1, 2, 9), (9, 2, 8), (2, 7, 8), (2, 3, 7), (3, 4, 7), (4, 6, 7), (4, 5, 6)]
    c.piece(verts, tris + [tuple(n + i for i in reversed(t)) for t in tris] + [(j, i, n + i, n + j) for i, j in ((k, (k + 1) % n) for k in range(n))],
            lambda p, _n: mix(hexa("#8fd0ff"), hexa("#fffbe0"), (p.z - g.z - 0.85) * 2.2), "RightHand")
    c.holding = False

    # Forked marks, lying on the skin: from the collar down either side of the chest, and round the arms.
    for pts in (((0.155, 1.645, 0.115), (0.12, 1.57, 0.158), (0.15, 1.53, 0.152), (0.09, 1.45, 0.148), (0.115, 1.41, 0.142), (0.06, 1.29, 0.13)),
                ((0.15, 1.53, 0.152), (0.19, 1.47, 0.125), (0.205, 1.38, 0.1)), ((0.115, 1.41, 0.142), (0.15, 1.33, 0.115), (0.145, 1.24, 0.1)),
                ((0.335, 1.55, 0.065), (0.36, 1.47, 0.05), (0.335, 1.43, 0.055), (0.38, 1.33, 0.028)), ((0.135, 0.82, 0.125), (0.17, 0.75, 0.115), (0.135, 0.71, 0.12), (0.15, 0.61, 0.105))):
        for a0, b0 in zip(pts, pts[1:]):
            c.blade(a0, b0, 0.022, "#d6eeff", None, True, lift=(0.3, 0, 1), thick=0.01, blunt=0.6)

    def paint(p, n):
        if p.z > 0.12 and 1.815 < p.y < 1.862 and abs(p.x) < 0.055:
            return hexa("#2a2648")
        c0 = mix(skin, deep, 0.6 if n.y < -0.35 else (0.35 if n.z < -0.45 else 0.0))
        if n.z > 0.4 and 1.15 < p.y < 1.5 and (abs(p.x) < 0.014 or abs(p.y - 1.44) < 0.014):
            c0 = mix(c0, deep, 0.6)
        return mix(c0, hexa("#aaa6c4"), 0.5 if n.y > 0.6 else 0.0)
    return c, paint, dict(triangles=3300, voxel=0.018, relax=3)


def ogre():
    """All belly and arm on short legs, the head slung low between its shoulders, with most of a tree in its fist."""
    c = Creature("ogre", 73)
    biped(c, (0, 0.72, -0.02), (0, 0.86, -0.01), (0, 1.14, -0.02), (0, 1.4, 0.1), (0, 1.46, 0.18), (0, 1.72, 0.22), (0, 1.47, 0.22), (0, 1.36, 0.38),
          (0.36, 1.32, 0.0), (0.53, 0.98, -0.03), (0.57, 0.64, 0.08), (0.57, 0.46, 0.12), (0.17, 0.68, -0.02), (0.22, 0.38, 0.05), (0.23, 0.1, -0.03), (0.24, 0.03, 0.2))
    c.tube([(0, 0.62, -0.02, 0.24, 0.19), (0, 0.78, 0.03, 0.32, 0.27), (0, 0.95, 0.06, 0.345, 0.3), (0, 1.14, 0.03, 0.33, 0.265), (0, 1.3, 0.0, 0.34, 0.215), (0, 1.41, 0.05, 0.22, 0.16), (0, 1.48, 0.12, 0.14, 0.13)],
           ["Hips", "Spine", "Chest", "Neck"], sides=16)
    c.ball((0, 0.87, 0.16), (0.28, 0.26, 0.235), ["Spine", "Hips"])
    c.ball((0.15, 1.22, 0.17), (0.145, 0.105, 0.09), ["Chest"], True, (18, 16, 0))
    c.ball((0, 1.38, -0.1), (0.24, 0.13, 0.13), ["Chest"])
    h, a = limbs(c, (0.13, 0.115, 0.085, 0.115, 0.075), (0.165, 0.15, 0.108, 0.115, 0.085), 0.095, 0.2)
    c.ball((0, 1.565, 0.2), (0.115, 0.12, 0.125), ["Head"])
    c.tube([(0, 1.47, 0.18, 0.135, 0.065), (0, 1.43, 0.28, 0.135, 0.062), (0, 1.43, 0.36, 0.09, 0.042)], ["Jaw"], sides=12)
    c.tube([(0, 1.52, 0.27, 0.1, 0.05), (0, 1.515, 0.33, 0.075, 0.038)], ["Head"], sides=10)
    face(c, (0, 1.58, 0.3), None, "#f2c33a", 0.085, 0.075, 0.95)
    knuckles(c, h, 0.095, "#97804f", "#97804f")
    toes(c, a, 0.2, "#97804f", 3)
    for x, tall, r in ((0.085, 0.13, 0.027), (0.045, 0.06, 0.018)):
        c.spike([(x, 1.455, 0.355), (x * 1.25, 1.455 + tall * 0.5, 0.39), (x * 1.35, 1.455 + tall, 0.375)], r, "#c9b98c", "Jaw", True, tip=BONE_WHITE)
    c.spike([(0.105, 1.57, 0.18), (0.18, 1.6, 0.15), (0.26, 1.585, 0.1)], 0.045, "#a08a5c", "Head", False, flat=0.4)
    c.spike([(-0.105, 1.57, 0.18), (-0.18, 1.61, 0.15), (-0.215, 1.6, 0.13)], 0.045, "#a08a5c", "Head", False, flat=0.4)  # (what is left of it)
    c.rod((0.2, 1.555, 0.115), (0.2, 1.54, 0.115), 0.035, "#c9a24a", "Head", sides=8)
    c.rod((0, 1.67, 0.17), (0, 1.73, 0.15), 0.03, "#6b3a26", "Head", sides=6)
    for i in range(9):
        t = math.tau * i / 9
        c.blade((0.015 * math.sin(t), 1.72, 0.15 + 0.015 * math.cos(t)), (0.1 * math.sin(t), 1.8 - 0.05 * math.cos(t), 0.07 + 0.09 * math.cos(t)), 0.03, "#2b211b", "Head", lift=(math.sin(t), 1, math.cos(t)), bend=0.3, blunt=0.1)
    hide, hide2 = "#6b4a30", "#4f3524"
    fringe(c, 0.73, 0.3, 0.25, 0.03, 0.3, 0.16, (hide, hide2, "#7a583a"), "Hips", 15, 0.05, 0.06, 0.016)
    c.rod((0, 0.7, 0.03), (0, 0.755, 0.035), 0.315, "#3a281c", "Hips", sides=16, end=0.325)
    for x in (-0.12, 0.0, 0.12):
        c.bead((x, 0.7, 0.33 - abs(x) * 0.35), 0.04, BONE_WHITE, "Hips", squash=(0.9, 1.1, 0.8))
    # A pad of hide and stakes on the left shoulder, held by a strap across the chest.
    c.bead((0.375, 1.41, 0.0), 0.185, hide2, "LeftArm", detail=2, squash=(0.95, 0.55, 1.0))
    for x, z, k in ((0.3, 0.08, 1.0), (0.38, -0.02, 1.25), (0.45, 0.07, 0.9), (0.44, -0.11, 0.9), (0.32, -0.12, 0.9)):
        c.spike([(x, 1.48, z), (x + 0.03, 1.56, z), (x + 0.055, 1.48 + 0.17 * k, z - 0.01)], 0.028, "#b09a6a", "LeftArm", tip=BONE_WHITE)
    strap = [(0.27, 1.45, 0.06), (0.17, 1.335, 0.225), (0.02, 1.18, 0.32), (-0.15, 1.02, 0.365), (-0.29, 0.86, 0.29)]
    c.sheet([[(x + 0.03, y + 0.035, z + 0.014) for x, y, z in strap], [(x - 0.03, y - 0.035, z + 0.014) for x, y, z in strap]], "#3a281c", None, thick=0.02)
    for i in range(3):
        c.rod((0.555 + 0.004 * i, 0.84 - 0.05 * i, 0.03 + 0.012 * i), (0.558 + 0.004 * i, 0.81 - 0.05 * i, 0.037 + 0.012 * i), 0.112 - 0.006 * i, "#8a7350", "LeftForeArm", True, 9)
    # The club: a trunk, thick end out, with roots and iron in it.
    c.holding = True
    g = Vector((-h.x, h.y - 0.115, h.z + 0.012))
    at = lambda y, z, x=0.0: tuple(g + Vector((x, y, z)))  # noqa: E731
    bark = lambda p, n: mix(hexa("#6a4c31"), hexa("#3f2c1e"), 0.5 + 0.5 * math.sin(math.atan2(p.y - g.y, p.x - g.x) * 5))  # noqa: E731
    c.rod(at(0, -0.26), at(0, 0.25), 0.042, bark, "RightHand", sides=8, end=0.05)
    c.rod(at(0, 0.25), at(0, 0.72), 0.05, bark, "RightHand", sides=8, end=0.115)
    c.rod(at(0, 0.72), at(0, 1.02), 0.115, bark, "RightHand", sides=8, end=0.135)
    c.rod(at(0, 1.02), at(0, 1.08), 0.135, "#b48c5c", "RightHand", sides=8, end=0.09)
    c.rod(at(0, 0.7), at(0, 0.745), 0.128, "#4c4a4a", "RightHand", sides=8, end=0.132)
    for i in range(9):
        t = math.tau * i / 9 * 2
        z = 0.78 + 0.03 * i
        c.spike([at(0.1 * math.sin(t), z, 0.1 * math.cos(t)), at(0.17 * math.sin(t), z, 0.17 * math.cos(t)), at(0.235 * math.sin(t), z + 0.01, 0.235 * math.cos(t))], 0.026, "#5a5858", "RightHand", tip="#a5a3a0")
    skin, belly, dark = hexa("#9c8553"), hexa("#cdb680"), hexa("#5f4f34")

    def paint(p, n):
        if p.z > 0.27 and 1.462 < p.y < 1.5 and abs(p.x) < 0.1:
            return hexa("#5a2a22")
        if near((p.x, p.y, p.z), (0, 0.86, 0.4)) < 0.026:
            return dark
        c0 = skin
        if n.z > 0.1 and 0.64 < p.y < 1.24 and abs(p.x) < 0.25:
            c0 = mix(skin, belly, 0.85)
        blotch = math.sin(p.x * 23 + 1) * math.sin(p.y * 19) * math.sin(p.z * 21 + 2)
        c0 = mix(c0, dark, (0.55 if blotch > 0.34 else 0) + (0.4 if n.y < -0.4 else 0) + (0.3 if n.z < -0.5 else 0))
        return mix(c0, dark, 0.45) if p.y < 0.16 else c0
    return c, paint, dict(triangles=3300, voxel=0.021, relax=3)


# ------------------------------------------------------------------------------------------------ golems


def moss_golem():
    """A hillside that got up: boulders with turf on every ledge, a sapling on one shoulder and toadstools on the other."""
    c = Creature("moss_golem", 74)
    biped(c, (0, 0.72, 0), (0, 0.86, 0), (0, 1.14, 0.0), (0, 1.46, 0.1), (0, 1.5, 0.16), (0, 1.78, 0.2), (0, 1.48, 0.22), (0, 1.42, 0.36),
          (0.43, 1.36, 0.0), (0.63, 0.98, -0.02), (0.66, 0.6, 0.08), (0.67, 0.38, 0.12), (0.2, 0.66, 0), (0.24, 0.38, 0.03), (0.25, 0.14, 0.0), (0.26, 0.05, 0.16))
    c.ball((0, 1.12, 0), (0.2, 0.3, 0.16), ["Chest"])
    stone, pale, deep = hexa("#7d7a70"), hexa("#a5a294"), hexa("#4f4e49")
    moss, moss2 = hexa("#5f8a3c"), hexa("#86a94a")

    def rock(p, n):
        if n.y > 0.52:
            return mix(moss, moss2, 0.5 + 0.5 * math.sin(p.x * 13 + p.z * 17))
        streak = n.y > -0.1 and math.sin(p.x * 11 + 2 * p.z) * math.cos(p.z * 9 + p.y * 3) > 0.42
        c0 = mix(stone, pale, 0.5 if n.z > 0.5 else 0.0)
        c0 = mix(c0, deep, max(0.0, -n.y) * 0.9)
        return mix(c0, moss, 0.7) if streak else c0
    R = lambda at, size, bone, both=False, turn=(0, 0, 0), sq=0.35, pts=18: c.rock(at, size, rock, bone, both, turn, pts, sq)  # noqa: E731
    R((0, 0.72, 0), (0.29, 0.17, 0.23), "Hips")
    R((0, 0.93, 0.02), (0.31, 0.17, 0.25), "Spine", turn=(0, 30, 0))
    R((0, 1.25, 0.0), (0.46, 0.27, 0.31), "Chest", sq=0.5, pts=26)
    R((0.24, 1.3, 0.13), (0.23, 0.2, 0.2), "Chest", True, (10, 20, 0))
    R((0, 1.45, -0.13), (0.34, 0.17, 0.2), "Chest", turn=(-10, 0, 0))
    R((0, 1.62, 0.2), (0.165, 0.15, 0.17), "Head", sq=0.5, pts=22)
    R((0, 1.7, 0.32), (0.16, 0.05, 0.08), "Head", sq=0.6)
    R((0, 1.475, 0.27), (0.15, 0.065, 0.13), "Jaw", sq=0.6)
    R((0.47, 1.36, 0.0), (0.2, 0.19, 0.2), "LeftArm", True, (0, 15, 20))
    R((0.555, 1.13, -0.01), (0.13, 0.16, 0.14), "LeftArm", True, (0, 40, 24))
    R((0.63, 0.96, -0.02), (0.115, 0.1, 0.12), "LeftForeArm", True)
    R((0.65, 0.78, 0.03), (0.155, 0.19, 0.16), "LeftForeArm", True, (-10, 60, 0), 0.5)
    R((0.67, 0.49, 0.1), (0.19, 0.17, 0.2), "LeftHand", True, (0, 20, 0), 0.55, 20)
    for i in range(3):
        R((0.58 + 0.09 * i, 0.38 - 0.015 * (i == 1), 0.215), (0.052, 0.085, 0.07), "LeftHand", True, (20, 10 * i, 0), 0.6, 12)
    R((0.54, 0.44, 0.17), (0.06, 0.085, 0.065), "LeftHand", True, (10, 0, -20), 0.5, 12)
    R((0.215, 0.56, 0.01), (0.155, 0.17, 0.16), "LeftUpLeg", True, (0, 25, 0))
    R((0.245, 0.29, 0.01), (0.15, 0.145, 0.155), "LeftLeg", True, (0, 50, 0), 0.45)
    R((0.255, 0.085, 0.06), (0.17, 0.09, 0.22), "LeftFoot", True, (0, 8, 0), 0.6, 20)
    # Eyes deep under the brow, green as light through leaves.
    c.bead((0.066, 1.645, 0.352), 0.03, "#1d2415", "Head", True, 1, (1.25, 0.85, 0.7))
    c.bead((0.066, 1.645, 0.37), 0.019, "#c8ff5a", "Head", True, 1)
    grass, grass2 = "#6f9c3f", "#a3c257"
    for bone, n, (x0, y0, z0), (rx, rz) in (("Chest", 34, (0, 1.545, -0.12), (0.3, 0.16)), ("LeftArm", 14, (0.47, 1.52, 0), (0.13, 0.13)), ("RightArm", 14, (-0.47, 1.52, 0), (0.13, 0.13)),
                                            ("Head", 10, (0, 1.75, 0.19), (0.11, 0.1)), ("LeftForeArm", 6, (0.65, 0.9, 0.0), (0.1, 0.1)), ("RightForeArm", 6, (-0.65, 0.9, 0.0), (0.1, 0.1))):
        for _ in range(n):
            a, r = c.rng.uniform(0, math.tau), math.sqrt(c.rng.random())
            x, z = x0 + rx * r * math.cos(a), z0 + rz * r * math.sin(a)
            tall = c.rng.uniform(0.06, 0.13)
            c.spike([(x, y0 - 0.035, z), (x + 0.01, y0 + tall * 0.6, z), (x + c.rng.uniform(-0.04, 0.04), y0 + tall, z + c.rng.uniform(-0.04, 0.04))], 0.012, grass, bone, sides=3, tip=grass2)
    # Moss hangs from the arms and the chest like a beard.
    for x, y0, z, bone in [(0.05 * i, 1.13 - 0.02 * abs(i), 0.27, "Chest") for i in range(-5, 6)] + [(s * (0.6 + 0.05 * i), 0.66, 0.02 + 0.03 * i, b) for s, b in ((1, "LeftForeArm"), (-1, "RightForeArm")) for i in range(3)]:
        long = c.rng.uniform(0.1, 0.2)
        c.blade((x, y0, z), (x + c.rng.uniform(-0.02, 0.02), y0 - long, z + 0.01), 0.055, "#55793a", bone, lift=(0, 0.1, 1), tip_colour="#7d9c48", blunt=0.15)
    # A sapling, its trunk bent by the wind of walking.
    c.rod((-0.46, 1.5, -0.03), (-0.49, 1.68, -0.05), 0.024, "#6d5238", "RightArm", sides=6, end=0.018)
    c.rod((-0.49, 1.67, -0.05), (-0.46, 1.86, -0.06), 0.018, "#6d5238", "RightArm", sides=6, end=0.01)
    c.rod((-0.488, 1.7, -0.05), (-0.58, 1.8, -0.02), 0.011, "#6d5238", "RightArm", sides=5, end=0.006)
    for x, y0, z, r in ((-0.46, 1.9, -0.06, 0.115), (-0.59, 1.84, -0.02, 0.085), (-0.4, 1.83, -0.1, 0.075), (-0.5, 1.97, -0.03, 0.075)):
        c.rock((x, y0, z), (r, r * 0.85, r), lambda p, n: mix(hexa("#4f7f35"), hexa("#93bb4b"), 0.5 + 0.5 * n.y), "RightArm", points=14)
    for x, z, k in ((0.42, 0.1, 1.0), (0.5, 0.06, 0.75), (0.44, 0.0, 0.6)):
        c.rod((x, 1.5, z), (x + 0.008, 1.5 + 0.1 * k, z), 0.018 * k, "#e2d6b8", "LeftArm", sides=6)
        c.bead((x + 0.008, 1.5 + 0.105 * k, z), 0.06 * k, "#b5472f", "LeftArm", detail=2, squash=(1, 0.55, 1))
        for t in (0.4, 2.2, 4.1):
            c.bead((x + 0.008 + 0.036 * k * math.cos(t), 1.5 + 0.128 * k, z + 0.036 * k * math.sin(t)), 0.011 * k, "#f3ead2", "LeftArm")
    return c, lambda p, n: deep, dict(triangles=400, melt=False)


def storm_golem():
    """Slabs of slate that do not touch: what holds them is the lightning between them. It has no legs to stand on."""
    c = Creature("storm_golem", 75)
    c.bone("Hips", "", (0, 0.98, 0))
    c.bone("Spine", "Hips", (0, 1.1, 0))
    c.bone("Chest", "Spine", (0, 1.34, 0))
    c.bone("Neck", "Chest", (0, 1.64, 0.04))
    c.bone("Head", "Neck", (0, 1.74, 0.07), (0, 1.98, 0.09))
    c.pair("Arm", "Chest", (0.42, 1.54, 0))
    c.pair("ForeArm", "Arm", (0.58, 1.18, -0.02))
    c.pair("Hand", "ForeArm", (0.62, 0.86, 0.1), (0.62, 0.66, 0.14))
    up = "Hips"
    for i, y in enumerate((0.8, 0.6, 0.42, 0.26)):
        c.bone(f"Coil{i + 1}", up, (0, y, -0.01 - 0.03 * i), (0, 0.12, -0.12) if i == 3 else None)
        up = f"Coil{i + 1}"
    c.bone("Orbit", "Spine", (0, 1.06, 0))
    c.ball((0, 1.38, 0), (0.13, 0.2, 0.11), ["Chest"])  # (the heart, seen through the gaps)
    slate, pale, deep = hexa("#4d5670"), hexa("#8d9bbd"), hexa("#2b3045")
    glow, white = hexa("#8fd6ff"), hexa("#f4fbff")

    def rock(p, n):
        c0 = mix(slate, pale, max(0.0, n.y) * 0.8 + (0.3 if n.z > 0.6 else 0))
        c0 = mix(c0, deep, max(0.0, -n.y) * 0.8)
        seam = abs(math.sin(p.x * 9 + 2.4 * math.sin(p.y * 8)) * math.cos(p.y * 8 + p.z * 5)) < 0.07
        return glow if seam else c0
    R = lambda at, size, bone, both=False, turn=(0, 0, 0), sq=0.6, pts=18: c.rock(at, size, rock, bone, both, turn, pts, sq)  # noqa: E731
    R((0.21, 1.46, 0.03), (0.17, 0.22, 0.2), "Chest", True, (0, 0, -14), 0.7, 24)
    R((0.15, 1.2, 0.03), (0.12, 0.1, 0.15), "Chest", True, (0, 0, 18))
    R((0, 1.56, -0.16), (0.22, 0.13, 0.09), "Chest", turn=(-14, 0, 0))
    R((0, 1.02, 0), (0.17, 0.085, 0.14), "Hips")
    R((0, 1.86, 0.08), (0.11, 0.15, 0.12), "Head", sq=0.7, pts=24)
    R((0, 1.93, 0.17), (0.115, 0.032, 0.05), "Head", sq=0.7)
    for i in range(5):  # a crest of splinters over the head and shoulders
        x = (i - 2) * 0.06
        c.spike([(x, 1.97, 0.04), (x * 1.3, 2.08 - abs(x) * 0.5, 0.0), (x * 1.8, 2.24 - abs(x) * 1.6, -0.06)], 0.034, rock, "Head", sides=4)
    for x, y, k in ((0.35, 1.68, 0.2), (0.45, 1.68, 0.27), (0.54, 1.62, 0.2)):
        c.spike([(x, y - 0.03, -0.01), (x * 1.06, y + k * 0.5, -0.02), (x * 1.16, y + k, -0.05)], 0.05, rock, "LeftArm", True, sides=4)
    R((0.46, 1.55, 0), (0.16, 0.14, 0.16), "LeftArm", True, (0, 10, 18), 0.7)
    R((0.525, 1.32, -0.01), (0.085, 0.1, 0.09), "LeftArm", True, (0, 30, 15))
    R((0.6, 1.03, 0.02), (0.125, 0.155, 0.125), "LeftForeArm", True, (-12, 20, 0), 0.7)
    R((0.62, 0.76, 0.12), (0.135, 0.11, 0.135), "LeftHand", True, (0, 10, 0), 0.75)
    for i in range(3):
        x = 0.55 + 0.07 * i
        c.spike([(x, 0.7, 0.2), (x, 0.61, 0.25), (x, 0.5, 0.235)], 0.045, rock, "LeftHand", True, sides=4)
    c.spike([(0.51, 0.77, 0.15), (0.465, 0.68, 0.2), (0.47, 0.59, 0.22)], 0.04, rock, "LeftHand", True, sides=4)
    # Under the hips a trail of smaller and smaller stones, turning.
    for i, (y, r) in enumerate(((0.8, 0.135), (0.6, 0.105), (0.42, 0.075), (0.26, 0.05))):
        n = 3 if i < 3 else 1
        for j in range(n):
            t = math.tau * j / n + i * 0.9
            off = r * 0.75 if n > 1 else 0.0
            R((off * math.cos(t), y + 0.02 * (j - 1), -0.01 - 0.03 * i + off * math.sin(t)), (r * 0.72, r * 0.62, r * 0.72), f"Coil{i + 1}", turn=(20 * j, 40 * j, 0), pts=12)
    c.spike([(0, 0.2, -0.1), (0, 0.14, -0.115), (0, 0.06, -0.12)], 0.04, rock, "Coil4", sides=4)
    for j in range(5):
        t = math.tau * j / 5
        R((0.4 * math.cos(t), 1.02 + 0.06 * math.sin(2 * t), 0.36 * math.sin(t)), (0.045, 0.06, 0.045), "Orbit", turn=(30 * j, 50 * j, 0), pts=11)
    c.eye((0.05, 1.875, 0.185), 0.022, "#fffbd0", pupil="#fffbd0", out=(0.2, 0, 1))

    def arc(points, bone, r=0.013):
        pts = [Vector(p) for p in points]
        for i in range(len(pts) - 1):
            c.rod(pts[i], pts[i + 1], r, lambda p, n: white if int(p.y * 40) % 3 == 0 else glow, bone, sides=4)
    for s, side in ((1, "Left"), (-1, "Right")):
        m = lambda *ps, s=s: [(s * x, y, z) for x, y, z in ps]  # noqa: E731
        arc(m((0.3, 1.52, 0.1), (0.36, 1.47, 0.13), (0.37, 1.55, 0.12), (0.46, 1.5, 0.14)), "Chest")
        arc(m((0.55, 1.36, 0.06), (0.6, 1.28, 0.05), (0.54, 1.24, 0.08), (0.6, 1.12, 0.07)), side + "Arm")
        arc(m((0.52, 1.36, -0.08), (0.56, 1.25, -0.11), (0.61, 1.24, -0.07), (0.59, 1.1, -0.09)), side + "Arm")
        arc(m((0.62, 0.96, 0.13), (0.67, 0.89, 0.16), (0.6, 0.86, 0.19), (0.63, 0.78, 0.22)), side + "ForeArm")
        arc(m((0.1, 1.24, 0.15), (0.05, 1.16, 0.17), (0.11, 1.12, 0.14), (0.05, 1.03, 0.14)), "Spine")
        arc(m((0.09, 1.0, 0.12), (0.13, 0.92, 0.12), (0.06, 0.88, 0.12), (0.09, 0.78, 0.09)), "Hips")
        arc(m((0.05, 0.74, 0.08), (0.09, 0.67, 0.06), (0.03, 0.63, 0.07), (0.05, 0.55, 0.03)), "Coil1", 0.01)
        arc(m((0.03, 0.54, 0.03), (0.06, 0.48, 0.0), (0.02, 0.44, 0.01), (0.03, 0.36, -0.04)), "Coil2", 0.008)
        arc(m((0.05, 1.7, 0.1), (0.09, 1.66, 0.12), (0.05, 1.63, 0.12), (0.1, 1.56, 0.13)), "Neck", 0.01)
    return c, lambda p, n: mix(glow, white, 0.5 + 0.5 * math.sin(p.y * 31 + p.x * 23)), dict(triangles=600, melt=False)


CREATURES = {"frost_giant": frost_giant, "storm_giant": storm_giant, "ogre": ogre, "moss_golem": moss_golem, "storm_golem": storm_golem}
