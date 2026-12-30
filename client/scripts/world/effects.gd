## Spell and ability effects (Phase 9), all from res://data/effects.json (content/effects.json synced by
## tools/sync_client_content.py): casts, projectiles, impacts, heals, buffs, beams, light columns and
## novas for combat events, lasting markers for states (stunned, mezzed, rooted, fleeing, charmed), and
## the full-screen cues for our own character (ScreenCues). Effects are drawn only: the server never
## knows about them. Shapes are built from simple meshes and particles in the spell's colour, so a new
## spell needs no art: its event and school pick a look, and effects.json can override by name.
## Phase 22: signature looks per spell line (lightning strikes, falling meteors, ice shards, poison clouds),
## a ring the size of an area spell's radius where it lands, and ribbons behind a swung weapon.
## Phase 23: sprites (tools/gen_fx.py) instead of plain spheres: flames, smoke, sparks, frost and holy light
## that play through their frames once over a particle's life, glowing projectile heads, lightning bolts
## and a rune circle for area spells. An effect names its `sprite` (or "school": the school's own), and
## may give a `ramp` of colours it passes through as it lives (or "school": the school's own).
extends Node3D

const DATA_PATH: String = "res://data/effects.json"
const SPRITES_PATH: String = "res://data/fx_sprites.json"
const WeaponTrail := preload("res://scripts/world/weapon_trail.gd")
## Phase 22: events of one area cast closer together than this share one ring.
const AREA_WINDOW_MS: int = 600
const SCHOOLS: Array[String] = ["none", "magic", "fire", "cold", "poison", "disease"]
## Phase 23: where the rune sprite's outer ring sits, as a fraction of its half-width (tools/gen_fx.py).
const RUNE_EDGE: float = 0.95

## Scales particle counts (the graphics quality setting): 0.25 on Low, 1 on High.
static var density: float = 1.0

static var _data: Dictionary = {}
static var _sprites: Dictionary = {}
static var _mats: Dictionary = {}
## Effects started, by effect id (tests read it).
var played: Dictionary = {}
## Phase 32: the height of the ceiling overhead (a dungeon's, DungeonArch.ceiling_low); bolts and anything
## falling from the sky start below it. INF under the open sky.
var roof: float = INF
## Phase 22: when each (source, area spell) last drew its ring, in ms.
var _area_at: Dictionary = {}
## Phase 22: what each caster is casting (instance id -> [spell, school]), for its ring when the cast lands.
var _casting: Dictionary = {}


static func data() -> Dictionary:
	if _data.is_empty():
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(DATA_PATH))
		_data = parsed if parsed is Dictionary else {"effects": {}}
	return _data


static func effect(id: String) -> Dictionary:
	var e: Variant = (data().get("effects", {}) as Dictionary).get(id)
	return e if e is Dictionary else {}


static func school_color(school: int) -> Color:
	var sc: Dictionary = data().get("school_colors", {}) as Dictionary
	var key: String = SCHOOLS[clampi(school, 0, SCHOOLS.size() - 1)]
	return Color.html(str(sc.get(key, "#e6e0b8")))


static func color_of(e: Dictionary, school: int) -> Color:
	var c: String = str(e.get("color", "school"))
	return school_color(school) if c == "school" or not c.is_valid_html_color() else Color.html(c)


## Phase 23: the sprite sheets tools/gen_fx.py drew ({name: {file, hframes, vframes, scale, upright}}).
static func sprites() -> Dictionary:
	if _sprites.is_empty():
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(SPRITES_PATH))
		_sprites = parsed if parsed is Dictionary else {"_none": {}}
	return _sprites


## The sprite effect `e` draws with for `school` ("" for plain sparks): its own, or "school" for the
## school's (effects.json school_sprites). An unknown name draws plain sparks.
static func sprite_for(e: Dictionary, school: int) -> String:
	var s: String = str(e.get("sprite", ""))
	if s == "school":
		s = str((data().get("school_sprites", {}) as Dictionary).get(SCHOOLS[clampi(school, 0, SCHOOLS.size() - 1)], ""))
	return s if s != "" and sprites().get(s) is Dictionary and not str(s).begins_with("_") else ""


## The colours effect `e` passes through over a particle's life, or [] (its `ramp`, or "school" for the
## school's own from effects.json school_ramps).
static func ramp_for(e: Dictionary, school: int) -> Array[Color]:
	var r: Variant = e.get("ramp")
	if str(r) == "school":
		r = (data().get("school_ramps", {}) as Dictionary).get(SCHOOLS[clampi(school, 0, SCHOOLS.size() - 1)])
	var out: Array[Color] = []
	if r is Array:
		for c: Variant in r as Array:
			if str(c).is_valid_html_color():
				out.append(Color.html(str(c)))
	if out.size() < 2:
		out.clear()
	return out


## The effect id for a combat event of `ability` (a spell override's "impact", else the event's own).
## A resist always plays the resist cue: an override shows the spell taking hold.
static func impact_for(event: String, ability: String) -> String:
	var own: String = impact_override(ability) if event != "resist" else ""
	return own if own != "" else str((data().get("events", {}) as Dictionary).get(event, ""))


## What effects.json says about `ability`'s looks: its line's override (Phase 22), then its own on top.
static func override_for(ability: String) -> Dictionary:
	var out: Dictionary = {}
	var info: Dictionary = spell_info(ability)
	var line: Variant = (data().get("lines", {}) as Dictionary).get(str(info.get("line", "")))
	if line is Dictionary:
		out.merge(line as Dictionary, true)
	var own: Variant = (data().get("spells", {}) as Dictionary).get(ability)
	if own is Dictionary:
		out.merge(own as Dictionary, true)
	return out


## A spell's or ability's type, school, line and area (tools/sync_client_content.py), or {}.
static func spell_info(ability: String) -> Dictionary:
	var info: Variant = (data().get("by_name", {}) as Dictionary).get(ability)
	return info if info is Dictionary else {}


## The impact `ability` names for itself (by name or by line), or "".
static func impact_override(ability: String) -> String:
	return str(override_for(ability).get("impact", ""))


