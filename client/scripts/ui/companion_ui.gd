## Hired companions (Phase 62): the recruiter's window (who is for hire, and what they ask), and the panel of those we
## have: health, mana, what each is about and how long they stay, with orders for all of them and, from the menu beside
## each, for one. Our group mates' companions here are listed under them. A click on a row targets them.
## Pure presentation: what is chosen goes out as signals and the world sends it to the server.
extends Control

signal hire_chosen(npc_id: int, person: String)
signal ordered(command: int, person: String)
signal target_requested(entity_id: int)
signal offers_stale(npc_id: int)  # Phase 63: what they ask has changed: ask the recruiter again
signal gift_chosen(person: String, item_id: String)  # Phase 63: "" = ask for it back

const UI := preload("res://scripts/ui/ui.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const UIArt := preload("res://scripts/ui/ui_art.gd")
const WorldUi := preload("res://scripts/ui/world_ui.gd")

## CompanionCommand.command values (server/src/game/companions.hpp: CompanionOrder).
const ATTACK: int = 0
const FOLLOW: int = 1
const HOLD: int = 2
const STAND_DOWN: int = 3
const DISMISS: int = 4
const RENEW: int = 5
## Phase 63: menu ids past the orders: ask for a keepsake back, and the keepsakes of the pack from GIFT on.
const TAKE_BACK: int = 99
const GIFT: int = 100
## CompanionInfo.state: here, waiting for a place in the group, or fallen.
const HERE: int = 0
const FALLEN: int = 2
const NO_MANA: int = 255
const LEFT: float = 12.0
const TOP: float = 150.0
const WIDTH: float = 262.0
const SOON: int = 600  # seconds left at which the time shows as running out
const ROLE_COLORS: Array[Color] = [Color(0.75, 0.82, 0.95), Color(0.7, 1.0, 0.75), Color(1.0, 0.72, 0.5), Color(0.95, 0.9, 0.6)]

var npc_id: int = 0
var offers: Dictionary = {}
var companions: Array = []  # CompanionInfo rows, ours first
var fee: int = 0
## What else stands down the left side of the screen (a Callable returning Array[Rect2]): the panel goes under it.
var above_source: Callable
## Phase 63: how things stand with each of ours, by id (CompanionTie), and the keepsakes in our pack (a Callable
## returning Array[String] of item ids, each once).
var ties: Dictionary = {}
var keepsakes_source: Callable
var wanted: bool = false  # we have asked a recruiter ourselves: their answer may open the window
var stale: bool = false  # what they ask has changed since the offers came: nobody is hired until they have answered again
var _asked_fee: int = 0  # the fee we last asked again about (once for each: they may be out of earshot)
var _offer_win: PanelContainer
var _offer_title: Label
var _offer_text: Label
var _offer_terms: Label
var _offer_list: VBoxContainer
var _panel: PanelContainer
var _rows: VBoxContainer
var _shown: Array = []  # what _rows was built for: [id, entity id] of each
var _confirm: ConfirmationDialog
var _confirming: String = ""


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_build_panel()
	_build_offers()
	_confirm = ConfirmationDialog.new()
	_confirm.title = "Send home"
	_confirm.confirmed.connect(func() -> void: ordered.emit(DISMISS, _confirming))
	add_child(_confirm)


# ------------------------------------------------------------------------------ the recruiter

func _build_offers() -> void:
	_offer_win = PanelContainer.new()
	_offer_win.name = "RecruiterWindow"
	_offer_win.visible = false
	_offer_win.mouse_filter = Control.MOUSE_FILTER_STOP
	_offer_win.custom_minimum_size = Vector2(480.0, 0.0)
	add_child(_offer_win)
	WorldUi.place(_offer_win, Control.PRESET_CENTER, -240.0, -270.0)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 6)
	_offer_win.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	_offer_title = Label.new()
	UIArt.style_heading(_offer_title, 18)
	_offer_title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	head.add_child(_offer_title)
	var close: Button = Button.new()
	close.text = "x"
	close.pressed.connect(close_windows)
	head.add_child(close)
	_offer_text = _wrapped(box, 460.0)
	_offer_terms = _wrapped(box, 460.0)
	_offer_terms.add_theme_color_override("font_color", Color(1.0, 0.85, 0.4))
	var scroll: ScrollContainer = ScrollContainer.new()
	scroll.custom_minimum_size = Vector2(460.0, 350.0)
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	box.add_child(scroll)
	_offer_list = VBoxContainer.new()
	_offer_list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_offer_list.add_theme_constant_override("separation", 6)
	scroll.add_child(_offer_list)


