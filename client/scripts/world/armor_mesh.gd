## Phase 72: the armour a character is seen in: headgear, shoulders, gloves, belt and boots over the body's own outfit.
## Each piece is modelled once round sockets of unit size (data/armor_pieces.json, tools/blender/build_armor.py) and bent
## here to where those sockets lie on the body (data/armor_fit.json, tools/armor_fit.py), painted in its tier's colours
## (visuals.json "armor_looks") and joined with whatever else is worn into one mesh on the body's own skeleton: a
## character in five pieces costs one more draw, and saves those of the garments it takes the place of.
extends RefCounted

const FIT_PATH: String = "res://data/armor_fit.json"
const PIECES_PATH: String = "res://data/armor_pieces.json"
## The order pieces are joined in, and the equipment each is worn as.
const SLOTS: Array[String] = ["head", "shoulders", "hands", "waist", "feet"]
const PALETTE: Array[String] = ["main", "second", "trim", "strap", "gem", "dark", "soft"]
## How a slot of the palette takes the light: [roughness, metal]. The last one glows in the look's gem colour.
const FINISHES: Dictionary = {"cloth": [0.92, 0.0], "leather": [0.68, 0.0], "steel": [0.5, 0.15], "polished": [0.34, 0.25], "gem": [0.18, 0.1], "glow": [0.4, 0.0]}
## Meshes and fitted pieces kept for the next one who wears the same; past this many they are all let go at once.
const KEEP_MESHES: int = 160
const KEEP_PARTS: int = 700
const SHADE_FULL: float = 200.0  # (armor_parts.py: 200 is a colour as it is, 255 an edge that catches the light)

static var _fit: Dictionary = {}
static var _pieces: Dictionary = {}
static var _angles: int = 24
static var _loaded: bool = false
static var _parts: Dictionary = {}  # "body|piece|look" -> {v, n, c, uv, b, w}
static var _meshes: Dictionary = {}  # "body|worn" -> ArrayMesh
static var _decoded: Dictionary = {}  # piece id -> its parts, unpacked
static var _material: StandardMaterial3D = null
static var _look_rows: Dictionary = {}  # look id -> its row in the finish texture


static func _load() -> void:
	if _loaded:
		return
	_loaded = true
	var fit: Variant = JSON.parse_string(FileAccess.get_file_as_string(FIT_PATH))
	var pieces: Variant = JSON.parse_string(FileAccess.get_file_as_string(PIECES_PATH))
	if not fit is Dictionary or not pieces is Dictionary:
		push_warning("armor: %s or %s could not be read; armour is not drawn" % [FIT_PATH, PIECES_PATH])
		return
	_fit = (fit as Dictionary).get("bodies", {})
	_angles = maxi(4, int((fit as Dictionary).get("angles", 24)))
	_pieces = (pieces as Dictionary).get("pieces", {})


static func fits(model_id: String) -> bool:
	_load()
	return _fit.has(model_id)


static func has_piece(piece_id: String) -> bool:
	_load()
	return _pieces.has(piece_id)


## The mesh nodes of a body that what is worn takes the place of. `worn`: {slot: {"piece", "look"}}.
static func hidden_by(model_id: String, worn: Dictionary) -> Array[String]:
	_load()
	var out: Array[String] = []
	if not _fit.has(model_id):
		return out
	var hides: Dictionary = (_fit[model_id] as Dictionary).get("hides", {}) as Dictionary
	for slot: String in worn.keys():
		var piece: String = str((worn[slot] as Dictionary).get("piece", ""))
		if not _pieces.has(piece):
			continue
		var gone: Array = (hides.get(slot, []) as Array).duplicate()
		if bool((_pieces[piece] as Dictionary).get("closed", false)):
			gone.append_array(hides.get("face", []) as Array)
		for n: Variant in gone:
			out.append(str(n))
	return out


