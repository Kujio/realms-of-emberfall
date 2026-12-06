// A zone line's veil (Phase 25): a shimmering curtain of light across the line, brightest at the
// ground and fading up and at both ends, its streaks drifting sideways and rippling upward. Added
// light, so it brightens what is behind it without hiding it. Set up by scripts/world/zone_builder.gd.
shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;

uniform vec3 color : source_color = vec3(0.45, 0.65, 1.0);
uniform float strength = 0.9;
// The curtain's width and height in metres (UV.x across, UV.y down from its top).
uniform float width = 20.0;
uniform float height = 5.0;

void fragment() {
	float x = UV.x * width;
	float h = (1.0 - UV.y) * height;
	float streaks = 0.55 + 0.25 * sin(x * 1.7 + TIME * 1.3 + 2.0 * sin(x * 0.37 + TIME * 0.6)) + 0.2 * sin(x * 0.63 - TIME * 0.9);
	float ripple = 0.65 + 0.35 * sin(h * 2.2 - TIME * 2.4 + x * 0.3);
	float ends = smoothstep(0.0, 3.0, x) * smoothstep(0.0, 3.0, width - x);
	float rise = (1.0 - smoothstep(0.5, height, h)) * smoothstep(0.0, 0.2, h);
	ALBEDO = color * strength * streaks * ripple * ends * rise;
}
