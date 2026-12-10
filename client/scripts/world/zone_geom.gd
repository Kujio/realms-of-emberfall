## Client copy of the server's world geometry (server/src/game/world_geom.cpp): terrain height and
## the 2D collision push-out the movement rule applies. Prediction replays inputs through step(), so
## shapes, their order and the push-out rule must match the server exactly.
extends RefCounted

const EPS: float = 0.0001
## Side of a square in a river's segment index (add_river).
const RIVER_CELL: float = 16.0

## Terrain: base height plus round hills [x, z, radius, height].
var base: float = 0.0
var hills: Array[PackedFloat32Array] = []
## Rivers (Phase 25): {points: PackedFloat32Array x0, z0, x1, z1..., width, bank, level, depth, and the box
## the carve reaches: min_x, min_z, max_x, max_z, and cells: its segment index}. Bridges [x, z, yaw,
## length, width, deck].
var rivers: Array[Dictionary] = []
var bridges: Array[PackedFloat32Array] = []
## Daises (Phase 30) [x, z, radius, rim, rise]: the ground raised rise metres, flat out to radius - rim and
## sloping down to the ground at radius (Dais::lift).
var daises: Array[PackedFloat32Array] = []
## Circles [x, z, radius] and boxes [x, z, hx, hz, yaw], in content order.
var circles: Array[PackedFloat32Array] = []
var boxes: Array[PackedFloat32Array] = []
## Wall tiles (dungeons): row-major by z, 1 = solid; cell (0,0) starts at tile_origin.
var tiles: PackedByteArray = PackedByteArray()
var tile_w: int = 0
var tile_h: int = 0
var tile_cell: float = 4.0
var tile_origin: Vector2 = Vector2.ZERO


## The ground: base, hills, then rivers carving their channels (Terrain::ground). The terrain mesh draws it.
func ground(x: float, z: float) -> float:
	var y: float = hill_ground(x, z)
	for r: Dictionary in rivers:
		y = river_carve(r, y, x, z)
	return y


## The ground before any river carves it: base and hills.
func hill_ground(x: float, z: float) -> float:
	var y: float = base
	for h: PackedFloat32Array in hills:
		var dx: float = x - h[0]
		var dz: float = z - h[1]
		var r2: float = h[2] * h[2]
		var d2: float = dx * dx + dz * dz
		if d2 >= r2:
			continue
		var t: float = 1.0 - d2 / r2
		y += h[3] * t * t
	return y


## Where a body stands: the ground, or a bridge's deck where one spans higher (Terrain::height).
func height(x: float, z: float) -> float:
	var y: float = ground(x, z)
	var lift: float = 0.0
	for d: PackedFloat32Array in daises:
		lift = maxf(lift, dais_lift(d, x, z))
	y += lift
	for b: PackedFloat32Array in bridges:
		if bridge_spans(b, x, z):
			y = maxf(y, b[5])
	return y


## How far a dais [x, z, radius, rim, rise] raises the ground at (x, z) (Dais::lift).
static func dais_lift(d: PackedFloat32Array, x: float, z: float) -> float:
	var dx: float = x - d[0]
	var dz: float = z - d[1]
	var d2: float = dx * dx + dz * dz
	if not (d2 < d[2] * d[2]):
		return 0.0
	return d[4] * minf(1.0, (d[2] - sqrt(d2)) / d[3])


## Adds a river: its points (x, z pairs) and sizes, with the box its carve reaches (River::finish).
func add_river(points: PackedFloat32Array, width: float, bank: float, level: float, depth: float) -> void:
	var reach: float = width * 0.5 + bank
	var r: Dictionary = {"points": points, "width": width, "bank": bank, "level": level, "depth": depth,
		"min_x": 1e30, "min_z": 1e30, "max_x": -1e30, "max_z": -1e30}
	for i: int in range(0, points.size() - 1, 2):
		r["min_x"] = minf(float(r["min_x"]), points[i] - reach)
		r["max_x"] = maxf(float(r["max_x"]), points[i] + reach)
		r["min_z"] = minf(float(r["min_z"]), points[i + 1] - reach)
		r["max_z"] = maxf(float(r["max_z"]), points[i + 1] + reach)
	# A river crosses the whole zone, so its box rarely rules a point out: an index of RIVER_CELL squares,
	# each listing the segments that come within the carve's reach of it, keeps a lookup to a few segments.
	var cells: Dictionary = {}
	for i: int in range(0, points.size() - 3, 2):
		var lo_x: int = floori((minf(points[i], points[i + 2]) - reach) / RIVER_CELL)
		var hi_x: int = floori((maxf(points[i], points[i + 2]) + reach) / RIVER_CELL)
		var lo_z: int = floori((minf(points[i + 1], points[i + 3]) - reach) / RIVER_CELL)
		var hi_z: int = floori((maxf(points[i + 1], points[i + 3]) + reach) / RIVER_CELL)
		for cz: int in range(lo_z, hi_z + 1):
			for cx: int in range(lo_x, hi_x + 1):
				var key: Vector2i = Vector2i(cx, cz)
				if not cells.has(key):
					cells[key] = PackedInt32Array()
				var list: PackedInt32Array = cells[key]
				list.append(i)
				cells[key] = list
	r["cells"] = cells
	rivers.append(r)


