"""How the creatures of our own stand, walk, fly and fight (Phase 67): every clip of the models tools/blender/build_beasts.py
makes, and the speed at which their feet (or bellies) match the ground. tools/gen_beast_clips.py writes them out."""
from __future__ import annotations

import math
from dataclasses import dataclass

from beast_fight import NECK, SIDES, TAIL, quad_legs
from beast_rig import Motion, Pose, Rig, add, ease, keys, q_axis, q_mul, wave

# ------------------------------------------------------------------------------------------------ steps


@dataclass
class Gait:
    """A cycle of steps: each foot is on the ground for `duty` of it, and carried `stride` metres back meanwhile."""
    seconds: float
    stride: float
    lift: float
    duty: float
    phases: dict[str, float]

    @property
    def speed(self) -> float:
        return self.stride / (self.duty * self.seconds)

    def foot(self, name: str, t: float) -> tuple[float, float, float]:
        """(height, forward, how far through its swing: 0 on the ground)."""
        u = (t / self.seconds + self.phases[name]) % 1.0
        if u < self.duty:
            return 0.0, self.stride * (0.5 - u / self.duty), 0.0
        v = (u - self.duty) / (1.0 - self.duty)
        return self.lift * math.sin(v * math.pi), self.stride * (ease(v) - 0.5), math.sin(v * math.pi)


def step(p: Pose, legs: list[tuple[list[str], str]], gait: Gait, t: float, at: Pose, toe: float = 28.0) -> None:
    """Puts each foot where the gait has it, measured from where it stands in `at`."""
    there = at.world()
    for chain, foot in legs:
        up, along, swing = gait.foot(foot, t)
        p.reach(chain, foot, add(there[foot][0], (0.0, up, along)))
        p.face(foot, q_mul(q_axis((1, 0, 0), toe * swing), there[foot][1]))


def biped_legs(_rig: Rig) -> list[tuple[list[str], str]]:
    return [([f"{side}UpLeg", f"{side}Leg"], f"{side}Foot") for side, _ in SIDES]


# ------------------------------------------------------------------------------------------------ serpents

COILS = [f"Coil{i}" for i in range(1, 11)]
FORE = [f"Fore{i}" for i in range(1, 6)]
REARED = (-38.0, -30.0, 12.0, 22.0, 20.0, 14.0)  # Fore1-5 and the head: up off the ground, looking level
COBRA = (-50.0, -32.0, 4.0, 18.0, 30.0, 30.0)
STRUCK = (-16.0, -6.0, 2.0, 8.0, 8.0, 4.0)       # the same, thrown out straight ahead


