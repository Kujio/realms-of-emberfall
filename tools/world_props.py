#!/usr/bin/env python3
"""Prop library for zone scenes: buildings, walls, trees and rocks. Props with art in
tools/world_skins.py are drawn by those models (and get a scene per biome variant,
<prop>__<biome>.tscn); the rest are built from primitives.

Writes client/zones/props/<id>.tscn (CC0, generated, committed). Each prop is a Node3D with meshes
and a StaticBody3D whose CollisionShape3D children (BoxShape3D / CylinderShape3D) are what the zone
export tool (tools/zone_export/export_zones.gd) turns into server collision. tools/gen_world.py
scatters the same props over outdoor zones using COLLISION below, so the radii always agree.

  python3 tools/world_props.py          # write the scenes
  python3 tools/world_props.py --check  # exit 1 if any committed scene is stale
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from world_skins import DRAW, SKINS  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "client" / "zones" / "props"

# Colours (linear-ish sRGB triples).
C = {
    "plaster": (0.78, 0.70, 0.58), "timber": (0.42, 0.30, 0.20), "roof": (0.45, 0.22, 0.16), "slate": (0.30, 0.32, 0.36),
    "stone": (0.52, 0.50, 0.47), "darkstone": (0.33, 0.31, 0.30), "bark": (0.36, 0.25, 0.16), "leaf": (0.27, 0.45, 0.20),
    "pine": (0.17, 0.33, 0.20), "rock": (0.46, 0.44, 0.41), "ember": (1.0, 0.45, 0.12), "canvas": (0.72, 0.30, 0.22),
    "gold": (0.80, 0.64, 0.25), "rune": (0.35, 0.65, 1.0), "plank": (0.50, 0.38, 0.24), "marble": (0.85, 0.84, 0.80),
    "deadwood": (0.40, 0.36, 0.30), "frost": (0.80, 0.88, 0.95), "ash": (0.25, 0.23, 0.22), "reed": (0.55, 0.58, 0.30),
    "mushroom": (0.55, 0.30, 0.45), "straw": (0.40, 0.31, 0.16),
    "linen": (0.86, 0.83, 0.74), "cord": (0.55, 0.47, 0.33),  # Phase 58
    "rift": (0.72, 0.24, 0.95), "riftstone": (0.16, 0.10, 0.22),  # Phase 65
    "wardlight": (0.31, 0.88, 0.81),  # Phase 76
}

# Meshes: (kind, size/params, position, colour, extra). kinds: box (sx, sy, sz), cyl (r_top, r_bottom, h), sphere (r, h),
# prism (sx, sy, sz). Rotation about Y in degrees as an optional 6th element; "glow" in extra makes it emissive.
# Collision: ("box", sx, sz, x, z, yaw_deg) or ("cyl", r, x, z).
PROPS: dict[str, dict] = {
    "house_small": {"mesh": [("box", (8, 5, 6), (0, 2.5, 0), "plaster"), ("prism", (8.6, 2.6, 6.6), (0, 6.3, 0), "roof"),
                             ("box", (1.4, 2.4, 0.2), (0, 1.2, 3.05), "timber")],
                    "collision": [("box", 8, 6, 0, 0, 0)]},
    "house_large": {"mesh": [("box", (12, 7, 10), (0, 3.5, 0), "plaster"), ("prism", (12.8, 3.4, 10.8), (0, 8.7, 0), "slate"),
                             ("box", (2, 3, 0.2), (0, 1.5, 5.05), "timber"), ("box", (1.2, 3, 1.2), (4, 9, 2), "stone")],
                    "collision": [("box", 12, 10, 0, 0, 0)]},
    "wall_segment": {"mesh": [("box", (20, 6, 2), (0, 3, 0), "stone"), ("box", (20, 0.8, 2.6), (0, 6.4, 0), "darkstone")],
                     "collision": [("box", 20, 2, 0, 0, 0)]},
    "wall_tower": {"mesh": [("cyl", (3.5, 3.8, 12), (0, 6, 0), "stone"), ("cyl", (0.2, 4.2, 4), (0, 14, 0), "roof")],
                   "collision": [("cyl", 3.8, 0, 0)]},
    "gate_arch": {"mesh": [("box", (2.5, 9, 3), (-5.5, 4.5, 0), "stone"), ("box", (2.5, 9, 3), (5.5, 4.5, 0), "stone"),
                           ("box", (13.5, 2, 3), (0, 9.5, 0), "darkstone")],
                  "collision": [("box", 2.5, 3, -5.5, 0, 0), ("box", 2.5, 3, 5.5, 0, 0)]},
    "forge": {"mesh": [("cyl", (4, 4.4, 2), (0, 1, 0), "darkstone"), ("cyl", (2.6, 2.6, 0.6), (0, 2.2, 0), "ember", "glow"),
                       ("box", (1.6, 9, 1.6), (3, 4.5, -3), "stone")],
              "collision": [("cyl", 4.4, 0, 0)], "light": (0, 3.5, 0, "ember", 3.0, 18.0)},
    "market_stall": {"mesh": [("box", (4, 1, 3), (0, 0.5, 0), "plank"), ("prism", (4.6, 1.2, 3.6), (0, 3.4, 0), "canvas"),
                              ("box", (0.2, 3, 0.2), (-1.9, 1.5, 1.4), "timber"), ("box", (0.2, 3, 0.2), (1.9, 1.5, 1.4), "timber")],
                     "collision": [("box", 4, 3, 0, 0, 0)]},
    "tree_oak": {"mesh": [("cyl", (0.4, 0.6, 4.5), (0, 2.25, 0), "bark"), ("sphere", (3.2, 5), (0, 6, 0), "leaf")],
                 "collision": [("cyl", 0.7, 0, 0)]},
    "tree_pine": {"mesh": [("cyl", (0.3, 0.45, 3), (0, 1.5, 0), "bark"), ("cyl", (0.0, 2.6, 7), (0, 6, 0), "pine")],
                  "collision": [("cyl", 0.6, 0, 0)]},
    "tree_dead": {"mesh": [("cyl", (0.2, 0.5, 6), (0, 3, 0), "deadwood"), ("box", (2.4, 0.25, 0.25), (0.8, 4.5, 0), "deadwood", "", 25)],
                  "collision": [("cyl", 0.6, 0, 0)]},
    "rock": {"mesh": [("sphere", (1.7, 2.2), (0, 0.6, 0), "rock")], "collision": [("cyl", 1.6, 0, 0)]},
    "boulder": {"mesh": [("sphere", (3.4, 4.6), (0, 1.4, 0), "rock")], "collision": [("cyl", 3.2, 0, 0)]},
    "crystal": {"mesh": [("cyl", (0.0, 1.0, 4), (0, 2, 0), "frost", "glow")], "collision": [("cyl", 1.0, 0, 0)]},
    "mushroom": {"mesh": [("cyl", (0.35, 0.45, 2.5), (0, 1.25, 0), "plaster"), ("sphere", (2.0, 1.4), (0, 2.6, 0), "mushroom")],
                 "collision": [("cyl", 0.6, 0, 0)]},
    "reeds": {"mesh": [("cyl", (0.6, 0.9, 1.6), (0, 0.8, 0), "reed")], "collision": []},
    "well": {"mesh": [("cyl", (1.3, 1.4, 1.1), (0, 0.55, 0), "stone"), ("box", (0.2, 2.4, 0.2), (-1.1, 1.2, 0), "timber"),
                      ("box", (0.2, 2.4, 0.2), (1.1, 1.2, 0), "timber"), ("prism", (2.8, 0.8, 1.6), (0, 2.6, 0), "roof")],
             "collision": [("cyl", 1.4, 0, 0)]},
    "bank_hall": {"mesh": [("box", (16, 8, 12), (0, 4, 0), "marble"), ("prism", (17, 3, 13), (0, 9.5, 0), "slate"),
                           ("cyl", (0.6, 0.6, 8), (-5, 4, 6.6), "marble"), ("cyl", (0.6, 0.6, 8), (5, 4, 6.6), "marble"),
                           ("box", (3, 4, 0.2), (0, 2, 6.05), "gold")],
                  "collision": [("box", 16, 12, 0, 0, 0)]},
    "temple": {"mesh": [("box", (14, 10, 18), (0, 5, 0), "marble"), ("prism", (15, 4, 19), (0, 12, 0), "roof"),
                        ("cyl", (0.1, 2, 10), (0, 19, -6), "gold")],
               "collision": [("box", 14, 18, 0, 0, 0)]},
    "waystone": {"mesh": [("box", (1.6, 5, 1.6), (0, 2.5, 0), "darkstone"), ("box", (1.7, 0.6, 1.7), (0, 3.6, 0), "rune", "glow")],
                 "collision": [("cyl", 1.2, 0, 0)], "light": (0, 5.0, 0, "rune", 1.6, 10.0)},
    "lamp_post": {"mesh": [("cyl", (0.12, 0.15, 4), (0, 2, 0), "darkstone"), ("sphere", (0.35, 0.6), (0, 4.2, 0), "ember", "glow")],
                  "collision": [("cyl", 0.25, 0, 0)], "light": (0, 4.2, 0, "ember", 1.2, 9.0)},
    "crates": {"mesh": [("box", (1.5, 1.5, 1.5), (0, 0.75, 0), "plank"), ("box", (1.2, 1.2, 1.2), (0.3, 2.1, 0.2), "plank", "", 20)],
               "collision": [("box", 1.6, 1.6, 0, 0, 0)]},
    "fence": {"mesh": [("box", (8, 0.2, 0.15), (0, 1.0, 0), "timber"), ("box", (8, 0.2, 0.15), (0, 0.5, 0), "timber"),
                       ("box", (0.2, 1.3, 0.2), (-3.9, 0.65, 0), "timber"), ("box", (0.2, 1.3, 0.2), (3.9, 0.65, 0), "timber")],
              "collision": [("box", 8, 0.4, 0, 0, 0)]},
    # Phase 50: the pen beside a city's stablemaster: a rail the mounts for sale are tied to (its front, at z 0, facing
    # -z), and a fence round the rest. Nobody walks in: the whole pen is solid. tools/gen_world.py stands the mounts in it.
    # Phase 56: the two troughs stand right under the rail, between two mounts each, so the groom fills them from in front
    # and the mounts drink from behind (client rail_manners.gd WATER_HIGH, WATER_BACK); the rail's posts are at their ends.
    "mount_pen": {"mesh": [("box", (10, 0.14, 0.14), (0, 1.05, 0), "timber")] +
                          [("box", (0.16, 1.2, 0.16), (x, 0.6, 0), "timber") for x in (-4.92, 0, 4.92)] +
                          [("box", (0.12, 1.1, 0.14), (x, 0.55, 0), "timber") for x in (-3.13, -1.47, 1.47, 3.13)] +
                          [("box", (0.12, 0.12, 4), (x, y, 2), "timber") for x in (-4.92, 4.92) for y in (0.55, 1.05)] +
                          [("box", (10, 0.12, 0.12), (0, y, 4), "timber") for y in (0.55, 1.05)] +
                          [("box", (0.16, 1.2, 0.16), (x, 0.6, 4), "timber") for x in (-4.92, 0, 4.92)] +
                          [part for x in (-2.3, 2.3) for part in (("box", (1.54, 0.42, 1.04), (x, 0.21, -0.06), "plank"),
                                                                 ("box", (1.38, 0.04, 0.88), (x, 0.42, -0.06), "slate"))] +
                          [("box", (9.7, 0.02, 3.8), (0, 0.01, 2), "straw")],
                  "collision": [("box", 10.2, 4.8, 0, 1.75, 0)]},
    # Phase 54: by the far end of the pen's rail, where the city's groom fills a bucket for the troughs: a water butt
    # bound with hoops, and beside it (+x) a stand with the brushes on it. tools/gen_world.py stands it there. (The water
    # stands a little proud of the staves' closed top, so it shows.)
    "water_butt": {"mesh": [("cyl", (0.4, 0.36, 0.89), (0, 0.445, 0), "plank"), ("cyl", (0.415, 0.415, 0.06), (0, 0.2, 0), "darkstone"),
                            ("cyl", (0.41, 0.41, 0.06), (0, 0.76, 0), "darkstone"), ("cyl", (0.37, 0.37, 0.03), (0, 0.895, 0), "slate"),
                            ("box", (0.5, 0.6, 0.6), (0.95, 0.3, 0), "timber"), ("box", (0.56, 0.04, 0.66), (0.95, 0.62, 0), "plank"),
                            ("box", (0.1, 0.06, 0.24), (0.85, 0.67, -0.12), "bark"), ("box", (0.12, 0.08, 0.2), (1.05, 0.68, 0.14), "bark", "", 30)],
                   "collision": [("box", 1.9, 0.9, 0.475, 0, 0)]},
    "dock": {"mesh": [("box", (6, 0.5, 22), (0, 0.25, 0), "plank"), ("cyl", (0.3, 0.3, 2.5), (-2.8, 0, 10.5), "timber"),
                      ("cyl", (0.3, 0.3, 2.5), (2.8, 0, 10.5), "timber")],
             "collision": []},
    "boat": {"mesh": [("box", (4, 1.4, 12), (0, 0.4, 0), "timber"), ("cyl", (0.15, 0.2, 9), (0, 5, 0), "timber"),
                      ("box", (0.1, 5, 4), (0, 5.5, 0.5), "canvas")],
             "collision": []},
    "cave_mouth": {"mesh": [("sphere", (5, 8), (-6, 2.5, 0), "darkstone"), ("sphere", (5, 8), (6, 2.5, 0), "darkstone"),
                            ("box", (8, 2.5, 5), (0, 7.5, 0), "darkstone"), ("box", (5, 6, 0.3), (0, 3, -1.5), "ash")],
                   "collision": [("cyl", 4.6, -6, 0), ("cyl", 4.6, 6, 0)]},
    "ruin_pillar": {"mesh": [("cyl", (0.9, 1.0, 5), (0, 2.5, 0), "stone"), ("box", (2.2, 0.6, 2.2), (0, 0.3, 0), "darkstone")],
                    "collision": [("cyl", 1.1, 0, 0)]},
    "ruin_wall": {"mesh": [("box", (10, 3.5, 1.6), (0, 1.75, 0), "stone"), ("box", (4, 1.5, 1.6), (-3, 4.2, 0), "stone")],
                  "collision": [("box", 10, 1.6, 0, 0, 0)]},
    "tent": {"mesh": [("prism", (4, 3, 5), (0, 1.5, 0), "canvas")], "collision": [("box", 4, 5, 0, 0, 0)]},
    # Phase 58: a city smith's corner by its crafting yard: a hearth of glowing coals under a chimney (-x), an anvil on a
    # stump (middle) and a quench tub (+x), side by side; the smith works its round in front of them (-z), and tools/gen_world.py
    # SMITHIES places it in the city's scene. One solid block, so nobody walks between.
    "smithy": {"mesh": [("box", (1.3, 0.85, 1.1), (-1.4, 0.425, 0), "stone"), ("box", (1.0, 0.08, 0.8), (-1.4, 0.89, 0), "ember", "glow"),
                        ("box", (0.6, 2.4, 0.5), (-1.4, 2.05, 0.3), "darkstone"),
                        ("cyl", (0.3, 0.34, 0.62), (0, 0.31, 0), "bark"), ("box", (0.3, 0.12, 0.18), (0, 0.68, 0), "darkstone"),
                        ("box", (0.64, 0.16, 0.26), (0, 0.82, 0), "darkstone"), ("box", (0.18, 0.08, 0.12), (0.4, 0.84, 0), "darkstone"),
                        ("cyl", (0.42, 0.38, 0.6), (1.4, 0.3, 0), "plank"), ("cyl", (0.43, 0.43, 0.05), (1.4, 0.45, 0), "darkstone"),
                        ("cyl", (0.38, 0.38, 0.02), (1.4, 0.6, 0), "slate")],
               "collision": [("box", 4.0, 1.2, -0.05, 0, 0)], "light": (-1.4, 1.3, -0.2, "ember", 1.6, 9.0)},
    # Phase 58: a city washer's place by its well: a wash tub on a stand (middle), a washboard leaning in it, and (+x) a line
    # between two posts with the washing hanging on it; the washer works in front of them (-z), on the well's side (the well
    # stands WASH_WELL in front of the tub: tools/gen_world.py WASH_PLACES places it in the city's scene).
    "wash_place": {"mesh": [("box", (1.0, 0.3, 1.0), (0, 0.15, 0), "timber"), ("cyl", (0.55, 0.48, 0.5), (0, 0.55, 0), "plank"),
                            ("cyl", (0.56, 0.56, 0.05), (0, 0.7, 0), "darkstone"), ("cyl", (0.5, 0.5, 0.02), (0, 0.8, 0), "frost"),
                            ("box", (0.26, 0.46, 0.03), (0.28, 0.95, 0.3), "plank", "", 20),
                            ("box", (0.12, 2.0, 0.12), (1.6, 1.0, 0), "timber"), ("box", (0.12, 2.0, 0.12), (4.6, 1.0, 0), "timber"),
                            ("box", (3.0, 0.02, 0.02), (3.1, 1.86, 0), "cord"),
                            ("box", (0.7, 0.8, 0.02), (2.3, 1.45, 0), "linen"), ("box", (0.6, 0.6, 0.02), (3.15, 1.55, 0), "canvas"),
                            ("box", (0.7, 0.75, 0.02), (3.95, 1.47, 0), "linen")],
                   "collision": [("box", 1.2, 1.2, 0, 0, 0), ("box", 3.4, 0.5, 3.1, 0, 0)]},
    "brazier": {"mesh": [("cyl", (0.8, 0.5, 1.2), (0, 0.6, 0), "darkstone"), ("sphere", (0.6, 0.8), (0, 1.4, 0), "ember", "glow")],
                "collision": [("cyl", 0.8, 0, 0)], "light": (0, 2.0, 0, "ember", 2.0, 12.0)},
    # Phase 39: a wild camp's fire (logs crossed on a ring of hearth stones, over coals; the flames are the client's camp_fire.gd, by the hour) and the bedrolls round it
    # (no collision: the camp's sleepers lie on them; tools/gen_world.py lays them on the server's seats).
    "campfire": {"mesh": [("cyl", (0.95, 1.05, 0.18), (0, 0.09, 0), "darkstone"), ("box", (1.6, 0.22, 0.22), (0, 0.24, 0), "bark"),
                          ("box", (1.6, 0.22, 0.22), (0, 0.3, 0), "bark", "", 60), ("box", (1.6, 0.22, 0.22), (0, 0.36, 0), "bark", "", 120),
                          ("sphere", (0.5, 0.36), (0, 0.32, 0), "ember", "glow")],
                 "collision": [("cyl", 0.9, 0, 0)], "light": (0, 1.0, 0, "ember", 2.2, 14.0)},
    "bedroll": {"mesh": [("box", (0.9, 0.1, 2.0), (0, 0.05, 0), "canvas"), ("box", (0.9, 0.24, 0.4), (0, 0.12, 0.85), "plaster")],
                "collision": []},
    # Phase 13: crafting stations. They are NPCs (role "station") drawn by these scenes, so they carry no
    # collision: the server never knew them as obstacles.
    # Phase 65: what holds a rift open: a creature's model (content/models.json), broken like one, so nothing to walk into.
    "rift_shard": {"mesh": [("cyl", (0.0, 0.55, 2.7), (0, 1.75, 0), "rift", "glow"), ("cyl", (0.55, 0.0, 0.5), (0, 0.15, 0), "rift", "glow"),
                            ("cyl", (0.0, 0.26, 1.5), (0.55, 0.85, 0.2), "rift", "glow"), ("cyl", (0.0, 0.22, 1.2), (-0.45, 0.7, -0.35), "rift", "glow"),
                            ("cyl", (0.0, 0.2, 0.9), (-0.25, 0.5, 0.55), "rift", "glow"),
                            ("box", (0.6, 0.35, 0.5), (0.75, 0.15, -0.45), "riftstone", "", 25), ("box", (0.5, 0.3, 0.65), (-0.8, 0.12, 0.3), "riftstone", "", 60),
                            ("box", (0.4, 0.25, 0.4), (0.15, 0.1, -0.85), "riftstone", "", 10), ("box", (0.45, 0.22, 0.35), (0.3, 0.1, 0.9), "riftstone", "", 40)],
                   "collision": []},
    # Phase 76: what stands about in the delves, drawn by models of our own (tools/blender/build_delve_props.py).
    "delve_ward": {"mesh": [("box", (0.8, 2.7, 0.55), (0, 1.35, 0), "darkstone"), ("box", (0.84, 0.15, 0.6), (0, 1.0, 0), "rune", "glow")], "collision": [],
                   "light": (0, 1.8, -0.9, "wardlight", 2.4, 9.0)},
    "delve_lamp": {"mesh": [("cyl", (0.05, 0.4, 1.3), (0, 0.65, 0), "darkstone"), ("sphere", (0.25, 0.6), (0, 1.65, 0), "ember", "glow")], "collision": [],
                   "light": (0, 1.75, 0, "ember", 3.2, 16.0)},
    "delve_hoard": {"mesh": [("box", (1.5, 0.6, 0.9), (0, 0.3, 0), "plank"), ("sphere", (0.5, 0.5), (0, 0.6, 0), "gold")], "collision": [],
                    "light": (0, 1.7, -0.9, "gold", 3.0, 9.0)},
    # Phase 78: what one learns to hit in a city's practice yard: a creature's model too.
    "straw_dummy": {"mesh": [("cyl", (0.06, 0.06, 1.7), (0, 0.85, 0), "timber"), ("cyl", (0.28, 0.2, 0.9), (0, 1.05, 0), "canvas"), ("sphere", (0.16, 0.36), (0, 1.66, 0), "canvas"),
                             ("box", (1.5, 0.12, 0.12), (0, 1.32, 0), "canvas")], "collision": []},
    "station_forge": {"mesh": [("box", (1.4, 0.7, 0.6), (0, 0.35, 0), "darkstone"), ("box", (1.8, 0.35, 0.7), (0, 0.85, 0), "darkstone"),
                               ("cyl", (0.6, 0.45, 0.9), (1.8, 0.45, -0.6), "darkstone"), ("sphere", (0.45, 0.6), (1.8, 1.0, -0.6), "ember", "glow")],
                      "collision": [], "light": (1.8, 1.6, -0.6, "ember", 1.5, 8.0)},
    "station_loom": {"mesh": [("box", (0.15, 2.2, 0.15), (-1.1, 1.1, -0.4), "timber"), ("box", (0.15, 2.2, 0.15), (1.1, 1.1, -0.4), "timber"),
                              ("box", (0.15, 2.2, 0.15), (-1.1, 1.1, 0.4), "timber"), ("box", (0.15, 2.2, 0.15), (1.1, 1.1, 0.4), "timber"),
                              ("box", (2.4, 0.15, 0.15), (0, 2.15, -0.4), "timber"), ("box", (2.4, 0.15, 0.15), (0, 2.15, 0.4), "timber"),
                              ("box", (2.0, 1.3, 0.04), (0, 1.4, 0), "canvas"), ("box", (2.2, 0.12, 0.9), (0, 0.6, 0), "plank")],
                     "collision": []},
    "station_oven": {"mesh": [("box", (2.0, 0.8, 1.6), (0, 0.4, 0), "stone"), ("sphere", (1.0, 1.6), (0, 1.1, 0), "stone"),
                              ("box", (0.7, 0.5, 0.08), (0, 0.95, 1.0), "ember", "glow"), ("cyl", (0.2, 0.25, 1.4), (0.6, 2.0, -0.4), "darkstone")],
                     "collision": [], "light": (0, 1.0, 1.3, "ember", 1.2, 7.0)},
    "station_brewing": {"mesh": [("cyl", (0.8, 0.6, 0.9), (0, 0.6, 0), "darkstone"), ("cyl", (0.7, 0.7, 0.05), (0, 1.06, 0), "leaf", "glow")],
                        "collision": []},
    "station_fletching": {"mesh": [("box", (2.0, 0.12, 0.9), (0, 0.9, 0), "plank"), ("box", (0.12, 0.84, 0.12), (-0.9, 0.42, -0.35), "timber"),
                                  ("box", (0.12, 0.84, 0.12), (0.9, 0.42, -0.35), "timber"), ("box", (0.12, 0.84, 0.12), (-0.9, 0.42, 0.35), "timber"),
                                  ("box", (0.12, 0.84, 0.12), (0.9, 0.42, 0.35), "timber"),
                                   ("cyl", (0.3, 0.3, 0.7), (-1.4, 0.35, 0.2), "plank"), ("cyl", (0.22, 0.22, 1.5), (-1.4, 1.0, 0.2), "timber"),
                                   ("box", (1.2, 0.06, 0.06), (0.2, 0.99, 0.1), "timber", "", 15), ("box", (1.2, 0.06, 0.06), (0.2, 0.99, -0.1), "timber", "", -10),
                                   ("sphere", (0.18, 0.2), (0.7, 1.02, 0.2), "plaster")],
                          "collision": []},
    "station_workbench": {"mesh": [("box", (2.2, 0.14, 0.8), (0, 0.86, 0), "plank"), ("box", (0.14, 0.8, 0.6), (-0.9, 0.4, 0), "timber"), ("box", (0.14, 0.8, 0.6), (0.9, 0.4, 0), "timber"),
                                   ("box", (1.7, 0.08, 0.5), (0, 0.22, 0), "timber"), ("box", (0.3, 0.26, 0.16), (-1.0, 0.86, 0.46), "timber"), ("cyl", (0.03, 0.03, 0.3), (-1.0, 0.86, 0.62), "darkstone"),
                                   ("box", (1.5, 0.05, 0.24), (0.15, 0.955, 0.05), "plaster", "", 8), ("box", (0.62, 0.03, 0.13), (0.3, 0.995, -0.2), "darkstone", "", -22),
                                   ("box", (0.14, 0.12, 0.2), (-0.1, 1.0, -0.16), "timber", "", -22), ("box", (0.3, 0.12, 0.1), (-0.55, 0.99, -0.2), "timber", "", 30),
                                   ("box", (0.2, 0.05, 1.9), (1.45, 0.05, 0.1), "plank", "", 4), ("box", (0.2, 0.05, 1.8), (1.5, 0.11, 0.05), "plank", "", -3), ("box", (0.2, 0.05, 1.9), (1.42, 0.17, 0.1), "plank", "", 2)],
                          "collision": []},
    "station_jeweler": {"mesh": [("box", (2.0, 0.12, 0.9), (0, 0.9, 0), "plank"), ("box", (0.12, 0.84, 0.12), (-0.9, 0.42, -0.35), "timber"),
                                  ("box", (0.12, 0.84, 0.12), (0.9, 0.42, -0.35), "timber"), ("box", (0.12, 0.84, 0.12), (-0.9, 0.42, 0.35), "timber"),
                                  ("box", (0.12, 0.84, 0.12), (0.9, 0.42, 0.35), "timber"),
                                 ("cyl", (0.0, 0.14, 0.4), (0.4, 1.16, 0), "frost", "glow"), ("box", (0.4, 0.14, 0.3), (-0.4, 1.03, 0), "gold"),
                                 ("cyl", (0.05, 0.05, 0.5), (-0.1, 1.2, 0.25), "darkstone")],
                        "collision": [], "light": (0.4, 1.6, 0, "rune", 0.6, 4.0)},
}


def collision_radius(prop: str) -> float:
    """The single circle a scattered prop collides as (gen_world.py); 0 = walk-through."""
    shapes = PROPS[prop]["collision"]
    if not shapes:
        return 0.0
    s = shapes[0]
    if s[0] != "cyl" or len(shapes) != 1 or s[2] != 0 or s[3] != 0:
        raise ValueError(f"prop {prop} is not a single centred cylinder; place it in a scene instead")
    return float(s[1])


def _v(t: tuple) -> str:
    return "Vector3(" + ", ".join(_num(x) for x in t) + ")"


def _num(x: float) -> str:
    return f"{float(x):.4g}" if float(x) != int(x) else str(int(x))


def _yaw_basis(deg: float) -> str:
    import math
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    rows = [c, 0, s, 0, 1, 0, -s, 0, c]
    return ", ".join(f"{v:.6g}" for v in rows)


def _xform(pos: tuple, yaw_deg: float = 0.0) -> str:
    return f"Transform3D({_yaw_basis(yaw_deg)}, {', '.join(_num(p) for p in pos)})"


def _scaled_xform(pos: tuple, yaw_deg: float, scale) -> str:
    """Rows of rotate-about-Y times scale (Godot writes a basis row by row), then the origin."""
    import math
    sx, sy, sz = (scale, scale, scale) if isinstance(scale, (int, float)) else scale
    a = math.radians(yaw_deg)
    c, s = math.cos(a), math.sin(a)
    rows = [c * sx, 0, s * sz, 0, sy, 0, -s * sx, 0, c * sz]
    return f"Transform3D({', '.join(f'{v:.6g}' for v in rows)}, {', '.join(_num(p) for p in pos)})"


def _variants(key: str) -> list[dict]:
    return [v if isinstance(v, dict) else {"parts": v} for v in SKINS[key]]


ENV_DIR = "res://assets/env"
# Models generated by tools/gen_models.py (Phase 25): a skin part names one as "basic:<name>".
BASIC_DIR = "res://assets/models/emberfall_basic"


# Models of our own from Blender (Phase 76): "beasts:<name>".
BEASTS_DIR = "res://assets/models/emberfall_beasts"


def model_path(model: str) -> str:
    if model.startswith("beasts:"):
        return f"{BEASTS_DIR}/{model[7:]}.glb"
    return f"{BASIC_DIR}/{model[6:]}.glb" if model.startswith("basic:") else f"{ENV_DIR}/{model}.glb"


def model_id(model: str) -> str:
    return "m_" + model.replace(":", "_")


def scene(prop: str, skin: str | None = None) -> str:
    """The scene for `prop`, drawn by SKINS[skin] when given, else by primitives."""
    spec = PROPS[prop]
    res: list[str] = []
    nodes: list[str] = []
    mats: dict[tuple, str] = {}
    exts: list[str] = []
    n = 0
    name = skin or prop

    def material(colour: str, glow: bool) -> str:
        key = (colour, glow)
        if key not in mats:
            mid = f"mat_{colour}{'_glow' if glow else ''}"
            r, g, b = C[colour]
            body = [f'[sub_resource type="StandardMaterial3D" id="{mid}"]', f"albedo_color = Color({r}, {g}, {b}, 1)", "roughness = 0.9"]
            if glow:
                body += ["emission_enabled = true", f"emission = Color({r}, {g}, {b}, 1)", "emission_energy_multiplier = 2.0"]
            res.append("\n".join(body))
            mats[key] = mid
        return mats[key]

    if skin:
        exts.append('[ext_resource type="Script" path="res://scripts/world/prop_variants.gd" id="script"]')
        models: dict[str, str] = {}
        for v in _variants(skin):
            for part in v["parts"]:
                if part[0] not in models:
                    models[part[0]] = model_id(part[0])
                    exts.append(f'[ext_resource type="PackedScene" path="{model_path(part[0])}" id="{model_id(part[0])}"]')
        root = f'[node name="{name}" type="Node3D"]\nscript = ExtResource("script")'
        if DRAW.get(prop, 0.0) > 0.0:
            root += f"\ndraw_distance = {DRAW[prop]}"
        nodes.append(root)
        for vi, v in enumerate(_variants(skin)):
            # The first look stays visible so the prop shows in the editor (the script runs only in game).
            vnode = f'[node name="V{vi}" type="Node3D" parent="."]' + ("" if vi == 0 else "\nvisible = false")
            if "tint" in v:
                h = v["tint"].lstrip("#")
                r, g, b = (int(h[k:k + 2], 16) / 255 for k in (0, 2, 4))
                vnode += f"\nmetadata/tint = Color({r:.4g}, {g:.4g}, {b:.4g}, 1)"
            nodes.append(vnode)
            for pi, (model, scale, pos, yaw) in enumerate(v["parts"]):
                nodes.append(f'[node name="P{pi}" parent="V{vi}" instance=ExtResource("{models[model]}")]\n'
                             f"transform = {_scaled_xform(pos, yaw, scale)}")
    else:
        nodes.append(f'[node name="{prop}" type="Node3D"]')
    for i, m in enumerate(spec["mesh"] if not skin else []):
        kind, size, pos, colour = m[0], m[1], m[2], m[3]
        glow = len(m) > 4 and m[4] == "glow"
        yaw = m[5] if len(m) > 5 else 0.0
        mid = f"mesh{i}"
        if kind == "box":
            res.append(f'[sub_resource type="BoxMesh" id="{mid}"]\nsize = {_v(size)}')
        elif kind == "prism":
            res.append(f'[sub_resource type="PrismMesh" id="{mid}"]\nsize = {_v(size)}')
        elif kind == "cyl":
            res.append(f'[sub_resource type="CylinderMesh" id="{mid}"]\ntop_radius = {_num(size[0])}\nbottom_radius = {_num(size[1])}\nheight = {_num(size[2])}\nradial_segments = 10')
        elif kind == "sphere":
            res.append(f'[sub_resource type="SphereMesh" id="{mid}"]\nradius = {_num(size[0])}\nheight = {_num(size[1])}\nradial_segments = 10\nrings = 6')
        mat = material(colour, glow)
        nodes.append(f'[node name="Mesh{i}" type="MeshInstance3D" parent="."]\ntransform = {_xform(pos, yaw)}\nmesh = SubResource("{mid}")\n'
                     f'surface_material_override/0 = SubResource("{mat}")')
        n += 1
    if spec["collision"]:
        nodes.append('[node name="Collision" type="StaticBody3D" parent="."]')
        for i, c in enumerate(spec["collision"]):
            sid = f"shape{i}"
            if c[0] == "box":
                _, sx, sz, x, z, yaw = c
                res.append(f'[sub_resource type="BoxShape3D" id="{sid}"]\nsize = {_v((sx, 4, sz))}')
                nodes.append(f'[node name="Shape{i}" type="CollisionShape3D" parent="Collision"]\ntransform = {_xform((x, 2, z), yaw)}\nshape = SubResource("{sid}")')
            else:
                _, r, x, z = c
                res.append(f'[sub_resource type="CylinderShape3D" id="{sid}"]\nradius = {_num(r)}\nheight = 4')
                nodes.append(f'[node name="Shape{i}" type="CollisionShape3D" parent="Collision"]\ntransform = {_xform((x, 2, z))}\nshape = SubResource("{sid}")')
    if "light" in spec:
        x, y, z, colour, energy, rng = spec["light"]
        r, g, b = C[colour]
        nodes.append(f'[node name="Light" type="OmniLight3D" parent="."]\ntransform = {_xform((x, y, z))}\nlight_color = Color({r}, {g}, {b}, 1)\n'
                     f"light_energy = {energy}\nomni_range = {rng}")
    head = f"[gd_scene load_steps={len(res) + len(exts) + 1} format=3]"
    return "\n\n".join([head] + exts + res + nodes) + "\n"


def outputs() -> list[tuple[str, str]]:
    """(file name, scene text) for every prop and every biome variant of one."""
    for key in SKINS:
        if key.split("__")[0] not in PROPS:
            raise ValueError(f"world_skins: {key} names an unknown prop")
    out = [(f"{prop}.tscn", scene(prop, prop if prop in SKINS else None)) for prop in sorted(PROPS)]
    out += [(f"{key}.tscn", scene(key.split("__")[0], key)) for key in sorted(k for k in SKINS if "__" in k)]
    return out


def main() -> int:
    check = "--check" in sys.argv
    OUT.mkdir(parents=True, exist_ok=True)
    stale = []
    written = outputs()
    keep = {f for f, _ in written}
    obsolete = [old for old in OUT.glob("*__*.tscn") if old.name not in keep]  # biome variants dropped from world_skins.py
    if check:
        stale += [old.name for old in obsolete]
    for fname, text in written:
        path = OUT / fname
        if check:
            if not path.exists() or path.read_text(encoding="utf-8") != text:
                stale.append(path.name)
        else:
            path.write_text(text, encoding="utf-8", newline="\n")
    if check and stale:
        print("stale prop scenes (run python3 tools/world_props.py):", ", ".join(stale))
        return 1
    if not check:
        for old in obsolete:
            old.unlink()
        print(f"wrote {len(written)} prop scenes ({len(PROPS)} props and their biome variants) to {OUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
