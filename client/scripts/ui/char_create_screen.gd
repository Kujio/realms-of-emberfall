## Character creation: name, race, gender, class (filtered by race), starting city (filtered by race),
## with a turning model preview that follows every choice.
extends Control

signal finished

const UI := preload("res://scripts/ui/ui.gd")
const UIArt := preload("res://scripts/ui/ui_art.gd")
const ModelPreview := preload("res://scripts/ui/model_preview.gd")
const LookChooser := preload("res://scripts/ui/look_chooser.gd")

var _name: LineEdit
var _race: OptionButton
var _gender: OptionButton
var preview: ModelPreview
var looks: LookChooser  # Phase 75
var _face_btn: Button
var _class: OptionButton
var _city: OptionButton
var _desc: Label
var _status: Label
var _create_btn: Button


func _ready() -> void:
	UI.backdrop(self)
	var all: VBoxContainer = UI.centered_panel(self, 740)
	UI.title(all, "Create a Character", 32)
	UIArt.ornament(all, 300.0)
	var columns: HBoxContainer = HBoxContainer.new()
	columns.add_theme_constant_override("separation", 28)
	all.add_child(columns)
	var box: VBoxContainer = VBoxContainer.new()
	box.custom_minimum_size = Vector2(400.0, 0.0)
	box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	box.add_theme_constant_override("separation", 6)
	columns.add_child(box)
	looks = LookChooser.new()
	columns.add_child(looks)
	_name = UI.field(box, "Name (4-15 letters)", "")
	_name.max_length = 15
	UI.label(box, "Race")
	_race = OptionButton.new()
	box.add_child(_race)
	UI.label(box, "Gender")
	_gender = OptionButton.new()
	_gender.add_item("Female", 0)
	_gender.add_item("Male", 1)
	box.add_child(_gender)
	UI.label(box, "Class")
	_class = OptionButton.new()
	box.add_child(_class)
	UI.label(box, "Starting city")
	_city = OptionButton.new()
	box.add_child(_city)
	_desc = UI.label(box, "")
	_desc.custom_minimum_size = Vector2(0, 84)
	var buttons: HBoxContainer = UI.row(all)
	_create_btn = UI.button(buttons, "Create", _create)
	UI.button(buttons, "Back", func() -> void: finished.emit())
	_status = UI.label(all, "")
	var side: VBoxContainer = VBoxContainer.new()
	side.alignment = BoxContainer.ALIGNMENT_CENTER
	preview = ModelPreview.new()
	side.add_child(preview)
	_face_btn = UI.button(side, "", func() -> void: _look_near(not preview.close_up))
	UI.add_beside_panel(all, side)
	_look_near(false)

	for r: Dictionary in Session.create_options.get("races", []):
		_race.add_item(str(r["name"]))
		_race.set_item_metadata(_race.item_count - 1, r)
	_race.item_selected.connect(func(_i: int) -> void: _on_race_changed())
	_class.item_selected.connect(func(_i: int) -> void: _update_description())
	_gender.item_selected.connect(func(_i: int) -> void: _new_people())
	looks.changed.connect(_on_look)
	_name.text_submitted.connect(func(_t: String) -> void: _create())
	Session.char_create_finished.connect(_on_result)
	_on_race_changed()
	_name.grab_focus()


## Other faces, hair and colours to choose from: begin with the first of each.
func _new_people() -> void:
	if _race.selected >= 0:
		looks.set_people(str((_race.get_item_metadata(_race.selected) as Dictionary)["id"]), _gender.get_selected_id())
	_update_preview()


func _on_look(_look: int) -> void:
	_update_preview()


## The whole of them, or their face from near.
func _look_near(near: bool) -> void:
	preview.close_up = near
	_face_btn.text = "See all of them" if near else "See their face"


func _on_race_changed() -> void:
	_class.clear()
	_city.clear()
	if _race.selected < 0:
		return
	var race: Dictionary = _race.get_item_metadata(_race.selected)
	for cid: String in race["classes"]:
		_class.add_item(Session.class_name_for(cid))
		_class.set_item_metadata(_class.item_count - 1, cid)
	for city: String in race["cities"]:
		_city.add_item(Session.city_name(city))
		_city.set_item_metadata(_city.item_count - 1, city)
	_new_people()
	_update_description()


func _update_description() -> void:
	var text: String = ""
	if _race.selected >= 0:
		var race: Dictionary = _race.get_item_metadata(_race.selected)
		text = str(race.get("description", ""))
	if _class.selected >= 0:
		var cid: String = _class.get_item_metadata(_class.selected)
		for c: Dictionary in Session.create_options.get("classes", []):
			if str(c["id"]) == cid:
				text += "\n" + str(c.get("description", ""))
	_desc.text = text
	_update_preview()


func _update_preview() -> void:
	if _race.selected < 0 or _class.selected < 0:
		preview.clear()
		return
	var race: Dictionary = _race.get_item_metadata(_race.selected)
	preview.show_character(str(race["id"]), _gender.get_selected_id(), str(_class.get_item_metadata(_class.selected)), null, looks.look)


func _create() -> void:
	if _race.selected < 0 or _class.selected < 0 or _city.selected < 0:
		UI.set_status(_status, "Choose a race, class, and city.", true)
		return
	var race: Dictionary = _race.get_item_metadata(_race.selected)
	_create_btn.disabled = true
	UI.set_status(_status, "Creating...", false)
	Session.create_character(_name.text.strip_edges(), str(race["id"]), str(_class.get_item_metadata(_class.selected)),
		str(_city.get_item_metadata(_city.selected)), _gender.get_selected_id(), looks.look)


func _on_result(ok: bool, message: String) -> void:
	_create_btn.disabled = false
	if ok:
		finished.emit()
	else:
		UI.set_status(_status, message, true)


## Used by the autotest driver.
func autotest_create(char_name: String, race_id: String, class_id: String, city_id: String, gender: int = 0, look: int = 0) -> void:
	_name.text = char_name
	_gender.select(clampi(gender, 0, 1))
	for i: int in range(_race.item_count):
		var r: Dictionary = _race.get_item_metadata(i)
		if str(r["id"]) == race_id:
			_race.select(i)
			_on_race_changed()
	for i: int in range(_class.item_count):
		if str(_class.get_item_metadata(i)) == class_id:
			_class.select(i)
	for i: int in range(_city.item_count):
		if str(_city.get_item_metadata(i)) == city_id:
			_city.select(i)
	# select() does not emit item_selected, so refresh the description and preview ourselves.
	looks.set_look(look)
	_update_description()
	_create()
