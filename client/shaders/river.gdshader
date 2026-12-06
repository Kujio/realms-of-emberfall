// A river's water (Phase 25): a ribbon along the river (scripts/world/routes.gd), UV.x across it and
// UV.y metres downstream. Ripples from the water normal map stream downstream, faster mid-channel than
// near the banks, and broken foam gathers along both edges and drifts with the current. Transparent like
// the zones' still water (water.gdshader), opaque edge-on.
shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_disabled, diffuse_burley, specular_schlick_ggx;

uniform vec3 color : source_color = vec3(0.14, 0.24, 0.25);
uniform vec3 foam_color : source_color = vec3(0.86, 0.9, 0.88);
uniform float opacity : hint_range(0.0, 1.0) = 0.78;
uniform sampler2D normal_tex : hint_normal, repeat_enable, filter_linear_mipmap;
// Metres a second the surface moves downstream in mid-channel.
uniform float speed = 0.6;
// Where the water meets its banks, in UV.x from the middle (0.5 -+ edge / 2), and the river's width.
uniform float edge = 0.85;
uniform float width = 10.0;
uniform float ripple = 0.6;

void fragment() {
	// Across: 0 mid-channel, 1 at the water's edge.
	float across = abs(UV.x - 0.5) * 2.0 / max(edge, 0.01);
	float current = speed * (1.0 - 0.6 * across * across);
	vec2 p = vec2(UV.x * width / max(edge, 0.01), UV.y);
	vec2 a = texture(normal_tex, p / 6.0 - vec2(0.0, TIME * current / 6.0)).rg * 2.0 - 1.0;
	vec2 b = texture(normal_tex, p / 3.7 + vec2(0.37, 0.11) - vec2(0.0, TIME * current * 1.4 / 3.7)).rg * 2.0 - 1.0;
	vec3 n1 = vec3(a, sqrt(max(0.0, 1.0 - dot(a, a))));
	vec3 n2 = vec3(b, sqrt(max(0.0, 1.0 - dot(b, b))));
	NORMAL_MAP = normalize(n1 + n2) * 0.5 + 0.5;
	NORMAL_MAP_DEPTH = ripple;
	// Foam: a band along each bank, broken up by the ripples themselves so it streams with them.
	float streak = texture(normal_tex, p / 2.3 - vec2(0.0, TIME * current / 2.3)).r;
	float foam = smoothstep(0.8, 1.0, across + (streak - 0.5) * 0.7) * (1.0 - smoothstep(1.0, 1.2, across)) * 0.6;
	float facing = clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	float fresnel = pow(1.0 - facing, 4.0);
	ALBEDO = mix(color * (1.0 - 0.35 * fresnel), foam_color, foam * 0.75);
	ROUGHNESS = mix(0.2, 0.8, foam);
	SPECULAR = 0.12;
	ALPHA = clamp(mix(mix(opacity, 1.0, fresnel), 0.95, foam), 0.0, 1.0);
}
