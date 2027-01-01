"""Phase 83: the late road, levels 35 to 50: one story for all three cities, of a mailbag sixty years late, from the Frostveil
Tundra through the Cinderspire Wastes to the Ashen Reach; quests that lead a group into the Stormspire Ruins, the Gloomroot
Caverns and the Deathless Sanctum; and errands for one alone in between. Data only, as tools/middle_quests.py has it (which
says what a step is); tools/gen_quests.py makes the quests and the people, tools/gen_items.py the items, tools/gen_world.py
the camps. `python3 tools/late_quests.py` lists them."""
from __future__ import annotations

from middle_quests import GUARD, WARDENS, WATCH, listed, made, row

ITEMS = [
    ("frozen_letter", "Frozen Letter", "Stiff as a roof slate. The ink has not run, because it never had the chance."),
    ("post_horn", "Post-Horn", "Brass, with a dent the size of a thumb. It has been blown lately. There was nobody to blow it."),
    ("humming_stone", "Humming Stone", "A flat stone from a giant's belt. Hold it to your teeth, and it remembers a tune."),
    ("singers_letter", "Letter Sealed in Black", "Black wax, the seal of Hallowmead. Three small roots have grown through one corner, and stopped."),
    ("calling_verse", "Verse of the Calling", "Ash on hide. It is a very ugly verse. It gets less ugly if you read it from the end."),
    ("glass_fork", "Tuning-Fork of Black Glass", "It was somebody's rib, or a very good accident. Struck, it gives one note, and will not give another."),
    ("door_plate", "Door-Plate of Hallowmead", "A brass plate with a family's name on it, and four holes where the nails were."),
    ("vigil_key", "Vigil Key", "A key of grey bone. The deathless wear them on the inside of the wrist, where a pulse would be."),
    ("annis_candle", "The Candle of Annis Hallow", "Sixty years of wax, as wide as a plate. It is a very small flame, and it does not flicker."),
    ("tower_plan", "Plan of an Upper Floor", "A page from a builder's book. In the margin: 'the stairs may go up, or not, as they please'."),
    ("party_lantern", "Lantern of the Lost Party", "A tin lantern with a number scratched on it. There were six in the party, and six lanterns."),
    ("confession_page", "Page of Confessions", "Somebody's worst day, in somebody else's handwriting."),
    ("snare_wire", "Sigrun's Snare-Wire", "Good wire, bitten clean through."),
    ("frost_silk", "Frost Silk", "It weighs nothing, and it has never been warm."),
    ("scarab_lacquer", "Scarab Lacquer", "Red-black, and hard as a tooth. It does not burn, which is more than can be said for the rest of the Wastes."),
    ("firesalt", "Firesalt", "Pink crystals in a twist of wet cloth. Keep the cloth wet."),
]

# As gen_quests.GIVERS: by the fires of the three outposts.
PEOPLE = [
    ("postmistress_penn", "Postmistress Ottilie Penn", "frostveil_tundra", -5.5, -9.0, -2.59, "",
     "If it has a name on it, it gets there. That is the whole of the job. I never said that it was a quick one."),
    ("trapper_sigrun", "Trapper Sigrun Hask", "frostveil_tundra", 5.5, -9.0, 2.59, "",
     "Shut the wind out behind you. There is no door? Then stand there. You are about the right width."),
    ("tunesmith_vail", "Tunesmith Perrin Vail", "cinderspire_wastes", -5.5, -9.0, -2.59, "",
     "Do you sing? No? Hum? Never mind. Everybody does when they think that nobody is there. It is how I got most of my best ones."),
    ("saltpetre_nan", "Saltpetre Nan Grubb", "cinderspire_wastes", 5.5, -9.0, 2.59, "",
     "Come closer, I'm a bit deaf on this side. And on that side. It's the work. WHAT? No, I like it."),
    ("gravekeeper_maudry", "Gravekeeper Maudry Ash", "ashen_reach", -205.5, 141.0, -2.59, "",
     "Mind where you put your feet. That was a bakery."),
    ("brother_tobias", "Tobias Linn, Lately a Brother", "ashen_reach", -194.5, 141.0, 2.59, "",
     "I used to be one of them. I left. It is allowed, you know. They only tell you that it is not."),
]