class Serpent:
    def __init__(self, rig: Rig, reared: tuple = REARED) -> None:
        self.rig, self.reared = rig, reared

    def _lie(self, p: Pose, bend, swing: float = 0.0) -> None:
        """Bends the trail along headings bend(i), i segments behind the hips, and the front along bend(-i)."""
        p.turn("Hips", 0, bend(0))
        for i, b in enumerate(COILS, 1):
            p.turn(b, 0, bend(i) - bend(i - 1))
        last = bend(0)
        for i, b in enumerate(FORE, 1):
            h = bend(-i) * (1 - i / 6)
            p.turn(b, 0, h - last)
            last = h
        p.turn("Head", 0, swing - last)

    def _rise(self, p: Pose, angles: tuple, k: float = 1.0) -> None:
        for b, a in zip(FORE + ["Head"], angles):
            p.turn(b, a * k)

    def _still(self, t: float) -> Pose:
        """At rest: the trail thrown in curves, the front reared and swaying."""
        p = Pose(self.rig)
        self._lie(p, lambda i: (62 * math.sin(math.tau * i / 5.4) * min(1.0, i / 3) if i > 0 else 0.0) + 2.5 * wave(t, 3.0, i * 0.1))
        self._rise(p, self.reared, 1.0 + 0.04 * wave(t, 3.0))
        p.turn("Fore2", 0, 5 * wave(t, 3.0, 0.2))
        p.turn("Fore4", 0, -5 * wave(t, 3.0, 0.2))
        return p

    def idle(self, t: float) -> Pose:
        p = self._still(t)
        p.turn("Jaw", 2 + 2 * wave(t, 1.5))
        return p

    def slither(self, seconds: float, wide: float, up: float) -> Motion:
        def pose(t: float) -> Pose:
            p = Pose(self.rig)
            self._lie(p, lambda i: wide * math.sin(math.tau * (t / seconds - i / 5.5)))
            self._rise(p, self.reared, up)
            w = p.world()
            mid = sum(w[b][0][0] for b in COILS) / len(COILS)
            x, y, z = p.loc["Hips"]
            p.loc["Hips"] = (x - mid, y, z)
            return p
        return pose

    @staticmethod
    def speed(seconds: float, wide: float) -> float:
        """A wave runs back along the body as fast as the body goes forward."""
        a = math.radians(wide)
        return 5.5 * 0.17 * (1 - a * a / 4) / seconds

    def strike(self, t: float) -> Pose:
        p = self._still(0.0)
        back = keys(t, (0, 0), (0.24, 1), (0.36, 0))
        out = keys(t, (0.22, 0), (0.36, 1), (0.46, 0.9), (0.75, 0))
        for b, a, s in zip(FORE + ["Head"], self.reared, STRUCK):
            p.turn(b, (s - a) * out)
        p.turn("Fore1", -14 * back)
        p.turn("Fore3", 22 * back)
        p.turn("Head", -10 * back)
        p.move(0, 0, 0.32 * out - 0.1 * back)
        p.turn("Jaw", keys(t, (0.1, 0), (0.3, 58), (0.37, 50), (0.42, 4), (0.75, 0)))
        p.turn("Head", keys(t, (0.2, 0), (0.33, -26), (0.42, 6), (0.75, 0)))
        return p

    def lash(self, t: float) -> Pose:
        """Rears to its full height, hissing, and whips across."""
        p = self._still(0.0)
        up = keys(t, (0, 0), (0.28, 1), (0.44, -0.5), (0.8, 0))
        p.turn("Fore1", -18 * up)
        p.turn("Fore2", -8 * up)
        p.turn("Fore5", 16 * up)
        side = keys(t, (0, 0), (0.28, 30), (0.44, -34), (0.8, 0))
        p.spread(FORE[1:4], 0, side)
        p.move(0, 0, keys(t, (0, 0), (0.28, -0.06), (0.44, 0.2), (0.8, 0)))
        p.turn("Jaw", keys(t, (0, 0), (0.2, 48), (0.42, 40), (0.5, 4), (0.8, 0)))
        p.spread(COILS[5:], 0, keys(t, (0, 0), (0.28, -40), (0.44, 50), (0.8, 0)))
        return p

    def windup(self, t: float) -> Pose:
        """Held at its full height, hissing and swaying, its tail lashing."""
        p = self._still(0.0)
        slow = wave(t, 1.0)
        p.turn("Fore1", -17 + 2 * slow)
        p.turn("Fore2", -8)
        p.turn("Fore5", 16)
        p.spread(FORE[1:4], 0, 9 * slow)
        p.turn("Head", 0, -6 * slow)
        p.turn("Jaw", 42 + 5 * wave(t, 0.5))
        p.spread(COILS[5:], 0, 26 * wave(t, 0.5))
        return p

    def hit(self, t: float) -> Pose:
        p = self._still(0.0)
        k = keys(t, (0, 0), (0.1, 1), (0.42, 0))
        p.turn("Fore1", -10 * k, 14 * k)
        p.turn("Fore3", -14 * k, 22 * k)
        p.turn("Head", 12 * k, 0, 18 * k)
        p.turn("Jaw", 36 * k)
        p.move(0, 0, -0.08 * k)
        return p

    def death(self, t: float) -> Pose:
        """Its front drops, it throws a last loop, and lies belly up."""
        p = Pose(self.rig)
        fall = ease(t / 0.4)
        roll = ease((t - 0.3) / 0.55) if t > 0.3 else 0.0
        writhe = keys(t, (0.1, 0), (0.45, 1), (0.95, 0))
        self._lie(p, lambda i: (62 * math.sin(math.tau * i / 5.4) * min(1.0, i / 3) if i > 0 else -34 * fall * math.sin(-i * 0.9))
                  + 24 * writhe * math.sin(t * 13 - i))
        self._rise(p, self.reared, 1.0 - fall)
        p.rot["Hips"] = q_mul(q_axis((0, 0, 1), 180 * roll), p.rot["Hips"])
        p.turn("Jaw", 24 * roll)
        p.rest_on_ground()
        return p

    def clips(self) -> list[tuple]:
        return [("Idle", 3.0, self.idle, True), ("Walk", 1.0, self.slither(1.0, 40, 0.45), True), ("Run", 0.6, self.slither(0.6, 46, 0.3), True),
                ("Attack", 0.75, self.strike), ("Attack2", 0.8, self.lash), ("Hit", 0.42, self.hit), ("Death", 1.0, self.death),
                ("Cast", 1.0, self.windup, True)]


