#!/usr/bin/env python3
"""The game's display font (Phase 26): "Emberfall Display", Roman capitals drawn with a broad pen.

Titles, window captions, the zone banner and the loading screen set their text in it; body text stays in
Godot's default font. Every letter is drawn here, original to the project and released CC0 (ASSETS.md):

- each letter is a few pen strokes (straight lines and elliptical arcs on a centre line) swept by a
  broad nib held at 20 degrees, so strokes running top-left to bottom-right come out thick and the
  others thin, as in carved Roman capitals, plus bracketed serifs at the stems' ends and small spurs on
  the arms of E, F, L, T and Z;
- lowercase letters are small capitals: the same strokes on a lower, narrower frame with the same pen;
- digits, and the punctuation titles use. Anything else (accents, symbols) falls back to the default font
  in the client (Font.fallbacks).

The strokes are filled into a 1-unit grid (1000 units to the em), traced back into outlines and written
as a TrueType file by hand (no font library: like gen_models.py's glTF, the format is written here), so
the output is the same bytes on every machine.

  python3 tools/gen_font.py          write client/assets/fonts/emberfall_display.ttf
  python3 tools/gen_font.py --check  exit 1 if the committed font is missing or stale

Needs numpy (tools/requirements.txt).
"""
from __future__ import annotations

import math
import struct
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "client" / "assets" / "fonts" / "emberfall_display.ttf"

FAMILY = "Emberfall Display"
UPM = 1000
CAP = 700
SMALL_CAP = 540  # lowercase: small capitals this tall
ASCENT = 860
DESCENT = 240
# The pen: a nib this long and thick, held at this angle to the baseline (degrees).
NIB_LEN = 96.0
NIB_THICK = 16.0
NIB_ANGLE = 20.0
# Half the height a horizontal stroke's end adds above and below its centre line: stems run on centre
# lines from E to CAP - E, so their edges sit on the baseline and the cap line.
E = 24.0
SIDE = 40  # default side bearing, font units
SPACE = 230
ARC_STEP = 5.0  # font units between points along an arc

# --- the pen and the strokes ----------------------------------------------------------------------


def _nib() -> list[tuple[float, float]]:
    a = math.radians(NIB_ANGLE)
    ux, uy = math.cos(a) * NIB_LEN / 2, math.sin(a) * NIB_LEN / 2
    vx, vy = -math.sin(a) * NIB_THICK / 2, math.cos(a) * NIB_THICK / 2
    return [(ux + vx, uy + vy), (ux - vx, uy - vy), (-ux - vx, -uy - vy), (-ux + vx, -uy + vy)]


NIB = _nib()


def _hull(pts: list[tuple[float, float]]) -> list[tuple[float, float]]:
    """Convex hull (monotone chain), counter-clockwise."""
    pts = sorted(set(pts))
    if len(pts) < 3:
        return pts

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lower, upper = [], []
    for p in pts:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(pts):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return lower[:-1] + upper[:-1]


def sweep(line: list[tuple[float, float]]) -> list[list[tuple[float, float]]]:
    """The nib drawn along a centre line: one convex polygon per step (filled together, they union)."""
    if len(line) == 1:
        line = line * 2
    out = []
    for (ax, ay), (bx, by) in zip(line, line[1:]):
        out.append(_hull([(ax + nx, ay + ny) for nx, ny in NIB] + [(bx + nx, by + ny) for nx, ny in NIB]))
    return out


def seg(a: tuple[float, float], b: tuple[float, float]) -> list[tuple[float, float]]:
    n = max(1, int(math.ceil(math.hypot(b[0] - a[0], b[1] - a[1]) / 40.0)))
    return [(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n) for k in range(n + 1)]


def arc(cx: float, cy: float, rx: float, ry: float, a0: float, a1: float) -> list[tuple[float, float]]:
    """An elliptical arc from angle a0 to a1 (degrees, counter-clockwise when a1 > a0)."""
    span = math.radians(a1 - a0)
    n = max(2, int(math.ceil(abs(span) * max(rx, ry) / ARC_STEP)))
    return [(cx + rx * math.cos(math.radians(a0) + span * k / n), cy + ry * math.sin(math.radians(a0) + span * k / n))
            for k in range(n + 1)]


def path(*parts: list[tuple[float, float]]) -> list[tuple[float, float]]:
    out: list[tuple[float, float]] = []
    for p in parts:
        out += p if not out else p[1:] if out[-1] == p[0] else p
    return out


