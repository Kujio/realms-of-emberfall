#!/usr/bin/env python3
"""Mob generator: writes content/mobs.json and content/mob_spells.json.

Mobs come from archetype families, each a list of level tiers (name, level) sharing a model, body,
biomes (where tools/gen_world.py places their camps), faction, behaviour, resists, trade loot and
special abilities. Dungeons add their own trash, named rares and a boss with a mechanic. The 25
Phase 2 mobs (the test zone's camps, which the tests and bots know) are kept as they are.
Every special that casts names a spell written to mob_spells.json, sized from the mob's level by the
server's own mob damage curve. Loot tables (coin, trade loot, the dungeons' named items) are built from
these rows by tools/gen_items.py.

  python3 tools/gen_mobs.py          # write
  python3 tools/gen_mobs.py --check  # exit 1 if a committed file is stale
Afterwards run gen_items.py (loot), gen_world.py (camps) and sync_client_content.py.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import raids  # noqa: E402
from model_picks import MOB_MODELS, apply as apply_models  # noqa: E402
from town_roster import KEEPS_LOAD, LOADS, NAMES  # noqa: E402
import delves  # noqa: E402
import first_steps  # noqa: E402
import world_events  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CONTENT = ROOT / "content"

LEGACY = {"ember_rat", "dusk_beetle", "mangy_cur", "reed_adder", "road_brigand", "grave_rattler", "thornback_boar", "brigand_lookout",
          "ash_wolf", "silkfang_spider", "moss_golem", "cinder_imp", "ridge_ogre", "hollow_knight", "stormcrow", "bog_horror",
          "ironbark_treant", "ashen_cultist", "basalt_drake", "frost_wraith", "crag_troll", "obsidian_sentinel", "deathless_acolyte",
          "emberwyrm_hatchling", "grimjaw"}


def max_hit(level: int) -> float:
    """rules.json mob_scaling: max_hit_base + per_level * L + quad * L^2."""
    return 3.0 + 1.4 * level + 0.006 * level * level


# ------------------------------------------------------------------------------------------- mob spells

SPELLS: dict[str, dict] = {}


def base_hp(level: int) -> float:
    """rules.json mob_scaling: hp_base + per_level * L + quad * L^2 (before a mob's own multiplier)."""
    return 15.0 + 8.0 * level + 0.08 * level * level


# Phase 15: spells a mob casts on its allies (support specials): heals and buffs.
SUPPORT_KINDS = {"mend", "renewal", "war_chant"}


def mob_spell(kind: str, level: int) -> str:
    """A spell of this kind sized for a level-`level` caster; returns its id."""
    sid = f"{kind}_{level}"
    if sid in SPELLS:
        return sid
    mh = max_hit(level)
    hp = base_hp(level)
    base = {"id": sid, "class": "mob", "level": 1, "resource": "none", "cost": 0, "cast_time": 0.0, "cooldown": 0.0, "gcd": False,
            "range": 40.0, "target": "enemy", "stack_group": kind}
    t = {
        "venom": ("Venom", "dot", "poison", [{"type": "dot", "base": max(1, round(mh * 0.22)), "duration": 12, "tick": 3}], "Poison burns in the wound."),
        "plague": ("Festering Bite", "dot", "disease", [{"type": "dot", "base": max(1, round(mh * 0.18)), "duration": 15, "tick": 3}], "A sickness spreads from the bite."),
        "scorch": ("Scorch", "nuke", "fire", [{"type": "damage", "base": max(2, round(mh * 0.6))}], "A lick of flame."),
        "firebolt": ("Firebolt", "nuke", "fire", [{"type": "damage", "base": max(3, round(mh * 1.2))}], "A bolt of fire."),
        "frostbite": ("Frostbite", "dot", "cold", [{"type": "dot", "base": max(1, round(mh * 0.2)), "duration": 12, "tick": 3},
                                                  {"type": "snare", "value": 30, "duration": 12}], "Cold bites and slows."),
        "frostbolt": ("Frostbolt", "nuke", "cold", [{"type": "damage", "base": max(3, round(mh * 1.1))}, {"type": "snare", "value": 25, "duration": 8}], "A shard of ice."),
        "spark": ("Static Bolt", "nuke", "magic", [{"type": "damage", "base": max(3, round(mh * 1.0))}], "A crackle of lightning."),
        "web": ("Sticky Web", "cc", "magic", [{"type": "root", "duration": 6}], "Strands of web hold you fast."),
        "roots": ("Grasping Roots", "cc", "magic", [{"type": "root", "duration": 8}], "Roots burst from the ground and hold you."),
        "drain": ("Life Leech", "nuke", "magic", [{"type": "damage", "base": max(3, round(mh * 0.9))}], "Your life is drawn away."),
        "wail": ("Wail of Dread", "cc", "magic", [{"type": "fear", "duration": 4}], "A wail that freezes the heart."),
        "weaken": ("Sapping Curse", "debuff", "magic", [{"type": "debuff", "stat": "melee_damage_pct", "value": -15, "duration": 30}],
                   "Your strength drains away."),
        # Boss strikes (Phase 60): each shows where it will land first, and can be walked out of, so it hits hard.
        "venom_spray": ("Venom Spray", "nuke", "poison", [{"type": "damage", "base": max(4, round(mh * 1.7))},
                                                         {"type": "dot", "base": max(1, round(mh * 0.15)), "duration": 9, "tick": 3}], "A spray of venom."),
        "bone_storm": ("Bone Storm", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 1.8))}], "Splinters of bone whirl around."),
        "slag_burst": ("Slag Burst", "nuke", "fire", [{"type": "damage", "base": max(4, round(mh * 2.0))}], "Molten slag sprays the ground."),
        "tidal_crash": ("Tidal Crash", "nuke", "cold", [{"type": "damage", "base": max(4, round(mh * 1.9))}, {"type": "snare", "value": 40, "duration": 6}],
                        "A wave of black water crashes down."),
        "chain_lightning": ("Chain Lightning", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 2.1))}], "Lightning leaps between foes."),
        "root_quake": ("Root Quake", "cc", "magic", [{"type": "damage", "base": max(3, round(mh * 1.5))}, {"type": "root", "duration": 5}],
                       "The ground heaves with roots."),
        "dread_pulse": ("Dread Pulse", "cc", "magic", [{"type": "damage", "base": max(3, round(mh * 1.3))}, {"type": "fear", "duration": 5}],
                        "A pulse of pure dread."),
        "obsidian_shatter": ("Obsidian Shatter", "nuke", "fire", [{"type": "damage", "base": max(5, round(mh * 2.3))}], "Shards of black glass explode outward."),
        "fire_breath": ("Fire Breath", "nuke", "fire", [{"type": "damage", "base": max(5, round(mh * 2.6))},
                                                       {"type": "dot", "base": max(1, round(mh * 0.2)), "duration": 9, "tick": 3}], "A torrent of dragonfire."),
        "mire_geyser": ("Mire Geyser", "nuke", "poison", [{"type": "damage", "base": max(4, round(mh * 1.5))}, {"type": "snare", "value": 40, "duration": 6}],
                        "Black mud bursts from the ground."),
        "burrowing_rush": ("Burrowing Rush", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.7))}, {"type": "stun", "duration": 1.5}],
                           "Something huge comes through the rock, and everything in its way."),
        "whirling_gears": ("Whirling Gears", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.9))}], "Rusted blades scythe round."),
        "deathless_judgement": ("Deathless Judgement", "nuke", "magic", [{"type": "damage", "base": max(5, round(mh * 2.2))}], "Pale fire runs out in a cross."),
        "glass_charge": ("Glass Charge", "nuke", "none", [{"type": "damage", "base": max(5, round(mh * 2.0))}, {"type": "stun", "duration": 1.5}],
                         "A wall of black glass comes down the hall."),
        "molten_tide": ("Molten Tide", "nuke", "fire", [{"type": "damage", "base": max(5, round(mh * 2.5))}], "The floor round the Tyrant runs molten."),
        "cinder_rain": ("Rain of Cinders", "nuke", "fire", [{"type": "damage", "base": max(5, round(mh * 2.0))}], "Burning stones fall from the roof."),
        # Phase 61: what bosses bring out in the later stages of their fights ...
        "bone_spears": ("Bone Spears", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 1.7))}], "Spears of bone drive up through the floor."),
        "thrashing_tail": ("Thrashing Tail", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.8))}], "A tail as thick as a tree lashes round."),
        "ghostly_broadside": ("Ghostly Broadside", "nuke", "cold", [{"type": "damage", "base": max(4, round(mh * 1.8))}], "Shot falls from the guns of a ship long sunk."),
        "shaft_collapse": ("Shaft Collapse", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.9))}, {"type": "stun", "duration": 1.5}],
                           "The roof of the mine comes down."),
        "ashen_litany": ("Ashen Litany", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 1.9))}], "A dead prayer rolls out before and behind."),
        "eye_of_the_storm": ("Eye of the Storm", "nuke", "magic", [{"type": "damage", "base": max(5, round(mh * 2.2))}], "The storm closes in, and only its eye is still."),
        "spore_burst": ("Spore Burst", "nuke", "poison", [{"type": "damage", "base": max(4, round(mh * 1.6))},
                                                          {"type": "dot", "base": max(1, round(mh * 0.15)), "duration": 9, "tick": 3}], "Swollen caps burst in clouds of spores."),
        "soul_reaping": ("Soul Reaping", "nuke", "magic", [{"type": "damage", "base": max(5, round(mh * 2.2))}], "A scythe of pale light sweeps the hall."),
        "glass_lances": ("Glass Lances", "nuke", "none", [{"type": "damage", "base": max(5, round(mh * 2.1))}], "Lances of black glass run out along the floor."),
        "tail_sweep": ("Tail Sweep", "nuke", "none", [{"type": "damage", "base": max(5, round(mh * 2.1))}, {"type": "stun", "duration": 1.5}], "The great tail comes round."),
        "heart_of_fire": ("Heart of Fire", "nuke", "fire", [{"type": "damage", "base": max(5, round(mh * 2.5))}], "The lair itself burns, all but the ground beneath the wyrm."),
        # ... the signature moves of the named ...
        "bone_gnash": ("Bone Gnash", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.5))}], "It spins, snapping at everything near."),
        "loaded_dice": ("Loaded Dice", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 1.5))}], "Knucklebones the size of millstones come down."),
        "coiled_lunge": ("Coiled Lunge", "nuke", "poison", [{"type": "damage", "base": max(4, round(mh * 1.6))},
                                                            {"type": "dot", "base": max(1, round(mh * 0.15)), "duration": 9, "tick": 3}], "The coils let go all at once."),
        "cutlass_sweep": ("Cutlass Sweep", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.8))}], "A rusted cutlass sweeps the deck clear."),
        "molten_spew": ("Molten Spew", "nuke", "fire", [{"type": "damage", "base": max(4, round(mh * 1.8))}], "A gout of slag from a furnace of a mouth."),
        "swinging_censer": ("Swinging Censer", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 1.7))}], "A burning censer swings round at the end of its chain."),
        "flood_of_tears": ("Flood of Tears", "nuke", "cold", [{"type": "damage", "base": max(4, round(mh * 1.6))}, {"type": "snare", "value": 40, "duration": 6}],
                           "Cold tears well up through the stones."),
        "storm_lances": ("Storm Lances", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 1.8))}], "Three lances of lightning run along the ground."),
        "silken_snare": ("Silken Snare", "nuke", "poison", [{"type": "damage", "base": max(4, round(mh * 1.4))}, {"type": "root", "duration": 4}],
                         "Nets of silk fall from the dark."),
        "falling_boughs": ("Falling Boughs", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.8))}], "Boughs heavy as beams come crashing down."),
        "penance": ("Penance", "nuke", "none", [{"type": "damage", "base": max(5, round(mh * 1.9))}, {"type": "stun", "duration": 1.5}], "The maul comes down, and the floor splits before it."),
        "strafing_fire": ("Strafing Fire", "nuke", "fire", [{"type": "damage", "base": max(5, round(mh * 2.0))}], "A swath of fire along the drake's flight."),
        # ... and a small one for some of the dungeons' ordinary folk, to learn on.
        "grave_clutch": ("Grave Clutch", "nuke", "disease", [{"type": "damage", "base": max(3, round(mh * 1.1))}, {"type": "snare", "value": 30, "duration": 5}],
                         "Dead hands reach up from the earth."),
        "tidal_surge": ("Tidal Surge", "nuke", "cold", [{"type": "damage", "base": max(3, round(mh * 1.2))}], "A narrow wave rushes along the floor."),
        "ground_slam": ("Ground Slam", "nuke", "none", [{"type": "damage", "base": max(3, round(mh * 1.3))}], "The ground jumps under a great blow."),
        "sweeping_blade": ("Sweeping Blade", "nuke", "none", [{"type": "damage", "base": max(3, round(mh * 1.3))}], "A long, slow, heavy swing."),
        "glass_shards": ("Glass Shards", "nuke", "none", [{"type": "damage", "base": max(3, round(mh * 1.3))}], "A spray of black splinters."),
        "scorching_breath": ("Scorching Breath", "nuke", "fire", [{"type": "damage", "base": max(3, round(mh * 1.4))}], "A short breath of flame."),
        # Phase 76: what the elder keepers of the delves have for themselves.
        "many_hands": ("Many Hands", "nuke", "disease", [{"type": "damage", "base": max(4, round(mh * 1.5))}, {"type": "snare", "value": 40, "duration": 6}],
                       "Hands come up through the floor, and take hold."),
        "false_lamps": ("False Lamps", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 1.7))}], "Little lights drift down, and burst."),
        "open_furnace": ("Open Furnace", "nuke", "fire", [{"type": "damage", "base": max(4, round(mh * 1.9))}], "A furnace door swings wide."),
        "hundred_legs": ("A Hundred Legs", "nuke", "poison", [{"type": "damage", "base": max(4, round(mh * 1.6))},
                                                             {"type": "dot", "base": max(1, round(mh * 0.15)), "duration": 9, "tick": 3}], "It runs, and runs, and is still running over you."),
        "blank_blessing": ("Blank Blessing", "nuke", "magic", [{"type": "damage", "base": max(4, round(mh * 1.7))}], "For a moment, you are nobody in particular."),
        "victory_lap": ("Victory Lap", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.7))}, {"type": "stun", "duration": 1.5}], "It takes the whole length of the pit at a run."),
        "royal_decree": ("Royal Decree", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.8))}], "A word runs out along the floor in a cross of black iron."),
        "war_drums": ("Drums of War", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.7))}], "The floor itself is beaten like a drum."),
        "red_volley": ("Red Volley", "nuke", "none", [{"type": "damage", "base": max(4, round(mh * 1.6))}], "Red-fletched arrows come down out of the dark."),
        # Support (cast on the caster's allies, Phase 15).
        "mend": ("Dark Mending", "heal", "none", [{"type": "heal", "base": max(5, round(hp * 0.25))}], "Shadow knits torn flesh."),
        "renewal": ("Tidal Renewal", "hot", "none", [{"type": "hot", "base": max(2, round(hp * 0.06)), "duration": 12, "tick": 3}],
                    "Brackish water closes the wounds."),
        "war_chant": ("War Chant", "buff", "none", [{"type": "buff", "stat": "melee_damage_pct", "value": 20, "duration": 30}],
                      "A war cry that drives allies to strike harder."),
        **raids.spells(mh),  # Phase 85
    }[kind]
    name, typ, resist, effects, desc = t
    if typ == "cc" and kind not in ("root_quake", "dread_pulse"):
        for e in effects:
            e["max_target_level"] = min(65, level + 10)
    SPELLS[sid] = {**base, "name": name, "type": typ, "resist": resist, "effects": effects, "description": desc}
    if kind in SUPPORT_KINDS:
        SPELLS[sid]["target"] = "friendly"
    return sid


