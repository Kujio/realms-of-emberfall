"""Model what stands about in the delves (Phase 76) in Blender: a wardstone, the old lamp, the hoard, and the
doors that shut; and the straw dummy of the practice yards (Phase 78). No bones. Clients draw all but the doors by scenes in client/zones/props (tools/world_props.py), and the doors in
client/scripts/world/delve_doors.gd.

  blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_delve_props.py -- [name...]

It writes client/assets/models/emberfall_beasts/<name>.glb. The files are committed: neither a build nor CI needs Blender.
Shapes and paint are original to this project. tools/blender/workshop.py explains the vocabulary and the axes."""
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from workshop import BONE_WHITE, Creature, clear, export, hexa, mix  # noqa: E402

OUT = HERE.parent.parent / "client" / "assets" / "models" / "emberfall_beasts"
IRON, IRON2, BRONZE, GOLD, GOLD2 = "#4d4d54", "#7f8088", "#8a6a36", "#d8a63c", "#f4d67a"
OAK, OAK2, DARK = "#6a472c", "#51351f", "#241a14"


class Thing(Creature):
    """Hard pieces only. Those made by glow() light themselves."""

    def __init__(self, name, seed=1):
        super().__init__(name, seed)
        self.bones = {}
        self.lights = {}  # colour -> pieces

    def glow(self, colour, make):
        """What `make` lays on is lit from within."""
        kept, self.hard = self.hard, []
        make()
        self.lights.setdefault(colour, []).extend(self.hard)
        self.hard = kept

    def box(self, a, b, colour, turn=(0, 0, 0), about=None, bevel=0.0):
        """A block between two corners, turned about `about` (its middle)."""
        a, b = Vector(a), Vector(b)
        about = Vector(about) if about else (a + b) / 2
        rot = Matrix.Rotation(math.radians(turn[2]), 3, "Z") @ Matrix.Rotation(math.radians(turn[1]), 3, "Y") @ Matrix.Rotation(math.radians(turn[0]), 3, "X")
        pts = []
        for sx in (0, 1):
            for sy in (0, 1):
                for sz in (0, 1):
                    p = Vector((b.x if sx else a.x, b.y if sy else a.y, b.z if sz else a.z))
                    into = Vector((-1 if sx else 1, -1 if sy else 1, -1 if sz else 1)) * bevel
                    pts += [p + Vector((into.x, into.y, 0)), p + Vector((into.x, 0, into.z)), p + Vector((0, into.y, into.z))] if bevel else [p]
        self.lump([about + rot @ (p - about) for p in pts], colour)

    def lump(self, pts, colour):
        """The solid round some points."""
        bm = bmesh.new()
        for p in pts:
            bm.verts.new(p)
        out = bmesh.ops.convex_hull(bm, input=bm.verts)
        bmesh.ops.delete(bm, geom=list({v for v in out["geom_interior"] + out["geom_unused"] if isinstance(v, bmesh.types.BMVert)}), context="VERTS")
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.verts.index_update()
        self.piece([v.co.copy() for v in bm.verts], [tuple(v.index for v in f.verts) for f in bm.faces], colour, "")
        bm.free()

    def finish(self):
        made = [self._thing(self.name, self.hard, None)]
        made += [self._thing(f"{self.name}_glow{i}", some, colour) for i, (colour, some) in enumerate(self.lights.items())]
        return made

    def _thing(self, name, pieces, light):
        me = bpy.data.meshes.new(name)
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        bm, weights, colours = bmesh.new(), [], []
        self._lay_on(bm, pieces, weights, colours, lambda _p: [], 0.09 if light is None else 0.0)
        self._finish(bm, ob, [], colours)
        if light:
            m = bpy.data.materials.new(name)
            m.use_nodes = True
            bsdf = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
            bsdf.inputs["Base Color"].default_value = (*hexa(light), 1.0)
            bsdf.inputs["Roughness"].default_value = 0.6
            bsdf.inputs["Emission Color"].default_value = (*hexa(light), 1.0)
            bsdf.inputs["Emission Strength"].default_value = 1.0
            me.materials.clear()
            me.materials.append(m)
        return ob


