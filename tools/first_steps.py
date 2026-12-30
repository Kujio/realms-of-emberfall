#!/usr/bin/env python3
"""Phase 78: the first hour. In each city a guide by a small practice yard takes newcomers through moving, fighting, resting,
wearing what they win and looking into the dead, shows them who else has work, and later sends them for a first companion and
into a first delve. Data only: tools/gen_quests.py makes the quests and the guides, tools/gen_world.py stands the straw dummies
up, tools/gen_mobs.py makes them, and tools/gen_quests.py's own list holds the rest of the quests for levels 1 to 10.

`how` says how a step is done. {name} in it stands for the key of that action (client/scripts/keybinds.gd), which only the
client knows; tools/progression_check.py checks that there is such an action."""
from __future__ import annotations

DUMMY = "straw_dummy"
CITIES = ("emberhold", "thornwood", "cragmouth")
# Who takes newcomers up to this level through the first steps, and who is still sent for a companion and a delve.
FIRST_MAX, LATER_MAX = 6, 20

# city -> (npc id, name, x, z, yaw, faction, greeting). Beside the way they face when they first wake there.
GUIDES = {
    "emberhold": ("guide_emberhold", "Drill-Sergeant Osgar Penn", 5.0, 25.0, 0.35, "emberhold_watch",
                  "Straight back, eyes up. Everybody is new here once. Most of them only once."),
    "thornwood": ("guide_thornwood", "Path-Teacher Linnea Ashdown", 8.0, 14.0, 2.21, "thornwood_wardens",
                  "The wood is kind to those who learn to walk in it. Shall we learn?"),
    "cragmouth": ("guide_cragmouth", "Old Drillmaster Hroth", -6.5, 11.5, -0.52, "cragmouth_guard",
                  "I have taught half this mountain to hold a hammer by the right end. Come here, let me look at you."),
}
# city -> where its dummies stand, and which way they look (at whoever comes from the guide).
YARDS = {
    "emberhold": ([(9.5, 22.0), (10.5, 25.5), (9.5, 29.0)], 1.5708),
    "thornwood": ([(12.0, 11.0), (13.0, 14.5), (12.0, 18.0)], 1.5708),
    "cragmouth": ([(-11.0, 8.5), (-12.0, 12.0), (-11.0, 15.5)], -1.5708),
}
# city -> (the zone outside its gate, what lives by the road there (mob ids), what they are, who has work next, who hires companions, who opens the delves)
OUTSIDE = {
    "emberhold": ("emberglade", ["field_rat", "burrow_beetle", "sewer_rat"], "rats and beetles", "captain_brack", "emberhold_recruiter", "emberhold_delver"),
    "thornwood": ("briarwatch_wood", ["spiderling", "wild_piglet"], "spiderlings and piglets", "warden_sael", "thornwood_recruiter", "thornwood_delver"),
    "cragmouth": ("cragfoot_hills", ["hill_rook", "burrow_beetle", "wild_piglet"], "rooks, beetles and piglets", "marshal_durga", "cragmouth_recruiter", "cragmouth_delver"),
}

