"""Model the creatures of our own (Phase 67) in Blender: bodies, paint and skeletons, without motion.

Run it headless, then give the results their clips:
  blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_beasts.py -- [name...]
  python tools/gen_beast_clips.py

It writes client/assets/models/emberfall_beasts/<name>.glb. The files are committed: neither a build nor CI needs Blender.
Shapes and paint are original to this project. tools/blender/workshop.py explains the vocabulary and the axes."""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from workshop import Creature, clear, export, hexa, mix  # noqa: E402

OUT = HERE.parent.parent / "client" / "assets" / "models" / "emberfall_beasts"
BONE_WHITE, CLAW = "#d9cfb4", "#2b2521"


def near(p, q):
    return (Vector(p) - Vector(q)).length


# ------------------------------------------------------------------------------------------------ serpents


def serpent(name, back, band, belly, girth=1.0, head=1.0, pattern="zigzag", eye="#e0b23a", seed=1):
    """A snake laid out straight: Fore1-5 rise from the ground before the Hips, Coil1-10 trail behind."""
    c = Creature(name, seed)
    g = girth
    y = 0.085 * g
    c.bone("Hips", "", (0, y, 0.30))
    up = "Hips"
    for i in range(5):
        c.bone(f"Fore{i + 1}", up, (0, y, 0.42 + 0.14 * i))
        up = f"Fore{i + 1}"
    c.bone("Head", up, (0, y, 1.12), (0, y, 1.36))
    c.bone("Jaw", "Head", (0, y - 0.012 * g, 1.15), (0, y - 0.02, 1.34))
    up = "Hips"
    for i in range(10):
        c.bone(f"Coil{i + 1}", up, (0, y * (1 - 0.05 * i), 0.18 - 0.17 * i), (0, 0.02, -1.62) if i == 9 else None)
        up = f"Coil{i + 1}"
    line = [(1.13, 0.052, 0.046), (1.02, 0.05, 0.05), (0.85, 0.06, 0.06), (0.6, 0.076, 0.074), (0.3, 0.09, 0.083),
            (-0.05, 0.096, 0.085), (-0.45, 0.09, 0.08), (-0.8, 0.073, 0.067), (-1.1, 0.052, 0.049), (-1.4, 0.028, 0.027), (-1.68, 0.006, 0.006)]
    c.tube([(0, y if z > 0.2 else max(ry * g, y * (1 + (z - 0.2) * 0.45)), z, rx * g, ry * g) for z, rx, ry in line],
           ["Hips", "Head"] + [f"Fore{i}" for i in range(1, 6)] + [f"Coil{i}" for i in range(1, 11)], sides=12, steps=5)
    h = head * g
    # The skull: narrow behind, broad at the venom glands, a blunt snout. The jaw lies under it, a piece of its own.
    c.tube([(0, y, 1.09, 0.045 * h, 0.04 * h), (0, y + 0.012 * h, 1.16, 0.088 * h, 0.048 * h), (0, y + 0.014 * h, 1.22, 0.092 * h, 0.05 * h),
            (0, y + 0.01 * h, 1.30, 0.062 * h, 0.038 * h), (0, y + 0.004 * h, 1.375, 0.04 * h, 0.022 * h), (0, y, 1.395, 0.012 * h, 0.01 * h)],
           ["Head"], sides=12, steps=3)
    c.tube([(0, y - 0.026 * h, 1.13, 0.05 * h, 0.018 * h), (0, y - 0.03 * h, 1.2, 0.078 * h, 0.02 * h), (0, y - 0.026 * h, 1.29, 0.054 * h, 0.016 * h),
            (0, y - 0.02 * h, 1.365, 0.03 * h, 0.01 * h), (0, y - 0.02 * h, 1.378, 0.01 * h, 0.004 * h)], ["Jaw"], sides=10, steps=3)
    c.eye((0.068 * h, y + 0.036 * h, 1.265), 0.017 * h, eye, out=(1, 0.35, 0.5), slit=True)
    c.spike([(0.026 * h, y - 0.004 * h, 1.352), (0.027 * h, y - 0.03 * h, 1.352), (0.026 * h, y - 0.058 * h, 1.335)], 0.0075 * h, BONE_WHITE, "Head", True)
    for x in (0.006, -0.006):
        c.spike([(0, y - 0.012 * h, 1.33), (x, y - 0.014 * h, 1.42), (x * 3.2, y - 0.012 * h, 1.47)], 0.005, "#7d2230", "Jaw", sides=4)
    a, b, w = hexa(back), hexa(band), hexa(belly)

    def paint(p, n):
        s = p.z
        if s > 1.13 and p.y < y - 0.008 * h and n.y > 0.35:
            return hexa("#a8505a")  # the mouth
        if n.y < -0.35 and s < 1.12 or (s >= 1.12 and n.y < -0.5):
            return w
        if n.y < 0.05:
            return mix(w, a, 0.55)
        if s > 1.14:
            streak = abs(p.x) > 0.045 * h and p.y < y + 0.035 * h
            return mix(a, b, 0.8 if streak else 0.1)
        if pattern == "zigzag":
            mid = 0.03 * g * (1 if int(math.floor(s / 0.085)) % 2 else -1)
            return b if abs(p.x - mid) < 0.034 * g else a
        if pattern == "bands":
            return b if (s % 0.24) < 0.085 else a
        if pattern == "saddles":
            t = (s % 0.26) / 0.26 - 0.5
            return b if abs(p.x) < 0.07 * g * (1 - abs(t) * 2.6) else a
        return mix(a, b, 0.5 + 0.5 * math.sin(s * 19) * math.cos(p.x * 40))
    return c, paint, dict(melt=False, triangles=99999)


def viper():
    return serpent("viper", "#9aa06a", "#4a4630", "#d8d0a4", 1.0, 1.12, "zigzag", seed=11)


def cobra():
    c, paint, how = serpent("cobra", "#c2a068", "#6b4a2c", "#ead9ae", 0.95, 0.95, "bands", "#c23a1e", seed=12)
    y = 0.085 * 0.95
    # The hood: ribs spread wide from Fore3 to Fore5, hollow to the front (which is down, while it lies flat).
    rows = []
    for z, half in ((0.62, 0.06), (0.71, 0.13), (0.81, 0.2), (0.92, 0.225), (1.02, 0.18), (1.09, 0.1), (1.13, 0.05)):
        rows.append([(half * k, y + 0.012 - 0.05 * abs(k) ** 2.2, z) for k in (-1.0, -0.8, -0.55, -0.28, 0.0, 0.28, 0.55, 0.8, 1.0)])

    def hood(p, n):
        front = n.y < 0
        ring = near((abs(p.x), 0, p.z), (0.085, 0, 0.93))
        if front:
            return mix(hexa("#ead9ae"), hexa("#8a5a34"), 0.0 if abs(p.x) > 0.05 or (p.z % 0.09) < 0.05 else 0.7)
        if ring < 0.045:
            return hexa("#2c1c14") if ring < 0.026 else hexa("#ead9ae")
        return mix(hexa("#c2a068"), hexa("#7c5732"), abs(p.x) / 0.24)
    c.sheet(rows, hood, None, thick=0.016)
    return c, paint, how


