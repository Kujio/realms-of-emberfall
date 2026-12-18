## Phase 38: speech bubbles. Say, shout and emote lines float over whoever said them (ChatMessage.speaker)
## for a few seconds, as well as going to the chat window: up to three lines a speaker, the newest at the
## bottom, each fading out when its time is up. A speaker behind the camera, too far off for the channel,
## or not drawn (past the quality level's distance) shows none; nearer speakers draw over farther ones.
## Phase 52: and a farther speaker's bubble that would cover a nearer one's (two talking face to face, seen end on)
## goes up above it, without its tail.
## A speaker is any Node3D with bubble_point() -> Vector3 and bubble_visible() -> bool (the local player
## and remote entities).
extends Control

## ChatMessage.channel values that make a bubble (chat_window.gd, server game/social_types.hpp ChatChannel);
## not preloaded from the chat window, which needs the network autoload.
const CHANNEL_SAY: int = 0
const CHANNEL_SHOUT: int = 3
const CHANNEL_EMOTE: int = 9
const MAX_LINES: int = 3  # per speaker; a fourth pushes out the oldest
const MAX_SPEAKERS: int = 12  # at once; a new speaker past this pushes out the one who spoke longest ago
const MAX_WIDTH: float = 260.0  # pixels before a line wraps
const FADE: float = 0.6  # seconds a line takes to fade out
const FONT_SIZE: int = 15
## How far off (metres) a channel's bubbles are drawn: a shout carries as far as others are sent to us at all
## (a zone's interest radius, 80 m by default; the speaker must be here to draw over).
const RANGES: Dictionary = {CHANNEL_SAY: 45.0, CHANNEL_EMOTE: 45.0, CHANNEL_SHOUT: 80.0}
## Each channel's text colour, as in the chat window.
const COLORS: Dictionary = {CHANNEL_SAY: Color(0.95, 0.95, 0.95), CHANNEL_SHOUT: Color(1.0, 0.45, 0.4), CHANNEL_EMOTE: Color(0.85, 0.85, 0.65)}
const BACKGROUND: Color = Color(0.07, 0.06, 0.05, 0.8)

## speaker (Node3D) -> {"box": VBoxContainer, "tail": Polygon2D, "lines": Array of {"panel", "text", "left", "range"},
## "said": int (order of the last line)}
var _speakers: Dictionary = {}
var _said: int = 0


## The channels that make a bubble.
static func bubbled(channel: int) -> bool:
	return RANGES.has(channel)


## Seconds a line stays up: longer lines longer, within limits.
static func lifetime(text: String) -> float:
	return clampf(3.0 + 0.06 * float(text.length()), 4.0, 10.0)


## What the bubble reads: an emote is the whole sentence; say and shout the words.
static func bubble_text(channel: int, from_name: String, text: String) -> String:
	if channel == CHANNEL_EMOTE:
		return "%s %s" % [from_name, text]
	return text


## A chat line as the server echoes it (auth::sanitize_chat): control characters dropped, each run of spaces,
## tabs and line breaks made one space, the ends trimmed, at most 256 bytes. Its word filter may still change
## a word.
static func tidy(text: String) -> String:
	var out: String = ""
	var pending: bool = false
	for ch: String in text:
		var c: int = ch.unicode_at(0)
		if c == 32 or c == 9 or c == 10 or c == 13:
			pending = out != ""
			continue
		if c < 32 or c == 127:
			continue
		if pending:
			out += " "
			pending = false
		out += ch
	return cut(out)


## A string cut to the 256 bytes a chat line's text carries on the wire (whole characters).
static func cut(text: String) -> String:
	var out: String = text.left(256)  # never more characters than bytes; then whole characters off the end
	while out.to_utf8_buffer().size() > 256:
		out = out.left(-1)
	return out


