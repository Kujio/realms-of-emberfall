"""Phase 65: the world events, as tables. tools/gen_mobs.py makes their creatures, tools/gen_items.py the tokens and the
gear they buy, tools/gen_quests.py those who trade them, and tools/gen_events.py content/events.json."""
from __future__ import annotations

# One in each open land's rows below: its levels are its zone's. `road`: the index of one of the zone's roads that runs to
# the crossroads (or away from it); `far`, `near`: metres from the crossroads along it, where the way begins and ends.
# A strike per leader: they can be walked out of, like a dungeon's (tools/gen_mobs.py).

# march: (event, zone, name, road, far, near, place, call, won, lost,
#         waves [(mobs, count)...], bears, wave_seconds, leader (id, name, family, level, model or "", scale, specials))
MARCHES = [
    ("raid_emberglade", "emberglade", "Skulks on the North Road", 1, 190, 50, "on the north road",
     "Skulks on the north road, a whole pack of them! They mean to have the Emberglade crossroads. Who will stand in their way?",
     "the skulks scatter into the long grass, and the crossroads is still ours.", "the skulks have the crossroads, and everything on it that was not nailed down.",
     [(["skulk_scavenger"], 2), (["skulk_scavenger"], 2), (["skulk_scavenger"], 3), (["skulk_scavenger"], 3)], 6, 40,
     ("rikk_packlord", "Rikk the Packlord", "skulk", 6, "pf_rat_kobold", 1.35,
      [{"type": "aoe", "effect": "ground_slam", "every": 14, "range": 5, "center": "self", "warn": 2.0, "message": "Stamp them! Stamp them flat!"}])),
    ("raid_briarwatch", "briarwatch_wood", "The Wolf-Eared Band", 1, 190, 50, "on the east road",
     "Brigands in wolf-skins are coming down the Briarwatch's east road. The wardens ask for anyone who can hold a line.",
     "the band has thrown down its wolf-skins and run for the fens.", "the band went through the crossroads singing. The wardens will be a long time finding them.",
     [(["skulk_scavenger"], 2), (["skulk_scavenger", "cutpurse"], 2), (["skulk_scavenger"], 3), (["cutpurse", "skulk_scavenger"], 3)], 6, 40,
     ("hessa_wolfear", "Hessa Wolf-Ear", "brigand", 7, "pf_forest_bandit", 1.15,
      [{"type": "aoe", "effect": "sweeping_blade", "every": 14, "range": 8, "warn": 2.4, "shape": "cone", "width": 100, "message": "swings her axe in a long, low arc!"}])),
    ("raid_cragfoot", "cragfoot_hills", "Drums under Cragfoot", 0, 190, 50, "on the north road",
     "Drums in the Cragfoot Hills! Skulks are marching on the crossroads below Cragmouth's gate, in step, or nearly.",
     "the drums have stopped, and somebody is carrying one home.", "they took the crossroads, and they have not stopped drumming since.",
     [(["skulk_scavenger"], 2), (["skulk_scavenger"], 2), (["skulk_scavenger"], 3), (["skulk_scavenger"], 4)], 6, 40,
     ("drummer_gak", "Gak Loud-Drum", "skulk", 7, "pf_rat_kobold", 1.4,
      [{"type": "aoe", "effect": "ground_slam", "every": 14, "range": 5, "center": "self", "warn": 2.0, "message": "beats a roll on the biggest drum you ever saw!"}])),
    ("raid_saltmarsh", "saltmarsh_fens", "Spears out of the Reeds", 1, 200, 50, "on the west road",
     "The mirefolk are out of the reeds and on the Saltmarsh's west road, spears and all! They are making for the crossroads.",
     "the mirefolk have gone back into the reeds, and the reeds have closed behind them.", "the mirefolk hold the crossroads. The causeways are theirs until they tire of them.",
     [(["mirefolk_hunter"], 2), (["mirefolk_hunter", "bandit_raider"], 3), (["mirefolk_hunter"], 3), (["mirefolk_hunter", "bandit_raider"], 4)], 6, 40,
     ("reedmother_ssol", "Reedmother Ssol", "mirefolk", 13, "pf_bog_fiend", 1.25,
      [{"type": "aoe", "effect": "mire_geyser", "every": 14, "range": 4, "warn": 2.0, "spots": 3, "message": "strikes the mud with her staff!"}])),
    ("raid_duskmere", "duskmere_shore", "The Tide Comes Inland", 1, 200, 50, "on the east road",
     "Mirefolk spearmen are marching up from the Duskmere as if the road were a river! Stop them before the crossroads.",
     "the tide has turned, and gone out a good deal faster than it came in.", "the tide has come in. The crossroads is under it.",
     [(["mirefolk_spearman"], 2), (["mirefolk_spearman", "marsh_smuggler"], 3), (["mirefolk_spearman"], 3), (["mirefolk_spearman", "marsh_smuggler"], 4)], 6, 40,
     ("tidewarden_ulgo", "Tidewarden Ulgo", "mirefolk", 20, "pf_undersea_priest", 1.25,
      [{"type": "aoe", "effect": "tidal_surge", "every": 14, "range": 20, "warn": 2.0, "shape": "line", "width": 6, "message": "raises both hands, and the road runs with water!"}])),
    ("raid_redrock", "redrock_badlands", "The Red Wages", 1, 210, 55, "on the north road",
     "The Redrock outlaws have not been paid, and they are coming down the north road to collect it from everybody else!",
     "the outlaws have been paid in full.", "the outlaws have taken their wages, and yours, and the crossroads.",
     [(["redrock_outlaw"], 2), (["redrock_outlaw", "marsh_smuggler"], 3), (["redrock_outlaw", "bandit_sharpshooter"], 3), (["redrock_outlaw", "bandit_sharpshooter"], 4)], 6, 40,
     ("paymaster_crull", "Paymaster Crull", "brigand", 25, "pf_forest_bandit", 1.2,
      [{"type": "aoe", "effect": "sweeping_blade", "every": 13, "range": 9, "warn": 2.4, "shape": "cone", "width": 110, "message": "Here is what I owe you!"}])),
    ("raid_steppe", "shattered_steppe", "The Ashen Procession", 3, 220, 55, "on the east road",
     "Cultists on the steppe's east road, walking in file and singing! Whatever they mean to do at the crossroads, they must not get there.",
     "the singing has stopped, and the grass has it now.", "the procession reached the crossroads. Something there answered it.",
     [(["ashen_acolyte"], 2), (["ashen_acolyte", "cinder_zealot"], 3), (["cinder_zealot", "ashen_acolyte"], 3), (["cinder_zealot", "ashen_acolyte"], 4)], 6, 45,
     ("cantor_eshe", "Cantor Eshe", "cultist", 36, "pf_hooded_cultist", 1.2,
      [{"type": "aoe", "effect": "cinder_rain", "every": 15, "range": 4, "warn": 2.0, "spots": 4, "message": "holds one long note, and the sky catches fire!"}])),
    ("raid_cinderspire", "cinderspire_wastes", "The Lamplighters", 0, 220, 55, "on the west road",
     "Flamecallers on the Wastes' west road, setting light to everything they pass! Keep them from the camp at the crossroads.",
     "the lamps are out, and so are the lamplighters.", "the crossroads burns, and you can read by it as far as the steppe.",
     [(["flamecaller"], 2), (["magma_imp", "flamecaller"], 3), (["flamecaller", "magma_imp"], 3), (["flamecaller", "magma_imp"], 4)], 6, 45,
     ("lamplighter_orsk", "Orsk the Lamplighter", "cultist", 44, "pf_fire_cultist", 1.25,
      [{"type": "aoe", "effect": "scorching_breath", "every": 13, "range": 12, "warn": 2.4, "shape": "cone", "width": 60, "message": "blows across his torch!"}])),
    ("raid_ashen", "ashen_reach", "The Legion Remembers", 4, 60, 200, "on the road to the Ashwalkers' camp",
     "The ashbone legion has remembered its orders, and is marching on the camp in the Ashen Reach. It took them four hundred years. Let us make it four hundred more.",
     "the legion has forgotten its orders again.", "the legion has carried out its orders. The camp is ash upon ash.",
     [(["ashbone_legionnaire"], 2), (["ashbone_legionnaire"], 3), (["ashbone_legionnaire", "deathless_adept"], 3), (["ashbone_legionnaire", "deathless_adept"], 4)], 6, 45,
     ("legate_varro_ash", "The Ashbone Legate", "knight", 51, "pf_skeleton_warrior", 1.3,
      [{"type": "aoe", "effect": "bone_spears", "every": 14, "range": 16, "warn": 2.0, "shape": "line", "width": 3, "arms": 3, "message": "Spears! Forward!"}])),
]

