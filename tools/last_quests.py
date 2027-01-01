"""Phase 84: the last stretch, levels 50 to 60: one story for all three cities, of an egg that is missing from a nest, from the
Stormcrown Peaks to the door of the Obsidian Citadel and back up to the door of the Emberwyrm's Lair (only a raid goes in by
either, so nothing of the story does); something to do in there for those who raid; and errands for one alone in between. Data only, as tools/middle_quests.py has it (which says what a
step is); tools/gen_quests.py makes the quests and the people, tools/gen_items.py the items, tools/gen_mobs.py the creatures
and tools/gen_world.py the camps. `python3 tools/last_quests.py` lists them."""
from __future__ import annotations

from middle_quests import GUARD, WARDENS, WATCH, listed, made, row

ITEMS = [
    ("old_shell", "Bit of Old Shell", "As thick as a roof tile, red inside. It has been lying in the snow for a very long time, and it is still not quite cold."),
    ("watch_log", "Page of the Old Watch-Log", "Sixty years old, and chewed. The hand gets worse towards the morning."),
    ("glass_heel", "Heel of Black Glass", "The print of a heel, but the wrong way round: it was not pressed into anything. It was left behind."),
    ("singed_blanket", "Singed Blanket", "Good wool, from some farm. Scorched in the middle, in a ring, as if something round and hot had been lying on it."),
    ("cradle_key", "Key of Black Glass", "It has never been sharp. Somebody has gone over all of the edges with sand, and a great deal of patience."),
    ("cradle_lining", "Lining of a Glass Cradle", "A scrap of somebody's wedding quilt, folded in four. It smells of smoke and of milk."),
    ("caller_orders", "Marching Orders", "'Two to carry. Two to sing. Do not let it get cold. Do NOT drop it.' The last line is underlined three times."),
    ("listening_coil", "Listening Coil", "A spring out of a golem's ear, if that was an ear. Hold it still, and it goes on beating."),
    ("frozen_piton", "Frozen Piton", "An iron peg with an eye in it, and a name scratched round the eye. No rope."),
    ("toll_stone", "Toll-Stone", "A flat stone with a hole. Whoever pays the giants gets one, and may walk by. They have given out a good many, lately."),
    ("seventh_egg", "The Seventh Egg", "It is as big as a bucket, and much heavier than it looks. Put your ear to it. No, the other way up."),
    ("drake_down", "Drake Down", "The soft grey stuff from under a drake's wing. Nobody believes in it until they have had it in their hands."),
    ("sky_jar", "Jar with Something in It", "It hums. Do not open it. Do not ask how one knows that one is not to open it."),
    ("window_pane", "Pane of Citadel Glass", "Black, until you hold it up to the sun. Then it is every colour that there is."),
    ("snow_letter", "Letter Out of the Snow", "'We are nearly at the top. You should see it!' The rest is rubbed away."),
    ("golem_spring", "Golem Spring", "As long as your arm. It wants very badly to be straight, and it is only waiting for you to look away."),
    ("milk_tooth", "Drake's Milk Tooth", "Three inches long, and hollow. They fall out in the second summer, and the drakes look so offended."),
    ("hoard_trinket", "Somebody's Trinket", "A comb, a thimble, a child's spoon. It was not worth anything. Somebody missed it, all the same."),
]

# As gen_quests.GIVERS: by the fires of the two outposts, and one by the door of the Lair.
PEOPLE = [
    ("nestwatcher_gisla", "Nestwatcher Gisla Rook", "stormcrown_peaks", -5.5, -9.0, -2.59, "",
     "Sh! Third ledge, left of the big icicle. She is teaching them to fall. ...There! Did you see that? Oh, he was furious."),
    ("ropewarden_halvard", "Ropewarden Halvard Sten", "stormcrown_peaks", 5.5, -9.0, 2.59, "",
     "Let me see your boots. ...Hm. And your knots. ...Hm. All right. You may ask me something."),
    ("sparkwright_dorrit", "Sparkwright Dorrit Spindle", "stormcrown_peaks", 9.5, 1.0, 1.5708, "",
     "Don't touch that! Or that. You can touch this one. No, sorry, you can't. Have you got a wooden leg at all? Pity."),
    ("glazier_tarn", "Glazier Ambrose Tarn", "ashen_reach", -209.5, 147.5, -1.5708, "",
     "You are in my light. No, stay, you have quite a nice shadow. I have not had anybody to put a window in front of for ages."),
    ("breathkeeper_solvi", "Breathkeeper Solvi Hald", "stormcrown_peaks", 284.0, -338.0, 2.2, "",
     "(Whispering.) Four hundred and six. ...Four hundred and seven. Sit, if you must. Not there, that is the nest."),
]

