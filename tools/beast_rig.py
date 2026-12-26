"""Posing a skinned GLB in plain Python: the engine under tools/gen_beast_clips.py (Phase 67).

It reads a GLB's skeleton and mesh, lets a motion pose the bones frame by frame (with feet that stay where they were
planted and a body that rests on the ground, not in it), and appends the result to the file as animation clips. What the
file held before is kept byte for byte: the clips go after it, and a note in the document says where it ended, so running
the generator again starts from the same original.

Axes are glTF's: Y up, the model faces +Z, its left is +X. Angles are degrees. A turn about +X nods the front down, about
+Y turns to the left, about +Z leans the top to the right. Standard library only, and deterministic."""
from __future__ import annotations

import json
import math
import struct
from pathlib import Path
from typing import Callable

Vec = tuple[float, float, float]
Quat = tuple[float, float, float, float]
IDENTITY: Quat = (0.0, 0.0, 0.0, 1.0)
FPS = 24
NOTE = "emberfall_clips"  # asset.extras key: where the original document ended


# ------------------------------------------------------------------------------------------------ math


def q_axis(axis: Vec, deg: float) -> Quat:
    h = math.radians(deg) / 2.0
    s = math.sin(h)
    return (axis[0] * s, axis[1] * s, axis[2] * s, math.cos(h))


def q_mul(a: Quat, b: Quat) -> Quat:
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)


def q_conj(a: Quat) -> Quat:
    return (-a[0], -a[1], -a[2], a[3])


def q_unit(a: Quat) -> Quat:
    n = math.sqrt(sum(c * c for c in a)) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n, a[3] / n)


def q_rot(q: Quat, v: Vec) -> Vec:
    x, y, z, w = q
    tx, ty, tz = 2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])
    return (v[0] + w * tx + y * tz - z * ty, v[1] + w * ty + z * tx - x * tz, v[2] + w * tz + x * ty - y * tx)


def q_euler(rx: float, ry: float, rz: float) -> Quat:
    """X first, then Y, then Z."""
    return q_mul(q_axis((0, 0, 1), rz), q_mul(q_axis((0, 1, 0), ry), q_axis((1, 0, 0), rx)))


def q_between(a: Vec, b: Vec) -> Quat:
    """The shortest turn that takes direction a to direction b."""
    la, lb = math.dist(a, (0, 0, 0)), math.dist(b, (0, 0, 0))
    if la < 1e-9 or lb < 1e-9:
        return IDENTITY
    d = sum(x * y for x, y in zip(a, b)) / (la * lb)
    c = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
    if d < -0.9999:
        return (1.0, 0.0, 0.0, 0.0)
    return q_unit((c[0] / (la * lb), c[1] / (la * lb), c[2] / (la * lb), 1.0 + d))


def q_slerp(a: Quat, b: Quat, t: float) -> Quat:
    if sum(x * y for x, y in zip(a, b)) < 0:
        b = (-b[0], -b[1], -b[2], -b[3])
    return q_unit(tuple(x + (y - x) * t for x, y in zip(a, b)))  # type: ignore[arg-type]


def add(a: Vec, b: Vec) -> Vec:
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a: Vec, b: Vec) -> Vec:
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def ease(t: float) -> float:
    t = min(1.0, max(0.0, t))
    return t * t * (3.0 - 2.0 * t)


def keys(t: float, *points: tuple[float, float]) -> float:
    """A value over time through (time, value) points, eased between them."""
    if t <= points[0][0]:
        return points[0][1]
    for (t0, v0), (t1, v1) in zip(points, points[1:]):
        if t <= t1:
            return v0 + (v1 - v0) * ease((t - t0) / max(1e-6, t1 - t0))
    return points[-1][1]


def wave(t: float, period: float, phase: float = 0.0) -> float:
    return math.sin((t / period + phase) * math.tau)


# ------------------------------------------------------------------------------------------------ the file


