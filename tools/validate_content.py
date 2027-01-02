#!/usr/bin/env python3
"""Validate /content JSON: structure, id format, uniqueness, and cross-references.

Mirrors the server's startup validation (server/src/game/content.cpp) so content errors are
caught in CI before a server ever boots. Exit code 0 = valid.

Usage: python tools/validate_content.py [content_dir]
"""
from __future__ import annotations

import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parent))
import world_check  # noqa: E402
import progression_check  # noqa: E402
from progression_check import utf8_len  # noqa: E402
import social_check  # noqa: E402
import craft_check  # noqa: E402
import companion_check  # noqa: E402
import look_check  # noqa: E402
import delve_check  # noqa: E402
import hall_check  # noqa: E402
import home_check  # noqa: E402
import event_check  # noqa: E402
import first_hour_check  # noqa: E402
import route_check  # noqa: E402
from world_routes import line_distance  # noqa: E402
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
from visual_checks import validate_assets_listed, validate_audio, validate_effects, validate_environments, validate_sky, validate_visuals  # noqa: E402  (models.json / appearance.json / environments.json)
ID_RE = re.compile(r"^[a-z0-9_]{1,32}$")


class Checker:
    def __init__(self) -> None:
        self.errors: list[str] = []

    def err(self, msg: str) -> None:
        self.errors.append(msg)

    def obj(self, v, where: str) -> dict:
        if not isinstance(v, dict):
            self.err(f"{where}: must be an object")
            return {}
        return v

    def string(self, d: dict, key: str, where: str, required: bool = True) -> str:
        if key not in d:
            if required:
                self.err(f"{where}: missing '{key}'")
            return ""
        if not isinstance(d[key], str):
            self.err(f"{where}: '{key}' must be a string")
            return ""
        return d[key]

    def number(self, d: dict, key: str, where: str) -> float:
        v = d.get(key)
        # (A bound instead of math.isfinite, which overflows on a huge int; NaN and infinities fail it too.)
        if isinstance(v, bool) or not isinstance(v, (int, float)) or not abs(v) <= 1e300:
            self.err(f"{where}: '{key}' must be a finite number")
            return 0.0
        return float(v)

    def integer(self, d: dict, key: str, where: str) -> int:
        v = d.get(key)
        if isinstance(v, bool) or not isinstance(v, int):
            self.err(f"{where}: '{key}' must be an integer")
            return 0
        return v

    def str_list(self, d: dict, key: str, where: str) -> list[str]:
        v = d.get(key)
        if not isinstance(v, list) or not all(isinstance(x, str) for x in v):
            self.err(f"{where}: '{key}' must be an array of strings")
            return []
        return v

    def spawn(self, d: dict, key: str, where: str) -> tuple[float, float]:
        s = self.obj(d.get(key), f"{where}.{key}")
        at: dict[str, float] = {}
        for k in ("x", "y", "z", "yaw"):
            at[k] = self.number(s, k, f"{where}.{key}")
        return at["x"], at["z"]

    def list_of(self, doc, key: str, file: str) -> list[dict]:
        if not isinstance(doc, dict) or not isinstance(doc.get(key), list):
            self.err(f"{file}: top-level '{key}' array is required")
            return []
        return [self.obj(e, f"{key}[{i}]") for i, e in enumerate(doc[key])]

    def ids(self, items: list[dict], kind: str) -> set[str]:
        seen: set[str] = set()
        for i, it in enumerate(items):
            iid = self.string(it, "id", f"{kind}[{i}]")
            name = self.string(it, "name", f"{kind}[{i}]")
            if (iid or it.get("id") == "") and not ID_RE.match(iid):
                self.err(f"{kind} id '{iid}' must be 1-32 chars of [a-z0-9_]")
            if iid in seen:
                self.err(f"duplicate {kind} id '{iid}'")
            if not 1 <= utf8_len(name) <= 48:  # (bytes, as the server counts)
                self.err(f"{kind} '{iid}': name must be 1-48 bytes (UTF-8)")
            seen.add(iid)
        return seen


def load(path: Path, c: Checker):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        c.err(f"missing file {path}")
    except json.JSONDecodeError as e:
        c.err(f"{path}: invalid JSON: {e}")
    return {}


def validate(content_dir: Path) -> list[str]:
    c = Checker()
    rules = c.obj(load(content_dir / "rules.json", c), "rules")
    races = c.list_of(load(content_dir / "races.json", c), "races", "races.json")
    classes = c.list_of(load(content_dir / "classes.json", c), "classes", "classes.json")
    cities = c.list_of(load(content_dir / "cities.json", c), "cities", "cities.json")
    zones = world_check.load_zones(content_dir, c)

    if rules:
        if not 1 <= c.integer(rules, "max_level", "rules") <= 255:
            c.err("rules.max_level must be 1..255")
        if not 1 <= c.integer(rules, "max_characters_per_account", "rules") <= 16:
            c.err("rules.max_characters_per_account must be 1..16")
        mv = c.obj(rules.get("movement"), "rules.movement")
        if mv:
            if not 0 < c.number(mv, "run_speed", "rules.movement") <= 50:
                c.err("rules.movement.run_speed must be in (0, 50]")
            c.integer(mv, "input_budget_max", "rules.movement")
            if c.number(mv, "desync_tolerance", "rules.movement") <= 0:
                c.err("rules.movement.desync_tolerance must be > 0")
            if c.number(mv, "teleport_tolerance", "rules.movement") < 1:
                c.err("rules.movement.teleport_tolerance must be >= 1")
            if "road_speed_pct" in mv and not 0 <= c.number(mv, "road_speed_pct", "rules.movement") <= 100:  # Phase 33
                c.err("rules.movement.road_speed_pct must be 0..100")

    class_ids = c.ids(classes, "class")
    city_ids = c.ids(cities, "city")
    zone_ids = c.ids(zones, "zone")
    c.ids(races, "race")
    for k in ("races", "classes", "cities", "zones"):
        if not locals()[k]:
            c.err(f"at least one entry in {k} is required")

    for z in classes:
        c.string(z, "archetype", f"class '{z.get('id')}'")

    zone_bounds: dict[str, tuple[float, float, float, float]] = {}
    for z in zones:
        zid = z.get("id", "?")
        b = c.obj(z.get("bounds"), f"zone '{zid}'.bounds")
        mnx, mnz, mxx, mxz = (c.number(b, k, f"zone '{zid}'.bounds") for k in ("min_x", "min_z", "max_x", "max_z"))
        if not (mnx < mxx and mnz < mxz):
            c.err(f"zone '{zid}': bounds min must be < max")
        zone_bounds[zid] = (mnx, mnz, mxx, mxz)
        c.number(z, "ground_y", f"zone '{zid}'")
        if not 10 <= c.number(z, "interest_radius", f"zone '{zid}'") <= 500:
            c.err(f"zone '{zid}': interest_radius must be 10..500")
        if c.number(z, "say_radius", f"zone '{zid}'") <= 0:
            c.err(f"zone '{zid}': say_radius must be > 0")
        if not (isinstance(z.get("safe_spawn"), dict) and z["safe_spawn"].get("_dungeon")):
            sx, sz = c.spawn(z, "safe_spawn", f"zone '{zid}'")
            if not (mnx <= sx <= mxx and mnz <= sz <= mxz):
                c.err(f"zone '{zid}': safe_spawn is outside bounds")

    for city in cities:
        cid = city.get("id", "?")
        zid = c.string(city, "zone", f"city '{cid}'")
        sx, sz = c.spawn(city, "spawn", f"city '{cid}'")
        if zid not in zone_ids:
            c.err(f"city '{cid}': unknown zone '{zid}'")
        elif zid in zone_bounds:
            mnx, mnz, mxx, mxz = zone_bounds[zid]
            if not (mnx <= sx <= mxx and mnz <= sz <= mxz):
                c.err(f"city '{cid}': spawn is outside zone bounds")

    for r in races:
        rid = r.get("id", "?")
        allowed = c.str_list(r, "allowed_classes", f"race '{rid}'")
        rc = c.str_list(r, "cities", f"race '{rid}'")
        if not allowed:
            c.err(f"race '{rid}': allowed_classes must not be empty")
        if not rc:
            c.err(f"race '{rid}': cities must not be empty")
        if len(allowed) > 32 or len(rc) > 8:
            c.err(f"race '{rid}': too many classes (max 32) or cities (max 8)")
        for cl in allowed:
            if cl not in class_ids:
                c.err(f"race '{rid}': unknown class '{cl}'")
        for ci in rc:
            if ci not in city_ids:
                c.err(f"race '{rid}': unknown city '{ci}'")
    validate_combat(c, content_dir, rules, races, classes, zones)
    validate_world(c, rules, zones)
    validate_visuals(c, content_dir, races, classes)
    validate_environments(c, content_dir, zones)
    validate_audio(c, content_dir, zones)
    validate_sky(c, content_dir, rules)
    if content_dir.resolve() == (ROOT / "content").resolve():
        validate_assets_listed(c)
    validate_effects(c, content_dir, c.list_of(load(content_dir / "spells.json", c), "spells", "spells.json"),
                     c.list_of(load(content_dir / "abilities.json", c), "abilities", "abilities.json"))
    npcs = c.list_of(load(content_dir / "npcs.json", c), "npcs", "npcs.json")
    travel = c.list_of(load(content_dir / "travel.json", c), "points", "travel.json")
    ml = rules.get("max_level") if rules else None
    max_level = ml if isinstance(ml, int) and not isinstance(ml, bool) and 1 <= ml <= 255 else 60
    world_check.validate_world(c, zones, cities, npcs, travel, max_level)
    check_walkers(c, npcs, c.list_of(load(content_dir / "mobs.json", c), "mobs", "mobs.json"), zones)  # Phase 46
    # Phase 25: roads, rivers, bridges and gateways.
    route_check.validate_routes(c, zones, npcs, travel, cities)
    # Phase 6g: bands and the 1-60 path, factions and mob specials, quests.
    mobs = {m.get("id"): m for m in c.list_of(load(content_dir / "mobs.json", c), "mobs", "mobs.json")}
    items = {i.get("id"): i for i in c.list_of(load(content_dir / "items.json", c), "items", "items.json")}
    factions = c.list_of(load(content_dir / "factions.json", c), "factions", "factions.json")
    mob_spells = c.list_of(load(content_dir / "mob_spells.json", c), "spells", "mob_spells.json")
    quests = c.list_of(load(content_dir / "quests.json", c), "quests", "quests.json")
    progression_check.check_bands(c, zones, mobs, max_level)
    check_arrivals(c, travel, zones, mobs, camp_errand_reach(load(content_dir / "social.json", c)))
    movement = rules.get("movement") if isinstance(rules, dict) else None
    run_speed = movement.get("run_speed") if isinstance(movement, dict) else None
    if isinstance(run_speed, bool) or not isinstance(run_speed, (int, float)) or not 0 < run_speed <= 50:
        run_speed = 7.0  # reported above
    progression_check.check_mobs(c, mobs, mob_spells, factions, {r.get("id") for r in races},
                                 float(run_speed))
    spawned = {mid for z in zones for sp in z.get("spawns", []) for mid in (sp.get("mob"), sp.get("rare")) if mid}
    crafts_doc = load(content_dir / "crafts.json", c)
    raw_recipes = crafts_doc.get("recipes") if isinstance(crafts_doc, dict) else None
    # Only well-formed ids here: craft_check.validate_crafts reports the malformed entries.
    recipe_ids = {r["id"] for r in raw_recipes if isinstance(r, dict) and isinstance(r.get("id"), str)} if isinstance(raw_recipes, list) else set()
    social_doc = load(content_dir / "social.json", c)
    social_group = social_doc.get("group") if isinstance(social_doc, dict) else None
    group_max = social_group.get("max_members") if isinstance(social_group, dict) else None
    if isinstance(group_max, bool) or not isinstance(group_max, int) or not 2 <= group_max <= 6:
        group_max = 6  # reported by social_check
    events_doc = load(content_dir / "events.json", c)
    delves_doc = load(content_dir / "delves.json", c)
    progression_check.check_quests(c, quests, {n.get("id"): n for n in npcs}, mobs, items, {f.get("id") for f in factions},
                                   {cl.get("id") for cl in classes}, max_level, spawned, recipe_ids, group_max, event_check.token_items(events_doc) | delve_check.tally_items(delves_doc))
    first_hour_check.check(c, cities, quests, placed_npcs(npcs, zones), mobs, items, {z.get("id"): z for z in zones}, classes, max_level, load(content_dir / "tips.json", c),
                           {a.get("id"): {**a, "is_spell": spell} for name, key, spell in (("abilities.json", "abilities", False), ("spells.json", "spells", True))
                            for a in c.list_of(load(content_dir / name, c), key, name)})  # Phase 78, 79
    event_check.check_events(c, events_doc, items, mobs, zones, max_level)  # Phase 65
    delve_check.check_delves(c, delves_doc, items, mobs, zones, list(placed_npcs(npcs, zones).values()), max_level)  # Phase 66
    quests_doc = load(content_dir / "quests.json", c)
    progression_check.check_titles(c, quests_doc.get("titles", []) if isinstance(quests_doc, dict) else [], quests, mobs, max_level)  # Phase 61
    progression_check.check_deeds(c, quests_doc.get("deeds", []) if isinstance(quests_doc, dict) else [], quests, mobs, {z.get("id"): z for z in zones}, max_level)  # Phase 63
    progression_check.check_marks(c, quests_doc.get("deed_marks", []) if isinstance(quests_doc, dict) else [], quests_doc.get("deeds", []) if isinstance(quests_doc, dict) else [])  # Phase 69
    fac_ids = {f.get("id") for f in factions}
    for n in npcs:
        if n.get("faction") and n["faction"] not in fac_ids:
            c.err(f"npc '{n.get('id')}': unknown faction '{n['faction']}'")
    # Phase 7: groups, chat, the filter, guild ranks, friends and /who.
    social_check.validate_social(c, content_dir, rules, load)
    # Phase 62: hired companions.
    known = {a.get("id"): a for name, key in (("abilities.json", "abilities"), ("spells.json", "spells"))
             for a in c.list_of(load(content_dir / name, c), key, name)}
    companion_check.check_companions(c, load(content_dir / "companions.json", c),
                                     c.list_of(load(content_dir / "classes.json", c), "classes", "classes.json"), races,
                                     list(placed_npcs(npcs, zones).values()), known, max_level,
                                     items, mobs, zones)
    # Phase 75: what characters may look like.
    look_check.check_looks(c, load(content_dir / "looks.json", c), races, c.list_of(load(content_dir / "companions.json", c), "people", "companions.json"))
    # Phase 13: tradeskills, recipes and stations.
    craft_check.validate_crafts(c, content_dir, load, items, npcs, zones)
    # Phase 77: guild halls.
    skills = crafts_doc.get("tradeskills") if isinstance(crafts_doc, dict) else None
    hall_check.check_halls(c, load(content_dir / "halls.json", c), social_doc, items, mobs, npcs,
                           {s["station"] for s in skills if isinstance(s, dict) and isinstance(s.get("station"), str)} if isinstance(skills, list) else set())
    # Phase 86: homes and furniture.
    home_check.check_homes(c, load(content_dir / "homes.json", c), load(content_dir / "halls.json", c), items, npcs)
    return c.errors


STAT_KEYS = ("str", "sta", "agi", "dex", "wis", "int", "cha")
ABILITY_TYPES = {"nuke", "heal", "dot", "hot", "buff", "debuff", "cc", "pet", "utility", "passive", "discipline"}
EFFECT_TYPES = {"damage", "stun", "threat", "taunt", "buff", "heal_pct", "restore_endurance_pct", "area_threat",
                "heal", "dot", "hot", "debuff", "slow", "snare", "root", "mez", "fear", "dispel", "resurrect", "teleport",
                "restore_mana_pct", "summon_pet", "charm", "illusion", "summon_item", "lifetap", "drain", "feign_death", "hide",
                "sneak", "threat_drop", "track", "pick_lock", "hp_to_mana", "mount"}
LASTING_EFFECTS = {"buff", "debuff", "slow", "snare", "root", "mez", "fear", "dot", "hot", "charm", "illusion", "drain", "mount"}
HARMFUL_EFFECTS = {"damage", "stun", "taunt", "dot", "debuff", "slow", "snare", "root", "mez", "fear", "charm", "lifetap", "drain"}
HELPFUL_EFFECTS = {"heal", "hot", "resurrect", "heal_pct", "restore_mana_pct", "restore_endurance_pct", "teleport", "summon_pet",
                   "summon_item", "illusion", "feign_death", "hide", "sneak", "track", "hp_to_mana", "mount"}
SELF_ONLY_EFFECTS = {"feign_death", "hide", "sneak", "track", "hp_to_mana", "mount"}
ARMOR_TYPES = ("cloth", "leather", "chain", "plate")
WEAPON_TYPES = {"1h_slash", "2h_slash", "1h_pierce", "2h_pierce", "1h_blunt", "2h_blunt", "hand_to_hand", "archery", "throwing", "shield"}
PET_VARIANTS = {"elemental", "undead", "spirit", "animated", "beast"}
BUFF_STATS = {"damage_taken_pct", "melee_damage_pct", "crit_chance_pct", "ac", "max_hp", "max_mana", "hp_regen", "mana_regen",
              "str", "sta", "agi", "dex", "wis", "int", "cha", "attack_speed_pct", "move_speed_pct", "resist_magic", "resist_fire",
              "resist_cold", "resist_poison", "resist_disease", "resist_all", "damage_shield", "threat_pct", "invisible"}
TARGETS = {"enemy", "self", "friendly", "group", "area", "corpse", "pet"}
RESISTS = {"none", "magic", "fire", "cold", "poison", "disease"}
LEVEL_BANDS = ((1, 15), (15, 30), (30, 45), (45, 60))
RULE_SECTIONS = {
    "xp": ("base", "level_exponent", "growth", "kill_base", "group_bonus_per_member", "toughness_weight", "toughness_min", "toughness_max"),
    "con": ("blue_divisor", "green_divisor"),
    "combat": ("gcd_seconds", "melee_range", "loot_range", "event_radius", "in_combat_seconds", "base_hit_chance",
               "min_hit_chance", "max_hit_chance", "crit_multiplier", "max_mitigation", "max_avoid_chance"),
    "death": ("xp_loss_fraction", "min_level_for_xp_loss", "player_corpse_seconds", "mob_corpse_seconds"),
    "mob_scaling": ("hp_base", "hp_per_level", "hp_quad", "max_hit_base", "max_hit_per_level", "max_hit_quad",
                    "ac_per_level", "skill_per_level", "chase_seconds", "flee_seconds", "aggro_scan_ticks",
                    "resist_base", "resist_per_level"),
    "spells": ("tick_seconds", "buff_slots", "debuff_slots", "spellbook_size", "memorize_seconds", "move_interrupt_distance",
               "range_slack", "damage_spread", "resist_scale_base", "resist_scale_per_level", "resist_per_level_diff",
               "min_resist", "max_resist", "partial_resist_min", "concentration_base", "concentration_skill_bonus",
               "concentration_skill_scale", "concentration_damage_scale", "min_concentration", "max_concentration",
               "root_break_chance", "heal_aggro_radius", "buff_threat_per_level", "rez_offer_seconds", "rez_hp_pct",
               "max_area_targets", "meditate_bonus"),
    "pets": ("follow_distance", "leash_distance", "assist_radius", "back_off_seconds", "charm_check_seconds", "charm_break_base",
             "charm_break_per_level", "charm_break_cha_scale", "min_charm_break", "max_charm_break"),
    "songs": ("pulse_seconds",),
    "stealth": ("sneak_speed_mult", "sneak_aggro_mult", "hide_base", "hide_per_skill", "feign_base", "feign_per_skill", "feign_per_level",
                "pick_base", "pick_per_skill", "pick_per_level", "min_chance", "max_chance"),
    "economy": ("buy_base", "buy_per_cha", "min_buy", "max_buy", "sell_base", "sell_per_cha", "min_sell", "max_sell", "buyback_slots",
                "npc_range", "bank_slots", "trade_range", "trade_invite_seconds", "auction_fee_pct", "auction_min_fee", "auction_hours",
                "auction_max_listings", "auction_page_size", "loot_roll_seconds", "round_robin_free_seconds", "loot_party_max"),
    "content": ("min_class_abilities", "max_level_gap", "min_items"),
    "world": ("real_ms_per_game_minute", "epoch_minute", "dawn_hour", "dusk_hour"),
    "quests": ("daily_offers", "daily_reset_hour"),
}
ITEM_KINDS = {"weapon", "armor", "shield", "jewelry", "ammo", "consumable", "scroll", "bag", "loot", "quest", "tradeskill", "book", "mount", "keepsake", "furniture"}
WORN_KINDS = {"weapon", "armor", "shield", "jewelry", "ammo"}
ITEM_SLOTS = {"head", "face", "neck", "shoulders", "back", "chest", "arms", "wrist", "hands", "finger", "waist", "legs", "feet", "primary",
              "secondary", "ranged", "ammo", "ear"}
RARITIES = {"common", "uncommon", "rare", "epic"}
ARMOR_TYPES = ("cloth", "leather", "chain", "plate")
STAT_KEYS = {"str", "sta", "agi", "dex", "wis", "int", "cha"}
NPC_ROLES = {"trainer", "lockbox", "vendor", "banker", "auctioneer", "teleporter", "ferry", "binder", "questgiver", "station", "mount", "recruiter", "herald", "delver", "barber", "steward", "deedkeeper"}


def check_ability(c: "Checker", a: dict, w: str, spell: bool, class_skills: dict, skill_ids: set, max_level: int,
                  city_ids: set, refs: dict | None = None) -> None:
    """One ability (abilities.json) or spell (spells.json); mirrors content.cpp parse_ability/check_effect."""
    cls = c.string(a, "class", w)
    lvl = c.integer(a, "level", w)
    typ = c.string(a, "type", w)
    if cls not in class_skills:
        c.err(f"{w}: unknown class '{cls}'")
    if not 1 <= lvl <= max_level:
        c.err(f"{w}: level must be 1..max_level")
    if typ not in ABILITY_TYPES:
        c.err(f"{w}: unknown type '{typ}'")
    skill = a.get("skill")
    if skill is not None:
        if skill not in skill_ids:
            c.err(f"{w}: unknown skill '{skill}'")
        elif cls in class_skills and skill not in class_skills[cls]:
            c.err(f"{w}: class '{cls}' lacks skill '{skill}'")
        elif typ == "passive" and cls in class_skills and class_skills[cls].get(skill) != lvl:
            c.err(f"{w}: passive level must match the class skill unlock level")
    if typ == "passive":
        if spell:
            c.err(f"{w}: spells cannot be passive")
        if skill is None:
            c.err(f"{w}: passive abilities must name a skill")
        return
    resource = c.string(a, "resource", w)
    song = a.get("song", False)
    if not isinstance(song, bool):
        c.err(f"{w}: 'song' must be true or false")
        song = False
    if resource not in ("none", "endurance", "mana"):
        c.err(f"{w}: resource must be none, endurance, or mana")
    if spell and not song and resource != "mana":
        c.err(f"{w}: spells cost mana")
    if song and not spell:
        c.err(f"{w}: songs are spells (spells.json)")
    if song and (resource != "none" or a.get("cost", 0) != 0 or a.get("cast_time", 0) != 0):
        c.err(f"{w}: songs have no cost and no cast time")
    pos = a.get("position", "")
    if pos and (pos != "behind" or a.get("target") != "enemy"):
        c.err(f"{w}: position must be 'behind' on an enemy-target ability")
    if "facing" in a and (not isinstance(a["facing"], bool) or (a["facing"] and (spell or a.get("target") != "enemy"))):
        c.err(f"{w}: 'facing' must be true or false, and true only on an enemy-target class ability (not a spell or song)")
    for k in ("cast_time", "cooldown", "range"):
        c.number(a, k, w)
    c.integer(a, "cost", w)
    if not (isinstance(a.get("cast_time"), (int, float)) and 0 <= a["cast_time"] <= 30):
        c.err(f"{w}: cast_time must be 0..30 s")
    if not isinstance(a.get("gcd"), bool):
        c.err(f"{w}: 'gcd' must be true or false")
    tgt = c.string(a, "target", w)
    if tgt not in TARGETS:
        c.err(f"{w}: target must be one of {sorted(TARGETS)}")
    if tgt in ("enemy", "corpse") and not (isinstance(a.get("range"), (int, float)) and a["range"] > 0):
        c.err(f"{w}: enemy and corpse targets need a range")
    if tgt == "area" and not (isinstance(a.get("radius"), (int, float)) and 0 < a["radius"] <= 100):
        c.err(f"{w}: area spells need a radius of (0, 100]")
    if a.get("resist", "none") not in RESISTS:
        c.err(f"{w}: resist must be one of {sorted(RESISTS)}")
    if "stack_group" in a and not (isinstance(a["stack_group"], str) and ID_RE.match(a["stack_group"])):
        c.err(f"{w}: stack_group must be 1-32 chars of [a-z0-9_]")
    rank = c.integer(a, "rank", w) if "rank" in a else 1
    if not 1 <= rank <= 100:
        c.err(f"{w}: rank must be 1..100")
    if len(a.get("description", "")) > 256:
        c.err(f"{w}: description must be at most 256 chars")
    effects = a.get("effects")
    if not isinstance(effects, list) or not effects:
        c.err(f"{w}: effects must be a non-empty array")
        return
    beneficial = tgt not in ("enemy", "area")
    has_rez = False
    refs = refs or {}
    kinds = {e.get("type") for e in effects if isinstance(e, dict)}
    if song and kinds & {"summon_pet", "charm", "summon_item", "resurrect"}:
        c.err(f"{w}: songs cannot resurrect, summon, or charm")
    if tgt == "pet" and not kinds & {"heal", "heal_pct", "hot", "buff"}:
        c.err(f"{w}: pet-target abilities heal or buff the pet")
    for i, e in enumerate(effects):
        we = f"{w}.effects[{i}]"
        e = c.obj(e, we)
        et = c.string(e, "type", we)
        if et not in EFFECT_TYPES:
            c.err(f"{we}: unknown effect type '{et}'")
            continue
        has_rez = has_rez or et == "resurrect"
        dur = e.get("duration", 0)
        # A supplied numeric field must be a number (checked, so "bad" is reported, never read as 0).
        for k in ("base", "per_level", "max", "value", "duration", "radius", "tick"):
            if k in e:
                c.number(e, k, we)
        num = lambda k: e.get(k, 0) if isinstance(e.get(k, 0), (int, float)) and not isinstance(e.get(k, 0), bool) else 0
        if et in ("buff", "debuff") and e.get("stat") not in BUFF_STATS:
            c.err(f"{we}: unknown buff stat")
        if et in LASTING_EFFECTS and not (isinstance(dur, (int, float)) and 0 < dur <= 86400):
            c.err(f"{we}: lasting effects need a duration of (0, 86400] s")
        if et == "stun" and not (isinstance(dur, (int, float)) and 0 < dur <= 30):
            c.err(f"{we}: stun duration must be (0, 30] s")
        if et == "area_threat" and num("radius") <= 0:
            c.err(f"{we}: area_threat radius must be > 0")
        if et in ("slow", "snare") and not 0 < num("value") <= 90:
            c.err(f"{we}: slow/snare value is a percentage in (0, 90]")
        if et in ("heal", "dot", "hot") and num("base") <= 0 and num("per_level") <= 0:
            c.err(f"{we}: heal/dot/hot needs a positive base or per_level")
        if et == "dispel" and not 1 <= num("value") <= 15:
            c.err(f"{we}: dispel value (count) must be 1..15")
        if et == "resurrect" and not 0 < num("value") <= 100:
            c.err(f"{we}: resurrect value (XP percent) must be (0, 100]")
        if et in ("restore_mana_pct", "restore_endurance_pct", "heal_pct") and not 0 < num("value") <= 100:
            c.err(f"{we}: restore/heal percentages must be (0, 100]")
        if et == "teleport":
            dest = e.get("destination", "")
            if dest not in ("safe_spot", "bind") and dest not in city_ids:
                c.err(f"{we}: unknown teleport destination '{dest}'")
        if beneficial and et in HARMFUL_EFFECTS:
            c.err(f"{we}: a beneficial spell cannot carry harmful effects")
        if not beneficial and et in HELPFUL_EFFECTS:
            c.err(f"{we}: a detrimental spell cannot heal, restore, teleport, summon, or resurrect")
        named = [k for k in ("pet", "item", "model") if k in e]
        if len(named) > 1:
            c.err(f"{we}: an effect names at most one of pet, item, or model")
        if et == "summon_pet":
            if e.get("pet") not in refs.get("pets", set()):
                c.err(f"{we}: unknown pet '{e.get('pet')}'")
            if num("base") <= 0 and num("per_level") <= 0:
                c.err(f"{we}: summon_pet needs a positive base or per_level (the pet's level)")
        if et == "summon_item":
            item = refs.get("items", {}).get(e.get("item"))
            if item is None:
                c.err(f"{we}: unknown item '{e.get('item')}'")
            elif not item.get("summoned"):
                c.err(f"{we}: item '{e.get('item')}' must be marked summoned")
            elif num("value") > item.get("stack", 1):
                c.err(f"{we}: summons more than one stack holds")
            if not 1 <= num("value") <= 100 or not 0 <= num("duration") <= 86400:
                c.err(f"{we}: summon_item needs a count (value) of 1..100 and a duration of 0..86400 s")
        if et == "illusion" and e.get("model") not in refs.get("looks", set()):
            c.err(f"{we}: illusion '{e.get('model')}' is neither a race nor a model")
        if et == "mount":  # Phase 33
            if not isinstance(e.get("model"), str) or e.get("model") not in refs.get("models", set()):
                c.err(f"{we}: mount '{e.get('model')}' is not a model")
            if not 0 < num("value") <= 100 or a.get("outdoors") is not True:
                c.err(f"{we}: mount needs a speed (value) of (0, 100] percent and an outdoors ability")
        if et in ("lifetap", "drain", "hp_to_mana") and num("base") <= 0 and num("per_level") <= 0:
            c.err(f"{we}: {et} needs a positive base or per_level")
        if et in ("lifetap", "drain", "threat_drop") and not 0 <= num("value") <= 100:
            c.err(f"{we}: lifetap/drain/threat_drop value is a percentage in [0, 100]")
        if et == "threat_drop" and num("value") <= 0:
            c.err(f"{we}: threat_drop needs a value")
        if et in SELF_ONLY_EFFECTS and tgt != "self":
            c.err(f"{we}: {et} targets self")
        if et == "track" and num("radius") <= 0:
            c.err(f"{we}: track needs a radius")
        if et in ("charm", "pick_lock") and tgt != "enemy":
            c.err(f"{we}: charm and pick_lock need an enemy (targeted) ability")
        if tgt == "corpse" and et != "resurrect":
            c.err(f"{we}: a corpse-target spell can only resurrect")
    if has_rez != (tgt == "corpse"):
        c.err(f"{w}: corpse targets go with a resurrect effect, and only them")