# ------------------------------------------------------------------------------------------- families

# Behaviour presets: aggro radius, assist (radius), flee fraction, wander, leash, respawn.
BEHAVIOUR = {
    "timid": (0, 0, 0.15, 12, 70, 60), "beast": (14, 0, 0.12, 15, 90, 90), "pack": (16, 18, 0.12, 12, 90, 90),
    "social": (16, 20, 0.1, 8, 100, 120), "undead": (18, 16, 0.0, 6, 100, 120), "brute": (18, 0, 0.0, 10, 110, 180),
    "construct": (14, 0, 0.0, 4, 100, 180), "guardian": (20, 20, 0.0, 4, 120, 240),
}

# Phase 76: (id, name, level, kind) of the Ashtusk.
ORCS = [("ashtusk_digger", "an Ashtusk digger", 5, "raider"), ("ashtusk_bonesinger", "an Ashtusk bonesinger", 8, "hexer"), ("ashtusk_hauler", "an Ashtusk hauler", 12, "brute"),
        ("ashtusk_raider", "an Ashtusk raider", 16, "raider"), ("ashtusk_hexer", "an Ashtusk hexer", 20, "hexer"), ("ashtusk_gatebreaker", "an Ashtusk gatebreaker", 24, "brute"),
        ("ashtusk_reaver", "an Ashtusk reaver", 28, "raider"), ("ashtusk_emberseer", "an Ashtusk emberseer", 32, "hexer"), ("ashtusk_ironback", "an Ashtusk ironback", 36, "brute"),
        ("ashtusk_warblade", "an Ashtusk warblade", 40, "raider"), ("ashtusk_deathsinger", "an Ashtusk deathsinger", 44, "hexer"), ("ashtusk_wallbreaker", "an Ashtusk wallbreaker", 48, "brute"),
        ("ashtusk_bannerguard", "an Ashtusk bannerguard", 52, "raider"), ("ashtusk_farseer", "an Ashtusk farseer", 55, "hexer"), ("ashtusk_mountain", "an Ashtusk mountain", 58, "brute")]
ORC_MODELS = {"raider": "eb_orc_raider", "hexer": "eb_orc_hexer", "brute": "pf_orc_brute"}

