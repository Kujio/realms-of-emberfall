## Phase 65: world events on the screen. In the zone where one is on: how it goes, what to do and what we have done so
## far, over the quest tracker. Anywhere else: that there is one, until it is over or we wave it away, with the way there
## from a city. The server says all of it (EventState, WorldEvents); the clock runs on here in between.
extends Control

signal go_requested(event_id: String)
## Something to be told large: a line over a name (the world shows its banner).
signal announced(over: String, title: String)
## How low on the screen the panel reaches (its top, while there is none), for what stands under it.
signal height_changed(bottom: float)

const UIArt := preload("res://scripts/ui/ui_art.gd")
const UI := preload("res://scripts/ui/ui.gd")

const RAID: int = 0
const RIFT: int = 1
const GIANT: int = 2
const SIEGE: int = 3  # Phase 69: raiders at a city's own gate
const MUSTER: int = 1
const RUNNING: int = 2
const WON: int = 3
const LOST: int = 4
const KIND_TEXT: Array[String] = ["raid", "rift", "wandering giant", "city attack"]
const KIND_COLOR: Array[Color] = [Color("#d0503a"), Color("#a04fd8"), Color("#c98a3a"), Color("#e23a5a")]
const PARTS: Array[String] = ["You have done nothing here yet", "You are lending a hand", "You are doing your share", "You are among the foremost"]

const WIDTH: float = 280.0
const TOP: float = 230.0  # under the minimap

## The last of each (a WorldEvent, an EventState), {} while there is none.
var elsewhere: Dictionary = {}
var here: Dictionary = {}
## Phase 66: down in a delve, nothing that is on elsewhere matters.
var out_of_the_way: bool = false
var _elsewhere_until: float = 0.0  # seconds of our own clock
var _here_until: float = 0.0
## The event (by id) whose card was closed, and the one already told: both outlast this window, which is a new one in each zone.
static var _waved_off: String = ""
static var _told: String = ""

var _panel: PanelContainer
var _title: Label
var _kind: Label
var _time: Label
var _what: Label
var _bar: ProgressBar
var _bar_fill: StyleBox
var _count: Label
var _part: Label
var _watch: Label   # Phase 69: how many of the city's guards still hold
var _stakes: Label  # ... and what comes of losing it
var _go: Button
var _close: Button
var _clock: float = 0.0


func _ready() -> void:
	name = "EventUi"
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_panel = PanelContainer.new()
	_panel.name = "EventPanel"
	_panel.mouse_filter = Control.MOUSE_FILTER_PASS
	_panel.add_theme_stylebox_override("panel", UIArt.hud_style(_plain()))
	_panel.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	_panel.offset_left = -WIDTH - 20.0
	_panel.offset_right = -20.0
	_panel.offset_top = TOP
	_panel.custom_minimum_size = Vector2(WIDTH, 0.0)
	_panel.visible = false
	add_child(_panel)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 2)
	_panel.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	_title = Label.new()
	_title.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	UIArt.style_heading(_title, 16)
	head.add_child(_title)
	_time = _line(head, 14, Color("#f2e6c4"))
	_time.autowrap_mode = TextServer.AUTOWRAP_OFF
	_time.custom_minimum_size = Vector2.ZERO
	_close = Button.new()
	_close.text = "x"
	_close.flat = true
	_close.tooltip_text = "Leave it to others"
	_close.pressed.connect(wave_off)
	head.add_child(_close)
	_kind = _line(box, 12, Color("#b9ab8c"))
	_what = _line(box, 13, Color("#efe9da"))
	_bar = ProgressBar.new()
	_bar.custom_minimum_size = Vector2(0.0, 9.0)
	_bar.show_percentage = false
	_bar.max_value = 1.0
	_bar.step = 0.001
	_bar.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_bar_fill = UIArt.style_bar(_bar, KIND_COLOR[RAID])
	box.add_child(_bar)
	_count = _line(box, 13, Color("#efe9da"))
	_watch = _line(box, 12, Color("#9fc4e8"))
	_part = _line(box, 12, Color("#9fd08a"))
	_stakes = _line(box, 12, Color("#e8a070"))
	_go = Button.new()
	_go.name = "Go"
	_go.text = "Go there"
	_go.tooltip_text = "The herald's rider takes you to where people gather"
	_go.pressed.connect(func() -> void: go_requested.emit(str(elsewhere.get("id", ""))))
	box.add_child(_go)
	_panel.minimum_size_changed.connect(_fit, CONNECT_DEFERRED)
	_panel.resized.connect(_tell_height)
	_panel.visibility_changed.connect(_tell_height)


