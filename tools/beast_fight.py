"""How a beast bites, claws, flinches and dies (Phase 67): motions for the bodies of tools/gen_beast_clips.py's animals.

Each motion is laid over the pose the animal stands (or flies) in, and starts and ends there, so the client can blend it
in and out. Legs named as standing keep their feet where they were. Signs are beast_rig's: +X nods down, +Y turns left."""
from __future__ import annotations

from typing import Callable

from beast_rig import Motion, Pose, Rig, ease, keys, wave

NECK = ["Neck", "Neck1"]
BACK = ["Spine", "Chest"]
TAIL = ["Tail", "TailMid", "Tail1", "Tail2", "Tail3", "Tail4", "TailTip"]
SIDES = (("Left", 1.0), ("Right", -1.0))


def quad_legs(rig: Rig, ends: tuple[str, ...] = ("Front", "Mid", "Hind")) -> list[tuple[list[str], str]]:
    """(the leg's bones from the hip down, its foot) for each leg of a four- (or six-) legged beast, or a bird's two."""
    out = []
    for end in ends:
        for side, _ in SIDES:
            foot = f"{side}{end}Foot"
            if rig.has(foot):
                out.append(([f"{side}{end}{j}" for j in ("UpLeg", "Elbow", "Leg", "Hock") if rig.has(f"{side}{end}{j}")], foot))
    return out


def bug_legs(rig: Rig) -> list[tuple[list[str], str]]:
    return [([f"{side}Leg{n}Hip", f"{side}Leg{n}Knee"], f"{side}Leg{n}Tip") for n in range(1, 11) for side, _ in SIDES
            if rig.has(f"{side}Leg{n}Tip")]


def standing(rig: Rig, clip: str) -> Callable[[float], Pose]:
    """The pose an animal fights from: its idle clip's first (a flier's goes on beating its wings)."""
    if clip == "Fly":
        return lambda t: rig.sample(clip, t)
    first = rig.sample(clip, 0.0)
    return lambda _t: first.copy()


# ------------------------------------------------------------------------------------------------ four legs


def quad_bite(rig: Rig, base, power: float = 1.0) -> Motion:
    legs = quad_legs(rig)

    def pose(t: float) -> Pose:
        p = base(t)
        p.move(0, keys(t, (0, 0), (0.22, -0.05), (0.36, 0.01), (0.7, 0)) * power,
               keys(t, (0, 0), (0.22, -0.09), (0.36, 0.2), (0.46, 0.18), (0.7, 0)) * power)
        p.spread(BACK, keys(t, (0, 0), (0.22, 5), (0.36, -5), (0.7, 0)) * power)
        p.spread(NECK, keys(t, (0, 0), (0.22, -26), (0.36, 24), (0.46, 20), (0.7, 0)) * power)
        p.turn("Head", keys(t, (0, 0), (0.22, 12), (0.34, -20), (0.44, 6), (0.7, 0)) * power,
               0, keys(t, (0.36, 0), (0.44, 13), (0.52, -9), (0.7, 0)) * power)
        p.turn("Jaw", keys(t, (0, 0), (0.2, 14), (0.33, 34), (0.4, 0)))
        for side, _s in SIDES:
            p.turn(f"{side}Ear", keys(t, (0, 0), (0.2, -28), (0.5, -20), (0.7, 0)))
        p.spread(TAIL, keys(t, (0, 0), (0.22, 14), (0.38, -16), (0.7, 0)))
        p.plant(legs, base(t))
        return p
    return pose


