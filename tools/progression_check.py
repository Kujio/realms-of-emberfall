"""Phase 6g checks for tools/validate_content.py: mob levels against zone bands, a path from level 1 to
60 with no gaps, quests, factions and mob specials. Mirrors the server's content checks (content_world.cpp,
content_quests.cpp) so a broken file fails in CI before a server ever starts.
"""
from __future__ import annotations

import math

# How far a camp may stray from its zone's band (bosses and named rares may sit at the top of it).
BAND_SLACK = 2
SPECIAL_TYPES = {"proc", "cast", "aoe", "enrage", "enrage_timer", "rampage", "summon", "adds", "support", "stage", "bond"}
MAX_SPECIALS = 12  # of one mob, and of those
MAX_STAGES = 6  # (Phase 61) so many stages
MOB_SPELL_EFFECTS = {"damage", "dot", "debuff", "slow", "snare", "root", "stun", "fear", "mez"}
STRIKE_KINDS = ("leave", "share", "hold")  # Phase 85
FEWEST_RAIDERS = 12  # what a raid's fights are made for (server strikes.hpp kFewestRaiders), and ...
GATHER_FROM = 20.0  # ... from how far off people come to stand in one (kGatherFrom)
SUPPORT_SPELL_EFFECTS = {"heal", "hot", "buff"}  # Phase 15: friendly mob spells, cast by support specials


# Phase 60: strikes (server/src/game/strikes.hpp).
STRIKE_SHAPES = {"circle", "ring", "cone", "line"}
MAX_STRIKE_AREAS = 8
STRIKE_NOTICE = 1.0


def utf8_len(text: str) -> int:
    """Its length as the server counts it; 0 (never allowed where this is asked) for a lone surrogate, which has none."""
    try:
        return len(text.encode())
    except UnicodeEncodeError:
        return 0


def strike_escape(shape: str, reach: float, width: float, arms: int) -> float:
    """The most metres anyone has to walk to be out of a strike (strikes.cpp strike_escape)."""
    if shape == "ring":
        return max(0.0, reach - width) * 0.5
    if shape == "cone":
        s = math.sin(math.radians(min(width * 0.5, 90.0)))
        return reach * s / (1.0 + s)
    if shape == "line":
        return width * 0.5 if arms <= 1 else width * 0.5 / math.sin(math.pi / arms)
    return reach


def check_strike(c, w: str, s: dict, run_speed: float) -> None:
    """An aoe special with a wind-up is well formed, and everybody can walk out of it."""
    shape = s.get("shape", "circle")
    if not isinstance(shape, str) or shape not in STRIKE_SHAPES:
        c.err(f"{w}: unknown shape '{shape}'")
        return
    if s.get("kind", "leave") not in STRIKE_KINDS:
        c.err(f"{w}: unknown kind '{s.get('kind')}'")
        return
    if s.get("kind") != "hold" and ("need" in s or "apart" in s):
        c.err(f"{w}: 'need' and 'apart' are for marks to hold")
    if "warn" not in s:
        if "kind" in s:
            c.err(f"{w}: a kind of strike needs a wind-up ('warn')")
        if any(k in s for k in ("shape", "width", "arms", "spots", "charge")):
            c.err(f"{w}: shape, width, arms, spots and charge need a wind-up ('warn')")
        return
    if s.get("type") != "aoe":
        c.err(f"{w}: only an aoe special has a wind-up ('warn')")
        return
    warn, reach = c.number(s, "warn", w), c.number(s, "range", w)
    width = c.number(s, "width", w) if "width" in s else 0.0
    arms = c.integer(s, "arms", w) if "arms" in s else 1
    spots = c.integer(s, "spots", w) if "spots" in s else 1
    charge = s.get("charge", False)
    on_self = s.get("center", "target") == "self"
    if not isinstance(charge, bool):
        c.err(f"{w}: charge must be true or false")
    gathers = s.get("kind", "leave") != "leave"  # Phase 85: for people to come and stand in
    if not 1 <= warn <= (9 if gathers else 6):
        c.err(f"{w}: warn must be 1..{9 if gathers else 6} seconds")
    elif warn >= c.number(s, "every", w):
        c.err(f"{w}: warn must be shorter than 'every'")
    if shape == "circle" and width != 0:
        c.err(f"{w}: a circle has no width")
    if shape == "ring" and not 2 <= width < reach:
        c.err(f"{w}: a ring's width (its safe middle) must be 2 metres or more and under its range")
    if shape == "cone" and not 10 <= width <= 180:
        c.err(f"{w}: a cone's width must be 10..180 degrees")
        return
    if shape == "cone" and width * arms > 270:
        c.err(f"{w}: cones may cover at most 270 degrees together")
    if shape == "line" and not 1 <= width <= 20:
        c.err(f"{w}: a line's width must be 1..20 metres")
    if not 1 <= arms <= MAX_STRIKE_AREAS or (shape in ("circle", "ring") and arms != 1):
        c.err(f"{w}: a cone or line may have 1..8 arms, other shapes one")
        return
    if not 1 <= spots <= MAX_STRIKE_AREAS or (spots != 1 and s.get("kind") != "hold" and (shape != "circle" or on_self)):
        c.err(f"{w}: a circle round the target may mark 1..8 spots, other strikes one")
    if charge and (shape != "line" or arms != 1):
        c.err(f"{w}: a charge is a line with one arm")
    if shape in ("cone", "line") and on_self:
        c.err(f"{w}: a cone or line starts at the mob and goes for its target: it has no center")
    if shape == "ring" and not on_self:
        c.err(f"{w}: a ring lies round the mob (center self)")
    if gathers:
        check_gathering(c, w, s, warn, reach, spots, on_self, run_speed)
        return
    least = STRIKE_NOTICE + strike_escape(shape, reach, width, arms) / run_speed
    if warn < least - 0.005:
        c.err(f"{w}: nobody could walk out of this strike in time: warn must be at least {least:.2f} seconds")


