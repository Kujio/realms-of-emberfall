#!/usr/bin/env python3
"""Quest generator: writes content/quests.json and the quest givers in content/npcs.json.

Regular quests are written as short specs: a giver, a level, a zone, and a step (kill a family of mobs,
collect trade loot, gather a quest item that drops only while you need it, deliver a letter, or slay a
named boss). Kill steps resolve to whichever mobs of that family actually spawn in the zone (the camps
come from tools/gen_world.py), so the quests always point at real camps. Every class also has an epic
chain of three quests ending in its epic weapon (defined below; tools/gen_items.py creates the items).
Phase 16: every tradeskill has a two-quest chain at a city's crafting yard ("craft" steps count successful
combines), rewarding the tradeskill's recipe books, volumes II and III (tools/gen_crafts.py).
Phase 80: the stories and lessons of levels 10 to 20 are in tools/middle_quests.py; Phase 81: those of 20 to 35 in tools/far_quests.py;
Phase 83: those of 35 to 50 in tools/late_quests.py; Phase 84: those of 50 to 60 in tools/last_quests.py.
Phase 59: the outposts' quests, bounty boards and seal rewards for levels 20-60 are in tools/frontier_quests.py.

  python3 tools/gen_quests.py          # write
  python3 tools/gen_quests.py --check  # exit 1 if a committed file is stale
Run after gen_world.py (camps) and before gen_items.py --check.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from deeds import contracts, deeds, marks, titles
import class_lessons  # noqa: E402
import first_steps  # noqa: E402
import far_quests  # noqa: E402
import last_quests  # noqa: E402
import late_quests  # noqa: E402
import middle_quests  # noqa: E402
from delves import DELVE_GEAR, TALLIES, TALLY_PRICE, WARDENS  # noqa: E402
from world_events import MUSTER_GEAR, MUSTER_MASTERS, TOKEN_PRICE, TOKENS  # noqa: E402
from frontier_quests import (  # noqa: E402
    BOARDS, BOUNTIES, BOUNTY_GEAR, FRONTIER, FRONTIER_GIVERS, FRONTIER_ITEMS, GIVER_WORDS, KEEPSAKE_PRICE, KEEPSAKES, SEAL_LEVEL, SEAL_PRICE, SEALS)
from npc_order import render as render_npcs  # noqa: E402
from town_roster import NAMES  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CONTENT = ROOT / "content"

# ------------------------------------------------------------------------------------------- items (gen_items.py makes these)

# Quest items: (id, name, description). Kind quest: no trade, worth nothing to merchants.
QUEST_ITEMS = [
    ("buried_antler", "Buried Antler", "Gnawed at one end, and quite magnificent at the other."),  # Phase 86
    ("sealed_letter", "Sealed Letter", "A letter sealed with Emberhold's forge-stamp."),
    ("briar_reply", "Briar-bound Reply", "A reply wrapped in a living briar leaf."),
    ("stone_seal", "Stone-stamped Seal", "Cragmouth's answer, pressed into a disc of slate."),
    ("mirefolk_idol", "Mirefolk Idol", "A crude serpent carved in bog oak."),
    ("lens_shard", "Lighthouse Lens Shard", "A curved shard of the old lighthouse lens."),
    ("frost_essence", "Frost Essence", "A wisp of cold that will not melt."),
    ("cinder_core", "Cinder Core", "A coal that never goes out."),
    ("sealed_writ", "Sealed Writ", "A guildmaster's writ, to be shown only to the one it names."),
    ("ancient_shard", "Ancient Shard", "A fragment of a power older than the realm. It hums in your hand."),
    ("drakeling_egg", "Drakeling Egg", "A warm, speckled egg from a steppe drake's clutch. Something inside is kicking."),  # Phase 35
    ("lost_parcel", "Lost Parcel", "A parcel in brown paper, the string cut and tied again by clumsy hands. The label says where it should be."),  # Phase 46
] + middle_quests.ITEMS + far_quests.ITEMS + late_quests.ITEMS + last_quests.ITEMS + FRONTIER_ITEMS

# Epic weapons: class -> (id, name, weapon type, delay, slots, visual, proc school, stats emphasis). Level 46, epic, lore, no trade.
EPICS = {
    "warrior": ("epic_warrior", "Oathbreaker, Blade of the Unbowed", "2h_slash", 3.8, ["primary"], "sword_basic", "fire", "melee"),
    "paladin": ("epic_paladin", "Dawnhammer of the Last Vigil", "2h_blunt", 3.9, ["primary"], "mace_basic", "magic", "hybrid"),
    "shadow_knight": ("epic_shadow_knight", "Gravesong, the Hungering Edge", "2h_slash", 3.8, ["primary"], "sword_basic", "disease", "hybrid"),
    "ranger": ("epic_ranger", "Windrunner's Longbow", "archery", 3.2, ["ranged"], "bow_on_back", "", "melee"),
    "bard": ("epic_bard", "Lyre-Blade of the Endless Verse", "1h_slash", 2.6, ["primary", "secondary"], "sword_basic", "magic", "hybrid"),
    "rogue": ("epic_rogue", "Whisper and Woe", "1h_pierce", 2.2, ["primary", "secondary"], "dagger_basic", "poison", "melee"),
    "monk": ("epic_monk", "Fists of the Still Storm", "hand_to_hand", 2.0, ["primary", "secondary"], "", "magic", "melee"),
    "cleric": ("epic_cleric", "Mace of the Undying Dawn", "1h_blunt", 3.0, ["primary"], "mace_basic", "magic", "caster"),
    "druid": ("epic_druid", "Thornheart Scimitar", "1h_slash", 2.8, ["primary"], "sword_basic", "fire", "caster"),
    "shaman": ("epic_shaman", "Spirit-Spear of the Ancestors", "2h_pierce", 3.6, ["primary"], "staff_basic", "cold", "caster"),
    "wizard": ("epic_wizard", "Staff of the Ninefold Flame", "2h_blunt", 3.6, ["primary"], "staff_basic", "fire", "caster"),
    "magician": ("epic_magician", "Elemental Conduit", "2h_blunt", 3.6, ["primary"], "staff_basic", "fire", "caster"),
    "necromancer": ("epic_necromancer", "Staff of the Pale Throne", "2h_blunt", 3.6, ["primary"], "staff_basic", "disease", "caster"),
    "enchanter": ("epic_enchanter", "Staff of Infinite Reflections", "2h_blunt", 3.6, ["primary"], "staff_basic", "magic", "caster"),
}

# ------------------------------------------------------------------------------------------- quest givers

# (id, name, zone, x, z, yaw, faction, greeting)
GIVERS = [
    ("captain_brack", "Captain Aldous Brack", "emberhold", -28.0, 32.0, 2.4, "emberhold_watch",
     "The Watch always needs strong arms. Ask, and I will tell you where they are needed."),
    ("mother_tansy", "Old Mother Tansy", "emberhold", 28.0, 32.0, -2.4, "emberhold_watch",
     "Oh, a young one! My knees are not what they were. Could you fetch a few things for an old woman?"),
    ("scholar_wenlow", "Scholar Wenlow", "emberhold", 0.0, -40.0, 0.0, "emberhold_watch",
     "Letters, records, the slow work of keeping three cities talking. Have you a strong pair of legs?"),
    ("warden_sael", "Warden-Captain Sael", "thornwood", -20.0, -60.0, 0.5, "thornwood_wardens",
     "The wood is restless. The wardens can always use another blade."),
    ("elder_mirrin", "Elder Mirrin", "thornwood", 22.0, 75.0, 3.1, "thornwood_wardens",
     "Sit, traveller. The Heartwood remembers every errand ever run beneath it."),
    ("ranger_tavish", "Ranger Tavish", "thornwood", -60.0, 60.0, 1.0, "thornwood_wardens",
     "I track what the wardens cannot spare the time to. Care to lend a hand?"),
    ("marshal_durga", "Marshal Durga Ironvein", "cragmouth", -30.0, 60.0, 1.6, "cragmouth_guard",
     "The skulks test our walls every night. I pay well for every one that stops trying."),
    ("prospector_gill", "Prospector Gill", "cragmouth", 30.0, 60.0, -1.6, "cragmouth_guard",
     "Ore, beetles, the odd golem heart. A prospector takes what the hills give."),
    ("brother_hamm", "Brother Hamm", "cragmouth", 55.0, -40.0, -1.6, "cragmouth_guard",
     "The Deep Flame shows me what the dead are doing. I do not like what it shows."),
    ("fenwatcher_orla", "Fenwatcher Orla", "saltmarsh_fens", 8.0, 68.0, 3.1, "",
     "Keep to the boardwalks if you value your boots. And your life."),
    ("keeper_lowell", "Lighthouse Keeper Lowell", "duskmere_shore", 70.0, -232.0, 3.1, "",
     "The light went out the night the Bastion sank. Some nights I still see its windows under the water."),
    ("outrider_vashti", "Outrider Vashti", "shattered_steppe", 8.0, 8.0, 3.1, "",
     "The cult is stirring on the steppe, and the drakes are hungry. Pick one."),
    ("ashwarden_kell", "Ashwarden Kell", "ashen_reach", -192.0, 158.0, 3.1, "",
     "Few come this far who are not looking for a fight. You will find one."),
    # Phase 16: the master artisans, in the middle of each city's crafting yard (tools/gen_crafts.py YARDS).
    ("artisan_corwin", "Master Artisan Corwin Hale", "emberhold", -2.0, 6.0, 0.0, "emberhold_watch",
     "Hands that make things are worth more than hands that take them. Want to learn the forge, or the oven?"),
    ("artisan_ysolde", "Master Artisan Ysolde Fernbrook", "thornwood", -2.0, 2.0, 0.0, "thornwood_wardens",
     "Thread and wood both remember the hands that shaped them. Shall I teach yours?"),
    ("artisan_dunmar", "Master Artisan Dunmar Flintgrip", "cragmouth", 6.0, 4.0, 0.0, "cragmouth_guard",
     "A good brew and a well-cut stone: the two finest things under the mountain. I can teach you either."),
]
# Phase 46: each city's porter (tools/town_roster.py), out on their rounds by day: (hub, npc id, greeting). Their place here
# is their door (the first point of tools/gen_world.py HUB_TOWNSFOLK's route); the townsperson they are walks the rounds.
PORTERS = [
    ("emberhold", "emberhold_carrier", "Mind your back! Oh, it's you. I've two hands and work for four. Want some of it?"),
    ("thornwood", "thornwood_carrier", "Good day to you. The paths are long and so is my list. Would you carry a little of it?"),
    ("cragmouth", "cragmouth_carrier", "Up the stairs, down the stairs. If you have legs to spare, I have errands for them."),
]
# Epic guildmasters: class -> (npc id, name, hub, x, z)
EPIC_GIVERS = {
    "warrior": ("epic_warlord_hagen", "Warlord Hagen of the Unbowed", "emberhold", -70.0, 25.0),
    "paladin": ("epic_vigilant_seraphine", "Vigilant Seraphine", "emberhold", 45.0, -30.0),
    "shadow_knight": ("epic_lord_mordrec", "Lord Mordrec the Hollow", "emberhold", -75.0, -60.0),
    "monk": ("epic_master_kaito", "Master Kaito of the Still Hand", "emberhold", 70.0, 25.0),
    "rogue": ("epic_shade_lissel", "Lissel, Who Is Not There", "emberhold", -40.0, 100.0),
    "ranger": ("epic_huntress_aelra", "Huntress Aelra Swiftwind", "thornwood", -75.0, -30.0),
    "bard": ("epic_songmaster_orin", "Songmaster Orin Lightvoice", "thornwood", 75.0, 15.0),
    "druid": ("epic_archdruid_feyn", "Archdruid Feyn Oldroot", "thornwood", 15.0, -40.0),
    "enchanter": ("epic_mirror_sage_ilvae", "Mirror-Sage Ilvae", "thornwood", -30.0, 80.0),
    "magician": ("epic_conjurer_pyrrhus", "Grand Conjurer Pyrrhus", "thornwood", 30.0, 85.0),
    "cleric": ("epic_hierarch_tolvar", "Hierarch Tolvar of the Deep Flame", "cragmouth", 50.0, -45.0),
    "shaman": ("epic_spirit_mother_ruuk", "Spirit-Mother Ruuk", "cragmouth", -85.0, 10.0),
    "wizard": ("epic_archmagus_quill", "Archmagus Zenobia Quill", "cragmouth", 85.0, 10.0),
    "necromancer": ("epic_pale_master_voss", "The Pale Master Voss", "cragmouth", -75.0, -65.0),
}
HUB_FACTION = {"emberhold": "emberhold_watch", "thornwood": "thornwood_wardens", "cragmouth": "cragmouth_guard"}

# Each class's trials: (the outpost contact for the writ, the dungeon whose depths hold the shards, the boss to slay).
EPIC_TRIALS = {
    "warrior": ("ashwarden_kell", "deathless_sanctum", "high_priest_vaurn"),
    "paladin": ("ashwarden_kell", "deathless_sanctum", "high_priest_vaurn"),
    "shadow_knight": ("ashwarden_kell", "hollowmere_crypts", "the_root_mother"),
    "monk": ("outrider_vashti", "stormspire_ruins", "the_root_mother"),
    "rogue": ("outrider_vashti", "stormspire_ruins", "high_priest_vaurn"),
    "ranger": ("outrider_vashti", "gloomroot_caverns", "the_storm_herald"),
    "bard": ("keeper_lowell", "gloomroot_caverns", "the_storm_herald"),
    "druid": ("keeper_lowell", "gloomroot_caverns", "the_root_mother"),
    "enchanter": ("keeper_lowell", "stormspire_ruins", "high_priest_vaurn"),
    "magician": ("outrider_vashti", "stormspire_ruins", "the_storm_herald"),
    "cleric": ("ashwarden_kell", "deathless_sanctum", "the_root_mother"),
    "shaman": ("ashwarden_kell", "gloomroot_caverns", "high_priest_vaurn"),
    "wizard": ("outrider_vashti", "stormspire_ruins", "the_root_mother"),
    "necromancer": ("ashwarden_kell", "deathless_sanctum", "the_storm_herald"),
}

# ------------------------------------------------------------------------------------------- regular quests
# kind: kill (family list, count), collect (trade item, count), gather (quest item, families that drop it, count),
#       deliver (item given, npc to reach), boss (mob id). Rewards: xp in levels, coin, faction.
Q = []


def coin_for(level: int) -> int:
    return round(5 + level * level * 0.8)


# kind rounds (Phase 46): arg = [(npc id, journal text, what they say)], talked to in turn.
# kind craft (Phase 16): (recipe id), count = successful combines of it.
def quest(qid, name, giver, level, zone, kind, arg, count=1, xp=0.35, coin=None, faction=None, prereqs=None, items=None,
          choices=None, offer="", done="", step_text="", say="", min_level=None, max_level=None, turn_in=None):
    Q.append(dict(id=qid, name=name, giver=giver, level=level, zone=zone, kind=kind, arg=arg, count=count, xp=xp,
                  coin=coin if coin is not None else coin_for(level), faction=faction or {}, prereqs=prereqs or [],
                  items=items or [], choices=choices or [], offer=offer, done=done, step_text=step_text, say=say, min_level=min_level,
                  max_level=max_level, turn_in=turn_in))


def chest(tier: int) -> list[str]:
    """Phase 59: a boss's reward is a choice of a chest piece in each kind of armor."""
    return [f"{kind}_t{tier}_chest" for kind in ("cloth", "leather", "chain", "plate")]


