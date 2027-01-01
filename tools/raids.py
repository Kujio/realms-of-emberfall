"""Phase 85: what a raid meets on its way through the two raid dungeons, and what the two that wait at the end of them ask of
it: fights which no one wins by being strong, but a raid that talks to itself does. tools/gen_mobs.py makes the creatures,
tools/gen_world.py puts them in their rooms, tools/gen_items.py makes what they leave behind.

A fight is made for twelve (social.json raid.health_per_extra: with more there, more to bring down). What asks for people
to act together, in server/src/game/strikes.hpp and content.hpp MobSpecial:
  share    stand in the mark together: what comes down is divided among all who do
  hold     so many in every mark; each that is not held hits everybody
  stacks   it weighs more on one each time: somebody else has to take the creature over until it has worn off
  bond     two that fall together or not at all
"""
from __future__ import annotations

# How much there is to bring down in each (times its family's or a boss's usual), and how hard it hits: with its weapons, and
# with its strikes and spells. Tried with the raid of robots (tools/playthrough --raid).
MIGHT = {
    "gatewarden_korrum": (150.0, 6.2, 4.3),
    "mason_orrek": (70.0, 4.6, 3.8),
    "mason_ildra": (70.0, 4.6, 3.8),
    "the_obsidian_tyrant": (190.0, 6.2, 4.1),
    "broodwarden_sethra": (120.0, 6.2, 4.4),
    "old_ashback": (125.0, 5.3, 3.4),
    "the_emberwyrm": (205.0, 4.9, 2.9),
}
# ... and the ordinary folk of each, and their rare: times what raid folk had (gen_mobs.py).
FOLK = {"obsidian_citadel": (1.4, 1.6), "emberwyrm_lair": (1.5, 1.7)}

# Those on the way: (id, name, family, level, scale, the room it holds (on the way to the last), who stands by it, specials).
CAPTAINS = {
    "obsidian_citadel": [
        ("gatewarden_korrum", "Gatewarden Korrum", "golem", 55, 1.9, 2, [
            {"type": "cast", "effect": "kiln_brand", "every": 7, "range": 12, "stacks": 12, "message": "presses a glowing palm to the shield before him!"},
            {"type": "aoe", "effect": "kiln_breath", "every": 16, "range": 16, "warn": 2.6, "shape": "cone", "width": 80, "message": "opens the kiln in his chest!"},
            {"type": "stage", "below": 0.4, "name": "The Gate Is Shut", "message": "No farther. Not one. Not ever."},
            {"type": "aoe", "effect": "ground_slam", "every": 19, "from": 0.4, "range": 9, "center": "self", "warn": 2.8, "message": "raises both fists to the ceiling!"},
            {"type": "enrage_timer", "seconds": 420, "value": 200, "message": "The gate has been open long enough."}]),
        ("mason_orrek", "Mason Orrek", "giant", 56, 1.35, 10, [
            {"type": "bond", "mob": "mason_ildra", "seconds": 12, "value": 0.35, "message": "Ildra! Hold the wall! I only need a moment..."},
            {"type": "aoe", "effect": "falling_block", "every": 17, "range": 5, "warn": 2.4, "spots": 4, "message": "Mind your heads down there!"},
            {"type": "rampage", "chance": 0.12},
            {"type": "enrage_timer", "seconds": 480, "value": 200, "message": "This wall was to be done by nightfall!"}]),
        ("mason_ildra", "Mason Ildra", "giant", 56, 1.25, 10, [
            {"type": "bond", "mob": "mason_orrek", "seconds": 12, "value": 0.35, "message": "Orrek... brother... give me your hand..."},
            {"type": "aoe", "effect": "chisel_line", "every": 15, "range": 24, "warn": 2.4, "shape": "line", "width": 4, "arms": 3, "message": "sets her chisel to the floor, and strikes!"},
            {"type": "cast", "effect": "stone_dust", "every": 14, "range": 30},
            {"type": "enrage_timer", "seconds": 480, "value": 200, "message": "You have ruined the line of it. All of it!"}]),
    ],
    "emberwyrm_lair": [
        ("broodwarden_sethra", "Broodwarden Sethra", "cultist", 57, 1.35, 6, [
            {"type": "aoe", "effect": "waking_nests", "every": 31, "range": 3, "center": "self", "warn": 6.0, "kind": "hold", "spots": 3, "need": 2, "apart": 10,
             "message": "Wake, little ones! Wake! Who is there to hush you?"},
            {"type": "aoe", "effect": "ember_lash", "every": 14, "range": 14, "warn": 2.4, "shape": "cone", "width": 70, "message": "uncoils a whip of fire!"},
            {"type": "stage", "below": 0.5, "name": "Mother of None", "message": "They know my voice. They do not know yours. They are hungry!"},
            {"type": "aoe", "effect": "ember_lash", "every": 21, "from": 0.5, "range": 15, "center": "self", "warn": 2.8, "shape": "ring", "width": 5, "message": "whirls the whip about her head!"},
            {"type": "adds", "at": [0.5, 0.25], "mob": "emberwyrm_brood", "count": 2, "message": "There, there. Eat."},
            {"type": "enrage_timer", "seconds": 480, "value": 200, "message": "screams in the tongue of wyrms!"}]),
        ("old_ashback", "Old Ashback", "drake", 58, 2.5, 12, [
            {"type": "aoe", "effect": "falling_vault", "every": 27, "range": 6, "warn": 5.0, "kind": "share", "message": "throws his weight against the wall, and the whole vault sags!"},
            {"type": "aoe", "effect": "tail_sweep", "every": 18, "range": 11, "center": "self", "warn": 3.0, "message": "drags his old tail round!"},
            {"type": "stage", "below": 0.45, "name": "The Long Sleep Ends", "message": "I was asleep. I was asleep, and it was warm."},
            {"type": "aoe", "effect": "fire_breath", "every": 20, "from": 0.45, "range": 26, "warn": 3.0, "shape": "cone", "width": 70, "message": "coughs up a hundred years of cinders!"},
            {"type": "enrage_timer", "seconds": 480, "value": 200, "message": "is wide awake now!"}]),
    ],
}