def delve_ward():
    """A leaning stone taller than a man, chained down, with writing in it that nobody cut."""
    c = Thing("delve_ward", 7)
    stone = lambda p, n: mix(hexa("#4f5560"), hexa("#2c3038"), 0.7 if n.y < 0.1 and p.y < 0.5 else (0.0 if n.y > 0.4 else 0.35))  # noqa: E731
    lean = lambda y: Vector((0.05 * y, y, -0.03 * y))  # noqa: E731
    # Three lengths, a crack of light between them.
    parts = [(0.12, 0.98, 0.42, 0.37, 0.27), (1.03, 1.82, 0.36, 0.3, 0.24), (1.87, 2.72, 0.295, 0.13, 0.17)]
    for k, (y0, y1, r0, r1, deep) in enumerate(parts):
        pts = []
        for y, r in ((y0, r0), (y1, r1)):
            for i in range(7):
                t = math.tau * i / 7 + 0.3 * k
                pts.append(lean(y + c.rng.uniform(-0.05, 0.05)) + Vector((r * math.cos(t) * c.rng.uniform(0.9, 1.06), 0, deep * (r / r0) * math.sin(t) * c.rng.uniform(0.9, 1.08))))
        c.lump(pts, stone)
    c.glow("#4fe0cf", lambda: [c.lump([lean(y) + Vector((x, 0, z)) for y in (y0, y1) for x in (-w, w) for z in (-0.13, 0.13)], "#4fe0cf") for y0, y1, w in ((0.9, 1.1, 0.26), (1.74, 1.95, 0.2))])
    # Writing, front and back: strokes that stand a hair out of the stone.
    signs = [((-0.09, 0.0), (0.0, 0.17)), ((0.0, 0.17), (0.09, 0.0)), ((-0.05, 0.07), (0.05, 0.07)), ((0.0, -0.08), (0.0, 0.17))], \
            [((-0.08, 0.15), (0.08, 0.15)), ((0.08, 0.15), (-0.08, 0.0)), ((-0.08, 0.0), (0.08, 0.0)), ((0.0, 0.0), (0.0, -0.1))], \
            [((-0.06, 0.12), (0.06, -0.06)), ((0.06, 0.12), (-0.06, -0.06))]

    def write():
        for (yy, deep, size), sign in zip(((0.52, 0.262, 1.15), (1.4, 0.226, 1.0), (2.16, 0.148, 0.85)), signs):
            for face in (-1, 1):
                at = lean(yy) + Vector((0, 0, face * deep))
                for (x0, y0), (x1, y1) in sign:
                    c.blade(tuple(at + Vector((x0 * size, y0 * size, 0))), tuple(at + Vector((x1 * size, y1 * size, 0))), 0.034, "#4fe0cf", "", lift=(0, 0, face), thick=0.02, blunt=0.7)
    c.glow("#4fe0cf", write)
    # Rubble round its foot, and two chains run through rings in the floor.
    for i in range(9):
        t = math.tau * i / 9 + c.rng.uniform(-0.2, 0.2)
        r = c.rng.uniform(0.42, 0.62)
        s = c.rng.uniform(0.1, 0.19)
        c.rock((r * math.cos(t), s * 0.55, r * math.sin(t) * 0.85), (s * 1.2, s * 0.8, s), stone, "", turn=(0, c.rng.uniform(0, 90), 0), points=11, square=0.4)
    for sx, sz in ((-1, 1), (1, 1), (-1, -1), (1, -1)):
        a, b = Vector((sx * 0.8, 0.06, sz * 0.62)), lean(1.55) + Vector((sx * 0.27, 0, sz * 0.14))
        n = 13
        for i in range(n):
            t = i / (n - 1)
            p = a.lerp(b, t) - Vector((0, 0.16 * math.sin(math.pi * t), 0))
            q = a.lerp(b, min(1.0, t + 0.075)) - Vector((0, 0.16 * math.sin(math.pi * min(1.0, t + 0.075)), 0))
            c.rod(tuple(p), tuple(q), 0.034 if i % 2 else 0.024, IRON if i % 2 else IRON2, "", sides=5)
        c.rod((a.x, 0.0, a.z), (a.x, 0.1, a.z), 0.085, IRON, "", sides=8, end=0.05)
    for y in (1.5, 1.58):
        p = lean(y)
        for i in range(10):
            t0, t1 = math.tau * i / 10, math.tau * (i + 1) / 10
            c.rod((p.x + 0.335 * math.cos(t0), p.y, p.z + 0.245 * math.sin(t0)), (p.x + 0.335 * math.cos(t1), p.y, p.z + 0.245 * math.sin(t1)), 0.028, (IRON, IRON2)[i % 2], "", sides=5)
    return c


