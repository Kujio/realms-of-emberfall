"""Phase 75: what is worn on the face: veils and half-masks, each in four grades. Used by build_armor.py inside Blender.

The "mask" socket is a tube round the head (tools/gen_looks.py mask_socket measures one for every face): y 0 lies under the
chin, 0.25 at the mouth, 0.5 at the eyes, 1 at the top of the forehead. An angle here goes from straight ahead (0) to the
ears (90). The eyes are drawn at 30 degrees; the client moves them to where the face has them."""
import math

from mathutils import Vector

from armor_parts import GEM, MAIN, SECOND, SOFT, STRAP, TRIM, Part

EYE = (30.0, 0.5)


def on(a, y, r=1.06):
    t = math.radians(a)
    return Vector((math.sin(t) * r, y, math.cos(t) * r))


def out(a, up=0.0):
    t = math.radians(a)
    return Vector((math.sin(t), up, math.cos(t)))


def ribbon(p, y0, y1, slot, a0=70, r=1.05, dip=0.0):
    """A band from temple to temple behind the head."""
    n = 14
    rows = [[on(a0 + (360 - 2 * a0) * s / n, y - dip * math.sin(math.pi * s / n), r) for s in range(n + 1)] for y in (y0, y1)]
    p.grid(rows, slot, False, away="axis")


def cloth(p, slot, top, foot, wide, r=(1.07, 1.12), look=None, n=20, folds=0.0):
    """A cloth before the face: top(t) and foot(t) give the height of its edges, t -1..1 from side to side."""
    rows = []
    for i in range(7):
        k = i / 6
        line = []
        for s in range(n + 1):
            t = 2 * s / n - 1
            y = top(t) + (foot(t) - top(t)) * k
            line.append(on(t * wide, y, r[0] + (r[1] - r[0]) * k + folds * k * (s % 2)))
        rows.append(line)
    p.grid(rows, slot, False, look or (lambda i, j: (slot, 0.92 + 0.13 * (j % 2))), away="axis")
    return rows


def veil(g):
    p = Part("mask")
    brow = lambda t: 0.40 + 0.045 * abs(t) - 0.02 * (1 - abs(t))  # noqa: E731  (over the nose, under the eyes)
    if g == 1:  # a kerchief, tied behind
        rows = cloth(p, MAIN, brow, lambda t: -0.02 - 0.16 * (1 - abs(t)), 104, (1.07, 1.14))
        ribbon(p, 0.33, 0.45, MAIN, 102, 1.07)
        for s in (-1, 1):
            p.blade([on(180 - s * 3, 0.42, 1.16), on(180 - s * 16, 0.34, 1.3), on(180 - s * 20, 0.02, 1.36), on(180 - s * 5, 0.08, 1.3)], MAIN, 0.02, (0, 0, -1), ridge=0.05)
        p.hull([on(180 + a, y, r) for a in (-6, 6) for y in (0.34, 0.44) for r in (1.08, 1.24)], SECOND)
    elif g == 2:  # pleats under a border
        rows = cloth(p, MAIN, brow, lambda t: -0.10 - 0.05 * (round((t + 1) * 10) % 2), 100, (1.07, 1.24), folds=0.05)
        p.rim(rows[-1], 0.03, SECOND, sides=3)
        ribbon(p, 0.38, 0.45, SECOND, 98, 1.07)
        for s in (-1, 1):
            p.stud(on(s * 97, 0.41, 1.08), out(s * 97), 0.11, 0.09, TRIM, 6)
    elif g == 3:  # falls to a point, a chain of drops along its edge
        rows = cloth(p, MAIN, brow, lambda t: -0.02 - 0.42 * (1 - abs(t)) ** 1.2, 100, (1.07, 1.3), folds=0.03)
        p.rim([v for v in rows[-1]], 0.035, TRIM, sides=3)
        ribbon(p, 0.38, 0.45, SECOND, 98, 1.07)
        for t in (-0.8, -0.6, -0.4, 0.4, 0.6, 0.8):
            a = t * 100
            p.stud(on(a, brow(t) - 0.045, 1.1), out(a, -0.4), 0.055, 0.1, GEM, 4)
        for s in (-1, 1):
            p.gem(on(s * 97, 0.41, 1.1), out(s * 97), 0.09)
    else:  # two cloths, the upper one pointed, under a gilded edge with a stone at the bridge of the nose
        rows = cloth(p, SECOND, brow, lambda t: -0.10 - 0.5 * (1 - abs(t)) ** 1.1, 102, (1.07, 1.34), folds=0.04)
        p.rim(rows[-1], 0.035, TRIM, sides=3)
        top = cloth(p, MAIN, brow, lambda t: 0.10 - 0.2 * (1 - abs(t)), 102, (1.1, 1.3), folds=0.03)
        p.rim(top[-1], 0.035, TRIM, sides=3)
        ribbon(p, 0.37, 0.46, TRIM, 98, 1.08)
        p.gem(on(0, 0.375, 1.13), out(0, 0.15), 0.085, tall=1.2 * 0.45)
        for s in (-1, 1):
            p.gem(on(s * 97, 0.41, 1.1), out(s * 97), 0.1)
            for k in range(3):  # drops from the temples
                p.stud(on(s * (88 - 9 * k), 0.27 - 0.05 * k, 1.2), Vector((0, -1, 0)), 0.05, 0.09, GEM, 4)
    if g > 1:
        p.rim(rows[0], 0.04, TRIM if g > 2 else SECOND, sides=3)
    return [p]