# What the last of each has besides what it always had (gen_mobs.py DUNGEONS).
LAST = {
    "the_obsidian_tyrant": [
        {"type": "cast", "effect": "glass_rot", "every": 7, "range": 14, "stacks": 12, "message": "drives splinters of itself through shield and arm!"},
        {"type": "aoe", "effect": "breaking_seals", "every": 41, "from": 0.65, "range": 3, "center": "self", "warn": 6.0, "kind": "hold", "spots": 3, "need": 2, "apart": 13,
         "message": "The seals are all that holds this hall. Let them break, then!"}],
    "the_emberwyrm": [
        {"type": "cast", "effect": "searing_maw", "every": 7, "range": 16, "stacks": 12, "message": "closes its jaws on the one before it!"},
        {"type": "aoe", "effect": "falling_sun", "every": 37, "from": 0.7, "range": 6, "warn": 5.0, "kind": "share", "message": "breathes out one slow, white, falling star!"}],
}
# How long the last of each lets a raid take (seconds).
PATIENCE = {"the_obsidian_tyrant": 600, "the_emberwyrm": 720}


def spells(mh: float) -> dict[str, tuple]:
    """What they cast, for gen_mobs.py mob_spell(); mh: the greatest blow of a creature of the caster's level."""
    def hit(times: float) -> dict:
        return {"type": "damage", "base": max(5, round(mh * times))}

    def worse(pct: int) -> dict:
        return {"type": "debuff", "stat": "damage_taken_pct", "value": pct, "duration": 24}
    return {
        "kiln_brand": ("Kiln Brand", "debuff", "none", [worse(25)], "A brand that softens steel. Each new one goes deeper."),
        "glass_rot": ("Glass Rot", "debuff", "none", [worse(25)], "Black splinters work their way in, and make room for more."),
        "searing_maw": ("Searing Maw", "debuff", "none", [worse(25), {"type": "dot", "base": max(1, round(mh * 0.12)), "duration": 24, "tick": 3}],
                        "Where the wyrm has bitten once, it bites deeper."),
        "stone_dust": ("Stone Dust", "dot", "none", [{"type": "dot", "base": max(1, round(mh * 0.25)), "duration": 12, "tick": 3}], "It gets into everything, and it cuts."),
        "kiln_breath": ("Kiln Breath", "nuke", "fire", [hit(2.1)], "The heat of a kiln, all at once."),
        "falling_block": ("Falling Block", "nuke", "none", [hit(2.1)], "Cut stone, from a great height."),
        "chisel_line": ("Chisel Line", "nuke", "none", [hit(2.1)], "The floor splits along a line as straight as a rule."),
        "ember_lash": ("Ember Lash", "nuke", "fire", [hit(2.0)], "A whip of fire."),
        # (What people stand in: of a shared one, each takes their part; the others hit everybody, once for every mark not held.)
        "waking_nests": ("Waking Nests", "nuke", "fire", [hit(2.4)], "What hatches with nobody to hush it is a storm of teeth and sparks."),
        "breaking_seals": ("Breaking Seals", "nuke", "none", [hit(2.6)], "A seal gives way, and the hall comes down with it."),
        "falling_vault": ("Falling Vault", "nuke", "none", [hit(15.0)], "A whole vault of stone. Many hands can turn it aside."),
        "falling_sun": ("Falling Sun", "nuke", "fire", [hit(17.0)], "A small sun. Shared out among enough of you, it can be borne."),
    }


