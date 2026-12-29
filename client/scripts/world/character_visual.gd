## The visible body of a character or creature: a glTF/GLB model from content (or the model's
## placeholder shape when the file is missing), with material tints, swappable parts, items on
## skeleton attachment points, an animation state machine driven by server state, playback speed
## matched to ground speed, and smooth turning. Everything comes from res://data/visuals.json, so
## swapping a model is a content edit (see docs/MODELS.md).
extends Node3D

const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const ArmorMesh := preload("res://scripts/world/armor_mesh.gd")
const HeadMesh := preload("res://scripts/world/head_mesh.gd")
const CrestPatch := preload("res://scripts/world/crest_patch.gd")
const AnimState := preload("res://scripts/world/anim_state.gd")

const TURN_RATE: float = 12.0  # exponential turn smoothing (1/s)
const FACE_MAX_SPEED: float = 0.5  # m/s: above this, face the way we move, not the target
## Where held items sit on a placeholder body (no skeleton), in the placeholder's own frame (-Z forward).
const PLACEHOLDER_POINTS: Dictionary = {
	"main_hand": Vector3(-0.48, 0.95, -0.12), "off_hand": Vector3(0.5, 1.05, -0.05),
	"off_hand_held": Vector3(0.48, 0.95, -0.12), "back": Vector3(0.0, 1.3, 0.42), "head": Vector3(0.0, 1.95, 0.0),
	"carry": Vector3(0.0, 1.05, -0.42),
}
const LOW_PLACEHOLDER_POINTS: Dictionary = {"head": Vector3(0.0, 0.95, -0.7), "back": Vector3(0.0, 0.95, 0.0), "carry": Vector3(0.0, 0.95, 0.0)}
## Phase 43: where a model holds something carried in both arms when it names no "carry" attachment point: against
## the chest, from the Mixamo-named Spine2 bone (tools/visual_checks.py CARRY_BONE); the arms go round it.
const CARRY_DEFAULT: Dictionary = {"bone": "Spine2", "position": [0.0, -0.08, 0.3]}

## Process-wide counters for the autotest report and the client tests.
static var stats: Dictionary = {"models": 0, "placeholders": 0, "attachments": 0, "missing_clips": 0}
static var states_seen: Dictionary = {}
static var _tint_cache: Dictionary = {}

var look: Dictionary = {}
var model_def: Dictionary = {}
var anim: AnimState = AnimState.new()
var entity_scale: float = 1.0
var is_placeholder: bool = true
var placeholder_shape: String = "upright"
## Attachment holders by slot (main_hand, off_hand, back, head).
var attached: Dictionary = {}
## The resolved state now playing (after fallbacks), for tests and the autotest.
var playing: String = ""

var _body: Node3D
var _instance: Node3D
var _player: AnimationPlayer
var _skeleton: Skeleton3D
var _clips: Dictionary = {}  # resolved standard state -> {clip, ground_speed, loop}
var _blend: float = 0.15
var _played_serial: int = -1
var _vis_yaw: float = 0.0
var _yaw_ready: bool = false
var _size: float = 1.0
var _base_scale: Vector3 = Vector3.ONE
var _base_yaw: float = 0.0
var _phase: float = 0.0
var _oneshot_t: float = 0.0
var _proc_serial: int = -1
var _death_t: float = 0.0
var _sit_t: float = 0.0
var _time: float = 0.0


## Build from a look (VisualLibrary.player_look / mob_look) at an entity scale.
## Level of detail (Phase 9; the graphics quality sets these): within lod_full metres of the camera a
## character animates every frame, within twice that every second frame, farther every fourth; past
## lod_far other characters are not drawn or animated at all (set_distance, from RemoteEntity).
static var lod_full: float = 25.0
static var lod_far: float = 90.0
var lod_step: int = 1
var _lod_frame: int = 0
var _lod_acc: float = 0.0
var _armor: MeshInstance3D = null  # Phase 72: the worn pieces, one mesh
var _head: MeshInstance3D = null  # Phase 75: the head that was chosen
var _on_head: Dictionary = {}  # and whose it is, for what is worn on it
var _armor_plain: bool = false
var crest: int = 0  # Phase 77: their guild's, on the back of the cloak
var _patch: MeshInstance3D = null
var _cloak: Array[int] = []  # Phase 73: the two bones a cloak hangs from (none: no cloak)
var _cloak_at: Array[float] = [0.0, 0.0]  # how far back each leans, radians
var _cloak_long: float = 1.0  # from the lower bone to the ground, standing
var _cloak_time: float = 0.0
var _cloak_speed: float = 0.0
var _casting: bool = true
## Phase 33: a ridden mount (look["mount"], a mob look) drawn under the rider, who sits in its saddle.
## MOUNT_HEIGHT: how tall a mount is drawn (its nameplate height, metres), whatever its size as a creature (Phase 35:
## a model's "mount_scale" draws a ridden one larger than that height says).
## Phase 35: the seat. A model's "seat" in content/models.json is [z, y]: where on the drawn mount's back the rider
## sits (metres; z along its body, + toward the tail; y the height of its back there). SEAT: the seat of a model with
## none. Each frame the rider's hips (in the sitting pose) are measured and the body lifted, and the mount slid along,
## so the rider's seat lands there: every race and size sits on the mount's back, none above it or sunk into it.
## SEAT_DEPTH: how far below the hip joint a seat is, as a share of the rider's height.
const MOUNT_HEIGHT: float = 1.75
const SEAT: Vector2 = Vector2(0.0, 1.1)
const SEAT_DEPTH: float = 0.05
var mount: Node3D = null  # a CharacterVisual
## Phase 50: a mount for sale (look["at_rail"]): no rider, its tack on, tied by the reins to the rail RAIL_AHEAD of its
## middle and RAIL_HIGH up (tools/gen_world.py stands it there; the rail is the mount_pen prop's).
const RailManners := preload("res://scripts/world/rail_manners.gd")
const RAIL_AHEAD: float = RailManners.RAIL_AHEAD
const RAIL_HIGH: float = 1.05
var _at_rail: bool = false
var manners: RailManners = null  # Phase 56: what it does there (drinks, is brushed, looks at who comes), null elsewhere
var _manners_ready: bool = false
var _rail_moved: Transform3D = Transform3D.IDENTITY  # where that has taken it from where it is tied
## Phase 58: a mount ridden, its rider standing still: after STILL_AFTER seconds it looks about now and then (at a spot
## picked LOOK_PICK seconds apart, somewhere in front or to the side), and every SHAKE_EVERY seconds shakes itself.
## RailManners does the looking and the shaking, as it does for a mount at the rail (nobody there to drink or brush).
var ridden_manners: RailManners = null
var rider_still: bool = false  # the rider says so each frame (standing, not fighting)
var _ridden_ready: bool = false
var _still_for: float = 0.0
var _look_pick: float = 0.0
var _shake_in: float = 0.0
var _looking_at: Vector3 = Vector3(INF, INF, INF)
const STILL_AFTER: float = 2.0
const LOOK_PICK := Vector2(4.0, 9.0)
const LOOK_SPOT := Vector2(2.5, 5.0)  # metres off
const LOOK_SIDE: float = 1.15  # radians round, at most
const SHAKE_EVERY := Vector2(14.0, 30.0)
var _ride_lift: float = 0.0
var _seat: Vector2 = SEAT
## Phase 35: riding astride. After the clips have posed the body (the sitting clip), each thigh is turned to hang
## down and out along the mount's flank and each shin to hang below it (rigs whose legs carry Mixamo names; any
## other keeps the sitting clip). ASTRIDE_THIGH/SHIN: outward, forward and down shares of each bone's direction.
const ASTRIDE_THIGH: Vector3 = Vector3(0.55, 0.45, 0.70)
const ASTRIDE_SHIN: Vector3 = Vector3(0.12, -0.12, 1.0)
## Phase 45: on a broad back the legs go out over it rather than down through it: these shares on a mount as broad as
## BROAD_HALF (the widest half width of its saddle cloth, metres), the ones above at NARROW_HALF and under.
const BROAD_THIGH: Vector3 = Vector3(1.0, 0.3, 0.15)
const BROAD_SHIN: Vector3 = Vector3(0.25, -0.08, 1.0)
const NARROW_HALF: float = 0.28
const BROAD_HALF: float = 0.5
var _broad: float = 0.0  # 0 a narrow back .. 1 a broad one
const WARE_DISTANCE: float = 45.0  # Phase 49: how far off the goods on a tray are drawn
const SOLE_AT: float = 0.85  # Phase 49: where a stirrup's tread is, from the ankle (0) to the ball of the foot (1)
const LEG_BONES: Array = [["LeftUpLeg", "LeftLeg", "LeftFoot"], ["RightUpLeg", "RightLeg", "RightFoot"]]
var _legs: Array = []  # [thigh, shin, foot] bone indices per leg
var _hips: int = -1
## Phase 35: getting on and off. A rider hops up into the saddle as the mount appears (it grows into place), and
## hops down as it goes (it shrinks away); only when the look changes, never for someone who comes into view
## already riding.
const HOP_SECONDS: float = 0.45
var _hop_t: float = 1.0
var _hop_down: bool = false
var _hop_from: float = 0.0
var _leaving: Node3D = null  # the mount being got off, shrinking away
var _leaving_from: float = 1.0  # its size when it started to go (it may not have finished growing in)
## Phase 42: in the saddle. The mount's stride moves the rider: each frame the place on its back where they sit is
## measured (how far its body bone nearest the seat has moved from the bind pose the seat was measured in, Phase 45),
## and the rider goes with it. A mount with no skeleton (a placeholder) is followed the same way through its body, which
## bobs as it runs. The rider leans into the ride with speed (LEAN_RUN radians at RUN_SPEED and over, shared
## by the spine bones) and holds the reins: each upper arm hangs down and a little forward, each forearm reaches
## forward and in (REINS_ARM / REINS_FOREARM: outward, forward and down shares, as ASTRIDE_THIGH's).
const RUN_SPEED: float = 6.0
const LEAN_RUN: float = 0.22
const REINS_ARM: Vector3 = Vector3(0.15, 0.35, 0.92)
const REINS_FOREARM: Vector3 = Vector3(-0.5, 0.85, 0.2)
## Phase 43: carrying something home in both arms: upper arms down and forward, forearms forward and in under it.
const CARRY_ARM: Vector3 = Vector3(0.3, 0.45, 0.84)
const CARRY_FOREARM: Vector3 = Vector3(-0.55, 0.8, -0.1)
## Phase 47: or by its sides (a visual's "grip": "sides", a hawker's tray): forearms straight out, a hand at each side.
const TRAY_ARM: Vector3 = Vector3(0.42, 0.12, 0.9)
const TRAY_FOREARM: Vector3 = Vector3(0.0, 0.97, 0.2)
## Phase 51: or a small thing (one of a hawker's goods, slot "ware", just bought) in both hands in front of it: upper
## arms hanging, forearms level, forward and in to it. WARE_AT: where it is from the chest (Spine2), in this node's
## own frame (forward is -Z), whatever way the animation turns the chest.
const HANDS_ARM: Vector3 = Vector3(0.12, 0.22, 0.97)
const HANDS_FOREARM: Vector3 = Vector3(-0.5, 0.85, 0.0)
const WARE_AT: Vector3 = Vector3(0.0, -0.2, -0.32)
const ARM_BONES: Array = [["LeftArm", "LeftForeArm", "LeftHand"], ["RightArm", "RightForeArm", "RightHand"]]
## Phase 48: sitting on something (`perch`: how high its top is above this entity; NAN = on the ground): thighs out in
## front, shins down to the ground, hands on the knees. The body is lifted, and moved, so the seat is on the middle of it
## (SEAT_BACK behind), over PERCH_SECONDS. A rig without these bones sits up there as it does on the ground.
const PERCH_THIGH: Vector3 = Vector3(0.3, 0.95, 0.12)
const PERCH_SHIN: Vector3 = Vector3(0.05, -0.1, 1.0)
const PERCH_ARM: Vector3 = Vector3(0.28, 0.4, 0.87)
const PERCH_FOREARM: Vector3 = Vector3(-0.08, 0.86, 0.5)
const PERCH_SECONDS: float = 0.35
const SEAT_BACK: float = 0.06
var perch: float = NAN
## Phase 48: `busy`: a camp's member at work on what lies before it: bent over it, both hands down at it and never
## still. (can_be_busy: the rig has the arms for it.) It bends and straightens over BUSY_SECONDS.
const BUSY_ARM: Vector3 = Vector3(0.12, 0.62, 0.78)
const BUSY_FOREARM: Vector3 = Vector3(-0.3, 0.75, 0.6)
const BUSY_LEAN: float = 0.42
const BUSY_SECONDS: float = 0.4
const BUSY_REACH: float = 0.28  # how far each hand moves, up and down by turns
const BUSY_RATE: float = 5.5  # radians a second
var busy: bool = false
var _busy_t: float = 0.0
## Phase 54: a thing held in one hand (a visual's "grip": "hang", a bucket by its bail; "tool", a groom's brush; both at
## attach_point main_hand): the arms swing as they will, a bucket hanging plumb and a brush held upright, bristles ahead.
## At work: a bucket held out in both hands and tipped to pour, POUR_TIP; a brush stroked up and down a beast's head
## (BRUSH_*), the other hand on its neck, with less of a bend.
const POUR_ARM: Vector3 = Vector3(0.12, 0.72, 0.68)
const POUR_FOREARM: Vector3 = Vector3(-0.4, 0.85, 0.35)
const POUR_TIP: float = 1.0
const BRUSH_LEAN: float = 0.12
const BRUSH_ARM: Vector3 = Vector3(0.18, 0.8, 0.45)  # (a beast's head at the rail is about chest high)
const BRUSH_FOREARM: Vector3 = Vector3(-0.25, 0.95, 0.0)
const BRUSH_REACH: float = 0.4  # how far the forearm moves up and down with each stroke
const BRUSH_RATE: float = 4.0  # radians a second
const STEADY_ARM: Vector3 = Vector3(0.25, 0.85, 0.4)  # the free hand, on the beast's neck
const STEADY_FOREARM: Vector3 = Vector3(-0.15, 0.95, 0.1)
## Phase 55: a supper's portion (grip "food", at main_hand), eaten sitting at a camp's seat: held up in front of the chest
## and brought to the mouth every EAT_EVERY seconds (EAT_BITE seconds there and back), held upright all the while.
const EAT_REST_ARM: Vector3 = Vector3(0.22, 0.4, 0.89)
const EAT_REST_FOREARM: Vector3 = Vector3(-0.1, 0.95, -0.3)
const EAT_MOUTH_ARM: Vector3 = Vector3(0.05, 0.75, 0.66)
const EAT_MOUTH_FOREARM: Vector3 = Vector3(-0.6, -0.1, -0.79)
const EAT_EVERY: float = 3.4
const EAT_BITE: float = 1.2
## Phase 58: a smith's and a washer's things, held in one hand the same way. At work: a hammer (grip "hammer") raised and
## brought down on the anvil every HAMMER_EVERY seconds, the other hand low on the work; tongs ("tongs") held out low in
## both hands, into the coals or the tub, stirring a little; a washboard ("scrub") down in the tub in both hands, the
## washing rubbed up and down it; the washing ("linen") held up in both hands to the line, pegged out a little at a time.
const HAMMER_ARM: Vector3 = Vector3(0.2, 0.6, 0.6)
const HAMMER_UP: Vector3 = Vector3(-0.1, 0.35, -0.93)  # the forearm, raised
const HAMMER_DOWN: Vector3 = Vector3(-0.2, 0.92, 0.33)  # and at the blow
const HAMMER_EVERY: float = 0.95
const HAMMER_TILT: Vector2 = Vector2(-0.3, 1.4)  # the hammer's tilt ahead (raised, at the blow); hanging head down, HANG_TILT
const HANG_TILT: float = 2.6
const HOLD_ARM: Vector3 = Vector3(0.25, 0.75, 0.6)  # the other hand, on the work
const HOLD_FOREARM: Vector3 = Vector3(-0.2, 0.95, 0.2)
const TONGS_ARM: Vector3 = Vector3(0.12, 0.7, 0.7)
const TONGS_FOREARM: Vector3 = Vector3(-0.35, 0.9, 0.25)
const TONGS_TILT: Vector2 = Vector2(1.3, 0.5)  # their tilt down (carried, at work)
const TONGS_STIR: float = 0.12
const SCRUB_ARM: Vector3 = Vector3(0.15, 0.6, 0.78)
const SCRUB_FOREARM: Vector3 = Vector3(-0.3, 0.8, 0.5)
const SCRUB_REACH: float = 0.3
const SCRUB_RATE: float = 7.0
const SCRUB_TILT: float = -1.1  # the board, its foot ahead in the tub
const LINE_ARM: Vector3 = Vector3(0.12, 0.55, -0.83)
const LINE_FOREARM: Vector3 = Vector3(0.0, 0.5, -0.87)
const LINE_BOB: float = 0.12
const LINE_RATE: float = 2.2
const ONE_HAND_GRIPS: Array = ["hang", "tool", "food", "hammer", "tongs", "scrub", "linen"]
var _perch_t: float = 0.0
var _perch_lift: float = 0.0
var _perch_shift: Vector3 = Vector3.ZERO
const SPINE_BONES: Array = ["Spine", "Spine1", "Spine2", "Chest"]  # ("Chest": our own creatures' name for the last)
const CLOAK_CLEAR: float = 0.13  # how far a cloak keeps from the bones of a leg, of its lower bone's height
const CLOAK_LAID: float = 0.1  # how much the hem of a cloak lies higher than its neck, under the dead
const OVER_CLOAK: float = 0.09  # what is slung on the back hangs outside the cloak, in metres on a man-sized body
const CLOAK_ASTRIDE: float = 0.95  # how far back it lies over a mount
const ARMOR_PLAIN: float = 14.0  # metres from the camera past which armour is drawn without its smallest parts
const ARMOR_SHADOW: float = 10.0  # metres from the camera within which worn armour casts a shadow of its own
const BACK_BONES: Array = ["hips", "spine", "chest", "pelvis", "body", "root"]  # (a mount's bones, by part of the name)
var _weapon_shown: bool = true
var _arms: Array = []  # [upper arm, forearm, hand] bone indices per arm
var _spine: Array[int] = []
var _grip: String = ""  # Phase 47: how it holds what it carries ("" in its arms, "sides" a tray, Phase 51: "hands")
var _back_bone: int = -2  # the mount's bone under the seat (-2: not looked for yet, -1: none)
var _back_y: float = NAN  # the height of its back under the rider now (this entity's space)
var _ride_bob: float = 0.0  # how far that place has moved from where the seat was measured: up, and along the mount
var _ride_slide: float = 0.0
## Phase 45: the saddle, girth, bridle and reins on the mount (MountTack; null without one).
const MountTack := preload("res://scripts/world/mount_tack.gd")
var _tack: Node3D = null
var _head_bone: int = -2  # the mount's bone its bridle is on
var _lean: float = 0.0
## The spine's own pose before the lean (bone -> Quaternion), and what the lean last set it to: a clip that does not
## key the spine leaves the leaned pose in place, so each frame leans from the clip's pose, never from last frame's.
var _spine_base: Dictionary = {}
var _spine_set: Dictionary = {}

