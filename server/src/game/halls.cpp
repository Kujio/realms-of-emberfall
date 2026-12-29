#include "game/halls.hpp"

#include <algorithm>
#include <cmath>
#include <set>

#include <nlohmann/json.hpp>

#include "game/content.hpp"
#include "game/content_parser.hpp"

namespace ef::game {

const TrophyDef* HallContent::trophy(std::string_view id) const {
  const auto it = std::find_if(trophies.begin(), trophies.end(), [&](const TrophyDef& t) { return t.id == id; });
  return it == trophies.end() ? nullptr : &*it;
}

const TrophyDef* HallContent::trophy_for_mob(std::string_view mob) const {
  const auto it = std::find_if(trophies.begin(), trophies.end(), [&](const TrophyDef& t) { return std::find(t.mobs.begin(), t.mobs.end(), mob) != t.mobs.end(); });
  return it == trophies.end() ? nullptr : &*it;
}

const TrophyDef* HallContent::trophy_for_event(EventKind kind) const {
  const auto it = std::find_if(trophies.begin(), trophies.end(), [&](const TrophyDef& t) { return t.by_event && t.event == kind; });
  return it == trophies.end() ? nullptr : &*it;
}

namespace {
constexpr std::uint32_t kThereIsACrest = 0x80000000u;
constexpr std::uint32_t kCrestBits = 0x803fffffu;
constexpr int kMostPatterns = 16;
constexpr int kMostSymbols = 64;
constexpr int kMostColours = 16;

std::uint32_t bits(int v, int count, int at) { return (static_cast<std::uint32_t>(v) & ((1u << count) - 1u)) << at; }
// The first plinth nothing stands on; 0 = there is none.
int empty_plinth(const GuildHall& h, int plinths) {
  for (int place = 1; place <= plinths; ++place)
    if (std::none_of(h.trophies.begin(), h.trophies.end(), [&](const GuildTrophy& t) { return t.place == place; })) return place;
  return 0;
}
int part(std::uint32_t v, int count, int at) { return static_cast<int>((v >> at) & ((1u << count) - 1u)); }
}  // namespace

std::uint32_t pack_crest(const Crest& c) {
  return kThereIsACrest | bits(c.pattern, 4, 0) | bits(c.symbol, 6, 4) | bits(c.field, 4, 10) | bits(c.second, 4, 14) | bits(c.mark, 4, 18);
}

Crest unpack_crest(std::uint32_t crest) { return {part(crest, 4, 0), part(crest, 6, 4), part(crest, 4, 10), part(crest, 4, 14), part(crest, 4, 18)}; }

bool crest_allowed(const HallContent& c, std::uint32_t crest) {
  if (crest == 0) return true;
  if ((crest & ~kCrestBits) != 0 || (crest & kThereIsACrest) == 0) return false;
  const Crest k = unpack_crest(crest);
  return k.pattern < c.patterns && k.symbol < c.symbols && k.field < c.colours && k.second < c.colours && k.mark < c.colours;
}

const GuildTrophy* GuildHall::find(std::string_view id) const {
  const auto it = std::find_if(trophies.begin(), trophies.end(), [&](const GuildTrophy& t) { return t.id == id; });
  return it == trophies.end() ? nullptr : &*it;
}

bool GuildHall::win(std::string_view id, std::string_view who, std::int64_t at, int plinths) {
  if (find(id) || static_cast<int>(trophies.size()) >= kMostTrophies) return false;
  trophies.push_back({std::string(id), std::string(who), at, empty_plinth(*this, plinths)});
  return true;
}

void GuildHall::fill(int plinths) {
  for (GuildTrophy& t : trophies)
    if (t.place == 0) t.place = empty_plinth(*this, plinths);
}

bool GuildHall::stand(std::string_view id, int place, int plinths) {
  if (place < 0 || place > plinths || !find(id)) return false;
  for (GuildTrophy& t : trophies) {
    if (t.id == id) t.place = place;
    else if (place != 0 && t.place == place) t.place = 0;
  }
  return true;
}

std::unique_ptr<ZoneDef> hall_zone(const HallDef& h, std::string id, std::string name) {
  if (!h.room) return nullptr;
  auto z = std::make_unique<ZoneDef>(*h.room);
  z->id = std::move(id);
  z->name = std::move(name);
  for (const NpcDef& n : h.npcs) z->residents.push_back(&n);
  return z;
}

// ---------------------------------------------------------------- content/halls.json

namespace content_detail {

namespace {

constexpr std::pair<const char*, EventKind> kEventKinds[] = {{"march", EventKind::March}, {"rift", EventKind::Rift}, {"giant", EventKind::Giant}, {"siege", EventKind::Siege}};

std::uint64_t copper(int v) { return static_cast<std::uint64_t>(std::max(0, v)); }

const json* rows(Parser& p, const json& j, const char* key, const std::string& w) {
  if (j.is_object() && j.contains(key) && j.at(key).is_array()) return &j.at(key);
  p.error(w + ": '" + key + "' must be a list");
  return nullptr;
}

HallDef parse_hall(Parser& p, const json& j, const std::string& w) {
  HallDef h;
  h.id = p.str(j, "id", w);
  h.name = p.str(j, "name", w);
  h.text = p.str(j, "text", w);
  h.cost = copper(p.integer(j, "cost", w, 0));
  h.places = p.integer(j, "places", w, 0);
  if (j.is_object() && j.contains("zone")) {
    auto z = std::make_shared<ZoneDef>();
    z->id = "hall_" + h.id;
    z->name = h.name;
    parse_room(p, j.at("zone"), w + ".zone", *z);
    h.room = std::move(z);
  } else {
    p.error(w + ": missing 'zone'");
  }
  if (const json* list = rows(p, j, "plinths", w))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const std::string wp = w + ".plinths[" + std::to_string(i) + "]";
      h.plinths.push_back({p.num((*list)[i], "x", wp, 0.0f), p.num((*list)[i], "z", wp, 0.0f), p.opt((*list)[i], "yaw", wp, 0.0f)});
    }
  if (const json* list = rows(p, j, "npcs", w))
    for (std::size_t i = 0; i < list->size(); ++i) h.npcs.push_back(parse_npc(p, (*list)[i], w + ".npcs[" + std::to_string(i) + "]"));
  return h;
}

int crest_list(Parser& p, const json& j, const char* key, int most) {
  const json* list = rows(p, j, key, "halls.crest");
  if (!list) return 0;
  if (list->empty() || list->size() > static_cast<std::size_t>(most)) p.error(std::string("halls.crest: '") + key + "' must hold 1.." + std::to_string(most) + " choices");
  for (const json& e : *list)
    if (!e.is_array() || e.size() != 2 || !e[0].is_string() || !e[1].is_string()) {
      p.error(std::string("halls.crest: each of '") + key + "' must be two texts");
      break;
    }
  return static_cast<int>(std::min<std::size_t>(list->size(), static_cast<std::size_t>(most)));
}

}  // namespace

void parse_halls(Parser& p, const ContentDocs& docs, Content& c) {
  if (docs.halls.is_null()) return;  // (partial test content)
  const json& d = docs.halls;
  if (!d.is_object() || !d.contains("rules") || !d.at("rules").is_object()) return p.error("halls.rules: must be an object");
  const json& r = d.at("rules");
  c.halls.rules.visitors = p.integer(r, "visitors", "halls.rules", 60);
  c.halls.rules.empty_seconds = p.num(r, "empty_seconds", "halls.rules", 60.0f);
  c.halls.rules.most_guests_listed = p.integer(r, "most_guests_listed", "halls.rules", 24);
  if (const json* list = rows(p, d, "halls", "halls.json"))
    for (std::size_t i = 0; i < list->size(); ++i) c.halls.halls.push_back(parse_hall(p, (*list)[i], "halls[" + std::to_string(i) + "]"));
  if (const json* list = rows(p, d, "trophies", "halls.json"))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const json& j = (*list)[i];
      const std::string w = "trophies[" + std::to_string(i) + "]";
      TrophyDef t;
      t.id = p.str(j, "id", w);
      t.name = p.str(j, "name", w);
      t.text = p.str(j, "text", w);
      if (j.is_object() && j.contains("event")) {
        t.by_event = true;
        const std::string kind = p.str(j, "event", w);
        const auto it = std::find_if(std::begin(kEventKinds), std::end(kEventKinds), [&](const auto& k) { return kind == k.first; });
        if (it == std::end(kEventKinds)) p.error(w + ": event must be march, rift, giant or siege");
        else t.event = it->second;
        if (j.contains("mobs")) p.error(w + ": won for mobs or for an event, not both");
      } else {
        t.mobs = p.str_list(j, "mobs", w);
      }
      c.halls.trophies.push_back(std::move(t));
    }
  if (!d.contains("crest") || !d.at("crest").is_object()) return p.error("halls.crest: must be an object");
  c.halls.patterns = crest_list(p, d.at("crest"), "patterns", kMostPatterns);
  c.halls.symbols = crest_list(p, d.at("crest"), "symbols", kMostSymbols);
  c.halls.colours = crest_list(p, d.at("crest"), "colours", kMostColours);
}