# rift: (event, zone, name, road, out, aside, place, call, won, lost, shard level, how many let through live at once by each shard,
#        what comes through, leader (as above))
RIFTS = [
    ("rift_emberglade", "emberglade", "The Smouldering Rift", 0, 150, 26, "off the west road",
     "The ground has split off the Emberglade's west road, and things are climbing out of it! Break the shards that hold it open.",
     "the rift has closed, and left the grass a little singed.", "the rift closed by itself, once everything that wished to had come out of it.",
     5, 1, ["riftling_4"], ("the_first_out", "Cinder-Eyes", "imp", 6, "pf_magma_goblin", 1.5,
      [{"type": "aoe", "effect": "ground_slam", "every": 14, "range": 5, "center": "self", "warn": 2.0, "message": "hops up and down in a rage!"}])),
    ("rift_saltmarsh", "saltmarsh_fens", "The Drowned Lantern", 3, 150, 28, "off the north road",
     "There is a light under the Saltmarsh, off the north road, and it is coming up. Break the shards round it, quickly!",
     "the light has gone back down. The frogs have started again.", "the light went out in its own time. What came with it did not.",
     12, 1, ["riftling_11"], ("lanternjaw", "Old Lanternjaw", "horror", 13, "pf_angler", 1.6,
      [{"type": "aoe", "effect": "tidal_surge", "every": 14, "range": 16, "warn": 2.0, "shape": "line", "width": 5, "message": "opens its jaws, and the light inside grows!"}])),
    ("rift_hollowpine", "hollowpine_forest", "The Hollow Door", 0, 170, 30, "off the east road",
     "A door has opened in the Hollowpine, off the east road, with no house behind it. Break what props it open!",
     "the door is shut. Nobody has found the wall it was in.", "the door swung shut at last, and the wood is fuller than it was.",
     25, 2, ["riftling_24"], ("the_doorward", "The Doorward", "treant", 28, "pf_tree_golem", 1.4,
      [{"type": "aoe", "effect": "falling_boughs", "every": 15, "range": 9, "center": "self", "warn": 2.8, "message": "creaks on hinges nobody can see!"}])),
    ("rift_gloomfen", "gloomfen_bog", "The Weeping Hole", 1, 170, 30, "off the east road",
     "The Gloomfen is draining into a hole off the east road, and something is climbing up the water. Break the shards and let it close!",
     "the hole has closed, and the bog has gone back to being merely wet.", "the hole filled itself in the end. It was not water that came out.",
     26, 2, ["riftling_25"], ("the_undertow", "The Undertow", "horror", 29, "pf_swamp_butcher", 1.4,
      [{"type": "aoe", "effect": "flood_of_tears", "every": 15, "range": 4, "warn": 2.0, "spots": 4, "message": "gurgles, and the ground gives way!"}])),
    ("rift_steppe", "shattered_steppe", "The Empire's Last Gate", 1, 190, 30, "off the west road",
     "One of the old empire's gates has opened on the steppe, off the west road, and its soldiers are still going to war. Break the shards!",
     "the gate has shut on an empty road.", "the gate shut when the last of them had marched through.",
     34, 2, ["riftling_33"], ("gate_marshal", "The Gate-Marshal", "knight", 37, "pf_dark_knight", 1.3,
      [{"type": "aoe", "effect": "sweeping_blade", "every": 13, "range": 10, "warn": 2.6, "shape": "cone", "width": 120, "message": "Clear the gate!"}])),
    ("rift_frostveil", "frostveil_tundra", "The Crack in Winter", 1, 190, 30, "off the east road",
     "Winter itself has cracked, off the Frostveil's east road, and there is a colder one behind it. Break the shards that wedge it open!",
     "the crack has frozen over. It is only as cold as it should be.", "the crack froze over by morning. It has been colder since.",
     40, 2, ["riftling_39"], ("the_colder_one", "The Colder One", "wraith", 43, "pf_frost_wraith", 1.6,
      [{"type": "aoe", "effect": "tidal_crash", "every": 14, "range": 26, "warn": 2.2, "shape": "line", "width": 6, "message": "breathes in, and every flame in sight leans toward it!"}])),
    ("rift_cinderspire", "cinderspire_wastes", "The Open Furnace", 1, 190, 30, "off the north road",
     "Something has left the furnace door open in the Cinderspire Wastes, off the north road. Break the shards before it all comes out!",
     "the furnace is shut, and banked for the night.", "the furnace burned down by itself. The Wastes are hotter for it.",
     42, 2, ["riftling_41"], ("the_stoker", "The Stoker", "golem", 45, "pf_furnace_golem", 1.3,
      [{"type": "aoe", "effect": "slag_burst", "every": 16, "range": 10, "center": "self", "warn": 2.8, "message": "throws open the door in its chest!"}])),
    ("rift_ashen", "ashen_reach", "The Grey Tear", 1, 200, 30, "off the north road",
     "The air over the Ashen Reach has torn, off the north road, and the deathless are coming through as if they had been called. Break the shards!",
     "the tear has mended. The ash is settling.", "the tear mended when nobody was left on the other side.",
     49, 2, ["riftling_48"], ("the_called", "The One Who Was Called", "wraith", 52, "pf_sea_ghost", 1.6,
      [{"type": "aoe", "effect": "deathless_judgement", "every": 16, "range": 20, "warn": 2.4, "shape": "line", "width": 4, "arms": 4, "message": "Who called me?"}])),
    ("rift_stormcrown", "stormcrown_peaks", "The Eye Opens", 0, 210, 30, "off the west road",
     "The storm over the Stormcrown has opened its eye, off the west road, and it is looking for a way down. Break the shards that hold it!",
     "the eye has closed. The storm is only weather again.", "the eye has closed. It saw all it needed to.",
     57, 2, ["riftling_56"], ("what_it_saw", "The Lidless", "drake", 60, "pf_crystal_dragon", 1.5,
      [{"type": "aoe", "effect": "chain_lightning", "every": 13, "range": 5, "warn": 2.2, "spots": 5, "message": "looks at you, one after another!"}])),
]

