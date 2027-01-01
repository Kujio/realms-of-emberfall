"""Phase 80: the middle road, levels 10 to 20: a story for each of the three cities, from the Saltmarsh Fens down to the Sunken
Bastion; the errands that lead from one land to the next; and the lessons in fighting side by side that come before the first
real dungeon. Data only: tools/gen_quests.py makes the quests and the people, tools/gen_items.py the items, tools/gen_world.py
the camps. `python3 tools/middle_quests.py` lists them.

A step is one of
  ("kill", mob ids, count, journal text)
  ("gather", (quest item, mob ids that drop it, chance), count, journal text)
  ("collect", trade loot, count, journal text)
  ("talk", npc, journal text, what they say)
  ("feat", feat, count)       server/src/game/quests.hpp says what each is
  ("visit", zone, journal text, how)
  ("sit", journal text, how)
  ("delve", journal text, how, delve-warden)
{name} in a `how` is the key of that action."""
from __future__ import annotations

LAST = 25  # nobody above it is sent back to school

ITEMS = [
    ("patrol_badge", "Watch Badge", "A badge of the Emberhold Watch, with a nine scratched on the back."),
    ("tarrant_orders", "Captain Tarrant's Orders", "Orders in a neat hand, under the Watch's own seal. They are for the wrong side."),
    ("vance_report", "Corporal Vance's Report", "Four lines, and the fourth has been crossed out and written again."),
    ("ledger_page", "Smugglers' Ledger Page", "Salt, rope, lamp oil. Then a column headed only with a nine."),
    ("ninth_banner", "Banner of the Ninth", "Soaked, torn and still knotted to its pole. Somebody did not let go."),
    ("carved_reed", "Carved Reed", "A marsh reed cut with small marks. They run from right to left."),
    ("tide_verse", "Tide-Verse Tablet", "A tablet of black clay, pressed with rows of marks by a careful thumb."),
    ("verse_shell", "Verse-Shell", "A shell with one line cut into its lip. Hold it to your ear and somebody is reciting."),
    ("choir_staff", "Choirmaster's Staff", "Driftwood, bound with weed. It hums a note too low to like."),
    ("bell_bronze", "Shard of Bell Bronze", "A curved shard of good bronze. It still rings a little when it is dropped."),
    ("founders_note", "Bell-Founder's Note", "A page of measurements, and at the bottom: DO NOT RING IT."),
    ("green_bronze", "Green Bronze Rivet", "Bronze gone green in salt water. It is warm."),
    ("bell_clapper", "The Drowned Bell's Clapper", "The tongue of a great bell, as long as an arm. Without it, a bell can only wait."),
]

# (id, name, zone, x, z, yaw, faction, greeting), as gen_quests.GIVERS: round the fires of the two camps.
PEOPLE = [
    ("campaigner_rusk", "Old Campaigner Hettie Rusk", "saltmarsh_fens", -9.0, 60.0, 1.5708, "",
     "Thirty years in the line, and I still have both ears. Do you know why? I never once went first when it was not my turn."),
    ("corporal_vance", "Corporal Nell Vance", "saltmarsh_fens", 6.5, 52.5, -0.7, "emberhold_watch",
     "Ninth Patrol, Emberhold Watch. What is left of it. You are looking at what is left of it."),
    ("reader_fennow", "Reed-Reader Ithiel Fennow", "saltmarsh_fens", -7.0, 69.0, 2.4, "thornwood_wardens",
     "Careful where you tread. No, not the mud. The reeds. Somebody has been writing on them."),
    ("founder_orsk", "Bell-Founder Orsk Hammerby", "saltmarsh_fens", 0.0, 71.0, 3.1416, "cragmouth_guard",
     "Shh. Listen. ...No? You will hear it at night, then. That is a bell, that is. And it is one of ours."),
    ("reeve_brine", "Harbour-Reeve Isaura Brine", "duskmere_shore", 54.0, -234.0, 2.4, "",
     "Everything that lands on this shore goes in my book. Lately more lands than ever sailed."),
    ("diver_cuttle", "Salvage-Diver Perrin Cuttle", "duskmere_shore", 53.5, -246.5, 0.9, "",
     "I have been down to the Bastion eleven times. I used to say it was empty. I have stopped saying that."),
]

