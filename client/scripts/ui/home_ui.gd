## Phase 86: the deed-keeper's window (homes to be bought, who may come into yours, and whom you may visit), the panel one furnishes
## a room with, and an open chest. Pure presentation: what is chosen goes out as a signal, and the server says what came of it.
extends Control

## A HomeAct: see protocol/messages.json for what each `act` is.
signal acted(act: int, npc_id: int, what: String, value: int)
## A piece is to hang on the mouse: RoomView.take_up's arguments.
signal taken_up(act: int, item: String, slot: int)
## A Furnish message's fields (for what needs no place).
signal furnish(fields: Dictionary)
## The panel was opened or shut: a click on a piece takes it up, or does not.
signal editing(on: bool)
signal chest_shut
signal chest_move(deposit: bool, code: int, item_id: String, count: int)

const UIArt := preload("res://scripts/ui/ui_art.gd")
const UI := preload("res://scripts/ui/ui.gd")
const WorldUi := preload("res://scripts/ui/world_ui.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const Icons := preload("res://scripts/ui/icons.gd")
const HallUi := preload("res://scripts/ui/hall_ui.gd")
const Rules := preload("res://scripts/world/room_rules.gd")

const ENTER: int = 0
const VISIT: int = 1
const LEAVE: int = 2
const BUY: int = 3
const DOOR: int = 4
const WIDE: float = 600.0
const PANEL_WIDE: float = 318.0
const CHEST_COLUMNS: int = 8
const DOUBLE_CLICK_MS: int = 500
const DOORS: Array[String] = ["nobody but you", "your friends", "your guild", "anybody"]

var npc_id: int = 0
var wanted: bool = false  # we have asked a deed-keeper ourselves: their answer may open the window
var state: Dictionary = {}  # the last HomeWindow
var room: Dictionary = {}  # the last RoomState ({} = we are in no room that can be furnished)
var at_home: bool = false  # the room is a home, not a guild's hall
var pack: Callable  # () -> Array of {code, item_id, count}: the furniture we carry
var make_slot: Callable  # (code: int) -> Control: a square of role "chest"

var _win: PanelContainer
var _title: Label
var _text: Label
var _mine: Label
var _go: Button
var _door: OptionButton
var _door_row: HBoxContainer
var _homes: VBoxContainer
var _guests: VBoxContainer
var _sure: String = ""  # the home asked about once: the next click buys it
var _sure_ms: int = 0
var _open: Button  # "Furnish"
var _panel: PanelContainer
var _count: Label
var _hint: Label
var _rows: VBoxContainer
var _frame: VBoxContainer
var _room_door: OptionButton
var _room_door_row: HBoxContainer
var _holding: String = ""
var _chest: PanelContainer
var _chest_note: Label
var _grid: GridContainer


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_build_window()
	_build_panel()
	_build_chest()


func _framed(called: String, wide: float) -> Array:
	var w: PanelContainer = PanelContainer.new()
	w.name = called
	w.visible = false
	w.mouse_filter = Control.MOUSE_FILTER_STOP
	w.custom_minimum_size = Vector2(wide + 40.0, 0.0)
	add_child(w)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 6)
	w.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	var title: Label = Label.new()
	UIArt.style_heading(title, 18)
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	head.add_child(title)
	var close: Button = Button.new()
	close.text = "x"
	close.focus_mode = Control.FOCUS_NONE
	head.add_child(close)
	return [w, box, title, close]


func _door_choice(parent: Control, caption: String) -> Array:
	var row: HBoxContainer = HBoxContainer.new()
	row.add_theme_constant_override("separation", 8)
	parent.add_child(row)
	UI.label(row, caption).autowrap_mode = TextServer.AUTOWRAP_OFF
	var pick: OptionButton = OptionButton.new()
	pick.focus_mode = Control.FOCUS_NONE
	for d: String in DOORS:
		pick.add_item(d)
	pick.item_selected.connect(func(i: int) -> void: acted.emit(DOOR, npc_id, "", i))
	row.add_child(pick)
	return [row, pick]


# ------------------------------------------------------------------------------ the deed-keeper

