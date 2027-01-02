## In-world combat HUD: player frame, target frame (con color), XP bar, 10-slot hotbar with
## cooldowns, ability window (drag to hotbar), and the death dialog. Items (inventory, paper doll,
## bank, vendors, trade, auctions, loot and rolls) live in `items` (item_ui.gd).
## The spell half (gems, cast bar, buffs, spellbook, trainer, resurrection) lives in `spells`; the
## class half (pet window, song indicator, skills window and hotbar commands) in `class_ui`.
## Pure presentation: it emits intents as signals and the world sends them to the server.
## Phase 27: the HUD's frames, bars, hotbar sockets and tray are drawn (ui_art.gd); names are in the
## display font and the target's con colour is a jewel beside its name.
extends Control

signal slot_used(index: int)
signal ability_used(ability_id: String)
signal loot_requested
signal loot_take(slot: int)
signal loot_close
signal respawn_requested
signal trainer_requested
signal scribe_requested(slot: int)
## A message for the player (shown in chat).
signal notice(text: String)

const UI := preload("res://scripts/ui/ui.gd")
const UIArt := preload("res://scripts/ui/ui_art.gd")
const HotbarSlot := preload("res://scripts/ui/hotbar_slot.gd")
const AbilityRow := preload("res://scripts/ui/ability_row.gd")
const SpellUi := preload("res://scripts/ui/spell_ui.gd")
const ClassUi := preload("res://scripts/ui/class_ui.gd")
const WorldUi := preload("res://scripts/ui/world_ui.gd")
const ItemUi := preload("res://scripts/ui/item_ui.gd")
const SocialUi := preload("res://scripts/ui/social_ui.gd")
const CompanionUi := preload("res://scripts/ui/companion_ui.gd")
const BarberUi := preload("res://scripts/ui/barber_ui.gd")
const HallUi := preload("res://scripts/ui/hall_ui.gd")
const HomeUi := preload("res://scripts/ui/home_ui.gd")
const BoardUi := preload("res://scripts/ui/board_ui.gd")
const EventUi := preload("res://scripts/ui/event_ui.gd")
const DelveUi := preload("res://scripts/ui/delve_ui.gd")
const CraftUi := preload("res://scripts/ui/craft_ui.gd")

const SLOT_COUNT: int = 10
const ATTACK_ID: String = "auto_attack"
const FIRE_ID: String = "cmd:auto_fire"  # Phase 17: the ranged auto-attack (a hotbar command)
const LOOT_ALL: int = 255
const CON_COLORS: Array[Color] = [
	Color(0.6, 0.6, 0.6), Color(0.35, 0.9, 0.35), Color(0.45, 0.65, 1.0),
	Color(1.0, 1.0, 1.0), Color(1.0, 0.9, 0.25), Color(1.0, 0.3, 0.3),
]
const CON_NAMES: Array[String] = ["grey", "green", "blue", "white", "yellow", "red"]
const DEFAULT_BAR: Array[String] = [
	"auto_attack", "rising_kick", "iron_challenge", "pommel_crack", "rallying_cry",
	"cleaving_blow", "bulwark_stance", "provoking_roar", "battle_fury", "stalwart_resolve",
]
## Casters (no abilities, a spellbook): keys 2-9 cast spell gems 1-8.
const CASTER_BAR: Array[String] = ["auto_attack", "gem:0", "gem:1", "gem:2", "gem:3", "gem:4", "gem:5", "gem:6", "gem:7", ""]
const GEM_PREFIX: String = "gem:"
const KIND_NPC: int = 3
## The hotbar tray's padding around the experience bar and slots.
const TRAY_MARGIN: float = 6.0

