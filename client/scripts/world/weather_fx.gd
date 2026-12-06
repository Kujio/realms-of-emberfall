## What the weather drops and how it sounds (Phase 24): rain, snow or ash falling around the camera (a
## CPUParticles3D layer per weather, in world space so it stays put as we run through it, born anywhere
## in a column around us and fading in and out over its short life, so none pops), lightning
## flashes with thunder after them, and the weather's looping sound on the Audio "weather" channel. A new
## weather fades in a new layer while the old one fades out. Looks: content/environments.json "weather".
## Particle counts follow the graphics quality's effects scale.
extends Node3D

const Effects := preload("res://scripts/world/effects.gd")
const EnvironmentArt := preload("res://scripts/world/environment_art.gd")

const FADE_S: float = 20.0
## How far ahead of the camera the falling area is centred (a fraction of its half-width): we see what
## is in front of us.
const AHEAD: float = 0.45

## The SkyCycle that owns us (its looks, and lightning()).
var sky: Node = null
var kind: String = ""
var amount: int = 0
## Layers drawn now: {node: CPUParticles3D, mat: StandardMaterial3D, alpha: float (full), level: 0..1,
## target: 0..1, look: precip Dictionary}.
var layers: Array[Dictionary] = []
var _flash_in: float = -1.0
var _thunder_in: float = -1.0
## The thunder due after the last flash, kept apart from the look: a change of weather in between must not
## silence it.
var _thunder_event: String = ""
var _look: Dictionary = {}


static func effects_scale() -> float:
	var settings: Node = Engine.get_main_loop().root.get_node_or_null("/root/Settings") if Engine.get_main_loop() is SceneTree else null
	if settings == null:
		return 1.0
	return float((settings.call("quality_settings") as Dictionary).get("effects", 1.0))


func _ready() -> void:
	var settings: Node = get_node_or_null("/root/Settings")
	if settings != null and settings.has_signal("quality_changed"):
		settings.connect("quality_changed", _on_quality_changed)


## A new effects quality: each falling layer is rebuilt at the new count, keeping where its fade stands (a
## change of weather half done stays half done).
func _on_quality_changed() -> void:
	var old: Array[Dictionary] = layers
	layers = []
	for l: Dictionary in old:
		(l["node"] as Node).queue_free()
		var fresh: Dictionary = _layer(l["look"] as Dictionary, float(l["strength"]))
		if fresh.is_empty():
			continue
		fresh["level"] = l["level"]
		fresh["target"] = l["target"]
		layers.append(fresh)
	# The weather now falling may have had no layer at the old quality (too few to draw): build it now.
	var current: bool = false
	for l: Dictionary in layers:
		current = current or float(l["target"]) > 0.0
	var precip: Dictionary = _look.get("precip", {}) as Dictionary
	var strength: float = clampf(float(amount) / 100.0, 0.0, 1.0)
	if not current and not precip.is_empty() and strength > 0.0:
		var layer: Dictionary = _layer(precip, strength)
		if not layer.is_empty():
			layer["level"] = 1.0
			layers.append(layer)
	_apply_levels()


func set_weather(k: String, a: int, fade: bool) -> void:
	kind = k
	amount = a
	_look = (EnvironmentArt.data().get("weather", {}) as Dictionary).get(k, {}) as Dictionary
	var strength: float = clampf(float(a) / 100.0, 0.0, 1.0)
	for l: Dictionary in layers:
		l["target"] = 0.0
	var precip: Dictionary = _look.get("precip", {}) as Dictionary
	if not precip.is_empty() and strength > 0.0:
		var layer: Dictionary = _layer(precip, strength)
		if not layer.is_empty():
			layer["level"] = 0.0 if fade else 1.0
			layers.append(layer)
	if not fade:
		for l: Dictionary in layers:
			if float(l["target"]) <= 0.0:
				l["level"] = 0.0
	_prune()
	_apply_levels()
	# Weather at strength 0 (a GM's "storm 0") looks clear, so it neither flashes nor sounds.
	var flashes: Array = _look.get("flashes", []) as Array
	_flash_in = randf_range(float(flashes[0]), float(flashes[1])) if flashes.size() == 2 and strength > 0.0 else -1.0
	var sound: String = str(_look.get("sound", "")) if strength > 0.0 else ""
	var audio: Node = _audio()
	if audio != null:
		# Louder as the weather is stronger: about -8 dB at the weakest (35), full at 100.
		audio.call("set_channel", "weather", sound, lerpf(-12.0, 0.0, strength))