## Puts what is worn on a body: a mesh beside its own, and the garments it covers out of sight. Returns the new mesh
## instance, or null when there is nothing to draw or the body has no fit.
static func dress(model_id: String, instance: Node3D, worn: Dictionary, looks: Dictionary) -> MeshInstance3D:
	if worn.is_empty() or not fits(model_id):
		return null
	var like: MeshInstance3D = null
	for n: Node in instance.find_children("*", "MeshInstance3D", true, false):
		var mi: MeshInstance3D = n as MeshInstance3D
		if mi.skin != null and not mi.skeleton.is_empty():
			like = mi
			break
	if like == null:
		return null
	var mesh: ArrayMesh = mesh_for(model_id, worn, looks)
	if mesh == null:
		return null
	for n: String in hidden_by(model_id, worn):
		var old: Node3D = instance.find_child(n, true, false) as Node3D
		if old != null:
			old.visible = false
	var out: MeshInstance3D = MeshInstance3D.new()
	out.name = "WornArmor"
	out.mesh = mesh
	out.skin = _skin_of(model_id, like)
	out.skeleton = like.skeleton
	like.get_parent().add_child(out)
	return out


## The body's own binds in the order the fit names its bones (the file's order, which an importer need not keep).
static func _skin_of(model_id: String, like: MeshInstance3D) -> Skin:
	var joints: Array = (_fit[model_id] as Dictionary).get("joints", []) as Array
	var sk: Skeleton3D = like.get_node_or_null(like.skeleton) as Skeleton3D
	var skin: Skin = like.skin
	var at: Dictionary = {}
	for i: int in range(skin.get_bind_count()):
		var n: String = str(skin.get_bind_name(i))
		if n == "" and sk != null and skin.get_bind_bone(i) >= 0:
			n = sk.get_bone_name(skin.get_bind_bone(i))
		at[n] = i
	var same: bool = joints.size() == skin.get_bind_count()
	for i: int in range(joints.size()):
		same = same and int(at.get(str(joints[i]), -1)) == i
	if same:
		return skin
	var out: Skin = Skin.new()
	for j: Variant in joints:
		out.add_named_bind(str(j), skin.get_bind_pose(int(at[str(j)])) if at.has(str(j)) else Transform3D.IDENTITY)
	return out


static func mesh_for(model_id: String, worn: Dictionary, looks: Dictionary) -> ArrayMesh:
	_load()
	var key: String = model_id
	for slot: String in SLOTS:
		if worn.has(slot):
			key += "|%s:%s" % [(worn[slot] as Dictionary).get("piece", ""), (worn[slot] as Dictionary).get("look", "")]
	if _meshes.has(key):
		return _meshes[key] as ArrayMesh
	var v: PackedVector3Array = PackedVector3Array()
	var n: PackedVector3Array = PackedVector3Array()
	var c: PackedColorArray = PackedColorArray()
	var uv: PackedVector2Array = PackedVector2Array()
	var b: PackedInt32Array = PackedInt32Array()
	var w: PackedFloat32Array = PackedFloat32Array()
	for slot: String in SLOTS:
		if not worn.has(slot):
			continue
		var p: Dictionary = _part(model_id, slot, str((worn[slot] as Dictionary).get("piece", "")), str((worn[slot] as Dictionary).get("look", "")), looks)
		if p.is_empty():
			continue
		v.append_array(p["v"] as PackedVector3Array)
		n.append_array(p["n"] as PackedVector3Array)
		c.append_array(p["c"] as PackedColorArray)
		uv.append_array(p["uv"] as PackedVector2Array)
		b.append_array(p["b"] as PackedInt32Array)
		w.append_array(p["w"] as PackedFloat32Array)
	var mesh: ArrayMesh = null
	if not v.is_empty():
		var a: Array = []
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX] = v
		a[Mesh.ARRAY_NORMAL] = n
		a[Mesh.ARRAY_COLOR] = c
		a[Mesh.ARRAY_TEX_UV] = uv
		a[Mesh.ARRAY_BONES] = b
		a[Mesh.ARRAY_WEIGHTS] = w
		mesh = ArrayMesh.new()
		mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
		mesh.surface_set_material(0, material(looks))
	if _meshes.size() >= KEEP_MESHES:
		_meshes.clear()
	_meshes[key] = mesh
	return mesh