var my_name: String = ""
var level: int = 1
var abilities: Dictionary = {}  # id -> AbilityInfo dictionary
var ability_order: Array[String] = []
var hotbar_ids: Array[String] = []
var slots: Array = []  # HotbarSlot nodes
var auto_attack: bool = false
var auto_fire: bool = false
var dead: bool = false
var cooldown_end: Dictionary = {}    # ability id -> msec
var cooldown_total: Dictionary = {}  # ability id -> seconds
var gcd_end: int = 0
var gcd_total: float = 1.5
var loot_corpse: int = 0
var loot_items: Array = []
var inventory_coin: int = 0
var inventory_items: Array = []
var target_kind: int = -1
var spells: Control  # SpellUi
var class_ui: Control  # ClassUi
var companions: Control  # CompanionUi (Phase 62)
var barber: Control  # BarberUi (Phase 75)
var halls: Control  # HallUi (Phase 77)
var homes: Control  # HomeUi (Phase 86)
var board: Control  # BoardUi (Phase 64)
var events: Control  # EventUi (Phase 65)
var delves: Control  # DelveUi (Phase 66)
var world_ui: Control  # WorldUi (Phase 6: travel, later map, journal, dialogue)
var items: Control  # ItemUi
var social: Control  # SocialUi (Phase 7: group, guild, friends, /who, invitations)
var crafts: Control  # CraftUi (Phase 13: the crafting station window)

var _hp: ProgressBar
var _end: ProgressBar
var _mana: ProgressBar
var _name_label: Label
var _level_label: Label
var _status: Label
var _target_panel: PanelContainer
var _target_name: Label
var _target_jewel: TextureRect
var _target_hp: ProgressBar
var _target_marks: Control
var _target_stage: Label
var fight_stage: Dictionary = {}  # Phase 61: the target's, as last told ({} = it has no stages)
var _target_loot: Button
var _target_train: Button
var _hotbar_tray: PanelContainer
var _xp: ProgressBar
var _xp_label: Label
var _abilities_win: PanelContainer
var _ability_list: VBoxContainer
var _death: PanelContainer
var _death_text: Label
var _save_path: String = ""


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_build_player_frame()
	_build_target_frame()
	_build_hotbar()
	_build_ability_window()
	_build_death_dialog()
	spells = SpellUi.new()
	add_child(spells)
	spells.connect("notice", func(t: String) -> void: notice.emit(t))
	class_ui = ClassUi.new()
	add_child(class_ui)
	events = EventUi.new()  # under every window, as the quest tracker is
	add_child(events)
	world_ui = WorldUi.new()
	add_child(world_ui)
	events.connect("height_changed", Callable(world_ui, "set_tracker_top"))
	items = ItemUi.new()
	add_child(items)
	world_ui.set("worn_source", Callable(items, "worn_by_index"))  # Phase 59: rewards compare with what is worn
	items.connect("notice", func(t: String) -> void: notice.emit(t))
	items.connect("loot_take", func(i: int) -> void: loot_take.emit(i))
	items.connect("loot_close", func() -> void: loot_close.emit())
	delves = DelveUi.new()
	add_child(delves)
	delves.connect("height_changed", Callable(world_ui, "set_tracker_top"))
	barber = BarberUi.new()
	add_child(barber)
	halls = HallUi.new()
	add_child(halls)
	homes = HomeUi.new()
	homes.set("pack", Callable(items, "furniture"))
	homes.set("make_slot", func(code: int) -> Control: return items.call("_slot", "chest", code) as Control)
	add_child(homes)
	items.set("chest_open", Callable(homes, "is_chest_open"))
	items.set("may_furnish", func() -> bool: return bool((homes.get("room") as Dictionary).get("may", false)))
	companions = CompanionUi.new()
	companions.set("above_source", _left_side)
	add_child(companions)
	social = SocialUi.new()
	board = BoardUi.new()  # under the social windows: an invitation must not pop up behind it
	add_child(board)
	add_child(social)
	social.connect("board_requested", func() -> void: board.call("toggle"))
	crafts = CraftUi.new()
	add_child(crafts)


