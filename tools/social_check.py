"""Phase 7 content checks for content/social.json (mirrors server/src/game/content_social.cpp).

Used by tools/validate_content.py; kept separate so the main validator stays readable.
"""
from __future__ import annotations

import json
import math
import re
from pathlib import Path

CHANNELS = ("say", "shout", "ooc", "tell", "group", "guild", "emote", "raid")
PERMISSIONS = {"invite", "remove", "promote", "demote", "motd", "speak", "disband", "bank_deposit", "bank_withdraw", "hall"}
BARK_LISTS = ("day", "homeward", "night", "hail", "alarm", "warn", "errand", "hawk", "set_down", "stoke", "wake", "startle", "buy", "sell",
              "greet", "gossip", "answer", "part")  # Phase 37 (warn: 40; errand: 41; hawk: 46; set_down: 47; stoke: 50; buy, sell: 51; greet..part: 52; wake: 57)
PLACEHOLDERS = {"hail": "player", "warn": "player", "hawk": "ware", "buy": "ware", "sell": "ware"}  # the one placeholder a list's lines may hold (the rest: none)
BARK_ID = re.compile(r"[a-z0-9_]{1,32}")


def _num(c, d: dict, key: str, where: str) -> float:
    return c.number(d, key, where)


BOARD_ROLES = ("tank", "healer", "damage", "support")


def check_board(c, board, classes: set, heralds: list[str]) -> None:
    """Phase 64: the group board (mirrors content_social.cpp). `heralds`: the ids of the NPCs who cry its notices."""
    w = "social.board"
    board = c.obj(board, w)
    for key, lo, hi in (("notice_seconds", 60, 86400), ("ask_seconds", 10, 3600), ("tell_seconds", 0, 86400)):
        if not lo <= _num(c, board, key, w) <= hi:
            c.err(f"{w}.{key} must be {lo}..{hi}")
    if not 0 <= c.integer(board, "text_max", w) <= 160:
        c.err(f"{w}.text_max must be 0..160 (the wire carries 160)")
    cry = _span(c, board, "cry_seconds", w)
    if cry is not None and not 5 <= cry[0] <= cry[1] <= 3600:
        c.err(f"{w}.cry_seconds must be [min, max] with 5 <= min <= max <= 3600")
    cries = c.str_list(board, "cries", w)
    for line in cries:
        if why := bark_line_problem(line, "name|what"):
            c.err(f"{w}.cries: {line!a} {why}")
        elif len(line.encode("utf-8")) > 120 or line.count("{name}") != 1 or line.count("{what}") != 1:
            c.err(f"{w}.cries: '{line}' must name {{name}} and {{what}} once each, in at most 120 characters")
    roles = c.obj(board.get("roles"), f"{w}.roles")
    for role in BOARD_ROLES:
        for cid in c.str_list(roles, role, f"{w}.roles"):
            if cid not in classes:
                c.err(f"{w}.roles.{role}: unknown class '{cid}'")
    for role in roles:
        if role not in BOARD_ROLES and role != "_comment":
            c.err(f"{w}.roles: unknown role '{role}'")
    covered = {cid for role in BOARD_ROLES for cid in (roles.get(role) if isinstance(roles.get(role), list) else []) if isinstance(cid, str)}
    for cid in sorted(classes - covered):
        c.err(f"{w}.roles: class '{cid}' has no part to take")
    if not cries:
        for nid in heralds:
            c.err(f"npc '{nid}': a herald, and social.board has no cries")