# What they leave behind, and nobody else does: (id, name, what it is, slot or weapon, what is said of it). Level: its owner's.
GEAR = {
    "gatewarden_korrum": [
        ("kilnplate_greaves", "Kilnplate Greaves", ("armor", "plate", "legs"), "Fired so often that they no longer remember being iron."),
        ("gatewardens_bulwark", "The Gatewarden's Bulwark", ("shield", "secondary"), "It is one leaf of a gate. He carried the other."),
        ("kiln_gate_mantle", "Mantle of the Kiln-Gate", ("armor", "cloth", "shoulders"), "Woven of glass thread, and always a little too warm.")],
    "mason_orrek": [
        ("orreks_breaker", "Orrek's Breaker", ("weapon", "2h_blunt", "str"), "For when the stone is wrong and there is no time to argue."),
        ("stonegrip_gauntlets", "Stonegrip Gauntlets", ("armor", "chain", "hands"), "Dust in every link. It never comes out."),
        ("plumbline_torc", "Plumb-Line Torc", ("jewelry", "martial", "neck"), "It hangs straight, whatever you do.")],
    "mason_ildra": [
        ("ildras_finest", "Ildra's Finest Chisel", ("weapon", "1h_pierce", "dex"), "She cut her brother's name with it, small, where nobody would look."),
        ("veil_of_marble_dust", "Veil of Marble Dust", ("jewelry", "mystic", "face"), "So fine that it hangs in the air where your breath was."),
        ("scaffold_boots", "Scaffold-Walker's Boots", ("armor", "leather", "feet"), "For a plank two hands wide, and a long way down.")],
    "broodwarden_sethra": [
        ("nestwardens_crook", "The Nestwarden's Crook", ("weapon", "2h_blunt", "int"), "To turn an egg as big as you are, every hour, for forty years."),
        ("cowl_of_hushing", "Cowl of Hushing", ("armor", "cloth", "head"), "Under it, everything you say sounds like a lullaby."),
        ("broodhide_gloves", "Broodhide Gloves", ("armor", "leather", "hands"), "The fingertips have been bitten through, and mended, and bitten through.")],
    "old_ashback": [
        ("ashback_scale", "Scale-Cloak of Old Ashback", ("jewelry", "martial", "back"), "One scale. It had to be cut down."),
        ("vaultbreaker_helm", "Vaultbreaker Helm", ("armor", "plate", "head"), "There is a dent in it the shape of a mountain."),
        ("slagscale_leggings", "Slagscale Leggings", ("armor", "chain", "legs"), "They creak when you wake too early.")],
}


def captains() -> dict[str, dict]:
    """Each by its id: {dungeon, name, family, level, scale, room, specials}."""
    return {mid: {"dungeon": did, "name": name, "family": fk, "level": lvl, "scale": scale, "room": room, "specials": specials}
            for did, them in CAPTAINS.items() for mid, name, fk, lvl, scale, room, specials in them}