## The projectile to fly for `ability`, or "" (self-cast, a spell type that does not travel, or an area
## centred on the caster). An override may name a beam or a strike instead, or "" for nothing.
static func projectile_for(ability: String) -> String:
	var o: Dictionary = override_for(ability)
	if o.has("projectile"):
		return str(o["projectile"])
	var info: Dictionary = spell_info(ability)
	if int(info.get("radius", 0)) > 0 and int(info.get("range", 0)) == 0:
		return ""  # Phase 22: a point-blank area spell bursts out of its caster
	if (data().get("projectile_types", []) as Array).has(str(info.get("type", ""))):
		return str(data().get("projectile", ""))
	return ""


## Phase 22: an area spell's radius in metres (0 for a single target).
static func area_radius(ability: String) -> float:
	return float(spell_info(ability).get("radius", 0))


## Height of an entity's chest and of its head, from its visual's nameplate.
static func _heights(n: Node3D) -> Vector2:
	var v: Variant = n.get("visual")
	var h: float = 2.0
	if v is Node and (v as Node).has_method("nameplate_height"):
		h = float((v as Node).call("nameplate_height"))
	return Vector2(h * 0.55, h)


# ------------------------------------------------------------------------------ events

## A combat event's effect: an optional projectile or beam from `src`, then the impact on `tgt`.
## The first landing of a travelling spell flies; ticks and self-casts play in place.
func play_event(event: String, src: Node3D, tgt: Node3D, school: int, ability: String) -> void:
	if tgt == null:
		return
	var impact: String = impact_for(event, ability)
	var e: Dictionary = effect(impact)
	if e.is_empty():
		return
	var travels: bool = event in ["spell_hit", "debuff", "mez", "root", "snare", "slow", "fear", "charm", "stun"]
	if (travels or event == "resist") and src != null:  # a resisted centre target still centres the ring
		area_ring(src, tgt, school, ability)
	if src != null and src != tgt and travels and event != "stun":
		var proj: String = projectile_for(ability)
		var own: String = impact_override(ability)
		match str(effect(proj).get("kind", "")):
			"projectile":
				_projectile(proj, src, tgt, school, own)
				return
			"beam":
				_beam(proj, src, tgt, school, own)
				return
			"strike":
				_strike(proj, tgt, school, own)
				return
	if str(e.get("kind")) == "beam" and src != null and src != tgt:
		_beam(impact, src, tgt, school)
		return
	spawn(impact, tgt, school)


## Phase 22: the first landing of an area spell draws a ring its radius wide, on the caster for a
## point-blank spell and on the target otherwise (the server reports the centre target first, whether it
## takes the spell, resists or evades). world.gd also calls it for evades, which play no effect.
func area_ring(src: Node3D, tgt: Node3D, school: int, ability: String) -> void:
	var r: float = area_radius(ability)
	if r <= 0.0 or src == null or not is_instance_valid(src):
		return
	var key: String = str(src.get_instance_id()) + "|" + ability
	var now: int = Time.get_ticks_msec()
	if now - int(_area_at.get(key, -100000)) < AREA_WINDOW_MS:
		return
	for k: Variant in _area_at.keys():  # forget old casts so the table stays small
		if now - int(_area_at[k]) > AREA_WINDOW_MS:
			_area_at.erase(k)
	_area_at[key] = now
	var at: Node3D = src if int(spell_info(ability).get("range", 0)) == 0 else tgt
	var id: String = str(data().get("area", ""))
	var e: Dictionary = effect(id)
	if e.is_empty() or at == null:
		return
	played[id] = int(played.get(id, 0)) + 1
	_area(at.global_position + Vector3(0.0, 0.06, 0.0), r, e, color_of(e, school), school)


## Plays effect `id` on `at` (one-shot kinds).
func spawn(id: String, at: Node3D, school: int) -> void:
	var e: Dictionary = effect(id)
	if e.is_empty() or at == null or not is_instance_valid(at):
		return
	played[id] = int(played.get(id, 0)) + 1
	var c: Color = color_of(e, school)
	var hts: Vector2 = _heights(at)
	match str(e.get("kind")):
		"burst":
			_particles(at.global_position + Vector3(0.0, hts.x, 0.0), e, c, false, school)
		"rise":
			_particles(at.global_position + Vector3(0.0, 0.2, 0.0), e, c, true, school)
		"nova":
			_nova(at.global_position + Vector3(0.0, 0.08, 0.0), e, c)
		"column":
			_column(at.global_position, e, c, hts.y, school)
		"projectile", "beam":
			_particles(at.global_position + Vector3(0.0, hts.x, 0.0), e, c, false, school)
		"strike":
			played[id] = int(played[id]) - 1  # counted once, by _strike
			_strike(id, at, school)
		"cloud":
			_cloud(at.global_position + Vector3(0.0, hts.x, 0.0), e, c, school)
		"area":
			_area(at.global_position + Vector3(0.0, 0.06, 0.0), float(e.get("size", 3.0)), e, c, school)


## Phase 60: effect `id`'s sparks at a point on the ground (where a strike lands), with nobody to hang them on.
func burst(id: String, pos: Vector3, school: int) -> void:
	var e: Dictionary = effect(id)
	if e.is_empty():
		return
	played[id] = int(played.get(id, 0)) + 1
	_particles(pos + Vector3(0.0, 0.4, 0.0), e, color_of(e, school), false, school)


