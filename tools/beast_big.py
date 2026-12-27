"""How the big folk and the drakes of our own move (Phase 70): giants and ogres with something heavy in the right hand, a
golem of boulders, a golem that floats, and three drakes. tools/gen_beast_clips.py writes the clips out."""
from __future__ import annotations

import math

from beast_fight import (BACK, NECK, SIDES, TAIL, flier_bite, flier_hit, flier_rake, flier_windup, quad_bite, quad_claw, quad_death,
                         quad_hit, quad_legs, quad_windup)
from beast_gaits import Gait, biped_legs, fly, step
from beast_rig import IDENTITY, Motion, Pose, Rig, Vec, add, ease, keys, q_axis, q_conj, q_mul, q_rot, q_slerp, sub, wave

TWO = {"LeftFoot": 0.0, "RightFoot": 0.5}
GIANT_WALK, GIANT_RUN = Gait(1.5, 0.78, 0.1, 0.62, TWO), Gait(0.8, 1.15, 0.16, 0.46, TWO)
STORM_WALK, STORM_RUN = Gait(1.35, 0.85, 0.1, 0.6, TWO), Gait(0.72, 1.3, 0.18, 0.42, TWO)
OGRE_WALK, OGRE_RUN = Gait(1.2, 0.5, 0.08, 0.62, TWO), Gait(0.62, 0.74, 0.13, 0.46, TWO)
GOLEM_WALK, GOLEM_RUN = Gait(1.8, 0.56, 0.11, 0.66, TWO), Gait(0.95, 0.74, 0.15, 0.54, TWO)


BASALT_WALK = Gait(1.5, 0.44, 0.08, 0.68, {"LeftHindFoot": 0.0, "LeftFrontFoot": 0.27, "RightHindFoot": 0.5, "RightFrontFoot": 0.77})
BASALT_RUN = Gait(0.78, 0.62, 0.12, 0.52, {"LeftHindFoot": 0.0, "RightFrontFoot": 0.04, "RightHindFoot": 0.5, "LeftFrontFoot": 0.54})
CINDER_WALK = Gait(1.15, 0.62, 0.11, 0.62, dict(BASALT_WALK.phases))
CINDER_RUN = Gait(0.56, 1.0, 0.2, 0.4, {"LeftHindFoot": 0.0, "RightHindFoot": 0.1, "LeftFrontFoot": 0.46, "RightFrontFoot": 0.56})


def place(p: Pose, there: dict[str, tuple]) -> None:
    """Puts bones where `there` says, in the model's space; the others go along with their parents."""
    w: dict[str, tuple] = {}
    for b in p.rig.order:
        up = p.rig.parent[b]
        at, turned = w[up] if up else ((0.0, 0.0, 0.0), IDENTITY)
        if b in there:
            p.loc[b] = q_rot(q_conj(turned), sub(there[b][0], at))
            p.rot[b] = q_mul(q_conj(turned), there[b][1])
        w[b] = (add(at, q_rot(turned, p.loc[b])), q_mul(turned, p.rot[b]))


# ------------------------------------------------------------------------------------------------ giants and ogres


