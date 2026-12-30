## World HUD pieces (Phase 6): the travel window (teleport stones, ferries, soulbinders), NPC dialogue
## (quest offers, turn-ins and progress), the quest journal (U) with a factions tab, the quest tracker,
## the minimap, and the map (M: this zone and the world). Pure presentation: choices go out as signals
## and the world sends them to the server.
extends Control

signal travel_chosen(npc_id: int, dest: String)
signal dialog_chosen(npc_id: int, key: String)
signal quest_abandoned(quest_id: String)
signal quest_shared(quest_id: String)
signal deeds_wanted  # Phase 63: the deeds page is looked at
signal title_chosen(title_id: String)  # Phase 61: "" = none
signal tracking_changed  # Phase 78: so that the light on the ground goes and comes with it

## QuestGoal.kind (protocol/messages.json).
const GOAL_PERSON: int = 1
const GOAL_HUNT: int = 2
const GOAL_WAY_OUT: int = 3
const GOAL_BODY: int = 4  # Phase 78: where we fell

const GuideCard := preload("res://scripts/ui/guide_card.gd")
const DeedMark := preload("res://scripts/world/deed_mark.gd")
const UIArt := preload("res://scripts/ui/ui_art.gd")
const WorldMap := preload("res://scripts/ui/world_map.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const REGARDS: Array[String] = ["Ally", "Warmly", "Kindly", "Amiably", "Indifferent", "Apprehensive", "Dubious", "Threatening", "Scowls"]
const DIALOG_AT: Vector2 = Vector2(40.0, -200.0)  # the dialogue window's place: from the left, and from the middle
const HOTBAR_HEIGHT: float = 115.0  # what the hotbar, the experience bar and the key hints take up at the bottom
const MINIMAP_SIZE: float = 180.0
const MINIMAP_RANGE: float = 90.0  # metres from centre to edge

var travel_npc: int = 0
var travel_options: Array = []
var dialog_npc: int = 0
var dialog: Dictionary = {}
var journal: Array = []
var completed_quests: int = 0
## Phase 60: where the quests take us (QuestGuide.goals), the quests whose goals we hid, and whether we are in a group
## (a Callable returning bool, set by the world): then a quest can be shared.
var goals: Array = []
var hidden_quests: Dictionary = {}  # (the world hands us the session's own, which outlives a zone)
var grouped: Callable
## Phase 78: what would suit one with nothing to do (QuestGuide.next), and the card of the first steps, while we have them.
var next_quests: Array = []
var _settings: Node  # (the autoload, not by its name: the tests load this script before there is one)
var guide_card: PanelContainer = null
var where_source: Callable  # our place, a Vector3
var _shares: Array = []  # the journal's Share buttons: [Button, whether its quest is an epic one]
var _far: Dictionary = {}  # quest id -> the name of the zone its step is in, when not here
var factions: Array = []
## Set by the world: a Callable returning {"pos": Vector3, "yaw": float, "dots": [[Vector3, Color], ...],
## "lines": [Dictionary], "bounds": Rect2, "zone": String, "zone_id": String, "props": Array}. Phase 60: and "signs"
## ([[Vector3, String, Color], ...], over people with quests) and "goals" ([{"x", "z", "radius", "kind", "quest"}, ...]).
var map_source: Callable

var _travel_win: PanelContainer
var _travel_title: Label
var _travel_text: Label
var _travel_list: VBoxContainer
var _dialog_win: PanelContainer
var _dialog_title: Label
var _dialog_text: Label
var _dialog_list: VBoxContainer
var _journal_win: PanelContainer
var _journal_list: VBoxContainer
var _faction_list: VBoxContainer
var _journal_tabs: TabContainer
var _title_list: VBoxContainer  # Phase 61
var _deed_list: VBoxContainer  # Phase 63
var _tracker: VBoxContainer
var _minimap: Control  # the minimap in its bezel (or the bare view, its art missing)
var _minimap_view: MapView
var _map_win: PanelContainer
var _map_view: Control
var _world_list: VBoxContainer
var _world: Dictionary = {}
var _world_zone: String = ""  # the zone we are in
## Phase 12: the drawn world map and the line describing the zone picked on it.
var world_map: Control
var _world_details: Label
## Phase 59: what the player wears, for comparing rewards with it: a Callable returning slot index -> item (item_ui.gd).
var worn_source: Callable
## Phase 59: the chat window's rectangle on the screen (a Callable returning Rect2, set by the world): talk keeps clear of it.
var chat_rect: Callable
## The player's level, for colouring the map's level bands (set by world.gd).
var level_source: Callable


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string("res://data/world.json")) if FileAccess.file_exists("res://data/world.json") else null
	if parsed is Dictionary:
		_world = parsed
	_settings = get_node(^"/root/Settings")
	_settings.connect("changed", _on_settings)  # Phase 78: a key set anew, or suggestions switched
	# (The windows last: an open one lies over the tracker and the minimap, not under them.)
	_build_tracker()
	resized.connect(func() -> void: _fit_tracker.call_deferred())
	_build_minimap()
	_build_travel_window()
	_build_dialog_window()
	_build_journal_window()
	_build_map_window()


## Anchors `c` to a corner or the centre and offsets its top-left corner from that anchor by (x, y);
## the control grows right and down to its minimum size.
static func place(c: Control, preset: Control.LayoutPreset, x: float, y: float) -> void:
	c.set_anchors_preset(preset)
	c.offset_left = x
	c.offset_top = y
	c.offset_right = x
	c.offset_bottom = y
	c.grow_horizontal = Control.GROW_DIRECTION_END
	c.grow_vertical = Control.GROW_DIRECTION_END


## True if every open window, the minimap and the tracker lie inside the viewport.
func windows_on_screen() -> bool:
	return offscreen().is_empty()


## The open windows (and minimap, tracker) that stick out of the viewport, with their rectangles.
func offscreen() -> PackedStringArray:
	var out: PackedStringArray = PackedStringArray()
	# The HUD fills the screen; measure against it (the viewport itself, when there is no parent control).
	var view: Rect2 = get_global_rect().grow(1.0) if get_parent() is Control else get_viewport_rect().grow(1.0)
	for c: Control in [_travel_win, _dialog_win, _journal_win, _map_win, _minimap, _tracker]:
		if c.is_visible_in_tree() and not view.encloses(c.get_global_rect()):
			out.append("%s %s in %s" % [c.name, str(c.get_global_rect()), str(view)])
	return out


static func coin_text(copper: int) -> String:
	if copper <= 0:
		return "free"
	var parts: PackedStringArray = PackedStringArray()
	var units: Array = [[1000, "p"], [100, "g"], [10, "s"], [1, "c"]]
	var left: int = copper
	for u: Array in units:
		var n: int = left / int(u[0])
		left -= n * int(u[0])
		if n > 0:
			parts.append("%d%s" % [n, str(u[1])])
	return " ".join(parts)