# Each family: model, body, biomes, faction, behaviour, scale, hp, damage, delay, speed, resists, trade item, tiers,
# specials(level) -> list. Tiers: (id, name, level).
FAMILIES = [
    {"key": "rat", "model": "rat", "body": "animal", "biomes": ["meadow", "town", "marsh", "crypt"], "faction": "vermin", "beh": "timid",
     "scale": 0.55, "hp": 0.8, "dmg": 0.85, "delay": 2.4, "speed": 5.5, "trade": "rat_whisker",
     "tiers": [("field_rat", "a field rat", 1), ("sewer_rat", "a sewer rat", 3), ("plague_rat", "a plague rat", 7), ("giant_cave_rat", "a giant cave rat", 12), ("ash_rat", "an ash rat", 18)],
     "specials": lambda L: [{"type": "proc", "effect": mob_spell("plague", L), "chance": 0.12}] if L >= 7 else []},
    {"key": "beetle", "model": "beetle", "body": "insect", "biomes": ["meadow", "hills", "badlands", "wastes"], "faction": "vermin", "beh": "timid",
     "scale": 0.7, "hp": 1.1, "dmg": 0.85, "delay": 2.8, "speed": 4.5, "trade": "beetle_carapace", "resists": {"fire": 15},
     "tiers": [("burrow_beetle", "a burrow beetle", 2), ("stonehide_beetle", "a stonehide beetle", 6), ("fire_beetle", "a fire beetle", 11), ("shardback_beetle", "a shardback beetle", 17),
               ("obsidian_beetle", "an obsidian beetle", 26), ("ember_scarab", "an ember scarab", 40)],
     "specials": lambda L: [{"type": "proc", "effect": mob_spell("scorch", L), "chance": 0.12}] if L in (11, 40) else []},
    {"key": "snake", "model": "snake", "body": "animal", "biomes": ["marsh", "meadow", "bog", "shore", "badlands"], "faction": "vermin", "beh": "beast",
     "scale": 0.8, "hp": 0.9, "dmg": 1.0, "delay": 2.2, "speed": 5.0, "trade": "snake_skin", "resists": {"poison": 30},
     "tiers": [("marsh_viper", "a marsh viper", 9), ("bog_serpent", "a bog serpent", 16), ("dune_asp", "a dune asp", 22),
               ("venomfang_cobra", "a venomfang cobra", 30), ("fen_basilisk", "a fen basilisk", 38)],
     "specials": lambda L: [{"type": "proc", "effect": mob_spell("venom", L), "chance": 0.15}] +
                           ([{"type": "cast", "effect": mob_spell("web", L), "every": 18, "range": 25, "message": "fixes you with a petrifying stare."}] if L >= 38 else [])},
    {"key": "spider", "model": "spider", "body": "insect", "biomes": ["forest", "pinewood", "bog", "crypt", "tundra"], "faction": "vermin", "beh": "beast",
     "scale": 0.9, "hp": 0.95, "dmg": 1.05, "delay": 2.5, "speed": 6.0, "trade": "spider_silk", "resists": {"poison": 25},
     "tiers": [("spiderling", "a spiderling", 1), ("woodland_spider", "a woodland spider", 10), ("webspinner", "a webspinner", 15), ("cave_weaver", "a cave weaver", 21),
               ("gloom_widow", "a gloom widow", 28), ("frost_spider", "a frost spider", 37), ("shadowsilk_stalker", "a shadowsilk stalker", 46)],
     "specials": lambda L: ([{"type": "proc", "effect": mob_spell("venom", L), "chance": 0.12}] if L >= 5 else []) +
                           ([{"type": "cast", "effect": mob_spell("web", L), "every": 20, "range": 30}] if L in (15, 28, 46) else [])},
    {"key": "wolf", "model": "wolf", "body": "animal", "biomes": ["meadow", "forest", "hills", "tundra", "pinewood", "steppe"], "faction": "beasts", "beh": "pack",
     "scale": 0.9, "hp": 1.0, "dmg": 1.0, "delay": 2.2, "speed": 7.0, "trade": "wolf_pelt",
     "tiers": [("grey_wolf", "a grey wolf", 7), ("timber_wolf", "a timber wolf", 13), ("dire_wolf", "a dire wolf", 21), ("plains_stalker", "a plains stalker", 31),
               ("ice_wolf", "an ice wolf", 36), ("frost_worg", "a frost worg", 42), ("stormfang", "a stormfang", 53)],
     "specials": lambda L: ([{"type": "proc", "effect": mob_spell("frostbite", L), "chance": 0.12}] if L in (36, 42) else []) +
                           ([{"type": "enrage", "below": 0.25, "value": 40}] if L >= 21 else [])},
    {"key": "boar", "model": "boar", "body": "animal", "biomes": ["meadow", "forest", "hills", "badlands"], "faction": "beasts", "beh": "beast",
     "scale": 1.0, "hp": 1.15, "dmg": 1.0, "delay": 2.6, "speed": 6.5, "trade": "boar_tusk",
     "tiers": [("wild_piglet", "a wild piglet", 3), ("mountain_boar", "a mountain boar", 14), ("tusker", "a great tusker", 20), ("ironbristle_boar", "an ironbristle boar", 28)],
     "specials": lambda L: [{"type": "enrage", "below": 0.3, "value": 50}]},
    {"key": "bird", "model": "bird", "body": "animal", "biomes": ["hills", "shore", "peaks", "steppe", "marsh"], "faction": "beasts", "beh": "beast",
     "scale": 0.8, "hp": 0.85, "dmg": 1.05, "delay": 2.0, "speed": 8.0, "trade": "feather_bundle", "resists": {"magic": 10},
     "tiers": [("hill_rook", "a hill rook", 1), ("carrion_crow", "a carrion crow", 6), ("marsh_heron", "a marsh heron", 11), ("cliff_harpy", "a cliff harpy", 36),
               ("thunderhawk", "a thunderhawk", 52)],
     "specials": lambda L: [{"type": "cast", "effect": mob_spell("spark", L), "every": 14, "range": 30}] if L >= 52 else []},
    {"key": "brigand", "model": "pf_forest_bandit", "body": "humanoid", "biomes": ["meadow", "marsh", "shore", "forest", "badlands"], "faction": "brigands", "beh": "social",
     "scale": 1.0, "hp": 1.0, "dmg": 1.0, "delay": 2.6, "speed": 6.5, "trade": "stolen_trinket",
     "tiers": [("cutpurse", "a cutpurse", 8), ("bandit_raider", "a bandit raider", 12), ("marsh_smuggler", "a marsh smuggler", 17),
               ("redrock_outlaw", "a Redrock outlaw", 23), ("steppe_raider", "a steppe raider", 32)],
     "specials": lambda L: [{"type": "proc", "effect": mob_spell("venom", L), "chance": 0.08}] if L >= 17 else []},
    {"key": "archer", "model": "pf_crossbowman", "body": "humanoid", "biomes": ["meadow", "forest", "badlands", "steppe"], "faction": "brigands", "beh": "social",
     "scale": 1.0, "hp": 0.9, "dmg": 1.05, "delay": 2.8, "speed": 6.5, "trade": "stolen_trinket",
     "tiers": [("bandit_sharpshooter", "a bandit sharpshooter", 19), ("outlaw_marksman", "an outlaw marksman", 27)],
     "specials": lambda L: []},
    {"key": "skulk", "model": "humanoid", "body": "humanoid", "biomes": ["hills", "meadow", "badlands", "forest"], "faction": "skulks", "beh": "social",
     "scale": 0.7, "hp": 0.9, "dmg": 0.95, "delay": 2.4, "speed": 6.0, "trade": "skulk_charm",
     "tiers": [("skulk_scavenger", "a skulk scavenger", 4), ("skulk_trapper", "a skulk trapper", 10), ("skulk_hexer", "a skulk hexer", 14),
               ("skulk_warlord", "a skulk warlord", 18)],
     "specials": lambda L: ([{"type": "cast", "effect": mob_spell("spark", L), "every": 12, "range": 30}] if L == 14 else []) +
                           ([{"type": "enrage", "below": 0.3, "value": 40},
                             {"type": "support", "effect": mob_spell("war_chant", L), "every": 20, "range": 20, "message": "bellows a war chant!"}]
                            if L == 18 else [])},
    {"key": "mirefolk", "model": "humanoid", "body": "humanoid", "biomes": ["marsh", "bog", "shore"], "faction": "mirefolk", "beh": "social",
     "scale": 1.05, "hp": 1.05, "dmg": 1.0, "delay": 2.6, "speed": 6.0, "trade": "mirefolk_scale", "resists": {"cold": 15},
     "tiers": [("mirefolk_hunter", "a mirefolk hunter", 10), ("mirefolk_spearman", "a mirefolk spearman", 15), ("mirefolk_tidecaller", "a mirefolk tidecaller", 20),
               ("mirefolk_chieftain", "a mirefolk chieftain", 25)],
     "specials": lambda L: ([{"type": "cast", "effect": mob_spell("frostbolt", L), "every": 12, "range": 35},
                             {"type": "support", "effect": mob_spell("renewal", L), "every": 15, "range": 25, "below": 0.7}] if L == 20 else []) +
                           ([{"type": "rampage", "chance": 0.1}] if L == 25 else [])},
    {"key": "cultist", "model": "pf_hooded_cultist", "body": "humanoid", "biomes": ["steppe", "wastes", "ashland"], "faction": "cult", "beh": "social",
     "scale": 1.0, "hp": 0.95, "dmg": 1.0, "delay": 2.8, "speed": 6.5, "trade": "cult_sigil", "resists": {"fire": 20},
     "tiers": [("ashen_acolyte", "an ashen acolyte", 30), ("cinder_zealot", "a cinder zealot", 34), ("flamecaller", "a flamecaller", 41),
               ("deathless_adept", "a deathless adept", 49)],
     "specials": lambda L: [{"type": "cast", "effect": mob_spell("firebolt" if L < 49 else "drain", L), "every": 11, "range": 35},
                            {"type": "support", "effect": mob_spell("mend", L), "every": 16, "range": 25, "below": 0.6, "message": "chants a dark prayer."}]},
    {"key": "skeleton", "model": "skeleton", "body": "undead", "biomes": ["crypt", "bog", "ashland", "steppe"], "faction": "undead", "beh": "undead",
     "scale": 1.0, "hp": 1.0, "dmg": 1.0, "delay": 2.6, "speed": 5.5, "trade": "bone_chips", "resists": {"cold": 25, "poison": 40, "disease": 40},
     "tiers": [("bone_warrior", "a bone warrior", 13), ("crypt_sentry", "a crypt sentry", 19), ("drowned_bones", "drowned bones", 25),
               ("ashbone_legionnaire", "an ashbone legionnaire", 47)],
     "specials": lambda L: [{"type": "proc", "effect": mob_spell("plague", L), "chance": 0.08}]},
    {"key": "knight", "model": "pf_dark_knight", "body": "undead", "biomes": ["crypt", "ashland", "steppe"], "faction": "undead", "beh": "undead",
     "scale": 1.05, "hp": 1.2, "dmg": 1.05, "delay": 3.0, "speed": 5.5, "trade": "rusted_insignia", "resists": {"cold": 25, "poison": 40, "disease": 40},
     "tiers": [("barrow_knight", "a barrow knight", 34), ("deathless_knight", "a deathless knight", 52)],
     "specials": lambda L: [{"type": "proc", "effect": mob_spell("weaken", L), "chance": 0.1}]},
    {"key": "wraith", "model": "wraith", "body": "undead", "biomes": ["bog", "tundra", "ashland", "crypt"], "faction": "undead", "beh": "undead",
     "scale": 1.0, "hp": 0.9, "dmg": 1.0, "delay": 2.6, "speed": 6.5, "trade": "ectoplasm", "resists": {"cold": 40, "poison": 50, "disease": 50, "magic": 15},
     "tiers": [("bog_wisp", "a bog wisp", 22), ("wailing_shade", "a wailing shade", 31), ("frost_specter", "a frost specter", 39),
               ("deathless_wraith", "a deathless wraith", 50)],
     "specials": lambda L: [{"type": "cast", "effect": mob_spell("wail" if L == 31 else ("frostbite" if L == 39 else "drain"), L), "every": 16, "range": 30}]},
    {"key": "golem", "model": "pf_furnace_golem", "body": "construct", "biomes": ["hills", "badlands", "wastes", "peaks"], "faction": "elementals", "beh": "construct",
     "scale": 1.2, "hp": 1.3, "dmg": 0.95, "delay": 3.2, "speed": 4.5, "trade": "golem_core", "resists": {"poison": 60, "disease": 60}, "stun_immune": True,
     "tiers": [("clay_golem", "a clay golem", 23), ("ironstone_golem", "an ironstone golem", 35), ("storm_golem", "a storm golem", 57)],
     "specials": lambda L: [{"type": "cast", "effect": mob_spell("spark", L), "every": 15, "range": 25}] if L >= 57 else []},
    {"key": "treant", "model": "treant", "body": "plant", "biomes": ["forest", "pinewood", "bog"], "faction": "elementals", "beh": "construct",
     "scale": 1.0, "hp": 1.25, "dmg": 0.95, "delay": 3.0, "speed": 4.0, "trade": "living_wood", "resists": {"fire": -20, "cold": 20},
     "tiers": [("sapling_guardian", "a sapling guardian", 12), ("hollowpine_elder", "a hollowpine elder", 27), ("rotwood_treant", "a rotwood treant", 30)],
     "specials": lambda L: [{"type": "cast", "effect": mob_spell("roots", L), "every": 18, "range": 25}]},
    {"key": "imp", "model": "imp", "body": "elemental", "biomes": ["wastes", "badlands", "ashland"], "faction": "fire", "beh": "beast",
     "scale": 0.8, "hp": 0.85, "dmg": 1.05, "delay": 2.2, "speed": 7.0, "trade": "brimstone", "resists": {"fire": 60, "cold": -20},
     "tiers": [("flame_imp", "a flame imp", 27), ("magma_imp", "a magma imp", 43)],
     "specials": lambda L: [{"type": "proc", "effect": mob_spell("scorch", L), "chance": 0.15}]},
    {"key": "giant", "model": "giant", "body": "giant", "biomes": ["badlands", "hills", "tundra", "ashland", "peaks"], "faction": "giants", "beh": "brute",
     "scale": 1.3, "hp": 1.35, "dmg": 1.1, "delay": 3.4, "speed": 6.0, "trade": "giant_tooth",
     "tiers": [("redrock_ogre", "a Redrock ogre", 25), ("ogre_brute", "an ogre brute", 29), ("frost_giant", "a frost giant", 42), ("ash_troll", "an ash troll", 49),
               ("storm_giant", "a storm giant", 58)],
     "specials": lambda L: [{"type": "enrage", "below": 0.25, "value": 50}, {"type": "rampage", "chance": 0.1}]},
    {"key": "drake", "model": "drake", "body": "dragonkin", "biomes": ["steppe", "wastes", "ashland", "peaks"], "faction": "dragonkin", "beh": "brute",
     "scale": 1.1, "hp": 1.2, "dmg": 1.1, "delay": 2.8, "speed": 7.0, "trade": "drake_scale", "resists": {"fire": 50},
     "tiers": [("steppe_drakeling", "a steppe drakeling", 32), ("cinder_drake", "a cinder drake", 44), ("ash_wyrmling", "an ash wyrmling", 50),
               ("storm_drake", "a storm drake", 59)],
     "specials": lambda L: [{"type": "cast", "effect": mob_spell("firebolt", L), "every": 14, "range": 30}]},
    {"key": "horror", "model": "horror", "body": "abomination", "biomes": ["bog", "marsh"], "faction": "abominations", "beh": "beast",
     "scale": 1.1, "hp": 1.15, "dmg": 1.05, "delay": 2.8, "speed": 5.5, "trade": "horror_ichor", "resists": {"disease": 40},
     "tiers": [("fen_lurker", "a fen lurker", 24), ("mire_horror", "a mire horror", 29)],
     "specials": lambda L: [{"type": "proc", "effect": mob_spell("plague", L), "chance": 0.12}]},
    # Phase 76: the Ashtusk, morrok who went below long ago: only the delves have them.
    {"key": "orc", "model": "eb_orc_raider", "body": "humanoid", "biomes": [], "faction": "ashtusk", "beh": "social",
     "scale": 1.0, "hp": 1.1, "dmg": 1.05, "delay": 2.8, "speed": 6.5, "trade": "ashtusk_warknot",
     "tiers": [(mid, name, lvl) for mid, name, lvl, _ in ORCS],
     "specials": lambda L: {"raider": [{"type": "enrage", "below": 0.25, "value": 35}],
                            "hexer": [{"type": "cast", "effect": mob_spell("firebolt", L), "every": 13, "range": 32},
                                      {"type": "support", "effect": mob_spell("war_chant", L), "every": 22, "range": 20, "message": "shakes the bones, and sings of the war to come."}],
                            "brute": [{"type": "rampage", "chance": 0.1}]}[next((k for _, _, lvl, k in ORCS if lvl == L), "brute")]},
]

