#!/usr/bin/env python3
"""World generator: writes the outdoor and dungeon zone files (content/zones/<id>.json), the world's
NPCs (hub services, soulbinders, waystone keepers, ferries, outposts) into content/npcs.json, and the
travel points (content/travel.json) from the specs below.

Hubs are hand-authored Godot scenes (client/zones/<id>.tscn, exported by client/tools/export_zones.gd);
their zone files here carry only metadata, and their NPCs stand where the scene's npc markers put them.

Outdoor zones get round hills, scattered props from tools/world_props.py (collision from the same table
the prop scenes use), camps of mobs whose level rises across the zone's band, entries and zone lines on
the sides that link to neighbours, roads between the entries, and features: dungeon mouths, Druid rings
and Wizard spires (travel points), outposts with vendors and a soulbinder, and ferry docks.
Dungeons get their seeded layout parameters (the server and client build the rooms) and room spawns.
Everything is deterministic: the same specs give the same files.

  python3 tools/gen_world.py          # write
  python3 tools/gen_world.py --check  # exit 1 if a committed file is stale
"""
from __future__ import annotations

import json
import math
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import first_steps  # noqa: E402
from delves import WARDENS  # noqa: E402
from halls import STEWARDS  # noqa: E402
import homes  # noqa: E402
from npc_order import render as render_npcs  # noqa: E402
from gen_crafts import SUPPLIER_NAMES, SUPPLIER_TEMPLATE, stations, supplier_spot  # noqa: E402
from gen_items import MOUNTS, STABLEMASTER_TEMPLATE  # noqa: E402
from town_roster import HAWKER_GREETINGS, NAMES, tray  # noqa: E402
from world_props import PROPS  # noqa: E402
from world_routes import PATH_WIDTH, STREET_WIDTH, bridges, catmull_rom, clear_of_rivers, line_distance, make_river, out_of_river, reach, road  # noqa: E402
from zone_format import format_zone  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CONTENT = ROOT / "content"
ZONES = CONTENT / "zones"

E, W, N, S = -math.pi / 2, math.pi / 2, 0.0, math.pi  # yaw facing east (+x), west (-x), north (-z), south (+z)
FACING = {"west": E, "east": W, "north": S, "south": N}  # arriving at a side, you face into the zone

# ------------------------------------------------------------------------------------------- map
# Phase 12: where each city and outdoor zone sits on the drawn world map (column x, row y, north up).
# The zone lines bend in places (the world does not fold onto a flat grid), so the cells are drawn by
# hand, with neighbours side by side where they can be. Dungeons are placed inside their zone's cell at
# their entrance (tools/sync_client_content.py), so they need no entry here.
MAP_CELLS = {
    "stormcrown_peaks": (1, 1),
    "frostveil_tundra": (0, 2), "ashen_reach": (1, 2),
    "gloomfen_bog": (-1, 3), "shattered_steppe": (0, 3), "cinderspire_wastes": (1, 3),
    "hollowpine_forest": (-1, 4), "duskmere_shore": (0, 4), "redrock_badlands": (1, 4),
    "thornwood": (-2, 5), "briarwatch_wood": (-1, 5), "saltmarsh_fens": (0, 5), "cragfoot_hills": (1, 5), "cragmouth": (2, 5),
    "emberhold": (-1, 6), "emberglade": (0, 6),
}


def map_cell(zid: str) -> dict:
    x, y = MAP_CELLS[zid]
    return {"x": x, "y": y}


# ------------------------------------------------------------------------------------------- hubs
# Each hub's gates (zone lines and arrival entries) are in its scene.
HUBS = [
    {"id": "emberhold", "name": "Emberhold", "half": 200.0, "spawn": (0.0, 15.0, S),
     "description": "A walled river city built around the Great Forge, whose fire has not gone out in four hundred years.",
     "theme": {"biome": "town", "ground": "#6b6350", "sky": "#4a6491", "fog": "#b39b85"}},
    {"id": "thornwood", "name": "Thornwood", "half": 200.0, "spawn": (0.0, 20.0, N),
     "description": "Halls woven from living briar beneath the Heartwood, the oldest tree in the realm, ringed by its ancient daughters.",
     "theme": {"biome": "grove", "ground": "#4d6a35", "sky": "#6a8fb0", "fog": "#a9c0a0"}},
    {"id": "cragmouth", "name": "Cragmouth", "half": 200.0, "spawn": (0.0, 0.0, S),
     "description": "A fortress-city carved into a mountain's jaw, its stone halls warmed by forges that never cool.",
     "theme": {"biome": "mountain", "ground": "#6a645c", "sky": "#58708f", "fog": "#9c958c"}},
]

# ------------------------------------------------------------------------------------------- outdoor zones
# scatter: (prop, count per 100x100 m); hills: count and height range; camps: how many.
BIOMES = {
    "meadow": {"scatter": [("tree_oak", 2.4), ("rock", 1.1), ("boulder", 0.2), ("reeds", 0.6)], "hills": (22, 2.0, 9.0)},
    "forest": {"scatter": [("tree_oak", 3.5), ("tree_pine", 3.0), ("rock", 0.6), ("mushroom", 0.4)], "hills": (18, 2.0, 8.0)},
    "hills": {"scatter": [("tree_pine", 1.6), ("rock", 1.6), ("boulder", 0.6)], "hills": (30, 6.0, 18.0)},
    "marsh": {"scatter": [("reeds", 3.0), ("tree_dead", 1.0), ("mushroom", 0.5), ("rock", 0.3)], "hills": (14, -2.5, 3.0)},
    "shore": {"scatter": [("tree_pine", 1.2), ("rock", 1.0), ("reeds", 1.2), ("boulder", 0.2)], "hills": (16, 1.0, 7.0)},
    "badlands": {"scatter": [("boulder", 0.9), ("rock", 1.6), ("tree_dead", 0.5), ("ruin_pillar", 0.1)], "hills": (26, 4.0, 16.0)},
    "bog": {"scatter": [("tree_dead", 1.8), ("mushroom", 1.2), ("reeds", 1.8)], "hills": (12, -3.0, 3.0)},
    "pinewood": {"scatter": [("tree_pine", 5.0), ("rock", 0.7), ("boulder", 0.2)], "hills": (20, 3.0, 12.0)},
    "steppe": {"scatter": [("rock", 0.9), ("boulder", 0.3), ("ruin_wall", 0.08), ("ruin_pillar", 0.12)], "hills": (16, 2.0, 10.0)},
    "tundra": {"scatter": [("crystal", 0.5), ("rock", 1.0), ("boulder", 0.5), ("tree_pine", 0.6)], "hills": (22, 3.0, 14.0)},
    "wastes": {"scatter": [("boulder", 0.7), ("rock", 1.4), ("tree_dead", 0.4), ("brazier", 0.03)], "hills": (24, 3.0, 15.0)},
    "ashland": {"scatter": [("tree_dead", 1.0), ("boulder", 0.8), ("rock", 1.2), ("ruin_pillar", 0.15)], "hills": (24, 4.0, 18.0)},
    "peaks": {"scatter": [("boulder", 1.2), ("rock", 1.4), ("tree_pine", 0.8), ("crystal", 0.2)], "hills": (36, 10.0, 30.0)},
}

OUTDOOR = [
    {"id": "emberglade", "name": "The Emberglade", "levels": (1, 8), "half": 400.0, "seed": 101, "biome": "meadow", "camps": 18,
     "description": "Rolling meadows east of Emberhold, where ember rats nest in the warm earth and brigands watch the road.",
     "theme": {"ground": "#5d7a3e", "sky": "#5a7fb5", "fog": "#c4c9b0"}},
    {"id": "briarwatch_wood", "name": "Briarwatch Wood", "levels": (1, 8), "half": 400.0, "seed": 102, "biome": "forest", "camps": 18,
     "description": "The young forest north of Thornwood, watched over by the briar-wardens and thick with wolves and spiders.",
     "theme": {"ground": "#466b33", "sky": "#6a8fb0", "fog": "#a8bda0"}},
    {"id": "cragfoot_hills", "name": "Cragfoot Hills", "levels": (1, 8), "half": 400.0, "seed": 103, "biome": "hills", "camps": 18,
     "description": "Wind-scoured hills below Cragmouth's gate, where goats graze and cave beetles burrow.",
     "theme": {"ground": "#6d7350", "high": "#8a8478", "sky": "#58708f", "fog": "#a8a294"}},
    {"id": "saltmarsh_fens", "name": "The Saltmarsh Fens", "levels": (8, 15), "half": 450.0, "seed": 104, "biome": "marsh", "camps": 16,
     "description": "Tidal fens where the three roads meet: reed-adders in the shallows and a drowned watchtower on every rise.",
     "theme": {"ground": "#5a6b45", "sky": "#7a90a8", "fog": "#9aa89a",
               "water": {"level": -0.9, "color": "#2f413b", "opacity": 0.78}}},
    {"id": "duskmere_shore", "name": "Duskmere Shore", "levels": (15, 22), "half": 450.0, "seed": 105, "biome": "shore", "camps": 16,
     "description": "The long grey shore of the Duskmere, where ferries land and the old lighthouse keeps a lonely watch.",
     "theme": {"ground": "#6e7556", "sky": "#6c86a6", "fog": "#9fa8ad",
               "water": {"level": -0.6, "color": "#3c5868", "opacity": 0.78, "sea": ["-z"]}}},
    {"id": "redrock_badlands", "name": "The Redrock Badlands", "levels": (18, 26), "half": 500.0, "seed": 106, "biome": "badlands", "camps": 18,
     "description": "Sun-baked mesas of red stone, home to ogre clans and the mines they have taken for their own.",
     "theme": {"ground": "#8a5a3a", "high": "#a0705a", "sky": "#c08860", "fog": "#c4a080"}},
    {"id": "hollowpine_forest", "name": "Hollowpine Forest", "levels": (20, 30), "half": 500.0, "seed": 107, "biome": "pinewood", "camps": 18,
     "description": "A dark pine forest whose trees grow hollow with age, where wolves run in packs and treants stir.",
     "theme": {"ground": "#34513a", "sky": "#4f6880", "fog": "#6d8070"}},
    {"id": "gloomfen_bog", "name": "Gloomfen Bog", "levels": (22, 30), "half": 450.0, "seed": 108, "biome": "bog", "camps": 16,
     "description": "A sour black bog where the drowned do not rest and things with too many eyes wait beneath the water.",
     "theme": {"ground": "#3d4a33", "sky": "#4d5a5a", "fog": "#5a6655",
               "water": {"level": -0.7, "color": "#26301f", "opacity": 0.85}}},
    {"id": "shattered_steppe", "name": "The Shattered Steppe", "levels": (30, 38), "half": 550.0, "seed": 109, "biome": "steppe", "camps": 20,
     "description": "Endless grass broken by the ruins of a fallen empire, roamed by drakes and the cultists who serve them.",
     "theme": {"ground": "#7d8050", "sky": "#7896b4", "fog": "#b0b090"}},
    {"id": "frostveil_tundra", "name": "Frostveil Tundra", "levels": (35, 45), "half": 550.0, "seed": 110, "biome": "tundra", "camps": 20,
     "description": "A white waste of ice and wind where the frost wraiths sing and crystals grow from the snow.",
     "theme": {"ground": "#d6dde3", "high": "#f0f4f8", "sky": "#9ab0c8", "fog": "#dfe6ee"}},
    {"id": "cinderspire_wastes", "name": "The Cinderspire Wastes", "levels": (38, 45), "half": 550.0, "seed": 111, "biome": "wastes", "camps": 20,
     "description": "Black glass and smoking vents beneath the Cinderspire, where fire imps dance and obsidian walks.",
     "theme": {"ground": "#3e3430", "high": "#5a4038", "sky": "#6a3a2a", "fog": "#5a3a30"}},
    {"id": "ashen_reach", "name": "The Ashen Reach", "levels": (45, 52), "half": 600.0, "seed": 112, "biome": "ashland", "camps": 22,
     "description": "A grey land where the Emberwyrm's fire fell long ago; trolls hunt the ash and the deathless keep their vigil.",
     "theme": {"ground": "#5a5650", "high": "#76706a", "sky": "#6a6460", "fog": "#7a746c"}},
    {"id": "stormcrown_peaks", "name": "The Stormcrown Peaks", "levels": (50, 60), "half": 600.0, "seed": 113, "biome": "peaks", "camps": 22,
     "description": "The roof of the world, where lightning never stops and the wyrms' children nest above the clouds.",
     "theme": {"ground": "#6c6e72", "high": "#b8bcc4", "sky": "#40506a", "fog": "#8a90a0"}},
]

