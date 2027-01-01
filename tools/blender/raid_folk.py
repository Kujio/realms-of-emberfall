"""Those a raid meets on its way, for tools/blender/build_beasts.py (Phase 85): the golem that was half of a gate, with a kiln
in its chest; two masons, brother and sister, grey with their own dust; the keeper of the wyrm's eggs; and a drake so old that
the mountain has grown onto it. Their skeletons are those of the golems, the giants, the orcs and the basalt drake, and
tools/beast_big.py moves them as it does those."""
import itertools
import math

from big_folk import face, fringe, knuckles, limbs
from drakes import NECKS, TAILS, head, leg, spine_bones
from mathutils import Vector
from workshop import BONE_WHITE, Creature, biped, hexa, mix

HOT, HOTTER = "#ff6a1a", "#ffd060"


def kiln_golem():
    """Brick and fired clay. Its chest is a kiln with the door open, its back a chimney, and its left arm the leaf of a gate."""
    c = Creature("kiln_golem", 101)
    biped(c, (0, 0.78, 0), (0, 0.92, 0), (0, 1.2, 0.0), (0, 1.56, 0.08), (0, 1.6, 0.13), (0, 1.88, 0.16), (0, 1.58, 0.19), (0, 1.53, 0.32),
          (0.45, 1.44, 0.0), (0.64, 1.04, -0.02), (0.67, 0.64, 0.08), (0.68, 0.42, 0.12), (0.21, 0.72, 0), (0.25, 0.42, 0.03), (0.26, 0.14, 0.0), (0.27, 0.05, 0.17))
    c.ball((0, 1.18, 0), (0.2, 0.3, 0.14), ["Chest"])
    clay, pale, soot, glaze = hexa("#8f5b42"), hexa("#c39a78"), hexa("#3a2a26"), hexa("#2f5d63")
    iron, iron2 = "#3d3b40", "#6a686e"

    def brick(p, n):
        """Courses of brick, the joints dark; what looks up is paler, what looks down sooty."""
        c0 = mix(clay, pale, max(0.0, n.y) * 0.7 + 0.14 * math.sin(p.y * 41 + math.floor(p.y / 0.07) * 2.3 + p.x * 9))
        return mix(c0, soot, max(0.0, -n.y) * 0.85 + (0.35 if (p.y % 0.11) < 0.02 else 0.0))

    def glazed(p, n):
        return mix(glaze, hexa("#7fb7b0"), max(0.0, n.y) * 0.8 + 0.15 * math.sin(p.x * 30))
    R = lambda at, size, bone, both=False, turn=(0, 0, 0), sq=0.72, pts=22, paint=brick: c.rock(at, size, paint, bone, both, turn, pts, sq)  # noqa: E731
    R((0, 0.78, 0), (0.28, 0.14, 0.22), "Hips")
    R((0, 0.97, 0.0), (0.33, 0.13, 0.25), "Spine")
    R((0, 1.19, -0.03), (0.44, 0.17, 0.27), "Chest", pts=28)
    R((0, 1.43, -0.02), (0.47, 0.18, 0.3), "Chest", pts=28)
    R((0.27, 1.26, 0.14), (0.16, 0.25, 0.17), "Chest", True)
    R((0, 1.49, 0.2), (0.24, 0.08, 0.12), "Chest")
    # The mouth of the kiln: an arch of iron, coals behind bars.
    fire = lambda p, n: mix(hexa(HOT), hexa(HOTTER), 0.5 + 0.5 * math.sin(p.x * 47 + p.y * 39))  # noqa: E731
    c.rock((0, 1.22, 0.215), (0.155, 0.19, 0.06), fire, "Chest", points=26, square=0.4)
    arch = [(-0.165, 1.04), (-0.17, 1.22), (-0.13, 1.36), (0.0, 1.42), (0.13, 1.36), (0.17, 1.22), (0.165, 1.04)]
    for (x0, y0), (x1, y1) in zip(arch, arch[1:]):
        c.rod((x0, y0, 0.285), (x1, y1, 0.285), 0.032, iron, "Chest", sides=6)
    c.rod((-0.2, 1.03, 0.285), (0.2, 1.03, 0.285), 0.036, iron2, "Chest", sides=6)
    for x in (-0.085, 0.0, 0.085):
        c.rod((x, 1.04, 0.288), (x, 1.37 if x else 1.41, 0.288), 0.014, iron, "Chest", sides=5)
    # The chimney, leaning back from the shoulders, lit from below.
    for i, (y0, z0, r) in enumerate(((1.5, -0.2, 0.15), (1.66, -0.235, 0.135), (1.82, -0.27, 0.125))):
        c.rod((0, y0, z0), (0, y0 + 0.155, z0 - 0.034), r, brick, "Chest", sides=10, end=r * 0.95)
    c.rod((0, 1.965, -0.302), (0, 2.03, -0.316), 0.155, glazed, "Chest", sides=10, end=0.15)
    c.rod((0, 2.02, -0.314), (0, 2.045, -0.319), 0.115, fire, "Chest", sides=10, end=0.1)
    # A head like a potter's oven, eyes behind a slot; a collar of glazed tiles.
    R((0, 1.72, 0.17), (0.17, 0.165, 0.17), "Head", sq=0.55, pts=26)
    c.rod((0, 1.85, 0.16), (0, 1.9, 0.155), 0.14, glazed, "Head", sides=10, end=0.08)
    c.rock((0, 1.715, 0.325), (0.135, 0.032, 0.022), lambda p, n: hexa("#1b1210"), "Head", points=14, square=0.9)
    c.bead((0.06, 1.715, 0.345), 0.022, HOTTER, "Head", True, 1, (1.35, 0.8, 0.6))
    R((0, 1.575, 0.255), (0.15, 0.055, 0.12), "Jaw", sq=0.8)
    for i in range(9):
        t = -1.35 + 2.7 * i / 8
        s, k = math.sin(t), math.cos(t)
        c.blade((0.27 * s, 1.56, 0.02 + 0.2 * k), (0.37 * s, 1.43, 0.03 + 0.32 * k), 0.13, glazed, "Chest", lift=(s, 0.5, k), thick=0.018, blunt=1.0)
    R((0.49, 1.45, 0.0), (0.2, 0.17, 0.2), "LeftArm", True, (0, 0, 16))
    c.rod((0.47, 1.62, 0.0), (0.49, 1.67, 0.0), 0.15, glazed, "LeftArm", True, 9, 0.09)
    R((0.57, 1.2, -0.01), (0.115, 0.15, 0.12), "LeftArm", True, (0, 0, 24))
    c.rod((0.615, 1.06, -0.02), (0.645, 1.0, -0.015), 0.115, iron, "LeftForeArm", True, 9)
    R((0.655, 0.83, 0.03), (0.15, 0.18, 0.155), "LeftForeArm", True)
    for y0 in (0.94, 0.72):
        c.rod((0.655, y0, 0.03), (0.657, y0 - 0.04, 0.032), 0.175, iron, "LeftForeArm", True, 10)
    R((0.675, 0.53, 0.1), (0.165, 0.14, 0.17), "LeftHand", True)
    for i in range(3):
        R((0.59 + 0.085 * i, 0.41 - 0.015 * (i == 1), 0.205), (0.045, 0.085, 0.06), "LeftHand", True, (20, 0, 0), 0.75, 12)
    R((0.55, 0.47, 0.17), (0.055, 0.085, 0.06), "LeftHand", True, (10, 0, -20), 0.7, 12)
    R((0.22, 0.61, 0.01), (0.145, 0.16, 0.15), "LeftUpLeg", True)
    R((0.25, 0.33, 0.01), (0.14, 0.15, 0.145), "LeftLeg", True)
    c.rod((0.25, 0.45, 0.01), (0.25, 0.41, 0.01), 0.155, iron, "LeftLeg", True, 10)
    R((0.262, 0.09, 0.06), (0.17, 0.09, 0.23), "LeftFoot", True, pts=24)
    # The leaf of the gate on its left arm: planks of black oak, bronze bound, as tall as a man.
    x0, y0, z0 = 0.86, 0.86, 0.06
    plank = lambda p, n: mix(hexa("#3a2a20"), hexa("#5d452f"), 0.5 + 0.5 * math.sin(math.floor((p.z + 2) / 0.135) * 2.1 + p.y * 6))  # noqa: E731
    for i in range(4):
        z = z0 - 0.2 + 0.135 * i
        top = y0 + 0.5 + (0.0, 0.07, 0.11, 0.13)[i]
        v = [(x0 + dx, y, z + dz) for y in (y0 - 0.54, top) for dx, dz in ((0, 0), (0.05, 0), (0.05, 0.128), (0, 0.128))]
        c.piece(v, [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], plank, "LeftForeArm")
    bronze = "#b98a45"
    for y in (0.48, 0.9, 1.28):
        c.rod((x0 + 0.055, y, z0 - 0.215), (x0 + 0.055, y, z0 + 0.35), 0.034, bronze, "LeftForeArm", sides=6)
        for i in range(4):
            c.bead((x0 + 0.092, y, z0 - 0.135 + 0.135 * i), 0.026, "#e6c070", "LeftForeArm")
    c.rod((x0 - 0.17, 0.83, 0.05), (x0 + 0.03, 0.83, 0.05), 0.04, iron, "LeftForeArm", sides=6)
    return c, lambda p, n: soot, dict(triangles=400, melt=False)


