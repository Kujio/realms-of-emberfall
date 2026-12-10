// Phase 31: a dungeon's floors (dungeon.gdshader without the fade: a floor never stands between the camera and
// the player, and without a discard the GPU can skip the floor it will draw over).
shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx;

#include "res://shaders/dungeon_surface.gdshaderinc"
