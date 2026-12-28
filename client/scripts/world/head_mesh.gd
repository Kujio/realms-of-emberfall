## Phase 75: the head a player chose: a face, hair, a beard and a marking in the colours they picked, on whatever body
## their people and armour give them. The parts are made by tools/gen_looks.py (data/looks/<race>_<gender>.json); what may
## be chosen, and in which order, is content/looks.json (data/looks.json). A look is one number, four bits to a choice,
## as the server keeps it (server/src/game/looks.hpp); 0 is the first of everything.
## The body's own head is cut away with its hair and beard, the parts are joined to one mesh on the same skeleton, and
## each corner points at its colour in a small strip of them: another colour is another strip, not another mesh.
extends RefCounted

const CHOICES_PATH: String = "res://data/looks.json"
const HEADS_PATH: String = "res://data/looks/%s.json"
enum {FACE, HAIR, BEARD, MARK, SKIN, HAIR_COLOUR, EYES}
const PARTS: int = 7
const LISTS: Array[String] = ["faces", "hair", "beards", "marks", "skin", "hair_colours", "eyes"]
const STRIP: int = 64  # colours in a strip
const SKIN_ROLES: Array[String] = ["skin", "dark", "lip", "lip2", "mouth"]
const HAIR_ROLES: Array[String] = ["hair0", "hair1", "hair2", "scalp", "beard", "brow"]
const LIGHTEST: float = 1.35  # a lighter lock is at most so much lighter than the colour chosen
const NEAR: float = 0.013  # two colours of a body as near as this are one (they are kept in eight bits)
const ROUGH: float = 0.85  # as the bodies are
## Kept for the next one who looks the same; past this many they are all let go at once.
const KEEP_MESHES: int = 200
const KEEP_COLOURS: int = 200
const KEEP_BODIES: int = 120

static var _choices: Dictionary = {}
static var _loaded: bool = false
static var _heads: Dictionary = {}  # people -> its file, or {} when there is none
static var _parts: Dictionary = {}  # "people|part" -> its arrays
static var _meshes: Dictionary = {}
static var _materials: Dictionary = {}
static var _skins: Dictionary = {}  # people -> Skin
static var _cut: Dictionary = {}  # model id -> its body without the head: [{arrays, material, skin: {corner: shade}}]
static var _garments: Dictionary = {}  # model id -> {a garment's node: its mesh without the bare skin that was in it}
static var _bodies: Dictionary = {}  # "model|people|skin" -> ArrayMesh


# ------------------------------------------------------------------------------ what may be chosen

static func _load() -> void:
	if _loaded:
		return
	_loaded = true
	var doc: Variant = JSON.parse_string(FileAccess.get_file_as_string(CHOICES_PATH))
	if doc is Dictionary:
		_choices = (doc as Dictionary).get("peoples", {}) as Dictionary
	if _choices.is_empty():
		push_warning("looks: %s could not be read; everyone keeps the head of their body" % CHOICES_PATH)


static func people_of(race_id: String, gender: int) -> String:
	return "%s_%s" % [race_id, "male" if gender == 1 else "female"]


static func unpack(look: int) -> Array[int]:
	var out: Array[int] = []
	for i: int in range(PARTS):
		out.append((look >> (4 * i)) & 0xF)
	return out


static func pack(parts: Array[int]) -> int:
	var out: int = 0
	for i: int in range(mini(parts.size(), PARTS)):
		out |= (parts[i] & 0xF) << (4 * i)
	return out


## How many there are to choose from of a part (LISTS' order).
static func many(people: String, part: int) -> int:
	_load()
	var p: Dictionary = _choices.get(people, {}) as Dictionary
	return int(p.get("faces", 0)) if part == FACE else (p.get(LISTS[part], []) as Array).size()


## The name of a choice, as players read it.
static func choice_name(people: String, part: int, at: int) -> String:
	if part == FACE:
		return "Face %d" % (at + 1)
	var list: Array = (_choices.get(people, {}) as Dictionary).get(LISTS[part], []) as Array
	if at < 0 or at >= list.size():
		return ""
	return str((list[at] as Array)[0 if part >= SKIN else 1])