def check_social(c, doc, rules: dict, classes: set = frozenset(), heralds: list[str] = ()) -> None:
    """Every section and field the server reads, with the same ranges."""
    if not isinstance(doc, dict):
        c.err("social.json: must be a JSON object")
        return
    group = c.obj(doc.get("group"), "social.group")
    if isinstance(group, dict):  # an empty section still reports its missing fields
        w = "social.group"
        gmax = c.integer(group, "max_members", w)
        if not 2 <= gmax <= 6:
            c.err("social.group.max_members must be 2..6 (the wire carries six)")
        econ = rules.get("economy") if isinstance(rules.get("economy"), dict) else {}
        lpm = econ.get("loot_party_max")
        if isinstance(lpm, int) and lpm < gmax:
            c.err("rules.economy.loot_party_max must be at least social.group.max_members")
        if not 5 <= _num(c, group, "invite_seconds", w) <= 600:
            c.err("social.group.invite_seconds must be 5..600")
        if not 0.05 <= _num(c, group, "status_seconds", w) <= 10:
            c.err("social.group.status_seconds must be 0.05..10")
        if not 10 <= _num(c, group, "xp_range", w) <= 1000:
            c.err("social.group.xp_range must be 10..1000")
        if not 0 <= c.integer(group, "level_window", w) <= 59:
            c.err("social.group.level_window must be 0..59")
        if not 0 <= _num(c, group, "level_fraction", w) <= 1:
            c.err("social.group.level_fraction must be 0..1")
    raid = c.obj(doc.get("raid"), "social.raid")
    if isinstance(raid, dict):  # Phase 14; an empty section still reports its missing fields
        if not 2 <= c.integer(raid, "max_groups", "social.raid") <= 12:
            c.err("social.raid.max_groups must be 2..12 (the wire carries twelve)")
        if not 5 <= _num(c, raid, "invite_seconds", "social.raid") <= 600:
            c.err("social.raid.invite_seconds must be 5..600")
        if not 0 <= _num(c, raid, "lockout_hours", "social.raid") <= 336:
            c.err("social.raid.lockout_hours must be 0..336 (two weeks)")
        if not 5 <= _num(c, raid, "evict_seconds", "social.raid") <= 600:
            c.err("social.raid.evict_seconds must be 5..600")
        for key, most in (("health_per_extra", 1), ("damage_per_extra", 0.1), ("damage_most", 2)):  # Phase 85
            if not 0 <= _num(c, raid, key, "social.raid") <= most:
                c.err(f"social.raid.{key} must be 0..{most}")
    chat = c.obj(doc.get("chat"), "social.chat")
    if isinstance(chat, dict):  # an empty section still reports its missing fields
        rates = c.obj(chat.get("channels"), "social.chat.channels")
        for name in CHANNELS:
            r = rates.get(name)
            if not isinstance(r, dict):
                c.err(f"social.chat.channels.{name}: missing (every channel players speak on needs a rate)")
                continue
            rate = _num(c, r, "rate", f"social.chat.channels.{name}")
            burst = _num(c, r, "burst", f"social.chat.channels.{name}")
            if not (0 < rate <= 100 and 1 <= burst <= 100):
                c.err(f"social.chat.channels.{name}: rate must be in (0, 100] and burst in [1, 100]")
        for k in rates:
            if k not in CHANNELS:
                c.err(f"social.chat.channels: unknown channel '{k}'")
        if not 0 <= _num(c, chat, "repeat_window_seconds", "social.chat") <= 3600:
            c.err("social.chat.repeat_window_seconds must be 0..3600")
        if not 1 <= c.integer(chat, "repeat_limit", "social.chat") <= 16:
            c.err("social.chat.repeat_limit must be 1..16")
        if not 1 <= _num(c, chat, "emote_radius", "social.chat") <= 500:
            c.err("social.chat.emote_radius must be 1..500")
    flt = c.obj(doc.get("filter"), "social.filter")
    if isinstance(flt, dict):  # an empty section still reports its missing fields
        mask = c.string(flt, "mask", "social.filter")
        if len(mask) != 1 or not 0x21 <= ord(mask) <= 0x7E:
            c.err("social.filter.mask must be one printable ASCII character")
        seen: set[str] = set()
        for wd in c.str_list(flt, "words", "social.filter"):
            low = wd.lower()
            if not (1 <= len(low) <= 32 and low.isascii() and low.isalpha()):
                c.err(f"social.filter.words: '{wd}' must be 1-32 ASCII letters")
            if low in seen:
                c.err(f"social.filter.words: '{low}' is listed twice")
            seen.add(low)
    guild = c.obj(doc.get("guild"), "social.guild")
    if isinstance(guild, dict):  # an empty section still reports its missing fields
        w = "social.guild"
        nmin = c.integer(guild, "name_min", w)
        nmax = c.integer(guild, "name_max", w)
        if not (3 <= nmin <= nmax <= 32):
            c.err("social.guild: name_min/name_max must satisfy 3 <= name_min <= name_max <= 32")
        if not 2 <= c.integer(guild, "max_members", w) <= 256:
            c.err("social.guild.max_members must be 2..256 (the roster carries 256)")
        if not 5 <= _num(c, guild, "invite_seconds", w) <= 600:
            c.err("social.guild.invite_seconds must be 5..600")
        if not 1 <= c.integer(guild, "motd_max", w) <= 256:
            c.err("social.guild.motd_max must be 1..256")
        if not 1 <= c.integer(guild, "bank_slots", w) <= 64:
            c.err("social.guild.bank_slots must be 1..64 (the window carries 64)")
        if not 1 <= c.integer(guild, "bank_log", w) <= 100:
            c.err("social.guild.bank_log must be 1..100")
        places = guild.get("bank_slots") if isinstance(guild.get("bank_slots"), int) else 0
        more = guild.get("bank_more", [])
        if not isinstance(more, list):
            c.err("social.guild: 'bank_more' must be an array")
            more = []
        for i, m in enumerate(more):  # Phase 71: more room, bought in turn
            wm = f"social.guild.bank_more[{i}]"
            m = c.obj(m, wm)
            slots = c.integer(m, "slots", wm)
            if not places < slots <= 128:
                c.err("social.guild.bank_more: each must have more slots than the one before it, 128 at most")
            if not 1 <= c.integer(m, "cost", wm) <= 1_000_000_000:
                c.err("social.guild.bank_more: each must cost something, 1000000000 copper at most")
            places = slots
        ranks = guild.get("ranks")
        if not isinstance(ranks, list):
            c.err("social.guild: 'ranks' must be an array")
            ranks = []
        if not 2 <= len(ranks) <= 8:
            c.err("social.guild.ranks must list 2..8 ranks (leader first)")
        ids: set[str] = set()
        for i, r in enumerate(ranks):
            wr = f"social.guild.ranks[{i}]"
            r = c.obj(r, wr)
            rid = c.string(r, "id", wr)
            name = c.string(r, "name", wr)
            perms = c.str_list(r, "permissions", wr)
            if not rid or not name or len(name) > 24:
                c.err(f"social.guild.ranks: rank '{rid}' needs an id and a name of 1-24 characters")
            if rid in ids:
                c.err(f"social.guild.ranks: '{rid}' is listed twice")
            ids.add(rid)
            for p in perms:
                if p not in PERMISSIONS:
                    c.err(f"{wr}: unknown permission '{p}'")
            if i == 0 and set(perms) != PERMISSIONS:
                c.err("social.guild.ranks[0] (the leader) must hold every permission")
            if i > 0 and "disband" in perms:
                c.err(f"social.guild.ranks: only the leader may disband ('{rid}')")
    friends = c.obj(doc.get("friends"), "social.friends")
    if isinstance(friends, dict):  # an empty section still reports its missing fields
        mf = c.integer(friends, "max_friends", "social.friends")
        mi = c.integer(friends, "max_ignored", "social.friends")
        if not (0 <= mf <= 64 and 0 <= mi <= 64):
            c.err("social.friends: max_friends and max_ignored must be 0..64 (the list carries 64)")
    who = c.obj(doc.get("who"), "social.who")
    if isinstance(who, dict) and not 1 <= c.integer(who, "max_results", "social.who") <= 64:
        c.err("social.who.max_results must be 1..64")
    check_board(c, doc.get("board"), classes, heralds)
    check_town(c, doc.get("town"))
    check_camp(c, doc.get("camp"))