# A glyph's design: strokes (centre lines), serifs and spurs (anchored at a stroke's end), and dots.
class Design:
    def __init__(self) -> None:
        self.strokes: list[list[tuple[float, float]]] = []
        self.serifs: list[tuple[float, float, int, float]] = []  # x, centre-line y, +1 at the top / -1 at the foot, width
        self.spurs: list[tuple[float, float, int, int]] = []  # a stroke's end x and centre-line y, -1 down / +1 up, hand
        self.dots: list[tuple[float, float, float]] = []  # x, y, radius

    def s(self, *parts) -> "Design":
        self.strokes.append(path(*parts))
        return self

    def stem(self, x: float, y0: float = E, y1: float = CAP - E, top: bool = True, foot: bool = True, w: float = 150) -> "Design":
        self.strokes.append(seg((x, y0), (x, y1)))
        if foot:
            self.serifs.append((x, y0, -1, w))
        if top:
            self.serifs.append((x, y1, 1, w))
        return self

    def serif(self, x: float, y: float, side: int, w: float = 150) -> "Design":
        self.serifs.append((x, y, side, w))
        return self

    def spur(self, x: float, y: float, d: int, hand: int = 1) -> "Design":
        self.spurs.append((x, y, d, hand))
        return self

    def dot(self, x: float, y: float, r: float = 52) -> "Design":
        self.dots.append((x, y, r))
        return self


def _serif_poly(x: float, y: float, side: int, w: float) -> list[tuple[float, float]]:
    """A bracketed serif across a stem's end at centre-line y: a thin slab on the line and fillets
    curving into the stem."""
    edge = y + side * E  # the stem's end: the baseline or the cap line
    half, slab, rise, stem = w / 2, 18.0, 70.0, 40.0
    right, left = [], []
    for k in range(9):
        t = k / 8
        dx = stem + (half - stem) * (1 - t) ** 2.2
        right.append((x + dx, edge - side * (slab + (rise - slab) * t)))
        left.append((x - dx, edge - side * (slab + (rise - slab) * t)))
    return [(x - half, edge), (x + half, edge)] + right + list(reversed(left))


def _spur_poly(x: float, y: float, d: int, hand: int) -> list[tuple[float, float]]:
    """A Roman arm serif at a stroke's end x (centre line y): its outer side straight and flush with the
    stroke's end, pointing down (d = -1) or up (+1) past the arm, curving back into it on the inside.
    hand is +1 at a right-hand end, -1 at a left-hand one."""
    edge = y - d * E  # the arm's outer edge (the top of a top arm)
    xo = x + hand * ARM_OUT  # where the nib's cut meets that edge
    length, tip, reach = 108.0, 7.0, 70.0
    pts = [(xo, edge), (xo, edge + d * length), (xo - hand * tip, edge + d * length)]
    for k in range(1, 9):
        t = k / 8
        pts.append((xo - hand * (tip + (reach - tip) * t), edge + d * (length - (length - 2 * E) * (1 - (1 - t) ** 2))))
    pts.append((xo - hand * reach, edge))
    return pts


# How far past a stroke's centre-line end the nib's cut reaches along a horizontal arm's outer edge.
ARM_OUT = 40.0


def _disc(x: float, y: float, r: float) -> list[tuple[float, float]]:
    return [(x + r * math.cos(2 * math.pi * k / 40), y + r * math.sin(2 * math.pi * k / 40)) for k in range(40)]


# --- the letters (centre lines, cap height 700, x from 0) ------------------------------------------

T_ = CAP - E  # a stem's top centre-line point
B_ = E        # its foot