# giant: (event, zone, name, road, far, near, place, call, won, lost, giant (as leader))
GIANTS = [
    ("giant_briarwatch", "briarwatch_wood", "Grandfather Burl Wakes", 0, 260, 50, "on the south road",
     "Grandfather Burl has pulled up his roots and is walking down the Briarwatch's south road! He was old when Thornwood was an acorn, and he is not himself.",
     "Grandfather Burl has lain down across the ditch. There are already mushrooms.", "Grandfather Burl has gone by, and the wood has a new road through it.",
     ("grandfather_burl", "Grandfather Burl", "treant", 7, "pf_tree_golem", 1.9,
      [{"type": "aoe", "effect": "falling_boughs", "every": 15, "range": 9, "center": "self", "warn": 2.8, "message": "shakes his crown!"}])),
    ("giant_cragfoot", "cragfoot_hills", "The Hill That Walks", 1, 260, 50, "on the west road",
     "One of the Cragfoot Hills has stood up and is coming down the west road, sheep and all! Bring picks, if you have them.",
     "it is a hill again, a little west of where it was.", "it walked on through, and sat down somewhere it will be in the way.",
     ("old_tumbledown", "Old Tumbledown", "golem", 7, "pf_moss_golem", 1.9,
      [{"type": "aoe", "effect": "ground_slam", "every": 14, "range": 7, "center": "self", "warn": 2.4, "message": "lifts a foot the size of a cottage!"}])),
    ("giant_duskmere", "duskmere_shore", "The Drowned Reeve", 0, 270, 50, "on the south road",
     "The Drowned Reeve is up out of the Duskmere and walking the south road, to collect a rent nobody has owed for two hundred years!",
     "the Reeve's book is closed.", "the Reeve has collected. Nobody cares to say what.",
     ("the_drowned_reeve", "The Drowned Reeve", "horror", 20, "pf_drowned_behemoth", 1.7,
      [{"type": "aoe", "effect": "tidal_crash", "every": 14, "range": 24, "warn": 2.2, "shape": "line", "width": 7, "message": "The rent is due!"},
       {"type": "stage", "below": 0.5, "name": "Interest", "message": "And two hundred years of interest!"},
       {"type": "aoe", "effect": "thrashing_tail", "every": 17, "from": 0.5, "range": 8, "center": "self", "warn": 2.6, "message": "turns out his pockets, and the sea falls out of them!"}])),
    ("giant_redrock", "redrock_badlands", "Mother Gorrund's Errand", 0, 280, 55, "on the west road",
     "Mother Gorrund, who is twice the size of any ogre in the Redrock, is on the west road with an empty sack. Do not let her fill it.",
     "Mother Gorrund will not be needing the sack.", "Mother Gorrund has gone home with a full sack.",
     ("mother_gorrund", "Mother Gorrund", "giant", 25, "pf_orc_brute", 1.8,
      [{"type": "aoe", "effect": "ground_slam", "every": 14, "range": 9, "center": "self", "warn": 2.6, "message": "swings her sack round and round!"},
       {"type": "stage", "below": 0.5, "name": "No Supper", "message": "No supper, is it? Then you will do!"},
       {"type": "aoe", "effect": "slag_burst", "every": 17, "from": 0.5, "range": 4, "warn": 2.0, "spots": 4, "message": "throws whatever is nearest!"}])),
    ("giant_hollowpine", "hollowpine_forest", "Rotheart Walks", 1, 280, 60, "on the north road",
     "Rotheart is walking! The oldest dead tree in the Hollowpine is on the north road, and everything it touches sickens. Burn it, fell it, stop it!",
     "Rotheart is down, and something green has come up through its ribs.", "Rotheart has gone by. The pines along the road are turning.",
     ("rotheart", "Rotheart", "treant", 28, "pf_root_colossus", 1.6,
      [{"type": "aoe", "effect": "root_quake", "every": 15, "range": 20, "warn": 2.4, "shape": "line", "width": 4, "arms": 4, "message": "drives its roots into the road!"},
       {"type": "stage", "below": 0.5, "name": "The Bark Splits", "message": "splits from crown to root, and spores pour out!"},
       {"type": "aoe", "effect": "spore_burst", "every": 17, "from": 0.5, "range": 4.5, "warn": 2.2, "spots": 4, "message": "shudders, and pale caps swell at your feet!"}])),
    ("giant_gloomfen", "gloomfen_bog", "Old Sump", 0, 270, 55, "on the south road",
     "Old Sump is out of his hole and on the Gloomfen's south road, taking a good part of the bog along with him!",
     "Old Sump has settled. Mind the puddle.", "Old Sump has oozed on. The road is a ditch now.",
     ("old_sump", "Old Sump", "horror", 28, "pf_mud_colossus", 1.8,
      [{"type": "aoe", "effect": "mire_geyser", "every": 14, "range": 4.5, "warn": 2.0, "spots": 4, "message": "sinks to the knees, and the mud comes up elsewhere!"},
       {"type": "stage", "below": 0.5, "name": "All the Way Down", "message": "bubbles, long and low!"},
       {"type": "aoe", "effect": "venom_spray", "every": 17, "from": 0.5, "range": 13, "warn": 2.4, "shape": "cone", "width": 80, "message": "coughs up something older than the bog!"}])),
    ("giant_frostveil", "frostveil_tundra", "Hailfather's Hunt", 0, 290, 55, "on the south road",
     "The Hailfather is hunting down the Frostveil's south road, and he does not care what he catches. The whole camp could hide in his shadow, and is trying to.",
     "the Hailfather's horn is somebody's roof-beam now.", "the Hailfather has had his hunt. The camp is counting heads.",
     ("the_hailfather", "The Hailfather", "giant", 43, "pf_frost_giant", 1.6,
      [{"type": "aoe", "effect": "tidal_crash", "every": 14, "range": 28, "warn": 2.4, "shape": "line", "width": 7, "message": "throws back his arm, a spear of ice in his fist!"},
       {"type": "stage", "below": 0.5, "name": "The Horn Sounds", "message": "Then I will hunt you with the storm at my heel!"},
       {"type": "aoe", "effect": "eye_of_the_storm", "every": 19, "from": 0.5, "range": 18, "center": "self", "warn": 3.0, "shape": "ring", "width": 6, "message": "winds his horn, and the hail comes round him!"}])),
    ("giant_stormcrown", "stormcrown_peaks", "Thunderstep", 1, 300, 60, "on the south road",
     "Thunderstep is coming down from the peaks by the south road, and every stride is heard in three cities. Turn him, or fell him!",
     "there is a new ridge on the Stormcrown, and it has a beard.", "Thunderstep has gone by, and the Stormwatch is digging itself out.",
     ("vorrun_thunderstep", "Vorrun Thunderstep", "giant", 59, "pf_storm_giant", 1.6,
      [{"type": "aoe", "effect": "chain_lightning", "every": 13, "range": 5, "warn": 2.2, "spots": 5, "message": "claps his hands, once!"},
       {"type": "stage", "below": 0.5, "name": "The Second Stride", "message": "You are still standing? Good. I was getting bored."},
       {"type": "aoe", "effect": "heart_of_fire", "every": 19, "from": 0.5, "range": 18, "center": "self", "warn": 3.0, "shape": "ring", "width": 6, "message": "stamps, and the lightning runs out along the ground!"}])),
]

