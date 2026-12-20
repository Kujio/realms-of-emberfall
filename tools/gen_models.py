#!/usr/bin/env python3
"""Generate the Emberfall Basic starter models: original, rigged, animated low-poly GLB files.

These are our own CC0 placeholder assets (no third-party art). They exist so the client's model
pipeline (glTF loading, animation maps, attachment bones, swappable parts, material tints) runs on
real skinned glTF data until real asset packs are dropped in (see docs/MODELS.md and ASSETS.md).

Output (committed): client/assets/models/emberfall_basic/
  humanoid_female.glb, humanoid_male.glb  skinned humanoid, 10 clips, swappable parts, 8 materials
  quadruped.glb                           skinned four-legged beast, 6 clips
  sword.glb shield.glb mace.glb staff.glb dagger.glb bow.glb   static held items (grip at the origin)
  saddle.glb                              Phase 45: a mount's saddle (the rider's seat at the origin)
  carry_*.glb                             Phase 43: things a camp member carries home in both arms (Phase 47: and a
                                          townsperson about the city: a crate, a keg, parcels, a basket, a pot, a tray)
  ware_*.glb                              Phase 49: a hawker's goods, as they lie on the tray
  saddle_fine.glb stirrup.glb stirrup_fine.glb   Phase 49: a won mount's saddle, and the stirrups

Conventions (same as most glTF packs): Y up, the model faces +Z, 1 unit = 1 metre, feet at y = 0.
The client turns +Z-facing models to its own -Z forward with the model's yaw_offset_deg (180).

Usage: python tools/gen_models.py [--check]   (--check fails if the committed files are stale)
Standard library only. Output is deterministic (byte-identical for the same script).
"""
from __future__ import annotations

import json
import math
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "client" / "assets" / "models" / "emberfall_basic"

# ----------------------------------------------------------------------------- math helpers


def quat_axis(axis: tuple[float, float, float], deg: float) -> tuple[float, float, float, float]:
    h = math.radians(deg) / 2.0
    s = math.sin(h)
    return (axis[0] * s, axis[1] * s, axis[2] * s, math.cos(h))


def quat_mul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def euler(rx: float = 0.0, ry: float = 0.0, rz: float = 0.0):
    """Degrees, applied X then Y then Z (q = qz * qy * qx)."""
    q = quat_axis((1, 0, 0), rx)
    q = quat_mul(quat_axis((0, 1, 0), ry), q)
    q = quat_mul(quat_axis((0, 0, 1), rz), q)
    return tuple(round(v, 6) for v in q)


# ----------------------------------------------------------------------------- glTF writer


class Gltf:
    """Just enough glTF 2.0 for skinned, animated, flat-shaded box meshes."""

    def __init__(self) -> None:
        self.bin = bytearray()
        self.doc: dict = {"asset": {"version": "2.0", "generator": "Emberfall tools/gen_models.py"},
                          "scene": 0, "scenes": [{"nodes": []}], "nodes": [], "meshes": [], "materials": [],
                          "accessors": [], "bufferViews": [], "buffers": []}
        self.material_index: dict[str, int] = {}

    def _view(self, data: bytes, target: int | None = None) -> int:
        while len(self.bin) % 4:
            self.bin.append(0)
        view = {"buffer": 0, "byteOffset": len(self.bin), "byteLength": len(data)}
        if target is not None:
            view["target"] = target
        self.bin.extend(data)
        self.doc["bufferViews"].append(view)
        return len(self.doc["bufferViews"]) - 1

    def accessor(self, values: list, ctype: int, atype: str, target: int | None = None, minmax: bool = False) -> int:
        fmt = {5126: "f", 5123: "H", 5121: "B"}[ctype]
        width = {"SCALAR": 1, "VEC3": 3, "VEC4": 4, "MAT4": 16}[atype]
        flat: list = []
        for v in values:
            flat.extend(v if isinstance(v, (list, tuple)) else [v])
        data = struct.pack("<" + fmt * len(flat), *flat)
        acc = {"bufferView": self._view(data, target), "componentType": ctype, "count": len(values), "type": atype}
        if minmax:
            cols = [[(v if isinstance(v, (list, tuple)) else [v])[i] for v in values] for i in range(width)]
            acc["min"] = [min(c) for c in cols]
            acc["max"] = [max(c) for c in cols]
        self.doc["accessors"].append(acc)
        return len(self.doc["accessors"]) - 1

    def material(self, name: str, rgb: tuple[float, float, float], metallic: float = 0.0, rough: float = 0.85,
                 glow: tuple[float, float, float] | None = None) -> int:
        if name not in self.material_index:
            mat = {"name": name, "pbrMetallicRoughness": {
                "baseColorFactor": [rgb[0], rgb[1], rgb[2], 1.0], "metallicFactor": metallic, "roughnessFactor": rough}}
            if glow is not None:
                mat["emissiveFactor"] = list(glow)
            self.doc["materials"].append(mat)
            self.material_index[name] = len(self.doc["materials"]) - 1
        return self.material_index[name]

    def node(self, node: dict, root: bool = False) -> int:
        self.doc["nodes"].append(node)
        idx = len(self.doc["nodes"]) - 1
        if root:
            self.doc["scenes"][0]["nodes"].append(idx)
        return idx

    def mesh(self, name: str, boxes: list["Box"], joint_index: dict[str, int] | None) -> int:
        """One mesh, one primitive per material. Each box is rigidly bound to one joint."""
        by_mat: dict[str, list[Box]] = {}
        for b in boxes:
            by_mat.setdefault(b.material, []).append(b)
        prims = []
        for mat, group in by_mat.items():
            pos, nrm, jnt, wgt, idx = [], [], [], [], []
            for b in group:
                base = len(pos)
                p, n, i = b.geometry()
                pos += p
                nrm += n
                idx += [base + k for k in i]
                if joint_index is not None:
                    j = joint_index[b.joint]
                    jnt += [(j, 0, 0, 0)] * len(p)
                    wgt += [(1.0, 0.0, 0.0, 0.0)] * len(p)
            attrs = {"POSITION": self.accessor(pos, 5126, "VEC3", 34962, minmax=True),
                     "NORMAL": self.accessor(nrm, 5126, "VEC3", 34962)}
            if joint_index is not None:
                attrs["JOINTS_0"] = self.accessor(jnt, 5123, "VEC4", 34962)
                attrs["WEIGHTS_0"] = self.accessor(wgt, 5126, "VEC4", 34962)
            prims.append({"attributes": attrs, "indices": self.accessor(idx, 5123, "SCALAR", 34963),
                          "material": self.material_index[mat]})
        self.doc["meshes"].append({"name": name, "primitives": prims})
        return len(self.doc["meshes"]) - 1

    def glb(self) -> bytes:
        while len(self.bin) % 4:
            self.bin.append(0)
        self.doc["buffers"] = [{"byteLength": len(self.bin)}]
        js = json.dumps(self.doc, separators=(",", ":"), sort_keys=True).encode()
        js += b" " * ((4 - len(js) % 4) % 4)
        total = 12 + 8 + len(js) + 8 + len(self.bin)
        return (struct.pack("<III", 0x46546C67, 2, total) + struct.pack("<II", len(js), 0x4E4F534A) + js
                + struct.pack("<II", len(self.bin), 0x004E4942) + bytes(self.bin))


class Box:
    """An axis-aligned box in rest-pose world space, optionally tapered, bound to one joint."""

    def __init__(self, joint: str, center, size, material: str, taper: float = 1.0) -> None:
        self.joint, self.center, self.size, self.material, self.taper = joint, center, size, material, taper

    def geometry(self):
        cx, cy, cz = self.center
        hx, hy, hz = (s / 2.0 for s in self.size)
        t = self.taper  # scales the top (+Y) face in X and Z

        def corner(sx, sy, sz):
            k = t if sy > 0 else 1.0
            return (round(cx + sx * hx * k, 5), round(cy + sy * hy, 5), round(cz + sz * hz * k, 5))

        faces = [((1, 0, 0), [(1, -1, -1), (1, 1, -1), (1, 1, 1), (1, -1, 1)]),
                 ((-1, 0, 0), [(-1, -1, 1), (-1, 1, 1), (-1, 1, -1), (-1, -1, -1)]),
                 ((0, 1, 0), [(-1, 1, -1), (-1, 1, 1), (1, 1, 1), (1, 1, -1)]),
                 ((0, -1, 0), [(-1, -1, 1), (-1, -1, -1), (1, -1, -1), (1, -1, 1)]),
                 ((0, 0, 1), [(1, -1, 1), (1, 1, 1), (-1, 1, 1), (-1, -1, 1)]),
                 ((0, 0, -1), [(-1, -1, -1), (-1, 1, -1), (1, 1, -1), (1, -1, -1)])]
        pos, nrm, idx = [], [], []
        for n, quad in faces:
            base = len(pos)
            pts = [corner(*q) for q in quad]
            # Use the true face normal (tapered sides lean in).
            ax, ay, az = (pts[1][i] - pts[0][i] for i in range(3))
            bx, by, bz = (pts[3][i] - pts[0][i] for i in range(3))
            fx, fy, fz = ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx
            ln = math.sqrt(fx * fx + fy * fy + fz * fz) or 1.0
            fn = (fx / ln, fy / ln, fz / ln)
            if fn[0] * n[0] + fn[1] * n[1] + fn[2] * n[2] < 0:
                fn = (-fn[0], -fn[1], -fn[2])
            pos += pts
            nrm += [tuple(round(v, 5) for v in fn)] * 4
            # Counter-clockwise seen from outside.
            idx += [base, base + 2, base + 1, base, base + 3, base + 2] if _cw(pts, fn) else \
                   [base, base + 1, base + 2, base, base + 2, base + 3]
        return pos, nrm, idx


def _cw(pts, n) -> bool:
    ax, ay, az = (pts[1][i] - pts[0][i] for i in range(3))
    bx, by, bz = (pts[2][i] - pts[0][i] for i in range(3))
    cx, cy, cz = ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx
    return cx * n[0] + cy * n[1] + cz * n[2] < 0


# ----------------------------------------------------------------------------- rigged models


class Rig:
    def __init__(self, joints: list[tuple[str, str | None, tuple[float, float, float]]]) -> None:
        self.joints = joints  # (name, parent, rest head position in model space)
        self.head = {n: p for n, _, p in joints}
        self.parent = {n: par for n, par, _ in joints}

    def local(self, name: str) -> tuple[float, float, float]:
        par = self.parent[name]
        h = self.head[name]
        if par is None:
            return h
        ph = self.head[par]
        return tuple(round(h[i] - ph[i], 5) for i in range(3))


def build_rigged(rig: Rig, parts: dict[str, list[Box]], materials: dict[str, tuple], clips: dict, fps: int = 12) -> bytes:
    g = Gltf()
    for name, spec in materials.items():
        g.material(name, *spec)
    arm = g.node({"name": "Armature", "children": []}, root=True)
    jnode: dict[str, int] = {}
    for name, parent, _ in rig.joints:
        jnode[name] = g.node({"name": name, "translation": list(rig.local(name))})
    for name, parent, _ in rig.joints:
        if parent is None:
            g.doc["nodes"][arm]["children"].append(jnode[name])
        else:
            g.doc["nodes"][jnode[parent]].setdefault("children", []).append(jnode[name])
    joint_order = [n for n, _, _ in rig.joints]
    joint_index = {n: i for i, n in enumerate(joint_order)}
    ibm = []
    for n in joint_order:
        x, y, z = rig.head[n]
        ibm.append([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -x, -y, -z, 1])  # column-major inverse translation
    g.doc["skins"] = [{"name": "Skin", "joints": [jnode[n] for n in joint_order],
                       "inverseBindMatrices": g.accessor(ibm, 5126, "MAT4"), "skeleton": jnode[joint_order[0]]}]
    for part, boxes in parts.items():
        m = g.mesh(part, boxes, joint_index)
        g.doc["nodes"][arm]["children"].append(g.node({"name": part, "mesh": m, "skin": 0}))

    # Joints any clip moves get a translation channel in every clip, so blending from (say) a lunge
    # into a death never leaves a stale offset behind.
    moved = {n for n in joint_order if rig.parent[n] is None or n == "hips"}
    for duration, pose_fn in clips.values():
        for i in range(9):
            moved |= {n for n, v in pose_fn(i / 8).items() if "t" in v}
    anims = []
    for clip, (duration, pose_fn) in clips.items():
        frames = max(2, int(round(duration * fps)) + 1)
        times = [round(duration * i / (frames - 1), 5) for i in range(frames)]
        poses = [pose_fn(i / (frames - 1)) for i in range(frames)]
        t_acc = g.accessor(times, 5126, "SCALAR", minmax=True)
        samplers, channels = [], []
        for n in joint_order:
            rots = [p.get(n, {}).get("r", (0.0, 0.0, 0.0)) for p in poses]
            samplers.append({"input": t_acc, "output": g.accessor([euler(*r) for r in rots], 5126, "VEC4"),
                             "interpolation": "LINEAR"})
            channels.append({"sampler": len(samplers) - 1, "target": {"node": jnode[n], "path": "rotation"}})
            if n in moved:
                base = rig.local(n)
                tr = []
                for p in poses:
                    off = p.get(n, {}).get("t", (0.0, 0.0, 0.0))
                    tr.append(tuple(round(base[i] + off[i], 5) for i in range(3)))
                samplers.append({"input": t_acc, "output": g.accessor(tr, 5126, "VEC3"), "interpolation": "LINEAR"})
                channels.append({"sampler": len(samplers) - 1, "target": {"node": jnode[n], "path": "translation"}})
        anims.append({"name": clip, "samplers": samplers, "channels": channels})
    g.doc["animations"] = anims
    return g.glb()


