## Which icon (res://assets/icons/<name>.svg, tools/gen_icons.py) and tint a spell, ability or item
## shows (Phase 9). Spells and abilities pick by type (songs get the note) and tint by resist school;
## items pick by kind, slot or weapon skill and tint by category, and the caller frames them by rarity
## (GameTheme.RARITY). Anything unknown falls back to a neutral icon, so new content needs no art.
## Phase 22: an icon is composed for each spell and item from res://data/icon_glyphs.json (tools/gen_icons.py):
## its glyph in its colour, a sigil in the corner (a spell's element, stat or kind of control; an item's proc,
## click or scroll spell), rank pips for a spell line, and a gem in an item's main stat colour. Each distinct
## icon is rasterised once and cached.
extends RefCounted

const Effects := preload("res://scripts/world/effects.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const Rules := preload("res://scripts/world/room_rules.gd")
const DIR: String = "res://assets/icons"
## Phase 86: a picture of each piece of furniture (tools/blender/furniture_icons.py), as "piece:N".
const PICTURES: String = "res://assets/homes/pictures.png"
const PICTURE_SIDE: int = 96
const PICTURE_COLUMNS: int = 10
const GLYPHS_PATH: String = "res://data/icon_glyphs.json"
const DARK: String = "#1a1418"
## Phase 22: each sigil's colour; the element sigils take the spell's school colour instead.
const SIGIL_TINT: Dictionary = {
	"blade": "#dfe6ee", "fang": "#ff5a6a", "cross": "#73ff8c", "shield": "#a8c4e8", "heart": "#ff5a5a", "wings": "#fff0b0",
	"fist": "#e8b07a", "droplet": "#6a9cff", "thorns": "#a8d86a", "eye": "#d8a8ff", "leaf": "#7ae07a", "boot": "#c89a6a",
	"ward": "#7ae8e8", "paw": "#e8c08a", "portal": "#a8b8ff", "shout": "#ff9a5a", "mask": "#c8c0d8", "stars": "#ffe680",
	"chain": "#b8c0c8", "swirl": "#ff99d9", "ghost": "#e8f0ff", "vine": "#7fbf5f", "sun": "#ffd84a", "box": "#d8b88a",
	"key": "#e8c45a", "crack": "#c0b8b0", "feather": "#f0f0ff", "spark": "#ffe6a0",
}
const ELEMENT_SIGILS: Array[String] = ["flame", "snow", "spark", "drop", "skull"]
const SCHOOL_SIGIL: Dictionary = {"fire": "flame", "cold": "snow", "magic": "spark", "poison": "drop", "disease": "skull"}
## Phase 22: an item's gem, by its biggest stat.
const STAT_GEM: Dictionary = {
	"str": "#ff5a4a", "sta": "#ff9a3a", "agi": "#6ee06a", "dex": "#ffe04a", "wis": "#4ad8d0", "int": "#5a8cff", "cha": "#ff7ad0",
	"hp": "#ff4a6a", "mana": "#4a7aff",
}
## Phase 22: a weapon's glyph by the last word of its name, before falling back to its skill.
const WEAPON_WORD: Dictionary = {
	"shortsword": "shortsword", "longsword": "sword", "sword": "sword", "axe": "axe", "fang": "scimitar", "scimitar": "scimitar",
	"flameblade": "scimitar", "mace": "mace", "warhammer": "hammer", "staff": "staff", "maul": "maul", "dagger": "dagger",
	"rapier": "rapier", "longbow": "longbow", "shortbow": "bow", "recurve": "recurve", "bow": "bow", "greatsword": "greatsword",
	"greataxe": "greataxe", "spear": "spear", "handwraps": "handwraps", "axes": "throwing_axe",
}

const SPELL_ICON: Dictionary = {
	"nuke": "nuke", "heal": "heal", "hot": "hot", "dot": "dot", "buff": "buff", "debuff": "debuff", "cc": "cc",
	"pet": "pet", "utility": "utility", "passive": "passive", "discipline": "discipline",
}
const WEAPON_ICON: Dictionary = {
	"1h_slash": "sword", "2h_slash": "axe", "1h_pierce": "dagger", "2h_pierce": "spear", "1h_blunt": "mace",
	"2h_blunt": "hammer", "archery": "bow", "hand_to_hand": "fist", "throwing": "throwing",
}
## Item tints by icon: metal grey, leather brown, cloth ivory, wood, gold for jewellery, and so on.
const ITEM_TINT: Dictionary = {
	"sword": "#cfd6de", "axe": "#cfd6de", "dagger": "#cfd6de", "spear": "#cfd6de", "mace": "#b8bec6", "hammer": "#b8bec6",
	"bow": "#c79a62", "staff": "#c79a62", "fist": "#d9b48a", "throwing": "#cfd6de", "arrow": "#c79a62",
	"shield": "#b0b8c4", "ring": "#e8c45a", "neck": "#e8c45a", "potion": "#ff6b6b", "food": "#d9a066", "bandage": "#f0ead8",
	"scroll": "#f0e2c0", "bag": "#b0865a", "gem": "#9fd8ff", "key": "#e8c45a", "coin": "#e8c45a",
}
const ARMOR_TINT: Dictionary = {"cloth": "#e6dcc8", "leather": "#b8875a", "chain": "#c4ccd4", "plate": "#dfe6ee"}

static var _tex: Dictionary = {}
static var _glyphs: Dictionary = {}
static var _composed: Dictionary = {}


static func texture(name: String) -> Texture2D:
	if not _tex.has(name) and name.begins_with("piece:"):
		var sheet: Texture2D = load(PICTURES) as Texture2D if ResourceLoader.exists(PICTURES) else null
		var n: int = int(name.trim_prefix("piece:"))
		var one: AtlasTexture = AtlasTexture.new()
		one.atlas = sheet
		one.region = Rect2(n % PICTURE_COLUMNS * PICTURE_SIDE, n / PICTURE_COLUMNS * PICTURE_SIDE, PICTURE_SIDE, PICTURE_SIDE)
		_tex[name] = one if sheet != null else null
	if not _tex.has(name):
		var path: String = DIR.path_join(name + ".svg")
		_tex[name] = load(path) as Texture2D if ResourceLoader.exists(path) else null
	return _tex[name] as Texture2D


## An icon filling `parent` (inset by `margin`), drawn under the parent's labels; hidden until set.
static func make(parent: Control, margin: float) -> TextureRect:
	var t: TextureRect = TextureRect.new()
	t.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	t.offset_left = margin
	t.offset_top = margin
	t.offset_right = -margin
	t.offset_bottom = -margin
	t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	t.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	t.mouse_filter = Control.MOUSE_FILTER_IGNORE
	t.visible = false
	parent.add_child(t)
	parent.move_child(t, 0)
	return t


## Shows icon [name, tint] or [name, tint, extras] (or hides it for []); `dim` greys it (locked or unusable).
static func show(t: TextureRect, icon: Array, dim: bool = false) -> void:
	if icon.is_empty() or texture(str(icon[0])) == null:
		t.visible = false
		return
	var own: Texture2D = composed(icon) if icon.size() > 2 else null
	if own != null:  # the colours are in the picture
		t.texture = own
		t.modulate = Color(0.45, 0.45, 0.45) if dim else Color.WHITE
	else:
		t.texture = texture(str(icon[0]))
		var c: Color = icon[1] as Color
		t.modulate = Color(0.45, 0.45, 0.45) if dim else c
	t.visible = true


static func glyphs() -> Dictionary:
	if _glyphs.is_empty():
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(GLYPHS_PATH))
		_glyphs = parsed if parsed is Dictionary else {"icons": {}, "sigils": {}}
	return _glyphs