class Glb:
    """A GLB's document and its binary, without the clips this generator added before."""

    def __init__(self, data: bytes) -> None:
        magic, version, _total = struct.unpack_from("<4sII", data, 0)
        if magic != b"glTF" or version != 2:
            raise ValueError("not a glTF 2.0 binary")
        n = struct.unpack_from("<I", data, 12)[0]
        self.doc: dict = json.loads(data[20:20 + n])
        size = struct.unpack_from("<I", data, 20 + n)[0]
        self.bin = bytearray(data[28 + n:28 + n + size])
        note = self.doc.get("asset", {}).get("extras", {}).get(NOTE)
        if note:
            del self.bin[note["bin"]:]
            for key in ("accessors", "bufferViews", "animations"):
                del self.doc.setdefault(key, [])[note[key]:]
        else:
            self.doc["asset"].setdefault("extras", {})[NOTE] = {
                "bin": len(self.bin), "by": "tools/gen_beast_clips.py",
                **{k: len(self.doc.get(k, [])) for k in ("accessors", "bufferViews", "animations")}}
        self.doc.setdefault("animations", [])

    def read(self, index: int) -> list[tuple]:
        a = self.doc["accessors"][index]
        view = self.doc["bufferViews"][a["bufferView"]]
        n = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
        code, size = {5126: ("f", 4), 5123: ("H", 2), 5121: ("B", 1), 5125: ("I", 4)}[a["componentType"]]
        start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        stride = view.get("byteStride") or n * size
        out = [struct.unpack_from(f"<{n}{code}", self.bin, start + i * stride) for i in range(a["count"])]
        if a.get("normalized"):
            top = {5123: 65535.0, 5121: 255.0}[a["componentType"]]
            out = [tuple(c / top for c in row) for row in out]
        return out

    def write(self, rows: list[tuple], kind: str, bounds: bool = False) -> int:
        while len(self.bin) % 4:
            self.bin.append(0)
        flat = [c for row in rows for c in row]
        blob = struct.pack(f"<{len(flat)}f", *flat)
        self.doc["bufferViews"].append({"buffer": 0, "byteOffset": len(self.bin), "byteLength": len(blob)})
        self.bin.extend(blob)
        acc: dict = {"bufferView": len(self.doc["bufferViews"]) - 1, "componentType": 5126, "count": len(rows), "type": kind}
        if bounds:
            acc["min"], acc["max"] = [min(r[0] for r in rows)], [max(r[0] for r in rows)]
        self.doc["accessors"].append(acc)
        return len(self.doc["accessors"]) - 1

    def bytes(self) -> bytes:
        while len(self.bin) % 4:
            self.bin.append(0)
        self.doc["buffers"] = [{"byteLength": len(self.bin)}]
        if not self.doc["animations"]:
            del self.doc["animations"]
        text = json.dumps(self.doc, separators=(",", ":")).encode()
        text += b" " * (-len(text) % 4)
        total = 12 + 8 + len(text) + 8 + len(self.bin)
        return (struct.pack("<4sII", b"glTF", 2, total) + struct.pack("<I4s", len(text), b"JSON") + text
                + struct.pack("<I4s", len(self.bin), b"BIN\0") + bytes(self.bin))


# ------------------------------------------------------------------------------------------------ the rig


TRUNK = ("Spine", "Chest", "Body", "Abdomen")  # (and the root) what a body lies on


