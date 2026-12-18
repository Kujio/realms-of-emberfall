## The sky through the day and the weather (Phase 24). The server sends the world's clock and the zone's
## weather (WorldTime); this node runs the clock on between messages and draws them: the sun crosses the
## sky from sunrise to sunset and the moon the rest of the night, the sky, fog, clouds and ambient light
## follow the daylight keys (content/environments.json "daylight"), the stars come out, the lamps and
## braziers brighten, and the weather ("weather": cloud cover, fog, light) blends in over FADE_S when it
## changes while we watch. Its WeatherFx child draws what falls and plays the weather's sound.
## The sky and the sun change in steps (STEP_S apart; FADE_STEP_S while the weather fades): each change
## re-renders the sky's radiance, which integrated graphics cannot afford every frame (Phase 11).
## Outdoors only: ZoneBuilder adds none to a dungeon.
extends Node

signal night_changed(is_night: bool)

const EnvironmentArt := preload("res://scripts/world/environment_art.gd")
const WeatherFx := preload("res://scripts/world/weather_fx.gd")
const CampFire := preload("res://scripts/world/camp_fire.gd")

const STEP_S: float = 2.0
const FADE_STEP_S: float = 0.5
const FADE_S: float = 20.0
const CAMPFIRE_SCENE: String = "res://zones/props/campfire.tscn"
## The sun and moon never go lower than this (degrees above the horizon): a light along the ground
## lights nothing and casts endless shadows. Below FADE_PITCH they fade out instead.
const MIN_PITCH: float = 6.0
const FADE_PITCH: float = 5.0
const KEYS: Array[String] = ["sky", "horizon", "fog", "clouds", "sun"]
const LEVELS: Array[String] = ["sun_energy", "ambient", "stars", "lamps", "fires"]

var env: Environment = null
var sun: DirectionalLight3D = null
var sky_mat: ShaderMaterial = null
## The zone at midday in clear weather, as ZoneBuilder made it.
var base: Dictionary = {}
## The game minute of the day (0..1440), and how many real milliseconds a game minute lasts
## (0: the clock stands still: no WorldTime yet, the lineup and the tests).
var minute: float = 12.0 * 60.0
var ms_per_minute: float = 0.0
var weather: String = "clear"
var strength: int = 0
var is_night: bool = false
var fx: Node3D = null
## What the weather looks like now: blended from _from to _to as _fade runs 0..1.
var _from: Dictionary = {}
var _to: Dictionary = {}
var _fade: float = 1.0
var _step_left: float = 0.0
var _lamps: Array[OmniLight3D] = []
var _fires: Array[Node3D] = []  # Phase 50: the campfires (CampFire), low by day and built up at dusk
var _flash: float = 0.0
var _ambient_now: float = 0.0
## The hour's and weather's ambient level (0..1) for a sky-lit zone; see _apply_ambient().
var _ambient_level: float = 1.0
## When the clock last moved (Time.get_ticks_usec()).
var _clock_us: int = 0
var _applied: bool = false


static func daylight() -> Dictionary:
	return EnvironmentArt.data().get("daylight", {}) as Dictionary


static func looks() -> Dictionary:
	return EnvironmentArt.data().get("weather", {}) as Dictionary


func setup(e: Environment, s: DirectionalLight3D, sky: ShaderMaterial, look: Dictionary) -> void:
	env = e
	sun = s
	sky_mat = sky
	base = {
		"sun": s.light_color, "sun_energy": s.light_energy, "pitch": float(look.get("sun_pitch", 52.0)),
		"yaw": s.rotation_degrees.y, "ambient": e.ambient_light_energy, "fog": e.fog_light_color,
		"fog_density": e.fog_density, "sky_fog": e.fog_sky_affect,
	}
	if sky != null:
		for k: String in ["top_color", "horizon_color", "cloud_color", "cloud_shade"]:
			base[k] = sky.get_shader_parameter(k)
		base["cover"] = float(sky.get_shader_parameter("cover"))
	else:
		base["cover"] = 0.0
	_from = weather_params("clear", 0, float(base["cover"]))
	_to = _from
	fx = WeatherFx.new()
	fx.name = "WeatherFx"
	fx.set("sky", self)
	add_child(fx)