func build(a_look: Dictionary, a_entity_scale: float = 1.0) -> void:
	look = a_look
	model_def = look.get("model", {}) as Dictionary
	entity_scale = clampf(a_entity_scale, 0.05, 20.0)
	_at_rail = bool(look.get("at_rail", false))
	if _at_rail:  # Phase 50: the size it is ridden at, whatever its size as a creature
		entity_scale = mount_size(model_def)
	var look_scale: Vector3 = look.get("scale", Vector3.ONE)
	_body = Node3D.new()
	_body.name = "Body"
	add_child(_body)
	_base_scale = look_scale * float(model_def.get("scale", 1.0)) * entity_scale
	_size = _base_scale.y
	_body.scale = _base_scale
	var ph: Dictionary = model_def.get("placeholder", {}) as Dictionary
	placeholder_shape = str(ph.get("shape", "upright"))
	var ps: PackedScene = VisualLibrary.load_scene(str(model_def.get("scene", "")))
	if ps != null:
		_instance = ps.instantiate() as Node3D
	if _instance != null:
		is_placeholder = false
		_base_yaw = deg_to_rad(float(model_def.get("yaw_offset_deg", 0.0)))
		_body.add_child(_instance)
		_setup_model()
		stats["models"] = int(stats["models"]) + 1
	else:
		is_placeholder = true
		_base_yaw = 0.0
		_build_placeholder(ph)
		stats["placeholders"] = int(stats["placeholders"]) + 1
	_body.rotation.y = _base_yaw
	var held: Dictionary = look.get("held", {}) as Dictionary
	for slot: String in held.keys():
		attach(slot, held[slot] as Dictionary)
	var ride: Variant = look.get("mount")
	if ride is Dictionary and not (ride as Dictionary).is_empty():
		_build_mount(ride as Dictionary)
	elif _at_rail:
		_read_seat(model_def)
		if not is_placeholder:
			_tack = MountTack.make(model_def, _seat, MountTack.RIDER_HEIGHT)
			if _tack != null:
				add_child(_tack)
			manners = RailManners.new()


func _build_mount(ride: Dictionary) -> void:
	var m: Node3D = (get_script() as GDScript).new() as Node3D
	m.name = "Mount"
	var md: Dictionary = ride.get("model", {}) as Dictionary
	m.call("build", ride, mount_size(md))
	add_child(m)
	mount = m
	if not bool(m.get("is_placeholder")):
		m.set("ridden_manners", RailManners.new())  # Phase 58
	_read_seat(md)
	if not bool(m.get("is_placeholder")):
		_tack = MountTack.make(md, _seat, _rider_height())  # Phase 45
		if _tack != null:
			m.add_child(_tack)
			_broad = clampf(inverse_lerp(NARROW_HALF, BROAD_HALF, float(_tack.call("half_width"))), 0.0, 1.0)
	# Until the first pose is measured: a seated body's hips stand about a quarter of its height above its feet.
	_ride_lift = _seat.y + (SEAT_DEPTH - 0.26) * _rider_height()


## The scale a model is drawn at as a mount.
static func mount_size(md: Dictionary) -> float:
	var plate: float = maxf(0.2, float(md.get("nameplate_height", 1.5)))
	# Phase 35: "mount_scale" grows a mount whose nameplate stands far above its body (a spider's long legs).
	return MOUNT_HEIGHT / plate * clampf(float(md.get("mount_scale", 1.0)), 0.5, 4.0)


func _read_seat(md: Dictionary) -> void:
	var seat: Variant = md.get("seat")
	if seat is Array and (seat as Array).size() == 2:
		_seat = Vector2(clampf(float(seat[0]), -1.5, 1.5), clampf(float(seat[1]), 0.2, 2.6))


## The mount its tack is on: the one ridden, or (Phase 50) this one, waiting at the rail.
func _tacked() -> Node3D:
	return mount if mount != null else self


## Takes over what `old` was doing (casting, sitting, dead, stunned, in combat) and how faint it was
## drawn (hidden), so swapping the body (a new outfit, an illusion) does not interrupt the entity.
func carry_state_from(old: Node3D) -> void:
	if old != null and old.get("crest") is int:
		set_crest(int(old.get("crest")))  # (before how faint they are is handed on)
	var oa: Variant = old.get("anim") if old != null else null
	if not oa is RefCounted:
		return
	var o: RefCounted = oa as RefCounted
	anim.set_dead(bool(o.get("dead")), true)
	anim.sitting = bool(o.get("sitting"))
	anim.stunned = bool(o.get("stunned"))
	anim.in_combat = bool(o.get("in_combat"))
	anim.casting = bool(o.get("casting"))
	_carry_ride_from(old)
	var talking: Variant = old.get("_talk_left")  # Phase 52: a line half said goes on being said
	if talking is float:
		_talk_left = talking as float
	var faint: float = 0.0
	for n: Node in old.find_children("*", "GeometryInstance3D", true, false):
		faint = maxf(faint, (n as GeometryInstance3D).transparency)
	if faint > 0.0:
		for n: Node in find_children("*", "GeometryInstance3D", true, false):
			(n as GeometryInstance3D).transparency = faint


## The drawn height in metres, from the model's nameplate height (which sits a little above its head).
func _visible_height() -> float:
	return maxf(0.1, nameplate_height() * 0.8)


func nameplate_height() -> float:
	var look_scale: Vector3 = look.get("scale", Vector3.ONE)
	return float(model_def.get("nameplate_height", 2.2)) * look_scale.y * entity_scale + ride_lift()