def horned_serpent():
    """Hissra's kind: heavy, banded in deep green and gold, with a crest of horns."""
    c, paint, how = serpent("horned_serpent", "#3f6b4c", "#c8a24a", "#cfd0a0", 1.18, 1.22, "bands", "#f0d23c", seed=13)
    y = 0.085 * 1.18
    c.spike([(0.075, y + 0.05, 1.23), (0.11, y + 0.115, 1.17), (0.12, y + 0.17, 1.07), (0.1, y + 0.2, 0.98)], 0.022, "#5a4630", "Head", True, tip=BONE_WHITE)
    c.spike([(0.105, y + 0.012, 1.18), (0.16, y + 0.03, 1.11), (0.185, y + 0.05, 1.03)], 0.016, "#5a4630", "Head", True, tip=BONE_WHITE)
    c.spike([(0, y + 0.055, 1.32), (0, y + 0.09, 1.31), (0, y + 0.12, 1.28)], 0.013, "#5a4630", "Head", tip=BONE_WHITE)
    for i in range(16):
        z = 1.06 - i * 0.085
        r = 0.07 + 0.03 * min(1, i / 6)
        tall = 0.075 - 0.0028 * i
        c.spike([(0, y + r * 0.85, z), (0, y + r + tall * 0.6, z - 0.02), (0, y + r + tall, z - 0.055)], 0.017, "#8a6a30", None, sides=4, flat=0.6, tip=BONE_WHITE)
    return c, paint, how


def bog_serpent():
    """Broad, finned and mossy, with weed on its back: more eel than snake."""
    c, paint, how = serpent("bog_serpent", "#4f6a5a", "#2f4238", "#a9b08a", 1.3, 1.1, "mottled", "#d8e27a", seed=14)
    y = 0.085 * 1.3

    def web(p, n):
        return mix(hexa("#7fa06a"), hexa("#35584e"), (p.y - y - 0.08) / 0.12 + (0.35 if int(p.z * 18) % 2 else 0))
    top, base = [], []
    for i in range(26):
        z = 0.95 - i * 0.094
        r = 0.105 * (1.0 if z > -0.5 else max(0.12, 1 + (z + 0.5) * 0.76))
        low = y * (1 if z > 0.2 else max(0.2, 1 + (z - 0.2) * 0.45))
        tall = (0.11 if i % 2 else 0.065) * (1 if 2 < i < 20 else 0.6)
        base.append((0, low + r * 0.8, z))
        top.append((0, low + r + tall, z - 0.045))
    c.sheet([base, top], web, None, thick=0.012)
    for k, (dx, dy) in enumerate(((0.19, 0.09), (0.22, 0.0), (0.18, -0.07))):
        c.blade((0.075, y + 0.01 - 0.02 * k, 1.12), (0.075 + dx, y + dy, 0.98), 0.075, "#35584e", "Head", True, lift=(0, 0.5, 1), tip_colour="#9cbf72")
    for i in range(9):
        x = 0.05 * (-1) ** i
        z = 0.7 - i * 0.17
        c.blade((x, y + 0.09, z), (x * 2.6, y + 0.03 + 0.03 * (i % 3), z - 0.16), 0.035, "#5d7a34", None, lift=(0, 1, 0), bend=0.25)
    return c, paint, how


# ------------------------------------------------------------------------------------------------ basilisk


def basilisk():
    """Six-legged, low and heavy, with a crown of horns, a sail down its back and a stare."""
    c = Creature("basilisk", 21)
    c.bone("Hips", "", (0, 0.44, -0.42))
    c.bone("Spine", "Hips", (0, 0.47, 0.0))
    c.bone("Chest", "Spine", (0, 0.48, 0.38))
    c.bone("Neck", "Chest", (0, 0.53, 0.66))
    c.bone("Head", "Neck", (0, 0.63, 0.9), (0, 0.62, 1.32))
    c.bone("Jaw", "Head", (0, 0.565, 0.98), (0, 0.55, 1.28))
    for n, up, at in (("Tail", "Hips", (0, 0.42, -0.72)), ("Tail1", "Tail", (0, 0.35, -1.02)), ("Tail2", "Tail1", (0, 0.27, -1.32)), ("TailTip", "Tail2", (0, 0.2, -1.62))):
        c.bone(n, up, at, (0, 0.14, -1.98) if n == "TailTip" else None)
    for e, up, z, step in (("Front", "Chest", 0.42, 0.05), ("Mid", "Spine", 0.0, 0.0), ("Hind", "Hips", -0.42, -0.05)):
        c.pair(f"{e}UpLeg", up, (0.19, 0.43, z))
        c.pair(f"{e}Leg", f"{e}UpLeg", (0.43, 0.37, z + step))
        c.pair(f"{e}Foot", f"{e}Leg", (0.47, 0.07, z + step + 0.03), (0.48, 0.02, z + step + 0.16))
        side = ["Left" + e + j for j in ("UpLeg", "Leg", "Foot")]
        c.tube([(0.1, 0.44, z, 0.1, 0.13), (0.24, 0.45, z, 0.095, 0.115), (0.42, 0.38, z + step, 0.075, 0.08), (0.455, 0.22, z + step, 0.062, 0.062),
                (0.47, 0.07, z + step + 0.02, 0.056, 0.05)], [up] + side, True, 10)
        c.tube([(0.47, 0.055, z + step - 0.03, 0.06, 0.05), (0.475, 0.045, z + step + 0.07, 0.085, 0.042), (0.48, 0.03, z + step + 0.15, 0.075, 0.026)], [side[2]], True, 10)
        for i in range(4):
            x = 0.425 + 0.036 * i
            zz = z + step + 0.13 + (0.02 if i in (1, 2) else 0)
            c.spike([(x, 0.035, zz), (x + (i - 1.5) * 0.008, 0.045, zz + 0.05), (x + (i - 1.5) * 0.014, 0.008, zz + 0.1)], 0.018, CLAW, side[2], True)
    trunk = ["Hips", "Spine", "Chest", "Neck"]
    c.tube([(0, 0.42, -0.75, 0.14, 0.12), (0, 0.44, -0.5, 0.22, 0.18), (0, 0.45, -0.15, 0.27, 0.215), (0, 0.46, 0.2, 0.275, 0.22), (0, 0.48, 0.5, 0.22, 0.195),
            (0, 0.55, 0.74, 0.15, 0.15), (0, 0.61, 0.92, 0.13, 0.125)], trunk + ["Tail"], sides=16)
    c.tube([(0, 0.42, -0.62, 0.15, 0.13), (0, 0.35, -1.02, 0.105, 0.095), (0, 0.27, -1.32, 0.075, 0.07), (0, 0.2, -1.62, 0.046, 0.045), (0, 0.13, -1.98, 0.018, 0.018)],
           ["Hips", "Tail", "Tail1", "Tail2", "TailTip"], sides=12)
    c.tube([(0, 0.62, 0.86, 0.13, 0.12), (0, 0.655, 0.98, 0.165, 0.115), (0, 0.65, 1.1, 0.15, 0.1), (0, 0.625, 1.24, 0.1, 0.07), (0, 0.61, 1.36, 0.065, 0.045)], ["Head"], sides=14)
    c.tube([(0, 0.56, 0.93, 0.12, 0.05), (0, 0.535, 1.06, 0.135, 0.045), (0, 0.53, 1.2, 0.095, 0.036), (0, 0.54, 1.32, 0.055, 0.026)], ["Jaw"], sides=12)
    c.ball((0.115, 0.725, 1.06), (0.05, 0.035, 0.07), ["Head"], True)
    c.eye((0.135, 0.68, 1.09), 0.036, "#ffb52e", out=(1, 0.2, 0.55), slit=True)
    for i, (x, y0, z, dx, dy, dz) in enumerate(((0.03, 0.75, 0.97, 0.03, 0.2, -0.14), (0.085, 0.74, 0.95, 0.1, 0.16, -0.15), (0.13, 0.7, 0.92, 0.17, 0.09, -0.15), (0.15, 0.64, 0.9, 0.18, 0.0, -0.13))):
        c.spike([(x, y0, z), (x + dx * 0.45, y0 + dy * 0.65, z + dz * 0.35), (x + dx, y0 + dy, z + dz)], 0.03 - 0.003 * i, "#6e4a30", "Head", True, tip="#e6d3a0")
    for i in range(5):
        z = 1.05 + i * 0.062
        x = 0.128 - i * 0.017
        c.spike([(x, 0.6 + 0.004 * i, z), (x + 0.004, 0.565, z), (x, 0.535, z)], 0.012, BONE_WHITE, "Head", True, sides=4)
        c.spike([(x - 0.012, 0.55, z + 0.03), (x - 0.006, 0.585, z + 0.03)], 0.01, BONE_WHITE, "Jaw", True, sides=4)

    def web(p, n):
        ray = abs(((p.z + 5) / 0.155) % 1 - 0.5) > 0.36
        return mix(hexa("#c4552a"), hexa("#6d2320"), (p.y - 0.62) / 0.3) if not ray else hexa("#4c2a22")
    base, top = [], []
    for i in range(19):
        z = 0.78 - i * 0.1
        hump = math.sin(min(1.0, i / 12.0) * math.pi) if i < 12 else 0.0
        floor = 0.6 + 0.05 * min(1, max(0, (0.6 - z) * 2)) - max(0.0, -0.45 - z) * 0.36 if z < 0.6 else 0.66
        base.append((0, floor - 0.05, z))
        top.append((0, floor + 0.05 + 0.2 * hump + (0.035 if i % 2 else 0), z - 0.05))
    c.sheet([base, top], web, None, thick=0.014)
    for i in range(9):
        z = 0.55 - i * 0.14
        c.spike([(0.17, 0.6 - 0.006 * i, z), (0.2, 0.66 - 0.006 * i, z - 0.02), (0.215, 0.69 - 0.006 * i, z - 0.06)], 0.026, "#7a6244", None, True, sides=4)
    hide, dark, belly = hexa("#67805a"), hexa("#38503f"), hexa("#cdbb84")

    def paint(p, n):
        if p.z > 0.97 and 0.53 < p.y < 0.6 and abs(n.y) > 0.6 and abs(p.x) < 0.12:
            return hexa("#8c3540")
        if n.y < -0.45 and p.y < 0.6 and abs(p.x) < 0.24:
            return belly
        if abs(p.x) > 0.36:
            return mix(hide, dark, 0.25 + (0.5 if p.y < 0.12 else 0))
        band = math.sin(p.z * 15 + abs(p.x) * 5) > 0.35
        c0 = mix(hide, dark, 0.8 if band and n.y > -0.05 else 0.1)
        return mix(belly, c0, (n.y + 0.55) * 2.2) if p.z < 0.95 else c0
    return c, paint, dict(triangles=3300, voxel=0.021, relax=3)