def validate_world(c: Checker, rules: dict, zones: list[dict]) -> None:
    """Phase 24: the clock and the weather (rules.json "world"), and every zone's climate."""
    w = rules.get("world") if isinstance(rules.get("world"), dict) else {}
    if not w:
        return  # validate_combat already reported the missing section
    if not 100 <= _int_or(w.get("real_ms_per_game_minute"), 0) <= 60000:
        c.err("rules.world.real_ms_per_game_minute must be 100..60000")
    if not 0 <= _int_or(w.get("epoch_minute"), -1) <= 1439:
        c.err("rules.world.epoch_minute must be 0..1439")
    if not 0 <= _int_or(w.get("dawn_hour"), -1) < _int_or(w.get("dusk_hour"), -1) <= 23:
        c.err("rules.world: dawn_hour and dusk_hour must satisfy 0 <= dawn < dusk <= 23")
    kinds = w.get("weather_kinds")
    if not isinstance(kinds, list) or not kinds or not all(isinstance(k, str) for k in kinds):
        c.err("rules.world.weather_kinds must be a list of weather names")
        kinds = []
    elif kinds[0] != "clear":
        c.err('rules.world.weather_kinds must start with "clear"')
    for k in kinds:
        if not re.fullmatch(r"[a-z_]{1,16}", k):
            c.err(f"rules.world.weather_kinds: '{k}' must be 1-16 lowercase letters or _ (WorldTime.weather)")
    if len(set(kinds)) != len(kinds):
        c.err("rules.world.weather_kinds: a kind is listed twice")
    climates = w.get("climates") if isinstance(w.get("climates"), dict) else {}
    if not climates:
        c.err("rules.world.climates must be an object of climate id -> {spell_hours, odds}")
    for cid, cl in climates.items():
        wc = f"rules.world.climates.{cid}"
        if cid == "":
            c.err("rules.world.climates: a climate id must not be empty (an empty climate means no weather)")
        if not isinstance(cl, dict):
            c.err(f"{wc} must be an object")
            continue
        if not 1 <= _int_or(cl.get("spell_hours", 3), 0) <= 48:
            c.err(f"{wc}.spell_hours must be 1..48")
        odds = cl.get("odds") if isinstance(cl.get("odds"), dict) else None
        if odds is None:
            c.err(f"{wc}: 'odds' must be an object of weather kind -> weight")
            continue
        for kind, weight in odds.items():
            if kind not in kinds:
                c.err(f"{wc}.odds: unknown weather '{kind}' (not in weather_kinds)")
            if not isinstance(weight, int) or isinstance(weight, bool) or not 0 <= weight <= 1000:
                c.err(f"{wc}.odds.{kind} must be a whole number 0..1000")
        if sum(v for v in odds.values() if isinstance(v, int) and not isinstance(v, bool) and v > 0) <= 0:
            c.err(f"{wc}.odds must give some weather a weight above 0")
    biomes = w.get("biomes") if isinstance(w.get("biomes"), dict) else {}
    for biome, cid in biomes.items():
        if not isinstance(cid, str):
            c.err(f"rules.world.biomes.{biome} must be a climate id (a string)")
        elif cid not in climates:
            c.err(f"rules.world.biomes.{biome}: unknown climate '{cid}'")
    for z in zones:
        zid = z.get("id")
        underground = z.get("kind") == "dungeon" or "dungeon" in z
        if "climate" in z:
            if underground:
                c.err(f"zone '{zid}': a dungeon has no weather (drop 'climate')")
            elif not isinstance(z["climate"], str) or z["climate"] not in climates:
                c.err(f"zone '{zid}': unknown climate '{z['climate']}' (rules.json world.climates)")
        elif not underground:
            biome = (z.get("theme") or {}).get("biome") if isinstance(z.get("theme"), dict) else None
            if not isinstance(biome, str) or not isinstance(biomes.get(biome), str):
                c.err(f"zone '{zid}': no climate (give it 'climate', or its biome '{biome}' one in rules.json world.biomes)")


def _int_or(v, fallback: int) -> int:
    return v if isinstance(v, int) and not isinstance(v, bool) else fallback


def validate_combat(c: Checker, content_dir: Path, rules: dict, races: list[dict], classes: list[dict], zones: list[dict]) -> None:
    """Phase 2 data: stats, skills, abilities, items, loot tables, mobs, and spawns."""
    max_level = rules.get("max_level", 60) if isinstance(rules.get("max_level"), int) else 60
    integer_fields = {("economy", k) for k in ("buyback_slots", "bank_slots", "auction_min_fee", "auction_max_listings", "auction_page_size",
                                               "loot_party_max")} | {("content", k) for k in RULE_SECTIONS["content"]} |         {("world", k) for k in RULE_SECTIONS["world"]} | \
        {("quests", k) for k in RULE_SECTIONS["quests"]}
    for key, lo, hi in (("daily_offers", 1, 8), ("daily_reset_hour", 0, 23)):  # Phase 59, as the server checks
        v = c.obj(rules.get("quests"), "rules.quests").get(key)
        if isinstance(v, int) and not lo <= v <= hi:
            c.err(f"rules.quests.{key} must be {lo}..{hi}")
    for sec, keys in RULE_SECTIONS.items():
        d = c.obj(rules.get(sec), f"rules.{sec}")
        for k in keys:
            if (sec, k) in integer_fields:
                c.integer(d, k, f"rules.{sec}")
            else:
                c.number(d, k, f"rules.{sec}")
    xp = rules.get("xp") if isinstance(rules.get("xp"), dict) else {}
    cm = c.obj(xp.get("con_multipliers"), "rules.xp.con_multipliers")
    for k in ("grey", "green", "blue", "white", "yellow", "red"):
        if not 0 <= c.number(cm, k, "rules.xp.con_multipliers") <= 10:
            c.err(f"rules.xp.con_multipliers.{k} must be 0..10")
    pace = c.obj(xp.get("pace"), "rules.xp.pace")  # Phase 83
    if not 1 <= c.integer(pace, "from_level", "rules.xp.pace") < c.integer(pace, "to_level", "rules.xp.pace"):
        c.err("rules.xp.pace: from_level must be at least 1 and below to_level")
    for k in ("kills", "quests"):
        if not 0.01 <= c.number(pace, k, "rules.xp.pace") <= 10:
            c.err("rules.xp.pace: kills and quests must be in [0.01, 10]")
    if isinstance(xp.get("growth"), (int, float)) and not 1.0 <= xp["growth"] <= 1.5:
        c.err("rules.xp.growth must be in [1, 1.5]")
    try:
        total = sum(float(xp["base"]) * l ** float(xp["level_exponent"]) * float(xp["growth"]) ** (l - 1)
                    for l in range(1, min(int(max_level), 255)))
        if not math.isfinite(total) or total >= 1e15:
            c.err("rules.xp: total XP to max_level must stay below 1e15")
    except (KeyError, TypeError, ValueError, OverflowError):
        pass  # the field checks above already reported the problem

    for r in races:
        st = c.obj(r.get("stats"), f"race '{r.get('id')}'.stats")
        for k in STAT_KEYS:
            if not 1 <= c.integer(st, k, f"race '{r.get('id')}'.stats") <= 255:
                c.err(f"race '{r.get('id')}': stat {k} must be 1..255")

    skills_doc = load(content_dir / "skills.json", c)
    skills = c.list_of(skills_doc, "skills", "skills.json")
    skill_ids = c.ids(skills, "skill")
    defaults = c.obj(skills_doc.get("defaults") if isinstance(skills_doc, dict) else {}, "skills.defaults")

    def cap_ok(cap, where: str) -> int:
        cap = c.obj(cap, where)
        lvl = c.integer(cap, "level", where)
        c.number(cap, "per_level", where)
        mx = c.integer(cap, "max", where)
        if not 1 <= lvl <= max_level or not 1 <= mx <= 1000:
            c.err(f"{where}: invalid skill cap")
        return lvl

    for sid, cap in defaults.items():
        if sid not in skill_ids:
            c.err(f"skills.defaults: unknown skill '{sid}'")
        cap_ok(cap, f"skills.defaults.{sid}")

    class_skills: dict[str, dict[str, int]] = {}
    for cl in classes:
        cid = cl.get("id", "?")
        cb = c.obj(cl.get("combat"), f"class '{cid}'.combat")
        for k in ("hp_base", "hp_per_level", "mana_base", "mana_per_level", "endurance_base", "endurance_per_level",
                  "ac_per_level", "weapon_damage_base", "weapon_damage_per_level", "weapon_delay", "crit_chance"):
            c.number(cb, k, f"class '{cid}'.combat")
        if isinstance(cb.get("weapon_delay"), (int, float)) and not 0.5 <= cb["weapon_delay"] <= 10:
            c.err(f"class '{cid}': weapon_delay must be 0.5..10 s")
        levels = {sid: cap_ok(cap, f"skills.defaults.{sid}") for sid, cap in defaults.items()}
        for sid, cap in c.obj(cl.get("skills", {}), f"class '{cid}'.skills").items():
            if sid not in skill_ids:
                c.err(f"class '{cid}': unknown skill '{sid}'")
            levels[sid] = cap_ok(cap, f"class '{cid}'.skills.{sid}")
        for need in ("offense", "defense"):
            if need not in levels:
                c.err(f"class '{cid}': needs offense and defense skills")
        tm = cb.get("threat_mult", 1.0)
        if not isinstance(tm, (int, float)) or isinstance(tm, bool) or not 0 < tm <= 10:
            c.err(f"class '{cid}': threat_mult must be in (0, 10]")
        if cl.get("armor", "plate") not in ARMOR_TYPES:
            c.err(f"class '{cid}': armor must be cloth, leather, chain, or plate")
        for wpn in c.str_list(cl, "weapons", f"class '{cid}'") if "weapons" in cl else []:
            if wpn not in WEAPON_TYPES:
                c.err(f"class '{cid}': unknown weapon type '{wpn}'")
        class_skills[cid] = levels

    cities = c.list_of(load(content_dir / "cities.json", c), "cities", "cities.json")
    # Teleport destinations: cities and travel points (content/travel.json).
    city_ids = {x.get("id") for x in cities} | {t.get("id") for t in load(content_dir / "travel.json", c).get("points", [])}
    items = c.list_of(load(content_dir / "items.json", c), "items", "items.json")
    item_ids = c.ids(items, "item")
    pets = validate_pets(c, content_dir)
    models_doc = load(content_dir / "models.json", c)
    model_ids = {m.get("id") for m in (models_doc.get("models", []) if isinstance(models_doc, dict) else []) if isinstance(m, dict)}
    bare, castless = bare_models(models_doc), castless_models(models_doc)
    refs = {"pets": pets, "items": {it.get("id"): it for it in items if isinstance(it, dict)},
            "looks": model_ids | {r.get("id") for r in races}, "models": model_ids}
    abilities = c.list_of(load(content_dir / "abilities.json", c), "abilities", "abilities.json")
    ability_ids = c.ids(abilities, "ability")
    for a in abilities:
        check_ability(c, a, f"ability '{a.get('id', '?')}'", False, class_skills, skill_ids, max_level, city_ids, refs)
    spells = c.list_of(load(content_dir / "spells.json", c), "spells", "spells.json")
    spell_ids = c.ids(spells, "spell")
    for sp in spells:
        if sp.get("id") in ability_ids:
            c.err(f"spell '{sp.get('id')}': id is also an ability id")
        check_ability(c, sp, f"spell '{sp.get('id', '?')}'", True, class_skills, skill_ids, max_level, city_ids, refs)
    # Class shape: enough abilities, and something new at least every max_level_gap levels.
    shape = rules.get("content") if isinstance(rules.get("content"), dict) else {}
    need, gap = shape.get("min_class_abilities", 0), shape.get("max_level_gap", 0)
    for cl in classes:
        cid = cl.get("id")
        rows = [a for a in abilities + spells if isinstance(a, dict) and a.get("class") == cid]
        if isinstance(need, int) and need > 0 and len(rows) < need:
            c.err(f"class '{cid}': {len(rows)} abilities and spells, needs at least {need}")
        if isinstance(gap, int) and gap > 0:
            levels = sorted({a.get("level") for a in rows if isinstance(a.get("level"), int)})
            if 1 not in levels:
                c.err(f"class '{cid}': needs an ability at level 1")
            prev = 1
            for l in levels:
                if l - prev > gap:
                    c.err(f"class '{cid}': nothing new between levels {prev} and {l}")
                prev = l
            if max_level - prev > gap:
                c.err(f"class '{cid}': nothing new after level {prev}")
    stacks = {}
    for it in items:
        w = f"item '{it.get('id')}'"
        c.string(it, "kind", w)
        st = c.integer(it, "stack", w)
        stacks[it.get("id")] = st
        if not 1 <= st <= 1000:
            c.err(f"{w}: stack must be 1..1000")
        if c.integer(it, "value", w) < 0:
            c.err(f"{w}: value must be >= 0")
        if (it.get("kind") == "scroll") != bool(it.get("spell")):
            c.err(f"{w}: scrolls (and only scrolls) name a spell")
        if it.get("spell") and it["spell"] not in spell_ids:
            c.err(f"{w}: unknown spell '{it['spell']}'")
        if "summoned" in it and not isinstance(it["summoned"], bool):
            c.err(f"{w}: 'summoned' must be true or false")
        if it.get("summoned") and it.get("kind") == "scroll":
            c.err(f"{w}: scrolls cannot be summoned items")
        gift = it.get("keepsake", {})  # Phase 63
        if not isinstance(gift, dict) or not all(isinstance(v, (int, float)) and not isinstance(v, bool) and 0 <= v <= 0.5 for v in gift.values()) or set(gift) - {"hp", "damage", "heal"}:
            c.err(f"{w}: a keepsake adds shares of 0..0.5 to hp, damage or heal")
        elif (it.get("kind") == "keepsake") != any(gift.values()):
            c.err(f"{w}: keepsakes (and only keepsakes) add something to a companion")
        if it.get("kind") == "keepsake" and (st != 1 or it.get("slots")):
            c.err(f"{w}: a keepsake does not stack and is not worn")
        if (it.get("kind") == "book") != bool(it.get("tradeskill")):  # Phase 16
            c.err(f"{w}: books (and only books) name a tradeskill")
        if it.get("kind") == "book" and st != 1:
            c.err(f"{w}: a book does not stack")
        thrown = it.get("kind") == "weapon" and it.get("weapon") == "throwing"
        if it.get("slots") and st != 1 and it.get("kind") != "ammo" and not thrown:
            c.err(f"{w}: worn items other than ammo and thrown weapons do not stack")

    loot = c.list_of(load(content_dir / "loot.json", c), "loot_tables", "loot.json")
    loot_ids: set[str] = set()
    for t in loot:
        tid = c.string(t, "id", "loot table")
        if tid in loot_ids:
            c.err(f"duplicate loot table id '{tid}'")
        loot_ids.add(tid)
        w = f"loot table '{tid}'"
        lo, hi = c.integer(t, "coin_min", w), c.integer(t, "coin_max", w)
        if not 0 <= lo <= hi:
            c.err(f"{w}: need 0 <= coin_min <= coin_max")
        if not 0 <= c.integer(t, "max_drops", w) <= 16:
            c.err(f"{w}: max_drops must be 0..16")
        for d in t.get("drops", []) if isinstance(t.get("drops"), list) else []:
            d = c.obj(d, w)
            item = c.string(d, "item", w)
            if item not in item_ids:
                c.err(f"{w}: unknown item '{item}'")
            if not 0 <= c.number(d, "chance", w) <= 1:
                c.err(f"{w}: chance must be 0..1")
            mn, mx = c.integer(d, "min", w), c.integer(d, "max", w)
            if not 1 <= mn <= mx or (item in stacks and mx > stacks[item]):
                c.err(f"{w}: need 1 <= min <= max <= stack")
            if refs["items"].get(item, {}).get("summoned"):
                c.err(f"{w}: summoned item '{item}' cannot drop")

    mobs = c.list_of(load(content_dir / "mobs.json", c), "mobs", "mobs.json")
    mob_ids = c.ids(mobs, "mob")
    bark_sets = social_check.bark_ids(content_dir)  # Phase 37
    bark_lists = social_check.bark_lists(content_dir)  # Phase 51
    seat_radius = social_check.camp_seat_radius(content_dir)  # Phase 39
    for m in mobs:
        w = f"mob '{m.get('id')}'"
        if not 1 <= c.integer(m, "level", w) <= max_level:
            c.err(f"{w}: level must be 1..max_level")
        c.string(m, "model", w)
        if isinstance(m.get("model"), str) and m["model"] in bare:
            c.err(f"{w}: {BARE_MODEL.format(m['model'])}")
        specials = m.get("specials") if isinstance(m.get("specials"), list) else []
        if isinstance(m.get("model"), str) and m["model"] in castless and any(
                isinstance(s, dict) and s.get("type") in ("cast", "aoe", "support") for s in specials):
            c.err(f"{w}: casts or winds up, but model '{m['model']}' has no 'cast' clip")
        c.string(m, "faction", w)
        for k in ("scale", "hp_mult", "damage_mult", "attack_delay", "run_speed", "aggro_radius", "assist_radius",
                  "flee_hp_pct", "wander_radius", "leash_radius", "respawn_seconds"):
            c.number(m, k, w)
        if "spell_mult" in m and not 0 < c.number(m, "spell_mult", w) <= 10:  # Phase 85
            c.err(f"{w}: spell_mult must be over 0, and 10 at the most")
        for k in ("assist", "stun_immune"):
            if not isinstance(m.get(k), bool):
                c.err(f"{w}: '{k}' must be true or false")
        if "charm_immune" in m and not isinstance(m["charm_immune"], bool):
            c.err(f"{w}: 'charm_immune' must be true or false")
        if isinstance(m.get("leash_radius"), (int, float)) and m["leash_radius"] < 10:
            c.err(f"{w}: leash_radius must be >= 10")
        if isinstance(m.get("flee_hp_pct"), (int, float)) and not 0 <= m["flee_hp_pct"] < 1:
            c.err(f"{w}: flee_hp_pct must be in [0, 1)")
        if m.get("loot") and m["loot"] not in loot_ids:
            c.err(f"{w}: unknown loot table '{m['loot']}'")
        # Phase 36: townsfolk are never attacked and never fight.
        if "civilian" in m and not isinstance(m["civilian"], bool):
            c.err(f"{w}: 'civilian' must be true or false")
        elif m.get("civilian") and (m.get("guard") or (isinstance(m.get("aggro_radius"), (int, float)) and m["aggro_radius"] > 0)
                                    or m.get("assist") or m.get("specials")
                                    or m.get("named") or m.get("boss") or m.get("loot")):
            c.err(f"{w}: a civilian has no aggro, assist, specials or loot, and is no guard, named or boss")
        # Phase 47: what townsfolk carry about (visual_checks checks the ids).
        if "keeps_load" in m and not isinstance(m["keeps_load"], bool):
            c.err(f"{w}: 'keeps_load' must be true or false")
        loads = c.str_list(m, "loads", w) if "loads" in m else []
        if loads and m.get("civilian") is not True:
            c.err(f"{w}: only townsfolk (civilian) carry loads about")
        if len(loads) > 8 or len(set(loads)) != len(loads):
            c.err(f"{w}: carries at most 8 loads, each listed once")
        if m.get("keeps_load") is True and len(loads) != 1:
            c.err(f"{w}: keeps_load needs exactly one load, the one it keeps")
        # Phase 37: what it says, from social.json town.barks.
        if "barks" in m and (not isinstance(m["barks"], str) or (m["barks"] and m["barks"] not in bark_sets)):
            c.err(f"{w}: unknown barks '{m['barks']}'")
        # Phase 51: townsfolk buy at a hawker's tray (buy lines), and the hawker hands it over (sell lines).
        has = bark_lists.get(m["barks"]) if isinstance(m.get("barks"), str) else None
        if loads and has is not None:
            if m.get("keeps_load") is True and "sell" not in has:
                c.err(f"{w}: keeps its load (a hawker's tray), and barks '{m['barks']}' has no sell lines")
            if m.get("keeps_load") is not True and "buy" not in has:
                c.err(f"{w}: carries loads about (and buys at a hawker's tray), and barks '{m['barks']}' has no buy lines")
            # Phase 52: and stops for a word with another on its rounds.
            for name in ("greet", "gossip", "answer", "part"):
                if m.get("keeps_load") is not True and name not in has:
                    c.err(f"{w}: carries loads about (and stops for a word on its rounds), and barks '{m['barks']}' has no {name} lines")
            # Phase 53: and passes on what it saw happen, or heard of.
            for kind in social_check.NEWS_KINDS:
                for part in ("saw", "heard"):
                    if m.get("keeps_load") is not True and f"news.{kind}.{part}" not in has:
                        c.err(f"{w}: carries loads about (and passes on news), and barks '{m['barks']}' has no news.{kind}.{part} lines")

    validate_spells(c, content_dir, rules, classes, zones, spells, items, loot, max_level)
    validate_items(c, content_dir, rules, classes, races, items, loot, max_level)

    for z in zones:
        zid = z.get("id", "?")
        b = z.get("bounds") if isinstance(z.get("bounds"), dict) else {}
        # Phase 36: the zone's solid shapes, as the server checks them (route legs are swept against them below).
        for key, cap in (("obstacles", 4000), ("walls", 2000)):
            if key in z and not isinstance(z[key], list):
                c.err(f"zone '{zid}': {key} must be an array")
            elif len(z.get(key, [])) > cap:
                c.err(f"zone '{zid}': at most {cap} {key}")
        for o in z.get("obstacles", []) if isinstance(z.get("obstacles"), list) else []:
            if not (isinstance(o, dict) and finite_numbers(o, ("x", "z", "radius"))):
                c.err(f"zone '{zid}': each obstacle needs finite x, z and radius")
            elif not 0 < o["radius"] <= 100:
                c.err(f"zone '{zid}': obstacle radius must be (0, 100]")
        for w in z.get("walls", []) if isinstance(z.get("walls"), list) else []:
            if not (isinstance(w, dict) and finite_numbers(w, ("x", "z", "hx", "hz")) and ("yaw" not in w or finite_numbers(w, ("yaw",)))):
                c.err(f"zone '{zid}': each wall needs finite x, z, hx, hz (and yaw)")
            elif not (0 < w["hx"] <= 500 and 0 < w["hz"] <= 500):
                c.err(f"zone '{zid}': wall half extents must be (0, 500]")
        for i, sp in enumerate(z.get("spawns", []) if isinstance(z.get("spawns"), list) else []):
            sp = c.obj(sp, f"zone '{zid}'.spawns[{i}]")
            mob = c.string(sp, "mob", f"zone '{zid}'.spawns[{i}]")
            if mob not in mob_ids:
                c.err(f"zone '{zid}': spawn references unknown mob '{mob}'")
            # Phase 35: a patrol walks a stretch of one of the zone's roads, back and forth. Checked before a dungeon
            # room spawn moves on, so a patrol given to one is caught too.
            # Phase 36: or it walks a route of waypoints, round a loop or back and forth, resting at every stop if it lingers.
            if "patrol" in sp:
                pt = sp["patrol"]
                roads = z.get("roads") if isinstance(z.get("roads"), list) else []
                if isinstance(pt, dict) and "route" in pt:
                    route = pt["route"]
                    if "road" in pt:
                        c.err(f"zone '{zid}': a patrol follows a road or a route, not both")
                    if not isinstance(route, list) or not all(
                            isinstance(q, list) and len(q) == 2 and all(isinstance(v, (int, float)) and not isinstance(v, bool) for v in q)
                            for q in route):
                        c.err(f"zone '{zid}': route of '{mob}' must be an array of [x, z] points")
                    elif not 2 <= len(route) <= 24:
                        c.err(f"zone '{zid}': route of '{mob}' needs 2..24 points")
                    else:
                        if pt.get("loop") is True and len(route) < 3:
                            c.err(f"zone '{zid}': route of '{mob}' needs 3 or more points to loop")
                        outside = [n for n, (qx, qz) in enumerate(route)
                                   if b and not (b.get("min_x", 0) <= qx <= b.get("max_x", 0) and b.get("min_z", 0) <= qz <= b.get("max_z", 0))]
                        if outside:
                            c.err(f"zone '{zid}': route of '{mob}' point {outside[0]} is outside bounds")
                        else:  # every leg (and a loop's closing one) open ground for a mob's body, as the server checks
                            legs = list(zip(route, route[1:] + (route[:1] if pt.get("loop") is True else [])))
                            for n, ((ax, az), (bx, bz)) in enumerate(legs):
                                if not route_leg_clear(z, ax, az, bx, bz):
                                    c.err(f"zone '{zid}': route of '{mob}' crosses a wall or an obstacle after point {n}")
                                    break
                    for k in ("loop", "linger"):
                        if k in pt and not isinstance(pt[k], bool):
                            c.err(f"zone '{zid}': patrol '{k}' of '{mob}' must be true or false")
                    if "tasks" in pt:
                        check_route_tasks(c, zid, z, mob, sp, pt, mobs, bark_lists)
                elif isinstance(pt, dict) and any(k in pt for k in ("loop", "linger")):
                    c.err(f"zone '{zid}': spawn for '{mob}' sets loop or linger with no route")
                elif isinstance(pt, dict) and "tasks" in pt:  # Phase 54
                    c.err(f"zone '{zid}': patrol of '{mob}' has tasks but no route (a task goes with a route's waypoint)")
                elif not isinstance(pt, dict) or not all(type(pt.get(k)) is int for k in ("road", "from", "to")):
                    c.err(f"zone '{zid}': patrol of '{mob}' must be {{road, from, to}} (whole numbers) or {{route, loop, linger}}")
                elif not 0 <= pt["road"] < len(roads):
                    c.err(f"zone '{zid}': patrol of '{mob}' names road {pt['road']}, which the zone does not have")
                elif not isinstance(road := roads[pt["road"]], dict) or not isinstance(road.get("points"), list):
                    c.err(f"zone '{zid}': patrol of '{mob}' names road {pt['road']}, which has no points")
                elif not 0 <= pt["from"] < pt["to"] < len(road["points"]):
                    c.err(f"zone '{zid}': patrol of '{mob}' needs 0 <= from < to < the road's point count")
                if z.get("kind") == "dungeon" or "room" in sp:
                    c.err(f"zone '{zid}': patrol of '{mob}' is outdoors only (dungeons have no roads)")
                if sp.get("count", 1) > 4:
                    c.err(f"zone '{zid}': patrol of '{mob}' is at most 4 strong")
            if "hours" in sp and sp["hours"] not in ("any", "day", "night"):  # Phase 36: out by day, by night, or always
                c.err(f"zone '{zid}': spawn for '{mob}': hours must be any, day or night")
            # Phase 39: a camp sleeps round its fire (as content_world.cpp): outdoors, no patrol, out at every hour, at
            # most eight, every seat (camp_seat there) open ground for a body inside the zone.
            if "camp" in sp and not isinstance(sp["camp"], bool):
                c.err(f"zone '{zid}': spawn for '{mob}': camp must be true or false")
            elif sp.get("camp") is True:
                wc = f"zone '{zid}': camp of '{mob}'"
                if z.get("kind") == "dungeon" or "room" in sp:
                    c.err(f"{wc} is outdoors only")
                if "patrol" in sp:
                    c.err(f"{wc} stays at its fire (no patrol)")
                if sp.get("hours", "any") != "any":
                    c.err(f"{wc} is out at every hour (hours any)")
                n = sp.get("count", 1)
                if isinstance(n, int) and not isinstance(n, bool) and n > 8:
                    c.err(f"{wc} sleeps at most 8 round its fire")
                elif isinstance(n, int) and not isinstance(n, bool) and n >= 1 and finite_numbers(sp, ("x", "z")):
                    for i in range(n):
                        sx, sz = camp_seat(sp["x"], sp["z"], i, n, seat_radius)
                        if not (b and b.get("min_x", 0) <= sx <= b.get("max_x", 0) and b.get("min_z", 0) <= sz <= b.get("max_z", 0)) or \
                                not route_leg_clear(z, sx, sz, sx, sz):
                            c.err(f"{wc} seat {i} is outside the zone or inside a wall or obstacle")
                            break
            if "room" in sp:  # placed in a dungeon room (world_check validates the room)
                if not 1 <= sp.get("count", 1) <= 20:
                    c.err(f"zone '{zid}': spawn count for '{mob}' must be 1..20")
                continue
            x, zz = c.number(sp, "x", f"zone '{zid}'.spawns[{i}]"), c.number(sp, "z", f"zone '{zid}'.spawns[{i}]")
            if b and not (b.get("min_x", 0) <= x <= b.get("max_x", 0) and b.get("min_z", 0) <= zz <= b.get("max_z", 0)):
                c.err(f"zone '{zid}': spawn for '{mob}' is outside bounds")
            if not 1 <= sp.get("count", 1) <= 20:
                c.err(f"zone '{zid}': spawn count for '{mob}' must be 1..20")