func _plain() -> StyleBoxFlat:
	var s: StyleBoxFlat = StyleBoxFlat.new()
	s.bg_color = Color(0.07, 0.06, 0.06, 0.72)
	s.set_corner_radius_all(6)
	s.set_content_margin_all(8.0)
	return s


func _line(parent: Control, size_px: int, color: Color) -> Label:
	var l: Label = Label.new()
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	l.custom_minimum_size = Vector2(WIDTH - 24.0, 0.0)
	l.mouse_filter = Control.MOUSE_FILTER_IGNORE
	l.add_theme_font_size_override("font_size", size_px)
	l.add_theme_color_override("font_color", color)
	l.add_theme_color_override("font_outline_color", Color(0, 0, 0))
	l.add_theme_constant_override("outline_size", 3)
	parent.add_child(l)
	return l


## Phase 68: a panel grows with its text by itself, but never shrinks again; and how tall wrapped text is, is known only
## once it has been laid out.
func _fit() -> void:
	if _panel.size.y > _panel.get_combined_minimum_size().y:
		_panel.reset_size()


func _tell_height() -> void:
	height_changed.emit(TOP + _panel.size.y + 8.0 if _panel.visible else TOP)


# ---------------------------------------------------------------- what the server says

## A WorldEvents message: what is on, anywhere.
func set_events(msg: Dictionary) -> void:
	var was: String = str(elsewhere.get("id", ""))
	var list: Array = msg["events"] as Array
	elsewhere = (list[0] as Dictionary) if not list.is_empty() else {}
	if elsewhere.is_empty():
		_waved_off = ""
		_told = ""
	else:
		_elsewhere_until = _clock + float(int(elsewhere["seconds"]))
		var id: String = str(elsewhere["id"])
		# (Phase 68: not down in a delve. It is told on the way out, if it is still to come.)
		if id != was and id != _told and bool(elsewhere["suits"]) and not out_of_the_way:
			_told = id
			if int(elsewhere["phase"]) == MUSTER:
				announced.emit("The heralds call! %s, %s" % [str(elsewhere["zone"]), str(elsewhere["place"])], str(elsewhere["name"]))
	refresh()


## An EventState message: how the one in our zone goes (phase 0: there is none).
func set_state(msg: Dictionary) -> void:
	var before: int = int(here.get("phase", 0))
	var phase: int = int(msg["phase"])
	here = msg if phase != 0 else {}
	if phase != 0:
		_here_until = _clock + float(int(msg["seconds"]))
	if phase != before and before != 0 and bool(msg["counts"]) and not out_of_the_way:  # (the first word of one is only how it stands)
		match phase:
			RUNNING:
				announced.emit("It begins", str(msg["name"]))
			WON:
				announced.emit(str(msg["name"]), "Won")
			LOST:
				announced.emit(str(msg["name"]), "Lost")
	refresh()


## Someone comes into the world anew (not from another zone): what they closed or were told before is long ago.
static func forget() -> void:
	_waved_off = ""
	_told = ""


func wave_off() -> void:
	_waved_off = str(elsewhere.get("id", ""))
	refresh()


## Where what it is about is, for the maps and the ground: EventMarks ([{"x", "z", "what"}, ...]).
func marks() -> Array:
	return here.get("marks", []) as Array


## For the world map: zone id -> what is on there.
func by_zone() -> Dictionary:
	if elsewhere.is_empty():
		return {}
	return {str(elsewhere["zone_id"]): "%s (a %s), %s" % [str(elsewhere["name"]), kind_text(int(elsewhere["kind"])), str(elsewhere["place"])]}


# ---------------------------------------------------------------- in words

static func kind_text(kind: int) -> String:
	return KIND_TEXT[clampi(kind, 0, KIND_TEXT.size() - 1)]


static func clock_text(seconds: int) -> String:
	return "%d:%02d" % [maxi(0, seconds) / 60, maxi(0, seconds) % 60]