def capitals() -> dict[str, Design]:
    g: dict[str, Design] = {}
    g["A"] = Design().s(seg((40, B_), (300, CAP - 6))).s(seg((300, CAP - 6), (570, B_))).s(seg((140, 240), (470, 240))) \
        .serif(40, B_, -1, 130).serif(570, B_, -1, 150)
    g["B"] = Design().stem(60).s(path(seg((60, T_), (310, T_)), arc(310, 525, 160, 151, 90, -90), seg((310, 374), (60, 374)))) \
        .s(path(seg((60, 374), (340, 374)), arc(340, 199, 185, 175, 90, -90), seg((340, B_), (60, B_))))
    g["C"] = Design().s(arc(340, 350, 290, 326, 48, 312)).spur(340 + 290 * math.cos(math.radians(48)), 350 + 326 * math.sin(math.radians(48)), -1)
    g["D"] = Design().stem(60).s(path(seg((60, T_), (250, T_)), arc(250, 350, 320, 326, 90, -90), seg((250, B_), (60, B_))))
    g["E"] = Design().stem(60).s(seg((60, T_), (450, T_))).s(seg((60, 362), (380, 362))).s(seg((60, B_), (470, B_))) \
        .spur(450, T_, -1).spur(470, B_, 1)
    g["F"] = Design().stem(60).s(seg((60, T_), (450, T_))).s(seg((60, 362), (380, 362))).spur(450, T_, -1)
    g["G"] = Design().s(arc(340, 350, 290, 326, 48, 330)).s(seg((590, 300), (590, 70))).s(seg((500, 300), (650, 300))) \
        .spur(340 + 290 * math.cos(math.radians(48)), 350 + 326 * math.sin(math.radians(48)), -1)
    g["H"] = Design().stem(60).stem(530).s(seg((60, 362), (530, 362)))
    g["I"] = Design().stem(60)
    g["J"] = Design().s(path(seg((230, T_), (230, 160)), arc(110, 160, 120, 136, 0, -150))).serif(230, T_, 1)
    g["K"] = Design().stem(60).s(seg((60, 280), (450, T_))).s(seg((210, 420), (520, B_))).serif(450, T_, 1, 130).serif(520, B_, -1, 140)
    g["L"] = Design().stem(60, foot=False).s(seg((60, B_), (450, B_))).spur(450, B_, 1).serif(60, B_, -1, 90)
    g["M"] = Design().s(seg((60, B_), (90, T_))).s(seg((90, T_), (370, B_))).s(seg((370, B_), (650, T_))).s(seg((650, T_), (680, B_))) \
        .serif(60, B_, -1, 130).serif(680, B_, -1, 150)
    g["N"] = Design().stem(60, top=False).s(seg((60, T_), (530, B_))).stem(530, foot=False)
    g["O"] = Design().s(arc(350, 350, 300, 326, 0, 360))
    g["P"] = Design().stem(60).s(path(seg((60, T_), (320, T_)), arc(320, 502, 175, 174, 90, -90), seg((320, 328), (60, 328))))
    g["Q"] = Design().s(arc(350, 350, 300, 326, 0, 360)).s(path(seg((330, 40), (470, -20)), arc(560, 210, 230, 260, 245, 285)))
    g["R"] = Design().stem(60).s(path(seg((60, T_), (320, T_)), arc(320, 507, 175, 169, 90, -90), seg((320, 338), (60, 338)))) \
        .s(seg((270, 338), (530, B_))).serif(530, B_, -1, 140)
    g["S"] = Design().s(path(arc(285, 528, 195, 148, 25, 270), arc(285, 194, 215, 182, 90, -155))) \
        .spur(285 + 195 * math.cos(math.radians(25)), 528 + 148 * math.sin(math.radians(25)), -1)
    g["T"] = Design().s(seg((30, T_), (590, T_))).stem(310, top=False).spur(30, T_, -1, -1).spur(590, T_, -1)
    g["U"] = Design().s(path(seg((60, T_), (60, 260)), arc(295, 260, 235, 236, 180, 360), seg((530, 260), (530, T_)))) \
        .serif(60, T_, 1).serif(530, T_, 1)
    g["V"] = Design().s(seg((30, T_), (300, 8))).s(seg((300, 8), (570, T_))).serif(30, T_, 1, 150).serif(570, T_, 1, 130)
    g["W"] = Design().s(seg((20, T_), (210, 8))).s(seg((210, 8), (400, T_ - 20))).s(seg((400, T_ - 20), (590, 8))).s(seg((590, 8), (780, T_))) \
        .serif(20, T_, 1, 140).serif(780, T_, 1, 130)
    g["X"] = Design().s(seg((40, T_), (550, B_))).s(seg((40, B_), (550, T_))).serif(40, T_, 1, 140).serif(550, T_, 1, 130) \
        .serif(40, B_, -1, 130).serif(550, B_, -1, 150)
    g["Y"] = Design().s(seg((30, T_), (300, 340))).s(seg((300, 340), (570, T_))).stem(300, B_, 340, top=False) \
        .serif(30, T_, 1, 150).serif(570, T_, 1, 130)
    g["Z"] = Design().s(seg((60, T_), (510, T_))).s(seg((510, T_), (50, B_))).s(seg((50, B_), (520, B_))).spur(60, T_, -1, -1).spur(520, B_, 1)
    return g


