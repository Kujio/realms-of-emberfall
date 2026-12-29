// Phase 77: a guild hall (assets/halls): painted as the modelled dungeon pieces are, with the light of its own lamps in the
// paint. That light is there without any light of the scene's to bring it (HALL_BAKED), so few of those are needed.
shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx, cull_disabled;

#define DUNGEON_FADES
#define DUNGEON_KIT
#define HALL_BAKED
#include "res://shaders/dungeon_occlude.gdshaderinc"
#include "res://shaders/dungeon_surface.gdshaderinc"