def quad_claw(rig: Rig, base, power: float = 1.0) -> Motion:
    """Rears a little and brings a forepaw down across."""
    others = [leg for leg in quad_legs(rig) if leg[1] != "RightFrontFoot"]

    def pose(t: float) -> Pose:
        p = base(t)
        p.move(0, keys(t, (0, 0), (0.24, 0.05), (0.42, -0.04), (0.75, 0)) * power,
               keys(t, (0, 0), (0.24, -0.04), (0.42, 0.13), (0.75, 0)) * power)
        p.spread(["Spine", "Chest"], keys(t, (0, 0), (0.24, -17), (0.42, 9), (0.75, 0)) * power,
                 keys(t, (0, 0), (0.24, -9), (0.42, 13), (0.75, 0)) * power)
        p.spread(NECK, keys(t, (0, 0), (0.24, 12), (0.42, -6), (0.75, 0)) * power)
        p.turn("Jaw", keys(t, (0, 0), (0.24, 20), (0.5, 16), (0.7, 0)))
        p.turn("RightFrontUpLeg", keys(t, (0, 0), (0.24, -72), (0.42, -34), (0.55, -20), (0.75, 0)),
               0, keys(t, (0, 0), (0.24, -20), (0.42, 26), (0.75, 0)))
        p.turn("RightFrontElbow" if rig.has("RightFrontElbow") else "RightFrontLeg",
               keys(t, (0, 0), (0.24, -24), (0.42, 12), (0.75, 0)))
        p.turn("RightFrontFoot", keys(t, (0, 0), (0.24, 44), (0.42, -22), (0.75, 0)))
        p.spread(TAIL, 0, keys(t, (0, 0), (0.24, -24), (0.42, 26), (0.75, 0)))
        p.plant(others, base(t))
        return p
    return pose


def quad_toss(rig: Rig, base, power: float = 1.0) -> Motion:
    """Head down, a shove forward, and the tusks thrown up and aside."""
    legs = quad_legs(rig)

    def pose(t: float) -> Pose:
        p = base(t)
        p.move(0, keys(t, (0, 0), (0.24, -0.06), (0.4, 0.03), (0.75, 0)) * power,
               keys(t, (0, 0), (0.24, -0.07), (0.38, 0.17), (0.75, 0)) * power)
        p.spread(BACK, keys(t, (0, 0), (0.24, 9), (0.42, -11), (0.75, 0)))
        p.spread(NECK, keys(t, (0, 0), (0.24, 25), (0.42, -26), (0.75, 0)), keys(t, (0.3, 0), (0.44, 18), (0.75, 0)))
        p.turn("Head", keys(t, (0, 0), (0.24, 16), (0.42, -26), (0.75, 0)), 0, keys(t, (0.3, 0), (0.44, -22), (0.75, 0)))
        p.turn("Jaw", keys(t, (0.28, 0), (0.42, 15), (0.7, 0)))
        p.spread(TAIL, keys(t, (0, 0), (0.4, 22), (0.75, 0)))
        p.plant(legs, base(t))
        return p
    return pose


def quad_hit(rig: Rig, base, power: float = 1.0) -> Motion:
    legs = quad_legs(rig)

    def pose(t: float) -> Pose:
        p = base(t)
        k = keys(t, (0, 0), (0.1, 1), (0.42, 0)) * power
        p.move(-0.02 * k, -0.045 * k, -0.08 * k)
        p.spread(BACK, 4 * k, -7 * k, 4 * k)
        p.spread(NECK, -14 * k, 20 * k, 0)
        p.turn("Head", 10 * k, 12 * k, 14 * k)
        p.turn("Jaw", 20 * k)
        p.spread(TAIL, 26 * k, 14 * k)
        p.plant(legs, base(t))
        return p
    return pose


