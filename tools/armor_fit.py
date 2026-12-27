#!/usr/bin/env python3
"""Phase 72: measure every player body so that one set of armour pieces fits them all.

The pieces (tools/blender/build_armor.py) are modelled once, around sockets of unit size. This tool reads the
player models named in content/appearance.json, measures where each socket sits on each of them, and writes
client/data/armor_fit.json, from which the client bends the pieces to the body (client/scripts/world/armor_mesh.gd).

Two kinds of socket (all in the model's own space, metres, Y up, +Z ahead, +X its left):
- "box": a middle and how far one unit reaches each way ([-x, +x, -y, +y, -z, +z]), turned `turn` degrees about Z;
- "tube": rings along a limb or round the waist; each ring has a middle and its reach in ANGLES directions, from the
  convex outline of what is worn underneath, so that a cuff or a belt lies on the clothes and never inside them.
A body's hands and feet are also cut out as thin shells ("glove", "sole"), skinned like the body: gloves and shoes.

Usage: python3 tools/armor_fit.py [--check]     (needs numpy)"""
import argparse
import base64
import json
import struct
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "client" / "data" / "armor_fit.json"
ANGLES = 24

# What a model wears already that a worn piece of ours takes the place of (mesh nodes, after "garment-").
HIDES = {
    "head": ["helmet", "hat", "hair"],
    "shoulders": ["pauldrons", "pauldron", "mantle", "capelet", "pelt"],
    "hands": ["bracers", "gauntlets", "gloves", "wraps", "arm-wraps"],
    "waist": ["belt", "sash"],
    "feet": ["boots", "shoes", "slippers", "sandals"],
    "face": ["beard", "mask", "glasses"],  # (only under a helmet that closes over the face)
}
# A hood that is up is a hat; one that lies on the shoulders stays.
HIDES_OF = {"polyfork_human_assassin": {"head": ["hood"]}}
LOOSE = {"robe", "coat", "tunic", "tabard", "cape", "kilt", "loincloth", "stole", "sash", "capelet", "pelt", "bag", "book",
         "pouches", "scrolls", "beard", "hair", "hood", "mantle", "necklace", "baldric"}


def load(path):
    raw = path.read_bytes()
    n = struct.unpack("<I", raw[12:16])[0]
    g = json.loads(raw[20:20 + n])
    blob = raw[28 + n:]
    kinds = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
    width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}

    def read(i):
        a = g["accessors"][i]
        v = g["bufferViews"][a["bufferView"]]
        dt, w = np.dtype(kinds[a["componentType"]]), width[a["type"]]
        at = v.get("byteOffset", 0) + a.get("byteOffset", 0)
        step = v.get("byteStride", 0) or dt.itemsize * w
        rows = np.ndarray((a["count"], w), dtype=dt, buffer=blob, offset=at, strides=(step, dt.itemsize))
        out = rows.astype(np.float64)
        return out / np.iinfo(dt).max if a.get("normalized") else out

    parent = {c: i for i, x in enumerate(g["nodes"]) for c in x.get("children", [])}
    joints = [g["nodes"][j]["name"] for j in g["skins"][0]["joints"]]
    at = {}
    for j in g["skins"][0]["joints"]:
        p, k = np.zeros(3), j
        while k is not None:
            x = g["nodes"][k]
            if x.get("rotation", [0, 0, 0, 1])[3] < 0.9999 or x.get("matrix"):
                raise SystemExit(f"{path.name}: the bone {x.get('name')} rests turned; the fit only knows straight ones")
            p += np.array(x.get("translation", [0, 0, 0]), float)
            k = parent.get(k)
        at[g["nodes"][j]["name"]] = p
    meshes = {}
    for x in g["nodes"]:
        if "mesh" not in x or "skin" not in x:
            continue
        pos, tri, jo, we, base = [], [], [], [], 0
        for p in g["meshes"][x["mesh"]]["primitives"]:
            a = p["attributes"]
            v = read(a["POSITION"])
            pos.append(v), jo.append(read(a["JOINTS_0"]).astype(int)), we.append(read(a["WEIGHTS_0"]))
            tri.append(read(p["indices"]).astype(int).reshape(-1, 3) + base)
            base += len(v)
        meshes[x["name"].removeprefix("garment-")] = [np.concatenate(a) for a in (pos, tri, jo, we)]
    return joints, at, meshes


