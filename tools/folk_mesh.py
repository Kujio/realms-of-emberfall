"""Reading, reshaping and writing the player models that tools/gen_folk.py makes (Phase 74).

Every Polyfork character has the same 22 bones, and all of them rest unturned. So a body part or a garment can be moved
from one skeleton to another: along a bone it is stretched to the new length, across it by a factor given for that bone,
and where a vertex follows several bones it goes where they agree. All positions are the game's: Y up, metres, the
character faces +Z and its left is +X."""
import json
import struct
from pathlib import Path

import numpy as np

MODELS = Path(__file__).resolve().parent.parent / "client" / "assets" / "models"
KINDS = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDTH = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}
NEXT = {"Hips": "Spine", "Spine": "Spine1", "Spine1": "Spine2", "Spine2": "Neck", "Neck": "Head", "Shoulder": "Arm", "Arm": "ForeArm",
        "ForeArm": "Hand", "UpLeg": "Leg", "Leg": "Foot", "Foot": "ToeBase"}


def side_of(bone):
    for s in ("Left", "Right"):
        if bone.startswith(s):
            return s, bone[len(s):]
    return "", bone


def rgb(text):
    """'#rrggbb' as the linear colour glTF stores."""
    c = np.array([int(text[i:i + 2], 16) / 255.0 for i in (1, 3, 5)])
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def hexa(c):
    c = np.clip(np.asarray(c)[:3], 0, 1)
    s = np.where(c <= 0.0031308, c * 12.92, 1.055 * np.power(np.maximum(c, 1e-9), 1 / 2.4) - 0.055)
    return "#%02x%02x%02x" % tuple(int(round(x * 255)) for x in s)


class Mesh:
    """Triangles of their own: v (n,3,3), each corner's smoothing group, colour of the face, joints and weights."""

    def __init__(self, v, group, col, jo, we):
        self.v, self.group, self.col, self.jo, self.we = v, group, col, jo, we

    def pick(self, keep):
        return Mesh(self.v[keep], self.group[keep], self.col[keep], self.jo[keep], self.we[keep])

    def dye(self, dyes):
        """Each colour of the outfit (as '#rrggbb') for another; one that is not named stays."""
        names = [hexa(c) for c in self.col]
        self.col = np.array([rgb(dyes[n]) if n in dyes else c for n, c in zip(names, self.col)]).reshape(-1, 3)
        return self

    def warp(self, fn):
        self.v = fn(self.v.reshape(-1, 3).copy()).reshape(-1, 3, 3)
        return self


def join(meshes):
    base, groups = 0, []
    for m in meshes:
        groups.append(m.group + base)
        base += int(m.group.max(initial=-1)) + 1
    return Mesh(np.concatenate([m.v for m in meshes]), np.concatenate(groups), np.concatenate([m.col for m in meshes]),
                np.concatenate([m.jo for m in meshes]), np.concatenate([m.we for m in meshes]))


class Source:
    """One model file, taken apart."""

    def __init__(self, path):
        raw = path.read_bytes()
        n = struct.unpack("<I", raw[12:16])[0]
        self.g, self.blob = json.loads(raw[20:20 + n]), raw[28 + n:]
        nodes, skin = self.g["nodes"], self.g["skins"][0]
        self.joints = [nodes[j]["name"] for j in skin["joints"]]
        parent = {c: i for i, x in enumerate(nodes) for c in x.get("children", [])}
        self.at = {}
        for j in skin["joints"]:
            p, k = np.zeros(3), j
            while k is not None:
                p, k = p + np.array(nodes[k].get("translation", [0, 0, 0]), float), parent.get(k)
            self.at[nodes[j]["name"]] = p
        self.meshes = {x["name"].removeprefix("garment-"): self._mesh(x["mesh"]) for x in nodes if "mesh" in x and "skin" in x}

    def read(self, i):
        a = self.g["accessors"][i]
        v = self.g["bufferViews"][a["bufferView"]]
        dt, w = np.dtype(KINDS[a["componentType"]]), WIDTH[a["type"]]
        rows = np.ndarray((a["count"], w), dtype=dt, buffer=self.blob, offset=v.get("byteOffset", 0) + a.get("byteOffset", 0),
                          strides=(v.get("byteStride", 0) or dt.itemsize * w, dt.itemsize))
        return rows.astype(np.float64) / (np.iinfo(dt).max if a.get("normalized") else 1.0)

    def _mesh(self, m):
        out = []
        for p in self.g["meshes"][m]["primitives"]:
            a = p["attributes"]
            pos, nor, col = self.read(a["POSITION"]), self.read(a["NORMAL"]), self.read(a["COLOR_0"])[:, :3]
            jo, we = self.read(a["JOINTS_0"]).astype(int), self.read(a["WEIGHTS_0"])
            tri = self.read(p["indices"]).astype(int).reshape(-1, 3)
            # corners that share a place and a normal are smooth across: they stay so
            _u, group = np.unique(np.round(np.concatenate([pos, nor], axis=1), 3), axis=0, return_inverse=True)
            out.append(Mesh(pos[tri], group.reshape(-1)[tri], col[tri].mean(axis=1), jo[tri], we[tri]))
        return join(out)


