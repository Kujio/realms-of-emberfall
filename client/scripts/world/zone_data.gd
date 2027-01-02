## A zone as the client knows it: the bundled copy of content/zones/<id>.json (client/data/zones,
## synced by tools/sync_client_content.py, scene exports merged in), its geometry for prediction,
## the dungeon layout built from the server's seed, and the layout hash checked against the server's.
extends RefCounted

const ZoneGeom := preload("res://scripts/world/zone_geom.gd")
const DungeonGen := preload("res://scripts/world/dungeon_gen.gd")

const DATA_DIR: String = "res://data/zones"
const DELVES: String = "res://data/delves.json"
const HALLS: String = "res://data/halls.json"
const HOMES: String = "res://data/homes.json"

var id: String = ""
var name: String = ""
var kind: String = "outdoor"
var doc: Dictionary = {}
var theme: Dictionary = {}
var geom: ZoneGeom = ZoneGeom.new()
var dungeon: DungeonGen = null
var bounds: Rect2 = Rect2()
var loaded: bool = false
## Phase 25: the roads-and-rivers mask, built on first use by Routes.mask (null when there is none).
var route_mask: Image = null
var route_mask_built: bool = false
var doors_shut: int = 0  # Phase 76 (shut_doors)
var hall: Dictionary = {}  # Phase 77: the guild hall it is (a row of client/data/halls.json)
var _door_walls: int = 0


## Loads client/data/zones/<zone_id>.json; false (and `loaded` stays false) if it is missing or broken.
func load_file(zone_id: String, server_seed: int = 0) -> bool:
	id = zone_id
	var path: String = DATA_DIR.path_join(zone_id + ".json")
	if not FileAccess.file_exists(path):
		push_warning("no bundled data for zone '%s'" % zone_id)
		return false
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(path))
	if not (parsed is Dictionary):
		push_warning("zone data %s is not an object" % path)
		return false
	from_doc(parsed as Dictionary, server_seed)
	return true


## Phase 66: a floor of a delve: nothing of it is bundled but how its kind of place looks (client/data/delves.json); its
## size and seed come from the server. The same zone as delve_zone in server/src/game/delves.cpp.
func load_delve(place: String, zone_id: String, zone_name: String, rooms: int, server_seed: int, dark: bool = false, vault: bool = false) -> bool:
	id = zone_id
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(DELVES))
	var places: Dictionary = (parsed as Dictionary).get("places", {}) as Dictionary if parsed is Dictionary else {}
	if not places.has(place) or rooms < 2 or rooms > 64:
		push_warning("no bundled data for a delve to '%s'" % place)
		return false
	var p: Dictionary = places[place] as Dictionary
	from_doc({"id": zone_id, "name": zone_name, "kind": "dungeon", "theme": p["theme"], "dark": dark,
		"dungeon": {"rooms": rooms, "columns": p.get("columns", 0), "alcoves": p.get("alcoves", 0), "dais": p.get("dais", false), "vault": vault, "hung": true},
		"entries": [{"id": "in", "room": "entrance"}],
		"zone_lines": [{"id": "delve_exit", "room": "entrance", "to": "the way back up"}]}, server_seed)
	return true


## Phase 86: somebody's home. The same zone as home_zone in server/src/game/homes.cpp.
func load_home(home_id: String, zone_id: String, zone_name: String) -> bool:
	return _load_room(HOMES, "homes", home_id, zone_id, zone_name, {"dir": "res://assets/homes"})


## Phase 77: a guild's copy of a hall. The same zone as hall_zone in server/src/game/halls.cpp.
func load_hall(hall_id: String, zone_id: String, zone_name: String) -> bool:
	return _load_room(HALLS, "halls", hall_id, zone_id, zone_name, {})


func _load_room(path: String, list: String, hall_id: String, zone_id: String, zone_name: String, more: Dictionary) -> bool:
	id = zone_id
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(path))
	for h: Variant in ((parsed as Dictionary).get(list, []) as Array if parsed is Dictionary else []):
		if str((h as Dictionary)["id"]) != hall_id:
			continue
		var d: Dictionary = ((h as Dictionary)["zone"] as Dictionary).duplicate()
		d.merge({"id": zone_id, "name": zone_name, "kind": "hall", "theme": {"biome": "lodge" if str((h as Dictionary)["style"]) in ["timber", "plaster"] else "hall", "fog": "#1c1512"}})
		from_doc(d)
		hall = (h as Dictionary).merged(more)
		return true
	push_warning("no bundled data for '%s' in %s" % [hall_id, path])
	return false


