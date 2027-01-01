"""Phase 79: the lessons of each class: three quests that teach what sets it apart, (Phase 81) two more for what it learns
after level 20, and (Phase 83) two for what it learns after level 35, given by whoever teaches the class in any city (the trainers; for those who learn no spells, the teachers below). Data only: tools/gen_quests.py makes the quests and
the teachers. `python3 tools/class_lessons.py` lists them.

A step is ("learn", spell), ("use", ability, times), ("feat", feat, times) or ("hire",): server/src/game/quests.hpp says what
each feat is, and server/src/game/zone_lessons.cpp sees whether it was brought off. {name} in a text is the key of that action."""
from __future__ import annotations

from middle_quests import FEATS as COMPANY_FEATS

LAST = 25  # nobody above it is sent back to school
HIGHER_LAST = 40  # ... nor to the second one
HIGHEST_LAST = 58  # ... nor (Phase 83) to the third

# (npc id, name, class, city, x, z, yaw, faction, greeting): the classes with no trainer.
TEACHERS = [
    ("teach_warrior_emberhold", "Weaponmaster Joss Harrow", "warrior", "emberhold", 16.0, 26.0, 1.5708, "emberhold_watch",
     "Anybody can swing. I teach people to be hit, on purpose, instead of somebody else."),
    ("teach_warrior_thornwood", "Shieldwarden Brannic Thorne", "warrior", "thornwood", 18.5, 14.0, 1.5708, "thornwood_wardens",
     "The tree that stands in the wind shelters all the others. Stand here a while."),
    ("teach_warrior_cragmouth", "Shieldbreaker Olda Ironbrow", "warrior", "cragmouth", -17.5, 12.0, -1.5708, "cragmouth_guard",
     "Feet apart. Chin down. Now let them come to you, and only to you."),
    ("teach_rogue_emberhold", "Nimble Tess Arkwright", "rogue", "emberhold", -16.0, 26.0, -1.5708, "emberhold_watch",
     "You saw me? Then I let you. Purse on the other side, love, that one is too easy."),
    ("teach_rogue_thornwood", "Quiet Fen", "rogue", "thornwood", -15.0, 21.0, -1.5708, "thornwood_wardens",
     "Shh. There. Did you hear it? No. That was me, walking round you twice."),
    ("teach_rogue_cragmouth", "Soot Wickett", "rogue", "cragmouth", 16.0, 25.0, 1.5708, "cragmouth_guard",
     "Never been in your pockets. Never been in anybody's pockets. What can I do for you?"),
    ("teach_monk_emberhold", "Master Ren Stillwater", "monk", "emberhold", 18.0, 33.0, 1.5708, "emberhold_watch",
     "Your hands are full of the wish to hold something. Put it down. There. Now we can begin."),
]

HIRE = "Companions are hired near each city's waystone. The first costs nothing, and one stays two hours. If you have one with you already, this is done."
SCROLL = "Your teacher sells the scroll. Right-click it in your pack ({inventory}) to scribe it, then open your spells ({spellbook}) and put it in a gem."
WORTH = " Only creatures worth your trouble count: green or harder."
# feat -> (the journal's line, how it is done)
FEATS = {
    "guard": ("Draw a creature off somebody else", "Let your companion take the fight: strike once, then stop ({auto_attack}). When the creature turns on them, use your taunt to turn it back to you." + WORTH),
    "hold_two": ("Have two creatures after you at once", "Strike or taunt one, then another near it, and stand your ground while both are at you. Go in with full health." + WORTH),
    "shed": ("Make a creature leave you for somebody else", "Fight beside your companion. When the creature is after you, use Evade: once they have hurt it enough, it turns to them." + WORTH),
    "pull": ("Begin a fight from afar", "Stand well back, at least a dozen paces, from a creature that has not noticed you, and begin with something that reaches it." + WORTH),
    "caught": ("Defeat a creature while it is held or slowed", "Root or slow it so that it cannot reach you, step back, and finish it from there. If the hold breaks, cast it again." + WORTH),
    "two_ills": ("Have two of your ills on one creature", "Cast one spell that harms over time, and then the other while the first still works." + WORTH),
    "unseen": ("Stand by a dangerous creature unseen", "Hide first, then sneak, and walk up close to a creature that attacks on sight. Do not touch it." + WORTH),
    "bare_win": ("Win a fight with bare hands", "Take whatever is in your main hand off ({inventory}) and fight with your fists." + WORTH),
    "untouched": ("Win a fight without being hurt", "Hold it, slow it or let a companion keep it busy, and strike from where it cannot reach you. One scratch, and it does not count." + WORTH),
    "pet_win": ("Let your servant take the blows, and win", "Send your servant in first and wait until the creature fights it. Then help from afar. If you are hurt, it does not count." + WORTH),
    "mend": ("Heal somebody else who is hurt", "Click your companion, or anybody else who is hurt, and cast a healing spell on them."),
    "ward_other": ("Put a lasting blessing on somebody else", "Click your servant, your companion or another player, and cast it on them instead of yourself."),
    "twist": ("Keep two songs going at once", "A song lingers a while after you stop. Sing one, then change to another that helps you before the first has faded."),
    "three_songs": ("Keep three songs going at once", "Sing one after another, each for a moment, and come back to the first before it fades."),
    "slept": ("Let a creature sleep until it wakes by itself", "Put it to sleep, then stop ({auto_attack}) and do not touch it: any harm wakes it. Be ready for when it does." + WORTH),
    "asleep_win": ("Win a fight while another creature sleeps", "Find two together. Put one to sleep, fight the other, and cast the sleep again before it runs out." + WORTH),
    # Phase 81
    "hold_three": ("Have three creatures after you at once", "Pick a camp, strike or taunt them one after another, and stand your ground while all three are at you. Go in with full health." + WORTH),
    "three_ills": ("Have three of your ills on one creature", "A sickness, a poison and a slow drain do not get in each other's way. Cast all three before the first has run out." + WORTH),
    "two_asleep": ("Have two creatures asleep at once", "Put one to sleep, then click another and put that one to sleep before the first wakes. Touch neither." + WORTH),
    "fled": ("Defeat a creature while it flees from you in fear", "Wear it down first. Then frighten it, and finish it while it runs. Mind what else it may run into." + WORTH),
    "many_struck": ("Catch three creatures with one spell", "Let them gather round you, or round whoever stands in front, and cast it when three are close together." + WORTH),
    "brink": ("Heal somebody who is all but dead", "Somebody else, with less than 30% of their health left. Keep your quickest healing ready, and your hand steady."),
    # Phase 83
    "three_asleep": ("Have three creatures asleep at once", "Walk into the midst of a camp and put up the lights: whatever is within a dozen paces sleeps. If one is left out, put it to sleep by itself before the others wake." + WORTH),
    "bested": ("Slay a creature two levels above you, or more", "Consider it first ({consider}): it must be better than you by two levels at the least (from level 58 on, one of level 59 will do). Go in rested, or with company, and use all that you have."),
    "three_down": ("Slay three creatures within a minute and a half", "Find three that stand near one another, rest, and take them one straight after the other." + WORTH),
    "wearied": ("Defeat a creature while its blows are slowed", "Slow its blows with what you have learned for that, and finish it before that wears off. If it does, do it again." + WORTH),
    "front": COMPANY_FEATS["front"], "behind": COMPANY_FEATS["behind"], "kept_up": COMPANY_FEATS["kept_up"],
    "feigned": ("Fool what is after you by playing dead", "Get into a fight, then use it and lie still. When the creatures have gone, get up. It can fail: go in with full health." + WORTH),
}

