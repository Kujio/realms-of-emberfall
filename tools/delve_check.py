"""Phase 66: checks content/delves.json (delves) as server/src/game/delves.cpp does at startup, and that a floor of any level
finds folk and a keeper near it in every kind of place, and a warden in every city. Used by tools/validate_content.py."""
from __future__ import annotations

import re

from progression_check import utf8_len

DEEPEST = 99
WAYS = 3
NUMBERS = {"health_per_depth": (0, 1), "damage_per_depth": (0, 1), "health_per_extra": (0, 2), "keeper_per_extra": (0, 2), "damage_per_extra": (0, 1),
           "need_share": (0.1, 1), "linger_seconds": (5, 300), "xp": (0, 100), "xp_per_depth": (0, 10), "coin": (0, 10), "coin_per_depth": (0, 1),
           "empty_seconds": (10, 3600), "goal_share": (0, 1), "hold_seconds": (5, 300), "elder_xp": (1, 5)}
COUNTS = {"depths_per_level": (1, DEEPEST), "most_levels": (0, 10), "rooms": (4, 24), "depths_per_room": (1, DEEPEST), "pack": (1, 6), "falls": (0, 50),
          "tallies": (0, 20), "depths_per_tally": (1, DEEPEST), "most_open": (1, 200), "list_size": (1, 20),
          "goals_from": (1, DEEPEST), "wards": (1, 8), "hold_waves": (1, 10), "elder_every": (0, DEEPEST), "elder_tallies": (0, 20), "hoard_tallies": (0, 50)}
GOALS = ("hunt", "wards", "captive", "hold")  # (the server knows no others: DelveGoalKind)
MULTIPLIERS = ("health", "damage", "speed", "pace", "sight", "rest", "coin", "pay")
FLAGS = ("dark", "burst", "roam")
BIOMES = ("crypt", "ruin", "mine", "cave", "temple", "lair", "citadel")  # (the furnishings the client has: dungeon_builder.gd)
REACH = 15  # a floor's folk were made for levels no further from its own


def tally_items(doc) -> set[str]:
    """The items delves pay in."""
    rows = doc.get("tallies") if isinstance(doc, dict) else None
    return {t["item"] for t in rows if isinstance(t, dict) and isinstance(t.get("item"), str)} if isinstance(rows, list) else set()


def _whole(v) -> bool:
    return isinstance(v, int) and not isinstance(v, bool)


def check_rules(c, rules: dict, twists: int, max_level: int) -> dict:
    w = "delves.rules"
    got = {}
    for key, (lo, hi) in NUMBERS.items():
        got[key] = c.number(rules, key, w)
        if not lo <= got[key] <= hi:
            c.err(f"{w}: {key} is out of range")
    for key, (lo, hi) in COUNTS.items():
        got[key] = c.integer(rules, key, w)
        if not lo <= got[key] <= hi:
            c.err(f"{w}: {key} is out of range")
    for key, lo, hi, read in (("min_level", 1, max_level, c.integer), ("most_rooms", got["rooms"], 24, c.integer), ("xp_most", got["xp"], 200, c.number),
                              ("most_tallies", got["tallies"], 20, c.integer)):
        got[key] = read(rules, key, w)
        if not lo <= got[key] <= hi:
            c.err(f"{w}: {key} is out of range")
    at = rules.get("twists_at")
    if not isinstance(at, list) or not 1 <= len(at) <= 6 or not all(_whole(v) and 1 <= v <= DEEPEST for v in at):
        c.err(f"{w}: twists_at must be up to 6 depths")
    else:
        if at != sorted(at):
            c.err(f"{w}: twists_at must rise")
        if len(at) > twists:
            c.err(f"{w}: twists_at asks for more twists than there are")
    return got


def check_words(c, w: str, row: dict) -> None:
    if not 1 <= utf8_len(c.string(row, "name", w)) <= 40:
        c.err(f"{w}: name must be 1..40 characters")
    if not 1 <= utf8_len(c.string(row, "text", w)) <= 160:
        c.err(f"{w}: text must be 1..160 characters")