## Phase 35: whether the drawn height moves from frame to frame (riding, or hopping on or off), so a name tag
## above it needs moving with it.
func height_changing() -> bool:
	return mount != null or hopping()


func collision_radius() -> float:
	var look_scale: Vector3 = look.get("scale", Vector3.ONE)
	return float(model_def.get("collision_radius", 0.5)) * maxf(look_scale.x, look_scale.z) * entity_scale


func has_clip_for(state: String) -> bool:
	return _clips.has(state)


func skeleton() -> Skeleton3D:
	return _skeleton


func model_instance() -> Node3D:
	return _instance


# ------------------------------------------------------------------------------ model setup

func _setup_model() -> void:
	var players: Array[Node] = _instance.find_children("*", "AnimationPlayer", true, false)
	_player = players[0] as AnimationPlayer if players.size() > 0 else null
	if _player != null:
		_player.callback_mode_process = AnimationMixer.ANIMATION_CALLBACK_MODE_PROCESS_MANUAL  # step() advances it
	var skels: Array[Node] = _instance.find_children("*", "Skeleton3D", true, false)
	_skeleton = skels[0] as Skeleton3D if skels.size() > 0 else null
	if _skeleton != null:
		_hips = _skeleton.find_bone("Hips")
		for names: Array in LEG_BONES:
			var leg: Array = [_skeleton.find_bone(str(names[0])), _skeleton.find_bone(str(names[1])), _skeleton.find_bone(str(names[2]))]
			if not leg.has(-1):
				_legs.append(leg)
		for names: Array in ARM_BONES:
			var arm: Array = [_skeleton.find_bone(str(names[0])), _skeleton.find_bone(str(names[1])), _skeleton.find_bone(str(names[2]))]
			if not arm.has(-1):
				_arms.append(arm)
		for n: String in SPINE_BONES:
			var b: int = _skeleton.find_bone(n)
			if b >= 0:
				_spine.append(b)
		var head_at: Variant = (model_def.get("attachments", {}) as Dictionary).get("head", {})  # ({"bone": ...}, or the bone's name)
		_talk_head = _skeleton.find_bone(str((head_at as Dictionary).get("bone", "Head")) if head_at is Dictionary else str(head_at))
		if _talk_head < 0:
			_talk_head = _skeleton.find_bone("Head")
	_apply_parts()
	var head: Dictionary = look.get("head", {}) as Dictionary
	var chosen: bool = not head.is_empty() and HeadMesh.behead(str(model_def.get("id", "")), _instance, str(head["people"]), int(head["look"]))
	if bool(model_def.get("vertex_colors", false)):
		_use_vertex_colors()
	_apply_tints()
	_wear_armor(head if chosen else {})
	if chosen:
		_wear_head(head)
	var map: Dictionary = VisualLibrary.anim_map(str(model_def.get("animations", "")))
	_blend = clampf(float(map.get("blend", 0.15)), 0.0, 2.0)
	anim.walk_run_threshold = float(map.get("walk_run_threshold", 3.2))
	var clips: Dictionary = map.get("clips", {}) as Dictionary
	for state: String in clips.keys():
		var spec: Dictionary = clips[state] as Dictionary
		var clip: String = runtime_clip_name(_player, str(spec.get("clip", "")))
		if _player == null or not _player.has_animation(clip):
			stats["missing_clips"] = int(stats["missing_clips"]) + 1
			continue
		var loop: bool = bool(spec.get("loop", AnimState.LOOPING.has(state)))
		var a: Animation = _player.get_animation(clip)
		a.loop_mode = Animation.LOOP_LINEAR if loop else Animation.LOOP_NONE
		_clips[state] = {"clip": clip, "ground_speed": float(spec.get("ground_speed", 0.0)), "loop": loop,
			"from": clampf(float(spec.get("from", 0.0)), 0.0, a.length)}  # (a release skips the wind-up the cast has shown)
		anim.available[state] = true


## Godot's glTF importer drops a "_Loop"/"-Loop" (or "_Cycle") suffix from clip names and marks those
## clips looping, so a map may name a clip either way (as in the file, or as Godot shows it).
static func runtime_clip_name(player: AnimationPlayer, clip: String) -> String:
	if player == null or player.has_animation(clip):
		return clip
	var lower: String = clip.to_lower()
	for suffix: String in ["_loop", "-loop", "_cycle", "-cycle"]:
		if lower.ends_with(suffix) and player.has_animation(clip.left(clip.length() - suffix.length())):
			return clip.left(clip.length() - suffix.length())
	return clip


func _apply_parts() -> void:
	var groups: Dictionary = model_def.get("parts", {}) as Dictionary
	var chosen: Dictionary = look.get("parts", {}) as Dictionary
	for group: String in groups.keys():
		for part: Variant in groups[group]:
			var n: Node = _instance.find_child(str(part), true, false)
			if n is Node3D:
				(n as Node3D).visible = str(chosen.get(group, "")) == str(part)


## Packs that colour their meshes per vertex (no textures): Godot imports the colours but does not use them
## as albedo, so turn that on (shared per source material).
func _use_vertex_colors() -> void:
	for node: Node in _instance.find_children("*", "MeshInstance3D", true, false):
		var mi: MeshInstance3D = node as MeshInstance3D
		if mi.mesh == null:
			continue
		for i: int in range(mi.mesh.get_surface_count()):
			var mat: BaseMaterial3D = mi.mesh.surface_get_material(i) as BaseMaterial3D
			if mat == null:
				continue
			var key: String = "vc:%d" % mat.get_instance_id()
			if not _tint_cache.has(key):
				var dup: BaseMaterial3D = mat.duplicate() as BaseMaterial3D
				dup.vertex_color_use_as_albedo = true
				_tint_cache[key] = dup
			mi.set_surface_override_material(i, _tint_cache[key] as Material)


func _apply_tints() -> void:
	var tints: Dictionary = look.get("tints", {}) as Dictionary
	var outfit: Variant = look.get("outfit_tint")
	var rule: Dictionary = VisualLibrary.outfit_tint_rule() if outfit is Color else {}
	var prefix: String = str(rule.get("prefix", ""))
	var keep: Array = rule.get("keep", []) as Array
	if tints.is_empty() and prefix == "":
		return
	for node: Node in _instance.find_children("*", "MeshInstance3D", true, false):
		var mi: MeshInstance3D = node as MeshInstance3D
		if mi.mesh == null:
			continue
		for i: int in range(mi.mesh.get_surface_count()):
			var mat: Material = mi.mesh.surface_get_material(i)
			if mat == null:
				continue
			var active: Material = mi.get_surface_override_material(i)
			# A tint names a material, or a mesh node (packs whose materials have no names), or "*".
			var c: Variant = tints.get(mat.resource_name, tints.get(str(mi.name), tints.get("*")))
			# The worn chest piece's tier tints the outfit's garments (not hair and the like).
			if c == null and prefix != "" and str(mi.name).begins_with(prefix) and not keep.has(str(mi.name)):
				c = outfit
			if c is Color:
				mi.set_surface_override_material(i, _tinted(active if active != null else mat, c))


## Phase 72, 73: what is worn, over the outfit and in place of the garments it covers.
func _wear_armor(head: Dictionary) -> void:
	_on_head = head
	var worn: Variant = look.get("worn")
	if worn is Dictionary and not (worn as Dictionary).is_empty():
		_armor = ArmorMesh.dress(str(model_def.get("id", "")), _instance, worn as Dictionary, VisualLibrary.armor_looks(), head)
		if _armor != null and (worn as Dictionary).has("back"):
			_hang_cloak()
		if _armor != null:
			_armor.set_meta(MountTack.NO_SHADOW, true)  # (set_distance sees to its shadow itself)


## Phase 77: the crest of their guild (0: none), sewn on whatever hangs down their back.
func set_crest(to: int) -> void:
	if crest == to and (_patch != null or to == 0):
		return
	crest = to
	if _patch != null:
		_patch.get_parent().remove_child(_patch)
		_patch.queue_free()
		_patch = null
	if to != 0 and _armor != null and not _cloak.is_empty():
		var back: Dictionary = (look["worn"] as Dictionary)["back"] as Dictionary
		_patch = CrestPatch.sew(str(model_def.get("id", "")), str(back.get("piece", "")), to, _armor)
		if _patch != null:
			_patch.set_meta(MountTack.NO_SHADOW, true)
			_patch.transparency = _armor.transparency


## Phase 75: the head they chose, in place of the one the outfit came with and all that was on it.
func _wear_head(head: Dictionary) -> void:
	for n: String in ArmorMesh.head_garments(str(model_def.get("id", ""))):
		var old: Node3D = _instance.find_child(n, true, false) as Node3D
		if old != null:
			old.visible = false
	var worn: Dictionary = look.get("worn", {}) as Dictionary
	_head = HeadMesh.wear(_instance, str(head["people"]), int(head["look"]), not ArmorMesh.covers_hair(worn), not ArmorMesh.covers_beard(worn))


## Phase 73: the bones a cloak hangs from, with where they rest.
func _hang_cloak() -> void:
	_cloak.clear()
	for n: String in ArmorMesh.CLOAK_BONES:
		var b: int = _skeleton.find_bone(n) if _skeleton != null else -1
		if b < 0:
			_cloak.clear()
			return
		_cloak.append(b)
	_cloak_long = maxf(0.1, _skeleton.get_bone_global_rest(_cloak[1]).origin.y)
	_cloak_at = [0.0, 0.0]


## Phase 73: a cloak hangs straight down whatever the back does, but never through it, nor through a leg that swings
## back; it trails behind a runner and lies on the ground behind who sits. Everything in the model's own space: +Z ahead.
func _swing_cloak(delta: float, state: String) -> void:
	if _cloak.is_empty() or _lod_frame % maxi(1, lod_step) != 0:
		return
	delta *= maxi(1, lod_step)
	var parent: Transform3D = _skeleton.get_bone_global_pose(_skeleton.get_bone_parent(_cloak[0]))
	if anim.dead:  # it settles flat along the ground, on whichever side of the body its back is
		var along: Vector3 = Vector3(parent.basis.y.x, 0.0, parent.basis.y.z)
		if along.length() < 0.5 * parent.basis.y.length():
			return  # (still falling)
		var face: Vector3 = Vector3(0.0, 1.0 if parent.basis.z.y > 0.0 else -1.0, 0.0)
		var neck: Vector3 = (along.normalized() - Vector3(0.0, CLOAK_LAID, 0.0)).normalized()
		var flat: Basis = Basis(neck.cross(face), neck, face).orthonormalized()
		var turn: Quaternion = (parent.basis.orthonormalized().inverse() * flat).get_rotation_quaternion()
		_skeleton.set_bone_pose_rotation(_cloak[0], _skeleton.get_bone_pose_rotation(_cloak[0]).slerp(turn, 1.0 - exp(-8.0 * delta)))
		_skeleton.set_bone_pose_rotation(_cloak[1], _skeleton.get_bone_pose_rotation(_cloak[1]).slerp(Quaternion.IDENTITY, 1.0 - exp(-8.0 * delta)))
		return
	_cloak_time += delta
	var down: Vector3 = -parent.basis.y.normalized()
	var trail: float = clampf(_cloak_speed * 0.055, 0.0, 0.42)
	var sway: float = sin(_cloak_time * (1.3 + _cloak_speed * 0.9)) * (0.018 + minf(_cloak_speed, 6.0) * 0.008)
	var upper: float = maxf(trail * 0.45 + sway, atan2(-down.z, maxf(0.15, -down.y)))
	var top: Vector3 = parent * _skeleton.get_bone_rest(_cloak[0]).origin
	var link: float = _skeleton.get_bone_rest(_cloak[1]).origin.length()
	var knee: Vector3 = top + Vector3(0.0, -cos(upper), -sin(upper)) * link
	var lower: float = trail + sway * 1.6
	if mount != null:
		lower = maxf(lower, CLOAK_ASTRIDE)
	else:
		for leg: Array in _legs:
			for i: int in range(1, 3):
				var q: Vector3 = _skeleton.get_bone_global_pose(int(leg[i])).origin
				var drop: float = knee.y - q.y
				if drop > 0.06 * _cloak_long:
					lower = maxf(lower, atan2(knee.z - q.z + CLOAK_CLEAR * _cloak_long, drop))
		if knee.y < _cloak_long:  # (sitting or crouched: the rest of it lies on the ground)
			lower = maxf(lower, acos(clampf((knee.y - 0.02) / _cloak_long, 0.0, 1.0)))
	var want: Array[float] = [clampf(upper, -0.1, 1.2), clampf(lower, -0.05, 1.5)]
	for i: int in range(2):  # thrown back at once, falling again slowly
		var rate: float = 16.0 if want[i] > _cloak_at[i] else 5.0
		_cloak_at[i] = lerpf(_cloak_at[i], want[i], 1.0 - exp(-rate * delta))
	var hung: Basis = Basis(Vector3.RIGHT, _cloak_at[0])
	_skeleton.set_bone_pose_rotation(_cloak[0], (parent.basis.orthonormalized().inverse() * hung).get_rotation_quaternion())
	_skeleton.set_bone_pose_rotation(_cloak[1], Quaternion(Vector3.RIGHT, _cloak_at[1] - _cloak_at[0]))


