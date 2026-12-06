#!/usr/bin/env python3
"""Spell effect sprites (Phase 23): flames, smoke, sparks, frost, holy light, lightning and a rune circle.

Every sprite is drawn here from noise and lines, original to the project and released CC0 (see
ASSETS.md); no third-party input. Sprites are white with the shape in the alpha channel, so one
sprite serves every school: the client tints it with the effect's colour (content/effects.json).

Most are flipbooks: a grid of frames that a particle plays through once over its life (birth at the
top left, death at the bottom right), so a flame licks up and dies down, a puff swells and thins and
a frost crystal turns and shatters. The lightning sheet holds four different bolts side by side, and
the rune circle is a single ground decal for area spells.

  python3 tools/gen_fx.py          write client/assets/fx/*.png and client/data/fx_sprites.json
  python3 tools/gen_fx.py --check  exit 1 if a committed sprite or the manifest is missing or stale

Needs numpy and Pillow (tools/requirements.txt), like gen_textures.py, whose noise it reuses. The
check compares pixels with a small tolerance, not file bytes.
"""
from __future__ import annotations

import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_textures import fbm  # noqa: E402  (the tools directory is not a package)

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "client" / "assets" / "fx"
MANIFEST = ROOT / "client" / "data" / "fx_sprites.json"


# --- helpers --------------------------------------------------------------------------------------

def grid(n: int) -> tuple[np.ndarray, np.ndarray]:
    """Pixel-centre coordinates of an n x n frame in -1..1, x to the right and y up."""
    c = (np.arange(n) + 0.5) / n * 2.0 - 1.0
    return c[None, :].repeat(n, 0), -c[:, None].repeat(n, 1)


def sample(field: np.ndarray, x: np.ndarray, y: np.ndarray) -> np.ndarray:
    """Bilinear lookup in a tileable field at pixel coordinates (wrapping)."""
    s = field.shape[0]
    x0 = np.floor(x).astype(int)
    y0 = np.floor(y).astype(int)
    fx = x - x0
    fy = y - y0
    x0 %= s
    y0 %= s
    x1 = (x0 + 1) % s
    y1 = (y0 + 1) % s
    top = field[y0, x0] * (1 - fx) + field[y0, x1] * fx
    bottom = field[y1, x0] * (1 - fx) + field[y1, x1] * fx
    return top * (1 - fy) + bottom * fy