func _particles(pos: Vector3, e: Dictionary, c: Color, rising: bool, school: int = 0) -> void:
	var p: CPUParticles3D = CPUParticles3D.new()
	p.one_shot = true
	p.amount = maxi(2, int(float(e.get("count", 24)) * density))
	var life: float = float(e.get("duration", 0.9))
	p.lifetime = life
	p.explosiveness = 0.85 if not rising else 0.5
	p.direction = Vector3.UP
	p.spread = 35.0 if rising else 180.0
	p.initial_velocity_min = 1.0 if rising else 2.0
	p.initial_velocity_max = 2.2 if rising else 4.0
	p.gravity = Vector3(0.0, 1.0 if rising else -3.0, 0.0)
	if rising:
		p.emission_shape = CPUParticles3D.EMISSION_SHAPE_RING
		p.emission_ring_axis = Vector3.UP
		p.emission_ring_radius = 0.6
		p.emission_ring_inner_radius = 0.3
		p.emission_ring_height = 0.1
	var colors: Array = e.get("colors", []) as Array if e.get("colors") is Array else []
	var sprite: String = sprite_for(e, school)
	if sprite != "":
		_dress(p, sprite, float(e.get("size", 0.07)), c, ramp_for(e, school))
	elif colors.is_empty():
		_plain(p, float(e.get("size", 0.07)), c, ramp_for(e, school))
	else:
		p.mesh = _spark(float(e.get("size", 0.07)), Color.WHITE, true)
	if not colors.is_empty():  # Phase 22: each spark takes one of the colours
		p.color = Color.WHITE
		var g: Gradient = Gradient.new()
		g.interpolation_mode = Gradient.GRADIENT_INTERPOLATE_CONSTANT
		g.offsets = PackedFloat32Array()
		g.colors = PackedColorArray()
		for i: int in range(colors.size()):
			g.add_point(float(i) / float(colors.size()), Color.html(str(colors[i])) if str(colors[i]).is_valid_html_color() else c)
		p.color_initial_ramp = g
		var ramp: Array[Color] = ramp_for(e, school)
		if not ramp.is_empty():  # each spark's own colour, then the ramp over its life on top
			_ramp_onto(p, ramp)
	p.position = pos
	add_child(p)
	p.emitting = true
	p.finished.connect(p.queue_free)  # once the last particle has lived out (a fixed timer cut late ones short)


## Phase 22: puffs hanging around a target (poison, rot), or a buzzing swarm of tiny motes.
func _cloud(pos: Vector3, e: Dictionary, c: Color, school: int = 0) -> void:
	var swarm: bool = bool(e.get("swarm", false))
	var p: CPUParticles3D = CPUParticles3D.new()
	p.one_shot = true
	p.amount = maxi(3, int(float(e.get("count", 16)) * density))
	var life: float = float(e.get("duration", 1.6))
	p.lifetime = life
	p.explosiveness = 0.2 if swarm else 0.6
	p.emission_shape = CPUParticles3D.EMISSION_SHAPE_SPHERE
	p.emission_sphere_radius = 0.7
	p.direction = Vector3.UP
	p.spread = 180.0
	p.initial_velocity_min = 1.5 if swarm else 0.1
	p.initial_velocity_max = 3.0 if swarm else 0.4
	p.damping_min = 2.0 if swarm else 0.0
	p.damping_max = 4.0 if swarm else 0.2
	p.gravity = Vector3(0.0, 0.0 if swarm else 0.25, 0.0)
	var sz: float = float(e.get("size", 0.2))
	if not swarm:  # puffs swell and thin out
		var curve: Curve = Curve.new()
		curve.add_point(Vector2(0.0, 0.4))
		curve.add_point(Vector2(0.5, 1.0))
		curve.add_point(Vector2(1.0, 0.7))
		p.scale_amount_curve = curve
	var sprite: String = "" if swarm else sprite_for(e, school)
	if sprite != "":  # Phase 23: the sprite's own frames swell and thin it
		_dress(p, sprite, sz, Color(c.r, c.g, c.b, 0.8), ramp_for(e, school))
	elif not ramp_for(e, school).is_empty():
		_plain(p, sz, Color(c.r, c.g, c.b, 0.55 if not swarm else 0.95), ramp_for(e, school))
	else:
		p.mesh = _spark(sz, Color(c.r, c.g, c.b, 0.55 if not swarm else 0.95), not swarm)
	if not swarm and sprite == "" and p.color_ramp == null:
		var fade: Gradient = Gradient.new()
		fade.set_color(0, Color(1, 1, 1, 0.8))
		fade.set_color(1, Color(1, 1, 1, 0.0))
		p.color_ramp = fade
	p.position = pos
	add_child(p)
	p.emitting = true
	p.finished.connect(p.queue_free)  # once the last particle has lived out (a fixed timer cut late ones short)


## Phase 22: an area spell's ring on the ground, `radius` metres out, with motes rising off its edge.
## Phase 23: with a sprite, a turning rune circle whose outer ring is the radius.
func _area(pos: Vector3, radius: float, e: Dictionary, c: Color, school: int = 0) -> void:
	var r: float = clampf(radius, 0.5, 60.0)
	var d: float = float(e.get("duration", 1.3))
	var sprite: String = sprite_for(e, school)
	if sprite != "":
		_rune_circle(pos, r, d, sprite, c)
	else:
		_torus_ring(pos, r, d, c)
	var motes: CPUParticles3D = CPUParticles3D.new()
	motes.one_shot = true
	motes.amount = maxi(6, int(clampf(r * 6.0, 12.0, 96.0) * density))
	motes.lifetime = d
	motes.explosiveness = 0.7
	motes.emission_shape = CPUParticles3D.EMISSION_SHAPE_RING
	motes.emission_ring_axis = Vector3.UP
	motes.emission_ring_radius = r
	motes.emission_ring_inner_radius = maxf(0.0, r - 0.3)
	motes.emission_ring_height = 0.05
	motes.direction = Vector3.UP
	motes.spread = 15.0
	motes.initial_velocity_min = 0.8
	motes.initial_velocity_max = 1.8
	motes.gravity = Vector3.ZERO
	var mote_sprite: String = sprite_for({"sprite": "school"}, school)
	if mote_sprite != "":
		var no_ramp: Array[Color] = []
		_dress(motes, mote_sprite, 0.06, c.lightened(0.2), no_ramp)
	else:
		motes.mesh = _spark(0.06, c.lightened(0.2))
	motes.position = pos
	add_child(motes)
	motes.emitting = true
	motes.finished.connect(motes.queue_free)


## Phase 23: a rune circle `r` metres in radius lying on the ground, turning slowly as it fades.
func _rune_circle(pos: Vector3, r: float, d: float, sprite: String, c: Color) -> void:
	var decal: MeshInstance3D = MeshInstance3D.new()
	var plane: PlaneMesh = PlaneMesh.new()
	plane.size = Vector2.ONE * r * 2.0 / RUNE_EDGE  # the outer ring, not the sprite's edge, is the radius
	decal.mesh = plane
	var mat: StandardMaterial3D = _sprite_flat(sprite, Color(c.r, c.g, c.b, 0.0))
	decal.material_override = mat
	decal.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	decal.position = pos
	decal.scale = Vector3(0.9, 1.0, 0.9)
	decal.set_meta("area_radius", r)
	add_child(decal)
	var tw: Tween = decal.create_tween().set_parallel(true)
	tw.tween_property(decal, "scale", Vector3.ONE, d * 0.3).set_ease(Tween.EASE_OUT)
	tw.tween_property(decal, "rotation:y", 0.6, d)
	tw.tween_property(mat, "albedo_color:a", 0.7, d * 0.15)
	tw.tween_property(mat, "albedo_color:a", 0.0, d * 0.85).set_delay(d * 0.15).set_ease(Tween.EASE_IN)
	tw.chain().tween_callback(decal.queue_free)


