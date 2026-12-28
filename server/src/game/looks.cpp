#include "game/looks.hpp"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "game/content.hpp"
#include "game/content_parser.hpp"

namespace ef::game {

const LookChoices* LooksContent::find(std::string_view race, int gender) const {
  const auto it = std::find_if(peoples.begin(), peoples.end(), [&](const LookChoices& l) { return l.race == race && l.gender == gender; });
  return it == peoples.end() ? nullptr : &*it;
}

bool look_allowed(const LooksContent& c, std::string_view race, int gender, std::uint32_t look) {
  if (look == 0) return true;
  if ((look >> (4 * kLookParts)) != 0) return false;
  const LookChoices* l = c.find(race, gender);
  if (!l) return false;
  const Look parts = unpack_look(look);
  for (std::size_t i = 0; i < kLookParts; ++i)
    if (parts[i] != 0 && parts[i] >= l->count[i]) return false;
  return true;
}

std::uint64_t restyle_cost(const LooksContent& c, int level) {
  return static_cast<std::uint64_t>(std::max<std::int64_t>(std::max(0, c.coin_least), static_cast<std::int64_t>(std::max(0, level)) * std::max(0, c.coin_per_level)));
}

namespace content_detail {

void parse_looks(Parser& p, const ContentDocs& docs, Content& c) {
  if (docs.looks.is_null()) return;  // (partial test content)
  const json& d = docs.looks;
  auto& errors = p.errors();
  if (!d.is_object() || !d.contains("peoples") || !d.at("peoples").is_object()) return p.error("looks.json: 'peoples' must be an object of race_gender -> choices");
  if (d.at("peoples").empty()) p.error("looks.json: 'peoples' is empty");  // (every look kept would be refused, and lost)
  if (!d.contains("restyle")) p.error("looks.json: missing 'restyle'");
  else {
    c.looks.coin_per_level = p.integer(d.at("restyle"), "coin_per_level", "looks.restyle", 0);
    c.looks.coin_least = p.integer(d.at("restyle"), "coin_least", "looks.restyle", 0);
  }
  for (const auto& [key, j] : d.at("peoples").items()) {
    const std::string w = "looks.peoples." + key;
    LookChoices l;
    const std::size_t cut = key.rfind('_');
    const std::string gender = cut == std::string::npos ? std::string() : key.substr(cut + 1);
    if (gender != "female" && gender != "male") {
      errors.push_back(w + ": must be named <race>_female or <race>_male");
      continue;
    }
    l.race = key.substr(0, cut);
    l.gender = gender == "male" ? 1 : 0;
    for (std::size_t i = 0; i < kLookParts; ++i) {
      const char* list = kLookLists[i];
      if (i == static_cast<std::size_t>(LookPart::Face)) {
        l.count[i] = p.integer(j, list, w, 0);
      } else if (!j.is_object() || !j.contains(list) || !j.at(list).is_array()) {
        errors.push_back(w + ": '" + list + "' must be a list");
        continue;
      } else {
        l.count[i] = static_cast<int>(std::min<std::size_t>(j.at(list).size(), 1000));
        for (const json& e : j.at(list))
          if (!e.is_array() || e.size() != 2 || !e[0].is_string() || !e[1].is_string()) {
            errors.push_back(w + ": each of '" + list + "' must be two texts");
            break;
          }
      }
      const int least = i == static_cast<std::size_t>(LookPart::Beard) ? 0 : 1;
      if (l.count[i] < least || l.count[i] > kMostLooks)
        errors.push_back(w + ": '" + list + "' must hold " + std::to_string(least) + ".." + std::to_string(kMostLooks) + " choices");
    }
    c.looks.peoples.push_back(std::move(l));
  }
}

void validate_looks(const Content& c, std::vector<std::string>& e) {
  if (c.looks.peoples.empty()) return;
  if (c.looks.coin_per_level < 0 || c.looks.coin_per_level > 1000000 || c.looks.coin_least < 0 || c.looks.coin_least > 1000000)
    e.emplace_back("looks.restyle: coin must be 0..1000000 copper");
  for (const auto& l : c.looks.peoples)
    if (!c.find_race(l.race)) e.push_back("looks: unknown race '" + l.race + "'");
  for (const auto& r : c.races)
    for (int g = 0; g < 2; ++g)
      if (!c.looks.find(r.id, g)) e.push_back("race '" + r.id + "': no " + kGenders[static_cast<std::size_t>(g)] + " looks in looks.json");
  for (const auto& d : c.companions.people)
    if (!look_allowed(c.looks, d.race, d.gender, d.look)) e.push_back("companion '" + d.id + "': its look is not one of its people's (looks.json)");
}

}  // namespace content_detail

}  // namespace ef::game