PATROL_BODY = 0.5  # server content_world.cpp kPatrolBody


def finite_numbers(d: dict, keys: tuple[str, ...]) -> bool:
    """Every key holds a number the server's parser takes (content_parser.hpp Parser::num): not a bool, finite, and
    at most 1e9 in size (an integer too big for a float, 10**400, overflows and is as wild as infinity)."""
    try:
        return all(isinstance(d.get(k), (int, float)) and not isinstance(d.get(k), bool) and math.isfinite(d[k]) and abs(d[k]) <= 1e9
                   for k in keys)
    except OverflowError:
        return False


def camp_seat(x: float, z: float, i: int, n: int, seat_radius: float) -> tuple[float, float]:
    """Phase 39: where seat i of a camp of n sleeps (content.hpp camp_seat): seat_radius out from its fire at (x, z),
    evenly spaced, seat 0 due east (+x), counted round toward +z. Single-precision, as the server reckons it."""
    a = 6.28318530718 * i / max(n, 1)
    return x + math.cos(a) * seat_radius, z + math.sin(a) * seat_radius


def _finite(v) -> bool:
    if not isinstance(v, (int, float)) or isinstance(v, bool):
        return False
    try:
        return math.isfinite(v)
    except OverflowError:  # (an int too large for a float)
        return False


def check_route_tasks(c: Checker, zid: str, z: dict, mob: str, sp: dict, pt: dict, mobs: list, bark_lists: dict) -> None:
    """Phase 54: a task at each waypoint of a lingering route (mirrors content_world.cpp): null, or {face: [x, z], work,
    hold?, say?, then?}, of one townsperson who holds one of its own loads (or none) at each and takes up one (or none)
    after, faces something solid within reach and says its own chores."""
    wp = f"zone '{zid}': route of '{mob}' "
    tasks, route = pt["tasks"], pt.get("route")
    if not isinstance(tasks, list) or not isinstance(route, list):
        c.err(wp + "tasks must be an array, one task (or null) for each waypoint")
        return
    if len(tasks) != len(route):
        c.err(wp + f"needs one task (or null) for each of its {len(route)} points")
    if pt.get("linger") is not True:
        c.err(wp + "has tasks: it must linger at its points")
    if sp.get("count", 1) != 1:
        c.err(wp + "has tasks: it is walked by one alone")
    md = next((m for m in mobs if isinstance(m, dict) and m.get("id") == mob), {})
    loads = md.get("loads") if isinstance(md.get("loads"), list) else []
    if not loads or md.get("keeps_load") is True:
        c.err(wp + "has tasks: its mob must carry loads about (and not keep one)")
    barks = md.get("barks")
    has = (bark_lists.get(barks) if isinstance(barks, str) else None) or set()  # (a broken reference is told elsewhere)
    for i, (t, q) in enumerate(zip(tasks, route)):
        if t is None:
            continue
        wt = wp + f"task {i} "
        if not isinstance(t, dict):
            c.err(wt + "must be null or {face, work, hold, say, then}")
            continue
        for k in t:
            if k not in ("face", "work", "hold", "say", "then", "_comment"):
                c.err(wt + f"unknown key '{k}'")
        face = t.get("face")
        if not (isinstance(face, list) and len(face) == 2 and all(_finite(v) for v in face)):
            c.err(wt + "face must be [x, z]")
        elif isinstance(q, list) and len(q) == 2 and all(_finite(v) for v in q):
            # (Huge numbers are far from anything, and would overflow the subtraction's float.)
            if any(abs(v) > 1e9 for v in face + q) or not 0.3 <= math.hypot(face[0] - q[0], face[1] - q[1]) <= 3.0:
                c.err(wt + "must face something 0.3..3 m from its point")
            elif route_leg_clear(z, face[0], face[1], face[0], face[1], 0.3):
                c.err(wt + "faces nothing solid (a wall or an obstacle within 0.3 m of where it looks)")
        if not (_finite(t.get("work")) and 1 <= t["work"] <= 60):
            c.err(wt + "work must be 1..60 seconds")
        if t.get("hold", "") not in loads + [""]:
            c.err(wt + f"holds '{t.get('hold')}', which is not one of '{mob}''s loads")
        if t.get("then", "") not in loads + [""]:
            c.err(wt + f"then carries '{t.get('then')}', which is not one of '{mob}''s loads")
        if "say" in t and (not isinstance(t["say"], str) or (t["say"] != "" and f"chores.{t['say']}" not in has)):  # ("" = says nothing)
            c.err(wt + f"says '{t.get('say')}', which its barks have no chores list for")


def route_leg_clear(z: dict, ax: float, az: float, bx: float, bz: float, body: float = PATROL_BODY) -> bool:
    """Phase 36: CollisionMap::sweep_clear over the zone's own obstacles and walls (scene exports merged): a body of
    `body` metres walking from a to b touches none of them."""
    finite = finite_numbers  # (a shape with a wild number is skipped here: the zone's geometry check reports it)
    for o in z.get("obstacles", []) if isinstance(z.get("obstacles"), list) else []:
        if not (isinstance(o, dict) and finite(o, ("x", "z", "radius"))):
            continue
        reach = max(o["radius"] + body - 0.001, 0.0)
        if route_check.line_distance(o["x"], o["z"], [(ax, az), (bx, bz)]) < reach:
            return False
    reach = max(body - 0.001, 0.0)
    for w in z.get("walls", []) if isinstance(z.get("walls"), list) else []:
        if not (isinstance(w, dict) and finite(w, ("x", "z", "hx", "hz"))):
            continue
        yaw = w["yaw"] if finite(w, ("yaw",)) else 0.0
        cs, sn = math.cos(yaw), math.sin(yaw)

        def local(x: float, zz: float) -> tuple[float, float]:
            dx, dz = x - w["x"], zz - w["z"]
            return dx * cs - dz * sn, dx * sn + dz * cs
        (lax, laz), (lbx, lbz) = local(ax, az), local(bx, bz)
        if route_check._box_distance(lax, laz, lbx, lbz, w["hx"], w["hz"]) < reach:
            return False
    return True


# Phase 67: a model with no scene is drawn as a plain capsule or box. That is a stand-in for a file that
# fails to load, never the look of a creature the world has.
BARE_MODEL = "model '{}' has no scene, so it would be drawn as a bare shape"


def bare_models(models_doc) -> set:
    """The ids of the models that have no scene of their own."""
    rows = models_doc.get("models", []) if isinstance(models_doc, dict) else []
    return {m["id"] for m in rows if isinstance(m, dict) and isinstance(m.get("id"), str) and not m.get("scene")}


def castless_models(models_doc) -> set:
    """The ids of the models that move but have no clip for casting. A mob that casts, or marks the ground before it
    strikes, would stand there idle until the blow fell."""
    def rows(key: str) -> list:
        v = models_doc.get(key) if isinstance(models_doc, dict) else None
        return v if isinstance(v, list) else []  # (validate_visuals reports what is malformed)
    maps = {m["id"]: m.get("clips") for m in rows("animation_maps") if isinstance(m, dict) and isinstance(m.get("id"), str)}
    out = set()
    for m in rows("models"):
        if isinstance(m, dict) and isinstance(m.get("id"), str) and isinstance(m.get("animations"), str):
            clips = maps.get(m["animations"])
            if isinstance(clips, dict) and "cast" not in clips:
                out.add(m["id"])
    return out


def validate_pets(c: Checker, content_dir: Path) -> set:
    """Phase 4: pet templates (content/pets.json). Returns the pet ids."""
    pets = c.list_of(load(content_dir / "pets.json", c), "pets", "pets.json")
    ids = c.ids(pets, "pet")
    models_doc = load(content_dir / "models.json", c)
    model_ids = {m.get("id") for m in (models_doc.get("models", []) if isinstance(models_doc, dict) else []) if isinstance(m, dict)}
    bare = bare_models(models_doc)
    for pt in pets:
        w = f"pet '{pt.get('id')}'"
        if pt.get("variant") not in PET_VARIANTS:
            c.err(f"{w}: variant must be one of {sorted(PET_VARIANTS)}")
        if pt.get("model") not in model_ids:
            c.err(f"{w}: unknown model '{pt.get('model')}'")
        elif pt.get("model") in bare:
            c.err(f"{w}: {BARE_MODEL.format(pt.get('model'))}")
        if len(pt.get("name", "")) > 24:
            c.err(f"{w}: name must be 1..24 chars")
        for k, lo, hi in (("scale", 0.1, 10), ("hp_mult", 1e-6, 100), ("damage_mult", 1e-6, 100), ("attack_delay", 0.5, 10),
                          ("run_speed", 1e-6, 20), ("threat_mult", 1e-6, 100), ("damage_shield_per_level", 0, 20)):
            if k in pt:
                v = c.number(pt, k, w)
                if not lo <= v <= hi:
                    c.err(f"{w}: {k} must be {lo:g}..{hi:g}")
        if "body" in pt and not (isinstance(pt["body"], str) and ID_RE.match(pt["body"])):
            c.err(f"{w}: body must be 1-32 chars of [a-z0-9_]")
        rs = pt.get("resists", {})
        for k, v in (rs.items() if isinstance(rs, dict) else []):
            if k not in RESISTS - {"none"} or not isinstance(v, int) or not 0 <= v <= 1000:
                c.err(f"{w}: resists must map magic/fire/cold/poison/disease to 0..1000")
    return ids


def validate_spells(c: Checker, content_dir: Path, rules: dict, classes: list[dict], zones: list[dict], spells: list[dict],
                    items: list[dict], loot: list[dict], max_level: int) -> None:
    """Phase 3: spell rules, trainers, scroll reachability, starter spells, and level-band coverage."""
    sr = rules.get("spells") if isinstance(rules.get("spells"), dict) else {}
    gems = sr.get("gem_unlock_levels")
    if not isinstance(gems, list) or not 1 <= len(gems) <= 8 or not all(isinstance(g, int) and not isinstance(g, bool) for g in gems):
        c.err("rules.spells.gem_unlock_levels needs 1..8 integer entries")
    elif any(not 1 <= g <= max_level for g in gems) or any(b < a for a, b in zip(gems, gems[1:])):
        c.err("rules.spells.gem_unlock_levels must be non-decreasing levels within 1..max_level")
    zone_by_id = {z.get("id"): z for z in zones}
    item_by_id = {it.get("id"): it for it in items}
    npcs = c.list_of(load(content_dir / "npcs.json", c), "npcs", "npcs.json")
    c.ids(npcs, "npc")
    class_ids = {cl.get("id") for cl in classes}
    spell_by_id = {s.get("id"): s for s in spells}
    fx_doc = load(content_dir / "item_effects.json", c)  # Phase 50: what a mount for sale should look like
    fx_list = fx_doc.get("effects") if isinstance(fx_doc, dict) else None
    mount_fx = {e["id"]: e for e in (fx_list if isinstance(fx_list, list) else []) if isinstance(e, dict) and isinstance(e.get("id"), str)}
    standing = placed_npcs(npcs, zones)
    check_elbow_room(c, list(standing.values()))
    economy = rules.get("economy") if isinstance(rules.get("economy"), dict) else {}
    npc_range = float(economy["npc_range"]) if isinstance(economy.get("npc_range"), (int, float)) else 12.0
    for n in npcs:
        w = f"npc '{n.get('id')}'"
        if n.get("role") not in NPC_ROLES:
            c.err(f"{w}: role must be trainer, lockbox, vendor, banker, auctioneer, teleporter, ferry, binder, recruiter, herald, delver, barber, steward, deedkeeper, questgiver, station, or mount")
        z = zone_by_id.get(n.get("zone"))
        if n.get("role") != "mount" and ("offers" in n or "keeper" in n):
            c.err(f"{w}: only a mount for sale names what it offers and its keeper")
        if n.get("role") == "station":  # tools/craft_check.py
            continue
        if n.get("role") == "mount":
            check_rail_mount(c, w, n, standing, item_by_id, zone_by_id, mount_fx, npc_range)
            continue
        if n.get("role") in ("teleporter", "ferry", "binder", "questgiver", "delver", "deedkeeper"):  # travel and quests: tools/world_check.py
            at = standing.get(n["id"], n) if isinstance(n.get("id"), str) else n  # (a scene's marker goes before npcs.json)
            z = zone_by_id.get(at.get("zone"))
            if z is None:
                c.err(f"{w}: unknown zone '{at.get('zone')}'")
            elif n.get("role") in ("delver", "deedkeeper") and not inside(z, at):
                c.err(f"{w}: position is outside the zone")
            if n.get("classes") or n.get("sells") or n.get("stock"):
                c.err(f"{w}: travel NPCs teach and sell nothing")
            continue
        if n.get("role") in ("vendor", "banker", "auctioneer", "recruiter", "herald", "barber", "steward"):
            at = standing.get(n["id"], n) if isinstance(n.get("id"), str) else n  # (a scene's marker goes before npcs.json)
            z = zone_by_id.get(at.get("zone"))
            if z is None:
                c.err(f"{w}: unknown zone '{at.get('zone')}'")
            else:
                if not inside(z, at):
                    c.err(f"{w}: position is outside the zone")
            if n.get("classes") or n.get("sells"):
                c.err(f"{w}: vendors list their goods in 'stock'; bankers, auctioneers, recruiters, heralds, barbers and stewards sell nothing")
            continue
        if n.get("role") == "lockbox":
            ll = n.get("lock_level")
            if not isinstance(ll, int) or isinstance(ll, bool) or not 1 <= ll <= 255:
                c.err(f"{w}: a lockbox needs a lock_level of 1..255")
            if n.get("classes") or n.get("sells"):
                c.err(f"{w}: a lockbox teaches and sells nothing")
            if z is None:
                c.err(f"{w}: unknown zone '{n.get('zone')}'")
            continue
        if z is None:
            c.err(f"{w}: unknown zone '{n.get('zone')}'")
        else:
            b = z.get("bounds", {})
            if not (b.get("min_x", 0) <= n.get("x", 0) <= b.get("max_x", 0) and b.get("min_z", 0) <= n.get("z", 0) <= b.get("max_z", 0)):
                c.err(f"{w}: position is outside the zone")
        teaches = c.str_list(n, "classes", w)
        if not teaches:
            c.err(f"{w}: a trainer needs at least one class")
        for cl in teaches:
            if cl not in class_ids:
                c.err(f"{w}: unknown class '{cl}'")
        n["_sells"] = c.str_list(n, "sells", w) if "sells" in n else []
        for iid in n["_sells"]:
            it = item_by_id.get(iid)
            if it is None:
                c.err(f"{w}: sells unknown item '{iid}'")
            elif it.get("kind") == "scroll" and spell_by_id.get(it.get("spell"), {}).get("class") not in teaches:
                c.err(f"{w}: sells '{iid}' to a class it does not teach")
    scrolls_of: dict[str, list[str]] = {}
    for it in items:
        if it.get("kind") == "scroll":
            scrolls_of.setdefault(it.get("spell"), []).append(it.get("id"))
    sold = {(iid, cl) for n in npcs if n.get("zone") in zone_by_id for iid in n.get("_sells", []) for cl in n.get("classes", [])
            if isinstance(cl, str)}
    # Only tables that can award items count: used by a mob some zone spawns, with max_drops > 0,
    # and only drops whose chance is a valid positive number (bad ones were reported above).
    mobs = load(content_dir / "mobs.json", c)
    mob_loot = {m.get("id"): m.get("loot") for m in (mobs.get("mobs", []) if isinstance(mobs, dict) else []) if isinstance(m, dict)}
    live_tables = {mob_loot.get(sp.get("mob")) for z in zones for sp in (z.get("spawns") or []) if isinstance(sp, dict)}
    dropped = set()
    for t in loot:
        md = t.get("max_drops")
        if t.get("id") not in live_tables or not isinstance(md, int) or isinstance(md, bool) or md <= 0:
            continue
        for d in t.get("drops", []) if isinstance(t.get("drops"), list) else []:
            ch = d.get("chance") if isinstance(d, dict) else None
            if isinstance(ch, (int, float)) and not isinstance(ch, bool) and 0 < ch <= 1:
                dropped.add(d.get("item"))
        for pool in t.get("pools", []) if isinstance(t.get("pools"), list) else []:
            ch = pool.get("chance", 1.0) if isinstance(pool, dict) else None
            if isinstance(ch, (int, float)) and not isinstance(ch, bool) and 0 < ch <= 1:
                for e in pool.get("entries", []) if isinstance(pool.get("entries"), list) else []:
                    if isinstance(e, dict) and e.get("item"):
                        dropped.add(e.get("item"))
    for cl in classes:
        cl["_starters"] = c.str_list(cl, "starter_spells", f"class '{cl.get('id')}'") if "starter_spells" in cl else []
    starters = {cl.get("id"): cl["_starters"] for cl in classes}
    for s in spells:
        sid, cls = s.get("id"), s.get("class")
        reachable = sid in starters.get(cls, []) or any((sc, cls) in sold or sc in dropped for sc in scrolls_of.get(sid, []))
        if not reachable:
            c.err(f"spell '{sid}': not reachable (no starter grant, trainer, or loot drop teaches it)")
    level1_gems = sum(1 for g in gems if g == 1) if isinstance(gems, list) else 0
    book = sr.get("spellbook_size", 120)
    for cl in classes:
        cid = cl.get("id")
        distinct = set(cl["_starters"])
        if len(distinct) > level1_gems:
            c.err(f"class '{cid}': more starter spells than gems open at level 1")
        if isinstance(book, int) and len(distinct) > book:
            c.err(f"class '{cid}': starter spells do not fit the spellbook")
        for sid in cl["_starters"]:
            sp = spell_by_id.get(sid)
            if sp is None:
                c.err(f"class '{cid}': unknown starter spell '{sid}'")
            elif sp.get("class") != cid or sp.get("level") != 1:
                c.err(f"class '{cid}': starter spell '{sid}' must be its own level-1 spell")
    # Every class with any abilities or spells has some in each level band.
    abilities = c.list_of(load(content_dir / "abilities.json", c), "abilities", "abilities.json")
    for cl in classes:
        cid = cl.get("id")
        levels = [a.get("level", 0) for a in abilities + spells if a.get("class") == cid]
        if not levels:
            continue
        for lo, hi in LEVEL_BANDS:
            if lo <= max_level and not any(lo <= l <= hi for l in levels):
                c.err(f"class '{cid}': no abilities in levels {lo}-{hi}")


def _tray(c: Checker, n: dict, w: str) -> tuple[list, int]:
    """Phase 46: a hawker's tray: (its wares, how many lines of them it shows a day)."""
    if "tray" not in n:
        return [], 0
    tray = n["tray"]
    if not isinstance(tray, dict) or not isinstance(tray.get("wares"), list):
        c.err(f"{w}: tray must be an object with 'lines' and 'wares'")
        return [], 0
    wares, lines = tray["wares"], tray.get("lines")
    if isinstance(lines, bool) or not isinstance(lines, int) or not 1 <= lines <= 16 or not lines <= len(wares) <= 64:
        c.err(f"{w}: a tray shows 1..16 lines of its wares, of which there are at least that many and at most 64")
        return wares, 0
    return wares, lines


def check_walkers(c: Checker, npcs: list[dict], mobs: list[dict], zones: list[dict]) -> None:
    """Phase 46: an NPC that `walks` is that townsperson, of whom its zone has exactly one (mirrors content.cpp)."""
    mob_by_id = {m.get("id"): m for m in mobs if isinstance(m, dict) and isinstance(m.get("id"), str)}
    spawns = {z.get("id"): [s for s in z.get("spawns") or [] if isinstance(s, dict)] for z in zones if isinstance(z, dict)}
    # A scene's placement decides which zone an NPC is in, as on the server.
    placed = {p.get("id"): z.get("id") for z in zones if isinstance(z, dict) for p in z.get("_npc_placements", [])}
    taken: set[tuple] = set()
    for n in npcs:
        if not isinstance(n, dict) or "walks" not in n:
            continue
        w, walks = f"npc '{n.get('id')}'", n["walks"]
        if not isinstance(walks, str) or not walks:
            c.err(f"{w}: walks must be the id of a townsperson (mobs.json)")
            continue
        if n.get("role") not in ("vendor", "questgiver"):
            c.err(f"{w}: only vendors and quest givers walk a townsperson's rounds")
        m = mob_by_id.get(walks)
        if m is None:
            c.err(f"{w}: walks as unknown mob '{walks}'")
            continue
        if m.get("civilian") is not True:
            c.err(f"{w}: walks as '{walks}', which is not a townsperson (civilian)")
        elif m.get("name") != n.get("name"):
            c.err(f"{w}: must have the name of '{walks}', the townsperson it is")
        zone = placed.get(n.get("id"), n.get("zone"))
        zone = zone if isinstance(zone, str) else None
        # (A dungeon's `room: "all"` is one spawn in every room.)
        counts = [0 if s.get("room") == "all" else s.get("count", 1) for s in spawns.get(zone, []) if s.get("mob") == walks]
        if counts != [1]:
            c.err(f"{w}: its zone must have exactly one '{walks}'")
        if (zone, walks) in taken:
            c.err(f"{w}: '{walks}' is already another NPC of its zone")
        taken.add((zone, walks))


RAIL_AHEAD = 1.75  # tools/gen_world.py


def inside(zone: dict, at: dict) -> bool:
    b = zone.get("bounds", {})
    if any(isinstance(v, bool) or not isinstance(v, (int, float)) for v in (at.get("x", 0), at.get("z", 0))):
        return False
    return b.get("min_x", 0) <= at.get("x", 0) <= b.get("max_x", 0) and b.get("min_z", 0) <= at.get("z", 0) <= b.get("max_z", 0)


def check_elbow_room(c: Checker, people: list[dict]) -> None:
    """Phase 83: nobody stands in somebody else (a hall-steward stood in each city's muster-master from Phase 77 on)."""
    stood = [n for n in people if n.get("role") != "station" and not n.get("walks") and finite_numbers(n, ("x", "z"))]
    for i, a in enumerate(stood):
        for b in stood[i + 1:]:
            if a.get("zone") == b.get("zone") and math.hypot(a["x"] - b["x"], a["z"] - b["z"]) < 1.0:
                c.err(f"npc '{b['id']}' stands in '{a['id']}'")


def patrol_way(z: dict, sp: dict) -> list[tuple[float, float]]:
    """The points a patrol walks between (its stretch of a road, or its own route); none for whoever keeps their place, or for a
    patrol that is wrong (reported where it is checked)."""
    pt = sp.get("patrol")
    if not isinstance(pt, dict):
        return []
    way = pt.get("route")
    road, first, last = pt.get("road"), pt.get("from"), pt.get("to")
    roads = z.get("roads")
    if way is None and isinstance(roads, list) and all(type(v) is int and v >= 0 for v in (road, first, last)) and road < len(roads) and isinstance(roads[road], dict):
        pts = roads[road].get("points")
        way = pts[first:last + 1] if isinstance(pts, list) else None
    if not isinstance(way, list) or not all(isinstance(p, list) and len(p) == 2 and finite_numbers({"x": p[0], "z": p[1]}, ("x", "z")) for p in way):
        return []
    if pt.get("loop") is True:
        way = [*way, *way[:1]]
    return [(p[0], p[1]) for p in way] if len(way) > 1 else []


