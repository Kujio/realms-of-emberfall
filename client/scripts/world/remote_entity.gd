## Another player, a mob, a corpse, or an NPC (trainer). Moving entities render slightly in the past by
## interpolating buffered server snapshots. The body is a CharacterVisual (a content-driven model or
## its placeholder) animated from server state: speed from the interpolated motion, the dead/sitting/
## stunned flags, combat, casts, and combat events (attacks and hits).
extends Node3D

const DeedMark := preload("res://scripts/world/deed_mark.gd")
const CharacterVisual := preload("res://scripts/world/character_visual.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const MAX_BUFFER: int = 40
## How long an entity keeps facing the target of its last swing or spell.
const FACE_SECONDS: float = 4.0

const KIND_PLAYER: int = 0
const KIND_MOB: int = 1
const KIND_CORPSE: int = 2
const KIND_NPC: int = 3
## NPC role -> the title under its name.
const ROLE_TITLES: Dictionary = {"binder": "Soulbinder", "teleporter": "Waystone Keeper", "ferry": "Ferry Master", "auctioneer": "Trade Board",
	"station": "Crafting Station", "mount": "For Sale", "recruiter": "Companions for Hire", "herald": "Group Board", "steward": "Guild Halls", "deedkeeper": "Homes", "delver": "Delves", "barber": "Barber"}
## Phase 46: a townsperson who trades does so from a tray, out on their rounds.
const WALKER_TITLES: Dictionary = {"vendor": "Hawker"}
const NPC_COLOR := Color(0.6, 1.0, 0.7)

const FLAG_DEAD: int = 1
const FLAG_IN_COMBAT: int = 2
const FLAG_SITTING: int = 4
const FLAG_STUNNED: int = 8
const FLAG_FLEEING: int = 16
## Phase 15: raid marks 1..3, drawn above the mob's name.
const MARK_SIGNS: Array[String] = ["*", "+", "#"]
const MARK_COLORS: Array[Color] = [Color(1.0, 0.35, 0.3), Color(0.4, 0.75, 1.0), Color(1.0, 0.85, 0.3)]
const FLAG_MEZZED: int = 64
const FLAG_ROOTED: int = 128
# flags2 (Phase 4)
const FLAG2_FEIGNED: int = 1
const FLAG2_HIDDEN: int = 2
const FLAG2_SNEAKING: int = 4
const FLAG2_SINGING: int = 8
const FLAG2_PET: int = 16
const FLAG2_CHARMED: int = 32
const FLAG2_WORKING: int = 64  # Phase 17: at work on a combine at a crafting station
const FLAG2_CIVILIAN: int = 128  # Phase 36: a townsperson, never attacked (server zone.hpp kFlag2Civilian)
const CIVILIAN_COLOR := Color(0.95, 0.9, 0.75)
## Phase 16: name tags keep a readable size: smaller right by the camera, a little larger far off.
const TAG_REF_DISTANCE: float = 14.0  # metres at which a tag shows at its natural size
const TAG_MIN_SCALE: float = 0.4
const TAG_MAX_SCALE: float = 1.5

var entity_id: int = 0
var kind: int = KIND_PLAYER
var display_name: String = ""
var quest_mark: int = 0  # Phase 60: 1 a quest for us, 2 a bounty, 3 waiting for us (QuestGuide)
var _sign: Label3D
var raid_mark: int = 0  # Phase 15: the raid's mark on this mob (1..3), 0 = none
## Players: the race id. Mobs, NPCs and mob corpses: the model id.
var model: String = ""
var class_id: String = ""
var gender: int = 0
var chosen_look: int = 0  # Phase 75: face, hair and colours (HeadMesh)
var level: int = 1
var hp_pct: int = 100
var flags: int = 0
var flags2: int = 0
## Players under an illusion of a creature: the model to draw instead (a race illusion arrives as `model`).
var illusion_model: String = ""
var mount_model: String = ""  # Phase 33: players: the mount ridden ("" = on foot)
var carry: String = ""  # Phase 43: mobs: the item visual carried home in its arms ("" = nothing)
var wares: Array = []  # Phase 49: and what lies on it, if it is a hawker's tray (item visual ids, "" = sold out)
## Pets: the owning player's entity id (0 = wild).
var owner_id: int = 0
var equipment: Variant = null  # players: {main_hand, off_hand, ranged} item ids worn (Phase 5)
var scale_factor: float = 1.0
## A corpse spawned right where something just died plays its death clip instead of appearing dead.
var fresh_death: bool = false
var visual: CharacterVisual
var _buffer: Array[Dictionary] = []
var _tag: Label3D
var guild: String = ""  # players: their guild, shown under the name
var crest: int = 0  # Phase 77: and its crest, on their cloak
var title: String = ""  # players: the title they go by, after the name (Phase 61)
var deed_mark: int = 0  # players: what their deeds have earned (Phase 69, deed_mark.gd)
var _last_pos: Vector3 = Vector3.ZERO
var _has_last: bool = false
var _speed: float = 0.0
var _backward: bool = false
var _face_target: WeakRef = null
var _face_until: float = 0.0
var _casting_at: WeakRef = null
var _now: float = 0.0


func setup(spawn: Dictionary, server_time: float) -> void:
	entity_id = int(spawn["entity_id"])
	_apply_spawn(spawn)
	var pos: Vector3 = Vector3(float(spawn["x"]), float(spawn["y"]), float(spawn["z"]))
	position = pos
	rotation.y = float(spawn["yaw"])
	push_state(server_time, pos, float(spawn["yaw"]), hp_pct, flags, flags2)


func _apply_spawn(spawn: Dictionary) -> void:
	kind = int(spawn["kind"])
	display_name = str(spawn["name"])
	model = str(spawn["race"])
	class_id = str(spawn["class_id"])
	gender = int(spawn.get("gender", 0))
	chosen_look = int(spawn.get("look", 0))
	level = int(spawn["level"])
	hp_pct = int(spawn["hp_pct"])
	flags = int(spawn["flags"])
	flags2 = int(spawn.get("flags2", 0))
	illusion_model = str(spawn.get("model", ""))
	mount_model = str(spawn.get("mount", "")) if kind == KIND_PLAYER else ""
	carry = str(spawn.get("carry", "")) if kind == KIND_MOB else ""  # Phase 43
	wares = (spawn.get("wares", []) as Array).duplicate() if kind == KIND_MOB else []
	owner_id = int(spawn.get("owner_id", 0))
	scale_factor = clampf(float(spawn["scale"]), 0.1, 10.0)
	guild = str(spawn.get("guild", ""))
	crest = int(spawn.get("crest", 0))
	title = str(spawn.get("title", "")) if kind == KIND_PLAYER else ""
	deed_mark = int(spawn.get("mark", 0)) if kind == KIND_PLAYER else 0
	if (kind == KIND_PLAYER or is_companion()) and spawn.has("main_hand"):
		equipment = VisualLibrary.gear_shown(spawn)


## A repeated EntitySpawn for a known id refreshes name/level/state without a respawn; a new look
## (an illusion starting or ending, a charmed mob changing hands) rebuilds the body.
func refresh(spawn: Dictionary) -> void:
	var before: Dictionary = look()
	_apply_spawn(spawn)
	if visual != null and look() != before:
		_rebuild_visual()
	set_crest(crest)
	if _tag != null:
		_tag.text = _tag_text()
		_tag.modulate = _tag_color()
		DeedMark.show_on(_tag, deed_mark)
	_sync_flags(false)


## Phase 77: their guild has another crest (EntityCrest).
func set_crest(to: int) -> void:
	crest = to
	if visual != null:
		visual.set_crest(to)


## Phase 75: they have been to a barber (EntityLook).
func set_chosen_look(to: int) -> void:
	if to == chosen_look:
		return
	chosen_look = to
	if visual != null:
		_rebuild_visual()


func _rebuild_visual() -> void:
	var old: CharacterVisual = visual
	if old != null:
		remove_child(old)
	visual = CharacterVisual.new()
	visual.name = "Visual"
	visual.build(look(), scale_factor)
	add_child(visual)
	visual.carry_state_from(old)  # casting and the rest survive a change of outfit
	if old != null:
		old.queue_free()
	move_child(visual, 0)
	if _tag != null:
		_tag.position = Vector3(0.0, visual.nameplate_height(), 0.0)
	_sync_flags(true)


## What this entity looks like: players (and fresh player corpses, which carry the owner's class)
## by race, gender and class; everything else by its model id.
func look() -> Dictionary:
	var is_player_look: bool = kind == KIND_PLAYER or (kind == KIND_CORPSE and class_id != "") or is_companion()
	if kind == KIND_PLAYER and illusion_model != "":
		return VisualLibrary.with_mount(VisualLibrary.mob_look(illusion_model), mount_model)
	if is_player_look:
		return VisualLibrary.with_mount(VisualLibrary.player_look(model, gender, class_id, equipment if kind != KIND_CORPSE else null, chosen_look),
			mount_model)
	if kind == KIND_NPC and class_id == "mount":
		return VisualLibrary.rail_look(model)  # Phase 50
	return VisualLibrary.with_carry(VisualLibrary.mob_look(model), carry, wares)


## Phase 43: what a mob carries home in its arms changed (EntityEquipment.carry, an item visual id; "" = nothing).
## Phase 49: or what lies on it (its wares).
func set_carry(visual_id: String, on_it: Array = []) -> void:
	if visual_id == carry and on_it == wares:
		return
	carry = visual_id
	wares = on_it.duplicate()
	if visual != null:
		visual.set_carry(VisualLibrary.carry_visual(carry, wares))


## What the player wears changed (EntityEquipment): redraw what it holds.
func set_equipment(held: Dictionary) -> void:
	if equipment is Dictionary and equipment == held:
		return
	var before: Dictionary = look()
	equipment = held
	if visual != null and look() != before:
		_rebuild_visual()


func _ready() -> void:
	visual = CharacterVisual.new()
	visual.name = "Visual"
	visual.build(look(), scale_factor)
	add_child(visual)
	visual.set_crest(crest)
	_tag = Label3D.new()
	_tag.text = _tag_text()
	_tag.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	var tag_y: float = visual.nameplate_height()
	if kind == KIND_CORPSE:
		tag_y = maxf(0.6, tag_y * 0.4)
	_tag.position = Vector3(0.0, tag_y, 0.0)
	_tag.font_size = 36 if kind != KIND_CORPSE else 28
	_tag.outline_size = 10
	_tag.modulate = _tag_color()
	_tag.no_depth_test = true
	add_child(_tag)
	DeedMark.show_on(_tag, deed_mark)
	_sync_quest_sign()
	if kind == KIND_CORPSE:
		visual.anim.set_dead(true, not fresh_death)
	_sync_flags(true)


## Phase 15: the raid marked this mob (1..3) or took the mark off (0).
func set_raid_mark(slot: int) -> void:
	if slot == raid_mark:
		return
	raid_mark = slot
	if _tag != null:
		_tag.text = _tag_text()
		_tag.modulate = _tag_color()


## Phase 60: a sign over the name of one with a quest for us (1: gold "!", 2, a bounty: blue "!") or waiting for us
## (3: gold "?"); 0 takes it off.
func set_quest_mark(mark: int) -> void:
	if mark == quest_mark:
		return
	quest_mark = mark
	_sync_quest_sign()


func _sync_quest_sign() -> void:
	if _tag == null:
		return
	if quest_mark == 0:
		if _sign != null:
			_sign.queue_free()
			_sign = null
		return
	if _sign == null:
		_sign = Label3D.new()
		_sign.name = "QuestSign"
		_sign.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		_sign.font_size = 110
		_sign.outline_size = 26
		_sign.no_depth_test = true
		_sign.vertical_alignment = VERTICAL_ALIGNMENT_BOTTOM
		_tag.add_child(_sign)  # it grows and shrinks with the name it stands on
	_sign.position = Vector3(0.0, 0.05 + 0.13 * float(_tag.text.count("\n") + 1), 0.0)
	_sign.text = quest_sign(quest_mark)
	_sign.modulate = quest_color(quest_mark)


static func quest_sign(mark: int) -> String:
	return "?" if mark == 3 else ("!" if mark > 0 else "")


static func quest_color(mark: int) -> Color:
	return Color(0.45, 0.78, 1.0) if mark == 2 else Color(1.0, 0.82, 0.2)


func _tag_text() -> String:
	if raid_mark > 0:
		return "%s %d %s\n%s" % [MARK_SIGNS[raid_mark - 1], raid_mark, MARK_SIGNS[raid_mark - 1], display_name]
	if kind == KIND_NPC and class_id != "":
		return "%s\n<%s>" % [display_name, str(ROLE_TITLES.get(class_id, class_id.capitalize()))]
	if kind == KIND_MOB and (flags2 & FLAG2_CHARMED) != 0:
		return "%s\n<charmed>" % display_name
	if is_companion() and guild != "":
		return "%s\n<%s>" % [display_name, guild]
	if service_role() != "":
		return "%s\n<%s>" % [display_name, str(WALKER_TITLES.get(class_id, class_id.capitalize()))]
	if kind == KIND_PLAYER:
		var known_as: String = display_name if title == "" else "%s %s" % [display_name, title]
		return known_as if guild == "" else "%s\n<%s>" % [known_as, guild]
	return display_name


func _tag_color() -> Color:
	if raid_mark > 0:
		return MARK_COLORS[raid_mark - 1]
	match kind:
		KIND_MOB:
			if (flags2 & FLAG2_PET) != 0:
				return Color(0.6, 1.0, 0.85)
			if (flags2 & FLAG2_CIVILIAN) != 0:
				return NPC_COLOR if service_role() != "" else CIVILIAN_COLOR
			return Color(1.0, 0.75, 0.6)
		KIND_CORPSE:
			return Color(0.7, 0.7, 0.7)
		KIND_NPC:
			return NPC_COLOR
	return Color(0.85, 0.92, 1.0)


## Push the server flags into the animation state. `initial`: we just arrived, so someone already
## dead shows the finished death pose instead of dying again in front of us.
func _sync_flags(initial: bool) -> void:
	if visual == null:
		return
	var a: RefCounted = visual.anim
	if kind != KIND_CORPSE:
		# Feigning death looks like death (that is the point).
		visual.anim.set_dead((flags & FLAG_DEAD) != 0 or (flags2 & FLAG2_FEIGNED) != 0, initial)
	set_ghost(visual, (flags2 & FLAG2_HIDDEN) != 0)
	a.set("sitting", (flags & FLAG_SITTING) != 0)
	a.set("stunned", (flags & (FLAG_STUNNED | FLAG_MEZZED)) != 0)
	a.set("in_combat", (flags & FLAG_IN_COMBAT) != 0)
	_working = (flags2 & FLAG2_WORKING) != 0  # (Phase 48: or a mob busy by its camp's fire)
	_sync_casting_pose()
	# Lasting state effects (stun stars, mez swirl, root vines, ...): effects.json "states".
	var fx: Node = get_tree().get_first_node_in_group("fx") if is_inside_tree() else null
	if fx != null:
		var alive: bool = (flags & FLAG_DEAD) == 0 and kind != KIND_CORPSE
		fx.call("set_states", self, {"stunned": alive and (flags & FLAG_STUNNED) != 0, "mezzed": alive and (flags & FLAG_MEZZED) != 0,
			"rooted": alive and (flags & FLAG_ROOTED) != 0, "fleeing": alive and (flags & FLAG_FLEEING) != 0,
			"charmed": alive and (flags2 & FLAG2_CHARMED) != 0})


func is_alive() -> bool:
	return kind != KIND_CORPSE and (flags & FLAG_DEAD) == 0


func is_pet() -> bool:
	return kind == KIND_MOB and (flags2 & FLAG2_PET) != 0


## Phase 62: someone's hired companion: a pet with a player's race, class and gear.
func is_companion() -> bool:
	return is_pet() and class_id != ""


## Phase 36: townsfolk going about their day: never a foe, so Tab and the autotest pass them by.
func is_civilian() -> bool:
	return kind == KIND_MOB and (flags2 & FLAG2_CIVILIAN) != 0


## Phase 46: what a townsperson does for players ("vendor", "questgiver"; "" = just passes the time of day, or not a
## townsperson). The server says so in the spawn's class_id, as for an NPC.
func service_role() -> String:
	return class_id if is_civilian() else ""


## Phase 37: the names of the mobs that answer a hail (world.json's "talkers", from their bark sets), read once.
static var _talkers: Dictionary = {}
static var _talkers_read: bool = false
static var _guards: Dictionary = {}  # Phase 78


static func talkers() -> Dictionary:
	if not _talkers_read:
		_talkers_read = true
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string("res://data/world.json")) if FileAccess.file_exists("res://data/world.json") else null
		if parsed is Dictionary and (parsed as Dictionary).get("talkers") is Array:
			for n: Variant in (parsed as Dictionary)["talkers"] as Array:
				_talkers[str(n)] = true
			for n: Variant in (parsed as Dictionary).get("guards", []) as Array:
				_guards[str(n)] = true
	return _talkers