def quad_death(rig: Rig, base, low: bool = False) -> Motion:
    """The legs give, and it goes over onto its side. A low, broad beast rolls right over."""
    legs = quad_legs(rig)

    def end(base_pose: Pose, k: float, slump: float) -> Pose:
        p = base_pose
        if low:
            p.turn(p.rig.root, 0, 0, 164 * k)
            p.spread(BACK, 0, 8 * k)
            p.spread(NECK, -8 * k, 18 * k)
            p.turn("Head", -6 * k, 14 * k, 8 * k)
            p.turn("Jaw", 17 * k)
            for side, s in SIDES:
                for i, e in enumerate(("Front", "Mid", "Hind")):
                    p.turn(f"{side}{e}UpLeg", 0, (12 - 12 * i) * s * k, (-14 - 6 * i) * s * k)
                    p.turn(f"{side}{e}Leg", 0, 0, -38 * s * k)
                    p.turn(f"{side}{e}Foot", 40 * k)
            p.spread(TAIL, -4 * k, -48 * k)
        else:
            p.turn(p.rig.root, 0, 0, 86 * k)
            p.spread(BACK, 6 * k, 0, 4 * k)
            p.spread(NECK, 18 * k, 0, 13 * k)
            p.turn("Head", 8 * k, 0, 6 * k)
            p.turn("Jaw", 13 * k)
            for side, s in SIDES:
                droop = 9.0 if s > 0 else -4.0  # (the upper legs fall toward the lower)
                p.turn(f"{side}FrontUpLeg", -22 * k + 7 * s * k, 0, droop * k)
                p.turn(f"{side}FrontElbow", 16 * k)
                p.turn(f"{side}FrontLeg", 14 * k)
                p.turn(f"{side}HindUpLeg", 20 * k - 8 * s * k, 0, droop * k)
                p.turn(f"{side}HindLeg", 14 * k)
                p.turn(f"{side}HindHock", -10 * k)
                # A dragon's wings: the lower one is folded under it, the upper falls open across its side.
                p.turn(f"{side}Wing", 0, 0, (-30 if s > 0 else 26) * k)
            p.spread(TAIL, -4 * k, 10 * k, 10 * k)
        return p

    def pose(t: float) -> Pose:
        buckle = keys(t, (0, 0), (0.24, 1))
        fall = ease((t - 0.16) / 0.62) if t > 0.16 else 0.0
        bounce = keys(t, (0.76, 0), (0.86, 1), (1.0, 0))
        if fall <= 0.0:
            p = base(t)
            p.move(0, -0.13 * buckle, 0)
            p.spread(NECK, -16 * buckle)
            p.plant(legs, base(t))
            return p
        p = end(base(t), fall ** 1.3, 0.0)
        if not low:
            p.turn("Head", -5 * bounce)
        p.rest_on_ground(lying=fall)
        if fall < 0.35:  # out of the buckled stance without a jump
            q = base(t)
            q.move(0, -0.13 * buckle, 0)
            q.spread(NECK, -16 * buckle)
            q.plant(legs, base(t))
            q.mix(p, ease(fall / 0.35))
            return q
        return p
    return pose


# ------------------------------------------------------------------------------------------------ birds and the bat


def _open_wings(p: Pose, k: float, beat: float) -> None:
    """Half opens folded wings and beats them: what a standing bird does as it strikes or starts back."""
    for side, s in SIDES:
        p.turn(f"{side}Wing", 0, 26 * s * k, (46 + 24 * beat) * s * k)
        p.turn(f"{side}WingElbow", 0, 18 * s * k, 10 * s * k)


def bird_peck(rig: Rig, base, wings: float = 1.0) -> Motion:
    legs = quad_legs(rig, ("Hind",))

    def pose(t: float) -> Pose:
        p = base(t)
        p.move(0, keys(t, (0, 0), (0.2, 0.03), (0.36, -0.05), (0.65, 0)), keys(t, (0, 0), (0.2, -0.05), (0.34, 0.13), (0.65, 0)))
        p.turn("Hips", keys(t, (0, 0), (0.2, -13), (0.34, 26), (0.65, 0)))
        p.spread(["Neck"], keys(t, (0, 0), (0.2, -24), (0.34, 34), (0.65, 0)))
        p.turn("Head", keys(t, (0, 0), (0.2, 8), (0.34, -16), (0.65, 0)))
        p.turn("Jaw", keys(t, (0, 0), (0.26, 26), (0.36, 0)))
        _open_wings(p, wings * keys(t, (0, 0), (0.2, 1), (0.4, 0.8), (0.65, 0)), keys(t, (0.12, -1), (0.24, 1), (0.36, -1), (0.5, 0)))
        p.plant(legs, base(t))
        return p
    return pose