# Links: (zone A, side A or hub gate entry, zone B, side B or hub gate entry, offset along the side).
# A hub end names its scene's entry (the gate) and the scene's line names the outdoor entry "from_<hub>".
LINKS = [
    ("emberhold", "hub:east_gate", "emberglade", "west", 0.0),
    ("thornwood", "hub:north_gate", "briarwatch_wood", "south", 0.0),
    ("cragmouth", "hub:south_gate", "cragfoot_hills", "north", 0.0),
    ("emberglade", "north", "saltmarsh_fens", "south", 0.0),
    ("briarwatch_wood", "east", "saltmarsh_fens", "west", 0.0),
    ("cragfoot_hills", "west", "saltmarsh_fens", "east", 0.0),
    ("saltmarsh_fens", "north", "duskmere_shore", "south", 0.0),
    ("duskmere_shore", "east", "redrock_badlands", "west", 0.0),
    ("duskmere_shore", "west", "hollowpine_forest", "east", 0.0),
    ("hollowpine_forest", "north", "gloomfen_bog", "south", 0.0),
    ("redrock_badlands", "north", "shattered_steppe", "south", 0.0),
    ("gloomfen_bog", "east", "shattered_steppe", "west", 0.0),
    ("shattered_steppe", "north", "frostveil_tundra", "south", 0.0),
    ("shattered_steppe", "east", "cinderspire_wastes", "west", 0.0),
    ("cinderspire_wastes", "north", "ashen_reach", "south", 0.0),
    ("frostveil_tundra", "east", "stormcrown_peaks", "west", 0.0),
    ("ashen_reach", "north", "stormcrown_peaks", "south", 200.0),
]

# Features placed in outdoor zones: (zone, kind, x, z, arg). kinds:
#   dungeon  - a cave mouth whose line enters dungeon `arg` (its exit returns to entry "from_<arg>")
#   ring     - a Druid ring of standing stones: travel point `arg`
#   spire    - a Wizard spire of crystal: travel point `arg`
#   outpost  - tents, a fire, and the NPCs in OUTPOSTS[arg]
#   dock     - a pier and a boat, with ferry `arg` (WORLD_NPCS)
FEATURES = [
    ("emberglade", "dungeon", 250.0, -200.0, "rattlebone_warren"),
    ("saltmarsh_fens", "dungeon", -260.0, -250.0, "mirefang_hollow"),
    ("duskmere_shore", "dungeon", 300.0, 200.0, "sunken_bastion"),
    ("redrock_badlands", "dungeon", -250.0, -300.0, "cinderdeep_mines"),
    ("gloomfen_bog", "dungeon", 220.0, -260.0, "hollowmere_crypts"),
    ("shattered_steppe", "dungeon", 300.0, -300.0, "stormspire_ruins"),
    ("frostveil_tundra", "dungeon", -300.0, -250.0, "gloomroot_caverns"),
    ("ashen_reach", "dungeon", 300.0, 300.0, "deathless_sanctum"),
    ("ashen_reach", "dungeon", -350.0, -350.0, "obsidian_citadel"),
    ("stormcrown_peaks", "dungeon", 300.0, -350.0, "emberwyrm_lair"),
    ("emberglade", "ring", -150.0, 220.0, "ring_emberglade"),
    ("briarwatch_wood", "ring", 180.0, -150.0, "ring_briarwatch"),
    ("cragfoot_hills", "spire", -160.0, 120.0, "spire_cragfoot"),
    ("saltmarsh_fens", "outpost", 0.0, 60.0, "saltmarsh_camp"),
    ("duskmere_shore", "dock", 0.0, -330.0, "duskmere_ferry"),
    ("duskmere_shore", "outpost", 60.0, -240.0, "duskmere_camp"),
    ("redrock_badlands", "spire", 220.0, 200.0, "spire_redrock"),
    ("hollowpine_forest", "ring", -200.0, -150.0, "ring_hollowpine"),
    ("shattered_steppe", "outpost", 0.0, 0.0, "steppe_camp"),
    ("shattered_steppe", "spire", -260.0, -260.0, "spire_steppe"),
    ("frostveil_tundra", "ring", 150.0, 250.0, "ring_frostveil"),
    ("ashen_reach", "outpost", -200.0, 150.0, "ashen_camp"),
    ("ashen_reach", "ring", 260.0, -100.0, "ring_ashen"),
    ("stormcrown_peaks", "spire", -250.0, -250.0, "spire_stormcrown"),
]
# Phase 59: outposts put up in zones that had none, after everything else in the zone (so its props, camps and roads
# stay where they were): (x, z, OUTPOSTS key). At the crossing in the zone's middle where that is clear of camps;
# elsewhere a short path runs out to it.
LATE_OUTPOSTS = {
    "redrock_badlands": (0.0, 0.0, "redrock_camp"),
    "hollowpine_forest": (-50.0, 0.0, "hollowpine_camp"),  # (an ogre camp is too near the crossing)
    "gloomfen_bog": (0.0, 0.0, "gloomfen_camp"),
    "frostveil_tundra": (0.0, 0.0, "frostveil_camp"),
    "cinderspire_wastes": (0.0, 0.0, "cinderspire_camp"),
    "stormcrown_peaks": (0.0, 0.0, "stormcrown_camp"),
}
OUTPOST_CLEAR = 26.0       # metres round an outpost's fire kept free of scattered props
OUTPOST_CAMP_CLEAR = 70.0  # and of monsters' camps
# Phase 25: rivers, placed by hand (their bends, smoothed by world_routes.make_river) to keep clear of the
# zone lines and features; they run on past the zone's edges into the hills beyond. Hills that would reach
# a river's channel are left out, so rivers run through low ground. Optional per river: width, bank,
# level, depth (world_routes.RIVER_DEFAULTS).
RIVERS = {
    "emberglade": [{"points": [(170, -480), (130, -300), (180, -120), (120, 60), (150, 240), (90, 480)]}],
    "briarwatch_wood": [{"points": [(60, -480), (40, -300), (110, -140), (200, 20), (300, 140), (480, 200)]}],
    "hollowpine_forest": [{"points": [(-580, 60), (-380, 120), (-220, 60), (-100, 180), (-60, 360), (-20, 580)], "width": 10.0}],
    "shattered_steppe": [{"points": [(-630, -140), (-420, -90), (-230, -170), (-40, -140), (150, -110), (340, -170), (630, -230)],
                          "width": 14.0, "bank": 7.0}],
}

TRAVEL_NAMES = {
    "ring_emberglade": "The Emberglade Ring", "ring_briarwatch": "The Briarwatch Ring", "ring_hollowpine": "The Hollowpine Ring",
    "ring_frostveil": "The Frostveil Ring", "ring_ashen": "The Ashen Ring",
    "spire_cragfoot": "The Cragfoot Spire", "spire_redrock": "The Redrock Spire", "spire_steppe": "The Steppe Spire",
    "spire_stormcrown": "The Stormcrown Spire",
}

# ------------------------------------------------------------------------------------------- dungeons (6c fills these out)

# Mobs come from content/mobs.json rows tagged with the dungeon (tools/gen_mobs.py): trash fills every room, each
# named rare sometimes takes the place of its trash type in one room, the boss holds the deepest room with two guards.
CRYPT = {"ground": "#4a4038", "wall": "#5a5048", "fog": "#2a2420"}
CAVE = {"ground": "#3e3a34", "wall": "#4c463e", "fog": "#201c18"}
DUNGEONS = [
    {"id": "rattlebone_warren", "name": "Rattlebone Warren", "levels": (2, 11), "seed": 4242, "rooms": 9, "from": "emberglade",
     "description": "Burrows and bone-pits under the Emberglade, where the restless dead of an old battlefield gather.",
     "theme": {"biome": "crypt", **CRYPT}},
    {"id": "mirefang_hollow", "name": "Mirefang Hollow", "levels": (12, 17), "seed": 5151, "rooms": 10, "from": "saltmarsh_fens",
     "description": "A drowned cave under the fens where the mirefolk feed their god, a serpent grown huge on offerings.",
     "theme": {"biome": "cave", "ground": "#3a4434", "wall": "#4a5440", "fog": "#1c241a"}},
    {"id": "sunken_bastion", "name": "The Sunken Bastion", "levels": (18, 24), "seed": 6262, "rooms": 11, "from": "duskmere_shore",
     "description": "A sea fort the Duskmere swallowed whole. Its drowned garrison still keeps the watch.",
     "theme": {"biome": "ruin", "ground": "#3c4a50", "wall": "#4e5c62", "fog": "#16242a"}},
    {"id": "cinderdeep_mines", "name": "The Cinderdeep Mines", "levels": (21, 27), "seed": 7373, "rooms": 12, "from": "redrock_badlands",
     "description": "Ogre-dug tunnels into a seam of living fire, worked by slaves and watched by the Cinder Foreman.",
     "theme": {"biome": "mine", "ground": "#4a3428", "wall": "#5e4030", "fog": "#2a140a"}},
    {"id": "hollowmere_crypts", "name": "The Hollowmere Crypts", "levels": (27, 33), "seed": 8484, "rooms": 12, "from": "gloomfen_bog",
     "description": "The sunken abbey of Hollowmere, whose monks swore to serve beyond death and kept their word.",
     "theme": {"biome": "crypt", **CRYPT}},
    {"id": "stormspire_ruins", "name": "The Stormspire Ruins", "levels": (34, 41), "seed": 9595, "rooms": 13, "from": "shattered_steppe",
     "description": "The broken tower of a fallen empire's storm-mages, reclaimed by cultists who would call the lightning back.",
     "theme": {"biome": "ruin", "ground": "#4a4a50", "wall": "#5e5e66", "fog": "#20202a"}},
    {"id": "gloomroot_caverns", "name": "The Gloomroot Caverns", "levels": (40, 46), "seed": 10606, "rooms": 13, "from": "frostveil_tundra",
     "description": "Warm caves under the ice where roots as thick as towers feed on something old.",
     "theme": {"biome": "cave", **CAVE}},
    {"id": "deathless_sanctum", "name": "The Deathless Sanctum", "levels": (47, 53), "seed": 11717, "rooms": 14, "from": "ashen_reach",
     "description": "The hidden temple of the Deathless, where the faithful give up their mortality one ritual at a time.",
     "theme": {"biome": "temple", "ground": "#3a3640", "wall": "#4c4654", "fog": "#16121c"}},
    {"id": "obsidian_citadel", "name": "The Obsidian Citadel", "levels": (52, 58), "seed": 12828, "rooms": 15, "from": "ashen_reach", "raid": True,
     "description": "A fortress of black glass raised by the Obsidian Tyrant. A raid of many is needed to breach it.",
     "theme": {"biome": "citadel", "ground": "#1e1c22", "wall": "#2c2830", "fog": "#0e0c10"}},
    {"id": "emberwyrm_lair", "name": "The Emberwyrm's Lair", "levels": (55, 60), "seed": 13939, "rooms": 16, "from": "stormcrown_peaks", "raid": True,
     "description": "The burning heart of the Stormcrown, where the Emberwyrm sleeps on the hoard of a thousand years.",
     "theme": {"biome": "lair", "ground": "#3a2218", "wall": "#4e2c1e", "fog": "#200c06"}},
]

# ------------------------------------------------------------------------------------------- world NPCs
# Roles this generator owns in content/npcs.json (it keeps every other row).
WORLD_ROLES = ("binder", "teleporter", "ferry", "station", "recruiter", "herald", "delver", "barber", "steward", "deedkeeper")
WORLD_TAG = "world"  # hub clones of trainers/vendors carry "origin": "world" so they can be told apart