# ------------------------------------------------------------------------------------------------ the basilisk

BASILISK_WALK = Gait(1.2, 0.42, 0.09, 0.66, {"LeftFrontFoot": 0.0, "RightMidFoot": 0.08, "LeftHindFoot": 0.16,
                                             "RightFrontFoot": 0.5, "LeftMidFoot": 0.58, "RightHindFoot": 0.66})
BASILISK_RUN = Gait(0.56, 0.62, 0.13, 0.5, {k: v for k, v in BASILISK_WALK.phases.items()})


def basilisk_stand(rig: Rig) -> Motion:
    def pose(t: float) -> Pose:
        p = Pose(rig)
        p.move(0, 0.008 * wave(t, 4.0), 0)
        p.spread(NECK, 2 * wave(t, 4.0, 0.2), 9 * wave(t, 8.0))
        p.turn("Head", 0, 6 * wave(t, 8.0, -0.06))
        p.turn("Jaw", 3 + 3 * wave(t, 4.0))
        p.spread(TAIL, 0, 26 * wave(t, 8.0, 0.3))
        p.plant(quad_legs(rig), rig.rest)
        return p
    return pose


def basilisk_go(rig: Rig, gait: Gait, sway: float) -> Motion:
    legs = quad_legs(rig)

    def pose(t: float) -> Pose:
        p = Pose(rig)
        w = wave(t, gait.seconds)
        p.move(0, -0.03 + 0.012 * wave(t, gait.seconds / 2), 0)
        p.turn("Hips", 0, -sway * w, 2 * w)
        p.turn("Spine", 0, sway * w)
        p.turn("Chest", 0, sway * w)
        p.turn("Neck", 0, -sway * 0.8 * w)
        p.turn("Head", 0, -sway * 0.4 * w)
        for i, b in enumerate(("Tail", "Tail1", "Tail2", "TailTip")):
            p.turn(b, 0, sway * 1.5 * wave(t, gait.seconds, -0.14 * (i + 1)))
        step(p, legs, gait, t, rig.rest)
        return p
    return pose


# ------------------------------------------------------------------------------------------------ the heron

HERON_WALK = Gait(1.1, 0.5, 0.14, 0.6, {"LeftHindFoot": 0.0, "RightHindFoot": 0.5})
HERON_RUN = Gait(0.5, 0.72, 0.2, 0.46, dict(HERON_WALK.phases))
NECK_S = ["Neck", "Neck1", "Neck2"]