NEWS_KINDS = ("fight", "warned", "sold_out")  # Phase 53: what townsfolk saw happen, and pass on (each: saw and heard lines)
NEWS_PLACEHOLDERS = {"fight": "name", "warned": "name", "sold_out": "name|ware"}


def bark_line_problem(line: str, names: str) -> str:
    """A bark goes out as one say line: printable, 1-200 characters (UTF-8 bytes, as the server counts), and
    holding no placeholder but its list's own (PLACEHOLDERS, NEWS_PLACEHOLDERS; `names` is those words, '|' between,
    "" = none)."""
    holes = ["{" + n + "}" for n in names.split("|")] if names else []
    shown = " or ".join(holes)
    try:
        size = len(line.encode("utf-8"))
    except UnicodeEncodeError:  # a lone surrogate ("\ud800"): not text the server can load
        return "must be valid text"
    if not 1 <= size <= 200:
        return "must be 1-200 characters"
    if any(ord(ch) < 0x20 or ord(ch) == 0x7F for ch in line):
        return "must not hold control characters"
    i = 0
    while i < len(line):  # every brace belongs to a "{player}" as written ("{pla{player}yer}" is refused)
        if line[i] in "{}":
            hole = next((h for h in holes if line.startswith(h, i)), "")
            if hole:
                i += len(hole)
                continue
            return f"may hold no placeholder but {shown}" if holes else "may hold no placeholder (only hail and warn lines name the player, hawk, buy and sell lines a ware, and news lines who it was about)"
        i += 1
    return ""