# Hub services: (template id in npcs.json, new name). Templates are the test zone's NPCs; the clones
# get the hub's id prefix, the hub's zone, and the position of the hub scene's npc marker.
HUB_ROSTER = {
    "emberhold": {
        "sister_maelis": "Priestess Anwen Hale", "archmage_torvan": "Magister Corvane", "ser_aldric": "Ser Bertrand Ashcroft",
        "lady_vexa": "Dame Morwenna Vey", "warden_ilsa": "Huntmaster Garrow", "maestro_pell": "Minstrel Teodric",
        "elder_brannoch": "Elder Fenna Root", "seer_ruuka": "Spiritcaller Ugga", "magus_orrin": "Summoner Ilsabet",
        "mortician_sable": "Bonewright Castor", "mesmer_liora": "Mindweaver Selis",
        "banker_odell": "Banker Hollis Marr", "auctioneer_mirabel": "Brokerage Clerk Wenna", "provisioner_brannigan": "Provisioner Dunmore",
        "alchemist_oda": "Alchemist Theda", "outfitter_tamsin": "Outfitter Callum", "jeweler_lysa": "Jeweler Orsolya",
    },
    "thornwood": {
        "sister_maelis": "Hierophant Lirelle", "archmage_torvan": "Starreader Aethis", "ser_aldric": "Thornknight Caelen",
        "warden_ilsa": "Pathwarden Sylvi", "maestro_pell": "Songkeeper Merrow", "elder_brannoch": "Archdruid Oaklen",
        "magus_orrin": "Conjurer Faelith", "mesmer_liora": "Dreamspinner Nyra",
        "banker_odell": "Vaultkeeper Elowen", "auctioneer_mirabel": "Tradewarden Ysra", "provisioner_brannigan": "Forager Penrith",
        "alchemist_oda": "Herbalist Maeve", "outfitter_tamsin": "Leafcutter Aris", "jeweler_lysa": "Gemsinger Talia",
    },
    "cragmouth": {
        "sister_maelis": "High Abbot Durnholm", "archmage_torvan": "Runemaster Kezzik", "ser_aldric": "Oathkeeper Bralda",
        "lady_vexa": "Gravelord Vosk", "seer_ruuka": "Stonecaller Grunda", "magus_orrin": "Forgebinder Tikka",
        "mortician_sable": "Deathmonger Ulrec", "mesmer_liora": "Glamourist Pip Quillon",
        "banker_odell": "Coffermaster Grond", "auctioneer_mirabel": "Haggler Nix Brassbolt", "provisioner_brannigan": "Quartermaster Dorga",
        "alchemist_oda": "Distiller Fizzle", "outfitter_tamsin": "Hidemonger Brakka", "jeweler_lysa": "Stonecutter Hesketh",
    },
}

# Outposts in the wilds: vendors of the zone's band and a soulbinder. (template id, new name) lists.
OUTPOSTS = {
    "saltmarsh_camp": [("provisioner_brannigan", "Fenwife Hulda"), ("outfitter_tamsin", "Reedtanner Moss"), ("binder", "Soulbinder Asha")],
    "duskmere_camp": [("provisioner_brannigan", "Netmender Corrin"), ("smith_garrick", "Smith Oswin Grey"), ("alchemist_oda", "Tidewife Senna"),
                      ("binder", "Soulbinder Tamsk")],
    "steppe_camp": [("provisioner_brannigan", "Sutler Rhoswen"), ("armorer_varra", "Armorer Kael Dunmere"), ("jeweler_lysa", "Trinketeer Ozzo"),
                    ("binder", "Soulbinder Imra")],
    "ashen_camp": [("provisioner_brannigan", "Ashwalker Vey"), ("armsdealer_hesk", "Arms Dealer Morgrin"), ("alchemist_oda", "Cinderbrewer Lotte"),
                   ("binder", "Soulbinder Rhun")],
    # Phase 59
    "redrock_camp": [("provisioner_brannigan", "Waterseller Jorun"), ("smith_garrick", "Smith Halda Redhand"), ("binder", "Soulbinder Osk")],
    "hollowpine_camp": [("provisioner_brannigan", "Trapper Nils Alder"), ("smith_garrick", "Bladewright Corra"), ("binder", "Soulbinder Fenn")],
    "gloomfen_camp": [("provisioner_brannigan", "Peatcutter Marl"), ("alchemist_oda", "Leechwife Ottoline"), ("binder", "Soulbinder Quen")],
    "frostveil_camp": [("provisioner_brannigan", "Sledmaster Ivo"), ("armorer_varra", "Furrier Signe Holt"), ("binder", "Soulbinder Ylva")],
    "cinderspire_camp": [("provisioner_brannigan", "Ashcook Benno"), ("armorer_varra", "Glasswright Dessa"), ("alchemist_oda", "Brimstone Hattie"),
                         ("binder", "Soulbinder Karrow")],
    "stormcrown_camp": [("provisioner_brannigan", "Quartermaster Ulf Highfell"), ("armsdealer_hesk", "Stormsmith Brandt"), ("alchemist_oda", "Apothecary Runa"),
                        ("binder", "Soulbinder Eirik")],
}

WAYSTONES = {"emberhold": "Stonewarden Oric", "thornwood": "Stonewarden Elnara", "cragmouth": "Stonewarden Bruk"}
SOULBINDERS = {"emberhold": "Soulbinder Hathra", "thornwood": "Soulbinder Ilyra", "cragmouth": "Soulbinder Thane Morrow"}
WAYSTONE_FEE = 50
# Phase 62: who keeps the list of companions for hire (content/companions.json), beside the road from the waystone into
# town, facing it. (No scene marker, like the stablemasters.) name, x, z, yaw, greeting.
RECRUITERS = {
    "emberhold": ("Paymaster Gerda Holt", -6.5, 39.0, E, "Short of hands? I keep the list of those who fight for pay and come back for more. Honest folk, most of them."),
    "thornwood": ("Roadwarden Tamsil", -6.5, 43.0, E, "The wood is no place to walk alone. These have asked to be found by someone with a purpose, and a purse."),
    "cragmouth": ("Musterer Odrik Coalhand", -6.5, 38.0, E, "Good arms, fair price, no singing. Well. One of them sings. Pick your lot."),
}

# Phase 82 to 84: and at the six outposts nearest the dungeons of levels 15 to 60, so that company is not a walk of three zones
# away. zone -> (id, name, x and z from the outpost's fire, yaw, greeting).
CAMP_RECRUITERS = {
    "duskmere_shore": ("duskmere_recruiter", "Crewmistress Bodil Varn", 9.0, 0.5, W, "Going down into the Bastion? Not alone, you are not. These will wade in with you, for a price."),
    "redrock_badlands": ("redrock_recruiter", "Hiring-Clerk Casimir Dole", 7.5, -7.5, 3 * math.pi / 4, "Mines, ogres, both? I have people for that. Sign here, and here. Your own name, please."),
    "shattered_steppe": ("steppe_recruiter", "Swordbroker Elke Marrin", -9.5, 2.5, E, "The caravans leave me their guards between runs. They would sooner fight than play dice with me again."),
    # Phase 83
    "frostveil_tundra": ("frostveil_recruiter", "Icewarden Hallbera Voss", -9.5, 2.5, E, "Nobody goes down into those caves alone, not since the six. I have four who will go with you, and they all know the way back up."),
    "ashen_reach": ("ashen_recruiter", "Captain Idony Farrow", 9.0, 0.5, W, "What is left of my company is looking for work. They have been to the Sanctum's door. They would like to see the inside, once, and leave."),
    # Phase 84
    "stormcrown_peaks": ("stormcrown_recruiter", "Banner-Sergeant Tyra Kolde", -9.5, 2.5, E, "I had sixty under the banner. I have four who are still bored. Take them up there, please, before they teach the giants to play dice."),
}

# Phase 64: who cries the group board's notices, across the road from the recruiter, facing it. name, x, z, yaw, greeting.
HERALDS = {
    "emberhold": ("Herald Piers Lanthorn", 6.5, 39.0, W, "Seeking company, or offering it? It is all on the board. Read it, or put up a notice and I will cry it."),
    "thornwood": ("Leafcaller Ysmere", 6.5, 43.0, W, "The wood carries a voice a long way, if it is the right voice. Tell the board what you seek, and I will call it."),
    "cragmouth": ("Bellman Gudrun Tock", 6.5, 38.0, W, "Notices up, names clear, no poetry! Pin it to the board and I'll see that all of Cragmouth hears it."),
}

# Phase 66: who opens the ways down, beside the recruiter: tools/delves.py WARDENS (name, x, z, side, greeting).

# Phase 75: the barber, on the recruiter's other side, facing the road. name, x, z, yaw, greeting.
BARBERS = {
    "emberhold": ("Barber Wystan Combe", -6.5, 43.5, E, "Sit, sit! A new face for the season, or only the ends? I have cut captains and chimney sweeps, and nobody has asked for the hair back."),
    "thornwood": ("Lockweaver Aelis", -6.5, 47.5, E, "Hair remembers every wind it has been in. Shall I comb some of them out, or put in something new?"),
    "cragmouth": ("Beardwright Hulda Flint", -6.5, 42.5, E, "Beards braided, beards shorn, beards begun. I do the tops too, if you must. Mind the shears, they bite."),
}

# Ferries: (npc id, zone, name, x, z, yaw, destinations). Hub ferries stand at their scene's dock marker.
FERRIES = [
    ("emberhold_ferry", "emberhold", "Ferry Master Wilda", 150.0, 140.0, S, [("duskmere_landing", 30, 10.0)]),
    ("thornwood_ferry", "thornwood", "Bargemistress Feyn", 160.0, 50.0, E, [("duskmere_landing", 30, 10.0)]),
    ("duskmere_ferry", "duskmere_shore", "Ferry Master Haldane", 8.0, -320.0, S, [("emberhold_dock", 30, 10.0), ("thornwood_dock", 30, 10.0)]),
]
# Travel points that are not features: the docks (where ferries land). Hub docks match their scene's dock entry.
DOCK_POINTS = [
    ("emberhold_dock", "The Emberhold Docks", "emberhold", 150.0, 150.0, S),
    ("thornwood_dock", "The Thornwood Landing", "thornwood", 150.0, 60.0, W),
    ("duskmere_landing", "The Duskmere Landing", "duskmere_shore", 0.0, -300.0, S),
]


def r1(v: float) -> float:
    return round(v, 1)


def side_spot(half: float, side: str, off: float, inset: float) -> tuple[float, float]:
    if side == "west":
        return -half + inset, off
    if side == "east":
        return half - inset, off
    if side == "north":
        return off, -half + inset
    return off, half - inset


def load_mobs() -> list[dict]:
    return json.loads((CONTENT / "mobs.json").read_text(encoding="utf-8"))["mobs"]


# Camps placed first near a starter zone's (levels from 1) first entry, by level.
STARTER_CAMP_LEVELS = [1, 1, 2, 2, 3]


