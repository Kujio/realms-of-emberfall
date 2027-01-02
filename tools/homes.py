"""Phase 86: homes for players, and the furniture that stands in them and in guild halls.

The one table behind content/homes.json (tools/gen_homes.py), the furniture among the items (tools/gen_items.py), how it is made
(tools/gen_crafts.py) and the models (tools/blender/build_homes.py, build_furniture.py): what the server stops people at is what one
sees. Metres, on the ground plane: x to the east, z to the south. The door is in the middle of the south wall, as in a guild hall."""
from __future__ import annotations

import math

E, W, N, S = -math.pi / 2, math.pi / 2, 0.0, math.pi  # yaw facing east (+x), west (-x), north (-z), south (+z)

RULES = {"visitors": 24, "empty_seconds": 60, "most_guests_listed": 24, "crate": 60}  # crate: how many pieces may be put away
WALL = 1.0      # how thick the walls round a home are
INNER = 0.15    # half as thick as those inside it are
DOOR = 1.3      # half as wide as the way out
HANG = 0.06     # how far out from a wall's face things hang

# ---------------------------------------------------------------- the homes

# size: inside, across and deep. pieces: how many may stand in it. store: the most places its chests add up to.
# inner: walls inside it (x, z, half x, half z). gaps: the doorways in them, for the frames (x, z, half as wide, "x" or "z": the way its wall runs).
# hearth: (which wall, where along it, half as wide, how deep). windows: (which wall, where along it, half as wide, from, to what height).
# lamps: (x, y, z, how far), the light painted into the model.
HOMES = [
    {"id": "garret", "name": "The Garret", "style": "timber", "cost": 5_000, "pieces": 40, "store": 16, "size": (10.0, 12.0), "height": 3.1,
     "text": "One room under the roof, up more stairs than were mentioned. It is dry, it has a stove, and the key is yours.",
     "inner": [], "gaps": [], "hearth": ("north", -3.0, 0.6, 1.1),
     "windows": [("west", -1.0, 0.55, 1.0, 2.3), ("east", -1.0, 0.55, 1.0, 2.3), ("north", 1.6, 0.6, 1.0, 2.5)],
     "lamps": [(0.0, 2.9, 1.5, 3.6), (0.0, 2.9, -3.0, 3.2)]},
    {"id": "cottage", "name": "The Cottage", "style": "plaster", "cost": 120_000, "pieces": 80, "store": 32, "size": (14.0, 18.0), "height": 3.9,
     "text": "A front room with a proper hearth, and a back room with a door between you and the world. The roof has been seen to.",
     "inner": [(-3.0, -3.0, 4.0, INNER), (5.3, -3.0, 1.7, INNER)], "gaps": [(2.3, -3.0, 1.3, "x")], "hearth": ("west", 2.6, 1.2, 0.9),
     "windows": [("east", 5.2, 0.7, 1.0, 2.7), ("east", 0.6, 0.7, 1.0, 2.7), ("west", -6.0, 0.7, 1.0, 2.7), ("north", 3.4, 0.7, 1.0, 2.7), ("north", -3.4, 0.7, 1.0, 2.7)],
     "lamps": [(0.0, 3.4, 5.2, 4.0), (0.0, 3.4, 0.0, 3.6), (0.0, 3.4, -6.0, 3.8)]},
    {"id": "townhouse", "name": "The Townhouse", "style": "stone", "cost": 1_200_000, "pieces": 150, "store": 64, "size": (20.0, 26.0), "height": 4.8,
     "text": "A hall to receive people in, and two rooms behind it to be rid of them. The hearth would roast an ox, if the ox would fit through the door.",
     "inner": [(-8.1, -3.0, 1.9, INNER), (0.0, -3.0, 3.4, INNER), (8.1, -3.0, 1.9, INNER), (0.0, -8.0, INNER, 5.0)],
     "gaps": [(-4.8, -3.0, 1.4, "x"), (4.8, -3.0, 1.4, "x")], "hearth": ("west", 4.6, 1.6, 1.0),
     "windows": [("east", 9.6, 0.8, 1.0, 3.3), ("east", 4.6, 0.8, 1.0, 3.3), ("east", -0.2, 0.8, 1.0, 3.3), ("west", 9.6, 0.8, 1.0, 3.3), ("west", -0.2, 0.8, 1.0, 3.3),
                 ("north", -6.6, 0.8, 1.0, 3.3), ("north", 6.6, 0.8, 1.0, 3.3), ("west", -8.0, 0.8, 1.0, 3.3), ("east", -8.0, 0.8, 1.0, 3.3)],
     "lamps": [(-4.5, 4.0, 8.0, 4.4), (4.5, 4.0, 8.0, 4.4), (0.0, 4.0, 2.0, 4.8), (-5.0, 4.0, -8.0, 4.4), (5.0, 4.0, -8.0, 4.4)]},
]