# class -> its three lessons: (key, level, name, steps, offer, accepted, progress, complete)
LESSONS = {
    "warrior": [
        ("eyes", 3, "Look at Me", [("use", "iron_challenge", 3), ("use", "shoulder_check", 3)],
         "The thing with the teeth is going to bite somebody. Your whole trade is seeing to it that it is you. It starts with being the most annoying one there. Shout at it. Shove it.",
         "The straw men will do to begin with. They have heard worse.", "Louder. And put your shoulder into it.",
         "There. I nearly hit you myself. That is how it should feel from the front."),
        ("between", 6, "Stand Between", [("hire",), ("feat", "guard", 2)],
         "Now with company, because a shield with nobody behind it is a plate. Take somebody with you. Let the beast go for them, and then take it back.",
         "They will not thank you. They will just still be there afterwards.", "When it looks at your friend, that is your moment. Not before.",
         "Your friend is breathing and you are bleeding. A good day's work, for one of us."),
        ("wall", 9, "The Wall Has Two Sides", [("use", "pommel_crack", 2), ("feat", "hold_two", 1), ("use", "second_wind", 1)],
         "One is a fight. Two is the job. Take a second one on before the first is down, crack one of them on the skull, and when your arms go, find your second wind.",
         "Pick two small ones. Pride mends slower than ribs.", "Two. At once. At you.",
         "I have nothing more to show you that the road will not show you better. Stand in front. That is all there ever was to it."),
    ],
    "paladin": [
        ("shield", 4, "What the Shield Is For", [("use", "vow_of_challenge", 2), ("use", "shield_rebuke", 2)],
         "Before the light, the shield. You vow aloud that the blow is yours to take, and then you see to it that fewer of them land. Say the vow. Use the edge.",
         "The straw will take no offence.", "The vow first. Then the rebuke. In that order it is a duty; in the other it is a brawl.",
         "You have a fair voice for it. And a heavy arm, which helps people to listen."),
        ("between", 6, "Between Harm and Another", [("hire",), ("feat", "guard", 2)],
         "Faith that has nobody behind it is only armour. Go out with somebody. When harm turns to them, call it back to yourself.",
         "Go. Somebody will need it.", "Let it turn on them first. I know. That is the hard part.",
         "You stood where you said you would. There is not much more to a paladin than that."),
        ("hands", 9, "The Laying On of Light", [("learn", "lay_light"), ("hire",), ("feat", "mend", 2)],
         "You can hold a door. Now learn to mend who stands behind it. This is the first light that will come when you call. It is meant for others; it will do for you as well.",
         "Learn it, keep it ready, and look round when you fight.", "Somebody who is hurt. Somebody other than you.",
         "Shield, vow and light. You have all three now. The rest is years."),
    ],
    "shadow_knight": [
        ("hate", 4, "Make It Hate You", [("use", "dread_challenge", 2), ("use", "cruel_bash", 2)],
         "They will tell you a knight is loved. Nonsense. A knight is hated, at close quarters, by the right things. Give it a reason.",
         "Begin with the straw. It has no feelings, which is a pity.", "Is it hating you yet? Try harder.",
         "Good. If something were watching you now, it would think of nothing else."),
        ("mine", 6, "It Is Mine", [("hire",), ("feat", "guard", 2)],
         "Bring somebody weaker than yourself. When the beast chooses them, take it back. Not from kindness. It is yours, and nobody else may have it.",
         "Go and be selfish.", "Let it choose wrongly. Then correct it.",
         "They think you did it for them. Let them. It costs nothing."),
        ("debt", 9, "What They Owe You", [("learn", "siphon_life"), ("use", "siphon_life", 3)],
         "Everything that strikes you takes something. Here is how to send for it. Life runs, like water, and this makes it run to you.",
         "Learn it and use it when you are hurt. It is wasted on the well.", "Three times. Paid in full.",
         "Now you are a hard thing to kill, and an unpleasant one to try it on. My work is done."),
    ],
    "ranger": [
        ("ground", 3, "Read the Ground", [("use", "trail_sense", 1), ("use", "hunters_mark", 2), ("use", "quick_shot", 3)],
         "Eyes first, then the bow. The ground will tell you what is near, the mark will tell your arrow where to go. Try all three, and see how they follow from each other.",
         "Slowly. Nothing is leaving.", "Trail, mark, arrow. Say it as you walk.",
         "You looked before you loosed. I have had pupils for ten years who still do not."),
        ("afar", 6, "The First Arrow", [("feat", "pull", 3)],
         "A fight begins where you choose, or where it does. Choose. One creature, from as far as the bow carries, with open ground behind you. Then the next one. Never the whole camp.",
         "Check your quiver before you go.", "Farther back. If you can see its eyes, so can it.",
         "One at a time, and each of them surprised. That is half of the wood's whole law."),
        ("vines", 9, "Let the Wood Hold It", [("learn", "grasping_vines"), ("feat", "caught", 2)],
         "The wood will help you, if you ask it properly. Vines for its feet, and then every step it takes towards you costs it an arrow.",
         "Vines, step back, shoot. Step back again.", "It should die tired, and a little way off.",
         "Trail, bow and vine. Go and get lost somewhere. You will know the way back now."),
    ],
    "bard": [
        ("two", 4, "Two Tunes, One Mouth", [("learn", "anthem_of_swiftblades"), ("feat", "twist", 1)],
         "Here is the secret of the craft, and do not tell the lutenists. A song hangs in the air after you have stopped. So: stop, and start another. Now there are two, and only one of you.",
         "The Hymn, then the Anthem. Then the Hymn again before it is gone.", "Do not wait for the end. There is no end. That is the trick.",
         "Did you hear it? For a moment you were a quartet. Well. A duet."),
        ("road", 6, "A Song for Sore Feet", [("learn", "ballad_of_the_road"), ("use", "ballad_of_the_road", 1), ("feat", "three_songs", 1)],
         "Nobody ever thanked a bard for a battle, but they will carry you on their shoulders for a shorter road. Learn the Ballad. And then, because you are good, three at once.",
         "Hymn, Anthem, Ballad. Round and round, like children.", "Three. Quicker with the changes.",
         "Three! I had a master who could do four, but he was unbearable at dinner."),
        ("lull", 9, "Lullaby", [("learn", "lullaby_of_stillness"), ("feat", "asleep_win", 1)],
         "Now the quiet one. Sing it to a thing with claws and it lies down like a kitten, as long as you keep singing and nobody treads on it. So sing to one, and settle the other with your blade.",
         "Your singing holds the one; your hand is free for the other.", "One asleep, one not. Hit the one that is not.",
         "You put half a fight to bed. That is what we are for, whatever they say about the hats."),
    ],
    "rogue": [
        ("unseen", 3, "Not There", [("use", "shadow_stride", 1), ("use", "melt_away", 1), ("feat", "unseen", 1)],
         "Lesson one: nobody hits what nobody sees. Walk soft, melt away, and go and stand beside something that would eat you. Then come back. That last part is on the exam.",
         "And do not poke it. They all want to poke it.", "Hide first, then walk. If it looks at you, it saw you. Run.",
         "Well? What did its breath smell like? Then you were close enough."),
        ("shed", 8, "Somebody Else's Problem", [("hire",), ("feat", "shed", 1)],
         "Lesson two. You hit hard, so things get cross with you. The answer is to be suddenly much less interesting than the large person next to you. So bring a large person.",
         "Make it cross, then slip off. It is like leaving an inn without paying.", "Let your friend get some blows in first, or it will have nobody else to blame.",
         "And your friend never noticed? Lovely. Buy them a drink. A small one."),
        ("soft", 10, "The Soft Side", [("hire",), ("use", "backstab", 3)],
         "Last one. Everything has a side it is not looking from. While it is busy with your friend, walk round, take your time, and put it in where the armour stops.",
         "Behind. Not beside. Behind.", "If it is looking at you, you are on the wrong side of it.",
         "Unseen, unblamed and round the back. There is nothing more to learn but locks, and those you learn alone."),
    ],
    "monk": [
        ("empty", 3, "Empty Hands", [("use", "spinning_heel", 2), ("use", "inner_mend", 1), ("feat", "bare_win", 2)],
         "They will offer you swords. Thank them. The hand that holds nothing can become anything: a hammer, a door, a bandage. Show the heel. Mend yourself with a breath. Then win with what you were born with.",
         "Begin when you have stopped being in a hurry.", "Is there something in your hand? Then that is what is in your way.",
         "Nothing in your hands, and still you came back with something. Good."),
        ("crane", 9, "The Crane and the Leopard", [("use", "crane_strike", 2), ("use", "leopard_claw", 2), ("feat", "hold_two", 1)],
         "The crane waits. The leopard does not. A monk is both, and between two enemies there is room for a great deal of stillness. Go and stand in it.",
         "Do not hurry the crane. Do not hold the leopard back.", "Two before you, and you between them. Breathe.",
         "You were struck fewer times than you should have been. Soon it will be fewer still."),
        ("leaves", 17, "Fall Like a Leaf", [("feat", "feigned", 1)],
         "This is the last thing I have, and people laugh at it. When you can do no more, fall. Be a leaf. Nothing fights a leaf. And when they have turned away, you may get up and choose which of them to meet again.",
         "Fall as if you meant it.", "You are lying there like a man who is waiting. Lie there like one who is not.",
         "The strong stand. The wise lie down in time. Now you are allowed to do both."),
    ],
    "cleric": [
        ("prayers", 3, "Three Small Prayers", [("use", "blessed_ward", 1), ("use", "holy_rebuke", 2), ("use", "minor_mending", 2)],
         "Before great prayers, small ones, said well. A ward, so that less gets through. A rebuke, for what tries. A mending, for what got through all the same. Say each until it does not stumble.",
         "Ward, rebuke, mend.", "Take a breath between them. Heaven is not deaf.",
         "Clear and unhurried. You would be surprised how rare that is, with teeth in the room."),
        ("others", 6, "Hands Not Your Own", [("learn", "mending_light"), ("hire",), ("feat", "mend", 3), ("feat", "ward_other", 1)],
         "Any creature will tend itself. You are for the others. Go out with somebody, watch them and not the monster, and see that they come home with what they left with.",
         "Watch the friend. Somebody else will watch the beast.", "Click on them, then cast. It is the first thing everybody forgets.",
         "They walked back on their own legs. Most of them never know what that took. You will."),
        ("word", 9, "The Halting Word", [("learn", "halting_word"), ("use", "halting_word", 2), ("learn", "soothing_glow"), ("use", "soothing_glow", 1)],
         "There will come a moment with nobody left to stand before you. For that there is a word that stops a thing where it is, just long enough. And a glow that goes on mending while your hands are busy.",
         "Say it as if you expected to be obeyed.", "The word, and then the glow. The glow works while you do something else.",
         "Ward, mend, halt. You have the whole of it, in small. It only grows from here."),
    ],
    "druid": [
        ("roots", 4, "Roots First", [("learn", "tangle_roots"), ("feat", "caught", 1)],
         "Teeth are no use to a thing that cannot walk. Ask the roots, and they will hold it. Then step back, out of its reach, and let the sun do the rest.",
         "Roots, step back, spark.", "If it is close enough to bite, you forgot to step back.",
         "You see? The ground was on your side all along. It only wanted asking."),
        ("rain", 6, "Rain on Dry Ground", [("learn", "spring_rain"), ("hire",), ("feat", "mend", 2)],
         "Not all healing is a hand on a wound. Some of it is weather. Call the rain down on a friend and go on with your work, and they will be better by the time you look round.",
         "Bring somebody to rain on.", "Click on them first, or you will only water yourself.",
         "They grumbled about the wet, I suppose. They do. They also lived."),
        ("thorns", 9, "Thorns and Mire", [("learn", "thornskin"), ("feat", "ward_other", 1), ("learn", "mire_grasp"), ("feat", "caught", 2)],
         "The bramble does not chase anybody, and nobody bothers a bramble twice. Thorns for whoever stands before you. Mire for whatever comes at you. Then it is only walking.",
         "Thorns on a friend or a hireling. Mire on the rest.", "Mire, walk, sting. Mire, walk, sting.",
         "Root, rain, thorn and mire. Go and be weather."),
    ],
    "shaman": [
        ("patient", 3, "Sickness Is Patient", [("learn", "bitter_sickness"), ("use", "bitter_sickness", 2)],
         "The young ones want lightning. The spirits I would show you do not flash. They sit down inside a thing and wait. Send one in, and then do nothing, and see how much gets done.",
         "Send it first. Frost after.", "Do not stare at it. It works better when nobody is looking.",
         "And while it worked, your mana came back. The old spirits are thrifty."),
        ("slow", 6, "Make It Weary", [("learn", "weary_spirit"), ("hire",), ("use", "weary_spirit", 2), ("feat", "mend", 2)],
         "Here is a thing the healers will not tell you: the best wound is the one that never came. Make it weary, and it strikes three times where it would have struck four. Then what is left to heal, you heal.",
         "Weary it early. A fight half over is a fight half paid for.", "Slow the beast, mend the friend.",
         "Your friend thinks they fought well today. Say nothing. They will find it out when you are not there."),
        ("sorrows", 9, "Two Sorrows", [("learn", "serpent_venom"), ("feat", "two_ills", 2)],
         "The sickness and the serpent do not quarrel. They have different doors into the house. Put both in, and there is nothing for you to do but keep out of the way.",
         "One, and then the other, before the first is done.", "Both at once. Neither minds.",
         "Slow it, sicken it, poison it, and keep your friends on their feet. Somebody will make a song about the one with the sword. Let them."),
    ],
    "wizard": [
        ("distance", 3, "The Virtue of Distance", [("learn", "attune_the_weave"), ("use", "attune_the_weave", 1), ("feat", "pull", 2)],
         "You are made of cloth and opinions. Therefore: distance. First attune yourself, so that your power comes back sooner. Then begin every argument from the far side of a field.",
         "The far side. Of a field.", "Farther. If it can hear you clear your throat, you are too near.",
         "Two arguments won before the other party had arrived. Exemplary."),
        ("nailed", 6, "Nailed to the Spot", [("learn", "binding_frost"), ("use", "binding_frost", 1), ("feat", "caught", 2)],
         "Sooner or later something will cross the field. When it does, freeze its feet to the ground, walk away, turn round, and resume your remarks.",
         "Bind, walk, turn, burn.", "Walk away first. Everybody casts first. Everybody gets bitten.",
         "It was held, and you were elsewhere. That is very nearly the whole of wizardry."),
        ("clean", 9, "Without a Scratch", [("learn", "flame_lash"), ("use", "flame_lash", 2), ("feat", "untouched", 2)],
         "The examination. Something worth your trouble, brought down, and not a thread of your robe out of place. Ice for its feet, fire for the rest. I do not care how long you take over the preparations.",
         "I shall inspect the robe.", "Is that a tear? Again, then.",
         "Immaculate. I have colleagues with forty years and one eyebrow. Do keep yours."),
    ],
    "magician": [
        ("front", 3, "Somebody to Stand in Front", [("use", "call_ember_servant", 1), ("feat", "pet_win", 2)],
         "Never do yourself what can be called up out of the fire to do it for you. Call your servant. Send it in first. Then, and only then, help.",
         "Servant first. You second. A long way second.", "It got to you? Then you began before your servant did.",
         "Not a mark on you, and it does not even want wages. Marvellous arrangement."),
        ("tide", 5, "A Coat for Your Servant", [("learn", "call_tide_servant"), ("use", "call_tide_servant", 1), ("learn", "burning_mantle"), ("feat", "ward_other", 1)],
         "Fire is keen, but the tide is steadier. Learn to call it as well; no servant suits every errand. And dress it properly. A mantle of flame, so that whatever strikes it is sorry.",
         "Send the old one away first. You can have only one.", "Click on your servant, then cast the mantle.",
         "Water wearing fire. The academies say it cannot be done. The academies have never had to walk home."),
        ("stone", 9, "Stone Does Not Flinch", [("learn", "call_stone_servant"), ("use", "call_stone_servant", 1), ("feat", "pet_win", 3)],
         "And now the one you will lean on. Stone is slow, and dull at table, and it will stand in front of you until it is gravel. Try it on something that hits hard.",
         "Give it a moment to get hold of the creature. Then begin.", "Let the stone do the bleeding. It is no good at it, which is the point.",
         "Fire, tide and stone. You know which to call, and when to stay behind it. The rest is only larger."),
    ],
    "necromancer": [
        ("first", 3, "The First of the Dead", [("learn", "raise_bone_thrall"), ("use", "raise_bone_thrall", 1), ("feat", "pet_win", 1)],
         "You will be told it is wicked. It is housekeeping. Nobody was using them. Raise one, be civil to it, and let it walk ahead.",
         "Speak clearly. They are not deaf, only distant.", "It goes first. It has less to lose.",
         "It stood where you would have stood. Whatever anybody calls that, I call it sense."),
        ("rot", 6, "Two Ways to Rot", [("learn", "venom_mist"), ("feat", "two_ills", 2)],
         "The hasty throw fire. We plant. A blight, and then the mist while the blight still grows. Then fold your hands and let time, which is on our side, do as it always does.",
         "Blight, then mist. Then patience.", "Both in the same creature. One garden, two seeds.",
         "It was dead when you walked away. It simply had not heard yet."),
        ("while", 15, "Dead, for a While", [("learn", "deathly_stillness"), ("feat", "feigned", 1)],
         "This is the one the others envy. You will go down among them, only to the threshold, and lie so still that whatever hunts you loses interest. And then come back. Do remember to come back.",
         "Hold the breath. Leave the door open.", "You twitched. The dead do not.",
         "Pale, cold, and entirely well. You are one of us now. We meet on alternate evenings."),
    ],
    "enchanter": [
        ("sleep", 3, "Let It Sleep", [("use", "soothing_trance", 2), ("feat", "slept", 1)],
         "Force is for people with no imagination. Look at it, and let it dream. Then comes the difficult part, which is to leave it alone. One touch, and it wakes, and it is not pleased.",
         "Hands behind your back, if it helps.", "Did you touch it? You touched it.",
         "It slept, and you stood there and let it. You have no idea how few can manage the second half."),
        ("one", 8, "Two Is One", [("learn", "mind_lull"), ("feat", "asleep_win", 1)],
         "Now arithmetic. Two creatures are after you. One is asleep. How many are after you? Exactly. Keep that sum true until it is one, and then let the other wake, and do it again.",
         "Take a companion for the arithmetic, if you like. Tell them not to touch the sleeper.", "The deeper sleep on one. Everything else on the other. Renew before it stirs.",
         "One and one is one. Every group you ever walk with will live by that sum, and not one of them will check it."),
        ("borrowed", 12, "Borrowed Hands", [("learn", "coax_will"), ("use", "coax_will", 1), ("feat", "pet_win", 1)],
         "The last lesson is a matter of taste. Why send it to sleep, when it could be holding your coat? Coax it. Let it fight the next one for you. And be somewhere else when it remembers itself.",
         "Keep a sleep ready for when the spell breaks. It will break.", "Your friend for a minute and a half. Use the minute.",
         "Did you say thank you, when you let it go? No? One should. It is only manners."),
    ],
}