func _build_window() -> void:
	var parts: Array = _framed("HomeWindow", WIDE)
	_win = parts[0]
	var box: VBoxContainer = parts[1]
	_title = parts[2]
	(parts[3] as Button).pressed.connect(func() -> void: _win.visible = false)
	WorldUi.place(_win, Control.PRESET_CENTER, -(WIDE + 40.0) / 2.0 + 90.0, -345.0)  # (clear of the chat window on a small screen)
	_text = HallUi._wrapped(box, WIDE)
	_mine = HallUi._wrapped(box, WIDE)
	var row: HBoxContainer = HBoxContainer.new()
	row.add_theme_constant_override("separation", 14)
	box.add_child(row)
	_go = UI.button(row, "Go in", func() -> void: acted.emit(ENTER, npc_id, "", 0))
	var door: Array = _door_choice(row, "Who may come in:")
	_door_row = door[0]
	_door = door[1]
	_homes = VBoxContainer.new()
	_homes.add_theme_constant_override("separation", 8)
	box.add_child(_homes)
	var others: Label = Label.new()
	others.text = "Homes you may visit"
	UIArt.style_heading(others, 15)
	box.add_child(others)
	var frame: VBoxContainer = VBoxContainer.new()
	frame.custom_minimum_size = Vector2(WIDE, 110.0)
	box.add_child(frame)
	_guests = HallUi._list(frame)


## A HomeWindow message: when we ask, and after whatever we have done.
func show_window(msg: Dictionary) -> void:
	wanted = false
	state = msg
	npc_id = int(msg["npc_id"])
	_sure = ""
	_win.visible = true
	_title.text = str(msg["name"])
	_text.text = str(msg["text"])
	var has: Dictionary = Rules.home_row(str(msg["home"]))
	_mine.text = standing(msg)
	_go.visible = not has.is_empty()
	_door_row.visible = not has.is_empty()
	_door.select(clampi(int(msg["door"]), 0, DOORS.size() - 1))
	_show_homes()
	HallUi._clear(_guests)
	for g: Dictionary in msg["guests"]:
		var row: HBoxContainer = HBoxContainer.new()
		_guests.add_child(row)
		var l: Label = Label.new()
		var inside: int = int(g["inside"])
		l.text = "%s  -  %s%s" % [str(g["owner"]), str(Rules.home_row(str(g["home"])).get("name", "a home")), "" if inside == 0 else ", %d inside" % inside]
		l.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		row.add_child(l)
		var who: String = str(g["owner"])
		UI.button(row, "Visit", func() -> void: acted.emit(VISIT, npc_id, who, 0))
	if _guests.get_child_count() == 0:
		UI.label(_guests, "None at the moment.")


## What we have: "You have The Garret: 12 pieces of furniture stand in it, and 3 things lie in its chests."
static func standing(msg: Dictionary) -> String:
	var has: Dictionary = Rules.home_row(str(msg["home"]))
	if has.is_empty():
		return "You have no home yet. One that is bought is yours for good: there is no rent, and nobody takes it away."
	var n: int = int(msg["pieces"])
	var s: int = int(msg["stored"])
	return "You have %s. %s%s" % [str(has["name"]), "Nothing stands in it yet." if n == 0 else "%d piece%s of furniture stand%s in it." % [n, "" if n == 1 else "s", "s" if n == 1 else ""],
		"" if s == 0 else " Its chests hold %d stack%s." % [s, "" if s == 1 else "s"]]


## What a home costs somebody who has that one ("" = none): what they paid for theirs counts.
static func price(row: Dictionary, has: String) -> int:
	return int(row["cost"]) - int(Rules.home_row(has).get("cost", 0))


func _show_homes() -> void:
	HallUi._clear(_homes)
	var mine: String = str(state["home"])
	var past: bool = mine == ""
	for h: Dictionary in Rules.doc()["homes"]:
		var id: String = str(h["id"])
		if id == mine:
			past = true
			continue
		if not past:  # (smaller than what we have)
			continue
		var row: HBoxContainer = HBoxContainer.new()
		row.add_theme_constant_override("separation", 10)
		_homes.add_child(row)
		var words: Label = HallUi._wrapped(row, WIDE - 170.0)
		var cost: int = price(h, mine)
		words.text = "%s, %s. %s Room for %d pieces; its chests hold up to %d stacks." % [str(h["name"]), ItemDb.format_coin(cost), str(h["text"]), int(h["pieces"]), int(h["store"])]
		words.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		var buy: Button = UI.button(row, "Move there" if mine != "" else "Buy", func() -> void: pass)
		buy.custom_minimum_size = Vector2(150.0, 0.0)
		buy.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		buy.pressed.connect(func() -> void: _on_buy(buy, id, cost))
	if _homes.get_child_count() == 0:
		UI.label(_homes, "There is no larger home to be had than yours.")
	elif mine != "":
		UI.label(_homes, "What yours cost is taken off the price. Your furniture is carried over, and waits there put away.")


## Buying takes two clicks.
func _on_buy(b: Button, id: String, cost: int) -> void:
	if _sure != id:
		_show_homes_again()
		_sure = id
		_sure_ms = Time.get_ticks_msec()
		b.text = "Spend %s?" % ItemDb.format_coin(cost)
	elif Time.get_ticks_msec() - _sure_ms >= DOUBLE_CLICK_MS:
		_sure = ""
		acted.emit(BUY, npc_id, id, 0)


