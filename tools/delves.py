"""Phase 66: the delves, as tables. A delve is a dungeon made for one party, floor by floor: one of these kinds of place, laid
out anew from a seed, with creatures of the party's level, a keeper to wake and slay, and a twist or more. tools/gen_mobs.py
makes the keepers, tools/gen_items.py the tallies floors pay in and the gear they buy, tools/gen_quests.py who trades them,
tools/gen_world.py the wardens who open the ways, and tools/gen_delves.py content/delves.json."""
from __future__ import annotations

# See server/src/game/delves.hpp (DelveRules).
RULES = {
    "min_level": 5, "depths_per_level": 4, "most_levels": 3,
    "health_per_depth": 0.1, "damage_per_depth": 0.06, "health_per_extra": 0.15, "keeper_per_extra": 0.75, "damage_per_extra": 0.06,
    "rooms": 7, "depths_per_room": 3, "most_rooms": 12, "pack": 2, "need_share": 0.6, "falls": 3, "linger_seconds": 45,
    "twists_at": [1, 5, 10],
    "xp": 8, "xp_per_depth": 0.8, "xp_most": 24, "coin": 0.8, "coin_per_depth": 0.08,
    "tallies": 2, "depths_per_tally": 3, "most_tallies": 6,
    "most_open": 24, "empty_seconds": 300, "list_size": 10,
    "goals_from": 2, "goal_share": 0.6, "wards": 3, "hold_waves": 3, "hold_seconds": 40,
    "elder_every": 5, "elder_xp": 1.5, "elder_tallies": 2, "hoard_tallies": 8,
}

# Phase 76: what a floor may ask for before the door to its keeper opens (the ids are the server's: DelveGoalKind). The first
# is the usual.
GOALS = [
    ("hunt", "Cull", "Put down enough of what lives here, and the keeper's door opens."),
    ("wards", "Broken Seals", "Wardstones hold the keeper's door shut. Break every one. What is bound in them will not thank you."),
    ("captive", "Somebody's Down There", "They hold a captive in the furthest room. Deal with the jailers: the captive knows the door."),
    ("hold", "Keep It Lit", "There is a lamp in the furthest room. Stand by it, and keep off all who come to put it out."),
]
# What is about on such a floor. Wards are made for as many levels as keepers are; the rest nobody can fight.
WARD = ("delve_ward", "a wardstone", "delve_ward")
CAPTIVES = [("captive_prospector", "a lost prospector", "pf_farmer"), ("captive_scholar", "a stolen scholar", "pf_townswoman"),
            ("captive_apprentice", "a warden's apprentice", "pf_villager")]
LAMP = ("delve_lamp", "the old lamp", "delve_lamp")
HOARD = ("delve_hoard", "the hoard", "delve_hoard")

# (id, name, words, what it does): what it changes multiplies ("health", "damage", "speed" of foot, "pace" of blows,
# "sight": from how far they come, "rest": how well one recovers, "coin"), or adds ("crowd" to a pack); "pay" is what the
# trouble is worth, on experience and coin; "clock" seconds for each room; "burst" and "dark" are what they say.
TWISTS = [
    ("quickened", "Quickened", "Everything down here moves too fast, and strikes too often.", {"speed": 1.2, "pace": 1.2, "pay": 1.15}),
    ("lightless", "Lightless", "The dark eats lamplight. You will not see far, and neither will they.", {"dark": True, "sight": 0.65, "pay": 1.05}),
    ("falling_roof", "Falling Roof", "The roof will not hold. Slay the keeper before it comes down.", {"clock": 80, "pay": 1.15}),
    ("stonehide", "Stonehide", "They are slow to fall, and no gentler for it.", {"health": 1.4, "damage": 0.95, "pay": 1.1}),
    ("crowded", "Crowded", "There are more of them, each a little weaker.", {"crowd": 1, "health": 0.85, "pay": 1.1}),
    ("bursting", "Ill Humours", "The fallen swell and burst. Do not stand over them.", {"burst": True, "pay": 1.1}),
    ("bloodthirst", "Bloodthirst", "They hit harder, and care less about being hit.", {"damage": 1.25, "health": 0.88, "pay": 1.1}),
    ("restless", "Restless", "They wander, and they notice everything.", {"sight": 1.5, "roam": True, "pay": 1.05}),
    ("stale_air", "Stale Air", "There is no rest to be had here: you recover half as well.", {"rest": 0.5, "pay": 1.1}),
    ("gilded", "Gilded", "They guard something. There is twice the coin, and they are ready for you.", {"health": 1.12, "damage": 1.08, "coin": 2.0}),
]