# What the story ends in: something round the neck for whoever casts and one for whoever fights, as middle_quests.STORY_GEAR.
STORY_LEVEL = 50
STORY_GEAR = {
    "story_post": [("neck", ("story_goodnight", "Annis Hallow's Goodnight", "A drop of old candle-wax on a thread. On quiet evenings it is very slightly warm."),
                    ("story_post_badge", "Badge of the Hallowmead Post", "A little brass horn on a chain. It says 'WHATEVER THE WEATHER', and it was."))],
}

FROST, WASTES, REACH, PEAKS = "frostveil_tundra", "cinderspire_wastes", "ashen_reach", "stormcrown_peaks"
SPIRE, ROOTS, SANCTUM = "stormspire_ruins", "gloomroot_caverns", "deathless_sanctum"
ALL = {WATCH: 40, WARDENS: 40, GUARD: 40}

Q: list[dict] = []


def quest(*a, **k) -> None:
    Q.append(row(*a, **k))


# ------------------------------------------------------------------------------------------- the last post from Hallowmead

quest("post_bag", "Sixty Years Late", "postmistress_penn", 36, FROST, [
          ("gather", ("frozen_letter", ["ice_wolf", "frost_spider"], 0.45), 5, "Find 5 frozen letters in the keeping of the ice wolves and frost spiders")],
      "Sixty years ago the last post-sledge out of Hallowmead came up into this tundra, and did not come down. Last month the ice gave me back one runner and half a mailbag. The other half has blown about. The wolves line their dens with it, and the spiders wrap it up, and I will not have it. Those are people's letters.",
      "You may read the outside. Never the inside.", "They are letters. They will not run away. It is what has got them that runs.",
      "'To Berta, at the mill.' 'To my son, wherever they have put him.' All from one day, the same day, and I have never heard of the town. Kell in the Reach has. He went quite white, and then he told me that there is no such place any more.",
      xp=0.2, faction={WATCH: 20, WARDENS: 20, GUARD: 20}, kit=["t5_shoulders"], min_level=32)
quest("post_horn", "Whatever the Weather", "postmistress_penn", 38, FROST, [
          ("talk", "frostveil_provisioner", "Ask Sledmaster Ivo about the runner that came out of the ice",
           "That is a good runner. Look, it is not broken: somebody took it off. You take a runner off to drag the bag on it, by hand, when the dogs are gone. He was still delivering. And I hear a horn some nights. I thought it was the wind. The wind does not know the post-call."),
          ("gather", ("post_horn", ["frost_specter"], 0.2), 1, "Find out which of the frost specters is blowing a post-horn")],
      "I want to know what became of the postman. There is always a postman, and nobody ever asks. Ivo knows sledges, so begin with him. And then keep your ears open.",
      "Ivo is over there, by the fire, telling somebody about dogs.", "A horn. In the snow, at night, with nobody holding it. You will know it when you hear it.",
      "'Joss Tully, Hallowmead Post.' It is scratched inside the bell. Hello, Joss. ...He blew it so that they would know he was coming. He has been blowing it for sixty years. Which way was he going? Think. Where would you go, with a bag, in that?",
      after=["post_bag"], xp=0.2, kit=["t5_feet"], min_level=33)
quest("post_giants", "What the Giants Hum", "postmistress_penn", 41, FROST, [
          ("gather", ("humming_stone", ["frost_giant"], 0.4), 3, "Take 3 humming stones from the frost giants")],
      "Here is an odd thing. When you blow that horn, the giants stop. They stand there with their heads on one side, and then they hum. All of them, the same tune. Torvald says that they keep it in stones, on their belts, so as not to lose it. I would like to know where giants learned a cradle song.",
      "I know that it is a cradle song because I yawned.", "On the belt. They will not lend it to you. I did ask one. I asked from quite far off.",
      "There, hear it? They must have had it across the mountains, every midwinter, for a thousand years. A whole town, singing. It is not in any letter, but there is one line on the back of nearly all of them: 'Is she asleep yet?' Who? Is who asleep?",
      after=["post_horn"], xp=0.25, kit=["t6_wrist"], min_level=38)
