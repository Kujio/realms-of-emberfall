"""Phase 61: weekly contracts and titles, for tools/gen_quests.py (which writes both into content/quests.json).

A contract is a bounty for a group: up at each board once a week, its kills count only with enough of one group at them.
A title is what a character may put after their name ("Asha the Road-Warden"), for good once earned.
"""
from __future__ import annotations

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
CONTRACT_TITLES = [("contractor", "the Contractor", 1), ("reliable", "the Reliable", 8), ("contract_keeper", "the Keeper of Contracts", 24)]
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


def titles(quests: list[dict], mobs: dict, giver_names: dict) -> list[dict]:
    """Every title there is, in the order the journal lists them."""
    out = []
    for giver, (tid, text, place) in OUTPOST_TITLES.items():
        ids = [q["id"] for q in quests if q["giver"] == giver and not (q.get("daily") or q.get("weekly") or q.get("repeatable"))]
        out.append({"id": tid, "text": text, "how": f"Finish every quest {giver_names[giver]} has for you in {place}.", "quests": ids})
    for boss, (tid, text) in BOSS_TITLES.items():
        out.append({"id": tid, "text": text, "how": f"Slay {mobs[boss]['name']}.", "slain": [boss]})
    out.append({"id": "deep_delver", "text": "the Deep-Delver", "how": "Slay the boss of every dungeon but the two that want a raid.",
                "slain": [b for b in BOSS_TITLES if b not in ("the_obsidian_tyrant", "the_emberwyrm")]})
    out.append({"id": "heir", "text": "the Heir of Legends", "how": "Finish your class's epic quest.",
                "any_quest": [q["id"] for q in quests if q.get("epic") and q["id"].endswith("_3")]})
    for tid, text, n in CONTRACT_TITLES:
        out.append({"id": tid, "text": text, "how": f"Fulfil {n} weekly contract{'s' if n != 1 else ''} from the bounty boards.", "contracts": n})
    for tid, text, level in LEVEL_TITLES:
        out.append({"id": tid, "text": text, "how": f"Reach level {level}.", "level": level})
    return out