# The last of each city's story: a cloak out of its own stores. city -> (slot, for those who cast, for those who fight).
STORY_LEVEL = 19
STORY_GEAR = {
    "story_emberhold": [("back", ("story_ninth_mantle", "Mantle of the Ninth", "Nine stitches in the hem, one for each who went out."),
                         ("story_ninth_cloak", "Cloak of the Ninth", "The Watch has a hook for it by the gate. It is yours; the hook stays."))],
    "story_thornwood": [("back", ("story_tidereader_shawl", "Tide-Reader's Shawl", "Reed-fibre and silver thread. The pattern is a line of verse, and only half of it."),
                         ("story_reedwarden_cloak", "Reedwarden's Cloak", "Green on one side, grey on the other. Neither is easy to see."))],
    "story_cragmouth": [("back", ("story_bellringer_shawl", "Bell-Ringer's Shawl", "Thick enough to stand under a great bell in, and hear only the kind part."),
                         ("story_founders_cloak", "Founder's Cloak", "Scorched at the edges by three generations of bronze."))],
}

WATCH, WARDENS, GUARD = "emberhold_watch", "thornwood_wardens", "cragmouth_guard"
FENS, HOLLOW, SHORE, BASTION = "saltmarsh_fens", "mirefang_hollow", "duskmere_shore", "sunken_bastion"

TANKS = ["warrior", "paladin", "shadow_knight"]
HEALERS = ["cleric", "druid", "shaman"]
OTHERS = ["ranger", "bard", "rogue", "monk", "wizard", "magician", "necromancer", "enchanter"]

COMPANY = " A group will do, or a companion hired in a city."
WORTH = " Only creatures worth your trouble count: green or harder."
# feat -> (the journal's line, how it is done)
FEATS = {
    "together": ("Defeat a creature side by side", "Strike what your friend is striking. Both of you must have hurt it when it falls." + COMPANY + WORTH),
    "front": ("Win a fight in which only you are hurt", "Go in first and keep it on you: taunt whenever it looks away. If it hurts a friend, that one does not count." + COMPANY + WORTH),
    "behind": ("Win a fight from behind a friend", "Let a friend go in first and take the blows. Then strike it. If it hurts you, that one does not count." + COMPANY + WORTH),
    "kept_up": ("Heal a friend through a fight, and win", "Click the friend whom the creature is hurting, and heal them while it lasts." + COMPANY + WORTH),
    "one_down": ("With two after you, bring one down first", "All of you on one, while another waits its turn. If you wear both down together, it does not count." + COMPANY + WORTH),
}

Q: list[dict] = []


def row(qid: str, name: str, giver: str, level: int, zone: str, steps: list[tuple], offer: str, accepted: str, progress: str, done: str, *, xp: float = 0.2,
          after: list[str] | None = None, turn_in: str = "", group: int = 1, min_level: int = 0, max_level: int = 0, classes: list[str] | None = None,
        faction: dict | None = None, kit: list[str] | None = None, choices: str = "", give: str = "") -> dict:
    return {"id": qid, "name": name, "giver": giver, "level": level, "zone": zone, "steps": steps, "offer": offer, "accepted": accepted, "progress": progress,
            "done": done, "xp": xp, "after": after or [], "turn_in": turn_in, "group": group, "min_level": min_level, "max_level": max_level,
            "classes": classes or [], "faction": faction or {}, "kit": kit or [], "choices": choices, "give": give}


def quest(*a, **k) -> None:
    Q.append(row(*a, **k))


# ------------------------------------------------------------------------------------------- side by side

quest("group_together", "Not Alone", "campaigner_rusk", 10, FENS, [("feat", "together", 3)],
      "You have come this far by yourself, and I can see what it cost you. From here on they come in threes. So find somebody, and hit what they hit. That is the whole of the first lesson.",
      "Anybody will do to begin with. You will get choosier.", "Two of you. One of it. It is not complicated, but it does have to be done.",
      "Easier, is it not? You did half the work and it was over in a third of the time. Nobody has ever explained that to me.", min_level=8, max_level=LAST)
