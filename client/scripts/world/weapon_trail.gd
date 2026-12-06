## Phase 22: the ribbon a held weapon leaves through a swing. It follows the weapon's tip (the corner of
## its meshes farthest from the hand) and a point a third of the way up the blade, keeps the last
## `length` seconds of their path, and draws them as a strip that fades with age. It samples for
## `duration` seconds, then frees itself once the ribbon has faded. Drawn only: the server never knows.
extends MeshInstance3D

var holder: Node3D
var tip: Vector3 = Vector3.ZERO  # in the holder's space
var color: Color = Color.WHITE
var duration: float = 0.6
var length: float = 0.14
var _age: float = 0.0
## [time, base, tip] in world space, oldest first.
var _samples: Array[Array] = []
var _im: ImmediateMesh = ImmediateMesh.new()

static var _mat: StandardMaterial3D


## A trail for the weapon under `holder` (an attachment holding a held item), or null when it holds no mesh.
static func make(h: Node3D, spec: Dictionary) -> Node3D:
	var far: Vector3 = tip_of(h)
	if far == Vector3.ZERO:
		return null
	var t: Node3D = (load("res://scripts/world/weapon_trail.gd") as GDScript).new() as Node3D
	t.set("holder", h)
	t.set("tip", far)
	var c: String = str(spec.get("color", "#ffffff"))
	t.set("color", Color.html(c) if c.is_valid_html_color() else Color.WHITE)
	t.set("duration", clampf(float(spec.get("duration", 0.6)), 0.05, 3.0))
	t.set("length", clampf(float(spec.get("length", 0.14)), 0.02, 1.0))
	return t


## The point of the weapon farthest from the hand, in `h`'s space (ZERO when it holds no mesh).
static func tip_of(h: Node3D) -> Vector3:
	var inv: Transform3D = h.global_transform.affine_inverse()
	var best: Vector3 = Vector3.ZERO
	var stack: Array[Node] = [h]
	while not stack.is_empty():
		var n: Node = stack.pop_back()
		for ch: Node in n.get_children():
			stack.append(ch)
		if n is MeshInstance3D and (n as MeshInstance3D).mesh != null:
			var mi: MeshInstance3D = n as MeshInstance3D
			var box: AABB = mi.get_aabb()
			var to_h: Transform3D = inv * mi.global_transform
			for k: int in range(8):
				var p: Vector3 = to_h * box.get_endpoint(k)
				if p.length_squared() > best.length_squared():
					best = p
	return best


func _ready() -> void:
	top_level = true
	global_transform = Transform3D.IDENTITY
	mesh = _im
	cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	if _mat == null:
		_mat = StandardMaterial3D.new()
		_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		_mat.vertex_color_use_as_albedo = true
		_mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	material_override = _mat


func _process(delta: float) -> void:
	_age += delta
	var shown: bool = is_instance_valid(holder) and holder.is_inside_tree() and holder.is_visible_in_tree()
	visible = shown or not is_instance_valid(holder)  # a hidden wielder (past the draw distance) hides its ribbon
	if _age <= duration and shown:
		var xf: Transform3D = holder.global_transform
		_samples.append([_age, xf * (tip * 0.35), xf * tip])
	while not _samples.is_empty() and _age - float(_samples[0][0]) > length:
		_samples.pop_front()
	if _samples.is_empty() and _age > duration:
		queue_free()
		return
	_draw()


func _draw() -> void:
	_im.clear_surfaces()
	if _samples.size() < 2:
		return
	_im.surface_begin(Mesh.PRIMITIVE_TRIANGLE_STRIP)
	for s: Array in _samples:
		var fresh: float = 1.0 - clampf((_age - float(s[0])) / length, 0.0, 1.0)
		_im.surface_set_color(Color(color.r, color.g, color.b, 0.05))
		_im.surface_add_vertex(s[1] as Vector3)
		_im.surface_set_color(Color(color.r, color.g, color.b, 0.75 * fresh))
		_im.surface_add_vertex(s[2] as Vector3)
	_im.surface_end()
