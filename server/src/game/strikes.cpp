#include "game/strikes.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "game/class_rules.hpp"
#include "game/movement.hpp"

namespace ef::game {

namespace {
constexpr float kRad = kPi / 180.0f;
}  // namespace

bool parse_strike_kind(std::string_view name, StrikeKind& out) {
  if (name == "leave") out = StrikeKind::Leave;
  else if (name == "share") out = StrikeKind::Share;
  else if (name == "hold") out = StrikeKind::Hold;
  else return false;
  return true;
}

float strike_least_gathering(float run_speed) { return kStrikeNotice + kGatherFrom / std::max(0.1f, run_speed); }

float share_of(int standing) { return 1.0f / static_cast<float>(std::max(1, standing)); }

int marks_unheld(const std::vector<int>& standing, int need) {
  return static_cast<int>(std::count_if(standing.begin(), standing.end(), [&](int n) { return n < need; }));
}

bool parse_strike_shape(std::string_view name, StrikeShape& out) {
  if (name == "circle") out = StrikeShape::Circle;
  else if (name == "ring") out = StrikeShape::Ring;
  else if (name == "cone") out = StrikeShape::Cone;
  else if (name == "line") out = StrikeShape::Line;
  else return false;
  return true;
}

bool in_strike(const StrikeArea& a, float px, float pz) {
  const float dx = px - a.x;
  const float dz = pz - a.z;
  const float d = std::sqrt(dx * dx + dz * dz);
  const Vec3 f = forward_of(a.yaw);
  const float along = dx * f.x + dz * f.z;
  switch (a.shape) {
    case StrikeShape::Circle: return d <= a.range;
    case StrikeShape::Ring: return d >= a.width && d <= a.range;
    case StrikeShape::Cone: return d <= a.range && (d < 1e-3f || along >= d * std::cos(a.width * 0.5f * kRad) - 1e-4f);
    case StrikeShape::Line: return along >= 0.0f && along <= a.range && std::abs(dx * f.z - dz * f.x) <= a.width * 0.5f;
  }
  return false;
}

float strike_reach(const StrikeArea& a) {
  return a.shape == StrikeShape::Line ? std::hypot(a.range, a.width * 0.5f) : a.range;  // (a line's far corners)
}

bool strikes_may_touch(const StrikeArea& a, const StrikeArea& b) {
  return std::hypot(a.x - b.x, a.z - b.z) <= strike_reach(a) + strike_reach(b);
}

float strike_escape(StrikeShape shape, float range, float width, int arms) {
  switch (shape) {
    case StrikeShape::Circle: return range;
    case StrikeShape::Ring: return std::max(0.0f, range - width) * 0.5f;
    case StrikeShape::Cone: {
      // Worst on its middle line, where the way out sideways is as long as the way out past its end.
      const float s = std::sin(std::min(width * 0.5f, 90.0f) * kRad);
      return range * s / (1.0f + s);
    }
    case StrikeShape::Line:
      // Worst where the arms meet: out along the middle of the gap between two of them, until it is wide enough.
      return arms <= 1 ? width * 0.5f : width * 0.5f / std::sin(kPi / static_cast<float>(arms));
  }
  return range;
}

float strike_least_warning(StrikeShape shape, float range, float width, int arms, float run_speed) {
  if (!(run_speed > 0.0f)) return std::numeric_limits<float>::infinity();  // (refused with the rules: nobody walks anywhere)
  return kStrikeNotice + strike_escape(shape, range, width, arms) / run_speed;
}

bool strikes_cover(const std::vector<StrikeArea>& areas, float px, float pz, float margin) {
  constexpr int kRound = 16;  // (enough to be right to a couple of centimetres)
  for (const StrikeArea& a : areas) {
    if (in_strike(a, px, pz)) return true;
    if (margin <= 0.0f || std::hypot(px - a.x, pz - a.z) > strike_reach(a) + margin) continue;
    for (int i = 0; i < kRound; ++i) {
      const float t = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(kRound);
      if (in_strike(a, px + std::cos(t) * margin, pz + std::sin(t) * margin)) return true;
    }
  }
  return false;
}

bool step_out(const std::vector<StrikeArea>& areas, float x, float z, float margin, float most, const std::function<bool(float, float)>& ok,
              float& out_x, float& out_z) {
  constexpr int kWays = 24;
  constexpr float kStep = 0.5f;
  if (!strikes_cover(areas, x, z, margin) && (!ok || ok(x, z))) {
    out_x = x;
    out_z = z;
    return true;
  }
  const int rounds = static_cast<int>(most / kStep);
  for (int round = 1; round <= rounds; ++round)
    for (int i = 0; i < kWays; ++i) {
      const float d = kStep * static_cast<float>(round);
      const float t = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(kWays);
      const float px = x + std::cos(t) * d;
      const float pz = z + std::sin(t) * d;
      if (strikes_cover(areas, px, pz, margin) || (ok && !ok(px, pz))) continue;
      out_x = px;
      out_z = pz;
      return true;
    }
  return false;
}

std::vector<StrikeArea> strike_arms(StrikeShape shape, float x, float z, float yaw, float range, float width, int arms) {
  std::vector<StrikeArea> out;
  const int n = std::clamp(arms, 1, kMaxStrikeAreas);
  out.reserve(static_cast<std::size_t>(n));
  for (int i = 0; i < n; ++i)
    out.push_back({shape, x, z, wrap_angle(yaw + 2.0f * kPi * static_cast<float>(i) / static_cast<float>(n)), range, width});
  return out;
}

}  // namespace ef::game