func _layer(precip: Dictionary, strength: float) -> Dictionary:
	var sprite: String = str(precip.get("sprite", ""))
	var meta: Dictionary = Effects.sprites().get(sprite, {}) as Dictionary
	var tex: Texture2D = load(str(meta["file"])) as Texture2D if meta.has("file") and ResourceLoader.exists(str(meta["file"])) else null
	var count: int = int(round(float(precip.get("count", 500)) * (0.4 + 0.6 * strength) * effects_scale()))
	if count < 8:
		return {}
	var speed: float = maxf(float(precip.get("speed", 10.0)), 0.1)
	var height: float = maxf(float(precip.get("height", 12.0)), 1.0)
	var area: float = maxf(float(precip.get("area", 24.0)), 1.0)
	var wind: Array = precip.get("wind", [0.0, 0.0]) as Array
	var wx: float = float(wind[0]) if wind.size() == 2 else 0.0
	var wz: float = float(wind[1]) if wind.size() == 2 else 0.0
	var size: Array = precip.get("size", [0.1, 0.1]) as Array
	var p: CPUParticles3D = CPUParticles3D.new()
	p.name = "Precip_%s" % kind
	p.amount = count
	# Each falls about the column's height in its life (rain a short way, snow a few seconds), but it is
	# born anywhere in the column: the area refills quickly wherever we go.
	p.lifetime = clampf(height / speed, 0.5, 4.0)
	p.preprocess = p.lifetime  # already falling when it appears (once placed at the camera)
	p.local_coords = false
	p.emission_shape = CPUParticles3D.EMISSION_SHAPE_BOX
	p.emission_box_extents = Vector3(area, height * 0.5, area)
	var ramp: Gradient = Gradient.new()
	ramp.set_offset(0, 0.0)
	ramp.set_color(0, Color(1.0, 1.0, 1.0, 0.0))
	ramp.set_offset(1, 1.0)
	ramp.set_color(1, Color(1.0, 1.0, 1.0, 0.0))
	ramp.add_point(0.15, Color.WHITE)
	ramp.add_point(0.8, Color.WHITE)
	p.color_ramp = ramp
	var dir: Vector3 = Vector3(wx, -speed, wz)
	p.direction = dir.normalized()
	p.spread = float(precip.get("spread", 2.0))
	p.gravity = Vector3.ZERO
	p.initial_velocity_min = dir.length() * 0.9
	p.initial_velocity_max = dir.length() * 1.1
	var upright: bool = not bool(precip.get("spin", false))
	if not upright:
		p.angle_min = 0.0
		p.angle_max = 360.0
		p.angular_velocity_min = -90.0
		p.angular_velocity_max = 90.0
	p.scale_amount_min = 0.7
	p.scale_amount_max = 1.3
	var q: QuadMesh = QuadMesh.new()
	q.size = Vector2(float(size[0]) if size.size() == 2 else 0.1, float(size[1]) if size.size() == 2 else 0.1)
	var m: StandardMaterial3D = StandardMaterial3D.new()
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	m.blend_mode = BaseMaterial3D.BLEND_MODE_MIX
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	m.billboard_mode = BaseMaterial3D.BILLBOARD_FIXED_Y if upright else BaseMaterial3D.BILLBOARD_PARTICLES
	m.billboard_keep_scale = true
	m.disable_receive_shadows = true
	m.vertex_color_use_as_albedo = true  # the life fade (color_ramp)
	if tex != null:
		m.albedo_texture = tex
	var c: Color = EnvironmentArt.color_of(precip.get("color"), Color.WHITE)
	var alpha: float = clampf(float(precip.get("alpha", 0.5)), 0.0, 1.0) * (0.6 + 0.4 * strength)
	m.albedo_color = Color(c.r, c.g, c.b, 0.0)
	q.material = m
	p.mesh = q
	p.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var layer: Dictionary = {"node": p, "mat": m, "alpha": alpha, "level": 0.0, "target": 1.0, "look": precip, "height": height,
		"area": area, "placed": false, "strength": strength}
	# Placed before it first runs (its head start is simulated on its first frame), so what it falls through
	# before we see it is around the camera, not the zone's origin (it stays where it fell: world space).
	add_child(p)
	var cam: Camera3D = get_viewport().get_camera_3d() if is_inside_tree() else null
	if cam != null:
		_place(layer, cam)
		p.restart()  # its head start (preprocess) runs on a restart, here
	return layer