class Giant:
    """Two legs and a great weight on them. What it wields lies across its right hand, pointing forward when the arm hangs:
    `carry` says how it goes with it ("low" at its side, "staff" upright, "shoulder", or "fists" for a thing with none)."""

    HOLD = {"low": (4, -34, -9, 10), "staff": (-14, -76, -8, 0), "shoulder": (-26, -104, -12, 4), "fists": (0, -12, 0, 0)}

    def __init__(self, rig: Rig, walk: Gait, run: Gait, carry: str, heavy: float = 1.0) -> None:
        self.rig, self.walk, self.run, self.carry, self.heavy = rig, walk, run, carry, heavy
        self.legs = biped_legs(rig)

    def _hold(self, p: Pose, k: float = 1.0) -> None:
        arm, fore, out, hand = self.HOLD[self.carry]
        p.turn("RightArm", arm * k, 0, out * k)
        p.turn("RightForeArm", fore * k)
        p.turn("RightHand", hand * k)

    def stand(self, t: float, hold: float = 1.0) -> Pose:
        p = Pose(self.rig)
        b, sway = wave(t, 4.0), wave(t, 8.0)
        p.move(0.012 * sway, -0.02 + 0.005 * b, 0)
        p.turn("Hips", 0, 0, -1.4 * sway)
        p.turn("Spine", 1.5 * b, 2 * sway)
        p.turn("Chest", 1.5 * b)
        p.turn("Neck", 3)
        p.turn("Head", -3 * b, keys(t % 8.0, (0, 0), (2.2, 0), (2.8, 20), (4.2, 20), (4.9, -17), (6.6, -17), (7.4, 0)))
        p.turn("Jaw", 2 + 2 * b)
        self._hold(p, hold)
        p.turn("RightArm", -1.5 * b)
        p.turn("LeftArm", -3 - 2 * b, 0, 5 + 1.5 * b)
        p.turn("LeftForeArm", -14 - 3 * b)
        p.plant(self.legs, self.rig.rest)
        return p

    def go(self, gait: Gait, lean: float, swing: float) -> Motion:
        def pose(t: float) -> Pose:
            p = Pose(self.rig)
            w, twice = wave(t, gait.seconds, 0.25), wave(t, gait.seconds / 2, 0.12)
            # The weight goes over the foot that stands, and the whole of it drops a little as each foot comes down.
            p.move(0.03 * self.heavy * wave(t, gait.seconds, 0.02), -0.045 + 0.022 * twice, 0)
            p.turn("Hips", lean * 0.5, 6 * w, 3.5 * self.heavy * wave(t, gait.seconds, 0.02))
            p.turn("Spine", lean * 0.3, -7 * w, -2.5 * self.heavy * wave(t, gait.seconds, 0.02))
            p.turn("Chest", lean * 0.2 + 1.5 * twice, -7 * w)
            p.turn("Neck", -lean * 0.4, 4 * w)
            p.turn("Head", -lean * 0.45 - 2.5 * twice, 3 * w)
            p.turn("Jaw", 3 + 0.25 * lean)
            self._hold(p)
            p.turn("RightArm", -swing * w * (0.35 if self.carry in ("shoulder", "staff") else 0.8) - lean * 0.4)
            p.turn("LeftArm", swing * w - lean * 0.5, 0, 6)
            p.turn("LeftForeArm", -20 - swing * 0.35 + 8 * w)
            step(p, self.legs, gait, t, self.rig.rest, 26)
            if self.carry == "staff":  # (the shaft stays upright, or leans forward at a run)
                p.face("RightHand", q_axis((1, 0, 0), -84 + lean * 1.6))
            return p
        return pose

    def smash(self, t: float) -> Pose:
        """Up over the head with both hands' worth of back, and down on whatever is there."""
        up, down = keys(t, (0, 0), (0.36, 1), (0.52, 0)), keys(t, (0.38, 0), (0.52, 1), (0.64, 0.95), (0.95, 0))
        p = self.stand(0.0, 1.0 - max(up, down))
        p.move(0, 0.015 * up - 0.09 * down, 0.12 * down - 0.05 * up)
        p.turn("Hips", 9 * down - 5 * up)
        p.turn("Spine", 15 * down - 11 * up, -9 * up + 7 * down)
        p.turn("Chest", 14 * down - 11 * up, -9 * up + 7 * down)
        p.turn("Head", -20 * down + 12 * up)
        p.turn("Jaw", keys(t, (0, 0), (0.36, 24), (0.56, 20), (0.9, 0)))
        fists = self.carry == "fists"
        for side, s in SIDES:
            if side == "Right" or fists:
                p.turn(f"{side}Arm", -158 * up - 62 * down, 0, 14 * s * up - 8 * s * down)
                p.turn(f"{side}ForeArm", -46 * up - 8 * down)
                p.turn(f"{side}Hand", -16 * up + 34 * down)
            else:
                p.turn("LeftArm", -52 * up + 24 * down, 0, 30 * up + 16 * down)
                p.turn("LeftForeArm", -20 * up)
        p.plant(self.legs, self.rig.rest)
        return p

    def sweep(self, t: float) -> Pose:
        """Drawn back round the right side, and across at the height of a man's chest."""
        k = keys(t, (0, 0), (0.34, 1), (0.62, 1), (0.9, 0))
        turn = keys(t, (0, 0), (0.34, -34), (0.54, 46), (0.64, 42), (0.9, 0))
        p = self.stand(0.0, 1.0 - k)
        p.move(0, -0.05 * k, 0.06 * keys(t, (0.34, 0), (0.54, 1), (0.9, 0)))
        p.turn("Hips", 3 * k, turn * 0.3)
        p.turn("Spine", 8 * k, turn * 0.35)
        p.turn("Chest", 5 * k, turn * 0.35)
        p.turn("Head", -8 * k, -turn * 0.6)
        p.turn("Jaw", 18 * k)
        p.turn("RightArm", keys(t, (0, 0), (0.34, -38), (0.54, -66), (0.9, 0)), 0, keys(t, (0, 0), (0.34, -58), (0.54, -8), (0.66, 14), (0.9, 0)))
        p.turn("RightForeArm", keys(t, (0, 0), (0.34, -30), (0.54, -8), (0.9, 0)))
        p.turn("RightHand", 46 * k)
        p.turn("LeftArm", 20 * k, 0, 26 * k)
        p.turn("LeftForeArm", -24 * k)
        p.plant(self.legs, self.rig.rest)
        return p

    def thrust(self, t: float) -> Pose:
        """The spear, straight: levelled at the hip, and out to the length of the arm."""
        k = keys(t, (0, 0), (0.26, 1), (0.52, 1), (0.8, 0))
        out = keys(t, (0.26, 0), (0.4, 1), (0.52, 0.92), (0.8, 0))
        p = self.stand(0.0, 1.0 - k)
        p.move(0, -0.06 * k, -0.07 * (k - out) + 0.24 * out)
        turn = -30 * (k - out) + 26 * out
        p.turn("Hips", 2 * k + 5 * out, turn * 0.3)
        p.turn("Spine", 8 * out, turn * 0.35)
        p.turn("Chest", 6 * out, turn * 0.35)
        p.turn("Head", -8 * out, -turn * 0.8)
        p.turn("Jaw", 18 * out)
        p.turn("RightArm", 34 * (k - out) - 74 * out, 0, -10 * k)
        p.turn("RightForeArm", -84 * (k - out) - 6 * out)
        p.turn("LeftArm", -46 * (k - out) + 30 * out, 0, 14 * k)
        p.turn("LeftForeArm", -22 * k)
        p.plant(self.legs, self.rig.rest)
        level = Pose(self.rig)
        level.rot["Hips"] = q_axis((1, 0, 0), 3.0)
        w = p.world()["RightHand"][1]
        p.face("RightHand", q_slerp(w, level.rot["Hips"], k))
        return p

    def hammer(self, t: float) -> Pose:
        """One fist round from the side, the shoulder behind it."""
        p = self.sweep(t)
        p.turn("RightForeArm", -46 * keys(t, (0, 0), (0.34, 1), (0.54, 0.3), (0.9, 0)))
        return p

    def hit(self, t: float) -> Pose:
        """It takes more than that: a rock back on its heels, no more."""
        k = keys(t, (0, 0), (0.12, 1), (0.45, 0))
        p = self.stand(0.0)
        p.move(0, -0.03 * k, -0.05 * k)
        p.turn("Spine", -8 * k, 11 * k)
        p.turn("Chest", -6 * k, 8 * k)
        p.turn("Head", 12 * k, 14 * k, 10 * k)
        p.turn("Jaw", 22 * k)
        p.turn("LeftArm", -34 * k, 0, 20 * k)
        p.turn("LeftForeArm", -34 * k)
        p.turn("RightArm", 8 * k, 0, -14 * k)
        p.plant(self.legs, self.rig.rest)
        return p

    def windup(self, t: float) -> Pose:
        """Whatever it has raised to the sky, shaking; the ground is about to have it."""
        slow, quick = wave(t, 1.0), wave(t, 0.25)
        p = self.stand(0.0, 0.0)
        p.move(0, 0.01 + 0.008 * slow, -0.04)
        p.turn("Spine", -10 + 1.5 * slow)
        p.turn("Chest", -11 + 1.5 * slow, 1.2 * quick)
        p.turn("Head", 6 - 2 * slow)
        p.turn("Jaw", 24 + 5 * quick)
        for side, s in SIDES:
            p.turn(f"{side}Arm", -150 + 3 * slow, 0, (16 + 1.5 * quick) * s)
            p.turn(f"{side}ForeArm", -26 + 3 * slow)
        if self.carry == "staff":
            p.face("RightHand", q_axis((1, 0, 0), -88 + 2 * quick))
        elif self.carry != "fists":
            p.turn("RightHand", 24)
        p.plant(self.legs, self.rig.rest)
        return p

    def topple(self, t: float) -> Pose:
        """Down on its knees first, then forward like a tree, and the ground feels it."""
        kneel, fall = keys(t, (0, 0), (0.42, 1)), (ease((t - 0.44) / 0.5) ** 1.4 if t > 0.44 else 0.0)
        height = self.rig.height
        p = self.stand(0.0, 1.0 - 0.75 * kneel)
        rest = self.rig.rest.world()
        shin = rest["LeftLeg"][0][1] - rest["LeftFoot"][0][1]
        x, y, z = p.loc["Hips"]
        p.loc["Hips"] = (x, y - (shin * 0.93) * kneel, z + 0.05 * height * kneel)
        p.turn("Spine", 12 * kneel)
        p.turn("Head", 20 * kneel)
        p.turn("LeftArm", 0, 0, 10 * kneel)
        for side, s in SIDES:
            p.turn(f"{side}UpLeg", 4 * kneel, 0, 5 * s * kneel)
            p.turn(f"{side}Leg", 84 * kneel)
            p.turn(f"{side}Foot", 72 * kneel)
        if self.carry in ("low", "shoulder"):  # (the head of it stays out of the ground)
            p.face("RightHand", q_slerp(p.world()["RightHand"][1], q_axis((1, 0, 0), -26), kneel))
        if fall <= 0.0:
            p.rest_on_ground(lying=0.0)
            if kneel < 1.0:  # (settled by the knees, not the feet, before they touch)
                p.loc["Hips"] = (p.loc["Hips"][0], y - (shin * 0.93) * kneel, p.loc["Hips"][2])
            return p
        q = self.stand(0.0, 0.0)
        q.turn("Hips", 86, 0, 3)
        q.turn("Chest", -5)
        q.turn("Neck", -14)
        q.turn("Head", -10, 42, 0)
        q.turn("Jaw", 16)
        for side, s in SIDES:
            q.turn(f"{side}UpLeg", 0 if s > 0 else -9, 0, 9 * s)
            q.turn(f"{side}Leg", 12 if s > 0 else 34)
            q.turn(f"{side}Foot", 62 if s > 0 else 50)
        x, _y, z = q.loc["Hips"]
        q.loc["Hips"] = (x, _y, z + 0.12 * height)
        q.rest_on_ground(lying=1.0)
        w = q.world()
        for side, s in SIDES:
            x, _y, z = w[f"{side}Arm"][0]
            q.reach([f"{side}Arm", f"{side}ForeArm"], f"{side}Hand", (x + 0.16 * height * s, (0.13 if self.carry == "shoulder" else 0.07) * height, z + (0.24 if s < 0 else -0.12) * height), 30)
        q.face("RightHand", q_mul(q_axis((0, 1, 0), -24), q_axis((0, 0, 1), 80)))  # (what it held lies flat beside it)
        p.mix(q, fall)
        bounce = keys(t, (0.92, 0), (1.0, 1), (1.12, 0))
        p.turn("Head", -8 * bounce)
        if fall >= 0.999:
            p.rest_on_ground(lying=1.0)
            p.loc["Hips"] = add(p.loc["Hips"], (0, 0.012 * height * bounce, 0))
        return p

    def sit(self, t: float) -> Pose:
        """On the ground by the fire: knees up, forearms across them, what it wields laid by."""
        p = Pose(self.rig)
        rest = self.rig.rest.world()
        b, sway = wave(t, 4.0), wave(t, 8.0)
        thigh = rest["LeftUpLeg"][0][1] - rest["LeftLeg"][0][1]
        shin = rest["LeftLeg"][0][1] - rest["LeftFoot"][0][1]
        x, y, z = p.loc["Hips"]
        p.loc["Hips"] = (x, 0.09 * self.rig.height, z - 0.3 * thigh)
        p.turn("Hips", -9, 0, 0.8 * sway)
        p.turn("Spine", 11 + 1.2 * b, 1.5 * sway)
        p.turn("Chest", 9 + 1.2 * b)
        p.turn("Head", -5 - 2 * b, 9 * wave(t, 8.0, 0.1))
        p.turn("Jaw", 2 + 2 * b)
        for side, s in SIDES:
            p.turn(f"{side}UpLeg", -112, 0, 16 * s)
            p.turn(f"{side}Leg", 84)
            fx, fy, _z = rest[f"{side}Foot"][0]
            p.reach([f"{side}UpLeg", f"{side}Leg"], f"{side}Foot", (fx * 1.3, fy, 0.62 * (thigh + shin)))
            p.face(f"{side}Foot", q_axis((0, 1, 0), 10 * s))
            p.turn(f"{side}Arm", -46 - 1.5 * b, 0, 7 * s)
            p.turn(f"{side}ForeArm", -36, -26 * s)
        return p

    def crumble(self, t: float) -> Pose:
        return come_apart(self.rig, self.stand(0.0), t)

    def clips(self) -> list[tuple]:
        fists = self.carry == "fists"
        first = {"staff": ("Attack", 0.8, self.thrust)}.get(self.carry, ("Attack", 0.95, self.smash))
        second = {"staff": ("Attack2", 0.95, self.smash), "fists": ("Attack2", 0.9, self.hammer)}.get(self.carry, ("Attack2", 0.9, self.sweep))
        rows = [("Idle", 8.0, self.stand, True), ("Walk", self.walk.seconds, self.go(self.walk, 4, 17), True),
                ("Run", self.run.seconds, self.go(self.run, 15, 34), True), first, second, ("Hit", 0.45, self.hit),
                ("Death", 1.3, self.crumble if fists else self.topple), ("Cast", 1.0, self.windup, True)]
        return rows if fists else rows + [("Sit", 8.0, self.sit, True)]


