"""Phase 77: checks content/halls.json (guild halls, trophies, crests) as server/src/game/halls.cpp does at startup, and that a
hall can be walked: every plinth and everyone who stands in it can be come up to from its door. Used by tools/validate_content.py."""
from __future__ import annotations

import math
from collections import deque

from progression_check import utf8_len

MOST_PLACES = 240  # (GuildBankWindow carries no more)
MOST_TROPHIES = 64
LISTS = {"patterns": 16, "symbols": 64, "colours": 16}
EVENTS = ("march", "rift", "giant", "siege")
ROLES = ("steward", "banker", "vendor", "auctioneer", "station")
BODY = 0.5
REACH = 3.0


def _rows(c, doc: dict, key: str, w: str) -> list[dict]:
    rows = doc.get(key) if isinstance(doc, dict) else None
    if not isinstance(rows, list) or not all(isinstance(r, dict) for r in rows):
        c.err(f"{w}: '{key}' must be a list")
        return []
    return rows


def _words(c, w: str, row: dict) -> None:
    for key, most in (("id", 24), ("name", 40), ("text", 200)):
        if not 1 <= utf8_len(c.string(row, key, w)) <= most:
            c.err(f"{w}: {key} must be 1..{most} characters")


def _spots(c, z: dict, key: str, w: str, keys: tuple) -> list[tuple]:
    return [tuple(c.number(r, k, f"{w}.{key}[{i}]") for k in keys) for i, r in enumerate(_rows(c, z, key, w))]


def walkable(c, w: str, z: dict, h: dict, npcs: list[dict]) -> None:
    b = {k: c.number(z["bounds"], k, w) for k in ("min_x", "max_x", "min_z", "max_z")}
    rounds = _spots(c, z, "obstacles", w, ("x", "z", "radius"))
    turns = [c.number(r, "yaw", f"{w}.walls") if "yaw" in r else 0.0 for r in _rows(c, z, "walls", w)]
    boxes = [(*box, math.cos(t), math.sin(t)) for box, t in zip(_spots(c, z, "walls", w, ("x", "z", "hx", "hz")), turns)]
    x0, z0 = b["min_x"], b["min_z"]
    step = 0.5
    nx, nz = int((b["max_x"] - x0) / step) + 1, int((b["max_z"] - z0) / step) + 1

    def free(x, y):
        return all(math.hypot(x - a, y - q) >= r + BODY for a, q, r in rounds) and all(
            abs((x - a) * co - (y - q) * si) >= hx + BODY or abs((x - a) * si + (y - q) * co) >= hz + BODY for a, q, hx, hz, co, si in boxes)

    entry = next((e for e in _rows(c, z, "entries", w) if e.get("id") == "in"), None)
    if entry is None:
        return c.err(f"{w}: needs an entry 'in'")
    ex, ez = c.number(entry, "x", w), c.number(entry, "z", w)
    if not (b["min_x"] < ex < b["max_x"] and b["min_z"] < ez < b["max_z"]) or not free(ex, ez):
        return c.err(f"{w}: its entry is blocked or outside it")
    lines = _rows(c, z, "zone_lines", w)
    if len(lines) != 1 or lines[0].get("id") != "hall_exit":
        return c.err(f"{w}: needs one way out, 'hall_exit'")
    lx, lz, lhx, lhz = (c.number(lines[0], k, w) for k in ("x", "z", "hx", "hz"))
    if abs(ex - lx) <= lhx and abs(ez - lz) <= lhz:
        c.err(f"{w}: its entry lies on its way out")
    start = (round((ex - x0) / step), round((ez - z0) / step))
    seen, todo = {start}, deque([start])
    while todo:
        i, j = todo.popleft()
        for n in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
            if n not in seen and 0 <= n[0] < nx and 0 <= n[1] < nz and free(x0 + n[0] * step, z0 + n[1] * step):
                seen.add(n)
                todo.append(n)
    been = [(x0 + i * step, z0 + j * step) for i, j in seen]

    def near(x, y, reach):
        return any(math.hypot(x - a, y - q) <= reach for a, q in been)

    if not any(abs(a - lx) <= lhx and abs(q - lz) <= lhz for a, q in been):
        c.err(f"{w}: nobody can walk out of it")
    for i, (x, y) in enumerate(_spots(c, h, "plinths", w, ("x", "z"))):
        if not (b["min_x"] < x < b["max_x"] and b["min_z"] < y < b["max_z"]):
            c.err(f"{w}: a plinth stands outside it")
        elif not near(x, y, REACH):
            c.err(f"{w}: nobody can come up to plinth {i + 1}")
    for n in npcs:
        x, y = c.number(n, "x", w), c.number(n, "z", w)
        if not free(x, y):
            c.err(f"{w}: '{n.get('id')}' stands in something")
        elif not near(x, y, REACH):
            c.err(f"{w}: nobody can come up to '{n.get('id')}'")