## Phase 22: the plain ring and disc (when no rune sprite is drawn).
func _torus_ring(pos: Vector3, r: float, d: float, c: Color) -> void:
	var ring: MeshInstance3D = MeshInstance3D.new()
	var t: TorusMesh = TorusMesh.new()
	t.inner_radius = maxf(0.1, r - 0.22)
	t.outer_radius = r
	t.rings = clampi(int(r * 8.0), 24, 160)
	t.ring_segments = 5
	ring.mesh = t
	var ring_mat: StandardMaterial3D = _own_glow(c, 0.85)
	ring.material_override = ring_mat
	ring.position = pos
	ring.scale = Vector3(0.92, 0.12, 0.92)
	ring.set_meta("area_radius", r)
	add_child(ring)
	var disc: MeshInstance3D = MeshInstance3D.new()
	var cyl: CylinderMesh = CylinderMesh.new()
	cyl.top_radius = r
	cyl.bottom_radius = r
	cyl.height = 0.02
	cyl.radial_segments = clampi(int(r * 6.0), 24, 96)
	cyl.rings = 1
	disc.mesh = cyl
	var disc_mat: StandardMaterial3D = _own_glow(c, 0.16)
	disc.material_override = disc_mat
	disc.position = pos
	add_child(disc)
	var tw: Tween = ring.create_tween().set_parallel(true)
	tw.tween_property(ring, "scale", Vector3(1.0, 0.12, 1.0), d * 0.3).set_ease(Tween.EASE_OUT)
	tw.tween_property(ring_mat, "albedo_color:a", 0.0, d).set_ease(Tween.EASE_IN)
	tw.tween_property(disc_mat, "albedo_color:a", 0.0, d * 0.7)
	tw.chain().tween_callback(func() -> void:
		ring.queue_free()
		disc.queue_free())


## Phase 22: a bolt from the sky onto `tgt` (a jagged one for lightning), then its impact.
func _strike(id: String, tgt: Node3D, school: int, impact: String = "") -> void:
	var e: Dictionary = effect(id)
	if e.is_empty() or tgt == null or not is_instance_valid(tgt):
		return
	played[id] = int(played.get(id, 0)) + 1
	var c: Color = color_of(e, school)
	var w: float = float(e.get("size", 0.3))
	var foot: Vector3 = tgt.global_position
	var top: Vector3 = foot + Vector3(0.0, sky_rise(14.0, roof, foot.y), 0.0)
	var parts: Array[MeshInstance3D] = []
	var mat: StandardMaterial3D = _own_glow(c, 0.9)
	var sprite: String = sprite_for(e, school)
	if sprite != "":  # Phase 23: a drawn bolt standing over the target, flickering between its frames
		var sp: Dictionary = sprites()[sprite] as Dictionary
		var frames: int = maxi(1, int(sp.get("hframes", 1)))
		mat = _sprite_flat(sprite, Color(c.r, c.g, c.b, 1.0), BaseMaterial3D.BILLBOARD_FIXED_Y)
		mat.uv1_scale = Vector3(1.0 / float(frames), 1.0, 1.0)
		mat.uv1_offset = Vector3(float(randi() % frames) / float(frames), 0.0, 0.0)
		var quad: MeshInstance3D = MeshInstance3D.new()
		var qm: QuadMesh = QuadMesh.new()
		qm.size = Vector2(maxf(1.0, w * 24.0), top.y - foot.y)
		quad.mesh = qm
		quad.material_override = mat
		quad.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(quad)
		quad.global_position = (top + foot) * 0.5
		parts.append(quad)
		var flick: Tween = quad.create_tween()
		for k: int in range(1, 3):
			flick.tween_interval(float(e.get("duration", 0.5)) * 0.25)
			flick.tween_property(mat, "uv1_offset:x", float((randi() + k) % frames) / float(frames), 0.0)
	elif bool(e.get("jagged", false)):
		var pts: Array[Vector3] = [top]
		var n: int = 7
		for k: int in range(1, n):
			var f: float = float(k) / float(n)
			pts.append(top.lerp(foot, f) + Vector3(randf_range(-0.7, 0.7), 0.0, randf_range(-0.7, 0.7)))
		pts.append(foot)
		for k: int in range(pts.size() - 1):
			parts.append(_segment(pts[k], pts[k + 1], w, mat))
		# A fork off the middle.
		var mid: Vector3 = pts[3]
		parts.append(_segment(mid, mid + Vector3(randf_range(-2.0, 2.0), -2.5, randf_range(-2.0, 2.0)), w * 0.6, mat))
	else:
		parts.append(_segment(top, foot, w, mat))
	var d: float = float(e.get("duration", 0.5))
	var tw: Tween = parts[0].create_tween()
	tw.tween_property(mat, "albedo_color:a", 0.0, d).set_ease(Tween.EASE_IN)
	tw.tween_callback(func() -> void:
		for m: MeshInstance3D in parts:
			m.queue_free())
	_nova(foot + Vector3(0.0, 0.08, 0.0), {"size": 1.6, "duration": d}, c)
	if impact == "":
		impact = str(e.get("impact", ""))
	if impact != "":
		spawn(impact, tgt, school)