def build_static(name: str, boxes: list[Box], materials: dict[str, tuple]) -> bytes:
    g = Gltf()
    for mname, spec in materials.items():
        g.material(mname, *spec)
    m = g.mesh(name, boxes, None)
    g.node({"name": name, "mesh": m}, root=True)
    for k in ("skins", "animations"):
        g.doc.pop(k, None)
    return g.glb()


# ----------------------------------------------------------------------------- humanoid

HUMAN_MATERIALS = {
    # name: (rgb, metallic, roughness). Neutral colours: appearance.json tints them per race and class.
    "Skin": ((0.85, 0.66, 0.52), 0.0, 0.8),
    "Hair": ((0.35, 0.22, 0.12), 0.0, 0.9),
    "Cloth": ((0.62, 0.6, 0.55), 0.0, 0.9),
    "Pants": ((0.36, 0.33, 0.3), 0.0, 0.9),
    "Trim": ((0.75, 0.62, 0.3), 0.3, 0.6),
    "Leather": ((0.33, 0.22, 0.14), 0.0, 0.85),
    "Metal": ((0.62, 0.63, 0.66), 0.8, 0.35),
    "Eyes": ((0.06, 0.05, 0.05), 0.0, 0.5),
}


def humanoid_rig(f: dict) -> Rig:
    s = f["shoulder"]
    hp = f["hip"]
    k = f["height"]

    def y(v: float) -> float:
        return round(v * k, 4)
    return Rig([
        ("root", None, (0.0, 0.0, 0.0)),
        ("hips", "root", (0.0, y(0.95), 0.0)),
        ("spine", "hips", (0.0, y(1.08), 0.0)),
        ("chest", "spine", (0.0, y(1.26), 0.0)),
        ("neck", "chest", (0.0, y(1.5), 0.0)),
        ("head", "neck", (0.0, y(1.58), 0.0)),
        ("upper_arm_L", "chest", (s, y(1.45), 0.0)),
        ("forearm_L", "upper_arm_L", (s, y(1.17), 0.0)),
        ("hand_L", "forearm_L", (s, y(0.93), 0.0)),
        ("upper_arm_R", "chest", (-s, y(1.45), 0.0)),
        ("forearm_R", "upper_arm_R", (-s, y(1.17), 0.0)),
        ("hand_R", "forearm_R", (-s, y(0.93), 0.0)),
        ("thigh_L", "hips", (hp, y(0.92), 0.0)),
        ("shin_L", "thigh_L", (hp, y(0.5), 0.0)),
        ("foot_L", "shin_L", (hp, y(0.08), 0.0)),
        ("thigh_R", "hips", (-hp, y(0.92), 0.0)),
        ("shin_R", "thigh_R", (-hp, y(0.5), 0.0)),
        ("foot_R", "shin_R", (-hp, y(0.08), 0.0)),
    ])


def humanoid_parts(f: dict) -> dict[str, list[Box]]:
    s, hp, k = f["shoulder"], f["hip"], f["height"]

    def Y(v: float) -> float:
        return round(v * k, 4)
    cw = f["chest_w"]
    body = [
        Box("hips", (0, Y(0.97), 0), (hp * 2 + 0.16, Y(0.18), 0.21), "Pants"),
        Box("hips", (0, Y(1.04), 0), (hp * 2 + 0.17, 0.05, 0.22), "Leather"),  # belt
        Box("hips", (0, Y(1.04), 0.112), (0.07, 0.05, 0.02), "Trim"),        # buckle
        Box("spine", (0, Y(1.17), 0), (cw - 0.08, Y(0.18), 0.19), "Cloth"),
        Box("chest", (0, Y(1.38), 0), (cw, Y(0.26), 0.22), "Cloth", taper=1.06),
        Box("chest", (0, Y(1.49), 0), (0.16, 0.03, 0.2), "Trim"),            # collar
        Box("neck", (0, Y(1.54), 0), (0.09, Y(0.08), 0.09), "Skin"),
        Box("head", (0, Y(1.7), 0), (0.21, Y(0.24), 0.22), "Skin"),
        Box("head", (0, Y(1.69), 0.118), (0.04, 0.05, 0.03), "Skin"),        # nose
        Box("head", (0.05, Y(1.73), 0.111), (0.035, 0.025, 0.01), "Eyes"),
        Box("head", (-0.05, Y(1.73), 0.111), (0.035, 0.025, 0.01), "Eyes"),
        Box("head", (0, Y(1.63), 0.111), (0.07, 0.015, 0.01), "Eyes"),       # mouth
    ]
    for side, x in (("L", s), ("R", -s)):
        body += [
            Box(f"upper_arm_{side}", (x, Y(1.32), 0), (0.1, Y(0.28), 0.1), "Cloth"),
            Box(f"forearm_{side}", (x, Y(1.06), 0), (0.085, Y(0.24), 0.085), "Skin"),
            Box(f"forearm_{side}", (x, Y(0.97), 0), (0.095, 0.05, 0.095), "Leather"),  # cuff
            Box(f"hand_{side}", (x, Y(0.87), 0.005), (0.075, Y(0.11), 0.06), "Skin"),
        ]
    for side, x in (("L", hp), ("R", -hp)):
        body += [
            Box(f"thigh_{side}", (x, Y(0.71), 0), (0.14, Y(0.42), 0.14), "Pants"),
            Box(f"shin_{side}", (x, Y(0.31), 0), (0.12, Y(0.4), 0.12), "Pants"),
            Box(f"shin_{side}", (x, Y(0.2), 0), (0.13, Y(0.18), 0.13), "Leather"),     # boot top
            Box(f"foot_{side}", (x, 0.045, 0.04), (0.12, 0.09, 0.23), "Leather"),
        ]
    hy = Y(1.7)  # head centre
    parts = {
        "Body": body,
        # Swappable parts. Group membership (which of these are alternatives) is declared in models.json.
        "HairShort": [Box("head", (0, hy + 0.115, -0.01), (0.23, 0.05, 0.24), "Hair"),
                      Box("head", (0, hy + 0.02, -0.105), (0.23, 0.2, 0.04), "Hair")],
        "HairLong": [Box("head", (0, hy + 0.115, -0.01), (0.23, 0.05, 0.24), "Hair"),
                     Box("head", (0, hy - 0.06, -0.11), (0.235, 0.36, 0.05), "Hair"),
                     Box("head", (0.112, hy + 0.0, 0.0), (0.02, 0.18, 0.2), "Hair"),
                     Box("head", (-0.112, hy + 0.0, 0.0), (0.02, 0.18, 0.2), "Hair")],
        "HairTopknot": [Box("head", (0, hy + 0.115, -0.01), (0.22, 0.04, 0.23), "Hair"),
                        Box("head", (0, hy + 0.17, -0.04), (0.08, 0.08, 0.08), "Hair")],
        "Beard": [Box("head", (0, hy - 0.1, 0.09), (0.19, 0.11, 0.06), "Hair"),
                  Box("head", (0, hy - 0.17, 0.1), (0.12, 0.06, 0.05), "Hair")],
        "EarsPointed": [Box("head", (0.12, hy + 0.04, -0.01), (0.03, 0.05, 0.05), "Skin", taper=0.4),
                        Box("head", (-0.12, hy + 0.04, -0.01), (0.03, 0.05, 0.05), "Skin", taper=0.4),
                        Box("head", (0.13, hy + 0.09, -0.02), (0.02, 0.06, 0.03), "Skin", taper=0.3),
                        Box("head", (-0.13, hy + 0.09, -0.02), (0.02, 0.06, 0.03), "Skin", taper=0.3)],
        "Helm": [Box("head", (0, hy + 0.04, -0.005), (0.25, 0.22, 0.25), "Metal", taper=0.92),
                 Box("head", (0, hy - 0.01, 0.125), (0.03, 0.12, 0.02), "Metal"),
                 Box("head", (0, hy + 0.16, 0), (0.04, 0.03, 0.2), "Trim")],
        "Hood": [Box("head", (0, hy + 0.03, -0.015), (0.26, 0.29, 0.26), "Cloth", taper=0.85),
                 Box("chest", (0, Y(1.47), -0.06), (0.3, 0.08, 0.16), "Cloth")],
        "WizardHat": [Box("head", (0, hy + 0.13, 0), (0.36, 0.02, 0.36), "Cloth"),
                      Box("head", (0, hy + 0.2, -0.01), (0.2, 0.13, 0.2), "Cloth", taper=0.6),
                      Box("head", (0, hy + 0.31, -0.03), (0.12, 0.11, 0.12), "Cloth", taper=0.35),
                      Box("head", (0, hy + 0.145, 0), (0.205, 0.025, 0.205), "Trim")],
        "Circlet": [Box("head", (0, hy + 0.07, 0), (0.225, 0.025, 0.225), "Trim")],
        "Robe": [Box("hips", (0, Y(0.66), 0), (hp * 2 + 0.24, Y(0.66), 0.3), "Cloth", taper=0.7),
                 Box("hips", (0, Y(0.34), 0), (hp * 2 + 0.26, 0.03, 0.31), "Trim")],
        "Cape": [Box("chest", (0, Y(1.0), -0.13), (cw - 0.02, Y(0.92), 0.025), "Cloth", taper=0.75),
                 Box("chest", (0, Y(1.46), -0.12), (cw - 0.04, 0.05, 0.04), "Trim")],
        "Pauldrons": [Box("upper_arm_L", (s + 0.02, Y(1.47), 0), (0.15, 0.08, 0.16), "Metal"),
                      Box("upper_arm_R", (-s - 0.02, Y(1.47), 0), (0.15, 0.08, 0.16), "Metal")],
        "Tabard": [Box("chest", (0, Y(1.2), 0.115), (cw * 0.55, Y(0.5), 0.015), "Trim")],
    }
    return parts


def lerp(a: float, b: float, t: float) -> float:
    return a + (b - a) * t


def smooth(t: float) -> float:
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)


def keys(t: float, points: list[tuple[float, float]]) -> float:
    """Piecewise smooth interpolation through (time, value) points."""
    if t <= points[0][0]:
        return points[0][1]
    for (t0, v0), (t1, v1) in zip(points, points[1:]):
        if t <= t1:
            return lerp(v0, v1, smooth((t - t0) / max(1e-6, t1 - t0)))
    return points[-1][1]


