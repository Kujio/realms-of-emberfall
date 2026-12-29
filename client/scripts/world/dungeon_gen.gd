## Client copy of the server's seeded dungeon generator (server/src/game/dungeon_gen.cpp). Integer
## math only (xorshift32), so the same seed builds the same rooms, corridors and walls on both sides.
## A golden hash in the tests pins the two together.
##
## Phase 30: furnish() mirrors the server's furnishing pass: alcoves with statues, columns in the larger
## rooms and the boss room's dais, from their own streams of the seed.
extends RefCounted

const ZoneGeom := preload("res://scripts/world/zone_geom.gd")

const MASK: int = 0xFFFFFFFF

var seed_value: int = 1
var rooms_wanted: int = 8
var cell: float = 4.0
var sector: int = 12
var min_room: int = 4
var max_room: int = 8
var corridor: int = 2
## Phase 30 furnishing (DungeonParams): percent of eligible rooms with columns, of walls with an alcove,
## and whether the boss room has a dais.
var columns: int = 0
var alcoves: int = 0
var dais: bool = false
## Phase 76: one more room, behind the boss room.
var vault: bool = false
## Phase 76: doors that shut hang at the ways into its boss room (a delve's).
var hung: bool = false

# Output
var w: int = 0
var h: int = 0
var solid: PackedByteArray = PackedByteArray()
var origin: Vector2 = Vector2.ZERO
## Each room: {x, z, w, h, depth, parent}
var rooms: Array[Dictionary] = []
var boss: int = 0
## Phase 76: the room behind the boss room (-1 = none).
var vault_room: int = -1
## Phase 30: each {u, v, room, kind (0 column, 1 statue), side}, in eighths of a cell from the origin;
## alcove statues first, then columns (DungeonLayout::pillars).
var pillars: Array[Dictionary] = []
var has_dais: bool = false
## {u, v, radius, rim} in eighths of a cell.
var dais_at: Dictionary = {}

const PILLAR_COLUMN: int = 0
const PILLAR_STATUE: int = 1
const DX: Array[int] = [0, 1, 0, -1]
const DZ: Array[int] = [-1, 0, 1, 0]

var _s: int = 0


func _next() -> int:
	_s = (_s ^ (_s << 13)) & MASK
	_s = _s ^ (_s >> 17)
	_s = (_s ^ (_s << 5)) & MASK
	return _s


func _below(n: int) -> int:
	return 0 if n <= 1 else _next() % n


static func xorshift_first(seed: int) -> int:
	var s: int = 0x9E3779B9 if seed == 0 else seed & MASK
	s = (s ^ (s << 13)) & MASK
	s = s ^ (s >> 17)
	s = (s ^ (s << 5)) & MASK
	return s


func valid() -> bool:
	return rooms_wanted >= 2 and rooms_wanted <= 64 and cell >= 1.0 and cell <= 16.0 and sector >= 8 and sector <= 32 \
		and min_room >= 3 and max_room >= min_room and max_room <= sector - 2 and corridor >= 1 and corridor <= min_room \
		and columns >= 0 and columns <= 100 and alcoves >= 0 and alcoves <= 100


