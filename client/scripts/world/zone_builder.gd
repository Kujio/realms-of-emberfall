## Builds a zone's visuals from its ZoneData: sky and fog from the zone theme, then by kind
##   hub     - flat ground plus the hand-authored scene (res://zones/<id>.tscn)
##   outdoor - a terrain mesh from the hills, plus the scattered props (res://zones/props/<prop>.tscn)
##   dungeon - floor and wall tiles from the seeded layout (MultiMesh), a brazier in every room
##   test    - the Proving Flats' grid with boundary posts and rings
## and a shimmering veil at every zone line (Phase 25: with a gateway and signpost where a road leaves).
## Collision is not built here: prediction uses ZoneGeom, the same data the server collides with.
## Phase 9: lighting, ground clutter and dungeon decorations follow the zone's biome
## (EnvironmentArt), and a prop uses its biome's variant scene (<prop>__<biome>.tscn) when there is
## one, in the wilds and in the hub cities alike.
## Phase 11: the ground, water, sky and dungeon blocks are textured (Surfaces), and outdoor terrain
## reaches past the zone's edge (a skirt of hills, or a shelf sinking under the sea).
## Phase 24: a zone with a sky gets a SkyCycle ("SkyCycle"), which moves the sun and moon, the sky, fog
## and lamps through the day and the weather; it starts at midday in clear weather.
## Phase 25: roads and rivers are painted on the ground (Routes), with flowing water in each river and a
## timber bridge wherever a road crosses one.
## Phase 29: dungeons get their architecture (DungeonArch: arches, pilasters, mouldings, timber sets or rock
## buttresses, wall lights and a seal in the boss room), and corridor floors a shade darker than the rooms.
## Phase 32: dungeons get a ceiling (the slab here, what hangs from it in DungeonArch); the follow camera keeps
## below it.
extends RefCounted