def check_gathering(c, w: str, s: dict, warn: float, reach: float, spots: int, on_self: bool, run_speed: float) -> None:
    """Phase 85: a strike that people are to stand in (server/src/game/strikes.hpp StrikeKind) can be come to, and held."""
    if s.get("shape", "circle") != "circle":
        c.err(f"{w}: what people are to stand in is a circle")
    if s["kind"] == "share" and (on_self or spots != 1):
        c.err(f"{w}: a shared strike is one circle at its target")
    if s["kind"] == "hold":
        need, apart = c.integer(s, "need", w), c.number(s, "apart", w)
        if not on_self:
            c.err(f"{w}: marks to hold lie round the mob (center self)")
        if not 1 <= need <= 6:
            c.err(f"{w}: marks to hold need 'need' of 1..6 people in each")
        if need * spots > FEWEST_RAIDERS:
            c.err(f"{w}: its marks need more people than the smallest raid has")
        if not reach < apart <= 25:
            c.err(f"{w}: marks to hold lie 'apart' metres off: more than their range, 25 at the most")
        elif 1 < spots <= MAX_STRIKE_AREAS and 2 * apart * math.sin(math.pi / spots) < 2 * reach + 1:
            c.err(f"{w}: its marks would run into each other: further apart, or fewer, or smaller")
    least = STRIKE_NOTICE + GATHER_FROM / run_speed
    if warn < least - 0.005:
        c.err(f"{w}: nobody could get there in time: warn must be at least {least:.2f} seconds")


def check_together(c, mid: str, s: dict, mobs: dict, spells: dict) -> None:
    """Phase 85: what lies on one ever more heavily, and two that fall together."""
    w, t = f"mob '{mid}'", s.get("type")
    if "stacks" in s:
        if t not in ("proc", "cast"):
            c.err(f"{w}: only a proc or cast lays its effect on again and again ('stacks')")
        if not 2 <= c.integer(s, "stacks", w) <= 20:
            c.err(f"{w}: stacks must be 2..20")
        kinds = {e.get("type") for e in (spells.get(s.get("effect")) or {}).get("effects", [])}
        if kinds - {"debuff", "dot", "damage"}:
            c.err(f"{w}: what stacks up is a debuff or damage over time")
        if kinds and not kinds & {"debuff", "dot"}:
            c.err(f"{w}: what stacks up has to last")
    if t == "bond":
        twin = mobs.get(s["mob"]) if isinstance(s.get("mob"), str) else None
        if twin is None or s.get("mob") == mid:
            c.err(f"{w}: its bond is with unknown mob '{s.get('mob')}'")
        elif not any(x.get("type") == "bond" and x.get("mob") == mid for x in twin.get("specials", [])):
            c.err(f"{w}: '{s.get('mob')}' is not bound to it in turn")
        if not 5 <= c.number(s, "seconds", w) <= 60:
            c.err(f"{w}: a bond needs 'seconds' of 5..60")
        if not 0 < c.number(s, "value", w) <= 1:
            c.err(f"{w}: a bond needs the 'value' of its health (0, 1] it gets up with")