func generate() -> void:
	rooms.clear()
	boss = 0
	vault_room = -1
	pillars.clear()
	has_dais = false
	dais_at = {}
	if not valid():
		return
	_s = 0x9E3779B9 if seed_value == 0 else seed_value & MASK
	var g: int = 1
	while g * g < rooms_wanted:
		g += 1
	g += 1
	var s_: int = sector
	var owner: PackedInt32Array = PackedInt32Array()
	owner.resize(g * g)
	owner.fill(-1)
	var placed: Array[Vector2i] = [Vector2i((g >> 1), g - 1)]
	owner[(g - 1) * g + (g >> 1)] = 0
	rooms.append({"x": 0, "z": 0, "w": 1, "h": 1, "depth": 0, "parent": -1})
	var dx: Array[int] = [0, 1, 0, -1]
	var dz: Array[int] = [-1, 0, 1, 0]
	while placed.size() < rooms_wanted:
		var cands: Array[Vector3i] = []  # (from, sx, sz)
		for i: int in range(placed.size()):
			for k: int in range(4):
				var nx: int = placed[i].x + dx[k]
				var nz: int = placed[i].y + dz[k]
				if nx < 0 or nz < 0 or nx >= g or nz >= g:
					continue
				if owner[nz * g + nx] >= 0:
					continue
				cands.append(Vector3i(i, nx, nz))
		if cands.is_empty():
			break
		var c: Vector3i = cands[_below(cands.size())]
		owner[c.z * g + c.y] = placed.size()
		placed.append(Vector2i(c.y, c.z))
		rooms.append({"x": 0, "z": 0, "w": 1, "h": 1, "depth": int(rooms[c.x]["depth"]) + 1, "parent": c.x})
	for i: int in range(1, rooms.size()):
		if int(rooms[i]["depth"]) > int(rooms[boss]["depth"]):
			boss = i
	if vault:  # Phase 76 (dungeon_gen.cpp)
		var count: int = rooms.size()
		var best: Array[Vector3i] = []
		for i: int in range(1, count):
			var dead_end: bool = not rooms.any(func(r: Dictionary) -> bool: return int(r["parent"]) == i)
			if not dead_end or (not best.is_empty() and int(rooms[i]["depth"]) <= int(rooms[best[0].x]["depth"])):
				continue
			var free: Array[Vector3i] = []
			for k: int in range(4):
				var nx: int = placed[i].x + dx[k]
				var nz: int = placed[i].y + dz[k]
				if nx < 0 or nz < 0 or nx >= g or nz >= g:
					continue
				if owner[nz * g + nx] < 0:
					free.append(Vector3i(i, nx, nz))
			if not free.is_empty():
				best = free
		if not best.is_empty():
			var c: Vector3i = best[_below(best.size())]
			boss = c.x
			vault_room = count
			placed.append(Vector2i(c.y, c.z))
			rooms.append({"x": 0, "z": 0, "w": 1, "h": 1, "depth": int(rooms[c.x]["depth"]) + 1, "parent": c.x})
	var span: int = max_room - min_room + 1
	for i: int in range(rooms.size()):
		var r: Dictionary = rooms[i]
		var ox: int = placed[i].x * s_
		var oz: int = placed[i].y * s_
		if i == boss:
			r["w"] = s_ - 2
			r["h"] = s_ - 2
			r["x"] = ox + 1
			r["z"] = oz + 1
			continue
		if i == vault_room:
			r["w"] = mini(max_room, min_room + 1)
			r["h"] = r["w"]
		else:
			r["w"] = min_room + _below(span)
			r["h"] = min_room + _below(span)
		r["x"] = ox + 1 + _below(s_ - 2 - int(r["w"]) + 1)
		r["z"] = oz + 1 + _below(s_ - 2 - int(r["h"]) + 1)
	w = g * s_
	h = g * s_
	origin = Vector2(-float(w) * cell * 0.5, -float(h) * cell * 0.5)
	solid = PackedByteArray()
	solid.resize(w * h)
	solid.fill(1)
	for r: Dictionary in rooms:
		_carve(int(r["x"]), int(r["z"]), int(r["x"]) + int(r["w"]) - 1, int(r["z"]) + int(r["h"]) - 1)
	var cw: int = corridor
	var legs: Array[PackedInt32Array] = []
	for i: int in range(1, rooms.size()):
		var a: Dictionary = rooms[int(rooms[i]["parent"])]
		var b: Dictionary = rooms[i]
		var ax: int = int(a["x"]) + (int(a["w"]) >> 1)
		var az: int = int(a["z"]) + (int(a["h"]) >> 1)
		var bx: int = int(b["x"]) + (int(b["w"]) >> 1)
		var bz: int = int(b["z"]) + (int(b["h"]) >> 1)
		if _below(2) == 0:
			_leg(legs, ax, az, bx, az + cw - 1)
			_leg(legs, bx, az, bx + cw - 1, bz)
		else:
			_leg(legs, ax, az, ax + cw - 1, bz)
			_leg(legs, ax, bz, bx, bz + cw - 1)
	_furnish(legs)


func _leg(legs: Array[PackedInt32Array], x0: int, z0: int, x1: int, z1: int) -> void:
	_carve(x0, z0, x1, z1)
	legs.append(PackedInt32Array([mini(x0, x1), mini(z0, z1), maxi(x0, x1), maxi(z0, z1)]))


func _carve(x0: int, z0: int, x1: int, z1: int) -> void:
	if x0 > x1:
		var t: int = x0
		x0 = x1
		x1 = t
	if z0 > z1:
		var t2: int = z0
		z0 = z1
		z1 = t2
	for z: int in range(maxi(1, z0), mini(h - 2, z1) + 1):
		for x: int in range(maxi(1, x0), mini(w - 2, x1) + 1):
			solid[z * w + x] = 0


