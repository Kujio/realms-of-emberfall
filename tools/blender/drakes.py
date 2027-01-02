"""The three drakes of tools/blender/build_beasts.py (Phase 70), each after its element: basalt low and wingless under a
back of stone columns, cinder lean and quick with its wings folded, storm long and light and never off the wing."""
import math

from mathutils import Vector
from workshop import BONE_WHITE, Creature, hexa, mix


def leg(c, end, up, joints, radii, foot, claw, toes=4):
    """A four-legged beast's leg through `joints` (hip, knee, and a hock for a hind leg, then the ankle), mirrored."""
    names = [f"{end}UpLeg", f"{end}Leg"] + ([f"{end}Hock"] if len(joints) == 4 else []) + [f"{end}Foot"]
    above = up
    for n, at in zip(names, joints):
        toe = (at[0] + 0.01, 0.02, at[2] + foot) if n.endswith("Foot") else None
        c.pair(n, above, at, toe)
        above = n
    pts = [Vector(j) for j in joints]
    row = [(pts[0].x * 0.6, pts[0].y + 0.03, pts[0].z, radii[0])]
    for i, p in enumerate(pts):
        row.append((*p, radii[i + 1]))
        if i < len(pts) - 1:
            q = p.lerp(pts[i + 1], 0.45)
            row.append((q.x + 0.01, q.y, q.z, radii[i + 1] * 0.62 + radii[i + 2] * 0.5))
    c.tube([(x, y, z, r, r * 1.1) for x, y, z, r in row], [up] + ["Left" + n for n in names], True, 11)
    a = pts[-1]
    c.tube([(a.x, a.y * 0.8, a.z - foot * 0.3, foot * 0.4, a.y * 0.55), (a.x + 0.005, a.y * 0.62, a.z + foot * 0.35, foot * 0.52, a.y * 0.5),
            (a.x + 0.01, a.y * 0.4, a.z + foot * 0.95, foot * 0.55, a.y * 0.33)], [f"Left{end}Foot"], True, 10)
    for i in range(toes):
        k = i - (toes - 1) / 2
        x, z = a.x + 0.01 + k * foot * 0.27, a.z + foot * (1.0 - 0.06 * abs(k))
        c.spike([(x, a.y * 0.5, z - foot * 0.12), (x + k * 0.006, a.y * 0.55, z + foot * 0.25), (x + k * 0.01, 0.004, z + foot * 0.5)], foot * 0.13, claw, f"Left{end}Foot", True)


def head(c, at, long, wide, tall, eye, teeth=6, horn=BONE_WHITE, gape=0.0):
    """Skull, snout and jaw from the point `at` (the back of the skull) forward, with teeth and a pair of eyes. `gape`
    hangs the jaw lower (of `tall`), so that its lips do not melt into the snout's."""
    x, y, z = at
    c.tube([(0, y, z - 0.04 * long, wide * 0.72, tall * 0.9), (0, y + tall * 0.18, z + 0.2 * long, wide, tall), (0, y + tall * 0.1, z + 0.45 * long, wide * 0.78, tall * 0.72),
            (0, y - tall * 0.05, z + 0.75 * long, wide * 0.5, tall * 0.5), (0, y - tall * 0.08, z + 0.95 * long, wide * 0.4, tall * 0.4), (0, y - tall * 0.12, z + long, wide * 0.2, tall * 0.2)], ["Head"], sides=14)
    j = y - tall * (0.85 + gape)
    c.tube([(0, j + tall * 0.12, z + 0.08 * long, wide * 0.72, tall * 0.34), (0, j, z + 0.35 * long, wide * 0.72, tall * 0.3), (0, j, z + 0.7 * long, wide * 0.42, tall * 0.24),
            (0, j + tall * 0.05, z + 0.93 * long, wide * 0.26, tall * 0.16)], ["Jaw"], sides=12)
    c.ball((wide * 0.62, y + tall * 0.82, z + 0.32 * long), (wide * 0.3, tall * 0.22, long * 0.13), ["Head"], True, (10, 0, -14))
    c.eye((wide * 0.72, y + tall * 0.42, z + 0.37 * long), tall * 0.24, eye, out=(1, 0.2, 0.6), slit=True)
    for i in range(teeth):
        k = i / max(1, teeth - 1)
        zz, xx = z + (0.45 + 0.5 * k) * long, wide * (0.66 - 0.36 * k)
        c.spike([(xx, y - tall * 0.3, zz), (xx + 0.003, y - tall * 0.62, zz), (xx, y - tall * (0.86 if i % 2 else 0.98), zz)], wide * 0.085, horn, "Head", True, sides=4)
        if i < teeth - 1:
            c.spike([(xx * 0.86, j + tall * 0.12, zz + 0.04 * long), (xx * 0.88, j + tall * 0.6, zz + 0.04 * long)], wide * 0.07, horn, "Jaw", True, sides=4)
    c.bead((wide * 0.2, y + tall * 0.2, z + 0.95 * long), wide * 0.1, "#1c1512", "Head", True)


