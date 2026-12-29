## Phase 72: the armour a character is seen in: headgear, shoulders, gloves, belt and boots over the body's own outfit;
## Phase 73: and its chest, sleeves, bracers, leggings and cloak.
## Each piece is modelled once round sockets of unit size (data/armor_pieces.json, tools/blender/build_armor.py) and bent
## here to where those sockets lie on the body (data/armor_fit.json, tools/armor_fit.py), painted in its tier's colours
## (visuals.json "armor_looks") and joined with whatever else is worn into one mesh on the body's own skeleton: a
## character in five pieces costs one more draw, and saves those of the garments it takes the place of.
extends RefCounted

const FIT_PATH: String = "res://data/armor_fit.json"
const PIECES_PATH: String = "res://data/armor_pieces.json"
## The order pieces are joined in, and the equipment each is worn as.
const HeadMesh := preload("res://scripts/world/head_mesh.gd")
const SLOTS: Array[String] = ["head", "face", "shoulders", "hands", "waist", "feet", "chest", "arms", "wrist1", "wrist2", "legs", "back"]
## Phase 73: what is cut from the body itself for a slot, and the one side a slot is worn on (else both).
const SHELLS: Dictionary = {"hands": "glove", "feet": "sole", "arms": "sleeve", "legs": "hose"}
const SIDES: Dictionary = {"wrist1": "_l", "wrist2": "_r"}
## The bones a cloak hangs from (the fit's "extra"): dress() adds them, CharacterVisual swings them.
const CLOAK_BONES: Array[String] = ["cloak_1", "cloak_2"]
const PALETTE: Array[String] = ["main", "second", "trim", "strap", "gem", "dark", "soft"]
## How a slot of the palette takes the light: [roughness, metal]. The last one glows in the look's gem colour.
const FINISHES: Dictionary = {"cloth": [0.92, 0.0], "leather": [0.68, 0.0], "steel": [0.5, 0.15], "polished": [0.34, 0.25], "gem": [0.18, 0.1], "glow": [0.4, 0.0]}
## Meshes and fitted pieces kept for the next one who wears the same; past this many they are all let go at once.
const KEEP_MESHES: int = 160
const KEEP_PARTS: int = 700
const FINE: int = 128  # (armor_parts.py: set on the slot of a triangle too small to see from afar)
const SHADE_FULL: float = 200.0  # (armor_parts.py: 200 is a colour as it is, 255 an edge that catches the light)

static var _fit: Dictionary = {}
static var _pieces: Dictionary = {}
static var _angles: int = 24
static var _loaded: bool = false
static var _parts: Dictionary = {}  # "body|piece|look" -> {v, n, c, uv, b, w}
static var _meshes: Dictionary = {}  # "body|worn" -> ArrayMesh
static var _decoded: Dictionary = {}  # piece id -> its parts, unpacked
static var _material: StandardMaterial3D = null
static var _skins: Dictionary = {}  # body id -> its Skin with the cloak's bones
static var _built_in: int = -1  # the frame the last far mesh was built in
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
		if slot == "face":
			gone.clear()  # (the garments of that name go only under a closed helmet)
		for n: Variant in gone:
			out.append(str(n))
	return out


## Phase 75: what a body wears on its head and face (hair, a beard, a hood, glasses): all of it goes with the head.
static func head_garments(model_id: String) -> Array[String]:
	_load()
	var out: Array[String] = []
	var hides: Dictionary = (_fit.get(model_id, {}) as Dictionary).get("hides", {}) as Dictionary
	for slot: String in ["head", "face"]:
		for n: Variant in (hides.get(slot, []) as Array):
			out.append(str(n))
	return out


## Phase 75: whether a closed helmet or a veil covers the beard, and whether headgear covers the hair.
static func covers_beard(worn: Dictionary) -> bool:
	_load()
	for slot: String in ["head", "face"]:
		if worn.has(slot) and bool((_pieces.get(str((worn[slot] as Dictionary).get("piece", "")), {}) as Dictionary).get("closed", false)):
			return true
	return false


static func covers_hair(worn: Dictionary) -> bool:
	_load()
	return worn.has("head") and _pieces.has(str((worn["head"] as Dictionary).get("piece", "")))