## Phase 78: one of a city's watch.
func is_guard() -> bool:
	talkers()  # (reads both lists)
	return kind == KIND_MOB and not is_pet() and _guards.has(display_name)


## Phase 37: someone to hail (the target window's Talk button): a townsperson, or a guard or anyone else who
## has hail lines, wherever they stand; never a player's pet.
func can_hail() -> bool:
	return is_civilian() or (kind == KIND_MOB and not is_pet() and talkers().has(display_name))


## A mob that can be fought: not a pet, not a townsperson.
func is_prey() -> bool:
	return kind == KIND_MOB and not is_pet() and not is_civilian()


## Hidden and invisible characters are drawn faintly (to the people who can still see them at all).
static func set_ghost(root: Node, on: bool) -> void:
	if root == null:
		return
	for n: Node in root.find_children("*", "GeometryInstance3D", true, false):
		(n as GeometryInstance3D).transparency = 0.7 if on else 0.0


## Body radius in metres (click picking, selection).
func radius() -> float:
	return visual.collision_radius() if visual != null else 0.5 * scale_factor


## Where its body is drawn: its own place, but for a mount that has stepped up to the trough (Phase 56).
func drawn_at() -> Vector3:
	return global_transform * visual.stepped() if visual != null else global_position


## The point to aim at when picking or projecting: mid-body.
func pick_point() -> Vector3:
	var h: float = visual.nameplate_height() if visual != null else 1.8 * scale_factor
	return drawn_at() + Vector3(0.0, h * (0.2 if kind == KIND_CORPSE else 0.45), 0.0)