# What the story ends in: something for the ear, for whoever casts and for whoever fights, as middle_quests.STORY_GEAR.
STORY_LEVEL = 60
STORY_GEAR = {
    "story_seven": [("ear", ("story_first_cry", "The First Cry", "A little bell of red shell. It rings when a storm is coming, and once, for no reason, every spring."),
                     ("story_shell_stud", "Stud of Red Shell", "A chip out of the seventh shell. She let you keep it. At any rate, she did not say anything."))],
}

REACH, PEAKS, CITADEL, LAIR = "ashen_reach", "stormcrown_peaks", "obsidian_citadel", "emberwyrm_lair"
ALL = {WATCH: 50, WARDENS: 50, GUARD: 50}

Q: list[dict] = []


def quest(*a, **k) -> None:
    Q.append(row(*a, **k))


# ------------------------------------------------------------------------------------------- the seventh egg

quest("seven_shells", "Six and One", "nestwatcher_gisla", 51, PEAKS, [
          ("gather", ("old_shell", ["thunderhawk", "ash_wyrmling"], 0.45), 5, "Find 5 bits of old shell among the thunderhawks and ash wyrmlings")],
      "I watch nests. Thirty years. Any other mother up here you can set your clock by, but HER I cannot make out. She turns over, and she turns over. So I went and looked at where she hatched her last brood, high up, and it is empty now. Seven hollows. But the hawks have been at the shells, for their nests, and the wyrmlings chew on them. Get me some.",
      "Red on the inside. You cannot mistake it, it is the only thing up here that is not grey.", "Tap it. Bird's egg goes tick. Hers goes tock.",
      "Now be quiet, I am doing a puzzle. This goes here, and that one... four. Five. Six. Six eggs hatched out of that nest. I have been over it three times. Six shells, and seven hollows. ...So where is the other one?",
      xp=0.2, faction={WATCH: 20, WARDENS: 20, GUARD: 20}, kit=["t7_arms"], min_level=47)
quest("seven_log", "The Hand Gets Worse", "nestwatcher_gisla", 52, PEAKS, [
          ("talk", "stormwatcher_alaric", "Ask Stormwatcher Alaric who was on watch when she last came home",
           "Sixty years back? That was the old watch-house, on the west ledge. The snow took it. They wrote down everything, mind you, we always have: wind, cloud, who burned the porridge. The stormfangs den in it now. If there is a log left, it has got teeth-marks in it."),
          ("gather", ("watch_log", ["stormfang"], 0.45), 5, "Get 5 pages of the old watch-log back from the stormfangs")],
      "She flew once in all that time. Once! You know what came of it, you have walked across it. And whoever takes an egg takes it when the mother is out. So I want to know about that night. Not about the fire, everybody tells you about the fire. About afterwards. When she came home.",
      "Alaric keeps the watch. Ask him who kept it before.", "West. They hunt in threes, and the one that you can see is the one that wants to be seen.",
      "'Second hour. She is back. Third hour. She is going round and round. Fourth hour. She is turning over the stones, one at a time, and putting them back.' And here, at the bottom, he could hardly hold the pen. 'Toward morning she made a sound. I have children. I know what that was.' ...She came home, and she counted.",
      after=["seven_shells"], xp=0.2, kit=["t7_legs"], min_level=47)
quest("seven_heels", "Who Walks on Glass", "nestwatcher_gisla", 53, REACH, [
          ("talk", "gravekeeper_maudry", "Ask Gravekeeper Maudry what she saw on the morning after the fire",
           "I have not told anybody this, because I was nine, and they said that I had dreamed it. A man came down off the mountain. He was all black, and he shone. He was carrying something, wrapped in his own two arms, and wherever he put his feet they stuck, and bits of him stayed behind. He was being so careful. He went west."),
          ("gather", ("glass_heel", ["deathless_knight", "glass_thrall"], 0.35), 4, "Find 4 heels of black glass: the knights and the thralls pick them up")],
      "So somebody went up there, while she was down here. Up my mountain, in the dark, past what was left of the brood. And came back with an egg that is as hot as a stove! Nobody could carry that. I should like to know who did. There is one person in the Reach who was there that day, and she misses nothing.",
      "South, by the camp. Maudry. She was a little girl, and nobody ever asks the little girls.", "Heels. Left, right, left. Take them to the glazier, he is at the same camp. If it is glass, he will talk about it whether you ask him or not.",
      "Oh! OH. Where did you get these? Do you know what this is? You do not make this. This is sand, ordinary sand, that she breathed on. It is a footprint of something that was made on the same night as the Ashen Reach. He stood up out of it, still soft, and the first thing that he did was to walk up the hill to see who had done it.",
      after=["seven_log"], turn_in="glazier_tarn", xp=0.25, kit=["t7_head"], min_level=48)