quest("group_front", "The One in Front", "campaigner_rusk", 11, FENS, [("feat", "front", 2)],
      "You are the one in front. I can tell by the dents. Every group has one, and the others stand where they stand because of where you do. So: it hits you, and nobody else. Not once.",
      "Bring a healer, or somebody with a bow. Not another like you, or you will fight over it.", "Did it get past you? Then taunt sooner. It is not rude. It is the job.",
      "Not a scratch on your friend. They will not mention it. They never do. That is how you will know you did it well.",
      after=["group_together"], max_level=LAST, classes=TANKS, min_level=8, kit=["t2_shoulders"])
quest("group_mend", "The One They Look Round For", "campaigner_rusk", 11, FENS, [("feat", "kept_up", 3)],
      "You are the one they look round for when it goes wrong. So do not watch the monster. Everybody watches the monster. Watch the one it is hitting, and keep them standing until it stops.",
      "Take somebody sturdy. And sit down between fights: your mana is everybody's.", "Not after. While. Anybody can bandage a corpse.",
      "They are alive, and they think it was their sword. Let them. You and I know.", after=["group_together"], max_level=LAST, classes=HEALERS, min_level=8, kit=["t2_shoulders"])
quest("group_behind", "The One Who Waits", "campaigner_rusk", 11, FENS, [("feat", "behind", 3)],
      "You hit hard. Good. Now learn to wait. Let somebody with a thick hide go first, count to three, and then do your worst. If it turns round and looks at you, you did your worst too soon.",
      "Bring somebody who does not mind being bitten. There are more of them than you would think.", "One. Two. Three. It is not a long time. It only feels like one.",
      "It never knew you were there. I have buried a good many who could not count to three.", after=["group_together"], max_level=LAST, classes=OTHERS, min_level=8, kit=["t2_shoulders"])
quest("group_one", "One at a Time", "campaigner_rusk", 12, FENS, [("feat", "one_down", 2)],
      "Two half-dead monsters bite exactly as hard as two whole ones. One dead one does not bite at all. So when there are two: pick one, all of you, the same one. Then the other. Say it back to me.",
      "The one in front chooses. Everybody else hits what they are hitting. No discussion.", "The same one. All of you. I will wait.",
      "There. If you remember one thing I ever told you, let it be that, and you will outlive most of the clever ones.", after=["group_together"], max_level=LAST)
quest("group_hollow", "Down the Hollow", "campaigner_rusk", 13, HOLLOW, [
          ("visit", HOLLOW, "Go down into Mirefang Hollow with company", "The cave is in the north-west of the fens, at the end of the path. {map} opens the map. Do not go in alone."),
          ("kill", ["hollow_mirefolk", "hollow_viper"], 12, "Slay 12 mirefolk or vipers in Mirefang Hollow, in company")],
      "You know who goes first, who hangs back, and what to hit. The only thing left is to do it in the dark. There is a drowned cave to the north-west. Go down, clear the first halls, and come out again. All of you.",
      "If it goes badly, the way out is behind you. It always was. People forget.", "I count heads. In and out. See that it is the same number.",
      "Same number out as in. That is the only medal there is, and it does not come with a ribbon. This will have to do.", after=["group_one"], group=2,
      max_level=LAST, xp=0.3, kit=["t2_chest"])

# ------------------------------------------------------------------------------------------- Emberhold: the Ninth Patrol

quest("ninth_patrol", "The Ninth Patrol", "corporal_vance", 11, FENS, [
          ("gather", ("patrol_badge", ["mirefolk_hunter", "cutpurse", "bandit_raider"], 0.5), 5, "Find 5 badges of the Ninth Patrol on the mirefolk and brigands of the fens")],
      "Nine of us marched out of Emberhold. I was sent back along the road for lamp oil, and when I returned there was nobody. No blood. No graves. The fen folk and the brigands have our badges now, I have seen them. Bring me what you find.",
      "Look on the back. Each one has a nine.", "I would know them all. I polished half of them, on punishment duty.",
      "Bren's. Little Osk's. ...Five. And not one of them cut or bent. These were not taken off the dead. They were handed over.", faction={WATCH: 30})