GOALS = {"siege": "Hold the gate beside the watch", "march": "Stop the raiders before the crossroads", "rift": "Break the shards that hold the rift open"}
SECONDS = {"march": 600, "rift": 600, "giant": 540, "siege": 600}

# ---------------------------------------------------------------- Phase 69: at a city's gate

# city -> metres from its middle along the road in through its gate: where they come from, how far they must not get, where the
# watch who turn out for it stand, and who those are.
GATES = {
    "emberhold": (178, 62, 128, "emberhold_watchman"),
    "thornwood": (178, 62, 134, "thornwood_warden"),
    "cragmouth": (178, 62, 112, "cragmouth_guardsman"),
}
WATCH_ACROSS = (-4.6, -1.7, 1.7, 4.6)  # metres beside the middle of the road, one of the watch at each

# (event, city, name, lowest level, highest, place, call, won, lost, waves, bears, wave_seconds, leader)
SIEGES = [
    ("siege_emberhold", "emberhold", "Teeth at the East Gate", 5, 12, "at the east gate",
     "Skulks at Emberhold's east gate, more than anyone has seen in one place, and they have brought sacks! The watch cannot hold it alone.",
     "the gate still stands, and there are a good many empty sacks outside it.", "the skulks have been through the market. They left the turnips.",
     [(["skulk_scavenger"], 3), (["skulk_scavenger", "cutpurse"], 3), (["cutpurse", "skulk_scavenger"], 4), (["skulk_trapper", "skulk_scavenger"], 4), (["skulk_trapper", "cutpurse"], 5)], 7, 45,
     ("skarl_gategnaw", "Skarl Gate-Gnaw", "skulk", 11, "pf_rat_kobold", 1.55,
      [{"type": "aoe", "effect": "ground_slam", "every": 14, "range": 6, "center": "self", "warn": 2.2, "message": "All of it! Take all of it!"}])),
    ("siege_thornwood", "thornwood", "High Water at the North Gate", 12, 22, "at the north gate",
     "The mirefolk have come up out of the wet as far as Thornwood's north gate, and the road behind them is a river! Wardens, to the gate! Anyone, to the gate!",
     "the water has gone down, and the gate is only a little warped.", "the water is in the halls, and frogs are in the beds.",
     [(["mirefolk_spearman"], 3), (["mirefolk_spearman", "marsh_smuggler"], 3), (["mirefolk_spearman"], 4), (["marsh_smuggler", "mirefolk_spearman"], 4), (["mirefolk_tidecaller", "mirefolk_spearman"], 5)], 7, 45,
     ("mother_brack", "Mother Brack", "mirefolk", 21, "pf_undersea_priest", 1.45,
      [{"type": "aoe", "effect": "tidal_surge", "every": 14, "range": 20, "warn": 2.2, "shape": "line", "width": 6, "message": "opens her arms, and the river comes through the gate!"}])),
    ("siege_cragmouth", "cragmouth", "Rent Day at Cragmouth", 20, 30, "at the south gate",
     "Ogres and outlaws together at Cragmouth's south gate! They say the mountain owes them rent. Guardsmen, hold! Anyone with a weapon, hold beside them!",
     "the rent has been paid, in stones, from the top of the wall.", "they have taken the rent, and the rent book, and the door.",
     [(["redrock_outlaw"], 3), (["redrock_outlaw", "ridge_ogre"], 3), (["redrock_outlaw", "outlaw_marksman"], 4), (["redrock_ogre", "redrock_outlaw"], 4), (["redrock_ogre", "outlaw_marksman"], 5)], 7, 45,
     ("hurgan_doorless", "Hurgan the Doorless", "giant", 29, "pf_orc_brute", 1.6,
      [{"type": "aoe", "effect": "ground_slam", "every": 14, "range": 8, "center": "self", "warn": 2.4, "message": "Knock, knock!"}])),
    ("siege_thornwood_rot", "thornwood", "The Orchard Comes Home", 26, 36, "at the north gate",
     "The trees at Thornwood's north gate were not there last night! They are Hollowpine's, rotten to the heart, and they are walking in.",
     "the wood outside the gate is only wood again. It will be a warm winter.", "there is a forest in Thornwood's streets. Some of it is still angry.",
     [(["hollowpine_elder"], 3), (["hollowpine_elder", "gloom_widow"], 3), (["rotwood_treant", "gloom_widow"], 4), (["rotwood_treant"], 4), (["rotwood_treant", "hollowpine_elder"], 5)], 7, 45,
     ("the_felled_king", "The Felled King", "treant", 34, "pf_root_colossus", 1.45,
      [{"type": "aoe", "effect": "falling_boughs", "every": 15, "range": 10, "center": "self", "warn": 2.8, "message": "Who swung the axe?"}])),
    ("siege_cragmouth_frost", "cragmouth", "Winter Knocks", 36, 46, "at the south gate",
     "Frost giants on the road to Cragmouth's south gate, with the winter walking behind them! Light every fire, and get to the wall!",
     "it is thawing outside the gate, and it smells of wet wolf.", "winter has come in and sat down by the fire. The fire has gone out.",
     [(["ice_wolf"], 3), (["ice_wolf", "frost_worg"], 3), (["frost_worg", "frost_giant"], 4), (["frost_worg"], 4), (["frost_giant", "frost_worg"], 5)], 7, 45,
     ("grandmother_rime", "Grandmother Rime", "giant", 45, "pf_frost_giant", 1.5,
      [{"type": "aoe", "effect": "tidal_crash", "every": 14, "range": 24, "warn": 2.4, "shape": "line", "width": 7, "message": "Shut the door, you are letting the warm in!"}])),
    ("siege_emberhold_ash", "emberhold", "The Forge Is Called For", 46, 58, "at the east gate",
     "The dead legion stands before Emberhold's east gate in ranks, with an order four hundred years old: put out the Great Forge. To the gate! All of you, to the gate!",
     "the order has been declined. The Great Forge is still lit.", "the legion has marched to the Forge and back. It burns lower tonight than it ever has.",
     [(["ashbone_legionnaire"], 3), (["ashbone_legionnaire", "sanctum_knight"], 3), (["deathless_wraith", "sanctum_knight"], 4), (["deathless_knight", "ashbone_legionnaire"], 4), (["deathless_knight", "deathless_wraith"], 5)], 7, 45,
     ("marshal_ondrec", "Ondrec the Undismissed", "knight", 56, "pf_dark_knight", 1.5,
      [{"type": "aoe", "effect": "bone_spears", "every": 14, "range": 18, "warn": 2.2, "shape": "line", "width": 3, "arms": 4, "message": "Nobody has dismissed us!"}])),
]

