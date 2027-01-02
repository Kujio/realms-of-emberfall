"""The furniture of homes and halls (tools/homes.py PIECES), for tools/blender/build_homes.py. Runs inside Blender (bpy).

Each piece is modelled round the y axis with the floor at y = 0, its front toward +z, no wider or deeper than the table says; what
hangs on a wall has the wall in the plane z = 0 and its foot at y = 0. It is made with stonework.py's Piece and known by its id."""
import math

from hall_room import BRASS, CLOTH, EMBER, FLAME, GOLD, GOLD2, IRON, IRON2, OAK, OAK2, OAK3, WAX, mix
from stonework import FREE, GLOW, WALL, Piece

ASH, ASH2, YEW, YEW2, LIVE, LIVE2, HEART, HEART2 = "#b48d5c", "#96703f", "#96572f", "#74401f", "#85794a", "#655b33", "#6e2f22", "#4f2018"
LINEN, LINEN2, STRAW, DOWN = "#d8ccb0", "#bfb08f", "#c9a956", "#e6dfcf"
RED, BLUE, GREEN, PLUM, OCHRE = "#8c3328", "#34506e", "#4f6a3c", "#5c3a52", "#b9853a"
BONE, STEEL, DARK, COPPER, GLASS, CLAY = "#d3c8aa", "#9a9ca6", "#241f1c", "#b36a3d", "#a9c4bd", "#a2613c"
LEAF, LEAF2, EARTH = "#557a3a", "#7a9a4a", "#3a2a1d"
ALL = {}


def piece(fn):
    ALL[fn.__name__] = fn
    return fn


def legs(p, x, z, h, t, colour, lean=0.0, z2=None):
    for sx in (-1, 1):
        for sz in (-1, 1):
            a, b = sx * x, sz * (z if sz > 0 or z2 is None else z2)
            p.hull([(a + e * t + sx * lean * (1 - k), h * k, b + f * t + sz * lean * (1 - k)) for e in (-1, 1) for f in (-1, 1) for k in (0, 1)], colour)


def pillow(p, lo, hi, colour, b=0.05):
    p.box(lo, hi, colour, b)


def planks(p, x0, x1, y0, y1, z0, z1, n, colours, b=0.012, along="x"):
    """A top of `n` boards that run along x or z."""
    for i in range(n):
        a, c = i / n, (i + 1) / n
        shade = p.rng.choice(colours)
        if along == "x":
            p.box((x0, y0, z0 + (z1 - z0) * a + 0.003), (x1, y1, z0 + (z1 - z0) * c - 0.003), shade, b)
        else:
            p.box((x0 + (x1 - x0) * a + 0.003, y0, z0), (x0 + (x1 - x0) * c - 0.003, y1, z1), shade, b)


def flame(p, x, y, z, k=1.0):
    p.ball((x, y + 0.045 * k, z), (0.018 * k, 0.045 * k, 0.018 * k), FLAME, 0, GLOW)


def candle(p, x, y, z, high=0.14, r=0.022, lit=True):
    p.lathe([(y, r), (y + high, r * 0.92)], 6, WAX, (x, z))
    if lit:
        flame(p, x, y + high, z)


def books(p, x0, x1, y, high, deep, z=0.0, full=1.0):
    x = x0
    while x < x1 - 0.03:
        w = p.rng.uniform(0.03, 0.06)
        if p.rng.random() < full:
            h = high * p.rng.uniform(0.66, 0.96)
            p.box((x, y, z - deep / 2), (min(x + w - 0.004, x1), y + h, z + deep / 2 * p.rng.uniform(0.6, 1.0)), p.rng.choice((RED, BLUE, GREEN, OAK3, PLUM, "#8a7448", "#3b3f46")))
        x += w


def leaves(p, at, n, long, colour, colour2, lift=0.6, droop=0.5, wide=0.05, turn=0.0):
    """Fronds that rise from a point and bend over."""
    x, y, z = at
    for i in range(n):
        a = math.tau * (i + turn) / n + p.rng.uniform(-0.2, 0.2)
        k = long * p.rng.uniform(0.8, 1.1)
        c, s = math.cos(a), math.sin(a)
        pts = [(0.0, 0.0), (k * 0.35, k * lift * 0.8), (k * 0.72, k * lift * 0.9), (k, k * lift * (1 - droop))]
        last = None
        for j, (r, h) in enumerate(pts):
            w = wide * (0.5, 1.0, 0.75, 0.05)[j]
            q = ((x + c * r - s * w, y + h, z + s * r + c * w), (x + c * r + s * w, y + h, z + s * r - c * w))
            if last:
                col = colour if i % 2 else colour2
                p.face([last[0], last[1], q[1], q[0]], col)
                p.face([q[0], q[1], last[1], last[0]], col, 0.7)
            last = q


def tuft(p, at, r, colours, n=9):
    for _ in range(n):
        a, h = p.rng.uniform(0, math.tau), p.rng.uniform(-0.6, 1.0)
        q = r * math.sqrt(1 - min(0.99, h * h)) * 0.62
        k = r * p.rng.uniform(0.42, 0.62)
        p.rock((at[0] + math.cos(a) * q, at[1] + h * r * 0.62, at[2] + math.sin(a) * q), (k, k * 0.85, k), p.rng.choice(colours), 9)


def pot(p, r, h, colour=CLAY, at=(0, 0), y=0.0):
    p.lathe([(y, r * 0.68), (y + h * 0.82, r * 0.92), (y + h * 0.84, r), (y + h, r)], 12, colour, at)
    p.lathe([(y + h * 0.9, r * 0.84), (y + h + 0.004, r * 0.84)], 12, EARTH, at)


def flat(p, outline, y, colour, shade=0.86, rim=0.0):
    """A cloth on the floor, and its edge."""
    p.face([(x, y, z) for x, z in reversed(outline)], colour, shade)
    if rim:
        for i in range(len(outline)):
            (a, b), (c, d) = outline[i], outline[(i + 1) % len(outline)]
            p.face([(a, 0, b), (c, 0, d), (c, y, d), (a, y, b)][::-1], colour, 0.7)
            p.face([(a, 0, b), (c, 0, d), (c, y, d), (a, y, b)], colour, 0.7)


def rect(hx, hz, cx=0.0, cz=0.0):
    return [(cx - hx, cz - hz), (cx + hx, cz - hz), (cx + hx, cz + hz), (cx - hx, cz + hz)]


def disc(r, n=28, cx=0.0, cz=0.0):
    return [(cx + math.cos(math.tau * i / n) * r, cz + math.sin(math.tau * i / n) * r) for i in range(n)]


def bedding(p, hx, hz, y, sheet, cover, trim, pillows=1, high=0.16):
    """A mattress whose head is at -z, its cover turned down."""
    p.box((-hx, y, -hz), (hx, y + high, hz), sheet, 0.05)
    p.box((-hx - 0.02, y + 0.03, -hz * 0.3), (hx + 0.02, y + high + 0.045, hz + 0.015), cover, 0.05)
    p.box((-hx - 0.025, y + high * 0.4, -hz * 0.44), (hx + 0.025, y + high + 0.06, -hz * 0.28), trim, 0.03)
    w = 2 * hx / pillows
    for i in range(pillows):
        c = -hx + w * (i + 0.5)
        p.push((c, y + high - 0.01, -hz * 0.72), (-9, p.rng.uniform(-5, 5), 0))
        p.box((-w * 0.42, 0, -0.15), (w * 0.42, 0.13, 0.15), DOWN, 0.06)
        p.pop()


# ---------------------------------------------------------------- to sit on

@piece
def plank_stool(p):
    p.lathe([(0.42, 0.22), (0.48, 0.225), (0.485, 0.2)], 10, ASH)
    for i in range(3):
        a = math.tau * i / 3 + 0.3
        p.tube([(math.cos(a) * 0.21, 0, math.sin(a) * 0.21, 0.026), (math.cos(a) * 0.11, 0.43, math.sin(a) * 0.11, 0.03)], ASH2, 6, 1)


@piece
def kitchen_chair(p):
    legs(p, 0.19, 0.2, 0.44, 0.024, ASH2, 0.02)
    p.box((-0.235, 0.43, -0.22), (0.235, 0.475, 0.25), ASH, 0.015)
    for s in (-1, 1):
        p.hull([(s * 0.2 + e, y, z + f) for e in (-0.022, 0.022) for f in (-0.022, 0.022) for y, z in ((0.47, -0.2), (0.95, -0.25))], ASH2)
    for y in (0.62, 0.84):
        p.box((-0.2, y, -0.25 + 0.01), (0.2, y + 0.09, -0.21), ASH, 0.012)


@piece
def ladder_back_chair(p):
    legs(p, 0.2, 0.21, 0.46, 0.022, YEW2)
    for z in (-0.19, 0.2):
        p.tube([(-0.2, 0.2, z, 0.014), (0.2, 0.2, z, 0.014)], YEW2, 5, 1)
    for i in range(6):  # rush, woven from the sides to the middle
        k = 1 - i / 6
        p.box((-0.23 * k, 0.44 + i * 0.004, -0.22 * k), (0.23 * k, 0.462 + i * 0.006, 0.24 * k), STRAW if i % 2 else "#b3924a", 0.004)
    for s in (-1, 1):
        p.tube([(s * 0.21, 0.44, -0.21, 0.022), (s * 0.215, 0.8, -0.23, 0.02), (s * 0.21, 1.12, -0.27, 0.018)], YEW, 6, 2)
        p.ball((s * 0.21, 1.15, -0.27), 0.03, YEW, 1)
    for i in range(5):
        y = 0.56 + i * 0.115
        p.box((-0.2, y, -0.22 - i * 0.01 - 0.012), (0.2, y + 0.055, -0.22 - i * 0.01 + 0.008), YEW, 0.01)


@piece
def cushioned_chair(p):
    legs(p, 0.22, 0.23, 0.4, 0.03, YEW2, 0.02)
    p.box((-0.27, 0.38, -0.26), (0.27, 0.44, 0.28), YEW, 0.02)
    pillow(p, (-0.25, 0.43, -0.22), (0.25, 0.54, 0.27), RED, 0.05)
    for s in (-1, 1):
        p.box((s * 0.24 - 0.03, 0.44, -0.28), (s * 0.24 + 0.03, 1.02, -0.22), YEW2, 0.012)
        p.ball((s * 0.24, 1.05, -0.25), 0.038, BRASS, 1)
    pillow(p, (-0.2, 0.58, -0.28), (0.2, 0.95, -0.2), RED, 0.04)
    for x in (-0.1, 0, 0.1):
        for y in (0.68, 0.84):
            p.stud((x, y, -0.2), 0.014, 0.01, BRASS, 5)


@piece
def high_backed_chair(p):
    legs(p, 0.26, 0.28, 0.44, 0.04, LIVE2)
    p.box((-0.32, 0.42, -0.31), (0.32, 0.5, 0.34), LIVE, 0.02)
    pillow(p, (-0.27, 0.49, -0.24), (0.27, 0.57, 0.31), GREEN, 0.04)
    for s in (-1, 1):
        p.box((s * 0.29 - 0.04, 0.44, -0.34), (s * 0.29 + 0.04, 1.5, -0.26), LIVE2, 0.015)
        p.lathe([(1.5, 0.05), (1.56, 0.055), (1.64, 0.0)], 6, GOLD, (s * 0.29, -0.3))
        p.box((s * 0.3 - 0.035, 0.74, -0.28), (s * 0.3 + 0.035, 0.79, 0.3), LIVE, 0.015)
        p.box((s * 0.3 - 0.03, 0.5, 0.23), (s * 0.3 + 0.03, 0.75, 0.29), LIVE2, 0.012)
    p.slab([(-0.25, 0.6), (0.25, 0.6), (0.25, 1.4), (0.12, 1.5), (0, 1.56), (-0.12, 1.5), (-0.25, 1.4)], -0.33, -0.27, LIVE, 0.012)
    pillow(p, (-0.19, 0.68, -0.28), (0.19, 1.3, -0.225), GREEN, 0.025)


@piece
def rocking_chair(p):
    for s in (-1, 1):
        p.tube([(s * 0.25, 0.1, 0.44, 0.02), (s * 0.25, 0.03, 0.2, 0.022), (s * 0.25, 0.025, -0.1, 0.022), (s * 0.25, 0.1, -0.44, 0.02)], YEW2, 5, 3)
        for z, top in ((0.18, 0.66), (-0.16, 0.44)):
            p.tube([(s * 0.25, 0.04, z, 0.02), (s * 0.24, top, z * 1.05, 0.02)], YEW, 6, 1)
        p.tube([(s * 0.24, 0.44, -0.18, 0.022), (s * 0.24, 0.8, -0.26, 0.022), (s * 0.235, 1.12, -0.38, 0.02)], YEW, 6, 2)
        p.box((s * 0.25 - 0.035, 0.65, -0.24), (s * 0.25 + 0.035, 0.685, 0.26), YEW, 0.015)
    p.box((-0.26, 0.4, -0.2), (0.26, 0.44, 0.24), YEW, 0.015)
    p.box((-0.235, 1.02, -0.38), (0.235, 1.14, -0.345), YEW2, 0.015)
    for i in range(5):
        x = -0.17 + 0.085 * i
        p.tube([(x, 0.44, -0.17, 0.011), (x, 0.75, -0.25, 0.012), (x, 1.04, -0.355, 0.011)], YEW, 5, 2)
    p.push((0, 0.45, 0.02), (0, 6, 0))
    pillow(p, (-0.2, 0, -0.18), (0.2, 0.07, 0.18), BLUE, 0.03)
    p.pop()


@piece
def reading_armchair(p):
    c, c2 = "#6b3b2c", "#7d4835"
    for x in (-0.36, 0.36):
        for z in (-0.36, 0.36):
            p.lathe([(0, 0.03), (0.1, 0.045)], 6, HEART2, (x, z))
    p.box((-0.44, 0.1, -0.42), (0.44, 0.34, 0.42), c, 0.05)
    pillow(p, (-0.29, 0.32, -0.26), (0.29, 0.5, 0.46), c2, 0.07)
    for s in (-1, 1):
        p.box((s * 0.37 - 0.1, 0.12, -0.4), (s * 0.37 + 0.1, 0.6, 0.4), c, 0.05)
        p.tube([(s * 0.38, 0.6, -0.3, 0.1), (s * 0.38, 0.6, 0.36, 0.1)], c2, 8, 1)
        p.push((s * 0.38, 0.6, 0.46))
        p.stud((0, 0, 0), 0.07, 0.015, BRASS, 8)
        p.pop()
        p.box((s * 0.35 - 0.09, 0.6, -0.44), (s * 0.35 + 0.09, 1.06, -0.18), c, 0.06)
    p.box((-0.36, 0.3, -0.47), (0.36, 1.14, -0.28), c, 0.08)
    pillow(p, (-0.28, 0.48, -0.34), (0.28, 1.06, -0.2), c2, 0.07)
    for x in (-0.14, 0, 0.14):
        for y in (0.66, 0.82, 0.98):
            p.stud((x, y, -0.2), 0.014, 0.008, BRASS, 5)