quest("ninth_colours", "Nobody's Colours", "corporal_vance", 12, FENS, [
          ("kill", ["bandit_raider"], 8, "Slay 8 bandit raiders in the Saltmarsh Fens"),
          ("gather", ("tarrant_orders", ["bandit_raider", "cutpurse"], 0.4), 1, "Find out from their papers who sent the brigands")],
      "There are raiders in the fens who march in step. Brigands do not march in step. Somebody taught them. Break up a few of their camps, and look through their pockets for whoever is giving the orders.",
      "I hope that I am wrong. I would very much like to be wrong.", "Anything written. Anything with a seal.",
      "That is Captain Tarrant's hand. Our captain. 'Deliver the nine by the new moon, and be paid in salt.' He sold us. He sold his own patrol, and he sent me for lamp oil because I was the one who counts things.",
      after=["ninth_patrol"], faction={WATCH: 30}, min_level=8, kit=["t2_legs"])
quest("ninth_salt", "Paid in Salt", "corporal_vance", 14, SHORE, [
          ("deliver", "vance_report", "reeve_brine", "Take Corporal Vance's report to Harbour-Reeve Brine on the Duskmere Shore",
           "Tarrant. Tall, polite, never took his gloves off? He is in my book. Nine Watch came ashore with him, and eight of them went out again by boat. With no oars.")],
      "Salt comes from one place, and that is the Duskmere Shore, north of here. There is a Harbour-Reeve who writes everything down. I like her already. Take her my report and ask her who came through with nine of my friends.",
      "Go quickly. And do not read the fourth line.", "North, along the road, and on to the lighthouse camp.",
      "I write down what lands. I do not always ask what it means. I should have asked. Stay a while, will you? I think that I owe your corporal a better answer.",
      after=["ninth_colours"], turn_in="reeve_brine", give="vance_report", xp=0.15, faction={WATCH: 30})
quest("ninth_share", "The Captain's Share", "reeve_brine", 17, SHORE, [
          ("kill", ["marsh_smuggler"], 8, "Slay 8 marsh smugglers on the Duskmere Shore"),
          ("gather", ("ledger_page", ["marsh_smuggler"], 0.4), 3, "Gather 3 pages of the smugglers' ledger")],
      "Smugglers keep better books than I do, because theirs can get them killed. Somewhere in them is what Tarrant was paid, and for what. Take a few pages. They will not lend them to you.",
      "They camp by the south road, above the tide line. Mind the knives, they are dirty.", "Pages. The older the better.",
      "Here. 'Nine, for the Bastion, living.' The mirefolk pay in drowned silver for people who can swim. And under it: 'Captain T., his share: refused. Taken down with the rest.' Well. So he was paid in full.",
      after=["ninth_salt"], faction={WATCH: 40}, min_level=15, kit=["t3_arms"])
quest("ninth_found", "What the Ninth Found", "reeve_brine", 19, BASTION, [
          ("kill", ["drowned_sailor"], 8, "Lay 8 drowned sailors to rest in the Sunken Bastion, in company"),
          ("gather", ("ninth_banner", ["drowned_sailor", "tidecaller_adept", "bastion_crab"], 0.2), 1, "Find what is left of the Ninth Patrol in the Sunken Bastion")],
      "They were taken down into the Bastion, to stand a watch for something that has run out of sentries. I do not think that you will find them alive. But a patrol carries a banner, and somebody at home is still keeping a hook free. Take friends. Bring it to Captain Brack yourself.",
      "The Bastion lies in the east of the shore. The door is under the water, and it is open. That is what worries me.", "If you see somebody down there in Watch colours, be kind. Be quick, but be kind.",
      "The Ninth. ...Eight names, and Vance to read them out, because she will want to. Tarrant's stays off the wall. You carried them home. That is a thing the Watch does not forget. Choose one of these. They were cut for the Ninth, and it should be worn.",
      after=["ninth_share"], turn_in="captain_brack", group=2, xp=0.45, faction={WATCH: 100}, choices="story_emberhold")

# ------------------------------------------------------------------------------------------- Thornwood: the older tongue

quest("tongue_reeds", "Writing on the Reeds", "reader_fennow", 11, FENS, [
          ("gather", ("carved_reed", ["mirefolk_hunter"], 0.5), 4, "Gather 4 carved reeds from the mirefolk hunters")],
      "Look at this reed. Those are letters. The mirefolk are supposed to have none; I have written a book saying so. The hunters carry them in their belts. Four more, please, and as little blood on them as you can manage.",
      "Do not let them get wet. Wetter.", "Reeds with marks. The unmarked ones are only reeds. I have checked.",
      "It is Old Thornish. It is my language. My great-grandmother's, at least. What are the mirefolk doing with my great-grandmother's language?", faction={WARDENS: 30})
