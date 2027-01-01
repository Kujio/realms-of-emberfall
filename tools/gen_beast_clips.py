#!/usr/bin/env python3
"""Give the beasts their motion: fight clips for Polyfork's animals, and every clip of our own creatures (Phase 67).

Polyfork's animals come with idle, walk and run only. This poses their own skeletons (tools/beast_rig.py, the engine;
tools/beast_fight.py, the motions) and appends Attack, Attack2, Hit and Death to each file. The mesh, the skeleton and the
clips a file came with stay as they were, byte for byte. The creatures in emberfall_beasts come out of Blender with a
skeleton and no motion (tools/blender/build_beasts.py): theirs is all from here (tools/beast_gaits.py; tools/beast_big.py for giants, golems and drakes), and --speeds prints
the ground speeds for content/models.json. Standard library only.

Usage: python tools/gen_beast_clips.py [--check] [--speeds] [name...]   (--check: fail if a committed file is stale)"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import beast_big as big  # noqa: E402
import beast_fight as f  # noqa: E402
import beast_gaits as g  # noqa: E402
from beast_rig import Rig, add_clip, load  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MODELS = ROOT / "client" / "assets" / "models"
ANIMALS = MODELS / "polyfork_animals"
OURS = MODELS / "emberfall_beasts"
FLY = 0.72  # one beat of the bat's own Fly clip


def quad(second=f.quad_claw, power: float = 1.0, low: bool = False):
    def clips(rig: Rig) -> list[tuple]:
        b = f.standing(rig, "Idle")
        return [("Attack", 0.7, f.quad_bite(rig, b, power)), ("Attack2", 0.75, second(rig, b, power)),
                ("Hit", 0.42, f.quad_hit(rig, b, power)), ("Death", 1.0, f.quad_death(rig, b, low)), ("Cast", 1.0, f.quad_windup(rig, b, power), True)]
    return clips


def bird(rig: Rig) -> list[tuple]:
    b = f.standing(rig, "Idle")
    return [("Attack", 0.65, f.bird_peck(rig, b)), ("Attack2", 0.75, f.bird_talons(rig, b)),
            ("Hit", 0.4, f.bird_hit(rig, b)), ("Death", 1.0, f.bird_death(rig, b)), ("Cast", 1.0, f.bird_windup(rig, b), True)]


def flier(rig: Rig) -> list[tuple]:
    b = f.standing(rig, "Fly")
    return [("Attack", 0.65, f.flier_bite(rig, b)), ("Attack2", 0.7, f.flier_rake(rig, b)),
            ("Hit", 0.42, f.flier_hit(rig, b)), ("Death", 0.8, f.flier_death(rig, b)),
            ("Cast", FLY, f.flier_windup(rig, b, FLY), True)]


def bug(rig: Rig) -> list[tuple]:
    b = f.standing(rig, "Idle")
    return [("Attack", 0.65, f.bug_bite(rig, b)), ("Attack2", 0.75, f.bug_rear(rig, b)),
            ("Hit", 0.4, f.bug_hit(rig, b)), ("Death", 1.0, f.bug_death(rig, b)), ("Cast", 1.0, f.bug_windup(rig, b), True)]


def crab(rig: Rig) -> list[tuple]:
    b = f.standing(rig, "Idle")
    return [("Attack", 0.65, f.crab_snap(rig, b)), ("Attack2", 0.65, f.crab_snap(rig, b, True)),
            ("Hit", 0.4, f.bug_hit(rig, b)), ("Death", 1.0, f.bug_death(rig, b)), ("Cast", 1.0, f.bug_windup(rig, b), True)]


def centipede(rig: Rig) -> list[tuple]:
    b = f.standing(rig, "Idle")
    return [("Attack", 0.75, f.long_bug_strike(rig, b)), ("Attack2", 0.65, f.bug_bite(rig, b, 0.7)),
            ("Hit", 0.4, f.bug_hit(rig, b)), ("Death", 1.0, f.long_bug_death(rig, b)), ("Cast", 1.0, f.bug_windup(rig, b), True)]


def serpent(reared: tuple = g.REARED):
    return lambda rig: g.Serpent(rig, reared).clips()


def basilisk(rig: Rig) -> list[tuple]:
    stand = g.basilisk_stand(rig)
    b = lambda _t: stand(0.0)  # noqa: E731
    return [("Idle", 8.0, stand, True), ("Walk", g.BASILISK_WALK.seconds, g.basilisk_go(rig, g.BASILISK_WALK, 9), True),
            ("Run", g.BASILISK_RUN.seconds, g.basilisk_go(rig, g.BASILISK_RUN, 12), True), ("Attack", 0.7, f.quad_bite(rig, b, 0.8)),
            ("Attack2", 0.75, f.quad_toss(rig, b, 0.8)), ("Hit", 0.42, f.quad_hit(rig, b, 0.8)), ("Death", 1.0, f.quad_death(rig, b, True)),
            ("Cast", 1.0, f.quad_windup(rig, b, 0.8), True)]


def heron(rig: Rig) -> list[tuple]:
    stand = g.heron_stand(rig)
    b = lambda _t: stand(0.0)  # noqa: E731
    return [("Idle", 6.0, stand, True), ("Walk", g.HERON_WALK.seconds, g.heron_go(rig, g.HERON_WALK, 2, 0), True),
            ("Run", g.HERON_RUN.seconds, g.heron_go(rig, g.HERON_RUN, 14, 1), True), ("Attack", 0.75, g.heron_stab(rig, b)),
            ("Attack2", 0.75, f.bird_talons(rig, b)), ("Hit", 0.4, f.bird_hit(rig, b)), ("Death", 1.0, g.heron_death(rig, b)),
            ("Cast", 1.0, f.bird_windup(rig, b), True)]


def winged(beat: float, sweep: float, tip: float):
    """One that stays on the wing: it hovers where others stand, and leans into it to go."""
    def clips(rig: Rig) -> list[tuple]:
        hover = g.fly(rig, beat, sweep, 0, 0.03)
        return [("Idle", beat, hover, True), ("Walk", beat * 0.85, g.fly(rig, beat * 0.85, sweep, 14, 0.03), True),
                ("Run", beat * 0.65, g.fly(rig, beat * 0.65, sweep * 1.1, 32, 0.025), True), ("Attack", 0.65, f.flier_bite(rig, hover)),
                ("Attack2", 0.7, f.flier_rake(rig, hover)), ("Hit", 0.42, f.flier_hit(rig, hover)), ("Death", 0.9, f.flier_death(rig, hover, tip)),
                ("Cast", beat, f.flier_windup(rig, hover, beat), True)]
    return clips


def biped(walk, run, hunch: float):
    return lambda rig: g.Biped(rig, walk, run, hunch).clips()


def giant(walk, run, carry: str, heavy: float = 1.0):
    return lambda rig: big.Giant(rig, walk, run, carry, heavy).clips()


ORC_WALK, ORC_RUN = big.Gait(1.05, 0.66, 0.09, 0.6, big.TWO), big.Gait(0.58, 0.95, 0.16, 0.42, big.TWO)  # Phase 76
CHIEF_WALK, CHIEF_RUN = big.Gait(1.2, 0.62, 0.09, 0.62, big.TWO), big.Gait(0.64, 0.9, 0.15, 0.44, big.TWO)
MASON_WALK, MASON_RUN = big.Gait(1.25, 0.66, 0.09, 0.62, big.TWO), big.Gait(0.68, 0.96, 0.15, 0.44, big.TWO)  # Phase 85
WARDEN_WALK, WARDEN_RUN = big.Gait(1.1, 0.56, 0.06, 0.62, big.TWO), big.Gait(0.6, 0.86, 0.1, 0.44, big.TWO)
SPEEDS = {"serpents": (g.Serpent.speed(1.0, 40), g.Serpent.speed(0.6, 46)), "basilisk": (g.BASILISK_WALK.speed, g.BASILISK_RUN.speed),
          "heron": (g.HERON_WALK.speed, g.HERON_RUN.speed), "ghoul": (g.GHOUL_WALK.speed, g.GHOUL_RUN.speed),
          "imp, riftling": (g.IMP_WALK.speed, g.IMP_RUN.speed), "frost_giant": (big.GIANT_WALK.speed, big.GIANT_RUN.speed),
          "storm_giant": (big.STORM_WALK.speed, big.STORM_RUN.speed), "ogre": (big.OGRE_WALK.speed, big.OGRE_RUN.speed),
          "orc_raider, orc_hexer": (ORC_WALK.speed, ORC_RUN.speed), "orc_warlord": (CHIEF_WALK.speed, CHIEF_RUN.speed),
          "moss_golem": (big.GOLEM_WALK.speed, big.GOLEM_RUN.speed), "basalt_drake": (big.BASALT_WALK.speed, big.BASALT_RUN.speed),
          "cinder_drake": (big.CINDER_WALK.speed, big.CINDER_RUN.speed),
          "mason_orrek, mason_ildra": (MASON_WALK.speed, MASON_RUN.speed), "broodwarden": (WARDEN_WALK.speed, WARDEN_RUN.speed)}

BEASTS = {
    **{ANIMALS / f"{n}.glb": quad() for n in ("wolf", "ember_hound", "rat")},
    ANIMALS / "thorn_boar.glb": quad(f.quad_toss),
    ANIMALS / "crocodile.glb": quad(f.quad_toss, 0.7, True),
    **{ANIMALS / f"{n}.glb": quad(f.quad_claw, 0.75) for n in ("dragonling", "red_dragon", "purple_dragon", "crystal_dragon")},
    **{ANIMALS / f"{n}.glb": bird for n in ("crow", "owl", "gull")},
    ANIMALS / "bat.glb": flier,
    **{ANIMALS / f"{n}.glb": bug for n in ("stag_beetle", "ant_queen", "tarantula", "orb_weaver")},
    ANIMALS / "shore_crab.glb": crab,
    ANIMALS / "centipede.glb": centipede,
    **{OURS / f"{n}.glb": serpent() for n in ("viper", "horned_serpent", "bog_serpent")},
    OURS / "cobra.glb": serpent(g.COBRA),
    OURS / "basilisk.glb": basilisk,
    OURS / "heron.glb": heron,
    OURS / "harpy.glb": winged(0.9, 38, 80.0),
    OURS / "thunderhawk.glb": winged(0.8, 34, 24.0),
    OURS / "ghoul.glb": biped(g.GHOUL_WALK, g.GHOUL_RUN, 40),
    OURS / "imp.glb": biped(g.IMP_WALK, g.IMP_RUN, 14),
    OURS / "riftling.glb": biped(g.IMP_WALK, g.IMP_RUN, 14),
    OURS / "frost_giant.glb": giant(big.GIANT_WALK, big.GIANT_RUN, "low"),
    OURS / "storm_giant.glb": giant(big.STORM_WALK, big.STORM_RUN, "staff", 0.5),
    OURS / "ogre.glb": giant(big.OGRE_WALK, big.OGRE_RUN, "shoulder", 1.7),
    OURS / "orc_raider.glb": giant(ORC_WALK, ORC_RUN, "low", 0.35),
    OURS / "orc_hexer.glb": giant(ORC_WALK, ORC_RUN, "staff", 0.25),
    OURS / "orc_warlord.glb": giant(CHIEF_WALK, CHIEF_RUN, "low", 0.8),
    OURS / "moss_golem.glb": giant(big.GOLEM_WALK, big.GOLEM_RUN, "fists", 1.9),
    OURS / "storm_golem.glb": lambda rig: big.Floater(rig).clips(),
    OURS / "basalt_drake.glb": big.basalt_drake,
    OURS / "cinder_drake.glb": big.cinder_drake,
    OURS / "kiln_golem.glb": giant(big.GOLEM_WALK, big.GOLEM_RUN, "fists", 1.9),  # Phase 85
    OURS / "mason_orrek.glb": giant(MASON_WALK, MASON_RUN, "shoulder", 1.4),
    OURS / "mason_ildra.glb": giant(MASON_WALK, MASON_RUN, "staff", 0.6),
    OURS / "broodwarden.glb": giant(WARDEN_WALK, WARDEN_RUN, "staff", 0.2),
    OURS / "old_drake.glb": big.basalt_drake,
    OURS / "storm_drake.glb": big.storm_drake,
}


def build(path: Path) -> bytes:
    rig = load(path)
    for row in BEASTS[path](rig):
        add_clip(rig, *row)
    return rig.glb.bytes()


def main() -> int:
    check = "--check" in sys.argv[1:]
    if "--speeds" in sys.argv[1:]:
        for name, (walk, run) in SPEEDS.items():
            print(f"{name}: walk {walk:.2f}, run {run:.2f} m/s")
        return 0
    only = [a for a in sys.argv[1:] if not a.startswith("--")]
    unknown = sorted(set(only) - {p.stem for p in BEASTS})
    if unknown:
        print("no such creature: " + ", ".join(unknown), file=sys.stderr)
        return 1
    stale = []
    for path in BEASTS:
        if only and path.stem not in only:
            continue
        data = build(path)
        if data != path.read_bytes():
            stale.append(path.name)
            if not check:
                path.write_bytes(data)
    if check and stale:
        print("stale (run tools/gen_beast_clips.py): " + ", ".join(stale), file=sys.stderr)
        return 1
    print(f"beast clips: {'fresh' if check else f'{len(stale)} file(s) written'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