def check_twist(c, t: dict) -> None:
    w = f"delve twist '{t.get('id')}'"
    check_words(c, w, t)
    unknown = set(t) - {"id", "name", "text", "crowd", "clock", *MULTIPLIERS, *FLAGS}
    if unknown:
        c.err(f"{w}: unknown keys {sorted(unknown)}")
    changes = False
    for key in MULTIPLIERS:
        if key in t:
            v = c.number(t, key, w)
            if not 0.25 <= v <= 4:
                c.err(f"{w}: {key} is out of range")
            changes = changes or (key != "pay" and v != 1)
    crowd = c.integer(t, "crowd", w) if "crowd" in t else 0
    if not 0 <= crowd <= 3:
        c.err(f"{w}: crowd is out of range")
    clock = c.number(t, "clock", w) if "clock" in t else 0
    if clock != 0 and not 20 <= clock <= 600:
        c.err(f"{w}: clock is out of range")
    for key in FLAGS:
        if key in t and not isinstance(t[key], bool):
            c.err(f"{w}: '{key}' must be true or false")
    if not (changes or crowd or clock or any(t.get(k) is True for k in FLAGS)):
        c.err(f"{w}: changes nothing")


def check_place(c, p: dict, mobs: dict, zone_ids: set, kept: set, levels: range, has_elders: bool, wards: set) -> None:
    w = f"delve place '{p.get('id')}'"
    check_words(c, w, p)
    if isinstance(p.get("id"), str) and p["id"] in zone_ids:
        c.err(f"{w}: is a zone's id")
    theme = c.obj(p.get("theme"), f"{w}.theme")
    if theme.get("biome") not in BIOMES:
        c.err(f"{w}: theme.biome must be one of {', '.join(BIOMES)}")
    for key in ("ground", "wall", "fog"):
        if not re.fullmatch(r"#[0-9a-f]{6}", str(theme.get(key, ""))):
            c.err(f"{w}: theme.{key} must be a colour like #1a2b3c")
    for key in ("columns", "alcoves"):
        if not 0 <= c.integer(p, key, w) <= 100:
            c.err(f"{w}: {key} must be 0..100 (percent)")
    if not isinstance(p.get("dais"), bool):
        c.err(f"{w}: 'dais' must be true or false")
    lists = {}
    for key in ("folk", "keepers", "elders"):
        v = p.get(key)
        if not isinstance(v, list) or not all(isinstance(i, str) for i in v):
            c.err(f"{w}: '{key}' must be a list of mob ids")
            v = []
        if len(v) != len(set(v)):
            c.err(f"{w}: {key} names one twice")
        lists[key] = v
    folk, keepers, elders = [], [], []
    for mid in lists["folk"]:
        m = mobs.get(mid)
        if m is None:
            c.err(f"{w}: folk names unknown mob '{mid}'")
        elif m.get("guard") or m.get("civilian") or m.get("boss") or m.get("named") or mid in wards:
            c.err(f"{w}: folk names '{mid}', which is not one of many")
        else:
            folk.append(m)
    if len({m.get("model") for m in folk}) < 3:
        c.err(f"{w}: needs at least 3 kinds of folk that do not look the same")
    if not lists["keepers"]:
        c.err(f"{w}: needs a keeper")
    if has_elders and not lists["elders"]:
        c.err(f"{w}: needs an elder keeper")
    for mid in lists["keepers"] + lists["elders"]:
        m = mobs.get(mid)
        if m is None:
            c.err(f"{w}: names unknown keeper '{mid}'")
            continue
        if not m.get("named") or m.get("boss"):
            c.err(f"{w}: keeper '{mid}' must be named, and no dungeon's boss")
        if mid in kept:
            c.err(f"{w}: keeper '{mid}' keeps another place already")
        kept.add(mid)
        (keepers if mid in lists["keepers"] else elders).append(m)
        if not m.get("specials") or not m.get("charm_immune"):
            c.err(f"{w}: keeper '{mid}' must have something to do, and not be anybody's to charm")
    level = lambda m: m["level"] if _whole(m.get("level")) else 0  # noqa: E731  (reported with the mob)
    for lvl in levels:
        if len({m.get("model") for m in folk if abs(level(m) - lvl) <= REACH}) < 3:
            c.err(f"{w}: fewer than 3 kinds of folk within {REACH} levels of {lvl}")
            break
        if any(some and min(abs(level(m) - lvl) for m in some) > REACH for some in (keepers, elders)):
            c.err(f"{w}: no keeper within {REACH} levels of {lvl}")
            break