def heron_stand(rig: Rig) -> Motion:
    def pose(t: float) -> Pose:
        p = Pose(rig)
        p.move(0, 0.004 * wave(t, 3.0), 0)
        look = keys(t % 6.0, (0, 0), (1.6, 0), (1.9, 30), (3.2, 30), (3.5, -22), (4.8, -22), (5.2, 0))
        p.spread(["Neck2", "Head"], 0, look)
        p.turn("Neck1", 3 * wave(t, 3.0))
        p.turn("Neck2", -3 * wave(t, 3.0))
        p.plant(quad_legs(rig, ("Hind",)), rig.rest)
        return p
    return pose


def heron_go(rig: Rig, gait: Gait, lean: float, wings: float) -> Motion:
    legs = quad_legs(rig, ("Hind",))

    def pose(t: float) -> Pose:
        p = Pose(rig)
        bob = wave(t, gait.seconds / 2)
        p.move(0, -0.03 + 0.012 * bob, 0)
        p.turn("Hips", lean, 0, 2 * wave(t, gait.seconds))
        p.turn("Neck", -lean * 0.3 + 7 * bob)
        p.turn("Neck1", -9 * bob)
        p.turn("Head", -lean * 0.5 + 2 * bob)
        for side, s in SIDES:
            p.turn(f"{side}Wing", 0, 0, (34 + 26 * wave(t, gait.seconds / 2, 0.1)) * wings * s)
        step(p, legs, gait, t, rig.rest, 44)
        return p
    return pose


def heron_stab(rig: Rig, base) -> Motion:
    """The neck folds back on itself, and the bill goes out like a spear."""
    legs = quad_legs(rig, ("Hind",))

    def pose(t: float) -> Pose:
        p = base(0.0)
        cock = keys(t, (0, 0), (0.26, 1), (0.35, 0))
        out = keys(t, (0.24, 0), (0.36, 1), (0.44, 0.95), (0.75, 0))
        p.turn("Hips", 14 * out - 5 * cock)
        p.turn("Neck", 34 * out - 28 * cock)
        p.turn("Neck1", 46 * out - 10 * cock)
        p.turn("Neck2", -22 * out + 34 * cock)
        p.turn("Head", -40 * out + 6 * cock)
        p.turn("Jaw", keys(t, (0.2, 0), (0.32, 14), (0.38, 0)))
        p.move(0, -0.04 * out, 0.08 * out)
        for side, s in SIDES:
            p.turn(f"{side}Wing", 0, 0, 24 * s * (cock + out))
        p.plant(legs, base(0.0))
        return p
    return pose


def heron_death(rig: Rig, base) -> Motion:
    """The long legs fold, and it goes down on its side with its neck stretched out."""
    legs = quad_legs(rig, ("Hind",))

    def pose(t: float) -> Pose:
        p = base(0.0)
        buckle, fall = keys(t, (0, 0), (0.28, 1)), (ease((t - 0.18) / 0.6) if t > 0.18 else 0.0)
        p.move(0, -0.24 * buckle, 0)
        p.spread(NECK_S, 14 * buckle)
        p.plant(legs, base(0.0))
        if fall <= 0.0:
            return p
        q = base(0.0)
        q.turn("Hips", 6, 0, 86)
        for b, rx, rz in (("Neck", 34, 4), ("Neck1", 46, 5), ("Neck2", -34, 5), ("Head", -8, 4)):
            q.turn(b, rx, 0, rz)
        q.turn("Jaw", 12)
        for side, s in SIDES:
            q.turn(f"{side}Wing", 0, 0, (30 if s > 0 else 10) * s)
            q.turn(f"{side}HindUpLeg", 26 if s > 0 else 44, 0, 4)
            q.turn(f"{side}HindLeg", 34 if s > 0 else 12)
            q.turn(f"{side}HindFoot", 50)
        p.mix(q, fall)
        p.rest_on_ground()
        return p
    return pose