def spine_bones(c, hips, spine, chest, neck, neck1, skull, snout, tail, tail_end):
    c.bone("Hips", "", hips)
    c.bone("Spine", "Hips", spine)
    c.bone("Chest", "Spine", chest)
    c.bone("Neck", "Chest", neck)
    c.bone("Neck1", "Neck", neck1)
    c.bone("Head", "Neck1", skull, snout)
    c.bone("Jaw", "Head", (0, skull[1] - 0.05, skull[2] + 0.05), (0, snout[1] - 0.08, snout[2] - 0.03))
    up = "Hips"
    for n, at in zip(("Tail", "Tail1", "Tail2", "TailTip"), tail):
        c.bone(n, up, at, tail_end if n == "TailTip" else None)
        up = n


NECKS, TAILS = ["Neck", "Neck1", "Head"], ["Hips", "Tail", "Tail1", "Tail2", "TailTip"]


def basalt_drake():
    """A quarry on four legs: six-sided columns stand along its back, molten light between them, and a hammer for a tail."""
    c = Creature("basalt_drake", 81)
    spine_bones(c, (0, 0.62, -0.45), (0, 0.67, -0.05), (0, 0.66, 0.35), (0, 0.68, 0.66), (0, 0.72, 0.84), (0, 0.74, 1.0), (0, 0.7, 1.5),
                ((0, 0.58, -0.78), (0, 0.48, -1.08), (0, 0.4, -1.38), (0, 0.36, -1.66)), (0, 0.36, -1.98))
    leg(c, "Front", "Chest", [(0.29, 0.6, 0.42), (0.41, 0.36, 0.36), (0.42, 0.1, 0.44)], (0.17, 0.165, 0.115, 0.1), 0.19, "#1c1a1c")
    leg(c, "Hind", "Hips", [(0.27, 0.58, -0.45), (0.38, 0.36, -0.32), (0.38, 0.1, -0.46)], (0.18, 0.18, 0.12, 0.1), 0.19, "#1c1a1c")
    c.tube([(0, 0.58, -0.8, 0.17, 0.15), (0, 0.61, -0.5, 0.29, 0.24), (0, 0.62, -0.1, 0.36, 0.29), (0, 0.62, 0.28, 0.37, 0.29), (0, 0.65, 0.55, 0.27, 0.235), (0, 0.7, 0.78, 0.185, 0.18), (0, 0.74, 1.0, 0.155, 0.145)],
           ["Hips", "Spine", "Chest"] + NECKS + ["Tail"], sides=18)
    c.tube([(0, 0.6, -0.65, 0.21, 0.18), (0, 0.49, -1.06, 0.14, 0.125), (0, 0.4, -1.38, 0.1, 0.095), (0, 0.36, -1.7, 0.085, 0.08), (0, 0.36, -1.82, 0.07, 0.07)], TAILS, sides=12)
    head(c, (0, 0.75, 1.0), 0.5, 0.185, 0.12, "#ff9a2e", 5)
    dark, stone, top, hot, hotter = hexa("#2c2b30"), hexa("#55535a"), hexa("#8b8890"), hexa("#ff6a1a"), hexa("#ffc04a")

    def column(x, z, r, tall, bone, lean=0.0, base=None):
        """One column, cut off square, a hot seam round its foot."""
        y0 = base if base is not None else 0.62 + 0.29 * math.sqrt(max(0.05, 1 - (x / 0.39) ** 2)) - 0.09
        way = Vector((x * 1.1, 1.0, lean)).normalized()
        a = Vector((x, y0, z))
        b = a + way * (tall + 0.09)
        c.rod(a, b, r, lambda p, n: top if n.dot(way) > 0.8 else mix(stone, dark, 0.5 + 0.5 * math.sin(math.atan2(n.x, n.z) * 3)), bone, sides=6)
        c.rod(a, a + way * 0.082, r * 1.13, lambda p, n: mix(hot, hotter, 0.5 + 0.5 * math.sin(p.z * 40 + p.x * 31)), bone, sides=6)
    for i in range(10):
        z = 0.62 - i * 0.135
        hump = math.sin(min(1.0, (i + 1.2) / 10.5) * math.pi)
        bone = "Chest" if z > 0.2 else ("Spine" if z > -0.25 else "Hips")
        for k, x in enumerate((0.0, 0.135, -0.135, 0.25, -0.25)):
            if abs(x) > 0.2 and hump < 0.45:
                continue
            tall = (0.05 + 0.27 * hump) * (1.0, 0.72, 0.8, 0.42, 0.36)[k] * c.rng.uniform(0.75, 1.2)
            column(x, z + (0.067 if k in (1, 2) else 0) + c.rng.uniform(-0.01, 0.01), 0.074, tall, bone, -0.22)
    for i, (z, y0, bone) in enumerate(((-0.86, 0.66, "Tail"), (-1.02, 0.59, "Tail"), (-1.18, 0.53, "Tail1"), (-1.33, 0.47, "Tail1"), (-1.48, 0.43, "Tail2"))):
        column(0, z, 0.055 - 0.004 * i, 0.09 - 0.01 * i, bone, -0.4, y0)
    for i, (z, y0, bone) in enumerate(((0.76, 0.83, "Neck"), (0.9, 0.86, "Neck1"))):
        column(0, z, 0.055, 0.08, bone, -0.3, y0)
    slab = lambda p, n: mix(mix(stone, top, max(0, n.y)), dark, max(0, -n.y))  # noqa: E731
    # The hammer: blocks fused about the tail's end.
    for at, size in (((0, 0.37, -1.86), (0.15, 0.13, 0.15)), ((0.12, 0.38, -1.83), (0.1, 0.09, 0.1)), ((-0.12, 0.37, -1.88), (0.1, 0.1, 0.09)), ((0.02, 0.46, -1.9), (0.09, 0.08, 0.09))):
        c.rock(at, size, slab, "TailTip", points=16, square=0.7)
    # Brow plates, and a cut-off horn at each temple.
    c.rock((0, 0.875, 1.14), (0.13, 0.05, 0.15), slab, "Head", points=16, square=0.6)
    c.rock((0, 0.805, 1.37), (0.075, 0.045, 0.075), slab, "Head", points=14, square=0.6)
    for x, y0, z, r in ((0.13, 0.86, 1.04, 0.045), (0.175, 0.78, 1.0, 0.038)):
        c.rod((x, y0, z), (x * 1.75, y0 + 0.07, z - 0.15), r, slab, "Head", True, 6, r * 0.75)
    for x, y0, z, bone in ((0.36, 0.68, 0.42, "LeftFrontUpLeg"), (0.42, 0.5, 0.38, "LeftFrontUpLeg"), (0.35, 0.66, -0.42, "LeftHindUpLeg"), (0.41, 0.47, -0.36, "LeftHindUpLeg")):
        c.rock((x, y0, z), (0.075, 0.11, 0.12), slab, bone, True, points=14, square=0.6)
    hide, belly = hexa("#49464c"), hexa("#7a5a48")

    def paint(p, n):
        if p.z > 1.08 and 0.64 < p.y < 0.7 and abs(n.y) > 0.6 and abs(p.x) < 0.14:
            return hexa("#ff8a2a")  # (its mouth is a forge)
        crack = abs(math.sin(p.x * 13 + 2.0 * math.sin(p.z * 9)) * math.cos(p.z * 8 + p.y * 9)) < 0.02
        if crack and n.y > -0.4 and p.y > 0.2:
            return hot
        if n.y < -0.5 and p.y < 0.62:
            return belly
        return mix(hide, dark, 0.65 if p.y < 0.2 else max(0.0, -n.y) * 0.8 + 0.2 * math.sin(p.z * 21) ** 2)
    return c, paint, dict(triangles=3300, voxel=0.022, relax=3)