# 1-15
quest("emberglade_vermin", "Vermin in the Glade", "captain_brack", 2, "emberglade", "kill", ["rat", "beetle"], 8, faction={"emberhold_watch": 20},
      offer="Rats and beetles are eating the farmers out of the Emberglade, east of the gate. Thin them out: eight should do it.",
      done="Good work. The farmers will sleep easier.")
quest("emberglade_skulks", "Skulks on the Road", "captain_brack", 5, "emberglade", "kill", ["skulk", "brigand"], 6, faction={"emberhold_watch": 30},
      offer="Skulk raiders have been ambushing carts on the glade road. Put six of them down.", done="That will teach them to rob the Emberhold road.")
quest("tansys_carapaces", "Beetle Shells for Tansy", "mother_tansy", 4, "emberglade", "collect", "beetle_carapace", 4,
      offer="Bring me four beetle carapaces from the Emberglade, dearie. I grind them for my knees.", done="Lovely, lovely. My knees thank you.")
quest("tansys_whiskers", "Whiskers and Wisdom", "mother_tansy", 3, "emberglade", "collect", "rat_whisker", 5,
      offer="Five rat whiskers, if you please. Do not ask what for.", done="Perfect. Now, do not ask.")
quest("letter_to_thornwood", "A Letter to Thornwood", "scholar_wenlow", 3, "thornwood", "deliver", ("sealed_letter", "elder_mirrin"),
      offer="Carry this letter to Elder Mirrin in Thornwood. The waystone keeper can send you, or walk if you have the legs.",
      say="Ah, Wenlow's hand. I shall write back at once.", done="Mirrin's reply is on its way? Splendid.", step_text="Deliver the letter to Elder Mirrin in Thornwood")
quest("reply_from_thornwood", "The Briar-bound Reply", "elder_mirrin", 4, "cragmouth", "deliver", ("briar_reply", "marshal_durga"),
      prereqs=["letter_to_thornwood"], offer="Take my reply on to Marshal Durga in Cragmouth. She must hear it too.",
      say="Thornwood's word, at last. Here: Cragmouth's seal, for Wenlow.", done="", step_text="Carry Mirrin's reply to Marshal Durga in Cragmouth")
quest("the_three_seals", "The Three Seals", "marshal_durga", 5, "emberhold", "deliver", ("stone_seal", "scholar_wenlow"),
      prereqs=["reply_from_thornwood"], offer="Bring Cragmouth's seal back to Scholar Wenlow in Emberhold. Three cities, one accord.",
      say="All three seals! The accord is renewed. You have done the realm a quiet service.", done="", step_text="Bring the stone seal to Scholar Wenlow",
      xp=0.8, faction={"emberhold_watch": 40, "thornwood_wardens": 40, "cragmouth_guard": 40})