def check_stages(c, mid: str, specials: list[dict]) -> None:
    """Phase 61: a fight's stages come in order, and what is used only in part of a fight names a part there is."""
    w = f"mob '{mid}'"
    if len(specials) > MAX_SPECIALS:
        c.err(f"{w}: at most {MAX_SPECIALS} specials")
    last, stages = 1.0, 0
    for s in specials:
        t = s.get("type")
        if t == "stage":
            stages += 1
            below = c.number(s, "below", f"{w} stage")
            if not 0 < below < last:
                c.err(f"{w}: stages need 'below' falling from under 1 toward 0, in the order listed")
            else:
                last = below
            if not isinstance(s.get("name"), str) or not 1 <= utf8_len(s["name"]) <= 48:
                c.err(f"{w}: a stage needs a name of at most 48 characters")
        elif s.get("name", "") != "":
            c.err(f"{w}: only a stage has a name")
        since = c.number(s, "from", f"{w} {t}") if "from" in s else 1.0
        until = c.number(s, "until", f"{w} {t}") if "until" in s else 0.0
        if (since != 1 or until != 0) and t in ("stage", "adds", "enrage", "enrage_timer", "bond"):
            c.err(f"{w}: 'from' and 'until' are for what it does over and over (not stage, adds, enrage, enrage_timer or bond)")
        if not 0 <= until < since <= 1:
            c.err(f"{w}: 'from' and 'until' must satisfy 0 <= until < from <= 1")
    if stages > MAX_STAGES:
        c.err(f"{w}: at most {MAX_STAGES} stages")


def check_bands(c, zones: list[dict], mobs: dict, max_level: int) -> None:
    """Every spawn's mob fits its zone's band; every level 1..max is covered by some reachable zone."""
    covered = [False] * (max_level + 2)
    for z in zones:
        kind = z.get("kind", "outdoor")
        if kind == "test":
            continue
        lv = z.get("levels", {}) or {}
        lo, hi = int(lv.get("min", 1)), int(lv.get("max", max_level))
        if kind in ("outdoor", "dungeon"):
            for L in range(lo, hi + 1):
                if 1 <= L <= max_level:
                    covered[L] = True
        for sp in z.get("spawns", []):
            for mid in (sp.get("mob"), sp.get("rare")):
                m = mobs.get(mid or "")
                if not m or m.get("guard") or m.get("civilian") is True or m.get("practice") is True:  # Phase 36: townsfolk have no level band (78: nor have practice dummies)
                    continue
                if kind == "hub":
                    c.err(f"zone '{z.get('id')}': hubs hold only guards and townsfolk, not '{mid}'")
                    continue
                if not lo - BAND_SLACK <= int(m.get("level", 1)) <= hi + BAND_SLACK:
                    c.err(f"zone '{z.get('id')}' (levels {lo}-{hi}): mob '{mid}' is level {m.get('level')}, outside the band")
    gaps = [L for L in range(1, max_level + 1) if not covered[L]]
    if gaps:
        c.err(f"no outdoor zone or dungeon covers levels {gaps[0]}..{gaps[-1]} (a dead end in the 1-{max_level} path)")