## The lamp posts' and braziers' lights (each prop's "Light"), which brighten at night. Phase 50: a campfire is lit here,
## and its light goes with its flames.
func collect_lamps(root: Node) -> void:
	_lamps.clear()
	_fires.clear()
	for n: Node in root.find_children("Light", "OmniLight3D", true, false):
		var l: OmniLight3D = n as OmniLight3D
		var prop: Node3D = l.get_parent() as Node3D
		if prop != null and prop.scene_file_path == CAMPFIRE_SCENE:
			var lit: Node3D = prop.get_node_or_null("Fire") as Node3D
			_fires.append(lit if lit != null else CampFire.make(prop))
			continue
		if not l.has_meta("base_energy"):  # (looked for again, it may be shining at the hour's level)
			l.set_meta("base_energy", l.light_energy)
		_lamps.append(l)


func lamp_count() -> int:
	return _lamps.size()


## Phase 50: the zone's campfires (CampFire each).
func fires() -> Array[Node3D]:
	return _fires


## The clock from the server (or the lineup): `at` game minutes into the day, `per_minute` real ms each.
func set_clock(at: float, per_minute: float) -> void:
	minute = fposmod(at, 1440.0)
	ms_per_minute = maxf(per_minute, 0.0)
	_clock_us = Time.get_ticks_usec()
	_step_left = 0.0


## The zone's weather. With `fade` it blends in over FADE_S from what is drawn now; otherwise at once.
func set_weather(kind: String, amount: int, fade: bool) -> void:
	var to: Dictionary = weather_params(kind, amount, float(base.get("cover", 0.0)))
	if fade and _applied:
		_from = blend(_from, _to, _fade_t())
		_fade = 0.0
	else:
		_from = to
		_fade = 1.0
	_to = to
	weather = kind
	strength = amount
	if fx != null:
		fx.call("set_weather", kind, amount, fade and _applied)
	_step_left = 0.0


## A lightning flash (WeatherFx's storms): the world lights up for a moment.
func lightning() -> void:
	_flash = 1.0


func hour() -> float:
	return minute / 60.0


func _fade_t() -> float:
	return smoothstep(0.0, 1.0, _fade)


## Moves the clock on by `seconds` of real time.
func advance_clock(seconds: float) -> void:
	if ms_per_minute > 0.0 and seconds > 0.0:
		minute = fposmod(minute + seconds * 1000.0 / ms_per_minute, 1440.0)


func _process(delta: float) -> void:
	# The clock follows real (monotonic) time, not the frame's delta, which the engine caps after a stall;
	# fades and flashes keep the frame's delta.
	var now: int = Time.get_ticks_usec()
	advance_clock(float(now - _clock_us) / 1000000.0)
	_clock_us = now
	if _fade < 1.0:
		_fade = minf(1.0, _fade + delta / FADE_S)
	_step_left -= delta
	if _step_left <= 0.0:
		apply()
	if _flash > 0.0 and env != null:
		_flash = maxf(0.0, _flash - delta * 5.0)
		_apply_ambient()
		env.background_energy_multiplier = 1.0 + _flash * 1.5


