"""Model the guild halls (Phase 77) and the trophies that stand in them, in Blender.

  blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_halls.py -- [lodge great_hall keep trophies]

It writes client/assets/halls/<name>.glb. The files are committed: neither a build nor CI needs Blender. How each hall is laid out is
tools/halls.py's, which the server's walls come from too; hall_room.py explains the vocabulary, trophies.py holds the trophies.
A hall's meshes are its floor, walls, roof, posts and things; its empties (Flame, Light, Banner) are places for what the game adds.
Shapes and paint are original to this project."""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))
from hall_room import BRASS, CLOTH, GOLD, GOLD2, IRON, IRON2, OAK, OAK2, OAK3, Part, light, marker, mix  # noqa: E402
from halls import HALLS  # noqa: E402
from stonework import FACE  # noqa: E402
from trophies import build_trophies  # noqa: E402
from workshop import clear  # noqa: E402

OUT = HERE.parent.parent / "client" / "assets" / "halls"
WARM, DAY = (1.35, 0.86, 0.45), (0.34, 0.42, 0.62)
DOOR = 1.7  # half as wide as the way out


class Hall:
    def __init__(self, h):
        self.h = h
        self.w, self.d = h["size"][0] / 2, h["size"][1] / 2
        self.high = h["height"]
        self.lamps, self.marks, self.banners = [], [], 0
        self.parts = {}

    def part(self, name):
        return self.parts.setdefault(name, Part(name))

    def lamp(self, at, far, tint=WARM, k=1.0):
        self.lamps.append((at, tuple(c * k for c in tint), far))

    def walls(self):
        """(part, how long, where, turned how far) of each: x runs along it from its left as one faces it."""
        w, d = self.w, self.d
        return {"north": (self.part("wall_north"), 2 * w, (-w, 0, -d), 0), "south": (self.part("wall_south"), 2 * w, (w, 0, d), 180),
                "west": (self.part("wall_west"), 2 * d, (-w, 0, d), 90), "east": (self.part("wall_east"), 2 * d, (w, 0, -d), -90)}

    def along(self, side, z):
        """Where on the west or east wall the world's z is."""
        return self.d - z if side == "west" else z + self.d

    def side_z(self, side):
        return sorted(z for x, z, _yaw in self.h["plinths"] if (x < 0) == (side == "west"))

    def between(self, side):
        """The middles between the plinths of a side: a banner's places."""
        zs = self.side_z(side)
        return [(a + b) / 2 for a, b in zip(zs, zs[1:])]

    def banner(self, side, x, top, wide, long, out=0.17, rod=0.14):
        """On a wall: a rod now, and its cloth in the game (each so far out from it)."""
        p, _length, at, turn = self.walls()[side]
        p.push(at, (0, turn, 0))
        p.rod(x, top, wide, out=rod)
        q = p.moves[-1] @ Vector((x, top, out))
        p.pop()
        self.banners += 1
        self.marks.append(marker(f"Banner{self.banners}_{round(wide * 100)}_{round(long * 100)}", tuple(q), turn))

    def fires(self, colours):
        for i, (x, z, r) in enumerate(self.h["fires"]):
            self.part("things").hearth(x, z, r, colours)
            self.lamp((x, 1.1, z), 6.0, (1.5, 0.78, 0.32), 1.1)
            self.marks += [marker(f"Flame{i + 1}", (x, 0.3, z)), marker(f"Light_fire{i + 1}", (x, 1.8, z))]

    def finish(self):
        for i, (at, _tint, far) in enumerate(self.lamps):
            print(f"[halls]   lamp {i + 1} at {tuple(round(v, 1) for v in at)}, {far} m")
        made = light(list(self.parts.values()), self.lamps, most=1.5 if self.w < 18 else 2.0)
        print(f"[halls] {self.h['id']}: " + ", ".join(f"{ob.name} {n}" for ob, n in made) + f"; {sum(n for _o, n in made)} triangles")
        return [ob for ob, _n in made] + self.marks


# ---------------------------------------------------------------- the lodge: timber

