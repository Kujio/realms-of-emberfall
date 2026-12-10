// Phase 31: what stands between the follow camera and the player in a dungeon fades out, so a column, a
// wall corner or an arch never hides you. client/scripts/world/camera_rig.gd sets the three globals each
// frame (project.godot [shader_globals]); outdoors occlude_on is 0 and nothing fades.
//
// A fragment within OCCLUDE_RADIUS of the line from the camera to the player's head, and nearer the camera
// than the head, is dropped in a 4x4 ordered-dither pattern, more of it the closer it is to the line: a
// screen-door fade that needs no transparency sorting and costs a few instructions.
global uniform vec3 occlude_eye;
global uniform vec3 occlude_at;
global uniform float occlude_on;

const float OCCLUDE_RADIUS = 1.4;
// How much of a piece right on the line is dropped (the rest keeps its outline in view).
const float OCCLUDE_MOST = 0.85;
const float OCCLUDE_BAYER[16] = {0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0};

// 0 (keep) .. OCCLUDE_MOST (mostly gone) for a point in the world.
float occlude_amount(vec3 p) {
	if (occlude_on < 0.5) {
		return 0.0;
	}
	vec3 seg = occlude_at - occlude_eye;
	float len = length(seg);
	if (len < 0.01) {
		return 0.0;
	}
	vec3 dir = seg / len;
	float along = dot(p - occlude_eye, dir);
	// Only in front of the head (0.5 m short of it): never the floor or walls beyond the player.
	float front = 1.0 - smoothstep(len - 1.0, len - 0.5, along);
	float off = length(p - (occlude_eye + dir * clamp(along, 0.0, len)));
	float near = 1.0 - smoothstep(OCCLUDE_RADIUS * 0.55, OCCLUDE_RADIUS, off);
	return near * front * step(0.0, along) * OCCLUDE_MOST;
}

// True when the fragment at FRAGCOORD should be dropped for occlusion amount a.
bool occlude_drop(vec2 frag, float a) {
	if (a <= 0.0) {
		return false;
	}
	ivec2 i = ivec2(mod(frag, 4.0));
	return a > (OCCLUDE_BAYER[i.x + i.y * 4] + 0.5) / 16.0;
}
