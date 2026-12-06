#!/usr/bin/env python3
"""The UI's drawn art (Phase 26): framed panels, windows, buttons and fields, a title ornament, and the
silhouettes of the login backdrop. Every image is drawn here, original to the project and released CC0
(ASSETS.md); no third-party input.

Frames: nine-slice textures for the theme (scripts/ui/game_theme.gd). Each is drawn at twice its size in
the UI (the client halves it with a size override), so it stays sharp on a 1440p or 4K screen where the
1280x720 UI is scaled up. A frame is a dark field in a bevelled bronze band with a gold hairline, an
inner shadow and a soft drop shadow; panels and windows add a garnet stud at each corner, and windows a
title band above a bronze rule. client/data/ui_frames.json gives each one's margins for the theme.

Backdrop (scripts/ui/backdrop.gd): three silhouette layers drawn over a sky shader, drifting at their
own speeds: a far range of mountains with a smoking volcano, the hill city of Emberhold with its keep,
towers and lit windows, and near rocks and pines. Embers and mist are drawn by the client.

  python3 tools/gen_ui.py          write client/assets/ui/*.png and client/data/ui_frames.json
  python3 tools/gen_ui.py --check  exit 1 if one is missing or stale (pixels within a small tolerance)

Needs numpy and Pillow (tools/requirements.txt).
"""
from __future__ import annotations

import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "client" / "assets" / "ui"
MANIFEST = ROOT / "client" / "data" / "ui_frames.json"
SCALE = 2  # texture pixels per UI pixel


def hexc(h: str) -> np.ndarray:
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (1, 3, 5)])


# The theme's palette (game_theme.gd).
BG = hexc("#17121b")
BG_SOFT = hexc("#221a28")
BRONZE = hexc("#8a6a3a")
BRONZE_LIT = hexc("#e2be74")
BRONZE_DARK = hexc("#3e2e1a")
GOLD = hexc("#c9a45a")
OUTLINE = hexc("#0a0709")
GARNET = hexc("#8c1f24")


def smooth(e0: float, e1: float, x: np.ndarray) -> np.ndarray:
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def band(t: np.ndarray, a: float, b: float, aa: float = 1.0) -> np.ndarray:
    """Coverage of depth t in [a, b), anti-aliased over aa pixels."""
    return np.clip(t - a + 0.5 * aa, 0, aa) / aa * np.clip(b - t + 0.5 * aa, 0, aa) / aa


def rrect_sdf(w: int, h: int, x0: float, y0: float, x1: float, y1: float, r: float):
    """Signed distance to a rounded rectangle (negative inside) at pixel centres, and its gradient."""
    ys, xs = np.mgrid[0:h, 0:w].astype(np.float64) + 0.5
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    hx, hy = (x1 - x0) / 2 - r, (y1 - y0) / 2 - r
    qx, qy = np.abs(xs - cx) - hx, np.abs(ys - cy) - hy
    ox, oy = np.maximum(qx, 0), np.maximum(qy, 0)
    d = np.hypot(ox, oy) + np.minimum(np.maximum(qx, qy), 0) - r
    # Outward normal: towards the nearest edge.
    nx = np.where(ox > 0, ox, np.where(qx > qy, 1.0, 0.0)) * np.sign(xs - cx)
    ny = np.where(oy > 0, oy, np.where(qy >= qx, 1.0, 0.0)) * np.sign(ys - cy)
    ln = np.maximum(np.hypot(nx, ny), 1e-9)
    return d, nx / ln, ny / ln