def mason(name, seed, broad, skin, deep, eye, lips="#4a2c28", waist=1.0, arms=1.0):
    """A giant who works for a living: thick in the arm, grey to the elbow, in a leather apron."""
    c = Creature(name, seed)
    b = broad
    biped(c, (0, 1.02, 0), (0, 1.15, 0), (0, 1.37, 0), (0, 1.67, 0.03), (0, 1.75, 0.06), (0, 2.03, 0.07), (0, 1.77, 0.09), (0, 1.7, 0.2),
          (0.3 * b, 1.58, -0.01), (0.42 * b, 1.22, -0.04), (0.455 * b, 0.87, 0.05), (0.455 * b, 0.71, 0.08), (0.13, 1.0, 0), (0.16, 0.55, 0.035), (0.17, 0.1, -0.03), (0.18, 0.03, 0.18))
    c.tube([(0, 0.92, 0, 0.19 * b, 0.15), (0, 1.04, 0.012, 0.205 * b, 0.165), (0, 1.19, 0.02, 0.195 * b * waist, 0.16 * waist), (0, 1.39, 0.012, 0.25 * b, 0.172), (0, 1.55, -0.005, 0.28 * b, 0.155),
            (0, 1.66, 0.005, 0.165 * b, 0.11), (0, 1.76, 0.035, 0.088, 0.088)], ["Hips", "Spine", "Chest", "Neck"], sides=16)
    c.ball((0, 1.45, 0.09), (0.19 * b, 0.13, 0.095), ["Chest"])
    h, a = limbs(c, tuple(r * b * arms for r in (0.105, 0.1, 0.072, 0.09, 0.06)), (0.135, 0.125, 0.085, 0.095, 0.064), 0.074 * b, 0.17)
    c.ball((0, 1.875, 0.06), (0.1, 0.125, 0.115), ["Head"])
    c.tube([(0, 1.795, 0.06, 0.09, 0.055), (0, 1.755, 0.125, 0.074, 0.046), (0, 1.745, 0.178, 0.046, 0.03)], ["Jaw"], sides=12)
    face(c, (0, 1.87, 0.155), None, eye, 0.05, 0.06, 0.92)
    c.spike([(0.095, 1.87, 0.055), (0.125, 1.885, 0.04), (0.14, 1.91, 0.02)], 0.032, skin, "Head", True, flat=0.45)
    knuckles(c, h, 0.074 * b, "#a8a397", "#a8a397")
    leather, leather2 = "#6b4a30", "#4a3222"
    # The apron: bib, and a skirt of it before the thighs; straps crossed behind.
    bib = []
    for y, w, off in ((1.57, 0.12, 0.155), (1.47, 0.165, 0.202 if waist == 1.0 else 0.218), (1.3, 0.19 * waist, 0.196), (1.13, 0.205, 0.196)):
        bib.append([(w * b * math.sin(t) / math.sin(0.9), y, off * math.cos(t * 0.72) + 0.012) for t in (-0.9, -0.6, -0.3, 0.0, 0.3, 0.6, 0.9)])
    c.sheet(bib, leather, None, thick=0.016)
    for s, bone in ((1, "LeftUpLeg"), (-1, "RightUpLeg")):
        rows = [[(s * 0.215 * b * k, y, z + 0.04 * (1 - k)) for k in ((0.0, 0.34, 0.67, 1.0) if s > 0 else (1.0, 0.67, 0.34, 0.0))] for y, z in ((1.13, 0.17), (0.9, 0.205), (0.66, 0.225), (0.48, 0.225))]
        c.sheet(rows, lambda p, n: mix(hexa(leather), hexa("#b9b2a4"), 0.4 * max(0.0, (0.72 - p.y) * 3.0)), bone, thick=0.016)
    c.rod((0, 1.085, 0.008), (0, 1.15, 0.01), 0.218 * b, leather2, "Hips", sides=16, end=0.213 * b)
    for s in (1, -1):
        strap = [(s * 0.115 * b, 1.565, 0.165), (s * 0.15 * b, 1.69, 0.02), (s * 0.08 * b, 1.6, -0.155), (-s * 0.06 * b, 1.38, -0.175), (-s * 0.15 * b, 1.15, -0.15)]
        rows = [[(x + 0.022, y, z) for x, y, z in strap], [(x - 0.022, y, z) for x, y, z in strap]]
        c.sheet(rows, leather2, None, thick=0.014)
        c.sheet(rows[::-1], leather2, None, thick=0.014)
    # Bound wrists and boots.
    for i in range(3):
        c.rod((0.436 * b + 0.006 * i, 1.03 - 0.05 * i, 0.005 + 0.013 * i), (0.44 * b + 0.006 * i, 1.0 - 0.05 * i, 0.012 + 0.013 * i), (0.1 - 0.007 * i) * b, ("#8d8778", leather2)[i % 2], "LeftForeArm", True, 9)
    c.rod((0.162, 0.42, 0.018), (0.166, 0.36, 0.01), 0.11, leather2, "LeftLeg", True, 10, 0.106)
    s0, d0, dust = hexa(skin), hexa(deep), hexa("#c9c4b6")
    shirt, trews, boot = hexa("#70695c"), hexa("#4b463f"), hexa("#3a2a1e")

    def paint(p, n):
        arm = abs(p.x) > 0.3 * b and p.y > 0.6
        if p.y > 1.68 and not arm:
            if p.z > 0.15 and 1.772 < p.y < (1.8 if lips == "#4a2c28" else 1.79) and abs(p.x) < (0.055 if lips == "#4a2c28" else 0.034):
                return hexa(lips)
            return mix(s0, d0, 0.6 if n.y < -0.35 else (0.3 if n.z < -0.5 else 0.0))
        if arm:
            c0 = mix(s0, d0, 0.6 if n.y < -0.4 else 0.0)
            return mix(c0, dust, min(0.85, max(0.0, (1.28 - p.y) * 2.2))) if p.y < 1.45 else mix(shirt, d0, 0.3 if n.z < -0.4 else 0.0)
        if p.y > 1.02:
            return mix(shirt, hexa("#3c372f"), 0.5 if n.y < -0.3 or n.z < -0.6 else 0.0)
        c0 = trews if p.y > 0.4 else boot
        return mix(c0, dust, 0.45 if p.y < 0.12 or n.y > 0.6 else 0.0)
    return c, h, a, paint