def _sane(v) -> bool:
    """A number the server's parser takes: not a bool, finite, at most 1e9 in size (10**400 overflows a float)."""
    try:
        return isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v) and abs(v) <= 1e9
    except OverflowError:
        return False


def _span(c, d: dict, key: str, where: str, unit: str = "seconds") -> tuple[float, float] | None:
    v = d.get(key)
    if not (isinstance(v, list) and len(v) == 2 and all(_sane(x) for x in v)):
        c.err(f"{where}: '{key}' must be [min, max] {unit}")
        return None
    return float(v[0]), float(v[1])


def check_town(c, town) -> None:
    """Phase 37: the towns' barks and alarms (mirrors content_social.cpp)."""
    if not isinstance(town, dict):
        c.err("social.town: must be an object")
        return
    w = "social.town"
    for key, lo, hi in (("bark_radius", 5, 100), ("bark_gap_seconds", 0, 600), ("alarm_gap_seconds", 0, 600), ("fear_radius", 1, 100),
                        ("call_radius", 1, 200), ("hail_seconds", 0.5, 60), ("deal_seconds", 1, 300), ("warn_seconds", 2, 60), ("warn_forget_seconds", 0, 3600),
                        ("news_seconds", 60, 86400)):
        if not _sane(town.get(key)):
            c.err(f"{w}: '{key}' must be a finite number")
        elif not lo <= float(town[key]) <= hi:
            c.err(f"{w}.{key} must be {lo}..{hi}")
    load = _span(c, town, "load_seconds", w)  # Phase 48
    if load and not 10 <= load[0] <= load[1] <= 86400:
        c.err(f"{w}.load_seconds must be [min, max] with 10 <= min <= max <= 86400")
    hide = _span(c, town, "hide_seconds", w)
    if hide and not 1 <= hide[0] <= hide[1] <= 3600:
        c.err(f"{w}.hide_seconds must be [min, max] with 1 <= min <= max <= 3600")
    barks = town.get("barks")
    if not isinstance(barks, list):
        c.err(f"{w}: 'barks' must be an array")
        return
    if len(barks) > 64:
        c.err(f"{w}.barks: at most 64 sets")
    seen: set[str] = set()
    for i, b in enumerate(barks):
        if not isinstance(b, dict):
            c.err(f"{w}.barks[{i}]: must be an object")
            continue
        bid = c.string(b, "id", f"{w}.barks[{i}]")
        wb = f"{w}.barks '{bid}': "
        if not BARK_ID.fullmatch(bid):
            c.err(wb + "id must be 1-32 chars of [a-z0-9_]")
        if bid in seen:
            c.err(wb + "is listed twice")
        seen.add(bid)
        every = _span(c, b, "every", f"{w}.barks[{i}]")
        if every and not 10 <= every[0] <= every[1] <= 3600:
            c.err(wb + "every must be [min, max] seconds with 10 <= min <= max <= 3600")
        for k in b:
            if k not in ("id", "every", "finds", "news", "chores", "_comment") + BARK_LISTS:
                c.err(f"{w}.barks[{i}]: unknown key '{k}'")
        _check_finds(c, b, wb, f"{w}.barks[{i}]")
        total = _check_news(c, b, wb, f"{w}.barks[{i}]") + _check_chores(c, b, wb, f"{w}.barks[{i}]")
        for name in BARK_LISTS:
            if name not in b:
                continue
            lines = c.str_list(b, name, f"{w}.barks[{i}]")
            total += len(lines)
            if len(lines) > 32:
                c.err(wb + f"{name} holds at most 32 lines")
            for line in lines:
                why = bark_line_problem(line, PLACEHOLDERS.get(name, ""))
                if why:
                    c.err(wb + f"{name} line '{line[:40]}' {why}")
        if total == 0:
            c.err(wb + "has no lines")
        if b.get("errand") and not b.get("stoke"):  # Phase 50: its watch says one as it builds the fire up at dusk
            c.err(wb + "a camp's set (one with errand lines) needs stoke lines")
        if b.get("errand") and not b.get("wake"):  # Phase 57: and calls the others up at dawn
            c.err(wb + "a camp's set (one with errand lines) needs wake lines")
        if b.get("errand") and not b.get("startle"):  # Phase 58: and wakes with a start from nodding off
            c.err(wb + "a camp's set (one with errand lines) needs startle lines")