# ------------------------------------------------------------------------------ construction

func _panel(parent: Control, alpha: float = 0.55) -> PanelContainer:
	var p: PanelContainer = PanelContainer.new()
	var s: StyleBoxFlat = StyleBoxFlat.new()
	s.bg_color = Color(0.05, 0.04, 0.04, alpha)
	s.border_color = Color(0.4, 0.3, 0.22)
	s.set_border_width_all(1)
	s.set_corner_radius_all(4)
	s.set_content_margin_all(8)
	p.add_theme_stylebox_override("panel", UIArt.hud_style(s))  # Phase 27: the drawn HUD frame
	parent.add_child(p)
	return p


## Anchors (left, top, right, bottom) as fractions of the screen, then pixel offsets from them.
static func _anchor(c: Control, anchors: Vector4, offsets: Vector4) -> void:
	c.anchor_left = anchors.x
	c.anchor_top = anchors.y
	c.anchor_right = anchors.z
	c.anchor_bottom = anchors.w
	c.offset_left = offsets.x
	c.offset_top = offsets.y
	c.offset_right = offsets.z
	c.offset_bottom = offsets.w


func _bar(parent: Control, fill: Color, height: float) -> ProgressBar:
	var b: ProgressBar = ProgressBar.new()
	b.custom_minimum_size = Vector2(0, height)
	b.show_percentage = false
	UIArt.style_bar(b, fill)
	var label: Label = Label.new()
	label.name = "Text"
	label.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	label.add_theme_font_size_override("font_size", 12)
	label.add_theme_color_override("font_outline_color", Color.BLACK)
	label.add_theme_constant_override("outline_size", 4)
	b.add_child(label)
	parent.add_child(b)
	return b


func _set_bar(b: ProgressBar, value: int, max_value: int) -> void:
	b.max_value = maxf(1.0, float(max_value))
	b.value = float(value)
	(b.get_node("Text") as Label).text = "%d / %d" % [value, max_value]


func _build_player_frame() -> void:
	var p: PanelContainer = _panel(self)
	p.position = Vector2(12, 34)
	p.custom_minimum_size = Vector2(250, 0)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 4)
	p.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	_name_label = Label.new()
	_name_label.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_name_label.clip_text = true
	UIArt.style_heading(_name_label, 16)
	head.add_child(_name_label)
	_level_label = Label.new()
	_level_label.add_theme_font_size_override("font_size", 12)
	_level_label.add_theme_color_override("font_color", Color("#d9c9a8"))
	head.add_child(_level_label)
	_hp = _bar(box, Color(0.75, 0.12, 0.1), 18)
	_end = _bar(box, Color(0.85, 0.65, 0.15), 12)
	_mana = _bar(box, Color(0.2, 0.35, 0.85), 12)
	_mana.visible = false
	_status = Label.new()
	_status.add_theme_font_size_override("font_size", 12)
	_status.add_theme_color_override("font_color", Color(1.0, 0.7, 0.4))
	box.add_child(_status)


func _build_target_frame() -> void:
	_target_panel = _panel(self)
	_anchor(_target_panel, Vector4(0.5, 0.0, 0.5, 0.0), Vector4(-150, 34, 150, 34))
	_target_panel.grow_vertical = Control.GROW_DIRECTION_END
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 4)
	_target_panel.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	head.alignment = BoxContainer.ALIGNMENT_CENTER
	head.add_theme_constant_override("separation", 6)
	box.add_child(head)
	_target_jewel = UIArt.jewel(head, 16.0)  # the con colour
	_target_name = Label.new()
	UIArt.style_heading(_target_name, 16)
	head.add_child(_target_name)
	_target_hp = _bar(box, Color(0.75, 0.12, 0.1), 16)
	_target_marks = Control.new()  # Phase 61: where the stages of its fight begin
	_target_marks.name = "StageMarks"
	_target_marks.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_target_marks.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_target_marks.draw.connect(_draw_stage_marks)
	_target_hp.add_child(_target_marks)
	_target_stage = Label.new()
	_target_stage.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_target_stage.add_theme_font_size_override("font_size", 12)
	_target_stage.add_theme_color_override("font_color", Color("#e6d8b8"))
	_target_stage.visible = false
	box.add_child(_target_stage)
	_target_loot = Button.new()
	_target_loot.text = "Loot (L)"
	_target_loot.pressed.connect(func() -> void: loot_requested.emit())
	box.add_child(_target_loot)
	_target_train = Button.new()
	_target_train.text = "Talk (T)"  # trains, trades, banks, travels or talks, by the NPC's role (set_target may reword it)
	_target_train.pressed.connect(func() -> void: trainer_requested.emit())
	box.add_child(_target_train)
	_target_panel.visible = false