def lodge(h):
    r = Hall(h)
    w, d, high = r.w, r.d, r.high
    boards, daub = (OAK, "#6e4a2d", "#815b39", "#74502f"), ("#b7a27e", "#ae9874", "#bfab87")
    f = r.part("floor")
    f.lay(-w, w, -d, d, 0.42, 3.4, boards, 0.018, stagger=1)
    f.carpet(-1.1, 1.1, 2.4, d - 1.7)
    f.carpet(-1.1, 1.1, -d + 3.4, -2.4)
    for side, (p, length, at, turn) in r.walls().items():
        p.push(at, (0, turn, 0))
        holes = []
        if side == "south":
            holes = [(w - DOOR - 0.02, w + DOOR + 0.02, 0, 3.4)]
        elif side == "north":
            holes = [(w + x - 0.75, w + x + 0.75, 3.0, 5.2) for x in (-5.6, 5.6)]
        else:
            holes = [(r.along(side, z) - 0.65, r.along(side, z) + 0.65, 2.9, 5.0) for z in r.side_z(side)]
        # A footing of field stone, boards to the shoulder, and daub between timbers above.
        p.courses(length, [0, 0.35, 0.7], 0.75, ("#6f6a62", "#7d776c", "#625d57"), holes, 0.14, 0.05)
        p.courses(length, [0.7, 2.3], 0.36, boards, holes, 0.05, 0.018, stagger=False)
        p.courses(length, [2.3, high], 1.9, daub, holes, 0.02, 0.006, stagger=False)
        beam = OAK2
        for y, t in ((0.7, 0.13), (2.3, 0.2), (high - 0.22, 0.24)):
            cuts = [(0, length)]
            for a, b, lo, hi in holes:
                if lo < y + t and hi > y:
                    cuts = [s for x0, x1 in cuts for s in ((x0, min(x1, a - 0.3)), (max(x0, b + 0.3), x1)) if s[1] > s[0]]
            for x0, x1 in cuts:
                p.box((x0, y, 0), (x1, y + t, 0.16), beam, 0.025)
        n = round(length / 2.0)
        for i in range(n + 1):
            x = min(max(length * i / n, 0.12), length - 0.12)
            if not any(a - 0.2 < x < b + 0.2 for a, b, _lo, _hi in holes):
                p.box((x - 0.12, 0.7, 0), (x + 0.12, high, 0.13), beam, 0.025)
        for a, b, lo, hi in holes:
            if side == "south":
                p.push((w, 0, 0))
                p.doors(DOOR, 3.4, (OAK2, "#563822", "#69462a"), IRON, "#7d776c")
                p.pop()
            else:
                p.window(a, b, lo, hi, OAK2, ("#8a4a1c", "#f0b45a", "#e59a3c", "#f7c97c", "#d98a34"), 0.3, False)
        if side == "north":
            p.shelves(w - 6.7, w - 2.7, 2.1, 0.42, "coffers")
            p.shelves(w + 2.9, w + 6.9, 2.1, 0.42, "books")
            horns(p, w, 4.4, 1.0)
        p.pop()
    for side in ("west", "east"):
        for z in r.between(side):
            r.banner(side, r.along(side, z), 4.5, 1.15, 2.4)
    for x in (-2.35, 2.35):
        r.banner("north", w + x, 4.9, 1.1, 2.5)
    roof = r.part("roof")
    ridge = high + 2.9
    for s in (-1, 1):
        rows = 7
        for i in range(rows):
            a, b = i / rows, (i + 1) / rows
            x0, x1 = s * w * (1 - a), s * w * (1 - b)
            y0, y1 = high + (ridge - high) * a, high + (ridge - high) * b
            for k in range(10):
                z0, z1 = -d + 2 * d * k / 10, -d + 2 * d * (k + 1) / 10
                q = [(x0, y0, z0), (x0, y0, z1 - 0.02), (x1, y1 - 0.02, z1 - 0.02), (x1, y1 - 0.02, z0)]
                roof.face(q if s > 0 else list(reversed(q)), roof.rng.choice((OAK2, "#553823", "#644329")))
        for k in range(9):  # rafters
            z = -d + 0.3 + (2 * d - 0.6) * k / 8
            roof.hull([(s * w, high - 0.1, z + e) for e in (-0.08, 0.08)] + [(s * w, high + 0.12, z + e) for e in (-0.08, 0.08)]
                      + [(s * 0.05, ridge - 0.22, z + e) for e in (-0.08, 0.08)] + [(s * 0.05, ridge, z + e) for e in (-0.08, 0.08)], OAK3)
    for s in (-1, 1):  # the gables
        q = [(-w, high, s * d), (w, high, s * d), (0, ridge, s * d)]
        roof.face(q if s < 0 else list(reversed(q)), daub[0])
    roof.box((-0.14, ridge - 0.34, -d), (0.14, ridge - 0.08, d), OAK3, 0.03)
    zs = sorted({z for _x, z, _r in h["posts"]})
    for z in zs:
        roof.box((-w, 5.35, z - 0.15), (w, 5.7, z + 0.15), OAK2, 0.04)
        roof.box((-0.13, 5.7, z - 0.12), (0.13, ridge - 0.3, z + 0.12), OAK2, 0.03)
        for s in (-1, 1):
            roof.tube([(s * 0.1, 6.0, z, 0.09), (s * 1.6, 7.2, z, 0.08), (s * 3.4, high + 1.9, z, 0.09)], OAK2, 5, 3)
    posts = r.part("posts")
    for x, z, _q in h["posts"]:
        posts.box((x - 0.33, 0, z - 0.33), (x + 0.33, 0.3, z + 0.33), "#6f6a62", 0.05)
        posts.lathe([(0.3, 0.27), (0.4, 0.23), (1.2, 0.22), (1.26, 0.26), (1.34, 0.26), (1.4, 0.22), (3.4, 0.21), (3.46, 0.25), (3.54, 0.25), (3.6, 0.21), (5.0, 0.21), (5.15, 0.3), (5.35, 0.3)],
                    8, OAK, (x, z), turn=0.5)
        for a in range(12):  # a cord cut into it
            t = math.tau * a / 12
            posts.ball((x + math.cos(t) * 0.215, 1.6 + a * 0.135, z + math.sin(t) * 0.215), 0.05, GOLD, 0)
        for s in (-1, 1):
            posts.tube([(x, 4.2, z + s * 0.15, 0.08), (x, 4.95, z + s * 0.45, 0.075), (x, 5.45, z + s * 1.15, 0.085)], OAK2, 5, 3)
        out = -1 if x < 0 else 1
        posts.sconce((x + out * 0.2, 2.6, z), (out, 0))
        r.lamp((x + out * 0.5, 2.95, z), 2.7)
    plate = r.part("roof")
    for x in (-5.4, 5.4):
        plate.box((x - 0.14, 5.02, -d), (x + 0.14, 5.35, d), OAK2, 0.035)
    things = r.part("things")
    for z in (-7.0, 7.0):
        things.wheel(0, 3.9, z, 0.95, 5.4)
        r.lamp((0, 4.0, z), 3.6)
    r.marks += [marker("Light_a", (0, 3.6, -8)), marker("Light_b", (0, 3.6, 8))]
    r.fires(("#6f6a62", "#7d776c", "#5b564f"))
    for t in h["tables"]:
        things.table(*t)
    seat_oak(things, *h["seat"][:2])
    things.chest((-6.3, 0, -12.6), (1.0, 0.7, 0.6), 12)
    things.chest((-3.2, 0, -12.9), (0.8, 0.55, 0.5), -8, OAK3)
    for x, z in ((-9.2, 12.9), (-8.4, 13.2), (9.2, 12.9), (9.3, -12.9), (-9.3, -12.9)):
        things.barrel(x, z, things.rng.uniform(0.9, 1.05))
    return r.finish()


