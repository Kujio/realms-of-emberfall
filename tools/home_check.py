"""Phase 86: checks content/homes.json (homes for sale, where things may hang, furniture) as server/src/game/homes.cpp does at startup,
and that a home can be walked from its door and out of it again. Used by tools/validate_content.py."""
from __future__ import annotations

import math
import re

from hall_check import _rows, _words, walkable

# What Godot reads into the end of a node's name when it imports a model (Node Type Customization): "_wheel" makes it a car's wheel.
GODOT_WORDS = ("_wheel", "_vehicle", "_col", "_convcol", "_colonly", "_convcolonly", "_rigid", "_navmesh", "_occ", "_occonly", "_noimp", "_loop", "_cycle")
PLACES = ("stand", "rug", "wall", "top")
MOST_PIECES = 240
MOST_STORE = 240
COLOUR = re.compile(r"#[0-9a-fA-F]{6}")


def _hangings(c, w: str, row: dict, bounds: dict) -> None:
    lines = _rows(c, row, "hangings", w)
    if not 1 <= len(lines) <= 64:
        c.err(f"{w}: needs 1..64 hangings")
    for i, s in enumerate(lines):
        v = {k: c.number(s, k, f"{w}.hangings[{i}]") for k in ("x0", "z0", "x1", "z1", "yaw")}
        if not 0.1 <= math.hypot(v["x1"] - v["x0"], v["z1"] - v["z0"]) <= 100:
            c.err(f"{w}.hangings[{i}]: must be 0.1..100 metres long")
        elif abs((v["x1"] - v["x0"]) * -math.sin(v["yaw"]) + (v["z1"] - v["z0"]) * -math.cos(v["yaw"])) > 0.01:
            c.err(f"{w}.hangings[{i}]: must look straight out of its wall")
        if bounds and not all(bounds["min_x"] <= v[f"x{k}"] <= bounds["max_x"] and bounds["min_z"] <= v[f"z{k}"] <= bounds["max_z"] for k in "01"):
            c.err(f"{w}.hangings[{i}]: lies outside the room")


def _room(c, w: str, h: dict) -> dict:
    z = h.get("zone")
    b = z.get("bounds") if isinstance(z, dict) else None
    if not isinstance(b, dict):
        c.err(f"{w}: missing 'zone' or its 'bounds'")
        return {}
    at = {k: c.number(b, k, w) for k in ("min_x", "max_x", "min_z", "max_z")}
    if not (0 < at["max_x"] - at["min_x"] <= 200 and 0 < at["max_z"] - at["min_z"] <= 200):
        c.err(f"{w}: bounds must be 0..200 metres each way")
        return {}
    walkable(c, w, z, {"plinths": []}, [])
    return at


def _piece(c, p: dict, items: dict, seen: set, low: float) -> None:
    w = f"furniture '{p.get('item')}'"
    iid = c.string(p, "item", "homes.furniture")
    if items.get(iid, {}).get("kind") != "furniture":
        c.err(f"{w}: is no item of the kind 'furniture'")
    if iid in seen:
        c.err(f"{w}: is listed twice")
    seen.add(iid)
    if str(iid).endswith(GODOT_WORDS):
        c.err(f"{w}: its model bears its id, and Godot makes something else of one that ends so")
    place = p.get("place")
    if place not in PLACES:
        c.err(f"{w}: place must be stand, rug, wall or top")
    if ("radius" in p) == ("hx" in p or "hz" in p):
        c.err(f"{w}: needs a radius, or hx and hz")
    elif not all(0.02 <= c.number(p, k, w) <= 3 for k in (("radius",) if "radius" in p else ("hx", "hz"))):
        c.err(f"{w}: must be 0.02..3 metres either way")
    if "top" in p and (place != "stand" or not 0.1 <= c.number(p, "top", w) <= 2):
        c.err(f"{w}: top is for what stands on the floor, 0.1..2 metres up")
    if "holds" in p and (place != "stand" or not 1 <= c.integer(p, "holds", w) <= 64):
        c.err(f"{w}: holds is for what stands on the floor, 1..64 places")
    if not isinstance(p.get("tuck", False), bool) or (p.get("tuck") and place != "stand"):
        c.err(f"{w}: tuck is true or false, for what stands on the floor")
    light = p.get("light")
    if light is not None:
        if not isinstance(light, dict) or not isinstance(light.get("color"), str) or not COLOUR.fullmatch(light["color"]):
            c.err(f"{w}: a light needs a color like #ffb765")
        elif not all(lo <= c.number(light, k, w) <= hi for k, lo, hi in (("height", 0, 4), ("reach", 0.5, 20), ("strength", 0.05, 4))):
            c.err(f"{w}: a light's height is 0..4, its reach 0.5..20, its strength 0.05..4")
    hang = p.get("hang")
    if (hang is not None) != (place == "wall") or (hang is not None and not isinstance(hang, dict)):
        c.err(f"{w}: what goes on a wall needs 'hang', and nothing else does")
    elif hang is not None:
        foot, tall = c.number(hang, "foot", w), c.number(hang, "tall", w)
        if not (foot >= 0 and tall > 0 and foot + tall <= low):
            c.err(f"{w}: must hang between the floor and the lowest roof")


