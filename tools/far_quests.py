"""Phase 81: the far road, levels 20 to 35: one story that all three cities share, from the Redrock Badlands to the Stormspire;
quests that lead a group down into the Cinderdeep Mines, the Hollowmere Crypts and the Stormspire Ruins; and errands for one
alone in between. Data only, as tools/middle_quests.py has it (which says what a step is); tools/gen_quests.py makes the quests
and the people, tools/gen_items.py the items, tools/gen_world.py the camps. `python3 tools/far_quests.py` lists them."""
from __future__ import annotations

from middle_quests import GUARD, WARDENS, WATCH, listed, made, row

ITEMS = [
    ("broken_seal", "Keeper's Seal, Broken", "Half a wax seal: a crown cut in three. Whoever broke it did not bother to hide it."),
    ("waking_clay", "Tablet from a Golem's Mouth", "A tongue of fired clay with one word pressed into it, in letters nobody uses any more."),
    ("ember_third", "The Ember Third", "A third of a crown, red gold, as warm as a hand. The cut ends are very clean."),
    ("finch_letter", "Keeper Finch's Letter", "Eleven pages of apology, and one line of news."),
    ("whispering_cone", "Whispering Cone", "A pine cone from a hollow tree. It says one thing, over and over, in somebody else's voice."),
    ("oath_leaf", "Leaf of the Oath-Book", "Vellum, still wet. Name after name, and beside each one the same three words."),
    ("thorn_third", "The Thorn Third", "A third of a crown, green gold, worked like a bramble. It pricks whoever is not careful."),
    ("slate_letter", "Keeper Slate's Letter", "One line. He has gone over it twice, to be sure."),
    ("muster_token", "Muster Token", "An iron disc with a number on it. Somebody has been handing them out again."),
    ("cult_proclamation", "Ashen Proclamation", "Black paper, red ink. 'REJOICE: THE BLOOD IS FOUND.' There is a drawing of a face."),
    ("stone_third", "The Stone Third", "A third of a crown, white gold, plain as a wall. It is heavier than the other two together."),
    ("ogre_shackle", "Struck Shackle", "An iron ring, sawn through with something small, over a long time."),
    ("name_slab", "Slab with a Name", "A piece of the abbey wall as big as a book. The name on it can still be read."),
    ("storm_coil", "Storm Coil", "Copper wire round a glass rod. It ticks when the weather turns."),
    ("green_log", "Stolen Charcoal-Wood", "Alder, cut to length and well seasoned. Wat's mark is on the end."),
    ("sheep_bell", "Sheep Bell", "A tin bell with a tooth-mark in it. It still has a very hopeful sound."),
]

# As gen_quests.GIVERS: by the fires of the four outposts.
PEOPLE = [
    ("keeper_finch", "Keeper Humphrey Finch", "redrock_badlands", -7.5, -7.5, 0.785, "emberhold_watch",
     "Forgive me, I am not at my best. I had one thing to look after. One. For thirty years."),
    ("keeper_moor", "Keeper Elspeth Moor", "hollowpine_forest", -50.0, -9.5, 0.0, "thornwood_wardens",
     "Speak softly near the pines. They are empty inside, and an empty thing keeps whatever you put in it."),
    ("burner_wat", "Charcoal-Burner Wat Tallow", "hollowpine_forest", -50.0, 11.0, 3.1416, "",
     "Do not mind the smoke, it does not mind you. Ten days a stack takes, and I may not sleep for any of them."),
    ("keeper_slate", "Keeper Borun Slate", "gloomfen_bog", 6.0, -8.5, -0.6, "cragmouth_guard",
     "I do not talk much. If I have come this far to do it, you may take it that it matters."),
    ("mapseller_arden", "Map-Seller Avis Arden", "shattered_steppe", -5.5, -9.0, 0.55, "",
     "Maps! Steppe, tundra, waste. The barrows are marked in red. I have had to buy more red."),
    ("drover_rudd", "Drover Ansel Rudd", "shattered_steppe", 5.5, -9.0, -0.55, "",
     "Four hundred sheep I brought up here. Good grass, they told me. Nobody said good grass for what."),
]