# Each: (id, name, words, theme, columns, alcoves, dais, the families of its people, more of them by id (the Phase 2 test
# ground's that suit it, and dungeon folk), keeper)
# keeper: (id, name, family, model, scale, specials as tools/gen_mobs.py has them, for a stage of its own at half health)
PLACES = [
    ("bonewright_cellars", "The Bonewright's Cellars", "Shelf upon shelf of bones, sorted by size. Somebody has been putting them back together.",
     {"biome": "crypt", "ground": "#463f38", "wall": "#57503f", "fog": "#241f1c"}, 40, 45, True, ["skeleton", "knight", "wraith", "rat"],
     ["grave_rattler", "hollow_knight"],
     ("the_bonewright", "The Bonewright", "skeleton", "pf_beak_priest", 1.35, [
         {"type": "aoe", "effect": "bone_storm", "every": 15, "range": 8, "center": "self", "warn": 2.5, "message": "upends a drawer, and the bones do not stop falling!"},
         {"type": "stage", "below": 0.5, "name": "Spare Parts", "message": "Hold still. I am one leg short."},
         {"type": "aoe", "effect": "bone_spears", "every": 17, "from": 0.5, "range": 14, "warn": 2.0, "shape": "line", "width": 3, "arms": 4,
          "message": "stamps, and ribs come up through the floor!"}])),
    ("drowned_galleries", "The Drowned Galleries", "Somebody tiled these halls, hung them with lamps, and then let the water in.",
     {"biome": "ruin", "ground": "#3a4a4e", "wall": "#4c5e60", "fog": "#15262a"}, 35, 30, False, ["mirefolk", "snake", "horror", "wraith"],
     ["reed_adder", "bastion_crab", "drowned_sailor", "drowned_bones", "bog_horror", "storm_golem", "deathless_knight"],
     ("the_patient_tide", "The Patient Tide", "horror", "pf_drowned_behemoth", 1.1, [
         {"type": "aoe", "effect": "tidal_surge", "every": 13, "range": 22, "warn": 2.0, "shape": "line", "width": 6, "message": "breathes in, and the water goes with it!"},
         {"type": "stage", "below": 0.5, "name": "High Water", "message": "rises. It had been sitting down."},
         {"type": "aoe", "effect": "thrashing_tail", "every": 17, "from": 0.5, "range": 8, "center": "self", "warn": 2.6, "message": "gathers its coils under it!"}])),
    ("old_slagworks", "The Old Slagworks", "The furnaces were left burning. Nobody remembers who by, and nobody came back to ask.",
     {"biome": "mine", "ground": "#46342a", "wall": "#583c2e", "fog": "#28150c"}, 25, 0, False, ["beetle", "giant", "imp", "golem", "rat"],
     ["ridge_ogre", "crag_troll", "cinder_imp"],
     ("foreman_nobody", "Foreman Nobody", "golem", "pf_furnace_golem", 1.3, [
         {"type": "aoe", "effect": "slag_burst", "every": 16, "range": 9, "center": "self", "warn": 2.8, "message": "opens its own door, and stokes!"},
         {"type": "stage", "below": 0.5, "name": "Overtime", "message": "Shift does not end. Shift has never ended."},
         {"type": "aoe", "effect": "shaft_collapse", "every": 17, "from": 0.5, "range": 4.5, "warn": 2.2, "spots": 4, "message": "beats on the wall for more hands!"}])),
    ("hungry_roots", "The Hungry Roots", "Something above is very old and very tall, and this is where it eats.",
     {"biome": "cave", "ground": "#3c4032", "wall": "#4a4c3a", "fog": "#1d2118"}, 40, 0, False, ["spider", "treant", "horror", "boar", "wolf"],
     ["silkfang_spider", "thornback_boar", "ironbark_treant", "ash_troll", "emberwyrm_hatchling"],
     ("the_taproot", "The Taproot", "treant", "pf_root_colossus", 1.25, [
         {"type": "aoe", "effect": "falling_boughs", "every": 15, "range": 9, "center": "self", "warn": 2.8, "message": "hauls on the roof with every root it has!"},
         {"type": "stage", "below": 0.5, "name": "Thirst", "message": "drinks. The walls draw in a little."},
         {"type": "aoe", "effect": "spore_burst", "every": 17, "from": 0.5, "range": 4.5, "warn": 2.2, "spots": 4, "message": "shakes loose a rain of grey caps!"}])),
    ("whispering_chapel", "The Whispering Chapel", "The sermon has been going on for two hundred years. It is nearly at the point.",
     {"biome": "temple", "ground": "#38343f", "wall": "#4a4452", "fog": "#17131d"}, 50, 55, True, ["cultist", "knight", "wraith", "skulk", "brigand"],
     ["road_brigand", "rattling_skeleton", "ashen_cultist", "deathless_acolyte"],
     ("verger_of_the_last_pew", "The Verger of the Last Pew", "cultist", "pf_hooded_cultist", 1.4, [
         {"type": "aoe", "effect": "ashen_litany", "every": 15, "range": 13, "warn": 2.6, "shape": "cone", "width": 70, "message": "All rise for the reading!"},
         {"type": "stage", "below": 0.5, "name": "The Second Lesson", "message": "You were not listening. We shall begin again."},
         {"type": "aoe", "effect": "swinging_censer", "every": 17, "from": 0.5, "range": 12, "center": "self", "warn": 2.4, "shape": "ring", "width": 4,
          "message": "lets the censer out to the end of its chain!"}])),
    ("beast_pits", "The Beast Pits", "There were gates once, and keepers, and people who paid to watch. The beasts are still here.",
     {"biome": "lair", "ground": "#3c2a20", "wall": "#4c3224", "fog": "#1f0f09"}, 30, 0, False, ["wolf", "drake", "bird", "boar", "giant", "snake"],
     ["mangy_cur", "ash_wolf", "basalt_drake", "stormcrow", "emberwyrm_hatchling"],
     ("old_three_tusk", "Old Three-Tusk", "boar", "pf_thorn_boar", 2.0, [
         {"type": "aoe", "effect": "burrowing_rush", "every": 14, "range": 22, "warn": 2.0, "shape": "line", "width": 5, "charge": True, "message": "lowers his head!"},
         {"type": "stage", "below": 0.5, "name": "The Crowd Roars", "message": "hears cheering that nobody else can, and turns for another pass."},
         {"type": "aoe", "effect": "ground_slam", "every": 13, "from": 0.5, "range": 7, "center": "self", "warn": 2.4, "message": "rears up on his hind legs!"}])),
    ("black_stockade", "The Black Stockade", "A fortress built underground, facing down. Whatever it was meant to hold back, the garrison stayed on.",
     {"biome": "citadel", "ground": "#211f25", "wall": "#2f2b33", "fog": "#100e12"}, 45, 35, True, ["brigand", "archer", "skulk", "golem", "knight", "giant"],
     ["road_brigand", "brigand_lookout", "moss_golem", "obsidian_sentinel"],
     ("castellan_without_a_king", "The Castellan Without a King", "knight", "pf_slim_knight", 1.35, [
         {"type": "aoe", "effect": "sweeping_blade", "every": 13, "range": 9, "warn": 2.4, "shape": "cone", "width": 110, "message": "State your business!"},
         {"type": "stage", "below": 0.5, "name": "Last Orders", "message": "The gate is shut. It has always been shut. Man the wall!"},
         {"type": "aoe", "effect": "glass_lances", "every": 18, "from": 0.5, "range": 22, "warn": 2.4, "shape": "line", "width": 4, "arms": 4,
          "message": "drives his sword into the flagstones!"}])),
    # Phase 76
    ("red_muster", "The Red Muster", "The Ashtusk went below to wait for a war. Nobody ever told them that it was over.",
     {"biome": "lair", "ground": "#43302a", "wall": "#5c3a30", "fog": "#22100d"}, 35, 25, True, ["orc", "wolf"],
     ["mangy_cur", "ash_wolf"],
     ("drillmaster_ughrada", "Drillmaster Ughrada", "orc", "eb_orc_raider", 1.3, [
         {"type": "aoe", "effect": "sweeping_blade", "every": 14, "range": 9, "warn": 2.4, "shape": "cone", "width": 100, "message": "By the numbers! One!"},
         {"type": "stage", "below": 0.5, "name": "Live Drill", "message": "Sloppy! Again! And this time, bleed for it!"},
         {"type": "aoe", "effect": "red_volley", "every": 17, "from": 0.5, "range": 4.5, "warn": 2.2, "spots": 4, "message": "Loose!"}])),
]

