"""What a guild may win (tools/halls.py TROPHIES) and the plinths it stands on, for tools/blender/build_halls.py. Runs inside
Blender (bpy).

Each trophy is modelled round the y axis, on the plinth's top at y = 0, looking along +z, and is known by its id. It is made with
stonework.py's Piece, so its corners are shaded by themselves; the hall's light falls on it in the game."""
import math

from hall_room import BRASS, CLOTH, EMBER, FLAME, GOLD, GOLD2, IRON, IRON2, OAK, OAK2, OAK3, mix
from halls import TROPHIES
from stonework import FREE, GLOW, Piece

BONE, BONE2, STEEL, DARK = "#d3c8aa", "#a8997a", "#9a9ca6", "#241f1c"
ALL = {}


def trophy(fn):
    ALL[fn.__name__] = fn
    return fn


def ring(p, at, r, thick, colour, sides=16, tilt=(0, 0, 0), squash=1.0):
    p.push(at, tilt)
    p.tube([(math.cos(math.tau * i / sides) * r, 0, math.sin(math.tau * i / sides) * r * squash, thick) for i in range(sides + 1)], colour, 6, 1)
    p.pop()


def cushion(p, colour=CLOTH, w=0.34):
    p.rock((0, 0.07, 0), (w, 0.08, w), colour, 30, 0.75)
    for sx in (-1, 1):
        for sz in (-1, 1):
            p.ball((sx * w * 0.86, 0.07, sz * w * 0.86), 0.035, GOLD)


# ---------------------------------------------------------------- the great and named

@trophy
def rattle_crown(p):
    cushion(p)
    ring(p, (0, 0.2, 0), 0.23, 0.03, BONE2)
    ring(p, (0, 0.29, 0), 0.235, 0.016, GOLD)
    for i in range(11):  # finger bones, upright, that knock together
        a = math.tau * i / 11
        x, z = math.cos(a) * 0.235, math.sin(a) * 0.235
        h = 0.34 + 0.14 * (i % 2)
        p.tube([(x, 0.18, z, 0.03), (x * 1.08, 0.18 + h * 0.5, z * 1.08, 0.018), (x * 1.16, 0.18 + h, z * 1.16, 0.026)], BONE, 5, 2)
        p.tube([(x * 1.16, 0.19 + h, z * 1.16, 0.022), (x * 1.18, 0.3 + h, z * 1.18, 0.006)], BONE, 5, 1)
    p.skull((0, 0.24, 0.24), 0.075, BONE)


@trophy
def mirefang_jaw(p):
    p.box((-0.34, 0, -0.2), (0.34, 0.07, 0.24), OAK3, 0.02)
    for s in (-1, 1):
        p.tube([(s * 0.1, 0.07, -0.08, 0.03), (s * 0.12, 0.3, -0.1, 0.02)], IRON2, 5, 1)
        for y0, y1, lift in ((0.36, 0.34, 0.0), (0.66, 1.0, 1.0)):  # the lower jaw, and the upper thrown back
            p.tube([(s * 0.34, y0 + lift * 0.02, -0.28, 0.075), (s * 0.36, (y0 + y1) / 2, 0.02, 0.07), (s * 0.24, y1, 0.34, 0.055), (0, y1 + 0.02, 0.46, 0.05)], BONE, 7, 4)
            for k in range(6):
                t = k / 5
                x, z = s * (0.36 - 0.3 * t ** 2), -0.12 + 0.56 * t
                y = y0 + (y1 - y0) * (0.35 + 0.65 * t)
                q = -1 if lift else 1
                long = 0.24 if k == 4 else 0.12
                p.tube([(x, y + q * 0.03, z, 0.03), (x * 0.96, y + q * (0.05 + long * 0.6), z + 0.03, 0.02), (x * 0.92, y + q * (0.06 + long), z + 0.01, 0.003)], "#efe6cc", 5, 2)
        p.tube([(s * 0.34, 0.36, -0.28, 0.08), (s * 0.35, 0.52, -0.34, 0.07), (s * 0.34, 0.68, -0.27, 0.08)], BONE2, 7, 2)
    p.tube([(0, 0.95, -0.02, 0.1), (0, 0.98, 0.24, 0.09), (0, 1.04, 0.44, 0.06)], BONE2, 7, 2)


@trophy
def grell_anchor(p):
    rust, weed = "#6d4a36", "#4b6a45"
    p.box((-0.36, 0, -0.16), (0.36, 0.08, 0.2), OAK3, 0.02)
    p.push((0, 0.12, 0), (0, 0, 7))
    p.tube([(0, 0.1, 0, 0.065), (0, 1.2, 0, 0.05)], rust, 7, 1)
    ring(p, (0, 1.32, 0), 0.12, 0.028, IRON2, 12, (90, 20, 0))
    p.tube([(-0.38, 1.02, 0, 0.04), (0.38, 1.02, 0, 0.04)], OAK2, 7, 1)
    for s in (-1, 1):
        p.ball((s * 0.4, 1.02, 0), 0.06, IRON2)
        p.tube([(0, 0.06, 0, 0.075), (s * 0.24, 0.1, 0, 0.065), (s * 0.44, 0.34, 0, 0.045)], rust, 7, 3)
        p.hull([(s * 0.36, 0.24, -0.09), (s * 0.36, 0.24, 0.09), (s * 0.54, 0.3, -0.07), (s * 0.54, 0.3, 0.07), (s * 0.5, 0.56, 0)], IRON2)
    p.pop()
    for i in range(6):
        a = i * 0.9
        p.tube([(math.sin(a) * 0.08, 1.05 - i * 0.12, 0.06, 0.018), (math.sin(a) * 0.12 + 0.04, 0.8 - i * 0.1, 0.1, 0.02), (math.sin(a) * 0.1, 0.62 - i * 0.09, 0.08, 0.005)], weed, 4, 2)
    for i in range(9):
        p.stud((p.rng.uniform(-0.3, 0.3), p.rng.uniform(0.2, 0.32), 0.06), 0.03, 0.03, "#c9c2b0", 6)