# Phase 81: the second school. class -> its two lessons, as above.
HIGHER = {
    "warrior": [
        ("room", 24, "The Whole Room", [("use", "provoking_roar", 2), ("feat", "hold_three", 1)],
         "You came back. They mostly do, about now, with more dents. So: one was a fight, and two was the job. Three is a room. There is a roar that goes to all of them at once. It is not a pretty noise. Let us hear it, with something in front of you that minds.",
         "Your back to a wall, if there is one. If there is none, be one.", "All three. If one of them is looking at somebody else, you are a decoration.",
         "The whole room, and every eye in it on you. My own teacher used to call that 'good manners'."),
        ("anger", 30, "Anger, Put By", [("hire",), ("use", "bulwark_stance", 1), ("use", "goading_strike", 3), ("use", "battle_fury", 1), ("feat", "front", 2)],
         "The young ones are angry from the first blow, and by the tenth they are empty. Save it. First the stance, and let it break its teeth on you. Goad it, so that it stays. And then, when it is tired and you are not, spend everything.",
         "Stance, goad, wait. Then fury.", "You spent it too soon. I could hear it from here.",
         "That is all of it. There is no third school. After this you teach, or you fall over, and I would like it to be the first."),
    ],
    "paladin": [
        ("door", 23, "At the Last Door", [("learn", "devout_mending"), ("hire",), ("feat", "brink", 1)],
         "There is a moment when somebody is nearly gone. Everybody knows it, and everybody stands still. You may not. Here is a stronger prayer. Learn it until you could say it upside down, because you will have to say it while something is hitting you.",
         "Do not look at the wound. Look at them.", "It has to be close. I am sorry. That is what it is for.",
         "They will remember your face at that moment for the rest of their life. It should be a calm one. Was it? Then you have learned it."),
        ("oath", 29, "An Oath Is a Kind of Armour", [("learn", "oath_of_iron"), ("feat", "ward_other", 1), ("learn", "sanctified_flame"), ("use", "sanctified_flame", 3)],
         "People think that an oath weighs on you. It bears weight. Swear this one over somebody else and see how they straighten. And then the flame, which is for those who made you need an oath at all.",
         "The oath for a friend. The flame for the rest.", "Over somebody else. Over yourself it is only talking.",
         "Shield, oath, flame, and a hand for whoever is falling. I have nothing to add, and I have tried."),
    ],
    "shadow_knight": [
        ("table", 25, "The Long Table", [("learn", "vampiric_touch"), ("use", "vampiric_touch", 3), ("use", "dark_aegis", 1), ("feat", "hold_three", 1)],
         "One debtor is poor living. Invite several. They sit down round you, they strike you, and each of them pays for it at once, in the only coin that is any good. The aegis is for while you eat.",
         "Do not rise until they have all been served.", "Three guests, at the least. It is hardly a dinner otherwise.",
         "You look well. They do not. That is what is called a successful evening."),
        ("run", 34, "Let It Run", [("learn", "visage_of_doom"), ("feat", "fled", 2)],
         "And here is my last courtesy. You can take off your face, and let them see what is behind it. They run. Everything runs. And while it runs, it does not guard its back, and you are not in any hurry.",
         "Wound it first. Fear is quick, and it wears off.", "It got away? Then you showed it too early. A good fright is a last course.",
         "It died looking over its shoulder. I shall not teach you any more. I should begin to look over mine."),
    ],
    "ranger": [
        ("oak", 21, "Nobody Argues with an Oak", [("learn", "binding_roots"), ("feat", "untouched", 2)],
         "The vines were a favour. The roots are a law. What they hold, stays, and it stands there and is cross with you from thirty paces. So there is no more excuse for coming home with scratches. Two of them, without one.",
         "Roots, then walk, then shoot. You know all this. Now be neat.", "I see blood on your sleeve. Whose? ...Again, please.",
         "Clean hands, straight arrows. The deer would not have known that you were there."),
        ("hunt", 30, "The Long Hunt", [("learn", "hunters_eye"), ("use", "hunters_eye", 1), ("learn", "ensnaring_thorns"), ("feat", "caught", 3)],
         "Some things are too big to stop. You do not stop them. You make each step cost them something, and you see to it that there are a great many steps. The eye, for where to hit. The thorns, for the feet. And then patience, which I cannot sell you as a scroll.",
         "Slow it, circle, shoot. Never in a straight line.", "It should be tired before it is hurt.",
         "Long hunts are quiet. Yours was. There is no more forest here that you have not read. Go and find some more."),
    ],
    "bard": [
        ("hearth", 24, "Songs for the Living", [("learn", "hymn_of_the_hearth"), ("learn", "chord_of_warding"), ("feat", "three_songs", 2)],
         "I will tell you what the others in your group think that you do. They think that you hum. And they have noticed that when you hum they stop bleeding, and fire does not burn them so much, and they have not put the two together. Never tell them. Add two new songs, and keep three in the air. Hum louder.",
         "The Hearth, the Warding, and whichever one makes them walk faster.", "Three, and then do it again, so that I know it was not an accident.",
         "Lovely. I have a scar that stopped itching. Do you know, I think that you did that."),
        ("cinders", 33, "A Song with a Temper", [("learn", "canticle_of_cinders"), ("feat", "many_struck", 2)],
         "We are pleasant people. We are pleasant until the third verse. This is the third verse. Everything near you that does not like music will find that it is on fire. It works best on a crowd, as all of our work does.",
         "Three of them, close by, and sing to the back row.", "Only two? That is not an audience, that is a rehearsal.",
         "They were on their feet at the end. Briefly. There is nothing left to teach you but modesty, and I never learned that one."),
    ],
    "rogue": [
        ("snake", 25, "What the Snake Knows", [("hire",), ("use", "viper_strike", 2), ("use", "deep_stab", 2), ("feat", "behind", 2)],
         "A snake does not have an argument with you. It bites, once, in the right place, and then it goes and lies in the sun. Something for the blade, then, and somebody big to stand in front. In, bite, and be elsewhere, while it is still explaining things to your friend.",
         "Let your friend say hello first.", "It turned round? Then it was a fight, love. We do not do fights.",
         "It never knew who. That is as good as this work gets, and there is nobody that you can tell."),
        ("slow", 33, "A Slow Knife", [("hire",), ("use", "blind_dust", 2), ("use", "crippling_poison", 2), ("feat", "shed", 1)],
         "Everybody learns to be quick. Quick is easy: be frightened. Try it the other way about. Make them slow. Dust in the eyes, something nasty on the edge, and then the whole world goes at walking pace, except for you. And if it does look at you, you know the way out by now.",
         "Dust, poison, and a friend to be cross with.", "It is still faster than you. Fix one of the two.",
         "I looked for you just now, and you were behind me. For about a minute, I think? That is it. Lesson over. Give me back my ring."),
    ],
    "monk": [
        ("wheel", 24, "The Wheel Turns", [("use", "whirlwind_strike", 2), ("use", "dragon_breath", 2), ("feat", "bare_win", 3)],
         "When you first came, your hands were full. Then they were empty. Now I will tell you that there was never a hand. There is a wheel, and it turns. Whoever stands where it is going to be has made a mistake, but not one that concerns the wheel.",
         "Do not strike. Turn.", "You are aiming. A wheel does not aim.",
         "I did not see the blow. I saw it before, and after. Good."),
        ("mountain", 33, "Be the Mountain", [("use", "stone_stance", 1), ("use", "iron_body", 1), ("feat", "hold_three", 1)],
         "A leaf falls, and that is wisdom. But sometimes there is somebody asleep behind the leaf. Then you may not fall. Then be a mountain. It has no plan. It is merely still there afterwards. Three storms, all at once, should be enough to see.",
         "Stone first. Then iron. Then nothing at all.", "The mountain does not hit back at once. It has time.",
         "Three storms, and here you are, looking a little bored. I came to teach you, and I find that I am leaning on you. Go on, now."),
    ],
    "cleric": [
        ("edge", 22, "The Edge of the Bed", [("learn", "greater_restoration"), ("learn", "hallowed_bulwark"), ("feat", "ward_other", 1), ("hire",), ("feat", "brink", 2)],
         "I have sat on the edge of a good many beds. You learn that there is a line, and on this side of it a great deal can be done, right up to the last inch. Here is a prayer for the last inch. And one to put on people beforehand, so that they come to it less often.",
         "The ward before. The great prayer when it is nearly too late.", "Nearly too late. Not quite. You will learn to feel the inch.",
         "Your hands shook after, not during. That is the right way round. Mine still do."),
        ("aura", 28, "While You Look Elsewhere", [("learn", "mending_aura"), ("use", "mending_aura", 2), ("learn", "stilling_light"), ("use", "stilling_light", 2), ("feat", "kept_up", 2)],
         "The worst mistake of a good healer is to do one thing at a time. There is an aura that goes on when you have turned away, and a light that makes a creature stand still. Put the one on your friend and the other on what is troubling them, and then see how many hands you have.",
         "Aura early. Light when it goes wrong.", "You are waiting for the wound. Be there before it.",
         "You were looking in quite another direction, and nobody died. That is mastery. It is a pity that it looks like nothing at all."),
    ],
    "druid": [
        ("briar", 26, "The Briar and the Heartwood", [("learn", "briarskin"), ("feat", "ward_other", 1), ("learn", "heartwood_mend"), ("hire",), ("feat", "brink", 1)],
         "A hedge does two things. It keeps the goat out, and it keeps the wren in. Put the briar on your friend, and let the goats find out. And if one gets through all the same, here is the Heartwood's own mending. It is slow in a tree. It will be quick enough in you.",
         "Briar before. Heartwood after, and not a moment later than it must be.", "Wait for it. A tree mends the branch that is breaking, not the one that creaks.",
         "They are full of thorns and quite well. So is every good garden."),
        ("noon", 33, "Noon", [("learn", "strangling_vines"), ("learn", "sunstrike"), ("feat", "untouched", 2)],
         "You have been rain, and mud, and bramble. I have saved the other one. At noon there is no shade, and nothing to be said. Hold it where it stands, and then stand still yourself, and call down the whole of the noon on one small place.",
         "Vines, distance, noon. In that order, please.", "It touched you? Then it was only about eleven o'clock.",
         "The grass will grow back greener there, and in a year nobody will know. That is how we do it. Go out. The seasons are waiting for you, and they do not like to."),
    ],
    "shaman": [
        ("three", 26, "The Spirits Are Not in a Hurry", [("learn", "fevered_blood"), ("learn", "spider_venom"), ("feat", "two_ills", 3)],
         "The sickness that I gave you was a child. It has grown up, and it has a friend from under a stone. They would like to meet somebody. Introduce them, three times, and stand well back. They get on so well that it is hard to watch.",
         "The fever, and then the spider. They will do the talking.", "Both in one house, before the first has gone home.",
         "Three houses, all dark. And you have not even sat down, and your mana is back. I always said that patience was the greedier way."),
        ("friend", 30, "Somebody to Walk With", [("learn", "spirit_companion"), ("use", "spirit_companion", 1), ("learn", "wind_of_haste"), ("feat", "ward_other", 1), ("feat", "pet_win", 2)],
         "You have sent spirits for years. You have never asked one to stay. Ask now. It will come on four feet, and it will not want thanking. Put the wind under it, and it will run in front of you, as it did for whoever sat here before me.",
         "Do not give it a name. It has one. It will tell you.", "Let it go first. It has been waiting to.",
         "It likes you. It has bad taste, it liked me too. Well. Now neither of you is alone, and I can shut my eyes a little."),
    ],
    "wizard": [
        ("purse", 26, "The Second Purse", [("learn", "gather_aether"), ("use", "gather_aether", 1), ("learn", "glacial_spear"), ("feat", "caught", 3)],
         "Let us speak of money. You have so much mana, and when it is spent you are a person in a dressing-gown. The wise carry a second purse. Gather, once, when the first is empty. And do not waste it: the spear chills whatever it hits, and a cold thing walks slowly. Let it. You are paid by the step.",
         "Spend, gather, spend. Then stop, for heaven's sake.", "You gathered first? That is not a second purse. That is a purse.",
         "Three, all on foot, all late. Economical. I could not have done it for less."),
        ("halo", 32, "A Small Sun", [("learn", "firestorm_halo"), ("feat", "many_struck", 2)],
         "I told you: distance. I have told you nothing else for years. Forget it, for as long as it takes to say one word. When they are all round you, and one of them is chewing on your sleeve, be a small sun. And then, distance. Immediately.",
         "Three of them, or it is showing off.", "Too few, or too far. It is only as wide as a good-sized parlour.",
         "I notice that you still have eyebrows, and that nothing else in the parlour has. I release you. Do write. Not on my curtains."),
    ],
    "magician": [
        ("temper", 25, "Weather for Your Servant", [("learn", "elemental_fury"), ("learn", "call_flood_servant"), ("use", "call_flood_servant", 1), ("feat", "ward_other", 1), ("feat", "pet_win", 2)],
         "Your servants have grown, and so have you. Time to find out what one is like when it is cross. The flood is an even-tempered creature. So call it, and then put the fury into it, and stand rather farther back than you think.",
         "Click on your servant for the fury. Not on yourself. I did that once.", "The servant fights. You encourage. It is an old arrangement.",
         "You are dry, and everything else is not. I have seen entire faculties fail at that."),
        ("storm", 33, "The Fourth Element", [("learn", "weaken_wards"), ("use", "weaken_wards", 2), ("learn", "call_storm_servant"), ("use", "call_storm_servant", 1), ("feat", "pet_win", 3)],
         "Fire is a temper, water is a mood, and stone is an opinion. Air is none of these. Air has already left. It is the quickest of them, and the hardest to talk to. First take the wards off your quarrel, since that is only polite. Then open your hand, and let go of the storm.",
         "Do not try to hold on to it.", "If you can see it clearly, that is the stone one.",
         "All four, and they come when you call. I shall let you into the secret now: they were never servants. They like you. Do not tell the academies."),
    ],
    "necromancer": [
        ("garden", 25, "Three Seeds", [("learn", "black_venom"), ("learn", "marrow_decay"), ("feat", "three_ills", 2)],
         "Your garden had two beds. There was always a third. A rot for the marrow, a venom for the blood, and the slow drain that you have had since your eighth year, and use for nothing but a cut finger. All three, in one place. And then go and have your supper.",
         "Marrow, venom, drain. They grow at different depths.", "Two is a bouquet. I asked for a garden.",
         "It withered from three sides at once. And you were not even there! I could not be prouder if you were dead."),
        ("dread", 34, "What They Are Afraid Of", [("learn", "dread_of_the_tomb"), ("feat", "fled", 2)],
         "They say that they fear death. They do not. They fear the moment just before, when they see that it knows their name. You may show them that moment. They will run, a long way, and everything that you have planted will run with them.",
         "Plant first. Then say their name.", "It lived? You said the name too early. Let the garden do its work.",
         "Gone, still running. They never do find out that it was only us. Well, colleague. That is the last chair at the table, and it is yours."),
    ],
    "enchanter": [
        ("company", 24, "Good Company", [("learn", "clear_thought"), ("feat", "ward_other", 1), ("learn", "captivate_will"), ("use", "captivate_will", 1), ("feat", "pet_win", 2)],
         "You will find that you are popular. A clear thought, laid on a tired healer, is worth more to a group than any sword, and they will save you a place by the fire for it. And for the evenings when nobody has asked you out, there is the other spell, with which one can always make a friend.",
         "The thought for them. The will for it.", "Choose a strong one. If one must have friends, let them be useful.",
         "Everybody was charmed. I use the word exactly. Do you see how little of this has to do with force?"),
        ("two", 34, "Two Dreams", [("learn", "deep_trance"), ("feat", "two_asleep", 1), ("feat", "asleep_win", 2)],
         "You could always put one of them to bed. But a quarrel comes in threes and fours. So: a deeper sleep, and two sleepers, and you between them like a nurse at night, with your finger on your lips. Then see to whichever one is left awake. It will feel dreadfully outnumbered.",
         "One, and the next, and then back to the first before it stirs.", "Two at once. Listen to them breathe. If you hear one, you have only one.",
         "Hush. ...There. The whole room asleep, and one person awake in it, and that is you. It is a lonely sort of mastery. But the quiet, my dear! The quiet."),
    ],
}


