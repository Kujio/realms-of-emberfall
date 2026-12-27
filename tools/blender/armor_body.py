"""Phase 73: the rest of the armour: chests, sleeves, bracers and leggings of every kind, and what is worn on the back.
Used by tools/blender/build_armor.py; the shapes and sockets are those of armor_parts.py. Runs inside Blender."""
import math

from mathutils import Vector

from armor_parts import GEM, MAIN, SECOND, SOFT, STRAP, TRIM, Part  # noqa: F401  (GEM: the slot Part.gem paints)


def polar(a, y, r):
    return Vector((math.cos(math.radians(a)) * r, y, math.sin(math.radians(a)) * r))


def links(i, j):
    return MAIN, (1.12, 0.8, 0.96)[(i + 2 * j) % 3]


def folds(slot, deep=0.14):
    return lambda i, j: (slot, 0.92 + deep * (j % 2))


# ------------------------------------------------------------------------------------------------ chests
# Round the trunk: y 0 above the belt, 1 the root of the neck; angle 90 is ahead, 270 behind, 0 the left arm.

def spread(y, low=80, high=50):
    """How far a chest piece reaches round to the side at height y: whole below the arms, narrow between them."""
    t = min(1.0, max(0.0, (y - 0.42) / 0.26))
    return low + (high - low) * t


def front(p, slot, mid=90, n=8, y0=0.0, y1=0.96, swell=0.16, r=1.07, low=80, high=50, look=None, keel=0.0, dip=0.0):
    """One half of a cuirass. `swell` rounds it out at the breast, `keel` draws its middle to a ridge, `dip` cuts the neck."""
    ys = [y0 + (y1 - y0) * t for t in (0.0, 0.16, 0.36, 0.56, 0.76, 0.9, 1.0)]
    rows = []
    for y in ys:
        s = spread(y, low, high)
        row = []
        for j in range(n + 1):
            t = 2 * j / n - 1
            out = swell * math.exp(-((y - 0.6) / 0.24) ** 2) * (1 - 0.55 * t * t) + keel * max(0.0, 1 - abs(t) * 2.4) * (1 - 0.5 * y)
            row.append(polar(mid + s * t, y - (dip * (1 - abs(t)) if y > 0.85 else 0.0), r + out))
        rows.append(row)
    p.grid(rows, slot, False, look, "axis")
    return rows


def border(rows):
    """The line round a half: up one side, over the top, down the other and along the foot."""
    return [r[0] for r in rows] + rows[-1][1:-1] + [r[-1] for r in reversed(rows)] + list(reversed(rows[0][1:-1]))


def braces(p, slot, wide=0.3, r=1.0, trim=None):
    """What joins the halves over each shoulder, beside the neck."""
    for side in (1, -1):
        rows = []
        for k in range(7):
            a = 62 - 124 * k / 6
            lift = 0.09 * (1 - (abs(a) / 62) ** 2)
            line = []
            for rr in (r - wide, r):
                at = polar(a, 0.97 + lift - (0.06 if rr == r else 0.0), rr + 0.05)
                line.append(Vector((at.x * side, at.y, at.z)))
            rows.append(line)
        p.grid(rows, slot, False, None, (0, 0.4, 0))
        if trim is not None:
            p.rim([row[1] for row in rows], 0.03, trim, sides=3)


def sides(p, slot, ys, trim=TRIM):
    """Straps that close the halves under each arm."""
    for a in (0, 180):
        for y in ys:
            p.plate(a, 34, y - 0.045, y + 0.045, 1.1, 1.1, slot, n=2, thick=0.03)
            at, d = p.at(a, y, 1.14)
            p.stud(at, d, 0.05, 0.05, trim)


def collar(p, slot, high=0.2, gap=34, r=0.62, trim=TRIM):
    """A band that stands up round the neck, open ahead."""
    rows = []
    for y, rr in ((1.0, r), (1.0 + high * 0.6, r * 1.04), (1.0 + high, r * 1.16)):
        rows.append([polar(90 + gap + (360 - 2 * gap) * j / 14, y, rr) for j in range(15)])
    p.grid(rows, slot, False, None, "axis")
    p.rim(rows[-1], 0.03, trim, sides=3)
    return rows


