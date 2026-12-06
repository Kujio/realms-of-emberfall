#!/usr/bin/env python3
"""UI icons (Phase 9): one SVG per spell type and item category, drawn from simple shapes.

Writes client/assets/icons/<name>.svg: a white glyph with a dark outline on a transparent 64x64
square. The client tints the glyph (spells by resist school, items by category) and frames it by
rarity (client/scripts/ui/icons.gd), so a few dozen templates cover every spell, ability and item.
Phase 22: also writes client/data/icon_glyphs.json, every glyph's shapes plus small sigils (an element,
a stat, a kind of control), from which the client composes an icon per spell and item: its glyph in its
colour, a sigil in the corner, rank pips, a gem for an item's main stat.
Original work, CC0, generated: no third-party input.

  python3 tools/gen_icons.py          # write the icons
  python3 tools/gen_icons.py --check  # exit 1 if a committed icon is stale or missing
"""
from __future__ import annotations

import json
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "client" / "assets" / "icons"
GLYPHS_OUT = ROOT / "client" / "data" / "icon_glyphs.json"
DARK = "#1a1418"


def poly(*pts: tuple[float, float]) -> str:
    return '<path d="M' + " L".join(f"{x:g} {y:g}" for x, y in pts) + ' Z"/>'


def circle(x: float, y: float, r: float) -> str:
    return f'<circle cx="{x:g}" cy="{y:g}" r="{r:g}"/>'


def rect(x: float, y: float, w: float, h: float, r: float = 0) -> str:
    return f'<rect x="{x:g}" y="{y:g}" width="{w:g}" height="{h:g}" rx="{r:g}"/>'


def ring(x: float, y: float, r: float, w: float) -> str:
    # A stroked outline: the stroke is the glyph's colour (%FILL%: white in the files, the tint when composed).
    return f'<circle cx="{x:g}" cy="{y:g}" r="{r:g}" fill="none" stroke="%FILL%" stroke-width="{w:g}"/>'


def star(cx: float, cy: float, r1: float, r2: float, n: int = 5, rot: float = -90) -> str:
    pts = []
    for i in range(n * 2):
        r = r1 if i % 2 == 0 else r2
        a = math.radians(rot + i * 180 / n)
        pts.append((round(cx + r * math.cos(a), 2), round(cy + r * math.sin(a), 2)))
    return poly(*pts)


def path(d: str) -> str:
    return f'<path d="{d}"/>'


def dark(shape: str) -> str:
    """A shape filled dark (eyes, holes, a crack) inside a light glyph."""
    return shape[:-2] + f' fill="{DARK}" stroke="none"/>'


def line(*pts: tuple[float, float], w: float = 4) -> str:
    """An open stroked line in the glyph's colour."""
    return ('<path d="M' + " L".join(f"{x:g} {y:g}" for x, y in pts) + f'" fill="none" stroke="%FILL%" stroke-width="{w:g}"'
            ' stroke-linecap="round"/>')


def dark_line(*pts: tuple[float, float], w: float = 3) -> str:
    """An open stroked line in the outline colour (wraps and seams across a light glyph)."""
    return line(*pts, w=w).replace('stroke="%FILL%"', f'stroke="{DARK}"')


def rot(shape_pts: list[tuple[float, float]], deg: float, cx: float = 32, cy: float = 32) -> list[tuple[float, float]]:
    a = math.radians(deg)
    return [(round(cx + (x - cx) * math.cos(a) - (y - cy) * math.sin(a), 2), round(cy + (x - cx) * math.sin(a) + (y - cy) * math.cos(a), 2))
            for x, y in shape_pts]