# Phase 76: every few floors, instead of the keeper: place -> as a keeper, in three stages.
ELDERS = {
    "bonewright_cellars": ("the_masterwork", "The Masterwork", "skeleton", "pf_ghoul", 2.1, [
        {"type": "aoe", "effect": "bone_gnash", "every": 13, "range": 7, "center": "self", "warn": 2.4, "message": "opens every mouth it was given!"},
        {"type": "stage", "below": 0.7, "name": "Many Hands", "message": "It has everybody's hands. It has started to use them all."},
        {"type": "aoe", "effect": "many_hands", "every": 17, "from": 0.7, "range": 4.5, "warn": 2.2, "spots": 4, "message": "reaches down, and the hands come up!"},
        {"type": "stage", "below": 0.35, "name": "Unstitched", "message": "comes apart at the seams, and does not stop."},
        {"type": "aoe", "effect": "bone_storm", "every": 21, "from": 0.35, "range": 16, "center": "self", "warn": 3.0, "shape": "ring", "width": 5,
         "message": "throws out everything it can spare!"},
        {"type": "enrage", "below": 0.35, "value": 20}]),
    "drowned_galleries": ("what_the_lamps_were_for", "What the Lamps Were For", "horror", "pf_angler", 2.4, [
        {"type": "aoe", "effect": "tidal_surge", "every": 13, "range": 24, "warn": 2.2, "shape": "line", "width": 6, "message": "swallows, and the hall begins to pour towards it!"},
        {"type": "stage", "below": 0.7, "name": "Lights Out", "message": "One by one, the lamps go out. One of them was never a lamp."},
        {"type": "aoe", "effect": "false_lamps", "every": 17, "from": 0.7, "range": 4.5, "warn": 2.2, "spots": 4, "message": "sets its little lights adrift!"},
        {"type": "stage", "below": 0.35, "name": "The Whole Mouth", "message": "opens the rest of its mouth."},
        {"type": "aoe", "effect": "tidal_crash", "every": 21, "from": 0.35, "range": 14, "warn": 2.8, "shape": "cone", "width": 100, "message": "breathes out, and here comes the sea!"},
        {"type": "enrage", "below": 0.35, "value": 20}]),
    "old_slagworks": ("last_of_the_stokers", "The Last of the Stokers", "giant", "pf_ashen_troll", 1.7, [
        {"type": "aoe", "effect": "ground_slam", "every": 13, "range": 8, "center": "self", "warn": 2.6, "message": "brings the great shovel down!"},
        {"type": "stage", "below": 0.7, "name": "Open the Doors", "message": "Too cold in here. Always too cold. Open the doors!"},
        {"type": "aoe", "effect": "open_furnace", "every": 17, "from": 0.7, "range": 15, "warn": 2.6, "shape": "cone", "width": 70, "message": "kicks a furnace door wide!"},
        {"type": "stage", "below": 0.35, "name": "White Heat", "message": "Now it is warm. Now we can work!"},
        {"type": "aoe", "effect": "cinder_rain", "every": 21, "from": 0.35, "range": 4.5, "warn": 2.4, "spots": 5, "message": "heaves a shovelful of fire at the roof!"},
        {"type": "enrage", "below": 0.35, "value": 20}]),
    "hungry_roots": ("the_thousandth_leg", "The Thousandth Leg", "spider", "pf_centipede", 2.2, [
        {"type": "aoe", "effect": "venom_spray", "every": 13, "range": 14, "warn": 2.4, "shape": "cone", "width": 70, "message": "rears up, dripping!"},
        {"type": "stage", "below": 0.7, "name": "All the Others", "message": "You had counted the legs you could see."},
        {"type": "aoe", "effect": "hundred_legs", "every": 17, "from": 0.7, "range": 24, "warn": 2.2, "shape": "line", "width": 6, "charge": True, "message": "pours itself forward!"},
        {"type": "stage", "below": 0.35, "name": "Coil", "message": "winds itself round the room. All of the room."},
        {"type": "aoe", "effect": "thrashing_tail", "every": 21, "from": 0.35, "range": 16, "center": "self", "warn": 3.0, "shape": "ring", "width": 5, "message": "draws the coil tight!"},
        {"type": "enrage", "below": 0.35, "value": 20}]),
    "whispering_chapel": ("bishop_of_nothing", "The Bishop of Nothing", "cultist", "pf_staff_acolyte", 1.7, [
        {"type": "aoe", "effect": "ashen_litany", "every": 13, "range": 20, "warn": 2.4, "shape": "line", "width": 5, "arms": 2, "message": "Let us not pray."},
        {"type": "stage", "below": 0.7, "name": "The Collection", "message": "And now the plate goes round. Give generously!"},
        {"type": "aoe", "effect": "blank_blessing", "every": 17, "from": 0.7, "range": 4.5, "warn": 2.2, "spots": 4, "message": "Be nothing, my children. Be nothing!"},
        {"type": "stage", "below": 0.35, "name": "The Point", "message": "And so we come, at last, to the point."},
        {"type": "aoe", "effect": "swinging_censer", "every": 21, "from": 0.35, "range": 16, "center": "self", "warn": 3.0, "shape": "ring", "width": 5, "message": "lifts both arms, and the whole chapel leans in!"},
        {"type": "enrage", "below": 0.35, "value": 20}]),
    "beast_pits": ("the_crowds_favourite", "The Crowd's Favourite", "snake", "pf_crocodile", 2.4, [
        {"type": "aoe", "effect": "thrashing_tail", "every": 13, "range": 8, "center": "self", "warn": 2.6, "message": "drags its tail back through the sand!"},
        {"type": "stage", "below": 0.7, "name": "Play to the Stands", "message": "turns its head to the empty stands, and waits for the cheer."},
        {"type": "aoe", "effect": "victory_lap", "every": 17, "from": 0.7, "range": 24, "warn": 2.2, "shape": "line", "width": 6, "charge": True, "message": "opens wide, and comes!"},
        {"type": "stage", "below": 0.35, "name": "No Survivors", "message": "It knows how this ends. It has always ended the same way."},
        {"type": "aoe", "effect": "bone_gnash", "every": 21, "from": 0.35, "range": 12, "warn": 2.6, "shape": "cone", "width": 120, "message": "begins to roll!"},
        {"type": "enrage", "below": 0.35, "value": 20}]),
    "black_stockade": ("the_king_he_waits_for", "The King He Waits For", "knight", "pf_dark_knight", 1.8, [
        {"type": "aoe", "effect": "sweeping_blade", "every": 13, "range": 11, "warn": 2.6, "shape": "cone", "width": 110, "message": "Kneel."},
        {"type": "stage", "below": 0.7, "name": "Audience", "message": "You may approach. You will not leave."},
        {"type": "aoe", "effect": "royal_decree", "every": 17, "from": 0.7, "range": 22, "warn": 2.4, "shape": "line", "width": 4, "arms": 4, "message": "By my hand, and in my name!"},
        {"type": "stage", "below": 0.35, "name": "Abdication", "message": "Then there shall be no king, and no gate, and nobody to keep it!"},
        {"type": "aoe", "effect": "obsidian_shatter", "every": 21, "from": 0.35, "range": 16, "center": "self", "warn": 3.0, "shape": "ring", "width": 5, "message": "takes off the crown, and breaks it!"},
        {"type": "enrage", "below": 0.35, "value": 20}]),
    "red_muster": ("warlord_morgha", "Warlord Morgha Last-Banner", "orc", "eb_orc_warlord", 1.35, [
        {"type": "aoe", "effect": "ground_slam", "every": 13, "range": 8, "center": "self", "warn": 2.6, "message": "Is this the war? Is it here at last?"},
        {"type": "stage", "below": 0.7, "name": "Sound the Drums", "message": "Sound the drums! They have come, they have come!"},
        {"type": "aoe", "effect": "war_drums", "every": 17, "from": 0.7, "range": 16, "center": "self", "warn": 3.0, "shape": "ring", "width": 5, "message": "beats her axe on her shield, and the floor beats back!"},
        {"type": "stage", "below": 0.35, "name": "The Last Banner", "message": "Then this is how it ends. Good. GOOD!"},
        {"type": "aoe", "effect": "red_volley", "every": 21, "from": 0.35, "range": 4.5, "warn": 2.2, "spots": 5, "message": "raises the banner, and every bow in the dark answers!"},
        {"type": "enrage", "below": 0.35, "value": 20}]),
}
# The levels a keeper is made for; a floor takes the nearest, and moves it to its own.
KEEPER_LEVELS = [8, 20, 32, 44, 56]
KEEPER_SIZE = (3.2, 1.2)  # times its family's health and damage, for one player (emberfall-balance-sim --delve)
ELDER_SIZE = (4.2, 1.15)

