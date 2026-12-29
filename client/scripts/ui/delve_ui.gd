## Phase 66: delves on the screen. The warden's window: how deep to begin, the three ways down there are today with what is
## odd about each, the week's list, and the way after our group if they are down there already. And, in a delve, how the
## floor goes, over the quest tracker: whom to put down, the keeper, the clock, and the ways on and out.
## Pure presentation: the server says all of it (DelveOffers, DelveState), and what is chosen goes out as signals.
extends Control

signal depth_wanted(npc_id: int, depth: int)
signal way_chosen(npc_id: int, depth: int, way: int)
signal acted(act: int)
## The warden's trades for what the floors pay in.
signal trades_wanted(npc_id: int)
## Phase 76: one thing out of the hoard.
signal taken(item: String)
## Something to be told large: a line over a name (the world shows its banner).
signal announced(over: String, title: String)
## How low on the screen the panel reaches (its top, while there is none), for what stands under it.
signal height_changed(bottom: float)

const UIArt := preload("res://scripts/ui/ui_art.gd")
const UI := preload("res://scripts/ui/ui.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const WorldUi := preload("res://scripts/ui/world_ui.gd")
const EventUi := preload("res://scripts/ui/event_ui.gd")
const Icons := preload("res://scripts/ui/icons.gd")

const JOIN: int = 0
const DEEPER: int = 1
const LEAVE: int = 2
const LOOK: int = 3  # into the hoard (Phase 76)
const FOLK: int = 1
const KEEPER: int = 2
const WON: int = 3
const LOST: int = 4
## Phase 76: what a floor asks for (DelveState "goal").
const HUNT: int = 0
const WARDS: int = 1
const CAPTIVE: int = 2
const HOLD: int = 3
const GOAL_COLOR: Color = Color("#9fc4e8")
const ELDER_COLOR: Color = Color("#f0c65a")
const WIDTH: float = 280.0
const TOP: float = 230.0  # under the minimap
const WAYS_WIDTH: float = 400.0
const WAYS_HEIGHT: float = 350.0  # of the ways when they are scrolled
const LIST_WIDTH: float = 230.0
const COLOR: Color = Color("#7fb0a8")
const TWIST_COLOR: Color = Color("#e0a860")

var offers: Dictionary = {}
var state: Dictionary = {}  # the last DelveState ({} = we are in none)
const SENT_SECONDS: float = 2.0
var wanted: bool = false    # we have asked a warden ourselves: their answer may open the window
var _until: float = 0.0     # seconds of our own clock
var _clock: float = 0.0
var _sent: bool = false     # a way was chosen: once is enough
var _sent_for: float = 0.0

var _win: PanelContainer
var _title: Label
var _text: Label
var _depth: Label
var _less: Button
var _more: Button
var _pays: Label
var _ways: VBoxContainer
var _scroll: ScrollContainer
var _open_row: HBoxContainer
var _open_text: Label
var _week_title: Label
var _week: VBoxContainer
var _solo_button: Button
var _all_button: Button
var solo_shown: bool = false  # the list of those who went alone
var worn_source: Callable     # what we wear, to compare the hoard's things with
var _hoard_win: PanelContainer
var _hoard_box: VBoxContainer
var _look: Button
var _panel: PanelContainer
var _name: Label
var _time: Label
var _what: Label
var _bar: ProgressBar
var _bar_fill: StyleBox
var _count: Label
var _twists: Label
var _deeper: Button
var _leave: Button


func _ready() -> void:
	name = "DelveUi"
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_build_panel()
	_build_window()
	_build_hoard()


static func _line(parent: Control, width: float, size_px: int, color: Color) -> Label:
	var l: Label = Label.new()
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	l.custom_minimum_size = Vector2(width, 0.0)
	l.mouse_filter = Control.MOUSE_FILTER_IGNORE
	l.add_theme_font_size_override("font_size", size_px)
	l.add_theme_color_override("font_color", color)
	parent.add_child(l)
	return l


# ---------------------------------------------------------------- in words

static func time_text(seconds: int) -> String:
	return str(EventUi.clock_text(seconds))


## "3. Aldric, floor 7 (4:10)"
static func rank_text(place: int, r: Dictionary) -> String:
	return "%s%s, floor %d (%s)" % ["%d. " % place if place > 0 else "", str(r["name"]), int(r["depth"]), time_text(int(r["seconds"]))]


static func party_text(n: int) -> String:
	return "alone" if n <= 1 else "a party of %d" % n


static func pays_text(o: Dictionary) -> String:
	var item: String = str(ItemDb.item(str(o["tally"])).get("name", o["tally"]))
	if int(o["tallies"]) != 1 and item.ends_with("y"):
		item = item.trim_suffix("y") + "ies"
	return "Creatures of level %d. Seen to its end, it pays each of you %d %s, coin and experience." % [int(o["level"]), int(o["tallies"]), item]


## "2 days 4 hours", "5 hours", "under an hour": how long a week's list still runs.
static func left_text(seconds: int) -> String:
	var hours: int = maxi(0, seconds) / 3600
	if hours < 1:
		return "under an hour"
	var days: int = hours / 24
	var parts: PackedStringArray = PackedStringArray()
	if days > 0:
		parts.append("%d day%s" % [days, "" if days == 1 else "s"])
	if hours % 24 > 0:
		parts.append("%d hour%s" % [hours % 24, "" if hours % 24 == 1 else "s"])
	return " ".join(parts)


static func twist_text(twists: Array) -> String:
	var out: PackedStringArray = PackedStringArray()
	for t: Dictionary in twists:
		out.append(str(t["name"]))
	return ", ".join(out)


## A keeper's name within a sentence: "the Taproot".
static func within(keeper: String) -> String:
	return "the " + keeper.trim_prefix("The ") if keeper.begins_with("The ") else keeper


static func what_text(st: Dictionary) -> String:
	match int(st["phase"]):
		FOLK:
			match int(st["goal"]):
				WARDS:
					return "Break the wards that hold the door to %s" % within(str(st["keeper"]))
				CAPTIVE:
					return "Deal with the jailers in the furthest room, and go to their captive" if int(st["slain"]) < int(st["need"]) - 1 else "Go to the captive: they know the door"
				HOLD:
					return "Go to the lamp in the furthest room, and hold it" if int(st["slain"]) == 0 else "Stay by the lamp, and keep off all who come"
			return "Put down enough of them to wake %s" % within(str(st["keeper"]))
		KEEPER:
			return "Slay %s" % within(str(st["keeper"]))
		WON:
			if int(st["hoard"]) == 1:
				return "%s Its hoard is open: one thing in it is yours, whichever you choose." % str(st["note"])
			return "%s A stair leads further down." % str(st["note"]) if bool(st["may_lead"]) else str(st["note"])
		_:
			return str(st["note"]) + " You will be brought back up."


static func count_text(st: Dictionary) -> String:
	var text: String = ""
	match int(st["phase"]):
		FOLK:
			var goal: int = int(st["goal"])
			text = "%d of %d" % [int(st["slain"]), int(st["need"])]
			if goal == WARDS:
				text += " broken"
			elif goal == CAPTIVE:
				text = "%d of %d jailers slain" % [mini(int(st["slain"]), int(st["need"]) - 1), int(st["need"]) - 1]
			elif goal == HOLD:
				text += " waves put down"
		KEEPER:
			text = "%d%% of its health left" % int(st["keeper_pct"])
		_:
			return ""
	if int(st["champion"]) == 1:
		text += "\nSomething monstrous is about: it is worth a tally more"
	var falls: int = int(st["falls"])
	return text + "\n" + ("One more death, and the floor is lost" if falls == 0 else "%d death%s still forgiven" % [falls, "" if falls == 1 else "s"])


## How far along it is (0..1).
static func share_done(st: Dictionary) -> float:
	if int(st["phase"]) == KEEPER:
		return clampf(1.0 - float(int(st["keeper_pct"])) / 100.0, 0.0, 1.0)
	return clampf(float(int(st["slain"])) / float(maxi(1, int(st["need"]))), 0.0, 1.0)


# ---------------------------------------------------------------- the warden's window

func _build_window() -> void:
	_win = PanelContainer.new()
	_win.name = "DelveWindow"
	_win.visible = false
	_win.mouse_filter = Control.MOUSE_FILTER_STOP
	add_child(_win)
	WorldUi.place(_win, Control.PRESET_CENTER, -238.0, -290.0)  # (clear of the chat)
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
	_text = _line(box, WAYS_WIDTH + LIST_WIDTH, 14, Color("#efe9da"))
	var sides: HBoxContainer = HBoxContainer.new()
	sides.add_theme_constant_override("separation", 14)
	box.add_child(sides)
	var left: VBoxContainer = VBoxContainer.new()
	left.add_theme_constant_override("separation", 6)
	left.custom_minimum_size = Vector2(WAYS_WIDTH, 0.0)
	sides.add_child(left)
	_open_row = HBoxContainer.new()
	_open_row.name = "OpenRow"
	left.add_child(_open_row)
	_open_text = _line(_open_row, WAYS_WIDTH - 110.0, 13, Color("#9fd08a"))
	_open_text.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	var join: Button = Button.new()
	join.name = "Join"
	join.text = "Follow them"
	join.pressed.connect(func() -> void: acted.emit(JOIN))
	_open_row.add_child(join)
	var row: HBoxContainer = HBoxContainer.new()
	row.add_theme_constant_override("separation", 8)
	left.add_child(row)
	_less = _step_button(row, "-", -1)
	_depth = Label.new()
	_depth.custom_minimum_size = Vector2(190.0, 0.0)
	_depth.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	row.add_child(_depth)
	_more = _step_button(row, "+", 1)
	_pays = _line(left, WAYS_WIDTH, 13, Color(1.0, 0.85, 0.4))
	_ways = VBoxContainer.new()
	_ways.name = "Ways"
	_ways.add_theme_constant_override("separation", 6)
	_ways.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_scroll = ScrollContainer.new()
	_scroll.name = "Scroll"
	_scroll.follow_focus = true
	_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	left.add_child(_scroll)
	_scroll.add_child(_ways)
	var trades: Button = Button.new()
	trades.name = "Trades"
	trades.text = "The delve chest (what tallies are traded for)"
	trades.pressed.connect(func() -> void: trades_wanted.emit(int(offers.get("npc_id", 0))))
	left.add_child(trades)
	var right: VBoxContainer = VBoxContainer.new()
	right.custom_minimum_size = Vector2(LIST_WIDTH, 0.0)
	sides.add_child(right)
	_week_title = Label.new()
	UIArt.style_heading(_week_title, 15)
	_week_title.text = "Deepest this week"
	right.add_child(_week_title)
	var lists: HBoxContainer = HBoxContainer.new()  # Phase 76
	right.add_child(lists)
	_all_button = _list_button(lists, "All", "Everybody who went down", false)
	_solo_button = _list_button(lists, "Alone", "Those who were the only player there, the whole floor long (hired companions may come)", true)
	_week = VBoxContainer.new()
	_week.name = "Week"
	right.add_child(_week)


func _step_button(parent: Control, text: String, by: int) -> Button:
	var b: Button = Button.new()
	b.text = text
	b.custom_minimum_size = Vector2(34.0, 0.0)
	b.tooltip_text = "Begin a floor %s" % ("higher" if by < 0 else "deeper")
	b.pressed.connect(func() -> void: depth_wanted.emit(int(offers["npc_id"]), int(offers["depth"]) + by))
	parent.add_child(b)
	return b


func _list_button(parent: Control, text: String, tip: String, solo: bool) -> Button:
	var b: Button = Button.new()
	b.text = text
	b.tooltip_text = tip
	b.toggle_mode = true
	b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	b.pressed.connect(func() -> void:
		solo_shown = solo
		_show_list(offers))
	parent.add_child(b)
	return b


## Whether a DelveOffers message is to be shown: in the open window, or if we asked for it.
func offers_wanted() -> bool:
	return wanted or _win.visible


func show_offers(msg: Dictionary) -> void:
	wanted = false
	_sent = false
	offers = msg
	_title.text = str(msg["title"])
	_text.text = str(msg["text"])
	var depth: int = int(msg["depth"])
	_depth.text = "Begin at floor %d" % depth
	_less.disabled = depth <= 1
	_more.disabled = depth >= int(msg["most"])
	_more.tooltip_text = "Begin a floor deeper" if not _more.disabled else "See floor %d to its end first" % depth
	_pays.text = pays_text(msg)
	_open_row.visible = str(msg["open"]) != ""
	_open_text.text = "Yours is still open: %s." % str(msg["open"])
	_clear(_ways)
	var ways: Array = msg["ways"] as Array
	for i: int in range(ways.size()):
		_ways.add_child(_way_row(i, ways[i] as Dictionary))
	# (With two twists or three to a way they would not fit the smallest screen: then they are scrolled through.)
	var many: bool = ways.any(func(w: Dictionary) -> bool: return (w["twists"] as Array).size() + (1 if str(w["elder"]) != "" else 0) + (1 if int(w["goal"]) != HUNT else 0) > 1)
	_scroll.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_SHOW_ALWAYS if many else ScrollContainer.SCROLL_MODE_DISABLED
	_scroll.custom_minimum_size = Vector2(0.0, WAYS_HEIGHT if many else 0.0)
	_scroll.scroll_vertical = 0
	_show_list(msg)
	_hoard_win.visible = false
	_win.visible = true
	_win.reset_size()


## The week's list: everybody's, or (Phase 76) that of those who went alone.
func _show_list(msg: Dictionary) -> void:
	_all_button.set_pressed_no_signal(not solo_shown)
	_solo_button.set_pressed_no_signal(solo_shown)
	_clear(_week)
	if msg.is_empty():
		return
	var mine: int = int(msg["solo_place" if solo_shown else "place"])
	var place: int = 0
	for r: Dictionary in msg["solo" if solo_shown else "week"]:
		place += 1
		var l: Label = _line(_week, LIST_WIDTH, 13, Color("#9fd08a") if place == mine else Color("#efe9da"))
		l.text = rank_text(place, r)
		l.tooltip_text = "Seen to its end by %s" % party_text(int(r["party"]))
		l.mouse_filter = Control.MOUSE_FILTER_PASS
	if not bool(msg["list_ready"]):
		_line(_week, LIST_WIDTH, 13, Color("#b9ab8c")).text = "The list is still being looked out. Ask again in a moment."
	elif place == 0:
		_line(_week, LIST_WIDTH, 13, Color("#b9ab8c")).text = "Nobody yet, on their own. The first floor would do." if solo_shown else "Nobody yet. The first floor would do."
	var own: Array = msg["solo_own" if solo_shown else "own"] as Array
	if not own.is_empty() and mine > place:
		_line(_week, LIST_WIDTH, 13, Color("#9fd08a")).text = rank_text(mine, own[0] as Dictionary)
	_line(_week, LIST_WIDTH, 12, Color("#b9ab8c")).text = "It begins anew in %s." % left_text(int(msg["week_left"]))
	var last: Array = msg["last_week"] as Array
	if not last.is_empty() and not solo_shown:
		_line(_week, LIST_WIDTH, 13, Color("#d9c9a8")).text = "\nLast week"
		for i: int in range(last.size()):
			_line(_week, LIST_WIDTH, 12, Color("#b9ab8c")).text = rank_text(i + 1, last[i] as Dictionary)
	_win.reset_size()


static func _clear(box: Control) -> void:
	for c: Node in box.get_children():
		box.remove_child(c)
		c.queue_free()


func _way_row(index: int, w: Dictionary) -> Control:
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
	var inner: float = WAYS_WIDTH - 128.0  # (beside the button, and a scroll bar)
	_line(box, inner, 15, COLOR.lightened(0.3)).text = str(w["name"])
	_line(box, inner, 12, Color("#d9d2c0")).text = str(w["text"])
	if str(w["elder"]) != "":  # Phase 76
		_line(box, inner, 12, ELDER_COLOR).text = "An elder keeper: %s. There is a hoard behind it." % str(w["elder"])
	if int(w["goal"]) != HUNT:
		_line(box, inner, 12, GOAL_COLOR).text = "%s: %s" % [str(w["goal_name"]), str(w["goal_text"])]
	for t: Dictionary in w["twists"]:
		_line(box, inner, 12, TWIST_COLOR).text = "%s: %s" % [str(t["name"]), str(t["text"])]
	var b: Button = Button.new()
	b.name = "Go"
	b.text = "Go down"
	b.custom_minimum_size = Vector2(84.0, 0.0)
	b.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	b.pressed.connect(func() -> void: choose_way(index))
	line.add_child(b)
	return row


func choose_way(index: int) -> void:
	if _sent or offers.is_empty() or index < 0 or index >= (offers["ways"] as Array).size():
		return
	_sent = true
	_sent_for = 0.0
	way_chosen.emit(int(offers["npc_id"]), int(offers["depth"]), index)


## Which delve an act of ours is about (DelveAct "run"): the one the window names, if we are to follow somebody down.
func run_of(act: int) -> int:
	return int(offers.get("run", 0)) if act == JOIN else 0


func any_window_open() -> bool:
	return _win.visible or _hoard_win.visible


func close_windows() -> void:
	wanted = false  # (an answer still on its way opens nothing any more)
	_win.visible = false
	_hoard_win.visible = false


# ---------------------------------------------------------------- Phase 76: the hoard

func _build_hoard() -> void:
	_hoard_win = PanelContainer.new()
	_hoard_win.name = "HoardWindow"
	_hoard_win.visible = false
	_hoard_win.mouse_filter = Control.MOUSE_FILTER_STOP
	add_child(_hoard_win)
	WorldUi.place(_hoard_win, Control.PRESET_CENTER, -190.0, -200.0)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 6)
	_hoard_win.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	var title: Label = Label.new()
	UIArt.style_heading(title, 18)
	title.text = "The hoard"
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	head.add_child(title)
	var close: Button = Button.new()
	close.text = "x"
	close.pressed.connect(close_windows)
	head.add_child(close)
	_line(box, 380.0, 13, Color("#efe9da")).text = "One of these is yours. Who goes without choosing takes the tallies."
	_hoard_box = VBoxContainer.new()
	_hoard_box.name = "Things"
	_hoard_box.add_theme_constant_override("separation", 6)
	box.add_child(_hoard_box)


