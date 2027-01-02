// Phase 60: where a strike will land (scripts/world/strike_marks.gd): the shape's floor, a bright edge, and a fill that
// runs out from its start and reaches the far edge as the strike lands. The mesh follows the ground; the shape is cut
// here, in metres from the shape's point: at.x across, at.y along.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, shadows_disabled, blend_mix;

uniform int shape = 0;        // game/strikes.hpp StrikeShape: circle, ring, cone, line
uniform float reach = 5.0;    // metres out
uniform float width = 0.0;    // ring: safe middle; cone: half its angle, radians; line: half its width
uniform float fill = 0.0;     // 0..1
uniform float glow = 1.0;     // 1 while it is coming; the flash as it lands
uniform int kind = 0;         // Phase 85, game/strikes.hpp StrikeKind: 1 share, 2 hold: to be stood in, so it closes inward
uniform vec4 floor_color : source_color = vec4(0.93, 0.08, 0.05, 1.0);
uniform vec4 edge_color : source_color = vec4(1.0, 0.75, 0.35, 1.0);

varying vec2 at;

void vertex() {
	at = UV;
}

void fragment() {
	float r = length(at);
	float inside;  // metres in from the edge (negative: outside)
	float along;   // 0 at the start, 1 at the far edge
	if (shape == 0) {
		inside = reach - r;
		along = r / reach;
	} else if (shape == 1) {
		inside = min(reach - r, r - width);
		along = (r - width) / max(0.01, reach - width);
	} else if (shape == 2) {
		float off = width - abs(atan(at.x, at.y));
		inside = min(reach - r, off >= 1.5707 ? r : r * sin(off));
		along = r / reach;
	} else {
		inside = min(min(at.y, reach - at.y), width - abs(at.x));
		along = at.y / reach;
	}
	if (inside < 0.0) {
		discard;
	}
	if (kind != 0) {
		along = 1.0 - along;
	}
	float edge = 1.0 - smoothstep(0.12, 0.34, inside);
	if (kind != 0) {  // a second ring inside the first: told apart without its colour
		edge = max(edge, 1.0 - smoothstep(0.05, 0.14, abs(inside - reach * 0.28)));
	}
	float filled = 1.0 - step(fill, along);
	float front = filled * smoothstep(fill - 0.06, fill, along);
	ALBEDO = mix(floor_color.rgb, edge_color.rgb, clamp(edge + front * 0.6, 0.0, 1.0));
	ALPHA = clamp((0.46 + 0.18 * filled + 0.25 * front + 0.75 * edge) * glow, 0.0, 1.0);
}
