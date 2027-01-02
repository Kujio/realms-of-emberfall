## Phase 86: how large each piece of furniture is (client/data/homes.json) and where it fits, as server/src/game/homes.cpp has it:
## so that what is being put somewhere shows at once whether it may stand there. The server has the last word (and it alone looks
## whether the way to the door stays free).
extends RefCounted

const ZoneData := preload("res://scripts/world/zone_data.gd")

const PATH: String = "res://data/homes.json"
const TURNS: int = 24
const TROPHY: String = "trophy:"
const TOUCH: float = 0.0199
const BODY: float = 0.4
const WALL_REACH: float = 1.2
const TABLE_HIGH: float = 0.6
const DOORWAY: float = 0.9
## A trophy on its plinth.
const ON_PLINTH: Dictionary = {"place": "stand", "hx": 0.5, "hz": 0.5}

static var _doc: Dictionary = {}
static var _defs: Dictionary = {}  # item -> its row
static var _order: Dictionary = {}  # item -> which it is in the list


static func doc() -> Dictionary:
	if _doc.is_empty():
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(PATH))
		_doc = parsed as Dictionary if parsed is Dictionary else {"homes": [], "halls": [], "furniture": [], "rules": {}}
		for f: Dictionary in _doc.get("furniture", []):
			_order[str(f["item"])] = _defs.size()
			_defs[str(f["item"])] = f
	return _doc


## {} = no such piece.
static func def_of(item: String) -> Dictionary:
	doc()
	return ON_PLINTH if item.begins_with(TROPHY) else _defs.get(item, {}) as Dictionary


## Which of the pictures (assets/homes/pictures.png) is its own; -1: none.
static func order_of(item: String) -> int:
	doc()
	return int(_order.get(item, -1))


static func home_row(id: String) -> Dictionary:
	for h: Dictionary in doc().get("homes", []):
		if str(h["id"]) == id:
			return h
	return {}


## Where the walls of the home or hall that is this zone take what hangs on them.
static func hangings(zone: ZoneData) -> Array:
	var of: Dictionary = home_row(str(zone.hall.get("id", "")))
	if of.is_empty():
		for h: Dictionary in doc().get("halls", []):
			if str(h["hall"]) == str(zone.hall.get("id", "")):
				of = h
	return of.get("hangings", []) as Array


static func yaw_of(turn: int) -> float:
	return float(turn) * TAU / float(TURNS)


## What a piece covers of the floor: {x, z, r} or {x, z, hx, hz, yaw} (r = 0).
static func cover(def: Dictionary, x: float, z: float, turn: int) -> Dictionary:
	return {"x": x, "z": z, "r": float(def.get("radius", 0.0)), "hx": float(def.get("hx", 0.0)), "hz": float(def.get("hz", 0.0)), "yaw": yaw_of(turn)}


static func _gap(b: Dictionary, x: float, z: float) -> Vector2:
	var d: Vector2 = Vector2(x - float(b["x"]), z - float(b["z"]))
	var a: Vector2 = Vector2(cos(float(b["yaw"])), -sin(float(b["yaw"])))
	return Vector2(absf(d.dot(a)) - float(b["hx"]), absf(d.dot(Vector2(-a.y, a.x))) - float(b["hz"]))


static func covers(p: Dictionary, x: float, z: float) -> bool:
	if float(p["r"]) > 0.0:
		return Vector2(x - float(p["x"]), z - float(p["z"])).length() <= float(p["r"])
	var g: Vector2 = _gap(p, x, z)
	return g.x <= 0.0 and g.y <= 0.0


static func overlap(a: Dictionary, b: Dictionary) -> bool:
	var ra: float = float(a["r"])
	var rb: float = float(b["r"])
	var d: Vector2 = Vector2(float(a["x"]) - float(b["x"]), float(a["z"]) - float(b["z"]))
	if ra > 0.0 and rb > 0.0:
		return d.length() < ra + rb - TOUCH
	if ra > 0.0:
		return _gap(b, float(a["x"]), float(a["z"])).max(Vector2.ZERO).length() < ra - TOUCH
	if rb > 0.0:
		return _gap(a, float(b["x"]), float(b["z"])).max(Vector2.ZERO).length() < rb - TOUCH
	for q: Dictionary in [a, b]:
		var u: Vector2 = Vector2(cos(float(q["yaw"])), -sin(float(q["yaw"])))
		for side: Vector2 in [u, Vector2(-u.y, u.x)]:
			if absf(d.dot(side)) >= _half(a, side) + _half(b, side) - TOUCH:
				return false
	return true


static func _half(p: Dictionary, side: Vector2) -> float:
	var u: Vector2 = Vector2(cos(float(p["yaw"])), -sin(float(p["yaw"])))
	return absf(u.dot(side)) * float(p["hx"]) + absf(Vector2(-u.y, u.x).dot(side)) * float(p["hz"])


## Its corners, or points around it: the ground is level under them.
static func _edge(p: Dictionary) -> PackedVector2Array:
	var out: PackedVector2Array = PackedVector2Array()
	var at: Vector2 = Vector2(float(p["x"]), float(p["z"]))
	if float(p["r"]) > 0.0:
		for i: int in range(8):
			out.append(at + Vector2.from_angle(TAU * i / 8.0) * float(p["r"]))
		return out
	var u: Vector2 = Vector2(cos(float(p["yaw"])), -sin(float(p["yaw"])))
	for s: Vector2 in [Vector2(-1, -1), Vector2(-1, 1), Vector2(1, -1), Vector2(1, 1)]:
		out.append(at + u * s.x * float(p["hx"]) + Vector2(-u.y, u.x) * s.y * float(p["hz"]))
	return out