# ------------------------------------------------------------------------------------------- factions

CITIES = ["emberhold_watch", "thornwood_wardens", "cragmouth_guard"]
# (id, name, default standing, race adjustments, hits when one of its members dies, description)
FACTIONS = [
    ("emberhold_watch", "The Emberhold Watch", 0, {"highlander": 300, "frostmane": 300, "morrok": 200},
     {"emberhold_watch": -100, "thornwood_wardens": -10, "cragmouth_guard": -10}, "The city guard of Emberhold."),
    ("thornwood_wardens", "The Thornwood Wardens", 0, {"vaelith": 300, "hollowfolk": 300, "duskborn": -250, "morrok": -250},
     {"thornwood_wardens": -100, "emberhold_watch": -10, "cragmouth_guard": -10}, "The briar-wardens who keep Thornwood."),
    ("cragmouth_guard", "The Cragmouth Guard", 0, {"deepkin": 300, "duskborn": 300, "tinkerling": 300},
     {"cragmouth_guard": -100, "emberhold_watch": -10, "thornwood_wardens": -10}, "The garrison of the mountain fortress."),
    ("vermin", "Vermin", -1000, {}, {}, "Rats, beetles and other pests."),
    ("curs", "Mangy Curs", -1000, {}, {}, "Wild dogs."),
    ("beasts", "Beasts of the Wild", -1000, {}, {}, "Wolves, boars, birds and other wild animals."),
    ("brigands", "The Roadside Brigands", -1000, {}, {"emberhold_watch": 3, "thornwood_wardens": 1, "cragmouth_guard": 1},
     "Outlaws who prey on travellers."),
    ("skulks", "The Skulk Tribes", -1000, {}, {"cragmouth_guard": 3, "emberhold_watch": 1}, "Small, cunning raiders of the hills."),
    ("mirefolk", "The Mirefolk", -1000, {}, {"thornwood_wardens": 3}, "Scaled hunters of the fens and their serpent god."),
    ("cult", "The Ashen Cult", -1000, {}, {"emberhold_watch": 2, "thornwood_wardens": 2, "cragmouth_guard": 2}, "Worshippers of fire and of the Deathless."),
    ("undead", "The Restless Dead", -1000, {}, {"emberhold_watch": 1, "thornwood_wardens": 1, "cragmouth_guard": 1}, "Skeletons, wraiths and the deathless."),
    ("elementals", "Wild Elementals", -1000, {}, {}, "Golems, treants and other awakened things."),
    ("fire", "Spawn of the Cinderspire", -1000, {}, {}, "Imps and other creatures of fire."),
    ("giants", "The Giant Clans", -1000, {}, {"cragmouth_guard": 3}, "Ogres, trolls and giants."),
    ("dragonkin", "Dragonkin", -1000, {}, {"emberhold_watch": 2, "thornwood_wardens": 2, "cragmouth_guard": 2}, "Drakes and the Emberwyrm's brood."),
    ("abominations", "Abominations", -1000, {}, {}, "Horrors of the bogs."),
    ("ashtusk", "The Ashtusk", -1000, {}, {"cragmouth_guard": 2, "emberhold_watch": 1, "thornwood_wardens": 1}, "Morrok who went below to wait for a war, and are waiting still."),
]
# City guards: (id, name, faction, model level) - placed in the hubs by tools/gen_world.py.
GUARDS = [("emberhold_watchman", "an Emberhold watchman", "emberhold_watch"), ("thornwood_warden", "a Thornwood warden", "thornwood_wardens"),
          ("cragmouth_guardsman", "a Cragmouth guardsman", "cragmouth_guard")]


def guard_row(gid: str, name: str, faction: str) -> dict:
    return {"id": gid, "name": name, "level": 55, "model": "humanoid", "scale": 1.05, "hp_mult": 3.0, "damage_mult": 1.4, "attack_delay": 2.6,
            "run_speed": 7.5, "aggro_radius": 30, "assist": True, "assist_radius": 40, "faction": faction, "flee_hp_pct": 0.0, "wander_radius": 0,
            "leash_radius": 60, "respawn_seconds": 300, "stun_immune": True, "charm_immune": True, "loot": f"{gid}_loot", "body": "humanoid",
            "biomes": [], "family": "guard", "guard": True, "barks": faction}  # Phase 37: social.json town.barks, one set per watch