def bird_talons(rig: Rig, base) -> Motion:
    """Up off the ground on beating wings, both feet first."""
    def pose(t: float) -> Pose:
        p = base(t)
        up = keys(t, (0, 0), (0.12, -0.05), (0.32, 0.34), (0.48, 0.24), (0.75, 0))
        p.move(0, up, keys(t, (0, 0), (0.3, 0.06), (0.44, 0.2), (0.75, 0)))
        p.turn("Hips", keys(t, (0, 0), (0.12, 10), (0.34, -32), (0.5, -20), (0.75, 0)))
        k = keys(t, (0.1, 0), (0.34, 1), (0.5, 0.8), (0.75, 0))
        for side, _s in SIDES:
            p.turn(f"{side}HindUpLeg", -46 * k)
            p.turn(f"{side}HindLeg", -22 * k)
            p.turn(f"{side}HindFoot", 34 * k)
            p.turn(f"{side}HindToe", -30 * k)
        p.turn("Neck", 22 * k)
        p.turn("Jaw", 20 * k)
        _open_wings(p, keys(t, (0, 0), (0.14, 1), (0.6, 0.9), (0.75, 0)), keys(t, (0.1, 1), (0.22, -1), (0.34, 1), (0.46, -1), (0.6, 0.6)))
        return p
    return pose


def bird_hit(rig: Rig, base) -> Motion:
    legs = quad_legs(rig, ("Hind",))

    def pose(t: float) -> Pose:
        p = base(t)
        k = keys(t, (0, 0), (0.1, 1), (0.4, 0))
        p.move(0, -0.04 * k, -0.06 * k)
        p.turn("Hips", -15 * k, 9 * k, 6 * k)
        p.turn("Neck", -12 * k, 16 * k)
        p.turn("Jaw", 24 * k)
        _open_wings(p, 0.7 * k, 0.3)
        p.plant(legs, base(t))
        return p
    return pose


def bird_death(rig: Rig, base) -> Motion:
    """Over backward, wings out, feet in the air."""
    def pose(t: float) -> Pose:
        p = base(t)
        k = ease(t / 0.62)
        p.turn("Hips", -104 * k, 0, 14 * k)
        p.turn("Neck", 26 * k, 18 * k)
        p.turn("Head", 12 * k, 20 * k)
        p.turn("Jaw", 16 * k)
        p.spread(["Tail", "TailTip"], 22 * k)
        for side, s in SIDES:
            p.turn(f"{side}Wing", 0, 30 * s * k, (62 if s > 0 else 48) * s * k)
            p.turn(f"{side}WingElbow", 0, 22 * s * k, 12 * s * k)
            curl = k * (1.0 if s > 0 else 0.7)
            p.turn(f"{side}HindUpLeg", -24 * curl)
            p.turn(f"{side}HindLeg", 40 * curl)
            p.turn(f"{side}HindFoot", 30 * curl)
        flutter = keys(t, (0.3, 0), (0.62, 1), (0.95, 0)) * (1 if int(t * 12) % 2 else -1) * 5
        p.turn("LeftWing", 0, 0, flutter)
        p.rest_on_ground(keys(t, (0, 0), (0.2, 0.1), (0.55, 0)) * rig.unit if 0 < t < 0.55 else 0.0, k)
        return p
    return pose


def flier_bite(rig: Rig, base) -> Motion:
    def pose(t: float) -> Pose:
        p = base(t)
        p.move(0, keys(t, (0, 0), (0.2, 0.12), (0.36, -0.12), (0.65, 0)), keys(t, (0, 0), (0.2, -0.12), (0.36, 0.36), (0.65, 0)))
        p.turn("Hips", keys(t, (0, 0), (0.2, -22), (0.36, 26), (0.65, 0)))
        p.turn("Neck", keys(t, (0, 0), (0.2, -10), (0.36, 14), (0.65, 0)))
        p.turn("Jaw", keys(t, (0, 0), (0.3, 36), (0.4, 0)))
        return p
    return pose