# Phase 83: the third school. class -> its two lessons, as above.
HIGHEST = {
    "warrior": [
        ("edge", 38, "Every Plate Has an Edge", [("use", "sundering_blow", 2), ("use", "skullringer", 2), ("feat", "bested", 2)],
         "I told you that there was no third school. There was not. I have had to think of one, because of you. So: up to now you fought what was your own size. Out there it is bigger than you, and better, and it has armour on. Good. Armour has an edge. Find the edge, and pull.",
         "Sunder it, ring its bell, and then have your argument.", "It has to be better than you. If you are sure of winning, that is not the lesson.",
         "Twice, and both of them were better than you. Were. That is a fine word. I shall write it over the door."),
        ("tall", 43, "Taller Than They Are", [("use", "titans_challenge", 2), ("feat", "hold_three", 2), ("hire",), ("feat", "front", 3)],
         "There is a shout that giants use to each other across a valley. It took me a year to learn it, and I still cannot do it indoors. It says: I am the biggest thing here, and all of you know it. You will notice that it is not true. It does not need to be. They only have to come and see.",
         "From the belly. And look up when you do it.", "They looked at your friend? Then you were only the second biggest thing there.",
         "I heard that from here, and I sat up straight. Go and have your supper. You will find that people leave a space for you. That is not fear. It is only that they know where you will be."),
    ],
    "paladin": [
        ("halt", 38, "Thus Far", [("learn", "holy_halt"), ("use", "holy_halt", 2), ("feat", "bested", 2)],
         "Sooner or later one comes that is stronger than you are. It has never been told no. You will be the first. The word is short. You say it, it stands still, just for a moment, and it is astonished. Everything that you do afterwards, you do in that moment.",
         "One word. Do not explain it.", "Something stronger than you. I would not send you, if I thought that you could not.",
         "'Thus far.' And there it stopped. You know, I think that a good half of all evil has simply never been interrupted."),
        ("lamp", 47, "The Lamp and the Hand", [("learn", "oath_of_the_bastion"), ("feat", "ward_other", 1), ("learn", "dawns_judgment"), ("use", "dawns_judgment", 3), ("hire",), ("feat", "kept_up", 2)],
         "Where you are going, the dead have candles, and a creed, and very good manners. They will tell you that you are the same as they are. You hold a light, and they hold a light. The difference is in the other hand. Theirs is always closed. So: a light, for them. And a hand, for your friends.",
         "Judge the dead. Hold up the living. Do not mix up the two.", "Your friend is still standing, but nobody was holding them. I can tell.",
         "A light and an open hand. If anybody asks you what we are for, show them that. It is quicker than the book, and the book is wrong in places."),
    ],
    "shadow_knight": [
        ("page", 37, "Good Staff", [("learn", "raise_dread_squire"), ("use", "raise_dread_squire", 1), ("learn", "soul_leech"), ("use", "soul_leech", 3), ("feat", "three_down", 1)],
         "I said that I would teach you nothing more. Then I watched you carry your own shield. It cannot go on. A person of your standing has a squire. He was good at it when he was alive, and he has had time to think about it. He will hold the door, while you settle three accounts before the soup is cold.",
         "He does not talk. He does nod. It is best not to ask what at.", "Three, one after another, and briskly. One does not linger over small debts.",
         "Three, and not a drop on the cuffs. And he has polished your helmet. Do you see? One forgets how pleasant it is to be looked after."),
        ("spite", 43, "The Pleasure of Being Struck", [("learn", "shroud_of_spite"), ("use", "shroud_of_spite", 1), ("learn", "sap_strength"), ("use", "sap_strength", 2), ("feat", "bested", 2)],
         "There are those who are stronger than we are. It is vulgar, but there it is. One does not wrestle with such people. One takes their strength away, as one takes a coat at the door. And then one stands there in one's spite, and lets them hit. It hurts them so much more. I find it restful.",
         "The coat first. Then the spite. Then patience.", "Somebody better than you. Do not be vain about it: there are still a few.",
         "It beat itself to death on you. I have seen it a hundred times, and it never stops being charming. I shall now really teach you nothing more. Probably."),
    ],
    "ranger": [
        ("three", 38, "Before the Birds Settle", [("learn", "thorncoat"), ("feat", "ward_other", 1), ("learn", "wildfire_brand"), ("feat", "pull", 2), ("feat", "three_down", 1)],
         "When you shoot, the birds go up. They circle, and they come down again. That is about a minute and a half. I used to think that it was only something pretty to look at. Then I saw that everything else out there waits for it too. Until the birds are down, nothing in the wood knows what has happened. That is how long you have. Three.",
         "Choose all three before you touch the first.", "The birds are down again. Everybody has heard about you by now. Start over.",
         "Three, and there are the birds, coming down. And nobody ever knew. Not even they did."),
        ("leaves", 43, "The Shape of a Leaf", [("learn", "frost_arrow"), ("use", "frost_arrow", 3), ("learn", "cloak_of_leaves"), ("use", "cloak_of_leaves", 1), ("feat", "untouched", 3)],
         "I looked for you for some time this morning. Then you moved your foot. We have to talk about the foot. There is a way of standing among leaves that is so much like a leaf that even the wind makes the mistake. You can walk in it, too, if you are not in a hurry. And when you come out of it, let the cold go first.",
         "Leaves. Then frost. Then leaves again.", "You were seen. It is the foot. It is always the foot.",
         "I have been talking to that bush for a while now. ...You are behind me. Yes. Then I have nothing more to say to you, and I shall say it to the bush."),
    ],
    "bard": [
        ("nobody", 38, "The Song Nobody Hears the End Of", [("learn", "lullaby_of_deep_sleep"), ("learn", "ballad_of_the_gale"), ("feat", "asleep_win", 2)],
         "Here is the sorrow of our trade. The best song that you will ever sing is one that nobody hears the end of. It is a lullaby. If they applaud, you did it wrong. Sing it to the one, and see to the other quietly, and for pity's sake do not take a bow. Oh, and here is one for running, in case somebody does applaud.",
         "Softly. No, softer. That was still a performance.", "It woke up? Then you let it get bored.",
         "I nodded off myself. That is the highest praise I have, and I am sorry to say that I missed the rest."),
        ("dirge", 46, "Slower, and With Feeling", [("learn", "dirge_of_ages"), ("feat", "wearied", 3), ("learn", "melody_of_insight"), ("feat", "three_songs", 2)],
         "Everybody can make a crowd dance. Try to make it tired. This dirge is very old, and it has a great many verses, and by the second one your enemy will be thinking of its knees. Its arms go down. It wonders what it was so angry about. Meanwhile your friends are listening to quite another tune, and they feel marvellous.",
         "The dirge for them. The melody for us. And something of your own for the third.", "It was still quick on its feet. More feeling! Think of rain. On a Sunday.",
         "I aged ten years, and I enjoyed all of them. There. You can hold up a whole hall by its own heartstrings. Do be careful where you put it down."),
    ],
    "rogue": [
        ("dance", 38, "One, Two, Goodnight", [("use", "blade_flurry", 1), ("use", "assassinate", 3), ("hire",), ("feat", "behind", 3)],
         "Back again? I thought that I had taught you to stay out of places. Fine. What I showed you up to now was manners. This is work. There is a way of standing behind somebody where it only takes the one. And there is a way of being so quick about it that they are still counting. I do not teach it to nice people. You will do.",
         "Behind. Then the one. If you need two, you were not behind.", "It saw you, love. I saw it see you.",
         "One, two, goodnight. They will say that it was his heart. In a way, it was."),
        ("smoke", 46, "The Way Out Comes First", [("hire",), ("use", "vanish_in_smoke", 1), ("feat", "shed", 2), ("use", "adder_kiss", 2), ("feat", "three_down", 1)],
         "Do you know why I am still here, and all the clever ones are not? They planned how to get in. I plan how to get out, and I let the getting in look after itself. So: smoke in one hand, and a bit of adder in the other. Three marks, quick as you like, and when they all turn round, there is only smoke, and it smells of nothing.",
         "Know the door. Then the second door.", "You were still there when they turned round? Whatever for?",
         "Three down, and nobody who can say what you look like. I am not sure that I can. Who are you, again? ...That is a joke. Mostly."),
    ],
    "monk": [
        ("nerve", 39, "One Finger", [("use", "pressure_point", 2), ("use", "thunderfist", 1), ("feat", "wearied", 3)],
         "A strong man came to my teacher, and wanted to fight. My teacher touched him on the arm, with one finger. The strong man lifted his arm, and it was heavy. He lifted it again, and it was heavier. After a time he sat down and wept, and then he had some soup. Learn the finger. The soup you can do already.",
         "Not hard. Exactly.", "Its arms are still light. You touched the arm. Touch the wish to lift it.",
         "Three of them, and each was more tired than the last. Now, thunder is also only one finger. But I shall let you find that out."),
        ("sleeve", 48, "The Empty Sleeve", [("use", "palm_of_calm", 2), ("use", "serene_mend", 1), ("feat", "bested", 2), ("feat", "bare_win", 3)],
         "First your hands were full. Then they were empty. Then there was no hand. What is left? A sleeve. Put it on their shoulder. They forget what they were angry about. That is the whole of the art, and all of the kicking was only so that you would have something to do until you were ready to hear it. Now go and find somebody better than you.",
         "Calm them. If they will not be calmed, the kicking is still there.", "Better than you. It gets harder to find, I know. That is no reason to look proud.",
         "They were better than you, and they lost. How? ...You do not know. Good. If you knew, I should have to begin again."),
    ],
    "cleric": [
        ("roof", 39, "A Roof for Other People", [("learn", "bastion_of_light"), ("learn", "shining_resolve"), ("feat", "ward_other", 1), ("learn", "breath_of_life"), ("hire",), ("feat", "kept_up", 3)],
         "People come to us when it rains. It took me far too long to see that we could simply have built a roof. The bastion for the blows, and the resolve for the weather that is not weather. And one more, for the days when the roof fell in all the same. It calls them back. I hope that you never need it. You will.",
         "First the roof. Then the bucket.", "They got wet. Look up sooner.",
         "Dry, all of them, and they have not noticed. They will complain about the food. When people complain about the food, everything is all right."),
        ("light", 46, "Leave a Light On", [("learn", "hold_the_wicked"), ("use", "hold_the_wicked", 2), ("learn", "divine_restoration"), ("learn", "everlight"), ("feat", "brink", 3)],
         "I am not quick any more. So I have learned to leave a light on. It goes on healing them after I have turned away, and when I turn back, they are still there. Learn that. Learn the great prayer as well, for the inch. And if something stands over them and will not go, tell it to hold still. You are allowed to be stern.",
         "The light first. Then you have both hands for the inch.", "Closer to the edge than that. You know the inch by now. Trust it.",
         "Three of them, from the very edge, and you did not even raise your voice. There is an empty chair next to mine. No, not yet. But I shall not let anybody else have it."),
    ],
    "druid": [
        ("monsoon", 37, "It Rains on Everybody", [("learn", "ironbark"), ("feat", "ward_other", 1), ("learn", "monsoon_bloom"), ("hire",), ("feat", "kept_up", 2), ("learn", "plague_of_wasps"), ("use", "plague_of_wasps", 2)],
         "The rain does not ask who has earned it. It comes before anybody is thirsty, and that is the secret of it. So do not wait for the wound. Rain first. And bark, for the ones who will go and stand in front of things. As for the wasps, there are always wasps. It is summer somewhere.",
         "Bark, then rain. The wasps find their own way.", "You waited until the leaves hung down. Rain earlier.",
         "Everything is dripping, and everybody is alive. That is what a good summer sounds like."),
        ("storm", 42, "What the Tall Tree Knows", [("learn", "call_lightning"), ("feat", "many_struck", 2)],
         "Ask the tallest tree in any wood what it knows, and it will tell you: keep your head down. It learned that all at once, and so did everybody who was standing next to it. You have been patient for a long time. You have been rain, and noon, and hedge. Today you may be what the tall tree knows. Twice.",
         "Let them stand close together. They will do it by themselves. They think it is safer.", "Lightning likes company. Two is not company.",
         "Do you smell that? Like a struck stone, and like spring. Things will come up there that nobody has seen for a hundred years. That is the only excuse for it, and it is a good one."),
    ],
    "shaman": [
        ("wither", 39, "The Uncle", [("learn", "spirit_wither"), ("use", "spirit_wither", 2), ("learn", "spirit_plague"), ("feat", "two_ills", 3)],
         "You have met the fever, and its friend the spider. Now here is the uncle. Every family has one. He comes, he sits down, and by the evening nobody in that house feels well. First you must open the door for him: wither what they wear against him. He is old, and he does not like to knock.",
         "Open the door. Then the uncle. Then his friend with the legs.", "He is alone in there. He gets loud when he is alone. Send him company.",
         "He says that they were charming people. He always says that. He says that he will go again tomorrow."),
        ("heavy", 49, "Carry This for Me", [("learn", "basilisk_venom"), ("learn", "ancestral_alacrity"), ("feat", "ward_other", 1), ("learn", "sapping_spirit"), ("feat", "wearied", 3)],
         "All my life the spirits have carried things for me. Lately I asked them where they put them down again. They looked at one another. They put them on other people! On whoever is angry with me. So that is why he is so slow, I thought. Ask them nicely, and they will do it for you. And the lightness that is left over, give to a friend.",
         "The load on the one who hates you. The wind under the one who does not.", "It still lifts its arms as if they were its own. Give it more to carry.",
         "Look at it. It could hardly raise a claw to say goodbye. My knees do not hurt today. Do you know, I think that they gave it those as well."),
    ],
    "wizard": [
        ("hail", 36, "Other People's Picnics", [("learn", "hailstorm"), ("feat", "many_struck", 2)],
         "I released you, I know. But I have had a thought in the bath. The small sun was sound, except for one thing: you had to be there. Consider hail. One stands on a hill, at a civilised distance, with the picnic going on down below, and one simply spoils it. They are cold, they are slow, and they have no idea who to write to.",
         "Three at one picnic. Stand on the hill. NOT at the picnic.", "Two people are not a picnic. That is a conversation. Leave it alone.",
         "Two picnics, both ruined, and your shoes are dry. My congratulations. I shall use this in a lecture, and say that it was my own idea."),
        ("wall", 47, "In Case of Distance Failing", [("learn", "winters_fang"), ("feat", "caught", 3), ("learn", "arcane_barrier"), ("use", "arcane_barrier", 1), ("feat", "bested", 2)],
         "I have said 'distance' to you some four hundred times. I now have to tell you something painful. Sometimes there is none. Something is fast, and large, and better than you, and there you are, in your slippers. So: the fang, that it may be less fast. And a wall, about as thick as a good dictionary, for the moment when it gets there regardless.",
         "Slow it. Hurt it. Wall. And between all of these: distance.", "Better than you, I said. Yes, there is such a thing. I was surprised too.",
         "You were outclassed, and you have come back with all your sleeves. Do you know what that is called? It is called a career. Off you go. Mind the curtains."),
    ],
    "magician": [
        ("care", 41, "Looking After a Fire", [("learn", "renew_servant"), ("learn", "call_inferno_servant"), ("use", "call_inferno_servant", 1), ("feat", "pet_win", 3)],
         "You have learned to call them, and you have learned to let them go. In between, most people simply use them up. I did. I am ashamed of it now. This fire is the greatest that I know, and it will throw itself at anything for you. So look after it. When it is in pieces, put it together. It will notice. They do notice.",
         "It fights. You mend it. That is a fair division, for once.", "You were hurt? Then it was worried about you, and could not think about its work.",
         "It has gone and sat down by you. Did you tell it to do that? ...No. I thought not."),
        ("rain", 47, "Red Sky at Noon", [("learn", "call_maelstrom_servant"), ("use", "call_maelstrom_servant", 1), ("learn", "rain_of_cinders"), ("feat", "many_struck", 2)],
         "The maelstrom is what the sea dreams about when it is angry. It is also very fond of standing in the middle of things. Let it. They will all come running and gather round it, shouting. And then you, from over here, with a cup of something, let it rain cinders. It does not mind. It is made of water. It thinks that it is funny.",
         "The sea in the middle. The sky on top.", "They were not close enough together. Give them a moment to get properly angry.",
         "Hissing, and steam, and then nothing but a puddle, looking pleased with itself. I have now shown you everything that I dared to try myself. Now you must show me."),
    ],
    "necromancer": [
        ("supper", 40, "Supper for One", [("learn", "deathcap_toxin"), ("learn", "grave_pestilence"), ("feat", "three_ills", 3)],
         "You have the last chair at the table, but I see that you still cook from the old book. The deathcap is a much finer mushroom. It has a note of almonds. And the pestilence should hang for a week. With the little drain on the side, it makes a supper that one simply does not get up from. Three guests. One at a time, please, it is an intimate dish.",
         "The mushroom, the pestilence, the drain. Serve warm.", "One of the three was missing. They noticed. One always notices.",
         "Three empty plates. And not one of them asked for the recipe. That is the only thing that I regret about our profession."),
        ("colossus", 45, "Somebody Tall", [("learn", "raise_bone_colossus"), ("use", "raise_bone_colossus", 1), ("learn", "withering_curse"), ("use", "withering_curse", 2), ("learn", "grim_bargain"), ("use", "grim_bargain", 1), ("feat", "bested", 2)],
         "We are not large people. We stoop. We cough. And so those who are larger than us get ideas. Let us have somebody tall. He is made of several persons, and they get on remarkably well. Whatever strikes at you will find its arm gone weak, and he will be standing there. If you run dry, there is the bargain. It is only blood. You will make more.",
         "Curse it first. He is tall, but he bruises.", "Somebody better than you, colleague. There are fewer every week, I know.",
         "Two of them, and they were so very sure of themselves. He is waving at you, look. That is the left arm, that is a baker from Thornwood. The right one is shy."),
    ],
    "enchanter": [
        ("lights", 36, "Everybody, Look Here", [("learn", "bewildering_lights"), ("feat", "three_asleep", 1)],
         "Two was a nurse at night. Three is a theatre. So we shall do what a theatre does: we put up the lights. They are pretty, they go round, and everybody within a dozen steps stands still with an open mouth, and forgets what it came for. All of them at once, my dear! But it does not last. You have time for one bow. Then sing them down, one after another.",
         "Go close. I know. But they have to be able to see the lights.", "Three at the same time. One of them blinked.",
         "Hush. Look at them. Like children at a window. I sometimes stay a moment longer than I need to. Do not tell anybody."),
        ("tempo", 46, "Whose Clock Is It?", [("learn", "forgetful_haze"), ("feat", "wearied", 3), ("learn", "lightning_wit"), ("feat", "ward_other", 1), ("learn", "animate_armor"), ("use", "animate_armor", 1)],
         "People think that time is the same for everybody. How sweet. Time is an opinion. Give your enemy a thick, slow, Sunday sort of afternoon, in which every blow has to be thought about first. And give your friend the quickest five minutes of their life. Then stand between them, with nothing in your hands. If you get lonely, there is a suit of armour that is happy to pretend.",
         "Slow for them, quick for us.", "It hit you twice while you were talking. That is its clock. You are to give it yours.",
         "You see? Nobody was stronger. Nobody was even braver. You only moved the hands of the clock. I am so proud that I could sit here for an hour. And I believe that I have. What have you done to me?"),
    ],
}


