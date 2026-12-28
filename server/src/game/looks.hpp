// Phase 75: how a character looks: a face, hair, a beard, a marking and three colours, each a number: a place in the lists
// of content/looks.json for its race and gender. Eight of four bits make one number, which is what is stored and sent.
// 0 is what everyone looked like before there was a choice.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ef::game {

enum class LookPart : std::uint8_t { Face, Hair, Beard, Mark, Skin, HairColour, Eyes };
inline constexpr std::size_t kLookParts = 7;
inline constexpr int kMostLooks = 16;  // choices of a part, at most (four bits)
// The lists of a people in content/looks.json, in LookPart's order ("faces" is a number: how many).
inline constexpr std::array<const char*, kLookParts> kLookLists{"faces", "hair", "beards", "marks", "skin", "hair_colours", "eyes"};

using Look = std::array<std::uint8_t, kLookParts>;

constexpr std::uint32_t pack_look(const Look& l) {
  std::uint32_t out = 0;
  for (std::size_t i = 0; i < kLookParts; ++i) out |= static_cast<std::uint32_t>(l[i] & 0xF) << (4 * i);
  return out;
}

constexpr Look unpack_look(std::uint32_t v) {
  Look out{};
  for (std::size_t i = 0; i < kLookParts; ++i) out[i] = static_cast<std::uint8_t>((v >> (4 * i)) & 0xF);
  return out;
}

struct LookChoices {
  std::string race;
  std::uint8_t gender = 0;         // 0 = female, 1 = male
  std::array<int, kLookParts> count{};  // how many of each there are; 0 = none to choose (women's beards)
};

struct LooksContent {
  std::vector<LookChoices> peoples;
  int coin_per_level = 0;  // what a barber asks, in copper, by the customer's level ...
  int coin_least = 0;      // ... and at least this
  const LookChoices* find(std::string_view race, int gender) const;
};

// Whether someone of this race and gender may look so. Every part must be one of its list, or 0 where there is no list.
bool look_allowed(const LooksContent& c, std::string_view race, int gender, std::uint32_t look);
std::uint64_t restyle_cost(const LooksContent& c, int level);

}  // namespace ef::game
