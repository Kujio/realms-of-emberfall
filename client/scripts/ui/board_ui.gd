## The group board (Phase 64; N, /board, or a city's herald): the notices of players who want company, those that suit
## us first; who asks to join us; and our own notice, to put up, change or take down.
## Pure presentation: what is chosen goes out as signals and the world sends it to the server.
extends Control

signal opened(on: bool)  # the window was opened or closed: only while it is open does the server send the board
signal posted(notice: Dictionary)  # the fields of a BoardPost
signal taken_down
signal joined(notice_id: int, rev: int, ask: bool, group_id: int)  # as shown: rev of the notice, and the group we are in
signal answered(ask_id: int, accept: bool)
signal command(text: String)
signal tell_requested(who: String)

const UIArt := preload("res://scripts/ui/ui_art.gd")

## BoardNotice.kind (server/src/game/board.hpp: NoticeKind), and what each is called.
const KINDS: Array[String] = ["Hunting", "Quests", "A contract", "A dungeon", "A raid", "Something else"]
const RAID: int = 4
## BoardNotice.roles bits, lowest first.
const ROLES: Array[String] = ["Tank", "Healer", "Damage", "Support"]
const MAX_LEVEL: int = 60
const NEAR_LEVELS: int = 5  # a new notice is for this many levels either side of ours, until we say otherwise
const WIDTH: float = 620.0
const ASKS_HEIGHT: float = 110.0  # room for three who ask: more scroll
const LEFT_OF_CENTRE: float = -240.0

var my_name: String = ""
var board: Dictionary = {}  # last BoardState
var level_source: Callable   # () -> int, our level
var group_source: Callable   # () -> Dictionary, the last GroupState

var _win: PanelContainer
var _status: Label
var _asks: VBoxContainer
var _ask_scroll: ScrollContainer
var _rows: VBoxContainer
var _shown: Array = []  # what _rows was built for
var _asks_shown: Array = []
var _kind: OptionButton
var _zone: OptionButton
var _from: SpinBox
var _to: SpinBox
var _role_checks: Array[CheckBox] = []
var _text: LineEdit
var _post: Button
var _down: Button
const NOT_FILLED: Array = [-1]
var _form_for: Array = NOT_FILLED  # our notice as the form last had it from the server ([] = none up)


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_build()


func _build() -> void:
	_win = PanelContainer.new()
	_win.name = "BoardWindow"
	_win.visible = false
	_win.mouse_filter = Control.MOUSE_FILTER_STOP
	_win.custom_minimum_size = Vector2(WIDTH, 0.0)
	var style: StyleBoxFlat = StyleBoxFlat.new()
	style.bg_color = Color(0.09, 0.08, 0.08, 0.94)
	style.set_corner_radius_all(4)
	style.set_content_margin_all(8)
	_win.add_theme_stylebox_override("panel", UIArt.window_style(style))
	add_child(_win)
	_win.set_anchors_preset(Control.PRESET_CENTER_TOP)
	_win.offset_left = LEFT_OF_CENTRE  # clear of the chat window, which reaches up beside it
	_win.offset_right = LEFT_OF_CENTRE + WIDTH
	_win.offset_top = 60.0
	_win.grow_vertical = Control.GROW_DIRECTION_END
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 6)
	_win.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	var title: Label = Label.new()
	title.text = "Group board"
	UIArt.style_heading(title, 18)
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	head.add_child(title)
	_button(head, "x", close_windows)
	_status = _small("")
	box.add_child(_status)
	_asks = VBoxContainer.new()
	_asks.name = "Asks"
	_asks.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_ask_scroll = ScrollContainer.new()
	_ask_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	_ask_scroll.visible = false
	box.add_child(_ask_scroll)
	_ask_scroll.add_child(_asks)
	var scroll: ScrollContainer = ScrollContainer.new()
	scroll.custom_minimum_size = Vector2(WIDTH - 20.0, 230.0)
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	box.add_child(scroll)
	_rows = VBoxContainer.new()
	_rows.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_rows.add_theme_constant_override("separation", 5)
	scroll.add_child(_rows)
	box.add_child(HSeparator.new())
	_build_form(box)


