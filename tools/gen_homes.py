#!/usr/bin/env python3
"""Writes content/homes.json (what homes are for sale, how each is laid out, and every piece of furniture) from tools/homes.py.
Run tools/gen_items.py and tools/gen_halls.py before it, tools/sync_client_content.py after.

  py tools/gen_homes.py          # write
  py tools/gen_homes.py --check  # exit 1 if the committed file is stale
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from halls import HALLS  # noqa: E402
from homes import DOOR, E, HALL_ROOM, HOMES, N, RULES, S, W, WALL, rows  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "content" / "homes.json"
LEAST = 0.6  # no shorter stretch of wall is worth hanging anything on


def r(v: float) -> float:
    return round(float(v), 4)


def outer_walls(h: dict) -> dict[str, tuple]:
    """The inner face of each wall round a home: (which way it runs, where it is, from, to, which way it looks)."""
    x, z = h["size"][0] / 2, h["size"][1] / 2
    return {"north": ("x", -z, -x, x, S), "south": ("x", z, -x, x, N), "west": ("z", -x, -z, z, E), "east": ("z", x, -z, z, W)}


def hearth(h: dict) -> tuple[float, float, float, float]:
    """The box of a home's hearth: (x, z, half x, half z)."""
    wall, at, half, deep = h["hearth"]
    runs, where, *_ = outer_walls(h)[wall]
    mid = where + (deep / 2 if where < 0 else -deep / 2)
    return (at, mid, half, deep / 2) if runs == "x" else (mid, at, deep / 2, half)


def hangings(h: dict) -> list[dict]:
    """The stretches of wall with nothing in them: what a picture may hang on."""
    faces = [(*face, [(at - half, at + half) for wall, at, half, *_ in [*h["windows"], h["hearth"]] if wall == name]) for name, face in outer_walls(h).items()]
    faces[1][5].append((-DOOR - 0.3, DOOR + 0.3))
    for a, b, hx, hz in h["inner"]:
        if hx > hz:
            faces += [("x", b - hz, a - hx, a + hx, N, []), ("x", b + hz, a - hx, a + hx, S, [])]
        else:
            faces += [("z", a - hx, b - hz, b + hz, W, []), ("z", a + hx, b - hz, b + hz, E, [])]
    out = []
    for runs, where, lo, hi, yaw, holes in faces:
        for a, b, hx, hz in h["inner"]:  # where another wall meets this one
            along, half, across, deep = (a, hx, b, hz) if runs == "x" else (b, hz, a, hx)
            if abs(across - where) <= deep + 0.02 and half < 0.5:
                holes = [*holes, (along - half, along + half)]
            elif abs(across - where) < deep + 0.02 and not (lo >= along - half - 0.01 and hi <= along + half + 0.01):
                holes = [*holes, (along - half, along + half)]
        parts = [(lo, hi)]
        for a, b in holes:
            parts = [q for c, d in parts for q in ((c, min(d, a)), (max(c, b), d)) if q[1] - q[0] >= LEAST]
        for a, b in parts:
            out.append({"x0": r(a), "z0": r(where), "x1": r(b), "z1": r(where), "yaw": r(yaw)} if runs == "x" else
                       {"x0": r(where), "z0": r(a), "x1": r(where), "z1": r(b), "yaw": r(yaw)})
    return out


def zone(h: dict) -> dict:
    """A home as a zone: what stops people, and where they come in and go out."""
    x, z, t = h["size"][0] / 2, h["size"][1] / 2, WALL / 2
    walls = [(0, -z - t, x + WALL, t), (0, z + t, x + WALL, t), (-x - t, 0, t, z), (x + t, 0, t, z), *h["inner"], hearth(h)]
    return {"bounds": {"min_x": r(-x - WALL), "min_z": r(-z - WALL), "max_x": r(x + WALL), "max_z": r(z + WALL)},
            "safe_spawn": {"x": 0.0, "y": 0.0, "z": r(z - 2.6), "yaw": N}, "obstacles": [],
            "walls": [{"x": r(a), "z": r(b), "hx": r(c), "hz": r(e)} for a, b, c, e in walls],
            "entries": [{"id": "in", "x": 0.0, "z": r(z - 2.6), "yaw": N}],
            "zone_lines": [{"id": "hall_exit", "x": 0.0, "z": r(z - 0.5), "hx": DOOR, "hz": 0.5}]}


def piece(p: dict) -> dict:
    row = {"item": p["id"], "place": p["place"]}
    row.update({"radius": p["shape"][0]} if len(p["shape"]) == 1 else {"hx": p["shape"][0], "hz": p["shape"][1]})
    row.update({k: p[k] for k in ("top", "tuck", "holds") if k in p})
    if "light" in p:
        row["light"] = dict(zip(("height", "reach", "color", "strength"), p["light"]))
    if "hang" in p:
        row["hang"] = dict(zip(("foot", "tall"), p["hang"]))
    return row


def build() -> dict:
    homes = [{"id": h["id"], "name": h["name"], "text": h["text"], "cost": h["cost"], "pieces": h["pieces"], "store": h["store"], "style": h["style"], "height": h["height"],
              "zone": zone(h), "hangings": hangings(h)} for h in HOMES]
    halls = []
    for h in HALLS:
        most, (a, b) = HALL_ROOM[h["id"]]
        z = h["size"][1] / 2
        halls.append({"hall": h["id"], "pieces": most, "hangings": [{"x0": r(lo), "z0": r(z), "x1": r(hi), "z1": r(z), "yaw": N} for lo, hi in ((-b, -a), (a, b))]})
    return {"rules": RULES, "homes": homes, "halls": halls, "furniture": [piece(p) for p in rows()]}


def render(doc: dict) -> str:
    lines = ["{", '  "_comment": ' + json.dumps("Homes and furniture (generated by tools/gen_homes.py from tools/homes.py). homes: in the order they grow in: cost in copper, how many "
                                             "pieces may stand in it, the most places its chests add up to, the room as a zone of its own, and the stretches of wall things may "
                                             "hang on. halls: the same of the guild halls in halls.json. furniture: an item, where it goes, and how much room it takes.") + ",",
             '  "rules": ' + json.dumps(doc["rules"]) + ","]
    for key in ("homes", "halls", "furniture"):
        lines.append(f'  "{key}": [')
        lines += ["    " + json.dumps(row, ensure_ascii=False) + ("," if k < len(doc[key]) - 1 else "") for k, row in enumerate(doc[key])]
        lines.append("  ]" + ("," if key != "furniture" else ""))
    return "\n".join([*lines, "}", ""])


def main() -> int:
    text = render(build())
    if "--check" in sys.argv:
        if not OUT.is_file() or OUT.read_text(encoding="utf-8") != text:
            print("content/homes.json is stale: run tools/gen_homes.py", file=sys.stderr)
            return 1
        print(f"content/homes.json is up to date ({len(HOMES)} homes, {len(rows())} pieces of furniture)")
        return 0
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {len(HOMES)} homes and {len(rows())} pieces of furniture")
    return 0


if __name__ == "__main__":
    sys.exit(main())