static func _hex(c: Color) -> String:
	return "#" + c.to_html(false)


## Phase 22: the SVG of icon [name, tint, extras] (extras: sigil, sigil_color, rank, gem), or "" for an unknown glyph.
static func compose_svg(icon: Array) -> String:
	var main: String = str((glyphs().get("icons", {}) as Dictionary).get(str(icon[0]), ""))
	if main == "":
		return ""
	var tint: String = _hex(icon[1] as Color)
	var extras: Dictionary = icon[2] as Dictionary if icon.size() > 2 and icon[2] is Dictionary else {}
	var out: String = '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">\n'
	out += '<g fill="' + tint + '" stroke="' + DARK + '" stroke-width="2.5" stroke-linejoin="round">\n'
	out += main.replace("%FILL%", tint) + "\n</g>\n"
	var sigil: String = str((glyphs().get("sigils", {}) as Dictionary).get(str(extras.get("sigil", "")), ""))
	if sigil != "":
		var sc: String = _hex(Color(str(extras.get("sigil_color", "#ffffff"))))
		out += '<circle cx="50" cy="50" r="14" fill="' + DARK + '" fill-opacity="0.85"/>\n'
		out += '<g transform="translate(38 38) scale(0.375)" fill="' + sc + '" stroke="' + DARK + '" stroke-width="3" stroke-linejoin="round">\n'
		out += sigil.replace("%FILL%", sc) + "\n</g>\n"
	for i: int in range(mini(int(extras.get("rank", 0)), 5)):
		out += '<circle cx="' + str(6 + i * 8) + '" cy="6" r="3.2" fill="#ffd860" stroke="' + DARK + '" stroke-width="1.5"/>\n'
	if extras.has("gem"):
		out += '<path d="M54 2 L61 9 L54 16 L47 9 Z" fill="' + _hex(Color(str(extras["gem"]))) + '" stroke="' + DARK + '" stroke-width="1.8"/>\n'
	return out + "</svg>\n"


