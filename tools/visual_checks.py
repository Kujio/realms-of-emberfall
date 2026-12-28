"""Checks for content/models.json and content/appearance.json (used by tools/validate_content.py).

Besides structure and id references, this opens every referenced glTF/GLB and checks that the
animation clips, bones, swappable part nodes and tinted materials named in the JSON really exist
in the file, so a typo in an animation map or attachment bone fails CI instead of silently
degrading in the client.
"""
from __future__ import annotations

import json
import posixpath
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CLIENT = ROOT / "client"
ID_RE = re.compile(r"^[a-z0-9_]{1,32}$")
COLOR_RE = re.compile(r"^#[0-9a-fA-F]{6}([0-9a-fA-F]{2})?$")
SLOTS = ("main_hand", "off_hand", "back", "head")
CARRY_SLOT = "carry"  # Phase 43: held in both arms by a camp member bringing a find home (no item shows one)
STOCK_SLOT = "stock"  # Phase 44: a camp find left by the fire (no item shows one)
WARE_SLOT = "ware"  # Phase 49: one of a hawker's goods, lying on the tray (no item shows one)
COOK_SLOT = "cook"  # Phase 55: a camp's supper over its fire (no item shows one)
ONE_HAND_GRIPS = ("hang", "tool", "food", "hammer", "tongs", "scrub", "linen")  # Phase 54 (55: food, a supper's portion; 58: a smith's and a washer's things): held at main_hand
# Phase 43: where a model holds a carried find when it names no "carry" attachment point of its own: against the
# chest, from the Mixamo-named Spine2 bone (mirrors CharacterVisual.CARRY_DEFAULT).
CARRY_BONE = "Spine2"
GENDERS = ("female", "male")
ARMOR_TYPES = ("cloth", "leather", "chain", "plate")
# Standard animation states the client asks for (client/scripts/world/anim_state.gd).
STATES = ("idle", "combat_idle", "walk", "walk_back", "run", "attack1", "attack2", "cast", "hit", "death", "sit",
          "release", "swim", "fall")
SHAPES = ("upright", "low")
# Phase 54: the points a placeholder body (a model with no scene) holds things at, as character_visual.gd's
# PLACEHOLDER_POINTS and LOW_PLACEHOLDER_POINTS (PR #50 review).
PLACEHOLDER_POINTS = {"upright": {"main_hand", "off_hand", "off_hand_held", "back", "head", "carry"}, "low": {"head", "back", "carry"}}


class GltfInfo:
    """Names inside a glTF/GLB file: nodes (bones and mesh parts), animations and materials."""

    def __init__(self, nodes: set[str], joints: set[str], meshes: set[str], animations: set[str], materials: set[str]) -> None:
        self.nodes, self.joints, self.meshes, self.animations, self.materials = nodes, joints, meshes, animations, materials


LOOP_SUFFIXES = ("_loop", "-loop", "_cycle", "-cycle")


def godot_clip_name(name: str) -> str:
    """The name Godot's glTF importer gives a clip: it drops a _Loop/-Loop/_Cycle/-Cycle suffix."""
    low = name.lower()
    for suffix in LOOP_SUFFIXES:
        if low.endswith(suffix) and len(name) > len(suffix):
            return name[:-len(suffix)]
    return name


def _named(items, what: str) -> list[dict]:
    if not isinstance(items, list) or not all(isinstance(x, dict) for x in items):
        raise ValueError(f"'{what}' must be an array of objects")
    return items


def _check_external_buffers(path: Path, buffers) -> None:
    """Buffers stored in separate files (.bin next to a .gltf) must exist. data: URIs are inline."""
    if not isinstance(buffers, list):
        raise ValueError("'buffers' must be an array")
    for b in buffers:
        uri = b.get("uri") if isinstance(b, dict) else None
        if not isinstance(uri, str) or uri.startswith("data:"):
            continue
        target = (path.parent / uri).resolve()
        if ".." in Path(uri).parts or not target.is_file():
            raise ValueError(f"buffer file '{uri}' is missing")


def read_gltf(path: Path) -> GltfInfo:
    """Names in a glTF/GLB file. Raises ValueError (or OSError) for anything malformed."""
    data = path.read_bytes()
    try:
        if path.suffix.lower() == ".glb":
            if len(data) < 20:
                raise ValueError("file too short for a GLB header")
            magic, version, total = struct.unpack_from("<III", data, 0)
            if magic != 0x46546C67 or version != 2:
                raise ValueError("not a glTF 2.0 binary")
            if total != len(data):
                raise ValueError(f"header says {total} bytes but the file has {len(data)} (truncated?)")
            # Walk every chunk: each must fit inside the file; the first must be JSON.
            off, chunks = 12, []
            while off < len(data):
                if off + 8 > len(data):
                    raise ValueError("truncated chunk header")
                clen, ctype = struct.unpack_from("<II", data, off)
                if off + 8 + clen > len(data):
                    raise ValueError("a chunk runs past the end of the file")
                chunks.append((ctype, data[off + 8:off + 8 + clen]))
                off += 8 + clen
            if not chunks or chunks[0][0] != 0x4E4F534A:
                raise ValueError("first GLB chunk is not JSON")
            doc = json.loads(chunks[0][1].decode("utf-8"))
            buffers = doc.get("buffers", []) if isinstance(doc, dict) else []
            embedded = [b for b in buffers if isinstance(b, dict) and "uri" not in b] if isinstance(buffers, list) else []
            if embedded:
                bins = [c for t, c in chunks[1:] if t == 0x004E4942]
                if not bins:
                    raise ValueError("the binary (BIN) chunk is missing")
                want = embedded[0].get("byteLength")
                # The BIN chunk holds the first URI-less buffer, padded to 4 bytes.
                if not isinstance(want, int) or not 0 <= len(bins[0]) - want <= 3:
                    raise ValueError(f"the BIN chunk has {len(bins[0])} bytes but the buffer declares {want}")
            _check_external_buffers(path, buffers)
        else:
            doc = json.loads(data.decode("utf-8"))
            _check_external_buffers(path, doc.get("buffers", []) if isinstance(doc, dict) else [])
    except (struct.error, UnicodeDecodeError, json.JSONDecodeError) as e:
        raise ValueError(str(e)) from e
    if not isinstance(doc, dict):
        raise ValueError("the glTF document must be a JSON object")
    nodes = _named(doc.get("nodes", []), "nodes")
    names = {str(n.get("name", "")) for n in nodes}
    joints: set[str] = set()
    for skin in _named(doc.get("skins", []), "skins"):
        for j in skin.get("joints", []) if isinstance(skin.get("joints", []), list) else []:
            if isinstance(j, int) and 0 <= j < len(nodes):
                joints.add(str(nodes[j].get("name", "")))
    meshes = {str(n.get("name", "")) for n in nodes if "mesh" in n}
    anims = {str(a.get("name", "")) for a in _named(doc.get("animations", []), "animations")}
    mats = {str(m.get("name", "")) for m in _named(doc.get("materials", []), "materials")}
    return GltfInfo(names, joints, meshes, anims, mats)


def res_path(scene: str) -> Path | None:
    """The file a res:// path names, or None if it is not a path inside the client project."""
    if not scene.startswith("res://"):
        return None
    rel = scene[len("res://"):]
    if rel == "" or rel.startswith(("/", "\\")) or ":" in rel or ".." in Path(rel).parts:
        return None
    full = (CLIENT / rel).resolve()
    try:
        full.relative_to(CLIENT.resolve())
    except ValueError:
        return None
    return full


def vec3(c, v, where: str, lo: float, hi: float) -> None:
    if not (isinstance(v, list) and len(v) == 3 and all(isinstance(x, (int, float)) and not isinstance(x, bool) for x in v)):
        c.err(f"{where}: must be [x, y, z] numbers")
    elif not all(lo <= x <= hi for x in v):
        c.err(f"{where}: values must be {lo}..{hi}")


def scale_ok(c, v, where: str) -> None:
    if isinstance(v, (int, float)) and not isinstance(v, bool):
        if not 0.3 <= v <= 3.0:
            c.err(f"{where}: scale must be 0.3..3")
    else:
        vec3(c, v, where, 0.3, 3.0)


def tints_ok(c, tints, where: str, info: GltfInfo | None) -> None:
    if not isinstance(tints, dict):
        c.err(f"{where}: tints must be an object of material -> colour")
        return
    for mat, col in tints.items():
        if not isinstance(col, str) or not COLOR_RE.match(col):
            c.err(f"{where}: tint '{mat}' must be a #rrggbb colour")
        if info is not None and mat != "*" and mat not in info.materials and mat not in info.meshes:
            c.err(f"{where}: tint names '{mat}', which is neither a material nor a mesh node of the model")


PALETTE = ("main", "second", "trim", "strap", "gem", "dark", "soft")
FINISHES = ("cloth", "leather", "steel", "polished", "gem", "glow")
ARMOR_GRADES = 4


WORN_SLOTS = ("head", "shoulders", "hands", "waist", "feet", "chest", "arms", "wrist", "legs", "back", "face")
CUTS = {"back": ("cloak", "shawl"), "face": ("veil", "mask")}  # Phase 73, 75: slots whose pieces have a shape of their own, not an armour type's


def worn_slot(it: dict) -> str:
    """Where an item shows: the first of its slots that does (as armor_worn in sync_client_content.py has it)."""
    return next((s for s in it.get("slots") or [] if s in WORN_SLOTS), "")


def worn_as_ok(c: Any, adoc: Any, items: list) -> None:
    """Phase 72: whatever is worn where it shows has a look: by its armour type, or named in worn_as."""
    w = "appearance.worn_as"
    named = adoc.get("worn_as", {})
    if not isinstance(named, dict):
        c.err(f"{w}: must be an object of item id -> look")
        return
    looks = adoc.get("armor_looks") if isinstance(adoc.get("armor_looks"), dict) else {}
    known = {f"{kind}_{i + 1}" for kind, tiers in looks.items() if isinstance(tiers, list) for i in range(len(tiers))}
    shown = {it.get("id"): it for it in items if isinstance(it, dict) and isinstance(it.get("slots"), list) and any(s in WORN_SLOTS for s in it["slots"])}
    for item, look in named.items():
        if item == "_comment":
            continue
        if item not in shown:
            c.err(f"{w}: '{item}' is no item worn on the {', '.join(WORN_SLOTS)}")
        cut, colon, look = look.rpartition(":") if isinstance(look, str) else ("", "", look)
        cuts = CUTS.get(worn_slot(shown.get(item, {})), ())
        if (cut not in cuts) if cuts else colon:
            c.err(f"{w}: '{item}' must name a cut ({' or '.join(cuts) or 'none'}) before its look: on the back cloak or shawl, on the face veil or mask, else none")
        if not isinstance(look, str) or look not in known:
            c.err(f"{w}: '{item}' has the unknown look '{look}'")
    for item, it in shown.items():
        if (it.get("kind") != "armor" or worn_slot(it) in CUTS) and item not in named:
            c.err(f"{w}: '{item}' is worn where it shows, but has no look")


