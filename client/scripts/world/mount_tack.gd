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
##   "fine": true             (optional, Phase 49) the tack of a mount that was won, not bought: dark leather, a gilt and
##            padded saddle, gilt stirrups, and a cloth with a gold hem, a band and a fringe of pennants. Without it: brown
##            leather, a corded hem and iron stirrups.
## Phase 49: stirrups hang on straps from under the saddle to the rider's feet, over the cloth where it stands out
## further (tread), or loose at its sides when no foot is in them (hang_loose).
## Each frame the saddle goes with the mount's back (the rider follows the same place: CharacterVisual._stride) and the
## bridle with its head.

const VisualLibrary := preload("res://scripts/world/visual_library.gd")

const SADDLE_SCENE: String = "res://assets/models/emberfall_basic/saddle.glb"
const FINE_SADDLE_SCENE: String = "res://assets/models/emberfall_basic/saddle_fine.glb"
const STIRRUP_SCENE: String = "res://assets/models/emberfall_basic/stirrup.glb"
const FINE_STIRRUP_SCENE: String = "res://assets/models/emberfall_basic/stirrup_fine.glb"
const LEATHER: Color = Color("#4a3120")
const FINE_LEATHER: Color = Color("#33201c")
const TRIM: Color = Color("#c9a24a")  # fine tack's
const CORD: Color = Color("#a08c66")  # a plain cloth's hem
const PENNANT: Vector2 = Vector2(0.075, 0.07)  # (fine) about how wide and how long each point of the fringe is
const ROSETTE: float = 0.038  # (fine) the gilt disc where each rein leaves the bit: its radius
const TRIM_SHARE: float = 0.14  # the cloth's hem, as a share of its last step down
const GIRTH_WIDTH: float = 0.07
const GIRTH_OFF: float = 0.012  # the girth lies over the cloth
const BAND_WIDTH: float = 0.045
const REIN_THICK: float = 0.016
const REIN_PIECES: int = 5  # straight pieces each rein is drawn in
const STRAP_WIDTH: float = 0.034
const STRAP_THICK: float = 0.012
const STRAP_FROM: Vector3 = Vector3(0.175, -0.1, 0.0)  # where a stirrup's strap leaves the saddle, from the seat (to its scale)
const BOW_HIGH: float = 0.17  # the top of a stirrup over its tread, where the strap holds it (gen_models.py _stirrup)
const HANG: float = 0.5  # how far below the seat an empty stirrup hangs (to the saddle's scale)
const TIE_APART: float = 0.05  # (half) how far apart the two reins are tied, and how far they sag
const TIE_SAG: float = 0.1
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
var fine: bool = false
var stirrups: Node3D = null  # Phase 49: "Left" and "Right" (the irons) and the pieces of their straps
var _irons: Array[Node3D] = []  # left, right
var _straps: Array = [[], []]  # each side's pieces (Array[MeshInstance3D])
var _seat: Vector2 = Vector2.ZERO
var _saddle_scale: float = 1.0
var _side_line: PackedVector2Array = []  # the cloth's outline at the seat, from the top down the right side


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
	fine = bool(t.get("fine", false))
	_seat = seat
	_saddle_scale = clampf(rider_height / RIDER_HEIGHT, 0.6, 1.25)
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
	var ps: PackedScene = VisualLibrary.load_scene(FINE_SADDLE_SCENE if fine else SADDLE_SCENE)
	if ps != null:
		var saddle: Node3D = ps.instantiate() as Node3D
		saddle.name = "Saddle"
		saddle.position = Vector3(0.0, seat.y, seat.x)
		saddle.rotation.y = PI  # (items face +Z, a mount -Z)
		saddle.scale = Vector3.ONE * _saddle_scale
		back.add_child(saddle)
		for n: Node in saddle.find_children("*", "MeshInstance3D", true, false):
			(n as MeshInstance3D).visibility_range_end = DRAW_DISTANCE
	_build_stirrups(t.get("rings", []) as Array)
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
	for side: float in [-1.0, 1.0] if fine else []:
		var disc: MeshInstance3D = _add_mesh(head, "RosetteLeft" if side < 0.0 else "RosetteRight", _rosette())
		disc.position = Vector3(_bit.x * side, _bit.y, _bit.z)
		disc.visibility_range_end = REIN_DISTANCE
		_cast_none(disc)
	var box: BoxMesh = BoxMesh.new()
	box.size = Vector3.ONE
	for i: int in range(REIN_PIECES * 2):
		var mi: MeshInstance3D = _add_mesh(reins, "Rein%d" % i, box)
		mi.material_override = _material(_leather())
		mi.visibility_range_end = REIN_DISTANCE
		_cast_none(mi)
		_pieces.append(mi)