static func choice_colour(people: String, part: int, at: int) -> Color:
	var list: Array = (_choices.get(people, {}) as Dictionary).get(LISTS[part], []) as Array
	if part < SKIN or list.is_empty():
		return Color.WHITE
	return Color.html(str((list[at if at < list.size() else 0] as Array)[1]))


## That colour as it comes out on a character (this renderer shows the models' colours a shade deeper than they are written).
static func shown_colour(people: String, part: int, at: int) -> Color:
	return choice_colour(people, part, at).srgb_to_linear()


## A look anybody of this people might have (for "Surprise me"). Colours they are born with come up more often.
static func random_look(people: String, rng: RandomNumberGenerator) -> int:
	var parts: Array[int] = []
	for i: int in range(PARTS):
		parts.append(rng.randi_range(0, maxi(0, many(people, i) - 1)))
	if rng.randf() < 0.5:
		parts[MARK] = _none(people)
	return pack(parts)


static func _none(people: String) -> int:
	var list: Array = (_choices.get(people, {}) as Dictionary).get("marks", []) as Array
	for i: int in range(list.size()):
		if str((list[i] as Array)[0]) == "none":
			return i
	return 0


# ------------------------------------------------------------------------------ the parts

static func has_heads(people: String) -> bool:
	return not _file(people).is_empty()


static func _file(people: String) -> Dictionary:
	if _heads.has(people):
		return _heads[people] as Dictionary
	_load()
	var out: Dictionary = {}
	if _choices.has(people) and FileAccess.file_exists(HEADS_PATH % people):
		var doc: Variant = JSON.parse_string(FileAccess.get_file_as_string(HEADS_PATH % people))
		if doc is Dictionary and ((doc as Dictionary).get("parts", {}) as Dictionary).has("face:0"):
			out = doc
	_heads[people] = out
	return out


static func _bytes(packed: Variant, size: int) -> PackedByteArray:
	return Marshalls.base64_to_raw(str(packed)).decompress(size, FileAccess.COMPRESSION_DEFLATE)


## A part's corners as a mesh wants them: {v, n, uv, b, w, i}; {} when there is none by that name.
static func _part(people: String, name: String) -> Dictionary:
	var key: String = people + "|" + name
	if _parts.has(key):
		return _parts[key] as Dictionary
	var out: Dictionary = {}
	var of: Variant = (_file(people).get("parts", {}) as Dictionary).get(name)
	if of is Dictionary:
		out = _unpacked(of as Dictionary, float(_file(people).get("step", 0.0001)))
	_parts[key] = out
	return out


static func _unpacked(p: Dictionary, step: float) -> Dictionary:
	var n: int = int(p["n"])
	var t: int = int(p["t"])
	var at: PackedByteArray = _bytes(p["at"], n * 6)
	var up: PackedByteArray = _bytes(p["up"], n * 3)
	var col: PackedByteArray = _bytes(p["col"], n)
	var bones: PackedByteArray = _bytes(p["bones"], n * 4)
	var shares: PackedByteArray = _bytes(p["shares"], n * 4)
	var tri: PackedByteArray = _bytes(p["tri"], t * 6)
	if at.size() != n * 6 or up.size() != n * 3 or col.size() != n or bones.size() != n * 4 or shares.size() != n * 4 or tri.size() != t * 6:
		push_warning("looks: a part could not be unpacked")
		return {}
	var v: PackedVector3Array = PackedVector3Array()
	var nn: PackedVector3Array = PackedVector3Array()
	var uv: PackedVector2Array = PackedVector2Array()
	var b: PackedInt32Array = PackedInt32Array()
	var w: PackedFloat32Array = PackedFloat32Array()
	var ix: PackedInt32Array = PackedInt32Array()
	v.resize(n)
	nn.resize(n)
	uv.resize(n)
	b.resize(n * 4)
	w.resize(n * 4)
	ix.resize(t * 3)
	for i: int in range(n):
		v[i] = Vector3(at.decode_s16(i * 6), at.decode_s16(i * 6 + 2), at.decode_s16(i * 6 + 4)) * step
		nn[i] = Vector3(up.decode_s8(i * 3), up.decode_s8(i * 3 + 1), up.decode_s8(i * 3 + 2)).normalized()
		uv[i] = Vector2((col[i] + 0.5) / STRIP, 0.5)
	for i: int in range(n * 4):
		b[i] = bones[i]
		w[i] = shares[i] / 255.0
	for i: int in range(t * 3):
		ix[i] = tri.decode_u16(i * 2)
	return {"v": v, "n": nn, "uv": uv, "b": b, "w": w, "i": ix}