func _window(title_text: String, width: float) -> Array:
	var win: PanelContainer = PanelContainer.new()
	win.visible = false
	win.mouse_filter = Control.MOUSE_FILTER_STOP
	win.custom_minimum_size = Vector2(width, 0.0)
	add_child(win)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 6)
	win.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	var title: Label = Label.new()
	title.text = title_text
	UIArt.style_heading(title, 18)
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	head.add_child(title)
	var close: Button = Button.new()
	close.text = "x"
	close.pressed.connect(func() -> void: win.visible = false)
	head.add_child(close)
	return [win, box, title]


# ------------------------------------------------------------------------------ travel

func _build_travel_window() -> void:
	var w: Array = _window("", 360.0)
	_travel_win = w[0]
	_travel_win.name = "TravelWindow"
	place(_travel_win, Control.PRESET_CENTER, -180.0, -160.0)
	var box: VBoxContainer = w[1]
	_travel_title = w[2]
	_travel_text = Label.new()
	_travel_text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_travel_text.custom_minimum_size = Vector2(340.0, 0.0)
	box.add_child(_travel_text)
	_travel_list = VBoxContainer.new()
	box.add_child(_travel_list)


## A TravelOptions message: the NPC's name, greeting and destinations.
func show_travel(msg: Dictionary) -> void:
	travel_npc = int(msg["npc_id"])
	travel_options = msg["options"] as Array
	_travel_title.text = str(msg["title"])
	_travel_text.text = str(msg["text"])
	for c: Node in _travel_list.get_children():
		c.queue_free()
	for o: Variant in travel_options:
		var od: Dictionary = o as Dictionary
		var b: Button = Button.new()
		var label: String = str(od["name"])
		if str(od["id"]) != "bind":
			label += "  (%s%s)" % [coin_text(int(od["fee"])), ", sails in %ds" % (int(od["delay_ms"]) / 1000) if int(od["delay_ms"]) > 0 else ""]
		b.text = label
		var dest: String = str(od["id"])
		b.pressed.connect(func() -> void:
			travel_chosen.emit(travel_npc, dest)
			close_travel())
		_travel_list.add_child(b)
	_travel_win.visible = true


func close_travel() -> void:
	_travel_win.visible = false


func travel_visible() -> bool:
	return _travel_win.visible


# ------------------------------------------------------------------------------ dialogue

func _build_dialog_window() -> void:
	var w: Array = _window("", 420.0)
	_dialog_win = w[0]
	_dialog_win.name = "DialogWindow"
	place(_dialog_win, Control.PRESET_CENTER_LEFT, DIALOG_AT.x, DIALOG_AT.y)
	_dialog_win.resized.connect(_fit_dialog)
	var box: VBoxContainer = w[1]
	_dialog_title = w[2]
	_dialog_text = Label.new()
	_dialog_text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_dialog_text.custom_minimum_size = Vector2(400.0, 0.0)
	box.add_child(_dialog_text)
	box.add_child(HSeparator.new())
	_dialog_list = VBoxContainer.new()
	box.add_child(_dialog_list)


## An NpcDialog message: what the NPC says, and the options (quest offers, turn-ins, replies).
func show_dialog(msg: Dictionary) -> void:
	dialog = msg
	dialog_npc = int(msg["npc_id"])
	_dialog_title.text = str(msg["name"])
	_dialog_text.text = str(msg["text"])
	for c: Node in _dialog_list.get_children():
		c.queue_free()
	for o: Variant in msg["options"]:
		var od: Dictionary = o as Dictionary
		var b: Button = Button.new()
		b.text = str(od["label"])
		b.alignment = HORIZONTAL_ALIGNMENT_LEFT
		var key: String = str(od["key"])
		_dress_option(b, key)
		b.pressed.connect(func() -> void: choose(key))
		_dialog_list.add_child(b)
	if (msg["options"] as Array).is_empty():
		var bye: Button = Button.new()
		bye.text = "Farewell."
		bye.pressed.connect(close_dialog)
		_dialog_list.add_child(bye)
	_dialog_win.visible = true
	_fit_dialog()


## Phase 59: a long list of options must not reach behind the chat window (which is drawn over it), nor down to the hotbar:
## such a window moves to the chat's right, and up as far as it needs.
func _fit_dialog() -> void:
	var tall: Vector2 = _dialog_win.get_combined_minimum_size()
	var at: Vector2 = Vector2(DIALOG_AT.x, size.y * 0.5 + DIALOG_AT.y)
	var chat: Rect2 = chat_rect.call() as Rect2 if chat_rect.is_valid() else Rect2()
	if chat.has_area() and Rect2(at, tall).intersects(chat):
		at.x = chat.end.x + 10.0
	at.y = maxf(8.0, minf(at.y, size.y - HOTBAR_HEIGHT - tall.y))
	place(_dialog_win, Control.PRESET_CENTER_LEFT, at.x, at.y - size.y * 0.5)


## Phase 59: the item a reward option ("choose:QUEST:ITEM") would give, or "".
static func reward_of(key: String) -> String:
	var parts: PackedStringArray = key.split(":")
	return parts[2] if parts.size() == 3 and parts[0] == "choose" else ""


## Phase 59: a reward reads as the item it is (its rarity's colour, what it is, and its tooltip against what is worn); a
## bounty in gold, one done for today greyed.
func _dress_option(b: Button, key: String) -> void:
	var item: String = reward_of(key)
	var tint: Color = Color.WHITE
	if item != "" and not ItemDb.item(item).is_empty():
		var it: Dictionary = ItemDb.item(item)
		b.text = "%s  (%s)" % [b.text, _reward_kind(it)]
		b.set_meta("reward", item)
		b.tooltip_text = _reward_tooltip(item)
		tint = ItemDb.rarity_color(item)
	elif b.text.begins_with("[Done today]") or b.text.begins_with("[Done this week]"):
		tint = Color(0.6, 0.6, 0.58)
	elif b.text.begins_with("Bounty:"):
		tint = Color(1.0, 0.85, 0.4)
	elif b.text.begins_with("Contract:"):  # Phase 61
		tint = Color(1.0, 0.66, 0.38)
	else:
		return
	for state: String in ["font_color", "font_hover_color", "font_focus_color"]:
		b.add_theme_color_override(state, tint)


func _reward_tooltip(item: String) -> String:
	var worn: Dictionary = worn_source.call() as Dictionary if worn_source.is_valid() else {}
	return ItemDb.tooltip(item, 1, ItemDb.comparison_item(ItemDb.item(item), worn))