def shell(p, slot, edge, eye=(17.0, 0.062), slant=0.0, r=1.07, look=None):
    """A mask to both sides of the nose, with holes for the eyes. `edge`: its outline on the left as (angle, height), from the top
    of the middle line round by the temple to its foot. Returns the outline and the hole, each as points round the left side."""
    n = 28
    made = []
    corners = edge + [edge[0]]
    for s in (1, -1):
        rows = []
        for k, part in enumerate((0.0, 0.3, 0.62, 1.0)):
            line = []
            for i in range(n):
                w = math.tau * i / n
                dx, dy = math.cos(w), math.sin(w)
                hole = (EYE[0] + dx * eye[0], EYE[1] + math.copysign(abs(dy) ** 1.25, dy) * eye[1] + slant * dx)
                far = None  # where the way out from the eye crosses the outline
                for (ax, ay), (bx, by) in zip(corners, corners[1:]):
                    ux, uy = (ax - EYE[0]) / 100, ay - EYE[1]
                    vx, vy = (bx - ax) / 100, by - ay
                    qx, qy = dx * 0.17, dy * 0.10
                    det = qx * vy - qy * vx
                    if abs(det) < 1e-9:
                        continue
                    t, u = (ux * vy - uy * vx) / det, (ux * qy - uy * qx) / det
                    if t > 0 and -1e-6 <= u <= 1 + 1e-6:
                        far = t if far is None else min(far, t)
                rim = (EYE[0] + dx * 17.0 * far, EYE[1] + dy * 0.10 * far)
                a, y = hole[0] + (rim[0] - hole[0]) * part, hole[1] + (rim[1] - hole[1]) * part
                line.append(on(s * a, y, r + 0.05 * math.sin(math.pi * part)))
            rows.append(line)
        p.grid(rows, slot, True, look or (lambda i, j: (slot, (1.1, 0.96, 0.9)[i])), away="axis")
        made.append(rows)
    return made


def mask(g):
    p = Part("mask")
    edge = {1: [(0, 0.585), (30, 0.625), (68, 0.60), (72, 0.50), (56, 0.40), (30, 0.37), (12, 0.41), (0, 0.44)],
            2: [(0, 0.60), (30, 0.65), (76, 0.72), (74, 0.52), (62, 0.40), (36, 0.34), (14, 0.36), (0, 0.38)],
            3: [(0, 0.70), (16, 0.64), (42, 0.70), (80, 0.80), (78, 0.52), (66, 0.32), (52, 0.20), (34, 0.31), (14, 0.35), (0, 0.345)],
            4: [(0, 0.80), (14, 0.68), (42, 0.74), (82, 0.86), (80, 0.52), (70, 0.28), (56, 0.10), (36, 0.27), (14, 0.34), (0, 0.33)]}[g]
    slot = {1: MAIN, 2: MAIN, 3: MAIN, 4: SECOND}[g]
    made = shell(p, slot, edge, (15.5 if g < 3 else 16.5, 0.052), 0.0 if g < 2 else 0.012 * (g - 1))
    for rows in made:
        p.rim(rows[0], 0.035 if g < 3 else 0.045, STRAP if g == 1 else TRIM, True, 3)
        if g >= 2:  # (not down the middle line, where the halves meet)
            line = [v for v in rows[-1] if abs(v.x) > 0.02]
            first = max(range(len(line)), key=lambda i: (line[i] - line[i - 1]).length)
            p.rim(line[first:] + line[:first], 0.04, TRIM, sides=3)
    ribbon(p, 0.50, 0.56, STRAP, 70, 1.05)
    if g == 2:  # a ridge down the nose
        p.sweep([(*on(0, 0.62, 1.08), 0.05), (*on(0, 0.52, 1.12), 0.07), (*on(0, 0.40, 1.14), 0.06), (*on(0, 0.36, 1.1), 0.0)], TRIM, 4)
    if g >= 3:  # a beak, and quills swept back from the temples
        p.hull([on(-9, 0.50, 1.06), on(9, 0.50, 1.06), on(0, 0.56, 1.1), on(-10, 0.36, 1.08), on(10, 0.36, 1.08), on(0, 0.44, 1.34), on(0, 0.30, 1.36)], TRIM if g == 3 else MAIN)
        for s in (-1, 1):
            for k in range(3 if g == 3 else 4):
                a, y = 74 + 3 * k, 0.72 - 0.10 * k
                long = (0.62, 0.48, 0.34, 0.24)[k] * (1.0 if g == 3 else 1.3)
                p.blade([on(s * a, y + 0.03, 1.08), on(s * (a + 16), y + 0.10 + long * 0.22, 1.2 + long * 0.35), on(s * (a + 30), y + 0.10 + long * 0.42, 1.2 + long * 0.7),
                         on(s * (a + 12), y - 0.02, 1.12)], SOFT if g == 3 else TRIM, 0.02, out(s * a), ridge=0.05)
    if g == 4:
        p.gem(on(0, 0.71, 1.12), out(0, 0.2), 0.12, tall=0.62)
        for s in (-1, 1):
            p.gem(on(s * 58, 0.66, 1.1), out(s * 58, 0.1), 0.07, tall=0.55)
    elif g == 3:
        p.gem(on(0, 0.62, 1.1), out(0, 0.2), 0.09, tall=0.55)
    return [p]


MASKS = {"veil": {"face": veil}, "mask": {"face": mask}}