quest("post_roots", "Return to Sender", "postmistress_penn", 43, ROOTS, [
          ("kill", ["cavern_treant"], 6, "Cut down 6 cavern treants in the Gloomroot Caverns, in company"),
          ("gather", ("singers_letter", ["root_horror", "gloomroot_spider"], 0.2), 1, "Find the last of the post in the Gloomroot Caverns")],
      "He went where it was warm. Of course he did, poor soul: the caves, in the north-west. So the rest of the bag is down there, and the roots have had it for sixty years. Letters are only leaves, to a tree. Go down and get it back. Not alone. I have lost one postman to that place, and I never even met him.",
      "He would have kept the most important one inside his coat. We all do.", "One letter. It will have been the last that he let go of.",
      "Black wax. That is for 'open this first'. So I shall. 'To the Songmasters. My voice has gone. Somebody must be on the hill by midwinter, to sing her to sleep, or she will wake. Please hurry. Annis Hallow, Singer.' ...Midwinter was nine days after he set out. Her fire fell on the tenth. That is what happened to the Ashen Reach. The post was late.",
      after=["post_giants"], group=2, xp=0.35, faction=ALL, kit=["t6_legs"], min_level=39)
quest("post_hand", "To Anybody Who Can Hold a Tune", "postmistress_penn", 43, WASTES, [
          ("deliver", "singers_letter", "tunesmith_vail", "Take the singer's letter to Tunesmith Perrin Vail in the Cinderspire Wastes",
           "For me? Nobody writes to me here, except to ask me to stop. ...Oh. Oh, no. 'Or she will wake.' Sit down. No, I shall sit down. Do you know what they are singing, out there, round those fires?")],
      "It cannot go where it is addressed. There have been no Songmasters since my grandmother's time. But I know of one person who can hold a tune, and he is in the last place where you would look for one. Down through the steppe, and east into the Wastes. By hand, please. I have gone off sledges.",
      "Inside your coat.", "South to the steppe, and then east, until it smells of matches.",
      "It is the same tune! I have been here for a year, writing down what the flamecallers sing, and I could not think why it made my skin creep. It is a cradle song. They have got hold of a cradle song, and they are doing something dreadful to it.",
      after=["post_roots"], turn_in="tunesmith_vail", give="singers_letter", xp=0.15, faction=ALL, min_level=39)
quest("post_verses", "The Wrong Way Round", "tunesmith_vail", 44, WASTES, [
          ("gather", ("calling_verse", ["flamecaller"], 0.4), 5, "Take 5 verses of the calling from the flamecallers")],
      "They have it written down, because they are bad at it. Every caller has a verse, on a bit of hide, in case he forgets how to be frightening. I need five, any five. I have an idea about them, and I am hoping to be laughed at.",
      "They sing before they burn you. It gives you a moment. Use it.", "Hide, with ash on it. And do not hum it on your way back. Please.",
      "Now read them from the end. '...sleep, thy, down, lay...' You see? They have the lullaby, all of it, and they are singing it backwards. What sends a thing to sleep will wake it, if you do it the wrong way round. Somebody told them that. And somebody gave them the words.",
      after=["post_hand"], xp=0.25, kit=["t6_hands"], min_level=39)
quest("post_notes", "A Drake Is Mostly Organ", "tunesmith_vail", 45, WASTES, [
          ("kill", ["cinder_drake"], 5, "Slay 5 cinder drakes in the Cinderspire Wastes"),
          ("gather", ("glass_fork", ["cinder_drake", "magma_imp"], 0.35), 4, "Take 4 tuning-forks of black glass from the drakes and imps")],
      "We have the words, and the giants have the tune. What we have not got is the pitch, and she will notice, she has an ear like a cathedral. But her children are hatched knowing it. It sets in their ribs. Black glass, like a fork, one note to each. Imps steal them, to play with. I need four notes, and then I have a scale.",
      "If one of them yawns at you, you are humming. Go on humming.", "Strike it on your knee. If it rings, bring it. If it breaks, it was only a rib.",
      "La. ...La. Yes! There, that is all of it, from the first line to... Oh. There is no last line. It is not in the verses, and the giants never heard one. Everybody had gone to sleep by then! Only the singer ever sang the end of it. Well, then. We shall have to go and ask her.",
      after=["post_verses"], xp=0.25, kit=["t6_arms"], min_level=40)