def armor_looks_ok(c: Any, looks: Any) -> None:
    """Phase 72: how worn armour looks: for each armour type a list of tiers, each with its shapes and its palette."""
    w = "appearance.armor_looks"
    if not isinstance(looks, dict):
        c.err(f"{w}: must be an object of armour type -> tiers")
        return
    for kind in ARMOR_TYPES:
        if kind not in looks:
            c.err(f"{w}: no looks for '{kind}' armour")
    for kind, tiers in looks.items():
        if kind == "_comment":
            continue
        if kind not in ARMOR_TYPES:
            c.err(f"{w}: '{kind}' is not an armour type ({', '.join(ARMOR_TYPES)})")
            continue
        if not isinstance(tiers, list) or not tiers:
            c.err(f"{w}.{kind}: must be a non-empty list of tiers")
            continue
        last = 0
        for i, t in enumerate(tiers):
            at = f"{w}.{kind}[{i}]"
            if not isinstance(t, dict):
                c.err(f"{at}: must be an object")
                continue
            level, grade = t.get("min_level"), t.get("grade")
            if not isinstance(level, int) or isinstance(level, bool) or level <= last:
                c.err(f"{at}: min_level must be an integer above the tier's before it")
            else:
                last = level
            if not isinstance(grade, int) or isinstance(grade, bool) or not 1 <= grade <= ARMOR_GRADES:
                c.err(f"{at}: grade must be 1-{ARMOR_GRADES}")
            for slot in PALETTE:
                paint = t.get(slot)
                if not isinstance(paint, list) or len(paint) != 2 or not isinstance(paint[0], str) or not COLOR_RE.match(paint[0]) or paint[1] not in FINISHES:
                    c.err(f"{at}: '{slot}' must be [#rrggbb, finish], the finish one of {', '.join(FINISHES)}")
                elif paint[1] == "glow" and slot != "gem":
                    c.err(f"{at}: only the gem can glow")


def parts_ok(c, parts, where: str, groups: dict[str, list[str]]) -> None:
    if not isinstance(parts, dict):
        c.err(f"{where}: parts must be an object of group -> part")
        return
    for group, part in parts.items():
        if group not in groups:
            c.err(f"{where}: unknown part group '{group}'")
        elif not isinstance(part, str) or (part != "" and part not in groups[group]):
            c.err(f"{where}: part '{part}' is not in group '{group}'")


def load(path: Path, c):
    try:
        doc = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        c.err(f"missing file {path}")
        return {}
    except json.JSONDecodeError as e:
        c.err(f"{path}: invalid JSON: {e}")
        return {}
    return doc if isinstance(doc, dict) else {}


def _tack_line(v: object, least: int) -> bool:
    """A side's outline: [half width, height] points in metres."""
    return (isinstance(v, list) and least <= len(v) <= 16
            and all(isinstance(p, list) and len(p) == 2 and all(type(n) in (int, float) for n in p)
                    and 0 <= p[0] <= 2 and 0 <= p[1] <= 4 for p in v))


def check_tack(c, m: dict, w: str) -> None:
    """Phase 45: a mount's tack (docs/MODELS.md; client mount_tack.gd): where its cloth, girth and bridle lie."""
    w = f"{w}.tack"
    t = m["tack"]
    if not isinstance(t, dict):
        c.err(f"{w}: must be an object")
        return
    if "seat" not in m:
        c.err(f"{w}: only a model with a seat (a mount) has tack")
    for key in t:
        if key not in ("fine", "cloth", "rings", "girth", "bridle"):
            c.err(f"{w}: unknown key '{key}'")
    if not isinstance(t.get("fine", False), bool):  # Phase 49: won, not bought (validate_content.check_mount_tack)
        c.err(f"{w}.fine must be true or false")
    if not isinstance(t.get("cloth"), str) or not COLOR_RE.match(t["cloth"]):
        c.err(f"{w}.cloth must be #rrggbb")

    def z_ok(v: object) -> bool:
        return type(v) in (int, float) and -3 <= v <= 3

    rings = t.get("rings")
    if not (isinstance(rings, list) and 2 <= len(rings) <= 6
            and all(isinstance(r, dict) and z_ok(r.get("z")) and _tack_line(r.get("at"), 3) for r in rings)):
        c.err(f"{w}.rings must be 2 to 6 of {{z, at: [[half width, height], ...]}} (metres)")
    else:
        if len({len(r["at"]) for r in rings}) != 1:
            c.err(f"{w}.rings must all have as many points")
        if any(a["z"] >= b["z"] for a, b in zip(rings, rings[1:])):
            c.err(f"{w}.rings must run from the front (least z) to the back")
    g = t.get("girth")
    if g is not None and not (isinstance(g, dict) and z_ok(g.get("z")) and _tack_line(g.get("at"), 3)):
        c.err(f"{w}.girth must be {{z, at: [[half width, height], ...]}} (metres)")
    b = t.get("bridle")
    if b is None:
        return
    if not isinstance(b, dict) or not isinstance(b.get("bone"), str) or not b["bone"]:
        c.err(f"{w}.bridle must name the bone it is on")
        return
    for key in ("bit", "past"):
        v = b.get(key)
        if not (isinstance(v, list) and len(v) == 3 and all(type(n) in (int, float) for n in v)
                and 0 < v[0] <= 2 and 0 <= v[1] <= 4 and z_ok(v[2])):
            c.err(f"{w}.bridle.{key} must be [half width, height, z] (metres)")
    nb = b.get("noseband")
    if nb is not None and not (isinstance(nb, list) and len(nb) == 2 and all(type(n) in (int, float) for n in nb)
                               and 0 <= nb[0] < nb[1] <= 4):
        c.err(f"{w}.bridle.noseband must be [low, high] (metres)")
    # Phase 56: where it drinks from at the rail (client rail_manners.gd); without it, it does not.
    mouth = b.get("mouth")
    if mouth is not None and not (isinstance(mouth, list) and len(mouth) == 2 and all(type(n) in (int, float) for n in mouth)
                                  and 0 <= mouth[0] <= 4 and -3 <= mouth[1] < 0):
        c.err(f"{w}.bridle.mouth must be [height, z] (metres, z in front: below 0)")