def folded_wing(c, shoulder, elbow, wrist, tips, bone_colour, web, r):
    """A wing laid along the back: an arm up and back to the elbow, forward to the wrist, and long fingers trailing."""
    c.pair("Wing", "Chest", shoulder)
    c.pair("WingElbow", "Wing", elbow)
    c.pair("WingTip", "WingElbow", wrist, tips[0])
    s, e, w = map(Vector, (shoulder, elbow, wrist))
    c.spike([s, s.lerp(e, 0.5), e, e + (e - s) * 0.08], r * 1.5, bone_colour, "LeftWing", True, 6)
    c.spike([e, e.lerp(w, 0.5), w, w + (w - e) * 0.12], r * 1.15, bone_colour, "LeftWingElbow", True, 6)
    c.spike([w, w + Vector((0.01, 0.05, 0.04)), w + Vector((0.01, 0.07, 0.1))], r * 0.9, BONE_WHITE, "LeftWingTip", True)
    pts = [Vector(t) for t in tips]
    for t in pts:
        c.spike([w, w.lerp(t, 0.5) + Vector((0.012, 0.012, 0)), t], r * 0.7, bone_colour, "LeftWingTip", True, 5)
    for a, b in zip(pts, pts[1:]):
        rows = []
        for k in (0.04, 0.4, 0.75, 1.0):
            p, q = w.lerp(a, k), w.lerp(b, k)
            sag = Vector((-0.012 * k, 0, 0))
            m = p.lerp(q, 0.5) + sag
            if k == 1.0:
                m = m.lerp(w, 0.13)
            rows.append([p, m, q])
        c.sheet(rows, web, "LeftWingTip", True, 0.005)