def _check_finds(c, b: dict, wb: str, where: str) -> None:
    """Phase 43: what a camp's errand-goer may bring home (mirrors content_social.cpp; visual_checks checks the ids)."""
    if "finds" not in b:
        return
    finds = b["finds"]
    if not isinstance(finds, list):
        c.err(f"{where}.finds: must be an array")
        return
    if len(finds) > 16:
        c.err(wb + "finds holds at most 16")
    if finds and not b.get("errand"):
        c.err(wb + "has finds but no errand lines (only an errand brings one home)")
    carried: set[str] = set()
    for j, f in enumerate(finds):
        wf = f"{where}.finds[{j}]"
        if not isinstance(f, dict):
            c.err(f"{wf}: must be an object")
            continue
        for k in f:
            if k not in ("carry", "home", "left", "use", "say", "meal", "_comment"):
                c.err(f"{wf}: unknown key '{k}'")
        carry = c.string(f, "carry", wf)
        wc = wb + f"find '{carry}': "
        if not 1 <= len(carry) <= 32:
            c.err(wc + "carry must be an item visual id of 1-32 characters")
        if carry in carried:
            c.err(wc + "is listed twice")
        carried.add(carry)
        home = c.str_list(f, "home", wf)
        if not home:
            c.err(wc + "needs at least one home line")
        if len(home) > 32:
            c.err(wc + "home holds at most 32 lines")
        for line in home:
            why = bark_line_problem(line, "")
            if why:
                c.err(wc + f"home line '{line[:40]}' {why}")
        if "left" in f:  # Phase 44: what it leaves by the fire (optional)
            left = c.string(f, "left", wf)
            if len(left) > 32:
                c.err(wc + "left must be an item visual id of at most 32 characters")
        # Phase 48: what the camp does with it there, and the lines said then (both optional).
        if "use" in f:
            if f["use"] not in ("feed", "work", "sit"):
                c.err(f"{wf}: use must be feed, work or sit")
            elif not f.get("left"):
                c.err(wc + "use needs a left visual (only what lies by the fire is used)")
        if "say" in f:
            say = c.str_list(f, "say", wf)
            if say and "use" not in f:
                c.err(wc + "say needs a use")
            if len(say) > 32:
                c.err(wc + "say holds at most 32 lines")
            for line in say:
                why = bark_line_problem(line, "")
                if why:
                    c.err(wc + f"say line '{line[:40]}' {why}")
        if "meal" in f:  # Phase 55: what it makes for supper (visual_checks checks the ids)
            _check_meal(c, f, wc, wf)