def validate_visuals(c, content_dir: Path, races: list[dict], classes: list[dict]) -> None:
    mdoc = load(content_dir / "models.json", c)
    adoc = load(content_dir / "appearance.json", c)
    models = c.list_of(mdoc, "models", "models.json")
    maps = c.list_of(mdoc, "animation_maps", "models.json")
    visuals = c.list_of(mdoc, "item_visuals", "models.json")

    def ids(entries: list[dict], kind: str) -> dict[str, dict]:
        out: dict[str, dict] = {}
        for i, e in enumerate(entries):
            eid = c.string(e, "id", f"{kind}[{i}]")
            if not ID_RE.match(eid or "-"):
                c.err(f"{kind} id '{eid}' must be 1-32 chars of [a-z0-9_]")
            if eid in out:
                c.err(f"duplicate {kind} id '{eid}'")
            out[eid] = e
        return out

    model_by = ids(models, "model")
    map_by = ids(maps, "animation map")
    visual_by = ids(visuals, "item visual")
    cache: dict[str, GltfInfo | None] = {}

    def scene_info(scene: str, where: str) -> GltfInfo | None:
        if scene == "":
            return None
        if scene in cache:
            return cache[scene]
        p = res_path(scene)
        info = None
        if p is None or p.suffix.lower() not in (".glb", ".gltf"):
            c.err(f"{where}: scene must be \"\" or a res:// path to a .glb/.gltf file")
        elif not p.is_file():
            c.err(f"{where}: scene file {scene} does not exist")
        else:
            try:
                info = read_gltf(p)
            except (ValueError, OSError) as e:
                c.err(f"{where}: cannot read {scene}: {e}")
        cache[scene] = info
        return info

    for mid, a in map_by.items():
        w = f"animation map '{mid}'"
        clips = a.get("clips")
        if not isinstance(clips, dict) or not clips:
            c.err(f"{w}: 'clips' must be a non-empty object")
            continue
        for state, spec in clips.items():
            if state not in STATES:
                c.err(f"{w}: unknown state '{state}' (standard states: {', '.join(STATES)})")
            if not isinstance(spec, dict) or not isinstance(spec.get("clip"), str) or not spec["clip"]:
                c.err(f"{w}.{state}: must be an object with a 'clip' name")
                continue
            gs = spec.get("ground_speed")
            if gs is not None and (not isinstance(gs, (int, float)) or isinstance(gs, bool) or not 0.01 <= gs <= 30):
                c.err(f"{w}.{state}: ground_speed must be 0.01..30 m/s (at the model's own size, so tiny animals are slow)")
            at = spec.get("from", 0)
            if not isinstance(at, (int, float)) or isinstance(at, bool) or not 0 <= at <= 10:
                c.err(f"{w}.{state}: 'from' must be 0..10 seconds")
            if "loop" in spec and not isinstance(spec["loop"], bool):
                c.err(f"{w}.{state}: loop must be true or false")
        if "idle" not in clips:
            c.err(f"{w}: an 'idle' clip is required")
        for key, lo, hi in (("walk_run_threshold", 0.1, 30), ("blend", 0.0, 2.0)):
            v = a.get(key)
            if v is not None and (not isinstance(v, (int, float)) or isinstance(v, bool) or not lo <= v <= hi):
                c.err(f"{w}: {key} must be {lo}..{hi}")

    model_groups: dict[str, dict[str, list[str]]] = {}
    model_attachments: dict[str, dict] = {}
    model_info: dict[str, GltfInfo | None] = {}
    # Phase 65: the meshes of each scene that some model chooses between.
    choices: dict[str, set[str]] = {}
    for m in model_by.values():
        if isinstance(m.get("scene"), str) and isinstance(m.get("parts"), dict):
            choices.setdefault(posixpath.normpath(m["scene"]), set()).update(n for v in m["parts"].values() if isinstance(v, list) for n in v if isinstance(n, str))
    for mid, m in model_by.items():
        w = f"model '{mid}'"
        scene = c.string(m, "scene", w)
        if "yaw_offset_deg" in m and not -360 <= c.number(m, "yaw_offset_deg", w) <= 360:
            c.err(f"{w}: yaw_offset_deg must be -360..360")
        if "saddle" in m:  # Phase 33's share of the drawn height, replaced by the seat
            c.err(f"{w}: saddle is replaced by seat [z, y] (metres along and above the drawn mount)")
        if "seat" in m:  # Phase 35: any model may be a mount; where on its back the rider sits
            st = m["seat"]
            if not (isinstance(st, list) and len(st) == 2 and all(type(v) in (int, float) for v in st)
                    and -1.5 <= st[0] <= 1.5 and 0.2 <= st[1] <= 2.6):
                c.err(f"{w}: seat must be [z, y] with z -1.5..1.5 and y 0.2..2.6 (metres)")
        if "tack" in m:  # Phase 45: the saddle cloth, girth and bridle drawn on it when ridden
            check_tack(c, m, w)
        if "mount_scale" in m and not 0.5 <= c.number(m, "mount_scale", w) <= 4:
            c.err(f"{w}: mount_scale must be 0.5..4")
        if m.get("static") is True:
            # Phase 13: a still object (a crafting station) drawn by a prop scene: no skeleton, no clips, no parts.
            p = res_path(scene) if scene else None
            if scene and (p is None or p.suffix.lower() != ".tscn" or not scene.startswith("res://zones/props/")):
                c.err(f"{w}: a static model's scene must be \"\" or a res://zones/props/*.tscn prop scene")
            elif p is not None and not p.is_file():
                c.err(f"{w}: scene file {scene} does not exist")
            for key in ("animations", "parts", "attachments", "default_parts"):
                if key in m:
                    c.err(f"{w}: a static model has no {key}")
            model_info[mid] = None
            for key, lo, hi in (("scale", 0.05, 20), ("nameplate_height", 0.2, 30), ("collision_radius", 0.05, 15)):
                v = c.number(m, key, w)
                if not lo <= v <= hi:
                    c.err(f"{w}: {key} must be {lo}..{hi}")
            ph = c.obj(m.get("placeholder"), f"{w}.placeholder")
            if ph.get("shape") not in SHAPES:
                c.err(f"{w}.placeholder: shape must be one of {', '.join(SHAPES)}")
            if not isinstance(ph.get("color"), str) or not COLOR_RE.match(ph["color"]):
                c.err(f"{w}.placeholder: color must be #rrggbb")
            continue
        if "static" in m and m["static"] is not False:
            c.err(f"{w}: static must be true or false")
        info = scene_info(scene, w)
        model_info[mid] = info
        bridle = m["tack"].get("bridle") if isinstance(m.get("tack"), dict) else None
        if info is not None and isinstance(bridle, dict) and isinstance(bridle.get("bone"), str) and bridle["bone"] not in info.joints:
            c.err(f"{w}.tack.bridle: the model has no bone '{bridle['bone']}'")
        if info is not None and isinstance(bridle, dict) and "mouth" in bridle and not {"Neck", "Head"} <= set(info.joints):
            c.err(f"{w}.tack.bridle.mouth: it drinks with its neck and head, and the model has no bones 'Neck' and 'Head'")
        for key, lo, hi in (("scale", 0.05, 20), ("nameplate_height", 0.2, 30), ("collision_radius", 0.05, 15)):
            if key == "scale" and key not in m:
                continue
            v = c.number(m, key, w)
            if not lo <= v <= hi:
                c.err(f"{w}: {key} must be {lo}..{hi}")
        ph = c.obj(m.get("placeholder"), f"{w}.placeholder")
        if ph.get("shape") not in SHAPES:
            c.err(f"{w}.placeholder: shape must be one of {', '.join(SHAPES)}")
        if not isinstance(ph.get("color"), str) or not COLOR_RE.match(ph["color"]):
            c.err(f"{w}.placeholder: color must be #rrggbb")
        anim = m.get("animations", "")
        if not isinstance(anim, str):
            c.err(f"{w}: 'animations' must be an animation map id")
            anim = ""
        clips_of = map_by.get(anim, {}).get("clips") if anim else None
        if anim and anim not in map_by:
            c.err(f"{w}: unknown animation map '{anim}'")
        elif anim and info is not None and isinstance(clips_of, dict):
            runtime = {godot_clip_name(a) for a in info.animations}
            for state, spec in clips_of.items():
                clip = spec.get("clip") if isinstance(spec, dict) else None
                if isinstance(clip, str) and clip not in info.animations and godot_clip_name(clip) not in runtime:
                    c.err(f"{w}: animation map '{anim}' state '{state}' uses clip '{spec.get('clip')}', not in {scene}")
        if scene and not anim:
            c.err(f"{w}: a model with a scene needs an animation map ('animations')")
        groups = m.get("parts", {})
        if not isinstance(groups, dict) or not all(isinstance(v, list) and all(isinstance(x, str) for x in v) for v in groups.values()):
            c.err(f"{w}: parts must be an object of group -> [node names]")
            groups = {}
        model_groups[mid] = groups
        if info is not None:
            for g, names in groups.items():
                for n in names:
                    if n not in info.meshes:
                        c.err(f"{w}: part '{n}' (group '{g}') is not a mesh node in {scene}")
        parts_ok(c, m.get("default_parts", {}), f"{w}.default_parts", groups)
        # Phase 47: what the model itself holds, hidden while it carries something. Phase 70: what it wields, laid by
        # while it carries, works or sits.
        in_hands = m.get("in_hands", [])
        wields = m.get("wields", [])
        if not isinstance(wields, list) or not all(isinstance(n, str) for n in wields):
            c.err(f"{w}: wields must be an array of node names")
        elif info is not None:
            for n in wields:
                if n not in info.meshes:
                    c.err(f"{w}: wields node '{n}' is not a mesh node in {scene}")
                if isinstance(in_hands, list) and n in in_hands:
                    c.err(f"{w}: '{n}' is both in_hands and wielded")
        if not isinstance(in_hands, list) or not all(isinstance(n, str) for n in in_hands):
            c.err(f"{w}: in_hands must be an array of node names")
        elif info is not None:
            listed = {n for names in groups.values() for n in names} | set(in_hands)
            for n in sorted((choices.get(posixpath.normpath(scene), set()) & set(info.meshes)) - listed):
                c.err(f"{w}: '{n}' is always shown on it, and is one of several to choose from on another model of {scene}: put it in a group of its parts")
            for n in in_hands:
                if n not in info.meshes:
                    c.err(f"{w}: in_hands node '{n}' is not a mesh node in {scene}")
                if any(isinstance(ps, list) and n in ps for ps in (groups.values() if isinstance(groups, dict) else [])):
                    c.err(f"{w}: in_hands node '{n}' is also one of its parts")
        if "tints" in m:
            tints_ok(c, m["tints"], w, info)
        att = m.get("attachments", {})
        if not isinstance(att, dict):
            c.err(f"{w}: attachments must be an object of point -> {{bone, position, rotation_deg}}")
            att = {}
        model_attachments[mid] = att
        for point, spec in att.items():
            wa = f"{w}.attachments.{point}"
            if not ID_RE.match(point):
                c.err(f"{wa}: attachment point names are [a-z0-9_]")
            if isinstance(spec, str):
                spec = {"bone": spec}
            if not isinstance(spec, dict) or not isinstance(spec.get("bone"), str):
                c.err(f"{wa}: must name a 'bone'")
                continue
            if info is not None and spec["bone"] not in info.joints:
                c.err(f"{wa}: bone '{spec['bone']}' is not a joint in {scene}")
            if "position" in spec:
                vec3(c, spec["position"], f"{wa}.position", -10, 10)
            if "rotation_deg" in spec:
                vec3(c, spec["rotation_deg"], f"{wa}.rotation_deg", -360, 360)

    for vid, v in visual_by.items():
        w = f"item visual '{vid}'"
        info = scene_info(c.string(v, "scene", w), w)
        if not v.get("scene"):
            c.err(f"{w}: scene is required")
        if v.get("slot") not in SLOTS + (CARRY_SLOT, STOCK_SLOT, WARE_SLOT, COOK_SLOT):
            c.err(f"{w}: slot must be one of {', '.join(SLOTS + (CARRY_SLOT, STOCK_SLOT, WARE_SLOT, COOK_SLOT))}")
        if "places" in v:  # Phase 49: where a hawker's goods lie on it
            if v.get("slot") != CARRY_SLOT or not isinstance(v["places"], list) or not 1 <= len(v["places"]) <= 16:
                c.err(f"{w}: places must be 1..16 of [x, y, z], on a carry visual")
            else:
                for k, at in enumerate(v["places"]):
                    vec3(c, at, f"{w}.places[{k}]", -2, 2)
        if "attach_point" in v and (not isinstance(v["attach_point"], str) or not ID_RE.match(v["attach_point"])):
            c.err(f"{w}: attach_point must be an attachment point name")
        if "grip" in v and (v["grip"] not in ("sides",) + ONE_HAND_GRIPS or v.get("slot") != CARRY_SLOT):  # Phase 47 (Phase 54: hang, tool; 55: food; 58)
            c.err(f"{w}: grip may only be 'sides', 'hang', 'tool', 'food', 'hammer', 'tongs', 'scrub' or 'linen', on a carry visual")
        elif v.get("grip") in ONE_HAND_GRIPS and v.get("attach_point") != "main_hand":
            c.err(f"{w}: a thing held in one hand (grip '{v['grip']}') is held at attach_point main_hand")
        if "seat" in v:  # Phase 48: how high its top is, at scale 1, to sit on
            if not isinstance(v["seat"], (int, float)) or isinstance(v["seat"], bool) or not 0 < v["seat"] <= 3 or v.get("slot") != STOCK_SLOT:
                c.err(f"{w}: seat must be a height of 0..3, on a stock visual")
        if "position" in v:
            vec3(c, v["position"], f"{w}.position", -10, 10)
        if "rotation_deg" in v:
            vec3(c, v["rotation_deg"], f"{w}.rotation_deg", -360, 360)
        if "scale" in v:
            # Phase 44: a stock visual is drawn at one scale all round (camp_stock.gd; PR #40 review).
            if v.get("slot") in (STOCK_SLOT, COOK_SLOT) and (not isinstance(v["scale"], (int, float)) or isinstance(v["scale"], bool)):
                c.err(f"{w}.scale: a stock or cook visual's scale must be a single number")
            else:
                scale_ok(c, v["scale"], f"{w}.scale")
        _ = info

    items = load(content_dir / "items.json", c).get("items", [])
    item_visual = {}
    for it in items if isinstance(items, list) else []:
        if isinstance(it, dict) and "visual" in it:
            vis = it["visual"]
            if not isinstance(vis, str):
                c.err(f"item '{it.get('id')}': 'visual' must be an item visual id")
            elif vis not in visual_by:
                c.err(f"item '{it.get('id')}': unknown visual '{vis}'")
            elif visual_by[vis].get("slot") == CARRY_SLOT:
                c.err(f"item '{it.get('id')}': visual '{vis}' is carried in the arms, not worn")
            elif visual_by[vis].get("slot") == STOCK_SLOT:
                c.err(f"item '{it.get('id')}': visual '{vis}' is left by a camp's fire, not worn")
            elif visual_by[vis].get("slot") == WARE_SLOT:
                c.err(f"item '{it.get('id')}': visual '{vis}' lies on a hawker's tray, it is not worn")
            elif visual_by[vis].get("slot") == COOK_SLOT:  # Phase 55
                c.err(f"item '{it.get('id')}': visual '{vis}' cooks over a camp's fire, it is not worn")
            elif isinstance(it.get("id"), str):
                item_visual[it["id"]] = vis
    for f, key in (("mobs.json", "mobs"), ("npcs.json", "npcs")):
        entries = load(content_dir / f, c).get(key, [])
        for e in entries if isinstance(entries, list) else []:
            if not isinstance(e, dict):
                continue
            mdl = e.get("model", "humanoid")
            if not isinstance(mdl, str):
                c.err(f"{key[:-1]} '{e.get('id')}': 'model' must be a model id")
            elif mdl not in model_by:
                c.err(f"{key[:-1]} '{e.get('id')}': unknown model '{mdl}'")
    # Phase 43: a camp's finds are carry visuals, and every mob that may bring one home can hold it (its model names
    # a carry point, or has the Spine2 bone the default point hangs from; a placeholder holds it anyway).
    sdoc = load(content_dir / "social.json", c)
    town = sdoc.get("town") if isinstance(sdoc, dict) else None
    sets = town.get("barks") if isinstance(town, dict) else None
    finding: set[str] = set()
    eating: set = set()  # Phase 55: sets whose camps eat supper from the hand
    for b in sets if isinstance(sets, list) else []:
        if not isinstance(b, dict) or not isinstance(b.get("finds"), list):
            continue
        for f in b["finds"]:
            carry = f.get("carry") if isinstance(f, dict) else None
            if not isinstance(carry, str):
                continue  # (social_check reports the shape)
            if carry not in visual_by:
                c.err(f"social.town.barks '{b.get('id')}': find '{carry}': unknown item visual")
            elif visual_by[carry].get("slot") != CARRY_SLOT:
                c.err(f"social.town.barks '{b.get('id')}': find '{carry}': its visual's slot must be carry")
            elif visual_by[carry].get("attach_point", CARRY_SLOT) != CARRY_SLOT:  # Phase 54 (PR #50 review)
                c.err(f"social.town.barks '{b.get('id')}': find '{carry}': a find is carried home in both arms, at the carry point "
                      f"(not '{visual_by[carry].get('attach_point')}')")
            left = f.get("left") if isinstance(f, dict) else None  # Phase 44: what it leaves by the fire
            if not isinstance(left, str) or left == "":
                continue
            if left not in visual_by:
                c.err(f"social.town.barks '{b.get('id')}': find '{carry}': unknown left visual '{left}'")
            elif visual_by[left].get("slot") != STOCK_SLOT:
                c.err(f"social.town.barks '{b.get('id')}': find '{carry}': its left visual's slot must be stock")
            elif f.get("use") == "sit" and not visual_by[left].get("seat"):  # Phase 48
                c.err(f"social.town.barks '{b.get('id')}': find '{carry}': its left visual '{left}' has no seat to sit on")
            meal = f.get("meal")  # Phase 55: cooked over the fire, eaten from the hand
            if not isinstance(meal, dict):
                continue  # (social_check reports the shape)
            wm = f"social.town.barks '{b.get('id')}': find '{carry}': meal "
            cook, portion = meal.get("cook"), meal.get("portion")
            if isinstance(cook, str) and cook:
                if cook not in visual_by:
                    c.err(wm + f"cook: unknown item visual '{cook}'")
                elif visual_by[cook].get("slot") != COOK_SLOT:
                    c.err(wm + f"cook '{cook}': its slot must be cook")
            if isinstance(portion, str) and portion:
                if portion not in visual_by:
                    c.err(wm + f"portion: unknown item visual '{portion}'")
                elif visual_by[portion].get("slot") != CARRY_SLOT:
                    c.err(wm + f"portion '{portion}': its slot must be carry")
                elif visual_by[portion].get("grip") != "food":
                    c.err(wm + f"portion '{portion}': a portion is eaten from one hand (grip 'food')")
                elif isinstance(b.get("id"), str):
                    eating.add(b["id"])
            morning = meal.get("breakfast")  # Phase 57: what supper leaves, kept by the fire till dawn
            kept = morning.get("kept") if isinstance(morning, dict) else None
            if isinstance(kept, str) and kept:
                if kept not in visual_by:
                    c.err(wm + f"breakfast kept: unknown item visual '{kept}'")
                elif visual_by[kept].get("slot") != STOCK_SLOT:
                    c.err(wm + f"breakfast kept '{kept}': its slot must be stock")
        if b["finds"] and isinstance(b.get("id"), str):
            finding.add(b["id"])

    def held_points(mdl: str) -> set[str] | None:
        """Phase 54: the points model `mdl` holds things at: its attachments, or a placeholder body's (None: unknown)."""
        if model_info.get(mdl) is not None:
            return set(model_attachments.get(mdl, {}))
        m = model_by.get(mdl)
        if not isinstance(m, dict) or m.get("scene") or m.get("static"):
            return None  # (a missing scene, or a static model, is reported elsewhere)
        shape = m["placeholder"].get("shape") if isinstance(m.get("placeholder"), dict) else None
        return PLACEHOLDER_POINTS.get(shape) if isinstance(shape, str) else None  # (a bad shape is reported above)

    mobs = load(content_dir / "mobs.json", c).get("mobs", [])
    for e in mobs if isinstance(mobs, list) else []:
        if not isinstance(e, dict) or not isinstance(e.get("barks"), str) or e["barks"] not in finding:  # (validate_content reports a bad one)
            continue
        mdl = e.get("model", "humanoid")
        info = model_info.get(mdl) if isinstance(mdl, str) else None
        if info is not None and CARRY_SLOT not in model_attachments.get(mdl, {}) and CARRY_BONE not in info.joints:
            c.err(f"mob '{e.get('id')}': its camp brings finds home, but model '{mdl}' has no carry point or {CARRY_BONE} bone")
        if e["barks"] in eating and isinstance(mdl, str) and (points := held_points(mdl)) is not None and "main_hand" not in points:
            c.err(f"mob '{e.get('id')}': its camp eats supper from the hand, but model '{mdl}' has no main_hand point")  # Phase 55
    # Phase 47: so are a townsperson's loads, and its model can hold them.
    for e in mobs if isinstance(mobs, list) else []:
        loads = e.get("loads") if isinstance(e, dict) else None
        if not isinstance(loads, list) or not loads:
            continue
        if isinstance(e.get("barks"), str) and e["barks"] in finding:
            c.err(f"mob '{e.get('id')}': has loads, and barks '{e['barks']}' with a camp's finds: it may carry only one kind")
        for load_id in loads:
            if not isinstance(load_id, str):
                continue  # (validate_content reports the shape)
            if not 1 <= len(load_id) <= 32:
                c.err(f"mob '{e.get('id')}': a load must be an item visual id of 1-32 characters")
            if load_id not in visual_by:
                c.err(f"mob '{e.get('id')}': load '{load_id}': unknown item visual")
            elif visual_by[load_id].get("slot") != CARRY_SLOT:
                c.err(f"mob '{e.get('id')}': load '{load_id}': its visual's slot must be carry")
            elif isinstance(point := visual_by[load_id].get("attach_point"), str) and point != CARRY_SLOT and isinstance(e.get("model"), str) and \
                    (points := held_points(e["model"])) is not None and point not in points:  # (carry falls back to Spine2, below)
                c.err(f"mob '{e.get('id')}': load '{load_id}' is held at '{point}', which model '{e['model']}' has no attachment point for")  # Phase 54
        mdl = e.get("model", "humanoid")
        info = model_info.get(mdl) if isinstance(mdl, str) else None
        at_carry = any(isinstance(visual_by.get(x), dict) and visual_by[x].get("attach_point", CARRY_SLOT) == CARRY_SLOT
                       for x in loads if isinstance(x, str))  # (Phase 54: loads held in the hand need no carry point)
        if info is not None and at_carry and CARRY_SLOT not in model_attachments.get(mdl, {}) and CARRY_BONE not in info.joints:
            c.err(f"mob '{e.get('id')}': carries loads about, but model '{mdl}' has no carry point or {CARRY_BONE} bone")
    # Phase 49: every ware of a hawker shows on the tray, which has a place for each of the day's.
    loads_of = {e["id"]: e["loads"] for e in mobs if isinstance(e, dict) and isinstance(e.get("id"), str) and isinstance(e.get("loads"), list)
                } if isinstance(mobs, list) else {}
    npcs = load(content_dir / "npcs.json", c).get("npcs", [])
    for n in npcs if isinstance(npcs, list) else []:
        tray = n.get("tray") if isinstance(n, dict) else None
        if not isinstance(tray, dict) or not isinstance(tray.get("wares"), list):
            continue  # (validate_content reports the shape)
        w = f"npc '{n.get('id')}'"
        for ware in tray["wares"]:
            shows = ware.get("shows") if isinstance(ware, dict) else None
            if not isinstance(shows, str) or not 1 <= len(shows) <= 32:
                c.err(f"{w}: every ware 'shows' an item visual id of 1-32 characters on the tray")
            elif shows not in visual_by:
                c.err(f"{w}: a ware shows unknown item visual '{shows}'")
            elif visual_by[shows].get("slot") != WARE_SLOT:
                c.err(f"{w}: a ware shows '{shows}', whose slot is not ware")
        walks, lines = n.get("walks"), tray.get("lines")
        for load_id in loads_of.get(walks, []) if isinstance(walks, str) else []:
            places = visual_by[load_id].get("places", []) if isinstance(load_id, str) and load_id in visual_by else []
            if isinstance(lines, int) and isinstance(places, list) and len(places) < lines:
                c.err(f"{w}: its '{load_id}' has {len(places)} places for {lines} lines of goods")
    if "humanoid" not in model_by:
        c.err("models.json: a 'humanoid' model is required (restored player corpses use it)")

    # Appearance: every race has both genders; class looks must fit every player model.
    race_ids = {r.get("id") for r in races}
    class_ids = {cl.get("id") for cl in classes}
    player_models: set[str] = set()
    seen: set[str] = set()
    for i, ra in enumerate(c.list_of(adoc, "races", "appearance.json")):
        rid = c.string(ra, "race", f"appearance.races[{i}]")
        w = f"appearance race '{rid}'"
        if not rid:
            continue
        if rid not in race_ids:
            c.err(f"{w}: unknown race")
        if rid in seen:
            c.err(f"{w}: listed twice")
        seen.add(rid)
        for g in GENDERS:
            spec = c.obj(ra.get(g), f"{w}.{g}")
            mid = c.string(spec, "model", f"{w}.{g}")
            if not mid:
                continue
            outfits = spec.get("outfits", {})
            if not isinstance(outfits, dict):
                c.err(f"{w}.{g}: outfits must be an object of armour type -> look")
                outfits = {}
            # The gender's own look, then each outfit: its fields replace the gender's (tints and parts too).
            looks = [(f"{w}.{g}", spec)]
            for armor, o in outfits.items():
                if armor not in ARMOR_TYPES:
                    c.err(f"{w}.{g}.outfits: '{armor}' is not an armour type ({', '.join(ARMOR_TYPES)})")
                    continue
                if not isinstance(o, dict):
                    c.err(f"{w}.{g}.outfits.{armor}: must be an object")
                    continue
                looks.append((f"{w}.{g}.outfits.{armor}", {**{k: v for k, v in spec.items() if k != "outfits"}, **o}))
            for where, lk in looks:
                lmid = lk.get("model")
                if not isinstance(lmid, str) or lmid not in model_by:
                    c.err(f"{where}: unknown model '{lmid}'")
                    continue
                player_models.add(lmid)
                if "scale" in lk:
                    scale_ok(c, lk["scale"], f"{where}.scale")
                if "tints" in lk:
                    tints_ok(c, lk["tints"], where, model_info.get(lmid))
                parts_ok(c, lk.get("parts", {}), where, model_groups.get(lmid, {}))
    for rid in sorted(race_ids - seen):
        c.err(f"race '{rid}': no entry in appearance.json")
    tiers = adoc.get("armor_tiers")
    if tiers is not None:
        w = "appearance.armor_tiers"
        if not isinstance(tiers, dict):
            c.err(f"{w}: must be an object")
        else:
            if not isinstance(tiers.get("prefix"), str) or not tiers["prefix"]:
                c.err(f"{w}: 'prefix' must be a mesh node name prefix")
            if not isinstance(tiers.get("keep", []), list) or not all(isinstance(k, str) for k in tiers.get("keep", [])):
                c.err(f"{w}: 'keep' must be a list of mesh node names")
            steps = tiers.get("tiers")
            if not isinstance(steps, list) or not steps:
                c.err(f"{w}: 'tiers' must be a non-empty list")
                steps = []
            last = 0
            for i, t in enumerate(steps):
                ok = isinstance(t, dict) and isinstance(t.get("min_level"), int) and not isinstance(t.get("min_level"), bool)
                if not ok or not isinstance(t.get("tint"), str) or not COLOR_RE.match(t["tint"]):
                    c.err(f"{w}.tiers[{i}]: needs an integer min_level and a #rrggbb tint")
                    continue
                if t["min_level"] <= last and i > 0:
                    c.err(f"{w}.tiers[{i}]: min_level must increase")
                last = t["min_level"]
            if "epic" in tiers and (not isinstance(tiers["epic"], str) or not COLOR_RE.match(tiers["epic"])):
                c.err(f"{w}: 'epic' must be a #rrggbb tint")
    armor_looks_ok(c, adoc.get("armor_looks"))
    worn_as_ok(c, adoc, items if isinstance(items, list) else [])
    seen.clear()
    for i, ca in enumerate(c.list_of(adoc, "classes", "appearance.json")):
        cid = c.string(ca, "class", f"appearance.classes[{i}]")
        w = f"appearance class '{cid}'"
        if not cid:
            continue
        if cid not in class_ids:
            c.err(f"{w}: unknown class")
        if cid in seen:
            c.err(f"{w}: listed twice")
        seen.add(cid)
        for mid in sorted(player_models):
            if not model_by.get(mid, {}).get("class_style", True):
                continue  # dressed by its own outfit: class tints and parts do not apply
            if "tints" in ca:
                tints_ok(c, ca["tints"], f"{w} (on model '{mid}')", model_info.get(mid))
            parts_ok(c, ca.get("parts", {}), f"{w} (on model '{mid}')", model_groups.get(mid, {}))
        held = ca.get("held", {})
        if not isinstance(held, dict):
            c.err(f"{w}: held must be an object of slot -> item id")
            held = {}
        for slot, item in held.items():
            if slot not in SLOTS:
                c.err(f"{w}: held slot '{slot}' must be one of {', '.join(SLOTS)}")
            if not isinstance(item, str):
                c.err(f"{w}: held '{slot}' must be an item id")
                continue
            vid = item_visual.get(item)
            if vid is None:
                c.err(f"{w}: holds '{item}', which is not an item with a visual")
                continue
            v = visual_by.get(vid, {})
            if v.get("slot") != slot:
                c.err(f"{w}: item '{item}' belongs in {v.get('slot')}, not {slot}")
            point = v.get("attach_point", slot)
            if not isinstance(point, str):
                continue  # already reported on the item visual
            for mid in sorted(player_models):
                att = model_attachments.get(mid, {})
                if model_info.get(mid) is not None and point not in att:
                    c.err(f"{w}: model '{mid}' has no '{point}' attachment point for '{item}'")