def cinder_drake():
    """Lean as a hound, black over a fire that shows at throat and belly; its mane smoulders and its wings lie folded."""
    c = Creature("cinder_drake", 82)
    spine_bones(c, (0, 0.86, -0.42), (0, 0.9, -0.08), (0, 0.9, 0.28), (0, 1.0, 0.5), (0, 1.2, 0.66), (0, 1.38, 0.8), (0, 1.3, 1.24),
                ((0, 0.84, -0.68), (0, 0.76, -1.0), (0, 0.66, -1.34), (0, 0.6, -1.68)), (0, 0.6, -2.08))
    leg(c, "Front", "Chest", [(0.17, 0.82, 0.32), (0.22, 0.48, 0.2), (0.22, 0.09, 0.32)], (0.12, 0.105, 0.06, 0.05), 0.13, "#1b1412")
    leg(c, "Hind", "Hips", [(0.17, 0.82, -0.42), (0.23, 0.52, -0.24), (0.225, 0.32, -0.54), (0.225, 0.08, -0.44)], (0.13, 0.135, 0.075, 0.05, 0.048), 0.13, "#1b1412")
    c.tube([(0, 0.85, -0.7, 0.1, 0.1), (0, 0.86, -0.45, 0.16, 0.165), (0, 0.88, -0.12, 0.15, 0.17), (0, 0.87, 0.18, 0.19, 0.22), (0, 0.92, 0.4, 0.155, 0.185), (0, 1.05, 0.55, 0.105, 0.12), (0, 1.22, 0.68, 0.085, 0.095),
            (0, 1.38, 0.81, 0.085, 0.085)], ["Hips", "Spine", "Chest"] + NECKS + ["Tail"], sides=16)
    c.tube([(0, 0.85, -0.58, 0.12, 0.12), (0, 0.76, -1.0, 0.078, 0.078), (0, 0.66, -1.34, 0.052, 0.052), (0, 0.6, -1.7, 0.03, 0.03), (0, 0.6, -2.02, 0.012, 0.012)], TAILS, sides=10)
    head(c, (0, 1.4, 0.8), 0.45, 0.112, 0.088, "#ffe04a", 6)
    black, ember, gold = "#241c1f", "#ff5a1c", "#ffc247"
    for x, y0, z, d, r in ((0.06, 1.47, 0.86, (0.06, 0.13, -0.34), 0.034), (0.095, 1.42, 0.86, (0.11, 0.05, -0.26), 0.026), (0.1, 1.35, 0.9, (0.1, -0.03, -0.17), 0.02)):
        a = Vector((x, y0, z))
        v = Vector(d)
        c.spike([a, a + v * 0.5 + Vector((0.01, -0.02, 0)), a + v + Vector((0, 0.05, 0))], r, black, "Head", True, 6, tip=ember)
    # A mane of flame-shaped blades down neck and back, dying out along the tail.
    line = [(1.46, 0.82, "Head"), (1.4, 0.74, "Neck1"), (1.33, 0.67, "Neck1"), (1.25, 0.61, "Neck1"), (1.18, 0.55, "Neck"), (1.12, 0.48, "Neck"), (1.09, 0.38, "Chest"), (1.08, 0.27, "Chest"), (1.08, 0.15, "Chest"),
            (1.05, 0.03, "Spine"), (1.03, -0.1, "Spine"), (1.02, -0.23, "Spine"), (1.01, -0.36, "Hips"), (1.0, -0.49, "Hips"), (0.95, -0.62, "Hips"), (0.9, -0.76, "Tail"), (0.86, -0.9, "Tail"), (0.81, -1.04, "Tail1"),
            (0.76, -1.18, "Tail1"), (0.71, -1.32, "Tail1"), (0.68, -1.46, "Tail2"), (0.65, -1.6, "Tail2")]
    for i, (y0, z, bone) in enumerate(line):
        tall = (0.2 if i < 8 else 0.2 - 0.008 * (i - 7)) * c.rng.uniform(0.8, 1.15)
        for x in ((0.0, 0.03, -0.03) if i < 8 else (0.0,)):
            c.blade((x, y0 - 0.03, z), (x * 2.6, y0 + tall * (0.8 if x else 1.0), z - tall * 0.8), 0.062, ember, bone, lift=(1, 0, 0), tip_colour=gold, thick=0.012, blunt=0.08, bend=0.0)
    for i in range(7):  # the tail ends in a brand
        t = math.tau * i / 7
        c.blade((0, 0.6, -1.98), (0.09 * math.sin(t), 0.62 + 0.09 * math.cos(t), -2.26 - 0.05 * (i % 2)), 0.05, ember, "TailTip", lift=(math.cos(t), -math.sin(t), 0), tip_colour=gold, thick=0.01, blunt=0.08)
    web = lambda p, n: mix(hexa("#7e2318"), hexa("#e0561f"), (-p.z - 0.1) * 0.9 + 0.12 * math.sin(p.y * 40))  # noqa: E731
    folded_wing(c, (0.13, 1.0, 0.26), (0.25, 1.24, -0.12), (0.24, 1.32, 0.26), [(0.27, 1.12, -0.95), (0.29, 0.98, -0.82), (0.28, 0.86, -0.62), (0.24, 0.82, -0.32)], black, web, 0.027)
    hide, soot, fire, light = hexa("#3a2c2e"), hexa("#1f191b"), hexa(ember), hexa(gold)

    def paint(p, n):
        if p.z > 0.88 and 1.3 < p.y < 1.37 and abs(n.y) > 0.6 and abs(p.x) < 0.09:
            return light
        under = n.y < -0.35 and abs(p.x) < 0.13 and p.y > 0.6 and p.z < 0.5 or (n.z > 0.35 and 0.75 < p.y < 1.33 and 0.3 < p.z < 0.8 and abs(p.x) < 0.085)
        if under and p.z > -0.75:  # belly scutes, light between them
            return mix(fire, light, 0.5 + 0.5 * math.sin(p.z * 60 + p.y * 30))
        crack = abs(math.sin(p.x * 19 + 2.1 * math.sin(p.y * 13)) * math.cos(p.y * 12 + p.z * 11)) < 0.016
        if crack and p.y > 0.15:
            return fire
        return mix(hide, soot, 0.75 if p.y < 0.45 or n.y < -0.3 else 0.25 + 0.4 * math.sin(p.z * 26) ** 2)
    return c, paint, dict(triangles=3000, voxel=0.0165, relax=3)