## The bubble a line typed into the chat box puts over the one who typed it ("" if it makes none): plain text
## and /say, /shout and /emote lines; other channels and commands make no bubble.
static func typed_bubble(typed: String, my_name: String) -> String:
	var t: String = typed.strip_edges()
	if not t.begins_with("/"):
		return tidy(cut(t))  # cut as the client sends it, then tidied as the server echoes it
	var parts: PackedStringArray = t.substr(1).split(" ", false, 1)
	var word: String = parts[0].to_lower() if parts.size() > 0 else ""
	var rest: String = tidy(cut(parts[1])) if parts.size() > 1 else ""
	if rest == "":
		return ""
	if word in ["say", "s", "shout", "sh"]:
		return rest
	if word in ["emote", "em", "me"]:
		return bubble_text(CHANNEL_EMOTE, my_name, rest)
	return ""


## Whether `echo` is the line `want` as the server sent it back: the same, or with words its filter masked
## (each masked character becomes a "*", so the length holds).
static func echoes(echo: String, want: String) -> bool:
	if echo.length() != want.length() or want == "":
		return false
	for i: int in echo.length():
		if echo[i] != want[i] and echo[i] != "*":
			return false
	return true


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE


## A line `from_name` said on `channel` floats over `speaker`.
func say(speaker: Node3D, channel: int, from_name: String, text: String) -> void:
	if speaker == null or not bubbled(channel) or text.strip_edges() == "":
		return
	var entry: Dictionary = _speakers.get(speaker, {}) as Dictionary
	if entry.is_empty():
		if _speakers.size() >= MAX_SPEAKERS:
			_drop(_quietest())
		entry = _new_entry()
		_speakers[speaker] = entry
	var lines: Array = entry["lines"] as Array
	if lines.size() >= MAX_LINES:
		_free_line(lines.pop_front() as Dictionary)
	var shown: String = bubble_text(channel, from_name, text)
	var line: Dictionary = {"panel": _panel(channel, shown), "text": shown, "left": lifetime(shown), "range": float(RANGES[channel])}
	(entry["box"] as VBoxContainer).add_child(line["panel"] as Control)
	lines.append(line)
	_said += 1
	entry["said"] = _said


## Ages every line by `delta` seconds, fading the ending ones and dropping the finished ones (and speakers
## gone from the world or left with nothing to say).
func step(delta: float) -> void:
	for speaker: Variant in _speakers.keys():
		if not is_instance_valid(speaker):
			_drop(speaker)
			continue
		var entry: Dictionary = _speakers[speaker] as Dictionary
		var lines: Array = entry["lines"] as Array
		for i: int in range(lines.size() - 1, -1, -1):
			var line: Dictionary = lines[i] as Dictionary
			line["left"] = float(line["left"]) - delta
			if float(line["left"]) <= 0.0:
				_free_line(line)
				lines.remove_at(i)
			else:
				(line["panel"] as Control).modulate.a = clampf(float(line["left"]) / FADE, 0.0, 1.0)
		if lines.is_empty():
			_drop(speaker)


func _process(delta: float) -> void:
	step(delta)
	place(get_viewport().get_camera_3d())


const STACK_GAP: float = 6.0  # pixels between a bubble and one moved up above it

