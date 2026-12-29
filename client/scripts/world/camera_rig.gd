## Third-person follow camera. Mouse wheel zooms; right-drag pitches (yaw follows the player).
## Phase 31: in a dungeon it pulls in short of the first wall block behind the player and eases back out
## when the way clears, and it tells the dungeon shaders where it and the player are, so whatever still
## stands between them fades (shaders/dungeon_occlude.gdshaderinc).
## Phase 32: under a dungeon's ceiling it also keeps below what spans the rooms overhead (`ceiling`): a steep
## or far-out camera pulls in until it fits.
extends Node3D

const DungeonGen := preload("res://scripts/world/dungeon_gen.gd")

const PITCH_SENSITIVITY: float = 0.004
## The pivot above the player's feet the camera looks at (and the fade aims at).
const HEAD: float = 1.7
## The walls' height (zone_builder.gd WALL_HEIGHT): above it the camera looks down over them freely.
const WALL_TOP: float = 6.0
## How far the camera keeps off a wall block.
const WALL_CLEARANCE: float = 0.4
## How fast it eases back out (metres a second) once the way behind clears; pulling in is at once.
const EASE_OUT: float = 5.0

var target: Node3D = null
var distance: float = 7.0
var pitch: float = -0.35
## The dungeon layout the camera keeps inside of; null outdoors.
var dungeon: DungeonGen = null
## Phase 32: the height the camera keeps WALL_CLEARANCE below (DungeonArch.ceiling_low); INF for none.
var ceiling: float = INF
## Phase 77: in a guild hall, the room between its walls (x, z); no size: none.
var room: Rect2 = Rect2()
## The distance the camera stands at now (at most `distance`).
var reach: float = 7.0
var _camera: Camera3D
var _drag: bool = false  # Phase 68: the right button went down over the world, not over a window


func _ready() -> void:
	_camera = Camera3D.new()
	_camera.far = 800.0
	var settings: Node = get_node_or_null("/root/Settings")
	if settings != null:
		_camera.far = float((settings.call("quality_settings") as Dictionary)["far"])
	_camera.fov = 70.0
	_camera.current = true
	add_child(_camera)
	reach = distance


func _exit_tree() -> void:
	RenderingServer.global_shader_parameter_set("occlude_on", 0.0)


func _unhandled_input(event: InputEvent) -> void:
	var mb: InputEventMouseButton = event as InputEventMouseButton
	if mb != null and mb.button_index == MOUSE_BUTTON_RIGHT:
		_drag = mb.pressed
	if mb != null and mb.pressed:
		if mb.button_index == MOUSE_BUTTON_WHEEL_UP:
			distance = maxf(2.5, distance - 0.75)
		elif mb.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			distance = minf(25.0, distance + 0.75)
	var mm: InputEventMouseMotion = event as InputEventMouseMotion
	if mm != null and _drag:
		pitch = clampf(pitch - mm.relative.y * PITCH_SENSITIVITY, -1.3, 0.35)


func _process(delta: float) -> void:
	if _drag and not Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT):  # (let go over a window)
		_drag = false
	if target == null:
		return
	global_position = target.global_position + Vector3(0.0, HEAD, 0.0)
	rotation = Vector3(pitch, target.rotation.y, 0.0)
	var want: float = distance
	if dungeon != null:
		want = clear_distance(dungeon, global_position, global_basis.z, distance, ceiling)
	elif room.has_area():
		want = clear_in_room(room, global_position, global_basis.z, distance, ceiling)
	var fades: bool = dungeon != null or room.has_area()
	reach = ease_reach(reach, want, delta)
	_camera.position = Vector3(0.0, 0.0, reach)
	RenderingServer.global_shader_parameter_set("occlude_on", 1.0 if fades else 0.0)
	if fades:
		RenderingServer.global_shader_parameter_set("occlude_eye", _camera.global_position)
		RenderingServer.global_shader_parameter_set("occlude_at", global_position)


## The camera's next distance: straight in to `want` when that is nearer, else eased out toward it.
static func ease_reach(now: float, want: float, delta: float) -> float:
	if want <= now:
		return want
	return minf(want, now + EASE_OUT * delta)


## How far back from `head` along `back` (a unit vector) the camera can stand, up to `want`, without its
## WALL_CLEARANCE box touching a wall block below the walls' tops, or (Phase 32) reaching within it of
## `ceiling`: the last clear step, even if that is the head itself (backed against a wall, the camera looks
## out from the player's eyes, never from in the wall).
static func clear_distance(d: DungeonGen, head: Vector3, back: Vector3, want: float, ceiling: float = INF) -> float:
	var step: float = 0.2
	var t: float = 0.0
	while t < want:
		var n: float = minf(t + step, want)
		if _blocked(d, head + back * n, ceiling):
			return t
		t = n
	return want


## Phase 77: the same between four walls and under a flat ceiling.
static func clear_in_room(r: Rect2, head: Vector3, back: Vector3, want: float, top: float = INF) -> float:
	var out: float = want
	for way: Array in [[head.x, back.x, r.position.x + WALL_CLEARANCE, r.end.x], [head.z, back.z, r.position.y + WALL_CLEARANCE, r.end.y], [head.y, back.y, 0.15, top]]:
		var go: float = float(way[1])
		if absf(go) > 0.0001:
			var limit: float = float(way[3]) - WALL_CLEARANCE if go > 0.0 else float(way[2])
			out = minf(out, (limit - float(way[0])) / go)
	return maxf(out, 0.0)


static func _blocked(d: DungeonGen, p: Vector3, ceiling: float = INF) -> bool:
	if p.y + WALL_CLEARANCE > ceiling:
		return true
	if p.y >= WALL_TOP + WALL_CLEARANCE or d.w <= 0:
		return false
	var x0: int = floori((p.x - WALL_CLEARANCE - d.origin.x) / d.cell)
	var x1: int = floori((p.x + WALL_CLEARANCE - d.origin.x) / d.cell)
	var z0: int = floori((p.z - WALL_CLEARANCE - d.origin.y) / d.cell)
	var z1: int = floori((p.z + WALL_CLEARANCE - d.origin.y) / d.cell)
	for z: int in range(z0, z1 + 1):
		for x: int in range(x0, x1 + 1):
			if d.solid_cell(x, z):
				return true
	return false