def delve_lamp():
    """A great lantern on three feet, older than the place it stands in."""
    c = Thing("delve_lamp", 8)
    for i in range(3):
        t = math.tau * i / 3 + 0.5
        s, k = math.sin(t), math.cos(t)
        for a, b, r, e in (((0.0, 0.62, 0.0), (0.26 * s, 0.4, 0.26 * k), 0.035, 0.034), ((0.26 * s, 0.4, 0.26 * k), (0.4 * s, 0.1, 0.4 * k), 0.034, 0.03), ((0.4 * s, 0.1, 0.4 * k), (0.5 * s, 0.03, 0.5 * k), 0.036, 0.05)):
            c.rod(a, b, r, IRON, "", sides=6, end=e)
    for y0, y1, r0, r1, col in ((0.5, 0.62, 0.05, 0.09, BRONZE), (0.62, 1.2, 0.045, 0.04, IRON), (0.86, 0.94, 0.07, 0.07, BRONZE), (1.2, 1.28, 0.05, 0.21, BRONZE), (1.28, 1.35, 0.27, 0.27, IRON),
                                (1.99, 2.05, 0.27, 0.27, IRON), (2.05, 2.26, 0.27, 0.07, BRONZE), (2.26, 2.34, 0.045, 0.045, IRON)):
        c.rod((0, y0, 0), (0, y1, 0), r0, col, "", sides=10, end=r1)
    for i in range(6):  # the cage
        t = math.tau * i / 6
        s, k = math.sin(t), math.cos(t)
        c.rod((0.235 * s, 1.34, 0.235 * k), (0.235 * s, 2.0, 0.235 * k), 0.016, IRON, "", sides=5)
        c.spike([(0.25 * s, 2.05, 0.25 * k), (0.31 * s, 2.09, 0.31 * k), (0.33 * s, 2.17, 0.33 * k)], 0.024, BRONZE, "", sides=5)
    for i in range(12):
        a0, a1 = math.tau * i / 12, math.tau * (i + 1) / 12
        c.rod((0.24 * math.sin(a0), 1.67, 0.24 * math.cos(a0)), (0.24 * math.sin(a1), 1.67, 0.24 * math.cos(a1)), 0.012, BRONZE, "", sides=4)
    for i in range(10):  # its handle
        a0, a1 = math.pi * i / 10, math.pi * (i + 1) / 10
        c.rod((0.13 * math.cos(a0), 2.33 + 0.17 * math.sin(a0), 0), (0.13 * math.cos(a1), 2.33 + 0.17 * math.sin(a1), 0), 0.017, IRON2, "", sides=5)
    c.rod((0, 1.35, 0), (0, 1.43, 0), 0.12, IRON2, "", sides=9, end=0.14)
    flame = lambda r, high, turn: [Vector((r * w * math.cos(math.tau * i / 6 + turn), 1.42 + high * y, r * w * math.sin(math.tau * i / 6 + turn))) for y, w in ((0, 0.6), (0.25, 1.0), (0.5, 0.7)) for i in range(6)] + [Vector((0.02, 1.42 + high, 0))]  # noqa: E731
    c.glow("#ff9a34", lambda: c.lump(flame(0.12, 0.5, 0.0), "#ff9a34"))
    c.glow("#ffe08a", lambda: [c.lump([Vector((x * 0.55 + 0.05 * s, 1.42 + (y - 1.42) * 0.8, z * 0.55 + 0.085 * k)) for x, y, z in flame(0.12, 0.5, 0.4)], "#ffe08a") for s, k in ((0.6, 1), (-1, -0.5), (1, -0.6))])
    for i in range(3):  # charms, tied on by whoever tended it
        t = math.tau * i / 3 + 1.4
        x, z = 0.29 * math.sin(t), 0.29 * math.cos(t)
        c.rod((x, 1.31, z), (x, 1.12, z), 0.006, "#8b7a5a", "", sides=4)
        c.bead((x, 1.09, z), 0.034, (BONE_WHITE, "#8e2a20", GOLD)[i], "")
    return c