@piece
def pine_bench(p):
    planks(p, -0.75, 0.75, 0.4, 0.46, -0.18, 0.18, 2, (ASH, "#c29a66"))
    for s in (-1, 1):
        p.box((s * 0.58 - 0.03, 0, -0.16), (s * 0.58 + 0.03, 0.4, 0.16), ASH2, 0.012)
    p.box((-0.58, 0.18, -0.02), (0.58, 0.25, 0.02), ASH2, 0.01)


@piece
def hearth_settle(p):
    for s in (-1, 1):
        p.push((s * 0.82, 0, 0), (0, 90, 0))
        p.slab([(-0.32, 0), (0.33, 0), (0.33, 1.34), (0.16, 1.4), (0.1, 1.1), (0.06, 0.78), (-0.2, 0.74), (-0.32, 0.64)], -0.03, 0.03, LIVE2, 0.0)
        p.pop()
    p.box((-0.8, 0.1, -0.28), (0.8, 0.4, 0.26), LIVE, 0.01)
    for i in range(3):
        p.box((-0.76 + 0.515 * i, 0.15, 0.255), (-0.28 + 0.515 * i, 0.35, 0.275), LIVE2, 0.01)
    p.box((-0.8, 0.4, -0.3), (0.8, 0.45, 0.31), LIVE, 0.015)
    for i in range(8):
        a = -0.8 + 0.2 * i
        p.box((a + 0.004, 0.44, -0.3), (a + 0.196, 1.32, -0.26), p.rng.choice((LIVE, "#7c7043")), 0.01)
    p.box((-0.82, 1.3, -0.33), (0.82, 1.4, -0.22), LIVE2, 0.02)
    pillow(p, (-0.74, 0.44, -0.24), (0.74, 0.52, 0.29), OCHRE, 0.035)
    for x, t, c in ((-0.52, 9, RED), (0.56, -12, BLUE)):
        p.push((x, 0.53, -0.14), (-16, t, 0))
        pillow(p, (-0.19, 0, -0.06), (0.19, 0.34, 0.06), c, 0.05)
        p.pop()


# ---------------------------------------------------------------- to put things on

@piece
def side_table(p):
    p.lathe([(0.57, 0.27), (0.585, 0.3), (0.62, 0.3)], 14, ASH)
    p.lathe([(0.1, 0.05), (0.2, 0.035), (0.34, 0.055), (0.46, 0.035), (0.57, 0.06)], 8, ASH2)
    for i in range(3):
        a = math.tau * i / 3 + 0.5
        p.tube([(0, 0.16, 0, 0.03), (math.cos(a) * 0.14, 0.1, math.sin(a) * 0.14, 0.028), (math.cos(a) * 0.25, 0.02, math.sin(a) * 0.25, 0.022)], ASH2, 6, 2)


@piece
def round_table(p):
    p.lathe([(0.7, 0.56), (0.73, 0.62), (0.78, 0.62)], 20, ASH)
    p.lathe([(0.06, 0.1), (0.14, 0.09), (0.2, 0.055), (0.4, 0.09), (0.56, 0.06), (0.7, 0.13)], 10, ASH2)
    for i in range(4):
        a = math.tau * (i + 0.5) / 4
        p.tube([(0, 0.18, 0, 0.05), (math.cos(a) * 0.24, 0.13, math.sin(a) * 0.24, 0.045), (math.cos(a) * 0.46, 0.035, math.sin(a) * 0.46, 0.035)], ASH2, 6, 2)
    for i in range(1, 6):  # the joints between its boards
        z = -0.62 + 1.24 * i / 6
        x = math.sqrt(max(0, 0.6 ** 2 - z * z))
        p.face([(-x, 0.782, z + 0.005), (x, 0.782, z + 0.005), (x, 0.782, z - 0.005), (-x, 0.782, z - 0.005)], ASH2, 0.6)


@piece
def plank_table(p):
    planks(p, -0.95, 0.95, 0.74, 0.8, -0.48, 0.48, 4, (ASH, "#bd9562", "#a98351"))
    for s in (-1, 1):
        x = s * 0.68
        for q in (-1, 1):
            p.hull([(x + e, y, q * z + f) for e in (-0.035, 0.035) for f in (-0.035, 0.035) for y, z in ((0, 0.4), (0.74, 0.16))], ASH2)
        p.box((x - 0.045, 0.66, -0.42), (x + 0.045, 0.74, 0.42), ASH2, 0.012)
        p.box((x - 0.025, 0.28, -0.32), (x + 0.025, 0.35, 0.32), ASH2, 0.01)
    p.box((-0.68, 0.29, -0.03), (0.68, 0.34, 0.03), ASH2, 0.008)


@piece
def writing_desk(p):
    p.box((-0.75, 0.76, -0.4), (0.75, 0.82, 0.4), LIVE, 0.02)
    p.box((-0.6, 0.821, -0.24), (0.6, 0.826, 0.32), "#3f4a33")
    for s in (-1, 1):
        x = s * 0.52
        p.box((x - 0.19, 0.06, -0.36), (x + 0.19, 0.76, 0.35), LIVE2, 0.015)
        for i in range(3):
            y = 0.1 + 0.22 * i
            p.box((x - 0.16, y, 0.345), (x + 0.16, y + 0.19, 0.37), LIVE, 0.012)
            p.ball((x, y + 0.1, 0.38), 0.018, BRASS, 1)
    p.box((-0.33, 0.62, -0.34), (0.33, 0.76, 0.32), LIVE2, 0.01)
    p.box((-0.72, 0.82, -0.39), (0.72, 1.02, -0.24), LIVE2, 0.012)
    for i in range(5):
        x = -0.68 + 0.276 * i
        p.box((x, 0.84, -0.25), (x + 0.25, 1.0, -0.235), DARK)
        if i % 2 == 0:
            for k in range(3):
                p.tube([(x + 0.06 + 0.06 * k, 0.87 + 0.03 * (k % 2), -0.3, 0.02), (x + 0.06 + 0.06 * k, 0.87 + 0.03 * (k % 2), -0.2, 0.02)], LINEN, 6, 1)
    p.push((0.02, 0.83, 0.08), (0, 8, 0))
    p.box((-0.16, 0, -0.12), (0.16, 0.006, 0.12), LINEN)
    for i in range(5):
        p.box((-0.12, 0.007, -0.09 + 0.035 * i), (0.1 - 0.03 * (i == 4), 0.0075, -0.083 + 0.035 * i), DARK)
    p.pop()
    p.lathe([(0.826, 0.035), (0.87, 0.04), (0.88, 0.02)], 8, DARK, (0.3, 0.02))
    p.tube([(0.3, 0.87, 0.02, 0.004), (0.34, 0.98, 0.0, 0.016), (0.39, 1.07, -0.02, 0.003)], DOWN, 4, 2)


@piece
def feast_table(p):
    planks(p, -1.7, 1.7, 0.75, 0.84, -0.6, 0.6, 4, (HEART, "#7a382a", "#642a1e"), 0.02)
    p.box((-1.6, 0.68, -0.52), (1.6, 0.75, 0.52), HEART2, 0.015)
    for x in (-1.3, 0.0, 1.3):
        for z in (-0.34, 0.34):
            p.lathe([(0.1, 0.08), (0.16, 0.06), (0.24, 0.1), (0.4, 0.11), (0.5, 0.06), (0.56, 0.085), (0.68, 0.085)], 8, HEART, (x, z))
        p.box((x - 0.09, 0, -0.5), (x + 0.09, 0.1, 0.5), HEART2, 0.03)
    p.box((-1.3, 0.1, -0.05), (1.3, 0.17, 0.05), HEART2, 0.015)
    for i in range(12):
        x = -1.54 + 0.28 * i
        for s in (-1, 1):
            p.push((x, 0.715, s * 0.52), (0, 0 if s > 0 else 180, 0))
            p.stud((0, 0, 0), 0.03, 0.02, GOLD, 4)
            p.pop()


@piece
def kitchen_dresser(p):
    p.box((-0.78, 0.06, -0.28), (0.78, 0.84, 0.27), LIVE, 0.015)
    p.box((-0.8, 0.84, -0.3), (0.8, 0.9, 0.3), LIVE2, 0.02)
    p.box((-0.74, 0, -0.25), (0.74, 0.07, 0.24), LIVE2)
    for i in range(3):
        x = -0.75 + 0.505 * i
        p.box((x, 0.64, 0.265), (x + 0.49, 0.81, 0.285), LIVE2, 0.01)
        p.ball((x + 0.245, 0.725, 0.295), 0.018, BRASS, 1)
        p.box((x, 0.1, 0.265), (x + 0.49, 0.61, 0.285), LIVE2, 0.01)
        p.box((x + 0.07, 0.17, 0.284), (x + 0.42, 0.54, 0.29), LIVE, 0.006)
        p.ball((x + (0.44 if i < 2 else 0.05), 0.38, 0.295), 0.018, BRASS, 1)
    for s in (-1, 1):
        p.box((s * 0.76 - 0.03, 0.9, -0.29), (s * 0.76 + 0.03, 1.85, -0.04), LIVE2, 0.01)
    p.box((-0.76, 0.9, -0.3), (0.76, 1.85, -0.275), "#6f6740")
    p.box((-0.82, 1.85, -0.3), (0.82, 1.93, 0.0), LIVE2, 0.025)
    for y in (1.18, 1.5):
        p.box((-0.74, y, -0.28), (0.74, y + 0.03, -0.05), LIVE, 0.006)
    for y in (0.9, 1.21, 1.53):
        for i in range(5):
            x = -0.6 + 0.3 * i
            if y > 1.0 and (i + round(y * 10)) % 4 != 0:  # plates on edge
                p.push((x, y + 0.13, -0.22), (-12, 0, 0))
                ring = [(math.cos(math.tau * k / 12) * 0.12, math.sin(math.tau * k / 12) * 0.12, 0) for k in range(12)]
                p.face(ring, "#cfd3cf")
                p.face([(a * 0.66, b * 0.66, 0.004) for a, b, _ in ring], "#7f9bb0")
                p.face([(a * 0.58, b * 0.58, 0.006) for a, b, _ in ring], "#dcdcd4")
                p.pop()
            elif y > 1.0:
                p.lathe([(y, 0.05), (y + 0.1, 0.07), (y + 0.16, 0.04), (y + 0.19, 0.05)], 8, CLAY, (x, -0.16))
    p.lathe([(0.9, 0.11), (0.93, 0.17), (1.0, 0.19)], 12, "#8b8f88", (-0.4, 0.06))
    for i in range(5):
        a = math.tau * i / 5
        p.ball((-0.4 + math.cos(a) * 0.08, 1.01, 0.06 + math.sin(a) * 0.08), 0.045, p.rng.choice(("#a8482c", "#c99a3c")), 1)


# ---------------------------------------------------------------- to sleep in

@piece
def straw_pallet(p):
    p.box((-0.48, 0, -0.95), (0.48, 0.16, 0.95), LINEN2, 0.06)
    for i in range(26):
        a, z = p.rng.choice((-1, 1)), p.rng.uniform(-0.9, 0.9)
        p.tube([(a * 0.44, 0.06, z, 0.006), (a * 0.5, p.rng.uniform(0.02, 0.1), z + p.rng.uniform(-0.1, 0.1), 0.003)], STRAW, 3, 1)
    p.box((-0.49, 0.1, -0.05), (0.49, 0.2, 0.9), "#7d6a52", 0.05)
    p.box((-0.3, 0.14, -0.88), (0.3, 0.25, -0.58), LINEN, 0.05)


@piece
def plank_bed(p):
    for s in (-1, 1):
        for z, h in ((-1.0, 0.86), (1.0, 0.52)):
            p.box((s * 0.52 - 0.04, 0, z - 0.04), (s * 0.52 + 0.04, h, z + 0.04), YEW2, 0.012)
        p.box((s * 0.52 - 0.025, 0.24, -0.98), (s * 0.52 + 0.025, 0.38, 0.98), YEW, 0.012)
    for z, y0, y1 in ((-1.0, 0.3, 0.8), (1.0, 0.24, 0.48)):
        n = 3 if y1 > 0.6 else 2
        for i in range(n):
            a = y0 + (y1 - y0) * i / n
            p.box((-0.5, a + 0.008, z - 0.022), (0.5, a + (y1 - y0) / n - 0.008, z + 0.022), YEW, 0.01)
    bedding(p, 0.48, 0.94, 0.32, LINEN, "#6d7b62", LINEN2)


@piece
def quilted_bed(p):
    for s in (-1, 1):
        for z, h in ((-1.05, 1.08), (1.05, 0.66)):
            p.lathe([(0, 0.05), (0.1, 0.06), (h - 0.1, 0.05), (h - 0.06, 0.065), (h, 0.03)], 8, LIVE2, (s * 0.74, z))
            p.ball((s * 0.74, h + 0.03, z), 0.05, LIVE, 1)
        p.box((s * 0.75 - 0.03, 0.22, -1.03), (s * 0.75 + 0.03, 0.4, 1.03), LIVE, 0.012)
    p.slab([(-0.72, 0.3), (0.72, 0.3), (0.72, 0.84), (0.4, 1.0), (0, 1.06), (-0.4, 1.0), (-0.72, 0.84)], -1.08, -1.02, LIVE, 0.015)
    p.box((-0.72, 0.26, 1.02), (0.72, 0.58, 1.07), LIVE, 0.015)
    bedding(p, 0.72, 1.0, 0.34, LINEN, LINEN2, DOWN, 2, 0.2)
    cloths = (RED, BLUE, OCHRE, GREEN, PLUM, LINEN, "#7f9bb0")
    for i in range(7):  # the quilt's pieces
        for j in range(7):
            x0, z0 = -0.7 + 0.2 * i, -0.27 + 0.18 * j
            if z0 < 0.96:
                p.box((x0 + 0.004, 0.57, z0 + 0.004), (x0 + 0.196, 0.598, min(1.0, z0 + 0.176)), p.rng.choice(cloths), 0.01)


