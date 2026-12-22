## Phase 61: a fight's next stage, told large for a moment across the upper part of the screen: whose fight it is, and
## what the stage is called.
extends Control

const UIArt := preload("res://scripts/ui/ui_art.gd")
const WIDTH: float = 700.0
const HOLD: float = 2.6
const FADE: float = 0.9

var _who: Label
var _name: Label
var _tween: Tween
## What it says ("" once it has faded), for tests.
var text: String = ""


func _ready() -> void:
	name = "StageBanner"
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_preset(Control.PRESET_CENTER_TOP)
	offset_left = -WIDTH * 0.5
	offset_right = WIDTH * 0.5
	offset_top = 128.0  # under the target's frame
	offset_bottom = 210.0
	var box: VBoxContainer = VBoxContainer.new()
	box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	box.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	box.add_theme_constant_override("separation", 0)
	add_child(box)
	_who = Label.new()
	UIArt.style_heading(_who, 17, Color("#e6d8b8"))
	_name = Label.new()
	UIArt.style_title(_name, 34)
	for l: Label in [_who, _name]:
		l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		l.mouse_filter = Control.MOUSE_FILTER_IGNORE
		box.add_child(l)
	visible = false


func announce(who: String, stage_name: String) -> void:
	_who.text = who
	_name.text = stage_name
	text = stage_name
	modulate.a = 1.0
	visible = true
	if _tween != null:
		_tween.kill()
	_tween = create_tween()
	_tween.tween_interval(HOLD)
	_tween.tween_property(self, "modulate:a", 0.0, FADE)
	_tween.tween_callback(func() -> void:
		visible = false
		text = "")
