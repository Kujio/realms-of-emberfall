## The backdrop behind the login, character and loading screens (Phase 26): a dusk sky over three drawn
## silhouettes (tools/gen_ui.py) - a range of mountains with a smoking volcano, the hill city of
## Emberhold, and near rocks and pines - with mist drifting between them, embers rising from the crater
## and the city's forge, and a vignette. The layers sway slowly and lean away from the mouse, the nearer
## ones more, so the scene has depth. The art covers the screen at any aspect (cropped, never stretched).
extends Control

const UIArt := preload("res://scripts/ui/ui_art.gd")
const SKY_SHADER: Shader = preload("res://shaders/backdrop_sky.gdshader")
const MIST_SHADER: Shader = preload("res://shaders/backdrop_mist.gdshader")
const VIGNETTE_SHADER: Shader = preload("res://shaders/backdrop_vignette.gdshader")
const NOISE: String = "res://assets/textures/clouds.png"
const EMBER: String = "res://assets/fx/glow.png"
## The art's canvas, and how much bigger than the screen it is drawn (room to sway without showing an edge).
const CANVAS: Vector2 = Vector2(2400.0, 1350.0)
const OVERSCAN: float = 1.06
## Each layer: its image and how strongly it moves (the near rocks most).
const LAYERS: Array = [["backdrop_far", 0.25], ["backdrop_city", 0.5], ["backdrop_near", 1.0]]
const SWAY_PX: float = 12.0
const MOUSE_PX: float = 16.0

## How much darker than usual (0..1): the loading screen dims it under its text.
var dim: float = 0.0:
	set(v):
		dim = clampf(v, 0.0, 1.0)
		if _vignette != null:
			(_vignette.material as ShaderMaterial).set_shader_parameter("dim", dim)

var layers: Array[Control] = []
var embers: Array[CPUParticles2D] = []
var _sky: ColorRect
var _vignette: ColorRect
var _mists: Array[ColorRect] = []
var _canvas_pos: Vector2 = Vector2.ZERO
var _canvas_size: Vector2 = CANVAS
var _mouse: Vector2 = Vector2.ZERO
var _t: float = 0.0


func _ready() -> void:
	name = "Backdrop"
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	clip_contents = true
	_sky = ColorRect.new()
	_sky.name = "Sky"
	_sky.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_sky.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_sky.color = Color(0.07, 0.05, 0.1)
	var sky_mat: ShaderMaterial = ShaderMaterial.new()
	sky_mat.shader = SKY_SHADER
	_sky.material = sky_mat
	add_child(_sky)
	var marks: Dictionary = UIArt.manifest().get("backdrop", {}) as Dictionary
	for i: int in LAYERS.size():
		var spec: Array = LAYERS[i] as Array
		var holder: Control = Control.new()
		holder.name = str(spec[0])
		holder.mouse_filter = Control.MOUSE_FILTER_IGNORE
		holder.set_meta("depth", float(spec[1]))
		add_child(holder)
		var tr: TextureRect = TextureRect.new()
		tr.texture = UIArt.texture(str(spec[0]))
		tr.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		tr.stretch_mode = TextureRect.STRETCH_SCALE
		tr.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
		tr.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
		tr.mouse_filter = Control.MOUSE_FILTER_IGNORE
		holder.add_child(tr)
		layers.append(holder)
		if i == 0:
			_add_embers(holder, _mark(marks, "crater", Vector2(0.73, 0.31)), 34, 1.0)
			_add_mist(0.66, 0.07, 0.42)  # the valley below the far range
		elif i == 1:
			_add_embers(holder, _mark(marks, "forge", Vector2(0.335, 0.378)), 14, 0.6)
			_add_mist(0.86, 0.06, 0.3)  # low along the foot of the hill
	_vignette = ColorRect.new()
	_vignette.name = "Vignette"
	_vignette.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_vignette.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var vmat: ShaderMaterial = ShaderMaterial.new()
	vmat.shader = VIGNETTE_SHADER
	vmat.set_shader_parameter("dim", dim)
	_vignette.material = vmat
	add_child(_vignette)
	resized.connect(_layout)
	_layout()


func _mark(marks: Dictionary, key: String, fallback: Vector2) -> Vector2:
	var v: Variant = marks.get(key, null)
	if v is Array and (v as Array).size() == 2:
		return Vector2(float((v as Array)[0]), float((v as Array)[1]))
	return fallback


func _add_mist(band_y: float, band_h: float, strength: float) -> void:
	var m: ColorRect = ColorRect.new()
	m.name = "Mist%d" % _mists.size()
	m.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var mat: ShaderMaterial = ShaderMaterial.new()
	mat.shader = MIST_SHADER
	mat.set_shader_parameter("noise_tex", load(NOISE) if ResourceLoader.exists(NOISE) else null)
	mat.set_shader_parameter("band_y", band_y)
	mat.set_shader_parameter("band_h", band_h)
	mat.set_shader_parameter("strength", strength)
	m.material = mat
	m.set_meta("depth", 0.4 + 0.4 * _mists.size())
	add_child(m)
	_mists.append(m)