func room_center(i: int) -> Vector2:
	var r: Dictionary = rooms[i]
	return Vector2(origin.x + (float(r["x"]) + float(r["w"]) * 0.5) * cell, origin.y + (float(r["z"]) + float(r["h"]) * 0.5) * cell)


func room_radius(i: int) -> float:
	var r: Dictionary = rooms[i]
	return maxf(0.0, (float(mini(int(r["w"]), int(r["h"]))) * 0.5 - 1.0) * cell)


func hash_value() -> int:
	var lh: ZoneGeom.LayoutHash = ZoneGeom.LayoutHash.new()
	lh.add(w)
	lh.add(h)
	for c: int in solid:
		lh.add(c)
	lh.add(rooms.size())
	for r: Dictionary in rooms:
		lh.add(int(r["x"]))
		lh.add(int(r["z"]))
		lh.add(int(r["w"]))
		lh.add(int(r["h"]))
		lh.add(int(r["depth"]))
		lh.add(int(r["parent"]))
	lh.add(boss)
	if vault_room >= 0:  # Phase 76
		lh.add(vault_room)
	# Phase 30: only a furnished layout hashes its furnishing.
	if not pillars.is_empty() or has_dais:
		lh.add(pillars.size())
		for pl: Dictionary in pillars:
			lh.add(int(pl["u"]))
			lh.add(int(pl["v"]))
			lh.add(int(pl["room"]))
			lh.add(int(pl["kind"]))
			lh.add(int(pl["side"]))
		lh.add(1 if has_dais else 0)
		if has_dais:
			lh.add(int(dais_at["u"]))
			lh.add(int(dais_at["v"]))
			lh.add(int(dais_at["radius"]))
			lh.add(int(dais_at["rim"]))
	return lh.h


## Phase 76: the ways into the boss room, for doors to be hung there (dungeon_doors in dungeon_gen.cpp): each {room (the boss
## room), side, start, cells, vault}, as DungeonArchitecture.plan() describes a doorway.
func doors() -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	if rooms.is_empty():
		return out
	for way: Array in [[int(rooms[boss]["parent"]), false], [vault_room, true]]:
		var other: int = way[0]
		if other < 0 or other >= rooms.size():
			continue
		var b: Dictionary = rooms[boss]
		var r: Dictionary = rooms[other]
		var side: int = 0
		if int(r["x"]) >= int(b["x"]) + int(b["w"]):
			side = 1
		elif int(r["x"]) + int(r["w"]) <= int(b["x"]):
			side = 3
		elif int(r["z"]) >= int(b["z"]) + int(b["h"]):
			side = 2
		var length: int = int(b["w"]) if side % 2 == 0 else int(b["h"])
		var k: int = 0
		while k < length:
			var n: int = 0
			while k + n < length:
				var t: Vector2i = wall_tile(b, side, k + n)
				if solid_cell(t.x, t.y):
					break
				n += 1
			var at: Vector2i = wall_tile(b, side, k)
			var alcove: bool = n == 1 and pillars.any(func(p: Dictionary) -> bool:
				return int(p["kind"]) == PILLAR_STATUE and int(p["u"]) >> 3 == at.x and int(p["v"]) >> 3 == at.y)
			if n > 0 and not alcove:
				out.append({"room": boss, "side": side, "start": (int(b["x"]) if side % 2 == 0 else int(b["z"])) + k, "cells": n, "vault": way[1]})
				break
			k += n + 1
	return out


## What a door blocks while it is shut, as ZoneGeom has boxes: x, z, half extents, yaw (dungeon_door_box).
func door_box(door: Dictionary) -> PackedFloat32Array:
	var r: Dictionary = rooms[boss]
	var side: int = int(door["side"])
	var mid: float = float(door["start"]) + float(door["cells"]) * 0.5
	var half: float = float(door["cells"]) * 0.5 * cell
	var thick: float = cell * 0.0625
	if side % 2 == 0:
		return PackedFloat32Array([origin.x + mid * cell, origin.y + float(int(r["z"]) if side == 0 else int(r["z"]) + int(r["h"])) * cell + (-thick if side == 0 else thick), half, thick, 0.0])
	return PackedFloat32Array([origin.x + float(int(r["x"]) if side == 3 else int(r["x"]) + int(r["w"])) * cell + (-thick if side == 3 else thick), origin.y + mid * cell, thick, half, 0.0])


## Metres from the eighth-cell units of the furnishing (DungeonLayout::eighth_x / eighth_z).
func eighth_x(u: int) -> float:
	return origin.x + float(u) * cell * 0.125


func eighth_z(v: int) -> float:
	return origin.y + float(v) * cell * 0.125