static func _wrapped(parent: Control, width: float, font_size: int = 0) -> Label:
	var l: Label = Label.new()
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	l.custom_minimum_size = Vector2(width, 0.0)
	if font_size > 0:
		l.add_theme_font_size_override("font_size", font_size)
	parent.add_child(l)
	return l


## A CompanionOffers message (again after each hire).
func show_offers(msg: Dictionary) -> void:
	wanted = false
	stale = false
	_asked_fee = int(msg["fee"])
	_draw_offers(msg)


## Whether a CompanionOffers message is to be shown: in the open window, or if we asked for it. An answer to our asking
## again may come after the window was closed.
func offers_wanted() -> bool:
	return wanted or _offer_win.visible


func _draw_offers(msg: Dictionary) -> void:
	npc_id = int(msg["npc_id"])
	offers = msg
	_offer_title.text = str(msg["title"])
	_offer_text.text = str(msg["text"])
	_offer_terms.text = terms(msg) if not stale else "What they ask has changed. Talk to the recruiter again if they do not say."
	for c: Node in _offer_list.get_children():
		_offer_list.remove_child(c)
		c.queue_free()
	var full: bool = int(msg["hired"]) >= int(msg["most"])
	for p: Variant in msg["people"]:
		_offer_list.add_child(_offer_row(p as Dictionary, full))
	_offer_win.visible = true


## "Each asks 3g 2s for 2 hours at your side. You may keep 3 (you have 1)."
static func terms(msg: Dictionary) -> String:
	return "Each asks %s for %s at your side. You may keep %d at once (you have %d)." % [
		WorldUi.coin_text(int(msg["fee"])), span(int(msg["seconds"])), int(msg["most"]), int(msg["hired"])]


## Seconds as "2 hours", "1 hour 5 minutes", "12 minutes"; under a minute "less than a minute".
static func span(seconds: int) -> String:
	var minutes: int = seconds / 60
	if minutes < 1:
		return "less than a minute"
	var hours: int = minutes / 60
	minutes %= 60
	var parts: PackedStringArray = PackedStringArray()
	if hours > 0:
		parts.append("%d hour%s" % [hours, "" if hours == 1 else "s"])
	if minutes > 0:
		parts.append("%d minute%s" % [minutes, "" if minutes == 1 else "s"])
	return " ".join(parts)


func _offer_row(p: Dictionary, full: bool) -> Control:
	var row: PanelContainer = PanelContainer.new()
	var style: StyleBoxFlat = StyleBoxFlat.new()
	style.bg_color = Color(0.0, 0.0, 0.0, 0.3)
	style.set_corner_radius_all(3)
	style.set_content_margin_all(6)
	row.add_theme_stylebox_override("panel", style)
	var line: HBoxContainer = HBoxContainer.new()
	line.add_theme_constant_override("separation", 8)
	row.add_child(line)
	var box: VBoxContainer = VBoxContainer.new()
	box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	box.add_theme_constant_override("separation", 1)
	line.add_child(box)
	var head: Label = Label.new()
	head.text = "%s, %s" % [str(p["name"]), str(p["kind"])]
	head.add_theme_color_override("font_color", role_color(int(p["role"])))
	box.add_child(head)
	if int(p["fee"]) < int(offers["fee"]):  # Phase 63
		head.text += "  (a friend: %s)" % WorldUi.coin_text(int(p["fee"]))
	_wrapped(box, 340.0, 13).text = str(p["text"])
	var does: Label = _wrapped(box, 340.0, 12)
	does.text = str(p["kind_text"])
	does.add_theme_color_override("font_color", Color(0.75, 0.75, 0.72))
	var b: Button = Button.new()
	var hired: bool = bool(p["hired"])
	b.text = "With you" if hired else "Hire"
	b.disabled = hired or full or stale
	b.custom_minimum_size = Vector2(80.0, 0.0)
	b.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	var person: String = str(p["id"])
	b.pressed.connect(func() -> void: hire_chosen.emit(npc_id, person))
	line.add_child(b)
	return row