## Phase 22: icon [name, tint, extras] drawn once at twice the size it is shown (crisp on large slots), then cached.
static func composed(icon: Array) -> Texture2D:
	var key: String = str(icon[0]) + "|" + _hex(icon[1] as Color) + "|" + JSON.stringify(icon[2] if icon.size() > 2 else {}, "", true)
	if not _composed.has(key):
		var tex: Texture2D = null
		var text: String = compose_svg(icon)
		if text != "":
			var img: Image = Image.new()
			if img.load_svg_from_string(text, 2.0) == OK:
				tex = ImageTexture.create_from_image(img)
		_composed[key] = tex
	return _composed[key] as Texture2D


## The sigil and its colour for an element (a spell's school), as a spell's or a proc's mark.
static func _element(school: String) -> Array:
	var sig: String = str(SCHOOL_SIGIL.get(school, "spark"))
	var sch: int = maxi(Effects.SCHOOLS.find(school), 0)
	return [sig, _hex(Effects.school_color(sch).lightened(0.2)) if school != "none" else str(SIGIL_TINT["spark"])]


## [icon name, tint] for a spell or ability by its name (as combat events and the spellbook show it);
## [] for a name that is neither ("Attack", an empty gem).
static func for_spell(spell_name: String, school: int = -1) -> Array:
	var info: Variant = (Effects.data().get("by_name", {}) as Dictionary).get(spell_name)
	if info == null:
		return ["sword", Color("#e8dcc0")] if spell_name == "Attack" else []
	var icon: String = "utility"
	var sch: int = school
	var extras: Dictionary = {}
	if info is Dictionary:
		var d: Dictionary = info as Dictionary
		icon = "song" if bool(d.get("song", false)) else str(SPELL_ICON.get(str(d.get("type", "")), "utility"))
		if sch < 0:
			sch = Effects.SCHOOLS.find(str(d.get("school", "none")))
		extras = _spell_marks(d)
	return [icon, Effects.school_color(maxi(sch, 0)).lightened(0.15), extras]


## Phase 22: a spell's sigil (in its school's colour for an element) and its rank in its line.
static func _spell_marks(d: Dictionary) -> Dictionary:
	var sigil: String = str(d.get("sigil", ""))
	if sigil == "":
		return {}
	var out: Dictionary = {"sigil": sigil, "sigil_color": str(SIGIL_TINT.get(sigil, "#ffffff"))}
	if sigil in ELEMENT_SIGILS:
		out["sigil_color"] = _element(str(d.get("school", "none")))[1]
	if d.has("line"):
		out["rank"] = int(d.get("rank", 1))
	return out