def check_mobs(c, mobs: dict, mob_spells: list[dict], factions: list[dict], races: set, run_speed: float = 7.0) -> None:
    fac_ids = set()
    for f in factions:
        fid = f.get("id")
        if fid in fac_ids:
            c.err(f"faction '{fid}': defined twice")
        fac_ids.add(fid)
        if not -2000 <= int(f.get("default", 0)) <= 2000:
            c.err(f"faction '{fid}': default must be within -2000..2000")
        for r in (f.get("race_mods") or {}):
            if r not in races:
                c.err(f"faction '{fid}': race_mods names unknown race '{r}'")
    for f in factions:
        for other, v in (f.get("hits") or {}).items():
            if other not in fac_ids:
                c.err(f"faction '{f.get('id')}': hits name unknown faction '{other}'")
            if not -500 <= int(v) <= 500:
                c.err(f"faction '{f.get('id')}': a hit must be within -500..500")
    spell_ids = set()
    friendly_ids = set()
    for s in mob_spells:
        sid = s.get("id")
        if sid in spell_ids:
            c.err(f"mob spell '{sid}': defined twice")
        spell_ids.add(sid)
        target = s.get("target")
        if target not in ("enemy", "friendly"):
            c.err(f"mob spell '{sid}': target must be enemy or friendly")
        if s.get("facing", False) is not False:  # Phase 21: only class abilities check facing
            c.err(f"mob spell '{sid}': 'facing' applies only to class abilities")
        if target == "friendly":
            friendly_ids.add(sid)
        allowed = SUPPORT_SPELL_EFFECTS if target == "friendly" else MOB_SPELL_EFFECTS
        for e in s.get("effects", []):
            if e.get("type") not in allowed:
                what = "heals and buffs only" if target == "friendly" else "harmful effects only"
                c.err(f"mob spell '{sid}': effect '{e.get('type')}' is not allowed ({what})")
    for mid, m in mobs.items():
        if fac_ids and m.get("faction") not in fac_ids:
            c.err(f"mob '{mid}': unknown faction '{m.get('faction')}'")
        if m.get("boss") and not m.get("named"):
            c.err(f"mob '{mid}': a boss must also be named")
        check_stages(c, mid, m.get("specials", []))
        for s in m.get("specials", []):
            t = s.get("type")
            if t not in SPECIAL_TYPES:
                c.err(f"mob '{mid}': unknown special type '{t}'")
                continue
            if t in ("proc", "cast", "aoe", "support") and s.get("effect") not in spell_ids:
                c.err(f"mob '{mid}': special names unknown mob spell '{s.get('effect')}'")
            elif t in ("proc", "cast", "aoe", "support") and (t == "support") != (s.get("effect") in friendly_ids):
                c.err(f"mob '{mid}': " + ("support casts a friendly mob spell" if t == "support" else f"{t} casts an enemy mob spell"))
            if t == "support":
                w = f"mob '{mid}' support"
                if not 2 <= c.number(s, "every", w) <= 600:
                    c.err(f"mob '{mid}': support needs 'every' of 2..600 seconds")
                if not 0 < c.number(s, "range", w) <= 100:
                    c.err(f"mob '{mid}': support needs a range of (0, 100]")
                if "below" in s and not 0 <= c.number(s, "below", w) < 1:
                    c.err(f"mob '{mid}': support 'below' must be in [0, 1)")
            if t in ("proc", "rampage") and not 0 < float(s.get("chance", 0)) <= 1:
                c.err(f"mob '{mid}': {t} needs a chance in (0, 1]")
            if t in ("cast", "aoe", "summon") and not 2 <= float(s.get("every", 0)) <= 600:
                c.err(f"mob '{mid}': {t} needs 'every' of 2..600 seconds")
            check_strike(c, f"mob '{mid}' {t}", s, run_speed)
            check_together(c, mid, s, mobs, {x.get("id"): x for x in mob_spells})
            if t == "adds":
                add = mobs.get(s.get("mob", ""))
                if add is None:
                    c.err(f"mob '{mid}': adds name unknown mob '{s.get('mob')}'")
                elif add.get("boss"):
                    c.err(f"mob '{mid}': adds cannot be bosses")
                elif any("warn" in x for x in add.get("specials", [])):  # Phase 61
                    c.err(f"mob '{mid}': its helper '{s.get('mob')}' has a strike of its own, which would hold up this one's")
                at = s.get("at", [])
                if not at or any(not 0 < float(a) < 1 for a in at) or any(at[i] >= at[i - 1] for i in range(1, len(at))):
                    c.err(f"mob '{mid}': adds 'at' must fall from below 1 toward 0")
            if t == "enrage" and not 0 < float(s.get("below", 0)) < 1:
                c.err(f"mob '{mid}': enrage needs 'below' in (0, 1)")
            if t == "enrage_timer" and not 10 <= float(s.get("seconds", 0)) <= 3600:
                c.err(f"mob '{mid}': enrage_timer needs 'seconds' of 10..3600")