static func _tinted(mat: Material, c: Color) -> Material:
	var key: String = "%d:%s" % [mat.get_instance_id(), c.to_html()]
	if _tint_cache.has(key):
		return _tint_cache[key] as Material
	var dup: Material = mat.duplicate() as Material
	var base: BaseMaterial3D = dup as BaseMaterial3D
	if base != null:
		base.albedo_color = Color(c.r, c.g, c.b, base.albedo_color.a)
	_tint_cache[key] = dup
	return dup


# ------------------------------------------------------------------------------ attachments

## Attach an item visual ({scene, slot, attach_point?, position?, rotation_deg?, scale?}) to its slot.
## Returns false (leaving the slot empty) when the mesh or the attachment point is missing.
func attach(slot: String, visual: Dictionary) -> bool:
	detach(slot)
	var point: String = str(visual.get("attach_point", slot))
	var ps: PackedScene = VisualLibrary.load_scene(str(visual.get("scene", "")))
	if ps == null:
		return false
	var item: Node3D = ps.instantiate() as Node3D
	if item == null:
		return false
	_place_item(item, visual)
	var holder: Node3D = Node3D.new()
	holder.name = "Held_" + slot
	holder.add_child(item)
	if not is_placeholder:
		var points: Dictionary = model_def.get("attachments", {}) as Dictionary
		var spec: Variant = points.get(point)
		if spec == null and point == "carry":
			spec = CARRY_DEFAULT  # Phase 43
		if spec is String:
			spec = {"bone": spec}
		if not spec is Dictionary or _skeleton == null or _skeleton.find_bone(str(spec["bone"])) < 0:
			push_warning("visuals: model '%s' has no attachment point '%s'" % [str(model_def.get("id", "")), point])
			holder.free()
			return false
		var ba: BoneAttachment3D = BoneAttachment3D.new()
		ba.name = "Attach_" + slot
		ba.bone_name = str(spec["bone"])
		_skeleton.add_child(ba)
		holder.position = _vec3(spec.get("position"), Vector3.ZERO)
		if point == "back" and not _cloak.is_empty():
			holder.position.z -= OVER_CLOAK * float(model_def.get("nameplate_height", 1.9)) / 1.9
		holder.rotation_degrees = _vec3(spec.get("rotation_deg"), Vector3.ZERO)
		# A small model built at its true size (no entity scale) holds items scaled down to fit its hands.
		holder.scale = Vector3.ONE * clampf(float(spec.get("scale", 1.0)), 0.05, 20.0)
		ba.add_child(holder)
		attached[slot] = ba
	else:
		var table: Dictionary = LOW_PLACEHOLDER_POINTS if placeholder_shape == "low" else PLACEHOLDER_POINTS
		if not table.has(point):
			holder.free()
			return false
		holder.position = table[point]
		# Placeholders face -Z; items are authored for +Z-facing models.
		holder.rotation.y = PI
		_body.add_child(holder)
		attached[slot] = holder
	stats["attachments"] = int(stats["attachments"]) + 1
	if slot == "carry":
		_lay_wares(item, visual)
		_grip = "hands" if str(visual.get("slot", "")) == "ware" else str(visual.get("grip", ""))
		if _grip == "hands" and is_placeholder:
			holder.position.z -= 0.08  # (a placeholder's carry point is in its own space: a little farther out)
		_show_in_hands(false)
	return true


## Puts an item visual's own position, rotation and size on its node.
static func _place_item(item: Node3D, visual: Dictionary) -> void:
	item.position = _vec3(visual.get("position"), Vector3.ZERO)
	item.rotation_degrees = _vec3(visual.get("rotation_deg"), Vector3.ZERO)
	var s: Variant = visual.get("scale", 1.0)
	item.scale = _vec3(s, Vector3.ONE) if s is Array else Vector3.ONE * clampf(float(s), 0.05, 20.0)


## Phase 49: the goods on a hawker's tray: each of the visual's "wares" (VisualLibrary.with_carry; "" = sold out, a bare
## place) in the place of the same number (the visual's "places", in the tray's own space).
func _lay_wares(tray: Node3D, visual: Dictionary) -> void:
	var places: Array = visual.get("places", []) as Array
	var wares: Array = visual.get("wares", []) as Array
	for i: int in range(mini(places.size(), wares.size())):
		var ware: Dictionary = VisualLibrary.visual_by_id(str(wares[i]))
		var ps: PackedScene = VisualLibrary.load_scene(str(ware.get("scene", ""))) if str(ware.get("slot", "")) == "ware" else null
		if ps == null:
			continue
		var n: Node3D = ps.instantiate() as Node3D
		n.name = "Ware%d" % i
		_place_item(n, ware)
		n.position += _vec3(places[i], Vector3.ZERO)
		n.set_meta("ware", str(wares[i]))
		for mi: Node in n.find_children("*", "MeshInstance3D", true, false):  # (small: not drawn far off)
			(mi as MeshInstance3D).visibility_range_end = WARE_DISTANCE
		tray.add_child(n)


## Phase 47: what the model itself holds (models.json in_hands: a gardener's shears, a street vendor's tongs) is put
## away while both its arms are full.
func _show_in_hands(shown: bool) -> void:
	_show_nodes("in_hands", shown)


## Phase 70: a giant's own weapon (models.json wields) is laid by while it carries, works, sits or stretches, and in its
## hand again for anything else: at once for a blow, though it is still straightening up from its work.
func _mind_weapon(state: String) -> void:
	var at_ease: bool = state == "sit" or (busy and state == "idle") or _busy_t > 0.0 or _stretch_k > 0.0
	var strikes: bool = state.begins_with("attack") or state == "cast" or state == "release"
	var held: bool = not attached.has("carry") and (strikes or not at_ease)
	if held != _weapon_shown:
		_weapon_shown = held
		_show_nodes("wields", held)


func _show_nodes(key: String, shown: bool) -> void:
	if _instance == null:
		return
	for part: Variant in model_def.get(key, []) as Array:
		var n: Node3D = _instance.find_child(str(part), true, false) as Node3D
		if n != null:
			n.visible = shown


## Phase 43: what it carries in both arms (an item visual; {} = nothing), changed in place (no rebuild).
func set_carry(visual: Dictionary) -> void:
	var held: Dictionary = (look.get("held", {}) as Dictionary).duplicate()
	if visual.is_empty():
		held.erase("carry")
		detach("carry")
	else:
		held["carry"] = visual
		attach("carry", visual)
	look["held"] = held


func detach(slot: String) -> void:
	if attached.has(slot):
		var n: Node = attached[slot]
		attached.erase(slot)
		if is_instance_valid(n):
			n.queue_free()
		if slot == "carry":
			_show_in_hands(true)


static func _vec3(v: Variant, fallback: Vector3) -> Vector3:
	if v is Array and (v as Array).size() == 3:
		return Vector3(float(v[0]), float(v[1]), float(v[2]))
	return fallback


# ------------------------------------------------------------------------------ per frame

## speed: ground speed in m/s; backward: moving against our facing; root_yaw: the entity's yaw;
## face_yaw: the yaw to face while standing (NAN = the root yaw).
func step(delta: float, speed: float, backward: bool, root_yaw: float, face_yaw: float = NAN) -> void:
	_time += delta
	if manners != null:  # Phase 56: it walks up to the trough and back by itself
		manners.update(delta)
		speed = manners.speed()
		backward = manners.backing()
	anim.speed = speed
	anim.backward = backward
	var state: String = anim.update(delta)
	if mount != null and state != "death":
		state = "sit"  # in the saddle (the mount does the running)
		mount.set("rider_still", speed < 0.05 and not anim.in_combat and not anim.casting)  # Phase 58
		mount.call("step", delta, speed, backward, root_yaw)
		mount.rotation.y = 0.0  # it turns with us
		_stride(delta, speed)
	elif mount != null:
		# Dead (feigning) in the saddle: no stride under us and no lean, the death pose as it is on foot, the reins
		# let go. The stride is picked up afresh when we sit up again.
		_ride_bob = 0.0
		_ride_slide = 0.0
		_lean = 0.0
		if _tack != null:
			_tack.call("drop")
	states_seen[state] = true
	if is_placeholder:
		playing = state
		talk_pass(delta)  # (no head or hands to talk with: a line runs out all the same)
	else:
		_play(state)
		_advance(delta)
		if mount != null or (perched(state) and _grip != "food") or arms_full():
			_work(delta, false)  # straightens up from its work, whatever it does next
		if mount != null and state == "sit":
			_astride()
			_lean_in()
			_hold_reins()
			_fit_seat()
		elif perched(state):
			_sit_up_there()
			if _grip == "food":  # Phase 55: one eats up on a seat as on the ground
				_work(delta, true)
				_hold_one_handed()
		elif arms_full() and state != "death" and state != "sit":
			if _grip == "sides":
				_hold_arms(TRAY_ARM, TRAY_FOREARM)  # Phase 47
				_level_carry()
			elif _grip == "hands":
				_hold_arms(HANDS_ARM, HANDS_FOREARM)  # Phase 51
				_hold_ware()
			else:
				_hold_arms(CARRY_ARM, CARRY_FOREARM)  # Phase 43: both arms round what it carries home
		elif mount == null:
			_work(delta, state == "idle" or (state == "sit" and _grip == "food"))  # (Phase 55: one eats sitting)
			_hold_one_handed()  # Phase 54 (after the arms are where its work puts them)
		if mount == null and not perched(state):
			_talk(delta, state)  # Phase 52
		else:
			talk_pass(delta)  # (riding or perched: a line said meanwhile runs out all the same)
		_morning(delta, state)  # Phase 58
		_mind_weapon(state)
	if _at_rail and not is_placeholder:
		_mind_manners()
	if ridden_manners != null and not is_placeholder:
		_mind_ridden(delta)
	if _at_rail and _tack != null:
		_stand_tied()
	_hop(delta)
	_perch_t = move_toward(_perch_t, 1.0 if perched(state) else 0.0, delta / PERCH_SECONDS)
	if is_placeholder and perched(state):
		_perch_lift = perch
	_procedural(state, delta)
	_cloak_speed = lerpf(_cloak_speed, speed if mount == null else speed * 0.5, 1.0 - exp(-6.0 * delta))
	_swing_cloak(delta, state)
	if _tack != null and mount != null and state == "sit":
		_draw_reins()  # (now the body is where it is drawn this frame, its hands with it)
	var desired: float = root_yaw
	if not is_nan(face_yaw) and speed < FACE_MAX_SPEED and not anim.dead and not anim.sitting:
		desired = face_yaw
	if not _yaw_ready:
		_vis_yaw = desired
		_yaw_ready = true
	_vis_yaw = lerp_angle(_vis_yaw, desired, 1.0 - exp(-TURN_RATE * delta))
	rotation.y = wrapf(_vis_yaw - root_yaw, -PI, PI)
	if manners != null:
		rotation.y += _rail_moved.basis.get_euler().y


## Runs the animation by `delta`, on every lod_step-th frame only (time adds up in between).
func _advance(delta: float) -> void:
	if _player == null or not _player.is_playing():
		_lod_acc = 0.0  # a paused clip (no sit or death clip: the procedural pose) stays put
		return
	_lod_acc += delta
	_lod_frame += 1
	if _lod_frame % maxi(1, lod_step) == 0:
		_player.advance(_lod_acc)
		_lod_acc = 0.0


