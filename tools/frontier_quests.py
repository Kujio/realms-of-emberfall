#!/usr/bin/env python3
"""Phase 59: the frontier (levels 20-60): the quests of the outposts, their bounty boards, and what bounty seals
buy. Data only; tools/gen_quests.py turns it into content/quests.json and the quest givers in content/npcs.json,
and tools/gen_items.py makes the items.

A step is (kind, zone, arg, count, journal text):
  kill    arg = mob families (every mob of theirs that spawns in the zone) and/or mob ids
  gather  arg = (quest item, families and/or mob ids that drop it, chance)
  collect arg = trade loot
  talk    arg = (npc, what they say); zone and count are unused
"""
from __future__ import annotations

# ------------------------------------------------------------------------------------------- items

FRONTIER_ITEMS = [
    ("stolen_payroll", "Stolen Payroll", "A pouch of road-wardens' wages, the wax seal broken and the count short."),
    ("foreman_orders", "The Foreman's Orders", "Orders burned into a strip of hide. Whoever wrote them could barely spell and did not need to."),
    ("road_report", "Road-Captain's Report", "Imke Stroud's account of the Redrock road, for the outriders on the steppe."),
    ("hollow_heartwood", "Hollow Heartwood", "The core of a Hollowpine treant. It should be solid. Something has eaten it out."),
    ("forester_note", "Forester's Note", "A note from Forester Dagny, folded round a dead pine needle."),
    ("bog_light", "Captured Bog-Light", "A pale light in a stoppered jar. It leans toward whoever is most lost."),
    ("drowned_prayer", "Drowned Prayer Beads", "Prayer beads of the monks of Hollowmere, worn smooth and still wet."),
    ("bogwarden_report", "Bogwarden's Report", "Hesper Lune's report on the abbey under the bog. The ink has run, but not enough."),
    ("outrider_letter", "Outriders' Letter", "A letter of introduction in Outrider Vashti's square hand."),
    ("outrider_orders", "Outriders' Orders", "Orders for the scout in the Cinderspire, in Outrider Vashti's square hand."),
    ("frozen_journal", "Frozen Journal Page", "A page from a lost expedition's journal, stiff with ice."),
    ("giant_rune", "Giant's Rune-Stone", "A stone the size of a loaf, cut with a frost giant's rune."),
    ("root_sample", "Pale Root Cutting", "A cutting from the Gloomroot. It has not stopped growing."),
    ("pathfinder_map", "Pathfinder's Map", "Torvald Rime's map of the high pass, with three of the bridges crossed out."),
    ("obsidian_glyph", "Obsidian Glyph", "A sliver of black glass with one burning letter in it."),
    ("drake_ember", "Drake's Ember", "The last coal from a cinder drake's throat, still red."),
    ("ashscout_report", "Ashscout's Report", "Merrin Coil's report on the cult's fires, a little singed."),
    ("vigil_candle", "Vigil Candle", "A candle the deathless burn for the living. The name scratched in it is yours."),
    ("ashwarden_summons", "Ashwarden's Summons", "A summons for the Stormwatch, under Ashwarden Kell's seal."),
    ("charged_feather", "Storm-charged Feather", "A thunderhawk's feather. It stands your hair on end from a yard away."),
    ("thunder_core", "Thunder Core", "The heart of a storm golem, ticking like a clock before a storm."),
    ("shed_scale", "Emberwyrm's Shed Scale", "A shed scale as broad as a shield, stolen by her children to line their nests."),
]

# Bounty seals: what the boards pay, and take back for the gear below. tier -> (item id, name, description).
SEALS = {
    "copper": ("bounty_seal_copper", "Copper Bounty Seal", "Paid by the bounty boards of the Redrock, Hollowpine and the Gloomfen. Their clerks take them back for something better."),
    "silver": ("bounty_seal_silver", "Silver Bounty Seal", "Paid by the bounty boards of the steppe, the Frostveil and the Cinderspire. Their clerks take them back for something better."),
    "gold": ("bounty_seal_gold", "Gold Bounty Seal", "Paid by the bounty boards of the Ashen Reach and the Stormcrown. Their clerks take them back for something better."),
}
SEAL_LEVEL = {"copper": 24, "silver": 36, "gold": 50}  # the level of the gear each buys
SEAL_PRICE = 8
# Phase 63: keepsakes, for a companion who is a friend. tier -> three of (item id, name, what it adds, description).
KEEPSAKE_PRICE = 12
KEEPSAKES = {
    "copper": [("keepsake_wardens_button", "Warden's Brass Button", {"hp": 0.06}, "Off a coat that turned a blade. The coat was past saving; its owner was not."),
               ("keepsake_whetstone_charm", "Whetstone Charm", {"damage": 0.06}, "A sliver of good whetstone on a cord, worn smooth by a thumb."),
               ("keepsake_willow_whistle", "Willow Whistle", {"heal": 0.06}, "It plays one note. Hurts seem smaller while it lasts.")],
    "silver": [("keepsake_riders_buckle", "Outrider's Buckle", {"hp": 0.09}, "It has held through three falls and one stampede."),
               ("keepsake_hawk_feather", "Banded Hawk Feather", {"damage": 0.09}, "The hawk missed once in its life, and dropped this for shame."),
               ("keepsake_frost_lily", "Pressed Frost Lily", {"heal": 0.09}, "It flowers under snow. Pressed flat, it is still a little cold.")],
    "gold": [("keepsake_vigil_medal", "Medal of the Long Vigil", {"hp": 0.12}, "Struck for those who held the Stormwatch road. Few were left to wear one."),
             ("keepsake_stormglass_bead", "Bead of Stormglass", {"damage": 0.12}, "Hold it to your ear and there is thunder, a long way off."),
             ("keepsake_dawn_candle", "Stub of a Dawn Candle", {"heal": 0.12}, "Lit once, on the worst night of somebody's life. It got them to morning.")],
}