def horns(p, x, y, k):
    """A stag's skull over the seat."""
    p.push((x, y, 0.1), (0, 0, 0), k)
    p.box((-0.3, -0.3, -0.1), (0.3, 0.42, 0.02), OAK3, 0.05)
    p.skull((0, -0.18, 0.12), 0.19)
    for s in (-1, 1):
        p.tube([(s * 0.1, 0.18, 0.08, 0.04), (s * 0.42, 0.4, 0.16, 0.036), (s * 0.62, 0.86, 0.12, 0.03), (s * 0.5, 1.25, 0.18, 0.008)], "#a98f68", 5, 3)
        for a, b, c in ((0.4, 0.42, 0.62), (0.6, 0.8, 1.02), (0.63, 0.98, 0.66)):
            p.tube([(s * a, b - 0.05, 0.14, 0.026), (s * (a + 0.12), c, 0.34, 0.006)] if c > 0.65 else [(s * a, b, 0.14, 0.026), (s * (a - 0.16), c + 0.1, 0.3, 0.006)], "#a98f68", 4, 2)
    p.pop()


def seat_oak(p, x, z):
    p.push((x, 0, z))
    for sx in (-0.42, 0.42):
        p.box((sx - 0.07, 0, -0.36), (sx + 0.07, 1.95, -0.2), OAK2, 0.02)
        p.box((sx - 0.07, 0, 0.3), (sx + 0.07, 0.86, 0.44), OAK2, 0.02)
        p.box((sx - 0.08, 0.8, -0.3), (sx + 0.08, 0.9, 0.5), OAK, 0.02)
        p.ball((sx, 2.02, -0.28), 0.1, GOLD)
    p.box((-0.42, 0.42, -0.3), (0.42, 0.54, 0.44), OAK, 0.02)
    for i in range(5):
        a = -0.35 + 0.14 * i
        p.box((a + 0.008, 0.54, -0.32), (a + 0.132, 1.62 + 0.2 * math.sin(math.pi * (i + 0.5) / 5), -0.24), OAK, 0.012)
    p.box((-0.44, 1.5, -0.25), (0.44, 1.6, -0.18), OAK2, 0.02)
    p.rock((0, 0.58, 0.05), (0.38, 0.07, 0.36), "#8b7a62", 18)  # a fleece
    p.rock((0, 1.0, -0.2), (0.32, 0.42, 0.07), "#968468", 18)
    p.pop()


# ---------------------------------------------------------------- the great hall: dressed stone

GREY = ("#8a857b", "#918c82", "#827d74", "#98938a")