## How far this character is from the camera: picks its animation rate, and hides it past lod_far.
## Returns whether it is drawn.
func set_distance(d: float) -> bool:
	lod_step = 1 if d < lod_full else (2 if d < lod_full * 2.0 else 4)
	if mount != null:
		mount.set("lod_step", lod_step)  # the mount's clips are throttled with its rider's
	var shown: bool = d < lod_far
	if visible != shown:
		visible = shown
	# Only characters near the camera draw into the sun's shadow map (a crowd's shadows cost as much
	# as the crowd).
	var shadows: bool = d < lod_full * 1.5
	if shadows != _casting:
		_casting = shadows
		for n: Node in find_children("*", "GeometryInstance3D", true, false):
			if n.has_meta(MountTack.NO_SHADOW):
				continue  # (one that never casts, near or far: PR #41 review)
			(n as GeometryInstance3D).cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON if shadows else GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	# Worn armour is most of a crowd's shadow triangles: past the nearest few the body's own shadow does (Phase 72).
	if _armor != null:
		var its: GeometryInstance3D.ShadowCastingSetting = (GeometryInstance3D.SHADOW_CASTING_SETTING_ON if d < minf(ARMOR_SHADOW, lod_full * 1.5)
			else GeometryInstance3D.SHADOW_CASTING_SETTING_OFF)
		if _armor.cast_shadow != its:
			_armor.cast_shadow = its
		# Phase 73: and its rims and studs are too small to see from there.
		var plain: bool = d > (ARMOR_PLAIN if not _armor_plain else ARMOR_PLAIN - 1.5)
		if plain != _armor_plain:
			var mesh: ArrayMesh = ArmorMesh.mesh_for(str(model_def.get("id", "")), look["worn"] as Dictionary, VisualLibrary.armor_looks(), plain, _on_head)
			if mesh != null:
				_armor.mesh = mesh
				_armor_plain = plain
	return shown


func _play(state: String) -> void:
	var resolved: String = anim.resolve(state)
	if resolved == "" and state != "death" and state != "sit":
		# No clip for this one-shot (say, a hit reaction): keep standing or moving instead.
		resolved = anim.resolve("combat_idle" if anim.in_combat else "idle")
	if resolved == "":
		if _player != null and playing != state and (state == "death" or state == "sit"):
			_player.pause()  # no clip at all: the procedural layer poses the body
		playing = state
		return
	var spec: Dictionary = _clips[resolved]
	var restart: bool = resolved != playing
	if anim.oneshot() != "" and state == anim.oneshot() and anim.oneshot_serial != _played_serial:
		restart = true  # a new swing restarts even the same clip
	if restart:
		var clip: String = str(spec["clip"])
		var same_clip: bool = _player.current_animation == clip
		_player.play(clip, _blend)
		_lod_acc = 0.0  # time saved up by the level of detail belongs to the clip before
		if anim.oneshot() != "" and state == anim.oneshot():
			var from: float = float(spec["from"])
			if same_clip or from > 0.0:
				_player.seek(from, true)  # play() does not rewind a clip that is already playing
			anim.set_oneshot_length(_player.current_animation_length - from)
			_played_serial = anim.oneshot_serial
		if state == "death" and anim.death_is_instant():
			_player.seek(_player.current_animation_length, true)
		playing = resolved
	# "stride" scales a rig's ground speeds for a model whose legs are shorter or longer than the map's.
	_player.speed_scale = anim.speed_scale(resolved, float(spec["ground_speed"]), _size * float(model_def.get("stride", 1.0)))


## Motion that needs no clip: placeholders bob, lunge, flinch, lie down and squat; real models use it
## for a missing attack, hit, death or sit clip.
func _procedural(state: String, delta: float) -> void:
	var dead_target: float = 1.0 if state == "death" else 0.0
	var sit_target: float = 1.0 if state == "sit" else 0.0
	var proc_death: bool = is_placeholder or not _clips.has("death")
	var proc_sit: bool = is_placeholder or not _clips.has("sit")
	if anim.death_is_instant() and state == "death":
		_death_t = 1.0
	_death_t = move_toward(_death_t, dead_target, delta * 2.5) if proc_death else 0.0
	_sit_t = move_toward(_sit_t, sit_target, delta * 4.0) if proc_sit else 0.0
	var pos: Vector3 = Vector3.ZERO
	var rot: Vector3 = Vector3(0.0, _base_yaw, 0.0)
	var scl: Vector3 = _base_scale
	# Swings and flinches with no clip (placeholders, and models such as animals that have only
	# locomotion clips) lunge and rock the whole body. Pitch follows the model's facing.
	var proc_oneshot: bool = is_placeholder or (state in ["attack1", "attack2", "hit"] and anim.resolve(state) == "")
	if proc_oneshot:
		var lean: float = cos(_base_yaw)
		# How far to lunge: a placeholder's size, or a real model's drawn height (its scale also
		# carries unit conversion, a 10 cm tarantula model is scaled up 7 times).
		var reach: float = _size if is_placeholder else clampf(_visible_height() * 0.5, 0.2, 3.0)
		# Each new one-shot (even the same gesture again) restarts the procedural motion.
		if anim.oneshot() == "" or anim.oneshot_serial != _proc_serial:
			_oneshot_t = 0.0
			_proc_serial = anim.oneshot_serial
		if state in ["attack1", "attack2"]:
			_oneshot_t += delta
			pos.z -= sin(clampf(_oneshot_t / 0.45, 0.0, 1.0) * PI) * 0.3 * reach
			rot.x -= sin(clampf(_oneshot_t / 0.45, 0.0, 1.0) * PI) * 0.25 * lean
		elif state == "hit":
			_oneshot_t += delta
			rot.x += sin(clampf(_oneshot_t / 0.35, 0.0, 1.0) * PI) * 0.3 * lean
	if is_placeholder:
		var moving: bool = state in ["walk", "walk_back", "run"]
		if moving:
			_phase += delta * maxf(anim.speed, 1.0) * 2.2 / maxf(0.3, _size)
			pos.y += absf(sin(_phase)) * 0.07 * _size
		if state == "cast":
			rot.z += sin(_time * 7.0) * 0.08
			pos.y += 0.05 * _size
	if _death_t > 0.0:
		var k: float = smoothstep(0.0, 1.0, _death_t)
		if placeholder_shape == "low":
			# Roll onto the side. A placeholder box is lifted by its half height; a real model only a
			# little (it rolls about its feet).
			rot.z += k * PI / 2.0
			pos.y += k * (0.35 * _size if is_placeholder else 0.12 * _visible_height())
		else:
			rot.x += -k * PI / 2.0
			pos.y += k * 0.4 * _size
	if _sit_t > 0.0:
		var k2: float = smoothstep(0.0, 1.0, _sit_t)
		scl.y *= lerpf(1.0, 0.55, k2)
	pos.y += ride_lift()
	if _perch_t > 0.0:
		pos += (Vector3(0.0, _perch_lift, 0.0) + _perch_shift) * smoothstep(0.0, 1.0, _perch_t)
	if mount != null and state == "sit" and not hopping():
		pos.y += _ride_bob  # Phase 42: the mount's stride
		if is_placeholder:
			rot.x -= _lean * cos(_base_yaw)  # (a rig leans through its spine)
	_body.position = pos
	_body.rotation = rot
	_body.scale = scl


# ------------------------------------------------------------------------------ riding (Phase 35)

## How high the body is lifted: the saddle's height, or on the way up into it or down from it, an arc.
func ride_lift() -> float:
	if _hop_t >= 1.0:
		return _ride_lift
	var k: float = smoothstep(0.0, 1.0, _hop_t)
	var arc: float = sin(_hop_t * PI) * 0.35
	return lerpf(_hop_from, 0.0, k) + arc if _hop_down else lerpf(0.0, _ride_lift, k) + arc


func hopping() -> bool:
	return _hop_t < 1.0


func _rider_height() -> float:
	return float(model_def.get("nameplate_height", 2.2)) * _base_scale.y / maxf(0.01, float(model_def.get("scale", 1.0)))


## Lifts the body so the rider's seat (just under the hips, as the clips have posed them) is on the mount's back, and
## slides the mount along under them so that is the right place on its back.
func _fit_seat() -> void:
	if _skeleton == null or _hips < 0 or not _skeleton.is_inside_tree() or not is_inside_tree():
		return
	var hip: Vector3 = (global_transform.affine_inverse() * _skeleton.global_transform) * _skeleton.get_bone_global_pose(_hips).origin
	_ride_lift = _seat.y + SEAT_DEPTH * _rider_height() - (hip.y - _body.position.y)
	mount.position = Vector3(hip.x - _body.position.x, 0.0, hip.z - _body.position.z - _seat.x - _ride_slide)


## Phase 48: whether it sits on something, not on the ground (nor in a saddle).
func perched(state: String) -> bool:
	return state == "sit" and mount == null and is_finite(perch) and perch > 0.0


func _sit_up_there() -> void:
	if _skeleton == null or _hips < 0:
		_perch_lift = perch
		return
	if not _skeleton.is_inside_tree() or not is_inside_tree():
		return
	_aim_legs(PERCH_THIGH, PERCH_SHIN)
	_hold_arms(PERCH_ARM, PERCH_FOREARM)
	var hip: Vector3 = (global_transform.affine_inverse() * _skeleton.global_transform) * _skeleton.get_bone_global_pose(_hips).origin - _body.position
	_perch_lift = perch + SEAT_DEPTH * _rider_height() - hip.y
	_perch_shift = Vector3(-hip.x, 0.0, SEAT_BACK - hip.z)  # (characters face -Z)


## Where the rider's seat is now, in this entity's own space (the hips, less the seat's depth); for the lineup and tests.
func seat_position() -> Vector3:
	if _skeleton == null or _hips < 0 or not _skeleton.is_inside_tree():
		return Vector3.ZERO
	var hip: Vector3 = (global_transform.affine_inverse() * _skeleton.global_transform) * _skeleton.get_bone_global_pose(_hips).origin
	return hip - Vector3(0.0, SEAT_DEPTH * _rider_height(), 0.0)


## Starts a hop when the new body gets on or off a mount the old one did not (or did) ride.
func _carry_ride_from(old: Node3D) -> void:
	var old_mount: Variant = old.get("mount")
	var had: bool = old_mount is Node3D and is_instance_valid(old_mount)
	if mount != null and not had:
		_hop_t = 0.0
		_hop_down = false
		mount.scale = Vector3.ONE * 0.2
	elif mount == null and had:
		_hop_t = 0.0
		_hop_down = true
		_hop_from = float(old.call("ride_lift")) if old.has_method("ride_lift") else 0.0
		var m: Node3D = old_mount as Node3D
		m.get_parent().remove_child(m)
		add_child(m)
		_leaving = m
		_leaving_from = m.scale.x
		var tack: Variant = old.get("_tack")
		if tack is Node3D and is_instance_valid(tack):
			(tack as Node3D).call("drop")  # (the reins are let go)
	elif old.has_method("hopping") and bool(old.call("hopping")):
		# The same on or off as before (an outfit change mid-hop rebuilds the look): finish the hop under way.
		_hop_t = float(old.get("_hop_t"))
		_hop_down = bool(old.get("_hop_down"))
		_hop_from = float(old.get("_hop_from"))
		if mount != null and had:
			mount.scale = (old_mount as Node3D).scale
		var going: Variant = old.get("_leaving")
		if mount == null and going is Node3D and is_instance_valid(going):
			var g: Node3D = going as Node3D
			g.get_parent().remove_child(g)
			add_child(g)
			_leaving = g
			_leaving_from = float(old.get("_leaving_from"))
			old.set("_leaving", null)


func _hop(delta: float) -> void:
	if _hop_t >= 1.0:
		return
	_hop_t = minf(1.0, _hop_t + delta / HOP_SECONDS)
	var k: float = smoothstep(0.0, 1.0, _hop_t)
	if mount != null and not _hop_down:
		mount.scale = Vector3.ONE * lerpf(0.2, 1.0, k)
	if _leaving != null:
		if not is_instance_valid(_leaving):
			_leaving = null
		elif _hop_t >= 1.0:
			_leaving.queue_free()
			_leaving = null
		else:
			_leaving.scale = Vector3.ONE * lerpf(_leaving_from, 0.2, k)