# ------------------------------------------------------------------------------------------------ wings of feathers


def feather_wing(c, shoulder, elbow, wrist, tip, dark, mid, light, span, coverts=True):
    """Bones Wing, WingElbow, WingTip spread to the side, with an arm and three rows of feathers behind it."""
    c.pair("Wing", "Chest", shoulder)
    c.pair("WingElbow", "Wing", elbow)
    c.pair("WingTip", "WingElbow", wrist, tip)
    s, e, w, t = map(Vector, (shoulder, elbow, wrist, tip))
    r = span * 0.028
    c.tube([(*s, r * 1.7, r * 1.7), (*((s + e) / 2), r * 1.35, r * 1.3), (*e, r * 1.1, r), (*((e + w) / 2), r, r * 0.9), (*w, r * 0.8, r * 0.7), (*(w * 0.45 + t * 0.55), r * 0.45, r * 0.4)],
           ["Chest", "LeftWing", "LeftWingElbow", "LeftWingTip"], True, 8)
    back = Vector((0, 0, -1))
    # Primaries fan from the hand; secondaries hang behind the forearm; the last few close the gap to the body.
    for i in range(7):
        k = i / 6
        root = w + (t - w) * (0.62 * k)
        out = ((t - w).normalized() * (0.25 + 1.15 * k) + back * (1.0 - 0.62 * k)).normalized()
        c.blade(root, root + out * span * (0.36 + 0.07 * math.sin(k * math.pi)), span * 0.075, mid, "LeftWingTip", True, bend=-0.06, tip_colour=dark)
    for i in range(6):
        k = i / 6
        root = e + (w - e) * k
        out = (back + Vector((0.12 + 0.16 * k, -0.05, 0))).normalized()
        c.blade(root, root + out * span * (0.31 + 0.04 * k), span * 0.082, mid, "LeftWingElbow", True, bend=-0.07, tip_colour=dark)
    for i in range(5):
        k = i / 5
        root = s + (e - s) * (0.12 + 0.88 * k)
        out = (back + Vector((0.02 + 0.1 * k, -0.08, 0))).normalized()
        c.blade(root, root + out * span * (0.24 + 0.07 * k), span * 0.085, mid, "LeftWing", True, bend=-0.07, tip_colour=dark)
    if coverts:
        for a, b, bone, n in ((s, e, "LeftWing", 4), (e, w, "LeftWingElbow", 4), (w, w + (t - w) * 0.6, "LeftWingTip", 3)):
            for i in range(n):
                root = a + (b - a) * ((i + 0.3) / n) + Vector((0, r * 0.75, r * 0.4))
                out = (back + Vector((0.25 if bone != "LeftWingTip" else 0.55, 0, 0))).normalized()
                c.blade(root, root + out * span * 0.165, span * 0.082, light, bone, True, bend=-0.12, tip_colour=mid, blunt=0.6)