@piece
def canopy_bed(p):
    for s in (-1, 1):
        for z in (-1.12, 1.12):
            p.box((s * 0.88 - 0.07, 0, z - 0.07), (s * 0.88 + 0.07, 0.5, z + 0.07), HEART2, 0.015)
            p.lathe([(0.5, 0.05), (0.56, 0.07), (0.66, 0.045), (1.3, 0.05), (1.36, 0.065), (1.42, 0.045), (2.14, 0.04)], 8, HEART, (s * 0.88, z))
        p.box((s * 0.88 - 0.035, 0.22, -1.1), (s * 0.88 + 0.035, 0.44, 1.1), HEART, 0.012)
        p.box((s * 0.88 - 0.05, 2.12, -1.18), (s * 0.88 + 0.05, 2.24, 1.18), HEART2, 0.02)
    for z in (-1.12, 1.12):
        p.box((-0.93, 2.12, z - 0.05), (0.93, 2.24, z + 0.05), HEART2, 0.02)
    p.slab([(-0.84, 0.3), (0.84, 0.3), (0.84, 1.2), (0.5, 1.36), (0, 1.44), (-0.5, 1.36), (-0.84, 1.2)], -1.16, -1.08, HEART, 0.02)
    p.push((0, 1.1, -1.08))
    p.stud((0, 0, 0), 0.16, 0.03, GOLD, 8)
    p.pop()
    p.box((-0.84, 0.3, 1.08), (0.84, 0.62, 1.15), HEART, 0.02)
    c, c2 = "#5b2a3c", "#743950"
    for i in range(10):  # the cloth over it sags between its laths
        z0, z1 = -1.14 + 0.228 * i, -1.14 + 0.228 * (i + 1)
        y0, y1 = 2.2 - 0.05 * math.sin(math.pi * i / 10), 2.2 - 0.05 * math.sin(math.pi * (i + 1) / 10)
        q = [(-0.86, y0, z0), (-0.86, y1, z1), (0.86, y1, z1), (0.86, y0, z0)]
        p.face(q, c)
        p.face(list(reversed(q)), c2, 0.7)
    for s in (-1, 1):
        for i in range(12):  # a fringe
            z = -1.06 + 0.193 * i
            p.face([(s * 0.935, 2.14, z - 0.09), (s * 0.935, 2.14, z + 0.09), (s * 0.935, 1.96, z)][::s], c2)
            p.face([(s * 0.935, 2.14, z - 0.09), (s * 0.935, 2.14, z + 0.09), (s * 0.935, 1.96, z)][::-s], c2, 0.7)
        for z, d in ((-1.0, 1), (1.02, -1)):  # curtains, tied back
            p.tube([(s * 0.88, 2.1, z + d * 0.1, 0.11), (s * 0.88, 1.5, z + d * 0.06, 0.08), (s * 0.88, 1.0, z + d * 0.02, 0.045), (s * 0.88, 0.5, z + d * 0.06, 0.09), (s * 0.88, 0.08, z + d * 0.07, 0.1)], c, 7, 3)
            p.tube([(s * 0.88 - 0.06, 1.0, z + d * 0.02, 0.012), (s * 0.88 + 0.06, 1.0, z + d * 0.02, 0.012)], GOLD, 5, 1)
    for i in range(9):
        x = -0.8 + 0.2 * i
        p.face([(x - 0.1, 2.14, 1.175), (x + 0.1, 2.14, 1.175), (x, 1.96, 1.175)][::-1], c2)
        p.face([(x - 0.1, 2.14, 1.175), (x + 0.1, 2.14, 1.175), (x, 1.96, 1.175)], c2, 0.7)
    bedding(p, 0.84, 1.06, 0.36, DOWN, c2, GOLD2, 2, 0.24)


# ---------------------------------------------------------------- to keep things in

def coffer(p, w, h, d, wood, lid, metal, straps=(-0.36, 0.36), lock=BRASS):
    p.box((-w, 0.03, -d), (w, h * 0.64, d - 0.02), wood, 0.012)
    p.hull([(x, y, z) for x in (-w, w) for y, z in ((h * 0.66, -d), (h * 0.66, d - 0.02), (h * 0.88, d * 0.74), (h, d * 0.3), (h, -d * 0.3), (h * 0.88, -d * 0.74))], lid)
    for k in straps:
        x = k * 2 * w
        p.box((x - 0.03, 0.02, d - 0.025), (x + 0.03, h * 0.64, d - 0.005), metal)
        p.hull([(x + s, y * 1.01, z * 1.01) for s in (-0.03, 0.03) for y, z in ((h * 0.66, -d), (h * 0.66, d - 0.018), (h * 0.88, d * 0.75), (h, d * 0.3), (h, -d * 0.3), (h * 0.88, -d * 0.75))], metal)
    p.box((-0.05, h * 0.5, d - 0.03), (0.05, h * 0.74, d), lock, 0.008)
    p.ball((0, h * 0.58, d), 0.014, DARK, 0)


@piece
def small_chest(p):
    p.box((-0.38, 0.03, -0.25), (0.38, 0.38, 0.24), ASH, 0.012)
    p.box((-0.38, 0.4, -0.26), (0.38, 0.5, 0.26), ASH2, 0.02)
    for x in (-0.26, 0.26):
        p.box((x - 0.025, 0.02, 0.235), (x + 0.025, 0.4, 0.25), IRON)
        p.box((x - 0.025, 0.4, 0.25), (x + 0.025, 0.505, 0.263), IRON)
    p.box((-0.05, 0.3, 0.238), (0.05, 0.44, 0.26), BRASS, 0.006)
    for x in (-0.34, 0.34):
        for z in (-0.21, 0.2):
            p.box((x - 0.035, 0, z - 0.035), (x + 0.035, 0.05, z + 0.035), ASH2)


@piece
def travel_trunk(p):
    c = "#7a4d2e"
    p.box((-0.48, 0.03, -0.29), (0.48, 0.38, 0.28), c, 0.02)
    p.box((-0.49, 0.4, -0.295), (0.49, 0.56, 0.29), "#8a5936", 0.03)
    for x in (-0.3, 0.0, 0.3):
        p.box((x - 0.04, 0.02, 0.27), (x + 0.04, 0.4, 0.29), YEW2, 0.006)
        p.box((x - 0.04, 0.4, -0.3), (x + 0.04, 0.568, 0.298), YEW2, 0.006)
    for s in (-1, 1):
        for y0, y1 in ((0.02, 0.12), (0.44, 0.565)):
            for z in (-0.27, 0.24):
                p.box((s * 0.46 - 0.04, y0, z - 0.03), (s * 0.46 + 0.04, y1, z + 0.055), BRASS, 0.01)
        p.tube([(s * 0.49, 0.28, -0.08, 0.012), (s * 0.5, 0.23, 0.0, 0.014), (s * 0.49, 0.28, 0.08, 0.012)], DARK, 5, 2)
    p.box((-0.06, 0.32, 0.285), (0.06, 0.46, 0.3), BRASS, 0.006)
    for x in (-0.15, 0.15):  # labels of where it has been
        p.push((x, 0.2, 0.281), (0, 0, x * 60))
        p.box((-0.06, -0.05, 0), (0.06, 0.05, 0.003), LINEN if x < 0 else "#7f9bb0")
        p.pop()


@piece
def ironbound_chest(p):
    coffer(p, 0.56, 0.72, 0.34, HEART, "#7a382a", IRON, (-0.42, -0.14, 0.14, 0.42), GOLD)
    for s in (-1, 1):
        p.box((s * 0.55 - 0.02, 0.02, -0.34), (s * 0.55 + 0.03, 0.12, 0.33), IRON, 0.01)
        p.tube([(s * 0.57, 0.36, -0.1, 0.014), (s * 0.58, 0.28, 0.0, 0.016), (s * 0.57, 0.36, 0.1, 0.014)], IRON2, 5, 2)
    for x in (-0.47, -0.157, 0.157, 0.47):
        for y in (0.1, 0.24, 0.38):
            p.stud((x, y, 0.335), 0.016, 0.012, IRON2, 5)


@piece
def tall_wardrobe(p):
    p.box((-0.68, 0.08, -0.34), (0.68, 1.95, 0.32), LIVE, 0.015)
    p.box((-0.7, 0, -0.36), (0.7, 0.1, 0.35), LIVE2, 0.02)
    p.box((-0.7, 1.95, -0.36), (0.7, 2.06, 0.36), LIVE2, 0.03)
    for s in (-1, 1):
        x0, x1 = sorted((s * 0.015, s * 0.63))
        p.box((x0, 0.15, 0.315), (x1, 1.9, 0.34), LIVE2, 0.01)
        for y0, y1 in ((0.24, 0.86), (0.96, 1.8)):
            p.box((x0 + 0.08, y0, 0.338), (x1 - 0.08, y1, 0.35), LIVE, 0.01)
        p.ball((s * 0.06, 1.0, 0.355), 0.022, BRASS, 1)
        p.lathe([(0.1, 0.03), (1.95, 0.03)], 6, LIVE2, (s * 0.67, 0.32))
    p.push((0, 2.05, 0.0))
    p.slab([(-0.5, 0), (0.5, 0), (0.28, 0.1), (0, 0.16), (-0.28, 0.1)], 0.28, 0.34, LIVE2, 0.01)
    p.pop()


def case(p, hx, hz, high, rows, wood, dark, full):
    p.box((-hx, 0, -hz), (-hx + 0.045, high, hz), wood, 0.008)
    p.box((hx - 0.045, 0, -hz), (hx, high, hz), wood, 0.008)
    p.box((-hx, 0, -hz), (hx, high, -hz + 0.02), dark)
    p.box((-hx - 0.0, high - 0.05, -hz), (hx + 0.0, high, hz), wood, 0.012)
    for i in range(rows):
        y = 0.06 + (high - 0.1) * i / rows
        p.box((-hx + 0.04, y - 0.03, -hz + 0.01), (hx - 0.04, y, hz - 0.015), wood)
        full(y, (high - 0.1) / rows - 0.05)


@piece
def bookshelf(p):
    case(p, 0.65, 0.22, 1.95, 5, OAK2, OAK3, lambda y, h: books(p, -0.59, 0.59, y, h, 0.3, -0.02, 0.96))


@piece
def low_bookcase(p):
    case(p, 0.6, 0.2, 0.86, 2, ASH, ASH2, lambda y, h: books(p, -0.54, 0.54, y, h, 0.28, -0.02, 0.85))


@piece
def pantry_shelf(p):
    def jars(y, h):
        for i in range(5):
            x = -0.46 + 0.23 * i
            k = p.rng.random()
            if k < 0.62:
                c = p.rng.choice((CLAY, "#a9895a", "#5a6a55", "#b9ad92", "#8c3328", "#b9853a"))
                p.lathe([(y, 0.06), (y + h * 0.4, 0.085), (y + h * 0.66, 0.06), (y + h * 0.72, 0.065)], 8, c, (x, 0))
                p.lathe([(y + h * 0.72, 0.07), (y + h * 0.78, 0.06)], 8, LINEN, (x, 0))
            elif k < 0.82:
                p.rock((x, y + 0.08, 0), (0.09, 0.09, 0.08), LINEN2, 12)
            else:
                p.box((x - 0.09, y, -0.1), (x + 0.09, y + h * 0.55, 0.1), ASH2, 0.01)
    case(p, 0.6, 0.22, 1.7, 4, ASH, ASH2, jars)


@piece
def wine_rack(p):
    for s in (-1, 1):
        p.box((s * 0.47 - 0.03, 0, -0.24), (s * 0.47 + 0.03, 1.0, 0.24), YEW2, 0.01)
    p.box((-0.5, 0.97, -0.26), (0.5, 1.02, 0.26), YEW, 0.012)
    for j in range(4):
        y = 0.12 + 0.22 * j
        for z in (-0.17, 0.15):
            p.box((-0.45, y - 0.03, z - 0.02), (0.45, y, z + 0.02), YEW)
        for i in range(3):
            x = -0.3 + 0.3 * i
            if (i, j) == (1, 2):
                continue  # (eleven, if one is being truthful)
            c = p.rng.choice(("#2c4030", "#41281f", "#304a3a"))
            p.push((x, y + 0.055, -0.2), (90, 0, 0))
            p.lathe([(0.0, 0.052), (0.24, 0.052), (0.3, 0.02), (0.4, 0.018)], 8, c)
            p.lathe([(0.38, 0.021), (0.42, 0.02)], 6, RED)
            p.pop()


@piece
def oak_barrel(p):
    p.lathe([(0, 0.26), (0.2, 0.32), (0.43, 0.335), (0.66, 0.32), (0.84, 0.265), (0.845, 0.235), (0.82, 0.23)], 12, OAK)
    p.lathe([(0.8, 0.0), (0.825, 0.24)], 12, OAK2, cap=True)
    p.lathe([(0.82, 0.235), (0.821, 0.0)], 12, OAK2, cap=False)
    for y, r in ((0.1, 0.298), (0.3, 0.332), (0.52, 0.335), (0.72, 0.308)):
        p.lathe([(y, r), (y + 0.05, r + 0.004)], 12, IRON, cap=False)


@piece
def packing_crate(p):
    p.box((-0.33, 0.02, -0.33), (0.33, 0.64, 0.33), ASH2)
    for s in (-1, 1):
        for y in (0.0, 0.215, 0.43):
            a, b = y + 0.01, y + 0.2
            p.box((-0.35, a, s * 0.34 - 0.015), (0.35, b, s * 0.34 + 0.015), p.rng.choice((ASH, "#a98351")), 0.006)
            p.box((s * 0.34 - 0.015, a, -0.33), (s * 0.34 + 0.015, b, 0.33), p.rng.choice((ASH, "#a98351")), 0.006)
        for x in (-0.3, 0.3):
            p.box((x - 0.04, 0, s * 0.345 - 0.014), (x + 0.04, 0.645, s * 0.345 + 0.014), ASH2, 0.005)
    planks(p, -0.35, 0.35, 0.63, 0.66, -0.35, 0.35, 4, (ASH, "#a98351"), 0.006)
    p.push((0, 0.33, 0.356))
    p.face([(-0.09, -0.07, 0.003), (0.09, -0.07, 0.003), (0.09, 0.07, 0.003), (-0.09, 0.07, 0.003)], LINEN2)
    p.pop()