@trophy
def foreman_hammer(p):
    p.box((-0.3, 0, -0.22), (0.3, 0.1, 0.24), "#4c4542", 0.03)
    p.push((0, 0.1, 0), (0, 25, 0))
    p.box((-0.32, 0, -0.17), (0.32, 0.36, 0.17), IRON, 0.05, chip=0.4)
    for s in (-1, 1):
        p.box((s * 0.3 - 0.05, -0.0, -0.2), (s * 0.3 + 0.05, 0.39, 0.2), IRON2, 0.04)
    for i in range(7):  # cracks that never went cold
        x = -0.2 + 0.066 * i
        p.box((x, 0.06 + 0.03 * (i % 3), 0.168), (x + 0.055, 0.09 + 0.05 * (i % 2 + 1), 0.176), p.rng.choice((EMBER, "#ffa040")), shade=GLOW)
    p.tube([(0, 0.3, 0, 0.05), (0.02, 0.8, 0, 0.045), (0, 1.32, 0, 0.05)], OAK2, 8, 1)
    for y in (0.98, 1.05, 1.12, 1.19):
        ring(p, (0.01, y, 0), 0.05, 0.018, "#5a2f22", 8)
    p.ball((0, 1.36, 0), 0.08, IRON2)
    p.pop()


@trophy
def abbot_mask(p):
    p.lathe([(0, 0.2), (0.05, 0.2), (0.08, 0.06), (0.5, 0.045), (0.54, 0.07)], 12, OAK3)
    p.push((0, 0.56, 0.0), (-8, 0, 0))
    p.carve([("ball", (0, 0.3, 0.0), (0.25, 0.36, 0.13)), ("tube", [(0, 0.42, 0.12, 0.03, 0.03), (0, 0.24, 0.17, 0.045, 0.045)]), ("ball", (0, 0.06, 0.05), (0.11, 0.08, 0.08)),
             ("ball", (0.13, 0.42, 0.09), (0.1, 0.035, 0.05)), ("ball", (-0.13, 0.42, 0.09), (0.1, 0.035, 0.05))], 700, 0.022, 3, "#e6e0d4")
    for s in (-1, 1):
        p.ball((s * 0.11, 0.33, 0.115), (0.062, 0.026, 0.03), DARK, 1)
        p.tube([(s * 0.12, 0.29, 0.135, 0.008), (s * 0.13, 0.14, 0.12, 0.004)], "#7b2430", 4, 1)  # what it wept
    p.ball((0, 0.13, 0.115), (0.055, 0.014, 0.03), DARK, 1)
    ring(p, (0, 0.3, -0.03), 0.4, 0.014, GOLD, 24, (90, 0, 0))
    for i in range(12):
        a = math.tau * i / 12
        p.tube([(math.cos(a) * 0.4, 0.3 + math.sin(a) * 0.4, -0.03, 0.013), (math.cos(a) * 0.52, 0.3 + math.sin(a) * 0.52, -0.03, 0.003)], GOLD2, 4, 1)
    p.pop()


@trophy
def storm_rod(p):
    p.lathe([(0, 0.24), (0.08, 0.24), (0.12, 0.14), (0.2, 0.1)], 8, "#4a5564")
    p.tube([(0, 0.15, 0, 0.04), (0, 0.9, 0, 0.032)], "#8b97a6", 6, 1)
    for i in range(3):
        a = math.tau * i / 3
        p.tube([(0, 0.8, 0, 0.03), (math.cos(a) * 0.17, 1.0, math.sin(a) * 0.17, 0.026), (math.cos(a) * 0.12, 1.32, math.sin(a) * 0.12, 0.008)], BRASS, 5, 3)
    p.hull([(math.cos(i * 1.05) * 0.075, 1.08 + (0.14 if i % 2 else 0), math.sin(i * 1.05) * 0.075) for i in range(6)] + [(0, 0.94, 0), (0, 1.36, 0)], "#a8d8ff", GLOW)
    for i in range(5):  # what still runs down it
        a, y = i * 2.1, 0.86 - i * 0.13
        p.tube([(math.cos(a) * 0.04, y, math.sin(a) * 0.04, 0.009), (math.cos(a + 0.5) * 0.12, y - 0.05, math.sin(a + 0.5) * 0.12, 0.007), (math.cos(a + 0.9) * 0.05, y - 0.1, math.sin(a + 0.9) * 0.05, 0.004)], "#cfeaff", 4, 1, GLOW)
    ring(p, (0, 0.5, 0), 0.05, 0.02, BRASS, 8)


