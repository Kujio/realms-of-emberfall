## The game's UI theme (Phase 9): one palette and one set of frames for every window, panel, button,
## field, bar, tab, list, tooltip and scrollbar, applied to the whole window at start-up (main.gd), so
## controls built in code look alike without per-widget styling. Frames are StyleBoxFlat (drawn
## borders and corners), which stay crisp at any size: the UI scales with the window (project.godot
## stretches canvas items from a 1280x720 base), so 1080p, 1440p and 4K all get the same layout.
## Phase 26: panels, windows, tooltips, buttons and fields are drawn frames (tools/gen_ui.py, nine-slice
## textures at twice their size) over these flat ones, which stay as the fallback; window titles are set
## in the display font (tools/gen_font.py). Phase 27: tabs are drawn too.
extends RefCounted

const UIArt := preload("res://scripts/ui/ui_art.gd")

# Palette: deep plum-charcoal panels, bronze frames, gold accents, ivory text.
const BG: Color = Color("#17121b")
const BG_SOFT: Color = Color("#221a28")
const FRAME: Color = Color("#7a6440")
const FRAME_LIT: Color = Color("#c9a45a")
const GOLD: Color = Color("#e0b850")
const TEXT: Color = Color("#efe6d2")
const MUTED: Color = Color("#a99f8c")
const DISABLED: Color = Color("#6b6358")
## Rarity frame colours (item borders), shared with item tooltips.
const RARITY: Dictionary = {
	"common": Color("#d8d2c4"), "uncommon": Color("#5fd36a"), "rare": Color("#5c9cff"), "epic": Color("#c07cff"),
}


static func _box(bg: Color, border: Color, width: int, radius: int, pad: float = 6.0) -> StyleBoxFlat:
	var s: StyleBoxFlat = StyleBoxFlat.new()
	s.bg_color = bg
	s.border_color = border
	s.set_border_width_all(width)
	s.set_corner_radius_all(radius)
	s.set_content_margin_all(pad)
	s.anti_aliasing = true
	return s


## Builds the theme and makes it the game's look everywhere. A theme only passes down through Control and
## Window parents, and the screens and HUD sit on CanvasLayers, so it is merged into the default theme
## every control falls back on (Phase 26; before, those controls drew Godot's default look), as well as
## set on the root window.
static func install(tree: SceneTree) -> Theme:
	var t: Theme = build()
	ThemeDB.get_default_theme().merge_with(t)
	tree.root.theme = t
	return t