class Body:
    def __init__(self, model_id, path):
        self.id = model_id
        self.joints, self.at, self.meshes = load(path)
        self.hides = {slot: [m for m in names + HIDES_OF.get(model_id, {}).get(slot, []) if m in self.meshes]
                      for slot, names in HIDES.items()}
        self.tall = max(m[0][:, 1].max() for m in self.meshes.values())

    def bone_share(self, mesh, bones):
        """How much of each vertex follows any of `bones`."""
        _p, _t, jo, we = self.meshes[mesh]
        ids = [self.joints.index(b) for b in bones]
        return (we * np.isin(jo, ids)).sum(axis=1)

    def points(self, meshes, bones, share=0.5):
        """The surface of the triangles that follow `bones`, as points no further apart than about 6 mm."""
        out = [np.zeros((0, 3))]
        for m in meshes:
            pos, tri, _j, _w = self.meshes[m]
            keep = self.bone_share(m, bones)[tri].mean(axis=1) >= share
            for a, b, c in pos[tri[keep]]:
                n = int(np.clip(np.ceil(max(np.linalg.norm(b - a), np.linalg.norm(c - a), np.linalg.norm(c - b)) / 0.006), 1, 60))
                i, j = np.meshgrid(np.arange(n + 1), np.arange(n + 1))
                on = i + j <= n
                u, v = (i[on] / n)[:, None], (j[on] / n)[:, None]
                out.append(a + (b - a) * u + (c - a) * v)
        return np.concatenate(out)


def hull(p):
    """The convex outline of 2D points, anticlockwise: the furthest point in each of 48 directions."""
    t = np.arange(48) * 2 * np.pi / 48
    far = p[np.argmax(p @ np.stack([np.cos(t), np.sin(t)]), axis=0)]
    keep = [i for i in range(48) if np.linalg.norm(far[i] - far[i - 1]) > 1e-6]
    return far[keep] if len(keep) >= 3 else far[:1].repeat(3, axis=0)


def reach(outline, mid):
    """How far the outline lies from `mid` in each of ANGLES directions (0: the ring's first axis)."""
    out = np.zeros(ANGLES)
    n = len(outline)
    for k in range(ANGLES):
        t = 2 * np.pi * k / ANGLES
        d = np.array([np.cos(t), np.sin(t)])
        for i in range(n):
            a, e = outline[i] - mid, outline[(i + 1) % n] - outline[i]
            det = d[0] * -e[1] + d[1] * e[0]
            if abs(det) < 1e-12:
                continue
            r = (a[0] * -e[1] + a[1] * e[0]) / det
            s = (d[0] * a[1] - d[1] * a[0]) / det
            if r > 0 and -1e-6 <= s <= 1 + 1e-6:
                out[k] = max(out[k], r)
    return out


def tube(pts, a, b, rings, axes, cap, band):
    """Rings from `a` to `b`; `axes` are the two directions across. A ring wider than `cap` metres (a wide sleeve, a
    robe's hem) is drawn in to it: the piece is then worn underneath."""
    along = (b - a) / np.linalg.norm(b - a)
    mids, reaches = [], []
    for i in range(rings):
        c = a + (b - a) * i / (rings - 1)
        near = pts[np.abs((pts - c) @ along) <= band]
        flat = np.stack([(near - c) @ axes[0], (near - c) @ axes[1]], axis=1)
        flat = flat[np.linalg.norm(flat, axis=1) < cap * 2.2]
        if len(flat) < 8:
            mids.append(None), reaches.append(None)
            continue
        h = hull(flat)
        m = (h.min(axis=0) + h.max(axis=0)) / 2
        r = np.minimum(reach(h, m), cap)
        mids.append(c + axes[0] * m[0] + axes[1] * m[1])
        reaches.append(r)
    good = [i for i, r in enumerate(reaches) if r is not None]
    if not good:
        raise SystemExit("a socket found nothing to lie on")
    for i in range(rings):  # (a ring over nothing takes its nearest neighbour's shape)
        if reaches[i] is None:
            k = min(good, key=lambda g: abs(g - i))
            mids[i] = mids[k] + (b - a) * (i - k) / (rings - 1)
            reaches[i] = reaches[k]
    return {"mid": [r4(m) for m in mids], "reach": [r4(r) for r in reaches], "size": r4(float(np.mean([r.mean() for r in reaches])))}


def r4(v):
    return round(float(v), 4) if np.isscalar(v) else [round(float(x), 4) for x in v]


def pack(a, kind):
    return base64.b64encode(np.asarray(a, dtype=kind).tobytes()).decode()