# Phase 80: camps set by hand, besides those the seed scatters: what the middle road (tools/middle_quests.py) sends people after,
# and creatures of the levels the scatter left out. zone -> (mob, x, z). They come last, so all else stays where it was.
SET_CAMPS = {
    "saltmarsh_fens": [("bone_warrior", -180.0, 60.0), ("bone_warrior", 140.0, -300.0), ("skulk_hexer", 250.0, -90.0), ("skulk_hexer", 110.0, -50.0),
                       ("webspinner", -90.0, -250.0), ("webspinner", 320.0, -300.0)],
    "duskmere_shore": [("mirefolk_spearman", 80.0, 380.0), ("mirefolk_spearman", 40.0, 210.0)],
    # Phase 81: and the far road (tools/far_quests.py).
    "hollowpine_forest": [("mirefolk_chieftain", -230.0, 400.0)],
    "gloomfen_bog": [("drowned_bones", 330.0, 330.0), ("bog_wisp", -230.0, 30.0), ("mire_horror", 300.0, -160.0)],
    "shattered_steppe": [("steppe_drakeling", -330.0, -60.0), ("steppe_drakeling", 420.0, 90.0), ("plains_stalker", 160.0, 200.0), ("plains_stalker", -170.0, 330.0),
                         ("ashen_acolyte", -230.0, 440.0), ("cliff_harpy", 380.0, -440.0)],
    # Phase 83: and the late road (tools/late_quests.py).
    "frostveil_tundra": [("ice_wolf", 235.0, 255.0), ("ice_wolf", -130.0, 330.0), ("frost_spider", 200.0, 400.0), ("frost_spider", -200.0, 160.0),
                         ("frost_specter", 180.0, 60.0), ("frost_specter", -300.0, -40.0), ("shadowsilk_stalker", -180.0, -330.0), ("shadowsilk_stalker", -470.0, -300.0),
                         ("shadowsilk_stalker", 250.0, -420.0)],
    "cinderspire_wastes": [("ember_scarab", -330.0, 180.0), ("magma_imp", 150.0, 380.0), ("magma_imp", -120.0, 330.0), ("cinder_drake", -300.0, 400.0)],
    "ashen_reach": [("ashbone_legionnaire", -330.0, 330.0), ("deathless_adept", -60.0, 200.0), ("deathless_wraith", -100.0, 480.0), ("deathless_wraith", 330.0, 180.0),
                    ("ash_wyrmling", 60.0, -60.0),
                    # Phase 84: and the last stretch (tools/last_quests.py).
                    ("glass_thrall", -450.0, -420.0), ("glass_thrall", -480.0, -250.0), ("glass_thrall", -290.0, -490.0), ("deathless_knight", 430.0, -40.0)],
    "stormcrown_peaks": [("stormfang", -330.0, 170.0), ("stormfang", 50.0, -240.0), ("stormlost_climber", -480.0, -130.0), ("stormlost_climber", -320.0, -430.0),
                         ("stormlost_climber", 90.0, -400.0), ("wyrmcaller", 190.0, -470.0), ("wyrmcaller", 440.0, -450.0), ("wyrmcaller", 370.0, -30.0),
                         ("thunderhawk", -60.0, 230.0), ("ash_wyrmling", -230.0, 320.0), ("storm_giant", 530.0, -250.0), ("storm_drake", -470.0, -470.0)],
}

# Phase 82: a camp set by hand for somebody alone, of beasts that all come when one is struck (the robot player died 22 times
# at the three wolves together): its three keep this far from its middle, each out of the others' call.
SPREAD_CAMPS = {("shattered_steppe", "plains_stalker"): 26.0, ("frostveil_tundra", "ice_wolf"): 26.0, ("stormcrown_peaks", "stormfang"): 26.0}

# Phase 83: and three close together, for whoever is to catch them with one spell (tools/class_lessons.py): after level 35 the
# seed scatters its creatures two by two.
TIGHT_CAMPS = {"shattered_steppe": [("cinder_zealot", 380.0, 240.0), ("plains_stalker", -160.0, 140.0)], "cinderspire_wastes": [("flamecaller", 360.0, -130.0)],
               "ashen_reach": [("ashbone_legionnaire", -180.0, -390.0)]}


def set_camp(zid: str, mob: str, x: float, z: float) -> list[dict]:
    apart = SPREAD_CAMPS.get((zid, mob))
    if apart is None:
        return [{"mob": mob, "x": x, "z": z, "count": 3, "radius": 14.0}]
    return [{"mob": mob, "x": r1(x + math.sin(a) * apart), "z": r1(z + math.cos(a) * apart), "count": 1, "radius": 5.0}
            for a in (0.0, 2 * math.pi / 3, 4 * math.pi / 3)]


def pick_mob(mobs: list[dict], level: int, biome: str, rng: random.Random) -> str:
    """A wild mob near `level` (named and boss mobs excluded), preferring the biome's families."""
    wild = [m for m in mobs if not m.get("named") and not m.get("boss") and not m.get("dungeon") and m["id"] != "grimjaw"
            and not m.get("guard") and m.get("biomes") != []]  # (at home nowhere: a world event's, Phase 65)
    pref = [m for m in wild if biome in m.get("biomes", [])]
    for pool in (pref, wild):
        near = [m for m in pool if abs(m["level"] - level) <= (1 if level <= 3 else 2)]  # the first levels stay close
        if near:
            return rng.choice(sorted(near, key=lambda m: m["id"]))["id"]
    return min(wild, key=lambda m: (abs(m["level"] - level), m["id"]))["id"]


def gentlest_first(camps: list[dict], mobs: list[dict], start: tuple[float, float]) -> None:
    """Phase 78: of the camps by a starter zone's gate the easiest are the nearest to it, and the first two the very easiest: the
    guide's arrow leads to the nearest. Only who is where changes, not where the camps are."""
    level = {m["id"]: m["level"] for m in mobs}
    who = sorted((s["mob"] for s in camps), key=lambda m: (level[m], m))
    for i, s in enumerate(sorted(camps, key=lambda s: math.hypot(s["x"] - start[0], s["z"] - start[1]))):
        s["mob"] = who[0] if i < 2 else who[i]


def links_of(zid: str) -> list[tuple[str, str, str]]:
    """(side or hub gate, other zone, other side) for each link touching zid."""
    out = []
    for a, sa, b, sb, _ in LINKS:
        if a == zid:
            out.append((sa, b, sb))
        if b == zid:
            out.append((sb, a, sa))
    return out


def link_offset(zid: str, other: str) -> float:
    for a, _, b, _, off in LINKS:
        if {a, b} == {zid, other}:
            return off
    return 0.0


class ZoneBuild:
    """Props, collision and clear areas for one outdoor zone."""

    def __init__(self, half: float):
        self.half = half
        self.props: list[dict] = []
        self.obstacles: list[dict] = []
        self.walls: list[dict] = []
        self.clear: list[tuple[float, float, float]] = []
        # Each placed prop with the collision it added (to drop scattered props later, Phase 25).
        self.parts: list[tuple[dict, list[dict], list[dict]]] = []

    def place(self, prop: str, x: float, z: float, yaw: float, keep_clear: float = 0.0) -> None:
        self.props.append({"prop": prop, "x": r1(x), "z": r1(z), "yaw": round(yaw, 3)})
        n_obs, n_walls = len(self.obstacles), len(self.walls)
        self._shapes(prop, x, z, yaw)
        self.parts.append((self.props[-1], self.obstacles[n_obs:], self.walls[n_walls:]))
        if keep_clear:
            self.clear.append((x, z, keep_clear))

    def drop(self, first: int, keep) -> None:
        """Drops the props placed from part `first` on that `keep(prop)` refuses, with their collision."""
        gone = [p for p in self.parts[first:] if not keep(p[0])]
        ids = {id(d) for p in gone for d in [p[0], *p[1], *p[2]]}
        self.props = [d for d in self.props if id(d) not in ids]
        self.obstacles = [d for d in self.obstacles if id(d) not in ids]
        self.walls = [d for d in self.walls if id(d) not in ids]
        self.parts = [p for p in self.parts if id(p[0]) not in ids]

    def _shapes(self, prop: str, x: float, z: float, yaw: float) -> None:
        c, s = math.cos(yaw), math.sin(yaw)
        for shape in PROPS[prop]["collision"]:
            if shape[0] == "cyl":
                _, rad, lx, lz = shape
                self.obstacles.append({"x": r1(x + lx * c + lz * s), "z": r1(z - lx * s + lz * c), "radius": rad})
            else:
                _, bsx, bsz, lx, lz, byaw = shape
                self.walls.append({"x": r1(x + lx * c + lz * s), "z": r1(z - lx * s + lz * c), "hx": bsx / 2, "hz": bsz / 2,
                                   "yaw": round(yaw + math.radians(byaw), 4)})

    def is_clear(self, x: float, z: float, roads: list) -> bool:
        if any(math.hypot(x - cx, z - cz) < cr for cx, cz, cr in self.clear):
            return False
        for (ax, az), (bx, bz) in roads:
            dx, dz = bx - ax, bz - az
            ll = dx * dx + dz * dz
            t = 0.0 if ll == 0 else max(0.0, min(1.0, ((x - ax) * dx + (z - az) * dz) / ll))
            if math.hypot(ax + dx * t - x, az + dz * t - z) < 9.0:
                return False
        return True


def off_routes(x: float, z: float, roads: list, rivers: list) -> bool:
    """Phase 25: 9 m from every road's line and 3 m past every river's banks."""
    if any(line_distance(x, z, rd["points"]) < 9.0 for rd in roads):
        return False
    return all(line_distance(x, z, r["points"]) >= reach(r) + 3.0 for r in rivers)


OUTPOST_TENTS = [(-12.0, -8.0), (12.0, -8.0), (-12.0, 10.0), (12.0, 10.0)]  # from its fire


def tents_off_roads(zid: str, fx: float, fz: float, roads: list[dict]) -> list[tuple[float, float]]:
    """Phase 59: OUTPOST_TENTS, each moved the least it takes to stand clear of the zone's roads, of the others and of the
    people round the fire (the quest giver and the bounty clerk stand at (8, 8) and (-8, 8))."""
    out: list[tuple[float, float]] = []

    def clear(x: float, z: float) -> bool:
        return all(line_distance(fx + x, fz + z, r["points"]) >= r["width"] / 2 + 4.0 for r in roads) and \
            all(math.hypot(x - ox, z - oz) >= 9.0 for ox, oz in out) and \
            all(math.hypot(x - ox, z - oz) >= 4.4 for ox, oz in ((8.0, 8.0), (-8.0, 8.0)))
    ring = [(r1(math.cos(math.radians(a)) * r), r1(math.sin(math.radians(a)) * r)) for r in (12.0, 14.0, 16.0, 18.0, 20.0) for a in range(0, 360, 10)]
    for dx, dz in OUTPOST_TENTS:
        spots = [p for p in [(dx, dz), *sorted(ring, key=lambda p: math.hypot(p[0] - dx, p[1] - dz))] if clear(*p)]
        if not spots:
            raise SystemExit(f"{zid}: no room for a tent off the roads at the outpost ({fx:.0f}, {fz:.0f}); move it")
        out.append(spots[0])
    return out


def build_outpost(b: "ZoneBuild", npcs: list[dict], zid: str, fx: float, fz: float, arg: str, tents: list[tuple[float, float]] | None = None) -> None:
    """Tents round a fire, with the NPCs of OUTPOSTS[arg] in a ring about it."""
    for i, (dx, dz) in enumerate(tents or OUTPOST_TENTS):
        b.place("tent", fx + dx, fz + dz, (math.pi / 2) * (i % 2))
    b.place("brazier", fx, fz, 0.0)
    b.clear.append((fx, fz, OUTPOST_CLEAR))
    for i, (template, name) in enumerate(OUTPOSTS[arg]):
        a = 2 * math.pi * i / len(OUTPOSTS[arg])
        nx, nz = r1(fx + math.cos(a) * 5.0), r1(fz + math.sin(a) * 5.0)
        if template == "binder":
            npcs.append({"id": f"{arg.split('_')[0]}_soulbinder", "name": name, "role": "binder", "model": "humanoid", "level": 60, "zone": zid,
                         "x": nx, "z": nz, "yaw": 0.0, "greeting": "Even out here, a soul can find its anchor.", "travel": [{"dest": "bind"}]})
        else:
            npcs.append(clone(template, f"{arg.split('_')[0]}_{template.split('_')[0]}", name, zid, nx, nz))
    if zid in CAMP_RECRUITERS:  # Phase 82
        rid, name, dx, dz, yaw, greeting = CAMP_RECRUITERS[zid]
        npcs.append({"id": rid, "name": name, "role": "recruiter", "model": "humanoid", "level": 50, "zone": zid,
                     "x": r1(fx + dx), "z": r1(fz + dz), "yaw": yaw, "greeting": greeting})


