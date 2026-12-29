"""A guild hall's room, for tools/blender/build_halls.py: blocks, windows, doors, roofs and furniture laid out by tools/halls.py,
and the light of its own lamps painted into it. Runs inside Blender (bpy).

It uses stonework.py's Piece, in the game's axes and metres (Y up). Everything here has a colour of its own (none is left for the
game to tint). A wall is built in the plane z = 0 with the room at z > 0, from x = 0 to its length, and turned into its place."""
import math

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

from stonework import FACE, FREE, GLOW, Piece, material
from workshop import to_blender

IRON, IRON2, BRASS, GOLD, GOLD2 = "#3c3c42", "#6f7078", "#8f6f34", "#cf9c38", "#f0cf72"
OAK, OAK2, OAK3 = "#7a5433", "#5f3f26", "#46301f"
WAX, FLAME, EMBER = "#e9dfc4", "#ffcf7a", "#ff7a2c"
CLOTH, CLOTH2 = "#6d1f26", "#8f3230"


def mix(a, b, k):
    """A colour ("#rrggbb") between two."""
    return "#" + "".join(f"{round(int(a[i:i + 2], 16) + (int(b[i:i + 2], 16) - int(a[i:i + 2], 16)) * min(1.0, max(0.0, k))):02x}" for i in (1, 3, 5))