def great_hall(h):
    r = Hall(h)
    w, d, high = r.w, r.d, r.high
    glass = ("#7a2230", "#e8a648", "#d8c080", "#3f6f95", "#e8a648", "#a8362e")
    f = r.part("floor")
    f.lay(-w, w, -d, d, 1.25, 1.25, ("#7b766d", "#847f75", "#736e66", "#8b867c"), 0.025, stagger=0.5)
    f.carpet(-1.4, 1.4, 6.6, d - 1.8)
    f.carpet(-1.4, 1.4, -12.7, 1.6)
    r_walls = r.walls()
    for side, (p, length, at, turn) in r_walls.items():
        p.push(at, (0, turn, 0))
        if side == "south":
            holes = [(w - DOOR - 0.02, w + DOOR + 0.02, 0, 3.9)]
        elif side == "north":
            holes = [(w - 1.5, w + 1.5, 4.2, 7.5)] + [(w + x - 0.8, w + x + 0.8, 3.7, 6.7) for x in (-11.8, 11.8)]
        else:
            holes = [(r.along(side, z) - 0.7, r.along(side, z) + 0.7, 3.5, 6.6) for z in r.side_z(side)]
        rows = [0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 4.6, 5.2, 5.8, 6.4, 7.0, 7.5, high]
        p.courses(length, rows, 1.35, GREY, holes, 0.05, 0.035)
        for y, t, z in ((0.0, 0.42, 0.2), (3.0, 0.16, 0.14), (high - 0.3, 0.3, 0.24)):
            for x0, x1 in ([(0, holes[0][0] - 0.42), (holes[0][1] + 0.42, length)] if side == "south" and y < 3.5 else [(0, length)]):
                p.box((x0, y, 0), (x1, y + t, z), "#a09a8e", 0.05)
        for a, b, lo, hi in holes:
            if side == "south":
                p.push((w, 0, 0))
                p.doors(DOOR, 3.9, (OAK2, "#563822", "#69462a"), IRON, "#a09a8e")
                p.pop()
            else:
                p.window(a, b, lo, hi, "#a09a8e", glass, 0.45, True)
        if side in ("west", "east"):
            for z in (14.0, 7.0, 0.0, -7.0, -14.0):  # buttresses that take the beams, over the wainscot
                x = r.along(side, z)
                if min(abs(x - (a + b) / 2) for a, b, _lo, _hi in holes) > 1.15:
                    p.box((x - 0.3, 3.16, 0), (x + 0.3, high - 0.3, 0.26), "#98938a", 0.05)
        if side == "north":
            p.shelves(w - 10.9, w - 6.3, 2.5, 0.45, "coffers", rows=5)
            p.shelves(w + 6.3, w + 10.9, 2.5, 0.45, "jars", rows=5)
        if side == "south":
            p.shelves(w - 13.6, w - 13.0 + 0.6, 2.2, 0.4, "books")
        p.pop()
    for side in ("west", "east"):
        for z in r.between(side):
            r.banner(side, r.along(side, z), 5.6, 1.25, 2.5, 0.38, 0.33)  # (in front of the buttresses)
    for x in (-3.6, 3.6):
        r.banner("north", w + x, 6.6, 1.6, 3.6, 0.3)
    posts = r.part("posts")
    for x, z, _q in h["posts"]:
        posts.box((x - 0.72, 0, z - 0.72), (x + 0.72, 0.22, z + 0.72), "#847f75", 0.05)
        posts.lathe([(0.22, 0.68), (0.36, 0.66), (0.42, 0.54), (0.52, 0.58), (0.6, 0.46)], 16, "#98938a", (x, z))
        posts.lathe([(0.6, 0.46), (4.0, 0.44)], 16, "#8f8a80", (x, z), flute=0.1)
        posts.lathe([(4.0, 0.47), (4.08, 0.52), (4.16, 0.47), (4.5, 0.7), (4.62, 0.76)], 16, "#a09a8e", (x, z))
        for a in range(8):  # leaves round its head
            posts.push((x, 4.16, z), (0, 45 * a, 0))
            posts.hull([(-0.12, 0, 0.44), (0.12, 0, 0.44), (0, 0, 0.5), (-0.08, 0.26, 0.62), (0.08, 0.26, 0.62), (0, 0.3, 0.74)], "#b0a99b")
            posts.pop()
        posts.box((x - 0.74, 4.62, z - 0.74), (x + 0.74, 4.8, z + 0.74), "#a09a8e", 0.04)
        for out in (-1, 1):
            posts.sconce((x + out * 0.44, 2.7, z), (out, 0))
            r.lamp((x + out * 0.8, 3.05, z), 2.6, k=0.8)
    arches = r.part("arches")
    for x in (-8.4, 8.4):
        zs = [-d] + sorted({q for a, q, _r in h["posts"] if a == x}) + [d]
        for a, b in zip(zs, zs[1:]):
            half = (b - a) / 2 - (0.36 if a in (-d, d) or b in (-d, d) else 0.7)
            mid = (a + b) / 2 + (-0.34 if a == -d else 0.34 if b == d else 0.0)
            arches.push((x, 0, mid), (0, 90, 0))
            tint(arches, "#918c82", lambda: arches.arch(half, 4.8, 6.9, -0.42, 0.42, True, 0.42, 13, 0.03, high, 0.06))
            arches.pop()
        for q in zs[1:-1]:
            arches.box((x - 0.42, 4.8, q - 0.72), (x + 0.42, high, q + 0.72), "#918c82", 0.02)
    roof = r.part("roof")
    joists(roof, -w, w, -d, d, high, 15)
    things = r.part("things")
    for z in (-12.0, -4.0, 12.0):
        things.wheel(0, 5.0, z, 1.25, high - 0.3, 10)
        r.lamp((0, 5.1, z), 4.6, k=1.1)
    for x in (-11.8, 0.0, 11.8):
        r.lamp((x, 5.4, -d + 1.0), 3.2, DAY)
    for side in (-1, 1):
        for z in (15, 3.5, -3.5, -15.5):
            r.lamp((side * (w - 0.9), 5.1, z), 2.6, DAY)
    r.marks += [marker(f"Light_{i}", (0, 4.4, z)) for i, z in enumerate((-17, -6, 14))]
    r.fires(("#8a857b", "#918c82", "#736e66"))
    for t in h["tables"]:
        things.table(*t)
    dais(things, h["dais"], ("#98938a", "#a09a8e", "#8a857b"))
    seat_stone(things, *h["seat"][:2], h["dais"][4])
    things.chest((-10.6, 0, -21.4), (1.1, 0.8, 0.65), 6)
    things.chest((-6.4, 0, -21.5), (1.1, 0.8, 0.65), -7, OAK3)
    for x, z in ((6.0, -22.0), (10.9, -22.0), (11.6, -21.6), (13.9, 21.8), (13.2, 22.0)):
        things.barrel(x, z, things.rng.uniform(0.95, 1.1))
    return r.finish()