@trophy
def root_heart(p):
    bark = "#5b4430"
    p.rock((0, 0.06, 0), (0.36, 0.09, 0.34), "#3c4a2c", 24)
    p.carve([("ball", (0, 0.48, 0), (0.24, 0.27, 0.2)), ("ball", (-0.12, 0.62, 0), (0.14, 0.15, 0.13)), ("ball", (0.13, 0.62, 0), (0.14, 0.15, 0.13)), ("ball", (0, 0.28, 0.02), (0.1, 0.12, 0.1))], 420, 0.03, 2, "#7a3b2c")
    for i in range(8):
        a = math.tau * i / 8 + 0.2
        c, s = math.cos(a), math.sin(a)
        p.tube([(c * 0.38, 0.04, s * 0.34, 0.03), (c * 0.24, 0.16, s * 0.2, 0.034), (c * 0.25, 0.42, s * 0.21, 0.026), (c * 0.15, 0.68, s * 0.12, 0.012)], bark, 5, 3, rough=0.12)
    for i in range(3):
        a = i * 2.1
        p.tube([(math.cos(a) * 0.05, 0.7, math.sin(a) * 0.05, 0.04), (math.cos(a) * 0.12, 0.95, math.sin(a) * 0.1, 0.02), (math.cos(a) * 0.2, 1.1, math.sin(a) * 0.16, 0.006)], bark, 5, 2)
    for k in (-1, 1):  # the new leaf
        p.hull([(0.13, 0.98, 0.08), (0.24, 1.1, 0.1 + k * 0.07), (0.38, 1.16, 0.12), (0.24, 1.13, 0.1)], "#86b84e")
    for i in range(5):
        p.ball((math.cos(i * 1.7) * 0.2, 0.46 + 0.05 * (i % 3), 0.05 + math.sin(i * 1.7) * 0.13), 0.022, "#c9ff8a", 0, GLOW)


@trophy
def vaurn_censer(p):
    p.lathe([(0, 0.26), (0.06, 0.26), (0.1, 0.1)], 12, OAK3)
    p.tube([(0, 0.08, -0.16, 0.026), (0, 0.9, -0.2, 0.022), (0, 1.22, -0.12, 0.022), (0, 1.26, 0.06, 0.02)], IRON, 6, 4)
    for i in range(3):
        a = math.tau * i / 3
        for k in range(6):
            t0, t1 = k / 6, (k + 0.8) / 6
            q = lambda t: (math.cos(a) * 0.17 * t, 1.24 - 0.5 * t, 0.06 + math.sin(a) * 0.17 * t, 0.01)  # noqa: E731
            p.tube([q(t0), q(t1)], GOLD, 4, 1)
    p.lathe([(0.32, 0.02), (0.36, 0.08), (0.42, 0.06), (0.5, 0.18), (0.62, 0.22), (0.7, 0.2)], 12, GOLD, (0, 0.06))
    p.lathe([(0.7, 0.21), (0.73, 0.22), (0.8, 0.15), (0.9, 0.06), (0.97, 0.03), (1.0, 0.0)], 12, GOLD2, (0, 0.06), flute=0.12)
    for i in range(8):
        a = math.tau * (i + 0.5) / 8
        p.push((math.cos(a) * 0.205, 0.56, 0.06 + math.sin(a) * 0.205), (0, 90 - math.degrees(a), 0))
        p.stud((0, 0, 0), (0.03, 0.05), 0.012, "#ff9a4a", 4, GLOW)
        p.pop()


@trophy
def tyrant_helm(p):
    black, edge = "#2c2a33", "#565262"
    p.lathe([(0, 0.28), (0.06, 0.28), (0.1, 0.16), (0.2, 0.14)], 12, OAK3)
    p.lathe([(0.14, 0.33), (0.2, 0.34), (0.55, 0.32), (0.74, 0.27), (0.88, 0.17), (0.94, 0.03)], 12, black, squash=1.1, turn=0.5)
    p.box((-0.035, 0.18, 0.33), (0.035, 0.74, 0.42), edge, 0.015)
    for s in (-1, 1):
        p.hull([(s * 0.04, 0.5, 0.37), (s * 0.24, 0.56, 0.3), (s * 0.24, 0.5, 0.3), (s * 0.06, 0.46, 0.37), (s * 0.1, 0.5, 0.385)], "#ff5a2a", GLOW)
        p.hull([(s * 0.03, 0.56, 0.4), (s * 0.3, 0.68, 0.24), (s * 0.3, 0.6, 0.28), (s * 0.03, 0.52, 0.42), (s * 0.03, 0.62, 0.34)], edge)
        p.hull([(s * 0.05, 0.12, 0.38), (s * 0.05, 0.44, 0.38), (s * 0.31, 0.46, 0.24), (s * 0.33, 0.16, 0.2), (s * 0.12, 0.08, 0.36)], black)
        p.tube([(s * 0.26, 0.68, 0.02, 0.07), (s * 0.5, 0.86, -0.02, 0.055), (s * 0.52, 1.2, 0.04, 0.03), (s * 0.4, 1.42, 0.1, 0.004)], edge, 6, 4)
        for k in range(3):
            p.stud((s * (0.1 + 0.05 * k), 0.24 + 0.05 * k, 0.375 - 0.045 * k), 0.018, 0.02, GOLD, 5)
    for i in range(5):
        a = -0.5 + i * 0.36
        p.hull([(e, 0.62 + math.cos(a) * 0.3, -math.sin(a) * 0.32 + z) for e in (-0.02, 0.02) for z in (-0.06, 0.06)] + [(0, 0.62 + math.cos(a) * 0.52, -math.sin(a) * 0.56)], edge)


