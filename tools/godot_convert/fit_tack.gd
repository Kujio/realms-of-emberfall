extends SceneTree
## Phase 45: fits a mount's saddle cloth and girth: prints the "rings" and "girth" of its "tack" (docs/MODELS.md),
## measured off its mesh as ridden, in its bind pose. Run on the project, after an import:
##   godot --headless --path client --script ../tools/godot_convert/fit_tack.gd -- MODEL_ID [HALF_LENGTH [DROP_DEG [GIRTH_Z]]]
## MODEL_ID: a content/models.json id with a "seat". HALF_LENGTH: how far the cloth reaches before and behind the seat
## (metres, default 0.25). DROP_DEG: how far down round the body it hangs, from the top (default 100). GIRTH_Z: where the
## girth goes round (default the seat's z; "none" for no girth). It also prints slices of the front (half width at each
## height), to pick the bridle and the reins' way past the neck.

const CharacterVisual := preload("res://scripts/world/character_visual.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const MARGIN: float = 0.02  # how far the cloth stands off the body
const CLOTH_POINTS: int = 6
const GIRTH_POINTS: int = 10
## Bones whose parts stick out of the body (legs, wings, feelers): left out of the outline. A thigh ("UpLeg") and a
## beetle's shell ("ForeWing") are the body's own sides.
const LIMBS: Array = ["leg", "foot", "elbow", "hock", "wing", "antenna", "mandible", "pedipalp", "fang", "tail"]
const BODY: Array = ["upleg", "leftforewing", "rightforewing"]

var _failed: bool = false
var _tris: Array = []  # [a, b, c, limb] in the drawn mount's space


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	await process_frame
	var args: PackedStringArray = OS.get_cmdline_user_args()
	var id: String = args[0] if args.size() > 0 else ""
	if not (VisualLibrary.model(id).get("seat") is Array):
		printerr("fit_tack: give a model id with a seat (content/models.json)")
		quit(1)
		return
	var half: float = float(args[1]) if args.size() > 1 else 0.25
	var drop: float = deg_to_rad(float(args[2]) if args.size() > 2 else 100.0)
	var cv: CharacterVisual = CharacterVisual.new()
	cv.build(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), id))
	root.add_child(cv)
	_collect(cv.mount)
	var seat: Array = VisualLibrary.model(id)["seat"] as Array
	var rings: Array = []
	for k: int in range(3):
		var z: float = float(seat[0]) + half * float(k - 1)
		rings.append({"z": _r(z), "at": _outline(z, float(seat[1]), drop, CLOTH_POINTS)})
	print("\"rings\": %s," % JSON.stringify(rings))
	if args.size() < 4 or args[3] != "none":
		var gz: float = float(args[3]) if args.size() > 3 else float(seat[0])
		print("\"girth\": %s," % JSON.stringify({"z": _r(gz), "at": _outline(gz, float(seat[1]), PI, GIRTH_POINTS)}))
	var front: float = INF
	for t: Array in _tris:
		front = minf(front, minf((t[0] as Vector3).z, minf((t[1] as Vector3).z, (t[2] as Vector3).z)))
	var zf: float = front + 0.05
	while zf < float(seat[0]) - half:
		var row: PackedStringArray = []
		var cut: Array = _slice(zf, true)
		for h: int in range(1, 24):
			var w: float = -1.0
			for s: Array in cut:
				var a: Vector2 = s[0]
				var b: Vector2 = s[1]
				var y: float = float(h) * 0.1
				if (a.y - y) * (b.y - y) <= 0.0 and not is_equal_approx(a.y, b.y):
					w = maxf(w, absf(lerpf(a.x, b.x, (y - a.y) / (b.y - a.y))))
			if w >= 0.0:
				row.append("%.1f:%.2f" % [float(h) * 0.1, w])
		print("  front z %.2f, half width at each height: %s" % [zf, " ".join(row)])
		zf += 0.1
	quit(1 if _failed else 0)


static func _r(v: float) -> float:
	return snappedf(v, 0.01)