def at_grip(h, down, hand):
    g = Vector((-h.x, h.y - down, h.z + 0.012))
    return lambda y, z, x=0.0: tuple(g + Vector((x, y, z)))


def block(c, at, size, colour, bone):
    """A squared stone: six faces, and a narrow slope along every edge."""
    x0, y0, z0 = at
    e = 0.022
    verts, faces = [], []
    for axis in range(3):
        for s in (-1, 1):
            row = []
            for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                p = [0.0, 0.0, 0.0]
                p[axis] = s * size[axis]
                p[(axis + 1) % 3] = u * (size[(axis + 1) % 3] - e)
                p[(axis + 2) % 3] = v * (size[(axis + 2) % 3] - e)
                row.append((x0 + p[0], y0 + p[1], z0 + p[2]))
            n = len(verts)
            verts += row
            faces.append(tuple(n + i for i in ((0, 1, 2, 3) if s > 0 else (3, 2, 1, 0))))
    c.piece(verts, faces, colour, bone)
    middle = Vector(at)
    for i, a in enumerate(faces):  # the slopes: between each two faces that meet
        for b in faces[i + 1:]:
            near = sorted(((Vector(verts[p]) - Vector(verts[q])).length, p, q) for p in a for q in b)[:2]
            if near[1][0] > e * 1.5:
                continue
            (_d, p, q), (_d2, p2, q2) = near
            quad = [Vector(verts[k]) for k in (p, q, q2, p2)]
            out = (quad[1] - quad[0]).cross(quad[2] - quad[1])
            if out.dot(quad[0] - middle) < 0:
                quad.reverse()
            c.piece(quad, [(0, 1, 2, 3)], "#cdc8ba", bone)
    for sx, sy, sz in itertools.product((-1, 1), repeat=3):  # the corners, each between three slopes
        h = [s * v for s, v in zip((sx, sy, sz), size)]
        k = [s * (v - e) for s, v in zip((sx, sy, sz), size)]
        tip = [Vector((x0 + h[0], y0 + k[1], z0 + k[2])), Vector((x0 + k[0], y0 + h[1], z0 + k[2])), Vector((x0 + k[0], y0 + k[1], z0 + h[2]))]
        if (tip[1] - tip[0]).cross(tip[2] - tip[1]).dot(tip[0] - middle) < 0:
            tip.reverse()
        c.piece(tip, [(0, 1, 2)], "#cdc8ba", bone)


