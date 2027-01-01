#!/usr/bin/env python3
"""Phase 78: the first hour, checked. tools/validate_content.py calls check() here: what the server checks about the quests of
first steps (server/src/game/content_quests.cpp) and the practice yards, and besides, that each city has something to do at
every level to the tenth, with quarry of that level near its gate; and that the tips can be shown (content/tips.json).

  python3 tools/first_hour_check.py     # what each city offers, level by level, and how much of the level it is worth
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ACTS = ("ability", "sit", "wear", "consider", "loot", "visit", "hire", "delve", "learn", "feat")  # quests.hpp act::kAll
FEATS = ("guard", "hold_two", "shed", "pull", "caught", "two_ills", "unseen", "bare_win", "untouched", "pet_win", "mend", "ward_other", "twist", "three_songs",
         "slept", "asleep_win", "feigned", "together", "front", "behind", "kept_up", "one_down",
         "hold_three", "three_ills", "two_asleep", "fled", "many_struck", "brink",
         "three_asleep", "bested", "three_down", "wearied",
         "rallied", "stand_fast", "two_at_once", "whole")  # quests.hpp feat::kAll
ALONE = ("hold_two", "bare_win", "hold_three", "bested", "three_down", "stand_fast")  # ... and those that anybody can bring off by themselves, whatever their class
SLOTS = ("head", "face", "neck", "shoulders", "back", "chest", "arms", "wrist1", "wrist2", "hands", "finger1", "finger2", "waist", "legs", "feet",
         "primary", "secondary", "ranged", "ammo", "ear1", "ear2")
# When a tip may be shown (client/scripts/ui/tips_ui.gd): each once.
TIP_TIMES = ("death", "full_pack", "scroll", "level", "too_strong", "hurt", "tired", "moved_casting", "invited", "dungeon", "better_gear", "company", "delve", "coin", "dark")
ARMORS = ["cloth", "leather", "chain", "plate"]  # each class wears its own and what is lighter (items.cpp)
LADDER = 60       # levels each city has a quest for
BELOW = 3         # levels under the quest's that some of its quarry must reach
FAR = 2           # zones off that a quest's quarry may be, for the ladder
WIDER = ((9, 2), (14, 3), (20, 4), (25, 5), (36, 7), (46, 8), (51, 9))  # (Phase 80, 81, 83, 84) from a level on, a giver (and their quarry) may be so many zones off: the road leads outward
_KEY = re.compile(r"\{([^{}]*)\}")


def actions() -> set[str]:
    """The actions a key can be named for, out of the client's own list."""
    text = (ROOT / "client" / "scripts" / "keybinds.gd").read_text(encoding="utf-8")
    return set(re.findall(r'^\t\["([a-z0-9_]+)", "', text, re.M))


def check_words(c, w: str, text, most: int, known: set[str]) -> None:
    if not isinstance(text, str) or len(text) > most:
        c.err(f"{w}: at most {most} characters of text")
        return
    for name in _KEY.findall(text):
        if name not in known:
            c.err(f"{w}: '{{{name}}}' is no action a key can be set for")
    if _KEY.sub("", text).count("{") or _KEY.sub("", text).count("}"):
        c.err(f"{w}: a brace that names no action")


