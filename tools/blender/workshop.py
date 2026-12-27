"""Shapes, paint and bones for the creatures of tools/blender/build_beasts.py. Runs inside Blender (bpy).

Everything is given in the game's axes (glTF's: Y up, the creature faces +Z, its left is +X, metres) and turned to
Blender's only as it is made. A creature is built from soft volumes (tubes and balls), which are melted into one skin and
cut down to a few thousand flat triangles, and hard pieces (claws, horns, eyes, feathers, fins) laid on as they are. The
paint is one colour a face, worked out from where the face is. Bones stand upright and unturned, so that in the file every
one of them rests without a rotation: that is what tools/beast_rig.py poses."""
import math
import random

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.kdtree import KDTree

BONE_WHITE, CLAW = "#d9cfb4", "#2b2521"


def to_blender(p):
    return Vector((p[0], -p[2], p[1]))


def from_blender(p):
    return Vector((p[0], p[2], -p[1]))


def hexa(text):
    """'#rrggbb' as the linear colour glTF stores."""
    out = []
    for i in (1, 3, 5):
        c = int(text[i:i + 2], 16) / 255.0
        out.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
    return tuple(out)


def mix(a, b, k):
    k = min(1.0, max(0.0, k))
    return tuple(x + (y - x) * k for x, y in zip(a, b))


def mirrored(p):
    return (-p[0],) + tuple(p[1:])


def near(p, q):
    return (Vector(p) - Vector(q)).length


def biped(c, hips, spine, chest, neck, head, head_end, jaw, jaw_end, shoulder, elbow, hand, hand_end, hip, knee, ankle, toe):
    c.bone("Hips", "", hips)
    c.bone("Spine", "Hips", spine)
    c.bone("Chest", "Spine", chest)
    c.bone("Neck", "Chest", neck)
    c.bone("Head", "Neck", head, head_end)
    c.bone("Jaw", "Head", jaw, jaw_end)
    c.pair("Arm", "Chest", shoulder)
    c.pair("ForeArm", "Arm", elbow)
    c.pair("Hand", "ForeArm", hand, hand_end)
    c.pair("UpLeg", "Hips", hip)
    c.pair("Leg", "UpLeg", knee)
    c.pair("Foot", "Leg", ankle, toe)


def _curve(points, steps):
    """Catmull-Rom through points of any width, `steps` pieces between each two."""
    pts = [points[0]] + list(points) + [points[-1]]
    out = []
    for i in range(1, len(pts) - 2):
        a, b, c, d = pts[i - 1], pts[i], pts[i + 1], pts[i + 2]
        for s in range(steps):
            t = s / steps
            out.append(tuple(0.5 * (2 * q + (r - p) * t + (2 * p - 5 * q + 4 * r - w) * t * t + (3 * q - p - 3 * r + w) * t ** 3)
                             for p, q, r, w in zip(a, b, c, d)))
    out.append(tuple(points[-1]))
    return out