## Phase 42: the mount's stride under the rider, and how far the rider leans into the ride. Phase 45: the place on its
## back where they sit is followed itself (not its back bone's rise and fall about a running mean, which left the rider
## hanging over a mount whose back sinks at a run, as a beetle's does), and its tack goes with it.
func _stride(delta: float, speed: float) -> void:
	var skel: Variant = mount.get("_skeleton")
	if _back_bone == -2:
		_back_bone = _find_back_bone(skel as Skeleton3D) if skel is Skeleton3D else -1
	var run: float = clampf(speed / RUN_SPEED, 0.0, 1.0)
	_lean = lerpf(_lean, LEAN_RUN * run, 1.0 - exp(-4.0 * delta))
	var body: Variant = mount.get("_body")
	var at: Vector3 = Vector3(0.0, _seat.y, _seat.x)
	var moved: Vector3 = Vector3.ZERO
	var back: Transform3D = Transform3D.IDENTITY
	if _back_bone >= 0 and (skel as Skeleton3D).is_inside_tree() and mount.is_inside_tree():
		back = _bone_moved(skel as Skeleton3D, _back_bone)
		moved = back * at - at
	elif _back_bone == -1 and body is Node3D:
		moved = Vector3(0.0, (body as Node3D).position.y, 0.0)  # (a placeholder's body rises and falls as it runs)
		back.origin = moved
	else:
		_back_y = NAN
		_ride_bob = 0.0
		_ride_slide = 0.0
		return
	_ride_bob = clampf(moved.y, -0.4, 0.4)
	_ride_slide = clampf(moved.z, -0.3, 0.3)
	_back_y = _seat.y + _ride_bob
	_pose_tack(skel as Skeleton3D if skel is Skeleton3D else null, back)


## Phase 50: at the rail, its tack goes with it as it breathes and looks about, the reins to the rail.
func _stand_tied() -> void:
	if _skeleton == null or not _skeleton.is_inside_tree() or not is_inside_tree():
		return
	if _back_bone == -2:
		_back_bone = _find_back_bone(_skeleton)
	_pose_tack(_skeleton, _bone_moved(_skeleton, _back_bone) if _back_bone >= 0 else Transform3D.IDENTITY)
	_tack.call("tie", _rail_moved.affine_inverse() * Vector3(0.0, RAIL_HIGH, -RAIL_AHEAD))


## Phase 56: up at the trough or back where it is tied, its neck and head as RailManners has them over the idle clip.
## Phase 58: ridden, standing still a while, it looks about and now and then shakes itself; moving, it looks ahead.
func _mind_ridden(delta: float) -> void:
	if _skeleton == null or not _skeleton.is_inside_tree() or not is_inside_tree():
		return
	var to_here: Transform3D = global_transform.affine_inverse() * _skeleton.global_transform
	if not _ridden_ready:
		_ridden_ready = true
		_shake_in = ridden_manners.rng.randf_range(SHAKE_EVERY.x, SHAKE_EVERY.y)
		var bridle: Variant = _tack_def().get("bridle")
		ridden_manners.setup(_skeleton, to_here, (bridle as Dictionary).get("mouth") if bridle is Dictionary else null)
	_still_for = _still_for + delta if rider_still else 0.0
	var idle: bool = _still_for >= STILL_AFTER
	if idle:
		_look_pick -= delta
		if _look_pick <= 0.0 or not _looking_at.is_finite():
			_look_pick = ridden_manners.rng.randf_range(LOOK_PICK.x, LOOK_PICK.y)
			var yaw: float = ridden_manners.rng.randf_range(-LOOK_SIDE, LOOK_SIDE)
			var off: float = ridden_manners.rng.randf_range(LOOK_SPOT.x, LOOK_SPOT.y)
			_looking_at = Vector3(-sin(yaw) * off, 0.0, -cos(yaw) * off)
		_shake_in -= delta
		if _shake_in <= 0.0:
			_shake_in = ridden_manners.rng.randf_range(SHAKE_EVERY.x, SHAKE_EVERY.y)
			ridden_manners.shake()
	else:
		_looking_at = RailManners.NOBODY
		_look_pick = 0.0
		ridden_manners.stop_shake()  # (it stops as soon as the rider moves)
	ridden_manners.see(RailManners.NOBODY, RailManners.Task.NONE, _looking_at)
	ridden_manners.update(delta)
	ridden_manners.pose(_skeleton, to_here)


## Whether, ridden, it is looking about or shaking itself now (for tests).
func ridden_idle() -> bool:
	return ridden_manners != null and (ridden_manners.mode == RailManners.Mode.LOOK or ridden_manners.shaking())


func _mind_manners() -> void:
	if _skeleton == null or not _skeleton.is_inside_tree() or not is_inside_tree():
		return
	var to_here: Transform3D = global_transform.affine_inverse() * _skeleton.global_transform
	if not _manners_ready:
		_manners_ready = true
		var bridle: Variant = _tack_def().get("bridle")
		manners.setup(_skeleton, to_here, (bridle as Dictionary).get("mouth") if bridle is Dictionary else null)
	var now: Transform3D = manners.moved()
	position += now.origin - _rail_moved.origin  # (whoever placed us keeps us where they did, but for this)
	_rail_moved = now
	manners.pose(_skeleton, to_here)


## How far a mount at the rail is drawn from where it is tied, in the space of whoever placed it (zero for everyone else).
func stepped() -> Vector3:
	return _rail_moved.origin


## Where its mouth is now, in its own space; for tests (Vector3.INF: it does not drink).
func rail_mouth() -> Vector3:
	if manners == null or not _manners_ready or not manners.can_drink():
		return Vector3.INF
	return manners.mouth_at(_skeleton, global_transform.affine_inverse() * _skeleton.global_transform)


## Phase 45: the tack goes with the mount's back, its bridle with the bone it names (whatever the mount's other bones
## are called: PR #41 review), or with the back when it has no such bone.
func _pose_tack(sk: Skeleton3D, back: Transform3D) -> void:
	if _tack == null:
		return
	if _head_bone == -2:
		var bridle: Variant = _tack_def().get("bridle")
		_head_bone = sk.find_bone(str((bridle as Dictionary).get("bone", ""))) if sk != null and bridle is Dictionary else -1
	var on_bone: bool = sk != null and _head_bone >= 0 and sk.is_inside_tree() and _tacked().is_inside_tree()
	_tack.call("pose", back, _bone_moved(sk, _head_bone) if on_bone else back)


func _tack_def() -> Dictionary:
	var md: Variant = _tacked().get("model_def")
	var t: Variant = (md as Dictionary).get("tack") if md is Dictionary else null
	return t as Dictionary if t is Dictionary else {}


## How far one of the mount's bones has moved from its rest pose, in the mount's own space (metres as drawn, whatever
## size it has been given or is growing through): puts a point fixed to the body in the bind pose where it is now.
func _bone_moved(sk: Skeleton3D, bone: int) -> Transform3D:
	var to_mount: Transform3D = _tacked().global_transform.affine_inverse() * sk.global_transform
	return ((to_mount * sk.get_bone_global_pose(bone)) * (to_mount * sk.get_bone_global_rest(bone)).affine_inverse()).orthonormalized()


## Phase 45: the reins, from the mount's bit to the hands, once in the saddle.
func _draw_reins() -> void:
	if _tack == null:
		return
	if hopping() or _skeleton == null or not mount.is_inside_tree() or not _skeleton.is_inside_tree():
		_tack.call("drop")
		return
	_set_stirrups()
	if _arms.size() < 2 or _head_bone < 0:
		_tack.call("let_go")
		return
	var to_mount: Transform3D = mount.global_transform.affine_inverse() * _skeleton.global_transform
	var l: Vector3 = to_mount * _skeleton.get_bone_global_pose(int((_arms[0] as Array)[2])).origin
	var r: Vector3 = to_mount * _skeleton.get_bone_global_pose(int((_arms[1] as Array)[2])).origin
	# (Each rein to the hand on its side.)
	_tack.call("hold", l if l.x <= r.x else r, r if l.x <= r.x else l)


## Phase 49: the stirrups, under the balls of the feet once in the saddle (a rig without foot and toe bones leaves them
## hanging, as does a rider on the way up or down: MountTack.drop).
func _set_stirrups() -> void:
	var to_mount: Transform3D = mount.global_transform.affine_inverse() * _skeleton.global_transform
	var soles: Array[Transform3D] = []
	for side: String in ["Left", "Right"]:
		var foot: int = _skeleton.find_bone(side + "Foot")
		var toe: int = _skeleton.find_bone(side + "ToeBase")
		if foot < 0 or toe < 0:
			_tack.call("hang_loose")
			return
		# The sole as it is standing (the rest pose: feet flat on the ground), then moved as the foot has moved.
		var ankle: Vector3 = _skeleton.get_bone_global_rest(foot).origin
		var ball: Vector3 = _skeleton.get_bone_global_rest(toe).origin
		var flat: Transform3D = Transform3D(Basis.IDENTITY, Vector3(ball.x, 0.0, lerpf(ankle.z, ball.z, SOLE_AT)))
		soles.append(to_mount * _skeleton.get_bone_global_pose(foot) * _skeleton.get_bone_global_rest(foot).affine_inverse() * flat)
	var swapped: bool = soles[0].origin.x > soles[1].origin.x  # (each to the foot on its side, as the reins to the hands)
	_tack.call("tread", 0, soles[1] if swapped else soles[0])
	_tack.call("tread", 1, soles[0] if swapped else soles[1])


## The mount's body bone (by name) nearest where the rider sits on it, or -1.
func _find_back_bone(sk: Skeleton3D) -> int:
	if not sk.is_inside_tree() or not _tacked().is_inside_tree():
		return -2  # (looked for again next frame)
	# In the mount's own space (its size and place under us left out: getting on, it is still small, and not yet slid
	# along under the seat), where the seat is on its centre line, _seat.x along it and _seat.y up.
	var to_here: Transform3D = _tacked().global_transform.affine_inverse() * sk.global_transform
	var seat_at: Vector3 = Vector3(0.0, _seat.y, _seat.x)
	var best: int = -1
	var best_d: float = INF
	for i: int in sk.get_bone_count():
		var n: String = sk.get_bone_name(i).to_lower()
		var named: bool = false
		for part: String in BACK_BONES:
			if n.contains(part):
				named = true
				break
		if not named:
			continue
		var d: float = (to_here * sk.get_bone_global_rest(i).origin).distance_to(seat_at)
		if d < best_d:
			best_d = d
			best = i
	return best


## Phase 42: the height of the mount's back where the rider sits (this entity's space) as last measured, NAN with none;
## for tests.
func mount_back_height() -> float:
	return _back_y


## Phase 42: leans the upper body forward by the ride's lean, shared out over the spine bones (each turned about the
## model's side axis, so the chest goes forward over the mount's neck).
func _lean_in() -> void:
	if _skeleton == null or _spine.is_empty() or not _skeleton.is_inside_tree() or not _instance.is_inside_tree():
		return
	var to_skel: Basis = _skeleton.global_transform.basis.inverse() * _instance.global_transform.basis
	var up: Vector3 = (to_skel * Vector3.UP).normalized()
	var fwd: Vector3 = (to_skel * Vector3.BACK).normalized()  # glTF models face +Z
	var axis: Vector3 = up.cross(fwd)
	if axis.length() < 0.001:
		return
	var turn: Basis = Basis(axis.normalized(), _lean / float(_spine.size()))
	for b: int in _spine:
		var now: Quaternion = _skeleton.get_bone_pose_rotation(b)
		# The clip's pose: what is there now, unless it is just what the lean left (the clip did not touch it).
		if not (_spine_set.has(b) and (_spine_set[b] as Quaternion).is_equal_approx(now)):
			_spine_base[b] = now
		var parent: int = _skeleton.get_bone_parent(b)
		var pg: Basis = _skeleton.get_bone_global_pose(parent).basis if parent >= 0 else Basis.IDENTITY
		var g: Basis = pg * Basis(_spine_base[b] as Quaternion)
		var set_to: Quaternion = (pg.inverse() * (turn * g)).orthonormalized().get_rotation_quaternion()
		_skeleton.set_bone_pose_rotation(b, set_to)
		_spine_set[b] = set_to


