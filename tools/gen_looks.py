#!/usr/bin/env python3
"""Phase 75: writes the heads a player may choose from: client/data/looks/<race>_<gender>.json.

A file holds one people's faces, hair, beards and markings (tools/folk_looks.py makes them) as packed triangles, the colours
they are painted in, and what is skin on each of the bodies they go on. The client puts one head together of them
(client/scripts/world/head_mesh.gd). What may be chosen, in which order and under what name is content/looks.json.

  python tools/gen_looks.py [name ...]   all of them, or those whose names begin so (docs/MODELS.md)
  python tools/gen_looks.py --check      fail if they are out of date: compares the marks kept in tools/looks_made.json"""
import base64
import colorsys
import hashlib
import json
import sys
import zlib
from collections import Counter
from pathlib import Path

import numpy as np

from folk_mesh import MODELS, Source, hexa

HERE = Path(__file__).resolve().parent
CLIENT = HERE.parent / "client"
OUT = CLIENT / "data" / "looks"
MADE = HERE / "looks_made.json"
STEP = 1e-4  # metres to a unit of a stored place
FACES = 5


def pack(a, kind):
    raw = np.asarray(a).astype(kind).tobytes()
    return base64.b64encode(zlib.compress(raw, 9)).decode()


def normals(m):
    n = np.cross(m.v[:, 1] - m.v[:, 0], m.v[:, 2] - m.v[:, 0])
    s = np.zeros((int(m.group.max()) + 1, 3))
    np.add.at(s, m.group.reshape(-1), np.repeat(n, 3, axis=0))
    s /= np.maximum(np.linalg.norm(s, axis=1), 1e-12)[:, None]
    return s[m.group]


def packed(m, palette, bones, joints):
    """One part: its corners (place, normal, colour, bones), each once, and its triangles (wound as Godot does: clockwise)."""
    flat = np.linalg.norm(np.cross(m.v[:, 1] - m.v[:, 0], m.v[:, 2] - m.v[:, 0]), axis=1) > 1e-10
    m = m.pick(flat)
    n = normals(m).reshape(-1, 3)
    col = np.array([palette.setdefault(hexa(c), len(palette)) for c in m.col])
    jo, we = m.jo.reshape(-1, 4), m.we.reshape(-1, 4)
    share = np.round(we / we.sum(axis=1)[:, None] * 255).astype(int)
    share[:, 0] += 255 - share.sum(axis=1)
    ids = np.array([[bones.setdefault(joints[j], len(bones)) if w > 0 else 0 for j, w in zip(js, ws)] for js, ws in zip(jo, share)])
    rows = np.concatenate([np.round(m.v.reshape(-1, 3) / STEP), np.round(n * 127), np.repeat(col, 3)[:, None], ids, share], axis=1).astype(int)
    assert np.abs(rows[:, :3]).max() < 32768 and len(palette) <= 64
    # in the order of their first use, so that neighbours lie together
    _u, first, inv = np.unique(rows, axis=0, return_index=True, return_inverse=True)
    order = np.argsort(first)
    rank = np.empty_like(order)
    rank[order] = np.arange(len(order))
    rows, tri = rows[first[order]], rank[inv.reshape(-1)].reshape(-1, 3)[:, ::-1]
    assert len(rows) < 65536
    return {"n": len(rows), "t": len(tri), "at": pack(rows[:, :3], "<i2"), "up": pack(rows[:, 3:6], "i1"), "col": pack(rows[:, 6], "u1"),
            "bones": pack(rows[:, 7:11], "u1"), "shares": pack(rows[:, 11:15], "u1"), "tri": pack(tri, "<u2")}


def body_skin(path):
    """The colours of a body's own skin below the head, the plain one first."""
    s = Source(path)
    b = s.meshes["body"]
    from folk_looks import CUT, share
    c = Counter(hexa(x) for x in b.col[share(b, "Head", "Neck") < CUT])
    if not c:
        return []
    rgb8 = lambda t: [int(t[i:i + 2], 16) / 255 for i in (1, 3, 5)]  # noqa: E731
    main = c.most_common(1)[0][0]
    h0, _s0, v0 = colorsys.rgb_to_hsv(*rgb8(main))
    out = [main]
    for t, _n in sorted(c.items(), key=lambda q: (-q[1], q[0])):
        h, _s, v = colorsys.rgb_to_hsv(*rgb8(t))
        if t != main and min(abs(h - h0), 1 - abs(h - h0)) < 0.07 and 0.55 < v / v0 < 1.12:
            out.append(t)
    return out