def humanoid_clips(k: float) -> dict:
    """Clip name -> (seconds, pose(t in 0..1) -> {joint: {"r": (x,y,z) deg, "t": offset}})."""
    tau = 2.0 * math.pi
    # In this rig the model faces +Z and +X is its left. A negative X rotation swings a limb forward.

    def idle(t):
        b = math.sin(t * tau)
        return {"chest": {"r": (b * 1.5, 0, 0)}, "head": {"r": (-b * 1.0, b * 2.0, 0)},
                "upper_arm_L": {"r": (b * 2, 0, 4)}, "upper_arm_R": {"r": (-b * 2, 0, -4)},
                "forearm_L": {"r": (-6, 0, 0)}, "forearm_R": {"r": (-6, 0, 0)},
                "hips": {"t": (0, b * 0.006, 0)}}

    def combat_idle(t):
        b = math.sin(t * tau)
        return {"hips": {"r": (0, 12, 0), "t": (0, -0.04 + b * 0.01, 0)}, "chest": {"r": (6, -10, 0)},
                "head": {"r": (-4, -4, 0)},
                "upper_arm_R": {"r": (-35 + b * 3, 0, -12)}, "forearm_R": {"r": (-55, 0, 0)},
                "upper_arm_L": {"r": (-25 - b * 3, 0, 14)}, "forearm_L": {"r": (-60, 0, 0)},
                "thigh_L": {"r": (-14, 0, 4)}, "shin_L": {"r": (18, 0, 0)}, "foot_L": {"r": (-4, 0, 0)},
                "thigh_R": {"r": (10, 0, -4)}, "shin_R": {"r": (14, 0, 0)}, "foot_R": {"r": (-10, 0, 0)}}

    def gait(swing: float, knee: float, arm: float, elbow: float, lean: float, bob: float):
        def pose(t):
            p = math.sin(t * tau)
            q = math.sin(t * tau + math.pi)
            # A leg lifts while it swings forward (recovery) and stays planted while it moves back.
            lift_l = max(0.0, math.cos(t * tau))
            lift_r = max(0.0, -math.cos(t * tau))
            return {
                "hips": {"r": (0, p * 4, 0), "t": (0, -abs(math.cos(t * tau)) * bob + bob * 0.5, 0)},
                "spine": {"r": (lean * 0.5, -p * 3, 0)}, "chest": {"r": (lean * 0.5, -p * 5, 0)},
                "head": {"r": (-lean * 0.8, p * 3, 0)},
                "thigh_L": {"r": (-p * swing, 0, 0)}, "shin_L": {"r": (lift_l * knee, 0, 0)},
                "foot_L": {"r": (-lift_l * knee * 0.3, 0, 0)},
                "thigh_R": {"r": (-q * swing, 0, 0)}, "shin_R": {"r": (lift_r * knee, 0, 0)},
                "foot_R": {"r": (-lift_r * knee * 0.3, 0, 0)},
                "upper_arm_L": {"r": (q * arm, 0, 5)}, "forearm_L": {"r": (-elbow - max(0, -q) * elbow * 0.5, 0, 0)},
                "upper_arm_R": {"r": (p * arm, 0, -5)}, "forearm_R": {"r": (-elbow - max(0, -p) * elbow * 0.5, 0, 0)},
            }
        return pose

    def attack1(t):  # overhand swing with the right hand
        a = keys(t, [(0, -20), (0.3, -150), (0.55, -40), (1.0, -20)])
        tw = keys(t, [(0, 0), (0.3, 20), (0.55, -25), (1.0, 0)])
        return {"chest": {"r": (keys(t, [(0, 0), (0.3, -6), (0.55, 10), (1, 0)]), tw, 0)},
                "spine": {"r": (0, tw * 0.4, 0)},
                "upper_arm_R": {"r": (a, 0, -10)}, "forearm_R": {"r": (keys(t, [(0, -20), (0.3, -60), (0.55, -5), (1, -20)]), 0, 0)},
                "upper_arm_L": {"r": (-20, 0, 15)}, "forearm_L": {"r": (-45, 0, 0)},
                "thigh_L": {"r": (-18, 0, 0)}, "shin_L": {"r": (14, 0, 0)},
                "thigh_R": {"r": (12, 0, 0)}, "shin_R": {"r": (10, 0, 0)},
                "hips": {"t": (0, -0.03, keys(t, [(0, 0), (0.55, 0.06), (1, 0)]))}}

    def attack2(t):  # forward thrust / jab
        a = keys(t, [(0, -30), (0.25, -40), (0.5, -95), (1.0, -30)])
        return {"chest": {"r": (keys(t, [(0, 0), (0.5, 12), (1, 0)]), keys(t, [(0, 0), (0.25, 25), (0.5, -20), (1, 0)]), 0)},
                "upper_arm_R": {"r": (a, 0, -8)}, "forearm_R": {"r": (keys(t, [(0, -60), (0.25, -90), (0.5, -5), (1, -60)]), 0, 0)},
                "upper_arm_L": {"r": (-30, 0, 20)}, "forearm_L": {"r": (-70, 0, 0)},
                "thigh_L": {"r": (keys(t, [(0, -10), (0.5, -30), (1, -10)]), 0, 0)}, "shin_L": {"r": (20, 0, 0)},
                "thigh_R": {"r": (15, 0, 0)}, "shin_R": {"r": (12, 0, 0)},
                "hips": {"t": (0, -0.04, keys(t, [(0, 0), (0.5, 0.1), (1, 0)]))}}

    def cast(t):  # both hands raised and weaving
        b = math.sin(t * tau)
        c = math.cos(t * tau)
        return {"chest": {"r": (-6, 0, 0)}, "head": {"r": (-8, 0, 0)},
                "upper_arm_L": {"r": (-105 + b * 8, 0, 25 + c * 6)}, "forearm_L": {"r": (-25 - c * 10, 0, 0)},
                "upper_arm_R": {"r": (-105 - b * 8, 0, -25 - c * 6)}, "forearm_R": {"r": (-25 + c * 10, 0, 0)},
                "hand_L": {"r": (0, b * 20, 0)}, "hand_R": {"r": (0, -b * 20, 0)},
                "hips": {"t": (0, b * 0.01, 0)}}

    def hit(t):
        k2 = keys(t, [(0, 0), (0.2, 1), (1, 0)])
        return {"chest": {"r": (-18 * k2, 8 * k2, 0)}, "spine": {"r": (-8 * k2, 0, 0)}, "head": {"r": (-14 * k2, 0, 0)},
                "upper_arm_L": {"r": (-20 * k2, 0, 25 * k2)}, "upper_arm_R": {"r": (-20 * k2, 0, -25 * k2)},
                "hips": {"t": (0, 0, -0.06 * k2)}}

    def death(t):  # buckle, then fall onto the back
        knee = keys(t, [(0, 0), (0.3, 1), (0.6, 0.4), (1, 0.1)])
        fall = keys(t, [(0, 0), (0.25, 0), (0.75, 1), (1, 1)])
        return {"root": {"r": (-90 * fall, 0, 0), "t": (0, 0.11 * fall, -0.15 * fall)},
                "hips": {"t": (0, -0.25 * knee, 0)},
                "thigh_L": {"r": (-45 * knee, 0, 6), }, "shin_L": {"r": (70 * knee, 0, 0)},
                "thigh_R": {"r": (-35 * knee, 0, -6)}, "shin_R": {"r": (60 * knee, 0, 0)},
                "chest": {"r": (20 * knee - 10 * fall, 0, 0)}, "head": {"r": (-20 * fall, 15 * fall, 0)},
                "upper_arm_L": {"r": (-30 * knee - 60 * fall, 0, 30 * fall)}, "forearm_L": {"r": (-20, 0, 0)},
                "upper_arm_R": {"r": (-30 * knee - 70 * fall, 0, -40 * fall)}, "forearm_R": {"r": (-30, 0, 0)}}

    def sit(t):  # on the ground, legs crossed forward, a slow breath
        b = math.sin(t * tau)
        drop = -0.78 * k
        return {"hips": {"t": (0, drop, 0)}, "spine": {"r": (b * 1.5 + 4, 0, 0)}, "chest": {"r": (6, 0, 0)},
                "head": {"r": (4, 0, 0)},
                "thigh_L": {"r": (-82, -28, 10)}, "shin_L": {"r": (125, 0, 0)}, "foot_L": {"r": (-30, 0, 0)},
                "thigh_R": {"r": (-82, 28, -10)}, "shin_R": {"r": (125, 0, 0)}, "foot_R": {"r": (-30, 0, 0)},
                "upper_arm_L": {"r": (-30, 0, 12)}, "forearm_L": {"r": (-50, 0, 0)},
                "upper_arm_R": {"r": (-30, 0, -12)}, "forearm_R": {"r": (-50, 0, 0)}}

    return {
        "Idle": (2.4, idle),
        "CombatIdle": (1.0, combat_idle),
        "Walk": (1.0, gait(swing=24, knee=40, arm=20, elbow=10, lean=3, bob=0.025)),
        "Run": (0.66, gait(swing=42, knee=85, arm=40, elbow=70, lean=12, bob=0.05)),
        "Attack1": (0.7, attack1),
        "Attack2": (0.6, attack2),
        "Cast": (1.2, cast),
        "Hit": (0.4, hit),
        "Death": (1.3, death),
        "Sit": (3.0, sit),
    }


HUMAN_SHAPES = {
    "humanoid_female": {"shoulder": 0.2, "hip": 0.1, "height": 0.96, "chest_w": 0.34},
    "humanoid_male": {"shoulder": 0.235, "hip": 0.1, "height": 1.0, "chest_w": 0.42},
}

# ----------------------------------------------------------------------------- quadruped

BEAST_MATERIALS = {
    "Fur": ((0.55, 0.5, 0.45), 0.0, 0.95),
    "FurDark": ((0.3, 0.26, 0.22), 0.0, 0.95),
    "Horn": ((0.88, 0.84, 0.74), 0.0, 0.6),
    "Eyes": ((0.95, 0.7, 0.15), 0.0, 0.3),
}

BEAST_RIG = Rig([
    ("root", None, (0.0, 0.0, 0.0)),
    ("body", "root", (0.0, 0.5, 0.0)),
    ("neck", "body", (0.0, 0.58, 0.36)),
    ("head", "neck", (0.0, 0.66, 0.5)),
    ("tail", "body", (0.0, 0.56, -0.4)),
    ("leg_FL", "body", (0.13, 0.42, 0.3)), ("paw_FL", "leg_FL", (0.13, 0.2, 0.3)),
    ("leg_FR", "body", (-0.13, 0.42, 0.3)), ("paw_FR", "leg_FR", (-0.13, 0.2, 0.3)),
    ("leg_BL", "body", (0.13, 0.42, -0.3)), ("paw_BL", "leg_BL", (0.13, 0.2, -0.3)),
    ("leg_BR", "body", (-0.13, 0.42, -0.3)), ("paw_BR", "leg_BR", (-0.13, 0.2, -0.3)),
])


def beast_parts() -> dict[str, list[Box]]:
    body = [
        Box("body", (0, 0.52, 0), (0.36, 0.3, 0.82), "Fur"),
        Box("body", (0, 0.66, 0.05), (0.3, 0.06, 0.6), "FurDark"),
        Box("neck", (0, 0.62, 0.44), (0.2, 0.2, 0.18), "Fur"),
        Box("head", (0, 0.68, 0.62), (0.24, 0.22, 0.28), "Fur"),
        Box("head", (0, 0.63, 0.81), (0.14, 0.12, 0.14), "FurDark"),
        Box("head", (0.075, 0.73, 0.765), (0.04, 0.03, 0.01), "Eyes"),
        Box("head", (-0.075, 0.73, 0.765), (0.04, 0.03, 0.01), "Eyes"),
        Box("head", (0.08, 0.82, 0.58), (0.06, 0.08, 0.04), "FurDark", taper=0.4),
        Box("head", (-0.08, 0.82, 0.58), (0.06, 0.08, 0.04), "FurDark", taper=0.4),
        Box("tail", (0, 0.56, -0.62), (0.07, 0.07, 0.42), "FurDark", taper=0.6),
    ]
    for leg in ("FL", "FR", "BL", "BR"):
        x = 0.13 if leg.endswith("L") else -0.13
        z = 0.3 if leg.startswith("F") else -0.3
        body += [Box(f"leg_{leg}", (x, 0.32, z), (0.1, 0.24, 0.11), "Fur"),
                 Box(f"paw_{leg}", (x, 0.1, z + 0.01), (0.085, 0.2, 0.09), "FurDark")]
    return {"Body": body,
            "Tusks": [Box("head", (0.07, 0.6, 0.86), (0.025, 0.1, 0.025), "Horn", taper=0.4),
                      Box("head", (-0.07, 0.6, 0.86), (0.025, 0.1, 0.025), "Horn", taper=0.4)],
            "Horns": [Box("head", (0.07, 0.86, 0.6), (0.035, 0.16, 0.035), "Horn", taper=0.3),
                      Box("head", (-0.07, 0.86, 0.6), (0.035, 0.16, 0.035), "Horn", taper=0.3)],
            "Spines": [Box("body", (0, 0.72, z), (0.03, 0.12, 0.05), "Horn", taper=0.2) for z in (-0.25, -0.1, 0.05, 0.2)]}