# Phase 36: townsfolk going about their day in each city (tools/gen_world.py gives each a route of errands). Never
# attacked and never fighting (civilian), so they carry no loot, aggro or assist. (kind, noun, model)
TOWNSFOLK = [("townsman", "townsman", "pf_villager"), ("townswoman", "townswoman", "pf_townswoman"), ("farmhand", "farmhand", "pf_farmer"),
             ("gardener", "gardener", "pf_village_gardener"), ("merchant", "merchant", "pf_merchant"), ("porter", "porter", "pf_tradesman"),
             ("hawker", "hawker", "pf_street_vendor"), ("groom", "groom", "pf_villager"),  # Phase 54: the stablemaster's
             ("smith", "smith", "pf_black_smith"), ("washer", "washer", "pf_townswoman")]  # Phase 58: the city's trades
TRADERS = {"merchant", "hawker"}  # Phase 37: they cry their wares (the city's traders barks); the rest gossip (its folk)
TOWNS = [("emberhold", "Emberhold", "emberhold_watch"), ("thornwood", "Thornwood", "thornwood_wardens"), ("cragmouth", "Cragmouth", "cragmouth_guard")]


# Phase 46: some of them are somebody (tools/town_roster.py): a hawker who trades, a porter who gives quests.
def townsfolk_row(town: str, town_name: str, faction: str, kind: str, noun: str, model: str) -> dict:
    article = "an" if town_name[0] in "AEIOU" else "a"
    return {"id": f"{town}_{kind}", "name": NAMES[town].get(kind) or f"{article} {town_name} {noun}", "level": 5, "model": model, "scale": 1.0, "hp_mult": 1.0,
            "damage_mult": 0.5, "attack_delay": 3.0, "run_speed": 5.0, "aggro_radius": 0, "assist": False, "assist_radius": 0, "faction": faction,
            "flee_hp_pct": 0.0, "wander_radius": 0, "leash_radius": 60, "respawn_seconds": 120, "stun_immune": False, "charm_immune": True,
            "body": "humanoid", "biomes": [], "family": "townsfolk", "civilian": True, "loads": LOADS[kind],
            **({"keeps_load": True} if kind in KEEPS_LOAD else {}),
            "barks": f"{town}_{'traders' if kind in TRADERS else 'folk'}"}  # Phase 37: social.json town.barks


# ------------------------------------------------------------------------------------------- dungeons

# Phase 60: strikes: an aoe special with a wind-up ("warn" seconds) shows its shape on the ground, and hits whoever is
# still in it when it lands (server/src/game/strikes.hpp; the content check wants time to walk out of each). Every boss
# has one of its own, and so (Phase 61: all of them) do the named creatures.
NAMED_STRIKES = {
    "chief_grubb": [{"type": "aoe", "effect": "mire_geyser", "every": 14, "range": 4, "warn": 2.0, "spots": 3, "message": "stamps, and the mire answers!"}],
    "the_tunnel_queen": [{"type": "aoe", "effect": "burrowing_rush", "every": 15, "range": 22, "warn": 2.0, "shape": "line", "width": 5, "charge": True,
                          "message": "lowers her horns and digs in!"}],
    "the_rusted_sentinel": [{"type": "aoe", "effect": "whirling_gears", "every": 14, "range": 13, "warn": 2.2, "shape": "cone", "width": 60, "arms": 3,
                             "message": "unfolds its blades with a scream of gears!"}],
    "the_glass_marshal": [{"type": "aoe", "effect": "glass_charge", "every": 14, "range": 30, "warn": 2.0, "shape": "line", "width": 6, "charge": True,
                           "message": "Break ranks and die! Charge!"}],
    # Phase 61: the rest.
    "gnawbone": [{"type": "aoe", "effect": "bone_gnash", "every": 13, "range": 5, "center": "self", "warn": 2.0, "message": "hunches, teeth chattering!"}],
    "old_knucklebones": [{"type": "aoe", "effect": "loaded_dice", "every": 14, "range": 3.5, "warn": 2.0, "spots": 3, "message": "Let the bones decide!"}],
    "hissra": [{"type": "aoe", "effect": "coiled_lunge", "every": 13, "range": 18, "warn": 1.8, "shape": "line", "width": 4, "charge": True,
                "message": "draws her coils tight!"}],
    "captain_saltgrave": [{"type": "aoe", "effect": "cutlass_sweep", "every": 14, "range": 9, "warn": 2.6, "shape": "cone", "width": 120,
                           "message": "Clear the deck!"}],
    "slagjaw": [{"type": "aoe", "effect": "molten_spew", "every": 14, "range": 14, "warn": 2.4, "shape": "cone", "width": 60,
                 "message": "gulps down a shovelful of coals!"}],
    "brother_ossian": [{"type": "aoe", "effect": "swinging_censer", "every": 15, "range": 12, "center": "self", "warn": 2.4, "shape": "ring", "width": 4,
                        "message": "Breathe deep, and be still!"}],
    "the_weeping_lady": [{"type": "aoe", "effect": "flood_of_tears", "every": 15, "range": 4, "warn": 2.0, "spots": 4, "message": "weeps, and the floor runs wet!"}],
    "archon_vessa": [{"type": "aoe", "effect": "storm_lances", "every": 14, "range": 24, "warn": 2.2, "shape": "line", "width": 4, "arms": 3,
                      "message": "The spire remembers its storms!"}],
    "silkmother_ysk": [{"type": "aoe", "effect": "silken_snare", "every": 15, "range": 4, "warn": 2.0, "spots": 5, "message": "plucks at threads high overhead!"}],
    "old_gnarl": [{"type": "aoe", "effect": "falling_boughs", "every": 15, "range": 9, "center": "self", "warn": 2.8, "message": "creaks, and shakes its crown!"}],
    "confessor_maul": [{"type": "aoe", "effect": "penance", "every": 14, "range": 16, "warn": 2.0, "shape": "line", "width": 6, "message": "Confess!"}],
    "scorchwing": [{"type": "aoe", "effect": "strafing_fire", "every": 15, "range": 32, "warn": 2.2, "shape": "line", "width": 7, "charge": True,
                    "message": "folds its wings and dives!"}],
}

# Phase 61: one kind of ordinary creature in each dungeon has a small one, so nobody meets their first at the boss. (Never
# one that a boss calls to its side: creatures wait for each other's strikes, so it would hold up the boss's.)
TRASH_STRIKES = {
    "barrow_ghoul": {"type": "aoe", "effect": "grave_clutch", "every": 12, "range": 3, "warn": 1.8},
    "mire_tender": {"type": "aoe", "effect": "mire_geyser", "every": 14, "range": 3, "warn": 1.8},
    "tidecaller_adept": {"type": "aoe", "effect": "tidal_surge", "every": 13, "range": 18, "warn": 1.8, "shape": "line", "width": 4},
    "mine_ogre": {"type": "aoe", "effect": "ground_slam", "every": 14, "range": 6, "center": "self", "warn": 2.2},
    "tomb_knight": {"type": "aoe", "effect": "sweeping_blade", "every": 13, "range": 7, "warn": 2.2, "shape": "cone", "width": 90},
    "ruin_golem": {"type": "aoe", "effect": "ground_slam", "every": 14, "range": 7, "center": "self", "warn": 2.4},
    "root_horror": {"type": "aoe", "effect": "spore_burst", "every": 14, "range": 4, "warn": 2.0},
    "sanctum_knight": {"type": "aoe", "effect": "sweeping_blade", "every": 13, "range": 7, "warn": 2.2, "shape": "cone", "width": 90},
    "obsidian_warden": {"type": "aoe", "effect": "glass_shards", "every": 14, "range": 10, "warn": 2.2, "shape": "cone", "width": 60},
    "lair_drake": {"type": "aoe", "effect": "scorching_breath", "every": 13, "range": 12, "warn": 2.4, "shape": "cone", "width": 60},
}

# Per dungeon: trash (id, name, family, level), named rares (id, name, family, level, replaces trash id), a boss.
# Boss mechanics (CLAUDE.md: adds, an enrage timer, fear, or a spread-out area attack): each boss has at least one.
# Phase 61: their fights go in stages, two for a dungeon's boss and three for the last of them and the raids': a "stage"
# begins when its health first falls to "below", and what has "from" that health is used only from then on ("until": up
# to it).
# How many times the health and the blows of its like the boss of a dungeon for one group has, where it is not 7 and 1.5.
# Phase 85: with all he does besides, two of fourteen classes got the better of Vaurn at his level with hired company; now ten do.
BOSS_MIGHT = {"high_priest_vaurn": (6.0, 1.3)}