func _build_hotbar() -> void:
	# A tray under the experience bar and the slots (Phase 27), right of the chat window. Its margins are
	# outside the old holder's rectangle, which the slots keep.
	var flat: StyleBoxFlat = StyleBoxFlat.new()
	flat.bg_color = Color(0, 0, 0, 0)
	flat.set_content_margin_all(TRAY_MARGIN)
	_hotbar_tray = PanelContainer.new()
	_hotbar_tray.name = "HotbarTray"
	_hotbar_tray.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_hotbar_tray.add_theme_stylebox_override("panel", UIArt.hud_style(flat))
	add_child(_hotbar_tray)
	_anchor(_hotbar_tray, Vector4(0.5, 1.0, 0.5, 1.0), Vector4(-235 - TRAY_MARGIN, -103 - TRAY_MARGIN, 385 + TRAY_MARGIN, -29 + TRAY_MARGIN))
	_hotbar_tray.grow_vertical = Control.GROW_DIRECTION_BEGIN
	var holder: VBoxContainer = VBoxContainer.new()
	holder.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_hotbar_tray.add_child(holder)
	_xp = _bar(holder, Color(0.55, 0.35, 0.85), 14)
	_xp_label = _xp.get_node("Text") as Label
	UIArt.add_ticks(_xp, 10)
	var row: HBoxContainer = HBoxContainer.new()
	row.add_theme_constant_override("separation", 4)
	row.alignment = BoxContainer.ALIGNMENT_CENTER
	holder.add_child(row)
	for i: int in range(SLOT_COUNT):
		var s: Panel = HotbarSlot.new()
		s.set("index", i)
		s.set("key_text", str((i + 1) % 10))
		s.connect("activated", func(idx: int) -> void: slot_used.emit(idx))
		s.connect("changed", _on_slot_changed)
		s.connect("swapped", _on_slot_swapped)
		row.add_child(s)
		slots.append(s)
		hotbar_ids.append("")


func _window(title: String, pos: Vector2, size_px: Vector2) -> Array:
	var w: PanelContainer = _panel(self, 0.85)
	w.add_theme_stylebox_override("panel", UIArt.window_style(w.get_theme_stylebox("panel")))  # Phase 26: the drawn frame
	w.position = pos
	w.custom_minimum_size = size_px
	w.visible = false
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 6)
	w.add_child(box)
	var head: HBoxContainer = HBoxContainer.new()
	box.add_child(head)
	var t: Label = Label.new()
	t.text = title
	t.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	UIArt.style_heading(t, 18)
	head.add_child(t)
	var close: Button = Button.new()
	close.text = "x"
	close.pressed.connect(func() -> void: w.visible = false)
	head.add_child(close)
	return [w, box, t, close]


func _build_ability_window() -> void:
	var parts: Array = _window("Abilities (K) - drag to the hotbar", Vector2(520, 90), Vector2(380, 420))
	_abilities_win = parts[0]
	var scroll: ScrollContainer = ScrollContainer.new()
	scroll.custom_minimum_size = Vector2(370, 390)
	(parts[1] as VBoxContainer).add_child(scroll)
	_ability_list = VBoxContainer.new()
	_ability_list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	scroll.add_child(_ability_list)


