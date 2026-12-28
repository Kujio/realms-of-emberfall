## Phase 75: the choices of a character's looks, for the creation screen and the barber's: a face, hair, a beard and a
## marking to page through, and rows of colours for the skin, the hair and the eyes. What there is to choose from is
## HeadMesh's (data/looks.json). The look is one number, as the server keeps it.
extends VBoxContainer

signal changed(look: int)

const UI := preload("res://scripts/ui/ui.gd")
const UIArt := preload("res://scripts/ui/ui_art.gd")
const HeadMesh := preload("res://scripts/world/head_mesh.gd")
const NAMES: Array[String] = ["Face", "Hair", "Beard", "Marking", "Skin", "Hair colour", "Eyes"]
const SWATCH: Vector2 = Vector2(24.0, 24.0)
const WIDTH: float = 300.0

var look: int = 0
var people: String = ""

var _rows: Array[Control] = []  # one for each part, in HeadMesh's order
var _said: Array[Label] = []  # what is chosen of it
var _swatches: Dictionary = {}  # part -> its FlowContainer
var _rng: RandomNumberGenerator = RandomNumberGenerator.new()
var _back: Button
var _was: int = 0


func _init() -> void:
	add_theme_constant_override("separation", 6)
	custom_minimum_size = Vector2(WIDTH, 0.0)
	_rng.randomize()
	for part: int in range(HeadMesh.PARTS):
		var box: VBoxContainer = VBoxContainer.new()
		box.name = NAMES[part].replace(" ", "")
		box.add_theme_constant_override("separation", 2)
		add_child(box)
		var line: HBoxContainer = HBoxContainer.new()
		line.add_theme_constant_override("separation", 6)
		box.add_child(line)
		var l: Label = Label.new()
		l.text = NAMES[part]
		l.custom_minimum_size = Vector2(92.0, 0.0)
		line.add_child(l)
		var said: Label = Label.new()
		said.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		said.clip_text = true
		said.add_theme_color_override("font_color", Color(1.0, 0.85, 0.4))
		if part < HeadMesh.SKIN:
			said.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
			line.add_child(_pager(part, -1, "<"))
			line.add_child(said)
			line.add_child(_pager(part, 1, ">"))
		else:
			line.add_child(said)
			var flow: HFlowContainer = HFlowContainer.new()
			flow.add_theme_constant_override("h_separation", 4)
			flow.add_theme_constant_override("v_separation", 4)
			box.add_child(flow)
			_swatches[part] = flow
		_rows.append(box)
		_said.append(said)
	var buttons: HBoxContainer = UI.row(self)
	UI.button(buttons, "Surprise me", surprise)
	_back = UI.button(buttons, "As before", func() -> void: set_look(_was))


func _pager(part: int, by: int, sign_text: String) -> Button:
	var b: Button = Button.new()
	b.text = sign_text
	b.custom_minimum_size = Vector2(34.0, 30.0)
	b.tooltip_text = "%s %s" % ["Previous" if by < 0 else "Next", NAMES[part].to_lower()]
	b.pressed.connect(func() -> void: turn(part, by))
	return b


## Whose looks are chosen, and the one to begin with ("As before" goes back to it).
func set_people(race_id: String, gender: int, start: int = 0) -> void:
	var before: String = people
	people = HeadMesh.people_of(race_id, gender)
	_was = start
	if before != people:
		for part: int in _swatches:
			_fill(part)
	set_look(start)


func _fill(part: int) -> void:
	var flow: HFlowContainer = _swatches[part] as HFlowContainer
	for c: Node in flow.get_children():
		flow.remove_child(c)
		c.queue_free()
	for i: int in range(HeadMesh.many(people, part)):
		var b: Button = Button.new()
		b.custom_minimum_size = SWATCH
		b.tooltip_text = HeadMesh.choice_name(people, part, i)
		var c: Color = HeadMesh.shown_colour(people, part, i)
		for state: String in ["normal", "hover", "pressed", "focus", "hover_pressed"]:
			b.add_theme_stylebox_override(state, _swatch_box(c, state != "normal", false))
		b.pressed.connect(func() -> void: choose(part, i))
		flow.add_child(b)


static func _swatch_box(c: Color, lit: bool, chosen: bool) -> StyleBoxFlat:
	var s: StyleBoxFlat = StyleBoxFlat.new()
	s.bg_color = c
	s.set_corner_radius_all(4)
	s.set_border_width_all(3 if chosen else (2 if lit else 1))
	s.border_color = Color(1.0, 0.85, 0.4) if chosen or lit else Color(0.0, 0.0, 0.0, 0.6)
	return s


## The next (or the last) of a part, round and round.
func turn(part: int, by: int) -> void:
	var many: int = HeadMesh.many(people, part)
	if many > 1:
		choose(part, posmod(HeadMesh.unpack(look)[part] + by, many))


func choose(part: int, at: int) -> void:
	if at < 0 or at >= HeadMesh.many(people, part):
		return
	var c: Array[int] = HeadMesh.unpack(look)
	c[part] = at
	UI.sound("ui_click")
	set_look(HeadMesh.pack(c))


func surprise() -> void:
	set_look(HeadMesh.random_look(people, _rng))


func set_look(to: int) -> void:
	look = to
	var c: Array[int] = HeadMesh.unpack(look)
	for part: int in range(HeadMesh.PARTS):
		var many: int = HeadMesh.many(people, part)
		_rows[part].visible = many > 1
		_said[part].text = HeadMesh.choice_name(people, part, c[part])
		if _swatches.has(part):
			var flow: HFlowContainer = _swatches[part] as HFlowContainer
			for i: int in range(flow.get_child_count()):
				(flow.get_child(i) as Button).add_theme_stylebox_override("normal", _swatch_box(HeadMesh.shown_colour(people, part, i), false, i == c[part]))
	_back.disabled = look == _was
	changed.emit(look)
