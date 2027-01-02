## Phase 86: the furniture of the home or guild hall we are in (RoomState), what of it is in our way, its lamps; and the piece that
## hangs on the mouse while we furnish. What is set down somewhere goes out as a signal: it stands there when the server says so.
extends Node3D

const ZoneData := preload("res://scripts/world/zone_data.gd")
const Rules := preload("res://scripts/world/room_rules.gd")
const HallView := preload("res://scripts/world/hall_view.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const KIT_SHADER: Shader = preload("res://shaders/dungeon_kit.gdshader")
const FURNITURE: String = "res://assets/homes/furniture.glb"
const PLINTHS: Dictionary = {"timber": "timber", "plaster": "timber", "stone": "stone", "marble": "marble"}
const MOST_LAMPS: int = 4  # that give light at once: the nearest
const LAMPS_EVERY: float = 0.4
const CHEST_REACH: float = 4.0
const GOOD: Color = Color(0.35, 1.0, 0.45, 0.28)
const BAD: Color = Color(1.0, 0.25, 0.2, 0.38)

## What is asked of the server: a Furnish message's fields.
signal furnish(fields: Dictionary)
## A chest of our own was clicked, near enough to be opened.
signal chest_clicked(uid: int)
## Something hangs on the mouse (its item), or no longer ("").
signal held_changed(item: String)
## It cannot be set down there, and why.
signal refused(why: String)

static var _meshes: Dictionary = {}

var zone: ZoneData = null
var me: Node3D = null  # the local player
var people: Callable  # () -> PackedVector2Array: where everybody else stands
var state: Dictionary = {}  # the last RoomState
var pieces: Array = []  # {uid, item, x, y, z, turn}, in metres
var editing: bool = false  # a click takes a piece up
var held: Dictionary = {}  # {act, uid, item, slot, turn}: what hangs on the mouse
var _nodes: Dictionary = {}  # uid -> Node3D
var _lamps: Array[OmniLight3D] = []
var _lamp_wait: float = 0.0
var _walls: Array = []
var _solid_circles: int = 0  # the room's own, before any furniture
var _solid_boxes: int = 0
var _ghost: Node3D = null
var _tint: StandardMaterial3D = null
var _spot: Dictionary = {}  # where the held piece would go: {x, y, z, turn, why}


func setup(z: ZoneData, player: Node3D) -> void:
	zone = z
	me = player
	_solid_circles = z.geom.circles.size()
	_solid_boxes = z.geom.boxes.size()
	_walls = Rules.hangings(z)


static func meshes() -> Dictionary:
	if _meshes.is_empty():
		var ps: PackedScene = load(FURNITURE) as PackedScene if ResourceLoader.exists(FURNITURE) else null
		if ps == null:
			push_warning("no furniture: %s" % FURNITURE)
			return {}
		var root: Node = ps.instantiate()
		for n: Node in root.find_children("*", "MeshInstance3D", true, false):
			_meshes[str(n.name)] = (n as MeshInstance3D).mesh
		root.free()
	return _meshes


static var _paint: ShaderMaterial = null


static func _material() -> ShaderMaterial:
	if _paint == null:
		_paint = ShaderMaterial.new()
		_paint.shader = KIT_SHADER
		_paint.set_shader_parameter("side_tex", Surfaces.texture("timber"))
		_paint.set_shader_parameter("side_scale", 1.4)
		_paint.set_shader_parameter("grain", 0.16)
	return _paint


## The model of a piece, its front along +z: one mesh, or a trophy on its plinth.
static func model(item: String, style: String) -> Node3D:
	var n: Node3D = Node3D.new()
	var parts: Array = []
	if item.begins_with(Rules.TROPHY):
		var kinds: Dictionary = HallView.trophy_meshes()
		parts = [[kinds.get("plinth_" + str(PLINTHS.get(style, "timber"))), 0.0], [kinds.get(item.trim_prefix(Rules.TROPHY)), HallView.PLINTH_HIGH]]
	else:
		parts = [[meshes().get(item), 0.0]]
	for p: Array in parts:
		if p[0] is Mesh:
			var mi: MeshInstance3D = MeshInstance3D.new()
			mi.mesh = p[0] as Mesh
			mi.material_override = _material()
			mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			mi.position.y = float(p[1])
			n.add_child(mi)
	return n


## A RoomState message.
func show_state(msg: Dictionary) -> void:
	state = msg
	pieces = []
	var kinds: Array = msg["items"]
	var there: Dictionary = {}
	for p: Dictionary in msg["pieces"]:
		if int(p["item"]) >= kinds.size():
			continue
		var q: Dictionary = {"uid": int(p["uid"]), "item": str(kinds[int(p["item"])]), "x": int(p["x"]) / 100.0, "y": int(p["y"]) / 100.0, "z": int(p["z"]) / 100.0, "turn": int(p["turn"])}
		pieces.append(q)
		there[q["uid"]] = true
		var n: Node3D = _nodes.get(q["uid"]) as Node3D
		if n != null and str(n.get_meta("item")) != str(q["item"]):
			_drop(int(q["uid"]))
			n = null
		if n == null:
			n = _make(q)
		n.position = Vector3(float(q["x"]), float(q["y"]) + _lift(pieces.size(), str(q["item"])), float(q["z"]))
		n.rotation.y = Rules.yaw_of(int(q["turn"])) + PI
		n.visible = true
	for uid: int in _nodes.keys():
		if not there.has(uid):
			_drop(uid)
	for q: Dictionary in pieces:
		q["on"] = Rules.stands_on(pieces, q)
	_stand_in_the_way()
	_lamp_wait = 0.0
	# What hung on the mouse may be gone, or others have taken it up.
	if not held.is_empty() and (not bool(msg["may"]) or (int(held["uid"]) != 0 and not there.has(int(held["uid"])))):
		let_go()
	elif not held.is_empty() and int(held["uid"]) != 0:
		(_nodes[int(held["uid"])] as Node3D).visible = false


## Rugs over one another lie a hair apart.
static func _lift(index: int, item: String) -> float:
	return 0.002 + 0.0006 * float(index % 40) if str(Rules.def_of(item).get("place", "")) == "rug" else 0.0


func _make(q: Dictionary) -> Node3D:
	var n: Node3D = model(str(q["item"]), str(zone.hall.get("style", "")))
	n.name = "Piece%d" % int(q["uid"])
	n.set_meta("item", str(q["item"]))
	add_child(n)
	_nodes[q["uid"]] = n
	var lit: Dictionary = Rules.def_of(str(q["item"])).get("light", {}) as Dictionary
	if not lit.is_empty():
		var l: OmniLight3D = OmniLight3D.new()
		l.position.y = float(lit["height"]) + 0.15
		l.position.z = 0.25 if str(Rules.def_of(str(q["item"]))["place"]) == "wall" else 0.0
		l.omni_range = float(lit["reach"])
		l.light_color = Color.html(str(lit["color"]))
		l.light_energy = float(lit["strength"])
		l.light_specular = 0.2
		l.shadow_enabled = false
		l.visible = false
		n.add_child(l)
		_lamps.append(l)
	return n


func _drop(uid: int) -> void:
	var n: Node3D = _nodes[uid] as Node3D
	_nodes.erase(uid)
	_lamps.assign(_lamps.filter(func(l: OmniLight3D) -> bool: return not n.is_ancestor_of(l)))
	remove_child(n)
	n.queue_free()


## What we walk into, as RoomPlan::blockers on the server.
func _stand_in_the_way() -> void:
	zone.geom.circles.resize(_solid_circles)
	zone.geom.boxes.resize(_solid_boxes)
	for q: Dictionary in pieces:
		var d: Dictionary = Rules.def_of(str(q["item"]))
		if str(d.get("place", "")) != "stand":
			continue
		if float(d.get("radius", 0.0)) > 0.0:
			zone.geom.circles.append(PackedFloat32Array([q["x"], q["z"], float(d["radius"])]))
		else:
			zone.geom.boxes.append(PackedFloat32Array([q["x"], q["z"], float(d["hx"]), float(d["hz"]), Rules.yaw_of(int(q["turn"]))]))


func _process(delta: float) -> void:
	_lamp_wait -= delta
	if _lamp_wait <= 0.0 and me != null:
		_lamp_wait = LAMPS_EVERY
		var at: Vector3 = me.global_position
		_lamps.sort_custom(func(a: OmniLight3D, b: OmniLight3D) -> bool: return a.global_position.distance_squared_to(at) < b.global_position.distance_squared_to(at))
		for i: int in range(_lamps.size()):
			_lamps[i].visible = i < MOST_LAMPS
	if not held.is_empty():
		_follow(get_viewport().get_mouse_position())


# ------------------------------------------------------------------------------ furnishing

## A piece out of the pack (act 0, its slot), out of what is put away (1), one that stands here (2), or a trophy of ours (6).
func take_up(act: int, item: String, slot: int = 0, uid: int = 0) -> void:
	let_go()
	if Rules.def_of(item).is_empty() or not bool(state.get("may", false)):
		return
	var turn: int = posmod(roundi((me.rotation.y + PI) * Rules.TURNS / TAU), Rules.TURNS)  # (its front to us)
	for q: Dictionary in pieces:
		if int(q["uid"]) == uid:
			turn = int(q["turn"])
	held = {"act": act, "uid": uid, "item": item, "slot": slot, "turn": turn}
	_ghost = model(item, str(zone.hall.get("style", "")))
	_ghost.name = "Held"
	_tint = StandardMaterial3D.new()
	_tint.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	_tint.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	for c: Node in _ghost.get_children():
		(c as MeshInstance3D).material_overlay = _tint
	add_child(_ghost)
	if uid != 0 and _nodes.has(uid):
		(_nodes[uid] as Node3D).visible = false
	_follow(get_viewport().get_mouse_position())
	held_changed.emit(item)


func let_go() -> void:
	if held.is_empty():
		return
	if _nodes.has(int(held["uid"])):
		(_nodes[int(held["uid"])] as Node3D).visible = true
	held = {}
	_spot = {}
	remove_child(_ghost)
	_ghost.queue_free()
	_ghost = null
	held_changed.emit("")


func turn_held(by: int) -> void:
	if not held.is_empty():
		held["turn"] = posmod(int(held["turn"]) + by, Rules.TURNS)


func _follow(mouse: Vector2) -> void:
	var cam: Camera3D = get_viewport().get_camera_3d()
	if cam == null:
		return
	aim(cam.project_ray_origin(mouse), cam.project_ray_normal(mouse))


## Where what we hold would go if the mouse points along this.
func aim(from: Vector3, along: Vector3) -> void:
	var item: String = str(held["item"])
	var def: Dictionary = Rules.def_of(item)
	var at: Vector3 = floor_hit(from, along, str(def["place"]))
	var x: float = snappedf(at.x, 0.01)
	var z: float = snappedf(at.z, 0.01)
	var turn: int = int(held["turn"])
	var why: String = ""
	if str(def["place"]) == "wall":
		var on: Dictionary = Rules.hang(_walls, def, x, z)
		if on.is_empty():
			why = "That hangs on a wall. There is none near enough with room for it."
		else:
			x = float(on["x"])
			z = float(on["z"])
			turn = int(on["turn"])
	var uid: int = int(held["uid"])  # (what stands on the one we move goes along with it)
	var others: Array = pieces.filter(func(q: Dictionary) -> bool: return int(q["uid"]) != uid and (uid == 0 or Rules.stands_on(pieces, q) != uid))
	if why == "":
		var crowd: PackedVector2Array = people.call() as PackedVector2Array if people.is_valid() else PackedVector2Array()
		if me != null:
			crowd.append(Vector2(me.position.x, me.position.z))
		why = Rules.trouble(zone, Vector2i(_solid_circles, _solid_boxes), others, item, x, z, turn, int(held["uid"]), crowd)
	var y: float = zone.geom.height(x, z)
	if str(def["place"]) == "wall":
		y += float((def["hang"] as Dictionary)["foot"])
	elif str(def["place"]) == "top":
		var table: Dictionary = Rules.under(others, x, z)
		if not table.is_empty():
			y = float(table["y"]) + float(Rules.def_of(str(table["item"]))["top"])
	_spot = {"x": x, "y": y, "z": z, "turn": turn, "why": why}
	_ghost.position = Vector3(x, y + 0.01, z)
	_ghost.rotation.y = Rules.yaw_of(turn) + PI
	_tint.albedo_color = GOOD if why == "" else BAD


## Where a line meets the floor, a wall (for what hangs there) or a table (for what stands on one).
func floor_hit(from: Vector3, along: Vector3, place: String) -> Vector3:
	var inside: Rect2 = zone.bounds.grow(-1.0)  # (its walls are a metre thick)
	var best: float = INF
	if along.y < -0.001:
		best = (from.y - zone.geom.height(0.0, 0.0)) / -along.y
		var low: Vector3 = from + along * best
		best = (from.y - zone.geom.height(low.x, low.z)) / -along.y
	if place == "top":
		for q: Dictionary in pieces:
			var d: Dictionary = Rules.def_of(str(q["item"]))
			if str(d.get("place", "")) != "stand" or float(d.get("top", 0.0)) <= 0.0 or along.y >= -0.001 or int(q["uid"]) == int(held.get("uid", 0)):
				continue
			var t: float = (from.y - float(q["y"]) - float(d["top"])) / -along.y
			var on: Vector3 = from + along * t
			if t > 0.0 and t < best and Rules.covers(Rules.cover(d, float(q["x"]), float(q["z"]), int(q["turn"])), on.x, on.z):
				best = t
	if place == "wall":  # also those inside the room
		for i: int in range(_solid_boxes):
			best = minf(best, wall_hit(from, along, zone.geom.boxes[i]))
	for way: Array in [[from.x, along.x, inside.position.x, inside.end.x], [from.z, along.z, inside.position.y, inside.end.y]]:
		var go: float = float(way[1])
		if absf(go) > 0.0001:
			best = minf(best, ((float(way[3]) if go > 0.0 else float(way[2])) - float(way[0])) / go)
	var hit: Vector3 = from + along * clampf(best, 0.0, 200.0)
	return Vector3(clampf(hit.x, inside.position.x, inside.end.x), hit.y, clampf(hit.z, inside.position.y, inside.end.y))


## How far along a line meets an upright wall (x, z, half x, half z, yaw) that it comes at from outside; INF: it does not.
static func wall_hit(from: Vector3, along: Vector3, b: PackedFloat32Array) -> float:
	var u: Vector2 = Vector2(cos(b[4]), -sin(b[4]))
	var v: Vector2 = Vector2(-u.y, u.x)
	var at: Vector2 = Vector2(from.x - b[0], from.z - b[1])
	var go: Vector2 = Vector2(along.x, along.z)
	var near: float = -INF
	var far: float = INF
	for side: Array in [[u, b[2]], [v, b[3]]]:
		var p: float = at.dot(side[0] as Vector2)
		var d: float = go.dot(side[0] as Vector2)
		if absf(d) < 0.0001:
			if absf(p) > float(side[1]):
				return INF
			continue
		var t0: float = (-float(side[1]) * signf(d) - p) / d
		near = maxf(near, t0)
		far = minf(far, (float(side[1]) * signf(d) - p) / d)
	return near if near > 0.0 and near <= far else INF


## Sets it down where it shows, if nothing speaks against it.
func set_down() -> bool:
	if held.is_empty() or _spot.is_empty():
		return false
	if str(_spot["why"]) != "":
		refused.emit(str(_spot["why"]))
		return false
	var h: Dictionary = held
	var s: Dictionary = _spot
	let_go()
	furnish.emit({"act": int(h["act"]), "uid": int(h["uid"]), "slot": int(h["slot"]), "item_id": str(h["item"]).trim_prefix(Rules.TROPHY),
		"x": roundi(float(s["x"]) * 100.0), "z": roundi(float(s["z"]) * 100.0), "turn": int(s["turn"])})
	return true


## Puts what we hold away, if it stood here; else it goes back to where we had it from.
func put_away_held() -> void:
	var uid: int = int(held.get("uid", 0))
	let_go()
	if uid != 0:
		put_away(uid)


func put_away(uid: int) -> void:
	furnish.emit({"act": 3, "uid": uid, "slot": 0, "item_id": "", "x": 0, "z": 0, "turn": 0})


## The piece under this line, the nearest: its uid, or 0.
func piece_at(from: Vector3, along: Vector3) -> int:
	var best: float = INF
	var found: int = 0
	for uid: int in _nodes:
		var n: Node3D = _nodes[uid] as Node3D
		for c: Node in n.get_children():
			var mi: MeshInstance3D = c as MeshInstance3D
			if mi == null or mi.mesh == null:
				continue
			var back: Transform3D = mi.global_transform.affine_inverse()
			var hit: Variant = mi.mesh.get_aabb().grow(0.03).intersects_segment(back * from, back * (from + along * 60.0))
			if hit != null:
				var far: float = (mi.global_transform * (hit as Vector3)).distance_to(from)
				# (A rug is under what stands on it, and under our feet: only when nothing else is meant.)
				if str(Rules.def_of(str(n.get_meta("item"))).get("place", "")) == "rug":
					far += 30.0
				if far < best:
					best = far
					found = uid
	return found


func _row(uid: int) -> Dictionary:
	for q: Dictionary in pieces:
		if int(q["uid"]) == uid:
			return q
	return {}


## A chest in our own home near enough to open: its uid, or 0.
func chest_near(uid: int = 0) -> int:
	if int(state.get("holds", 0)) <= 0 or me == null:
		return 0
	var best: float = CHEST_REACH - 0.2
	var found: int = 0
	for q: Dictionary in pieces:
		if int(Rules.def_of(str(q["item"])).get("holds", 0)) <= 0 or (uid != 0 and int(q["uid"]) != uid):
			continue
		var d: float = Vector2(me.position.x - float(q["x"]), me.position.z - float(q["z"])).length()
		if d < best:
			best = d
			found = int(q["uid"])
	return found


func _unhandled_input(event: InputEvent) -> void:
	var mb: InputEventMouseButton = event as InputEventMouseButton
	if mb == null or not mb.pressed:
		return
	var took: bool = false
	if not held.is_empty():
		match mb.button_index:
			MOUSE_BUTTON_LEFT:
				_follow(mb.position)
				set_down()
				took = true
			MOUSE_BUTTON_WHEEL_UP:
				turn_held(1)
				took = true
			MOUSE_BUTTON_WHEEL_DOWN:
				turn_held(-1)
				took = true
	elif mb.button_index == MOUSE_BUTTON_LEFT:
		var cam: Camera3D = get_viewport().get_camera_3d()
		var uid: int = piece_at(cam.project_ray_origin(mb.position), cam.project_ray_normal(mb.position)) if cam != null else 0
		if uid != 0 and editing and bool(state.get("may", false)):
			take_up(2, str(_row(uid)["item"]), 0, uid)
			took = true
		elif uid != 0 and chest_near(uid) != 0:
			chest_clicked.emit(uid)
			took = true
	if took:
		get_viewport().set_input_as_handled()


## The keys while something hangs on the mouse: true if it was one of them.
func key(code: Key) -> bool:
	if held.is_empty():
		return false
	match code:
		KEY_ESCAPE:
			let_go()
		KEY_DELETE, KEY_BACKSPACE:
			put_away_held()
		KEY_COMMA:
			turn_held(1)
		KEY_PERIOD:
			turn_held(-1)
		_:
			return false
	return true
