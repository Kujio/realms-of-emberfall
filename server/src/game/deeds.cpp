#include "game/deeds.hpp"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "game/quests.hpp"

namespace ef::game {

int DeedRecord::count(std::string_view what) const {
  const auto it = std::find_if(tallies_.begin(), tallies_.end(), [&](const auto& t) { return t.first == what; });
  return it == tallies_.end() ? 0 : it->second;
}

void DeedRecord::add(std::string_view what, int n) {
  if (what.empty() || what.size() > 48 || n <= 0) return;
  const auto it = std::find_if(tallies_.begin(), tallies_.end(), [&](const auto& t) { return t.first == what; });
  if (it != tallies_.end()) it->second = std::min(kMostCounted, it->second + std::min(n, kMostCounted));
  else if (tallies_.size() < kMaxTallies) tallies_.emplace_back(std::string(what), std::min(n, kMostCounted));
}

bool DeedRecord::been_to(std::string_view zone) const { return std::find(places_.begin(), places_.end(), zone) != places_.end(); }

bool DeedRecord::visit(std::string_view zone) {
  if (zone.empty() || zone.size() > 48 || places_.size() >= kMaxPlaces || been_to(zone)) return false;
  places_.emplace_back(zone);
  return true;
}

nlohmann::json DeedRecord::to_json() const {
  nlohmann::json j = nlohmann::json::object();
  if (!tallies_.empty()) {
    j["tally"] = nlohmann::json::object();
    for (const auto& [what, n] : tallies_) j["tally"][what] = n;
  }
  if (!places_.empty()) j["places"] = places_;
  return j;
}

DeedRecord DeedRecord::from_json(const nlohmann::json& j) {
  DeedRecord r;
  if (!j.is_object()) return r;
  if (const auto it = j.find("tally"); it != j.end() && it->is_object())
    for (const auto& [what, n] : it->items())
      if (n.is_number_integer()) r.add(what, static_cast<int>(std::clamp<std::int64_t>(n.get<std::int64_t>(), 0, kMostCounted)));
  if (const auto it = j.find("places"); it != j.end() && it->is_array())
    for (const auto& z : *it)
      if (z.is_string()) r.visit(z.get_ref<const std::string&>());
  return r;
}

int deed_mark(const std::vector<DeedMark>& marks, int points) {
  int out = 0;
  for (const DeedMark& m : marks)
    if (points >= m.points) ++out;
  return out;
}

DeedProgress deed_progress(const DeedDef& d, const QuestBook& book, int level) {
  const auto of = [](int have, int want) { return DeedProgress{std::clamp(have, 0, std::max(1, want)), std::max(1, want)}; };
  const auto all = [&](const std::vector<std::string>& list, const auto& has) {
    return of(static_cast<int>(std::count_if(list.begin(), list.end(), has)), static_cast<int>(list.size()));
  };
  if (!d.tally.empty()) return of(book.deeds().count(d.tally), d.count);
  if (!d.places.empty()) return all(d.places, [&](const std::string& z) { return book.deeds().been_to(z); });
  if (!d.slain.empty()) return all(d.slain, [&](const std::string& b) { return book.has_slain(b); });
  if (!d.quests.empty()) return all(d.quests, [&](const std::string& q) { return book.is_done(q); });
  if (d.quests_done > 0) return of(static_cast<int>(book.done().size()), d.quests_done);
  if (d.contracts > 0) return of(book.contracts(), d.contracts);
  if (d.level > 0) return of(level, d.level);
  return {};
}

}  // namespace ef::game
