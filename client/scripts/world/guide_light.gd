## Phase 78: a soft gold ring and a thin light on the ground where the first steps lead, seen from afar and gone when they are
## done or skipped. Only looks: where it is comes from the quest guide (QuestGuide.goals), by way of the guide card.
extends Node3D

const GOLD: Color = Color(1.0, 0.8, 0.32)
const HEIGHT: float = 9.0
const FROM: float = 2.7  # above anybody's head
const NEAR: float = 7.0  # so close, the ring will do

## The zone's ground (zone_geom.gd ground(x, z)); null draws flat at 0.
var geom: RefCounted
var _ring: MeshInstance3D
var _light: MeshInstance3D
var _t: float = 0.0


func _ready() -> void:
	name = "GuideLight"
	visible = false
	_ring = MeshInstance3D.new()
	var torus: TorusMesh = TorusMesh.new()
	torus.inner_radius = 1.0
	torus.outer_radius = 1.07
	torus.rings = 40
	torus.ring_segments = 6
	_ring.mesh = torus
	_ring.scale.y = 0.25
	_ring.material_override = _glow(0.6)
	_light = MeshInstance3D.new()
	var cone: CylinderMesh = CylinderMesh.new()
	cone.top_radius = 0.0
	cone.bottom_radius = 0.07
	cone.height = HEIGHT
	cone.radial_segments = 8
	_light.mesh = cone
	_light.position.y = FROM + HEIGHT * 0.5
	_light.material_override = _glow(0.32)
	for m: MeshInstance3D in [_ring, _light]:
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(m)


static func _glow(alpha: float) -> StandardMaterial3D:
	var m: StandardMaterial3D = StandardMaterial3D.new()
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	m.albedo_color = Color(GOLD.r, GOLD.g, GOLD.b, alpha)
	return m


## A QuestGoal, or {} for none.
func point_at(goal: Dictionary) -> void:
	visible = not goal.is_empty()
	if visible:
		var x: float = float(goal["x"])
		var z: float = float(goal["z"])
		position = Vector3(x, (float(geom.call("ground", x, z)) if geom != null else 0.0) + 0.1, z)


func _process(delta: float) -> void:
	if not visible:
		return
	_t += delta
	_ring.scale = Vector3(1.0, 0.25, 1.0) * (1.0 + 0.07 * sin(_t * 2.6))
	var cam: Camera3D = get_viewport().get_camera_3d()
	_light.visible = cam == null or cam.global_position.distance_to(global_position) > NEAR + 6.0  # (the camera stands behind us)
