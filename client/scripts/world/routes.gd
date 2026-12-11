## Roads, rivers and bridges as the client draws them (Phase 25). The zone's "roads" (dirt paths in the
## wilds, cobbled streets in the cities) and its rivers are painted into one mask image the terrain
## shader reads (R path, G street, B near a river, A the river's water), which also keeps ground
## clutter off them. Each river gets a ribbon of flowing water at its level, and each bridge (the
## terrain's bridges, which carry walkers: ZoneGeom.height) a timber deck on posts.
## Walking on a road is walking on the ground beneath it, but faster out of combat (Phase 33: on_road, which
## prediction shares with the server's world_geom.cpp).
extends RefCounted

const ZoneData := preload("res://scripts/world/zone_data.gd")
const ZoneGeom := preload("res://scripts/world/zone_geom.gd")

const RIVER_SHADER: Shader = preload("res://shaders/river.gdshader")

## The mask is at most this many pixels a side, and at least a metre a pixel.
const MASK_MAX: int = 1024
## A road's edge fades over this many metres either side of its line.
const FEATHER: float = 0.9
## A river's water reaches this share of the bank past its edge: the terrain mesh is coarser than the
## carve, so the ribbon goes on under the rising bank until the ground surely covers it.
const RIBBON_BANK: float = 0.6
## Bridge timbers (metres).
const DECK_THICK: float = 0.3
const PLANK: float = 0.5
const POST: float = 0.25
const POST_GAP: float = 2.5
const RAIL_HEIGHT: float = 1.0


## The zone's roads, cleaned up: [{kind, width, points: PackedVector2Array}]. A road of one point is a
## round plaza as wide as the road.
static func roads(z: ZoneData) -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	for rv: Variant in z.doc.get("roads", []):
		if not (rv is Dictionary):
			continue
		var rd: Dictionary = rv as Dictionary
		var pts: PackedVector2Array = PackedVector2Array()
		for p: Variant in rd.get("points", []):
			if p is Array and (p as Array).size() >= 2:
				pts.append(Vector2(float((p as Array)[0]), float((p as Array)[1])))
		if pts.is_empty():
			continue
		out.append({"kind": str(rd.get("kind", "path")), "width": clampf(float(rd.get("width", 5.0)), 0.5, 200.0), "points": pts})
	return out


## Phase 33: the zone's roads for walking: half their width, their points and a box (grown by the half width)
## that skips far ones. As the server's Road (world_geom.cpp).
static func walk_roads(z: ZoneData) -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	for r: Dictionary in roads(z):
		var pts: PackedVector2Array = r["points"]
		var half: float = float(r["width"]) * 0.5
		var lo: Vector2 = pts[0]
		var hi: Vector2 = pts[0]
		for p: Vector2 in pts:
			lo = Vector2(minf(lo.x, p.x), minf(lo.y, p.y))
			hi = Vector2(maxf(hi.x, p.x), maxf(hi.y, p.y))
		out.append({"half": half, "points": pts, "lo": lo - Vector2(half, half), "hi": hi + Vector2(half, half)})
	return out


## Phase 33: whether (x, z) is on one of `list` (walk_roads): within half its width of its line, or of its one
## point (a round plaza). The server's on_road (world_geom.cpp), line for line.
static func on_road(list: Array[Dictionary], x: float, z: float) -> bool:
	var at: Vector2 = Vector2(x, z)
	for r: Dictionary in list:
		var lo: Vector2 = r["lo"]
		var hi: Vector2 = r["hi"]
		if x < lo.x or x > hi.x or z < lo.y or z > hi.y:
			continue
		var pts: PackedVector2Array = r["points"]
		var hh: float = float(r["half"]) * float(r["half"])
		if pts.size() == 1:
			if at.distance_squared_to(pts[0]) <= hh:
				return true
			continue
		for i: int in range(pts.size() - 1):
			var a: Vector2 = pts[i]
			var d: Vector2 = pts[i + 1] - a
			var ll: float = d.length_squared()
			var t: float = clampf((at - a).dot(d) / ll, 0.0, 1.0) if ll > 0.0 else 0.0
			if (a + d * t).distance_squared_to(at) <= hh:
				return true
	return false


## Phase 33: the speed a road adds: 1 + pct/100 on one out of combat, else 1 (spells.cpp road_speed_multiplier).
static func road_speed_multiplier(on: bool, in_combat: bool, pct: float) -> float:
	return 1.0 + clampf(pct, 0.0, 100.0) / 100.0 if on and not in_combat else 1.0


