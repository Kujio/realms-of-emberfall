## Phase 29: dungeon architecture. Arches over the doorways, pilasters, a moulding at the foot of the walls
## and a cornice along their tops, ribs or timber frames across the corridors, rock buttresses and rubble in
## caves, wall lights with a glow on the stone, and a seal on the boss room's floor. Everything is built here
## from the seeded layout (DungeonGen, the same grid the server collides against) and the biome's
## 'architecture' block in content/environments.json, so a new dungeon needs no art.
##
## Walk-through by design: no piece stands more than REACH out from a wall face below head height, and the
## player keeps BODY_RADIUS (0.4 m) from every wall, so nothing new blocks a path or needs server collision.
## Each kind of piece is one MultiMesh per layout sector (Phase 32: one across the dungeon took whichever 8
## lights reached it anywhere, as the floors and walls did before Phase 31).
##
## Phase 32: a ceiling over every room and corridor at the walls' tops (zone_builder.gd draws the slab), and
## what hangs from it by style: stone ribs across the rooms, timber beams, or stalactites.
##
## Phase 71: where the biome names a kit (DungeonKit) its modelled pieces stand in place of the generated ones, and it adds
## door leaves folded back at the corridors' mouths, carvings on the rooms' walls, corbels and bosses under the ribs,
## statues of its own and the stair that leads out. The layout, the clearances and the names of the pieces are the same.
extends RefCounted

const DungeonKit := preload("res://scripts/world/dungeon_kit.gd")