static func build() -> Theme:
	var t: Theme = Theme.new()
	t.default_font_size = 14
	# Panels and windows: a dark field in a bronze frame, with a soft shadow.
	var panel: StyleBoxFlat = _box(Color(BG, 0.94), FRAME, 2, 6, 8.0)
	panel.shadow_color = Color(0, 0, 0, 0.45)
	panel.shadow_size = 6
	for type: String in ["PanelContainer", "Panel"]:
		t.set_stylebox("panel", type, panel)
	t.set_stylebox("panel", "PopupPanel", panel)
	t.set_stylebox("panel", "PopupMenu", panel)
	var win: StyleBoxFlat = panel.duplicate() as StyleBoxFlat
	win.expand_margin_top = 26
	win.border_width_top = 26
	win.border_color = FRAME
	t.set_stylebox("embedded_border", "Window", win)
	t.set_stylebox("embedded_unfocused_border", "Window", win)
	t.set_color("title_color", "Window", GOLD)
	t.set_stylebox("panel", "AcceptDialog", panel)
	t.set_stylebox("panel", "TooltipPanel", _box(Color(BG_SOFT, 0.97), FRAME_LIT, 1, 4, 7.0))
	t.set_color("font_color", "TooltipLabel", TEXT)
	# Text.
	for type: String in ["Label", "RichTextLabel", "CheckBox", "CheckButton", "LinkButton"]:
		t.set_color("font_color", type, TEXT)
	t.set_color("default_color", "RichTextLabel", TEXT)
	t.set_color("font_outline_color", "Label", Color(0, 0, 0, 0.85))
	# Buttons: raised bronze-edged plates, gold when hovered, sunk when pressed.
	t.set_stylebox("normal", "Button", _box(BG_SOFT, FRAME, 2, 5, 6.0))
	t.set_stylebox("hover", "Button", _box(BG_SOFT.lightened(0.08), FRAME_LIT, 2, 5, 6.0))
	t.set_stylebox("pressed", "Button", _box(BG.darkened(0.2), GOLD, 2, 5, 6.0))
	t.set_stylebox("disabled", "Button", _box(Color(BG, 0.7), DISABLED, 1, 5, 6.0))
	t.set_stylebox("focus", "Button", _box(Color(0, 0, 0, 0), GOLD, 1, 5, 6.0))
	t.set_color("font_color", "Button", TEXT)
	t.set_color("font_hover_color", "Button", GOLD.lightened(0.25))
	t.set_color("font_pressed_color", "Button", GOLD)
	t.set_color("font_disabled_color", "Button", DISABLED)
	for state: String in ["normal", "hover", "pressed", "disabled", "focus"]:
		t.set_stylebox(state, "OptionButton", t.get_stylebox(state, "Button"))
	t.set_color("font_color", "OptionButton", TEXT)
	# Fields.
	var field: StyleBoxFlat = _box(Color("#0e0b10"), FRAME.darkened(0.2), 1, 4, 6.0)
	t.set_stylebox("normal", "LineEdit", field)
	t.set_stylebox("focus", "LineEdit", _box(Color(0, 0, 0, 0), GOLD, 1, 4, 6.0))
	t.set_stylebox("read_only", "LineEdit", field)
	t.set_color("font_color", "LineEdit", TEXT)
	t.set_color("font_placeholder_color", "LineEdit", MUTED)
	t.set_color("caret_color", "LineEdit", GOLD)
	t.set_stylebox("normal", "TextEdit", field)
	# Bars: dark troughs; each bar sets its own fill colour (health red, mana blue, ...).
	t.set_stylebox("background", "ProgressBar", _box(Color("#0b090d", 0.9), FRAME.darkened(0.3), 1, 3, 0.0))
	t.set_stylebox("fill", "ProgressBar", _box(GOLD.darkened(0.2), Color(0, 0, 0, 0), 0, 3, 0.0))
	t.set_color("font_color", "ProgressBar", TEXT)
	# Tabs.
	t.set_stylebox("tab_selected", "TabBar", _box(BG_SOFT, FRAME_LIT, 1, 4, 6.0))
	t.set_stylebox("tab_unselected", "TabBar", _box(Color(BG, 0.9), FRAME.darkened(0.3), 1, 4, 6.0))
	t.set_stylebox("tab_hovered", "TabBar", _box(BG_SOFT.lightened(0.05), FRAME_LIT, 1, 4, 6.0))
	t.set_color("font_selected_color", "TabBar", GOLD)
	t.set_color("font_unselected_color", "TabBar", MUTED)
	t.set_color("font_hovered_color", "TabBar", TEXT)
	for k: String in ["tab_selected", "tab_unselected", "tab_hovered"]:
		t.set_stylebox(k, "TabContainer", t.get_stylebox(k, "TabBar"))
	t.set_stylebox("panel", "TabContainer", panel)
	t.set_color("font_selected_color", "TabContainer", GOLD)
	t.set_color("font_unselected_color", "TabContainer", MUTED)
	# Lists and trees.
	t.set_stylebox("panel", "ItemList", field)
	t.set_stylebox("selected", "ItemList", _box(Color(GOLD, 0.25), Color(0, 0, 0, 0), 0, 3, 2.0))
	t.set_stylebox("selected_focus", "ItemList", _box(Color(GOLD, 0.3), GOLD, 1, 3, 2.0))
	t.set_color("font_color", "ItemList", TEXT)
	t.set_stylebox("panel", "Tree", field)
	# Scrollbars: slim bronze grabbers.
	for type: String in ["VScrollBar", "HScrollBar"]:
		var styles: Dictionary = {"scroll": Color(0, 0, 0, 0.25), "grabber": FRAME, "grabber_highlight": FRAME_LIT, "grabber_pressed": GOLD}
		for key: String in styles.keys():
			var b: StyleBoxFlat = _box(styles[key] as Color, Color(0, 0, 0, 0), 0, 4, 0.0)
			# The bar's thickness comes from these margins across it (8 px).
			if type == "VScrollBar":
				b.content_margin_left = 4.0
				b.content_margin_right = 4.0
			else:
				b.content_margin_top = 4.0
				b.content_margin_bottom = 4.0
			t.set_stylebox(key, type, b)
	# Sliders (the settings window).
	t.set_stylebox("slider", "HSlider", _box(Color("#0b090d"), FRAME.darkened(0.3), 1, 3, 0.0))
	t.set_stylebox("grabber_area", "HSlider", _box(FRAME, Color(0, 0, 0, 0), 0, 3, 0.0))
	t.set_stylebox("grabber_area_highlight", "HSlider", _box(FRAME_LIT, Color(0, 0, 0, 0), 0, 3, 0.0))
	_tick_boxes(t)
	_apply_frames(t)
	return t