## Phase 33: how much faster a step from (x, z) goes for the road under it: nothing in a fight or sneaking
## (`blocked`) or on a fear's run (the server's apply_inputs, zone.cpp).
static func step_factor(list: Array[Dictionary], x: float, z: float, blocked: bool, fleeing: bool, pct: float) -> float:
	if list.is_empty() or fleeing:
		return 1.0
	return road_speed_multiplier(on_road(list, x, z), blocked, pct)


## Metres per mask pixel for a zone.
static func mask_resolution(z: ZoneData) -> float:
	return maxf(1.0, maxf(z.bounds.size.x, z.bounds.size.y) / float(MASK_MAX))


## The zone's mask (built once, kept on the ZoneData), or null when it has no roads and no rivers.
## Pixel (i, j) covers the square from bounds.position + (i, j) * mask_resolution.
static func mask(z: ZoneData) -> Image:
	if z.route_mask != null or z.route_mask_built:
		return z.route_mask
	z.route_mask_built = true
	var list: Array[Dictionary] = roads(z)
	if list.is_empty() and z.geom.rivers.is_empty():
		return null
	var res: float = mask_resolution(z)
	var w: int = maxi(1, int(ceilf(z.bounds.size.x / res)))
	var h: int = maxi(1, int(ceilf(z.bounds.size.y / res)))
	var img: Image = Image.create(w, h, false, Image.FORMAT_RGBA8)
	img.fill(Color(0, 0, 0, 0))
	for rd: Dictionary in list:
		var channel: int = 1 if str(rd["kind"]) == "street" else 0
		_paint_line(img, z.bounds.position, res, rd["points"] as PackedVector2Array, float(rd["width"]) * 0.5, FEATHER, channel)
	for r: Dictionary in z.geom.rivers:
		var line: PackedVector2Array = _river_line(r)
		var half: float = float(r["width"]) * 0.5
		var bank: float = float(r["bank"])
		# B: near the river (its carved banks), A: its water.
		_paint_line(img, z.bounds.position, res, line, half + bank * 0.5, bank * 0.5, 2)
		_paint_line(img, z.bounds.position, res, line, half, FEATHER, 3)
	z.route_mask = img
	return img


## The mask as a texture with the rect it covers (x, z origin and size, metres), or {} with none.
static func mask_texture(z: ZoneData) -> Dictionary:
	var img: Image = mask(z)
	if img == null:
		return {}
	var res: float = mask_resolution(z)
	return {"texture": ImageTexture.create_from_image(img),
		"rect": Vector4(z.bounds.position.x, z.bounds.position.y, float(img.get_width()) * res, float(img.get_height()) * res)}


## The mask at (x, z): Color(path, street, near a river, water); all zero off the mask.
static func sample(z: ZoneData, x: float, zz: float) -> Color:
	var img: Image = mask(z)
	if img == null:
		return Color(0, 0, 0, 0)
	var res: float = mask_resolution(z)
	var i: int = int(floorf((x - z.bounds.position.x) / res))
	var j: int = int(floorf((zz - z.bounds.position.y) / res))
	if i < 0 or j < 0 or i >= img.get_width() or j >= img.get_height():
		return Color(0, 0, 0, 0)
	return img.get_pixel(i, j)


## Whether ground clutter (grass, flowers) may grow at (x, z): not on a road and not in a river.
static func clear_at(z: ZoneData, x: float, zz: float) -> bool:
	var c: Color = sample(z, x, zz)
	return c.r < 0.15 and c.g < 0.15 and c.a < 0.15


## Paints a line `half` metres wide either side into one channel, fading out over `feather` past
## that, keeping the brighter of what is there and the new paint.
static func _paint_line(img: Image, origin: Vector2, res: float, pts: PackedVector2Array, half: float, feather: float, channel: int) -> void:
	var reach: float = half + feather
	var n: int = pts.size()
	for k: int in range(maxi(1, n - 1)):
		var a: Vector2 = pts[k]
		var b: Vector2 = pts[mini(k + 1, n - 1)]
		var lo: Vector2 = Vector2(minf(a.x, b.x), minf(a.y, b.y)) - Vector2(reach, reach)
		var hi: Vector2 = Vector2(maxf(a.x, b.x), maxf(a.y, b.y)) + Vector2(reach, reach)
		var i0: int = maxi(0, int(floorf((lo.x - origin.x) / res)))
		var i1: int = mini(img.get_width() - 1, int(floorf((hi.x - origin.x) / res)))
		var j0: int = maxi(0, int(floorf((lo.y - origin.y) / res)))
		var j1: int = mini(img.get_height() - 1, int(floorf((hi.y - origin.y) / res)))
		for j: int in range(j0, j1 + 1):
			for i: int in range(i0, i1 + 1):
				var p: Vector2 = origin + Vector2((float(i) + 0.5) * res, (float(j) + 0.5) * res)
				var d: float = Geometry2D.get_closest_point_to_segment(p, a, b).distance_to(p)
				if d >= reach:
					continue
				var v: float = 1.0 - smoothstep(half - feather, reach, d)
				var c: Color = img.get_pixel(i, j)
				if v > c[channel]:
					c[channel] = v
					img.set_pixel(i, j, c)


