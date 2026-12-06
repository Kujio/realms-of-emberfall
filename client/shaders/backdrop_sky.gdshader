// The backdrop's sky (Phase 26, scripts/ui/backdrop.gd): night overhead shading through violet to an
// ember glow on the horizon, a warm haze around the volcano, and stars that twinkle and fade towards the
// horizon. The silhouette layers (tools/gen_ui.py) are drawn over it.
shader_type canvas_item;

uniform vec3 top_color : source_color = vec3(0.035, 0.03, 0.085);
uniform vec3 mid_color : source_color = vec3(0.11, 0.075, 0.19);
uniform vec3 low_color : source_color = vec3(0.30, 0.13, 0.22);
uniform vec3 horizon_color : source_color = vec3(0.74, 0.32, 0.16);
uniform vec3 glow_color : source_color = vec3(1.0, 0.48, 0.2);
// Where the canvas's horizon and the volcano's crater fall, in this rect's UV (backdrop.gd sets them).
uniform float horizon_y = 0.64;
uniform vec2 glow_pos = vec2(0.73, 0.31);
uniform float aspect = 1.7778;
// Screen pixels per star cell.
uniform float star_cell = 7.0;

float hash(vec2 p) {
	return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void fragment() {
	float y = UV.y / max(horizon_y, 0.01);  // 0 at the top, 1 on the horizon
	vec3 c = mix(top_color, mid_color, smoothstep(0.0, 0.62, y));
	c = mix(c, low_color, smoothstep(0.55, 0.9, y));
	c = mix(c, horizon_color, smoothstep(0.86, 1.04, y));
	vec2 d = (UV - glow_pos) * vec2(aspect, 1.0);
	c += glow_color * (exp(-dot(d, d) * 14.0) * 0.32 + exp(-dot(d, d) * 2.5) * 0.08);
	// Stars: at most one in a cell, at a random spot, each with its own brightness and twinkle.
	vec2 g = FRAGCOORD.xy / star_cell;
	vec2 cell = floor(g);
	float h = hash(cell);
	if (h > 0.972) {
		vec2 p = vec2(hash(cell + 1.7), hash(cell + 9.2)) * 0.7 + 0.15;
		float r = length(fract(g) - p) * star_cell;
		float twinkle = 0.65 + 0.35 * sin(TIME * (0.7 + 2.3 * hash(cell + 4.1)) + h * 60.0);
		float bright = (0.35 + 0.65 * hash(cell + 2.3)) * twinkle * (1.0 - smoothstep(0.45, 0.85, y));
		c += vec3(0.85, 0.88, 1.0) * bright * (1.0 - smoothstep(0.0, 1.3, r));
	}
	COLOR = vec4(c, 1.0);
}