const ZoneData := preload("res://scripts/world/zone_data.gd")
const DungeonGen := preload("res://scripts/world/dungeon_gen.gd")
const DungeonArch := preload("res://scripts/world/dungeon_architecture.gd")
const DelveDoors := preload("res://scripts/world/delve_doors.gd")
const HallView := preload("res://scripts/world/hall_view.gd")
const EnvironmentArt := preload("res://scripts/world/environment_art.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const SkyCycle := preload("res://scripts/world/sky_cycle.gd")
const Routes := preload("res://scripts/world/routes.gd")
const PropVariants := preload("res://scripts/world/prop_variants.gd")

const PROP_DIR: String = "res://zones/props"
const VEIL_SHADER: Shader = preload("res://shaders/zone_veil.gdshader")
const VEIL_HEIGHT: float = 5.0
const GATE_MODEL: String = "res://assets/models/emberfall_basic/zone_gate.glb"
const SIGN_MODEL: String = "res://assets/env/signpost.glb"
## The signpost stands this far right of a gate's middle (clear of its pillar, tools/gen_world.py: 3.9 m).
const SIGN_OFFSET: float = 7.5
const WALL_HEIGHT: float = 6.0

static var _prop_cache: Dictionary = {}


static func build(parent: Node3D, z: ZoneData) -> void:
	_environment(parent, z)
	match z.kind:
		"dungeon":
			_dungeon(parent, z)
		"hub":
			_flat_ground(parent, z)
			_scene(parent, z)
			_props(parent, z)
			EnvironmentArt.scatter(parent, z)
		"hall":  # Phase 77
			HallView.build(parent, z)
			_way_out(parent, z)
		"test":
			_test_ground(parent, z)
		_:
			_terrain(parent, z)
			Surfaces.add_water(parent, z)
			Routes.add_rivers(parent, z, Surfaces.block(z, "river"), Surfaces.texture("water_normal"))
			Routes.add_bridges(parent, z)
			_props(parent, z)
			EnvironmentArt.scatter(parent, z)
	_zone_lines(parent, z)
	if z.doc.get("dark", false) == true:
		_darken(parent)
	var cycle: SkyCycle = parent.get_node_or_null("SkyCycle") as SkyCycle
	if cycle != null:
		cycle.collect_lamps(parent)
		cycle.apply()


static func _environment(parent: Node3D, z: ZoneData) -> void:
	var dungeon: bool = z.kind == "dungeon" or z.kind == "hall"  # (no sky is seen from either)
	var look: Dictionary = EnvironmentArt.settings(z) if z.kind != "hall" else HallView.LIGHT
	var horizon: Color = z.color("horizon", EnvironmentArt.color_of(look.get("horizon"), Color(0.78, 0.63, 0.52)))
	var env: Environment = Environment.new()
	if dungeon:
		env.background_mode = Environment.BG_COLOR
		env.background_color = z.color("fog", Color(0.08, 0.07, 0.06))
		env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
		env.ambient_light_color = EnvironmentArt.color_of(look.get("ambient_color"), Color(0.35, 0.3, 0.28))
		env.ambient_light_energy = float(look.get("ambient", 0.6))
	else:
		# Only zones that show a sky get one: an unused sky's radiance maps are never freed.
		var sky: Sky = Sky.new()
		sky.sky_material = Surfaces.sky_material(z, horizon)
		env.background_mode = Environment.BG_SKY
		env.sky = sky
		env.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
		env.ambient_light_energy = float(look.get("ambient", 0.45))
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.fog_enabled = true
	env.fog_light_color = z.color("fog", Color(0.7, 0.6, 0.55))
	env.fog_density = float(look.get("fog_density", 0.02 if dungeon else 0.002))
	# Fog over the sky too, but not all of it, or the clouds vanish (Phase 11).
	env.fog_sky_affect = clampf(float(Surfaces.block(z, "sky").get("fog", 0.5)), 0.0, 1.0)
	var we: WorldEnvironment = WorldEnvironment.new()
	we.name = "Environment"
	we.environment = env
	parent.add_child(we)
	var sun: DirectionalLight3D = DirectionalLight3D.new()
	sun.name = "Sun"
	sun.rotation_degrees = Vector3(-float(look.get("sun_pitch", 52.0)), -35.0, 0.0)
	sun.light_energy = 0.15 if dungeon else float(look.get("sun_energy", 0.9))
	sun.light_color = EnvironmentArt.color_of(look.get("sun"), Color(1.0, 0.93, 0.82))
	sun.set_meta("casts_shadows", not dungeon)
	sun.shadow_enabled = not dungeon
	var settings: Node = Engine.get_main_loop().root.get_node_or_null("/root/Settings") if Engine.get_main_loop() is SceneTree else null
	if settings != null:
		settings.call("apply_sun", sun)
	parent.add_child(sun)
	if not dungeon:
		var cycle: SkyCycle = SkyCycle.new()
		cycle.name = "SkyCycle"
		cycle.setup(env, sun, env.sky.sky_material as ShaderMaterial, look)
		parent.add_child(cycle)


## Phase 66: a delve whose lights have gone out (or nearly): what there is to see by is what one carries (World gives us a lamp).
static func _darken(parent: Node3D) -> void:
	var env: Environment = (parent.get_node("Environment") as WorldEnvironment).environment
	env.ambient_light_energy *= 0.42
	env.fog_density = maxf(env.fog_density, 0.02) * 2.2
	env.fog_light_color = env.fog_light_color.darkened(0.6)
	env.background_color = env.background_color.darkened(0.6)
	(parent.get_node("Sun") as DirectionalLight3D).light_energy *= 0.2
	for l: Node in parent.find_children("*", "Light3D", true, false):
		if l is OmniLight3D or l is SpotLight3D:
			(l as Light3D).light_energy *= 0.35


## A plain colour (the Proving Flats' posts and rings).
static func _material(c: Color) -> StandardMaterial3D:
	var m: StandardMaterial3D = StandardMaterial3D.new()
	m.albedo_color = c
	m.roughness = 1.0
	return m


static func _flat_ground(parent: Node3D, z: ZoneData) -> void:
	var plane: PlaneMesh = PlaneMesh.new()
	plane.size = z.bounds.size
	var g: MeshInstance3D = MeshInstance3D.new()
	g.name = "Ground"
	g.mesh = plane
	g.material_override = Surfaces.ground_material(z, z.geom.base, 0.0)
	g.position = Vector3(z.bounds.get_center().x, z.geom.base, z.bounds.get_center().y)
	parent.add_child(g)


## The terrain grid's spacing: about 160 samples across the zone, but at least 4 m; a zone with rivers
## gets about 240 (at least 3.5 m), so its channels and banks are not lost between samples.
static func terrain_step(z: ZoneData) -> float:
	var size: float = maxf(z.bounds.size.x, z.bounds.size.y)
	if z.geom.rivers.is_empty():
		return maxf(4.0, size / 160.0)
	return maxf(3.5, size / 240.0)


## A height-field mesh over the zone and its skirt (Surfaces.skirt_height), textured by the biome's
## ground layers: the theme's ground low down, its high colour on the hilltops, rock on the slopes.
static func _terrain(parent: Node3D, z: ZoneData) -> void:
	var step: float = terrain_step(z)
	# Inside the bounds the samples are where they were before the skirt (Surfaces.grid_coords), so
	# the playable ground's mesh is unchanged; the skirt adds whole steps outside them (coarser ones
	# in a river zone, whose finer grid is for its channels).
	var outer: float = step if z.geom.rivers.is_empty() else step * 2.0
	var xs: PackedFloat32Array = Surfaces.grid_coords(z.bounds.position.x, z.bounds.end.x, step, outer)
	var zs: PackedFloat32Array = Surfaces.grid_coords(z.bounds.position.y, z.bounds.end.y, step, outer)
	var nx: int = xs.size()
	var nz: int = zs.size()
	var top: float = 0.01
	for h: PackedFloat32Array in z.geom.hills:
		top = maxf(top, absf(h[3]))
	# The skirt settings, read once for the whole grid.
	var w: Dictionary = Surfaces.water(z)
	var sea: Array[String] = []
	sea.assign(w.get("sea", []))
	var rise: float = float(Surfaces.block(z, "ground").get("skirt", 25.0))
	var level: float = float(w.get("level", 0.0))
	var st: SurfaceTool = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for iz: int in range(nz):
		for ix: int in range(nx):
			st.add_vertex(Vector3(xs[ix], Surfaces.skirt_height(z, xs[ix], zs[iz], rise, sea, level), zs[iz]))
	for iz: int in range(nz - 1):
		for ix: int in range(nx - 1):
			var a: int = iz * nx + ix
			st.add_index(a)
			st.add_index(a + 1)
			st.add_index(a + nx)
			st.add_index(a + 1)
			st.add_index(a + nx + 1)
			st.add_index(a + nx)
	st.generate_normals()
	var mi: MeshInstance3D = MeshInstance3D.new()
	mi.name = "Terrain"
	mi.mesh = st.commit()
	mi.material_override = Surfaces.ground_material(z, z.geom.base, top)
	parent.add_child(mi)


## The prop's scene for a biome: its variant (<prop>__<biome>.tscn) when one exists, else the prop's own.
static func _biome_prop_scene(prop: String, biome: String) -> PackedScene:
	if biome != "":
		var key: String = prop + "__" + biome
		if not _prop_cache.has(key):
			var vpath: String = PROP_DIR.path_join(key + ".tscn")
			_prop_cache[key] = load(vpath) as PackedScene if ResourceLoader.exists(vpath) else null
		if _prop_cache[key] != null:
			return _prop_cache[key] as PackedScene
	return _prop_scene(prop)


static func _prop_scene(prop: String) -> PackedScene:
	if _prop_cache.has(prop):
		return _prop_cache[prop] as PackedScene
	var path: String = PROP_DIR.path_join(prop + ".tscn")
	var ps: PackedScene = load(path) as PackedScene if ResourceLoader.exists(path) else null
	if ps == null:
		push_warning("missing prop scene %s" % path)
	_prop_cache[prop] = ps
	return ps


static func _props(parent: Node3D, z: ZoneData) -> void:
	var list: Array = z.doc.get("props", []) as Array
	if list.is_empty():
		return
	var holder: Node3D = Node3D.new()
	holder.name = "Props"
	parent.add_child(holder)
	var biome: String = EnvironmentArt.biome_of(z)
	for p: Variant in list:
		var pd: Dictionary = p as Dictionary
		var ps: PackedScene = _biome_prop_scene(str(pd.get("prop", "")), biome)
		if ps == null:
			continue
		var n: Node3D = ps.instantiate() as Node3D
		var x: float = float(pd["x"])
		var zz: float = float(pd["z"])
		n.position = Vector3(x, z.geom.height(x, zz), zz)
		n.rotation.y = float(pd.get("yaw", 0.0))
		holder.add_child(n)


static func _scene(parent: Node3D, z: ZoneData) -> void:
	var path: String = str(z.doc.get("scene", ""))
	if path == "" or not ResourceLoader.exists(path):
		if path != "":
			push_warning("zone scene %s is missing" % path)
		return
	var ps: PackedScene = load(path) as PackedScene
	if ps == null:
		return
	var n: Node = ps.instantiate()
	n.name = "Scene"
	_use_biome_props(n, EnvironmentArt.biome_of(z))
	parent.add_child(n)


## A hub scene places the shared props; swap each for its city's variant where there is one.
static func _use_biome_props(scene_root: Node, biome: String) -> void:
	var props: Node = scene_root.get_node_or_null("Props")
	if props == null or biome == "":
		return
	for child: Node in props.get_children():
		var path: String = child.scene_file_path
		if not (child is Node3D) or not path.begins_with(PROP_DIR + "/"):
			continue
		var prop: String = path.get_file().get_basename()
		var ps: PackedScene = _biome_prop_scene(prop, biome)
		if ps == null or ps.resource_path == path:
			continue
		var swap: Node3D = ps.instantiate() as Node3D
		swap.transform = (child as Node3D).transform
		swap.name = child.name
		var at: int = child.get_index()
		props.remove_child(child)
		child.free()
		props.add_child(swap)
		props.move_child(swap, at)


static func _dungeon(parent: Node3D, z: ZoneData) -> void:
	var d: DungeonGen = z.dungeon
	if d == null or d.rooms.is_empty():
		_flat_ground(parent, z)
		return
	var floors: Array[Vector3] = []
	var halls: Array[Vector3] = []  # corridor floor (Phase 29: a shade darker than the rooms')
	var walls: Array[Vector3] = []
	var plan: Dictionary = DungeonArch.plan(d)
	var room_of: PackedInt32Array = plan["room_of"]
	for iz: int in range(d.h):
		for ix: int in range(d.w):
			var c: Vector3 = Vector3(d.origin.x + (float(ix) + 0.5) * d.cell, 0.0, d.origin.y + (float(iz) + 0.5) * d.cell)
			if d.solid[iz * d.w + ix] == 0:
				if room_of[iz * d.w + ix] >= 0:
					floors.append(c)
				else:
					halls.append(c)
				continue
			# Only walls that face a floor tile are drawn.
			var edge: bool = false
			for dz: int in range(-1, 2):
				for dx: int in range(-1, 2):
					var x2: int = ix + dx
					var z2: int = iz + dz
					if x2 >= 0 and z2 >= 0 and x2 < d.w and z2 < d.h and d.solid[z2 * d.w + x2] == 0:
						edge = true
			if edge:
				walls.append(c)
	var mats: Array[ShaderMaterial] = Surfaces.dungeon_materials(z)
	var floor_mesh: BoxMesh = BoxMesh.new()
	floor_mesh.size = Vector3(d.cell, 0.2, d.cell)
	_chunked(parent, "Floor", floor_mesh, mats[0], floors, -0.1, 1.0, d)
	_chunked(parent, "Halls", floor_mesh, mats[0], halls, -0.1, 0.82, d)
	var wall_mesh: BoxMesh = BoxMesh.new()
	wall_mesh.size = Vector3(d.cell, WALL_HEIGHT, d.cell)
	_chunked(parent, "Walls", wall_mesh, mats[1], walls, WALL_HEIGHT * 0.5, 1.0, d)
	# Phase 32: a ceiling slab over every room and corridor, its underside at the walls' tops, one MultiMesh
	# per sector as for the floors (what hangs from it is DungeonArch's).
	if DungeonArch.ceiling_kind(DungeonArch.settings(z)) != "none":
		var slab: BoxMesh = BoxMesh.new()
		slab.size = Vector3(d.cell, 0.3, d.cell)
		var open: Array[Vector3] = floors + halls
		_chunked(parent, "Ceiling", slab, Surfaces.ceiling_material(z, DungeonArch.CEILING), open, DungeonArch.CEILING + 0.15, 1.0, d)
	# Phase 29: arches, pilasters, mouldings, frames, buttresses and wall lights on the same layout.
	DungeonArch.build(parent, z, d, mats[1])
	# A brazier in every room (bigger fire in the boss room) lights the way.
	var brazier: PackedScene = _biome_prop_scene("brazier", EnvironmentArt.biome_of(z))
	for i: int in range(d.rooms.size()):
		if brazier == null:
			break
		var rc: Vector2 = d.room_center(i)
		var r: Dictionary = d.rooms[i]
		var b: Node3D = brazier.instantiate() as Node3D
		# Against the room's north-west corner, out of the way of the middle.
		b.position = Vector3(d.origin.x + (float(r["x"]) + 0.8) * d.cell, 0.0, d.origin.y + (float(r["z"]) + 0.8) * d.cell)
		if i == d.boss:
			b.scale = Vector3(1.8, 1.8, 1.8)
			b.position = Vector3(rc.x, 0.0, rc.y - d.room_radius(i) * 0.8)
		parent.add_child(b)
	if d.hung:  # Phase 76
		var doors: Node3D = DelveDoors.new()
		doors.name = "DelveDoors"
		parent.add_child(doors)
		doors.call("setup", d)
	EnvironmentArt.dungeon_decor(parent, z)


## Phase 31: a dungeon's floor or walls as one MultiMesh per layout sector, under a holder named `label`.
## The Compatibility renderer lights each mesh with at most 8 lights, picked from every light that reaches
## it: one mesh across a whole dungeon took 8 of its braziers and left the other rooms' unlit. A sector is
## about one room, so each piece is reached by its own room's lights and a few of its neighbours'.
static func _chunked(parent: Node3D, label: String, mesh: Mesh, mat: Material, at: Array[Vector3], y: float, shade: float,
		d: DungeonGen) -> void:
	var holder: Node3D = Node3D.new()
	holder.name = label
	parent.add_child(holder)
	var span: float = float(d.sector) * d.cell
	var buckets: Dictionary = {}
	for p: Vector3 in at:
		var k: Vector2i = Vector2i(floori((p.x - d.origin.x) / span), floori((p.z - d.origin.y) / span))
		if not buckets.has(k):
			var fresh: Array[Vector3] = []
			buckets[k] = fresh
		(buckets[k] as Array[Vector3]).append(p)
	var keys: Array = buckets.keys()
	keys.sort()
	for k: Vector2i in keys:
		_multimesh(holder, "%s_%d_%d" % [label, k.x, k.y], mesh, mat, buckets[k] as Array[Vector3], y, shade)


static func _multimesh(parent: Node3D, label: String, mesh: Mesh, mat: Material, at: Array[Vector3], y: float, shade: float = 1.0) -> void:
	var mm: MultiMesh = MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_colors = true
	mm.mesh = mesh
	mm.instance_count = at.size()
	for i: int in range(at.size()):
		mm.set_instance_transform(i, Transform3D(Basis(), Vector3(at[i].x, y, at[i].z)))
		# Each block a shade lighter or darker than its neighbours; the texture does the rest.
		var k: float = (0.92 + 0.14 * fposmod(sin(at[i].x * 12.9898 + at[i].z * 78.233) * 43758.5453, 1.0)) * shade
		mm.set_instance_color(i, Color(k, k, k))
	var mmi: MultiMeshInstance3D = MultiMeshInstance3D.new()
	mmi.name = label
	mmi.multimesh = mm
	mmi.material_override = mat  # the dungeon shader multiplies in the instance colour
	# Phase 31: the piece's bounds as placed here (a MultiMesh keeps its instances on the GPU, and without a
	# renderer reports neither them nor its bounds); the light-budget test reads this.
	var half: Vector3 = (mesh as BoxMesh).size * 0.5 if mesh is BoxMesh else Vector3.ONE
	var box: AABB = AABB()
	for i: int in range(at.size()):
		var b: AABB = AABB(Vector3(at[i].x, y, at[i].z) - half, half * 2.0)
		box = b if i == 0 else box.merge(b)
	mmi.set_meta("bounds", box)
	parent.add_child(mmi)


static func _zone_lines(parent: Node3D, z: ZoneData) -> void:
	for l: Variant in z.zone_lines() if z.kind != "hall" else []:  # (a hall's door has its own words: _way_out)
		var ld: Dictionary = l as Dictionary
		var hx: float = float(ld.get("hx", 4.0))
		var hz: float = float(ld.get("hz", 4.0))
		var x: float = float(ld["x"])
		var zz: float = float(ld["z"])
		# Phase 25: a veil of light across the line's long side, in place of a glowing box.
		var quad: QuadMesh = QuadMesh.new()
		var across: float = maxf(hx, hz) * 2.0
		quad.size = Vector2(across, VEIL_HEIGHT)
		var mat: ShaderMaterial = ShaderMaterial.new()
		mat.shader = VEIL_SHADER
		mat.set_shader_parameter("width", across)
		mat.set_shader_parameter("height", VEIL_HEIGHT)
		var mi: MeshInstance3D = MeshInstance3D.new()
		mi.name = "ZoneLine_" + str(ld.get("id", ""))
		mi.mesh = quad
		mi.material_override = mat
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		mi.position = Vector3(x, z.geom.height(x, zz) + VEIL_HEIGHT * 0.5, zz)
		# A quad spans its local X: turn it a quarter when the line is longer along Z.
		mi.rotation.y = float(ld.get("yaw", 0.0)) + (0.0 if hx >= hz else PI * 0.5)
		mi.set_meta("to", str(ld.get("to", "")))
		parent.add_child(mi)
		# Phase 71: where a stair stands in the line (DungeonArch) the veil hangs on both its sides, not inside it.
		if z.dungeon != null and DungeonArch.stair_at(z.dungeon, DungeonArch.settings(z), ld):
			var off: Vector3 = mi.basis.z * minf(hx, hz)
			mi.position += off
			var back: MeshInstance3D = mi.duplicate() as MeshInstance3D
			back.name = "ZoneVeil_" + str(ld.get("id", ""))
			back.position -= off * 2.0
			parent.add_child(back)
		if ld.get("gate") is Dictionary:
			_gate(parent, z, ld["gate"] as Dictionary, str(ld.get("to", "")))


## Phase 77: what a hall's door says.
static func _way_out(parent: Node3D, z: ZoneData) -> void:
	for l: Dictionary in z.zone_lines():
		var words: Label3D = Label3D.new()
		words.name = "WayOut"
		words.text = "The way out"
		words.font_size = 56
		words.outline_size = 14
		words.pixel_size = 0.005
		words.modulate = Color(1.0, 0.95, 0.85)
		words.position = Vector3(float(l["x"]), 2.6, float(l["z"]))
		words.billboard = BaseMaterial3D.BILLBOARD_FIXED_Y
		words.visibility_range_begin = 5.0  # (coming in, the camera stands right under it)
		words.visibility_range_end = 22.0
		parent.add_child(words)


## Phase 25: the gateway where a road leaves an outdoor zone (its zone line's "gate": the two pillars
## tools/gen_world.py makes obstacles of), with a signpost naming where the road goes.
static func _gate(parent: Node3D, z: ZoneData, g: Dictionary, to: String) -> void:
	var x: float = float(g.get("x", 0.0))
	var zz: float = float(g.get("z", 0.0))
	var yaw: float = float(g.get("yaw", 0.0))
	var root: Node3D = Node3D.new()
	root.name = "Gate_" + to
	root.position = Vector3(x, z.geom.height(x, zz), zz)
	root.rotation.y = yaw
	parent.add_child(root)
	var arch: PackedScene = load(GATE_MODEL) as PackedScene if ResourceLoader.exists(GATE_MODEL) else null
	if arch != null:
		root.add_child(arch.instantiate())
	# The signpost stands beside the right-hand pillar, a little inside the gate (the gate's yaw points
	# into the zone), where a traveller heading out sees it before the arch.
	var post: Node3D = Node3D.new()
	post.name = "Signpost"
	post.position = Vector3(SIGN_OFFSET, 0.0, 2.0)
	root.add_child(post)
	var sign_scene: PackedScene = load(SIGN_MODEL) as PackedScene if ResourceLoader.exists(SIGN_MODEL) else null
	if sign_scene != null:
		var s: Node3D = sign_scene.instantiate() as Node3D
		s.scale = Vector3.ONE * 1.1
		post.add_child(s)
		PropVariants.dress(s, Color.WHITE, 0.0)
	var label: Label3D = Label3D.new()
	label.name = "Destination"
	label.text = "To " + zone_title(to)
	label.font_size = 64
	label.pixel_size = 0.012
	label.outline_size = 16
	label.modulate = Color(1.0, 0.95, 0.85)
	label.position = Vector3(0.0, 3.4, 0.0)
	label.billboard = BaseMaterial3D.BILLBOARD_FIXED_Y
	label.double_sided = true
	post.add_child(label)


## A zone's name from its bundled data ("Emberhold"), or its id made readable when it has none.
static func zone_title(zone_id: String) -> String:
	var path: String = ZoneData.DATA_DIR.path_join(zone_id + ".json")
	if FileAccess.file_exists(path):
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(path))
		if parsed is Dictionary and (parsed as Dictionary).get("name") is String:
			return str((parsed as Dictionary)["name"])
	return zone_id.replace("_", " ").capitalize()