# What the story ends in: a ring for whoever casts and one for whoever fights, as middle_quests.STORY_GEAR.
STORY_LEVEL = 35
STORY_GEAR = {
    "story_crown": [("finger", ("story_kept_word", "Ring of the Kept Word", "A sliver of three golds, twisted into one. It is a promise, and it is over."),
                     ("story_loosed_oath", "Ring of the Loosed Oath", "Barrow iron, with a thread of crown gold let into it. Ten thousand men were let go with this."))],
}

REDROCK, PINES, FEN, STEPPE = "redrock_badlands", "hollowpine_forest", "gloomfen_bog", "shattered_steppe"
MINES, CRYPTS, SPIRE = "cinderdeep_mines", "hollowmere_crypts", "stormspire_ruins"
ALL = {WATCH: 40, WARDENS: 40, GUARD: 40}

Q: list[dict] = []


def quest(*a, **k) -> None:
    Q.append(row(*a, **k))


# ------------------------------------------------------------------------------------------- the crown in three

quest("crown_tin", "The Biscuit Tin", "keeper_finch", 21, REDROCK, [
          ("gather", ("broken_seal", ["redrock_outlaw", "bandit_sharpshooter", "outlaw_marksman"], 0.45), 4, "Find 4 broken seals on the outlaws of the Redrock")],
      "When the last empire fell, its crown was cut in three. Each city took one piece, and one person in each city was told of it. In Emberhold that was me. I kept it in a biscuit tin. Last spring it was gone, and I have had letters from the other two. Theirs went the same night.",
      "Look for a broken seal: a crown, in three pieces. Outlaws keep anything with wax on it.", "I have looked in the tin again. I look every day. I do not know why.",
      "All four are mine. They broke the seal here, looked inside, and were too frightened to sell it. They only passed it on. Now who would frighten an outlaw?",
      xp=0.15, faction={WATCH: 40}, kit=["t3_shoulders"])
quest("crown_clay", "One Word in Clay", "keeper_finch", 23, REDROCK, [
          ("gather", ("waking_clay", ["clay_golem"], 0.4), 4, "Take 4 clay tablets from the mouths of the clay golems")],
      "The clay golems began to stand up in spring. The hills had been hills for a thousand years, and then a box went by along the road. I do not believe in chance, I am a Keeper. Look in their mouths. The old storm-mages always left the word in the mouth.",
      "They do not bite. They do everything else.", "Under the tongue. If they have a tongue.",
      "I can read this. I wish I could not. It says 'RISE'. Nobody woke them. They heard their emperor's crown go by, and they did what they were made to do. And it was only a third of it.",
      after=["crown_tin"], xp=0.15, faction={WATCH: 40}, kit=["t3_feet"])
quest("crown_mines", "Under the Whip", "keeper_finch", 25, MINES, [
          ("kill", ["mine_ogre"], 6, "Slay 6 mine ogres in the Cinderdeep Mines, in company"),
          ("gather", ("ember_third", ["mine_ogre", "cinder_sprite"], 0.2), 1, "Find the Ember Third in the Cinderdeep Mines")],
      "The outlaws passed it to the ogres, and the ogres are digging north. Now I know why. You do not dig north for fire. You hold a thing like that in your hand, and it pulls. Please, bring it back to me. And do not go alone. I went alone, as far as the gate, and I am ashamed to say that I stood there.",
      "The mines are in the north-west of the badlands. Take somebody who does not mind the heat.", "It is red gold, and warm. If it tells you to turn north, put it in your bag.",
      "Oh, thank goodness. ...Hello, you old thing. No, keep it, please. I have shown what my keeping is worth. Take it to Elspeth Moor in Hollowpine: she is the clever one of us.",
      after=["crown_clay"], group=2, xp=0.25, faction={WATCH: 60}, kit=["t3_legs"])
