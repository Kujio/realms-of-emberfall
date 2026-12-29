## Phase 70: the guild's side of the bank window: its shared slots and coin, and who put in or took out what. Items come
## and go by dragging or right-clicking (item_ui.gd owns the squares and turns them into intents); what one's rank does
## not allow is greyed out here and refused by the server.
extends VBoxContainer

const UI := preload("res://scripts/ui/ui.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")

## Wide and flat, so that the coin and the list stay clear of the chat window on a small screen.
const COLUMNS: int = 12
const SLOT: float = 38.0
const LOG_HEIGHT: float = 66.0

## Phase 71: the slots scroll once there are more than this many rows of them.
const ROWS: int = 4
## "No limit" on the wire: all bits set (an int reads the coin's 64 of them as -1).
const ANY_STACKS: int = 65535
const ANY_COIN: int = -1

## Phase 71, for the guild's leader: the next size is to be bought; what a rank may take out in a day is to be set, from
## the texts typed ("" = no limit).
signal room_asked(slots: int)
signal new_day  # midnight UTC has passed since the last GuildBankWindow: ask for what may be taken out now
signal refit  # the page has become shorter or taller
signal limit_asked(rank: int, stacks: String, coin: String)

## An amount typed below the slots is to go in, or come out.
signal coin_asked(deposit: bool, text: String)

var state: Dictionary = {}  # the last GuildBankWindow ({} = none yet)
var _make_slot: Callable     # (code: int) -> Control: a square of role "gbank"
var _note: Label
var _grid: GridContainer
var _coin: Label
var _amount: LineEdit
var _put: Button
var _take: Button
var _log: VBoxContainer
var _grid_scroll: ScrollContainer
var _today: Label           # what one may still take out today
var _said_ms: int = 0       # when the state came
var _clock: Timer
var _lead: HBoxContainer    # the leader's buttons
var _room: Button
var _room_sure: bool = false  # asked once: the next click buys
var _room_asked_ms: int = 0   # when: the second click of a double click is no answer
var _limits_on: Button
var _limits: VBoxContainer


func setup(make_slot: Callable) -> void:
	_make_slot = make_slot
	_clock = Timer.new()
	_clock.wait_time = 20.0
	_clock.timeout.connect(_tick_day)
	add_child(_clock)
	add_theme_constant_override("separation", 6)
	_note = UI.label(self, "")
	_note.custom_minimum_size.x = COLUMNS * SLOT  # (a wrapping label without a width asks for a line to every word)
	_grid = GridContainer.new()
	_grid.columns = COLUMNS
	_grid_scroll = ScrollContainer.new()
	_grid_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	add_child(_grid_scroll)
	_grid_scroll.add_child(_grid)
	_today = UI.label(self, "")
	_today.custom_minimum_size.x = COLUMNS * SLOT
	_today.add_theme_font_size_override("font_size", 12)
	var row: HBoxContainer = HBoxContainer.new()
	add_child(row)
	_coin = Label.new()
	_coin.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	row.add_child(_coin)
	_amount = LineEdit.new()
	_amount.placeholder_text = "e.g. 2p 5g or 250"
	_amount.custom_minimum_size = Vector2(130, 0)
	row.add_child(_amount)
	_put = UI.button(row, "Deposit", func() -> void: coin_asked.emit(true, _amount.text))
	_take = UI.button(row, "Withdraw", func() -> void: coin_asked.emit(false, _amount.text))
	_lead = HBoxContainer.new()
	add_child(_lead)
	_room = UI.button(_lead, "", _on_room)
	_limits_on = UI.button(_lead, "Daily limits", func() -> void:
		_limits.visible = _limits_on.button_pressed
		refit.emit())
	_limits_on.toggle_mode = true
	_limits = VBoxContainer.new()
	_limits.visible = false
	add_child(_limits)
	var scroll: ScrollContainer = ScrollContainer.new()
	scroll.custom_minimum_size = Vector2(0, LOG_HEIGHT)
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	add_child(scroll)
	_log = VBoxContainer.new()
	_log.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_log.add_theme_constant_override("separation", 1)
	scroll.add_child(_log)
	show_state({})


func in_guild() -> bool:
	return int(state.get("guild_id", 0)) != 0