## What is worn has changed: the rewards on show compare with it anew.
func refresh_rewards() -> void:
	for c: Node in _dialog_list.get_children():
		if c.has_meta("reward"):
			(c as Button).tooltip_text = _reward_tooltip(str(c.get_meta("reward")))


static func _reward_kind(it: Dictionary) -> String:
	var slots: Array = it.get("slots", []) as Array
	var what: String = str(slots[0]) if not slots.is_empty() else str(it.get("kind", ""))
	return ("%s %s" % [str(it.get("armor", "")), what]).strip_edges()


func choose(key: String) -> void:
	dialog_chosen.emit(dialog_npc, key)


func dialog_options() -> Array:
	return dialog.get("options", []) as Array


func close_dialog() -> void:
	_dialog_win.visible = false


func dialog_visible() -> bool:
	return _dialog_win.visible


# ------------------------------------------------------------------------------ journal, factions, tracker

func _build_journal_window() -> void:
	var w: Array = _window("Journal", 440.0)
	_journal_win = w[0]
	_journal_win.name = "JournalWindow"
	place(_journal_win, Control.PRESET_CENTER_RIGHT, -480.0, -220.0)
	var box: VBoxContainer = w[1]
	_journal_tabs = TabContainer.new()
	_journal_tabs.custom_minimum_size = Vector2(420.0, 360.0)
	box.add_child(_journal_tabs)
	var qs: ScrollContainer = ScrollContainer.new()
	qs.name = "Quests"
	_journal_tabs.add_child(qs)
	_journal_list = VBoxContainer.new()
	_journal_list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	qs.add_child(_journal_list)
	var fs: ScrollContainer = ScrollContainer.new()
	fs.name = "Factions"
	_journal_tabs.add_child(fs)
	_faction_list = VBoxContainer.new()
	_faction_list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	fs.add_child(_faction_list)
	var ts: ScrollContainer = ScrollContainer.new()  # Phase 61
	ts.name = "Titles"
	ts.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	_journal_tabs.add_child(ts)
	_title_list = VBoxContainer.new()
	_title_list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	ts.add_child(_title_list)
	var ds: ScrollContainer = ScrollContainer.new()  # Phase 63
	ds.name = "Deeds"
	ds.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	_journal_tabs.add_child(ds)
	_deed_list = VBoxContainer.new()
	_deed_list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	ds.add_child(_deed_list)
	ds.visibility_changed.connect(func() -> void:
		if ds.is_visible_in_tree():
			deeds_wanted.emit())


func _build_tracker() -> void:
	_tracker = VBoxContainer.new()
	_tracker.name = "QuestTracker"
	_tracker.mouse_filter = Control.MOUSE_FILTER_IGNORE
	place(_tracker, Control.PRESET_TOP_RIGHT, -300.0, 230.0)
	_tracker.custom_minimum_size = Vector2(280.0, 0.0)
	add_child(_tracker)


## Phase 65: how low the tracker begins (a world event is told above it).
func set_tracker_top(top: float) -> void:
	place(_tracker, Control.PRESET_TOP_RIGHT, -300.0, maxf(230.0, top))
	_fit_tracker.call_deferred()


## Phase 65: the quests there is no room for above the hotbar are left out (with an event over them, or long steps).
func _fit_tracker() -> void:
	var y: float = _tracker.offset_top
	var room: float = size.y - HOTBAR_HEIGHT
	var full: bool = false
	for c: Node in _tracker.get_children():
		if c.is_queued_for_deletion():
			continue
		var l: Control = c as Control
		var tall: float = l.get_combined_minimum_size().y + 4.0
		full = full or (y + tall > room and size.y > 0.0)
		l.visible = not full
		y += tall


static func quest_line(q: Dictionary) -> String:
	var progress: String = ""
	if int(q["need"]) > 0 and not bool(q["ready"]):
		progress = " (%d/%d)" % [int(q["have"]), int(q["need"])]
	return str(q["text"]) + progress


## A QuestJournal message: the active quests, newest last.
func set_journal(msg: Dictionary) -> void:
	journal = msg["quests"] as Array
	completed_quests = int(msg["completed"])
	_shares.clear()
	for c: Node in _journal_list.get_children():
		c.queue_free()
	var head: Label = Label.new()
	head.text = "%d active, %d completed" % [journal.size(), completed_quests]
	_journal_list.add_child(head)
	for q: Variant in journal:
		var qd: Dictionary = q as Dictionary
		var row: VBoxContainer = VBoxContainer.new()
		var title: Label = Label.new()
		title.text = "%s%s  (level %d%s)" % ["[Epic] " if bool(qd["epic"]) else "", str(qd["name"]), int(qd["level"]),
			", " + str(qd["zone"]) if str(qd["zone"]) != "" else ""]
		title.add_theme_color_override("font_color", Color(1.0, 0.85, 0.4) if bool(qd["ready"]) else Color(0.9, 0.9, 0.85))
		row.add_child(title)
		var step: Label = Label.new()
		step.text = "  Step %d of %d: %s" % [mini(int(qd["step"]) + 1, int(qd["steps"])), int(qd["steps"]), quest_line(qd)]
		step.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		row.add_child(step)
		if int(qd.get("group", 1)) > 1:  # Phase 61
			var company: Label = Label.new()
			company.name = "Company"
			company.text = "  Kills count with %d or more of your group at them." % int(qd["group"])
			company.add_theme_color_override("font_color", Color(1.0, 0.66, 0.38))
			row.add_child(company)
		if str(qd["turn_in"]) != "":
			var who: Label = Label.new()
			who.text = "  See: " + str(qd["turn_in"])
			row.add_child(who)
		var ab: Button = Button.new()
		ab.text = "Abandon"
		var qid: String = str(qd["id"])
		ab.pressed.connect(func() -> void: quest_abandoned.emit(qid))
		var buttons: HBoxContainer = HBoxContainer.new()
		buttons.add_child(ab)
		var share: Button = Button.new()  # Phase 60
		share.name = "Share"
		share.text = "Share"
		share.tooltip_text = "Offer it to your group mates here"
		_shares.append([share, bool(qd["epic"])])
		share.pressed.connect(func() -> void: quest_shared.emit(qid))
		buttons.add_child(share)
		var track: CheckBox = CheckBox.new()
		track.name = "Track"
		track.text = "Show on the maps"
		track.button_pressed = not hidden_quests.has(qid)
		track.toggled.connect(func(on: bool) -> void: track_quest(qid, on))
		buttons.add_child(track)
		row.add_child(buttons)
		_journal_list.add_child(row)
	refresh_sharing()
	_refresh_tracker()
	_refresh_world_goals()