quest("tongue_stones", "Those Who Read It First", "reader_fennow", 13, FENS, [
          ("kill", ["bone_warrior"], 8, "Slay 8 bone warriors in the Saltmarsh Fens")],
      "The reeds speak of 'those who read it first, and lie by the water'. There is an old burying ground in the west of the fens, and another to the north. And, I am sorry to say, they no longer lie. Put them back, and see what they are wearing.",
      "They were scholars. I do not know if that makes it better or worse.", "Eight, I should think. And do look at the belt buckles.",
      "Thornwood buckles. An expedition of ours, two hundred years ago, that never came home. They did not die of the mirefolk. They taught them to read. And then something else read along.",
      after=["tongue_reeds"], faction={WARDENS: 30})
quest("tongue_hollow", "A Prayer Answered", "reader_fennow", 15, HOLLOW, [
          ("kill", ["mire_tender"], 4, "Slay 4 mire tenders in Mirefang Hollow, in company"),
          ("gather", ("tide_verse", ["mire_tender", "hollow_mirefolk"], 0.35), 3, "Take 3 tide-verse tablets from the mirefolk of the Hollow")],
      "The reeds are a prayer, and the Hollow is where it is said. The tenders feed the serpent and recite. I need the words. Not all of them: I do not want to know them all at once. Three tablets. And please, take somebody with you.",
      "If you catch yourself reading aloud, stop.", "Clay tablets, black. The tenders keep them. So do a few of the others.",
      "...'And when the choir is full, the tide shall come in, and not go out.' It is not a prayer to the serpent. The serpent is only somebody's dog. This is addressed to the sea.",
      after=["tongue_stones"], group=2, xp=0.3, faction={WARDENS: 50}, kit=["t2_arms"])
quest("tongue_verse", "The Second Verse", "reader_fennow", 17, SHORE, [
          ("talk", "diver_cuttle", "Ask Salvage-Diver Cuttle on the Duskmere Shore what sings under the water",
           "Singing? Oh, I know the singing. I have wax in my ears for it. The spearmen wear it round their necks, in shells. Take me a few and I will tell you which part is which."),
          ("gather", ("verse_shell", ["mirefolk_spearman", "mirefolk_tidecaller"], 0.4), 4, "Take 4 verse-shells from the mirefolk of the shore")],
      "There is a second verse, and it is not here. Whoever sings it sings by the sea. There is a diver on the Duskmere Shore, one Perrin Cuttle, who complained in a letter about 'that damned choir'. Everybody took it for a joke. Go and ask.",
      "If they offer you wax, take it.", "Shells with writing on the lip. The spearmen wear them, and the tidecallers.",
      "Hold that one to your ear. That is the low part. That is the high. And there, where nobody is singing yet... that gap is the size of a city. We should go down before somebody fills it.",
      after=["tongue_hollow"], turn_in="diver_cuttle", faction={WARDENS: 40}, min_level=15, kit=["t3_waist"])
quest("tongue_choir", "The Choir Under the Water", "diver_cuttle", 20, BASTION, [
          ("kill", ["tidecaller_adept"], 6, "Silence 6 tidecaller adepts in the Sunken Bastion, in company"),
          ("gather", ("choir_staff", ["tidecaller_adept"], 0.3), 1, "Take the choirmaster's staff")],
      "They rehearse in the Bastion, in the great hall, up to their necks. The adepts lead. No adepts, no choir; no choir, no tide. One of them beats time with a staff. Bring that away, and take it to whoever is oldest in Thornwood. I am not keeping it here. It hums.",
      "Wax. Friends. A rope, if you have one. I will watch the tide.", "If you find that you know the tune, come up at once.",
      "Give it here. ...Yes. I know this wood. It is from a branch of the Heartwood itself. They cut it to teach with, child, and the sea learned faster than anybody. I shall plant it. Let it hum to the worms. Now, choose. The reeds you stood up for made both of these.",
      after=["tongue_verse"], turn_in="elder_mirrin", group=2, xp=0.45, faction={WARDENS: 100}, choices="story_thornwood")