def beast_clips() -> dict:
    tau = 2.0 * math.pi

    def idle(t):
        b = math.sin(t * tau)
        return {"body": {"t": (0, b * 0.006, 0)}, "head": {"r": (b * 3, b * 6, 0)}, "tail": {"r": (0, b * 15, 0)}}

    def gait(swing: float, bob: float, gallop: bool):
        def pose(t):
            p = math.sin(t * tau)
            q = math.sin(t * tau + math.pi)
            out = {"body": {"r": (p * (5 if gallop else 1.5), 0, 0), "t": (0, abs(p) * bob, 0)},
                   "head": {"r": (-p * 4, 0, 0)}, "tail": {"r": (10 + p * 10, q * 10, 0)}}
            # (phase offset, amplitude) per leg. Walk: diagonal pairs. Gallop: front pair, then back pair.
            legs = ({"FL": (0.0, 1.0), "BR": (0.0, 1.0), "FR": (math.pi, 1.0), "BL": (math.pi, 1.0)} if not gallop else
                    {"FL": (0.0, 1.0), "FR": (0.0, 0.9), "BR": (math.pi * 0.6, 1.0), "BL": (math.pi * 0.6, 0.9)})
            for leg, (offset, amp) in legs.items():
                angle = t * tau + offset
                out[f"leg_{leg}"] = {"r": (-math.sin(angle) * amp * swing, 0, 0)}
                # The leg swings forward while cos(angle) > 0: flex the paw then, keep it planted otherwise.
                out[f"paw_{leg}"] = {"r": (max(0.0, math.cos(angle)) * amp * swing * 0.9, 0, 0)}
            return out
        return pose

    def attack(t):
        k = keys(t, [(0, 0), (0.35, -1), (0.55, 1), (1, 0)])
        return {"body": {"r": (-k * 8, 0, 0), "t": (0, 0, k * 0.12)}, "neck": {"r": (k * 25, 0, 0)},
                "head": {"r": (-k * 20, 0, 0)}, "leg_FL": {"r": (-k * 25, 0, 0)}, "leg_FR": {"r": (-k * 25, 0, 0)}}

    def hit(t):
        k = keys(t, [(0, 0), (0.2, 1), (1, 0)])
        return {"body": {"r": (k * 6, 0, k * 6), "t": (0, 0, -0.08 * k)}, "head": {"r": (-k * 20, k * 15, 0)}}

    def death(t):
        k = keys(t, [(0, 0), (0.6, 1), (1, 1)])
        return {"root": {"r": (0, 0, 88 * k), "t": (-0.05 * k, 0.17 * k, 0)},
                "leg_FL": {"r": (-20 * k, 0, 0)}, "leg_BL": {"r": (20 * k, 0, 0)},
                "head": {"r": (15 * k, 0, 0)}, "tail": {"r": (-10 * k, 0, 0)}}

    return {"Idle": (2.0, idle), "Walk": (1.0, gait(22, 0.01, False)), "Run": (0.5, gait(38, 0.05, True)),
            "Attack": (0.7, attack), "Hit": (0.4, hit), "Death": (1.0, death)}


# ----------------------------------------------------------------------------- held items
# Grip at the origin. Blades point along +Z (forward from a hanging hand), shields face +X (outward
# from the left forearm), staffs and bows run along Y. models.json attachment offsets can adjust.

ITEM_MATERIALS = {
    "Metal": ((0.72, 0.73, 0.76), 0.85, 0.3),
    "Wood": ((0.45, 0.3, 0.17), 0.0, 0.85),
    "Leather": ((0.3, 0.2, 0.12), 0.0, 0.85),
    "Tack": ((0.09, 0.042, 0.02), 0.0, 0.85),  # Phase 45: as dark as the straps (mount_tack.gd LEATHER)
    "Trim": ((0.8, 0.65, 0.28), 0.5, 0.45),
    "Gem": ((0.3, 0.55, 0.95), 0.1, 0.2),
    "FineTack": ((0.035, 0.014, 0.012), 0.0, 0.6),  # Phase 49: (mount_tack.gd FINE_LEATHER)
    "Velvet": ((0.22, 0.02, 0.035), 0.0, 0.95),
    "Iron": ((0.1, 0.1, 0.11), 0.7, 0.5),
}


def _stirrup(metal: str, fine: bool) -> list[Box]:
    boxes = [Box("", (0, -0.01, 0), (0.15, 0.02, 0.075), metal), Box("", (0.072, 0.065, 0), (0.014, 0.14, 0.034), metal),
             Box("", (-0.072, 0.065, 0), (0.014, 0.14, 0.034), metal), Box("", (0, 0.147, 0), (0.158, 0.026, 0.034), metal, taper=0.45),
             Box("", (0, 0.168, 0), (0.045, 0.022, 0.026), metal)]
    if fine:  # (a chased plate on the outside of each side, and at the crown)
        boxes += [Box("", (s * 0.08, 0.06, 0), (0.006, 0.07, 0.06), metal) for s in (1, -1)] + [Box("", (0, 0.15, 0.022), (0.05, 0.034, 0.012), "Gem", taper=0.5)]
    return boxes


ITEMS: dict[str, list[Box]] = {
    "sword": [Box("", (0, 0, 0), (0.035, 0.035, 0.14), "Leather"), Box("", (0, 0, 0.08), (0.2, 0.03, 0.03), "Trim"),
              Box("", (0, 0, 0.4), (0.05, 0.012, 0.6), "Metal", ), Box("", (0, 0, -0.085), (0.05, 0.05, 0.04), "Trim")],
    "dagger": [Box("", (0, 0, 0), (0.03, 0.03, 0.1), "Leather"), Box("", (0, 0, 0.06), (0.12, 0.025, 0.025), "Trim"),
               Box("", (0, 0, 0.2), (0.04, 0.01, 0.26), "Metal")],
    "mace": [Box("", (0, 0, 0.1), (0.035, 0.035, 0.5), "Wood"), Box("", (0, 0, 0.38), (0.12, 0.12, 0.14), "Metal"),
             Box("", (0, 0, 0.38), (0.16, 0.04, 0.04), "Metal"), Box("", (0, 0, 0.38), (0.04, 0.16, 0.04), "Metal")],
    "staff": [Box("", (0, 0.05, 0), (0.04, 1.7, 0.04), "Wood"), Box("", (0, 0.92, 0), (0.09, 0.1, 0.09), "Trim", taper=0.6),
              Box("", (0, 1.0, 0), (0.07, 0.07, 0.07), "Gem")],
    "bow": [Box("", (0, 0, 0), (0.035, 0.16, 0.04), "Leather"), Box("", (0, 0.36, 0.03), (0.03, 0.6, 0.03), "Wood"),
            Box("", (0, -0.36, 0.03), (0.03, 0.6, 0.03), "Wood"), Box("", (0, 0, -0.07), (0.006, 1.3, 0.006), "Trim"),
            # Limb tips curve back to meet the string.
            Box("", (0, 0.65, -0.015), (0.025, 0.03, 0.13), "Wood"), Box("", (0, -0.65, -0.015), (0.025, 0.03, 0.13), "Wood")],
    "shield": [Box("", (0.03, 0, 0), (0.04, 0.5, 0.42), "Wood"), Box("", (0.055, 0, 0), (0.015, 0.54, 0.46), "Metal"),
               Box("", (0.07, 0, 0), (0.03, 0.12, 0.12), "Trim")],
    # Phase 45: a saddle, its origin where the rider sits, +Z toward the mount's head (client mount_tack.gd). Phase 49: a
    # bought mount's is plain leather; a won one's (saddle_fine) has a high gilt-edged cantle and pommel and a padded seat.
    "saddle": [Box("", (0, -0.015, 0), (0.24, 0.05, 0.36), "Tack"), Box("", (0, 0.015, 0.14), (0.18, 0.05, 0.09), "Tack"),
               Box("", (0, 0.07, 0.195), (0.16, 0.13, 0.05), "Tack", taper=0.6), Box("", (0, 0.145, 0.195), (0.07, 0.035, 0.07), "Tack"),
               Box("", (0, 0.05, -0.185), (0.26, 0.14, 0.05), "Tack"), Box("", (0, 0.13, -0.19), (0.2, 0.03, 0.06), "Tack"),
               Box("", (0.135, -0.05, 0.02), (0.05, 0.06, 0.28), "Tack"), Box("", (-0.135, -0.05, 0.02), (0.05, 0.06, 0.28), "Tack"),
               Box("", (0.17, -0.11, 0.02), (0.04, 0.1, 0.24), "Tack"), Box("", (-0.17, -0.11, 0.02), (0.04, 0.1, 0.24), "Tack")],
    "saddle_fine": [Box("", (0, -0.015, 0), (0.25, 0.05, 0.37), "FineTack"), Box("", (0, 0.012, -0.02), (0.2, 0.02, 0.27), "Velvet"),
                    Box("", (0, 0.015, 0.14), (0.19, 0.05, 0.09), "FineTack"),
                    Box("", (0, 0.085, 0.2), (0.18, 0.16, 0.045), "FineTack", taper=0.6), Box("", (0, 0.175, 0.2), (0.12, 0.028, 0.06), "Trim"),
                    Box("", (0, 0.205, 0.2), (0.05, 0.04, 0.05), "Gem", taper=0.4), Box("", (0, 0.09, 0.224), (0.06, 0.06, 0.01), "Trim"),
                    Box("", (0, 0.085, -0.195), (0.3, 0.2, 0.045), "FineTack", taper=0.8), Box("", (0, 0.195, -0.195), (0.25, 0.028, 0.06), "Trim"),
                    Box("", (0, 0.1, -0.2195), (0.17, 0.11, 0.01), "Velvet"), Box("", (0, 0.1, -0.225), (0.06, 0.06, 0.01), "Trim"),
                    Box("", (0.14, -0.05, 0.02), (0.05, 0.06, 0.3), "FineTack"), Box("", (-0.14, -0.05, 0.02), (0.05, 0.06, 0.3), "FineTack"),
                    Box("", (0.175, -0.115, 0.02), (0.04, 0.11, 0.26), "FineTack"), Box("", (-0.175, -0.115, 0.02), (0.04, 0.11, 0.26), "FineTack"),
                    Box("", (0.178, -0.168, 0.02), (0.042, 0.014, 0.27), "Trim"), Box("", (-0.178, -0.168, 0.02), (0.042, 0.014, 0.27), "Trim")],
    # Phase 49: a stirrup, its origin where the sole rests on the tread, +Z the way the foot points; the strap meets it at
    # the top of the bow (client mount_tack.gd BOW_HIGH). Made for a foot 0.12 m broad in its shoe.
    "stirrup": _stirrup("Iron", False),
    "stirrup_fine": _stirrup("Trim", True),
}


# ----------------------------------------------------------------------------- carried things (Phase 43)
# What a camp member brings back from a day errand, held in both arms against the chest: the origin is where the
# arms close round it, +Z away from the chest, X across the body, Y up. About half a metre across (a giant's rock
# more), so it sits between the hands of a man-sized model.

def _srgb(r: float, g: float, b: float) -> tuple[float, float, float]:
    """A colour as picked (sRGB) in the linear space glTF colours are in."""
    return tuple(round(c ** 2.2, 4) for c in (r, g, b))  # type: ignore[return-value]


CARRY_MATERIALS = {
    "Bark": (_srgb(0.32, 0.21, 0.12), 0.0, 0.9),
    "Cord": (_srgb(0.55, 0.47, 0.33), 0.0, 0.9),
    "Hide": (_srgb(0.46, 0.33, 0.21), 0.0, 0.85),
    "Fur": (_srgb(0.82, 0.76, 0.66), 0.0, 0.9),
    "Scales": (_srgb(0.5, 0.58, 0.55), 0.35, 0.45),
    "Sack": (_srgb(0.6, 0.53, 0.38), 0.0, 0.95),
    "Reed": (_srgb(0.62, 0.6, 0.3), 0.0, 0.85),
    "Rock": (_srgb(0.36, 0.35, 0.33), 0.0, 0.9),
    # Phase 47: the towns' goods.
    "Plank": (_srgb(0.56, 0.41, 0.25), 0.0, 0.85),
    "Iron": (_srgb(0.3, 0.3, 0.32), 0.7, 0.5),
    "Paper": (_srgb(0.72, 0.6, 0.43), 0.0, 0.95),
    "Wicker": (_srgb(0.66, 0.5, 0.28), 0.0, 0.9),
    "Clay": (_srgb(0.62, 0.34, 0.22), 0.0, 0.9),
    "Earth": (_srgb(0.2, 0.14, 0.1), 0.0, 1.0),
    "Leaf": (_srgb(0.27, 0.45, 0.2), 0.0, 0.85),
    "Petal": (_srgb(0.82, 0.3, 0.34), 0.0, 0.8),
    "Apple": (_srgb(0.7, 0.2, 0.15), 0.0, 0.6),
    "Loaf": (_srgb(0.74, 0.53, 0.28), 0.0, 0.85),
    "Cloth": (_srgb(0.25, 0.36, 0.58), 0.0, 0.9),
    "Glass": (_srgb(0.24, 0.58, 0.5), 0.1, 0.2),
    "Brass": (_srgb(0.8, 0.62, 0.28), 0.7, 0.35),
    "Linen": (_srgb(0.86, 0.83, 0.74), 0.0, 0.95),  # Phase 58: the washer's
    "Hot": (_srgb(1.0, 0.42, 0.1), 0.2, 0.4),  # and the iron in the smith's tongs, red hot
    # Phase 55: supper.
    "Roast": (_srgb(0.52, 0.28, 0.12), 0.0, 0.55),
    "Stew": (_srgb(0.45, 0.3, 0.15), 0.0, 0.3),
    "Bone": (_srgb(0.88, 0.84, 0.74), 0.0, 0.8),
}


def _firewood() -> list[Box]:
    logs = [(-0.05, -0.06), (0.05, -0.06), (-0.1, 0.03), (0.0, 0.03), (0.1, 0.03), (0.0, 0.11)]
    boxes = [Box("", (0.03 * (i % 3 - 1), y, z), (0.62 - 0.04 * (i % 2), 0.085, 0.085), "Bark") for i, (z, y) in enumerate(logs)]
    boxes += [Box("", (x, 0.02, 0.0), (0.03, 0.27, 0.27), "Cord") for x in (-0.18, 0.18)]
    return boxes