def digits() -> dict[str, Design]:
    g: dict[str, Design] = {}
    g["0"] = Design().s(arc(290, 340, 230, 316, 0, 360))
    g["1"] = Design().stem(260, top=False, w=220).s(seg((260, T_ - 20), (260, B_))).s(seg((260, T_ - 20), (130, 560)))
    g["2"] = Design().s(path(arc(280, 498, 205, 178, 165, -25), seg((280 + 205 * math.cos(math.radians(-25)), 498 + 178 * math.sin(math.radians(-25))), (60, B_)),
                             seg((60, B_), (510, B_)))).spur(510, B_, 1)
    g["3"] = Design().s(arc(265, 518, 185, 158, 150, -90)).s(arc(275, 192, 225, 168, 90, -152))
    g["4"] = Design().stem(410, top=False, w=170).s(seg((410, T_), (40, 220))).s(seg((40, 220), (560, 220)))
    g["5"] = Design().s(seg((130, T_), (480, T_))).s(seg((130, T_), (110, 390))).s(path(seg((110, 390), (220, 410)), arc(260, 216, 225, 196, 100, -150))) \
        .spur(480, T_, -1)
    g["6"] = Design().s(arc(300, 316, 240, 302, 62, 200)).s(arc(295, 206, 225, 192, 0, 360))
    g["7"] = Design().s(seg((50, T_), (520, T_))).s(seg((520, T_), (210, B_))).spur(50, T_, -1, -1)
    g["8"] = Design().s(arc(285, 520, 180, 153, 0, 360)).s(arc(285, 196, 222, 176, 0, 360))
    g["9"] = Design().s(arc(275, 490, 225, 192, 0, 360)).s(arc(270, 384, 240, 302, 0, -138))
    return g


def punctuation() -> dict[str, Design]:
    g: dict[str, Design] = {}
    g["."] = Design().dot(70, 52)
    g[","] = Design().dot(70, 52).s(seg((92, 40), (40, -120)))
    g[":"] = Design().dot(70, 52).dot(70, 400)
    g[";"] = Design().dot(70, 400).dot(70, 52).s(seg((92, 40), (40, -120)))
    g["'"] = Design().s(seg((70, CAP), (60, 520)))
    g['"'] = Design().s(seg((70, CAP), (60, 520))).s(seg((200, CAP), (190, 520)))
    g["!"] = Design().s(seg((70, CAP - 10), (70, 210))).dot(70, 52)
    g["?"] = Design().s(path(arc(250, 500, 190, 176, 160, -60), seg((250 + 190 * math.cos(math.radians(-60)), 500 - 176 * math.sin(math.radians(60))), (250, 210)))) \
        .dot(250, 52)
    g["-"] = Design().s(seg((40, 280), (270, 280)))
    g["–"] = Design().s(seg((40, 280), (480, 280)))
    g["—"] = Design().s(seg((40, 280), (940, 280)))
    g["("] = Design().s(arc(330, 340, 250, 470, 120, 240))
    g[")"] = Design().s(arc(-120, 340, 250, 470, -60, 60))
    g["/"] = Design().s(seg((30, -80), (330, 760)))
    g["+"] = Design().s(seg((40, 300), (480, 300))).s(seg((260, 80), (260, 520)))
    return g


# Side bearings that differ from SIDE (letters with open or slanted sides sit closer).
SIDES = {"A": 6, "V": 6, "W": 6, "Y": 6, "T": 12, "X": 10, "J": 20, "O": 28, "C": 28, "G": 28, "Q": 28, "D": 34, "S": 30,
         ".": 30, ",": 30, ":": 30, ";": 30, "'": 30, '"': 30, "!": 30, "(": 30, ")": 30, "/": 10}


def designs() -> dict[str, tuple[Design, float, float]]:
    """Every character: (design, x scale, y top) with lowercase as small capitals."""
    out: dict[str, tuple[Design, float, float]] = {}
    for ch, d in capitals().items():
        out[ch] = (d, 1.0, CAP)
        out[ch.lower()] = (d, 0.84, SMALL_CAP)
    for ch, d in digits().items():
        out[ch] = (d, 1.0, CAP)
    for ch, d in punctuation().items():
        out[ch] = (d, 1.0, CAP)
    return out