def bodies(name, visuals):
    race, gender = name.rsplit("_", 1)
    r = visuals["races"][race][gender]
    ids = sorted({o["model"] for o in r["outfits"].values()} | {r["model"]})
    return {i: body_skin(CLIENT / visuals["models"][i]["scene"].removeprefix("res://")) for i in ids}


ANGLES, RINGS = 48, 17
DOWN = ((0.0, -0.06), (0.25, None), (0.5, None), (1.0, 0.95))  # a mask's height, and where that is on a head (None: mouth, eyes)


def mask_socket(people, i):
    """Where a mask lies on face `i`: rings round the head from under the chin to the top of the forehead, with its mouth a
    quarter up and its eyes half way (client/scripts/world/armor_mesh.gd bent)."""
    from folk_looks import features, of_ears, roles, share
    face, b = people.face(i), people.box
    names = roles(face, people.table)
    eye, mouth, _nose = features(face, names, b)
    on = face.pick((share(face, "Head") >= 0.5) & ~of_ears(b.norm(face.v)))
    pts = []
    for tri in on.v:
        n = int(np.clip(np.ceil(np.ptp(tri, axis=0).max() / (0.03 * b.half)), 1, 40))
        x, y = np.meshgrid(np.arange(n + 1), np.arange(n + 1))
        ok = x + y <= n
        pts.append(tri[0] + (tri[1] - tri[0]) * (x[ok] / n)[:, None] + (tri[2] - tri[0]) * (y[ok] / n)[:, None])
    pts = np.concatenate(pts)
    axis = b.mid[2]
    turn = np.arctan2(pts[:, 2] - axis, pts[:, 0]) / (2 * np.pi) * ANGLES
    far = np.hypot(pts[:, 0], pts[:, 2] - axis)
    at = np.interp(np.arange(RINGS) / (RINGS - 1), [d[0] for d in DOWN], [DOWN[0][1], mouth, eye[1], DOWN[3][1]])
    high = (pts[:, 1] - b.chin) / b.high
    # The furthest out in each narrow band and direction, then of those next to one another.
    bands = np.concatenate([[at[0] - 0.06], (at[1:] + at[:-1]) / 2, [at[-1] + 0.06]])
    row, col = np.searchsorted(bands, high) - 1, np.round(turn).astype(int) % ANGLES
    here = (row >= 0) & (row < RINGS)
    fine = np.zeros((RINGS, ANGLES))
    np.maximum.at(fine, (row[here], col[here]), far[here])
    wide = np.max([np.roll(fine, k, axis=1) for k in (-1, 0, 1)], axis=0)
    reach = np.max([wide, np.vstack([wide[1:], wide[-1:]]), np.vstack([wide[:1], wide[:-1]])], axis=0)
    for r in range(RINGS):  # (a gap takes what lies nearest on its ring, or on the next)
        if not reach[r].any():
            reach[r] = reach[r - 1] if r else 0
        got = np.nonzero(reach[r])[0]
        for a in np.nonzero(reach[r] == 0)[0]:
            reach[r, a] = reach[r, got[np.argmin(np.abs((got - a + ANGLES / 2) % ANGLES - ANGLES / 2))]] if len(got) else 0
    if not reach[0].any():
        reach[0] = reach[1]
    assert reach.min() > 0, (people.name, i)
    r4 = lambda v: [round(float(x), 4) for x in v]  # noqa: E731
    return {"kind": "tube", "bone": "Head", "axes": [[1, 0, 0], [0, 0, 1]], "along": [0, round(float(b.high), 4), 0], "size": round(float(b.half), 4),
            "mid": [r4((0, b.chin + y * b.high, axis)) for y in at], "reach": [r4(r) for r in reach],
            "eye": round(float(np.degrees(np.arctan2(eye[0], eye[2]))), 1)}


def head_socket(b):
    """Where headgear sits, as tools/armor_fit.py measures a body's own head."""
    mid = (b.chin + b.crown) / 2
    return {"kind": "box", "bone": "Head", "mid": [0, round(mid, 4), round(b.brow - b.half, 4)],
            "reach": [round(float(x), 4) for x in (b.half, b.half, mid - b.chin, b.crown - mid, b.brow - b.half - b.nape, b.half)]}