def chest_cloth(g):
    p = Part("chest")
    # A yoke over the shoulders, with a point ahead that grows longer from grade to grade.
    deep = {1: 0.62, 2: 0.45, 3: 0.3, 4: 0.18}[g]
    for mid in (90, 270):
        n = 8
        rows = []
        for k, y in enumerate((0.0, 0.5, 1.0)):
            row = []
            for j in range(n + 1):
                t = 2 * j / n - 1
                foot = (deep if mid == 90 else min(0.62, deep + 0.2)) + 0.3 * abs(t)
                row.append(polar(mid + 54 * t, foot + (0.96 - foot) * y, 1.08 + 0.05 * math.sin(math.pi * y)))
            rows.append(row)
        p.grid(rows, SECOND, False, folds(SECOND), "axis")
        p.rim(rows[0], 0.035, TRIM if g > 1 else STRAP, sides=3)
    braces(p, SECOND, 0.34, trim=TRIM if g > 1 else None)
    if g == 1:  # laces
        for k in range(3):
            y = 0.72 + 0.08 * k
            p.sweep([(*polar(84, y, 1.16), 0.018), (*polar(96, y + 0.05, 1.16), 0.018)], STRAP, 3)
            p.sweep([(*polar(96, y, 1.16), 0.018), (*polar(84, y + 0.05, 1.16), 0.018)], STRAP, 3)
        return [p]
    # Two bands that hang from it down the front.
    for s in (-1, 1):
        rows = [[polar(90 + s * (a + 7 * w), y, 1.09 + 0.03 * (y > 0.4)) for w in (-1, 0, 1)] for y, a in ((0.0, 15), (0.3, 16), (0.6, 19), (0.95, 30))]
        p.grid(rows, MAIN, False, None, "axis")
        for w in (0, 2):
            p.rim([r[w] for r in rows], 0.024, TRIM, sides=3)
    if g >= 3:
        collar(p, MAIN, 0.2 if g == 3 else 0.42, 40, 0.66)
        at, d = p.at(90, deep + 0.16, 1.2)
        p.gem(at, d, 0.1 if g == 3 else 0.14)
    if g == 4:
        for s in (-1, 1):  # rays of gold about the stone
            for k in range(3):
                a = 90 + s * (13 + 11 * k)
                p.sweep([(*polar(90 + s * 8, 0.34 + 0.03 * k, 1.17), 0.03), (*polar(a, 0.45 + 0.13 * k, 1.17), 0.028), (*polar(a + s * 5, 0.54 + 0.17 * k, 1.16), 0.0)], TRIM, 4)
    return [p]


def chest_leather(g):
    p = Part("chest")
    panel = folds(MAIN, 0.1)
    a = front(p, MAIN, swell=0.12, look=panel)
    b = front(p, MAIN, 270, swell=0.06, look=panel)
    for rows in (a, b):
        p.rim(border(rows), 0.028, STRAP if g < 3 else TRIM, True, 3)
    braces(p, STRAP, 0.24, trim=None)
    sides(p, STRAP, (0.12, 0.34))
    for k in range(3 if g == 1 else 4):  # laced up the front
        y = 0.2 + 0.16 * k
        r = 1.17 + 0.1 * math.exp(-((y - 0.6) / 0.24) ** 2)
        for s in (-1, 1):
            p.sweep([(*polar(90 + s * 6, y, r), 0.02), (*polar(90 - s * 6, y + 0.1, r), 0.02)], STRAP, 3)
    if g >= 2:  # stiff pads on the breast, studded
        for s in (-1, 1):
            p.plate(90 + s * 29, 34, 0.42, 0.82, 1.2, 1.18, SECOND, tip=0.06, n=3, thick=0.05, trim=STRAP if g == 2 else TRIM)
            for y, w in ((0.5, 0), (0.62, -8), (0.62, 8), (0.74, 0)):
                at, d = p.at(90 + s * 29 + w, y, 1.27)
                p.stud(at, d, 0.036, 0.05, TRIM)
    if g >= 3:  # a strap across, and fur about the neck
        p.sweep([(*polar(42, 0.9, 1.16), 0.055), (*polar(66, 0.66, 1.3), 0.06), (*polar(96, 0.4, 1.28), 0.06), (*polar(130, 0.16, 1.16), 0.055)], STRAP, 4, flat=0.5)
        for k in range(13):
            t = 90 + 34 + (360 - 68) * k / 12
            p.sweep([(*polar(t, 0.98, 0.66), 0.13), (*polar(t, 1.09, 0.84), 0.11), (*polar(t, 1.0, 1.06), 0.0)], SOFT, 4, 0.88 + 0.16 * (k % 2))
    if g == 4:
        for k, a in enumerate((52, 66, 80, 100, 114, 128)):  # a row of claws under the fur
            y = 0.86 - 0.05 * (2.5 - abs(k - 2.5))
            p.sweep([(*polar(a, y, 1.14), 0.045), (*polar(a, y - 0.09, 1.24), 0.036), (*polar(a, y - 0.19, 1.27), 0.0)], TRIM, 4)
        at, d = p.at(90, 0.3, 1.2)
        p.gem(at, d, 0.1)
    return [p]


