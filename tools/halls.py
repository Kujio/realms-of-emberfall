"""Phase 77: guild halls: what may be bought, how each is laid out, the trophies that may stand in it, and what crests are made of.

The one table behind content/halls.json (tools/gen_halls.py) and the models (tools/blender/build_halls.py): the walls the server
stops people at are the walls one sees. Metres, on the ground plane: x to the east, z to the south. The door is in the middle of
the south wall, and the seat of honour stands at the north end."""
from __future__ import annotations

import math

E, W, N, S = -math.pi / 2, math.pi / 2, 0.0, math.pi  # yaw facing east (+x), west (-x), north (-z), south (+z)

RULES = {"visitors": 60, "empty_seconds": 60, "most_guests_listed": 24}
WALL = 1.0  # how thick the walls round a hall are
PLINTH = 0.75  # how far from the middle of a plinth one is stopped
BARREL = 0.35
BENCH = 0.28  # how far the benches stand out beyond their table

# ---------------------------------------------------------------- the halls

STEWARD_WORDS = "The lamps are lit and the floor is swept. What does the guild need of its hall?"
BANKER_WORDS = "The guild's strongbox and yours, both under one roof. Nobody but you has to know which is heavier."
SUPPLIER_WORDS = "Coal, thread, flour and salts. The guild's own benches are by the door, and nobody queues for them."
CLERK_WORDS = "The board here is the board everywhere. Only the chairs are better."

SUPPLIES = ("forge_coal", "smithing_hammer", "tanning_salts", "spool_of_thread", "sewing_needle", "flax_bundle", "flour_sack", "cooking_spices",
            "root_vegetables", "jar_of_honey", "water_flask", "empty_vial", "ashwood_branch", "goose_feathers", "fletching_knife", "jewelers_loupe",
            "carpenters_saw", "box_of_nails", "pot_of_varnish")

STATIONS = {"forge": ("Forge", "station_forge"), "loom": ("Loom", "station_loom"), "oven": ("Oven", "station_oven"), "brewing_vat": ("Brewing Vat", "station_brewing"),
            "workbench": ("Workbench", "station_workbench"), "fletching_bench": ("Fletching Bench", "station_fletching"), "jewelers_bench": ("Jeweler's Bench", "station_jeweler")}


def _rows(xs, zs):
    return [(x, z) for z in zs for x in xs]