## Phase 64: tick boxes in our own colours. Godot's empty box is a dark, see-through square, made for its light grey
## panels: on ours nobody could see that there was anything to tick.
static func _tick_boxes(t: Theme) -> void:
	for on: bool in [false, true]:
		for off: bool in [false, true]:
			var icon: Texture2D = tick_box(on, off)
			var state: String = ("checked" if on else "unchecked") + ("_disabled" if off else "")
			t.set_icon(state, "CheckBox", icon)
			t.set_icon(state, "PopupMenu", icon)


## A box 16 px across (drawn at twice that, like the frames), with a gold tick or without.
static func tick_box(ticked: bool, disabled: bool) -> Texture2D:
	const SIZE: int = 32
	var edge: Color = DISABLED if disabled else FRAME_LIT
	var img: Image = Image.create(SIZE, SIZE, false, Image.FORMAT_RGBA8)
	img.fill_rect(Rect2i(2, 2, 28, 28), edge)
	img.fill_rect(Rect2i(5, 5, 22, 22), Color("#0e0b10"))
	if ticked:
		var ink: Color = DISABLED if disabled else GOLD
		for i: int in 6:  # down to the corner, then up
			img.fill_rect(Rect2i(8 + i, 14 + i, 2, 5), ink)
		for i: int in 11:
			img.fill_rect(Rect2i(13 + i, 19 - i, 2, 5), ink)
	var tex: ImageTexture = ImageTexture.create_from_image(img)
	tex.set_size_override(Vector2i(SIZE / 2, SIZE / 2))
	return tex


## The drawn frames over the flat styleboxes, each only where its art loaded.
static func _apply_frames(t: Theme) -> void:
	var panel: StyleBoxTexture = UIArt.frame("panel")
	if panel != null:
		for type: String in ["PanelContainer", "Panel", "PopupPanel", "PopupMenu", "AcceptDialog"]:
			t.set_stylebox("panel", type, panel)
	var win: StyleBoxTexture = UIArt.frame("window")
	if win != null:
		t.set_stylebox("embedded_border", "Window", win)
		var unfocused: StyleBoxTexture = win.duplicate() as StyleBoxTexture
		unfocused.modulate_color = Color(0.82, 0.8, 0.82)
		t.set_stylebox("embedded_unfocused_border", "Window", unfocused)
		t.set_constant("title_height", "Window", UIArt.title_height())
	t.set_font("title_font", "Window", UIArt.display_font())
	t.set_font_size("title_font_size", "Window", 17)
	t.set_color("title_outline_modulate", "Window", Color(0.05, 0.03, 0.02, 0.9))
	t.set_constant("title_outline_size", "Window", 3)
	var tip: StyleBoxTexture = UIArt.frame("tooltip")
	if tip != null:
		t.set_stylebox("panel", "TooltipPanel", tip)
	for state: String in ["normal", "hover", "pressed", "disabled"]:
		var b: StyleBoxTexture = UIArt.frame("button_" + state)
		if b != null:
			t.set_stylebox(state, "Button", b)
			t.set_stylebox(state, "OptionButton", b)
	# Tabs (Phase 27): drawn tabs, open at the bottom onto their panel.
	for k: String in ["tab_selected", "tab_unselected", "tab_hovered"]:
		var tab: StyleBoxTexture = UIArt.frame(k)
		if tab != null:
			t.set_stylebox(k, "TabBar", tab)
			t.set_stylebox(k, "TabContainer", tab)
	var field: StyleBoxTexture = UIArt.frame("field")
	if field != null:
		for state: String in ["normal", "read_only"]:
			t.set_stylebox(state, "LineEdit", field)
		t.set_stylebox("normal", "TextEdit", field)
		t.set_stylebox("panel", "ItemList", field)
		t.set_stylebox("panel", "Tree", field)