quest("seven_blankets", "What a Man of Glass Wants with Blankets", "glazier_tarn", 54, REACH, [
          ("gather", ("singed_blanket", ["glass_thrall"], 0.45), 5, "Take 5 singed blankets from the glass thralls")],
      "You know who he is, of course. There is only one. They call him the Tyrant, over in the Citadel, and he has thralls, poor things, they stood too near to him. I have sat here and watched them come and go. Do you know what they carry in, year after year? Not gold. Not swords. Blankets. Now what does a man of glass want with blankets?",
      "They were people. I cannot put them back. I have thought about it a good deal.", "Look in the middle of it. Go on. What shape is that?",
      "Round. It is round. He has been keeping it warm. Sixty years! He cannot hatch it, he has no warmth of his own, he is a window. So he steals blankets. ...I always thought that he took it out of spite. Look at how this one is mended. That is not spite. I think that he was the youngest, and nobody had counted him.",
      after=["seven_heels"], xp=0.25, min_level=49)
quest("seven_cradle", "All the Edges Sanded", "glazier_tarn", 55, REACH, [
          ("kill", ["glass_thrall", "deathless_knight"], 6, "Slay 6 glass thralls or deathless knights, so that nobody stands between Ambrose and the little window"),
          ("gather", ("cradle_key", ["glass_thrall"], 0.2), 1, "Find the thrall who has the key to the cradle, for Glazier Ambrose Tarn")],
      "There will be a key. He locks things. I want to know if it is still in there. You need not go in, for goodness' sake, that takes a whole raid and most of an evening. There is a little window at the side of the gate. I have seen the light in it from here, every night. It was the only warm window in the whole of that place. It has been dark since the autumn. I can see in from here, I have ground a glass for it, if only they would not stand about in front.",
      "Do not touch the walls. He can feel it.", "Bring the key here, to me. I want to hold it up next to the lock, in my long glass, and see if it is the right one.",
      "That is the one, look, the same teeth! And behind the lock there is... wait. Empty. Since the autumn! A cradle, and all of its edges sanded. And he sits at the back, and breaks things. Somebody took it from him! And at just about that time, up there, she began to turn over in her sleep. I was so pleased that it was a story about glass. It is not, is it?",
      after=["seven_blankets"], xp=0.25, min_level=49)
quest("seven_orders", "Do NOT Drop It", "glazier_tarn", 56, PEAKS, [
          ("deliver", "cradle_lining", "nestwatcher_gisla", "Take the lining of the cradle to Nestwatcher Gisla on the Stormcrown",
           "Smell that. No, go on. Milk! That is how they smell, when they are nearly ready. It is not sixty years dead, it is sixty years SLOW. He has kept it just warm enough, all this time. ...And if it was moved in the autumn, then it was moved to somewhere warmer. Who has been coming up my mountain since the autumn, with a great many candles?"),
          ("gather", ("caller_orders", ["wyrmcaller"], 0.4), 4, "Take 4 marching orders from the wyrmcallers")],
      "Your nest lady ought to see this. I scraped it out of the cradle, no, I did not go in, I have a long stick. It is a bit of a wedding quilt. I can tell you about glass, but this smells of something, and I do not know what of. She will. Take it up to her. And tell her that I should like to see a nest one day, if she would not mind the talking.",
      "North, and then up. Carry it in your coat.", "They walk in twos, and they sing. It sounds like something being unscrewed.",
      "'Two to carry. Two to sing. To the Lair, before the thaw.' They tried it with songs, and somebody took the song away from them. So now they have got something better. They are going to hatch it right at her ear. It will open its mouth, and it will cry for its mother. And no lullaby in the world is going to help us then. I would wake. So would you.",
      after=["seven_cradle"], turn_in="nestwatcher_gisla", give="cradle_lining", xp=0.25, kit=["t8_feet"], min_level=54)
quest("seven_beat", "It Is Not Theirs", "nestwatcher_gisla", 57, PEAKS, [
          ("talk", "sparkwright_dorrit", "Ask Sparkwright Dorrit about the golems that tick",
           "The ticking? Oh, I can do ticking! They all go at the same time, have you noticed? And they walk up and down in lines. Everybody thinks they're guarding something. They're not. They're LISTENING. They were set up to count her heart. Only since the autumn there's two. Get me the coils out of their ears, and I can tell you which way they were looking."),
          ("gather", ("listening_coil", ["storm_golem"], 0.45), 4, "Take 4 listening coils from the storm golems")],
      "They have it up here, and they will not have taken it straight in to her. She would know it at once. They will keep it somewhere close, until it is ready. But it has a heart, and that heart is going, and there is a girl with jars over there who says that she can hear the weather think. I never know what she is talking about. Ask her.",
      "Do not let her give you anything to hold.", "Both hands, and keep it away from your teeth. Then to Dorrit with them.",
      "Right, this one was looking over there, and that one over there, and if I draw a line... and a line... Ow. Sorry. Not you. There! Under the Lair, round the back, there's a ledge. And it's going ever so fast. Is it meant to go that fast? It's like somebody running down the stairs.",
      after=["seven_orders"], turn_in="sparkwright_dorrit", xp=0.25, kit=["t8_waist"], min_level=54)