@piece
def weapon_rack(p):
    for s in (-1, 1):
        p.box((s * 0.68 - 0.045, 0, -0.06), (s * 0.68 + 0.045, 1.35, 0.06), YEW2, 0.012)
        p.box((s * 0.68 - 0.05, 0, -0.22), (s * 0.68 + 0.05, 0.09, 0.22), YEW2, 0.02)
    for y in (0.3, 1.12):
        p.box((-0.68, y, -0.05), (0.68, y + 0.09, 0.05), YEW, 0.012)
    p.box((-0.62, 0.05, 0.0), (0.62, 0.11, 0.2), YEW, 0.012)
    for i, x in enumerate((-0.46, -0.16, 0.14, 0.44)):
        p.push((x, 0.12, 0.12), (-4, 0, p.rng.uniform(-2, 2)))
        if i == 0:  # a sword, point down
            p.hull([(-0.03, 0.14, 0), (0.03, 0.14, 0), (0, 0.14, 0.01), (0, 0.14, -0.01), (0, 0, 0), (-0.032, 0.86, 0), (0.032, 0.86, 0), (0, 0.86, 0.012), (0, 0.86, -0.012)], STEEL)
            p.box((-0.11, 0.86, -0.02), (0.11, 0.9, 0.02), BRASS, 0.008)
            p.tube([(0, 0.9, 0, 0.016), (0, 1.06, 0, 0.014)], DARK, 6, 1)
            p.ball((0, 1.09, 0), 0.03, BRASS, 1)
        elif i == 1:  # an axe
            p.tube([(0, 0, 0, 0.016), (0, 1.25, 0, 0.016)], ASH2, 6, 1)
            p.hull([(0.0, 0.98, -0.014), (0.0, 0.98, 0.014), (0, 1.16, -0.014), (0, 1.16, 0.014), (0.17, 0.9, 0), (0.19, 1.06, 0), (0.17, 1.2, 0)], STEEL)
        elif i == 2:  # a spear
            p.tube([(0, 0, 0, 0.014), (0, 1.45, 0, 0.013)], ASH, 6, 1)
            p.hull([(-0.035, 1.5, 0), (0.035, 1.5, 0), (0, 1.5, 0.012), (0, 1.5, -0.012), (0, 1.72, 0), (-0.01, 1.42, 0), (0.01, 1.42, 0)], STEEL)
        else:  # a mace
            p.tube([(0, 0.1, 0, 0.016), (0, 0.9, 0, 0.014)], DARK, 6, 1)
            p.ball((0, 0.98, 0), 0.075, IRON2, 1)
            for k in range(6):
                a = math.tau * k / 6
                p.hull([(math.cos(a) * 0.05, 0.92, math.sin(a) * 0.05), (math.cos(a) * 0.05, 1.04, math.sin(a) * 0.05), (math.cos(a) * 0.115, 0.98, math.sin(a) * 0.115),
                        (math.cos(a + 0.2) * 0.07, 0.98, math.sin(a + 0.2) * 0.07)], STEEL)
        p.pop()


@piece
def armour_stand(p):
    for i in range(4):
        a = math.tau * (i + 0.5) / 4
        p.tube([(0, 0.1, 0, 0.035), (math.cos(a) * 0.3, 0.025, math.sin(a) * 0.3, 0.025)], LIVE2, 6, 1)
    p.tube([(0, 0.05, 0, 0.035), (0, 1.5, 0, 0.03)], LIVE2, 8, 1)
    p.lathe([(0.86, 0.19), (0.92, 0.2), (1.0, 0.17), (1.2, 0.215), (1.36, 0.2), (1.43, 0.09)], 12, STEEL, squash=0.72)
    p.tube([(0, 0.98, 0.135, 0.012), (0, 1.2, 0.165, 0.014), (0, 1.38, 0.13, 0.01)], BRASS, 5, 2)
    for k in range(3):  # its skirt of plates
        p.lathe([(0.66 + 0.07 * k, 0.235 - 0.012 * k), (0.75 + 0.07 * k, 0.21 - 0.008 * k)], 12, mix(STEEL, DARK, 0.15 * k), squash=0.75, cap=False)
    for s in (-1, 1):
        p.ball((s * 0.235, 1.34, 0), (0.09, 0.085, 0.11), STEEL, 1)
        p.lathe([(1.24, 0.085), (1.28, 0.1)], 8, BRASS, (s * 0.235, 0), cap=False)
    p.lathe([(1.5, 0.095), (1.62, 0.115), (1.74, 0.1), (1.82, 0.045), (1.84, 0.0)], 10, STEEL)
    p.box((-0.08, 1.62, 0.085), (0.08, 1.645, 0.12), DARK)
    p.box((-0.012, 1.52, 0.1), (0.012, 1.8, 0.125), BRASS)
    p.hull([(-0.012, 1.82, 0.08), (0.012, 1.82, 0.08), (-0.02, 1.95, 0.02), (0.02, 1.95, 0.02), (-0.012, 1.7, -0.16), (0.012, 1.7, -0.16), (0, 1.9, -0.14)], RED)


@piece
def folding_screen(p):
    c = ("#2f4a4a", "#33504f", "#2f4a4a")
    for i, (x, t) in enumerate(((-0.56, 12), (0.0, -12), (0.56, 12))):
        p.push((x, 0, 0), (0, t, 0))
        for s in (-1, 1):
            p.box((s * 0.265 - 0.02, 0, -0.02), (s * 0.265 + 0.02, 1.75, 0.02), YEW2, 0.006)
        for y in (0.1, 1.68):
            p.box((-0.26, y, -0.018), (0.26, y + 0.05, 0.018), YEW2, 0.006)
        p.box((-0.25, 0.14, -0.008), (0.25, 1.69, 0.008), c[i])
        for z in (0.01, -0.01):  # a reed bed and a moon, across all three, on both faces
            q = 1 if z > 0 else -1
            def put(pts, col):
                p.face([(a, b, z) for a, b in (pts if q > 0 else reversed(pts))], col)
            if i == 2:
                put([(0.02 + math.cos(math.tau * k / 14) * 0.12, 1.38 + math.sin(math.tau * k / 14) * 0.12) for k in range(14)], "#e6ddb8")
            for k in range(6):
                a = -0.21 + 0.084 * k
                h = 0.5 + 0.28 * ((k * 7 + i * 3) % 4) / 3
                put([(a - 0.01, 0.16), (a + 0.01, 0.16), (a + 0.035, 0.16 + h)], "#8aa05a")
                if k % 2:
                    put([(a + 0.018, 0.1 + h), (a + 0.046, 0.1 + h), (a + 0.04, 0.24 + h), (a + 0.024, 0.24 + h)], "#a9702f")
            if i == 0:  # a heron
                put([(-0.06, 0.8), (0.06, 0.78), (0.1, 0.9), (-0.02, 1.0)], "#d9ddd6")
                put([(-0.05, 0.96), (-0.01, 0.95), (-0.03, 1.22), (-0.06, 1.24)], "#d9ddd6")
                put([(-0.06, 1.2), (-0.03, 1.2), (-0.15, 1.17)], "#c9853a")
                put([(0.01, 0.8), (0.022, 0.8), (0.022, 0.4), (0.01, 0.4)], "#c9853a")
        p.pop()


@piece
def copper_bathtub(p):
    rows = [(0.06, 0.34, 0.68), (0.14, 0.4, 0.76), (0.55, 0.46, 0.84), (0.6, 0.48, 0.85)]
    n = 20

    def ring(y, rx, rz, out=1.0):
        return [(math.cos(math.tau * i / n) * rx * out, y + (0.1 if math.sin(math.tau * i / n) < -0.6 and y > 0.5 else 0.0), math.sin(math.tau * i / n) * rz * out) for i in range(n)]
    for (a, b) in zip(rows, rows[1:]):
        r0, r1 = ring(*a), ring(*b)
        for i in range(n):
            j = (i + 1) % n
            p.face([r0[j], r0[i], r1[i], r1[j]], COPPER)
    top, inner, deep = ring(*rows[-1]), ring(0.6, 0.44, 0.81), ring(0.44, 0.42, 0.78)
    for i in range(n):
        j = (i + 1) % n
        p.face([top[j], top[i], inner[i], inner[j]], "#cf8a58", 1.0)
        p.face([inner[j], inner[i], deep[i], deep[j]], "#8a4f2c")
    p.face(list(reversed(deep)), "#8fb0b4")
    for i in range(9):  # suds
        a = p.rng.uniform(0, math.tau)
        p.ball((math.cos(a) * 0.2 - 0.06, 0.45, math.sin(a) * 0.3 - 0.35), p.rng.uniform(0.04, 0.08), "#e8ecea", 1)
    for s in (-1, 1):
        for z in (-0.5, 0.5):
            p.ball((s * 0.3, 0.05, z), (0.055, 0.06, 0.07), BRASS, 1)
    p.push((0.3, 0.6, 0.5), (0, 30, 0))
    p.box((-0.05, 0, -0.2), (0.06, 0.03, 0.2), DOWN, 0.01)
    p.pop()


# ---------------------------------------------------------------- by the fire, and light

@piece
def iron_candelabrum(p):
    for i in range(3):
        a = math.tau * i / 3 + 0.5
        p.tube([(0, 0.2, 0, 0.018), (math.cos(a) * 0.12, 0.14, math.sin(a) * 0.12, 0.016), (math.cos(a) * 0.22, 0.015, math.sin(a) * 0.22, 0.018)], IRON, 5, 2)
    p.tube([(0, 0.16, 0, 0.018), (0, 1.5, 0, 0.015)], IRON, 6, 1)
    p.ball((0, 0.9, 0), 0.032, IRON2, 1)
    spots = [(0.0, 1.5, 0.0)]
    for i in range(4):
        a = math.tau * i / 4 + 0.4
        x, z = math.cos(a) * 0.21, math.sin(a) * 0.21
        p.tube([(0, 1.22, 0, 0.012), (x * 0.6, 1.16, z * 0.6, 0.011), (x, 1.26, z, 0.011), (x, 1.36, z, 0.011)], IRON, 5, 3)
        spots.append((x, 1.36, z))
    for x, y, z in spots:
        p.lathe([(y, 0.012), (y + 0.02, 0.045), (y + 0.032, 0.045)], 7, IRON2, (x, z))
        candle(p, x, y + 0.03, z, p.rng.uniform(0.1, 0.18), 0.018)


@piece
def lantern_post(p):
    p.lathe([(0, 0.19), (0.06, 0.18), (0.1, 0.1), (0.2, 0.06)], 8, IRON)
    p.lathe([(0.2, 0.035), (1.6, 0.028)], 8, IRON)
    for y in (0.3, 1.0, 1.55):
        p.lathe([(y, 0.03), (y + 0.02, 0.05), (y + 0.04, 0.03)], 8, IRON2)
    p.lathe([(1.62, 0.05), (1.66, 0.13), (1.69, 0.13)], 6, IRON)
    p.lathe([(1.69, 0.1), (1.98, 0.13)], 6, "#ffe2a8", shade=GLOW)
    for i in range(6):
        a = math.tau * i / 6
        p.tube([(math.cos(a) * 0.105, 1.69, math.sin(a) * 0.105, 0.01), (math.cos(a) * 0.138, 1.99, math.sin(a) * 0.138, 0.01)], IRON, 4, 1)
    p.lathe([(1.98, 0.17), (2.0, 0.17), (2.12, 0.05), (2.16, 0.05), (2.22, 0.0)], 6, IRON)


@piece
def coal_brazier(p):
    for i in range(3):
        a = math.tau * i / 3 + 0.2
        p.tube([(math.cos(a) * 0.34, 0, math.sin(a) * 0.34, 0.022), (math.cos(a) * 0.2, 0.36, math.sin(a) * 0.2, 0.02), (math.cos(a) * 0.35, 0.66, math.sin(a) * 0.35, 0.02)], IRON, 5, 3)
    p.lathe([(0.42, 0.12), (0.48, 0.26), (0.6, 0.36), (0.66, 0.38), (0.66, 0.34), (0.56, 0.28)], 12, IRON)
    p.lathe([(0.56, 0.3), (0.64, 0.2), (0.67, 0.0)], 12, "#2a1712", rough=0.12)
    for i in range(18):
        a, q = p.rng.uniform(0, math.tau), 0.27 * math.sqrt(p.rng.random())
        p.rock((math.cos(a) * q, 0.64 - q * 0.12, math.sin(a) * q), (0.055, 0.04, 0.05), p.rng.choice((EMBER, "#ffa040", "#c23a14", "#33201a")), 8, shade=GLOW if i % 4 else 0.8)


@piece
def table_candle(p):
    p.lathe([(0, 0.06), (0.012, 0.078), (0.022, 0.078), (0.014, 0.05)], 10, BRASS)
    p.tube([(0.07, 0.016, 0, 0.007), (0.1, 0.03, 0, 0.007), (0.075, 0.045, 0, 0.007)], BRASS, 4, 2)
    candle(p, 0, 0.014, 0, 0.17, 0.024)
    p.ball((0.02, 0.1, 0.014), (0.01, 0.035, 0.01), WAX, 0)


@piece
def oil_lamp(p):
    p.lathe([(0, 0.07), (0.02, 0.075), (0.04, 0.03), (0.07, 0.03), (0.1, 0.085), (0.15, 0.09), (0.19, 0.05)], 12, BRASS)
    p.lathe([(0.19, 0.045), (0.25, 0.07), (0.32, 0.05), (0.4, 0.035)], 10, "#ffe9b8", shade=GLOW, cap=False)
    p.tube([(0.08, 0.12, 0, 0.009), (0.13, 0.15, 0, 0.009), (0.09, 0.19, 0, 0.008)], BRASS, 5, 2)
    p.ball((-0.09, 0.15, 0), 0.016, GOLD2, 1)