quest("post_town", "Where Hallowmead Was", "tunesmith_vail", 47, REACH, [
          ("talk", "gravekeeper_maudry", "Find somebody in the Ashen Reach who remembers Hallowmead",
           "Hallowmead? You are standing in it. That was the square. I was nine. I had been sent up the hill to look for the post... Nobody has said that name to me for a long while. If you want to know who lived here, you will have to ask the soldiers. They have the doors."),
          ("gather", ("door_plate", ["ashbone_legionnaire"], 0.45), 4, "Take 4 door-plates of Hallowmead from the ashbone legionnaires")],
      "Sixty years, yes, I can count. But the letter says 'she', and there must be somebody who knew her. The town was north of here, in what they call the Reach. Go and ask. Somebody always remembers the singer. They forget the mayor, and who won, but they remember who sang.",
      "North, along the road, and on until everything is one colour.", "They were the town guard, those bones. They were told to guard the houses. When the houses were gone, they took the doors.",
      "Coll, the baker. The Tullys, that was Joss's mother. Marten. ...And this one was ours. Thank you. I shall put them up again, where they were. It will not be a town. But you will be able to see where to knock.",
      after=["post_notes"], turn_in="gravekeeper_maudry", xp=0.25, faction=ALL, kit=["t6_shoulders"], min_level=42)
quest("post_names", "Everybody's Letters", "gravekeeper_maudry", 48, REACH, [
          ("talk", "ashwarden_kell", "Give Ashwarden Kell the letter that has his name on it",
           "'To Kell, at his aunt's.' That is my father's hand. ...Give me a moment. No, stay. He says that there will be a dog, when I come home. I never knew that there was going to be a dog. Listen: we had one candle over, when we took the vigil's list from them. A name that was never on a grave. Hallow."),
          ("kill", ["deathless_adept"], 8, "Slay 8 deathless adepts in the Ashen Reach")],
      "You brought letters, the ones from the snow. Hardly anybody they were meant for is still alive. So I have been reading them out, at the doors where they were written. But there is one that can still be delivered, and he is over there, by the fire. Give it to him. And then you had better listen to what he says.",
      "He is not as fierce as he looks. He was seven, and they had sent him to his aunt's for the winter.", "It is the adepts who tend the candles. While there are adepts, there are candles.",
      "Annis Hallow. She taught me to whistle! She was seventy then. She would be a hundred and thirty... They burn a candle for each one whom they have got hold of. And hers has been burning for sixty years. She never died. They would not let her.",
      after=["post_town"], xp=0.25, faction=ALL, kit=["t7_feet"], min_level=46)
quest("post_keys", "A Man Who Left", "gravekeeper_maudry", 49, REACH, [
          ("talk", "brother_tobias", "Ask Tobias Linn where the deathless keep their guests",
           "The old lady who does not speak? I brought her soup. For two years! Nobody had told me that she cannot eat it. She used to pat my hand. The high priest goes to her every night, and asks for one line of a song, and she smiles at him and says nothing. That is when I left. You will want keys."),
          ("gather", ("vigil_key", ["deathless_wraith", "deathless_knight"], 0.4), 3, "Take 3 vigil keys from the deathless wraiths and knights")],
      "There is one man here who has been inside that place and come out again. He sits by himself, because people are afraid that it rubs off. I sit with him sometimes. I am a gravekeeper, nobody sits with me either. Ask him about her. He will tell you, if you do not hurry him.",
      "Bring him something hot. He likes to hold it.", "Three locks, three keys. The wraiths wear them, and so do the knights. On the inside of the wrist.",
      "So that is what they want. They have the song backwards, and they have all of it but the end. If Vaurn gets the last line, she wakes, and it will not be for one winter. And Annis has sat there and said nothing, for sixty years. Oh, she was always stubborn. She made me practise until I could do it with two fingers.",
      after=["post_names"], xp=0.25, faction=ALL, kit=["t7_hands"], min_level=46)
quest("post_singer", "Is She Asleep Yet?", "gravekeeper_maudry", 50, SANCTUM, [
          ("kill", ["sanctum_acolyte"], 8, "Slay 8 sanctum acolytes in the Deathless Sanctum, in company"),
          ("gather", ("annis_candle", ["sanctum_knight", "sanctum_wraith"], 0.2), 1, "Find the candle of Annis Hallow in the Deathless Sanctum, and bring it away")],
      "You have the keys. Tobias has drawn where to turn. I would go myself, but I am sixty-nine, and I should only have to be carried. Go with friends. If you can bring her out, bring her out. If you cannot... it is the candle that keeps her. You understand me. She has been up for a very long time.",
      "Tell her that Maudry can do it with two fingers now.", "There are a great many candles. Hers will be the widest.",
      "She was awake? What did she say? ...'There is no last line, my dear. There never was. You just stop, and you sit there with her, until she is breathing slowly.' And then she asked you to blow it out. ...Give it to me. No, I am quite all right. It is a good last line. It is the best one there is.",
      after=["post_keys"], group=2, xp=0.5, faction=ALL, choices="story_post", min_level=46)
