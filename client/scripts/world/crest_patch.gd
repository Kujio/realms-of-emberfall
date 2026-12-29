## Phase 77: the guild's crest on the back of a cloak: a patch of cloth that lies on it and swings with it, bent to the body as
## the cloak is (ArmorMesh). It is drawn from near by only.
extends RefCounted

const ArmorMesh := preload("res://scripts/world/armor_mesh.gd")
const Crest := preload("res://scripts/ui/crest.gd")
const SEEN: float = 22.0  # from how far, metres
const ACROSS: int = 6
const DOWN: int = 9
const HALF: float = 0.62  # radians to either side of the middle of the back
const TOP: float = 0.87  # of the cloak's height
const SHAWL_TOP: float = 0.87
const TALL: float = 0.27  # as a rule: as much as makes it as high as it is wide on the body it is for, within these
const TALLNESS := Vector2(0.2, 0.36)
const OFF: float = 0.05  # how far off the cloth (in the socket's own unit)

static var _spots: Dictionary = {}  # "piece|how tall" -> the patch's points round the unit socket
static var _meshes: Dictionary = {}  # "body|piece" -> ArrayMesh
static var _materials: Dictionary = {}  # crest -> its material


## The patch for what is worn on a body's back, or null when there is none to be sewn on. `cloak`: the worn mesh.
static func sew(model_id: String, piece: String, crest: int, cloak: MeshInstance3D) -> MeshInstance3D:
	var tex: Texture2D = Crest.texture(crest)
	var mesh: ArrayMesh = _mesh(model_id, piece) if tex != null else null
	if mesh == null:
		return null
	var out: MeshInstance3D = MeshInstance3D.new()
	out.name = "Crest"
	out.mesh = mesh
	out.skin = cloak.skin
	out.skeleton = cloak.skeleton
	out.material_override = _material(crest, tex)
	out.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	out.visibility_range_end = SEEN
	cloak.get_parent().add_child(out)
	return out


static func _material(crest: int, tex: Texture2D) -> StandardMaterial3D:
	if _materials.has(crest):
		return _materials[crest] as StandardMaterial3D
	if _materials.size() >= Crest.KEEP:
		_materials.clear()
	var m: StandardMaterial3D = StandardMaterial3D.new()
	m.albedo_texture = tex
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR
	m.alpha_scissor_threshold = 0.5
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	m.roughness = 0.9
	_materials[crest] = m
	return m


static func _mesh(model_id: String, piece: String) -> ArrayMesh:
	var key: String = "%s|%s" % [model_id, piece]
	if _meshes.has(key):
		return _meshes[key] as ArrayMesh
	var out: ArrayMesh = null
	var socket: Dictionary = ArmorMesh.socket_of(model_id, "cloak")
	var spots: PackedVector3Array = _spots_on(piece, TALL)
	if not socket.is_empty() and not spots.is_empty():
		var at: PackedVector3Array = ArmorMesh.bent(socket, spots)
		var mid: int = DOWN / 2 * (ACROSS + 1)
		var wide: float = at[mid].distance_to(at[mid + ACROSS])
		var high: float = at[ACROSS / 2].distance_to(at[DOWN * (ACROSS + 1) + ACROSS / 2])
		spots = _spots_on(piece, snappedf(clampf(TALL * wide / maxf(high, 0.01), TALLNESS.x, TALLNESS.y), 0.02))
		at = ArmorMesh.bent(socket, spots)
		var rig: Array = ArmorMesh.rigged(socket, spots)
		var a: Array = []
		a.resize(Mesh.ARRAY_MAX)
		var uv: PackedVector2Array = PackedVector2Array()
		var n: PackedVector3Array = PackedVector3Array()
		var b: PackedInt32Array = PackedInt32Array()
		var w: PackedFloat32Array = PackedFloat32Array()
		b.resize(at.size() * 4)
		w.resize(at.size() * 4)
		for i: int in range(at.size()):
			var c: int = i % (ACROSS + 1)
			var r: int = i / (ACROSS + 1)
			uv.append(Vector2(float(c) / ACROSS, float(r) / DOWN))
			var side: Vector3 = at[i + 1 if c < ACROSS else i] - at[i if c < ACROSS else i - 1]
			var down: Vector3 = at[i + ACROSS + 1 if r < DOWN else i] - at[i if r < DOWN else i - ACROSS - 1]
			var out_: Vector3 = side.cross(down).normalized()
			n.append(out_ if out_.z < 0.0 else -out_)  # (the back is toward -z)
			var k: int = 0
			for j: int in (rig[i] as Dictionary):
				b[i * 4 + k] = j
				w[i * 4 + k] = float((rig[i] as Dictionary)[j])
				k += 1
		var idx: PackedInt32Array = PackedInt32Array()
		for r: int in range(DOWN):
			for c: int in range(ACROSS):
				var i: int = r * (ACROSS + 1) + c
				idx.append_array(PackedInt32Array([i, i + 1, i + ACROSS + 2, i, i + ACROSS + 2, i + ACROSS + 1]))
		a[Mesh.ARRAY_VERTEX] = at
		a[Mesh.ARRAY_NORMAL] = n
		a[Mesh.ARRAY_TEX_UV] = uv
		a[Mesh.ARRAY_BONES] = b
		a[Mesh.ARRAY_WEIGHTS] = w
		a[Mesh.ARRAY_INDEX] = idx
		out = ArrayMesh.new()
		out.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
	_meshes[key] = out
	return out