ENV_DIR = ROOT / "client" / "assets" / "env"
DUNGEON_KIT_DIR = ROOT / "client" / "assets" / "dungeon"  # Phase 71


TEXTURE_DIR = CLIENT / "assets" / "textures"
WATER_SIDES = ("-x", "+x", "-z", "+z")
# Phase 11 surface blocks: texture keys, colour keys and number ranges per block.
SURFACE_BLOCKS = {
    "ground": (("base", "high", "slope", "shore", "path", "street"),
               ("base_tint", "high_tint", "slope_tint", "shore_tint", "path_tint", "street_tint"),
               (("scale", 0.5, 50.0), ("skirt", 0.0, 200.0), ("shore_band", 0.1, 5.0), ("street_scale", 0.5, 20.0))),
    # Phase 25: a river's water (client/scripts/world/routes.gd).
    "river": ((), ("color", "foam"), (("opacity", 0.0, 1.0), ("speed", 0.0, 5.0))),
    "sky": ((), ("cloud", "shade"), (("cover", 0.0, 1.0), ("fog", 0.0, 1.0), ("sun_size", 0.0, 5.0))),
    # Phase 32: 'ceiling' and 'ceiling_scale' for the slab over the rooms (client/scripts/world/surfaces.gd).
    "dungeon": (("floor", "wall", "wall_top", "ceiling"), (),
                (("floor_scale", 0.5, 50.0), ("wall_scale", 0.5, 50.0), ("ceiling_scale", 0.5, 50.0), ("roughness", 0.0, 1.0))),
}


