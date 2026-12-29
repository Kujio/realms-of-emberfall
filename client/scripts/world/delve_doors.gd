## Phase 76: the doors that shut in a delve, at the ways into its keeper's room: two leaves in an iron frame (delve_door.glb,
## made by tools/blender/build_delve_props.py), a sign burning on them while they are shut. Only looks: the server says
## which are shut (DelveState "doors"), and what a shut one blocks is in the zone's geometry (ZoneData.shut_doors).
extends Node3D

const DungeonArch := preload("res://scripts/world/dungeon_architecture.gd")
const DungeonGen := preload("res://scripts/world/dungeon_gen.gd")
const MODEL: String = "res://assets/models/emberfall_beasts/delve_door.glb"
const DEEP: float = 0.66        # how far into the corridor they hang: behind the arch
const POST: float = 0.3         # from the corridor's wall to the hinge
const MADE_FOR: float = 8.0     # the corridor's width they were modelled for
const SECONDS: float = 2.6
const LIGHT: float = 2.4
const KEEPER_LIGHT: Color = Color(0.31, 0.88, 0.81)
const HOARD_LIGHT: Color = Color(1.0, 0.74, 0.28)

var doors: Array[Dictionary] = []  # {vault, leaves: [left, right], glow: material, light, open: 0..1, to: 0..1}


static func _dress(root: Node, glow: StandardMaterial3D) -> void:
	for n: Node in root.find_children("*", "MeshInstance3D", true, false):
		var mi: MeshInstance3D = n as MeshInstance3D
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		if str(mi.name).contains("glow"):
			mi.material_override = glow
			continue
		var m: BaseMaterial3D = mi.mesh.surface_get_material(0) as BaseMaterial3D if mi.mesh != null else null
		if m != null:
			var dup: BaseMaterial3D = m.duplicate() as BaseMaterial3D
			dup.vertex_color_use_as_albedo = true
			dup.albedo_color = Color(1.5, 1.45, 1.4)  # (oak and iron would be black in the darker places)
			mi.material_override = dup


## The named part of the model with everything under it, on its own.
static func _part(ps: PackedScene, part: String) -> Node3D:
	var out: Node3D = Node3D.new()
	var root: Node = ps.instantiate()
	for n: Node in root.find_children(part + "*", "MeshInstance3D", true, false):
		var mi: MeshInstance3D = MeshInstance3D.new()
		mi.name = str(n.name)
		mi.mesh = (n as MeshInstance3D).mesh
		out.add_child(mi)
	root.free()
	return out


func setup(d: DungeonGen) -> void:
	var ps: PackedScene = load(MODEL) as PackedScene if ResourceLoader.exists(MODEL) else null
	if ps == null:
		push_warning("no delve doors: %s" % MODEL)
		return
	for door: Dictionary in d.doors():
		var vault: bool = bool(door["vault"])
		var span: float = float(int(door["cells"])) * d.cell
		var color: Color = HOARD_LIGHT if vault else KEEPER_LIGHT
		var glow: StandardMaterial3D = StandardMaterial3D.new()
		glow.albedo_color = color.darkened(0.5)
		glow.emission_enabled = true
		glow.emission = color
		glow.emission_energy_multiplier = 1.8
		var at: Node3D = Node3D.new()
		at.name = "Hoard" if vault else "Keeper"
		at.transform = DungeonArch.across(d, door).translated_local(Vector3(0.0, 0.0, -DEEP))
		add_child(at)
		var frame: Node3D = _part(ps, "frame")
		frame.name = "Frame"
		frame.scale.x = span / MADE_FOR
		at.add_child(frame)
		var leaves: Array[Node3D] = []
		for side: float in [-1.0, 1.0]:
			var hinge: Node3D = Node3D.new()
			hinge.name = "Left" if side < 0.0 else "Right"
			hinge.position.x = side * (span * 0.5 - POST)
			var leaf: Node3D = _part(ps, "leaf")
			leaf.rotation.y = 0.0 if side < 0.0 else PI
			leaf.scale.x = (span * 0.5 - POST) / (MADE_FOR * 0.5 - POST)
			hinge.add_child(leaf)
			at.add_child(hinge)
			leaves.append(hinge)
		_dress(at, glow)
		# (Seen from both sides: a light on either.)
		var lights: Array[OmniLight3D] = []
		for z: float in [-2.2, 2.2]:
			var l: OmniLight3D = OmniLight3D.new()
			l.light_color = color
			l.light_energy = LIGHT
			l.omni_range = 8.0
			l.light_specular = 0.0
			l.position = Vector3(0.0, 2.6, z)
			at.add_child(l)
			lights.append(l)
		doors.append({"vault": vault, "leaves": leaves, "glow": glow, "lights": lights, "open": 0.0, "to": 0.0})
	set_process(false)


## Which are shut: 1 the keeper's, 2 the hoard's. `at_once`: they stood so before we came. Whether one began to open.
func set_shut(mask: int, at_once: bool = false) -> bool:
	var moved: bool = false
	for door: Dictionary in doors:
		var to: float = 0.0 if (mask & (2 if bool(door["vault"]) else 1)) != 0 else 1.0
		moved = moved or (to > float(door["to"]) and not at_once)
		door["to"] = to
		if at_once:
			door["open"] = to
		_show(door)
	set_process(not at_once)
	return moved


static func _show(door: Dictionary) -> void:
	var open: float = float(door["open"])
	var swing: float = smoothstep(0.0, 1.0, open) * PI * 0.5
	(door["leaves"][0] as Node3D).rotation.y = swing
	(door["leaves"][1] as Node3D).rotation.y = -swing
	(door["glow"] as StandardMaterial3D).emission_energy_multiplier = 1.8 * (1.0 - open)
	for l: OmniLight3D in door["lights"]:
		l.light_energy = LIGHT * (1.0 - open)
		l.visible = open < 1.0


func _process(delta: float) -> void:
	var busy: bool = false
	for door: Dictionary in doors:
		if float(door["open"]) != float(door["to"]):
			door["open"] = move_toward(float(door["open"]), float(door["to"]), delta / SECONDS)
			_show(door)
			busy = true
	if not busy:
		set_process(false)