func _build_death_dialog() -> void:
	_death = _panel(self, 0.9)
	_death.add_theme_stylebox_override("panel", UIArt.window_style(_death.get_theme_stylebox("panel")))
	_anchor(_death, Vector4(0.5, 0.5, 0.5, 0.5), Vector4(-210, -100, 210, 100))
	_death.grow_horizontal = Control.GROW_DIRECTION_BOTH
	_death.grow_vertical = Control.GROW_DIRECTION_BOTH
	_death.visible = false
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 10)
	_death.add_child(box)
	UI.title(box, "You have died", 24)
	_death_text = UI.label(box, "")
	UI.button(box, "Respawn at bind point", func() -> void: respawn_requested.emit())


# ------------------------------------------------------------------------------ updates

func set_stats(s: Dictionary) -> void:
	var old_level: int = level
	level = int(s["level"])
	if level != old_level and _abilities_win.visible:
		_rebuild_ability_window()  # newly learned abilities light up
	_name_label.text = my_name
	_level_label.text = "Level %d   AC %d" % [level, int(s["ac"])]
	_set_bar(_hp, int(s["hp"]), int(s["max_hp"]))
	_set_bar(_end, int(s["endurance"]), int(s["max_endurance"]))
	_mana.visible = int(s["max_mana"]) > 0
	if _mana.visible:
		_set_bar(_mana, int(s["mana"]), int(s["max_mana"]))
	var need: int = int(s["xp_next"])
	if need > 0:
		_xp.max_value = float(need)
		_xp.value = float(s["xp"])
		_xp_label.text = "Level %d   %d / %d XP (%d%%)" % [level, int(s["xp"]), need, int(100.0 * float(s["xp"]) / float(need))]
	else:
		_xp.max_value = 1.0
		_xp.value = 1.0
		_xp_label.text = "Level %d (maximum)" % level
	var f: int = int(s["flags"])
	var bits: Array[String] = []
	if f & 1:
		bits.append("DEAD")
	if f & 8:
		bits.append("STUNNED")
	if f & 64:
		bits.append("MESMERIZED")
	if f & 128:
		bits.append("ROOTED")
	if f & 16:
		bits.append("AFRAID")
	if f & 4:
		bits.append("sitting")
	if f & 2:
		bits.append("in combat")
	_status.text = "  ".join(bits)
	auto_attack = bool(s["auto_attack"])
	auto_fire = bool(s.get("auto_fire", false))
	dead = (f & 1) != 0
	if not dead and _death.visible:
		_death.visible = false
	_refresh_hotbar_names()


## `talker`: a townsperson (Phase 37), hailed with the same Talk button as an NPC. `for_sale`: a mount at the rail
## (Phase 50), looked over with it.
func set_target(name_text: String, target_level: int, con: int, hp: int, kind: int, talker: bool = false, for_sale: bool = false) -> void:
	target_kind = kind
	_target_panel.visible = true
	var c: Color = CON_COLORS[clampi(con, 0, CON_COLORS.size() - 1)]
	_target_name.text = "%s   (level %d)" % [name_text, target_level]
	_target_name.add_theme_color_override("font_color", c.lerp(Color.WHITE, 0.15))
	_target_jewel.self_modulate = c
	_target_hp.visible = kind != 2
	_target_loot.visible = kind == 2
	_target_train.visible = kind == KIND_NPC or talker
	_target_train.text = "Look it over (T)" if for_sale else "Talk (T)"
	set_target_hp(hp)


func set_target_hp(hp: int) -> void:
	_target_hp.max_value = 100.0
	_target_hp.value = float(hp)
	(_target_hp.get_node("Text") as Label).text = "%d%%" % hp