def late_outpost(spec: dict, b: "ZoneBuild", scattered: int, npcs: list[dict], roads: list[dict], rivers: list[dict], spawns: list[dict]) -> None:
    """Phase 59: a zone's outpost from LATE_OUTPOSTS, put up in a zone already laid out (`spawns`: every spawn in it)."""
    zid = spec["id"]
    if zid not in LATE_OUTPOSTS:
        return
    fx, fz, arg = LATE_OUTPOSTS[zid]
    for s in spawns:
        at = [(s["x"], s["z"])]
        if "patrol" in s:
            p = s["patrol"]
            at = [tuple(pt) for pt in roads[p["road"]]["points"][p["from"]:p["to"] + 1]]
        if any(math.hypot(x - fx, z - fz) < OUTPOST_CAMP_CLEAR for x, z in at):
            raise SystemExit(f"{zid}: the outpost at ({fx:.0f}, {fz:.0f}) is within {OUTPOST_CAMP_CLEAR:.0f} m of {s['mob']}; move it")
    if any(line_distance(fx, fz, r["points"]) < OUTPOST_CLEAR + reach(r) for r in rivers):
        raise SystemExit(f"{zid}: a river runs through the outpost at ({fx:.0f}, {fz:.0f}); move it")
    if math.hypot(fx, fz) > 20.0:
        roads.append({"kind": "path", "width": PATH_WIDTH, "points": road((0.0, 0.0), (fx, fz), random.Random(f"outpost:{zid}"))})
    b.drop(scattered, lambda p: math.hypot(p["x"] - fx, p["z"] - fz) >= OUTPOST_CLEAR and off_routes(p["x"], p["z"], roads, rivers)
           if p["prop"] not in ("campfire", "bedroll", "tent") else True)
    build_outpost(b, npcs, zid, fx, fz, arg, tents_off_roads(zid, fx, fz, roads))


def outdoor(spec: dict, mobs: list[dict], npcs: list[dict], travel: list[dict]) -> dict:
    rng = random.Random(spec["seed"])
    half = spec["half"]
    biome = BIOMES[spec["biome"]]
    zid = spec["id"]
    z = {"id": zid, "name": spec["name"], "kind": "outdoor", "levels": {"min": spec["levels"][0], "max": spec["levels"][1]},
         "description": spec["description"], "bounds": {"min_x": -half, "min_z": -half, "max_x": half, "max_z": half}}
    n_hills, lo, hi = biome["hills"]
    hills = [[r1(rng.uniform(-half, half)), r1(rng.uniform(-half, half)), r1(rng.uniform(40, 150)), r1(rng.uniform(lo, hi))]
             for _ in range(n_hills)]
    rivers = [make_river(r) for r in RIVERS.get(zid, [])]
    hills = clear_of_rivers(hills, rivers)
    z["terrain"] = {"base": 0.0, "hills": hills}
    b = ZoneBuild(half)
    # Phase 25: each link's gate (just inside its zone line, where the road comes in) and arrival entry.
    gates: list[tuple[tuple[float, float], tuple[float, float], tuple[float, float]]] = []
    entries: list[dict] = []
    lines: list[dict] = []
    wardens: list[dict] = []
    # Sides that link to neighbours: a line at the edge and an arrival entry 40 m in.
    for side, other, other_side in links_of(zid):
        if other in HUB_GUARDS:
            # Phase 12: two of the city's guards keep its gate on this side, where a monster led toward
            # town is caught (monsters never cross into the city's own zone).
            gid = HUB_GUARDS[other][0]
            for d in (-10.0, 10.0):
                wx, wz = side_spot(half, side, link_offset(zid, other) + d, 22.0)
                wardens.append({"mob": gid, "x": r1(wx), "z": r1(wz), "count": 1, "radius": 0.0})
        off = link_offset(zid, other)
        lx, lz = side_spot(half, side, off, 6.0)
        ex, ez = side_spot(half, side, off, 40.0)
        along_x = side in ("north", "south")
        # The gate stands where the road crosses into the zone: its two pillars beside the road block like posts.
        gx, gz = side_spot(half, side, off, 16.0)
        dx, dz = ex - gx, ez - gz
        gyaw = math.atan2(dx, dz)
        for s in (-1.0, 1.0):
            px = gx + math.cos(gyaw) * s * (PATH_WIDTH * 0.5 + 1.4)
            pz = gz - math.sin(gyaw) * s * (PATH_WIDTH * 0.5 + 1.4)
            b.obstacles.append({"x": r1(px), "z": r1(pz), "radius": 0.8})
        lines.append({"id": f"to_{other}", "x": lx, "z": lz, "hx": 30.0 if along_x else 6.0, "hz": 6.0 if along_x else 30.0,
                      "to": other, "entry": other_side[4:] if other_side.startswith("hub:") else f"from_{zid}",
                      "gate": {"x": r1(gx), "z": r1(gz), "yaw": round(gyaw, 4)}})
        gates.append((side_spot(half, side, off, 0.0), (gx, gz), (ex, ez)))
        entries.append({"id": f"from_{other}", "x": ex, "z": ez, "yaw": round(FACING[side], 4)})
        b.clear.append((lx, lz, 40.0))
        b.clear.append((ex, ez, 14.0))
    features = [f for f in FEATURES if f[0] == zid]
    for _, kind, fx, fz, arg in features:
        if kind == "dungeon":
            b.place("cave_mouth", fx, fz, 0.0, 22.0)
            lines.append({"id": f"to_{arg}", "x": fx, "z": r1(fz - 1.0), "hx": 3.5, "hz": 1.5, "to": arg, "entry": "entrance"})
            entries.append({"id": f"from_{arg}", "x": fx, "z": r1(fz + 20.0), "yaw": round(S, 4)})
        elif kind in ("ring", "spire"):
            for i in range(6 if kind == "ring" else 4):
                a = 2 * math.pi * i / (6 if kind == "ring" else 4)
                r = 9.0 if kind == "ring" else 6.0
                b.place("ruin_pillar" if kind == "ring" else "crystal", fx + math.cos(a) * r, fz + math.sin(a) * r, a)
            b.clear.append((fx, fz, 16.0))
            travel.append({"id": arg, "name": TRAVEL_NAMES[arg], "zone": zid, "x": fx, "z": fz, "yaw": 0.0})
        elif kind == "outpost":
            build_outpost(b, npcs, zid, fx, fz, arg)
        elif kind == "dock":
            b.place("dock", fx, fz, 0.0)
            b.place("boat", fx + 10.0, fz - 4.0, 0.0)
            b.clear.append((fx, fz, 30.0))
    # Phase 25: roads. From each zone line's edge through its gate and arrival point to the zone's middle,
    # and from the middle out to each feature; they wander a little (their own random numbers, so the rest
    # of the zone is drawn as before). Props keep off them; a bridge carries each over a river it crosses.
    route_rng = random.Random(spec["seed"] * 7919 + 25)
    roads: list[dict] = []
    for edge, gate, entry in gates:
        straight = [[r1(edge[0]), r1(edge[1])], [r1(entry[0]), r1(entry[1])]]
        roads.append({"kind": "path", "width": PATH_WIDTH, "points": straight[:1] + road(entry, (0.0, 0.0), route_rng)})
    for _, kind, fx, fz, _arg in features:
        if kind == "dungeon":
            end = (fx, fz + 20.0)  # the mouth's arrival point, in front of it
        elif kind in ("ring", "spire"):
            d = math.hypot(fx, fz)
            end = (fx - fx / d * 14.0, fz - fz / d * 14.0) if d > 14.0 else (fx, fz)
        else:
            end = (fx, fz)
        if math.hypot(*end) > 20.0:
            roads.append({"kind": "path", "width": PATH_WIDTH, "points": road((0.0, 0.0), end, route_rng)})
    for r in rivers:
        for cx, cz, cr in b.clear:
            if cr > 5.0 and line_distance(cx, cz, r["points"]) < cr + reach(r):
                raise SystemExit(f"{zid}: a river runs through a feature or zone line at ({cx:.0f}, {cz:.0f}); move its bends")
    # The scatter draws its random numbers exactly as before Phase 25 (against the old straight lines from
    # each entry to the middle), so every zone keeps its props and camps; those that land on a road or a
    # river are dropped afterwards.
    straight = [((e["x"], e["z"]), (0.0, 0.0)) for e in entries]
    scattered = len(b.parts)
    margin = 15.0
    area = (2 * half / 100.0) ** 2
    for prop, density in biome["scatter"]:
        count = int(density * area)
        placed = tries = 0
        while placed < count and tries < count * 30:
            tries += 1
            x = rng.uniform(-half + margin, half - margin)
            zz = rng.uniform(-half + margin, half - margin)
            if not b.is_clear(x, zz, straight):
                continue
            b.place(prop, x, zz, rng.uniform(-math.pi, math.pi))
            b.clear.append((x, zz, 4.0))
            placed += 1
    b.drop(scattered, lambda p: off_routes(p["x"], p["z"], roads, rivers))
    # Camps: level rises with distance from the first (lowest) entry.
    start = (entries[0]["x"], entries[0]["z"]) if entries else (0.0, 0.0)
    far = max(math.hypot(start[0] - cx, start[1] - cz) for cx, cz in [(-half, -half), (half, -half), (-half, half), (half, half)])
    spawns = []
    lvl_lo, lvl_hi = spec["levels"]
    # A starter zone's first camps are the gentlest: STARTER_CAMP_LEVELS, close to the first entry, so a
    # level 1 character has something their size to fight from the first minute.
    starter = STARTER_CAMP_LEVELS if lvl_lo == 1 else []
    tries = 0
    while len(spawns) < spec["camps"] and tries < 4000:
        tries += 1
        near_gate = len(spawns) < len(starter) and tries < 3000
        if near_gate:
            a, d = rng.uniform(-math.pi, math.pi), rng.uniform(60.0, 150.0)
            x, zz = start[0] + math.cos(a) * d, start[1] + math.sin(a) * d
            if not (-half + 40 <= x <= half - 40 and -half + 40 <= zz <= half - 40):
                continue
        else:
            x = rng.uniform(-half + 40, half - 40)
            zz = rng.uniform(-half + 40, half - 40)
        if any(math.hypot(x - cx, zz - cz) < cr + 10 for cx, cz, cr in b.clear if cr > 5) or \
           any(math.hypot(x - s["x"], zz - s["z"]) < (45 if near_gate else 70) for s in spawns):
            continue
        t = min(1.0, math.hypot(x - start[0], zz - start[1]) / far)
        lvl = starter[len(spawns)] if near_gate else round(lvl_lo + (lvl_hi - lvl_lo) * t)
        spawns.append({"mob": pick_mob(mobs, lvl, spec["biome"], rng), "x": r1(x), "z": r1(zz), "count": 3 if lvl < 30 else 2, "radius": 14.0})
    gentlest_first(spawns[:len(starter)], mobs, start)
    for mob, x, zz in SET_CAMPS.get(zid, []):
        spawns += set_camp(zid, mob, x, zz)
    spawns += [{"mob": mob, "x": x, "z": zz, "count": 3, "radius": 5.0} for mob, x, zz in TIGHT_CAMPS.get(zid, [])]
    # A camp that landed in a river moves out onto the nearer bank (no new random numbers).
    for s in spawns:
        for r in rivers:
            s["x"], s["z"] = out_of_river(s["x"], s["z"], r, reach(r) + 16.0)
    camp_life(zid, b, scattered, spawns, mobs, roads, rivers)
    patrols = road_patrols(spec, roads, spawns, mobs)
    late_outpost(spec, b, scattered, npcs, roads, rivers, spawns + patrols)
    z["safe_spawn"] = {"x": entries[0]["x"], "y": 0.0, "z": entries[0]["z"], "yaw": entries[0]["yaw"]} if entries else \
        {"x": 0.0, "y": 0.0, "z": 0.0, "yaw": 0.0}
    z["theme"] = {"biome": spec["biome"], **spec["theme"]}
    z["map"] = map_cell(spec["id"])
    if rivers:
        z["terrain"]["rivers"] = rivers
        spans = bridges(roads, rivers, 0.0, hills)
        if spans:
            z["terrain"]["bridges"] = spans
    z["roads"] = roads
    z["props"] = b.props
    z["obstacles"] = b.obstacles
    if b.walls:
        z["walls"] = b.walls
    z["entries"] = entries
    z["zone_lines"] = lines
    z["spawns"] = spawns + wardens + patrols
    return z


