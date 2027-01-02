"""Model the homes (Phase 86) and the furniture that goes in them and in guild halls, in Blender.

  blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_homes.py -- [garret cottage townhouse furniture]

It writes client/assets/homes/<name>.glb. The files are committed: neither a build nor CI needs Blender. How each home is laid out, and
how large each piece of furniture is, is tools/homes.py's, which the server's walls come from too; hall_room.py explains the vocabulary.
A home's empties (Flame, Light) are places for what the game adds. Shapes and paint are original to this project."""
import math
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))
from build_halls import DAY, WARM, joists, write  # noqa: E402
from furniture import build_furniture  # noqa: E402
from hall_room import BRASS, EMBER, IRON, IRON2, OAK, OAK2, OAK3, Part, light, marker, mix  # noqa: E402
from homes import DOOR, HOMES, INNER, rows  # noqa: E402
from stonework import FACE, GLOW  # noqa: E402
from workshop import clear  # noqa: E402

OUT = HERE.parent.parent / "client" / "assets" / "homes"
LINTEL = 2.55  # how high the doorways inside a home are

# What each style's walls are made of: the footing's stones, the boards, what is above them, the beams, the floor and the window's glass.
LOOKS = {
    "timber": {"foot": None, "boards": (OAK, "#6e4a2d", "#815b39", "#74502f"), "to": 1.15, "above": ("#a98f68", "#a0865f", "#b19872"), "beam": OAK2, "floor": ("#7f5a38", "#6e4a2d", "#8a6440"),
               "glass": ("#3c3f4a", "#7f93ad", "#8ea2b8", "#6f839e", "#93a8bd")},
    "plaster": {"foot": ("#77716a", "#827c74", "#6a655e"), "boards": ("#8a6a46", "#94734d", "#7f6040"), "to": 1.1, "above": ("#cdbf9f", "#c6b795", "#d3c6a8"), "beam": "#5a3c26",
                "floor": ("#8a6440", "#94704a", "#7c5836"), "glass": ("#8a4a1c", "#f0b45a", "#e59a3c", "#f7c97c", "#d98a34")},
    "stone": {"foot": ("#8a857b", "#918c82", "#827d74"), "boards": ("#6b4028", "#744830", "#623a24"), "to": 1.35, "above": ("#c9bfa9", "#c2b7a0", "#d0c7b3"), "beam": "#4f3018",
              "floor": ("#7b766d", "#847f75", "#8b867c", "#a39a88"), "glass": ("#7a2230", "#e8a648", "#d8c080", "#3f6f95", "#e8a648", "#a8362e")},
}