# Phase 46: the porters' errands: a walk round each city's services for a newcomer, and parcels lost on the road outside.
quest("emberhold_rounds", "Bram's Morning Round", "emberhold_carrier", 1, "emberhold", "rounds", [
          ("emberhold_provisioner_brannigan", "Ask Provisioner Dunmore what he is short of",
           "Bram sent you? Tell him flour and lamp oil. If you leave the gate, take food, water and bandages. I sell all three."),
          ("emberhold_banker_odell", "Ask Banker Hollis Marr for the day's letters",
           "No letters today. New here? What you put in the bank is safe, whatever becomes of you outside the walls."),
          ("emberhold_soulbinder", "Ask Soulbinder Hathra if anything needs carrying",
           "Nothing for Bram. But for you, perhaps: bind your soul here, and it is here you will wake if you fall.")],
      xp=0.5, coin=15, faction={"emberhold_watch": 10}, items=[("linen_bandage", 5), ("trail_rations", 5)],
      offer="Three calls to make before noon, and one pair of legs. See Dunmore the provisioner, Marr at the bank and Hathra the soulbinder for me? "
            "You'll know your way round by the end of it.",
      done="Flour, lamp oil, no letters, nothing from Hathra. That's my morning back. Here, for the road.")
quest("emberhold_parcels", "Lost on the Glade Road", "emberhold_carrier", 4, "emberglade", "gather", ("lost_parcel", ["skulk", "brigand"]), 4,
      prereqs=["emberhold_rounds"], faction={"emberhold_watch": 20}, items=[("small_sack", 1)],
      offer="A whole cart of parcels, gone on the glade road! Skulks and brigands, they take anything with string on it. Find four and I can look folk in the eye again.",
      done="That's the miller's, that's the widow Harn's... all four. You've saved my good name. Have a sack, I've plenty.")
quest("thornwood_rounds", "Osric's Long List", "thornwood_carrier", 1, "thornwood", "rounds", [
          ("thornwood_provisioner_brannigan", "Ask Forager Penrith what came in this morning",
           "Tell Osric: berries, and not many. You should carry food and water under the trees. It is a poor thing to be hungry and lost."),
          ("thornwood_banker_odell", "Ask Vaultkeeper Elowen for the sealed box",
           "The box is not ready. While you are here: the roots keep whatever you leave with me, for as long as you like."),
          ("thornwood_soulbinder", "Ask Soulbinder Ilyra for her answer",
           "My answer to Osric is still no. To you: let me bind your soul here, and the Heartwood will call you back if you fall.")],
      xp=0.5, coin=15, faction={"thornwood_wardens": 10}, items=[("linen_bandage", 5), ("trail_rations", 5)],
      offer="Penrith the forager, Elowen at the vault, Ilyra the soulbinder. Three calls, and they are never near each other. Would you make them for me?",
      done="No box, few berries, and Ilyra says no. Well, I asked. Thank you, that was kindly done.")
quest("thornwood_parcels", "Parcels in the Briar", "thornwood_carrier", 4, "briarwatch_wood", "gather", ("lost_parcel", ["skulk", "brigand"]), 4,
      prereqs=["thornwood_rounds"], faction={"thornwood_wardens": 20}, items=[("small_sack", 1)],
      offer="I was robbed in Briarwatch Wood, in daylight. Four parcels, none of them mine to lose. The brigands and the skulks will have them.",
      done="All four, and hardly torn. Folk will have their letters after all. Take this sack; it has been lucky for me, mostly.")
quest("cragmouth_rounds", "Greta's Stairs", "cragmouth_carrier", 1, "cragmouth", "rounds", [
          ("cragmouth_provisioner_brannigan", "Ask Quartermaster Dorga how many barrels",
           "Six barrels, tell her. And you: nobody goes out of the jaw without food, water and bandages. Not twice, anyway."),
          ("cragmouth_banker_odell", "Ask Coffermaster Grond if the strongbox is mended",
           "Mended, and heavier than before. Keep what you treasure here. The mountain has never been robbed."),
          ("cragmouth_soulbinder", "Ask Soulbinder Thane Morrow about the lamps",
           "The lamps can wait. Can you? Bind your soul here, and if the hills kill you, you will wake by my fire.")],
      xp=0.5, coin=15, faction={"cragmouth_guard": 10}, items=[("linen_bandage", 5), ("trail_rations", 5)],
      offer="My knees have done these stairs for thirty years. Do three calls for me: Dorga the quartermaster, Grond the coffermaster, Morrow the soulbinder.",
      done="Six barrels, a heavy box and lamps that can wait. My knees thank you, and so do I.")
quest("cragmouth_parcels", "The Pass Parcels", "cragmouth_carrier", 4, "cragfoot_hills", "gather", ("lost_parcel", ["skulk", "brigand"]), 4,
      prereqs=["cragmouth_rounds"], faction={"cragmouth_guard": 20}, items=[("small_sack", 1)],
      offer="My mule came home from the Cragfoot Hills without its load. Skulks, by the smell. Bring me back four parcels and I will forgive the mule.",
      done="Four! The mule is forgiven. So are you, whatever it was. Here, this sack is better than it looks.")
quest("warren_bones", "Bones Beneath the Glade", "captain_brack", 8, "rattlebone_warren", "kill", ["skeleton"], 8, faction={"emberhold_watch": 30},
      offer="Something is digging up the old battlefield. The Rattlebone Warren, in the east of the glade. Break eight of the dead.",
      done="Eight fewer. But something commands them.")
quest("warren_ghouls", "What Eats the Dead", "captain_brack", 9, "rattlebone_warren", "kill", ["barrow_ghoul"], 5, faction={"emberhold_watch": 30}, prereqs=["warren_bones"],
      offer="Your bones had tooth-marks on them. There are ghouls in the Warren, further down. Go back with somebody, and put five of them where they belong.",
      done="Five. I will not ask what they had been eating. Sleep well, if you can.", step_text="Slay 5 barrow ghouls in the Rattlebone Warren")
# Phase 78: from each city something to do at every level to the tenth.
quest("emberglade_shells", "The Miller's Wall", "mother_tansy", 6, "emberglade", "kill", ["stonehide_beetle"], 4, faction={"emberhold_watch": 15},
      offer="Stonehides have dug under the miller's wall, and he is a cousin of mine. Four of the brutes, dearie. Mind your toes, they are heavier than they look.",
      done="The wall is still up! He will send me flour, and I will send you some of what I make with it.", step_text="Slay 4 stonehide beetles in the Emberglade")
quest("emberglade_plague", "Sick Rats", "mother_tansy", 7, "emberglade", "kill", ["plague_rat"], 6, faction={"emberhold_watch": 20},
      offer="These are not my nice whiskery rats. These are sick, and they make everything else sick. Six of them, and wash your hands after. Promise me.",
      done="Hands. Show me. ...Good. You have saved more folk than you will ever hear about.", step_text="Slay 6 plague rats in the Emberglade")
quest("emberglade_cutpurses", "Knives on the Road", "captain_brack", 8, "emberglade", "kill", ["cutpurse"], 6, faction={"emberhold_watch": 30},
      offer="Skulks rob carts because they are hungry. The cutpurses do it because it is easy. Make it hard. Six of them.",
      done="Six fewer knives. The carts will roll, and I will sleep.", step_text="Slay 6 cutpurses in the Emberglade")
quest("briar_spiders", "Webs on the Path", "ranger_tavish", 2, "briarwatch_wood", "kill", ["spider"], 8, faction={"thornwood_wardens": 20},
      offer="The spiderlings have spun right across the path again. Eight of them, and people can walk to market without wearing it.",
      done="A clear path. You would not think it is worth so much, until you have had one down your collar.", step_text="Slay 8 spiderlings in Briarwatch Wood")
quest("briar_piglets", "Rooting in the Old Graves", "elder_mirrin", 3, "briarwatch_wood", "kill", ["boar"], 6, faction={"thornwood_wardens": 20},
      offer="The wild pigs have been digging where our oldest sleep. I am fond of pigs. I am fonder of my grandmother. Six of them, please.",
      done="She thanks you. She was always polite.", step_text="Slay 6 wild piglets in Briarwatch Wood")
quest("briar_skulks", "Eyes in the Thicket", "warden_sael", 5, "briarwatch_wood", "kill", ["skulk"], 8, faction={"thornwood_wardens": 25},
      offer="Skulks watch the road from the thickets, and count us. Take eight away, and let them count that.",
      done="They have moved their camp back a mile. That is worth more than eight.", step_text="Slay 8 skulks in Briarwatch Wood")
quest("briar_charms", "What the Skulks Carry", "elder_mirrin", 6, "briarwatch_wood", "collect", "skulk_charm", 4, faction={"thornwood_wardens": 20},
      offer="Every skulk wears a charm, and no two are alike. I believe they are names. Bring me four, and I will try to read them.",
      done="This one says 'brother of'. ...I had hoped to be wrong about them.", step_text="Bring 4 skulk charms to Elder Mirrin")
quest("cragfoot_rooks", "Rooks on the Rope", "brother_hamm", 2, "cragfoot_hills", "kill", ["hill_rook", "burrow_beetle"], 8, faction={"cragmouth_guard": 20},
      offer="The rooks peck through our bell-rope and the beetles gnaw through the bell-post. Between them the Deep Flame has not been rung in for a week. Eight, of either.",
      done="Listen. ...There. That is the first bell since the thaw. Thank you.", step_text="Slay 8 hill rooks or burrow beetles in the Cragfoot Hills")