## A DelveHoard message: what is in it for us (nothing: we have had it).
func show_hoard(msg: Dictionary) -> void:
	_clear(_hoard_box)
	var worn: Dictionary = worn_source.call() as Dictionary if worn_source.is_valid() else {}
	for o: Dictionary in msg["items"]:
		var id: String = str(o["item"])
		var count: int = int(o["count"])
		var it: Dictionary = ItemDb.item(id)
		var row: HBoxContainer = HBoxContainer.new()
		row.add_theme_constant_override("separation", 8)
		_hoard_box.add_child(row)
		var pic: Control = Control.new()
		pic.custom_minimum_size = Vector2(44.0, 44.0)
		pic.mouse_filter = Control.MOUSE_FILTER_IGNORE
		row.add_child(pic)
		Icons.show(Icons.make(pic, 2.0), Icons.for_item(it))
		var text: VBoxContainer = VBoxContainer.new()
		text.add_theme_constant_override("separation", 0)
		text.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		row.add_child(text)
		_line(text, 230.0, 14, ItemDb.rarity_color(id)).text = "%s%s" % ["%d x " % count if count > 1 else "", ItemDb.name_of(id)]
		var about: Label = _line(text, 230.0, 12, Color("#d9d2c0"))
		about.text = about_item(id, count)
		row.tooltip_text = ItemDb.tooltip(id, count, ItemDb.comparison_item(it, worn))
		row.mouse_filter = Control.MOUSE_FILTER_STOP
		var b: Button = Button.new()
		b.text = "Take it"
		b.custom_minimum_size = Vector2(84.0, 0.0)
		b.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		b.pressed.connect(func() -> void: taken.emit(id))
		row.add_child(b)
	_hoard_win.visible = not (msg["items"] as Array).is_empty()
	_win.visible = false if _hoard_win.visible else _win.visible
	_hoard_win.reset_size()