def _check_meal(c, f: dict, wc: str, wf: str) -> None:
    meal = f["meal"]
    wm = wf + ".meal"
    if not isinstance(meal, dict):
        c.err(f"{wm}: must be an object")
        return
    for k in meal:
        if k not in ("cook", "portion", "serve", "say", "breakfast", "_comment"):
            c.err(f"{wm}: unknown key '{k}'")
    cook = c.string(meal, "cook", wm)
    portion = c.string(meal, "portion", wm)
    serve = c.str_list(meal, "serve", wm)
    say = c.str_list(meal, "say", wm)
    if not cook:
        c.err(f"{wm}: cook must not be empty")
    if not f.get("left"):
        c.err(wc + "meal needs a left visual (only what lies by the fire is cooked)")
    if f.get("use") == "sit":
        c.err(wc + "a find one sits on is no meal")
    if len(cook) > 32:
        c.err(wc + "meal cook must be an item visual id of 1-32 characters")
    if not 1 <= len(portion) <= 32:
        c.err(wc + "meal portion must be an item visual id of 1-32 characters")
    spoken = [("serve", serve), ("say", say)]
    if "breakfast" in meal:  # Phase 57: what it leaves for the morning
        morning = meal["breakfast"]
        wk = wm + ".breakfast"
        if not isinstance(morning, dict):
            c.err(f"{wk}: must be an object")
        else:
            for k in morning:
                if k not in ("kept", "serve", "say", "_comment"):
                    c.err(f"{wk}: unknown key '{k}'")
            kept = c.string(morning, "kept", wk)
            if not kept:
                c.err(f"{wk}: kept must not be empty")
            if len(kept) > 32:
                c.err(wc + "meal breakfast kept must be an item visual id of 1-32 characters")
            spoken += [("breakfast " + k, c.str_list(morning, k, wk)) for k in ("serve", "say")]
    for what, lines in spoken:
        if not lines:
            c.err(wc + f"meal {what} needs at least one line")
        if len(lines) > 32:
            c.err(wc + f"meal {what} holds at most 32 lines")
        for line in lines:
            why = bark_line_problem(line, "")
            if why:
                c.err(wc + f"meal {what} line '{line[:40]}' {why}")