def check_quests(c, quests: list[dict], npcs: dict, mobs: dict, items: dict, factions: set, classes: set, max_level: int, spawned: set,
                 recipes: set | None = None, group_max: int = 6, tokens: set | None = None) -> None:
    """`tokens`: the items world events pay in (Phase 65)."""
    ids = set()
    by_id = {q.get("id"): q for q in quests}
    # Phase 59: quest items that quests themselves pay out (bounty seals), so one may ask for them without a drop: item ->
    # the quests that pay it, but for those that ask for it themselves without one.
    rewarded: dict[str, set] = {}
    given: dict[str, str] = {}  # what a giver hands over -> the quest: two alike, and abandoning one takes the other's
    for q in quests:
        r = q.get("rewards") if isinstance(q.get("rewards"), dict) else {}
        wants = {s.get("item") for s in q.get("steps", []) if isinstance(s, dict) and not s.get("drops_from")}
        paid = [i.get("item") for i in r.get("items") or [] if isinstance(i, dict)]
        paid += [i for i in r.get("choices") or [] if isinstance(i, str)] if isinstance(r.get("choices"), list) else []
        for item in paid:
            if item not in wants:
                rewarded.setdefault(item, set()).add(q.get("id"))

    def qnpc(w: str, nid, what: str) -> None:
        n = npcs.get(nid or "")
        if n is None:
            c.err(f"{w}: {what} '{nid}' is not an NPC")
        elif n.get("role") not in ("questgiver", "delver", "deedkeeper"):
            c.err(f"{w}: {what} '{nid}' must have role questgiver, delver or deedkeeper")

    def no_bag(w: str, it) -> None:  # handing one over would take what is in it too, or leave that nowhere
        if it is not None and it.get("kind") == "bag":
            c.err(f"{w}: a quest cannot ask for a bag ('{it.get('id')}')")

    def talk_npc(w: str, nid) -> None:  # Phase 46: a merchant, banker or soulbinder will do too
        n = npcs.get(nid) if isinstance(nid, str) else None
        if n is None:
            c.err(f"{w}: talk step npc '{nid}' is not an NPC")
        elif n.get("role") not in ("questgiver", "vendor", "banker", "binder"):
            c.err(f"{w}: talk step npc '{nid}' must have role questgiver, vendor, banker or binder")

    for q in quests:
        qid = q.get("id")
        w = f"quest '{qid}'"
        if qid in ids:
            c.err(f"{w}: defined twice")
        ids.add(qid)
        if "teachers" in q:  # Phase 79: tools/first_hour_check.py
            pass
        else:
            qnpc(w, q.get("giver"), "giver")
        if q.get("turn_in"):
            qnpc(w, q["turn_in"], "turn_in")
        lvl = int(q.get("level", 1))
        mn = int(q.get("min_level", max(1, lvl - 5)))
        if not 1 <= mn <= lvl <= max_level:
            c.err(f"{w}: levels must satisfy 1 <= min_level <= level <= max_level")
        for cl in q.get("classes", []):
            if cl not in classes:
                c.err(f"{w}: unknown class '{cl}'")
        for pre in q.get("prereqs", []):
            if pre not in by_id:
                c.err(f"{w}: unknown prerequisite '{pre}'")
            elif by_id[pre].get("repeatable") or by_id[pre].get("daily") or by_id[pre].get("weekly"):
                c.err(f"{w}: prerequisite '{pre}' is repeatable, which never counts as done")
        steps = q.get("steps", [])
        if not 1 <= len(steps) <= 12:
            c.err(f"{w}: needs 1..12 steps")
        for s in steps:
            t = s.get("type")
            if t == "kill":
                for m in s.get("mobs", []):
                    if m not in mobs:
                        c.err(f"{w}: kill step names unknown mob '{m}'")
                    elif m not in spawned:
                        c.err(f"{w}: kill step names '{m}', which no zone spawns (a dead end)")
                if not s.get("mobs"):
                    c.err(f"{w}: a kill step needs mobs")
            elif t == "collect":
                it = items.get(s.get("item", ""))
                if it is None:
                    c.err(f"{w}: collect step names unknown item '{s.get('item')}'")
                no_bag(w, it)
                for m in s.get("drops_from", []):
                    if m not in mobs:
                        c.err(f"{w}: drops_from names unknown mob '{m}'")
                if s.get("drops_from") and it is not None and it.get("kind") != "quest":
                    c.err(f"{w}: only quest items drop from 'drops_from'")
                if not s.get("drops_from") and it is not None and it.get("kind") == "quest" and s.get("item") not in rewarded and s.get("item") not in (tokens or ()):
                    c.err(f"{w}: quest item '{s.get('item')}' has no 'drops_from' and no other quest rewards it, so nobody can have it")
            elif t in ("talk", "deliver"):
                talk_npc(w, s.get("npc"))
                if s.get("item") and s["item"] not in items:
                    c.err(f"{w}: delivery names unknown item '{s['item']}'")
                no_bag(w, items.get(s.get("item") or ""))
            elif t == "craft":  # Phase 16: successful combines of a recipe
                rec = s.get("recipe")
                if not isinstance(rec, str):
                    c.err(f"{w}: a craft step needs a recipe id")
                elif recipes is not None and rec not in recipes:
                    c.err(f"{w}: craft step names unknown recipe '{rec}'")
            elif t != "act":  # Phase 78: tools/first_hour_check.py
                c.err(f"{w}: step type must be kill, collect, talk, deliver, craft or act")
            if not s.get("text"):
                c.err(f"{w}: each step needs a journal text")
        for g in q.get("give", []):
            if given.setdefault(g.get("item", ""), qid) != qid and not q.get("epic"):
                c.err(f"{w}: hands over '{g.get('item')}', as '{given[g.get('item', '')]}' does: abandoning one would take the other's")
            if items.get(g.get("item", ""), {}).get("kind") != "quest":
                c.err(f"{w}: only quest items are handed out on accepting ('{g.get('item')}')")
            elif not items.get(g.get("item", ""), {}).get("no_trade"):
                c.err(f"{w}: items handed out on accepting must be no-trade ('{g.get('item')}')")  # abandoning takes them back
            elif items.get(g.get("item", ""), {}).get("value", 0) > 0:  # sell, abandon, accept again would mint coin
                c.err(f"{w}: items handed out on accepting must have no vendor value ('{g.get('item')}')")
            count = g.get("count", 1)
            if not isinstance(count, int) or isinstance(count, bool) or not 1 <= count <= 100:
                c.err(f"{w}: given counts must be 1..100")  # Phase 19, as the server checks
        r = q.get("rewards", {}) or {}
        for it in r.get("items", []):
            if it.get("item") not in items:
                c.err(f"{w}: rewards unknown item '{it.get('item')}'")
        if not isinstance(q.get("daily", False), bool):
            c.err(f"{w}: daily must be true or false")
        if not isinstance(q.get("weekly", False), bool):  # Phase 61
            c.err(f"{w}: weekly must be true or false")
        elif q.get("weekly") and q.get("daily"):
            c.err(f"{w}: is daily or weekly, not both")
        if "group" in q and not 1 <= c.integer(q, "group", w) <= group_max:
            c.err(f"{w}: group must be 1..{group_max}")
        choices = r.get("choices", [])  # Phase 59: the player picks one, as the server checks
        if not isinstance(choices, list) or not all(isinstance(i, str) for i in choices):
            c.err(f"{w}: choices must be a list of item ids")
            choices = []
        elif "choices" in r and not 2 <= len(choices) <= 8:
            c.err(f"{w}: a choice of rewards is of 2..8")
        for n, iid in enumerate(choices):
            it = items.get(iid)
            if it is None:
                c.err(f"{w}: offers unknown item '{iid}'")
            elif int(it.get("req_level", 1)) > lvl:
                c.err(f"{w}: offers '{iid}' of level {it.get('req_level')}, above the quest's own {lvl}")
            elif it.get("lore") and any(g.get("item") == iid for g in r.get("items", []) + q.get("give", [])):
                c.err(f"{w}: lore item '{iid}' may be granted only once, one at a time")
            if iid in choices[:n]:
                c.err(f"{w}: offers '{iid}' twice")
            if len(f"choose:{qid}:{iid}") > 64:
                c.err(f"{w}: its id and the offered item '{iid}' are too long together")
        seen: set = set()  # across the gift and the reward too (a carried lore gift would block the reward)
        for grants in (q.get("give", []), r.get("items", [])):  # Phase 19, as the server checks
            for g in grants:
                if items.get(g.get("item", ""), {}).get("lore") and (g.get("count", 1) != 1 or g.get("item") in seen):
                    c.err(f"{w}: lore item '{g.get('item')}' may be granted only once, one at a time")
                seen.add(g.get("item"))
        for f in (r.get("faction") or {}):
            if f not in factions:
                c.err(f"{w}: rewards standing with unknown faction '{f}'")
        if not 0 <= float(r.get("xp", 0)) <= 3:
            c.err(f"{w}: xp must be 0..3 levels")
    # Prerequisites never loop.
    state: dict = {}

    def visit(qid: str) -> bool:
        if state.get(qid) == 1:
            return False
        if state.get(qid) == 2:
            return True
        state[qid] = 1
        for pre in by_id.get(qid, {}).get("prereqs", []):
            if pre in by_id and not visit(pre):
                return False
        state[qid] = 2
        return True

    for qid in by_id:
        if not visit(qid):
            c.err(f"quest '{qid}': its prerequisites loop back to it")
            break
    # Every class has an epic chain that ends in a weapon it may use.
    for cl in sorted(classes):
        ends = [q for q in quests if q.get("epic") and q.get("classes") == [cl] and (q.get("rewards") or {}).get("items")]
        if not ends:
            c.err(f"class '{cl}': no epic quest chain ends in a reward")
            continue
        for q in ends:
            for it in q["rewards"]["items"]:
                item = items.get(it.get("item"), {})
                if item.get("rarity") != "epic" or item.get("classes") != [cl]:
                    c.err(f"quest '{q['id']}': the epic reward '{it.get('item')}' must be an epic item for {cl} alone")
                if not 46 <= int(item.get("req_level", 0)) <= 50:
                    c.err(f"quest '{q['id']}': the epic reward should be for level 46-50")