# The gear: board -> (slot, mystic item, martial item) twice; each item (id, name, description).
BOUNTY_GEAR = {
    "redrock": [
        ("back", ("bounty_red_dust_shawl", "Red Dust Shawl", "Dyed by the badlands, whatever colour it was before."),
         ("bounty_roadwardens_duster", "Roadwarden's Duster", "A long coat for a long road, patched where the arrows went in.")),
        ("finger", ("bounty_sunbaked_ring", "Sunbaked Ring", "Red clay fired in a golem's own heat."),
         ("bounty_outlaws_band", "Outlaw's Brass Band", "The last owner has no more use for it."))],
    "hollowpine": [
        ("neck", ("bounty_heartwood_pendant", "Heartwood Pendant", "A chip of sound heartwood, from the last tree that had any."),
         ("bounty_wolftooth_torc", "Wolf-Tooth Torc", "One tooth for each wolf. There are a good many.")),
        ("face", ("bounty_pineshadow_veil", "Pine-Shadow Veil", "Green so dark that it passes for night."),
         ("bounty_hollowbark_mask", "Hollow Bark Mask", "Carved from a treant's cheek. It keeps the expression."))],
    "gloomfen": [
        ("ear", ("bounty_boglight_earring", "Bog-Light Earring", "A drop of pale fire that never leads its wearer astray."),
         ("bounty_leechiron_stud", "Leech-Iron Stud", "Black bog iron, cold and faintly hungry.")),
        ("back", ("bounty_mistwoven_shawl", "Mistwoven Shawl", "Spun on a night when the fog was thick enough to card."),
         ("bounty_peatblack_cloak", "Peat-Black Cloak", "Cured in the bog for a hundred years, by accident."))],
    "steppe": [
        ("face", ("bounty_windseers_veil", "Windseer's Veil", "The outriders' seers wear them to hear the grass better."),
         ("bounty_dust_mask", "Outrider's Dust Mask", "Keeps out the dust, the cold and most questions.")),
        ("finger", ("bounty_horizon_ring", "Ring of Long Horizons", "Look through it and the far hills come a little closer."),
         ("bounty_barrowiron_band", "Barrow-Iron Band", "Iron from a barrow knight's gauntlet, beaten thin."))],
    "frostveil": [
        ("neck", ("bounty_frozentear_pendant", "Frozen Tear Pendant", "A wraith wept once. This is what was left."),
         ("bounty_giantbone_torc", "Giantbone Torc", "A finger-ring, before you had it.")),
        ("back", ("bounty_snowlight_shawl", "Snowlight Shawl", "It holds the last light of the short day."),
         ("bounty_worgpelt_cloak", "Worg-Pelt Cloak", "Warm, heavy, and other wolves give it room."))],
    "cinderspire": [
        ("ear", ("bounty_emberglass_earring", "Ember-Glass Earring", "Black glass with a spark that never quite goes out."),
         ("bounty_slagdrop_stud", "Slagdrop Stud", "It was molten when it landed there. You do get used to it.")),
        ("finger", ("bounty_bankedfire_ring", "Ring of Banked Fire", "Warm as a hearth at midnight."),
         ("bounty_scorched_band", "Scorched Band", "Taken off a zealot who had stopped feeling the heat."))],
    "ashen": [
        ("face", ("bounty_vigil_veil", "Vigil-Keeper's Veil", "The deathless wear them so as not to see who they were."),
         ("bounty_deathless_mask", "Deathless Mask", "It has outlived four faces.")),
        ("neck", ("bounty_quietash_pendant", "Pendant of Quiet Ash", "Ash from the day the fire fell, sealed in crystal."),
         ("bounty_trollbreaker_torc", "Trollbreaker Torc", "Bent straight by a troll, and bent back by whoever killed it."))],
    "stormcrown": [
        ("back", ("bounty_highwind_shawl", "Shawl of the High Wind", "It moves when nothing else does."),
         ("bounty_thunderhawk_cloak", "Thunderhawk Cloak", "Feathers that still answer the thunder.")),
        ("ear", ("bounty_stormglass_earring", "Stormglass Earring", "Glass made where lightning struck the peak."),
         ("bounty_lightning_stud", "Lightning-Forged Stud", "Hammered between one flash and the next."))],
}

# ------------------------------------------------------------------------------------------- givers

# (id, name, zone, x, z, yaw, faction, greeting), as gen_quests.GIVERS. They stand by the outposts' fires.
FRONTIER_GIVERS = [
    ("roadcaptain_imke", "Road-Captain Imke Stroud", "redrock_badlands", 8.0, 8.0, 3.1, "",
     "One road, four gangs and an ogre behind every rock. If you can swing that thing, I can use you."),
    ("forester_dagny", "Forester Dagny Thorne", "hollowpine_forest", -42.0, 8.0, 3.1, "",
     "Hush a moment. Hear that? No birds. There have been no birds here since spring."),
    ("bogwarden_hesper", "Bogwarden Hesper Lune", "gloomfen_bog", 8.0, 8.0, 3.1, "",
     "Step where I step, and if a light asks you to follow it, do not. What brings you to the Gloomfen?"),
    ("pathfinder_torvald", "Pathfinder Torvald Rime", "frostveil_tundra", 8.0, 8.0, 3.1, "",
     "Come in to the fire. We lost six people to this tundra last winter, and I mean to know why."),
    ("ashscout_merrin", "Ashscout Merrin Coil", "cinderspire_wastes", 8.0, 8.0, 3.1, "",
     "Mind the glass, it cuts through boots. The cult is building something out here. I count more fires every night."),
    ("stormwatcher_alaric", "Stormwatcher Alaric Venn", "stormcrown_peaks", 8.0, 8.0, 3.1, "",
     "You climbed all this way? Good. The weak ones turn back at the second bridge."),
]
# The bounty boards: board -> (npc id, clerk's name, zone, x, z, seal tier, greeting).
BOARDS = {
    "redrock": ("bounty_redrock", "Bounty Clerk Tobin Marsh", "redrock_badlands", -8.0, 8.0, "copper",
                "Bounties, freshly posted. One of each a day, paid in coin and copper seals. Bring the seals back to me and I will open the chest."),
    "hollowpine": ("bounty_hollowpine", "Bounty Clerk Wilmot Reed", "hollowpine_forest", -58.0, 8.0, "copper",
                   "Names on the board, coin in the box. I pay copper seals too, and I take them back for better things."),
    "gloomfen": ("bounty_gloomfen", "Bounty Clerk Agna Pell", "gloomfen_bog", -8.0, 8.0, "copper",
                 "Read the board while the ink holds. Everything runs out here. Coin and copper seals for any of it, once a day."),
    "steppe": ("bounty_steppe", "Bounty Clerk Rurik Vale", "shattered_steppe", -8.0, 8.0, "silver",
               "The outriders post them, I pay them. Silver seals on the steppe, friend. Save a few and see what I have put by."),
    "frostveil": ("bounty_frostveil", "Bounty Clerk Linnea Sorn", "frostveil_tundra", -8.0, 8.0, "silver",
                  "My fingers are too cold for long speeches. Bounties there, silver seals here, warm things in the chest."),
    "cinderspire": ("bounty_cinderspire", "Bounty Clerk Dov Sear", "cinderspire_wastes", -8.0, 8.0, "silver",
                    "I nail them up and they catch fire. Read quickly. I pay in coin and silver seals."),
    "ashen": ("bounty_ashen", "Bounty Clerk Mathilde Grey", "ashen_reach", -208.0, 158.0, "gold",
              "Gold seals for the Reach. Nobody comes out here for copper. Show me a few and I will show you the good chest."),
    "stormcrown": ("bounty_stormcrown", "Bounty Clerk Sunniva Crag", "stormcrown_peaks", -8.0, 8.0, "gold",
                   "Hold on to the paper, the wind takes them. Coin and gold seals, once a day each. The big ones want a raid."),
}
# What these givers say on accepting, and while a quest is unfinished: npc id -> (accepted, progress).
GIVER_WORDS = {
    "roadcaptain_imke": ("Good. Keep off the skyline, and drink before you are thirsty.", "Still at it? The road will wait. It has waited for me eleven years."),
    "forester_dagny": ("Go quietly. The trees are listening, and I do not mean that kindly.", "Not done yet? Then neither is whatever is killing my forest."),
    "bogwarden_hesper": ("Boots tied, lantern low. Come back dry if you can.", "Not yet? The bog is patient. Be more so."),
    "pathfinder_torvald": ("Keep moving, and do not sit down in the snow. Not for any reason.", "The tundra does not give things up easily. Go again."),
    "ashscout_merrin": ("Breathe through your sleeve. And count the fires, if you get the chance.", "Not finished? They are still building, you know."),
    "stormwatcher_alaric": ("Clip your line at the ledges. The wind has opinions up here.", "Not yet. Nor would I be, at your age. Try again."),
    "outrider_vashti": ("Ride well. Or walk well, if you must.", "The steppe is wide. Take the time it needs."),
    "ashwarden_kell": ("Then go, and let the ash settle behind you.", "It is not done. I would have heard."),
}