## The Proving Flats: grid, boundary posts every 40 m, danger rings every 100 m, a central brazier.
static func _test_ground(parent: Node3D, z: ZoneData) -> void:
	var size: Vector2 = z.bounds.size
	var ground_y: float = z.geom.base
	var plane: PlaneMesh = PlaneMesh.new()
	plane.size = size
	var mat: StandardMaterial3D = StandardMaterial3D.new()
	mat.albedo_texture = _grid_texture()
	mat.uv1_scale = Vector3(size.x / 4.0, size.y / 4.0, 1.0)
	mat.roughness = 1.0
	mat.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	var ground: MeshInstance3D = MeshInstance3D.new()
	ground.name = "Ground"
	ground.mesh = plane
	ground.material_override = mat
	ground.position = Vector3(z.bounds.get_center().x, ground_y, z.bounds.get_center().y)
	parent.add_child(ground)
	var post_mesh: BoxMesh = BoxMesh.new()
	post_mesh.size = Vector3(0.8, 3.0, 0.8)
	var post_mat: StandardMaterial3D = _material(Color(0.35, 0.3, 0.28))
	var min_x: float = z.bounds.position.x
	var min_z: float = z.bounds.position.y
	var max_x: float = z.bounds.end.x
	var max_z: float = z.bounds.end.y
	var x: float = min_x
	while x <= max_x:
		_post(parent, post_mesh, post_mat, Vector3(x, ground_y + 1.5, min_z))
		_post(parent, post_mesh, post_mat, Vector3(x, ground_y + 1.5, max_z))
		x += 40.0
	var zz: float = min_z + 40.0
	while zz < max_z:
		_post(parent, post_mesh, post_mat, Vector3(min_x, ground_y + 1.5, zz))
		_post(parent, post_mesh, post_mat, Vector3(max_x, ground_y + 1.5, zz))
		zz += 40.0
	var ring_mat: StandardMaterial3D = _material(Color(0.55, 0.32, 0.2))
	var ring_mesh: BoxMesh = BoxMesh.new()
	ring_mesh.size = Vector3(0.4, 1.2, 0.4)
	for ring: int in range(1, 10):
		var r: float = float(ring) * 100.0
		var n: int = 12 + ring * 6
		for i: int in range(n):
			var a: float = TAU * float(i) / float(n)
			_post(parent, ring_mesh, ring_mat, Vector3(cos(a) * r, ground_y + 0.6, sin(a) * r))
	var brazier: PackedScene = _prop_scene("brazier")
	if brazier != null:
		var b: Node3D = brazier.instantiate() as Node3D
		b.position = Vector3(0.0, ground_y, -8.0)
		b.scale = Vector3(1.6, 1.6, 1.6)
		parent.add_child(b)


static func _grid_texture() -> ImageTexture:
	var size: int = 64
	var img: Image = Image.create_empty(size, size, false, Image.FORMAT_RGB8)
	img.fill(Color(0.33, 0.36, 0.27))
	for i: int in range(size):
		for w: int in range(2):
			img.set_pixel(i, w, Color(0.25, 0.27, 0.2))
			img.set_pixel(w, i, Color(0.25, 0.27, 0.2))
	img.generate_mipmaps()
	return ImageTexture.create_from_image(img)


static func _post(parent: Node3D, mesh: Mesh, mat: Material, pos: Vector3) -> void:
	var m: MeshInstance3D = MeshInstance3D.new()
	m.mesh = mesh
	m.material_override = mat
	m.position = pos
	parent.add_child(m)