# ------------------------------------------------------------------------------------------- Cragmouth: the bell below

quest("bell_bronze", "Stolen Bronze", "founder_orsk", 12, FENS, [
          ("gather", ("bell_bronze", ["cutpurse", "bandit_raider"], 0.45), 5, "Take 5 shards of bell bronze back from the brigands")],
      "My grandfather cast a bell for the Bastion. The best he ever made. It went down with the fort, and now there are pieces of bell bronze on every brigand in the fens, and I would know that alloy in the dark. Five shards. I have to be sure.",
      "Drop one, if you doubt it. It sings.", "Bronze. Curved. Rings when you drop it. Not on your foot.",
      "It is not ours. It is a copy. Look at the grain: poured in mud, by somebody with no idea, over and over until they got it nearly right. Somebody is trying to make another one.", faction={GUARD: 30})
quest("bell_chimes", "The Hexers' Chimes", "founder_orsk", 14, FENS, [
          ("kill", ["skulk_hexer"], 8, "Slay 8 skulk hexers in the Saltmarsh Fens")],
      "I followed the smell of the pouring. Skulks! Hexers, down from my own hills, melting scrap in pits and hanging it in the dead trees to see what comes. And things do come. Put a stop to it, before one of them gets the note right.",
      "East of the road, both lots of them. If you hear chimes, you are close. If they stop, you are closer.", "Eight. They scatter, and then they start again.",
      "Quiet at last. I went through their pits. They were paid for this, and paid in fish. Now, who would pay a skulk in fish?", after=["bell_bronze"], faction={GUARD: 30}, kit=["t2_wrist"])
quest("bell_note", "Do Not Ring It", "founder_orsk", 14, SHORE, [
          ("deliver", "founders_note", "reeve_brine", "Take the bell-founder's note to Harbour-Reeve Brine on the Duskmere Shore",
           "'Do not ring it.' Tell your founder that somebody has been ringing it since the spring tides. Every night at the turn. My lamps go out when it does.")],
      "My grandfather left one page about that bell. I have written it out. The Harbour-Reeve on the Duskmere Shore must have it, today, and she must read the last line twice. North road, as far as it goes.",
      "I would go myself. I have tried. My legs turn round.", "North, and then along to the lighthouse camp.",
      "A bell that calls the watch to its posts. And the watch is drowned. ...Ah. So that is why they keep coming up the beach. Will you stay? I need somebody whose lamps do not go out.",
      after=["bell_chimes"], turn_in="reeve_brine", give="founders_note", xp=0.15, faction={GUARD: 30})
quest("bell_green", "Warm to the Touch", "reeve_brine", 16, SHORE, [
          ("gather", ("green_bronze", ["bog_serpent"], 0.4), 4, "Cut 4 green bronze rivets out of the bog serpents")],
      "The serpents come up out of the water with things in their bellies. Rivets, my fishers say, green ones, and warm. Bronze is not warm. Four of them, if you can stand the smell, and I shall send them to your founder.",
      "Wear gloves. I am told that they tick.", "In the bellies. I am sorry. I did say about the smell.",
      "Rivets from the bell's own frame. It has shaken itself half loose, with ringing. One good knock, in the right place, and it would never ring again. Your founder writes that the right place is the clapper.",
      after=["bell_note"], faction={GUARD: 40}, min_level=15, kit=["t3_hands"])
quest("bell_silent", "The Bell Below", "reeve_brine", 19, BASTION, [
          ("kill", ["bastion_crab"], 8, "Clear 8 bastion crabs out of the Sunken Bastion, in company"),
          ("gather", ("bell_clapper", ["bastion_crab", "drowned_sailor"], 0.2), 1, "Bring away the clapper of the drowned bell")],
      "The bell hangs in the Bastion, in the dark, and the crabs have built in the tower under it. Clear them out, and bring away the clapper. A bell without a tongue is only a pot. Then take it up to Cragmouth, to Brother Hamm. He knows about bells, and about the dead, and he has asked after you.",
      "Go down between the tides. And if it rings while you are under it, open your mouth. It hurts less.", "The clapper. As long as your arm, and heavier than it looks.",
      "So this is what the Flame would not show me. It only ever showed me the sound. It called them up, every night, to a watch that was over. Well. Listen. ...Nothing. They can sleep, and so can I. Take one of these. The founders would want you warm.",
      after=["bell_green"], turn_in="brother_hamm", group=2, xp=0.45, faction={GUARD: 100}, choices="story_cragmouth")