## Phase 60: shows (or hides) a quest's goals on the maps and its lines beside them.
func track_quest(quest_id: String, on: bool) -> void:
	if on:
		hidden_quests.erase(quest_id)
	else:
		hidden_quests[quest_id] = true
	_refresh_tracker()
	_refresh_world_goals()
	tracking_changed.emit()


## We joined or left a group: quests can be shared, or no longer.
func refresh_sharing() -> void:
	var on: bool = grouped.is_valid() and bool(grouped.call())
	for s: Array in _shares:
		(s[0] as Button).disabled = bool(s[1]) or not on


## A QuestGuide message's goals. (They come again whenever someone they point at has walked on; the lines beside the
## maps change only when a step leads to another zone.)
func set_goals(list: Array, next: Array = []) -> void:
	goals = list
	if next != next_quests:
		next_quests = next
		_refresh_tracker()
	var far: Dictionary = {}
	for g: Variant in goals:
		if int((g as Dictionary)["kind"]) == GOAL_WAY_OUT:
			far[str((g as Dictionary)["quest_id"])] = str((g as Dictionary)["label"])
	if far != _far:
		_far = far
		_refresh_tracker()
	_point_card()
	_refresh_world_goals()


func quest_name(quest_id: String) -> String:
	for q: Variant in journal:
		if str((q as Dictionary)["id"]) == quest_id:
			return str((q as Dictionary)["name"])
	return ""


## The goals the maps show: those of quests we have and did not hide, each with its quest's name.
func shown_goals() -> Array:
	var out: Array = []
	for g: Variant in goals:
		var gd: Dictionary = g
		var title: String = quest_name(str(gd["quest_id"]))
		if title != "" and not hidden_quests.has(str(gd["quest_id"])):
			var with_name: Dictionary = gd.duplicate()
			with_name["quest"] = title
			out.append(with_name)
		elif int(gd["kind"]) == GOAL_BODY:
			var body: Dictionary = gd.duplicate()
			body["quest"] = str(gd["label"])
			out.append(body)
	for n: Variant in suggested():
		var nd: Dictionary = n
		out.append({"quest_id": str(nd["quest_id"]), "kind": GOAL_PERSON, "x": nd["x"], "z": nd["z"], "radius": 0.0, "npc_id": nd["npc_id"], "zone": nd["zone"],
			"label": str(nd["who"]), "quest": str(nd["name"])})
	return out


## Phase 78: what the tracker says to do next: nothing with a quest in hand, or for one who would rather not be told.
func suggested() -> Array:
	return next_quests if bool(_settings.get("suggestions")) else []


## Where the first steps lead now (a QuestGoal), {} without them.
func guided_goal() -> Dictionary:
	return guide_card.get("goal") as Dictionary if guide_card != null else {}


func _point_card() -> void:
	if guide_card != null:
		guide_card.call("set_goals", goals.filter(func(g: Dictionary) -> bool: return str(g["quest_id"]) == str(guide_card.get("quest_id"))))


## The card at the head of the tracker, while we are on our first steps (and have not hidden them).
func _show_card() -> void:
	var first: Dictionary = _for_card()
	if first.is_empty():
		if guide_card != null:
			_tracker.remove_child(guide_card)
			guide_card.queue_free()
			guide_card = null
		return
	if guide_card == null:
		guide_card = GuideCard.new()
		guide_card.set("where", where_source)
		guide_card.connect("skipped", func(id: String) -> void: quest_abandoned.emit(id))
		guide_card.minimum_size_changed.connect(func() -> void: _fit_tracker.call_deferred())
		_tracker.add_child(guide_card)
		_tracker.move_child(guide_card, 0)
	guide_card.call("show_quest", first, quest_line(first), _settings.get("binds"))
	_point_card()


## The quest the card is for: the first steps, or else the one last taken on of those that say how their step is done (the
## lessons, Phase 79). It keeps the card to the end, unless another comes after it.
func _for_card() -> Dictionary:
	var lesson: Dictionary = {}
	for q: Variant in journal:
		var qd: Dictionary = q
		if hidden_quests.has(str(qd["id"])):
			continue
		if bool(qd.get("first_steps", false)):
			return qd
		var held: bool = guide_card != null and str(guide_card.get("quest_id")) == str(qd["id"])
		if held or str(qd.get("how", "")) != "":
			lesson = qd
	return lesson


## Phase 65: the world events that are on, for the world map (zone id -> what is on there).
func set_events(by_zone: Dictionary) -> void:
	if by_zone == world_map.get("events"):
		return
	world_map.call("set_events", by_zone)
	if str(world_map.get("selected")) != "":
		_world_details.text = str(world_map.call("details", str(world_map.get("selected"))))


func _on_settings() -> void:
	_refresh_tracker()
	_refresh_world_goals()


func _refresh_world_goals() -> void:
	var by_zone: Dictionary = {}
	for g: Variant in shown_goals():
		var zone: String = str((g as Dictionary)["zone"])
		var names: PackedStringArray = by_zone.get(zone, PackedStringArray())
		if not names.has(str((g as Dictionary)["quest"])):
			names.append(str((g as Dictionary)["quest"]))
		by_zone[zone] = names
	if by_zone == world_map.get("goals"):
		return
	world_map.call("set_goals", by_zone)
	if str(world_map.get("selected")) != "":
		_world_details.text = str(world_map.call("details", str(world_map.get("selected"))))


func _refresh_tracker() -> void:
	for c: Node in _tracker.get_children():
		if c != guide_card:
			c.queue_free()
	_show_card()
	var shown: int = 0
	for q: Variant in journal:
		if shown >= 5:
			break
		var qd: Dictionary = q as Dictionary
		if hidden_quests.has(str(qd["id"])) or (guide_card != null and str(guide_card.get("quest_id")) == str(qd["id"])):
			continue
		var l: Label = _tracker_label()
		l.text = "%s\n  %s" % [str(qd["name"]), quest_line(qd)]
		var far: String = str(_far.get(str(qd["id"]), ""))
		if far != "":
			l.text += "\n  (in %s)" % far
		if bool(qd["ready"]):
			l.add_theme_color_override("font_color", Color(1.0, 0.85, 0.4))
		shown += 1
	for n: Variant in suggested():
		var nd: Dictionary = n
		var l: Label = _tracker_label()
		l.name = "Next"
		l.text = next_text(nd, str(_world_zone))
		l.add_theme_color_override("font_color", Color(0.78, 0.86, 1.0))
	_fit_tracker.call_deferred()


## Phase 78: "What next? Vermin in the Glade (level 2)", and who has it, and where when it is not here.
static func next_text(n: Dictionary, here: String) -> String:
	var at: String = "" if str(n["zone"]) == here else " in " + str(n["zone_name"])
	return "What next?\n  %s (level %d)\n  Talk to %s%s" % [str(n["name"]), int(n["level"]), str(n["who"]), at]