DUNGEONS = [
    {"id": "rattlebone_warren", "trash": [("warren_rat", "a warren rat", "rat", 3), ("rattling_skeleton", "a rattling skeleton", "skeleton", 6),
                                          ("barrow_ghoul", "a barrow ghoul", "skeleton", 8)],
     "named": [("gnawbone", "Gnawbone", "rat", 8, "warren_rat"), ("old_knucklebones", "Old Knucklebones", "skeleton", 10, "barrow_ghoul")],
     "boss": ("the_rattle_king", "The Rattle King", "skeleton", 11, 1.6, [
         {"type": "aoe", "effect": "bone_storm", "every": 15, "range": 8, "center": "self", "warn": 2.5, "message": "calls the loose bones of the hall to whirl about him!"},
         {"type": "adds", "at": [0.66, 0.33], "mob": "rattling_skeleton", "count": 2, "message": "Rise, my subjects! Defend your king!"},
         {"type": "stage", "below": 0.5, "name": "The Crown Cracks", "message": "My crown! You will hang from my rafters for this!"},
         {"type": "aoe", "effect": "bone_spears", "every": 17, "from": 0.5, "range": 14, "warn": 2.0, "shape": "line", "width": 3, "arms": 4,
          "message": "strikes the floor with his sceptre!"}])},
    {"id": "mirefang_hollow", "trash": [("hollow_mirefolk", "a hollow mirefolk", "mirefolk", 12), ("hollow_viper", "a hollow viper", "snake", 13),
                                        ("mire_tender", "a mire tender", "mirefolk", 15)],
     "named": [("hissra", "Hissra the Coiled", "snake", 16, "hollow_viper"), ("chief_grubb", "Chief Grubb", "mirefolk", 16, "mire_tender")],
     "boss": ("mirefang", "Mirefang", "horror", 17, 1.8, [
         {"type": "aoe", "effect": "venom_spray", "every": 14, "range": 14, "warn": 2.2, "shape": "cone", "width": 70, "message": "rears back, venom dripping from its jaws!"},
         {"type": "proc", "effect": "venom", "chance": 0.15},
         {"type": "stage", "below": 0.5, "name": "Maddened by Pain", "message": "shrieks, and thrashes until the hollow shakes!"},
         {"type": "aoe", "effect": "thrashing_tail", "every": 17, "from": 0.5, "range": 8, "center": "self", "warn": 2.6, "message": "coils its tail beneath it!"}])},
    {"id": "sunken_bastion", "trash": [("drowned_sailor", "a drowned sailor", "skeleton", 18), ("bastion_crab", "a bastion crab", "beetle", 19),
                                       ("tidecaller_adept", "a tidecaller adept", "mirefolk", 21)],
     "named": [("captain_saltgrave", "Captain Saltgrave", "skeleton", 22, "drowned_sailor")],
     "boss": ("admiral_grell", "Admiral Grell, the Drowned", "knight", 24, 1.4, [
         {"type": "aoe", "effect": "tidal_crash", "every": 14, "range": 30, "warn": 2.2, "shape": "line", "width": 7, "message": "raises his cutlass, and black water gathers behind him!"},
         {"type": "summon", "every": 12, "range": 25, "message": "None leave my ship!"},
         {"type": "adds", "at": [0.5], "mob": "drowned_sailor", "count": 3, "message": "All hands! Repel boarders!"},
         {"type": "stage", "below": 0.6, "name": "Beat to Quarters", "message": "Run out the guns! Send them to the bottom!"},
         {"type": "aoe", "effect": "ghostly_broadside", "every": 18, "from": 0.6, "range": 4, "warn": 2.0, "spots": 5, "message": "Fire!"}])},
    {"id": "cinderdeep_mines", "trash": [("mine_ogre", "a mine ogre", "giant", 22), ("slag_beetle", "a slag beetle", "beetle", 21),
                                         ("cinder_sprite", "a cinder sprite", "imp", 24)],
     "named": [("slagjaw", "Slagjaw", "giant", 26, "mine_ogre"), ("the_tunnel_queen", "The Tunnel Queen", "beetle", 25, "slag_beetle")],
     "boss": ("the_cinder_foreman", "The Cinder Foreman", "giant", 27, 1.6, [
         {"type": "enrage_timer", "seconds": 150, "value": 150, "message": "Enough dawdling! Back to work, all of you!"},
         {"type": "rampage", "chance": 0.12},
         {"type": "aoe", "effect": "slag_burst", "every": 18, "range": 10, "center": "self", "warn": 2.8, "message": "heaves his hammer over his head! Molten slag boils up around him!"},
         {"type": "stage", "below": 0.5, "name": "Bring Down the Roof", "message": "If I cannot have this mine, nobody will!"},
         {"type": "aoe", "effect": "shaft_collapse", "every": 17, "from": 0.5, "range": 4.5, "warn": 2.2, "spots": 5, "message": "swings at the pit props!"}])},
    {"id": "hollowmere_crypts", "trash": [("crypt_ghoul", "a crypt ghoul", "skeleton", 27), ("hollowmere_shade", "a hollowmere shade", "wraith", 29),
                                          ("tomb_knight", "a tomb knight", "knight", 30)],
     "named": [("brother_ossian", "Brother Ossian", "skeleton", 31, "crypt_ghoul"), ("the_weeping_lady", "The Weeping Lady", "wraith", 32, "hollowmere_shade")],
     "boss": ("the_pale_abbot", "The Pale Abbot", "wraith", 33, 1.5, [
         {"type": "aoe", "effect": "dread_pulse", "every": 20, "range": 16, "center": "self", "warn": 3.0, "shape": "ring", "width": 5, "message": "Kneel at my feet, or be lost to dread!"},
         {"type": "adds", "at": [0.6, 0.3], "mob": "crypt_ghoul", "count": 2, "message": "My faithful, rise once more!"},
         {"type": "stage", "below": 0.5, "name": "The Shroud Falls", "message": "You have seen my face. Now you may never leave."},
         {"type": "aoe", "effect": "ashen_litany", "every": 17, "from": 0.5, "range": 13, "warn": 2.6, "shape": "cone", "width": 70, "arms": 2,
          "message": "opens his book, and the dead words spill out!"}])},
    {"id": "stormspire_ruins", "trash": [("spire_zealot", "a spire zealot", "cultist", 34), ("ruin_golem", "a ruin golem", "golem", 36),
                                         ("spire_drakeling", "a spire drakeling", "drake", 37)],
     "named": [("archon_vessa", "Archon Vessa", "cultist", 39, "spire_zealot"), ("the_rusted_sentinel", "The Rusted Sentinel", "golem", 40, "ruin_golem")],
     "boss": ("the_storm_herald", "The Storm Herald", "cultist", 41, 1.3, [
         {"type": "aoe", "effect": "chain_lightning", "every": 12, "range": 5, "warn": 2.2, "spots": 5, "message": "calls down the storm! The air crackles over your heads!"},
         {"type": "enrage", "below": 0.2, "value": 60, "message": "The storm will not be denied!"},
         {"type": "stage", "below": 0.6, "name": "Eye of the Storm", "message": "You stand at the heart of it now. Look up!"},
         {"type": "aoe", "effect": "eye_of_the_storm", "every": 22, "from": 0.6, "range": 20, "center": "self", "warn": 3.2, "shape": "ring", "width": 6,
          "message": "spreads her arms, and the winds begin to turn!"}])},
    {"id": "gloomroot_caverns", "trash": [("gloomroot_spider", "a gloomroot spider", "spider", 40), ("cavern_treant", "a cavern treant", "treant", 42),
                                          ("root_horror", "a root horror", "horror", 43)],
     "named": [("silkmother_ysk", "Silkmother Ysk", "spider", 44, "gloomroot_spider"), ("old_gnarl", "Old Gnarl", "treant", 45, "cavern_treant")],
     "boss": ("the_root_mother", "The Root Mother", "treant", 46, 1.7, [
         {"type": "aoe", "effect": "root_quake", "every": 16, "range": 24, "warn": 2.4, "shape": "line", "width": 4, "arms": 6, "message": "drives her roots through the cavern floor!"},
         {"type": "adds", "at": [0.75, 0.5, 0.25], "mob": "cavern_treant", "count": 1, "message": "Grow, my children!"},
         {"type": "stage", "below": 0.5, "name": "The Cavern Blooms", "message": "You are soil. You were always soil."},
         {"type": "aoe", "effect": "spore_burst", "every": 17, "from": 0.5, "range": 4.5, "warn": 2.2, "spots": 6, "message": "shudders, and pale caps swell at your feet!"}])},
    {"id": "deathless_sanctum", "trash": [("sanctum_acolyte", "a sanctum acolyte", "cultist", 47), ("sanctum_knight", "a sanctum knight", "knight", 49),
                                          ("sanctum_wraith", "a sanctum wraith", "wraith", 50)],
     "named": [("confessor_maul", "Confessor Maul", "knight", 52, "sanctum_knight")],
     "boss": ("high_priest_vaurn", "High Priest Vaurn", "cultist", 53, 1.4, [
         {"type": "aoe", "effect": "deathless_judgement", "every": 17, "until": 0.3, "range": 28, "warn": 2.4, "shape": "line", "width": 5, "arms": 4, "message": "Be judged before the Deathless!"},
         {"type": "aoe", "effect": "deathless_judgement", "every": 14, "from": 0.3, "range": 28, "warn": 2.4, "shape": "line", "width": 4, "arms": 6, "message": "All are judged! All are found wanting!"},
         {"type": "stage", "below": 0.65, "name": "The Unmasking", "message": "Enough of this mask of flesh. Behold what the Deathless made of me!"},
         {"type": "aoe", "effect": "soul_reaping", "every": 19, "from": 0.65, "range": 14, "warn": 3.2, "shape": "cone", "width": 110, "message": "draws a scythe of pale light out of the air!"},
         {"type": "stage", "below": 0.3, "name": "The Last Prayer", "message": "Deathless, lend me all of it! All of it!"},
         {"type": "aoe", "effect": "dread_pulse", "every": 27, "range": 10, "center": "self", "warn": 2.6, "message": "Kneel before the Deathless!"},
         {"type": "cast", "effect": "drain", "every": 15, "range": 35},
         {"type": "support", "effect": "mend", "every": 18, "range": 30, "below": 0.5, "message": "The Deathless mend their own!"},
         {"type": "adds", "at": [0.5], "mob": "sanctum_wraith", "count": 1, "message": "Servant, to me!"}])},
    {"id": "obsidian_citadel", "raid": True, "trash": [("citadel_sentinel", "a citadel sentinel", "golem", 52), ("obsidian_warden", "an obsidian warden", "golem", 54),
                                                       ("citadel_flamecaller", "a citadel flamecaller", "cultist", 54)],
     "named": [("the_glass_marshal", "The Glass Marshal", "golem", 56, "obsidian_warden")],
     "boss": ("the_obsidian_tyrant", "The Obsidian Tyrant", "golem", 58, 2.6, [
         {"type": "aoe", "effect": "obsidian_shatter", "every": 15, "until": 0.3, "range": 6, "warn": 2.2, "spots": 6, "message": "Shatter!"},
         {"type": "aoe", "effect": "obsidian_shatter", "every": 13, "from": 0.3, "range": 6, "warn": 2.2, "spots": 8, "message": "Shatter! All of you, shatter!"},
         {"type": "stage", "below": 0.65, "name": "First Cracks", "message": "A crack? You dare to mar me? I will have your bones for grout!"},
         {"type": "aoe", "effect": "glass_lances", "every": 20, "from": 0.65, "range": 30, "warn": 2.4, "shape": "line", "width": 4, "arms": 6,
          "message": "drives both fists into the floor!"},
         {"type": "stage", "below": 0.3, "name": "The Molten Core", "message": "My shell is nothing. Look upon the fire beneath it!"},
         {"type": "aoe", "effect": "molten_tide", "every": 34, "range": 26, "center": "self", "warn": 3.2, "shape": "ring", "width": 8, "message": "Crawl to me, or burn!"},
         {"type": "enrage_timer", "seconds": raids.PATIENCE["the_obsidian_tyrant"], "value": 200, "message": "You have wasted my time. Now you die."},
         {"type": "adds", "at": [0.7, 0.4], "mob": "citadel_sentinel", "count": 3, "message": "Sentinels! Crush them!"},
         {"type": "summon", "every": 15, "range": 30}])},
    {"id": "emberwyrm_lair", "raid": True, "trash": [("lair_drake", "a lair drake", "drake", 55), ("wyrm_cultist", "a wyrm cultist", "cultist", 56),
                                                     ("emberwyrm_brood", "an emberwyrm broodling", "drake", 57)],
     "named": [("scorchwing", "Scorchwing", "drake", 58, "lair_drake")],
     "boss": ("the_emberwyrm", "The Emberwyrm", "drake", 60, 4.0, [
         {"type": "aoe", "effect": "fire_breath", "every": 13, "range": 35, "warn": 3.0, "shape": "cone", "width": 80, "message": "inhales deeply. Fire glows between its teeth!"},
         {"type": "aoe", "effect": "cinder_rain", "every": 23, "range": 5, "warn": 2.4, "spots": 8, "message": "beats its wings, and the roof of the lair begins to burn!"},
         {"type": "stage", "below": 0.7, "name": "Fury of the Wyrm", "message": "You sting, little ones. Let us see how you scatter!"},
         {"type": "aoe", "effect": "tail_sweep", "every": 21, "from": 0.7, "range": 13, "center": "self", "warn": 3.4, "message": "swings its great tail back!"},
         {"type": "stage", "below": 0.35, "name": "The Lair Burns", "message": "Then burn with me, and let the mountain be our pyre!"},
         {"type": "aoe", "effect": "heart_of_fire", "every": 30, "from": 0.35, "range": 30, "center": "self", "warn": 3.6, "shape": "ring", "width": 10,
          "message": "draws in every flame in the lair!"},
         {"type": "summon", "every": 14, "range": 35, "message": "There is no escape from my lair!"},
         {"type": "enrage_timer", "seconds": raids.PATIENCE["the_emberwyrm"], "value": 250, "message": "roars, and its fury knows no bounds!"},
         {"type": "adds", "at": [0.75, 0.5, 0.25], "mob": "emberwyrm_brood", "count": 2, "message": "My brood! Feed!"}])},
]


