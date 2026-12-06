// Sky (Phase 11): a gradient from the zone's sky colour to its horizon, a sun disc and glow from the
// sun light, and a layer of clouds from a tileable density map projected on a dome. No TIME: a sky
// that changes every frame re-renders its radiance every frame, which integrated graphics cannot
// spare, so the clouds hold still.
// Phase 24: the day and the weather change these uniforms in steps (world/sky_cycle.gd), never every
// frame. At night the sun light is the moon (its disc is drawn the same way, dim and blue), and the
// stars come out: a fixed field hashed from the view direction, hidden by the clouds.
shader_type sky;

uniform vec3 top_color : source_color = vec3(0.29, 0.39, 0.6);
uniform vec3 horizon_color : source_color = vec3(0.78, 0.63, 0.52);
uniform vec3 ground_color : source_color = vec3(0.2, 0.17, 0.15);
uniform sampler2D clouds_tex : repeat_enable, filter_linear_mipmap;
// 0 = clear, 1 = overcast.
uniform float cover : hint_range(0.0, 1.0) = 0.35;
uniform vec3 cloud_color : source_color = vec3(1.0, 0.98, 0.95);
uniform vec3 cloud_shade : source_color = vec3(0.6, 0.62, 0.68);
uniform float sun_size = 1.0;
// 0 = no stars (day), 1 = a clear night's full field.
uniform float stars : hint_range(0.0, 1.0) = 0.0;

float hash13(vec3 p) {
	p = fract(p * 0.1031);
	p += dot(p, p.zyx + 31.32);
	return fract((p.x + p.y) * p.z);
}

void sky() {
	vec3 d = EYEDIR;
	float up = clamp(d.y, 0.0, 1.0);
	vec3 col = mix(horizon_color, top_color, pow(up, 0.55));
	if (d.y < 0.0) {
		col = mix(horizon_color, ground_color, clamp(-d.y * 5.0, 0.0, 1.0));
	}
	float glow = 0.0;
	if (LIGHT0_ENABLED) {
		float c = max(dot(d, LIGHT0_DIRECTION), 0.0);
		// (1 - c) / size against fixed, ordered edges: no equal smoothstep edges at any size, no disc at 0.
		float disc = sun_size > 0.0 ? 1.0 - smoothstep(0.0003, 0.0006, (1.0 - c) / sun_size) : 0.0;
		glow = pow(c, 400.0) * 0.6 + pow(c, 24.0) * 0.18;
		col += LIGHT0_COLOR * (disc * 6.0 + glow) * LIGHT0_ENERGY;
	}
	if (stars > 0.0 && d.y > 0.0) {
		// One star in a few of the cells of a grid on the view direction, at a jittered point in its cell.
		vec3 p = d * 260.0;
		vec3 cell = floor(p);
		float h = hash13(cell);
		vec3 at = vec3(hash13(cell + 17.0), hash13(cell + 41.0), hash13(cell + 73.0)) * 0.6 + 0.2;
		float pt = 1.0 - smoothstep(0.0, 0.22, length(fract(p) - at));
		float lit = step(0.972, h) * pt * (0.35 + 0.65 * fract(h * 57.0));
		col += vec3(0.85, 0.9, 1.0) * lit * stars * smoothstep(0.02, 0.3, d.y) * 1.6;
	}
	if (d.y > 0.0 && cover > 0.0) {
		vec2 uv = d.xz / (d.y + 0.14) * 0.16;
		vec3 a = texture(clouds_tex, uv).rgb;
		vec3 b = texture(clouds_tex, uv * 2.7 + vec2(0.31, 0.17)).rgb;
		float dens = mix(a.r, a.g, 0.35) * 0.75 + b.r * 0.25;
		float edge = 1.0 - cover;
		float amount = smoothstep(edge - 0.08, edge + 0.22, dens);
		// High haze thickens toward overcast, so heavy cover reads as a grey lid, not blobs.
		amount = max(amount, smoothstep(0.55, 1.0, cover) * (0.55 + 0.45 * a.b));
		amount *= smoothstep(0.0, 0.18, d.y);
		vec3 cc = mix(cloud_shade, cloud_color, clamp((dens - edge) * 2.5 + 0.35, 0.0, 1.0));
		if (LIGHT0_ENABLED) {
			cc += LIGHT0_COLOR * glow * 0.6;
		}
		col = mix(col, cc, amount * 0.92);
	}
	COLOR = col;
}
