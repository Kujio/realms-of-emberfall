// Phase 60: telegraphed attacks. A boss's big area attack shows where it will land first: the areas are fixed when
// its wind-up starts, players see them on the ground, and whoever still stands in one when it lands is hit. Pure and
// unit-tested: the shapes, who is inside one, and how long it takes to walk out of it (the content check refuses an
// attack nobody could walk out of). The zone's side is in zone_specials.cpp.
#pragma once

#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

#include "game/math.hpp"

namespace ef::game {

// circle  within `range` of the point
// ring    between `width` and `range` of the point (close in is safe)
// cone    within `range` of the point and `width` degrees (the full angle) of its yaw
// line    a strip `range` long from the point along its yaw, `width` metres wide
enum class StrikeShape : std::uint8_t { Circle, Ring, Cone, Line };

// Phase 85: what is asked of those it is for.
// leave   be out of it when it lands
// share   be in it together: what it does is divided among all who are (with nobody in it, everybody takes all of it)
// hold    so many in each of its marks: each mark with fewer hits everybody in the fight
enum class StrikeKind : std::uint8_t { Leave, Share, Hold };
bool parse_strike_kind(std::string_view name, StrikeKind& out);

struct StrikeArea {
  StrikeShape shape = StrikeShape::Circle;
  float x = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
  float range = 0.0f;
  float width = 0.0f;
};

inline constexpr int kMaxStrikeAreas = 8;  // of one attack (AreaWarning carries as many)

bool parse_strike_shape(std::string_view name, StrikeShape& out);

// Whether a point on the ground lies in the area (its edge counts).
bool in_strike(const StrikeArea& a, float px, float pz);

// The most metres anyone has to walk to be out of an attack of `arms` such shapes, evenly round one point.
float strike_escape(StrikeShape shape, float range, float width, int arms);

// How far from (a.x, a.z) any of it lies, and whether two areas could touch (judged by those rounds: never a false no).
float strike_reach(const StrikeArea& a);
bool strikes_may_touch(const StrikeArea& a, const StrikeArea& b);

// How long a wind-up has to be at the least: the time to notice, and to walk out at `run_speed`.
inline constexpr float kStrikeNotice = 1.0f;
float strike_least_warning(StrikeShape shape, float range, float width, int arms, float run_speed);
// Phase 85: ... and for one that has to be walked into, from as far off as people stand in a fight.
inline constexpr int kFewestRaiders = 12;  // what a raid's fights are made for (two groups)
inline constexpr float kGatherFrom = 20.0f;
float strike_least_gathering(float run_speed);
// What each of `standing` takes of a shared blow, and how many of `marks` (how many stand in each) are not held by `need`.
float share_of(int standing);
int marks_unheld(const std::vector<int>& standing, int need);

// Phase 62: whether anything of them reaches within `margin` metres of a point.
bool strikes_cover(const std::vector<StrikeArea>& areas, float px, float pz, float margin);

// Phase 62: the nearest place to (x, z) clear of all of them by `margin`, at most `most` metres off, that `ok` accepts (one
// can get to it and stand there). False when there is none.
bool step_out(const std::vector<StrikeArea>& areas, float x, float z, float margin, float most, const std::function<bool(float, float)>& ok,
              float& out_x, float& out_z);

// `arms` of the shape round (x, z), the first along `yaw`.
std::vector<StrikeArea> strike_arms(StrikeShape shape, float x, float z, float yaw, float range, float width, int arms);

}  // namespace ef::game