def shell(body, meshes, bones, out_by, keep):
    """The triangles of `meshes` on `bones`, moved outwards: {pos, tri, bones, weights}. keep(middle) says which."""
    pos, tri, jo, we = [], [], [], []
    for m in meshes:
        p, t, j, w = body.meshes[m]
        on = body.bone_share(m, bones)[t].mean(axis=1) >= 0.5
        t = t[on]
        t = t[[keep(p[x].mean(axis=0)) for x in t]] if len(t) else t
        # Corners that share a place move together: one normal for each place.
        key = {}
        ids = np.array([key.setdefault(tuple(np.round(p[v], 4)), len(key)) for v in t.ravel()], int).reshape(-1, 3)
        ids = ids[(ids[:, 0] != ids[:, 1]) & (ids[:, 1] != ids[:, 2]) & (ids[:, 0] != ids[:, 2])] if len(ids) else ids
        first = {}
        for v in t.ravel():
            first.setdefault(key[tuple(np.round(p[v], 4))], v)
        spots = [first[i] for i in range(len(key))]
        q = p[spots]
        n = np.zeros_like(q)
        for a, b, c in ids:
            f = np.cross(q[b] - q[a], q[c] - q[a])
            n[[a, b, c]] += f
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        base = sum(len(x) for x in pos)
        pos.append(q + n * out_by), tri.append(ids + base), jo.append(j[spots]), we.append(w[spots])
    p, t, j, w = (np.concatenate(a) for a in (pos, tri, jo, we))
    order = np.argsort(-w, axis=1)[:, :4]
    j, w = np.take_along_axis(j, order, axis=1), np.take_along_axis(w, order, axis=1)
    w /= np.maximum(w.sum(axis=1, keepdims=True), 1e-9)
    return {"pos": pack(p, "<f4"), "tri": pack(t, "<i4"), "bones": pack(j, "<i4"), "weights": pack(w, "<f4")}, len(t)