func set_selected(selected: bool) -> void:
	if _tag != null:
		_tag.modulate = Color(1.0, 1.0, 0.55) if selected else _tag_color()
		_tag.outline_modulate = Color(0.35, 0.2, 0.0) if selected else Color.BLACK


func push_state(t: float, pos: Vector3, yaw: float, hp: int, f: int, f2: int = 0) -> void:
	hp_pct = hp
	if f != flags or f2 != flags2:
		var tag_changed: bool = (f2 & (FLAG2_PET | FLAG2_CHARMED | FLAG2_CIVILIAN)) != (flags2 & (FLAG2_PET | FLAG2_CHARMED | FLAG2_CIVILIAN))
		flags = f
		flags2 = f2
		_sync_flags(false)
		if tag_changed and _tag != null:
			_tag.text = _tag_text()
			_tag.modulate = _tag_color()
	if _buffer.size() > 0 and t <= float(_buffer.back()["t"]):
		return
	_buffer.append({"t": t, "pos": pos, "yaw": yaw})
	if _buffer.size() > MAX_BUFFER:
		_buffer.pop_front()


# ------------------------------------------------------------------------------ animation events

## A melee swing (or ability) by this entity at `target`.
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


## Phase 17: a spell cast and work at a station (kFlag2Working) both show the casting pose; each ends
## only its own share.
var _spell_casting: bool = false
var _working: bool = false