@trophy
def emberwyrm_skull(p):
    p.box((-0.42, 0, -0.42), (0.42, 0.07, 0.46), OAK3, 0.02)
    p.tube([(0, 0.05, -0.1, 0.05), (0, 0.34, -0.12, 0.04)], IRON, 6, 1)
    p.push((0, 0.2, 0), (6, 0, 0))
    p.carve([("tube", [(0, 0.38, -0.36, 0.2, 0.15), (0, 0.42, -0.1, 0.23, 0.18), (0, 0.3, 0.24, 0.13, 0.12), (0, 0.22, 0.6, 0.09, 0.07)]),
             ("tube", [(0.12, 0.54, -0.2, 0.06, 0.05), (0.11, 0.4, 0.14, 0.04, 0.04)]), ("tube", [(-0.12, 0.54, -0.2, 0.06, 0.05), (-0.11, 0.4, 0.14, 0.04, 0.04)]), ("ball", (0, 0.32, 0.58), (0.08, 0.05, 0.07))], 900, 0.028, 2, BONE)
    for s in (-1, 1):
        p.ball((s * 0.17, 0.44, 0.0), (0.06, 0.075, 0.1), DARK, 1)
        p.ball((s * 0.19, 0.44, 0.02), (0.02, 0.03, 0.03), EMBER, 1, GLOW)
        p.ball((s * 0.05, 0.33, 0.62), (0.02, 0.02, 0.03), DARK, 1)
        p.tube([(s * 0.16, 0.52, -0.32, 0.06), (s * 0.34, 0.7, -0.52, 0.045), (s * 0.42, 0.98, -0.62, 0.025), (s * 0.36, 1.2, -0.56, 0.004)], BONE2, 6, 4)
        p.tube([(s * 0.2, 0.42, -0.34, 0.045), (s * 0.36, 0.42, -0.5, 0.03), (s * 0.44, 0.5, -0.62, 0.004)], BONE2, 5, 2)
        p.tube([(s * 0.18, 0.26, -0.28, 0.05), (s * 0.15, 0.06, 0.05, 0.045), (s * 0.07, 0.02, 0.5, 0.035)], BONE, 6, 3)
        for k in range(7):
            t = k / 6
            x, z = s * (0.13 - 0.06 * t), 0.08 + 0.52 * t
            n = 0.13 if k in (1, 5) else 0.08
            p.tube([(x, 0.24 - 0.03 * t, z, 0.018), (x, 0.24 - 0.03 * t - n, z + 0.01, 0.002)], "#efe6cc", 4, 1)
            p.tube([(x * 0.95, 0.06, z - 0.02, 0.016), (x * 0.95, 0.06 + n * 0.8, z - 0.01, 0.002)], "#efe6cc", 4, 1)
    p.pop()


# ---------------------------------------------------------------- the delves' elders

@trophy
def masterwork_hand(p):
    p.lathe([(0, 0.24), (0.06, 0.24), (0.1, 0.13), (0.2, 0.11)], 10, OAK3)
    p.lathe([(0.18, 0.1), (0.24, 0.12), (0.3, 0.1)], 10, IRON2)
    p.tube([(-0.03, 0.26, 0, 0.045), (-0.035, 0.5, 0, 0.035)], BONE, 6, 2)
    p.tube([(0.04, 0.26, 0, 0.04), (0.04, 0.5, 0, 0.03)], BONE2, 6, 2)
    p.rock((0, 0.56, 0), (0.13, 0.09, 0.07), BONE2, 16)
    for i in range(11):
        a = math.radians(-78 + 15.6 * i)
        x, y = math.sin(a), math.cos(a)
        z = 0.03 if i % 2 else -0.03
        long = 0.62 - 0.2 * abs(i - 5) / 5
        at = [(x * 0.08, 0.56 + y * 0.06), (x * long * 0.5, 0.56 + y * long * 0.5), (x * long * 0.78, 0.56 + y * long * 0.8), (x * long * 0.93, 0.56 + y * long)]
        for k, (q, e) in enumerate(zip(at, at[1:])):
            c = GOLD if i == 10 else BONE
            p.tube([(*q, z + k * 0.03, 0.026 - k * 0.004), ((q[0] + e[0]) / 2, (q[1] + e[1]) / 2, z + 0.015 + k * 0.03, 0.014), (*e, z + 0.03 + k * 0.03, 0.022 - k * 0.004)], c, 5, 1)
            p.ball((*e, z + 0.03 + k * 0.03), 0.022, IRON2, 0)


