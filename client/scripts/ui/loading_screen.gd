## Full-screen loading overlay (Phase 8), shown while a world is being entered or a zone line crossed.
## Sits on its own canvas layer above everything; main.gd shows and hides it.
## Phase 26: over the dimmed backdrop, the zone's name in the display font under a gold ornament, what
## kind of place it is and its levels once known, a turning rune circle and a tip.
extends CanvasLayer

const UI := preload("res://scripts/ui/ui.gd")
const UIArt := preload("res://scripts/ui/ui_art.gd")
const Backdrop := preload("res://scripts/ui/backdrop.gd")
const RUNES: String = "res://assets/fx/runes.png"
const KINDS: Dictionary = {"hub": "City", "dungeon": "Dungeon", "outdoor": "Wilds", "test": "Proving ground"}
const TIPS: Array[String] = [
	"Sit ({sit}) between fights: you regain health and mana far faster.",
	"Consider ({consider}) a foe before you fight it. Red means run.",
	"Your corpse keeps your gear for an hour. Only you can loot it.",
	"Grouped, everyone near the kill shares the experience, with a bonus for each member.",
	"{target_next} cycles targets; {target_self} targets yourself, {group_1} to {group_5} your group.",
	"Spells are learned from scrolls and memorized into your gem slots.",
	"Bind yourself near a city: it is where you return after a defeat.",
	"Keys can be rebound under Settings, Keys.",
	"Roads lead from every gateway to the heart of a zone: follow them when lost.",
	"With no quest in hand, the list at the side says who has work that suits you.",
	"Each city has a drill yard, with straw dummies that never hit back.",
	"Night falls every hour or so of real time; lamps light the cities after dark.",
]

var backdrop: Control
var _title: Label
var _sub: Label
var _tip: Label
var _dots: Label
var _runes: TextureRect
var _t: float = 0.0
var showing: bool = false


func _ready() -> void:
	layer = 100
	visible = false
	var root: Control = Control.new()
	root.set_anchors_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_STOP  # nothing underneath is clickable while loading
	add_child(root)
	backdrop = Backdrop.new()
	root.add_child(backdrop)
	backdrop.set("dim", 0.45)
	var center: CenterContainer = CenterContainer.new()
	center.set_anchors_preset(Control.PRESET_FULL_RECT)
	center.mouse_filter = Control.MOUSE_FILTER_IGNORE
	root.add_child(center)
	var box: VBoxContainer = VBoxContainer.new()
	box.add_theme_constant_override("separation", 10)
	box.custom_minimum_size = Vector2(640, 0)
	center.add_child(box)
	_title = UI.title(box, "Entering the world", 46)
	UIArt.ornament(box, 380.0)
	_sub = UI.label(box, "")
	_sub.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	UIArt.style_heading(_sub, 18, Color("#d9c9a8"))
	var spin: CenterContainer = CenterContainer.new()
	spin.custom_minimum_size = Vector2(0, 96)
	box.add_child(spin)
	_runes = TextureRect.new()
	_runes.texture = load(RUNES) if ResourceLoader.exists(RUNES) else null
	_runes.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	_runes.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	_runes.custom_minimum_size = Vector2(72, 72)
	_runes.pivot_offset = Vector2(36, 36)
	_runes.modulate = Color(1.0, 0.72, 0.35, 0.85)
	_runes.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	var add: CanvasItemMaterial = CanvasItemMaterial.new()
	add.blend_mode = CanvasItemMaterial.BLEND_MODE_ADD
	_runes.material = add
	spin.add_child(_runes)
	_dots = UI.label(box, "")
	_dots.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_dots.add_theme_color_override("font_color", Color("#a99f8c"))
	_tip = UI.label(box, "")
	_tip.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_tip.add_theme_color_override("font_color", Color("#efe6d2"))


func show_loading(zone_name: String) -> void:
	set_zone(zone_name)
	_tip.text = "Tip: " + Keybinds.fill(TIPS[randi() % TIPS.size()], get_node(^"/root/Settings").get("binds"))
	visible = true
	showing = true


## The zone's name, and once the server has said, what kind of place it is and its levels.
func set_zone(zone_name: String, info: Dictionary = {}) -> void:
	_title.text = zone_name if zone_name != "" else "Entering the world"
	_sub.text = subtitle(info)


static func subtitle(info: Dictionary) -> String:
	if str(info.get("hall", "")) != "":  # Phase 77
		return "Guild hall"
	if str(info.get("home", "")) != "":  # Phase 86
		return "Home"
	if str(info.get("delve", "")) != "":  # Phase 66
		return "Delve  -  level %d%s" % [int(info.get("level_min", 1)), ", and dark" if bool(info.get("dark", false)) else ""]
	var kind: String = str(KINDS.get(str(info.get("zone_kind", "")), ""))
	if kind == "":
		return "Entering"
	return "%s  -  levels %d to %d" % [kind, int(info.get("level_min", 1)), int(info.get("level_max", 60))]


func hide_loading() -> void:
	visible = false
	showing = false


func title_text() -> String:
	return _title.text


func _process(delta: float) -> void:
	if not visible:
		return
	_t += delta
	_runes.rotation = _t * 0.6
	_dots.text = "Loading" + ".".repeat(1 + int(_t * 2.0) % 3)