static func role_color(role: int) -> Color:
	return ROLE_COLORS[clampi(role, 0, ROLE_COLORS.size() - 1)]


func offers_visible() -> bool:
	return _offer_win.visible


func any_window_open() -> bool:
	return _offer_win.visible


func close_windows() -> void:
	wanted = false  # (an answer still on its way opens nothing any more)
	_offer_win.visible = false


# ------------------------------------------------------------------------------ the panel

func _build_panel() -> void:
	_panel = PanelContainer.new()
	_panel.name = "CompanionPanel"
	_panel.visible = false
	var s: StyleBoxFlat = StyleBoxFlat.new()
	s.bg_color = Color(0.05, 0.04, 0.04, 0.6)
	s.border_color = Color(0.4, 0.3, 0.22)
	s.set_border_width_all(1)
	s.set_corner_radius_all(4)
	s.set_content_margin_all(6)
	_panel.add_theme_stylebox_override("panel", UIArt.hud_style(s))
	_panel.position = Vector2(LEFT, TOP)
	_panel.custom_minimum_size = Vector2(WIDTH, 0.0)
	add_child(_panel)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 4)
	_panel.add_child(box)
	_rows = VBoxContainer.new()
	_rows.add_theme_constant_override("separation", 3)
	box.add_child(_rows)
	var orders: HBoxContainer = HBoxContainer.new()
	orders.name = "Orders"
	orders.add_theme_constant_override("separation", 3)
	box.add_child(orders)
	for entry: Array in [["Attack", ATTACK, "All of them attack your target"], ["Follow", FOLLOW, "Come along, and fight what fights us"],
			["Hold", HOLD, "Stay where they stand, and fight what comes near"], ["Stand down", STAND_DOWN, "Follow, and leave everything alone (a mender heals nobody)"]]:
		var b: Button = Button.new()
		b.text = str(entry[0])
		b.tooltip_text = str(entry[2])
		b.add_theme_font_size_override("font_size", 11)
		b.focus_mode = Control.FOCUS_NONE
		var order: int = int(entry[1])
		b.pressed.connect(func() -> void: ordered.emit(order, ""))
		orders.add_child(b)


## A CompanionState message: ours, and those of our group mates who are here.
func set_companions(msg: Dictionary) -> void:
	companions = msg["companions"] as Array
	fee = int(msg["fee"])
	var ids: Array = companions.map(func(c: Dictionary) -> Array: return [str(c["id"]), str(c["owner"]), int(c["entity_id"])])
	if ids != _shown:  # (while the same ones stand there only their bars and words change: no row is taken from under the mouse)
		_shown = ids
		for c: Node in _rows.get_children():
			_rows.remove_child(c)
			c.queue_free()
		for c: Dictionary in companions:
			_rows.add_child(_row(c))
	for i: int in range(companions.size()):
		_fill(_rows.get_child(i), companions[i] as Dictionary)
	_panel.visible = not companions.is_empty()
	(_panel.find_child("Orders", true, false) as Control).visible = not mine().is_empty()
	_panel.reset_size()
	if _offer_win.visible:
		_refresh_offers()


## Someone sent home or gone while the recruiter's window is open: there is room for another.
func _refresh_offers() -> void:
	var ids: Array = mine().map(func(c: Dictionary) -> String: return str(c["id"]))
	var changed: bool = int(offers["hired"]) != ids.size()
	for p: Dictionary in offers["people"]:
		if bool(p["hired"]) != (str(p["id"]) in ids):
			p["hired"] = str(p["id"]) in ids
			changed = true
	if changed:
		offers["hired"] = ids.size()
		_draw_offers(offers)
	if int(offers["fee"]) != fee and fee > 0 and fee != _asked_fee:  # a level more
		_asked_fee = fee
		_ask_again()


## Phase 63: what each asks now, only the server says.
func _ask_again() -> void:
	stale = true
	_draw_offers(offers)
	offers_stale.emit(npc_id)