# What each says: for every quest the offer, on taking it, when asked too soon, and at its end.
WORDS = {
    "emberhold": {
        "first": ("New to the city? Then you are mine for a quarter of an hour. Come over here, and we shall see which end of a weapon you hold.",
                  "Good. Over here, then, by the straw men.", "The straw will not hit back. Take your time.",
                  "You are still standing and he is not. That is the whole of it, really. Here: the Watch gives every recruit one of these. Put it on before you go outside."),
        "gate": ("Straw is straw. Outside the east gate the Emberglade has rats and beetles that bite. Dress first. Then go and win a few small fights.",
                 "East, through the gate, and along the road.", "The glade is through the east gate. The rats are not hard to find.",
                 "Bitten, scratched and pleased with yourself. I remember that. Boots, for the next road. And something for the scratches."),
        "work": ("I teach. Others pay. Captain Brack has the Watch's work, and he is short of hands. Go and tell him Penn sent you.",
                 "He is over by the west side of the square. He shouts. Do not mind it.", "The Captain. Tall, loud, west side of the square.",
                 "Penn sent you? Then you know which end to hold. Good. I have work for you, and so has half this city."),
        "hire": ("You have gone far enough alone. Paymaster Gerda Holt finds company for those who need it, by the hour. Tell her the first is on the Watch.",
                 "She is just up the street. Pick somebody who does what you do not.", "Still by yourself? The Paymaster is just up the street.",
                 "Two are more than twice one, out there. Keep them fed and stand where they can see you."),
        "delve": ("There are stairs under this city that were not there last year. The Delve-Warden will let you down them. See one floor to its end, and tell me what it was like.",
                  "Take your companion. Do not take the dark lightly.", "The Delve-Warden stands by the Paymaster. Have you been down?",
                  "You came back up. Not a small thing. I have nothing left to teach you. Come and see me sometimes, all the same."),
    },
    "thornwood": {
        "first": ("You walk like someone from a street. Never mind. Come and stand with me by the straw folk, and we will begin at the beginning.",
                  "Come, then. Softly.", "There is no hurry. The straw is patient, and so am I.",
                  "There. You have hands, and breath, and you know how to rest. The wardens give this to all who learn that much. Wear it before you go under the trees."),
        "gate": ("Now the wood itself. North of the gate, in Briarwatch, the smallest things come first: spiderlings and piglets. Dress for it. Then learn what a true fight is.",
                 "North, by the gate, and stay in sight of the road.", "Briarwatch is through the north gate. The spiderlings are close by it.",
                 "The wood has your measure now, and you have a little of its. Take these, for your feet, and these for what the thorns did."),
        "work": ("I only teach the first steps. Warden-Captain Sael knows where the rest of them lead. Go to her, and say Linnea sent you.",
                 "Toward the north gate, on the left of the road.", "Warden-Captain Sael, on the way to the north gate.",
                 "Linnea's pupil? She does not send me fools. Good. There is more to do than there are wardens to do it."),
        "hire": ("No tree stands alone for long. Roadwarden Tamsil knows who is willing to walk beside you, for a fee. Say that the first is a gift of the wardens.",
                 "South of here, past the plaza. Choose one whose gifts are not your own.", "You are still alone. Tamsil is to the south, past the plaza.",
                 "See how much quieter the wood is with two? Be kind to them. They remember."),
        "delve": ("Something under the roots has opened, and keeps opening. The Delve-Warden will show you the way in. See one floor of it to the end, and come and tell me.",
                  "Do not go down alone if you need not.", "The Delve-Warden is beside Tamsil. Have you gone down yet?",
                  "You have earth in your hair, and you are smiling. Then I have taught you all I can. Walk well."),
    },
    "cragmouth": {
        "first": ("Hah. Another pair of legs. Over here, by the straw lads. I will have you swinging before your tea goes cold.",
                  "Come on, then. They will not hit themselves.", "Go on, hit it. It has it coming.",
                  "Hah! Straw everywhere. You will do. Every soul who drills here gets one of these from the Guard. Get it on you before you go out of the jaw."),
        "gate": ("Down in the Cragfoot Hills, out of the south gate, there are rooks and beetles and small pigs, and none of them made of straw. Get dressed. Then go and have a few proper fights.",
                 "South, out of the jaw and down the road.", "The hills are out of the south gate. What are you standing here for?",
                 "Look at the state of you. Marvellous. Boots, so you can do it again. And bandages, because you will."),
        "work": ("Right. I do the drilling. Marshal Durga does the paying. Go and tell her Hroth is done with you.",
                 "Toward the south gate, on the right. The one with the scowl.", "The Marshal. Toward the gate, on the right. Scowling.",
                 "Hroth is done with you, is he? Then you can take a knock. Good. These hills are full of them."),
        "hire": ("Nobody holds a pass alone, whatever the songs say. Musterer Odrik has folk for hire. Tell him your first is on the Guard, and if he argues, tell him who sent you.",
                 "Just down the road there. If you hit things, find one who mends. If you mend, find one who hits.", "On your own yet? Odrik. Down the road. Go.",
                 "There. Someone to share the blame with. Best thing in the world."),
        "delve": ("They broke through into something, down below. It is not on any map, and it is never the same twice. Get the Delve-Warden to let you in, see one floor to its end, and tell me all of it.",
                  "Take company, and take a light.", "The Delve-Warden, by Odrik. Been down yet?",
                  "And then what? No, sit down, start from the stairs. Hah! That is all I know and more. Off with you, you are done here."),
    },
}
NAMES = {"first": "First Steps", "gate": "Beyond the Gate", "work": "Somebody With Work", "hire": "Better Company", "delve": "The Stairs Below"}


def act(kind: str, text: str, how: str, **more) -> dict:
    return {"type": "act", "act": kind, "text": text, "how": how, **more}