TALLIES = ("kill", "named", "craft", "bounty", "hire", "errand", "event", "event:raid", "event:rift", "event:giant", "event:siege", "event_foremost", "delve",
           "delve_depth", "delve_elder")  # deeds.hpp


def check_marks(c, marks, deeds) -> None:
    """Phase 69: the marks the deeds' points earn (quests.json), as content_quests.cpp checks them."""
    if not isinstance(marks, list) or not all(isinstance(m, dict) for m in marks):
        c.err("quests.json: 'deed_marks' must be an array of objects")
        return
    if len(marks) > 5:
        c.err("quests.json: at most 5 deed marks")
    total = sum(d["points"] for d in deeds if isinstance(d, dict) and isinstance(d.get("points"), int)) if isinstance(deeds, list) else 0
    last = 0
    for m in marks:
        name, points = c.string(m, "name", "deed_marks"), c.integer(m, "points", "deed_marks")
        if not 1 <= utf8_len(name) <= 24:
            c.err("deed_marks: a name must be 1..24 characters")
        if not last < points <= total:
            c.err(f"deed mark '{name}': points must rise, and be no more than all deeds give")
        last = points


def check_deeds(c, deeds, quests: list[dict], mobs: dict, zones: dict, max_level: int) -> None:
    """Phase 63: deeds (quests.json), as content_quests.cpp checks them."""
    if not isinstance(deeds, list) or not all(isinstance(d, dict) for d in deeds):
        c.err("quests.json: 'deeds' must be an array of objects")
        return
    if len(deeds) > 96:
        c.err("quests.json: at most 96 deeds")
    by_id = {q.get("id"): q for q in quests}
    again = {q.get("id") for q in quests if isinstance(q.get("id"), str) and (q.get("repeatable") or q.get("daily") or q.get("weekly"))}
    once = sum(1 for q in quests if isinstance(q.get("id"), str) and q["id"] not in again and not q.get("classes"))
    bodies = {b for m in mobs.values() if isinstance(b := m.get("body", "humanoid"), str)}
    seen = set()
    for d in deeds:
        w = f"deed '{d.get('id')}'"
        did, group, name, text = (c.string(d, k, w) for k in ("id", "group", "name", "text"))
        if did in seen:
            c.err(f"{w}: defined twice")
        seen.add(did)
        if not 1 <= utf8_len(did) <= 32:
            c.err(f"{w}: id must be 1..32 characters")
        if not 1 <= utf8_len(group) <= 32 or not 1 <= utf8_len(name) <= 48 or not 1 <= utf8_len(text) <= 128:
            c.err(f"{w}: group must be 1..32, name 1..48 and text 1..128 characters")
        if not 1 <= c.integer(d, "points", w) <= 100:
            c.err(f"{w}: points must be 1..100")
        lists = {k: c.str_list(d, k, w) if k in d else [] for k in ("places", "slain", "quests")}
        tally = c.string(d, "tally", w) if "tally" in d else ""
        count, done, contracts, level = (c.integer(d, k, w) if k in d else 0 for k in ("count", "quests_done", "contracts", "level"))
        if sum(map(bool, (tally, *lists.values(), done, contracts, level))) != 1:
            c.err(f"{w}: must ask for exactly one kind of thing")
        if tally and tally not in TALLIES and not (tally.startswith("kill:") and tally[5:] in bodies):
            c.err(f"{w}: nothing counts '{tally}'")
        if not (1 <= count <= 1000000 if tally else count == 0):
            c.err(f"{w}: a tally, and only a tally, needs a count of 1..1000000")
        for zid in lists["places"]:
            if zid not in zones or zones[zid].get("kind") == "test":
                c.err(f"{w}: places names '{zid}', which is no zone of the world")
        for mid in lists["slain"]:
            if not mobs.get(mid, {}).get("boss"):
                c.err(f"{w}: slain names '{mid}', which is no boss")
        for qid in lists["quests"]:
            if qid not in by_id or qid in again:
                c.err(f"{w}: quests names '{qid}', which is no quest that stays done")
        if not 0 <= done <= once:
            c.err(f"{w}: quests_done must be 0..{once}, as many as anyone can do")
        if not 0 <= contracts <= 10000:
            c.err(f"{w}: contracts must be 0..10000")
        if not 0 <= level <= max_level:
            c.err(f"{w}: level must be 0..max_level")