## The other homes' buttons say again what they said before one was asked about.
func _show_homes_again() -> void:
	for row: Node in _homes.get_children():
		for b: Node in row.get_children():
			if b is Button:
				(b as Button).text = "Move there" if str(state["home"]) != "" else "Buy"


# ------------------------------------------------------------------------------ furnishing

func _build_panel() -> void:
	_open = Button.new()
	_open.name = "FurnishButton"
	_open.text = "Furnish"
	_open.tooltip_text = "Put furniture where you like, move it and put it away."
	_open.focus_mode = Control.FOCUS_NONE
	_open.visible = false
	_open.pressed.connect(func() -> void: open_panel(true))
	add_child(_open)
	WorldUi.place(_open, Control.PRESET_TOP_LEFT, 20.0, 170.0)
	var parts: Array = _framed("FurnishPanel", PANEL_WIDE)
	_panel = parts[0]
	var box: VBoxContainer = parts[1]
	(parts[2] as Label).text = "Furnish"
	(parts[3] as Button).pressed.connect(func() -> void: open_panel(false))
	WorldUi.place(_panel, Control.PRESET_TOP_RIGHT, -(PANEL_WIDE + 52.0), 228.0)  # (under the minimap, clear of the chat)
	_count = HallUi._wrapped(box, PANEL_WIDE)
	_hint = HallUi._wrapped(box, PANEL_WIDE)
	_hint.add_theme_font_size_override("font_size", 12)
	_hint.add_theme_color_override("font_color", Color(0.95, 0.85, 0.6))
	_frame = VBoxContainer.new()
	box.add_child(_frame)
	_rows = HallUi._list(_frame)
	_rows.add_theme_constant_override("separation", 3)
	var door: Array = _door_choice(box, "May come in:")
	_room_door_row = door[0]
	_room_door = door[1]


func open_panel(on: bool) -> void:
	_panel.visible = on and bool(room.get("may", false))
	_open.visible = not _panel.visible and bool(room.get("may", false))
	if _panel.visible:  # as long as there is room above the hotbar
		_frame.custom_minimum_size = Vector2(PANEL_WIDE, clampf(get_viewport_rect().size.y - 545.0, 150.0, 460.0))
		_panel.reset_size()
	editing.emit(_panel.visible)
	refresh_panel()


## A RoomState message.
func show_room(msg: Dictionary) -> void:
	room = msg
	if not bool(msg["may"]):
		_panel.visible = false
		_open.visible = false
		return
	_open.visible = not _panel.visible
	_room_door_row.visible = at_home
	_room_door.select(clampi(int(msg["door"]), 0, DOORS.size() - 1))
	refresh_panel()


## Something hangs on the mouse, or no longer.
func set_holding(item: String) -> void:
	_holding = item
	_show_hint()


func _show_hint() -> void:
	if _holding == "":
		_hint.text = "Click a piece in the room to take it up, or choose one here."
	else:
		_hint.text = "%s: click where it is to go. The mouse wheel (or , and .) turns it. Delete puts it away, Esc leaves it as it was." % piece_name(_holding)


static func piece_name(item: String) -> String:
	if item.begins_with(Rules.TROPHY):
		return HallUi._trophy(item.trim_prefix(Rules.TROPHY)).get("name", item) as String
	return ItemDb.name_of(item)


## What there is to put somewhere (also when our pack has changed).
func refresh_panel() -> void:
	if not _panel.visible:
		return
	_show_hint()
	var there: int = (room["pieces"] as Array).size()
	var away: int = 0
	for c: Dictionary in room["crate"]:
		away += int(c["count"])
	_count.text = "%d of %d pieces stand here. %d of %d are put away." % [there, int(room["most"]), away, int(room["crate_most"])]
	HallUi._clear(_rows)
	var carried: Array = pack.call() as Array if pack.is_valid() else []
	_heading("In your pack")
	for it: Dictionary in carried:
		var item: String = str(it["item_id"])
		var code: int = int(it["code"])
		_row(item, int(it["count"]), [["Place", func() -> void: taken_up.emit(0, item, code)], ["Put away", func() -> void: _ask(5, item, code)]])
	if carried.is_empty():
		_nothing("No furniture. The furnishers in the cities sell it, joiners make it, and some is won.")
	_heading("Put away here")
	for c: Dictionary in room["crate"]:
		var item: String = str(c["item_id"])
		var does: Array = [["Place", func() -> void: taken_up.emit(1, item, 0)]]
		if bool(room["may_take"]):
			does.append(["To pack", func() -> void: _ask(4, item)])
		_row(item, int(c["count"]), does)
	if (room["crate"] as Array).is_empty():
		_nothing("Nothing.")
	if not (room["trophies"] as Array).is_empty():
		_heading("Your trophies")
		for t: String in room["trophies"]:
			var item: String = Rules.TROPHY + t
			_row(item, 1, [["Place", func() -> void: taken_up.emit(6, item, 0)]])