const DungeonGen := preload("res://scripts/world/dungeon_gen.gd")
const ZoneData := preload("res://scripts/world/zone_data.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const FLAME_SHADER: Shader = preload("res://shaders/dungeon_flame.gdshader")
const GLOW_SHADER: Shader = preload("res://shaders/dungeon_glow.gdshader")
const DARK_LIGHT: float = 0.35  # of its light a fixture keeps in a dark delve (as the real lights there do)
const DARK_HAZE: float = 0.044  # ... and how thick the murk is before it, per metre (as the fog there)
const SEAL_SHADER: Shader = preload("res://shaders/dungeon_seal.gdshader")
const METAL_SHADER: Shader = preload("res://shaders/dungeon_metal.gdshader")
## Phase 31: the real lights on the boss room's columns, which reach the dais in its middle.
const COLUMN_LIGHT_ENERGY: float = 1.8
## Short enough to stay inside the boss room's sector, so its neighbours' floors and walls never pay for them.
const COLUMN_LIGHT_RANGE: float = 12.0
## And one over the dais, reaching just past its edge (Phase 32: under the ribs and beams, below the ceiling).
const DAIS_LIGHT_HEIGHT: float = 5.4
const DAIS_LIGHT_ENERGY: float = 1.4
const PropVariants := preload("res://scripts/world/prop_variants.gd")
const ENV_DIR: String = "res://assets/env"
## Phase 30: how high each style's alcove pedestal stands (a statue model goes on top).
const PEDESTAL_TOP: Dictionary = {"masonry": 1.05, "timber": 0.9, "rock": 0.85}

const WALL_HEIGHT: float = 6.0
## Phase 32: the ceiling's underside, at the walls' tops.
const CEILING: float = WALL_HEIGHT
## How far stone ribs and timber beams hang below it.
const CEILING_TRIM: float = 0.45
## The longest a stalactite hangs (its tip stays well above HEAD).
const STALACTITE_MAX: float = 2.1
const CEILINGS: Array[String] = ["ribs", "beams", "rock", "flat", "none"]
const CEILING_TRIM_SHADER: Shader = preload("res://shaders/dungeon_ceiling_trim.gdshader")
const KIT_SHADER: Shader = preload("res://shaders/dungeon_kit.gdshader")
const KIT_HUNG_SHADER: Shader = preload("res://shaders/dungeon_kit_hung.gdshader")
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
## Phase 30: each statue model's reach from its axis at scale 1, measured once per model.
static var _extents: Dictionary = {}
## Phase 31: each low column fixture's fitted scale, by mesh, face and limit.
static var _fixture_scales: Dictionary = {}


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
	if not STYLES.has(style) or d == null or d.rooms.is_empty():
		return null
	# Phase 30: columns, statues and a dais block or lift, so they are drawn even where the biome asks for no
	# dressing (in plain masonry).
	var furnished: bool = not d.pillars.is_empty() or d.has_dais
	var hung: bool = ["ribs", "beams", "rock"].has(ceiling_kind(a))
	if style == "none" and not furnished and not hung:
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
	if style != "none":
		_lights(groups, d, p, a, mats)
		_leaves(groups, d, p, a, mats)
		_panels(groups, d, p, a, mats)
	_furnish(holder, groups, d, a, mats, "masonry" if style == "none" else style, style != "none")
	_seal(groups, d, a)
	_ceiling(groups, d, p, a, mats)
	_under_ceiling(groups, d, p, a, mats)
	_way_out(groups, z, d, a, mats)
	for key: String in groups.keys():
		var g: Dictionary = groups[key]
		_emit(holder, key, g["mesh"] as Mesh, g["mat"] as Material, g["at"] as Array[Transform3D], bool(g["shade"]), d)
	return holder


## Phase 32: the biome's ceiling ('ceiling' in its architecture block), by default its style's: stone ribs for
## masonry, timber beams for timber, stalactites for rock, a plain slab with no style. "none" leaves the
## rooms open to the dark above.
static func ceiling_kind(a: Dictionary) -> String:
	var k: String = str(a.get("ceiling", ""))
	if CEILINGS.has(k):
		return k
	match str(a.get("style", "masonry")):
		"timber":
			return "beams"
		"rock":
			return "rock"
		"none":
			return "flat"
	return "ribs"


## Phase 32: the lowest point of what spans a room overhead, which the follow camera keeps below: the ribs'
## or beams' undersides, else the slab's; INF with no ceiling. (Stalactites hang only here and there, and
## fade like the columns when one stands between the camera and the player.)
static func ceiling_low(a: Dictionary) -> float:
	match ceiling_kind(a):
		"none":
			return INF
		"ribs", "beams":
			return CEILING - CEILING_TRIM
	return CEILING


static func _materials(z: ZoneData, a: Dictionary, wall_mat: Material) -> Dictionary:
	var wall_c: Color = z.color("wall", Color(0.35, 0.31, 0.29))
	var trim_tint: Color = _color(a.get("trim_tint"), wall_c.lightened(0.18))
	var light: Color = _color(a.get("light"), Color(1.0, 0.62, 0.3))
	# Phase 31: metal and glowing pieces fade with the stone they hang on (shaders/dungeon_metal.gdshader).
	var metal: ShaderMaterial = ShaderMaterial.new()
	metal.shader = METAL_SHADER
	var flame: ShaderMaterial = ShaderMaterial.new()
	flame.shader = FLAME_SHADER
	flame.set_shader_parameter("color", light)
	# Phase 68: where the lights have gone out (ZoneBuilder._darken) these burn low, and the murk swallows them: neither
	# shader knows of fog.
	var dark: bool = z.doc.get("dark", false) == true
	var low: float = DARK_LIGHT if dark else 1.0
	flame.set_shader_parameter("strength", low)
	flame.set_shader_parameter("haze", DARK_HAZE if dark else 0.0)
	var glow: ShaderMaterial = ShaderMaterial.new()
	glow.shader = GLOW_SHADER
	glow.set_shader_parameter("color", light)
	glow.set_shader_parameter("strength", clampf(float(a.get("glow", 0.35)), 0.0, 1.0) * low)
	glow.set_shader_parameter("haze", DARK_HAZE if dark else 0.0)
	var gem: ShaderMaterial = ShaderMaterial.new()
	gem.shader = METAL_SHADER
	gem.set_shader_parameter("albedo", light.darkened(0.3))
	gem.set_shader_parameter("metallic", 0.0)
	gem.set_shader_parameter("roughness", 0.2)
	gem.set_shader_parameter("emission", light)
	gem.set_shader_parameter("emission_energy", 1.6 * low)
	# Phase 30: the dais in a lighter stone than the floor around it (the dungeon's flat light shades its slope
	# no differently from its top): the trim's in built styles, the walls' own rock in rock ones.
	var rock: bool = str(a.get("style", "masonry")) == "rock"
	var dais_tex: String = str(Surfaces.block(z, "dungeon").get("wall", "cave_rock")) if rock else str(a.get("trim", "blocks"))
	var dais_tint: Color = (wall_c if rock else trim_tint).lightened(0.2)
	# Phase 71: a kit's pieces: masonry in the trim's tint, timber and rock in the walls'; what they have of their own colour is
	# painted on them. Their blocks are modelled, so the stone on them is a plain one.
	var masonry: bool = str(a.get("style", "masonry")) in ["masonry", "none"]
	var kit: ShaderMaterial = Surfaces.architecture_material(z, "cave_rock", trim_tint.lightened(0.2) if masonry else wall_c.lightened(0.2), 2.2)
	kit.shader = KIT_SHADER
	var kit_hung: ShaderMaterial = _hung(kit)
	kit_hung.shader = KIT_HUNG_SHADER
	return {
		"kit": kit, "kit_hung": kit_hung,
		"wall": wall_mat,
		"dais": Surfaces.architecture_material(z, dais_tex, dais_tint, 2.5),
		"trim": Surfaces.architecture_material(z, str(a.get("trim", "blocks")), trim_tint, float(a.get("trim_scale", 3.0))),
		"timber": Surfaces.architecture_material(z, "timber", _color(a.get("timber_tint"), Color(0.42, 0.29, 0.18)), 2.0),
		"metal": metal, "flame": flame, "glow": glow, "gem": gem, "light": light,
		# Phase 32: what hangs from the ceiling vanishes with it while the camera is above.
		"ceiling_trim": _hung(Surfaces.architecture_material(z, str(a.get("trim", "blocks")), trim_tint.darkened(0.1),
			float(a.get("trim_scale", 3.0)))),
		"ceiling_timber": _hung(Surfaces.architecture_material(z, "timber", _color(a.get("timber_tint"), Color(0.42, 0.29, 0.18)), 2.0)),
		"ceiling_rock": _hung(wall_mat),
	}


## Phase 32: a copy of a dungeon material for a piece hanging from the ceiling (shaders/dungeon_ceiling_trim).
static func _hung(m: Material) -> ShaderMaterial:
	var sm: ShaderMaterial = m as ShaderMaterial
	var out: ShaderMaterial = sm.duplicate() as ShaderMaterial if sm != null else ShaderMaterial.new()
	out.shader = CEILING_TRIM_SHADER
	out.set_shader_parameter("ceiling_cut", CEILING)
	return out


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


## Phase 71: adds a piece from the biome's kit, or where it has none the generated one.
static func _put(groups: Dictionary, a: Dictionary, mats: Dictionary, cell: float, key: String, piece: String, fallback: String, make: Callable,
		mat: Material, xf: Transform3D) -> void:
	var m: Mesh = DungeonKit.piece(a, cell, piece)
	if m != null:
		_add(groups, key, m, mats["kit"] as Material, xf)
	else:
		_add(groups, key, _mesh(fallback, make), mat, xf)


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
static func across(d: DungeonGen, door: Dictionary) -> Transform3D:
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
			_put(groups, a, mats, d.cell, "Plinth%d" % (f.z % 2), "plinth", "plinth_%s" % d.cell, func() -> Mesh: return _plinth_mesh(d.cell), trim,
				_on_face(d, f.x, f.y, f.z).translated_local(Vector3(0, lift, 0)))
		if _h(f.x, f.y, f.z + 23) >= ruined * 1.5:
			var hall: bool = (p["room_of"] as PackedInt32Array)[f.y * d.w + f.x] < 0 and DungeonKit.piece(a, d.cell, "cornice_hall") != null
			_put(groups, a, mats, d.cell, ("CorniceHall%d" if hall else "Cornice%d") % (f.z % 2), "cornice_hall" if hall else "cornice", "cornice_%s" % d.cell, func() -> Mesh: return _cornice_mesh(d.cell), trim,
				_on_face(d, f.x, f.y, f.z).translated_local(Vector3(0, lift, 0)))
	var every: int = clampi(int(a.get("pilaster_every", 2)), 0, 8)
	for f: Vector3i in _pilaster_spots(d, p, every):
		if _h(f.x, f.y, f.z + 37) >= ruined:
			_put(groups, a, mats, d.cell, "Pilasters", "pilaster", "pilaster", func() -> Mesh: return _pilaster_mesh(), trim, _on_face(d, f.x, f.y, f.z, d.cell * 0.5))
	for door: Dictionary in p["doors"] as Array[Dictionary]:
		var cells: int = int(door["cells"])
		_put(groups, a, mats, d.cell, "Arch%s%d" % ["P" if pointed else "R", cells], "arch%d" % cells, "arch_%s_%d_%s" % [pointed, cells, d.cell],
			func() -> Mesh: return _arch_mesh(float(cells) * d.cell, pointed, 0.56), trim, across(d, door))
	var ribs: int = clampi(int(a.get("rib_every", 3)), 0, 16)
	for c: Dictionary in p["crossings"] as Array[Dictionary]:
		if _every(c, ribs):
			var cells: int = int(c["cells"])
			_put(groups, a, mats, d.cell, "Rib%s%d" % ["P" if pointed else "R", cells], "rib%d" % cells, "rib_%s_%d_%s" % [pointed, cells, d.cell],
				func() -> Mesh: return _arch_mesh(float(cells) * d.cell, pointed, 0.5, true), trim, _crossing(d, c))
	_rubble(groups, d, p, a, mats)


static func _timber(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var wood: Material = mats["timber"]
	for door: Dictionary in p["doors"] as Array[Dictionary]:
		var cells: int = int(door["cells"])
		_put(groups, a, mats, d.cell, "Frame%d" % cells, "arch%d" % cells, "frame_%d_%s" % [cells, d.cell], func() -> Mesh: return _frame_mesh(float(cells) * d.cell),
			wood, across(d, door).translated_local(Vector3(0, 0, -0.23)))
	var every: int = clampi(int(a.get("rib_every", 3)), 0, 16)
	for c: Dictionary in p["crossings"] as Array[Dictionary]:
		if _every(c, every):
			var cells: int = int(c["cells"])
			_put(groups, a, mats, d.cell, "Frame%d" % cells, "arch%d" % cells, "frame_%d_%s" % [cells, d.cell], func() -> Mesh: return _frame_mesh(float(cells) * d.cell),
				wood, _crossing(d, c))
	# Props along the room walls, with a beam (a wall plate) along their tops.
	for f: Vector3i in _pilaster_spots(d, p, clampi(int(a.get("pilaster_every", 2)), 0, 8)):
		_put(groups, a, mats, d.cell, "Posts", "post", "post", func() -> Mesh: return _post_mesh(), wood, _on_face(d, f.x, f.y, f.z, d.cell * 0.5))
	var room_of: PackedInt32Array = p["room_of"]
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		if room_of[f.y * d.w + f.x] >= 0:
			_put(groups, a, mats, d.cell, "Plate%d" % (f.z % 2), "plate", "plate_%s" % d.cell, func() -> Mesh: return _plate_mesh(d.cell), wood,
				_on_face(d, f.x, f.y, f.z).translated_local(Vector3(0, 0.01 * float(f.z % 2), 0)))
	_rubble(groups, d, p, a, mats)


static func _rock(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var rock: Material = mats["wall"]
	var every: int = clampi(int(a.get("pilaster_every", 2)), 0, 8)
	for f: Vector3i in _pilaster_spots(d, p, every):
		var v: int = int(_h(f.x, f.y, f.z + 41) * 4.0)
		if _h(f.x, f.y, f.z + 43) < 0.7:
			_put(groups, a, mats, d.cell, "Buttress%d" % v, "buttress%d" % v, "buttress_%d" % v, func() -> Mesh: return _buttress_mesh(v), rock,
				_on_face(d, f.x, f.y, f.z, d.cell * 0.5))
	for door: Dictionary in p["doors"] as Array[Dictionary]:
		var cells: int = int(door["cells"])
		_put(groups, a, mats, d.cell, "Lintel%d" % cells, "arch%d" % cells, "lintel_%d_%s" % [cells, d.cell], func() -> Mesh: return _lintel_mesh(float(cells) * d.cell),
			rock, across(d, door))
	_rubble(groups, d, p, a, mats)


## Fallen stone along the foot of the walls: a share of the faces ('rubble', 0..1) get a few chunks.
static func _rubble(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var share: float = clampf(float(a.get("rubble", 0.25)), 0.0, 1.0)
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		if _h(f.x, f.y, f.z + 53) < share:
			var v: int = int(_h(f.x, f.y, f.z + 59) * 3.0)
			var along: float = (_h(f.x, f.y, f.z + 61) - 0.5) * d.cell * 0.6
			_put(groups, a, mats, d.cell, "Rubble%d" % v, "rubble%d" % v, "rubble_%d" % v, func() -> Mesh: return _rubble_mesh(v), mats["wall"] as Material,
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
	var behind: Dictionary = leaf_faces(d, p, a)  # Phase 71: no light behind an open door
	behind.merge(hung_faces(d))
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		var in_room: bool = room_of[f.y * d.w + f.x] >= 0
		if not _lit_face(f, in_room, every) or behind.has(f):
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


static func _lit_face(f: Vector3i, in_room: bool, every: int) -> bool:
	var t: int = f.x if f.z % 2 == 0 else f.y
	return t % every == every / 2 if in_room else t % (every + 1) == 0 and f.z < 2


# --- Phase 71: what only a kit has --------------------------------------------------------------------

const STATUE_PIECES: Array[String] = ["statue_a", "statue_b"]
## How far into the corridor a door leaf's hinge is: just behind the arch.
const HINGE: float = 0.62


## Where door leaves stand open: {wall face of the corridor's first cell: the side of the room it leads out of}. Two at
## each doorway of a corridor (not at an alcove), against the walls the doorway has on both hands; where two doorways share
## that cell, the first has it. In a ruin some are gone. Empty for a kit without doors.
static func leaf_faces(d: DungeonGen, p: Dictionary, a: Dictionary) -> Dictionary:
	var out: Dictionary = {}
	if DungeonKit.piece(a, d.cell, "leaf_l") == null or DungeonKit.piece(a, d.cell, "leaf_r") == null:
		return out
	var ruined: float = clampf(float(a.get("ruined", 0.0)), 0.0, 0.9)
	for door: Dictionary in p["doors"] as Array[Dictionary]:
		if int(door["cells"]) < 2:
			continue
		for f: Vector3i in _beside(d, door):
			if not out.has(f) and _h(f.x, f.y, f.z + 83) >= ruined:
				out[f] = int(door["side"])
	return out


## The two wall faces of a corridor's first cells on either hand of a doorway: where its leaves fold back.
static func _beside(d: DungeonGen, door: Dictionary) -> Array[Vector3i]:
	var out: Array[Vector3i] = []
	var s: int = int(door["side"])
	var r: Dictionary = d.rooms[int(door["room"])]
	var line: int = [int(r["z"]) - 1, int(r["x"]) + int(r["w"]), int(r["z"]) + int(r["h"]), int(r["x"]) - 1][s]
	for high: bool in [false, true]:
		var t: int = int(door["start"]) + (int(door["cells"]) - 1 if high else 0)
		out.append(Vector3i(t, line, 1 if high else 3) if s % 2 == 0 else Vector3i(line, t, 2 if high else 0))
	return out


## Phase 76: the faces the doors that shut fold back on (delve_doors.gd draws those): no other leaf, and no light, belongs there.
static func hung_faces(d: DungeonGen) -> Dictionary:
	var out: Dictionary = {}
	if d.hung:
		for door: Dictionary in d.doors():
			for f: Vector3i in _beside(d, door):
				out[f] = int(door["side"])
	return out


static func _leaves(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var faces: Dictionary = leaf_faces(d, p, a)
	var hung: Dictionary = hung_faces(d)
	for f: Vector3i in faces.keys():
		if hung.has(f):
			continue
		var s: int = int(faces[f])
		var away: Vector3 = Vector3(DX[s], 0.0, DZ[s])  # out of the room, along the corridor
		var xf: Transform3D = _on_face(d, f.x, f.y, f.z)
		var left: bool = xf.basis.x.dot(away) > 0.0
		xf.origin += away * (HINGE - d.cell * 0.5)
		_add(groups, "LeafL" if left else "LeafR", DungeonKit.piece(a, d.cell, "leaf_l" if left else "leaf_r"), mats["kit"] as Material, xf)


## The kit's carving on a share of the rooms' walls ('panels', 0..1), between the pilasters and never under a light.
static func panel_faces(d: DungeonGen, p: Dictionary, a: Dictionary) -> Array[Vector3i]:
	var out: Array[Vector3i] = []
	var share: float = clampf(float(a.get("panels", 0.0)), 0.0, 1.0)
	if share <= 0.0 or DungeonKit.piece(a, d.cell, "panel") == null:
		return out
	var every: int = clampi(int(a.get("light_every", 3)), 1, 16)
	var room_of: PackedInt32Array = p["room_of"]
	for f: Vector3i in p["faces"] as Array[Vector3i]:
		if room_of[f.y * d.w + f.x] >= 0 and not _lit_face(f, true, every) and _h(f.x, f.y, f.z + 91) < share:
			out.append(f)
	return out


static func _panels(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	for f: Vector3i in panel_faces(d, p, a):
		_add(groups, "Panels", DungeonKit.piece(a, d.cell, "panel"), mats["kit"] as Material, _on_face(d, f.x, f.y, f.z))


## A carved stone in the middle of each ceiling rib, and a corbel (a strut, in a mine) under both its ends, wherever there
## is a wall there and no pilaster already carries it.
static func _under_ceiling(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var boss: Mesh = DungeonKit.piece(a, d.cell, "boss")
	var corbel: Mesh = DungeonKit.piece(a, d.cell, "corbel")
	if boss == null and corbel == null:
		return
	var carried: Dictionary = {}
	if str(a.get("style", "masonry")) == "masonry":
		var ruined: float = clampf(float(a.get("ruined", 0.0)), 0.0, 0.9)
		for f: Vector3i in _pilaster_spots(d, p, clampi(int(a.get("pilaster_every", 2)), 0, 8)):
			if _h(f.x, f.y, f.z + 37) >= ruined:
				carried[f] = true
	for rib: Dictionary in rib_lines(d, a):
		var at: Transform3D = rib["at"]
		if boss != null:
			_add(groups, "Bosses", boss, mats["kit_hung"] as Material, Transform3D(Basis(), at.origin))
		if corbel == null:
			continue
		var r: Dictionary = d.rooms[int(rib["room"])]
		var k: int = int(rib["k"])
		for far: bool in [false, true]:
			# The face before the line the rib runs on, as the pilasters count theirs.
			var f: Vector3i
			if bool(rib["long_x"]):
				f = Vector3i(int(r["x"]) + k - 1, int(r["z"]) + (int(r["h"]) - 1 if far else 0), 2 if far else 0)
			else:
				f = Vector3i(int(r["x"]) + (int(r["w"]) - 1 if far else 0), int(r["z"]) + k - 1, 1 if far else 3)
			var next: Vector2i = Vector2i(f.x + (1 if f.z % 2 == 0 else 0), f.y + (0 if f.z % 2 == 0 else 1))
			if carried.has(f) or _open(d, f.x + DX[f.z], f.y + DZ[f.z]) or _open(d, next.x + DX[f.z], next.y + DZ[f.z]):
				continue
			_add(groups, "Corbels", corbel, mats["kit_hung"] as Material, _on_face(d, f.x, f.y, f.z, d.cell * 0.5))


## The stair up at each way out, inside the zone line's own box: whoever comes to it has left, so nobody walks through it.
## (stair_at: whether the kit has one that fits the line.)
static func stair_at(d: DungeonGen, a: Dictionary, ld: Dictionary) -> bool:
	var hx: float = float(ld.get("hx", 0.0))
	var hz: float = float(ld.get("hz", 0.0))
	return maxf(hx, hz) >= STAIR_LONG - 0.01 and minf(hx, hz) >= STAIR_WIDE - 0.01 and DungeonKit.piece(a, d.cell, "stairs") != null


static func _way_out(groups: Dictionary, z: ZoneData, d: DungeonGen, a: Dictionary, mats: Dictionary) -> void:
	for l: Variant in z.zone_lines():
		var ld: Dictionary = l as Dictionary
		if not stair_at(d, a, ld):
			continue
		var along_x: bool = float(ld["hx"]) >= float(ld["hz"])
		var at: Vector3 = Vector3(float(ld["x"]), 0.0, float(ld["z"]))
		_add(groups, "Stairs", DungeonKit.piece(a, d.cell, "stairs"), mats["kit"] as Material, Transform3D(Basis(Vector3.UP, 0.0 if along_x else PI * 0.5), at))


## Half the length and half the width of the kits' stairs.
const STAIR_LONG: float = 3.0
const STAIR_WIDE: float = 1.5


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
	var y: float = 0.015
	if d.has_dais:  # Phase 30: inlaid in the dais's top instead
		r = _dais_top(d) - 0.35
		y += d.dais_rise()
	_add(groups, "Seal", _mesh("seal", func() -> Mesh: return _seal_mesh()), m, Transform3D(Basis().scaled(Vector3(r, 1.0, r)), Vector3(c.x, y, c.y)), false)


# --- Phase 32: what hangs from the ceiling ------------------------------------------------------------

## Ribs or beams across each room's shorter span, on the cell lines every `ceiling_every` cells along its
## longer one (ribs every 2 by default, beams every cell), wall face to wall face; or stalactites over a share
## of the open cells ('stalactites', 0.3 by default), rooms and corridors alike. In a ruin some ribs are gone.
static func _ceiling(groups: Dictionary, d: DungeonGen, p: Dictionary, a: Dictionary, mats: Dictionary) -> void:
	var kind: String = ceiling_kind(a)
	if kind == "ribs" or kind == "beams":
		var ribs: bool = kind == "ribs"
		var mat: Material = mats["ceiling_trim" if ribs else "ceiling_timber"] as Material
		for rib: Dictionary in rib_lines(d, a):
			var cells: int = int(rib["cells"])
			var span: float = float(cells) * d.cell
			if ribs:
				_add(groups, "CeilingRibs%d" % cells, _mesh("ceiling_rib_%s" % span, func() -> Mesh: return _ceiling_rib_mesh(span)), mat, rib["at"])
			else:
				_add(groups, "CeilingBeams%d" % cells, _mesh("ceiling_beam_%s" % span, func() -> Mesh: return _ceiling_beam_mesh(span)), mat, rib["at"])
	elif kind == "rock":
		var share: float = clampf(float(a.get("stalactites", 0.3)), 0.0, 1.0)
		for zz: int in range(d.h):
			for xx: int in range(d.w):
				if not _open(d, xx, zz) or _h(xx, zz, 61) >= share:
					continue
				var v: int = int(_h(xx, zz, 63) * 4.0) % 4
				var off: Vector3 = Vector3(_h(xx, zz, 65) - 0.5, 0.0, _h(xx, zz, 67) - 0.5) * d.cell * 0.5
				var at: Vector3 = Vector3(d.origin.x + (float(xx) + 0.5) * d.cell, 0.0, d.origin.y + (float(zz) + 0.5) * d.cell) + off
				_add(groups, "Stalactites%d" % v, _mesh("stalactites_%d" % v, func() -> Mesh: return _stalactites_mesh(v)),
					mats["ceiling_rock"] as Material, Transform3D(Basis(Vector3.UP, _h(xx, zz, 69) * TAU), at))


## Each rib or beam: {room, k (cells along the room's longer side), cells (its length), long_x, at}. Its mesh runs along x, so
## it is turned a quarter across a room that is longer east to west.
static func rib_lines(d: DungeonGen, a: Dictionary) -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	var kind: String = ceiling_kind(a)
	if kind != "ribs" and kind != "beams":
		return out
	var ribs: bool = kind == "ribs"
	var every: int = clampi(int(a.get("ceiling_every", 2 if ribs else 1)), 1, 8)
	var ruined: float = clampf(float(a.get("ruined", 0.0)), 0.0, 0.9) if ribs else 0.0
	for i: int in range(d.rooms.size()):
		var r: Dictionary = d.rooms[i]
		var rw: int = int(r["w"])
		var rh: int = int(r["h"])
		var long_x: bool = rw >= rh
		for k: int in range(every, rw if long_x else rh, every):
			if _h(i, k, 71) < ruined:
				continue
			var at: Vector3 = Vector3(d.origin.x + (float(r["x"]) + (float(k) if long_x else float(rw) * 0.5)) * d.cell, 0.0,
				d.origin.y + (float(r["z"]) + (float(rh) * 0.5 if long_x else float(k))) * d.cell)
			out.append({"room": i, "k": k, "cells": rh if long_x else rw, "long_x": long_x,
				"at": Transform3D(Basis(Vector3.UP, PI * 0.5) if long_x else Basis(), at)})
	return out


# --- Phase 30: columns, alcove statues and the dais -------------------------------------------------

## The furnishing the layout placed (dungeon_gen furnish, the same as the server's): a column for each
## column pillar, a pedestal (and, when the biome names any, a fitted statue model on it) for each alcove,
## and the boss room's dais. Each pillar's mesh stays within its blocking circle plus REACH below HEAD.
static func _furnish(holder: Node3D, groups: Dictionary, d: DungeonGen, a: Dictionary, mats: Dictionary, style: String,
		lit: bool = true) -> void:
	var stone: Material = mats["wall"] as Material if style == "rock" else (mats["timber"] as Material if style == "timber" else mats["trim"] as Material)
	var r: float = d.pillar_radius()
	var raw: Variant = a.get("alcove", [])
	var models: Array = raw if raw is Array else []
	var statues: Node3D = null
	var niche: int = 0
	for pl: Dictionary in d.pillars:
		var pos: Vector3 = Vector3(d.eighth_x(int(pl["u"])), 0.0, d.eighth_z(int(pl["v"])))
		var u: int = int(pl["u"])
		var v: int = int(pl["v"])
		if int(pl["kind"]) == DungeonGen.PILLAR_COLUMN:
			var variant: int = int(_h(u, v, 3) * 4.0) % 4 if style == "rock" else 0
			var turn: float = _h(u, v, 5) * TAU if style == "rock" else 0.0
			_put(groups, a, mats, d.cell, "Column%d" % variant, "column%d" % variant if style == "rock" else "column", "column_%s_%d_%s" % [style, variant, r],
				func() -> Mesh: return _column_mesh(style, r, variant), stone, Transform3D(Basis(Vector3.UP, turn), pos))
			if lit:
				_column_light(holder, groups, d, pl, pos, style, a, mats)
			continue
		var s: int = int(pl["side"])
		var face: Basis = Basis(Vector3.UP, atan2(float(-DX[s]), float(-DZ[s])))  # local +z into the room
		_put(groups, a, mats, d.cell, "Pedestals", "pedestal", "pedestal_%s_%s" % [style, r], func() -> Mesh: return _pedestal_mesh(style, r), stone, Transform3D(face, pos))
		# Phase 71: one of the kit's two statues, in turn along the dungeon's niches.
		var which: String = STATUE_PIECES[niche % STATUE_PIECES.size()]
		var carved: Mesh = DungeonKit.piece(a, d.cell, which)
		niche += 1
		if carved != null:
			_add(groups, which.capitalize().replace(" ", ""), carved, mats["kit"] as Material, Transform3D(face, pos + Vector3(0.0, float(PEDESTAL_TOP[style]), 0.0)))
			continue
		if models.is_empty():
			continue
		var pick: Variant = models[int(_h(u, v, 9) * float(models.size())) % models.size()]
		if not (pick is Dictionary):
			continue
		var spec: Dictionary = pick as Dictionary
		var n: Node3D = _statue(str(spec.get("model", "")), float(spec.get("scale", 1.0)), r + REACH)
		if n == null:
			continue
		if statues == null:
			statues = Node3D.new()
			statues.name = "Statues"
			holder.add_child(statues)
		n.transform = Transform3D(face.scaled(n.scale), pos + Vector3(0.0, float(PEDESTAL_TOP[style]), 0.0))
		statues.add_child(n)
		PropVariants.dress(n, Color.WHITE, 0.0)
	if d.has_dais:
		var c: Vector2 = Vector2(d.eighth_x(int(d.dais_at["u"])), d.eighth_z(int(d.dais_at["v"])))
		var e: float = d.cell * 0.125
		var rad: float = float(int(d.dais_at["radius"])) * e
		var rim: float = float(int(d.dais_at["rim"])) * e
		var dais_mat: Material = mats["timber"] as Material if style == "timber" else mats["dais"] as Material
		_add(groups, "Dais", _mesh("dais_%s_%s_%s" % [rad, rim, d.dais_rise()], func() -> Mesh: return _dais_mesh(rad, rim, d.dais_rise())), dais_mat,
			Transform3D(Basis(), Vector3(c.x, 0.0, c.y)))
		# Dark bands inlaid flush along its top edge and around its foot, so its outline reads from anywhere.
		_add(groups, "DaisBands", _mesh("dais_bands_%s_%s_%s" % [rad, rim, d.dais_rise()], func() -> Mesh: return _dais_bands_mesh(rad, rim, d.dais_rise())),
			mats["metal"] as Material, Transform3D(Basis(), Vector3(c.x, 0.0, c.y)), false)
		# Phase 31: a light over the dais (the columns' lights stand too far out to reach its middle).
		var kind: String = str(a.get("lights", "torch"))
		if lit and kind != "" and LIGHTS.has(kind):
			_real_light(holder, "DaisLight", Vector3(c.x, DAIS_LIGHT_HEIGHT, c.y), mats["light"] as Color, DAIS_LIGHT_ENERGY,
				DAIS_LIGHT_HEIGHT + rad)


## Phase 31: the biome's wall light on a column, on the side toward its room's middle (along whichever axis
## that is furthest), at the column's face. In the boss room each also throws a real light (an OmniLight3D
## named "ColumnLight" under "Lights"), which lights the dais and whoever stands on it; elsewhere a painted
## glow on the floor stands in, as for the wall lights.
static func _column_light(holder: Node3D, groups: Dictionary, d: DungeonGen, pl: Dictionary, pos: Vector3, style: String, a: Dictionary,
		mats: Dictionary) -> void:
	var kind: String = str(a.get("lights", "torch"))
	if kind == "" or not LIGHTS.has(kind):
		return
	var room: int = int(pl["room"])
	var c: Vector2 = d.room_center(room)
	var to: Vector2 = Vector2(c.x - pos.x, c.y - pos.z)
	var s: int
	if absf(to.x) >= absf(to.y):
		s = 1 if to.x > 0.0 else 3
	else:
		s = 2 if to.y > 0.0 else 0
	# Built against the face of a wall facing -DX/-DZ[s]; here the face looks toward the room's middle.
	var out: Vector3 = Vector3(float(DX[s]), 0.0, float(DZ[s]))
	var r: float = d.pillar_radius()
	var face: float = minf(r * 0.88, (r + REACH) / sqrt(2.0) - 0.01) if style == "timber" else r
	var xf: Transform3D = Transform3D(Basis(Vector3.UP, atan2(out.x, out.z)), pos + out * face)
	var flame_at: Vector3 = Vector3(0.0, 3.1, 0.3)
	match kind:
		"torch":
			_add(groups, "Sconces", _mesh("sconce", func() -> Mesh: return _sconce_mesh()), mats["metal"] as Material, xf)
			_add(groups, "Flames", _mesh("flame", func() -> Mesh: return _flame_mesh(1.5)), mats["flame"] as Material, xf.translated_local(flame_at), false)
		"lantern":
			flame_at = Vector3(0.0, 2.95, 0.32)
			_add(groups, "Lanterns", _mesh("lantern", func() -> Mesh: return _lantern_mesh()), mats["metal"] as Material, xf)
			_add(groups, "Flames", _mesh("flame_small", func() -> Mesh: return _flame_mesh(0.75)), mats["flame"] as Material, xf.translated_local(flame_at), false)
		"crystal":
			flame_at = Vector3(0.0, 3.2, 0.3)
			_add(groups, "Sconces", _mesh("sconce", func() -> Mesh: return _sconce_mesh()), mats["metal"] as Material, xf)
			_add(groups, "Crystals", _mesh("crystal", func() -> Mesh: return _crystal_mesh()), mats["gem"] as Material, xf.translated_local(flame_at), false)
		"fungus", "ember":
			# Low pieces, below head height: scaled down where a small cell's column leaves them no room.
			flame_at = Vector3(0.0, 0.6, 0.3)
			var low: Mesh = _mesh("fungus", func() -> Mesh: return _fungus_mesh()) if kind == "fungus" else _mesh("ember", func() -> Mesh: return _rubble_mesh(2))
			var k: float = low_fixture_scale(low, face, r + REACH - 0.01)
			_add(groups, "Fungus" if kind == "fungus" else "Embers", low, mats["gem"] as Material,
				Transform3D(xf.basis.scaled(Vector3.ONE * k), xf.origin), false)
	if room != d.boss:
		_add(groups, "GlowFloor", _mesh("glow_floor", func() -> Mesh: return _glow_floor_mesh()), mats["glow"] as Material,
			xf.translated_local(Vector3(0, 0.03, 1.4)), false)
		return
	_real_light(holder, "ColumnLight", xf * flame_at, mats["light"] as Color, COLUMN_LIGHT_ENERGY, COLUMN_LIGHT_RANGE)


## Phase 31: a real light under the architecture's "Lights" node (no shadows).
static func _real_light(holder: Node3D, label: String, at: Vector3, color: Color, energy: float, reach: float) -> void:
	var lights: Node3D = holder.get_node_or_null("Lights") as Node3D
	if lights == null:
		lights = Node3D.new()
		lights.name = "Lights"
		holder.add_child(lights)
	var l: OmniLight3D = OmniLight3D.new()
	l.name = label
	l.light_color = color
	l.light_energy = energy
	l.omni_range = reach
	l.shadow_enabled = false
	l.position = at
	lights.add_child(l, true)


## Phase 31: the scale (at most 1) that keeps a low fixture (fungus, embers), stood on a column's face `face`
## metres out from its axis, within `limit` of the axis below head height.
static func low_fixture_scale(mesh: Mesh, face: float, limit: float) -> float:
	var key: String = "%d_%s_%s" % [mesh.get_instance_id(), face, limit]
	if _fixture_scales.has(key):
		return float(_fixture_scales[key])
	var verts: PackedVector3Array = _vertices(mesh)
	var k: float = 1.0
	while k > 0.1 and _reach_of(verts, face, k) > limit:
		k -= 0.05
	_fixture_scales[key] = k
	return k


## How far from the column's axis a low fixture reaches below head height, at scale k.
static func low_fixture_reach(mesh: Mesh, face: float, k: float) -> float:
	return _reach_of(_vertices(mesh), face, k)


static func _vertices(mesh: Mesh) -> PackedVector3Array:
	var all: PackedVector3Array = PackedVector3Array()
	for s: int in range(mesh.get_surface_count()):
		all.append_array(mesh.surface_get_arrays(s)[Mesh.ARRAY_VERTEX] as PackedVector3Array)
	return all


static func _reach_of(verts: PackedVector3Array, face: float, k: float) -> float:
	var best: float = 0.0
	for p: Vector3 in verts:
		if p.y * k < HEAD:
			best = maxf(best, Vector2(p.x * k, face + p.z * k).length())
	return best


## The radius of the dais's flat top.
static func _dais_top(d: DungeonGen) -> float:
	return float(int(d.dais_at["radius"]) - int(d.dais_at["rim"])) * d.cell * 0.125


## A statue model from client/assets/env, scaled down until it fits within `fit` of its axis (and never
## up past `scale`); null when the model is missing. Its own collision (if any) is dropped: the server's
## circle is the statue's.
static func _statue(model: String, scale: float, fit: float) -> Node3D:
	var path: String = ENV_DIR.path_join(model + ".glb")
	var ps: PackedScene = load(path) as PackedScene if ResourceLoader.exists(path) else null
	if ps == null:
		return null
	var n: Node3D = ps.instantiate() as Node3D
	if n == null:
		return null
	if not _extents.has(path):
		_extents[path] = _radial_extent(n)
	var reach: float = float(_extents[path])
	var k: float = scale if reach <= 0.0 else minf(scale, fit / reach)
	n.scale = Vector3.ONE * k
	# Freed at once, not at the end of the frame, so no collider is ever in the tree.
	for c: Node in n.find_children("*", "CollisionObject3D", true, false):
		c.get_parent().remove_child(c)
		c.free()
	return n


## The furthest any of a model's mesh vertices stand from its vertical axis (at scale 1).
static func _radial_extent(root: Node3D) -> float:
	var best: float = 0.0
	for mi: Node in root.find_children("*", "MeshInstance3D", true, false):
		var m: MeshInstance3D = mi as MeshInstance3D
		if m.mesh == null:
			continue
		var xf: Transform3D = _relative(root, m)
		for s: int in range(m.mesh.get_surface_count()):
			var verts: PackedVector3Array = m.mesh.surface_get_arrays(s)[Mesh.ARRAY_VERTEX] as PackedVector3Array
			for p: Vector3 in verts:
				var w: Vector3 = xf * p
				best = maxf(best, Vector2(w.x, w.z).length())
	return best


static func _relative(root: Node3D, n: Node3D) -> Transform3D:
	var xf: Transform3D = Transform3D()
	var at: Node = n
	while at != null and at != root:
		if at is Node3D:
			xf = (at as Node3D).transform * xf
		at = at.get_parent()
	return xf


## Phase 32: one MultiMesh per layout sector (by each piece's origin), named label_x_z, so each is lit by the
## lights around it rather than by whichever 8 reach the whole dungeon.
static func _emit(holder: Node3D, label: String, mesh: Mesh, mat: Material, at: Array[Transform3D], shade: bool, d: DungeonGen) -> void:
	var span: float = float(d.sector) * d.cell
	var buckets: Dictionary = {}
	for xf: Transform3D in at:
		var k: Vector2i = Vector2i(floori((xf.origin.x - d.origin.x) / span), floori((xf.origin.z - d.origin.y) / span))
		if not buckets.has(k):
			var fresh: Array[Transform3D] = []
			buckets[k] = fresh
		(buckets[k] as Array[Transform3D]).append(xf)
	var keys: Array = buckets.keys()
	keys.sort()
	for k: Vector2i in keys:
		_emit_one(holder, "%s_%d_%d" % [label, k.x, k.y], mesh, mat, buckets[k] as Array[Transform3D], shade)


static func _emit_one(holder: Node3D, label: String, mesh: Mesh, mat: Material, at: Array[Transform3D], shade: bool) -> void:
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
	# Phase 32: the piece's bounds as placed (without a renderer a MultiMesh reports none); the light-budget
	# test reads this, as for the floors and walls.
	var box: AABB = AABB()
	var local: AABB = mesh.get_aabb()
	for i: int in range(at.size()):
		box = at[i] * local if i == 0 else box.merge(at[i] * local)
	mmi.set_meta("bounds", box)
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


## Phase 30: a free-standing column of blocking radius r in the style's look, around the y axis. Below HEAD
## its shaft is about r across (a body stops at the stone) and nothing reaches more than REACH past r.
static func _column_mesh(style: String, r: float, v: int) -> Mesh:
	var b: Builder = Builder.new()
	var corner: float = (r + REACH) / sqrt(2.0) - 0.01  # a square that fits within r + REACH at its corners
	match style:
		"timber":
			# A squared post on a sill, two crossed bolsters on top and four knee braces up to them.
			var hw: float = minf(r * 0.88, corner)
			b.box(Vector3(-corner, 0.0, -corner), Vector3(corner, 0.28, corner), false)
			# Phase 32: the bolsters bear on the ceiling.
			b.box(Vector3(-hw, 0.28, -hw), Vector3(hw, CEILING - 0.42, hw), false)
			b.box(Vector3(-1.5, CEILING - 0.42, -0.28), Vector3(1.5, CEILING, 0.28), false)
			b.box(Vector3(-0.28, CEILING - 0.42, -1.5), Vector3(0.28, CEILING, 1.5), false)
			for k: int in range(4):
				var dir: Vector3 = Vector3(float(DX[k]), 0.0, float(DZ[k]))
				_brace(b, dir, hw, CEILING - 1.6, 1.25, CEILING - 0.42, 0.1)
		"rock":
			# A stalagmite grown into a stalactite: rough, narrowest at the waist, flaring overhead.
			# The jitter only pulls points in, so the waist starts r / (1 - j) out, capped at r + REACH for a
			# large cell, where the jitter would otherwise carry it past the circle.
			var j: float = 0.2
			var waist: float = minf(r / (1.0 - j), r + REACH - 0.02)
			b.prism(0.0, 0.0, 0.0, 1.2, (r + REACH) - 0.02, waist * 0.98, 8, j, v * 7 + 1, false)
			b.prism(0.0, 0.0, 1.2, 2.4, waist * 0.98, waist * 0.95, 8, j, v * 7 + 2, false)
			b.prism(0.0, 0.0, 2.4, CEILING, waist * 0.95, r + 0.9 + 0.3 * float(v), 8, j, v * 7 + 3)
		_:
			# A plinth, a moulded base, a slightly tapering shaft, a flared capital and an abacus.
			b.box(Vector3(-corner, 0.0, -corner), Vector3(corner, 0.3, corner), false)
			b.prism(0.0, 0.0, 0.3, 0.5, r + 0.16, r + 0.04, 12, 0.0, 0, false)
			# Phase 32: the abacus carries the ceiling.
			b.prism(0.0, 0.0, 0.5, CEILING - 0.8, r / cos(PI / 12.0), r * 0.94 / cos(PI / 12.0), 12, 0.0, 0, false)
			b.prism(0.0, 0.0, CEILING - 0.8, CEILING - 0.4, r * 0.94, r + 0.28, 12, 0.0, 0, false)
			b.box(Vector3(-r - 0.42, CEILING - 0.4, -r - 0.42), Vector3(r + 0.42, CEILING, r + 0.42), false)
	return b.done()


## A slanted plank from the post (at `from` out along dir, height y0) up to (`to`, y1), `half` thick.
static func _brace(b: Builder, dir: Vector3, from: float, y0: float, to: float, y1: float, half: float) -> void:
	var side: Vector3 = Vector3(-dir.z, 0.0, dir.x)
	var lo: Vector3 = dir * from + Vector3(0.0, y0, 0.0)
	var hi: Vector3 = dir * to + Vector3(0.0, y1, 0.0)
	var up: Vector3 = Vector3(0.0, 0.22, 0.0)
	for sg: float in [-1.0, 1.0]:
		var o: Vector3 = side * half * sg
		b.quad(lo + o, lo + up + o, hi + up + o, hi + o, side * sg)
	var n: Vector3 = (hi - lo).cross(side).normalized()
	if n.y > 0.0:
		n = -n
	b.quad(lo - side * half, lo + side * half, hi + side * half, hi - side * half, n)
	b.quad(lo + up - side * half, lo + up + side * half, hi + up + side * half, hi + up - side * half, -n)


## An alcove's pedestal around the y axis, within r + REACH (local +z faces the room).
static func _pedestal_mesh(style: String, r: float) -> Mesh:
	var b: Builder = Builder.new()
	var corner: float = (r + REACH) / sqrt(2.0) - 0.01
	match style:
		"timber":
			# Two stacked crates.
			b.box(Vector3(-corner, 0.0, -corner), Vector3(corner, 0.5, corner), false)
			b.box(Vector3(-corner * 0.85, 0.5, -corner * 0.85), Vector3(corner * 0.85, 0.9, corner * 0.85), false)
		"rock":
			b.prism(0.0, 0.0, 0.0, 0.85, r + REACH - 0.02, r * 0.8, 7, 0.25, 3)
		_:
			b.box(Vector3(-corner * 0.9, 0.0, -corner * 0.9), Vector3(corner * 0.9, 0.2, corner * 0.9), false)
			b.box(Vector3(-corner * 0.78, 0.2, -corner * 0.78), Vector3(corner * 0.78, 0.9, corner * 0.78), false)
			b.box(Vector3(-corner, 0.9, -corner), Vector3(corner, 1.05, corner), false)
	return b.done()


## The boss room's dais: a flat round top `rise` high out to radius - rim, then an even slope to the floor
## at radius, exactly the ground the server lifts (Dais::lift), so feet stay on the stone.
static func _dais_mesh(radius: float, rim: float, rise: float) -> Mesh:
	var b: Builder = Builder.new()
	var n: int = 48
	var top: float = radius - rim
	var slope: Vector3 = Vector3(rise, rim, 0.0).normalized()  # (outward, up) of the slope's normal
	for i: int in range(n):
		var a0: float = TAU * float(i) / float(n)
		var a1: float = TAU * float(i + 1) / float(n)
		var d0: Vector3 = Vector3(cos(a0), 0.0, sin(a0))
		var d1: Vector3 = Vector3(cos(a1), 0.0, sin(a1))
		b._fan(Vector3(0.0, rise, 0.0), d0 * top + Vector3(0.0, rise, 0.0), d1 * top + Vector3(0.0, rise, 0.0), Vector3.UP)
		var dm: Vector3 = (d0 + d1).normalized()
		b.quad(d0 * top + Vector3(0.0, rise, 0.0), d1 * top + Vector3(0.0, rise, 0.0), d1 * radius, d0 * radius, dm * slope.x + Vector3.UP * slope.y)
	return b.done()


## Two flat rings: one just inside the dais's top edge, a hair above its top, and one on the floor around
## its foot. Both lie on the surface they mark, so nothing stands up for feet to sink into.
static func _dais_bands_mesh(radius: float, rim: float, rise: float) -> Mesh:
	var b: Builder = Builder.new()
	var n: int = 48
	var top: float = radius - rim
	for ring: Vector3 in [Vector3(top - 0.18, top, rise + 0.006), Vector3(radius, radius + 0.22, 0.006)]:
		for i: int in range(n):
			var d0: Vector3 = Vector3(cos(TAU * float(i) / float(n)), 0.0, sin(TAU * float(i) / float(n)))
			var d1: Vector3 = Vector3(cos(TAU * float(i + 1) / float(n)), 0.0, sin(TAU * float(i + 1) / float(n)))
			var y: Vector3 = Vector3(0.0, ring.z, 0.0)
			b.quad(d0 * ring.x + y, d1 * ring.x + y, d1 * ring.y + y, d0 * ring.y + y, Vector3.UP)
	return b.done()


static func _seal_mesh() -> Mesh:
	var b: Builder = Builder.new()
	b.quad(Vector3(-1, 0, -1), Vector3(1, 0, -1), Vector3(1, 0, 1), Vector3(-1, 0, 1), Vector3.UP, true)
	return b.done()


## Phase 32: a stone rib `span` long along x, centred, hanging CEILING_TRIM below the ceiling: a broad band
## over a narrower moulding (built a little into the slab, so no seam shows).
static func _ceiling_rib_mesh(span: float) -> Mesh:
	var b: Builder = Builder.new()
	var h: float = span * 0.5
	b.box(Vector3(-h, CEILING - 0.3, -0.3), Vector3(h, CEILING + 0.05, 0.3), false)
	b.box(Vector3(-h, CEILING - CEILING_TRIM, -0.18), Vector3(h, CEILING - 0.3, 0.18), false)
	return b.done()


## Phase 32: a squared timber beam `span` long along x, centred, hanging CEILING_TRIM below the ceiling.
static func _ceiling_beam_mesh(span: float) -> Mesh:
	var b: Builder = Builder.new()
	var h: float = span * 0.5
	b.box(Vector3(-h, CEILING - CEILING_TRIM, -0.22), Vector3(h, CEILING + 0.05, 0.22), false)
	return b.done()


## Phase 32: one to three stalactites (variant v) hanging from the ceiling around the y axis, the longest
## STALACTITE_MAX, roughened like the rock columns.
static func _stalactites_mesh(v: int) -> Mesh:
	var b: Builder = Builder.new()
	for j: int in range(1 + v % 3):
		var cx: float = (Builder.h(v, j, 81) - 0.5) * 1.4
		var cz: float = (Builder.h(v, j, 83) - 0.5) * 1.4
		var length: float = 0.7 + (STALACTITE_MAX - 0.7) * Builder.h(v, j, 85)
		var r: float = 0.18 + 0.32 * Builder.h(v, j, 87)
		b.prism(cx, cz, CEILING + 0.05, CEILING - length, r, 0.03, 6, 0.25, v * 5 + j)
	return b.done()