def check_step(c, w: str, s: dict, npcs: dict, zones: dict, known: set[str], abilities: dict) -> None:
    if "how" in s:
        check_words(c, f"{w}: how", s["how"], 240, known)
        if isinstance(s["how"], str) and len(s["how"].encode("utf-8")) > 240 >= len(s["how"]):
            c.err(f"{w}: how is over 240 bytes, which is how the server counts")
    if s.get("type") != "act":
        if s.get("act") or s.get("what"):
            c.err(f"{w}: only an act step has 'act' and 'what'")
        return
    kind, what = s.get("act"), s.get("what", "")
    if kind not in ACTS:
        c.err(f"{w}: nobody can do '{kind}' for an act step")
    elif kind == "visit":
        if (zones.get(what) or {}).get("kind") not in ("hub", "outdoor", "dungeon"):
            c.err(f"{w}: visit names '{what}', which is no zone of the world")
    elif kind == "wear":
        if what not in SLOTS:
            c.err(f"{w}: wear names '{what}', which is no slot")
    elif kind == "learn":  # Phase 79
        if not (abilities.get(what) or {}).get("is_spell"):
            c.err(f"{w}: learn names '{what}', which is no spell")
    elif kind == "feat":
        if what not in FEATS:
            c.err(f"{w}: feat names '{what}', which nobody can bring off")
    elif kind == "ability":
        if what and what not in abilities:
            c.err(f"{w}: ability names '{what}', which is none")
    elif what:
        c.err(f"{w}: act '{kind}' has no 'what'")
    if "npc" in s and not isinstance(s["npc"], str):
        c.err(f"{w}: act step npc must be a name")
    elif s.get("npc") and s["npc"] not in npcs:
        c.err(f"{w}: act step npc '{s['npc']}' is not an NPC")


def check_lesson(c, w: str, q: dict, npcs: dict, abilities: dict) -> None:
    """Phase 79: a lesson is one class's, taught by those who teach it, and asks for nothing its pupils cannot have yet."""
    teach, cls = q["teachers"], q.get("classes") or []
    if not isinstance(teach, list) or not teach or not all(isinstance(t, str) for t in teach):
        c.err(f"{w}: teachers must be a list of NPCs")
        return
    if len(cls) != 1 or any(q.get(k) for k in ("repeatable", "daily", "weekly", "epic", "first_steps", "turn_in", "give")):
        c.err(f"{w}: a lesson is for one class, once, and ends with those who teach it")
    if teach[0] != q.get("giver"):
        c.err(f"{w}: a lesson's giver is the first of its teachers")
    if len(set(teach)) != len(teach):
        c.err(f"{w}: names a teacher twice")
    for t in teach:
        n = npcs.get(t)
        if n is None:
            c.err(f"{w}: teacher '{t}' is not an NPC")
        elif n.get("role") not in ("trainer", "questgiver"):
            c.err(f"{w}: teacher '{t}' must have role trainer or questgiver")
        elif n["role"] == "trainer" and not set(cls) & set(n.get("classes", [])):
            c.err(f"{w}: teacher '{t}' does not teach a {', '.join(cls)}")
    level = q.get("level") if isinstance(q.get("level"), int) else 1
    least = q["min_level"] if isinstance(q.get("min_level"), int) else max(1, level - 5)  # (as the server has it)
    for s in q.get("steps", []):
        a = abilities.get(s.get("what")) if isinstance(s, dict) and s.get("act") in ("learn", "ability") else None
        if a and (a.get("type") == "passive" or [a.get("class")] != cls or a.get("level", 1) > least):
            c.err(f"{w}: asks for '{s['what']}', which its pupils cannot have at level {least}")


def check_quest(c, q: dict, npcs: dict, items: dict, zones: dict, classes: list[dict], max_level: int, known: set[str], abilities: dict) -> None:
    w, lvl = f"quest '{q.get('id')}'", q.get("level", 1)
    top = q.get("max_level", 0)
    if isinstance(top, bool) or not isinstance(top, int) or (top != 0 and not lvl <= top <= max_level):
        c.err(f"{w}: max_level must be 0, or from its level to the highest")
    if not isinstance(q.get("first_steps", False), bool):
        c.err(f"{w}: first_steps must be true or false")
    elif q.get("first_steps") and (q.get("repeatable") or q.get("epic") or q.get("daily") or q.get("weekly")):
        c.err(f"{w}: first steps are taken once, by anybody")
    kit = (q.get("rewards") or {}).get("kit", [])
    if not isinstance(kit, list) or len(kit) > 3 or not all(isinstance(p, str) for p in kit):
        c.err(f"{w}: at most 3 pieces of a kit")
        kit = []
    for piece in kit:
        for armor in sorted({cl.get("armor", "plate") for cl in classes}):
            it = items.get(f"{armor}_{piece}")
            if it is None:
                c.err(f"{w}: kit names '{piece}', and there is no '{armor}_{piece}'")
            elif it.get("req_level", 1) > q.get("min_level", max(1, lvl - 5)) or it.get("lore") or it.get("races"):
                c.err(f"{w}: kit piece '{it['id']}' must be for anybody the quest is for, and one may have several")
            elif any(cl.get("armor", "plate") == armor and it.get("classes") and cl.get("id") not in it["classes"] for cl in classes) \
                    or (it.get("kind") == "armor" and (it.get("armor") not in ARMORS or ARMORS.index(it["armor"]) > ARMORS.index(armor))):
                c.err(f"{w}: kit piece '{it['id']}' cannot be worn by all who wear {armor}")
    for s in q.get("steps", []):
        if isinstance(s, dict):
            check_step(c, w, s, npcs, zones, known, abilities)
    if "teachers" in q:
        check_lesson(c, w, q, npcs, abilities)