## One worn piece on one body in one tier's colours, as flat triangles ready to be joined.
static func _part(model_id: String, slot: String, piece_id: String, look_id: String, looks: Dictionary) -> Dictionary:
	if not _pieces.has(piece_id) or not looks.has(look_id):
		return {}
	var key: String = "%s|%s|%s" % [model_id, piece_id, look_id]
	if _parts.has(key):
		return _parts[key] as Dictionary
	material(looks)  # (gives each look its row)
	var body: Dictionary = _fit[model_id] as Dictionary
	var sockets: Dictionary = body["sockets"] as Dictionary
	var piece: Dictionary = _pieces[piece_id] as Dictionary
	var paint: Dictionary = _paint(looks[look_id] as Dictionary, int(_look_rows.get(look_id, 0)))
	var out: Dictionary = {"v": PackedVector3Array(), "n": PackedVector3Array(), "c": PackedColorArray(), "uv": PackedVector2Array(),
		"b": PackedInt32Array(), "w": PackedFloat32Array()}
	if slot == "hands" or slot == "feet":
		_add_skin(body.get("glove" if slot == "hands" else "sole", {}) as Dictionary, int(piece.get("skin", 0)), paint, out)
	for part: Dictionary in _unpacked(piece_id):
		var socket: String = str(part["socket"])
		for name: String in ([socket] if sockets.has(socket) else [socket + "_l", socket + "_r"]):
			if sockets.has(name):
				_add_fitted(sockets[name] as Dictionary, (body["joints"] as Array).find((sockets[name] as Dictionary)["bone"]), part, paint, out)
	if _parts.size() >= KEEP_PARTS:
		_parts.clear()
	_parts[key] = out
	return out


static func _unpacked(piece_id: String) -> Array:
	if _decoded.has(piece_id):
		return _decoded[piece_id] as Array
	var out: Array = []
	for p: Dictionary in (_pieces[piece_id] as Dictionary)["parts"]:
		var flat: PackedFloat32Array = Marshalls.base64_to_raw(str(p["points"])).to_float32_array()
		var points: PackedVector3Array = PackedVector3Array()
		points.resize(flat.size() / 3)
		for i: int in range(points.size()):
			points[i] = Vector3(flat[i * 3], flat[i * 3 + 1], flat[i * 3 + 2])
		out.append({"socket": p["socket"], "points": points, "corners": Marshalls.base64_to_raw(str(p["corners"])).to_int32_array(),
			"slots": Marshalls.base64_to_raw(str(p["slots"])), "shades": Marshalls.base64_to_raw(str(p["shades"]))})
	_decoded[piece_id] = out
	return out


## Where a socket puts the points of a part.
static func bent(socket: Dictionary, points: PackedVector3Array) -> PackedVector3Array:
	var out: PackedVector3Array = PackedVector3Array()
	out.resize(points.size())
	var reach: Array = socket["reach"] as Array
	if str(socket["kind"]) == "box":
		var mid: Vector3 = _v3(socket["mid"])
		var turn: Basis = Basis(Vector3.BACK, deg_to_rad(float(socket.get("turn", 0.0))))
		var flip: float = -1.0 if bool(socket.get("mirror", false)) else 1.0
		var lo: Vector3 = Vector3(float(reach[0]), float(reach[2]), float(reach[4]))
		var hi: Vector3 = Vector3(float(reach[1]), float(reach[3]), float(reach[5]))
		for i: int in range(points.size()):
			var p: Vector3 = points[i]
			p = Vector3(p.x * (hi.x if p.x > 0.0 else lo.x) * flip, p.y * (hi.y if p.y > 0.0 else lo.y), p.z * (hi.z if p.z > 0.0 else lo.z))
			out[i] = mid + turn * p
		return out
	var mids: Array = socket["mid"] as Array
	var rings: int = mids.size()
	var axes: Array = socket["axes"] as Array
	var ax: Vector3 = _v3(axes[0])
	var az: Vector3 = _v3(axes[1])
	var along: Vector3 = _v3(socket["along"])
	var size: float = float(socket["size"])
	for i: int in range(points.size()):
		var p: Vector3 = points[i]
		var at: float = clampf(p.y, 0.0, 1.0) * (rings - 1)
		var r0: int = mini(int(at), rings - 2)
		var t: float = at - r0
		var a: float = fposmod(atan2(p.z, p.x), TAU) / TAU * _angles
		var a0: int = int(a) % _angles
		var a1: int = (a0 + 1) % _angles
		var f: float = a - floorf(a)
		var ring0: Array = reach[r0] as Array
		var ring1: Array = reach[r0 + 1] as Array
		var r: float = lerpf(lerpf(float(ring0[a0]), float(ring0[a1]), f), lerpf(float(ring1[a0]), float(ring1[a1]), f), t)
		var far: float = Vector2(p.x, p.z).length()
		r = r + (far - 1.0) * size if far >= 1.0 else r * far
		var d: Vector3 = (ax * p.x + az * p.z).normalized() if far > 0.0001 else Vector3.ZERO
		out[i] = _v3(mids[r0]).lerp(_v3(mids[r0 + 1]), t) + along * (p.y - clampf(p.y, 0.0, 1.0)) + d * r
	return out


