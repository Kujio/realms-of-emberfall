"""Shapes for the armour pieces of tools/blender/build_armor.py. Runs inside Blender (bpy).

A part is modelled round one socket of unit size (tools/armor_fit.py says where each lies on each body):
- "head":     x -1..1 ear to ear, y -1 the chin, +1 the crown, z +1 the brow, -1 the back of the skull;
- "shoulder": the left one with the arm hanging down: x outward, y up, z ahead; 1 is the round of the shoulder;
- "hand":     the left one held out flat: x along the fingers, y the back of the hand, z the thumb's side;
- "foot":     the left one: x outward, y up (-1 the sole), z ahead (1 the toes);
- "cuff", "shin", "waist": round a tube of radius 1, y 0..1 along it. An angle goes from +x to +z. The cuff runs from the
  forearm to the wrist with +x the back of the arm; the shin from the ankle up, +x outward, +z ahead; the waist from its
  lower edge to its upper, +z ahead;
- "chest", "cloak", "upper", "fore", "thigh": tubes too (Phase 73: armor_body.py says how each runs). Past 0..1 a tube goes straight on;
- "mask": a tube round the face (Phase 75: armor_masks.py).
A face has a palette slot (SLOTS) instead of a colour: the game paints it by the item's tier. How dark each corner lies
(how little of the open air it sees, the body underneath counted in) is worked out here."""
import math

import bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree

SLOTS = ["main", "second", "trim", "strap", "gem", "dark", "soft"]
MAIN, SECOND, TRIM, STRAP, GEM, DARK, SOFT = range(7)
BOX = ("head", "shoulder", "hand", "foot")


def bend(v, p):
    return math.copysign(abs(v) ** (2.0 / p), v)


def rad(a):
    return math.radians(a)


FINE = 128  # set on the slot of a triangle that is left out of what is drawn from afar (client: ArmorMesh.FINE)