quest("crown_letter", "Eleven Pages of Apology", "keeper_finch", 25, PINES, [
          ("deliver", "finch_letter", "keeper_moor", "Take Keeper Finch's letter to Keeper Elspeth Moor in Hollowpine Forest",
           "Humphrey. He always did go on. ...'It pulls to the north.' That is all he needed to write. Come away from the trees and tell me the rest.")],
      "I have written to Elspeth. It came out rather long. Back to the shore, then west into the pines, and look for the camp with the charcoal smoke. Tell her that I am sorry. I have put it in the letter, but tell her too.",
      "Eleven pages. I left out the worst parts.", "West from the lighthouse, into the pines.",
      "He kept it safe for thirty years and lost it in one night, and now he thinks that he is the man of that one night. People do. Well. We have one third. Let us find mine.",
      after=["crown_mines"], turn_in="keeper_moor", give="finch_letter", xp=0.1, faction={WATCH: 20, WARDENS: 20})
quest("crown_whispers", "What the Pines Heard", "keeper_moor", 27, PINES, [
          ("gather", ("whispering_cone", ["hollowpine_elder"], 0.4), 5, "Gather 5 whispering cones from the hollowpine elders")],
      "They carried my third through this forest, by night, and they talked. People do, in the dark. And the pines are hollow, and what is said beside a hollow thing stays in it. Bring me cones from the oldest of them. We shall listen to thieves.",
      "Do not talk near them yourself, unless you want it repeated.", "The oldest ones. The young ones only do birdsong.",
      "Listen. '...to those who swore. They will know it. They swore to serve him past death.' And then a splash. There is only one place where people swore such a thing, and it lies under the Gloomfen.",
      after=["crown_letter"], xp=0.2, faction={WARDENS: 60}, kit=["t4_hands"], min_level=22)
quest("crown_oath", "Three Words by Every Name", "keeper_moor", 29, FEN, [
          ("talk", "keeper_slate", "Find Keeper Borun Slate in the Gloomfen Bog",
           "Elspeth sent you. Good. My third is gone too. I followed it here. The drowned carry pages about, in their hands, as if they were looking for somebody to give them to. I should like to see some."),
          ("gather", ("oath_leaf", ["drowned_bones", "bog_wisp"], 0.45), 4, "Gather 4 leaves of the oath-book from the dead of the Gloomfen")],
      "Borun Slate keeps the third third, for Cragmouth, and he has gone ahead into the Gloomfen, because Borun does not write letters, he goes. Find him. He will be the one who is not saying anything.",
      "North, along the road, until your boots fill.", "Pages. Wet ones. The dead have them.",
      "'Until he comes.' Every name. The monks swore to serve until the emperor came back for them. Nobody could let them off it. He was dead, and he never came. And now somebody carries his crown past their door.",
      after=["crown_whispers"], turn_in="keeper_slate", xp=0.2, faction={WARDENS: 30, GUARD: 30}, kit=["t4_wrist"], min_level=24)
quest("crown_abbey", "Until He Comes", "keeper_slate", 30, CRYPTS, [
          ("kill", ["tomb_knight"], 6, "Put 6 tomb knights to rest in the Hollowmere Crypts, in company"),
          ("gather", ("thorn_third", ["tomb_knight", "hollowmere_shade"], 0.2), 1, "Find the Thorn Third in the Hollowmere Crypts")],
      "They took Elspeth's third down into the abbey and showed it to the dead. The dead got up. I heard them, from here: three hundred years of kneeling, and all of them standing up at once. Go down. Bring the thing out. Not alone. I have dug people out of holes. I do not want to dig out you.",
      "North-east, under the bank. Bring a light for each hand.", "Green gold. Like a bramble. Wear a glove.",
      "That is Elspeth's. She will pretend that she is not pleased. ...They asked you something, the knights. Did they not? 'Is he come?' They asked me too. I did not know what to say either.",
      after=["crown_oath"], group=2, xp=0.3, faction={GUARD: 60, WARDENS: 40}, kit=["t4_arms"], min_level=25)