def _game() -> list[Box]:
    # A small deer slung across the arms: body along X, legs tied together and hanging, head lolling.
    return [Box("", (0.0, 0.0, 0.0), (0.52, 0.2, 0.22), "Hide", taper=0.85),
            Box("", (0.0, -0.06, 0.0), (0.4, 0.1, 0.16), "Fur"),
            Box("", (-0.3, 0.02, 0.0), (0.1, 0.09, 0.08), "Hide"),
            Box("", (-0.38, -0.02, 0.0), (0.12, 0.08, 0.07), "Hide", taper=0.7),
            Box("", (0.24, -0.16, 0.03), (0.05, 0.26, 0.05), "Hide"),
            Box("", (0.3, -0.16, -0.03), (0.05, 0.26, 0.05), "Hide"),
            Box("", (0.27, -0.06, 0.0), (0.12, 0.03, 0.1), "Cord")]


def _fish() -> list[Box]:
    # A string of fish hanging from a cord held across the hands.
    boxes = [Box("", (0.0, 0.05, 0.0), (0.5, 0.02, 0.02), "Cord")]
    for i, x in enumerate((-0.16, 0.0, 0.16)):
        length = 0.3 - 0.04 * (i % 2)
        boxes.append(Box("", (x, 0.04 - length / 2.0, 0.0), (0.08, length, 0.04), "Scales", taper=1.3))
        boxes.append(Box("", (x, 0.02 - length, 0.0), (0.1, 0.05, 0.015), "Scales", taper=1.6))
    return boxes


def _sack() -> list[Box]:
    return [Box("", (0.0, -0.04, 0.0), (0.38, 0.34, 0.3), "Sack", taper=0.75),
            Box("", (0.0, 0.16, 0.0), (0.16, 0.08, 0.13), "Sack", taper=0.5),
            Box("", (0.0, 0.14, 0.0), (0.12, 0.03, 0.1), "Cord")]


def _reeds() -> list[Box]:
    boxes = []
    for i in range(7):
        y = 0.03 * (i % 3) - 0.03
        z = 0.035 * (i - 3)
        boxes.append(Box("", (0.02 * ((i * 5) % 3 - 1), y, z), (0.9 - 0.05 * (i % 3), 0.025, 0.025), "Reed"))
    boxes += [Box("", (x, 0.0, 0.0), (0.03, 0.12, 0.28), "Cord") for x in (-0.22, 0.22)]
    return boxes


def _rock() -> list[Box]:
    return [Box("", (0.0, 0.0, 0.0), (0.62, 0.5, 0.5), "Rock", taper=0.8),
            Box("", (0.12, 0.2, 0.05), (0.34, 0.2, 0.32), "Rock", taper=0.6),
            Box("", (-0.2, -0.12, 0.08), (0.28, 0.26, 0.36), "Rock")]


# Phase 47: what townsfolk carry about the city, held the same way.

def _crate() -> list[Box]:
    boxes = [Box("", (0.0, 0.02, 0.02), (0.46, 0.34, 0.34), "Plank")]
    for y in (-0.12, 0.16):
        boxes.append(Box("", (0.0, y, 0.02), (0.49, 0.05, 0.37), "Bark"))
    for x in (-0.22, 0.22):
        for z in (-0.14, 0.18):
            boxes.append(Box("", (x, 0.02, z), (0.05, 0.38, 0.05), "Bark"))
    return boxes


def _keg() -> list[Box]:
    # Lying across the arms: staves as a fat octagon (two crossed boxes), hoops, a bung.
    boxes = [Box("", (0.0, 0.02, 0.02), (0.5, 0.3, 0.2), "Plank"), Box("", (0.0, 0.02, 0.02), (0.5, 0.2, 0.3), "Plank"),
             Box("", (0.0, 0.02, 0.02), (0.46, 0.26, 0.26), "Plank")]
    for x in (-0.18, 0.18):
        boxes += [Box("", (x, 0.02, 0.02), (0.04, 0.315, 0.215), "Iron"), Box("", (x, 0.02, 0.02), (0.04, 0.215, 0.315), "Iron"),
                  Box("", (x, 0.02, 0.02), (0.04, 0.275, 0.275), "Iron")]
    boxes.append(Box("", (0.0, 0.18, 0.02), (0.05, 0.04, 0.05), "Bark"))
    return boxes


def _parcels() -> list[Box]:
    # Three parcels in brown paper, tied with string, the smallest on top.
    boxes = []
    for (x, y, z), (sx, sy, sz) in (((0.0, -0.07, 0.02), (0.48, 0.17, 0.32)), ((0.03, 0.08, 0.01), (0.36, 0.13, 0.26)),
                                    ((-0.04, 0.19, 0.02), (0.22, 0.09, 0.18))):
        boxes += [Box("", (x, y, z), (sx, sy, sz), "Paper"), Box("", (x, y, z), (0.02, sy + 0.012, sz + 0.012), "Cord"),
                  Box("", (x, y, z), (sx + 0.012, sy + 0.012, 0.02), "Cord")]
    return boxes


def _basket() -> list[Box]:
    # A market basket: apples, a loaf and greens, under a hoop handle.
    boxes = [Box("", (0.0, -0.04, 0.02), (0.4, 0.2, 0.28), "Wicker", taper=1.15), Box("", (0.0, 0.065, 0.02), (0.48, 0.03, 0.34), "Wicker")]
    for i, (x, z) in enumerate(((-0.14, -0.04), (-0.05, 0.08), (-0.13, 0.1), (-0.04, -0.05))):
        boxes.append(Box("", (x, 0.1 + 0.012 * (i % 2), z), (0.08, 0.08, 0.08), "Apple", taper=0.75))
    boxes += [Box("", (0.1, 0.11, 0.0), (0.2, 0.09, 0.1), "Loaf", taper=0.8), Box("", (0.1, 0.1, 0.11), (0.16, 0.09, 0.07), "Leaf", taper=1.4)]
    for x in (-0.215, 0.215):
        boxes.append(Box("", (x, 0.17, 0.02), (0.025, 0.2, 0.025), "Bark"))
    boxes.append(Box("", (0.0, 0.275, 0.02), (0.455, 0.025, 0.025), "Bark"))
    return boxes


def _pot() -> list[Box]:
    # A flowering plant in a clay pot.
    boxes = [Box("", (0.0, -0.06, 0.02), (0.2, 0.22, 0.2), "Clay", taper=1.35), Box("", (0.0, 0.06, 0.02), (0.3, 0.05, 0.3), "Clay"),
             Box("", (0.0, 0.09, 0.02), (0.25, 0.02, 0.25), "Earth")]
    for x, z, h in ((-0.07, 0.0, 0.2), (0.07, 0.05, 0.25), (0.0, -0.04, 0.3), (0.02, 0.1, 0.17)):
        boxes += [Box("", (x, 0.1 + h / 2.0, z), (0.025, h, 0.025), "Leaf"), Box("", (x, 0.1 + h * 0.45, z), (0.12, 0.06, 0.1), "Leaf", taper=1.3),
                  Box("", (x, 0.11 + h, z), (0.08, 0.06, 0.08), "Petal", taper=0.7)]
    return boxes


def _tray() -> list[Box]:
    # A hawker's tray, held at the waist. Its back edge is toward the chest. Phase 49: empty; the day's goods lie on it, one
    # in each quarter (WARES below, at models.json carry_tray's "places"), on a cloth a narrow batten parts in four.
    boxes = [Box("", (0.0, -0.1, 0.08), (0.64, 0.025, 0.38), "Plank"), Box("", (0.0, -0.07, 0.265), (0.66, 0.07, 0.02), "Bark"),
             Box("", (0.0, -0.07, -0.105), (0.66, 0.07, 0.02), "Bark")]
    for x in (-0.32, 0.32):
        boxes.append(Box("", (x, -0.07, 0.08), (0.02, 0.07, 0.38), "Bark"))
    boxes += [Box("", (0.0, -0.0865, 0.08), (0.62, 0.003, 0.35), "Cloth"),
              Box("", (0.0, -0.078, 0.08), (0.012, 0.02, 0.35), "Bark"), Box("", (0.0, -0.078, 0.08), (0.62, 0.02, 0.012), "Bark")]
    return boxes


# Phase 54: a groom's things, held in one hand (models.json attach_point main_hand): the origin is in the fist, the hand's
# grip along Z (as a weapon's), and the visual's own rotation turns them to hang or point as a hand holds them.
def _bucket() -> list[Box]:
    # Hung by its bail from the fist: staves as an octagon (two crossed boxes) below, two iron hoops, water near the brim
    # (above the staves' solid top, inside a lip of four staves that stand up to the rim).
    rim, low, r = -0.13, -0.4, 0.14
    top = rim - 0.035  # the solid body's top
    mid = (top + low) / 2
    boxes = [Box("", (0.0, mid, 0.0), (2 * r, top - low, 0.2), "Plank"), Box("", (0.0, mid, 0.0), (0.2, top - low, 2 * r), "Plank"),
             Box("", (0.0, mid, 0.0), (0.25, top - low, 0.25), "Plank"),
             Box("", (0.0, top + 0.004, 0.0), (0.24, 0.008, 0.24), "Glass")]
    boxes += [Box("", (s * (r - 0.01), top + 0.0175, 0.0), (0.02, 0.035, 0.2), "Plank") for s in (-1, 1)]
    boxes += [Box("", (0.0, top + 0.0175, s * (r - 0.01)), (0.2, 0.035, 0.02), "Plank") for s in (-1, 1)]
    for y in (rim - 0.04, low + 0.05):
        boxes += [Box("", (0.0, y, 0.0), (2 * r + 0.012, 0.025, 0.21), "Iron"), Box("", (0.0, y, 0.0), (0.21, 0.025, 2 * r + 0.012), "Iron")]
    boxes += [Box("", (x, rim / 2, 0.0), (0.012, -rim, 0.012), "Iron") for x in (-r, r)]  # the bail, up from the rim
    boxes.append(Box("", (0.0, 0.0, 0.0), (2 * r + 0.012, 0.016, 0.016), "Iron"))  # and across, in the fist
    return boxes


def _brush() -> list[Box]:
    # A grooming brush: a short handle in the fist, a wooden back, stiff bristles under it.
    return [Box("", (0.0, 0.0, 0.0), (0.028, 0.028, 0.12), "Plank"), Box("", (0.0, 0.0, 0.13), (0.075, 0.035, 0.17), "Plank"),
            Box("", (0.0, -0.035, 0.13), (0.065, 0.04, 0.155), "Bark")]


# Phase 58: a smith's and a washer's things, held the same way (grips "hammer", "tongs", "scrub", "linen").
def _hammer() -> list[Box]:
    # A smith's hammer: its haft in the fist, the head across the top of it (its face ahead and behind).
    return [Box("", (0.0, 0.0, 0.1), (0.03, 0.03, 0.32), "Plank"), Box("", (0.0, 0.0, 0.27), (0.05, 0.16, 0.055), "Iron"),
            Box("", (0.0, 0.085, 0.27), (0.06, 0.02, 0.065), "Iron")]


def _tongs() -> list[Box]:
    # Long tongs, their handles in the fist, an iron bar red hot in their jaws.
    boxes = [Box("", (s * 0.014, 0.0, 0.2), (0.014, 0.014, 0.48), "Iron") for s in (-1, 1)]
    boxes += [Box("", (0.0, 0.0, 0.02), (0.05, 0.02, 0.02), "Iron"), Box("", (0.0, 0.0, 0.45), (0.05, 0.035, 0.03), "Iron"),
              Box("", (0.0, 0.0, 0.52), (0.03, 0.03, 0.12), "Hot")]
    return boxes


def _washboard() -> list[Box]:
    # A washboard held by its top: a frame round a ribbed face, the ribs across it.
    boxes = [Box("", (0.0, -0.2, 0.0), (0.24, 0.42, 0.02), "Plank"), Box("", (0.0, 0.0, 0.0), (0.27, 0.035, 0.035), "Bark"),
             Box("", (0.0, -0.41, 0.0), (0.27, 0.03, 0.035), "Bark")]
    boxes += [Box("", (s * 0.125, -0.2, 0.0), (0.025, 0.42, 0.035), "Bark") for s in (-1, 1)]
    boxes += [Box("", (0.0, -0.06 - 0.045 * i, 0.012), (0.22, 0.012, 0.012), "Iron") for i in range(7)]
    return boxes


def _linen() -> list[Box]:
    # A wet sheet, folded over the hand: a fold on top, the ends hanging down before and behind.
    return [Box("", (0.0, 0.025, 0.0), (0.3, 0.05, 0.09), "Linen"), Box("", (0.0, -0.12, 0.04), (0.3, 0.26, 0.012), "Linen"),
            Box("", (0.0, -0.09, -0.04), (0.3, 0.2, 0.012), "Linen")]


