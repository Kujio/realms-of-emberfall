extends Node3D
## Phase 50: what burns on a campfire prop (res://zones/props/campfire.tscn: stones, logs and coals). It follows the
## hour: by day the fire is let burn low, licks of flame over the coals and a thread of smoke that marks the camp from
## afar; toward dusk it is built up, and burns so till morning. SkyCycle finds the campfires and sets each one's `level`
## (environments.json daylight "fires", 0..1). A camp's watch throwing wood on at dusk, or anyone feeding it, flares
## higher for a while on top of that (CampStock, from the server).
## Phase 55: while supper cooks over it (a cook visual at its middle, CampStock) it is banked down to coals and low
## flames under the spit or pot, whatever the hour.

const Effects := preload("res://scripts/world/effects.gd")
const PropVariants := preload("res://scripts/world/prop_variants.gd")

const RADIUS: float = 0.3
const FOOT: float = 0.4  # where the flames begin, over the logs
const LOW: float = 0.55  # the flames' height (metres) at level 0 and at 1
const HIGH: float = 1.7
const LIGHT_LOW: float = 0.12  # shares of the prop's own light
const LIGHT_HIGH: float = 1.7
const SMOKE_UNTIL: float = 0.5  # the level at which it burns clear
const FLAME_DISTANCE: float = 140.0
const SMOKE_DISTANCE: float = 220.0
## A change of level smaller than this is not worth setting (the sky calls every couple of seconds).
const STEP: float = 0.01
## Phase 55: the flames' height (metres, over FOOT) while something cooks over it: up to the roast, not through it
## (tools/gen_models.py COOKS hang their food from about 0.6 m up).
const BANKED: float = 0.3
## The group the campfires are in (camp_stock.gd banks the one a camp cooks over).
const GROUP: String = "camp_fire"

var level: float = -1.0
var flames: CPUParticles3D = null
var smoke: CPUParticles3D = null
var _light: OmniLight3D = null
var _light_full: float = 0.0
var banked: bool = false


## Puts a fire on `prop`, whose own "Light" it takes over.
static func make(prop: Node3D) -> Node3D:
	var f: Node3D = (load("res://scripts/world/camp_fire.gd") as GDScript).new() as Node3D
	f.name = "Fire"
	prop.add_child(f)
	f.call("_build", prop.get_node_or_null("Light") as OmniLight3D)
	return f


func _build(light: OmniLight3D) -> void:
	add_to_group(GROUP)
	_light = light
	_light_full = light.light_energy if light != null else 0.0
	flames = Effects.flames(RADIUS, HIGH)
	flames.name = "Flames"
	flames.position.y = FOOT
	flames.visibility_range_end = FLAME_DISTANCE * PropVariants.distance_scale
	add_child(flames)
	smoke = Effects.chimney_smoke()
	smoke.name = "Smoke"
	smoke.position.y = FOOT + LOW
	smoke.visibility_range_end = SMOKE_DISTANCE * PropVariants.distance_scale
	add_child(smoke)
	set_level(0.0)


## How tall its flames are now.
func height() -> float:
	var h: float = lerpf(LOW, HIGH, maxf(0.0, level))
	return minf(h, BANKED) if banked else h


## Phase 55: banks it down while supper cooks over it (or lets it burn as the hour has it again).
func set_banked(on: bool) -> void:
	if on == banked:
		return
	banked = on
	_show()


func set_level(to: float) -> void:
	to = clampf(to, 0.0, 1.0)
	if absf(to - level) < STEP and not (to != level and (to == 0.0 or to == 1.0)):
		return
	level = to
	_show()


func _show() -> void:
	var l: float = maxf(0.0, level)
	Effects.size_flames(flames, RADIUS * lerpf(0.6, 1.0, l), height())
	smoke.emitting = level < SMOKE_UNTIL or banked  # (the smoke of the cooking)
	if _light != null:
		_light.light_energy = _light_full * lerpf(LIGHT_LOW, LIGHT_HIGH, minf(l, 0.6) if banked else l)