## The names of the parts a look is made of.
static func part_names(people: String, look: int, hair: bool, beard: bool) -> Array[String]:
	_load()
	var c: Array[int] = unpack(look)
	var of: Dictionary = _choices.get(people, {}) as Dictionary
	var face: int = c[FACE] if c[FACE] < int(of.get("faces", 0)) else 0
	var out: Array[String] = ["face:%d" % face]
	if hair:
		out.append("hair:" + _picked(of, "hair", c[HAIR]))
	if beard:
		out.append("beard:" + _picked(of, "beards", c[BEARD]))
	out.append("mark:%d:%s" % [face, _picked(of, "marks", c[MARK])])
	return out


static func _picked(of: Dictionary, list: String, at: int) -> String:
	var l: Array = of.get(list, []) as Array
	return str((l[at if at < l.size() else 0] as Array)[0]) if not l.is_empty() else "none"


static func mesh_for(people: String, look: int, hair: bool, beard: bool) -> ArrayMesh:
	var names: Array[String] = part_names(people, look, hair, beard)
	var key: String = people + "|" + "|".join(names)
	if _meshes.has(key):
		return _meshes[key] as ArrayMesh
	var v: PackedVector3Array = PackedVector3Array()
	var n: PackedVector3Array = PackedVector3Array()
	var uv: PackedVector2Array = PackedVector2Array()
	var b: PackedInt32Array = PackedInt32Array()
	var w: PackedFloat32Array = PackedFloat32Array()
	var ix: PackedInt32Array = PackedInt32Array()
	for name: String in names:
		var p: Dictionary = _part(people, name)
		if p.is_empty():
			continue
		var first: int = v.size()
		var more: PackedInt32Array = p["i"] as PackedInt32Array
		if first > 0:
			more = more.duplicate()
			for i: int in range(more.size()):
				more[i] += first
		v.append_array(p["v"] as PackedVector3Array)
		n.append_array(p["n"] as PackedVector3Array)
		uv.append_array(p["uv"] as PackedVector2Array)
		b.append_array(p["b"] as PackedInt32Array)
		w.append_array(p["w"] as PackedFloat32Array)
		ix.append_array(more)
	var mesh: ArrayMesh = null
	if not v.is_empty():
		var a: Array = []
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX] = v
		a[Mesh.ARRAY_NORMAL] = n
		a[Mesh.ARRAY_TEX_UV] = uv
		a[Mesh.ARRAY_BONES] = b
		a[Mesh.ARRAY_WEIGHTS] = w
		a[Mesh.ARRAY_INDEX] = ix
		mesh = ArrayMesh.new()
		mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)  # (coarser ones for afar were tried: they saved no time and took 2 ms a head to make)
	if _meshes.size() >= KEEP_MESHES:
		_meshes.clear()
	_meshes[key] = mesh
	return mesh


# ------------------------------------------------------------------------------ the colours

static func _times(c: Color, by: Color, over: Color, most: float) -> Color:
	return Color(minf(1.0, c.r * minf(most, by.r / maxf(over.r, 0.002))), minf(1.0, c.g * minf(most, by.g / maxf(over.g, 0.002))),
		minf(1.0, c.b * minf(most, by.b / maxf(over.b, 0.002))))