## Phase 63: a CompanionTies message: the errands of ours, who is a friend, and what they carry.
func set_ties(msg: Dictionary) -> void:
	var before: Dictionary = ties
	ties = {}
	var new_friend: bool = false
	for t: Dictionary in msg["ties"]:
		var id: String = str(t["id"])
		ties[id] = t
		new_friend = new_friend or (bool(t["done"]) and before.has(id) and not bool((before[id] as Dictionary)["done"]))
	if new_friend and _offer_win.visible:  # (they ask less from now on)
		_ask_again()
	for i: int in range(mini(companions.size(), _rows.get_child_count())):
		_fill(_rows.get_child(i), companions[i] as Dictionary)
	_panel.reset_size()


## "Errand: 3 of 20", "A friend", "A friend (Whetstone Charm)"; "" = nothing to say.
static func tie_text(t: Dictionary) -> String:
	if t.is_empty() or int(t["want"]) == 0:
		return ""
	if not bool(t["done"]):
		return "Errand: %d of %d" % [int(t["have"]), int(t["want"])]
	return "A friend" if str(t["keepsake"]) == "" else "A friend (%s)" % str(ItemDb.item(str(t["keepsake"])).get("name", t["keepsake"]))


func mine() -> Array:
	return companions.filter(func(c: Dictionary) -> bool: return str(c["owner"]) == "")


func panel_visible() -> bool:
	return _panel.visible


func _row(c: Dictionary) -> Control:
	var row: PanelContainer = PanelContainer.new()
	var style: StyleBoxFlat = StyleBoxFlat.new()
	style.bg_color = Color(0.0, 0.0, 0.0, 0.3)
	style.set_content_margin_all(3)
	row.add_theme_stylebox_override("panel", style)
	row.mouse_filter = Control.MOUSE_FILTER_STOP
	var line: HBoxContainer = HBoxContainer.new()
	line.mouse_filter = Control.MOUSE_FILTER_IGNORE
	row.add_child(line)
	var box: VBoxContainer = VBoxContainer.new()
	box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	box.add_theme_constant_override("separation", 1)
	box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	line.add_child(box)
	for what: String in ["Who", "What", "Tie"]:
		var l: Label = Label.new()
		l.name = what
		l.add_theme_font_size_override("font_size", 13 if what == "Who" else 11)
		l.clip_text = true
		l.mouse_filter = Control.MOUSE_FILTER_IGNORE
		box.add_child(l)
		if what == "Who":
			l.add_theme_color_override("font_color", role_color(int(c["role"])))
			_bar(box, "Health", Color(0.25, 0.7, 0.35), 8.0)
			_bar(box, "Mana", Color(0.2, 0.4, 0.95), 4.0)
	if str(c["owner"]) == "":
		line.add_child(_menu(str(c["id"]), str(c["name"])))
	var eid: int = int(c["entity_id"])
	row.gui_input.connect(func(e: InputEvent) -> void:
		var mb: InputEventMouseButton = e as InputEventMouseButton
		if mb != null and mb.pressed and mb.button_index == MOUSE_BUTTON_LEFT and eid != 0:
			target_requested.emit(eid))
	return row


func _bar(parent: Control, bar_name: String, fill: Color, height: float) -> void:
	var b: ProgressBar = ProgressBar.new()
	b.name = bar_name
	b.custom_minimum_size = Vector2(0.0, height)
	b.show_percentage = false
	b.mouse_filter = Control.MOUSE_FILTER_IGNORE
	UIArt.style_bar(b, fill)
	parent.add_child(b)


## The orders for one of them: the button at the end of the row.
func _menu(person: String, person_name: String) -> MenuButton:
	var m: MenuButton = MenuButton.new()
	m.name = "Menu"
	m.text = "..."
	m.flat = false
	m.tooltip_text = "Orders for %s alone" % person_name
	m.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	var pop: PopupMenu = m.get_popup()
	for entry: Array in [["Attack my target", ATTACK], ["Follow", FOLLOW], ["Hold here", HOLD], ["Stand down", STAND_DOWN], ["Keep on longer", RENEW],
			["Send home...", DISMISS]]:
		pop.add_item(str(entry[0]), int(entry[1]))
	m.about_to_popup.connect(func() -> void: _dress_menu(pop, person))
	pop.id_pressed.connect(func(order: int) -> void:
		if order == DISMISS:
			_confirming = person
			_confirm.dialog_text = "Send %s home? What was paid is not given back." % person_name
			_confirm.popup_centered()
		elif order == TAKE_BACK:
			gift_chosen.emit(person, "")
		elif order >= GIFT:
			gift_chosen.emit(person, str(pop.get_item_metadata(pop.get_item_index(order))))
		else:
			ordered.emit(order, person))
	return m


