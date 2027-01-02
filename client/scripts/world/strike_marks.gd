## Phase 60: the ground a creature's strike will hit (AreaWarning), drawn from the moment it winds up until it lands or
## is called off: a red shape with a bright edge that fills up as the time runs out. Every strike looks alike whatever
## its school, so "red ground: get off it" is all there is to learn. The server alone decides who is hit.
extends Node3D

const SHADER: Shader = preload("res://shaders/strike_mark.gdshader")
const CIRCLE: int = 0
const RING: int = 1
const CONE: int = 2
const LINE: int = 3
## Phase 85 (game/strikes.hpp StrikeKind): out of it; into it, all together; or so many people in every mark.
const LEAVE: int = 0
const SHARE: int = 1
const HOLD: int = 2
const FLOORS: Array[Color] = [Color(0.93, 0.08, 0.05), Color(0.06, 0.42, 0.95), Color(0.06, 0.42, 0.95)]
const EDGES: Array[Color] = [Color(1.0, 0.75, 0.35), Color(0.7, 0.95, 1.0), Color(0.7, 0.95, 1.0)]
const HELD: Color = Color(0.55, 1.0, 0.6)
const WANTING: Color = Color(1.0, 0.85, 0.4)
const HEIGHT: float = 0.1       # over the ground
const CELL: float = 1.0         # the mesh follows the ground this finely
const MAX_CELLS: int = 72       # along either side of one mesh
const FLASH_SECONDS: float = 0.35

## The zone's ground (zone_geom.gd height(x, z)); null draws flat at 0.
var geom: RefCounted
## Phase 85: where the living players in sight stand: func() -> PackedVector2Array of (x, z). Not set: nobody is counted.
var people: Callable = Callable()
## strike id -> {"entity", "ability", "school", "warn", "left" (seconds), "areas": [Dictionary], "nodes": [MeshInstance3D]}
var strikes: Dictionary = {}
## strike id -> whether it landed (or was called off), of the last few.
var ended: Dictionary = {}


## Unit vector a yaw faces, as (x, z): yaw 0 is -Z.
static func facing(yaw: float) -> Vector2:
	return Vector2(-sin(yaw), -cos(yaw))


## Whether (x, z) lies in the area: the server's own rule (game/strikes.cpp in_strike).
static func contains(a: Dictionary, x: float, z: float) -> bool:
	var to: Vector2 = Vector2(x - float(a["x"]), z - float(a["z"]))
	var d: float = to.length()
	var reach: float = float(a["range"])
	var width: float = float(a["width"])
	var f: Vector2 = facing(float(a["yaw"]))
	match int(a["shape"]):
		CIRCLE:
			return d <= reach
		RING:
			return d >= width and d <= reach
		CONE:
			return d <= reach and (d < 0.001 or to.dot(f) >= d * cos(deg_to_rad(width * 0.5)) - 0.0001)
		LINE:
			var along: float = to.dot(f)
			return along >= 0.0 and along <= reach and absf(to.x * f.y - to.y * f.x) <= width * 0.5
	return false


func apply(msg: Dictionary) -> void:
	var id: int = int(msg["strike_id"])
	_drop(id)
	var s: Dictionary = {"entity": int(msg["entity_id"]), "ability": str(msg["ability"]), "school": int(msg["school"]),
		"warn": maxf(0.05, float(msg["warn_ms"]) / 1000.0), "left": float(msg["land_ms"]) / 1000.0, "areas": msg["areas"], "nodes": [],
		"kind": clampi(int(msg.get("kind", LEAVE)), LEAVE, HOLD), "need": int(msg.get("need", 0)), "counts": []}
	for a: Variant in msg["areas"]:
		var m: MeshInstance3D = _mark(a as Dictionary, int(s["kind"]))
		if int(s["kind"]) != LEAVE:
			(s["counts"] as Array).append(_counter(m))
		add_child(m)
		(s["nodes"] as Array).append(m)
	strikes[id] = s
	_show(s)