# ------------------------------------------------------------------------------------------- quests


def armor(tier: int, slot: str) -> list[str]:
    """A choice of one piece in each kind of armor, so every class finds something of its own."""
    return [f"{kind}_t{tier}_{slot}" for kind in ("cloth", "leather", "chain", "plate")]


def jewel(tier: int, slot: str) -> list[str]:
    return [f"mystic_{slot}_t{tier}", f"martial_{slot}_t{tier}"]


FRONTIER: list[dict] = []


def q(qid, name, giver, level, zone, steps, offer, done, xp=0.35, prereqs=(), choices=(), items=(), faction=None):
    FRONTIER.append(dict(id=qid, name=name, giver=giver, level=level, zone=zone, steps=steps, offer=offer, done=done, xp=xp,
                         prereqs=list(prereqs), choices=list(choices), items=list(items), faction=faction or {}))


def letter(qid, name, giver, level, zone, item, to, text, offer, say, prereqs=()):
    """A letter to carry to the next outpost along."""
    FRONTIER.append(dict(id=qid, name=name, giver=giver, level=level, zone=zone, letter=(item, to, text, say), offer=offer, done=say, xp=0.2,
                         prereqs=list(prereqs), choices=[], items=[], faction={}))


# The Redrock Badlands (18-26) and the Cinderdeep Mines.
q("redrock_outlaws", "Four Gangs, One Road", "roadcaptain_imke", 20, "redrock_badlands",
  [("kill", "redrock_badlands", ["brigand", "archer"], 8, "Slay 8 outlaws and their archers in the Redrock Badlands")],
  "Every gang between the shore and the steppe camps on my road. They cannot all be hanged, but eight would be a start.",
  "Eight. I will have the fires stamped out before the next lot move in.")
q("redrock_skins", "Water and Hide", "roadcaptain_imke", 21, "redrock_badlands",
  [("collect", "redrock_badlands", "snake_skin", 4, "Collect 4 snake skins (dune asps carry them)")],
  "Clay jars crack in this heat. Asp skin does not. Four good skins, and my wardens can carry water past the second mesa.",
  "Supple, and hardly bitten. These will save a life or two.")
q("redrock_payroll", "The Wardens' Wages", "roadcaptain_imke", 22, "redrock_badlands",
  [("gather", "redrock_badlands", ("stolen_payroll", ["brigand", "archer"], 0.35), 5, "Recover 5 pouches of stolen payroll from the outlaws")],
  "They took the payroll wagon. Six months' wages, in little pouches, split between every thief in the badlands. Get me five back, or I will have no wardens left.",
  "Light, all of them, but it will do. Pick one of these: the wardens put them by for whoever got their wages back.",
  prereqs=["redrock_outlaws"], choices=jewel(4, "finger"))
q("redrock_golems", "Hearts of Clay", "roadcaptain_imke", 23, "redrock_badlands",
  [("collect", "redrock_badlands", "golem_core", 3, "Collect 3 golem cores (clay golems carry them)")],
  "Nobody made the clay golems. The hills just started standing up. Bring me three of their cores; there is a scholar in Emberhold who will not believe me otherwise.",
  "Still warm. Wenlow is going to choke on his tea.")
q("redrock_minegate", "The Road to the Mines", "roadcaptain_imke", 25, "redrock_badlands",
  [("kill", "redrock_badlands", ["giant"], 6, "Slay 6 ogres in the Redrock Badlands"),
   ("kill", "cinderdeep_mines", ["giant", "beetle", "imp"], 8, "Clear 8 of the mine's creatures in the Cinderdeep Mines")],
  "The outlaws sell what they steal, and the ogres buy. It all goes down the Cinderdeep Mines, in the far corner past the mesas. "
  "Clear the ogres off the approach, then go in and make some room.",
  "You came out again. That puts you ahead of the last three I sent.", xp=0.6, prereqs=["redrock_payroll"])
q("redrock_orders", "Whoever Holds the Whip", "roadcaptain_imke", 26, "cinderdeep_mines",
  [("gather", "cinderdeep_mines", ("foreman_orders", ["the_tunnel_queen", "slagjaw"], 1.0), 1, "Take the Foreman's orders from Slagjaw or the Tunnel Queen")],
  "Someone gives the orders down there. Slagjaw carries them, and the thing they call the Tunnel Queen sits on whatever he drops. Neither is always about. Bring me the orders.",
  "\"Dig north. Keep digging.\" North is the steppe... The Foreman answers to somebody. Take your pick of the armory; you have earned it.",
  xp=0.6, prereqs=["redrock_minegate"], choices=armor(4, "legs"))
letter("redrock_report", "Word for the Outriders", "roadcaptain_imke", 27, "shattered_steppe", "road_report", "outrider_vashti",
       "Carry Imke's report to Outrider Vashti on the Shattered Steppe",
       "The mines dig north, toward the steppe. Vashti's outriders camp in the middle of it. Take her my report, and stay on the road.",
       "Imke's hand. She writes the way she fights. So the mines are digging toward us... Rest your feet, then let us talk about work.",
       prereqs=["redrock_orders"])

# Hollowpine Forest (20-30) and, over the shore, the Sunken Bastion.
q("hollowpine_packs", "No Birds Since Spring", "forester_dagny", 22, "hollowpine_forest",
  [("kill", "hollowpine_forest", ["wolf", "spider"], 8, "Slay 8 wolves and spiders in Hollowpine Forest")],
  "The wolves hunt nearer the fire each night, and the spiders have the south paths. Something is pushing them. Thin them, eight or so, while I find out what.",
  "That will let us sleep. It will not bring back the birds.")
q("hollowpine_silk", "Rope of the Weavers", "forester_dagny", 22, "hollowpine_forest",
  [("collect", "hollowpine_forest", "spider_silk", 5, "Collect 5 bundles of spider silk")],
  "I mean to climb one of the old pines and look down inside it. For that I want rope that will not break. Five bundles of weaver silk.",
  "Stronger than hemp. Hold the end for me. No, the other end.")
q("hollowpine_ogres", "Uninvited Guests", "forester_dagny", 24, "hollowpine_forest",
  [("kill", "hollowpine_forest", ["giant", "mirefolk"], 5, "Drive off 5 ogres and mirefolk in Hollowpine Forest")],
  "Ogres at the crossing, mirefolk in the south-east. Neither has any business under pine trees. Five of them, whichever you meet.",
  "Good. They were burning green wood. It was making me angry.")
q("hollowpine_captain", "The Captain Who Stayed", "forester_dagny", 24, "sunken_bastion",
  [("kill", "sunken_bastion", ["captain_saltgrave"], 1, "Slay Captain Saltgrave in the Sunken Bastion")],
  "My grandfather sailed under Captain Saltgrave. The Bastion sank, and he is down there still, calling the roll. He comes and goes. "
  "The fort is in the east of the Duskmere. Let the roll be finished.",
  "Then grandfather can stop answering. Thank you.", xp=0.5, choices=jewel(4, "ear"))
q("hollowpine_heartwood", "Eaten From Within", "forester_dagny", 26, "hollowpine_forest",
  [("gather", "hollowpine_forest", ("hollow_heartwood", ["treant"], 0.35), 4, "Cut 4 pieces of hollow heartwood from the treants")],
  "I climbed. The pine was empty, top to bottom, like a chimney. The treants are the same, I think, and it hurts them. "
  "Bring me four pieces of their heartwood and I will know.",
  "Hollow. All of it, and gnawed from the root end. This is no blight. Something under the ground is eating. Here, wear one of these.",
  xp=0.4, prereqs=["hollowpine_packs"], choices=jewel(4, "neck"))