@piece
def wall_lantern(p):
    p.box((-0.05, 0.28, 0), (0.05, 0.5, 0.018), IRON, 0.006)
    p.tube([(0, 0.46, 0.01, 0.011), (0, 0.49, 0.08, 0.011), (0, 0.45, 0.16, 0.01)], IRON, 5, 3)
    p.lathe([(0.0, 0.03), (0.03, 0.085), (0.05, 0.085)], 6, IRON, (0, 0.16))
    p.lathe([(0.05, 0.068), (0.28, 0.08)], 6, "#ffd48a", (0, 0.16), shade=GLOW)
    for i in range(6):
        a = math.tau * i / 6
        p.tube([(math.cos(a) * 0.072, 0.05, 0.16 + math.sin(a) * 0.072, 0.007), (math.cos(a) * 0.084, 0.28, 0.16 + math.sin(a) * 0.084, 0.007)], IRON, 4, 1)
    p.lathe([(0.28, 0.1), (0.3, 0.1), (0.38, 0.03), (0.43, 0.02)], 6, IRON, (0, 0.16))


# ---------------------------------------------------------------- underfoot

@piece
def reed_mat(p):
    flat(p, rect(0.9, 0.6), 0.014, "#b49a5c", rim=1)
    for i in range(18):
        x = -0.85 + 0.1 * i
        for j in range(6):
            z = -0.55 + 0.2 * j + 0.05 * (i % 2)
            flat(p, rect(0.044, 0.07, x, min(z, 0.52)), 0.017, "#c4ac6c" if (i + j) % 2 else "#a48a4e")
    for s in (-1, 1):
        flat(p, rect(0.9, 0.03, 0, s * 0.57), 0.019, "#7b6334")


def border(p, hx, hz, w, y, colour):
    for c in ((hx, w / 2, 0, hz - w / 2), (hx, w / 2, 0, -hz + w / 2), (w / 2, hz - w, hx - w / 2, 0), (w / 2, hz - w, -hx + w / 2, 0)):
        flat(p, rect(*c), y, colour)


@piece
def woven_rug(p):
    flat(p, rect(1.24, 0.9), 0.014, RED, rim=1)
    border(p, 1.24, 0.9, 0.07, 0.017, "#d2b06a")
    border(p, 1.12, 0.78, 0.05, 0.018, BLUE)
    for i in range(5):
        x = -0.8 + 0.4 * i
        flat(p, [(x - 0.17, 0), (x, -0.3), (x + 0.17, 0), (x, 0.3)], 0.019, "#d2b06a")
        flat(p, [(x - 0.1, 0), (x, -0.18), (x + 0.1, 0), (x, 0.18)], 0.022, BLUE if i % 2 else "#5d1f19")
    for s in (-1, 1):
        for i in range(24):
            z = -0.86 + 0.0748 * i
            flat(p, rect(0.03, 0.012, s * 1.27, z), 0.006, LINEN)


@piece
def round_rug(p):
    cs = (BLUE, LINEN2, RED, LINEN2, "#7f9bb0", OCHRE, LINEN2, GREEN)
    flat(p, disc(1.1, 32), 0.012, cs[0], rim=1)
    for k in range(1, 8):
        flat(p, disc(1.1 - 0.135 * k, 32), 0.012 + 0.0022 * k, cs[k])


@piece
def wolfskin_rug(p):
    half = [(0.0, -0.86), (0.1, -0.84), (0.16, -0.7), (0.24, -0.62), (0.62, -0.72), (0.73, -0.64), (0.66, -0.52), (0.36, -0.36), (0.33, 0.1), (0.38, 0.34), (0.68, 0.5), (0.72, 0.64),
            (0.6, 0.68), (0.3, 0.58), (0.12, 0.62), (0.07, 0.95), (0.0, 1.02)]
    def skin(k, y, c, rim=0.0):
        pts = [(x * k, z * (k if z > -0.5 else 1 - (1 - k) * 0.5)) for x, z in half]
        for s in (-1, 1):
            q = [(s * x, z) for x, z in pts]
            for i in range(len(q) - 1):
                t = [(0, y, q[i][1]), (*q[i][:1], y * 0.4, q[i][1]), (*q[i + 1][:1], y * 0.4, q[i + 1][1]), (0, y, q[i + 1][1])]
                p.face(t if s < 0 else t[::-1], c)
    skin(1.0, 0.03, "#77716a")
    skin(0.72, 0.045, "#5f5a55")
    skin(0.36, 0.058, "#47433f")
    p.push((0, 0.03, -0.88))
    p.ball((0, 0.06, 0), (0.13, 0.09, 0.15), "#77716a", 1)
    p.hull([(-0.06, 0.02, -0.1), (0.06, 0.02, -0.1), (-0.05, 0.09, -0.1), (0.05, 0.09, -0.1), (-0.035, 0.02, -0.17), (0.035, 0.02, -0.17), (0, 0.06, -0.17)], "#8d877f")
    p.ball((0, 0.06, -0.17), 0.018, DARK, 0)
    for s in (-1, 1):
        p.hull([(s * 0.05, 0.13, 0.03), (s * 0.12, 0.1, 0.03), (s * 0.1, 0.22, 0.05), (s * 0.08, 0.12, 0.07)], "#5f5a55")
        p.ball((s * 0.055, 0.1, -0.09), 0.014, "#d8b04a", 0)
    p.pop()


@piece
def star_carpet(p):
    flat(p, rect(2.04, 1.5), 0.014, "#1d2440", rim=1)
    border(p, 2.04, 1.5, 0.1, 0.017, GOLD)
    border(p, 1.88, 1.34, 0.03, 0.018, "#8f98c4")
    flat(p, disc(0.98, 36), 0.018, "#2c3763")
    flat(p, disc(0.92, 36), 0.02, "#171d36")

    def star(x, z, r, c, n=4, y=0.024):
        pts = []
        for i in range(2 * n):
            a, q = math.pi * i / n, r if i % 2 == 0 else r * 0.3
            pts.append((x + math.cos(a) * q, z + math.sin(a) * q))
        for i in range(2 * n):
            flat(p, [(x, z), pts[i], pts[(i + 1) % (2 * n)]], y, c, 0.95)
    star(0, 0, 0.62, GOLD2, 8)
    star(0, 0, 0.36, "#1d2440", 8, 0.027)
    flat(p, disc(0.13, 16), 0.03, "#f2e3b0")
    for i in range(12):
        a = math.tau * i / 12
        star(math.cos(a) * 0.79, math.sin(a) * 0.79, 0.07 + 0.03 * (i % 2), "#c9d2f2")
    for i in range(34):
        x, z = p.rng.uniform(-1.8, 1.8), p.rng.uniform(-1.24, 1.24)
        if math.hypot(x, z) > 1.1:
            star(x, z, p.rng.uniform(0.03, 0.085), p.rng.choice(("#c9d2f2", "#e9d9a0", "#8f98c4")))


# ---------------------------------------------------------------- green things

@piece
def potted_fern(p):
    pot(p, 0.17, 0.26)
    leaves(p, (0, 0.26, 0), 13, 0.3, LEAF, LEAF2, 1.1, 0.5, 0.045)
    leaves(p, (0, 0.28, 0), 8, 0.2, LEAF2, LEAF, 2.0, 0.25, 0.04, 0.5)


@piece
def little_tree(p):
    p.lathe([(0, 0.25), (0.38, 0.3), (0.4, 0.3)], 12, OAK)
    for y, r in ((0.08, 0.265), (0.29, 0.292)):
        p.lathe([(y, r), (y + 0.04, r + 0.004)], 12, IRON, cap=False)
    p.lathe([(0.37, 0.28), (0.41, 0.27)], 12, EARTH)
    p.tube([(0, 0.38, 0, 0.045), (0.02, 0.75, 0.01, 0.035), (-0.02, 1.1, 0, 0.03)], "#6a4e34", 6, 3)
    for a in (0.4, 2.4, 4.4):
        p.tube([(0, 0.98, 0, 0.022), (math.cos(a) * 0.2, 1.24, math.sin(a) * 0.2, 0.012)], "#6a4e34", 5, 1)
    tuft(p, (0, 1.4, 0), 0.38, (LEAF, LEAF2, "#486b33"), 15)
    for i in range(6):
        a = math.tau * i / 6
        p.ball((math.cos(a) * 0.32, 1.34 + 0.12 * (i % 2), math.sin(a) * 0.32), 0.035, "#c8622c", 1)


@piece
def herb_planter(p):
    p.box((-0.53, 0.12, -0.17), (0.53, 0.4, 0.17), ASH, 0.01)
    for s in (-1, 1):
        for z in (-0.13, 0.13):
            p.box((s * 0.47 - 0.03, 0, z - 0.03), (s * 0.47 + 0.03, 0.43, z + 0.03), ASH2, 0.008)
    p.box((-0.55, 0.39, -0.19), (0.55, 0.43, 0.19), ASH2, 0.01)
    p.box((-0.49, 0.42, -0.13), (0.49, 0.435, 0.13), EARTH)
    for i, (c, c2) in enumerate((("#a9b8a2", "#c3cdbb"), ("#8c3a3a", LEAF), (LEAF2, "#d9b84a"), ("#a9b8a2", "#c3cdbb"), (LEAF, LEAF2))):
        x = -0.4 + 0.2 * i
        leaves(p, (x, 0.43, 0), 7, 0.14, c, c2, 1.9, 0.2, 0.026)
        if i in (2, 4):
            for k in range(4):
                p.ball((x + p.rng.uniform(-0.07, 0.07), 0.66 + p.rng.uniform(-0.04, 0.04), p.rng.uniform(-0.06, 0.06)), 0.02, "#e0c050" if i == 2 else "#b58ad0", 0)


@piece
def flower_vase(p):
    p.lathe([(0, 0.045), (0.06, 0.07), (0.14, 0.06), (0.19, 0.03), (0.22, 0.04)], 10, "#7f9bb0")
    p.lathe([(0.07, 0.072), (0.085, 0.073)], 10, LINEN, cap=False)
    for i in range(9):
        a, q = i * 2.4, 0.03 + 0.06 * math.sqrt(i / 9)
        x, z, y = math.cos(a) * q * 1.3, math.sin(a) * q * 1.3, 0.42 - q * 0.9
        p.tube([(0, 0.2, 0, 0.004), (x, y, z, 0.003)], LEAF, 3, 1)
        c = (RED, "#e8dcc0", "#d9a440", "#8f6fb0")[i % 4]
        p.ball((x, y, z), (0.032, 0.02, 0.032), c, 1)
        p.ball((x, y + 0.018, z), 0.012, GOLD2, 0)
    leaves(p, (0, 0.21, 0), 5, 0.1, LEAF, LEAF2, 1.0, 0.6, 0.02)


# ---------------------------------------------------------------- on the walls

def frame(p, hx, y0, y1, w, colour, deep=0.045):
    for lo, hi in (((-hx, y0, 0), (hx, y0 + w, deep)), ((-hx, y1 - w, 0), (hx, y1, deep)), ((-hx, y0 + w, 0), (-hx + w, y1 - w, deep)), ((hx - w, y0 + w, 0), (hx, y1 - w, deep))):
        p.box(lo, hi, colour, 0.012)


@piece
def silvered_mirror(p):
    n = 24
    ring = [(math.cos(math.tau * i / n) * 0.27, 0.55 + math.sin(math.tau * i / n) * 0.47) for i in range(n)]
    out = [(math.cos(math.tau * i / n) * 0.33, 0.55 + math.sin(math.tau * i / n) * 0.53) for i in range(n)]
    p.slab(out, 0, 0.045, LIVE2, 0.015)
    p.face([(x, y, 0.047) for x, y in ring], "#b9c7cc", 1.0)
    p.face([(-0.14, 0.34, 0.048), (-0.02, 0.28, 0.048), (0.16, 0.78, 0.048), (0.06, 0.86, 0.048)], "#dfe8ea", 1.0)
    for i in range(12):
        a = math.tau * i / 12
        p.stud((math.cos(a) * 0.3, 0.55 + math.sin(a) * 0.5, 0.045), 0.018, 0.012, STEEL, 5)
    p.stud((0, 1.06, 0.04), 0.04, 0.02, BLUE, 6)


def picture(p, paint):
    frame(p, 0.6, 0.0, 0.85, 0.07, GOLD)
    frame(p, 0.54, 0.06, 0.79, 0.02, GOLD2, 0.052)

    def put(pts, colour, shade=0.95):
        p.face([(x, y, 0.02 + put.k * 0.0016) for x, y in pts], colour, shade)
        put.k += 1
    put.k = 0
    put([(-0.53, 0.07), (0.53, 0.07), (0.53, 0.78), (-0.53, 0.78)], "#1c1a22")
    paint(put)


@piece
def forge_painting(p):
    def paint(put):
        put([(-0.53, 0.07), (0.53, 0.07), (0.53, 0.3), (-0.53, 0.22)], "#2b2521")
        for i in range(9):
            a = -0.46 + 0.12 * i + 0.03 * (i % 3)
            put([(a, 0.66 + 0.05 * (i % 2)), (a + 0.008, 0.66 + 0.05 * (i % 2)), (a + 0.004, 0.68 + 0.05 * (i % 2))], "#cfd6e6")
        put([(-0.36, 0.2), (0.3, 0.24), (0.3, 0.52), (-0.02, 0.66), (-0.36, 0.5)], "#3b322d")
        put([(0.14, 0.5), (0.24, 0.5), (0.23, 0.74), (0.15, 0.74)], "#332b27")
        for k, c in enumerate(("#5a2a16", "#a5481a", "#e88a30", "#ffd27a")):
            w = 0.15 - 0.032 * k
            put([(-0.08 - w, 0.2), (-0.08 + w, 0.21), (-0.08 + w * 0.8, 0.4 - 0.03 * k), (-0.08 - w * 0.8, 0.4 - 0.03 * k)], c)
        put([(-0.2, 0.2), (0.06, 0.2), (0.26, 0.08), (-0.34, 0.08)], "#7d3a18")
        put([(-0.1, 0.15), (-0.05, 0.15), (-0.045, 0.31), (-0.105, 0.31)], "#15110f")
        put([(-0.095, 0.3), (-0.055, 0.3), (-0.055, 0.35), (-0.095, 0.35)], "#15110f")
        for i in range(6):
            put([(0.18 + 0.012 * i, 0.74 + 0.0 * i), (0.2 + 0.012 * i, 0.74), (0.24 + 0.03 * i, 0.775)], "#4b4441")
    picture(p, paint)