# Phase 39: wild camps. A camp of one of the zones' own peoples (not beasts) keeps house round a fire: a campfire at
# its middle, a bedroll on each seat round it (where the server sends its sleepers at night, content.hpp camp_seat),
# and a tent or two a little way out. Only camps clear of the roads and rivers are dressed (a tent across a road
# would block it); the trees and rocks scattered over the ground the camp needs are taken away. Its own random
# numbers, so the rest of the zone does not move.
PEOPLES = ("brigand", "archer", "skulk", "mirefolk", "cultist", "giant")
CAMP_CLEAR = 12.0       # metres round the fire kept free of scattered props
CAMP_ROAD_CLEAR = 18.0  # a dressed camp's fire is at least this far from a road's line (and a river's banks)
CAMP_TENT_RING = 8.5    # tents stand this far out from the fire (farther when the seats are: camp_life)


def seat_radius() -> float:
    return float(json.loads((CONTENT / "social.json").read_text(encoding="utf-8"))["camp"]["seat_radius"])


def stock_radius() -> float:
    """Phase 44: the ring the piles left by the fire stand on (social.json camp.stock_radius)."""
    return float(json.loads((CONTENT / "social.json").read_text(encoding="utf-8"))["camp"]["stock_radius"])


def camp_seat(x: float, z: float, i: int, n: int, radius: float) -> tuple[float, float]:
    """As content.hpp camp_seat: seat 0 due east (+x), the rest evenly round toward +z."""
    a = 6.28318530718 * i / max(n, 1)
    return x + math.cos(a) * radius, z + math.sin(a) * radius


def camp_life(zid: str, b: "ZoneBuild", scattered: int, camps: list[dict], mobs: list[dict], roads: list[dict], rivers: list[dict]) -> None:
    by_id = {m["id"]: m for m in mobs}
    ring = seat_radius()
    # Tents stand clear of every seat however far out social.camp puts them (a tent's box reaches 3.2 m from its
    # middle, a body 0.5 m more), and of the piles left by the fire (Phase 44: a pile reaches about 0.6 m from its
    # ring, a giant's drawn larger), and the cleared ground takes in the tents.
    tent_ring = max(CAMP_TENT_RING, ring + 4.0, stock_radius() + 4.0)
    # A dressed camp's fire is far enough from a road or river that its tents stay off it (a tent reaches 3.2 m from
    # its middle, a road 2.5 m from its line; PR #40 review): CAMP_ROAD_CLEAR, or more when the tents stand further out.
    road_clear = max(CAMP_ROAD_CLEAR, tent_ring + 3.2 + 2.5 + 1.0)
    dressed = [s for s in camps if by_id[s["mob"]].get("family") in PEOPLES
               and all(line_distance(s["x"], s["z"], rd["points"]) >= road_clear for rd in roads)
               and all(line_distance(s["x"], s["z"], r["points"]) >= reach(r) + road_clear for r in rivers)]
    if not dressed:
        return
    clear = max(CAMP_CLEAR, tent_ring + 3.5)
    b.drop(scattered, lambda p: all(math.hypot(p["x"] - s["x"], p["z"] - s["z"]) >= clear for s in dressed))
    for k, s in enumerate(dressed):
        rng = random.Random(f"camp:{zid}:{k}")
        cx, cz = s["x"], s["z"]
        b.place("campfire", cx, cz, 0.0)
        n = s["count"]
        for i in range(n):
            sx, sz = camp_seat(cx, cz, i, n, ring)
            a = math.atan2(sz - cz, sx - cx)
            b.place("bedroll", sx, sz, math.pi / 2 - a)  # lying out from the fire, the pillow away from it
        # A tent or two between the seats (never on one), turned to face the fire.
        start = rng.uniform(0.0, 2 * math.pi)
        for t in range(1 if n < 3 else 2):
            a = start + math.pi * t + math.pi / n
            tx, tz = cx + math.cos(a) * tent_ring, cz + math.sin(a) * tent_ring
            b.place("tent", tx, tz, math.atan2(cx - tx, cz - tz))
        b.clear.append((cx, cz, clear))
        s["camp"] = True


# Phase 35: road patrols. Every zone past the starter band has a pair of raiders (or, where none of its land and level
# are about, the zone's own beasts) walking a stretch of its longest roads, back and forth. Placed from their own random numbers,
# after everything else, so the rest of the zone does not move.
ROAD_FAMILIES = ("brigand", "skulk", "mirefolk", "cultist", "archer")
PATROL_ROADS = 2
PATROL_POINTS = 18  # about 180 m of road (the road points are about 10 m apart)


def road_patrols(spec: dict, roads: list[dict], camps: list[dict], mobs: list[dict]) -> list[dict]:
    lvl_lo, lvl_hi = spec["levels"]
    if lvl_lo == 1:
        return []  # starter zones: the roads stay safe for new characters
    rng = random.Random(f"patrol:{spec['id']}")
    by_id = {m["id"]: m for m in mobs}
    in_band = [m for m in mobs if lvl_lo <= m["level"] <= lvl_hi and not m.get("named") and not m.get("boss") and not m.get("dungeon")
               and not m.get("guard")]
    raiders = sorted((m for m in in_band if m.get("family") in ROAD_FAMILIES and spec["biome"] in m.get("biomes", [])), key=lambda m: m["id"])
    beasts = sorted({c["mob"] for c in camps if lvl_lo <= by_id[c["mob"]]["level"] <= lvl_hi})
    out = []
    longest = sorted(range(len(roads)), key=lambda i: (-len(roads[i]["points"]), i))[:PATROL_ROADS]
    for i in longest:
        n = len(roads[i]["points"])
        if n < PATROL_POINTS + 4:
            continue
        lo = n // 4
        hi = min(n - 2, lo + PATROL_POINTS)
        mob = rng.choice(raiders)["id"] if raiders else (rng.choice(beasts) if beasts else None)
        if mob is None:
            continue
        x, zz = roads[i]["points"][lo]
        out.append({"mob": mob, "x": r1(x), "z": r1(zz), "count": 2, "radius": 0.0, "patrol": {"road": i, "from": lo, "to": hi}})
    return out


def clone(template_id: str, new_id: str, name: str, zone: str, x: float, z: float, yaw: float = 0.0) -> dict:
    t = TEMPLATES[template_id]
    row = {k: v for k, v in t.items() if k not in ("id", "name", "zone", "x", "z", "yaw")}
    return {"id": new_id, "name": name, **row, "zone": zone, "x": x, "z": z, "yaw": yaw, "origin": WORLD_TAG}


TEMPLATES: dict[str, dict] = {}


# The city watch: (hub, guard mob, posts). Phase 36: four posts each (the gate's two and two inside); the rest of
# the watch walks rounds (HUB_ROUNDS).
HUB_GUARDS = {
    "emberhold": ("emberhold_watchman", [(132.0, 9.0), (132.0, -9.0), (-12.0, 32.0), (0.0, -100.0)]),
    "thornwood": ("thornwood_warden", [(9.0, -140.0), (-9.0, -140.0), (0.0, 35.0), (140.0, 50.0)]),
    "cragmouth": ("cragmouth_guardsman", [(9.0, 108.0), (-9.0, 108.0), (0.0, 15.0), (0.0, 60.0)]),
}
# Phase 36: the watch's rounds, walked by one guard each: (hours, loop, waypoints). Planned on each city's
# hand-built scene (clear of its walls, houses, props and NPCs by more than a guard's body; the server checks the
# walls and props again at load): a walk along the city wall (or round its edge), a round of the market streets,
# and a night watch that comes out at dusk.
HUB_ROUNDS = {
    "emberhold": [("any", True, [(-106, -106), (106, -106), (106, 106), (-106, 106)]),
                  ("any", True, [(58, -20), (58, -64), (20, -64), (-20, -64), (-60, -55), (-62, -5), (-55, 40), (-20, 62), (20, 62), (55, 40)]),
                  ("night", False, [(104, -14), (62, -14), (62, -68), (-24, -68), (-64, -50), (-66, 0), (-50, 42), (-10, 66), (30, 66), (62, 30)])],
    "thornwood": [("any", True, [(92, 40), (40, 100), (-40, 100), (-92, 40), (-92, -40), (-40, -100), (40, -100), (92, -40)]),
                  ("any", True, [(44, -25), (44, 22), (36, 46), (-4, 46), (-30, 14), (-40, -22), (-30, -50), (0, -48), (36, -52)]),
                  ("night", True, [(92, -40), (40, -100), (-40, -100), (-92, -40), (-92, 40), (-40, 100), (40, 100), (92, 40)])],
    "cragmouth": [("any", True, [(-100, 80), (100, 80), (100, -40), (66, -80), (-66, -80), (-66, -50), (-100, -40)]),
                  ("any", True, [(36, 0), (36, 40), (-36, 40), (-36, 0), (-30, -60), (30, -60)]),
                  ("night", True, [(-100, -40), (-66, -50), (-66, -80), (66, -80), (100, -40), (100, 80), (-100, 80)])],
}
# Phase 36: each city's townsfolk (tools/gen_mobs.py TOWNSFOLK) and their errands by day: out of their own door (the
# first point, beside a house), a rest at every stop, then back the way they came. Indoors from dusk to dawn.
HUB_TOWNSFOLK = {
    "emberhold": {"townsman": [(-70, 37), (-42, 10), (-40, -6), (-62, -12)], "farmhand": [(75, -82), (64, -30), (44, -14), (26, -12)],
                  "gardener": [(-60, 79), (-15, 62), (15, 62), (-30, 46)], "merchant": [(83, -5), (40, 8), (-12, -28), (22, -30)],
                  "townswoman": [(35, 89), (12, 60), (-14, 40), (40, 40)], "porter": [(-88, -60), (-70, -44), (-60, -30), (-38, -6), (-88, -20)],
                  "hawker": [(5, -94), (0, -58), (-25, -48), (-12, -28), (40, 8)]},
    "thornwood": {"townsman": [(-80, 70), (-64, 40), (-66, 6), (-40, -8)], "farmhand": [(30, 72), (28, 44), (30, -2), (44, 30)],
                  "gardener": [(-30, 72), (-8, 64), (24, 64), (0, 72)], "merchant": [(-80, -51), (-50, -38), (-36, -48), (-30, -20), (-60, 0)],
                  "townswoman": [(90, 66), (50, 40), (30, 22), (70, 0)], "porter": [(0, 104), (-10, 72), (-40, 60), (30, 60)],
                  "hawker": [(60, -94), (30, -60), (0, -50), (-36, -48), (-30, -20), (30, -24), (30, -2)]},
    "cragmouth": {"townsman": [(-60, 62), (-20, 40), (-4, 40), (-26, -4), (-44, 30)], "farmhand": [(60, 62), (24, 40), (10, 40), (22, 0), (44, 30)],
                  "gardener": [(-82, 10), (-60, -6), (-62, -28), (-64, -52), (-30, -56)], "merchant": [(82, 10), (50, -4), (30, -36), (62, -22)],
                  "townswoman": [(-80, -62), (-34, -44), (-6, -62), (-50, -60)], "porter": [(80, -86), (40, -80), (26, -44)],
                  "hawker": [(-60, 80), (-14, 70), (-20, 40), (24, 40), (60, 62)]},
}