quest("crown_muster", "Knights with Numbers", "keeper_slate", 32, STEPPE, [
          ("deliver", "slate_letter", "mapseller_arden", "Take Keeper Slate's letter to the map-seller on the Shattered Steppe",
           "A letter, for me? 'Mark every barrow that is open.' That is all? I like him. But friend, I have run out of red ink. And they have started to wear numbers. Get me a few, will you? I want to see how high it goes."),
          ("gather", ("muster_token", ["barrow_knight"], 0.5), 4, "Take 4 muster tokens from the barrow knights")],
      "Two of three. The last is mine. East, on the steppe, the barrows are opening. There is a woman there who sells maps, and marks each one as it opens. Take her this. She sees more than she says. I would know.",
      "Up out of the bog, and east.", "Iron, round, with a number. They wear them at the neck.",
      "Four, nineteen, two hundred and six... and nine thousand, eight hundred and forty. Oh. They are not wandering. They are being counted. You only count men when you mean to use them.",
      after=["crown_abbey"], turn_in="mapseller_arden", give="slate_letter", xp=0.2, faction={GUARD: 40}, kit=["t4_feet"], min_level=27)
quest("crown_blood", "The Blood Is Found", "mapseller_arden", 34, STEPPE, [
          ("kill", ["cinder_zealot"], 8, "Slay 8 cinder zealots on the Shattered Steppe"),
          ("gather", ("cult_proclamation", ["cinder_zealot", "ashen_acolyte"], 0.4), 3, "Take 3 proclamations from the Ashen Cult")],
      "It is the Ashen Cult that counts them. They nail papers to the old stones, and when I come near they take them down again and look at me. I have a bad feeling about those papers. Get me one, before they burn them. Get me three. I should like to be sure that I am wrong.",
      "They fight better near their fires. So do not go near their fires.", "Black paper. Red ink. They think that it looks well.",
      "...That is a good likeness. They have even got the hat. Very well. Halveth was the last emperor. Arden is what his daughter called herself, when she cut up the crown and went to sell maps. We have all sold maps. You need an heir to wear it, you see, or it is only a hat with points. They have two of us to find: the last third, and me.",
      after=["crown_muster"], xp=0.25, faction=ALL, min_level=29, kit=["t4_waist"])
quest("crown_throne", "The Empty Throne", "mapseller_arden", 35, SPIRE, [
          ("kill", ["spire_zealot"], 8, "Slay 8 spire zealots in the Stormspire Ruins, in company"),
          ("gather", ("stone_third", ["spire_zealot", "ruin_golem"], 0.2), 1, "Take the Stone Third out of the Stormspire")],
      "The Stormspire was his hall. The throne is still up there, and they have put Borun's third on the seat, on a cushion, to wait for my head. I am not going to run. I have run since before I was born. Bring it here, to me, with the other two. I have an idea, and it frightens me, and that is usually how I can tell.",
      "South-west... no. I have it upside down. North-east! It is my own map, too.", "White gold. Quite plain. It is the heavy one.",
      "Hold my hat. ...There. It is cold. I can hear them, all of them, standing in the dark with their numbers on. Listen: 'I AM HALVETH'S BLOOD, AND I HAVE COME. IT IS OVER. GO TO SLEEP.' ...Did you feel that? Like a held breath. It will take years to reach the last of them, down in the deep barrows. But it is on its way. Now take this off me, quick, before I get to like it.",
      after=["crown_blood"], group=2, xp=0.4, faction=ALL, choices="story_crown", min_level=30)
