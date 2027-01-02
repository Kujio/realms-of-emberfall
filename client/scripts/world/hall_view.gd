## Phase 77: the guild hall we are in: its room (assets/halls, tools/blender/build_halls.py), the fire in it, the guild's banners
## on its walls and the trophies on its plinths. What stands where comes from the server (HallState).
extends Node3D

const ZoneData := preload("res://scripts/world/zone_data.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const Effects := preload("res://scripts/world/effects.gd")
const Crest := preload("res://scripts/ui/crest.gd")
const HALL_SHADER: Shader = preload("res://shaders/hall.gdshader")
const KIT_SHADER: Shader = preload("res://shaders/dungeon_kit.gdshader")
const DIR: String = "res://assets/halls"
const PLINTH_HIGH: float = 1.0
const PLATE_SEEN: float = 9.0  # from how far a plinth's words are read
const FOLDS: int = 8  # a banner's, across
## Each style's grain, and the cloth of those who have no crest.
const STYLES: Dictionary = {"plaster": ["timber", "#6d1f26", "#cf9c38"], "timber": ["timber", "#6d1f26", "#cf9c38"], "stone": ["blocks", "#6d1f26", "#cf9c38"], "marble": ["tiles", "#28344f", "#cf9c38"]}

## The scene's own light: little, as the room has its lamps' painted on (EnvironmentArt.settings' keys).
const LIGHT: Dictionary = {"ambient_color": "#8a7a68", "ambient": 0.85, "fog_density": 0.002}

static var _trophies: Dictionary = {}  # name -> Mesh, of trophies.glb

var row: Dictionary = {}  # the hall's, of client/data/halls.json
var state: Dictionary = {}  # the last HallState
var banners: Array[MeshInstance3D] = []
var plinths: Array[Node3D] = []


static func build(parent: Node3D, z: ZoneData) -> Node3D:
	var v: Node3D = (load("res://scripts/world/hall_view.gd") as GDScript).new() as Node3D
	v.name = "HallView"
	parent.add_child(v)
	v.call("_build", z.hall)
	return v


func _build(hall: Dictionary) -> void:
	row = hall
	var style: Array = STYLES.get(str(row.get("style", "")), STYLES["stone"]) as Array
	var path: String = str(row.get("dir", DIR)).path_join(str(row.get("id", "")) + ".glb")
	var ps: PackedScene = load(path) as PackedScene if ResourceLoader.exists(path) else null
	if ps == null:
		push_warning("hall: no %s" % path)
	else:
		var room: Node3D = ps.instantiate() as Node3D
		room.name = "Room"
		add_child(room)
		var mat: ShaderMaterial = _material(HALL_SHADER, str(style[0]))
		for n: Node in room.find_children("*", "MeshInstance3D", true, false):
			(n as MeshInstance3D).material_override = mat
			(n as MeshInstance3D).cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		for n: Node in room.find_children("*", "Node3D", true, false):
			_furnish(n as Node3D)
	var stone: ShaderMaterial = _material(KIT_SHADER, str(style[0]))
	var kinds: Dictionary = trophy_meshes()
	for p: Dictionary in row.get("plinths", []):
		var spot: Node3D = Node3D.new()
		spot.name = "Plinth%d" % (plinths.size() + 1)
		spot.position = Vector3(float(p["x"]), 0.0, float(p["z"]))
		spot.rotation.y = float(p["yaw"]) + PI  # (yaw 0 looks along -z, and what is modelled along +z)
		add_child(spot)
		var foot: MeshInstance3D = _piece(kinds.get("plinth_" + str(row.get("style", ""))) as Mesh, stone)
		foot.name = "Foot"
		spot.add_child(foot)
		plinths.append(spot)
	show_state({})


## A place the model leaves for the game: a fire's flames, a light, a banner.
func _furnish(at: Node3D) -> void:
	var n: String = str(at.name)
	if n.begins_with("Flame"):
		at.add_child(Effects.flames(0.45, 1.5))
	elif n.begins_with("Light"):
		var l: OmniLight3D = OmniLight3D.new()
		var fire: bool = n.begins_with("Light_fire")
		l.omni_range = 11.0 if fire else 15.0
		l.light_color = Color(1.0, 0.68, 0.36) if fire else Color(1.0, 0.84, 0.62)
		l.light_energy = 2.0 if fire else 1.7
		l.light_specular = 0.2
		l.shadow_enabled = false
		at.add_child(l)
	elif n.begins_with("Banner"):
		var size: PackedStringArray = n.split("_")
		if size.size() < 3:
			return
		var mi: MeshInstance3D = MeshInstance3D.new()
		mi.mesh = _cloth(float(size[1]) / 100.0, float(size[2]) / 100.0)
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		at.add_child(mi)
		banners.append(mi)


## A HallState message ({}: nothing is known yet): the guild's banners, and its trophies on their plinths.
func show_state(msg: Dictionary) -> void:
	state = msg
	var style: Array = STYLES.get(str(row.get("style", "")), STYLES["stone"]) as Array
	var tex: Texture2D = Crest.texture(int(msg.get("crest", 0)), Crest.BANNER, 2)
	if tex == null:
		tex = Crest.plain_banner(Color.html(str(style[1])), Color.html(str(style[2])))
	var cloth: StandardMaterial3D = StandardMaterial3D.new()
	cloth.albedo_texture = tex
	cloth.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR
	cloth.cull_mode = BaseMaterial3D.CULL_DISABLED
	cloth.vertex_color_use_as_albedo = true
	cloth.roughness = 0.95
	cloth.emission_enabled = true  # (the light the walls have painted on)
	cloth.emission_texture = tex
	cloth.emission_energy_multiplier = 0.22
	for b: MeshInstance3D in banners:
		b.material_override = cloth
	var on: Dictionary = {}
	for t: Dictionary in msg.get("trophies", []):
		on[int(t["place"])] = t
	for i: int in range(plinths.size()):
		_stand(plinths[i], on.get(i + 1, {}) as Dictionary)


func _stand(spot: Node3D, t: Dictionary) -> void:
	for n: String in ["Trophy", "Words"]:
		var old: Node = spot.get_node_or_null(n)
		if old != null:
			spot.remove_child(old)
			old.queue_free()
	spot.set_meta("trophy", str(t.get("id", "")))
	if t.is_empty():
		return
	var mesh: Mesh = trophy_meshes().get(str(t["id"])) as Mesh
	if mesh != null:
		var it: MeshInstance3D = _piece(mesh, _material(KIT_SHADER, "blocks"))
		it.name = "Trophy"
		it.position.y = PLINTH_HIGH
		spot.add_child(it)
	var words: Label3D = Label3D.new()
	words.name = "Words"
	words.text = "%s\nwon by %s" % [trophy_name(str(t["id"])), str(t["who"])]
	words.font_size = 44
	words.outline_size = 12
	words.pixel_size = 0.0045
	words.modulate = Color(1.0, 0.92, 0.72)
	words.billboard = BaseMaterial3D.BILLBOARD_FIXED_Y
	words.position = Vector3(0.0, PLINTH_HIGH + (mesh.get_aabb().end.y if mesh != null else 0.5) + 0.35, 0.0)
	words.visibility_range_end = PLATE_SEEN
	spot.add_child(words)


static func trophy_name(id: String) -> String:
	for t: Dictionary in Crest.doc().get("trophies", []):
		if str(t["id"]) == id:
			return str(t["name"])
	return id.replace("_", " ").capitalize()


static func trophy_meshes() -> Dictionary:
	if _trophies.is_empty():
		var ps: PackedScene = load(DIR.path_join("trophies.glb")) as PackedScene
		if ps != null:
			var root: Node = ps.instantiate()
			for n: Node in root.find_children("*", "MeshInstance3D", true, false):
				_trophies[str(n.name)] = (n as MeshInstance3D).mesh
			root.free()
	return _trophies


static func _piece(mesh: Mesh, mat: Material) -> MeshInstance3D:
	var mi: MeshInstance3D = MeshInstance3D.new()
	mi.mesh = mesh
	mi.material_override = mat
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return mi


static func _material(shader: Shader, grain: String) -> ShaderMaterial:
	var m: ShaderMaterial = ShaderMaterial.new()
	m.shader = shader
	m.set_shader_parameter("side_tex", Surfaces.texture(grain))
	m.set_shader_parameter("side_scale", 2.6)
	m.set_shader_parameter("grain", 0.3)
	return m


## A cloth that hangs from y = 0, `wide` across x, in folds: seen from +z.
static func _cloth(wide: float, long: float) -> ArrayMesh:
	var st: SurfaceTool = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var rows: int = 6
	for i: int in range(FOLDS):
		for k: int in range(rows):
			for c: Vector2i in [Vector2i(0, 0), Vector2i(1, 0), Vector2i(1, 1), Vector2i(0, 0), Vector2i(1, 1), Vector2i(0, 1)]:
				var u: float = float(i + c.x) / float(FOLDS)
				var v: float = float(k + c.y) / float(rows)
				var fold: float = sin(u * TAU * 2.0 + v * 0.8)
				st.set_uv(Vector2(u, v))
				var shade: float = 0.86 + 0.14 * cos(u * TAU * 2.0 + v * 0.8)
				st.set_color(Color(shade, shade, shade))
				st.add_vertex(Vector3((u - 0.5) * wide, -v * long, fold * 0.035 * (0.3 + v)))
	st.generate_normals()
	return st.commit()