## A glowing rod from `a` to `b`, `w` thick, in `mat` (beams, strikes).
func _segment(a: Vector3, b: Vector3, w: float, mat: Material) -> MeshInstance3D:
	var m: MeshInstance3D = MeshInstance3D.new()
	var cyl: CylinderMesh = CylinderMesh.new()
	cyl.top_radius = w
	cyl.bottom_radius = w
	cyl.height = maxf(0.05, a.distance_to(b))
	cyl.radial_segments = 6
	cyl.rings = 1
	m.mesh = cyl
	m.material_override = mat
	add_child(m)
	m.global_position = (a + b) * 0.5
	var dir: Vector3 = (b - a).normalized()
	if dir != Vector3.ZERO and absf(dir.dot(Vector3.UP)) < 0.999:
		m.global_basis = Basis(Quaternion(Vector3.UP, dir))
	return m


func _nova(pos: Vector3, e: Dictionary, c: Color) -> void:
	var ring: MeshInstance3D = MeshInstance3D.new()
	var t: TorusMesh = TorusMesh.new()
	t.inner_radius = 0.85
	t.outer_radius = 1.0
	t.rings = 24
	t.ring_segments = 6
	ring.mesh = t
	var mat: StandardMaterial3D = _own_glow(c, 0.85)
	ring.material_override = mat
	ring.position = pos
	ring.scale = Vector3(0.2, 0.15, 0.2)
	add_child(ring)
	var s: float = float(e.get("size", 2.0))
	var d: float = float(e.get("duration", 0.8))
	var tw: Tween = ring.create_tween().set_parallel(true)
	tw.tween_property(ring, "scale", Vector3(s, 0.15, s), d).set_ease(Tween.EASE_OUT)
	tw.tween_property(mat, "albedo_color:a", 0.0, d)
	tw.chain().tween_callback(ring.queue_free)


func _column(pos: Vector3, e: Dictionary, c: Color, height: float, school: int = 0) -> void:
	var col: MeshInstance3D = MeshInstance3D.new()
	var cyl: CylinderMesh = CylinderMesh.new()
	var r: float = float(e.get("size", 1.0))
	cyl.top_radius = r * 0.7
	cyl.bottom_radius = r
	cyl.height = maxf(4.0, height * 2.5)
	cyl.cap_top = false
	cyl.cap_bottom = false
	col.mesh = cyl
	var mat: StandardMaterial3D = _own_glow(c, 0.0)
	col.material_override = mat
	col.position = pos + Vector3(0.0, cyl.height * 0.5, 0.0)
	add_child(col)
	var d: float = float(e.get("duration", 2.0))
	var tw: Tween = col.create_tween()
	tw.tween_property(mat, "albedo_color:a", 0.4, d * 0.25)
	tw.tween_property(mat, "albedo_color:a", 0.0, d * 0.75)
	tw.tween_callback(col.queue_free)
	_particles(pos, {"count": e.get("count", 36), "size": 0.08, "duration": d, "sprite": e.get("sprite", "")}, c, true, school)
	_nova(pos + Vector3(0.0, 0.08, 0.0), {"size": r * 2.2, "duration": d * 0.5}, c)


## Flies projectile `id` from `src` to `tgt`, then plays `impact` there (default: the projectile's own).
## Phase 22: it may fall from the sky over the target, and fly as `count` shards (the impact plays once).
func _projectile(id: String, src: Node3D, tgt: Node3D, school: int, impact: String = "") -> void:
	var e: Dictionary = effect(id)
	played[id] = int(played.get(id, 0)) + 1
	var c: Color = color_of(e, school)
	if impact == "":
		impact = str(e.get("impact", ""))
	var landed: Array[bool] = [false]  # an array: lambdas capture by value
	var whom: WeakRef = weakref(tgt)
	var land: Callable = func() -> void:
		var there: Node3D = whom.get_ref() as Node3D
		if not landed[0] and impact != "" and there != null:
			spawn(impact, there, school)
		landed[0] = true
	var sky: bool = str(e.get("from", "")) == "sky"
	var n: int = clampi(int(e.get("count", 1)), 1, 8)
	for k: int in range(n):
		var from: Vector3 = src.global_position + Vector3(0.0, _heights(src).x * 1.1, 0.0)
		if sky:
			var at: Vector3 = tgt.global_position
			from = at + Vector3(randf_range(-2.5, 2.5), sky_rise(13.0 + randf_range(0.0, 2.0), roof, at.y), randf_range(-2.5, 2.5))
		var spread: Vector3 = Vector3.ZERO if n == 1 else Vector3(randf_range(-0.35, 0.35), randf_range(-0.2, 0.2), randf_range(-0.35, 0.35))
		_fly(e, c, from + spread, tgt, float(k) * 0.08, land, school)


## Phase 32: how far above a target at height `foot` something from the sky starts: `want`, or under a roof
## 0.3 m below it, though never less than 2 m (a bolt still has to be seen to fall).
static func sky_rise(want: float, roof: float, foot: float) -> float:
	return clampf(roof - 0.3 - foot, 2.0, want)


## One projectile from `from` homing on `tgt` after `delay` seconds; `land` runs when it arrives.
func _fly(e: Dictionary, c: Color, from: Vector3, tgt: Node3D, delay: float, land: Callable, school: int = 0) -> void:
	var orb: MeshInstance3D = MeshInstance3D.new()
	var r: float = float(e.get("size", 0.22))
	var head: String = "glow" if sprites().get("glow") is Dictionary else ""
	if head != "":  # Phase 23: a glowing billboard with a bright heart
		var qm: QuadMesh = QuadMesh.new()
		qm.size = Vector2.ONE * r * 2.0 * float((sprites()[head] as Dictionary).get("scale", 3.0))
		orb.mesh = qm
		orb.material_override = _sprite_flat(head, c, BaseMaterial3D.BILLBOARD_ENABLED, true)
		var heart: MeshInstance3D = MeshInstance3D.new()
		var hm: QuadMesh = QuadMesh.new()
		hm.size = qm.size * 0.45
		heart.mesh = hm
		heart.material_override = _sprite_flat(head, c.lightened(0.65), BaseMaterial3D.BILLBOARD_ENABLED, true)
		orb.add_child(heart)
	else:
		var sp: SphereMesh = SphereMesh.new()
		sp.radius = r
		sp.height = r * 2.0
		sp.radial_segments = 10
		sp.rings = 6
		orb.mesh = sp
		orb.material_override = _glow(c)
	orb.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var trail: CPUParticles3D = CPUParticles3D.new()
	trail.amount = maxi(4, int(24.0 * density))
	trail.lifetime = 0.35
	trail.local_coords = false
	trail.spread = 180.0
	trail.initial_velocity_min = 0.1
	trail.initial_velocity_max = 0.5
	trail.gravity = Vector3.ZERO
	var sprite: String = sprite_for(e, school)
	if sprite != "":
		_dress(trail, sprite, r * 0.45, c, ramp_for(e, school))
	else:
		_plain(trail, r * 0.45, c, ramp_for(e, school))
	orb.add_child(trail)
	orb.position = from
	orb.visible = delay <= 0.0
	add_child(orb)
	var aim: float = _heights(tgt).x
	var to: Vector3 = tgt.global_position + Vector3(0.0, aim, 0.0)
	var time: float = clampf(from.distance_to(to) / float(e.get("speed", 20.0)), 0.08, 0.6)
	var tw: Tween = orb.create_tween()
	if delay > 0.0:
		tw.tween_interval(delay)
		tw.tween_callback(orb.show)
	# It homes on the target, so it lands where the impact plays even if the target moves meanwhile.
	var last: Array[Vector3] = [to]  # the target's latest point (an array: lambdas capture by value)
	var whom: WeakRef = weakref(tgt)  # (it may be gone before we land, and a lambda must not hold what is)
	tw.tween_method(func(t: float) -> void:
		var there: Node3D = whom.get_ref() as Node3D
		if there != null:
			last[0] = there.global_position + Vector3(0.0, aim, 0.0)
		orb.position = from.lerp(last[0], t), 0.0, 1.0, time)
	tw.tween_callback(func() -> void:
		land.call()
		orb.queue_free())