# What comes of losing one: a rift nobody closed always lets something worse through, and what nobody stops goes on to a city.
IF_LOST = {
    "rift_emberglade": "siege_emberhold", "raid_emberglade": "siege_emberhold",
    "rift_saltmarsh": "raid_saltmarsh", "raid_saltmarsh": "siege_thornwood", "raid_duskmere": "siege_thornwood", "giant_duskmere": "raid_duskmere",
    "rift_gloomfen": "giant_gloomfen", "raid_redrock": "siege_cragmouth", "giant_redrock": "siege_cragmouth",
    "rift_hollowpine": "giant_hollowpine", "giant_hollowpine": "siege_thornwood_rot",
    "rift_steppe": "raid_steppe",
    "rift_frostveil": "giant_frostveil", "giant_frostveil": "siege_cragmouth_frost",
    "rift_cinderspire": "raid_cinderspire",
    "rift_ashen": "raid_ashen", "raid_ashen": "siege_emberhold_ash",
    "rift_stormcrown": "giant_stormcrown", "giant_stormcrown": "siege_emberhold_ash",
}
ONLY_AFTER = {"siege_thornwood_rot", "siege_cragmouth_frost"}  # nobody need fear these but where a giant got by

# ---------------------------------------------------------------- what they pay

# tier -> (token item id, name, description, from which level of an event, its worth to a merchant, the level of the gear)
TOKENS = {
    "ash": ("muster_token_ash", "Ash Token", "A disc of ash wood, burned with a horn. Given to those who came when the heralds called.", 1, 40, 10),
    "oak": ("muster_token_oak", "Oak Token", "A disc of heart oak, burned with a horn. Given to those who came when the heralds called.", 20, 160, 26),
    "iron": ("muster_token_iron", "Iron Token", "An iron disc, struck with a horn. Given to those who came when the heralds called.", 35, 400, 38),
    "ember": ("muster_token_ember", "Ember Token", "A disc of dark metal with a horn on it, never quite cold. Given to those who came when the heralds called.", 50, 900, 52),
}
TOKEN_PRICE = 8