## Phase 48: bent over its work (`busy`), or straightening up from it; only where it stands (`still`).
func _work(delta: float, still: bool) -> void:
	var at_it: bool = busy and still
	if not at_it and _busy_t <= 0.0:
		return
	_busy_t = move_toward(_busy_t, 1.0 if at_it else 0.0, delta / BUSY_SECONDS)
	var held: String = _grip if attached.has("carry") else ""
	var lean: float = 0.0 if held in ["food", "linen"] else BRUSH_LEAN if held in ["tool", "hammer"] else BUSY_LEAN  # (Phase 55: one eats sitting up)
	_lean = lean * smoothstep(0.0, 1.0, _busy_t)
	_lean_in()
	if not at_it:
		return
	if held == "food":
		if _arms.size() == 2 and _skeleton != null and _skeleton.is_inside_tree() and _instance.is_inside_tree():
			var up: float = eat_lift()
			_aim_arm(_arms[1] as Array, EAT_REST_ARM.lerp(EAT_MOUTH_ARM, up).normalized(), EAT_REST_FOREARM.lerp(EAT_MOUTH_FOREARM, up).normalized())
	elif held == "hang":
		_hold_arms(POUR_ARM, POUR_FOREARM)  # Phase 54: both hands on the bucket
	elif held == "tool" and _arms.size() == 2 and _skeleton != null and _skeleton.is_inside_tree() and _instance.is_inside_tree():
		var stroke: float = sin(_time * BRUSH_RATE) * BRUSH_REACH
		_aim_arm(_arms[0] as Array, STEADY_ARM, STEADY_FOREARM)
		_aim_arm(_arms[1] as Array, BRUSH_ARM, BRUSH_FOREARM + Vector3(0.0, 0.0, stroke))
	elif held == "hammer" and _arms.size() == 2 and _skeleton != null and _skeleton.is_inside_tree() and _instance.is_inside_tree():
		_aim_arm(_arms[0] as Array, HOLD_ARM, HOLD_FOREARM)  # Phase 58
		_aim_arm(_arms[1] as Array, HAMMER_ARM, HAMMER_DOWN.slerp(HAMMER_UP, hammer_lift()).normalized())
	elif held == "tongs":
		_hold_arms(TONGS_ARM, TONGS_FOREARM, sin(_time * BRUSH_RATE) * TONGS_STIR)
	elif held == "scrub":
		_hold_arms(SCRUB_ARM, (SCRUB_FOREARM + Vector3(0.0, sin(_time * SCRUB_RATE) * SCRUB_REACH, 0.0)).normalized())
	elif held == "linen":
		_hold_arms(LINE_ARM, (LINE_FOREARM + Vector3(0.0, 0.0, sin(_time * LINE_RATE) * LINE_BOB)).normalized())
	else:
		var beat: float = sin(_time * BUSY_RATE) * BUSY_REACH
		_hold_arms(BUSY_ARM, BUSY_FOREARM, beat)


## Phase 58: how far the hammer is raised (1) or down on the anvil (0): lifted slowly, brought down fast, rested a moment.
func hammer_lift() -> float:
	var t: float = fmod(_time, HAMMER_EVERY) / HAMMER_EVERY
	if t < 0.65:
		return smoothstep(0.0, 1.0, t / 0.65)
	if t < 0.8:
		return 1.0 - smoothstep(0.0, 1.0, (t - 0.65) / 0.15)
	return 0.0


## Phase 55: how far the hand with its portion is on its way to the mouth (0 held in front, 1 at the mouth).
func eat_lift() -> float:
	var t: float = fmod(_time, EAT_EVERY)
	if t >= EAT_BITE:
		return 0.0
	var half: float = EAT_BITE * 0.5
	return smoothstep(0.0, 1.0, t / (half * 0.7)) if t < half else smoothstep(0.0, 1.0, (EAT_BITE - t) / (half * 0.7))


## Whether what it carries takes both arms (Phase 54: a thing held in one hand leaves the arms their own).
func arms_full() -> bool:
	return attached.has("carry") and not _grip in ONE_HAND_GRIPS


func can_be_busy() -> bool:
	return not is_placeholder and not _arms.is_empty()


# ------------------------------------------------------------------------------ talking (Phase 52)

## Whoever speaks nods as it talks, and, with a hand free (nothing carried, nothing in the off hand), lifts it and
## moves it with its words: from the arm hanging at its side to out in front, and back when it is done.
const TALK_NOD: float = 0.14  # radians the head dips at the bottom of a nod
const TALK_RATE: float = 6.0  # radians a second (a nod a second, about)
const TALK_EASE: float = 0.3  # seconds to raise the hand, or let it fall
const TALK_REST_ARM: Vector3 = Vector3(0.18, 0.05, 0.98)  # (outward, forward, down) shares: hanging at its side
const TALK_REST_FOREARM: Vector3 = Vector3(0.05, 0.15, 0.99)
const TALK_ARM: Vector3 = Vector3(0.42, 0.28, 0.86)  # out a little to the side, and forward
const TALK_FOREARM: Vector3 = Vector3(0.5, 0.84, -0.2)  # out in front and to the side, the hand a little raised (open to whom it talks to)
const TALK_SWAY: float = 0.22  # how far the hand moves up and down with its words
var _talk_left: float = 0.0
var _talk_t: float = 0.0
var _talk_head: int = -1
var _talk_head_base: Quaternion = Quaternion.IDENTITY
var _talk_head_set: Quaternion = Quaternion.IDENTITY
var _talk_head_known: bool = false


## About how long `text` takes to say.
static func talk_seconds(text: String) -> float:
	return clampf(0.8 + 0.055 * float(text.length()), 1.5, 4.5)


## Talks for `seconds` (a line said: the server named this one as its speaker).
func talk(seconds: float) -> void:
	_talk_left = maxf(_talk_left, seconds)


## How far into its gesture it is (0 = not talking, 1 = hand up and nodding).
func talk_amount() -> float:
	return smoothstep(0.0, 1.0, _talk_t)


## Whether its off hand is free to gesture with.
func hand_free() -> bool:
	return not arms_full() and not attached.has("off_hand") and not attached.has("off_hand_held")


## Time passes for a line being said, whether it is shown or not (riding, perched, or too far off to be drawn): one
## said meanwhile is not gestured late.
# ------------------------------------------------------------------------------ dozing and waking (Phase 58)

## A mob sitting with nothing in hand at night (a camp's sleepers, and its watch nodding off at its seat) lets its head
## sink, and it nods with its breath. Getting up from that sleep: by day (called up at dawn) it stretches, both arms up
## over its head and its head back; still at night or into a fight (the watch waking with a start, or a cry) it starts,
## its head jerked up.
static var night: bool = false  # what the sky says (World sets it)
var sleeper: bool = false  # whether this one dozes so: a mob (RemoteEntity sets it)
const DOZE_SINK: float = 0.42  # radians the head sinks
const DOZE_BREATHE: float = 0.06  # and how far it nods with each breath
const DOZE_RATE: float = 1.1  # radians a second
const DOZE_EASE: float = 2.5  # seconds to sink, and (DOZE_LIFT) to lift on getting up
const DOZE_LIFT: float = 0.4
const DOZE_DEEP: float = 0.6  # this far sunk, it has slept (it stretches or starts on getting up)
const STRETCH_FOR: float = 2.6
const STRETCH_ARM: Vector3 = Vector3(0.3, 0.12, -0.95)  # (outward, forward, down) shares: up over its head
const STRETCH_FOREARM: Vector3 = Vector3(0.05, 0.1, -0.99)
const STRETCH_HEAD: float = -0.3  # (back)
const STRETCH_EASE: float = 0.3  # seconds to let go of it, walking off
const START_FOR: float = 0.7
const START_HEAD: float = -0.32
var _doze_t: float = 0.0
var _slept: bool = false
var _stretch_left: float = 0.0
var _stretch_k: float = 0.0
var _start_left: float = 0.0
var _wake_head: bool = false  # whether it set the head last frame (once more, back to the clip's)


func _morning(delta: float, state: String) -> void:
	var dozing: bool = sleeper and night and state == "sit" and mount == null and not attached.has("carry") and not anim.stunned
	_doze_t = move_toward(_doze_t, 1.0 if dozing else 0.0, delta / (DOZE_EASE if dozing or state == "sit" else DOZE_LIFT))
	if _doze_t >= DOZE_DEEP:
		_slept = true
	if _slept and state != "sit":
		_slept = false
		if state == "death":
			pass
		elif night or anim.in_combat:
			_start_left = START_FOR
		else:
			_stretch_left = STRETCH_FOR
	var head: float = smoothstep(0.0, 1.0, _doze_t) * (DOZE_SINK + DOZE_BREATHE * sin(_time * DOZE_RATE))
	_stretch_left = maxf(0.0, _stretch_left - delta)
	var t: float = 1.0 - _stretch_left / STRETCH_FOR
	var want: float = smoothstep(0.0, 0.3, t) * (1.0 - smoothstep(0.7, 1.0, t)) if _stretch_left > 0.0 and state == "idle" else 0.0
	if state != "idle":
		_stretch_left = 0.0  # (off it goes: it lets go of the stretch)
	_stretch_k = want if want > _stretch_k else move_toward(_stretch_k, want, delta / STRETCH_EASE)
	if _stretch_k > 0.0:
		head += STRETCH_HEAD * _stretch_k
		if not arms_full():
			_hold_arms(STRETCH_ARM, STRETCH_FOREARM, 0.0, _stretch_k)
	_start_left = maxf(0.0, _start_left - delta)
	if _start_left > 0.0:
		head += START_HEAD * pow(_start_left / START_FOR, 2.0)
	if head != 0.0 or _wake_head:
		_nod(head)
	_wake_head = head != 0.0


## Out of sight (not stepped): one that slept and has got up meanwhile is not seen to stretch or start once it comes back
## into sight, nor to lift its head from a doze it is no longer in.
func morning_pass() -> void:
	if not anim.sitting:
		_slept = false
		_stretch_left = 0.0
		_stretch_k = 0.0
		_start_left = 0.0
		_doze_t = 0.0


## How far it has dozed off (0..1) and is stretching (0..1), for tests.
func dozed() -> float:
	return _doze_t


func stretching() -> float:
	return _stretch_k


## How much is left of a start (seconds; 0 when it is not starting awake), for tests.
func started() -> float:
	return _start_left


func talk_pass(delta: float) -> void:
	_talk_left = maxf(0.0, _talk_left - delta)
	_talk_t = move_toward(_talk_t, 0.0, delta / TALK_EASE)


func _talk(delta: float, state: String) -> void:
	if not state in ["idle", "walk"] or busy or anim.stunned:
		talk_pass(delta)  # (a swing, a cast, work, a stun or a fall has the arms and head: it lets go of them at once)
		return
	_talk_left = maxf(0.0, _talk_left - delta)
	_talk_t = move_toward(_talk_t, 1.0 if _talk_left > 0.0 else 0.0, delta / TALK_EASE)
	if _talk_t <= 0.0 or is_placeholder or _skeleton == null or not _skeleton.is_inside_tree() or not _instance.is_inside_tree():
		return
	var k: float = talk_amount()
	_nod(TALK_NOD * k * (0.5 - 0.5 * cos(_time * TALK_RATE)))
	if hand_free() and not _arms.is_empty() and str(_skeleton.get_bone_name(int((_arms[0] as Array)[0]))) == str(ARM_BONES[0][0]):
		var sway: float = sin(_time * TALK_RATE * 0.5) * TALK_SWAY * k
		var fore: Vector3 = TALK_REST_FOREARM.lerp(TALK_FOREARM, k) + Vector3(0.0, 0.0, -sway)
		_aim_arm(_arms[0] as Array, TALK_REST_ARM.lerp(TALK_ARM, k), fore)


## Dips the head forward by `angle` from where the clip put it (each frame from the clip's pose, as the lean does).
func _nod(angle: float) -> void:
	if _talk_head < 0 or not is_inside_tree():
		return
	var now: Quaternion = _skeleton.get_bone_pose_rotation(_talk_head)
	if not (_talk_head_known and _talk_head_set.is_equal_approx(now)):
		_talk_head_base = now
	var to_skel: Basis = _skeleton.global_transform.basis.inverse() * _instance.global_transform.basis
	var up: Vector3 = (to_skel * Vector3.UP).normalized()
	var fwd: Vector3 = (to_skel * Vector3.BACK).normalized()  # glTF models face +Z
	var axis: Vector3 = up.cross(fwd)
	if axis.length() < 0.001:
		return
	var parent: int = _skeleton.get_bone_parent(_talk_head)
	var pg: Basis = _skeleton.get_bone_global_pose(parent).basis if parent >= 0 else Basis.IDENTITY
	var g: Basis = pg * Basis(_talk_head_base)
	var set_to: Quaternion = (pg.inverse() * (Basis(axis.normalized(), angle) * g)).orthonormalized().get_rotation_quaternion()
	_skeleton.set_bone_pose_rotation(_talk_head, set_to)
	_talk_head_set = set_to
	_talk_head_known = true