## Every triangle of the mount in its bind pose, marked when it belongs to a limb.
func _collect(mount: Node3D) -> void:
	var sk: Skeleton3D = mount.get("_skeleton") as Skeleton3D
	var inv: Transform3D = mount.global_transform.affine_inverse()
	for node: Node in mount.find_children("*", "MeshInstance3D", true, false):
		var mi: MeshInstance3D = node as MeshInstance3D
		if mi.mesh == null or mi.skin == null or sk == null or not mi.is_visible_in_tree():  # (a part not worn is hidden)
			continue
		var binds: Array = []
		var limb: Array = []
		for b: int in mi.skin.get_bind_count():
			var bone: int = mi.skin.get_bind_bone(b)
			if mi.skin.get_bind_name(b) != &"":
				bone = sk.find_bone(mi.skin.get_bind_name(b))
			binds.append(inv * sk.global_transform * sk.get_bone_global_rest(bone) * mi.skin.get_bind_pose(b))
			var n: String = sk.get_bone_name(bone).to_lower()
			limb.append(LIMBS.any(func(p: String) -> bool: return n.contains(p)) and not BODY.any(func(p: String) -> bool: return n.contains(p)))
		for s: int in mi.mesh.get_surface_count():
			var arr: Array = mi.mesh.surface_get_arrays(s)
			var vs: PackedVector3Array = arr[Mesh.ARRAY_VERTEX]
			var bones: PackedInt32Array = arr[Mesh.ARRAY_BONES]
			var weights: PackedFloat32Array = arr[Mesh.ARRAY_WEIGHTS]
			var per: int = bones.size() / vs.size()
			var out: PackedVector3Array = []
			var on_limb: Array = []
			for k: int in vs.size():
				var p: Vector3 = Vector3.ZERO
				var share: float = 0.0
				for j: int in per:
					var w: float = weights[k * per + j]
					if w > 0.0:
						p += (binds[bones[k * per + j]] as Transform3D) * vs[k] * w
						share += w if limb[bones[k * per + j]] else 0.0
				out.append(p)
				on_limb.append(share > 0.5)
			var ix: PackedInt32Array = arr[Mesh.ARRAY_INDEX] if arr[Mesh.ARRAY_INDEX] != null else PackedInt32Array(range(vs.size()))
			for k: int in range(0, ix.size(), 3):
				_tris.append([out[ix[k]], out[ix[k + 1]], out[ix[k + 2]], on_limb[ix[k]] and on_limb[ix[k + 1]] and on_limb[ix[k + 2]]])


## The mesh cut across at z: line segments in (x, y).
func _slice(z: float, limbs: bool) -> Array:
	var out: Array = []
	for t: Array in _tris:
		if bool(t[3]) and not limbs:
			continue
		var cut: Array = []
		for e: int in range(3):
			var a: Vector3 = t[e]
			var b: Vector3 = t[(e + 1) % 3]
			if (a.z < z) != (b.z < z):  # (a corner right on the cut counts as behind it: always two crossings or none)
				var p: Vector3 = a.lerp(b, (z - a.z) / (b.z - a.z))
				cut.append(Vector2(p.x, p.y))
		if cut.size() == 2:
			out.append(cut)
	return out


## The body's outline round one side from its top, down through `sweep` radians, as [half width, height] points a
## MARGIN off it (the wider of its two sides, and of a little either way along it). Bristles along the spine are cut
## through: no point stands higher than the seat.
func _outline(z: float, seat_y: float, sweep: float, n: int) -> Array:
	var segs: Array = []
	for dz: float in [-0.05, 0.0, 0.05]:
		segs.append_array(_slice(z + dz, false))
	var top: float = -INF
	var low: float = INF
	for s: Array in segs:  # where the cut crosses the middle line
		var a2: Vector2 = s[0]
		var b2: Vector2 = s[1]
		if (a2.x < 0.0) != (b2.x < 0.0):
			var y: float = lerpf(a2.y, b2.y, a2.x / (a2.x - b2.x))
			top = maxf(top, y)
			low = minf(low, y)
	if top <= low:
		printerr("fit_tack: nothing of the body at z %.2f (try a shorter HALF_LENGTH)" % z)
		_failed = true
		return []
	top = minf(top, seat_y)
	var mid: Vector2 = Vector2(0.0, (top + low) / 2.0)
	var out: Array = []
	for k: int in range(n):
		var a: float = sweep * float(k) / float(n - 1)
		var r: float = 0.0
		for side: float in [-1.0, 1.0]:
			var dir: Vector2 = Vector2(sin(a) * side, cos(a))
			for s: Array in segs:
				var hit: Variant = Geometry2D.segment_intersects_segment(mid, mid + dir * 4.0, s[0], s[1])
				if hit is Vector2:
					r = maxf(r, (hit as Vector2).distance_to(mid))
		var at: Vector2 = mid + Vector2(sin(a), cos(a)) * (r + MARGIN)
		out.append([_r(maxf(0.0, at.x)), _r(minf(at.y, seat_y + MARGIN))])
	return out
