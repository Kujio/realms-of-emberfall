## Phase 77: guild crests. A crest is one number of places in the lists of client/data/halls.json (server/src/game/halls.hpp): a
## pattern in two colours with a symbol on it. Drawn from a sheet that tools/gen_halls.py makes, cut to a shield (on cloaks, in
## windows) or to a banner (on the walls of a hall), and kept for the next who asks.
extends RefCounted

const DATA: String = "res://data/halls.json"
const SHEET: Texture2D = preload("res://assets/halls/crests.png")
const CELL: int = 128
const ACROSS: int = 8
## The cells of the sheet: the patterns first, then the shapes a crest is cut to, then the symbols.
const SHIELD: int = 16
const BANNER: int = 17
const SYMBOLS: int = 24
const THERE: int = 1 << 31
const KEEP: int = 200
## Where in the number each part is, and in which list: [name, shift, bits, list].
const PARTS: Array = [["pattern", 0, 4, "patterns"], ["symbol", 4, 6, "symbols"], ["field", 10, 4, "colours"], ["second", 14, 4, "colours"], ["mark", 18, 4, "colours"]]

static var _doc: Dictionary = {}
static var _kept: Dictionary = {}  # "crest:shape:height" -> ImageTexture
static var _sheet: Image = null


static func doc() -> Dictionary:
	if _doc.is_empty():
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(DATA))
		if parsed is Dictionary:
			_doc = parsed as Dictionary
		else:
			push_warning("crest: %s could not be read" % DATA)
			_doc = {"halls": [], "trophies": [], "crest": {"patterns": [], "symbols": [], "colours": []}}
	return _doc


static func list(key: String) -> Array:
	return (doc()["crest"] as Dictionary).get(key, []) as Array


static func pack(parts: Dictionary) -> int:
	var out: int = THERE
	for p: Array in PARTS:
		out |= (int(parts.get(p[0], 0)) & ((1 << int(p[2])) - 1)) << int(p[1])
	return out


static func unpack(crest: int) -> Dictionary:
	var out: Dictionary = {}
	for p: Array in PARTS:
		out[p[0]] = (crest >> int(p[1])) & ((1 << int(p[2])) - 1)
	return out


## Whether it can be drawn: there is one, and all it is made of is in our lists (a newer server's may not be).
static func known(crest: int) -> bool:
	if crest & THERE == 0:
		return false
	var c: Dictionary = unpack(crest)
	for p: Array in PARTS:
		if int(c[p[0]]) >= list(str(p[3])).size():
			return false
	return true


static func colour(at: int) -> Color:
	var all: Array = list("colours")
	return Color.html(str((all[at] as Array)[1])) if at >= 0 and at < all.size() else Color.GRAY


## The crest as a picture, or null when there is none to draw. `tall`: how high for its width (a banner's 2).
static func texture(crest: int, shape: int = SHIELD, tall: int = 1) -> ImageTexture:
	if not known(crest):
		return null
	var key: String = "%d:%d:%d" % [crest, shape, tall]
	if _kept.has(key):
		return _kept[key] as ImageTexture
	var c: Dictionary = unpack(crest)
	var img: Image = _drawn(colour(int(c["field"])), colour(int(c["second"])), int(c["pattern"]), int(c["symbol"]), colour(int(c["mark"])), shape, tall)
	if _kept.size() >= KEEP:
		_kept.clear()
	var out: ImageTexture = ImageTexture.create_from_image(img)
	_kept[key] = out
	return out


## A banner for those who have no crest: one colour with an edge of another.
static func plain_banner(field: Color, edge: Color) -> ImageTexture:
	return ImageTexture.create_from_image(_drawn(field, edge, 7, -1, edge, BANNER, 2))


static func _drawn(field: Color, second: Color, pattern: int, symbol: int, mark: Color, shape: int, tall: int) -> Image:
	var size: Vector2i = Vector2i(CELL, CELL * tall)
	var img: Image = _filled(size, field)
	var whole: Rect2i = Rect2i(Vector2i.ZERO, size)
	img.blend_rect_mask(_filled(size, second), _cell(pattern, size), whole, Vector2i.ZERO)
	if symbol >= 0:
		var side: int = CELL * 5 / 8 if shape == SHIELD else CELL * 13 / 16
		var at: Vector2i = Vector2i((CELL - side) / 2, CELL * 15 / 100 if shape == SHIELD else (size.y - side) / 2 - CELL / 16)
		# A dark line round the symbol, so that it is seen on whatever lies under it.
		var line: Color = field.darkened(0.65) if mark.get_luminance() > 0.12 else mark.lightened(0.55)
		var sign_: Image = _cell(SYMBOLS + symbol, Vector2i(side, side))
		var full: Rect2i = Rect2i(0, 0, side, side)
		var ink: Image = _filled(Vector2i(side, side), line)
		for d: Vector2i in [Vector2i(2, 0), Vector2i(-2, 0), Vector2i(0, 2), Vector2i(0, -2)]:
			img.blend_rect_mask(ink, sign_, full, at + d)
		img.blend_rect_mask(_filled(Vector2i(side, side), mark), sign_, full, at)
	var out: Image = _filled(size, Color(field, 0.0))
	out.blit_rect_mask(img, _cell(shape, size), whole, Vector2i.ZERO)
	out.generate_mipmaps()
	return out


static func _filled(size: Vector2i, c: Color) -> Image:
	var img: Image = Image.create_empty(size.x, size.y, false, Image.FORMAT_RGBA8)
	img.fill(c)
	return img


static func _cell(at: int, size: Vector2i) -> Image:
	if _sheet == null:
		var whole: Image = SHEET.get_image()
		if whole.is_compressed():
			whole.decompress()
		whole.convert(Image.FORMAT_RGBA8)
		whole.clear_mipmaps()
		_sheet = whole
	var img: Image = _sheet.get_region(Rect2i(at % ACROSS * CELL, at / ACROSS * CELL, CELL, CELL))
	if img.get_size() != size:
		img.resize(size.x, size.y, Image.INTERPOLATE_BILINEAR)
	return img