CARRIES = {"firewood": _firewood, "game": _game, "fish": _fish, "sack": _sack, "reeds": _reeds, "rock": _rock, "crate": _crate, "keg": _keg,
           "parcels": _parcels, "basket": _basket, "pot": _pot, "tray": _tray, "bucket": _bucket, "brush": _brush,
           "hammer": _hammer, "tongs": _tongs, "washboard": _washboard, "linen": _linen}


# ----------------------------------------------------------------------------- supper (Phase 55)
# A camp's portion of its supper, eaten from one hand at its seat (models.json grip "food", attach_point main_hand): the
# origin is in the fist, held upright (+Y up, +Z ahead), and the hand brings it to the mouth now and then.
def _portion_meat() -> list[Box]:
    # A joint off the roast: its bone in the fist, the meat above.
    return [Box("", (0.0, 0.0, 0.0), (0.028, 0.12, 0.028), "Bone"), Box("", (0.0, -0.07, 0.0), (0.045, 0.03, 0.04), "Bone"),
            Box("", (0.0, 0.14, 0.0), (0.09, 0.17, 0.085), "Roast", taper=1.25)]


def _portion_bowl() -> list[Box]:
    # A clay bowl of stew on the palm.
    return [Box("", (0.0, 0.045, 0.0), (0.15, 0.07, 0.15), "Clay", taper=1.3), Box("", (0.0, 0.082, 0.0), (0.17, 0.006, 0.17), "Stew")]


def _portion_fish() -> list[Box]:
    # A fish roasted on a stick, the stick in the fist.
    return [Box("", (0.0, 0.07, 0.0), (0.016, 0.28, 0.016), "Bark"), Box("", (0.0, 0.16, 0.0), (0.036, 0.19, 0.075), "Roast", taper=0.6),
            Box("", (0.0, 0.045, 0.0), (0.012, 0.05, 0.08), "Roast", taper=1.6)]


PORTIONS = {"meat": _portion_meat, "bowl": _portion_bowl, "fish": _portion_fish}


# What cooks over a camp's fire while supper is made and eaten (models.json slot cook; the server sends it as a pile at
# the fire's middle). The origin is the middle of the fire on the ground; nothing reaches past COOK_HALF from it (well
# inside the seats round it, social.json camp.seat_radius) or below the ground.
COOK_HALF = 1.0


def _posts(x: float, height: float) -> list[Box]:
    """Two forked posts either side of the fire (at -x and x), their forks at `height`."""
    boxes = []
    for s in (-1, 1):
        boxes.append(Box("", (s * x, height / 2.0, 0.0), (0.055, height, 0.055), "Bark"))
        boxes.append(Box("", (s * x, height + 0.04, 0.0), (0.08, 0.06, 0.03), "Bark"))
    return boxes


def _cook_spit() -> list[Box]:
    # A carcass on a spit across the fire, a crank at one end.
    return _posts(0.62, 0.74) + [
        Box("", (0.0, 0.76, 0.0), (1.42, 0.035, 0.035), "Bark"),
        Box("", (0.74, 0.69, 0.0), (0.03, 0.14, 0.03), "Bark"),
        Box("", (0.0, 0.76, 0.0), (0.5, 0.2, 0.22), "Roast", taper=0.85),
        Box("", (-0.29, 0.78, 0.0), (0.1, 0.1, 0.09), "Roast"),
        Box("", (0.22, 0.68, 0.05), (0.05, 0.12, 0.05), "Roast"),
        Box("", (0.22, 0.68, -0.05), (0.05, 0.12, 0.05), "Roast"),
    ]


def _cook_pot() -> list[Box]:
    # A pot of stew hung from a bar over the fire: an iron body, the stew just under its rim.
    rim, low = 0.68, 0.42
    top = rim - 0.03
    boxes = _posts(0.55, 1.0) + [
        Box("", (0.0, 1.02, 0.0), (1.24, 0.035, 0.035), "Bark"),
        Box("", (0.0, 0.86, 0.0), (0.015, 0.32, 0.015), "Iron"),
        Box("", (0.0, (top + low) / 2.0, 0.0), (0.34, top - low, 0.34), "Iron", taper=1.1),
        Box("", (0.0, top + 0.004, 0.0), (0.33, 0.008, 0.33), "Stew"),
    ]
    boxes += [Box("", (s * 0.18, top + 0.015, 0.0), (0.025, 0.03, 0.38), "Iron") for s in (-1, 1)]
    boxes += [Box("", (0.0, top + 0.015, s * 0.18), (0.38, 0.03, 0.025), "Iron") for s in (-1, 1)]
    boxes.append(Box("", (0.0, rim + 0.04, 0.0), (0.4, 0.015, 0.015), "Iron"))  # the bail the hook takes
    return boxes


def _cook_fish() -> list[Box]:
    # Fish on sticks stood in the ground round the fire, leaning their catch to the heat.
    boxes = []
    for x, z in ((0.6, 0.0), (-0.6, 0.0), (0.0, 0.6), (0.0, -0.6)):
        boxes.append(Box("", (x, 0.36, z), (0.025, 0.72, 0.025), "Bark"))
        boxes.append(Box("", (x * 0.92, 0.6, z * 0.92), (0.06 if x == 0 else 0.04, 0.24, 0.04 if x == 0 else 0.06), "Roast", taper=0.6))
    return boxes


COOKS = {"spit": _cook_spit, "pot": _cook_pot, "fish": _cook_fish}


def check_cook(name: str, boxes: list[Box]) -> None:
    """What cooks over the fire keeps inside the seats round it (and stands on the ground)."""
    for b in boxes:
        (cx, cy, cz), (sx, sy, sz) = b.center, b.size
        wide = max(1.0, b.taper)
        if max(abs(cx) + sx * wide / 2.0, abs(cz) + sz * wide / 2.0) > COOK_HALF + 1e-6 or cy - sy / 2.0 < -1e-6:
            raise ValueError(f"cook {name} reaches past {COOK_HALF:g} m from the fire's middle, or below the ground")


# ----------------------------------------------------------------------------- a hawker's goods (Phase 49)
# What lies on the tray for each of the day's goods (tools/town_roster.py SHOWS). The origin is the middle of its foot on
# the tray, +Z away from the hawker's chest. Each keeps to a quarter of the tray: WARE_HALF_X across, WARE_HALF_Z along,
# and no taller than WARE_TALL (it stands before the hawker's chest). Drawn bolder than life, to be told apart from
# across a street.
WARE_HALF_X, WARE_HALF_Z, WARE_TALL = 0.145, 0.078, 0.22

WARE_MATERIALS = CARRY_MATERIALS | {
    "CoverBlue": (_srgb(0.2, 0.32, 0.62), 0.0, 0.8), "CoverGreen": (_srgb(0.2, 0.45, 0.24), 0.0, 0.8),
    "CoverBrown": (_srgb(0.52, 0.33, 0.16), 0.0, 0.8), "CoverBlack": (_srgb(0.2, 0.2, 0.22), 0.0, 0.8),
    "CoverViolet": (_srgb(0.46, 0.26, 0.58), 0.0, 0.8), "CoverRed": (_srgb(0.66, 0.2, 0.17), 0.0, 0.8),
    "Page": (_srgb(0.92, 0.88, 0.76), 0.0, 0.95), "Garnet": (_srgb(0.72, 0.1, 0.2), 0.1, 0.25),
    "Sapphire": (_srgb(0.16, 0.36, 0.86), 0.1, 0.25), "Ember": (_srgb(1.0, 0.48, 0.12), 0.0, 0.4),
    "Ore": (_srgb(0.36, 0.38, 0.48), 0.4, 0.6), "Plume": (_srgb(0.88, 0.86, 0.8), 0.0, 0.9),
    "Storm": (_srgb(0.36, 0.5, 0.7), 0.0, 0.8), "Draught": (_srgb(0.82, 0.16, 0.18), 0.1, 0.2),
    "Tonic": (_srgb(0.2, 0.4, 0.88), 0.1, 0.2), "Moonwell": (_srgb(0.66, 0.88, 0.94), 0.1, 0.15),
    "Linen": (_srgb(0.9, 0.88, 0.82), 0.0, 0.95), "Rune": (_srgb(0.32, 0.62, 0.72), 0.0, 0.8),
    "Wood": (_srgb(0.78, 0.63, 0.4), 0.0, 0.85), "Jade": (_srgb(0.22, 0.66, 0.44), 0.1, 0.3),
    "Velvet": (_srgb(0.36, 0.12, 0.2), 0.0, 0.95), "Spell": (_srgb(0.38, 0.28, 0.66), 0.0, 0.85),
    "Shawl": (_srgb(0.72, 0.54, 0.78), 0.0, 0.9),
}


def _w(x: float, y: float, z: float, sx: float, sy: float, sz: float, mat: str, taper: float = 1.0) -> Box:
    """A box standing at height y (its foot, not its middle)."""
    return Box("", (x, y + sy / 2.0, z), (sx, sy, sz), mat, taper=taper)


def _ware_book(cover: str) -> list[Box]:
    # One lying shut, its pages showing, and another leant up behind it with a clasp.
    return [_w(-0.04, 0.0, 0.015, 0.17, 0.012, 0.12, cover), _w(-0.035, 0.012, 0.015, 0.155, 0.035, 0.108, "Page"),
            _w(-0.04, 0.047, 0.015, 0.17, 0.012, 0.12, cover), _w(-0.122, 0.0, 0.015, 0.012, 0.059, 0.12, cover),
            _w(-0.04, 0.059, 0.015, 0.07, 0.003, 0.05, "Brass"),
            _w(0.1, 0.0, -0.01, 0.045, 0.17, 0.11, cover), _w(0.1, 0.005, 0.0, 0.03, 0.16, 0.105, "Page"),
            _w(0.1, 0.07, 0.046, 0.05, 0.03, 0.006, "Brass")]


def _ware_heap(mat: str, size: float, taper: float, tall: float = 1.0) -> list[Box]:
    # Seven lumps heaped in a shallow wooden dish.
    boxes = [_w(0.0, 0.0, 0.0, 0.26, 0.022, 0.145, "Bark")]
    for x, y, z, k in ((-0.075, 0, 0.03, 1.0), (0.0, 0, 0.035, 1.1), (0.078, 0, 0.025, 0.95), (-0.04, 0, -0.03, 1.05), (0.045, 0, -0.035, 1.0),
                       (-0.03, 1, 0.0, 0.95), (0.035, 1, 0.004, 0.9)):
        s = size * k
        boxes.append(_w(x, 0.022 + y * size * tall * 0.8, z, s, s * tall, s, mat, taper))
    return boxes


def _ware_hides() -> list[Box]:
    return [_w(0.0, 0.0, 0.0, 0.27, 0.035, 0.15, "Hide"), _w(0.005, 0.035, 0.0, 0.255, 0.012, 0.14, "Fur"),
            _w(-0.005, 0.047, 0.0, 0.26, 0.035, 0.145, "Bark"), _w(0.0, 0.082, 0.0, 0.25, 0.03, 0.14, "Hide"),
            _w(0.0, 0.0, 0.0, 0.02, 0.116, 0.153, "Cord")]


def _ware_feathers(mat: str, tip: str) -> list[Box]:
    # A jar with a spray of feathers standing in it, and a few more lying by.
    boxes = [_w(-0.06, 0.0, 0.0, 0.08, 0.07, 0.08, "Clay", 1.2)]
    for x, z, h in ((-0.095, 0.0, 0.12), (-0.07, 0.02, 0.145), (-0.045, -0.015, 0.15), (-0.02, 0.01, 0.125)):
        boxes += [_w(x, 0.06, z, 0.022, h * 0.75, 0.008, mat, 1.3), _w(x, 0.06 + h * 0.75, z, 0.028, h * 0.25, 0.008, tip, 0.3)]
    for i, z in enumerate((-0.045, 0.0, 0.045)):
        boxes += [_w(0.065, 0.004 * i, z, 0.1, 0.008, 0.026, mat), _w(0.127, 0.004 * i, z, 0.03, 0.008, 0.02, tip)]
    return boxes


def _ware_shafts() -> list[Box]:
    # A bundle of bare shafts, tied twice.
    boxes = [_w(0.0, y, z, 0.285, 0.018, 0.018, "Wood") for y, zs in ((0.0, (-0.05, -0.025, 0.0, 0.025, 0.05)), (0.02, (-0.036, -0.012, 0.012, 0.036)),
                                                                      (0.04, (-0.024, 0.0, 0.024))) for z in zs]
    return boxes + [_w(x, 0.0, 0.0, 0.016, 0.062, 0.124, "Cord", 0.6) for x in (-0.08, 0.08)]