def storm_drake():
    """All neck, tail and wing: pale as a thunderhead beneath, night above, with antlers that spit and a sail for a rudder."""
    c = Creature("storm_drake", 83)
    c.bone("Hips", "", (0, 1.2, -0.2))
    c.bone("Spine", "Hips", (0, 1.23, 0.0))
    c.bone("Chest", "Spine", (0, 1.27, 0.2))
    c.bone("Neck", "Chest", (0, 1.36, 0.42))
    c.bone("Neck1", "Neck", (0, 1.52, 0.6))
    c.bone("Head", "Neck1", (0, 1.62, 0.78), (0, 1.55, 1.18))
    c.bone("Jaw", "Head", (0, 1.58, 0.82), (0, 1.49, 1.14))
    up = "Hips"
    for n, at in (("Tail", (0, 1.13, -0.45)), ("Tail1", (0, 1.0, -0.78)), ("Tail2", (0, 0.86, -1.12)), ("Tail3", (0, 0.76, -1.46)), ("TailTip", (0, 0.74, -1.8))):
        c.bone(n, up, at, (0, 0.8, -2.2) if n == "TailTip" else None)
        up = n
    c.tube([(0, 1.12, -0.5, 0.085, 0.085), (0, 1.17, -0.25, 0.125, 0.125), (0, 1.22, 0.0, 0.15, 0.155), (0, 1.27, 0.22, 0.17, 0.175), (0, 1.34, 0.4, 0.115, 0.12), (0, 1.47, 0.55, 0.075, 0.08), (0, 1.58, 0.68, 0.066, 0.07),
            (0, 1.63, 0.8, 0.07, 0.07)], ["Hips", "Spine", "Chest"] + NECKS + ["Tail"], sides=16)
    c.tube([(0, 1.14, -0.4, 0.1, 0.1), (0, 1.0, -0.78, 0.068, 0.07), (0, 0.86, -1.12, 0.048, 0.05), (0, 0.76, -1.46, 0.033, 0.035), (0, 0.74, -1.8, 0.02, 0.022), (0, 0.8, -2.16, 0.008, 0.008)],
           ["Hips", "Tail", "Tail1", "Tail2", "Tail3", "TailTip"], sides=10)
    head(c, (0, 1.64, 0.79), 0.42, 0.09, 0.072, "#eaffff", 6)
    for n, above, at, toe in (("HindUpLeg", "Hips", (0.1, 1.12, -0.24), None), ("HindLeg", "HindUpLeg", (0.15, 0.9, -0.12), None), ("HindFoot", "HindLeg", (0.15, 0.68, -0.3), (0.15, 0.6, -0.2))):
        c.pair(n, above, at, toe)
    c.tube([(0.06, 1.14, -0.24, 0.075, 0.08), (0.105, 1.08, -0.22, 0.078, 0.085), (0.15, 0.9, -0.12, 0.048, 0.05), (0.152, 0.78, -0.21, 0.034, 0.036), (0.15, 0.68, -0.3, 0.026, 0.028)],
           ["Hips", "LeftHindUpLeg", "LeftHindLeg", "LeftHindFoot"], True, 10)
    c.ball((0.15, 0.66, -0.29), (0.034, 0.028, 0.045), ["LeftHindFoot"], True)
    for x, dz, s in ((-0.03, 0.05, 1), (0.0, 0.06, 1), (0.03, 0.05, 1), (0.0, -0.05, -1)):
        a = Vector((0.15 + x, 0.655, -0.29 + dz * 0.5))
        c.spike([a, a + Vector((x * 0.5, -0.01, dz)), a + Vector((x * 0.7, -0.075, dz * 1.5 + 0.01 * s))], 0.016, "#20263c", "LeftHindFoot", True, tip="#dfeaff")
    night, storm, pale, spark = hexa("#475470"), hexa("#6d8099"), hexa("#c3d2e6"), hexa("#eaffff")
    # Wings spread wide: three long fingers and the webs between them.
    s, e, w = Vector((0.11, 1.36, 0.18)), Vector((0.52, 1.5, 0.12)), Vector((0.98, 1.5, 0.3))
    c.pair("Wing", "Chest", tuple(s))
    c.pair("WingElbow", "Wing", tuple(e))
    c.pair("WingTip", "WingElbow", tuple(w), (1.75, 1.42, 0.05))
    c.tube([(*s, 0.055, 0.06), (*s.lerp(e, 0.5), 0.042, 0.046), (*e, 0.033, 0.034), (*e.lerp(w, 0.5), 0.028, 0.028), (*w, 0.024, 0.024)], ["Chest", "LeftWing", "LeftWingElbow", "LeftWingTip"], True, 8)
    c.spike([w, w + Vector((0.03, 0.03, 0.08)), w + Vector((0.02, 0.0, 0.16))], 0.02, "#dfeaff", "LeftWingTip", True)
    tips = [Vector(t) for t in ((1.82, 1.42, 0.0), (1.62, 1.4, -0.42), (1.22, 1.4, -0.66))]

    def web(p, n):
        far = (Vector((abs(p.x), p.y, p.z)) - s).length
        vein = abs(math.sin(far * 21 + 3 * math.sin(p.z * 9))) < 0.14
        return spark if vein else mix(hexa("#a4b6c9"), night, (far - 0.35) * 0.75)
    for t in tips:
        c.spike([w, w.lerp(t, 0.5) + Vector((0, 0.035, 0)), t], 0.017, "#475470", "LeftWingTip", True, 5)
    inner = [Vector((0.6, 1.36, -0.56)), Vector((0.12, 1.24, -0.42))]

    def panel(root, a, root2, b, bone, cut=0.14):
        rows = []
        for k in (0.0, 0.35, 0.7, 1.0):
            p, q = root.lerp(a, k), root2.lerp(b, k)
            m = p.lerp(q, 0.5) + Vector((0, -0.02 * k, 0))
            if k == 1.0:
                m = m.lerp(root.lerp(root2, 0.5), cut)
            if k in (0.35, 0.7) and root == root2:
                p, q = p + Vector((0, 0.03, 0)), q + Vector((0, 0.03, 0))
            rows.append([p, m, q])
        if root == root2:
            rows[0] = [w, w + Vector((0.004, 0, -0.004)), w + Vector((0, 0, -0.01))]
        c.sheet(rows, web, bone, True, 0.006)
    panel(w, tips[0], w, tips[1], "LeftWingTip")
    panel(w, tips[1], w, tips[2], "LeftWingTip")
    panel(w, tips[2], e, inner[0], "LeftWingElbow")
    panel(e, inner[0], s, inner[1], "LeftWing")
    # Antlers, forked like what they draw down.
    for pts, r in (([(0.045, 1.7, 0.84), (0.09, 1.82, 0.76), (0.08, 1.94, 0.72), (0.15, 2.06, 0.62)], 0.023), ([(0.088, 1.82, 0.76), (0.15, 1.87, 0.8), (0.17, 1.96, 0.8)], 0.016), ([(0.083, 1.94, 0.72), (0.05, 2.03, 0.73), (0.06, 2.11, 0.7)], 0.013)):
        c.spike(pts, r, "#525f7c", "Head", True, 5, tip="#f4ffff")
    for i in range(3):
        c.blade((0.075, 1.63 - 0.03 * i, 0.83), (0.17 - 0.015 * i, 1.6 - 0.075 * i, 0.62 + 0.02 * i), 0.055, "#6d8099", "Head", True, lift=(0.3, 1, 0), tip_colour="#dff2ff", thick=0.008, blunt=0.1)

    def fin(p, n):
        return mix(hexa("#6d8099"), spark, 0.5 + 0.5 * math.sin(p.z * 34 + p.y * 12))
    rows = [("Neck1", 1.7, 0.68, 0.1), ("Neck1", 1.61, 0.57, 0.12), ("Neck", 1.52, 0.46, 0.13), ("Chest", 1.465, 0.33, 0.13), ("Chest", 1.45, 0.19, 0.12), ("Spine", 1.41, 0.05, 0.11), ("Hips", 1.355, -0.1, 0.1), ("Hips", 1.3, -0.24, 0.1),
            ("Tail", 1.22, -0.4, 0.09), ("Tail", 1.13, -0.58, 0.09), ("Tail1", 1.06, -0.76, 0.08), ("Tail1", 0.98, -0.94, 0.08), ("Tail2", 0.9, -1.12, 0.07), ("Tail2", 0.85, -1.3, 0.07)]
    for i, (bone, y0, z, tall) in enumerate(rows):
        c.blade((0, y0 - 0.035, z), (0, y0 + tall, z - 0.16), 0.075, "#525f7c", bone, lift=(1, 0, 0), tip_colour="#dff2ff", thick=0.01, blunt=0.1)
    for y1, z1 in ((1.12, -2.3), (0.98, -2.42), (0.8, -2.46), (0.62, -2.42), (0.48, -2.3)):
        c.spike([(0, 0.76, -1.92), (0, (0.76 + y1) / 2 + 0.01, (z1 - 1.92) / 2), (0, y1, z1)], 0.013, "#475470", "TailTip", sides=5)
    edge = [(1.12, -2.3), (1.02, -2.31), (0.98, -2.42), (0.88, -2.38), (0.8, -2.46), (0.7, -2.38), (0.62, -2.42), (0.56, -2.31), (0.48, -2.3)]
    c.sheet([[(0, 0.76 + (y1 - 0.76) * 0.1, -1.92 + (z1 + 1.92) * 0.1) for y1, z1 in edge], [(0, y1, z1) for y1, z1 in edge]], fin, "TailTip", thick=0.008)

    def paint(p, n):
        if p.z > 0.88 and 1.55 < p.y < 1.62 and abs(n.y) > 0.6 and abs(p.x) < 0.075:
            return hexa("#9fe6ff")
        if n.y < -0.3 or (n.z > 0.5 and p.y < 1.56 and p.z < 0.8):
            return mix(pale, storm, 0.12 + 0.2 * math.sin(p.z * 48) ** 2)
        bolt = abs(abs(p.x) - 0.075 - 0.03 * (1 if int(p.z * 13 + 60) % 2 else -1)) < 0.011 and n.y > 0
        return spark if bolt else mix(storm, night, (n.y + 0.2) * 0.9)
    return c, paint, dict(triangles=2700, voxel=0.015, relax=3)


CREATURES = {"basalt_drake": basalt_drake, "cinder_drake": cinder_drake, "storm_drake": storm_drake}