def come_apart(rig: Rig, held: Pose, t: float, spread: float = 1.0) -> Pose:
    """What was only stones is stones again: each falls where it hung, rolls a little way out, and lies there."""
    p = held.copy()
    start = held.world()
    # How far each stone's own points reach from its joint, turned as it will come to lie.
    own: dict[str, list[Vec]] = {}
    for row in rig.skin:
        bone, v, _w = max(row, key=lambda r: r[2])
        own.setdefault(bone, []).append(v)
    there: dict[str, tuple] = {}
    unit = rig.height
    for i, b in enumerate(rig.order):
        at, turned = start[b]
        if b not in own:
            continue
        side = 1.0 if at[0] > 0.02 else (-1.0 if at[0] < -0.02 else (0.5 if i % 2 else -0.5))
        wait = 0.02 + 0.1 * (1.0 - at[1] / unit) * 0.5 + 0.045 * (i % 3)
        k = min(1.0, max(0.0, (t - wait) / 0.55))
        roll = ease((t - wait - 0.25) / 0.75) if t > wait + 0.25 else 0.0
        tip = ease(k) * 0.6 + roll * 0.4
        ends = q_mul(q_axis((0, 0, 1), -(35 + 14 * (i % 4)) * side), q_axis((1, 0, 0), (28 + 17 * (i % 3)) * (1 if i % 2 else -1)))
        lies = q_slerp(turned, q_mul(ends, turned), 0.0 if b == "Orbit" else tip)  # (a ring of splinters falls flat)
        low = min(q_rot(lies, v)[1] for v in own[b])
        ground = -low - 0.006 * unit
        y = at[1] + (ground - at[1]) * k * k
        if k >= 1.0:
            y = ground + 0.02 * unit * keys(t - wait, (0.55, 0), (0.63, 1), (0.72, 0))
        # Heavy things from high up go furthest; none lands quite upon another.
        far = spread * (0.05 + 0.1 * (at[1] / unit)) * unit * (0.35 * k + 0.65 * roll)
        z = at[2] + far * (1.3 if i % 2 else -0.9)
        there[b] = ((at[0] + far * side * 1.3, max(y, ground), z), lies)
    place(p, there)
    return p