def flier_rake(rig: Rig, base) -> Motion:
    def pose(t: float) -> Pose:
        p = base(t)
        k = keys(t, (0, 0), (0.3, 1), (0.42, 0.9), (0.7, 0))
        p.move(0, keys(t, (0, 0), (0.18, 0.18), (0.4, 0.02), (0.7, 0)), keys(t, (0, 0), (0.18, -0.06), (0.4, 0.3), (0.7, 0)))
        p.turn("Hips", -40 * k)
        p.turn("Neck", 26 * k)
        p.turn("Jaw", 24 * k)
        for side, _s in SIDES:
            p.turn(f"{side}HindUpLeg", -50 * k)
            p.turn(f"{side}HindLeg", keys(t, (0, 0), (0.24, 46), (0.38, -18), (0.7, 0)))
        return p
    return pose


def flier_hit(rig: Rig, base) -> Motion:
    def pose(t: float) -> Pose:
        p = base(t)
        k = keys(t, (0, 0), (0.1, 1), (0.42, 0))
        p.move(-0.04 * k, -0.1 * k, -0.15 * k)
        p.turn("Hips", -18 * k, 16 * k, 20 * k)
        p.turn("Jaw", 26 * k)
        return p
    return pose


def flier_death(rig: Rig, base, tip: float = 5.0) -> Motion:
    """Its wings give, it drops, and lies sprawled on its belly where it fell. `tip`: how far forward it has to go over to
    lie on it (little for a bat, all the way for a harpy, which flies upright)."""
    held = base(0.0)
    above = min(p[1] for p in held.points())

    def tall(p: Pose) -> float:
        ys = [q[1] for q in p.points()]
        return max(ys) - min(ys)
    flat = min((base(i / 24.0) for i in range(24)), key=tall)  # the beat's flattest moment

    def pose(t: float) -> Pose:
        p = held.copy()
        k = ease(t / 0.5)
        p.mix(flat, k)
        p.loc[rig.root] = held.loc[rig.root]
        p.turn("Hips", keys(t, (0, 0), (0.22, -16 + tip * 0.3), (0.5, tip)), 16 * k, keys(t, (0, 0), (0.22, 24), (0.5, 7)))
        p.spread(NECK, (10 - tip * 0.35) * k, 22 * k)
        p.turn("Head", -tip * 0.35 * k, 0, 22 * k)
        p.turn("Jaw", 16 * k)
        for side, s in SIDES:
            p.turn(f"{side}Wing", -max(0.0, tip - 10.0) * k)  # (its wings lie flat, whichever way it held them)
            p.turn(f"{side}HindUpLeg", (34 - tip * 0.3) * k, 0, 14 * s * k)
            p.turn(f"{side}HindLeg", 20 * k)
        p.rest_on_ground(above * max(0.0, 1.0 - (t / 0.5) ** 2), k)
        return p
    return pose


# ------------------------------------------------------------------------------------------------ many legs


def bug_bite(rig: Rig, base, power: float = 1.0) -> Motion:
    """A crouch, then the whole body thrown forward onto fangs or mandibles."""
    legs = bug_legs(rig)

    def pose(t: float) -> Pose:
        p = base(t)
        p.move(0, keys(t, (0, 0), (0.2, -0.05), (0.32, 0.05), (0.42, -0.03), (0.65, 0)) * power,
               keys(t, (0, 0), (0.2, -0.09), (0.34, 0.15), (0.65, 0)) * power)
        p.turn("Hips", keys(t, (0, 0), (0.2, -9), (0.34, 10), (0.65, 0)) * power)
        p.turn("Head", keys(t, (0, 0), (0.2, -14), (0.34, 14), (0.65, 0)) * power)
        for b in ("Abdomen", "Gaster"):
            p.turn(b, keys(t, (0, 0), (0.2, 10), (0.34, -10), (0.65, 0)) * power)
        for side, s in SIDES:
            p.turn(f"{side}Mandible", 0, keys(t, (0, 0), (0.24, 24), (0.34, -7), (0.6, 0)) * s)
            p.turn(f"{side}Fang", keys(t, (0, 0), (0.24, -38), (0.34, 14), (0.6, 0)))
            p.turn(f"{side}Pedipalp", keys(t, (0, 0), (0.22, -34), (0.36, 12), (0.65, 0)))
            p.turn(f"{side}Antenna", keys(t, (0, 0), (0.24, -20), (0.65, 0)))
        p.plant(legs, base(t))
        return p
    return pose