func _sync_casting_pose() -> void:
	if visual != null:
		visual.busy = _working and kind == KIND_MOB and visual.can_be_busy()  # Phase 48: bent over its work, not casting
		visual.anim.casting = _spell_casting or (_working and not visual.busy)


func is_working() -> bool:
	return _working


func on_cast_start(target: Node3D) -> void:
	_spell_casting = true
	_sync_casting_pose()
	_casting_at = weakref(target) if target != null and target != self else null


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


## Yaw toward whatever we are fighting or casting at, or NAN.
func face_yaw() -> float:
	var t: Node3D = null
	if _casting_at != null:
		t = _casting_at.get_ref() as Node3D
	if t == null and _face_target != null and _now < _face_until:
		t = _face_target.get_ref() as Node3D
	if t == null or not is_instance_valid(t):
		return NAN
	var d: Vector3 = t.global_position - global_position
	if Vector2(d.x, d.z).length() < 0.05:
		return NAN
	return atan2(-d.x, -d.z)


# ------------------------------------------------------------------------------ per frame

func update_render(render_time: float) -> void:
	if _buffer.is_empty() or kind == KIND_CORPSE or kind == KIND_NPC:
		return
	var first: Dictionary = _buffer[0]
	if render_time <= float(first["t"]):
		_apply(first["pos"], float(first["yaw"]))
		return
	for i: int in range(_buffer.size() - 1):
		var a: Dictionary = _buffer[i]
		var b: Dictionary = _buffer[i + 1]
		var tb: float = float(b["t"])
		if render_time <= tb:
			var ta: float = float(a["t"])
			var w: float = clampf((render_time - ta) / maxf(tb - ta, 0.0001), 0.0, 1.0)
			var pa: Vector3 = a["pos"]
			var pb: Vector3 = b["pos"]
			_apply(pa.lerp(pb, w), lerp_angle(float(a["yaw"]), float(b["yaw"]), w))
			# Drop samples we will never need again.
			for _n: int in range(i):
				_buffer.pop_front()
			return
	var last: Dictionary = _buffer.back()
	_apply(last["pos"], float(last["yaw"]))