func from_doc(d: Dictionary, server_seed: int = 0) -> void:
	doc = d
	id = str(d.get("id", id))
	name = str(d.get("name", id))
	kind = str(d.get("kind", "outdoor"))
	theme = d.get("theme", {}) as Dictionary
	var terrain: Dictionary = d.get("terrain", {}) as Dictionary
	geom.base = float(terrain.get("base", d.get("ground_y", 0.0)))
	for h: Variant in terrain.get("hills", []):
		var a: Array = h as Array
		geom.hills.append(PackedFloat32Array([float(a[0]), float(a[1]), float(a[2]), float(a[3])]))
	for rv: Variant in terrain.get("rivers", []):
		var rd: Dictionary = rv as Dictionary
		var pts: PackedFloat32Array = PackedFloat32Array()
		for pt: Variant in rd.get("points", []):
			pts.append(float((pt as Array)[0]))
			pts.append(float((pt as Array)[1]))
		# Narrowed to 32 bits like the points, as the server stores them: the layout hash rounds each to
		# centimetres, and a double near a half-centimetre could round the other way.
		var sc: PackedFloat32Array = PackedFloat32Array([float(rd.get("width", 10.0)), float(rd.get("bank", 5.0)),
			float(rd.get("level", -0.4)), float(rd.get("depth", 1.2))])
		geom.add_river(pts, sc[0], sc[1], sc[2], sc[3])
	for bv: Variant in terrain.get("bridges", []):
		var bd: Dictionary = bv as Dictionary
		geom.bridges.append(PackedFloat32Array([float(bd["x"]), float(bd["z"]), float(bd.get("yaw", 0.0)), float(bd.get("length", 10.0)),
			float(bd.get("width", 4.0)), float(bd["deck"])]))
	for o: Variant in d.get("obstacles", []):
		var od: Dictionary = o as Dictionary
		geom.circles.append(PackedFloat32Array([float(od["x"]), float(od["z"]), float(od["radius"])]))
	for w: Variant in d.get("walls", []):
		var wd: Dictionary = w as Dictionary
		geom.boxes.append(PackedFloat32Array([float(wd["x"]), float(wd["z"]), float(wd["hx"]), float(wd["hz"]), float(wd.get("yaw", 0.0))]))
	if d.get("dais") is Dictionary:  # Phase 77: a hall's
		var up: Dictionary = d["dais"] as Dictionary
		geom.daises.append(PackedFloat32Array([float(up["x"]), float(up["z"]), float(up["radius"]), float(up["rim"]), float(up["rise"])]))
	if d.has("dungeon"):
		var dd: Dictionary = d["dungeon"] as Dictionary
		dungeon = DungeonGen.new()
		dungeon.seed_value = server_seed if server_seed != 0 else int(dd.get("seed", 1))
		dungeon.rooms_wanted = int(dd.get("rooms", 8))
		dungeon.cell = float(dd.get("cell", 4.0))
		dungeon.sector = int(dd.get("sector", 12))
		dungeon.min_room = int(dd.get("min_room", 4))
		dungeon.max_room = int(dd.get("max_room", 8))
		dungeon.corridor = int(dd.get("corridor", 2))
		dungeon.columns = int(dd.get("columns", 0))
		dungeon.alcoves = int(dd.get("alcoves", 0))
		dungeon.dais = dd.get("dais", false) == true
		dungeon.vault = dd.get("vault", false) == true  # Phase 76
		dungeon.hung = dd.get("hung", false) == true
		dungeon.generate()
		geom.tiles = dungeon.solid
		geom.tile_w = dungeon.w
		geom.tile_h = dungeon.h
		geom.tile_cell = dungeon.cell
		geom.tile_origin = dungeon.origin
		# Phase 30: the furnishing's columns and statues block after the zone's own obstacles, and the dais
		# raises the ground (as build_dungeon on the server).
		for pl: Dictionary in dungeon.pillars:
			geom.circles.append(PackedFloat32Array([dungeon.eighth_x(int(pl["u"])), dungeon.eighth_z(int(pl["v"])), dungeon.pillar_radius()]))
		if dungeon.has_dais:
			var e: float = dungeon.cell * 0.125
			geom.daises.append(PackedFloat32Array([dungeon.eighth_x(int(dungeon.dais_at["u"])), dungeon.eighth_z(int(dungeon.dais_at["v"])),
				float(int(dungeon.dais_at["radius"])) * e, float(int(dungeon.dais_at["rim"])) * e, dungeon.dais_rise()]))
		bounds = Rect2(dungeon.origin, Vector2(float(dungeon.w) * dungeon.cell, float(dungeon.h) * dungeon.cell))
	else:
		var b: Dictionary = d.get("bounds", {}) as Dictionary
		var x0: float = float(b.get("min_x", -100.0))
		var z0: float = float(b.get("min_z", -100.0))
		bounds = Rect2(x0, z0, float(b.get("max_x", 100.0)) - x0, float(b.get("max_z", 100.0)) - z0)
	loaded = true


## Phase 76: which of a delve's doors are shut: 1 the keeper's, 2 the hoard's (DelveState "doors"). A shut one is a wall, as in
## Zone::delve_doors on the server.
func shut_doors(mask: int) -> void:
	if dungeon == null or not dungeon.hung or mask == doors_shut:
		return
	doors_shut = mask
	geom.boxes.resize(geom.boxes.size() - _door_walls)
	_door_walls = 0
	for door: Dictionary in dungeon.doors():
		if (mask & (2 if bool(door["vault"]) else 1)) != 0:
			geom.boxes.append(dungeon.door_box(door))
			_door_walls += 1