def delve_hoard():
    """A chest as long as a man, its lid thrown back, and more in it than it ever held."""
    c = Thing("delve_hoard", 9)
    w, d, h = 0.72, 0.42, 0.52
    for i in range(5):  # planks, front and back
        x0, x1 = -w + 2 * w * i / 5, -w + 2 * w * (i + 1) / 5
        for z0, z1 in ((d - 0.06, d), (-d, -d + 0.06)):
            c.box((x0 + 0.004, 0.08, z0), (x1 - 0.004, h, z1), (OAK, OAK2)[i % 2], bevel=0.008)
    for s in (-1, 1):
        for i in range(3):
            z0, z1 = -d + 2 * d * i / 3, -d + 2 * d * (i + 1) / 3
            c.box((min(s * w, s * (w - 0.06)), 0.08, z0 + 0.004), (max(s * w, s * (w - 0.06)), h, z1 - 0.004), (OAK2, OAK)[i % 2], bevel=0.008)
        for z in (-1, 1):
            c.box((s * w - 0.055, 0.0, z * d - 0.055), (s * w + 0.035, h + 0.02, z * d + 0.035), IRON, bevel=0.012)
            c.bead((s * (w + 0.0), 0.05, z * d), 0.075, IRON2, "")
        c.rod((s * (w + 0.05), 0.36, -0.11), (s * (w + 0.05), 0.36, 0.11), 0.02, IRON2, "", sides=6)
        for z in (-0.11, 0.11):
            c.rod((s * w, 0.38, z), (s * (w + 0.06), 0.36, z), 0.024, IRON, "", sides=6)
    c.box((-w, 0.06, -d), (w, 0.12, d), OAK2)
    for y0 in (0.1, h - 0.07):
        for z in (-1, 1):
            c.box((-w - 0.01, y0, z * d - 0.02), (w + 0.01, y0 + 0.07, z * d + 0.02), IRON, bevel=0.008)
    for x in (-0.36, 0.36):
        c.box((x - 0.045, 0.08, d - 0.01), (x + 0.045, h, d + 0.025), IRON, bevel=0.008)
        for y0 in (0.2, 0.34):
            c.bead((x, y0, d + 0.03), 0.018, IRON2, "")
    c.box((-0.1, h - 0.19, d), (0.1, h + 0.0, d + 0.045), BRONZE, bevel=0.014)
    c.bead((0, h - 0.09, d + 0.05), 0.024, "#191512", "", squash=(0.8, 1.3, 0.6))
    # The lid, thrown back: half a barrel of staves on two hinges.
    hinge = Vector((0, h + 0.02, -d))
    tip = Matrix.Rotation(math.radians(-104), 3, "X")
    lid = lambda p: hinge + tip @ Vector(p)  # noqa: E731  (shut, it would run from z = 0 at the hinge to 2d at the lock)
    n = 6
    arc = lambda i, r: (d - r * d * math.cos(math.pi * i / n), r * 0.3 * math.sin(math.pi * i / n))  # noqa: E731
    for i in range(n):
        (z0, y0), (z1, y1) = arc(i, 1.0), arc(i + 1, 1.0)
        (z2, y2), (z3, y3) = arc(i, 0.86), arc(i + 1, 0.86)
        c.lump([lid((x, y, z)) for x in (-w, w) for y, z in ((y0, z0), (y1, z1), (y2, z2), (y3, z3))], (OAK, OAK2)[i % 2])
        for x in (-w, -0.36, 0.36, w):
            (z4, y4), (z5, y5) = arc(i, 1.07), arc(i + 1, 1.07)
            c.lump([lid((x + e, y, z)) for e in (-0.045, 0.045) for y, z in ((y4, z4), (y5, z5), (y0, z0), (y1, z1))], IRON)
    for s in (-1, 1):
        c.lump([lid((s * w - s * e, *arc(i, 0.96)[::-1])) for e in (0.0, 0.05) for i in range(n + 1)], OAK2)
    # What is in it. Coins to the brim and over it, and things among them.
    top = [Vector((w * 0.9 * x, h - 0.08 + 0.2 * (1 - x * x) * (1 - z * z) + c.rng.uniform(-0.02, 0.02), d * 0.86 * z)) for x in (-1, -0.6, -0.2, 0.2, 0.6, 1) for z in (-1, -0.45, 0.2, 1)]
    for i in range(5):
        for j in range(3):
            q = [top[i * 4 + j], top[i * 4 + j + 1], top[(i + 1) * 4 + j + 1], top[(i + 1) * 4 + j]]
            c.piece(q, [(0, 1, 2, 3)], lambda p, _n: mix(hexa("#a87a26"), hexa(GOLD), c.rng.random()), "")
    for i in range(130):
        x, z = c.rng.uniform(-0.62, 0.62), c.rng.uniform(-0.33, 0.35)
        y0 = h - 0.06 + 0.2 * (1 - (x / 0.65) ** 2) * (1 - (z / 0.36) ** 2)
        tilt = Vector((c.rng.uniform(-0.5, 0.5), 1, c.rng.uniform(-0.5, 0.5))).normalized() * 0.012
        c.rod((x, y0, z), tuple(Vector((x, y0, z)) + tilt), 0.036, (GOLD, GOLD2, "#b98a30")[i % 3], "", sides=7)
    for i in range(34):  # and on the floor before it
        t, r = c.rng.uniform(-1.2, 1.2), c.rng.uniform(0.5, 0.95)
        x, z = 0.75 * math.sin(t) * r * 1.2, 0.12 + 0.72 * math.cos(t) * r
        if abs(x) < w + 0.05 and z < d + 0.07:
            continue
        c.rod((x, 0.005, z), (x + c.rng.uniform(-0.004, 0.004), 0.02, z), 0.036, (GOLD, GOLD2)[i % 2], "", sides=7)
    # A crown, a goblet on its side, a sword stood in the heap, and three stones that shine.
    at = Vector((-0.27, h + 0.13, 0.08))
    for i in range(12):
        a0, a1 = math.tau * i / 12, math.tau * (i + 1) / 12
        p, q = at + Vector((0.11 * math.cos(a0), 0, 0.11 * math.sin(a0))), at + Vector((0.11 * math.cos(a1), 0, 0.11 * math.sin(a1)))
        c.rod(tuple(p), tuple(q), 0.021, GOLD2, "", sides=5)
        if i % 2 == 0:
            c.spike([tuple(p), tuple(p + Vector((0, 0.06, 0))), tuple(p + Vector((0, 0.12, 0)))], 0.022, GOLD2, "", sides=4)
    for a, b, r, e in (((0.2, h + 0.13, 0.2), (0.3, h + 0.15, 0.26), 0.055, 0.075), ((0.2, h + 0.13, 0.2), (0.13, h + 0.1, 0.16), 0.016, 0.014), ((0.13, h + 0.1, 0.16), (0.115, h + 0.095, 0.15), 0.05, 0.05)):
        c.rod(a, b, r, "#c9ccd2", "", sides=9, end=e)
    hilt = Vector((0.42, h + 0.52, -0.1))
    c.blade(tuple(hilt), (0.34, h - 0.02, -0.04), 0.075, "#b9bdc6", "", lift=(0, 0.2, 1), thick=0.012, blunt=0.8)
    c.rod((0.345, h + 0.535, -0.1), (0.495, h + 0.505, -0.1), 0.02, BRONZE, "", sides=6)
    c.rod(tuple(hilt), (0.447, h + 0.68, -0.12), 0.018, "#5a2620", "", sides=6)
    c.bead((0.45, h + 0.7, -0.122), 0.03, GOLD2, "")
    for (x, y0, z), col in (((0.02, h + 0.17, 0.16), "#e0483c"), ((-0.08, h + 0.17, -0.12), "#4fb8ff"), ((0.16, h + 0.17, -0.02), "#58e08a")):
        c.glow(col, lambda x=x, y0=y0, z=z, col=col: c.bead((x, y0, z), 0.052, col, "", squash=(1, 0.8, 1)))
    return c