def camp_errand_reach(social: object) -> float:
    """The furthest from its fire that a camp's member walks on an errand (Phase 41); 0 if it is wrong (social_check reports it)."""
    camp = social.get("camp") if isinstance(social, dict) else None
    span = camp.get("errand_distance") if isinstance(camp, dict) else None
    return float(span[1]) if isinstance(span, list) and len(span) == 2 and finite_numbers({"to": span[1]}, ("to",)) else 0.0


def check_arrivals(c: Checker, travel: list, zones: list, mobs: dict, errand_reach: float = 0.0) -> None:
    """Phase 83: whoever arrives at a travel point is not set upon before they can look about (a wolf's place lay by the
    Frostveil Ring): no spot of a creature that attacks on sight reaches it, nor its patrol's way, nor (Phase 84) a camp's
    errand-goer, nor the rare one that may stand there instead."""
    zone_by_id = {z["id"]: z for z in zones if isinstance(z, dict) and isinstance(z.get("id"), str)}
    for t in travel:
        z = zone_by_id.get(t["zone"]) if isinstance(t, dict) and isinstance(t.get("zone"), str) else None
        if z is None or not finite_numbers(t, ("x", "z")):
            continue
        for sp in z.get("spawns") or []:
            if not isinstance(sp, dict) or not isinstance(sp.get("mob"), str) or not finite_numbers(sp, ("x", "z")):
                continue
            for mob in dict.fromkeys(v for v in (sp["mob"], sp.get("rare")) if isinstance(v, str)):
                m = mobs.get(mob)
                if not isinstance(m, dict) or m.get("guard") or m.get("civilian") or m.get("practice") or not finite_numbers(m, ("aggro_radius",)):
                    continue
                # A patrol keeps to its way; any other has its home somewhere in the spot, and strays from there. One of a camp
                # walks out from the fire, as long as somebody else stays by it.
                way = patrol_way(z, sp)
                strays = 0.0 if way else sum(d[k] for d, k in ((sp, "radius"), (m, "wander_radius")) if finite_numbers(d, (k,)))
                if sp.get("camp") is True and finite_numbers(sp, ("count",)) and sp["count"] > 1:
                    strays = max(strays, errand_reach)
                if m["aggro_radius"] > 0 and line_distance(t["x"], t["z"], way or [(sp["x"], sp["z"])] * 2) < strays + m["aggro_radius"]:
                    c.err(f"zone '{z['id']}': '{mob}' at {sp['x']}, {sp['z']} would set upon whoever arrives at '{t.get('id')}'")


def placed_npcs(npcs: list, zones: list) -> dict[str, dict]:
    """Each NPC by id, where the server stands it: a zone scene's marker overrides npcs.json (content_world.cpp finalize_world),
    and a yaw left out is 0 (content.cpp)."""
    out = {n["id"]: {"yaw": 0.0, **n} for n in npcs if isinstance(n, dict) and isinstance(n.get("id"), str)}  # (yaw 0 unless given, as the server reads it)
    for z in zones:
        for p in z.get("_npc_placements", []) if isinstance(z, dict) else []:
            if isinstance(p, dict) and isinstance(p.get("id"), str) and p["id"] in out:
                out[p["id"]] = {**out[p["id"]], "zone": z.get("id"), "x": p.get("x"), "z": p.get("z"), "yaw": p.get("yaw", 0.0)}  # (yaw 0 unless given, as the server reads it)
    return out


def check_rail_mount(c: Checker, w: str, n: dict, standing: dict[str, dict], item_by_id: dict, zone_by_id: dict, effects: dict, npc_range: float) -> None:
    """Phase 50: a mount for sale at the rail (mirrors content.cpp validate_npcs): it looks like what its item calls, its
    keeper sells that item and stands near enough to trade with someone beside it, and the rail of a pen is in front of it."""
    n = standing.get(n["id"], n) if isinstance(n.get("id"), str) else n
    if n.get("zone") not in zone_by_id:
        c.err(f"{w}: unknown zone '{n.get('zone')}'")
        return
    if any(n.get(k) for k in ("classes", "sells", "stock", "travel")):
        c.err(f"{w}: a mount teaches, sells and offers travel to nothing")
    if not all(isinstance(n.get(k), str) for k in ("offers", "keeper", "model")):
        c.err(f"{w}: a mount for sale needs text for its offers, keeper and model")
        return
    it = item_by_id.get(n["offers"]) or {}
    click = it.get("click") if isinstance(it.get("click"), dict) else {}
    fx = effects.get(click.get("effect")) if it.get("kind") == "mount" and isinstance(click.get("effect"), str) else None
    calls = fx.get("effects") if isinstance(fx, dict) and isinstance(fx.get("effects"), list) else []
    if fx is None:
        c.err(f"{w}: offers '{n.get('offers')}', which is not a mount's item")
    elif any(m != n["model"] for m in [e.get("model") for e in calls if isinstance(e, dict) and e.get("type") == "mount"] or [None]):
        c.err(f"{w}: must have the model of the mount '{n.get('offers')}' calls")
    keeper = standing.get(n["keeper"])
    if keeper is None or keeper.get("role") != "vendor" or keeper.get("zone") != n.get("zone") or keeper.get("walks"):
        c.err(f"{w}: its keeper '{n.get('keeper')}' must be a vendor who stands in its zone")
        return
    stock = keeper.get("stock") if isinstance(keeper.get("stock"), list) else []
    if n["offers"] not in [s.get("item") for s in stock if isinstance(s, dict)]:
        c.err(f"{w}: its keeper '{n.get('keeper')}' does not sell '{n.get('offers')}'")
    if not all(finite_numbers(o, ("x", "z", "yaw")) for o in (n, keeper)):
        c.err(f"{w}: it and its keeper need numbers for x, z and yaw")
        return
    if math.hypot(n["x"] - keeper["x"], n["z"] - keeper["z"]) > npc_range - 1.0:
        c.err(f"{w}: its keeper '{n.get('keeper')}' stands too far away to trade with someone beside it")
    # The pen is solid: its box (world_props.py mount_pen), in the zone's exported scene, with this mount in it and the rail
    # RAIL_AHEAD in front of it.
    from world_props import PROPS
    _, sx, sz, _, back, _ = PROPS["mount_pen"]["collision"][0]
    # (The zone's walls, its scene export's merged in by world_check.load_zones, whatever that file is called.)
    walls = zone_by_id[n["zone"]].get("walls") if isinstance(zone_by_id[n["zone"]].get("walls"), list) else []
    s, co = math.sin(n["yaw"]), math.cos(n["yaw"])
    for wall in walls:
        wall = {"yaw": 0.0, **wall} if isinstance(wall, dict) else wall  # (yaw 0 unless given, as the server reads it)
        # (A wall's middle, in the mount's frame: along the rail, and back from it.)
        if not isinstance(wall, dict) or not finite_numbers(wall, ("x", "z", "hx", "hz", "yaw")):
            continue
        if abs(wall["hx"] * 2 - sx) > 0.05 or abs(wall["hz"] * 2 - sz) > 0.05:
            continue
        dx, dz = wall["x"] - n["x"], wall["z"] - n["z"]
        along, behind = dx * co - dz * s, dx * s + dz * co
        turned = math.cos(wall["yaw"] - n["yaw"])
        if abs(along) <= sx / 2 - 0.8 and abs(behind - (back - RAIL_AHEAD)) < 0.1 and turned > 0.99:
            return
    c.err(f"{w}: no pen's rail is in front of it (prop mount_pen in the zone's scene, where tools/gen_world.py pen_spot says)")


def check_mount_tack(c: Checker, items: list, fx_by_id: dict, models: list) -> None:
    """Phase 49: a mount shows how it was come by: one found or earned (its item has a `source`) wears fine tack, one sold
    by a stablemaster plain. So one model cannot be both."""
    tack = {m.get("id"): m["tack"] for m in models if isinstance(m, dict) and isinstance(m.get("id"), str) and isinstance(m.get("tack"), dict)}
    for it in items:
        if it.get("kind") != "mount" or not isinstance(it.get("click"), dict):
            continue
        fx = fx_by_id.get(it["click"].get("effect"))
        for e in fx.get("effects", []) if isinstance(fx, dict) and isinstance(fx.get("effects"), list) else []:
            model = e.get("model") if isinstance(e, dict) and e.get("type") == "mount" else None
            if not isinstance(model, str) or model not in tack:
                continue
            won = bool(it.get("source"))
            if (tack[model].get("fine") is True) != won:
                c.err(f"item '{it.get('id')}': a mount that is {'won' if won else 'bought'} wears {'fine' if won else 'plain'} tack (model '{model}')")


def validate_items(c: Checker, content_dir: Path, rules: dict, classes: list[dict], races: list[dict], items: list[dict], loot: list[dict],
                   max_level: int) -> None:
    """Phase 5: the item schema, item effects, loot pools, vendor stock, and starting kits (ids and references)."""
    fx_doc = load(content_dir / "item_effects.json", c)
    effects = c.list_of(fx_doc, "effects", "item_effects.json")
    models_doc = load(content_dir / "models.json", c)  # Phase 33: what a mount may be
    model_ids = {m.get("id") for m in (models_doc.get("models", []) if isinstance(models_doc, dict) else []) if isinstance(m, dict)}
    fx_ids = c.ids(effects, "item effect")
    fx_by_id = {e.get("id"): e for e in effects}
    for e in effects:
        w = f"item effect '{e.get('id')}'"
        if e.get("class") != "item":
            c.err(f"{w}: class must be 'item'")
        if e.get("resource", "none") != "none":
            c.err(f"{w}: item effects use resource 'none'")
        if e.get("level") != 1:
            c.err(f"{w}: level must be 1")
        if e.get("target") not in TARGETS - {"corpse"}:
            c.err(f"{w}: unknown or unsupported target '{e.get('target')}'")
        if e.get("resist", "none") not in RESISTS:
            c.err(f"{w}: unknown resist")
        if e.get("facing", False) is not False:  # Phase 21: only class abilities check facing
            c.err(f"{w}: 'facing' applies only to class abilities")
        if not isinstance(e.get("effects"), list) or not e["effects"]:
            c.err(f"{w}: effects must be a non-empty array")
        for k in ("cost", "cast_time"):
            if e.get(k, 0) != 0:
                c.err(f"{w}: item effects have no {k} (the item sets the cast time)")
        # The full ability and effect checks (types, parameters, polarity), as the server applies them.
        check_ability(c, e, w, False, {"item": {}}, set(), max_level, set(), {"items": {it.get("id"): it for it in items}, "pets": set(),
                                                                              "looks": set(), "models": model_ids})
    check_mount_tack(c, items, {k: v for k, v in fx_by_id.items() if isinstance(k, str)},
                     models_doc.get("models", []) if isinstance(models_doc, dict) and isinstance(models_doc.get("models"), list) else [])
    item_ids = {it.get("id") for it in items}
    class_ids = {cl.get("id") for cl in classes}
    race_ids = {r.get("id") for r in races}
    weapons_of = {cl.get("id"): set(cl.get("weapons", [])) for cl in classes}
    non_scroll = 0
    for it in items:
        w = f"item '{it.get('id')}'"
        kind = it.get("kind")
        if kind != "scroll":
            non_scroll += 1
        if kind not in ITEM_KINDS:
            c.err(f"{w}: unknown kind '{kind}'")
        if it.get("rarity", "common") not in RARITIES:
            c.err(f"{w}: rarity must be common, uncommon, rare, or epic")
        name = it.get("name")
        if not isinstance(name, str) or not 1 <= len(name) <= 48:
            c.err(f"{w}: name must be 1-48 bytes (UTF-8)")
        if len(it.get("description", "")) > 256:
            c.err(f"{w}: description must be at most 256 chars")
        slots = it.get("slots", [])
        if not isinstance(slots, list) or any(sl not in ITEM_SLOTS for sl in slots):
            c.err(f"{w}: unknown slot in {slots}")
            slots = []
        if (kind in WORN_KINDS) != bool(slots):
            c.err(f"{w}: weapons, armor, shields, jewelry and ammo (and only they) have slots")
        if kind == "armor" and it.get("armor") not in ARMOR_TYPES:
            c.err(f"{w}: armor needs an armor type")
        if kind in ("weapon", "shield") and it.get("weapon") not in WEAPON_TYPES:
            c.err(f"{w}: weapons and shields need a weapon type")
        if kind == "weapon":
            dmg, dly = it.get("damage"), it.get("delay")
            if not isinstance(dmg, int) or not 1 <= dmg <= 1000 or not isinstance(dly, (int, float)) or not 0.5 <= dly <= 10:
                c.err(f"{w}: weapons need damage 1..1000 and delay 0.5..10 s")
            if str(it.get("weapon", "")).startswith("2h") and "secondary" in slots:
                c.err(f"{w}: two-handed weapons cannot go in the secondary slot")
        if kind == "shield" and slots != ["secondary"]:
            c.err(f"{w}: shields go in the secondary slot only")
        stats = it.get("stats", {})
        if not isinstance(stats, dict) or any(k not in STAT_KEYS or not isinstance(v, int) or not -100 <= v <= 100 for k, v in stats.items()):
            c.err(f"{w}: stats must map str/sta/agi/dex/wis/int/cha to -100..100")
        res = it.get("resists", {})
        if not isinstance(res, dict) or any(k not in RESISTS - {"none"} for k in res):
            c.err(f"{w}: unknown resist in {res}")
        if not 0 <= it.get("haste", 0) <= 100:
            c.err(f"{w}: haste must be 0..100")
        for key in ("proc", "click"):
            ref = it.get(key)
            if ref is None:
                continue
            if not isinstance(ref, dict) or ref.get("effect") not in fx_ids:
                c.err(f"{w}: {key} names an unknown item effect")
            elif key == "proc" and (fx_by_id[ref["effect"]].get("target") not in ("enemy", "area") or not 0 < ref.get("rate", 0) <= 0.5):
                c.err(f"{w}: a proc is an enemy effect with a rate in (0, 0.5]")
        if kind == "consumable" and not it.get("click"):
            c.err(f"{w}: consumables need a click effect")
        if (kind == "bag") != bool(it.get("bag_slots")):
            c.err(f"{w}: bags (and only bags) have bag_slots")
        elif kind == "bag" and not 1 <= it["bag_slots"] <= 16:
            c.err(f"{w}: bag_slots must be 1..16")
        for cl in it.get("classes", []):
            if cl not in class_ids:
                c.err(f"{w}: unknown class '{cl}'")
        for r in it.get("races", []):
            if r not in race_ids:
                c.err(f"{w}: unknown race '{r}'")
        if not 0 <= it.get("req_level", 0) <= max_level:
            c.err(f"{w}: req_level must be 0..max_level")
        if it.get("visual") and kind not in WORN_KINDS:
            c.err(f"{w}: only worn items have a visual")
    by_id_all = {it.get("id"): it for it in items}
    need = (rules.get("content") or {}).get("min_items", 0)
    if isinstance(need, int) and non_scroll < need:
        c.err(f"items: {non_scroll} items besides spell scrolls, needs at least {need}")
    for t in loot:
        w = f"loot table '{t.get('id')}'"
        if isinstance(t.get("pools"), list) and len(t["pools"]) > 8:
            c.err(f"{w}: at most 8 pools")
        for pool in t.get("pools", []) if isinstance(t.get("pools"), list) else []:
            entries = pool.get("entries") if isinstance(pool, dict) else None
            if not isinstance(entries, list) or not entries:
                c.err(f"{w}: a pool needs entries")
                continue
            if not 1 <= pool.get("rolls", 1) <= 8 or not 0 <= pool.get("chance", 1.0) <= 1:
                c.err(f"{w}: pool rolls must be 1..8 and chance 0..1")
            for e in entries:
                if not isinstance(e, dict) or not isinstance(e.get("weight"), (int, float)) or e["weight"] <= 0:
                    c.err(f"{w}: pool entries need a positive weight")
                elif e.get("item") and e["item"] not in item_ids:
                    c.err(f"{w}: unknown item '{e['item']}'")
                elif e.get("item"):
                    mn, mx = e.get("min", 1), e.get("max", e.get("min", 1))
                    if not (isinstance(mn, int) and isinstance(mx, int) and 1 <= mn <= mx <= by_id_all[e["item"]].get("stack", 1)):
                        c.err(f"{w}: pool entry for '{e['item']}' needs 1 <= min <= max <= stack")
                elif e.get("item") and by_id_all.get(e["item"], {}).get("summoned"):
                    c.err(f"{w}: summoned item '{e['item']}' cannot drop")
    npcs = c.list_of(load(content_dir / "npcs.json", c), "npcs", "npcs.json")
    by_id = {it.get("id"): it for it in items if isinstance(it, dict) and isinstance(it.get("id"), str)}
    for n in npcs:
        if n.get("role") != "vendor":
            if n.get("stock"):
                c.err(f"npc '{n.get('id')}': only vendors have stock")
            if "tray" in n:
                c.err(f"npc '{n.get('id')}': only vendors carry a tray")
            continue
        w = f"npc '{n.get('id')}'"
        stock = n.get("stock", [] if "tray" in n else None)
        wares, shown = _tray(c, n, w)
        if not isinstance(stock, list) or not 1 <= len(stock) + shown <= 128:
            c.err(f"{w}: a vendor needs 1..128 stock lines")
            continue
        seen: set[str] = set()
        for line in stock + wares:
            ref = line.get("item") if isinstance(line, dict) else None
            it = by_id.get(ref) if isinstance(ref, str) else None  # a non-string id is unknown, not a crash
            if it is None:
                c.err(f"{w}: stocks unknown item '{line}'")
                continue
            if it.get("summoned") or not it.get("value"):
                c.err(f"{w}: cannot stock '{it.get('id')}' (summoned or worthless)")
            if it["id"] in seen:
                c.err(f"{w}: stocks '{it['id']}' twice")
            seen.add(it["id"])
            count = line.get("count", -1)
            if isinstance(count, bool) or not isinstance(count, int) or not (count == -1 or 1 <= count <= 1000):
                c.err(f"{w}: stock count for '{it.get('id')}' must be -1 (unlimited) or 1..1000")
            elif count > 0 and not (isinstance(line.get("restock"), (int, float)) and 1 <= line["restock"] <= 86400):
                c.err(f"{w}: limited stock of '{it.get('id')}' needs a restock time of 1..86400 s")
    for cl in classes:
        kit = cl.get("starting_items", [])
        if not isinstance(kit, list):
            c.err(f"class '{cl.get('id')}': starting_items must be an array")
            continue
        for si in kit:
            if not isinstance(si, dict):
                c.err(f"class '{cl.get('id')}': each starting item must be an object")
                continue
            it = by_id.get(si.get("item"))
            if it is None:
                c.err(f"class '{cl.get('id')}': unknown starting item '{si.get('item')}'")
            elif si.get("equip") and it.get("kind") in ("weapon", "shield") and it.get("weapon") not in weapons_of.get(cl.get("id"), set()):
                c.err(f"class '{cl.get('id')}': starting item '{it['id']}' is a weapon the class cannot use")


def class_coverage(content_dir: Path) -> list[str]:
    """Informational: classes with no abilities yet (filled in by Phase 4)."""
    classes = json.loads((content_dir / "classes.json").read_text(encoding="utf-8")).get("classes", [])
    owned = set()
    for f in ("abilities.json", "spells.json"):
        doc = json.loads((content_dir / f).read_text(encoding="utf-8"))
        owned |= {a.get("class") for a in doc.get(f.split(".")[0], [])}
    return [cl["id"] for cl in classes if cl.get("id") not in owned]


def _river_at_bridge_end(d: dict) -> None:
    """A second, higher river through the far end of emberglade's first bridge (a self-test copy)."""
    import math
    b = d["terrain"]["bridges"][0]
    ex, ez = b["x"] + math.sin(b["yaw"]) * b["length"] / 2, b["z"] + math.cos(b["yaw"]) * b["length"] / 2
    d["terrain"]["rivers"].append({"points": [[ex - 6, ez], [ex + 6, ez]], "width": 4, "bank": 1, "level": 2.0, "depth": 0.5})


def _river_under_deck_edge(d: dict) -> None:
    """A short, higher river under the edge of emberglade's first bridge, clear of its middle line and its
    ends (a self-test copy)."""
    import math
    b = d["terrain"]["bridges"][0]
    c, s = math.cos(b["yaw"]), math.sin(b["yaw"])

    def world(across: float, along: float) -> list[float]:  # Bridge::spans's frame, inverted
        return [b["x"] + across * c + along * s, b["z"] - across * s + along * c]
    off = b["width"] * 0.5 - 0.3
    d["terrain"]["rivers"].append({"points": [world(off, -3), world(off, 3)], "width": 2.0, "bank": 0.5, "level": 2.0,
                                   "depth": 0.5})