def talon_leg(c, up, hip, knee, ankle, thick, skin, claw, reach):
    """A bird's leg: a feathered thigh, a scaled shank, three toes before and one behind."""
    c.pair("HindUpLeg", up, hip)
    c.pair("HindLeg", "HindUpLeg", knee)
    c.pair("HindFoot", "HindLeg", ankle)
    toe = Vector(ankle) + Vector((0, -reach * 0.12, reach * 0.35))
    c.pair("HindToe", "HindFoot", toe, toe + Vector((0, 0, reach * 0.5)))
    c.tube([(*hip, thick * 1.5, thick * 1.7), (*((Vector(hip) + Vector(knee)) / 2), thick * 1.25, thick * 1.35), (*knee, thick * 0.62, thick * 0.62)], [up, "LeftHindUpLeg", "LeftHindLeg"], True, 10)
    a, b = Vector(knee), Vector(ankle)

    def rod(p0, p1, r0, r1, bone, colour):
        d = (p1 - p0)
        c.spike([p0, p0 + d * 0.5, p1, p1 + d.normalized() * r1 * 0.3], max(r0, r1) * 1.25, colour, bone, True, 6)
    rod(a, b, thick * 0.4, thick * 0.4, "LeftHindLeg", skin)
    c.bead(b, thick * 0.52, skin, "LeftHindFoot", True)
    for ang, long in ((-30, 1.0), (0, 1.12), (30, 1.0), (180, 0.72)):
        d = Vector((math.sin(math.radians(ang)), 0, math.cos(math.radians(ang))))
        m = b + d * reach * 0.42 * long + Vector((0, reach * 0.1, 0))
        e = b + d * reach * 0.8 * long + Vector((0, -reach * 0.12, 0))
        c.spike([b, m, e, e + d * reach * 0.05], thick * 0.4, skin, "LeftHindFoot", True, 5)
        c.spike([e - d * reach * 0.05 + Vector((0, reach * 0.05, 0)), e + d * reach * 0.17 + Vector((0, reach * 0.02, 0)), e + d * reach * 0.27 + Vector((0, -reach * 0.2, 0))],
                thick * 0.36, claw, "LeftHindFoot", True, 5)


def harpy():
    """A gaunt, feathered thing with a hag's face and a hooked beak, that never quite lands."""
    c = Creature("harpy", 31)
    dark, mid, light = "#3a2c33", "#6d5347", "#a58a6a"
    c.bone("Hips", "", (0, 1.1, -0.04))
    c.bone("Spine", "Hips", (0, 1.24, -0.03))
    c.bone("Chest", "Spine", (0, 1.4, 0.0))
    c.bone("Neck", "Chest", (0, 1.6, 0.05))
    c.bone("Head", "Neck", (0, 1.71, 0.1), (0, 1.86, 0.14))
    c.bone("Jaw", "Head", (0, 1.7, 0.14), (0, 1.67, 0.26))
    c.bone("Tail", "Hips", (0, 1.05, -0.14))
    c.bone("TailTip", "Tail", (0, 0.92, -0.32), (0, 0.78, -0.55))
    feather_wing(c, (0.15, 1.53, 0.0), (0.52, 1.68, -0.08), (0.95, 1.6, -0.02), (1.42, 1.62, -0.12), dark, mid, light, 1.25)
    c.tube([(0, 1.02, -0.05, 0.11, 0.1), (0, 1.14, -0.03, 0.135, 0.12), (0, 1.3, -0.01, 0.14, 0.125), (0, 1.46, 0.01, 0.17, 0.145), (0, 1.56, 0.03, 0.125, 0.11), (0, 1.66, 0.075, 0.06, 0.062),
            (0, 1.72, 0.1, 0.055, 0.058)], ["Hips", "Spine", "Chest", "Neck", "Head"], sides=14)
    c.ball((0, 1.79, 0.115), (0.088, 0.112, 0.105), ["Head"])
    c.ball((0, 1.745, 0.165), (0.062, 0.05, 0.06), ["Head"])
    c.ball((0.045, 1.8, 0.185), (0.04, 0.018, 0.03), ["Head"], True, (18, 0, -14))
    c.spike([(0, 1.79, 0.19), (0, 1.785, 0.25), (0, 1.755, 0.305), (0, 1.705, 0.315)], 0.032, "#3b3027", "Head", sides=6, flat=0.8)
    c.spike([(0, 1.715, 0.19), (0, 1.7, 0.24), (0, 1.695, 0.275)], 0.022, "#3b3027", "Jaw", sides=6)
    c.eye((0.047, 1.782, 0.2), 0.016, "#f2d64a", out=(0.55, 0, 1))
    talon_leg(c, "Hips", (0.085, 1.04, -0.03), (0.12, 0.8, 0.1), (0.13, 0.5, -0.02), 0.062, "#b08a3e", CLAW, 0.17)
    rng = c.rng
    for i in range(34):  # the mane
        a = math.radians(-150 + 300 * (i % 17) / 16)
        row = i // 17
        x, z = math.sin(a), -math.cos(a)
        z = -abs(z) if abs(a) < 1.2 else z
        root = (0.075 * x, 1.86 - 0.075 * row, 0.09 - 0.07 * math.cos(a))
        if root[2] > 0.15:
            continue
        c.blade(root, (x * (0.18 + 0.03 * row), 1.93 - 0.18 * row + rng.uniform(-0.03, 0.05), 0.06 - (0.21 + rng.uniform(0, 0.05)) * math.cos(a)), 0.05, dark, "Head", lift=(x, 0.4, -math.cos(a)), tip_colour="#8a4a36")
    for i in range(16):  # a ruff on the shoulders
        a = math.tau * i / 16
        c.blade((0.07 * math.sin(a), 1.6, 0.05 + 0.07 * math.cos(a)), (0.205 * math.sin(a), 1.47, 0.02 + 0.2 * math.cos(a)), 0.085, light, "Chest", lift=(math.sin(a), 0.6, math.cos(a)), tip_colour=mid)
    for row, (y0, r0, long) in enumerate(((1.4, 0.15, 0.13), (1.28, 0.135, 0.13), (1.15, 0.13, 0.15))):
        for i in range(12):
            a = math.tau * (i + 0.5 * (row % 2)) / 12
            c.blade((r0 * 0.88 * math.sin(a), y0, r0 * 0.82 * math.cos(a)), ((r0 + 0.035) * math.sin(a), y0 - long, (r0 + 0.02) * math.cos(a) - 0.01), 0.085, mid if row % 2 else light,
                    ("Chest", "Spine", "Hips")[row], lift=(math.sin(a), 0.2, math.cos(a)), tip_colour=dark if row == 2 else mid)
    for i in range(7):
        k = (i - 3) / 3
        c.blade((0.04 * k, 1.03, -0.12), (0.3 * k, 0.72 + 0.05 * abs(k), -0.55 + 0.05 * abs(k)), 0.11, mid, "Tail", lift=(0, 1, -0.6), tip_colour=dark)
    skin, plume = hexa("#a89a8c"), hexa(mid)

    def paint(p, n):
        if p.y > 1.63 and p.z > 0.06 and abs(p.x) < 0.12:
            return mix(skin, hexa("#5d4a4e"), 0.75 if near((abs(p.x), p.y, p.z), (0.045, 1.785, 0.2)) < 0.035 else 0.0)
        return mix(plume, hexa(light if n.z > 0.2 and abs(p.x) < 0.2 else dark), 0.4)
    return c, paint, dict(triangles=1500, voxel=0.013, relax=2)


