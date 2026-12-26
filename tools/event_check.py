"""Phase 65: checks content/events.json (world events) as server/src/game/events.cpp does at startup, and that each can
be fought where it is put: its levels are its zone's, its creatures are near them, and nothing stands on its shards or where
people arrive. Used by tools/validate_content.py."""
from __future__ import annotations

import math

from progression_check import utf8_len

RANGES = {"first_seconds": (0, 86400), "gap_min": (60, 86400), "muster_seconds": (10, 1800), "linger_seconds": (15, 120), "radius": (20, 200),
          "health_per_extra": (0, 2), "pack_per_extra": (0, 2), "taken_share": (0, 2), "heal_share": (0, 2), "good_share": (0, 1), "lost_share": (0, 1),
          "follow_seconds": (10, 3600), "watch_blow": (0.001, 0.5), "watch_blow_leader": (0.0001, 0.5), "raider_blow": (0.001, 0.5), "watch_hits": (0, 1),
          "arrive_grace": (0, 60)}
TIERS = {"xp": 1, "coin": 10, "tokens": 20}
KINDS = ("march", "rift", "giant", "siege")
ABOVE, BELOW = 3, 6  # an event's creatures are no more than so many levels above, or below, those it is for


def token_items(doc) -> set[str]:
    """The items world events pay in."""
    rows = doc.get("tokens") if isinstance(doc, dict) else None
    return {t["item"] for t in rows if isinstance(t, dict) and isinstance(t.get("item"), str)} if isinstance(rows, list) else set()


def _num(v) -> bool:
    return isinstance(v, (int, float)) and not isinstance(v, bool) and abs(v) <= 1e5


def _point(p) -> bool:
    return isinstance(p, list) and len(p) == 2 and all(_num(v) for v in p)


def walled(zone: dict, x: float, z: float, room: float) -> bool:
    """Whether (x, z) is within `room` of one of the zone's walls (either way of turning: it is only to be kept clear of)."""
    walls = zone.get("walls")
    for w in walls if isinstance(walls, list) else []:
        if not isinstance(w, dict) or not all(_num(w.get(k)) for k in ("x", "z", "hx", "hz")) or not _num(w.get("yaw", 0.0)):
            continue  # (reported with the zone)
        dx, dz, a = x - w["x"], z - w["z"], w.get("yaw", 0.0)
        for s in (1.0, -1.0):
            if abs(dx * math.cos(a) - s * dz * math.sin(a)) < w["hx"] + room and abs(s * dx * math.sin(a) + dz * math.cos(a)) < w["hz"] + room:
                return True
    return False


def check_rules(c, rules: dict) -> None:
    w = "events.rules"
    got = {}
    for key, (lo, hi) in RANGES.items():
        got[key] = c.number(rules, key, w)
        if not lo <= got[key] <= hi:
            c.err(f"{w}: {key} is out of range")
    if not got["gap_min"] <= c.number(rules, "gap_max", w) <= 86400:
        c.err(f"{w}: gap_max is out of range")
    if not got["good_share"] <= c.number(rules, "great_share", w) <= 1:
        c.err(f"{w}: great_share is out of range")
    if not 1 <= c.integer(rules, "most_counted", w) <= 72:
        c.err(f"{w}: most_counted is out of range")
    for key, most in TIERS.items():
        v = rules.get(key)
        kinds = int if key == "tokens" else (int, float)
        if not isinstance(v, list) or len(v) != 3 or not all(isinstance(n, kinds) and not isinstance(n, bool) for n in v):
            c.err(f"{w}.{key}: must be three numbers, one for each tier")
        elif not 0 <= v[0] <= v[1] <= v[2] <= most:
            c.err(f"{w}: {key} is out of range")