def measure(body):
    at, k = body.at, body.tall / 1.8
    X, Y, Z = np.eye(3)
    on = [m for m in body.meshes]
    out = {"joints": body.joints, "hides": {s: ["garment-" + m for m in v] for s, v in body.hides.items()}, "size": r4(k)}
    sockets = {}

    # ---- head: the bare skull, from the chin (-1) to the crown (+1). Many models have only a face under their hair, so
    # what is missing follows from the face: a skull is about 1.28 times as long, and 1.32 as high, as it is wide.
    skin = body.points([m for m in ("body", "mask") if m in on], ["Head"], 0.6)
    line = skin[np.abs(skin[:, 0]) < 0.03 * k]
    top = skin[:, 1].max()
    nose = line[line[:, 1] > at["Head"][1] - 0.02 * k]
    brow = float(np.percentile(nose[nose[:, 1] > top - 0.35 * (top - nose[:, 1].min())][:, 2], 97))
    chin = float(line[line[:, 2] > brow - 0.035 * k][:, 1].min())
    half = 0.09 * k
    for _ in range(4):  # (the width of the front of the face, which is as deep as it is wide: the ears lie behind it)
        face = skin[(skin[:, 1] > chin + 0.45 * (top - chin)) & (skin[:, 2] > brow - 0.95 * half)]
        half = float(np.percentile(np.abs(face[:, 0]), 98.5))
    chin = max(chin, float(top) - 2.9 * half)  # (never down the neck)
    bald = line[(line[:, 1] > top - 0.5 * half) & (line[:, 2] < brow - 1.2 * half)]
    crown = float(top) if len(bald) else max(float(top), chin + 2.64 * half)
    nape = min(brow - 2.56 * half, float(np.percentile(skin[np.abs(skin[:, 0]) < 0.05 * k][:, 2], 1)))
    mid_y, mid_z = (chin + crown) / 2, brow - half
    sockets["head"] = {"kind": "box", "bone": "Head", "mid": r4([0, mid_y, mid_z]),
                       "reach": r4([half, half, mid_y - chin, crown - mid_y, mid_z - nape, half])}
    out["_head"] = [r4(v) for v in (chin, crown, half, brow, nape)]

    # ---- shoulders: the ball of the shoulder, as it is with the arm hanging down
    worn = [m for m in on if m not in body.hides["shoulders"] and m not in ("hair", "beard", "necklace")]
    arm, elbow = at["LeftArm"], at["LeftForeArm"]
    long = np.linalg.norm(elbow - arm)
    ball = body.points(worn, ["LeftArm", "LeftShoulder", "Spine2"], 0.6)
    ball = ball[(ball[:, 0] > arm[0] - 0.05 * long) & (ball[:, 0] < arm[0] + 0.45 * long)]
    up = float(np.percentile(ball[:, 1], 99) - arm[1])
    fore, aft = float(np.percentile(ball[:, 2], 98) - arm[2]), float(arm[2] - np.percentile(ball[:, 2], 2))
    for side, sign in (("Left", 1), ("Right", -1)):
        m = arm * np.array([sign, 1, 1])
        sockets["shoulder_" + side[0].lower()] = {
            "kind": "box", "bone": side + "Arm", "mid": r4(m), "turn": 72.0 * sign, "mirror": sign < 0,
            "reach": r4([up, up, up, up, aft, fore])}

    # ---- forearms: rings from the elbow to the wrist, over a tight sleeve or under a wide one
    for side, sign in (("Left", 1), ("Right", -1)):
        a, b = at[side + "ForeArm"], at[side + "Hand"]
        pts = body.points([m for m in on if m not in body.hides["hands"] and m not in LOOSE] + [m for m in ("tunic",) if m in on],
                          [side + "ForeArm", side + "Hand", side + "Arm"], 0.5)
        old = body.points(body.hides["hands"], [side + "ForeArm", side + "Hand"], 0.5) if body.hides["hands"] else pts[:0]
        both = np.concatenate([pts, old])
        wrist = both[np.abs((both - b)[:, 0]) < 0.02 * k]
        thick = float(np.percentile(np.linalg.norm((wrist - wrist.mean(axis=0))[:, 1:], axis=1), 90)) if len(wrist) else 0.04 * k
        # What our cuff takes the place of may cover a gap in the arm: the cuff then reaches as far.
        start = 0.42
        if len(old):
            inner = np.percentile(np.abs(old[:, 0]), 1)
            start = float(np.clip((inner - abs(a[0])) / (abs(b[0]) - abs(a[0])), -0.1, 0.42))
        lo = a + (b - a) * start
        sockets["cuff_" + side[0].lower()] = {"kind": "tube", "bone": side + "ForeArm", "axes": [r4(Y * 1.0), r4(Z * 1.0)], "along": r4(b - lo),
                                              **tube(both, lo, b, 5, (Y, Z), thick * 1.9, 0.012 * k)}
        hand = body.points([m for m in ["body"] + body.hides["hands"]], [side + "Hand"], 0.6)
        lo_h, hi_h = np.percentile(hand, 2, axis=0), np.percentile(hand, 98, axis=0)
        mid = (lo_h + hi_h) / 2
        r = (hi_h - lo_h) / 2
        sockets["hand_" + side[0].lower()] = {"kind": "box", "bone": side + "Hand", "mid": r4(mid), "mirror": sign < 0,
                                              "reach": r4([r[0], r[0], r[1], r[1], r[2], r[2]])}

    # ---- waist: over everything but a cape and what hangs from the old belt
    old = body.hides["waist"]
    skip = set(old) | {"cape", "pouches", "book", "scrolls", "bag", "hair", "beard", "baldric", "back-panel"}
    if "belt" in old:
        ring = body.meshes["belt"][0]
        level = float(np.median(ring[np.abs(ring[:, 0]) > np.abs(ring[:, 0]).max() * 0.7][:, 1]))
    else:
        level = float((at["Hips"][1] + at["Spine"][1] * 2) / 3)
    trunk = body.points([m for m in on if m not in skip], ["Hips", "Spine", "Spine1", "Spine2", "LeftUpLeg", "RightUpLeg"], 0.5)
    tall = 0.05 * k
    a, b = np.array([0, level - tall, 0]), np.array([0, level + tall, 0])
    sockets["waist"] = {"kind": "tube", "bone": "Hips" if level < at["Spine"][1] + 0.03 * k else "Spine", "axes": [r4(X * 1.0), r4(Z * 1.0)],
                        "along": r4(b - a), **tube(trunk, a, b, 3, (X, Z), 0.6 * k, 0.012 * k)}

    # ---- shins and feet
    for side in ("Left", "Right"):
        s, out_x = side[0].lower(), 1.0 if side == "Left" else -1.0
        knee, ankle = at[side + "Leg"], at[side + "Foot"]
        legs = [m for m in on if m not in LOOSE and m not in body.hides["feet"]]
        pts = body.points(legs + body.hides["feet"], [side + "Leg", side + "Foot"], 0.5)
        top = 0.55  # of the shin
        if body.hides["feet"]:
            old = body.points(body.hides["feet"], [side + "Leg", side + "Foot", side + "ToeBase"], 0.5)
            top = float(np.clip((np.percentile(old[:, 1], 99.5) + 0.01 * k - ankle[1]) / (knee[1] - ankle[1]), 0.45, 0.95))
        hi = ankle + (knee - ankle) * top
        ring = pts[np.abs(pts[:, 1] - ankle[1]) < 0.02 * k]
        thick = float(np.percentile(np.linalg.norm((ring - np.median(ring, axis=0))[:, [0, 2]], axis=1), 80)) if len(ring) else 0.05 * k
        sockets["shin_" + s] = {"kind": "tube", "bone": side + "Leg", "axes": [r4(X * out_x), r4(Z * 1.0)], "along": r4(hi - ankle),
                                **tube(pts, ankle, hi, 5, (X * out_x, Z), thick * 2.2, 0.014 * k)}
        foot = body.points(["body"] + body.hides["feet"] + [m for m in ("armour",) if m in on], [side + "Foot", side + "ToeBase"], 0.5)
        foot = foot[foot[:, 1] < ankle[1] + 0.03 * k]
        lo_f, hi_f = np.percentile(foot, 0.5, axis=0), np.percentile(foot, 99.5, axis=0)
        mid, r = (lo_f + hi_f) / 2, (hi_f - lo_f) / 2
        sockets["foot_" + s] = {"kind": "box", "bone": side + "Foot", "mid": r4(mid), "mirror": side == "Right",
                                "reach": r4([r[0], r[0], r[1], r[1], r[2], r[2]])}
    out["sockets"] = sockets

    # ---- gloves and shoes: the hands and feet themselves, a little larger
    own = [m for m in ("gauntlets", "gloves", "body") if m in on and body.points([m], ["LeftHand"], 0.6).size]
    out["glove"], n_hand = shell(body, own, ["LeftHand", "RightHand"], 0.009 * k, lambda m: True)
    shoes = [m for m in ("boots", "shoes", "slippers") if m in on] or ["body"]
    level = {s: at[s + "Foot"][1] for s in ("Left", "Right")}
    out["sole"], n_foot = shell(body, shoes, ["LeftFoot", "RightFoot", "LeftToeBase", "RightToeBase", "LeftLeg", "RightLeg"], 0.011 * k,
                                lambda m: m[1] < level["Left"] + 0.03 * k)
    out["_counts"] = [own, n_hand, shoes, n_foot]
    return out