# Phase 29: a dungeon's architecture (client/scripts/world/dungeon_architecture.gd STYLES, ARCHES and LIGHTS).
ARCH_STYLES = ("masonry", "timber", "rock", "none")
ARCH_SHAPES = ("round", "pointed")
ARCH_LIGHTS = ("torch", "lantern", "crystal", "fungus", "ember", "")
# Phase 32: what hangs from the ceiling (dungeon_architecture.gd CEILINGS); no key means the style's own.
ARCH_CEILINGS = ("ribs", "beams", "rock", "flat", "none")
ARCH_NUMBERS = (("glow", 0.0, 1.0), ("rubble", 0.0, 1.0), ("ruined", 0.0, 0.9), ("seal_glow", 0.0, 2.0), ("trim_scale", 0.5, 50.0),
                ("stalactites", 0.0, 1.0), ("panels", 0.0, 1.0))
ARCH_COUNTS = (("light_every", 1, 16), ("pilaster_every", 0, 8), ("rib_every", 0, 16), ("ceiling_every", 1, 8))


def validate_architecture(c, where: str, b: dict) -> None:
    """A biome's (or the default's) 'architecture' block: known style, arch and lights, a trim texture that
    exists, colours, and numbers in range ('seal' may be "" for none)."""
    if "architecture" not in b:
        return
    a = b["architecture"]
    w = f"{where}.architecture"
    if not isinstance(a, dict):
        c.err(f"{w}: must be an object")
        return
    known = {"style", "arch", "lights", "ceiling", "trim", "trim_tint", "timber_tint", "light", "seal", "alcove", "kit"} | {n for n, _, _ in ARCH_NUMBERS + ARCH_COUNTS}
    for k in a:
        if k not in known:
            c.err(f"{w}: unknown key '{k}'")
    for key, allowed in (("style", ARCH_STYLES), ("arch", ARCH_SHAPES), ("lights", ARCH_LIGHTS), ("ceiling", ARCH_CEILINGS)):
        if key in a and a[key] not in allowed:
            c.err(f"{w}: {key} '{a[key]}' must be one of {', '.join(repr(x) for x in allowed)}")
    if "trim" in a and (not isinstance(a["trim"], str) or not (TEXTURE_DIR / f"{a['trim']}.png").is_file()):
        c.err(f"{w}: trim '{a['trim']}' is not a texture in client/assets/textures (tools/gen_textures.py)")
    # Phase 71: its modelled pieces (tools/blender/build_dungeon.py).
    if "kit" in a and (not isinstance(a["kit"], str) or not re.fullmatch(r"[a-z0-9_]+", a["kit"]) or not (DUNGEON_KIT_DIR / f"{a['kit']}.glb").is_file()):
        c.err(f"{w}: kit '{a['kit']}' is not a file in client/assets/dungeon")
    if (a.get("style") == "timber" or a.get("ceiling") == "beams") and not (TEXTURE_DIR / "timber.png").is_file():
        c.err(f"{w}: the timber style needs client/assets/textures/timber.png (tools/gen_textures.py)")
    for key in ("trim_tint", "timber_tint", "light", "seal"):
        v = a.get(key)
        if key in a and not (isinstance(v, str) and (COLOR_RE.match(v) or (key == "seal" and v == ""))):
            c.err(f"{w}: {key} must be #rrggbb" + (' or "" for none' if key == "seal" else ""))
    for key, lo, hi in ARCH_NUMBERS:
        if key in a and (not is_number(a[key]) or not lo <= a[key] <= hi):
            c.err(f"{w}: {key} must be {lo}..{hi}")
    for key, lo, hi in ARCH_COUNTS:
        if key in a and (not isinstance(a[key], int) or isinstance(a[key], bool) or not lo <= a[key] <= hi):
            c.err(f"{w}: {key} must be a whole number {lo}..{hi}")
    # Phase 30: the statues set in alcoves, each a model in client/assets/env with a largest scale.
    alcove = a.get("alcove", [])
    if not isinstance(alcove, list):
        c.err(f"{w}: alcove must be a list of {{model, scale}}")
        alcove = []
    for i, e in enumerate(alcove):
        m = e.get("model") if isinstance(e, dict) else None
        if not isinstance(m, str) or not (ENV_DIR / f"{m}.glb").is_file():
            c.err(f"{w}.alcove[{i}]: model '{m}' is not a file in client/assets/env")
        sc = e.get("scale", 1.0) if isinstance(e, dict) else None
        if not is_number(sc) or not 0 < sc <= 20:
            c.err(f"{w}.alcove[{i}]: scale must be a number above 0 and at most 20")


def is_number(v) -> bool:
    return isinstance(v, (int, float)) and not isinstance(v, bool)


def validate_surfaces(c, where: str, b: dict) -> None:
    """A biome's (or the default's) ground, sky and dungeon blocks: textures exist, colours and numbers in range."""
    for block, (textures, colors, numbers) in SURFACE_BLOCKS.items():
        if block not in b:
            continue
        blk = b[block]
        w = f"{where}.{block}"
        if not isinstance(blk, dict):
            c.err(f"{w}: must be an object")
            continue
        known = set(textures) | set(colors) | {n for n, _, _ in numbers}
        for k in blk:
            if k not in known:
                c.err(f"{w}: unknown key '{k}'")
        for k in textures:
            if k in blk and (not isinstance(blk[k], str) or not (TEXTURE_DIR / f"{blk[k]}.png").is_file()):
                c.err(f"{w}: {k} '{blk[k]}' is not a texture in client/assets/textures (tools/gen_textures.py)")
        for k in colors:
            if k in blk and (not isinstance(blk[k], str) or not COLOR_RE.match(blk[k])):
                c.err(f"{w}: {k} must be #rrggbb")
        for k, lo, hi in numbers:
            if k in blk and (not is_number(blk[k]) or not lo <= blk[k] <= hi):
                c.err(f"{w}: {k} must be {lo}..{hi}")


def validate_zone_water(c, z: dict) -> None:
    """A zone's theme.water (Phase 11, client only): level, colour, opacity and sea sides."""
    w = (z.get("theme") or {}).get("water")
    if w is None:
        return
    where = f"zone '{z.get('id')}': theme.water"
    if z.get("kind") != "outdoor":
        c.err(f"{where}: water is drawn only in outdoor zones (this one is '{z.get('kind')}')")
        return
    if not isinstance(w, dict):
        c.err(f"{where} must be an object")
        return
    for k in w:
        if k not in ("level", "color", "opacity", "sea"):
            c.err(f"{where}: unknown key '{k}'")
    if not is_number(w.get("level")) or not -50.0 <= w["level"] <= 50.0:
        c.err(f"{where}: level must be a number -50..50")
    if "color" in w and (not isinstance(w["color"], str) or not COLOR_RE.match(w["color"])):
        c.err(f"{where}: color must be #rrggbb")
    if "opacity" in w and (not is_number(w["opacity"]) or not 0.0 <= w["opacity"] <= 1.0):
        c.err(f"{where}: opacity must be 0..1")
    sea = w.get("sea", [])
    if not isinstance(sea, list) or any(s not in WATER_SIDES for s in sea) or len(set(sea)) != len(sea):
        c.err(f"{where}: sea must be a list of distinct sides from {', '.join(WATER_SIDES)}")
    elif sea:
        # A sea side must not hold a zone line: the ground there sinks under the water.
        b = z.get("bounds") or {}
        for line in z.get("zone_lines", []):
            x, zz = line.get("x"), line.get("z")
            if not (is_number(x) and is_number(zz) and all(is_number(b.get(k)) for k in ("min_x", "max_x", "min_z", "max_z"))):
                continue
            near = {"-x": x - b["min_x"], "+x": b["max_x"] - x, "-z": zz - b["min_z"], "+z": b["max_z"] - zz}
            for side in sea:  # every sea side, so a line in a corner is caught too
                if near[side] < 20.0:
                    c.err(f"{where}: zone line to '{line.get('to')}' sits on sea side {side}")