func _tracker_label() -> Label:
	var l: Label = Label.new()
	l.mouse_filter = Control.MOUSE_FILTER_IGNORE
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART  # (Phase 59: a long step ran off the screen)
	l.custom_minimum_size = Vector2(280.0, 0.0)
	l.add_theme_font_size_override("font_size", 13)
	l.add_theme_color_override("font_color", Color(0.92, 0.92, 0.88))
	l.add_theme_color_override("font_outline_color", Color(0, 0, 0))
	l.add_theme_constant_override("outline_size", 3)
	_tracker.add_child(l)
	return l


## A FactionStandings message.
func set_factions(list: Array) -> void:
	factions = list
	for c: Node in _faction_list.get_children():
		c.queue_free()
	if list.is_empty():
		var none: Label = Label.new()
		none.text = "No faction has taken notice of you yet."
		_faction_list.add_child(none)
	for f: Variant in list:
		var fd: Dictionary = f as Dictionary
		var l: Label = Label.new()
		var tier: int = int(fd["regard"])
		l.text = "%s: %s (%d)" % [str(fd["name"]), REGARDS[clampi(tier, 0, REGARDS.size() - 1)], int(fd["standing"])]
		l.add_theme_color_override("font_color", Color(0.6, 1.0, 0.6) if tier <= 3 else (Color(1.0, 0.5, 0.45) if tier >= 6 else Color(0.9, 0.9, 0.85)))
		_faction_list.add_child(l)


## Phase 61: a TitleList message: those we have earned first, each to be chosen, then the rest and how to come by them.
func set_titles(msg: Dictionary) -> void:
	for c: Node in _title_list.get_children():
		_title_list.remove_child(c)
		c.queue_free()
	var chosen: String = str(msg["chosen"])
	var all: Array = msg["titles"] as Array
	var earned: Array = all.filter(func(t: Dictionary) -> bool: return bool(t["earned"]))
	var head: Label = Label.new()
	head.text = "%d of %d earned" % [earned.size(), all.size()]
	_title_list.add_child(head)
	if not earned.is_empty():
		_title_list.add_child(_title_button("", "No title", "", chosen == ""))
	for t: Dictionary in earned:
		_title_list.add_child(_title_button(str(t["id"]), str(t["text"]), str(t["how"]), chosen == str(t["id"])))
	for t: Dictionary in all:
		if bool(t["earned"]):
			continue
		var l: Label = Label.new()
		l.text = "%s: %s" % [str(t["text"]), str(t["how"])]
		l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		l.add_theme_color_override("font_color", Color(0.62, 0.6, 0.56))
		_title_list.add_child(l)


## Phase 63: a DeedList message: under each heading what is done, then what is nearest to it, with a bar for the rest.
func set_deeds(msg: Dictionary) -> void:
	for c: Node in _deed_list.get_children():
		_deed_list.remove_child(c)
		c.queue_free()
	var all: Array = msg["deeds"] as Array
	var done: Array = all.filter(func(d: Dictionary) -> bool: return deed_share(d) >= 1.0)
	var points: Callable = func(sum: int, d: Dictionary) -> int: return sum + int(d["points"])
	var head: Label = Label.new()
	head.name = "Total"
	head.text = "%d of %d deeds, %d of %d points" % [done.size(), all.size(), int(done.reduce(points, 0)), int(all.reduce(points, 0))]
	_deed_list.add_child(head)
	_mark_row(msg.get("marks", []) as Array, int(done.reduce(points, 0)))
	var groups: Array = []
	for d: Dictionary in all:
		if not groups.has(str(d["group"])):
			groups.append(str(d["group"]))
	for g: String in groups:
		var title: Label = Label.new()
		title.text = g
		UIArt.style_heading(title, 15)
		_deed_list.add_child(title)
		var here: Array = all.filter(func(d: Dictionary) -> bool: return str(d["group"]) == g)
		for d: Dictionary in here.filter(func(x: Dictionary) -> bool: return deed_share(x) >= 1.0) + here.filter(func(x: Dictionary) -> bool: return deed_share(x) < 1.0):
			_deed_list.add_child(_deed_row(d))


## Phase 69: the mark our points have earned, and how many the next one wants.
func _mark_row(marks: Array, points: int) -> void:
	if marks.is_empty():
		return
	var have: int = marks.filter(func(m: Dictionary) -> bool: return points >= int(m["points"])).size()
	var row: HBoxContainer = HBoxContainer.new()
	row.name = "Marks"
	for i: int in marks.size():
		var pic: TextureRect = TextureRect.new()
		pic.texture = DeedMark.texture(i + 1)
		pic.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		pic.custom_minimum_size = Vector2(28.0, 28.0)
		pic.modulate = Color.WHITE if i < have else Color(0.25, 0.25, 0.25, 0.7)
		pic.tooltip_text = "%s: %d points" % [str((marks[i] as Dictionary)["name"]), int((marks[i] as Dictionary)["points"])]
		row.add_child(pic)
	_deed_list.add_child(row)
	var l: Label = Label.new()
	l.name = "Mark"
	l.text = mark_text(marks, points)
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	l.add_theme_font_size_override("font_size", 12)
	l.add_theme_color_override("font_color", Color(0.72, 0.7, 0.64))
	_deed_list.add_child(l)


static func mark_text(marks: Array, points: int) -> String:
	var now: String = ""
	for m: Dictionary in marks:
		if points < int(m["points"]):
			return ("Over your name: the %s. " % now if now != "" else "") + "%d more points for the %s, for all to see over your name." % [int(m["points"]) - points, str(m["name"])]
		now = str(m["name"])
	return "Over your name: the %s. There is none higher." % now


static func deed_share(d: Dictionary) -> float:
	return float(int(d["have"])) / float(maxi(1, int(d["want"])))


func _deed_row(d: Dictionary) -> Control:
	var is_done: bool = deed_share(d) >= 1.0
	var row: VBoxContainer = VBoxContainer.new()
	row.name = "Deed_" + str(d["id"])
	row.add_theme_constant_override("separation", 0)
	var l: Label = Label.new()
	l.name = "Name"
	l.text = "%s  (%d)" % [str(d["name"]), int(d["points"])]
	l.add_theme_color_override("font_color", Color(1.0, 0.85, 0.4) if is_done else Color(0.9, 0.9, 0.85))
	row.add_child(l)
	var how: Label = Label.new()
	how.name = "How"
	how.text = str(d["text"]) if is_done or int(d["want"]) <= 1 else "%s  %d of %d" % [str(d["text"]), int(d["have"]), int(d["want"])]
	how.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	how.add_theme_font_size_override("font_size", 12)
	how.add_theme_color_override("font_color", Color(0.72, 0.7, 0.64))
	row.add_child(how)
	if not is_done and int(d["want"]) > 1:
		var b: ProgressBar = ProgressBar.new()
		b.name = "Bar"
		b.custom_minimum_size = Vector2(0.0, 5.0)
		b.show_percentage = false
		b.max_value = 1.0
		b.step = 0.001
		b.value = deed_share(d)
		UIArt.style_bar(b, Color(0.75, 0.6, 0.25))
		row.add_child(b)
	return row