quest("cragfoot_shells", "Lamp-Black", "prospector_gill", 3, "cragfoot_hills", "collect", "beetle_carapace", 4, faction={"cragmouth_guard": 15},
      offer="Beetle shell burns to the best lamp-black there is. Four good carapaces, and I can see what I am digging.",
      done="Oh, these will burn beautifully. Do not stand downwind.", step_text="Bring 4 beetle carapaces to Prospector Gill")
quest("cragfoot_stonehides", "Something in the Shaft", "prospector_gill", 6, "cragfoot_hills", "kill", ["stonehide_beetle", "carrion_crow"], 6, faction={"cragmouth_guard": 20},
      offer="I had a shaft. Now stonehides have a shaft, with crows waiting on top for whoever goes to argue. Six of them, and it is mine again.",
      done="My shaft! It is a bit... chewed. But it is mine.", step_text="Slay 6 stonehide beetles or carrion crows in the Cragfoot Hills")
quest("cragfoot_wolves", "Wolves at the Pass", "marshal_durga", 7, "cragfoot_hills", "kill", ["wolf"], 6, faction={"cragmouth_guard": 30},
      offer="The mule trains will not go through while the grey wolves hunt there, and I am tired of eating turnips. Six wolves.",
      done="Meat by the week's end, then. You have friends in every kitchen in this mountain.", step_text="Slay 6 grey wolves in the Cragfoot Hills")
quest("cragfoot_brother", "The Dead Are Walking", "brother_hamm", 8, "emberhold", "rounds", [
          ("captain_brack", "Take Brother Hamm's warning to Captain Brack in Emberhold",
           "The Deep Flame showed him bones that walk, did it? It showed him right. The Rattlebone Warren, east of my gate. Will you go and look?")],
      turn_in="captain_brack", max_level=20,
      offer="I saw it in the Flame: bones, getting up, under a green hill. That is Emberhold's glade. The waystone will take you. Tell Captain Brack, and do as he asks.",
      done="Tell Hamm that I believe him. And then go and do something about it, because I have nobody else to send.")
quest("briar_warning", "A Sound of Rattling", "elder_mirrin", 8, "emberhold", "rounds", [
          ("captain_brack", "Take Elder Mirrin's warning to Captain Brack in Emberhold",
           "She can hear it from there? Gods. It is the Rattlebone Warren, east of my gate. I need somebody to go down.")],
      turn_in="captain_brack", max_level=20,
      offer="The Heartwood hears it through its roots: something rattling, under the Emberglade, and it is not the wind. Take the waystone to Emberhold and warn Captain Brack.",
      done="If the trees are worried, so am I. Go down and see. Take somebody with you.")
# (And on, into the fens between them.)
for _qid, _giver, _offer in (
        ("fens_from_emberhold", "captain_brack", "You have outgrown my glade. North of it lie the Saltmarsh Fens, and Fenwatcher Orla, who holds them more or less by herself. She will not ask for help. Go anyway."),
        ("fens_from_thornwood", "ranger_tavish", "You move well now. Too well for Briarwatch. East of it are the Saltmarsh Fens, and a friend of mine, Orla, who watches them. I would sleep better if she had somebody with her."),
        ("fens_from_cragmouth", "marshal_durga", "The hills are too small for you. West of them it is all bog: the Saltmarsh Fens. There is a Fenwatcher there, Orla. Stubborn as a rock. I like her. Go and be useful.")):
    quest(_qid, "Into the Fens", _giver, 9, "saltmarsh_fens", "rounds", [
              ("fenwatcher_orla", "Find Fenwatcher Orla in the Saltmarsh Fens", "Somebody sent you? Hm. Well, you are here, and your boots are already ruined. You may as well stay.")],
          turn_in="fenwatcher_orla", max_level=20, xp=0.3, offer=_offer,
          done="I do not need help. ...There are eight herons, though, that I would not miss.")
quest("the_rattle_king", "The Rattle King", "captain_brack", 11, "rattlebone_warren", "boss", "the_rattle_king", prereqs=["warren_bones"], xp=0.7,
      faction={"emberhold_watch": 60}, choices=chest(2),
      offer="The dead have a king, they say: the Rattle King, in the deepest pit of the warren. End him.", done="The Rattle King, broken at last. Take this, with the Watch's thanks.")
quest("briarwatch_wolves", "Wolves of Briarwatch", "warden_sael", 7, "briarwatch_wood", "kill", ["wolf"], 6, faction={"thornwood_wardens": 25},
      offer="Wolves and worse are running bold in Briarwatch Wood, north of our gate. Cull six.", done="The wood is quieter. Thank you.")
quest("briarwatch_brigands", "Thieves in the Wood", "warden_sael", 8, "briarwatch_wood", "kill", ["brigand"], 6, faction={"thornwood_wardens": 30},
      offer="Brigands have made camp in Briarwatch. The wood will not have them. Nor will I.", done="Well struck.")
quest("tavish_trinkets", "Stolen Trinkets", "ranger_tavish", 8, "briarwatch_wood", "collect", "stolen_trinket", 4,
      offer="The brigands rob pilgrims of their charms. Bring back four of them and I will see them returned.", done="Every one of these is someone's grandmother's. Bless you.")
quest("cragfoot_skulks", "The Skulk Problem", "marshal_durga", 5, "cragfoot_hills", "kill", ["skulk"], 10, faction={"cragmouth_guard": 30},
      offer="Ten skulks, from the Cragfoot Hills below the gate. Bring me ten fewer skulks.", done="Ten fewer skulks. A fine evening's work.")
quest("gills_shells", "Gill's Charm Collection", "prospector_gill", 4, "cragfoot_hills", "collect", "skulk_charm", 3,
      offer="Skulks carry little charms. I collect them. Three, and I will make it worth your while.", done="Hah! A fine set.")
quest("fen_mirefolk", "Scales in the Fen", "fenwatcher_orla", 12, "saltmarsh_fens", "kill", ["mirefolk", "brigand"], 8, faction={"thornwood_wardens": 25},
      offer="Mirefolk are crossing the fens at night, raiding the boardwalk camps. Drive eight of them back into the water.", done="They will think twice.")
quest("fen_idols", "The Serpent Idols", "fenwatcher_orla", 13, "saltmarsh_fens", "gather", ("mirefolk_idol", ["mirefolk"]), 3,
      offer="The mirefolk carry idols of their serpent god. Bring me three; I want to know what they worship.", done="So it is true. They worship something in the Hollow.")
quest("the_mirefang", "Mirefang", "fenwatcher_orla", 17, "mirefang_hollow", "boss", "mirefang", prereqs=["fen_idols"], xp=0.7, faction={"thornwood_wardens": 60},
      offer="Their god is real: a serpent grown huge in the drowned cave they call Mirefang Hollow, in the west of the fens. Kill it.",
      done="The Mirefang is dead? Then the fens may be ours again.", choices=chest(3))
quest("fen_birds", "Herons of Ill Omen", "fenwatcher_orla", 10, "saltmarsh_fens", "kill", ["bird", "rat"], 8,
      offer="Herons and crows pick at the dead in the fens and carry the sickness. Eight of them, please.", done="Thank you. The camp cook is relieved.")
# 15-30
quest("shore_serpents", "Serpents of the Shore", "keeper_lowell", 18, "duskmere_shore", "kill", ["snake", "mirefolk"], 10,
      offer="The shore crawls with serpents since the Bastion sank. Ten of them, and the fishers can work again.", done="The fishers send their thanks, and a little coin.")
quest("lens_shards", "The Broken Lens", "keeper_lowell", 19, "duskmere_shore", "gather", ("lens_shard", ["snake", "mirefolk", "brigand"]), 4,
      offer="The great lens shattered when the light failed. The shore folk have picked over the shards; take four back from them.", done="Four. It is a start. One day the light will shine again.")
quest("the_drowned_admiral", "The Drowned Admiral", "keeper_lowell", 24, "sunken_bastion", "boss", "admiral_grell", prereqs=["lens_shards"], xp=0.7,
      offer="Admiral Grell went down with the Bastion, and he still keeps its watch. The fort lies in the east of the shore. Give him rest.",
      done="Rest, old admiral. Thank you, friend.", choices=chest(4))
quest("redrock_ogres", "The Ogre Clans", "keeper_lowell", 23, "redrock_badlands", "kill", ["giant", "golem"], 8,
      offer="The Redrock ogres are pushing toward the shore. East of here, in the badlands. Push back: eight of them.", done="The badlands will be quieter.")
quest("the_cinder_foreman", "The Cinder Foreman", "keeper_lowell", 27, "cinderdeep_mines", "boss", "the_cinder_foreman", prereqs=["redrock_ogres"], xp=0.7,
      offer="The ogres work slaves in the Cinderdeep Mines, in the badlands' far corner, under a brute they call the Foreman. Break his whip.",
      done="Free, all of them. You did a good thing.", choices=chest(4))
quest("hollowpine_treants", "The Waking Trees", "elder_mirrin", 23, "hollowpine_forest", "kill", ["treant", "spider"], 8, faction={"thornwood_wardens": 40},
      offer="The trees of Hollowpine are waking angry, and spiders nest in them. West of the Duskmere. Calm eight, any way you can.", done="The forest sighs. Thank you.")
