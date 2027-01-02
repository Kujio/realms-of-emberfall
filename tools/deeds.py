"""Phase 61: weekly contracts and titles, for tools/gen_quests.py (which writes both into content/quests.json).

A contract is a bounty for a group: up at each board once a week, its kills count only with enough of one group at them.
A title is what a character may put after their name ("Asha the Road-Warden"), for good once earned.
"""
from __future__ import annotations

import far_quests
import last_quests
import late_quests
import raids
from class_lessons import last_final_lessons, last_higher_lessons, last_highest_lessons, last_lessons
from middle_quests import last_of_stories  # noqa: E402

# board -> (key, name, level, dungeon or zone, group, steps as (mobs, count, text), offer). Paid in the board's seals.
CONTRACT_SEALS = 6
CONTRACT_XP = 0.6
CONTRACTS = {
    "redrock": ("mines", "The Cinderdeep Contract", 26, "cinderdeep_mines", 2,
                [(["slag_beetle", "cinder_sprite"], 15, "Clear 15 slag beetles and cinder sprites from the Cinderdeep Mines"),
                 (["mine_ogre"], 10, "Slay 10 mine ogres in the Cinderdeep Mines"),
                 (["the_cinder_foreman"], 1, "Slay the Cinder Foreman")],
                "A contract, not a bounty: the whole of the Cinderdeep, swept from the gate down, and the Foreman last. The mine's owners pay once a week. "
                "They want it done by a company. They have buried enough heroes who went in alone."),
    "hollowpine": ("bastion", "The Bastion Contract", 23, "sunken_bastion", 2,
                   [(["drowned_sailor", "bastion_crab"], 15, "Put down 15 drowned sailors and bastion crabs in the Sunken Bastion"),
                    (["tidecaller_adept"], 10, "Slay 10 tidecaller adepts in the Sunken Bastion"),
                    (["admiral_grell"], 1, "Slay Admiral Grell")],
                   "The shipwrights' guild wants the Bastion quiet for a week, so they can raise what lies under it. The crew, the callers, and the Admiral. "
                   "Take friends. The guild will not pay for one more lone fool with a lantern."),
    "gloomfen": ("crypts", "The Hollowmere Contract", 32, "hollowmere_crypts", 2,
                 [(["crypt_ghoul", "hollowmere_shade"], 15, "Lay 15 ghouls and shades to rest in the Hollowmere Crypts"),
                  (["tomb_knight"], 10, "Break 10 tomb knights in the Hollowmere Crypts"),
                  (["the_pale_abbot"], 1, "Slay the Pale Abbot")],
                 "Every week the abbey under the bog fills up again, and every week somebody has to empty it. That is the contract. "
                 "The dead, their knights, their Abbot. Nobody goes down there alone, not on my paper."),
    "steppe": ("spire", "The Stormspire Contract", 40, "stormspire_ruins", 2,
               [(["spire_zealot", "spire_drakeling"], 15, "Slay 15 zealots and drakelings in the Stormspire Ruins"),
                (["ruin_golem"], 10, "Break 10 ruin golems in the Stormspire Ruins"),
                (["the_storm_herald"], 1, "Slay the Storm Herald")],
               "The outriders cannot hold the Stormspire, so they rent it back by the week. Clear the stairs, break the golems, silence the Herald. "
               "Ride in company. That is not advice, it is in the contract."),
    "frostveil": ("caverns", "The Gloomroot Contract", 45, "gloomroot_caverns", 2,
                  [(["gloomroot_spider", "cavern_treant"], 15, "Cut down 15 spiders and treants in the Gloomroot Caverns"),
                   (["root_horror"], 10, "Slay 10 root horrors in the Gloomroot Caverns"),
                   (["the_root_mother"], 1, "Slay the Root Mother")],
                  "Cut it back, and in a week it has grown again. So: a standing contract on the Gloomroot. What crawls, what creeps, and the Mother of it. "
                  "Go together and keep hold of one another. It is very dark, and it is not empty."),
    "cinderspire": ("wastes", "The Wastes Contract", 43, "cinderspire_wastes", 2,
                    [(["flamecaller"], 20, "Slay 20 flamecallers in the Cinderspire Wastes"),
                     (["magma_imp"], 20, "Put out 20 magma imps in the Cinderspire Wastes"),
                     (["cinder_drake"], 12, "Slay 12 cinder drakes in the Cinderspire Wastes")],
                    "No halls to sweep out here, only the whole of the Wastes. The callers, the imps they call, and the drakes that come to the smoke. "
                    "It is more than one pair of boots can do in a week. I know. I sold the boots."),
    "ashen": ("sanctum", "The Sanctum Contract", 52, "deathless_sanctum", 2,
              [(["sanctum_acolyte", "sanctum_wraith"], 15, "Slay 15 acolytes and wraiths in the Deathless Sanctum"),
               (["sanctum_knight"], 10, "Break 10 sanctum knights in the Deathless Sanctum"),
               (["high_priest_vaurn"], 1, "Slay High Priest Vaurn")],
              "Vaurn will not stay dead, which is rather the point of him. Until somebody finds out why, there is a contract. Once a week, the Sanctum, "
              "all of it. In company, please. I am tired of writing to families."),
    "stormcrown": ("raid", "The Dragonfire Contract", 58, "emberwyrm_lair", 6,
                   [(["lair_drake", "wyrm_cultist"], 20, "Slay 20 lair drakes and wyrm cultists in the Emberwyrm's Lair"),
                    (["obsidian_warden", "citadel_flamecaller"], 20, "Slay 20 wardens and flamecallers in the Obsidian Citadel"),
                    (["the_glass_marshal", "scorchwing"], 1, "Slay the Glass Marshal or Scorchwing")],
                   "This one is for raiders. The Lair and the Citadel both, and one of their captains besides. Six of you at the least, at every kill. "
                   "The masters behind them are your own affair. I only pay for the ones who can still be reasoned with, by which I mean hit."),
}