def bug_rear(rig: Rig, base, power: float = 1.0) -> Motion:
    """Rears with the front pair of legs up, and stabs down with both."""
    front = ("LeftLeg1Tip", "RightLeg1Tip")
    others = [leg for leg in bug_legs(rig) if leg[1] not in front]

    def pose(t: float) -> Pose:
        p = base(t)
        p.move(0, keys(t, (0, 0), (0.26, 0.05), (0.42, -0.02), (0.75, 0)), keys(t, (0, 0), (0.26, -0.05), (0.42, 0.1), (0.75, 0)))
        p.turn("Hips", keys(t, (0, 0), (0.26, -20), (0.42, 5), (0.75, 0)) * power)
        for side, s in SIDES:
            p.turn(f"{side}Leg1Hip", keys(t, (0, 0), (0.26, -58), (0.42, -4), (0.75, 0)), 0, keys(t, (0, 0), (0.26, 12), (0.42, 0)) * s)
            p.turn(f"{side}Leg1Knee", keys(t, (0, 0), (0.26, -26), (0.42, 4), (0.75, 0)))
            p.turn(f"{side}Fang", keys(t, (0, 0), (0.26, -34), (0.44, 10), (0.7, 0)))
            p.turn(f"{side}Mandible", 0, keys(t, (0, 0), (0.26, 22), (0.44, -6), (0.7, 0)) * s)
            p.turn(f"{side}Pedipalp", keys(t, (0, 0), (0.26, -30), (0.44, 8), (0.75, 0)))
        p.plant(others, base(t))
        return p
    return pose


def bug_hit(rig: Rig, base) -> Motion:
    legs = bug_legs(rig)

    def pose(t: float) -> Pose:
        p = base(t)
        k = keys(t, (0, 0), (0.09, 1), (0.4, 0))
        p.move(0, -0.06 * k, -0.08 * k)
        p.turn("Hips", -7 * k, 8 * k, 7 * k)
        p.turn("Head", 12 * k, 10 * k)
        for side, _s in SIDES:
            p.turn(f"{side}Antenna", 26 * k)
        p.plant(legs, base(t))
        return p
    return pose


def bug_death(rig: Rig, base) -> Motion:
    """Over onto its back, and the legs curl in."""
    def pose(t: float) -> Pose:
        p = base(t)
        k = ease(t / 0.55)
        curl = ease((t - 0.3) / 0.7) if t > 0.3 else 0.0
        jump = keys(t, (0, 0), (0.24, 0.16), (0.52, 0))
        p.turn("Hips", 0, 14 * k, 172 * k)
        for n in range(1, 11):
            for side, s in SIDES:
                hip, knee = f"{side}Leg{n}Hip", f"{side}Leg{n}Knee"
                if not rig.has(hip):
                    continue
                uneven = 1.0 + 0.14 * ((n * 7 + (3 if s > 0 else 0)) % 5 - 2) / 2
                p.turn(hip, 0, 0, -28 * s * curl * uneven)
                p.turn(knee, 0, 0, -48 * s * curl * uneven)
        for side, s in SIDES:
            p.turn(f"{side}Mandible", 0, 12 * s * curl)
            p.turn(f"{side}Antenna", 0, 0, 20 * s * curl)
            p.turn(f"{side}ClawShoulder", 0, 20 * s * curl, 18 * s * curl)
        p.rest_on_ground(jump * rig.unit, k)
        return p
    return pose