def chest_chain(g):
    p = Part("chest")
    for mid in (90, 270):
        rows = front(p, MAIN, mid, 12, swell=0.07, r=1.05, low=90, high=54, look=links)
        p.rim(border(rows)[len(rows):-len(rows)], 0.022, STRAP if g < 3 else TRIM, sides=3)
    braces(p, MAIN, 0.34, trim=STRAP if g < 3 else TRIM)
    if g == 1:
        p.lathe([(0.02, 1.08), (0.03, 1.14), (0.1, 1.14), (0.11, 1.08)], STRAP, 18)
        return [p]
    # Plates laced to the mail: a pair on the breast, then hoops under them, then a gorget.
    for s in (-1, 1):
        p.plate(90 + s * 27, 40, 0.46, 0.84, 1.2, 1.17, SECOND, tip=0.05, n=3, thick=0.05, trim=TRIM)
    if g >= 3:
        for k in range(2):
            p.plate(90, 92 - 8 * k, 0.24 - 0.17 * k, 0.4 - 0.17 * k, 1.2, 1.18, SECOND, n=5, thick=0.045, trim=TRIM, shade=1.0 - 0.08 * k)
        collar(p, SECOND, 0.18, 30, 0.64)
        at, d = p.at(90, 0.62, 1.25)
        p.stud(at, d, 0.12, 0.09, TRIM, 8) if g == 3 else p.gem(at, d, 0.12)
        p.plate(270, 70, 0.4, 0.86, 1.16, 1.12, SECOND, n=4, thick=0.05, trim=TRIM)
    if g == 4:  # wings spread from the stone
        for s in (-1, 1):
            for k in range(4):
                root, tip = polar(90 + s * 9, 0.63 + 0.02 * k, 1.27), polar(90 + s * (50 - 6 * k), 0.68 + 0.09 * k, 1.27)
                mid = (root + tip) / 2 + Vector((0, 0.03, 0.03))
                p.sweep([(*root, 0.035), (*mid, 0.032), (*tip, 0.0)], TRIM, 4)
    return [p]


def chest_plate(g):
    p = Part("chest")
    sheen = lambda i, j: (MAIN, 0.95 + 0.09 * (j % 2))  # noqa: E731
    keel = {1: 0.0, 2: 0.07, 3: 0.09, 4: 0.12}[g]
    a = front(p, MAIN, swell=0.2 if g > 1 else 0.16, r=1.1, look=sheen, keel=keel, dip=0.05)
    b = front(p, MAIN, 270, swell=0.1, r=1.09, look=sheen)
    edge = SECOND if g == 1 else TRIM
    for rows in (a, b):
        p.rim(border(rows), 0.032, edge, True, 3)
    braces(p, SECOND if g > 1 else STRAP, 0.28, trim=TRIM if g > 2 else None)
    sides(p, STRAP, (0.14, 0.34), SECOND if g == 1 else TRIM)
    if g == 1:
        for s in (-1, 1):
            for y in (0.12, 0.84):
                at, d = p.at(90 + s * 40, y, 1.13)
                p.stud(at, d, 0.05, 0.05, SECOND)
        return [p]
    for k in range(1 if g == 2 else 2):  # the belly, in hoops
        p.plate(90, 118 - 10 * k, 0.03 + 0.15 * k, 0.21 + 0.15 * k, 1.2 + 0.03 * k, 1.18 + 0.03 * k, SECOND, n=6, thick=0.045, trim=TRIM if g > 2 else None, tip=0.03)
    if g >= 3:  # a raised breast, with a line of gold about it
        for s in (-1, 1):
            p.plate(90 + s * 26, 40, 0.44, 0.86, 1.36, 1.22, MAIN, tip=0.06, n=3, thick=0.05, trim=TRIM, shade=1.04)
        collar(p, SECOND, 0.24 if g == 3 else 0.36, 28, 0.66)
        p.plate(270, 26, 0.12, 0.88, 1.2, 1.2, SECOND, n=2, thick=0.05, trim=TRIM)
    else:
        p.sweep([(*polar(90, 0.24, 1.22), 0.03), (*polar(90, 0.6, 1.36), 0.036), (*polar(90, 0.88, 1.2), 0.03)], TRIM, 4)
    if g >= 3:
        at, d = p.at(90, 0.68, 1.36)
        if g == 3:
            p.stud(at, d, 0.13, 0.1, TRIM, 6)
        else:
            p.gem(at, d, 0.14)
            for s in (-1, 1):  # horns of gold that hold the stone
                p.sweep([(*polar(90 + s * 5, 0.52, 1.36), 0.05), (*polar(90 + s * 18, 0.62, 1.42), 0.045), (*polar(90 + s * 24, 0.8, 1.36), 0.036), (*polar(90 + s * 20, 0.96, 1.26), 0.0)], TRIM, 4)
    return [p]


