#!/usr/bin/env python3
"""Phase 74: player bodies of our own for the races and genders the Polyfork pack has no model of.

A body is a build (where its 22 bones are), a head, hair and four outfits. The outfits and the bare face are reshaped from
Polyfork characters (CC BY 4.0, see client/assets/models/folk/LICENSE.txt); heads are recut and get ears, tusks, hair and
trimmings of our own (tools/folk_mesh.py holds the tools). Writes client/assets/models/folk/*.glb.

  python tools/gen_folk.py [name ...]    all of them, or those whose names begin so (docs/MODELS.md)
  python tools/gen_folk.py --check       fail if they are out of date: compares the marks kept in tools/folk_made.json, since
                                         two machines may differ in the last digit of what they work out"""
import hashlib
import json
import sys
from pathlib import Path

import numpy as np

import folk_mesh as f
from folk_mesh import MODELS, Shape, Source, carry, join

OUT = MODELS / "folk"
MADE = Path(__file__).with_name("folk_made.json")
_sources = {}


def source(name):
    if name not in _sources:
        s = _sources[name] = Source(MODELS / "polyfork" / f"{name}.glb")
        if s.joints != next(iter(_sources.values())).joints:  # (parts of several sources are bound to one skeleton by the bones' numbers)
            raise SystemExit(f"{name}: its bones are not those of the other sources, or in another order")
    return _sources[name]


def build(mid, left):
    """All bones from the middle ones and the left side's."""
    at = {k: np.array(v, float) for k, v in mid.items()}
    for k, v in left.items():
        at["Left" + k], at["Right" + k] = np.array(v, float), np.array([-v[0], v[1], v[2]])
    return at


def bump(x, mid, wide):
    return np.exp(-(((x - mid) / wide) ** 2))


