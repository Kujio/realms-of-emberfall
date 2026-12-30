## Phase 78: a word the first time something matters (content/tips.json), one at a time over the chat window, each shown once on
## this computer (Settings.tips_seen). world.gd says when: note() with one of the tips' `when`. What waits is kept in the
## session (Session.tips_waiting), so that it outlives a zone line. Only for the young: a veteran has met it all.
extends Control

const UIArt := preload("res://scripts/ui/ui_art.gd")
const PATH: String = "res://data/tips.json"
const WIDTH: float = 380.0
const TOP_LEVEL: int = 15  # nobody above this is told anything
const GAP_S: float = 2.0   # between one tip and the next
const FADE_S: float = 0.25
## What is told at once and before the rest, for it is about what is happening now; the others wait for the end of a fight.
const URGENT: Array[String] = ["hurt", "too_strong", "moved_casting"]

## The `when`s that wait, oldest first (the world hands us the session's own).
var waiting: Array[String] = []
var level_source: Callable
## Whether we fight now (a Callable returning bool).
var busy_source: Callable
var shown: String = ""

static var _all: Dictionary = {}

var _panel: PanelContainer
var _title: Label
var _text: Label
var _tween: Tween
var _wait: float = GAP_S


static func all() -> Dictionary:
	if _all.is_empty():
		var doc: Variant = JSON.parse_string(FileAccess.get_file_as_string(PATH)) if FileAccess.file_exists(PATH) else null
		if doc is Dictionary:
			for t: Variant in (doc as Dictionary).get("tips", []):
				_all[str((t as Dictionary)["when"])] = t
	return _all


func _ready() -> void:
	name = "Tips"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_panel = PanelContainer.new()
	_panel.name = "Tip"
	_panel.visible = false
	_panel.mouse_filter = Control.MOUSE_FILTER_STOP
	_panel.custom_minimum_size = Vector2(WIDTH, 0.0)
	var flat: StyleBoxFlat = StyleBoxFlat.new()
	flat.bg_color = Color(0.06, 0.05, 0.05, 0.92)
	flat.border_color = Color(0.7, 0.55, 0.25)
	flat.set_border_width_all(1)
	flat.set_corner_radius_all(4)
	flat.set_content_margin_all(12)
	_panel.add_theme_stylebox_override("panel", UIArt.window_style(flat))
	add_child(_panel)
	# On the left over the chat window: clear of our character and of the cast bar and the gems.
	_panel.anchor_top = 1.0
	_panel.anchor_bottom = 1.0
	_panel.offset_left = 12.0
	_panel.offset_right = 12.0 + WIDTH
	_panel.offset_top = -268.0
	_panel.offset_bottom = -268.0
	_panel.grow_vertical = Control.GROW_DIRECTION_BEGIN
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 6)
	_panel.add_child(box)
	_title = Label.new()
	UIArt.style_heading(_title, 17)
	box.add_child(_title)
	_text = Label.new()
	_text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_text.custom_minimum_size = Vector2(WIDTH - 40.0, 0.0)
	_text.add_theme_font_size_override("font_size", 14)
	box.add_child(_text)
	var row: HBoxContainer = HBoxContainer.new()
	row.alignment = BoxContainer.ALIGNMENT_END
	row.add_theme_constant_override("separation", 8)
	box.add_child(row)
	for b: Array in [["NoMore", "No more tips", stop], ["GotIt", "Got it", dismiss]]:
		var button: Button = Button.new()
		button.name = str(b[0])
		button.text = str(b[1])
		button.focus_mode = Control.FOCUS_NONE  # (Enter opens the chat, and Space must not press it)
		button.pressed.connect(b[2] as Callable)
		row.add_child(button)


## Something happened for which there may be a tip.
func note(when: String) -> void:
	if not Settings.tips or Settings.tips_seen.has(when) or shown == when or waiting.has(when) or not all().has(when):
		return
	if level_source.is_valid() and int(level_source.call()) > TOP_LEVEL:
		return
	waiting.append(when)


func is_showing() -> bool:
	return shown != ""


## The next to be told: what is urgent first; nothing else while we fight.
func next_up() -> String:
	for w: String in waiting:
		if URGENT.has(w):
			return w
	if waiting.is_empty() or (busy_source.is_valid() and bool(busy_source.call())):
		return ""
	return waiting[0]


func _process(delta: float) -> void:
	if not Settings.tips or (level_source.is_valid() and int(level_source.call()) > TOP_LEVEL):
		waiting.clear()
		if shown != "":
			_hide()
		return
	if shown != "":
		return
	_wait -= delta
	if _wait > 0.0:
		return
	var when: String = next_up()
	if when != "":
		waiting.erase(when)
		show_tip(when)


func show_tip(when: String) -> void:
	var t: Dictionary = all().get(when, {})
	if t.is_empty():
		return
	shown = when
	Settings.tip_seen(when)
	_title.text = str(t["title"])
	_text.text = Keybinds.fill(str(t["text"]), Settings.binds)
	_panel.visible = true
	_panel.modulate.a = 0.0
	if _tween != null:
		_tween.kill()
	_tween = create_tween()
	_tween.tween_property(_panel, "modulate:a", 1.0, FADE_S)


func dismiss() -> void:
	_hide()


func stop() -> void:
	Settings.tips = false
	Settings.save()
	waiting.clear()
	_hide()


func _hide() -> void:
	shown = ""
	_wait = GAP_S
	if _tween != null:
		_tween.kill()
	_panel.visible = false