# ------------------------------------------------------------------------------------------------ a golem that floats


class Floater:
    """Stones held up by lightning: it hangs in the air, bobs, trails its lower half and leans into where it goes."""

    def __init__(self, rig: Rig) -> None:
        self.rig = rig

    def _hang(self, p: Pose, t: float, beat: float, lean: float) -> None:
        """What never stops: the bob, the trail winding below, the splinters going round. `beat` divides every clip."""
        p.move(0, 0.02 * wave(t, beat), 0)
        for i in range(4):
            p.turn(f"Coil{i + 1}", lean * 0.55 + 7 * wave(t, beat, -0.14 * i), 0, 8 * wave(t, beat, 0.25 - 0.14 * i))
        p.turn("Orbit", 0, 360.0 * t / beat / 2)

    def idle(self, t: float) -> Pose:
        p = Pose(self.rig)
        b = wave(t, 3.0)
        self._hang(p, t, 3.0, 0)
        p.turn("Chest", 1.5 * b)
        p.turn("Head", -2 * b, 14 * wave(t, 6.0))
        for side, s in SIDES:
            # The arms have no sinews to keep them in: each stone drifts out and back.
            p.move(0.012 * s * (1 + wave(t, 3.0, 0.1)), 0.012 * wave(t, 3.0, 0.2), 0, f"{side}Arm")
            p.turn(f"{side}Arm", -4 - 3 * b, 0, (7 + 3 * wave(t, 3.0, 0.15)) * s)
            p.move(0, -0.012 * (1 + wave(t, 3.0, 0.35)), 0, f"{side}ForeArm")
            p.turn(f"{side}ForeArm", -16 - 4 * wave(t, 3.0, 0.3))
            p.move(0, -0.012 * (1 + wave(t, 3.0, 0.5)), 0, f"{side}Hand")
        return p

    def go(self, seconds: float, lean: float) -> Motion:
        def pose(t: float) -> Pose:
            p = Pose(self.rig)
            w = wave(t, seconds)
            self._hang(p, t, seconds, lean)
            p.turn("Hips", lean * 0.55, 3 * w)
            p.turn("Chest", lean * 0.3, -3 * w)
            p.turn("Neck", -lean * 0.4)
            p.turn("Head", -lean * 0.35)
            for side, s in SIDES:  # the arms stream behind it
                p.turn(f"{side}Arm", lean * 1.0 + 5 * wave(t, seconds, 0.1 * s), 0, (10 + 3 * w) * s)
                p.turn(f"{side}ForeArm", -14 + 5 * wave(t, seconds, 0.25))
            return p
        return pose

    def _from(self, t: float) -> Pose:
        p = self.idle(0.0)
        p.turn("Orbit", 0, 150.0 * keys(t, (0, 0), (0.7, 1)) - 0.0)
        return p

    def fling(self, t: float) -> Pose:
        """The right fist leaves the arm, and comes back to it."""
        p = self.idle(0.0)
        back, out = keys(t, (0, 0), (0.24, 1), (0.36, 0)), keys(t, (0.24, 0), (0.38, 1), (0.46, 0.95), (0.8, 0))
        turn = -24 * back + 30 * out
        p.turn("Spine", 6 * out, turn * 0.4)
        p.turn("Chest", 4 * out, turn * 0.6)
        p.turn("Head", 0, -turn * 0.7)
        p.move(0, 0, 0.08 * out)
        p.turn("RightArm", 24 * back - 80 * out, 0, -14 * back)
        p.turn("RightForeArm", -58 * back)
        p.move(0, -0.13 * out, 0, "RightForeArm")
        p.move(0, -0.46 * out, 0, "RightHand")
        p.turn("RightHand", -28 * back - 52 * out)
        p.turn("LeftArm", 22 * out, 0, 10 * out)
        for i in range(4):
            p.turn(f"Coil{i + 1}", -7 * back + 9 * out)
        return p

    def crash(self, t: float) -> Pose:
        """It rises, both fists over its head, and comes down on them."""
        p = self.idle(0.0)
        up, down = keys(t, (0, 0), (0.34, 1), (0.5, 0)), keys(t, (0.36, 0), (0.5, 1), (0.6, 0.95), (0.95, 0))
        p.move(0, 0.16 * up - 0.12 * down, 0.12 * down - 0.05 * up)
        p.turn("Spine", 16 * down - 10 * up)
        p.turn("Chest", 14 * down - 10 * up)
        p.turn("Head", -22 * down + 10 * up)
        for side, s in SIDES:
            p.turn(f"{side}Arm", -156 * up - 56 * down, 0, 12 * s * up - 8 * s * down)
            p.turn(f"{side}ForeArm", -30 * up)
            p.move(0, -0.1 * down, 0, f"{side}Hand")
        for i in range(4):
            p.turn(f"Coil{i + 1}", 14 * down - 6 * up)
        return p

    def hit(self, t: float) -> Pose:
        """Knocked loose, and drawn together again."""
        k = keys(t, (0, 0), (0.1, 1), (0.42, 0))
        p = self.idle(0.0)
        p.move(0, 0.01 * k, -0.09 * k)
        p.turn("Hips", -8 * k, 9 * k)
        p.turn("Head", 8 * k, 12 * k, 10 * k)
        p.move(0, 0.06 * k, -0.04 * k, "Head")
        for side, s in SIDES:
            p.move(0.07 * s * k, 0.02 * k, -0.03 * k, f"{side}Arm")
            p.move(0.04 * s * k, -0.03 * k, 0, f"{side}ForeArm")
            p.move(0, -0.06 * k, 0, f"{side}Hand")
        for i in range(4):
            p.turn(f"Coil{i + 1}", 9 * k, 0, 6 * k)
        return p

    def windup(self, t: float) -> Pose:
        """Arms wide, and everything loose goes round it at a gallop."""
        p = Pose(self.rig)
        slow, quick = wave(t, 1.0), wave(t, 0.25)
        p.move(0, 0.06 + 0.012 * slow, 0)
        p.turn("Orbit", 0, 360.0 * t)
        p.turn("Chest", -10 + 2 * slow)
        p.turn("Head", -6 + 1.5 * quick)
        for i in range(4):
            p.turn(f"Coil{i + 1}", 8 * wave(t, 1.0, -0.14 * i), 0, 8 * wave(t, 1.0, 0.25 - 0.14 * i))
        for side, s in SIDES:
            p.turn(f"{side}Arm", -66 + 4 * slow, 0, (50 + 2 * quick) * s)
            p.turn(f"{side}ForeArm", -44)
            p.move(0, -0.03 * (1 + slow), 0, f"{side}Hand")
            p.turn(f"{side}Hand", -30 + 4 * quick)
        return p

    def death(self, t: float) -> Pose:
        return come_apart(self.rig, self.idle(0.0), t, 1.35)

    def clips(self) -> list[tuple]:
        return [("Idle", 6.0, self.idle, True), ("Walk", 2.0, self.go(1.0, 13), True), ("Run", 1.4, self.go(0.7, 28), True),
                ("Attack", 0.8, self.fling), ("Attack2", 0.95, self.crash), ("Hit", 0.42, self.hit), ("Death", 1.3, self.death),
                ("Cast", 1.0, self.windup, True)]