## Whether a socket turns a part inside out (a right hand from a left one), so that its triangles need winding back.
static func turned(socket: Dictionary) -> bool:
	if str(socket["kind"]) == "box":
		return bool(socket.get("mirror", false))
	var axes: Array = socket["axes"] as Array
	return _v3(axes[0]).cross(_v3(socket["along"])).dot(_v3(axes[1])) < 0.0


static func _add_fitted(socket: Dictionary, bone: int, part: Dictionary, paint: Dictionary, out: Dictionary) -> void:
	var at: PackedVector3Array = bent(socket, part["points"] as PackedVector3Array)
	_add(at, part["corners"] as PackedInt32Array, part["slots"] as PackedByteArray, part["shades"] as PackedByteArray, turned(socket), paint, out)
	var many: int = (part["corners"] as PackedInt32Array).size()
	var b: PackedInt32Array = PackedInt32Array()
	var w: PackedFloat32Array = PackedFloat32Array()
	b.resize(many * 4)  # (zeros)
	w.resize(many * 4)
	for i: int in range(many):
		b[i * 4] = maxi(bone, 0)
		w[i * 4] = 1.0
	_join(out, "b", b)
	_join(out, "w", w)


## The body's own hands or feet, a little larger, in the piece's colour: gloves and shoes that move as they do.
static func _add_skin(shell: Dictionary, slot: int, paint: Dictionary, out: Dictionary) -> void:
	if shell.is_empty():
		return
	var flat: PackedFloat32Array = Marshalls.base64_to_raw(str(shell["pos"])).to_float32_array()
	var tri: PackedInt32Array = Marshalls.base64_to_raw(str(shell["tri"])).to_int32_array()
	var bones: PackedInt32Array = Marshalls.base64_to_raw(str(shell["bones"])).to_int32_array()
	var weights: PackedFloat32Array = Marshalls.base64_to_raw(str(shell["weights"])).to_float32_array()
	var points: PackedVector3Array = PackedVector3Array()
	points.resize(flat.size() / 3)
	for i: int in range(points.size()):
		points[i] = Vector3(flat[i * 3], flat[i * 3 + 1], flat[i * 3 + 2])
	var slots: PackedByteArray = PackedByteArray()
	slots.resize(tri.size() / 3)
	slots.fill(slot)
	var shades: PackedByteArray = PackedByteArray()
	shades.resize(tri.size())
	shades.fill(168)
	_add(points, tri, slots, shades, false, paint, out)
	var b: PackedInt32Array = PackedInt32Array()
	var w: PackedFloat32Array = PackedFloat32Array()
	b.resize(tri.size() * 4)
	w.resize(tri.size() * 4)
	for i: int in range(tri.size()):
		var from: int = tri[i - i % 3 + (3 - i % 3) % 3]  # (_add winds each triangle the other way: 0, 2, 1)
		for k: int in range(4):
			b[i * 4 + k] = bones[from * 4 + k]
			w[i * 4 + k] = weights[from * 4 + k]
	_join(out, "b", b)
	_join(out, "w", w)