## It landed, or was called off. Returns the strike ({} if it was not known).
func finish(id: int, landed: bool) -> Dictionary:
	if not strikes.has(id):
		return {}
	var s: Dictionary = strikes[id]
	strikes.erase(id)
	ended[id] = landed
	if ended.size() > 32:
		ended.erase(ended.keys()[0])
	for n: Variant in s["nodes"]:
		var m: MeshInstance3D = n
		var mat: ShaderMaterial = m.material_override as ShaderMaterial
		mat.set_shader_parameter("fill", 1.0)
		var set_glow: Callable = func(v: float) -> void: mat.set_shader_parameter("glow", v)
		var tw: Tween = m.create_tween()
		tw.tween_method(set_glow, 2.2 if landed else 0.6, 0.0, FLASH_SECONDS)
		tw.tween_callback(m.queue_free)
	return s


## The creature is out of sight (or gone): its strikes with it.
func forget(entity: int) -> void:
	for id: Variant in strikes.keys():
		if int((strikes[id] as Dictionary)["entity"]) == entity:
			_drop(int(id))


## The strike that will hit (x, z) first, or {}. (Phase 85: what is to be left comes before what is to be stood in.)
func over(x: float, z: float) -> Dictionary:
	var best: Dictionary = {}
	for s: Dictionary in strikes.values():
		if not best.is_empty():
			var later: bool = float(best["left"]) <= float(s["left"])
			var leave: bool = int(s["kind"]) == LEAVE
			if (later and not (leave and int(best["kind"]) != LEAVE)) or (not leave and int(best["kind"]) == LEAVE):
				continue
		for a: Variant in s["areas"]:
			if contains(a as Dictionary, x, z):
				best = s
				break
	return best


## The strike landing soonest, whoever it is for, or {}.
func soonest() -> Dictionary:
	var best: Dictionary = {}
	for s: Dictionary in strikes.values():
		if best.is_empty() or float(s["left"]) < float(best["left"]):
			best = s
	return best


## Up to `most` points spread over a strike's areas, on the ground: where its landing bursts.
func points(s: Dictionary, most: int) -> PackedVector3Array:
	var out: PackedVector3Array = PackedVector3Array()
	var areas: Array = s.get("areas", []) as Array
	if areas.is_empty():
		return out
	var each: int = maxi(1, most / areas.size())
	for v: Variant in areas:
		var a: Dictionary = v
		var reach: float = float(a["range"])
		var width: float = float(a["width"])
		var f: Vector2 = facing(float(a["yaw"]))
		var o: Vector2 = Vector2(float(a["x"]), float(a["z"]))
		for i: int in each:
			var k: float = (float(i) + 0.5) / float(each)
			var p: Vector2 = o
			match int(a["shape"]):
				CIRCLE:
					p = o + Vector2.from_angle(TAU * k) * reach * (0.55 if each > 1 else 0.0)
				RING:
					p = o + Vector2.from_angle(TAU * k) * (reach + width) * 0.5
				CONE:
					p = o + f.rotated(deg_to_rad(width) * 0.6 * (fposmod(k * 2.618, 1.0) - 0.5)) * reach * (0.25 + 0.7 * k)
				LINE:
					p = o + f * reach * k
			out.append(Vector3(p.x, _ground(p.x, p.y), p.y))
	return out


func _process(delta: float) -> void:
	for id: Variant in strikes.keys():
		var s: Dictionary = strikes[id]
		s["left"] = float(s["left"]) - delta
		if float(s["left"]) < -3.0:  # its end never came (it always does, but red ground must not stay for ever)
			_drop(int(id))
			continue
		_show(s)


func _show(s: Dictionary) -> void:
	var fill: float = clampf(1.0 - float(s["left"]) / float(s["warn"]), 0.0, 1.0)
	for n: Variant in s["nodes"]:
		((n as MeshInstance3D).material_override as ShaderMaterial).set_shader_parameter("fill", fill)
	if int(s["kind"]) != LEAVE and people.is_valid():
		_count(s)


## Phase 85: how many stand in each area of a strike, by what is in sight here. (The server counts for itself.)
func standing(s: Dictionary) -> PackedInt32Array:
	var out: PackedInt32Array = PackedInt32Array()
	var all: PackedVector2Array = people.call() if people.is_valid() else PackedVector2Array()
	for a: Variant in s["areas"]:
		var n: int = 0
		for p: Vector2 in all:
			if contains(a as Dictionary, p.x, p.y):
				n += 1
		out.append(n)
	return out