def crab_snap(rig: Rig, base, both: bool = False) -> Motion:
    legs = bug_legs(rig)
    seconds = 0.65

    def pose(t: float) -> Pose:
        p = base(t)
        p.move(0, keys(t, (0, 0), (0.22, 0.05), (0.36, -0.02), (seconds, 0)), keys(t, (0, 0), (0.22, -0.05), (0.36, 0.12), (seconds, 0)))
        p.turn("Hips", keys(t, (0, 0), (0.22, -10), (0.36, 7), (seconds, 0)))
        for side, s in SIDES:
            if not both and s > 0:
                continue
            p.turn(f"{side}ClawShoulder", keys(t, (0, 0), (0.22, -30), (0.36, 6), (seconds, 0)), keys(t, (0, 0), (0.22, 24), (0.36, -16), (seconds, 0)) * s)
            p.turn(f"{side}ClawElbow", keys(t, (0, 0), (0.22, -16), (0.36, 8), (seconds, 0)), keys(t, (0, 0), (0.22, 16), (0.36, -12), (seconds, 0)) * s)
            p.turn(f"{side}ClawFinger", keys(t, (0, 0), (0.24, -30), (0.36, 5), (0.46, 0)))
        p.plant(legs, base(t))
        return p
    return pose


def long_bug_strike(rig: Rig, base) -> Motion:
    """A centipede lifts its front end off the ground and drives it down."""
    raised = {f"{s}Leg{n}Tip" for s in ("Left", "Right") for n in range(1, 5)}
    others = [leg for leg in bug_legs(rig) if leg[1] not in raised]

    def pose(t: float) -> Pose:
        p = base(t)
        k = keys(t, (0, 0), (0.28, 1), (0.42, -0.06), (0.75, 0))
        p.move(0, 0, keys(t, (0, 0), (0.28, -0.05), (0.42, 0.16), (0.75, 0)))
        p.turn("Spine", -20 * k)
        p.turn("Chest", -24 * k)
        p.turn("Head", 32 * k)
        for side, s in SIDES:
            p.turn(f"{side}Fang", 0, keys(t, (0, 0), (0.28, 28), (0.42, -8), (0.7, 0)) * s)
            p.turn(f"{side}Antenna", -16 * k)
            for n in range(1, 5):
                p.turn(f"{side}Leg{n}Hip", 0, 0, (-16 if n % 2 else -8) * s * max(0.0, k))
        p.plant(others, base(t))
        return p
    return pose


def long_bug_death(rig: Rig, base) -> Motion:
    def pose(t: float) -> Pose:
        p = base(t)
        k = ease(t / 0.8)
        p.turn("Hips", 0, 0, 168 * k)
        for i, b in enumerate(("Spine", "Chest", "Head")):
            p.turn(b, -5 * k, (20 if i % 2 else -24) * k)
        for b in ("Body", "Tail"):
            p.turn(b, -5 * k, 20 * k)
        for n in range(1, 11):
            for side, s in SIDES:
                p.turn(f"{side}Leg{n}Hip", 0, 0, -(14 + 8 * (n % 3)) * s * k)
                p.turn(f"{side}Leg{n}Knee", 0, 0, -40 * s * k)
        p.rest_on_ground(keys(t, (0, 0), (0.3, 0.05), (0.7, 0)) * rig.unit, k)
        return p
    return pose


# ------------------------------------------------------------------------------------------------ gathering for a blow
#
# What it does for as long as it casts, or as the ground is marked before a great blow falls: loops of a second, held at
# the top of the movement, so that one sees it coming.