## Embers rising from a point on a layer (a fraction of its canvas), drifting with the wind and fading.
func _add_embers(holder: Control, at: Vector2, amount: int, heat: float) -> void:
	var p: CPUParticles2D = CPUParticles2D.new()
	p.name = "Embers"
	p.set_meta("at", at)
	p.amount = amount
	p.lifetime = 7.0
	p.preprocess = 7.0
	p.randomness = 0.6
	p.texture = load(EMBER) if ResourceLoader.exists(EMBER) else null
	p.emission_shape = CPUParticles2D.EMISSION_SHAPE_RECTANGLE
	p.direction = Vector2(-0.25, -1.0)
	p.spread = 22.0
	p.gravity = Vector2(-6.0, -4.0)
	p.angular_velocity_min = -40.0
	p.angular_velocity_max = 40.0
	var ramp: Gradient = Gradient.new()
	ramp.set_color(0, Color(1.0, 0.85, 0.45, 0.0))
	ramp.set_color(1, Color(0.9, 0.25, 0.08, 0.0))
	ramp.add_point(0.08, Color(1.0, 0.8, 0.4, 0.95 * heat))
	ramp.add_point(0.6, Color(1.0, 0.45, 0.15, 0.6 * heat))
	p.color_ramp = ramp
	var mat: CanvasItemMaterial = CanvasItemMaterial.new()
	mat.blend_mode = CanvasItemMaterial.BLEND_MODE_ADD
	p.material = mat
	holder.add_child(p)
	embers.append(p)


## Fits the canvas over the rect (cropping the longer side), and scales everything drawn in canvas units.
func _layout() -> void:
	if size.x <= 0.0 or size.y <= 0.0:
		return
	var s: float = maxf(size.x / CANVAS.x, size.y / CANVAS.y) * OVERSCAN
	var new_size: Vector2 = CANVAS * s
	var new_pos: Vector2 = (size - new_size) * 0.5
	var moved: bool = not (_canvas_size.is_equal_approx(new_size) and _canvas_pos.is_equal_approx(new_pos))
	_canvas_size = new_size
	_canvas_pos = new_pos
	var marks: Dictionary = UIArt.manifest().get("backdrop", {}) as Dictionary
	var crater: Vector2 = _mark(marks, "crater", Vector2(0.73, 0.31))
	var sky_mat: ShaderMaterial = _sky.material as ShaderMaterial
	sky_mat.set_shader_parameter("horizon_y", (_canvas_pos.y + 0.64 * _canvas_size.y) / size.y)
	sky_mat.set_shader_parameter("glow_pos", (_canvas_pos + crater * _canvas_size) / size)
	sky_mat.set_shader_parameter("aspect", size.x / size.y)
	(_vignette.material as ShaderMaterial).set_shader_parameter("aspect", size.x / size.y)
	for m: ColorRect in _mists:
		m.size = _canvas_size
	for p: CPUParticles2D in embers:
		var at: Vector2 = p.get_meta("at") as Vector2
		p.position = at * _canvas_size
		var k: float = _canvas_size.y / CANVAS.y
		p.emission_rect_extents = Vector2(16.0, 4.0) * k
		p.initial_velocity_min = 22.0 * k
		p.initial_velocity_max = 48.0 * k
		p.scale_amount_min = 0.05 * k
		p.scale_amount_max = 0.16 * k
	_place()
	# Live embers are in screen space: after the canvas moves or scales they would rise from where the
	# crater used to be.
	if moved:
		for p: CPUParticles2D in embers:
			p.restart()


func _place() -> void:
	for i: int in layers.size():
		var holder: Control = layers[i]
		var depth: float = float(holder.get_meta("depth"))
		var sway: Vector2 = Vector2(sin(_t * 0.05 + float(i) * 1.7), cos(_t * 0.037 + float(i)) * 0.3) * SWAY_PX * depth
		holder.position = _canvas_pos + sway - _mouse * MOUSE_PX * depth
		holder.size = _canvas_size
	for m: ColorRect in _mists:
		var depth: float = float(m.get_meta("depth"))
		m.position = _canvas_pos + Vector2(sin(_t * 0.05 + 2.0) * SWAY_PX * depth, 0.0) - _mouse * MOUSE_PX * depth


func _process(delta: float) -> void:
	if not is_visible_in_tree():
		return
	_t += delta
	if size.x > 0.0 and size.y > 0.0:
		var want: Vector2 = (get_local_mouse_position() / size - Vector2(0.5, 0.5)).clamp(Vector2(-0.5, -0.5), Vector2(0.5, 0.5))
		_mouse = _mouse.lerp(want, clampf(delta * 1.5, 0.0, 1.0))
	_place()