class Home:
    def __init__(self, h):
        self.h, self.look = h, LOOKS[h["style"]]
        self.w, self.d, self.high = h["size"][0] / 2, h["size"][1] / 2, h["height"]
        self.ridge = self.high + (1.35 if h["style"] == "timber" else 0.0)
        self.parts, self.marks, self.lamps = {}, [], []

    def part(self, name):
        return self.parts.setdefault(name, Part(name))

    def walls(self):
        """(part, how long, where, turned how far, where along it the world's x or z is) of each, as in build_halls.py."""
        w, d = self.w, self.d
        return {"north": (self.part("wall_north"), 2 * w, (-w, 0, -d), 0, lambda v: v + w), "south": (self.part("wall_south"), 2 * w, (w, 0, d), 180, lambda v: w - v),
                "west": (self.part("wall_west"), 2 * d, (-w, 0, d), 90, lambda v: d - v), "east": (self.part("wall_east"), 2 * d, (w, 0, -d), -90, lambda v: v + d)}

    def skin(self, p, length, holes, high=None):
        """A wall's face: a footing, boards to the elbow, a rail, and plaster between timbers."""
        k, high = self.look, high or self.high
        y = 0.0
        if k["foot"]:
            p.courses(length, [0, 0.26], 0.6, k["foot"], holes, 0.09, 0.03)
            y = 0.26
        p.courses(length, [y, k["to"]], 0.24, k["boards"], holes, 0.035, 0.012, stagger=False)
        p.courses(length, [k["to"], high], 1.6, k["above"], holes, 0.012, 0.004, stagger=False)

        def rail(y0, tall, out, c):
            cuts = [(0, length)]
            for a, b, lo, hi in holes:
                if lo < y0 + tall and hi > y0:
                    cuts = [s for x0, x1 in cuts for s in ((x0, min(x1, a - 0.12)), (max(x0, b + 0.12), x1)) if s[1] - s[0] > 0.02]
            for x0, x1 in cuts:
                p.box((x0, y0, 0), (x1, y0 + tall, out), c, 0.012)
        rail(k["to"], 0.07, 0.055, k["beam"])
        rail(0.0, 0.12, 0.1 if k["foot"] is None else 0.11, k["beam"] if k["foot"] is None else k["foot"][0])
        rail(high - 0.16, 0.16, 0.1, k["beam"])
        n = max(1, round(length / 2.6))
        for i in range(n + 1):  # posts
            x = min(max(length * i / n, 0.08), length - 0.08)
            if not any(a - 0.16 < x < b + 0.16 for a, b, _lo, _hi in holes):
                p.box((x - 0.07, k["to"], 0), (x + 0.07, high, 0.05), k["beam"], 0.012)

    def room(self):
        h, k, w, d, high = self.h, self.look, self.w, self.d, self.high
        f = self.part("floor")
        if h["style"] == "stone":
            f.lay(-w, w, -3.0, d, 1.0, 1.0, k["floor"], 0.02, stagger=0.5)
            f.lay(-w, w, -d, -3.0, 0.34, 2.6, LOOKS["plaster"]["floor"], 0.014, stagger=1)
        else:
            f.lay(-w, w, -d, d, 0.32, 2.6, k["floor"], 0.014, stagger=1)
        wall, at, half, deep = h["hearth"]
        for side, (p, length, where, turn, along) in self.walls().items():
            p.push(where, (0, turn, 0))
            holes = [(along(a) - b, along(a) + b, lo, hi) for s, a, b, lo, hi in h["windows"] if s == side]
            glazed = list(holes)
            if side == "south":
                holes.append((w - DOOR - 0.02, w + DOOR + 0.02, 0, 2.75))
            self.skin(p, length, holes)
            for a, b, lo, hi in glazed:
                p.window(a, b, lo, hi, k["beam"] if h["style"] != "stone" else "#a09a8e", k["glass"], 0.34, h["style"] == "stone", 0.2)
            if side == "south":
                p.push((w, 0, 0))
                p.doors(DOOR, 2.75, (OAK2, "#563822", "#69462a"), IRON, k["beam"] if h["style"] == "timber" else "#8f897e")
                p.pop()
            if side == wall:
                p.push((along(at), 0, 0))
                (self.stove if h["style"] == "timber" else self.chimney)(p, half, deep)
                p.pop()
            p.pop()
        self.inside()
        self.roof()
        for x, y, z, far in h["lamps"]:
            self.lamps.append(((x, y, z), tuple(c * 0.95 for c in WARM), far))
            self.hanging(x, y, z)
            self.marks.append(marker(f"Light_{len(self.marks)}", (x, y - 0.25, z)))
        for side, a, _b, lo, hi in h["windows"]:
            x, z = {"north": (a, -d + 0.7), "south": (a, d - 0.7), "west": (-w + 0.7, a), "east": (w - 0.7, a)}[side]
            self.lamps.append(((x, (lo + hi) / 2 + 0.2, z), DAY, 2.0))
        made = light(list(self.parts.values()), self.lamps, most=1.1 if w < 8 else 1.5)
        print(f"[homes] {h['id']}: " + ", ".join(f"{ob.name} {n}" for ob, n in made) + f"; {sum(n for _o, n in made)} triangles")
        return [ob for ob, _n in made] + self.marks

    def inside(self):
        """The walls within it, each side of each, and the frames of the doorways between them."""
        if not self.h["inner"]:
            return
        p, k, high = self.part("inner"), self.look, self.high
        t = INNER
        rows = {}  # those in one line are one wall, with doorways
        for x, z, hx, hz in self.h["inner"]:
            if hx > hz:
                rows.setdefault(("x", z), []).append((x - hx, x + hx))
            else:
                rows.setdefault(("z", x), []).append((z - hz, z + hz))
        for (runs, at), parts in rows.items():
            lo, hi = min(a for a, _b in parts), max(b for _a, b in parts)
            length = hi - lo
            gaps = [(g[0] - g[2], g[0] + g[2]) for g in self.h["gaps"] if g[3] == runs and abs(g[1] - at) < 0.01] if runs == "x" else []
            for turn, origin, along in (((180, (hi, 0, at - t), lambda v: hi - v), (0, (lo, 0, at + t), lambda v: v - lo)) if runs == "x" else
                                        ((90, (at + t, 0, hi), lambda v: hi - v), (-90, (at - t, 0, lo), lambda v: v - lo))):
                p.push(origin, (0, turn, 0))
                self.skin(p, length, [(*sorted((along(a), along(b))), 0, LINTEL) for a, b in gaps])
                p.pop()
            for a, b in gaps:
                beam = k["beam"]
                for x in (a, b):
                    s = 1 if x == a else -1
                    x0, x1 = sorted((x - s * 0.14, x + s * 0.02))
                    p.box((x0, 0, at - t - 0.1), (x1, LINTEL, at + t + 0.1), beam, 0.02)
                p.box((a - 0.2, LINTEL - 0.02, at - t - 0.12), (b + 0.2, LINTEL + 0.2, at + t + 0.12), beam, 0.025)
                p.quad(a, b, at - t, at + t, 0.004, mix(beam, "#000000", 0.1))

    def chimney(self, p, half, deep):
        """A breast of stone with a fire in it: in the wall's own plane, its middle at x = 0."""
        high, c = self.high, self.look["foot"]
        pale = mix(c[1], "#ffffff", 0.18)
        mouth, top = half - 0.38, 1.25
        p.push((-half, 0, 0))
        y, k = 0.0, 0
        while y < high - 0.01:
            e = min(high, y + 0.3)
            for lo, hi in ([(0, half - mouth), (half + mouth, 2 * half)] if y < top - 0.01 else [(0, 2 * half)]):
                x = lo - (0.25 if k % 2 else 0)
                while x < hi - 0.01:
                    x1 = min(hi, x + p.rng.uniform(0.42, 0.6))
                    if hi - x1 < 0.14:
                        x1 = hi
                    a = max(x, lo)
                    out = deep - (0.0 if y < 1.75 else 0.12)
                    p.box((a + 0.005, y + 0.005, 0), (x1 - 0.005, e - 0.005, out + p.rng.uniform(-0.02, 0.015)), p.rng.choice(c), 0.03, FACE * p.rng.uniform(0.9, 1.05))
                    x = x1
            y, k = e, k + 1
        p.pop()
        p.box((-half - 0.1, 1.6, 0), (half + 0.1, 1.74, deep + 0.12), self.look["beam"], 0.03)  # a shelf over it
        p.box((-mouth - 0.16, top - 0.04, deep - 0.2), (mouth + 0.16, top + 0.2, deep + 0.05), pale, 0.03)
        p.box((-mouth, 0, 0.02), (mouth, 0.1, deep + 0.04), mix(c[0], "#000000", 0.35), 0.02)
        p.face([(-mouth, 0.1, 0.1), (mouth, 0.1, 0.1), (mouth, top, 0.1), (-mouth, top, 0.1)], "#120d0b")
        for s in (-1, 1):
            q = [(s * mouth, 0.1, 0.1), (s * mouth, 0.1, deep), (s * mouth, top, deep), (s * mouth, top, 0.1)]
            p.face(q if s < 0 else q[::-1], "#1d1613")
        self.embers(p, 0, 0.1, deep * 0.52, min(0.42, mouth * 0.7))
        for x in (-mouth * 0.62, mouth * 0.62):
            p.tube([(x, 0.1, deep * 0.85, 0.018), (x, 0.42, deep * 0.9, 0.016)], IRON, 5, 1)
            p.ball((x, 0.45, deep * 0.9), 0.035, BRASS, 1)
        for i, x in enumerate((-half * 0.66, -half * 0.3, half * 0.5)):
            p.lathe([(1.74, 0.045), (1.8 + 0.04 * i, 0.07), (1.9 + 0.03 * i, 0.03)], 8, (BRASS, "#8a5a3a", "#5a6a55")[i], (x, deep * 0.7))
        self.fire(p, 0, 0.16, deep * 0.52, deep + 0.5)

    def embers(self, p, x, y, z, r):
        p.lathe([(y, r), (y + 0.06, r * 0.8), (y + 0.09, 0.02)], 12, "#2a211c", (x, z), rough=0.12)
        for _ in range(12):
            a, q = p.rng.uniform(0, math.tau), r * math.sqrt(p.rng.random()) * 0.8
            p.rock((x + math.cos(a) * q, y + 0.09 - q * 0.05, z + math.sin(a) * q * 0.7), (0.05, 0.03, 0.045), p.rng.choice((EMBER, "#ffa040", "#c23a14")), 8, shade=GLOW)
        for i, s in enumerate((-1, 1, -1)):
            p.tube([(x - s * r * 0.8, y + 0.06 + 0.06 * i, z + 0.06 * (i - 1), 0.05), (x + s * r * 0.8, y + 0.1 + 0.06 * i, z - 0.05 * (i - 1), 0.045)], mix(OAK3, "#15100d", 0.3 + 0.2 * i), 6, 1, rough=0.1)

    def fire(self, p, x, y, z, out):
        """The flames the game adds, and the light of them, `out` metres from the wall."""
        q = p.moves[-1]
        from mathutils import Vector
        self.marks.append(marker("Flame_hearth", tuple(q @ Vector((x, y, z)))))
        at = tuple(q @ Vector((x, 0.9, out)))
        self.marks.append(marker("Light_fire", at))
        self.lamps.append((at, (1.35, 0.72, 0.3), 3.4))

    def stove(self, p, half, deep):
        """An iron stove on a slab, its pipe up through the roof."""
        p.box((-half, 0, 0), (half, 0.08, deep), "#77716a", 0.02)
        for x in (-0.34, 0.34):
            for z in (0.3, 0.85):
                p.box((x - 0.04, 0.08, z - 0.04), (x + 0.04, 0.24, z + 0.04), IRON)
        p.box((-0.42, 0.22, 0.2), (0.42, 0.88, 0.95), IRON, 0.04)
        p.box((-0.47, 0.88, 0.16), (0.47, 0.95, 1.0), IRON2, 0.02)
        p.box((-0.26, 0.34, 0.93), (0.26, 0.76, 0.975), "#2c2c31", 0.02)
        for i in range(4):
            p.box((-0.2, 0.4 + 0.085 * i, 0.974), (0.2, 0.445 + 0.085 * i, 0.98), "#ff9a3c", 0, GLOW)
        p.ball((0.22, 0.56, 0.99), 0.022, BRASS, 1)
        p.lathe([(0.95, 0.11), (1.0, 0.09), (self.ridge, 0.09)], 10, IRON, (0, 0.42))
        for y in (1.7, 2.5):
            p.lathe([(y, 0.1), (y + 0.04, 0.1)], 10, IRON2, (0, 0.42), cap=False)
        p.lathe([(0.95, 0.1), (1.0, 0.13), (1.1, 0.11), (1.13, 0.05)], 10, "#8f6f34", (0.24, 0.72))
        p.tube([(0.35, 1.03, 0.72, 0.018), (0.43, 1.08, 0.74, 0.013), (0.45, 1.13, 0.75, 0.012)], "#8f6f34", 5, 2)
        from mathutils import Vector
        at = tuple(p.moves[-1] @ Vector((0, 0.7, deep + 0.45)))
        self.marks.append(marker("Light_fire", at))
        self.lamps.append((at, (1.3, 0.66, 0.26), 2.0))

    def hanging(self, x, y, z):
        """A lamp on a chain."""
        p, top = self.part("things"), self.ridge if self.h["style"] == "timber" and abs(x) < 0.3 else self.high
        if self.h["style"] == "stone":
            p.wheel(x, y, z, 0.55, top, 6, BRASS)
            return
        p.tube([(x, y + 0.24, z, 0.012), (x, top, z, 0.012)], IRON, 4, 1)
        p.lathe([(y + 0.16, 0.13), (y + 0.18, 0.13), (y + 0.25, 0.03)], 6, IRON, (x, z))
        p.lathe([(y - 0.08, 0.09), (y + 0.16, 0.11)], 6, "#ffdf9a", (x, z), shade=GLOW)
        p.lathe([(y - 0.12, 0.04), (y - 0.1, 0.115), (y - 0.08, 0.115)], 6, IRON, (x, z))
        for i in range(6):
            a = math.tau * i / 6
            p.tube([(x + math.cos(a) * 0.095, y - 0.08, z + math.sin(a) * 0.095, 0.008), (x + math.cos(a) * 0.116, y + 0.16, z + math.sin(a) * 0.116, 0.008)], IRON, 4, 1)

    def roof(self):
        p, w, d, high, k = self.part("roof"), self.w, self.d, self.high, self.look
        if self.h["style"] != "timber":
            joists(p, -w, w, -d, d, high, round(2 * d / 1.5)) if self.h["style"] == "stone" else self.beams(p)
            return
        rise = self.ridge - high
        for s in (-1, 1):  # boards on rafters, under the tiles
            n = 5
            for i in range(n):
                a, b = i / n, (i + 1) / n
                q = [(s * w * (1 - a), high + rise * a, -d), (s * w * (1 - a), high + rise * a, d), (s * w * (1 - b), high + rise * b - 0.01, d), (s * w * (1 - b), high + rise * b - 0.01, -d)]
                p.face(q if s > 0 else q[::-1], p.rng.choice((OAK2, "#553823", "#644329")))
            for i in range(9):
                z = -d + 0.2 + (2 * d - 0.4) * i / 8
                p.hull([(s * w, high - 0.08, z + e) for e in (-0.06, 0.06)] + [(s * w, high + 0.08, z + e) for e in (-0.06, 0.06)]
                       + [(s * 0.04, self.ridge - 0.16, z + e) for e in (-0.06, 0.06)] + [(s * 0.04, self.ridge, z + e) for e in (-0.06, 0.06)], OAK3)
        for s in (-1, 1):
            q = [(-w, high, s * d), (w, high, s * d), (0, self.ridge, s * d)]
            p.face(q if s < 0 else q[::-1], k["above"][0])
        p.box((-0.1, self.ridge - 0.24, -d), (0.1, self.ridge - 0.04, d), OAK3, 0.02)
        for z in (-2.4, 2.4):
            p.box((-w, high - 0.02, z - 0.1), (w, high + 0.2, z + 0.1), OAK2, 0.03)
            p.box((-0.08, high + 0.2, z - 0.08), (0.08, self.ridge - 0.2, z + 0.08), OAK2, 0.02)

    def beams(self, p):
        w, d, high, beam = self.w, self.d, self.high, self.look["beam"]
        n = round(2 * d / 0.5)
        for i in range(n):
            z0, z1 = -d + 2 * d * i / n, -d + 2 * d * (i + 1) / n
            p.quad(-w, w, z0 + 0.006, z1 - 0.006, high, p.rng.choice(("#8a6a46", "#94734d", "#7f6040")), up=False)
        for i in range(8):
            z = -d + 2 * d * (i + 0.5) / 8
            p.box((-w, high - 0.2, z - 0.09), (w, high, z + 0.09), beam, 0.025)
        for x in (-w * 0.45, w * 0.45):
            p.box((x - 0.12, high - 0.34, -d), (x + 0.12, high - 0.16, d), beam, 0.03)