quest("post_delivered", "Delivered", "gravekeeper_maudry", 50, FROST, [
          ("talk", "tunesmith_vail", "Tell Perrin Vail how the song ends", "You just stop. And you sit there. ...Of course you do. I have been a tunesmith for thirty years, and I should never have thought of it. I shall write it down: a rest. A very, very long rest."),
          ("talk", "stormwatcher_alaric", "Ask Stormwatcher Alaric for somebody to sing on the hill at midwinter",
           "A lullaby. For HER. ...No, do not explain, I have sat above that mountain for eleven winters with a spear, and nobody has ever given me anything to do about it. I have a dreadful voice. Does that matter? No? Then I will do it myself, every year, and the whole Watch can hum.")],
      "One more round, and then you may put your feet up. The tunesmith ought to know how his song ends. And there has to be somebody on the hill at midwinter. It cannot be me, with my chest. The Stormwatch sits right on top of her: ask them. And then go back to Postmistress Penn, and tell her that it got there.",
      "South to Perrin. North to the mountain. And west, from there, to the ice.", "It is a long way round. It is a post round. They are.",
      "It got there. Sixty years, two months and four days. ...I have a stamp for this, wait. I have never been able to use it. There. 'DELIVERED.' Hang on to that horn, Joss, I am sending you home. Now, you. The post could do with somebody like you. No? Well, you are one of us, whether you like it or not.",
      after=["post_singer"], turn_in="postmistress_penn", xp=0.35, faction=ALL, kit=["t7_waist"], min_level=46)

# ------------------------------------------------------------------------------------------- down, in company

quest("spire_floors", "The Stairs May Go Up, or Not", "mapseller_arden", 38, SPIRE, [
          ("gather", ("tower_plan", ["spire_drakeling", "ruin_golem"], 0.4), 4, "Find 4 plans of the upper floors in the Stormspire Ruins")],
      "I have mapped every barrow on this steppe, and I have a hole in the middle of it, exactly as wide as the Stormspire. The builders left their plans in the walls. The drakelings nest in the paper, and the golems still carry it round, looking for whoever is in charge. Get me some. I am not going up there again. I have a hat to think of.",
      "If a stair is not where it is drawn, believe the stair.", "Builders' paper. It is blue, or it was.",
      "But this is wonderful. Look: there are eleven floors on this page and nine on that one, and he has signed both. I shall draw it with a small cloud over the top, and write 'about here'.",
      group=2, xp=0.25, max_level=48, kit=["t5_arms"], min_level=33)
quest("roots_gate", "The Warm Dark", "pathfinder_torvald", 40, ROOTS, [
          ("visit", ROOTS, "Go down into the Gloomroot Caverns with company", "The caves are in the north-west of the tundra, past the giants' stones. {map} opens the map. Take a group, or a companion: Hallbera Voss hires them out by the fire here."),
          ("kill", ["gloomroot_spider"], 8, "Slay 8 gloomroot spiders in the Gloomroot Caverns, in company")],
      "I have a rule now: nobody goes down there because it is warm. You go down with a rope, and a reason, and other people. The spiders have the first halls. Clear those, and come back up, and tell me how warm it was. I need to know if it is getting warmer.",
      "Count yourselves at the bottom of the rope. And at the top.", "The first halls. Only the first. I will not ask twice, and I will not ask for more.",
      "All up? All counted? ...Warm as bread, you say. It was only warm as milk, last winter. I do not like that at all. But I like that you are all here to tell me.",
      group=2, xp=0.25, max_level=50, min_level=36)