func _leather() -> Color:
	return FINE_LEATHER if fine else LEATHER


func _build_stirrups(rings: Array) -> void:
	stirrups = Node3D.new()
	stirrups.name = "Stirrups"
	add_child(stirrups)
	var ps: PackedScene = VisualLibrary.load_scene(FINE_STIRRUP_SCENE if fine else STIRRUP_SCENE)
	if ps == null or rings.is_empty():
		return
	var near: Dictionary = rings[0] as Dictionary
	for r: Variant in rings:
		if absf(float((r as Dictionary)["z"]) - _seat.x) < absf(float(near["z"]) - _seat.x):
			near = r as Dictionary
	for p: Variant in near.get("at", []) as Array:
		_side_line.append(Vector2(float(p[0]) + STRAP_THICK, float(p[1]) + STRAP_THICK * 0.5))
	var box: BoxMesh = BoxMesh.new()
	box.size = Vector3.ONE
	for i: int in range(2):
		var iron: Node3D = ps.instantiate() as Node3D
		iron.name = ["Left", "Right"][i]
		stirrups.add_child(iron)
		for n: Node in iron.find_children("*", "MeshInstance3D", true, false):
			(n as MeshInstance3D).visibility_range_end = REIN_DISTANCE
		_irons.append(iron)
		for k: int in range(_side_line.size() + 1):  # (a taut strap bends at no more than every corner of the cloth)
			var mi: MeshInstance3D = _add_mesh(stirrups, "Strap%s%d" % [iron.name, k], box)
			mi.material_override = _material(_leather())
			mi.visibility_range_end = REIN_DISTANCE
			_cast_none(mi)
			(_straps[i] as Array).append(mi)
	hang_loose()


## Phase 49: puts a stirrup under a foot: side 0 left, 1 right; `sole` is where the ball of the foot rests, +Z the way the
## foot points, +Y up from the sole (the mount's space, to the rider's size).
func tread(side: int, sole: Transform3D) -> void:
	if side >= _irons.size():
		return
	_irons[side].transform = sole
	_lay_strap(side, sole * Vector3(0.0, BOW_HIGH, 0.0))


## Phase 49: both stirrups hang straight down at the saddle's sides, no foot in them.
func hang_loose() -> void:
	for i: int in range(_irons.size()):
		var out: float = STRAP_FROM.x * _saddle_scale
		for p: Vector2 in _side_line:
			out = maxf(out, p.x)
		var at: Vector3 = back.transform * Vector3(out * (-1.0 if i == 0 else 1.0), _seat.y - HANG * _saddle_scale, _seat.x)
		# (Seen from the side they hang flat against the mount.)
		_irons[i].transform = Transform3D(Basis(Vector3.UP, PI * (0.5 if i == 0 else -0.5)) * Basis.from_scale(Vector3.ONE * _saddle_scale), at)
		_lay_strap(i, at + Vector3(0.0, BOW_HIGH * _saddle_scale, 0.0))


