## Phase 65: a world event on the ground: the rift its shards hold open, and the line raiders must not reach. Only looks:
## the server says where the shards, the raiders and their goal are (EventState), and who has got through.
extends Node3D

const EventUi := preload("res://scripts/ui/event_ui.gd")

const MARK_GOAL: int = 3
const MARK_RIFT: int = 4
const RIFT_COLOR: Color = Color(0.42, 0.06, 0.86)
const GOAL_COLOR: Color = Color(1.0, 0.42, 0.2)
const RIFT_HEIGHT: float = 6.4
const FADE: float = 1.2

## The zone's ground (zone_geom.gd ground(x, z)); null draws flat at 0.
var geom: RefCounted
var rift: Node3D = null
var goal: Node3D = null
var _tears: Array[MeshInstance3D] = []
var _light: OmniLight3D = null
var _t: float = 0.0
var _open: float = 0.0       # how far the rift has opened (0..1)
var _open_to: float = 0.0


## An EventState message.
func apply(st: Dictionary) -> void:
	var phase: int = int(st["phase"])
	var on: bool = phase == EventUi.MUSTER or phase == EventUi.RUNNING
	var middle: Array[Vector2] = []
	var line: Array[Vector2] = []
	for m: Variant in st["marks"]:
		var md: Dictionary = m
		if int(md["what"]) == MARK_RIFT:
			middle.append(Vector2(float(md["x"]), float(md["z"])))
		elif int(md["what"]) == MARK_GOAL:
			line.append(Vector2(float(md["x"]), float(md["z"])))
	if on and int(st["kind"]) == EventUi.RIFT:
		if rift == null and not middle.is_empty():
			_build_rift(middle[0])
		elif rift != null and not middle.is_empty():  # Phase 68: another one while the last still closes
			rift.position = _at(middle[0]) + Vector3(0.0, 0.15, 0.0)
		_open_to = 0.35 if phase == EventUi.MUSTER else 0.55 + 0.45 * (1.0 - EventUi.share_done(st))
	elif rift != null:
		_open_to = 0.0
	if on and int(st["kind"]) in [EventUi.RAID, EventUi.SIEGE] and not line.is_empty():
		if goal == null:
			_build_goal(line[0])
	elif goal != null:
		goal.queue_free()
		goal = null


func _at(p: Vector2) -> Vector3:
	return Vector3(p.x, float(geom.call("ground", p.x, p.y)) if geom != null else 0.0, p.y)


static func _glow(c: Color, alpha: float, add: bool = true) -> StandardMaterial3D:
	var m: StandardMaterial3D = StandardMaterial3D.new()
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	if add:
		m.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	m.albedo_color = Color(c.r, c.g, c.b, alpha)
	return m


## A tear in the air: a lens standing on end, pointed at both ends.
static func tear(width: float, height: float) -> ArrayMesh:
	var st: SurfaceTool = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	const STEPS: int = 14
	var side: Callable = func(i: int, s: float) -> Vector3:
		var t: float = float(i) / float(STEPS)
		return Vector3(s * width * 0.5 * pow(sin(PI * t), 1.4), height * t, 0.0)
	for i: int in STEPS:
		for v: Vector3 in [side.call(i, -1.0), side.call(i, 1.0), side.call(i + 1, 1.0), side.call(i, -1.0), side.call(i + 1, 1.0), side.call(i + 1, -1.0)]:
			st.add_vertex(v)
	return st.commit()


func _build_rift(where: Vector2) -> void:
	rift = Node3D.new()
	rift.name = "Rift"
	rift.position = _at(where) + Vector3(0.0, 0.15, 0.0)
	add_child(rift)
	# Two of them across each other, so that it has some body from every side, each with a paler heart.
	for i: int in 2:
		for part: Array in [[2.8, RIFT_HEIGHT, RIFT_COLOR, 0.72], [1.0, RIFT_HEIGHT * 0.86, RIFT_COLOR.lightened(0.6), 0.85]]:
			var m: MeshInstance3D = MeshInstance3D.new()
			m.mesh = tear(float(part[0]), float(part[1]))
			m.material_override = _glow(part[2] as Color, float(part[3]), false)  # (mixed: by day an added glow is only white)
			m.sorting_offset = 0.0 if part[1] == RIFT_HEIGHT else 0.5  # the heart over the rest of it
			m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			m.position.y = (RIFT_HEIGHT - float(part[1])) * 0.5
			m.rotation.y = PI * 0.5 * float(i)
			rift.add_child(m)
			_tears.append(m)
	_light = OmniLight3D.new()
	_light.light_color = RIFT_COLOR.lightened(0.2)
	_light.omni_range = 16.0
	_light.position.y = RIFT_HEIGHT * 0.5
	rift.add_child(_light)
	_open = 0.0
	_show_rift()


func _build_goal(where: Vector2) -> void:
	goal = Node3D.new()
	goal.name = "Goal"
	goal.position = _at(where) + Vector3(0.0, 0.12, 0.0)
	add_child(goal)
	var ring: MeshInstance3D = MeshInstance3D.new()
	var torus: TorusMesh = TorusMesh.new()
	torus.inner_radius = 4.6
	torus.outer_radius = 5.0
	torus.rings = 48
	torus.ring_segments = 6
	ring.mesh = torus
	ring.scale.y = 0.25
	ring.material_override = _glow(GOAL_COLOR, 0.7)
	ring.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	goal.add_child(ring)
	var beam: MeshInstance3D = MeshInstance3D.new()
	var cyl: CylinderMesh = CylinderMesh.new()
	cyl.top_radius = 0.0
	cyl.bottom_radius = 0.28
	cyl.height = 9.0
	cyl.radial_segments = 10
	beam.mesh = cyl
	beam.position.y = 4.5
	beam.material_override = _glow(GOAL_COLOR, 0.35)
	beam.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	goal.add_child(beam)


func _show_rift() -> void:
	for i: int in _tears.size():
		var breath: float = 1.0 + 0.09 * sin(_t * (2.1 + 0.7 * float(i)) + float(i) * 1.7)
		_tears[i].scale = Vector3(maxf(0.001, _open * breath), maxf(0.001, 0.4 + 0.6 * _open) * minf(1.0, _open * 6.0), 1.0)
	_light.light_energy = 2.6 * _open


func _process(delta: float) -> void:
	_t += delta
	if goal != null:
		goal.rotation.y += delta * 0.4
	if rift == null:
		return
	_open = move_toward(_open, _open_to, delta / FADE)
	if _open <= 0.0 and _open_to <= 0.0:
		rift.queue_free()
		rift = null
		_tears.clear()
		_light = null
		return
	_show_rift()