def thunderhawk():
    """A great storm-coloured raptor with lightning in its flight feathers, held up on its wings."""
    c = Creature("thunderhawk", 32)
    dark, mid, light = "#7fd0ff", "#3d4c66", "#7488a6"
    c.bone("Hips", "", (0, 0.95, -0.12))
    c.bone("Spine", "Hips", (0, 1.0, 0.0))
    c.bone("Chest", "Spine", (0, 1.06, 0.12))
    c.bone("Neck", "Chest", (0, 1.17, 0.26))
    c.bone("Head", "Neck", (0, 1.25, 0.34), (0, 1.27, 0.52))
    c.bone("Jaw", "Head", (0, 1.225, 0.4), (0, 1.2, 0.5))
    c.bone("Tail", "Hips", (0, 0.9, -0.28))
    c.bone("TailTip", "Tail", (0, 0.86, -0.52), (0, 0.82, -0.8))
    feather_wing(c, (0.13, 1.14, 0.12), (0.5, 1.22, 0.14), (0.92, 1.2, 0.2), (1.45, 1.24, 0.1), dark, mid, light, 1.35)
    c.tube([(0, 0.87, -0.36, 0.06, 0.045), (0, 0.91, -0.2, 0.125, 0.11), (0, 0.99, 0.0, 0.17, 0.165), (0, 1.07, 0.16, 0.165, 0.165), (0, 1.16, 0.27, 0.115, 0.115), (0, 1.23, 0.35, 0.09, 0.09)],
           ["Hips", "Spine", "Chest", "Neck", "Head"], sides=14)
    c.ball((0, 1.265, 0.39), (0.092, 0.088, 0.11), ["Head"])
    c.ball((0.055, 1.305, 0.43), (0.032, 0.014, 0.05), ["Head"], True, (12, 10, -12))
    c.spike([(0, 1.265, 0.46), (0, 1.27, 0.535), (0, 1.235, 0.585), (0, 1.185, 0.585)], 0.042, "#e0b040", "Head", sides=6, flat=0.8, tip="#2c2622")
    c.spike([(0, 1.228, 0.45), (0, 1.215, 0.51), (0, 1.212, 0.545)], 0.026, "#c4922e", "Jaw", sides=6)
    c.eye((0.07, 1.282, 0.445), 0.02, "#bfeaff", out=(1, 0.1, 0.6))
    talon_leg(c, "Hips", (0.085, 0.9, -0.05), (0.1, 0.72, 0.05), (0.105, 0.55, -0.02), 0.06, "#e0b040", "#1d1a1c", 0.17)
    for i in range(9):  # crest
        k = (i % 3 - 1)
        row = i // 3
        c.blade((0.035 * k, 1.34 - 0.02 * row, 0.4 - 0.05 * row), (0.075 * k, 1.42 - 0.05 * row, 0.2 - 0.07 * row), 0.045, mid, "Head", lift=(0, 1, 0.4), tip_colour=dark)
    for i in range(9):
        k = (i - 4) / 4
        c.blade((0.05 * k, 0.9, -0.28), (0.34 * k, 0.84 + 0.02 * abs(k), -0.86 + 0.1 * abs(k)), 0.12, mid, "Tail", lift=(0, 1, 0), tip_colour=dark)
    for i in range(14):  # breast plumes
        a = math.radians(-65 + 130 * (i % 7) / 6)
        row = i // 7
        c.blade((0.13 * math.sin(a), 1.06 - 0.1 * row - 0.02 * math.cos(a), 0.2 + 0.05 * math.cos(a) - 0.1 * row), (0.17 * math.sin(a), 0.93 - 0.08 * row, 0.17 + 0.06 * math.cos(a) - 0.12 * row), 0.075, "#c9d3de", "Chest" if row == 0 else "Spine",
                lift=(math.sin(a), -0.2, math.cos(a)), tip_colour=light)

    def paint(p, n):
        if near((abs(p.x), p.y, p.z), (0.075, 1.27, 0.43)) < 0.042:
            return hexa("#232a38")
        if p.z > 0.3 and p.y > 1.2:
            return mix(hexa("#dfe6ee"), hexa(light), 0.5 if n.y > 0.5 else 0)
        return hexa("#c9d3de") if n.y < -0.1 else mix(hexa(mid), hexa(light), 0.35 if n.y > 0.6 else 0)
    return c, paint, dict(triangles=1300, voxel=0.013, relax=2)


def heron():
    c = Creature("heron", 33)
    c.bone("Hips", "", (0, 0.86, -0.08))
    c.bone("Spine", "Hips", (0, 0.9, 0.02))
    c.bone("Chest", "Spine", (0, 0.95, 0.12))
    c.bone("Neck", "Chest", (0, 1.02, 0.22))
    c.bone("Neck1", "Neck", (0, 1.2, 0.3))
    c.bone("Neck2", "Neck1", (0, 1.36, 0.2))
    c.bone("Head", "Neck2", (0, 1.49, 0.25), (0, 1.5, 0.4))
    c.bone("Jaw", "Head", (0, 1.475, 0.32), (0, 1.45, 0.6))
    c.bone("Tail", "Hips", (0, 0.82, -0.26))
    c.bone("TailTip", "Tail", (0, 0.77, -0.4), (0, 0.73, -0.5))
    c.pair("Wing", "Chest", (0.12, 0.98, 0.12))
    c.pair("WingElbow", "Wing", (0.15, 0.94, -0.04))
    c.pair("WingTip", "WingElbow", (0.13, 0.86, -0.22), (0.08, 0.78, -0.45))
    c.tube([(0, 0.78, -0.36, 0.05, 0.035), (0, 0.83, -0.22, 0.1, 0.085), (0, 0.89, -0.02, 0.13, 0.125), (0, 0.95, 0.12, 0.115, 0.115), (0, 1.01, 0.22, 0.065, 0.07)], ["Hips", "Spine", "Chest", "Neck", "Tail"], sides=14)
    c.tube([(0, 0.99, 0.18, 0.06, 0.065), (0, 1.09, 0.285, 0.042, 0.044), (0, 1.2, 0.305, 0.035, 0.037), (0, 1.3, 0.24, 0.032, 0.034), (0, 1.4, 0.2, 0.031, 0.033), (0, 1.48, 0.24, 0.036, 0.036)],
           ["Chest", "Neck", "Neck1", "Neck2", "Head"], sides=10)
    c.tube([(0, 1.485, 0.2, 0.03, 0.03), (0, 1.5, 0.27, 0.046, 0.044), (0, 1.495, 0.34, 0.036, 0.034), (0, 1.485, 0.39, 0.022, 0.02)], ["Head"], sides=10)
    c.spike([(0, 1.492, 0.36), (0, 1.485, 0.5), (0, 1.47, 0.66)], 0.024, "#e2a93a", "Head", sides=6, flat=0.8, tip="#7a5a2a")
    c.spike([(0, 1.472, 0.35), (0, 1.462, 0.48), (0, 1.458, 0.63)], 0.016, "#c98e2c", "Jaw", sides=6, flat=0.8)
    c.eye((0.036, 1.51, 0.318), 0.011, "#f5d94a", out=(1, 0.1, 0.3))
    for side_x in (0.018, 0.026):
        c.blade((side_x, 1.525, 0.25), (side_x * 2.2, 1.47, 0.02), 0.02, "#1f2430", "Head", True, lift=(0, 1, 0), bend=0.1)
    talon_leg(c, "Hips", (0.065, 0.82, -0.06), (0.07, 0.47, -0.02), (0.07, 0.035, -0.05), 0.036, "#8c7a4a", CLAW, 0.17)
    wing_dark, wing = "#3b4656", "#8496a8"
    c.ball((0.115, 0.95, 0.06), (0.03, 0.07, 0.12), ["LeftWing"], True)
    for row, (n, y0, z0, z1, long, col) in enumerate(((5, 0.99, 0.14, -0.02, 0.2, "#9fb0bf"), (5, 0.96, 0.03, -0.12, 0.25, wing), (6, 0.93, -0.06, -0.24, 0.27, wing_dark))):
        for i in range(n):
            k = i / (n - 1)
            z = z0 + (z1 - z0) * k
            root = (0.12 + 0.012 * row, y0 - 0.05 * k, z)
            c.blade(root, (0.125 - 0.035 * k * (row > 0), y0 - 0.1 - 0.075 * k, z - long), 0.085, col, ("LeftWing", "LeftWingElbow", "LeftWingTip")[row], True, lift=(1, 0.5, 0), tip_colour=wing_dark)
    for i in range(6):
        k = (i - 2.5) / 2.5
        c.blade((0.04 * k, 0.99, 0.24), (0.07 * k, 0.76 + 0.02 * abs(k), 0.22), 0.04, "#dfe4e6", "Chest", lift=(k * 0.5, 0, 1), tip_colour="#aeb9c4")
    for i in range(5):
        k = (i - 2) / 2
        c.blade((0.02 * k, 0.81, -0.26), (0.08 * k, 0.72, -0.5), 0.07, wing, "Tail", lift=(0, 1, 0), tip_colour=wing_dark)

    def paint(p, n):
        if p.y > 1.46 and p.z < 0.38:
            return hexa("#1f2430") if 1.505 < p.y and p.z < 0.33 and abs(p.x) > 0.016 else hexa("#f0f0ea")
        if p.y > 1.0:
            return hexa("#f0f0ea") if n.z > -0.2 or int(p.y * 40) % 3 else hexa("#aeb9c4")
        return hexa("#dfe4e6") if n.y < -0.2 else hexa("#93a4b4")
    return c, paint, dict(triangles=1700, voxel=0.0105, relax=2)


