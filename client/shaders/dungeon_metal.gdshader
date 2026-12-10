// Phase 31: the iron of a dungeon's sconces, lanterns and bands, and its glowing crystals, fungus and embers
// (client/scripts/world/dungeon_architecture.gd), as the plain materials they were, but fading with the
// stone they hang on (dungeon_occlude.gdshaderinc).
shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx;

#include "res://shaders/dungeon_occlude.gdshaderinc"

uniform vec3 albedo : source_color = vec3(0.16, 0.14, 0.13);
uniform float metallic = 0.6;
uniform float roughness = 0.55;
uniform vec3 emission : source_color = vec3(0.0);
uniform float emission_energy = 0.0;

varying vec3 world_pos;

void vertex() {
	world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	if (occlude_drop(FRAGCOORD.xy, occlude_amount(world_pos))) {
		discard;
	}
	ALBEDO = albedo;
	METALLIC = metallic;
	ROUGHNESS = roughness;
	EMISSION = emission * emission_energy;
}