# ------------------------------------------------------------------------------------------- along the way

quest("fens_to_shore", "Down to the Shore", "fenwatcher_orla", 14, SHORE, [
          ("talk", "keeper_lowell", "Find Lighthouse Keeper Lowell on the Duskmere Shore",
           "Orla sent you? She has not written in a year. I had begun to think the fens had her. Come in out of the wind. The lamp is out, but the kettle is not.")],
      "You are wasted on herons. North of here the fens run out into sand, and there is a lighthouse with no light and an old man who will not leave it. Lowell. See that he is eating. And see what else is on that beach.",
      "Tell him that I am well. Do not tell him about my boots.", "North, along the road, until it smells of fish.",
      "Tell her... no, she knows. Well, since you are here, you will have seen what is on my beach.", turn_in="keeper_lowell", max_level=LAST, xp=0.15)
quest("fen_webs", "Webs over the Causeway", "fenwatcher_orla", 15, FENS, [
          ("kill", ["webspinner"], 8, "Slay 8 webspinners in the Saltmarsh Fens")],
      "Something has begun to spin between the dead trees in the north, and it does not spin for flies. I lost a goat. It was a large goat. Eight of them, before they reach the boardwalk.",
      "They will pin you from a good way off. Do not run in a straight line.", "Look up. People never look up.",
      "Eight. Good. I shall miss the goat, but I will sleep.", xp=0.25)
quest("shore_spears", "Spears on the Sand", "reeve_brine", 15, SHORE, [
          ("kill", ["mirefolk_spearman"], 8, "Slay 8 mirefolk spearmen on the Duskmere Shore")],
      "Every morning there is another ring of spears planted on the beach, points inland. My fishers will not walk past them. I do not blame them. The spearmen come up by the south road. Eight, and I can write 'beach clear', and nearly mean it.",
      "They plant the spear first and then they stand behind it. Go round.", "Eight. I am keeping count, but then I always am.",
      "'Beach clear.' There. That is the first good line I have written this month.")
quest("shore_skins", "A Diver's Second Skin", "diver_cuttle", 16, SHORE, [
          ("collect", "snake_skin", 6, "Bring 6 snake skins to Salvage-Diver Cuttle")],
      "Do you know what keeps cold water out? Nothing. But snake skin, sewn double and greased, keeps it out for a quarter of an hour. That is how I have eleven dives and all my toes. Six skins, and I can go down again.",
      "Any snake will do. The bigger the snake, the fewer the seams.", "Six. I am not a large man, but I am not a small one either.",
      "Beautiful. Smell that. No? You get used to it. Then nobody sits with you, and then you get used to that.", min_level=12)
quest("shore_tidecallers", "Whoever Calls the Tide", "keeper_lowell", 20, SHORE, [
          ("kill", ["mirefolk_tidecaller"], 8, "Slay 8 mirefolk tidecallers on the Duskmere Shore")],
      "I have kept the tide tables for forty years, and since spring they are wrong. By minutes, then by an hour. It is the tidecallers: they stand in the surf and it comes to them, like a dog. Eight of them, and let us see if the moon gets its job back.",
      "They heal one another. Do not let two stand together.", "Eight. High water should be at six. We shall see.",
      "Six, on the dot. I could weep. I have got my sea back.", xp=0.25)
quest("three_shores", "Three Cities, One Shore", "keeper_lowell", 20, SHORE, [
          ("talk", "reeve_brine", "Ask Harbour-Reeve Brine for the oil", "Oil? For the lighthouse? ...I wrote it off years ago. It is still in the shed. Take it. Take all of it."),
          ("talk", "diver_cuttle", "Ask Salvage-Diver Cuttle for the last piece of the lens",
           "I have had this since my third dive. I told myself that it was worth something. It is, too. Mind the edge.")],
      "The patrol is home, the choir is quiet and the bell has lost its tongue. You did that, for three cities that do not write to one another nearly enough. I have been thinking that it is time somebody lit that lamp. I am short of oil, and of one piece of glass.",
      "No hurry. It has been dark for years. But hurry a little.", "Oil from the Reeve. Glass from the diver. Neither will want paying, but they will want asking.",
      "Hold the ladder. ...There. There! Do you see it on the water? Somewhere out there a boat has just turned for home. That is you, that is. That is what you did.",
      after=["ninth_found", "tongue_choir", "bell_silent"], xp=0.5, faction={WATCH: 40, WARDENS: 40, GUARD: 40})