quest("crown_home", "Three Tins", "mapseller_arden", 35, STEPPE, [
          ("talk", "keeper_slate", "Give Keeper Slate the Stone Third back", "Hm. ...She let them go? All of them? Hm. No, I have something in my eye. It is the bog."),
          ("talk", "keeper_moor", "Give Keeper Moor the Thorn Third back", "I am not pleased, I am only relieved, they look alike. Shh. Hear that? A bird. In the pines. A real one."),
          ("talk", "keeper_finch", "Give Keeper Finch the Ember Third back",
           "Back to me? After... She said what? 'Tell him that it has to be somebody who minds.' Oh. Oh dear. I shall buy a better tin.")],
      "A crown that anybody can put together is an accident waiting for a fool. I was the fool today, and it went well, once. So: three pieces, three cities, three people who will lie awake over them. Take them back for me. The bog, the pines, the badlands. And then sit down somewhere. You have earned it.",
      "Tell Humphrey that it has to be somebody who minds. He will know.", "Three pieces. Do not hold them all in one hand.",
      "Done? Then I am a map-seller again. Here is a map. No, no charge. It is of nothing much, a few hills and a road. I have marked the place where you did a very large thing and nobody saw.",
      after=["crown_throne"], xp=0.3, faction=ALL, min_level=30)

# ------------------------------------------------------------------------------------------- down, in company

quest("mines_gate", "The Hot Dark", "roadcaptain_imke", 22, MINES, [
          ("visit", MINES, "Go into the Cinderdeep Mines with company", "The mines are in the north-west of the badlands, where the cart track ends. {map} opens the map. Take a group, or a companion hired in a city."),
          ("kill", ["slag_beetle", "cinder_sprite"], 10, "Slay 10 slag beetles or cinder sprites in the Cinderdeep Mines, in company")],
      "I need the first halls of the Cinderdeep clear, and I need whoever does it to come back and tell me how. So: not alone. One of you to be hit, one to mend, the rest to hit back. It is a hole full of burning beetles. It does not care how brave you are.",
      "Drink first. Drink again. Then go in.", "In, clear the first halls, out. I do not pay for the second part of a story that has no end.",
      "All of you? And only a bit singed. Then I can send wardens in behind you. Good work.", group=2, xp=0.2, max_level=35)
quest("mines_shackles", "Sawn Through", "roadcaptain_imke", 24, MINES, [
          ("gather", ("ogre_shackle", ["mine_ogre"], 0.5), 4, "Take 4 struck shackles from the mine ogres")],
      "Somebody in those mines is sawing through chains. The ogres go round picking up the shackles and cannot think how it happens. I can. It means there are people alive down there, with a file and a great deal of patience. Bring me some of those shackles, so I know how many to look for.",
      "And if you see somebody small with a file, you did not see them.", "Sawn ones. The whole ones are only sad.",
      "Four. And two more came in last night by themselves, on foot, asking for you. They would not say your name. They said 'the ones who made the noise'.",
      after=["mines_gate"], group=2, xp=0.2, max_level=35, kit=["t3_head"])
quest("crypts_gate", "Cold Stairs", "bogwarden_hesper", 28, CRYPTS, [
          ("visit", CRYPTS, "Go down into the Hollowmere Crypts with company", "The stairs are in the north-east of the bog, under the bank. {map} opens the map. Take a group, or a companion hired in a city."),
          ("kill", ["crypt_ghoul", "hollowmere_shade"], 10, "Lay 10 ghouls or shades to rest in the Hollowmere Crypts, in company")],
      "Something down there has learned to use the stairs. That is new, and I do not like new. The first halls want clearing before it learns to use the door. Take friends. The cold in there gets into one person faster than into three.",
      "Stay together. If you count one more of you than you brought, come up.", "The first halls. Leave the deep ones to sleep.",
      "Everybody warm? Everybody the same as before? Humour me. Say something only you would say. ...Good.", group=2, xp=0.2, max_level=40, min_level=24)
quest("crypts_names", "Somebody's Name", "keeper_slate", 31, CRYPTS, [
          ("gather", ("name_slab", ["tomb_knight", "hollowmere_shade"], 0.35), 4, "Bring 4 slabs with names out of the Hollowmere Crypts")],
      "I am a stonecutter, when I am not this. The abbey had a wall with every name on it. The knights broke it up and carry the pieces. I think each looks for his own, and they have forgotten how to read. Bring me a few. I can put a wall together.",
      "Mind the corners. It is good stone.", "Slabs. With letters. The size of a book.",
      "Aldwin. Perrat. Oswy the Younger. ...I shall read them out as I set them. Loudly. It is not far down.", after=["crypts_gate"], group=2, xp=0.2, max_level=40,
      faction={GUARD: 40}, kit=["t4_shoulders"], min_level=26)