def stone(p, n):
    return mix(mix(hexa("#8f8b82"), hexa("#c2bdb0"), max(0.0, n.y)), hexa("#55524c"), max(0.0, -n.y) * 0.8 + 0.12 * math.sin(p.x * 60 + p.y * 47 + p.z * 53))


def mason_orrek():
    """The brother: a beard in two plaits, a bald head under a sweat-band, and a maul that is a doorstep on a beam."""
    c, h, a, paint = mason("mason_orrek", 102, 1.08, "#a58f7c", "#6e5b4d", "#cfe6ff")
    c.rod((0, 1.915, 0.062), (0, 1.955, 0.06), 0.122, "#8e3b2a", "Head", sides=14, end=0.117)
    c.blade((0.0, 1.935, -0.06), (0.05, 1.8, -0.13), 0.045, "#8e3b2a", "Head", lift=(0, 0.2, -1), thick=0.01)
    c.blade((-0.01, 1.935, -0.06), (-0.06, 1.77, -0.12), 0.045, "#6f2c20", "Head", lift=(0, 0.2, -1), thick=0.01)
    beard, beard2 = "#5f4a38", "#8f7a62"
    for i in range(15):
        t = (i - 7) / 7
        root = (0.088 * math.sin(t * 1.5), 1.785 - 0.03 * (1 - abs(t)), 0.075 + 0.1 * math.cos(t * 1.4))
        c.blade(root, (root[0] * 0.75, 1.62 + 0.08 * abs(t), root[2] + 0.06), 0.045, beard, "Jaw", lift=(math.sin(t), 0, math.cos(t)), tip_colour=beard2, thick=0.016, blunt=0.3)
    for i in range(6):
        c.bead((0.045 + 0.005 * i, 1.65 - 0.045 * i, 0.235 + 0.004 * i), 0.034 - 0.0025 * i, beard if i % 2 else beard2, "Jaw", True, 1, (1, 1.15, 0.9))
    c.rod((0.071, 1.415, 0.252), (0.073, 1.385, 0.252), 0.026, "#9a9588", "Jaw", True, 7)
    c.blade((0.02, 1.825, 0.18), (0.095, 1.8, 0.16), 0.032, beard, "Head", True, lift=(0, 0.3, 1), thick=0.014, blunt=0.3)
    # A plumb line and a trowel at his belt.
    c.rod((0.2, 1.09, 0.13), (0.215, 0.86, 0.155), 0.006, "#d8ccaa", "LeftUpLeg", sides=4)
    c.spike([(0.215, 0.87, 0.155), (0.216, 0.82, 0.156), (0.217, 0.75, 0.157)], 0.032, "#b98a45", "LeftUpLeg", sides=6)
    c.blade((-0.215, 1.05, 0.11), (-0.235, 0.84, 0.13), 0.1, "#8c8d94", "RightUpLeg", lift=(-1, 0, 0.5), thick=0.01, blunt=0.1)
    # The maul.
    c.holding = True
    at = at_grip(h, 0.09, 0.08)
    wood = lambda p, n: mix(hexa("#6a4c31"), hexa("#4a3322"), 0.5 + 0.5 * math.sin(p.z * 23 + p.x * 40))  # noqa: E731
    c.rod(at(0, -0.5), at(0, 0.98), 0.036, wood, "RightHand", sides=8)
    for z in (-0.5, -0.1, 0.16, 0.56):
        c.rod(at(0, z), at(0, z + 0.05), 0.045, "#4c4a4a", "RightHand", sides=8)
    block(c, at(0, 0.85), (0.15, 0.27, 0.15), stone, "RightHand")
    for y in (-0.17, 0.17):
        block(c, at(y, 0.85), (0.158, 0.024, 0.158), "#4c4a4a", "RightHand")
    c.holding = False
    return c, paint, dict(triangles=3100, voxel=0.019, relax=3)


