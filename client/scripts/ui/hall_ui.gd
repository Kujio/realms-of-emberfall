## Phase 77: the hall-steward's window: the guild's hall and the next one to be bought, the crest, the trophies, and the halls
## of others whose doors are open. Pure presentation: what is chosen goes out as a signal, and the server says what came of it.
extends Control

## A HallAct: see protocol/messages.json for what each `act` is.
signal acted(act: int, npc_id: int, what: String, value: int)

const UIArt := preload("res://scripts/ui/ui_art.gd")
const UI := preload("res://scripts/ui/ui.gd")
const WorldUi := preload("res://scripts/ui/world_ui.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const Crest := preload("res://scripts/ui/crest.gd")

const ENTER: int = 0
const VISIT: int = 1
const LEAVE: int = 2
const BUY: int = 3
const DOORS: int = 4
const CREST: int = 5
const STAND: int = 6
const WIDE: float = 600.0
const DOUBLE_CLICK_MS: int = 500
## What the crest page offers when there is no crest yet.
const FIRST: Dictionary = {"pattern": 0, "symbol": 0, "field": 9, "second": 1, "mark": 1}
const COLOUR_ROWS: Array = [["field", "Cloth"], ["second", "Pattern"], ["mark", "Symbol"]]

var npc_id: int = 0
var wanted: bool = false  # we have asked a steward ourselves: their answer may open the window
var state: Dictionary = {}  # the last HallWindow
var design: Dictionary = {}  # the crest being made up (Crest.unpack)

var _win: PanelContainer
var _title: Label
var _text: Label
var _crest: TextureRect
var _mine: Label
var _go: Button
var _doors: Button
var _leave: Button
var _tabs: TabContainer
var _next: Label
var _buy: Button
var _buy_sure: bool = false  # asked once: the next click buys
var _buy_asked_ms: int = 0
var _guests: VBoxContainer
var _preview: TextureRect
var _choices: Dictionary = {}  # "pattern", "symbol" -> OptionButton
var _swatches: Dictionary = {}  # "field", ... -> Array of Button
var _sew: Button
var _lay: Button
var _crest_note: Label
var _won: Label
var _trophies: VBoxContainer


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_win = PanelContainer.new()
	_win.name = "HallWindow"
	_win.visible = false
	_win.mouse_filter = Control.MOUSE_FILTER_STOP
	_win.custom_minimum_size = Vector2(WIDE + 40.0, 0.0)
	add_child(_win)
	WorldUi.place(_win, Control.PRESET_CENTER, -(WIDE + 40.0) / 2.0 + 90.0, -345.0)  # (clear of the chat window on a small screen)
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
	_text = _wrapped(box, WIDE)
	var top: HBoxContainer = HBoxContainer.new()
	top.add_theme_constant_override("separation", 12)
	box.add_child(top)
	_crest = picture(64.0)
	top.add_child(_crest)
	var side: VBoxContainer = VBoxContainer.new()
	side.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	top.add_child(side)
	_mine = _wrapped(side, WIDE - 90.0)
	var buttons: HBoxContainer = HBoxContainer.new()
	buttons.add_theme_constant_override("separation", 8)
	side.add_child(buttons)
	_go = UI.button(buttons, "Go in", func() -> void: _do(ENTER))
	_doors = UI.button(buttons, "", func() -> void: _do(DOORS, "", 0 if bool(state.get("open", false)) else 1))
	_leave = UI.button(buttons, "Back to the city", func() -> void: _do(LEAVE))
	_tabs = TabContainer.new()
	_tabs.custom_minimum_size = Vector2(WIDE, 330.0)
	box.add_child(_tabs)
	_build_halls(_page("Halls"))
	_build_crest(_page("Crest"))
	_build_trophies(_page("Trophies"))


static func picture(side: float) -> TextureRect:
	var t: TextureRect = TextureRect.new()
	t.custom_minimum_size = Vector2(side, side)
	t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	t.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	t.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	t.size_flags_vertical = Control.SIZE_SHRINK_BEGIN
	return t


static func _wrapped(parent: Control, wide: float) -> Label:
	var l: Label = Label.new()
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	l.custom_minimum_size = Vector2(wide, 0.0)
	parent.add_child(l)
	return l


func _page(called: String) -> VBoxContainer:
	var m: MarginContainer = MarginContainer.new()
	m.name = called
	for s: String in ["left", "right", "top", "bottom"]:
		m.add_theme_constant_override("margin_" + s, 8)
	_tabs.add_child(m)
	var v: VBoxContainer = VBoxContainer.new()
	v.add_theme_constant_override("separation", 6)
	m.add_child(v)
	return v


static func _list(parent: Control) -> VBoxContainer:
	var scroll: ScrollContainer = ScrollContainer.new()
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	parent.add_child(scroll)
	var rows: VBoxContainer = VBoxContainer.new()
	rows.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	scroll.add_child(rows)
	return rows


func _build_halls(box: VBoxContainer) -> void:
	_next = _wrapped(box, WIDE - 40.0)
	var row: HBoxContainer = HBoxContainer.new()
	box.add_child(row)
	_buy = UI.button(row, "", _on_buy)
	var others: Label = Label.new()
	others.text = "Halls whose doors are open"
	UIArt.style_heading(others, 15)
	box.add_child(others)
	_guests = _list(box)


func _build_crest(box: VBoxContainer) -> void:
	var both: HBoxContainer = HBoxContainer.new()
	both.add_theme_constant_override("separation", 16)
	box.add_child(both)
	_preview = picture(180.0)
	both.add_child(_preview)
	var grid: GridContainer = GridContainer.new()
	grid.columns = 2
	grid.add_theme_constant_override("h_separation", 10)
	grid.add_theme_constant_override("v_separation", 8)
	both.add_child(grid)
	for c: Array in [["pattern", "Cut", "patterns"], ["symbol", "Sign", "symbols"]]:
		var key: String = str(c[0])
		grid.add_child(_caption(str(c[1])))
		var pick: OptionButton = OptionButton.new()
		pick.custom_minimum_size = Vector2(170.0, 0.0)
		for e: Array in Crest.list(str(c[2])):
			pick.add_item(str(e[1]))
		pick.item_selected.connect(func(i: int) -> void: _design(key, i))
		grid.add_child(pick)
		_choices[key] = pick
	for c: Array in COLOUR_ROWS:
		var key: String = str(c[0])
		grid.add_child(_caption(str(c[1])))
		var row: GridContainer = GridContainer.new()
		row.columns = 8
		grid.add_child(row)
		var made: Array = []
		for i: int in range(Crest.list("colours").size()):
			var b: Button = _swatch(Crest.colour(i), str((Crest.list("colours")[i] as Array)[0]).capitalize())
			b.pressed.connect(func() -> void: _design(key, i))
			row.add_child(b)
			made.append(b)
		_swatches[key] = made
	_crest_note = _wrapped(box, WIDE - 40.0)
	var buttons: HBoxContainer = HBoxContainer.new()
	buttons.add_theme_constant_override("separation", 8)
	box.add_child(buttons)
	_sew = UI.button(buttons, "Have it sewn", func() -> void: _do(CREST, "", Crest.pack(design)))
	_lay = UI.button(buttons, "Lay it down", func() -> void: _do(CREST, "", 0))


static func _caption(text: String) -> Label:
	var l: Label = Label.new()
	l.text = text
	return l


static func _swatch(c: Color, called: String) -> Button:
	var b: Button = Button.new()
	b.custom_minimum_size = Vector2(28.0, 22.0)
	b.tooltip_text = called
	b.toggle_mode = true
	for s: String in ["normal", "hover", "pressed", "hover_pressed", "disabled"]:
		var f: StyleBoxFlat = StyleBoxFlat.new()
		f.bg_color = c if s != "hover" else c.lightened(0.15)
		f.set_border_width_all(3 if s.ends_with("pressed") else 1)
		f.border_color = Color(1.0, 0.9, 0.6) if s.ends_with("pressed") else Color(0.0, 0.0, 0.0, 0.6)
		b.add_theme_stylebox_override(s, f)
	return b


func _build_trophies(box: VBoxContainer) -> void:
	_won = _wrapped(box, WIDE - 40.0)
	_trophies = _list(box)


func _do(act: int, what: String = "", value: int = 0) -> void:
	acted.emit(act, npc_id, what, value)


static func hall_row(id: String) -> Dictionary:
	for h: Dictionary in Crest.doc().get("halls", []):
		if str(h["id"]) == id:
			return h
	return {}


## A HallWindow message: when we ask, and after whatever we have done.
func show_window(msg: Dictionary) -> void:
	var afresh: bool = not _win.visible
	var had: int = int(state.get("crest", -1))
	wanted = false
	state = msg
	npc_id = int(msg["npc_id"])
	_win.visible = true
	_title.text = str(msg["name"])
	_text.text = str(msg["text"])
	var in_guild: bool = str(msg["guild"]) != ""
	var has: Dictionary = hall_row(str(msg["hall"]))
	_crest.texture = Crest.texture(int(msg["crest"]))
	_crest.visible = _crest.texture != null
	_mine.text = standing(msg)
	_go.visible = not has.is_empty()
	_doors.visible = not has.is_empty() and bool(msg["keeps"])
	_doors.text = "Shut the doors" if bool(msg["open"]) else "Open the doors"
	_doors.tooltip_text = "Open doors let in anybody. Shut ones let in the guild alone."
	_leave.visible = bool(msg["inside"])
	_show_halls()
	_show_trophies()
	# A crest being made up here is not undone by news of another: only what nobody has touched turns to the guild's new one.
	var touched: bool = Crest.pack(design) != had and Crest.pack(design) != Crest.pack(FIRST) if not design.is_empty() else false
	if afresh or (had != int(msg["crest"]) and not touched):
		design = Crest.unpack(int(msg["crest"])) if Crest.known(int(msg["crest"])) else FIRST.duplicate()
	_tabs.set_tab_hidden(1, not in_guild)
	_tabs.set_tab_hidden(2, not in_guild)
	if afresh:
		_tabs.current_tab = 0
	_show_crest()


## Who we are to this steward: "The Ashen Company keeps The Lodge. Its doors are shut."
static func standing(msg: Dictionary) -> String:
	if str(msg["guild"]) == "":
		return "You are in no guild, so there is no hall to show you to but other people's."
	var has: Dictionary = hall_row(str(msg["hall"]))
	if has.is_empty():
		return "%s has no hall yet." % str(msg["guild"])
	return "%s keeps %s. Its doors are %s." % [str(msg["guild"]), str(has["name"]), "open to everybody" if bool(msg["open"]) else "shut to all but members"]


func _show_halls() -> void:
	_buy_sure = false
	var next: Dictionary = hall_row(str(state["next"]))
	var in_guild: bool = str(state["guild"]) != ""
	if next.is_empty():
		_next.text = "There is no better hall to be had than the one you have."
	else:
		_next.text = "%s. %s\n%s, out of the guild bank%s. The bank gets %d places more than it had without a hall." % [str(next["name"]), str(next["text"]),
			ItemDb.format_coin(int(next["cost"])), ", which holds " + ItemDb.format_coin(int(state["coin"])) if in_guild else "", int(next["places"])]
	_buy.visible = not next.is_empty() and bool(state["leads"])
	if _buy.visible:
		_buy.text = "Buy %s" % str(next["name"])
		_buy.disabled = int(state["coin"]) < int(next["cost"])
		_buy.tooltip_text = "The guild bank does not hold that much yet." if _buy.disabled else ""
	elif in_guild and not next.is_empty():
		_next.text += "\nOnly the guild's leader may buy it."
	_clear(_guests)
	for g: Dictionary in state["guests"]:
		var row: HBoxContainer = HBoxContainer.new()
		_guests.add_child(row)
		var l: Label = Label.new()
		var inside: int = int(g["inside"])
		l.text = "%s  -  %s%s" % [str(g["guild"]), str(hall_row(str(g["hall"])).get("name", "a hall")), "" if inside == 0 else ", %d inside" % inside]
		l.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		row.add_child(l)
		var who: String = str(g["guild"])
		UI.button(row, "Visit", func() -> void: _do(VISIT, who))
	if _guests.get_child_count() == 0:
		UI.label(_guests, "None at the moment.")


## Buying takes two clicks: the coin is the whole guild's.
func _on_buy() -> void:
	var next: Dictionary = hall_row(str(state.get("next", "")))
	if next.is_empty():
		return
	if not _buy_sure:
		_buy_sure = true
		_buy_asked_ms = Time.get_ticks_msec()
		_buy.text = "Spend %s?" % ItemDb.format_coin(int(next["cost"]))
	elif Time.get_ticks_msec() - _buy_asked_ms >= DOUBLE_CLICK_MS:
		_buy_sure = false
		_do(BUY, str(next["id"]))


func _design(key: String, to: int) -> void:
	design[key] = to
	_show_crest()


func _show_crest() -> void:
	var keeps: bool = bool(state.get("keeps", false))
	var now: int = int(state.get("crest", 0))
	var made: int = Crest.pack(design)
	_preview.texture = Crest.texture(made)
	for key: String in _choices:
		(_choices[key] as OptionButton).select(int(design[key]))
		(_choices[key] as OptionButton).disabled = not keeps
	for key: String in _swatches:
		var row: Array = _swatches[key]
		for i: int in range(row.size()):
			(row[i] as Button).set_pressed_no_signal(i == int(design[key]))
			(row[i] as Button).disabled = not keeps
	_sew.disabled = not keeps or made == now
	_lay.disabled = not keeps or now == 0
	_crest_note.text = "Every member wears it on the back of their cloak, and it hangs in the hall." if keeps else "Your guild rank may not change the crest."


func _show_trophies() -> void:
	_clear(_trophies)
	var won: Array = state["trophies"]
	var has: Dictionary = hall_row(str(state["hall"]))
	var plinths: int = (has.get("plinths", []) as Array).size()
	var all: Array = Crest.doc().get("trophies", []) as Array
	_won.text = "%d of %d trophies won." % [won.size(), all.size()]
	if won.is_empty():
		_won.text += " Named foes, bosses and the great events of the world leave them to the guild of whoever beats them."
	elif has.is_empty():
		_won.text += " A hall would have a place for them."
	var on: Dictionary = {}
	for t: Dictionary in won:
		if int(t["place"]) > 0:
			on[int(t["place"])] = _trophy(str(t["id"])).get("name", "")
	for t: Dictionary in won:
		var id: String = str(t["id"])
		var def: Dictionary = _trophy(id)
		var row: HBoxContainer = HBoxContainer.new()
		_trophies.add_child(row)
		var l: Label = Label.new()
		l.text = "%s\nwon by %s on %s" % [str(def.get("name", id)), str(t["who"]), Time.get_date_string_from_unix_time(int(t["at"]))]
		l.tooltip_text = str(def.get("text", ""))
		l.mouse_filter = Control.MOUSE_FILTER_PASS
		l.add_theme_font_size_override("font_size", 13)
		l.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		row.add_child(l)
		if plinths == 0:
			continue
		var where: OptionButton = OptionButton.new()
		where.custom_minimum_size = Vector2(230.0, 0.0)
		where.clip_text = true
		where.add_item("Put away")
		for i: int in range(1, plinths + 1):
			where.add_item("Plinth %d" % i if not on.has(i) or i == int(t["place"]) else "Plinth %d (%s)" % [i, str(on[i])])
		where.select(clampi(int(t["place"]), 0, plinths))
		where.disabled = not bool(state["keeps"])
		where.item_selected.connect(func(i: int) -> void: _do(STAND, id, i))
		row.add_child(where)


static func _trophy(id: String) -> Dictionary:
	for t: Dictionary in Crest.doc().get("trophies", []):
		if str(t["id"]) == id:
			return t
	return {}


static func _clear(rows: Control) -> void:
	for c: Node in rows.get_children():
		rows.remove_child(c)
		c.queue_free()


func window_wanted() -> bool:
	return wanted or _win.visible


func any_window_open() -> bool:
	return _win.visible


func close_windows() -> void:
	wanted = false
	_win.visible = false