def lesson_id(cls: str, key: str) -> str:
    return f"lesson_{cls}_{key}"


def last_lessons() -> list[str]:
    return [lesson_id(cls, rows[-1][0]) for cls, rows in LESSONS.items()]


def last_higher_lessons() -> list[str]:
    return [lesson_id(cls, rows[-1][0]) for cls, rows in HIGHER.items()]


def last_highest_lessons() -> list[str]:
    return [lesson_id(cls, rows[-1][0]) for cls, rows in HIGHEST.items()]


def teachers() -> list[tuple]:
    """As tools/gen_quests.py GIVERS has them: (id, name, zone, x, z, yaw, faction, greeting)."""
    return [(tid, name, city, x, z, yaw, faction, greet) for tid, name, _, city, x, z, yaw, faction, greet in TEACHERS]


DUMMY = "If it needs a target, a straw dummy in a city's practice yard will do."
TARGETS = {  # what no straw dummy will do for
    "sanctified_flame": "It harms only the undead: the restless and the drowned dead, skeletons and their like. A straw dummy does not feel it.",
    "dawns_judgment": "It harms only the undead: the restless dead, skeletons, wraiths and their like. A straw dummy does not feel it.",
    "quick_shot": f"It takes a bow in hand and arrows in the ammo slot; any provisioner sells arrows. {DUMMY}",
    "coax_will": "It works on a living creature that is not too strong for it, and only while you have no other servant. A straw dummy has no will to bend.",
    "captivate_will": "It works on a living creature that is not too strong for it, and only while you have no other servant: send yours away first. A straw dummy has no will to bend.",
}