# chests: (x, z, (width, height, depth), degrees turned). barrels: (x, z). shelves: (which wall, from x, to x, height, depth, what is on
# them), against the north or south wall. All of them stop people, as posts and tables do.
# posts: (x, z, radius). plinths: (x, z, yaw), numbered as the guild sees them: up the west wall from the door, then up the east.
# tables: (x, z, half width, half length). fires: (x, z, radius). lamps: (x, y, z, strength), the light painted into the model.
HALLS = [
    {"id": "lodge", "name": "The Lodge", "style": "timber", "cost": 250_000, "places": 24, "size": (20.0, 28.0), "height": 6.0,
     "text": "One long room under good timber, with a fire in the middle that is never quite out. Room for eight trophies and a banker of your own.",
     "posts": [(x, z, 0.4) for x, z in _rows((-5.4, 5.4), (-7.0, 0.0, 7.0))],
     "plinths": [(-8.4, z, E) for z in (9.0, 3.5, -3.5, -9.0)] + [(8.4, z, W) for z in (9.0, 3.5, -3.5, -9.0)],
     "tables": [(-3.4, 6.2, 0.55, 1.9), (3.4, 6.2, 0.55, 1.9)], "fires": [(0.0, 0.0, 1.5)], "dais": None, "seat": (0.0, -11.6, 0.8),
     "chests": [(-6.3, -12.6, (1.0, 0.7, 0.6), 12), (-3.2, -12.9, (0.8, 0.55, 0.5), -8)],
     "barrels": [(-9.2, 12.9), (-8.4, 13.2), (9.2, 12.9), (9.3, -12.9), (-9.3, -12.9)],
     "shelves": [("north", -6.7, -2.7, 2.1, 0.42, "coffers"), ("north", 2.9, 6.9, 2.1, 0.42, "books")],
     "steward": (2.6, -9.4, S), "banker": (-4.6, -11.8, S), "supplier": None, "clerk": None, "stations": []},
    {"id": "great_hall", "name": "The Great Hall", "style": "stone", "cost": 1_200_000, "places": 56, "size": (30.0, 46.0), "height": 8.0,
     "text": "Dressed stone, two rows of pillars and a seat that people lower their voices in front of. Fourteen trophies, a supplier, and a forge, a loom and an oven.",
     "posts": [(x, z, 0.8) for x, z in _rows((-8.4, 8.4), (-14.0, -7.0, 0.0, 7.0, 14.0))],
     "plinths": [(-13.2, z, E) for z in (15.0, 10.5, 3.5, -3.5, -10.5, -15.5, -20.0)] + [(13.2, z, W) for z in (15.0, 10.5, 3.5, -3.5, -10.5, -15.5, -20.0)],
     "tables": [(-4.6, 4.0, 0.6, 4.2), (4.6, 4.0, 0.6, 4.2)], "fires": [(0.0, 4.0, 1.7)], "dais": (0.0, -18.0, 5.0, 1.2, 0.45), "seat": (0.0, -20.4, 0.95),
     "chests": [(-10.6, -21.4, (1.1, 0.8, 0.65), 6), (-6.4, -21.5, (1.1, 0.8, 0.65), -7)],
     "barrels": [(6.0, -22.0), (10.9, -22.0), (11.6, -21.6), (13.9, 21.8), (13.2, 22.0)],
     "shelves": [("north", -10.9, -6.3, 2.5, 0.45, "coffers"), ("north", 6.3, 10.9, 2.5, 0.45, "jars"), ("south", 12.4, 13.6, 2.2, 0.4, "books")],
     "steward": (5.8, -14.4, S), "banker": (-8.4, -20.8, S), "supplier": (8.4, -20.8, S), "clerk": None,
     "stations": [("forge", -11.0, 20.9), ("loom", -6.5, 20.9), ("oven", 6.5, 20.9), ("workbench", 10.2, 20.9)]},
    {"id": "keep", "name": "The Keep", "style": "marble", "cost": 4_000_000, "places": 104, "size": (40.0, 66.0), "height": 10.0,
     "text": "What a guild builds when it means to be remembered. A place for every trophy there is, every bench of every trade, and a broker's clerk who comes to you.",
     "posts": [(x, z, 1.0) for x, z in _rows((-11.6, 11.6), (-24.0, -16.0, -8.0, 0.0, 8.0, 16.0, 24.0))],
     "plinths": [(-18.1, z, E) for z in (25.0, 20.0, 15.0, 10.0, 5.0, 0.0, -5.0, -10.0, -15.0, -20.0, -25.0)]
     + [(18.1, z, W) for z in (25.0, 20.0, 15.0, 10.0, 5.0, 0.0, -5.0, -10.0, -15.0, -20.0, -25.0)],
     "tables": [(-6.0, 8.0, 0.6, 5.5), (6.0, 8.0, 0.6, 5.5)], "fires": [(0.0, 14.0, 1.8), (0.0, 2.0, 1.8)], "dais": (0.0, -25.0, 7.0, 1.6, 0.6), "seat": (0.0, -28.6, 1.1),
     "chests": [(-12.3, -31.2, (1.2, 0.85, 0.7), 5), (-7.6, -31.2, (1.2, 0.85, 0.7), -6)], "barrels": [(6.9, -31.9), (12.6, -31.9)],
     "shelves": [("north", -12.6, -7.4, 3.0, 0.5, "coffers"), ("north", 7.4, 12.0, 3.0, 0.5, "jars"), ("north", 13.2, 17.4, 3.0, 0.5, "books"),
                 ("north", -17.4, -13.4, 3.0, 0.5, "books")],
     "steward": (7.6, -20.4, S), "banker": (-10.0, -30.6, S), "supplier": (10.0, -30.6, S), "clerk": (15.0, -30.6, S),
     "stations": [("forge", -16.0, 30.9), ("loom", -11.0, 30.9), ("oven", -6.0, 30.9), ("brewing_vat", 6.0, 30.9), ("fletching_bench", 11.0, 30.9), ("jewelers_bench", 16.0, 30.9), ("workbench", -16.0, 27.0)]},
]

PEOPLE = {  # (steward, banker, supplier, clerk) of each hall
    "lodge": ("Steward Maud Hearthkeep", "Strongbox-Keeper Tobin", "", ""),
    "great_hall": ("Steward Alaric Vane", "Strongbox-Keeper Isolde", "Storekeeper Wat Barley", ""),
    "keep": ("Seneschal Oriel Marchbanks", "Treasurer Emmerich Stane", "Quartermaster Nessa Firth", "Broker's Clerk Ansel Quill"),
}

# Those who sell and look after halls, in each city: across the road from the delve-warden (tools/gen_world.py).
STEWARDS = {
    "emberhold": ("Hall-Steward Rosamund Keys", 6.5, 30.0, "W",
                  "A guild without a roof is only a queue. I keep the deeds to every hall in the realm: buy one, visit yours, or look in on somebody else's."),
    "thornwood": ("Hall-Steward Fenn Latchleaf", 6.5, 34.0, "W",
                  "A hall need not be cut down to be built, you know. Mine were asked nicely. Shall I open yours, or show you what might be yours?"),
    "cragmouth": ("Hall-Steward Brunna Lintel", 6.5, 29.0, "W",
                  "Good halls are heavy. You want a lintel that will see your grandchildren out. I have three sizes. Which are you?"),
}

