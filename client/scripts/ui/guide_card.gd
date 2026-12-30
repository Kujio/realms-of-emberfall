## Phase 78: the first steps (and, Phase 79, the lessons of a class), at the head of the quest tracker: what to do now, how it is done with the keys this player has set,
## which way and how far it is, and a button to leave the first steps (pressed twice). Told what to show by world_ui.gd.
extends PanelContainer

signal skipped(quest_id: String)

const UIArt := preload("res://scripts/ui/ui_art.gd")
const WIDTH: float = 284.0
const NEAR: float = 4.0  # metres: here
const SURE_S: float = 4.0  # how long the button waits for a second press
const HUNT: int = 2      # QuestGoal.kind
const WAY_OUT: int = 3

var quest_id: String = ""
## The nearest of the quest's goals, {} while it has none (then nothing is pointed at).
var goal: Dictionary = {}
## Our place, set by world_ui.gd: a Callable returning a Vector3.
var where: Callable

var _title: Label
var _count: Label
var _step: Label
var _how: Label
var _way: HBoxContainer
var _arrow: Control
var _far: Label
var _skip: Button
var _sure_until: int = 0
var _angle: float = 0.0


func _init() -> void:
	name = "GuideCard"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	custom_minimum_size = Vector2(WIDTH, 0.0)
	var flat: StyleBoxFlat = StyleBoxFlat.new()
	flat.bg_color = Color(0.06, 0.05, 0.05, 0.8)
	flat.border_color = Color(0.7, 0.55, 0.25)
	flat.set_border_width_all(1)
	flat.set_corner_radius_all(4)
	flat.set_content_margin_all(9)
	add_theme_stylebox_override("panel", UIArt.hud_style(flat))
	var box: VBoxContainer = VBoxContainer.new()
	box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	box.add_theme_constant_override("separation", 4)
	add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	head.mouse_filter = Control.MOUSE_FILTER_IGNORE
	box.add_child(head)
	_title = Label.new()
	UIArt.style_heading(_title, 16)
	_title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_title.clip_text = true
	head.add_child(_title)
	_count = _label(head, 12, Color(0.72, 0.7, 0.64))
	_step = _label(box, 14, Color(1.0, 0.92, 0.66), true)
	_step.name = "Step"
	_how = _label(box, 13, Color(0.92, 0.91, 0.86), true)
	_how.name = "How"
	var foot: HBoxContainer = HBoxContainer.new()
	foot.mouse_filter = Control.MOUSE_FILTER_IGNORE
	box.add_child(foot)
	_way = HBoxContainer.new()
	_way.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_way.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	foot.add_child(_way)
	_arrow = Control.new()
	_arrow.name = "Arrow"
	_arrow.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_arrow.custom_minimum_size = Vector2(22.0, 22.0)
	_arrow.draw.connect(_draw_arrow)
	_way.add_child(_arrow)
	_far = _label(_way, 12, Color(1.0, 0.85, 0.4))
	_far.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_far.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	_skip = Button.new()
	_skip.name = "Skip"
	_skip.focus_mode = Control.FOCUS_NONE
	_skip.add_theme_font_size_override("font_size", 11)
	_skip.tooltip_text = "Leaves the first steps. The one who gave them to you still has them, should you want them back."
	_skip.pressed.connect(_on_skip)
	foot.add_child(_skip)
	_calm()


func _label(parent: Control, font_size: int, color: Color, wraps: bool = false) -> Label:
	var l: Label = Label.new()
	l.mouse_filter = Control.MOUSE_FILTER_IGNORE
	l.add_theme_font_size_override("font_size", font_size)
	l.add_theme_color_override("font_color", color)
	if wraps:
		l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		l.custom_minimum_size = Vector2(WIDTH - 24.0, 0.0)
	parent.add_child(l)
	return l


## A QuestEntry of first steps or a lesson; `line` is its step in words with the count, `binds` the player's keys (Settings.binds).
func show_quest(q: Dictionary, line: String, binds: Dictionary) -> void:
	if str(q["id"]) != quest_id:
		_calm()
	quest_id = str(q["id"])
	_title.text = str(q["name"])
	_skip.visible = bool(q.get("first_steps", false))  # (a lesson is hidden or given up in the journal, like any quest)
	var steps: int = int(q["steps"])
	_count.text = "Done" if bool(q["ready"]) else "%d of %d" % [mini(int(q["step"]) + 1, steps), steps]
	_step.text = line
	_how.text = Keybinds.fill(str(q.get("how", "")), binds)
	_how.visible = _how.text != ""


## Points at the nearest of these goals (QuestGoal rows of this quest).
func set_goals(rows: Array) -> void:
	goal = {}
	var me: Vector3 = where.call() if where.is_valid() else Vector3.ZERO
	var best: float = INF
	for g: Variant in rows:
		var gd: Dictionary = g
		var d: float = Vector2(float(gd["x"]) - me.x, float(gd["z"]) - me.z).length()
		if d < best:
			best = d
			goal = gd
	_point()


## Which way `to` is from `me`, clockwise from straight ahead for one who looks along `ahead` (all on the ground, x and z).
static func bearing(me: Vector2, to: Vector2, ahead: Vector2) -> float:
	return ahead.angle_to(to - me) if to.distance_to(me) > 0.01 and ahead.length() > 0.001 else 0.0


## "24 m, Drill-Sergeant Osgar Penn", "80 m, way to The Emberglade", "Here".
static func way_text(g: Dictionary, distance: float) -> String:
	var label: String = str(g["label"])
	if int(g["kind"]) == WAY_OUT and label != "":
		label = "way to " + label
	var inside: bool = distance < maxf(NEAR, float(g["radius"]) if int(g["kind"]) == HUNT else 0.0)
	var far: String = "Here" if inside else "%d m" % roundi(distance)
	return "%s, %s" % [far, label] if label != "" else far


func _process(_delta: float) -> void:
	if _sure_until != 0 and Time.get_ticks_msec() > _sure_until:
		_calm()
	if is_visible_in_tree():
		_point()


func _point() -> void:
	_way.modulate.a = 0.0 if goal.is_empty() or not where.is_valid() else 1.0
	if goal.is_empty() or not where.is_valid():
		return
	var at: Vector3 = where.call()
	var me: Vector2 = Vector2(at.x, at.z)
	var to: Vector2 = Vector2(float(goal["x"]), float(goal["z"]))
	var cam: Camera3D = get_viewport().get_camera_3d() if is_inside_tree() else null
	var look: Vector3 = -cam.global_basis.z if cam != null else Vector3.FORWARD
	_angle = bearing(me, to, Vector2(look.x, look.z))
	_far.text = way_text(goal, me.distance_to(to))
	_arrow.queue_redraw()


func _draw_arrow() -> void:
	var c: Vector2 = _arrow.size * 0.5
	var f: Vector2 = Vector2.UP.rotated(_angle)
	var r: Vector2 = Vector2(-f.y, f.x)
	var shape: PackedVector2Array = PackedVector2Array([c + f * 9.0, c - f * 6.0 + r * 6.0, c - f * 2.5, c - f * 6.0 - r * 6.0])
	_arrow.draw_colored_polygon(shape, Color(1.0, 0.82, 0.25))
	shape.append(shape[0])
	_arrow.draw_polyline(shape, Color.BLACK, 1.0, true)


func _calm() -> void:
	_sure_until = 0
	_skip.text = "Skip this"


func _on_skip() -> void:
	if _sure_until == 0:
		_sure_until = Time.get_ticks_msec() + int(SURE_S * 1000.0)
		_skip.text = "Really skip?"
		return
	_calm()
	skipped.emit(quest_id)
