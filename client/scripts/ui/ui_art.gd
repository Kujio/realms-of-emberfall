## The UI's drawn art (Phase 26): the display font and the framed textures from tools/gen_font.py and
## tools/gen_ui.py, loaded once and shared. Frames are drawn at twice their size in the UI, so each becomes
## a texture reporting half its pixel size: sharp when the 1280x720 UI is scaled up to 1440p or 4K.
extends RefCounted

const FONT_PATH: String = "res://assets/fonts/emberfall_display.ttf"
const ART_DIR: String = "res://assets/ui/"
const MANIFEST: String = "res://data/ui_frames.json"
## A window's smallest content margin: clear of the inner edge of its frame's gold ring.
const WINDOW_MIN_MARGIN: float = 8.0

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
	s.texture_margin_bottom = tm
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
	var f: StyleBoxTexture = frame("panel")
	if f == null:
		return fallback
	if fallback != null:
		for side: int in [SIDE_LEFT, SIDE_TOP, SIDE_RIGHT, SIDE_BOTTOM]:
			var m: float = fallback.get_content_margin(side as Side)
			if m >= 0.0:
				f.set_content_margin(side as Side, maxf(m, WINDOW_MIN_MARGIN))
	return f
