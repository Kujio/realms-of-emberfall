"""Phase 46: the townsfolk of each starting city who are somebody: a hawker who trades and a porter who gives quests, both
out on their rounds by day. Shared by the generators: tools/gen_mobs.py names the townsperson (content/mobs.json),
tools/gen_world.py writes the hawker's NPC row and tools/gen_quests.py the porter's (content/npcs.json, whose `walks` is
that townsperson). Their routes are tools/gen_world.py HUB_TOWNSFOLK."""
from __future__ import annotations

# The townsfolk kinds (gen_mobs.py TOWNSFOLK) who have a name of their own, by city.
NAMES: dict[str, dict[str, str]] = {
    "emberhold": {"hawker": "Jory Pepperday", "porter": "Bram Tolliver", "groom": "Wat Hollin", "smith": "Hob Cinderhand", "washer": "Maud Fairwater"},
    "thornwood": {"hawker": "Linnet Hazelwick", "porter": "Osric Barrowby", "groom": "Pip Thistledown", "smith": "Ansel Birchmallet",
                  "washer": "Elsie Brookmere"},
    "cragmouth": {"hawker": "Tibb Hobnail", "porter": "Greta Stonehaul", "groom": "Dagny Hearthrock", "smith": "Brokk Emberjaw", "washer": "Hilde Coldspring"},
}

# Phase 47: what each kind of townsfolk carries about between the stops of their rounds (models.json item visuals whose
# slot is "carry"; content/mobs.json `loads`), now one of these, now nothing. A kind in KEEPS_LOAD is never without it.
LOADS: dict[str, list[str]] = {
    "porter": ["carry_crate", "carry_keg", "carry_sack", "carry_parcels"],
    "hawker": ["carry_tray"],
    "merchant": ["carry_parcels", "carry_crate"],
    "farmhand": ["carry_basket", "carry_sack"],
    "gardener": ["carry_pot", "carry_reeds"],
    "townswoman": ["carry_basket", "carry_parcels"],
    "townsman": ["carry_firewood", "carry_keg"],
    "groom": ["carry_bucket", "carry_brush"],  # Phase 54: in one hand, at a task of its round (never at random)
    "smith": ["carry_tongs", "carry_hammer"],  # Phase 58: the same
    "washer": ["carry_bucket", "carry_washboard", "carry_linen"],
}
KEEPS_LOAD = {"hawker"}

# A hawker sells what no shop of any city does: each game day TRAY_LINES of these are on the tray, few of each, and all
# of them come round in turn (server game/items.cpp tray_picks). (item id, how many a day).
TRAY_LINES = 4
WARES: dict[str, list[tuple[str, int]]] = {
    "emberhold": [("tailoring_book_3", 1), ("fletching_book_3", 1), ("brewing_book_3", 1), ("duskiron_ore", 10), ("rough_garnet", 10),
                  ("heavy_hide", 10), ("feather_bundle", 20), ("superior_draught", 5), ("runeweave_bandage", 10), ("sturdy_backpack", 1),
                  ("mystic_neck_t5", 1), ("martial_back_t5", 1)],
    "thornwood": [("smithing_book_3", 1), ("jewelcraft_book_3", 1), ("cooking_book_3", 1), ("rough_sapphire", 10), ("yew_shafts", 20),
                  ("storm_feather", 10), ("runed_arrows", 100), ("superior_tonic", 5), ("moonwell_water", 10), ("reinforced_haversack", 1),
                  ("martial_neck_t5", 1), ("mystic_back_t5", 1)],
    "cragmouth": [("tailoring_book_3", 1), ("fletching_book_3", 1), ("cooking_book_3", 1), ("cut_garnet", 10), ("ember_shard", 10),
                  ("heavy_hide", 10), ("runed_arrows", 100), ("superior_draught", 5), ("feast_loaf", 10), ("sturdy_backpack", 1),
                  ("mystic_finger_t5", 1), ("martial_finger_t5", 1)],
}
# Phase 49: what lies on the tray for each ware: a models.json item visual whose slot is "ware" (tools/gen_models.py WARES).
SHOWS: dict[str, str] = {
    "tailoring_book_3": "ware_book_blue", "fletching_book_3": "ware_book_green", "brewing_book_3": "ware_book_brown",
    "smithing_book_3": "ware_book_black", "jewelcraft_book_3": "ware_book_violet", "cooking_book_3": "ware_book_red",
    "duskiron_ore": "ware_ore", "rough_garnet": "ware_garnets", "cut_garnet": "ware_cut_garnets", "rough_sapphire": "ware_sapphires",
    "ember_shard": "ware_shards", "heavy_hide": "ware_hides", "feather_bundle": "ware_feathers", "storm_feather": "ware_storm_feathers",
    "yew_shafts": "ware_shafts", "runed_arrows": "ware_arrows", "superior_draught": "ware_draughts", "superior_tonic": "ware_tonics",
    "moonwell_water": "ware_water", "runeweave_bandage": "ware_bandages", "feast_loaf": "ware_loaf", "sturdy_backpack": "ware_pack",
    "reinforced_haversack": "ware_haversack", "mystic_neck_t5": "ware_pendant", "martial_neck_t5": "ware_torc",
    "martial_back_t5": "ware_cloak", "mystic_back_t5": "ware_shawl", "mystic_finger_t5": "ware_ring", "martial_finger_t5": "ware_band",
}
# Sold out, a line fills up by one this often (seconds). A game day is 72 minutes, so a single copy of something is
# the only one for most of it.
RESTOCK_SECONDS = 3600.0

HAWKER_GREETINGS = {
    "emberhold": "Here today, gone tomorrow! Look quick, I never carry the same tray two days running.",
    "thornwood": "Little things from far places. What I carry today, I won't carry tomorrow.",
    "cragmouth": "Odds, ends and the odd marvel. New tray every morning, no refunds.",
}


def tray(city: str) -> dict:
    return {"lines": TRAY_LINES, "wares": [{"item": i, "count": n, "restock": RESTOCK_SECONDS, "shows": SHOWS[i]} for i, n in WARES[city]]}


def all_wares() -> set[str]:
    return {i for wares in WARES.values() for i, _ in wares}