# Each icon: a list of shapes (filled white, outlined dark), drawn in a 64x64 box.
ICONS: dict[str, list[str]] = {
    # ---------------------------------------------------------------- spell and ability types
    "nuke": [poly((36, 4), (14, 36), (30, 36), (24, 60), (50, 24), (33, 24), (42, 4))],
    "heal": [rect(25, 8, 14, 48, 3), rect(8, 25, 48, 14, 3)],
    "hot": [ring(32, 32, 26, 5), rect(27, 15, 10, 34, 2), rect(15, 27, 34, 10, 2)],
    "dot": [path("M32 6 C32 6 12 32 12 42 A20 20 0 0 0 52 42 C52 32 32 6 32 6 Z")],
    "buff": [path("M32 5 L54 13 L54 30 C54 45 44 54 32 60 C20 54 10 45 10 30 L10 13 Z"),
             poly((32, 18), (43, 32), (36, 32), (36, 44), (28, 44), (28, 32), (21, 32))],
    "debuff": [poly((24, 6), (40, 6), (40, 32), (54, 32), (32, 58), (10, 32), (24, 32))],
    "cc": [ring(32, 32, 24, 5), ring(32, 32, 14, 5), circle(32, 32, 5)],
    "pet": [path("M32 58 C18 58 16 44 22 38 C27 33 37 33 42 38 C48 44 46 58 32 58 Z"),
            circle(14, 30, 7), circle(24, 16, 7), circle(40, 16, 7), circle(50, 30, 7)],
    "utility": [star(32, 33, 28, 12)],
    "passive": [ring(32, 32, 24, 8), circle(32, 32, 6)],
    "discipline": [rect(12, 24, 40, 30, 8), rect(12, 12, 10, 16, 4), rect(23, 9, 10, 18, 4), rect(34, 9, 10, 18, 4),
                   rect(45, 14, 9, 16, 4)],
    "song": [rect(38, 8, 6, 40, 2), poly((44, 8), (58, 14), (58, 22), (44, 16)),
             path("M28 44 A10 8 0 1 0 44 46 A10 8 0 1 0 28 44 Z")],
    # ---------------------------------------------------------------- weapons
    "sword": [poly((49, 6), (58, 6), (58, 15), (26, 47), (17, 38)), rect(11, 38, 6, 20, 2),
              poly((8, 40), (24, 56), (20, 60), (4, 44)), circle(9, 55, 5)],
    "dagger": [poly((46, 8), (56, 8), (56, 18), (32, 42), (22, 32)), poly((16, 32), (32, 48), (28, 52), (12, 36)),
               rect(10, 44, 8, 14, 3)],
    "spear": [poly((44, 4), (60, 4), (60, 20), (52, 18), (14, 56), (8, 50), (46, 12))],
    "mace": [rect(28, 30, 8, 30, 3), circle(32, 20, 14), poly((32, 0), (36, 8), (28, 8)), poly((50, 20), (44, 24), (44, 16)),
             poly((14, 20), (20, 16), (20, 24))],
    "hammer": [rect(28, 22, 8, 40, 3), rect(10, 6, 44, 18, 3)],
    "axe": [rect(28, 8, 8, 52, 3), path("M34 8 C56 8 60 26 56 38 C48 32 40 32 34 34 Z")],
    "staff": [rect(29, 16, 6, 46, 3), circle(32, 11, 9), ring(32, 11, 13, 3)],
    "bow": [path("M18 6 C46 12 46 52 18 58 L22 52 C38 46 38 18 22 12 Z"), rect(18, 8, 3, 48)],
    "fist": [rect(12, 24, 40, 30, 8), rect(12, 12, 10, 16, 4), rect(23, 9, 10, 18, 4), rect(34, 9, 10, 18, 4),
             rect(45, 14, 9, 16, 4)],
    "throwing": [star(32, 32, 28, 9, 4, -45), circle(32, 32, 6)],
    "arrow": [rect(30, 14, 4, 44, 1), poly((32, 2), (42, 18), (22, 18)), poly((30, 48), (22, 60), (30, 56)),
              poly((34, 48), (42, 60), (34, 56))],
    # Phase 22: shape variants, picked by an item's name (shortsword, scimitar, rapier, maul, ...).
    "shortsword": [poly((40, 14), (50, 14), (50, 24), (28, 46), (20, 38)), rect(13, 40, 6, 16, 2),
                   poly((10, 42), (24, 56), (20, 60), (6, 46)), circle(11, 55, 5)],
    "scimitar": [path("M56 6 C58 24 44 40 24 46 L18 40 C34 34 46 22 56 6 Z"), rect(11, 40, 6, 18, 2),
                 poly((8, 42), (22, 56), (18, 60), (4, 46)), circle(9, 55, 5)],
    "rapier": [poly((56, 4), (60, 8), (24, 44), (20, 40)), ring(19, 45, 8, 3), rect(8, 48, 6, 12, 2)],
    "maul": [rect(28, 24, 8, 38, 3), rect(8, 4, 48, 22, 5), rect(4, 8, 6, 14, 2), rect(54, 8, 6, 14, 2)],
    "greatsword": [poly((50, 2), (60, 2), (60, 12), (24, 48), (14, 38)), rect(6, 40, 8, 22, 2),
                   poly((2, 40), (22, 60), (18, 64), (-2, 44))],
    "greataxe": [rect(28, 4, 8, 58, 3), path("M34 6 C54 4 62 20 58 34 C50 28 42 28 34 30 Z"),
                 path("M30 6 C10 4 2 20 6 34 C14 28 22 28 30 30 Z")],
    "longbow": [path("M22 2 C52 10 52 54 22 62 L25 56 C42 48 42 16 25 8 Z"), rect(22, 4, 3, 56)],
    "recurve": [path("M16 8 C30 8 40 20 40 32 C40 44 30 56 16 56 L12 60 L16 52 C26 50 34 42 34 32 C34 22 26 14 16 12 L12 4 Z"),
                rect(14, 8, 3, 48)],
    "handwraps": [rect(12, 24, 40, 30, 8), rect(12, 12, 10, 16, 4), rect(23, 9, 10, 18, 4), rect(34, 9, 10, 18, 4),
                  rect(45, 14, 9, 16, 4), dark_line((12, 34), (52, 30)), dark_line((12, 44), (52, 40))],
    "throwing_axe": [rect(14, 30, 8, 30, 3), path("M20 28 C26 10 44 6 54 12 C48 20 44 28 20 34 Z"),
                     rect(36, 34, 8, 26, 3), path("M42 32 C48 18 58 16 62 20 C58 26 54 32 42 38 Z")],
    # ---------------------------------------------------------------- armour and jewellery
    "shield": [path("M32 4 L56 12 L56 30 C56 46 44 56 32 62 C20 56 8 46 8 30 L8 12 Z")],
    "head": [path("M10 40 C10 16 22 8 32 8 C42 8 54 16 54 40 L54 48 L42 48 L42 34 L22 34 L22 48 L10 48 Z")],
    "face": [path("M10 22 C10 12 54 12 54 22 C54 40 44 54 32 54 C20 54 10 40 10 22 Z"), rect(18, 26, 10, 6, 3), rect(36, 26, 10, 6, 3)],
    "chest": [poly((20, 6), (26, 12), (38, 12), (44, 6), (58, 16), (52, 28), (46, 24), (46, 58), (18, 58), (18, 24), (12, 28), (6, 16))],
    "shoulders": [path("M4 34 C4 18 18 12 28 16 L28 40 Z"), path("M60 34 C60 18 46 12 36 16 L36 40 Z")],
    "back": [poly((20, 6), (44, 6), (54, 58), (32, 52), (10, 58))],
    "arms": [rect(14, 14, 36, 14, 5), rect(18, 34, 28, 14, 5)],
    "hands": [path("M16 60 L16 30 C16 26 22 26 22 30 L22 14 C22 10 28 10 28 14 L28 10 C28 6 34 6 34 10 L34 12 C34 8 40 8 40 12 L40 18 C40 14 46 14 46 18 L46 40 C46 52 40 60 34 60 Z")],
    "waist": [rect(4, 26, 56, 12, 3), rect(24, 22, 16, 20, 3)],
    "legs": [poly((16, 6), (48, 6), (50, 58), (36, 58), (32, 24), (28, 58), (14, 58))],
    "feet": [path("M18 6 L34 6 L34 38 L54 44 C58 46 58 58 52 58 L14 58 C12 58 12 54 12 50 Z")],
    "ring": [ring(32, 38, 18, 7), poly((24, 12), (40, 12), (36, 22), (28, 22))],
    "neck": [path("M10 8 C10 30 22 40 32 40 C42 40 54 30 54 8"), poly((32, 36), (42, 46), (32, 60), (22, 46))],
    # ---------------------------------------------------------------- everything else
    "potion": [rect(26, 4, 12, 12, 2), path("M26 16 L26 24 C14 30 10 38 10 44 A22 18 0 0 0 54 44 C54 38 50 30 38 24 L38 16 Z")],
    "food": [path("M12 40 C12 24 22 16 34 16 C46 16 54 26 54 36 C54 48 44 56 30 56 C18 56 12 50 12 40 Z"),
             rect(44, 6, 6, 18, 3)],
    "bandage": [rect(6, 22, 52, 20, 6), rect(26, 22, 12, 20)],
    "scroll": [rect(14, 10, 36, 44, 3), rect(8, 6, 48, 10, 5), rect(8, 48, 48, 10, 5)],
    "bag": [path("M20 14 L44 14 L40 22 C54 28 58 40 56 50 C54 58 10 58 8 50 C6 40 10 28 24 22 Z"), rect(22, 6, 20, 10, 3)],
    "gem": [poly((18, 8), (46, 8), (58, 24), (32, 58), (6, 24))],
    "key": [ring(18, 20, 12, 7), rect(26, 18, 32, 8, 2), rect(46, 24, 6, 12), rect(54, 24, 5, 9)],
    "coin": [circle(32, 32, 26), ring(32, 32, 18, 3)],
}