## A line from `src` to `tgt`, then `impact` there (default: the beam's own).
func _beam(id: String, src: Node3D, tgt: Node3D, school: int, impact: String = "") -> void:
	var e: Dictionary = effect(id)
	played[id] = int(played.get(id, 0)) + 1
	var c: Color = color_of(e, school)
	var a: Vector3 = src.global_position + Vector3(0.0, _heights(src).x, 0.0)
	var b: Vector3 = tgt.global_position + Vector3(0.0, _heights(tgt).x, 0.0)
	var mat: StandardMaterial3D = _own_glow(c, 0.85)
	var beam: MeshInstance3D = _segment(a, b, float(e.get("size", 0.08)), mat)
	var tw: Tween = beam.create_tween()
	tw.tween_property(mat, "albedo_color:a", 0.0, float(e.get("duration", 0.45)))
	tw.tween_callback(beam.queue_free)
	if impact == "":
		impact = str(e.get("impact", ""))
	if impact != "":
		spawn(impact, tgt, school)


## Phase 22: a ribbon behind the weapon `at` holds in its main hand, through one swing (gold for a crit).
func weapon_trail(at: Node3D, crit: bool) -> void:
	if at == null or not is_instance_valid(at):
		return
	var v: Variant = at if at.get("attached") is Dictionary else at.get("visual")  # an entity, or its visual itself
	if not v is Node or not (v as Node).get("attached") is Dictionary:
		return
	var holder: Variant = ((v as Node).get("attached") as Dictionary).get("main_hand")
	if not holder is Node3D or not is_instance_valid(holder):
		return
	var kind: String = "crit" if crit else "swing"
	var spec: Variant = (data().get("trails", {}) as Dictionary).get(kind)
	if not spec is Dictionary:
		return
	var tr: Node3D = WeaponTrail.make(holder as Node3D, spec as Dictionary)
	if tr == null:
		return
	played["trail_" + kind] = int(played.get("trail_" + kind, 0)) + 1
	add_child(tr)


# ------------------------------------------------------------------------------ casting and states

## Motes around a caster while a cast lasts (the spell's override, else "cast").
func cast(at: Node3D, school: int, ability: String, on: bool) -> void:
	if at == null:
		return
	var old: Node = at.get_node_or_null("FxCast")
	if old != null:
		at.remove_child(old)  # frees its name now: a cast starting this frame must be found by the next end
		old.queue_free()
	if not on:
		return
	for id_before: int in _casting.keys():  # Phase 68: whoever went in the middle of one
		if not is_instance_id_valid(id_before):
			_casting.erase(id_before)
	_casting[at.get_instance_id()] = [ability, school]
	var id: String = str(override_for(ability).get("cast", "cast"))
	var e: Dictionary = effect(id)
	if e.is_empty():
		return
	played[id] = int(played.get(id, 0)) + 1
	var p: CPUParticles3D = CPUParticles3D.new()
	p.name = "FxCast"
	p.amount = maxi(4, int(float(e.get("count", 20)) * density))
	p.lifetime = 0.8
	p.emission_shape = CPUParticles3D.EMISSION_SHAPE_RING
	p.emission_ring_axis = Vector3.UP
	p.emission_ring_radius = 0.7
	p.emission_ring_inner_radius = 0.5
	p.emission_ring_height = 0.1
	p.direction = Vector3.UP
	p.spread = 10.0
	p.initial_velocity_min = 0.8
	p.initial_velocity_max = 1.4
	p.gravity = Vector3.ZERO
	var sprite: String = sprite_for(e, school)
	if sprite != "":
		_dress(p, sprite, float(e.get("size", 0.07)), color_of(e, school).lightened(0.2), ramp_for(e, school))
	else:
		_plain(p, float(e.get("size", 0.07)), color_of(e, school).lightened(0.2), ramp_for(e, school))
	p.position = Vector3(0.0, 0.2, 0.0)
	at.add_child(p)
	p.emitting = true


## Phase 22: a cast by `at` ended (`landed` when it went off). A point-blank area spell rings its caster
## now, so one that hits nobody, or only adds threat (no combat event), still shows its reach.
func cast_ended(at: Node3D, landed: bool) -> void:
	if at == null:
		return
	var c: Variant = _casting.get(at.get_instance_id())
	_casting.erase(at.get_instance_id())
	if landed and c is Array and int(spell_info(str(c[0])).get("range", 0)) == 0:
		area_ring(at, at, int(c[1]), str(c[0]))


