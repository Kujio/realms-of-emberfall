extends Node3D
## Phase 44: what lies by the wild camps' fires, brought home from their day errands (CampStock from the server).
## Each camp's piles: a pile to each kind of find, `count` copies of its stock visual standing side by side along the
## pile's X (a woodpile grows into a longer one), on the ground, +Z toward the fire. The server says where each pile
## stands; a camp's piles are built again whenever they change (seldom: a find set down, or one gone).

const ZoneData := preload("res://scripts/world/zone_data.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const PropVariants := preload("res://scripts/world/prop_variants.gd")

## Metres between copies at the visual's scale 1 (tools/gen_models.py keeps each within STOCK_HALF_X = 0.34 of its
## middle, so neighbours touch but do not overlap).
const SPACING: float = 0.68
## Copies drawn of one pile at most (CampPile.count is a byte; social.json camp.stock_pile_max is 1..5).
const MAX_COPIES: int = 5
## Drawn out to this far (scaled by the graphics setting, as the props are).
const DRAW_DISTANCE: float = 140.0
## A little turn on every other copy, so a pile does not look stamped out.
const JITTER: float = 0.06

var zone: ZoneData = null
var _camps: Dictionary = {}  # camp id (int) -> Node3D holding its piles


## A CampStock message: replaces what lies by that camp's fire (no piles = bare ground).
func apply(msg: Dictionary) -> void:
	var camp: int = int(msg.get("camp", -1))
	if _camps.has(camp):
		var old: Node3D = _camps[camp] as Node3D
		remove_child(old)
		old.queue_free()
		_camps.erase(camp)
	var piles: Array = msg.get("piles", []) as Array
	if piles.is_empty():
		return
	var root: Node3D = Node3D.new()
	root.name = "Camp_%d" % camp
	add_child(root)
	_camps[camp] = root
	for p: Variant in piles:
		if p is Dictionary:
			_add_pile(root, p as Dictionary)


## How many copies stand by camp `camp`'s fire of `visual_id` ("" = of anything): for the tests and the lineup.
func copies(camp: int, visual_id: String = "") -> int:
	if not _camps.has(camp):
		return 0
	var n: int = 0
	for c: Node in (_camps[camp] as Node3D).get_children():
		if visual_id == "" or str(c.get_meta("visual", "")) == visual_id:
			n += 1
	return n


## The copies standing by camp `camp`'s fire (Node3D each, its stock visual in meta "visual").
func copy_nodes(camp: int) -> Array[Node3D]:
	var out: Array[Node3D] = []
	if _camps.has(camp):
		for c: Node in (_camps[camp] as Node3D).get_children():
			out.append(c as Node3D)
	return out


func _add_pile(root: Node3D, p: Dictionary) -> void:
	var visual_id: String = str(p.get("visual", ""))
	var v: Dictionary = VisualLibrary.visual_by_id(visual_id)
	var count: int = clampi(int(p.get("count", 1)), 0, MAX_COPIES)
	var yaw: float = float(p.get("yaw", 0.0))
	if not is_finite(yaw):
		yaw = 0.0
	var scale_k: float = clampf(float(v.get("scale", 1.0)), 0.05, 20.0)
	var across: Vector3 = Basis(Vector3.UP, yaw) * Vector3.RIGHT
	var middle: Vector3 = Vector3(float(p.get("x", 0.0)), 0.0, float(p.get("z", 0.0)))
	var ps: PackedScene = VisualLibrary.load_scene(str(v.get("scene", "")))
	for i: int in range(count):
		var at: Vector3 = middle + across * ((float(i) - float(count - 1) / 2.0) * SPACING * scale_k)
		at.y = Surfaces.ground_height(zone, at.x, at.z) if zone != null else 0.0
		var copy: Node3D = ps.instantiate() as Node3D if ps != null else null
		if copy == null:
			copy = _placeholder()
		copy.name = "Pile_%s_%d" % [visual_id, i]
		copy.set_meta("visual", visual_id)
		copy.position = at
		copy.rotation.y = yaw + (JITTER if i % 2 == 1 else 0.0)
		copy.scale = Vector3.ONE * scale_k
		_fade_far(copy)
		root.add_child(copy)


## A plain box where the visual is missing (its scene failed to load: VisualLibrary warns once).
func _placeholder() -> Node3D:
	var mi: MeshInstance3D = MeshInstance3D.new()
	var box: BoxMesh = BoxMesh.new()
	box.size = Vector3(0.5, 0.4, 0.5)
	mi.mesh = box
	mi.position.y = 0.2
	var holder: Node3D = Node3D.new()
	holder.add_child(mi)
	return holder


func _fade_far(copy: Node3D) -> void:
	var dist: float = DRAW_DISTANCE * PropVariants.distance_scale
	for node: Node in copy.find_children("*", "MeshInstance3D", true, false):
		var mi: MeshInstance3D = node as MeshInstance3D
		mi.visibility_range_end = dist
		mi.visibility_range_end_margin = dist * 0.1
		mi.visibility_range_fade_mode = GeometryInstance3D.VISIBILITY_RANGE_FADE_SELF