## Distance from (x, z) to a river's line within the carve's reach (River::distance); past the reach
## the answer is only "at least the reach" (a huge number), which is all the carve needs.
static func river_distance(r: Dictionary, x: float, z: float) -> float:
	if x < float(r["min_x"]) or x > float(r["max_x"]) or z < float(r["min_z"]) or z > float(r["max_z"]):
		return 1e30
	var cells: Dictionary = r["cells"]
	var key: Vector2i = Vector2i(floori(x / RIVER_CELL), floori(z / RIVER_CELL))
	if not cells.has(key):
		return 1e30
	var p: PackedFloat32Array = r["points"]
	var best: float = 1e30
	for i: int in cells[key] as PackedInt32Array:
		var ax: float = p[i]
		var az: float = p[i + 1]
		var dx: float = p[i + 2] - ax
		var dz: float = p[i + 3] - az
		var ll: float = dx * dx + dz * dz
		var t: float = ((x - ax) * dx + (z - az) * dz) / ll if ll > 0.0 else 0.0
		t = clampf(t, 0.0, 1.0)
		var ex: float = ax + dx * t - x
		var ez: float = az + dz * t - z
		best = minf(best, ex * ex + ez * ez)
	return sqrt(best)


## The ground with a river's channel cut into it (River::carve).
static func river_carve(r: Dictionary, g: float, x: float, z: float) -> float:
	var half: float = float(r["width"]) * 0.5
	var bank: float = float(r["bank"])
	var level: float = float(r["level"])
	var d: float = river_distance(r, x, z)
	if d >= half + bank:
		return g
	var y: float
	if d <= half:
		var u: float = d / half
		y = level - float(r["depth"]) * (1.0 - u * u)
	else:
		var t: float = (d - half) / bank
		var s: float = t * t * (3.0 - 2.0 * t)
		y = level + (g - level) * s
	return minf(g, y)


## Whether a bridge's deck covers (x, z) (Bridge::spans).
static func bridge_spans(b: PackedFloat32Array, px: float, pz: float) -> bool:
	var c: float = cos(b[2])
	var s: float = sin(b[2])
	var dx: float = px - b[0]
	var dz: float = pz - b[1]
	var across: float = dx * c - dz * s
	var along: float = dx * s + dz * c
	return absf(along) <= b[3] * 0.5 and absf(across) <= b[4] * 0.5


func has_collision() -> bool:
	return not circles.is_empty() or not boxes.is_empty() or tile_w > 0


func solid_cell(ix: int, iz: int) -> bool:
	if ix < 0 or iz < 0 or ix >= tile_w or iz >= tile_h:
		return true
	return tiles[iz * tile_w + ix] != 0


func cell_x(x: float) -> int:
	return floori((x - tile_origin.x) / tile_cell)


func cell_z(z: float) -> int:
	return floori((z - tile_origin.y) / tile_cell)


static func push_circle(p: Vector2, radius: float, c: PackedFloat32Array) -> Vector2:
	var dx: float = p.x - c[0]
	var dz: float = p.y - c[1]
	var need: float = c[2] + radius
	var d2: float = dx * dx + dz * dz
	if d2 >= need * need:
		return p
	var d: float = sqrt(d2)
	if d < EPS:
		return Vector2(c[0] + need, p.y)
	return Vector2(c[0] + dx / d * need, c[1] + dz / d * need)


static func push_box(p: Vector2, radius: float, bx: float, bz: float, hx: float, hz: float, yaw: float) -> Vector2:
	var c: float = cos(yaw)
	var s: float = sin(yaw)
	var dx: float = p.x - bx
	var dz: float = p.y - bz
	var lx: float = dx * c - dz * s
	var lz: float = dx * s + dz * c
	var cx: float = clampf(lx, -hx, hx)
	var cz: float = clampf(lz, -hz, hz)
	var ox: float = lx - cx
	var oz: float = lz - cz
	var d2: float = ox * ox + oz * oz
	if d2 >= radius * radius:
		return p
	if d2 > EPS * EPS:
		var d: float = sqrt(d2)
		lx = cx + ox / d * radius
		lz = cz + oz / d * radius
	else:
		var px: float = hx - absf(lx)
		var pz: float = hz - absf(lz)
		if px < pz:
			lx = (-1.0 if lx < 0.0 else 1.0) * (hx + radius)
		else:
			lz = (-1.0 if lz < 0.0 else 1.0) * (hz + radius)
	return Vector2(bx + lx * c + lz * s, bz - lx * s + lz * c)