def hub_spawns(hid: str) -> list[dict]:
    gid, posts = HUB_GUARDS[hid]
    out = [{"mob": gid, "x": x, "z": z, "count": 1, "radius": 0.0} for x, z in posts]
    out += first_steps.dummies(hid)  # Phase 78
    for hours, loop, pts in HUB_ROUNDS[hid]:
        sp = {"mob": gid, "x": float(pts[0][0]), "z": float(pts[0][1]), "count": 1, "radius": 0.0,
              "patrol": {"route": [[float(x), float(z)] for x, z in pts], "loop": loop}}
        if hours != "any":
            sp["hours"] = hours
        out.append(sp)
    for kind, pts in HUB_TOWNSFOLK[hid].items():
        out.append({"mob": f"{hid}_{kind}", "x": float(pts[0][0]), "z": float(pts[0][1]), "count": 1, "radius": 0.0,
                    "patrol": {"route": [[float(x), float(z)] for x, z in pts], "linger": True}, "hours": "day"})
    for kind, make in (("groom", groom_round), ("smith", smith_round), ("washer", washer_round)):  # Phase 54 (58: the trades)
        route, tasks = make(hid)
        out.append({"mob": f"{hid}_{kind}", "x": route[0][0], "z": route[0][1], "count": 1, "radius": 0.0,
                    "patrol": {"route": route, "loop": True, "linger": True, "tasks": tasks}, "hours": "day"})
    return out
# Phase 25: each city's cobbled streets, laid by hand around its hand-built scene (walls, houses, the
# fountain): from the zone line through the gate to the plaza, and on to the waystone and the docks. A
# street of one point is a round plaza that wide.
HUB_STREETS = {
    "emberhold": [[(0.0, -4.0)],
                  [(188.0, 0.0), (120.0, 0.0), (60.0, 2.0), (18.0, 0.0)],
                  [(0.0, 14.0), (0.0, 58.0)],
                  [(0.0, -24.0), (0.0, -82.0)],
                  [(-18.0, 0.0), (-80.0, 0.0)],
                  [(138.0, 2.0), (146.0, 60.0), (150.0, 142.0)]],
    "thornwood": [[(0.0, 0.0)],
                  [(0.0, -192.0), (0.0, -160.0), (0.0, -100.0), (0.0, -18.0)],
                  [(0.0, 18.0), (0.0, 60.0)],
                  [(18.0, 8.0), (60.0, 35.0), (110.0, 50.0), (148.0, 57.0)]],
    "cragmouth": [[(0.0, -24.0)],
                  [(0.0, 188.0), (0.0, 118.0), (0.0, 80.0), (0.0, -4.0)]],
}
PLAZA_WIDTH = 40.0
# Phase 33: each city's stablemaster, beside the road outside the gate (clear of the scene's walls and props).
STABLEMASTERS = {"emberhold": "Stablemaster Doran Pike", "thornwood": "Stablemistress Ysolde Fern", "cragmouth": "Stablemaster Hulgar Flint"}
STABLES = {"emberhold": (158.0, 6.0, 0.0), "thornwood": (6.0, -166.0, 1.5708), "cragmouth": (6.0, 158.0, 1.5708)}  # (facing the road)
# Phase 50: the mounts they sell stand tied to the rail of a pen beside them (prop mount_pen, placed in the city's scene
# where pen_spot says: tools/validate_content.py check_rail_mount checks it), facing the road too. Which side of the stablemaster it is on (1 = their right).
PEN_SIDE = {"emberhold": 1, "thornwood": 1, "cragmouth": -1}
PEN_BESIDE = 6.4      # metres from the stablemaster to the middle of the rail, along the road
PEN_BACK = 1.0        # and back from it
PEN_PLACES = (-3.45, -1.15, 1.15, 3.45)  # along the rail, between its posts
RAIL_AHEAD = 1.75     # the rail is this far in front of a mount's middle (client character_visual.gd RAIL_AHEAD: the reins are tied there)
MOUNT_NAMES = {"bristleback_saddle": "Bristleback", "duskrunner_harness": "Duskrunner", "frostmane_harness": "Frostmane", "stagshell_bridle": "Stagshell"}
HUB_FACTION = {"emberhold": "emberhold_watch", "thornwood": "thornwood_wardens", "cragmouth": "cragmouth_guard"}


def hub(spec: dict) -> dict:
    half = spec["half"]
    sx, sz, syaw = spec["spawn"]
    return {"id": spec["id"], "name": spec["name"], "kind": "hub", "levels": {"min": 1, "max": 60},
            "description": spec["description"], "bounds": {"min_x": -half, "min_z": -half, "max_x": half, "max_z": half},
            "ground_y": 0.0, "safe_spawn": {"x": sx, "y": 0.0, "z": sz, "yaw": round(syaw, 4)},
            "scene": f"res://zones/{spec['id']}.tscn", "theme": spec["theme"], "map": map_cell(spec["id"]),
            "spawns": hub_spawns(spec["id"]),
            "roads": [{"kind": "street", "width": PLAZA_WIDTH if len(pts) == 1 else STREET_WIDTH,
                       "points": [list(p) for p in catmull_rom(pts, 10.0)]} for pts in HUB_STREETS[spec["id"]]]}


def pen_spot(hid: str) -> tuple[float, float, float]:
    """The middle of the rail, and the way the pen faces."""
    x, z, yaw = STABLES[hid]
    side = PEN_SIDE[hid] * PEN_BESIDE
    return (x + math.cos(yaw) * side + math.sin(yaw) * PEN_BACK, z - math.sin(yaw) * side + math.cos(yaw) * PEN_BACK, yaw)


def penned_mounts(hid: str) -> list[dict]:
    """Phase 50: each mount the stablemaster sells, tied to the rail with its tack on."""
    px, pz, yaw = pen_spot(hid)
    out = []
    for (item, _, model, level, *_), along in zip(MOUNTS, PEN_PLACES, strict=True):
        out.append({"id": f"{hid}_{MOUNT_NAMES[item].lower()}", "name": MOUNT_NAMES[item], "role": "mount", "model": model, "level": level, "zone": hid,
                    "x": round(px + math.cos(yaw) * along + math.sin(yaw) * RAIL_AHEAD, 2), "z": round(pz - math.sin(yaw) * along + math.cos(yaw) * RAIL_AHEAD, 2),
                    "yaw": yaw, "offers": item, "keeper": f"{hid}_{STABLEMASTER_TEMPLATE}", "origin": WORLD_TAG})
    return out


# Phase 54: each city's groom (tools/town_roster.py) sees to the mounts at the rail by day, round and round: fills a
# bucket at the water butt by the far end of the rail (prop water_butt, placed in the city's scene where butt_spot says),
# waters the two troughs, takes a brush from the stand beside the butt and brushes each mount's head in turn. It walks
# in front of the rail, GROOM_BACK from it (clear of the pen and the butt by a body's width).
GROOM_BACK = -1.35
BUTT_ALONG = 5.9      # the butt's middle along the rail, on the far side from the stablemaster
BUTT_BACK = -0.3
STAND_ALONG = 0.95    # the stand with the brushes, farther out still (world_props.py water_butt)
TROUGHS = (-2.3, 2.3)  # under the rail, between the mounts (world_props.py mount_pen)
HEAD_BACK = 0.4       # a mount's head, over the rail


def pen_point(hid: str, along: float, back: float) -> tuple[float, float]:
    px, pz, yaw = pen_spot(hid)
    return (round(px + math.cos(yaw) * along + math.sin(yaw) * back, 2), round(pz - math.sin(yaw) * along + math.cos(yaw) * back, 2))


def butt_spot(hid: str) -> tuple[float, float, float]:
    """Where the water butt stands, and its yaw (its stand on the far side, away from the stablemaster)."""
    s = PEN_SIDE[hid]
    x, z = pen_point(hid, s * BUTT_ALONG, BUTT_BACK)
    return (x, z, round(STABLES[hid][2] + (0.0 if s > 0 else math.pi), 4))


def groom_round(hid: str) -> tuple[list[list[float]], list[dict]]:
    """The groom's waypoints, and the task at each (a route's `tasks`, server MobSpawn::RouteTask)."""
    s = PEN_SIDE[hid]
    route, tasks = [], []

    def stop(along: float, face: tuple[float, float], work: float, hold: str, say: str = "", then: str | None = None) -> None:
        route.append(list(pen_point(hid, along, GROOM_BACK)))
        tasks.append({"face": list(pen_point(hid, *face)), "work": work, **({"hold": hold} if hold else {}), **({"say": say} if say else {}),
                      **({"then": then} if then is not None else {})})

    butt = s * BUTT_ALONG
    stop(butt, (butt, BUTT_BACK), 5.0, "carry_bucket", "fill")
    for t in sorted(TROUGHS, key=lambda a: -s * a):  # the near trough first
        stop(t, (t, -0.36), 4.0, "carry_bucket", "water")
    stand = s * (BUTT_ALONG + STAND_ALONG)
    stop(stand, (stand, BUTT_BACK), 2.5, "", then="carry_brush")  # (the bucket left by the butt, the brush taken up)
    for along in sorted(PEN_PLACES, key=lambda a: -s * a):  # then the mounts, from the butt's end along
        stop(along, (along, HEAD_BACK), 6.0, "carry_brush", "brush")
    return route, tasks


# Phase 58: the city's trades. A smith works a round at a smithy by the crafting yard (prop smithy, placed in the city's
# scene at SMITHIES: x, z, yaw; its front, where the smith stands, toward the yard): the iron heated in the hearth, beaten
# on the anvil, heated again and beaten again, and quenched in the tub. A washer works one at a wash place by the city's
# well (prop wash_place at WASH_PLACES, its front toward the well, which stands WASH_WELL in front of its tub): water drawn
# at the well and poured into the tub, the washing scrubbed on the board, and hung on the line. Both by day, like the groom.
# (Each clear of the city's walls and streets, where the dead rise, its other folk and their rounds; and a smith's line
# of work lies in the server's open 2 m path cells, so it walks straight from the quench tub back to the hearth.)
SMITHIES = {"emberhold": (-13.1, 9.1, -1.5708), "thornwood": (8.9, 7.1, 1.5708), "cragmouth": (10.1, 15.1, 0.0)}
WASH_PLACES = {"emberhold": (19.0, 10.0, 1.5708), "thornwood": (-14.0, 15.0, 0.0), "cragmouth": (7.0, 75.0, 1.5708)}
# The well's middle, this far in front of the tub's (each city's scene well_1; Cragmouth's stands in its street).
WASH_WELL = {"emberhold": 5.0, "thornwood": 5.0, "cragmouth": 7.0}
TRADE_STAND = 1.15    # where the smith or washer stands, this far in front of the middle of what it works at
HEARTH, ANVIL, QUENCH = -1.4, 0.0, 1.4  # along the smithy (world_props.py smithy)
LINE_SPOTS = (2.4, 3.9)  # along the wash place's line


def prop_point(spot: tuple[float, float, float], along: float, back: float) -> tuple[float, float]:
    """A point `along` the prop's x and `back` along its z (its front is -z), in the city."""
    px, pz, yaw = spot
    return (round(px + math.cos(yaw) * along + math.sin(yaw) * back, 2), round(pz - math.sin(yaw) * along + math.cos(yaw) * back, 2))


def _trade_round(spot: tuple[float, float, float], stops: list[tuple]) -> tuple[list[list[float]], list[dict]]:
    route, tasks = [], []
    for (along, back), (face_along, face_back), work, hold, say, then in stops:
        route.append(list(prop_point(spot, along, back)))
        tasks.append({"face": list(prop_point(spot, face_along, face_back)), "work": work, **({"hold": hold} if hold else {}),
                      **({"say": say} if say else {}), **({"then": then} if then is not None else {})})
    return route, tasks


def smith_round(hid: str) -> tuple[list[list[float]], list[dict]]:
    """The smith's waypoints in front of the smithy, and the task at each."""
    s = -TRADE_STAND
    return _trade_round(SMITHIES[hid], [
        ((HEARTH, s), (HEARTH, -0.35), 8.0, "carry_tongs", "heat", None),
        ((ANVIL, s), (ANVIL, -0.1), 10.0, "carry_hammer", "hammer", None),
        ((HEARTH + 0.3, s), (HEARTH + 0.3, -0.35), 6.0, "carry_tongs", "heat", None),
        ((ANVIL + 0.3, s), (ANVIL + 0.3, -0.1), 10.0, "carry_hammer", "hammer", None),
        ((QUENCH, s), (QUENCH, -0.2), 4.0, "carry_tongs", "quench", None)])