## All there is to know of a thing before it is chosen, its numbers in one run ("AC +1, HP +8, STR +2").
static func about_item(id: String, count: int) -> String:
	var out: Array[String] = []
	var numbers: Array[String] = []
	for line: String in ItemDb.tooltip_lines(id, count).slice(1):
		if line.begins_with("Compared to"):
			break
		if line.length() < 24 and (line.contains(" +") or line.contains(" -")) and line.right(1).is_valid_int():
			numbers.append(line)
			continue
		if not numbers.is_empty():
			out.append(", ".join(numbers))
			numbers.clear()
		out.append(line)
	if not numbers.is_empty():
		out.append(", ".join(numbers))
	return "\n".join(out)


# ---------------------------------------------------------------- how the floor goes

func _build_panel() -> void:
	_panel = PanelContainer.new()
	_panel.name = "DelvePanel"
	_panel.mouse_filter = Control.MOUSE_FILTER_PASS
	var s: StyleBoxFlat = StyleBoxFlat.new()
	s.bg_color = Color(0.07, 0.06, 0.06, 0.72)
	s.set_corner_radius_all(6)
	s.set_content_margin_all(8.0)
	_panel.add_theme_stylebox_override("panel", UIArt.hud_style(s))
	_panel.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	_panel.offset_left = -WIDTH - 20.0
	_panel.offset_right = -20.0
	_panel.offset_top = TOP
	_panel.custom_minimum_size = Vector2(WIDTH, 0.0)
	_panel.visible = false
	add_child(_panel)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 2)
	_panel.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	_name = Label.new()
	_name.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_name.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	UIArt.style_heading(_name, 16)
	_name.add_theme_color_override("font_color", COLOR.lightened(0.45))
	head.add_child(_name)
	_time = Label.new()
	_time.add_theme_font_size_override("font_size", 14)
	_time.add_theme_color_override("font_color", Color("#f2e6c4"))
	head.add_child(_time)
	_twists = _outlined(box, 12, TWIST_COLOR)
	_twists.mouse_filter = Control.MOUSE_FILTER_PASS
	_what = _outlined(box, 13, Color("#efe9da"))
	_bar = ProgressBar.new()
	_bar.custom_minimum_size = Vector2(0.0, 9.0)
	_bar.show_percentage = false
	_bar.max_value = 1.0
	_bar.step = 0.001
	_bar.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_bar_fill = UIArt.style_bar(_bar, COLOR)
	box.add_child(_bar)
	_count = _outlined(box, 12, Color("#efe9da"))
	_look = Button.new()  # Phase 76
	_look.name = "Look"
	_look.text = "Look into the hoard"
	_look.focus_mode = Control.FOCUS_NONE
	_look.tooltip_text = "From beside it. One thing in it is yours: who goes without choosing takes the tallies"
	_look.pressed.connect(func() -> void: acted.emit(LOOK))
	box.add_child(_look)
	var buttons: HBoxContainer = HBoxContainer.new()
	box.add_child(buttons)
	_deeper = Button.new()
	_deeper.name = "Deeper"
	_deeper.text = "Go deeper"
	_deeper.focus_mode = Control.FOCUS_NONE
	_deeper.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_deeper.tooltip_text = "Everybody here goes down to the next floor"
	_deeper.pressed.connect(func() -> void: acted.emit(DEEPER))
	buttons.add_child(_deeper)
	_leave = Button.new()
	_leave.name = "Leave"
	_leave.text = "Leave"
	_leave.focus_mode = Control.FOCUS_NONE
	_leave.tooltip_text = "Back up to where the way down began"
	_leave.pressed.connect(func() -> void: acted.emit(LEAVE))
	buttons.add_child(_leave)
	_panel.minimum_size_changed.connect(_fit, CONNECT_DEFERRED)
	_panel.resized.connect(_tell_height)
	_panel.visibility_changed.connect(_tell_height)