q("hollowpine_elders", "What the Heartwood Knows", "forester_dagny", 28, "hollowpine_forest",
  [("kill", "hollowpine_forest", ["treant"], 8, "Give 8 suffering treants their rest in Hollowpine Forest"),
   ("talk", "thornwood", ("elder_mirrin", "Eaten from the root, you say? The Heartwood dreams of pale roots, far to the north, under ice. Tell Dagny it is not her forest's fault."), 1,
    "Ask Elder Mirrin in Thornwood what the Heartwood knows")],
  "The worst of them are past help. Give them rest, eight of them, quickly. Then go to Elder Mirrin in Thornwood and ask what the Heartwood knows of this.",
  "Pale roots, under ice. So it comes from the north. At least it has a name, or will have. Choose something from my stores, and thank you.",
  xp=0.6, prereqs=["hollowpine_heartwood"], choices=armor(4, "head"))
letter("hollowpine_note", "A Dead Pine Needle", "forester_dagny", 25, "gloomfen_bog", "forester_note", "bogwarden_hesper",
       "Carry Dagny's note to Bogwarden Hesper in the Gloomfen Bog",
       "North of here the pines give out and the Gloomfen begins. Hesper keeps the only dry camp in it. Give her this, and ask if her trees are hollow too.",
       "Dagny's writing, and a dead needle. Yes, tell her: mine too. But I have worse than trees to worry about. Sit, if you can find somewhere dry.",
       prereqs=["hollowpine_ogres"])

# The Gloomfen Bog (22-30) and the Hollowmere Crypts.
q("gloomfen_bones", "They Do Not Stay Down", "bogwarden_hesper", 25, "gloomfen_bog",
  [("kill", "gloomfen_bog", ["skeleton", "wraith"], 8, "Put 8 of the restless dead back down in the Gloomfen")],
  "The bog keeps what falls in it. Lately it has been giving things back. Eight of them, back under, and stand on them if you must.",
  "Quieter already. You can hear the frogs. I had forgotten the frogs.")
q("gloomfen_lights", "Follow Me, Said the Light", "bogwarden_hesper", 25, "gloomfen_bog",
  [("gather", "gloomfen_bog", ("bog_light", ["wraith"], 0.5), 3, "Catch 3 bog-lights from the wisps")],
  "The wisps lead people off the path. I have an idea that a jarful of them might lead people back. Three bog-lights, please, and keep the lids on.",
  "Look, they all lean the same way. North, and down. That is where the abbey is.")
q("gloomfen_ichor", "Something for the Leeches", "bogwarden_hesper", 26, "gloomfen_bog",
  [("collect", "gloomfen_bog", "horror_ichor", 4, "Collect 4 flasks of horror ichor")],
  "Ottoline swears that horror ichor keeps the leeches off. I swear she only wants to see if anyone will fetch it. Four flasks, and we shall both find out.",
  "It works. It smells like a drowned cellar, but it works.")
q("gloomfen_beads", "Beads of the Drowned", "bogwarden_hesper", 29, "hollowmere_crypts",
  [("gather", "hollowmere_crypts", ("drowned_prayer", ["skeleton", "wraith", "knight"], 0.35), 5, "Gather 5 strings of prayer beads in the Hollowmere Crypts")],
  "It is the abbey of Hollowmere that wakes them. Its monks swore to serve past death, and nobody ever released them. Their beads hold the oath. "
  "Go down into the crypts and bring me five strings.",
  "Every bead a year of service. Some of these are three hundred years long. Poor souls.", xp=0.5, prereqs=["gloomfen_bones"])
q("gloomfen_ossian", "The Oath of Hollowmere", "bogwarden_hesper", 32, "hollowmere_crypts",
  [("kill", "hollowmere_crypts", ["brother_ossian"], 1, "Release Brother Ossian in the Hollowmere Crypts"),
   ("kill", "hollowmere_crypts", ["the_weeping_lady"], 1, "Release the Weeping Lady in the Hollowmere Crypts")],
  "Two of them hold the rest to the oath: Brother Ossian, who wrote it down, and the lady who weeps because she was the first to swear it. "
  "They walk when they please. Release them both.",
  "I felt it go, from here. Like a held breath. Take what suits you from the abbey's chest; they would want it worn.",
  xp=0.7, prereqs=["gloomfen_beads"], choices=armor(5, "legs"))
letter("gloomfen_report", "Ink That Has Not Run", "bogwarden_hesper", 30, "shattered_steppe", "bogwarden_report", "outrider_vashti",
       "Carry Hesper's report to Outrider Vashti on the Shattered Steppe",
       "The road east climbs out of the bog onto the steppe. Take this to Vashti before it dissolves. The dead walk there too, in armor, and she should know why.",
       "From the Gloomfen? It smells like it. Oaths past death... That would explain the barrows. Come, sit. You are staying a while, I hope.",
       prereqs=["gloomfen_beads"])

# The Shattered Steppe (30-38) and the Stormspire Ruins.
q("steppe_barrows", "Knights Without a King", "outrider_vashti", 34, "shattered_steppe",
  [("kill", "shattered_steppe", ["knight"], 8, "Lay 8 barrow knights to rest on the Shattered Steppe")],
  "The old empire buried its knights standing up. Now they are walking out of the barrows and forming ranks, with nobody to lead them. Lay eight to rest before somebody does.",
  "They fought well? They would. They have had a long time to practise.")
q("steppe_sigils", "The Mark They Wear", "outrider_vashti", 35, "shattered_steppe",
  [("collect", "shattered_steppe", "cult_sigil", 5, "Collect 5 cult sigils")],
  "The cultists wear a sigil, and it has changed. Bring me five and let me see what they are praying to this month.",
  "A flame over a tower. That is the Stormspire. They have moved in.", prereqs=["steppe_cultists"])
q("steppe_spire", "The Broken Tower", "outrider_vashti", 38, "stormspire_ruins",
  [("kill", "stormspire_ruins", ["cultist", "golem", "drake"], 10, "Slay 10 of the Stormspire's defenders"),
   ("kill", "stormspire_ruins", ["archon_vessa", "the_rusted_sentinel"], 1, "Bring down Archon Vessa or the Rusted Sentinel")],
  "They are waking the Stormspire's old defences. Fight your way in, ten or so, and bring down whichever of the two still holds the gate that day: "
  "Archon Vessa, or the machine they call the Rusted Sentinel.",
  "The lightning has slowed. You did that. Take something from the outriders' stores.",
  xp=0.7, prereqs=["steppe_sigils"], choices=armor(6, "legs"))
letter("steppe_north", "North, Where It Is Quiet", "outrider_vashti", 36, "frostveil_tundra", "outrider_letter", "pathfinder_torvald",
       "Carry Vashti's letter to Pathfinder Torvald in the Frostveil Tundra",
       "An old friend of mine, Torvald, has a camp in the middle of the Frostveil. He is looking for people who do not die easily. Give him this.",
       "Vashti says you do not die easily. We shall see. No, no, come to the fire first.", prereqs=["steppe_barrows"])
letter("steppe_east", "East, Where It Burns", "outrider_vashti", 38, "cinderspire_wastes", "outrider_orders", "ashscout_merrin",
       "Carry Vashti's orders to Ashscout Merrin in the Cinderspire Wastes",
       "The cult's roads all lead east, to the Cinderspire. I have one scout there, Merrin, and she has stopped joking in her reports. Take her this, and lend her a hand.",
       "Vashti sent help? She must be worried. Good. So am I.", prereqs=["steppe_sigils"])