## What of it is drawn: no mask under a closed helmet, nor on a head that was not chosen (Phase 75: it is fitted to the face).
static func _drawn(slot: String, worn: Dictionary, head: Dictionary) -> bool:
	if not worn.has(slot):
		return false
	if slot != "face":
		return true
	return not head.is_empty() and not (worn.has("head") and bool((_pieces.get(str((worn["head"] as Dictionary).get("piece", "")), {}) as Dictionary).get("closed", false)))


## Puts what is worn on a body: a mesh beside its own, and the garments it covers out of sight. Returns the new mesh
## instance, or null when there is nothing to draw or the body has no fit.
static func dress(model_id: String, instance: Node3D, worn: Dictionary, looks: Dictionary, head: Dictionary = {}) -> MeshInstance3D:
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
	var mesh: ArrayMesh = mesh_for(model_id, worn, looks, false, head)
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
	if worn.has("back"):
		out.skin = _with_cloak(model_id, like, out.skin)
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


## Phase 73: gives the skeleton the two bones a cloak hangs from, and a skin that knows them.
static func _with_cloak(model_id: String, like: MeshInstance3D, skin: Skin) -> Skin:
	var sk: Skeleton3D = like.get_node_or_null(like.skeleton) as Skeleton3D
	var extra: Array = (_fit[model_id] as Dictionary).get("extra", []) as Array
	if sk == null or extra.is_empty():
		return skin
	for e: Dictionary in extra:
		if sk.find_bone(str(e["name"])) < 0:
			var parent: int = sk.find_bone(str(e["parent"]))
			var bone: int = sk.add_bone(str(e["name"]))
			sk.set_bone_parent(bone, parent)
			var rest: Transform3D = sk.get_bone_global_rest(parent).affine_inverse() * Transform3D(Basis.IDENTITY, _v3(e["at"]))
			sk.set_bone_rest(bone, rest)
			sk.reset_bone_pose(bone)
	if _skins.has(model_id):
		return _skins[model_id] as Skin
	var out: Skin = Skin.new()
	var joints: Array = (_fit[model_id] as Dictionary).get("joints", []) as Array
	for i: int in range(joints.size()):
		out.add_named_bind(str(joints[i]), skin.get_bind_pose(i))
	for e: Dictionary in extra:
		out.add_named_bind(str(e["name"]), Transform3D(Basis.IDENTITY, -_v3(e["at"])))
	_skins[model_id] = out
	return out


## The mesh of what is worn. `far`: as it is drawn from some way off, without its rims, studs and cords. One of those is
## built in a frame at most (null: ask again), so that a crowd walking away costs no frame its time.
## `head` ({"people", "look"}, Phase 75): the head that was chosen, which headgear and masks are fitted to.
static func mesh_for(model_id: String, worn: Dictionary, looks: Dictionary, far: bool = false, head: Dictionary = {}) -> ArrayMesh:
	_load()
	var key: String = model_id + ("~" if far else "")
	for slot: String in SLOTS:
		if _drawn(slot, worn, head):
			key += "|%s%s%s:%s" % [SIDES.get(slot, ""), _head_key(slot, head), (worn[slot] as Dictionary).get("piece", ""), (worn[slot] as Dictionary).get("look", "")]
	if _meshes.has(key):
		return _meshes[key] as ArrayMesh
	if far:
		if _built_in == Engine.get_process_frames():
			return null
		_built_in = Engine.get_process_frames()
	var v: PackedVector3Array = PackedVector3Array()
	var n: PackedVector3Array = PackedVector3Array()
	var c: PackedColorArray = PackedColorArray()
	var uv: PackedVector2Array = PackedVector2Array()
	var b: PackedInt32Array = PackedInt32Array()
	var w: PackedFloat32Array = PackedFloat32Array()
	for slot: String in SLOTS:
		if not _drawn(slot, worn, head):
			continue
		var p: Dictionary = _part(model_id, slot, str((worn[slot] as Dictionary).get("piece", "")), str((worn[slot] as Dictionary).get("look", "")), looks, far, head)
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


## What of a chosen head a slot's fit hangs on: the people for headgear, the face too for a mask.
static func _head_key(slot: String, head: Dictionary) -> String:
	if head.is_empty() or (slot != "head" and slot != "face"):
		return ""
	return str(head["people"]) + (str(HeadMesh.unpack(int(head["look"]))[HeadMesh.FACE]) if slot == "face" else "") + "/"