def check_events(c, doc, items: dict, mobs: dict, zones: list[dict], max_level: int) -> None:
    """`items` and `mobs`: by id."""
    doc = c.obj(doc, "events.json")
    check_rules(c, c.obj(doc.get("rules"), "events.rules"))
    last = 0
    for t in c.list_of(doc, "tokens", "events.json"):
        iid, level = c.string(t, "item", "events.tokens"), c.integer(t, "level", "events.tokens")
        it = items.get(iid)
        if it is None:
            c.err(f"events.tokens: unknown item '{iid}'")
        elif it.get("kind") != "quest" or it.get("lore"):
            c.err(f"events.tokens: '{iid}' must be a quest item one may have many of")
        if not last < level <= max_level:
            c.err("events.tokens: levels must rise, from 1 to max_level")
        last = level

    events = c.list_of(doc, "events", "events.json")
    c.ids(events, "event")
    zone_by = {z.get("id"): z for z in zones}
    for e in events:
        w = f"event '{e.get('id')}'"
        kind = c.string(e, "kind", w)
        if kind not in KINDS:
            c.err(f"{w}: kind must be march, rift, giant or siege")
            continue
        if any(not 1 <= utf8_len(c.string(e, k, w)) <= 64 for k in ("place", "goal")):
            c.err(f"{w}: place and goal must be 1..64 characters")
        if any(not 1 <= utf8_len(c.string(e, k, w)) <= 200 for k in ("call", "won", "lost")):
            c.err(f"{w}: call, won and lost must be 1..200 characters")
        lo, hi = c.integer(e, "min_level", w), c.integer(e, "max_level", w)
        if not 1 <= lo <= hi <= max_level:
            c.err(f"{w}: levels must be 1..max_level, min first")
        if not 60 <= c.number(e, "seconds", w) <= 3600:
            c.err(f"{w}: seconds must be 60..3600")
        zid = c.string(e, "zone", w)
        z = zone_by.get(zid)
        if z is None:
            c.err(f"{w}: unknown zone '{zid}'")
            continue
        siege = kind == "siege"
        waved = kind in ("march", "siege")
        if z.get("kind") != ("hub" if siege else "outdoor"):
            c.err(f"{w}: only a city's gate is attacked, not '{zid}'" if siege else f"{w}: events are for the open country, not '{zid}'")
            continue
        band = z.get("levels") if isinstance(z.get("levels"), dict) else {}
        if not siege and (lo, hi) != (band.get("min"), band.get("max")):
            c.err(f"{w}: its levels must be its zone's")

        way = e.get("way")
        if not isinstance(way, list) or not all(_point(p) for p in way):
            c.err(f"{w}: 'way' must be a list of [x, z] points")
            way = []
        mx, mz = c.spawn(e, "muster", w)
        b = z.get("bounds") if isinstance(z.get("bounds"), dict) else {}
        if not all(_num(b.get(k)) for k in ("min_x", "max_x", "min_z", "max_z")) or not (_num(mx) and _num(mz)):
            continue  # (reported with the zone, or above)
        inside = lambda x, z_: b["min_x"] < x < b["max_x"] and b["min_z"] < z_ < b["max_z"]  # noqa: E731
        if not all(inside(x, y) for x, y in way) or not inside(mx, mz):
            c.err(f"{w}: its way or muster point is outside the zone")
        watch = c.obj(e.get("watch"), f"{w}.watch") if siege or "watch" in e else {}
        if siege != ("watch" in e):
            c.err(f"{w}: an attack on a city, and only that, has a watch")
        posts = watch.get("posts", []) if siege else []
        if siege:
            if not (mobs.get(c.string(watch, "mob", f"{w}.watch")) or {}).get("guard"):
                c.err(f"{w}: watch names '{watch.get('mob')}', which is no guard")
            if not isinstance(posts, list) or not all(_point(p) for p in posts):
                c.err(f"{w}.watch: 'posts' must be a list of [x, z] points")
                posts = []
            elif not 1 <= len(posts) <= 12:
                c.err(f"{w}: its watch needs 1..12 posts")
            if not all(inside(x, y) for x, y in posts):
                c.err(f"{w}: a post of its watch is outside the zone")
        for x, y in [(mx, mz)] + [tuple(p) for p in posts] + ([tuple(p) for p in way] if kind == "rift" else []):
            if any(math.hypot(x - o["x"], y - o["z"]) < o["radius"] + 0.5 for o in (z.get("obstacles") if isinstance(z.get("obstacles"), list) else [])
                   if isinstance(o, dict) and all(_num(o.get(k)) for k in ("x", "z", "radius"))) or walled(z, x, y, 0.5):
                c.err(f"{w}: something stands at ({x:g}, {y:g})")

        def mob(mid, what: str, lead: bool = False) -> None:
            m = mobs.get(mid)
            if m is None:
                c.err(f"{w}: {what} names unknown mob '{mid}'")
                return
            if m.get("guard") or m.get("civilian"):
                c.err(f"{w}: {what} names '{mid}', which is no monster")
            if m.get("boss") and not lead:
                c.err(f"{w}: {what} names '{mid}', a boss")
            level = m.get("level")
            if isinstance(level, int) and not lo - BELOW <= level <= hi + ABOVE:
                c.err(f"{w}: {what} names '{mid}' of level {level}, which is no match for levels {lo} to {hi}")

        def pack(k, what: str) -> None:
            k = c.obj(k, f"{w}.{what}")
            some = c.str_list(k, "mobs", f"{w}.{what}")
            if not some or not 1 <= c.integer(k, "count", f"{w}.{what}") <= 12:
                c.err(f"{w}: {what} needs mobs and a count of 1..12")
            for mid in some:
                mob(mid, what)

        if "bears" in e:  # (read by the server whatever it is; missing on a march: told below)
            c.integer(e, "bears", w)
        for k in ("wave_seconds", "through_seconds"):
            if k in e:
                c.number(e, k, w)
        leader = c.string(e, "leader", w, required=False)
        if leader:
            mob(leader, "leader", lead=True)
        waves = e.get("waves", [])
        if not isinstance(waves, list):
            c.err(f"{w}: 'waves' must be a list")
            waves = []
        if waved != bool(waves):
            c.err(f"{w}: a march, and only a march, has waves")
        if waved:
            if len(waves) > 12:
                c.err(f"{w}: at most 12 waves")
            for k in waves:
                pack(k, "waves")
            if not 1 <= c.integer(e, "bears", w) <= 100:
                c.err(f"{w}: a march needs 'bears' of 1..100")
            if not 10 <= c.number(e, "wave_seconds", w) <= 300:
                c.err(f"{w}: wave_seconds must be 10..300")
        elif e.get("bears"):
            c.err(f"{w}: only a march has 'bears'")
        shard = c.string(e, "shard", w, required=False)
        if (kind == "rift") != bool(shard):
            c.err(f"{w}: a rift, and only a rift, has a shard")
        if kind == "rift":
            mob(shard, "shard")
            pack(e.get("through"), "through")
            if not 3 <= c.number(e, "through_seconds", w) <= 120:
                c.err(f"{w}: through_seconds must be 3..120")
            if not 1 <= len(way) <= 8:
                c.err(f"{w}: a rift has 1..8 shards")
        else:
            if e.get("through"):
                c.err(f"{w}: only a rift lets creatures through")
            if not 2 <= len(way) <= 64:
                c.err(f"{w}: its way needs 2..64 points")
        if kind == "giant" and not leader:
            c.err(f"{w}: a giant needs a leader (itself)")
        if "only_after" in e and not isinstance(e["only_after"], bool):
            c.err(f"{w}: only_after must be true or false")
        c.string(e, "if_lost", w, required=False)
    check_chains(c, events)


def check_chains(c, events: list[dict]) -> None:
    """Phase 69: what comes of losing one is another event, and it all comes to an end."""
    leads = {e["id"]: e.get("if_lost") or "" for e in events if isinstance(e.get("id"), str) and isinstance(e.get("if_lost", ""), str)}
    for e in events:
        eid, w = e.get("id"), f"event '{e.get('id')}'"
        if not isinstance(eid, str) or eid not in leads:
            continue
        if leads[eid] and leads[eid] not in leads:
            c.err(f"{w}: if_lost names unknown event '{leads[eid]}'")
        if e.get("only_after") is True and eid not in leads.values():
            c.err(f"{w}: it only comes after another, but none leads to it")
        at, seen = eid, set()
        while at and at not in seen:
            seen.add(at)
            at = leads.get(at, "")
        if at:
            c.err(f"{w}: losing it leads round in a circle")