@trophy
def drowned_lamp(p):
    green, glow = "#5e7f74", "#9dffd8"
    p.rock((0, 0.06, 0), (0.3, 0.09, 0.28), "#4c5a55", 20)
    p.lathe([(0.1, 0.2), (0.16, 0.2), (0.2, 0.15)], 8, green)
    for i in range(6):
        a = math.tau * i / 6
        p.tube([(math.cos(a) * 0.16, 0.18, math.sin(a) * 0.16, 0.014), (math.cos(a) * 0.19, 0.46, math.sin(a) * 0.19, 0.014), (math.cos(a) * 0.14, 0.74, math.sin(a) * 0.14, 0.014)], green, 4, 2)
    p.lathe([(0.74, 0.19), (0.78, 0.2), (0.88, 0.1), (0.94, 0.05)], 8, green)
    ring(p, (0, 1.02, 0), 0.08, 0.014, green, 10, (90, 0, 0))
    p.ball((0, 0.45, 0), (0.1, 0.12, 0.1), glow, 1, GLOW)  # an eye, that looks up
    p.ball((0, 0.5, 0.075), (0.035, 0.045, 0.035), "#123a33", 1)
    for i in range(6):
        a = i * 1.05 + 0.4
        p.tube([(math.cos(a) * 0.05, 0.36, math.sin(a) * 0.05, 0.014), (math.cos(a) * 0.12, 0.24, math.sin(a) * 0.12, 0.012), (math.cos(a + 0.5) * 0.24, 0.13, math.sin(a + 0.5) * 0.24, 0.004)], "#7db8a4", 4, 3)
    for i in range(7):
        p.stud((math.cos(i * 0.9) * 0.2, 0.12, math.sin(i * 0.9) * 0.18), 0.03, 0.03, "#c9c2b0", 6)


@trophy
def stoker_shovel(p):
    p.rock((0, 0.07, 0), (0.36, 0.12, 0.32), "#1f1c1b", 30)
    for i in range(12):
        a, q = i * 2.4, 0.08 + 0.02 * i
        p.rock((math.cos(a) * q, 0.17 - q * 0.2, math.sin(a) * q), (0.06, 0.05, 0.055), "#2c2826" if i % 3 else "#ff8a3a", 8, shade=0.86 if i % 3 else GLOW)
    p.push((0.02, 0.1, 0), (-7, 18, 5))
    p.hull([(x, y, z) for x, y, z in ((-0.16, 0.42, 0.03), (0.16, 0.42, 0.03), (-0.17, 0.1, 0.05), (0.17, 0.1, 0.05), (0, -0.04, 0.02), (-0.14, 0.4, -0.02), (0.14, 0.4, -0.02), (0, 0.0, -0.02))], IRON2)
    for s in (-1, 1):
        p.box((s * 0.155 - 0.015, 0.1, 0.03), (s * 0.155 + 0.015, 0.42, 0.09), IRON)
    p.tube([(0, 0.4, 0.02, 0.034), (0, 1.12, 0, 0.026)], OAK, 7, 1)
    p.tube([(-0.12, 1.24, 0, 0.022), (0.12, 1.24, 0, 0.022)], OAK2, 6, 1)
    for s in (-1, 1):
        p.tube([(0, 1.1, 0, 0.024), (s * 0.09, 1.16, 0, 0.02), (s * 0.1, 1.25, 0, 0.02)], IRON2, 5, 2)
    p.pop()


@trophy
def thousandth_leg(p):
    shell, joint = "#7a3f1f", "#c98a3c"
    p.box((-0.24, 0, -0.18), (0.24, 0.07, 0.2), OAK3, 0.02)
    p.tube([(0, 0.05, -0.04, 0.026), (0, 0.5, -0.06, 0.02)], IRON2, 5, 1)
    ring(p, (0, 0.52, -0.02), 0.08, 0.016, IRON2, 10, (20, 0, 0))
    at = [(-0.3, 0.3, 0.02, 0.09), (0.02, 0.56, 0.02, 0.075), (0.26, 0.98, 0.0, 0.06), (0.14, 1.32, 0.0, 0.045), (-0.16, 1.4, 0.02, 0.03)]
    for a, b in zip(at, at[1:]):
        m = tuple((u + v) / 2 for u, v in zip(a, b))
        p.tube([a, (m[0], m[1], m[2], max(a[3], b[3]) * 1.12), (*b[:3], b[3] * 0.9)], shell, 7, 2)
        p.ball(b[:3], b[3] * 1.15, joint)
        for k in range(4):
            t = (k + 0.5) / 4
            x, y, z = (a[i] + (b[i] - a[i]) * t for i in range(3))
            p.tube([(x, y, z + a[3] * 0.7, 0.012), (x - 0.03, y + 0.02, z + a[3] * 0.7 + 0.09, 0.002)], DARK, 4, 1)
    p.tube([(-0.16, 1.4, 0.02, 0.03), (-0.32, 1.34, 0.04, 0.02), (-0.4, 1.2, 0.05, 0.002)], DARK, 6, 2)