static func _river_line(r: Dictionary) -> PackedVector2Array:
	var p: PackedFloat32Array = r["points"]
	var out: PackedVector2Array = PackedVector2Array()
	for i: int in range(0, p.size() - 1, 2):
		out.append(Vector2(p[i], p[i + 1]))
	return out


## The water of every river: a ribbon at its level along its line (its points run downstream), UV.x
## across (0 one bank, 1 the other) and UV.y metres along, for the flowing shader. `look` is the biome's
## "river" block (environments.json: color, foam, opacity, speed).
static func add_rivers(parent: Node3D, z: ZoneData, look: Dictionary, normal_tex: Texture2D) -> void:
	if z.geom.rivers.is_empty():
		return
	var holder: Node3D = Node3D.new()
	holder.name = "Rivers"
	parent.add_child(holder)
	for k: int in range(z.geom.rivers.size()):
		var r: Dictionary = z.geom.rivers[k]
		var mi: MeshInstance3D = MeshInstance3D.new()
		mi.name = "River%d" % k
		mi.mesh = river_mesh(r)
		mi.material_override = river_material(r, look, normal_tex)
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		holder.add_child(mi)


static func river_mesh(r: Dictionary) -> ArrayMesh:
	var line: PackedVector2Array = _river_line(r)
	var half: float = float(r["width"]) * 0.5
	var out: float = half + float(r["bank"]) * RIBBON_BANK
	var level: float = float(r["level"])
	var st: SurfaceTool = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var along: float = 0.0
	var n: int = line.size()
	for i: int in range(n):
		if i > 0:
			along += line[i].distance_to(line[i - 1])
		var d_in: Vector2 = (line[i] - line[maxi(i - 1, 0)]).normalized() if i > 0 else Vector2.ZERO
		var d_out: Vector2 = (line[i + 1] - line[i]).normalized() if i < n - 1 else Vector2.ZERO
		var dir: Vector2 = (d_in + d_out).normalized()
		var side: Vector2 = Vector2(-dir.y, dir.x)
		# A mitred corner: at a bend the offset grows so both segments keep their full width (capped at
		# twice, for a bend near a U-turn).
		var seg: Vector2 = d_in if i > 0 else d_out
		var miter: float = 1.0 / maxf(absf(dir.dot(seg)), 0.5)
		for s: int in range(2):
			var sd: float = -1.0 if s == 0 else 1.0
			var p: Vector2 = line[i] + side * sd * out * miter
			st.set_normal(Vector3.UP)
			# UV.x: 0 and 1 at the ribbon's edges; the water's own edge is at 0.5 -+ half / (2 * out).
			st.set_uv(Vector2(float(s), along))
			st.add_vertex(Vector3(p.x, level, p.y))
	for i: int in range(n - 1):
		var a: int = i * 2
		st.add_index(a)
		st.add_index(a + 2)
		st.add_index(a + 1)
		st.add_index(a + 1)
		st.add_index(a + 2)
		st.add_index(a + 3)
	# The ripples are a normal map: it needs tangents along the ribbon's UVs.
	st.generate_tangents()
	return st.commit()


static func river_material(r: Dictionary, look: Dictionary, normal_tex: Texture2D) -> ShaderMaterial:
	var m: ShaderMaterial = ShaderMaterial.new()
	m.shader = RIVER_SHADER
	m.set_shader_parameter("color", _color(look.get("color"), Color(0.14, 0.24, 0.25)))
	m.set_shader_parameter("foam_color", _color(look.get("foam"), Color(0.86, 0.9, 0.88)))
	m.set_shader_parameter("opacity", clampf(float(look.get("opacity", 0.78)), 0.0, 1.0))
	m.set_shader_parameter("speed", clampf(float(look.get("speed", 0.6)), 0.0, 5.0))
	m.set_shader_parameter("normal_tex", normal_tex)
	var half: float = float(r["width"]) * 0.5
	m.set_shader_parameter("edge", half / (half + float(r["bank"]) * RIBBON_BANK))
	m.set_shader_parameter("width", half * 2.0)
	return m