def delve_door():
    """A door that shuts: one leaf of the two, hinged at x = 0 and reaching to x = 3.7 (the other is the same one turned about),
    the same from both sides, and the frame both hang in, for a corridor of 8 m. delve_doors.gd puts them together."""
    leaf = Thing("leaf", 10)
    wide, high, top = 3.68, 4.3, 4.75
    crown = lambda x: high + (top - high) * math.sin(math.pi * 0.5 * min(1.0, x / wide))  # noqa: E731
    n = 7
    for i in range(n):  # planks
        x0, x1 = 0.03 + (wide - 0.05) * i / n, 0.03 + (wide - 0.05) * (i + 1) / n
        gap = 0.012
        leaf.lump([Vector((x, y, z)) for x in (x0 + gap, x1 - gap) for y, z in ((0.05, -0.07), (0.05, 0.07), (crown(x), -0.07), (crown(x), 0.07))], (OAK, OAK2, "#5d3f28")[i % 3])
    leaf.lump([Vector((x, y, z)) for x in (0.04, wide - 0.03) for y in (0.06, high - 0.1) for z in (-0.03, 0.03)], "#1d1712")
    for y in (0.5, 2.2, 3.9):  # straps, their rivets, and the hinges they come from
        leaf.lump([Vector((x, y + s * h, z)) for x, h in ((0.0, 0.15), (3.1, 0.11), (3.5, 0.02)) for s in (-1, 1) for z in (-0.105, 0.105)], IRON)
        leaf.rod((0, y - 0.24, 0), (0, y + 0.24, 0), 0.1, IRON2, "", sides=8)
        for x in (0.35, 0.95, 1.55, 2.15, 2.75):
            for f in (-1, 1):
                leaf.bead((x, y, f * 0.105), 0.045, IRON2, "", squash=(1, 1, 0.6))
    for a, b in (((wide - 0.14, 0.05), (wide, 0.05)), ((0.03, 0.05), (0.2, 0.05))):  # iron down both edges, and along the foot
        leaf.lump([Vector((x, y, z)) for x in (a[0], b[0]) for y in (0.04, crown(b[0]) - 0.02) for z in (-0.095, 0.095)], "#3d3d44")
    leaf.lump([Vector((x, y, z)) for x in (0.03, wide) for y in (0.04, 0.24) for z in (-0.1, 0.1)], "#3d3d44")
    for f in (-1, 1):  # a ring to pull it by
        for i in range(12):
            t0, t1 = math.tau * i / 12, math.tau * (i + 1) / 12
            leaf.rod((3.2 + 0.17 * math.cos(t0), 1.45 + 0.17 * math.sin(t0), f * 0.13), (3.2 + 0.17 * math.cos(t1), 1.45 + 0.17 * math.sin(t1), f * 0.13), 0.026, BRONZE, "", sides=5)
        leaf.bead((3.2, 1.63, f * 0.11), 0.075, BRONZE, "")

    def sign():  # half of a sign that runs over both leaves: a ring about an eye, broken where they meet
        for f in (-1, 1):
            z, mid = f * 0.1, Vector((wide, 3.02, 0))
            for r, w in ((0.62, 0.075), (0.42, 0.04)):
                arc = [math.radians(94 + 172 * i / 10) for i in range(11)]
                for t0, t1 in zip(arc, arc[1:]):
                    leaf.lump([mid + Vector((k * math.cos(t), k * math.sin(t), z + e)) for t in (t0, t1) for k in (r - w * 0.5, r + w * 0.5) for e in (0.0, f * 0.022)], "#4fe0cf")
            leaf.lump([mid + Vector((x, y, z + e)) for x, y in ((-0.02, 0.17), (-0.02, -0.17), (-0.3, 0.0)) for e in (0.0, f * 0.022)], "#4fe0cf")
            for deg in (120, 150, 180, 210, 240):
                t = math.radians(deg)
                out = Vector((math.cos(t), math.sin(t), 0))
                side = Vector((-out.y, out.x, 0)) * 0.035
                leaf.lump([mid + out * 0.7 + side + Vector((0, 0, z)), mid + out * 0.7 - side + Vector((0, 0, z)), mid + out * 0.92 + Vector((0, 0, z)), mid + out * 0.75 + Vector((0, 0, z + f * 0.025))], "#4fe0cf")
    leaf.glow("#4fe0cf", sign)

    frame = Thing("frame", 11)
    stone = lambda p, n: mix(hexa("#5b5a5e"), hexa("#38383e"), 0.6 if n.y < -0.3 or p.y < 0.4 else 0.1 + 0.25 * abs(n.x))  # noqa: E731
    for s in (-1, 1):
        y = 0.0
        while y < 4.8:  # posts of dressed blocks
            tall = min(frame.rng.uniform(0.62, 0.86), 4.8 - y)
            tall = tall if 4.8 - y - tall > 0.3 else 4.8 - y
            into = frame.rng.uniform(0.2, 0.23)
            frame.box((min(s * 4.05, s * (4.0 - into)), y + 0.008, -0.27), (max(s * 4.05, s * (4.0 - into)), y + tall - 0.008, 0.27), stone, bevel=0.025)
            y += tall
    for i in range(6):  # the beam over them, and a grating up to the ceiling
        x0, x1 = -4.05 + 8.1 * i / 6, -4.05 + 8.1 * (i + 1) / 6
        frame.box((x0 + 0.008, 4.78, -0.3), (x1 - 0.008, 5.22, 0.3), stone, bevel=0.03)
    for i in range(17):
        x = -3.84 + 0.48 * i
        frame.rod((x, 5.2, 0), (x, 6.02, 0), 0.035, IRON, "", sides=5)
    frame.rod((-4.0, 5.62, 0), (4.0, 5.62, 0), 0.04, IRON2, "", sides=5)
    return [leaf, frame]