# tier -> (slot, mystic item, martial item) three times; each item (id, name, description), as the bounty clerks' (gen_items.py).
MUSTER_GEAR = {
    "ash": [
        ("waist", ("muster_plaited_sash", "Plaited Sash", "Three colours, one for each city that sent somebody."),
         ("muster_drovers_belt", "Drover's Belt", "It has held up trousers, a gate and once a cow.")),
        ("wrist", ("muster_beaded_wristlet", "Beaded Wristlet", "The beads click when something is about to go wrong."),
         ("muster_strapped_bracer", "Strapped Bracer", "Scarred by something with small teeth and a poor aim.")),
        ("ear", ("muster_glowworm_drop", "Glow-Worm Drop", "The worm is glass. The glow is not."),
         ("muster_copper_hoop", "Plain Copper Hoop", "You will know the others who were there by theirs."))],
    "oak": [
        ("waist", ("muster_tidewoven_sash", "Tide-Woven Sash", "Damp in the mornings, and heavier when the moon is full."),
         ("muster_hobnailed_belt", "Hobnailed Belt", "The nails are to stop people grabbing it. They work.")),
        ("wrist", ("muster_hollow_bangle", "Hollow Bangle", "Tap it, and something inside taps back."),
         ("muster_ogrehide_bracer", "Ogre-Hide Bracer", "From the inside of the arm, where it is thinnest. A finger thick.")),
        ("ear", ("muster_lantern_earring", "Lantern Earring", "A light no bigger than a seed, that the dark walks round."),
         ("muster_notched_stud", "Notched Stud", "A notch for each raid. There is room for more."))],
    "iron": [
        ("waist", ("muster_starless_sash", "Starless Sash", "Cut from the sky on the other side of a rift, by somebody with steady hands."),
         ("muster_marshals_belt", "Marshal's War-Belt", "Four hundred years old, and never once undone in front of the enemy.")),
        ("wrist", ("muster_rimeglass_wristlet", "Rimeglass Wristlet", "Cold enough to keep a head clear."),
         ("muster_shardstruck_bracer", "Shard-Struck Bracer", "A splinter of rift is still in it. It hums before a blow lands.")),
        ("ear", ("muster_quiet_earring", "Quiet Earring", "It lets through only what is worth hearing."),
         ("muster_hailstone_stud", "Hailstone Stud", "One of the Hailfather's smaller remarks."))],
    "ember": [
        ("waist", ("muster_stormlit_sash", "Storm-Lit Sash", "It flickers a moment before the lightning does."),
         ("muster_thunderhide_belt", "Thunderhide Belt", "A strip off a very large boot.")),
        ("wrist", ("muster_unblinking_bangle", "Unblinking Bangle", "There is an eye in it. It is on your side, on the whole."),
         ("muster_legates_bracer", "Legate's Bracer", "It carried four hundred years of orders. It will carry a few more.")),
        ("ear", ("muster_greytear_earring", "Grey-Tear Earring", "A drop of the place the deathless are called from."),
         ("muster_ridgestone_stud", "Ridgestone Stud", "Chipped from the Stormcrown's newest ridge."))],
}