# --- filling and tracing --------------------------------------------------------------------------


def _fill(mask: np.ndarray, poly: list[tuple[float, float]], x0: int, y1: int) -> None:
    """Fill a polygon (font units, y up) into the mask (1 unit a pixel, y down from y1, x from x0):
    pixels whose centres it holds (even-odd crossings)."""
    xs = [p[0] - x0 for p in poly]
    ys = [y1 - p[1] for p in poly]
    lo_x, hi_x = max(0, int(math.floor(min(xs)))), min(mask.shape[1], int(math.ceil(max(xs))) + 1)
    lo_y, hi_y = max(0, int(math.floor(min(ys)))), min(mask.shape[0], int(math.ceil(max(ys))) + 1)
    if lo_x >= hi_x or lo_y >= hi_y:
        return
    px = np.arange(lo_x, hi_x, dtype=np.float64) + 0.5
    py = (np.arange(lo_y, hi_y, dtype=np.float64) + 0.5)[:, None]
    inside = np.zeros((hi_y - lo_y, hi_x - lo_x), dtype=bool)
    n = len(poly)
    for i in range(n):
        ax, ay, bx, by = xs[i], ys[i], xs[(i + 1) % n], ys[(i + 1) % n]
        if ay == by:
            continue
        crosses = (py >= min(ay, by)) & (py < max(ay, by))
        xi = ax + (py - ay) * (bx - ax) / (by - ay)
        inside ^= crosses & (px < xi)
    mask[lo_y:hi_y, lo_x:hi_x] |= inside


def _trace(mask: np.ndarray) -> list[list[tuple[int, int]]]:
    """The mask's outlines as loops of pixel corners (x right, y down), each with the inside on the same
    side, so outer edges and holes run opposite ways."""
    m = np.pad(mask, 1)
    h, w = m.shape
    nxt: dict[tuple[int, int], list[tuple[int, int]]] = {}

    def add(edges, dx0, dy0, dx1, dy1):
        ys, xs = np.nonzero(edges)
        for y, x in zip(ys.tolist(), xs.tolist()):
            nxt.setdefault((x + dx0, y + dy0), []).append((x + dx1, y + dy1))
    inner = m[1:-1, 1:-1]
    add(inner & ~m[1:-1, :-2], 0, 0, 0, 1)      # left edge, down
    add(inner & ~m[2:, 1:-1], 0, 1, 1, 1)       # bottom edge, right
    add(inner & ~m[1:-1, 2:], 1, 1, 1, 0)       # right edge, up
    add(inner & ~m[:-2, 1:-1], 1, 0, 0, 0)      # top edge, left
    loops = []
    for start in sorted(nxt):
        while nxt.get(start):
            loop = [start]
            prev = start
            cur = nxt[start].pop(0)
            while cur != start:
                outs = nxt[cur]
                if len(outs) > 1:  # a corner two pixels meet at: turn the same way every time
                    dx, dy = cur[0] - prev[0], cur[1] - prev[1]
                    turn = (cur[0] + dy, cur[1] - dx)
                    choice = turn if turn in outs else outs[0]
                    outs.remove(choice)
                else:
                    choice = outs.pop()
                loop.append(cur)
                prev, cur = cur, choice
            loops.append(loop)
    return [_straighten(lp) for lp in loops]


def _straighten(loop: list[tuple[int, int]]) -> list[tuple[int, int]]:
    out = []
    n = len(loop)
    for i in range(n):
        a, b, c = loop[i - 1], loop[i], loop[(i + 1) % n]
        if (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0]) != 0:
            out.append(b)
    return out


def _rdp(pts: list[tuple[int, int]], eps: float) -> list[tuple[int, int]]:
    if len(pts) < 3:
        return pts
    (ax, ay), (bx, by) = pts[0], pts[-1]
    dx, dy = bx - ax, by - ay
    ll = math.hypot(dx, dy)
    best, idx = -1.0, 0
    for i in range(1, len(pts) - 1):
        px, py = pts[i]
        d = abs(dy * (px - ax) - dx * (py - ay)) / ll if ll > 0 else math.hypot(px - ax, py - ay)
        if d > best:
            best, idx = d, i
    if best <= eps:
        return [pts[0], pts[-1]]
    return _rdp(pts[:idx + 1], eps)[:-1] + _rdp(pts[idx:], eps)