def smoothstep(a: float, b: float, x: np.ndarray) -> np.ndarray:
    t = np.clip((x - a) / (b - a), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def rotate(x: np.ndarray, y: np.ndarray, angle: float) -> tuple[np.ndarray, np.ndarray]:
    c, s = math.cos(angle), math.sin(angle)
    return x * c + y * s, -x * s + y * c


def edge_fade(n: int) -> np.ndarray:
    """1 inside, 0 on the frame's outermost pixels: no frame bleeds into its neighbour."""
    x, y = grid(n)
    m = np.maximum(np.abs(x), np.abs(y))
    return 1.0 - smoothstep(0.9, 0.99, m)


def sheet(frames: list[np.ndarray], cols: int) -> np.ndarray:
    """Frames (alpha in 0..1) in rows of `cols`, left to right and top to bottom."""
    n = frames[0].shape[0]
    rows = (len(frames) + cols - 1) // cols
    out = np.zeros((rows * n, cols * n))
    for i, f in enumerate(frames):
        r, c = divmod(i, cols)
        out[r * n:(r + 1) * n, c * n:(c + 1) * n] = f
    return out


def strokes(n: int, lines: list[tuple[float, float, float, float, float]], glow: float, ss: int = 4) -> np.ndarray:
    """Antialiased lines (x0, y0, x1, y1 in -1..1 with y up, width in frame fractions), plus a soft glow
    `glow` frame-fractions wide around them. Returns alpha in 0..1."""
    big = Image.new("L", (n * ss, n * ss), 0)
    d = ImageDraw.Draw(big)
    for x0, y0, x1, y1, w in lines:
        p0 = ((x0 + 1) * 0.5 * n * ss, (1 - y0) * 0.5 * n * ss)
        p1 = ((x1 + 1) * 0.5 * n * ss, (1 - y1) * 0.5 * n * ss)
        width = max(1, round(w * n * ss))
        d.line([p0, p1], fill=255, width=width)
        r = width / 2.0  # round caps, so joints have no notches
        for p in (p0, p1):
            d.ellipse([p[0] - r, p[1] - r, p[0] + r, p[1] + r], fill=255)
    core = np.asarray(big.resize((n, n), Image.Resampling.LANCZOS), dtype=np.float64) / 255.0
    if glow <= 0:
        return np.clip(core, 0, 1)
    halo = Image.fromarray((np.clip(core, 0, 1) * 255).astype(np.uint8)).filter(
        ImageFilter.GaussianBlur(glow * n))
    soft = np.asarray(halo, dtype=np.float64) / 255.0
    return np.clip(core + soft * 1.6, 0.0, 1.0)


# --- sprites --------------------------------------------------------------------------------------

def flame(rng: np.random.Generator) -> np.ndarray:
    """A tongue of fire licking upward, then dying down (16 frames): a round base, a wavering body whose
    upper part breaks into separate tongues, shorter and fainter as it burns out."""
    n = 128
    sway = fbm(256, 4, 3, rng)
    erode = fbm(256, 8, 4, rng)
    x, y = grid(n)
    fade = edge_fade(n)
    frames = []
    for k in range(16):
        t = k / 15.0
        flare = float(smoothstep(0.0, 0.25, np.float64(t)))
        height = 1.55 * (0.72 + 0.28 * flare) * (1.0 - 0.5 * t)
        r = (y + 0.82) / height  # 0 at the base, 1 at the tip
        rc = np.clip(r, 0.0, 1.0)
        scroll = k * 16.0  # the noise climbs through the flame
        dx = (sample(sway, (x + 1) * 40.0, (1 - y) * 40.0 + scroll) - 0.5) * 0.9 * rc ** 1.3
        xs = x + dx
        base = np.sqrt(np.clip((r + 0.14) / 0.3, 0.0, 1.0))  # the rounded foot
        width = 0.42 * (0.8 + 0.2 * (1.0 - t)) * base * (1.0 - rc) ** 0.85
        inside = (r > -0.14) & (r < 1.0)
        body = np.where(inside, smoothstep(0.0, 0.4, 1.0 - np.abs(xs) / np.maximum(width, 1e-3)), 0.0)
        bite = sample(erode, (x + 1) * 64.0 + 17.0, (1 - y) * 64.0 + scroll * 1.7)
        a = np.clip(body * 1.35 - np.clip(bite - 0.25, 0.0, 1.0) * 4.0 * rc ** 0.7, 0.0, 1.0)
        a *= 0.5 + 0.5 * (1.0 - rc) + 0.25 * (bite - 0.5)  # denser at the heart, thinner up the tongue
        a *= (1.0 - float(smoothstep(0.5, 1.0, np.float64(t)))) ** 0.5  # dies down to nothing by the last frame
        frames.append(a * fade)
    return sheet(frames, 4)


def smoke(rng: np.random.Generator) -> np.ndarray:
    """A billowing puff of a few lumps that swells, rises a little and thins away (16 frames)."""
    n = 128
    noise = fbm(256, 4, 5, rng)
    x, y = grid(n)
    fade = edge_fade(n)
    lumps = [(rng.uniform(-0.28, 0.28), rng.uniform(-0.22, 0.22), rng.uniform(0.22, 0.32)) for _ in range(6)]
    frames = []
    for k in range(16):
        t = k / 15.0
        spread = 1.0 + 0.7 * t
        dens = np.zeros_like(x)
        for lx, ly, lr in lumps:
            rr = lr * (1.0 + 0.8 * t)
            dens += np.exp(-((x - lx * spread) ** 2 + (y - ly * spread - 0.12 * t) ** 2) / (rr * rr))
        billow = sample(noise, (x + 1) * 64.0 + k * 2.0, (1 - y) * 64.0 - k * 5.0)
        a = smoothstep(0.25, 1.1, dens * (0.2 + 1.2 * billow)) * (0.55 + 0.6 * billow)
        a *= float(smoothstep(0.0, 0.12, np.float64(t) + 0.04)) * (1.0 - t) ** 1.2 * 0.9
        frames.append(np.clip(a, 0, 1) * fade)
    return sheet(frames, 4)


def spark(rng: np.random.Generator) -> np.ndarray:
    """A four-pointed glint that turns and shrinks away (16 frames)."""
    n = 64
    x0, y0 = grid(n)
    fade = edge_fade(n)
    frames = []
    for k in range(16):
        t = k / 15.0
        size = 1.0 - 0.65 * t
        x, y = rotate(x0, y0, t * math.pi / 3.0)
        x, y = x / size, y / size
        long_rays = np.exp(-(y / 0.06) ** 2) * np.clip(1 - np.abs(x), 0, 1) ** 2.5 \
            + np.exp(-(x / 0.06) ** 2) * np.clip(1 - np.abs(y), 0, 1) ** 2.5
        dx, dy = rotate(x, y, math.pi / 4.0)
        short_rays = (np.exp(-(dy / 0.05) ** 2) * np.clip(1 - np.abs(dx) / 0.55, 0, 1) ** 2
                      + np.exp(-(dx / 0.05) ** 2) * np.clip(1 - np.abs(dy) / 0.55, 0, 1) ** 2) * 0.6
        core = np.exp(-(x * x + y * y) / 0.02)
        a = np.clip(long_rays + short_rays + core, 0, 1) * (1.0 - t ** 1.5)
        frames.append(a * fade)
    return sheet(frames, 4)


def frost(rng: np.random.Generator) -> np.ndarray:
    """A six-armed ice crystal that turns, then breaks apart (16 frames)."""
    n = 64
    fade = edge_fade(n)
    branch = [(0.32, 0.22), (0.55, 0.16)]  # (where along the arm, branch length)
    frames = []
    for k in range(16):
        t = k / 15.0
        spin = t * math.pi / 4.0
        burst = smoothstep(0.55, 1.0, np.float64(t)) * 0.35  # arms drift outward as it shatters
        scale = 0.75 + 0.2 * t
        lines = []
        for arm in range(6):
            a = spin + arm * math.pi / 3.0
            ox, oy = math.cos(a) * burst, math.sin(a) * burst
            tip = 0.85 * scale
            lines.append((ox, oy, ox + math.cos(a) * tip, oy + math.sin(a) * tip, 0.055))
            for along, length in branch:
                bx, by = ox + math.cos(a) * along * scale, oy + math.sin(a) * along * scale
                for side in (-1, 1):
                    b = a + side * math.pi / 3.0
                    lines.append((bx, by, bx + math.cos(b) * length * scale, by + math.sin(b) * length * scale, 0.04))
        alpha = strokes(n, lines, 0.05)
        frames.append(alpha * (1.0 - smoothstep(0.6, 1.0, np.float64(t))) * fade)
    return sheet(frames, 4)


def holy(rng: np.random.Generator) -> np.ndarray:
    """A burst of rays around a bright heart that open out, then fade (16 frames)."""
    n = 64
    x, y = grid(n)
    fade = edge_fade(n)
    r = np.sqrt(x * x + y * y)
    ang = np.arctan2(y, x)
    frames = []
    for k in range(16):
        t = k / 15.0
        reach = 0.45 + 0.5 * smoothstep(0.0, 0.5, np.float64(t))
        turn = t * 0.25
        rays = np.abs(np.cos((ang + turn) * 4.0)) ** 30 + 0.55 * np.abs(np.cos((ang - turn) * 4.0 + math.pi / 4)) ** 40
        rays *= np.clip(1.0 - r / reach, 0, 1) ** 1.5
        heart = np.exp(-(r * r) / (0.03 + 0.03 * t))
        halo = np.exp(-((r - reach * 0.55) / 0.08) ** 2) * 0.35
        a = np.clip(rays + heart + halo, 0, 1) * (1.0 - t ** 1.3)
        frames.append(a * fade)
    return sheet(frames, 4)


def glow(rng: np.random.Generator) -> np.ndarray:
    """A soft round light (one frame): projectile heads and motes."""
    n = 128
    x, y = grid(n)
    r = np.sqrt(x * x + y * y)
    return np.clip(np.exp(-(r * r) / 0.08) + 0.35 * np.clip(1 - r, 0, 1) ** 2, 0, 1) * edge_fade(n)


def bolt(rng: np.random.Generator) -> np.ndarray:
    """Four lightning bolts side by side, each 64 x 256, top to bottom, with a branch or two."""
    w, h = 64, 256
    out = np.zeros((h, w * 4))
    for k in range(4):
        pts = [(0.0, 1.0), (0.0, -1.0)]
        # Midpoint displacement: each pass halves the segments and jitters the new points sideways.
        jitter = 0.35
        for _ in range(6):
            nxt = [pts[0]]
            for (ax, ay), (bx, by) in zip(pts, pts[1:]):
                nxt.append(((ax + bx) / 2 + rng.uniform(-jitter, jitter), (ay + by) / 2))
                nxt.append((bx, by))
            pts = nxt
            jitter *= 0.55
        pts = [(float(np.clip(px, -0.55, 0.55)), py) for px, py in pts]
        lines = [(ax, ay, bx, by, 0.045) for (ax, ay), (bx, by) in zip(pts, pts[1:])]
        for _ in range(1 + k % 2):  # a branch or two off the upper half
            i = int(rng.integers(len(pts) // 5, len(pts) // 2))
            bx, by = pts[i]
            side = 1 if rng.random() < 0.5 else -1
            for _ in range(8):
                nx = float(np.clip(bx + side * rng.uniform(0.02, 0.12), -0.9, 0.9))
                ny = by - rng.uniform(0.04, 0.09)
                lines.append((bx, by, nx, ny, 0.03))
                bx, by = nx, ny
        # Draw on a square canvas squeezed to the strip: x spans -1..1 across 64 px, y across 256.
        tall = strokes(h, [(lx0 * 0.25, ly0, lx1 * 0.25, ly1, lw * 0.25) for lx0, ly0, lx1, ly1, lw in lines], 0.012)
        strip = tall[:, h // 2 - w // 2:h // 2 + w // 2]
        side_fade = 1.0 - smoothstep(0.85, 0.99, np.abs(np.linspace(-1, 1, w)))[None, :]
        strip = strip * side_fade
        out[:, k * w:(k + 1) * w] = strip
    return out


def runes(rng: np.random.Generator) -> np.ndarray:
    """An area spell's circle on the ground (one frame, 512 x 512): two rings with runes between them, a
    six-pointed star inside, and a small ring at the heart. Its outer ring, at 0.95 of the half-width
    (effects.gd RUNE_EDGE), is drawn at the spell's radius."""
    n = 512
    lines = []

    def circle(r: float, w: float, segs: int = 96) -> None:
        for i in range(segs):
            a0, a1 = i * math.tau / segs, (i + 1) * math.tau / segs
            lines.append((math.cos(a0) * r, math.sin(a0) * r, math.cos(a1) * r, math.sin(a1) * r, w))

    circle(0.95, 0.012)
    circle(0.80, 0.007)
    circle(0.20, 0.006, 48)
    # The star: two triangles touching the inner ring.
    for off in (0.0, math.pi / 3.0):
        corners = [(math.cos(off + math.pi / 2 + i * math.tau / 3) * 0.79, math.sin(off + math.pi / 2 + i * math.tau / 3) * 0.79)
                   for i in range(3)]
        for i in range(3):
            (ax, ay), (bx, by) = corners[i], corners[(i + 1) % 3]
            lines.append((ax, ay, bx, by, 0.006))
    # Runes: each a few strokes on a 3 x 3 lattice of points, standing on the circle.
    lattice = [(gx, gy) for gy in (-1, 0, 1) for gx in (-1, 0, 1)]
    count = 24
    for i in range(count):
        a = i * math.tau / count + math.tau / count / 2
        cx, cy = math.cos(a) * 0.875, math.sin(a) * 0.875
        ux, uy = -math.sin(a), math.cos(a)  # along the ring
        vx, vy = math.cos(a), math.sin(a)  # outward
        size = 0.035
        for _ in range(int(rng.integers(2, 5))):
            p, q = rng.choice(len(lattice), 2, replace=False)
            (px, py), (qx, qy) = lattice[p], lattice[q]
            lines.append((cx + (px * ux + py * vx) * size, cy + (px * uy + py * vy) * size,
                          cx + (qx * ux + qy * vx) * size, cy + (qx * uy + qy * vy) * size, 0.006))
    a = strokes(n, lines, 0.01, ss=2)
    x, y = grid(n)
    r = np.sqrt(x * x + y * y)
    wash = 0.12 * smoothstep(0.98, 0.6, r) * (1 - smoothstep(0.0, 0.3, 0.8 - r) * 0.5)  # a faint fill
    return np.clip(a + wash, 0, 1) * (1.0 - smoothstep(0.97, 1.0, r))


def raindrop(rng: np.random.Generator) -> np.ndarray:
    """A falling streak of rain (one frame, 16 x 128): thin, brightest toward its lower, leading end, and
    fading out at both ends (Phase 24 weather)."""
    w, h = 16, 128
    rows, cols = np.mgrid[0:h, 0:w]
    x = (cols + 0.5) / w * 2.0 - 1.0
    y = 1.0 - (rows + 0.5) / h * 2.0  # +1 at the top
    across = np.exp(-(x * x) / 0.1)
    along = smoothstep(-1.0, -0.78, y) * (1.0 - smoothstep(0.3, 0.98, y)) * (0.45 + 0.55 * (1.0 - y) / 2.0)
    return np.clip(across * along, 0.0, 1.0)


def snowflake(rng: np.random.Generator) -> np.ndarray:
    """A soft flake (one frame): a round fuzzy core with a faint six-armed glint (snow and ash)."""
    n = 64
    x, y = grid(n)
    r = np.sqrt(x * x + y * y)
    a = np.arctan2(y, x)
    core = np.exp(-(r * r) / 0.18)
    arms = np.clip(np.cos(a * 6.0), 0.0, 1.0) ** 8 * np.clip(1.0 - r / 0.85, 0.0, 1.0) * 0.45
    return np.clip(core + arms, 0.0, 1.0) * edge_fade(n)


# name -> (draw, columns, rows, scale, upright). `scale`: how much bigger the quad is than a plain spark
# of the same size (the shape fills less of its frame and fades at the edge). `upright`: never spun.
SPRITES = {
    "flame": (flame, 4, 4, 3.2, True),
    "smoke": (smoke, 4, 4, 2.6, False),
    "spark": (spark, 4, 4, 3.0, False),
    "frost": (frost, 4, 4, 1.8, False),
    "holy": (holy, 4, 4, 3.4, False),
    "glow": (glow, 1, 1, 3.0, False),
    "bolt": (bolt, 4, 1, 1.0, True),
    "runes": (runes, 1, 1, 1.0, True),
    "raindrop": (raindrop, 1, 1, 1.0, True),
    "snowflake": (snowflake, 1, 1, 1.0, False),
}


def render(name: str) -> np.ndarray:
    # A seed per sprite from its name, so adding one never changes another.
    seed = sum((i + 1) * ord(ch) for i, ch in enumerate(name)) + 23
    alpha = SPRITES[name][0](np.random.default_rng(seed))
    a = (np.clip(alpha, 0.0, 1.0) * 255.0 + 0.5).astype(np.uint8)
    rgba = np.empty(a.shape + (4,), dtype=np.uint8)
    rgba[..., :3] = 255
    rgba[..., 3] = a
    return rgba


def manifest() -> str:
    doc = {
        "_comment": "GENERATED by tools/gen_fx.py. Do not edit. Spell effect sprites: file, flipbook grid "
                    "(columns x rows, played once over a particle's life), size relative to a plain spark, "
                    "and whether it stays upright.",
    }
    for name, (_, cols, rows, scale, upright) in SPRITES.items():
        doc[name] = {"file": f"res://assets/fx/{name}.png", "hframes": cols, "vframes": rows,
                     "scale": scale, "upright": upright}
    return json.dumps(doc, indent=1, sort_keys=True) + "\n"


IMPORT = """[remap]

importer="texture"
type="CompressedTexture2D"

[params]

compress/mode=0
mipmaps/generate=true
process/fix_alpha_border=true
detect_3d/compress_to=0
"""


def main() -> int:
    check = "--check" in sys.argv
    OUT.mkdir(parents=True, exist_ok=True)
    stale = []
    for name in SPRITES:
        pixels = render(name)
        path = OUT / f"{name}.png"
        if check:
            if not path.exists():
                stale.append(f"client/assets/fx/{name}.png (missing)")
                continue
            old = np.asarray(Image.open(path).convert("RGBA"), dtype=np.int16)
            diff = np.abs(old - pixels.astype(np.int16)) if old.shape == pixels.shape else None
            if diff is None or diff.max() > 3 or diff.mean() > 0.05:
                stale.append(f"client/assets/fx/{name}.png")
            continue
        Image.fromarray(pixels, "RGBA").save(path, optimize=True)
        imp = path.with_suffix(".png.import")
        if not imp.exists():  # Godot fills in the rest on import; keep its version once it has
            imp.write_text(IMPORT, encoding="utf-8")
    text = manifest()
    if check:
        if not MANIFEST.exists() or MANIFEST.read_text(encoding="utf-8") != text:
            stale.append("client/data/fx_sprites.json")
        known = {f"{n}.png" for n in SPRITES}
        extra = sorted(p.name for p in OUT.glob("*.png") if p.name not in known)
        if stale or extra:
            for s in stale:
                print(f"stale: {s}")
            for e in extra:
                print(f"not made by this script: client/assets/fx/{e}")
            print("run: python3 tools/gen_fx.py")
            return 1
        print(f"fx sprites: {len(SPRITES)} up to date")
        return 0
    MANIFEST.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {len(SPRITES)} sprites to {OUT.relative_to(ROOT)} and {MANIFEST.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