def straw_dummy():
    """A man of sacking and straw on a post, much repaired, with somebody's old pot on his head. He looks along +z."""
    c = Thing("straw_dummy", 11)
    straw, straw2, sack, sack2, cord, red = "#d9b45c", "#b88f3e", "#a98a5c", "#8a6d45", "#5a4630", "#a5382a"
    c.rod((0, 0, 0), (0, 1.72, 0), 0.06, OAK, "", sides=7, end=0.05)
    for i in range(4):  # what keeps the post up
        s, k = math.sin(math.tau * i / 4 + 0.785), math.cos(math.tau * i / 4 + 0.785)
        c.box((-0.045, 0.0, 0.0), (0.045, 0.09, 0.62), (OAK, OAK2)[i % 2], turn=(0, 45 + 90 * i, 0), about=(0, 0.045, 0), bevel=0.012)
        c.rod((0.42 * s, 0.07, 0.42 * k), (0.03 * s, 0.5, 0.03 * k), 0.026, OAK2, "", sides=5)
    c.rod((-0.74, 1.33, 0), (0.74, 1.31, 0), 0.04, OAK2, "", sides=6)
    # The trunk: three stuffed sacks one over another, tied in at the waist.
    for y0, y1, r0, r1, col in ((0.62, 0.92, 0.2, 0.25, sack2), (0.9, 1.2, 0.225, 0.3, sack), (1.18, 1.46, 0.3, 0.17, sack)):
        pts = [Vector((r * math.cos(math.tau * i / 9) * c.rng.uniform(0.94, 1.05), y + c.rng.uniform(-0.015, 0.015), 0.74 * r * math.sin(math.tau * i / 9) * c.rng.uniform(0.94, 1.05)))
               for y, r in ((y0, r0 * 0.96), (y0 + 0.07, r0), (y1 - 0.08, r1), (y1, r1 * 0.88)) for i in range(9)]
        c.lump(pts, col)
    for y, r in ((0.91, 0.228), (1.2, 0.283), (0.66, 0.2)):
        for i in range(12):
            a, b = math.tau * i / 12, math.tau * (i + 1) / 12
            c.rod((r * math.cos(a), y, 0.76 * r * math.sin(a)), (r * math.cos(b), y, 0.76 * r * math.sin(b)), 0.014, cord, "", sides=4)
    # The mark on its chest, painted by hand: a ring, and what one is meant to hit.
    for i in range(14):
        a, b = math.tau * i / 14, math.tau * (i + 1) / 14
        c.rod((0.125 * math.cos(a), 1.12 + 0.125 * math.sin(a), 0.225 - 0.02 * abs(math.cos(a))), (0.125 * math.cos(b), 1.12 + 0.125 * math.sin(b), 0.225 - 0.02 * abs(math.cos(b))), 0.017, red, "", sides=4)
    c.bead((0, 1.12, 0.214), 0.048, red, "", squash=(1, 1, 0.5))
    # Its arms, sleeves of sacking with straw for hands; and straw wherever a seam has gone.
    def tuft(at, way, n, long, wide, thick=0.013):
        at, way = Vector(at), Vector(way).normalized()
        side = way.cross(Vector((0, 0, 1)) if abs(way.z) < 0.8 else Vector((0, 1, 0))).normalized()
        up = way.cross(side)
        for i in range(n):
            t = math.tau * i / n + c.rng.uniform(-0.3, 0.3)
            out = (side * math.cos(t) + up * math.sin(t)) * c.rng.uniform(0.25, 1.0) * wide
            far = way * long * c.rng.uniform(0.7, 1.15)
            c.spike([tuple(at + out * 0.3), tuple(at + out * 0.75 + far * 0.55), tuple(at + out * 1.35 + far + Vector((0, -0.02, 0)))], thick, (straw, straw2, straw)[i % 3], "", sides=4)
    for s in (-1, 1):
        for x0, x1, r0, r1 in ((0.2, 0.44, 0.125, 0.105), (0.42, 0.64, 0.108, 0.088)):
            c.lump([Vector((s * x, 1.32 + r * math.cos(math.tau * i / 8), r * math.sin(math.tau * i / 8))) for x, r in ((x0, r0 * 0.85), (x0 + 0.05, r0), (x1 - 0.05, r1), (x1, r1 * 0.75)) for i in range(8)], (sack, sack2)[x0 > 0.3])
        c.rod((s * 0.43, 1.32, 0), (s * 0.45, 1.32, 0), 0.107, cord, "", sides=9)
        c.rod((s * 0.63, 1.32, 0), (s * 0.65, 1.32, 0), 0.084, cord, "", sides=9)
        tuft((s * 0.62, 1.32, 0), (s, -0.12, 0), 15, 0.2, 0.085)
    tuft((0, 0.68, 0), (0, -1, 0), 26, 0.27, 0.2, 0.016)
    tuft((0.2, 1.0, 0.12), (0.8, 0.1, 0.8), 7, 0.1, 0.04)
    tuft((-0.17, 1.26, -0.17), (-0.5, 0.3, -1), 7, 0.11, 0.04)
    tuft((0, 1.47, 0), (0, -0.4, 1), 9, 0.1, 0.1)
    tuft((0, 1.47, 0), (0, -0.4, -1), 9, 0.1, 0.1)
    # The head: a small sack, its face sewn on; and the pot.
    c.lump([Vector((r * math.cos(math.tau * i / 9), y, 0.95 * r * math.sin(math.tau * i / 9))) for y, r in ((1.48, 0.08), (1.54, 0.135), (1.66, 0.16), (1.78, 0.135), (1.84, 0.08)) for i in range(9)], "#bda376")
    for s in (-1, 1):  # crossed stitches for eyes
        for d in (-1, 1):
            c.rod((s * 0.06 - 0.024 * d, 1.678, 0.151), (s * 0.06 + 0.024 * d, 1.722, 0.145), 0.008, DARK, "", sides=4)
    for i in range(5):  # and a mouth that thinks little of one's swing
        x = -0.06 + 0.03 * i
        c.rod((x - 0.013, 1.598 - 0.01 * abs(i - 2), 0.15), (x + 0.013, 1.602 - 0.01 * abs(i - 2), 0.15), 0.007, DARK, "", sides=4)
        c.rod((x, 1.585 - 0.01 * abs(i - 2), 0.151), (x, 1.617 - 0.01 * abs(i - 2), 0.151), 0.005, DARK, "", sides=4)
    for y0, y1, r0, r1, col in ((1.745, 1.765, 0.235, 0.225, IRON), (1.765, 1.86, 0.17, 0.155, IRON2), (1.86, 1.93, 0.155, 0.07, IRON2), (1.93, 1.945, 0.05, 0.03, IRON)):
        c.rod((0.012, y0, -0.01), (0.024, y1, -0.016), r0, col, "", sides=12, end=r1)
    c.lump([Vector((x, y, z)) for x in (0.1, 0.16) for y, z in ((1.79, 0.1), (1.85, 0.11), (1.82, 0.06))], IRON)  # (its dent)
    return c


THINGS = {"straw_dummy": straw_dummy, "delve_ward": delve_ward, "delve_lamp": delve_lamp, "delve_hoard": delve_hoard, "delve_door": delve_door}


def main():
    names = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    for name, build in THINGS.items():
        if names and name not in names:
            continue
        clear()
        built = build()
        made = [ob for thing in (built if isinstance(built, list) else [built]) for ob in thing.finish()]
        export(OUT / f"{name}.glb", made)
        print(f"[delve props] {name}: {sum(len(ob.data.polygons) for ob in made)} triangles")


if __name__ == "__main__":
    main()