quest("gloomfen_horrors", "Horrors of the Gloomfen", "brother_hamm", 26, "gloomfen_bog", "kill", ["horror", "treant", "spider"], 8, faction={"cragmouth_guard": 40},
      offer="North of Hollowpine lies the Gloomfen, where horrors breed in the black water. Eight fewer, and the Flame will be pleased.", done="The Flame is pleased.")
quest("the_pale_abbot", "The Pale Abbot", "brother_hamm", 33, "hollowmere_crypts", "boss", "the_pale_abbot", prereqs=["gloomfen_horrors"], xp=0.8,
      faction={"cragmouth_guard": 60}, offer="Beneath the Gloomfen sleeps the abbey of Hollowmere, and its abbot does not sleep at all. End his vigil.",
      done="The abbot rests. The Flame thanks you, and so do I.", choices=chest(5))
# 30-45
quest("steppe_cultists", "Ash on the Wind", "outrider_vashti", 33, "shattered_steppe", "kill", ["cultist", "knight"], 10,
      faction={"emberhold_watch": 30, "thornwood_wardens": 30, "cragmouth_guard": 30},
      offer="The Ashen Cult is gathering on the steppe. Ten of their faithful, and their rites will falter.", done="Their fires are fewer tonight.")
quest("steppe_wolves", "The Plains Hunters", "outrider_vashti", 31, "shattered_steppe", "kill", ["wolf", "bird"], 10,
      offer="The plains stalkers are taking our horses. Ten of them.", done="The herd is safe. For now.")
# Phase 35: a mount as a quest reward. The outriders raise drakelings from the steppe drakes' eggs.
quest("steppe_brood", "Thinning the Brood", "outrider_vashti", 32, "shattered_steppe", "kill", ["drake"], 8,
      offer="The drakelings hunt our horses on the open steppe. Thin the brood, eight of them, and I will tell you what we do with their eggs.",
      done="Good. Now you have seen how fast they are. Imagine one that answered to you.")
quest("drakeling_eggs", "A Drakeling of Your Own", "outrider_vashti", 34, "shattered_steppe", "gather", ("drakeling_egg", ["drake"]), 3,
      prereqs=["steppe_brood"], xp=0.6, items=[("steppe_drakeling_harness", 1)],
      offer="Bring me three drakeling eggs, still warm, from the drakes on the steppe. Raise one with us and it will carry you anywhere under the sky.",
      done="Three, and all of them kicking. This one hatched while you were away. It already knows your smell: take its harness.")
quest("the_storm_herald", "The Storm Herald", "outrider_vashti", 41, "stormspire_ruins", "boss", "the_storm_herald", prereqs=["steppe_cultists"], xp=0.8,
      offer="Their leader calls the lightning from the Stormspire Ruins, in the steppe's far corner. Silence the Storm Herald.",
      done="The storm breaks. Well done.", choices=chest(6))
quest("frost_essences", "Essence of Frost", "outrider_vashti", 39, "frostveil_tundra", "gather", ("frost_essence", ["wraith", "wolf", "giant"]), 4,
      offer="North of the steppe, the Frostveil's creatures carry a cold that never melts. Bring me four essences; the alchemists pay well.", done="Cold as the grave. Perfect.")
quest("the_root_mother", "The Root Mother", "outrider_vashti", 46, "gloomroot_caverns", "boss", "the_root_mother", prereqs=["frost_essences"], xp=0.8,
      offer="Beneath the Frostveil, warm caves; in them, roots; at their heart, something that feeds. Kill the Root Mother.",
      done="The roots wither. The tundra will freeze clean again.", choices=chest(6))
quest("cinder_cores", "Cores of the Cinderspire", "outrider_vashti", 41, "cinderspire_wastes", "gather", ("cinder_core", ["imp", "beetle", "cultist"]), 4,
      offer="East of the steppe, the Cinderspire's creatures burn from within. Four of their cores, and our forges will never go cold.", done="Still burning. Wonderful.")
quest("cinder_zealots", "The Burning Faithful", "outrider_vashti", 42, "cinderspire_wastes", "kill", ["cultist", "drake"], 10,
      offer="The cult's zealots keep their fires in the Cinderspire Wastes. Ten of them.", done="The wastes burn a little less.")
# 45-60
quest("ashen_trolls", "Trolls of the Ash", "ashwarden_kell", 48, "ashen_reach", "kill", ["giant", "drake"], 10,
      offer="Trolls and wyrmlings hunt the ash between here and the Stormcrown. Ten of them.", done="Ten fewer. The reach thanks you.")
quest("ashen_dead", "The Deathless Vigil", "ashwarden_kell", 49, "ashen_reach", "kill", ["skeleton", "knight", "wraith", "cultist"], 10,
      faction={"emberhold_watch": 30, "thornwood_wardens": 30, "cragmouth_guard": 30},
      offer="The deathless keep their vigil across the reach. Break ten of them.", done="Ten more at rest.")
quest("high_priest_vaurn", "High Priest Vaurn", "ashwarden_kell", 53, "deathless_sanctum", "boss", "high_priest_vaurn", prereqs=["ashen_dead"], xp=0.8,
      offer="The Deathless Sanctum lies in the east of the reach. Its high priest would make the whole realm deathless. Stop him.",
      done="Vaurn is dead. Truly dead. I did not think it could be done.", choices=chest(7))
quest("the_obsidian_tyrant", "The Obsidian Tyrant", "ashwarden_kell", 58, "obsidian_citadel", "boss", "the_obsidian_tyrant", prereqs=["high_priest_vaurn"],
      xp=1.0, offer="The Obsidian Citadel, in the west of the reach: a fortress of black glass, and a tyrant who rules it. Gather a raid. Break him.",
      done="The citadel is shattered. The realm will sing of this.", choices=chest(8))
quest("stormcrown_drakes", "Drakes Above the Clouds", "ashwarden_kell", 56, "stormcrown_peaks", "kill", ["drake", "golem", "bird"], 10,
      offer="North of the reach, the Stormcrown. The Emberwyrm's children nest on its peaks. Ten of them.", done="Ten. The mother will notice.")
quest("the_emberwyrm", "The Emberwyrm", "ashwarden_kell", 60, "emberwyrm_lair", "boss", "the_emberwyrm", prereqs=["stormcrown_drakes"], xp=1.0,
      faction={"emberhold_watch": 100, "thornwood_wardens": 100, "cragmouth_guard": 100},
      offer="She sleeps in the burning heart of the Stormcrown, on a hoard a thousand years old. The Emberwyrm. Gather everyone you trust.",
      done="The Emberwyrm is slain. The fires that scarred the reach are cold at last. You are a legend.", choices=chest(8))


# Phase 86: each city's deed-keeper sends a newcomer with a little coin to the furnisher, who gives them something to begin with.
for _hub, _carry, _offer, _say, _done in (
        ("emberhold", [("straw_pallet", 1), ("small_chest", 1)],
         "You sleep in your boots, do you not? I can always tell. Before you buy a roof, have something to put under it. Talk to Odo Plumley, up the street. Say Tamsin sent you.",
         "Tamsin sent you! Then you will be wanting a room soon. Here: a straw pallet and a little chest. Nobody has ever been sorry to own a chest.",
         "Now you own a bed and have nowhere to put it. That is how it begins. Come and see me when the purse allows: the Garret is five silver a stair, more or less."),
        ("thornwood", [("woven_rug", 1), ("table_candle", 2)],
         "Everything that sleeps in this wood has made its own nest. You have not. Go and see Liss Merrowood, who can tell you what a room wants first.",
         "A room wants a rug first. Everybody says a bed, and everybody has cold feet. Take this one, and two candles to see it by.",
         "A rug and a candle. That is half of a home. I keep the other half, when you are ready."),
        ("cragmouth", [("plank_stool", 2), ("oak_barrel", 1)],
         "No house, no chair, no table. What do you lean on when you are tired? Go and talk to Hesk Broadbench. Do not let him make you dance.",
         "Dorrin sends me all the strays. Two stools and a barrel: that is a table for two, that is. I proposed over one of those.",
         "Ha! He gave you the barrel. He likes you. I have four walls that would go round it, if you ever want them.")):
    quest(f"{_hub}_hearth", "Something to Begin With", f"{_hub}_deedkeeper", 6, _hub, "rounds", [(f"{_hub}_furnisher", "Talk to the furnisher", _say)], items=_carry, xp=0.2,
          min_level=5, faction={HUB_FACTION[_hub]: 10}, offer=_offer, done=_done)
quest("buried_antlers", "What the Wolves Buried", "artisan_ysolde", 9, "briarwatch_wood", "gather", ("buried_antler", ["wolf"]), 4,
      items=[("mounted_antlers", 1)], faction={"thornwood_wardens": 10},
      offer="A stag sheds the finest thing it owns every winter, and the wolves of Briarwatch bury it like a bone. Bring me four antlers. I will make them into something, and one of the somethings is yours.",
      done="Look at that curve. No chisel did that. Here, yours, on a board of yew. Tell people it was eleven feet tall. I always do.")