# ------------------------------------------------------------------------------------------------ two legs


def biped(c, hips, spine, chest, neck, head, head_end, jaw, jaw_end, shoulder, elbow, hand, hand_end, hip, knee, ankle, toe):
    c.bone("Hips", "", hips)
    c.bone("Spine", "Hips", spine)
    c.bone("Chest", "Spine", chest)
    c.bone("Neck", "Chest", neck)
    c.bone("Head", "Neck", head, head_end)
    c.bone("Jaw", "Head", jaw, jaw_end)
    c.pair("Arm", "Chest", shoulder)
    c.pair("ForeArm", "Arm", elbow)
    c.pair("Hand", "ForeArm", hand, hand_end)
    c.pair("UpLeg", "Hips", hip)
    c.pair("Leg", "UpLeg", knee)
    c.pair("Foot", "Leg", ankle, toe)


def ghoul():
    """Starved, hunched and long in the arm; it goes for the throat."""
    c = Creature("ghoul", 41)
    biped(c, (0, 0.86, -0.1), (0, 1.0, -0.1), (0, 1.2, -0.02), (0, 1.36, 0.14), (0, 1.41, 0.25), (0, 1.5, 0.38), (0, 1.375, 0.29), (0, 1.32, 0.42),
          (0.2, 1.3, 0.04), (0.35, 1.02, 0.02), (0.38, 0.7, 0.17), (0.39, 0.5, 0.24), (0.095, 0.84, -0.09), (0.14, 0.47, 0.06), (0.14, 0.09, -0.1), (0.15, 0.03, 0.1))
    c.tube([(0, 0.8, -0.1, 0.115, 0.095), (0, 0.9, -0.1, 0.105, 0.085), (0, 1.0, -0.09, 0.088, 0.072), (0, 1.12, -0.04, 0.125, 0.1), (0, 1.25, 0.01, 0.155, 0.12), (0, 1.33, 0.08, 0.12, 0.09),
            (0, 1.39, 0.17, 0.058, 0.055), (0, 1.43, 0.25, 0.055, 0.055)], ["Hips", "Spine", "Chest", "Neck", "Head"], sides=14)
    c.ball((0, 1.475, 0.285), (0.085, 0.092, 0.11), ["Head"], turn=(14, 0, 0))
    c.tube([(0, 1.45, 0.33, 0.062, 0.05), (0, 1.425, 0.385, 0.046, 0.036), (0, 1.42, 0.41, 0.03, 0.022)], ["Head"], sides=10)
    c.tube([(0, 1.38, 0.27, 0.052, 0.022), (0, 1.355, 0.35, 0.05, 0.02), (0, 1.35, 0.405, 0.032, 0.016)], ["Jaw"], sides=10)
    c.ball((0.045, 1.505, 0.355), (0.036, 0.014, 0.026), ["Head"], True, (24, 0, -12))
    c.tube([(0.1, 1.3, 0.03, 0.06, 0.06), (0.19, 1.31, 0.04, 0.068, 0.066), (0.27, 1.17, 0.03, 0.044, 0.046), (0.345, 1.03, 0.02, 0.04, 0.042), (0.365, 0.88, 0.09, 0.042, 0.043), (0.38, 0.71, 0.165, 0.03, 0.03)],
           ["Chest", "LeftArm", "LeftForeArm", "LeftHand"], True, 10)
    c.ball((0.385, 0.65, 0.19), (0.03, 0.062, 0.045), ["LeftHand"], True, (-20, 0, 0))
    c.tube([(0.07, 0.86, -0.1, 0.075, 0.08), (0.105, 0.74, -0.05, 0.07, 0.074), (0.14, 0.48, 0.055, 0.045, 0.048), (0.143, 0.32, -0.01, 0.046, 0.048), (0.14, 0.1, -0.095, 0.03, 0.032)],
           ["Hips", "LeftUpLeg", "LeftLeg", "LeftFoot"], True, 10)
    c.tube([(0.14, 0.06, -0.13, 0.034, 0.036), (0.145, 0.045, -0.02, 0.044, 0.032), (0.155, 0.025, 0.09, 0.05, 0.02)], ["LeftFoot"], True, 10)
    for i in range(4):
        x = 0.36 + 0.02 * i
        z = 0.235 - 0.012 * abs(i - 1.5)
        c.spike([(x, 0.62, z - 0.02), (x + 0.004, 0.545, z + 0.028), (x + 0.004, 0.48, z + 0.03)], 0.0135, "#7f8a6c", "LeftHand", True)
        c.spike([(x + 0.004, 0.49, z + 0.03), (x + 0.004, 0.44, z + 0.035), (x + 0.003, 0.385, z + 0.015)], 0.0115, CLAW, "LeftHand", True)
    c.spike([(0.352, 0.655, 0.205), (0.325, 0.6, 0.25), (0.32, 0.535, 0.265)], 0.013, "#7f8a6c", "LeftHand", True, tip=CLAW)
    for i in range(3):
        c.spike([(0.125 + 0.03 * i, 0.025, 0.08), (0.125 + 0.034 * i, 0.03, 0.13), (0.125 + 0.036 * i, 0.004, 0.165)], 0.015, CLAW, "LeftFoot", True)
    c.eye((0.04, 1.478, 0.372), 0.0155, "#f4f0a0", pupil="#8a2a1a", out=(0.35, 0, 1))
    for i in range(4):
        x = 0.01 + 0.012 * i
        c.spike([(x, 1.412, 0.415 - 0.008 * i), (x, 1.375 + 0.004 * i, 0.418 - 0.008 * i)], 0.008, BONE_WHITE, "Head", True, sides=4)
        c.spike([(x, 1.355, 0.405 - 0.008 * i), (x, 1.39, 0.41 - 0.008 * i)], 0.007, BONE_WHITE, "Jaw", True, sides=4)
    c.spike([(0.078, 1.485, 0.27), (0.125, 1.52, 0.235), (0.165, 1.56, 0.19)], 0.026, "#8d9878", "Head", True, flat=0.4)
    for i, (yy, zz) in enumerate(((1.38, 0.08), (1.335, 0.0), (1.28, -0.065), (1.215, -0.105), (1.145, -0.135), (1.075, -0.155), (1.005, -0.165), (0.935, -0.175))):
        c.spike([(0, yy - 0.015, zz + 0.012), (0, yy + 0.012, zz - 0.03), (0, yy + 0.005, zz - 0.052)], 0.02, "#a3aa8a", None, sides=4)
    for i in range(4):
        yy = 1.225 - 0.045 * i
        c.spike([(0.02, yy, 0.115 - 0.02 * i), (0.09, yy + 0.012, 0.088 - 0.02 * i), (0.142, yy + 0.022, 0.012 - 0.02 * i)], 0.0125, "#aab093", None, True, sides=4)
    rng = c.rng
    for i in range(12):
        a = math.tau * i / 12
        long = 0.24 + rng.uniform(-0.07, 0.08) + (0.08 if abs(math.sin(a)) < 0.4 else 0)
        c.blade((0.115 * math.sin(a), 0.875, -0.1 + 0.098 * math.cos(a)), (0.165 * math.sin(a), 0.875 - long, -0.1 + 0.15 * math.cos(a)), 0.085, "#57483a", "Hips", lift=(math.sin(a), 0, math.cos(a)), tip_colour="#362b24")
    for i in range(9):
        a = rng.uniform(-1.9, 1.9)
        c.blade((0.06 * math.sin(a), 1.545, 0.26 - 0.06 * math.cos(a)), (0.12 * math.sin(a), 1.38 + rng.uniform(0, 0.06), 0.2 - 0.12 * math.cos(a)), 0.016, "#c9c6b2", "Head", lift=(math.sin(a), 0.5, -math.cos(a)), bend=0.2)
    skin, bruise, pale = hexa("#8d9878"), hexa("#4e5a4a"), hexa("#b3b898")

    def paint(p, n):
        if near((abs(p.x), p.y, p.z), (0.04, 1.478, 0.36)) < 0.032 or (p.z > 0.3 and 1.365 < p.y < 1.42 and abs(n.y) > 0.7):
            return hexa("#2e2622")
        blotch = math.sin(p.x * 31 + 1) * math.sin(p.y * 17) * math.sin(p.z * 23 + 2)
        c0 = mix(skin, bruise, 0.75 if blotch > 0.28 else 0.0)
        if p.y < 0.2 or (abs(p.x) > 0.33 and p.y < 0.75):
            c0 = mix(c0, hexa("#4a4034"), 0.6)
        return mix(c0, pale, 0.45 if n.y > 0.55 else 0)
    return c, paint, dict(triangles=2500, voxel=0.0125, relax=3)