## Puts each speaker's bubbles over their head as `cam` sees it, nearest drawn last (on top); one that would cover a
## nearer speaker's goes up above it.
func place(cam: Camera3D) -> void:
	var by_distance: Array = []
	for speaker: Variant in _speakers.keys():
		var entry: Dictionary = _speakers[speaker] as Dictionary
		var box: VBoxContainer = entry["box"] as VBoxContainer
		var tail: Polygon2D = entry["tail"] as Polygon2D
		if cam == null or not is_instance_valid(speaker):
			box.visible = false
			by_distance.append([INF, box])
			continue
		var who: Node3D = speaker as Node3D
		var point: Vector3 = who.call("bubble_point") as Vector3
		var far: float = cam.global_position.distance_to(point)
		if not bool(who.call("bubble_visible")) or cam.is_position_behind(point) or far > reach(entry):
			box.visible = false
			by_distance.append([INF, box])
			continue
		box.visible = true
		box.reset_size()
		var at: Vector2 = cam.unproject_position(point)
		box.position = Vector2(at.x - box.size.x * 0.5, at.y - box.size.y - 8.0).round()
		tail.position = Vector2(box.size.x * 0.5, box.size.y)
		var lines: Array = entry["lines"] as Array
		var newest: Dictionary = lines.back() as Dictionary if not lines.is_empty() else {}
		tail.modulate.a = (newest["panel"] as Control).modulate.a if not newest.is_empty() else 0.0
		by_distance.append([far, box, tail])
	by_distance.sort_custom(func(a: Array, b: Array) -> bool: return float(a[0]) > float(b[0]))
	# Nearest first: each keeps its place unless a nearer one's is there; then it goes up above that (and above any
	# it then meets), its tail hidden: it no longer points at the head under it.
	var taken: Array[Rect2] = []
	var screen: Vector2 = get_viewport_rect().size
	for i: int in range(by_distance.size() - 1, -1, -1):
		var item: Array = by_distance[i] as Array
		var shown: VBoxContainer = item[1] as VBoxContainer
		if not shown.visible:
			continue
		var r: Rect2 = Rect2(shown.position, shown.size)
		var moved: bool = false
		if _overlaps(r, taken):
			r = _clear_place(r, taken, screen)
			moved = true
		shown.position = r.position.round()
		if moved:
			(item[2] as Polygon2D).modulate.a = 0.0
		taken.append(r)
	for i: int in by_distance.size():
		move_child(by_distance[i][1] as Control, i)


static func _overlaps(r: Rect2, taken: Array[Rect2]) -> bool:
	for t: Rect2 in taken:
		if r.intersects(t.grow(STACK_GAP * 0.5)):
			return true
	return false


## Where a bubble that would cover a nearer one goes instead: the nearest place up above the bubbles it meets that is on the
## screen and clear of every bubble; with none, beside them (right, or else left); with no clear place at all, the first
## of those on the screen (a crowd of speakers at the very top of the screen).
static func _clear_place(r: Rect2, taken: Array[Rect2], screen: Vector2) -> Rect2:
	var ups: Array[Rect2] = []
	var sides: Array[Rect2] = []
	for t: Rect2 in taken:
		if t.position.y - r.size.y - STACK_GAP <= r.position.y:  # (up, never down over its own speaker)
			ups.append(Rect2(Vector2(r.position.x, t.position.y - r.size.y - STACK_GAP), r.size))
		sides.append(Rect2(Vector2(t.end.x + STACK_GAP, r.position.y), r.size))
		sides.append(Rect2(Vector2(t.position.x - STACK_GAP - r.size.x, r.position.y), r.size))
	ups.sort_custom(func(a: Rect2, b: Rect2) -> bool: return a.position.y > b.position.y)  # (lowest first: nearest its head)
	# Last, where it is, but pulled onto the screen (a speaker at the screen's very edge); also where it goes if none is clear.
	var onto: Rect2 = Rect2(Vector2(clampf(r.position.x, 0.0, maxf(0.0, screen.x - r.size.x)), clampf(r.position.y, 0.0, maxf(0.0, screen.y - r.size.y))), r.size)
	var fallback: Rect2 = onto
	var have_fallback: bool = false
	for c: Rect2 in ups + sides + [onto]:
		var on_screen: bool = c.position.y >= 0.0 and c.end.y <= screen.y and c.position.x >= 0.0 and c.end.x <= screen.x
		if not on_screen:
			continue
		if not _overlaps(c, taken):
			return c
		if not have_fallback:
			fallback = c
			have_fallback = true
	return fallback