# ---------------------------------------------------------------- what they pay

# tier -> (item id, name, description, from which level of a floor, its worth to a merchant, the level of the gear)
TALLIES = {
    "slate": ("delve_tally_slate", "Slate Tally", "A chip of slate with a notch cut in it: one floor, seen to. The wardens keep the other half.", 1, 30, 10),
    "copper": ("delve_tally_copper", "Copper Tally", "A strip of copper with a notch cut in it: one floor, seen to. The wardens keep the other half.", 20, 120, 26),
    "silver": ("delve_tally_silver", "Silver Tally", "A strip of silver with a notch cut in it: one floor, seen to. The wardens keep the other half.", 35, 300, 38),
    "black": ("delve_tally_black", "Black Tally", "A strip of something that is not metal, and was not cut by anybody. The wardens do not want the other half.", 50, 700, 52),
}
TALLY_PRICE = 12

# tier -> (slot, mystic item, martial item) three times; each item (id, name, description).
DELVE_GEAR = {
    "slate": [
        ("shoulders", ("delve_cobweb_mantle", "Cobweb Mantle", "Warmer than it looks, and it looks like cobwebs."),
         ("delve_prop_shouldered_yoke", "Prop-Shouldered Yoke", "Cut from a pit prop. You will not mind a low ceiling again.")),
        ("finger", ("delve_candle_end_ring", "Candle-End Ring", "It smells of tallow, and is always a little warm."),
         ("delve_nail_ring", "Bent-Nail Ring", "The nail came out of somebody else's coffin.")),
        ("neck", ("delve_string_of_teeth", "String of Small Teeth", "None of them are yours. Count again tomorrow."),
         ("delve_plumb_line", "Plumb-Line Pendant", "It always points down. That is the idea."))],
    "copper": [
        ("shoulders", ("delve_damp_silk_mantle", "Damp Silk Mantle", "From a chest that had been under water since before the water."),
         ("delve_shoring_pauldrons", "Shoring Pauldrons", "Made to hold up a tunnel. You are lighter than a tunnel.")),
        ("finger", ("delve_drowned_signet", "Drowned Signet", "The crest is worn off. The ring remembers whose it was."),
         ("delve_shackle_ring", "Shackle Ring", "One link, filed through at both ends.")),
        ("neck", ("delve_whistle_of_reeds", "Whistle Nobody Hears", "Blow it, and something a floor below you stops walking."),
         ("delve_gate_key", "Key to No Gate", "Heavy enough to be a comfort."))],
    "silver": [
        ("shoulders", ("delve_choirless_stole", "Choirless Stole", "Sewn with notes for a hymn that has no words left."),
         ("delve_ram_shoulders", "Pit-Ram Shoulders", "The horns are stubs. The dents in the pit wall are not.")),
        ("finger", ("delve_ring_of_the_low_stair", "Ring of the Low Stair", "Turn it, and you know how many steps are left."),
         ("delve_foremans_band", "Foreman's Band", "It is stamped with a shift number, and the shift is not over.")),
        ("neck", ("delve_lamp_glass", "Lamp-Glass Pendant", "There is a flame in it. There is no oil."),
         ("delve_warders_gorget", "Warder's Gorget", "Notched in front, where the first blow always lands."))],
    "black": [
        ("shoulders", ("delve_mantle_of_the_under_dark", "Mantle of the Under-Dark", "It is not black. It is what is behind black."),
         ("delve_castellans_shoulders", "Castellan's Shoulders", "Polished every day for three hundred years, for an inspection.")),
        ("finger", ("delve_ring_without_bottom", "Ring Without a Bottom", "Drop something through it, and listen."),
         ("delve_taproot_band", "Taproot Band", "It has grown to fit the finger. It has begun to grow a second.")),
        ("neck", ("delve_unlit_star", "Unlit Star", "It fell the other way."),
         ("delve_deepest_stone", "The Deepest Stone", "Whoever brought it up went back down to look for the next one."))],
}