## How far along it is (0..1).
static func share_done(st: Dictionary) -> float:
	return clampf(float(int(st["done"])) / float(maxi(1, int(st["want"]))), 0.0, 1.0)


static func count_text(st: Dictionary) -> String:
	match int(st["kind"]):
		RAID, SIEGE:
			return "%d of %d stopped, %d of %d got through" % [int(st["done"]), int(st["want"]), int(st["lost"]), int(st["bears"])]
		RIFT:
			return "%d of %d shards broken" % [int(st["done"]), int(st["want"])]
		_:
			return "%d%% of its health left" % (100 - clampi(int(st["done"]), 0, 100))


## Of an attack on a city: how its watch are holding. "" for anything else.
static func watch_text(st: Dictionary) -> String:
	var of: int = int(st.get("watch_of", 0))
	if of <= 0:
		return ""
	var left: int = int(st.get("watch", 0))
	return "The watch at the gate has fallen" if left <= 0 else "%d of %d of the watch hold the gate" % [left, of]


static func part_text(st: Dictionary) -> String:
	if not bool(st["counts"]):
		return "It is not for your level, and pays you nothing"
	return PARTS[clampi(int(st["tier"]), 0, PARTS.size() - 1)]


# ---------------------------------------------------------------- on the screen

## Whether the panel is up, and for the event here (true) or one elsewhere.
func showing() -> bool:
	return _panel.visible


func shows_here() -> bool:
	return not here.is_empty()


func shown_text() -> String:
	return "\n".join([_title.text, _kind.text, _time.text, _what.text, _count.text if _count.visible else "", _watch.text if _watch.visible else "", _part.text if _part.visible else "", _stakes.text if _stakes.visible else ""])


func refresh() -> void:
	var at_hand: bool = not here.is_empty()
	var afar: bool = not at_hand and not elsewhere.is_empty() and bool(elsewhere["suits"]) and str(elsewhere["id"]) != _waved_off
	_panel.visible = (at_hand or afar) and not out_of_the_way
	if not _panel.visible:
		return
	var e: Dictionary = here if at_hand else elsewhere
	var kind: int = clampi(int(e["kind"]), 0, KIND_COLOR.size() - 1)
	var phase: int = int(e["phase"])
	_title.text = str(e["name"])
	_title.add_theme_color_override("font_color", KIND_COLOR[kind].lightened(0.45))
	_close.visible = afar
	_go.visible = afar and bool(e["may_go"])
	_bar.visible = at_hand and (phase == RUNNING or phase == WON)  # (lost, those left have gone and there is nothing to count)
	_count.visible = _bar.visible
	_part.visible = at_hand and phase >= RUNNING
	_watch.text = watch_text(e) if at_hand and phase <= RUNNING else ""
	_watch.visible = _watch.text != ""
	_stakes.text = str(e.get("stakes", "")) if phase <= RUNNING else ""
	_stakes.visible = _stakes.text != ""
	if at_hand:
		_kind.text = "A %s %s" % [kind_text(kind), str(e["place"])]
		_what.text = str(e["note"]) if phase != RUNNING else str(e["goal"])
		UIArt.set_bar_color(_bar_fill, KIND_COLOR[kind])
		_bar.value = share_done(e)
		_count.text = count_text(e)
		_part.text = part_text(e)
		_part.add_theme_color_override("font_color", Color("#9fd08a") if bool(e["counts"]) and int(e["tier"]) > 0 else Color("#b9ab8c"))
	else:
		_kind.text = "A %s, levels %d to %d" % [kind_text(kind), int(e["min_level"]), int(e["max_level"])]
		_what.text = "%s, %s%s" % [str(e["zone"]), str(e["place"]), "" if bool(e["may_go"]) else ". The heralds send people there from any city."]
	_show_time()
	_fit.call_deferred()


func _show_time() -> void:
	var phase: int = int((here if not here.is_empty() else elsewhere).get("phase", 0))
	var left: int = ceili((_here_until if not here.is_empty() else _elsewhere_until) - _clock)
	_time.text = "" if phase >= WON or phase == 0 else ("in " if phase == MUSTER else "") + clock_text(left)


func _process(delta: float) -> void:
	_clock += delta
	if _panel.visible:
		_show_time()