## The colours of a head's file with those chosen in place of the ones it was made with (in linear light).
static func colours(people: String, look: int) -> PackedColorArray:
	var f: Dictionary = _file(people)
	var of: Dictionary = _choices.get(people, {}) as Dictionary
	var c: Array[int] = unpack(look)
	var made: Dictionary = {}
	for pair: Array in (f["colours"] as Array):
		if str(pair[1]) != "":
			made[str(pair[1])] = Color.html(str(pair[0])).srgb_to_linear()
	var skin: Color = choice_colour(people, SKIN, c[SKIN]).srgb_to_linear()
	var hair: Color = choice_colour(people, HAIR_COLOUR, c[HAIR_COLOUR]).srgb_to_linear()
	var eyes: Color = choice_colour(people, EYES, c[EYES]).srgb_to_linear()
	var scalp: float = float((f["scalp"] as Dictionary).get(_picked(of, "hair", c[HAIR]), 0.0))
	var jaw: float = float((f["jaw"] as Dictionary).get(_picked(of, "beards", c[BEARD]), 0.0))
	var out: PackedColorArray = PackedColorArray()
	for pair: Array in (f["colours"] as Array):
		var was: Color = Color.html(str(pair[0])).srgb_to_linear()
		var role: String = str(pair[1])
		if SKIN_ROLES.has(role):
			was = _times(skin, was, made["skin"] as Color, LIGHTEST)
		elif HAIR_ROLES.has(role):
			was = _times(hair, was, made.get("hair0", was) as Color, 1.0 if role == "brow" else LIGHTEST)
			if role == "scalp" or role == "beard":
				was = skin.lerp(was, scalp if role == "scalp" else jaw)
		elif role == "iris":
			was = eyes
		out.append(was)
	return out


static func material_for(people: String, look: int) -> StandardMaterial3D:
	# (Only what tells in the colours: the styles for how much hair shows through.)
	var c: Array[int] = unpack(look)
	var key: String = "%s|%d|%d|%d|%d|%d" % [people, c[HAIR], c[BEARD], c[SKIN], c[HAIR_COLOUR], c[EYES]]
	if _materials.has(key):
		return _materials[key] as StandardMaterial3D
	var strip: Image = Image.create_empty(STRIP, 1, false, Image.FORMAT_RGB8)
	var all: PackedColorArray = colours(people, look)
	for i: int in range(mini(all.size(), STRIP)):
		strip.set_pixel(i, 0, all[i])  # (not as sRGB: so do the colours of every model's corners come out in this renderer, a shade deeper than written)
	var m: StandardMaterial3D = StandardMaterial3D.new()
	m.albedo_texture = ImageTexture.create_from_image(strip)
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	m.roughness = ROUGH
	m.cull_mode = BaseMaterial3D.CULL_DISABLED  # (hair is a shell: at the temples one sees its inner side)
	if _materials.size() >= KEEP_COLOURS:
		_materials.clear()
	_materials[key] = m
	return m


# ------------------------------------------------------------------------------ on a body

## Takes a body's own head away and colours its skin as chosen. Call before its materials are seen to.
## Returns whether the head can be put on (wear): not where the people has none, or the body no skeleton.
static func behead(model_id: String, instance: Node3D, people: String, look: int) -> bool:
	if not has_heads(people):
		return false
	var body: MeshInstance3D = instance.find_child("body", true, false) as MeshInstance3D
	if body == null or body.mesh == null or body.skin == null or body.skeleton.is_empty():
		return false
	var c: Array[int] = unpack(look)
	var key: String = "%s|%s|%d" % [model_id, people, c[SKIN] if c[SKIN] < many(people, SKIN) else 0]
	if not _bodies.has(key):
		if _bodies.size() >= KEEP_BODIES:
			_bodies.clear()
		_bodies[key] = _headless(model_id, body, people, choice_colour(people, SKIN, c[SKIN]).srgb_to_linear())
	body.mesh = _bodies[key] as ArrayMesh
	var worn: Dictionary = _garments[model_id] as Dictionary
	for n: String in worn:
		var garment: MeshInstance3D = instance.find_child(n, true, false) as MeshInstance3D
		if garment != null:
			garment.mesh = worn[n] as ArrayMesh
	return true


