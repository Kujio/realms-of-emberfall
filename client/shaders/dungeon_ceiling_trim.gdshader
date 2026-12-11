// Phase 32: what hangs from a dungeon's ceiling (stone ribs, timber beams, stalactites): it fades where it
// stands between the camera and the player, as the walls do, and vanishes with the slab while the camera is
// above the ceiling.
shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx;

#define DUNGEON_FADES
#define DUNGEON_CEILING
#include "res://shaders/dungeon_occlude.gdshaderinc"
#include "res://shaders/dungeon_surface.gdshaderinc"