class Rig:
    """The skeleton at rest, the clips the file came with, and the skin (one point per spot, for ground contact)."""

    def __init__(self, glb: Glb) -> None:
        self.glb = glb
        nodes = glb.doc["nodes"]
        skin = glb.doc["skins"][0]
        self.node_of: dict[str, int] = {nodes[j]["name"]: j for j in skin["joints"]}
        names = {j: n for n, j in self.node_of.items()}
        above = {c: i for i, n in enumerate(nodes) for c in n.get("children", [])}
        self.parent: dict[str, str] = {n: names.get(above.get(j, -1), "") for n, j in self.node_of.items()}
        self.rest_loc: dict[str, Vec] = {n: tuple(nodes[j].get("translation", (0, 0, 0))) for n, j in self.node_of.items()}
        self.rest_rot: dict[str, Quat] = {n: tuple(nodes[j].get("rotation", IDENTITY)) for n, j in self.node_of.items()}
        self.order: list[str] = []
        while len(self.order) < len(self.parent):
            self.order += [n for n in self.parent if n not in self.order and (not self.parent[n] or self.parent[n] in self.order)]
        self.root = self.order[0]
        self.clips = {a["name"]: a for a in glb.doc["animations"]}
        self._skin(glb, skin, names)
        self.rest = Pose(self)
        spots = self.rest.points()
        self.height = max(p[1] for p in spots) - min(p[1] for p in spots)
        # What a step or a lunge is measured in: between its height and its length, so a crocodile's is not a hand's breadth.
        self.unit = 0.85 * math.sqrt(self.height * (max(p[2] for p in spots) - min(p[2] for p in spots)))

    def _skin(self, glb: Glb, skin: dict, names: dict[int, str]) -> None:
        inverse = glb.read(skin["inverseBindMatrices"])
        joints = [names[j] for j in skin["joints"]]
        spots: dict[tuple, list[tuple[str, Vec, float]]] = {}
        for mesh in glb.doc["meshes"]:
            for prim in mesh["primitives"]:
                at = prim["attributes"]
                if "JOINTS_0" not in at:
                    continue
                for p, js, ws in zip(glb.read(at["POSITION"]), glb.read(at["JOINTS_0"]), glb.read(at["WEIGHTS_0"])):
                    key = tuple(round(c, 3) for c in p)
                    if key in spots:
                        continue
                    row = []
                    for j, w in zip(js, ws):
                        if w > 0.02:
                            m = inverse[j]
                            row.append((joints[j], tuple(m[i] * p[0] + m[4 + i] * p[1] + m[8 + i] * p[2] + m[12 + i]
                                                         for i in range(3)), w))
                    total = sum(r[2] for r in row) or 1.0
                    spots[key] = [(b, v, w / total) for b, v, w in row]  # type: ignore[misc]
        self.skin = list(spots.values())
        # The points that mostly follow a bone of the trunk: what a body lies on.
        self.trunk = [i for i, row in enumerate(self.skin) if max(row, key=lambda r: r[2])[0] in (self.root, *TRUNK)]

    def has(self, bone: str) -> bool:
        return bone in self.parent

    def sample(self, clip: str, t: float) -> "Pose":
        """The pose a clip the file came with holds at time t (it loops)."""
        pose = Pose(self)
        a = self.clips[clip]
        by_node = {j: n for n, j in self.node_of.items()}
        for ch in a["channels"]:
            bone = by_node.get(ch["target"]["node"], "")
            if not bone or ch["target"]["path"] == "scale":
                continue
            s = a["samplers"][ch["sampler"]]
            cached = self._keys(s)
            times, values = cached
            at = t % times[-1] if times[-1] > 0 else 0.0
            lo = max(0, min(len(times) - 2, _bisect(times, at) - 1))
            if len(times) == 1:
                v0 = v1 = values[0]
                k = 0.0
            else:
                v0, v1 = values[lo], values[lo + 1]
                k = min(1.0, max(0.0, (at - times[lo]) / max(1e-9, times[lo + 1] - times[lo])))
            if ch["target"]["path"] == "rotation":
                pose.rot[bone] = q_slerp(v0, v1, k)
            else:
                pose.loc[bone] = tuple(x + (y - x) * k for x, y in zip(v0, v1))  # type: ignore[assignment]
        return pose

    def _keys(self, sampler: dict) -> tuple[list[float], list[tuple]]:
        cache = self.__dict__.setdefault("_cache", {})
        key = (sampler["input"], sampler["output"])
        if key not in cache:
            cache[key] = ([r[0] for r in self.glb.read(sampler["input"])], self.glb.read(sampler["output"]))
        return cache[key]


def _bisect(times: list[float], t: float) -> int:
    lo, hi = 0, len(times)
    while lo < hi:
        mid = (lo + hi) // 2
        if times[mid] <= t:
            lo = mid + 1
        else:
            hi = mid
    return lo