## Aims one arm (as _hold_arms does both): its upper arm along `arm_dir`, its forearm along `fore_dir`.
func _aim_arm(arm: Array, arm_dir: Vector3, fore_dir: Vector3) -> void:
	var to_skel: Basis = _skeleton.global_transform.basis.inverse() * _instance.global_transform.basis
	var up: Vector3 = (to_skel * Vector3.UP).normalized()
	var fwd: Vector3 = (to_skel * Vector3.BACK).normalized()
	var centre: Vector3 = _skeleton.get_bone_global_pose(_spine[_spine.size() - 1]).origin if not _spine.is_empty() else Vector3.ZERO
	var out: Vector3 = _skeleton.get_bone_global_pose(int(arm[0])).origin - centre
	out -= up * out.dot(up)
	out -= fwd * out.dot(fwd)
	if out.length() < 0.001:
		return
	out = out.normalized()
	_aim_bone(int(arm[0]), int(arm[1]), (out * arm_dir.x + fwd * arm_dir.y - up * arm_dir.z).normalized())
	_aim_bone(int(arm[1]), int(arm[2]), (out * fore_dir.x + fwd * fore_dir.y - up * fore_dir.z).normalized())


## Phase 42: the hands on the reins: each upper arm down and a little forward, each forearm forward and in, so the
## hands meet in front of the rider over the mount's neck.
func _hold_reins() -> void:
	_hold_arms(REINS_ARM, REINS_FOREARM)


## Aims both arms in the model's own frame: each upper arm along `arm_dir` and each forearm along `fore_dir`, as
## (outward, forward, down) shares (Phase 42's reins; Phase 43's arms round something carried).
## `apart`: how much lower the first forearm is held than it says, and the second higher (Phase 48's work).
func _hold_arms(arm_dir: Vector3, fore_dir: Vector3, apart: float = 0.0, k: float = 1.0) -> void:
	if _skeleton == null or _arms.is_empty() or not _skeleton.is_inside_tree() or not _instance.is_inside_tree():
		return
	var to_skel: Basis = _skeleton.global_transform.basis.inverse() * _instance.global_transform.basis
	var up: Vector3 = (to_skel * Vector3.UP).normalized()
	var fwd: Vector3 = (to_skel * Vector3.BACK).normalized()
	var centre: Vector3 = _skeleton.get_bone_global_pose(_spine[_spine.size() - 1]).origin if not _spine.is_empty() else Vector3.ZERO
	var lower: float = apart
	for arm: Array in _arms:
		var upper: int = int(arm[0])
		var out: Vector3 = _skeleton.get_bone_global_pose(upper).origin - centre
		out -= up * out.dot(up)
		out -= fwd * out.dot(fwd)
		if out.length() < 0.001:
			continue
		out = out.normalized()
		_aim_bone(upper, int(arm[1]), (out * arm_dir.x + fwd * arm_dir.y - up * arm_dir.z).normalized(), k)
		_aim_bone(int(arm[1]), int(arm[2]), (out * fore_dir.x + fwd * fore_dir.y - up * (fore_dir.z + lower)).normalized(), k)
		lower = -apart


## Phase 47: keeps what is held by its sides level and square to the chest, however far the body leans (a hawker runs
## with the tray too): its holder is turned back against the bone it hangs from, where the animation has put that.
func _level_carry() -> void:
	var grip: BoneAttachment3D = attached.get("carry") as BoneAttachment3D
	if grip == null or grip.get_child_count() == 0 or not _skeleton.is_inside_tree() or not _instance.is_inside_tree():
		return
	var bone: int = _skeleton.find_bone(grip.bone_name)
	if bone < 0:
		return
	var holder: Node3D = grip.get_child(0) as Node3D
	var to_model: Basis = _instance.global_transform.basis.inverse() * _skeleton.global_transform.basis
	var chest: Basis = (to_model * _skeleton.get_bone_global_pose(bone).basis).orthonormalized()
	var ahead: Vector3 = Vector3(chest.z.x, 0.0, chest.z.z)
	if ahead.length() < 0.1:
		return
	ahead = ahead.normalized()
	holder.basis = chest.inverse() * Basis(Vector3.UP.cross(ahead), Vector3.UP, ahead) * Basis.from_scale(holder.scale)


## Phase 54: a bucket hangs plumb from the fist (tipped forward as it pours), and a brush is held upright, bristles to
## the front (+Z, the way the model faces): its holder is turned back against the hand bone, wherever the animation put it.
func _hold_one_handed() -> void:
	if not attached.has("carry") or not _grip in ONE_HAND_GRIPS or is_placeholder:
		return
	var grip: BoneAttachment3D = attached.get("carry") as BoneAttachment3D
	if grip == null or grip.get_child_count() == 0 or not _skeleton.is_inside_tree() or not _instance.is_inside_tree():
		return
	var bone: int = _skeleton.find_bone(grip.bone_name)
	if bone < 0:
		return
	var holder: Node3D = grip.get_child(0) as Node3D
	var to_model: Basis = _instance.global_transform.basis.inverse() * _skeleton.global_transform.basis
	var hand: Basis = (to_model * _skeleton.get_bone_global_pose(bone).basis).orthonormalized()
	var want: Basis = Basis(Vector3.RIGHT, Vector3.UP, Vector3.BACK)  # (the model's own frame: +Z ahead)
	if _grip == "hang":
		want = want.rotated(Vector3.RIGHT, POUR_TIP * smoothstep(0.0, 1.0, _busy_t))  # (its top toward the front)
	elif _grip == "food":
		pass  # Phase 55: upright, a bowl level
	elif _grip == "hammer":  # Phase 58: haft up, swung ahead at the blow; carried head down
		var at_work: float = smoothstep(0.0, 1.0, _busy_t)
		var tilt: float = lerpf(HAMMER_TILT.y, HAMMER_TILT.x, hammer_lift())
		want = Basis(Vector3.RIGHT, Vector3.FORWARD, Vector3.UP).rotated(Vector3.RIGHT, lerpf(HANG_TILT, tilt, at_work))
	elif _grip == "tongs":  # pointing ahead, down into the coals or the tub
		want = want.rotated(Vector3.RIGHT, lerpf(TONGS_TILT.x, TONGS_TILT.y, smoothstep(0.0, 1.0, _busy_t)))
	elif _grip == "scrub":  # hanging by its top; at work, its foot ahead in the tub
		want = want.rotated(Vector3.RIGHT, SCRUB_TILT * smoothstep(0.0, 1.0, _busy_t))
	elif _grip == "linen":
		pass  # folded over the hand
	else:
		want = Basis(Vector3.RIGHT, Vector3.FORWARD, Vector3.UP)  # handle up, bristles (-Y) ahead
	holder.basis = hand.inverse() * want * Basis.from_scale(holder.scale)


## Phase 51: puts what is held in the hands at WARE_AT from the chest, straight out in front of the body (the chest bone
## it hangs from may be turned aside by the animation, and would swing it out to one side), and keeps it level.
func _hold_ware() -> void:
	var grip: BoneAttachment3D = attached.get("carry") as BoneAttachment3D
	if grip == null or grip.get_child_count() == 0 or not _skeleton.is_inside_tree() or not _instance.is_inside_tree():
		return
	var bone: int = _skeleton.find_bone(grip.bone_name)
	if bone < 0:
		return
	var holder: Node3D = grip.get_child(0) as Node3D
	var bone_here: Transform3D = global_transform.affine_inverse() * _skeleton.global_transform * _skeleton.get_bone_global_pose(bone)
	holder.position = bone_here.affine_inverse() * (bone_here.origin + WARE_AT)
	_level_carry()


## Turns each leg astride: its thigh down and out along the mount's side, its shin hanging below. Directions are
## worked out in the model's own frame (up, forward, and out from the hips to that leg) and turned into the
## skeleton's, so it suits any rig with these bone names whatever its axes.
func _astride() -> void:
	_aim_legs(ASTRIDE_THIGH.lerp(BROAD_THIGH, _broad), ASTRIDE_SHIN.lerp(BROAD_SHIN, _broad))


## Aims both legs in the model's own frame, as (outward, forward, down) shares (Phase 48: or sitting on a rock).
func _aim_legs(thigh_to: Vector3, shin_to: Vector3) -> void:
	if _skeleton == null or _legs.is_empty() or not _skeleton.is_inside_tree() or not _instance.is_inside_tree():
		return
	var to_skel: Basis = _skeleton.global_transform.basis.inverse() * _instance.global_transform.basis
	var up: Vector3 = (to_skel * Vector3.UP).normalized()
	var fwd: Vector3 = (to_skel * Vector3.BACK).normalized()  # glTF models face +Z
	var centre: Vector3 = _skeleton.get_bone_global_pose(_hips).origin if _hips >= 0 else Vector3.ZERO
	for leg: Array in _legs:
		var thigh: int = int(leg[0])
		var out: Vector3 = _skeleton.get_bone_global_pose(thigh).origin - centre
		out -= up * out.dot(up)
		out -= fwd * out.dot(fwd)
		if out.length() < 0.001:
			continue
		out = out.normalized()
		_aim_bone(thigh, int(leg[1]), (out * thigh_to.x + fwd * thigh_to.y - up * thigh_to.z).normalized())
		_aim_bone(int(leg[1]), int(leg[2]), (out * shin_to.x + fwd * shin_to.y - up * shin_to.z).normalized())


## Turns `bone` (the least turn) so that its child `tip` lies along `want` (skeleton space) from it.
## (`k` < 1: only that share of the way from where the clip has it; Phase 58)
func _aim_bone(bone: int, tip: int, want: Vector3, k: float = 1.0) -> void:
	var g: Transform3D = _skeleton.get_bone_global_pose(bone)
	var now: Vector3 = _skeleton.get_bone_global_pose(tip).origin - g.origin
	if now.length() < 0.0001:
		return
	now = now.normalized()
	if k < 1.0:
		want = now.slerp(want, clampf(k, 0.0, 1.0)).normalized()
	if now.dot(want) > 0.9999:
		return
	var axis: Vector3 = now.cross(want)
	if axis.length() < 0.0001:
		return
	var turned: Basis = Basis(axis.normalized(), now.angle_to(want)) * g.basis
	var parent: int = _skeleton.get_bone_parent(bone)
	var pg: Basis = _skeleton.get_bone_global_pose(parent).basis if parent >= 0 else Basis.IDENTITY
	_skeleton.set_bone_pose_rotation(bone, (pg.inverse() * turned).orthonormalized().get_rotation_quaternion())


# ------------------------------------------------------------------------------ placeholder

func _build_placeholder(ph: Dictionary) -> void:
	var tints: Dictionary = look.get("tints", {}) as Dictionary
	var color: Color = Color.html(str(ph.get("color", "#998080"))) if str(ph.get("color", "")).is_valid_html_color() else Color(0.6, 0.5, 0.5)
	if tints.get("Cloth") is Color:
		color = tints["Cloth"]  # players: the class colour reads best on a capsule
	var body: MeshInstance3D = MeshInstance3D.new()
	body.name = "PlaceholderBody"
	var capsule: CapsuleMesh = CapsuleMesh.new()
	capsule.radius = 0.4
	capsule.height = 1.8
	body.mesh = capsule
	body.material_override = _mat(color)
	_body.add_child(body)
	if placeholder_shape == "low":
		capsule.radius = 0.45
		body.rotation.x = PI / 2.0
		body.position = Vector3(0.0, 0.5, 0.0)
		var eye_mat: StandardMaterial3D = _mat(Color(1.0, 0.9, 0.3))
		eye_mat.emission_enabled = true
		eye_mat.emission = Color(1.0, 0.6, 0.1)
		for side: float in [-1.0, 1.0]:
			var eye: MeshInstance3D = MeshInstance3D.new()
			var s: SphereMesh = SphereMesh.new()
			s.radius = 0.07
			s.height = 0.14
			eye.mesh = s
			eye.material_override = eye_mat
			eye.position = Vector3(side * 0.15, 0.7, -0.85)
			_body.add_child(eye)
	else:
		body.position = Vector3(0.0, 0.9, 0.0)
		var nose: MeshInstance3D = MeshInstance3D.new()
		var box: BoxMesh = BoxMesh.new()
		box.size = Vector3(0.22, 0.18, 0.4)
		nose.mesh = box
		nose.position = Vector3(0.0, 1.45, -0.38)
		nose.material_override = _mat(color.darkened(0.6))
		_body.add_child(nose)


static func _mat(c: Color) -> StandardMaterial3D:
	var m: StandardMaterial3D = StandardMaterial3D.new()
	m.albedo_color = c
	m.roughness = 0.8
	return m