func _title_button(id: String, text: String, how: String, on: bool) -> Button:
	var b: Button = Button.new()
	b.name = "Title_" + (id if id != "" else "none")
	b.toggle_mode = true
	b.set_pressed_no_signal(on)
	b.text = text + ("  (yours now)" if on else "")
	b.tooltip_text = how
	b.pressed.connect(func() -> void:
		b.set_pressed_no_signal(on)  # (it is ours when the server says so)
		title_chosen.emit(id))
	return b


func toggle_journal() -> void:
	_journal_win.visible = not _journal_win.visible


func journal_visible() -> bool:
	return _journal_win.visible


# ------------------------------------------------------------------------------ minimap and map

## Draws what map_source reports: a top-down view around the player (minimap) or of the whole zone.
class MapView extends Control:
	const GOLD: Color = Color(1.0, 0.82, 0.25)
	const EVENT_COLORS: Array[Color] = [Color(1.0, 0.3, 0.2), Color(1.0, 0.45, 0.1), Color(0.8, 0.4, 1.0), Color(1.0, 0.6, 0.35), Color(0.6, 0.25, 0.9)]  # by EventMark.what
	var source: Callable
	var whole_zone: bool = false
	var range_m: float = 90.0

	## The size to write `text` in so that all of it fits `width`, no smaller than can be read.
	static func fitting(text: String, width: float) -> int:
		var fs: int = 12
		while fs > 9 and ThemeDB.fallback_font.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x > width:
			fs -= 1
		return fs

	func _process(_d: float) -> void:
		if is_visible_in_tree():
			queue_redraw()

	func _draw() -> void:
		var s: Vector2 = size
		draw_rect(Rect2(Vector2.ZERO, s), Color(0.06, 0.07, 0.06, 0.75))
		if not source.is_valid():
			return
		var m: Dictionary = source.call()
		if m.is_empty():
			return
		var pos: Vector3 = m["pos"]
		var b: Rect2 = m["bounds"]
		var centre: Vector2 = Vector2(pos.x, pos.z)
		var scale_k: float = (s.x * 0.5) / range_m
		if whole_zone:
			centre = b.get_center()
			scale_k = minf(s.x / maxf(1.0, b.size.x), s.y / maxf(1.0, b.size.y)) * 0.95
		var to_px: Callable = func(wx: float, wz: float) -> Vector2:
			return s * 0.5 + (Vector2(wx, wz) - centre) * scale_k
		# The zone's edge.
		var tl: Vector2 = to_px.call(b.position.x, b.position.y)
		var br: Vector2 = to_px.call(b.end.x, b.end.y)
		draw_rect(Rect2(tl, br - tl), Color(0.5, 0.45, 0.35, 0.6), false, 1.0)
		for w: Variant in m.get("walls", []):
			var wb: PackedFloat32Array = w
			var p: Vector2 = to_px.call(wb[0], wb[1])
			var hs: Vector2 = Vector2(wb[2], wb[3]) * scale_k
			draw_set_transform(p, -wb[4], Vector2.ONE)
			draw_rect(Rect2(-hs, hs * 2.0), Color(0.55, 0.5, 0.45, 0.8))
			draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
		for o: Variant in m.get("circles", []):
			var ob: PackedFloat32Array = o
			draw_circle(to_px.call(ob[0], ob[1]), maxf(1.0, ob[2] * scale_k), Color(0.3, 0.42, 0.25, 0.8))
		var tiles: Dictionary = m.get("tiles", {})
		if not tiles.is_empty():
			var cell: float = float(tiles["cell"])
			var o2: Vector2 = tiles["origin"]
			var w: int = int(tiles["w"])
			var solid: PackedByteArray = tiles["solid"]
			for i: int in range(solid.size()):
				if solid[i] == 0:
					var x: float = o2.x + float(i % w) * cell
					var z: float = o2.y + float(i / w) * cell
					var a: Vector2 = to_px.call(x, z)
					draw_rect(Rect2(a, Vector2(cell, cell) * scale_k + Vector2(0.5, 0.5)), Color(0.35, 0.3, 0.26, 0.9))
		for l: Variant in m.get("lines", []):
			var ld: Dictionary = l
			var lp: Vector2 = to_px.call(float(ld["x"]), float(ld["z"]))
			var lh: Vector2 = Vector2(float(ld.get("hx", 4.0)), float(ld.get("hz", 4.0))) * scale_k
			draw_rect(Rect2(lp - lh, lh * 2.0), Color(0.4, 0.65, 1.0, 0.9))
			if whole_zone:
				draw_string(ThemeDB.fallback_font, lp + Vector2(6, -6), str(ld.get("label", "")), HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color(0.7, 0.85, 1.0))
		for d: Variant in m.get("dots", []):
			var da: Array = d
			var dp: Vector2 = to_px.call((da[0] as Vector3).x, (da[0] as Vector3).z)
			if Rect2(Vector2.ZERO, s).has_point(dp):
				draw_circle(dp, 3.0 if whole_zone else 2.5, da[1] as Color)
		_draw_goals(m.get("goals", []) as Array, to_px, scale_k, Vector2(pos.x, pos.z))
		_draw_event(m.get("event", []) as Array, to_px, Vector2(pos.x, pos.z))
		for q: Variant in m.get("signs", []):  # Phase 60: people with a quest for us, or waiting for us
			var qa: Array = q
			var qp: Vector2 = to_px.call((qa[0] as Vector3).x, (qa[0] as Vector3).z)
			if Rect2(Vector2.ZERO, s).has_point(qp):
				var fs: int = 20 if whole_zone else 16
				var at: Vector2 = qp + Vector2(-float(fs) * 0.16, -3.0)
				draw_string_outline(ThemeDB.fallback_font, at, str(qa[1]), HORIZONTAL_ALIGNMENT_LEFT, -1, fs, 5, Color.BLACK)
				draw_string(ThemeDB.fallback_font, at, str(qa[1]), HORIZONTAL_ALIGNMENT_LEFT, -1, fs, qa[2] as Color)
		# You: an arrow pointing where you face (yaw 0 faces -Z, up on the map).
		var me: Vector2 = to_px.call(pos.x, pos.z)
		var yaw: float = float(m["yaw"])
		var f: Vector2 = Vector2(-sin(yaw), -cos(yaw))
		var r: Vector2 = Vector2(f.y, -f.x)
		draw_colored_polygon(PackedVector2Array([me + f * 8.0, me - f * 4.0 + r * 5.0, me - f * 4.0 - r * 5.0]), Color(1.0, 0.9, 0.3))
		if not whole_zone:
			draw_string(ThemeDB.fallback_font, Vector2(6, 14), str(m["zone"]), HORIZONTAL_ALIGNMENT_LEFT, s.x - 12, fitting(str(m["zone"]), s.x - 12), Color(0.95, 0.9, 0.75))


	## Phase 65: a world event: raiders as red dots, whoever leads them (or a giant) as a larger one, a rift's shards as violet
	## diamonds about the rift's small ring, what the raiders make for as a larger ring; on the minimap, an arrow at its edge while none of it is in sight.
	func _draw_event(marks: Array, to_px: Callable, me: Vector2) -> void:
		var view: Rect2 = Rect2(Vector2.ZERO, size)
		var seen: bool = false
		var near: Vector2 = Vector2.INF
		var near_color: Color = EVENT_COLORS[0]
		for v: Variant in marks:
			var md: Dictionary = v
			var what: int = clampi(int(md["what"]), 0, EVENT_COLORS.size() - 1)
			var at: Vector2 = Vector2(float(md["x"]), float(md["z"]))
			var c: Color = EVENT_COLORS[what]
			var aim: bool = what != 4  # (the arrow is for what there is to do: its shards and their keeper, not the rift)
			if aim and (near == Vector2.INF or me.distance_to(at) < me.distance_to(near)):
				near = at
				near_color = c
			var p: Vector2 = to_px.call(at.x, at.y)
			if not view.grow(-3.0).has_point(p):
				continue
			seen = seen or aim
			var r: float = 7.0 if what == 1 else 4.0
			if whole_zone:
				r *= 1.25
			match what:
				2:
					var d: float = r * 1.5
					var diamond: PackedVector2Array = PackedVector2Array([p + Vector2(0, -d), p + Vector2(d * 0.7, 0), p + Vector2(0, d), p + Vector2(-d * 0.7, 0)])
					draw_colored_polygon(diamond, c)
					diamond.append(diamond[0])
					draw_polyline(diamond, Color.BLACK, 1.0, true)
				3:
					draw_arc(p, r * 1.8, 0.0, TAU, 28, Color.BLACK, 4.0, true)
					draw_arc(p, r * 1.8, 0.0, TAU, 28, c, 2.0, true)
				4:
					draw_arc(p, r, 0.0, TAU, 20, Color.BLACK, 4.0, true)
					draw_arc(p, r, 0.0, TAU, 20, c, 2.0, true)
				_:
					draw_circle(p, r + 1.0, Color.BLACK)
					draw_circle(p, r, c)
		if whole_zone or seen or near == Vector2.INF:
			return
		var dir: Vector2 = (near - me).normalized()
		var tip: Vector2 = size * 0.5 + dir * (minf(size.x, size.y) * 0.5 - 5.0)
		var across: Vector2 = Vector2(-dir.y, dir.x)
		draw_colored_polygon(PackedVector2Array([tip, tip - dir * 13.0 + across * 7.0, tip - dir * 13.0 - across * 7.0]), near_color)


	## Phase 60: hunting grounds as gold rounds, people and ways out as gold diamonds; on the minimap, a quest with
	## nothing in sight has an arrow at the edge towards the nearest of its goals. Names only on the zone's map.
	func _draw_goals(goals: Array, to_px: Callable, scale_k: float, me: Vector2) -> void:
		var in_view: Dictionary = {}  # quest id (two quests may share a name) -> something of it is on the map
		var nearest: Dictionary = {}  # quest id -> its goal nearest us
		var view: Rect2 = Rect2(Vector2.ZERO, size)
		var named: Dictionary = {}
		for g: Variant in goals:
			var gd: Dictionary = g
			var quest: String = str(gd["quest_id"])
			var at: Vector2 = Vector2(float(gd["x"]), float(gd["z"]))
			var p: Vector2 = to_px.call(at.x, at.y)
			var r: float = float(gd["radius"]) * scale_k
			if not nearest.has(quest) or me.distance_to(at) < me.distance_to(nearest[quest] as Vector2):
				nearest[quest] = at
			var seen: bool = view.grow(-4.0).has_point(p)
			if int(gd["kind"]) == GOAL_HUNT:  # any of its round in view will do
				seen = p.distance_to(p.clamp(view.position, view.end)) < r
			if not seen:
				continue
			in_view[quest] = true
			if int(gd["kind"]) == GOAL_HUNT:
				r = maxf(r, 4.0)
				draw_circle(p, r, Color(GOLD.r, GOLD.g, GOLD.b, 0.2))
				draw_arc(p, r, 0.0, TAU, 32, Color(GOLD.r, GOLD.g, GOLD.b, 0.9), 1.5, true)
			else:
				var d: float = 6.0 if whole_zone else 5.0
				var diamond: PackedVector2Array = PackedVector2Array([p + Vector2(0, -d), p + Vector2(d, 0), p + Vector2(0, d), p + Vector2(-d, 0)])
				draw_colored_polygon(diamond, GOLD)
				diamond.append(diamond[0])
				draw_polyline(diamond, Color.BLACK, 1.0, true)
			if whole_zone and not named.has(quest + str(p.round())):  # one name for each spot a quest has
				named[quest + str(p.round())] = true
				if int(gd["kind"]) != GOAL_HUNT or not named.has(quest):
					named[quest] = true
					var line: int = 0
					while named.has("%s|%d" % [str(p.round()), line]):
						line += 1
					named["%s|%d" % [str(p.round()), line]] = true
					var title: String = str(gd["quest"]) if int(gd["kind"]) != GOAL_WAY_OUT else "%s (%s)" % [str(gd["quest"]), str(gd["label"])]
					var wide: float = ThemeDB.fallback_font.get_string_size(title, HORIZONTAL_ALIGNMENT_LEFT, -1, 12).x
					var tp: Vector2 = Vector2(clampf(p.x + 9.0, 2.0, maxf(2.0, size.x - wide - 4.0)), clampf(p.y + 16.0 + 14.0 * float(line), 14.0, size.y - 4.0))
					draw_string_outline(ThemeDB.fallback_font, tp, title, HORIZONTAL_ALIGNMENT_LEFT, -1, 12, 4, Color.BLACK)
					draw_string(ThemeDB.fallback_font, tp, title, HORIZONTAL_ALIGNMENT_LEFT, -1, 12, GOLD)
		if whole_zone:
			return
		for quest: Variant in nearest:
			if in_view.has(quest):
				continue
			var dir: Vector2 = ((nearest[quest] as Vector2) - me).normalized()
			var tip: Vector2 = size * 0.5 + dir * (minf(size.x, size.y) * 0.5 - 5.0)
			var across: Vector2 = Vector2(-dir.y, dir.x)
			draw_colored_polygon(PackedVector2Array([tip, tip - dir * 10.0 + across * 5.0, tip - dir * 10.0 - across * 5.0]), GOLD)