def validate_world_map(c, zones: list[dict]) -> None:
    """Phase 12: every city and outdoor zone has its own cell on the drawn world map (map: {x, y})."""
    seen: dict[tuple, str] = {}
    for z in zones:
        if z.get("kind") not in ("outdoor", "hub"):
            continue
        m = z.get("map")
        where = f"zone '{z.get('id')}': map"
        if not isinstance(m, dict) or set(m) != {"x", "y"} or not all(isinstance(m[k], int) and not isinstance(m[k], bool) and -50 <= m[k] <= 50 for k in ("x", "y")):
            c.err(f"{where} must be {{\"x\": int, \"y\": int}} within -50..50 (tools/gen_world.py MAP_CELLS)")
            continue
        cell = (m["x"], m["y"])
        if cell in seen:
            c.err(f"{where} shares map cell {cell} with '{seen[cell]}'")
        seen[cell] = z.get("id")


def validate_environments(c, content_dir: Path, zones: list[dict]) -> None:
    """content/environments.json: every zone's biome has an entry, and every model it names exists."""
    path = content_dir / "environments.json"
    if not path.is_file():
        c.err("environments.json is missing")
        return
    doc = load(path, c)
    biomes = doc.get("biomes", {})
    if not isinstance(biomes, dict):
        c.err("environments.json: 'biomes' must be an object")
        return
    for z in zones:
        b = (z.get("theme") or {}).get("biome")
        if b and b not in biomes:
            c.err(f"zone '{z.get('id')}': biome '{b}' has no entry in environments.json")
        validate_zone_water(c, z)
    validate_world_map(c, zones)
    default = doc.get("default", {})
    if not isinstance(default, dict):
        c.err("environments.json: 'default' must be an object")
        default = {}
    for bid, b in [("default", default)] + list(biomes.items()):
        w = "environments.json default" if bid == "default" else f"environments.json biome '{bid}'"
        if not isinstance(b, dict):
            c.err(f"{w}: must be an object")
            continue
        for key in ("sun", "horizon", "ambient_color"):
            if key in b and (not isinstance(b[key], str) or not COLOR_RE.match(b[key])):
                c.err(f"{w}: {key} must be #rrggbb")
        validate_surfaces(c, w, b)
        validate_architecture(c, w, b)
        for key, lo, hi in (("sun_energy", 0.0, 4.0), ("ambient", 0.0, 4.0), ("fog_density", 0.0, 0.2), ("sun_pitch", 5.0, 90.0)):
            v = b.get(key)
            if v is not None and (not isinstance(v, (int, float)) or isinstance(v, bool) or not lo <= v <= hi):
                c.err(f"{w}: {key} must be {lo}..{hi}")
        for kind in ("scatter", "decor"):
            entries = b.get(kind, [])
            if not isinstance(entries, list):
                c.err(f"{w}: '{kind}' must be a list")
                continue
            for i, e in enumerate(entries):
                m = e.get("model") if isinstance(e, dict) else None
                if not isinstance(m, str) or not (ENV_DIR / f"{m}.glb").is_file():
                    c.err(f"{w}.{kind}[{i}]: model '{m}' is not a file in client/assets/env")
                if kind == "decor" and isinstance(e, dict):
                    sc = e.get("scale", 1.0)
                    if not isinstance(sc, (int, float)) or isinstance(sc, bool) or not 0 < sc <= 20:
                        c.err(f"{w}.decor[{i}]: scale must be a number above 0 and at most 20")
                if kind == "scatter" and isinstance(e, dict):
                    d = e.get("density")
                    if not isinstance(d, (int, float)) or not 0 < d <= 10:
                        c.err(f"{w}.scatter[{i}]: density must be above 0 and at most 10 per 100 m2")
                    sc = e.get("scale")
                    if not (isinstance(sc, list) and len(sc) == 2 and all(isinstance(x, (int, float)) for x in sc) and 0 < sc[0] <= sc[1]):
                        c.err(f"{w}.scatter[{i}]: scale must be [min, max]")
                    if "tint" in e and (not isinstance(e["tint"], str) or not COLOR_RE.match(e["tint"])):
                        c.err(f"{w}.scatter[{i}]: tint must be #rrggbb")


FX_KINDS = ("cast", "projectile", "burst", "rise", "nova", "column", "beam", "marker", "aura", "strike", "cloud", "area")
FX_TRAILS = ("swing", "crit")
# How a spell may travel to its target (Phase 22): an override's "projectile" names one of these, or "" for nothing.
FX_DELIVERY = ("projectile", "beam", "strike")
FX_EVENTS = ("spell_hit", "ability_hit", "dot_tick", "debuff", "resist", "heal", "hot_tick", "buff", "mana_restore", "lifetap",
             "drain_tick", "mez", "root", "snare", "slow", "fear", "charm", "stun", "resurrect", "teleport", "summon", "illusion",
             "song_pulse", "dispel", "level_up")
FX_STATES = ("stunned", "mezzed", "fleeing", "rooted", "charmed")
FX_SCREEN = ("low_health", "stunned", "mezzed", "rooted", "fleeing", "level_up")
SCHOOLS = ("none", "magic", "fire", "cold", "poison", "disease")
# Phase 23: the kinds that draw a sprite and the ones whose particles pass through a colour ramp.
FX_SPRITE_KINDS = ("cast", "projectile", "burst", "rise", "column", "strike", "cloud", "area")
FX_RAMP_KINDS = ("cast", "projectile", "burst", "rise", "cloud")
FX_SPRITES = ROOT / "client" / "data" / "fx_sprites.json"