func _build_form(box: VBoxContainer) -> void:
	var top: HBoxContainer = HBoxContainer.new()
	box.add_child(top)
	top.add_child(_small("Company for"))
	_kind = OptionButton.new()
	for k: String in KINDS:
		_kind.add_item(k)
	_kind.item_selected.connect(func(_i: int) -> void: _dress_post())
	top.add_child(_kind)
	top.add_child(_small("in"))
	_zone = OptionButton.new()
	_zone.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_zone.clip_text = true
	_zone.add_item("Anywhere")
	_zone.set_item_metadata(0, "")
	for z: Dictionary in _places():
		_zone.add_item("%s (%d-%d)" % [str(z["name"]), int(z["min"]), int(z["max"])])
		_zone.set_item_metadata(_zone.item_count - 1, str(z["id"]))
	top.add_child(_zone)
	var mid: HBoxContainer = HBoxContainer.new()
	box.add_child(mid)
	mid.add_child(_small("Levels"))
	_from = _level_box(mid)
	mid.add_child(_small("to"))
	_to = _level_box(mid)
	mid.add_child(_small("  Wanted"))
	for r: String in ROLES:
		var c: CheckBox = CheckBox.new()
		c.text = r
		c.add_theme_font_size_override("font_size", 12)
		c.tooltip_text = "Whom you look for. None ticked: anyone."
		mid.add_child(c)
		_role_checks.append(c)
	var low: HBoxContainer = HBoxContainer.new()
	box.add_child(low)
	_text = LineEdit.new()
	_text.placeholder_text = "A few words of your own (you need not write any)"
	_text.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_text.text_submitted.connect(func(_t: String) -> void: post())
	low.add_child(_text)
	_post = _button(low, "Post", post)
	_down = _button(low, "Take down", func() -> void: taken_down.emit())


func _level_box(parent: Control) -> SpinBox:
	var s: SpinBox = SpinBox.new()
	s.min_value = 1
	s.max_value = MAX_LEVEL
	s.step = 1
	parent.add_child(s)
	return s


## Every zone with creatures in it, lowest levels first: id, name, min, max (world.json).
static func _places() -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	var path: String = "res://data/world.json"
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(path)) if FileAccess.file_exists(path) else null
	if not (parsed is Dictionary):
		return out
	for z: Variant in (parsed as Dictionary).get("zones", []):
		var d: Dictionary = z as Dictionary
		var levels: Dictionary = d.get("levels", {}) as Dictionary
		if str(d.get("kind", "")) in ["outdoor", "dungeon"] and not levels.is_empty():
			out.append({"id": str(d["id"]), "name": str(d["name"]), "min": int(levels["min"]), "max": int(levels["max"])})
	out.sort_custom(func(a: Dictionary, b: Dictionary) -> bool:
		return [a["min"], a["max"], a["name"]] < [b["min"], b["max"], b["name"]])
	return out


func _button(parent: Control, text: String, on_pressed: Callable) -> Button:
	var b: Button = Button.new()
	b.text = text
	b.pressed.connect(on_pressed)
	parent.add_child(b)
	return b


static func _small(text: String, color: Color = Color(0.8, 0.8, 0.8)) -> Label:
	var l: Label = Label.new()
	l.text = text
	l.add_theme_font_size_override("font_size", 12)
	l.add_theme_color_override("font_color", color)
	return l


# ------------------------------------------------------------------------------ the board as the server sends it

