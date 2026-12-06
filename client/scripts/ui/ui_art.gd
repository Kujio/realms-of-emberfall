## The UI's drawn art (Phase 26): the display font and the framed textures from tools/gen_font.py and
## tools/gen_ui.py, loaded once and shared. Phase 27 adds the HUD's: a lighter frame, bars tinted to their
## colour, hotbar slots and spell gem sockets, the con jewel and the minimap's bezel. Frames are drawn at twice their size in the UI, so each becomes
## a texture reporting half its pixel size: sharp when the 1280x720 UI is scaled up to 1440p or 4K.
extends RefCounted

const FONT_PATH: String = "res://assets/fonts/emberfall_display.ttf"
const ART_DIR: String = "res://assets/ui/"
const MANIFEST: String = "res://data/ui_frames.json"
## A window's smallest content margin: clear of the inner edge of its frame's gold ring.
const WINDOW_MIN_MARGIN: float = 8.0
## A HUD panel's smallest content margin, clear of the hud frame's ring.
const HUD_MIN_MARGIN: float = 6.0

static var _font: Font = null
static var _manifest: Dictionary = {}
static var _textures: Dictionary = {}


## The display font: Roman capitals with small capitals for lowercase, letter-spaced a little, falling back
## to the default font for anything it does not draw (accents, symbols).
static func display_font() -> Font:
	if _font == null:
		var v: FontVariation = FontVariation.new()
		var base: Font = load(FONT_PATH) as Font
		v.base_font = base if base != null else ThemeDB.fallback_font
		v.spacing_glyph = 1
		v.fallbacks = [ThemeDB.fallback_font]
		_font = v
	return _font


static func manifest() -> Dictionary:
	if _manifest.is_empty():
		var f: FileAccess = FileAccess.open(MANIFEST, FileAccess.READ)
		if f != null:
			var parsed: Variant = JSON.parse_string(f.get_as_text())
			if parsed is Dictionary:
				_manifest = parsed as Dictionary
	return _manifest


## A drawn image as a texture half its pixel size (null if missing).
static func texture(name: String) -> Texture2D:
	if _textures.has(name):
		return _textures[name] as Texture2D
	var res: Resource = load(ART_DIR + name + ".png") if ResourceLoader.exists(ART_DIR + name + ".png") else null
	var tex: Texture2D = null
	if res is Image:
		var img: Image = (res as Image).duplicate() as Image
		var size: Vector2i = img.get_size()
		img.generate_mipmaps()
		var it: ImageTexture = ImageTexture.create_from_image(img)
		it.set_size_override(Vector2i(maxi(1, size.x / 2), maxi(1, size.y / 2)))
		tex = it
	elif res is Texture2D:
		tex = res as Texture2D
	_textures[name] = tex
	return tex


## A frame's nine-slice stylebox (null when its art is missing, so the theme keeps its flat one).
## Margins come from ui_frames.json in UI pixels: texture (the corners kept whole), expand (how far the
## frame's shadow and ring reach outside the control) and content (the padding inside).
static func frame(name: String) -> StyleBoxTexture:
	var tex: Texture2D = texture(name)
	var frames: Dictionary = manifest().get("frames", {}) as Dictionary
	if tex == null or not frames.has(name):
		return null
	var m: Dictionary = frames[name] as Dictionary
	var s: StyleBoxTexture = StyleBoxTexture.new()
	s.texture = tex
	var tm: float = float(m.get("texture", 8))
	s.texture_margin_left = tm
	s.texture_margin_right = tm
	s.texture_margin_bottom = float(m.get("texture_bottom", tm))
	s.texture_margin_top = float(m.get("texture_top", tm))
	var ex: float = float(m.get("expand", 0))
	s.expand_margin_left = ex
	s.expand_margin_right = ex
	s.expand_margin_bottom = ex
	s.expand_margin_top = float(m.get("expand_top", ex))
	var cx: float = float(m.get("content_x", m.get("content", 6)))
	var cy: float = float(m.get("content_y", m.get("content", 6)))
	s.content_margin_left = cx
	s.content_margin_right = cx
	s.content_margin_top = cy
	s.content_margin_bottom = cy
	return s