quest("seven_rope", "Names Round the Eye", "sparkwright_dorrit", 57, PEAKS, [
          ("talk", "ropewarden_halvard", "Ask Ropewarden Halvard for a way up to the ledge behind the Lair",
           "There is a way. I fixed it myself, nine years ago, with five friends. I came down it alone. I have not been on it since. ...The pegs will still be there. But they are in the wrong hands. My friends are still climbing, you see. They do not know that they can stop."),
          ("gather", ("frozen_piton", ["stormlost_climber"], 0.4), 5, "Get 5 pitons back from the stormlost climbers")],
      "There's no going in by the front. It's all drakes and that lot with the candles. But there's a ledge, it's here, where my thumb is, and somebody must have been up there once, because I get a ping off it. Like iron. Halvard knows about iron. He doesn't talk much. I don't think it's me. Well, it might be me.",
      "Don't say anything about ropes. Or falling. Or last winter.", "They have them in their hands. They are looking for the next place to put one in.",
      "Ivar's. Small Ivar's. Ragnhild. Big Tomas, he never would scratch it properly. And this is Asta. ...Five. I have often wondered what I should do, if I had them here. I think that I shall put them in. In the same holes. And then you will go up on them. They would like that. They hated to do a thing for nothing.",
      after=["seven_beat"], turn_in="ropewarden_halvard", xp=0.25, kit=["t8_shoulders"], min_level=54)
quest("seven_toll", "You Hum It", "ropewarden_halvard", 58, PEAKS, [
          ("gather", ("toll_stone", ["storm_giant"], 0.45), 3, "Take 3 toll-stones from the storm giants")],
      "The rope is up. But it goes by the giants' sill, and nobody goes by there without a stone. They sell them. They have sold them to the callers all winter. I went to one of them, and asked what he was asking. He looked at me for some time. Then he told me that he had heard what they carried past him, in the basket, and that he did not want any more money. He wanted to be stopped.",
      "He will not make it easy for you. He is a giant, he has his pride.", "Three. You, and me, and one for whoever comes down with us.",
      "Three. And he told you what they do, when a little one cries up there? The giants? ...They hum. I have heard that, at night, on the wall, with my face against the stone. I thought that it was the wind, and that I was dying. I went to sleep. That is why I am alive. It was for some child of theirs.",
      after=["seven_rope"], xp=0.25, kit=["t8_hands"], min_level=54)
quest("seven_egg", "The One with the Warm Coat", "ropewarden_halvard", 59, PEAKS, [
          ("kill", ["wyrmcaller"], 6, "Slay 6 wyrmcallers on the Stormcrown"),
          ("gather", ("seventh_egg", ["wyrmcaller"], 0.15), 1, "Find the wyrmcaller who carries the egg")],
      "I have been up. I have looked. They take turns to carry it, under the coat, one of them for each watch. They are afraid of it. They ought to be afraid of what they are doing, and instead they are afraid of IT. It is this big. Take them on the ledges, one pair after another. You will know which one it is. He will be the only one up here who is not cold.",
      "Two hands. If you have to drop something, drop the sword.", "The one who walks as if he had a full cup.",
      "Give it here. No. No, you keep it. I do not... It moved. It put a foot against my hand. ...I have carried five people off this mountain, and they all weighed more than they ought to. This is the first one that kicked. Go to Gisla. Go on. Do not run. I shall walk in front of you, and say where the ice is.",
      after=["seven_toll"], turn_in="nestwatcher_gisla", xp=0.3, kit=["t8_legs"], min_level=54)