@piece
def sea_painting(p):
    def paint(put):
        for i, c in enumerate(("#8f9aa2", "#a3abaf", "#b9bcb9", "#cfc9b8")):
            put([(-0.53, 0.78 - 0.1 * i), (-0.53, 0.68 - 0.1 * i), (0.53, 0.66 - 0.1 * i), (0.53, 0.78 - 0.1 * i)], c)
        for i, c in enumerate(("#5f7480", "#4f6570", "#405661", "#334852", "#293c46")):
            y = 0.4 - 0.066 * i
            pts = [(-0.53, 0.07)] + [(0.53, 0.07)] + [(0.53 - 1.06 * k / 12, y + 0.014 * (1 + 0.5 * i) * math.sin(k * (1.7 + i * 0.3) + i)) for k in range(13)]
            put(pts, c)
        put([(0.2, 0.395), (0.27, 0.395), (0.26, 0.38), (0.21, 0.38)], "#2a2522")
        put([(0.215, 0.4), (0.232, 0.4), (0.232, 0.45)], "#d9d2bf")
        put([(0.236, 0.4), (0.26, 0.4), (0.236, 0.465)], "#d9d2bf")
        for x, y in ((-0.3, 0.64), (-0.22, 0.67), (-0.12, 0.62)):
            put([(x, y), (x + 0.025, y + 0.012), (x + 0.05, y), (x + 0.025, y + 0.006)], "#3a4046")
    picture(p, paint)


@piece
def mounted_antlers(p):
    p.slab([(-0.14, 0.02), (0.0, -0.0), (0.14, 0.02), (0.17, 0.2), (0.12, 0.36), (0, 0.4), (-0.12, 0.36), (-0.17, 0.2)], 0, 0.035, YEW2, 0.012)
    p.skull((0, 0.1, 0.07), 0.09, BONE, small=True)
    for s in (-1, 1):
        main = [(s * 0.05, 0.24, 0.07, 0.022), (s * 0.2, 0.34, 0.14, 0.02), (s * 0.34, 0.52, 0.16, 0.016), (s * 0.34, 0.74, 0.12, 0.012), (s * 0.26, 0.88, 0.1, 0.004)]
        p.tube(main, "#a98f68", 5, 3)
        for a, b in (((0.14, 0.3, 0.12), (0.12, 0.42, 0.22)), ((0.26, 0.42, 0.155), (0.24, 0.58, 0.23)), ((0.345, 0.56, 0.16), (0.44, 0.66, 0.2)), ((0.35, 0.68, 0.13), (0.43, 0.84, 0.15)), ((0.31, 0.8, 0.11), (0.2, 0.78, 0.17))):
            p.tube([(s * a[0], a[1], a[2], 0.014), (s * b[0], b[1], b[2], 0.003)], "#b79d75", 4, 1)


@piece
def crossed_blades(p):
    p.slab([(-0.16, 0.66), (-0.15, 0.4), (0, 0.24), (0.15, 0.4), (0.16, 0.66), (0, 0.72)], 0.0, 0.045, BLUE, 0.02)
    p.stud((0, 0.5, 0.045), 0.06, 0.03, GOLD, 8)
    for s in (-1, 1):
        p.push((0, 0.5, 0.06 + 0.014 * s), (0, 0, s * 42))
        p.hull([(-0.028, -0.28, 0), (0.028, -0.28, 0), (0, -0.28, 0.01), (0, -0.28, -0.006), (-0.022, 0.48, 0), (0.022, 0.48, 0), (0, 0.48, 0.008), (0, 0.6, 0)], STEEL)
        p.box((-0.1, -0.31, -0.014), (0.1, -0.275, 0.018), BRASS, 0.008)
        p.tube([(0, -0.3, 0.002, 0.014), (0, -0.44, 0.002, 0.013)], "#5a2a1e", 6, 1)
        p.ball((0, -0.465, 0.002), 0.024, BRASS, 1)
        p.pop()


def tapestry(p, ground, trim, paint):
    p.tube([(-0.6, 1.86, 0.05, 0.018), (0.6, 1.86, 0.05, 0.018)], OAK3, 6, 1)
    for s in (-1, 1):
        p.ball((s * 0.585, 1.86, 0.05), 0.03, BRASS, 1)
    n = 8

    def deep(x):
        return 0.045 + 0.012 * math.sin(x * 9)
    for i in range(n):
        a, b = -0.54 + 1.08 * i / n, -0.54 + 1.08 * (i + 1) / n
        p.face([(a, 0.1, deep(a)), (b, 0.1, deep(b)), (b, 1.86, deep(b)), (a, 1.86, deep(a))], ground)
        m = (a + b) / 2
        p.face([(a, 0.1, deep(a)), (m, 0.0, deep(m)), (b, 0.1, deep(b))], trim)
        for y0, y1 in ((0.1, 0.16), (1.74, 1.8)):
            p.face([(a, y0, deep(a) + 0.003), (b, y0, deep(b) + 0.003), (b, y1, deep(b) + 0.003), (a, y1, deep(a) + 0.003)], trim)

    def put(pts, colour):
        put.k += 1
        mid = sum(x for x, _y in pts) / len(pts), sum(y for _x, y in pts) / len(pts)
        for i in range(len(pts)):
            a, b = pts[i], pts[(i + 1) % len(pts)]
            p.face([(x, y, 0.06 + put.k * 0.0008) for x, y in (mid, a, b)], colour, 0.92)
    put.k = 0
    paint(put)


@piece
def flame_tapestry(p):
    def paint(put):
        put([(math.cos(math.tau * i / 20) * 0.4, 1.0 + math.sin(math.tau * i / 20) * 0.4) for i in range(20)], "#6a2a20")
        for k, c in ((1.0, "#b5451f"), (0.72, "#e07a2a"), (0.44, "#f3c05a")):
            pts = [(0, 0.72), (0.2, 0.8), (0.24, 0.98), (0.14, 1.12), (0.16, 1.26), (0.04, 1.2), (-0.02, 1.42), (-0.1, 1.18), (-0.2, 1.2), (-0.24, 0.96), (-0.18, 0.8)]
            put([(x * k, 0.74 + (y - 0.72) * k) for x, y in pts], c)
        for i in range(12):
            a = math.tau * i / 12
            put([(math.cos(a - 0.06) * 0.43, 1.0 + math.sin(a - 0.06) * 0.43), (math.cos(a + 0.06) * 0.43, 1.0 + math.sin(a + 0.06) * 0.43), (math.cos(a) * 0.5, 1.0 + math.sin(a) * 0.5)], GOLD2)
        for i in range(5):  # those who found it
            x = -0.36 + 0.18 * i
            put([(x - 0.045, 0.24), (x + 0.045, 0.24), (x + 0.02, 0.42), (x - 0.02, 0.42)], "#d9c48a")
            put([(x - 0.018, 0.42), (x + 0.018, 0.42), (x + 0.018, 0.465), (x - 0.018, 0.465)], "#d9c48a")
    tapestry(p, "#3a1c26", GOLD, paint)


@piece
def stag_tapestry(p):
    def paint(put):
        for i, (x, h) in enumerate(((-0.42, 0.9), (-0.27, 0.7), (0.3, 0.76), (0.44, 1.0))):
            for k in range(3):
                put([(x - 0.11 + 0.02 * k, 0.5 + h * 0.3 * k), (x + 0.11 - 0.02 * k, 0.5 + h * 0.3 * k), (x, 0.72 + h * 0.34 * (k + 1))], "#2f5038" if i % 2 else "#3b6044")
        put([(-0.54, 0.2), (0.54, 0.2), (0.54, 0.5), (0.1, 0.56), (-0.54, 0.48)], "#54713f")
        w = "#e9e4d2"
        put([(-0.18, 0.78), (0.14, 0.78), (0.2, 0.92), (0.12, 1.0), (-0.16, 0.98), (-0.22, 0.9)], w)
        for x in (-0.17, -0.11, 0.07, 0.12):
            put([(x - 0.018, 0.5), (x + 0.012, 0.5), (x + 0.02, 0.8), (x - 0.02, 0.8)], w)
        put([(0.1, 0.94), (0.2, 0.9), (0.26, 1.16), (0.18, 1.18)], w)
        put([(0.17, 1.13), (0.27, 1.12), (0.35, 1.18), (0.26, 1.25), (0.18, 1.24)], w)
        for s in (-1, 1):
            put([(0.21 + s * 0.01, 1.24), (0.225 + s * 0.01, 1.24), (0.22 + s * 0.12, 1.42), (0.2 + s * 0.13, 1.4)], GOLD2)
            put([(0.22 + s * 0.1, 1.38), (0.23 + s * 0.11, 1.38), (0.2 + s * 0.07, 1.56)], GOLD2)
            put([(0.2 + s * 0.06, 1.32), (0.22 + s * 0.06, 1.32), (0.24 + s * 0.14, 1.34)], GOLD2)
        for i in range(7):
            x = -0.45 + 0.15 * i
            put([(x, 0.3), (x + 0.03, 0.33), (x, 0.36), (x - 0.03, 0.33)], ("#c8622c", "#e0c050", "#b58ad0")[i % 3])
    tapestry(p, "#22342f", "#b9a25a", paint)


@piece
def wall_shelf(p):
    p.box((-0.5, 0.14, 0), (0.5, 0.18, 0.16), ASH, 0.01)
    for s in (-1, 1):
        p.push((s * 0.38, 0, 0), (0, -90, 0))
        p.slab([(0.0, 0.0), (0.02, 0.0), (0.06, 0.08), (0.14, 0.14), (0.0, 0.14)], -0.015, 0.015, ASH2)
        p.pop()
    p.lathe([(0.18, 0.05), (0.25, 0.07), (0.33, 0.035), (0.37, 0.045)], 10, CLAY, (-0.3, 0.08))
    p.tube([(-0.235, 0.24, 0.08, 0.008), (-0.19, 0.3, 0.08, 0.008), (-0.255, 0.35, 0.08, 0.008)], CLAY, 4, 2)
    for x in (-0.05, 0.09):
        p.lathe([(0.18, 0.03), (0.24, 0.042)], 8, "#7f9bb0", (x, 0.08))
    p.ball((0.32, 0.235, 0.08), (0.06, 0.04, 0.035), ASH2, 1)  # the small wooden bird
    p.ball((0.375, 0.28, 0.08), 0.027, ASH2, 1)
    p.hull([(0.395, 0.275, 0.07), (0.395, 0.275, 0.09), (0.395, 0.29, 0.08), (0.43, 0.275, 0.08)], OCHRE)
    p.hull([(0.27, 0.24, 0.065), (0.27, 0.24, 0.095), (0.2, 0.28, 0.07), (0.2, 0.28, 0.09)], ASH2)


