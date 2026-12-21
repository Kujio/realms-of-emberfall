extends RefCounted
## Phase 56: what a mount for sale does at the rail it is tied to. Standing there it breathes and looks about (its idle
## clip); on top of that it answers what goes on in front of it, which the client sees for itself (nothing is sent):
##  - the groom has poured water into the trough beside it: it steps up, lowers its head and drinks, looking up now and
##    then, and steps back;
##  - the groom brushes it: it comes up to the rail, holds its head down into the brush and goes with the strokes, and
##    shakes itself after and steps back (one still drinking drinks on first);
##  - someone stands near in front of it: it turns its head to look, for a while.
## The world tells it who is about (see); CharacterVisual asks where it stands (moved) and has it set the neck and
## head over the clip (pose). Everything here is in the mount's own space as it is tied: facing -Z, the rail
## RAIL_AHEAD in front, metres as drawn.

enum Mode { STAND, LOOK, DRINK, BRUSHED }
## What the groom is at: nothing, pouring (a bucket in hand, at work) or brushing.
enum Task { NONE, POUR, BRUSH }
## What the groom holds for each (zone townsfolk round "carry", an item visual).
const TOOLS: Dictionary = {"carry_bucket": Task.POUR, "carry_brush": Task.BRUSH}

const NOBODY := Vector3(INF, INF, INF)
## The rail is this far in front of a mount's middle (tools/gen_world.py RAIL_AHEAD stands it there).
const RAIL_AHEAD: float = 1.75
## The trough (tools/world_props.py mount_pen): its water's top, and how far behind the rail (on the mounts' side) a
## mount drinks from it.
const WATER_HIGH: float = 0.44
const WATER_BACK: float = 0.3
## A trough stands midway between two mounts (tools/gen_world.py PEN_PLACES, TROUGHS): this far to one side of each,
## wherever just the groom stopped to fill it.
const TROUGH_BESIDE: float = 1.15
## One drinks this far short of the middle of it, from its own end.
const OWN_END: float = 0.5
## The groom is at the trough beside this mount when it is between these to one side, and at the mount when nearer.
const BESIDE_MIN: float = 0.6
const BESIDE_MAX: float = 1.7
const GROOM_NEAR: float = 4.5  # and no farther off in front than this
## Seconds: till it goes to drink once the water is in, how long it drinks, how often it looks up and for how long.
const DRINK_AFTER := Vector2(0.8, 2.4)
const DRINK_FOR := Vector2(13.0, 19.0)
const LIFT_EVERY: float = 5.2
const LIFT_FOR: float = 1.3
const STEP_SPEED: float = 0.45  # m/s up to the trough and back
const DIP_SECONDS: float = 0.8
const STEP_MAX: float = 0.9
const TURN_MAX: float = 0.35  # radians the body turns toward the trough
const REACH: float = 0.9  # of the neck's and head's whole length: never quite straight
## Looking: at whom (metres, and how far round), how far the head turns and for how long.
const LOOK_NEAR: float = 5.5
const LOOK_ROUND: float = 1.3
const LOOK_YAW: float = 0.75
const LOOK_PITCH: float = 0.35
const LOOK_FOR := Vector2(3.0, 6.5)
const LOOK_REST := Vector2(3.5, 8.0)
const LOOK_RATE: float = 4.0
const EYES: float = 1.5  # how high a face is
## Brushed: the head held down, and how it goes with the strokes; then the shake.
const BRUSHED_PITCH: float = -0.28
const BRUSHED_SHORT: float = 0.2  # metres from its muzzle to the rail, when it has come up to be brushed
const SWAY: float = 0.1
const SWAY_RATE: float = 5.0
const SHAKE_FOR: float = 0.9
const SHAKE: float = 0.3
const NECK_SHARE: float = 0.45  # of a turn of the head, the neck's part
const STIFF: float = 0.35  # and how much of one a creature with no neck (a beetle) makes