## The minimap: the map view in a bronze bezel with north marked (Phase 27), the bezel outside the view so
## the map keeps its size. Without the art, the bare view.
func _build_minimap() -> void:
	var view: MapView = MapView.new()
	view.name = "Minimap"
	view.mouse_filter = Control.MOUSE_FILTER_IGNORE
	view.custom_minimum_size = Vector2(MINIMAP_SIZE, MINIMAP_SIZE)
	view.range_m = MINIMAP_RANGE
	view.clip_contents = true
	_minimap_view = view
	var rim: float = UIArt.minimap_rim()
	if rim <= 0.0:
		place(view, Control.PRESET_TOP_RIGHT, -MINIMAP_SIZE - 12.0, 40.0)
		_minimap = view
		add_child(view)
		return
	var holder: Control = Control.new()
	holder.name = "MinimapFrame"
	holder.mouse_filter = Control.MOUSE_FILTER_IGNORE
	holder.custom_minimum_size = Vector2.ONE * (MINIMAP_SIZE + rim * 2.0)
	place(holder, Control.PRESET_TOP_RIGHT, -MINIMAP_SIZE - 12.0 - rim, 40.0 - rim)
	holder.size = holder.custom_minimum_size
	view.position = Vector2(rim, rim)
	view.size = Vector2(MINIMAP_SIZE, MINIMAP_SIZE)
	holder.add_child(view)
	var bezel: TextureRect = TextureRect.new()
	bezel.name = "Bezel"
	bezel.texture = UIArt.texture("minimap_frame")
	bezel.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	bezel.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	bezel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	bezel.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	holder.add_child(bezel)
	_minimap = holder
	add_child(holder)