def tint(p, colour, make):
    """What `make` lays on as the zone's stone is given a colour of its own."""
    from workshop import hexa
    n = len(p.tris)
    make()
    c = hexa(colour)
    p.tris[n:] = [(pts, tuple(rgb[i] * c[i] for i in range(3)) if not own[0] else rgb, (1.0, own[1])) for pts, rgb, own in p.tris[n:]]


def joists(p, x0, x1, z0, z1, y, n):
    """A flat timber ceiling: boards, joists across, and three great beams along."""
    k = 0
    z = z0
    while z < z1 - 0.01:
        e = min(z1, z + 0.6)
        p.quad(x0, x1, z + 0.01, e - 0.01, y, p.rng.choice((OAK2, "#553823", "#644329")), up=False)
        z = e
        k += 1
    for i in range(n):
        q = z0 + (z1 - z0) * (i + 0.5) / n
        p.box((x0, y - 0.26, q - 0.13), (x1, y, q + 0.13), OAK3, 0.03)
        for x in (x0 + 0.5, x1 - 0.5):
            s = -1 if x < 0 else 1
            p.hull([(s * abs(x0), y - 0.95, q + e) for e in (-0.1, 0.1)] + [(s * abs(x0), y - 0.26, q + e) for e in (-0.1, 0.1)] + [(s * (abs(x0) - 0.9), y - 0.26, q + e) for e in (-0.1, 0.1)], OAK2)
    for x in (x0 * 0.28, 0.0, x1 * 0.28):
        p.box((x - 0.17, y - 0.44, z0), (x + 0.17, y - 0.2, z1), OAK2, 0.04)


def dais(p, d, colours, gilt=None):
    x, z, radius, rim, rise = d
    n = 3
    rows = []
    for i in range(n):  # steps up the slope the server walks people on
        r0, r1 = radius - rim * i / n, radius - rim * (i + 1) / n
        rows += [(rise * i / n, r0 - 0.02), (rise * (i + 0.8) / n, r0 - 0.02), (rise * (i + 1) / n, r0 - 0.07)]
        p.lathe([(rise * i / n, r0 - 0.02), (rise * (i + 0.82) / n, r0 - 0.02), (rise * (i + 1) / n, r0 - 0.08), (rise * (i + 1) / n + 0.001, r1 - 0.05)], 40, colours[i % len(colours)], (x, z), cap=False)
        if gilt:
            p.lathe([(rise * (i + 0.55) / n, r0 - 0.01), (rise * (i + 0.75) / n, r0 - 0.005)], 40, gilt, (x, z), cap=False)
    top = radius - rim
    rings = 4
    for k in range(rings):  # its floor: a round of flags
        a, b = top * k / rings, top * (k + 1) / rings
        m = 1 if k == 0 else 8 * k
        for i in range(max(m, 1)):
            if k == 0:
                p.face([(x + math.cos(-math.tau * j / 16) * b * 0.99, rise + 0.004, z + math.sin(-math.tau * j / 16) * b * 0.99) for j in range(16)], gilt or colours[1])
                continue
            t0, t1 = -math.tau * i / m, -math.tau * (i + 1) / m
            e = 0.012
            pts = [(b - e, t0), (b - e, (t0 + t1) / 2), (b - e, t1), (a + e, t1), (a + e, (t0 + t1) / 2), (a + e, t0)]
            p.face([(x + math.cos(t) * q, rise + 0.004, z + math.sin(t) * q) for q, t in pts], p.rng.choice(colours), FACE * p.rng.uniform(0.92, 1.05))
    p.face([(x + math.cos(-math.tau * j / 40) * (top + 0.02), rise, z + math.sin(-math.tau * j / 40) * (top + 0.02)) for j in range(40)], "#2a2622")