## Phase 61: a FightStage message about the target, {} for a creature whose fight has no stages.
func set_fight_stage(msg: Dictionary) -> void:
	fight_stage = msg
	_target_stage.visible = not msg.is_empty()
	_target_stage.text = stage_line(msg)
	_target_marks.queue_redraw()


## "Stage 2 of 3: The Unmasking" (the first has no name of its own).
static func stage_line(msg: Dictionary) -> String:
	if msg.is_empty():
		return ""
	var marks: Array = msg["marks"] as Array
	var stage: int = int(msg["stage"])
	var line: String = "Stage %d of %d" % [stage, marks.size() + 1]
	return line if stage < 2 or stage - 2 >= marks.size() else "%s: %s" % [line, str((marks[stage - 2] as Dictionary)["name"])]


## A notch at each health where a stage begins: gold while it is to come, dark once it is past.
func _draw_stage_marks() -> void:
	if fight_stage.is_empty():
		return
	var marks: Array = fight_stage["marks"] as Array
	var area: Vector2 = _target_marks.size
	for i: int in marks.size():
		var x: float = roundf(area.x * float(int((marks[i] as Dictionary)["at_pct"])) / 100.0)
		var c: Color = Color(0.35, 0.28, 0.2) if int(fight_stage["stage"]) > i + 1 else Color(1.0, 0.85, 0.4)
		for from: float in [0.0, 0.72]:  # (above and below the bar's text, never through it)
			var top: Vector2 = Vector2(x, area.y * from)
			var end: Vector2 = Vector2(x, area.y * (from + 0.28))
			_target_marks.draw_line(top, end, Color(0.05, 0.03, 0.02), 4.0)
			_target_marks.draw_line(top, end, c, 2.0)


## The con colour the target frame shows (its jewel).
func target_con_color() -> Color:
	return _target_jewel.self_modulate


func clear_target() -> void:
	target_kind = -1
	set_fight_stage({})
	_target_panel.visible = false


static func con_name(con: int) -> String:
	return CON_NAMES[clampi(con, 0, CON_NAMES.size() - 1)]


func set_abilities(list: Array, char_name: String) -> void:
	abilities.clear()
	ability_order.clear()
	for a: Dictionary in list:
		abilities[str(a["id"])] = a
		ability_order.append(str(a["id"]))
	_save_path = "user://hotbar_%s.cfg" % char_name.to_lower()
	_load_hotbar()
	_rebuild_ability_window()
	_refresh_hotbar_names()


func _rebuild_ability_window() -> void:
	for c: Node in _ability_list.get_children():
		c.queue_free()
	for id: String in ability_order:
		var a: Dictionary = abilities[id]
		var row: PanelContainer = AbilityRow.new()
		row.call("setup", a, int(a["level"]) <= level)
		row.connect("use_requested", func(aid: String) -> void: ability_used.emit(aid))
		_ability_list.add_child(row)


func ability_name(id: String) -> String:
	if id == ATTACK_ID:
		return "Attack"
	if id.begins_with(GEM_PREFIX):
		var n: int = id.substr(GEM_PREFIX.length()).to_int()
		var spell: String = str(spells.call("gem_spell_name", n))
		return spell if spell != "" else "Gem %d" % (n + 1)
	if abilities.has(id):
		return str((abilities[id] as Dictionary)["name"])
	if ClassUi.is_command(id):
		return ClassUi.command_label(id)
	return id


func _refresh_hotbar_names() -> void:
	for i: int in range(SLOT_COUNT):
		var id: String = hotbar_ids[i]
		var usable: bool = id == ATTACK_ID or ClassUi.is_command(id) or (abilities.has(id) and int((abilities[id] as Dictionary)["level"]) <= level) \
			or (id.begins_with(GEM_PREFIX) and str(spells.call("gem_spell", id.substr(GEM_PREFIX.length()).to_int())) != "")
		slots[i].call("show_ability", id, ability_name(id) if id != "" else "", usable)