# The outposts' titles: quest giver -> (id, text, the place). Earned with every quest the giver has.
OUTPOST_TITLES = {
    "roadcaptain_imke": ("road_warden", "the Road-Warden", "the Redrock Badlands"),
    "forester_dagny": ("pine_warden", "of the Quiet Pines", "Hollowpine Forest"),
    "bogwarden_hesper": ("fen_lantern", "the Fen-Lantern", "the Gloomfen"),
    "outrider_vashti": ("outrider", "the Outrider", "the Shattered Steppe"),
    "pathfinder_torvald": ("pathfinder", "the Pathfinder", "the Frostveil Tundra"),
    "ashscout_merrin": ("glass_walker", "the Glass-Walker", "the Cinderspire Wastes"),
    "ashwarden_kell": ("ash_warden", "the Ash-Warden", "the Ashen Reach"),
    "stormwatcher_alaric": ("storm_watcher", "the Storm-Watcher", "the Stormcrown Peaks"),
}
# boss -> (id, text).
BOSS_TITLES = {
    "the_rattle_king": ("king_rattler", "the King-Rattler"),
    "mirefang": ("fang_taker", "the Fang-Taker"),
    "admiral_grell": ("undrowned", "the Undrowned"),
    "the_cinder_foreman": ("strike_breaker", "the Strike-Breaker"),
    "the_pale_abbot": ("undaunted", "the Undaunted"),
    "the_storm_herald": ("storm_silencer", "the Storm-Silencer"),
    "the_root_mother": ("root_cutter", "the Root-Cutter"),
    "high_priest_vaurn": ("priests_bane", "the Bane of Priests"),
    "the_obsidian_tyrant": ("tyrant_breaker", "the Tyrant-Breaker"),
    "the_emberwyrm": ("wyrm_quencher", "the Wyrm-Quencher"),
}
# Phase 85: one for all of those on the way to the last of the raid dungeons, and what the deed for it says.
CAPTAINS = list(raids.captains())
CONTRACT_TITLES = [("contractor", "the Contractor", 1), ("reliable", "the Reliable", 8), ("contract_keeper", "the Keeper of Contracts", 24)]
EVENT_TITLES = [("answerer", "the Answerer", 10), ("stalwart", "the Stalwart", 50)]
SIEGE_TITLE = ("gate_warden", "the Gate-Warden", 5)  # Phase 69
DELVE_TITLES = [("way_down", "of the Way Down", "delve", 10), ("deepwalker", "the Deepwalker", "delve_depth", 5), ("fathomless", "the Fathomless", "delve_depth", 12)]
LEVEL_TITLES = [("seasoned", "the Seasoned", 20), ("proven", "the Proven", 40), ("emberborn", "the Emberborn", 60)]