# ------------------------------------------------------------------------------------------------ sleeves
# Upper arm: y 0 below the shoulder, 1 the elbow; +x the outside of a hanging arm. The sleeve itself is cut from the body.

def elbow(p, slot, trim, k=1.0, spike=0.0):
    rows = []
    for y, r, wide in ((0.8, 1.2, 96), (0.98, 1.42 * k, 118), (1.16, 1.2, 96)):
        rows.append([polar(-wide / 2 + wide * j / 4, y, r) for j in range(5)])
    p.grid(rows, slot, False, None, "axis")
    for r in (rows[0], rows[-1]):
        p.rim(r, 0.06, trim, sides=3)
    if spike:
        p.sweep([(*polar(0, 0.98, 1.36 * k), 0.2), (*polar(0, 1.04, 1.36 * k + spike * 0.6), 0.12), (*polar(0, 1.12, 1.36 * k + spike), 0.0)], TRIM, 5)


def arms_cloth(g):
    p = Part("upper")
    if g == 1:
        p.lathe([(0.78, 1.06), (0.8, 1.2), (0.92, 1.2), (0.94, 1.06)], SECOND, 10)
        return [p]
    rows = p.lathe([(0.0, 1.1), (0.2, 1.32), (0.45, 1.36), (0.66, 1.2), (0.74, 1.08)], MAIN if g == 2 else SECOND, 12, look=folds(MAIN if g == 2 else SECOND, 0.18))
    p.lathe([(0.7, 1.08), (0.72, 1.24), (0.82, 1.24), (0.84, 1.08)], TRIM, 12)
    if g >= 3:
        for a in range(0, 360, 60):  # bands down the puffed sleeve
            p.sweep([(*polar(a, 0.02, 1.14), 0.05), (*polar(a, 0.2, 1.36), 0.05), (*polar(a, 0.45, 1.4), 0.05), (*polar(a, 0.7, 1.2), 0.05)], TRIM, 3)
    if g == 4:
        at, d = p.at(0, 0.77, 1.26)
        p.gem(at, d, 0.2)
        p.rim(rows[0], 0.08, TRIM, True, 3)
    return [p]


def arms_leather(g):
    p = Part("upper")
    p.lathe([(0.5, 1.06), (0.52, 1.2), (0.64, 1.2), (0.66, 1.06)], STRAP, 10)
    at, d = p.at(0, 0.58, 1.2)
    p.stud(at, d, 0.14, 0.1, TRIM)
    if g >= 2:
        p.plate(0, 130, 0.02, 0.48, 1.2, 1.24, SECOND, n=4, thick=0.08, trim=STRAP)
        for a in (-40, 0, 40):
            at, d = p.at(a, 0.24, 1.3)
            p.stud(at, d, 0.1, 0.1, TRIM)
    if g >= 3:
        elbow(p, SECOND, STRAP, 1.0, 0.8 if g == 4 else 0.0)
    if g == 4:
        for y in (0.1, 0.3):
            p.sweep([(*polar(0, y, 1.26), 0.18), (*polar(0, y - 0.03, 1.75), 0.1), (*polar(0, y - 0.1, 2.05), 0.0)], TRIM, 4)
    return [p]


def arms_chain(g):
    p = Part("upper")
    low = {1: 0.6, 2: 0.78, 3: 0.86, 4: 0.86}[g]
    rows = p.lathe([(low * k / 5, 1.12 + 0.02 * k) for k in range(6)], MAIN, 12, look=links)
    p.rim(rows[-1], 0.06, STRAP if g < 3 else TRIM, True, 3)
    if g >= 2:
        p.plate(0, 110, 0.12, 0.56, 1.32, 1.28, SECOND, n=4, thick=0.08, trim=TRIM, tip=0.0)
    if g >= 3:
        elbow(p, SECOND, TRIM)
    if g == 4:
        at, d = p.at(0, 0.36, 1.4)
        p.gem(at, d, 0.2)
    return [p]


