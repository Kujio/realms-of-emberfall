## Phase 29: dungeon architecture. Arches over the doorways, pilasters, a moulding at the foot of the walls
## and a cornice along their tops, ribs or timber frames across the corridors, rock buttresses and rubble in
## caves, wall lights with a glow on the stone, and a seal on the boss room's floor. Everything is built here
## from the seeded layout (DungeonGen, the same grid the server collides against) and the biome's
## 'architecture' block in content/environments.json, so a new dungeon needs no art.
##
## Walk-through by design: no piece stands more than REACH out from a wall face below head height, and the
## player keeps BODY_RADIUS (0.4 m) from every wall, so nothing new blocks a path or needs server collision.
## Each kind of piece is one MultiMesh (a handful of draw calls per dungeon).
extends RefCounted

const DungeonGen := preload("res://scripts/world/dungeon_gen.gd")
const ZoneData := preload("res://scripts/world/zone_data.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const FLAME_SHADER: Shader = preload("res://shaders/dungeon_flame.gdshader")
const GLOW_SHADER: Shader = preload("res://shaders/dungeon_glow.gdshader")
const SEAL_SHADER: Shader = preload("res://shaders/dungeon_seal.gdshader")

const WALL_HEIGHT: float = 6.0
## The most a piece stands out from a wall face below HEAD metres (the player keeps 0.4 m from walls).
const REACH: float = 0.35
const HEAD: float = 2.6
const STYLES: Array[String] = ["masonry", "timber", "rock", "none"]
const ARCHES: Array[String] = ["round", "pointed"]
const LIGHTS: Array[String] = ["torch", "lantern", "crystal", "fungus", "ember", ""]
## Sides of a floor cell: 0 north (-z), 1 east (+x), 2 south (+z), 3 west (-x).
const DX: Array[int] = [0, 1, 0, -1]
const DZ: Array[int] = [-1, 0, 1, 0]
## The widest doorway or corridor (in cells) that gets an arch or a frame; wider gaps are left open.
const MAX_SPAN: int = 3

static var _meshes: Dictionary = {}


## The layout's features, from the grid alone (pure and deterministic, so tests can pin them):
##  room_of:   PackedInt32Array, each cell's room or -1 (a corridor, or rock)
##  faces:     Array[Vector3i] (x, z, side): a floor cell with a wall on that side
##  doors:     Array[Dictionary] {room, side, start, cells}: a gap in a room's wall where a corridor leaves,
##             `cells` wide from `start` (x for a north or south wall, z for east or west), with wall on both
##             hands, so an arch has something to stand on
##  crossings: Array[Dictionary] {x, z, axis, cells}: a straight stretch of corridor at least a cell from any
##             room. axis 0: it runs north-south and the section spans x from x; axis 1: east-west, spanning z
static func plan(d: DungeonGen) -> Dictionary:
	var room_of: PackedInt32Array = PackedInt32Array()
	room_of.resize(d.w * d.h)
	room_of.fill(-1)
	for i: int in range(d.rooms.size()):
		var r: Dictionary = d.rooms[i]
		for zz: int in range(int(r["z"]), int(r["z"]) + int(r["h"])):
			for xx: int in range(int(r["x"]), int(r["x"]) + int(r["w"])):
				if xx >= 0 and zz >= 0 and xx < d.w and zz < d.h:
					room_of[zz * d.w + xx] = i
	var faces: Array[Vector3i] = []
	for zz: int in range(d.h):
		for xx: int in range(d.w):
			if not _open(d, xx, zz):
				continue
			for s: int in range(4):
				if not _open(d, xx + DX[s], zz + DZ[s]):
					faces.append(Vector3i(xx, zz, s))
	var doors: Array[Dictionary] = []
	for i: int in range(d.rooms.size()):
		var r: Dictionary = d.rooms[i]
		var rx: int = int(r["x"])
		var rz: int = int(r["z"])
		var rw: int = int(r["w"])
		var rh: int = int(r["h"])
		for s: int in range(4):
			var lo: int = rx if s % 2 == 0 else rz
			var n: int = rw if s % 2 == 0 else rh
			var line: int = [rz - 1, rx + rw, rz + rh, rx - 1][s]
			var t: int = lo
			while t < lo + n:
				if not _open_on(d, s, line, t):
					t += 1
					continue
				var start: int = t
				while t < lo + n and _open_on(d, s, line, t):
					t += 1
				var cells: int = t - start
				# A gap that runs on past the room's corner is a corridor hugging the wall, not a door.
				if cells <= MAX_SPAN and not _open_on(d, s, line, start - 1) and not _open_on(d, s, line, t):
					doors.append({"room": i, "side": s, "start": start, "cells": cells})
	var crossings: Array[Dictionary] = []
	for axis: int in range(2):
		# axis 0 scans rows (sections across x), axis 1 columns (sections across z).
		var outer: int = d.h if axis == 0 else d.w
		var inner: int = d.w if axis == 0 else d.h
		for o: int in range(outer):
			var t: int = 0
			while t < inner:
				if not _corridor(d, room_of, axis, o, t):
					t += 1
					continue
				var start: int = t
				while t < inner and _corridor(d, room_of, axis, o, t):
					t += 1
				var cells: int = t - start
				if cells > MAX_SPAN or _cell_open(d, axis, o, start - 1) or _cell_open(d, axis, o, t):
					continue
				var straight: bool = true
				for k: int in range(start, t):
					for off: int in [-2, -1, 1, 2]:
						var ok: bool = _corridor(d, room_of, axis, o + off, k) if absi(off) == 1 else not _in_room(d, room_of, axis, o + off, k)
						if not ok:
							straight = false
				if straight:
					var x: int = start if axis == 0 else o
					var zz: int = o if axis == 0 else start
					crossings.append({"x": x, "z": zz, "axis": axis, "cells": cells})
	return {"room_of": room_of, "faces": faces, "doors": doors, "crossings": crossings}


static func _open(d: DungeonGen, x: int, z: int) -> bool:
	return x >= 0 and z >= 0 and x < d.w and z < d.h and d.solid[z * d.w + x] == 0


## A cell on the line just outside a room's side s, t along that side.
static func _open_on(d: DungeonGen, s: int, line: int, t: int) -> bool:
	return _open(d, t, line) if s % 2 == 0 else _open(d, line, t)


static func _cell_open(d: DungeonGen, axis: int, o: int, t: int) -> bool:
	return _open(d, t, o) if axis == 0 else _open(d, o, t)


static func _corridor(d: DungeonGen, room_of: PackedInt32Array, axis: int, o: int, t: int) -> bool:
	var x: int = t if axis == 0 else o
	var z: int = o if axis == 0 else t
	return _open(d, x, z) and room_of[z * d.w + x] < 0


static func _in_room(d: DungeonGen, room_of: PackedInt32Array, axis: int, o: int, t: int) -> bool:
	var x: int = t if axis == 0 else o
	var z: int = o if axis == 0 else t
	return x >= 0 and z >= 0 and x < d.w and z < d.h and room_of[z * d.w + x] >= 0


## The biome's architecture settings over the defaults (content/environments.json 'architecture').
static func settings(z: ZoneData) -> Dictionary:
	return Surfaces.block(z, "architecture")


## Builds the pieces under parent (a node named "Architecture"); null when the style is "none" or the zone
## has no layout. wall_mat is the walls' own material, which rock pieces share.
static func build(parent: Node3D, z: ZoneData, d: DungeonGen, wall_mat: Material) -> Node3D:
	var a: Dictionary = settings(z)
	var style: String = str(a.get("style", "masonry"))
	if style == "none" or not STYLES.has(style) or d == null or d.rooms.is_empty():
		return null
	var p: Dictionary = plan(d)
	var holder: Node3D = Node3D.new()
	holder.name = "Architecture"
	parent.add_child(holder)
	var groups: Dictionary = {}
	var mats: Dictionary = _materials(z, a, wall_mat)
	match style:
		"masonry":
			_masonry(groups, d, p, a, mats)
		"timber":
			_timber(groups, d, p, a, mats)
		"rock":
			_rock(groups, d, p, a, mats)
	_lights(groups, d, p, a, mats)
	_seal(groups, d, a)
	for key: String in groups.keys():
		var g: Dictionary = groups[key]
		_emit(holder, key, g["mesh"] as Mesh, g["mat"] as Material, g["at"] as Array[Transform3D], bool(g["shade"]))
	return holder


static func _materials(z: ZoneData, a: Dictionary, wall_mat: Material) -> Dictionary:
	var wall_c: Color = z.color("wall", Color(0.35, 0.31, 0.29))
	var trim_tint: Color = _color(a.get("trim_tint"), wall_c.lightened(0.18))
	var light: Color = _color(a.get("light"), Color(1.0, 0.62, 0.3))
	var metal: StandardMaterial3D = StandardMaterial3D.new()
	metal.albedo_color = Color(0.16, 0.14, 0.13)
	metal.metallic = 0.6
	metal.roughness = 0.55
	var flame: ShaderMaterial = ShaderMaterial.new()
	flame.shader = FLAME_SHADER
	flame.set_shader_parameter("color", light)
	var glow: ShaderMaterial = ShaderMaterial.new()
	glow.shader = GLOW_SHADER
	glow.set_shader_parameter("color", light)
	glow.set_shader_parameter("strength", clampf(float(a.get("glow", 0.35)), 0.0, 1.0))
	var gem: StandardMaterial3D = StandardMaterial3D.new()
	gem.albedo_color = light.darkened(0.3)
	gem.emission_enabled = true
	gem.emission = light
	gem.emission_energy_multiplier = 1.6
	gem.roughness = 0.2
	return {
		"wall": wall_mat,
		"trim": Surfaces.architecture_material(z, str(a.get("trim", "blocks")), trim_tint, float(a.get("trim_scale", 3.0))),
		"timber": Surfaces.architecture_material(z, "timber", _color(a.get("timber_tint"), Color(0.42, 0.29, 0.18)), 2.0),
		"metal": metal, "flame": flame, "glow": glow, "gem": gem, "light": light,
	}


static func _color(v: Variant, fallback: Color) -> Color:
	return Color.html(str(v)) if v is String and Color.html_is_valid(str(v)) else fallback


## A repeatable 0..1 per cell and purpose (the same dungeon always gets the same pieces).
static func _h(x: int, z: int, k: int) -> float:
	return Builder.h(x, z, k)


static func _add(groups: Dictionary, key: String, mesh: Mesh, mat: Material, xf: Transform3D, shade: bool = true) -> void:
	if not groups.has(key):
		var at: Array[Transform3D] = []
		groups[key] = {"mesh": mesh, "mat": mat, "at": at, "shade": shade}
	(groups[key]["at"] as Array[Transform3D]).append(xf)


## The transform that stands a piece built against a wall in the z = 0 plane (reaching toward +z) on the
## given face of cell (x, z), moved `along` metres along the wall (toward +x or +z).
static func _on_face(d: DungeonGen, x: int, z: int, s: int, along: float = 0.0) -> Transform3D:
	var n: Vector3 = Vector3(-DX[s], 0.0, -DZ[s])  # into the room
	var c: Vector3 = Vector3(d.origin.x + (float(x) + 0.5) * d.cell, 0.0, d.origin.y + (float(z) + 0.5) * d.cell)
	var tangent: Vector3 = Vector3(1, 0, 0) if s % 2 == 0 else Vector3(0, 0, 1)
	var pos: Vector3 = c - n * d.cell * 0.5 + tangent * along
	return Transform3D(Basis(Vector3.UP, atan2(n.x, n.z)), pos)


## A doorway's transform: centred on the gap in the room's wall line, local x across it, local +z into the room
## (so a door piece built at z <= 0 stands in the corridor's mouth, flush with the room's wall).
static func _across(d: DungeonGen, door: Dictionary) -> Transform3D:
	var s: int = int(door["side"])
	var r: Dictionary = d.rooms[int(door["room"])]
	var mid: float = float(door["start"]) + float(door["cells"]) * 0.5
	var pos: Vector3
	match s:
		0:
			pos = Vector3(mid, 0.0, float(r["z"]))
		1:
			pos = Vector3(float(r["x"]) + float(r["w"]), 0.0, mid)
		2:
			pos = Vector3(mid, 0.0, float(r["z"]) + float(r["h"]))
		_:
			pos = Vector3(float(r["x"]), 0.0, mid)
	pos = Vector3(d.origin.x + pos.x * d.cell, 0.0, d.origin.y + pos.z * d.cell)
	return Transform3D(Basis(Vector3.UP, atan2(float(-DX[s]), float(-DZ[s]))), pos)


static func _crossing(d: DungeonGen, c: Dictionary) -> Transform3D:
	var axis: int = int(c["axis"])
	var cells: float = float(c["cells"])
	var x: float = float(c["x"]) + (cells * 0.5 if axis == 0 else 0.5)
	var z: float = float(c["z"]) + (0.5 if axis == 0 else cells * 0.5)
	return Transform3D(Basis(Vector3.UP, 0.0 if axis == 0 else PI * 0.5), Vector3(d.origin.x + x * d.cell, 0.0, d.origin.y + z * d.cell))


## A crossing picked every `every` cells along its corridor.
static func _every(c: Dictionary, every: int) -> bool:
	return every > 0 and (int(c["z"]) if int(c["axis"]) == 0 else int(c["x"])) % every == 0


# --- styles ----------------------------------------------------------------------------------------

static func _masonry(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var trim: Material = mats["trim"]
	var pointed: bool = str(a.get("arch", "round")) == "pointed"
	var ruined: float = clampf(float(a.get("ruined", 0.0)), 0.0, 0.9)
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		# Odd sides sit a centimetre higher, so two mouldings meeting in a corner never fight for a face.
		var lift: float = 0.01 * float(f.z % 2)
		if _h(f.x, f.y, f.z + 11) >= ruined:
			_add(groups, "Plinth%d" % (f.z % 2), _mesh("plinth_%s" % d.cell, func() -> Mesh: return _plinth_mesh(d.cell)), trim,
				_on_face(d, f.x, f.y, f.z).translated_local(Vector3(0, lift, 0)))
		if _h(f.x, f.y, f.z + 23) >= ruined * 1.5:
			_add(groups, "Cornice%d" % (f.z % 2), _mesh("cornice_%s" % d.cell, func() -> Mesh: return _cornice_mesh(d.cell)), trim,
				_on_face(d, f.x, f.y, f.z).translated_local(Vector3(0, lift, 0)))
	var every: int = clampi(int(a.get("pilaster_every", 2)), 0, 8)
	for f: Vector3i in _pilaster_spots(d, p, every):
		if _h(f.x, f.y, f.z + 37) >= ruined:
			_add(groups, "Pilasters", _mesh("pilaster", func() -> Mesh: return _pilaster_mesh()), trim, _on_face(d, f.x, f.y, f.z, d.cell * 0.5))
	for door: Dictionary in p["doors"] as Array[Dictionary]:
		var cells: int = int(door["cells"])
		_add(groups, "Arch%s%d" % ["P" if pointed else "R", cells], _mesh("arch_%s_%d_%s" % [pointed, cells, d.cell],
			func() -> Mesh: return _arch_mesh(float(cells) * d.cell, pointed, 0.56)), trim, _across(d, door))
	var ribs: int = clampi(int(a.get("rib_every", 3)), 0, 16)
	for c: Dictionary in p["crossings"] as Array[Dictionary]:
		if _every(c, ribs):
			var cells: int = int(c["cells"])
			_add(groups, "Rib%s%d" % ["P" if pointed else "R", cells], _mesh("rib_%s_%d_%s" % [pointed, cells, d.cell],
				func() -> Mesh: return _arch_mesh(float(cells) * d.cell, pointed, 0.5, true)), trim, _crossing(d, c))
	_rubble(groups, d, p, a, mats)


static func _timber(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var wood: Material = mats["timber"]
	for door: Dictionary in p["doors"] as Array[Dictionary]:
		var cells: int = int(door["cells"])
		_add(groups, "Frame%d" % cells, _mesh("frame_%d_%s" % [cells, d.cell], func() -> Mesh: return _frame_mesh(float(cells) * d.cell)),
			wood, _across(d, door).translated_local(Vector3(0, 0, -0.23)))
	var every: int = clampi(int(a.get("rib_every", 3)), 0, 16)
	for c: Dictionary in p["crossings"] as Array[Dictionary]:
		if _every(c, every):
			var cells: int = int(c["cells"])
			_add(groups, "Frame%d" % cells, _mesh("frame_%d_%s" % [cells, d.cell], func() -> Mesh: return _frame_mesh(float(cells) * d.cell)),
				wood, _crossing(d, c))
	# Props along the room walls, with a beam (a wall plate) along their tops.
	for f: Vector3i in _pilaster_spots(d, p, clampi(int(a.get("pilaster_every", 2)), 0, 8)):
		_add(groups, "Posts", _mesh("post", func() -> Mesh: return _post_mesh()), wood, _on_face(d, f.x, f.y, f.z, d.cell * 0.5))
	var room_of: PackedInt32Array = p["room_of"]
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		if room_of[f.y * d.w + f.x] >= 0:
			_add(groups, "Plate%d" % (f.z % 2), _mesh("plate_%s" % d.cell, func() -> Mesh: return _plate_mesh(d.cell)), wood,
				_on_face(d, f.x, f.y, f.z).translated_local(Vector3(0, 0.01 * float(f.z % 2), 0)))
	_rubble(groups, d, p, a, mats)


static func _rock(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var rock: Material = mats["wall"]
	var every: int = clampi(int(a.get("pilaster_every", 2)), 0, 8)
	for f: Vector3i in _pilaster_spots(d, p, every):
		var v: int = int(_h(f.x, f.y, f.z + 41) * 4.0)
		if _h(f.x, f.y, f.z + 43) < 0.7:
			_add(groups, "Buttress%d" % v, _mesh("buttress_%d" % v, func() -> Mesh: return _buttress_mesh(v)), rock,
				_on_face(d, f.x, f.y, f.z, d.cell * 0.5))
	for door: Dictionary in p["doors"] as Array[Dictionary]:
		var cells: int = int(door["cells"])
		_add(groups, "Lintel%d" % cells, _mesh("lintel_%d_%s" % [cells, d.cell], func() -> Mesh: return _lintel_mesh(float(cells) * d.cell)),
			rock, _across(d, door))
	_rubble(groups, d, p, a, mats)


## Fallen stone along the foot of the walls: a share of the faces ('rubble', 0..1) get a few chunks.
static func _rubble(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var share: float = clampf(float(a.get("rubble", 0.25)), 0.0, 1.0)
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		if _h(f.x, f.y, f.z + 53) < share:
			var v: int = int(_h(f.x, f.y, f.z + 59) * 3.0)
			var along: float = (_h(f.x, f.y, f.z + 61) - 0.5) * d.cell * 0.6
			_add(groups, "Rubble%d" % v, _mesh("rubble_%d" % v, func() -> Mesh: return _rubble_mesh(v)), mats["wall"] as Material,
				_on_face(d, f.x, f.y, f.z, along))


## Where pilasters (or posts, or buttresses) stand: the edge between two faces of one straight room wall,
## every `every` cells along it. Returned as the first face of each pair (the piece goes half a cell along).
static func _pilaster_spots(d: DungeonGen, p: Dictionary, every: int) -> Array[Vector3i]:
	var out: Array[Vector3i] = []
	if every <= 0:
		return out
	var room_of: PackedInt32Array = p["room_of"]
	var is_face: Dictionary = {}
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		is_face[f] = true
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		var room: int = room_of[f.y * d.w + f.x]
		if room < 0:
			continue
		var nx: int = f.x + (1 if f.z % 2 == 0 else 0)
		var nz: int = f.y + (0 if f.z % 2 == 0 else 1)
		var t: int = nx if f.z % 2 == 0 else nz  # the edge's coordinate along the wall
		if t % every != 0 or not is_face.has(Vector3i(nx, nz, f.z)) or room_of[nz * d.w + nx] != room:
			continue
		out.append(f)
	return out


## Wall lights: every `light_every` cells along a room's walls, and along corridors one side at a time.
static func _lights(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var kind: String = str(a.get("lights", "torch"))
	if kind == "" or not LIGHTS.has(kind):
		return
	var every: int = clampi(int(a.get("light_every", 3)), 1, 16)
	var room_of: PackedInt32Array = p["room_of"]
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		var t: int = f.x if f.z % 2 == 0 else f.y
		var in_room: bool = room_of[f.y * d.w + f.x] >= 0
		if in_room and t % every != every / 2:
			continue
		if not in_room and (t % (every + 1) != 0 or f.z >= 2):
			continue
		var xf: Transform3D = _on_face(d, f.x, f.y, f.z)
		match kind:
			"torch":
				_add(groups, "Sconces", _mesh("sconce", func() -> Mesh: return _sconce_mesh()), mats["metal"] as Material, xf)
				_add(groups, "Flames", _mesh("flame", func() -> Mesh: return _flame_mesh(1.5)), mats["flame"] as Material, xf.translated_local(Vector3(0, 3.1, 0.3)), false)
			"lantern":
				_add(groups, "Lanterns", _mesh("lantern", func() -> Mesh: return _lantern_mesh()), mats["metal"] as Material, xf)
				_add(groups, "Flames", _mesh("flame_small", func() -> Mesh: return _flame_mesh(0.75)), mats["flame"] as Material,
					xf.translated_local(Vector3(0, 2.95, 0.32)), false)
			"crystal":
				_add(groups, "Sconces", _mesh("sconce", func() -> Mesh: return _sconce_mesh()), mats["metal"] as Material, xf)
				_add(groups, "Crystals", _mesh("crystal", func() -> Mesh: return _crystal_mesh()), mats["gem"] as Material, xf.translated_local(Vector3(0, 3.2, 0.3)), false)
			"fungus":
				_add(groups, "Fungus", _mesh("fungus", func() -> Mesh: return _fungus_mesh()), mats["gem"] as Material, xf, false)
			"ember":
				_add(groups, "Embers", _mesh("ember", func() -> Mesh: return _rubble_mesh(2)), mats["gem"] as Material, xf, false)
		var glow_y: float = 0.4 if kind == "fungus" or kind == "ember" else 3.2
		_add(groups, "GlowWall", _mesh("glow_wall", func() -> Mesh: return _glow_wall_mesh()), mats["glow"] as Material, xf.translated_local(Vector3(0, glow_y, 0.03)), false)
		_add(groups, "GlowFloor", _mesh("glow_floor", func() -> Mesh: return _glow_floor_mesh()), mats["glow"] as Material, xf.translated_local(Vector3(0, 0.03, 1.4)), false)


## A ring of inlaid lines on the boss room's floor ('seal': #rrggbb, or "" for none).
static func _seal(groups: Dictionary, d: DungeonGen, a: Dictionary) -> void:
	var v: Variant = a.get("seal", "")
	if not (v is String) or not Color.html_is_valid(str(v)):
		return
	var m: ShaderMaterial = ShaderMaterial.new()
	m.shader = SEAL_SHADER
	m.set_shader_parameter("color", Color.html(str(v)))
	m.set_shader_parameter("glow", clampf(float(a.get("seal_glow", 0.0)), 0.0, 2.0))
	var c: Vector2 = d.room_center(d.boss)
	var r: float = maxf(2.0, d.room_radius(d.boss) * 0.55)
	_add(groups, "Seal", _mesh("seal", func() -> Mesh: return _seal_mesh()), m, Transform3D(Basis().scaled(Vector3(r, 1.0, r)), Vector3(c.x, 0.015, c.y)), false)


static func _emit(holder: Node3D, label: String, mesh: Mesh, mat: Material, at: Array[Transform3D], shade: bool) -> void:
	var mm: MultiMesh = MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_colors = true
	mm.mesh = mesh
	mm.instance_count = at.size()
	for i: int in range(at.size()):
		mm.set_instance_transform(i, at[i])
		var o: Vector3 = at[i].origin
		var k: float = 0.9 + 0.16 * fposmod(sin(o.x * 12.9898 + o.z * 78.233) * 43758.5453, 1.0) if shade else 1.0
		mm.set_instance_color(i, Color(k, k, k))
	var mmi: MultiMeshInstance3D = MultiMeshInstance3D.new()
	mmi.name = label
	mmi.multimesh = mm
	mmi.material_override = mat
	mmi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	holder.add_child(mmi)


static func _mesh(key: String, make: Callable) -> Mesh:
	if not _meshes.has(key):
		_meshes[key] = make.call()
	return _meshes[key] as Mesh


# --- meshes (built facing +z from a wall in the z = 0 plane, x along it, y up) ----------------------

class Builder:
	var st: SurfaceTool = SurfaceTool.new()

	static func h(x: int, z: int, k: int) -> float:
		var v: int = (x * 73856093) ^ (z * 19349663) ^ (k * 83492791)
		v = ((v ^ (v >> 13)) * 1274126177) & 0x7FFFFFFF
		return float((v ^ (v >> 16)) & 0xFFFF) / 65535.0

	func _init() -> void:
		st.begin(Mesh.PRIMITIVE_TRIANGLES)

	## A quad a b c d (in order around it) facing n: wound clockwise as seen from n, Godot's front face.
	func quad(a: Vector3, b: Vector3, c: Vector3, d: Vector3, n: Vector3, uv: bool = false) -> void:
		var ub: Vector2 = Vector2(1, 0)
		var ud: Vector2 = Vector2(0, 1)
		if (b - a).cross(c - a).dot(n) > 0.0:
			var t: Vector3 = b
			b = d
			d = t
			ub = Vector2(0, 1)
			ud = Vector2(1, 0)
		var pts: Array[Vector3] = [a, b, c, a, c, d]
		var uvs: Array[Vector2] = [Vector2(0, 0), ub, Vector2(1, 1), Vector2(0, 0), Vector2(1, 1), ud]
		for i: int in range(6):
			st.set_normal(n)
			if uv:
				st.set_uv(uvs[i])
			st.add_vertex(pts[i])

	## An axis-aligned box from lo to hi; skip_back leaves out the face against the wall (z = lo.z).
	func box(lo: Vector3, hi: Vector3, skip_back: bool = true) -> void:
		var x0: float = lo.x
		var y0: float = lo.y
		var z0: float = lo.z
		var x1: float = hi.x
		var y1: float = hi.y
		var z1: float = hi.z
		quad(Vector3(x0, y0, z1), Vector3(x1, y0, z1), Vector3(x1, y1, z1), Vector3(x0, y1, z1), Vector3(0, 0, 1))
		quad(Vector3(x0, y1, z0), Vector3(x1, y1, z0), Vector3(x1, y1, z1), Vector3(x0, y1, z1), Vector3(0, 1, 0))
		quad(Vector3(x0, y0, z0), Vector3(x1, y0, z0), Vector3(x1, y0, z1), Vector3(x0, y0, z1), Vector3(0, -1, 0))
		quad(Vector3(x1, y0, z0), Vector3(x1, y1, z0), Vector3(x1, y1, z1), Vector3(x1, y0, z1), Vector3(1, 0, 0))
		quad(Vector3(x0, y0, z0), Vector3(x0, y1, z0), Vector3(x0, y1, z1), Vector3(x0, y0, z1), Vector3(-1, 0, 0))
		if not skip_back:
			quad(Vector3(x0, y0, z0), Vector3(x1, y0, z0), Vector3(x1, y1, z0), Vector3(x0, y1, z0), Vector3(0, 0, -1))

	## A tapering prism around the y axis at (cx, cz), from radius r0 at y0 to r1 at y1, with `sides` sides;
	## jitter (0..1) roughens each corner's radius from seed, for rock.
	func prism(cx: float, cz: float, y0: float, y1: float, r0: float, r1: float, sides: int, jitter: float = 0.0, shape: int = 0,
			cap: bool = true) -> void:
		var lo: Array[Vector3] = []
		var hi: Array[Vector3] = []
		for i: int in range(sides):
			var ang: float = TAU * float(i) / float(sides)
			var j: float = 1.0 - jitter * h(i, shape, 7)
			var j2: float = 1.0 - jitter * h(i, shape, 13)
			lo.append(Vector3(cx + cos(ang) * r0 * j, y0, cz + sin(ang) * r0 * j))
			hi.append(Vector3(cx + cos(ang) * r1 * j2, y1, cz + sin(ang) * r1 * j2))
		for i: int in range(sides):
			var k: int = (i + 1) % sides
			var n: Vector3 = (lo[k] - lo[i]).cross(hi[i] - lo[i]).normalized()
			var mid: Vector3 = (lo[i] + lo[k] + hi[i] + hi[k]) * 0.25
			if n.dot(Vector3(mid.x - cx, 0.0, mid.z - cz)) < 0.0:
				n = -n
			quad(lo[i], lo[k], hi[k], hi[i], n)
		if cap:
			var top: Vector3 = Vector3(cx, y1, cz)
			var up: Vector3 = Vector3.UP if y1 >= y0 else Vector3.DOWN
			for i: int in range(sides):
				_fan(top, hi[i], hi[(i + 1) % sides], up)

	func _fan(a: Vector3, b: Vector3, c: Vector3, n: Vector3) -> void:
		if (b - a).cross(c - a).dot(n) > 0.0:
			var t: Vector3 = b
			b = c
			c = t
		for v: Vector3 in [a, b, c]:
			st.set_normal(n)
			st.add_vertex(v)

	func done() -> ArrayMesh:
		return st.commit()


static func _plinth_mesh(cell: float) -> Mesh:
	var b: Builder = Builder.new()
	b.box(Vector3(-cell * 0.5, 0.0, 0.0), Vector3(cell * 0.5, 0.32, 0.16))
	b.box(Vector3(-cell * 0.5, 0.32, 0.0), Vector3(cell * 0.5, 0.42, 0.08))
	return b.done()


static func _cornice_mesh(cell: float) -> Mesh:
	var b: Builder = Builder.new()
	b.box(Vector3(-cell * 0.5, 5.45, 0.0), Vector3(cell * 0.5, 5.62, 0.12))
	b.box(Vector3(-cell * 0.5, 5.62, 0.0), Vector3(cell * 0.5, 6.0, 0.3))
	return b.done()


static func _pilaster_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.box(Vector3(-0.45, 0.0, 0.0), Vector3(0.45, 0.55, 0.3))  # base
	b.box(Vector3(-0.38, 0.55, 0.0), Vector3(0.38, 0.7, 0.26))
	b.box(Vector3(-0.32, 0.7, 0.0), Vector3(0.32, 4.95, 0.2))  # shaft
	b.box(Vector3(-0.38, 4.95, 0.0), Vector3(0.38, 5.15, 0.27))  # capital
	b.box(Vector3(-0.48, 5.15, 0.0), Vector3(0.48, 5.45, 0.34))
	return b.done()


## An arch through a wall gap `span` wide: jambs, an arched soffit and the wall over it up to the top, `depth`
## thick (local x across the gap). A doorway's arch stands in the corridor's mouth (z from -depth to 0, flush
## with the room's wall): on the room's side nothing below HEAD stands out, since a player rounding the
## doorway's corner may pass within 0.4 m of it diagonally. `rib` makes a thinner transverse arch across a
## straight corridor, centred on z = 0.
static func _arch_mesh(span: float, pointed: bool, depth: float, rib: bool = false) -> Mesh:
	var b: Builder = Builder.new()
	var half: float = span * 0.5
	var jamb: float = REACH - 0.05  # the jamb's plinth and impost stand 0.04 proud of it
	var a: float = half - jamb  # the opening's half width
	var crown: float = 5.35 if not rib else 5.1
	# The impost under the springing stays above head height too.
	var spring: float = clampf(crown - a * (0.75 if pointed else 0.55), HEAD + 0.25, crown - 0.6)
	var top: float = WALL_HEIGHT if not rib else crown + 0.55
	var z0: float = -depth * 0.5 if rib else -depth
	var z1: float = depth * 0.5 if rib else 0.0
	var steps: int = 16
	var curve: Array[Vector2] = []
	for i: int in range(steps + 1):
		var x: float = -a + 2.0 * a * float(i) / float(steps)
		var u: float = absf(x) / a
		var rise: float = (crown - spring) * (sqrt(maxf(0.0, 1.0 - u)) if pointed else sqrt(maxf(0.0, 1.0 - u * u)))
		curve.append(Vector2(x, spring + rise))
	# The jambs, each a full-height block on its side of the gap.
	for sgn: float in [-1.0, 1.0]:
		var x_in: float = sgn * a
		var x_out: float = sgn * half
		b.box(Vector3(minf(x_in, x_out), 0.0, z0), Vector3(maxf(x_in, x_out), top, z1), false)
		# An impost block where the arch springs, and a plinth at the foot.
		b.box(Vector3(minf(x_in, x_out) - 0.04, spring - 0.22, z0 - 0.06), Vector3(maxf(x_in, x_out) + 0.04, spring, z1 + 0.06), false)
		b.box(Vector3(minf(x_in, x_out) - 0.03, 0.0, z0 - 0.05), Vector3(maxf(x_in, x_out) + 0.03, 0.4, z1 + (0.05 if rib else 0.0)), false)
	# Over the opening: the faces between the curve and the top, and the soffit under the curve.
	for i: int in range(steps):
		var p0: Vector2 = curve[i]
		var p1: Vector2 = curve[i + 1]
		for side: float in [-1.0, 1.0]:
			var zf: float = z0 if side < 0.0 else z1
			b.quad(Vector3(p0.x, p0.y, zf), Vector3(p1.x, p1.y, zf), Vector3(p1.x, top, zf), Vector3(p0.x, top, zf), Vector3(0, 0, side))
		var tangent: Vector2 = (p1 - p0).normalized()
		var down: Vector3 = Vector3(tangent.y, -tangent.x, 0.0)
		if down.y > 0.0:
			down = -down
		b.quad(Vector3(p0.x, p0.y, z0), Vector3(p1.x, p1.y, z0), Vector3(p1.x, p1.y, z1), Vector3(p0.x, p0.y, z1), down)
		b.quad(Vector3(p0.x, top, z0), Vector3(p1.x, top, z0), Vector3(p1.x, top, z1), Vector3(p0.x, top, z1), Vector3.UP)
		# The archivolt: a band of voussoirs standing proud of each face along the curve.
		var band: float = 0.42
		for side: float in [-1.0, 1.0]:
			var zf: float = z0 if side < 0.0 else z1
			var out: float = side * 0.07
			var q0: Vector3 = Vector3(p0.x, p0.y, zf + out)
			var q1: Vector3 = Vector3(p1.x, p1.y, zf + out)
			var o0: Vector3 = Vector3(p0.x, p0.y + band, zf + out)
			var o1: Vector3 = Vector3(p1.x, p1.y + band, zf + out)
			b.quad(q0, q1, o1, o0, Vector3(0, 0, side))
			b.quad(Vector3(p0.x, p0.y + band, zf), Vector3(p1.x, p1.y + band, zf), o1, o0, Vector3.UP)
			# The band's underside, along the soffit's edge.
			b.quad(Vector3(p0.x, p0.y, zf), Vector3(p1.x, p1.y, zf), q1, q0, down)
	# The keystone.
	b.box(Vector3(-0.22, crown - 0.08, z0 - 0.12), Vector3(0.22, crown + 0.62, z1 + 0.12), false)
	return b.done()


static func _post_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.box(Vector3(-0.17, 0.0, 0.0), Vector3(0.17, 4.6, 0.3))
	b.box(Vector3(-0.3, 4.4, 0.0), Vector3(0.3, 4.62, 0.32))  # the cap the plate rests on
	return b.done()


static func _plate_mesh(cell: float) -> Mesh:
	var b: Builder = Builder.new()
	b.box(Vector3(-cell * 0.5, 4.62, 0.0), Vector3(cell * 0.5, 4.95, 0.26))
	return b.done()


## A mine's timber set across a gap: two posts against its sides, a cap beam over them and knee braces.
static func _frame_mesh(span: float) -> Mesh:
	var b: Builder = Builder.new()
	var half: float = span * 0.5
	var post: float = 0.32
	var top: float = 4.4
	for sgn: float in [-1.0, 1.0]:
		var xo: float = sgn * half
		var xi: float = sgn * (half - post)
		b.box(Vector3(minf(xo, xi), 0.0, -0.17), Vector3(maxf(xo, xi), top, 0.17), false)
		# A brace from the post up to the beam, out over the walkway above head height.
		var x0: float = xi
		var x1: float = sgn * (half - post - 0.9)
		var y0: float = top - 0.95
		var y1: float = top
		var n: Vector3 = Vector3(-sgn, -1.0, 0.0).normalized()
		for zf: float in [-0.1, 0.1]:
			b.quad(Vector3(x0, y0, zf), Vector3(x0, y0 + 0.22, zf), Vector3(x1 + sgn * 0.22, y1, zf), Vector3(x1, y1, zf), Vector3(0, 0, signf(zf)))
		b.quad(Vector3(x0, y0, -0.1), Vector3(x1, y1, -0.1), Vector3(x1, y1, 0.1), Vector3(x0, y0, 0.1), n)
	b.box(Vector3(-half, top, -0.22), Vector3(half, top + 0.5, 0.22), false)
	return b.done()


## A rough rock column against the wall, one of four shapes.
static func _buttress_mesh(v: int) -> Mesh:
	var b: Builder = Builder.new()
	var hgt: float = 4.2 + 0.6 * float(v)
	b.prism(0.0, 0.0, 0.0, hgt * 0.55, REACH * 1.0, REACH * 0.8, 7, 0.3, v * 5 + 1, false)
	b.prism(0.0, 0.0, hgt * 0.55, hgt, REACH * 0.8, 0.08, 7, 0.35, v * 5 + 2)
	return b.done()


## A rough rock lintel over a cave mouth with a fringe of short stalactites, and a boulder each side against
## the passage's walls (on the corridor's side of the room's wall line, z < 0).
static func _lintel_mesh(span: float) -> Mesh:
	var b: Builder = Builder.new()
	var half: float = span * 0.5
	b.box(Vector3(-half, 4.9, -0.3), Vector3(half, WALL_HEIGHT, 0.3), false)
	var count: int = int(span / 0.9)
	for i: int in range(count):
		var x: float = -half + (float(i) + 0.5) * span / float(count)
		var drop: float = 0.5 + 0.7 * Builder.h(i, int(span), 3)
		b.prism(x, 0.0, 4.9, 4.9 - drop, 0.22, 0.02, 5, 0.3, i)
	for sgn: float in [-1.0, 1.0]:
		b.prism(sgn * half, -REACH, 0.0, 1.4, REACH, 0.15, 6, 0.3, int(sgn) + 9)  # in the corridor's mouth
	return b.done()


static func _rubble_mesh(v: int) -> Mesh:
	var b: Builder = Builder.new()
	for i: int in range(3 + v):
		var x: float = (Builder.h(i, v, 1) - 0.5) * 1.6
		var z: float = 0.05 + 0.12 * Builder.h(i, v, 2)
		var r: float = 0.06 + 0.1 * Builder.h(i, v, 3)
		b.prism(x, z, 0.0, r * 1.2, r, r * 0.5, 5, 0.35, i + v * 7)
	return b.done()


static func _sconce_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.box(Vector3(-0.09, 2.75, 0.0), Vector3(0.09, 3.15, 0.04))  # the plate on the wall
	b.box(Vector3(-0.03, 2.9, 0.04), Vector3(0.03, 2.96, 0.28))  # the arm
	b.box(Vector3(-0.1, 2.96, 0.2), Vector3(0.1, 3.12, 0.4))  # the cup
	return b.done()


static func _lantern_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.box(Vector3(-0.03, 3.2, 0.0), Vector3(0.03, 3.26, 0.34))  # the hook
	b.box(Vector3(-0.12, 2.78, 0.2), Vector3(0.12, 2.82, 0.44))  # the base
	b.box(Vector3(-0.13, 3.1, 0.19), Vector3(0.13, 3.16, 0.45))  # the hood
	for sx: float in [-0.11, 0.09]:
		for sz: float in [0.21, 0.41]:
			b.box(Vector3(sx, 2.82, sz), Vector3(sx + 0.02, 3.1, sz + 0.02), false)
	return b.done()


static func _crystal_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.prism(0.0, 0.0, 0.0, 0.5, 0.14, 0.0, 6)
	b.prism(0.0, 0.0, 0.0, -0.26, 0.14, 0.0, 6)
	b.prism(0.12, 0.04, -0.05, 0.28, 0.07, 0.0, 5)
	return b.done()


static func _fungus_mesh() -> Mesh:
	var b: Builder = Builder.new()
	for i: int in range(5):
		var x: float = -0.5 + 0.25 * float(i) + 0.06 * Builder.h(i, 1, 1)
		var hgt: float = 0.14 + 0.22 * Builder.h(i, 1, 2)
		var r: float = 0.1 + 0.08 * Builder.h(i, 1, 3)
		var z: float = 0.08 + 0.06 * Builder.h(i, 1, 4)
		b.prism(x, z, 0.0, hgt, 0.04, 0.035, 5, 0.0, 0, false)
		b.prism(x, z, hgt - 0.02, hgt + r * 0.35, r, r * 0.75, 8, 0.0, 0, false)
		b.prism(x, z, hgt + r * 0.35, hgt + r * 0.6, r * 0.75, 0.0, 8)
	return b.done()


## Two crossed quads (uv 0..1) for the flame shader, `scale` times a torch's flame.
static func _flame_mesh(scale: float = 1.0) -> Mesh:
	var b: Builder = Builder.new()
	var w: float = 0.2 * scale
	var hgt: float = 0.6 * scale
	b.quad(Vector3(-w, 0, 0), Vector3(w, 0, 0), Vector3(w, hgt, 0), Vector3(-w, hgt, 0), Vector3(0, 0, 1), true)
	b.quad(Vector3(0, 0, -w), Vector3(0, 0, w), Vector3(0, hgt, w), Vector3(0, hgt, -w), Vector3(1, 0, 0), true)
	return b.done()


static func _glow_wall_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.quad(Vector3(-1.6, -1.6, 0), Vector3(1.6, -1.6, 0), Vector3(1.6, 1.6, 0), Vector3(-1.6, 1.6, 0), Vector3(0, 0, 1), true)
	return b.done()


static func _glow_floor_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.quad(Vector3(-2.2, 0, -1.4), Vector3(2.2, 0, -1.4), Vector3(2.2, 0, 1.4), Vector3(-2.2, 0, 1.4), Vector3.UP, true)
	return b.done()


static func _seal_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.quad(Vector3(-1, 0, -1), Vector3(1, 0, -1), Vector3(1, 0, 1), Vector3(-1, 0, 1), Vector3.UP, true)
	return b.done()