## Pushes a body out of everything it overlaps: circles, then boxes, then tiles, twice over.
func resolve(p: Vector2, radius: float) -> Vector2:
	if not has_collision():
		return p
	for _pass: int in range(2):
		for c: PackedFloat32Array in circles:
			if absf(p.x - c[0]) < c[2] + radius + 2.0 and absf(p.y - c[1]) < c[2] + radius + 2.0:
				p = push_circle(p, radius, c)
		for b: PackedFloat32Array in boxes:
			var reach: float = sqrt(b[2] * b[2] + b[3] * b[3]) + radius + 2.0
			if absf(p.x - b[0]) < reach and absf(p.y - b[1]) < reach:
				p = push_box(p, radius, b[0], b[1], b[2], b[3], b[4])
		if tile_w > 0:
			var half: float = tile_cell * 0.5
			# Phase 19 (audit M15): the cell range is taken once, before any push (as the server does), not
			# again from a position each push already moved.
			var ix0: int = cell_x(p.x - radius)
			var ix1: int = cell_x(p.x + radius)
			var iz0: int = cell_z(p.y - radius)
			var iz1: int = cell_z(p.y + radius)
			for iz: int in range(iz0, iz1 + 1):
				for ix: int in range(ix0, ix1 + 1):
					if solid_cell(ix, iz):
						p = push_box(p, radius, tile_origin.x + (float(ix) + 0.5) * tile_cell,
							tile_origin.y + (float(iz) + 0.5) * tile_cell, half, half, 0.0)
	return p


## True if a body at (x, z) touches anything.
func overlaps(x: float, z: float, radius: float) -> bool:
	radius -= 0.001  # touching is not overlapping (a pushed-out body sits exactly at the surface)
	var p: Vector2 = Vector2(x, z)
	for c: PackedFloat32Array in circles:
		if push_circle(p, radius, c) != p:
			return true
	for b: PackedFloat32Array in boxes:
		if push_box(p, radius, b[0], b[1], b[2], b[3], b[4]) != p:
			return true
	if tile_w > 0:
		var half: float = tile_cell * 0.5
		for iz: int in range(cell_z(z - radius), cell_z(z + radius) + 1):
			for ix: int in range(cell_x(x - radius), cell_x(x + radius) + 1):
				# Phase 19 (audit M15): a circle against the cell's box, as the server tests it (a box
				# overlap would call a body near a cell's corner blocked when the server lets it pass).
				if solid_cell(ix, iz) and push_box(p, radius, tile_origin.x + (float(ix) + 0.5) * tile_cell,
						tile_origin.y + (float(iz) + 0.5) * tile_cell, half, half, 0.0) != p:
					return true
	return false


## The movement rule with collision (server movement.cpp step_position, zone-aware overload).
func step(pos: Vector3, move_x: float, move_z: float, speed: float, dt: float, bounds: Rect2, radius: float) -> Vector3:
	var mx: float = move_x
	var mz: float = move_z
	var len_sq: float = mx * mx + mz * mz
	if len_sq > 1.0:
		var inv: float = 1.0 / sqrt(len_sq)
		mx *= inv
		mz *= inv
	var x: float = clampf(pos.x + mx * speed * dt, bounds.position.x, bounds.end.x)
	var z: float = clampf(pos.z + mz * speed * dt, bounds.position.y, bounds.end.y)
	if has_collision():
		var pushed: Vector2 = resolve(Vector2(x, z), radius)
		x = clampf(pushed.x, bounds.position.x, bounds.end.x)
		z = clampf(pushed.y, bounds.position.y, bounds.end.y)
		# Pushed out past the zone's edge and clamped back into a wall: refuse the step instead.
		if (x != pushed.x or z != pushed.y) and overlaps(x, z, radius):
			x = pos.x
			z = pos.z
	return Vector3(x, height(x, z), z)


## FNV-1a over 8 little-endian bytes per value: the server's LayoutHash.
class LayoutHash:
	var h: int = 2166136261

	func add(v: int) -> void:
		for i: int in range(8):
			h = h ^ ((v >> (8 * i)) & 0xFF)
			h = (h * 16777619) & 0xFFFFFFFF

	func add_q(v: float, scale: float) -> void:
		add(int(roundf(v * scale)))

	func add_cm(v: float) -> void:
		add_q(v, 100.0)