def arms_plate(g):
    p = Part("upper")
    p.lathe([(0.02, 1.16), (0.3, 1.24), (0.62, 1.18), (0.7, 1.14)], MAIN, 12, look=lambda i, j: (MAIN, 0.95 + 0.09 * (j % 2)))
    for y in (0.04, 0.68):
        p.lathe([(y - 0.04, 1.12), (y - 0.03, 1.28), (y + 0.03, 1.28), (y + 0.04, 1.12)], SECOND if g < 3 else TRIM, 12)
    elbow(p, SECOND if g > 1 else MAIN, SECOND if g == 1 else TRIM, 1.0 if g < 3 else 1.1, 0.9 if g == 4 else 0.0)
    if g >= 2:
        p.sweep([(*polar(0, 0.08, 1.28), 0.07), (*polar(0, 0.34, 1.34), 0.09), (*polar(0, 0.64, 1.28), 0.07)], TRIM if g > 2 else SECOND, 4)
    if g >= 3:  # a fan beside the elbow
        for s in (-1, 1):
            p.blade([polar(s * 58, 0.86, 1.2), polar(s * 60, 0.84, 1.75), polar(s * 58, 1.0, 1.95), polar(s * 60, 1.14, 1.75), polar(s * 58, 1.12, 1.2)], SECOND, 0.05, (0, 0, 1), ridge=0.1)
    if g == 4:
        at, d = p.at(0, 0.36, 1.36)
        p.gem(at, d, 0.2)
    return [p]


# ------------------------------------------------------------------------------------------------ bracers
# Forearm: y 0 below the elbow, 1 above the glove's cuff; +x the back of the arm.

def wrist_cloth(g):
    p = Part("fore")
    for k in range(3 if g < 3 else 2):
        y = 0.3 + 0.24 * k
        p.lathe([(y - 0.11, 1.05), (y, 1.17), (y + 0.11, 1.05)], MAIN if k % 2 == 0 else SECOND, 10, look=folds(MAIN if k % 2 == 0 else SECOND))
    if g >= 2:
        p.lathe([(0.8, 1.06), (0.82, 1.26), (0.94, 1.26), (0.96, 1.06)], TRIM, 12)
    if g >= 3:
        p.lathe([(0.02, 1.06), (0.04, 1.28), (0.14, 1.28), (0.16, 1.06)], TRIM, 12)
        at, d = p.at(0, 0.5, 1.2)
        p.gem(at, d, 0.2 if g == 3 else 0.28)
    if g == 4:
        for s in (-1, 1):
            p.sweep([(*polar(s * 20, 0.14, 1.26), 0.06), (*polar(s * 44, 0.48, 1.26), 0.06), (*polar(s * 20, 0.84, 1.26), 0.06)], TRIM, 4)
    return [p]


def wrist_leather(g):
    p = Part("fore")
    rows = p.lathe([(0.12, 1.14), (0.5, 1.12), (0.92, 1.12)], MAIN, 10, look=folds(MAIN, 0.1))
    for r in (rows[0], rows[-1]):
        p.rim(r, 0.07, STRAP if g < 3 else TRIM, True, 3)
    for y in (0.34, 0.7):
        p.lathe([(y - 0.05, 1.1), (y - 0.04, 1.22), (y + 0.04, 1.22), (y + 0.05, 1.1)], STRAP, 10)
        at, d = p.at(180, y, 1.22)
        p.stud(at, d, 0.13, 0.1, TRIM)
    if g >= 2:
        p.plate(0, 100, 0.16, 0.88, 1.28, 1.28, SECOND, n=4, thick=0.07, trim=TRIM if g > 2 else STRAP)
    if g >= 3:
        for y in (0.3, 0.52, 0.74):
            p.stud(polar(0, y, 1.36), (1, 0, 0), 0.12, 0.14 if g == 3 else 0.5, TRIM)
    return [p]


def wrist_chain(g):
    p = Part("fore")
    rows = p.lathe([(0.1 + 0.2 * k, 1.14) for k in range(5)], MAIN, 12, look=links)
    for r in (rows[0], rows[-1]):
        p.rim(r, 0.07, STRAP if g < 3 else TRIM, True, 3)
    if g >= 2:
        p.plate(0, 96, 0.18, 0.84, 1.28, 1.28, SECOND, n=4, thick=0.07, trim=TRIM)
    if g >= 3:
        at, d = p.at(0, 0.5, 1.36)
        p.stud(at, d, 0.22, 0.14, TRIM, 6) if g == 3 else p.gem(at, d, 0.24)
    return [p]


