// Phase 29: a wall light's flame (client/scripts/world/dungeon_architecture.gd). Two crossed quads, uv.y 0 at
// the base and 1 at the tip; each flame sways and flickers on its own phase, taken from where it stands.
shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;

#include "res://shaders/dungeon_occlude.gdshaderinc"

uniform vec3 color : source_color = vec3(1.0, 0.62, 0.3);
uniform float strength = 1.0;
uniform float haze = 0.0;  // Phase 68: per metre (a dark delve; the fog itself is off here)

varying float phase;
varying vec3 world_pos;

void vertex() {
	vec3 o = (MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
	phase = fract(sin(dot(o.xz, vec2(12.9898, 78.233))) * 43758.5453) * 6.2831;
	float t = UV.y;
	VERTEX.x += sin(TIME * 7.0 + phase) * 0.035 * t;
	VERTEX.z += cos(TIME * 5.3 + phase) * 0.03 * t;
	world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	// Phase 31: a flame on a column that fades goes with it.
	if (occlude_drop(FRAGCOORD.xy, occlude_amount(world_pos))) {
		discard;
	}
	float y = UV.y;
	float flicker = 0.85 + 0.15 * sin(TIME * 13.0 + phase) * sin(TIME * 7.7 + phase * 1.3);
	float width = mix(0.42, 0.03, pow(y, 0.8)) * mix(0.55, 1.0, smoothstep(0.0, 0.18, y));
	float d = abs(UV.x - 0.5);
	float a = (1.0 - smoothstep(width * 0.35, width, d)) * (1.0 - smoothstep(0.55 * flicker, 1.0 * flicker, y));
	vec3 core = mix(vec3(1.0, 0.95, 0.78), color, smoothstep(0.05, 0.65, y));
	ALBEDO = core * a * 1.5 * strength * exp(-haze * length(VERTEX));
}
