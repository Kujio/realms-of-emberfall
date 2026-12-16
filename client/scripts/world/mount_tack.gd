extends Node3D
## Phase 45: the tack on a ridden mount: a saddle on a cloth, a girth round its body, a noseband, and reins from its
## head to the rider's hands. A child of the mount (a CharacterVisual), in whose space everything here is measured
## (metres as drawn, facing -Z, in the mesh's bind pose): a model's "tack" in content/models.json, fitted with
## tools/godot_convert/fit_tack.gd:
##   "cloth": "#rrggbb"       the saddle cloth's colour
##   "rings": [{"z", "at": [[half width, height], ...]}, ...]   the cloth, front to back, each from the top down one side
##   "girth": {"z", "at": [...]}   (optional) the strap, from the top right round to the belly
##   "bridle": {"bone", "bit": [half width, height, z], "noseband": [low, high]?, "past": [half width, height, z]}
##            the reins run from the bit (on the mount's `bone`) past the neck to the hands; the noseband rings its
##            muzzle at the bit (left out for heads with none)
## Each frame the saddle goes with the mount's back (the rider follows the same place: CharacterVisual._stride) and the
## bridle with its head.

const VisualLibrary := preload("res://scripts/world/visual_library.gd")

const SADDLE_SCENE: String = "res://assets/models/emberfall_basic/saddle.glb"
const LEATHER: Color = Color("#4a3120")
const TRIM: Color = Color("#c9a24a")
const TRIM_SHARE: float = 0.14  # the cloth's hem, as a share of its last step down
const GIRTH_WIDTH: float = 0.07
const GIRTH_OFF: float = 0.012  # the girth lies over the cloth
const BAND_WIDTH: float = 0.045
const REIN_THICK: float = 0.016
const REIN_PIECES: int = 5  # straight pieces each rein is drawn in
const RIDER_HEIGHT: float = 2.0  # (nameplate height) the rider the saddle is made for; others get one to their size
const NO_SHADOW: StringName = &"no_shadow"  # meta on a mesh that never casts a shadow (CharacterVisual.set_distance)
const DRAW_DISTANCE: float = 60.0
const REIN_DISTANCE: float = 35.0  # (thin, and many pieces: not drawn as far)

static var _meshes: Dictionary = {}  # model id -> {"cloth": ArrayMesh, "girth": ArrayMesh or null, "band": ... }
static var _materials: Dictionary = {}

var back: Node3D = null  # goes with the mount's back
var head: Node3D = null  # goes with its head
var reins: Node3D = null
var _half: float = 0.0
var _bit: Vector3 = Vector3.ZERO
var _past: Vector3 = Vector3.ZERO
var _pieces: Array[MeshInstance3D] = []


## Builds a mount's tack, or returns null when its model has none (or no skeleton to carry it).
static func make(model_def: Dictionary, seat: Vector2, rider_height: float) -> Node3D:
	var t: Variant = model_def.get("tack")
	if not t is Dictionary or (t as Dictionary).is_empty():
		return null
	var tack: Node3D = (load("res://scripts/world/mount_tack.gd") as GDScript).new() as Node3D
	tack.call("_build", str(model_def.get("id", "")), t as Dictionary, seat, rider_height)
	return tack


func _build(id: String, t: Dictionary, seat: Vector2, rider_height: float) -> void:
	name = "Tack"
	var made: Dictionary = _meshes_for(id, t)
	back = Node3D.new()
	back.name = "Back"
	add_child(back)
	for mi: MeshInstance3D in [_add_mesh(back, "Cloth", made.get("cloth") as Mesh), _add_mesh(back, "Girth", made.get("girth") as Mesh)]:
		if mi != null:  # (against the mount's own body, which casts the same shadow: theirs would only streak them)
			_cast_none(mi)
	for r: Variant in t.get("rings", []) as Array:
		for p: Variant in (r as Dictionary).get("at", []) as Array:
			_half = maxf(_half, float(p[0]))
	var ps: PackedScene = VisualLibrary.load_scene(SADDLE_SCENE)
	if ps != null:
		var saddle: Node3D = ps.instantiate() as Node3D
		saddle.name = "Saddle"
		saddle.position = Vector3(0.0, seat.y, seat.x)
		saddle.rotation.y = PI  # (items face +Z, a mount -Z)
		saddle.scale = Vector3.ONE * clampf(rider_height / RIDER_HEIGHT, 0.6, 1.25)
		back.add_child(saddle)
		for n: Node in saddle.find_children("*", "MeshInstance3D", true, false):
			(n as MeshInstance3D).visibility_range_end = DRAW_DISTANCE
	head = Node3D.new()
	head.name = "Head"
	add_child(head)
	reins = Node3D.new()
	reins.name = "Reins"
	reins.visible = false
	add_child(reins)
	var b: Variant = t.get("bridle")
	if not b is Dictionary:
		return
	_add_mesh(head, "Noseband", made.get("band") as Mesh)
	_bit = _vec((b as Dictionary).get("bit"))
	_past = _vec((b as Dictionary).get("past"))
	var box: BoxMesh = BoxMesh.new()
	box.size = Vector3.ONE
	for i: int in range(REIN_PIECES * 2):
		var mi: MeshInstance3D = _add_mesh(reins, "Rein%d" % i, box)
		mi.material_override = _material(LEATHER)
		mi.visibility_range_end = REIN_DISTANCE
		_cast_none(mi)
		_pieces.append(mi)