func refresh_hotbar() -> void:
	_refresh_hotbar_names()


func _on_slot_changed(index: int, ability_id: String) -> void:
	hotbar_ids[index] = ability_id
	_refresh_hotbar_names()
	_save_hotbar()


func _on_slot_swapped(from_index: int, to_index: int) -> void:
	var moved: String = hotbar_ids[from_index]
	hotbar_ids[from_index] = hotbar_ids[to_index]
	hotbar_ids[to_index] = moved
	_refresh_hotbar_names()
	_save_hotbar()


func _load_hotbar() -> void:
	var cfg: ConfigFile = ConfigFile.new()
	var ids: Array = []
	if cfg.load(_save_path) == OK:
		var saved: Variant = cfg.get_value("hotbar", "slots", [])
		if saved is Array:  # ignore a hand-edited or corrupt value
			ids = saved
	if ids.size() != SLOT_COUNT:
		ids = _default_bar()
	for i: int in range(SLOT_COUNT):
		var id: String = str(ids[i])
		hotbar_ids[i] = id if id == "" or _bindable(id) else ""


## The starting layout: the Warrior's hand-picked bar; for other classes attack, then their active
## abilities by level, then spell gems; a class with no abilities of its own (a caster) casts gems.
func _default_bar() -> Array:
	var ids: Array = []
	if abilities.is_empty():
		for id: String in CASTER_BAR:
			ids.append(id)
		return ids
	var warrior: bool = true
	for id: String in DEFAULT_BAR:
		warrior = warrior and _bindable(id)
	if warrior:
		for id: String in DEFAULT_BAR:
			ids.append(id)
		return ids
	ids.append(ATTACK_ID)
	for id: String in ability_order:
		if ids.size() >= 7:
			break
		if str((abilities[id] as Dictionary)["type"]) != "passive":
			ids.append(id)
	var gem: int = 0
	while ids.size() < SLOT_COUNT:
		ids.append("%s%d" % [GEM_PREFIX, gem])
		gem += 1
	return ids


func _bindable(id: String) -> bool:
	if id == ATTACK_ID or abilities.has(id) or ClassUi.is_command(id):
		return true
	if id.begins_with(GEM_PREFIX):
		var n: int = id.substr(GEM_PREFIX.length()).to_int()
		return n >= 0 and n < 8
	return false


func _save_hotbar() -> void:
	if _save_path == "":
		return
	var cfg: ConfigFile = ConfigFile.new()
	cfg.set_value("hotbar", "slots", hotbar_ids)
	var err: Error = cfg.save(_save_path)
	if err != OK:
		notice.emit("Could not save your hotbar layout (%s); it will reset next time." % error_string(err))


## Records cooldowns from an AbilityResult (success or a refusal that reports time left).
func note_ability_result(r: Dictionary) -> void:
	var now: int = Time.get_ticks_msec()
	var id: String = str(r["ability_id"])
	var cd: int = int(r["cooldown_ms"])
	var gcd: int = int(r["gcd_ms"])
	if cd > 0:
		cooldown_end[id] = now + cd
		if bool(r["ok"]) or not cooldown_total.has(id):
			cooldown_total[id] = float(cd) / 1000.0
	if gcd > 0:
		gcd_end = now + gcd
		if bool(r["ok"]):
			gcd_total = float(gcd) / 1000.0