## The window title band's height (the title is centred in it).
static func title_height() -> int:
	var frames: Dictionary = manifest().get("frames", {}) as Dictionary
	return int((frames.get("window", {}) as Dictionary).get("title_height", 30))


## A title in the display font: gold, with a dark outline and a soft glow behind it.
static func style_title(l: Label, size: int, color: Color = Color("#f0cf7a")) -> void:
	l.add_theme_font_override("font", display_font())
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", color)
	l.add_theme_color_override("font_outline_color", Color(0.06, 0.03, 0.02, 0.95))
	l.add_theme_constant_override("outline_size", maxi(3, size / 9))
	l.add_theme_color_override("font_shadow_color", Color(0.9, 0.45, 0.15, 0.28))
	l.add_theme_constant_override("shadow_outline_size", maxi(6, size / 3))
	l.add_theme_constant_override("shadow_offset_x", 0)
	l.add_theme_constant_override("shadow_offset_y", 0)


## The gold rule with its garnet lozenge, centred, `width` UI pixels wide (an ornament under titles).
static func ornament(parent: Control, width: float = 320.0) -> TextureRect:
	var r: TextureRect = TextureRect.new()
	r.name = "Ornament"
	r.texture = texture("rule")
	r.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	r.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	r.custom_minimum_size = Vector2(width, width * 24.0 / 360.0)
	r.size_flags_horizontal = Control.SIZE_SHRINK_CENTER
	r.mouse_filter = Control.MOUSE_FILTER_IGNORE
	r.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	parent.add_child(r)
	return r


## A smaller heading in the display font (a window's title): gold with a dark outline, no glow.
static func style_heading(l: Label, size: int = 17, color: Color = Color("#e9c873")) -> void:
	l.add_theme_font_override("font", display_font())
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", color)
	l.add_theme_color_override("font_outline_color", Color(0.05, 0.03, 0.02, 0.9))
	l.add_theme_constant_override("outline_size", 3)


## A game window's frame (inventory, spell book, social and world windows, crafting, settings): the drawn
## panel, or `fallback` when its art is missing.
##
## The window keeps the fallback's content margins (at least WINDOW_MIN_MARGIN, clear of the frame's gold
## ring), so its layout - sized to fit a 1280x720 screen - is the same with the art as without it.
static func window_style(fallback: StyleBox) -> StyleBox:
	return _framed("panel", fallback, WINDOW_MIN_MARGIN)


## A HUD panel's frame (Phase 27: the player, target and pet frames, the chat, the hotbar's tray): the
## lighter "hud" frame, keeping the fallback's margins (at least HUD_MIN_MARGIN) like window_style.
static func hud_style(fallback: StyleBox) -> StyleBox:
	return _framed("hud", fallback, HUD_MIN_MARGIN)


static func _framed(name: String, fallback: StyleBox, min_margin: float) -> StyleBox:
	var f: StyleBoxTexture = frame(name)
	if f == null:
		return fallback
	if fallback != null:
		for side: int in [SIDE_LEFT, SIDE_TOP, SIDE_RIGHT, SIDE_BOTTOM]:
			var m: float = fallback.get_content_margin(side as Side)
			if m >= 0.0:
				f.set_content_margin(side as Side, maxf(m, min_margin))
	return f