## How broad the mount's back is: the widest half width of its saddle cloth.
func half_width() -> float:
	return _half


## Moves the saddle with the mount's back and the bridle with its head: how far each has moved from the bind pose the
## tack was measured in (the mount's space).
func pose(back_moved: Transform3D, head_moved: Transform3D) -> void:
	back.transform = back_moved
	head.transform = head_moved


## Draws the reins to the rider's hands (the mount's space; the rider's left hand is at -X, as it faces -Z).
func hold(left: Vector3, right: Vector3) -> void:
	if _pieces.is_empty():
		return
	reins.visible = true
	_rein(0, -1.0, left)
	_rein(REIN_PIECES, 1.0, right)


func drop() -> void:
	if reins != null:
		reins.visible = false


## Where a rein leaves the bit (side -1 left, 1 right), the mount's space; for drawing it and for tests.
func bit_at(side: float) -> Vector3:
	return head.transform * Vector3(_bit.x * side, _bit.y, _bit.z)


## One rein: a curve from the bit to the hand that passes `past` (beside the neck) half way.
func _rein(first: int, side: float, hand: Vector3) -> void:
	var a: Vector3 = bit_at(side)
	var by: Vector3 = back.transform * Vector3(_past.x * side, _past.y, _past.z)
	var mid: Vector3 = by * 2.0 - (a + hand) * 0.5
	var from: Vector3 = a
	for i: int in range(REIN_PIECES):
		var k: float = float(i + 1) / float(REIN_PIECES)
		var to: Vector3 = a.lerp(mid, k).lerp(mid.lerp(hand, k), k)
		var along: Vector3 = to - from
		var piece: MeshInstance3D = _pieces[first + i]
		piece.visible = along.length() > 0.001
		if piece.visible:
			var up: Vector3 = Vector3.UP if absf(along.normalized().y) < 0.95 else Vector3.RIGHT
			piece.transform = Transform3D(Basis.looking_at(along, up) * Basis.from_scale(Vector3(REIN_THICK, REIN_THICK * 1.6, along.length() + REIN_THICK * 0.5)),
				(from + to) * 0.5)
		from = to


func _add_mesh(parent: Node3D, n: String, mesh: Mesh) -> MeshInstance3D:
	if mesh == null:
		return null
	var mi: MeshInstance3D = MeshInstance3D.new()
	mi.name = n
	mi.mesh = mesh
	mi.visibility_range_end = DRAW_DISTANCE
	parent.add_child(mi)
	return mi


static func _cast_none(mi: MeshInstance3D) -> void:
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	mi.set_meta(NO_SHADOW, true)


static func _vec(v: Variant) -> Vector3:
	if v is Array and (v as Array).size() == 3:
		return Vector3(float(v[0]), float(v[1]), float(v[2]))
	return Vector3.ZERO


static func _material(c: Color) -> StandardMaterial3D:
	var key: String = c.to_html()
	if not _materials.has(key):
		var m: StandardMaterial3D = StandardMaterial3D.new()
		m.albedo_color = c
		m.roughness = 0.9
		m.cull_mode = BaseMaterial3D.CULL_DISABLED  # (cloth and straps have no thickness: seen from below too)
		_materials[key] = m
	return _materials[key] as StandardMaterial3D