@trophy
def bishop_book(p):
    violet = "#4b2f5c"
    p.lathe([(0, 0.24), (0.06, 0.24), (0.1, 0.08), (0.55, 0.06), (0.6, 0.12)], 8, OAK2)
    p.push((0, 0.62, 0), (32, 0, 0))
    p.box((-0.42, 0, -0.28), (0.42, 0.03, 0.28), OAK, 0.01)
    p.box((-0.42, 0.03, 0.25), (0.42, 0.07, 0.28), OAK2, 0.008)
    p.box((-0.38, 0.03, -0.25), (0.38, 0.05, 0.25), violet, 0.01)
    for s in (-1, 1):
        for k in range(4):
            y = 0.05 + 0.02 * k
            w = 0.36 - 0.012 * k
            p.hull([(s * 0.01, y, z) for z in (-0.23, 0.23)] + [(s * w, y, z) for z in (-0.23, 0.23)] + [(s * w * 0.4, y + 0.045, z) for z in (-0.23, 0.23)] + [(s * w, y + 0.012, z) for z in (-0.23, 0.23)]
                   + [(s * 0.01, y + 0.012, z) for z in (-0.23, 0.23)], mix("#ece4cd", "#d8ccaa", 0.3 * (k % 2)))
        for z in (-0.22, 0.22):
            p.box((s * 0.36 - 0.03, 0.03, z - 0.035), (s * 0.36 + 0.03, 0.062, z + 0.035), GOLD)
    p.tube([(0.03, 0.15, -0.23, 0.01), (0.02, 0.17, 0.0, 0.01), (0.03, 0.13, 0.26, 0.01), (0.04, 0.0, 0.36, 0.01)], "#a22b36", 4, 2)
    p.pop()
    p.ball((0.32, 0.72, -0.1), 0.05, "#c9b3ff", 1, GLOW)


@trophy
def favourite_collar(p):
    leather = "#6b3a24"
    cushion(p, "#7a5a2c")
    p.lathe([(0.14, 0.31), (0.16, 0.33), (0.34, 0.33), (0.36, 0.31), (0.36, 0.28), (0.14, 0.28), (0.14, 0.31)], 18, leather, cap=False)
    for y in (0.17, 0.33):
        ring(p, (0, y, 0), 0.333, 0.012, GOLD, 18)
    for i in range(12):
        a = math.tau * (i + 0.5) / 12
        c, s = math.cos(a), math.sin(a)
        p.tube([(c * 0.32, 0.25, s * 0.32, 0.036), (c * 0.5, 0.27, s * 0.5, 0.004)], STEEL, 6, 1)
    ring(p, (0, 0.2, 0.42), 0.06, 0.016, IRON2, 10, (90, 0, 0))
    p.stud((0, 0.25, 0.33), 0.09, 0.03, GOLD2, 10)
    for i in range(5):  # what is left of the chain
        ring(p, (0.02 * i, 0.12 - 0.012 * i, 0.5 + 0.055 * i - 0.05), 0.04, 0.011, IRON2, 8, (90 * (i % 2), 0, 20))


@trophy
def waiting_chair(p):
    wood = "#3a2c28"
    p.push((0, 0, 0), (0, -14, 0))
    for sx in (-0.24, 0.24):
        for sz in (-0.22, 0.22):
            p.box((sx - 0.03, 0, sz - 0.03), (sx + 0.03, 0.46 if sz > 0 else 1.3, sz + 0.03), wood, 0.01)
        p.box((sx - 0.02, 0.16, -0.2), (sx + 0.02, 0.2, 0.2), wood)
        p.box((sx - 0.035, 0.7, -0.22), (sx + 0.035, 0.75, 0.26), wood, 0.01)
        p.box((sx - 0.03, 0.46, 0.19), (sx + 0.03, 0.7, 0.25), wood)
        p.ball((sx, 1.34, -0.22), 0.045, IRON2)
        p.box((sx - 0.045, 0.72, 0.02), (sx + 0.045, 0.79, 0.08), "#6b3a24")  # straps, undone
        p.tube([(sx * 1.2, 0.77, 0.05, 0.016), (sx * 1.45, 0.66, 0.06, 0.014), (sx * 1.4, 0.5, 0.05, 0.012)], "#6b3a24", 4, 2)
    p.box((-0.28, 0.44, -0.24), (0.28, 0.5, 0.27), mix(wood, OAK, 0.3), 0.015)
    for y in (0.74, 0.94, 1.14):
        p.box((-0.24, y, -0.235), (0.24, y + 0.1, -0.2), mix(wood, OAK, 0.2), 0.012)
    for i in range(9):  # how long he counted
        p.box((-0.16 + 0.035 * i, 0.965, -0.2), (-0.152 + 0.035 * i, 1.02, -0.194), "#b9a98a")
    p.pop()


@trophy
def last_banner_pole(p):
    p.rock((0, 0.07, 0), (0.28, 0.11, 0.26), "#57504a", 22)
    p.push((0, 0.05, 0), (0, 0, -4))
    p.tube([(0, 0, 0, 0.034), (0, 1.75, 0, 0.026)], OAK2, 7, 1)
    p.hull([(0, 2.12, 0), (0.07, 1.84, 0), (-0.07, 1.84, 0), (0, 1.84, 0.02), (0, 1.84, -0.02), (0, 1.74, 0)], STEEL)
    p.tube([(-0.36, 1.66, 0.03, 0.018), (0.36, 1.66, 0.03, 0.018)], OAK3, 5, 1)
    red = "#8e1f22"
    cols = 8
    foot = [0.92, 0.84, 0.98, 0.74, 0.9, 0.7, 1.02, 0.86, 0.95]
    for side in (1, -1):
        for i in range(cols):
            for k in range(4):
                def at(u, v):
                    x = -0.34 + 0.68 * u / cols
                    low = foot[u]
                    y = 1.64 - (1.64 - low) * v / 4
                    return x, y, 0.05 + 0.035 * math.sin(u * 1.5 + v * 0.7) * (v / 4 + 0.3) + side * 0.004
                q = [at(i, k + 1), at(i + 1, k + 1), at(i + 1, k), at(i, k)]
                p.face(q if side > 0 else list(reversed(q)), "#d8a63c" if k == 0 else mix(red, "#5d1417", 0.3 * (i % 2)))
    for s in (-1, 1):  # a red axe on it
        p.hull([(s * 0.03, 1.42, 0.1), (s * 0.18, 1.5, 0.095), (s * 0.2, 1.3, 0.095), (s * 0.18, 1.16, 0.095), (s * 0.03, 1.24, 0.1)], "#e6d9b8")
    p.box((-0.018, 1.0, 0.09), (0.018, 1.52, 0.108), "#e6d9b8")
    p.pop()