func _process(_delta: float) -> void:
	var now: int = Time.get_ticks_msec()
	for i: int in range(SLOT_COUNT):
		var id: String = hotbar_ids[i]
		var remaining: float = 0.0
		var total: float = 0.0
		if id.begins_with(GEM_PREFIX):
			var lock: Array = spells.call("gem_lock", id.substr(GEM_PREFIX.length()).to_int())
			remaining = float(lock[0])
			total = float(lock[1])
		elif id != "" and id != ATTACK_ID:
			var cd_left: float = float(int(cooldown_end.get(id, 0)) - now) / 1000.0
			var uses_gcd: bool = abilities.has(id) and bool((abilities[id] as Dictionary)["gcd"])
			var gcd_left: float = float(gcd_end - now) / 1000.0 if uses_gcd else 0.0
			if cd_left > gcd_left and cd_left > 0.0:
				remaining = cd_left
				total = float(cooldown_total.get(id, cd_left))
			elif gcd_left > 0.0:
				remaining = gcd_left
				total = gcd_total
		slots[i].call("show_state", remaining, total, (id == ATTACK_ID and auto_attack) or (id == FIRE_ID and auto_fire))


func toggle_abilities() -> void:
	_abilities_win.visible = not _abilities_win.visible
	if _abilities_win.visible:
		_rebuild_ability_window()


func toggle_inventory() -> void:
	items.call("toggle_inventory")


func set_inventory(inv: Dictionary) -> void:
	inventory_coin = int(inv["coin"])
	inventory_items = inv["items"]
	spells.call("set_coin", inventory_coin)
	items.call("set_inventory", inv)
	homes.call("refresh_panel")
	world_ui.call("refresh_rewards")


static func format_coin(copper: int) -> String:
	var parts: Array[String] = []
	var pp: int = copper / 1000
	var gp: int = (copper / 100) % 10
	var sp: int = (copper / 10) % 10
	var cp: int = copper % 10
	if pp > 0:
		parts.append("%dp" % pp)
	if gp > 0:
		parts.append("%dg" % gp)
	if sp > 0:
		parts.append("%ds" % sp)
	if cp > 0 or parts.is_empty():
		parts.append("%dc" % cp)
	return " ".join(parts)


func show_loot(w: Dictionary) -> void:
	loot_corpse = int(w["corpse_id"])
	loot_items = w["items"]
	items.call("show_loot", w)


func hide_loot() -> void:
	loot_corpse = 0
	loot_items = []
	items.call("hide_loot")


func is_loot_open() -> bool:
	return bool(items.call("is_loot_open"))


func show_death(killer: String, xp_lost: int) -> void:
	dead = true
	var lost: String = "You lost %d experience." % xp_lost if xp_lost > 0 else "You lost no experience."
	_death_text.text = "You were slain by %s.\n%s\nYour corpse, with your coin, gear and pack, lies where you fell until it decays. Return to it soon and loot it to recover your belongings (worn gear goes back on)." % [killer, lost]
	_death.visible = true


func is_death_shown() -> bool:
	return _death.visible


## Where the song, pet and group windows that are open stand on the screen.
func _left_side() -> Array[Rect2]:
	var out: Array[Rect2] = []
	for from: Control in [class_ui, social]:
		for c: Control in from.call("left_side"):
			if c.is_visible_in_tree():
				out.append(c.get_global_rect())
	return out


func any_window_open() -> bool:
	return _abilities_win.visible or bool(items.call("any_window_open")) or bool(spells.call("any_window_open")) \
		or bool(class_ui.call("any_window_open")) or bool(world_ui.call("any_window_open")) or bool(social.call("any_window_open")) \
		or bool(crafts.call("any_window_open")) or bool(companions.call("any_window_open")) or bool(board.call("any_window_open"))\
		or bool(delves.call("any_window_open")) or bool(barber.call("any_window_open")) or bool(halls.call("any_window_open"))\
		or bool(homes.call("any_window_open"))


func close_windows() -> void:
	_abilities_win.visible = false
	spells.call("close_windows")
	class_ui.call("close_windows")
	items.call("close_windows")
	world_ui.call("close_windows")
	social.call("close_windows")
	crafts.call("close_windows")
	companions.call("close_windows")
	delves.call("close_windows")
	barber.call("close_windows")
	halls.call("close_windows")
	homes.call("close_windows")
	board.call("close_windows")