## One worn piece on one body in one tier's colours, as flat triangles ready to be joined.
static func _part(model_id: String, slot: String, piece_id: String, look_id: String, looks: Dictionary, far: bool = false, head: Dictionary = {}) -> Dictionary:
	if not _pieces.has(piece_id) or not looks.has(look_id):
		return {}
	var key: String = "%s|%s%s%s|%s%s" % [model_id, _head_key(slot, head), piece_id, SIDES.get(slot, ""), look_id, "~" if far else ""]
	if _parts.has(key):
		return _parts[key] as Dictionary
	material(looks)  # (gives each look its row)
	var body: Dictionary = _fit[model_id] as Dictionary
	var sockets: Dictionary = body["sockets"] as Dictionary
	if not head.is_empty() and body.has("head_at"):
		var people: String = str(head["people"])
		sockets = sockets.duplicate()
		sockets["head"] = HeadMesh.socket(people, "head", _v3(body["head_at"]))
		sockets["mask"] = HeadMesh.socket(people, "mask:%d" % HeadMesh.unpack(int(head["look"]))[HeadMesh.FACE], _v3(body["head_at"]))
		for n: String in ["head", "mask"]:
			if (sockets[n] as Dictionary).is_empty():
				sockets.erase(n)
	var piece: Dictionary = _pieces[piece_id] as Dictionary
	var paint: Dictionary = _paint(looks[look_id] as Dictionary, int(_look_rows.get(look_id, 0)))
	var out: Dictionary = {"v": PackedVector3Array(), "n": PackedVector3Array(), "c": PackedColorArray(), "uv": PackedVector2Array(),
		"b": PackedInt32Array(), "w": PackedFloat32Array()}
	if SHELLS.has(slot):
		_add_skin(body.get(SHELLS[slot], {}) as Dictionary, int(piece.get("skin", 0)), paint, out)
	for part: Dictionary in _unpacked(piece_id, far):
		var socket: String = str(part["socket"])
		var names: Array = [socket + str(SIDES[slot])] if SIDES.has(slot) else ([socket] if sockets.has(socket) else [socket + "_l", socket + "_r"])
		for name: String in names:
			if sockets.has(name):
				_add_fitted(sockets[name] as Dictionary, (body["joints"] as Array).find((sockets[name] as Dictionary)["bone"]), part, paint, out)
	if _parts.size() >= KEEP_PARTS:
		_parts.clear()
	_parts[key] = out
	return out