def seat_stone(p, x, z, y):
    p.push((x, y, z))
    stone, pale = "#8a857b", "#a8a295"
    p.box((-0.72, 0, -0.55), (0.72, 0.16, 0.7), stone, 0.04)
    p.box((-0.6, 0.16, -0.45), (0.6, 0.56, 0.45), stone, 0.04)
    for s in (-1, 1):
        p.box((s * 0.6 - 0.12, 0.16, -0.45), (s * 0.6 + 0.12, 0.98, 0.5), pale, 0.04)
        p.ball((s * 0.6, 1.04, 0.4), 0.14, pale)
        p.lathe([(0.16, 0.13), (2.5, 0.11), (2.55, 0.17), (2.65, 0.17), (2.95, 0.0)], 8, pale, (s * 0.6, -0.42))
    p.slab([(-0.55, 0.5), (0.55, 0.5), (0.55, 2.3), (0.3, 2.75), (0, 3.0), (-0.3, 2.75), (-0.55, 2.3)], -0.52, -0.32, stone, 0.04)
    p.slab([(-0.36, 0.7), (0.36, 0.7), (0.36, 2.15), (0, 2.6), (-0.36, 2.15)], -0.33, -0.28, CLOTH, 0.02)
    p.box((-0.44, 0.56, -0.28), (0.44, 0.68, 0.42), CLOTH, 0.05)
    p.stud((0, 2.72, -0.32), 0.1, 0.06, GOLD, 8)
    p.pop()


# ---------------------------------------------------------------- the keep: marble

PALE = ("#cfc6b4", "#c8bfac", "#d6cdbc", "#c2b8a5")
DARK = "#4a4650"