## Shows the lasting effect of every state in `on` ({state: bool}) on an entity, removing the rest.
func set_states(at: Node3D, on: Dictionary) -> void:
	if at == null:
		return
	var states: Dictionary = data().get("states", {}) as Dictionary
	for st: String in states.keys():
		var node_name: String = "FxState_" + st
		var have: Node = at.get_node_or_null(node_name)
		var want: bool = bool(on.get(st, false))
		if want and have == null:
			var n: Node3D = _state_node(str(states[st]), at)
			if n != null:
				n.name = node_name
				at.add_child(n)
		elif not want and have != null:
			at.remove_child(have)  # gone from lookups now, so the state can come back this frame
			have.queue_free()


func _state_node(id: String, at: Node3D) -> Node3D:
	var e: Dictionary = effect(id)
	if e.is_empty():
		return null
	played[id] = int(played.get(id, 0)) + 1
	var c: Color = color_of(e, 0)
	var s: float = float(e.get("size", 0.5))
	var root: Node3D = Node3D.new()
	var spin: Node3D = Node3D.new()
	root.add_child(spin)
	if str(e.get("kind")) == "aura":
		root.position = Vector3(0.0, 0.06, 0.0)
		var ring: MeshInstance3D = MeshInstance3D.new()
		var t: TorusMesh = TorusMesh.new()
		t.inner_radius = s * 0.85
		t.outer_radius = s
		t.rings = 20
		t.ring_segments = 5
		ring.mesh = t
		ring.material_override = _glow(c)
		ring.scale = Vector3(1.0, 0.2, 1.0)
		spin.add_child(ring)
		if str(e.get("shape", "")) == "vines":
			for k: int in range(6):
				var v: MeshInstance3D = MeshInstance3D.new()
				var cm: CylinderMesh = CylinderMesh.new()
				cm.top_radius = 0.0
				cm.bottom_radius = 0.05
				cm.height = 0.7
				cm.radial_segments = 5
				v.mesh = cm
				v.material_override = _glow(c.darkened(0.2))
				var a: float = TAU * float(k) / 6.0
				v.position = Vector3(cos(a) * s * 0.9, 0.3, sin(a) * s * 0.9)
				v.rotation = Vector3(0.0, -a, 0.35)
				spin.add_child(v)
	else:
		root.position = Vector3(0.0, _heights(at).y + 0.15, 0.0)
		var shape: String = str(e.get("shape", "stars"))
		var count: int = 3 if shape == "stars" else (6 if shape == "swirl" else 4)
		for k: int in range(count):
			var m: MeshInstance3D = MeshInstance3D.new()
			var sp: SphereMesh = SphereMesh.new()
			var r: float = 0.07 if shape != "swirl" else 0.05
			sp.radius = r
			sp.height = r * (2.0 if shape != "drops" else 3.0)
			sp.radial_segments = 6
			sp.rings = 4
			m.mesh = sp
			m.material_override = _glow(c)
			var a: float = TAU * float(k) / float(count)
			m.position = Vector3(cos(a) * s, sin(a * 2.0) * 0.05 if shape == "swirl" else 0.0, sin(a) * s)
			spin.add_child(m)
	# The spin starts once the marker is on the entity (set_states adds it after this returns).
	var period: float = 1.4 if str(e.get("kind")) == "marker" else 4.0
	spin.tree_entered.connect(func() -> void:
		var tw: Tween = spin.create_tween().set_loops()
		tw.tween_property(spin, "rotation:y", TAU, period).from(0.0), CONNECT_ONE_SHOT)
	return root


# ------------------------------------------------------------------------------ materials

static func _glow(c: Color) -> StandardMaterial3D:
	var key: String = "g:" + c.to_html()
	if not _mats.has(key):
		var m: StandardMaterial3D = StandardMaterial3D.new()
		m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		# Plain alpha blending keeps a school's colour (adding light washed bright scenes to white).
		m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		m.albedo_color = Color(c.r, c.g, c.b, 0.85)
		m.cull_mode = BaseMaterial3D.CULL_DISABLED
		_mats[key] = m
	return _mats[key] as StandardMaterial3D


## A glow material of one effect's own at opacity `a`, so that effect can fade alone. Fades go through
## the material: the Compatibility renderer ignores GeometryInstance3D.transparency (Phase 22).
static func _own_glow(c: Color, a: float) -> StandardMaterial3D:
	var m: StandardMaterial3D = _glow(c).duplicate() as StandardMaterial3D
	m.albedo_color = Color(c.r, c.g, c.b, a)
	return m


## Like _glow, but the particle's own colour tints it (colour ramps, fading puffs).
static func _glow_tinted(c: Color) -> StandardMaterial3D:
	var key: String = "t:" + c.to_html()
	if not _mats.has(key):
		var m: StandardMaterial3D = _glow(c).duplicate() as StandardMaterial3D
		m.albedo_color = c
		m.vertex_color_use_as_albedo = true
		_mats[key] = m
	return _mats[key] as StandardMaterial3D


## Phase 23: draws particles `p` with `sprite`: a camera-facing quad that plays the sprite's frames once over
## each particle's life, tinted `c` (or passing through `ramp`), turned at random unless it stands upright.
static func _dress(p: CPUParticles3D, sprite: String, size: float, c: Color, ramp: Array[Color]) -> void:
	var sp: Dictionary = sprites()[sprite] as Dictionary
	var qm: QuadMesh = QuadMesh.new()
	qm.size = Vector2.ONE * size * 2.0 * float(sp.get("scale", 3.0))
	qm.material = _sprite_particles(sprite)
	p.mesh = qm
	var frames: int = int(sp.get("hframes", 1)) * int(sp.get("vframes", 1))
	if frames > 1:
		p.anim_speed_min = 1.0  # once through the sheet over the particle's life
		p.anim_speed_max = 1.0
	if not bool(sp.get("upright", false)):
		p.angle_min = -180.0
		p.angle_max = 180.0
	p.scale_amount_min = 0.8
	p.scale_amount_max = 1.2
	if ramp.is_empty():
		p.color = c
		if frames <= 1:  # a still sprite fades out by colour
			var fade: Gradient = Gradient.new()
			fade.set_color(0, Color.WHITE)
			fade.set_color(1, Color(1, 1, 1, 0.0))
			p.color_ramp = fade
	else:
		p.color = Color(1, 1, 1, c.a)
		_ramp_onto(p, ramp)


