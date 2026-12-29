// The dungeon surface shader's body (Phase 11), shared by dungeon.gdshader (walls and architecture, which fade
// when they stand between the camera and the player: DUNGEON_FADES) and dungeon_floor.gdshader (floors, which
// never stand in the way; with no discard in it the GPU can still skip floor it will draw over).
// Phase 32: DUNGEON_CEILING makes a ceiling version (dungeon_ceiling.gdshader for the slab,
// dungeon_ceiling_trim.gdshader for what hangs from it, which also fades): it vanishes while the camera is
// above ceiling_cut, so a view from overhead looks in from above (the follow camera keeps below it).

uniform sampler2D top_tex : repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D side_tex : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec3 top_tint : source_color = vec3(0.3, 0.27, 0.24);
uniform vec3 side_tint : source_color = vec3(0.35, 0.31, 0.29);
// Metres per texture tile.
uniform float top_scale = 4.0;
uniform float side_scale = 3.0;
uniform float roughness = 0.9;
#ifdef DUNGEON_KIT
// Phase 71: the modelled kits' pieces (DungeonKit). Their stones are modelled, so the texture (one read, side_tex's) is only
// a grain on them; where UV.x is 1 a face has a colour of its own, in COLOR, and not the stone's tint,
// and where UV.y is 1 it lights itself (a lantern's glass, an eye).
uniform float grain = 0.35;
uniform float own_light = 1.15;
#ifdef HALL_BAKED
uniform float baked = 1.5;
#endif
#endif
#ifdef DUNGEON_CEILING
// The ceiling's underside in the world (DungeonArch.CEILING).
uniform float ceiling_cut = 6.0;
#endif

varying vec3 world_pos;
varying vec3 world_normal;

void vertex() {
#ifdef DUNGEON_CEILING
	// Every vertex to one point: no triangle left to draw, and no discard to cost the GPU its early depth test.
	if (CAMERA_POSITION_WORLD.y > ceiling_cut) {
		VERTEX = vec3(0.0);
	}
#endif
	world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
}

void fragment() {
#ifdef DUNGEON_FADES
	if (occlude_drop(FRAGCOORD.xy, occlude_amount(world_pos))) {
		discard;
	}
#endif
	vec3 an = abs(world_normal);
	vec3 c;
#ifdef DUNGEON_KIT
	vec2 at = an.y > 0.5 ? world_pos.xz : (an.x > an.z ? world_pos.zy : world_pos.xy);
	c = UV.x > 0.5 ? vec3(own_light) : side_tint;
	c *= mix(1.0, texture(side_tex, at / side_scale).g * 2.0, grain);
#else
	if (an.y > 0.5) {
		c = top_tint * texture(top_tex, world_pos.xz / top_scale).rgb * 2.0;
	} else {
		vec2 uv = an.x > an.z ? vec2(world_pos.z, -world_pos.y) : vec2(world_pos.x, -world_pos.y);
		c = side_tint * texture(side_tex, uv / side_scale).rgb * 2.0;
	}
#endif
	ALBEDO = c * COLOR.rgb;
#ifdef DUNGEON_KIT
	EMISSION = COLOR.rgb * UV.y * 0.8;
#ifdef HALL_BAKED
	EMISSION += c * COLOR.rgb * baked * (1.0 - UV.y);
#endif
#endif
	ROUGHNESS = roughness;
	SPECULAR = 0.2;
}