quest("spire_gate", "The Bottom of the Stairs", "outrider_vashti", 34, SPIRE, [
          ("visit", SPIRE, "Go into the Stormspire Ruins with company", "The tower is in the north-east of the steppe. {map} opens the map. Take a group, or a companion hired in a city."),
          ("kill", ["spire_zealot"], 8, "Slay 8 spire zealots in the Stormspire Ruins, in company")],
      "My riders will not go near the Stormspire, and I do not order people to do what I would not. But I would go, with the right company. So find it. The zealots hold the lower halls. Clear them, and look at the stairs for me: whether they still go up.",
      "If your hair stands on end, lie down. I am not joking.", "The lower halls. The upper ones are another day's work, and another day's friends.",
      "They still go up. I was half hoping. Thank you. Now I have to think of something to do about it.", group=2, xp=0.2, max_level=45, min_level=30)
quest("spire_coils", "Caged Weather", "drover_rudd", 35, SPIRE, [
          ("gather", ("storm_coil", ["ruin_golem"], 0.5), 4, "Take 4 storm coils out of the ruin golems")],
      "Every time that tower hums, my sheep run in a circle. I had a word with a tinker. He says it is the golems: there are coils in them, winding the weather up like wool. Pull out a few. I would not ask, but one of the rams has started to spark.",
      "Take somebody. And do not wear a tin hat.", "Copper, round a bit of glass. It ticks.",
      "Listen. Nothing. They are only standing there, chewing. That is the loveliest thing I ever saw a sheep do.", after=["spire_gate"], group=2, xp=0.2, max_level=45,
      kit=["t5_waist"], min_level=30)

# ------------------------------------------------------------------------------------------- along the way

quest("redrock_tuskers", "Dinner for Eleven", "keeper_finch", 21, REDROCK, [
          ("kill", ["tusker"], 6, "Slay 6 tuskers in the Redrock Badlands")],
      "The wardens have been very kind to an old man who lost a crown, and I have eaten their food for a month. I should like to give something back. There are tuskers in the west, near the road, with tempers. Six of them would feed the whole camp. I can cook. I had thirty years with nothing to do but guard a tin.",
      "They charge in a straight line. Be somewhere else.", "Six. Eleven wardens, and Imke eats for two.",
      "Splendid! There will be crackling. Sit down, sit down. You are the first person I have managed to feed this year.", xp=0.12)
quest("hollowpine_alder", "Ten Days Without Sleep", "burner_wat", 24, PINES, [
          ("gather", ("green_log", ["redrock_ogre", "mirefolk_chieftain", "obsidian_beetle"], 0.55), 4, "Get back 4 loads of charcoal-wood from the ogres, mirefolk and beetles of Hollowpine")],
      "I sat up nine nights with a stack, and on the tenth I closed one eye. One! And they had my alder. Seasoned a whole year. The ogres burn it, the mirefolk make spears of it, and the beetles eat it. Four loads would save the winter. My mark is on the ends.",
      "A W, or an M. It depends on how you hold it.", "Alder. If it has bark on, it is somebody else's bad luck.",
      "That is mine! And that. ...That one has been chewed, but I will not be proud. Sit by the fire. You watch it. I am going to close both eyes.", xp=0.12, kit=["t3_waist"])
quest("gloomfen_lurkers", "What Waits Under the Boards", "keeper_slate", 27, FEN, [
          ("kill", ["fen_lurker"], 6, "Slay 6 fen lurkers in the Gloomfen Bog")],
      "I have been mending Hesper's boardwalk. It is something to do with the hands. Twice now something has taken the board out of them, from below. I will not build a road for people to be eaten on. Six of them. Then I can finish.",
      "Tread heavily. They like it, and they will come up.", "They come up when you stand still. So stand still.",
      "I heard. The frogs stopped. ...There, the last board. Walk on it. No creak. That is how you know it is right.", xp=0.15, faction={GUARD: 30})