def keep(h):
    r = Hall(h)
    w, d, high = r.w, r.d, r.high
    glass = ("#c79a3a", "#4f86b8", "#7fb0d8", "#e8d49a", "#35608c", "#d8b45c")
    f = r.part("floor")
    f.lay(-w, w, -d, d, 2.0, 2.0, ("#bfb5a2", "#c7bdaa", "#b7ad9b"), 0.02, stagger=0.0, under="#6b5a34")
    for i in range(1, 20):  # dark lozenges where the flags meet
        for j in range(1, 33):
            x, z, q = -w + 2 * i, -d + 2 * j, 0.32
            f.face([(x - q, 0.004, z), (x, 0.004, z + q), (x + q, 0.004, z), (x, 0.004, z - q)], DARK)
    blue = "#28344f"
    f.carpet(-1.7, 1.7, 16.6, d - 1.9, blue, GOLD)
    f.carpet(-1.7, 1.7, 4.6, 11.4, blue, GOLD)
    f.carpet(-1.7, 1.7, -17.7, -0.6, blue, GOLD)
    for side, (p, length, at, turn) in r.walls().items():
        p.push(at, (0, turn, 0))
        if side == "south":
            holes = [(w - DOOR - 0.02, w + DOOR + 0.02, 0, 4.4)]
        elif side == "north":
            holes = [(w - 1.9, w + 1.9, 4.6, 9.2)] + [(w + x - 0.9, w + x + 0.9, 4.4, 8.4) for x in (-15.0, -10.0, 10.0, 15.0)]
        else:
            holes = [(r.along(side, z) - 0.85, r.along(side, z) + 0.85, 4.2, 8.4) for z in r.side_z(side)]
        p.courses(length, [0.0, 0.9], 2.5, ("#565160", "#4f4b57"), holes, 0.1, 0.05, stagger=False)
        p.courses(length, [0.9, 3.4], 2.5, PALE, holes, 0.06, 0.09, stagger=False)
        p.courses(length, [3.4, 4.2, 5.6, 7.0, 8.4, high], 2.5, PALE, holes, 0.05, 0.03)
        for y, t, z, c in ((0.9, 0.12, 0.17, GOLD), (3.4, 0.22, 0.2, "#ddd5c5"), (3.62, 0.05, 0.16, GOLD), (high - 0.55, 0.3, 0.26, "#ddd5c5"), (high - 0.25, 0.25, 0.4, "#ddd5c5"), (high - 0.62, 0.07, 0.2, GOLD)):
            for x0, x1 in ([(0, holes[0][0] - 0.42), (holes[0][1] + 0.42, length)] if side == "south" and y < 4 else [(0, length)]):
                p.box((x0, y, 0), (x1, y + t, z), c, 0.03)
        for a, b, lo, hi in holes:
            if side == "south":
                p.push((w, 0, 0))
                p.doors(DOOR, 4.4, ("#4f3420", "#5a3c25", "#46301d"), BRASS, "#ddd5c5")
                p.pop()
            else:
                p.window(a, b, lo, hi, "#ddd5c5", glass, 0.5, False, 0.3)
        if side in ("west", "east"):
            for z in r.between(side) + [29.0, -29.0]:  # pilasters
                x = r.along(side, z)
                p.box((x - 0.5, 0, 0), (x + 0.5, 0.9, 0.24), DARK, 0.04)
                p.box((x - 0.4, 1.02, 0), (x + 0.4, 8.7, 0.2), "#d6cdbc", 0.05)
                p.box((x - 0.52, 8.7, 0), (x + 0.52, 9.38, 0.32), GOLD, 0.08)
        if side == "north":
            p.shelves(w - 12.6, w - 7.4, 3.0, 0.5, "coffers", rows=6)
            p.shelves(w + 7.4, w + 12.0, 3.0, 0.5, "jars", rows=6)
            p.shelves(w + 13.2, w + 17.4, 3.0, 0.5, "books", rows=6)
            p.shelves(w - 17.4, w - 13.4, 3.0, 0.5, "books", rows=6)
        p.pop()
    for side in ("west", "east"):
        for z in r.between(side):
            r.banner(side, r.along(side, z), 7.4, 1.3, 3.2, 0.26)
    for x in (-4.0, 4.0):
        r.banner("north", w + x, 8.3, 2.0, 4.6, 0.3)
    posts = r.part("posts")
    for x, z, _q in h["posts"]:
        posts.box((x - 0.92, 0, z - 0.92), (x + 0.92, 0.3, z + 0.92), DARK, 0.05)
        posts.lathe([(0.3, 0.88), (0.46, 0.88), (0.54, 0.7), (0.66, 0.76), (0.76, 0.62)], 20, "#ddd5c5", (x, z))
        posts.lathe([(0.76, 0.62), (0.84, 0.64), (0.9, 0.6)], 20, GOLD, (x, z), cap=False)
        posts.lathe([(0.9, 0.58), (3.2, 0.57), (5.6, 0.52)], 24, "#d6cdbc", (x, z), flute=0.09)
        posts.lathe([(5.6, 0.55), (5.7, 0.62), (5.78, 0.55)], 20, GOLD, (x, z), cap=False)
        posts.lathe([(5.74, 0.55), (6.2, 0.66), (6.35, 0.84)], 20, "#ddd5c5", (x, z))
        for a in range(10):
            posts.push((x, 5.78, z), (0, 36 * a, 0))
            posts.hull([(-0.14, 0, 0.52), (0.14, 0, 0.52), (0, 0, 0.6), (-0.1, 0.34, 0.68), (0.1, 0.34, 0.68), (0, 0.46, 0.86)], GOLD)
            posts.pop()
        posts.box((x - 0.9, 6.35, z - 0.9), (x + 0.9, 6.6, z + 0.9), "#ddd5c5", 0.04)
        for out in (-1, 1):
            posts.sconce((x + out * 0.55, 3.0, z), (out, 0), BRASS)
            r.lamp((x + out * 0.95, 3.35, z), 2.9, k=0.75)
    arches = r.part("arches")
    for x in (-11.6, 11.6):
        zs = [-d] + sorted({q for a, q, _r in h["posts"] if a == x}) + [d]
        for a, b in zip(zs, zs[1:]):
            half = (b - a) / 2 - (0.42 if a == -d or b == d else 0.84)
            mid = (a + b) / 2 + (-0.42 if a == -d else 0.42 if b == d else 0.0)
            arches.push((x, 0, mid), (0, 90, 0))
            tint(arches, "#cfc6b4", lambda: arches.arch(half, 6.6, 8.9, -0.5, 0.5, False, 0.4, 13, 0.03, high, 0.06))
            arches.pop()
        for q in zs[1:-1]:
            arches.box((x - 0.5, 6.6, q - 0.86), (x + 0.5, high, q + 0.86), "#cfc6b4", 0.02)
            for s in (-1, 1):
                arches.push((x + s * 0.5, 8.6, q), (0, 90 * s, 0))
                arches.stud((0, 0, 0), 0.34, 0.08, GOLD, 10)
                arches.stud((0, 0, 0.03), 0.18, 0.12, GOLD2, 10)
                arches.pop()
    roof = r.part("roof")
    coffers(roof, -11.1, 11.1, -d, d, high, 7, 21)
    for s in (-1, 1):
        coffers(roof, *sorted((s * 12.1, s * w)), -d, d, high, 2, 21)
    things = r.part("things")
    for z in (-19.0, -10.0, 8.0, 21.0):
        things.wheel(0, 6.4, z, 1.7, high - 0.2, 14, BRASS)
        things.wheel(0, 7.2, z, 1.0, high - 0.2, 8, BRASS)
        r.lamp((0, 6.6, z), 5.8, k=1.15)
    for x in (-15.0, -9.0, 0.0, 9.0, 15.0):
        r.lamp((x, 6.4, -d + 1.2), 3.8, DAY)
    for side in (-1, 1):
        for z in (25, 15, 5, -5, -15, -25):
            r.lamp((side * (w - 1.0), 6.2, z), 3.4, DAY)
    r.marks += [marker(f"Light_{i}", (0, 5.4, z)) for i, z in enumerate((-24, -10, 24))]
    r.fires(("#cfc6b4", "#c2b8a5", DARK))
    for t in h["tables"]:
        things.table(*t, "#6b4528", "#4f3420")
    dais(things, h["dais"], ("#cfc6b4", "#ddd5c5", "#c2b8a5"), GOLD)
    seat_gilt(things, *h["seat"][:2], h["dais"][4])
    for x, k in ((-12.3, 5), (-7.6, -6)):
        things.chest((x, 0, -31.2), (1.2, 0.85, 0.7), k, OAK3, BRASS)
    for x in (6.9, 12.6):
        things.barrel(x, -31.9, 1.1)
    return r.finish()