func may(deposit: bool) -> bool:
	return in_guild() and bool(state.get("may_deposit" if deposit else "may_withdraw", false))


func show_state(w: Dictionary) -> void:
	state = w
	var here: bool = in_guild()
	var vault: int = int(w.get("hall_slots", 0)) if here else 0
	_note.text = _note_text() + ("" if vault == 0 else " The hall's vault holds %d of its %d places." % [vault, int(w["slots"])])
	_put.disabled = not may(true)
	_take.disabled = not may(false)
	for n: Control in [_grid_scroll, _amount.get_parent() as Control, _log.get_parent() as Control]:
		n.visible = here
	_coin.text = "Coin: %s" % ItemDb.format_coin(int(w.get("coin", 0)))
	var held: Dictionary = {}
	for it: Dictionary in w.get("items", []):
		held[int(it["slot"])] = it
	var slots: int = int(w.get("slots", 0)) if here else 0
	for s: int in held:  # (a bank made smaller still shows what is in it)
		slots = maxi(slots, s + 1)
	while _grid.get_child_count() < slots:
		var made: Control = _make_slot.call(_grid.get_child_count())
		_grid.add_child(made)
		made.custom_minimum_size = Vector2(SLOT, SLOT)  # (after it has set its own)
	for i: int in range(_grid.get_child_count()):
		var sq: Control = _grid.get_child(i) as Control
		sq.visible = i < slots
		sq.set("draggable", may(false))
		var it2: Dictionary = held.get(i, {})
		if it2.is_empty():
			sq.call("clear")
		else:
			sq.call("set_item", str(it2["item_id"]), int(it2["count"]))
	var gap: int = _grid.get_theme_constant("v_separation")
	_grid_scroll.custom_minimum_size = Vector2(COLUMNS * SLOT + (COLUMNS - 1) * _grid.get_theme_constant("h_separation") + 12.0,
		clampi(ceili(float(slots) / COLUMNS), 1, ROWS) * (SLOT + gap))
	_show_rules()
	for c: Node in _log.get_children():
		_log.remove_child(c)
		c.queue_free()
	for line: Dictionary in w.get("log", []):
		var l: Label = Label.new()
		l.text = line_text(line)
		l.add_theme_font_size_override("font_size", 12)
		l.clip_text = true
		l.tooltip_text = l.text
		l.mouse_filter = Control.MOUSE_FILTER_PASS
		_log.add_child(l)
	if here and _log.get_child_count() == 0:
		UI.label(_log, "Nothing has been put in or taken out yet.")


## The allowance's hours run down while the page is open; past midnight the server is asked for the new day's, once.
func _tick_day() -> void:
	if not is_visible_in_tree() or not may(false) or today_text(state) == "":
		return
	var gone: int = (Time.get_ticks_msec() - _said_ms) / 1000
	if gone <= int(state.get("day_left", 0)):
		_today.text = today_text(state, gone)
	else:
		_clock.stop()
		new_day.emit()


## Phase 71: today's allowance, and what only the leader may do.
func _show_rules() -> void:
	_said_ms = Time.get_ticks_msec()
	if _clock.is_inside_tree():
		_clock.start()
	_today.text = today_text(state) if may(false) else ""
	_today.visible = _today.text != ""
	var leads: bool = in_guild() and bool(state.get("leads", false))
	_lead.visible = leads
	_limits.visible = leads and _limits_on.button_pressed
	var next: int = int(state.get("next_slots", 0))
	_room_sure = false
	_room.disabled = next == 0
	_room.text = "No more room to buy" if next == 0 else "%d places for %s" % [next, ItemDb.format_coin(int(state.get("next_cost", 0)))]
	_room.tooltip_text = "" if next == 0 else "Buys more room for the guild bank with the coin that is in it."
	# The rows are made again only when what they say has changed, so that nothing typed is lost to somebody else's move.
	var said: String = str(state.get("limits", [])) if leads else ""
	if str(_limits.get_meta("said", "")) == said:
		return
	_limits.set_meta("said", said)
	for c: Node in _limits.get_children():
		_limits.remove_child(c)
		c.queue_free()
	if not leads:
		return
	var help: Label = UI.label(_limits, "What each member of a rank may take out in a day (leave empty for no limit):")
	help.custom_minimum_size.x = COLUMNS * SLOT
	help.add_theme_font_size_override("font_size", 12)
	for l: Dictionary in state.get("limits", []):
		var row: HBoxContainer = HBoxContainer.new()
		_limits.add_child(row)
		var name_label: Label = Label.new()
		name_label.text = str(l["name"])
		name_label.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		row.add_child(name_label)
		var stacks: LineEdit = LineEdit.new()
		stacks.placeholder_text = "stacks"
		stacks.custom_minimum_size = Vector2(80, 0)
		stacks.text = "" if int(l["stacks"]) == ANY_STACKS else str(int(l["stacks"]))
		row.add_child(stacks)
		var coin: LineEdit = LineEdit.new()
		coin.placeholder_text = "coin, e.g. 5p"
		coin.custom_minimum_size = Vector2(120, 0)
		coin.text = "" if int(l["coin"]) == ANY_COIN else ItemDb.format_coin(int(l["coin"]))
		row.add_child(coin)
		var rank: int = int(l["rank"])
		UI.button(row, "Set", func() -> void: limit_asked.emit(rank, stacks.text, coin.text))


