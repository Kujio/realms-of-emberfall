// A band of drifting mist across the backdrop (Phase 26, scripts/ui/backdrop.gd): two layers of the
// generated cloud noise sliding past each other, strongest along band_y and fading above and below it.
shader_type canvas_item;

uniform sampler2D noise_tex : repeat_enable, filter_linear_mipmap;
uniform vec3 tint : source_color = vec3(0.5, 0.33, 0.48);
uniform float band_y = 0.62;
uniform float band_h = 0.08;
uniform float strength = 0.4;
// UV a second the mist drifts sideways.
uniform float speed = 0.006;

void fragment() {
	float a = texture(noise_tex, vec2(UV.x * 1.3 + TIME * speed, UV.y * 2.6)).r;
	float b = texture(noise_tex, vec2(UV.x * 0.8 - TIME * speed * 0.7 + 0.37, UV.y * 1.9 + 0.21)).r;
	float n = smoothstep(0.25, 0.85, a * b * 2.0);
	float d = (UV.y - band_y) / max(band_h, 0.001);
	float band = exp(-(d * d));
	COLOR = vec4(tint, clamp(band * n * strength, 0.0, 1.0));
}
