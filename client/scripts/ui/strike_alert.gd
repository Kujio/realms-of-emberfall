## Phase 60: a strike in words, under your feet and over the cast bar (above, the creature's own words are in the way):
## what is coming and how long until it lands. Red and larger while you stand where it will land, amber while you do not.
extends Control

const DANGER: Color = Color(1.0, 0.42, 0.3)
const CALM: Color = Color(1.0, 0.8, 0.45)
const GOOD: Color = Color(0.6, 1.0, 0.7)  # Phase 85: where it wants you
const WIDTH: float = 340.0

var _panel: ColorRect  # dark, behind the words: they stand over the red ground itself
var _label: Label
var _bar: ColorRect
var _back: ColorRect
## What it says ("" = nothing), for tests.
var text: String = ""
var danger: bool = false


func _ready() -> void:
	name = "StrikeAlert"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	offset_left = -WIDTH * 0.5
	offset_right = WIDTH * 0.5
	offset_top = -248.0
	offset_bottom = -202.0
	_panel = ColorRect.new()
	_panel.color = Color(0.04, 0.02, 0.03, 0.62)
	_panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(_panel)
	_label = Label.new()
	_label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_label.set_anchors_and_offsets_preset(Control.PRESET_TOP_WIDE)
	_label.add_theme_color_override("font_outline_color", Color(0, 0, 0))
	_label.add_theme_constant_override("outline_size", 6)
	add_child(_label)
	_back = ColorRect.new()
	_back.color = Color(0, 0, 0, 0.55)
	_back.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_back.position = Vector2(WIDTH * 0.5 - 100.0, 38.0)
	_back.size = Vector2(200.0, 6.0)
	add_child(_back)
	_bar = ColorRect.new()
	_bar.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_bar.position = _back.position
	_bar.size = _back.size
	add_child(_bar)
	visible = false


## Phase 85: what a strike asks for, by its kind (strike_marks.gd), and whether you stand in it.
static func words(strike: Dictionary, inside: bool) -> String:
	var what: String = str(strike["ability"])
	match int(strike.get("kind", 0)):
		1:
			return ("%s: stay together!" if inside else "%s: share it, into the blue!") % what
		2:
			return "%s: hold this mark!" % what if inside else "%s: %d in every blue mark!" % [what, int(strike.get("need", 1))]
	return ("%s: get clear!" if inside else "%s") % what


## `strike`: the one to tell of (strike_marks.gd), {} for none; `inside`: it will hit where you stand.
func show_strike(strike: Dictionary, inside: bool) -> void:
	visible = not strike.is_empty()
	var gathers: bool = visible and int(strike.get("kind", 0)) != 0
	danger = visible and inside != gathers  # (out of the red; into the blue)
	text = "" if not visible else words(strike, inside)
	if not visible:
		return
	var c: Color = DANGER if danger else (GOOD if gathers else CALM)
	_label.text = text
	_label.add_theme_font_size_override("font_size", 26 if danger else 18)
	_label.add_theme_color_override("font_color", c)
	var wide: float = maxf(_label.get_minimum_size().x, _back.size.x) + 24.0
	_panel.position = Vector2((WIDTH - wide) * 0.5, -2.0)
	_panel.size = Vector2(wide, 52.0)
	_bar.color = c
	_bar.size.x = _back.size.x * clampf(float(strike["left"]) / float(strike["warn"]), 0.0, 1.0)