# Who trades them, in each city beside its herald: (npc id, city, name, x, z, yaw as "W"/"E", greeting)
MUSTER_MASTERS = [
    ("muster_emberhold", "emberhold", "Mustermaster Ilse Corrow", 6.5, 34.5, "W",
     "When the heralds call, some go. I keep count of who. Bring me the tokens they gave you, and we will see what is in the chest."),
    ("muster_thornwood", "thornwood", "Mustermaster Aldreth Fenwick", 6.5, 38.5, "W",
     "The wood remembers who came to its aid, and I have it in writing. Tokens, if you please. The chest is behind me."),
    ("muster_cragmouth", "cragmouth", "Mustermaster Dagna Pell", 6.5, 33.5, "W",
     "Came when you were called, did you? Good. Tokens on the table, and take your pick. No dithering."),
]


def leaders() -> list[tuple]:
    """(event kind, leader row) for each event."""
    return [("march", m[13]) for m in MARCHES] + [("rift", r[13]) for r in RIFTS] + [("giant", g[10]) for g in GIANTS] + [("siege", s[12]) for s in SIEGES]


def riftling_levels() -> list[int]:
    return sorted({int(m.rsplit("_", 1)[1]) for r in RIFTS for m in r[12]})


def shard_levels() -> list[int]:
    return sorted({r[10] for r in RIFTS})