def step(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


# ------------------------------------------------------------------------------------------------ the orc woman

ORC = build({"Hips": (0, 0.93, 0.022), "Spine": (0, 1.045, 0.026), "Spine1": (0, 1.17, 0.032), "Spine2": (0, 1.295, 0.02), "Neck": (0, 1.505, -0.012), "Head": (0, 1.59, -0.004)},
            {"Shoulder": (0.066, 1.452, -0.01), "Arm": (0.2, 1.452, -0.015), "ForeArm": (0.515, 1.449, -0.022), "Hand": (0.77, 1.446, -0.03),
             "UpLeg": (0.13, 0.902, 0.022), "Leg": (0.138, 0.512, 0.014), "Foot": (0.146, 0.118, 0.0), "ToeBase": (0.15, 0.025, 0.17)})
SKIN, SKIN_DARK, STUBBLE, HAIR, HAIR_LIGHT = "#80945c", "#687a4a", "#525c3c", "#2b2420", "#3d332c"
BONE, LEATHER, HIDE, FUR, FUR_DARK, IRON, IRON_DARK, BRASS = "#ddd2b4", "#6b4a30", "#8a6644", "#8d7f6c", "#6d6052", "#77757a", "#4b4a50", "#a07a3c"


def orc_head():
    """The knight's bare face, recut: a wide jaw, a heavy brow, a broad flat nose; ears, tusks and paint."""
    src = source("human_knight")
    m = src.meshes["body"].pick(slice(None))
    m.v, m.group, m.col = m.v.copy(), m.group.copy(), m.col.copy()
    o = src.at["Head"]

    def recut(v):
        x, y, z = v[:, 0].copy(), v[:, 1] - o[1], v[:, 2] - o[2]
        head = step(y, -0.03, 0.0)
        front = step(z, 0.0, 0.09)
        jaw = bump(y, 0.01, 0.045) * head
        chin = step(0.012 - y, 0, 0.03) * head
        v[:, 0] = x * (1 + 0.10 * jaw - 0.16 * chin + 0.06 * bump(y, 0.078, 0.02) * front - 0.05 * step(y, 0.11, 0.16))
        back = step(-z, 0.0, 0.1) * step(y, -0.02, 0.05)
        v[:, 0] *= 1 - 0.18 * back  # (the skull is a box: rounder behind)
        v[:, 1] += 0.012 * bump(x, 0, 0.06) * step(y, 0.12, 0.16) + 0.02 * back * step(0.05 - y, 0, 0.05)
        v[:, 2] += front * (0.010 * bump(y, -0.002, 0.02) * head + 0.009 * bump(y, 0.118, 0.012) - 0.004 * bump(y, 0.094, 0.01) * bump(np.abs(x), 0.045, 0.025))
        nose = front * bump(x, 0, 0.022) * bump(y, 0.055, 0.022)
        v[:, 0] += x * 0.55 * nose
        v[:, 2] -= 0.011 * nose
        eye = front * bump(y, 0.098, 0.02) * step(np.abs(x), 0.02, 0.07)
        v[:, 1] += 0.007 * eye
        return v
    m.warp(recut)
    m.dye({"#eccab6": SKIN, "#d8c285": STUBBLE, "#a4804b": "#1e1815", "#c8857d": "#5d4433", "#e2a69b": "#6d5038", "#95554d": "#2b1a14", "#d8ad98": "#5d7040",
           "#ece5dd": "#ddd6bd", "#492e22": "#dba63a", "#3d261c": "#1a1310"})
    m = carry(m, src.joints, src.at, ORC, {"Head": (1.13, 1.17), "Head_long": 1.24, "Neck": (1.42, 1.36), "Spine2": (1.42, 1.36)})
    hx, hy, hz = ORC["Head"]
    s = Shape(src.joints, lambda p: {"Head": 1.0})
    for d in (1, -1):
        # the ear: a long leaf, up and back, hollow in front
        root, tip = np.array([d * 0.093, hy + 0.098, hz + 0.004]), np.array([d * 0.196, hy + 0.172, hz - 0.085])
        low, top, back = root + [0, -0.038, 0.012], root + [d * 0.012, 0.034, 0.004], root + [d * 0.018, 0.0, -0.034]
        bulge, lobe = np.array([d * 0.140, hy + 0.158, hz - 0.036]), np.array([d * 0.136, hy + 0.092, hz - 0.026])
        pit = np.array([d * 0.116, hy + 0.115, hz - 0.026])
        order = 1 if d > 0 else -1
        for a, b, c in ((low, lobe, pit), (lobe, tip, pit), (tip, bulge, pit), (bulge, top, pit), (top, low, pit)):
            s.face([a, b, c][::order], SKIN_DARK)
        for a, b, c in ((lobe, low, back), (tip, lobe, back), (bulge, tip, back), (top, bulge, back)):
            s.face([a, b, c][::order], SKIN)
        # a ring through it
        ring = [np.array([d * 0.134, hy + 0.088, hz - 0.024]) + 0.013 * np.array([0, np.sin(t), np.cos(t)]) for t in np.arange(9) * 2 * np.pi / 8]
        s.tube(ring, [0.0028] * 9, BRASS, 4, (1, 0, 0), False, False)
        # the tusk, up from the lower lip
        at = np.array([d * 0.030, hy + 0.024, hz + 0.158])
        s.tube([at, at + [d * 0.004, 0.018, 0.007], at + [d * 0.006, 0.036, 0.004], at + [d * 0.004, 0.047, -0.002]], [0.0085, 0.0075, 0.0045, 0.0008], BONE, 5, (0, 0, 1))
    return join([m, s.mesh()])


def surface(mesh, start, ways):
    """How far the mesh's outermost face lies from `start` in each of `ways`."""
    a, b, c = mesh.v[:, 0], mesh.v[:, 1], mesh.v[:, 2]
    out = []
    for d in ways:
        e1, e2 = b - a, c - a
        h = np.cross(d, e2)
        det = (e1 * h).sum(1)
        ok = np.abs(det) > 1e-12
        inv = np.where(ok, 1 / np.where(ok, det, 1), 0)
        s = start - a
        u = (s * h).sum(1) * inv
        q = np.cross(s, e1)
        v = (q @ d) * inv
        t = (e2 * q).sum(1) * inv
        hit = ok & (u >= -1e-6) & (v >= -1e-6) & (u + v <= 1 + 1e-6) & (t > 0)
        out.append(t[hit].max() if hit.any() else 0.1)
    return np.array(out)


def plait(s, way, thick):
    """Two strands that cross: each swells where the other is thin."""
    for side in (1, -1):
        path, size = [], []
        for k, p in enumerate(way):
            swing = np.sin(k * np.pi / 2 + (0 if side > 0 else np.pi))
            r = thick * (1 - 0.45 * (k / len(way)) ** 2) * (0.6 if k == 0 else 1)
            path.append(p + np.array([0.43 * side * abs(swing) + 0.13 * side, 0, 0.23 * swing]) * thick)
            size.append((r * (0.82 + 0.25 * abs(swing)), r * (0.8 + 0.3 * (swing > 0))))
        s.tube(path, size, lambda i, j, side=side: HAIR if (i + (side > 0)) % 2 else HAIR_LIGHT, 6, (0, 0, 1), False)


def orc_hair(head):
    """Shaved at the sides; the top combed back in ridges to a tie high at the back, and a thick plait down from it."""
    joints = source("human_knight").joints
    hx, hy, hz = ORC["Head"]

    def bones(p):
        k = float(step(p[1], hy - 0.12, hy + 0.05))
        return {"Head": k, "Neck": (1 - k) * 0.5, "Spine2": (1 - k) * 0.5} if k < 1 else {"Head": 1.0}
    s = Shape(joints, bones)
    mid = np.array([0, hy + 0.085, hz + 0.0])
    rows = []
    n = 11
    for i in range(9):  # from the hairline over the crown to the tie
        t = i / 8
        polar = np.radians(48 + t * 100)  # 0: ahead, 90: up
        wide = np.radians([40, 46, 50, 52, 52, 49, 43, 33, 20][i])
        ways, lift = [], []
        for j in range(n):
            a = (j / (n - 1) * 2 - 1) * wide
            ways.append(np.array([np.sin(a), np.cos(a) * np.sin(polar), np.cos(a) * np.cos(polar)]))
            edge = 1 - abs(j / (n - 1) * 2 - 1) ** 4
            lift.append((0.004 + 0.034 * edge * (0.35 + 0.65 * min(1, t * 3))) + (0.006 if j % 2 else 0) * edge)
        r = surface(head, mid, ways)
        rows.append([mid + w * (q + k) for w, q, k in zip(ways, r, lift)])
    s.grid(rows, lambda i, j: HAIR if j % 2 else HAIR_LIGHT, smooth=False)
    s.face(rows[0], HAIR)
    tie = np.mean(rows[-1], axis=0)
    out = np.array([0, 0.45, -1.0])
    out /= np.linalg.norm(out)
    s.tube([tie - out * 0.03, tie + out * 0.004, tie + out * 0.03], [0.036, 0.03, 0.028], LEATHER, 8, (1, 0, 0), False)
    s.tube([tie + out * 0.008, tie + out * 0.02], [0.034, 0.034], BRASS, 8, (1, 0, 0), False)
    # the plait: up and over, then down the back
    way = [tie + out * 0.028, tie + out * 0.07 + [0, 0.012, 0]]
    y = way[-1][1]
    for k in range(12):
        t = (k + 1) / 12
        way.append(np.array([0, y - 0.018 - 0.44 * t, way[1][2] - 0.012 - 0.018 * np.sin(np.pi * t) + 0.012 * t]))
    plait(s, way, 0.030)
    end = way[-1]
    s.tube([end + [0, 0.018, 0], end - [0, 0.014, 0]], [0.026, 0.024], LEATHER, 7, (0, 0, 1), False)
    s.tube([end - [0, 0.012, 0], end - [0, 0.05, 0], end - [0, 0.1, -0.004]], [0.021, 0.024, 0.002], HAIR, 6, (0, 0, 1), False)
    for d in (1, -1):  # a small one before each ear, over the collarbone, with a bone bead
        p = [np.array([d * x, hy + yy, hz + z]) for x, yy, z in ((0.074, 0.192, 0.05), (0.094, 0.17, 0.055), (0.103, 0.135, 0.058), (0.105, 0.10, 0.06), (0.106, 0.065, 0.062), (0.104, 0.03, 0.066),
                                                                 (0.101, -0.005, 0.073), (0.098, -0.04, 0.084), (0.097, -0.072, 0.097), (0.098, -0.1, 0.11))]
        plait(s, p, 0.0135)
        s.tube([p[-1] + [0, 0.014, -0.004], p[-1] + [0, -0.016, 0.006]], [0.0155, 0.0155], BONE, 6, (0, 0, 1), False)
        s.tube([p[-1] + [0, -0.014, 0.006], p[-1] + [0, -0.05, 0.012]], [0.012, 0.002], HAIR, 5, (0, 0, 1), False)
    return s.mesh()


def figure(v):
    """A woman's shape for what was cut for a man: a waist, a chest, hips."""
    x, y, z = v[:, 0].copy(), v[:, 1].copy(), v[:, 2].copy()
    mid = 0.02
    trunk = step(0.34 - np.abs(x), 0, 0.12)
    v[:, 0] = x * (1 - trunk * (0.13 * bump(y, 1.13, 0.09) - 0.05 * bump(y, 0.9, 0.1)))
    v[:, 2] = mid + (z - mid) * (1 - trunk * 0.09 * bump(y, 1.13, 0.09))
    v[:, 2] += trunk * step(z, mid, 0.12) * 0.045 * bump(y, 1.325, 0.075) * bump(np.abs(x), 0.085, 0.085)
    return v


def fur_collar(joints, y, wide, deep, z=0.0, drop=0.085, tufts=22, front=0.35, seed=3, furs=(FUR, FUR_DARK, "#a09280"), big=1.0):
    """Tufts of fur in three rows round the shoulders, open at the throat. `front` is how far from the middle it begins."""
    rnd = np.random.default_rng(seed)
    s = Shape(joints, lambda p: {"Spine2": 1.0})
    for row in range(3):
        out, up = 0.62 + 0.19 * row, (0.052 - 0.036 * row) * big
        for k in range(tufts):
            a0, a1 = [front + (2 * np.pi - 2 * front) * (k + q + (row % 2) * 0.4) / (tufts + 0.4) for q in (-0.12, 1.12)]
            am, long = (a0 + a1) / 2, drop * rnd.uniform(0.8, 1.2)
            at = lambda a, o, h: np.array([np.sin(a) * wide * o, y + h - 0.035 * big * (abs(np.sin(a)) * o) ** 2, z + np.cos(a) * deep * o])  # noqa: E731
            top0, top1, tip = at(a0, out, up), at(a1, out, up), at(am + rnd.uniform(-0.05, 0.05), out + 0.36, up - long)
            ridge = at(am, out + 0.2, up + 0.012 * big)
            col = furs[int(rnd.integers(3))]
            s.face([top0, tip, ridge], col), s.face([ridge, tip, top1], furs[1] if col == furs[0] else col), s.face([top0, ridge, top1], col)
            s.face([top1, tip, top0], furs[1])
    return s.mesh()


KNIGHT = {"all": (1.16, 1.12), "Hips": (1.2, 1.14), "Spine": (1.14, 1.12), "Spine1": (1.14, 1.12), "Spine2": (1.2, 1.14), "Shoulder": (1.2, 1.2), "Arm": (1.28, 1.24),
          "ForeArm": (1.26, 1.24), "Hand": (1.2, 1.2), "UpLeg": (1.22, 1.2), "Leg": (1.24, 1.2), "Foot": (1.18, 1.18)}
WARRIOR = {"all": (0.88, 0.9), "Hips": (0.93, 0.92), "Spine": (0.88, 0.9), "Spine1": (0.86, 0.9), "Spine2": (0.86, 0.9), "Shoulder": (0.86, 0.88), "Arm": (0.8, 0.82),
           "ForeArm": (0.82, 0.84), "Hand": (0.86, 0.86), "UpLeg": (0.92, 0.92), "Leg": (0.88, 0.88), "Foot": (0.88, 0.88)}
SHADOW = {"all": (1.3, 1.24), "Hips": (1.2, 1.08), "Spine": (1.36, 1.2), "Spine1": (1.38, 1.14), "Spine2": (1.36, 1.12), "Shoulder": (1.35, 1.3), "Arm": (1.5, 1.45),
          "ForeArm": (1.45, 1.42), "Hand": (1.3, 1.3), "UpLeg": (1.34, 1.3), "Leg": (1.34, 1.28), "Foot": (1.22, 1.2)}
MAGE = {"all": (1.2, 1.18), "Hips": (1.2, 1.16), "Spine": (1.2, 1.16), "Spine1": (1.24, 1.2), "Spine2": (1.3, 1.24), "Shoulder": (1.32, 1.3), "Arm": (1.42, 1.38),
        "ForeArm": (1.3, 1.28), "Hand": (1.24, 1.24), "UpLeg": (1.24, 1.16), "Leg": (1.24, 1.16), "Foot": (1.2, 1.2)}


def worn(model, names, wide, dye, shaped=False, at=None):
    src = source(model)
    out = {n: carry(src.meshes[n], src.joints, src.at, at or ORC, wide).dye(dye) for n in names}
    if shaped:
        for m in out.values():
            m.warp(figure)
    return out


def limbs(model, wide, dye, at=None):
    """The bare arms, hands, belly and legs of a model, without its head."""
    src = source(model)
    m = src.meshes["body"]
    head = [src.joints.index("Head"), src.joints.index("Neck")]
    edge = 0.11 * min(1.0, src.at["Head"][1] / 1.5)
    keep = (np.where(np.isin(m.jo, head), m.we, 0).sum(axis=2).mean(axis=1) < 0.3) & (np.abs(m.v[:, :, 0]).max(axis=1) + (m.v[:, :, 1].max(axis=1) < src.at["Spine2"][1]) > edge)
    return carry(m.pick(keep), src.joints, src.at, at or ORC, wide).dye(dye)


KILT = {"#a78462": HIDE, "#452e1c": "#3a2719", "#7c5a3d": LEATHER, "#65452e": "#53381f"}


def orc_plate():
    out = worn("human_knight", ("armour", "belt", "gauntlets", "boots"), KNIGHT,
               {"#9fa3aa": IRON, "#6e492e": LEATHER, "#5c402e": "#4a3222", "#22262a": "#2a2523", "#3b3835": IRON_DARK})
    out |= worn("orc_warrior", ("kilt",), WARRIOR | {"Hips": (1.13, 1.24), "UpLeg": (1.1, 1.2)}, {"#a78462": "#6e2f26", "#452e1c": "#2c1714", "#7c5a3d": "#55241e", "#65452e": BRASS})
    out["pelt"] = fur_collar(source("human_knight").joints, 1.545, 0.17, 0.15, -0.005)
    return out


def orc_chain():
    out = worn("orc_warrior", ("kilt", "armour", "gorget", "harness", "pauldrons", "belt", "bracers", "leg-wraps", "boots"), WARRIOR,
               KILT | {"#85807a": "#8a8681", "#76553b": LEATHER, "#764f2e": LEATHER, "#8c6a47": HIDE}, True)
    out["body"] = limbs("orc_warrior", WARRIOR, {"#697a49": SKIN, "#55623b": SKIN_DARK}).warp(figure)
    return out


def orc_leather():
    out = worn("human_assassin", ("trousers", "jerkin", "harness", "bracers", "pauldrons", "gloves", "knee-pads", "boots"), SHADOW,
               {"#5a5c65": "#4b3b2e", "#66696e": LEATHER, "#45474b": "#3a2719", "#5c5351": "#3f2c1e", "#a7a39c": BONE, "#6e7177": HIDE, "#7c6c65": SKIN, "#5a4b47": LEATHER,
                "#4f515a": "#4a3524", "#222226": "#241a14"})
    out |= worn("orc_hunter", ("loincloth", "belt"), {"all": (0.84, 0.9)}, {})
    out["pelt"] = fur_collar(source("human_knight").joints, 1.53, 0.165, 0.145, -0.005, 0.1, 20, 0.5, 5)
    return out


def orc_cloth():
    out = worn("elf_mage", ("robe", "sash", "shoes"), MAGE, {"#c49a49": HIDE, "#734589": "#7a3527", "#7e4980": "#8a4030", "#49265a": "#4a1f1a", "#865a8a": "#935040", "#693d72": "#3a2a20",
                                                             "#9b8580": LEATHER, "#554947": "#3a2719"})
    out["body"] = limbs("elf_mage", MAGE, {"#e0bba3": SKIN, "#d6a991": SKIN, "#b49b79": SKIN_DARK})
    out["pelt"] = fur_collar(source("human_knight").joints, 1.53, 0.15, 0.135, -0.002, 0.08, 20, 0.3, 7)
    return out


def orc_look():
    head = orc_head()
    return {"body": head, "hair": orc_hair(head)}


OUTFITS = {"orc_woman_cloth": orc_cloth, "orc_woman_leather": orc_leather, "orc_woman_chain": orc_chain, "orc_woman_plate": orc_plate}


def everyone():
    from folk_people import GIRTH, PEOPLE
    return {n: (ORC, orc_look, fn) for n, fn in OUTFITS.items()} | PEOPLE, sorted(GIRTH)


def made_from(sources):
    """A mark of these tools and of every model they take from."""
    h = hashlib.sha256()
    for name in ("folk_mesh.py", "folk_people.py", "gen_folk.py"):
        h.update(Path(__file__).with_name(name).read_text(encoding="utf-8").encode("utf-8"))
    for name in sources:
        h.update(name.encode("utf-8") + (MODELS / "polyfork" / f"{name}.glb").read_bytes())
    return h.hexdigest()


def marks():
    return {p.stem: hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(OUT.glob("*.glb"))}


def main():
    people, sources = everyone()
    if "--check" in sys.argv[1:]:
        made = json.loads(MADE.read_text(encoding="utf-8")) if MADE.exists() else {}
        ok = made == {"made_from": made_from(sources), "models": marks()} and set(made["models"]) == set(people)
        print("gen_folk: up to date" if ok else "gen_folk: STALE: run python tools/gen_folk.py, then tools/armor_fit.py")
        return 0 if ok else 1
    OUT.mkdir(exist_ok=True)
    base = source("orc_warrior")
    heads = {}
    asked = sys.argv[1:]
    for name, (at, look, fn) in people.items():
        if asked and not any(name.startswith(a) for a in asked):
            continue
        if look not in heads:
            heads[look] = look()
        parts = fn()
        body = join([heads[look]["body"]] + ([parts.pop("body")] if "body" in parts else []))
        parts = {"body": body} | parts | {n: m for n, m in heads[look].items() if n != "body"}
        size = f.write(OUT / f"{name}.glb", base, at, parts, {"made_by": "tools/gen_folk.py"})
        print(name, size // 1024, "KiB", sum(len(m.v) for m in parts.values()), "triangles")
    if not asked:  # (a part of them leaves the mark out of date, so that all are made before they are committed)
        MADE.write_text(json.dumps({"made_from": made_from(sources), "models": marks()}, indent=1) + "\n", encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.modules["gen_folk"] = sys.modules["__main__"]  # (folk_people builds on this very module)
    sys.exit(main())
