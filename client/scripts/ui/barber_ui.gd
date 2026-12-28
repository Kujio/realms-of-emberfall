## Phase 75: the barber's window: the choices of our looks beside ourselves as we would be, and what it costs.
## Pure presentation: what is chosen goes out as a signal, and the server says what came of it.
extends Control

signal restyle_chosen(npc_id: int, look: int, cost: int)

const UIArt := preload("res://scripts/ui/ui_art.gd")
const UI := preload("res://scripts/ui/ui.gd")
const WorldUi := preload("res://scripts/ui/world_ui.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const LookChooser := preload("res://scripts/ui/look_chooser.gd")
const ModelPreview := preload("res://scripts/ui/model_preview.gd")

var npc_id: int = 0
var wanted: bool = false  # we have asked a barber ourselves: their answer may open the window
var chooser: LookChooser
var preview: ModelPreview
## Who sits in the chair (a Callable returning {race, gender, class_id, equipment}).
var self_source: Callable

var _win: PanelContainer
var _title: Label
var _text: Label
var _terms: Label
var _pay: Button
var _bare: CheckBox
var _cost: int = 0
var _now: int = 0


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_win = PanelContainer.new()
	_win.name = "BarberWindow"
	_win.visible = false
	_win.mouse_filter = Control.MOUSE_FILTER_STOP
	_win.custom_minimum_size = Vector2(640.0, 0.0)
	add_child(_win)
	WorldUi.place(_win, Control.PRESET_CENTER, -320.0, -290.0)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 6)
	_win.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	_title = Label.new()
	UIArt.style_heading(_title, 18)
	_title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	head.add_child(_title)
	var close: Button = Button.new()
	close.text = "x"
	close.pressed.connect(close_windows)
	head.add_child(close)
	_text = _wrapped(box)
	var both: HBoxContainer = HBoxContainer.new()
	both.add_theme_constant_override("separation", 12)
	box.add_child(both)
	chooser = LookChooser.new()
	both.add_child(chooser)
	var side: VBoxContainer = VBoxContainer.new()
	side.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	both.add_child(side)
	preview = ModelPreview.new()
	preview.custom_minimum_size = Vector2(280.0, 330.0)
	preview.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	preview.close_up = true
	side.add_child(preview)
	_bare = CheckBox.new()
	_bare.text = "Without helmet and mask"
	_bare.button_pressed = true
	_bare.toggled.connect(func(_on: bool) -> void: _show())
	side.add_child(_bare)
	_terms = _wrapped(box)
	_terms.add_theme_color_override("font_color", Color(1.0, 0.85, 0.4))
	var buttons: HBoxContainer = UI.row(box)
	_pay = UI.button(buttons, "Make it so", func() -> void: restyle_chosen.emit(npc_id, chooser.look, _cost))
	UI.button(buttons, "Leave", close_windows)
	chooser.changed.connect(func(_l: int) -> void: _show())


static func _wrapped(parent: Control) -> Label:
	var l: Label = Label.new()
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	l.custom_minimum_size = Vector2(600.0, 0.0)
	parent.add_child(l)
	return l


## A BarberWindow message: when we ask, and after each visit.
func show_window(msg: Dictionary) -> void:
	wanted = false
	npc_id = int(msg["npc_id"])
	_now = int(msg["look"])
	_cost = 0 if int(msg["free"]) > 0 else int(msg["cost"])
	_title.text = str(msg["name"])
	_text.text = str(msg["text"])
	_terms.text = terms(msg)
	var me: Dictionary = self_source.call() if self_source.is_valid() else {}
	var kept: int = chooser.look if _win.visible else _now  # (the price may have changed while we were choosing: we still are)
	_win.visible = true
	chooser.set_people(str(me.get("race", "")), int(me.get("gender", 0)), _now)
	chooser.set_look(kept)


static func terms(msg: Dictionary) -> String:
	if int(msg["free"]) > 0:
		return "This visit costs you nothing. After that: %s." % ItemDb.format_coin(int(msg["cost"]))
	return "For whatever you change: %s." % ItemDb.format_coin(int(msg["cost"]))


func _show() -> void:
	_pay.disabled = chooser.look == _now
	if not _win.visible or not self_source.is_valid():
		return
	var me: Dictionary = self_source.call()
	var worn: Variant = me.get("equipment")
	if worn is Dictionary and _bare.button_pressed:
		worn = (worn as Dictionary).duplicate()
		(worn as Dictionary)["head"] = ""
		(worn as Dictionary)["face"] = ""
	preview.show_character(str(me.get("race", "")), int(me.get("gender", 0)), str(me.get("class_id", "")), worn, chooser.look)


func window_wanted() -> bool:
	return wanted or _win.visible


func any_window_open() -> bool:
	return _win.visible


func close_windows() -> void:
	wanted = false
	_win.visible = false
	preview.clear()  # (nothing turns behind a closed window)