quest("roots_lanterns", "Six Lanterns", "trapper_sigrun", 43, ROOTS, [
          ("gather", ("party_lantern", ["cavern_treant", "root_horror"], 0.35), 6, "Bring 6 lanterns out of the Gloomroot Caverns")],
      "Torvald talks about the six. He does not say that I sold them their lanterns. Six, good tin, and I scratched a number on each, so that they should not quarrel over them. Things down there have picked them up. I saw one, last autumn, through a crack in the ice. It was lit, and going along. It was not a person who carried it.",
      "Do not follow a light down there. Bring it here.", "One to six. I should like to have all of them.",
      "Four, one, six, two... five. Three. That is all of them. I shall hang them on the poles, along the track, and light them when it snows. They were good lanterns. They can still show somebody the way home.",
      after=["roots_gate"], group=2, xp=0.25, max_level=52, kit=["t6_waist"], min_level=39)
quest("sanctum_gate", "The Door They Leave Open", "ashwarden_kell", 48, SANCTUM, [
          ("visit", SANCTUM, "Go into the Deathless Sanctum with company", "The Sanctum is in the south-east of the reach. {map} opens the map. Take a group, or a companion: Captain Idony Farrow hires them out by the fire here."),
          ("kill", ["sanctum_acolyte"], 8, "Slay 8 sanctum acolytes in the Deathless Sanctum, in company")],
      "The Sanctum does not lock its front door. Think about that for a while, as I have. They want visitors. So let them have some, but not one by one, that is how they like them. Go in together, clear the forecourt of acolytes, and come out together. I want them to learn that it works in both directions.",
      "If somebody in there offers you a seat, stay standing.", "The first halls, and out. And do not sign anything.",
      "In, and out again. Do you know, I do not think that anybody has done that before. Not on purpose. They will be talking about it in there. Good. Let them worry about a door, for once.",
      group=2, xp=0.25, max_level=56, min_level=44)
quest("sanctum_pages", "Other People's Worst Days", "brother_tobias", 50, SANCTUM, [
          ("gather", ("confession_page", ["sanctum_knight", "sanctum_wraith"], 0.35), 5, "Take 5 pages of confessions out of the Deathless Sanctum")],
      "They write it all down, what people confess. They say that it is so as to forgive you. It is so that you cannot leave. I left, and mine is still in there, and so is everybody's. The knights carry the pages about. Take as many as you can. You may look for mine. You will know it. It is the one about the soup.",
      "Do not read them. Well. Do not read them out.", "Any of them. Every page is somebody who might come after you, if the page were gone.",
      "Give them here. No, I am not looking. Into the fire... There. That is five people who could walk out tomorrow, if they thought of it. I shall sit here, by the road, where they would see me. You never know.",
      after=["sanctum_gate"], group=2, xp=0.25, max_level=58, kit=["t7_wrist"], min_level=46)

# ------------------------------------------------------------------------------------------- along the way

quest("frost_wires", "Bitten Clean Through", "trapper_sigrun", 37, FROST, [
          ("gather", ("snare_wire", ["ice_wolf", "frost_spider"], 0.55), 5, "Get back 5 of Sigrun's snare-wires from the wolves and spiders")],
      "I set forty snares. I do not catch anything, mind, I have not caught anything since autumn. The wolves come along behind me and bite through the wire, one after another, and I swear that they are laughing. And what they leave, the spiders tidy away. Wire is dear up here. Get me some of it back.",
      "If a wolf looks at you as if you had just said something funny, that is the one.", "Wire. In a wolf, or round a spider.",
      "This one has been bitten twice. In the same place! That is not hunger, that is spite. Well, I can mend it. I have all winter. I always have all winter.", xp=0.2, kit=["t5_waist"], min_level=32)
quest("steppe_ladders", "The View from the Wall", "drover_rudd", 37, "shattered_steppe", [
          ("kill", ["cliff_harpy"], 10, "Slay 10 cliff harpies on the Shattered Steppe")],
      "The flock is fat, the bells are on, and nothing has sparked for a week. So naturally there is something. The harpies have learned to undo a gate. They do not even want the sheep! They let them out, and then they sit on the wall and watch me run. Ten of them. I am too old to be a play.",
      "They will clap. Do not let it put you off.", "North, on the broken walls. Best seats in the house.",
      "Quiet. Nobody clapping. ...I will tell you something, though, I miss it a little. I was getting rather good.", xp=0.2, min_level=32)