quest("seven_warm", "Tonight, or Tomorrow", "nestwatcher_gisla", 60, PEAKS, [
          ("gather", ("drake_down", ["storm_drake"], 0.45), 4, "Gather 4 handfuls of drake down from the storm drakes"),
          ("talk", "stormwatcher_alaric", "Tell Stormwatcher Alaric what you are going to do",
           "You are going to do WHAT? ...I have had a spear in my hand for eleven winters, and I have always known what it was for. You want me to stand on that ledge, without the spear, and hum. Kell will never speak to me again. He was seven, you know. ...How loud?")],
      "Sh, sh. There. Feel: here is the head, and it is already tapping. Tonight, or tomorrow. It must not come out here, with us. They look up, and whatever they see first, that is it, for good. I am not going to be anybody's mother at my age. And it has got to be warm until then. There is nothing like down for that. The drakes have it, under the wing. They will object.",
      "I shall keep it under my shawl. I have told it about you.", "Grey, and soft. If it is scaly, you have got hold of the wrong part. Then go to Alaric. He will shout. Let him.",
      "All of that, and he is going to hum? Alaric? Well, I never. ...Now wrap it up, and tuck that in. So. I have been looking at other people's nests for thirty years, through a glass. I have never been in one. I am coming with you as far as the door.",
      after=["seven_egg"], xp=0.25, faction=ALL, kit=["t8_arms"], min_level=54)
quest("seven_home", "Seven", "nestwatcher_gisla", 60, PEAKS, [
          ("kill", ["storm_drake", "wyrmcaller"], 6, "Clear the way to the old nest: 6 storm drakes or wyrmcallers"),
          ("deliver", "seventh_egg", "breathkeeper_solvi", "Carry the egg to the old nest, to Breathkeeper Solvi by the door of the Emberwyrm's Lair",
           "(Whispering.) Is that... No. You. You do it. The one at the end. It has been empty for so long that there is a flower in it. Mind the flower. ...Oh. She has stopped. She has stopped breathing. She is listening. Sit down. Sit DOWN."),
          ("sit", "Sit down beside the nest, and wait", "Press {sit}, or type /sit.")],
      "Listen to me. Nobody is going in there to fight her, not today. Others will, and I cannot tell them that they are wrong, they have lost too much. The old nest is outside, close by the door of the Lair, and the rock is warm there, because she is under it. One of the Watch sits there and counts her breaths. Put it into the seventh hollow. And then, I am told, you stop, and you sit there. That is the whole of it. I did not think of that. A singer did.",
      "I shall be watching. Third ledge, left of the big icicle. I shall be watching the whole time.", "It is talking. It is talking in there, in the shell! Do not stand about, go!",
      "I saw it. I had the glass on it, and then I could not see for a while, and then I could. One little cry, like a gate. And I thought, that is it, now we all burn. And up through the crack came one claw, as big as a door, and it felt along them. One. Two. Three. She went so slowly! Six. And then it stayed where it was. ...You sat there for an hour. You are covered in snow. They are all still humming down there, Alaric too, he does not know how to stop. Kell will go on asking for swords, and I will not argue with him. He was seven. But tonight she has counted, and it came out right. Come here. Come in, and get warm.",
      after=["seven_warm"], give="seventh_egg", xp=0.5, faction=ALL, choices="story_seven", min_level=54)

# ------------------------------------------------------------------------------------------- for raids, and in company

quest("citadel_gate", "An Honest Crack", "glazier_tarn", 55, CITADEL, [
          ("kill", ["citadel_sentinel", "obsidian_warden"], 10, "With a raid: break 10 sentinels or wardens in the Obsidian Citadel")],
      "People stand in front of that place and they say: it is so smooth. As if that were a good thing! Glass wants a flaw in it, or it does not know where to break, and then it breaks everywhere. Do him a favour. It takes a raid to get in at all, I know. But whenever there is one, put a crack or two in the statues. You will feel it when they ring.",
      "Mind your eyes. I mean that as a glazier.", "Ten. The big ones by the gate. They come in pairs, like bookends.",
      "I heard it! All the way over here. An F, and then something like a dropped tray. It is a better building now, believe me. It has a bit of character.",
      group=6, xp=0.3, min_level=50)
quest("citadel_panes", "Every Colour That There Is", "glazier_tarn", 57, CITADEL, [
          ("gather", ("window_pane", ["citadel_sentinel", "obsidian_warden", "citadel_flamecaller"], 0.4), 4, "With a raid: bring 4 panes of black glass out of the Obsidian Citadel, whole")],
      "I want to make one window. I have only ever mended them. For Maudry's place: there is no house yet, but there is going to be a wall, and I have asked her which way it ought to look. Four panes, and WHOLE, please. I know what I am asking. Everybody thinks that it is black. Hold one of them up to the sun, when you are outside. Go on. I will not tell you. I want you to see it.",
      "Wrap them in something. Not in your bedding. All right, in your bedding.", "Four. Not three and a lot of little ones.",
      "You held it up. I can see that you did, you have got that look. ...All of that was in her fire, and nobody noticed, because they were running. I cannot blame them. But somebody ought to have a window of it. Maudry says that she wants it in the kitchen.",
      after=["citadel_gate"], group=6, xp=0.3, kit=["t8_wrist"], min_level=54)