# Phase 16: crafting chains. (tradeskill, giver, hub, first: (id, name, level, recipe, count, offer, done),
# second: (...)); the first rewards volume II of the tradeskill's recipe book, the second volume III.
CRAFT_CHAINS = [
    ("smithing", "artisan_corwin", "emberhold",
     ("craft_copper_bars", "Fire and Copper", 3, "copper_bar", 5,
      "Every smith starts at the same place: ore, coal, and a hot forge. Smelt me five copper bars, and I will give you something to read.",
      "Good, even bars. Take this folio: it holds what comes after copper."),
     ("craft_iron_bars", "Iron Will", 15, "iron_bar", 3,
      "Copper bends. Iron holds. Read the folio I gave you, then smelt three iron bars at the forge.",
      "Iron, and well smelted. You have earned the next volume.")),
    ("cooking", "artisan_corwin", "emberhold",
     ("craft_bread_dough", "Bread for the Yard", 2, "bread_dough", 3,
      "The yard works on its stomach. Knead three batches of bread dough at the oven.",
      "Proper dough. The forge-hands thank you, and so do I. Here, a book of better dishes."),
     ("craft_meat_stock", "A Good Stock", 10, "meat_stock", 3,
      "A cook is only as good as their stock. The recipe is in the book I gave you; make three pots of it.",
      "Rich and clear. You have the knack. Take the next volume.")),
    ("tailoring", "artisan_ysolde", "thornwood",
     ("craft_linen_bolts", "Linen from Flax", 2, "linen_bolt", 4,
      "Weave four bolts of linen at the loom. The flax is sold by the yard's supplier.",
      "Tight, even weave. These patterns will take you further."),
     ("craft_wool_bolts", "Wool for Winter", 12, "wool_bolt", 3,
      "Winter comes to the wood as surely as anywhere. Read the pattern book and weave me three bolts of wool.",
      "Warm work, well done. Here is the next pattern book.")),
    ("fletching", "artisan_ysolde", "thornwood",
     ("craft_ashwood_shafts", "Straight and True", 2, "ashwood_shafts", 4,
      "An arrow is only as true as its shaft. Shape ashwood shafts at the fletching bench, four times over.",
      "Straight as a warden's word. Take these notes; they hold better work."),
     ("craft_fletched_arrows", "Feathers and Steel", 12, "fletched_arrows", 2,
      "Now fletch them properly. The notes I gave you show how: make two bundles of fletched arrows.",
      "These would fly true in a gale. You have earned the next volume.")),
    ("woodworking", "artisan_ysolde", "thornwood",
     ("craft_ashwood_planks", "Along the Grain", 3, "ashwood_planks", 3,
      "A branch wants to be a branch. To be a plank it has to be asked with a saw. The workbench is beside the furnisher, on the gate road: three times, and cut along the grain.",
      "Flat, and nobody is bleeding. Here are some drawings. Start with a stool: a stool forgives."),
     ("craft_yew_planks", "Stubborn as Yew", 14, "yew_planks", 3,
      "Yew does not split where you tell it. It splits where it likes, and one learns to like it too. The drawings show how. Saw it three times.",
      "See how the red runs through it? Somebody will eat breakfast off that for forty years. Take the next drawings.")),
    ("brewing", "artisan_dunmar", "cragmouth",
     ("craft_minor_draughts", "A Healer's Start", 3, "minor_draught", 3,
      "Silverleaf, a vial, and patience. Brew three minor draughts at the vat and bring your skill back to me.",
      "Clear and strong. Here, my old ledger: the next recipes are in it."),
     ("craft_lesser_tonics", "Tonic for the Deep", 12, "lesser_tonic", 3,
      "The miners need their tonics. The recipe is in the ledger; brew three lesser tonics.",
      "The deep crews will drink to you. Take the next volume.")),
    ("jewelcraft", "artisan_dunmar", "cragmouth",
     ("craft_cut_agates", "The First Facet", 5, "cut_agate", 2,
      "Cut two agates at the jeweler's bench. Skulks and brigands carry the rough stones, if you cannot find any yourself.",
      "Clean facets. You have a jeweller's eye. This codex will sharpen it."),
     ("craft_cut_garnets", "Garnet Fire", 16, "cut_garnet", 2,
      "Garnets are harder to cut and harder to find. Read the codex, then cut two of them.",
      "They burn like coals in the light. The next volume is yours.")),
]
CRAFT_STATIONS = {"smithing": "forge", "cooking": "oven", "tailoring": "loom", "fletching": "fletching bench", "brewing": "brewing vat",
                  "jewelcraft": "jeweler's bench", "woodworking": "workbench"}
for _ts, _giver, _hub, _first, _second in CRAFT_CHAINS:
    for _vol, (_qid, _name, _lvl, _recipe, _count, _offer, _done) in ((2, _first), (3, _second)):
        quest(_qid, _name, _giver, _lvl, _hub, "craft", _recipe, _count, xp=0.25, faction={HUB_FACTION[_hub]: 10},
              prereqs=[_first[0]] if _vol == 3 else None, items=[(f"{_ts}_book_{_vol}", 1)], offer=_offer, done=_done,
              step_text=f"Make {_recipe.replace('_', ' ')} at the {CRAFT_STATIONS[_ts]}, {_count} times")


def step_mobs(zones: dict, mobs: dict, zone_id: str, names: list[str], w: str) -> list[str]:
    """Phase 59: mob ids for a frontier step: families that spawn in the zone, and mobs by id."""
    out = [n for n in names if n in mobs]
    for fam in [n for n in names if n not in mobs]:
        ids = family_mobs(zones, mobs, zone_id, [fam])
        if not ids:
            sys.exit(f"gen_quests: {w}: no {fam} spawns in {zone_id}")
        out += ids
    return sorted(set(out))


def frontier_step(zones: dict, mobs: dict, step: tuple, w: str) -> dict:
    kind, zone, arg, count, text = step
    if kind == "kill":
        return {"type": "kill", "mobs": step_mobs(zones, mobs, zone, arg, w), "count": count, "text": text}
    if kind == "gather":
        item, names, chance = arg
        return {"type": "collect", "item": item, "count": count, "drops_from": step_mobs(zones, mobs, zone, names, w), "chance": chance, "text": text}
    if kind == "collect":
        return {"type": "collect", "item": arg, "count": count, "text": text}
    if kind == "talk":
        npc, say = arg
        return {"type": "talk", "npc": npc, "text": text, "say": say}
    sys.exit(f"gen_quests: {w}: unknown step kind '{kind}'")


GEAR_NOUN = {"back": "a cloak", "finger": "a ring", "neck": "a necklace", "face": "a mask", "ear": "an earring", "waist": "a belt", "wrist": "a bracelet", "shoulders": "a mantle"}