static func _add(at: PackedVector3Array, corners: PackedInt32Array, slots: PackedByteArray, shades: PackedByteArray, flip: bool, paint: Dictionary, out: Dictionary) -> void:
	var many: int = corners.size()
	var v: PackedVector3Array = PackedVector3Array()
	var n: PackedVector3Array = PackedVector3Array()
	var c: PackedColorArray = PackedColorArray()
	var uv: PackedVector2Array = PackedVector2Array()
	v.resize(many)
	n.resize(many)
	c.resize(many)
	uv.resize(many)
	var colours: PackedColorArray = paint["colours"]
	var uvs: PackedVector2Array = paint["uvs"]
	# Godot's front faces are wound clockwise; the parts are modelled anticlockwise, as glTF is.
	var second: int = 1 if flip else 2
	for t: int in range(slots.size()):
		var i: int = t * 3
		var i1: int = i + second
		var i2: int = i + 3 - second
		var p0: Vector3 = at[corners[i]]
		var p1: Vector3 = at[corners[i1]]
		var p2: Vector3 = at[corners[i2]]
		var up: Vector3 = (p2 - p0).cross(p1 - p0).normalized()
		var s: int = slots[t]
		v[i] = p0
		v[i + 1] = p1
		v[i + 2] = p2
		n[i] = up
		n[i + 1] = up
		n[i + 2] = up
		var base: Color = colours[s]
		c[i] = _lit(base, shades[i])
		c[i + 1] = _lit(base, shades[i1])
		c[i + 2] = _lit(base, shades[i2])
		uv[i] = uvs[s]
		uv[i + 1] = uvs[s]
		uv[i + 2] = uvs[s]
	_join(out, "v", v)
	_join(out, "n", n)
	_join(out, "c", c)
	_join(out, "uv", uv)


## (A packed array in a dictionary is handed out as a copy: it has to be put back.)
static func _join(out: Dictionary, key: String, more: Variant) -> void:
	var a: Variant = out[key]
	a.append_array(more)
	out[key] = a


static func _lit(base: Color, shade: int) -> Color:
	var k: float = shade / SHADE_FULL
	return Color(minf(base.r * k, 1.0), minf(base.g * k, 1.0), minf(base.b * k, 1.0), 1.0)


## A look's colours, as they are written (the material says they are sRGB), and where in the finish texture each slot of the palette lies.
static func _paint(look: Dictionary, row: int) -> Dictionary:
	var colours: PackedColorArray = PackedColorArray()
	var uvs: PackedVector2Array = PackedVector2Array()
	var names: Array = FINISHES.keys()
	for slot: String in PALETTE:
		var spec: Array = look.get(slot, ["#808080", "cloth"]) as Array
		colours.append(Color.html(str(spec[0])))
		uvs.append(Vector2((maxi(0, names.find(str(spec[1]))) + 0.5) / names.size(), (row + 0.5) / maxi(1, _look_rows.size())))
	return {"colours": colours, "uvs": uvs}


## One material for all armour: a small texture says how rough and how much of a metal each finish is, and what glows.
static func material(looks: Dictionary) -> StandardMaterial3D:
	if _material != null:
		return _material
	var names: Array = FINISHES.keys()
	var ids: Array = looks.keys()
	ids.sort()
	var rows: int = maxi(1, ids.size())
	var finish: Image = Image.create(names.size(), rows, false, Image.FORMAT_RGB8)
	var glow: Image = Image.create(names.size(), rows, false, Image.FORMAT_RGB8)
	glow.fill(Color.BLACK)
	for y: int in range(rows):
		for x: int in range(names.size()):
			var f: Array = FINISHES[names[x]] as Array
			finish.set_pixel(x, y, Color(0.0, float(f[0]), float(f[1])))
		if y < ids.size():
			_look_rows[ids[y]] = y
			var gem: Array = (looks[ids[y]] as Dictionary).get("gem", ["#000000", "gem"]) as Array
			if str(gem[1]) == "glow":
				glow.set_pixel(names.find("glow"), y, Color.html(str(gem[0])))
	var tex: ImageTexture = ImageTexture.create_from_image(finish)
	_material = StandardMaterial3D.new()
	_material.resource_name = "worn_armor"
	_material.vertex_color_use_as_albedo = true
	_material.vertex_color_is_srgb = true
	_material.cull_mode = BaseMaterial3D.CULL_DISABLED
	_material.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	_material.roughness = 1.0
	_material.roughness_texture = tex
	_material.roughness_texture_channel = BaseMaterial3D.TEXTURE_CHANNEL_GREEN
	_material.metallic = 1.0
	_material.metallic_texture = tex
	_material.metallic_texture_channel = BaseMaterial3D.TEXTURE_CHANNEL_BLUE
	_material.emission_enabled = true
	_material.emission = Color.BLACK
	_material.emission_texture = ImageTexture.create_from_image(glow)
	_material.emission_energy_multiplier = 1.4
	return _material


static func _v3(a: Variant) -> Vector3:
	return Vector3(float((a as Array)[0]), float((a as Array)[1]), float((a as Array)[2]))


## For the tests: forget everything built so far.
static func forget() -> void:
	_parts.clear()
	_meshes.clear()
