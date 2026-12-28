"""Checks of content/looks.json (Phase 75): what a player may choose of a character's looks, against the heads there are
(client/data/looks, made by tools/gen_looks.py). Called by tools/validate_content.py."""
from __future__ import annotations

import json
import re
from pathlib import Path

LOOKS = Path(__file__).resolve().parent.parent / "client" / "data" / "looks"
# (list, prefix of the part's name in the heads' file; None = colours)
LISTS = (("hair", "hair"), ("beards", "beard"), ("marks", "mark"), ("skin", None), ("hair_colours", None), ("eyes", None))
MOST = 16  # four bits
HEX = re.compile(r"#[0-9a-f]{6}")


def check_looks(c, doc, races: list[dict], companions: list[dict]) -> None:
    if not isinstance(doc, dict) or not isinstance(doc.get("peoples"), dict):
        return c.err("looks.json: 'peoples' must be an object of race_gender -> choices")
    cost = doc.get("restyle")
    for key in ("coin_per_level", "coin_least"):
        v = cost.get(key) if isinstance(cost, dict) else None
        if not isinstance(v, int) or isinstance(v, bool) or not 0 <= v <= 1000000:
            c.err(f"looks.restyle: {key} must be 0..1000000 copper")
    peoples = doc["peoples"]
    wanted = {f"{r.get('id')}_{g}" for r in races for g in ("female", "male")}
    for name in sorted(wanted - set(peoples)):
        c.err(f"looks.peoples: nothing for '{name}'")
    for name in sorted(set(peoples) - wanted):
        c.err(f"looks.peoples: no race and gender is called '{name}'")
    for name in sorted(wanted & set(peoples)):
        _people(c, name, peoples[name])
    for d in companions:
        look = d.get("look", [0] * 7) if isinstance(d, dict) else []
        p = peoples.get(f"{d.get('race')}_{d.get('gender')}") if isinstance(d, dict) else None
        if not isinstance(p, dict):
            continue  # (reported above, or with the companion)
        sizes = [p.get("faces") if isinstance(p.get("faces"), int) else 0] + [len(p[key]) if isinstance(p.get(key), list) else 0 for key, _part in LISTS]
        if not isinstance(look, list) or len(look) != 7 or any(not isinstance(v, int) or isinstance(v, bool) for v in look):
            c.err(f"companion '{d.get('id')}': look must be 7 numbers")
        elif any(v != 0 and not 0 < v < n for v, n in zip(look, sizes)):
            c.err(f"companion '{d.get('id')}': its look is not one of its people's (looks.json)")


def _people(c, name: str, p) -> None:
    w = f"looks.peoples.{name}"
    if not isinstance(p, dict):
        return c.err(f"{w}: must be an object")
    path = LOOKS / f"{name}.json"
    heads = json.loads(path.read_text(encoding="utf-8")) if path.exists() else {"parts": {}, "scalp": {}, "jaw": {}}
    parts = set(heads["parts"])
    # (A shorn head or stubble is painted on: known by how much of the hair's colour shows through.)
    parts |= {f"hair:{k}" for k in heads["scalp"]} | {f"beard:{k}" for k in heads["jaw"]}
    if not parts:
        c.err(f"{w}: no heads for it in client/data/looks: run tools/gen_looks.py")
    faces = p.get("faces")
    if not isinstance(faces, int) or isinstance(faces, bool) or not 1 <= faces <= MOST:
        return c.err(f"{w}: 'faces' must be 1..{MOST}")
    if parts and not all(f"face:{i}" in parts for i in range(faces)):
        c.err(f"{w}: there are not {faces} faces in client/data/looks")
    for key, part in LISTS:
        rows = p.get(key)
        least = 0 if key == "beards" else 1
        if not isinstance(rows, list) or not least <= len(rows) <= MOST:
            c.err(f"{w}: '{key}' must hold {least}..{MOST} choices")
            continue
        if not all(isinstance(r, list) and len(r) == 2 and all(isinstance(x, str) and x for x in r) for r in rows):
            c.err(f"{w}: each of '{key}' must be two texts")
            continue
        firsts = [r[0] for r in rows]
        if len(set(firsts)) != len(firsts):
            c.err(f"{w}: '{key}' has one twice")
        if any(len(r[1 if part else 0]) > 24 for r in rows):
            c.err(f"{w}: '{key}' has a name of more than 24 characters")
        for r in rows:
            if part is None and not HEX.fullmatch(r[1]):
                c.err(f"{w}: '{key}': '{r[1]}' is not a colour (#rrggbb)")
            elif part and parts and not (part == "mark" and r[0] == "none"):
                needs = [f"mark:{i}:{r[0]}" for i in range(faces)] if part == "mark" else [f"{part}:{r[0]}"]
                if not all(n in parts for n in needs):
                    c.err(f"{w}: '{key}': no '{r[0]}' in client/data/looks")
