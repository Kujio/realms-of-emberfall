## The player's own character: samples input at the server tick rate, predicts movement with
## the shared step rule, sends sequenced intents, and reconciles against server snapshots.
extends Node3D

const DeedMark := preload("res://scripts/world/deed_mark.gd")
const Proto := preload("res://scripts/net/protocol.gd")
const Movement := preload("res://scripts/world/movement.gd")
const CharacterVisual := preload("res://scripts/world/character_visual.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const Routes := preload("res://scripts/world/routes.gd")
const FACE_SECONDS: float = 4.0

const TURN_SPEED: float = 2.6
const MOUSE_SENSITIVITY: float = 0.005
const MAX_STEPS_PER_FRAME: int = 5
const SMOOTH_SNAP_DISTANCE: float = 3.0
## Phase 21: how many earlier inputs each MoveInput repeats (protocol MoveInput.recent, max 3).
const RECENT_INPUTS: int = 3

var input_enabled: bool = true
## Dead or stunned: the server ignores movement, so prediction must too.
var frozen: bool = false
## Phase 15: fleeing in fear: we run along flee_yaw (the server's heading) and the keys do nothing.
var fleeing: bool = false
var flee_yaw: float = 0.0
## Autotest helpers: walk in a circle, or walk to goto_point and stop goto_stop metres short.
var autopilot: bool = false
var goto_active: bool = false
var goto_point: Vector3 = Vector3.ZERO
var goto_stop: float = 2.0
var display_name: String = ""
var class_id: String = ""
var race: String = ""
var gender: int = 0
var chosen_look: int = 0  # Phase 75: face, hair and colours (HeadMesh)
## An illusion's race or model (empty = our own look).
var illusion_race: String = ""
var illusion_model: String = ""
## Phase 33: the mount we ride (a model id; empty on foot).
var mount_model: String = ""
var equipment: Variant = null  # {main_hand, off_hand, ranged} item ids worn; null until the first inventory
var visual: CharacterVisual

var run_speed: float = 7.0
var tick_dt: float = 0.05
var bounds: Rect2 = Rect2()
var ground_y: float = 0.0
## The zone's terrain and collision (Phase 6): prediction steps through the same rule as the server.
var geom: RefCounted = null  # ZoneGeom (zone_geom.gd)
const BODY_RADIUS: float = 0.4  # server zone.hpp kPlayerRadius
## Phase 33: the zone's roads (Routes.walk_roads) and the run speed they add (EnterWorldResult.road_speed_pct),
## which a fight or sneaking takes away (road_blocked, from PlayerStats). A fear's run gets nothing either.
var roads: Array[Dictionary] = []
var road_pct: float = 0.0
var road_blocked: bool = false

var sim_pos: Vector3 = Vector3.ZERO
var prev_sim_pos: Vector3 = Vector3.ZERO
var yaw: float = 0.0
var seq: int = 0
var last_ack: int = 0
var pending: Array[Dictionary] = []
var mouselook: bool = false

var _accum: float = 0.0
var _last_usec: int = 0
var _visual_offset: Vector3 = Vector3.ZERO
var _mouse_yaw: float = 0.0
var _speed: float = 0.0
var _backward: bool = false
var _face_target: WeakRef = null
var _face_until: float = 0.0
var _casting_at: WeakRef = null
var _now: float = 0.0
var _tag: Label3D
var title: String = ""  # what they go by after the name (Phase 61)
var deed_mark: int = 0  # what our deeds have earned (Phase 69)


## Our own name plate says what everyone else reads on it.
func go_by(new_title: String) -> void:
	title = new_title
	if _tag != null:
		_tag.text = display_name if title == "" else "%s %s" % [display_name, title]


## Phase 69: and shows the mark our deeds have earned.
func wear_mark(mark: int) -> void:
	deed_mark = mark
	if _tag != null:
		DeedMark.show_on(_tag, deed_mark)


func setup(info: Dictionary, char_name: String, char_class: String, char_race: String = "", char_gender: int = 0, char_look: int = 0) -> void:
	display_name = char_name
	class_id = char_class
	race = char_race
	gender = char_gender
	chosen_look = char_look
	run_speed = float(info["run_speed"])
	road_pct = float(info.get("road_speed_pct", 0.0))
	tick_dt = 1.0 / float(maxi(1, int(info["tick_rate"])))
	var min_x: float = float(info["min_x"])
	var min_z: float = float(info["min_z"])
	bounds = Rect2(min_x, min_z, float(info["max_x"]) - min_x, float(info["max_z"]) - min_z)
	ground_y = float(info["y"])
	sim_pos = Vector3(float(info["x"]), float(info["y"]), float(info["z"]))
	prev_sim_pos = sim_pos
	yaw = float(info["yaw"])
	position = sim_pos
	rotation.y = yaw


func _look() -> Dictionary:
	if illusion_model != "":
		return VisualLibrary.with_mount(VisualLibrary.mob_look(illusion_model), mount_model)
	return VisualLibrary.with_mount(VisualLibrary.player_look(illusion_race if illusion_race != "" else race, gender, class_id, equipment,
		chosen_look if illusion_race == "" or illusion_race == race else 0),
		mount_model)


## Phase 75: a barber has seen to us (EntityLook).
func set_chosen_look(to: int) -> void:
	if to == chosen_look:
		return
	chosen_look = to
	if visual != null:
		_rebuild_body()


## What we hold follows what we wear (from our Inventory and EntityEquipment).
func set_equipment(held: Dictionary) -> void:
	if equipment is Dictionary and equipment == held:
		return
	equipment = held
	if visual != null:
		_rebuild_body()


func _ready() -> void:
	visual = CharacterVisual.new()
	visual.name = "Visual"
	visual.build(_look(), 1.0)
	add_child(visual)
	_tag = Label3D.new()
	go_by(title)
	_tag.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	_tag.position = Vector3(0.0, visual.nameplate_height(), 0.0)
	_tag.font_size = 40
	_tag.outline_size = 10
	_tag.modulate = Color(1.0, 0.85, 0.35)
	_tag.no_depth_test = true
	add_child(_tag)
	DeedMark.show_on(_tag, deed_mark)


## Phase 38: where our own speech bubbles sit, just over our name tag.
func bubble_point() -> Vector3:
	if _tag == null or not is_inside_tree():
		return global_position + Vector3.UP * 2.2 if is_inside_tree() else position + Vector3.UP * 2.2
	return _tag.global_position + Vector3.UP * (0.48 if deed_mark > 0 else 0.2) * _tag.scale.y


func bubble_visible() -> bool:
	return is_inside_tree() and visible


func _unhandled_input(event: InputEvent) -> void:
	var mb: InputEventMouseButton = event as InputEventMouseButton
	if mb != null and mb.button_index == MOUSE_BUTTON_RIGHT and mb.pressed:
		_set_mouselook(true)
	var mm: InputEventMouseMotion = event as InputEventMouseMotion
	if mm != null and mouselook:
		_mouse_yaw -= mm.relative.x * MOUSE_SENSITIVITY


## Phase 18: the release is seen here, before any UI can swallow it (a button under the cursor would
## otherwise keep the mouse captured and hidden).
func _input(event: InputEvent) -> void:
	var mb: InputEventMouseButton = event as InputEventMouseButton
	if mb != null and mb.button_index == MOUSE_BUTTON_RIGHT and not mb.pressed and mouselook:
		_set_mouselook(false)


func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and mouselook:
		_set_mouselook(false)


## Leaving the world (a zone change, a disconnect, camping) never leaves the mouse captured.
func _exit_tree() -> void:
	if mouselook or Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		_set_mouselook(false)


func _set_mouselook(on: bool) -> void:
	mouselook = on
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED if on else Input.MOUSE_MODE_VISIBLE


func _process(_delta: float) -> void:
	# Pace the simulation from the wall clock, not the engine's (possibly smoothed) delta, so
	# the client always produces exactly one input per server tick of real time.
	var now: int = Time.get_ticks_usec()
	var delta: float = 0.0 if _last_usec == 0 else float(now - _last_usec) / 1000000.0
	_last_usec = now
	_accum += delta
	var steps: int = 0
	while _accum >= tick_dt and steps < MAX_STEPS_PER_FRAME:
		_accum -= tick_dt
		steps += 1
		_sim_step()
	if _accum > tick_dt:
		_accum = 0.0  # we fell far behind (hitch); drop the backlog instead of bursting inputs
	_visual_offset = _visual_offset.lerp(Vector3.ZERO, clampf(delta * 10.0, 0.0, 1.0))
	var alpha: float = clampf(_accum / tick_dt, 0.0, 1.0)
	position = prev_sim_pos.lerp(sim_pos, alpha) + _visual_offset
	rotation.y = yaw
	_animate(delta)


func _held(action: String) -> bool:
	return InputMap.has_action(action) and Input.is_action_pressed(action)


func _sim_step() -> void:
	var fwd: float = 0.0
	var strafe: float = 0.0
	var turn: float = 0.0
	if input_enabled:
		# Rebindable (Settings, Keys); the defaults are W/S/A/D, the arrows, and Q/E.
		if _held("move_forward"):
			fwd += 1.0
		if _held("move_back"):
			fwd -= 1.0
		if _held("turn_left"):
			if mouselook:
				strafe -= 1.0
			else:
				turn += 1.0
		if _held("turn_right"):
			if mouselook:
				strafe += 1.0
			else:
				turn -= 1.0
		if _held("strafe_left"):
			strafe -= 1.0
		if _held("strafe_right"):
			strafe += 1.0
	if autopilot:
		fwd = 1.0
		turn = 0.6
	if goto_active:
		var to: Vector3 = goto_point - sim_pos
		to.y = 0.0
		var dist: float = to.length()
		strafe = 0.0
		turn = 0.0
		fwd = 0.0
		if dist > 0.05:
			yaw = atan2(-to.x, -to.z)
		if dist > goto_stop + 0.05:
			fwd = minf(1.0, (dist - goto_stop) / (run_speed * tick_dt))
	if frozen:
		fwd = 0.0
		strafe = 0.0
		turn = 0.0
	if fleeing:
		fwd = 1.0
		strafe = 0.0
		turn = 0.0
		_mouse_yaw = 0.0
		yaw = flee_yaw
	yaw = wrapf(yaw + turn * TURN_SPEED * tick_dt + _mouse_yaw, -PI, PI)
	_mouse_yaw = 0.0

	var dir: Vector3 = Movement.forward(yaw) * fwd + Movement.right(yaw) * strafe
	if dir.length_squared() > 1.0:
		dir = dir.normalized()
	prev_sim_pos = sim_pos
	sim_pos = _step(sim_pos, dir.x, dir.z)
	seq += 1
	var recent: Array = _recent_inputs(seq)
	pending.append({"seq": seq, "mx": dir.x, "mz": dir.z, "yaw": yaw})
	if pending.size() > 256:
		pending.pop_front()
	Net.send(Proto.encode_move_input({
		"seq": seq, "move_x": dir.x, "move_z": dir.z, "yaw": yaw,
		"pred_x": sim_pos.x, "pred_y": sim_pos.y, "pred_z": sim_pos.z,
		"recent": recent,
	}))


## Phase 21: the unacknowledged inputs sent just before `this_seq`, newest first (this_seq - 1, - 2, ...), at
## most RECENT_INPUTS. Each MoveInput repeats them so the server can step one whose packet was lost.
func _recent_inputs(this_seq: int) -> Array:
	var out: Array = []
	var k: int = pending.size() - 1
	while k >= 0 and out.size() < RECENT_INPUTS:
		var e: Dictionary = pending[k]
		if int(e["seq"]) != this_seq - 1 - out.size():
			break
		out.append({"move_x": float(e["mx"]), "move_z": float(e["mz"]), "yaw": float(e["yaw"])})
		k -= 1
	return out


func _step(p: Vector3, mx: float, mz: float) -> Vector3:
	var speed: float = run_speed * road_factor(p)
	if geom != null:
		return geom.call("step", p, mx, mz, speed, tick_dt, bounds, BODY_RADIUS) as Vector3
	return Movement.step(p, mx, mz, speed, tick_dt, bounds, ground_y)


## Phase 33: how much faster a step from `p` goes for the road under it (the server's rule, zone.cpp).
func road_factor(p: Vector3) -> float:
	return Routes.step_factor(roads, p.x, p.z, road_blocked, fleeing, road_pct)


## Rewind to the server's authoritative position at `ack`, replay unacknowledged inputs,
## and absorb any error into a decaying visual offset so the camera doesn't jump.
func reconcile(ack: int, server_pos: Vector3, hard: bool) -> void:
	if not hard and ack < last_ack:
		return
	last_ack = maxi(last_ack, ack)
	while pending.size() > 0 and int(pending[0]["seq"]) <= ack:
		pending.pop_front()
	var p: Vector3 = server_pos
	for inp: Dictionary in pending:
		p = _step(p, float(inp["mx"]), float(inp["mz"]))
	var err: Vector3 = p - sim_pos
	if hard or err.length() > 0.01:
		if not hard and err.length() < SMOOTH_SNAP_DISTANCE:
			_visual_offset -= err
		else:
			_visual_offset = Vector3.ZERO
		sim_pos = p
		prev_sim_pos += err


# ------------------------------------------------------------------------------ animation

## Server state for the animation machine (PlayerStats flags; world.gd calls this).
## Our own EntitySpawn (an illusion started or ended): rebuild the body if the look changed.
func apply_spawn_look(spawn: Dictionary) -> void:
	var new_race: String = str(spawn.get("race", race))
	var new_model: String = str(spawn.get("model", ""))
	var new_mount: String = str(spawn.get("mount", ""))
	var r: String = new_race if new_race != race else ""
	if r == illusion_race and new_model == illusion_model and new_mount == mount_model:
		return
	illusion_race = r
	illusion_model = new_model
	mount_model = new_mount
	if visual == null:
		return
	_rebuild_body()


func _rebuild_body() -> void:
	var old: CharacterVisual = visual
	remove_child(old)
	visual = CharacterVisual.new()
	visual.name = "Visual"
	visual.build(_look(), 1.0)
	add_child(visual)
	visual.carry_state_from(old)  # a chest piece moved mid-cast keeps the cast going
	old.queue_free()
	move_child(visual, 0)
	if _tag != null:
		_tag.position = Vector3(0.0, visual.nameplate_height(), 0.0)


## Feigning lies us down; hiding draws us faintly. Called every frame: the meshes are walked only when the
## hidden state changes or the body was rebuilt (a new visual), not each time (Phase 20, audit low).
func set_flags2(f2: int) -> void:
	feigned = (f2 & 1) != 0
	var faint: bool = (f2 & 2) != 0
	if visual == null or (faint == _faint and visual == _faint_visual):
		return
	_faint = faint
	_faint_visual = visual
	for n: Node in visual.find_children("*", "GeometryInstance3D", true, false):
		(n as GeometryInstance3D).transparency = 0.6 if faint else 0.0


var feigned: bool = false
var _faint: bool = false
var _faint_visual: Node = null  # the visual the faintness was last applied to


func set_state_flags(dead: bool, sitting: bool, stunned: bool, in_combat: bool) -> void:
	if visual == null:
		return
	visual.anim.set_dead(dead or feigned, false)
	visual.anim.sitting = sitting
	visual.anim.stunned = stunned
	visual.anim.in_combat = in_combat


func on_attack(target: Node3D, ability: bool) -> void:
	_face(target)
	if visual != null:
		visual.anim.trigger_attack(2 if ability else 0)


func on_hit() -> void:
	if visual != null:
		visual.anim.trigger_hit()


## Phase 52: it said a line: it nods and gestures for about as long as the line takes to say.
func on_speak(text: String) -> void:
	if visual != null:
		visual.talk(CharacterVisual.talk_seconds(text))


## Phase 16: a spell cast and work at a station both show the casting pose; each ends only its own share.
var _spell_casting: bool = false
var _working: bool = false


func _sync_casting_pose() -> void:
	if visual != null:
		visual.anim.casting = _spell_casting or _working


func on_cast_start(target: Node3D) -> void:
	_spell_casting = true
	_sync_casting_pose()
	_casting_at = weakref(target) if target != null and target != self else null


## Phase 16: working at a crafting station (the combine's progress bar runs): the hands move as in a cast.
func set_working(on: bool) -> void:
	_working = on
	_sync_casting_pose()


func on_cast_end(success: bool, instant: bool) -> void:
	_spell_casting = false
	_sync_casting_pose()
	if visual != null:
		if success and instant:
			visual.anim.trigger_cast_release()
	var t: Node3D = _casting_at.get_ref() as Node3D if _casting_at != null else null
	if success and t != null:
		_face(t)
	_casting_at = null


func _face(target: Node3D) -> void:
	if target == null or target == self:
		return
	_face_target = weakref(target)
	_face_until = _now + FACE_SECONDS


func _face_yaw() -> float:
	var t: Node3D = _casting_at.get_ref() as Node3D if _casting_at != null else null
	if t == null and _face_target != null and _now < _face_until:
		t = _face_target.get_ref() as Node3D
	if t == null or not is_instance_valid(t):
		return NAN
	var d: Vector3 = t.global_position - global_position
	if Vector2(d.x, d.z).length() < 0.05:
		return NAN
	return atan2(-d.x, -d.z)


## Speed comes from the predicted simulation (one step per tick), not the smoothed render position.
func _animate(delta: float) -> void:
	_now += delta
	if visual == null or delta <= 0.0:
		return
	var v: Vector3 = (sim_pos - prev_sim_pos) / tick_dt
	v.y = 0.0
	var inst: float = v.length()
	if inst > 40.0:
		inst = 0.0
	_speed = lerpf(_speed, inst, 1.0 - exp(-delta * 12.0))
	_backward = inst > 0.3 and v.normalized().dot(Movement.forward(yaw)) < -0.3
	var was_changing: bool = visual.height_changing()  # so the step that ends a hop still moves the tag
	visual.step(delta, _speed, _backward, rotation.y, _face_yaw())
	if _tag != null and (was_changing or visual.height_changing()):  # Phase 35: riding, the tag rides with the seat
		_tag.position.y = visual.nameplate_height()