def fx_sprite_names(c) -> set[str]:
    """The sprites tools/gen_fx.py drew (client/data/fx_sprites.json), each with its file on disk."""
    if not FX_SPRITES.is_file():
        c.err("client/data/fx_sprites.json is missing (run tools/gen_fx.py)")
        return set()
    try:
        doc = json.loads(FX_SPRITES.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        c.err(f"client/data/fx_sprites.json: {e}")
        return set()
    names = set()
    for name, sp in doc.items() if isinstance(doc, dict) else ():
        if name.startswith("_"):
            continue
        f = sp.get("file", "") if isinstance(sp, dict) else ""
        if not (isinstance(f, str) and f.startswith("res://") and (CLIENT / f[len("res://"):]).is_file()):
            c.err(f"client/data/fx_sprites.json {name}: file '{f}' is missing")
            continue
        names.add(name)
    return names


def validate_effects(c, content_dir: Path, spells: list[dict], abilities: list[dict]) -> None:
    """content/effects.json: kinds, colours and that every reference names an effect, event, state or spell."""
    path = content_dir / "effects.json"
    if not path.is_file():
        c.err("effects.json is missing")
        return
    doc = load(path, c)
    effects = doc.get("effects", {})
    if not isinstance(effects, dict) or not effects:
        c.err("effects.json: 'effects' must be a non-empty object")
        return

    def obj(key: str) -> dict:
        v = doc.get(key)
        if v is None:
            return {}
        if not isinstance(v, dict):
            c.err(f"effects.json {key}: must be an object")
            return {}
        return v

    def color_ok(v, w: str, school_ok: bool) -> None:
        if not (isinstance(v, str) and (COLOR_RE.match(v) or (school_ok and v == "school"))):
            c.err(f"{w}: colour must be #rrggbb" + (" or 'school'" if school_ok else ""))

    def ref(v, w: str, kinds: tuple = ()) -> None:
        if not isinstance(v, str) or v not in effects:
            c.err(f"{w}: '{v}' is not an effect in effects.json")
        elif kinds and isinstance(effects[v], dict) and effects[v].get("kind") not in kinds:
            c.err(f"{w}: '{v}' is a {effects[v].get('kind')} effect; this needs {' or '.join(kinds)}")

    sc = obj("school_colors")
    for k in SCHOOLS:
        if k not in sc:
            c.err(f"effects.json school_colors: missing '{k}'")
        else:
            color_ok(sc[k], f"effects.json school_colors.{k}", False)
    sprite_names = fx_sprite_names(c)

    def ramp_ok(v, w: str, school_ok: bool) -> None:
        if school_ok and v == "school":
            return
        if not isinstance(v, list) or not 2 <= len(v) <= 8:
            c.err(f"{w}: a ramp must be a list of 2..8 colours" + (" or 'school'" if school_ok else ""))
            return
        for i, col in enumerate(v):
            color_ok(col, f"{w}[{i}]", False)

    for k, v in obj("school_sprites").items():
        if k not in SCHOOLS:
            c.err(f"effects.json school_sprites: unknown school '{k}'")
        if not isinstance(v, str) or v not in sprite_names:
            c.err(f"effects.json school_sprites.{k}: '{v}' is not a sprite in client/data/fx_sprites.json")
    for k, v in obj("school_ramps").items():
        if k not in SCHOOLS:
            c.err(f"effects.json school_ramps: unknown school '{k}'")
        ramp_ok(v, f"effects.json school_ramps.{k}", False)
    for eid, e in effects.items():
        w = f"effects.json effect '{eid}'"
        if not isinstance(e, dict):
            c.err(f"{w}: must be an object")
            continue
        if e.get("kind") not in FX_KINDS:
            c.err(f"{w}: kind must be one of {', '.join(FX_KINDS)}")
        color_ok(e.get("color"), w, True)
        for key, lo, hi in (("size", 0.01, 20.0), ("duration", 0.05, 30.0), ("speed", 1.0, 200.0), ("count", 1, 400)):
            if key not in e:
                continue  # omitted: the client's default
            v = e[key]  # an explicit null is an error: sync keeps it and the client cannot read it
            if not isinstance(v, (int, float)) or isinstance(v, bool) or not lo <= v <= hi:
                c.err(f"{w}: {key} must be {lo}..{hi}")
        if "impact" in e:
            ref(e["impact"], f"{w}.impact")
        # Phase 22 options, each only on the kinds that read it.
        for key, kinds in (("from", ("projectile",)), ("jagged", ("strike",)), ("swarm", ("cloud",)), ("colors", ("burst", "rise"))):
            if key in e and e.get("kind") not in kinds:
                c.err(f"{w}: '{key}' only applies to {' or '.join(kinds)} effects")
        if "from" in e and e["from"] != "sky":
            c.err(f"{w}: from must be 'sky' (or omitted, for the caster)")
        for key in ("jagged", "swarm"):
            if key in e and not isinstance(e[key], bool):
                c.err(f"{w}: {key} must be true or false")
        if "colors" in e:
            cols = e["colors"]
            if not isinstance(cols, list) or not 2 <= len(cols) <= 8:
                c.err(f"{w}: colors must be a list of 2..8 colours")
            else:
                for i, col in enumerate(cols):
                    color_ok(col, f"{w}.colors[{i}]", False)
        # Phase 23: a sprite to draw with, and a ramp of colours to pass through.
        for key, kinds in (("sprite", FX_SPRITE_KINDS), ("ramp", FX_RAMP_KINDS)):
            if key in e and e.get("kind") not in kinds:
                c.err(f"{w}: '{key}' only applies to {', '.join(kinds)} effects")
        if "sprite" in e and not (isinstance(e["sprite"], str) and (e["sprite"] == "school" or e["sprite"] in sprite_names)):
            c.err(f"{w}: sprite '{e['sprite']}' is not 'school' or a sprite in client/data/fx_sprites.json")
        if "ramp" in e:
            ramp_ok(e["ramp"], f"{w}.ramp", True)
        shards = e.get("count")
        if e.get("kind") == "projectile" and isinstance(shards, (int, float)) and not isinstance(shards, bool) and shards > 8:
            c.err(f"{w}: a projectile flies at most 8 shards")
    for ev, eid in obj("events").items():
        if ev not in FX_EVENTS:
            c.err(f"effects.json events: unknown event '{ev}' (known: {', '.join(FX_EVENTS)})")
        ref(eid, f"effects.json events.{ev}")
    for st, eid in obj("states").items():
        if st not in FX_STATES:
            c.err(f"effects.json states: unknown state '{st}' (known: {', '.join(FX_STATES)})")
        ref(eid, f"effects.json states.{st}", ("marker", "aura"))
    ref(doc.get("projectile"), "effects.json projectile", ("projectile",))
    types = {a.get("type") for a in spells + abilities if isinstance(a, dict)}
    ptypes = doc.get("projectile_types", [])
    if not isinstance(ptypes, list):
        c.err("effects.json projectile_types: must be a list")
        ptypes = []
    for t in ptypes:
        if not isinstance(t, str):
            c.err(f"effects.json projectile_types: '{t}' must be a spell type name")
        elif t not in types:
            c.err(f"effects.json projectile_types: no spell or ability has type '{t}'")
    names = {a.get("name") for a in spells + abilities if isinstance(a, dict)}
    # Only string groups (a malformed one is reported elsewhere and must not stop this check).
    lines = {a["stack_group"] for a in spells + abilities if isinstance(a, dict) and isinstance(a.get("stack_group"), str)}

    def override(o, w: str) -> None:
        if not isinstance(o, dict) or not o:
            c.err(f"{w}: must name at least one of cast, projectile, impact")
            return
        for k, v in o.items():
            if k not in ("cast", "projectile", "impact"):
                c.err(f"{w}: unknown key '{k}'")
            elif k == "projectile" and v == "":
                continue  # travels as nothing: the impact plays on the target
            ref(v, f"{w}.{k}", {"cast": ("cast",), "projectile": FX_DELIVERY}.get(k, ()))

    for name, o in obj("spells").items():
        if name not in names:
            c.err(f"effects.json spells: '{name}' is not a spell or ability name")
        override(o, f"effects.json spells.{name}")
    for line, o in obj("lines").items():
        if line not in lines:
            c.err(f"effects.json lines: '{line}' is not the stack_group of any spell or ability")
        override(o, f"effects.json lines.{line}")
    if "area" in doc:
        ref(doc["area"], "effects.json area", ("area",))
    for k, v in obj("trails").items():
        w = f"effects.json trails.{k}"
        if k not in FX_TRAILS:
            c.err(f"effects.json trails: unknown trail '{k}' (known: {', '.join(FX_TRAILS)})")
        if not isinstance(v, dict):
            c.err(f"{w}: must be an object")
            continue
        color_ok(v.get("color"), w, False)
        for key, lo, hi in (("duration", 0.05, 3.0), ("length", 0.02, 1.0)):
            if key in v and (not isinstance(v[key], (int, float)) or isinstance(v[key], bool) or not lo <= v[key] <= hi):
                c.err(f"{w}.{key}: must be {lo}..{hi}")
    for k, v in obj("screen").items():
        if k not in FX_SCREEN:
            c.err(f"effects.json screen: unknown cue '{k}'")
        if not isinstance(v, dict):
            c.err(f"effects.json screen.{k}: must be an object")
            continue
        color_ok(v.get("color"), f"effects.json screen.{k}", False)
        # (low, high, whether low itself is allowed): a fraction of health or opacity above 0, seconds from 0.05
        for key, lo, hi, lo_ok in (("threshold", 0.0, 1.0, False), ("strength", 0.0, 1.0, False), ("duration", 0.05, 30.0, True)):
            if key not in v:
                continue  # omitted: the client's default
            x = v[key]  # an explicit null is an error (sync keeps it)
            if not isinstance(x, (int, float)) or isinstance(x, bool) or not ((lo <= x) if lo_ok else (lo < x)) or x > hi:
                c.err(f"effects.json screen.{k}.{key}: must be a number from {lo} ({'inclusive' if lo_ok else 'exclusive'}) to {hi}")
    # Combat events name the ability, so a spell and an ability may not share a name (the client
    # could not tell their projectile, school or icon apart).
    spell_names = {a.get("name") for a in spells if isinstance(a, dict)}
    for a in abilities:
        if isinstance(a, dict) and a.get("name") in spell_names:
            c.err(f"ability '{a.get('id')}': its name '{a.get('name')}' is also a spell's (effects and icons go by name)")


AUDIO_BUSES = ("Music", "Ambient", "SFX", "UI")
CLIENT = ROOT / "client"


def validate_audio(c, content_dir: Path, zones: list[dict]) -> None:
    """content/audio.json: every event's files exist, buses are known, and every reference names an event."""
    path = content_dir / "audio.json"
    if not path.is_file():
        c.err("audio.json is missing")
        return
    doc = load(path, c)
    events = doc.get("events", {})
    if not isinstance(events, dict) or not events:
        c.err("audio.json: 'events' must be a non-empty object")
        return
    for name, e in events.items():
        w = f"audio.json event '{name}'"
        if not isinstance(e, dict):
            c.err(f"{w}: must be an object")
            continue
        files = e.get("files", [e.get("file")] if "file" in e else [])
        if not isinstance(files, list) or not files:
            c.err(f"{w}: needs 'file' or a non-empty 'files' list")
            files = []
        for f in files:
            if not isinstance(f, str) or not f.startswith("res://") or not (CLIENT / f[len("res://"):]).is_file():
                c.err(f"{w}: file '{f}' is not a file in the client")
        if e.get("bus") not in AUDIO_BUSES:
            c.err(f"{w}: bus must be one of {', '.join(AUDIO_BUSES)}")
        v = e.get("volume_db", 0.0)
        if not isinstance(v, (int, float)) or not -60 <= v <= 12:
            c.err(f"{w}: volume_db must be -60..12")
        p = e.get("pitch", 1.0)
        if not isinstance(p, (int, float)) or not 0.25 <= p <= 4:
            c.err(f"{w}: pitch must be 0.25..4")
        if "loop" in e and not isinstance(e["loop"], bool):
            c.err(f"{w}: loop must be true or false")

    def ref(v, w: str, looping: bool, choices: bool = False) -> None:
        """One event name, or (where the client picks one per zone, `choices`) a non-empty list of them."""
        if isinstance(v, list):
            if not choices:
                c.err(f"{w}: must be one event name, not a list")
                return
            if not v:
                c.err(f"{w}: an empty list names no event")
                return
        for one in (v if isinstance(v, list) else [v]):
            if not isinstance(one, str) or one not in events:
                c.err(f"{w}: '{one}' is not an event in audio.json")
            elif isinstance(events[one], dict) and (events[one].get("loop") is True) != looping:
                # (a malformed event was reported above) Music and ambience loop; one-shots (footsteps, spell
                # sounds) must not, or a pooled player would repeat them until reused.
                c.err(f"{w}: '{one}' must loop" if looping else f"{w}: '{one}' must not loop")

    def obj(v, w: str) -> dict:
        if v is None:
            return {}
        if not isinstance(v, dict):
            c.err(f"audio.json {w}: must be an object")
            return {}
        return v

    zone_ids = {z.get("id") for z in zones}
    biomes = {(z.get("theme") or {}).get("biome") for z in zones} - {None}
    for key in ("music", "ambience"):
        sec = obj(doc.get(key), key)
        ref(sec.get("default"), f"audio.json {key}.default", True, True)
        bsec = obj(sec.get("biomes"), f"{key}.biomes")
        for b, v in bsec.items():
            ref(v, f"audio.json {key}.biomes.{b}", True, True)
        for zid, v in obj(sec.get("zones"), f"{key}.zones").items():
            if zid not in zone_ids:
                c.err(f"audio.json {key}.zones: unknown zone '{zid}'")
            ref(v, f"audio.json {key}.zones.{zid}", True, True)
        missing = biomes - set(bsec.keys())
        if missing:
            c.err(f"audio.json {key}.biomes: no entry for {', '.join(sorted(missing))}")
    for key in ("boss_music", "raid_boss_music"):
        ref(doc.get(key), f"audio.json {key}", True)
    cm = obj(doc.get("combat_music"), "combat_music")
    ref(cm.get("event"), "audio.json combat_music.event", True)
    fs = obj(doc.get("footsteps"), "footsteps")
    surfaces = obj(fs.get("surfaces"), "footsteps.surfaces")
    for sname, v in surfaces.items():
        ref(v, f"audio.json footsteps.surfaces.{sname}", False)
    for b, sname in obj(fs.get("biomes"), "footsteps.biomes").items():
        if not isinstance(sname, str) or sname not in surfaces:
            c.err(f"audio.json footsteps.biomes.{b}: unknown surface '{sname}'")
    if not isinstance(fs.get("default"), str) or fs.get("default") not in surfaces:
        c.err("audio.json footsteps.default: unknown surface")
    schools = obj(doc.get("schools"), "schools")
    for school in SCHOOLS:
        sc = schools.get(school)
        if not isinstance(sc, dict):
            c.err(f"audio.json schools: missing '{school}'")
            continue
        ref(sc.get("cast"), f"audio.json schools.{school}.cast", False)
        ref(sc.get("impact"), f"audio.json schools.{school}.impact", False)
        if "pitch" in sc and (not isinstance(sc["pitch"], (int, float)) or isinstance(sc["pitch"], bool) or not 0.25 <= sc["pitch"] <= 4.0):
            c.err(f"audio.json schools.{school}.pitch: must be 0.25..4")
    # Phase 23: signature impact sounds by effect (content/effects.json).
    fx_doc = load(content_dir / "effects.json", c) if (content_dir / "effects.json").is_file() else {}
    fx_ids = set(fx_doc.get("effects", {})) if isinstance(fx_doc, dict) and isinstance(fx_doc.get("effects"), dict) else set()
    for fx_id, v in obj(doc.get("effects"), "effects").items():
        if fx_id not in fx_ids:
            c.err(f"audio.json effects: '{fx_id}' is not an effect in effects.json")
        ref(v, f"audio.json effects.{fx_id}", False)
    # Phase 28: the login theme, and creature voices by mob model or body.
    if "login_music" in doc:
        ref(doc.get("login_music"), "audio.json login_music", True)
    voices = obj(doc.get("voices"), "voices")
    if voices:
        families = obj(voices.get("families"), "voices.families")
        for fam, fdef in families.items():
            fdef = obj(fdef, f"voices.families.{fam}")
            if "aggro" not in fdef:
                c.err(f"audio.json voices.families.{fam}: needs an 'aggro' event")
            for what, v in fdef.items():
                if what not in ("aggro", "death"):
                    c.err(f"audio.json voices.families.{fam}: unknown key '{what}' (aggro, death)")
                    continue
                ref(v, f"audio.json voices.families.{fam}.{what}", False)

        def family(v, w: str) -> None:
            if not isinstance(v, str) or (v != "" and v not in families):
                c.err(f"audio.json {w}: '{v}' is not a voice family (or \"\" for none)")

        # Mobs and summoned pets (content/pets.json) both speak, by their model or body.
        bodies, models = set(), set()
        for f, key in (("mobs.json", "mobs"), ("pets.json", "pets")):
            d = load(content_dir / f, c) if (content_dir / f).is_file() else {}
            for m in d.get(key, []) if isinstance(d, dict) and isinstance(d.get(key), list) else []:
                if not isinstance(m, dict):
                    continue
                for k, into in (("body", bodies), ("model", models)):
                    v = m.get(k)
                    if isinstance(v, str):
                        into.add(v)
                    elif v is not None:
                        c.err(f"{f} {m.get('id', '?')}: '{k}' must be a string (audio.json voices)")
        vb = obj(voices.get("bodies"), "voices.bodies")
        for b, v in vb.items():
            family(v, f"voices.bodies.{b}")
        missing = bodies - set(vb)
        if missing:
            c.err(f"audio.json voices.bodies: no entry for {', '.join(sorted(missing))}")
        for model, v in obj(voices.get("models"), "voices.models").items():
            if model not in models:
                c.err(f"audio.json voices.models: no mob or pet is drawn by '{model}'")
            family(v, f"voices.models.{model}")
        for key, lo, hi in (("death_pitch", 0.25, 4.0), ("engage_seconds", 1.0, 600.0), ("max_distance", 5.0, 500.0)):
            v = voices.get(key)
            if not isinstance(v, (int, float)) or isinstance(v, bool) or not lo <= v <= hi:
                c.err(f"audio.json voices.{key}: must be {lo:g}..{hi:g}")


DAYLIGHT_TINTS = ("sky", "horizon", "fog", "clouds", "sun")
DAYLIGHT_LEVELS = {"sun_energy": (0.0, 4.0), "ambient": (0.0, 4.0), "stars": (0.0, 1.0), "lamps": (0.0, 8.0), "fires": (0.0, 1.0)}
WEATHER_LEVELS = {"cover": (0.0, 1.0), "fog": (0.1, 20.0), "light": (0.0, 2.0), "ambient": (0.0, 2.0), "sky": (0.0, 2.0)}
PRECIP_NUMBERS = {"count": (1, 6000), "speed": (0.1, 60.0), "alpha": (0.0, 1.0), "spread": (0.0, 180.0), "area": (1.0, 100.0),
                  "height": (1.0, 60.0)}


def validate_sky(c, content_dir: Path, rules: dict) -> None:
    """Phase 24: environments.json "daylight" (the sky through the day) and "weather" (how each kind the
    server rolls looks and sounds), against rules.json world and audio.json."""
    env = load(content_dir / "environments.json", c) if (content_dir / "environments.json").is_file() else {}
    audio = load(content_dir / "audio.json", c) if (content_dir / "audio.json").is_file() else {}
    events = audio.get("events", {}) if isinstance(audio, dict) and isinstance(audio.get("events"), dict) else {}
    world = rules.get("world") if isinstance(rules, dict) and isinstance(rules.get("world"), dict) else {}

    def num(v, w: str, lo: float, hi: float) -> None:
        if not isinstance(v, (int, float)) or isinstance(v, bool) or not lo <= v <= hi:
            c.err(f"{w} must be a number {lo}..{hi}")

    def event(v, w: str, looping: bool) -> None:
        if not isinstance(v, str) or v not in events:
            c.err(f"{w}: '{v}' is not an event in audio.json")
        elif isinstance(events[v], dict) and (events[v].get("loop") is True) != looping:
            c.err(f"{w}: '{v}' must loop" if looping else f"{w}: '{v}' must not loop")

    dl = env.get("daylight") if isinstance(env, dict) else None
    if not isinstance(dl, dict):
        c.err("environments.json: 'daylight' must be an object")
        dl = {}
    for key, rule in (("sunrise", "dawn_hour"), ("sunset", "dusk_hour")):
        num(dl.get(key), f"environments.json daylight.{key}", 0, 24)
        if world and dl.get(key) != world.get(rule):
            c.err(f"environments.json daylight.{key} ({dl.get(key)}) must match rules.json world.{rule} ({world.get(rule)})")
    num(dl.get("moon_pitch"), "environments.json daylight.moon_pitch", 5.0, 90.0)
    keys = dl.get("keys")
    if not isinstance(keys, list) or len(keys) < 2:
        c.err("environments.json daylight.keys must list at least two hours")
        keys = []
    hours = []
    for i, k in enumerate(keys):
        w = f"environments.json daylight.keys[{i}]"
        if not isinstance(k, dict):
            c.err(f"{w} must be an object")
            continue
        num(k.get("hour"), f"{w}.hour", 0.0, 23.999)
        if isinstance(k.get("hour"), (int, float)):
            hours.append(k["hour"])
        for t in DAYLIGHT_TINTS:
            if not isinstance(k.get(t), str) or not COLOR_RE.match(k[t]):
                c.err(f"{w}.{t} must be #rrggbb")
        for lv, (lo, hi) in DAYLIGHT_LEVELS.items():
            num(k.get(lv), f"{w}.{lv}", lo, hi)
    if hours != sorted(set(hours)):
        c.err("environments.json daylight.keys: hours must rise, each once")

    looks = env.get("weather") if isinstance(env, dict) else None
    if not isinstance(looks, dict):
        c.err("environments.json: 'weather' must be an object")
        looks = {}
    kinds = [k for k in world.get("weather_kinds", []) if isinstance(k, str)] if isinstance(world.get("weather_kinds"), list) else []
    for k in kinds:
        if k not in looks:
            c.err(f"environments.json weather: no look for '{k}' (rules.json world.weather_kinds)")
    sprites = fx_sprite_names(c)
    for kind, look in looks.items():
        if kind.startswith("_") and kind not in kinds:  # a _comment, unless the rules name it a weather kind
            continue
        w = f"environments.json weather.{kind}"
        if kinds and kind not in kinds:
            c.err(f"{w}: not a weather kind in rules.json world.weather_kinds")
        if not isinstance(look, dict):
            c.err(f"{w} must be an object")
            continue
        for lv, (lo, hi) in WEATHER_LEVELS.items():
            if lv in look:
                num(look[lv], f"{w}.{lv}", lo, hi)
        for t in ("fog_color", "clouds"):
            if t in look and (not isinstance(look[t], str) or not COLOR_RE.match(look[t])):
                c.err(f"{w}.{t} must be #rrggbb")
        if "sound" in look:
            event(look["sound"], f"{w}.sound", True)
        if "flashes" in look:
            f = look["flashes"]
            if not (isinstance(f, list) and len(f) == 2 and all(isinstance(x, (int, float)) and not isinstance(x, bool) for x in f)
                    and 1.0 <= f[0] <= f[1] <= 300.0):
                c.err(f"{w}.flashes must be [min, max] seconds, 1 <= min <= max <= 300")
            event(look.get("thunder"), f"{w}.thunder", False)
        pr = look.get("precip")
        if pr is None:
            continue
        if not isinstance(pr, dict):
            c.err(f"{w}.precip must be an object")
            continue
        if not isinstance(pr.get("sprite"), str) or pr["sprite"] not in sprites:
            c.err(f"{w}.precip.sprite: '{pr.get('sprite')}' is not a sprite in client/data/fx_sprites.json")
        for key, (lo, hi) in PRECIP_NUMBERS.items():
            num(pr.get(key), f"{w}.precip.{key}", lo, hi)
        for key, n, lo, hi in (("size", 2, 0.005, 5.0), ("wind", 2, -40.0, 40.0)):
            v = pr.get(key)
            if not (isinstance(v, list) and len(v) == n and all(isinstance(x, (int, float)) and not isinstance(x, bool) and lo <= x <= hi for x in v)):
                c.err(f"{w}.precip.{key} must be [x, y] numbers {lo}..{hi}")
        if not isinstance(pr.get("color"), str) or not COLOR_RE.match(pr["color"]):
            c.err(f"{w}.precip.color must be #rrggbb")
        if "spin" in pr and not isinstance(pr["spin"], bool):
            c.err(f"{w}.precip.spin must be true or false")

    night = audio.get("ambience_night") if isinstance(audio, dict) else None
    if night is not None:
        if not isinstance(night, dict):
            c.err("audio.json ambience_night must be an object")
        else:
            # By zone first, then by biome; "" keeps the daytime ambience.
            for part in ("zones", "biomes"):
                m = night.get(part, {})
                if not isinstance(m, dict):
                    c.err(f"audio.json ambience_night.{part} must be an object of {part[:-1]} -> event")
                    continue
                for key, v in m.items():
                    if v != "":
                        event(v, f"audio.json ambience_night.{part}.{key}", True)
            if night.get("default", "") != "":
                event(night.get("default"), "audio.json ambience_night.default", True)


def build_table_rows(text: str) -> list[list[str]]:
    """The rows of ASSETS.md's "In the build" table as lists of cells (asset, path, author, source,
    licence), whatever the padding around the pipes; the header and separator rows are skipped.
    Raises ValueError for a row without five cells. The Credits screen and the validator both use it."""
    start = text.find("## In the build")
    if start < 0:
        raise ValueError("ASSETS.md has no '## In the build' section")
    end = text.find("\n## ", start + 5)
    rows = []
    for line in text[start:end if end >= 0 else len(text)].splitlines():
        line = line.strip()
        if not line.startswith("|"):
            continue
        cells = [x.strip() for x in line.strip("|").split("|")]
        if all(re.fullmatch(r":?-+:?", x) for x in cells):
            continue  # the separator row
        if cells and cells[0] == "Asset":
            continue  # the header row
        if len(cells) != 5:
            raise ValueError(f"ASSETS.md: a row of the build table needs five cells: {line[:80]}")
        rows.append(cells)
    return rows


# Licence texts the Credits screen shows and LICENSES/README.md documents: always shipped (the engine
# and its font), or needed when the build table names that licence.
ALWAYS_LICENSES = ("Godot-LICENSE.txt", "Godot-COPYRIGHT.txt", "OFL-1.1-OpenSans.txt")
TABLE_LICENSES = (("CC BY 4.0", "CC-BY-4.0.txt"), ("CC0 1.0", "CC0-1.0.txt"))


def validate_assets_listed(c) -> None:
    """Every asset folder the client ships is named in ASSETS.md's build table (the Credits screen is
    built from it), and LICENSES/ holds the licences the table names."""
    text = (ROOT / "ASSETS.md").read_text(encoding="utf-8")
    try:
        rows = build_table_rows(text)
    except ValueError as e:
        c.err(str(e))
        return
    # Each folder must be named in a row's path cell (a mention in a note does not reach Credits).
    paths = " ".join(r[1] for r in rows)
    licences = " ".join(r[4] for r in rows)
    assets = ROOT / "client" / "assets"
    folders = [p for p in assets.iterdir() if p.is_dir()]
    for top in folders:
        subs = [p for p in top.iterdir() if p.is_dir()] or [top]
        for d in subs:
            rel = "client/" + d.relative_to(ROOT / "client").as_posix() + "/"
            if rel not in paths and ("client/" + top.relative_to(ROOT / "client").as_posix() + "/") not in paths:
                c.err(f"ASSETS.md: {rel} ships in the client but has no row in the build table")
    for f in ALWAYS_LICENSES:
        if not (ROOT / "LICENSES" / f).is_file():
            c.err(f"LICENSES/{f} is missing (the Credits screen shows it)")
    for lic, f in TABLE_LICENSES:
        if lic in licences and not (ROOT / "LICENSES" / f).is_file():
            c.err(f"LICENSES/{f} is missing (ASSETS.md lists assets under {lic})")