def build(people, visuals):
    from folk_looks import CUT, marking
    from gen_folk import source
    joints = source("human_knight").joints
    palette, bones, parts, scalp, jaw = {}, {"Head": 0}, {}, {}, {}
    # The colours that change come first, in the palette's order.
    for c in people.tones.values():
        palette.setdefault(c, len(palette))
    for c in people.hair:
        palette.setdefault(c, len(palette))
    for i in range(FACES):
        face = people.face(i)
        parts[f"face:{i}"] = packed(face, palette, bones, joints)
        for k in people.kinds:
            m = marking(people, face, k)
            if m is not None:
                parts[f"mark:{i}:{k}"] = packed(m, palette, bones, joints)
    for s in people.styles:
        m, scalp[s] = people.hair_of(s)
        if m is not None and len(m.v):
            parts[f"hair:{s}"] = packed(m, palette, bones, joints)
    for s in people.beards:
        m, jaw[s] = people.beard_of(s)
        if m is not None and len(m.v):
            parts[f"beard:{s}"] = packed(m, palette, bones, joints)
    role = {c: n for n, c in reversed(list(people.tones.items()))} | {c: f"hair{k}" for k, c in enumerate(people.hair)}
    b = people.box
    return {"people": people.name, "step": STEP, "bones": [[n, *(round(float(x), 5) for x in people.folk.at[n])] for n in bones],
            "colours": [[c, role.get(c, "")] for c in palette], "scalp": scalp, "jaw": jaw, "marks": people.kinds,
            "cut": CUT, "sockets": {"head": head_socket(b)} | {f"mask:{i}": mask_socket(people, i) for i in range(FACES)},
            "bodies": bodies(people.name, visuals), "parts": parts}


def made_from():
    """A mark of all that the files are made from."""
    h = hashlib.sha256()
    files = [HERE / n for n in ("gen_looks.py", "folk_looks.py", "gen_folk.py", "folk_people.py", "folk_mesh.py", "armor_fit.py")]
    for p in files:
        h.update(p.read_bytes().replace(b"\r\n", b"\n"))
    v = json.loads((CLIENT / "data" / "visuals.json").read_text(encoding="utf-8"))
    on = {}  # model -> its file
    for race in v["races"].values():
        for g in ("male", "female"):
            on |= {o["model"]: v["models"][o["model"]]["scene"] for o in [*race[g]["outfits"].values(), race[g]]}
    scenes = set(on.values())
    h.update(json.dumps([v["races"], on], sort_keys=True).encode())
    for p in sorted({CLIENT / s.removeprefix("res://") for s in scenes} | set((MODELS / "polyfork").glob("*.glb"))):
        h.update(p.name.encode() + p.read_bytes())
    return h.hexdigest()


def marks():
    return {p.stem: hashlib.sha256(p.read_bytes().replace(b"\r\n", b"\n")).hexdigest() for p in sorted(OUT.glob("*.json"))}


def main():
    if "--check" in sys.argv[1:]:
        kept = json.loads(MADE.read_text(encoding="utf-8")) if MADE.exists() else {}
        ok = kept == {"made_from": made_from(), "looks": marks()}
        print("gen_looks: up to date" if ok else "gen_looks: STALE: run python tools/gen_looks.py, then tools/sync_client_content.py")
        return 0 if ok else 1
    sys.modules.setdefault("gen_folk", __import__("gen_folk"))
    from folk_looks import make
    OUT.mkdir(parents=True, exist_ok=True)
    visuals = json.loads((CLIENT / "data" / "visuals.json").read_text(encoding="utf-8"))
    asked = sys.argv[1:]
    for name, people in make().items():
        if asked and not any(name.startswith(a) for a in asked):
            continue
        d = build(people, visuals)
        text = json.dumps(d, separators=(",", ":"), sort_keys=True) + "\n"
        (OUT / f"{name}.json").write_text(text, encoding="utf-8", newline="\n")
        print(f"{name}: {len(d['parts'])} parts, {sum(q['t'] for q in d['parts'].values())} triangles, {len(d['colours'])} colours, {len(text) // 1024} KB")
    if not asked:
        MADE.write_text(json.dumps({"made_from": made_from(), "looks": marks()}, indent=1) + "\n", encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