def check_camp(c, camp) -> None:
    """Phase 39: wild camps (mirrors content_social.cpp)."""
    if not isinstance(camp, dict):
        c.err("social.camp: must be an object")
        return
    w = "social.camp"
    for key, lo, hi in (("seat_radius", 1.5, 8), ("doze_aggro_mult", 0, 1), ("rouse_seconds", 0, 600)):
        if not _sane(camp.get(key)):
            c.err(f"{w}: '{key}' must be a finite number")
        elif not lo <= float(camp[key]) <= hi:
            c.err(f"{w}.{key} must be {lo}..{hi}")
    # Phase 41: day errands.
    gap = _span(c, camp, "errand_gap_seconds", w)
    if gap and not 10 <= gap[0] <= gap[1] <= 3600:
        c.err(f"{w}.errand_gap_seconds must be [min, max] with 10 <= min <= max <= 3600")
    dist = _span(c, camp, "errand_distance", w, "metres")
    if dist and not 8 <= dist[0] <= dist[1] <= 60:
        c.err(f"{w}.errand_distance must be [min, max] with 8 <= min <= max <= 60")
    linger = _span(c, camp, "errand_linger_seconds", w)
    if linger and not 0 <= linger[0] <= linger[1] <= 300:
        c.err(f"{w}.errand_linger_seconds must be [min, max] with 0 <= min <= max <= 300")
    # Phase 44: the piles by the fire. Their ring is past the bedrolls (a metre past the seats); tools/gen_world.py
    # stands the tents far enough out past it.
    stock = _span(c, camp, "stock_seconds", w)
    if stock and not 10 <= stock[0] <= stock[1] <= 86400:
        c.err(f"{w}.stock_seconds must be [min, max] with 10 <= min <= max <= 86400")
    for key, lo, hi in (("stock_piles", 0, 7), ("stock_pile_max", 1, 5)):  # (Phase 55: a place more for what cooks)
        v = camp.get(key)
        if not isinstance(v, int) or isinstance(v, bool):
            c.err(f"{w}: '{key}' must be an integer")
        elif not lo <= v <= hi:
            c.err(f"{w}.{key} must be {lo}..{hi}")
    seat = camp.get("seat_radius")
    radius = camp.get("stock_radius")
    if not _sane(radius):
        c.err(f"{w}: 'stock_radius' must be a finite number")
    elif _sane(seat):
        r, s = float(radius), float(seat)
        if r < s + 1.5 or r > 20:
            c.err(f"{w}.stock_radius must be at least seat_radius + 1.5 (past the bedrolls) and at most 20")
    # Phase 48: the piles put to use.
    gap = _span(c, camp, "use_gap_seconds", w)
    if gap and not 5 <= gap[0] <= gap[1] <= 3600:
        c.err(f"{w}.use_gap_seconds must be [min, max] with 5 <= min <= max <= 3600")
    busy = _span(c, camp, "use_seconds", w)
    if busy and not 1 <= busy[0] <= busy[1] <= 600:
        c.err(f"{w}.use_seconds must be [min, max] with 1 <= min <= max <= 600")
    if not _sane(camp.get("fire_high_seconds")):
        c.err(f"{w}: 'fire_high_seconds' must be a finite number")
    elif not 1 <= float(camp["fire_high_seconds"]) <= 3600:
        c.err(f"{w}.fire_high_seconds must be 1..3600")
    # Phase 55: supper (required in the shipped file; the server keeps defaults for partial test content).
    cook = _span(c, camp, "cook_seconds", w)
    if cook and not 1 <= cook[0] <= cook[1] <= 300:
        c.err(f"{w}.cook_seconds must be [min, max] with 1 <= min <= max <= 300")
    supper = _span(c, camp, "supper_seconds", w)
    if supper and not 1 <= supper[0] <= supper[1] <= 600:
        c.err(f"{w}.supper_seconds must be [min, max] with 1 <= min <= max <= 600")
    breakfast = _span(c, camp, "breakfast_seconds", w)  # Phase 57
    if breakfast and not 1 <= breakfast[0] <= breakfast[1] <= 600:
        c.err(f"{w}.breakfast_seconds must be [min, max] with 1 <= min <= max <= 600")
    nod_from = camp.get("nod_from")  # Phase 58: the watch nodding off
    if nod_from is None or isinstance(nod_from, bool) or not isinstance(nod_from, (int, float)) or not 0 <= nod_from <= 1:
        c.err(f"{w}.nod_from must be a number 0..1")
    nod = _span(c, camp, "nod_seconds", w)
    if nod and not 1 <= nod[0] <= nod[1] <= 120:
        c.err(f"{w}.nod_seconds must be [min, max] with 1 <= min <= max <= 120")
    nod_gap = _span(c, camp, "nod_gap_seconds", w)
    if nod_gap and not 5 <= nod_gap[0] <= nod_gap[1] <= 3600:
        c.err(f"{w}.nod_gap_seconds must be [min, max] with 5 <= min <= max <= 3600")
    for k in camp:
        if k not in ("use_gap_seconds", "use_seconds", "fire_high_seconds", "seat_radius", "doze_aggro_mult", "rouse_seconds", "errand_gap_seconds", "errand_distance", "errand_linger_seconds",
                     "stock_seconds", "stock_piles", "stock_pile_max", "stock_radius", "cook_seconds", "supper_seconds", "breakfast_seconds",
                     "nod_from", "nod_seconds", "nod_gap_seconds", "_comment"):
            c.err(f"{w}: unknown key '{k}'")


def camp_seat_radius(content_dir: Path) -> float:
    """social.camp.seat_radius, for the zones' camp seats (a malformed file is reported by check_social)."""
    try:
        doc = json.loads((content_dir / "social.json").read_text(encoding="utf-8"))
        r = doc["camp"]["seat_radius"]
        return float(r) if _sane(r) else 2.8
    except (OSError, ValueError, KeyError, TypeError):
        return 2.8