# ------------------------------------------------------------------------------------------------ drakes


def drake_stand(rig: Rig, prowl: float) -> Motion:
    """Breathing, looking about, the tail never quite still; `prowl` (0..1) says how restless it is."""
    def pose(t: float) -> Pose:
        p = Pose(rig)
        b, look = wave(t, 4.0), wave(t, 8.0)
        p.move(0, -0.012 + 0.006 * b, 0)
        p.turn("Chest", 0.8 * b)
        p.spread(NECK, (2 + 4 * prowl) * b, (12 + 12 * prowl) * look)
        p.turn("Head", -(1 + 3 * prowl) * b, 7 * wave(t, 8.0, -0.05))
        p.turn("Jaw", 4 + 3 * b)
        p.spread(TAIL, 3 * b, (20 + 22 * prowl) * wave(t, 8.0, 0.3))
        for side, s in SIDES:
            p.turn(f"{side}Wing", 0, 0, (2 + 2 * b) * s)
        p.plant(quad_legs(rig), rig.rest)
        return p
    return pose


def basalt_go(rig: Rig, gait: Gait, much: float) -> Motion:
    """It rolls along like a loaded wagon, the shoulders dropping one after the other, the hammer dragging from side to side."""
    legs = quad_legs(rig)

    def pose(t: float) -> Pose:
        p = Pose(rig)
        w, twice = wave(t, gait.seconds), wave(t, gait.seconds / 2, 0.15)
        p.move(0.015 * w, -0.03 + 0.01 * twice, 0)
        p.turn("Hips", 0.8 * twice, -4 * much * w, 3.0 * much * w)
        p.turn("Spine", 0, 4 * much * w, -1.5 * much * w)
        p.turn("Chest", 1.0 * twice, 4 * much * w, -3.0 * much * w)
        p.spread(NECK, 4 + 2 * twice, -5 * much * w)
        p.turn("Head", -3 - 2 * twice, -2 * much * w)
        p.turn("Jaw", 3 * much)
        for i, b in enumerate(("Tail", "Tail1", "Tail2", "TailTip")):
            p.turn(b, 0, 8 * much * wave(t, gait.seconds, -0.13 * (i + 1)))
        step(p, legs, gait, t, rig.rest, 18)
        return p
    return pose


