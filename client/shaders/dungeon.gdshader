// Dungeon walls and floors (Phase 11): the seeded layout's floor and wall blocks (MultiMesh boxes),
// textured by world position: the top face from top_tex, the side faces from side_tex, each a detail
// map over a theme colour. The instance colour shades each block a little. Phase 31: this is the walls' and
// architecture's version, which fades whatever stands between the camera and the player
// (dungeon_occlude.gdshaderinc); floors use dungeon_floor.gdshader.
shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx;

#define DUNGEON_FADES
#include "res://shaders/dungeon_occlude.gdshaderinc"
#include "res://shaders/dungeon_surface.gdshaderinc"