class Part:
    def __init__(self, socket):
        self.socket = socket
        self.tris = []  # (three points, slot, shade)
        self.fine = False  # what is made now is too small to see from afar: rims, studs, cords

    # ------------------------------------------------------------ faces

    def face(self, pts, slot, shade=1.0, away=None):
        """A flat polygon. `away`: a point it looks away from (else it is wound anticlockwise from outside)."""
        pts = [Vector(p) for p in pts]
        if away is not None and len(pts) >= 3:
            n = sum(((pts[i] - pts[0]).cross(pts[i + 1] - pts[0]) for i in range(1, len(pts) - 1)), Vector())
            if n.dot(sum(pts, Vector()) / len(pts) - Vector(away)) < 0:
                pts.reverse()
        for i in range(1, len(pts) - 1):
            if (pts[i] - pts[0]).cross(pts[i + 1] - pts[0]).length > 1e-6:
                self.tris.append(((pts[0], pts[i], pts[i + 1]), slot | (FINE if self.fine else 0), shade))

    def grid(self, rows, slot, closed=False, look=None, away=(0, 0, 0), skip=None):
        """A skin through rows of points. look(i, j) -> (slot, shade) paints each field; skip(i, j) leaves it out."""
        for i in range(len(rows) - 1):
            a, b = rows[i], rows[i + 1]
            n = len(a)
            for j in range(n if closed else n - 1):
                k = (j + 1) % n
                if skip and skip(i, j):
                    continue
                s, sh = look(i, j) if look else (slot, 1.0)
                mid = Vector((0, (Vector(a[j]).y + Vector(b[j]).y) / 2, 0)) if away == "axis" else away
                self.face([a[j], a[k], b[k]], s, sh, mid)
                self.face([a[j], b[k], b[j]], s, sh, mid)

    def fan(self, row, tip, slot, closed=False, away=(0, 0, 0), look=None):
        n = len(row)
        for j in range(n if closed else n - 1):
            s, sh = look(j) if look else (slot, 1.0)
            self.face([row[j], row[(j + 1) % n], tip], s, sh, away)

    def hull(self, pts, slot, shade=1.0):
        bm = bmesh.new()
        for p in pts:
            bm.verts.new(p)
        out = bmesh.ops.convex_hull(bm, input=bm.verts)
        bmesh.ops.delete(bm, geom=list({v for v in out["geom_interior"] + out["geom_unused"] if isinstance(v, bmesh.types.BMVert)}), context="VERTS")
        bmesh.ops.dissolve_limit(bm, angle_limit=0.03, verts=bm.verts, edges=bm.edges)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        for f in bm.faces:
            self.face([v.co.copy() for v in f.verts], slot, shade)
        bm.free()

    # ------------------------------------------------------------ lines and points

    def sweep(self, points, slot, sides=4, shade=1.0, loop=False, flat=1.0, ends=True):
        """A cord, a horn, a rim: (x, y, z, radius) points. The last radius may be 0: a tip."""
        pts = [Vector(p[:3]) for p in points]
        rs = [p[3] for p in points]
        n = len(pts)
        rows, up = [], None
        for i in range(n):
            a = pts[(i - 1) % n] if loop or i else pts[0]
            b = pts[(i + 1) % n] if loop or i < n - 1 else pts[-1]
            along = (b - a).normalized()
            if up is None:
                up = along.cross(Vector((0, 1, 0)) if abs(along.y) < 0.8 else Vector((1, 0, 0))).normalized()
            up = (up - along * up.dot(along)).normalized()
            side = along.cross(up)
            rows.append([pts[i] + (up * math.cos(math.tau * (s + 0.5) / sides) + side * math.sin(math.tau * (s + 0.5) / sides) * flat) * max(rs[i], 1e-4)
                         for s in range(sides)])
        for i in range(n if loop else n - 1):
            a, b = rows[i], rows[(i + 1) % n]
            mid = (pts[i] + pts[(i + 1) % n]) / 2
            for s in range(sides):
                q = (s + 1) % sides
                if rs[(i + 1) % n] <= 1e-4:
                    self.face([a[s], a[q], pts[(i + 1) % n]], slot, shade, mid)
                else:
                    self.face([a[s], a[q], b[q], b[s]], slot, shade, mid)
        if ends and not loop:
            self.face(rows[0], slot, shade, pts[1])
            if rs[-1] > 1e-4:
                self.face(rows[-1], slot, shade, pts[-2])

    def rim(self, row, r, slot, loop=False, sides=4, flat=1.0, shade=1.0):
        was, self.fine = self.fine, True
        self.sweep([(*Vector(p), r) for p in row], slot, sides, shade, loop, flat)
        self.fine = was

    def stud(self, at, way, r, high, slot, sides=4, shade=1.1):
        at, way = Vector(at), Vector(way).normalized()
        t = way.orthogonal().normalized()
        b = way.cross(t)
        ring = [at + (t * math.cos(math.tau * i / sides) + b * math.sin(math.tau * i / sides)) * r for i in range(sides)]
        was, self.fine = self.fine, True
        for i in range(sides):
            self.face([ring[i], ring[(i + 1) % sides], at + way * high], slot, shade, at - way)
        self.fine = was

    def gem(self, at, way, r, high=0.6, slot=GEM, sides=6, tall=1.0, set_in=TRIM):
        """A cut stone in its setting, looking along `way`; `tall` stretches it along y."""
        at, way = Vector(at), Vector(way).normalized()
        t = way.cross(Vector((0, 1, 0)) if abs(way.y) < 0.9 else Vector((1, 0, 0))).normalized()
        b = t.cross(way)

        def ring(k, h):
            return [at + (t * math.cos(math.tau * i / sides) + b * math.sin(math.tau * i / sides) * tall) * r * k + way * (r * h) for i in range(sides)]
        if set_in is not None:
            self.grid([ring(1.45, 0.0), ring(1.15, high * 0.55)], set_in, True, away=at - way * r * 4)
        base, table = ring(1.1, high * 0.4), ring(0.55, high)
        for i in range(sides):
            k = (i + 1) % sides
            self.face([base[i], base[k], table[k], table[i]], slot, 0.8 + 0.35 * (i % 2), at - way * r)
        self.face(table, slot, 1.25, at - way * r)

    def blade(self, outline, slot, thick=0.04, way=(0, 0, 1), shade=1.0, ridge=None):
        """A flat shape: a feather, a fin, a tail of cloth; its middle raised to `ridge` (default `thick`)."""
        way = Vector(way).normalized()
        pts = [Vector(p) for p in outline]
        mid = sum(pts, Vector()) / len(pts)
        up = mid + way * (thick if ridge is None else ridge)
        dn = mid - way * (thick if ridge is None else ridge)
        for i in range(len(pts)):
            a, b = pts[i], pts[(i + 1) % len(pts)]
            self.face([a, b, up], slot, shade, dn)
            self.face([a, b, dn], slot, shade, up)

    # ------------------------------------------------------------ round a tube

    def lathe(self, rows, slot, n=12, a0=0.0, a1=360.0, look=None, wave=None):
        """(y, radius) rows turned round the tube from angle a0 to a1. wave(angle, row) adds to the y."""
        full = abs(a1 - a0) >= 359.9
        out = []
        for i, (y, r) in enumerate(rows):
            line = []
            for s in range(n if full else n + 1):
                a = a0 + (a1 - a0) * s / n
                line.append(Vector((math.cos(rad(a)) * r, y + (wave(a, i) if wave else 0.0), math.sin(rad(a)) * r)))
            out.append(line)
        self.grid(out, slot, full, look, "axis")
        return out

    def plate(self, a, wide, y0, y1, r0, r1, slot, tip=0.0, n=3, thick=0.07, trim=None, shade=1.0, taper=1.0):
        """A curved plate on the tube, `wide` degrees about angle a. `tip` draws its y0 edge out to a point; `trim` rims it."""
        def row(y, r, k, tipped):
            return [Vector((math.cos(rad(a + wide * k * (s / n - 0.5))) * r, y - (tipped * (1 - abs(2 * s / n - 1)) if tipped else 0.0),
                            math.sin(rad(a + wide * k * (s / n - 0.5))) * r)) for s in range(n + 1)]
        ym, rm = (y0 + y1) / 2, (r0 + r1) / 2 + thick * 0.35
        rows = [row(y0, r0, taper, tip), row(ym, rm, (1 + taper) / 2, 0), row(y1, r1, 1.0, 0)]
        self.grid(rows, slot, False, lambda i, j: (slot, shade), "axis")
        edge = rows[0] + [r[-1] for r in rows[1:]] + list(reversed(rows[2]))[1:] + [rows[1][0]]
        mid = sum(edge, Vector()) / len(edge)
        inner = [p + (Vector((0, p.y, 0)) - p).normalized() * thick for p in edge]
        for i in range(len(edge)):
            k = (i + 1) % len(edge)
            self.face([edge[i], edge[k], inner[k], inner[i]], slot, shade * 0.9, mid)
        if trim is not None:
            self.rim(rows[0], thick * 0.55, trim, sides=3)

    @staticmethod
    def at(a, y, r):
        """A point of the tube and the way out of it there."""
        d = Vector((math.cos(rad(a)), 0, math.sin(rad(a))))
        return Vector((d.x * r, y, d.z * r)), d

    # ------------------------------------------------------------ round a head

    @staticmethod
    def ring(y, rx, zf, zb, gap=0.0, n=14, p=2.5, dip=0.0):
        """A level line round the head at height y, open by `gap` degrees each side of the face; `dip` lowers its back."""
        out = []
        for s in range(n if gap <= 0 else n + 1):
            a = gap + (360.0 - 2 * gap) * s / n
            c, si = math.cos(rad(a)), math.sin(rad(a))
            z = bend(c, p) * (zf if c > 0 else zb)
            out.append(Vector((bend(si, p) * rx, y - dip * max(0.0, -c), z)))
        return out

    # ------------------------------------------------------------ on a shoulder

    @staticmethod
    def cap(y, rx, rz, span=110.0, n=8, cx=0.0, droop=0.0):
        """A level line round the outside of the shoulder; `droop` lowers its ends (ahead and behind)."""
        return [Vector((cx + math.cos(rad(-span + 2 * span * s / n)) * rx, y - droop * (abs(2 * s / n - 1)) ** 2, math.sin(rad(-span + 2 * span * s / n)) * rz))
                for s in range(n + 1)]

    # ------------------------------------------------------------ making it

    def bake(self, rays=24, reach=0.8, dark=0.45):
        """(points, corners as indices into them, a slot per triangle, a shade 0..255 per corner)."""
        solid, faces = [], []
        for pts, _s, _k in self.tris:
            i = len(solid)
            solid += pts
            faces.append((i, i + 1, i + 2))
        for quad in self._body():
            i = len(solid)
            solid += quad
            faces += [(i, i + 1, i + 2), (i, i + 2, i + 3)]
        tree = BVHTree.FromPolygons(solid, faces)
        fan = []
        for i in range(rays):
            r, a = math.sqrt((i + 0.5) / rays), i * 2.39996
            fan.append((r * math.cos(a), r * math.sin(a), math.sqrt(1 - r * r)))
        where, points, corners, slots, shades = {}, [], [], [], []
        for pts, slot, shade in self.tris:
            n = (pts[1] - pts[0]).cross(pts[2] - pts[0]).normalized()
            t = n.orthogonal().normalized()
            b = n.cross(t)
            mid = (pts[0] + pts[1] + pts[2]) / 3
            slots.append(slot)
            for p in pts:
                key = (round(p.x, 3), round(p.y, 3), round(p.z, 3))
                if key not in where:
                    where[key] = len(points)
                    points.append(key)
                corners.append(where[key])
                k = 1.0
                if slot != GEM:
                    start = p + (mid - p) * 0.15 + n * 0.01
                    lit = 0.0
                    for x, y, z in fan:
                        _c, _n, _i, far = tree.ray_cast(start, t * x + b * y + n * z, reach)
                        lit += 1.0 if far is None else (far / reach) ** 1.5 * 0.8
                    k = dark + (1 - dark) * (lit / rays) ** 0.7
                shades.append(max(0, min(255, round(k * shade * 200))))
        return points, corners, slots, shades

    def _body(self):
        """What the part lies on, a little smaller than the unit, as four-cornered faces."""
        rows = []
        if self.socket in BOX:
            for i in range(9):
                e = math.pi * (i / 8 - 0.5)
                rows.append([Vector((math.cos(e) * math.cos(math.tau * s / 12), math.sin(e), math.cos(e) * math.sin(math.tau * s / 12))) * 0.93 for s in range(12)])
        else:
            for i in range(9):
                rows.append([Vector((math.cos(math.tau * s / 12) * 0.95, -0.8 + 2.6 * i / 8, math.sin(math.tau * s / 12) * 0.95)) for s in range(12)])
        return [[rows[i][s], rows[i][(s + 1) % 12], rows[i + 1][(s + 1) % 12], rows[i + 1][s]] for i in range(8) for s in range(12)]