def _step(s: tuple, names: dict[str, str]) -> dict:
    kind = s[0]
    if kind == "hire":
        return {"type": "act", "act": "hire", "text": "Take a companion with you", "how": HIRE}
    if kind == "learn":
        return {"type": "act", "act": "learn", "what": s[1], "text": f"Learn {names[s[1]]}", "how": SCROLL}
    if kind == "use":
        how = f"Use {names[s[1]]}: click its picture on the bar, or press the key shown on it. {TARGETS.get(s[1], DUMMY)}"
        return {"type": "act", "act": "ability", "what": s[1], "count": s[2], "text": f"Use {names[s[1]]}", "how": how}
    text, how = FEATS[s[1]]
    return {"type": "act", "act": "feat", "what": s[1], "count": s[2], "text": text, "how": how}


def quests(coin_for, npcs: list[dict], names: dict[str, str]) -> list[dict]:
    """`npcs`: the rows of content/npcs.json (the trainers in the cities are teachers too); `names`: ability id -> name."""
    out = _school(LESSONS, LAST, ((0.25, "t1_hands"), (0.3, "t1_head"), (0.3, "t2_waist")), coin_for, npcs, names)
    # (Phase 81: open to whoever is of the level, whether or not they went to the first)
    out += _school(HIGHER, HIGHER_LAST, ((0.2, "t3_wrist"), (0.2, "t4_waist")), coin_for, npcs, names)
    return out + _school(HIGHEST, HIGHEST_LAST, ((0.2, "t5_wrist"), (0.2, "t6_waist")), coin_for, npcs, names)  # Phase 83


