// Phase 71: a modelled dungeon kit's pieces under the ceiling (corbels and bosses, which vanish with it from above): the dungeon shader with the stone's texture as a grain,
// and the pieces' own paint. They fade like the walls where they stand between the camera and the player.
shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx;

#define DUNGEON_FADES
#define DUNGEON_CEILING
#define DUNGEON_KIT
#include "res://shaders/dungeon_occlude.gdshaderinc"
#include "res://shaders/dungeon_surface.gdshaderinc"
