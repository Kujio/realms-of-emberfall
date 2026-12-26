// Phase 29: the light a wall light throws on the stone around it and the floor below, faked with an additive
// pool instead of a real light (the compatibility renderer lights an object by only a few lights, and the
// walls are one object for the whole dungeon). It flickers with its flame.
shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;

uniform vec3 color : source_color = vec3(1.0, 0.62, 0.3);
uniform float strength = 0.35;
uniform float haze = 0.0;  // Phase 68: per metre (a dark delve; the fog itself is off here)

varying float phase;

void vertex() {
	vec3 o = (MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
	phase = fract(sin(dot(o.xz, vec2(12.9898, 78.233))) * 43758.5453) * 6.2831;
}

void fragment() {
	float r = length(UV * 2.0 - 1.0);
	float f = pow(clamp(1.0 - r, 0.0, 1.0), 2.2);
	float flicker = 0.9 + 0.1 * sin(TIME * 9.0 + phase) * sin(TIME * 4.3 + phase * 0.7);
	ALBEDO = color * f * strength * flicker * exp(-haze * length(VERTEX));
}