## A BoardState message. One that arrives after the window was closed only counts for the next opening.
func show_board(msg: Dictionary) -> void:
	board = msg
	var notices: Array = in_order(msg["notices"] as Array)
	var mine: Dictionary = own()
	var may: bool = bool(msg["may_post"]) or bool(msg["may_post_raid"])
	_status.text = "%s on the board." % ("Nothing is" if notices.is_empty() else "1 notice is" if notices.size() == 1 else "%d notices are" % notices.size())
	if not may:
		_status.text += " " + str(msg["why_not"])
	_draw_asks(msg["asks"] as Array)
	_draw_notices(notices)
	_text.max_length = int(msg["text_max"])
	for k: int in range(KINDS.size()):
		_kind.set_item_disabled(k, not bool(msg["may_post_raid" if k == RAID else "may_post"]))
	_post.text = "Post" if mine.is_empty() else "Change"
	_down.disabled = mine.is_empty()
	# The form is filled when the window opens, and when a notice of ours goes up or says something else than it did (by
	# /lfg, say); as long as that stays the same, what is being written stays too.
	var now: Array = [] if mine.is_empty() else ["id", "kind", "zone_id", "min_level", "max_level", "roles", "text"].map(func(k: String) -> Variant: return mine[k])
	if now != _form_for:
		if _form_for == NOT_FILLED or not now.is_empty():
			_fill_form(mine)
		_form_for = now
	_dress_post()


## Post is for what the form says: a raid's leader may post for the raid and not for a full group, a group's the other way.
func _dress_post() -> void:
	var raid: bool = _kind.selected == RAID
	_post.disabled = not bool(board.get("may_post_raid" if raid else "may_post", false))
	_post.tooltip_text = "" if not _post.disabled else "Only the leader of a group, or of the raid, can post for a raid with room in it." if raid else str(board.get("why_not", ""))


## Our own notice ({} = we have none up).
func own() -> Dictionary:
	for n: Dictionary in board.get("notices", []):
		if bool(n["mine"]):
			return n
	return {}


## Ours first, then those that suit us, then the rest; within each, the latest first.
static func in_order(notices: Array) -> Array:
	var out: Array = notices.duplicate()
	out.sort_custom(func(a: Dictionary, b: Dictionary) -> bool:
		var x: int = _rank(a)
		var y: int = _rank(b)
		return x < y if x != y else int(a["id"]) > int(b["id"]))
	return out


static func _rank(n: Dictionary) -> int:
	return 0 if bool(n["mine"]) or bool(n["ours"]) else 1 if bool(n["fits"]) else 2


func _draw_asks(asks: Array) -> void:
	if asks == _asks_shown:
		return
	_asks_shown = asks.duplicate(true)
	for c: Node in _asks.get_children():
		_asks.remove_child(c)
		c.queue_free()
	for a: Dictionary in asks:
		var row: HBoxContainer = HBoxContainer.new()
		var l: Label = _small(ask_line(a), Color(1.0, 0.85, 0.5))
		l.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		row.add_child(l)
		var who: String = str(a["name"])
		var id: int = int(a["id"])
		_button(row, "Let in", func() -> void: answered.emit(id, true))
		_button(row, "Turn away", func() -> void: answered.emit(id, false))
		_button(row, "Tell", func() -> void: tell_requested.emit(who))
		_asks.add_child(row)
	_ask_scroll.visible = not asks.is_empty()
	_ask_scroll.custom_minimum_size = Vector2(0.0, minf(_asks.get_combined_minimum_size().y, ASKS_HEIGHT))  # (the form stays on the screen)


## "Brenna, level 12 Cleric, asks to join you", "Borin, level 50 Warrior, asks to bring a group of 5 to your raid".
static func ask_line(a: Dictionary) -> String:
	return "%s, level %d %s, asks to %s" % [str(a["name"]), int(a["level"]), str(a["class_id"]).capitalize(),
		"join you" if int(a["group_size"]) == 0 else "bring a group of %d to your raid" % int(a["group_size"])]


## Rows are rebuilt only when a notice came, went, leads somewhere else or changed what can be done about it: a row is not to be taken from
## under the mouse because a minute has passed.
func _draw_notices(notices: Array) -> void:
	var keys: Array = notices.map(func(n: Dictionary) -> Array: return [int(n["id"]), int(n["rev"]), str(n["name"]), _choices(n)])
	if keys != _shown:
		_shown = keys
		for c: Node in _rows.get_children():
			_rows.remove_child(c)
			c.queue_free()
		for n: Dictionary in notices:
			_rows.add_child(_row(n))
	for i: int in range(notices.size()):
		_fill(_rows.get_child(i), notices[i] as Dictionary)