# How much of it a guild's hall takes, and where things may hang in it: (from x, to x) on the south wall, on either side of the door.
HALL_ROOM = {"lodge": (80, (2.5, 9.6)), "great_hall": (140, (2.5, 12.0)), "keep": (200, (2.6, 19.4))}

# Those who keep the deeds to homes, and those who sell what goes in them, in each city (name, x, z, which way, what they say).
DEED_KEEPERS = {
    "emberhold": ("Deed-Keeper Tamsin Holloway", 6.5, 43.5, W, "Everybody wants a view. What they want by the second winter is a door that shuts. I have both, at a price. Shall we look?"),
    "thornwood": ("Deed-Keeper Alder Nestwright", 6.5, 47.5, W, "There is a hollow for every bird. Yours has a stove in it, and very few beetles. Will you see it?"),
    "cragmouth": ("Deed-Keeper Dorrin Latchstone", 6.5, 42.5, W, "Cut it myself. No damp, no draught, no neighbours you can hear. Dwarf-proof. Go on, knock on it."),
}
FURNISHERS = {
    "emberhold": ("Furnisher Odo Plumley", -6.5, 30.0, E, "A chair is a promise you make to your own back. Sit. Go on. Now try standing up without buying it."),
    "thornwood": ("Furnisher Liss Merrowood", -6.5, 34.0, E, "All of it fell down by itself before anybody cut it. Well. Most of it. The stools were stubborn."),
    "cragmouth": ("Furnisher Hesk Broadbench", -6.5, 29.0, E, "If it holds a dwarf at a wedding, it will hold you. Everything here has been to weddings."),
}

# Each furnisher keeps a carpenter's workbench beside the shop (x, z, which way it is worked at from).
WORKBENCHES = {"emberhold": (-6.5, 25.5, E), "thornwood": (-6.5, 29.5, E), "cragmouth": (-6.5, 24.5, E)}


def townsfolk(hub: str) -> list[dict]:
    """A city's deed-keeper and furnisher (tools/gen_world.py adds them to npcs.json)."""
    name, x, z, yaw, words = DEED_KEEPERS[hub]
    out = [{"id": f"{hub}_deedkeeper", "name": name, "role": "deedkeeper", "model": "humanoid", "level": 50, "zone": hub, "x": x, "z": z, "yaw": yaw, "greeting": words}]
    name, x, z, yaw, words = FURNISHERS[hub]
    out.append({"id": f"{hub}_furnisher", "name": name, "role": "vendor", "model": "pf_merchant", "level": 30, "zone": hub, "x": x, "z": z, "yaw": yaw, "classes": [],
                "sells": [], "greeting": words, "stock": [{"item": i} for i in (*WOODWORK_SUPPLIES, *sold())], "band_min": 1, "band_max": 60, "origin": "world"})
    return out


# ---------------------------------------------------------------- furniture