## Styles a bar (health, mana, endurance, experience, a cast): a sunken trough and a glossy fill tinted
## `fill`, or flat boxes in those colours when the art is missing. Returns the fill's stylebox, so a bar
## that changes colour (the cast bar) can retint it with set_bar_color().
static func style_bar(b: ProgressBar, fill: Color, trough: Color = Color(0.12, 0.1, 0.1)) -> StyleBox:
	var bg: StyleBox = frame("bar_trough")
	var fg: StyleBoxTexture = frame("bar_fill")
	if bg == null or fg == null:
		var flat_bg: StyleBoxFlat = StyleBoxFlat.new()
		flat_bg.bg_color = trough
		flat_bg.set_corner_radius_all(3)
		var flat_fg: StyleBoxFlat = StyleBoxFlat.new()
		flat_fg.bg_color = fill
		flat_fg.set_corner_radius_all(3)
		b.add_theme_stylebox_override("background", flat_bg)
		b.add_theme_stylebox_override("fill", flat_fg)
		return flat_fg
	fg.modulate_color = fill
	# A thin bar (a group member's, 7 pixels) keeps its ends' slices within its height.
	var h: float = b.custom_minimum_size.y
	if h > 0.0 and h < 8.0:
		for box: StyleBox in [bg, fg]:
			var t: StyleBoxTexture = box as StyleBoxTexture
			t.texture_margin_top = floorf(h / 2.0)
			t.texture_margin_bottom = floorf(h / 2.0)
	b.add_theme_stylebox_override("background", bg)
	b.add_theme_stylebox_override("fill", fg)
	return fg


## Retints a fill stylebox made by style_bar().
static func set_bar_color(fill_box: StyleBox, c: Color) -> void:
	if fill_box is StyleBoxTexture:
		(fill_box as StyleBoxTexture).modulate_color = c
	elif fill_box is StyleBoxFlat:
		(fill_box as StyleBoxFlat).bg_color = c


## Faint dividers across a bar at each 1/`parts` of its length (the experience bar's tenths).
static func add_ticks(b: ProgressBar, parts: int) -> Control:
	var ticks: Control = Control.new()
	ticks.name = "Ticks"
	ticks.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	ticks.mouse_filter = Control.MOUSE_FILTER_IGNORE
	ticks.draw.connect(func() -> void:
		var h: float = ticks.size.y
		for i: int in range(1, parts):
			var x: float = roundf(ticks.size.x * float(i) / float(parts))
			ticks.draw_line(Vector2(x, 2.0), Vector2(x, h - 2.0), Color(0.03, 0.02, 0.02, 0.7), 1.0)
			ticks.draw_line(Vector2(x + 1.0, 2.0), Vector2(x + 1.0, h - 2.0), Color(1.0, 0.9, 0.7, 0.12), 1.0))
	b.add_child(ticks)
	b.move_child(ticks, 0)  # under the bar's text
	return ticks


## A hotbar slot's socket, lit (a toggle that is on: auto-attack) or not; null when the art is missing.
static func slot_style(lit: bool) -> StyleBoxTexture:
	return frame("slot_lit" if lit else "slot")


## A round spell gem socket (null when the art is missing): the texture stretched over the gem.
static func gem_socket() -> StyleBoxTexture:
	var tex: Texture2D = texture("gem_socket")
	if tex == null:
		return null
	var s: StyleBoxTexture = StyleBoxTexture.new()
	s.texture = tex
	return s


## A jewel in a bronze setting, `size` UI pixels across, tinted by its self_modulate (the target's con).
static func jewel(parent: Control, size: float = 16.0) -> TextureRect:
	var gem: TextureRect = TextureRect.new()
	gem.name = "Jewel"
	gem.texture = texture("jewel")
	gem.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	gem.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	gem.custom_minimum_size = Vector2(size, size)
	gem.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	gem.mouse_filter = Control.MOUSE_FILTER_IGNORE
	gem.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	var setting: TextureRect = TextureRect.new()
	setting.name = "Bezel"
	setting.texture = texture("bezel")
	setting.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	setting.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	setting.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	setting.mouse_filter = Control.MOUSE_FILTER_IGNORE
	setting.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	gem.add_child(setting)
	parent.add_child(gem)
	return gem


## How wide the minimap's bezel is, in UI pixels (0 when its art is missing).
static func minimap_rim() -> float:
	if texture("minimap_frame") == null:
		return 0.0
	var frames: Dictionary = manifest().get("frames", {}) as Dictionary
	return float((frames.get("minimap_frame", {}) as Dictionary).get("rim", 10))