static func _headless(model_id: String, body: MeshInstance3D, people: String, skin: Color) -> ArrayMesh:
	if not _cut.has(model_id):
		var tones: Array = (_file(people)["bodies"] as Dictionary).get(model_id, []) as Array
		var all: Array = _cut_body(body, _file(people), tones)
		_garments[model_id] = _bare_skin(body, _file(people), tones, all)
		_cut[model_id] = all
	var out: ArrayMesh = ArrayMesh.new()
	for s: Dictionary in (_cut[model_id] as Array):
		var arrays: Array = (s["arrays"] as Array).duplicate()
		var shades: Dictionary = s["skin"] as Dictionary
		if not shades.is_empty():
			var col: PackedColorArray = (arrays[Mesh.ARRAY_COLOR] as PackedColorArray).duplicate()
			for i: int in shades:
				var by: Color = shades[i]
				col[i] = Color(minf(1.0, skin.r * by.r), minf(1.0, skin.g * by.g), minf(1.0, skin.b * by.b))
			arrays[Mesh.ARRAY_COLOR] = col
		out.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays, [], s["lods"] as Dictionary)
		out.surface_set_material(out.get_surface_count() - 1, s["material"] as Material)
	return out


## A few outfits have skin in a garment (a neck in a tunic's opening, fingers in gloves), where it would keep its colour or take
## the garment's: it goes over to the body (`all`, as _cut_body gives it). Returns those garments' meshes without it.
static func _bare_skin(body: MeshInstance3D, f: Dictionary, tones: Array, all: Array) -> Dictionary:
	var out: Dictionary = {}
	var binds: int = body.skin.get_bind_count()
	for n: Node in body.get_parent().get_children():
		var g: MeshInstance3D = n as MeshInstance3D
		if g == null or g == body or not g.mesh is ArrayMesh or g.skin == null or g.skin.get_bind_count() != binds:
			continue
		var parts: Array = _cut_body(g, f, tones)
		if not parts.any(func(s: Dictionary) -> bool: return not (s["skin"] as Dictionary).is_empty()):
			continue
		var rest: ArrayMesh = ArrayMesh.new()
		for s: int in range(g.mesh.get_surface_count()):
			var a: Array = g.mesh.surface_get_arrays(s)
			var col: PackedColorArray = a[Mesh.ARRAY_COLOR] if a[Mesh.ARRAY_COLOR] != null else PackedColorArray()
			var ix: PackedInt32Array = a[Mesh.ARRAY_INDEX] if a[Mesh.ARRAY_INDEX] != null else PackedInt32Array(range((a[Mesh.ARRAY_VERTEX] as PackedVector3Array).size()))
			var cloth: PackedInt32Array = PackedInt32Array()
			for t: int in range(0, ix.size() - 2, 3):
				if col.is_empty() or _tone(col[ix[t]], tones) < 0:
					cloth.append_array(ix.slice(t, t + 3))
			if cloth.is_empty():
				continue
			a = _only(a, cloth)
			rest.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a, [], _coarser(a))
			rest.surface_set_material(rest.get_surface_count() - 1, g.mesh.surface_get_material(s))
		out[str(g.name)] = rest
		for s: Dictionary in parts:
			var skin: Dictionary = s["skin"] as Dictionary
			var a: Array = s["arrays"] as Array
			var bare: PackedInt32Array = PackedInt32Array()
			var ix: PackedInt32Array = a[Mesh.ARRAY_INDEX]
			for t: int in range(0, ix.size() - 2, 3):
				if skin.has(ix[t]):
					bare.append_array(ix.slice(t, t + 3))
			if not bare.is_empty():
				var shades: Dictionary = {}
				var put: PackedInt32Array = PackedInt32Array()
				a = _only(a, bare, put)
				for i: int in range(put.size()):
					if skin.has(put[i]):
						shades[i] = skin[put[i]]
				all.append({"arrays": a, "material": body.mesh.surface_get_material(0), "skin": shades, "lods": {}})
	return out