quest("lair_gate", "How Warm Is the Floor?", "stormwatcher_alaric", 58, LAIR, [
          ("kill", ["lair_drake", "wyrm_cultist"], 10, "With a raid: slay 10 lair drakes or wyrm cultists in the Emberwyrm's Lair")],
      "Every midwinter one of us goes in and puts a hand on the floor. That is how we know. Warm like a stone in the sun: good. Warm like a loaf: we sleep in our boots. This year I cannot get anybody in. The front hall is full of drakes, and of people with candles. If you are going in with a raid, clear me a way to one flagstone. I do not need the whole hall. I need this much.",
      "If you can hear her breathe, you have gone too far. If you cannot hear it any more, you have gone MUCH too far.", "One flagstone. That is all that I am asking for.",
      "I put my hand on it. Like a loaf. Like a loaf that has just come out. ...I am going to write it down as 'mild', because there are new people on the watch, and they ought to sleep while they can.",
      group=6, xp=0.3, min_level=53)
quest("lair_hoard", "A Thimble, a Comb", "stormwatcher_alaric", 59, LAIR, [
          ("gather", ("hoard_trinket", ["lair_drake", "emberwyrm_brood", "wyrm_cultist"], 0.4), 5, "With a raid: bring 5 trinkets out of the Emberwyrm's Lair")],
      "You will hear about the hoard. A thousand years of gold. I have seen a corner of it, and do you know what is on top? Spoons. She does not know what gold is. She took what people were holding. The brood play with it, and drag it about. I have a list here, it is as old as the Watch. What people wrote to us, and asked if we had found it. Nobody ever asked about gold.",
      "The small things. Leave the crowns.", "Five. A comb would be good. There are eleven people down for a comb.",
      "A thimble. I know this one: 'silver, a dent on the side, it was my mother's'. That is from before my grandfather. ...It will go to somebody. I shall find out who. It may take me a year or two. What else did you think that I do up here, when nothing happens?",
      after=["lair_gate"], group=6, xp=0.3, min_level=54)

quest("deep_stairs", "It Goes Down Further", "sparkwright_dorrit", 56, PEAKS, [
          ("delve", "See one floor of a delve to its end, in company", "The Delve-Wardens in Emberhold, Thornwood and Cragmouth open the way. Take a group, or companions: Banner-Sergeant Tyra hires them out by the fire here. Each floor asks for something: it is written at the side while you are there.", "thornwood_delver")],
      "I dropped something down a hole. It's not important what! It was in Thornwood, and the lady with the stairs says that nothing ever hits the bottom, because there isn't one. Well, that can't be right. I counted to four hundred, and then I had to go and have my tea. So could you go down a floor or so, and listen? For a sort of ticking? Take somebody along. It doesn't like people who are by themselves.",
      "If you do find it, don't wind it.", "Any of the stairs would do. Dorrit's Law: all holes are the same hole.",
      "And? Nothing? ...No, that's GOOD! That means that it's still falling! I've made something that's been falling for a month and a half, that's a record, isn't it? I'm going to write to the lady with the stairs.",
      group=3, xp=0.25, min_level=50)

# ------------------------------------------------------------------------------------------- along the way

quest("peaks_jars", "Something in a Jar", "sparkwright_dorrit", 51, PEAKS, [
          ("gather", ("sky_jar", ["thunderhawk"], 0.5), 5, "Catch what comes off 5 thunderhawks, in Dorrit's jars")],
      "So I've got these jars, right, and when a hawk goes off, bang, there's always a bit left over. It just runs away into the ground! It's such a waste. You hold the jar under it, and you put the lid on, and that's it. That's the whole of my life's work. Nobody's ever wanted to help before. Well, one did. He's all right now. His hair's lovely.",
      "Lid on FIRST, then look at it. Everyone does it the other way round.", "Is it humming? Then it's full. Is it whistling? Then put it down, and walk away. Quite fast.",
      "Five! Look at them! This one's cross, and this one's asleep, and I don't know what that one is. I'm going to hang them up along the path, for when it's dark. It's always dark. People keep walking off the edge. I thought that it might be nice if they didn't.", xp=0.2, min_level=46)
quest("reach_soup", "The Other Half of the Bowl", "brother_tobias", 51, REACH, [
          ("kill", ["deathless_wraith"], 8, "Lay 8 deathless wraiths to rest in the Ashen Reach")],
      "That is what becomes of us, you know. The wraiths. An adept lives on, and on, and every year there is a little less of him, and one day he puts out his hand for the spoon, and it goes through. They still come to table. I used to lay a place for them. There are so many out there now. I do not think that they want to frighten anybody. I think that they are hungry.",
      "Say grace, if you know one. They always liked that.", "Grey, and in a hurry, and they do not know where to.",
      "Eight. Thank you. ...I had my soup just now, and I caught myself leaving half of it. It is a habit. Then I thought, no. And I ate it up. It was quite good.", xp=0.2, kit=["t7_wrist"], min_level=46)