# ------------------------------------------------------------------------------------------------ on the wing


def fly(rig: Rig, seconds: float, sweep: float, lean: float, bob: float) -> Motion:
    """Held up by its wings: they come down fast and rise folding, the body going the other way."""
    def pose(t: float) -> Pose:
        p = Pose(rig)
        u = (t / seconds) % 1.0
        # Down in two fifths of the beat, up in the rest: +1 with the wings high, -1 with them low.
        beat = math.cos(math.pi * u / 0.4) if u < 0.4 else -math.cos(math.pi * (u - 0.4) / 0.6)
        late = math.cos(math.tau * (u - 0.16))
        folding = max(0.0, math.sin(math.pi * (u - 0.4) / 0.6)) if u > 0.4 else 0.0
        p.move(0, -bob * late, 0)
        p.turn("Hips", lean + 3 * late)
        p.spread(NECK, -lean * 0.45)
        p.turn("Head", -lean * 0.45 - 3 * late)
        for side, s in SIDES:
            p.turn(f"{side}Wing", 0, 8 * folding * s, (sweep * beat + 6) * s)
            p.turn(f"{side}WingElbow", 0, 20 * folding * s, (sweep * 0.45 * late - 26 * folding) * s)
            p.turn(f"{side}WingTip", 0, 24 * folding * s, (sweep * 0.55 * math.cos(math.tau * (u - 0.26))) * s)
            p.turn(f"{side}HindUpLeg", 22 + lean * 0.4 + 4 * late)
            p.turn(f"{side}HindLeg", 8 + lean * 0.3 - 5 * late)
        p.spread(TAIL, -6 * late - lean * 0.2)
        return p
    return pose


# ------------------------------------------------------------------------------------------------ two legs

GHOUL_WALK = Gait(1.15, 0.52, 0.1, 0.6, {"LeftFoot": 0.0, "RightFoot": 0.5})
GHOUL_RUN = Gait(0.58, 1.0, 0.2, 0.4, dict(GHOUL_WALK.phases))
IMP_WALK = Gait(0.8, 0.32, 0.07, 0.58, dict(GHOUL_WALK.phases))
IMP_RUN = Gait(0.42, 0.56, 0.13, 0.4, dict(GHOUL_WALK.phases))