# The Frostveil Tundra (35-45) and the Gloomroot Caverns.
q("frostveil_packs", "The White Packs", "pathfinder_torvald", 38, "frostveil_tundra",
  [("kill", "frostveil_tundra", ["wolf"], 10, "Slay 10 wolves and worgs in the Frostveil Tundra")],
  "Six people last winter. I found tracks round every camp of theirs: wolves, and the big grey worgs behind them. Ten of them, and then I will believe we can look further.",
  "They were starving. In a tundra full of elk. Now why would that be?")
q("frostveil_journal", "Six People, One Winter", "pathfinder_torvald", 39, "frostveil_tundra",
  [("gather", "frostveil_tundra", ("frozen_journal", ["spider", "wolf"], 0.3), 4, "Find 4 pages of the lost expedition's journal")],
  "Their leader kept a journal. The wind had it, and the beasts line their dens with whatever the wind brings. Any four pages, in any order.",
  "\"The caves are warm. We are going down.\" That is the last page. Oh, you fools. You poor fools.")
q("frostveil_specters", "Songs in the Wind", "pathfinder_torvald", 40, "frostveil_tundra",
  [("kill", "frostveil_tundra", ["wraith", "spider"], 8, "Silence 8 specters and frost spiders in the Frostveil")],
  "At night the specters sing, and the watch gets up and walks toward them. I have started tying their boots together. Eight fewer singers, please.",
  "I slept. First time in a month. Nobody walked.")
q("frostveil_runes", "Stones of the Giants", "pathfinder_torvald", 42, "frostveil_tundra",
  [("gather", "frostveil_tundra", ("giant_rune", ["giant"], 0.35), 4, "Take 4 rune-stones from the frost giants")],
  "The giants have been carrying rune-stones to the cave mouths and piling them up. That is not worship. That is a door, being shut. Get me four, and I will try to read them.",
  "\"It eats. Keep it in.\" Giants, of all people, trying to do us a kindness. Here, choose one of these.",
  xp=0.45, prereqs=["frostveil_packs"], choices=jewel(6, "neck"))
q("frostveil_roots", "Under the Ice", "pathfinder_torvald", 43, "gloomroot_caverns",
  [("gather", "gloomroot_caverns", ("root_sample", ["treant", "horror", "spider"], 0.3), 4, "Cut 4 pale roots in the Gloomroot Caverns")],
  "The Gloomroot Caverns, north-west, past the giants' stones. That is where they went. Go down, not too far, and cut me four lengths of whatever is growing there.",
  "It moved. In the jar. You saw that? This is what has been eating the world from underneath, as far south as Hollowpine.",
  xp=0.5, prereqs=["frostveil_journal"])
q("frostveil_keepers", "Keepers of the Root", "pathfinder_torvald", 45, "gloomroot_caverns",
  [("kill", "gloomroot_caverns", ["silkmother_ysk"], 1, "Slay Silkmother Ysk in the Gloomroot Caverns"),
   ("kill", "gloomroot_caverns", ["old_gnarl"], 1, "Slay Old Gnarl in the Gloomroot Caverns")],
  "It has keepers. Silkmother Ysk wraps up what it means to eat, and Old Gnarl holds the way down. They are not always there; go when they are. For the six.",
  "For the six, then. Their gear came back with the last party. They would want it used. Choose.",
  xp=0.7, prereqs=["frostveil_roots"], choices=armor(6, "head"))
letter("frostveil_map", "Three Bridges Crossed Out", "pathfinder_torvald", 50, "stormcrown_peaks", "pathfinder_map", "stormwatcher_alaric",
       "Carry Torvald's map to Stormwatcher Alaric in the Stormcrown Peaks",
       "East of the tundra the ground goes up and does not stop. The Stormwatch keeps a fire on the roof of the world. Take Alaric my map. The bridges I crossed out are not there any more.",
       "Torvald's map? Hah. He has crossed out the wrong bridge. It is a wonder you are alive. Come and get warm.", prereqs=["frostveil_keepers"])

# The Cinderspire Wastes (38-45).
q("cinderspire_scarabs", "Things That Eat Glass", "ashscout_merrin", 41, "cinderspire_wastes",
  [("kill", "cinderspire_wastes", ["beetle", "imp"], 8, "Slay 8 scarabs and imps in the Cinderspire Wastes")],
  "The scarabs chew through our tents and the imps light what is left. I cannot scout anything while I am sewing canvas. Eight of them, any mixture.",
  "Bless you. Benno can cook again without something eating the pot.")
q("cinderspire_brimstone", "Dessa's Good Glass", "ashscout_merrin", 42, "cinderspire_wastes",
  [("collect", "cinderspire_wastes", "brimstone", 3, "Collect 3 lumps of brimstone (magma imps carry it)")],
  "Dessa can make a lens that will let me count the cult's fires from here, if someone brings her brimstone. The magma imps are full of it. Three lumps.",
  "Clear as water. Let me see... Eleven, twelve... Oh. Oh, that is a great many fires.")
q("cinderspire_glyphs", "Letters of Fire", "ashscout_merrin", 42, "cinderspire_wastes",
  [("gather", "cinderspire_wastes", ("obsidian_glyph", ["cultist"], 0.35), 5, "Take 5 obsidian glyphs from the flamecallers")],
  "The flamecallers are setting glyphs of black glass into the ground, one at every fire. If I had five of them, I could tell you what they spell.",
  "It is a name. It is her name, the one asleep under the Stormcrown. They are calling her. Take one of these, you may need it.",
  xp=0.45, prereqs=["cinderspire_scarabs"], choices=jewel(6, "ear"))
q("cinderspire_drakes", "Her Children Come First", "ashscout_merrin", 44, "cinderspire_wastes",
  [("kill", "cinderspire_wastes", ["drake"], 6, "Slay 6 cinder drakes in the Cinderspire Wastes")],
  "The cinder drakes were not here last year. They hear the calling, and they come. Six of them. If they learn the way, others will follow.",
  "The sky looks bigger without them.")
q("cinderspire_embers", "The Last Coal", "ashscout_merrin", 44, "cinderspire_wastes",
  [("gather", "cinderspire_wastes", ("drake_ember", ["drake"], 0.4), 3, "Take 3 embers from cinder drakes' throats")],
  "A drake's last coal burns hot enough to melt a glyph, and nothing else I have tried will do it. Three of them. Carry them in something you do not like.",
  "One glyph at a time, then. It will take me all winter, but it will work.", prereqs=["cinderspire_drakes"])
q("cinderspire_rite", "Break the Calling", "ashscout_merrin", 45, "cinderspire_wastes",
  [("kill", "cinderspire_wastes", ["cultist"], 12, "Slay 12 flamecallers in the Cinderspire Wastes"),
   ("kill", "cinderspire_wastes", ["imp"], 3, "Slay 3 of the magma imps they summoned")],
  "They mean to finish the name at the new moon. They cannot do it with twelve fewer voices, and nobody to tend the fires. Go in loud.",
  "Twelve fires out, I counted them. She did not wake. Not this time. Pick something, you have more than earned it.",
  xp=0.7, prereqs=["cinderspire_glyphs"], choices=armor(6, "shoulders"))
