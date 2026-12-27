"""Blocks, arches, turned shafts and carved figures for the dungeon pieces of tools/blender/build_dungeon.py. Runs inside
Blender (bpy).

Everything is in the game's axes and metres (Y up). A piece that stands against a wall has the wall in the plane z = 0 and
reaches toward +z; one that stands free is built round the y axis; one across a doorway spans x, with the room at z > 0.

A face is either stone, which the game colours and textures as the zone's walls are (only its shade is painted here), or has
a colour of its own (iron, wood, bone, gilding). Which one it is travels in the texture coordinate's u: 0 stone, 1 its own.
The shade is worked out at the end from how much of the open air each corner sees (`bake`), so a joint, a niche or the
underside of a moulding is dark without any light to make it so."""
import math
import random

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

from workshop import _curve, hexa, mix, to_blender

FACE, EDGE = 0.86, 1.0  # how light a block's face is, and its worn edge
GLOW = 2.0  # a shade that lights itself: a lantern's glass, an eye, the day above a stair
WALL, FREE, GAP, CEILING = "wall", "free", "gap", "ceiling"
CEILING_Y = 6.0


class Piece:
    """One modelled piece: triangles, each with its paint. `stands` says what is behind, under or over it (for the shade)."""

    def __init__(self, name, stands=WALL, seed=1):
        self.name = name
        self.stands = stands
        self.rng = random.Random(f"{name}{seed}")
        self.tris = []  # (three points, colour: (r, g, b), own)
        self.moves = [Matrix.Identity(4)]

    # ------------------------------------------------------------ placing

    def push(self, at=(0, 0, 0), turn=(0, 0, 0), scale=1.0):
        """What follows is built round `at`, turned by degrees about x, y and z (in that order), until pop()."""
        k = (scale,) * 3 if isinstance(scale, (int, float)) else scale
        m = Matrix.Translation(Vector(at))
        for axis, deg in (("Z", turn[2]), ("Y", turn[1]), ("X", turn[0])):
            m = m @ Matrix.Rotation(math.radians(deg), 4, axis)
        self.moves.append(self.moves[-1] @ m @ Matrix.Diagonal((*k, 1.0)))
        return self

    def pop(self):
        self.moves.pop()

    # ------------------------------------------------------------ faces

    def face(self, pts, colour=None, shade=FACE):
        """A flat polygon, wound anticlockwise as seen from outside. No colour: the zone's stone."""
        m = self.moves[-1]
        pts = [m @ Vector(p) for p in pts]
        if m.determinant() < 0:
            pts.reverse()
        glow = shade >= GLOW
        k = 1.0 if glow else shade * self.rng.uniform(0.95, 1.05)
        rgb = tuple(min(1.0, c * k) for c in (hexa(colour) if colour else (1.0, 1.0, 1.0)))
        for i in range(1, len(pts) - 1):
            if (pts[i] - pts[0]).cross(pts[i + 1] - pts[0]).length > 1e-7:
                self.tris.append(((pts[0], pts[i], pts[i + 1]), rgb, (1.0 if colour else 0.0, 1.0 if glow else 0.0)))

    def hull(self, pts, colour=None, shade=FACE, worn=0.0):
        """The solid round some points. Its small slanting faces (narrower than `worn`) are painted as worn edges."""
        bm = bmesh.new()
        for p in pts:
            bm.verts.new(p)
        out = bmesh.ops.convex_hull(bm, input=bm.verts)
        bmesh.ops.delete(bm, geom=list({v for v in out["geom_interior"] + out["geom_unused"] if isinstance(v, bmesh.types.BMVert)}), context="VERTS")
        bmesh.ops.dissolve_limit(bm, angle_limit=0.02, verts=bm.verts, edges=bm.edges)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        for f in bm.faces:
            thin = worn > 0 and f.calc_area() / max(1e-6, max(e.calc_length() for e in f.edges)) < worn * 1.6
            self.face([v.co.copy() for v in f.verts], colour, EDGE if thin else shade)
        bm.free()

    # ------------------------------------------------------------ blocks

    def box(self, lo, hi, colour=None, bevel=0.0, shade=FACE, chip=0.0):
        """A block. `bevel` cuts its edges; `chip` (0..1) knocks some of its corners in."""
        lo, hi = Vector(lo), Vector(hi)
        size = hi - lo
        b = min(bevel, min(size) * 0.45)
        if b <= 0:
            x0, y0, z0, x1, y1, z1 = *lo, *hi
            for q in ([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], [(x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0)],
                      [(x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1)], [(x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)],
                      [(x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0)], [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)]):
                self.face(q, colour, shade)
            return
        knocked = chip and self.rng.random() < min(1.0, chip * 1.6)
        if self.stands == WALL and lo.z <= 0.0 and not knocked:  # against the wall only its front edges are cut
            (x0, y0, _), (x1, y1, z1) = lo, hi
            front = [(x0 + b, y0 + b, z1), (x1 - b, y0 + b, z1), (x1 - b, y1 - b, z1), (x0 + b, y1 - b, z1)]
            edge = [(x0, y0, z1 - b), (x1, y0, z1 - b), (x1, y1, z1 - b), (x0, y1, z1 - b)]
            back = [(x, y, 0.0) for x, y, _ in edge]
            self.face(front, colour, shade)
            for i in range(4):
                j = (i + 1) % 4
                self.face([edge[i], edge[j], front[j], front[i]], colour, EDGE if colour is None else shade * 1.1)
                self.face([back[i], back[j], edge[j], edge[i]], colour, shade)
            return
        pts = []
        for i in range(8):
            c = Vector((hi.x if i & 1 else lo.x, hi.y if i & 2 else lo.y, hi.z if i & 4 else lo.z))
            into = Vector((-1 if i & 1 else 1, -1 if i & 2 else 1, -1 if i & 4 else 1))
            k = b
            if chip and self.rng.random() < chip:
                k = min(min(size) * 0.45, b * self.rng.uniform(2.0, 4.0))
            for keep in range(3):
                pts.append(Vector([c[a] if a == keep else c[a] + into[a] * k for a in range(3)]))
        self.hull(pts, colour, shade, worn=b * 1.45)

    def slab(self, outline, z0, z1, colour=None, bevel=0.0, shade=FACE, back=True):
        """An outline in x and y (anticlockwise from the front), from z0 to z1, its front edge cut by `bevel`."""
        n = len(outline)
        cx, cy = sum(p[0] for p in outline) / n, sum(p[1] for p in outline) / n
        inner = []
        for i in range(n):
            a, b, c = Vector(outline[i - 1]), Vector(outline[i]), Vector(outline[(i + 1) % n])
            e0, e1 = (b - a).normalized(), (c - b).normalized()
            n0, n1 = Vector((-e0.y, e0.x)), Vector((-e1.y, e1.x))
            m = n0 + n1
            m = m / max(0.4, m.length_squared / 2) if m.length > 1e-6 else n0
            inner.append((b.x + m.x * bevel, b.y + m.y * bevel))
        z = z1 - bevel
        front = [(x, y, z1) for x, y in inner]
        if len(outline) > 4:  # (fanned from its middle, so that a hollow outline that can be seen whole from there is right)
            for i in range(n):
                self.face([(cx, cy, z1), front[i], front[(i + 1) % n]], colour, shade)
        else:
            self.face(front, colour, shade)
        for i in range(n):
            j = (i + 1) % n
            p, q = outline[i], outline[j]
            if bevel > 0:
                self.face([(p[0], p[1], z), (q[0], q[1], z), front[j], front[i]], colour, EDGE)
            self.face([(p[0], p[1], z0), (q[0], q[1], z0), (q[0], q[1], z), (p[0], p[1], z)], colour, shade)
            if back:
                self.face([(cx, cy, z0), (q[0], q[1], z0), (p[0], p[1], z0)], colour, shade)

    def lathe(self, rows, sides=12, colour=None, at=(0, 0), shade=FACE, flute=0.0, turn=0.0, twist=0.0, rough=0.0, cap=True, squash=1.0):
        """Rows of (height, radius) turned round the y axis. `flute` cuts every other side in, `twist` turns it (degrees a
        metre), `rough` shakes each corner."""
        rings = []
        for y, r in rows:
            ring = []
            for s in range(sides):
                k = 1.0 - (flute if s % 2 else 0.0) - rough * self.rng.random()
                a = math.tau * (s + turn) / sides + math.radians(twist) * y
                ring.append(Vector((at[0] + math.cos(a) * r * k, y, at[1] + math.sin(a) * r * k * squash)))
            rings.append(ring)
        for i in range(len(rings) - 1):
            step = abs(rows[i + 1][0] - rows[i][0])
            for s in range(sides):
                q = (s + 1) % sides
                pale = EDGE if step < 0.06 and rough == 0 else shade
                self.face([rings[i][q], rings[i][s], rings[i + 1][s]], colour, pale) if twist or rough or flute else None
                if twist or rough or flute:
                    self.face([rings[i][q], rings[i + 1][s], rings[i + 1][q]], colour, pale)
                else:
                    self.face([rings[i][q], rings[i][s], rings[i + 1][s], rings[i + 1][q]], colour, pale)
        if cap:
            self.face(list(reversed(rings[-1])), colour, shade)
            self.face(rings[0], colour, shade)

    def tube(self, points, colour=None, sides=6, steps=3, shade=FACE, rough=0.0):
        """A limb, root, rope or horn through (x, y, z, radius) points."""
        ring = _curve([tuple(p) for p in points], steps)
        rows, last = [], None
        for i, (x, y, z, r) in enumerate(ring):
            a, b = ring[max(0, i - 1)], ring[min(len(ring) - 1, i + 1)]
            along = Vector((b[0] - a[0], b[1] - a[1], b[2] - a[2])).normalized()
            up = along.cross(Vector((1, 0, 0)) if abs(along.x) < 0.8 else Vector((0, 0, 1))).normalized() if last is None else (last - along * last.dot(along)).normalized()
            last = up
            side = up.cross(along).normalized()
            rows.append([Vector((x, y, z)) + (side * math.cos(math.tau * s / sides) + up * math.sin(math.tau * s / sides)) * max(r, 0.003) * (1 - rough * self.rng.random())
                         for s in range(sides)])
        for i in range(len(rows) - 1):
            for s in range(sides):
                q = (s + 1) % sides
                self.face([rows[i][s], rows[i][q], rows[i + 1][q], rows[i + 1][s]], colour, shade)
        self.face(list(reversed(rows[0])), colour, shade)
        self.face(rows[-1], colour, shade)

    def ball(self, at, r, colour=None, detail=1, shade=FACE):
        r = (r, r, r) if isinstance(r, (int, float)) else r
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=detail, radius=1.0)
        for f in bm.faces:
            self.face([(at[0] + v.co.x * r[0], at[1] + v.co.y * r[1], at[2] + v.co.z * r[2]) for v in f.verts], colour, shade)
        bm.free()

    def stud(self, at, r, high, colour=None, sides=4, shade=FACE):
        """A small point standing out of a face that looks along +z: a rivet, a boss, the end of a bone."""
        r = (r, r) if isinstance(r, (int, float)) else r
        ring = [(at[0] + math.cos(math.tau * (i + 0.5) / sides) * r[0], at[1] + math.sin(math.tau * (i + 0.5) / sides) * r[1], at[2]) for i in range(sides)]
        for i in range(sides):
            self.face([ring[i], ring[(i + 1) % sides], (at[0], at[1], at[2] + high)], colour, shade)

    def rock(self, at, size, colour=None, points=14, square=0.0, shade=FACE):
        pts = []
        for i in range(points):
            y = 1 - 2 * (i + 0.5) / points
            a = i * 2.39996 + self.rng.uniform(-0.4, 0.4)
            r = math.sqrt(1 - y * y)
            d = Vector((r * math.cos(a), y, r * math.sin(a))) * self.rng.uniform(0.86, 1.05)
            if square:
                d = d.lerp(d / max(abs(d.x), abs(d.y), abs(d.z)) * 0.92, square)
            pts.append((at[0] + d.x * size[0], at[1] + d.y * size[1], at[2] + d.z * size[2]))
        self.hull(pts, colour, shade)

    def skull(self, at, size=0.13, colour="#cfc4a6", turn=(0, 0, 0), small=False):
        """A skull that looks along +z. A `small` one has a quarter of the triangles."""
        s = size
        self.push(at, turn)
        if small:
            self.ball((0, s * 0.95, -s * 0.1), (s * 0.8, s * 0.76, s * 0.9), colour, 1)
            self.box((-s * 0.42, 0, s * 0.05), (s * 0.42, s * 0.55, s * 0.72), colour)
            for x in (-0.3, 0.3):
                self.stud((x * s, s * 0.8, s * 0.66), s * 0.24, s * 0.12, "#241d17", 3)
            self.pop()
            return
        self.ball((0, s * 0.95, -s * 0.15), (s * 0.78, s * 0.74, s * 0.92), colour, 1)
        self.box((-s * 0.42, 0, s * 0.05), (s * 0.42, s * 0.55, s * 0.72), colour, s * 0.12)
        for x in (-0.3, 0.3):
            self.ball((x * s, s * 0.78, s * 0.62), (s * 0.2, s * 0.22, s * 0.16), "#241d17", 0)
        self.hull([(-s * 0.08, s * 0.34, s * 0.7), (s * 0.08, s * 0.34, s * 0.7), (0, s * 0.56, s * 0.72), (0, s * 0.4, s * 0.76)], "#241d17")
        self.pop()

    # ------------------------------------------------------------ arches

    def arch(self, half, spring, crown, z0, z1, pointed, band=0.42, stones=13, bevel=0.03, top=None, proud=0.07, chip=0.0, gone=0.0, wide=0.0):
        """Voussoirs over a gap from -half to half that springs at `spring` and crowns at `crown`, and (to `top`) the wall
        over them. `gone`: the share of the stones that have fallen; `wide` splays the band toward the crown."""
        def at(u, out):  # u from -1 to 1 along the curve, `out` metres outside it
            def on(v):
                v = max(-1.0, min(1.0, v))
                if pointed:
                    return Vector((v * half, spring + (crown - spring) * (1 - abs(v)) ** 0.55 * (1 - 0.12 * abs(v)) if abs(v) < 1 else spring))
                a = v * math.pi / 2
                return Vector((math.sin(a) * half, spring + (crown - spring) * math.cos(a)))
            p = on(u)
            d = on(u + 0.02) - on(u - 0.02)
            nrm = Vector((-d.y, d.x)).normalized()
            if abs(u) < 0.03:
                nrm = Vector((0, 1))
            return p + nrm * (out * (1 + wide * (1 - abs(u))))

        cuts = [-1 + 2 * i / stones for i in range(stones + 1)]
        if top is not None:
            for i in range(stones):
                a, b = at(cuts[i], 0), at(cuts[i + 1], 0)
                for z, flip in ((z1, False), (z0, True)):
                    q = [(a.x, a.y, z), (b.x, b.y, z), (b.x, top, z), (a.x, top, z)]
                    self.face(list(reversed(q)) if flip else q)
                self.face([(a.x, a.y, z0), (b.x, b.y, z0), (b.x, b.y, z1), (a.x, a.y, z1)])
        for i in range(stones):
            if stones % 2 and i == stones // 2:
                continue  # (the keystone's place)
            if self.rng.random() < gone:
                continue
            a0, b0 = at(cuts[i] + 0.004, -0.02), at(cuts[i + 1] - 0.004, -0.02)
            a1, b1 = at(cuts[i] + 0.004, band), at(cuts[i + 1] - 0.004, band)
            push = self.rng.uniform(-0.012, 0.012)
            pts = []
            c = (a0 + b0 + a1 + b1) / 4
            for p in (a0, b0, b1, a1):
                into = (c - p).normalized() * bevel * 1.5
                k = bevel * (self.rng.uniform(2, 3.5) if self.rng.random() < chip else 1.0)
                for z, d in ((z1 + proud + push, -1), (z0 - proud - push, 1)):
                    pts.append((p.x, p.y, z + d * k))
                    pts.append((p.x + into.x, p.y + into.y, z))
            self.hull(pts, worn=bevel * 1.5)
        return at(0, 0), at(0, band)

    # ------------------------------------------------------------ carving

    def carve(self, soft, triangles=1500, voxel=0.03, relax=3, colour=None, shade=FACE):
        """A carved figure: soft volumes melted into one skin and cut down to flat facets. `soft`: a list of
        ("tube", [(x, y, z, half width, half depth) ...]) and ("ball", at, r)."""
        me = bpy.data.meshes.new("Carving")
        bm = bmesh.new()
        for kind, *what in soft:
            if kind == "ball":
                at, r = what
                r = (r, r, r) if isinstance(r, (int, float)) else r
                made = bmesh.ops.create_icosphere(bm, subdivisions=3, radius=1.0)["verts"]
                for v in made:
                    v.co = to_blender((at[0] + v.co.x * r[0], at[1] + v.co.y * r[1], at[2] + v.co.z * r[2]))
            else:
                self._soft_tube(bm, what[0])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(me)
        bm.free()
        ob = bpy.data.objects.new("Carving", me)
        bpy.context.scene.collection.objects.link(ob)
        m = ob.modifiers.new("Melt", "REMESH")
        m.mode = "VOXEL"
        m.voxel_size = voxel
        s = ob.modifiers.new("Relax", "SMOOTH")
        s.iterations = relax
        ob.modifiers.new("Tri", "TRIANGULATE")
        dg = bpy.context.evaluated_depsgraph_get()
        count = len(ob.evaluated_get(dg).data.polygons)
        if count > triangles:
            d = ob.modifiers.new("Cut", "DECIMATE")
            d.ratio = triangles / count
            dg = bpy.context.evaluated_depsgraph_get()
        out = ob.evaluated_get(dg).to_mesh()
        for p in out.polygons:
            pts = [out.vertices[i].co for i in p.vertices]
            self.face([(c.x, c.z, -c.y) for c in pts], colour, shade)
        bpy.data.objects.remove(ob)
        bpy.data.meshes.remove(me)

    @staticmethod
    def _soft_tube(bm, points, sides=14, steps=4):
        ring = _curve([tuple(p) for p in points], steps)
        rows, last = [], None
        for i, (x, y, z, rx, rz) in enumerate(ring):
            a, b = ring[max(0, i - 1)], ring[min(len(ring) - 1, i + 1)]
            along = Vector((b[0] - a[0], b[1] - a[1], b[2] - a[2])).normalized()
            # `rx` lies as near to the x axis as the way it runs lets it; a level tube's `rz` stands up.
            side = Vector((1, 0, 0)) - along * along.x
            side = (side if side.length > 0.15 else Vector((0, 0, 1)) - along * along.z).normalized()
            if last and side.dot(last) < 0:
                side = -side
            last = side
            deep = along.cross(side).normalized()
            rows.append([bm.verts.new(to_blender(Vector((x, y, z)) + side * (math.cos(math.tau * s / sides) * max(rx, 0.004))
                                                 + deep * (math.sin(math.tau * s / sides) * max(rz, 0.004)))) for s in range(sides)])
        for i in range(len(rows) - 1):
            for s in range(sides):
                q = (s + 1) % sides
                bm.faces.new((rows[i][s], rows[i][q], rows[i + 1][q], rows[i + 1][s]))
        bm.faces.new(list(reversed(rows[0])))
        bm.faces.new(rows[-1])

    # ------------------------------------------------------------ making it

    def bake(self, rays=20, reach=0.9, dark=0.42):
        """The mesh, each corner shaded by how much of the air within `reach` it sees."""
        verts, faces, keep = [], [], []
        for pts, rgb, own in self.tris:
            n = (pts[1] - pts[0]).cross(pts[2] - pts[0]).normalized()
            if self._hidden(pts, n):
                continue
            keep.append((pts, rgb, own, n))
            verts += pts
            faces.append((len(verts) - 3, len(verts) - 2, len(verts) - 1))
        solid, sf = list(verts), list(faces)
        for quad in self._around():
            i = len(solid)
            solid += [Vector(p) for p in quad]
            sf += [(i, i + 1, i + 2), (i, i + 2, i + 3)]
        tree = BVHTree.FromPolygons(solid, sf)
        fan = []
        for i in range(rays):  # directions over a hemisphere, more of them near its pole
            r, a = math.sqrt((i + 0.5) / rays), i * 2.39996
            fan.append((r * math.cos(a), r * math.sin(a), math.sqrt(1 - r * r)))
        # What is inside another stone is never seen either.
        own_faces = len(faces)

        def buried(pts, n):
            t = n.orthogonal().normalized()
            b = n.cross(t)
            m = max(2, min(24, math.ceil(max((pts[i] - pts[i - 1]).length for i in range(3)) / 0.09)))
            spots = [((i + 0.2) / (m + 0.6), (j + 0.2) / (m + 0.6)) for i in range(m + 1) for j in range(m + 1 - i)]  # all over it
            for u, v in spots:
                p = pts[0] + (pts[1] - pts[0]) * u + (pts[2] - pts[0]) * v
                for x, y, z in fan[::2]:
                    way = t * x + b * y + n * z
                    _co, hit, i, _d = tree.ray_cast(p + n * 0.002, way)
                    if i is None or i >= own_faces or hit.dot(way) <= 0.0:
                        return False
            return True

        keep = [k for k in keep if not buried(k[0], k[3])]
        verts = [p for k in keep for p in k[0]]
        faces = [(i * 3, i * 3 + 1, i * 3 + 2) for i in range(len(keep))]
        me = bpy.data.meshes.new(self.name)
        me.from_pydata([to_blender(v) for v in verts], [], faces)
        colour = me.color_attributes.new("Color", "FLOAT_COLOR", "CORNER")
        uv = me.uv_layers.new(name="Own")
        seen = {}
        for f, (pts, rgb, own, n) in enumerate(keep):
            t = n.orthogonal().normalized()
            b = n.cross(t)
            mid = (pts[0] + pts[1] + pts[2]) / 3
            for c, p in enumerate(pts):
                key = (round(p.x, 3), round(p.y, 3), round(p.z, 3), round(n.x, 1), round(n.y, 1), round(n.z, 1))
                if key not in seen:
                    start = p + (mid - p) * min(0.2, 0.02 / max(1e-6, (mid - p).length)) + n * 0.004
                    lit = 0.0
                    for x, y, z in fan:
                        _co, _n, _i, dist = tree.ray_cast(start, t * x + b * y + n * z, reach)
                        lit += 1.0 if dist is None else (dist / reach) ** 1.5 * 0.8
                    seen[key] = dark + (1 - dark) * (lit / rays) ** 0.8
                k = 1.0 if own[1] else seen[key]
                colour.data[f * 3 + c].color = (rgb[0] * k, rgb[1] * k, rgb[2] * k, 1.0)
                uv.data[f * 3 + c].uv = (own[0], 1.0 - own[1])  # (glTF counts v from the top)
        me.color_attributes.active_color = colour
        me.materials.append(material())
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        return ob, len(keep)

    def _hidden(self, pts, n):
        """A face against the wall, the floor or the ceiling is never seen."""
        if self.stands == WALL and n.z < -0.99 and max(p.z for p in pts) < 0.02:
            return True
        if self.stands != CEILING and n.y < -0.99 and max(p.y for p in pts) < 0.02:
            return True
        return n.y > 0.99 and min(p.y for p in pts) > CEILING_Y - 0.02 and self.stands != "statue"

    def _around(self):
        far = 12.0
        out = []
        if self.stands == WALL:
            out.append([(-far, 0, 0), (far, 0, 0), (far, CEILING_Y, 0), (-far, CEILING_Y, 0)])
        if self.stands in (WALL, FREE, GAP):
            out.append([(-far, 0, far), (far, 0, far), (far, 0, -far), (-far, 0, -far)])
        if self.stands in (WALL, FREE, GAP, CEILING):
            y = CEILING_Y + 0.001
            out.append([(-far, y, -far), (far, y, -far), (far, y, far), (-far, y, far)])
        return out


def material():
    m = bpy.data.materials.get("Stonework")
    if m is None:
        m = bpy.data.materials.new("Stonework")
        m.use_nodes = True
        bsdf = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        bsdf.inputs["Roughness"].default_value = 0.9
        attr = m.node_tree.nodes.new("ShaderNodeVertexColor")
        attr.layer_name = "Color"
        m.node_tree.links.new(attr.outputs["Color"], bsdf.inputs["Base Color"])
    return m


__all__ = ["CEILING", "CEILING_Y", "FREE", "GAP", "Piece", "WALL", "hexa", "mix"]