def _imp(name, seed, hide, dark, glow, eye, horn):
    c = Creature(name, seed)
    biped(c, (0, 0.46, -0.05), (0, 0.55, -0.04), (0, 0.67, 0.0), (0, 0.78, 0.05), (0, 0.84, 0.08), (0, 1.02, 0.1), (0, 0.83, 0.14), (0, 0.8, 0.24),
          (0.14, 0.74, 0.0), (0.27, 0.61, -0.03), (0.33, 0.45, 0.07), (0.34, 0.36, 0.12), (0.08, 0.45, -0.05), (0.12, 0.29, 0.06), (0.12, 0.085, -0.06), (0.13, 0.02, 0.06))
    c.bone("Tail", "Hips", (0, 0.44, -0.13))
    c.bone("Tail1", "Tail", (0, 0.36, -0.28))
    c.bone("Tail2", "Tail1", (0, 0.36, -0.44))
    c.bone("TailTip", "Tail2", (0, 0.45, -0.57), (0, 0.58, -0.62))
    c.tube([(0, 0.41, -0.05, 0.095, 0.085), (0, 0.5, -0.035, 0.12, 0.115), (0, 0.6, -0.02, 0.112, 0.1), (0, 0.71, 0.0, 0.125, 0.092), (0, 0.78, 0.035, 0.07, 0.06), (0, 0.85, 0.07, 0.06, 0.06)],
           ["Hips", "Spine", "Chest", "Neck", "Head"], sides=12)
    c.ball((0, 0.93, 0.09), (0.125, 0.112, 0.118), ["Head"])
    c.tube([(0, 0.885, 0.14, 0.078, 0.036), (0, 0.878, 0.205, 0.055, 0.026), (0, 0.878, 0.235, 0.03, 0.014)], ["Head"], sides=10)
    c.tube([(0, 0.84, 0.1, 0.082, 0.026), (0, 0.822, 0.17, 0.07, 0.024), (0, 0.826, 0.225, 0.036, 0.015)], ["Jaw"], sides=10)
    c.ball((0.055, 0.965, 0.175), (0.045, 0.016, 0.034), ["Head"], True, (20, 0, -20))
    c.spike([(0, 0.92, 0.2), (0, 0.925, 0.24), (0, 0.905, 0.262)], 0.02, hide, "Head")
    c.tube([(0.07, 0.735, 0.0, 0.05, 0.05), (0.14, 0.735, 0.0, 0.052, 0.05), (0.21, 0.67, -0.015, 0.036, 0.036), (0.27, 0.61, -0.03, 0.034, 0.034), (0.305, 0.53, 0.02, 0.036, 0.036), (0.33, 0.45, 0.065, 0.026, 0.026)],
           ["Chest", "LeftArm", "LeftForeArm", "LeftHand"], True, 10)
    c.ball((0.335, 0.415, 0.09), (0.03, 0.042, 0.038), ["LeftHand"], True)
    c.tube([(0.06, 0.46, -0.05, 0.06, 0.066), (0.095, 0.38, 0.0, 0.062, 0.066), (0.12, 0.29, 0.055, 0.04, 0.042), (0.12, 0.19, -0.01, 0.034, 0.036), (0.12, 0.09, -0.06, 0.026, 0.028)],
           ["Hips", "LeftUpLeg", "LeftLeg", "LeftFoot"], True, 10)
    c.tube([(0.12, 0.06, -0.08, 0.028, 0.03), (0.125, 0.042, 0.0, 0.042, 0.03), (0.13, 0.024, 0.06, 0.044, 0.018)], ["LeftFoot"], True, 10)
    c.tube([(0, 0.45, -0.1, 0.04, 0.04), (0, 0.39, -0.21, 0.03, 0.03), (0, 0.35, -0.34, 0.022, 0.022), (0, 0.375, -0.48, 0.017, 0.017), (0, 0.47, -0.585, 0.013, 0.013), (0, 0.54, -0.61, 0.012, 0.012)],
           ["Hips", "Tail", "Tail1", "Tail2", "TailTip"], sides=8)
    for i in range(3):
        x = 0.312 + 0.022 * i
        c.spike([(x, 0.4, 0.11), (x + 0.003, 0.345, 0.14), (x + 0.004, 0.29, 0.125)], 0.0145, dark, "LeftHand", True, tip=horn)
        c.spike([(0.103 + 0.026 * i, 0.024, 0.055), (0.102 + 0.028 * i, 0.03, 0.095), (0.101 + 0.029 * i, 0.004, 0.125)], 0.014, horn, "LeftFoot", True)
    c.spike([(0.308, 0.42, 0.1), (0.285, 0.385, 0.135), (0.285, 0.345, 0.145)], 0.013, dark, "LeftHand", True, tip=horn)
    c.eye((0.052, 0.93, 0.187), 0.026, eye, out=(0.35, 0.05, 1), slit=True)
    for i in range(4):
        x = 0.012 + 0.014 * i
        c.spike([(x, 0.868, 0.232 - 0.013 * i), (x, 0.832, 0.234 - 0.013 * i)], 0.0085, BONE_WHITE, "Head", True, sides=4)
    c.spike([(0.022, 0.836, 0.215), (0.024, 0.885, 0.23)], 0.009, BONE_WHITE, "Jaw", True, sides=4)
    c.spike([(0.11, 0.93, 0.09), (0.19, 0.965, 0.05), (0.27, 1.0, -0.01)], 0.042, hide, "Head", True, flat=0.35, tip=dark)
    h, d, g = hexa(hide), hexa(dark), hexa(glow)

    def paint(p, n):
        if p.z > 0.13 and 0.835 < p.y < 0.87 and abs(n.y) > 0.6:
            return hexa("#5a1518")
        crack = abs(math.sin(p.x * 27 + 2.2 * math.sin(p.y * 21)) * math.cos(p.y * 19 + p.z * 13)) < 0.05
        if crack and p.y < 0.86:
            return g
        if n.z > 0.3 and abs(p.x) < 0.085 and 0.42 < p.y < 0.76:
            return mix(h, hexa("#ffffff"), 0.22)
        low = max(0.0, 0.2 - p.y) * 4 + (max(0.0, abs(p.x) - 0.24) * 5 if p.y < 0.7 else 0) + max(0.0, -0.25 - p.z) * 2.5
        return mix(h, d, low + (0.35 if n.z < -0.4 else 0))
    return c, paint, dict(triangles=2300, voxel=0.0105, relax=3)