## What can be done about a notice: [what the button says, whether it can be pressed, why not], and whether we could
## invite its owner instead, and the group we would bring.
func _choices(n: Dictionary) -> Array:
	if bool(n["mine"]) or bool(n["ours"]):
		return []
	if bool(n["asked"]):
		return ["Withdraw", true, "", false, 0]
	var group: Dictionary = (group_source.call() as Dictionary) if group_source.is_valid() else {}
	var grouped: bool = int(group.get("group_id", 0)) != 0
	var lead: bool = grouped and str(group.get("leader", "")) == my_name
	var room: bool = (group.get("members", []) as Array).size() < int(n["most"])
	var level: int = int(level_source.call()) if level_source.is_valid() else 1
	var why: String = ""
	if level < int(n["min_level"]) or level > int(n["max_level"]):
		why = "They look for other levels than yours."
	elif grouped and int(n["kind"]) != RAID:
		why = "You are in a group already."
	elif grouped and not lead:
		why = "Only your group's leader can ask for the group."
	return ["Ask to join", why == "", why, int(n["size"]) == 1 and lead and room, int(group.get("group_id", 0))]


func _row(n: Dictionary) -> Control:
	var row: PanelContainer = PanelContainer.new()
	var style: StyleBoxFlat = StyleBoxFlat.new()
	style.bg_color = Color(0.25, 0.2, 0.1, 0.5) if _rank(n) == 0 else Color(0.0, 0.0, 0.0, 0.3)
	style.set_corner_radius_all(3)
	style.set_content_margin_all(5)
	row.add_theme_stylebox_override("panel", style)
	var line: HBoxContainer = HBoxContainer.new()
	row.add_child(line)
	var box: VBoxContainer = VBoxContainer.new()
	box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	box.add_theme_constant_override("separation", 1)
	line.add_child(box)
	for part: String in ["What", "Words", "Who"]:
		var l: Label = _small("")
		l.name = part
		l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		l.custom_minimum_size = Vector2(340.0, 0.0)
		box.add_child(l)
	(box.get_node("What") as Label).add_theme_font_size_override("font_size", 14)
	(box.get_node("Words") as Label).add_theme_color_override("font_color", Color(0.95, 0.9, 0.75))
	var can: Array = _choices(n)
	if can.is_empty():
		return row
	var id: int = int(n["id"])
	var rev: int = int(n["rev"])
	var who: String = str(n["name"])
	var ask: bool = not bool(n["asked"])
	var b: Button = _button(line, str(can[0]), func() -> void: joined.emit(id, rev, ask, int(can[4])))
	b.disabled = not bool(can[1])
	b.tooltip_text = str(can[2])
	if bool(can[3]):
		_button(line, "Invite", func() -> void: command.emit("invite " + who))
	_button(line, "Tell", func() -> void: tell_requested.emit(who))
	for c: Node in line.get_children():
		if c is Button:
			(c as Button).size_flags_vertical = Control.SIZE_SHRINK_CENTER
			(c as Button).add_theme_font_size_override("font_size", 12)
	return row


func _fill(row: Node, n: Dictionary) -> void:
	var what: Label = row.find_child("What", true, false)
	what.text = what_line(n)
	what.add_theme_color_override("font_color", Color(1.0, 0.85, 0.5) if _rank(n) < 2 else Color(0.7, 0.7, 0.7))
	var words: Label = row.find_child("Words", true, false)
	words.text = "\"%s\"" % str(n["text"])
	words.visible = str(n["text"]) != ""
	(row.find_child("Who", true, false) as Label).text = who_line(n)