def carry(mesh, joints, old, new, across):
    """`mesh` from the skeleton `old` to `new`. `across[bone]` is how much wider it gets: (side to side, front to back) for the
    trunk and legs, (up and down, front to back) for the arms."""
    v, out = mesh.v.reshape(-1, 3), np.zeros((mesh.v.size // 3, 3))
    jo, we = mesh.jo.reshape(-1, 4), mesh.we.reshape(-1, 4)
    for i, bone in enumerate(joints):
        w = np.where(jo == i, we, 0.0).sum(axis=1)
        on = w > 0
        if not on.any():
            continue
        s, short = side_of(bone)
        arm = short in ("Shoulder", "Arm", "ForeArm", "Hand")
        along, a, b = (0, 1, 2) if arm else (1, 0, 2)
        o, t = old[bone], new[bone]
        wide = across.get(short, across.get("all", (1.0, 1.0)))
        d = v[on] - o
        nxt = NEXT.get(short)
        if nxt and short != "Foot":
            do, dt = old[s + nxt] - o, new[s + nxt] - t
            u = d[:, along] / do[along]
            grow = dt[along] / do[along]
            mid_o, mid_t = np.clip(u, 0, 1)[:, None] * do, np.clip(u, 0, 1)[:, None] * dt
        else:  # an end: a hand, a foot, the head
            grow = across.get(short + "_long", (wide[0] + wide[1]) / 2)
            mid_o = mid_t = np.zeros_like(d)
        q = np.zeros_like(d)
        q[:, along] = d[:, along] * grow
        q[:, a] = (d[:, a] - mid_o[:, a]) * wide[0] + mid_t[:, a]
        q[:, b] = (d[:, b] - mid_o[:, b]) * wide[1] + mid_t[:, b]
        out[on] += w[on, None] * (q + t)
    return Mesh((out / we.sum(axis=1)[:, None]).reshape(-1, 3, 3), mesh.group.copy(), mesh.col.copy(), mesh.jo.copy(), mesh.we.copy())


class Shape:
    """New geometry: quads and triangles with a colour each, and a rule for which bones each point follows."""

    def __init__(self, joints, bones):
        self.joints, self.bones, self.v, self.c, self.g, self.n = joints, bones, [], [], [], 0

    def face(self, pts, col, groups=None):
        pts = [np.asarray(p, float) for p in pts]
        if groups is None:
            groups, self.n = list(range(self.n, self.n + 1)) * len(pts), self.n + 1
        for k in range(1, len(pts) - 1):
            t = (0, k, k + 1)
            if np.linalg.norm(np.cross(pts[t[1]] - pts[0], pts[t[2]] - pts[0])) > 1e-9:
                self.v.append([pts[i] for i in t]), self.g.append([groups[i] for i in t]), self.c.append(rgb(col))

    def grid(self, rows, col, closed=False, smooth=True):
        """A sheet through rows of points; `col` may be a function of the row and the place in it."""
        n, base = len(rows[0]), self.n
        if smooth:
            self.n += n * len(rows)
        for i in range(len(rows) - 1):
            for j in range(n if closed else n - 1):
                k = (j + 1) % n
                g = [base + i * n + j, base + i * n + k, base + (i + 1) * n + k, base + (i + 1) * n + j] if smooth else None
                self.face([rows[i][j], rows[i][k], rows[i + 1][k], rows[i + 1][j]], col(i, j) if callable(col) else col, g)

    def tube(self, path, sizes, col, sides=6, up=(0, 0, 1), smooth=True, ends=True):
        """Round a path: `sizes` is a radius or (across, along `up`) at each point; `up` one direction or one for each."""
        path = [np.asarray(p, float) for p in path]
        rows = []
        for i, p in enumerate(path):
            d = path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]
            d = d / np.linalg.norm(d)
            x = np.cross(np.asarray(up[i] if np.ndim(up) == 2 else up, float), d)
            x = x / np.linalg.norm(x) if np.linalg.norm(x) > 1e-6 else np.array([1.0, 0, 0])
            y = np.cross(d, x)
            s = sizes[i] if isinstance(sizes[i], (tuple, list)) else (sizes[i], sizes[i])
            rows.append([p + x * np.cos(t) * s[0] + y * np.sin(t) * s[1] for t in np.arange(sides) * 2 * np.pi / sides])
        self.grid(rows, col, True, smooth)
        if ends:
            first, last = (col(0, 0), col(len(rows) - 2, 0)) if callable(col) else (col, col)
            self.face(rows[0][::-1], first), self.face(rows[-1], last)
        return rows

    def mesh(self):
        v = np.array(self.v)
        jo, we = np.zeros((len(v), 3, 4), int), np.zeros((len(v), 3, 4))
        for a in range(len(v)):
            for b in range(3):
                w = sorted(self.bones(v[a, b]).items(), key=lambda x: -x[1])[:4]
                total = sum(x[1] for x in w)
                for k, (bone, x) in enumerate(w):
                    jo[a, b, k], we[a, b, k] = self.joints.index(bone), x / total
        return Mesh(v, np.array(self.g), np.array(self.c), jo, we)


def write(path, base, at, parts, extra):
    """A model file with `base`'s bones and movements, the bones at `at`, and the meshes `parts` by node name."""
    g, blob, views, accs = base.g, bytearray(), [], []

    def put(rows, kind, ctype, target=None, norm=False, bounds=False):
        while len(blob) % 4:
            blob.append(0)
        data = np.ascontiguousarray(rows.astype(KINDS[ctype]))
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": data.nbytes} | ({"target": target} if target else {}))
        blob.extend(data.tobytes())
        a = {"bufferView": len(views) - 1, "componentType": ctype, "count": len(rows), "type": kind}
        if norm:
            a["normalized"] = True
        if bounds:
            a["min"], a["max"] = [[float(x) for x in np.atleast_1d(f(data.reshape(len(rows), -1), axis=0))] for f in (np.min, np.max)]
        accs.append(a)
        return len(accs) - 1

    joints = base.joints
    old_ids = g["skins"][0]["joints"]
    parent = {c: i for i, x in enumerate(g["nodes"]) for c in x.get("children", [])}
    nodes = [{"name": "AuxScene", "children": [1]}, {"name": path.stem, "children": [2], "extras": extra}, {"name": "body-rig", "children": []}]
    new_id = {j: 3 + k for k, j in enumerate(old_ids)}
    for j, name in zip(old_ids, joints):
        up = parent[j]
        rest = at[name] - (at[g["nodes"][up]["name"]] if up in new_id else 0)
        x = {"name": name, "translation": [round(float(q), 5) for q in rest]}
        kids = [new_id[c] for c in g["nodes"][j].get("children", []) if c in new_id]
        nodes.append(x | ({"children": kids} if kids else {}))
        if up not in new_id:
            nodes[2]["children"].append(new_id[j])
    bind = np.tile(np.eye(4), (len(joints), 1, 1))
    for k, name in enumerate(joints):
        bind[k, 3, :3] = -at[name]
    skin = {"inverseBindMatrices": put(bind.reshape(-1, 16), "MAT4", 5126), "joints": [new_id[j] for j in old_ids], "name": "skin"}
    meshes = []
    for name, m in parts.items():
        cross = np.cross(m.v[:, 1] - m.v[:, 0], m.v[:, 2] - m.v[:, 0])
        total = np.zeros((int(m.group.max()) + 1, 3))
        for k in range(3):
            np.add.at(total, m.group[:, k], cross)
        nor = total[m.group.reshape(-1)]
        nor /= np.maximum(np.linalg.norm(nor, axis=1), 1e-12)[:, None]
        pos = m.v.reshape(-1, 3)
        col = np.repeat(m.col, 3, axis=0)
        col = np.concatenate([np.round(np.clip(col, 0, 1) * 65535), np.full((len(col), 1), 65535)], axis=1)
        jo, we = m.jo.reshape(-1, 4), np.round(m.we.reshape(-1, 4) * 65535)
        we[:, 0] += 65535 - we.sum(axis=1)
        rows = np.concatenate([np.round(pos, 5), np.round(nor, 3), col, jo, we], axis=1)
        _u, first, idx = np.unique(rows, axis=0, return_index=True, return_inverse=True)
        order = np.argsort(first)
        rank = np.empty_like(order)
        rank[order] = np.arange(len(order))
        rows, tri = rows[first[order]], rank[idx.reshape(-1)]
        meshes.append({"name": name, "primitives": [{"mode": 4, "material": 0, "indices": put(tri, "SCALAR", 5123, 34963), "attributes": {
            "POSITION": put(rows[:, :3], "VEC3", 5126, 34962, bounds=True), "NORMAL": put(rows[:, 3:6], "VEC3", 5126, 34962),
            "COLOR_0": put(rows[:, 6:10], "VEC4", 5123, 34962, True), "JOINTS_0": put(rows[:, 10:14], "VEC4", 5121, 34962),
            "WEIGHTS_0": put(rows[:, 14:18], "VEC4", 5123, 34962, True)}}]})
        nodes[2]["children"].append(len(nodes))
        nodes.append({"name": name if name == "body" else "garment-" + name, "mesh": len(meshes) - 1, "skin": 0})
    clips = []
    times = {}
    for a in g["animations"]:
        chans, sams = [], []
        for c in a["channels"]:
            node, way = c["target"]["node"], c["target"]["path"]
            if node not in new_id:
                continue
            s = a["samplers"][c["sampler"]]
            vals = base.read(s["output"])
            name = g["nodes"][node]["name"]
            if way == "translation":  # (only the hips move: as far as these legs are long)
                k = at[name][1] / base.at[name][1]
                vals = at[name] + (vals - base.at[name]) * k
            if s["input"] not in times:
                times[s["input"]] = put(base.read(s["input"]), "SCALAR", 5126, bounds=True)
            sams.append({"input": times[s["input"]], "interpolation": s.get("interpolation", "LINEAR"),
                         "output": put(vals, "VEC4" if vals.shape[1] == 4 else "VEC3", 5126)})
            chans.append({"sampler": len(sams) - 1, "target": {"node": new_id[node], "path": way}})
        clips.append({"name": a["name"], "channels": chans, "samplers": sams})
    while len(blob) % 4:
        blob.append(0)
    doc = {"asset": {"version": "2.0", "generator": "tools/gen_folk.py"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": nodes, "meshes": meshes, "skins": [skin],
           "materials": [{"name": "material_0", "doubleSided": True, "pbrMetallicRoughness": {"baseColorFactor": [1, 1, 1, 1], "metallicFactor": 0.0, "roughnessFactor": 0.85}}],
           "animations": clips, "accessors": accs, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}
    text = json.dumps(doc, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    out = struct.pack("<4sII", b"glTF", 2, 28 + len(text) + len(blob)) + struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(blob), b"BIN\0") + bytes(blob)
    path.write_bytes(out)
    return len(out)