def coffers(p, x0, x1, z0, z1, y, nx, nz):
    p.quad(x0, x1, z0, z1, y, "#36405c", up=False)
    w, l = (x1 - x0) / nx, (z1 - z0) / nz
    for i in range(nx + 1):
        x = x0 + w * i
        p.box((x - 0.16, y - 0.32, z0), (x + 0.16, y, z1), "#ddd5c5", 0.04)
    for j in range(nz + 1):
        z = z0 + l * j
        p.box((x0, y - 0.3, z - 0.16), (x1, y, z + 0.16), "#d6cdbc", 0.04)
    for i in range(nx):
        for j in range(nz):
            p.push((x0 + w * (i + 0.5), y, z0 + l * (j + 0.5)), (90, 0, 0))
            p.stud((0, 0, 0), 0.42, 0.06, GOLD, 8)
            p.stud((0, 0, 0.02), 0.16, 0.14, GOLD2, 6)
            p.pop()


def seat_gilt(p, x, z, y):
    p.push((x, y, z))
    pale = "#ddd5c5"
    p.box((-0.85, 0, -0.65), (0.85, 0.18, 0.85), DARK, 0.04)
    p.box((-0.7, 0.18, -0.5), (0.7, 0.6, 0.5), pale, 0.04)
    for s in (-1, 1):
        p.box((s * 0.7 - 0.13, 0.18, -0.5), (s * 0.7 + 0.13, 1.02, 0.56), pale, 0.05)
        p.tube([(s * 0.7, 1.06, -0.4, 0.09), (s * 0.7, 1.08, 0.4, 0.1), (s * 0.7, 0.96, 0.62, 0.13), (s * 0.7, 0.86, 0.56, 0.08)], GOLD, 7, 3)
        for k in range(6):  # wings for a back
            a = 0.35 + k * 0.2
            p.hull([(s * 0.42, 1.2 + k * 0.24, -0.45), (s * 0.42, 1.42 + k * 0.26, -0.45), (s * (0.62 + math.cos(a) * 1.15), 1.75 + k * 0.38 + math.sin(a) * 0.45, -0.42),
                    (s * 0.8, 1.35 + k * 0.27, -0.52), (s * 0.8, 1.35 + k * 0.27, -0.38)], mix(GOLD, GOLD2, k / 6))
    p.slab([(-0.6, 0.55), (0.6, 0.55), (0.6, 2.5), (0.32, 3.1), (0, 3.35), (-0.32, 3.1), (-0.6, 2.5)], -0.58, -0.36, GOLD, 0.05)
    p.slab([(-0.42, 0.75), (0.42, 0.75), (0.42, 2.35), (0, 2.85), (-0.42, 2.35)], -0.37, -0.31, "#28344f", 0.03)
    p.box((-0.54, 0.6, -0.32), (0.54, 0.74, 0.46), "#28344f", 0.05)
    p.ball((0, 3.42, -0.46), 0.16, GOLD2)
    p.pop()


ROOMS = {"lodge": lodge, "great_hall": great_hall, "keep": keep}


def write(path, objects):
    for ob in bpy.data.objects:
        ob.select_set(ob in objects)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.gltf(filepath=str(path), export_format="GLB", use_selection=True, export_animations=False, export_yup=True,
                              export_texcoords=True, export_normals=True, export_vertex_color="MATERIAL", export_extras=False, export_apply=False)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    OUT.mkdir(parents=True, exist_ok=True)
    for name in args or [*ROOMS, "trophies"]:
        clear()
        made = build_trophies() if name == "trophies" else ROOMS[name](next(h for h in HALLS if h["id"] == name))
        write(OUT / f"{name}.glb", made)
        print(f"[halls] wrote {name}: {(OUT / f'{name}.glb').stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
