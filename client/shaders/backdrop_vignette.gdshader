// Darkens the backdrop's edges and corners (Phase 26, scripts/ui/backdrop.gd), and all of it by `dim`
// (the loading screen dims it under its text).
shader_type canvas_item;

uniform float strength = 0.55;
uniform float dim = 0.0;
uniform float aspect = 1.7778;

void fragment() {
	vec2 d = (UV - vec2(0.5, 0.45)) * vec2(aspect / 1.7778, 1.0);
	float v = smoothstep(0.35, 0.95, length(d) * 1.25) * strength;
	COLOR = vec4(0.0, 0.0, 0.0, clamp(v + dim * (1.0 - v), 0.0, 1.0));
}