def wrist_plate(g):
    p = Part("fore")
    p.lathe([(0.04, 1.32), (0.3, 1.2), (0.7, 1.16), (0.96, 1.18)], MAIN, 12, look=lambda i, j: (MAIN, 0.95 + 0.09 * (j % 2)))
    for y, r in ((0.05, 1.3), (0.94, 1.18)):
        p.lathe([(y - 0.05, r - 0.04), (y - 0.04, r + 0.1), (y + 0.04, r + 0.1), (y + 0.05, r - 0.04)], SECOND if g == 1 else TRIM, 12)
    if g >= 2:
        p.plate(0, 80, 0.14, 0.86, 1.36, 1.3, SECOND, n=3, thick=0.08, trim=TRIM if g > 2 else None)
    if g >= 3:
        p.sweep([(*polar(0, 0.1, 1.46), 0.07), (*polar(0, 0.5, 1.5), 0.09), (*polar(0, 0.88, 1.4), 0.07)], TRIM, 4)
    if g == 4:
        at, d = p.at(0, 0.5, 1.52)
        p.gem(at, d, 0.22)
        for s in (-1, 1):  # fins that sweep back to the elbow
            p.blade([polar(s * 52, 0.8, 1.2), polar(s * 52, 0.36, 1.5), polar(s * 52, -0.3, 1.95), polar(s * 52, 0.1, 1.3)], SECOND, 0.05, (0, 0, 1), ridge=0.09)
    return [p]


# ------------------------------------------------------------------------------------------------ leggings
# Thigh: y 0 the knee, 1 the hip (or where a skirt hides it); +x outward, +z ahead. The cloth itself is cut from the body.

def cop(p, slot, trim, k=1.0, spike=0.0):
    rows = []
    for y, r, wide in ((-0.1, 1.2, 84), (0.06, 1.34 * k, 104), (0.22, 1.18, 90)):
        rows.append([polar(90 - wide / 2 + wide * j / 4, y, r) for j in range(5)])
    p.grid(rows, slot, False, None, "axis")
    for r in (rows[0], rows[-1]):
        p.rim(r, 0.05, trim, sides=3)
    if spike:
        p.sweep([(*polar(90, 0.06, 1.3 * k), 0.16), (*polar(90, 0.09, 1.3 * k + spike * 0.6), 0.1), (*polar(90, 0.14, 1.3 * k + spike), 0.0)], TRIM, 5)


def legs_cloth(g):
    p = Part("thigh")
    if g == 1:
        p.lathe([(0.02, 1.05), (0.06, 1.15), (0.14, 1.05)], SECOND, 10)
        return [p]
    p.lathe([(0.0, 1.06), (0.02, 1.18), (0.12, 1.18), (0.14, 1.06)], TRIM if g > 2 else SECOND, 12)
    for a in ((0,) if g == 2 else (-16, 16)):  # a stripe down the outside
        p.sweep([(*polar(a, 0.1, 1.09), 0.05), (*polar(a, 0.5, 1.08), 0.05), (*polar(a, 1.0, 1.07), 0.05)], TRIM, 3)
    if g >= 3:
        for y in (0.4, 0.66, 0.92):
            at, d = p.at(0, y, 1.08)
            p.gem(at, d, 0.09 if g == 3 else 0.12)
    return [p]


def legs_leather(g):
    p = Part("thigh")
    p.lathe([(0.52, 1.05), (0.53, 1.17), (0.63, 1.17), (0.64, 1.05)], STRAP, 12)
    at, d = p.at(20, 0.58, 1.17)
    p.stud(at, d, 0.1, 0.08, TRIM)
    if g >= 2:
        p.plate(60, 130, 0.26, 0.98, 1.16, 1.14, SECOND, n=4, thick=0.06, trim=STRAP if g == 2 else TRIM, tip=0.08)
        for a, y in ((30, 0.46), (60, 0.42), (90, 0.46), (40, 0.76), (80, 0.76)):
            at, d = p.at(a, y, 1.21)
            p.stud(at, d, 0.06, 0.07, TRIM)
    cop(p, SECOND if g > 1 else MAIN, STRAP, 1.0, 0.0 if g < 4 else 0.6)
    if g >= 3:
        for k in range(5):  # hide at the hip
            a = -20 + 32 * k
            p.sweep([(*polar(a, 1.02, 1.1), 0.18), (*polar(a, 0.9, 1.3), 0.14), (*polar(a, 0.74, 1.32), 0.0)], SOFT, 4, 0.9 + 0.14 * (k % 2))
    return [p]