## Draws the clock and the weather as they are now.
func apply() -> void:
	_step_left = FADE_STEP_S if _fade < 1.0 else STEP_S
	if env == null or sun == null:
		return
	_applied = true
	var dl: Dictionary = daylight()
	var h: float = hour()
	var d: Dictionary = daylight_at(dl.get("keys", []) as Array, h)
	var w: Dictionary = blend(_from, _to, _fade_t())
	var sunrise: float = float(dl.get("sunrise", 6.0))
	var sunset: float = float(dl.get("sunset", 20.0))
	var pose: Vector3 = sun_pose(h, sunrise, sunset, float(base["pitch"]), float(dl.get("moon_pitch", 45.0)))
	sun.rotation_degrees = Vector3(-pose.x, float(base["yaw"]) + pose.y, 0.0)
	sun.light_color = (base["sun"] as Color) * (d["sun"] as Color)
	sun.light_energy = float(base["sun_energy"]) * float(d["sun_energy"]) * float(w["light"]) * pose.z
	_ambient_level = float(d["ambient"]) * float(w["ambient"])
	_ambient_now = float(base["ambient"]) * _ambient_level
	_apply_ambient()
	var fog_tint: Color = w["fog_color"] as Color
	var fog: Color = (base["fog"] as Color).lerp(Color(fog_tint.r, fog_tint.g, fog_tint.b), fog_tint.a)
	env.fog_light_color = fog * (d["fog"] as Color)
	env.fog_density = float(base["fog_density"]) * float(w["fog"])
	env.fog_sky_affect = clampf(float(base["sky_fog"]) + (float(w["fog"]) - 1.0) * 0.08, 0.0, 1.0)
	if sky_mat != null:
		var dim: float = float(w["sky"])
		var top: Color = (base["top_color"] as Color) * (d["sky"] as Color) * dim
		var horizon: Color = (base["horizon_color"] as Color) * (d["horizon"] as Color) * dim
		sky_mat.set_shader_parameter("top_color", _opaque(top))
		sky_mat.set_shader_parameter("horizon_color", _opaque(horizon))
		sky_mat.set_shader_parameter("ground_color", _opaque(horizon.darkened(0.55)))
		var cloud_tint: Color = (d["clouds"] as Color) * (w["clouds"] as Color)
		sky_mat.set_shader_parameter("cloud_color", _opaque((base["cloud_color"] as Color) * cloud_tint))
		sky_mat.set_shader_parameter("cloud_shade", _opaque((base["cloud_shade"] as Color) * cloud_tint))
		var cover: float = float(w["cover"])
		sky_mat.set_shader_parameter("cover", cover)
		sky_mat.set_shader_parameter("stars", float(d["stars"]) * (1.0 - smoothstep(0.55, 0.95, cover)))
	for l: OmniLight3D in _lamps:
		if is_instance_valid(l):
			l.light_energy = float(l.get_meta("base_energy", 1.0)) * float(d["lamps"])
	for f: Node3D in _fires:
		if is_instance_valid(f):
			f.call("set_level", float(d["fires"]))
	var night: bool = h < sunrise or h >= sunset
	if night != is_night:
		is_night = night
		night_changed.emit(night)


## The ambient light. A zone lit by its sky ignores ambient_light_energy (the Compatibility renderer takes the
## sky's light as it is while the sky contribution is 1), so there the level scales the contribution
## against a black ambient colour: 1 (midday, clear) is the zone as built, lower is darker. A lightning flash
## brightens through background_energy_multiplier, which scales the sky's light too.
func _apply_ambient() -> void:
	if env.ambient_light_source == Environment.AMBIENT_SOURCE_SKY:
		env.ambient_light_color = Color.BLACK
		env.ambient_light_sky_contribution = clampf(_ambient_level, 0.0, 1.0)
	else:
		env.ambient_light_energy = _ambient_now + _flash * 2.5


static func _opaque(c: Color) -> Color:
	return Color(c.r, c.g, c.b, 1.0)