def check_hall(c, h: dict, items: dict, stations: set, taken: set) -> None:
    w = f"hall '{h.get('id')}'"
    _words(c, w, h)
    if not 1 <= c.integer(h, "cost", w) <= 1_000_000_000:
        c.err(f"{w}: cost must be 1..1000000000 copper")
    if c.integer(h, "places", w) < 0:
        c.err(f"{w}: places must be 0 or more")
    npcs = _rows(c, h, "npcs", w)
    for n in npcs:
        nid = c.string(n, "id", w)
        if nid in taken:
            c.err(f"duplicate npc id '{nid}'")
        taken.add(nid)
        role = c.string(n, "role", w)
        if role not in ROLES:
            c.err(f"{w}: a {role} has no business in a hall")
        if n.get("zone") != f"hall_{h.get('id')}":
            c.err(f"npc '{nid}': unknown zone '{n.get('zone')}'")
        if role == "station" and (not isinstance(n.get("station"), str) or n["station"] not in stations):
            c.err(f"npc '{nid}': '{n.get('station')}' is no tradeskill's station")
        stock = n.get("stock", [])
        if role == "vendor" and not stock:
            c.err(f"npc '{nid}': a vendor needs 1..128 stock lines")
        for s in _rows(c, n, "stock", w) if stock else []:
            if not isinstance(s.get("item"), str) or s["item"] not in items:
                c.err(f"npc '{nid}': stocks unknown item '{s.get('item')}'")
            if s.get("count", -1) != -1:
                c.err(f"{w}: '{nid}' may sell nothing that runs out")
    if not {"steward", "banker"} <= {n.get("role") for n in npcs}:
        c.err(f"{w}: needs a steward and a banker")
    if not 1 <= len(_rows(c, h, "plinths", w)) <= MOST_TROPHIES:
        c.err(f"{w}: needs 1..{MOST_TROPHIES} plinths")
    z = h.get("zone")
    b = z.get("bounds") if isinstance(z, dict) else None
    if not isinstance(b, dict):
        return c.err(f"{w}: missing 'zone' or its 'bounds'")
    lo_x, hi_x, lo_z, hi_z = (c.number(b, k, w) for k in ("min_x", "max_x", "min_z", "max_z"))
    if not (0 < hi_x - lo_x <= 200 and 0 < hi_z - lo_z <= 200):
        return c.err(f"{w}: bounds must be 0..200 metres each way")
    dais = z.get("dais")
    if dais is not None and not isinstance(dais, dict):
        c.err(f"{w}.dais: must be an object")
    elif dais is not None:
        radius, rim, rise = (c.number(dais, k, f"{w}.dais") for k in ("radius", "rim", "rise"))
        if not (0.1 <= rim < radius and 0 <= rise <= 2):
            c.err(f"{w}.dais: rim must be 0.1 up to its radius, rise 0..2")
    walkable(c, w, z, h, npcs)


def check_halls(c, doc, social, items: dict, mobs: dict, npcs: list[dict], stations: set) -> None:
    if not isinstance(doc, dict) or not isinstance(doc.get("rules"), dict):
        return c.err("halls.rules: must be an object")
    for key, lo, hi, read in (("visitors", 2, 200, c.integer), ("empty_seconds", 1, 3600, c.number), ("most_guests_listed", 1, 32, c.integer)):
        if not lo <= read(doc["rules"], key, "halls.rules") <= hi:
            c.err(f"halls.rules: {key} is out of range")
    halls = _rows(c, doc, "halls", "halls.json")
    c.ids(halls, "hall")
    if not 1 <= len(halls) <= 8:
        c.err("halls: there must be 1..8")
    taken = {n.get("id") for n in npcs}
    for h in halls:
        check_hall(c, h, items, stations, taken)
    whole = [h for h in halls if all(isinstance(h.get(k), int) for k in ("cost", "places")) and isinstance(h.get("plinths"), list)]
    for a, b in zip(whole, whole[1:]):
        if b["cost"] <= a["cost"] or b["places"] < a["places"] or len(b["plinths"]) < len(a["plinths"]):
            c.err(f"hall '{b.get('id')}': must cost more than the one before it, and offer no less")
    guild = social.get("guild") if isinstance(social, dict) else None
    more = guild.get("bank_more") if isinstance(guild, dict) else None
    slots = [guild.get("bank_slots") if isinstance(guild, dict) else None]
    slots += [r.get("slots") for r in more if isinstance(r, dict)] if isinstance(more, list) else []
    bank = max([s for s in slots if isinstance(s, int)], default=0)
    for h in whole:
        if bank + h["places"] > MOST_PLACES:
            c.err(f"hall '{h.get('id')}': a guild bank may have {MOST_PLACES} places at most, hall and all")
    trophies = _rows(c, doc, "trophies", "halls.json")
    c.ids(trophies, "trophy")
    if len(trophies) > MOST_TROPHIES:
        c.err(f"trophies: at most {MOST_TROPHIES}")
    wins = set()
    for t in trophies:
        w = f"trophy '{t.get('id')}'"
        _words(c, w, t)
        if "event" in t:
            if "mobs" in t:
                c.err(f"{w}: won for mobs or for an event, not both")
            if t["event"] not in EVENTS:
                c.err(f"{w}: event must be march, rift, giant or siege")
        elif not t.get("mobs"):
            c.err(f"{w}: is won for nothing")
        for key in [f"event {t['event']}"] if "event" in t else c.str_list(t, "mobs", w):
            m = mobs.get(key)
            if "event" not in t and m is None:
                c.err(f"{w}: unknown mob '{key}'")
            elif "event" not in t and not m.get("boss") and not m.get("named"):
                c.err(f"{w}: '{key}' is no boss and has no name")
            if key in wins:
                c.err(f"{w}: is won as another trophy is")
            wins.add(key)
    crest = doc.get("crest")
    if not isinstance(crest, dict):
        return c.err("halls.crest: must be an object")
    for key, most in LISTS.items():
        rows = crest.get(key)
        if not isinstance(rows, list) or not 1 <= len(rows) <= most:
            c.err(f"halls.crest: '{key}' must hold 1..{most} choices")
        elif not all(isinstance(r, list) and len(r) == 2 and all(isinstance(v, str) for v in r) for r in rows):
            c.err(f"halls.crest: each of '{key}' must be two texts")
    homes = {n.get("zone") for n in npcs if n.get("role") == "steward"}
    if not homes:
        c.err("halls: no city has a hall-steward")