class Pose:
    """Where every bone is, against its parent. Starts at rest."""

    def __init__(self, rig: Rig) -> None:
        self.rig = rig
        self.loc = dict(rig.rest_loc)
        self.rot = dict(rig.rest_rot)

    def copy(self) -> "Pose":
        p = Pose(self.rig)
        p.loc, p.rot = dict(self.loc), dict(self.rot)
        return p

    def turn(self, bone: str, rx: float = 0.0, ry: float = 0.0, rz: float = 0.0) -> None:
        """Turns a bone about its joint, on its parent's axes. A bone the rig has not got is left out."""
        if bone in self.rot:
            self.rot[bone] = q_unit(q_mul(q_euler(rx, ry, rz), self.rot[bone]))

    def spread(self, bones: list[str], rx: float = 0.0, ry: float = 0.0, rz: float = 0.0) -> None:
        """Shares a turn out among a chain of bones."""
        got = [b for b in bones if b in self.rot]
        for b in got:
            self.turn(b, rx / len(got), ry / len(got), rz / len(got))

    def move(self, dx: float = 0.0, dy: float = 0.0, dz: float = 0.0, bone: str = "") -> None:
        """Moves the body, in units of the model's size (Rig.unit)."""
        b = bone or self.rig.root
        h = self.rig.unit
        self.loc[b] = add(self.loc[b], (dx * h, dy * h, dz * h))

    def mix(self, other: "Pose", k: float) -> None:
        for b in self.rot:
            self.rot[b] = q_slerp(self.rot[b], other.rot[b], k)
            self.loc[b] = tuple(x + (y - x) * k for x, y in zip(self.loc[b], other.loc[b]))  # type: ignore[assignment]

    def world(self) -> dict[str, tuple[Vec, Quat]]:
        out: dict[str, tuple[Vec, Quat]] = {}
        for b in self.rig.order:
            up = self.rig.parent[b]
            if up:
                p, q = out[up]
                out[b] = (add(p, q_rot(q, self.loc[b])), q_mul(q, self.rot[b]))
            else:
                out[b] = (self.loc[b], self.rot[b])
        return out

    def points(self) -> list[Vec]:
        w = self.world()
        out = []
        for spot in self.rig.skin:
            x = y = z = 0.0
            for bone, v, weight in spot:
                p, q = w[bone]
                r = q_rot(q, v)
                x += (p[0] + r[0]) * weight
                y += (p[1] + r[1]) * weight
                z += (p[2] + r[2]) * weight
            out.append((x, y, z))
        return out

    def rest_on_ground(self, at: float = 0.0, lying: float = 0.0) -> None:
        """Lifts or lowers the body until its lowest point touches the ground. `lying` (0..1): how far it lies on its trunk
        instead, or a dead dragon would be held up by the tip of a wing (which goes into the ground)."""
        spots = self.points()
        low = min(p[1] for p in spots)
        if lying > 0.0:
            trunk = min(spots[i][1] for i in self.rig.trunk)
            low += (trunk - low) * min(lying, 1.0)
        x, y, z = self.loc[self.rig.root]
        self.loc[self.rig.root] = (x, y - low + at, z)

    def reach(self, chain: list[str], foot: str, target: Vec, rounds: int = 14) -> None:
        """Bends a leg (its bones from the hip down) so the foot's joint comes to `target`, in the model's space."""
        chain = [b for b in chain if b in self.rot]
        for _ in range(rounds):
            for b in reversed(chain):
                w = self.world()
                end = w[foot][0]
                if math.dist(end, target) < 1e-4:
                    return
                at = w[b][0]
                turn = q_between(sub(end, at), sub(target, at))
                up = w[self.rig.parent[b]][1] if self.rig.parent[b] else IDENTITY
                self.rot[b] = q_unit(q_mul(q_mul(q_mul(q_conj(up), turn), up), self.rot[b]))

    def face(self, bone: str, world_rot: Quat) -> None:
        """Turns a bone so that it stands in the world as given (a foot flat on the ground, whatever its leg does)."""
        w = self.world()
        up = w[self.rig.parent[bone]][1] if self.rig.parent[bone] else IDENTITY
        self.rot[bone] = q_unit(q_mul(q_conj(up), world_rot))

    def plant(self, legs: list[tuple[list[str], str]], like: "Pose") -> None:
        """Puts these feet back where they stand in the pose `like`, whatever the body has done since."""
        there = like.world()
        for chain, foot in legs:
            self.reach(chain, foot, there[foot][0])
            self.face(foot, there[foot][1])


# ------------------------------------------------------------------------------------------------ writing clips

Motion = Callable[[float], Pose]


def add_clip(rig: Rig, name: str, seconds: float, motion: Motion, loop: bool = False) -> None:
    """Appends a clip: `motion` gives the pose at each time. A loop ends on the very pose it began with."""
    glb = rig.glb
    frames = max(2, round(seconds * FPS) + 1)
    times = [round(seconds * i / (frames - 1), 5) for i in range(frames)]
    poses = [motion(t) for t in times]
    if loop:
        poses[-1] = poses[0].copy()
    every = glb.write([(t,) for t in times], "SCALAR", True)
    once = glb.write([(0.0,)], "SCALAR", True)
    samplers: list[dict] = []
    channels: list[dict] = []
    for bone in rig.order:
        rots = [tuple(round(c, 5) + 0.0 for c in p.rot[bone]) for p in poses]
        for i in range(1, len(rots)):  # (the short way round between one key and the next)
            if sum(a * b for a, b in zip(rots[i - 1], rots[i])) < 0:
                rots[i] = tuple(-c + 0.0 for c in rots[i])
        locs = [tuple(round(c, 5) + 0.0 for c in p.loc[bone]) for p in poses]
        for path, rows, kind in (("rotation", rots, "VEC4"), ("translation", locs, "VEC3")):
            still = all(r == rows[0] for r in rows)
            samplers.append({"input": once if still else every, "interpolation": "LINEAR",
                             "output": glb.write(rows[:1] if still else rows, kind)})
            channels.append({"sampler": len(samplers) - 1, "target": {"node": rig.node_of[bone], "path": path}})
    glb.doc["animations"].append({"name": name, "samplers": samplers, "channels": channels})


def load(path: Path) -> Rig:
    return Rig(Glb(path.read_bytes()))