static func _outlined(parent: Control, size_px: int, color: Color) -> Label:
	var l: Label = _line(parent, WIDTH - 24.0, size_px, color)
	l.add_theme_color_override("font_outline_color", Color(0, 0, 0))
	l.add_theme_constant_override("outline_size", 3)
	return l


## Phase 68: a panel grows with its text by itself, but never shrinks again; and how tall wrapped text is, is known only
## once it has been laid out.
func _fit() -> void:
	if _panel.size.y > _panel.get_combined_minimum_size().y:
		_panel.reset_size()


func _tell_height() -> void:
	height_changed.emit(TOP + _panel.size.y + 8.0 if _panel.visible else TOP)


## A DelveState message.
func set_state(msg: Dictionary) -> void:
	var before: int = int(state.get("phase", 0))
	var phase: int = int(msg["phase"])
	state = msg if phase != 0 else {}
	_panel.visible = phase != 0
	_look.visible = phase == WON and int(msg.get("hoard", 0)) == 1
	if not _look.visible:
		_hoard_win.visible = false
	if phase == 0:
		return
	_until = _clock + float(int(msg["seconds"]))
	if before != 0 and phase != before:  # (where we are, the zone's own banner says)
		match phase:
			KEEPER:
				announced.emit("Something stirs", str(msg["keeper"]))
			WON:
				announced.emit("Floor %d" % int(msg["depth"]), "Seen to its end")
			LOST:
				announced.emit("Floor %d" % int(msg["depth"]), "Lost")
	_name.text = "%s, floor %d" % [str(msg["name"]), int(msg["depth"])]
	_twists.text = twist_text(msg["twists"] as Array)
	_twists.visible = _twists.text != ""
	var tips: PackedStringArray = PackedStringArray()
	for t: Dictionary in msg["twists"]:
		tips.append("%s: %s" % [str(t["name"]), str(t["text"])])
	_twists.tooltip_text = "\n".join(tips)
	_what.text = what_text(msg)
	_bar.visible = phase == FOLK or phase == KEEPER
	_bar.value = share_done(msg)
	UIArt.set_bar_color(_bar_fill, COLOR if phase == FOLK else Color("#d0503a"))
	_count.text = count_text(msg)
	_count.visible = _count.text != ""
	_deeper.visible = phase == WON and bool(msg["may_lead"])
	_show_time()
	_fit.call_deferred()