def simplify(loop: list[tuple[int, int]], eps: float = 1.0) -> list[tuple[int, int]]:
    """Douglas-Peucker on a closed loop, split at the point farthest from its first."""
    if len(loop) < 8:
        return loop
    far = max(range(len(loop)), key=lambda i: (loop[i][0] - loop[0][0]) ** 2 + (loop[i][1] - loop[0][1]) ** 2)
    a = _rdp(loop[:far + 1], eps)
    b = _rdp(loop[far:] + [loop[0]], eps)
    return a[:-1] + b[:-1]


def glyph_outline(d: Design, sx: float, top: float) -> tuple[list[list[tuple[int, int]]], int, int]:
    """A design drawn and traced: (contours in font units with the ink starting at x = 0, ink width, xmin=0)."""
    # The design's frame: centre lines from E to CAP - E map to E .. top - E; x scales by sx.
    a = (top - 2 * E) / (CAP - 2 * E)

    def ty(y: float) -> float:
        return E + (y - E) * a

    polys: list[list[tuple[float, float]]] = []
    for line in d.strokes:
        polys += sweep([(x * sx, ty(y)) for x, y in line])
    for x, y, side, w in d.serifs:
        polys.append(_serif_poly(x * sx, ty(y), side, w * (0.85 + 0.15 * sx)))
    for x, y, dd, hand in d.spurs:
        polys.append(_spur_poly(x * sx, ty(y), dd, hand))
    for x, y, r in d.dots:
        polys.append(_disc(x * sx, ty(y), r))
    xs = [p[0] for poly in polys for p in poly]
    ys = [p[1] for poly in polys for p in poly]
    x0, y1 = int(math.floor(min(xs))) - 2, int(math.ceil(max(ys))) + 2
    mask = np.zeros((y1 - int(math.floor(min(ys))) + 3, int(math.ceil(max(xs))) - x0 + 3), dtype=bool)
    for poly in polys:
        _fill(mask, poly, x0, y1)
    cols = np.nonzero(mask.any(axis=0))[0]
    ink0, ink1 = int(cols[0]), int(cols[-1]) + 1
    contours = []
    for loop in _trace(mask):
        loop = simplify(loop)
        if len(loop) >= 3:
            # Back to font units, the ink's left edge at x = 0 (the loops' corners are offset by the pad).
            contours.append([(x - 1 - ink0, y1 - (y - 1)) for x, y in loop])
    # TrueType fills to the right of a contour's direction (outer edges clockwise, y up).
    if sum(_area(c) for c in contours) > 0:
        contours = [list(reversed(c)) for c in contours]
    return contours, ink1 - ink0, 0


def _area(c: list[tuple[int, int]]) -> float:
    return 0.5 * sum(c[i - 1][0] * c[i][1] - c[i][0] * c[i - 1][1] for i in range(len(c)))


# --- the TrueType file ----------------------------------------------------------------------------


def _checksum(data: bytes) -> int:
    data += b"\0" * (-len(data) % 4)
    return sum(struct.unpack(f">{len(data) // 4}I", data)) & 0xFFFFFFFF


def _glyf_entry(contours: list[list[tuple[int, int]]]) -> tuple[bytes, tuple[int, int, int, int]]:
    if not contours:
        return b"", (0, 0, 0, 0)
    xs = [p[0] for c in contours for p in c]
    ys = [p[1] for c in contours for p in c]
    bbox = (min(xs), min(ys), max(xs), max(ys))
    ends, n = [], 0
    for c in contours:
        n += len(c)
        ends.append(n - 1)
    flags, dxs, dys = bytearray(), bytearray(), bytearray()
    px = py = 0
    for c in contours:
        for x, y in c:
            dx, dy = x - px, y - py
            f = 0x01  # on the curve
            if dx == 0:
                f |= 0x10
            elif -255 <= dx <= 255:
                f |= 0x02 | (0x10 if dx > 0 else 0)
                dxs.append(abs(dx))
            else:
                dxs += struct.pack(">h", dx)
            if dy == 0:
                f |= 0x20
            elif -255 <= dy <= 255:
                f |= 0x04 | (0x20 if dy > 0 else 0)
                dys.append(abs(dy))
            else:
                dys += struct.pack(">h", dy)
            flags.append(f)
            px, py = x, y
    head = struct.pack(">hhhhh", len(contours), *bbox) + struct.pack(f">{len(ends)}H", *ends) + struct.pack(">H", 0)
    data = head + bytes(flags) + bytes(dxs) + bytes(dys)
    return data + b"\0" * (-len(data) % 4), bbox