void validate_halls(const Content& c, std::vector<std::string>& e) {
  const HallContent& h = c.halls;
  if (h.halls.empty() && h.trophies.empty()) return;
  if (h.rules.visitors < 2 || h.rules.visitors > 200) e.emplace_back("halls.rules: visitors is out of range");
  if (!(h.rules.empty_seconds >= 1.0f && h.rules.empty_seconds <= 3600.0f)) e.emplace_back("halls.rules: empty_seconds is out of range");
  if (h.rules.most_guests_listed < 1 || h.rules.most_guests_listed > 32) e.emplace_back("halls.rules: most_guests_listed is out of range");
  const auto words = [&](const std::string& w, const std::string& id, const std::string& name, const std::string& text) {
    if (id.empty() || id.size() > 24) e.push_back(w + "id must be 1..24 characters");
    if (name.empty() || name.size() > 40) e.push_back(w + "name must be 1..40 characters");
    if (text.empty() || text.size() > 200) e.push_back(w + "text must be 1..200 characters");
  };
  const int bank = c.social.guild_bank_places(static_cast<int>(c.social.guild_bank_more.size()));
  std::set<std::string, std::less<>> seen;
  std::set<std::string, std::less<>> npcs;
  const HallDef* last = nullptr;
  if (h.halls.empty() || h.halls.size() > 8) e.emplace_back("halls: there must be 1..8");
  for (const HallDef& d : h.halls) {
    const std::string w = "hall '" + d.id + "': ";
    words(w, d.id, d.name, d.text);
    if (!seen.insert(d.id).second) e.push_back("duplicate hall id '" + d.id + "'");
    if (d.cost < 1 || d.cost > 1000000000ULL) e.push_back(w + "cost must be 1..1000000000 copper");
    if (d.places < 0 || d.places > kGuildBankMostPlaces - bank) e.push_back(w + "a guild bank may have " + std::to_string(kGuildBankMostPlaces) + " places at most, hall and all");
    if (last && (d.cost <= last->cost || d.places < last->places || d.plinths.size() < last->plinths.size())) e.push_back(w + "must cost more than the one before it, and offer no less");
    last = &d;
    if (d.plinths.empty() || d.plinths.size() > static_cast<std::size_t>(kMostTrophies)) e.push_back(w + "needs 1.." + std::to_string(kMostTrophies) + " plinths");
    if (!d.room) continue;
    const ZoneDef& z = *d.room;
    const auto in = [&](float x, float zz) { return x > z.min_x && x < z.max_x && zz > z.min_z && zz < z.max_z; };
    const CollisionMap solid(z.obstacles, z.walls, {});
    const auto blocked = [&](float x, float zz) { return solid.overlaps(x, zz, 0.5f); };
    for (const HallPlinth& q : d.plinths)
      if (!in(q.x, q.z)) e.push_back(w + "a plinth stands outside it");
    const ZoneEntryDef* entry = z.find_entry("in");
    if (!entry) e.push_back(w + "needs an entry 'in'");
    else if (!in(entry->at.x, entry->at.z) || blocked(entry->at.x, entry->at.z)) e.push_back(w + "its entry is blocked or outside it");
    if (z.zone_lines.size() != 1 || z.zone_lines[0].id != kHallExit) e.push_back(w + "needs one way out, '" + kHallExit + "'");
    else if (entry && z.zone_lines[0].contains(entry->at.x, entry->at.z)) e.push_back(w + "its entry lies on its way out");
    bool steward = false;
    bool banker = false;
    for (const NpcDef& n : d.npcs) {
      if (!npcs.insert(n.id).second || c.find_npc(n.id)) e.push_back("duplicate npc id '" + n.id + "'");
      if (n.role != "steward" && n.role != "banker" && n.role != "vendor" && n.role != "auctioneer" && n.role != "station") e.push_back(w + "a " + n.role + " has no business in a hall");
      steward = steward || n.role == "steward";
      banker = banker || n.role == "banker";
      if (blocked(n.x, n.z)) e.push_back(w + "'" + n.id + "' stands in something");
      for (const VendorStock& s : n.stock)
        if (s.count >= 0) e.push_back(w + "'" + n.id + "' may sell nothing that runs out (each guild has a hall, and each hall its own stock)");
    }
    if (!steward || !banker) e.push_back(w + "needs a steward and a banker");
  }
  if (h.trophies.size() > static_cast<std::size_t>(kMostTrophies)) e.push_back("trophies: at most " + std::to_string(kMostTrophies));
  seen.clear();
  std::set<std::string, std::less<>> wins;
  for (const TrophyDef& t : h.trophies) {
    const std::string w = "trophy '" + t.id + "': ";
    words(w, t.id, t.name, t.text);
    if (!seen.insert(t.id).second) e.push_back("duplicate trophy id '" + t.id + "'");
    if (t.by_event && !wins.insert("event " + std::to_string(static_cast<int>(t.event))).second) e.push_back(w + "is won as another trophy is");
    if (!t.by_event && t.mobs.empty()) e.push_back(w + "is won for nothing");
    for (const std::string& m : t.mobs) {
      const MobDef* d = c.find_mob(m);
      if (!d) e.push_back(w + "unknown mob '" + m + "'");
      else if (!d->boss && !d->named) e.push_back(w + "'" + m + "' is no boss and has no name");
      if (!wins.insert(m).second) e.push_back(w + "is won as another trophy is");
    }
  }
  if (std::none_of(c.npcs.begin(), c.npcs.end(), [](const NpcDef& n) { return n.role == "steward"; })) e.emplace_back("halls: no city has a hall-steward");
}

}  // namespace content_detail

}  // namespace ef::game