## Which of a body's skin colours this is; -1 none.
static func _tone(c: Color, tones: Array) -> int:
	for i: int in range(tones.size()):
		var t: Color = Color.html(str(tones[i])).srgb_to_linear()
		if absf(c.r - t.r) < NEAR and absf(c.g - t.g) < NEAR and absf(c.b - t.b) < NEAR:
			return i
	return -1


## What is left of a body below the cut, and which of its corners are skin (with how light each is beside the plain skin).
static func _cut_body(body: MeshInstance3D, f: Dictionary, tones: Array) -> Array:
	var sk: Skeleton3D = body.get_node_or_null(body.skeleton) as Skeleton3D
	var above: Dictionary = {}
	for i: int in range(body.skin.get_bind_count()):
		var n: String = str(body.skin.get_bind_name(i))
		if n == "" and sk != null and body.skin.get_bind_bone(i) >= 0:
			n = sk.get_bone_name(body.skin.get_bind_bone(i))
		if n == "Head" or n == "Neck":
			above[i] = true
	var of: Array[Color] = []
	for t: Variant in tones:
		of.append(Color.html(str(t)).srgb_to_linear())
	var limit: float = float(f.get("cut", 0.3)) * 3.0
	var out: Array = []
	for s: int in range(body.mesh.get_surface_count()):
		var a: Array = body.mesh.surface_get_arrays(s)
		var ix: PackedInt32Array = a[Mesh.ARRAY_INDEX] if a[Mesh.ARRAY_INDEX] != null else PackedInt32Array(range((a[Mesh.ARRAY_VERTEX] as PackedVector3Array).size()))
		var many_v: int = (a[Mesh.ARRAY_VERTEX] as PackedVector3Array).size()
		var bones: PackedInt32Array = a[Mesh.ARRAY_BONES]
		var weights: PackedFloat32Array = a[Mesh.ARRAY_WEIGHTS]
		var each: int = bones.size() / maxi(1, many_v)
		var share: PackedFloat32Array = PackedFloat32Array()
		share.resize(many_v)
		for i: int in range(many_v):
			for k: int in range(each):
				if above.has(bones[i * each + k]):
					share[i] += weights[i * each + k]
		var kept: PackedInt32Array = PackedInt32Array()
		for t: int in range(0, ix.size() - 2, 3):
			if share[ix[t]] + share[ix[t + 1]] + share[ix[t + 2]] < limit:
				kept.append(ix[t])
				kept.append(ix[t + 1])
				kept.append(ix[t + 2])
		if kept.is_empty():
			continue
		a = _only(a, kept)
		many_v = (a[Mesh.ARRAY_VERTEX] as PackedVector3Array).size()
		var skin: Dictionary = {}
		if a[Mesh.ARRAY_COLOR] != null and not of.is_empty():
			var col: PackedColorArray = a[Mesh.ARRAY_COLOR]
			for i: int in range(many_v):
				for t: Color in of:
					if absf(col[i].r - t.r) < NEAR and absf(col[i].g - t.g) < NEAR and absf(col[i].b - t.b) < NEAR:
						skin[i] = Color(t.r / maxf(of[0].r, 0.002), t.g / maxf(of[0].g, 0.002), t.b / maxf(of[0].b, 0.002))
						break
		out.append({"arrays": a, "material": body.mesh.surface_get_material(s), "skin": skin, "lods": _coarser(a)})
	return out