## Where the patch lies: row by row from its top, from the left as one looks at the back, just off whatever of the piece is
## furthest out there.
static func _spots_on(piece: String, tall: float) -> PackedVector3Array:
	var key: String = "%s|%.2f" % [piece, tall]
	if _spots.has(key):
		return _spots[key] as PackedVector3Array
	var tris: PackedVector3Array = ArmorMesh.triangles_of(piece, "cloak")
	var out: PackedVector3Array = PackedVector3Array()
	if not tris.is_empty():
		var far: PackedFloat32Array = PackedFloat32Array()
		var top: float = SHAWL_TOP if piece.begins_with("shawl") else TOP
		for r: int in range(DOWN + 1):
			for c: int in range(ACROSS + 1):
				var way: float = -PI / 2.0 + HALF * (1.0 - 2.0 * c / ACROSS)  # (behind; the wearer's left is on the left of their back)
				var dir: Vector3 = Vector3(cos(way), 0.0, sin(way))
				var y: float = top - tall * r / DOWN
				var most: float = 1.0
				for at: float in [y - tall / DOWN / 3.0, y, y + tall / DOWN / 3.0]:
					for t: int in range(0, tris.size(), 3):
						if minf(tris[t].y, minf(tris[t + 1].y, tris[t + 2].y)) > at or maxf(tris[t].y, maxf(tris[t + 1].y, tris[t + 2].y)) < at:
							continue
						var hit: Variant = Geometry3D.ray_intersects_triangle(dir * 3.0 + Vector3(0.0, at, 0.0), -dir, tris[t], tris[t + 1], tris[t + 2])
						if hit is Vector3:
							most = maxf(most, Vector2((hit as Vector3).x, (hit as Vector3).z).length())
				far.append(most)
				out.append(dir + Vector3(0.0, y, 0.0))
		# A cloth over a rim or a stud hangs clear on both sides of it: each point goes as far out as its neighbours.
		for i: int in range(out.size()):
			var most: float = far[i]
			for d: Vector2i in [Vector2i(-1, 0), Vector2i(1, 0), Vector2i(0, -1), Vector2i(0, 1)]:
				var c: int = i % (ACROSS + 1) + d.x
				var r: int = i / (ACROSS + 1) + d.y
				if c >= 0 and c <= ACROSS and r >= 0 and r <= DOWN:
					most = maxf(most, far[r * (ACROSS + 1) + c])
			out[i] = Vector3(out[i].x * (most + OFF), out[i].y, out[i].z * (most + OFF))
	_spots[key] = out
	return out