func _place(l: Dictionary, cam: Camera3D) -> void:
	var fwd: Vector3 = -cam.global_transform.basis.z
	fwd.y = 0.0
	fwd = fwd.normalized() if fwd.length() > 0.01 else Vector3.ZERO
	(l["node"] as Node3D).global_position = cam.global_position + fwd * float(l["area"]) * AHEAD + Vector3(0.0, float(l["height"]) * 0.2, 0.0)
	l["placed"] = true


func _process(delta: float) -> void:
	var cam: Camera3D = get_viewport().get_camera_3d() if is_inside_tree() else null
	for l: Dictionary in layers:
		var lv: float = float(l["level"])
		var tg: float = float(l["target"])
		if lv != tg:
			l["level"] = move_toward(lv, tg, delta / FADE_S)
		if cam != null:
			var first: bool = not bool(l["placed"])
			_place(l, cam)
			if first:
				(l["node"] as CPUParticles3D).restart()  # simulate its head start here, not where it was made
	_prune()
	_apply_levels()
	if _flash_in >= 0.0:
		_flash_in -= delta
		if _flash_in < 0.0:
			if sky != null:
				sky.call("lightning")
			_thunder_in = randf_range(0.4, 2.5)
			_thunder_event = str(_look.get("thunder", ""))
			var flashes: Array = _look.get("flashes", []) as Array
			_flash_in = randf_range(float(flashes[0]), float(flashes[1])) if flashes.size() == 2 else -1.0
	if _thunder_in >= 0.0:
		_thunder_in -= delta
		var audio: Node = _audio()
		if _thunder_in < 0.0 and audio != null and _thunder_event != "":
			audio.call("play", _thunder_event, 0.08)


func _apply_levels() -> void:
	for l: Dictionary in layers:
		var m: StandardMaterial3D = l["mat"] as StandardMaterial3D
		var c: Color = m.albedo_color
		m.albedo_color = Color(c.r, c.g, c.b, float(l["alpha"]) * float(l["level"]))


## Drops the layers that have faded out.
func _prune() -> void:
	var keep: Array[Dictionary] = []
	for l: Dictionary in layers:
		if float(l["target"]) <= 0.0 and float(l["level"]) <= 0.0:
			(l["node"] as Node).queue_free()
		else:
			keep.append(l)
	layers = keep


## The particles falling now (for tests): their total count, fading ones included.
func falling() -> int:
	var n: int = 0
	for l: Dictionary in layers:
		n += (l["node"] as CPUParticles3D).amount
	return n


func _audio() -> Node:
	return get_node_or_null("/root/Audio") if is_inside_tree() else null


func _exit_tree() -> void:
	var audio: Node = _audio()
	if audio != null:
		audio.call("set_channel", "weather", "")