## Where a stirrup's strap runs, from under the saddle to `top` (the mount's space): straight, but for the corners of the
## cloth that stand out past it, over which it is drawn tight. (Also for tests.)
func strap_path(side: int, top: Vector3) -> PackedVector3Array:
	var s: float = -1.0 if side == 0 else 1.0
	var to: Vector3 = back.transform.affine_inverse() * top  # (worked out on the still mount, then moved with its back)
	var end: Vector2 = Vector2(to.x * s, to.y)
	var from: Vector2 = Vector2(STRAP_FROM.x * _saddle_scale, _seat.y + STRAP_FROM.y * _saddle_scale)
	for i: int in range(_side_line.size() - 1):  # on a broad back the saddle's edge lies on the cloth: no lower than that
		var a: Vector2 = _side_line[i]
		var b: Vector2 = _side_line[i + 1]
		if from.x >= a.x and from.x < b.x:
			from.y = maxf(from.y, lerpf(a.y, b.y, (from.x - a.x) / (b.x - a.x)))
	var line: Array[Vector2] = [from]
	for p: Vector2 in _side_line + PackedVector2Array([end]):
		if p != end and (p.x <= from.x or p.y <= end.y):
			continue
		while line.size() > 1 and (p - line[-2]).cross(line[-1] - line[-2]) <= 0.0:
			line.pop_back()  # (that corner lies inside the straight way past it)
		line.append(p)
	var total: float = 0.0
	for i: int in range(line.size() - 1):
		total += line[i].distance_to(line[i + 1])
	var out: PackedVector3Array = []
	var gone: float = 0.0
	for i: int in range(line.size()):
		if i > 0:
			gone += line[i - 1].distance_to(line[i])
		out.append(back.transform * Vector3(line[i].x * s, line[i].y, lerpf(_seat.x, to.z, gone / maxf(0.001, total))))
	return out


func _lay_strap(side: int, top: Vector3) -> void:
	var path: PackedVector3Array = strap_path(side, top)
	var pieces: Array = _straps[side] as Array
	for i: int in range(pieces.size()):
		var piece: MeshInstance3D = pieces[i] as MeshInstance3D
		piece.visible = i < path.size() - 1 and path[i].distance_to(path[i + 1]) > 0.001
		if piece.visible:
			var along: Vector3 = path[i + 1] - path[i]
			# (Flat against the mount: its width runs fore and aft.)
			piece.transform = Transform3D(Basis.looking_at(along, Vector3.BACK if absf(along.normalized().z) < 0.95 else Vector3.UP)
				* Basis.from_scale(Vector3(STRAP_THICK, STRAP_WIDTH * _saddle_scale, along.length() + STRAP_THICK)), (path[i] + path[i + 1]) * 0.5)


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


## Phase 50: no rider: tied by the reins to `at` (the rail in front of it), the stirrups hanging. The reins sag on the way.
func tie(at: Vector3) -> void:
	hang_loose()
	if _pieces.is_empty():
		return
	reins.visible = true
	for side: float in [-1.0, 1.0]:
		var end: Vector3 = at + Vector3(TIE_APART * side, 0.0, 0.0)
		var by: Vector3 = (bit_at(side) + end) * 0.5 + Vector3.DOWN * TIE_SAG
		_curve(0 if side < 0.0 else REIN_PIECES, bit_at(side), by, end)


func let_go() -> void:
	if reins != null:
		reins.visible = false


## The rider is not in the saddle: no reins are drawn and the stirrups hang loose.
func drop() -> void:
	let_go()
	hang_loose()


## Where a rein leaves the bit (side -1 left, 1 right), the mount's space; for drawing it and for tests.
func bit_at(side: float) -> Vector3:
	return head.transform * Vector3(_bit.x * side, _bit.y, _bit.z)


## One rein: a curve from the bit to the hand that passes `past` (beside the neck) half way.
func _rein(first: int, side: float, hand: Vector3) -> void:
	_curve(first, bit_at(side), back.transform * Vector3(_past.x * side, _past.y, _past.z), hand)


func _curve(first: int, a: Vector3, by: Vector3, hand: Vector3) -> void:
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
		m.roughness = 0.45 if c == TRIM else 0.9
		m.metallic = 0.5 if c == TRIM else 0.0
		m.cull_mode = BaseMaterial3D.CULL_DISABLED  # (cloth and straps have no thickness: seen from below too)
		_materials[key] = m
	return _materials[key] as StandardMaterial3D