def legs_chain(g):
    p = Part("thigh")
    rows = p.lathe([(0.1 + 0.18 * k, 1.1 + 0.005 * k) for k in range(6)], MAIN, 14, look=links)
    p.rim(rows[0], 0.045, STRAP if g < 3 else TRIM, True, 3)
    if g >= 2:
        cop(p, SECOND, TRIM)
    if g >= 3:
        p.plate(66, 110, 0.36, 0.92, 1.24, 1.22, SECOND, n=4, thick=0.06, trim=TRIM, tip=0.1)
    if g == 4:
        at, d = p.at(66, 0.64, 1.32)
        p.gem(at, d, 0.13)
    return [p]


def legs_plate(g):
    p = Part("thigh")
    p.plate(72, 210, 0.2, 1.0, 1.16, 1.15, MAIN, n=8, thick=0.06, trim=SECOND if g == 1 else TRIM)
    cop(p, SECOND if g > 1 else MAIN, SECOND if g == 1 else TRIM, 1.0 if g < 4 else 1.08, 0.7 if g == 4 else 0.0)
    if g == 1:
        return [p]
    p.sweep([(*polar(90, 0.24, 1.2), 0.05), (*polar(90, 0.6, 1.26), 0.06), (*polar(90, 0.98, 1.2), 0.05)], SECOND if g == 2 else TRIM, 4)
    if g >= 3:
        p.plate(14, 74, 0.34, 0.94, 1.28, 1.26, SECOND, n=3, thick=0.06, trim=TRIM, tip=0.1)
    if g == 4:
        at, d = p.at(14, 0.66, 1.36)
        p.gem(at, d, 0.13)
    return [p]


# ------------------------------------------------------------------------------------------------ cloaks and shawls
# Round everything from the hem (y 0) to the root of the neck (1); angle 270 is behind. It hangs, so nothing holds its sides.

LOW = 0.15  # (this tube is some seven times as tall as it is wide: what keeps a stone round on it)


def cloth_round(p, slot, y0, n=18, r=1.05, look=None, hem=None, flare=0.35, wrap=0.0):
    """The cloth itself: over the shoulders at the top, then only behind. `hem(t)` lowers its foot, t -1..1 across."""
    rows = []
    for y, half in ((1.02, 128), (0.955, 126), (0.89, 108), (0.82, 92), (0.7, 84), (0.56, 80), (0.4, 78), (0.24, 78), (0.1, 78), (0.0, 78)):
        if y < y0 and rows and rows[-1][0] <= y0 + 1e-6:
            break
        at = max(y, y0)
        down = 1 - at
        row = []
        for j in range(n + 1):
            t = 2 * j / n - 1
            wave = 0.05 + flare * down * 0.55
            rr = r + (0.0 if at > 0.9 else wave * (0.5 + 0.5 * math.cos(math.pi * j)) + flare * down * 0.4)
            if at > 0.99:
                rr = 0.66
            foot = hem(t) if hem and at <= y0 + 1e-6 else 0.0
            row.append(polar(270 + (half + wrap * (1 - down)) * t, at - foot, rr))
        rows.append((at, row))
    lines = [row for _y, row in rows]
    p.grid(lines, slot, False, look, "axis")
    return lines


def clasp(p, g, y=0.95, r=1.08):
    ends = (polar(142, y, r + 0.08), polar(38, y, r + 0.08))
    r += 0.16  # (over what is worn on the chest)
    for drop, thick in (((0.045, 0.05),) if g <= 2 else ((0.025, 0.035), (0.055, 0.035))):
        way = [ends[0], polar(116, y - drop * 0.75, r + 0.1), polar(90, y - drop, r + 0.12), polar(64, y - drop * 0.75, r + 0.1), ends[1]]
        rows = []
        for j, at in enumerate(way):  # (a cord, as flat as this tall tube asks for)
            out = Vector((at.x, 0, at.z)).normalized()
            rows.append([at + (out * math.cos(math.tau * s / 4) + Vector((0, LOW, 0)) * math.sin(math.tau * s / 4)) * thick for s in range(4)])
        for a, b, m in zip(rows, rows[1:], range(len(way) - 1)):
            mid = (way[m] + way[m + 1]) / 2
            for s in range(4):
                p.face([a[s], a[(s + 1) % 4], b[(s + 1) % 4], b[s]], STRAP if g == 1 else TRIM, 1.0, mid)
    for e in ends:
        way = Vector((e.x, 0.1, e.z))
        p.gem(e, way, 0.11, tall=LOW) if g >= 3 else p.stud(e, way, 0.1, 0.07, TRIM if g > 1 else STRAP, 6)