## Buying takes two clicks: the coin is the whole guild's.
func _on_room() -> void:
	var next: int = int(state.get("next_slots", 0))
	if next == 0:
		return
	if not _room_sure:
		_room_sure = true
		_room_asked_ms = Time.get_ticks_msec()
		_room.text = "Spend %s?" % ItemDb.format_coin(int(state.get("next_cost", 0)))
		return
	if Time.get_ticks_msec() - _room_asked_ms < 500:
		return
	_room_sure = false
	room_asked.emit(next)


## "Today you may still take out 2 stacks and 5p (a new day in 4 h)."; "" for someone no limit holds.
static func today_text(w: Dictionary, gone: int = 0) -> String:
	var stacks: int = int(w.get("left_stacks", ANY_STACKS))
	var coin: int = int(w.get("left_coin", ANY_COIN))
	if stacks == ANY_STACKS and coin == ANY_COIN:
		return ""
	var things: String = "any number of stacks" if stacks == ANY_STACKS else ("no more stacks" if stacks == 0 else "%d stack%s" % [stacks, "" if stacks == 1 else "s"])
	var money: String = "any amount of coin" if coin == ANY_COIN else ("no more coin" if coin == 0 else ItemDb.format_coin(coin))
	var left: int = maxi(0, int(w.get("day_left", 0)) - gone)
	return "Today you may still take out %s and %s (a new day in %s)." % [things, money, "%d h" % (left / 3600) if left >= 3600 else "%d min" % maxi(1, left / 60)]


func _note_text() -> String:
	if state.is_empty():
		return "The banker looks for your guild's coffers..."
	if not in_guild():
		return "You are not in a guild. A guild's members share a bank of their own here."
	if may(true) and may(false):
		return "Drag items between your pack and the guild bank; right-click moves them across."
	if may(true):
		return "Your rank may put things in, but not take them out."
	if may(false):
		return "Your rank may take things out, but not put them in."
	return "Your rank may look, but neither put things in nor take them out."


## "5 min ago: Aldric put in 10 x Rat Whisker"
static func line_text(line: Dictionary) -> String:
	var kind: int = int(line["kind"])
	var amount: int = int(line["amount"])
	var what: String = ItemDb.format_coin(amount)
	if kind == 5:
		return "%s: %s bought the guild a hall for %s" % [ago_text(int(line["ago"])), str(line["who"]), what]
	if kind == 4:
		return "%s: %s bought more room for %s" % [ago_text(int(line["ago"])), str(line["who"]), what]
	if kind < 2:
		what = (("%d x " % amount) if amount > 1 else "") + ItemDb.name_of(str(line["item_id"]))
	return "%s: %s %s %s" % [ago_text(int(line["ago"])), str(line["who"]), "took out" if kind % 2 == 1 else "put in", what]


static func ago_text(seconds: int) -> String:
	if seconds < 60:
		return "just now"
	if seconds < 3600:
		return "%d min ago" % (seconds / 60)
	if seconds < 86400:
		return "%d h ago" % (seconds / 3600)
	var days: int = seconds / 86400
	return "%d day%s ago" % [days, "" if days == 1 else "s"]