def washer_round(hid: str) -> tuple[list[list[float]], list[dict]]:
    """The washer's waypoints between the well and the wash place, and the task at each."""
    s = -TRADE_STAND
    well = -(WASH_WELL[hid] - 1.9)  # (the well's wall is 1.4 m round: world_props.py well)
    return _trade_round(WASH_PLACES[hid], [
        ((0.0, well), (0.0, well - 0.9), 6.0, "carry_bucket", "draw", None),
        ((-0.45, s), (-0.2, -0.3), 4.0, "carry_bucket", "tub", "carry_washboard"),
        ((0.25, s), (0.1, -0.3), 12.0, "carry_washboard", "scrub", "carry_linen"),
        ((LINE_SPOTS[0], -0.95), (LINE_SPOTS[0], -0.1), 5.0, "carry_linen", "hang", None),
        ((LINE_SPOTS[1], -0.95), (LINE_SPOTS[1], -0.1), 5.0, "carry_linen", "hang", "")])


def hub_npcs(spec: dict) -> list[dict]:
    hid = spec["id"]
    out = []
    for template, name in HUB_ROSTER[hid].items():
        out.append({**clone(template, f"{hid}_{template}", name, hid, 0.0, 0.0), "faction": HUB_FACTION[hid]})  # the scene's marker places it
    # Phase 13: the crafting yard (no scene markers: tools/gen_crafts.py places the stations and the supplier).
    sx, sz, syaw = supplier_spot(hid)
    out.append({**clone(SUPPLIER_TEMPLATE, f"{hid}_{SUPPLIER_TEMPLATE}", SUPPLIER_NAMES[hid], hid, sx, sz, syaw), "faction": HUB_FACTION[hid]})
    out += stations(hid)
    # Phase 33: a stablemaster by the road outside each city's gate (no scene marker), facing the road.
    bx, bz, byaw = STABLES[hid]
    out.append({**clone(STABLEMASTER_TEMPLATE, f"{hid}_{STABLEMASTER_TEMPLATE}", STABLEMASTERS[hid], hid, bx, bz, byaw), "faction": HUB_FACTION[hid]})
    out += penned_mounts(hid)  # Phase 50
    out.append({"id": f"{hid}_soulbinder", "name": SOULBINDERS[hid], "role": "binder", "model": "humanoid", "level": 60, "zone": hid,
                "x": 0.0, "z": 0.0, "yaw": 0.0, "greeting": "The city remembers every soul it shelters. Shall it remember yours?",
                "travel": [{"dest": "bind"}], "faction": HUB_FACTION[hid]})
    rname, rx, rz, ryaw, rtext = RECRUITERS[hid]
    out.append({"id": f"{hid}_recruiter", "name": rname, "role": "recruiter", "model": "humanoid", "level": 50, "zone": hid,
                "x": rx, "z": rz, "yaw": ryaw, "greeting": rtext, "faction": HUB_FACTION[hid]})
    cname, cx, cz, cyaw, ctext = HERALDS[hid]
    out.append({"id": f"{hid}_herald", "name": cname, "role": "herald", "model": "humanoid", "level": 50, "zone": hid,
                "x": cx, "z": cz, "yaw": cyaw, "greeting": ctext, "faction": HUB_FACTION[hid]})
    dname, dx, dz, dside, dtext = WARDENS[hid]
    out.append({"id": f"{hid}_delver", "name": dname, "role": "delver", "model": "humanoid", "level": 50, "zone": hid,
                "x": dx, "z": dz, "yaw": E if dside == "E" else W, "greeting": dtext, "faction": HUB_FACTION[hid]})
    bname, bx2, bz2, byaw2, btext = BARBERS[hid]
    out.append({"id": f"{hid}_barber", "name": bname, "role": "barber", "model": "humanoid", "level": 40, "zone": hid,
                "x": bx2, "z": bz2, "yaw": byaw2, "greeting": btext, "faction": HUB_FACTION[hid]})
    kname, kx, kz, kside, ktext = STEWARDS[hid]  # Phase 77
    out.append({"id": f"{hid}_steward", "name": kname, "role": "steward", "model": "humanoid", "level": 50, "zone": hid,
                "x": kx, "z": kz, "yaw": E if kside == "E" else W, "greeting": ktext, "faction": HUB_FACTION[hid]})
    out += [{**n, "faction": HUB_FACTION[hid]} for n in homes.townsfolk(hid)]  # Phase 86
    # Phase 46: the city's hawker, out on their rounds by day (the NPC is the townsperson it `walks`; its place here is
    # their door), with a tray of goods no shop has, new every day.
    hx, hz = HUB_TOWNSFOLK[hid]["hawker"][0]
    out.append({"id": f"{hid}_peddler", "name": NAMES[hid]["hawker"], "role": "vendor", "model": "pf_street_vendor", "level": 5, "zone": hid,
                "x": float(hx), "z": float(hz), "yaw": 0.0, "classes": [], "greeting": HAWKER_GREETINGS[hid], "walks": f"{hid}_hawker",
                "tray": tray(hid), "origin": WORLD_TAG, "faction": HUB_FACTION[hid]})
    others = [h["id"] for h in HUBS if h["id"] != hid]
    out.append({"id": f"{hid}_stonewarden", "name": WAYSTONES[hid], "role": "teleporter", "model": "humanoid", "level": 60, "zone": hid,
                "x": 0.0, "z": 0.0, "yaw": 0.0, "greeting": "The waystones remember their sisters. For a little silver, so will you.",
                "travel": [{"dest": o, "fee": WAYSTONE_FEE} for o in others], "faction": HUB_FACTION[hid]})
    return out


# Phase 30: each dungeon's furnishing (dungeon_gen.cpp furnish): percent of the rooms large enough for
# columns that get them (the boss room always), percent of room walls with an alcove and a statue, and
# whether the boss room has a raised dais. The caves the least built, the sanctum and citadel the most.
FURNISHING: dict[str, dict] = {
    "rattlebone_warren": {"columns": 60, "alcoves": 40, "dais": True},
    "mirefang_hollow": {"columns": 40, "alcoves": 20, "dais": False},
    "sunken_bastion": {"columns": 70, "alcoves": 35, "dais": True},
    "cinderdeep_mines": {"columns": 60, "alcoves": 25, "dais": False},
    "hollowmere_crypts": {"columns": 60, "alcoves": 40, "dais": True},
    "stormspire_ruins": {"columns": 70, "alcoves": 35, "dais": True},
    "gloomroot_caverns": {"columns": 40, "alcoves": 20, "dais": False},
    "deathless_sanctum": {"columns": 100, "alcoves": 50, "dais": True},
    "obsidian_citadel": {"columns": 100, "alcoves": 45, "dais": True},
    "emberwyrm_lair": {"columns": 50, "alcoves": 20, "dais": True},
}


def dungeon(spec: dict, mobs: list[dict]) -> dict:
    did = spec["id"]
    mine = [m for m in mobs if m.get("dungeon") == did]
    trash = sorted([m for m in mine if not m.get("named")], key=lambda m: (m["level"], m["id"]))
    named = sorted([m for m in mine if m.get("named") and not m.get("boss")], key=lambda m: m["id"])
    captains = [m for m in mine if "captain_room" in m]  # Phase 85: those who hold a room on the way to the last
    boss = [m for m in mine if m.get("boss") and m not in captains]
    if not trash or len(boss) != 1:
        sys.exit(f"gen_world: dungeon {did} needs trash and one boss in mobs.json (run tools/gen_mobs.py)")
    raid = spec.get("raid", False)
    spawns = [{"mob": m["id"], "room": "all", **({"except": sorted({m["captain_room"] for m in captains})} if captains else {}), "count": 2 if raid else 1, "radius": 6.0} for m in trash]
    spawns += [{"mob": m["id"], "room": m["captain_room"], "count": 1, "radius": 3.0} for m in captains]
    spawns += [{"mob": trash[0]["id"], "room": r, "count": 2, "radius": 6.0} for r in sorted({m["captain_room"] for m in captains})]
    # Each named rare haunts one room, in place of its trash type (rooms counted back from the boss's).
    for i, n in enumerate(named):
        spawns.append({"mob": n["rare_of"], "room": max(1, spec["rooms"] - 2 - i), "count": 1, "radius": 4.0, "rare": n["id"], "rare_chance": 0.25})
    spawns.append({"mob": boss[0]["id"], "room": "boss", "count": 1, "radius": 0.0})
    spawns.append({"mob": trash[-1]["id"], "room": "boss", "count": 2, "radius": 8.0})
    return {"id": did, "name": spec["name"], "kind": "dungeon", "levels": {"min": spec["levels"][0], "max": spec["levels"][1]},
            "description": spec["description"], "dungeon": {"seed": spec["seed"], "rooms": spec["rooms"], "cell": 4.0, **FURNISHING[did]},
            "interest_radius": 60.0, "theme": spec["theme"], **({"raid": True} if raid else {}),
            "entries": [{"id": "entrance", "room": "entrance"}],
            "zone_lines": [{"id": "exit", "room": "entrance", "hx": 3.0, "hz": 1.5, "to": spec["from"], "entry": f"from_{did}"}],
            "spawns": spawns}


def main() -> int:
    check = "--check" in sys.argv
    mobs = load_mobs()
    npc_path = CONTENT / "npcs.json"
    all_npcs = json.loads(npc_path.read_text(encoding="utf-8"))["npcs"]
    # Templates: the test zone's originals (never our own clones).
    for n in all_npcs:
        if n.get("origin") != WORLD_TAG and n.get("role") not in WORLD_ROLES:
            TEMPLATES[n["id"]] = n
    kept = [n for n in all_npcs if n.get("origin") != WORLD_TAG and n.get("role") not in WORLD_ROLES]
    world_npcs: list[dict] = []
    travel: list[dict] = []
    for h in HUBS:
        world_npcs += hub_npcs(h)
    docs = [hub(h) for h in HUBS]
    docs += [outdoor(o, mobs, world_npcs, travel) for o in OUTDOOR]
    docs += [dungeon(d, mobs) for d in DUNGEONS]
    for fid, zone, name, x, z, yaw, dests in FERRIES:
        world_npcs.append({"id": fid, "name": name, "role": "ferry", "model": "humanoid", "level": 60, "zone": zone, "x": x, "z": z,
                           "yaw": round(yaw, 4), "greeting": "All aboard who are boarding! Mind the gap.",
                           "travel": [{"dest": d, "fee": fee, "delay": delay} for d, fee, delay in dests]})
    for pid, name, zone, x, z, yaw in DOCK_POINTS:
        travel.append({"id": pid, "name": name, "zone": zone, "x": x, "z": z, "yaw": round(yaw, 4)})
    travel.sort(key=lambda t: t["id"])
    outputs: list[tuple[Path, str]] = [(ZONES / f"{d['id']}.json", format_zone(d)) for d in docs]
    outputs.append((npc_path, render_npcs(kept + world_npcs)))
    travel_doc = {"_comment": "Named places travel can reach (generated by tools/gen_world.py): Druid rings, Wizard spires and ferry docks. "
                              "Waystones, ferries and portal spells name these or a city.", "points": travel}
    lines = ["{", '  "_comment": ' + json.dumps(travel_doc["_comment"]) + ",", '  "points": [']
    lines += ["    " + json.dumps(t) + ("," if i < len(travel) - 1 else "") for i, t in enumerate(travel)]
    lines += ["  ]", "}", ""]
    outputs.append((CONTENT / "travel.json", "\n".join(lines)))
    stale = []
    for path, text in outputs:
        if check:
            if not path.exists() or path.read_text(encoding="utf-8") != text:
                stale.append(path.name)
        else:
            path.write_text(text, encoding="utf-8", newline="\n")
    if check and stale:
        print("stale world files (run python3 tools/gen_world.py):", ", ".join(stale))
        return 1
    if not check:
        print(f"wrote {len(docs)} zone files, {len(world_npcs)} world NPCs, {len(travel)} travel points")
    return 0


if __name__ == "__main__":
    sys.exit(main())