## For tests and the end-to-end run: the lines over `speaker`, oldest first.
func lines_of(speaker: Node3D) -> Array[String]:
	var out: Array[String] = []
	var entry: Dictionary = _speakers.get(speaker, {}) as Dictionary
	for line: Dictionary in entry.get("lines", []) as Array:
		out.append(str(line["text"]))
	return out


func speaker_count() -> int:
	return _speakers.size()


## Whether `speaker`'s bubbles are on screen now (after place()).
func showing(speaker: Node3D) -> bool:
	var entry: Dictionary = _speakers.get(speaker, {}) as Dictionary
	return not entry.is_empty() and (entry["box"] as VBoxContainer).visible


func clear() -> void:
	for speaker: Variant in _speakers.keys():
		_drop(speaker)


func _new_entry() -> Dictionary:
	var box: VBoxContainer = VBoxContainer.new()
	box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	box.alignment = BoxContainer.ALIGNMENT_END
	box.add_theme_constant_override("separation", 3)
	box.visible = false
	add_child(box)
	var tail: Polygon2D = Polygon2D.new()
	tail.polygon = PackedVector2Array([Vector2(-7.0, -1.0), Vector2(7.0, -1.0), Vector2(0.0, 8.0)])
	tail.color = BACKGROUND
	box.add_child(tail)
	return {"box": box, "tail": tail, "lines": [], "said": 0}


## How far off a speaker's bubbles show: the farthest-carrying line still up (a shout's, until it goes).
static func reach(entry: Dictionary) -> float:
	var out: float = 0.0
	for line: Dictionary in entry["lines"] as Array:
		out = maxf(out, float(line["range"]))
	return out


func _panel(channel: int, text: String) -> PanelContainer:
	var panel: PanelContainer = PanelContainer.new()
	panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	panel.size_flags_horizontal = Control.SIZE_SHRINK_CENTER
	var colour: Color = COLORS.get(channel, Color.WHITE) as Color
	var style: StyleBoxFlat = StyleBoxFlat.new()
	style.bg_color = BACKGROUND
	style.border_color = colour.darkened(0.35)
	style.set_border_width_all(1)
	style.set_corner_radius_all(7)
	style.content_margin_left = 9.0
	style.content_margin_right = 9.0
	style.content_margin_top = 4.0
	style.content_margin_bottom = 5.0
	panel.add_theme_stylebox_override("panel", style)
	var label: Label = Label.new()
	label.text = text
	label.add_theme_font_size_override("font_size", FONT_SIZE)
	label.add_theme_color_override("font_color", colour)
	label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	# Short lines keep their own width; long ones wrap at MAX_WIDTH.
	var font: Font = label.get_theme_font("font")
	var measure: TextLine = TextLine.new()  # measured once and dropped (the font's own cache keeps every string it sizes)
	measure.add_string(text, font, FONT_SIZE)
	var width: float = measure.get_size().x + 2.0
	if width > MAX_WIDTH:
		label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		label.custom_minimum_size = Vector2(MAX_WIDTH, 0.0)
	panel.add_child(label)
	return panel


func _free_line(line: Dictionary) -> void:
	_discard(line["panel"] as Node)


func _drop(speaker: Variant) -> void:
	var entry: Dictionary = _speakers.get(speaker, {}) as Dictionary
	_speakers.erase(speaker)
	if not entry.is_empty():
		_discard(entry["box"] as Node)


## Out of the layout at once (so sizes and counts are right this frame), freed at the frame's end.
func _discard(node: Node) -> void:
	if not is_instance_valid(node):
		return
	if node.get_parent() != null:
		node.get_parent().remove_child(node)
	node.queue_free()


## The speaker whose last line is oldest.
func _quietest() -> Variant:
	var pick: Variant = null
	var oldest: int = 0
	for speaker: Variant in _speakers.keys():
		var said: int = int((_speakers[speaker] as Dictionary)["said"])
		if pick == null or said < oldest:
			pick = speaker
			oldest = said
	return pick