def check_mob(c, m: dict) -> None:
    w = f"mob '{m.get('id')}'"
    if not isinstance(m.get("practice", False), bool):
        c.err(f"{w}: 'practice' must be true or false")
    elif m.get("practice") and (m.get("civilian") or m.get("guard") or m.get("aggro_radius") or m.get("wander_radius") or m.get("assist") or m.get("specials")
                                or m.get("named") or m.get("boss") or m.get("loot") or m.get("charm_immune") is not True):
        c.err(f"{w}: a practice dummy has no aggro, assist, specials or loot, cannot walk or be charmed, and is nobody")


def steps_away(zones: dict, start: str) -> dict[str, int]:
    """How many zone lines each zone is from `start`, on foot."""
    out, todo = {start: 0}, [start]
    while todo:
        at = todo.pop(0)
        for l in (zones.get(at) or {}).get("zone_lines", []):
            if l.get("to") in zones and l["to"] not in out:
                out[l["to"]] = out[at] + 1
                todo.append(l["to"])
    return out


def in_company(step: dict) -> bool:
    """Whether a step asks for a feat that takes a friend, or a certain class."""
    return step.get("act") == "feat" and step.get("what") not in ALONE


def open_to(qid: str, lvl: int, by_id: dict[str, dict], known: dict[tuple[str, int], bool]) -> bool:
    """Whether anybody of `lvl` can have done quest `qid`, alone, with all that comes before it. `known`: what was found so far."""
    if (qid, lvl) in known:
        return known[qid, lvl]
    known[qid, lvl] = False  # (one that comes back to itself can never be done)
    q = by_id.get(qid)
    if q is None or q.get("level", 1) > lvl or q.get("classes") or q.get("group", 1) > 1 or q.get("repeatable") or any(in_company(s) for s in q.get("steps", [])):
        return False
    known[qid, lvl] = all(open_to(p, lvl, by_id, known) for p in q.get("prereqs", []))
    return known[qid, lvl]


def ladder(city: dict, quests: list[dict], npcs: dict, mobs: dict, zones: dict) -> dict[int, list[dict]]:
    """The quests somebody from this city can do alone at each level to LADDER, their givers in it or one zone out."""
    off = steps_away(zones, city.get("zone"))
    out: dict[int, list[dict]] = {L: [] for L in range(1, LADDER + 1)}
    by_id, known = {q.get("id"): q for q in quests}, {}
    for q in quests:
        lvl = q.get("level", 1)
        giver = npcs.get(q.get("giver")) or {}
        reach = max([0] + [n for least, n in WIDER if lvl >= least])
        if lvl not in out or q.get("repeatable") or q.get("daily") or q.get("weekly") or q.get("classes") or q.get("group", 1) > 1 or off.get(giver.get("zone"), 99) > reach:
            continue
        good = all(open_to(p, lvl, by_id, known) for p in q.get("prereqs", []))
        for s in q.get("steps", []):
            if s.get("type") == "craft" or in_company(s):
                good = False
            prey = s.get("mobs") if s.get("type") == "kill" else s.get("drops_from")
            if prey:
                near = [m for m in prey if any(m == sp.get("mob") for z, n in off.items() if n <= max(FAR, reach) for sp in zones[z].get("spawns", []))]
                good = good and any(lvl - BELOW <= mobs.get(m, {}).get("level", 99) <= lvl + 1 for m in near)
        if good:
            out[lvl].append(q)
    return out