func _count(s: Dictionary) -> void:
	var now: PackedInt32Array = standing(s)
	var need: int = int(s["need"])
	for i: int in mini(now.size(), (s["counts"] as Array).size()):
		var l: Label3D = s["counts"][i]
		l.text = "%d / %d" % [now[i], need] if int(s["kind"]) == HOLD else str(now[i])
		l.modulate = HELD if now[i] >= (need if int(s["kind"]) == HOLD else 2) else WANTING


func _counter(m: MeshInstance3D) -> Label3D:
	var l: Label3D = Label3D.new()
	l.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	l.no_depth_test = true
	l.fixed_size = true
	l.pixel_size = 0.0011
	l.font_size = 40
	l.outline_size = 14
	l.position = Vector3(0.0, 3.2, 0.0)
	m.add_child(l)
	return l


func _drop(id: int) -> void:
	if not strikes.has(id):
		return
	for n: Variant in (strikes[id] as Dictionary)["nodes"]:
		(n as Node).queue_free()
	strikes.erase(id)


func _ground(x: float, z: float) -> float:
	return float(geom.call("height", x, z)) if geom != null else 0.0


## One area's mesh: a grid over its bounds, turned to face its way and laid on the ground. The shader cuts the shape.
func _mark(a: Dictionary, kind: int = LEAVE) -> MeshInstance3D:
	var shape: int = int(a["shape"])
	var reach: float = maxf(0.5, float(a["range"]))
	var width: float = float(a["width"])
	var half: float = reach                      # across, either side
	var back: float = -reach                     # along, from here...
	if shape == LINE:
		half = width * 0.5
		back = 0.0
	elif shape == CONE:
		half = reach * sin(minf(deg_to_rad(width * 0.5), PI / 2.0))
		back = 0.0
	var f: Vector2 = facing(float(a["yaw"]))
	var side: Vector2 = Vector2(-f.y, f.x)
	var nx: int = clampi(ceili(half * 2.0 / CELL), 2, MAX_CELLS)
	var ny: int = clampi(ceili((reach - back) / CELL), 2, MAX_CELLS)
	var origin: Vector3 = Vector3(float(a["x"]), _ground(float(a["x"]), float(a["z"])), float(a["z"]))
	var verts: PackedVector3Array = PackedVector3Array()
	var uvs: PackedVector2Array = PackedVector2Array()
	var idx: PackedInt32Array = PackedInt32Array()
	for j: int in ny + 1:
		for i: int in nx + 1:
			var at: Vector2 = Vector2(lerpf(-half, half, float(i) / float(nx)), lerpf(back, reach, float(j) / float(ny)))
			var p: Vector2 = side * at.x + f * at.y
			verts.append(Vector3(p.x, _ground(origin.x + p.x, origin.z + p.y) - origin.y + HEIGHT, p.y))
			uvs.append(at)
			if i < nx and j < ny:
				var q: int = j * (nx + 1) + i
				idx.append_array(PackedInt32Array([q, q + 1, q + nx + 1, q + 1, q + nx + 2, q + nx + 1]))
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = verts
	arrays[Mesh.ARRAY_TEX_UV] = uvs
	arrays[Mesh.ARRAY_INDEX] = idx
	var mesh: ArrayMesh = ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
	var mat: ShaderMaterial = ShaderMaterial.new()
	mat.shader = SHADER
	mat.set_shader_parameter("shape", shape)
	mat.set_shader_parameter("kind", kind)
	mat.set_shader_parameter("floor_color", FLOORS[kind])
	mat.set_shader_parameter("edge_color", EDGES[kind])
	mat.set_shader_parameter("reach", reach)
	mat.set_shader_parameter("width", deg_to_rad(width * 0.5) if shape == CONE else (width * 0.5 if shape == LINE else width))
	var m: MeshInstance3D = MeshInstance3D.new()
	m.mesh = mesh
	m.material_override = mat
	m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	m.position = origin
	return m