## The piece a small thing at this place stands on ({} = the floor). `pieces`: {uid, item, x, y, z (metres), turn}.
static func under(pieces: Array, x: float, z: float) -> Dictionary:
	var found: Dictionary = {}
	for q: Dictionary in pieces:
		var d: Dictionary = def_of(str(q["item"]))
		if str(d.get("place", "")) == "stand" and float(d.get("top", 0.0)) > 0.0 and covers(cover(d, float(q["x"]), float(q["z"]), int(q["turn"])), x, z):
			found = q
	return found


## Which piece one that is there stands on: its uid (0: the floor, or a wall).
static func stands_on(pieces: Array, q: Dictionary) -> int:
	if str(def_of(str(q["item"])).get("place", "")) != "top":
		return 0
	if q.has("on"):  # (RoomView has looked once: with many pieces it adds up)
		return int(q["on"])
	return int(under(pieces, float(q["x"]), float(q["z"])).get("uid", 0))


## The place on a wall nearest to there that has room for it: {x, z, turn}, or {} for none.
static func hang(walls: Array, def: Dictionary, x: float, z: float) -> Dictionary:
	var best: float = WALL_REACH
	var out: Dictionary = {}
	var half: float = float(def.get("hx", 0.0))
	for w: Dictionary in walls:
		var from: Vector2 = Vector2(float(w["x0"]), float(w["z0"]))
		var along: Vector2 = Vector2(float(w["x1"]), float(w["z1"])) - from
		var length: float = along.length()
		if length < 2.0 * half:
			continue
		var at: Vector2 = from + along / length * clampf((Vector2(x, z) - from).dot(along) / length, half, length - half)
		var yaw: float = float(w["yaw"])
		var off: Vector2 = Vector2(x, z) - at
		if off.dot(Vector2(-sin(yaw), -cos(yaw))) < -0.05 or off.length() >= best:
			continue
		best = off.length()
		out = {"x": at.x, "z": at.y, "turn": posmod(roundi(yaw * TURNS / TAU), TURNS)}
	return out


## Why it cannot stand there ("" = nothing speaks against it). `uid`: the piece it is now (0: a new one); what stands on that is
## no matter. `people`: where everybody is (x, z). `solid`: how many of the circles and boxes of its geometry are the room's own.
static func trouble(zone: ZoneData, solid: Vector2i, pieces: Array, item: String, x: float, z: float, turn: int, uid: int, people: PackedVector2Array) -> String:
	var def: Dictionary = def_of(item)
	var place: String = str(def.get("place", ""))
	if place == "wall":
		for q: Dictionary in pieces:
			var o: Dictionary = def_of(str(q["item"]))
			if int(q["uid"]) == uid or str(o.get("place", "")) != "wall" or int(q["turn"]) != turn:
				continue
			var mine: Dictionary = def["hang"]
			var its: Dictionary = o["hang"]
			if float(mine["foot"]) < float(its["foot"]) + float(its["tall"]) - TOUCH and float(its["foot"]) < float(mine["foot"]) + float(mine["tall"]) - TOUCH \
					and Vector2(float(q["x"]) - x, float(q["z"]) - z).length() < float(def["hx"]) + float(o["hx"]) - TOUCH:
				return "Something hangs there already."
		return ""
	var me: Dictionary = cover(def, x, z, turn)
	var edge: PackedVector2Array = _edge(me)
	var low: float = zone.geom.height(x, z)
	var high: float = low
	for e: Vector2 in edge:
		if e.x < zone.bounds.position.x or e.y < zone.bounds.position.y or e.x > zone.bounds.end.x or e.y > zone.bounds.end.y:
			return "That is outside the room."
		low = minf(low, zone.geom.height(e.x, e.y))
		high = maxf(high, zone.geom.height(e.x, e.y))
	var on: Dictionary = under(pieces, x, z) if place == "top" else {}
	if on.is_empty():
		if high - low > 0.05:
			return "The floor is not level there."
		for i: int in range(solid.y):
			var b: PackedFloat32Array = zone.geom.boxes[i]
			if overlap(me, {"x": b[0], "z": b[1], "r": 0.0, "hx": b[2], "hz": b[3], "yaw": b[4]}):
				return "There is a wall in the way."
		for i: int in range(solid.x):
			var o: PackedFloat32Array = zone.geom.circles[i]
			if overlap(me, {"x": o[0], "z": o[1], "r": o[2]}):
				return "Something stands there that has to stay."
	if place == "stand":
		for e: Dictionary in zone.doc.get("entries", []):
			if overlap(me, {"x": float(e["x"]), "z": float(e["z"]), "r": DOORWAY}):
				return "That would be in everybody's way, right inside the door."
		for p: Vector2 in people:
			if overlap(me, {"x": p.x, "z": p.y, "r": BODY}):
				return "Somebody is standing there."
	if place == "rug":
		return ""
	for q: Dictionary in pieces:
		var o: Dictionary = def_of(str(q["item"]))
		if int(q["uid"]) == uid or not str(o.get("place", "")) in ["stand", "top"]:
			continue
		var its: Dictionary = cover(o, float(q["x"]), float(q["z"]), int(q["turn"]))
		var beneath: int = stands_on(pieces, q)
		if place == "top":
			if beneath != int(on.get("uid", 0)) or int(q["uid"]) == int(on.get("uid", 0)):
				continue
		else:
			if beneath != 0:
				continue
			if bool(def.get("tuck", false)) and float(o.get("top", 0.0)) >= TABLE_HIGH and not covers(its, x, z):
				continue
			if bool(o.get("tuck", false)) and float(def.get("top", 0.0)) >= TABLE_HIGH and not covers(me, float(q["x"]), float(q["z"])):
				continue
		if overlap(me, its):
			return "Something stands there already."
	return ""