# A snowflake arm, thick enough to read at sigil size, with a barb near each end.
_SNOW_ARM = [(28, 2), (36, 2), (36, 9), (42, 4), (46, 9), (36, 17), (36, 47), (46, 55), (42, 60), (36, 55), (36, 62),
             (28, 62), (28, 55), (22, 60), (18, 55), (28, 47), (28, 17), (18, 9), (22, 4), (28, 9)]

# Phase 22: small marks in a spell or item icon's corner (drawn in the same 64x64 box, then scaled down).
SIGILS: dict[str, list[str]] = {
    "flame": [path("M32 2 C40 16 54 24 54 40 A22 20 0 0 1 10 40 C10 28 18 22 22 10 C26 18 28 22 32 24 C34 16 32 8 32 2 Z")],
    "snow": [poly(*_SNOW_ARM), poly(*rot(_SNOW_ARM, 60)), poly(*rot(_SNOW_ARM, 120))],
    "spark": [star(32, 32, 30, 8, 4)],
    "drop": [path("M32 4 C32 4 12 30 12 42 A20 20 0 0 0 52 42 C52 30 32 4 32 4 Z")],
    "skull": [path("M10 30 C10 14 20 6 32 6 C44 6 54 14 54 30 C54 40 48 44 46 46 L46 58 L18 58 L18 46 C16 44 10 40 10 30 Z"),
              dark(circle(23, 30, 7)), dark(circle(41, 30, 7)), dark(poly((32, 38), (36, 46), (28, 46)))],
    "blade": [poly((50, 4), (60, 4), (60, 14), (24, 50), (14, 40)), poly((8, 42), (22, 56), (18, 60), (4, 46))],
    "fang": [path("M10 8 L28 8 C28 28 24 48 18 60 C14 44 10 28 10 8 Z"), path("M36 8 L54 8 C54 28 50 48 44 60 C40 44 36 28 36 8 Z")],
    "cross": [rect(24, 6, 16, 52, 3), rect(6, 24, 52, 16, 3)],
    "shield": [path("M32 4 L56 12 L56 30 C56 46 44 56 32 62 C20 56 8 46 8 30 L8 12 Z")],
    "heart": [path("M32 58 C10 42 4 30 4 20 C4 10 12 4 20 4 C26 4 30 8 32 12 C34 8 38 4 44 4 C52 4 60 10 60 20 C60 30 54 42 32 58 Z")],
    "wings": [path("M30 40 C20 40 6 34 2 14 C12 20 20 20 30 22 Z"), path("M34 40 C44 40 58 34 62 14 C52 20 44 20 34 22 Z"),
              circle(32, 34, 7)],
    "fist": [rect(10, 26, 44, 30, 8), rect(10, 12, 11, 18, 4), rect(22, 8, 11, 20, 4), rect(34, 8, 11, 20, 4), rect(46, 14, 9, 16, 4)],
    "droplet": [path("M32 4 C32 4 12 30 12 42 A20 20 0 0 0 52 42 C52 30 32 4 32 4 Z"), dark(circle(24, 42, 4))],
    "thorns": [star(32, 32, 30, 16, 8, -90), dark(circle(32, 32, 8))],
    "eye": [path("M2 32 C14 12 50 12 62 32 C50 52 14 52 2 32 Z"), dark(circle(32, 32, 10))],
    "leaf": [path("M8 56 C8 24 28 6 58 6 C58 36 40 56 8 56 Z"), line((10, 54), (44, 20), w=3)],
    "boot": [path("M16 4 L34 4 L34 36 L54 42 C60 44 60 58 54 58 L12 58 C10 58 10 54 10 50 Z")],
    "ward": [ring(32, 32, 24, 7), poly((32, 16), (44, 32), (32, 48), (20, 32))],
    "paw": [path("M32 58 C18 58 16 44 22 38 C27 33 37 33 42 38 C48 44 46 58 32 58 Z"),
            circle(14, 30, 7), circle(24, 16, 7), circle(40, 16, 7), circle(50, 30, 7)],
    "portal": [ring(32, 32, 26, 6), ring(32, 32, 14, 6), circle(32, 32, 4)],
    "shout": [poly((6, 24), (22, 24), (54, 6), (54, 58), (22, 40), (6, 40))],
    "mask": [path("M6 12 C22 6 42 6 58 12 C58 40 46 58 32 58 C18 58 6 40 6 12 Z"), dark(rect(14, 22, 14, 8, 4)),
             dark(rect(36, 22, 14, 8, 4)), dark(path("M22 42 C28 48 36 48 42 42"))],
    "stars": [star(18, 20, 14, 6), star(46, 22, 12, 5), star(32, 46, 14, 6)],
    "chain": [ring(22, 32, 14, 7), ring(42, 32, 14, 7)],
    "swirl": ['<path d="M32 32 C32 26 40 26 40 32 C40 42 24 42 24 32 C24 18 50 18 50 32 C50 52 12 52 12 32 C12 10 58 10 58 30"'
              ' fill="none" stroke="%FILL%" stroke-width="8" stroke-linecap="round"/>'],
    "ghost": [path("M10 60 L10 28 C10 14 20 4 32 4 C44 4 54 14 54 28 L54 60 L46 52 L39 60 L32 52 L25 60 L18 52 Z"),
              dark(circle(24, 28, 5)), dark(circle(40, 28, 5))],
    "vine": [line((10, 58), (22, 40), (16, 24), (30, 8), w=6), path("M22 40 C34 40 42 32 44 22 C32 22 24 30 22 40 Z"),
             path("M17 26 C8 24 4 16 6 8 C14 10 18 18 17 26 Z")],
    "sun": [star(32, 32, 30, 20, 12), circle(32, 32, 16)],
    "box": [poly((32, 4), (58, 16), (32, 28), (6, 16)), poly((6, 16), (32, 28), (32, 60), (6, 48)), poly((58, 16), (58, 48), (32, 60), (32, 28))],
    "key": [ring(18, 20, 12, 7), rect(26, 18, 32, 8, 2), rect(46, 24, 6, 12), rect(54, 24, 5, 9)],
    "crack": [path("M32 4 L56 12 L56 30 C56 46 44 56 32 62 C20 56 8 46 8 30 L8 12 Z"),
              dark(poly((30, 6), (36, 22), (26, 32), (38, 44), (30, 60), (34, 44), (22, 32), (32, 22)))],
    "feather": [path("M54 4 C30 8 12 28 12 52 L18 46 C22 50 30 50 36 44 C30 42 28 40 26 36 C36 38 44 34 48 28 C42 28 38 26 36 22 C46 22 52 14 54 4 Z"),
                line((6, 60), (40, 20), w=3)],
}