quest("frost_curtains", "Something for the Window", "trapper_sigrun", 38, FROST, [
          ("gather", ("frost_silk", ["frost_spider"], 0.55), 5, "Gather 5 hanks of frost silk from the frost spiders")],
      "I have lived in a tent for nine years, and it has got a window. It is a hole, but I call it a window. I should like a curtain. The frost spiders make a silk up here that the snow slides off. Five hanks would do it. Yes, for a curtain! Does it always have to be a matter of life and death?",
      "Cut it. Do not pull it. If you pull it, somebody at the other end pulls back.", "White. As if there were another colour up here.",
      "Oh, now look at that. It moves. ...Nine years. I shall sit here and look at it a while, if you do not mind. And then I shall go out and be hard as nails again.", xp=0.2, min_level=33)
quest("wastes_pots", "A Pot That Does Not Go Bang", "saltpetre_nan", 40, WASTES, [
          ("gather", ("scarab_lacquer", ["ember_scarab"], 0.55), 5, "Scrape 5 lots of lacquer off the ember scarabs")],
      "I dig the powder out here, best there is. Trouble is what to put it in! Wood burns. Tin gets hot. I had a lovely clay jar, and that was my left ear. But those scarabs sit on hot coals all day and never so much as smoke. It's the shine on them. Scrape me off five lots, and I'll paint my pots.",
      "Don't light anything on your way back. DON'T. LIGHT. ANYTHING.", "Red-black, shiny. If it's still walking, you have more to do.",
      "Lovely. One coat, two coats. Now hold this while I put the lid on. Is it ticking? I can't hear if it's ticking. ...No? Then that's the best pot I ever made!", xp=0.2, min_level=35)
quest("wastes_choir", "They Start at Four in the Morning", "tunesmith_vail", 41, WASTES, [
          ("kill", ["flamecaller"], 10, "Slay 10 flamecallers in the Cinderspire Wastes")],
      "I came out here for the quiet. You may laugh. There are eleven camps of flamecallers in this place, and they rehearse. Four in the morning, every morning, and always a quarter-tone flat. It is not the end of the world that upsets me, it is the intonation. Ten fewer. Take the basses first, if you can tell.",
      "The loud one is the leader. There is always one.", "I can still hear them. That was a B. They think that it was a C.",
      "Silence. Do you hear it? It is my favourite piece. I must write that down.", xp=0.2, kit=["t5_head"], min_level=36)
quest("frost_worgs", "The Grey One at the Back", "trapper_sigrun", 42, FROST, [
          ("kill", ["frost_worg"], 8, "Slay 8 frost worgs in the Frostveil Tundra")],
      "Wolves I can live with. A wolf is only hungry. But behind every pack out here there is a big grey one that never runs. It sits, and it looks on, and then it looks at you, and you understand that it can count. Eight of those. I have started to set the table with my back to the wall.",
      "When the wolves stop, look behind them.", "The grey ones. They have a way of already having seen you.",
      "I went out last night, and nothing was watching. You would not think that one could feel that, would you? It is like taking off a hat.", xp=0.2, min_level=37)
quest("wastes_salt", "Keep the Cloth Wet", "saltpetre_nan", 43, WASTES, [
          ("gather", ("firesalt", ["magma_imp"], 0.6), 4, "Take 4 twists of firesalt from the magma imps")],
      "There's a pink salt that makes any powder go off sideways instead of up. Very useful, sideways! The imps eat it, like sweets. They keep some in their cheeks for later. Wet a cloth, and wrap it up quick, and walk. Don't run. I had a lad who ran.",
      "He's fine! He's a baker now. He only wanted a quieter sort of oven.", "Pink. In the cheeks. Wet cloth. WALK.",
      "And there it is, and you've still got all your fingers. Count again. All of them? You're wasted on whatever it is you do. Here, have a hat. It's a bit singed, but so's everything.", xp=0.2, kit=["t6_head"], min_level=38)
quest("wastes_sky", "Something Is Eating the Stars", "saltpetre_nan", 45, WASTES, [
          ("kill", ["cinder_drake"], 7, "Slay 7 cinder drakes in the Cinderspire Wastes")],
      "I'm deaf, I'm not blind. I sit out of a night and look at the stars, I've got names for them. And there's bits missing! Something flies about up there and blots them out. Cinder drakes. They come down for my powder, too: they think it's pepper. Seven of them, and I'll name one after you. A star. Not a drake.",
      "They breathe in first. That's your moment.", "I can see the Kettle again, but the Old Boot's still gone.",
      "There! All of them! The Kettle, the Boot, the Three Fat Sisters... and that one, that's you. It's not very big, but it's there every night. That's more than most people manage.", xp=0.2, min_level=40)