class Part(Piece):
    """Some of a hall: its floor, a wall, what stands in it. Drawn as one mesh."""

    def __init__(self, name):
        super().__init__(name, FREE)

    def quad(self, x0, x1, z0, z1, y, colour, shade=FACE, up=True):
        q = [(x0, y, z1), (x1, y, z1), (x1, y, z0), (x0, y, z0)]
        self.face(q if up else list(reversed(q)), colour, shade)

    def block(self, x0, x1, y0, y1, front, colour, back=0.0, b=0.03, shade=FACE):
        """A stone, plank or panel set in a wall: its face, and the four edges cut round it."""
        b = min(b, (x1 - x0) * 0.4, (y1 - y0) * 0.4)
        f = [(x0 + b, y0 + b, front), (x1 - b, y0 + b, front), (x1 - b, y1 - b, front), (x0 + b, y1 - b, front)]
        e = [(x0, y0, back), (x1, y0, back), (x1, y1, back), (x0, y1, back)]
        self.face(f, colour, shade)
        for i in range(4):
            j = (i + 1) % 4
            self.face([e[i], e[j], f[j], f[i]], colour, min(1.0, shade * 1.12))

    def ring(self, x0, x1, y0, y1, wide, front, colour, b=0.025):
        """A frame round an opening."""
        self.box((x0 - wide, y0 - wide, 0), (x0, y1 + wide, front), colour, b)
        self.box((x1, y0 - wide, 0), (x1 + wide, y1 + wide, front), colour, b)
        self.box((x0, y0 - wide, 0), (x1, y0, front * 1.5), colour, b)
        self.box((x0, y1, 0), (x1, y1 + wide, front), colour, b)

    def lay(self, x0, x1, z0, z1, sx, sz, colours, gap=0.02, y=0.0, stagger=0.5, under="#17120e"):
        """A floor of flags or boards with dark joints."""
        self.quad(x0, x1, z0, z1, y - 0.015, under)
        across = max(1, round((x1 - x0) / sx))
        w = (x1 - x0) / across
        for i in range(across):
            a, z = x0 + i * w, z0 - (stagger * sz * (i % 2) if stagger < 1 else self.rng.uniform(0, sz))
            while z < z1 - 0.01:
                lo, hi = max(z, z0), min(z + sz, z1)
                if hi - lo > gap * 3:
                    self.quad(a + gap / 2, a + w - gap / 2, lo + gap / 2, hi - gap / 2, y, self.rng.choice(colours), FACE * self.rng.uniform(0.93, 1.07))
                z += sz

    def courses(self, length, rows, wide, colours, holes=(), front=0.05, b=0.03, under="#1b1613", stagger=True):
        """A wall of blocks. `rows`: the heights between courses; `holes`: (x0, x1, y0, y1) left open."""
        for k in range(len(rows) - 1):
            y0, y1 = rows[k], rows[k + 1]
            cuts = [(0.0, length)]
            for a, c, lo, hi in holes:
                if lo < y1 - 0.01 and hi > y0 + 0.01:
                    for u, v in ((y0, lo), (hi, y1)):  # what of the course is under it and over it
                        if v - u > 0.02:
                            self.face([(a, u, 0), (c, u, 0), (c, v, 0), (a, v, 0)], under)
                            self.block(a + 0.008, c - 0.008, u + 0.008, v - 0.008, front, self.rng.choice(colours), b=b)
                    cuts = [s for x0, x1 in cuts for s in ((x0, min(x1, a)), (max(x0, c), x1)) if s[1] - s[0] > 0.02]
            for x0, x1 in cuts:
                self.face([(x0, y0, 0), (x1, y0, 0), (x1, y1, 0), (x0, y1, 0)], under)
                x = x0 - (wide / 2 if stagger and k % 2 else 0.0)
                while x < x1 - 0.01:
                    step = wide * (self.rng.uniform(0.85, 1.15) if stagger else 1.0)
                    lo, hi = max(x, x0), min(x + step, x1)
                    if x1 - hi < wide * 0.25:
                        hi = x1
                    if hi - lo > 0.04:
                        self.block(lo + 0.008, hi - 0.008, y0 + 0.008, y1 - 0.008, front * self.rng.uniform(0.7, 1.25), self.rng.choice(colours), b=b)
                    x = hi if hi == x1 else x + step

    def window(self, x0, x1, y0, y1, stone, glass, deep=0.42, pointed=True, lead=0.24):
        """An arched window in a hole of a wall: its reveal, its lights and the bars between them."""
        half, mid, spring = (x1 - x0) / 2, (x0 + x1) / 2, y1 - (x1 - x0) * (0.8 if pointed else 0.5)
        curve = []
        for i in range(13):
            u = -1 + i / 6
            up = (1 - abs(u)) ** 0.6 if pointed else math.sqrt(max(0.0, 1 - u * u))
            curve.append((mid + u * half, spring + (y1 - spring) * up))
        for i in range(12):  # the wall over the arch, and its underside
            (a, ya), (c, yc) = curve[i], curve[i + 1]
            self.face([(a, ya, 0.05), (c, yc, 0.05), (c, y1 + 0.001, 0.05), (a, y1 + 0.001, 0.05)], stone)
            self.face([(a, ya, -deep), (c, yc, -deep), (c, yc, 0.05), (a, ya, 0.05)], stone, 0.7)
        self.face([(x0, y0, 0.05), (x1, y0, 0.05), (x1, y0 + 0.1, -deep), (x0, y0 + 0.1, -deep)], stone, 1.0)
        self.face([(x0, y0, -deep), (x0, y0, 0.05), (x0, spring, 0.05), (x0, spring, -deep)], stone, 0.75)
        self.face([(x1, y0, 0.05), (x1, y0, -deep), (x1, spring, -deep), (x1, spring, 0.05)], stone, 0.75)
        across, up = max(2, round((x1 - x0) / lead)), max(2, round((y1 - y0) / lead))
        w, h = (x1 - x0) / across, (y1 - y0) / up
        z = -deep + 0.02
        for i in range(across):
            for j in range(up):
                edge = i in (0, across - 1)
                c = glass[0] if edge else glass[1 + (i * 3 + j * 5 + (j // 3)) % (len(glass) - 1)]
                a, y = x0 + i * w, y0 + j * h
                self.face([(a, y, z), (a + w, y, z), (a + w, y + h, z), (a, y + h, z)], c, GLOW)
        for i in range(1, across):
            a = x0 + i * w
            self.face([(a - 0.014, y0, z + 0.02), (a + 0.014, y0, z + 0.02), (a + 0.014, y1, z + 0.02), (a - 0.014, y1, z + 0.02)], "#1d1a18")
        for j in range(1, up):
            self.face([(x0, y0 + j * h - 0.014, z + 0.02), (x1, y0 + j * h - 0.014, z + 0.02), (x1, y0 + j * h + 0.014, z + 0.02), (x0, y0 + j * h + 0.014, z + 0.02)], "#1d1a18")
        self.box((x0 - 0.14, y0 - 0.13, 0), (x1 + 0.14, y0 + 0.01, 0.17), stone, 0.03, 0.98)
        last = None
        for i in range(12):  # a moulding round the head
            (a, ya), (c, yc) = curve[i], curve[i + 1]
            d = Vector((-(yc - ya), c - a)).normalized() * 0.13
            q = last or (a + d.x, ya + d.y)
            e = (c + d.x, yc + d.y)
            self.face([(a, ya, 0.11), (c, yc, 0.11), (*e, 0.11), (*q, 0.11)], stone, 1.0)
            self.face([(*q, 0.11), (*e, 0.11), (*e, 0.04), (*q, 0.04)], stone, 0.9)
            self.face([(c, yc, 0.11), (a, ya, 0.11), (a, ya, 0.0), (c, yc, 0.0)], stone, 0.7)
            last = e
        return spring

    def doors(self, half, high, plank, strap, stone, arch=True):
        """Two leaves across x = -half..half, in an opening that is `high` in the middle."""
        spring = high - half * 0.55 if arch else high

        def top(x):
            return spring + (high - spring) * math.sqrt(max(0.0, 1 - (x / half) ** 2)) if arch else high

        n = 10
        for i in range(n):
            a, c = -half + 2 * half * i / n, -half + 2 * half * (i + 1) / n
            z = -0.2 + 0.02 * (i % 2)
            self.face([(a + 0.012, 0.02, z), (c - 0.012, 0.02, z), (c - 0.012, top(c * 0.999), z), (a + 0.012, top(a * 0.999), z)], self.rng.choice(plank))
            self.face([(a, 0, z - 0.05), (c, 0, z - 0.05), (c, top(c * 0.999), z - 0.05), (a, top(a * 0.999), z - 0.05)], "#120d0a")
        for y in (0.55, 1.75, 2.95):
            for side in (-1, 1):
                if y < spring:
                    x0, x1 = sorted((side * 0.14, side * (half - 0.05)))
                    self.box((x0, y - 0.07, -0.2), (x1, y + 0.07, -0.12), strap, 0.02)
                    for k in range(5):
                        self.stud((x0 + (x1 - x0) * (k + 0.5) / 5, y, -0.12), 0.035, 0.03, IRON2)
        self.box((-0.045, 0, -0.2), (0.045, top(0), -0.1), strap, 0.02)
        for side in (-1, 1):  # the rings one pulls
            ring = [(side * 0.32 + math.cos(math.tau * k / 8) * 0.11, 1.2 + math.sin(math.tau * k / 8) * 0.11, -0.08, 0.018) for k in range(9)]
            self.tube(ring, BRASS, 5, 1)
            self.ball((side * 0.32, 1.32, -0.11), 0.045, BRASS)
        m = 12
        for i in range(m):  # the arch round it
            u0, u1 = -math.pi / 2 + math.pi * i / m, -math.pi / 2 + math.pi * (i + 1) / m
            pts = []
            for u, r in ((u0, 1.0), (u1, 1.0), (u1, 1.24), (u0, 1.24)):
                rx, ry = half * r if r == 1.0 else half + 0.42, (high - spring) if r == 1.0 else high - spring + 0.42
                pts.append((math.sin(u) * rx, spring + math.cos(u) * ry))
            for z0, z1 in ((-0.25, 0.14),):
                self.hull([(x, y, z) for x, y in pts for z in (z0, z1)], stone, FACE * self.rng.uniform(0.92, 1.05))
        for side in (-1, 1):
            y = 0.0
            while y < spring - 0.01:
                h = min(0.52, spring - y)
                x0, x1 = sorted((side * half, side * (half + 0.42)))
                self.box((x0, y, -0.25), (x1, y + h - 0.01, 0.14), stone, 0.03, FACE * self.rng.uniform(0.92, 1.05))
                y += 0.52
        return top

    # ------------------------------------------------------------ what stands in it

    def table(self, x, z, hx, hz, top=OAK, legs=OAK2):
        y = 0.86
        for i in range(3):
            a = x - hx + 2 * hx * i / 3
            self.box((a + 0.006, y - 0.09, z - hz), (a + 2 * hx / 3 - 0.006, y, z + hz), mix(top, OAK2, self.rng.uniform(0, 0.35)), 0.015)
        n = max(2, round(hz / 1.4) + 1)
        for i in range(n):
            q = z - hz + 0.35 + (2 * hz - 0.7) * i / (n - 1)
            self.box((x - hx * 0.7, y - 0.2, q - 0.07), (x + hx * 0.7, y - 0.09, q + 0.07), legs, 0.02)
            for s in (-1, 1):
                self.hull([(x + s * hx * a + dx, h, q + dz) for a, h in ((0.8, 0.0), (0.5, y - 0.2)) for dx in (-0.05, 0.05) for dz in (-0.05, 0.05)], legs)
        self.box((x - 0.04, 0.3, z - hz + 0.35), (x + 0.04, 0.4, z + hz - 0.35), legs, 0.01)
        for s in (-1, 1):  # a bench on each side
            b0, b1 = sorted((x + s * (hx - 0.06), x + s * (hx + 0.28)))
            self.box((b0, 0.42, z - hz + 0.15), (b1, 0.49, z + hz - 0.15), mix(top, OAK2, 0.4), 0.015)
            for q in (z - hz + 0.5, z + hz - 0.5):
                self.box((b0 + 0.05, 0, q - 0.05), (b1 - 0.05, 0.42, q + 0.05), legs, 0.01)
        q = z - hz + 0.45
        while q < z + hz - 0.3:  # who sat here left this
            for s in (-1, 1):
                if self.rng.random() < 0.75:
                    self.lathe([(y, 0.1), (y + 0.015, 0.14)], 8, "#b9b2a2", (x + s * hx * 0.55, q))
                if self.rng.random() < 0.7:
                    self.mug((x + s * hx * 0.5, y, q + 0.22), self.rng.choice((OAK3, "#8d8f96", "#7b4a2a")))
            k = self.rng.random()
            if k < 0.4:
                self.lathe([(y, 0.07), (y + 0.02, 0.07), (y + 0.03, 0.025), (y + 0.2, 0.025)], 6, WAX, (x, q))
                self.ball((x, y + 0.235, q), (0.018, 0.04, 0.018), FLAME, 0, GLOW)
            elif k < 0.7:
                self.ball((x, y + 0.05, q), (0.1, 0.07, 0.17), "#b07a3d")
            else:
                self.lathe([(y, 0.07), (y + 0.09, 0.1), (y + 0.17, 0.06), (y + 0.25, 0.075)], 8, "#8a5a3a", (x, q))
            q += 0.85

    def mug(self, at, colour):
        x, y, z = at
        self.lathe([(y, 0.045), (y + 0.11, 0.04)], 6, colour, (x, z))
        self.tube([(x + 0.04, y + 0.09, z, 0.008), (x + 0.08, y + 0.06, z, 0.008), (x + 0.04, y + 0.02, z, 0.008)], colour, 4, 1)

    def hearth(self, x, z, r, colours):
        self.lathe([(0, r * 0.98), (0.1, r * 0.98), (0.12, r * 0.9)], 20, colours[0], (x, z))
        n = 14
        for i in range(n):
            a = math.tau * i / n
            self.push((x, 0.1, z), (0, math.degrees(a), 0))
            self.box((-r * 0.2, 0, r * 0.68), (r * 0.2, 0.36 + self.rng.uniform(-0.03, 0.04), r * 0.95), self.rng.choice(colours), 0.04)
            self.pop()
        self.lathe([(0.14, r * 0.7), (0.24, r * 0.4), (0.28, 0.02)], 12, "#2a211c", (x, z), rough=0.12)
        for i in range(16):
            a, q = self.rng.uniform(0, math.tau), r * self.rng.uniform(0.05, 0.5)
            self.rock((x + math.cos(a) * q, 0.27 - q * 0.1, z + math.sin(a) * q), (0.07, 0.04, 0.06), self.rng.choice((EMBER, "#ffa040", "#c23a14")), 8, shade=GLOW)
        for i in range(6):
            a = math.tau * i / 6 + 0.3
            self.tube([(x + math.cos(a) * r * 0.58, 0.24, z + math.sin(a) * r * 0.58, 0.075), (x + math.cos(a + 0.2) * r * 0.05, 0.62, z + math.sin(a + 0.2) * r * 0.05, 0.055)],
                      mix(OAK3, "#15100d", self.rng.uniform(0.2, 0.8)), 6, 1, rough=0.1)

    def wheel(self, x, y, z, r, top, candles=8, metal=IRON):
        """A ring of candles that hangs from the roof."""
        pts = [(x + math.cos(math.tau * i / 16) * r, y, z + math.sin(math.tau * i / 16) * r, 0.035) for i in range(17)]
        self.tube(pts, metal, 5, 1)
        for i in range(4):
            a = math.tau * i / 4 + 0.39
            self.tube([(x + math.cos(a) * r, y, z + math.sin(a) * r, 0.014), (x, y + r * 0.95, z, 0.014)], IRON2, 4, 1)
            self.tube([(x - math.cos(a) * r, y, z - math.sin(a) * r, 0.02), (x, y, z, 0.02)], metal, 4, 1)
        self.tube([(x, y + r * 0.9, z, 0.02), (x, top, z, 0.02)], IRON2, 4, 1)
        self.ball((x, y, z), 0.09, metal)
        for i in range(candles):
            a = math.tau * i / candles
            cx, cz = x + math.cos(a) * r, z + math.sin(a) * r
            self.lathe([(y + 0.03, 0.03), (y + 0.05, 0.075), (y + 0.07, 0.075)], 6, metal, (cx, cz))
            self.lathe([(y + 0.07, 0.03), (y + 0.22, 0.028)], 5, WAX, (cx, cz))
            self.ball((cx, y + 0.27, cz), (0.022, 0.05, 0.022), FLAME, 0, GLOW)

    def sconce(self, at, out, metal=IRON):
        """A torch on a bracket; `out` = the way it leans (a unit x, z)."""
        x, y, z = at
        dx, dz = out
        self.tube([(x, y - 0.25, z, 0.03), (x + dx * 0.16, y - 0.2, z + dz * 0.16, 0.025), (x + dx * 0.24, y, z + dz * 0.24, 0.03)], metal, 5, 2)
        cx, cz = x + dx * 0.24, z + dz * 0.24
        self.lathe([(y, 0.03), (y + 0.06, 0.085), (y + 0.16, 0.1), (y + 0.17, 0.075)], 8, metal, (cx, cz))
        self.ball((cx, y + 0.27, cz), (0.06, 0.13, 0.06), FLAME, 1, GLOW)
        self.ball((cx, y + 0.21, cz), (0.075, 0.07, 0.075), EMBER, 1, GLOW)

    def rod(self, x, y, wide, metal=BRASS, out=0.14):
        """What a banner hangs from, so far out from a wall in the plane z = 0."""
        self.tube([(x - wide / 2 - 0.12, y, out, 0.025), (x + wide / 2 + 0.12, y, out, 0.025)], metal, 6, 1)
        for s in (-1, 1):
            self.ball((x + s * (wide / 2 + 0.14), y, out), 0.05, metal)
            self.tube([(x + s * wide * 0.4, y, out, 0.018), (x + s * wide * 0.4, y + 0.02, 0.0, 0.018)], metal, 4, 1)

    def carpet(self, x0, x1, z0, z1, colour=CLOTH, trim=GOLD, y=0.012):
        t = 0.16
        self.quad(x0, x1, z0, z1, y, colour)
        for a, b, c, d in ((x0 + t * 0.6, x0 + t * 1.4, z0, z1), (x1 - t * 1.4, x1 - t * 0.6, z0, z1), (x0, x1, z0 + 0.1, z0 + 0.22), (x0, x1, z1 - 0.22, z1 - 0.1)):
            self.quad(a, b, c, d, y + 0.004, trim, 0.8)
        n = int((z1 - z0) / 1.4)
        for i in range(n):
            zc, xc = z0 + (z1 - z0) * (i + 0.5) / n, (x0 + x1) / 2
            r = min(0.42, (x1 - x0) * 0.24)
            self.face([(xc - r, y + 0.004, zc), (xc, y + 0.004, zc + r), (xc + r, y + 0.004, zc), (xc, y + 0.004, zc - r)], mix(colour, trim, 0.35))

    def chest(self, at, size, yaw=0.0, wood=OAK2, metal=IRON2):
        w, h, d = size
        self.push(at, (0, yaw, 0))
        self.box((-w / 2, 0, -d / 2), (w / 2, h * 0.62, d / 2), wood, 0.02)
        self.hull([(x, y, z) for x in (-w / 2, w / 2) for y, z in ((h * 0.64, -d / 2), (h * 0.64, d / 2), (h * 0.86, d * 0.36), (h, 0.0), (h * 0.86, -d * 0.36))], mix(wood, OAK, 0.5))
        for x in (-w * 0.36, 0.0, w * 0.36):
            self.box((x - 0.035, 0, d / 2), (x + 0.035, h * 0.62, d / 2 + 0.02), metal)
            self.hull([(x + s, y, z * 1.02) for s in (-0.035, 0.035) for y, z in ((h * 0.64, d / 2), (h * 0.88, d * 0.37), (h * 1.03, 0.0), (h * 0.88, -d * 0.37), (h * 0.64, -d / 2))], metal)
        self.box((-0.06, h * 0.5, d / 2), (0.06, h * 0.72, d / 2 + 0.05), BRASS, 0.01)
        self.pop()

    def shelves(self, x0, x1, high, deep, stuff, wood=OAK2, rows=4):
        """Shelves against a wall (z = 0), full of `stuff`: "books", "jars" or "coffers"."""
        for x in (x0, x1 - 0.07):
            self.box((x, 0, 0), (x + 0.07, high, deep), wood, 0.012)
        self.box((x0 - 0.05, high, 0), (x1 + 0.05, high + 0.08, deep + 0.05), wood, 0.02)
        self.face([(x0, 0, 0.01), (x1, 0, 0.01), (x1, high, 0.01), (x0, high, 0.01)], OAK3, 0.6)
        for r in range(rows):
            y = 0.12 + (high - 0.2) * r / rows
            self.box((x0 + 0.05, y - 0.05, 0), (x1 - 0.05, y, deep), wood)
            tall = (high - 0.2) / rows - 0.1
            x = x0 + 0.12
            while x < x1 - 0.18:
                if stuff == "books":
                    w = self.rng.uniform(0.04, 0.08)
                    if self.rng.random() < 0.9:
                        self.front(x, x + w - 0.006, y, y + tall * self.rng.uniform(0.62, 0.9), deep * self.rng.uniform(0.68, 0.8), self.rng.choice(("#6d2b26", "#2f4a5a", "#4d5a33", "#7a5a30", "#3d2f45", "#8a7448")))
                elif stuff == "jars":
                    w = 0.24
                    k = self.rng.uniform(0.7, 1.0)
                    self.lathe([(y, 0.07 * k), (y + 0.1 * k, 0.1 * k), (y + 0.2 * k, 0.07 * k), (y + 0.24 * k, 0.075 * k)], 5, self.rng.choice(("#8a5a3a", "#a9895a", "#5a6a55", "#b9ad92", "#4d5a68")), (x + 0.1, deep * 0.5))
                else:
                    w = 0.36
                    self.front(x, x + 0.3, y, y + 0.17, deep * 0.85, self.rng.choice((OAK, OAK3, "#5a5a60")))
                    self.front(x + 0.12, x + 0.18, y + 0.05, y + 0.12, deep * 0.85 + 0.015, BRASS)
                x += w

    def front(self, x0, x1, y0, y1, z, colour):
        """All that is seen of a thing on a shelf: its face, its top and its sides."""
        self.face([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], colour)
        self.face([(x0, y1, z), (x1, y1, z), (x1, y1, 0.02), (x0, y1, 0.02)], colour, 1.0)
        self.face([(x1, y0, z), (x1, y0, 0.02), (x1, y1, 0.02), (x1, y1, z)], colour, 0.7)

    def barrel(self, x, z, k=1.0):
        self.lathe([(0, 0.24 * k), (0.2 * k, 0.3 * k), (0.42 * k, 0.32 * k), (0.64 * k, 0.3 * k), (0.84 * k, 0.24 * k)], 10, OAK2, (x, z))
        for y in (0.14, 0.66):
            self.lathe([(y * k, 0.3 * k), ((y + 0.06) * k, 0.315 * k)], 10, IRON2, (x, z), cap=False)


# ---------------------------------------------------------------- the light painted in

def split(tris, most=1.5):
    """Large faces cut up, so that the light has corners to fall on."""
    out = []
    todo = list(tris)
    while todo:
        pts, rgb, own = todo.pop()
        d = [(pts[(i + 1) % 3] - pts[i]).length for i in range(3)]
        i = d.index(max(d))
        broad = (pts[1] - pts[0]).cross(pts[2] - pts[0]).length / d[i]
        if d[i] <= most or broad < 0.12 or own[1]:  # (the cut edge of a board is as light as the board)
            out.append((pts, rgb, own))
            continue
        a, b, c = pts[i], pts[(i + 1) % 3], pts[(i + 2) % 3]
        m = (a + b) / 2
        todo += [((a, m, c), rgb, own), ((m, b, c), rgb, own)]
    return out


def light(parts, lamps, open_air=(0.2, 0.17, 0.17), rays=14, reach=2.6, most=1.5):
    """The parts as meshes, their paint darkened by where the lamps do not reach. `lamps`: (point, (r, g, b), how far it is half as bright)."""
    cut = {p.name: split(p.tris, most) for p in parts}
    verts, faces = [], []
    for p in parts:
        for pts, _rgb, own in cut[p.name]:
            if own[1]:
                continue  # (a flame shades nothing)
            faces.append((len(verts), len(verts) + 1, len(verts) + 2))
            verts += pts
    tree = BVHTree.FromPolygons(verts, faces)
    fan = []
    for i in range(rays):
        r, a = math.sqrt((i + 0.5) / rays), i * 2.39996
        fan.append((r * math.cos(a), r * math.sin(a), math.sqrt(1 - r * r)))
    made = []
    for p in parts:
        tris = cut[p.name]
        me = bpy.data.meshes.new(p.name)
        corner, corners = {}, []  # (faces of one plane share their corners: a third of the file)
        for t in tris:
            corners.append(tuple(corner.setdefault((round(v.x, 4), round(v.y, 4), round(v.z, 4)), len(corner)) for v in t[0]))
        tris, corners = zip(*[(t, c) for t, c in zip(tris, corners) if len(set(c)) == 3])
        me.from_pydata([to_blender(v) for v in corner], [], corners)
        colour = me.color_attributes.new("Color", "FLOAT_COLOR", "CORNER")
        uv = me.uv_layers.new(name="Own")
        seen = {}
        for f, (pts, rgb, own) in enumerate(tris):
            n = (pts[1] - pts[0]).cross(pts[2] - pts[0]).normalized()
            t = n.orthogonal().normalized()
            b = n.cross(t)
            mid = (pts[0] + pts[1] + pts[2]) / 3
            for c, q in enumerate(pts):
                key = (round(q.x, 2), round(q.y, 2), round(q.z, 2), round(n.x, 1), round(n.y, 1), round(n.z, 1))
                if key not in seen and not own[1]:
                    start = q + (mid - q) * min(0.25, 0.04 / max(1e-6, (mid - q).length)) + n * 0.008
                    air = 0.0
                    for x, y, z in fan:
                        dist = tree.ray_cast(start, t * x + b * y + n * z, reach)[3]
                        air += 1.0 if dist is None else (dist / reach) ** 1.2 * 0.8
                    air = 0.25 + 0.75 * air / rays
                    sum_ = [open_air[i] * air for i in range(3)]
                    for at, tint, far in lamps:
                        way = Vector(at) - start
                        d = way.length
                        if d > far * 4.5:
                            continue
                        way /= max(d, 1e-6)
                        facing = n.dot(way)
                        if facing <= -0.1:
                            continue
                        if d > 0.5 and tree.ray_cast(start, way, d - 0.4)[0] is not None:
                            continue
                        k = (0.25 + 0.75 * max(0.0, facing)) / (1 + (d / far) ** 2)
                        for i in range(3):
                            sum_[i] += tint[i] * k * (0.6 + 0.4 * air)
                    seen[key] = [1 - math.exp(-1.35 * v) for v in sum_]
                k = (1.0, 1.0, 1.0) if own[1] else seen[key]
                colour.data[f * 3 + c].color = (min(1.0, rgb[0] * k[0]), min(1.0, rgb[1] * k[1]), min(1.0, rgb[2] * k[2]), 1.0)
                uv.data[f * 3 + c].uv = (own[0], 1.0 - own[1])
        me.color_attributes.active_color = colour
        me.materials.append(material())
        ob = bpy.data.objects.new(p.name, me)
        bpy.context.scene.collection.objects.link(ob)
        made.append((ob, len(tris)))
    return made


def marker(name, at, yaw=0.0):
    """A place the game puts something of its own: a flame, a light, a banner. `yaw`: degrees; it looks along its +z."""
    ob = bpy.data.objects.new(name, None)
    ob.location = to_blender(Vector(at))
    ob.rotation_euler = (0, 0, math.radians(yaw))
    bpy.context.scene.collection.objects.link(ob)
    return ob