@piece
def realm_map(p):
    frame(p, 0.75, 0, 1.1, 0.06, HEART2, 0.04)
    paper, ink = "#d9c596", "#5a4026"

    def put(pts, c, k=0):
        p.face([(x, y, 0.016 + 0.002 * k) for x, y in pts], c, 0.95)
    put([(-0.7, 0.05), (0.7, 0.05), (0.7, 1.05), (-0.7, 1.05)], paper)
    put([(-0.7, 0.05), (-0.36, 0.05), (-0.42, 0.24), (-0.52, 0.34), (-0.5, 0.52), (-0.62, 0.66), (-0.7, 0.68)], "#9fb3ab", 1)
    put([(0.46, 0.05), (0.7, 0.05), (0.7, 0.34), (0.58, 0.28)], "#9fb3ab", 1)
    for i in range(9):  # mountains along the top
        x, h = -0.3 + 0.1 * i, 0.09 + 0.03 * (i % 3)
        put([(x - 0.05, 0.84), (x + 0.05, 0.84), (x, 0.84 + h)], "#a3855a", 2)
        put([(x, 0.84), (x + 0.05, 0.84), (x, 0.84 + h)], "#7f6440", 3)
    for i in range(10):  # a wood
        x, y = 0.28 + 0.08 * (i % 4), 0.46 + 0.07 * (i // 4)
        put([(x - 0.03, y), (x + 0.03, y), (x, y + 0.075)], "#6d8050", 2)
    way = [(-0.3, 0.3), (-0.12, 0.42), (0.04, 0.38), (0.2, 0.5), (0.1, 0.66), (-0.14, 0.7), (-0.32, 0.6)]
    for a, b in zip(way, way[1:]):
        dx, dy = b[0] - a[0], b[1] - a[1]
        k = math.hypot(dx, dy)
        nx, ny = -dy / k * 0.006, dx / k * 0.006
        put([(a[0] - nx, a[1] - ny), (b[0] - nx, b[1] - ny), (b[0] + nx, b[1] + ny), (a[0] + nx, a[1] + ny)][::-1], RED, 3)
        put([(a[0] - nx, a[1] - ny), (b[0] - nx, b[1] - ny), (b[0] + nx, b[1] + ny), (a[0] + nx, a[1] + ny)], RED, 3)
    for x, y in (way[0], way[3], way[5]):
        put([(x - 0.03, y - 0.02), (x + 0.03, y - 0.02), (x + 0.03, y + 0.02), (x, y + 0.045), (x - 0.03, y + 0.02)], ink, 4)
    for i in range(8):  # the winds
        a = math.tau * i / 8
        r = 0.1 if i % 2 == 0 else 0.055
        put([(0.52, 0.86), (0.52 + math.cos(a - 0.35) * r * 0.25, 0.86 + math.sin(a - 0.35) * r * 0.25), (0.52 + math.cos(a) * r, 0.86 + math.sin(a) * r),
             (0.52 + math.cos(a + 0.35) * r * 0.25, 0.86 + math.sin(a + 0.35) * r * 0.25)], ink if i % 2 == 0 else RED, 4)


# ---------------------------------------------------------------- on the tables

@piece
def book_stack(p):
    y = 0.0
    for i, (c, t) in enumerate(((BLUE, 4), (RED, -9), (GREEN, 12), ("#8a7448", -3))):
        h, k = (0.05, 0.04, 0.055, 0.035)[i], 1 - 0.1 * i
        p.push((0, y, 0), (0, t, 0))
        p.box((-0.14 * k, 0, -0.1 * k), (0.14 * k, 0.008, 0.1 * k), c)
        p.box((-0.13 * k, 0.008, -0.095 * k), (0.135 * k, h - 0.008, 0.09 * k), LINEN)
        p.box((-0.14 * k, h - 0.008, -0.1 * k), (0.14 * k, h, 0.1 * k), c)
        p.box((-0.145 * k, 0, -0.1 * k), (-0.13 * k, h, 0.1 * k), c, 0.004)
        p.pop()
        y += h
    p.box((0.02, y, -0.02), (0.03, y + 0.003, 0.13), GOLD2)


@piece
def tea_set(p):
    p.lathe([(0, 0.21), (0.012, 0.235), (0.02, 0.235)], 16, YEW, squash=0.74)
    c = "#c3794a"
    p.push((-0.07, 0.02, -0.03))
    p.lathe([(0, 0.05), (0.05, 0.078), (0.1, 0.065), (0.125, 0.04)], 12, c)
    p.lathe([(0.125, 0.045), (0.14, 0.02), (0.15, 0.014), (0.165, 0.016), (0.175, 0.0)], 8, "#d08a5a")
    p.tube([(0.06, 0.05, 0, 0.014), (0.1, 0.07, 0, 0.011), (0.12, 0.115, 0, 0.008)], c, 6, 2)
    p.tube([(-0.055, 0.1, 0, 0.007), (-0.105, 0.09, 0, 0.007), (-0.07, 0.04, 0, 0.007)], c, 5, 3)
    p.pop()
    for x, z in ((0.12, 0.06), (0.01, 0.1), (0.13, -0.06)):
        p.lathe([(0.02, 0.04), (0.026, 0.045)], 10, c, (x, z))
        p.lathe([(0.026, 0.02), (0.065, 0.034)], 9, "#d08a5a", (x, z))
        p.lathe([(0.0655, 0.0), (0.066, 0.029)], 9, "#5f3318", (x, z))


@piece
def fruit_bowl(p):
    p.lathe([(0, 0.07), (0.015, 0.075), (0.05, 0.14), (0.085, 0.175), (0.085, 0.16), (0.05, 0.12)], 14, ASH2)
    for i, (c, r) in enumerate((("#a8362c", 0.05), ("#c9a23c", 0.046), ("#8aa044", 0.05), ("#a8362c", 0.048), ("#c9a23c", 0.05), ("#c8622c", 0.045))):
        a = math.tau * i / 6
        p.ball((math.cos(a) * 0.09, 0.09, math.sin(a) * 0.09), (r, r * (1.2 if c == "#c9a23c" else 0.95), r), c, 1)
    p.ball((0, 0.135, 0), (0.046, 0.058, 0.046), "#b5b04a", 1)
    p.tube([(0, 0.185, 0, 0.004), (0.01, 0.21, 0, 0.003)], EARTH, 3, 1)
    for i in range(9):
        p.ball((0.11 + 0.02 * (i % 3), 0.1 - 0.012 * (i // 3), 0.1 + 0.02 * ((i + i // 3) % 3) - 0.02), 0.014, PLUM, 0)


@piece
def game_board(p):
    p.box((-0.23, 0, -0.23), (0.23, 0.035, 0.23), LIVE2, 0.008)
    for i in range(6):
        for j in range(6):
            x, z = -0.2 + 0.0667 * i, -0.2 + 0.0667 * j
            p.face([(x + 0.002, 0.037, z + 0.065), (x + 0.065, 0.037, z + 0.065), (x + 0.065, 0.037, z + 0.002), (x + 0.002, 0.037, z + 0.002)], LINEN if (i + j) % 2 else "#4a4632")
    for i, j, h, s in ((0, 1, 0.06, 0), (1, 0, 0.05, 0), (2, 2, 0.085, 0), (3, 1, 0.05, 0), (1, 3, 0.06, 0), (3, 3, 0.07, 1), (4, 4, 0.09, 1), (5, 3, 0.05, 1), (4, 2, 0.05, 1), (2, 5, 0.06, 1)):
        x, z = -0.1667 + 0.0667 * i, -0.1667 + 0.0667 * j
        c = "#d9d2bf" if s else "#35507a"
        p.lathe([(0.037, 0.02), (0.045, 0.02), (0.05, 0.013), (0.037 + h * 0.8, 0.012), (0.037 + h * 0.84, 0.018), (0.037 + h, 0.018)], 6, c, (x, z))


@piece
def hourglass(p):
    for y in (0.0, 0.25):
        p.lathe([(y, 0.085), (y + 0.02, 0.085)], 10, BRASS)
    for i in range(3):
        a = math.tau * i / 3
        p.lathe([(0.02, 0.008), (0.13, 0.012), (0.25, 0.008)], 5, BRASS, (math.cos(a) * 0.07, math.sin(a) * 0.07))
    p.lathe([(0.02, 0.05), (0.07, 0.052), (0.135, 0.008), (0.2, 0.052), (0.25, 0.05)], 10, GLASS, shade=1.0)
    p.lathe([(0.021, 0.053), (0.05, 0.054), (0.075, 0.03)], 10, "#d9b46a")
    p.lathe([(0.16, 0.034), (0.185, 0.0535)], 10, "#d9b46a")


@piece
def star_globe(p):
    for i in range(3):
        a = math.tau * i / 3 + 0.5
        p.tube([(math.cos(a) * 0.1, 0.34, math.sin(a) * 0.1, 0.03), (math.cos(a) * 0.2, 0.2, math.sin(a) * 0.2, 0.028), (math.cos(a) * 0.31, 0.02, math.sin(a) * 0.31, 0.03)], HEART, 6, 3)
    p.lathe([(0.3, 0.06), (0.36, 0.12), (0.4, 0.05), (0.52, 0.04)], 10, HEART2)
    p.push((0, 0.92, 0), (0, 0, 23))
    p.ball((0, 0, 0), 0.27, "#1d2b4f", 3)
    for i in range(46):  # the stars, and the lines between some
        y = 1 - 2 * (i + 0.5) / 46
        a, r = i * 2.39996 + p.rng.uniform(-0.3, 0.3), math.sqrt(1 - y * y)
        k = p.rng.uniform(0.006, 0.016)
        p.ball((math.cos(a) * r * 0.27, y * 0.27, math.sin(a) * r * 0.27), k, "#f2e3b0", 0, GLOW if i % 3 == 0 else 1.0)
    for lat in (0.0, 0.5, -0.5):
        r, y = math.cos(lat) * 0.273, math.sin(lat) * 0.273
        p.tube([(math.cos(math.tau * i / 24) * r, y, math.sin(math.tau * i / 24) * r, 0.003) for i in range(25)], GOLD, 3, 1)
    p.tube([(0, -0.36, 0, 0.012), (0, 0.36, 0, 0.012)], BRASS, 5, 1)
    p.tube([(math.sin(math.pi * i / 16) * 0.33, -math.cos(math.pi * i / 16) * 0.33, 0, 0.013) for i in range(17)], BRASS, 5, 1)
    p.pop()
    p.tube([(math.cos(math.tau * i / 24) * 0.335, 0.92, math.sin(math.tau * i / 24) * 0.335, 0.014) for i in range(25)], BRASS, 5, 1)
    for i in range(2):
        a = math.pi * i
        p.tube([(0, 0.5, 0, 0.018), (0, 0.56, math.cos(a) * 0.2, 0.016), (0, 0.9, math.cos(a) * 0.335, 0.014)], BRASS, 5, 4)


@piece
def heartwood_harp(p):
    p.box((-0.3, 0, -0.34), (0.3, 0.09, 0.34), HEART2, 0.03)
    box = [(0.0, 0.1, -0.3, 0.13), (0.0, 0.7, -0.36, 0.1), (0.0, 1.35, -0.42, 0.055)]
    p.tube(box, HEART, 8, 3)
    p.tube([(0, 0.08, 0.28, 0.05), (0, 0.5, 0.4, 0.045), (0, 1.0, 0.42, 0.04), (0, 1.5, 0.36, 0.045), (0, 1.66, 0.3, 0.05)], HEART, 8, 3)
    p.tube([(0, 1.36, -0.42, 0.05), (0, 1.5, -0.3, 0.045), (0, 1.42, -0.08, 0.04), (0, 1.46, 0.12, 0.042), (0, 1.66, 0.3, 0.05)], "#7a382a", 8, 3)
    p.tube([(0, 1.66, 0.3, 0.05), (0, 1.74, 0.36, 0.04), (0, 1.72, 0.43, 0.028), (0, 1.66, 0.42, 0.016)], GOLD, 7, 2)
    p.tube([(0, 0.1, -0.3, 0.07), (0, 0.1, 0.0, 0.06), (0, 0.09, 0.28, 0.06)], HEART, 7, 2)
    for i in range(13):  # the strings
        t = i / 12
        z = -0.26 + 0.56 * t
        top = 1.42 + (0.05 if t < 0.2 else 0.0) + max(0.0, t - 0.55) * 0.34
        y0 = 1.18 - 1.04 * t
        p.tube([(0.0, y0 - 0.0, -0.37 + 0.52 * t * 0.96 + 0.03, 0.0035), (0.0, top, z, 0.0035)], GOLD2 if i % 4 else RED, 3, 1)
    for y, z in ((0.35, 0.385), (0.75, 0.435), (1.15, 0.43)):
        p.ball((0, y, z), (0.05, 0.035, 0.03), GOLD, 1)
    p.stud((0.0, 0.045, 0.34), 0.05, 0.03, "#ff9a4a", 6, GLOW)


# ---------------------------------------------------------------- taken from the great and named

@piece
def rattling_throne(p):
    c2 = "#a8997a"
    p.box((-0.44, 0.34, -0.38), (0.44, 0.44, 0.44), c2, 0.03)
    for s in (-1, 1):
        for z in (-0.32, 0.36):
            p.tube([(s * 0.38, 0, z, 0.055), (s * 0.37, 0.06, z, 0.035), (s * 0.37, 0.28, z, 0.03), (s * 0.37, 0.36, z, 0.055)], BONE, 7, 2)
        p.tube([(s * 0.4, 0.42, 0.36, 0.03), (s * 0.41, 0.72, 0.36, 0.032)], BONE, 6, 1)
        p.tube([(s * 0.41, 0.74, -0.34, 0.035), (s * 0.43, 0.76, 0.1, 0.03), (s * 0.41, 0.74, 0.44, 0.045)], BONE, 7, 2)
        p.skull((s * 0.41, 0.74, 0.4), 0.075, BONE, small=True)
        p.tube([(s * 0.37, 0.42, -0.36, 0.04), (s * 0.4, 1.1, -0.42, 0.035), (s * 0.3, 1.6, -0.46, 0.03), (s * 0.34, 1.8, -0.44, 0.006)], BONE, 6, 3)
        for i in range(5):  # ribs for a back
            y = 0.62 + 0.18 * i
            k = 1 - 0.05 * i
            p.tube([(0, y + 0.03, -0.43, 0.024), (s * 0.2 * k, y + 0.07, -0.35, 0.022), (s * 0.37 * k, y, -0.4, 0.016)], BONE, 5, 3)
    for i in range(9):
        p.box((-0.045, 0.5 + 0.115 * i, -0.47), (0.045, 0.59 + 0.115 * i, -0.39), c2, 0.02)
    p.skull((0, 1.52, -0.42), 0.15, BONE)
    for i in range(5):
        a = -0.6 + 0.3 * i
        p.tube([(math.sin(a) * 0.12, 1.72, -0.44, 0.018), (math.sin(a) * 0.24, 1.72 + math.cos(a) * 0.2, -0.45, 0.004)], GOLD, 5, 1)
    pillow(p, (-0.34, 0.43, -0.28), (0.34, 0.51, 0.4), "#4a1f2a", 0.035)


@piece
def fen_lamp(p):
    p.lathe([(0, 0.08), (0.012, 0.1), (0.06, 0.115), (0.16, 0.105), (0.2, 0.06), (0.23, 0.065)], 12, "#6f9a5c", shade=1.0)
    p.lathe([(0.03, 0.117), (0.14, 0.112)], 12, "#b6f07a", shade=GLOW, cap=False)
    p.lathe([(0.225, 0.07), (0.25, 0.07), (0.27, 0.03)], 8, OAK3)
    for y in (0.02, 0.195):
        p.tube([(math.cos(math.tau * i / 12) * (0.11 if y < 0.1 else 0.075), y, math.sin(math.tau * i / 12) * (0.11 if y < 0.1 else 0.075), 0.009) for i in range(13)], "#8a7448", 4, 1)
    for a in (0.4, 2.5, 4.6):
        p.ball((math.cos(a) * 0.113, 0.085 + 0.02 * a / 2, math.sin(a) * 0.113), 0.02, "#f2ffd0", 1, GLOW)
    p.tube([(-0.07, 0.2, 0, 0.006), (-0.09, 0.33, 0, 0.006), (0.0, 0.38, 0, 0.007), (0.09, 0.33, 0, 0.006), (0.07, 0.2, 0, 0.006)], "#8a7448", 4, 3)


@piece
def flagship_wheel_relic(p):
    p.push((0, 0.62, 0.09), (90, 0, 0))
    for r, t in ((0.43, 0.035), (0.37, 0.016)):
        p.tube([(math.cos(math.tau * i / 24) * r, 0, math.sin(math.tau * i / 24) * r, t) for i in range(25)], "#5a4436" if t > 0.02 else BRASS, 6, 1)
    for i in range(8):
        a = math.tau * i / 8
        c, s = math.cos(a), math.sin(a)
        p.tube([(c * 0.08, 0, s * 0.08, 0.02), (c * 0.25, 0, s * 0.25, 0.026), (c * 0.43, 0, s * 0.43, 0.018), (c * 0.52, 0, s * 0.52, 0.026), (c * 0.6, 0, s * 0.6, 0.014)], "#6d5340", 6, 2)
    p.lathe([(-0.06, 0.1), (0.05, 0.1), (0.07, 0.05)], 12, BRASS)
    p.pop()
    p.box((-0.07, 0.52, 0), (0.07, 0.72, 0.05), IRON2, 0.01)
    for i in range(7):  # weed and shell
        a = 3.5 + 0.35 * i
        x, y = math.cos(a) * 0.43, 0.62 + math.sin(a) * 0.43
        p.tube([(x, y, 0.1, 0.012), (x + 0.02, y - 0.09, 0.13, 0.01), (x - 0.01, max(0.01, y - 0.17), 0.12, 0.003)], "#4d6a4a", 4, 2)
        if i % 2:
            p.ball((x + 0.03, y + 0.02, 0.12), 0.024, "#b9ad92", 0)


@piece
def foremans_brazier(p):
    for i in range(4):
        a = math.tau * (i + 0.5) / 4
        p.tube([(math.cos(a) * 0.4, 0, math.sin(a) * 0.4, 0.04), (math.cos(a) * 0.26, 0.3, math.sin(a) * 0.26, 0.035), (math.cos(a) * 0.3, 0.56, math.sin(a) * 0.3, 0.035)], IRON, 6, 3)
    p.lathe([(0.34, 0.16), (0.42, 0.32), (0.6, 0.43), (0.72, 0.44), (0.72, 0.38), (0.58, 0.32)], 12, "#3b3330")
    for y in (0.5, 0.68):
        p.lathe([(y, 0.39 if y < 0.6 else 0.445), (y + 0.035, 0.41 if y < 0.6 else 0.45)], 12, COPPER, cap=False)
    for i in range(8):
        a = math.tau * i / 8
        p.ball((math.cos(a) * 0.435, 0.62, math.sin(a) * 0.435), 0.022, COPPER, 0)
    p.lathe([(0.6, 0.34), (0.72, 0.2), (0.76, 0.0)], 12, "#2a1712", rough=0.15)
    for i in range(22):
        a, q = p.rng.uniform(0, math.tau), 0.31 * math.sqrt(p.rng.random())
        p.rock((math.cos(a) * q, 0.74 - q * 0.2, math.sin(a) * q), (0.07, 0.05, 0.06), p.rng.choice((EMBER, "#ffa040", "#ffd27a", "#c23a14")), 8, shade=GLOW)
    for i in range(7):
        a = math.tau * i / 7
        r, h = 0.13 * (i % 3) / 2, 0.3 + 0.2 * ((i * 5) % 3) / 2
        p.hull([(math.cos(a) * r + dx, 0.72, math.sin(a) * r + dz) for dx, dz in ((-0.06, 0), (0.06, 0), (0, 0.06), (0, -0.06))] + [(math.cos(a) * r * 0.5, 0.72 + h, math.sin(a) * r * 0.5)], p.rng.choice(("#ff8a2c", "#ffb84a", "#ff6a1e")), GLOW)


@piece
def pale_lectern(p):
    c, c2 = "#c9c8c2", "#a9a9a6"
    p.lathe([(0, 0.33), (0.07, 0.32), (0.1, 0.24), (0.16, 0.2)], 8, c2, turn=0.5)
    p.lathe([(0.16, 0.11), (0.3, 0.085), (0.8, 0.08), (0.94, 0.13)], 8, c, flute=0.12)
    for s in (-1, 1):  # folded wings under the desk
        for k in range(4):
            p.hull([(s * 0.06, 0.62 + 0.06 * k, 0.06), (s * 0.06, 0.7 + 0.06 * k, 0.08), (s * (0.3 - 0.03 * k), 0.84 + 0.045 * k, 0.05), (s * (0.27 - 0.03 * k), 0.92 + 0.03 * k, 0.02)], c2 if k % 2 else c)
    p.push((0, 1.02, 0), (-24, 0, 0))
    p.push((0, 0, 0), (0, 180, 0))
    p.box((-0.32, -0.04, -0.24), (0.32, 0.02, 0.24), c, 0.02)
    p.pop()
    for s in (-1, 1):
        p.hull([(s * 0.01, 0.02, -0.17), (s * 0.01, 0.02, 0.17), (s * 0.24, 0.02, -0.17), (s * 0.24, 0.02, 0.17), (s * 0.01, 0.05, -0.17), (s * 0.01, 0.05, 0.17), (s * 0.13, 0.065, -0.17), (s * 0.13, 0.065, 0.17), (s * 0.24, 0.04, -0.17), (s * 0.24, 0.04, 0.17)], "#e9ecf2", 1.0)
        for i in range(6):
            z = -0.13 + 0.045 * i
            x0, x1 = sorted((s * 0.05, s * 0.2))
            p.box((x0, 0.056, z), (x1, 0.0675, z + 0.008), "#6f86b8")
    p.pop()
    for s in (-1, 1):
        p.lathe([(1.02, 0.02), (1.06, 0.04), (1.07, 0.04)], 7, STEEL, (s * 0.29, -0.16))
        candle(p, s * 0.29, 1.07, -0.16, 0.12, 0.018, False)
        p.ball((s * 0.29, 1.235, -0.16), (0.018, 0.045, 0.018), "#cfe6ff", 0, GLOW)


@piece
def bottled_storm(p):
    p.lathe([(0, 0.07), (0.01, 0.11), (0.1, 0.135), (0.19, 0.1), (0.23, 0.04), (0.3, 0.035), (0.31, 0.045)], 12, "#5f7f9c", shade=1.0)
    p.lathe([(0.3, 0.032), (0.35, 0.036)], 8, "#9a7448")
    p.lathe([(0.03, 0.118), (0.1, 0.137), (0.15, 0.124)], 12, "#35507a", shade=1.0, cap=False)
    for a0, pts in ((0.5, ((0.0, 0.17), (0.25, 0.13), (0.1, 0.11), (0.35, 0.05))), (2.7, ((0.1, 0.16), (-0.15, 0.12), (0.05, 0.1), (-0.1, 0.04))), (4.7, ((0.0, 0.16), (0.2, 0.12), (0.0, 0.1), (0.25, 0.06)))):
        r = 0.137
        p.tube([(math.cos(a0 + a) * (r - abs(y - 0.1) * 0.2), y, math.sin(a0 + a) * (r - abs(y - 0.1) * 0.2), 0.007 - 0.001 * i) for i, (a, y) in enumerate(pts)], "#e6f3ff", 4, 1, GLOW)
    p.tube([(math.cos(math.tau * i / 10) * 0.045, 0.245, math.sin(math.tau * i / 10) * 0.045, 0.008) for i in range(11)], STEEL, 4, 1)


@piece
def rootwoven_chair(p):
    c, c2 = "#5f4a30", "#7a6340"
    for i in range(7):
        a = math.tau * i / 7 + 0.3
        x, z = math.cos(a), math.sin(a)
        p.tube([(x * 0.44, 0.02, z * 0.44, 0.035), (x * 0.3, 0.12, z * 0.3, 0.045), (x * 0.24, 0.32, z * 0.24, 0.05), (x * 0.34, 0.42, z * 0.34, 0.045)], c if i % 2 else c2, 6, 3, rough=0.08)
    p.lathe([(0.36, 0.38), (0.42, 0.42), (0.46, 0.38), (0.465, 0.2)], 11, c2, rough=0.06)
    for i in range(9):  # the back, grown up out of the seat
        t = -1 + 2 * i / 8
        x = t * 0.36
        h = 1.3 - 0.36 * t * t
        p.tube([(x * 0.9, 0.42, -0.3 + 0.1 * t * t, 0.035), (x * 1.1, 0.8, -0.38 + 0.12 * t * t, 0.03), (x * 0.8 + 0.05 * math.sin(i * 2.1), h, -0.42 + 0.1 * t * t, 0.022), (x * 0.5, h + 0.16, -0.38, 0.006)], c if i % 2 else c2, 5, 3, rough=0.08)
    for y in (0.72, 1.0):
        p.tube([(-0.36, y, -0.28, 0.02), (-0.15, y + 0.06, -0.4, 0.022), (0.15, y - 0.02, -0.4, 0.022), (0.36, y + 0.04, -0.28, 0.02)], c, 5, 3)
    for s in (-1, 1):
        p.tube([(s * 0.36, 0.78, -0.26, 0.032), (s * 0.43, 0.74, 0.0, 0.032), (s * 0.42, 0.68, 0.3, 0.036), (s * 0.34, 0.62, 0.36, 0.02)], c2, 6, 3)
        p.tube([(s * 0.38, 0.42, 0.24, 0.03), (s * 0.43, 0.68, 0.26, 0.026)], c, 5, 1)
    p.rock((0, 0.48, 0.02), (0.3, 0.05, 0.28), "#5d7a3a", 20)
    for x, y, z in ((-0.3, 1.18, -0.34), (0.26, 1.3, -0.36), (0.38, 0.82, -0.2), (-0.1, 1.5, -0.38)):
        leaves(p, (x, y, z), 5, 0.13, LEAF, LEAF2, 0.7, 0.4, 0.03)
        p.ball((x, y + 0.03, z), 0.026, "#e8dcc0", 1)


@piece
def vaurns_candles(p):
    for i, (x, z, w, h) in enumerate(((0.0, -0.12, 0.42, 0.34), (0.0, 0.05, 0.42, 0.2), (0.0, 0.2, 0.42, 0.08))):
        p.box((-w, 0, z - 0.11), (w, h, z + 0.1), ("#3a3342", "#433b4c", "#3a3342")[i], 0.015)
    k = 0
    for row, (z, y, n) in enumerate(((-0.13, 0.34, 5), (0.045, 0.2, 4), (0.2, 0.08, 4))):
        for i in range(n):
            x = -0.34 + 0.68 * i / (n - 1)
            high, r = 0.12 + 0.2 * ((k * 5) % 7) / 6, 0.03 + 0.008 * (k % 3)
            c = ("#d9cfe0", "#b9a4c8", "#8f7aa8")[k % 3]
            p.lathe([(y, r * 1.5), (y + 0.02, r * 1.1), (y + high, r * 0.9)], 7, c, (x, z))
            p.ball((x + r, y + high * 0.55, z + 0.01), (0.012, 0.05, 0.012), c, 0)
            p.ball((x, y + high + 0.05, z), (0.018, 0.05, 0.018), "#e6c8ff", 0, GLOW)
            k += 1


@piece
def obsidian_table(p):
    c, c2, c3 = "#1b1a24", "#2a2838", "#3b3852"
    out = [(-1.08, 0.0), (-0.96, 0.5), (-0.4, 0.66), (0.5, 0.68), (1.0, 0.46), (1.1, -0.06), (0.9, -0.56), (0.3, -0.68), (-0.6, -0.64), (-1.0, -0.42)]
    n = len(out)
    for i in range(n):
        (ax, az), (bx, bz) = out[i], out[(i + 1) % n]
        k = (c, c2, c3)[i % 3]
        p.face([(ax * 0.9, 0.72, az * 0.88), (bx * 0.9, 0.72, bz * 0.88), (bx, 0.82, bz), (ax, 0.82, az)], k)
        p.face([(ax, 0.82, az), (bx, 0.82, bz), (bx * 0.97, 0.86, bz * 0.96), (ax * 0.97, 0.86, az * 0.96)], "#8c86b8", 1.0)
        p.face([(0, 0.86, 0), (ax * 0.97, 0.86, az * 0.96), (bx * 0.97, 0.86, bz * 0.96)], k if i % 2 else c, 1.0)
        p.face([(bx * 0.9, 0.72, bz * 0.88), (ax * 0.9, 0.72, az * 0.88), (0, 0.66, 0)], c)
    for x in (-0.6, 0.6):
        for k in range(5):
            a = math.tau * k / 5 + x
            p.hull([(x + math.cos(a) * 0.1 + math.cos(a + b) * 0.09, 0, math.sin(a) * 0.16 + math.sin(a + b) * 0.11) for b in (0, 2.1, 4.2)]
                   + [(x + math.cos(a) * 0.08 + math.cos(a + b) * 0.05, 0.74, math.sin(a) * 0.12 + math.sin(a + b) * 0.06) for b in (0, 2.1, 4.2)], (c, c2, c3)[k % 3])
    for a, b in (((-0.7, 0.2), (-0.2, -0.1)), ((-0.2, -0.1), (0.35, 0.12)), ((0.35, 0.12), (0.8, -0.2)), ((-0.2, -0.1), (-0.05, -0.5))):  # a fire deep in it
        p.tube([(a[0], 0.861, a[1], 0.005), (b[0], 0.861, b[1], 0.005)], "#ff7a3c", 4, 1, GLOW)


@piece
def wyrmscale_rug(p):
    half = [(0.0, -1.3), (0.2, -1.2), (0.3, -0.95), (0.55, -0.86), (1.3, -1.26), (1.7, -1.12), (1.36, -0.82), (0.95, -0.5), (1.05, 0.0), (0.92, 0.5), (1.4, 0.8), (1.86, 1.0), (1.5, 1.14), (0.75, 0.95),
            (0.3, 1.0), (0.14, 1.34), (0.0, 1.38)]
    for s in (-1, 1):
        for i in range(len(half) - 1):
            (ax, az), (bx, bz) = half[i], half[i + 1]
            t = [(0, 0.05, az), (s * ax, 0.012, az), (s * bx, 0.012, bz), (0, 0.05, bz)]
            p.face(t if s < 0 else t[::-1], "#5a1e16")

    def wide(z):
        for (ax, az), (bx, bz) in zip(half, half[1:]):
            if az <= z <= bz and bz - az > 1e-6:
                return ax + (bx - ax) * (z - az) / (bz - az)
        return 0.0
    for j in range(15):  # its scales
        z = -1.1 + 0.15 * j
        w = min(1.02, wide(z) * 0.94)
        m = max(1, int(w / 0.115))
        for i in range(-m, m + 1):
            x = i * 0.115 + (0.0575 if j % 2 else 0)
            if abs(x) > w:
                continue
            y = 0.05 - abs(x) * 0.03
            c = p.rng.choice(("#8c2f1e", "#a03c22", "#7a2618")) if abs(i) > 1 else p.rng.choice(("#c8622c", "#b5521f"))
            p.face([(x - 0.06, y, z), (x, y + 0.012, z + 0.15), (x + 0.06, y, z), (x, y + 0.022, z - 0.06)], c)
    for i in range(9):
        z = -1.0 + 0.24 * i
        p.hull([(-0.025, 0.05, z - 0.06), (0.025, 0.05, z - 0.06), (0, 0.05, z + 0.07), (0, 0.14 - 0.008 * i, z + 0.05)], "#3b1712")
    for s in (-1, 1):
        for x, z in ((1.66, -1.14), (1.84, 1.0)):
            for k in (-1, 0, 1):
                p.tube([(s * (x - 0.04), 0.02, z + 0.06 * k, 0.018), (s * (x + 0.08), 0.02, z + 0.085 * k, 0.003)], DARK, 4, 1)


def build_furniture(pieces):
    """Every piece of the table as a mesh's worth of triangles, in the table's order."""
    names = [q["id"] for q in pieces]
    assert set(names) == set(ALL), set(names) ^ set(ALL)
    out = []
    for q in pieces:
        p = Piece(q["id"], WALL if q["place"] == "wall" else FREE)
        ALL[q["id"]](p)
        out.append((q, p))
    return out