def mason_ildra():
    """The sister: a kerchief, a braid as thick as a rope, spectacles of rock crystal pushed up, and a chisel like a spear."""
    c, h, a, paint = mason("mason_ildra", 103, 0.92, "#b8a08e", "#86705f", "#ffe9b0", "#8a5046", 0.86, 0.84)
    c.ball((0.082, 1.43, 0.13), (0.09, 0.085, 0.07), ["Chest"], True)
    red, red2 = "#b5832e", "#8c6220"
    c.bead((0, 1.925, 0.035), 0.126, red, "Head", detail=2, squash=(1.0, 0.74, 1.1))
    c.rod((0, 1.915, 0.055), (0, 1.945, 0.05), 0.123, red2, "Head", sides=14, end=0.121)
    for s in (-1, 1):
        c.blade((s * 0.015, 1.9, -0.09), (s * 0.1, 1.79, -0.17), 0.06, red, "Head", lift=(0, 0.3, -1), tip_colour=red2, thick=0.012)
    for s in (-1, 1):  # the crystal spectacles
        c.rod((s * 0.045, 1.962, 0.15), (s * 0.05, 1.972, 0.178), 0.036, "#b98a45", "Head", sides=10)
        c.rod((s * 0.05, 1.971, 0.175), (s * 0.051, 1.974, 0.183), 0.028, "#cfeaf2", "Head", sides=10)
    hair, hair2 = "#8a4b2a", "#b06a3c"
    for i in range(10):  # the braid, over her left shoulder
        t = i / 9
        x, y, z = 0.05 + 0.115 * min(1.0, t * 1.9), 1.84 - 0.46 * t, -0.09 + 0.25 * max(0.0, t - 0.1) ** 0.6
        c.bead((x, y, z), 0.045 - 0.0016 * i, hair if i % 2 else hair2, "Head" if t < 0.25 else "Chest", squash=(1.0, 1.0, 0.95))
    c.rod((0.165, 1.365, 0.155), (0.165, 1.335, 0.158), 0.036, red, "Chest", sides=8)
    for s in (-1, 1):
        for i in range(5):
            c.blade((s * 0.09, 1.9 - 0.01 * i, 0.11 - 0.035 * i), (s * 0.118, 1.74 - 0.02 * i, 0.095 - 0.045 * i), 0.042, hair, "Head", lift=(s, 0, 0.2), tip_colour=hair2, thick=0.01, blunt=0.3)
    # Rolled drawings on her back, chisels in the apron.
    for x, k, col in ((-0.1, 0.0, "#d8ccaa"), (0.0, 0.05, "#cbbd96"), (0.085, -0.02, "#e2d8ba")):
        c.rod((x, 1.22 + k, -0.235), (x - 0.06, 1.74 + k, -0.235), 0.04, col, "Chest", sides=8)
    c.rod((-0.17, 1.42, -0.225), (0.15, 1.46, -0.225), 0.055, "#4a3222", "Chest", sides=6)
    for i, x in enumerate((-0.09, -0.03, 0.03, 0.09)):
        c.rod((x, 1.24, 0.215), (x, 1.36 + 0.02 * (i % 2), 0.222), 0.013, "#8c8d94", "Chest", sides=5)
        c.rod((x, 1.36 + 0.02 * (i % 2), 0.222), (x, 1.4 + 0.02 * (i % 2), 0.224), 0.018, "#6a4c31", "Chest", sides=6)
    c.sheet([[(x, 1.3, 0.23 - abs(x) * 0.12) for x in (-0.13, -0.045, 0.045, 0.13)], [(x, 1.2, 0.226 - abs(x) * 0.12) for x in (-0.13, -0.045, 0.045, 0.13)]], "#4a3222", "Chest", thick=0.01)
    # The great chisel: a bar of steel with a mushroomed head and a broad edge.
    c.holding = True
    at = at_grip(h, 0.08, 0.07)
    steel, bright = "#7c7d84", "#cfd3da"
    c.rod(at(0, -0.9), at(0, 0.85), 0.027, steel, "RightHand", sides=8)
    c.rod(at(0, -0.98), at(0, -0.9), 0.055, "#5a5a60", "RightHand", sides=9, end=0.036)
    for z in (-0.16, -0.06, 0.04, 0.14):
        c.rod(at(0, z), at(0, z + 0.07), 0.034, "#6b4a30", "RightHand", sides=8)
    rows = [(0.8, 0.03, 0.028), (0.98, 0.07, 0.03), (1.16, 0.115, 0.02), (1.27, 0.14, 0.002)]
    verts = [at(sy * w, z, sx * t) for z, w, t in rows for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    faces = [(i * 4 + s, i * 4 + (s + 1) % 4, i * 4 + 4 + (s + 1) % 4, i * 4 + 4 + s) for i in range(3) for s in range(4)] + [(3, 2, 1, 0), (12, 13, 14, 15)]
    z1 = at(0, 1.1)[2]
    c.piece(verts, faces, lambda p, _n: mix(hexa(steel), hexa(bright), (p.z - z1 + 0.06) * 7), "RightHand")
    c.holding = False
    return c, paint, dict(triangles=3000, voxel=0.0185, relax=3)


def broodwarden():
    """The keeper of the eggs: singed robes the colour of embers, a cowl sewn with scales, eggs in a sling, and a crook to turn them."""
    c = Creature("broodwarden", 104)
    biped(c, (0, 0.94, 0), (0, 1.06, 0), (0, 1.24, 0), (0, 1.49, 0.01), (0, 1.56, 0.03), (0, 1.8, 0.04), (0, 1.575, 0.05), (0, 1.535, 0.12),
          (0.17, 1.42, -0.01), (0.24, 1.15, -0.03), (0.265, 0.9, 0.045), (0.265, 0.8, 0.07), (0.085, 0.92, 0), (0.105, 0.5, 0.02), (0.11, 0.08, -0.03), (0.115, 0.02, 0.12))
    c.tube([(0, 0.84, 0, 0.135, 0.105), (0, 0.94, 0.0, 0.145, 0.115), (0, 1.08, 0.005, 0.118, 0.095), (0, 1.25, 0.012, 0.15, 0.118), (0, 1.38, 0.0, 0.158, 0.1), (0, 1.47, 0.0, 0.085, 0.066), (0, 1.56, 0.02, 0.048, 0.05)],
           ["Hips", "Spine", "Chest", "Neck"], sides=16)
    c.ball((0, 1.3, 0.07), (0.125, 0.075, 0.062), ["Chest"])
    h, a = limbs(c, (0.056, 0.05, 0.038, 0.042, 0.029), (0.095, 0.085, 0.055, 0.06, 0.038), 0.038, 0.105)
    c.ball((0, 1.675, 0.035), (0.068, 0.095, 0.082), ["Head"])
    c.tube([(0, 1.61, 0.035, 0.055, 0.038), (0, 1.59, 0.07, 0.046, 0.03), (0, 1.585, 0.1, 0.026, 0.018)], ["Jaw"], sides=12)
    c.tube([(0, 1.69, 0.105, 0.01, 0.012), (0, 1.665, 0.128, 0.014, 0.014), (0, 1.65, 0.122, 0.018, 0.012)], ["Head"], sides=8)
    c.eye((0.031, 1.685, 0.104), 0.0105, "#ffb52e", out=(0.2, 0, 1), slit=True)
    knuckles(c, h, 0.038, "#c9a68c", "#c9a68c")
    robe, robe2, char, gold = "#8c2f1e", "#5c1d17", "#2b1c1a", "#d99a3c"
    # The robe: two lengths of cloth, burnt at the hem; wide sleeves.
    fringe(c, 1.0, 0.132, 0.108, 0.003, 0.9, 0.12, (robe, robe2), "Hips", 20, 0.13, 0.03, 0.012)
    fringe(c, 1.02, 0.14, 0.115, 0.004, 0.58, 0.115, ("#a5452a", robe), "Hips", 16, 0.095, 0.06, 0.012)
    for i in range(20):  # the burnt hem
        t = math.tau * (i + 0.5) / 20
        s, k = math.sin(t), math.cos(t)
        bone = "Hips" if k < -0.35 or abs(s) < 0.12 else ("LeftUpLeg" if s > 0 else "RightUpLeg")
        c.blade((0.252 * s, 0.2, 0.003 + 0.228 * k), (0.266 * s, 0.07 + c.rng.uniform(0, 0.05), 0.003 + 0.242 * k), 0.085, char, bone, lift=(s, 0.2, k), tip_colour="#ff7a2a", thick=0.014, blunt=0.3)
    for i in range(10):
        t = math.tau * i / 10
        u = Vector((math.sin(t), 0.0, math.cos(t)))
        p0, p1 = Vector((0.243, 1.12, -0.022)) + u * 0.045, Vector((0.285, 0.83, 0.02)) + u * 0.1
        c.blade(p0, p1, 0.062, robe, "LeftForeArm", True, lift=tuple(u), tip_colour=gold, thick=0.009, blunt=1.0)
    c.rod((0, 1.0, 0.003), (0, 1.045, 0.004), 0.148, gold, "Hips", sides=16, end=0.142)
    c.blade((0.02, 1.01, 0.118), (0.045, 0.5, 0.235), 0.075, gold, "LeftUpLeg", lift=(0, 0.2, 1), tip_colour=robe2, thick=0.012)
    # The cowl: a hood of cloth, scales laid over it like tiles, a mantle of them on the shoulders.
    ring = []
    for y, rx, rz, z in ((1.47, 0.115, 0.1, 0.0), (1.56, 0.098, 0.105, 0.005), (1.66, 0.1, 0.115, 0.01), (1.75, 0.09, 0.11, 0.012), (1.81, 0.055, 0.075, 0.005), (1.835, 0.01, 0.02, -0.01)):
        ring.append([(rx * math.sin(t), y, z + rz * math.cos(t) * (1.0 if math.cos(t) < 0 else 0.92)) for t in [math.radians(52 + 256 * j / 14) for j in range(15)]])
    c.sheet(ring[::-1], robe2, "Head", thick=0.01)
    c.sheet(ring, char, "Head", thick=0.01)
    scale, scale2 = "#c2522a", "#f0a040"
    for row, (y, r, zr) in enumerate(((1.6, 0.108, 0.12), (1.68, 0.11, 0.13), (1.75, 0.1, 0.122), (1.81, 0.07, 0.09))):
        n = 9 - row
        for i in range(n):
            t = math.radians(66 + 228 * (i + (0.5 if row % 2 else 0.25)) / n)
            s, k = math.sin(t), math.cos(t)
            c.blade((r * s * 0.95, y + 0.035, 0.008 + zr * k * 0.95), (r * s * 1.15, y - 0.05, 0.006 + zr * k * 1.16), 0.07, scale, "Head", lift=(s, 0.35, k), tip_colour=scale2, thick=0.012, blunt=0.35)
    for row, (y, r0, r1, n) in enumerate(((1.49, 0.085, 0.165, 13), (1.44, 0.125, 0.215, 16))):
        for i in range(n):
            t = math.tau * (i + 0.5 * row) / n
            s, k = math.sin(t), math.cos(t)
            c.blade((r0 * s * 1.15, y, 0.0 + r0 * k), (r1 * s * 1.1, y - 0.085, 0.0 + r1 * k * 0.86), 0.085, scale, "Chest", lift=(s, 0.8, k), tip_colour=scale2, thick=0.013, blunt=0.35)
    # Two small horns on the cowl, not her own; an egg in a sling at her hip, warm within.
    c.spike([(0.055, 1.8, 0.05), (0.1, 1.865, 0.03), (0.115, 1.95, -0.02)], 0.02, "#3a2b26", "Head", True, 6, tip="#d8c49a")
    egg = lambda p, n: mix(hexa("#7a2a1a"), hexa("#ffb040"), 0.35 + 0.45 * math.sin(p.x * 70 + 2 * math.sin(p.y * 60)) * math.cos(p.z * 66))  # noqa: E731
    c.bead((-0.145, 0.94, 0.095), 0.075, egg, "Hips", detail=2, squash=(0.9, 1.25, 0.9))
    c.bead((-0.07, 0.9, 0.165), 0.06, egg, "Hips", detail=2, squash=(0.9, 1.25, 0.9))
    sling = [(0.13, 1.44, 0.06), (0.05, 1.3, 0.14), (-0.07, 1.12, 0.14), (-0.13, 1.0, 0.13)]
    c.sheet([[(x + 0.02, y + 0.02, z + 0.012) for x, y, z in sling], [(x - 0.02, y - 0.02, z + 0.012) for x, y, z in sling]], "#4a3222", None, thick=0.012)
    c.bead((-0.115, 0.862, 0.13), 0.1, "#4a3222", "Hips", detail=2, squash=(1.05, 0.42, 0.75))  # (kept clear of her hand: what touches melts together)
    # The crook: black wood, its curl grown round an ember.
    c.holding = True
    at = at_grip(h, 0.044, 0.04)
    for (y0, z0), (y1, z1) in zip(((0.0, -0.88), (0.012, -0.3), (0.0, 0.1), (-0.01, 0.5)), ((0.012, -0.3), (0.0, 0.1), (-0.01, 0.5), (0.0, 0.72))):
        c.rod(at(y0, z0), at(y1, z1), 0.0145, "#33241e", "RightHand", sides=7)
    curl = [(0.13 - 0.13 * math.cos(t), 0.72 + 0.15 * math.sin(t), t) for t in [math.radians(300 * i / 11) for i in range(12)]]
    pts = [(y * (1 - 0.0011 * i * i) + 0.0, z) for i, (y, z, _t) in enumerate(curl)]
    for i, (p, q) in enumerate(zip(pts, pts[1:])):
        c.rod(at(*p), at(*q), 0.0175 - 0.0007 * i, "#33241e", "RightHand", sides=7)
    c.bead(at(0.115, 0.735), 0.05, egg, "RightHand", detail=2, squash=(0.9, 0.9, 1.2))
    for z in (-0.5, 0.2, 0.62):
        c.rod(at(0, z), at(0, z + 0.03), 0.021, gold, "RightHand", sides=7)
    c.holding = False
    skin, shade, r0, r1 = hexa("#c9a68c"), hexa("#8f6a58"), hexa(robe), hexa(robe2)

    def paint(p, n):
        if p.y > 1.5 and abs(p.x) < 0.12:
            if p.z > 0.09 and 1.594 < p.y < 1.612 and abs(p.x) < 0.028:
                return hexa("#6a2a26")
            if p.z > 0.07 and 1.665 < p.y < 1.705:  # soot about the eyes
                return hexa("#3b2622")
            return mix(skin, shade, 0.6 if n.y < -0.3 else 0.0)
        if abs(p.x) > 0.2 and p.y < 0.96 and p.y > 0.7:
            return mix(skin, hexa("#3b2622"), 0.35 if n.y < 0 else 0.0)
        return mix(r0, r1, 0.7 if n.y < -0.2 or n.z < -0.5 else 0.25 * math.sin(p.x * 40) ** 2) if p.y > 0.3 else hexa(char)
    return c, paint, dict(triangles=2600, voxel=0.0135, relax=3)


def old_drake():
    """What a basalt drake comes to in a thousand years: pale as clinker, sagging, its columns broken off short and grown together,
    stone hanging from its jaw like a beard, one horn gone and one as long as a man, and the fire nearly out."""
    c = Creature("old_drake", 105)
    spine_bones(c, (0, 0.62, -0.45), (0, 0.65, -0.05), (0, 0.66, 0.35), (0, 0.7, 0.66), (0, 0.76, 0.84), (0, 0.78, 1.0), (0, 0.72, 1.56),
                ((0, 0.58, -0.78), (0, 0.48, -1.08), (0, 0.4, -1.38), (0, 0.36, -1.66)), (0, 0.36, -1.98))
    leg(c, "Front", "Chest", [(0.3, 0.6, 0.42), (0.44, 0.36, 0.36), (0.45, 0.1, 0.44)], (0.18, 0.165, 0.115, 0.105), 0.2, "#4a453f")
    leg(c, "Hind", "Hips", [(0.28, 0.58, -0.45), (0.41, 0.36, -0.32), (0.41, 0.1, -0.46)], (0.19, 0.185, 0.12, 0.105), 0.2, "#4a453f")
    c.tube([(0, 0.58, -0.8, 0.17, 0.15), (0, 0.6, -0.5, 0.3, 0.24), (0, 0.57, -0.1, 0.38, 0.32), (0, 0.57, 0.28, 0.4, 0.32), (0, 0.63, 0.55, 0.28, 0.25), (0, 0.72, 0.78, 0.18, 0.19), (0, 0.78, 1.0, 0.16, 0.15)],
           ["Hips", "Spine", "Chest"] + NECKS + ["Tail"], sides=18)
    c.tube([(0, 0.6, -0.65, 0.21, 0.18), (0, 0.49, -1.06, 0.14, 0.125), (0, 0.4, -1.38, 0.1, 0.095), (0, 0.36, -1.7, 0.085, 0.08), (0, 0.36, -1.82, 0.07, 0.07)], TAILS, sides=12)
    head(c, (0, 0.79, 1.0), 0.55, 0.195, 0.125, "#ffd9a0", 4, gape=0.2)
    dark, ash, pale, hot = hexa("#4b4742"), hexa("#8d877d"), hexa("#cbc4b6"), hexa("#c4562a")
    crust = lambda p, n: mix(mix(ash, pale, max(0.0, n.y) * 0.9), dark, max(0.0, -n.y) * 0.9 + 0.14 * math.sin(p.x * 50 + p.z * 43))  # noqa: E731

    def stump(x, z, r, tall, bone, lean, base=None):
        y0 = base if base is not None else 0.58 + 0.32 * math.sqrt(max(0.05, 1 - (x / 0.42) ** 2)) - 0.09
        way = Vector((x * 1.0 + c.rng.uniform(-0.12, 0.12), 1.0, lean)).normalized()
        a = Vector((x, y0, z))
        c.rod(a, a + way * (tall + 0.09), r, crust, bone, sides=6, end=r * c.rng.uniform(0.72, 0.95))
    for i in range(10):
        z = 0.6 - i * 0.135
        hump = math.sin(min(1.0, (i + 1.2) / 10.5) * math.pi)
        bone = "Chest" if z > 0.2 else ("Spine" if z > -0.25 else "Hips")
        for k, x in enumerate((0.0, 0.15, -0.15, 0.28, -0.28)):
            if abs(x) > 0.2 and hump < 0.45:
                continue
            stump(x, z + (0.067 if k in (1, 2) else 0) + c.rng.uniform(-0.02, 0.02), 0.085, (0.03 + 0.17 * hump) * (1.0, 0.8, 0.7, 0.45, 0.5)[k] * c.rng.uniform(0.35, 1.5), bone, -0.25)
    # Boulders of clinker that have settled on it, and pillars hanging where its flanks sag.
    for at, size, bone in (((0.13, 0.93, 0.34), (0.16, 0.1, 0.17), "Chest"), ((-0.2, 0.86, -0.02), (0.15, 0.11, 0.19), "Spine"), ((0.12, 0.88, -0.5), (0.15, 0.09, 0.15), "Hips"), ((0.0, 0.66, -0.92), (0.1, 0.07, 0.12), "Tail")):
        c.rock(at, size, crust, bone, points=18, square=0.35)
    for x, z, bone, long in ((0.3, 0.2, "Chest", 0.2), (0.33, 0.05, "Spine", 0.26), (0.32, -0.1, "Spine", 0.2), (0.28, -0.24, "Spine", 0.15), (0.2, 0.5, "Chest", 0.16)):
        c.spike([(x, 0.42, z), (x + 0.01, 0.42 - long * 0.5, z), (x + 0.012, 0.42 - long, z)], 0.045, crust, bone, True, 6)
    for i, (z, y0, bone) in enumerate(((-1.05, 0.58, "Tail"), (-1.25, 0.5, "Tail1"), (-1.45, 0.44, "Tail2"))):
        stump(0.0, z, 0.06 - 0.004 * i, 0.06, bone, -0.4, y0)
    for at, size in (((0, 0.37, -1.88), (0.18, 0.14, 0.17)), ((0.13, 0.41, -1.82), (0.1, 0.1, 0.1)), ((-0.14, 0.36, -1.9), (0.11, 0.1, 0.1)), ((0.0, 0.48, -1.93), (0.09, 0.07, 0.1))):
        c.rock(at, size, crust, "TailTip", points=18, square=0.35)
    # The beard, the brow, the long horn and the lost one.
    for i, (x, z, long) in enumerate(((0.0, 1.43, 0.2), (0.055, 1.38, 0.26), (0.085, 1.28, 0.22), (0.1, 1.18, 0.16), (0.03, 1.3, 0.3))):
        c.spike([(x, 0.7, z), (x, 0.68 - long * 0.5, z - 0.02), (x * 0.9, 0.68 - long, z - 0.05)], 0.03, crust, "Jaw", x > 0, 6)
    c.rock((0, 0.915, 1.15), (0.145, 0.055, 0.16), crust, "Head", points=18, square=0.4)
    c.rock((0.085, 0.895, 1.27), (0.07, 0.035, 0.075), crust, "Head", True, points=14, square=0.4)
    horn = [(0.13, 0.9, 1.04), (0.27, 0.99, 0.93), (0.36, 1.05, 0.72), (0.36, 1.03, 0.5), (0.3, 0.97, 0.34)]
    c.spike(horn, 0.058, "#a39a88", "Head", sides=7, tip=BONE_WHITE)
    c.rod((-0.13, 0.9, 1.04), (-0.2, 0.945, 0.98), 0.056, "#a39a88", "Head", sides=7, end=0.046)
    c.spike([(0.16, 0.8, 1.03), (0.24, 0.78, 0.93), (0.27, 0.74, 0.8)], 0.036, "#a39a88", "Head", True, 6, tip=BONE_WHITE)
    for x, y0, z, bone in ((0.38, 0.68, 0.42, "LeftFrontUpLeg"), (0.45, 0.5, 0.38, "LeftFrontUpLeg"), (0.37, 0.66, -0.42, "LeftHindUpLeg"), (0.44, 0.47, -0.36, "LeftHindUpLeg")):
        c.rock((x, y0, z), (0.08, 0.12, 0.125), crust, bone, True, points=16, square=0.35)
    hide, belly = hexa("#7b756c"), hexa("#a08c78")

    def paint(p, n):
        if p.z > 1.08 and 0.68 < p.y < 0.745 and abs(n.y) > 0.6 and abs(p.x) < 0.145:
            return hexa("#b0451f")
        crack = abs(math.sin(p.x * 11 + 2.0 * math.sin(p.z * 7)) * math.cos(p.z * 6 + p.y * 8)) < 0.022
        if crack and p.y > 0.2 and p.z < 0.95:
            return hot if p.y < 0.55 or p.z > 0.6 else dark  # (the fire is low in it)
        if n.y < -0.5 and p.y < 0.6:
            return belly
        fold = 0.35 if abs(math.sin(p.z * 17 + p.y * 5)) < 0.18 else 0.0
        return mix(mix(hide, pale, max(0.0, n.y) * 0.55), dark, 0.5 if p.y < 0.2 else max(0.0, -n.y) * 0.7 + fold)
    return c, paint, dict(triangles=3400, voxel=0.016, relax=3)


CREATURES = {"kiln_golem": kiln_golem, "mason_orrek": mason_orrek, "mason_ildra": mason_ildra, "broodwarden": broodwarden, "old_drake": old_drake}