def check_homes(c, doc, halls_doc, items: dict, npcs: list[dict]) -> None:
    if not isinstance(doc, dict) or not isinstance(doc.get("rules"), dict):
        return c.err("homes.rules: must be an object")
    for key, lo, hi, read in (("visitors", 2, 200, c.integer), ("empty_seconds", 1, 3600, c.number), ("most_guests_listed", 1, 32, c.integer), ("crate", 1, 200, c.integer)):
        if not lo <= read(doc["rules"], key, "homes.rules") <= hi:
            c.err(f"homes.rules: {key} is out of range")
    homes = _rows(c, doc, "homes", "homes.json")
    c.ids(homes, "home")
    if not 1 <= len(homes) <= 8:
        c.err("homes: there must be 1..8")
    low = 99.0
    for h in homes:
        w = f"home '{h.get('id')}'"
        _words(c, w, h)
        for key, hi in (("cost", 1_000_000_000), ("pieces", MOST_PIECES)):
            if not 1 <= c.integer(h, key, w) <= hi:
                c.err(f"{w}: {key} must be 1..{hi}")
        if not 0 <= c.integer(h, "store", w) <= MOST_STORE:
            c.err(f"{w}: store must be 0..{MOST_STORE}")
        high = c.number(h, "height", w)
        if not 2.4 <= high <= 20:
            c.err(f"{w}: height must be 2.4..20")
        low = min(low, high)
        _hangings(c, w, h, _room(c, w, h))
    for a, b in zip(homes, homes[1:]):
        if not all(isinstance(h.get(k), int) for h in (a, b) for k in ("cost", "pieces", "store")) or b["cost"] <= a["cost"] or b["pieces"] < a["pieces"] or b["store"] < a["store"]:
            c.err(f"home '{b.get('id')}': must cost more than the one before it, and offer no less")
    zones = {h["id"]: h.get("zone") for h in (halls_doc.get("halls") or [] if isinstance(halls_doc, dict) else []) if isinstance(h, dict) and isinstance(h.get("id"), str)}
    left = set(zones)
    for h in _rows(c, doc, "halls", "homes.json"):
        w = f"homes.halls '{h.get('hall')}'"
        if h.get("hall") not in left:
            c.err(f"{w}: no such hall, or listed twice")
            continue
        left.discard(h["hall"])
        if not 1 <= c.integer(h, "pieces", w) <= MOST_PIECES:
            c.err(f"{w}: pieces must be 1..{MOST_PIECES}")
        b = (zones[h["hall"]] or {}).get("bounds")
        _hangings(c, w, h, b if isinstance(b, dict) and all(isinstance(b.get(k), (int, float)) for k in ("min_x", "max_x", "min_z", "max_z")) else {})
    for name in sorted(left):
        c.err(f"homes.halls: '{name}' is missing")
    pieces, seen = _rows(c, doc, "furniture", "homes.json"), set()
    for p in pieces:
        _piece(c, p, items, seen, low)
    for iid in sorted({i for i, it in items.items() if it.get("kind") == "furniture"} - seen):
        c.err(f"item '{iid}': furniture that homes.json does not know")
    if not any(n.get("role") == "deedkeeper" for n in npcs):
        c.err("homes: no city has a deed-keeper")