## Mirrors the server's hash_zone (server/src/game/content_world.cpp).
func layout_hash() -> int:
	var h: ZoneGeom.LayoutHash = ZoneGeom.LayoutHash.new()
	h.add_cm(bounds.position.x)
	h.add_cm(bounds.position.y)
	h.add_cm(bounds.end.x)
	h.add_cm(bounds.end.y)
	h.add_cm(geom.base)
	h.add(geom.hills.size())
	for hl: PackedFloat32Array in geom.hills:
		h.add_cm(hl[0])
		h.add_cm(hl[1])
		h.add_cm(hl[2])
		h.add_cm(hl[3])
	# Phase 25: only zones with rivers or bridges hash them (as hash_zone).
	if not geom.rivers.is_empty() or not geom.bridges.is_empty():
		h.add(geom.rivers.size())
		for r: Dictionary in geom.rivers:
			var pts: PackedFloat32Array = r["points"]
			h.add(pts.size())
			for v: float in pts:
				h.add_cm(v)
			h.add_cm(float(r["width"]))
			h.add_cm(float(r["bank"]))
			h.add_cm(float(r["level"]))
			h.add_cm(float(r["depth"]))
		h.add(geom.bridges.size())
		for b: PackedFloat32Array in geom.bridges:
			h.add_cm(b[0])
			h.add_cm(b[1])
			h.add_q(b[2], 10000.0)
			h.add_cm(b[3])
			h.add_cm(b[4])
			h.add_cm(b[5])
	# Phase 33: only zones with roads hash them (as hash_zone): they set how fast walkers go.
	var lines: Array[PackedFloat32Array] = _road_lines()
	if not lines.is_empty():
		h.add(lines.size())
		for line: PackedFloat32Array in lines:
			h.add(line.size() - 1)  # the points' coordinates; the last value is the half width
			for k: int in range(line.size() - 1):
				h.add_cm(line[k])
			h.add_cm(line[line.size() - 1])
	# Phase 30: only zones with a dais hash it (as hash_zone).
	if not geom.daises.is_empty():
		h.add(geom.daises.size())
		for dd: PackedFloat32Array in geom.daises:
			h.add_cm(dd[0])
			h.add_cm(dd[1])
			h.add_cm(dd[2])
			h.add_cm(dd[3])
			h.add_cm(dd[4])
	h.add(geom.circles.size())
	for c: PackedFloat32Array in geom.circles:
		h.add_cm(c[0])
		h.add_cm(c[1])
		h.add_cm(c[2])
	h.add(geom.boxes.size())
	for b: PackedFloat32Array in geom.boxes:
		h.add_cm(b[0])
		h.add_cm(b[1])
		h.add_cm(b[2])
		h.add_cm(b[3])
		h.add_q(b[4], 10000.0)
	h.add(dungeon.hash_value() if dungeon != null else 0)
	return h.h


## Phase 33: each road as the server keeps it (content_world.cpp parse_roads): x0, z0, x1, z1, ... then half its
## width, all 32-bit floats as the server's are.
func _road_lines() -> Array[PackedFloat32Array]:
	var out: Array[PackedFloat32Array] = []
	var raw: Variant = doc.get("roads", [])
	if not raw is Array:
		return out
	for rv: Variant in raw as Array:
		if not (rv is Dictionary) or not ((rv as Dictionary).get("points") is Array):
			continue
		var line: PackedFloat32Array = PackedFloat32Array()
		for p: Variant in (rv as Dictionary)["points"] as Array:
			if p is Array and (p as Array).size() == 2:
				line.append(float((p as Array)[0]))
				line.append(float((p as Array)[1]))
		if line.is_empty():
			continue
		var w: PackedFloat32Array = PackedFloat32Array([float((rv as Dictionary).get("width", 5.0))])
		line.append(w[0] * 0.5)
		out.append(line)
	return out


func color(key: String, fallback: Color) -> Color:
	var v: Variant = theme.get(key, "")
	if v is String and (v as String).begins_with("#"):
		return Color.html(v as String)
	return fallback


func zone_lines() -> Array:
	var out: Array = []
	for l: Variant in doc.get("zone_lines", []):
		var ld: Dictionary = (l as Dictionary).duplicate()
		if ld.has("room") and dungeon != null:
			# Same placement as the server (content_world.cpp build_dungeon).
			var idx: int = 0 if str(ld["room"]) == "entrance" else (dungeon.boss if str(ld["room"]) == "boss" else int(ld["room"]))
			var c: Vector2 = dungeon.room_center(idx)
			ld["x"] = c.x
			ld["z"] = c.y - dungeon.room_radius(idx) * 0.6
			ld["hx"] = minf(float(ld.get("hx", 4.0)), dungeon.cell)
			ld["hz"] = minf(float(ld.get("hz", 4.0)), dungeon.cell * 0.5)
		out.append(ld)
	return out