## Animate: ground speed from how far we moved this frame (smoothed), then the visual's state machine.
## Phase 38: where speech bubbles sit: just over the name tag (each of its lines, at its distance scale).
func bubble_point() -> Vector3:
	if _tag == null or not is_inside_tree():
		return global_position + Vector3.UP * 2.2 if is_inside_tree() else position + Vector3.UP * 2.2
	var lines: int = _tag.text.count("\n") + 1
	return _tag.global_position + Vector3.UP * (0.08 + 0.11 * float(lines) + (0.28 if deed_mark > 0 else 0.0)) * _tag.scale.y


## Phase 38: bubbles show while the entity is drawn (not past the quality level's distance).
func bubble_visible() -> bool:
	return is_inside_tree() and visible and (_tag == null or _tag.visible)


## Phase 16: a name tag's scale at `distance` metres from the camera.
static func tag_scale(distance: float) -> float:
	return clampf(distance / TAG_REF_DISTANCE, TAG_MIN_SCALE, TAG_MAX_SCALE)


func _scale_tag() -> void:
	if _tag == null or not is_inside_tree():
		return
	var cam: Camera3D = get_viewport().get_camera_3d()
	if cam != null:
		_tag.scale = Vector3.ONE * tag_scale(cam.global_position.distance_to(_tag.global_position))