def imp():
    hide, dark = "#b8452c", "#4a1a1c"
    c, paint, how = _imp("imp", 42, hide, dark, "#ffb347", "#ffe14a", "#2a1c1a")
    c.spike([(0.065, 1.015, 0.1), (0.1, 1.09, 0.105), (0.105, 1.16, 0.07), (0.075, 1.21, 0.02)], 0.032, "#3a2620", "Head", True, 6, tip="#e0c08a")
    c.spike([(0, 0.545, -0.61), (0, 0.6, -0.625), (0, 0.67, -0.6)], 0.04, dark, "TailTip", flat=1.0, sides=4)
    c.pair("Wing", "Chest", (0.05, 0.74, -0.08))
    c.pair("WingElbow", "Wing", (0.2, 0.9, -0.17))
    c.pair("WingTip", "WingElbow", (0.4, 0.86, -0.22), (0.52, 0.7, -0.26))
    s, e, w = (0.05, 0.74, -0.08), (0.2, 0.92, -0.17), (0.41, 0.88, -0.22)
    c.spike([s, tuple((a + b) / 2 for a, b in zip(s, e)), e, (0.21, 0.96, -0.175)], 0.02, dark, "LeftWing", True)
    c.spike([e, tuple((a + b) / 2 for a, b in zip(e, w)), w, (0.44, 0.92, -0.22)], 0.016, dark, "LeftWingElbow", True)
    web = lambda p, n: mix(hexa("#d9602e"), hexa(dark), 0.15 + abs(p.x) * 1.1)  # noqa: E731
    c.sheet([[s, e], [(0.06, 0.58, -0.13), (0.24, 0.58, -0.22)]], web, "LeftWing", True, 0.006)
    c.sheet([[e, w], [(0.24, 0.58, -0.22), (0.4, 0.6, -0.26)]], web, "LeftWingElbow", True, 0.006)
    c.sheet([[w, (0.5, 0.8, -0.25)], [(0.4, 0.6, -0.26), (0.54, 0.62, -0.27)]], web, "LeftWingTip", True, 0.006)
    return c, paint, how


def riftling():
    """What comes out of a rift: an imp's frame, grown through with crystal."""
    hide, dark = "#4b3a6e", "#1f1836"
    c, paint, how = _imp("riftling", 43, hide, dark, "#c77dff", "#f3d9ff", "#8f6ad8")
    shard = lambda a, b, r, bone, both=False: c.spike([a, tuple((x * 0.45 + y * 0.55) for x, y in zip(a, b)), b], r, "#7a4fd0", bone, both, 5, tip="#e6c8ff")  # noqa: E731
    for a, b, r in (((0.0, 1.02, 0.09), (0.0, 1.24, 0.05), 0.034), ((0.06, 1.01, 0.08), (0.12, 1.18, 0.03), 0.028), ((0.1, 0.97, 0.06), (0.21, 1.07, 0.0), 0.024)):
        shard(a, b, r, "Head", a[0] > 0)
    for i, (yy, zz, long) in enumerate(((0.76, -0.05, 0.2), (0.67, -0.09, 0.26), (0.57, -0.11, 0.2), (0.48, -0.12, 0.14))):
        shard((0, yy, zz), (0, yy + long * 0.55, zz - long * 0.85), 0.036, None)
        shard((0.06, yy, zz + 0.02), (0.11, yy + long * 0.42, zz - long * 0.55), 0.026, None, True)
    shard((0.15, 0.76, 0.0), (0.25, 0.9, -0.03), 0.034, "LeftArm", True)
    shard((0.285, 0.6, -0.04), (0.36, 0.67, -0.15), 0.022, "LeftForeArm", True)
    shard((0, 0.54, -0.61), (0, 0.72, -0.62), 0.036, "TailTip")
    return c, paint, how


CREATURES = {"viper": viper, "cobra": cobra, "horned_serpent": horned_serpent, "bog_serpent": bog_serpent, "basilisk": basilisk, "harpy": harpy,
             "thunderhawk": thunderhawk, "heron": heron, "ghoul": ghoul, "imp": imp, "riftling": riftling}


def main():
    names = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    OUT.mkdir(parents=True, exist_ok=True)
    for name, build in CREATURES.items():
        if names and name not in names:
            continue
        clear()
        c, paint, how = build()
        arm, body = c.make(paint, **how)
        export(OUT / f"{name}.glb", [arm, body])
        print(f"[beasts] {name}: {len(body.data.polygons)} triangles, {len(c.bones)} bones")


if __name__ == "__main__":
    main()