func pillar_radius() -> float:
	return cell * 0.15625


func dais_rise() -> float:
	return cell * 0.125


func solid_cell(x: int, z: int) -> bool:
	return x < 0 or z < 0 or x >= w or z >= h or solid[z * w + x] != 0


func _seed_stream(k: int) -> void:
	var s: int = (seed_value ^ k) & MASK
	_s = 0x9E3779B9 if s == 0 else s


## Open and on no corridor leg: where a column may stand.
func _clear(x: int, z: int, legs: Array[PackedInt32Array]) -> bool:
	if solid_cell(x, z):
		return false
	for l: PackedInt32Array in legs:
		if x >= l[0] and x <= l[2] and z >= l[1] and z <= l[3]:
			return false
	return true


## The wall tile k cells along side s of room r (just outside it).
static func wall_tile(r: Dictionary, s: int, k: int) -> Vector2i:
	match s:
		0:
			return Vector2i(int(r["x"]) + k, int(r["z"]) - 1)
		1:
			return Vector2i(int(r["x"]) + int(r["w"]), int(r["z"]) + k)
		2:
			return Vector2i(int(r["x"]) + k, int(r["z"]) + int(r["h"]))
	return Vector2i(int(r["x"]) - 1, int(r["z"]) + k)


## Mirrors dungeon_gen.cpp furnish(): alcoves, then columns, then the dais. `legs` holds each carved
## corridor leg as [x0, z0, x1, z1], inclusive and ordered.
func _furnish(legs: Array[PackedInt32Array]) -> void:
	if columns <= 0 and alcoves <= 0 and not dais:
		return
	_seed_stream(0x5BD1E995)
	for i: int in range(rooms.size()):
		var r: Dictionary = rooms[i]
		for s: int in range(4):
			var roll: int = _below(100)
			var length: int = int(r["w"]) if s % 2 == 0 else int(r["h"])
			var lx: int = 1 if s % 2 == 0 else 0
			var lz: int = 1 - lx
			var spots: Array[int] = []
			for k: int in range(1, length - 1):
				var t: Vector2i = wall_tile(r, s, k)
				if t.x < 1 or t.y < 1 or t.x > w - 2 or t.y > h - 2:
					continue
				var ok: bool = true
				for b: int in range(2):
					for l: int in range(-1, 2):
						ok = ok and solid_cell(t.x + DX[s] * b + lx * l, t.y + DZ[s] * b + lz * l)
				if ok:
					spots.append(k)
			if spots.is_empty():
				continue
			var pick: int = _below(spots.size())
			if roll >= alcoves:
				continue
			var at: Vector2i = wall_tile(r, s, spots[pick])
			solid[at.y * w + at.x] = 0
			pillars.append({"u": 8 * at.x + 4 + DX[s], "v": 8 * at.y + 4 + DZ[s], "room": i, "kind": PILLAR_STATUE, "side": s})
	_seed_stream(0x27D4EB2F)
	for i: int in range(rooms.size()):
		var r: Dictionary = rooms[i]
		var roll: int = _below(100)
		if columns <= 0 or (i != boss and roll >= columns):
			continue
		var placed: bool = false
		var least: int = 1 if i == boss else 0  # the boss room even at its smallest (dungeon_gen.cpp)
		var a: int = maxi(least, ((int(r["w"]) - 1) >> 1) - 2)
		while a >= 1 and not placed:
			var b: int = maxi(least, ((int(r["h"]) - 1) >> 1) - 2)
			while b >= 1 and not placed:
				var xs: Array[int] = [int(r["x"]) + a, int(r["x"]) + int(r["w"]) - 1 - a]
				var zs: Array[int] = [int(r["z"]) + b, int(r["z"]) + int(r["h"]) - 1 - b]
				if _clear(xs[0], zs[0], legs) and _clear(xs[1], zs[0], legs) and _clear(xs[0], zs[1], legs) and _clear(xs[1], zs[1], legs):
					for zi: int in range(2):
						for xi: int in range(2):
							pillars.append({"u": 8 * xs[xi] + 4, "v": 8 * zs[zi] + 4, "room": i, "kind": PILLAR_COLUMN, "side": 0})
					placed = true
				b -= 1
			a -= 1
	if dais:
		var br: Dictionary = rooms[boss]
		has_dais = true
		dais_at = {"u": 8 * int(br["x"]) + 4 * int(br["w"]), "v": 8 * int(br["z"]) + 4 * int(br["h"]), "radius": 12, "rim": 2}