quest("hollowpine_widows", "Not on My Woodpile", "burner_wat", 28, PINES, [
          ("kill", ["gloom_widow"], 8, "Slay 8 gloom widows in Hollowpine Forest")],
      "You know the small ones? The ones that sit in the woodpile, and you say 'good morning'? These are not those. They are as big as my sledge, and they have found out that charcoal burners sit still for ten days. Eight fewer, please. I cannot run. The stack would go out.",
      "They do not like fire. I do, so we do not agree on anything.", "Eight. I have counted. I have nothing else to do at night.",
      "I said 'good morning' to the woodpile, and nothing answered. You have no idea.", xp=0.2, min_level=22)
quest("gloomfen_eyes", "Too Many Eyes", "bogwarden_hesper", 29, FEN, [
          ("kill", ["mire_horror", "rotwood_treant"], 8, "Slay 8 mire horrors or rotwood treants in the Gloomfen Bog")],
      "There is a stretch in the north-east where nothing croaks, nothing hums and nothing floats. I marked it on my map with a small drawing of an eye, and then I had to keep adding eyes. Go and take some of them away. The dead trees that walk there are no better.",
      "Do not count the eyes. It wants you to count the eyes.", "Not done? I am not surprised. I have been putting it off for six years.",
      "A frog, there! In the quiet part! I shall have to rub out so many eyes.", xp=0.2, min_level=24)
quest("steppe_kindling", "Fires in Dry Grass", "drover_rudd", 30, STEPPE, [
          ("kill", ["ashen_acolyte"], 8, "Slay 8 ashen acolytes on the Shattered Steppe")],
      "Do you know what a grass fire does? It does not burn you. It runs past you, and then there is nothing for forty miles. And these grey fools light fires and dance round them. In summer! Eight of them, and I might sleep. It is not religion that I mind, it is sparks.",
      "They are by the south road, for the most part. Stamp out what you find.", "Look for smoke. Then look for idiots.",
      "Green as far as you can see. You will not find a drover who asks for more than that.", xp=0.2, min_level=25)
quest("steppe_bells", "Forty Sheep Short", "drover_rudd", 31, STEPPE, [
          ("gather", ("sheep_bell", ["plains_stalker"], 0.55), 5, "Get back 5 sheep bells from the plains stalkers")],
      "Four hundred, I brought. Three hundred and sixty, I have. The stalkers lie in the long grass, and all you hear is a bell that was going along, tink, tink, and then is not. I know that I will not get the sheep back. But every one of those bells had a name on it. Bring me a few.",
      "If you hear a bell in the grass, it is not a sheep.", "The big cats, in the long grass. They swallow them whole.",
      "Buttercup. Old Meg. The Bishop. ...I know, I know, they are sheep. You try being up here with nobody else to talk to.", xp=0.2, min_level=26, kit=["t4_waist"])
quest("steppe_harpies", "Hats, and What Takes Them", "mapseller_arden", 35, STEPPE, [
          ("kill", ["cliff_harpy"], 8, "Slay 8 cliff harpies on the Shattered Steppe")],
      "I have lost three hats, a week's worth of surveying and very nearly a donkey. The harpies nest in the broken walls, in the north, and they take whatever looks as if you like it. I cannot draw the north if I have to hold on to everything. Eight fewer, and I could finish the map.",
      "Look as if you do not care about anything you own.", "The north. The broken walls. Listen for laughing.",
      "Is that my hat? ...It is not my hat. But it is a very good hat. Thank you. I can draw the north now.", xp=0.2, min_level=30)


IDS = {q["id"] for q in Q}


def last_of_story() -> list[str]:
    return ["crown_home"]


def quests(coin_for) -> list[dict]:
    return made(Q, STORY_GEAR, coin_for)


if __name__ == "__main__":
    listed(Q)