def bodies():
    look = json.loads((ROOT / "content" / "appearance.json").read_text(encoding="utf-8"))
    models = {m["id"]: m for m in json.loads((ROOT / "content" / "models.json").read_text(encoding="utf-8"))["models"]}
    used = set()

    def walk(v):
        if isinstance(v, dict):
            if isinstance(v.get("model"), str):
                used.add(v["model"])
            for x in v.values():
                walk(x)
    for r in look["races"]:
        walk(r)
    return [Body(m, ROOT / "client" / models[m]["scene"].removeprefix("res://")) for m in sorted(used)]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true", help="fail if the file is out of date")
    ap.add_argument("--show", action="store_true", help="print what was measured")
    args = ap.parse_args()
    doc = {}
    for b in bodies():
        m = measure(b)
        extra = {k: m.pop(k) for k in list(m) if k.startswith("_")}
        doc[b.id] = m
        if args.show:
            print(b.id, extra)
            for n, s in m["sockets"].items():
                if n.endswith("_r"):
                    continue
                print("   ", n, s["bone"], s["reach"] if s["kind"] == "box" else (s["size"], [(min(r), max(r)) for r in s["reach"]]))
    text = ('{\n"_comment": "GENERATED by tools/armor_fit.py from the player models. Do not edit.",\n"angles": %d,\n"bodies": {\n' % ANGLES
            + ",\n".join(f"{json.dumps(k)}: {json.dumps(v, separators=(',', ':'), sort_keys=True)}" for k, v in doc.items()) + "\n}\n}\n")
    if args.check:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != text:
            print("armor_fit: client/data/armor_fit.json is out of date: run python3 tools/armor_fit.py", file=sys.stderr)
            return 1
        print(f"armor_fit: up to date ({len(doc)} bodies)")
        return 0
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"armor_fit: {len(doc)} bodies, {len(text) // 1024} KiB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