WOODWORK_SUPPLIES = ("carpenters_saw", "box_of_nails", "pot_of_varnish", "ashwood_branch")
# Where a piece goes: "stand" on the floor, and people walk round it; "rug" on the floor, and people walk over it; "wall" on a wall;
# "top" on a table, or on the floor.
# Each: (id, name, place, shape, rarity, value in copper, how it is come by, more, what is said of it). shape: (half as wide, half as deep), or
# (radius,) for a round one. How it is come by: any of "shop", "make" (tools/gen_crafts.py has the recipe), "quest", or a named creature's id.
# more: top = the height things can stand on it at; tuck = it may be pushed in under a table; holds = places for things; light = (height, reach, colour, strength);
# hang = (how high its foot hangs, how tall it is).
WARM, PALE, BLUE, GREEN = "#ffb765", "#ffdca8", "#8fc4ff", "#a6e07a"
PIECES = [
    # to sit on
    ("plank_stool", "Plank Stool", "stand", (0.24,), "common", 30, "shop make", {"top": 0.48, "tuck": True}, "Three legs and a seat. It has never let anybody down far."),
    ("kitchen_chair", "Kitchen Chair", "stand", (0.26, 0.28), "common", 70, "shop make", {"tuck": True}, "Plain ash, pegged and waxed. It knows its place, which is under the table."),
    ("ladder_back_chair", "Ladder-Back Chair", "stand", (0.27, 0.29), "common", 90, "make", {"tuck": True}, "Five rungs up the back and a seat of woven rush."),
    ("cushioned_chair", "Cushioned Chair", "stand", (0.3, 0.32), "uncommon", 130, "shop make", {"tuck": True}, "The cushion is stuffed with goose down and the best of intentions."),
    ("high_backed_chair", "High-Backed Chair", "stand", (0.34, 0.36), "uncommon", 420, "make", {"tuck": True}, "A chair for the head of the table, and for whoever thinks they are."),
    ("rocking_chair", "Rocking Chair", "stand", (0.33, 0.46), "uncommon", 380, "make", {}, "It goes on rocking a little after one gets up."),
    ("reading_armchair", "Reading Armchair", "stand", (0.48, 0.48), "rare", 9000, "shop", {}, "Deep enough to lose a book in. Several have been."),
    ("pine_bench", "Pine Bench", "stand", (0.75, 0.2), "common", 80, "shop make", {"top": 0.46}, "Seats three, or two who are not speaking."),
    ("hearth_settle", "Hearth Settle", "stand", (0.85, 0.34), "uncommon", 400, "make", {}, "A high back to keep the draught off, and a long seat to fall asleep along."),
    # to put things on
    ("side_table", "Side Table", "stand", (0.3,), "common", 80, "shop make", {"top": 0.62}, "Just large enough for a candle, a cup and an elbow."),
    ("round_table", "Round Table", "stand", (0.62,), "common", 140, "shop make", {"top": 0.78}, "Nobody sits at the head of it. Everybody sits at the crumbs."),
    ("plank_table", "Plank Table", "stand", (0.95, 0.48), "common", 180, "shop make", {"top": 0.8}, "Four boards, two trestles and a great many dinners."),
    ("writing_desk", "Writing Desk", "stand", (0.75, 0.4), "uncommon", 520, "make", {"top": 0.82}, "Ink stains come with it. They were hard to win."),
    ("feast_table", "Feast Table", "stand", (1.7, 0.6), "rare", 3200, "make", {"top": 0.84}, "Heartwood, a hand thick. Six people carried it in, and four of them still talk about it."),
    ("kitchen_dresser", "Kitchen Dresser", "stand", (0.8, 0.3), "uncommon", 620, "make", {"holds": 6}, "Plates above, secrets below. It holds six things."),
    # to sleep in
    ("straw_pallet", "Straw Pallet", "stand", (0.5, 0.98), "common", 90, "shop quest", {}, "Last summer's straw in a linen sack. The floor is harder."),
    ("plank_bed", "Plank Bed", "stand", (0.56, 1.05), "common", 200, "shop make", {}, "A bed with legs. One begins to feel like somebody."),
    ("quilted_bed", "Quilted Bed", "stand", (0.8, 1.1), "uncommon", 900, "make", {}, "The quilt is made of a hundred pieces, and each of them was somebody's shirt."),
    ("canopy_bed", "Canopy Bed", "stand", (0.99, 1.2), "rare", 5200, "make", {}, "Four posts and a roof of its own, for those whose roof is not enough."),
    # to keep things in
    ("small_chest", "Small Chest", "stand", (0.38, 0.26), "common", 160, "shop make quest", {"top": 0.5, "holds": 4}, "A lock, two hinges, and room for four things."),
    ("travel_trunk", "Travel Trunk", "stand", (0.5, 0.3), "uncommon", 700, "shop make", {"top": 0.56, "holds": 8}, "It has been further than most of its owners. It holds eight things."),
    ("ironbound_chest", "Ironbound Chest", "stand", (0.58, 0.36), "rare", 3600, "make", {"holds": 16}, "The locksmith would not say how it is opened, only that you will manage. It holds sixteen things."),
    ("tall_wardrobe", "Tall Wardrobe", "stand", (0.7, 0.36), "uncommon", 1300, "make", {"holds": 12}, "Room for twelve things, and for anybody who hears the stairs creak."),
    ("bookshelf", "Bookshelf", "stand", (0.65, 0.24), "uncommon", 3200, "shop", {}, "Full. It arrives full, and nobody has ever seen who does it."),
    ("low_bookcase", "Low Bookcase", "stand", (0.6, 0.22), "common", 180, "make", {"top": 0.86}, "For books one has read, with a top for those one has not."),
    ("pantry_shelf", "Pantry Shelf", "stand", (0.6, 0.24), "common", 150, "shop make", {}, "Jars of things, labelled by somebody with very bad writing."),
    ("wine_rack", "Wine Rack", "stand", (0.5, 0.26), "uncommon", 560, "make", {"top": 1.02}, "Twelve bottles. Eleven, if one is being truthful."),
    ("oak_barrel", "Oak Barrel", "stand", (0.34,), "common", 70, "shop make", {"top": 0.86}, "It held ale once, and remembers it on warm days."),
    ("packing_crate", "Packing Crate", "stand", (0.36, 0.36), "common", 30, "shop make", {"top": 0.66}, "You meant to unpack it. It has been a year. It is furniture now."),
    ("weapon_rack", "Weapon Rack", "stand", (0.75, 0.24), "uncommon", 600, "make", {}, "A place for the spare ones. The blades are for show, and quite sharp."),
    ("armour_stand", "Armour Stand", "stand", (0.34,), "uncommon", 640, "make", {}, "It gives everybody a start the first night."),
    ("folding_screen", "Folding Screen", "stand", (0.85, 0.16), "uncommon", 620, "make", {}, "Three painted panels to change behind, or to hide the washing."),
    ("copper_bathtub", "Copper Bathtub", "stand", (0.48, 0.85), "rare", 12000, "shop", {}, "Hot water not included. Somebody must carry it up, and it is you."),
    # by the fire, and light
    ("iron_candelabrum", "Iron Candelabrum", "stand", (0.26,), "common", 160, "shop make", {"light": (1.75, 5.5, WARM, 1.0)}, "Five candles at the height of a tall friend."),
    ("lantern_post", "Lantern Post", "stand", (0.2,), "uncommon", 480, "make", {"light": (1.9, 6.5, PALE, 1.2)}, "A street lamp that came in from the cold."),
    ("coal_brazier", "Coal Brazier", "stand", (0.4,), "uncommon", 420, "shop make", {"light": (1.0, 6.0, WARM, 1.4)}, "For the far end of the room, where the hearth's good will gives out."),
    ("table_candle", "Table Candle", "top", (0.08,), "common", 12, "shop make", {"light": (0.3, 2.8, WARM, 0.7)}, "A stub of wax on a dish. Most things look better by it."),
    ("oil_lamp", "Brass Oil Lamp", "top", (0.11,), "uncommon", 260, "make", {"light": (0.4, 3.8, PALE, 0.9)}, "It burns till morning on a thimble of oil."),
    ("wall_lantern", "Wall Lantern", "wall", (0.16, 0.16), "common", 140, "shop make", {"light": (0.25, 5.0, WARM, 1.0), "hang": (1.7, 0.5)}, "Horn panes in an iron cage, on a good strong hook."),
    # underfoot
    ("reed_mat", "Reed Mat", "rug", (0.9, 0.6), "common", 24, "shop make", {}, "Wipe your feet. It is what it is for."),
    ("woven_rug", "Woven Rug", "rug", (1.3, 0.9), "common", 120, "shop make quest", {}, "Red wool and a border that nearly meets in the corner."),
    ("round_rug", "Round Rug", "rug", (1.1,), "uncommon", 380, "make", {}, "Braided from the inside out by somebody with a long winter."),
    ("wolfskin_rug", "Wolfskin Rug", "rug", (0.75, 1.05), "uncommon", 420, "make", {}, "It bit somebody once. They kept it."),
    ("star_carpet", "Carpet of Stars", "rug", (2.1, 1.5), "rare", 4200, "make", {}, "Ghostweave, dark as the sky it is a map of. The stars are where they were the night it was finished."),
    # green things
    ("potted_fern", "Potted Fern", "stand", (0.32,), "common", 120, "shop", {}, "It asks for water and nothing else. Few who live here can say so."),
    ("little_tree", "Little Tree in a Tub", "stand", (0.4,), "uncommon", 1100, "shop", {}, "It thinks it is outdoors. Nobody has the heart."),
    ("herb_planter", "Herb Planter", "stand", (0.55, 0.2), "common", 110, "make", {}, "Silverleaf, bloodroot and something that came up by itself."),
    ("flower_vase", "Vase of Flowers", "top", (0.12,), "common", 70, "shop", {}, "Fresh every morning. It is best not to ask."),
    # on the walls
    ("silvered_mirror", "Silvered Mirror", "wall", (0.34, 0.06), "uncommon", 700, "make", {"hang": (1.15, 1.1)}, "It adds nothing and leaves nothing out."),
    ("forge_painting", "Painting: The Forge at Night", "wall", (0.6, 0.06), "uncommon", 2500, "shop", {"hang": (1.45, 0.85)}, "All the light in it comes from one small door."),
    ("sea_painting", "Painting: The Grey Sea", "wall", (0.6, 0.06), "uncommon", 2500, "shop", {"hang": (1.45, 0.85)}, "There is a ship in it. One finds it on the third evening."),
    ("mounted_antlers", "Mounted Antlers", "wall", (0.45, 0.25), "common", 150, "make quest", {"hang": (1.6, 0.9)}, "Twelve points. The stag was eleven feet tall, and grows."),
    ("crossed_blades", "Crossed Blades", "wall", (0.5, 0.1), "uncommon", 700, "make", {"hang": (1.4, 1.0)}, "They were on different sides once. They get on now."),
    ("flame_tapestry", "Tapestry: The First Flame", "wall", (0.6, 0.08), "uncommon", 1100, "make", {"hang": (0.95, 1.9)}, "Wool and gold thread. It is warm in front of it, or one feels so."),
    ("stag_tapestry", "Tapestry: The White Stag", "wall", (0.6, 0.08), "uncommon", 1100, "make", {"hang": (0.95, 1.9)}, "Hunted through four hundred stitches, and never caught."),
    ("wall_shelf", "Wall Shelf", "wall", (0.5, 0.16), "common", 80, "shop make", {"hang": (1.5, 0.4)}, "A jug, two cups and a small wooden bird."),
    ("realm_map", "Map of the Realm", "wall", (0.75, 0.05), "rare", 8000, "shop", {"hang": (1.25, 1.1)}, "Every road you have walked is on it. So are the ones you have not."),
    # on the tables
    ("book_stack", "Stack of Books", "top", (0.16, 0.13), "common", 110, "shop", {}, "The one at the bottom is the one you need."),
    ("tea_set", "Tea Set", "top", (0.24, 0.18), "uncommon", 340, "make", {}, "A pot and three cups. The fourth is a sore point."),
    ("fruit_bowl", "Bowl of Fruit", "top", (0.18,), "common", 90, "shop", {}, "The pears are ready today. They will not be tomorrow."),
    ("game_board", "Game of Towers", "top", (0.24, 0.24), "uncommon", 420, "make", {}, "Left as it stood. It is your move, and has been for a week."),
    ("hourglass", "Brass Hourglass", "top", (0.1,), "uncommon", 520, "make", {}, "It runs for an hour, or for as long as the kettle takes."),
    ("star_globe", "Globe of the Heavens", "stand", (0.36,), "rare", 16000, "shop", {}, "It turns by itself, very slowly, and is never wrong."),
    # a master's piece
    ("heartwood_harp", "Heartwood Harp", "stand", (0.36, 0.5), "rare", 6000, "make", {}, "The masterpiece of a carpenter's life. In a quiet house one hears it breathe."),
    # taken from the great and named
    ("rattling_throne", "The Rattling Throne", "stand", (0.48, 0.58), "rare", 9000, "the_rattle_king", {}, "He had it made from people who said he could not."),
    ("fen_lamp", "Fen-Light Jar", "top", (0.13,), "rare", 10000, "mirefang", {"light": (0.3, 4.5, GREEN, 1.1)}, "Something in it glows, and goes round when it is talked to."),
    ("flagship_wheel_relic", "Wheel of the Drowned Flagship", "wall", (0.62, 0.18), "rare", 14000, "admiral_grell", {"hang": (1.0, 1.24)}, "It turns a little when the tide does."),
    ("foremans_brazier", "The Foreman's Brazier", "stand", (0.45,), "rare", 16000, "the_cinder_foreman", {"light": (1.2, 8.0, "#ff8a3c", 1.9)}, "He never let it go out. Neither, it turns out, can you."),
    ("pale_lectern", "The Pale Lectern", "stand", (0.34, 0.34), "rare", 18000, "the_pale_abbot", {"light": (1.5, 4.5, "#cfe6ff", 0.9)}, "The book on it is open at today."),
    ("bottled_storm", "Bottled Storm", "top", (0.15,), "rare", 22000, "the_storm_herald", {"light": (0.35, 5.5, BLUE, 1.3)}, "Keep the cork in. Everybody asks. Keep the cork in."),
    ("rootwoven_chair", "Rootwoven Chair", "stand", (0.5, 0.5), "rare", 26000, "the_root_mother", {}, "It grew into this shape, and it would like you to sit."),
    ("vaurns_candles", "Candles of the Sanctum", "stand", (0.45, 0.3), "rare", 30000, "high_priest_vaurn", {"light": (1.0, 6.0, "#d9b8ff", 1.3)}, "Thirteen of them. They have burned for two hundred years, and are down a finger's breadth."),
    ("obsidian_table", "The Tyrant's Table", "stand", (1.1, 0.7), "epic", 60000, "the_obsidian_tyrant", {"top": 0.86}, "Black glass, cold to the touch. What is set down on it is not always where one left it."),
    ("wyrmscale_rug", "Hide of the Emberwyrm", "rug", (2.0, 1.4), "epic", 60000, "the_emberwyrm", {}, "Still warm. The draughts go round it."),
]

# How often a named creature leaves its piece behind.
FOUND_CHANCE = 0.12

def rows() -> list[dict]:
    """The pieces, by name."""
    out = []
    for pid, name, place, shape, rarity, value, how, more, text in PIECES:
        out.append({"id": pid, "name": name, "place": place, "shape": shape, "rarity": rarity, "value": value, "how": how.split(), "text": text, **more})
    return out


def items() -> list[dict]:
    """The furniture as things one carries (content/items.json)."""
    return [{"id": p["id"], "name": p["name"], "kind": "furniture", "stack": 5, "value": p["value"], "rarity": p["rarity"], "description": p["text"],
             **{"source": f"drop:{mob}:{FOUND_CHANCE}" for mob, pid in found().items() if pid == p["id"]}} for p in rows()]


def sold() -> list[str]:
    return [p["id"] for p in rows() if "shop" in p["how"]]


def made() -> list[str]:
    return [p["id"] for p in rows() if "make" in p["how"]]


def found() -> dict[str, str]:
    """Named creature -> the piece it may leave behind."""
    return {h: p["id"] for p in rows() for h in p["how"] if h not in ("shop", "make", "quest")}
