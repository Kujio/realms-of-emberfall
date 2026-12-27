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


func setup(make_slot: Callable) -> void:
	_make_slot = make_slot
	add_theme_constant_override("separation", 6)
	_note = UI.label(self, "")
	_grid = GridContainer.new()
	_grid.columns = COLUMNS
	add_child(_grid)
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
	_note.text = _note_text()
	_put.disabled = not may(true)
	_take.disabled = not may(false)
	for n: Control in [_grid, _amount.get_parent() as Control, _log.get_parent() as Control]:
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