letter("cinderspire_report", "A Little Singed", "ashscout_merrin", 45, "ashen_reach", "ashscout_report", "ashwarden_kell",
       "Carry Merrin's report to Ashwarden Kell in the Ashen Reach",
       "Ashwarden Kell keeps the camp north of here, in the Reach. He was there when her fire fell the last time. He has to know they are calling her.",
       "Calling her by name. Fools. I was a boy when that fire fell... You had better stay. There will be work.", prereqs=["cinderspire_rite"])

# The Ashen Reach (45-52) and the Deathless Sanctum.
q("ashen_candles", "A Candle With Your Name", "ashwarden_kell", 50, "ashen_reach",
  [("gather", "ashen_reach", ("vigil_candle", ["cultist", "wraith"], 0.35), 5, "Take 5 vigil candles from the deathless")],
  "The deathless burn a candle for everyone they mean to raise. They have started on the living. Bring me five of them, unlit if you can.",
  "Mine. Lotte's. Yours, look. I shall put them somewhere very wet.", prereqs=["ashen_dead"])
q("ashen_sanctum", "The Confessor", "ashwarden_kell", 52, "deathless_sanctum",
  [("kill", "deathless_sanctum", ["cultist", "knight", "wraith"], 10, "Slay 10 of the faithful in the Deathless Sanctum"),
   ("kill", "deathless_sanctum", ["confessor_maul"], 1, "Slay Confessor Maul in the Deathless Sanctum")],
  "The names come from the Sanctum, and Confessor Maul writes them down. He takes confessions first. With a hammer. "
  "Break in, ten of the faithful will do it, and wait for him if you have to.",
  "The list ends, then. Choose something from the armory. Something with your name on it, for a better reason.",
  xp=0.7, prereqs=["ashen_candles"], choices=armor(7, "legs"))
letter("ashen_summons", "Under Kell's Seal", "ashwarden_kell", 52, "stormcrown_peaks", "ashwarden_summons", "stormwatcher_alaric",
       "Carry Kell's summons to Stormwatcher Alaric in the Stormcrown Peaks",
       "Somebody has to watch her mountain. That is the Stormwatch, and there are too few of them. Take Alaric this. It says that you will help. You will, I think.",
       "Kell's seal. It has been years. \"Send word if she stirs.\" She has been stirring since autumn, tell him... No. Help me. Then we will both tell him.",
       prereqs=["ashen_candles"])

# The Stormcrown Peaks (50-60).
q("stormcrown_hawks", "The Loud Birds", "stormwatcher_alaric", 53, "stormcrown_peaks",
  [("kill", "stormcrown_peaks", ["bird"], 10, "Slay 10 thunderhawks in the Stormcrown Peaks")],
  "The thunderhawks bring the lightning down on us, and we are the only thing up here that burns. Ten of them, and I can take my hat off again.",
  "Listen to that. Only ordinary thunder.")
q("stormcrown_feathers", "Lightning in a Quill", "stormwatcher_alaric", 54, "stormcrown_peaks",
  [("gather", "stormcrown_peaks", ("charged_feather", ["bird"], 0.35), 5, "Gather 5 storm-charged feathers")],
  "A thunderhawk's feather twitches before a strike. Hang five round a camp and you will know a minute before the sky does. Do not carry them near metal.",
  "Look at them dance. That is worth ten sentries.", prereqs=["stormcrown_hawks"])
q("stormcrown_cores", "What Makes Them Tick", "stormwatcher_alaric", 57, "stormcrown_peaks",
  [("gather", "stormcrown_peaks", ("thunder_core", ["golem"], 0.35), 4, "Take 4 thunder cores from the storm golems")],
  "The storm golems walk the ridges in straight lines, as if they were pacing something out. I want to know what they are for. Four of their cores.",
  "They tick together. Slowly. It is a heartbeat, and it is not theirs. Here, the Stormwatch looks after its own.",
  xp=0.45, prereqs=["stormcrown_feathers"], choices=jewel(8, "back"))
q("stormcrown_giants", "The Mountain's Tenants", "stormwatcher_alaric", 58, "stormcrown_peaks",
  [("kill", "stormcrown_peaks", ["giant", "golem"], 10, "Slay 10 storm giants and golems in the Stormcrown Peaks")],
  "The giants were here before us, and they would like to be here after us. Ten of them, or of their golems, before they come down to discuss it.",
  "They have gone back up. I can hear them sulking.")
q("stormcrown_scales", "Nests of Scale", "stormwatcher_alaric", 59, "stormcrown_peaks",
  [("gather", "stormcrown_peaks", ("shed_scale", ["drake"], 0.35), 5, "Recover 5 of the Emberwyrm's shed scales from the drakes")],
  "She sheds as she wakes. Her children line their nests with the scales, so the drakes will tell us how far along she is. Five scales, as fresh as you can find.",
  "Still hot. She has turned over at least twice.", xp=0.45, prereqs=["stormcrown_cores"])
q("stormcrown_watch", "The Long Watch", "stormwatcher_alaric", 60, "stormcrown_peaks",
  [("kill", "stormcrown_peaks", ["drake"], 10, "Slay 10 drakes in the Stormcrown Peaks"),
   ("kill", "stormcrown_peaks", ["giant"], 4, "Slay 4 storm giants guarding the high road"),
   ("talk", "ashen_reach", ("ashwarden_kell", "So she wakes. Then this time we go to her, and we do not wait for the fire to fall. Tell Alaric to keep his light burning. And gather everyone you trust."), 1,
    "Tell Ashwarden Kell in the Ashen Reach that she is waking")],
  "Clear the high road: ten of her brood, and the giants who sell them passage. Then go to Kell and tell him, from me, that she is waking.",
  "Then it is decided. We hold the road, and you go up it. Take the best we have. If you fall, I will keep the light on.",
  xp=0.8, prereqs=["stormcrown_scales"], choices=armor(8, "legs"))