## The cloth, girth and noseband of a model, made once and shared by all who ride one.
static func _meshes_for(id: String, t: Dictionary) -> Dictionary:
	var key: String = "%s:%d" % [id, t.hash()]
	if _meshes.has(key):
		return _meshes[key] as Dictionary
	var made: Dictionary = {}
	var rich: bool = bool(t.get("fine", false))
	var leather: Color = FINE_LEATHER if rich else LEATHER
	made["cloth"] = _cloth(t.get("rings", []) as Array, Color(str(t.get("cloth", "#7a2f2a"))), rich)
	var g: Variant = t.get("girth")
	if g is Dictionary:
		var line: PackedVector2Array = _loop((g as Dictionary).get("at", []) as Array, GIRTH_OFF)
		made["girth"] = _strap(line, float((g as Dictionary).get("z", 0.0)), GIRTH_WIDTH, leather)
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
		made["band"] = _strap(ring, bit.z, BAND_WIDTH, leather)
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


static func _strap(line: PackedVector2Array, z: float, width: float, leather: Color) -> ArrayMesh:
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
	st.set_material(_material(leather))
	return st.commit()


static func _rosette() -> Mesh:
	if not _meshes.has("rosette"):
		var m: CylinderMesh = CylinderMesh.new()
		m.top_radius = ROSETTE * 0.6
		m.bottom_radius = ROSETTE
		m.height = ROSETTE * 0.6
		m.radial_segments = 8
		m.rings = 1
		var st: SurfaceTool = SurfaceTool.new()  # (laid on its side: the mesh itself is turned, the same for both cheeks)
		st.begin(Mesh.PRIMITIVE_TRIANGLES)
		st.append_from(m, 0, Transform3D(Basis(Vector3.BACK, -PI / 2.0), Vector3(m.height * 0.5, 0.0, 0.0)))
		st.append_from(m, 0, Transform3D(Basis(Vector3.BACK, PI / 2.0), Vector3(-m.height * 0.5, 0.0, 0.0)))
		st.set_material(_material(TRIM))
		_meshes["rosette"] = {"mesh": st.commit()}
	return (_meshes["rosette"] as Dictionary)["mesh"] as Mesh


## The cloth over the back: a sheet through the rings, both sides, with a hem of cord; or (Phase 49: `rich`) of gold, with
## a second gold band above it and a fringe of pennants hanging from it.
static func _cloth(rings: Array, colour: Color, rich: bool) -> ArrayMesh:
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
				var cuts: Array = [1.0]
				if i == n - 2:
					cuts = [1.0 - TRIM_SHARE * 5.0, 1.0 - TRIM_SHARE * 4.0, 1.0 - TRIM_SHARE * 2.0, 1.0] if rich else [1.0 - TRIM_SHARE * 2.0, 1.0]
				var from: float = 0.0
				for k: int in range(cuts.size()):  # (cloth and trim by turns)
					var to: float = float(cuts[k])
					_side_quad(body if k % 2 == 0 else hem, a0.lerp(a1, from), b0.lerp(b1, from), b0.lerp(b1, to), a0.lerp(a1, to), side)
					from = to
				if rich and i == n - 2:
					var points: int = maxi(1, roundi(a1.distance_to(b1) / PENNANT.x))
					for k: int in range(points):
						var l: Vector3 = a1.lerp(b1, float(k) / float(points))
						var r_to: Vector3 = a1.lerp(b1, float(k + 1) / float(points))
						var tip: Vector3 = (l + r_to) * 0.5 - Vector3(0.0, PENNANT.y, 0.0)
						for p: Vector3 in ([l, r_to, tip] if side > 0.0 else [l, tip, r_to]):
							hem.add_vertex(p)
	body.generate_normals()
	body.set_material(_material(colour))
	var mesh: ArrayMesh = body.commit()
	hem.generate_normals()
	hem.set_material(_material(TRIM if rich else CORD))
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