def ruff(p, slot, big=1.0):
    """Fur or feathers about the neck and shoulders."""
    for k in range(17):
        a = 270 - 132 + 264 * k / 16
        p.sweep([(*polar(a, 1.0, 0.72), 0.2 * big), (*polar(a, 1.005 + 0.03 * big, 1.0), 0.18 * big), (*polar(a, 0.93, 1.24), 0.12 * big), (*polar(a, 0.87, 1.3), 0.0)], slot, 4, 0.86 + 0.16 * (k % 2))


def back_cloak(g):
    p = Part("cloak")
    tooth = {1: None, 2: None, 3: lambda t: 0.03 * (1 - abs(t)), 4: lambda t: 0.035 * (round((t + 1) * 9) % 2)}[g]
    rows = cloth_round(p, MAIN, 0.0 if g > 1 else 0.1, look=folds(MAIN, 0.16), hem=tooth)
    if g >= 2:  # a border along the hem and up both edges
        p.rim(rows[-1], 0.05, TRIM if g > 2 else SECOND, sides=3)
        for j in (0, -1):
            p.rim([r[j] for r in rows[1:]], 0.045, TRIM if g > 2 else SECOND, sides=3)
    if g == 3:  # a second, shorter cloth over the shoulders
        top = cloth_round(p, SECOND, 0.66, r=1.17, flare=0.3, look=folds(SECOND), hem=lambda t: 0.05 * (1 - abs(t)))
        p.rim(top[-1], 0.045, TRIM, sides=3)
    if g == 4:
        ruff(p, SOFT, 1.1)
        for s in (-1, 1):
            p.sweep([(*polar(270 + s * 30, 0.78, 1.42), 0.05), (*polar(270 + s * 12, 0.62, 1.44), 0.05), (*polar(270 + s * 30, 0.46, 1.5), 0.05), (*polar(270, 0.3, 1.56), 0.0)], TRIM, 4)
        at, d = p.at(270, 0.62, 1.44)
        p.gem(at, d, 0.16, tall=1.6 * LOW)
    clasp(p, g)
    return [p]


def back_shawl(g):
    p = Part("cloak")
    foot = {1: 0.62, 2: 0.56, 3: 0.5, 4: 0.44}[g]
    rows = cloth_round(p, MAIN, foot, r=1.08, flare=0.3, look=folds(MAIN, 0.16), hem=lambda t: 0.14 * (1 - abs(t)), wrap=8)
    p.rim(rows[-1], 0.045, SECOND if g == 1 else TRIM, sides=3)
    if g >= 2:  # a fringe
        for j, at in enumerate(rows[-1]):
            p.sweep([(*at, 0.035), (*(at * 1.01 + Vector((0, -0.05, 0))), 0.03), (*(at * 1.01 + Vector((0, -0.085, 0))), 0.0)], SECOND if j % 2 else TRIM, 3)
    if g >= 3:
        top = cloth_round(p, SECOND, 0.76, r=1.2, flare=0.3, look=folds(SECOND), hem=lambda t: 0.07 * (1 - abs(t)), wrap=8)
        p.rim(top[-1], 0.04, TRIM, sides=3)
    if g == 4:
        for t in (-0.6, -0.3, 0.0, 0.3, 0.6):
            at, d = p.at(270 + 84 * t, 0.7 - 0.06 * (1 - abs(t)), 1.36)
            p.gem(at, d, 0.1, tall=1.4 * LOW)
    clasp(p, g)
    return [p]


BODY = {
    "cloth": {"chest": chest_cloth, "arms": arms_cloth, "wrist": wrist_cloth, "legs": legs_cloth},
    "leather": {"chest": chest_leather, "arms": arms_leather, "wrist": wrist_leather, "legs": legs_leather},
    "chain": {"chest": chest_chain, "arms": arms_chain, "wrist": wrist_chain, "legs": legs_chain},
    "plate": {"chest": chest_plate, "arms": arms_plate, "wrist": wrist_plate, "legs": legs_plate},
    "cloak": {"back": back_cloak},
    "shawl": {"back": back_shawl},
}
# The palette slot the cloth of a sleeve or a legging is painted in.
CLOTH = {"cloth": MAIN, "leather": MAIN, "chain": STRAP, "plate": STRAP}
