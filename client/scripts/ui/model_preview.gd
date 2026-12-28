## A slowly turning 3D preview of a character for the select and create screens. show_character()
## rebuilds the model whenever race, gender, class or gear changes, and plays a short flourish (a swing,
## or a cast for spellcasters) so the animation set is visible too.
extends SubViewportContainer

const CharacterVisual := preload("res://scripts/world/character_visual.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const SPIN_SPEED: float = 0.6
const CASTERS: Array[String] = ["cleric", "druid", "shaman", "wizard", "magician", "necromancer", "enchanter"]

## What the preview currently shows ("" until the first show_character), for tests and the autotest.
var shown_key: String = ""
var visual: CharacterVisual

## Phase 75: looks at the face from near, which turns only a little to either side; else at the whole character.
var close_up: bool = false

var _cam: Camera3D
var _near: float = 0.0  # 0..1: how far the camera has come up
var _sway: float = 0.0
var _viewport: SubViewport
var _pivot: Node3D
var _flourish_in: float = 0.0
var _class_id: String = ""
var _who: String = ""  # shown_key without the look


func _init() -> void:
	stretch = true
	custom_minimum_size = Vector2(300, 400)
	_viewport = SubViewport.new()
	_viewport.own_world_3d = true
	_viewport.transparent_bg = true
	_viewport.msaa_3d = Viewport.MSAA_2X
	add_child(_viewport)
	var env: WorldEnvironment = WorldEnvironment.new()
	var e: Environment = Environment.new()
	e.background_mode = Environment.BG_CLEAR_COLOR
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color = Color(0.55, 0.5, 0.5)
	e.ambient_light_energy = 0.8
	env.environment = e
	_viewport.add_child(env)
	var sun: DirectionalLight3D = DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-40.0, 30.0, 0.0)
	sun.light_energy = 1.1
	_viewport.add_child(sun)
	var rim: DirectionalLight3D = DirectionalLight3D.new()
	rim.rotation_degrees = Vector3(-20.0, 200.0, 0.0)
	rim.light_energy = 0.5
	rim.light_color = Color(1.0, 0.7, 0.5)
	_viewport.add_child(rim)
	var cam: Camera3D = Camera3D.new()
	cam.fov = 38.0
	_cam = cam
	_aim()
	cam.current = true
	_viewport.add_child(cam)
	var floor_disc: MeshInstance3D = MeshInstance3D.new()
	var disc: CylinderMesh = CylinderMesh.new()
	disc.top_radius = 0.9
	disc.bottom_radius = 0.9
	disc.height = 0.04
	floor_disc.mesh = disc
	var fm: StandardMaterial3D = StandardMaterial3D.new()
	fm.albedo_color = Color(0.22, 0.16, 0.14)
	floor_disc.material_override = fm
	floor_disc.position.y = -0.02
	_viewport.add_child(floor_disc)
	_pivot = Node3D.new()
	_pivot.rotation.y = PI  # models face -Z; start turned toward the camera
	_viewport.add_child(_pivot)


## `equipment` (GEAR_SLOTS: item ids): what the character wears (Phase 73); null shows its class's usual things.
## `look` (Phase 75): its face, hair and colours (HeadMesh).
func show_character(race_id: String, gender: int, class_id: String, equipment: Variant = null, look: int = 0) -> void:
	var key: String = "%s/%d/%s" % [race_id, gender, class_id]
	if equipment is Dictionary:
		key += "/" + ",".join(VisualLibrary.GEAR_SLOTS.map(func(s: String) -> String: return str((equipment as Dictionary).get(s, ""))))
	var same: bool = key == _who
	_who = key
	if look != 0:
		key += "/#%x" % look
	if key == shown_key:
		return
	shown_key = key
	_class_id = class_id
	if visual != null:
		visual.queue_free()
	visual = CharacterVisual.new()
	visual.build(VisualLibrary.player_look(race_id, gender, class_id, equipment, look), 1.0)
	_pivot.add_child(visual)
	if same:  # another hairstyle: they go on turning as they were
		visual.step(0.01, 0.0, false, 0.0)
		return
	_pivot.rotation.y = PI
	_flourish_in = 0.6


func clear() -> void:
	shown_key = ""
	_who = ""
	if visual != null:
		visual.queue_free()
		visual = null


## Where the head is: up there on a Morrok, down here on a Tinkerling.
func _face_height() -> float:
	if visual == null or visual.skeleton() == null:
		return 1.6
	var sk: Skeleton3D = visual.skeleton()
	var b: int = sk.find_bone("Head")
	if b < 0:
		return 1.6
	return sk.get_bone_global_rest(b).origin.y * float(visual.get("_size")) + 0.09


func _aim() -> void:
	var t: float = smoothstep(0.0, 1.0, _near)
	var at: Vector3 = Vector3(0.0, 0.95, 0.0).lerp(Vector3(0.0, _face_height() - 0.06, 0.0), t)
	var eye: Vector3 = Vector3(0.0, 1.15, 3.4).lerp(Vector3(0.0, _face_height(), 1.05), t)
	_cam.transform = Transform3D(Basis.looking_at(at - eye, Vector3.UP), eye)


func _process(delta: float) -> void:
	var near: float = move_toward(_near, 1.0 if close_up else 0.0, delta * 2.5)
	if near != _near or close_up:
		_near = near
		_aim()
	if close_up:
		_sway += delta
		_pivot.rotation.y = lerp_angle(_pivot.rotation.y, PI + sin(_sway * 0.7) * 0.75, 1.0 - exp(-5.0 * delta))
	else:
		_sway = 0.0
		_pivot.rotation.y = wrapf(_pivot.rotation.y + delta * SPIN_SPEED, -PI, PI)
	if visual == null:
		return
	if _flourish_in > 0.0:
		_flourish_in -= delta
		if _flourish_in <= 0.0:
			if CASTERS.has(_class_id):
				visual.anim.trigger_cast_release(1.2)
			else:
				visual.anim.trigger_attack(1)
	visual.step(delta, 0.0, false, 0.0)