def cinder_walk(rig: Rig) -> Motion:
    """A stalk: head low and level, shoulders working."""
    legs = quad_legs(rig)
    gait = CINDER_WALK

    def pose(t: float) -> Pose:
        p = Pose(rig)
        w, twice = wave(t, gait.seconds), wave(t, gait.seconds / 2, 0.1)
        p.move(0, -0.03 + 0.008 * twice, 0)
        p.turn("Hips", 0, -4 * w, 2 * w)
        p.turn("Chest", 0, 5 * w, -2 * w)
        p.spread(NECK, 24 + 2 * twice, -4 * w)
        p.turn("Head", -20 - 2 * twice, -2 * w)
        p.turn("Jaw", 5)
        for i, b in enumerate(("Tail", "Tail1", "Tail2", "TailTip")):
            p.turn(b, 3, 9 * wave(t, gait.seconds, -0.14 * (i + 1)))
        step(p, legs, gait, t, rig.rest, 26)
        return p
    return pose


def cinder_run(rig: Rig) -> Motion:
    """A bound: the back gathers and stretches, both hind feet and then both fore, the wings half lifting it."""
    legs = quad_legs(rig)
    gait = CINDER_RUN

    def pose(t: float) -> Pose:
        p = Pose(rig)
        w, late = wave(t, gait.seconds, 0.05), wave(t, gait.seconds, -0.13)
        p.move(0, 0.004 + 0.045 * late, 0)
        p.turn("Hips", 9 * w)
        p.turn("Spine", -10 * w)
        p.turn("Chest", -8 * w)
        p.spread(NECK, 26 + 10 * w)
        p.turn("Head", -24 - 2 * w)
        p.turn("Jaw", 12)
        p.spread(TAIL, -10 - 24 * late)
        for side, s in SIDES:
            p.turn(f"{side}Wing", 0, 0, (-10 + 12 * late) * s)
            p.turn(f"{side}WingTip", 0, 0, 6 * wave(t, gait.seconds, -0.25) * s)
        step(p, legs, gait, t, rig.rest, 40)
        return p
    return pose