def grain(h: int, w: int, seed: int, scale: float = 0.03) -> np.ndarray:
    rng = np.random.default_rng(seed)
    n = rng.random((h // 4 + 2, w // 4 + 2))
    img = Image.fromarray((n * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
    return (np.asarray(img, dtype=np.float64) / 255.0 - 0.5) * 2 * scale


def over(dst_rgb, dst_a, rgb, a):
    """Paint colour rgb at coverage a over (dst_rgb, dst_a), straight alpha."""
    out_a = a + dst_a * (1 - a)
    safe = np.maximum(out_a, 1e-9)[..., None]
    out_rgb = (rgb * a[..., None] + dst_rgb * (dst_a * (1 - a))[..., None]) / safe
    return out_rgb, out_a


def to_rgba(rgb: np.ndarray, a: np.ndarray) -> np.ndarray:
    return np.dstack([np.clip(rgb, 0, 1), np.clip(a, 0, 1)[..., None]]).__mul__(255).round().astype(np.uint8)


# --- frames ---------------------------------------------------------------------------------------

def frame(w: int, h: int, *, shadow: float, radius: float, ring: list[tuple[str, float]], fill, fill_alpha: float,
          studs: bool, title: float = 0.0, seed: int = 1, bevel: float = 0.55, stud_r: float = 6.2,
          glow=None) -> np.ndarray:
    """A framed panel w x h UI pixels: the frame starts `shadow` in from the texture's edge.
    ring lists the frame's layers outside in: (kind, width) with kind outline / bronze / gap / gold / thin.
    glow, a colour, lights the field just inside the ring (a lit hotbar slot)."""
    W, H, S = w * SCALE, h * SCALE, SCALE
    o = shadow * S
    d, nx, ny = rrect_sdf(W, H, o, o, W - o, H - o, radius * S)
    t = -d  # depth into the frame from its outer edge, texture pixels
    rgb = np.zeros((H, W, 3))
    a = np.zeros((H, W))
    # Drop shadow outside the frame, heavier below.
    if shadow > 0:
        dsh, _, _ = rrect_sdf(W, H, o, o + 1.5 * S, W - o, H - o + 1.5 * S, radius * S)
        sh = (1 - smooth(-2 * S, shadow * S, dsh)) * 0.5
        rgb, a = over(rgb, a, np.zeros(3), sh)
    # The field.
    depth = sum(wd for _, wd in ring) * S
    g = grain(H, W, seed, 0.025)
    field = np.clip(fill[None, None, :] * (1 + g[..., None]), 0, 1) if not callable(fill) else fill(H, W)
    rgb, a = over(rgb, a, field, smooth(-0.5, 0.5, t) * fill_alpha)
    # Inner shadow just inside the frame.
    inner = band(t, depth, depth + 9 * S, 1.0) * (1 - smooth(depth, depth + 9 * S, t)) * 0.45
    rgb, a = over(rgb, a, np.zeros(3), inner * fill_alpha)
    # Light from the top left: bevelled bands are lit where their surface faces it.
    light = np.clip(-(nx * -0.6 + ny * -0.8), -1, 1)
    pos = 0.0
    for kind, wd in ring:
        cov = band(t, pos * S, (pos + wd) * S)
        if kind == "outline":
            col = np.broadcast_to(OUTLINE, (H, W, 3))
        elif kind == "gap":
            col = np.broadcast_to(BG * 0.55, (H, W, 3))
        elif kind == "gold":
            col = np.broadcast_to(GOLD, (H, W, 3))
            cov = cov * 0.85
        else:
            # Bronze: across the band a rounded profile (lit on its outer half when the light faces it),
            # along it a faint brushed grain.
            u = np.clip((t - pos * S) / max(wd * S, 1e-6), 0, 1)
            prof = np.cos((u - 0.35) * math.pi) * bevel
            shade = np.clip(0.5 + 0.5 * light * prof + 0.15 * (0.5 - u), 0, 1)
            if kind == "thin":
                shade = shade * 0.8 + 0.1
            lo = np.clip(shade * 2, 0, 1)[..., None]
            hi = np.clip(shade * 2 - 1, 0, 1)[..., None]
            col = np.where(shade[..., None] < 0.5, BRONZE_DARK * (1 - lo) + BRONZE * lo, BRONZE * (1 - hi) + BRONZE_LIT * hi)
            col = np.clip(col * (1 + grain(H, W, seed + 7, 0.06)[..., None]), 0, 1)
        rgb, a = over(rgb, a, col, cov)
        pos += wd
    if glow is not None:
        lit = smooth(depth - 0.5, depth + 0.5, t) * (1 - smooth(depth, depth + 6 * S, t)) * 0.85
        rgb, a = over(rgb, a, np.broadcast_to(glow, (H, W, 3)), lit)
    if title > 0:
        # A darker band under the frame's top, a bronze rule beneath it.
        ys = np.arange(H)[:, None] + 0.5
        top = o + depth
        inside = smooth(-0.5, 0.5, t - depth)
        band_cov = ((ys >= top) & (ys < top + title * S)).astype(float) * inside
        shade = 0.75 + 0.25 * (1 - (ys - top) / (title * S))
        rgb, a = over(rgb, a, np.broadcast_to(BG * 0.6, (H, W, 3)) * shade[..., None], band_cov)
        rule_t = top + title * S
        for y0, y1, col in ((rule_t, rule_t + S, BRONZE_LIT * 0.9), (rule_t + S, rule_t + 2 * S, BRONZE_DARK), (rule_t + 2 * S, rule_t + 3 * S, OUTLINE)):
            cov = np.clip(np.minimum(ys - y0 + 0.5, y1 - ys + 0.5), 0, 1) * inside
            rgb, a = over(rgb, a, np.broadcast_to(col, (H, W, 3)), cov)
    if studs:
        mid = (ring[0][1] + ring[1][1] / 2) if len(ring) > 1 else ring[0][1]
        c0 = o + (mid + radius * 0.3) * S
        for cx in (c0, W - c0):
            for cy in (c0, H - c0):
                rgb, a = stud(rgb, a, cx, cy, stud_r * S)
    return to_rgba(rgb, a)


def stud(rgb, a, cx: float, cy: float, r: float):
    """A bronze diamond stud with a domed garnet at its heart, lit from the top left."""
    H, W = a.shape
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float64) + 0.5
    dx, dy = xs - cx, ys - cy
    dia = (np.abs(dx) + np.abs(dy)) / r  # 1 at the diamond's edge
    cov = np.clip((1 - dia) * r / 1.2 + 0.5, 0, 1)
    rgb, a = over(rgb, a, np.broadcast_to(OUTLINE, (H, W, 3)), np.clip((1.12 - dia) * r / 1.2 + 0.5, 0, 1))
    facet = np.where(dx * 0.6 + dy * 0.8 < 0, 1.0, 0.35)  # two lit faces, two in shade
    col = BRONZE[None, None, :] * (0.55 + 0.5 * facet[..., None]) + BRONZE_LIT[None, None, :] * 0.25 * facet[..., None]
    rgb, a = over(rgb, a, np.clip(col, 0, 1), cov)
    gr = np.hypot(dx, dy) / (r * 0.42)
    gem = np.clip((1 - gr) * r * 0.42 / 1.1 + 0.5, 0, 1)
    dome = np.clip(1 - gr, 0, 1)
    gcol = GARNET[None, None, :] * (0.6 + 0.6 * dome[..., None])
    spec = np.exp(-(((dx + r * 0.14) ** 2 + (dy + r * 0.14) ** 2) / (r * 0.12) ** 2))
    gcol = gcol + spec[..., None] * 0.8
    return over(rgb, a, np.clip(gcol, 0, 1), gem)


def gradient_fill(top: np.ndarray, bottom: np.ndarray, seed: int):
    def f(H, W):
        v = np.linspace(0, 1, H)[:, None, None]
        base = top[None, None, :] * (1 - v) + bottom[None, None, :] * v
        return np.clip(base * (1 + grain(H, W, seed, 0.02)[..., None]), 0, 1)
    return f


PANEL_RING = [("outline", 1.0), ("bronze", 4.0), ("gap", 1.0), ("gold", 0.75)]
BUTTON_RING = [("outline", 1.0), ("bronze", 2.5)]
THIN_RING = [("outline", 1.0), ("thin", 1.5)]


def frames() -> dict[str, tuple[np.ndarray, dict]]:
    """name -> (pixels, the theme's margins in UI pixels)."""
    out = {}
    out["panel"] = (frame(64, 64, shadow=6, radius=6, ring=PANEL_RING, fill=BG, fill_alpha=0.95, studs=True, seed=11),
                    {"texture": 20, "expand": 6, "content": 12})
    out["window"] = (frame(64, 96, shadow=6, radius=6, ring=PANEL_RING, fill=BG, fill_alpha=0.97, studs=True, title=30, seed=12),
                     {"texture": 20, "texture_top": 52, "expand": 6.0 + 6.75, "expand_top": 6.0 + 6.75 + 33, "title_height": 36})
    out["tooltip"] = (frame(32, 32, shadow=3, radius=4, ring=THIN_RING, fill=BG_SOFT, fill_alpha=0.97, studs=False, seed=13),
                      {"texture": 9, "expand": 3, "content": 7})
    out["button_normal"] = (frame(48, 32, shadow=0, radius=4, ring=BUTTON_RING, fill=gradient_fill(hexc("#30243a"), hexc("#18121c"), 14),
                                  fill_alpha=1.0, studs=False, seed=14), {"texture": 8, "content_x": 10, "content_y": 6})
    out["button_hover"] = (frame(48, 32, shadow=0, radius=4, ring=BUTTON_RING, fill=gradient_fill(hexc("#46303a"), hexc("#22161c"), 15),
                                 fill_alpha=1.0, studs=False, seed=15, bevel=0.9), {"texture": 8, "content_x": 10, "content_y": 6})
    out["button_pressed"] = (frame(48, 32, shadow=0, radius=4, ring=BUTTON_RING, fill=gradient_fill(hexc("#0f0b12"), hexc("#241a28"), 16),
                                   fill_alpha=1.0, studs=False, seed=16, bevel=-0.6), {"texture": 8, "content_x": 10, "content_y": 6})
    dis = frame(48, 32, shadow=0, radius=4, ring=BUTTON_RING, fill=gradient_fill(hexc("#1e1a20"), hexc("#141116"), 17),
                fill_alpha=0.85, studs=False, seed=17).astype(np.float64)
    grey = dis[..., :3].mean(axis=2, keepdims=True)
    dis[..., :3] = dis[..., :3] * 0.35 + grey * 0.5
    out["button_disabled"] = (dis.round().astype(np.uint8), {"texture": 8, "content_x": 10, "content_y": 6})
    out["field"] = (frame(32, 32, shadow=0, radius=3, ring=[("outline", 1.0), ("thin", 1.0)],
                          fill=gradient_fill(hexc("#07050a"), hexc("#120e15"), 18), fill_alpha=1.0, studs=False, seed=18, bevel=-0.8),
                    {"texture": 6, "content_x": 8, "content_y": 6})
    out.update(hud_frames())
    return out


# --- the HUD (Phase 27) ---------------------------------------------------------------------------

HUD_RING = [("outline", 1.0), ("bronze", 2.5), ("gap", 0.75), ("gold", 0.5)]
SLOT_RING = [("outline", 1.0), ("bronze", 3.0), ("gap", 0.5), ("gold", 0.5)]
EMBER = hexc("#ff8a2a")


def bar_fill() -> np.ndarray:
    """A bar's fill in near-white, tinted by the client to each bar's colour: rounded ends, a sheen along
    its top and a shade along its bottom. It sits 2 UI pixels in from its edges, inside the trough's rim."""
    w, h, inset = 24, 16, 2.0
    W, H, S = w * SCALE, h * SCALE, SCALE
    d, _, _ = rrect_sdf(W, H, inset * S, inset * S, W - inset * S, H - inset * S, 2.0 * S)
    cov = np.clip(0.5 - d, 0, 1)
    ys = (np.arange(H)[:, None] + 0.5 - inset * S) / (H - 2 * inset * S)  # 0 at the fill's top, 1 at its bottom
    shade = 0.92 - 0.38 * smooth(0.35, 1.0, ys) + 0.08 * (1 - smooth(0.0, 0.3, ys))
    sheen = np.exp(-(((ys - 0.2) / 0.09) ** 2)) * 0.35
    v = np.clip(shade + sheen + grain(H, W, 31, 0.02), 0, 1)
    rgb = np.repeat(np.broadcast_to(v, (H, W))[..., None], 3, axis=2)
    return to_rgba(rgb, cov)


def jewel() -> np.ndarray:
    """A domed jewel in light grey, tinted by the client (the target's con colour)."""
    w = 16
    W, S = w * SCALE, SCALE
    ys, xs = np.mgrid[0:W, 0:W].astype(np.float64) + 0.5
    r = (w / 2 - 1.5) * S
    dx, dy = xs - W / 2, ys - W / 2
    gr = np.hypot(dx, dy) / r
    cov = np.clip((1 - gr) * r / 1.2 + 0.5, 0, 1)
    dome = np.clip(1 - gr, 0, 1)
    v = 0.45 + 0.5 * np.sqrt(dome)
    spec = np.exp(-(((dx + r * 0.32) ** 2 + (dy + r * 0.32) ** 2) / (r * 0.22) ** 2))
    v = np.clip(v + spec * 0.6, 0, 1)
    rgb = np.repeat(v[..., None], 3, axis=2)
    return to_rgba(rgb, cov)


def bezel() -> np.ndarray:
    """The bronze setting the jewel sits in: a ring with an open centre."""
    w = 16
    W, S = w * SCALE, SCALE
    ys, xs = np.mgrid[0:W, 0:W].astype(np.float64) + 0.5
    dx, dy = xs - W / 2, ys - W / 2
    rr = np.hypot(dx, dy) / S
    outer, inner = w / 2 - 0.25, w / 2 - 2.25
    rgb = np.zeros((W, W, 3))
    a = np.zeros((W, W))
    rgb, a = over(rgb, a, np.broadcast_to(OUTLINE, (W, W, 3)), band(rr * S, (inner - 0.6) * S, outer * S, S))
    light = np.clip(-(dx * -0.6 + dy * -0.8) / np.maximum(rr * S, 1e-6), -1, 1)
    shade = np.clip(0.5 + 0.45 * light, 0, 1)[..., None]
    col = BRONZE_DARK * (1 - shade) + BRONZE_LIT * shade
    rgb, a = over(rgb, a, col, band(rr * S, inner * S, (outer - 0.75) * S, S))
    return to_rgba(rgb, a)


def tab(fill, ring, seed: int, bevel: float) -> np.ndarray:
    """A tab: a frame whose bottom edge is cut away, so it opens onto the panel below it."""
    full = frame(40, 40, shadow=0, radius=4, ring=ring, fill=fill, fill_alpha=1.0, studs=False, seed=seed, bevel=bevel)
    return full[: 26 * SCALE]


def minimap_frame() -> np.ndarray:
    """A bronze bezel around the 180-pixel minimap (MINIMAP in world_ui.gd), 10 pixels wide, with a
    garnet stud at each corner and a gold pointer marking north at the top."""
    size, rim = 200, 10
    W, S = size * SCALE, SCALE
    o = 0.0
    d, nx, ny = rrect_sdf(W, W, o, o, W - o, W - o, 8 * S)
    t = -d
    hole, _, _ = rrect_sdf(W, W, rim * S, rim * S, W - rim * S, W - rim * S, 3 * S)
    rgb = np.zeros((W, W, 3))
    a = np.zeros((W, W))
    rim_cov = np.clip(0.5 - d, 0, 1) * np.clip(hole + 0.5, 0, 1)
    light = np.clip(-(nx * -0.6 + ny * -0.8), -1, 1)
    u = np.clip(t / (rim * S), 0, 1)
    prof = np.cos((u - 0.4) * math.pi) * 0.7
    shade = np.clip(0.5 + 0.5 * light * prof + 0.12 * (0.5 - u), 0, 1)
    lo = np.clip(shade * 2, 0, 1)[..., None]
    hi = np.clip(shade * 2 - 1, 0, 1)[..., None]
    col = np.where(shade[..., None] < 0.5, BRONZE_DARK * (1 - lo) + BRONZE * lo, BRONZE * (1 - hi) + BRONZE_LIT * hi)
    col = np.clip(col * (1 + grain(W, W, 41, 0.06)[..., None]), 0, 1)
    rgb, a = over(rgb, a, col, rim_cov)
    # Outlines at the outer edge and around the hole, and a gold hairline just outside the hole.
    rgb, a = over(rgb, a, np.broadcast_to(OUTLINE, (W, W, 3)), band(t, 0, S) * np.clip(0.5 - d, 0, 1))
    rgb, a = over(rgb, a, np.broadcast_to(OUTLINE, (W, W, 3)), band(hole, 0, 1.2 * S))
    rgb, a = over(rgb, a, np.broadcast_to(GOLD, (W, W, 3)), band(hole, 1.2 * S, 2.0 * S) * 0.85)
    for cx in (rim * S / 2 + 1.5 * S, W - rim * S / 2 - 1.5 * S):
        for cy in (rim * S / 2 + 1.5 * S, W - rim * S / 2 - 1.5 * S):
            rgb, a = stud(rgb, a, cx, cy, 5.5 * S)
    # North: a gold arrowhead over the top of the rim, pointing up.
    ys, xs = np.mgrid[0:W, 0:W].astype(np.float64) + 0.5
    cx, tip, base, half = W / 2, 0.5 * S, (rim + 3) * S, 6.5 * S
    inside = (ys >= tip) & (ys <= base)
    edge = half * (ys - tip) / (base - tip) - np.abs(xs - cx)
    arrow = np.clip(edge + 0.5, 0, 1) * np.clip(np.minimum(ys - tip, base - ys) + 0.5, 0, 1) * inside
    outline = np.clip(edge + 1.6 * S + 0.5, 0, 1) * np.clip(np.minimum(ys - tip + 1.2 * S, base + 1.2 * S - ys) + 0.5, 0, 1)
    rgb, a = over(rgb, a, np.broadcast_to(OUTLINE, (W, W, 3)), outline * (ys <= base + 1.2 * S))
    lit = np.where(xs < cx, 1.0, 0.7)[..., None]
    rgb, a = over(rgb, a, np.clip(GOLD * lit + 0.12, 0, 1), arrow)
    return to_rgba(rgb, a)


def hud_frames() -> dict[str, tuple[np.ndarray, dict]]:
    """The HUD's pieces: a lighter frame for the unit frames, chat and trays; bars; hotbar slots and spell
    gem sockets; tabs; the con jewel; the minimap's bezel."""
    out = {}
    out["hud"] = (frame(48, 48, shadow=4, radius=5, ring=HUD_RING, fill=BG, fill_alpha=0.8, studs=True, stud_r=3.6, seed=21),
                  {"texture": 12, "expand": 4, "content": 8})
    out["bar_trough"] = (frame(24, 16, shadow=0, radius=3, ring=[("outline", 1.0), ("thin", 1.0)],
                               fill=gradient_fill(hexc("#060408"), hexc("#16111a"), 22), fill_alpha=0.92, studs=False, seed=22,
                               bevel=-0.8), {"texture": 4, "content": 0})
    out["bar_fill"] = (bar_fill(), {"texture": 4, "content": 0})
    slot_fill = gradient_fill(hexc("#0c090e"), hexc("#1d1622"), 23)
    out["slot"] = (frame(32, 32, shadow=0, radius=4, ring=SLOT_RING, fill=slot_fill, fill_alpha=0.92, studs=False, seed=23, bevel=0.7),
                   {"texture": 9, "content": 0})
    out["slot_lit"] = (frame(32, 32, shadow=0, radius=4, ring=SLOT_RING, fill=slot_fill, fill_alpha=0.92, studs=False, seed=24,
                             bevel=1.0, glow=EMBER), {"texture": 9, "content": 0})
    out["gem_socket"] = (frame(48, 48, shadow=0, radius=24, ring=[("outline", 1.0), ("bronze", 3.0)],
                               fill=gradient_fill(hexc("#0b0910"), hexc("#1c1724"), 25), fill_alpha=0.92, studs=False, seed=25,
                               bevel=0.7), {"texture": 0, "content": 0})
    out["tab_selected"] = (tab(gradient_fill(hexc("#30243a"), hexc("#17121b"), 26), BUTTON_RING, 26, 0.9),
                           {"texture": 7, "texture_bottom": 1, "content_x": 7, "content_y": 4})
    out["tab_unselected"] = (tab(gradient_fill(hexc("#18131c"), hexc("#0e0b10"), 27), [("outline", 1.0), ("thin", 1.5)], 27, 0.4),
                             {"texture": 7, "texture_bottom": 1, "content_x": 7, "content_y": 4})
    out["tab_hovered"] = (tab(gradient_fill(hexc("#2a2030"), hexc("#141016"), 28), [("outline", 1.0), ("thin", 1.5)], 28, 0.9),
                          {"texture": 7, "texture_bottom": 1, "content_x": 7, "content_y": 4})
    out["jewel"] = (jewel(), {})
    out["bezel"] = (bezel(), {})
    out["minimap_frame"] = (minimap_frame(), {"rim": 10})
    return out


def rule() -> np.ndarray:
    """A title ornament: a gold line fading to its ends, a lozenge with a garnet at its middle and two
    smaller lozenges beside it."""
    w, h = 360 * SCALE, 24 * SCALE
    ys, xs = np.mgrid[0:h, 0:w].astype(np.float64) + 0.5
    cx, cy = w / 2, h / 2
    rgb = np.zeros((h, w, 3))
    a = np.zeros((h, w))
    fade = 1 - smooth(0.25, 0.98, np.abs(xs - cx) / cx)
    for off, wd, col in ((-2.2, 1.0, BRONZE_DARK), (0.0, 1.6, GOLD), (2.2, 1.0, BRONZE_DARK)):
        cov = np.clip(wd * SCALE / 2 - np.abs(ys - cy - off * SCALE) + 0.5, 0, 1) * fade
        rgb, a = over(rgb, a, np.broadcast_to(col, (h, w, 3)), cov * (0.9 if col is GOLD else 0.6))
    for dx, r in ((0, 10.5), (-34, 5.0), (34, 5.0)):
        rgb, a = stud(rgb, a, cx + dx * SCALE, cy, r * SCALE)
    return to_rgba(rgb, a)


# --- the backdrop ---------------------------------------------------------------------------------

BW, BH = 2400, 1350  # the backdrop's canvas; layers are drawn at twice this and reduced
HORIZON = 0.64
CRATER = (0.73 * BW, BH * 0.30 + 12)  # the volcano's crater (embers and smoke rise from it)
HILL_X = 0.30 * BW  # the crest of the city's hill
FORGE_X = HILL_X + 70  # the forge chimney's left side


def noise1d(n: int, period: float, octaves: int, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    out = np.zeros(n)
    amp, norm = 1.0, 0.0
    for _ in range(octaves):
        cells = int(n / period) + 3
        v = rng.random(cells)
        x = np.arange(n) / period
        i = np.floor(x).astype(int)
        f = x - i
        f = f * f * (3 - 2 * f)
        out += (v[i] * (1 - f) + v[i + 1] * f) * amp
        norm += amp
        amp *= 0.5
        period /= 2
    return out / norm


class _Fill:
    """Fills polygons into a mask by scanlines at pixel centres (even-odd) in numpy. Pillow's polygon
    filling differs between versions by a pixel along some edges, and --check runs on several."""

    def __init__(self, mask: np.ndarray) -> None:
        self.mask = mask

    def polygon(self, pts, fill: int) -> None:
        p = np.asarray(pts, dtype=np.float64)
        x0, y0 = p[:, 0], p[:, 1]
        x1, y1 = np.roll(x0, -1), np.roll(y0, -1)
        H, W = self.mask.shape
        top = max(int(np.floor(p[:, 1].min())), 0)
        bottom = min(int(np.ceil(p[:, 1].max())) + 1, H)
        if bottom <= top:
            return
        yc = np.arange(top, bottom, dtype=np.float64)[:, None] + 0.5
        crosses = (y0[None, :] <= yc) != (y1[None, :] <= yc)
        with np.errstate(divide="ignore", invalid="ignore"):
            xs = x0[None, :] + (yc - y0[None, :]) * (x1 - x0)[None, :] / (y1 - y0)[None, :]
        xs = np.sort(np.where(crosses, xs, np.inf), axis=1)
        cols = np.arange(W, dtype=np.float64) + 0.5
        for r in range(xs.shape[0]):
            row = xs[r][np.isfinite(xs[r])]
            for k in range(0, len(row) - 1, 2):
                self.mask[top + r, (cols >= row[k]) & (cols < row[k + 1])] = fill


def _layer(profile: np.ndarray, top_col: str, bottom_col: str, extra=None) -> np.ndarray:
    """A silhouette filled below `profile` (y per column at 2x), its colour shading from top_col at the
    canvas's horizon to bottom_col at its foot. extra(draw) adds shapes in the fill colour."""
    W, H = BW * 2, BH * 2
    # The silhouette is filled per column in numpy (a pixel is in if its centre is below the profile, the
    # profile joined straight between columns), and extra shapes by _Fill: Pillow's polygons differ
    # between its versions by a pixel along some edges.
    edge = np.interp(np.arange(W) + 0.5, np.arange(BW) * 2.0, np.asarray(profile, dtype=np.float64) * 2.0)
    fill = (np.arange(H)[:, None] + 0.5 >= edge[None, :]).astype(np.uint8) * 255
    if extra is not None:
        extra(_Fill(fill))
    m = np.asarray(Image.fromarray(fill, "L").resize((BW, BH), Image.BOX), dtype=np.float64) / 255.0
    v = np.clip((np.arange(BH)[:, None] - HORIZON * BH * 0.6) / (BH * 0.7), 0, 1)
    col = hexc(top_col)[None, None, :] * (1 - v[..., None]) + hexc(bottom_col)[None, None, :] * v[..., None]
    return np.dstack([np.broadcast_to(col, (BH, BW, 3)), m[..., None]])


def far_layer() -> np.ndarray:
    xs = np.arange(BW)
    # Rolling foothills and a sharper range of peaks behind them (ridged: 1 - |2n - 1|).
    roll = noise1d(BW, 420, 5, 101)
    peaks = 1 - np.abs(2 * noise1d(BW, 260, 5, 102) - 1)
    prof = BH * (HORIZON - 0.02) - roll * BH * 0.10 - peaks ** 1.6 * BH * 0.20
    # The volcano: a broad cone right of centre with a notched crater.
    vx, vtop = CRATER[0], CRATER[1] - 12
    cone = vtop + np.abs(xs - vx) * 0.62 + (np.abs(xs - vx) < 38) * (38 - np.abs(xs - vx)) * 0.35
    prof = np.minimum(prof, cone)
    img = _layer(prof, "#3b2443", "#5a2f45")
    # Lava glow in the crater and down a seam; smoke rising from it.
    ys, xx = np.mgrid[0:BH, 0:BW].astype(np.float64)
    glow = np.exp(-(((xx - vx) / 60) ** 2 + ((ys - vtop - 18) / 26) ** 2)) * img[..., 3]
    seam = np.exp(-((xx - vx - (ys - vtop) * 0.22 - 14 * np.sin(ys / 23) - 6 * np.sin(ys / 9)) / 4.5) ** 2) \
        * np.clip((ys - vtop) / 40, 0, 1) * np.clip(1 - (ys - vtop) / 170, 0, 1) ** 1.5 * img[..., 3]
    hot = np.clip(glow * 1.2 + seam * 0.9, 0, 1)
    img[..., :3] = img[..., :3] * (1 - hot[..., None]) + hexc("#ff8a3a")[None, None, :] * hot[..., None]
    smoke = smoke_plume(vx, vtop)
    rgb, a = over(img[..., :3], img[..., 3], hexc("#4a3346") * 0.9, smoke)
    return np.dstack([rgb, a[..., None]])


def smoke_plume(vx: float, vtop: float) -> np.ndarray:
    ys, xs = np.mgrid[0:BH, 0:BW].astype(np.float64)
    h = np.clip((vtop - ys) / (BH * 0.28), 0, 1)  # 0 at the crater, 1 high up
    centre = vx - 260 * h ** 1.6  # the plume leans with the wind
    width = 30 + 260 * h
    n = noise2d(BH, BW, 140, 5, 202)
    body = np.exp(-((xs - centre) / width) ** 2) * (ys < vtop + 10) * (1 - h) ** 0.6
    return np.clip(body * (0.35 + 0.65 * n) * 0.85, 0, 1)


def noise2d(h: int, w: int, period: float, octaves: int, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    out = np.zeros((h, w))
    amp, norm = 1.0, 0.0
    for _ in range(octaves):
        small = rng.random((int(h / period) + 2, int(w / period) + 2))
        img = Image.fromarray((small * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
        out += np.asarray(img, dtype=np.float64) / 255.0 * amp
        norm += amp
        amp *= 0.5
        period /= 2
    return out / norm


def city_ground() -> np.ndarray:
    """The city layer's ground line: its hill, and a low ridge running off to the right."""
    xs = np.arange(BW)
    hill = BH * 0.50 + ((xs - HILL_X) / (BW * 0.33)) ** 2 * BH * 0.24
    ridge = BH * (HORIZON + 0.03) - noise1d(BW, 300, 4, 303) * BH * 0.07
    return np.minimum(hill, ridge)


def forge_top() -> tuple[float, float]:
    """The top of the forge chimney's middle (embers rise from it)."""
    return FORGE_X + 13, float(city_ground()[int(FORGE_X + 13)]) - 168


def city_layer() -> np.ndarray:
    """The hill and Emberhold on it: walls, towers with pointed roofs, the keep and its spire, the forge
    chimney, lit windows; a long ridge running off to the right."""
    hill_x = HILL_X
    prof = city_ground()
    rng = np.random.default_rng(304)
    windows: list[tuple[float, float]] = []

    def ground(x: float) -> float:
        return float(prof[int(np.clip(x, 0, BW - 1))])

    def extra(d: _Fill) -> None:
        def rect(x0, y0, x1, y1):
            d.polygon([(x0 * 2, y0 * 2), (x1 * 2, y0 * 2), (x1 * 2, y1 * 2), (x0 * 2, y1 * 2)], fill=255)

        def roof(x0, x1, y, hgt):
            d.polygon([(x0 * 2, y * 2), ((x0 + x1), (y - hgt) * 2), (x1 * 2, y * 2)], fill=255)
        # The wall along the crest, with merlons.
        wx0, wx1 = hill_x - 300, hill_x + 330
        for x in range(int(wx0), int(wx1), 4):
            g = ground(x)
            rect(x, g - 40, x + 4.5, g + 4)
        for x in range(int(wx0), int(wx1), 16):
            rect(x, ground(x) - 49, x + 8, ground(x) - 38)
        # Towers on the wall, each with a pointed roof and a window or two.
        for tx, tw, th in ((wx0 - 6, 34, 120), (hill_x - 170, 30, 104), (hill_x + 175, 32, 116), (wx1 - 18, 36, 128)):
            g = ground(tx + tw / 2)
            rect(tx, g - th, tx + tw, g + 4)
            roof(tx - 6, tx + tw + 6, g - th, tw * 1.5)
            windows.append((tx + tw / 2, g - th + 26))
        # The keep, its spire, and a hall beside it.
        kx, kw = hill_x - 40, 92
        g = ground(kx + kw / 2)
        rect(kx, g - 210, kx + kw, g)
        for x in range(int(kx), int(kx + kw), 15):
            rect(x, g - 222, x + 8, g - 208)
        rect(kx + 30, g - 300, kx + 62, g - 210)
        roof(kx + 22, kx + 70, g - 300, 150)
        rect(kx + 92, g - 132, kx + 220, g)
        roof(kx + 86, kx + 226, g - 132, 52)
        for wy in (g - 175, g - 140, g - 100):
            windows.append((kx + 24, wy))
            windows.append((kx + kw - 24, wy))
        windows.append((kx + 46, g - 262))
        # The forge chimney, wide and squat, with houses huddled below the wall.
        fx = FORGE_X
        g = ground(fx)
        rect(fx, g - 160, fx + 26, g)
        rect(fx - 4, g - 168, fx + 30, g - 158)
        # Houses inside the wall above it, and more down the slopes in front, stepping down the hill.
        for i in range(30):
            hx = wx0 - 60 + i * 23 + rng.uniform(-8, 8)
            depth = rng.uniform(-10, 70) if wx0 < hx < wx1 else rng.uniform(20, 110)
            hg = ground(hx + 14) + depth * (1.0 if abs(hx + 14 - hill_x) > 120 else 0.35)
            hw, hh = rng.uniform(22, 36), rng.uniform(18, 40) + (34 if depth < 20 else 0)
            rect(hx, hg - hh, hx + hw, hg + 40)
            roof(hx - 3, hx + hw + 3, hg - hh, hw * rng.uniform(0.45, 0.8))
            if rng.random() < 0.75:
                windows.append((hx + hw * rng.uniform(0.3, 0.7), hg - hh + rng.uniform(8, max(9, hh - 8))))

    img = _layer(prof, "#221628", "#160e1a", extra)
    # Rim light from the volcano's glow on the right-hand edges.
    a = img[..., 3]
    edge = np.clip(a - np.roll(a, -3, axis=1), 0, 1) + np.clip(a - np.roll(a, 4, axis=0), 0, 1) * 0.6
    edge = np.asarray(Image.fromarray((np.clip(edge, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2)),
                      dtype=np.float64) / 255.0
    rim = edge * np.clip((np.arange(BW)[None, :] / BW - 0.1) * 1.2, 0, 1) * 0.55
    img[..., :3] = img[..., :3] * (1 - rim[..., None]) + hexc("#d26a3a")[None, None, :] * rim[..., None]
    # Lit windows: warm dots with a soft halo.
    ys, xx = np.mgrid[0:BH, 0:BW].astype(np.float64)
    lit = np.zeros((BH, BW))
    for wx, wy in windows:
        x0, x1, y0, y1 = int(wx - 12), int(wx + 13), int(wy - 14), int(wy + 15)
        sub_y, sub_x = ys[y0:y1, x0:x1], xx[y0:y1, x0:x1]
        core = ((np.abs(sub_x - wx) < 2.6) & (np.abs(sub_y - wy) < 4.2)).astype(float)
        halo = np.exp(-(((sub_x - wx) / 6) ** 2 + ((sub_y - wy) / 7) ** 2)) * 0.45
        lit[y0:y1, x0:x1] = np.maximum(lit[y0:y1, x0:x1], np.maximum(core, halo))
    lit *= a
    img[..., :3] = img[..., :3] * (1 - lit[..., None]) + hexc("#ffc46a")[None, None, :] * lit[..., None]
    return img


def near_layer() -> np.ndarray:
    """Rocks along the bottom and pines at both sides."""
    xs = np.arange(BW)
    rocks = BH * 0.90 - noise1d(BW, 160, 5, 405) * BH * 0.12 - np.exp(-((xs - 0.06 * BW) / 260) ** 2) * BH * 0.16 \
        - np.exp(-((xs - 0.97 * BW) / 220) ** 2) * BH * 0.12
    rng = np.random.default_rng(406)

    def extra(d: _Fill) -> None:
        for base_x, n, lo, hi in ((0.035 * BW, 4, 330, 520), (0.955 * BW, 3, 300, 470), (0.15 * BW, 2, 200, 280)):
            for i in range(n):
                x = base_x + rng.uniform(-110, 110)
                g = float(rocks[int(np.clip(x, 0, BW - 1))]) + 20
                pine(d, x, g, rng.uniform(lo, hi), rng)
    return _layer(rocks, "#0d080f", "#07040a", extra)


def pine(d: _Fill, x: float, ground: float, height: float, rng) -> None:
    """A pine: a trunk and tiers of drooping, ragged boughs narrowing to the top (drawn at 2x)."""
    top = ground - height
    d.polygon([((x - 5) * 2, ground * 2), ((x - 3) * 2, top * 2), ((x + 3) * 2, top * 2), ((x + 5) * 2, ground * 2)], fill=255)
    tiers = int(height / 26)
    for k in range(tiers):
        f = k / max(tiers - 1, 1)  # 0 at the foot, 1 at the top
        y = ground - height * (0.18 + 0.82 * f)
        half = (1 - f) * height * 0.26 + 10
        droop = 16 + 10 * (1 - f)
        pts = [(x * 2, (y - 30) * 2)]
        for side in (1, -1):
            for j in range(5):
                u = (j + 1) / 5
                jag = rng.uniform(-5, 5)
                pts_side = (x + side * half * u, y + droop * u * u + jag)
                pts.append((pts_side[0] * 2, pts_side[1] * 2))
            if side == 1:
                pts.append((x * 2, (y + 6) * 2))
        d.polygon(pts, fill=255)


def backdrop() -> dict[str, np.ndarray]:
    return {"backdrop_far": far_layer(), "backdrop_city": city_layer(), "backdrop_near": near_layer()}


# --- output ---------------------------------------------------------------------------------------

# Frames and the rule load as Images (the client makes half-size textures of them, which works under the
# headless renderer too); the backdrop's layers as textures with mipmaps, as they are drawn smaller.
IMPORT_IMAGE = """[remap]

importer="image"
type="Image"

[params]

"""
IMPORT_TEXTURE = """[remap]

importer="texture"
type="CompressedTexture2D"

[params]

compress/mode=0
mipmaps/generate=true
process/fix_alpha_border=true
detect_3d/compress_to=0
"""


def images() -> dict[str, np.ndarray]:
    out = {name: px for name, (px, _) in frames().items()}
    out["rule"] = rule()
    for name, img in backdrop().items():
        out[name] = (np.clip(img, 0, 1) * 255).round().astype(np.uint8)
    return out


def manifest() -> str:
    fx, fy = forge_top()
    doc = {"_comment": "Written by tools/gen_ui.py: each frame's margins in UI pixels (its texture is twice that size), "
                       "and where the backdrop's embers rise from, as fractions of its canvas.",
           "scale": SCALE, "frames": {name: m for name, (_, m) in frames().items()},
           "backdrop": {"size": [BW, BH], "crater": [round(CRATER[0] / BW, 4), round(CRATER[1] / BH, 4)],
                        "forge": [round(fx / BW, 4), round(fy / BH, 4)]}}
    return json.dumps(doc, indent=2) + "\n"


def main() -> int:
    check = "--check" in sys.argv[1:]
    OUT.mkdir(parents=True, exist_ok=True)
    stale = []
    imgs = images()
    for name, px in imgs.items():
        path = OUT / f"{name}.png"
        if check:
            if not path.exists():
                stale.append(f"client/assets/ui/{name}.png (missing)")
                continue
            old = np.asarray(Image.open(path).convert("RGBA"), dtype=np.int16)
            diff = np.abs(old - px.astype(np.int16)) if old.shape == px.shape else None
            if diff is None or diff.max() > 4 or diff.mean() > 0.05:
                stale.append(f"client/assets/ui/{name}.png")
            continue
        Image.fromarray(px, "RGBA").save(path, optimize=True)
        imp = path.with_suffix(".png.import")
        if not imp.exists():
            imp.write_text(IMPORT_TEXTURE if name.startswith("backdrop_") else IMPORT_IMAGE, encoding="utf-8", newline="\n")
    text = manifest()
    if check:
        if not MANIFEST.exists() or MANIFEST.read_text(encoding="utf-8") != text:
            stale.append("client/data/ui_frames.json")
        known = {f"{n}.png" for n in imgs}
        extra = sorted(p.name for p in OUT.glob("*.png") if p.name not in known)
        for s in stale:
            print(f"stale: {s}")
        for e in extra:
            print(f"not made by this script: client/assets/ui/{e}")
        if stale or extra:
            print("run: python3 tools/gen_ui.py")
            return 1
        print(f"ui art: {len(imgs)} images up to date")
        return 0
    MANIFEST.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {len(imgs)} images to {OUT.relative_to(ROOT)} and {MANIFEST.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