def quad_windup(rig: Rig, base, power: float = 1.0) -> Motion:
    """Gathered on its haunches, head drawn back, jaws open and shaking; a dragon's wings go up."""
    legs = quad_legs(rig)

    def pose(t: float) -> Pose:
        p = base(0.0)
        slow, quick = wave(t, 1.0), wave(t, 0.25)
        p.move(0, (-0.07 + 0.012 * slow) * power, -0.1 * power)
        p.turn(rig.root, -7 * power)
        p.spread(NECK, (-24 + 3 * slow) * power, 2 * quick)
        p.turn("Head", (15 - 2 * slow) * power, 3 * quick)
        p.turn("Jaw", 30 + 5 * slow)
        for side, s in SIDES:
            p.turn(f"{side}Ear", -26)
            p.turn(f"{side}Wing", 0, 0, (24 + 7 * slow) * s)
        p.spread(TAIL, 14, 9 * slow)
        p.plant(legs, base(0.0))
        return p
    return pose


def bird_windup(rig: Rig, base) -> Motion:
    """Drawn up tall, screaming, its wings held open and beating."""
    legs = quad_legs(rig, ("Hind",))

    def pose(t: float) -> Pose:
        p = base(0.0)
        slow, beat = wave(t, 1.0), wave(t, 0.5)
        p.move(0, 0.02 + 0.012 * beat, -0.03)
        p.turn("Hips", -15 + 2 * slow)
        p.turn("Neck", -12 + 4 * slow, 5 * slow)
        p.turn("Head", 10)
        p.turn("Jaw", 26 + 4 * beat)
        _open_wings(p, 1.0, 0.7 * beat)
        p.plant(legs, base(0.0))
        return p
    return pose


def flier_windup(rig: Rig, base, seconds: float) -> Motion:
    """Reared back in the air with its feet out in front. One beat of its wings (`seconds`) long, or it would not loop."""
    def pose(t: float) -> Pose:
        p = base(t)
        slow = wave(t, seconds)
        p.turn("Hips", -20 + 3 * slow)
        p.spread(NECK, -10 + 3 * slow)
        p.turn("Head", 14)
        p.turn("Jaw", 28 + 4 * slow)
        for side, _s in SIDES:
            p.turn(f"{side}HindUpLeg", -30)
            p.turn(f"{side}HindLeg", -12)
        return p
    return pose


def bug_windup(rig: Rig, base, lift: float = 1.0) -> Motion:
    """Front end up, the first legs spread and shaking, fangs and claws open."""
    raised = {f"{side}Leg{n}Tip" for side, _ in SIDES for n in ((1, 2, 3) if rig.has("LeftLeg9Tip") else (1,))}
    others = [leg for leg in bug_legs(rig) if leg[1] not in raised]
    long = rig.has("LeftLeg9Tip")

    def pose(t: float) -> Pose:
        p = base(0.0)
        slow, quick = wave(t, 1.0), wave(t, 0.25)
        if long:  # (a centipede lifts its fore part only)
            p.turn("Spine", (-16 + 2 * slow) * lift)
            p.turn("Chest", (-20 + 2 * slow) * lift)
            p.turn("Head", 26 * lift)
        else:
            p.move(0, 0.04 * lift, -0.05 * lift)
            p.turn("Hips", (-17 + 2 * slow) * lift)
            p.turn("Abdomen", 8 * slow)
        for side, s in SIDES:
            shake = 6 * quick * s
            if not long and not rig.has("LeftClawShoulder"):
                p.turn(f"{side}Leg1Hip", -52 + shake, 0, 12 * s)
                p.turn(f"{side}Leg1Knee", -24 + shake)
            p.turn(f"{side}Fang", -30 + 5 * quick, 20 * s if long else 0)
            p.turn(f"{side}Mandible", 0, (20 + 5 * quick) * s)
            p.turn(f"{side}Pedipalp", -26 + 6 * quick * s)
            p.turn(f"{side}Antenna", -14 + 6 * slow * s)
            p.turn(f"{side}ClawShoulder", -30, (22 + 5 * slow) * s)
            p.turn(f"{side}ClawElbow", -14, 14 * s)
            p.turn(f"{side}ClawFinger", -15 + 14 * quick)
        p.plant(others, base(0.0))
        return p
    return pose