def check(c, cities: list[dict], quests: list[dict], npcs: dict, mobs: dict, items: dict, zones: dict, classes: list[dict], max_level: int, tips, abilities: dict) -> None:
    """`abilities`: every ability and spell by id, the spells with "is_spell"."""
    known = actions()
    by_id = {q.get("id"): q for q in quests}
    for q in quests:
        check_quest(c, q, npcs, items, zones, classes, max_level, known, abilities)
    for m in mobs.values():
        check_mob(c, m)
    for z in zones.values():
        for sp in z.get("spawns", []):
            yaw = sp.get("yaw", 0.0) if isinstance(sp, dict) else 0.0
            if isinstance(yaw, bool) or not isinstance(yaw, (int, float)) or not -7 <= yaw <= 7:
                c.err(f"zone '{z.get('id')}': spawn of '{sp.get('mob')}': yaw must be -7..7")
    for city in cities:
        w, first = f"city '{city.get('id')}'", city.get("first_quest", "")
        if first:
            q = by_id.get(first) if isinstance(first, str) else None
            if q is None or not q.get("first_steps") or q.get("min_level", max(1, q.get("level", 1) - 5)) > 1 or q.get("classes") or q.get("prereqs") or q.get("give"):
                c.err(f"{w}: first_quest '{first}' must be a quest of first steps that anybody can begin with nothing in hand")
            elif (npcs.get(q.get("giver")) or {}).get("zone") != city.get("zone"):
                c.err(f"{w}: first_quest '{first}' is given in another place")
        for lvl, some in ladder(city, quests, npcs, mobs, zones).items():
            if not some:
                c.err(f"{w}: nothing to do there at level {lvl} for one alone (a quest with quarry of about that level, near by)")
    # The tips.
    rows = tips.get("tips") if isinstance(tips, dict) else None
    if not isinstance(rows, list) or not rows or not all(isinstance(t, dict) for t in rows):
        c.err("tips.json: 'tips' must be an array of objects")
        return
    seen = set()
    for t in rows:
        w, when = f"tip '{t.get('when')}'", t.get("when")
        if when not in TIP_TIMES:
            c.err(f"{w}: 'when' must be one of {', '.join(TIP_TIMES)}")
        elif when in seen:
            c.err(f"{w}: there are two for one time")
        else:
            seen.add(when)
        if not t.get("title"):
            c.err(f"{w}: needs a title")
        check_words(c, f"{w}: title", t.get("title", ""), 40, set())
        if not t.get("text"):
            c.err(f"{w}: needs a text")
        check_words(c, f"{w}: text", t.get("text", ""), 320, known)
    for when in TIP_TIMES:
        if when not in seen:
            c.err(f"tips.json: nothing to say for '{when}'")


def main() -> int:
    content = ROOT / "content"

    def read(name: str, key: str) -> list[dict]:
        return json.loads((content / name).read_text(encoding="utf-8"))[key]
    from world_check import load_zones

    class Quiet:
        def err(self, _):
            pass
    zones = {z["id"]: z for z in load_zones(content, Quiet())}
    npcs = {n["id"]: n for n in read("npcs.json", "npcs")}
    mobs = {m["id"]: m for m in read("mobs.json", "mobs")}
    for city in read("cities.json", "cities"):
        print(f"\n{city['name']}")
        for lvl, some in ladder(city, read("quests.json", "quests"), npcs, mobs, zones).items():
            print(f"  {lvl:2}  {round(100 * sum((q.get('rewards') or {}).get('xp', 0) for q in some)):4}%  " + "; ".join(q["name"] for q in some))
    return 0


if __name__ == "__main__":
    sys.exit(main())