# Phase 76: what lies in the hoards behind the elder keepers, by the tier of the floor: found nowhere else, and a little
# better than what tallies buy. As DELVE_GEAR.
HOARD_GEAR = {
    "slate": [
        ("face", ("hoard_veil_of_settled_dust", "Veil of Settled Dust", "Breathe out slowly, and it stays where it is."),
         ("hoard_gravediggers_muffler", "Gravedigger's Muffler", "It keeps out the smell. It has had practice.")),
        ("ear", ("hoard_drip_stone", "Drip-Stone Earring", "One drop falls from it every hour, and never lands."),
         ("hoard_rivet_stud", "Rivet Stud", "It held a door shut once. Now it holds an ear.")),
        ("wrist", ("hoard_knotted_shadow", "Knotted Shadow", "Somebody tied a shadow in a bow, and could not undo it."),
         ("hoard_bonewrights_splint", "Bonewright's Splint", "For an arm of any size, from anybody.")),
        ("back", ("hoard_dust_sheet", "Shawl of Dust Sheets", "It covered something for a hundred years. Do not ask what."),
         ("hoard_tunnellers_oilcloth", "Tunneller's Oilcloth", "Waterproof, dustproof, and very nearly toothproof."))],
    "copper": [
        ("face", ("hoard_drowned_brides_veil", "Drowned Bride's Veil", "It floats a little, even in dry air."),
         ("hoard_stokers_mask", "Stoker's Mask", "The eyeholes are still warm.")),
        ("ear", ("hoard_humming_shell", "Shell That Hums", "It is not the sea you hear. It is somebody remembering the sea."),
         ("hoard_tusk_plug", "Tusk Plug", "Cut from the losing side.")),
        ("wrist", ("hoard_lamplighters_cuff", "Lamplighter's Cuff", "Singed all along one side, and proud of it."),
         ("hoard_anchor_link", "Link of the Anchor Chain", "It is one link. The ship went down all the same.")),
        ("back", ("hoard_shawl_of_still_water", "Shawl of Still Water", "Throw a pebble at it. Watch the rings."),
         ("hoard_ashtusk_raiding_cloak", "Ashtusk Raiding Cloak", "Red, so that it need not be washed."))],
    "silver": [
        ("face", ("hoard_veil_of_the_last_sermon", "Veil of the Last Sermon", "Words you never learned come to your lips, and go away again."),
         ("hoard_pit_fighters_visor", "Pit-Fighter's Visor", "The crowd never saw who was behind it. The crowd never asked.")),
        ("ear", ("hoard_whisper_cuff", "Cuff of Whispers", "It repeats what was said in the next room, a day late."),
         ("hoard_beasts_ear_ring", "Ring From the Beast's Ear", "Its number is stamped inside. It was the last number.")),
        ("wrist", ("hoard_rosary_of_small_doubts", "Rosary of Small Doubts", "One bead for each. You are fairly sure that you have counted them."),
         ("hoard_broken_manacle", "Broken Manacle", "Broken from the inside.")),
        ("back", ("hoard_nobodys_vestment", "Vestment of Nobody's Saint", "The halo is stitched on. The rest is blank."),
         ("hoard_muster_cloak", "Cloak of the Red Muster", "It is on the roll. So, now, are you."))],
    "black": [
        ("face", ("hoard_face_underneath", "The Face Underneath", "It fits everybody. That is what is wrong with it."),
         ("hoard_mask_of_the_waited_king", "Mask of the Waited-For King", "It looks patient. It is not patient.")),
        ("ear", ("hoard_echo_without_a_voice", "Echo Without a Voice", "It answers before you have said anything."),
         ("hoard_splinter_of_the_first_door", "Splinter of the First Door", "Somewhere, a door does not quite close.")),
        ("wrist", ("hoard_thread_from_the_bottom", "Thread From the Bottom", "Pull on it, and a long way down something pulls back."),
         ("hoard_kings_shackle", "The King's Own Shackle", "He put it on himself, and gave the key away.")),
        ("back", ("hoard_cut_of_the_dark", "Shawl Cut From the Dark", "There is a hole in the dark now, exactly this shape."),
         ("hoard_last_banner", "The Last Banner", "Nobody is left to carry it but you."))],
}