## The cloth, girth and noseband of a model, made once and shared by all who ride one.
static func _meshes_for(id: String, t: Dictionary) -> Dictionary:
	var key: String = "%s:%d" % [id, t.hash()]
	if _meshes.has(key):
		return _meshes[key] as Dictionary
	var made: Dictionary = {}
	made["cloth"] = _cloth(t.get("rings", []) as Array, Color(str(t.get("cloth", "#7a2f2a"))))
	var g: Variant = t.get("girth")
	if g is Dictionary:
		var line: PackedVector2Array = _loop((g as Dictionary).get("at", []) as Array, GIRTH_OFF)
		made["girth"] = _strap(line, float((g as Dictionary).get("z", 0.0)), GIRTH_WIDTH)
	var b: Variant = t.get("bridle")
	if b is Dictionary and (b as Dictionary).get("noseband") is Array:
		var bit: Vector3 = _vec((b as Dictionary).get("bit"))
		var nb: Array = (b as Dictionary)["noseband"] as Array
		var mid: float = (float(nb[0]) + float(nb[1])) * 0.5
		var tall: float = (float(nb[1]) - float(nb[0])) * 0.5
		var ring: PackedVector2Array = []
		for i: int in range(9):  # an eight-sided ring
			var a: float = TAU * (float(i) + 0.5) / 8.0
			ring.append(Vector2(sin(a) * bit.x / cos(PI / 8.0), mid + cos(a) * tall / cos(PI / 8.0)))
		made["band"] = _strap(ring, bit.z, BAND_WIDTH)
	_meshes[key] = made
	return made


## One side's outline ([half width, height] from the top down) made into a closed loop round the body, `off` further out.
static func _loop(at: Array, off: float) -> PackedVector2Array:
	var right: PackedVector2Array = []
	for p: Variant in at:
		right.append(Vector2(float(p[0]), float(p[1])))
	if right.size() < 2:
		return right
	var mid: Vector2 = Vector2(0.0, (right[0].y + right[right.size() - 1].y) * 0.5)
	var out: PackedVector2Array = []
	for p: Vector2 in right:
		out.append(p + (p - mid).normalized() * off)
	for i: int in range(right.size() - 1, -1, -1):
		out.append(Vector2(-out[i].x, out[i].y))
	return out


static func _strap(line: PackedVector2Array, z: float, width: float) -> ArrayMesh:
	if line.size() < 2:
		return null
	var st: SurfaceTool = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(-1)
	for i: int in range(line.size() - 1):
		var a: Vector2 = line[i]
		var b: Vector2 = line[i + 1]
		if a.distance_to(b) > 0.0005:
			_quad(st, Vector3(a.x, a.y, z - width / 2.0), Vector3(a.x, a.y, z + width / 2.0),
				Vector3(b.x, b.y, z + width / 2.0), Vector3(b.x, b.y, z - width / 2.0))
	st.generate_normals()
	st.set_material(_material(LEATHER))
	return st.commit()


## The cloth over the back: a sheet through the rings, both sides, with a trimmed hem.
static func _cloth(rings: Array, colour: Color) -> ArrayMesh:
	if rings.size() < 2:
		return null
	var body: SurfaceTool = SurfaceTool.new()
	var hem: SurfaceTool = SurfaceTool.new()
	for st: SurfaceTool in [body, hem]:
		st.begin(Mesh.PRIMITIVE_TRIANGLES)
		st.set_smooth_group(-1)
	for r: int in range(rings.size() - 1):
		var a: Dictionary = rings[r] as Dictionary
		var b: Dictionary = rings[r + 1] as Dictionary
		var pa: Array = a.get("at", []) as Array
		var pb: Array = b.get("at", []) as Array
		var n: int = mini(pa.size(), pb.size())
		for i: int in range(n - 1):
			for side: float in [1.0, -1.0]:
				var a0: Vector3 = Vector3(float(pa[i][0]) * side, float(pa[i][1]), float(a["z"]))
				var a1: Vector3 = Vector3(float(pa[i + 1][0]) * side, float(pa[i + 1][1]), float(a["z"]))
				var b0: Vector3 = Vector3(float(pb[i][0]) * side, float(pb[i][1]), float(b["z"]))
				var b1: Vector3 = Vector3(float(pb[i + 1][0]) * side, float(pb[i + 1][1]), float(b["z"]))
				if i == n - 2:
					var ha: Vector3 = a0.lerp(a1, 1.0 - TRIM_SHARE * 2.0)
					var hb: Vector3 = b0.lerp(b1, 1.0 - TRIM_SHARE * 2.0)
					_side_quad(hem, ha, hb, b1, a1, side)
					a1 = ha
					b1 = hb
				_side_quad(body, a0, b0, b1, a1, side)
	body.generate_normals()
	body.set_material(_material(colour))
	var mesh: ArrayMesh = body.commit()
	hem.generate_normals()
	hem.set_material(_material(TRIM))
	return hem.commit(mesh)


## (Wound so the outside faces out on either side.)
static func _side_quad(st: SurfaceTool, a: Vector3, b: Vector3, c: Vector3, d: Vector3, side: float) -> void:
	if side > 0.0:
		_quad(st, a, b, c, d)
	else:
		_quad(st, a, d, c, b)


static func _quad(st: SurfaceTool, a: Vector3, b: Vector3, c: Vector3, d: Vector3) -> void:
	for p: Vector3 in [a, b, c, a, c, d]:
		st.add_vertex(p)