## What the menu says as it opens: what they ask now, and for a friend, the keepsakes we have for them.
func _dress_menu(pop: PopupMenu, person: String) -> void:
	var t: Dictionary = ties.get(person, {}) as Dictionary
	pop.set_item_text(pop.get_item_index(RENEW), "Keep on longer (%s)" % WorldUi.coin_text(int(t.get("fee", fee))))
	for i: int in range(pop.item_count - 1, -1, -1):
		if pop.get_item_id(i) >= TAKE_BACK:
			pop.remove_item(i)
	if not bool(t.get("done", false)):
		return
	if str(t["keepsake"]) != "":
		pop.add_item("Ask for the keepsake back", TAKE_BACK)
	if not keepsakes_source.is_valid():
		return
	for id: String in keepsakes_source.call():
		var it: Dictionary = ItemDb.item(id)
		pop.add_item("Give the %s (%s)" % [str(it.get("name", id)), ", ".join(ItemDb.keepsake_lines(it))], GIFT + pop.item_count)
		pop.set_item_metadata(pop.item_count - 1, id)


func _fill(row: Node, c: Dictionary) -> void:
	var here: bool = int(c["state"]) == HERE
	(row.find_child("Who", true, false) as Label).text = "%s, %s" % [str(c["name"]), str(c["kind"])]
	var hp: ProgressBar = row.find_child("Health", true, false)
	hp.value = int(c["hp_pct"])
	hp.visible = here
	var mana: ProgressBar = row.find_child("Mana", true, false)
	mana.value = int(c["mana_pct"])
	mana.visible = here and int(c["mana_pct"]) != NO_MANA
	var what: Label = row.find_child("What", true, false)
	what.text = doing(c)
	what.add_theme_color_override("font_color", Color(1.0, 0.7, 0.4) if here and str(c["owner"]) == "" and int(c["seconds"]) <= SOON else Color(0.8, 0.8, 0.78))
	var t: Dictionary = (ties.get(str(c["id"]), {}) as Dictionary) if str(c["owner"]) == "" else {}
	var tie: Label = row.find_child("Tie", true, false)
	tie.text = tie_text(t)
	tie.visible = tie.text != ""
	tie.add_theme_color_override("font_color", Color(1.0, 0.85, 0.5) if bool(t.get("done", false)) else Color(0.7, 0.75, 0.85))
	var tip: String = ""
	if not t.is_empty() and not bool(t["done"]):
		tip = "\"%s\"" % str(t["errand"])
	elif not t.is_empty() and str(t["keepsake"]) != "":
		tip = "Carries the %s: %s" % [str(ItemDb.item(str(t["keepsake"])).get("name", t["keepsake"])), ", ".join(ItemDb.keepsake_lines(ItemDb.item(str(t["keepsake"]))))]
	(row as Control).tooltip_text = tip
	(row as Control).modulate = Color(1.0, 1.0, 1.0, 1.0 if here else 0.7)


## "Following, 1 hour 12 minutes left", "Fallen, back in 40 seconds", "Waits: no room in the group", "With Kael".
static func doing(c: Dictionary) -> String:
	var seconds: int = int(c["seconds"])
	match int(c["state"]):
		HERE:
			var act: String = "Fighting" if int(c["target_id"]) != 0 else ["Following", "Holding", "Standing down"][clampi(int(c["mode"]), 0, 2)]
			if str(c["owner"]) != "":
				return "%s's companion" % str(c["owner"])
			return "%s, %s left" % [act, span(seconds)]
		FALLEN:
			return "Fallen, back in %d seconds (out of a fight)" % maxi(1, seconds)
	return "Waits: there is no place for them here"


## Under whatever else stands down the left side: the song, the pet, the group.
func _process(_delta: float) -> void:
	if not _panel.visible:
		return
	var y: float = TOP
	if above_source.is_valid():
		for r: Rect2 in above_source.call():
			if r.position.x < LEFT + WIDTH:
				y = maxf(y, r.end.y + 6.0)
	_panel.position = Vector2(LEFT, minf(y, maxf(0.0, size.y - _panel.size.y - 8.0)))