# ---------------------------------------------------------------- won for the realm

@trophy
def march_drum(p):
    p.box((-0.3, 0, -0.2), (0.3, 0.06, 0.2), OAK3, 0.02)
    p.push((0, 0.4, 0), (72, 12, 0))
    p.lathe([(-0.24, 0.34), (0.24, 0.34)], 18, "#7c2a28", cap=False)
    for y in (-0.24, 0.2):
        p.lathe([(y, 0.36), (y + 0.04, 0.36)], 18, OAK, cap=True)
    p.lathe([(0.235, 0.33), (0.25, 0.3)], 18, "#d9c9a2")
    for i in range(9):
        a0, a1, a2 = (math.tau * (i + k) / 9 for k in (0, 0.5, 1))
        for a, b, y0, y1 in ((a0, a1, -0.2, 0.2), (a1, a2, 0.2, -0.2)):
            p.tube([(math.cos(a) * 0.352, y0, math.sin(a) * 0.352, 0.009), (math.cos(b) * 0.352, y1, math.sin(b) * 0.352, 0.009)], "#d9c9a2", 4, 1)
    p.hull([(-0.02, 0.252, -0.05), (0.03, 0.252, 0.12), (0.12, 0.252, -0.02), (0.02, 0.254, 0.02)], DARK)  # where it was put through
    p.pop()
    for s in (-1, 1):
        p.tube([(s * 0.36, 0.05, 0.26, 0.017), (-s * 0.18, 0.12, 0.42, 0.012)], OAK, 5, 1)
        p.ball((-s * 0.2, 0.125, 0.43), 0.03, "#d9c9a2")


@trophy
def rift_shard(p):
    p.lathe([(0, 0.26), (0.08, 0.26), (0.12, 0.18)], 6, "#3d3a46")
    for i in range(3):
        a = math.tau * i / 3 + 0.5
        p.tube([(math.cos(a) * 0.2, 0.08, math.sin(a) * 0.2, 0.03), (math.cos(a) * 0.3, 0.42, math.sin(a) * 0.3, 0.024), (math.cos(a) * 0.17, 0.64, math.sin(a) * 0.17, 0.01)], IRON2, 5, 3)
    for (x, y, z), r, h, turn, c in (((0, 0.72, 0), 0.14, 0.52, (8, 0, 10), "#b06cff"), ((0.2, 0.5, 0.06), 0.06, 0.2, (0, 0, -24), "#d3a4ff"), ((-0.18, 0.94, -0.03), 0.05, 0.17, (0, 0, 30), "#d3a4ff"),
                                     ((0.13, 1.16, 0.04), 0.035, 0.12, (20, 0, -12), "#efd9ff")):
        p.push((x, y, z), turn)
        ringy = [(math.cos(math.tau * i / 5) * r, h * (0.12 if i % 2 else -0.1), math.sin(math.tau * i / 5) * r) for i in range(5)]
        p.hull(ringy + [(0, h, 0), (0, -h * 0.9, 0)], c, GLOW)
        p.pop()
    p.hull([(0.02, 0.5, 0.09), (0.09, 0.8, 0.11), (0.03, 1.02, 0.06), (0.0, 0.76, 0.14)], "#5a2f94")


@trophy
def giant_club(p):
    p.box((-0.34, 0, -0.26), (0.34, 0.1, 0.26), "#57504a", 0.03)
    p.push((0, 0.08, 0), (0, 0, -9))
    p.tube([(0, 0, 0, 0.1), (0.02, 0.6, 0, 0.1), (-0.03, 1.15, 0.02, 0.15), (0, 1.62, 0, 0.23), (0, 1.86, 0, 0.17)], "#5d4630", 9, 3, rough=0.1)
    for i in range(9):
        a, y = i * 2.4, 1.18 + 0.07 * i
        c, s = math.cos(a), math.sin(a)
        r = 0.15 + 0.07 * min(1.0, (y - 1.1) / 0.4)
        p.tube([(c * r * 0.8, y, s * r * 0.8, 0.045), (c * (r + 0.13), y + 0.03, s * (r + 0.13), 0.004)], BONE if i % 2 else IRON2, 5, 1)
    for y in (0.16, 0.26, 0.36, 0.46):
        ring(p, (0.005, y, 0), 0.105, 0.03, "#7a5a3a", 9, (8, 0, 0))
    p.tube([(-0.02, 1.02, 0.12, 0.02), (-0.2, 0.86, 0.16, 0.016), (-0.24, 0.6, 0.14, 0.02)], "#8b7a62", 4, 2)
    p.skull((-0.24, 0.46, 0.14), 0.07, BONE, small=True)
    p.pop()