func update_visual(delta: float) -> void:
	_now += delta
	_scale_tag()
	if visual == null or delta <= 0.0:
		return
	if _has_last:
		var v: Vector3 = (position - _last_pos) / delta
		v.y = 0.0
		var k: float = 1.0 - exp(-delta * 10.0)
		var inst: float = v.length()
		if inst > 40.0:
			inst = 0.0  # a teleport, not a sprint
		_speed = lerpf(_speed, inst, k)
		var fwd: Vector3 = Vector3(-sin(rotation.y), 0.0, -cos(rotation.y))
		_backward = inst > 0.3 and v.normalized().dot(fwd) < -0.3
	_last_pos = position
	_has_last = true
	# Far characters animate less often, and past the quality level's distance not at all (Phase 9).
	var cam: Camera3D = get_viewport().get_camera_3d() if is_inside_tree() else null
	var shown: bool = true
	if cam != null:
		shown = visual.set_distance(cam.global_position.distance_to(global_position))
	if _tag != null:
		_tag.visible = shown
	visual.perch = _seat_under()
	visual.sleeper = kind == KIND_MOB  # Phase 58: dozes sitting at night (a camp's sleepers, its watch nodding off)
	if not shown:
		visual.talk_pass(delta)  # Phase 52: a line said out of sight is not gestured once it comes into sight
		visual.morning_pass()  # Phase 58: nor a waking it missed
	if shown:
		var was_changing: bool = visual.height_changing()  # so the step that ends a hop still moves the tag
		visual.step(delta, _speed, _backward, rotation.y, face_yaw())
		if _tag != null and kind != KIND_CORPSE and (was_changing or visual.height_changing()):  # Phase 35: the tag rides with the seat
			_tag.position.y = visual.nameplate_height()
		if _tag != null and visual.manners != null:
			_tag.position = Vector3(visual.stepped().x, _tag.position.y, visual.stepped().z)


## Phase 48: how high the top of what a mob sits on is (a giant on its rock by the fire); NAN on the ground, or standing.
func _seat_under() -> float:
	if kind != KIND_MOB or (flags & FLAG_SITTING) == 0 or not is_inside_tree():
		return NAN
	var stock: Node = get_tree().get_first_node_in_group("camp_stock")
	return float(stock.call("seat_at", position)) if stock != null else NAN


func _apply(pos: Vector3, yaw: float) -> void:
	position = pos
	rotation.y = yaw