def _school(school: dict[str, list[tuple]], last: int, rewards: tuple, coin_for, npcs: list[dict], names: dict[str, str]) -> list[dict]:
    out = []
    for cls, rows in school.items():
        teach = [t[0] for t in TEACHERS if t[2] == cls]
        teach += [n["id"] for n in npcs if n.get("role") == "trainer" and n.get("origin") == "world" and cls in n.get("classes", [])]
        before = None
        for i, (key, level, name, steps, offer, accepted, progress, complete) in enumerate(rows):
            q = {"id": lesson_id(cls, key), "name": name, "giver": teach[0], "teachers": teach, "classes": [cls], "level": level, "min_level": level, "max_level": last}
            if before:
                q["prereqs"] = [before]
            q |= {"offer": offer, "accepted": accepted, "progress": progress, "complete": complete, "steps": [_step(s, names) for s in steps]}
            # Enough for the next scroll, and a piece of what they wear.
            q["rewards"] = {"xp": rewards[i][0], "coin": coin_for(level) * 2, "kit": [rewards[i][1]]}
            out.append(q)
            before = q["id"]
    return out


if __name__ == "__main__":
    for cls, rows in LESSONS.items():
        print(cls)
        for key, level, name, steps, *_ in rows + HIGHER[cls] + HIGHEST[cls]:
            print(f"  {level:2}  {name}: " + ", ".join(" ".join(str(x) for x in s) for s in steps))