class Biped:
    """A clawed thing on two legs; an imp has a tail, and may have wings."""

    def __init__(self, rig: Rig, walk: Gait, run: Gait, hunch: float) -> None:
        self.rig, self.walk, self.run, self.hunch = rig, walk, run, hunch
        self.legs = biped_legs(rig)

    def _trimmings(self, p: Pose, t: float, seconds: float, much: float = 1.0) -> None:
        for i, b in enumerate(("Tail", "Tail1", "Tail2", "TailTip")):
            p.turn(b, 0, 13 * much * wave(t, seconds, -0.12 * i))
        for side, s in SIDES:
            p.turn(f"{side}Wing", 0, 9 * s * wave(t, seconds / 2) * much)

    def idle(self, t: float) -> Pose:
        p = Pose(self.rig)
        b = wave(t, 3.0)
        p.move(0, -0.02 + 0.006 * b, 0)
        p.turn("Spine", 2 * b)
        p.turn("Chest", 2 * b)
        p.turn("Head", -4 * b, keys(t % 6.0, (0, 0), (2, 0), (2.3, 22), (3.4, 22), (3.7, -14), (5, -14), (5.4, 0)))
        for side, s in SIDES:
            p.turn(f"{side}Arm", -3 * b, 0, 2 * s * b)
            p.turn(f"{side}ForeArm", -7 - 3 * b)
        p.turn("Jaw", 4 + 3 * b)
        self._trimmings(p, t, 3.0)
        p.plant(self.legs, self.rig.rest)
        return p

    def go(self, gait: Gait, lean: float, arms: float) -> Motion:
        def pose(t: float) -> Pose:
            p = Pose(self.rig)
            w, twice = wave(t, gait.seconds, 0.25), wave(t, gait.seconds / 2, 0.1)
            p.move(0, -0.055 + 0.02 * twice, 0)
            p.turn("Hips", lean * 0.5, 7 * w, 3 * w)
            p.turn("Spine", lean * 0.3, -8 * w)
            p.turn("Chest", lean * 0.2, -7 * w)
            p.turn("Neck", -lean * 0.4, 5 * w)
            p.turn("Head", -lean * 0.5 + 3 * twice)
            for side, s in SIDES:
                p.turn(f"{side}Arm", arms * s * w - lean * 0.6)
                p.turn(f"{side}ForeArm", -14 - arms * 0.3 - 9 * s * w)
            self._trimmings(p, t, gait.seconds, 1.4)
            step(p, self.legs, gait, t, self.rig.rest, 34)
            return p
        return pose

    def claw(self, t: float) -> Pose:
        p = self.idle(0.0)
        turn = keys(t, (0, 0), (0.24, -26), (0.4, 30), (0.7, 0))
        p.move(0, keys(t, (0, 0), (0.24, 0.0), (0.4, -0.05), (0.7, 0)), keys(t, (0, 0), (0.24, -0.05), (0.4, 0.14), (0.7, 0)))
        p.turn("Hips", 0, turn * 0.25)
        p.turn("Spine", keys(t, (0, 0), (0.24, -7), (0.4, 11), (0.7, 0)), turn * 0.35)
        p.turn("Chest", 0, turn * 0.4)
        p.turn("Head", 0, -turn * 0.7)
        p.turn("RightArm", keys(t, (0, 0), (0.24, -118), (0.4, -58), (0.7, 0)), 0, keys(t, (0, 0), (0.24, -46), (0.4, 16), (0.7, 0)))
        p.turn("RightForeArm", keys(t, (0, 0), (0.24, -52), (0.4, -8), (0.7, 0)))
        p.turn("RightHand", keys(t, (0, 0), (0.24, -24), (0.4, 18), (0.7, 0)))
        p.turn("LeftArm", keys(t, (0, 0), (0.24, -22), (0.4, 28), (0.7, 0)), 0, 12 * keys(t, (0, 0), (0.24, 1), (0.7, 0)))
        p.turn("Jaw", keys(t, (0, 0), (0.24, 24), (0.44, 18), (0.7, 0)))
        p.spread(TAIL, 0, -turn)
        p.plant(self.legs, self.rig.rest)
        return p

    def maul(self, t: float) -> Pose:
        """Both hands high, then down, with the teeth after them."""
        p = self.idle(0.0)
        up = keys(t, (0, 0), (0.28, 1), (0.44, 0))
        down = keys(t, (0.26, 0), (0.44, 1), (0.54, 0.9), (0.8, 0))
        p.move(0, 0.02 * up - 0.07 * down, 0.17 * down - 0.05 * up)
        p.turn("Spine", 17 * down - 11 * up)
        p.turn("Chest", 14 * down - 9 * up)
        p.turn("Neck", 8 * down)
        p.turn("Head", -26 * down + 8 * up)
        p.turn("Jaw", keys(t, (0, 0), (0.28, 26), (0.42, 34), (0.5, 2), (0.8, 0)))
        for side, s in SIDES:
            p.turn(f"{side}Arm", -138 * up - 62 * down, 0, 22 * s * up - 10 * s * down)
            p.turn(f"{side}ForeArm", -40 * up - 14 * down)
            p.turn(f"{side}Hand", -20 * up + 20 * down)
            p.turn(f"{side}Wing", 0, -34 * s * up)
        p.spread(TAIL, 24 * up)
        p.plant(self.legs, self.rig.rest)
        return p

    def hit(self, t: float) -> Pose:
        p = self.idle(0.0)
        k = keys(t, (0, 0), (0.1, 1), (0.42, 0))
        p.move(0.01 * k, -0.04 * k, -0.08 * k)
        p.turn("Spine", -12 * k, 14 * k)
        p.turn("Chest", -8 * k, 10 * k)
        p.turn("Head", 16 * k, 12 * k, 12 * k)
        p.turn("Jaw", 26 * k)
        for side, s in SIDES:
            p.turn(f"{side}Arm", -34 * k, 0, 20 * s * k)
            p.turn(f"{side}ForeArm", -26 * k)
        p.plant(self.legs, self.rig.rest)
        return p

    def cast(self, t: float) -> Pose:
        p = self.idle(0.0)
        w = wave(t, 1.0)
        p.turn("Spine", -7 + 2 * w)
        p.turn("Head", -10 + 3 * w)
        p.turn("Jaw", 13 + 6 * wave(t, 0.5))
        for side, s in SIDES:
            p.turn(f"{side}Arm", -104 + 6 * w, 0, (20 + 7 * wave(t, 1.0, 0.25)) * s)
            p.turn(f"{side}ForeArm", -36 + 9 * wave(t, 0.5, 0.1 if s > 0 else 0.35))
        self._trimmings(p, t, 1.0, 1.2)
        p.plant(self.legs, self.rig.rest)
        return p

    def death(self, t: float) -> Pose:
        """The knees go, and it falls back with its arms flung out."""
        buckle, fall = keys(t, (0, 0), (0.24, 1)), (ease((t - 0.18) / 0.55) if t > 0.18 else 0.0)
        kneel = self.idle(0.0)
        kneel.move(0, -0.2 * buckle, -0.03 * buckle)
        kneel.turn("Spine", 16 * buckle)
        kneel.turn("Head", 14 * buckle)
        kneel.plant(self.legs, self.rig.rest)
        if fall <= 0.0:
            return kneel
        p = self.idle(0.0)
        # On its back a hunched thing lies on its spine: straightened out, the head rolled aside.
        p.turn("Hips", -90, 0, 5)
        p.turn("Spine", -self.hunch * 0.4)
        p.turn("Chest", -self.hunch * 0.35)
        p.turn("Neck", -self.hunch * 0.35)
        p.turn("Head", -8, 34)
        p.turn("Jaw", 24)
        for side, s in SIDES:
            p.turn(f"{side}UpLeg", 8 if s > 0 else -14, 0, 13 * s)
            p.turn(f"{side}Leg", 6 if s > 0 else 22)
            p.turn(f"{side}Foot", 24)
            p.turn(f"{side}Wing", 0, 34 * s)
        p.spread(TAIL, -10, 40)
        p.rest_on_ground(lying=1.0)
        w, size = p.world(), self.rig.height
        for side, s in SIDES:  # its hands lie on the ground, one flung out, one up by its head
            x, _y, z = w[f"{side}Arm"][0]
            p.reach([f"{side}Arm", f"{side}ForeArm"], f"{side}Hand", (x + 0.3 * size * s, 0.03 * size, z + (0.12 if s > 0 else -0.16) * size), 30)
        kneel.mix(p, fall)
        kneel.turn("Head", -7 * keys(t, (0.7, 0), (0.8, 1), (0.95, 0)))
        kneel.rest_on_ground(lying=fall)
        return kneel

    def clips(self) -> list[tuple]:
        lope = 24.0 if self.hunch > 30 else 18.0
        return [("Idle", 6.0, self.idle, True), ("Walk", self.walk.seconds, self.go(self.walk, 5, 20), True),
               ("Run", self.run.seconds, self.go(self.run, lope, 40), True), ("Attack", 0.7, self.claw), ("Attack2", 0.8, self.maul),
               ("Hit", 0.42, self.hit), ("Death", 1.0, self.death), ("Cast", 1.0, self.cast, True)]