# ---------------------------------------------------------------- trophies

# (id, name, the words on its plinth, what it is won for: ("mob", ids) or ("elder", a delve's place) or ("event", its kind))
TROPHIES = [
    ("rattle_crown", "Crown of the Rattle King", "It still ticks when the room is quiet.", ("mob", ["the_rattle_king"])),
    ("mirefang_jaw", "Mirefang's Jaw", "Mind the teeth. It did not need the rest of itself to bite.", ("mob", ["mirefang"])),
    ("grell_anchor", "Admiral Grell's Anchor", "The floor under it is always wet.", ("mob", ["admiral_grell"])),
    ("foreman_hammer", "The Cinder Foreman's Hammer", "Warm to the touch, and heavier every year.", ("mob", ["the_cinder_foreman"])),
    ("abbot_mask", "The Pale Abbot's Mask", "It looks at whoever came in last.", ("mob", ["the_pale_abbot"])),
    ("storm_rod", "The Storm Herald's Rod", "Do not polish it in thunder weather.", ("mob", ["the_storm_herald"])),
    ("root_heart", "Heart of the Root Mother", "It has put out one new leaf since it was brought here.", ("mob", ["the_root_mother"])),
    ("vaurn_censer", "High Priest Vaurn's Censer", "Nobody lights it. It is lit.", ("mob", ["high_priest_vaurn"])),
    ("tyrant_helm", "Helm of the Obsidian Tyrant", "Too large for any head but one, and that one is gone.", ("mob", ["the_obsidian_tyrant"])),
    ("emberwyrm_skull", "Skull of the Emberwyrm", "The fire that gave the realm its name went out behind these teeth.", ("mob", ["the_emberwyrm"])),
    ("masterwork_hand", "Hand of the Masterwork", "Eleven fingers. He was proud of the eleventh.", ("elder", "bonewright_cellars")),
    ("drowned_lamp", "What the Lamps Were For", "Now you know, and it is no better.", ("elder", "drowned_galleries")),
    ("stoker_shovel", "The Last Stoker's Shovel", "The shift is over.", ("elder", "old_slagworks")),
    ("thousandth_leg", "The Thousandth Leg", "The other nine hundred and ninety-nine are still down there.", ("elder", "hungry_roots")),
    ("bishop_book", "The Bishop's Empty Book", "Every page is blank, and it takes all evening to read.", ("elder", "whispering_chapel")),
    ("favourite_collar", "Collar of the Crowd's Favourite", "Undefeated. Until lately.", ("elder", "beast_pits")),
    ("waiting_chair", "The Chair He Waited In", "Nobody sits in it. It is not that sort of chair.", ("elder", "black_stockade")),
    ("last_banner_pole", "Morgha's Last Banner", "She carried it down with her. You carried it up.", ("elder", "red_muster")),
    ("march_drum", "Drum of the Broken March", "They were in step until the very end.", ("event", "march")),
    ("rift_shard", "Shard of a Closed Rift", "It hums a tune that nobody here knows.", ("event", "rift")),
    ("giant_club", "A Giant's Walking Stick", "It took six to bring it in and nobody to bring it down again.", ("event", "giant")),
    ("siege_ram", "Head of the Gate-Breaker", "It got as far as the gate.", ("event", "siege")),
]

# ---------------------------------------------------------------- crests

# These lists may only grow at their ends, and never past 16 (patterns, colours) or 64 (symbols): a crest is places in them.
PATTERNS = [("plain", "Plain"), ("halves", "Halves"), ("beam", "Beam"), ("quarters", "Quarters"), ("chevron", "Chevron"), ("sash", "Sash"), ("cross", "Cross"), ("border", "Border"),
            ("rays", "Rays"), ("waves", "Waves")]
COLOURS = [("ember", "#c8421e"), ("gold", "#e0a92e"), ("bone", "#e8dfc6"), ("coal", "#23211f"), ("wine", "#6d1a2b"), ("forest", "#23573a"), ("moss", "#7c8f3a"), ("sea", "#1f5f7d"),
           ("sky", "#6fa9cf"), ("night", "#27305f"), ("plum", "#5d2f6b"), ("rose", "#c77389"), ("rust", "#8a4a25"), ("slate", "#5d666e"), ("silver", "#aeb6bb"), ("copper", "#b4703c")]


def _ring(n, r, turn=0.0, at=(50, 50)):
    return [(at[0] + math.sin(math.tau * (i + turn) / n) * r, at[1] - math.cos(math.tau * (i + turn) / n) * r) for i in range(n)]


def _star(n, r, inner):
    return [p for i in range(n) for p in (_ring(n, r)[i], _ring(n, inner, 0.5)[i])]