quest("shore_to_redrock", "Red Dust", "reeve_brine", 20, "redrock_badlands", [
          ("talk", "roadcaptain_imke", "Find Road-Captain Imke Stroud in the Redrock Badlands",
           "From the coast? Then you can hold a line, and you can hold your nose. Both will be wanted. Welcome to the Redrock.")],
      "My book has a page for who leaves, too. East of here the sand turns red, and there is one road through it and one woman holding it, Imke Stroud. She asks for people every month. I have never had anybody that I could honestly send. Until now.",
      "Fill your waterskin. Fill two.", "East, over the line, and to the camp by the road.",
      "The Reeve does not send people lightly. She does nothing lightly. Good. I have a list.", turn_in="roadcaptain_imke", max_level=30, xp=0.15)


def last_of_stories() -> list[str]:
    return ["three_shores"]


def _step(s: tuple) -> dict:
    kind = s[0]
    if kind == "kill":
        return {"type": "kill", "mobs": s[1], "count": s[2], "text": s[3]}
    if kind == "gather":
        item, mobs, chance = s[1]
        return {"type": "collect", "item": item, "count": s[2], "drops_from": mobs, "chance": chance, "text": s[3]}
    if kind == "collect":
        return {"type": "collect", "item": s[1], "count": s[2], "text": s[3]}
    if kind == "talk":
        return {"type": "talk", "npc": s[1], "text": s[2], "say": s[3]}
    if kind == "deliver":
        return {"type": "deliver", "npc": s[2], "item": s[1], "text": s[3], "say": s[4]}
    if kind == "visit":
        return {"type": "act", "act": "visit", "what": s[1], "text": s[2], "how": s[3]}
    if kind == "sit":
        return {"type": "act", "act": "sit", "text": s[1], "how": s[2]}
    if kind == "delve":
        return {"type": "act", "act": "delve", "text": s[1], "how": s[2], "npc": s[3]}
    text, how = FEATS[s[1]]
    return {"type": "act", "act": "feat", "what": s[1], "count": s[2], "text": text, "how": how}


def made(rows: list[dict], gear: dict, coin_for) -> list[dict]:
    """`rows` as content/quests.json has them; `gear`: what a quest's `choices` name."""
    out = []
    for q in rows:
        qd = {"id": q["id"], "name": q["name"], "giver": q["giver"], "level": q["level"]}
        for key, value in (("min_level", q["min_level"]), ("max_level", q["max_level"]), ("group", q["group"] if q["group"] > 1 else 0), ("classes", q["classes"]),
                           ("prereqs", q["after"]), ("turn_in", q["turn_in"])):
            if value:
                qd[key] = value
        qd |= {"zone": q["zone"], "offer": q["offer"], "accepted": q["accepted"], "progress": q["progress"], "complete": q["done"]}
        if q["give"]:
            qd["give"] = [{"item": q["give"], "count": 1}]
        qd["steps"] = [_step(s) for s in q["steps"]]
        qd["rewards"] = {"xp": q["xp"], "coin": coin_for(q["level"])}
        if q["kit"]:
            qd["rewards"]["kit"] = q["kit"]
        if q["choices"]:
            qd["rewards"]["choices"] = [i[0] for _, mystic, martial in gear[q["choices"]] for i in (mystic, martial)]
        if q["faction"]:
            qd["rewards"]["faction"] = q["faction"]
        out.append(qd)
    return out


def quests(coin_for) -> list[dict]:
    return made(Q, STORY_GEAR, coin_for)


def listed(rows: list[dict]) -> None:
    for r in sorted(rows, key=lambda r: r["level"]):
        print(f"{r['level']:3}  {r['name']} ({r['giver']})" + (f", for {r['group']}" if r["group"] > 1 else ""))


if __name__ == "__main__":
    listed(Q)
