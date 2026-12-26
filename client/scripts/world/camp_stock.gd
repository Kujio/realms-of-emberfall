extends Node3D
## Phase 44: what lies by the wild camps' fires, brought home from their day errands (CampStock from the server).
## Each camp's piles: a pile to each kind of find, `count` copies of its stock visual standing side by side along the
## pile's X (a woodpile grows into a longer one), on the ground, +Z toward the fire. The server says where each pile
## stands; a camp's piles are built again whenever they change (seldom: a find set down, or one gone).
## Phase 48: a fire someone has fed burns high (flames and light over the campfire prop's own low flame); the loads that
## townsfolk set down along their rounds lie there the same way (a camp number of their own, and no fire); and a pile
## one can sit on says how high its top is where someone sits (seat_at).
## Phase 55: while supper cooks over a camp's fire (a cook visual among its piles) the fire is banked low under it
## (CampFire.set_banked) and does not flare up, so the spit or pot is seen.

const ZoneData := preload("res://scripts/world/zone_data.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const PropVariants := preload("res://scripts/world/prop_variants.gd")
const Effects := preload("res://scripts/world/effects.gd")

## Metres between copies at the visual's scale 1 (tools/gen_models.py keeps each within STOCK_HALF_X = 0.34 of its
## middle, so neighbours touch but do not overlap).
const SPACING: float = 0.68
## Copies drawn of one pile at most (CampPile.count is a byte; social.json camp.stock_pile_max is 1..5).
const MAX_COPIES: int = 5
## Drawn out to this far (scaled by the graphics setting, as the props are).
const DRAW_DISTANCE: float = 140.0
## A little turn on every other copy, so a pile does not look stamped out.
const JITTER: float = 0.06
## Phase 48: the high fire: how tall its flames are, how wide at the foot, its light, and how long it takes to flare up
## or die down.
const FIRE_HEIGHT: float = 2.4
const FIRE_RADIUS: float = 0.36
const FIRE_ENERGY: float = 3.2
const FIRE_RANGE: float = 17.0
const FIRE_FADE: float = 1.2
## How far from a seat's middle (at scale 1) someone still sits on it.
const SEAT_REACH: float = 0.3
## Phase 55: how near the campfire prop's middle a camp's fire must be (metres) to be the one it cooks over.
const COOK_REACH: float = 1.5

## The group an entity finds this node in (remote_entity.gd asks seat_at).
const GROUP: String = "camp_stock"

var zone: ZoneData = null
var _camps: Dictionary = {}  # camp id (int) -> Node3D holding its piles
var _fires: Dictionary = {}  # camp id (int) -> Node3D, the high flames over its fire
var _banked: Dictionary = {}  # Phase 55: camp id (int) -> the CampFire banked while it cooks
static var _feet: Dictionary = {}  # visual id -> how far its lowest point is below its origin (at scale 1)


func _init() -> void:
	add_to_group(GROUP)


## A CampStock message: replaces what lies by that camp's fire (no piles = bare ground).
func apply(msg: Dictionary) -> void:
	var camp: int = int(msg.get("camp", -1))
	if _camps.has(camp):
		var old: Node3D = _camps[camp] as Node3D
		remove_child(old)
		old.queue_free()
		_camps.erase(camp)
	var piles: Array = msg.get("piles", []) as Array
	var cooking: bool = false
	for p: Variant in piles:
		if p is Dictionary and str(VisualLibrary.visual_by_id(str((p as Dictionary).get("visual", ""))).get("slot", "")) == "cook":
			cooking = true
	var fire_at: Vector3 = Vector3(float(msg.get("fire_x", 0.0)), 0.0, float(msg.get("fire_z", 0.0)))
	_set_fire(camp, bool(msg.get("fire_high", false)) and not cooking, fire_at)
	_bank(camp, cooking, fire_at)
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


## Phase 48: the loads townsfolk have set down about the city, as they lie there now.
func laid_loads() -> Array[Node3D]:
	var out: Array[Node3D] = []
	for camp: Variant in _camps:
		for c: Node3D in copy_nodes(int(camp)):
			if str(VisualLibrary.visual_by_id(str(c.get_meta("visual", ""))).get("slot", "")) == "carry":
				out.append(c)
	return out


## Phase 48: whether camp `camp`'s fire burns high.
func fire_high(camp: int) -> bool:
	return _fires.has(camp)


## Phase 55: whether camp `camp`'s fire is banked low for supper.
func banked(camp: int) -> bool:
	return _banked.has(camp)


## Phase 55: banks the campfire prop nearest `at` (within COOK_REACH) while camp `camp` cooks over it.
func _bank(camp: int, on: bool, at: Vector3) -> void:
	if _banked.has(camp):
		var was: Node3D = _banked[camp] as Node3D
		if on and is_instance_valid(was):
			return
		_banked.erase(camp)
		if is_instance_valid(was):
			was.call("set_banked", false)
	if not on or not is_inside_tree() or not (is_finite(at.x) and is_finite(at.z)):
		return
	var here: Vector3 = to_global(at)
	var best: Node3D = null
	var best_d: float = COOK_REACH
	for n: Node in get_tree().get_nodes_in_group("camp_fire"):
		var f: Node3D = n as Node3D
		var d: float = Vector2(f.global_position.x - here.x, f.global_position.z - here.z).length()
		if d < best_d:
			best_d = d
			best = f
	if best != null:
		best.call("set_banked", true)
		_banked[camp] = best


## Phase 48: how high above `at` (an entity's own place) the top of what it sits on is: NAN when nothing one can sit on
## is there.
func seat_at(at: Vector3) -> float:
	for root: Variant in _camps.values():
		for c: Node in (root as Node3D).get_children():
			var copy: Node3D = c as Node3D
			var seat: float = float(copy.get_meta("seat", 0.0))
			if seat > 0.0 and Vector2(copy.position.x - at.x, copy.position.z - at.z).length() < SEAT_REACH * copy.scale.x:
				return copy.position.y + seat * copy.scale.y - at.y
	return NAN


func _set_fire(camp: int, high: bool, at: Vector3) -> void:
	if high == _fires.has(camp):
		return
	if not high:  # it burns down: no more flames, and the light goes with the last of them
		var old: Node3D = _fires[camp] as Node3D
		_fires.erase(camp)
		(old.get_node("Flames") as CPUParticles3D).emitting = false
		if old.has_meta("rise"):  # Phase 68: still burning up: not both at once
			(old.get_meta("rise") as Tween).kill()
			old.remove_meta("rise")
		if not old.is_inside_tree():
			old.queue_free()
			return
		var down: Tween = old.create_tween()
		down.tween_property(old.get_node("Light"), "light_energy", 0.0, FIRE_FADE)
		down.tween_callback(old.queue_free)
		return
	if not (is_finite(at.x) and is_finite(at.z)):
		return
	var fire: Node3D = Node3D.new()
	fire.name = "Fire_%d" % camp
	at.y = Surfaces.ground_height(zone, at.x, at.z) if zone != null else 0.0
	fire.position = at
	var flames: CPUParticles3D = Effects.flames(FIRE_RADIUS, FIRE_HEIGHT)
	flames.name = "Flames"
	flames.position.y = 0.45
	flames.visibility_range_end = DRAW_DISTANCE * PropVariants.distance_scale
	fire.add_child(flames)
	var light: OmniLight3D = OmniLight3D.new()
	light.name = "Light"
	light.position.y = 1.6
	light.light_color = Color(1.0, 0.6, 0.28)
	light.light_energy = 0.0
	light.omni_range = FIRE_RANGE
	light.distance_fade_enabled = true
	light.distance_fade_begin = 60.0
	light.distance_fade_length = 20.0
	fire.add_child(light)
	add_child(fire)
	_fires[camp] = fire
	if is_inside_tree():
		var rise: Tween = light.create_tween()
		rise.tween_property(light, "light_energy", FIRE_ENERGY, FIRE_FADE)
		fire.set_meta("rise", rise)
	else:
		light.light_energy = FIRE_ENERGY


## How far below its origin the lowest point of `copy` is (its meshes, as they stand in it): what is made to be held
## (slot carry) has its origin where the arms close round it, not at its foot.
static func _foot(visual_id: String, copy: Node3D) -> float:
	if _feet.has(visual_id):
		return float(_feet[visual_id])
	var low: float = INF
	for n: Node in copy.find_children("*", "MeshInstance3D", true, false):
		var xf: Transform3D = Transform3D.IDENTITY
		var up: Node3D = n as Node3D
		while up != null and up != copy:
			xf = up.transform * xf
			up = up.get_parent() as Node3D
		low = minf(low, (xf * (n as MeshInstance3D).get_aabb()).position.y)
	_feet[visual_id] = -low if is_finite(low) else 0.0
	return float(_feet[visual_id])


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
		copy.set_meta("seat", float(v.get("seat", 0.0)))
		if str(v.get("slot", "")) == "carry" and ps != null:
			at.y += _foot(visual_id, copy) * scale_k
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