@trophy
def siege_ram(p):
    p.box((-0.3, 0, -0.44), (0.3, 0.08, 0.3), OAK3, 0.02)
    for z in (-0.32, 0.02):
        for s in (-1, 1):
            p.hull([(s * 0.24 + e, 0.08, z + q) for e in (-0.04, 0.04) for q in (-0.05, 0.05)] + [(s * 0.12 + e, 0.4, z + q) for e in (-0.04, 0.04) for q in (-0.05, 0.05)], OAK2)
    p.push((0, 0.52, 0))
    p.tube([(0, 0, -0.5, 0.17), (0, 0, 0.12, 0.17)], "#6b4d32", 10, 1)
    for z in (-0.36, -0.06):
        p.push((0, 0, z), (90, 0, 0))
        p.lathe([(-0.04, 0.185), (0.04, 0.185)], 12, IRON2)
        p.pop()
    p.carve([("ball", (0, 0.02, 0.2), (0.2, 0.22, 0.18)), ("tube", [(0, 0.02, 0.28, 0.14, 0.15), (0, -0.05, 0.52, 0.1, 0.1)]), ("ball", (0, 0.14, 0.26), (0.17, 0.08, 0.1))], 420, 0.03, 2, IRON)
    for s in (-1, 1):
        ringed = []
        for i in range(12):  # its horns
            a = 0.5 + i * 0.42
            r = 0.2 * (1 - i / 17)
            ringed.append((s * (0.2 + i * 0.016), 0.02 + math.cos(a) * r, 0.14 - math.sin(a) * r * -1.0 - 0.12, 0.065 * (1 - i / 13)))
        p.tube(ringed, IRON2, 7, 1)
        p.ball((s * 0.11, 0.06, 0.38), 0.025, EMBER, 1, GLOW)
        p.ball((s * 0.045, -0.05, 0.6), 0.02, DARK, 0)
    p.pop()


# ---------------------------------------------------------------- what they stand on

def plinth_timber(p):
    p.box((-0.6, 0, -0.6), (0.6, 0.14, 0.6), OAK3, 0.03)
    for s in (-1, 1):
        for q in (-1, 1):
            p.box((s * 0.46 - 0.07, 0.14, q * 0.46 - 0.07), (s * 0.46 + 0.07, 0.86, q * 0.46 + 0.07), OAK2, 0.02)
    p.box((-0.44, 0.14, -0.44), (0.44, 0.86, 0.44), OAK, 0.02)
    p.box((-0.6, 0.86, -0.6), (0.6, 1.0, 0.6), OAK2, 0.035)


def plinth_stone(p):
    p.box((-0.66, 0, -0.66), (0.66, 0.16, 0.66), "#847f75", 0.04)
    p.box((-0.56, 0.16, -0.56), (0.56, 0.26, 0.56), "#98938a", 0.05)
    p.box((-0.48, 0.26, -0.48), (0.48, 0.82, 0.48), "#8f8a80", 0.04)
    p.box((-0.58, 0.82, -0.58), (0.58, 0.9, 0.58), "#98938a", 0.04)
    p.box((-0.64, 0.9, -0.64), (0.64, 1.0, 0.64), "#a09a8e", 0.03)


def plinth_marble(p):
    p.lathe([(0, 0.72), (0.14, 0.72), (0.16, 0.66)], 8, "#4a4650", turn=0.5)
    p.lathe([(0.16, 0.6), (0.24, 0.62), (0.3, 0.52)], 8, GOLD, turn=0.5)
    p.lathe([(0.28, 0.54), (0.82, 0.5)], 8, "#d6cdbc", turn=0.5)
    p.lathe([(0.8, 0.52), (0.88, 0.6), (0.9, 0.6)], 8, GOLD, turn=0.5)
    p.lathe([(0.9, 0.68), (1.0, 0.68)], 8, "#ddd5c5", turn=0.5)


def plate(p, z):
    """The brass one reads its name on."""
    p.box((-0.24, 0.46, z), (0.24, 0.7, z + 0.02), BRASS, 0.008)
    for s in (-1, 1):
        for y in (0.49, 0.67):
            p.stud((s * 0.21, y, z + 0.02), 0.014, 0.01, GOLD2, 5)


def build_trophies():
    out = []
    names = [t[0] for t in TROPHIES]
    assert set(names) == set(ALL), set(names) ^ set(ALL)
    for name in names:
        p = Piece(name, FREE)
        ALL[name](p)
        out.append(p)
    for style, make, z in (("timber", plinth_timber, 0.44), ("stone", plinth_stone, 0.48), ("marble", plinth_marble, 0.49)):
        p = Piece(f"plinth_{style}", FREE)
        make(p)
        plate(p, z)
        out.append(p)
    made = []
    for p in out:
        ob, count = p.bake(rays=24, reach=0.6, dark=0.45)
        xs = [v.co for v in ob.data.vertices]
        made.append(ob)
        print(f"[halls] {p.name}: {count} triangles, {max(v.x for v in xs) - min(v.x for v in xs):.2f} wide, {max(v.z for v in xs):.2f} high")
    return made


__all__ = ["build_trophies", "FLAME"]