class Creature:
    def __init__(self, name, seed=1):
        self.name = name
        self.rng = random.Random(seed)
        self.bones = {}      # name -> (parent, joint, end)
        self.soft = []       # (bmesh-ready verts, faces, bones it may follow)
        self.hard = []       # (verts, faces, colour or function, weights: bone name or None for the skin's)
        self.wielded = []    # the same, of what it holds: a mesh of its own ("Weapon"), so that it can be put away
        self.holding = False  # (pieces made while this is set go there)

    # -------------------------------------------------------------- bones

    def bone(self, name, parent, at, end=None):
        self.bones[name] = [parent, Vector(at), Vector(end) if end else None]

    def pair(self, name, parent, at, end=None):
        """A left bone and its mirror image. `parent` may be a pair's name too."""
        for side, flip in (("Left", False), ("Right", True)):
            up = side + parent if ("Left" + parent) in self.bones else parent
            self.bone(side + name, up, mirrored(at) if flip else at, (mirrored(end) if flip else end) if end else None)

    def _segments(self):
        segs = {}
        for n, (_p, at, end) in self.bones.items():
            if end is None:
                kids = [b[1] for m, b in self.bones.items() if b[0] == n]
                end = kids[0] if kids else at + Vector((0, 0.01, 0))
            segs[n] = (at, end)
        return segs

    # -------------------------------------------------------------- soft volumes

    def tube(self, points, bones, both=False, sides=14, steps=4):
        """A swept skin through (x, y, z, half width, half height) points."""
        ring = _curve(points, steps)
        verts, faces = [], []
        last = None
        for i, (x, y, z, rx, ry) in enumerate(ring):
            a, b = ring[max(0, i - 1)], ring[min(len(ring) - 1, i + 1)]
            along = Vector((b[0] - a[0], b[1] - a[1], b[2] - a[2])).normalized()
            hint = Vector((1, 0, 0)) if abs(along.x) < 0.8 else Vector((0, 0, 1))
            up = along.cross(hint).normalized()
            if up.y < 0 or (abs(up.y) < 0.2 and up.z > 0):
                up = -up
            if last and up.dot(last) < 0:  # (never half a turn from one ring to the next: that wrings the tube's neck)
                up = -up
            last = up
            side = up.cross(along).normalized()
            for s in range(sides):
                t = math.tau * s / sides
                verts.append(Vector((x, y, z)) + side * (math.cos(t) * max(rx, 0.002)) + up * (math.sin(t) * max(ry, 0.002)))
        n = len(ring)
        for i in range(n - 1):
            for s in range(sides):
                q = (s + 1) % sides
                faces.append((i * sides + s, i * sides + q, (i + 1) * sides + q, (i + 1) * sides + s))
        faces.append(tuple(reversed(range(sides))))
        faces.append(tuple(range((n - 1) * sides, n * sides)))
        self._soft(verts, faces, bones, both)

    def ball(self, at, r, bones, both=False, turn=(0, 0, 0)):
        rx, ry, rz = (r, r, r) if isinstance(r, (int, float)) else r
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=3, radius=1.0)
        rot = Matrix.Rotation(math.radians(turn[2]), 3, "Z") @ Matrix.Rotation(math.radians(turn[1]), 3, "Y") @ Matrix.Rotation(math.radians(turn[0]), 3, "X")
        verts = [Vector(at) + rot @ Vector((v.co.x * rx, v.co.y * ry, v.co.z * rz)) for v in bm.verts]
        bm.verts.index_update()
        faces = [tuple(v.index for v in f.verts) for f in bm.faces]
        bm.free()
        self._soft(verts, faces, bones, both)

    def _soft(self, verts, faces, bones, both):
        self.soft.append((verts, faces, list(bones)))
        if both:
            swap = [b.replace("Left", "Right") for b in bones]
            self.soft.append(([Vector((-v.x, v.y, v.z)) for v in verts], [tuple(reversed(f)) for f in faces], swap))

    # -------------------------------------------------------------- hard pieces

    def piece(self, verts, faces, colour, bone=None, both=False):
        into = self.wielded if self.holding else self.hard
        into.append(([Vector(v) for v in verts], faces, colour, bone))
        if both:
            into.append(([Vector((-v[0], v[1], v[2])) for v in verts], [tuple(reversed(f)) for f in faces], colour,
                              bone.replace("Left", "Right") if bone else None))

    def spike(self, path, r, colour, bone=None, both=False, sides=5, flat=1.0, tip=None):
        """A tapering horn, claw or tooth along a path of points. `tip` colours its far end."""
        path = [Vector(p) for p in path]
        verts, faces = [], []
        n = len(path)
        for i, p in enumerate(path[:-1]):
            along = (path[i + 1] - path[max(0, i - 1)]).normalized()
            hint = Vector((1, 0, 0)) if abs(along.x) < 0.8 else Vector((0, 1, 0))
            up = along.cross(hint).normalized()
            side = up.cross(along).normalized()
            k = r * (1.0 - i / (n - 1)) ** 0.8
            for s in range(sides):
                t = math.tau * s / sides
                verts.append(p + side * (math.cos(t) * k * flat) + up * (math.sin(t) * k))
        verts.append(path[-1])
        last = len(verts) - 1
        for i in range(n - 2):
            for s in range(sides):
                q = (s + 1) % sides
                faces.append((i * sides + s, i * sides + q, (i + 1) * sides + q, (i + 1) * sides + s))
        top = (n - 2) * sides
        faces += [(top + s, top + (s + 1) % sides, last) for s in range(sides)]
        faces.append(tuple(reversed(range(sides))))
        if tip:
            a, b, base = colour, tip, path[0]
            far = (path[-1] - base).length or 1.0
            paint = lambda p, _n: mix(hexa(a), hexa(b), ((p - base).length / far - 0.45) * 3)  # noqa: E731
            if both:
                self.piece(verts, faces, paint, bone)
                base2 = Vector((-base.x, base.y, base.z))
                self.piece([Vector((-v.x, v.y, v.z)) for v in verts], [tuple(reversed(f)) for f in faces],
                           lambda p, _n: mix(hexa(a), hexa(b), ((p - base2).length / far - 0.45) * 3),
                           bone.replace("Left", "Right") if bone else None)
                return
            colour = paint
        self.piece(verts, faces, colour, bone, both)

    def bead(self, at, r, colour, bone, both=False, detail=1, squash=(1, 1, 1)):
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=detail, radius=r)
        verts = [Vector(at) + Vector((v.co.x * squash[0], v.co.y * squash[1], v.co.z * squash[2])) for v in bm.verts]
        bm.verts.index_update()
        faces = [tuple(v.index for v in f.verts) for f in bm.faces]
        bm.free()
        self.piece(verts, faces, colour, bone, both)

    def rock(self, at, size, colour, bone, both=False, turn=(0, 0, 0), points=16, square=0.0):
        """A boulder: the hull of points strewn over a ball. `square` (0..1) pushes them out toward a block's corners."""
        rot = Matrix.Rotation(math.radians(turn[2]), 3, "Z") @ Matrix.Rotation(math.radians(turn[1]), 3, "Y") @ Matrix.Rotation(math.radians(turn[0]), 3, "X")
        bm = bmesh.new()
        for i in range(points):
            y = 1 - 2 * (i + 0.5) / points
            a = i * 2.39996 + self.rng.uniform(-0.35, 0.35)
            r = math.sqrt(1 - y * y)
            d = Vector((r * math.cos(a), y, r * math.sin(a))) * self.rng.uniform(0.88, 1.06)
            if square:
                most = max(abs(d.x), abs(d.y), abs(d.z))
                d = d.lerp(d / most * 0.92, square)
            bm.verts.new(rot @ Vector((d.x * size[0], d.y * size[1], d.z * size[2])))
        out = bmesh.ops.convex_hull(bm, input=bm.verts)
        bmesh.ops.delete(bm, geom=list({v for v in out["geom_interior"] + out["geom_unused"] if isinstance(v, bmesh.types.BMVert)}), context="VERTS")
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.verts.index_update()
        verts = [Vector(at) + v.co for v in bm.verts]
        faces = [tuple(v.index for v in f.verts) for f in bm.faces]
        bm.free()
        self.piece(verts, faces, colour, bone, both)

    def rod(self, a, b, r, colour, bone, both=False, sides=7, end=None):
        """A shaft, a haft or a band: round, blunt at both ends, `end` thick at its far one."""
        a, b = Vector(a), Vector(b)
        along = (b - a).normalized()
        hint = Vector((1, 0, 0)) if abs(along.x) < 0.8 else Vector((0, 1, 0))
        up = along.cross(hint).normalized()
        side = up.cross(along).normalized()
        verts = [p + side * (math.cos(math.tau * s / sides) * k) + up * (math.sin(math.tau * s / sides) * k)
                 for p, k in ((a, r), (b, r if end is None else end)) for s in range(sides)]
        faces = [(s, (s + 1) % sides, sides + (s + 1) % sides, sides + s) for s in range(sides)]
        faces += [tuple(reversed(range(sides))), tuple(range(sides, 2 * sides))]
        self.piece(verts, faces, colour, bone, both)

    def eye(self, at, r, colour, bone="Head", pupil="#120d0a", out=(1, 0.15, 0.55), slit=False):
        """A pair of eyes: a ball, and a pupil that stands a hair proud of it."""
        self.bead(at, r, colour, bone, True, 2)
        d = Vector(out).normalized()
        p = Vector(at) + d * r * 0.66
        thin = (1, 1.3, 0.45) if abs(d.x) > abs(d.z) else (0.45, 1.3, 1)  # (a slit is thin along the way it does not look)
        self.bead(p, r * 0.5, pupil, bone, True, 1, thin if slit else (1, 1, 1))

    def blade(self, root, tip, width, colour, bone=None, both=False, lift=(0, 1, 0), bend=0.0, thick=0.006, tip_colour=None, blunt=0.35):
        """A feather, leaf or fin ray: a flat blade from root to tip, broadest past its middle."""
        a, b = Vector(root), Vector(tip)
        along = b - a
        up = Vector(lift)
        side = along.cross(up).normalized() * width / 2
        up = side.cross(along).normalized()
        rows = [(0.0, 0.45), (0.35, 0.9), (0.75, 1.0), (1.0, blunt)]
        verts, faces = [], []
        for t, w in rows:
            mid = a + along * t + up * (bend * along.length * math.sin(t * math.pi * 0.5) ** 2)
            verts += [mid - side * w, mid + up * thick, mid + side * w, mid - up * thick]
        for i in range(len(rows) - 1):
            for s in range(4):
                q = (s + 1) % 4
                faces.append((i * 4 + s, i * 4 + q, (i + 1) * 4 + q, (i + 1) * 4 + s))
        faces += [(3, 2, 1, 0), (12, 13, 14, 15)]
        paint = colour
        if tip_colour:
            far = along.length
            c0, c1 = hexa(colour), hexa(tip_colour)

            def shade(p, _n, a=a, flip=False):
                at = Vector((-p.x, p.y, p.z)) if flip else p
                return mix(c0, c1, ((at - a).length / far - 0.5) * 4)
            self.piece(verts, faces, shade, bone)
            if both:
                self.piece([Vector((-v.x, v.y, v.z)) for v in verts], [tuple(reversed(f)) for f in faces],
                           lambda p, n: shade(p, n, flip=True), bone.replace("Left", "Right") if bone else None)
            return
        self.piece(verts, faces, paint, bone, both)

    def sheet(self, rows, colour, bone=None, both=False, thick=0.004):
        """A thin skin between rows of points (a wing's web, a hood, a sail), with a face on each side."""
        rows = [[Vector(p) for p in r] for r in rows]
        n = len(rows[0])
        verts = [p for r in rows for p in r]
        front = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n - 1)]
        normal = (rows[0][1] - rows[0][0]).cross(rows[1][0] - rows[0][0])
        if normal.length < 1e-9:
            normal = (rows[-1][1] - rows[-1][0]).cross(rows[1][0] - rows[0][0])
        off = normal.normalized() * thick
        m = len(verts)
        verts += [v - off for v in verts]
        faces = front + [tuple(m + i for i in reversed(f)) for f in front]
        self.piece(verts, faces, colour, bone, both)

    # -------------------------------------------------------------- making it

    def make(self, paint, triangles=2600, voxel=0.018, melt=True, relax=4, speckle=0.07):
        """The finished mesh and its armature. `paint(point, normal)` gives the skin's colour, linear."""
        segs = self._segments()
        body = self._skin(triangles, voxel, melt, relax)
        me = body.data
        me.validate()
        # Which volume each spot of the skin came from says which bones it may follow.
        spots = [(v, bones) for verts, _f, bones in self.soft for v in verts]
        tree = KDTree(len(spots))
        for i, (v, _b) in enumerate(spots):
            tree.insert(v, i)
        tree.balance()

        def follow(p):
            allowed = set()
            for _co, i, _d in tree.find_n(p, 5):
                allowed.update(spots[i][1])
            rows = []
            for b in sorted(allowed):
                a, e = segs[b]
                d = e - a
                t = min(1.0, max(0.0, (p - a).dot(d) / max(1e-9, d.length_squared)))
                rows.append((((p - (a + d * t)).length + 0.012) ** -4.0, b))
            rows.sort(reverse=True)
            rows = rows[:4]
            total = sum(w for w, _ in rows)
            return [(b, w / total) for w, b in rows if w / total > 0.03]

        bm = bmesh.new()
        bm.from_mesh(me)
        weights = [follow(from_blender(v.co)) for v in bm.verts]
        colours = []
        bm.faces.ensure_lookup_table()
        bmesh.ops.triangulate(bm, faces=bm.faces)
        bm.normal_update()
        for f in bm.faces:
            n = from_blender(f.normal)
            c = paint(from_blender(f.calc_center_median()), n)
            colours.append(self._speck(c, speckle))
        self._lay_on(bm, self.hard, weights, colours, follow, speckle)
        self._finish(bm, body, weights, colours)
        arm = self._armature()
        self._bind(body, arm)
        if self.wielded:
            me2 = bpy.data.meshes.new("Weapon")
            weapon = bpy.data.objects.new("Weapon", me2)
            bpy.context.scene.collection.objects.link(weapon)
            bm, weights, colours = bmesh.new(), [], []
            self._lay_on(bm, self.wielded, weights, colours, follow, speckle)
            self._finish(bm, weapon, weights, colours)
            self._bind(weapon, arm)
        return arm, body

    def _bind(self, ob, arm):
        ob.parent = arm
        ob.modifiers.new("Armature", "ARMATURE").object = arm

    def _lay_on(self, bm, pieces, weights, colours, follow, speckle):
        """Adds hard pieces to a mesh in the making, with what each of their points follows and their faces' colours."""
        for verts, faces, colour, bone in pieces:
            made = [bm.verts.new(to_blender(v)) for v in verts]
            weights += [[(bone, 1.0)] if bone else follow(v) for v in verts]
            for face in faces:
                tris = [(face[0], face[i], face[i + 1]) for i in range(1, len(face) - 1)]
                for t in tris:
                    pts = [verts[i] for i in t]
                    n = (pts[1] - pts[0]).cross(pts[2] - pts[0])
                    if n.length < 1e-12:
                        continue
                    try:
                        bm.faces.new([made[i] for i in t])
                    except ValueError:
                        continue
                    mid = (pts[0] + pts[1] + pts[2]) / 3
                    c = colour(mid, n.normalized()) if callable(colour) else hexa(colour)
                    colours.append(self._speck(c, speckle * 0.6))

    def _finish(self, bm, body, weights, colours):
        me = body.data
        bm.verts.index_update()
        bm.to_mesh(me)
        bm.free()
        layer = me.color_attributes.new("Color", "FLOAT_COLOR", "CORNER")
        for poly in me.polygons:
            poly.use_smooth = False
            for li in poly.loop_indices:
                layer.data[li].color = (*colours[poly.index], 1.0)
        me.color_attributes.active_color = layer
        self._material(me)
        for b in self.bones:
            body.vertex_groups.new(name=b)
        for i, row in enumerate(weights):
            for b, w in row:
                body.vertex_groups[b].add([i], w, "REPLACE")

    def _speck(self, c, much):
        k = 1.0 + (self.rng.random() - 0.5) * 2 * much
        return tuple(min(1.0, max(0.0, x * k)) for x in c)

    def _skin(self, triangles, voxel, melt, relax):
        me = bpy.data.meshes.new(self.name)
        verts, faces = [], []
        for vs, fs, _b in self.soft:
            base = len(verts)
            verts += [to_blender(v) for v in vs]
            faces += [tuple(base + i for i in f) for f in fs]
        me.from_pydata(verts, [], faces)
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        bm = bmesh.new()
        bm.from_mesh(me)
        for part in _islands(bm):
            bmesh.ops.recalc_face_normals(bm, faces=part)
        bm.to_mesh(me)
        bm.free()
        if melt:
            m = ob.modifiers.new("Melt", "REMESH")
            m.mode = "VOXEL"
            m.voxel_size = voxel
            s = ob.modifiers.new("Relax", "SMOOTH")
            s.factor = 0.5
            s.iterations = relax
            _apply(ob)
        t = sum(len(p.vertices) - 2 for p in ob.data.polygons)
        if t > triangles:
            d = ob.modifiers.new("Cut", "DECIMATE")
            d.ratio = triangles / t
            d.use_symmetry = True
            d.symmetry_axis = "X"
            _apply(ob)
        return ob

    def _material(self, me):
        name = self.name.capitalize() + "Hide"
        if name in bpy.data.materials:  # (its weapon is painted the same way)
            me.materials.append(bpy.data.materials[name])
            return
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        tree = m.node_tree
        bsdf = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
        bsdf.inputs["Roughness"].default_value = 0.85
        bsdf.inputs["Metallic"].default_value = 0.0
        attr = tree.nodes.new("ShaderNodeVertexColor")
        attr.layer_name = "Color"
        tree.links.new(attr.outputs["Color"], bsdf.inputs["Base Color"])
        me.materials.append(m)

    def _armature(self):
        data = bpy.data.armatures.new(self.name + "_rig")
        ob = bpy.data.objects.new(self.name + "_rig", data)
        bpy.context.scene.collection.objects.link(ob)
        bpy.context.view_layer.objects.active = ob
        ob.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        for name, (_parent, at, _end) in self.bones.items():
            b = data.edit_bones.new(name)
            b.head = to_blender(at)
            b.tail = b.head + Vector((0, 0, 0.05))
            b.roll = 0.0
        for name, (parent, _at, _end) in self.bones.items():
            if parent:
                data.edit_bones[name].parent = data.edit_bones[parent]
        bpy.ops.object.mode_set(mode="OBJECT")
        return ob


def _islands(bm):
    seen, out = set(), []
    for f in bm.faces:
        if f in seen:
            continue
        part, todo = [], [f]
        seen.add(f)
        while todo:
            g = todo.pop()
            part.append(g)
            for e in g.edges:
                for h in e.link_faces:
                    if h not in seen:
                        seen.add(h)
                        todo.append(h)
        out.append(part)
    return out


def _apply(ob):
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg), depsgraph=dg)
    old = ob.data
    ob.modifiers.clear()
    ob.data = me
    bpy.data.meshes.remove(old)


def clear():
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob)
    for block in (bpy.data.meshes, bpy.data.armatures, bpy.data.actions, bpy.data.materials):
        for x in list(block):
            block.remove(x)


def export(path, objects):
    for ob in bpy.data.objects:
        ob.select_set(ob in objects)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.gltf(filepath=str(path), export_format="GLB", use_selection=True, export_animations=False,
                              export_yup=True, export_skins=True, export_texcoords=False, export_normals=True,
                              export_vertex_color="MATERIAL", export_all_influences=False, export_def_bones=False,
                              export_extras=False, export_apply=False)