static func _color(v: Variant, fallback: Color) -> Color:
	if v is String and Color.html_is_valid(str(v)):
		return Color.html(str(v))
	return fallback


## A timber bridge for each of the terrain's bridges: a planked deck at its height (the height walkers
## stand at), beams under its edges, posts down into the river bed and a rail along each side.
static func add_bridges(parent: Node3D, z: ZoneData) -> void:
	if z.geom.bridges.is_empty():
		return
	var holder: Node3D = Node3D.new()
	holder.name = "Bridges"
	parent.add_child(holder)
	var mat: StandardMaterial3D = StandardMaterial3D.new()
	mat.vertex_color_use_as_albedo = true
	mat.roughness = 0.95
	for k: int in range(z.geom.bridges.size()):
		var b: PackedFloat32Array = z.geom.bridges[k]
		var mi: MeshInstance3D = MeshInstance3D.new()
		mi.name = "Bridge%d" % k
		mi.mesh = bridge_mesh(b, z.geom)
		mi.material_override = mat
		mi.position = Vector3(b[0], 0.0, b[1])
		mi.rotation.y = b[2]
		holder.add_child(mi)


## A bridge's mesh in its own frame: +Z along its length, +X across, y in world height.
static func bridge_mesh(b: PackedFloat32Array, geom: ZoneGeom) -> ArrayMesh:
	var length: float = b[3]
	var width: float = b[4]
	var deck: float = b[5]
	var c: float = cos(b[2])
	var s: float = sin(b[2])
	var st: SurfaceTool = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var wood: Color = Color(0.42, 0.3, 0.2)
	# Planks across the deck, each a shade off its neighbours.
	var planks: int = maxi(1, int(length / PLANK))
	var step: float = length / float(planks)
	for i: int in range(planks):
		var shade: float = 0.88 + 0.12 * float((i * 7) % 5) / 4.0
		var zc: float = -length * 0.5 + (float(i) + 0.5) * step
		_box(st, Vector3(0.0, deck - DECK_THICK * 0.5, zc), Vector3(width, DECK_THICK, step * 0.92), wood * shade)
	# Beams under both edges, then posts every POST_GAP down to the ground, and the rails.
	var dark: Color = wood.darkened(0.3)
	for side: float in [-1.0, 1.0]:
		var x: float = side * (width * 0.5 - POST * 0.5)
		_box(st, Vector3(x, deck - DECK_THICK - 0.15, 0.0), Vector3(POST, 0.3, length), dark)
		var posts: int = maxi(1, int(length / POST_GAP))
		for i: int in range(posts + 1):
			var zc: float = -length * 0.5 + length * float(i) / float(posts)
			# The ground under the post, in world space (the mesh is placed at the bridge's x, z and yaw).
			var wx: float = b[0] + x * c + zc * s
			var wz: float = b[1] - x * s + zc * c
			var foot: float = minf(geom.ground(wx, wz), deck - DECK_THICK) - 0.3
			var top: float = deck + RAIL_HEIGHT
			_box(st, Vector3(x, (foot + top) * 0.5, zc), Vector3(POST, top - foot, POST), dark)
		_box(st, Vector3(x, deck + RAIL_HEIGHT - 0.06, 0.0), Vector3(0.14, 0.12, length), wood)
	st.generate_normals()
	return st.commit()


## An axis-aligned box into a SurfaceTool (flat-shaded: every face its own vertices).
static func _box(st: SurfaceTool, centre: Vector3, size: Vector3, col: Color) -> void:
	var h: Vector3 = size * 0.5
	var faces: Array = [
		[Vector3(1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, 1)], [Vector3(-1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, -1)],
		[Vector3(0, 1, 0), Vector3(0, 0, 1), Vector3(1, 0, 0)], [Vector3(0, -1, 0), Vector3(0, 0, -1), Vector3(1, 0, 0)],
		[Vector3(0, 0, 1), Vector3(1, 0, 0), Vector3(0, 1, 0)], [Vector3(0, 0, -1), Vector3(-1, 0, 0), Vector3(0, 1, 0)]]
	for f: Array in faces:
		var n: Vector3 = f[0]
		var u: Vector3 = f[1]
		var v: Vector3 = f[2]
		var o: Vector3 = centre + n * h
		var du: Vector3 = u * h
		var dv: Vector3 = v * h
		var q: Array[Vector3] = [o - du - dv, o + du - dv, o + du + dv, o - du + dv]
		for idx: int in [0, 2, 1, 0, 3, 2]:
			st.set_color(col)
			st.add_vertex(q[idx])
