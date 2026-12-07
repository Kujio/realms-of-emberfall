// Phase 29: the seal inlaid in a boss room's floor: concentric rings, a ring of rune ticks and a star of lines,
// in the biome's seal colour over the floor, with an optional faint glow. uv 0..1 over a unit disc.
shader_type spatial;
render_mode blend_mix, depth_draw_never, cull_back, diffuse_burley, specular_schlick_ggx;

uniform vec3 color : source_color = vec3(0.75, 0.68, 0.55);
uniform float glow = 0.0;

float line(float v, float at, float w) {
	return 1.0 - smoothstep(w * 0.5, w, abs(v - at));
}

void fragment() {
	vec2 p = UV * 2.0 - 1.0;
	float r = length(p);
	float ang = atan(p.y, p.x);
	float m = 0.0;
	m = max(m, line(r, 0.96, 0.018));
	m = max(m, line(r, 0.9, 0.008));
	m = max(m, line(r, 0.52, 0.012));
	m = max(m, line(r, 0.18, 0.012));
	// Rune ticks between the middle and outer rings, every other one longer.
	float k = fract(ang / 6.2831853 * 36.0);
	float longer = mod(floor(ang / 6.2831853 * 36.0), 2.0);
	m = max(m, line(k, 0.5, 0.1) * step(mix(0.7, 0.62, longer), r) * step(r, mix(0.78, 0.84, longer)) * 0.8);
	// An eight-pointed star between the inner rings.
	float star = 0.0;
	for (int i = 0; i < 4; i++) {
		float a = float(i) * 0.7853982;
		vec2 dir = vec2(cos(a), sin(a));
		float dist = abs(dot(p, vec2(-dir.y, dir.x)));
		star = max(star, line(dist, 0.0, 0.01) * step(0.18, r) * step(r, 0.52));
	}
	m = max(m, star);
	float edge = 1.0 - smoothstep(0.97, 1.0, r);
	ALBEDO = color;
	ROUGHNESS = 0.45;
	METALLIC = 0.4;
	EMISSION = color * glow * m;
	ALPHA = m * edge * 0.55;
}