quest("reach_stands", "Knocking on the Air", "gravekeeper_maudry", 52, REACH, [
          ("kill", ["deathless_knight"], 8, "Slay 8 deathless knights in the Ashen Reach")],
      "I put the door-plates up again, where the houses were. And now there are knights, and they stop in front of them. They stand there, and read. All night. I do not know what they want, and they have begun to knock. There is no door! They knock on the air, and it makes a sound. I am not a nervous woman. But I have not slept since Tuesday.",
      "They are slow. They have all the time in the world, and they know it.", "Eight would do. I only want to be able to hear it when it is somebody real.",
      "Quiet. ...Do you know, I lay there, and then I got up after all, and I went and knocked on one myself. At the Martens'. I do not know why I did it. It did not make any sound. It was only air. I was quite relieved.", xp=0.2, min_level=47)
quest("peaks_fangs", "Three, and You See One", "ropewarden_halvard", 53, PEAKS, [
          ("kill", ["stormfang"], 8, "Slay 8 stormfangs on the Stormcrown")],
      "When somebody falls, we go down and fetch them. Always. That is the rule, and I made it. The stormfangs have learned it. They do not hunt the one who fell. They lie down beside him, quite quietly, and wait for us to come. I lost a good man last month, and the one that he went down for had only twisted his foot.",
      "If one of them lies down, do not go to it.", "There are always three. Count. If you have got to one, you have not finished counting.",
      "I had a fall on the east wall this morning. We went down, and we fetched him. That was all. Nobody was waiting. He complained the whole way up. I could have listened to it all day.", xp=0.2, min_level=48)
quest("reach_thralls", "They Stood Too Near", "glazier_tarn", 54, REACH, [
          ("kill", ["glass_thrall"], 8, "Release 8 glass thralls in the Ashen Reach")],
      "I said that they were people. I did not say how I know. My 'prentice went over there, three years ago, to get me a sample. He was a good boy, he had no fear at all, I ought to have taught him some. They do not feel it. I am nearly sure that they do not feel it. But there is one who stops here, sometimes, at the edge of the light. He looks at my tools. Let them go. Please.",
      "One clean blow. Glass does not mind breaking. It is the waiting that it cannot stand.", "Eight. You need not tell me, if one of them had a blue scarf.",
      "He did? ...He did. Well. I have swept up his corner, and I have kept the cutter for him, all this time. You take it. No? No. Then I shall put it in the frame, when I make that window. Glaziers do that. One is not supposed to tell people.", xp=0.2, min_level=50)
quest("peaks_climbers", "They Can Stop Now", "ropewarden_halvard", 55, PEAKS, [
          ("kill", ["stormlost_climber"], 8, "Lay 8 stormlost climbers to rest on the Stormcrown")],
      "You will see them on the walls, when the cloud comes down. They are all roped together. There is nobody on the other end. People have climbed this for a thousand years, because it is there. That is what we say. I used to say it myself. Somebody should go and tell them that it is there. That they have been. That it was very fine, and they can come down.",
      "Cut the rope first. Then they listen.", "They look up the whole time. Stand where they will see you.",
      "I was watching, from the sill. One after another. They let go. I have been afraid of that for nine years, that they would let go. And they only looked as if somebody had taken a pack off them.", xp=0.2, min_level=50)
quest("peaks_letters", "You Should See It", "ropewarden_halvard", 56, PEAKS, [
          ("gather", ("snow_letter", ["stormlost_climber"], 0.45), 5, "Find 5 letters that the stormlost climbers never sent")],
      "Everybody writes one, the night before the top. I hand out the paper. You write: 'we are nearly there'. You write: 'you should see it'. And then you put it in your coat, to send when you are down. I have got a box for the ones that came down. It is not a big box. I want the others. There is a postmistress in the tundra who tells me that there is no such thing as too late.",
      "Inside the coat. On the left. It is always on the left.", "Do not read them. I have read one. It was mine.",
      "Five. I will take them over myself, on the sledge. I have not been down from here in nine years. I thought that I would have to explain that to somebody. But nobody has asked. You are very restful, do you know that?", xp=0.2, min_level=51)
