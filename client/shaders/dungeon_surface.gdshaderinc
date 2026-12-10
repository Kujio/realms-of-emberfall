// The dungeon surface shader's body (Phase 11), shared by dungeon.gdshader (walls and architecture, which fade
// when they stand between the camera and the player: DUNGEON_FADES) and dungeon_floor.gdshader (floors, which
// never stand in the way; with no discard in it the GPU can still skip floor it will draw over).

uniform sampler2D top_tex : repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D side_tex : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec3 top_tint : source_color = vec3(0.3, 0.27, 0.24);
uniform vec3 side_tint : source_color = vec3(0.35, 0.31, 0.29);
// Metres per texture tile.
uniform float top_scale = 4.0;
uniform float side_scale = 3.0;
uniform float roughness = 0.9;

varying vec3 world_pos;
varying vec3 world_normal;

void vertex() {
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
	if (an.y > 0.5) {
		c = top_tint * texture(top_tex, world_pos.xz / top_scale).rgb * 2.0;
	} else {
		vec2 uv = an.x > an.z ? vec2(world_pos.z, -world_pos.y) : vec2(world_pos.x, -world_pos.y);
		c = side_tint * texture(side_tex, uv / side_scale).rgb * 2.0;
	}
	ALBEDO = c * COLOR.rgb;
	ROUGHNESS = roughness;
	SPECULAR = 0.2;
}