var mode: Mode = Mode.STAND
var rng: RandomNumberGenerator = RandomNumberGenerator.new()
var _mouth: Vector3 = Vector3.INF  # at rest; INF: it has no way to drink (models.json tack bridle "mouth")
var _mouth_on: Vector3 = Vector3.ZERO  # the same, in the head bone's own space
var _neck: int = -1
var _head: int = -1
var _neck_rest: Vector3 = Vector3.ZERO
var _reach: float = 0.0
var _groom: Vector3 = NOBODY
var _task: Task = Task.NONE
var _near: Vector3 = NOBODY
var _side: float = 0.0  # the middle of the trough it was watered at, along the rail
var _poured: bool = false
var _wait: float = INF
var _drink_left: float = 0.0
var _up_for: Mode = Mode.STAND  # what it has stepped up for: DRINK, BRUSHED, or STAND once it is back
var _drunk: float = 0.0  # how long its head has been down since it last looked up
var _lift: float = 0.0
var _step: Vector3 = Vector3.ZERO  # to the trough: how far, and how far it turns
var _turn: float = 0.0
var _out: float = 0.0  # 0 as it is tied .. 1 up at the trough
var _dip: float = 0.0  # 0 head as the clip has it .. 1 at the water
var _aim: Vector2 = Vector2.ZERO  # the head's turn (yaw, pitch) now
var _look_left: float = 0.0
var _look_rest: float = 0.0
var _shake: float = 0.0
var _time: float = 0.0
var _speed: float = 0.0
var _base: Dictionary = {}  # bone -> the clip's rotation, and what was set over it (a clip need not touch every bone)
var _set: Dictionary = {}


## `sk`: its skeleton, `to_mount` from the skeleton's space to the mount's; `mouth`: [height, z] at rest, or null.
func setup(sk: Skeleton3D, to_mount: Transform3D, mouth: Variant) -> void:
	_neck = sk.find_bone("Neck")
	_head = sk.find_bone("Head")
	if _neck < 0 or _head < 0 or not (mouth is Array and (mouth as Array).size() == 2):
		return
	_mouth = Vector3(0.0, float((mouth as Array)[0]), float((mouth as Array)[1]))
	_neck_rest = to_mount * sk.get_bone_global_rest(_neck).origin
	_mouth_on = (to_mount * sk.get_bone_global_rest(_head)).affine_inverse() * _mouth
	var head_rest: Vector3 = to_mount * sk.get_bone_global_rest(_head).origin
	_reach = _neck_rest.distance_to(head_rest) + head_rest.distance_to(_mouth)


## Phase 58: shakes itself now (a mount ridden, its rider standing still, does so now and then).
func shake() -> void:
	_shake = SHAKE_FOR


## Phase 58: a shake cut short (its rider is off again): the head goes back to the clip's at once.
func stop_shake() -> void:
	_shake = 0.0


func shaking() -> bool:
	return _shake > 0.0


func can_drink() -> bool:
	return _mouth.is_finite()


## Who is about now: the groom (NOBODY when there is none near) and what they are at, and whoever else is nearest of
## those it would look at (would_see).
func see(groom: Vector3, task: Task, near: Vector3) -> void:
	_groom = groom
	_task = task if groom.is_finite() else Task.NONE
	_near = near


func update(delta: float) -> void:
	_time += delta
	var close: bool = _groom.is_finite() and _groom.z < 0.0 and -_groom.z < GROOM_NEAR
	if close and _task == Task.POUR and absf(_groom.x) > BESIDE_MIN and absf(_groom.x) < BESIDE_MAX:
		if not _poured and mode != Mode.DRINK:
			_side = signf(_groom.x) * TROUGH_BESIDE
			_poured = can_drink()
	elif _poured:
		_poured = false
		_wait = rng.randf_range(DRINK_AFTER.x, DRINK_AFTER.y)
	_wait -= delta
	if _wait <= 0.0:
		_wait = INF
		_drink_left = rng.randf_range(DRINK_FOR.x, DRINK_FOR.y)
		_drunk = 0.0
		_lift = 0.0
	var brushed: bool = _drink_left <= 0.0 and close and _task == Task.BRUSH and absf(_groom.x) < BESIDE_MIN
	if mode == Mode.BRUSHED and not brushed:
		_shake = SHAKE_FOR
	_shake = maxf(0.0, _shake - delta)
	_go(Mode.DRINK if _drink_left > 0.0 else Mode.BRUSHED if brushed else Mode.STAND, delta)
	if brushed:
		mode = Mode.BRUSHED
	elif _drink_left > 0.0 or (_up_for == Mode.DRINK and _out > 0.0):
		mode = Mode.DRINK
	else:
		mode = Mode.LOOK if _looks(delta) else Mode.STAND
	var want: Vector2 = Vector2.ZERO
	if mode == Mode.BRUSHED:
		want = Vector2(clampf(_yaw_to(_groom), -LOOK_YAW, LOOK_YAW) * 0.5, BRUSHED_PITCH)
	elif mode == Mode.LOOK:
		var at: Vector3 = _watched()
		var eye: float = _mouth.y if can_drink() else 1.2
		want = Vector2(clampf(_yaw_to(at), -LOOK_YAW, LOOK_YAW),
			clampf(atan2(EYES - eye, maxf(0.5, Vector2(at.x, at.z).length())), -LOOK_PITCH, LOOK_PITCH))
	_aim = _aim.lerp(want, 1.0 - exp(-LOOK_RATE * delta))