def _mirror(half):
    """An outline from its left-hand side: down it, then up the right."""
    return half + [(100 - x, y) for x, y in reversed(half)]


# Each symbol: outlines on a square of 100 by 100 (y down), filled; those after "cut" are cut out of those before, until "fill".
SYMBOLS = [
    ("flame", "Flame", [[(50, 4), (60, 22), (74, 38), (80, 60), (72, 82), (50, 96), (28, 82), (20, 60), (27, 42), (36, 50), (40, 28)], "cut", [(50, 52), (60, 68), (57, 84), (50, 90), (43, 84), (40, 68)]]),
    ("tower", "Tower", [_mirror([(22, 10), (22, 34), (30, 42), (30, 80), (20, 92)]), "cut", [(36, 8), (43, 8), (43, 20), (36, 20)], [(57, 8), (64, 8), (64, 20), (57, 20)], [(42, 92), (42, 66), (50, 56), (58, 66), (58, 92)]]),
    ("sword", "Sword", [[(50, 2), (57, 14), (57, 64), (43, 64), (43, 14)], [(24, 62), (76, 62), (76, 71), (24, 71)], [(46, 70), (54, 70), (54, 88), (46, 88)], _ring(8, 8, 0, (50, 91))]),
    ("star", "Star", [_star(5, 48, 20)]),
    ("moon", "Moon", [_ring(24, 44), "cut", _ring(24, 38, 0, (66, 42))]),
    ("tree", "Tree", [_ring(9, 24, 0, (50, 28)), _ring(9, 20, 0, (28, 46)), _ring(9, 20, 0, (72, 46)), [(45, 40), (55, 40), (57, 84), (68, 94), (32, 94), (43, 84)]]),
    ("wolf", "Wolf", [_mirror([(14, 6), (18, 44), (30, 60), (36, 80), (44, 94)]), "cut", [(33, 40), (46, 50), (36, 53)], [(67, 40), (54, 50), (64, 53)], [(36, 6), (50, 24), (64, 6), (50, 0)]]),
    ("raven", "Raven", [[(4, 40), (24, 26), (40, 26), (56, 40), (96, 56), (78, 62), (92, 72), (68, 72), (58, 82), (46, 80), (46, 96), (40, 96), (38, 78), (24, 62), (22, 44)], "cut", _ring(8, 3.5, 0, (29, 36))]),
    ("anchor", "Anchor", [_ring(12, 12, 0, (50, 14)), [(45, 22), (55, 22), (55, 92), (45, 92)], [(28, 32), (72, 32), (72, 41), (28, 41)], [(6, 58), (20, 54), (24, 70), (50, 84), (76, 70), (80, 54), (94, 58), (84, 84), (50, 98), (16, 84)], "cut", _ring(12, 5, 0, (50, 14))]),
    ("hammer", "Hammer", [[(16, 12), (76, 12), (90, 24), (76, 38), (16, 38)], [(44, 36), (56, 36), (56, 96), (44, 96)]]),
    ("crown", "Crown", [[(8, 26), (28, 50), (50, 14), (72, 50), (92, 26), (84, 82), (16, 82)], _ring(8, 7, 0, (8, 22)), _ring(8, 7, 0, (50, 11)), _ring(8, 7, 0, (92, 22)), "cut", [(20, 66), (80, 66), (79, 72), (21, 72)]]),
    ("chalice", "Chalice", [_mirror([(20, 8), (24, 38), (44, 54), (44, 78), (26, 90)])]),
    ("mountain", "Mountain", [[(2, 88), (34, 26), (50, 54), (66, 12), (98, 88)], "cut", [(57, 32), (63, 40), (69, 31), (77, 39), (80, 46), (70, 39), (63, 49), (53, 41)]]),
    ("eye", "Eye", [[(2, 50), (26, 26), (50, 18), (74, 26), (98, 50), (74, 74), (50, 82), (26, 74)], "cut", _ring(18, 24), "fill", _ring(18, 13)]),
    ("skull", "Skull", [_ring(14, 36, 0, (50, 40)), [(32, 62), (68, 62), (66, 94), (34, 94)], "cut", _ring(8, 10, 0, (36, 44)), _ring(8, 10, 0, (64, 44)), [(50, 54), (56, 66), (44, 66)], [(42, 80), (46, 80), (46, 94), (42, 94)], [(54, 80), (58, 80), (58, 94), (54, 94)]]),
    ("key", "Key", [_ring(14, 20, 0, (50, 22)), [(45, 40), (55, 40), (55, 96), (45, 96)], [(55, 70), (72, 70), (72, 78), (55, 78)], [(55, 86), (76, 86), (76, 96), (55, 96)], "cut", _ring(14, 10, 0, (50, 22))]),
]