quest("frost_silence", "Eight Legs and No Sound", "trapper_sigrun", 46, FROST, [
          ("kill", ["shadowsilk_stalker"], 7, "Slay 7 shadowsilk stalkers in the Frostveil Tundra")],
      "You remember my curtain. I woke last night, and it had been moved. A black one, as big as the sledge, standing over the bed. Quite still. I think that it was admiring the work. They have come up out of the caves, and they make no noise whatever, and I should like seven of them never to do that again.",
      "Listen for nothing. If you hear nothing at all, turn round.", "In the west, for the most part, and by the caves. You will not hear them. That is how you will know.",
      "I slept with the lamp out. I had forgotten that it does that, sleep. It goes on and on, and then it is morning. You may tell people that Sigrun Hask was frightened of a spider, if you like. They will not believe you.", xp=0.2, kit=["t6_feet"], min_level=41)
quest("reach_guard", "Stand Down", "gravekeeper_maudry", 47, REACH, [
          ("kill", ["ashbone_legionnaire"], 10, "Lay 10 ashbone legionnaires to rest in the Ashen Reach")],
      "The town had forty in its guard. When the fire came they were told to hold the wall, and nobody ever came to tell them that they could stop. I go out sometimes and say it to them, 'stand down'. They do not know my voice. I was nine. You will have to say it in the way that they understand.",
      "Say the words, all the same. It is only right.", "Ten. I have places ready for them. I have had places ready for all of them for years.",
      "Forty beds, and ten of them filled tonight. I have put their names on, as far as I know them. One was called Pim. He used to give me his apple.", xp=0.2, min_level=42)
quest("reach_candles", "Good Wax, Wasted", "brother_tobias", 48, REACH, [
          ("kill", ["deathless_adept"], 10, "Slay 10 deathless adepts in the Ashen Reach")],
      "An adept makes one candle a day. I was an adept. It is not hard: wax, and string, and somebody's name. You do not think about the name. That is the hard part, that you do not. There are too many of them out there now, all being very good at not thinking. Ten fewer candles a day. That is ten people.",
      "They will tell you that you have nothing to be afraid of. It is what I used to say.", "They go two by two, so that each can keep an eye on the other.",
      "Ten. ...I keep doing the sum. I made seven hundred and four. I cannot do anything about those. But I can do sums that come out the other way, and that was one.", xp=0.2, min_level=43)
quest("reach_trolls", "They Eat the Fences", "gravekeeper_maudry", 49, REACH, [
          ("kill", ["ash_troll"], 7, "Slay 7 ash trolls in the Ashen Reach")],
      "I put up a fence round the graves. Oak, from a long way off. The trolls ate it. I put up a stone wall, and they ate that, and one of them came back with a bit of it and wanted more. It is not wicked, I know that. But they are getting nearer to the graves, and I do not want to find out what they think of those.",
      "They heal while you look at them. So do not only look.", "Seven. The big one with the gatepost is their mother, I think.",
      "Not one of them in sight, and the new posts are still there. I have painted them. You would be surprised how much difference it makes to a place, that somebody has painted something.", xp=0.2, kit=["t7_shoulders"], min_level=46)
quest("reach_sparks", "Small Fires", "ashwarden_kell", 50, REACH, [
          ("kill", ["ash_wyrmling"], 8, "Slay 8 ash wyrmlings in the Ashen Reach")],
      "People ask me if I am not afraid of her. No. She is asleep, and she is one, and I know where she is. It is the small ones that I am afraid of. There is grass here again, did you notice? In the south. This high. After sixty years. And every wyrmling that sneezes could put an end to it. Eight of them.",
      "Look at the grass, on the way. Go on. It is allowed.", "They sleep in the warm ash. Go carefully, and do not chase them through the green.",
      "Still there? Still green? Good. Maudry says that there were poppies here. I am going to live to see that. I have made up my mind.", xp=0.2, min_level=45)


IDS = {q["id"] for q in Q}


def last_of_story() -> list[str]:
    return ["post_delivered"]


def quests(coin_for) -> list[dict]:
    return made(Q, STORY_GEAR, coin_for)


if __name__ == "__main__":
    listed(Q)