def check_props(c, doc: dict, mobs: dict) -> None:
    """Phase 76: what stands about on a floor that is nobody's foe: wards to break, and what nobody can fight."""
    w = "delves.props"
    props = c.obj(doc.get("props"), w)
    lists = {}
    for key in ("wards", "captives"):
        v = props.get(key)
        if not isinstance(v, list) or not v or not all(isinstance(i, str) for i in v):
            c.err(f"{w}: '{key}' must be a list of mob ids, one at least")
            v = []
        lists[key] = v
    for mid in lists["wards"]:
        m = mobs.get(mid)
        if m is None:
            c.err(f"{w}: unknown ward '{mid}'")
        elif m.get("civilian") or m.get("guard") or m.get("aggro_radius") != 0 or not m.get("charm_immune"):
            c.err(f"{w}: ward '{mid}' must be there to be broken, and come at nobody")
    for mid in [*lists["captives"], c.string(props, "lamp", w), c.string(props, "chest", w)]:
        if not (mobs.get(mid) or {}).get("civilian"):
            c.err(f"{w}: '{mid}' must be a mob nobody can fight (civilian)")


def check_hoards(c, doc: dict, items: dict, rules: dict, max_level: int) -> None:
    """Phase 76: what lies behind the elder keepers."""
    last = 0
    hoards = c.list_of(doc, "hoards", "delves.json")
    seen: set = set()
    for h in hoards:
        w = "delves.hoards"
        level = c.integer(h, "level", w)
        if not last < level <= max_level:
            c.err(f"{w}: levels must rise, from 1 to max_level")
        last = level
        for key in ("mystic", "martial"):
            v = h.get(key)
            if not isinstance(v, list) or not all(isinstance(i, str) for i in v):
                c.err(f"{w}: '{key}' must be a list of item ids")
                continue
            if len(v) < 2:
                c.err(f"{w}: at least two pieces are needed for those who cast, and for those who fight")
            for iid in v:
                it = items.get(iid)
                if it is None:
                    c.err(f"{w}: unknown item '{iid}'")
                elif not it.get("slots") or not it.get("lore") or it.get("classes"):
                    c.err(f"{w}: '{iid}' must be a piece of gear for any class, of which one has but one")
                if iid in seen:
                    c.err(f"{w}: '{iid}' lies in two places")
                seen.add(iid)
    if rules["elder_every"] > 0 and (not hoards or c.integer(hoards[0], "level", "delves.hoards") > rules["min_level"]):
        c.err("delves.hoards: there must be one for every floor with an elder keeper")


def check_delves(c, doc, items: dict, mobs: dict, zones: list[dict], npcs: list[dict], max_level: int) -> None:
    """`items` and `mobs`: by id."""
    doc = c.obj(doc, "delves.json")
    twists, places = c.list_of(doc, "twists", "delves.json"), c.list_of(doc, "places", "delves.json")
    rules = check_rules(c, c.obj(doc.get("rules"), "delves.rules"), len(twists), max_level)
    last = 0
    for t in c.list_of(doc, "tallies", "delves.json"):
        iid, level = c.string(t, "item", "delves.tallies"), c.integer(t, "level", "delves.tallies")
        it = items.get(iid)
        if it is None:
            c.err(f"delves.tallies: unknown item '{iid}'")
        elif it.get("kind") != "quest" or it.get("lore"):
            c.err(f"delves.tallies: '{iid}' must be a quest item one may have many of")
        if not last < level <= max_level:
            c.err("delves.tallies: levels must rise, from 1 to max_level")
        last = level
    c.ids(twists, "delve twist")
    for t in twists:
        check_twist(c, t)
    goals = c.list_of(doc, "goals", "delves.json")
    c.ids(goals, "delve goal")
    for g in goals:
        if g.get("id") not in GOALS:
            c.err(f"delves.goals: id must be one of {', '.join(GOALS)}")
        check_words(c, f"delve goal '{g.get('id')}'", g)
    if not goals or goals[0].get("id") != "hunt":
        c.err("delves.goals: the first must be the hunt")
    check_props(c, doc, mobs)
    check_hoards(c, doc, items, rules, max_level)
    c.ids(places, "delve place")
    if len(places) <= WAYS:
        c.err(f"delves.places: at least {WAYS + 1} are needed")
    low = min(max(1, rules["min_level"]), max_level)
    kept: set = set()
    props = doc.get("props")
    wards = {x for x in (props.get("wards") if isinstance(props, dict) and isinstance(props.get("wards"), list) else []) if isinstance(x, str)}
    for p in places:
        check_place(c, p, mobs, {z.get("id") for z in zones}, kept, range(low, max_level + min(max(0, rules["most_levels"]), 10) + 1), rules["elder_every"] > 0, wards)
    # Somebody opens them in every city.
    at = {n.get("zone") for n in npcs if n.get("role") == "delver"}
    for z in zones:
        if z.get("kind") == "hub" and z.get("id") not in at:
            c.err(f"delves: nobody opens the ways down in '{z.get('id')}'")