quest("peaks_candles", "Somebody Else's Birthday", "nestwatcher_gisla", 56, PEAKS, [
          ("kill", ["wyrmcaller"], 8, "Slay 8 wyrmcallers on the Stormcrown")],
      "Candles! On a nesting ledge! They go up there, in the one month when everybody wants to be left alone, and they light four hundred candles, and SING. I have had two mothers leave. One of them had been coming here since before I was born. I do not hold with killing things, I have spent thirty years not killing things. But I have looked at the matter from all sides.",
      "And blow them out. All of them. Wax is very bad for the feet.", "Red coats. Loud. You would think that it was somebody's birthday.",
      "She is back! The old one. She came in this morning, and she walked all round the ledge, and sniffed at it, and gave me SUCH a look. I said that I was sorry. She sat down in the end.", xp=0.2, min_level=51)
quest("peaks_springs", "It Wants to Be Straight", "sparkwright_dorrit", 57, PEAKS, [
          ("gather", ("golem_spring", ["storm_golem"], 0.5), 5, "Take 5 springs out of the storm golems")],
      "I'm building a thing. It's for when somebody's hanging over the edge, and you can't reach them. You'd go crank, crank, crank, and it goes SPROING, and up they come! It's only that my springs aren't good enough. I tried it on a sheep. She's fine! She's in the next valley, and she's ever so well thought of there. Golem springs, that's what it wants.",
      "Sit on it. If you let go of one, duck, and then wait, because it comes back.", "Long ones. They're in the knees. Don't stand in front of the knees.",
      "We tried it! With Halvard. He went up, and he came down, and he was standing there on the sill, just exactly where I said, and his hat came down after. He didn't say anything for a bit. And then he said, 'Again.' I think that was a joke! I think he made a JOKE!", xp=0.2, min_level=52)
quest("peaks_giants", "Not in the Mood for Music", "sparkwright_dorrit", 58, PEAKS, [
          ("kill", ["storm_giant"], 7, "Slay 7 storm giants on the Stormcrown")],
      "I put up a lightning rod. A proper one, iron, forty foot. It took me all summer. And a giant came along, and pulled it out, and picked his teeth with it! And then he bent it into a sort of loop, and gave it back. So I put up another one. They've had four. They think it's a GAME. I'm not laughing. It's forty foot of iron. Could you have a word with them? A loud one.",
      "They're all right, really. It's just that they're all right in such a big way.", "Seven. The one with the bit of iron behind his ear, he started it.",
      "It's still up! Three days! It's been hit eleven times, and it's gone all blue, and everybody in the camp can have a hot bath. I did that. ...I kept the loop. I've hung it over my bed. It is quite a nice loop.", xp=0.2, min_level=53)
quest("peaks_teeth", "Such an Offended Look", "nestwatcher_gisla", 59, PEAKS, [
          ("gather", ("milk_tooth", ["storm_drake"], 0.45), 5, "Collect 5 milk teeth from the storm drakes")],
      "A storm drake is not grown up, whatever it may tell you. It is somewhere in its second summer, and its teeth are loose, and it is in a dreadful temper. You would be too. They fly into things, on purpose. Now, I can tell from the teeth how old they are, and how many there will be of them next year, and nobody, NOBODY has ever done that before. Five. I would go myself, but they know me.",
      "If it stops in the middle, and feels about with its tongue, that is your moment.", "Hollow. Three inches. It will be very upset. Pretend not to notice.",
      "Second summer, second summer, third, second... and this one is a grandmother who has never lost it. Oh, bless her! There are going to be nine new ones, in the spring. Nine! I am going to have to buy another notebook. I never thought that I would fill this one.", xp=0.25, min_level=54)
quest("peaks_top", "Because It Is There", "ropewarden_halvard", 60, PEAKS, [
          ("kill", ["storm_drake", "storm_giant"], 10, "Clear the way to the summit: 10 storm drakes or storm giants")],
      "Since you came, two people have asked me if it can still be done. The top. I said no. I have said no for nine years, and it was true. And this morning I looked at your boots. ...There is a good week coming, Dorrit says so, she has it in a jar. If the last wall were clear, I could take somebody up. I could take YOU up. I should only want to be sure that we both come down.",
      "I have got the paper here, if you want to write to somebody.", "The last wall. Drakes above, giants below. We go in between, and we do not stop to admire it.",
      "...There. Now you have seen it. That is the sea, there, and that is the other one. You can see all three cities, if you know where to look. That smoke is somebody's kitchen. I always thought that it would be something grand, that one feels. And it is only: oh, look. There they all are. ...Mind the first step. It is the same way down.", xp=0.3, min_level=55)


IDS = {q["id"] for q in Q}


def last_of_story() -> list[str]:
    return ["seven_home"]


def quests(coin_for) -> list[dict]:
    return made(Q, STORY_GEAR, coin_for)


if __name__ == "__main__":
    listed(Q)