## Phase 48: flames that keep burning (a camp's fire fed high): the flame flipbook in the fire school's colours, rising
## `height` metres from a base `radius` wide. Starts already alight.
static func flames(radius: float, height: float) -> CPUParticles3D:
	var p: CPUParticles3D = CPUParticles3D.new()
	p.amount = 22
	p.lifetime = 0.85
	p.preprocess = 0.85
	p.randomness = 0.5
	p.emission_shape = CPUParticles3D.EMISSION_SHAPE_SPHERE
	p.emission_sphere_radius = radius
	p.direction = Vector3.UP
	p.spread = 6.0
	p.gravity = Vector3.ZERO
	p.initial_velocity_min = height * 0.7
	p.initial_velocity_max = height * 1.1
	var ramp: Array[Color] = ramp_for({"ramp": "school"}, 2)
	if sprites().get("flame") is Dictionary:
		_dress(p, "flame", height * 0.14, Color.WHITE, ramp)
	else:  # (as any effect without its sprite)
		p.mesh = _spark(height * 0.1, Color(1.0, 0.6, 0.25))
	var shrink: Curve = Curve.new()
	shrink.add_point(Vector2(0.0, 0.8))
	shrink.add_point(Vector2(0.35, 1.0))
	shrink.add_point(Vector2(1.0, 0.35))
	p.scale_amount_curve = shrink
	p.set_meta("height", height)
	return p


## Phase 50: flames() made lower or higher as it burns: the same flames, as if made `radius` wide and `height` tall (their
## size was made for the height kept in their meta).
static func size_flames(p: CPUParticles3D, radius: float, height: float) -> void:
	var k: float = height / maxf(0.01, float(p.get_meta("height", height)))
	p.emission_sphere_radius = radius
	p.initial_velocity_min = height * 0.7
	p.initial_velocity_max = height * 1.1
	p.scale_amount_min = 0.8 * k
	p.scale_amount_max = 1.2 * k


## Phase 50: a thread of smoke going up from a low fire, thinning as it rises.
static func chimney_smoke() -> CPUParticles3D:
	var p: CPUParticles3D = CPUParticles3D.new()
	p.amount = 12
	p.lifetime = 6.0
	p.preprocess = 6.0
	p.randomness = 0.3
	p.emission_shape = CPUParticles3D.EMISSION_SHAPE_SPHERE
	p.emission_sphere_radius = 0.12
	p.direction = Vector3(0.12, 1.0, 0.05)
	p.spread = 4.0
	p.gravity = Vector3(0.05, 0.0, 0.02)
	p.initial_velocity_min = 0.8
	p.initial_velocity_max = 1.1
	var ramp: Array[Color] = [Color(0.75, 0.74, 0.72, 0.0), Color(0.75, 0.74, 0.72, 0.34), Color(0.8, 0.8, 0.8, 0.16), Color(0.85, 0.85, 0.85, 0.0)]
	if sprites().get("smoke") is Dictionary:
		_dress(p, "smoke", 0.16, Color.WHITE, ramp)
	else:
		p.mesh = _spark(0.12, Color.WHITE, true)
		_ramp_onto(p, ramp)
	var grow: Curve = Curve.new()
	grow.max_value = 3.0
	grow.add_point(Vector2(0.0, 0.5))
	grow.add_point(Vector2(1.0, 2.6))
	p.scale_amount_curve = grow
	return p


## Plain sparks (no sprite) for particles `p`: in colour `c`, or white and tinted by `ramp` when it has one.
func _plain(p: CPUParticles3D, size: float, c: Color, ramp: Array[Color]) -> void:
	if ramp.is_empty():
		p.mesh = _spark(size, c)
		return
	p.mesh = _spark(size, Color(1, 1, 1, c.a), true)
	p.color = Color.WHITE
	_ramp_onto(p, ramp)


## Particles `p` pass through the colours of `ramp` (2 or more) over their life.
static func _ramp_onto(p: CPUParticles3D, ramp: Array[Color]) -> void:
	var g: Gradient = Gradient.new()
	g.offsets = PackedFloat32Array()
	g.colors = PackedColorArray()
	for i: int in range(ramp.size()):
		g.add_point(float(i) / float(ramp.size() - 1), ramp[i])
	p.color_ramp = g


## The shared material for particles drawn with `sprite` (tinted by each particle's colour).
static func _sprite_particles(sprite: String) -> StandardMaterial3D:
	var key: String = "sp:" + sprite
	if not _mats.has(key):
		var sp: Dictionary = sprites()[sprite] as Dictionary
		var m: StandardMaterial3D = StandardMaterial3D.new()
		m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		m.cull_mode = BaseMaterial3D.CULL_DISABLED
		m.vertex_color_use_as_albedo = true
		m.albedo_texture = load(str(sp.get("file", ""))) as Texture2D
		m.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES
		m.particles_anim_h_frames = maxi(1, int(sp.get("hframes", 1)))
		m.particles_anim_v_frames = maxi(1, int(sp.get("vframes", 1)))
		m.particles_anim_loop = false
		_mats[key] = m
	return _mats[key] as StandardMaterial3D


## A material drawing `sprite` whole on a mesh in colour `c` (decals, bolts, projectile heads), facing
## the camera as `billboard` says. Its own unless `shared` (then cached per sprite and colour), so a fade
## on it touches nothing else.
static func _sprite_flat(sprite: String, c: Color, billboard: BaseMaterial3D.BillboardMode = BaseMaterial3D.BILLBOARD_DISABLED, shared: bool = false) -> StandardMaterial3D:
	var key: String = "sf:%s:%s:%d" % [sprite, c.to_html(), billboard]
	if shared and _mats.has(key):
		return _mats[key] as StandardMaterial3D
	var m: StandardMaterial3D = StandardMaterial3D.new()
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	m.albedo_texture = load(str((sprites()[sprite] as Dictionary).get("file", ""))) as Texture2D
	m.albedo_color = c
	m.billboard_mode = billboard
	if shared:
		_mats[key] = m
	return m


static func _spark(size: float, c: Color, tinted: bool = false) -> Mesh:
	var m: SphereMesh = SphereMesh.new()
	m.radius = size
	m.height = size * 2.0
	m.radial_segments = 6
	m.rings = 3
	m.material = _glow_tinted(c) if tinted else _glow(c)
	return m