static func _unpacked(piece_id: String, far: bool = false) -> Array:
	var key: String = piece_id + ("~" if far else "")
	if _decoded.has(key):
		return _decoded[key] as Array
	var out: Array = []
	for p: Dictionary in (_pieces[piece_id] as Dictionary)["parts"]:
		var flat: PackedFloat32Array = Marshalls.base64_to_raw(str(p["points"])).to_float32_array()
		var points: PackedVector3Array = PackedVector3Array()
		points.resize(flat.size() / 3)
		for i: int in range(points.size()):
			points[i] = Vector3(flat[i * 3], flat[i * 3 + 1], flat[i * 3 + 2])
		var corners: PackedInt32Array = Marshalls.base64_to_raw(str(p["corners"])).to_int32_array()
		var slots: PackedByteArray = Marshalls.base64_to_raw(str(p["slots"]))
		var shades: PackedByteArray = Marshalls.base64_to_raw(str(p["shades"]))
		var many: int = 0
		for t: int in range(slots.size()):  # (kept where they are, those left out are written over)
			if far and slots[t] & FINE:
				continue
			slots[many] = slots[t] & ~FINE
			for k: int in range(3):
				corners[many * 3 + k] = corners[t * 3 + k]
				shades[many * 3 + k] = shades[t * 3 + k]
			many += 1
		slots.resize(many)
		corners.resize(many * 3)
		shades.resize(many * 3)
		out.append({"socket": p["socket"], "points": points, "corners": corners, "slots": slots, "shades": shades})
	_decoded[key] = out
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
	var eye: float = float(socket.get("eye", 0.0))  # Phase 75: a mask's eyes are drawn at 30 degrees, and moved to where they are
	var many: int = (reach[0] as Array).size()
	for i: int in range(points.size()):
		var p: Vector3 = points[i]
		var at: float = clampf(p.y, 0.0, 1.0) * (rings - 1)
		var r0: int = mini(int(at), rings - 2)
		var t: float = at - r0
		var way: float = atan2(p.z, p.x)
		if eye > 0.0:
			var side: float = rad_to_deg(atan2(p.x, p.z))
			var off: float = absf(side)
			if off < 90.0:
				off = off * eye / 30.0 if off < 30.0 else eye + (off - 30.0) * (90.0 - eye) / 60.0
			way = PI / 2.0 - deg_to_rad(off) * signf(side)
		var a: float = fposmod(way, TAU) / TAU * many
		var a0: int = int(a) % many
		var a1: int = (a0 + 1) % many
		var f: float = a - floorf(a)
		var ring0: Array = reach[r0] as Array
		var ring1: Array = reach[r0 + 1] as Array
		var r: float = lerpf(lerpf(float(ring0[a0]), float(ring0[a1]), f), lerpf(float(ring1[a0]), float(ring1[a1]), f), t)
		var far: float = Vector2(p.x, p.z).length()
		r = r + (far - 1.0) * size if far >= 1.0 else r * far
		var d: Vector3 = (ax * cos(way) + az * sin(way)).normalized() if far > 0.0001 else Vector3.ZERO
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
	var corners: PackedInt32Array = part["corners"] as PackedInt32Array
	var many: int = corners.size()
	var b: PackedInt32Array = PackedInt32Array()
	var w: PackedFloat32Array = PackedFloat32Array()
	b.resize(many * 4)  # (zeros)
	w.resize(many * 4)
	if socket.has("rig"):  # Phase 73: it bends with more than one bone
		var of: Array = rigged(socket, part["points"] as PackedVector3Array)
		var flip: bool = turned(socket)
		for i: int in range(many):
			var from: int = corners[i if flip else i - i % 3 + (3 - i % 3) % 3]  # (as _add winds them)
			var k: int = 0
			for j: int in (of[from] as Dictionary):
				b[i * 4 + k] = j
				w[i * 4 + k] = float((of[from] as Dictionary)[j])
				k += 1
		_join(out, "b", b)
		_join(out, "w", w)
		return
	for i: int in range(many):
		b[i * 4] = maxi(bone, 0)
		w[i * 4] = 1.0
	_join(out, "b", b)
	_join(out, "w", w)


## How much of each bone every point of a part follows, from the rings it lies between: [{joint: share}, ...], four at most.
static func rigged(socket: Dictionary, points: PackedVector3Array) -> Array:
	var rings: Array = socket["rig"] as Array
	var out: Array = []
	for p: Vector3 in points:
		var at: float = clampf(p.y, 0.0, 1.0) * (rings.size() - 1)
		var r0: int = mini(int(at), rings.size() - 2)
		var share: Dictionary = {}
		for pair: Array in (rings[r0] as Array):
			share[int(pair[0])] = float(pair[1]) * (1.0 - (at - r0))
		for pair: Array in (rings[r0 + 1] as Array):
			share[int(pair[0])] = float(share.get(int(pair[0]), 0.0)) + float(pair[1]) * (at - r0)
		while share.size() > 4:
			var least: int = int(share.keys()[0])
			for j: int in share:
				if float(share[j]) < float(share[least]):
					least = j
			share.erase(least)
		var total: float = 0.0
		for j: int in share:
			total += float(share[j])
		for j: int in share:
			share[j] = float(share[j]) / maxf(total, 0.0001)
		out.append(share)
	return out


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


## Phase 77: where a body wears something ({} = nowhere), and a piece's triangles round that place, three points each.
static func socket_of(model_id: String, socket: String) -> Dictionary:
	_load()
	return ((_fit.get(model_id, {}) as Dictionary).get("sockets", {}) as Dictionary).get(socket, {}) as Dictionary


static func triangles_of(piece_id: String, socket: String) -> PackedVector3Array:
	_load()
	var out: PackedVector3Array = PackedVector3Array()
	if not _pieces.has(piece_id):
		return out
	for part: Dictionary in _unpacked(piece_id):
		if str(part["socket"]) == socket:
			for c: int in part["corners"] as PackedInt32Array:
				out.append((part["points"] as PackedVector3Array)[c])
	return out


## For the tests: forget everything built so far.
static func forget() -> void:
	_parts.clear()
	_meshes.clear()