## Where it stands now, from where it is tied (up at the trough, or on its way, at an even pace: its feet keep to the ground).
func moved() -> Transform3D:
	return Transform3D(Basis(Vector3.UP, _turn * _out), _step * _out)


## How fast it is walking (metres a second), and whether back.
func speed() -> float:
	return absf(_speed)


func backing() -> bool:
	return _speed < 0.0


## How far its head is down to the water (0..1), for tests.
func dip() -> float:
	return _dip


## Steps up for what it wants now (back first from what it was up for before), and drinks once at the water.
func _go(want: Mode, delta: float) -> void:
	if want != _up_for and _out <= 0.0 and _dip <= 0.0:
		_up_for = want
		_plan()
	var was: float = _out
	var far: float = maxf(0.05, _step.length())
	var up: bool = want == _up_for and want != Mode.STAND
	if up or _dip <= 0.15:
		_out = move_toward(_out, 1.0 if up else 0.0, delta * STEP_SPEED / far)
	var down: float = 0.0
	if up and want == Mode.DRINK and _out >= 1.0:
		_drink_left -= delta
		if _lift > 0.0:
			_lift -= delta
		else:
			_drunk += delta
			if _drunk >= LIFT_EVERY:
				_drunk = 0.0
				_lift = LIFT_FOR
		down = 0.45 if _lift > 0.0 else 1.0
	_dip = move_toward(_dip, down, delta / DIP_SECONDS)
	_speed = (_out - was) * _step.length() / delta if delta > 0.0 else 0.0


## The water it drinks from, as it is tied.
func _water() -> Vector3:
	return Vector3(_side - signf(_side) * OWN_END, WATER_HIGH, -(RAIL_AHEAD - WATER_BACK))


## How far it must step up and turn: for its mouth to come down to the water, or to the rail to be brushed.
func _plan() -> void:
	_turn = 0.0
	_step = Vector3.ZERO
	if not can_drink() or _up_for == Mode.STAND:
		return  # (a beetle's jaws are over the rail as it stands)
	if _up_for == Mode.BRUSHED:
		_step = Vector3(0.0, 0.0, -clampf(RAIL_AHEAD - BRUSHED_SHORT + _mouth.z, 0.0, STEP_MAX))
		return
	var to: Vector3 = _water()
	_turn = clampf(_yaw_to(to) * 0.7, -TURN_MAX, TURN_MAX)
	var from: Vector3 = Basis(Vector3.UP, _turn) * _neck_rest
	var flat: Vector3 = Vector3(to.x - from.x, 0.0, to.z - from.z)
	var drop: float = from.y - to.y
	var along: float = sqrt(maxf(0.01, pow(_reach * REACH, 2.0) - drop * drop))
	_step = flat.normalized() * clampf(flat.length() - along, 0.0, STEP_MAX)


static func _yaw_to(at: Vector3) -> float:
	return atan2(-at.x, -at.z)


## Whether it would look at someone there: near enough, and not behind it.
static func would_see(at: Vector3) -> bool:
	return at.is_finite() and Vector2(at.x, at.z).length() < LOOK_NEAR and absf(_yaw_to(at)) <= LOOK_ROUND


## Whom it would look at: the groom or whoever else is nearest in front, or NOBODY.
func _watched() -> Vector3:
	var best: Vector3 = NOBODY
	for at: Vector3 in [_groom, _near]:
		if would_see(at) and (not best.is_finite() or at.length() < best.length()):
			best = at
	return best


## Looks for a while, then loses interest for a while; nobody there, it looks at the next to come at once.
func _looks(delta: float) -> bool:
	if not _watched().is_finite():
		_look_left = 0.0
		_look_rest = 0.0
		return false
	if _look_left > 0.0:
		_look_left -= delta
		if _look_left <= 0.0:
			_look_rest = rng.randf_range(LOOK_REST.x, LOOK_REST.y)
	else:
		_look_rest -= delta
		if _look_rest <= 0.0:
			_look_left = rng.randf_range(LOOK_FOR.x, LOOK_FOR.y)
	return _look_left > 0.0