## "A dungeon in The Rattlebone Warren, levels 4 to 9. Wanted: Healer, Support".
static func what_line(n: Dictionary) -> String:
	var s: String = KINDS[clampi(int(n["kind"]), 0, KINDS.size() - 1)]
	if str(n["zone"]) != "":
		s += " in " + str(n["zone"])
	s += ", level %d" % int(n["min_level"]) if int(n["min_level"]) == int(n["max_level"]) else ", levels %d to %d" % [int(n["min_level"]), int(n["max_level"])]
	var wanted: Array[String] = []
	for i: int in range(ROLES.size()):
		if int(n["roles"]) & (1 << i):
			wanted.append(ROLES[i])
	return s if wanted.is_empty() else s + ". Wanted: " + ", ".join(wanted)


## "Aldric, level 6 Warrior, in Emberhold. 3 of 6: with a Cleric and a Wizard. 41 minutes left".
static func who_line(n: Dictionary) -> String:
	var s: String = "%s, level %d %s, in %s. " % [str(n["name"]), int(n["level"]), str(n["class_id"]).capitalize(), str(n["at"])]
	var others: Array = (n["others"] as Array).map(func(c: Variant) -> String: return str(c).capitalize())
	if others.is_empty():
		s += "Alone so far"
	else:
		s += "%d of %d, with %s" % [int(n["size"]), int(n["most"]), ", ".join(others)]
	if int(n["raid_groups"]) > 0:
		s += "; %d group%s in the raid" % [int(n["raid_groups"]), "" if int(n["raid_groups"]) == 1 else "s"]
	return s + ". %d minute%s left" % [int(n["minutes"]), "" if int(n["minutes"]) == 1 else "s"]


# ------------------------------------------------------------------------------ our own notice

func _fill_form(n: Dictionary) -> void:
	var level: int = int(level_source.call()) if level_source.is_valid() else 1
	_kind.select(int(n.get("kind", RAID if bool(board.get("may_post_raid", false)) and not bool(board.get("may_post", false)) else 0)))
	_zone.select(0)
	for i: int in range(_zone.item_count):
		if str(_zone.get_item_metadata(i)) == str(n.get("zone_id", "")):
			_zone.select(i)
	_from.value = int(n.get("min_level", maxi(1, level - NEAR_LEVELS)))
	_to.value = int(n.get("max_level", mini(MAX_LEVEL, level + NEAR_LEVELS)))
	for i: int in range(_role_checks.size()):
		_role_checks[i].button_pressed = int(n.get("roles", 0)) & (1 << i) != 0
	_text.text = str(n.get("text", ""))


## What the form says, as a BoardPost. Levels the wrong way round are turned about.
func form() -> Dictionary:
	var words: String = _text.text.strip_edges()
	while words.to_utf8_buffer().size() > _text.max_length and _text.max_length > 0:  # (the server counts bytes)
		words = words.left(-1)
	var roles: int = 0
	for i: int in range(_role_checks.size()):
		if _role_checks[i].button_pressed:
			roles |= 1 << i
	return {"kind": _kind.selected, "zone": str(_zone.get_item_metadata(_zone.selected)), "min_level": mini(int(_from.value), int(_to.value)),
		"max_level": maxi(int(_from.value), int(_to.value)), "roles": roles, "text": words}


func post() -> void:
	if not _post.disabled:
		posted.emit(form())


# ------------------------------------------------------------------------------ HUD plumbing

func open() -> void:
	if _win.visible:
		return
	_form_for = NOT_FILLED
	_win.visible = true
	opened.emit(true)


func toggle() -> void:
	if _win.visible:
		close_windows()
	else:
		open()


func board_visible() -> bool:
	return _win.visible


func any_window_open() -> bool:
	return _win.visible


func close_windows() -> void:
	if not _win.visible:
		return
	_win.visible = false
	opened.emit(false)


## Our group changed: what we can do about each notice may have too.
func refresh() -> void:
	if _win.visible and not board.is_empty():
		_draw_notices(in_order(board["notices"] as Array))
