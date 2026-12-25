"""Phase 62: checks content/companions.json (hired companions) as server/src/game/companions.cpp does at startup.
Used by tools/validate_content.py."""
from __future__ import annotations

from progression_check import utf8_len

RANGES = {"contract_seconds": (60, 86400), "fee_per_level": (0, 1e5), "fee_quad": (0, 1e4), "xp_weight": (0, 2), "recover_seconds": (1, 3600),
          "react_min": (0, 5), "slow_chance": (0, 1), "slow_extra": (0, 5), "heal_below": (0.05, 1), "nuke_mana": (0, 1), "teleport_distance": (20, 500), "friend_fee": (0, 1),
          "talk_min": (10, 86400), "talk_line_seconds": (1, 30)}
LINES = ("attack", "follow", "hold", "stand_down", "back", "warn", "renew", "farewell")
ROLES = {"tank": "strike", "healer": "heal", "caster": "nuke", "archer": "strike"}  # and the use each lives by
# use: (the target its abilities must have, the effect they must have)
USES = {"taunt": ("enemy", "taunt"), "roar": ("self", "area_threat"), "strike": ("enemy", "damage"), "heal": ("friendly", "heal"), "nuke": ("enemy", "damage")}
MOST_THERE = 16  # CompanionOffers.people


def check_companions(c, doc, classes: list[dict], races: list[dict], npcs: list[dict], abilities: dict, max_level: int,
                     items: dict, mobs: dict, zones: list[dict]) -> None:
    """`abilities`: abilities and spells by id; `items` and `mobs`: by id."""
    spawns = [s for z in zones if z.get("kind") != "test" and not z.get("raid") for s in z.get("spawns", []) if isinstance(s, dict)]
    lives = {s["mob"] for s in spawns if isinstance(s.get("mob"), str)}
    lives |= {s["rare"] for s in spawns if isinstance(s.get("rare"), str) and s["rare"] and isinstance(s.get("rare_chance", 0.1), (int, float)) and s.get("rare_chance", 0.1) > 0}  # (0.1: the server's default)
    doc = c.obj(doc, "companions.json")
    rules = c.obj(doc.get("rules"), "companions.rules")
    w = "companions.rules"
    low = c.integer(rules, "min_level", w)
    if not 1 <= low <= max_level:
        c.err(f"{w}: min_level must be 1..max_level")
    if not 1 <= c.integer(rules, "max_hired", w) <= 5:
        c.err(f"{w}: max_hired must be 1..5")
    got = {}
    for key, (lo, hi) in RANGES.items():
        got[key] = c.number(rules, key, w)
        if not lo <= got[key] <= hi:
            c.err(f"{w}: {key} is out of range")
    if not 0 <= c.number(rules, "warn_seconds", w) <= got["contract_seconds"]:
        c.err(f"{w}: warn_seconds is out of range")
    if not got["react_min"] <= c.number(rules, "react_max", w) <= 5:
        c.err(f"{w}: react_max is out of range")
    if not got["talk_min"] <= c.number(rules, "talk_max", w) <= 86400:
        c.err(f"{w}: talk_max is out of range")

    lines = c.obj(doc.get("lines"), "companions.lines")
    for key in LINES:
        said = c.str_list(lines, key, "companions.lines")
        if not said or not all(1 <= utf8_len(s) <= 160 for s in said):
            c.err(f"companions.lines.{key}: needs at least one line, each 1..160 characters")

    kinds = c.list_of(doc, "kinds", "companions.json")
    c.ids(kinds, "companion kind")
    class_ids = {cl.get("id") for cl in classes}
    for k in kinds:
        w = f"companion kind '{k.get('id')}'"
        if utf8_len(c.string(k, "name", w)) > 32:
            c.err(f"{w}: name must be 1..32 characters")
        if not 1 <= utf8_len(c.string(k, "description", w)) <= 160:
            c.err(f"{w}: description must be 1..160 characters")
        role = c.string(k, "role", w)
        if role not in ROLES:
            c.err(f"{w}: role must be tank, healer, caster or archer")
        cls = c.string(k, "class", w)
        if cls not in class_ids:
            c.err(f"{w}: unknown class '{cls}'")
        for key in ("hp_mult", "damage_mult", "heal_mult", "threat_mult"):
            if not 0 < c.number(k, key, w) <= 20:
                c.err(f"{w}: {key} must be over 0 and at most 20")
        if not 0 <= c.number(k, "range", w) <= 60:
            c.err(f"{w}: range must be 0..60")
        seen_in = c.string(k, "seen_in", w, required=False)  # ("" = what it fights in)
        if seen_in and "chest" not in ((items.get(seen_in) or {}).get("slots") or []):
            c.err(f"{w}: seen_in must be something worn on the chest")
        first = {}
        for use, ids in c.obj(k.get("uses"), f"{w}.uses").items():
            if use not in USES:
                c.err(f"{w}.uses: unknown use '{use}'")
                continue
            target, needs = USES[use]
            before = 0
            for aid in c.str_list(k["uses"], use, f"{w}.uses"):
                a = abilities.get(aid)
                if a is None:
                    c.err(f"{w}: unknown ability '{aid}'")
                    continue
                if a.get("class") != cls:
                    c.err(f"{w}: '{aid}' is not one of its class's abilities")
                level = a.get("level") if isinstance(a.get("level"), int) else 0
                if level < before:
                    c.err(f"{w}: {use}: list them weakest first")
                before = level
                first.setdefault(use, level)
                if a.get("target") != target or a.get("type") == "passive":
                    c.err(f"{w}: '{aid}' cannot be used as a {use}")
                effects = a.get("effects")  # (anything but a list is told of where abilities are checked)
                does = {e.get("type") for e in effects if isinstance(e, dict)} if isinstance(effects, list) else set()
                if needs not in does:
                    c.err(f"{w}: '{aid}' does not do what a {use} must")
                if does - {needs, "threat", "damage"}:
                    c.err(f"{w}: '{aid}' does more than a companion can")
        if role in ROLES and first.get(ROLES[role], max_level + 1) > low:
            c.err(f"{w}: has nothing to do its work with at min_level")
        if role == "tank" and first.get("taunt", max_level + 1) > low:
            c.err(f"{w}: a tank needs a taunt at min_level")

    people = c.list_of(doc, "people", "companions.json")
    c.ids(people, "companion")
    kind_by_id = {k.get("id"): k for k in kinds}
    race_by_id = {r.get("id"): r for r in races}
    for i, x in enumerate(c.list_of(doc, "talk", "companions.json")):  # Phase 64
        w = f"companions.talk[{i}]"
        who = c.str_list(x, "who", w)
        if len(who) != 2:
            c.err(f"{w}: 'who' must name two speakers")
        for name in who:
            if name and name not in kind_by_id and all(d.get("id") != name for d in people):
                c.err(f"{w}: nobody is called '{name}'")
        if c.string(x, "where", w) not in ("any", "wild", "dungeon", "town", "night"):
            c.err(f"{w}: where must be any, wild, dungeon, town or night")
        said = c.str_list(x, "lines", w)
        if not 2 <= len(said) <= 4:
            c.err(f"{w}: needs 2..4 lines")
        if not all(1 <= utf8_len(s) <= 160 for s in said):
            c.err(f"{w}: each line must be 1..160 characters")
    recruiters = [n for n in npcs if n.get("role") == "recruiter"]
    there: dict[str, int] = {}
    for d in people:
        w = f"companion '{d.get('id')}'"
        if utf8_len(c.string(d, "name", w)) > 32:
            c.err(f"{w}: name must be 1..32 characters")
        if not all(1 <= utf8_len(c.string(d, key, w)) <= 160 for key in ("text", "greeting")):
            c.err(f"{w}: text and greeting must be 1..160 characters")
        if c.string(d, "gender", w) not in ("female", "male"):
            c.err(f"{w}: gender must be female or male")
        kind = kind_by_id.get(c.string(d, "kind", w))
        race = race_by_id.get(c.string(d, "race", w))
        if kind is None:
            c.err(f"{w}: unknown kind '{d.get('kind')}'")
        if race is None:
            c.err(f"{w}: unknown race '{d.get('race')}'")
        elif kind is not None and kind.get("class") not in (race.get("allowed_classes") or []):
            c.err(f"{w}: a {d.get('race')} cannot be a {kind.get('class')}")
        if "errand" in d:  # Phase 63
            r = c.obj(d["errand"], f"{w}.errand")
            if not all(1 <= utf8_len(c.string(r, key, w)) <= 160 for key in ("text", "thanks")):
                c.err(f"{w}: errand: text and thanks must be 1..160 characters")
            wanted = c.str_list(r, "mobs", w)
            if not wanted or not 1 <= c.integer(r, "count", w) <= 1000:
                c.err(f"{w}: errand: needs mobs and a count of 1..1000")
            for mid in wanted:
                if mid not in mobs:
                    c.err(f"{w}: errand: unknown mob '{mid}'")
                elif mid not in lives:
                    c.err(f"{w}: errand: '{mid}' lives nowhere companions go")
        zone = c.string(d, "zone", w)
        there[zone] = there.get(zone, 0) + 1
        if not any(n.get("zone") == zone for n in recruiters):
            c.err(f"{w}: no recruiter stands in '{zone}'")
    for n in recruiters:
        zone = n.get("zone") if isinstance(n.get("zone"), str) else ""
        if not 1 <= there.get(zone, 0) <= MOST_THERE:
            c.err(f"npc '{n.get('id')}': a recruiter offers 1..{MOST_THERE} people of its zone (companions.json)")