def frontier(zones: dict, mobs: dict) -> list[dict]:
    """Phase 59: the outposts' quests, then each board's bounties and its trade of seals for gear."""
    out = []
    for q in FRONTIER:
        accepted, progress = GIVER_WORDS[q["giver"]]
        qd = {"id": q["id"], "name": q["name"], "giver": q["giver"], "level": q["level"]}
        if q["prereqs"]:
            qd["prereqs"] = q["prereqs"]
        qd |= {"zone": q["zone"], "offer": q["offer"], "accepted": accepted, "progress": progress, "complete": q["done"]}
        if "letter" in q:
            item, to, text, say = q["letter"]
            qd["give"] = [{"item": item, "count": 1}]
            qd["steps"] = [{"type": "deliver", "npc": to, "item": item, "text": text, "say": say}]
            qd["turn_in"] = to
            qd["progress"] = "Have you something for me?"
        else:
            qd["steps"] = [frontier_step(zones, mobs, s, q["id"]) for s in q["steps"]]
        qd["rewards"] = {"xp": q["xp"], "coin": coin_for(q["level"])}
        for key, rows in (("items", [{"item": i, "count": n} for i, n in q["items"]]), ("choices", q["choices"]), ("faction", q["faction"])):
            if rows:
                qd["rewards"][key] = rows
        out.append(qd)
    for board, rows in BOUNTIES.items():
        gid, _, _, _, _, tier, _ = BOARDS[board]
        seal, seal_name, _ = SEALS[tier]
        for key, name, level, step, seals, xp, offer in rows:
            out.append({"id": f"bounty_{board}_{key}", "name": f"Bounty: {name}", "giver": gid, "level": level, "daily": True, "zone": step[1], "offer": offer,
                        "accepted": "Your name is on it. Bring me word when it is done.", "progress": "Not done yet? The paper keeps until you are.",
                        "complete": "Done, and witnessed. Here is your pay.",
                        "steps": [frontier_step(zones, mobs, step, f"bounty_{board}_{key}")],
                        "rewards": {"xp": xp, "coin": coin_for(level) // 2, "items": [{"item": seal, "count": seals}]}})
        level = SEAL_LEVEL[tier]
        out.append({"id": f"seals_{board}", "name": f"The Clerk's Chest ({SEAL_PRICE} {tier} seals)", "giver": gid, "level": level, "repeatable": True,
                    "zone": BOARDS[board][2],
                    "offer": f"{SEAL_PRICE} {tier} seals, and you may take one thing from the chest: {GEAR_NOUN[BOUNTY_GEAR[board][0][0]]} or "
                             f"{GEAR_NOUN[BOUNTY_GEAR[board][1][0]]}, for those who cast or for those who fight. Come back with more seals and you may take another.",
                    "accepted": "Count them out for me.", "progress": f"{SEAL_PRICE} {tier} seals. The board pays them, I collect them.",
                    "complete": "All there. The chest is open.",
                    "steps": [{"type": "collect", "item": seal, "count": SEAL_PRICE, "text": f"Bring {SEAL_PRICE} {seal_name}s"}],
                    "rewards": {"xp": 0.0, "choices": [i[0] for _, mystic, martial in BOUNTY_GEAR[board] for i in (mystic, martial)]}})
        out.append({"id": f"keepsakes_{board}", "name": f"The Keepsake Drawer ({KEEPSAKE_PRICE} {tier} seals)", "giver": gid, "level": level, "repeatable": True,
                    "zone": BOARDS[board][2],
                    "offer": f"There is a small drawer, too. Nothing in it for you: these are for whoever walks beside you, if they are a friend. {KEEPSAKE_PRICE} {tier} seals for one, "
                             "to keep them standing, to keep them sharp, or to steady a healer's hands.",
                    "accepted": "Count them out for me.", "progress": f"{KEEPSAKE_PRICE} {tier} seals, and the drawer is yours to look through.",
                    "complete": "All there. Choose well: they will know if you did not.",
                    "steps": [{"type": "collect", "item": seal, "count": KEEPSAKE_PRICE, "text": f"Bring {KEEPSAKE_PRICE} {seal_name}s"}],
                    "rewards": {"xp": 0.0, "choices": [k[0] for k in KEEPSAKES[tier]]}})
    # Phase 65: the mustermasters' chests, the same in each city: tokens of the world events for gear.
    for gid, zone, _, _, _, _, _ in MUSTER_MASTERS:
        for tier, (token, token_name, _, _, _, level) in TOKENS.items():
            nouns = [GEAR_NOUN[slot] for slot, _, _ in MUSTER_GEAR[tier]]
            out.append({"id": f"tokens_{zone}_{tier}", "name": f"The Muster Chest ({TOKEN_PRICE} {token_name}s)", "giver": gid, "level": level, "repeatable": True,
                        "zone": zone,
                        "offer": f"{TOKEN_PRICE} {token_name}s buy one thing out of the chest: {', '.join(nouns[:-1])} or {nouns[-1]}, for those who cast or for those who fight. "
                                 "The heralds call, you go, you come back to me. That is the whole of it.",
                        "accepted": "I will keep the lid up.", "progress": f"{TOKEN_PRICE} {token_name}s. Go when the heralds call: they are given for nothing else.",
                        "complete": "All there. Take what suits you.",
                        "steps": [{"type": "collect", "item": token, "count": TOKEN_PRICE, "text": f"Bring {TOKEN_PRICE} {token_name}s"}],
                        "rewards": {"xp": 0.0, "choices": [i[0] for _, mystic, martial in MUSTER_GEAR[tier] for i in (mystic, martial)]}})
    # Phase 66: the delve-wardens' chests, likewise.
    for zone in WARDENS:
        for tier, (token, token_name, _, _, _, level) in TALLIES.items():
            nouns = [GEAR_NOUN[slot] for slot, _, _ in DELVE_GEAR[tier]]
            plural = token_name[:-1] + "ies"
            out.append({"id": f"tallies_{zone}_{tier}", "name": f"The Delve Chest ({TALLY_PRICE} {plural})", "giver": f"{zone}_delver", "level": level,
                        "repeatable": True, "zone": zone,
                        "offer": f"{TALLY_PRICE} {plural}, and you may take one thing that came up from below: {', '.join(nouns[:-1])} or {nouns[-1]}, for those who cast or "
                                 "for those who fight. Deeper floors pay in more of them. I do not ask what the things are.",
                        "accepted": "I will be here. The stairs may not.", "progress": f"{TALLY_PRICE} {plural}. Every floor you see to the end of pays a few.",
                        "complete": "All there. Take one, and wash your hands.",
                        "steps": [{"type": "collect", "item": token, "count": TALLY_PRICE, "text": f"Bring {TALLY_PRICE} {plural}"}],
                        "rewards": {"xp": 0.0, "choices": [i[0] for _, mystic, martial in DELVE_GEAR[tier] for i in (mystic, martial)]}})
    # Phase 61: and the week's contracts.
    return out + contracts(BOARDS, SEALS, lambda step, w: frontier_step(zones, mobs, step, w), coin_for)


def family_mobs(zones: dict, mobs: dict, zone_id: str, families: list[str]) -> list[str]:
    """Mob ids of these families that spawn in the zone (dungeons: every mob of theirs)."""
    z = zones[zone_id]
    ids = set()
    for s in z.get("spawns", []):
        for mid in (s["mob"], s.get("rare")):
            m = mobs.get(mid or "")
            if m and m.get("family") in families and not m.get("boss"):
                ids.add(m["id"])
    return sorted(ids)


def build(zones: dict, mobs: dict, npcs: list[dict], ability_names: dict[str, str]) -> list[dict]:
    out = first_steps.quests(coin_for)  # Phase 78
    out += class_lessons.quests(coin_for, npcs, ability_names)  # Phase 79
    out += middle_quests.quests(coin_for)  # Phase 80
    out += far_quests.quests(coin_for)  # Phase 81
    out += late_quests.quests(coin_for)  # Phase 83
    out += last_quests.quests(coin_for)  # Phase 84
    for q in Q:
        qd = {"id": q["id"], "name": q["name"], "giver": q["giver"], "level": q["level"]}
        if q["min_level"]:
            qd["min_level"] = q["min_level"]
        if q["max_level"]:
            qd["max_level"] = q["max_level"]
        if q["prereqs"]:
            qd["prereqs"] = q["prereqs"]
        if q["turn_in"]:
            qd["turn_in"] = q["turn_in"]
        qd["zone"] = q["zone"]
        qd["offer"] = q["offer"]
        qd["accepted"] = "Off with you, then."
        qd["progress"] = "Not yet finished? There is no shame in taking your time. There is shame in giving up."
        qd["complete"] = q["done"] or "Well done."
        kind, arg, count = q["kind"], q["arg"], q["count"]
        zname = zones[q["zone"]]["name"]
        if kind == "kill":
            ids = step_mobs(zones, mobs, q["zone"], arg, q["id"])
            if not ids:
                sys.exit(f"gen_quests: {q['id']}: no {arg} spawn in {q['zone']}")
            qd["steps"] = [{"type": "kill", "mobs": ids, "count": count, "text": q["step_text"] or f"Slay {count} in {zname}"}]
        elif kind == "craft":  # Phase 16
            qd["steps"] = [{"type": "craft", "recipe": arg, "count": count, "text": q["step_text"]}]
        elif kind == "rounds":  # Phase 46
            qd["steps"] = [{"type": "talk", "npc": npc, "text": text, "say": say} for npc, text, say in arg]
        elif kind == "collect":
            qd["steps"] = [{"type": "collect", "item": arg, "count": count, "text": q["step_text"] or f"Collect {count} {arg.replace('_', ' ')}s"}]
        elif kind == "gather":
            item, fams = arg
            ids = family_mobs(zones, mobs, q["zone"], fams)
            if not ids:
                sys.exit(f"gen_quests: {q['id']}: nothing in {q['zone']} drops {item}")
            name = next(n for i, n, _ in QUEST_ITEMS if i == item)
            qd["steps"] = [{"type": "collect", "item": item, "count": count, "drops_from": ids, "chance": 0.35,
                            "text": q["step_text"] or f"Gather {count} {name}s in {zname}"}]
        elif kind == "deliver":
            item, npc = arg
            qd["give"] = [{"item": item, "count": 1}]
            qd["steps"] = [{"type": "deliver", "npc": npc, "item": item, "text": q["step_text"], "say": q["say"]}]
            qd["turn_in"] = npc
            qd["complete"] = q["done"] or q["say"] or "Thank you."
        elif kind == "boss":
            boss = mobs[arg]
            qd["steps"] = [{"type": "kill", "mobs": [arg], "count": 1, "text": f"Slay {boss['name']} in {zones[q['zone']]['name']}"}]
        rewards = {"xp": q["xp"], "coin": q["coin"]}
        if q["items"]:
            rewards["items"] = [{"item": i, "count": n} for i, n in q["items"]]
        if q["choices"]:
            rewards["choices"] = q["choices"]
        if q["faction"]:
            rewards["faction"] = q["faction"]
        qd["rewards"] = rewards
        out.append(qd)
    out += frontier(zones, mobs)
    # Epic chains: the summons (a writ to deliver), the trial (shards from a dungeon's depths), the reckoning (its boss).
    classes = json.loads((CONTENT / "classes.json").read_text(encoding="utf-8"))["classes"]
    for cl in classes:
        cid = cl["id"]
        gid, gname, hub, _, _ = EPIC_GIVERS[cid]
        contact, dungeon, boss = EPIC_TRIALS[cid]
        wid, wname = EPICS[cid][0], EPICS[cid][1]
        contact_name = next(g[1] for g in GIVERS if g[0] == contact)
        dz = zones[dungeon]
        depths = sorted(m["id"] for m in mobs.values() if m.get("dungeon") == dungeon and not m.get("boss"))
        bname = mobs[boss]["name"]
        cname = cl["name"]
        base = {"giver": gid, "classes": [cid], "epic": True}
        out.append({"id": f"epic_{cid}_1", "name": f"{cname}'s Calling", "level": 44, "min_level": 44, **base, "zone": zones[next(g[2] for g in GIVERS if g[0] == contact)]["id"],
                    "offer": f"You have grown strong, {cname}. Strong enough, perhaps, for what our order keeps. Carry this writ to {contact_name}; "
                             f"they will know what it means.",
                    "accepted": "Go. Do not open it.", "progress": "The writ is not delivered.",
                    "complete": f"{contact_name} has read it? Then the trials begin.",
                    "give": [{"item": "sealed_writ", "count": 1}],
                    "steps": [{"type": "deliver", "npc": contact, "item": "sealed_writ", "text": f"Bring the writ to {contact_name}",
                               "say": f"A writ from the {cname}s' order... So, they think you are ready. Go back; tell them I agree."},
                              {"type": "talk", "npc": gid, "text": f"Return to {gname}", "say": "Good. Now the real work."}],
                    "rewards": {"xp": 0.3, "coin": 500}})
        out.append({"id": f"epic_{cid}_2", "name": f"The {cname}'s Trial", "level": 47, "min_level": 45, **base, "prereqs": [f"epic_{cid}_1"], "zone": dungeon,
                    "offer": f"In the depths of {dz['name']} lie shards of the power our order's first {cname} wielded. Bring me three.",
                    "accepted": "Three shards. No fewer.", "progress": "Three shards. I can wait.", "complete": "Three. Feel how they hum together?",
                    "steps": [{"type": "collect", "item": "ancient_shard", "count": 3, "drops_from": depths, "chance": 0.15,
                               "text": f"Gather 3 Ancient Shards in {dz['name']}"}],
                    "rewards": {"xp": 0.4, "coin": 1000}})
        out.append({"id": f"epic_{cid}_3", "name": wname, "level": 50, "min_level": 46, **base, "prereqs": [f"epic_{cid}_2"], "zone": next(
                        z for z in zones.values() for s in z.get("spawns", []) if s["mob"] == boss)["id"],
                    "offer": f"The shards will wake only in the presence of a great death. Slay {bname}, and I will forge what is yours by right.",
                    "accepted": "Go, and come back changed.", "progress": f"{bname} still lives.",
                    "complete": f"It is done. Take it: {wname}. Our order's first {cname} would be proud.",
                    "steps": [{"type": "kill", "mobs": [boss], "count": 1, "text": f"Slay {bname}"}],
                    "rewards": {"xp": 0.6, "coin": 2500, "items": [{"item": wid, "count": 1}]}})
    return out


def named_hints(quests: list[dict], zones: dict, mobs: dict) -> None:
    """Phase 82: a step that asks for a named creature says what a newcomer to it cannot know: that a rare one takes the
    place of a common one (the server sees to it that it comes for whoever is asked for it), and that a boss is no work
    for one alone. Not for the raids, which nobody walks into unprepared."""
    def either(ids: list[str]) -> str:
        return " or ".join(mobs[i]["name"][:1].upper() + mobs[i]["name"][1:] for i in ids)

    raids = {z["id"] for z in zones.values() if z.get("raid")}
    stands_for: dict[str, str] = {}
    lives: dict[str, set] = {}
    for z in zones.values():
        for s in z.get("spawns", []):
            lives.setdefault(s["mob"], set()).add(z["id"])
            if s.get("rare"):
                stands_for[s["rare"]] = s["mob"]
                lives.setdefault(s["rare"], set()).add(z["id"])
    for q in quests:
        for s in q["steps"]:
            wanted = s.get("mobs", []) + s.get("drops_from", [])
            if not wanted or s.get("how") or not all(mobs[m].get("named") for m in wanted) or any(lives.get(m, set()) & raids for m in wanted):
                continue
            who = either(wanted)
            if all(m in stands_for for m in wanted):
                common = " or ".join(mobs[stands_for[m]]["name"] for m in wanted)
                s["how"] = (f"{who} is not always about. Take company, slay {common} where the map shows, and stay close: "
                            f"for whoever is on this quest, {who if len(wanted) == 1 else 'one of the two'} comes there next, some minutes later.")
            else:
                s["how"] = (f"{who} is too much for most who come alone. Bring a friend or two, or hire companions from a recruiter, "
                            f"and step out of the marks on the ground before they strike.")
            if len(s["how"]) > 240:
                sys.exit(f"gen_quests: quest {q['id']}: its hint is {len(s['how'])} characters long")


def givers() -> list[dict]:
    out = []
    clerks = [(gid, name, zone, x, z, 3.1, "", greet) for gid, name, zone, x, z, _, greet in BOARDS.values()]
    from gen_world import HUB_TOWNSFOLK, W  # (here: gen_world reads this module's neighbours, not this one)
    clerks += [(gid, name, zone, x, z, W, HUB_FACTION[zone], greet) for gid, zone, name, x, z, _, greet in MUSTER_MASTERS]
    for gid, name, zone, x, z, yaw, faction, greet in GIVERS + middle_quests.PEOPLE + far_quests.PEOPLE + late_quests.PEOPLE + last_quests.PEOPLE + FRONTIER_GIVERS + first_steps.guides() + class_lessons.teachers() + clerks:
        row = {"id": gid, "name": name, "role": "questgiver", "model": "humanoid", "level": 50, "zone": zone, "x": x, "z": z, "yaw": yaw, "greeting": greet}
        if faction:
            row["faction"] = faction
        out.append(row)
    for hub, gid, greet in PORTERS:
        x, z = HUB_TOWNSFOLK[hub]["porter"][0]
        out.append({"id": gid, "name": NAMES[hub]["porter"], "role": "questgiver", "model": "pf_tradesman", "level": 5, "zone": hub, "x": float(x), "z": float(z),
                    "yaw": 0.0, "greeting": greet, "walks": f"{hub}_porter", "faction": HUB_FACTION[hub]})
    for cid, (gid, name, hub, x, z) in EPIC_GIVERS.items():
        out.append({"id": gid, "name": name, "role": "questgiver", "model": "humanoid", "level": 60, "zone": hub, "x": x, "z": z, "yaw": 0.0,
                    "greeting": "Few come to me. Fewer leave unchanged.", "faction": HUB_FACTION[hub]})
    return out


def main() -> int:
    check = "--check" in sys.argv
    zones = {}
    for p in sorted((CONTENT / "zones").glob("*.json")):
        z = json.loads(p.read_text(encoding="utf-8"))
        zones[z["id"]] = z
    mobs = {m["id"]: m for m in json.loads((CONTENT / "mobs.json").read_text(encoding="utf-8"))["mobs"]}
    npc_path = CONTENT / "npcs.json"
    kept = [n for n in json.loads(npc_path.read_text(encoding="utf-8"))["npcs"] if n.get("role") != "questgiver"]
    ability_names = {a["id"]: a["name"] for name, key in (("abilities.json", "abilities"), ("spells.json", "spells"))
                     for a in json.loads((CONTENT / name).read_text(encoding="utf-8"))[key]}
    quests = build(zones, mobs, kept, ability_names)
    named_hints(quests, zones, mobs)
    lines = ["{", '  "_comment": ' + json.dumps("Quests (generated by tools/gen_quests.py): regular quests across the bands, a three-city letter chain, "
                                             "dungeon bosses, and a three-part epic chain per class. Steps: kill, collect (counted from the pack; "
                                             "quest items with drops_from fall only while needed), talk/deliver. rewards.xp is in levels. Then the titles that "
                                             "deeds earn, and the deeds that are counted for their own sake and the marks their points earn (tools/deeds.py).") + ",",
             '  "quests": [']
    lines += ["    " + json.dumps(q) + ("," if i < len(quests) - 1 else "") for i, q in enumerate(quests)]
    lines += ["  ],", '  "titles": [']
    names = {g[0]: g[1] for g in GIVERS + FRONTIER_GIVERS}
    lines.append(",\n".join("    " + json.dumps(t) for t in titles(quests, mobs, names)))
    lines += ["  ],", '  "deeds": [']
    lines.append(",\n".join("    " + json.dumps(d) for d in deeds(quests, mobs, zones)))
    lines += ["  ],", '  "deed_marks": [', ",\n".join("    " + json.dumps(m) for m in marks()), "  ]", "}", ""]
    q_text = "\n".join(lines)
    npc_text = render_npcs(kept + givers())
    outputs = [(CONTENT / "quests.json", q_text), (npc_path, npc_text)]
    stale = []
    for path, text in outputs:
        if check:
            if path.read_text(encoding="utf-8") != text:
                stale.append(path.name)
        else:
            path.write_text(text, encoding="utf-8", newline="\n")
    if check and stale:
        print("gen_quests: stale generated content (run python3 tools/gen_quests.py):", ", ".join(stale))
        return 1
    if not check:
        epics = sum(1 for q in quests if q.get("epic"))
        print(f"wrote {len(quests)} quests ({len(quests) - epics} regular, {epics} in {epics // 3} epic chains) and {len(givers())} quest givers")
    return 0


if __name__ == "__main__":
    sys.exit(main())