def _ware_arrows() -> list[Box]:
    # A quiver lying down, the fletchings out of its mouth, glowing runes along it.
    boxes = [_w(-0.04, 0.0, 0.0, 0.18, 0.09, 0.09, "Hide"), _w(0.045, 0.0, 0.0, 0.02, 0.1, 0.1, "Bark"), _w(-0.125, 0.0, 0.0, 0.018, 0.1, 0.1, "Bark")]
    boxes += [_w(x, 0.03, 0.045, 0.02, 0.03, 0.006, "Rune") for x in (-0.09, -0.05, -0.01)]
    for y, z in ((0.02, -0.025), (0.02, 0.025), (0.055, 0.0), (0.055, -0.03), (0.055, 0.03)):
        boxes += [_w(0.085, y, z, 0.07, 0.007, 0.007, "Wood"), _w(0.11, y - 0.008, z, 0.05, 0.024, 0.006, "Rune")]
    return boxes


def _ware_bottles(mat: str) -> list[Box]:
    boxes = []
    for x, z, k in ((-0.09, 0.0, 1.0), (0.0, 0.02, 0.85), (0.09, -0.005, 1.0)):
        boxes += [_w(x, 0.0, z, 0.075 * k, 0.11 * k, 0.075 * k, mat, 0.75), _w(x, 0.11 * k, z, 0.028, 0.035, 0.028, mat),
                  _w(x, 0.11 * k + 0.035, z, 0.034, 0.022, 0.034, "Bark")]
    return boxes


def _ware_water() -> list[Box]:
    # A round-bellied flask with a silver collar.
    return [_w(0.0, 0.0, 0.0, 0.1, 0.03, 0.1, "Moonwell", 1.3), _w(0.0, 0.03, 0.0, 0.13, 0.05, 0.13, "Moonwell"),
            _w(0.0, 0.08, 0.0, 0.13, 0.04, 0.13, "Moonwell", 0.4), _w(0.0, 0.12, 0.0, 0.044, 0.045, 0.044, "Moonwell"),
            _w(0.0, 0.115, 0.0, 0.06, 0.014, 0.06, "Iron"), _w(0.0, 0.165, 0.0, 0.05, 0.022, 0.05, "Bark")]


def _ware_bandages() -> list[Box]:
    boxes = []
    for x, y, z in ((-0.085, 0.0, 0.0), (0.0, 0.0, 0.0), (0.085, 0.0, 0.0), (-0.042, 0.055, 0.0), (0.042, 0.055, 0.0)):
        boxes += [_w(x, y, z, 0.072, 0.054, 0.12, "Linen"), _w(x, y - 0.0005 if y else 0.0, z, 0.074, 0.056, 0.02, "Rune")]
    return boxes


def _ware_loaf() -> list[Box]:
    boxes = [_w(0.0, 0.0, 0.0, 0.26, 0.05, 0.14, "Loaf"), _w(0.0, 0.05, 0.0, 0.26, 0.045, 0.14, "Loaf", 0.65)]
    return boxes + [_w(x, 0.09, 0.0, 0.016, 0.009, 0.09, "Page") for x in (-0.05, 0.0, 0.05)]


def _ware_pack(body: str, flap: str) -> list[Box]:
    # A pack standing up, its flap buckled down over the front and a bedroll on top.
    return [_w(0.0, 0.0, -0.005, 0.2, 0.14, 0.1, body, 0.9), _w(0.0, 0.07, 0.048, 0.17, 0.07, 0.012, flap), _w(0.0, 0.135, 0.0, 0.19, 0.012, 0.1, flap),
            _w(0.0, 0.06, 0.056, 0.03, 0.03, 0.008, "Brass"), _w(0.0, 0.147, 0.0, 0.23, 0.05, 0.055, "Cloth" if body == "Hide" else "Sack"),
            _w(0.115, 0.01, 0.0, 0.04, 0.07, 0.07, body), _w(-0.115, 0.01, 0.0, 0.04, 0.07, 0.07, body)]


def _ware_neck(pendant: bool) -> list[Box]:
    # On a velvet bust: a jade drop on a chain, or a thick torc.
    boxes = [_w(0.0, 0.0, 0.0, 0.17, 0.02, 0.12, "Bark"), _w(0.0, 0.02, -0.01, 0.15, 0.15, 0.06, "Velvet", 0.5), _w(0.0, 0.17, -0.01, 0.05, 0.03, 0.045, "Velvet")]
    if pendant:
        boxes += [_w(x, y, 0.022, 0.014, 0.035, 0.01, "Brass") for x, y in ((-0.045, 0.125), (0.045, 0.125), (-0.028, 0.095), (0.028, 0.095))]
        return boxes + [_w(0.0, 0.045, 0.026, 0.05, 0.05, 0.02, "Jade", 0.5), _w(0.0, 0.09, 0.026, 0.022, 0.014, 0.018, "Brass")]
    return boxes + [_w(0.0, 0.06, 0.028, 0.1, 0.026, 0.022, "Jade"), _w(-0.052, 0.07, 0.024, 0.026, 0.065, 0.022, "Jade"),
                    _w(0.052, 0.07, 0.024, 0.026, 0.065, 0.022, "Jade"), _w(-0.052, 0.135, 0.024, 0.032, 0.018, 0.028, "Brass"),
                    _w(0.052, 0.135, 0.024, 0.032, 0.018, 0.028, "Brass")]


def _ware_ring(band: bool) -> list[Box]:
    # In an open case: a jade stone on a gold hoop, or a broad band of jade.
    boxes = [_w(0.0, 0.0, 0.0, 0.17, 0.045, 0.14, "Bark"), _w(0.0, 0.045, 0.005, 0.15, 0.01, 0.12, "Velvet"), _w(0.0, 0.045, -0.066, 0.17, 0.09, 0.014, "Bark")]
    hoop = "Jade" if band else "Brass"
    t = 0.03 if band else 0.016
    boxes += [_w(-0.035, 0.05, 0.005, 0.014, 0.065, t, hoop), _w(0.035, 0.05, 0.005, 0.014, 0.065, t, hoop), _w(0.0, 0.112, 0.005, 0.084, 0.014, t, hoop)]
    return boxes if band else boxes + [_w(0.0, 0.124, 0.005, 0.044, 0.035, 0.036, "Jade", 0.5)]


def _ware_folded(cloth: str, band: str, fringe: bool) -> list[Box]:
    # A garment folded square, a brooch (or a fringe) showing.
    boxes = [_w(0.0, 0.0, 0.0, 0.26, 0.04, 0.15, cloth), _w(0.0, 0.04, 0.0, 0.25, 0.008, 0.145, band), _w(0.0, 0.048, -0.004, 0.24, 0.035, 0.135, cloth),
             _w(0.0, 0.083, -0.008, 0.22, 0.03, 0.12, cloth, 0.85)]
    if fringe:
        return boxes + [_w(-0.1 + 0.025 * i, 0.02, 0.07, 0.01, 0.065, 0.012, band) for i in range(9)]
    return boxes + [_w(0.0, 0.11, 0.015, 0.05, 0.014, 0.05, "Brass", 0.7)]


WARES = {
    "book_blue": lambda: _ware_book("CoverBlue"), "book_green": lambda: _ware_book("CoverGreen"), "book_brown": lambda: _ware_book("CoverBrown"),
    "book_black": lambda: _ware_book("CoverBlack"), "book_violet": lambda: _ware_book("CoverViolet"), "book_red": lambda: _ware_book("CoverRed"),
    "ore": lambda: _ware_heap("Ore", 0.07, 0.6, 0.8), "garnets": lambda: _ware_heap("Garnet", 0.055, 0.7), "sapphires": lambda: _ware_heap("Sapphire", 0.055, 0.7),
    "cut_garnets": lambda: _ware_heap("Garnet", 0.05, 0.1, 1.3), "shards": lambda: _ware_heap("Ember", 0.042, 0.2, 1.9),
    "hides": _ware_hides, "feathers": lambda: _ware_feathers("Plume", "Hide"), "storm_feathers": lambda: _ware_feathers("Storm", "Plume"),
    "shafts": _ware_shafts, "arrows": _ware_arrows, "draughts": lambda: _ware_bottles("Draught"), "tonics": lambda: _ware_bottles("Tonic"),
    "water": _ware_water, "bandages": _ware_bandages, "loaf": _ware_loaf, "pack": lambda: _ware_pack("Hide", "Bark"),
    "haversack": lambda: _ware_pack("CoverGreen", "Hide"), "pendant": lambda: _ware_neck(True), "torc": lambda: _ware_neck(False),
    "cloak": lambda: _ware_folded("Spell", "Brass", False), "shawl": lambda: _ware_folded("Shawl", "Linen", True),
    "ring": lambda: _ware_ring(False), "band": lambda: _ware_ring(True),
}


def check_ware(name: str, boxes: list[Box]) -> None:
    for b in boxes:
        k = max(1.0, b.taper)
        low, high = b.center[1] - b.size[1] / 2, b.center[1] + b.size[1] / 2
        if (abs(b.center[0]) + b.size[0] * k / 2 > WARE_HALF_X + 1e-6 or abs(b.center[2]) + b.size[2] * k / 2 > WARE_HALF_Z + 1e-6
                or low < -0.001 or high > WARE_TALL + 1e-6):
            raise ValueError(f"ware {name} does not keep to its quarter of the tray ({b.center} {b.size})")


# ----------------------------------------------------------------------------- left by the fire (Phase 44)
# What a camp leaves by its fire from its day errands, standing on the ground: the origin is the middle of its foot
# on the ground, +Z toward the fire. The client stands copies of one side by side along X (STOCK_SPACING apart, the
# visual's scale with it), so each stays within STOCK_HALF_X of its middle across and STOCK_HALF_Z along: a woodpile
# grows into a longer one. (social.json camp.stock_radius keeps a pile's ring clear of the bedrolls and tents.)
STOCK_HALF_X = 0.34
STOCK_HALF_Z = 0.4
STOCK_FRAME = "Bark"  # the poles of the drying frames


def _stock_woodpile() -> list[Box]:
    # Split logs stacked three, two and one, their ends toward the next copy so a longer pile reads as one.
    rows = [(0.055, (-0.12, 0.0, 0.12)), (0.15, (-0.06, 0.06)), (0.245, (0.0,))]
    boxes = []
    for r, (y, zs) in enumerate(rows):
        for i, z in enumerate(zs):
            boxes.append(Box("", (0.02 * ((i + r) % 3 - 1), y, z), (0.62 - 0.03 * ((i + r) % 2), 0.11, 0.11), "Bark"))
    return boxes


def _frame(height: float) -> list[Box]:
    """Two forked poles and a bar across them, the bar at `height`."""
    boxes = []
    for x in (-0.3, 0.3):
        boxes.append(Box("", (x, height / 2.0, 0.0), (0.05, height, 0.05), STOCK_FRAME))
        boxes.append(Box("", (x, height + 0.04, 0.0), (0.07, 0.06, 0.03), STOCK_FRAME))  # the fork
    boxes.append(Box("", (0.0, height + 0.02, 0.0), (0.66, 0.04, 0.04), STOCK_FRAME))
    return boxes


def _stock_game() -> list[Box]:
    # A small deer hung from a frame by its tied hind legs to cure, head down, its pale belly to the fire.
    return _frame(0.92) + [
        Box("", (0.0, 0.86, 0.0), (0.12, 0.05, 0.08), "Cord"),
        Box("", (-0.04, 0.76, 0.0), (0.05, 0.18, 0.05), "Hide"),
        Box("", (0.04, 0.76, 0.0), (0.05, 0.18, 0.05), "Hide"),
        Box("", (0.0, 0.47, 0.0), (0.22, 0.42, 0.24), "Hide", taper=1.15),
        Box("", (0.0, 0.48, 0.11), (0.16, 0.34, 0.04), "Fur"),
        Box("", (0.0, 0.22, 0.0), (0.09, 0.12, 0.09), "Hide"),
        Box("", (0.0, 0.12, 0.02), (0.1, 0.1, 0.14), "Hide", taper=0.7),
    ]


def _stock_fish() -> list[Box]:
    # A drying rack: fish hung by their gills from the bar, tails down.
    boxes = _frame(0.8)
    for i, x in enumerate((-0.2, -0.07, 0.07, 0.2)):
        length = 0.28 - 0.04 * (i % 2)
        boxes.append(Box("", (x, 0.77, 0.0), (0.015, 0.05, 0.015), "Cord"))
        boxes.append(Box("", (x, 0.745 - length / 2.0, 0.0), (0.08, length, 0.04), "Scales", taper=0.75))
        boxes.append(Box("", (x, 0.72 - length, 0.0), (0.1, 0.05, 0.015), "Scales", taper=1.6))
    return boxes


def _stock_sack() -> list[Box]:
    # A full sack standing, tied at the neck.
    return [Box("", (0.0, 0.2, 0.0), (0.4, 0.4, 0.34), "Sack", taper=0.8),
            Box("", (0.0, 0.44, 0.0), (0.16, 0.1, 0.13), "Sack", taper=0.5),
            Box("", (0.0, 0.42, 0.0), (0.13, 0.03, 0.11), "Cord")]