def furniture():
    made = []
    for q, p in build_furniture(rows()):
        ob, count = p.bake(rays=24, reach=0.6, dark=0.45)
        xs = [v.co for v in ob.data.vertices]  # (Blender's axes: y is the game's -z)
        hx, hz = max(abs(v.x) for v in xs), max(abs(v.y) for v in xs)
        ax, az = (q["shape"] * 2)[:2]
        high = max(v.z for v in xs)
        loose = []
        if hx > ax + 0.03 or (q["place"] != "wall" and hz > az + 0.03):
            loose.append(f"LARGER than its {ax} x {az}")
        if min(v.z for v in xs) < -0.02:
            loose.append("UNDER the floor")
        if "hang" in q and (high > q["hang"][1] + 0.03 or high < q["hang"][1] - 0.12):
            loose.append(f"TALL {high:.2f}, not {q['hang'][1]}")
        print(f"[homes] {q['id']}: {count} triangles, {hx:.2f} x {hz:.2f}, {high:.2f} high {' '.join(loose)}")
        made.append(ob)
    print(f"[homes] furniture: {sum(len(ob.data.polygons) for ob in made)} triangles in {len(made)} pieces")
    return made


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    OUT.mkdir(parents=True, exist_ok=True)
    for name in args or [*(h["id"] for h in HOMES), "furniture"]:
        clear()
        made = furniture() if name == "furniture" else Home(next(h for h in HOMES if h["id"] == name)).room()
        write(OUT / f"{name}.glb", made)
        print(f"[homes] wrote {name}: {(OUT / f'{name}.glb').stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