def contracts(boards: dict, seals: dict, step, coin_for) -> list[dict]:
    """The contracts as quests; `step` and `coin_for` are gen_quests.py's own."""
    out = []
    for board, (key, name, level, zone, group, steps, offer) in CONTRACTS.items():
        qid = f"contract_{board}_{key}"
        out.append({"id": qid, "name": f"Contract: {name}", "giver": boards[board][0], "level": level, "weekly": True, "group": group, "zone": zone, "offer": offer,
                    "accepted": "Signed. The week is yours, and your company's.", "progress": "The contract stands until all of it is done. All of it.",
                    "complete": "Signed off, stamped and sealed. A week's wages, and well earned.",
                    "steps": [step(("kill", zone, mobs, count, text), qid) for mobs, count, text in steps],
                    "rewards": {"xp": CONTRACT_XP, "coin": coin_for(level) * 2, "items": [{"item": seals[boards[board][5]][0], "count": CONTRACT_SEALS}]}})
    return out


def ordinal(n: int) -> str:
    return f"{n}{'th' if 10 <= n % 100 <= 20 else {1: 'st', 2: 'nd', 3: 'rd'}.get(n % 10, 'th')}"


def titles(quests: list[dict], mobs: dict, giver_names: dict) -> list[dict]:
    """Every title there is, in the order the journal lists them."""
    out = []
    since = far_quests.IDS | late_quests.IDS | last_quests.IDS
    later = {q["giver"] for q in quests if q["id"] in since}
    for giver, (tid, text, place) in OUTPOST_TITLES.items():
        # (Phase 81, 83, 84: not what they send a group down into a dungeon for, or were given to say later: that came later and closes above a level, and nobody is to
        # lose a title they had or be too old for it)
        ids = [q["id"] for q in quests if q["giver"] == giver and not (q.get("daily") or q.get("weekly") or q.get("repeatable") or q["id"] in since)]
        out.append({"id": tid, "text": text, "how": f"Finish {'the first round of quests' if giver in later else 'every quest'} {giver_names[giver]} has for you in {place}.", "quests": ids})
    for boss, (tid, text) in BOSS_TITLES.items():
        out.append({"id": tid, "text": text, "how": f"Slay {mobs[boss]['name']}.", "slain": [boss]})
    out.append({"id": "deep_delver", "text": "the Deep-Delver", "how": "Slay the boss of every dungeon but the two that want a raid.",
                "slain": [b for b in BOSS_TITLES if b not in ("the_obsidian_tyrant", "the_emberwyrm")]})
    out.append({"id": "long_way_in", "text": "of the Long Way In", "how": "Slay each of the five who stand between a raid and the Tyrant or the Emberwyrm.", "slain": CAPTAINS})
    out.append({"id": "heir", "text": "the Heir of Legends", "how": "Finish your class's epic quest.",
                "any_quest": [q["id"] for q in quests if q.get("epic") and q["id"].endswith("_3")]})
    out.append({"id": "well_taught", "text": "the Well-Taught", "how": "Finish the last lesson of your class's teachers.", "any_quest": last_lessons()})  # Phase 79
    out.append({"id": "grey_shore", "text": "of the Grey Shore", "how": "See all three cities' stories to their end, and light the lamp on the Duskmere Shore.",
                "quests": last_of_stories()})  # Phase 80
    # Phase 81
    out.append({"id": "crown_breaker", "text": "the Crown-Breaker", "how": "Bring the three thirds of the emperor's crown together, and take them home again.", "quests": far_quests.last_of_story()})
    out.append({"id": "twice_taught", "text": "the Twice-Taught", "how": "Finish the last of your class's higher lessons.", "any_quest": last_higher_lessons()})
    # Phase 83
    out.append({"id": "last_post", "text": "of the Last Post", "how": "See the last letters out of Hallowmead delivered, sixty years late.", "quests": late_quests.last_of_story()})
    out.append({"id": "past_master", "text": "the Past-Master", "how": "Finish the last of the lessons that your class has after level 35.", "any_quest": last_highest_lessons()})
    # Phase 84
    out.append({"id": "seventh_hollow", "text": "of the Seventh Hollow", "how": "Bring the seventh egg home.", "quests": last_quests.last_of_story()})
    out.append({"id": "peerless", "text": "the Peerless", "how": "Finish the last lesson that your class's teachers have.", "any_quest": last_final_lessons()})
    for tid, text, n in CONTRACT_TITLES:
        out.append({"id": tid, "text": text, "how": f"Fulfil {n} weekly contract{'s' if n != 1 else ''} from the bounty boards.", "contracts": n})
    for tid, text, n in EVENT_TITLES:  # Phase 65
        out.append({"id": tid, "text": text, "how": f"Help to win {n} world events, when the heralds call.", "tally": "event", "count": n})
    tid, text, n = SIEGE_TITLE
    out.append({"id": tid, "text": text, "how": f"Help to hold a city's gate {n} times.", "tally": "event:siege", "count": n})
    for tid, text, tally, n in DELVE_TITLES:  # Phase 66
        how = f"See {n} floors of the delves to their end." if tally == "delve" else f"See the {ordinal(n)} floor of a delve to its end."
        out.append({"id": tid, "text": text, "how": how, "tally": tally, "count": n})
    for tid, text, level in LEVEL_TITLES:
        out.append({"id": tid, "text": text, "how": f"Reach level {level}.", "level": level})
    return out