def _travel_in_river(d: dict) -> None:
    """Emberglade's travel point moved to the middle of its river (a self-test copy of travel.json)."""
    pts = json.loads((ROOT / "content" / "zones" / "emberglade.json").read_text(encoding="utf-8"))["terrain"]["rivers"][0]["points"]
    x, z = pts[len(pts) // 2]
    p = next(t for t in d["points"] if t["id"] == "ring_emberglade")
    p["x"], p["z"] = x, z


def _fx(d: dict, eid: str) -> dict:
    """The item effect `eid` in an item_effects.json document (for the self-tests)."""
    return next(e for e in d["effects"] if e.get("id") == eid)


def _tack(d: dict) -> dict:
    return next(m for m in d["models"] if m["id"] == "pf_wolf")["tack"]


def _visual(d: dict, vid: str) -> dict:
    return next(v for v in d["item_visuals"] if v["id"] == vid)


def _in(d: dict, key: str, eid: str) -> dict:
    return next(e for e in d[key] if e["id"] == eid)


def _npc(d: dict, nid: str) -> dict:
    return next(n for n in d["npcs"] if n["id"] == nid)


def _groom_round(d: dict) -> dict:
    """Phase 54: the patrol of Emberhold's groom (in a copy of zones/emberhold.json)."""
    return next(s for s in d["spawns"] if s["mob"] == "emberhold_groom")["patrol"]


def _mob(d: dict, mid: str) -> dict:
    return next(m for m in d["mobs"] if m["id"] == mid)


def _camp_find(d: dict, barks: str, carry: str) -> dict:
    """Phase 55: one of a camp's finds (in a copy of social.json)."""
    return next(f for f in next(b for b in d["town"]["barks"] if b["id"] == barks)["finds"] if f["carry"] == carry)


def _meal(d: dict) -> dict:
    """Phase 55: the brigands' supper (in a copy of social.json)."""
    return _camp_find(d, "brigand_camp", "carry_game")["meal"]


def _rounds(d: dict) -> dict:
    return next(q for q in d["quests"] if q["id"] == "emberhold_rounds")


def _strike(d: dict, mob: str) -> dict:
    """The first strike (an aoe with a wind-up) of a mob in mobs.json (Phase 60)."""
    return next(s for s in next(m for m in d["mobs"] if m["id"] == mob)["specials"] if s["type"] == "aoe")


def _together(d: dict, mob: str, what: str) -> dict:
    """The special of a mob that asks people to act together (Phase 85): a share, a hold, one that stacks, a bond."""
    return next(s for s in _mob(d, mob)["specials"] if what in (s.get("kind"), s["type"]) or (what == "stacks" and "stacks" in s))


def _special(d: dict, mob: str, kind: str) -> dict:
    """The first special of this type of a mob in mobs.json (Phase 61)."""
    return next(s for s in next(m for m in d["mobs"] if m["id"] == mob)["specials"] if s["type"] == kind)


def _part(d: dict, mob: str) -> dict:
    """The first special a mob uses only from some stage of its fight on (Phase 61)."""
    return next(s for s in next(m for m in d["mobs"] if m["id"] == mob)["specials"] if "from" in s)


def _title(d: dict, tid: str) -> dict:
    return next(t for t in d["titles"] if t["id"] == tid)


def _quest(d, qid: str) -> dict:
    return next(q for q in d["quests"] if q["id"] == qid)


def _seals_from_themselves(d) -> None:
    """Only the Redrock's trade of copper seals pays copper seals (the other tiers' bounties still pay theirs)."""
    for q in d["quests"]:
        if (q.get("daily") or q.get("weekly")) and q["rewards"]["items"][0]["item"] == "bounty_seal_copper":
            q["rewards"].pop("items")
        elif q["id"] in ("seals_hollowpine", "seals_gloomfen"):
            q["steps"][0]["item"] = "bounty_seal_silver"
    _quest(d, "seals_redrock")["rewards"]["items"] = [{"item": "bounty_seal_copper", "count": 1}]


SELF_TESTS = [
    # (file, mutation on the parsed JSON, an error message the validator must report)
    ("zones/emberglade.json", lambda d: d["zone_lines"].__setitem__(0, {**d["zone_lines"][0], "to": "nowhere"}), "leads to unknown zone 'nowhere'"),
    ("zones/hollowmere_crypts.json", lambda d: d["dungeon"].__setitem__("columns", 150), "dungeon columns must be a whole percent"),
    ("zones/hollowmere_crypts.json", lambda d: d["dungeon"].__setitem__("alcoves", 0.5), "dungeon alcoves must be a whole percent"),
    ("zones/hollowmere_crypts.json", lambda d: d["dungeon"].__setitem__("dais", "yes"), "dungeon dais must be true or false"),
    ("environments.json", lambda d: d["biomes"]["crypt"]["architecture"]["alcove"].append({"model": "no_such_statue"}), "alcove[2]: model 'no_such_statue' is not a file"),
    ("environments.json", lambda d: d["biomes"]["crypt"]["architecture"]["alcove"][0].__setitem__("scale", 0), "alcove[0]: scale must be a number above 0"),
    ("environments.json", lambda d: d["biomes"]["crypt"]["architecture"].__setitem__("kit", "no_such_kit"), "kit 'no_such_kit' is not a file"),
    ("environments.json", lambda d: d["biomes"]["crypt"]["architecture"].__setitem__("kit", "../env/signpost"), "kit '../env/signpost' is not a file"),
    ("environments.json", lambda d: d["biomes"]["mine"]["architecture"].__setitem__("panels", 1.5), "panels must be 0.0..1.0"),
    ("zones/emberglade.json", lambda d: d["spawns"].append({"mob": "the_emberwyrm", "x": 0, "z": 0, "count": 1}), "outside the band"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"road": 99, "from": 0, "to": 2}}),
     "names road 99, which the zone does not have"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"road": 0, "from": 5, "to": 5}}),
     "needs 0 <= from < to"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"road": False, "from": False, "to": True}}),
     "(whole numbers)"),
    ("zones/saltmarsh_fens.json", lambda d: d.__setitem__("roads", [None]) or d["spawns"].append({**d["spawns"][0], "patrol": {"road": 0, "from": 0, "to": 1}}),
     "which has no points"),
    ("zones/rattlebone_warren.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"road": 99, "from": 0, "to": 1}}),
     "is outdoors only"),
    # Phase 36: routes, hours and townsfolk.
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"route": [[0, 0], [5, 5]], "road": 0}}),
     "a road or a route, not both"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"route": [[0, 0], [5]]}}),
     "must be an array of [x, z] points"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"route": [[0, 0]]}}),
     "needs 2..24 points"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"route": [[0, 0], [5, 5]], "loop": True}}),
     "needs 3 or more points to loop"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"route": [[0, 0], [5000, 5]]}}),
     "point 1 is outside bounds"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"road": 0, "from": 0, "to": 1, "linger": True}}),
     "sets loop or linger with no route"),
    ("zones/saltmarsh_fens.json", lambda d: d.setdefault("obstacles", []).append({"x": -5, "z": 10, "radius": 1.0}) or d["spawns"].append(
        {**d["spawns"][0], "patrol": {"route": [[-10, 0], [10, 0], [0, 20]], "loop": True}}), "crosses a wall or an obstacle after point 2"),
    ("zones/emberhold.json", lambda d: d["spawns"].append({**d["spawns"][0], "patrol": {"route": [[-60, -35], [-30, -35]]}}),
     "crosses a wall or an obstacle after point 0"),
    ("zones/saltmarsh_fens.json", lambda d: d.setdefault("obstacles", []).append({"x": 0, "z": 30, "radius": 10**400}),
     "each obstacle needs finite x, z and radius"),
    ("zones/saltmarsh_fens.json", lambda d: d.setdefault("obstacles", []).append({"x": 0, "z": 30, "radius": 0}),
     "obstacle radius must be (0, 100]"),
    ("zones/saltmarsh_fens.json", lambda d: d.setdefault("walls", []).append({"x": 0, "z": 30, "hx": 1, "hz": 600}),
     "wall half extents must be (0, 500]"),
    ("zones/saltmarsh_fens.json", lambda d: d.__setitem__("walls", [{"x": 0, "z": 300, "hx": 1, "hz": 1}] * 2001),
     "at most 2000 walls"),
    ("zones/saltmarsh_fens.json", lambda d: d.__setitem__("obstacles", {"x": 0}), "obstacles must be an array"),
    ("zones/scenes/emberhold.json", lambda d: d.__setitem__("walls", {"x": 0}), "zones/scenes/emberhold.json: walls must be an array"),
    ("zones/saltmarsh_fens.json", lambda d: d.setdefault("obstacles", []).append({"x": 1e10, "z": 30, "radius": 1}),
     "each obstacle needs finite x, z and radius"),
    ("zones/emberhold.json", lambda d: d.__setitem__("entries", {"id": "gate"}), "zone 'emberhold': entries must be an array"),
    ("zones/saltmarsh_fens.json", lambda d: d["spawns"].append({**d["spawns"][0], "hours": "dusk"}),
     "hours must be any, day or night"),
    ("mobs.json", lambda d: next(m for m in d["mobs"] if m.get("civilian")).__setitem__("aggro_radius", 12),
     "a civilian has no aggro"),
    ("zones/emberhold.json", lambda d: d["spawns"].append({**d["spawns"][0], "mob": "warren_rat"}),
     "hubs hold only guards and townsfolk"),
    ([("zones/stormcrown_peaks.json", lambda d: d.__setitem__("levels", {"min": 50, "max": 57}) or d.__setitem__("spawns", [])),
      ("zones/emberwyrm_lair.json", lambda d: d.__setitem__("levels", {"min": 55, "max": 57}) or d.__setitem__("spawns", []))],
     None, "a dead end in the 1-60 path"),
    ("zones/saltmarsh_fens.json", lambda d: d.__setitem__("zone_lines", [l for l in d["zone_lines"] if l["to"] != "duskmere_shore"]),
     "cannot be reached from any starting city"),
    # Phase 25: roads, rivers, bridges and gateways.
    ("zones/saltmarsh_fens.json", lambda d: d.setdefault("terrain", {}).__setitem__("rivers", [{"points": [[-500, 0], [500, 0]], "width": 10, "bank": 5,
                                                                                              "level": -0.4, "depth": 1.2}]),
     "may not also have rivers"),
    ("zones/emberglade.json", lambda d: d["terrain"]["bridges"][0].__setitem__("x", d["terrain"]["bridges"][0]["x"] + 200), "stands over no river"),
    ("zones/emberglade.json", lambda d: d["terrain"]["bridges"][0].__setitem__("length", 5), "does not reach across the river to both banks"),
    ("zones/emberglade.json", lambda d: d["terrain"]["bridges"][0].__setitem__("yaw", d["terrain"]["bridges"][0]["yaw"] + 1.5708 * 0.95),
     "does not reach across the river to both banks"),
    ("zones/emberglade.json", lambda d: d["terrain"]["rivers"][0]["points"].append([1e39, 0]), "two finite numbers within 100000"),
    ("zones/emberglade.json", lambda d: d["terrain"]["bridges"][0].__setitem__("deck", -1.0), "its deck is under the river's water"),
    ("zones/emberglade.json", lambda d: d["roads"][0].__setitem__("width", 10 ** 400), "width must be a number 1.0..60.0"),
    ("zones/emberglade.json", _river_at_bridge_end, "does not reach across the river to both banks"),
    ("zones/emberglade.json", _river_under_deck_edge, "its deck is under the river's water"),
    ("zones/emberglade.json", lambda d: d["terrain"]["rivers"][0].pop("level") and d["terrain"]["bridges"][0].__setitem__("deck", -1.0),
     "its deck is under the river's water"),
    ("zones/emberglade.json", lambda d: d["zone_lines"][0]["gate"].__setitem__("x", 10 ** 400), "gate must be {x, z, yaw}"),
    ("travel.json", _travel_in_river, "travel point 'ring_emberglade' stands in a river"),
    ("zones/emberglade.json", lambda d: d["terrain"]["rivers"][0].__setitem__("points", [[0, 0]]), "points must be a list of 2..256"),
    ("zones/emberglade.json", lambda d: d["terrain"]["rivers"][0].__setitem__("width", 90), "width must be a number 2.0..60.0"),
    ("zones/emberglade.json", lambda d: d["roads"][0].__setitem__("kind", "highway"), "kind must be one of path, street"),
    ("zones/emberglade.json", lambda d: d["roads"][0]["points"].append([9999, 0]), "runs outside the zone's bounds"),
    ("zones/emberglade.json", lambda d: d["entries"][0].update({"x": d["terrain"]["rivers"][0]["points"][40][0],
                                                               "z": d["terrain"]["rivers"][0]["points"][40][1]}), "stands in a river"),
    ("zones/emberglade.json", lambda d: d["zone_lines"][0].__setitem__("gate", {"x": 0, "z": 0}), "gate must be {x, z, yaw}"),
    ("zones/rattlebone_warren.json", lambda d: d["zone_lines"][0].__setitem__("gate", {"x": 0, "z": 0, "yaw": 0}), "only an outdoor zone's lines have a gate"),
    ("quests.json", lambda d: _quest(d, "emberglade_vermin")["steps"][0].__setitem__("mobs", ["no_such_mob"]), "kill step names unknown mob 'no_such_mob'"),
    ("quests.json", lambda d: d["quests"][0].__setitem__("prereqs", [d["quests"][1]["id"]]) or d["quests"][1].__setitem__("prereqs", [d["quests"][0]["id"]]),
     "prerequisites loop"),
    ("quests.json", lambda d: d["quests"][0].__setitem__("giver", "banker_odell"), "must have role questgiver"),
    # Phase 59: bounties, seals and rewards to choose from.
    ("rules.json", lambda d: d["quests"].__setitem__("daily_offers", 0), "rules.quests.daily_offers must be 1..8"),
    ("rules.json", lambda d: d["quests"].__setitem__("daily_reset_hour", 24), "rules.quests.daily_reset_hour must be 0..23"),
    ("rules.json", lambda d: d.pop("quests"), "rules.quests"),
    ("quests.json", lambda d: _quest(d, "redrock_payroll").__setitem__("prereqs", ["bounty_redrock_outlaws"]), "is repeatable, which never counts as done"),
    ("quests.json", lambda d: _quest(d, "bounty_redrock_outlaws").__setitem__("daily", "yes"), "daily must be true or false"),
    ("quests.json", lambda d: [q["rewards"].pop("items", None) for q in d["quests"] if q.get("daily") or q.get("weekly")], "has no 'drops_from' and no other quest rewards it"),
    ("quests.json", _seals_from_themselves, "quest item 'bounty_seal_copper' has no 'drops_from' and no other quest rewards it"),
    ("quests.json", lambda d: _quest(d, "steppe_east")["give"][0].__setitem__("item", "outrider_letter"), "abandoning one would take the other's"),
    ("quests.json", lambda d: _quest(d, "seals_redrock")["rewards"]["choices"].__setitem__(0, "no_such_item"), "offers unknown item 'no_such_item'"),
    ("quests.json", lambda d: _quest(d, "seals_redrock")["rewards"]["choices"].__setitem__(0, _quest(d, "seals_redrock")["rewards"]["choices"][1]), "twice"),
    ("quests.json", lambda d: _quest(d, "seals_redrock")["rewards"].__setitem__("choices", ["bounty_red_dust_shawl"]), "a choice of rewards is of 2..8"),
    ("quests.json", lambda d: _quest(d, "seals_redrock")["rewards"].__setitem__("choices", "bounty_red_dust_shawl"), "choices must be a list of item ids"),
    ("quests.json", lambda d: _quest(d, "seals_redrock")["rewards"].__setitem__("items", [{"item": "bounty_red_dust_shawl", "count": 1}]), "may be granted only once"),
    ("quests.json", lambda d: _quest(d, "seals_redrock").__setitem__("id", "a_trade_of_seals_with_a_long_long_long_name"), "are too long together"),
    ("quests.json", lambda d: _quest(d, "redrock_orders")["rewards"]["choices"].__setitem__(0, "plate_t8_chest"), "above the quest's own"),
    ("quests.json", lambda d: d.__setitem__("quests", [q for q in d["quests"] if q.get("classes") != ["monk"]]), "class 'monk': no epic quest chain"),
    ("loot.json", lambda d: d["loot_tables"][0]["drops"].append({"item": "no_such_item", "chance": 0.5}), "no_such_item"),
    ("npcs.json", lambda d: next(n for n in d["npcs"] if n["role"] == "vendor")["stock"].append({"item": "no_such_item"}), "no_such_item"),
    ("mobs.json", lambda d: next(m for m in d["mobs"] if m.get("specials"))["specials"].append({"type": "cast", "effect": "nope", "every": 5}),
     "unknown mob spell 'nope'"),
    ("mobs.json", lambda d: d["mobs"][0].__setitem__("faction", "nobody"), "unknown faction 'nobody'"),
    # Phase 60: strikes.
    # Phase 85: what a raid does together.
    ("mobs.json", lambda d: _together(d, "old_ashback", "share").__setitem__("kind", "weep"), "unknown kind 'weep'"),
    ("mobs.json", lambda d: _together(d, "old_ashback", "share").update(shape="line", width=3), "what people are to stand in is a circle"),
    ("mobs.json", lambda d: _together(d, "old_ashback", "share").__setitem__("spots", 3), "a shared strike is one circle at its target"),
    ("mobs.json", lambda d: _together(d, "old_ashback", "share").__setitem__("warn", 2.0), "nobody could get there in time"),
    ("mobs.json", lambda d: _together(d, "old_ashback", "share").__setitem__("need", 2), "'need' and 'apart' are for marks to hold"),
    ("mobs.json", lambda d: _together(d, "broodwarden_sethra", "hold").__setitem__("need", 7), "marks to hold need 'need' of 1..6 people in each"),
    ("mobs.json", lambda d: _together(d, "broodwarden_sethra", "hold").__setitem__("need", 5), "its marks need more people than the smallest raid has"),
    ("mobs.json", lambda d: _together(d, "broodwarden_sethra", "hold").__setitem__("spots", 10**400), "a circle round the target may mark 1..8 spots"),
    ("mobs.json", lambda d: _together(d, "broodwarden_sethra", "hold").__setitem__("apart", 2.0), "marks to hold lie 'apart' metres off"),
    ("mobs.json", lambda d: _together(d, "broodwarden_sethra", "hold").__setitem__("apart", 3.5), "its marks would run into each other"),
    ("mobs.json", lambda d: _together(d, "gatewarden_korrum", "stacks").__setitem__("stacks", 21), "stacks must be 2..20"),
    ("mobs.json", lambda d: _together(d, "gatewarden_korrum", "stacks").__setitem__("effect", "kiln_breath_55"), "what stacks up has to last"),
    ("mobs.json", lambda d: _together(d, "old_ashback", "share").__setitem__("stacks", 3), "only a proc or cast lays its effect on again and again"),
    ("mobs.json", lambda d: _together(d, "mason_orrek", "bond").__setitem__("mob", "nobody"), "its bond is with unknown mob 'nobody'"),
    ("mobs.json", lambda d: _together(d, "mason_orrek", "bond").__setitem__("mob", "old_ashback"), "'old_ashback' is not bound to it in turn"),
    ("mobs.json", lambda d: _together(d, "mason_orrek", "bond").__setitem__("seconds", 3), "a bond needs 'seconds' of 5..60"),
    ("mobs.json", lambda d: _together(d, "mason_orrek", "bond").__setitem__("value", 0), "a bond needs the 'value' of its health"),
    ("zones/emberwyrm_lair.json", lambda d: next(s for s in d["spawns"] if s.get("except")).__setitem__("except", "six"), "'except' is a list of room numbers"),
    ("mobs.json", lambda d: _mob(d, "old_ashback").__setitem__("spell_mult", 11), "spell_mult must be over 0, and 10 at the most"),
    ("mobs.json", lambda d: _strike(d, "the_rattle_king").__setitem__("warn", 1.5), "nobody could walk out of this strike in time"),
    ("mobs.json", lambda d: _strike(d, "mirefang").__setitem__("width", 200), "a cone's width must be 10..180 degrees"),
    ("mobs.json", lambda d: _strike(d, "the_rusted_sentinel").__setitem__("arms", 5), "cones may cover at most 270 degrees"),
    ("mobs.json", lambda d: _strike(d, "the_pale_abbot").__setitem__("width", 20), "a ring's width (its safe middle)"),
    ("mobs.json", lambda d: _strike(d, "the_pale_abbot").pop("center"), "a ring lies round the mob"),
    ("mobs.json", lambda d: _strike(d, "the_glass_marshal").__setitem__("arms", 2), "a charge is a line with one arm"),
    ("mobs.json", lambda d: _strike(d, "the_storm_herald").__setitem__("spots", 9), "may mark 1..8 spots"),
    ("mobs.json", lambda d: _strike(d, "the_storm_herald").__setitem__("shape", "star"), "unknown shape 'star'"),
    ("mobs.json", lambda d: _strike(d, "the_storm_herald").__setitem__("shape", []), "unknown shape '[]'"),
    ("mobs.json", lambda d: _strike(d, "mirefang").__setitem__("width", -180), "a cone's width must be 10..180 degrees"),
    ("mobs.json", lambda d: _strike(d, "mirefang").__setitem__("warn", 10**400), "'warn' must be a finite number"),
    ("rules.json", lambda d: d.__setitem__("movement", "bad"), "rules.movement: must be an object"),
    ("mobs.json", lambda d: _strike(d, "the_root_mother").__setitem__("warn", 7), "warn must be 1..6 seconds"),
    ("mobs.json", lambda d: _strike(d, "the_root_mother").pop("warn"), "need a wind-up ('warn')"),
    ("mobs.json", lambda d: next(s for s in next(m for m in d["mobs"] if m["id"] == "admiral_grell")["specials"] if s["type"] == "summon").__setitem__("warn", 2),
     "only an aoe special has a wind-up"),
    # Phase 61: fights in stages, contracts and titles.
    ("mobs.json", lambda d: _special(d, "the_emberwyrm", "stage").__setitem__("below", 0.3), "stages need 'below' falling"),
    ("mobs.json", lambda d: _special(d, "mirefang", "stage").__setitem__("below", 1), "stages need 'below' falling"),
    ("mobs.json", lambda d: _special(d, "mirefang", "stage").pop("name"), "a stage needs a name"),
    ("mobs.json", lambda d: _special(d, "mirefang", "proc").__setitem__("name", "Venom"), "only a stage has a name"),
    ("mobs.json", lambda d: _part(d, "mirefang").__setitem__("until", 0.5), "must satisfy 0 <= until < from <= 1"),
    ("mobs.json", lambda d: _part(d, "mirefang").__setitem__("from", "half"), "'from' must be a finite number"),
    ("mobs.json", lambda d: _special(d, "the_root_mother", "adds").__setitem__("from", 0.5), "'from' and 'until' are for what it does over and over"),
    ("mobs.json", lambda d: _special(d, "the_root_mother", "adds").__setitem__("mob", "root_horror"), "has a strike of its own"),
    ("mobs.json", lambda d: next(m for m in d["mobs"] if m["id"] == "the_emberwyrm")["specials"].extend([{"type": "rampage", "chance": 0.1}] * 4), "at most 12 specials"),
    ("quests.json", lambda d: _quest(d, "contract_redrock_mines").__setitem__("weekly", 1), "weekly must be true or false"),
    ("quests.json", lambda d: _quest(d, "contract_redrock_mines").__setitem__("daily", True), "is daily or weekly, not both"),
    ("quests.json", lambda d: _quest(d, "contract_redrock_mines").__setitem__("group", 7), "group must be 1..6"),
    ("quests.json", lambda d: _quest(d, "redrock_payroll").__setitem__("prereqs", ["contract_redrock_mines"]), "is repeatable, which never counts as done"),
    ("quests.json", lambda d: _title(d, "heir")["any_quest"].append("no_such_quest"), "names unknown quest 'no_such_quest'"),
    ("quests.json", lambda d: _title(d, "outrider")["quests"].append("contract_steppe_spire"), "which is repeatable and never counts as done"),
    ("quests.json", lambda d: _title(d, "fang_taker").__setitem__("slain", ["hissra"]), "slain names 'hissra', which is no boss"),
    ("quests.json", lambda d: _title(d, "proven").pop("level"), "asks for nothing"),
    ("quests.json", lambda d: _title(d, "proven").__setitem__("level", 61), "level must be 0..max_level"),
    ("quests.json", lambda d: _title(d, "proven").__setitem__("id", "seasoned"), "title 'seasoned': defined twice"),
    ("quests.json", lambda d: _title(d, "proven").__setitem__("text", "x" * 49), "text must be 1..48"),
    ("quests.json", lambda d: _title(d, "proven").__setitem__("how", "\ud800"), "how 1..128 characters"),
    ("quests.json", lambda d: d.__setitem__("titles", ["the Bold"]), "'titles' must be an array of objects"),
    # Phase 63: keepsakes and errands.
    ("items.json", lambda d: _in(d, "items", "keepsake_hawk_feather").pop("keepsake"), "keepsakes (and only keepsakes) add something"),
    ("items.json", lambda d: _in(d, "items", "keepsake_hawk_feather")["keepsake"].__setitem__("damage", 5), "a keepsake adds shares of 0..0.5"),
    ("items.json", lambda d: _in(d, "items", "keepsake_hawk_feather").__setitem__("keepsake", [1]), "a keepsake adds shares of 0..0.5"),
    ("items.json", lambda d: _in(d, "items", "keepsake_hawk_feather").__setitem__("stack", 5), "a keepsake does not stack"),
    ("companions.json", lambda d: _in(d, "people", "saelith")["errand"]["mobs"].append("no_such_mob"), "errand: unknown mob 'no_such_mob'"),
    ("companions.json", lambda d: _in(d, "people", "saelith")["errand"]["mobs"].append("the_emberwyrm"), "lives nowhere companions go"),
    ("companions.json", lambda d: _in(d, "people", "saelith")["errand"].__setitem__("count", 0), "errand: needs mobs and a count of 1..1000"),
    ("companions.json", lambda d: _in(d, "people", "saelith")["errand"].__setitem__("thanks", ""), "errand: text and thanks must be 1..160"),
    ("companions.json", lambda d: d["rules"].__setitem__("friend_fee", 1.5), "friend_fee"),
    # Phase 63: deeds.
    ("quests.json", lambda d: d.__setitem__("deeds", ["bold"]), "'deeds' must be an array of objects"),
    ("quests.json", lambda d: _in(d, "deeds", "kills_100").__setitem__("tally", "kills"), "nothing counts 'kills'"),
    ("quests.json", lambda d: _in(d, "deeds", "undead_100").__setitem__("tally", "kill:ghosts"), "nothing counts 'kill:ghosts'"),
    ("quests.json", lambda d: _in(d, "deeds", "kills_100").pop("count"), "needs a count of 1..1000000"),
    ("quests.json", lambda d: _in(d, "deeds", "level_10").__setitem__("count", 3), "a tally, and only a tally, needs a count"),
    ("quests.json", lambda d: _in(d, "deeds", "level_10").pop("level"), "must ask for exactly one kind of thing"),
    ("quests.json", lambda d: _in(d, "deeds", "level_10").__setitem__("contracts", 2), "must ask for exactly one kind of thing"),
    ("quests.json", lambda d: _in(d, "deeds", "level_60").__setitem__("level", 61), "level must be 0..max_level"),
    ("quests.json", lambda d: _in(d, "deeds", "three_cities")["places"].append("atlantis"), "places names 'atlantis'"),
    ("quests.json", lambda d: _in(d, "deeds", "three_cities")["places"].append("proving_flats"), "places names 'proving_flats'"),
    ("quests.json", lambda d: _in(d, "deeds", "raid_bosses")["slain"].append("ember_rat"), "slain names 'ember_rat', which is no boss"),
    ("quests.json", lambda d: _in(d, "deeds", "quests_60").__setitem__("quests_done", 5000), "as many as anyone can do"),
    ("quests.json", lambda d: _in(d, "deeds", "kills_100").__setitem__("points", 0), "points must be 1..100"),
    ("quests.json", lambda d: d["deeds"].append(dict(d["deeds"][0])), "defined twice"),
    # Phase 65: world events.
    ("quests.json", lambda d: _in(d, "titles", "stalwart").__setitem__("tally", "yawns"), "nothing counts 'yawns'"),
    ("quests.json", lambda d: _in(d, "titles", "stalwart").__setitem__("count", 0), "a tally, and only a tally, needs a count"),
    ("events.json", lambda d: d.pop("rules"), "events.rules: must be an object"),
    ("events.json", lambda d: d["rules"].__setitem__("gap_max", 60), "gap_max is out of range"),
    ("events.json", lambda d: d["rules"].__setitem__("great_share", 0.1), "great_share is out of range"),
    ("events.json", lambda d: d["rules"].__setitem__("radius", float("nan")), "'radius' must be a finite number"),
    ("events.json", lambda d: d["rules"].__setitem__("tokens", [1, 2]), "events.rules.tokens: must be three numbers"),
    ("events.json", lambda d: d["rules"].__setitem__("tokens", [1, 2, 2.5]), "events.rules.tokens: must be three numbers"),
    ("events.json", lambda d: d["rules"].__setitem__("xp", [0.2, 0.1, 0.3]), "xp is out of range"),
    ("events.json", lambda d: d["tokens"][0].__setitem__("item", "field_rat"), "events.tokens: unknown item 'field_rat'"),
    ("events.json", lambda d: d["tokens"][0].__setitem__("item", "epic_bard"), "must be a quest item one may have many of"),
    ("events.json", lambda d: d["tokens"].reverse(), "events.tokens: levels must rise"),
    ("events.json", lambda d: d.__setitem__("tokens", d["tokens"][1:]), "quest item 'muster_token_ash' has no 'drops_from'"),
    ("events.json", lambda d: d.__setitem__("events", {}), "top-level 'events' array is required"),
    ("events.json", lambda d: d["events"].append(dict(d["events"][0])), "duplicate event id"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("kind", "parade"), "kind must be march, rift, giant or siege"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("zone", "atlantis"), "unknown zone 'atlantis'"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("zone", "emberhold"), "events are for the open country"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("max_level", 60), "its levels must be its zone's"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("call", "x" * 201), "call, won and lost must be 1..200"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe")["way"].append([1, "2"]), "'way' must be a list of [x, z] points"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe")["way"].append([9000, 0]), "its way or muster point is outside the zone"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("way", [[0, 0]]), "its way needs 2..64 points"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").pop("waves"), "a march, and only a march, has waves"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe")["waves"][0].__setitem__("count", 13), "waves needs mobs and a count of 1..12"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe")["waves"][0].__setitem__("mobs", ["no_such_mob"]), "waves names unknown mob 'no_such_mob'"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe")["waves"][0].__setitem__("mobs", ["field_rat"]), "which is no match for levels 30 to 38"),
    ("events.json", lambda d: _in(d, "events", "raid_ashen")["waves"][0].__setitem__("mobs", ["the_pale_abbot"]), "a boss"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("bears", 0), "a march needs 'bears' of 1..100"),
    ("events.json", lambda d: _in(d, "events", "giant_redrock").__setitem__("bears", 3), "only a march has 'bears'"),
    ("events.json", lambda d: _in(d, "events", "giant_redrock").pop("leader"), "a giant needs a leader"),
    ("events.json", lambda d: _in(d, "events", "giant_redrock").__setitem__("shard", "rift_shard_26"), "a rift, and only a rift, has a shard"),
    ("events.json", lambda d: _in(d, "events", "rift_steppe").__setitem__("way", _in(d, "events", "rift_steppe")["way"] * 3), "a rift has 1..8 shards"),
    ("events.json", lambda d: _in(d, "events", "rift_steppe")["way"].__setitem__(0, [-12, -8]), "something stands at (-12, -8)"),
    ("events.json", lambda d: _in(d, "events", "rift_steppe").pop("through"), "through: must be an object"),
    ("events.json", lambda d: _in(d, "events", "rift_steppe").__setitem__("through_seconds", 1), "through_seconds must be 3..120"),
    ("events.json", lambda d: _in(d, "events", "rift_steppe")["muster"].pop("yaw"), "'yaw' must be a finite number"),
    ("events.json", lambda d: _in(d, "events", "rift_steppe")["muster"].__setitem__("x", "bad"), "'x' must be a finite number"),
    ("events.json", lambda d: _in(d, "events", "rift_steppe").__setitem__("name", "\u00e9" * 25), "name must be 1-48 bytes (UTF-8)"),
    ("events.json", lambda d: _in(d, "events", "giant_redrock").__setitem__("bears", False), "'bears' must be an integer"),
    ("events.json", lambda d: _in(d, "events", "giant_redrock").__setitem__("wave_seconds", "bad"), "'wave_seconds' must be a finite number"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("through_seconds", "bad"), "'through_seconds' must be a finite number"),
    ("events.json", lambda d: d["rules"].__setitem__("watch_blow", 0.9), "watch_blow is out of range"),  # Phase 69
    ("events.json", lambda d: _in(d, "events", "siege_emberhold").__setitem__("zone", "emberglade"), "only a city's gate is attacked, not 'emberglade'"),
    ("events.json", lambda d: _in(d, "events", "siege_emberhold").pop("watch"), "an attack on a city, and only that, has a watch"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("watch", {"mob": "emberhold_watchman", "posts": [[0, 0]]}), "an attack on a city, and only that, has a watch"),
    ("events.json", lambda d: _in(d, "events", "siege_emberhold")["watch"].__setitem__("mob", "field_rat"), "watch names 'field_rat', which is no guard"),
    ("events.json", lambda d: _in(d, "events", "siege_emberhold")["watch"].__setitem__("posts", []), "its watch needs 1..12 posts"),
    ("events.json", lambda d: _in(d, "events", "siege_emberhold")["watch"].__setitem__("posts", [[9000, 0]]), "a post of its watch is outside the zone"),
    ("events.json", lambda d: _in(d, "events", "siege_emberhold")["watch"].__setitem__("posts", "all of them"), "'posts' must be a list of [x, z] points"),
    ("events.json", lambda d: _in(d, "events", "rift_steppe").__setitem__("if_lost", "raid_atlantis"), "if_lost names unknown event 'raid_atlantis'"),
    ("events.json", lambda d: _in(d, "events", "raid_steppe").__setitem__("if_lost", "rift_steppe"), "losing it leads round in a circle"),
    ("events.json", lambda d: _in(d, "events", "giant_hollowpine").pop("if_lost"), "it only comes after another, but none leads to it"),
    ("events.json", lambda d: _in(d, "events", "siege_emberhold").__setitem__("only_after", "yes"), "only_after must be true or false"),
    ("quests.json", lambda d: d.__setitem__("deed_marks", {}), "'deed_marks' must be an array of objects"),
    ("quests.json", lambda d: d["deed_marks"].reverse(), "points must rise, and be no more than all deeds give"),
    ("quests.json", lambda d: d["deed_marks"][-1].__setitem__("points", 60000), "points must rise, and be no more than all deeds give"),
    ("quests.json", lambda d: d["deed_marks"][0].__setitem__("name", ""), "a name must be 1..24 characters"),
    ("models.json", lambda d: _in(d, "models", "imp")["parts"].pop("head"), "'Helm' is always shown on it, and is one of several to choose from on another"),
    # Phase 72: worn armour.
    ("appearance.json", lambda d: d["armor_looks"].pop("chain"), "no looks for 'chain' armour"),
    ("appearance.json", lambda d: d["armor_looks"]["plate"][2].__setitem__("grade", 5), "grade must be 1-4"),
    ("appearance.json", lambda d: d["armor_looks"]["plate"].reverse(), "min_level must be an integer above"),
    ("appearance.json", lambda d: d["armor_looks"]["cloth"][0].__setitem__("trim", ["#12345", "cloth"]), "'trim' must be [#rrggbb, finish]"),
    ("appearance.json", lambda d: d["armor_looks"]["leather"][7].__setitem__("main", ["#123456", "glow"]), "only the gem can glow"),
    ("appearance.json", lambda d: d["worn_as"].pop("muster_marshals_belt"), "'muster_marshals_belt' is worn where it shows, but has no look"),
    ("appearance.json", lambda d: d["worn_as"].__setitem__("muster_marshals_belt", "plate_9"), "unknown look 'plate_9'"),
    ("appearance.json", lambda d: d["worn_as"].__setitem__("longsword_t3", "plate_1"), "'longsword_t3' is no item worn on the"),
    ("appearance.json", lambda d: d["worn_as"].__setitem__("martial_back_t3", "cloth_3"), "'martial_back_t3' must name a cut (cloak or shawl)"),
    ("appearance.json", lambda d: d["worn_as"].__setitem__("martial_face_t3", "cloak:plate_3"), "'martial_face_t3' must name a cut (veil or mask)"),
    ("appearance.json", lambda d: d["worn_as"].pop("mystic_face_t2"), "'mystic_face_t2' is worn where it shows, but has no look"),
    ("appearance.json", lambda d: d["worn_as"].__setitem__("muster_marshals_belt", "cloak:plate_5"), "'muster_marshals_belt' must name a cut (none)"),
    ("appearance.json", lambda d: d["worn_as"].__setitem__("muster_marshals_belt", ":plate_5"), "'muster_marshals_belt' must name a cut (none)"),
    # Phase 77: guild halls.
    ("halls.json", lambda d: d.pop("rules"), "halls.rules: must be an object"),
    ("halls.json", lambda d: d["rules"].__setitem__("visitors", 1), "visitors is out of range"),
    ("halls.json", lambda d: d["rules"].__setitem__("empty_seconds", 0), "empty_seconds is out of range"),
    ("halls.json", lambda d: d["rules"].__setitem__("most_guests_listed", 33), "most_guests_listed is out of range"),
    ("halls.json", lambda d: d.__setitem__("halls", []), "there must be 1..8"),
    ("halls.json", lambda d: d.__setitem__("halls", {}), "'halls' must be a list"),
    ("halls.json", lambda d: d["halls"].reverse(), "must cost more than the one before it, and offer no less"),
    ("halls.json", lambda d: d["halls"][1].__setitem__("id", "lodge"), "duplicate hall id 'lodge'"),
    ("halls.json", lambda d: d["halls"][0].__setitem__("cost", 0), "cost must be 1..1000000000 copper"),
    ("halls.json", lambda d: d["halls"][2].__setitem__("places", 145), "240 places at most, hall and all"),
    ("halls.json", lambda d: d["halls"][0].__setitem__("text", "x" * 201), "text must be 1..200 characters"),
    ("halls.json", lambda d: d["halls"][0].pop("zone"), "missing 'zone' or its 'bounds'"),
    ("halls.json", lambda d: d["halls"][0]["zone"]["bounds"].__setitem__("max_x", 900), "0..200 metres each way"),
    ("halls.json", lambda d: d["halls"][1]["zone"]["dais"].__setitem__("rim", 9), "rim must be 0.1 up to its radius"),
    ("halls.json", lambda d: d["halls"][0]["zone"]["entries"][0].__setitem__("id", "door"), "needs an entry 'in'"),
    ("halls.json", lambda d: d["halls"][0]["zone"]["obstacles"].append({"x": 0, "z": 9.5, "radius": 1}), "its entry is blocked or outside it"),
    ("halls.json", lambda d: d["halls"][0]["zone"]["zone_lines"][0].__setitem__("id", "out"), "needs one way out"),
    ("halls.json", lambda d: d["halls"][0]["zone"]["zone_lines"][0].__setitem__("hz", 6), "its entry lies on its way out"),
    ("halls.json", lambda d: d["halls"][0]["zone"]["walls"].append({"x": 0, "z": 12, "hx": 10, "hz": 0.3}), "nobody can walk out of it"),
    ("halls.json", lambda d: d["halls"][0]["zone"]["walls"].append({"x": 0, "z": 7, "hx": 10, "hz": 0.3}), "nobody can come up to plinth 2"),
    ("halls.json", lambda d: d["halls"][0]["plinths"][0].__setitem__("x", -30), "a plinth stands outside it"),
    ("halls.json", lambda d: d["halls"][0].__setitem__("plinths", []), "needs 1..64 plinths"),
    ("halls.json", lambda d: d["halls"][0]["npcs"].pop(0), "needs a steward and a banker"),
    ("halls.json", lambda d: d["halls"][0]["npcs"][0].__setitem__("role", "trainer"), "a trainer has no business in a hall"),
    ("halls.json", lambda d: d["halls"][0]["npcs"][0].__setitem__("zone", "emberhold"), "unknown zone 'emberhold'"),
    ("halls.json", lambda d: d["halls"][0]["npcs"][0].__setitem__("id", "emberhold_steward"), "duplicate npc id 'emberhold_steward'"),
    ("npcs.json", lambda d: _npc(d, "emberhold_steward").update(x=6.5, z=34.5), "npc 'muster_emberhold' stands in 'emberhold_steward'"),
    ("halls.json", lambda d: d["halls"][0]["npcs"][0].update(x=0.0, z=0.0), "stands in something"),
    ("halls.json", lambda d: d["halls"][1]["npcs"][2]["stock"][0].__setitem__("item", "moonbeam"), "stocks unknown item 'moonbeam'"),
    ("halls.json", lambda d: d["halls"][1]["npcs"][2]["stock"][0].__setitem__("count", 5), "may sell nothing that runs out"),
    ("halls.json", lambda d: d["halls"][1]["npcs"][2]["stock"][0].__setitem__("count", -2), "may sell nothing that runs out"),
    ("halls.json", lambda d: d["halls"][1]["npcs"][2]["stock"][0].__setitem__("count", "bad"), "may sell nothing that runs out"),
    ("halls.json", lambda d: d["halls"][1]["npcs"][2]["stock"].append(None), "'stock' must be a list"),
    ("halls.json", lambda d: d["halls"][1]["zone"].__setitem__("dais", []), "dais: must be an object"),
    ("halls.json", lambda d: d["halls"][1]["zone"]["bounds"].__setitem__("min_x", "bad"), "'min_x' must be a finite number"),
    ("halls.json", lambda d: d["halls"][1]["npcs"][3].__setitem__("station", "kiln"), "'kiln' is no tradeskill's station"),
    ("halls.json", lambda d: d["trophies"][1].__setitem__("id", d["trophies"][0]["id"]), "duplicate trophy id"),
    ("halls.json", lambda d: d["trophies"][1].__setitem__("mobs", ["the_rattle_king"]), "is won as another trophy is"),
    ("halls.json", lambda d: d["trophies"][1].__setitem__("mobs", ["field_rat"]), "is no boss and has no name"),
    ("halls.json", lambda d: d["trophies"][1].__setitem__("mobs", ["nobody"]), "unknown mob 'nobody'"),
    ("halls.json", lambda d: d["trophies"][1].__setitem__("mobs", []), "is won for nothing"),
    ("halls.json", lambda d: d["trophies"][1].__setitem__("event", "march"), "not both"),
    ("halls.json", lambda d: d["trophies"][-1].__setitem__("event", "ball"), "event must be march, rift, giant or siege"),
    ("halls.json", lambda d: d["crest"].__setitem__("patterns", []), "'patterns' must hold 1..16 choices"),
    ("halls.json", lambda d: d["crest"]["colours"].append("#ffffff"), "'colours' must hold 1..16 choices"),
    ("halls.json", lambda d: d["crest"]["symbols"].append("cat"), "each of 'symbols' must be two texts"),
    ("npcs.json", lambda d: d.__setitem__("npcs", [n for n in d["npcs"] if n.get("role") != "steward"]), "no city has a hall-steward"),
    # Phase 86: homes and furniture.
    ("homes.json", lambda d: d["rules"].__setitem__("crate", 0), "crate is out of range"),
    ("homes.json", lambda d: d["homes"][1].__setitem__("cost", 10), "must cost more than the one before it"),
    ("homes.json", lambda d: d["homes"][0].__setitem__("pieces", 999), "pieces must be 1..240"),
    ("homes.json", lambda d: d["homes"][0]["zone"]["walls"].append({"x": 0, "z": 4.4, "hx": 9, "hz": 0.1}), "nobody can walk out of it"),
    ("homes.json", lambda d: d["homes"][0]["hangings"][0].__setitem__("yaw", 0.7), "must look straight out of its wall"),
    ("homes.json", lambda d: d["homes"][0]["hangings"][0].__setitem__("x0", -90.0), "lies outside the room"),
    ("homes.json", lambda d: d["halls"].pop(), "'keep' is missing"),
    ("homes.json", lambda d: d["furniture"][0].__setitem__("item", "copper_bar"), "is no item of the kind 'furniture'"),
    ("homes.json", lambda d: d["furniture"][0].__setitem__("item", "ox_wheel"), "Godot makes something else of one"),
    ("homes.json", lambda d: d["furniture"].pop(), "furniture that homes.json does not know"),
    ("homes.json", lambda d: d["furniture"][0].__setitem__("place", "roof"), "place must be stand, rug, wall or top"),
    ("homes.json", lambda d: d["furniture"][0].__setitem__("hang", {"foot": 1, "tall": 1}), "what goes on a wall needs 'hang'"),
    ("npcs.json", lambda d: d.__setitem__("npcs", [n for n in d["npcs"] if n.get("role") != "deedkeeper"]), "no city has a deed-keeper"),
    # Phase 66: delves.
    ("loot.json", lambda d: d["loot_tables"][-1].__setitem__("pools", d["loot_tables"][-1]["pools"] * 9), "at most 8 pools"),
    ("quests.json", lambda d: _in(d, "titles", "deepwalker").__setitem__("tally", "delves"), "nothing counts 'delves'"),
    ("quests.json", lambda d: _in(d, "quests", "tallies_emberhold_slate").__setitem__("giver", "emberhold_herald"), "must have role questgiver, delver or deedkeeper"),
    ("npcs.json", lambda d: _npc(d, "emberhold_delver").__setitem__("role", "digger"), "role must be trainer"),
    ("npcs.json", lambda d: _npc(d, "emberhold_delver").__setitem__("role", "questgiver"), "nobody opens the ways down in 'emberhold'"),
    ("npcs.json", lambda d: _npc(d, "emberhold_delver").__setitem__("x", 90000.0), "position is outside the zone"),
    ("npcs.json", lambda d: _npc(d, "emberhold_delver").__setitem__("x", "bad"), "position is outside the zone"),
    ("delves.json", lambda d: d["places"][0].__setitem__("id", []), "delve place"),
    ("npcs.json", lambda d: _npc(d, "emberhold_delver").__setitem__("stock", [{"item": "bandage"}]), "travel NPCs teach and sell nothing"),
    ("delves.json", lambda d: d.pop("rules"), "delves.rules: must be an object"),
    ("delves.json", lambda d: d["rules"].__setitem__("need_share", 1.5), "need_share is out of range"),
    ("delves.json", lambda d: d["rules"].__setitem__("xp", float("nan")), "'xp' must be a finite number"),
    ("delves.json", lambda d: d["rules"].__setitem__("rooms", 7.5), "'rooms' must be an integer"),
    ("delves.json", lambda d: d["rules"].__setitem__("most_rooms", 5), "most_rooms is out of range"),
    ("delves.json", lambda d: d["rules"].__setitem__("xp_most", 0.01), "xp_most is out of range"),
    ("delves.json", lambda d: d["rules"].__setitem__("most_tallies", 1), "most_tallies is out of range"),
    ("delves.json", lambda d: d["rules"].__setitem__("min_level", 0), "min_level is out of range"),
    ("delves.json", lambda d: d["rules"].__setitem__("twists_at", [1, 0]), "twists_at must be up to 6 depths"),
    ("delves.json", lambda d: d["rules"].__setitem__("twists_at", [5, 1]), "twists_at must rise"),
    ("delves.json", lambda d: d.__setitem__("twists", d["twists"][:2]), "more twists than there are"),
    ("delves.json", lambda d: d["tallies"][0].__setitem__("item", "field_rat"), "delves.tallies: unknown item 'field_rat'"),
    ("delves.json", lambda d: d["tallies"][0].__setitem__("item", "epic_bard"), "must be a quest item one may have many of"),
    ("delves.json", lambda d: d["tallies"].reverse(), "delves.tallies: levels must rise"),
    ("delves.json", lambda d: d.__setitem__("tallies", d["tallies"][1:]), "quest item 'delve_tally_slate' has no 'drops_from'"),
    ("delves.json", lambda d: d["twists"].append(dict(d["twists"][0])), "duplicate delve twist id"),
    ("delves.json", lambda d: _in(d, "twists", "quickened").__setitem__("speed", 9), "speed is out of range"),
    ("delves.json", lambda d: _in(d, "twists", "quickened").__setitem__("sped", 1.2), "unknown keys ['sped']"),
    ("delves.json", lambda d: _in(d, "twists", "crowded").__setitem__("crowd", 4), "crowd is out of range"),
    ("delves.json", lambda d: _in(d, "twists", "falling_roof").__setitem__("clock", 5), "clock is out of range"),
    ("delves.json", lambda d: _in(d, "twists", "falling_roof").pop("clock"), "changes nothing"),
    ("delves.json", lambda d: _in(d, "twists", "lightless").__setitem__("dark", 1), "'dark' must be true or false"),
    ("delves.json", lambda d: _in(d, "twists", "gilded").__setitem__("text", "x" * 161), "text must be 1..160 characters"),
    ("delves.json", lambda d: d.__setitem__("places", d["places"][:3]), "at least 4 are needed"),
    ("delves.json", lambda d: d["places"][0].__setitem__("id", "emberhold"), "is a zone's id"),
    ("delves.json", lambda d: d["places"][0]["theme"].__setitem__("biome", "swamp"), "theme.biome must be one of"),
    ("delves.json", lambda d: d["places"][0]["theme"].__setitem__("fog", "grey"), "theme.fog must be a colour"),
    ("delves.json", lambda d: d["places"][0].__setitem__("columns", 140), "columns must be 0..100"),
    ("delves.json", lambda d: d["places"][0].__setitem__("dais", "yes"), "'dais' must be true or false"),
    ("delves.json", lambda d: d["places"][0]["folk"].append("no_such_mob"), "folk names unknown mob 'no_such_mob'"),
    ("delves.json", lambda d: d["places"][0]["folk"].append("the_rattle_king"), "which is not one of many"),
    ("delves.json", lambda d: d["places"][0]["folk"].append("delve_ward_8"), "'delve_ward_8', which is not one of many"),
    ("delves.json", lambda d: d["places"][0]["folk"].append(d["places"][0]["folk"][0]), "folk names one twice"),
    ("delves.json", lambda d: d["places"][0].__setitem__("folk", ["field_rat"]), "at least 3 kinds of folk"),
    ("delves.json", lambda d: d["places"][0].__setitem__("folk", d["places"][0]["folk"][:6]), "fewer than 3 kinds of folk within"),
    ("delves.json", lambda d: d["places"][0].__setitem__("keepers", []), "needs a keeper"),
    ("delves.json", lambda d: d["places"][0]["keepers"].__setitem__(0, "nobody_8"), "names unknown keeper 'nobody_8'"),
    ("delves.json", lambda d: d["places"][0]["keepers"].__setitem__(0, "field_rat"), "must be named"),
    ("delves.json", lambda d: d["places"][0].__setitem__("keepers", d["places"][1]["keepers"]), "keeps another place already"),
    ("delves.json", lambda d: d["places"][0].__setitem__("keepers", d["places"][0]["keepers"][:2]), "no keeper within"),
    # Phase 76: elder keepers, hoards and what a floor may ask for.
    ("delves.json", lambda d: d["places"][0].__setitem__("elders", []), "needs an elder keeper"),
    ("delves.json", lambda d: d["places"][0].__setitem__("elders", d["places"][0]["elders"][-2:]), "no keeper within"),
    ("delves.json", lambda d: d["places"][0].__setitem__("elders", d["places"][0]["keepers"]), "keeps another place already"),
    ("delves.json", lambda d: d["rules"].__setitem__("goal_share", 2), "goal_share is out of range"),
    ("delves.json", lambda d: d["rules"].pop("elder_every"), "'elder_every' must be an integer"),
    ("delves.json", lambda d: d["goals"].reverse(), "the first must be the hunt"),
    ("delves.json", lambda d: d["goals"][1].__setitem__("id", "race"), "id must be one of hunt"),
    ("delves.json", lambda d: d["goals"][1].__setitem__("text", ""), "text must be 1..160 characters"),
    ("delves.json", lambda d: d.pop("props"), "delves.props: must be an object"),
    ("delves.json", lambda d: d["props"]["wards"].__setitem__(0, "field_rat"), "must be there to be broken"),
    ("delves.json", lambda d: d["props"].__setitem__("captives", []), "'captives' must be a list of mob ids"),
    ("delves.json", lambda d: d["props"].__setitem__("lamp", "field_rat"), "must be a mob nobody can fight"),
    ("delves.json", lambda d: d["hoards"].reverse(), "delves.hoards: levels must rise"),
    ("delves.json", lambda d: d["hoards"].pop(0), "one for every floor with an elder keeper"),
    ("delves.json", lambda d: d["hoards"][0]["mystic"].__setitem__(0, "nothing_much"), "unknown item 'nothing_much'"),
    ("delves.json", lambda d: d["hoards"][0]["mystic"].__setitem__(0, "linen_bandage"), "must be a piece of gear for any class"),
    ("delves.json", lambda d: d["hoards"][0].__setitem__("martial", d["hoards"][1]["martial"]), "lies in two places"),
    # Phase 75: looks and barbers.
    ("looks.json", lambda d: d.pop("restyle"), "coin_per_level must be 0..1000000"),
    ("looks.json", lambda d: d["peoples"].pop("vaelith_male"), "nothing for 'vaelith_male'"),
    ("looks.json", lambda d: d["peoples"].__setitem__("vaelith_child", {}), "no race and gender is called 'vaelith_child'"),
    ("looks.json", lambda d: d["peoples"]["morrok_male"].__setitem__("faces", 6), "there are not 6 faces"),
    ("looks.json", lambda d: d["peoples"]["morrok_male"].__setitem__("faces", 17), "'faces' must be 1..16"),
    ("looks.json", lambda d: d["peoples"]["morrok_male"]["hair"].append(["wig", "Wig"]), "no 'wig' in client/data/looks"),
    ("looks.json", lambda d: d["peoples"]["morrok_male"]["marks"].append(["stroke", "Again"]), "'marks' has one twice"),
    ("looks.json", lambda d: d["peoples"]["morrok_male"]["eyes"].extend([[f"E{i}", "#112233"] for i in range(16)]), "'eyes' must hold 1..16"),
    ("looks.json", lambda d: d["peoples"]["morrok_male"]["skin"].append(["Mauve", "mauve"]), "'mauve' is not a colour"),
    ("looks.json", lambda d: d["peoples"]["morrok_male"]["skin"].append("Mauve"), "each of 'skin' must be two texts"),
    ("companions.json", lambda d: _in(d, "people", "saelith").__setitem__("look", [9, 0, 0, 0, 0, 0, 0]), "its look is not one of its people's"),
    ("companions.json", lambda d: _in(d, "people", "saelith").__setitem__("look", [1, 0]), "look must be 7 numbers"),
    ("npcs.json", lambda d: _npc(d, "emberhold_barber").__setitem__("classes", ["warrior"]), "barbers and stewards sell nothing"),
    # Phase 62: hired companions.
    ("companions.json", lambda d: d.pop("rules"), "companions.rules: must be an object"),
    ("companions.json", lambda d: d["rules"].__setitem__("max_hired", 6), "max_hired must be 1..5"),
    ("companions.json", lambda d: d["rules"].__setitem__("react_max", 0.1), "react_max is out of range"),
    ("companions.json", lambda d: d["rules"].__setitem__("fee_quad", float("nan")), "'fee_quad' must be a finite number"),
    ("companions.json", lambda d: d["lines"].__setitem__("hold", []), "companions.lines.hold: needs at least one line"),
    ("companions.json", lambda d: _in(d, "kinds", "mender").__setitem__("role", "bard"), "role must be tank, healer, caster or archer"),
    ("companions.json", lambda d: _in(d, "kinds", "mender").__setitem__("class", "druid"), "'minor_mending' is not one of its class's abilities"),
    ("companions.json", lambda d: _in(d, "kinds", "mender")["uses"]["heal"].reverse(), "heal: list them weakest first"),
    ("companions.json", lambda d: _in(d, "kinds", "mender")["uses"].__setitem__("heal", ["sanctified_recovery"]), "has nothing to do its work with at min_level"),
    ("companions.json", lambda d: _in(d, "kinds", "mender")["uses"]["nuke"].append("no_such_spell"), "unknown ability 'no_such_spell'"),
    ("companions.json", lambda d: _in(d, "kinds", "shieldbearer")["uses"].pop("taunt"), "a tank needs a taunt at min_level"),
    ("companions.json", lambda d: _in(d, "kinds", "shieldbearer")["uses"]["strike"].insert(0, "iron_challenge"), "does not do what a strike must"),
    ("companions.json", lambda d: _in(d, "kinds", "bowhand")["uses"].__setitem__("song", []), "unknown use 'song'"),
    ("companions.json", lambda d: _in(d, "kinds", "bowhand").__setitem__("hp_mult", 0), "hp_mult must be over 0"),
    ("companions.json", lambda d: _in(d, "kinds", "bowhand").__setitem__("seen_in", "no_such_coat"), "seen_in must be something worn on the chest"),
    ("companions.json", lambda d: _in(d, "people", "saelith").__setitem__("id", ""), "companion id '' must be 1-32 chars"),
    ("spells.json", lambda d: _in(d, "spells", "minor_mending").__setitem__("effects", None), "'minor_mending' does not do what a heal must"),
    ("companions.json", lambda d: _in(d, "people", "saelith").__setitem__("kind", "piper"), "unknown kind 'piper'"),
    ("companions.json", lambda d: _in(d, "people", "saelith").__setitem__("race", "deepkin"), "a deepkin cannot be a wizard"),
    ("companions.json", lambda d: _in(d, "people", "saelith").__setitem__("zone", "greenmeadow"), "no recruiter stands in 'greenmeadow'"),
    ("companions.json", lambda d: _in(d, "people", "saelith").__setitem__("greeting", ""), "text and greeting must be 1..160"),
    ("companions.json", lambda d: _in(d, "people", "saelith").__setitem__("id", "caladrin"), "duplicate companion id 'caladrin'"),
    ("companions.json", lambda d: [p.__setitem__("zone", "emberhold") for p in d["people"]], "a recruiter offers 1..16 people"),
    ("npcs.json", lambda d: _npc(d, "emberhold_recruiter").__setitem__("classes", ["warrior"]), "recruiters, heralds, barbers and stewards sell nothing"),
    ("social.json", lambda d: d["group"].__setitem__("max_members", 7), "max_members must be 2..6"),
    ("social.json", lambda d: d["raid"].__setitem__("health_per_extra", 1.5), "social.raid.health_per_extra must be 0..1"),
    ("social.json", lambda d: d["raid"].__setitem__("damage_per_extra", 0.2), "social.raid.damage_per_extra must be 0..0.1"),
    ("social.json", lambda d: d["raid"].__setitem__("damage_most", "much"), "damage_most"),
    ("social.json", lambda d: d["raid"].__setitem__("damage_most", 3), "social.raid.damage_most must be 0..2"),
    ("social.json", lambda d: d["group"].__setitem__("max_members", 5), "group must be 1..5"),
    ("social.json", lambda d: d["guild"]["ranks"][1]["permissions"].append("disband"), "only the leader may disband"),
    ("social.json", lambda d: d["guild"]["ranks"][0]["permissions"].remove("motd"), "must hold every permission"),
    ("social.json", lambda d: d["guild"].update(bank_slots=65), "bank_slots must be 1..64"),
    ("social.json", lambda d: d["guild"].update(bank_log=101), "bank_log must be 1..100"),
    ("social.json", lambda d: d["guild"]["bank_more"][1].update(slots=60), "more slots than the one before it"),
    ("social.json", lambda d: d["guild"]["bank_more"][-1].update(slots=129), "128 at most"),
    ("social.json", lambda d: d["guild"]["bank_more"][0].update(cost=0), "each must cost something"),
    ("social.json", lambda d: d["guild"]["bank_more"][0].update(cost=1000000001), "1000000000 copper at most"),
    ("social.json", lambda d: d["chat"]["channels"].pop("ooc"), "channels.ooc: missing"),
    ("social.json", lambda d: d["filter"]["words"].append("two words"), "must be 1-32 ASCII letters"),
    ("social.json", lambda d: d.__setitem__("group", {}), "social.group: 'max_members' must be an integer"),
    ("social.json", lambda d: d["raid"].__setitem__("max_groups", 13), "social.raid.max_groups must be 2..12"),
    # Phase 37: the towns' barks.
    # Phase 64: companions' talk on the road
    ("companions.json", lambda d: d["talk"][0].__setitem__("who", ["shieldbearer"]), "'who' must name two speakers"),
    ("companions.json", lambda d: d["talk"][0].__setitem__("who", ["shieldbearer", "nobody"]), "nobody is called 'nobody'"),
    ("companions.json", lambda d: d["talk"][0].__setitem__("where", "sea"), "where must be any, wild, dungeon, town or night"),
    ("companions.json", lambda d: d["talk"][0].__setitem__("lines", ["Well."]), "needs 2..4 lines"),
    ("companions.json", lambda d: d["talk"][0]["lines"].__setitem__(1, ""), "each line must be 1..160"),
    ("companions.json", lambda d: d["rules"].__setitem__("talk_max", 100), "talk_max is out of range"),
    # Phase 64: the group board
    ("social.json", lambda d: d.pop("board"), "social.board: must be an object"),
    ("social.json", lambda d: d["board"].__setitem__("notice_seconds", 5), "board.notice_seconds must be 60..86400"),
    ("social.json", lambda d: d["board"].__setitem__("ask_seconds", 4000), "board.ask_seconds must be 10..3600"),
    ("social.json", lambda d: d["board"].__setitem__("text_max", 200), "board.text_max must be 0..160"),
    ("social.json", lambda d: d["board"].__setitem__("cry_seconds", [90, 45]), "board.cry_seconds must be [min, max]"),
    ("social.json", lambda d: d["board"]["cries"].append("Hear this! {name}!"), "must name {name} and {what} once each"),
    ("social.json", lambda d: d["board"]["cries"].append("Hear this! {name} seeks {what} with {whom}!"), "may hold no placeholder but {name} or {what}"),
    ("social.json", lambda d: d["board"]["cries"].append("{name} seeks {what}\ud800"), "must be valid text"),
    ("social.json", lambda d: d["board"].__setitem__("cries", []), "a herald, and social.board has no cries"),
    ("social.json", lambda d: d["board"]["roles"]["tank"].append("squire"), "roles.tank: unknown class 'squire'"),
    ("social.json", lambda d: d["board"]["roles"]["support"].remove("bard"), "class 'bard' has no part to take"),
    ("social.json", lambda d: d["board"]["roles"].__setitem__("cook", ["bard"]), "roles: unknown role 'cook'"),
    ("npcs.json", lambda d: _npc(d, "emberhold_herald").__setitem__("sells", ["bandage"]), "barbers and stewards sell nothing"),
    ("social.json", lambda d: d.pop("town"), "social.town: must be an object"),
    ("social.json", lambda d: d["town"].__setitem__("fear_radius", 0), "social.town.fear_radius must be 1..100"),
    ("social.json", lambda d: d["town"].__setitem__("hide_seconds", [60, 30]), "hide_seconds must be [min, max] with 1 <= min <= max"),
    ("social.json", lambda d: d["town"]["barks"][0].__setitem__("every", [5, 10]), "every must be [min, max] seconds with 10 <= min"),
    ("social.json", lambda d: d["town"]["barks"][0]["hail"].append("Hello, {name}."), "may hold no placeholder but {player}"),
    ("social.json", lambda d: d["town"]["barks"][0]["day"].append("Hello, {player}."), "only hail and warn lines name the player"),
    ("social.json", lambda d: d["town"]["barks"][0]["day"].append("x" * 201), "must be 1-200 characters"),
    ("social.json", lambda d: d["town"]["barks"].append(dict(d["town"]["barks"][0])), "is listed twice"),
    ("social.json", lambda d: d["town"]["barks"][0].__setitem__("dusk", ["Evening."]), "unknown key 'dusk'"),
    ("social.json", lambda d: d["town"]["barks"][0]["hail"].append("Hi {pla{player}yer}."), "may hold no placeholder but {player}"),
    ("social.json", lambda d: d["town"]["barks"][0]["day"].append("\ud800"), "must be valid text"),
    ("social.json", lambda d: d["town"].__setitem__("hide_seconds", [30, 10**400]), "'hide_seconds' must be [min, max] seconds"),
    ("social.json", lambda d: d["town"].__setitem__("bark_radius", 10**400), "'bark_radius' must be a finite number"),
    ("mobs.json", lambda d: next(m for m in d["mobs"] if m.get("civilian")).__setitem__("barks", "nobody"), "unknown barks 'nobody'"),
    # Phase 47: what townsfolk carry about.
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "carry_tray").__setitem__("grip", "teeth"), "grip may only be 'sides', 'hang', 'tool', 'food', 'hammer', 'tongs', 'scrub' or 'linen'"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "bow_on_back").__setitem__("grip", "sides"), "grip may only be 'sides', 'hang', 'tool', 'food', 'hammer', 'tongs', 'scrub' or 'linen'"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "carry_bucket").pop("attach_point"), "is held at attach_point main_hand"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "carry_brush").__setitem__("attach_point", "tail"), "is held at attach_point main_hand"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "pf_farmer").__setitem__("in_hands", ["pitchfork"]),
     "in_hands node 'pitchfork' is not a mesh node"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "pf_farmer").__setitem__("in_hands", ["attach-righthand"]),
     "in_hands node 'attach-righthand' is not a mesh node"),  # (an empty node the hoe hangs from)
    ("mobs.json", lambda d: _mob(d, "emberhold_porter").__setitem__("barks", "brigand_camp"), "it may carry only one kind"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "pf_farmer").__setitem__("in_hands", "hoe"), "in_hands must be an array"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "eb_ogre").__setitem__("wields", ["Club"]), "wields node 'Club' is not a mesh node"),
    ("mobs.json", lambda d: _mob(d, "emberhold_porter").__setitem__("loads", ["carry_anvil"]), "load 'carry_anvil': unknown item visual"),
    ("mobs.json", lambda d: _mob(d, "emberhold_porter").__setitem__("loads", ["sword_basic"]), "load 'sword_basic': its visual's slot must be carry"),
    ("mobs.json", lambda d: _mob(d, "emberhold_porter").__setitem__("loads", ["carry_sack", "carry_sack"]), "at most 8 loads, each listed once"),
    ("mobs.json", lambda d: _mob(d, "emberhold_porter").__setitem__("loads", "carry_sack"), "loads"),
    ("mobs.json", lambda d: _mob(d, "emberhold_porter").__setitem__("keeps_load", True), "keeps_load needs exactly one load"),
    ("mobs.json", lambda d: _mob(d, "emberhold_porter").__setitem__("keeps_load", "yes"), "'keeps_load' must be true or false"),
    ("mobs.json", lambda d: _mob(d, "emberhold_watchman").__setitem__("loads", ["carry_sack"]), "only townsfolk (civilian) carry loads"),
    ("mobs.json", lambda d: _mob(d, "emberhold_porter").__setitem__("model", "pf_wolf"), "carries loads about, but model 'pf_wolf'"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("set_down"))["set_down"].append("For {player}."),
     "only hail and warn lines name the player"),
    # Phase 46: hawkers, porters and who a quest may send you to talk to.
    # Phase 50: mounts for sale at the rail, and the campfires.
    ("npcs.json", lambda d: _npc(d, "emberhold_bristleback").__setitem__("offers", "cloth_cap"), "which is not a mount's item"),
    ("npcs.json", lambda d: _npc(d, "emberhold_bristleback").__setitem__("model", "pf_wolf"), "must have the model of the mount"),
    ("npcs.json", lambda d: _npc(d, "emberhold_bristleback").__setitem__("keeper", "thornwood_stablemaster_corran"), "must be a vendor who stands in its zone"),
    ("npcs.json", lambda d: _npc(d, "emberhold_stablemaster_corran")["stock"].pop(0), "does not sell 'bristleback_saddle'"),
    ("npcs.json", lambda d: _npc(d, "emberhold_stablemaster_corran").__setitem__("x", 140.0), "stands too far away to trade"),
    ("zones/scenes/emberhold.json", lambda d: d["npcs"].append({"id": "emberhold_stablemaster_corran", "x": 140.0, "z": 6.0, "yaw": 0.0}), "stands too far away to trade"),
    ("item_effects.json", lambda d: d.__setitem__("effects", None), "which is not a mount's item"),
    ("npcs.json", lambda d: _npc(d, "emberhold_bristleback").__setitem__("z", 10.5), "no pen's rail is in front of it"),
    ("npcs.json", lambda d: _npc(d, "emberhold_bristleback").__setitem__("yaw", 3.1416), "no pen's rail is in front of it"),
    ("npcs.json", lambda d: _npc(d, "emberhold_bristleback").__setitem__("yaw", float("inf")), "need numbers for x, z and yaw"),
    ("npcs.json", lambda d: _npc(d, "emberhold_bristleback").__setitem__("offers", ["bristleback_saddle"]), "needs text for its offers"),
    ("npcs.json", lambda d: _npc(d, "emberhold_forge").__setitem__("offers", "bristleback_saddle"), "only a mount for sale names what it offers"),
    ("npcs.json", lambda d: _npc(d, "emberhold_stablemaster_corran").__setitem__("keeper", "emberhold_stablemaster_corran"), "only a mount for sale names what it offers"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("stoke")).pop("stoke"), "needs stoke lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("wake")).pop("wake"), "needs wake lines"),
    ("environments.json", lambda d: d["daylight"]["keys"][0].__setitem__("fires", 1.5), "fires"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler").__setitem__("walks", "nobody"), "walks as unknown mob 'nobody'"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler").__setitem__("walks", 7), "walks must be the id of a townsperson"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler").__setitem__("walks", "emberhold_watchman"), "which is not a townsperson"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler").__setitem__("name", "Somebody Else"), "must have the name of 'emberhold_hawker'"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler").__setitem__("zone", "thornwood"), "must have exactly one 'emberhold_hawker'"),
    ("npcs.json", lambda d: _npc(d, "emberhold_banker_odell").__setitem__("walks", "emberhold_merchant"), "only vendors and quest givers walk"),
    ("npcs.json", lambda d: _npc(d, "emberhold_carrier").update(walks="emberhold_hawker", name="Jory Pepperday"), "is already another NPC of its zone"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler")["tray"].__setitem__("lines", 13), "a tray shows 1..16 lines"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler").__setitem__("tray", 4), "tray must be an object"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler")["tray"]["wares"][0].__setitem__("item", "no_such"), "no_such"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler")["tray"]["wares"][0].__setitem__("restock", 0), "restock"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler")["tray"]["wares"].__setitem__(1, _npc(d, "emberhold_peddler")["tray"]["wares"][0]), "twice"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler").pop("tray"), "a vendor needs 1..128 stock lines"),
    ("npcs.json", lambda d: _npc(d, "captain_brack").__setitem__("tray", _npc(d, "emberhold_peddler")["tray"]), "only vendors carry a tray"),
    ("quests.json", lambda d: _rounds(d)["steps"][0].__setitem__("npc", "emberhold_auctioneer_mirabel"), "must have role questgiver, vendor, banker or binder"),
    ("quests.json", lambda d: _rounds(d).__setitem__("giver", "emberhold_peddler"), "must have role questgiver"),
    ("quests.json", lambda d: _rounds(d)["steps"][0].__setitem__("item", "small_sack"), "a quest cannot ask for a bag ('small_sack')"),
    ([("quests.json", lambda d: _rounds(d)["steps"][0].__setitem__("item", "small_sack")),
      ("items.json", lambda d: next(i for i in d["items"] if i["id"] == "small_sack").__setitem__("bag_slots", None))], None, "bag"),
    ("social.json", lambda d: d["town"].__setitem__("deal_seconds", 0), "deal_seconds"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("hawk"))["hawk"].append("Buy it, {player}!"), "may hold no placeholder but {ware}"),
    ("social.json", lambda d: d["town"]["barks"][0]["day"].append("Buy {ware}!"), "may hold no placeholder (only"),
    # Phase 51: townsfolk buy at the tray, and the hawker hands it over.
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "emberhold_folk").pop("buy"), "has no buy lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "thornwood_traders").pop("sell"), "has no sell lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "cragmouth_traders").pop("buy"), "has no buy lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("buy"))["buy"].append("One for {player}."), "may hold no placeholder but {ware}"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("sell"))["sell"].append("Sold {ware}}!"), "may hold no placeholder but {ware}"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("sell"))["sell"].append(7), "sell"),
    # Phase 52: townsfolk stop for a word on their rounds.
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "emberhold_folk").pop("greet"), "has no greet lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "thornwood_traders").pop("gossip"), "has no gossip lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "cragmouth_folk").pop("answer"), "has no answer lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "cragmouth_traders").pop("part"), "has no part lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("gossip"))["gossip"].append("Have you heard, {player}?"), "may hold no placeholder (only"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("part"))["part"].append(""), "part"),
    # Phase 53: townsfolk pass on what they saw happen.
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "emberhold_folk")["news"].pop("fight"), "has no news.fight.saw lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "thornwood_traders")["news"]["warned"].pop("heard"), "has no news.warned.heard lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b["id"] == "cragmouth_folk")["news"]["sold_out"].__setitem__("saw", []), "has no news.sold_out.saw lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("news"))["news"]["fight"]["saw"].append("{name} took the {ware}!"), "may hold no placeholder but {name}"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("news"))["news"]["sold_out"]["heard"].append("{player} bought it."), "may hold no placeholder but {name} or {ware}"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("news"))["news"].__setitem__("brawl", {"saw": ["A brawl!"]}), "unknown kind 'brawl'"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("news"))["news"]["warned"].__setitem__("told", ["x"]), "unknown key 'told'"),
    ("social.json", lambda d: d["town"].__setitem__("news_seconds", 30), "news_seconds must be 60..86400"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("news"))["news"]["fight"]["heard"].append("The watch fought something."), "must say who it was about ({name})"),
    # Phase 55: supper by the fire.
    ("social.json", lambda d: _meal(d).__setitem__("cook", "cook_stew"), "meal cook: unknown item visual 'cook_stew'"),
    ("social.json", lambda d: _meal(d).__setitem__("cook", "stock_game"), "meal cook 'stock_game': its slot must be cook"),
    ("social.json", lambda d: _meal(d).__setitem__("cook", ""), "cook must not be empty"),
    ("social.json", lambda d: _meal(d).__setitem__("portion", "portion_pie"), "meal portion: unknown item visual 'portion_pie'"),
    ("social.json", lambda d: _meal(d).__setitem__("portion", "stock_game"), "meal portion 'stock_game': its slot must be carry"),
    ("social.json", lambda d: _meal(d).__setitem__("portion", "carry_game"), "a portion is eaten from one hand (grip 'food')"),
    ("social.json", lambda d: _meal(d).__setitem__("portion", "x" * 33), "meal portion must be an item visual id of 1-32 characters"),
    ("social.json", lambda d: _meal(d).__setitem__("serve", []), "meal serve needs at least one line"),
    ("social.json", lambda d: _meal(d).__setitem__("say", ["Supper for {player}."]), "meal say line 'Supper for {player}.'"),
    ("social.json", lambda d: _meal(d).__setitem__("taste", "salty"), "unknown key 'taste'"),
    ("social.json", lambda d: _meal(d).__setitem__("breakfast", "eggs"), "breakfast: must be an object"),
    ("social.json", lambda d: _meal(d)["breakfast"].__setitem__("kept", "stock_crumbs"), "breakfast kept: unknown item visual 'stock_crumbs'"),
    ("social.json", lambda d: _meal(d)["breakfast"].__setitem__("kept", "portion_meat"), "breakfast kept 'portion_meat': its slot must be stock"),
    ("social.json", lambda d: _meal(d)["breakfast"].__setitem__("kept", ""), "kept must not be empty"),
    ("social.json", lambda d: _meal(d)["breakfast"].__setitem__("kept", "x" * 33), "meal breakfast kept must be an item visual id of 1-32 characters"),
    ("social.json", lambda d: _meal(d)["breakfast"].__setitem__("serve", []), "meal breakfast serve needs at least one line"),
    ("social.json", lambda d: _meal(d)["breakfast"].__setitem__("say", ["Morning, {player}."]), "meal breakfast say line 'Morning, {player}.'"),
    ("social.json", lambda d: _meal(d)["breakfast"].__setitem__("eggs", 2), "unknown key 'eggs'"),
    ("social.json", lambda d: d["camp"].__setitem__("breakfast_seconds", [40, 20]), "camp.breakfast_seconds must be [min, max]"),
    ("social.json", lambda d: d["camp"].pop("breakfast_seconds"), "breakfast_seconds"),
    # Phase 58: the watch nodding off.
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("startle")).pop("startle"), "needs startle lines"),
    ("social.json", lambda d: d["camp"].__setitem__("nod_from", 1.5), "camp.nod_from must be a number 0..1"),
    ("social.json", lambda d: d["camp"].pop("nod_from"), "camp.nod_from must be a number 0..1"),
    ("social.json", lambda d: d["camp"].__setitem__("nod_seconds", [30, 10]), "camp.nod_seconds must be [min, max]"),
    ("social.json", lambda d: d["camp"].__setitem__("nod_gap_seconds", [1, 4000]), "camp.nod_gap_seconds must be [min, max]"),
    ("social.json", lambda d: _camp_find(d, "brigand_camp", "carry_game").__setitem__("meal", ["cook_spit"]), "meal: must be an object"),
    ("social.json", lambda d: _camp_find(d, "brigand_camp", "carry_game").pop("left"), "meal needs a left visual"),
    ("social.json", lambda d: _camp_find(d, "giant_camp", "carry_rock").__setitem__("meal", dict(_meal(d))), "a find one sits on is no meal"),
    ("social.json", lambda d: d["camp"].__setitem__("cook_seconds", [30, 10]), "social.camp.cook_seconds must be [min, max] with 1"),
    ("social.json", lambda d: d["camp"].__setitem__("supper_seconds", [0, 700]), "social.camp.supper_seconds must be [min, max] with 1"),
    ("social.json", lambda d: d["camp"].pop("supper_seconds"), "'supper_seconds' must be [min, max] seconds"),
    ("models.json", lambda d: _visual(d, "portion_meat").pop("attach_point"), "a thing held in one hand (grip 'food') is held at attach_point main_hand"),
    ("models.json", lambda d: _visual(d, "cook_spit").__setitem__("grip", "food"), "grip may only be 'sides', 'hang', 'tool', 'food', 'hammer', 'tongs', 'scrub' or 'linen', on a carry visual"),
    ("models.json", lambda d: _visual(d, "cook_pot").__setitem__("slot", "stew"), "slot must be one of main_hand, off_hand, back, head, carry, stock, ware, cook"),
    ("items.json", lambda d: next(i for i in d["items"] if i.get("visual")).__setitem__("visual", "cook_pot"), "cooks over a camp's fire, it is not worn"),
    ("models.json", lambda d: _visual(d, "carry_game").__setitem__("grip", "food"), "a thing held in one hand (grip 'food') is held at attach_point main_hand"),
    # Phase 54: seeing to the animals.
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"].pop(), "needs one task (or null) for each of its 8 points"),
    ("zones/emberhold.json", lambda d: _groom_round(d).__setitem__("linger", False), "has tasks: it must linger at its points"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][0].__setitem__("hold", "carry_keg"), "holds 'carry_keg', which is not one of"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][3].__setitem__("then", "carry_tray"), "then carries 'carry_tray', which is not one of"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][0].__setitem__("say", "sing"), "says 'sing', which its barks have no chores list for"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][1].__setitem__("work", 0), "work must be 1..60 seconds"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][1].__setitem__("work", 10**400), "work must be 1..60 seconds"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][1].__setitem__("face", [10**308, 0]), "must face something 0.3..3 m from its point"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][0].__setitem__("face", [d["spawns"][0]["x"], -90.0]), "must face something 0.3..3 m from its point"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][0].__setitem__("face", [_groom_round(d)["route"][0][0], _groom_round(d)["route"][0][1] - 1.0]), "faces nothing solid"),
    ("zones/emberhold.json", lambda d: _groom_round(d)["tasks"][2].__setitem__("sing", True), "unknown key 'sing'"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("chores"))["chores"].__setitem__("fill", []), "chores.fill must hold 1..32 lines"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("chores"))["chores"]["brush"].append("Easy, {player}."), "chores.brush line"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("chores"))["chores"].__setitem__("Fill Up", ["Up."]), "chores key 'Fill Up' must be"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "carry_bucket").__setitem__("attach_point", "head"), "is held at attach_point main_hand"),
    ("mobs.json", lambda d: _mob(d, "emberhold_groom").__setitem__("model", "pf_wolf"), "has no attachment point for"),
    ("mobs.json", lambda d: _mob(d, "emberhold_groom").__setitem__("model", "spider"), "which model 'spider' has no attachment point for"),
    ("mobs.json", lambda d: _mob(d, "emberhold_groom").__setitem__("barks", []), "says 'fill', which its barks have no chores list for"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("carry", "carry_bucket"), "a find is carried home in both arms"),
    # Phase 40: guards warn off.
    ("social.json", lambda d: d["town"].__setitem__("warn_seconds", 1), "social.town.warn_seconds must be 2..60"),
    ("social.json", lambda d: d["town"].__setitem__("warn_forget_seconds", -1), "social.town.warn_forget_seconds must be 0..3600"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("warn"))["warn"].append("Go, {name}."), "may hold no placeholder but {player}"),
    # Phase 39: wild camps.
    ("social.json", lambda d: d.pop("camp"), "social.camp: must be an object"),
    ("social.json", lambda d: d["camp"].__setitem__("seat_radius", 0.5), "social.camp.seat_radius must be 1.5..8"),
    ("social.json", lambda d: d["camp"].__setitem__("doze_aggro_mult", 2), "social.camp.doze_aggro_mult must be 0..1"),
    ("social.json", lambda d: d["camp"].__setitem__("rouse_seconds", 10**400), "'rouse_seconds' must be a finite number"),
    ("social.json", lambda d: d["camp"].__setitem__("snore", True), "social.camp: unknown key 'snore'"),
    # Phase 41: day errands.
    ("social.json", lambda d: d["camp"].__setitem__("errand_gap_seconds", [5, 60]), "social.camp.errand_gap_seconds must be [min, max] with 10"),
    ("social.json", lambda d: d["camp"].__setitem__("errand_distance", [30, 20]), "social.camp.errand_distance must be [min, max] with 8"),
    ("social.json", lambda d: d["camp"].pop("errand_linger_seconds"), "'errand_linger_seconds' must be [min, max] seconds"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("errand"))["errand"].append("Off to rob {player}."),
     "only hail and warn lines name the player"),
    # Phase 43: what a camp's errand-goer brings home.
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("carry", "carry_anvil"),
     "find 'carry_anvil': unknown item visual"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("carry", "sword_basic"),
     "its visual's slot must be carry"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("home", []),
     "needs at least one home line"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][1]["home"].append("This is for you, {player}."),
     "only hail and warn lines name the player"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds")).pop("errand"),
     "has finds but no errand lines"),
    ("items.json", lambda d: next(i for i in d["items"] if i.get("visual")).__setitem__("visual", "carry_sack"),
     "is carried in the arms, not worn"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "carry_rock").__setitem__("slot", "arms"),
     "slot must be one of main_hand, off_hand, back, head, carry"),
    # Phase 44: what is left by the fire.
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("left", "stock_anvil"),
     "unknown left visual 'stock_anvil'"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("left", "carry_sack"),
     "its left visual's slot must be stock"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("left", 7),
     "'left' must be a string"),
    ("items.json", lambda d: next(i for i in d["items"] if i.get("visual")).__setitem__("visual", "stock_sack"),
     "is left by a camp's fire, not worn"),
    ("social.json", lambda d: d["camp"].__setitem__("stock_seconds", [900, 480]), "social.camp.stock_seconds must be [min, max] with 10"),
    ("social.json", lambda d: d["camp"].__setitem__("stock_piles", 8), "social.camp.stock_piles must be 0..7"),
    ("social.json", lambda d: d["camp"].__setitem__("stock_pile_max", 2.5), "'stock_pile_max' must be an integer"),
    ("social.json", lambda d: d["camp"].__setitem__("stock_radius", 3.5), "stock_radius must be at least seat_radius + 1.5"),
    ("social.json", lambda d: d["camp"].__setitem__("stock_radius", 25.0), "stock_radius must be at least seat_radius + 1.5"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "stock_rock").__setitem__("scale", [1, 2, 1]),
     "a stock or cook visual's scale must be a single number"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "cook_pot").__setitem__("scale", [1, 2, 1]),
     "a stock or cook visual's scale must be a single number"),
    # Phase 48: what lies by the fire put to use, and loads left lying.
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("use", "burn"), "use must be feed, work or sit"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].__setitem__("use", "sit"), "has no seat to sit on"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].pop("left"), "use needs a left visual"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0].pop("use"), "say needs a use"),
    ("social.json", lambda d: next(b for b in d["town"]["barks"] if b.get("finds"))["finds"][0]["say"].append("For {player}."), "say line 'For {player}.'"),
    ("social.json", lambda d: d["camp"].__setitem__("use_gap_seconds", [1, 5]), "social.camp.use_gap_seconds must be [min, max] with 5"),
    ("social.json", lambda d: d["camp"].__setitem__("use_seconds", [20, 10]), "social.camp.use_seconds must be [min, max] with 1"),
    ("social.json", lambda d: d["camp"].__setitem__("fire_high_seconds", 0), "social.camp.fire_high_seconds must be 1..3600"),
    ("social.json", lambda d: d["camp"].pop("fire_high_seconds"), "'fire_high_seconds' must be a finite number"),
    ("social.json", lambda d: d["town"].__setitem__("load_seconds", [0, 540]), "social.town.load_seconds must be [min, max] with 10"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "stock_rock").__setitem__("seat", -1), "seat must be a height of 0..3"),
    ("models.json", lambda d: next(v for v in d["item_visuals"] if v["id"] == "carry_sack").__setitem__("seat", 0.4), "seat must be a height of 0..3"),
    ("zones/saltmarsh_fens.json", lambda d: next(s for s in d["spawns"] if s.get("camp")).__setitem__("patrol", {"route": [[0, 0], [5, 0]]}),
     "stays at its fire (no patrol)"),
    ("zones/saltmarsh_fens.json", lambda d: next(s for s in d["spawns"] if s.get("camp")).__setitem__("hours", "night"),
     "is out at every hour (hours any)"),
    ("zones/saltmarsh_fens.json", lambda d: next(s for s in d["spawns"] if s.get("camp")).__setitem__("count", 9), "sleeps at most 8 round its fire"),
    ("zones/saltmarsh_fens.json", lambda d: next(s for s in d["spawns"] if s.get("camp")).__setitem__("camp", "yes"), "camp must be true or false"),
    ("zones/saltmarsh_fens.json", lambda d: (lambda s: d.setdefault("obstacles", []).append({"x": s["x"] + 2.8, "z": s["z"], "radius": 0.6}))(
        next(s for s in d["spawns"] if s.get("camp"))), "seat 0 is outside the zone or inside a wall or obstacle"),
    ("social.json", lambda d: d["raid"].__setitem__("lockout_hours", 400), "social.raid.lockout_hours must be 0..336"),
    ("social.json", lambda d: d["raid"].__setitem__("evict_seconds", 1), "social.raid.evict_seconds must be 5..600"),
    ("quests.json", lambda d: next(q for q in d["quests"] if q["id"] == "letter_to_thornwood")["give"][0].__setitem__("count", 0),
     "given counts must be 1..100"),
    ("items.json", lambda d: next(i for i in d["items"] if i["id"] == "sealed_letter").pop("no_trade"),
     "items handed out on accepting must be no-trade"),
    ("items.json", lambda d: next(i for i in d["items"] if i["id"] == "sealed_letter").__setitem__("value", 5),
     "items handed out on accepting must have no vendor value"),
    ([("items.json", lambda d: next(i for i in d["items"] if i["id"] == "sealed_letter").__setitem__("lore", True)),
      ("quests.json", lambda d: next(q for q in d["quests"] if q["id"] == "letter_to_thornwood")["rewards"].__setitem__(
          "items", [{"item": "sealed_letter", "count": 1}]))],
     None, "may be granted only once, one at a time"),
    ("quests.json", lambda d: next(q for q in d["quests"] if q["id"] == "epic_warrior_3")["rewards"]["items"][0].__setitem__("count", 2),
     "may be granted only once, one at a time"),
    ("npcs.json", lambda d: next(n for n in d["npcs"] if n.get("id") == "saltmarsh_soulbinder").__setitem__("zone", "emberwyrm_lair"),
     "nobody may bind in a raid dungeon"),
    ("mobs.json", lambda d: next(m for m in d["mobs"] if m["id"] == "ashen_acolyte")["specials"].append(
        {"type": "support", "effect": "firebolt_30", "every": 10, "range": 20}), "support casts a friendly mob spell"),
    ("mob_spells.json", lambda d: next(s for s in d["spells"] if s["id"] == "mend_30").__setitem__("effects", [{"type": "damage", "base": 5}]),
     "heals and buffs only"),
    ("effects.json", lambda d: d.__setitem__("projectile", "heal"), "this needs projectile"),
    ("effects.json", lambda d: d["screen"]["low_health"].__setitem__("threshold", -1), "screen.low_health.threshold"),
    ("effects.json", lambda d: d["screen"]["level_up"].__setitem__("strength", None), "screen.level_up.strength"),
    ("effects.json", lambda d: d["effects"]["hit"].__setitem__("size", None), "size must be"),
    # Phase 22: lines, deliveries, areas, trails and the new effect options.
    ("effects.json", lambda d: d["lines"].__setitem__("no_such_line", {"impact": "hit"}), "not the stack_group"),
    ("spells.json", lambda d: d["spells"][0].__setitem__("stack_group", ["wizard_fire"]), "stack_group must be"),
    ("effects.json", lambda d: d["lines"]["wizard_fire"].__setitem__("projectile", "hit"), "this needs projectile or beam or strike"),
    ("effects.json", lambda d: d.__setitem__("area", "hit"), "this needs area"),
    ("effects.json", lambda d: d["effects"]["hit"].__setitem__("sprite", "fireworks"), "sprite 'fireworks' is not"),
    ("effects.json", lambda d: d["effects"]["fire_hit"].__setitem__("ramp", ["#ffffff"]), "a ramp must be a list of 2..8"),
    ("effects.json", lambda d: d["effects"]["dispel"].__setitem__("ramp", "school"), "'ramp' only applies"),
    ("effects.json", lambda d: d["school_sprites"].__setitem__("fire", "school"), "school_sprites.fire"),
    ("effects.json", lambda d: d["effects"]["hit"].__setitem__("sprite", []), "sprite '[]' is not"),
    ("effects.json", lambda d: d["school_sprites"].__setitem__("cold", {}), "school_sprites.cold"),
    ("audio.json", lambda d: d["effects"].__setitem__("no_such_effect", "thunder"), "'no_such_effect' is not an effect"),
    ("audio.json", lambda d: d["effects"].__setitem__("lightning", "no_such_sound"), "audio.json effects.lightning"),
    ("audio.json", lambda d: d["events"]["thunder"].__setitem__("loop", True), "'thunder' must not loop"),
    ("effects.json", lambda d: d["trails"].__setitem__("lunge", {"color": "#ffffff"}), "unknown trail 'lunge'"),
    ("effects.json", lambda d: d["trails"]["swing"].__setitem__("length", 5), "trails.swing.length"),
    ("effects.json", lambda d: d["effects"]["meteor"].__setitem__("from", "below"), "from must be 'sky'"),
    ("effects.json", lambda d: d["effects"]["hit"].__setitem__("jagged", True), "'jagged' only applies"),
    ("effects.json", lambda d: d["effects"]["prismatic"].__setitem__("colors", ["#ffffff"]), "colors must be a list"),
    ("effects.json", lambda d: d["effects"]["ice_shards"].__setitem__("count", 20), "at most 8 shards"),
    ("effects.json", lambda d: d["effects"]["ice_shards"].__setitem__("count", 9.0), "at most 8 shards"),
    ("audio.json", lambda d: d["music"].__setitem__("default", []), "an empty list names no event"),
    ("audio.json", lambda d: d["combat_music"].__setitem__("event", [d["combat_music"]["event"]]), "must be one event name"),
    ("environments.json", lambda d: d["biomes"]["meadow"]["ground"].__setitem__("base", "marble"), "'marble' is not a texture"),
    ("environments.json", lambda d: d["biomes"]["bog"]["sky"].__setitem__("cover", 2), "cover must be 0.0..1.0"),
    # Phase 29: dungeon architecture.
    ("environments.json", lambda d: d["biomes"]["crypt"]["architecture"].__setitem__("style", "baroque"), "style 'baroque' must be one of"),
    ("environments.json", lambda d: d["biomes"]["mine"]["architecture"].__setitem__("lights", "neon"), "lights 'neon' must be one of"),
    ("environments.json", lambda d: d["default"]["architecture"].__setitem__("trim", "marble"), "trim 'marble' is not a texture"),
    ("environments.json", lambda d: d["biomes"]["crypt"]["architecture"].__setitem__("seal", "bone"), "seal must be #rrggbb"),
    ("environments.json", lambda d: d["biomes"]["ruin"]["architecture"].__setitem__("ruined", 1.5), "ruined must be 0.0..0.9"),
    ("environments.json", lambda d: d["default"]["architecture"].__setitem__("rib_every", 2.5), "rib_every must be a whole number"),
    ("environments.json", lambda d: d["biomes"]["cave"]["architecture"].__setitem__("glitter", 1), "unknown key 'glitter'"),
    # Phase 32: dungeon ceilings.
    ("environments.json", lambda d: d["biomes"]["crypt"]["architecture"].__setitem__("ceiling", "dome"), "ceiling 'dome' must be one of"),
    ("environments.json", lambda d: d["default"]["architecture"].__setitem__("ceiling_every", 0), "ceiling_every must be a whole number 1..8"),
    ("environments.json", lambda d: d["biomes"]["cave"]["architecture"].__setitem__("stalactites", 2), "stalactites must be 0.0..1.0"),
    ("environments.json", lambda d: d["biomes"]["mine"]["dungeon"].__setitem__("ceiling", "marble"), "ceiling 'marble' is not a texture"),
    ("environments.json", lambda d: d["default"]["dungeon"].__setitem__("ceiling_scale", 0), "ceiling_scale must be 0.5..50.0"),
    ("zones/duskmere_shore.json", lambda d: d["theme"]["water"].__setitem__("sea", ["+z"]), "sits on sea side +z"),
    ("zones/gloomfen_bog.json", lambda d: d["theme"]["water"].pop("level"), "level must be a number"),
    ("zones/emberhold.json", lambda d: d["theme"].__setitem__("water", {"level": 1}), "water is drawn only in outdoor zones"),
    ("zones/emberglade.json", lambda d: d.__setitem__("map", {"x": -1, "y": 6}), "shares map cell (-1, 6)"),
    ("zones/thornwood.json", lambda d: d.pop("map"), "zone 'thornwood': map must be"),
    # Phase 13: tradeskills.
    ("crafts.json", lambda d: d["recipes"][0]["ingredients"].append({"item": "no_such_item", "count": 1}), "uses unknown item 'no_such_item'"),
    ("crafts.json", lambda d: d["recipes"][0].__setitem__("tradeskill", "juggling"), "unknown tradeskill 'juggling'"),
    ("crafts.json", lambda d: d["rules"].__setitem__("success_min", 2), "success_min must be 0..1"),
    ("crafts.json", lambda d: d["tradeskills"][1].__setitem__("station", d["tradeskills"][0]["station"]), "shares its station kind"),
    ("npcs.json", lambda d: next(n for n in d["npcs"] if n.get("role") == "station").__setitem__("station", "kiln"), "station kind of a tradeskill"),
    ("npcs.json", lambda d: next(n for n in d["npcs"] if n.get("id") == "emberhold_forge").update({"x": 0.0, "z": -8.0}), "stands inside a prop"),
    ("npcs.json", lambda d: d.__setitem__("npcs", [n for n in d["npcs"] if n.get("station") != "oven"]), "has recipes but no 'oven' station"),
    ("loot.json", lambda d: [p.__setitem__("entries", [e for e in p["entries"] if e["item"] != "starmetal_ore"]) for t in d["loot_tables"]
                             for p in t.get("pools", [])], "cannot be made from what vendors sell"),
    ("items.json", lambda d: next(i for i in d["items"] if i["id"] == "flax_bundle").__setitem__("value", 1), "sells for"),
    ("crafts.json", lambda d: d["tradeskills"][0].__setitem__("station", []), "'station' must be a string"),
    ("npcs.json", lambda d: next(n for n in d["npcs"] if n["role"] == "vendor")["stock"].append({"item": []}), "stocks unknown item"),
    ("loot.json", lambda d: _only_unspawned(d, "starmetal_ore"), "cannot be made from what vendors sell"),
    ("crafts.json", lambda d: next(r for r in d["recipes"] if r["id"] == "hearthmasters_banquet").__setitem__("trivial", 250),
     "no recipe teaches it to max_skill 300"),
    # Phase 16: recipe books and craft steps.
    ("crafts.json", lambda d: next(r for r in d["recipes"] if r.get("book")).__setitem__("book", "copper_ore"), "which is not a book"),
    ("crafts.json", lambda d: [r.pop("book") for r in d["recipes"] if r.get("book") == "cooking_book_6"], "a book that teaches no recipe"),
    ("quests.json", lambda d: next(q for q in d["quests"] if q["steps"][0]["type"] == "craft")["steps"][0].__setitem__("recipe", "no_recipe"),
     "craft step names unknown recipe 'no_recipe'"),
    ("loot.json", lambda d: [p.__setitem__("entries", [e for e in p["entries"] if e["item"] != "smithing_book_6"]) for t in d["loot_tables"]
                             for p in t.get("pools", [])], "item 'smithing_book_6': a recipe book no vendor sells"),
    # Phase 24: the clock and the weather.
    ("rules.json", lambda d: d["world"]["climates"]["temperate"]["odds"].__setitem__("hail", 5), "unknown weather 'hail'"),
    ("rules.json", lambda d: d["world"]["biomes"].__setitem__("meadow", "volcanic"), "unknown climate 'volcanic'"),
    ("rules.json", lambda d: d["world"]["biomes"].pop("tundra"), "zone 'frostveil_tundra': no climate"),
    ("rules.json", lambda d: d["world"].__setitem__("dawn_hour", 21), "dawn_hour and dusk_hour"),
    ("rules.json", lambda d: d["world"]["weather_kinds"].reverse(), 'must start with "clear"'),
    # Phase 33: road speed and mounts.
    ("rules.json", lambda d: d["movement"].__setitem__("road_speed_pct", 150), "road_speed_pct must be 0..100"),
    ("item_effects.json", lambda d: _fx(d, "fx_bristleback_saddle")["effects"][0].__setitem__("model", ["pf_wolf"]), "is not a model"),
    ("item_effects.json", lambda d: _fx(d, "fx_bristleback_saddle")["effects"][0].__setitem__("model", "pf_pony"), "is not a model"),
    ("item_effects.json", lambda d: _fx(d, "fx_bristleback_saddle").pop("outdoors"), "an outdoors ability"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "pf_wolf").__setitem__("seat", [0.0, 9.0]), "seat must be [z, y]"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "pf_wolf").__setitem__("saddle", 0.5), "saddle is replaced by seat"),
    ("models.json", lambda d: _tack(d).pop("rings"), "tack.rings must be 2 to 6"),
    # Phase 49: fine tack for a mount that is won, plain for one that is bought; and what shows on a hawker's tray.
    ("models.json", lambda d: _tack(d).__setitem__("fine", "yes"), "tack.fine must be true or false"),
    ("models.json", lambda d: _tack(d).__setitem__("fine", True), "a mount that is bought wears plain tack"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "pf_ember_hound")["tack"].pop("fine"), "a mount that is won wears fine tack"),
    ("models.json", lambda d: _visual(d, "carry_tray").__setitem__("places", []), "places must be 1..16"),
    ("models.json", lambda d: _visual(d, "carry_tray")["places"][0].pop(), "carry_tray'.places[0]: must be [x, y, z]"),
    ("models.json", lambda d: _visual(d, "carry_tray")["places"].pop(), "has 3 places for 4 lines"),
    ("models.json", lambda d: _visual(d, "ware_loaf").__setitem__("places", [[0, 0, 0]]), "on a carry visual"),
    ("models.json", lambda d: _visual(d, "ware_loaf").__setitem__("slot", "stock"), "whose slot is not ware"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler")["tray"]["wares"][0].pop("shows"), "every ware 'shows' an item visual id"),
    ("npcs.json", lambda d: _npc(d, "emberhold_peddler")["tray"]["wares"][0].__setitem__("shows", "ware_anvil"), "shows unknown item visual 'ware_anvil'"),
    ("items.json", lambda d: next(i for i in d["items"] if i.get("visual")).__setitem__("visual", "ware_loaf"), "lies on a hawker's tray"),
    ("models.json", lambda d: _tack(d)["rings"].reverse(), "must run from the front"),
    ("models.json", lambda d: _tack(d)["rings"][0]["at"].pop(), "must all have as many points"),
    ("models.json", lambda d: _tack(d).__setitem__("cloth", "blue"), "tack.cloth must be #rrggbb"),
    ("models.json", lambda d: _tack(d)["girth"].__setitem__("at", [[0, "x"]] * 3), "tack.girth must be"),
    ("models.json", lambda d: _tack(d)["bridle"].pop("bone"), "must name the bone"),
    ("models.json", lambda d: _tack(d)["bridle"].__setitem__("bone", "Snout"), "has no bone 'Snout'"),
    ("models.json", lambda d: _tack(d)["bridle"].__setitem__("bit", [0.1, 1.0]), "bridle.bit must be"),
    ("models.json", lambda d: _tack(d)["bridle"].__setitem__("noseband", [1.3, 1.0]), "bridle.noseband must be"),
    ("models.json", lambda d: _tack(d)["bridle"].__setitem__("mouth", [1.1]), "bridle.mouth must be"),  # Phase 56
    ("models.json", lambda d: _tack(d)["bridle"].__setitem__("mouth", [1.1, 0.9]), "bridle.mouth must be"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "pf_stag_beetle")["tack"]["bridle"].__setitem__("mouth", [1.1, -0.9]),
     "no bones 'Neck' and 'Head'"),
    ("models.json", lambda d: next(m for m in d["models"] if m["id"] == "pf_wolf").pop("seat"), "only a model with a seat"),
    ("zones/hollowmere_crypts.json", lambda d: d.__setitem__("climate", "temperate"), "a dungeon has no weather"),
    ("zones/emberglade.json", lambda d: d.__setitem__("climate", "monsoon"), "unknown climate 'monsoon'"),
    ("environments.json", lambda d: d["weather"].pop("blizzard"), "no look for 'blizzard'"),
    ("environments.json", lambda d: d["weather"]["rain"]["precip"].__setitem__("sprite", "hail"), "'hail' is not a sprite"),
    ("environments.json", lambda d: d["weather"]["storm"].__setitem__("sound", "thunder_far"), "'thunder_far' must loop"),
    ("environments.json", lambda d: d["daylight"].__setitem__("sunrise", 7), "must match rules.json world.dawn_hour"),
    ("environments.json", lambda d: d["daylight"]["keys"].reverse(), "hours must rise"),
    ("audio.json", lambda d: d["ambience_night"]["biomes"].__setitem__("meadow", "thunder"), "'thunder' must loop"),
    # Wrong types are reported, not crashed on.
    ("rules.json", lambda d: d["world"]["weather_kinds"].append({}), "must be a list of weather names"),
    ("rules.json", lambda d: d["world"]["biomes"].__setitem__("meadow", []), "biomes.meadow must be a climate id"),
    ("zones/emberglade.json", lambda d: d.__setitem__("climate", []), "unknown climate '[]'"),
    ("environments.json", lambda d: d["weather"]["rain"]["precip"].__setitem__("sprite", []), "'[]' is not a sprite"),
    ("audio.json", lambda d: d["ambience_night"].__setitem__("biomes", ["meadow"]), "ambience_night.biomes must be an object"),
    ("audio.json", lambda d: d["ambience_night"].__setitem__("zones", {"emberglade": "no_such_event"}), "'no_such_event' is not an event"),
    # Phase 28: the login theme and creature voices.
    ("audio.json", lambda d: d.__setitem__("login_music", "thunder"), "audio.json login_music: 'thunder' must loop"),
    ("audio.json", lambda d: d["voices"]["families"]["wolf"].__setitem__("death", "music_login"), "voices.families.wolf.death: 'music_login' must not loop"),
    ("audio.json", lambda d: d["voices"]["families"]["wolf"].pop("aggro"), "voices.families.wolf: needs an 'aggro' event"),
    ("audio.json", lambda d: d["voices"]["families"]["wolf"].__setitem__("hurt", "voice_wolf"), "unknown key 'hurt'"),
    ("audio.json", lambda d: d["voices"]["bodies"].pop("animal"), "voices.bodies: no entry for animal"),
    ("audio.json", lambda d: d["voices"]["bodies"].__setitem__("animal", "kraken"), "'kraken' is not a voice family"),
    ("audio.json", lambda d: d["voices"]["models"].__setitem__("pf_no_such_model", "wolf"), "no mob or pet is drawn by 'pf_no_such_model'"),
    ("audio.json", lambda d: d["voices"].__setitem__("max_distance", 0), "voices.max_distance: must be 5..500"),
    ("mobs.json", lambda d: d["mobs"][0].__setitem__("body", []), "'body' must be a string (audio.json voices)"),
    ("pets.json", lambda d: d["pets"][0].__setitem__("model", 7), "pets.json"),
    # Phase 67: no creature is a bare capsule.
    ("mobs.json", lambda d: d["mobs"][0].__setitem__("model", "beetle"), "model 'beetle' has no scene"),
    ("pets.json", lambda d: d["pets"][0].__setitem__("model", "snake"), "model 'snake' has no scene"),
    ("models.json", lambda d: _in(d, "animation_maps", "eb_ghoul")["clips"].pop("cast"), "model 'eb_ghoul' has no 'cast' clip"),
    ("models.json", lambda d: _in(d, "animation_maps", "eb_ghoul")["clips"]["release"].__setitem__("from", "late"), "'from' must be 0..10 seconds"),
    ("models.json", lambda d: d.__setitem__("animation_maps", None), "models.json"),
    ("models.json", lambda d: d["animation_maps"][0].__setitem__("id", []), "animation map[0]: 'id' must be a string"),
    ("rules.json", lambda d: d["world"]["climates"].__setitem__("", {"odds": {"clear": 1}}), "a climate id must not be empty"),
    ("zones/emberglade.json", lambda d: d.__setitem__("climate", ""), "unknown climate ''"),
    # Phase 78: the first hour.
    ("quests.json", lambda d: _quest(d, "emberhold_first")["steps"][3].__setitem__("act", "dance"), "nobody can do 'dance'"),
    ("quests.json", lambda d: _quest(d, "emberhold_first")["steps"][3].__setitem__("what", "chair"), "act 'sit' has no 'what'"),
    ("quests.json", lambda d: _quest(d, "emberhold_first")["steps"][3].__setitem__("how", "Press {sit_down}."), "'{sit_down}' is no action"),
    ("quests.json", lambda d: _quest(d, "emberhold_first")["steps"][3].__setitem__("how", "Press {sit."), "a brace that names no action"),
    ("quests.json", lambda d: _quest(d, "emberhold_first")["steps"][3].__setitem__("how", "x" * 241), "at most 240 characters"),
    ("quests.json", lambda d: _quest(d, "emberhold_gate")["steps"][0].__setitem__("what", "tail"), "wear names 'tail', which is no slot"),
    ("quests.json", lambda d: _quest(d, "emberhold_gate")["steps"][1].__setitem__("what", "nowhere"), "visit names 'nowhere', which is no zone"),
    ("quests.json", lambda d: _quest(d, "emberhold_hire")["steps"][0].__setitem__("npc", "nobody"), "act step npc 'nobody' is not an NPC"),
    ("quests.json", lambda d: _quest(d, "emberhold_hire").__setitem__("max_level", 4), "max_level must be 0, or from its level"),
    ("quests.json", lambda d: _quest(d, "emberhold_first").__setitem__("first_steps", 1), "first_steps must be true or false"),
    ("quests.json", lambda d: _quest(d, "emberhold_first")["rewards"].__setitem__("kit", ["t1_hat"]), "kit names 't1_hat'"),
    ("quests.json", lambda d: _quest(d, "emberhold_first")["rewards"].__setitem__("kit", ["t3_chest"]), "must be for anybody the quest is for"),
    ("quests.json", lambda d: _quest(d, "emberhold_first")["rewards"].__setitem__("kit", "t1_chest"), "at most 3 pieces of a kit"),
    ("quests.json", lambda d: d.__setitem__("quests", [q for q in d["quests"] if q["id"] != "briar_piglets"]), "city 'thornwood': nothing to do there at level 3"),
    # Phase 80: and on to level 20, wherever the road has led by then.
    ("quests.json", lambda d: d.__setitem__("quests", [q for q in d["quests"] if q["id"] != "shore_serpents"]), "city 'cragmouth': nothing to do there at level 18"),
    ("npcs.json", lambda d: next(n for n in d["npcs"] if n["id"] == "keeper_lowell").__setitem__("zone", "stormcrown_peaks"), "nothing to do there at level 19"),
    ("quests.json", lambda d: _quest(d, "group_front")["steps"][0].__setitem__("what", "in_front"), "feat names 'in_front', which nobody can bring off"),
    ("quests.json", lambda d: [_quest(d, q).__setitem__("prereqs", ["group_together"]) for q in ("fen_idols", "tongue_stones")], "nothing to do there at level 13"),
    # Phase 83: how fast levels come, and who waits at a travel point.
    ("zones/frostveil_tundra.json", lambda d: next(s for s in d["spawns"] if s["mob"] == "ice_wolf").update(x=137.5, z=247.0), "would set upon whoever arrives at 'ring_frostveil'"),
    ("zones/ashen_reach.json", lambda d: next(s for s in d["spawns"] if "patrol" in s).__setitem__("patrol", {"route": [[200.0, -100.0], [300.0, -101.0]]}), "would set upon whoever arrives at 'ring_ashen'"),
    # Phase 84: nor whoever a camp sends out, nor a rare one with a longer reach than the one whose place it takes.
    ("zones/frostveil_tundra.json", lambda d: next(s for s in d["spawns"] if s["mob"] == "frost_giant" and s.get("camp")).update(x=150.0, z=294.0), "'frost_giant' at 150.0, 294.0 would set upon whoever arrives at 'ring_frostveil'"),
    ("zones/frostveil_tundra.json", lambda d: next(s for s in d["spawns"] if s["mob"] == "ice_wolf").update(x=205.0, z=250.0, radius=26.0, rare="scorchwing", rare_chance=0.25), "'scorchwing' at 205.0, 250.0 would set upon whoever arrives at 'ring_frostveil'"),
    ("rules.json", lambda d: d["xp"]["pace"].__setitem__("kills", 0), "rules.xp.pace: kills and quests must be in [0.01, 10]"),
    ("rules.json", lambda d: d["xp"]["pace"].__setitem__("from_level", 15), "rules.xp.pace: from_level must be at least 1 and below to_level"),
    # Phase 81: and on to level 35, with the second lessons.
    ("quests.json", lambda d: d.__setitem__("quests", [q for q in d["quests"] if q["id"] != "gloomfen_eyes"]), "nothing to do there at level 29"),
    ("quests.json", lambda d: _quest(d, "crown_tin").__setitem__("giver", "nobody"), "'nobody'"),
    ("quests.json", lambda d: _title(d, "road_warden")["quests"].append("mines_gate"), "names 'mines_gate', which nobody above level 35 is offered"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_purse")["steps"][0].__setitem__("what", "firestorm_halo"), "asks for 'firestorm_halo', which its pupils cannot have at level 26"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_halo")["steps"][1].__setitem__("what", "four_struck"), "feat names 'four_struck', which nobody can bring off"),
    ("quests.json", lambda d: _quest(d, "ninth_found").__setitem__("group", 9), "quest 'ninth_found': group must be 1..6"),
    ("cities.json", lambda d: d["cities"][0].__setitem__("first_quest", "emberglade_vermin"), "must be a quest of first steps"),
    ("cities.json", lambda d: d["cities"][0].__setitem__("first_quest", "cragmouth_first" if d["cities"][0]["id"] != "cragmouth" else "emberhold_first"), "is given in another place"),
    ("mobs.json", lambda d: _in(d, "mobs", "straw_dummy").__setitem__("aggro_radius", 8), "a practice dummy has no aggro"),
    ("mobs.json", lambda d: _in(d, "mobs", "straw_dummy").__setitem__("practice", "yes"), "'practice' must be true or false"),
    ("zones/emberhold.json", lambda d: next(s for s in d["spawns"] if s["mob"] == "straw_dummy").__setitem__("yaw", 90), "yaw must be -7..7"),
    # Phase 79: the lessons.
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["steps"][0].__setitem__("what", "iron_challenge"), "learn names 'iron_challenge', which is no spell"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["steps"][0].__setitem__("what", "flame_lash"), "asks for 'flame_lash', which its pupils cannot have at level 6"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["steps"][1].__setitem__("what", "juggling"), "ability names 'juggling', which is none"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["steps"][2].__setitem__("what", "a_miracle"), "feat names 'a_miracle'"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["teachers"].append("nobody"), "teacher 'nobody' is not an NPC"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["teachers"].append("emberhold_ser_aldric"), "does not teach a wizard"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["teachers"].append("emberhold_banker_odell"), "must have role trainer or questgiver"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["teachers"].reverse(), "giver is the first of its teachers"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["teachers"].append(_quest(d, "lesson_wizard_nailed")["giver"]), "names a teacher twice"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed")["classes"].append("cleric"), "a lesson is for one class, once"),
    ("quests.json", lambda d: _quest(d, "lesson_wizard_nailed").__setitem__("teachers", "archmage"), "teachers must be a list of NPCs"),
    ("tips.json", lambda d: d["tips"].pop(0), "nothing to say for 'death'"),
    ("tips.json", lambda d: d["tips"].append(dict(d["tips"][0])), "there are two for one time"),
    ("tips.json", lambda d: d["tips"][0].__setitem__("when", "birthday"), "'when' must be one of"),
    ("tips.json", lambda d: d["tips"][0].__setitem__("text", "Press {jump}."), "'{jump}' is no action"),
    ("tips.json", lambda d: d["tips"][0].__setitem__("title", ""), "needs a title"),
]


