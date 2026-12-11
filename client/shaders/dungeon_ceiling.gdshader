// Phase 32: a dungeon's ceiling slab over every room and corridor. It never stands between the follow camera
// (which keeps below it) and the player, so like the floor it has no fade; it vanishes while the camera is
// above it (dungeon_surface.gdshaderinc DUNGEON_CEILING).
shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx;

#define DUNGEON_CEILING
#include "res://shaders/dungeon_surface.gdshaderinc"