def check_titles(c, titles, quests: list[dict], mobs: dict, max_level: int) -> None:
    """Phase 61: titles (quests.json), each earned by something that can be done; as content_quests.cpp checks them."""
    if not isinstance(titles, list) or not all(isinstance(t, dict) for t in titles):
        c.err("quests.json: 'titles' must be an array of objects")
        return
    if len(titles) > 64:
        c.err("quests.json: at most 64 titles")
    by_id = {q.get("id"): q for q in quests}
    seen = set()
    for t in titles:
        w = f"title '{t.get('id')}'"
        tid, text, how = (c.string(t, k, w) for k in ("id", "text", "how"))
        if tid in seen:
            c.err(f"{w}: defined twice")
        seen.add(tid)
        if not 1 <= utf8_len(tid) <= 32:
            c.err(f"{w}: id must be 1..32 characters")
        if not 1 <= utf8_len(text) <= 48 or not 1 <= utf8_len(how) <= 128:
            c.err(f"{w}: text must be 1..48 and how 1..128 characters")
        lists = {k: c.str_list(t, k, w) if k in t else [] for k in ("quests", "any_quest", "slain")}
        contracts = c.integer(t, "contracts", w) if "contracts" in t else 0
        level = c.integer(t, "level", w) if "level" in t else 0
        tally = c.string(t, "tally", w) if "tally" in t else ""  # Phase 65
        count = c.integer(t, "count", w) if "count" in t else 0
        if not any(lists.values()) and contracts == 0 and level == 0 and not tally:
            c.err(f"{w}: asks for nothing")
        if tally and tally not in TALLIES:
            c.err(f"{w}: nothing counts '{tally}'")
        if not (1 <= count <= 1000000 if tally else count == 0):
            c.err(f"{w}: a tally, and only a tally, needs a count of 1..1000000")
        for qid in lists["quests"] + lists["any_quest"]:
            q = by_id.get(qid)
            if q is None:
                c.err(f"{w}: names unknown quest '{qid}'")
            elif q.get("repeatable") or q.get("daily") or q.get("weekly"):
                c.err(f"{w}: names '{qid}', which is repeatable and never counts as done")
            elif qid in lists["quests"] and 0 < (q.get("max_level") or 0) < max_level:  # Phase 81
                c.err(f"{w}: names '{qid}', which nobody above level {q['max_level']} is offered")
        for mid in lists["slain"]:
            if not mobs.get(mid, {}).get("boss"):
                c.err(f"{w}: slain names '{mid}', which is no boss")
        if not 0 <= contracts <= 10000:
            c.err(f"{w}: contracts must be 0..10000")
        if not 0 <= level <= max_level:
            c.err(f"{w}: level must be 0..max_level")