def quests(coin_for) -> list[dict]:
    out = []
    for city in CITIES:
        gid, gname = GUIDES[city][:2]
        zone, prey, prey_name, boss, recruiter, delver = OUTSIDE[city]
        place = {"emberglade": "the Emberglade", "briarwatch_wood": "Briarwatch Wood", "cragfoot_hills": "the Cragfoot Hills"}[zone]
        short = gname.split()[-2] if city != "cragmouth" else "Hroth"

        def row(key: str, level: int, steps: list[dict], xp: float, chain: bool = True, **more) -> None:
            offer, accepted, progress, complete = WORDS[city][key]
            rewards = {"xp": xp, "coin": coin_for(level)} | more.pop("rewards", {})
            head = {"id": f"{city}_{key}", "name": NAMES[key], "giver": gid, "level": level, "min_level": level, "max_level": FIRST_MAX if chain else LATER_MAX}
            if chain:
                head["first_steps"] = True
            out.append(head | more | {"offer": offer, "accepted": accepted, "progress": progress, "complete": complete, "steps": steps, "rewards": rewards})

        row("first", 1, [
            {"type": "talk", "npc": gid, "text": f"Go to {gname} and talk", "say": "There you are. Now: that straw fellow behind me has insulted your mother.",
             "how": "Walk with {move_forward}, {move_back}, {turn_left} and {turn_right}. Hold the right mouse button to look about. Click the guide, step close and press {interact}."},
            {"type": "kill", "mobs": [DUMMY], "count": 1, "text": "Knock down a straw dummy",
             "how": "Click a straw dummy, or press {target_next}, to make it your target. Step up to it and press {auto_attack}: you go on swinging until it falls."},
            act("ability", "Use an ability or a spell", "The bar at the bottom holds what you can do; what is grey comes with later levels. Pick a dummy as your target, then click a picture that is lit, or press the key shown on it. Rest the mouse on one to read what it does."),
            act("sit", "Sit down and catch your breath", "Press {sit}. Sitting, you mend and get your strength and mana back much faster, but not in a fight. Press it again, or walk, to stand up."),
        ], 0.45, zone=city, rewards={"kit": ["t1_chest"]})
        row("gate", 1, [
            act("wear", "Put on what you were given", "Press {inventory} to open your pack, then right-click the armour to put it on. Whatever you win later goes on the same way.", what="chest"),
            act("visit", f"Go out of the gate to {place}", "Follow the light on the ground or the arrow here. {map} opens the map. Walk into the glow at the gate to pass through.", what=zone),
            act("consider", "Size up a creature", "Click a creature, or press {target_next}, then press {consider} and read the chat. Green and blue are easy, white is your match, yellow and red are too much for you alone."),
            {"type": "kill", "mobs": prey, "count": 1, "text": f"Win a fight against one of the {prey_name}",
             "how": "Press {auto_attack} to fight, and use your abilities too. If it goes badly, run back towards the gate: the guards there will help you."},
            act("loot", "See what it left behind", "Click what is left of it, or stand by it, and press {loot}. Take it all: what you cannot use, a merchant will buy."),
            {"type": "kill", "mobs": prey, "count": 3, "text": f"Win three more, against {prey_name}",
             "how": "Sit down ({sit}) between fights until you are well again. When you are done, go back through the gate to your guide."},
        ], 0.75, prereqs=[f"{city}_first"], zone=zone, rewards={"kit": ["t1_feet"], "items": [{"item": "linen_bandage", "count": 5}]})
        row("work", 1, [
            {"type": "talk", "npc": boss, "text": f"Tell {WHO[boss]} that {short} sent you", "say": "Another one of the drill yard's? Let me look at you.",
             "how": "Whoever has a quest for you has a golden mark over their head, and on the map ({map}). {journal} opens your journal, with all you have taken on."},
        ], 0.2, prereqs=[f"{city}_gate"], zone=city, turn_in=boss)
        row("hire", 5, [
            act("hire", f"Hire a companion from {WHO[recruiter]}", "Talk to them ({interact}) and pick somebody. The first costs you nothing. They follow and fight beside you for two hours, and only while you are in the game.", npc=recruiter),
        ], 0.3, chain=False, zone=city)
        row("delve", 5, [
            act("delve", "See one floor of a delve to its end", f"Talk to {WHO[delver]} ({{interact}}) and go down. Each floor asks for something: it is written at the side while you are there. Your companion comes too.", npc=delver),
        ], 0.5, chain=False, prereqs=[f"{city}_hire"], zone=city, rewards={"items": [{"item": "small_sack", "count": 1}]})
    return out


WHO = {"captain_brack": "Captain Brack", "warden_sael": "Warden-Captain Sael", "marshal_durga": "Marshal Durga",
       "emberhold_recruiter": "Paymaster Gerda Holt", "thornwood_recruiter": "Roadwarden Tamsil", "cragmouth_recruiter": "Musterer Odrik Coalhand",
       "emberhold_delver": "Delve-Warden Corvane Ash", "thornwood_delver": "Delve-Warden Nerys Underbough", "cragmouth_delver": "Delve-Warden Hod Lowbeam"}


def guides() -> list[tuple]:
    """As tools/gen_quests.py GIVERS has them: (id, name, zone, x, z, yaw, faction, greeting)."""
    return [(gid, name, city, x, z, yaw, faction, greet) for city, (gid, name, x, z, yaw, faction, greet) in GUIDES.items()]


def dummies(city: str) -> list[dict]:
    """The yard's straw dummies, as a zone's spawn groups."""
    spots, yaw = YARDS[city]
    return [{"mob": DUMMY, "x": x, "z": z, "count": 1, "radius": 0.0, "yaw": yaw} for x, z in spots]