def _name_table(names: dict[int, str]) -> bytes:
    records, strings = [], b""
    for nid in sorted(names):
        s = names[nid].encode("utf-16-be")
        records.append(struct.pack(">HHHHHH", 3, 1, 0x409, nid, len(s), len(strings)))
        strings += s
    return struct.pack(">HHH", 0, len(records), 6 + 12 * len(records)) + b"".join(records) + strings


def _cmap(codes: list[int]) -> bytes:
    """Format 4: glyphs are in code order after .notdef, so each run of codes is one segment."""
    segs = []
    gid = 1
    i = 0
    while i < len(codes):
        j = i
        while j + 1 < len(codes) and codes[j + 1] == codes[j] + 1:
            j += 1
        segs.append((codes[i], codes[j], (gid - codes[i]) & 0xFFFF))
        gid += j - i + 1
        i = j + 1
    segs.append((0xFFFF, 0xFFFF, 1))
    n = len(segs)
    search = 2 ** int(math.floor(math.log2(n))) * 2
    sub = struct.pack(">HHHHHHH", 4, 0, 0, n * 2, search, int(math.log2(search // 2)), n * 2 - search)
    sub += b"".join(struct.pack(">H", e) for _, e, _ in segs) + struct.pack(">H", 0)
    sub += b"".join(struct.pack(">H", s) for s, _, _ in segs)
    sub += b"".join(struct.pack(">H", d) for _, _, d in segs)
    sub += b"".join(struct.pack(">H", 0) for _ in segs)
    sub = sub[:2] + struct.pack(">H", len(sub)) + sub[4:]
    return struct.pack(">HHHHI", 0, 1, 3, 1, 12) + sub


def build() -> bytes:
    chars = designs()
    codes = sorted(ord(c) for c in chars) + [32]
    codes = sorted(set(codes))
    # .notdef: an empty box.
    notdef = [[(40, 0), (40, CAP), (460, CAP), (460, 0)], [(90, 50), (410, 50), (410, CAP - 50), (90, CAP - 50)]]
    glyphs: list[tuple[list, int, int]] = [(notdef, 500, 40)]  # contours, advance, lsb
    for code in codes:
        if code == 32:
            glyphs.append(([], SPACE, 0))
            continue
        ch = chr(code)
        d, sx, top = chars[ch]
        contours, ink, _ = glyph_outline(d, sx, top)
        side = SIDES.get(ch.upper(), SIDE)
        contours = [[(x + side, y) for x, y in c] for c in contours]
        glyphs.append((contours, ink + 2 * side, side))
    glyf, loca, metrics, boxes = b"", [], [], []
    max_pts = max_ctr = 0
    for contours, adv, lsb in glyphs:
        loca.append(len(glyf))
        data, bbox = _glyf_entry(contours)
        glyf += data
        boxes.append(bbox)
        metrics.append((adv, bbox[0] if contours else 0))
        max_pts = max(max_pts, sum(len(c) for c in contours))
        max_ctr = max(max_ctr, len(contours))
    loca.append(len(glyf))
    inked = [b for (c, _, _), b in zip(glyphs, boxes) if c]
    xmin, ymin = min(b[0] for b in inked), min(b[1] for b in inked)
    xmax, ymax = max(b[2] for b in inked), max(b[3] for b in inked)
    n = len(glyphs)
    tables: dict[bytes, bytes] = {}
    # 2026-01-01, fixed, so the file is the same every run (seconds since 1904).
    stamp = 3849984000
    tables[b"head"] = struct.pack(">IIIIHHqqhhhhHHhhh", 0x00010000, 0x00010000, 0, 0x5F0F3CF5, 0x000B, UPM, stamp, stamp,
                                  xmin, ymin, xmax, ymax, 0, 8, 2, 1, 0)
    tables[b"hhea"] = struct.pack(">IhhhHhhhhhhhhhhhH", 0x00010000, ASCENT, -DESCENT, 0, max(a for a, _ in metrics),
                                  min(m[1] for m in metrics), min(a - b[2] for (a, _), b in zip(metrics, boxes)), xmax,
                                  1, 0, 0, 0, 0, 0, 0, 0, n)
    tables[b"maxp"] = struct.pack(">IHHHHHHHHHHHHHH", 0x00010000, n, max_pts, max_ctr, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0)
    tables[b"hmtx"] = b"".join(struct.pack(">Hh", a, b) for a, b in metrics)
    tables[b"loca"] = b"".join(struct.pack(">I", o) for o in loca)
    tables[b"glyf"] = glyf
    tables[b"cmap"] = _cmap([c for c in codes])
    avg = int(sum(a for a, _ in metrics[1:]) / max(1, n - 1))
    os2 = struct.pack(">HhHHH", 4, avg, 600, 5, 0)  # version, average width, semi-bold, normal width, installable
    os2 += struct.pack(">11h", 650, 600, 0, 75, 650, 600, 0, 350, 50, 300, 0)  # sub/superscripts, strikeout, family class
    os2 += bytes(10)  # panose
    os2 += struct.pack(">IIII", 1, 0, 0, 0) + b"EMBF"  # Basic Latin; vendor
    os2 += struct.pack(">HHH", 0x00C0, codes[0], min(codes[-1], 0xFFFF))  # regular, typographic metrics
    os2 += struct.pack(">hhhHH", ASCENT, -DESCENT, 0, ASCENT, DESCENT)
    os2 += struct.pack(">IIhhHHH", 1, 0, SMALL_CAP, CAP, 0, 32, 0)  # Latin 1; x and cap heights
    tables[b"OS/2"] = os2
    tables[b"name"] = _name_table({
        0: "Drawn for Realms of Emberfall; released CC0 (public domain).",
        1: FAMILY, 2: "Regular", 3: f"{FAMILY} Regular 1.000", 4: f"{FAMILY} Regular", 5: "Version 1.000",
        6: FAMILY.replace(" ", "") + "-Regular",
        13: "CC0 1.0 Universal: no rights reserved.", 14: "https://creativecommons.org/publicdomain/zero/1.0/"})
    tables[b"post"] = struct.pack(">IIhhIIIII", 0x00030000, 0, -100, 50, 0, 0, 0, 0, 0)
    tags = sorted(tables)
    count = len(tags)
    search = 2 ** int(math.floor(math.log2(count)))
    header = struct.pack(">IHHHH", 0x00010000, count, search * 16, int(math.log2(search)), count * 16 - search * 16)
    offset = 12 + 16 * count
    directory, body = b"", b""
    for tag in tags:
        data = tables[tag]
        directory += struct.pack(">4sIII", tag, _checksum(data), offset + len(body), len(data))
        body += data + b"\0" * (-len(data) % 4)
    font = bytearray(header + directory + body)
    head_off = offset + sum(len(tables[t]) + (-len(tables[t]) % 4) for t in tags[:tags.index(b"head")])
    adjust = (0xB1B0AFBA - _checksum(bytes(font))) & 0xFFFFFFFF
    font[head_off + 8:head_off + 12] = struct.pack(">I", adjust)
    return bytes(font)


IMPORT = """[remap]

importer="font_data_dynamic"
type="FontFile"

[deps]

source_file="res://assets/fonts/emberfall_display.ttf"

[params]

Rendering=null
antialiasing=1
generate_mipmaps=false
disable_embedded_bitmaps=true
multichannel_signed_distance_field=false
msdf_pixel_range=8
msdf_size=48
allow_system_fallback=true
force_autohinter=false
modulate_color_glyphs=false
hinting=1
subpixel_positioning=4
keep_rounding_remainders=true
oversampling=0.0
Fallbacks=null
fallbacks=[]
Compress=null
compress=true
preload=[]
language_support={}
script_support={}
opentype_features={}
"""


def main() -> int:
    data = build()
    if "--check" in sys.argv[1:]:
        if not OUT.exists() or OUT.read_bytes() != data:
            print("stale: client/assets/fonts/emberfall_display.ttf (run: python3 tools/gen_font.py)", file=sys.stderr)
            return 1
        print(f"display font up to date ({len(data)} bytes)")
        return 0
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_bytes(data)
    imp = OUT.with_suffix(".ttf.import")
    if not imp.exists():
        imp.write_text(IMPORT, encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)} ({len(data)} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