func _ask(act: int, item: String, code: int = 0) -> void:
	furnish.emit({"act": act, "uid": 0, "slot": code, "item_id": item, "x": 0, "z": 0, "turn": 0})


func _heading(text: String) -> void:
	var l: Label = Label.new()
	l.text = text
	UIArt.style_heading(l, 14)
	_rows.add_child(l)


func _nothing(text: String) -> void:
	var l: Label = HallUi._wrapped(_rows, PANEL_WIDE - 20.0)
	l.text = text
	l.add_theme_font_size_override("font_size", 12)


func _row(item: String, count: int, does: Array) -> void:
	var row: HBoxContainer = HBoxContainer.new()
	_rows.add_child(row)
	var pic: Control = Control.new()
	pic.custom_minimum_size = Vector2(34.0, 34.0)
	pic.mouse_filter = Control.MOUSE_FILTER_PASS
	row.add_child(pic)
	if item.begins_with(Rules.TROPHY):
		pic.tooltip_text = str(HallUi._trophy(item.trim_prefix(Rules.TROPHY)).get("text", ""))
		Icons.show(Icons.make(pic, 2.0), ["gem", Color("#e9c873")])
	else:
		pic.tooltip_text = ItemDb.tooltip(item, count)
		Icons.show(Icons.make(pic, 0.0), Icons.for_item(ItemDb.item(item)))
	var l: Label = Label.new()
	l.text = piece_name(item) + ("" if count == 1 else " (%d)" % count)
	l.tooltip_text = pic.tooltip_text
	l.mouse_filter = Control.MOUSE_FILTER_PASS
	l.add_theme_font_size_override("font_size", 13)
	l.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	l.clip_text = true
	row.add_child(l)
	for d: Array in does:
		var b: Button = UI.button(row, str(d[0]), d[1] as Callable)
		b.focus_mode = Control.FOCUS_NONE
		b.custom_minimum_size = Vector2(58.0, 28.0)
		b.add_theme_font_size_override("font_size", 12)


# ------------------------------------------------------------------------------ a chest

func _build_chest() -> void:
	var parts: Array = _framed("ChestWindow", CHEST_COLUMNS * 50.0)
	_chest = parts[0]
	var box: VBoxContainer = parts[1]
	(parts[2] as Label).text = "Your chests"
	(parts[3] as Button).pressed.connect(close_chest)
	WorldUi.place(_chest, Control.PRESET_TOP_LEFT, 240.0, 60.0)
	_chest_note = HallUi._wrapped(box, CHEST_COLUMNS * 50.0)
	_grid = GridContainer.new()
	_grid.columns = CHEST_COLUMNS
	box.add_child(_grid)


## A HomeStore message: no places = it is shut.
func show_store(msg: Dictionary) -> void:
	var places: int = int(msg["places"])
	if places == 0:
		_chest.visible = false
		return
	var held: Dictionary = {}
	for it: Dictionary in msg["items"]:
		held[int(it["slot"])] = it
	_chest_note.text = "All the chests in your home open onto the same %d places. Drag things between them and your pack; right-click moves them across." % places
	for s: int in held:  # (fewer chests than there were still show what is in them)
		places = maxi(places, s + 1)
	while _grid.get_child_count() < places:
		_grid.add_child(make_slot.call(_grid.get_child_count()) as Control)
	for i: int in range(_grid.get_child_count()):
		var sq: Control = _grid.get_child(i) as Control
		sq.visible = i < places
		if held.has(i):
			sq.call("set_item", str(held[i]["item_id"]), int(held[i]["count"]))
		else:
			sq.call("clear")
	_chest.visible = true
	_chest.reset_size()


func is_chest_open() -> bool:
	return _chest.visible


func close_chest() -> void:
	if _chest.visible:
		_chest.visible = false
		chest_shut.emit()


func window_wanted() -> bool:
	return wanted or _win.visible


func is_editing() -> bool:
	return _panel.visible


func any_window_open() -> bool:
	return _win.visible or _panel.visible or _chest.visible


## The deed-keeper's window alone (another person's window opens).
func close_npc_window() -> void:
	wanted = false
	_win.visible = false


func close_windows() -> void:
	close_npc_window()
	close_chest()
	if _panel.visible:
		open_panel(false)