# Phase 39: the zones' own peoples, who keep camps round a fire (tools/gen_world.py PEOPLES), and the bark set each
# talks with there (social.json town.barks): wild rows only, not their dungeon kin.
CAMP_BARKS = {"brigand": "brigand_camp", "archer": "brigand_camp", "skulk": "skulk_camp", "mirefolk": "mirefolk_camp",
              "cultist": "cult_camp", "giant": "giant_camp"}


def row(mid: str, name: str, fam: dict, level: int, **over) -> dict:
    aggro, assist, flee, wander, leash, respawn = BEHAVIOUR[fam["beh"]]
    r = {"id": mid, "name": name, "level": level, "model": fam["model"], "scale": fam["scale"], "hp_mult": fam["hp"], "damage_mult": fam["dmg"],
         "attack_delay": fam["delay"], "run_speed": fam["speed"], "aggro_radius": aggro if level > 2 else 0, "assist": assist > 0,
         "assist_radius": assist, "faction": fam["faction"], "flee_hp_pct": flee, "wander_radius": wander, "leash_radius": leash,
         "respawn_seconds": respawn, "stun_immune": bool(fam.get("stun_immune", False)), "loot": f"{mid}_loot", "body": fam["body"],
         "biomes": fam["biomes"], "family": fam["key"], "trade": fam["trade"]}
    if fam.get("resists"):
        base = 5 + level // 2
        r["resists"] = {k: max(0, base + v) for k, v in fam["resists"].items()}
    specials = fam["specials"](level)
    if specials:
        r["specials"] = specials
    r.update(over)
    return r


# Phase 84: for the last stretch (tools/last_quests.py), where there was little between level 52 and 57 out in the open. At home
# nowhere, so that the camps which the seed scatters stay as they were: tools/gen_world.py SET_CAMPS has them.
# (id, name, family, level, what is different)
HIGH_WILDS = [
    ("glass_thrall", "a glass thrall", "golem", 54, {"scale": 0.95, "hp_mult": 1.05, "damage_mult": 1.0, "attack_delay": 2.8, "run_speed": 5.5, "stun_immune": False}),
    ("stormlost_climber", "a stormlost climber", "wraith", 55, {"specials": ["frostbite"]}),
    ("wyrmcaller", "a wyrmcaller", "cultist", 56, {"barks": "cult_camp", "specials": ["firebolt", "mend"]}),
]


def high_wilds(fams: dict[str, dict]) -> list[dict]:
    casts = {"frostbite": {"type": "cast", "effect": "frostbite", "every": 16, "range": 30}, "firebolt": {"type": "cast", "effect": "firebolt", "every": 11, "range": 35},
             "mend": {"type": "support", "effect": "mend", "every": 16, "range": 25, "below": 0.6, "message": "chants to the mountain."}}
    return [row(mid, name, fams[fk], lvl, **{**over, "biomes": [], "specials": resolve_specials([casts[s] for s in over.get("specials", [])], lvl)}) for mid, name, fk, lvl, over in HIGH_WILDS]


def resolve_specials(specials: list[dict], level: int) -> list[dict]:
    """Boss specials name a spell kind; size it for the boss's level."""
    out = []
    for s in specials:
        s = dict(s)
        if "effect" in s:
            s["effect"] = mob_spell(s["effect"], level)
        out.append(s)
    return out


def practice_row(fams: dict[str, dict]) -> dict:
    """Phase 78: what stands in the cities' practice yards (tools/first_steps.py)."""
    r = row(first_steps.DUMMY, "a straw dummy", fams["golem"], 1, model=first_steps.DUMMY, scale=1.0, biomes=[], faction="vermin", hp_mult=0.8, damage_mult=0.1,
            aggro_radius=0, assist=False, assist_radius=0, wander_radius=0, charm_immune=True, stun_immune=True, respawn_seconds=5, resists={}, specials=[])
    return {k: v for k, v in r.items() if k not in ("trade", "specials", "loot")} | {"family": "practice", "practice": True}


def keeper_rows(fams: dict[str, dict]) -> list[dict]:
    """Phase 66: the keepers of the delves (tools/delves.py), one for every kind of place, each made for several levels."""
    rows = []
    for mid, (_, name, fk, model, scale, specials), lvl, (hp, dmg) in [(*k, delves.KEEPER_SIZE) for k in delves.keepers()] + [(*k, delves.ELDER_SIZE) for k in delves.elders()]:
        rows.append(row(mid, name, fams[fk], lvl, model=model, scale=scale, biomes=[], named=True, charm_immune=True, stun_immune=True,
                        hp_mult=round(fams[fk]["hp"] * hp, 2), damage_mult=round(fams[fk]["dmg"] * dmg, 2), aggro_radius=20, flee_hp_pct=0.0,
                        wander_radius=0, leash_radius=150, specials=resolve_specials(specials, lvl)))
    # Phase 76: what stands about on a floor that asks for something: wards to break, and what nobody can fight.
    for mid, lvl in delves.wards():
        ward = row(mid, delves.WARD[1], fams["golem"], lvl, model=delves.WARD[2], scale=1.0, biomes=[], faction="elementals", hp_mult=2.4, damage_mult=0.1,
                   aggro_radius=0, assist=False, assist_radius=0, wander_radius=0, charm_immune=True, stun_immune=True, specials=[])
        rows.append({k: v for k, v in ward.items() if k not in ("trade", "specials")} | {"family": "delve"})  # (nobody's people)
    for mid, name, model in [*delves.CAPTIVES, delves.LAMP, delves.HOARD]:
        rows.append({"id": mid, "name": name, "level": 5, "model": model, "scale": 1.0, "hp_mult": 1.0, "damage_mult": 0.5, "attack_delay": 3.0, "run_speed": 5.0,
                     "aggro_radius": 0, "assist": False, "assist_radius": 0, "faction": "emberhold_watch", "flee_hp_pct": 0.0, "wander_radius": 0, "leash_radius": 60,
                     "respawn_seconds": 120, "stun_immune": True, "charm_immune": True, "body": "humanoid" if model.startswith("pf_") else "construct",
                     "biomes": [], "family": "delve", "civilian": True})
    return rows


# Leaders whose strikes and blows together were too much for their level in the simulator.
EVENT_EASE = {"the_drowned_reeve": 0.75}