def bark_ids(content_dir: Path) -> set[str]:
    """The bark set ids in social.json, for the mobs' references (a malformed file is reported by check_social)."""
    try:
        doc = json.loads((content_dir / "social.json").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return set()
    barks = doc.get("town", {}).get("barks") if isinstance(doc, dict) and isinstance(doc.get("town"), dict) else None
    return {b["id"] for b in barks if isinstance(b, dict) and isinstance(b.get("id"), str)} if isinstance(barks, list) else set()


def _check_news(c, b: dict, wb: str, where: str) -> int:
    """Phase 53: {"fight": {"saw": [...], "heard": [...]}, "warned": ..., "sold_out": ...}; how many lines it holds."""
    if "news" not in b:
        return 0
    news = b["news"]
    if not isinstance(news, dict):
        c.err(f"{where}.news: must be an object")
        return 0
    total = 0
    for kind, v in news.items():
        if kind == "_comment":
            continue
        if kind not in NEWS_KINDS:
            c.err(f"{where}.news: unknown kind '{kind}' (fight, warned or sold_out)")
            continue
        if not isinstance(v, dict):
            c.err(f"{where}.news.{kind}: must be an object")
            continue
        for k in v:
            if k not in ("saw", "heard", "_comment"):
                c.err(f"{where}.news.{kind}: unknown key '{k}'")
        for part in ("saw", "heard"):
            if part not in v:
                continue
            lines = c.str_list(v, part, f"{where}.news.{kind}")
            total += len(lines)
            if len(lines) > 32:
                c.err(wb + f"news.{kind}.{part} holds at most 32 lines")
            for line in lines:
                why = bark_line_problem(line, NEWS_PLACEHOLDERS[kind])
                if why:
                    c.err(wb + f"news.{kind}.{part} line '{line[:40]}' {why}")
                elif "{name}" not in line:
                    c.err(wb + f"news.{kind}.{part} line '{line[:40]}' must say who it was about ({{name}})")
    return total


def _check_chores(c, b: dict, wb: str, where: str) -> int:
    """Phase 54: {"fill": [...], ...}: what one at a task of its round says, by the task's `say` (mirrors
    content_social.cpp); how many lines it holds."""
    if "chores" not in b:
        return 0
    chores = b["chores"]
    if not isinstance(chores, dict):
        c.err(f"{where}.chores: must be an object")
        return 0
    total = 0
    keys = [k for k in chores if k != "_comment"]
    if len(keys) > 16:
        c.err(wb + "chores holds at most 16 lists")
    for key in keys:
        if not BARK_ID.fullmatch(key):
            c.err(wb + f"chores key '{key[:40]}' must be 1-32 chars of [a-z0-9_]")
        lines = c.str_list(chores, key, f"{where}.chores")
        total += len(lines)
        if not 1 <= len(lines) <= 32:
            c.err(wb + f"chores.{key} must hold 1..32 lines")
        for line in lines:
            why = bark_line_problem(line, "")
            if why:
                c.err(wb + f"chores.{key} line '{line[:40]}' {why}")
    return total


def bark_lists(content_dir: Path) -> dict[str, set[str]]:
    """Phase 51: each bark set's id, and which of its lists hold lines (a malformed file is reported by check_social).
    Phase 53: news lists as "news.<kind>.<saw|heard>". Phase 54: chores as "chores.<key>"."""
    try:
        doc = json.loads((content_dir / "social.json").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}
    barks = doc.get("town", {}).get("barks") if isinstance(doc, dict) and isinstance(doc.get("town"), dict) else None
    if not isinstance(barks, list):
        return {}
    def lists(b: dict) -> set[str]:
        has = {k for k in BARK_LISTS if isinstance(b.get(k), list) and b[k]}
        news = b.get("news") if isinstance(b.get("news"), dict) else {}
        for kind, v in news.items():
            if kind in NEWS_KINDS and isinstance(v, dict):
                has |= {f"news.{kind}.{part}" for part in ("saw", "heard") if isinstance(v.get(part), list) and v[part]}
        chores = b.get("chores") if isinstance(b.get("chores"), dict) else {}
        has |= {f"chores.{k}" for k, v in chores.items() if k != "_comment" and isinstance(v, list) and v}
        return has
    return {b["id"]: lists(b) for b in barks if isinstance(b, dict) and isinstance(b.get("id"), str)}


def _rows(content_dir: Path, name: str) -> list[dict]:
    try:
        doc = json.loads((content_dir / f"{name}.json").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return []
    rows = doc.get(name) if isinstance(doc, dict) else None
    return [r for r in rows if isinstance(r, dict)] if isinstance(rows, list) else []


def validate_social(c, content_dir: Path, rules: dict, load) -> None:
    # (malformed classes.json and npcs.json are reported by the main validator)
    classes = {cl.get("id") for cl in _rows(content_dir, "classes") if isinstance(cl.get("id"), str)}
    heralds = [str(n.get("id")) for n in _rows(content_dir, "npcs") if n.get("role") == "herald"]
    check_social(c, load(content_dir / "social.json", c), rules, classes, heralds)