## A surface with these triangles and no more corners than they need: each one costs its bones, drawn or not. `were`: which
## corner of the old each of the new is.
static func _only(arrays: Array, tri: PackedInt32Array, were: PackedInt32Array = PackedInt32Array()) -> Array:
	var many_v: int = (arrays[Mesh.ARRAY_VERTEX] as PackedVector3Array).size()
	var to: PackedInt32Array = PackedInt32Array()
	to.resize(many_v)
	to.fill(-1)
	var ix: PackedInt32Array = PackedInt32Array()
	ix.resize(tri.size())
	for i: int in range(tri.size()):
		if to[tri[i]] < 0:
			to[tri[i]] = were.size()
			were.append(tri[i])
		ix[i] = to[tri[i]]
	var out: Array = []
	out.resize(Mesh.ARRAY_MAX)
	for k: int in range(Mesh.ARRAY_MAX):
		if k == Mesh.ARRAY_INDEX or arrays[k] == null:
			continue
		var of: Variant = arrays[k]
		var each: int = len(of) / many_v
		var some: Variant = of.duplicate()
		some.resize(were.size() * each)
		for i: int in range(were.size()):
			for e: int in range(each):
				some[i * each + e] = of[were[i] * each + e]
		out[k] = some
	out[Mesh.ARRAY_INDEX] = ix
	return out


## The same with fewer triangles for where it is seen small, as the importer makes them for the models themselves.
static func _coarser(arrays: Array) -> Dictionary:
	var by: ImporterMesh = ImporterMesh.new()
	by.add_surface(Mesh.PRIMITIVE_TRIANGLES, arrays)
	by.generate_lods(60.0, 25.0, [])
	var out: Dictionary = {}
	for i: int in range(by.get_surface_lod_count(0)):
		out[by.get_surface_lod_size(0, i)] = by.get_surface_lod_indices(0, i)
	return out


## Puts the chosen head on a body behead() has seen to.
static func wear(instance: Node3D, people: String, look: int, hair: bool, beard: bool) -> MeshInstance3D:
	var body: MeshInstance3D = instance.find_child("body", true, false) as MeshInstance3D
	var mesh: ArrayMesh = mesh_for(people, look, hair, beard)
	if body == null or mesh == null:
		return null
	var out: MeshInstance3D = MeshInstance3D.new()
	out.name = "ChosenHead"
	out.mesh = mesh
	out.material_override = material_for(people, look)
	out.skin = _skin_of(people)
	out.skeleton = body.skeleton
	body.get_parent().add_child(out)
	return out


## The bones a people's heads hang on, with where they were when the heads were made: a body whose neck is longer lifts
## the whole head with it.
static func _skin_of(people: String) -> Skin:
	if not _skins.has(people):
		var out: Skin = Skin.new()
		for b: Array in (_file(people)["bones"] as Array):
			out.add_named_bind(str(b[0]), Transform3D(Basis.IDENTITY, -Vector3(float(b[1]), float(b[2]), float(b[3]))))
		_skins[people] = out
	return _skins[people] as Skin


## Where headgear and masks sit on this people's heads (ArmorMesh's sockets), on a body whose head bone rests at `head_at`.
static func socket(people: String, name: String, head_at: Vector3) -> Dictionary:
	var s: Variant = (_file(people).get("sockets", {}) as Dictionary).get(name)
	if not s is Dictionary:
		return {}
	var out: Dictionary = (s as Dictionary).duplicate()
	var made: Array = (_file(people)["bones"] as Array)[0] as Array
	var by: Vector3 = head_at - Vector3(float(made[1]), float(made[2]), float(made[3]))
	var mid: Array = out["mid"] as Array
	if mid[0] is Array:  # (a ring round the head at each height)
		out["mid"] = mid.map(func(m: Array) -> Array: return [float(m[0]) + by.x, float(m[1]) + by.y, float(m[2]) + by.z])
	else:
		out["mid"] = [float(mid[0]) + by.x, float(mid[1]) + by.y, float(mid[2]) + by.z]
	return out