func in_delve() -> bool:
	return not state.is_empty()


func shown_text() -> String:
	return "\n".join([_name.text, _twists.text, _time.text, _what.text, _count.text])


## For the maps: where the keeper is, or will be (an EventMark: 1 = a leader, 3 = what is made for); Phase 76: or first what the
## floor's goal is about, and at the end the hoard.
func marks() -> Array:
	var phase: int = int(state.get("phase", 0))
	if phase == WON and int(state["hoard"]) == 1:
		return [{"x": float(state["hoard_x"]), "z": float(state["hoard_z"]), "what": 3}]
	var places: Array = []
	if phase == FOLK:
		for m: Dictionary in state["marks"]:
			if not bool(m["done"]):
				places.append({"x": float(m["x"]), "z": float(m["z"]), "what": 3})
	if not places.is_empty():
		return places
	if phase != FOLK and phase != KEEPER:
		return []
	return [{"x": float(state["keeper_x"]), "z": float(state["keeper_z"]), "what": 1 if phase == KEEPER else 3}]


func _show_time() -> void:
	_time.text = time_text(ceili(_until - _clock)) if int(state.get("seconds", 0)) > 0 else ""


func _process(delta: float) -> void:
	_clock += delta
	if _sent:  # (refused, one may choose again: the server has said why)
		_sent_for += delta
		_sent = _sent_for < SENT_SECONDS
	if _panel.visible:
		_show_time()