func _build_map_window() -> void:
	var w: Array = _window("Map", 760.0)
	_map_win = w[0]
	_map_win.name = "MapWindow"
	place(_map_win, Control.PRESET_CENTER, -380.0, -290.0)
	var box: VBoxContainer = w[1]
	var tabs: TabContainer = TabContainer.new()
	tabs.custom_minimum_size = Vector2(740.0, 500.0)
	box.add_child(tabs)
	var view: MapView = MapView.new()
	view.name = "Zone"
	view.whole_zone = true
	view.clip_contents = true
	_map_view = view
	tabs.add_child(view)
	var wbox: VBoxContainer = VBoxContainer.new()
	wbox.name = "World"
	tabs.add_child(wbox)
	world_map = WorldMap.new()
	world_map.name = "WorldMap"
	world_map.size_flags_vertical = Control.SIZE_EXPAND_FILL
	world_map.custom_minimum_size = Vector2(0.0, 340.0)
	world_map.mouse_filter = Control.MOUSE_FILTER_STOP
	world_map.call("set_world", _world)
	wbox.add_child(world_map)
	_world_details = Label.new()
	_world_details.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_world_details.custom_minimum_size = Vector2(0.0, 96.0)
	_world_details.text = "Click a place on the map."
	wbox.add_child(_world_details)
	world_map.connect("picked", func(id: String) -> void: _world_details.text = str(world_map.call("details", id)))
	var ws: ScrollContainer = ScrollContainer.new()
	ws.name = "Zones"
	tabs.add_child(ws)
	_world_list = VBoxContainer.new()
	_world_list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	ws.add_child(_world_list)


func set_map_source(src: Callable, zone_id: String) -> void:
	map_source = src
	_world_zone = zone_id
	_minimap_view.source = src
	(_map_view as MapView).source = src
	_fill_world_list(zone_id)
	refresh_world_map(zone_id)


## Where you are (and your level) on the world map; the zone you are in is described until you pick another.
func refresh_world_map(zone_id: String) -> void:
	var lvl: int = int(level_source.call()) if level_source.is_valid() else 1
	world_map.call("set_current", zone_id, lvl)
	world_map.call("select", zone_id)


## The world tab: every zone by level band with its kind and where its roads lead; yours highlighted.
func _fill_world_list(current: String) -> void:
	for c: Node in _world_list.get_children():
		c.queue_free()
	var zones: Array = _world.get("zones", []) as Array
	var names: Dictionary = {}
	for z: Variant in zones:
		names[str((z as Dictionary)["id"])] = str((z as Dictionary)["name"])
	var sorted: Array = zones.duplicate()
	sorted.sort_custom(func(a: Variant, b: Variant) -> bool:
		var la: int = int(((a as Dictionary).get("levels", {}) as Dictionary).get("min", 1))
		var lb: int = int(((b as Dictionary).get("levels", {}) as Dictionary).get("min", 1))
		return la < lb if la != lb else str((a as Dictionary)["name"]) < str((b as Dictionary)["name"]))
	for z: Variant in sorted:
		var zd: Dictionary = z as Dictionary
		if str(zd.get("kind", "")) == "test":
			continue
		var lv: Dictionary = zd.get("levels", {}) as Dictionary
		var links: PackedStringArray = PackedStringArray()
		for l: Variant in zd.get("links", []):
			links.append(str(names.get(str(l), str(l))))
		var label: Label = Label.new()
		label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		label.text = "%s%s  [%s, %d-%d]\n    to: %s" % ["> " if str(zd["id"]) == current else "", str(zd["name"]), str(zd.get("kind", "")),
			int(lv.get("min", 1)), int(lv.get("max", 60)), ", ".join(links)]
		if str(zd["id"]) == current:
			label.add_theme_color_override("font_color", Color(1.0, 0.85, 0.4))
		_world_list.add_child(label)


## Phase 60: the zone's own map, opened (for a look at where the quests are).
func open_map() -> void:
	if not _map_win.visible:
		toggle_map()


func toggle_map() -> void:
	_map_win.visible = not _map_win.visible
	refresh_level()


## The player's level changed (or the map opened): recolour the level bands and redo the details.
## Only while the map is open; opening it does this anyway.
func refresh_level() -> void:
	if not _map_win.visible or not level_source.is_valid():
		return
	world_map.call("set_current", str(world_map.get("current")), int(level_source.call()))
	_world_details.text = str(world_map.call("details", str(world_map.get("selected"))))


func map_visible() -> bool:
	return _map_win.visible


func any_window_open() -> bool:
	return _travel_win.visible or _dialog_win.visible or _journal_win.visible or _map_win.visible


func close_windows() -> void:
	_travel_win.visible = false
	_dialog_win.visible = false
	_journal_win.visible = false
	_map_win.visible = false