def _stock_reeds() -> list[Box]:
    # A sheaf of reeds stood on end to dry, tied twice.
    boxes = []
    for i in range(9):
        x, z = 0.045 * (i % 3 - 1), 0.045 * (i // 3 - 1)
        h = 1.05 - 0.06 * ((i * 4) % 3)
        boxes.append(Box("", (x, h / 2.0, z), (0.028, h, 0.028), "Reed"))
    boxes += [Box("", (0.0, y, 0.0), (0.17, 0.04, 0.17), "Cord") for y in (0.32, 0.62)]
    return boxes


def _stock_rock() -> list[Box]:
    # A rock rolled up to sit on, a smaller one by it.
    return [Box("", (0.0, 0.22, 0.0), (0.6, 0.44, 0.5), "Rock", taper=0.8),
            Box("", (0.1, 0.48, 0.04), (0.34, 0.12, 0.3), "Rock", taper=0.6),
            Box("", (-0.2, 0.11, 0.24), (0.26, 0.22, 0.22), "Rock", taper=0.7)]


# Phase 57: what supper left, kept by the fire overnight for breakfast.
def _stock_bundle() -> list[Box]:
    # Cold meat or fish wrapped in a cloth on a flat stone, the cloth's corners knotted on top.
    boxes = [Box("", (0.0, 0.035, 0.0), (0.48, 0.07, 0.42), "Rock", taper=0.92),
             Box("", (0.0, 0.165, 0.0), (0.34, 0.19, 0.28), "Sack", taper=0.7),
             Box("", (0.0, 0.275, 0.0), (0.09, 0.04, 0.08), "Cord")]
    boxes += [Box("", (sx * 0.055, 0.315, sz * 0.045), (0.07, 0.06, 0.05), "Sack", taper=0.6) for sx, sz in ((-1, -1), (1, -1), (-1, 1), (1, 1))]
    return boxes


def _stock_potted() -> list[Box]:
    # The stew pot taken off its hook, its lid on against the rats and a stone on the lid.
    rim = 0.3
    boxes = [Box("", (s * 0.11, 0.02, z), (0.05, 0.04, 0.05), "Iron") for s in (-1, 1) for z in (-0.11, 0.11)]
    mid, tall = (rim + 0.04) / 2.0, rim - 0.04
    for sx, sz in ((0.4, 0.22), (0.22, 0.4), (0.32, 0.32)):  # (round, as the bucket is: crossed boxes)
        boxes += [Box("", (0.0, mid, 0.0), (sx, tall, sz), "Iron"), Box("", (0.0, rim + 0.012, 0.0), (sx - 0.04, 0.024, sz - 0.04), "Plank")]
    boxes += [Box("", (0.0, rim + 0.05, 0.0), (0.14, 0.055, 0.11), "Rock", taper=0.75),
              Box("", (0.0, rim - 0.03, 0.215), (0.34, 0.02, 0.02), "Iron")]  # the bail, folded down before it
    boxes += [Box("", (s * 0.18, rim - 0.03, 0.12), (0.02, 0.02, 0.2), "Iron") for s in (-1, 1)]
    return boxes


STOCKS = {"bundle": _stock_bundle, "potted": _stock_potted, "woodpile": _stock_woodpile, "game": _stock_game, "fish": _stock_fish, "sack": _stock_sack, "reeds": _stock_reeds,
          "rock": _stock_rock}


def check_stock(name: str, boxes: list[Box]) -> None:
    """A pile's copies stand side by side: each must keep within its place (and stand on the ground)."""
    for b in boxes:
        (cx, cy, cz), (sx, sy, sz) = b.center, b.size
        wide = max(1.0, b.taper)  # a taper over 1 widens the box's top (Box.geometry; PR #40 review)
        if abs(cx) + sx * wide / 2.0 > STOCK_HALF_X + 1e-6 or abs(cz) + sz * wide / 2.0 > STOCK_HALF_Z + 1e-6 or cy - sy / 2.0 < -1e-6:
            raise ValueError(f"stock {name} reaches past its place ({STOCK_HALF_X:g} x {STOCK_HALF_Z:g} m) or below the ground")


# ----------------------------------------------------------------------------- world props (Phase 25)

# (rgb, metallic, roughness[, glow]), linear colours (glTF): the rune stone glows (the scene's light
# does the lighting).
STONE_MATERIALS = {
    "Stone": ((0.2, 0.19, 0.17), 0.0, 0.9),
    "DarkStone": ((0.075, 0.07, 0.08), 0.0, 0.85),
    "Bronze": ((0.38, 0.22, 0.08), 0.6, 0.45),
    "Rune": ((0.12, 0.4, 1.0), 0.0, 0.4, (0.12, 0.4, 1.0)),
}


def _glyphs(x: float, y0: float, z_face, count: int, gap: float, axis: str = "z") -> list[Box]:
    """Rune glyphs up a face, alternating a bar and a cross: `z_face(y)` is the face's offset at height y
    (a tapered stone leans in), on the +/- `axis` sides."""
    out = []
    for k in range(count):
        y = y0 + k * gap
        d = z_face(y) + 0.012
        for sgn in (-1.0, 1.0):
            if axis == "z":
                out.append(Box("", (x, y, sgn * d), (0.34, 0.06, 0.03), "Rune"))
                if k % 2 == 0:
                    out.append(Box("", (x, y, sgn * d), (0.06, 0.3, 0.03), "Rune"))
            else:
                out.append(Box("", (x + sgn * d, y, 0.0), (0.03, 0.06, 0.34), "Rune"))
                if k % 2 == 0:
                    out.append(Box("", (x + sgn * d, y, 0.0), (0.03, 0.3, 0.06), "Rune"))
    return out


# The waystone plinth's bottom step, metres square: its half-diagonal within the 1.2 m collision.
PLINTH = 1.68


def waystone() -> list[Box]:
    """The cities' waystone: a tapered monolith on a stepped plinth, a bronze band, rune glyphs on all four
    faces, a glowing crystal on its cap and a small standing stone at each corner of the plinth (5.2 m tall)."""
    bottom, top, taper, w, dpt = 0.6, 4.4, 0.7, 1.2, 0.9

    def half_at(size: float):
        return lambda y: size * 0.5 * (1.0 - (1.0 - taper) * (y - bottom) / (top - bottom))
    # The plinth stays inside the prop's collision (a 1.2 m cylinder, tools/world_props.py): its bottom
    # step's corners reach 1.19 m from the middle, so no one walks into the stone.
    boxes = [Box("", (0, 0.15, 0), (PLINTH, 0.3, PLINTH), "Stone"), Box("", (0, 0.45, 0), (1.42, 0.3, 1.42), "Stone", taper=0.92),
             Box("", (0, (bottom + top) / 2, 0), (w, top - bottom, dpt), "DarkStone", taper=taper),
             Box("", (0, top + 0.15, 0), (0.95, 0.3, 0.72), "DarkStone", taper=0.5),
             Box("", (0, top + 0.55, 0), (0.32, 0.5, 0.32), "Rune", taper=0.3),
             Box("", (0, 1.2, 0), (w * 0.97 + 0.04, 0.18, dpt * 0.97 + 0.04), "Bronze")]
    boxes += _glyphs(0.0, 1.8, half_at(dpt), 4, 0.6)
    boxes += _glyphs(0.0, 2.1, half_at(w), 3, 0.7, axis="x")
    for sx in (-1.0, 1.0):
        for sz in (-1.0, 1.0):
            # On the corners of the plinth's bottom step, leaning on the top one.
            boxes.append(Box("", (sx * 0.73, 0.65, sz * 0.73), (0.14, 0.7, 0.14), "Stone", taper=0.55))
    return boxes


def zone_gate() -> list[Box]:
    """The gateway where a road leaves a zone: two stone pillars 7.8 m apart (the zone's two gate posts,
    tools/gen_world.py) under a lintel with a glowing keystone, runes up the pillars' faces. +Z is the road."""
    gap, ph = 3.9, 3.6

    def half_at(y: float) -> float:
        return 0.55 * (1.0 - 0.15 * (y - 0.6) / ph)
    boxes = []
    for sx in (-1.0, 1.0):
        x = sx * gap
        boxes += [Box("", (x, 0.3, 0), (1.5, 0.6, 1.5), "Stone"), Box("", (x, 0.6 + ph / 2, 0), (1.1, ph, 1.1), "Stone", taper=0.85),
                  Box("", (x, 0.6 + ph + 0.15, 0), (1.4, 0.3, 1.4), "DarkStone"),
                  Box("", (x, 1.0, 0), (1.18, 0.16, 1.18), "Bronze")]
        boxes += _glyphs(x, 1.6, half_at, 3, 0.8)
    boxes += [Box("", (0, 4.75, 0), (9.6, 0.5, 0.9), "DarkStone"), Box("", (0, 5.1, 0), (8.6, 0.2, 0.7), "Stone", taper=0.9),
              Box("", (0, 4.7, 0), (0.8, 0.8, 1.0), "Stone"), Box("", (0, 4.7, 0.51), (0.32, 0.32, 0.03), "Rune"),
              Box("", (0, 4.7, -0.51), (0.32, 0.32, 0.03), "Rune")]
    return boxes


PROPS = {"waystone": waystone, "zone_gate": zone_gate}


def footprint(boxes: list[Box]) -> float:
    """How far from the prop's middle its widest box reaches, along the ground (a box's base is its widest)."""
    return max(math.hypot(abs(b.center[0]) + b.size[0] / 2, abs(b.center[2]) + b.size[2] / 2) for b in boxes)


def check_footprint(name: str, boxes: list[Box]) -> None:
    """A prop that collides as one cylinder (tools/world_props.py) must not reach past it: what sticks out
    is stone anyone can walk into."""
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import world_props  # noqa: E402  (the props' collision lives there)
    if name not in world_props.PROPS:
        return
    radius = world_props.collision_radius(name)
    if footprint(boxes) > radius + 1e-6:
        raise ValueError(f"model {name} reaches {footprint(boxes):.2f} m from its middle, past its {radius:g} m collision")


def generate() -> dict[str, bytes]:
    out: dict[str, bytes] = {}
    for name, shape in HUMAN_SHAPES.items():
        out[f"{name}.glb"] = build_rigged(humanoid_rig(shape), humanoid_parts(shape), HUMAN_MATERIALS,
                                          humanoid_clips(shape["height"]))
    out["quadruped.glb"] = build_rigged(BEAST_RIG, beast_parts(), BEAST_MATERIALS, beast_clips())
    for name, boxes in ITEMS.items():
        used = {b.material for b in boxes}
        out[f"{name}.glb"] = build_static(name.capitalize(), boxes, {k: v for k, v in ITEM_MATERIALS.items() if k in used})
    for name, make in CARRIES.items():
        boxes = make()
        used = {b.material for b in boxes}
        out[f"carry_{name}.glb"] = build_static("Carry" + name.capitalize(), boxes,
                                                {k: v for k, v in CARRY_MATERIALS.items() if k in used})
    for name, make in PORTIONS.items():  # Phase 55
        boxes = make()
        used = {b.material for b in boxes}
        out[f"portion_{name}.glb"] = build_static("Portion" + name.capitalize(), boxes,
                                                  {k: v for k, v in CARRY_MATERIALS.items() if k in used})
    for name, make in COOKS.items():
        boxes = make()
        check_cook(name, boxes)
        used = {b.material for b in boxes}
        out[f"cook_{name}.glb"] = build_static("Cook" + name.capitalize(), boxes,
                                               {k: v for k, v in CARRY_MATERIALS.items() if k in used})
    for name, make in STOCKS.items():
        boxes = make()
        check_stock(name, boxes)
        used = {b.material for b in boxes}
        out[f"stock_{name}.glb"] = build_static("Stock" + name.capitalize(), boxes,
                                                {k: v for k, v in CARRY_MATERIALS.items() if k in used})
    for name, make in WARES.items():
        boxes = make()
        check_ware(name, boxes)
        used = {b.material for b in boxes}
        out[f"ware_{name}.glb"] = build_static("Ware" + name.title().replace("_", ""), boxes,
                                               {k: v for k, v in WARE_MATERIALS.items() if k in used})
    for name, make in PROPS.items():
        boxes = make()
        check_footprint(name, boxes)
        used = {b.material for b in boxes}
        out[f"{name}.glb"] = build_static(name.title().replace("_", ""), boxes, {k: v for k, v in STONE_MATERIALS.items() if k in used})
    return out


def main() -> int:
    check = "--check" in sys.argv[1:]
    files = generate()
    stale = []
    OUT.mkdir(parents=True, exist_ok=True)
    for name, data in files.items():
        path = OUT / name
        if check:
            if not path.exists() or path.read_bytes() != data:
                stale.append(name)
        else:
            path.write_bytes(data)
            print(f"wrote {path.relative_to(ROOT)} ({len(data)} bytes)")
    if stale:
        print("stale generated models (run python tools/gen_models.py): " + ", ".join(stale), file=sys.stderr)
        return 1
    if check:
        print(f"models up to date ({len(files)} files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