def tail_clear(rig: Rig, motion: Motion, floor: float, sideways: bool = False, heavy: bool = False) -> Motion:
    """The motion, with the tail bent just far enough to keep its tip above `floor`: up, or (for a beast lying on its flank)
    to the side that has become up. `heavy`: what hangs on the end of it (a hammer) is kept above it, not just the joint."""
    end = [i for i, row in enumerate(rig.skin) if max(row, key=lambda c: c[2])[0] == "TailTip"]

    def height(p: Pose, bend: float) -> float:
        q = p.copy()
        q.spread(TAIL, 0 if sideways else bend, bend if sideways else 0)
        if heavy:
            spots = q.points()
            return min(spots[i][1] for i in end)
        return q.world()["TailTip"][0][1]

    def pose(t: float) -> Pose:
        p = motion(t)
        if height(p, 0.0) >= floor:
            return p
        way = 1.0 if height(p, 10.0) > height(p, -10.0) else -1.0
        lo, hi = 0.0, 100.0
        for _ in range(14):
            mid = (lo + hi) / 2
            lo, hi = (lo, mid) if height(p, way * mid) >= floor else (mid, hi)
        p.spread(TAIL, 0 if sideways else way * hi, way * hi if sideways else 0)
        return p
    return pose


def hammer_tail(rig: Rig, base: Motion) -> Motion:
    """It turns its flank and the tail comes round with the hammer on the end of it."""
    legs = quad_legs(rig)

    def pose(t: float) -> Pose:
        p = base(0.0)
        cock, swing = keys(t, (0, 0), (0.34, 1), (0.54, 0)), keys(t, (0.34, 0), (0.56, 1), (0.66, 0.9), (1.0, 0))
        turn = -14 * cock + 40 * swing
        p.move(0, -0.03 * (cock + swing), 0.05 * swing)
        p.turn("Hips", 0, turn, 4 * swing)
        p.turn("Spine", 0, -turn * 0.4)
        p.turn("Chest", 0, -turn * 0.4)
        p.spread(NECK, 0, -turn * 0.5 + 24 * swing)
        p.turn("Head", 0, 12 * swing)
        p.turn("Jaw", 18 * max(cock, swing))
        p.spread(TAIL, 10 * cock + 2 * swing, -62 * cock + 128 * swing)
        p.plant(legs, base(0.0))
        return p
    return pose


def slump(rig: Rig, base: Motion) -> Motion:
    """Too broad to fall over: its legs go from under it, front and then hind, and the head comes down last."""
    legs = quad_legs(rig)
    stood = base(0.0).world()

    def pose(t: float) -> Pose:
        p = base(0.0)
        fore, hind = ease(t / 0.4), ease((t - 0.2) / 0.45) if t > 0.2 else 0.0
        neck, still = ease((t - 0.4) / 0.45) if t > 0.4 else 0.0, keys(t, (0.62, 0), (0.7, 1), (0.82, 0))
        belly = min(q[1] for i, q in enumerate(rig.rest.points()) if i in rig.trunk) - 0.01
        x, y, z = p.loc[rig.root]
        p.loc[rig.root] = (x, y - belly * hind + 0.015 * still, z)
        p.turn("Hips", 12 * (fore - hind), 0, 5 * hind)
        p.turn("Chest", 0, 4 * hind, -2 * hind)
        p.spread(NECK, -12 * fore + 34 * neck, 16 * neck)
        p.turn("Head", 6 * fore - 12 * neck, 10 * neck, 13 * neck)
        p.turn("Jaw", 20 * fore - 8 * neck)
        p.spread(TAIL, 0, 34 * hind)
        for chain, foot in legs:  # the feet slide out to either side
            s = 1.0 if foot.startswith("Left") else -1.0
            k, on = (fore, 0.2) if "Front" in foot else (hind, -0.16)
            at, _q = stood[foot]
            p.reach(chain, foot, (at[0] + 0.2 * s * k, at[1] - 0.03 * k, at[2] + on * k), 24)
            p.face(foot, q_mul(q_axis((0, 1, 0), 34 * s * k), stood[foot][1]))
        return p
    return pose


def breath(rig: Rig, base: Motion, legs: list, seconds: float = 1.2) -> Motion:
    """What it drew in while it was winding up comes out: head low, jaws wide, swept from one side to the other."""
    def pose(t: float) -> Pose:
        p = base(t)
        back, out = keys(t, (0, 0), (0.18, 1), (0.34, 0)), keys(t, (0.16, 0), (0.34, 1), (0.9, 1), (seconds, 0))
        side = keys(t, (0.2, 0), (0.36, -20), (0.86, 20), (seconds, 0))
        p.move(0, 0.02 * back - 0.03 * out, -0.07 * back + 0.09 * out)
        p.spread(BACK, -7 * back + 4 * out, side * 0.3)
        p.spread(NECK, -26 * back + 26 * out, side * 0.7)
        p.turn("Head", 16 * back - 20 * out, side * 0.3, 2 * wave(t, 0.12) * out)
        p.turn("Jaw", 20 * back + 42 * out)
        p.spread(TAIL, 10 * out, -side)
        for name, s in SIDES:
            p.turn(f"{name}Wing", 0, 0, 14 * s * max(back, out) if legs else 0)
        if legs:
            p.plant(legs, base(t))
        return p
    return pose