## Sets the neck and head over the clip's pose. `to_mount`: from the skeleton's space to the mount's as it stands now.
func pose(sk: Skeleton3D, to_mount: Transform3D) -> void:
	if _head < 0:
		return
	for b: int in [_neck, _head]:
		if b < 0:
			continue
		var now: Quaternion = sk.get_bone_pose_rotation(b)
		if _set.has(b) and (_set[b] as Quaternion).is_equal_approx(now):
			sk.set_bone_pose_rotation(b, _base[b] as Quaternion)  # (the clip has not set it since)
		else:
			_base[b] = now
	var turn: Vector2 = _aim * (1.0 - _dip)
	if mode == Mode.BRUSHED:
		turn.x += sin(_time * SWAY_RATE) * SWAY
	var share: float = NECK_SHARE if _neck >= 0 else 0.0
	if _neck < 0:
		turn *= STIFF
	if _neck >= 0:
		_rotate(sk, to_mount, _neck, _turned(turn * share))
	_rotate(sk, to_mount, _head, _turned(turn * (1.0 - share)))
	if _shake > 0.0:
		var k: float = _shake / SHAKE_FOR
		_rotate(sk, to_mount, _head, Basis(Vector3.FORWARD, sin(_shake * 26.0) * SHAKE * sin(k * PI)))
	if _dip > 0.0 and can_drink():
		_lower(sk, to_mount, smoothstep(0.0, 1.0, _dip))
	for b: int in [_neck, _head]:
		if b >= 0:
			_set[b] = sk.get_bone_pose_rotation(b)


## Neck and head down so the mouth is at the water: two bones reaching for a point, bent upward between.
func _lower(sk: Skeleton3D, to_mount: Transform3D, k: float) -> void:
	var n: Vector3 = to_mount * sk.get_bone_global_pose(_neck).origin
	var h: Vector3 = to_mount * sk.get_bone_global_pose(_head).origin
	var m: Vector3 = mouth_at(sk, to_mount)
	var to: Vector3 = water_at() - n
	var a: float = n.distance_to(h)
	var b: float = h.distance_to(m)
	if a < 0.01 or b < 0.01 or to.length() < 0.01:
		return
	var d: float = clampf(to.length(), absf(a - b) + 0.02, (a + b) * 0.995)
	var dir: Vector3 = to.normalized()
	var side: Vector3 = dir.cross(Vector3.UP)
	if side.length() < 0.001:
		side = Vector3.RIGHT
	var bend: float = acos(clampf((a * a + d * d - b * b) / (2.0 * a * d), -1.0, 1.0))
	var elbow: Vector3 = dir.rotated(side.normalized(), bend) * a
	_rotate(sk, to_mount, _neck, _arc(h - n, elbow, k))
	h = to_mount * sk.get_bone_global_pose(_head).origin
	m = mouth_at(sk, to_mount)
	_rotate(sk, to_mount, _head, _arc(m - h, n + dir * d - h, k))


## The mouth's place now (the mount's space as it stands).
func mouth_at(sk: Skeleton3D, to_mount: Transform3D) -> Vector3:
	return to_mount * (sk.get_bone_global_pose(_head) * _mouth_on)


## The water it was last watered at, in the mount's space as it stands now; for tests.
func water_at() -> Vector3:
	return moved().affine_inverse() * _water()


static func _arc(from: Vector3, to: Vector3, k: float) -> Basis:
	var axis: Vector3 = from.cross(to)
	if axis.length() < 0.00001:
		return Basis.IDENTITY
	return Basis(axis.normalized(), from.angle_to(to) * k)


## A turn of the head: `by.x` about the upright (left is positive, as a yaw), `by.y` up.
static func _turned(by: Vector2) -> Basis:
	return Basis(Vector3.UP, by.x) * Basis(Vector3.RIGHT, by.y)


## Turns a bone by `turn` (given in the mount's space) where it is.
static func _rotate(sk: Skeleton3D, to_mount: Transform3D, bone: int, turn: Basis) -> void:
	var frame: Basis = to_mount.basis.orthonormalized()
	var g: Basis = (frame.inverse() * turn * frame) * sk.get_bone_global_pose(bone).basis
	var parent: int = sk.get_bone_parent(bone)
	var pg: Basis = sk.get_bone_global_pose(parent).basis if parent >= 0 else Basis.IDENTITY
	sk.set_bone_pose_rotation(bone, (pg.inverse() * g).orthonormalized().get_rotation_quaternion())