## The daylight keys blended at `h` hours (the day wraps: after the last key comes the first).
static func daylight_at(keys: Array, h: float) -> Dictionary:
	var out: Dictionary = {}
	for k: String in KEYS:
		out[k] = Color.WHITE
	for k: String in LEVELS:
		out[k] = 1.0 if k != "stars" else 0.0
	var ks: Array[Dictionary] = []
	for v: Variant in keys:
		if v is Dictionary and (v as Dictionary).get("hour") is float:
			ks.append(v as Dictionary)
	if ks.is_empty():
		return out
	ks.sort_custom(func(a: Dictionary, b: Dictionary) -> bool: return float(a["hour"]) < float(b["hour"]))
	h = fposmod(h, 24.0)
	# The first key after h, and the one before it (wrapping past midnight both ways).
	var next: int = -1
	for i: int in ks.size():
		if float(ks[i]["hour"]) > h:
			next = i
			break
	var b: Dictionary = ks[next] if next >= 0 else ks[0]
	var a: Dictionary = ks[next - 1] if next > 0 else ks[ks.size() - 1]
	var ha: float = float(a["hour"])
	var hb: float = float(b["hour"])
	var span: float = fposmod(hb - ha, 24.0)
	var t: float = 0.0 if span <= 0.0 else clampf(fposmod(h - ha, 24.0) / span, 0.0, 1.0)
	for k: String in KEYS:
		out[k] = EnvironmentArt.color_of(a.get(k), Color.WHITE).lerp(EnvironmentArt.color_of(b.get(k), Color.WHITE), t)
	for k: String in LEVELS:
		var dv: float = float(out[k])
		out[k] = lerpf(float(a.get(k, dv)), float(b.get(k, dv)), t)
	return out


## Where the light comes from at `h` hours: x = pitch above the horizon (degrees, at least MIN_PITCH),
## y = yaw from the zone's own (east at rise, west at set), z = 0..1, fading out near the horizon. Between
## sunrise and sunset it is the sun, up to `noon_pitch` halfway; otherwise the moon, up to `moon_pitch`.
static func sun_pose(h: float, sunrise: float, sunset: float, noon_pitch: float, moon_pitch: float) -> Vector3:
	h = fposmod(h, 24.0)
	var day_len: float = maxf(sunset - sunrise, 0.01)
	var f: float
	var top: float
	if h >= sunrise and h < sunset:
		f = (h - sunrise) / day_len
		top = noon_pitch
	else:
		f = fposmod(h - sunset, 24.0) / maxf(24.0 - day_len, 0.01)
		top = moon_pitch
	var raw: float = sin(PI * f) * top
	return Vector3(maxf(raw, MIN_PITCH), lerpf(-80.0, 80.0, f), smoothstep(0.0, FADE_PITCH, raw))


## How the weather `kind` at `amount` (0..100) looks: the clear look moved toward the kind's by amount.
## `base_cover`: the biome's own cloud cover, which weather never thins.
static func weather_params(kind: String, amount: int, base_cover: float) -> Dictionary:
	var look: Dictionary = looks().get(kind, {}) as Dictionary
	var a: float = clampf(float(amount) / 100.0, 0.0, 1.0) if kind != "clear" else 0.0
	var light: float = float(look.get("light", 1.0))
	var fc: Color = EnvironmentArt.color_of(look.get("fog_color"), Color.WHITE)
	return {
		"cover": lerpf(base_cover, maxf(base_cover, float(look.get("cover", base_cover))), a),
		"fog": lerpf(1.0, float(look.get("fog", 1.0)), a),
		"fog_color": Color(fc.r, fc.g, fc.b, a if look.has("fog_color") else 0.0),
		"light": lerpf(1.0, light, a),
		"ambient": lerpf(1.0, float(look.get("ambient", sqrt(maxf(light, 0.0)))), a),
		"sky": lerpf(1.0, float(look.get("sky", 1.0)), a),
		"clouds": Color.WHITE.lerp(EnvironmentArt.color_of(look.get("clouds"), Color.WHITE), a),
	}


static func blend(a: Dictionary, b: Dictionary, t: float) -> Dictionary:
	var out: Dictionary = {}
	for k: Variant in b.keys():
		var va: Variant = a.get(k, b[k])
		var vb: Variant = b[k]
		if vb is Color:
			out[k] = (va as Color).lerp(vb as Color, t)
		else:
			out[k] = lerpf(float(va), float(vb), t)
	return out