# ------------------------------------------------------------------------------------------- bounties
# board -> [(key, name, level, step, seals, xp in levels, offer)]. Each board shows rules.quests.daily_offers of
# them a day, in this order, so neighbours in the list are up together: keep them different.
BOUNTIES = {
    "redrock": [
        ("outlaws", "Outlaws of the Road", 23, ("kill", "redrock_badlands", ["brigand", "archer"], 8, "Slay 8 outlaws in the Redrock Badlands"), 1, 0.1,
         "WANTED, any eight: outlaws of the Redrock road, dead. No questions about which eight."),
        ("golems", "Clay Underfoot", 23, ("kill", "redrock_badlands", ["golem"], 8, "Break 8 clay golems in the Redrock Badlands"), 1, 0.1,
         "WANTED BROKEN: eight clay golems. Pieces need not be returned."),
        ("mines", "Trouble in the Tunnels", 24, ("kill", "cinderdeep_mines", ["giant", "beetle", "imp"], 10, "Slay 10 creatures in the Cinderdeep Mines"), 2, 0.15,
         "Ten of whatever you find down the Cinderdeep Mines. The mine's old owners pay double, out of spite."),
        ("ogres", "Ogres on the Mesas", 25, ("kill", "redrock_badlands", ["giant"], 6, "Slay 6 ogres in the Redrock Badlands"), 1, 0.1,
         "Six ogres. They throw rocks at the mail."),
        ("named", "Slagjaw and the Queen", 26, ("kill", "cinderdeep_mines", ["the_tunnel_queen", "slagjaw"], 1, "Slay Slagjaw or the Tunnel Queen in the Cinderdeep Mines"), 2, 0.15,
         "WANTED BY NAME: Slagjaw the ogre, or the Tunnel Queen. Either will do. Neither is always at home."),
        ("vermin", "Asps and Tuskers", 21, ("kill", "redrock_badlands", ["snake", "boar"], 8, "Slay 8 dune asps and tuskers in the Redrock Badlands"), 1, 0.1,
         "Eight dune asps or tuskers. One of them has eaten the clerk's boots."),
        ("boss", "The Foreman's Head", 27, ("kill", "cinderdeep_mines", ["the_cinder_foreman"], 1, "Slay the Cinder Foreman in the Cinderdeep Mines"), 3, 0.25,
         "WANTED BY NAME: the Cinder Foreman. Each time one falls, another takes up the whip. We will keep paying as long as they do."),
    ],
    "hollowpine": [
        ("wolves", "Eyes Beyond the Fire", 22, ("kill", "hollowpine_forest", ["wolf"], 6, "Slay 6 dire wolves in Hollowpine Forest"), 1, 0.1,
         "Six dire wolves. Skins are yours to keep."),
        ("spiders", "Webs on the South Path", 25, ("kill", "hollowpine_forest", ["spider"], 8, "Slay 8 spiders in Hollowpine Forest"), 1, 0.1,
         "Eight spiders, large. We do not pay for small ones. We have been asked."),
        ("bastion", "The Drowned Garrison", 21, ("kill", "sunken_bastion", ["skeleton", "beetle", "mirefolk"], 10, "Slay 10 of the garrison in the Sunken Bastion"), 2, 0.15,
         "Ten of the drowned garrison, in the Sunken Bastion east of the shore. The fishers of the Duskmere pay for this one."),
        ("treants", "Walking Timber", 28, ("kill", "hollowpine_forest", ["treant"], 6, "Fell 6 treants in Hollowpine Forest"), 1, 0.1,
         "Six treants past saving. Be quick about it. The forester asks it as a kindness."),
        ("named", "The Captain's Roll", 23, ("kill", "sunken_bastion", ["captain_saltgrave"], 1, "Slay Captain Saltgrave in the Sunken Bastion"), 2, 0.15,
         "WANTED BY NAME: Captain Saltgrave, drowned. He calls the roll some nights. Answer him."),
        ("raiders", "Not From Round Here", 25, ("kill", "hollowpine_forest", ["giant", "mirefolk"], 5, "Slay 5 ogres and mirefolk in Hollowpine Forest"), 1, 0.1,
         "Five ogres or mirefolk. Neither has a felling permit."),
        ("boss", "The Admiral's Watch", 24, ("kill", "sunken_bastion", ["admiral_grell"], 1, "Slay Admiral Grell in the Sunken Bastion"), 3, 0.25,
         "WANTED BY NAME: Admiral Grell. The tide brings him back. The bounty comes back with him."),
    ],
    "gloomfen": [
        ("horrors", "Too Many Eyes", 27, ("kill", "gloomfen_bog", ["horror"], 6, "Slay 6 horrors in the Gloomfen Bog"), 1, 0.1,
         "Six horrors. Counting the eyes is not required."),
        ("dead", "Back Under", 25, ("kill", "gloomfen_bog", ["skeleton", "wraith"], 8, "Slay 8 of the restless dead in the Gloomfen"), 1, 0.1,
         "Eight of the walking dead, returned to the bog. Push down firmly."),
        ("crypts", "Evensong at Hollowmere", 29, ("kill", "hollowmere_crypts", ["skeleton", "wraith", "knight"], 10, "Slay 10 of the dead in the Hollowmere Crypts"), 2, 0.15,
         "Ten of the monks and knights of Hollowmere. They sing in the evenings, and nobody can sleep."),
        ("weavers", "Widows and Weavers", 26, ("kill", "gloomfen_bog", ["spider"], 8, "Slay 8 spiders in the Gloomfen Bog"), 1, 0.1,
         "Eight spiders of the bog. Bring your own light."),
        ("named", "The Scribe and the Lady", 31, ("kill", "hollowmere_crypts", ["brother_ossian", "the_weeping_lady"], 1, "Slay Brother Ossian or the Weeping Lady in the Hollowmere Crypts"), 2, 0.15,
         "WANTED BY NAME: Brother Ossian, or the Weeping Lady. The oath calls them back. Send them off again."),
        ("scales", "Scales in the Shallows", 24, ("kill", "gloomfen_bog", ["mirefolk", "snake"], 8, "Slay 8 mirefolk and asps in the Gloomfen Bog"), 1, 0.1,
         "Eight mirefolk or asps. They have been at the eel traps."),
        ("boss", "The Abbot's Vigil", 33, ("kill", "hollowmere_crypts", ["the_pale_abbot"], 1, "Slay the Pale Abbot in the Hollowmere Crypts"), 3, 0.25,
         "WANTED BY NAME: the Pale Abbot. He will not stay dead either. It is that sort of abbey."),
    ],
    "steppe": [
        ("wolves", "Hunters in the Grass", 34, ("kill", "shattered_steppe", ["wolf"], 8, "Slay 8 wolves and stalkers on the Shattered Steppe"), 1, 0.1,
         "Eight wolves or stalkers. The horses put this one up themselves, as good as."),
        ("cult", "Fewer Fires", 33, ("kill", "shattered_steppe", ["cultist"], 8, "Slay 8 cultists on the Shattered Steppe"), 1, 0.1,
         "Eight of the Ashen Cult. Put out the fire when you have done."),
        ("spire", "Storming the Spire", 36, ("kill", "stormspire_ruins", ["cultist", "golem", "drake"], 10, "Slay 10 of the defenders of the Stormspire Ruins"), 2, 0.15,
         "Ten of whatever guards the Stormspire Ruins today."),
        ("knights", "Fall Out", 34, ("kill", "shattered_steppe", ["knight"], 8, "Slay 8 barrow knights on the Shattered Steppe"), 1, 0.1,
         "Eight barrow knights. Their war has been over for six hundred years. Tell them."),
        ("named", "The Gate of the Spire", 39, ("kill", "stormspire_ruins", ["archon_vessa", "the_rusted_sentinel"], 1, "Slay Archon Vessa or the Rusted Sentinel in the Stormspire Ruins"), 2, 0.15,
         "WANTED BY NAME: Archon Vessa, or the Rusted Sentinel. Only one ever holds the gate, and not every day."),
        ("wings", "Wings Over the Herd", 34, ("kill", "shattered_steppe", ["drake", "bird"], 6, "Slay 6 drakelings and harpies on the Shattered Steppe"), 1, 0.1,
         "Six drakelings or harpies. They take the foals."),
        ("boss", "Silence the Herald", 41, ("kill", "stormspire_ruins", ["the_storm_herald"], 1, "Slay the Storm Herald in the Stormspire Ruins"), 3, 0.25,
         "WANTED BY NAME: the Storm Herald. The cult raises a new one for every one we bury."),
    ],
    "frostveil": [
        ("wolves", "Grey in the Snow", 39, ("kill", "frostveil_tundra", ["wolf"], 8, "Slay 8 wolves and worgs in the Frostveil Tundra"), 1, 0.1,
         "Eight wolves or worgs. If you cannot see them, they are behind you."),
        ("giants", "Heavy Footsteps", 42, ("kill", "frostveil_tundra", ["giant"], 5, "Slay 5 frost giants in the Frostveil Tundra"), 1, 0.1,
         "Five frost giants. The avalanches are getting too regular."),
        ("caverns", "Weeding the Gloomroot", 42, ("kill", "gloomroot_caverns", ["spider", "treant", "horror"], 10, "Slay 10 creatures in the Gloomroot Caverns"), 2, 0.15,
         "Ten of anything that lives in the Gloomroot Caverns. Warm work, at least."),
        ("spiders", "Cold Silk", 38, ("kill", "frostveil_tundra", ["spider"], 6, "Slay 6 frost spiders in the Frostveil Tundra"), 1, 0.1,
         "Six frost spiders. We keep losing the sledge dogs."),
        ("named", "Ysk or Gnarl", 45, ("kill", "gloomroot_caverns", ["silkmother_ysk", "old_gnarl"], 1, "Slay Silkmother Ysk or Old Gnarl in the Gloomroot Caverns"), 2, 0.15,
         "WANTED BY NAME: Silkmother Ysk, or Old Gnarl. They grow back. Everything does, down there."),
        ("specters", "Hush the Singers", 39, ("kill", "frostveil_tundra", ["wraith"], 6, "Slay 6 frost specters in the Frostveil Tundra"), 1, 0.1,
         "Six frost specters. Wear something over your ears."),
        ("boss", "The Mother of Roots", 46, ("kill", "gloomroot_caverns", ["the_root_mother"], 1, "Slay the Root Mother in the Gloomroot Caverns"), 3, 0.25,
         "WANTED BY NAME: the Root Mother. Cut her back as often as you like. We will pay as often as you do."),
    ],
    "cinderspire": [
        ("scarabs", "Off the Canvas", 40, ("kill", "cinderspire_wastes", ["beetle"], 8, "Slay 8 ember scarabs in the Cinderspire Wastes"), 1, 0.1,
         "Eight ember scarabs. Posted by the tent-maker, in a temper."),
        ("callers", "Put Out the Callers", 41, ("kill", "cinderspire_wastes", ["cultist"], 8, "Slay 8 flamecallers in the Cinderspire Wastes"), 1, 0.1,
         "Eight flamecallers. Any fire will do, there are plenty."),
        ("scales", "Scales for Shields", 44, ("collect", "cinderspire_wastes", "drake_scale", 4, "Collect 4 drake scales"), 2, 0.15,
         "Four drake scales, whole. The glasswright backs her shields with them."),
        ("imps", "Little Fires", 43, ("kill", "cinderspire_wastes", ["imp"], 4, "Slay 4 magma imps in the Cinderspire Wastes"), 1, 0.1,
         "Four magma imps. Approach from upwind."),
        ("zeal", "Burn Them Out", 42, ("kill", "cinderspire_wastes", ["cultist"], 16, "Slay 16 flamecallers in the Cinderspire Wastes"), 2, 0.2,
         "Sixteen flamecallers, a whole choir of them. Double pay for a quiet night."),
        ("drakes", "A Clear Sky", 44, ("kill", "cinderspire_wastes", ["drake"], 5, "Slay 5 cinder drakes in the Cinderspire Wastes"), 1, 0.1,
         "Five cinder drakes. Look up."),
        ("sigils", "Marks of the Cult", 41, ("collect", "cinderspire_wastes", "cult_sigil", 6, "Collect 6 cult sigils"), 2, 0.15,
         "Six cult sigils, for the outriders' tally. We count them. Twice."),
    ],
    "ashen": [
        ("bones", "Fallen Legion", 48, ("kill", "ashen_reach", ["skeleton"], 8, "Slay 8 ashbone legionnaires in the Ashen Reach"), 1, 0.1,
         "Eight ashbone legionnaires. They fall in at dawn. See that they stay fallen."),
        ("trolls", "Ash on Their Hides", 49, ("kill", "ashen_reach", ["giant"], 6, "Slay 6 ash trolls in the Ashen Reach"), 1, 0.1,
         "Six ash trolls. Burn what is left. They heal."),
        ("sanctum", "An Unquiet Temple", 50, ("kill", "deathless_sanctum", ["cultist", "knight", "wraith"], 10, "Slay 10 of the faithful in the Deathless Sanctum"), 2, 0.15,
         "Ten of the faithful, in the Deathless Sanctum. They want to live for ever. Discuss it with them."),
        ("adepts", "The Candle-Lighters", 49, ("kill", "ashen_reach", ["cultist"], 8, "Slay 8 deathless adepts in the Ashen Reach"), 1, 0.1,
         "Eight deathless adepts. If you see your own name on anything, bring it back."),
        ("named", "The Confessor's Hammer", 52, ("kill", "deathless_sanctum", ["confessor_maul"], 1, "Slay Confessor Maul in the Deathless Sanctum"), 2, 0.15,
         "WANTED BY NAME: Confessor Maul. He has been killed before. It did not take."),
        ("wyrmlings", "Hatchlings in the Ash", 50, ("kill", "ashen_reach", ["drake"], 8, "Slay 8 ash wyrmlings in the Ashen Reach"), 1, 0.1,
         "Eight ash wyrmlings, before they learn to fly properly."),
        ("knights", "Knights of the Vigil", 51, ("kill", "ashen_reach", ["knight", "wraith"], 6, "Slay 6 deathless knights and wraiths in the Ashen Reach"), 1, 0.1,
         "Six deathless knights or wraiths. The camp drew lots for this one, and lost."),
        ("boss", "Vaurn, Again", 53, ("kill", "deathless_sanctum", ["high_priest_vaurn"], 1, "Slay High Priest Vaurn in the Deathless Sanctum"), 3, 0.25,
         "WANTED BY NAME: High Priest Vaurn. Yes, again. He is very committed."),
    ],
    "stormcrown": [
        ("hawks", "Ground the Thunder", 52, ("kill", "stormcrown_peaks", ["bird"], 8, "Slay 8 thunderhawks in the Stormcrown Peaks"), 1, 0.1,
         "Eight thunderhawks. Leave your metal hat behind."),
        ("golems", "Stop Them Pacing", 57, ("kill", "stormcrown_peaks", ["golem"], 6, "Break 6 storm golems in the Stormcrown Peaks"), 1, 0.1,
         "Six storm golems. They shake the pots off the shelf."),
        ("cores", "Cores for the Beacon", 57, ("collect", "stormcrown_peaks", "golem_core", 5, "Collect 5 golem cores"), 2, 0.15,
         "Five golem cores. The beacon eats them, and it must not go out."),
        ("drakes", "Thin the Brood", 58, ("kill", "stormcrown_peaks", ["drake"], 6, "Slay 6 drakes in the Stormcrown Peaks"), 1, 0.1,
         "Six of her brood. She will not notice six. Probably."),
        ("raidnamed", "Marshal or Matriarch", 58, ("kill", "emberwyrm_lair", ["scorchwing", "the_glass_marshal"], 1, "Slay Scorchwing in the Emberwyrm's Lair or the Glass Marshal in the Obsidian Citadel"), 4, 0.2,
         "FOR RAIDS. WANTED BY NAME: Scorchwing, of the Emberwyrm's Lair, or the Glass Marshal, of the Obsidian Citadel."),
        ("giants", "Rent Is Due", 58, ("kill", "stormcrown_peaks", ["giant"], 4, "Slay 4 storm giants in the Stormcrown Peaks"), 1, 0.1,
         "Four storm giants. They say that it is their mountain. The Stormwatch disagrees."),
        ("raidboss", "Tyrant or Wyrm", 60, ("kill", "emberwyrm_lair", ["the_emberwyrm", "the_obsidian_tyrant"], 1, "Slay the Emberwyrm or the Obsidian Tyrant"), 6, 0.3,
         "FOR RAIDS. WANTED BY NAME: the Emberwyrm, or the Obsidian Tyrant. If you need to ask where, do not go."),
    ],
}