def event_rows(fams: dict[str, dict]) -> list[dict]:
    """Phase 65: what the world events bring (tools/world_events.py): what comes through a rift, the shards that hold one
    open, and each event's leader: a match for one player with company in a raid or a rift, for more than one as a giant."""
    rows = []
    for lvl in world_events.riftling_levels():
        rows.append(row(f"riftling_{lvl}", "a riftling", fams["imp"], lvl, model="riftling", biomes=[], faction="abominations", hp_mult=0.8, damage_mult=0.95,
                        aggro_radius=18, wander_radius=6, trade="", specials=[], resists={"magic": 10 + lvl // 2}))
    for lvl in world_events.shard_levels():
        rows.append(row(f"rift_shard_{lvl}", "a rift shard", fams["golem"], lvl, model="rift_shard", scale=1.0, biomes=[], faction="abominations", hp_mult=3.0,
                        damage_mult=0.1, aggro_radius=0, assist=False, assist_radius=0, wander_radius=0, charm_immune=True, trade="", specials=[]))
    # (Tried with emberfall-balance-sim --bosses: a giant takes six players three to four minutes and is too much for
    # one alone; the others take one player with companions under a minute and a half.)
    size = {"march": (3.5, 1.2), "rift": (5.0, 1.25), "giant": (14.0, 1.5), "siege": (4.5, 1.2)}
    for kind, (mid, name, fk, lvl, model, scale, specials) in world_events.leaders():
        hp, dmg = size[kind]
        giant = kind == "giant"
        dmg *= EVENT_EASE.get(mid, 1.0)
        rows.append(row(mid, name, fams[fk], lvl, model=model, scale=scale, biomes=[], named=True, charm_immune=True, stun_immune=giant,
                        hp_mult=hp if giant else round(fams[fk]["hp"] * hp, 2), damage_mult=round(dmg, 2) if giant else round(fams[fk]["dmg"] * dmg, 2),
                        aggro_radius=18, flee_hp_pct=0.0, wander_radius=4, leash_radius=110, specials=resolve_specials(specials, lvl)))
    return [{k: v for k, v in r.items() if v != "" and not (k == "specials" and not v)} for r in rows]


def main() -> int:
    check = "--check" in sys.argv
    old = json.loads((CONTENT / "mobs.json").read_text(encoding="utf-8"))["mobs"]
    legacy = [m for m in old if m["id"] in LEGACY]
    missing = LEGACY - {m["id"] for m in legacy}
    if missing:
        sys.exit(f"gen_mobs: legacy mobs missing from mobs.json: {sorted(missing)}")
    fams = {f["key"]: f for f in FAMILIES}
    rows: list[dict] = []
    for f in FAMILIES:
        for mid, name, lvl in f["tiers"]:
            rows.append(row(mid, name, f, lvl, **({"barks": CAMP_BARKS[f["key"]]} if f["key"] in CAMP_BARKS else {}),
                            **({"model": ORC_MODELS[next(k for i, _, _, k in ORCS if i == mid)]} if f["key"] == "orc" else {})))
    rows += [{k: v for k, v in r.items() if not (k == "specials" and not v)} for r in high_wilds(fams)]
    for d in DUNGEONS:
        did = d["id"]
        raid = d.get("raid", False)
        folk = raids.FOLK.get(did, (1.0, 1.0))  # Phase 85
        for mid, name, fk, lvl in d["trash"]:
            strike = resolve_specials([TRASH_STRIKES[mid]], lvl) if mid in TRASH_STRIKES else []
            rows.append(row(mid, name, fams[fk], lvl, dungeon=did, biomes=[], respawn_seconds=900 if raid else 480,
                            hp_mult=round(fams[fk]["hp"] * (2.5 if raid else 1.1) * folk[0], 2), aggro_radius=20, assist=True, assist_radius=22, flee_hp_pct=0.0,
                            **({"damage_mult": round(fams[fk]["dmg"] * folk[1], 2)} if raid else {}),
                            **({"specials": fams[fk]["specials"](lvl) + strike} if strike else {})))
        for mid, name, fk, lvl, rare_of in d["named"]:
            rows.append(row(mid, name, fams[fk], lvl, dungeon=did, biomes=[], named=True, charm_immune=True, respawn_seconds=1800, rare_of=rare_of,
                            hp_mult=round(fams[fk]["hp"] * (4.0 if raid else 1.8) * folk[0] * (2.0 if raid else 1.0), 2), damage_mult=round(fams[fk]["dmg"] * 1.15 * folk[1], 2),
                            scale=round(fams[fk]["scale"] * 1.2, 2), aggro_radius=20, flee_hp_pct=0.0,
                            specials=fams[fk]["specials"](lvl) + resolve_specials(NAMED_STRIKES[mid], lvl)))
        for mid, c in raids.captains().items():  # Phase 85
            if c["dungeon"] != did:
                continue
            hp, dmg, magic = raids.MIGHT[mid]
            rows.append(row(mid, c["name"], fams[c["family"]], c["level"], dungeon=did, biomes=[], boss=True, named=True, charm_immune=True, stun_immune=True, captain_room=c["room"],
                            respawn_seconds=7200, hp_mult=hp, damage_mult=dmg, spell_mult=magic, scale=c["scale"], aggro_radius=20, assist=True, assist_radius=22, flee_hp_pct=0.0,
                            wander_radius=0, leash_radius=150, specials=resolve_specials(c["specials"], c["level"])))
        bid, bname, fk, lvl, bscale, bspecials = d["boss"]
        bspecials = bspecials + raids.LAST.get(bid, [])
        rows.append(row(bid, bname, fams[fk], lvl, dungeon=did, biomes=[], boss=True, named=True, charm_immune=True, stun_immune=True,
                        respawn_seconds=7200 if raid else 2700, **(dict(zip(("hp_mult", "damage_mult", "spell_mult"), raids.MIGHT[bid])) if raid else dict(zip(("hp_mult", "damage_mult"), BOSS_MIGHT.get(bid, (7.0, 1.5))))),
                        scale=round(fams[fk]["scale"] * bscale, 2), aggro_radius=22, flee_hp_pct=0.0, wander_radius=0, leash_radius=150,
                        specials=resolve_specials(bspecials, lvl)))
    rows += event_rows(fams) + keeper_rows(fams) + [practice_row(fams)]
    rows += [guard_row(*g) for g in GUARDS]
    rows += [townsfolk_row(*t, *k) for t in TOWNS for k in TOWNSFOLK]
    ids = [r["id"] for r in rows] + [m["id"] for m in legacy]
    dupes = {i for i in ids if ids.count(i) > 1}
    if dupes:
        sys.exit(f"gen_mobs: duplicate mob ids {sorted(dupes)}")
    for r in rows:
        if len(r["id"]) > 32 or len(r["name"]) > 48:
            sys.exit(f"gen_mobs: id/name too long: {r['id']} / {r['name']}")
    mobs = apply_models(legacy + sorted(rows, key=lambda r: (r["level"], r["id"])), MOB_MODELS, "name")
    mob_text = render("Mobs (generated by tools/gen_mobs.py from archetype families, dungeon trash, named rares and bosses; the first 25 are the "
                      "Phase 2 test-zone mobs, kept as they were). Stats are rules.mob_scaling times the multipliers; 'specials' are abilities "
                      "and boss mechanics (see server content.hpp MobSpecial); 'biomes' tells tools/gen_world.py where camps of the mob belong; "
                      "'trade' and 'dungeon' tell tools/gen_items.py what the loot table drops.", "mobs", mobs)
    spells = sorted(SPELLS.values(), key=lambda s: s["id"])
    spell_text = render("What mob special abilities cast (generated by tools/gen_mobs.py): procs, spells and area attacks, sized for the "
                        "caster's level from the server's mob damage curve. class is always mob.", "spells", spells)
    fac_rows = [{"id": f, "name": n, "default": d, **({"race_mods": rm} if rm else {}), **({"hits": h} if h else {}), "description": desc}
                for f, n, d, rm, h, desc in FACTIONS]
    used = {m["faction"] for m in mobs}
    unknown = used - {f[0] for f in FACTIONS}
    if unknown:
        sys.exit(f"gen_mobs: mobs use factions with no definition: {sorted(unknown)}")
    fac_text = render("Factions (generated by tools/gen_mobs.py). Standing = default + race_mods[race] + what deeds earned, clamped to "
                      "-2000..2000. Killing a member applies 'hits'. Its members attack on sight at threatening (-750) and below; service "
                      "NPCs of the faction refuse you from dubious (-500). See server game/factions.hpp.", "factions", fac_rows)
    outputs = [(CONTENT / "mobs.json", mob_text), (CONTENT / "mob_spells.json", spell_text), (CONTENT / "factions.json", fac_text)]
    stale = []
    for path, text in outputs:
        if check:
            if path.read_text(encoding="utf-8") != text:
                stale.append(path.name)
        else:
            path.write_text(text, encoding="utf-8", newline="\n")
    if check and stale:
        print("gen_mobs: stale generated content (run python3 tools/gen_mobs.py):", ", ".join(stale))
        return 1
    if not check:
        print(f"wrote {len(mobs)} mobs ({len(rows)} generated: {sum(1 for r in rows if r.get('boss'))} bosses, "
              f"{sum(1 for r in rows if r.get('named') and not r.get('boss'))} named) and {len(spells)} mob spells")
    return 0


def render(comment: str, key: str, rows: list[dict]) -> str:
    lines = ["{", '  "_comment": ' + json.dumps(comment) + ",", f'  "{key}": [']
    for i, r in enumerate(rows):
        lines.append("    " + json.dumps(r) + ("," if i < len(rows) - 1 else ""))
    lines += ["  ]", "}", ""]
    return "\n".join(lines)


if __name__ == "__main__":
    sys.exit(main())
