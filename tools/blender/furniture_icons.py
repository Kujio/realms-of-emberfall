"""The pictures of the furniture (Phase 86) that its items show in packs and shops, taken of the models in Blender.

  blender --background --factory-startup --python-exit-code 1 --python tools/blender/furniture_icons.py

It reads client/assets/homes/furniture.glb (build_homes.py) and writes client/assets/homes/pictures.png: a square for each piece, in the
order of tools/homes.py rows(), COLUMNS to a row (client/scripts/ui/icons.gd reads them so)."""
import math
import sys
import tempfile
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from homes import rows  # noqa: E402

DIR = HERE.parent.parent / "client" / "assets" / "homes"
SIDE, COLUMNS = 96, 10


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(DIR / "furniture.glb"))
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.display.shading.color_type, sc.display.shading.light = "VERTEX", "STUDIO"
    sc.display.render_aa = "16"
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x = sc.render.resolution_y = SIDE
    sc.render.film_transparent = True
    sc.render.image_settings.color_mode = "RGBA"
    cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    cam.data.type, cam.data.clip_start = "ORTHO", 0.01
    sc.collection.objects.link(cam)
    sc.camera = cam
    made = rows()
    sheet = np.zeros((math.ceil(len(made) / COLUMNS) * SIDE, COLUMNS * SIDE, 4), np.float32)
    with tempfile.TemporaryDirectory() as tmp:
        for i, row in enumerate(made):
            for o in sc.objects:
                if o.type == "MESH":
                    o.hide_render = o.name != row["id"]
            ob = bpy.data.objects[row["id"]]
            look = {"rug": Vector((-0.1, -1, 1.6)), "wall": Vector((-0.35, -1, 0.1))}.get(row["place"], Vector((-0.55, -1, 0.5))).normalized()
            turn = (-look).to_track_quat("-Z", "Y")
            across, up = turn @ Vector((1, 0, 0)), turn @ Vector((0, 1, 0))
            pts = [ob.matrix_world @ v.co for v in ob.data.vertices]
            a, b = [p.dot(across) for p in pts], [p.dot(up) for p in pts]
            cam.data.ortho_scale = max(max(a) - min(a), max(b) - min(b)) * 1.06
            cam.location = across * (max(a) + min(a)) / 2 + up * (max(b) + min(b)) / 2 + look * 20
            cam.rotation_euler = turn.to_euler()
            sc.render.filepath = str(Path(tmp) / f"{i}.png")
            bpy.ops.render.render(write_still=True)
            im = bpy.data.images.load(sc.render.filepath)
            px = np.array(im.pixels[:], np.float32).reshape(SIDE, SIDE, 4)  # (from the bottom row up)
            px[..., :3] = np.minimum(1.0, px[..., :3] * 1.4)  # (they are seen on dark squares)
            r, k = divmod(i, COLUMNS)
            top = sheet.shape[0] - (r + 1) * SIDE
            sheet[top:top + SIDE, k * SIDE:(k + 1) * SIDE] = px
    out = bpy.data.images.new("pictures", sheet.shape[1], sheet.shape[0], alpha=True)
    out.pixels = sheet.ravel()
    out.filepath_raw, out.file_format = str(DIR / "pictures.png"), "PNG"
    out.save()
    print(f"[homes] pictures: {len(made)} in {(DIR / 'pictures.png').stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