# ---------------------------------------------------------------- who opens the ways, in each city, by the road from the waystone

WARDENS = {
    "emberhold": ("Delve-Warden Corvane Ash", -6.5, 34.5, "E",
                  "There are stairs under this city that were not there last week. I open them, and I count who comes back up. How far down do you want to go?"),
    "thornwood": ("Delve-Warden Nerys Underbough", -6.5, 38.5, "E",
                  "Everybody looks up, in the wood. I look after the other direction. It is different every time, and it is never empty."),
    "cragmouth": ("Delve-Warden Hod Lowbeam", -6.5, 33.5, "E",
                  "We dug too deep, they say. Nonsense. We have hardly started! Pick a hole. Mind your head. Bring something back."),
}


def keepers() -> list[tuple]:
    """(mob id, keeper, level) of each made."""
    return [(f"{p[9][0]}_{lvl}", p[9], lvl) for p in PLACES for lvl in KEEPER_LEVELS]


def elders() -> list[tuple]:
    """Phase 76: likewise."""
    return [(f"{ELDERS[p[0]][0]}_{lvl}", ELDERS[p[0]], lvl) for p in PLACES for lvl in KEEPER_LEVELS]


def wards() -> list[tuple[str, int]]:
    return [(f"{WARD[0]}_{lvl}", lvl) for lvl in KEEPER_LEVELS]