# Phase 63: deeds, counted for their own sake and worth points. (group, id, name, text, points, what it asks for)
BODY_DEEDS = [  # body -> (what they are called, name of the first, name of the second)
    ("undead", "undead", "Back to the Grave", "Gravewarden"), ("animal", "beasts", "Hunter", "Master of the Hunt"),
    ("insect", "crawling things", "Underfoot", "Swarmbreaker"), ("construct", "constructs", "Loose Screws", "The Unmaker"),
    ("giant", "giants", "Cut to Size", "Giantfeller"), ("dragonkin", "dragonkin", "Scales and All", "Scalebreaker"),
]


def deeds(quests: list[dict], mobs: dict, zones: dict) -> list[dict]:
    """Every deed, in the order the journal lists them: what lies along the way first, then what takes seeking out."""
    out = []

    def deed(group: str, did: str, name: str, text: str, points: int, **asks) -> None:
        out.append({"id": did, "group": group, "name": name, "text": text, "points": points, **asks})

    for level, name, points in [(10, "Finding Your Feet", 5), (20, "Into the Wide World", 5), (30, "Halfway There", 10), (40, "Hard Roads", 10),
                                (50, "The Last Climb", 15), (60, "Nothing Left to Prove", 25)]:
        deed("The Road", f"level_{level}", name, f"Reach level {level}.", points, level=level)
    for n, name, points in [(10, "Willing Hands", 5), (30, "Known by Name", 10), (60, "Everybody's Friend", 20)]:
        deed("The Road", f"quests_{n}", name, f"Finish {n} quests.", points, quests_done=n)

    def by_kind(kind: str, lo: int = 0, hi: int = 99) -> list[str]:
        found = [z for z in zones.values() if z["kind"] == kind and lo <= z["levels"]["min"] <= hi]
        return [z["id"] for z in sorted(found, key=lambda z: (z["levels"]["min"], z["id"]))]

    deed("Far Places", "three_cities", "Three Cities", "Visit Emberhold, Cragmouth and Thornwood.", 5, places=by_kind("hub"))
    deed("Far Places", "near_country", "The Near Country", "Set foot in every open land that begins below level 20.", 10, places=by_kind("outdoor", 0, 19))
    deed("Far Places", "far_country", "The Far Country", "Set foot in every open land from level 20 up.", 15, places=by_kind("outdoor", 20))
    deed("Far Places", "all_depths", "Every Way Down", "Enter every dungeon, the two that want a raid among them.", 20, places=by_kind("dungeon"))

    for n, name, points in [(100, "Blooded", 5), (1000, "Veteran", 10), (5000, "One-Soul War", 25)]:
        deed("Battles", f"kills_{n}", name, f"Slay {n} creatures.", points, tally="kill", count=n)
    for body, plural, first, second in BODY_DEEDS:
        deed("Battles", f"{body}_100", first, f"Slay 100 {plural}.", 5, tally=f"kill:{body}", count=100)
        deed("Battles", f"{body}_500", second, f"Slay 500 {plural}.", 15, tally=f"kill:{body}", count=500)
    for n, name, points in [(1, "Somebody", 5), (25, "Name Dropper", 10), (100, "The Long List", 20)]:
        deed("Battles", f"named_{n}", name, f"Slay {n} named creatures or bosses." if n > 1 else "Slay a named creature or a boss.", points, tally="named", count=n)

    last = {b for b in BOSS_TITLES if b in ("the_obsidian_tyrant", "the_emberwyrm")}
    small = [b for b in BOSS_TITLES if b not in last]
    deed("Battles", "dungeon_bosses", "Eight Thrones Empty", "Slay the boss of every dungeon a group can clear.", 25, slain=small)
    deed("Battles", "raid_bosses", "Tyrant and Wyrm", "Slay the Obsidian Tyrant and the Emberwyrm.", 50, slain=[b for b in BOSS_TITLES if b in last])
    deed("Battles", "raid_captains", "Past the Gate, the Wall and the Nest", "Slay Korrum, Orrek, Ildra, Sethra and Old Ashback.", 30, slain=CAPTAINS)

    for n, name, points in [(5, "Odd Jobs", 5), (50, "On the Board", 10), (200, "The Clerks Know You", 25)]:
        deed("Work", f"bounties_{n}", name, f"Turn in {n} daily bounties.", points, tally="bounty", count=n)
    for n, name, points in [(4, "Signed and Sealed", 10), (40, "A Year of Mondays", 25)]:
        deed("Work", f"contracts_{n}", name, f"Fulfil {n} weekly contracts.", points, contracts=n)
    for n, name, points in [(10, "First Shavings", 5), (100, "Steady Hands", 10), (500, "The Craft Itself", 20)]:
        deed("Work", f"crafts_{n}", name, f"Craft {n} things that come out right.", points, tally="craft", count=n)

    for n, name, points in [(1, "Answered the Call", 5), (10, "When the Horns Blow", 10), (50, "Always the First There", 25)]:  # Phase 65
        deed("When the Heralds Call", f"events_{n}", name, f"Help to win {n} world events." if n > 1 else "Help to win a world event.", points, tally="event", count=n)
    for kind, name, text in [("raid", "This Far", "Help to turn back 10 raids."), ("rift", "Close the Door", "Help to close 10 rifts."),
                             ("giant", "Timber", "Help to fell 10 wandering giants.")]:
        deed("When the Heralds Call", f"events_{kind}_10", name, text, 10, tally=f"event:{kind}", count=10)
    for n, name, points in [(1, "At the Gate", 5), (10, "The City Remembers", 20)]:  # Phase 69
        deed("When the Heralds Call", f"events_siege_{n}", name, f"Help to hold a city's gate {n} times." if n > 1 else "Help to hold a city's gate against an attack.",
             points, tally="event:siege", count=n)
    deed("When the Heralds Call", "events_foremost_10", "In the Thick of It", "Be among the foremost at 10 world events, with others there to see it.", 15,
         tally="event_foremost", count=10)

    for n, name, points in [(1, "Mind Your Head", 5), (10, "Down Again", 10), (50, "More Stairs", 25)]:  # Phase 66
        deed("The Ways Down", f"delves_{n}", name, f"See {n} floors of the delves to their end." if n > 1 else "See a floor of a delve to its end.", points,
             tally="delve", count=n)
    for n, name, points in [(1, "Respect Your Elders", 10), (10, "Nothing Behind It", 25)]:  # Phase 76
        deed("The Ways Down", f"delve_elders_{n}", name, f"See {n} elder keepers of the delves fall." if n > 1 else "See an elder keeper of the delves fall.", points,
             tally="delve_elder", count=n)
    for n, name, points in [(4, "Out of the Daylight", 5), (8, "Below the Roots", 15), (15, "Where the Stairs Stop", 40)]:
        deed("The Ways Down", f"delve_depth_{n}", name, f"See the {ordinal(n)} floor of a delve to its end.", points, tally="delve_depth", count=n)

    for n, name, points in [(1, "Good Company", 5), (25, "Regular Employer", 10)]:
        deed("Company", f"hires_{n}", name, f"Hire {n} companions from the recruiters." if n > 1 else "Hire a companion from one of the recruiters.", points, tally="hire", count=n)
    for n, name, points in [(1, "A Favour Returned", 5), (8, "Fast Friends", 15), (24, "The Whole Table", 40)]:
        deed("Company", f"errands_{n}", name, f"See to the errands of {n} companions." if n > 1 else "See to a companion's errand, with them at your side.",
             points, tally="errand", count=n)
    return out


# Phase 69: what the points earn: a mark over the name, for all to see (points, name). The client draws them (deed_mark.gd).
MARKS = [(25, "Spark"), (100, "Candle"), (250, "Torch"), (450, "Hearth"), (700, "Beacon")]


def marks() -> list[dict]:
    return [{"points": p, "name": n} for p, n in MARKS]