def basalt_drake(rig: Rig) -> list[tuple]:
    stand = drake_stand(rig, 0.0)
    b: Motion = lambda _t: stand(0.0)  # noqa: E731
    return [("Idle", 8.0, stand, True), ("Walk", BASALT_WALK.seconds, basalt_go(rig, BASALT_WALK, 1.0), True),
            ("Run", BASALT_RUN.seconds, basalt_go(rig, BASALT_RUN, 1.5), True), ("Attack", 0.7, quad_bite(rig, b, 0.8)),
            ("Attack2", 1.0, hammer_tail(rig, b)), ("Hit", 0.42, quad_hit(rig, b, 0.6)), ("Death", 1.1, tail_clear(rig, slump(rig, b), 0.0, heavy=True)),
            ("Cast", 1.0, quad_windup(rig, b, 0.8), True), ("Breath", 1.2, breath(rig, b, quad_legs(rig)))]


def cinder_drake(rig: Rig) -> list[tuple]:
    stand = drake_stand(rig, 1.0)
    b: Motion = lambda _t: stand(0.0)  # noqa: E731
    return [("Idle", 8.0, stand, True), ("Walk", CINDER_WALK.seconds, cinder_walk(rig), True), ("Run", CINDER_RUN.seconds, cinder_run(rig), True),
            ("Attack", 0.7, quad_bite(rig, b)), ("Attack2", 0.75, quad_claw(rig, b)), ("Hit", 0.42, quad_hit(rig, b)),
            ("Death", 1.0, tail_clear(rig, quad_death(rig, b), 0.08, True)), ("Cast", 1.0, quad_windup(rig, b), True), ("Breath", 1.2, breath(rig, b, quad_legs(rig)))]


def _streaming(rig: Rig, motion: Motion, seconds: float, much: float) -> Motion:
    """The long tail follows every beat of the wings like a pennant."""
    def pose(t: float) -> Pose:
        p = motion(t)
        for i, b in enumerate(("Tail", "Tail1", "Tail2", "Tail3", "TailTip")):
            p.turn(b, 0.6 * much * wave(t, seconds, -0.13 * (i + 1)), much * wave(t, seconds, 0.2 - 0.12 * i))
        p.spread(NECK, 0, 0.6 * much * wave(t, seconds, 0.5))
        return p
    return pose


def storm_fall(rig: Rig, hover: Motion) -> Motion:
    """The wings fold up over it and it comes down out of the air on its belly; then they sink to the ground on either side."""
    held = hover(0.0)

    def pose(t: float) -> Pose:
        fall, sink = min(1.0, t / 0.45), ease((t - 0.42) / 0.45) if t > 0.42 else 0.0
        p = Pose(rig)
        p.turn("Hips", 14 * math.sin(fall * math.pi), 8 * fall, 16 * math.sin(fall * math.pi) + 5 * fall)
        p.spread(NECK, 14 - 30 * math.sin(fall * math.pi) + 26 * sink, 40 * sink)
        p.turn("Head", 14 * sink, 0, 26 * sink)
        p.turn("Jaw", 24)
        for side, s in SIDES:
            p.turn(f"{side}Wing", 0, 0, (44 * (1 - sink) - 17 * sink) * s)
            p.turn(f"{side}WingElbow", 0, 0, (14 * (1 - sink) - 3 * sink) * s)
            p.turn(f"{side}WingTip", 0, 10 * s * sink, (10 * (1 - sink) + 4 * sink) * s)
            p.turn(f"{side}HindUpLeg", 58 * fall, 0, 20 * s * fall)
            p.turn(f"{side}HindLeg", 30 * fall)
        for b, up in (("Tail", 21), ("Tail1", 2), ("Tail2", -8), ("Tail3", -13)):  # (it lies along the ground, whose curve it had not)
            p.turn(b, up * fall, 8 * sink)
        p.rest_on_ground(lying=1.0)
        x, down, z = p.loc[rig.root]
        q = held.copy()
        q.mix(p, ease(t / 0.3))
        q.loc[rig.root] = (x, held.loc[rig.root][1] + (down - held.loc[rig.root][1]) * fall * fall + 0.02 * keys(t, (0.45, 0), (0.53, 1), (0.63, 0)), z)
        return tail_clear(rig, lambda _t: q, 0.05)(t)
    return pose


def storm_drake(rig: Rig) -> list[tuple]:
    beat = 1.2
    hover = _streaming(rig, fly(rig, beat, 30, -8, 0.022), beat, 8)
    return [("Idle", beat, hover, True), ("Walk", 1.0, _streaming(rig, fly(rig, 1.0, 30, 4, 0.02), 1.0, 9), True),
            ("Run", 0.8, _streaming(rig, fly(rig, 0.8, 34, 14, 0.02), 0.8, 7), True), ("Attack", 0.65, flier_bite(rig, hover)),
            ("Attack2", 0.7, tail_clear(rig, flier_rake(rig, hover), 0.45)), ("Hit", 0.42, tail_clear(rig, flier_hit(rig, hover), 0.45)),
            ("Death", 1.0, storm_fall(rig, hover)), ("Cast", beat, tail_clear(rig, flier_windup(rig, hover, beat), 0.45), True), ("Breath", 1.2, breath(rig, hover, []))]