## [icon name, tint] for an item's display data (ItemDb).
static func for_item(item: Dictionary) -> Array:
	var kind: String = str(item.get("kind", ""))
	var id: String = str(item.get("id", ""))
	var slots: Array = item.get("slots", []) as Array
	var icon: String = "gem"
	match kind:
		"weapon":
			var word: String = str(item.get("name", "")).get_slice(" ", str(item.get("name", "")).get_slice_count(" ") - 1).to_lower()
			var base: String = "staff" if id.contains("staff") else str(WEAPON_ICON.get(str(item.get("weapon", "")), "sword"))
			icon = str(WEAPON_WORD.get(word, base))
			# A named variant (longbow, maul) keeps its category's colour (wood for bows, metal for blades).
			return [icon, Color(str(ITEM_TINT.get(icon, ITEM_TINT.get(base, "#d8d2c4")))), item_marks(item)]
		"shield":
			icon = "shield"
		"armor":
			var slot: String = str(slots[0]) if not slots.is_empty() else "chest"
			icon = {"wrist": "arms", "head": "head", "face": "face", "chest": "chest", "shoulders": "shoulders", "back": "back",
				"arms": "arms", "hands": "hands", "waist": "waist", "legs": "legs", "feet": "feet"}.get(slot, "chest")
			return [icon, Color(str(ARMOR_TINT.get(str(item.get("armor", "")), "#d8d2c4"))), item_marks(item)]
		"jewelry":
			icon = "neck" if slots.has("neck") else "ring"
		"consumable":
			icon = "bandage" if id.contains("bandage") else ("potion" if id.contains("draught") or id.contains("potion") or id.contains("elixir") or id.contains("tonic") else "food")
		"scroll":  # Phase 22: tinted and marked by the spell it teaches
			var spell: Array = for_spell(str(item.get("name", "")).trim_prefix("Spell: ").trim_prefix("Song: "))
			if spell.size() > 2:
				return ["scroll", (spell[1] as Color).lerp(Color("#f0e2c0"), 0.45), spell[2]]
			icon = "scroll"
		"book":  # Phase 16: a recipe book, the scroll drawn in leather
			return ["scroll", Color("#b07a48")]
		"bag":
			icon = "bag"
		"ammo":
			icon = "arrow"
		"quest":
			icon = "key"
		"keepsake":  # Phase 63: a trinket on a cord, coloured by what it adds
			var adds: Dictionary = item.get("keepsake", {}) as Dictionary
			return ["neck", Color("#7fd08a") if adds.has("heal") else (Color("#e08a5c") if adds.has("damage") else Color("#9db8e0")), {}]
		"furniture":  # Phase 86
			if Rules.order_of(id) >= 0:
				return ["piece:%d" % Rules.order_of(id), Color.WHITE]
		"mount":  # Phase 33
			return ["pet", Color("#c89a64"), {"sigil": "boot", "sigil_color": "#f0e2c0"}]
		_:
			icon = "gem"
	return [icon, Color(str(ITEM_TINT.get(icon, "#d8d2c4"))), item_marks(item)]


## Phase 22: an item's marks: a gem in its biggest stat's colour, and a sigil for its proc (the element) or its
## click effect.
static func item_marks(item: Dictionary) -> Dictionary:
	var out: Dictionary = {}
	var best: String = ""
	var most: float = 0.0
	var stats: Dictionary = item.get("stats", {}) as Dictionary if item.get("stats") is Dictionary else {}
	for k: String in stats.keys():
		if STAT_GEM.has(k) and float(stats[k]) > most:
			best = k
			most = float(stats[k])
	for k: String in ["hp", "mana"]:  # jewellery and caster gear carry these at the top level
		if best == "" and float(item.get(k, 0)) > 0.0:
			best = k
	if best != "":
		out["gem"] = STAT_GEM[best]
	var proc: Variant = item.get("proc")
	var click: Variant = item.get("click")
	if proc is Dictionary:  # a proc shows its element
		var el: Array = _element(str(ItemDb.effect(str((proc as Dictionary).get("effect", ""))).get("school", "none")))
		out["sigil"] = el[0]
		out["sigil_color"] = el[1]
	elif click is Dictionary and str(item.get("kind", "")) != "consumable":  # a clicky shows what it does
		var fx: Dictionary = ItemDb.effect(str((click as Dictionary).get("effect", "")))
		var t: String = str(fx.get("type", ""))
		var sig: String = "cross" if t in ["heal", "hot"] else ("wings" if t == "buff" else "spark")
		if t in ["damage", "dot"]:
			var el: Array = _element(str(fx.get("school", "none")))
			out["sigil"] = el[0]
			out["sigil_color"] = el[1]
		else:
			out["sigil"] = sig
			out["sigil_color"] = SIGIL_TINT[sig]
	return out