def _only_unspawned(loot: dict, item: str) -> None:
    """Moves every drop of `item` to the table of a monster no zone spawns (marsh_viper), in a pool that leaves
    chance and rolls to their defaults: such loot is never awarded, so the material is out of reach."""
    for t in loot["loot_tables"]:
        for p in t.get("pools", []):
            p["entries"] = [e for e in p["entries"] if e["item"] != item]
        t["drops"] = [x for x in t.get("drops", []) if x["item"] != item]
    viper = next(t for t in loot["loot_tables"] if t["id"] == "marsh_viper_loot")
    viper.setdefault("pools", []).append({"entries": [{"item": item}]})


def _self_test_one(n: int) -> str:
    """Breaks a copy of the content in the nth SELF_TESTS way: "" if the validator noticed, else what went wrong."""
    import shutil
    import tempfile
    rel, mutate, expect = SELF_TESTS[n]
    with tempfile.TemporaryDirectory() as tmp:
        copy = Path(tmp) / "content"
        shutil.copytree(ROOT / "content", copy)
        for r2, m2 in (rel if isinstance(rel, list) else [(rel, mutate)]):
            path = copy / r2
            doc = json.loads(path.read_text(encoding="utf-8"))
            m2(doc)
            path.write_text(json.dumps(doc), encoding="utf-8")
        errors = validate(copy)
    if any(expect in e for e in errors):
        return ""
    names = [r for r, _ in rel] if isinstance(rel, list) else rel
    return f"self-test FAILED: breaking {names} should report '{expect}'; got: {errors[:3]}"


def self_test() -> int:
    """Checks that the validator notices every way of SELF_TESTS, each on a copy of its own, a process per spare core."""
    import os
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(max_workers=min(16, max(1, (os.cpu_count() or 2) - 1))) as pool:
        failures = [r for r in pool.map(_self_test_one, range(len(SELF_TESTS)), chunksize=4) if r]
    for f in failures:
        print(f, file=sys.stderr)
    if failures:
        return 1
    print(f"validator self-test: {len(SELF_TESTS)} broken copies, every one caught")
    return 0


def main() -> int:
    if "--self-test" in sys.argv[1:]:
        return self_test()
    content_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "content"
    errors = validate(content_dir)
    if errors:
        print(f"content validation failed ({len(errors)} problem{'s' if len(errors) != 1 else ''}):", file=sys.stderr)
        for e in errors:
            print(f"  - {e}", file=sys.stderr)
        return 1
    print(f"content OK ({content_dir})")
    pending = class_coverage(content_dir)
    if pending:
        print(f"note: no abilities yet for {len(pending)} class(es): {', '.join(pending)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