def svg(shapes: list[str]) -> str:
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">\n'
            '<g fill="#ffffff" stroke="#1a1418" stroke-width="2.5" stroke-linejoin="round">\n'
            + "\n".join(shapes) + "\n</g>\n</svg>\n")


def main() -> int:
    check = "--check" in sys.argv
    OUT.mkdir(parents=True, exist_ok=True)
    stale = []
    for name, shapes in sorted(ICONS.items()):
        path_ = OUT / f"{name}.svg"
        text = svg(shapes).replace("%FILL%", "#ffffff")  # stroked outlines are the white part of the glyph
        if check:
            if not path_.exists() or path_.read_text(encoding="utf-8") != text:
                stale.append(path_.name)
        else:
            path_.write_text(text, encoding="utf-8", newline="\n")
    glyphs = json.dumps({"_comment": "GENERATED by tools/gen_icons.py. Do not edit. Each glyph is SVG shapes in a 64x64 box; "
                         "%FILL% is the glyph's colour (Phase 22: client/scripts/ui/icons.gd composes icons from these).",
                         "icons": {k: "\n".join(v) for k, v in sorted(ICONS.items())},
                         "sigils": {k: "\n".join(v) for k, v in sorted(SIGILS.items())}}, indent=1, sort_keys=True) + "\n"
    if check:
        if not GLYPHS_OUT.exists() or GLYPHS_OUT.read_text(encoding="utf-8") != glyphs:
            stale.append(GLYPHS_OUT.name)
    else:
        GLYPHS_OUT.write_text(glyphs, encoding="utf-8", newline="\n")
    extra = [p.name for p in OUT.glob("*.svg") if p.stem not in ICONS]
    if check and (stale or extra):
        print("stale or extra icons (run python3 tools/gen_icons.py):", ", ".join(stale + extra))
        return 1
    if not check:
        for p in OUT.glob("*.svg"):
            if p.stem not in ICONS:
                p.unlink()
        print(f"wrote {len(ICONS)} icons to {OUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
