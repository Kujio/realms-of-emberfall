#include "game/delves.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

#include "game/content_parser.hpp"
#include "game/rules.hpp"

namespace ef::game {

const DelvePlace* DelveContent::place(std::string_view id) const {
  const auto it = std::find_if(places.begin(), places.end(), [&](const DelvePlace& p) { return p.id == id; });
  return it == places.end() ? nullptr : &*it;
}

const DelveTwist* DelveContent::twist(std::string_view id) const {
  const auto it = std::find_if(twists.begin(), twists.end(), [&](const DelveTwist& t) { return t.id == id; });
  return it == twists.end() ? nullptr : &*it;
}

const DelveTally* DelveContent::tally_for(int level) const {
  const DelveTally* best = nullptr;
  for (const DelveTally& t : tallies)
    if (t.level <= level) best = &t;
  return best;
}

bool DelveContent::stands_about(std::string_view mob) const {
  return mob == lamp || mob == chest || std::find(captives.begin(), captives.end(), mob) != captives.end();
}

const DelveGoal* DelveContent::goal(std::string_view id) const {
  const auto it = std::find_if(goals.begin(), goals.end(), [&](const DelveGoal& g) { return g.id == id; });
  return it == goals.end() ? nullptr : &*it;
}

const DelveHoard* DelveContent::hoard_for(int level) const {
  const DelveHoard* best = nullptr;
  for (const DelveHoard& h : hoards)
    if (h.level <= level) best = &h;
  return best;
}

// ---------------------------------------------------------------- the ways down

namespace {

// One of `from` drawn and taken out of it.
template <typename T>
T draw(std::vector<T>& from, Rng& rng) {
  const auto at = from.begin() + rng.range(0, static_cast<int>(from.size()) - 1);
  T out = *at;
  from.erase(at);
  return out;
}

}  // namespace

bool delve_elder(const DelveRules& r, int depth) { return r.elder_every > 0 && depth > 0 && depth % r.elder_every == 0; }

int delve_twist_count(const DelveRules& r, int depth) {
  return static_cast<int>(std::count_if(r.twists_at.begin(), r.twists_at.end(), [&](int at) { return depth >= at; }));
}

std::vector<DelveWay> delve_ways(const DelveContent& c, int depth, std::uint64_t seed, std::string_view not_place, int count) {
  Rng rng(seed ^ (static_cast<std::uint64_t>(std::max(0, depth)) * std::uint64_t{0x9E3779B97F4A7C15}));
  std::vector<const DelvePlace*> places;
  for (const DelvePlace& p : c.places)
    if (p.id != not_place) places.push_back(&p);
  std::vector<DelveWay> out;
  std::vector<const DelveTwist*> all;
  all.reserve(c.twists.size());
  for (const DelveTwist& t : c.twists) all.push_back(&t);
  std::vector<const DelveTwist*> first = all;  // the ways differ in their first twist too, while there are enough
  while (static_cast<int>(out.size()) < count && !places.empty()) {
    DelveWay w;
    w.place = draw(places, rng);
    std::vector<const DelveTwist*> left = all;
    for (int i = 0; i < delve_twist_count(c.rules, depth) && !left.empty(); ++i) {
      const DelveTwist* t = i == 0 && !first.empty() ? draw(first, rng) : draw(left, rng);
      std::erase(left, t);
      w.twists.push_back(t);
    }
    w.seed = static_cast<std::uint32_t>(rng.next() >> 33) + 1;  // (never 0; it fits the client's signed numbers)
    // Phase 76: what it asks for, from the way's own seed. (An elder keeper is enough to ask.)
    w.elder = delve_elder(c.rules, depth);
    if (!c.goals.empty()) {
      Rng own(w.seed);
      w.goal = &c.goals.front();
      if (!w.elder && c.goals.size() > 1 && depth >= c.rules.goals_from && own.chance(c.rules.goal_share)) w.goal = &c.goals[static_cast<std::size_t>(own.range(1, static_cast<int>(c.goals.size()) - 1))];
    }
    out.push_back(std::move(w));
  }
  return out;
}

DelveTwist delve_combine(const std::vector<const DelveTwist*>& twists) {
  DelveTwist out;
  for (const DelveTwist* t : twists) {
    out.health *= t->health;
    out.damage *= t->damage;
    out.speed *= t->speed;
    out.pace *= t->pace;
    out.sight *= t->sight;
    out.rest *= t->rest;
    out.coin *= t->coin;
    out.pay *= t->pay;
    out.crowd += t->crowd;
    out.clock = out.clock > 0.0f && t->clock > 0.0f ? std::min(out.clock, t->clock) : std::max(out.clock, t->clock);
    out.dark = out.dark || t->dark;
    out.burst = out.burst || t->burst;
    out.roam = out.roam || t->roam;
  }
  return out;
}

// ---------------------------------------------------------------- how a floor is made

int delve_level(const DelveRules& r, int party_level, int depth, int max_level) {
  const int deeper = std::clamp((std::max(1, depth) - 1) / std::max(1, r.depths_per_level), 0, std::max(0, r.most_levels));
  return std::max(r.min_level, std::min(party_level, max_level)) + deeper;
}

int delve_rooms(const DelveRules& r, int depth) { return std::min(r.most_rooms, r.rooms + (std::max(1, depth) - 1) / std::max(1, r.depths_per_room)); }

int delve_pack(const DelveRules& r, int company, int crowd) { return std::max(1, r.pack + (company >= 3 ? 1 : 0) + (company >= 5 ? 1 : 0) + crowd); }

int delve_need(const DelveRules& r, int creatures) {
  if (creatures <= 0) return 0;
  return std::clamp(static_cast<int>(std::ceil(static_cast<float>(creatures) * r.need_share - 0.001f)), 1, creatures);
}

int delve_falls(const DelveRules& r, int players) { return r.falls + std::clamp(players, 1, kDelvePlayers); }

int delve_seconds(const DelveTwist& t, int rooms) { return t.clock > 0.0f ? static_cast<int>(std::lround(t.clock * static_cast<float>(rooms))) : 0; }

DungeonParams delve_layout(const DelvePlace& p, int rooms, std::uint32_t seed) {
  DungeonParams d;
  d.seed = seed;
  d.rooms = rooms;
  d.columns = p.columns;
  d.alcoves = p.alcoves;
  d.dais = p.dais;
  return d;
}

DelveMight delve_might(const DelveRules& r, int depth, int company, bool keeper) {
  const auto down = static_cast<float>(std::max(1, depth) - 1);
  const auto extra = static_cast<float>(std::clamp(company, 1, kDelvePlayers) - 1);
  return {(1.0f + r.health_per_depth * down) * (1.0f + (keeper ? r.keeper_per_extra : r.health_per_extra) * extra),
          (1.0f + r.damage_per_depth * down) * (1.0f + r.damage_per_extra * extra)};
}

std::vector<const MobDef*> delve_folk(const Content& c, const DelvePlace& p, int level, Rng& rng, int count) {
  std::vector<const MobDef*> all;
  for (const std::string& id : p.folk)
    if (const MobDef* m = c.find_mob(id)) all.push_back(m);
  // Look a little further from the level until there are enough, and no two that look the same.
  std::vector<const MobDef*> near;
  std::size_t seen = 0;
  for (int reach = 3; seen < all.size() && static_cast<int>(near.size()) < count; reach += 3) {
    near.clear();
    std::set<std::string_view> looks;
    std::vector<const MobDef*> within;
    for (const MobDef* m : all)
      if (std::abs(m->level - level) <= reach) within.push_back(m);
    seen = within.size();
    std::stable_sort(within.begin(), within.end(), [&](const MobDef* a, const MobDef* b) { return std::abs(a->level - level) < std::abs(b->level - level); });
    for (const MobDef* m : within)
      if (looks.insert(m->model).second) near.push_back(m);
  }
  std::vector<const MobDef*> out;
  while (static_cast<int>(out.size()) < count && !near.empty()) out.push_back(draw(near, rng));
  return out;
}

const MobDef* delve_keeper(const Content& c, const DelvePlace& p, int level, bool elder) { return delve_nearest(c, elder && !p.elders.empty() ? p.elders : p.keepers, level); }

const MobDef* delve_nearest(const Content& c, const std::vector<std::string>& mobs, int level) {
  const MobDef* best = nullptr;
  for (const std::string& id : mobs) {
    const MobDef* m = c.find_mob(id);
    if (m && (!best || std::abs(m->level - level) < std::abs(best->level - level))) best = m;
  }
  return best;
}

std::unique_ptr<ZoneDef> delve_zone(const DelvePlace& p, std::string id, std::string name, int rooms, std::uint32_t seed, int level, bool vault) {
  auto z = std::make_unique<ZoneDef>();
  z->id = std::move(id);
  z->name = std::move(name);
  z->kind = "dungeon";
  z->biome = p.biome;
  z->level_min = z->level_max = level;
  z->has_dungeon = true;
  z->dungeon = delve_layout(p, rooms, seed);
  if (vault) {
    z->dungeon.vault = true;
    for (int i = 0; i < 32 && generate_dungeon(z->dungeon).vault < 0; ++i) z->dungeon.seed = z->dungeon.seed % 0x7fffffffu + 1;
  }
  ZoneEntryDef in;
  in.id = "in";
  in.room = "entrance";
  z->entries.push_back(in);
  ZoneLineDef out;  // (it leads nowhere by itself: the game server knows where they came from)
  out.id = kDelveExit;
  out.room = "entrance";
  z->zone_lines.push_back(out);
  std::vector<std::string> errors;
  content_detail::finish_dungeon(*z, errors);
  if (!errors.empty() || !z->layout) return nullptr;
  return z;
}

MobDef delve_mob(const MobDef& base, int level, const DelveTwist& t, const DelveMight& might, bool keeper) {
  MobDef m = base;
  m.level = level;
  m.hp_mult *= t.health * might.health;
  m.damage_mult *= t.damage * might.damage;
  m.spell_mult *= t.damage * might.damage;
  m.run_speed *= t.speed;
  m.attack_delay = std::max(0.5f, m.attack_delay / std::max(0.1f, t.pace));
  // (A beast that leaves passers-by alone elsewhere guards its hole here.)
  m.aggro_radius = std::clamp(std::max(m.aggro_radius, 9.0f) * t.sight, 4.0f, 30.0f);
  m.assist = true;
  m.assist_radius = std::clamp(std::max(m.assist_radius, 10.0f) * t.sight, 4.0f, 30.0f);
  m.flee_hp_pct = 0.0f;
  m.wander_radius = keeper ? 0.0f : t.roam ? 9.0f : 2.0f;
  m.leash_radius = keeper ? 150.0f : 70.0f;
  m.faction.clear();  // what is slain here is no loss to anybody
  return m;
}

std::uint32_t delve_coin(int level) { return static_cast<std::uint32_t>(std::lround(10.0 + static_cast<double>(level) * static_cast<double>(level))); }

DelvePay delve_pay(const DelveRules& r, int level, int depth, const DelveTwist& t, bool champion, bool elder) {
  const int down = std::max(1, depth) - 1;
  DelvePay p;
  p.kills = static_cast<double>(std::min(r.xp_most, r.xp + r.xp_per_depth * static_cast<float>(down)) * t.pay);
  const double coin = static_cast<double>(delve_coin(level)) * static_cast<double>((r.coin + r.coin_per_depth * static_cast<float>(down)) * t.pay * t.coin);
  p.coin = static_cast<std::uint32_t>(std::clamp(coin, 0.0, 1e9));
  p.tallies = std::min(r.most_tallies, r.tallies + down / std::max(1, r.depths_per_tally)) + (champion ? 1 : 0);
  if (elder) {  // Phase 76
    p.kills *= static_cast<double>(r.elder_xp);
    p.tallies += r.elder_tallies;
  }
  return p;
}

bool delve_mystic(const ClassDef& c) { return c.archetype == "caster" || c.archetype == "healer"; }

std::vector<DelveOffer> delve_hoard(const Content& c, int level, const ClassDef& cls, const std::function<bool(const ItemDef&)>& has, Rng& rng) {
  std::vector<DelveOffer> out;
  if (const DelveHoard* h = c.delves.hoard_for(level)) {
    const bool mystic = delve_mystic(cls);
    // Their own kind of gear first; once they have all of it, there is still the other.
    for (const auto* list : {mystic ? &h->mystic : &h->martial, mystic ? &h->martial : &h->mystic}) {
      std::vector<const ItemDef*> left;
      for (const std::string& id : *list)
        if (const ItemDef* it = c.find_item(id); it && !has(*it)) left.push_back(it);
      while (out.size() < 2 && !left.empty()) out.push_back({draw(left, rng)->id, 1});
    }
  }
  if (const DelveTally* t = c.delves.tally_for(level); t && c.delves.rules.hoard_tallies > 0) out.push_back({t->item, c.delves.rules.hoard_tallies});
  return out;
}

// ---------------------------------------------------------------- the week's list

namespace {
bool better(const DelveMark& a, const DelveMark& b) { return std::make_tuple(-a.depth, a.seconds, a.cleared_at, a.char_id) < std::make_tuple(-b.depth, b.seconds, b.cleared_at, b.char_id); }
}  // namespace

bool DelveList::record(const DelveMark& m) {
  const auto it = std::find_if(marks_.begin(), marks_.end(), [&](const DelveMark& o) { return o.week == m.week && o.char_id == m.char_id; });
  if (it == marks_.end()) {
    marks_.push_back(m);
    return true;
  }
  if (!better(m, *it)) return false;
  *it = m;
  return true;
}

void DelveList::forget(std::int64_t char_id) {
  std::erase_if(marks_, [&](const DelveMark& m) { return m.char_id == char_id; });
}

void DelveList::drop_before(std::int64_t week) {
  std::erase_if(marks_, [&](const DelveMark& m) { return m.week < week; });
}

std::vector<DelveMark> DelveList::top(std::int64_t week, int count) const {
  std::vector<DelveMark> out;
  for (const DelveMark& m : marks_)
    if (m.week == week) out.push_back(m);
  std::sort(out.begin(), out.end(), better);
  if (static_cast<int>(out.size()) > count) out.erase(out.begin() + std::max(0, count), out.end());
  return out;
}

const DelveMark* DelveList::find(std::int64_t week, std::int64_t char_id) const {
  const auto it = std::find_if(marks_.begin(), marks_.end(), [&](const DelveMark& m) { return m.week == week && m.char_id == char_id; });
  return it == marks_.end() ? nullptr : &*it;
}

int DelveList::place(std::int64_t week, std::int64_t char_id) const {
  const DelveMark* mine = find(week, char_id);
  if (!mine) return 0;
  return 1 + static_cast<int>(std::count_if(marks_.begin(), marks_.end(), [&](const DelveMark& m) { return m.week == week && better(m, *mine); }));
}

// ---------------------------------------------------------------- content/delves.json

namespace content_detail {

namespace {

bool flag(Parser& p, const json& j, const char* key, const std::string& w) {
  if (!j.is_object() || !j.contains(key)) return false;
  if (!j.at(key).is_boolean()) {
    p.error(w + ": '" + key + "' must be true or false");
    return false;
  }
  return j.at(key).get<bool>();
}

DelveTwist parse_twist(Parser& p, const json& j, const std::string& w) {
  DelveTwist t;
  t.id = p.str(j, "id", w);
  t.name = p.str(j, "name", w);
  t.text = p.str(j, "text", w);
  const std::pair<const char*, float*> numbers[] = {{"health", &t.health}, {"damage", &t.damage}, {"speed", &t.speed}, {"pace", &t.pace}, {"sight", &t.sight},
                                                    {"rest", &t.rest},     {"coin", &t.coin},     {"pay", &t.pay},     {"clock", &t.clock}};
  for (const auto& [key, at] : numbers) *at = p.opt(j, key, w, *at);
  t.crowd = p.integer(j, "crowd", w, 0, false);
  t.dark = flag(p, j, "dark", w);
  t.burst = flag(p, j, "burst", w);
  t.roam = flag(p, j, "roam", w);
  return t;
}

DelvePlace parse_place(Parser& p, const json& j, const std::string& w) {
  DelvePlace d;
  d.id = p.str(j, "id", w);
  d.name = p.str(j, "name", w);
  d.text = p.str(j, "text", w);
  if (!j.is_object() || !j.contains("theme") || !j.at("theme").is_object()) p.error(w + ": a 'theme' object is required");
  else d.biome = p.str(j.at("theme"), "biome", w + ".theme");
  d.columns = p.integer(j, "columns", w, 0, false);
  d.alcoves = p.integer(j, "alcoves", w, 0, false);
  d.dais = flag(p, j, "dais", w);
  d.folk = p.str_list(j, "folk", w);
  d.keepers = p.str_list(j, "keepers", w);
  d.elders = p.str_list(j, "elders", w);
  return d;
}

constexpr std::pair<const char*, DelveGoalKind> kGoalKinds[] = {{"hunt", DelveGoalKind::Hunt}, {"wards", DelveGoalKind::Wards}, {"captive", DelveGoalKind::Captive}, {"hold", DelveGoalKind::Hold}};

}  // namespace

void parse_delves(Parser& p, const ContentDocs& docs, Content& c) {
  if (docs.delves.is_null()) return;  // (test content)
  if (!docs.delves.is_object() || !docs.delves.contains("rules") || !docs.delves.at("rules").is_object()) return p.error("delves.json: a 'rules' object is required");
  const json& r = docs.delves.at("rules");
  const std::string wr = "delves.rules";
  DelveRules& R = c.delves.rules;
  const std::pair<const char*, float*> numbers[] = {
      {"health_per_depth", &R.health_per_depth}, {"damage_per_depth", &R.damage_per_depth}, {"health_per_extra", &R.health_per_extra}, {"keeper_per_extra", &R.keeper_per_extra},
      {"damage_per_extra", &R.damage_per_extra}, {"need_share", &R.need_share}, {"linger_seconds", &R.linger_seconds}, {"xp", &R.xp}, {"xp_per_depth", &R.xp_per_depth},
      {"xp_most", &R.xp_most}, {"coin", &R.coin}, {"coin_per_depth", &R.coin_per_depth}, {"empty_seconds", &R.empty_seconds},
      {"goal_share", &R.goal_share}, {"hold_seconds", &R.hold_seconds}, {"elder_xp", &R.elder_xp}};
  for (const auto& [key, at] : numbers) *at = p.opt(r, key, wr, *at);
  const std::pair<const char*, int*> counts[] = {
      {"min_level", &R.min_level}, {"depths_per_level", &R.depths_per_level}, {"most_levels", &R.most_levels}, {"rooms", &R.rooms}, {"depths_per_room", &R.depths_per_room},
      {"most_rooms", &R.most_rooms}, {"pack", &R.pack}, {"falls", &R.falls}, {"tallies", &R.tallies}, {"depths_per_tally", &R.depths_per_tally},
      {"most_tallies", &R.most_tallies}, {"most_open", &R.most_open}, {"list_size", &R.list_size},
      {"goals_from", &R.goals_from}, {"wards", &R.wards}, {"hold_waves", &R.hold_waves}, {"elder_every", &R.elder_every}, {"elder_tallies", &R.elder_tallies}, {"hoard_tallies", &R.hoard_tallies}};
  for (const auto& [key, at] : counts) *at = p.integer(r, key, wr, *at, false);
  if (r.contains("twists_at")) {
    const json& at = r.at("twists_at");
    if (!at.is_array() || at.size() > 6 || !std::all_of(at.begin(), at.end(), [](const json& v) { return v.is_number_integer() && v.get<std::int64_t>() >= 1 && v.get<std::int64_t>() <= kDelveDeepest; }))
      p.error(wr + ": twists_at must be up to 6 depths");
    else
      for (const auto& v : at) R.twists_at.push_back(v.get<int>());
  }
  if (const auto* list = p.list(docs.delves, "tallies", "delves.json"))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const std::string w = "delves.tallies[" + std::to_string(i) + "]";
      c.delves.tallies.push_back({p.integer((*list)[i], "level", w, 1), p.str((*list)[i], "item", w)});
    }
  if (const auto* list = p.list(docs.delves, "twists", "delves.json"))
    for (std::size_t i = 0; i < list->size(); ++i) c.delves.twists.push_back(parse_twist(p, (*list)[i], "delves.twists[" + std::to_string(i) + "]"));
  if (const auto* list = p.list(docs.delves, "places", "delves.json"))
    for (std::size_t i = 0; i < list->size(); ++i) c.delves.places.push_back(parse_place(p, (*list)[i], "delves.places[" + std::to_string(i) + "]"));
  // Phase 76
  if (const auto* list = p.list(docs.delves, "goals", "delves.json"))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const std::string w = "delves.goals[" + std::to_string(i) + "]";
      const json& j = (*list)[i];
      DelveGoal g{DelveGoalKind::Hunt, p.str(j, "id", w), p.str(j, "name", w), p.str(j, "text", w)};
      const auto* kind = std::find_if(std::begin(kGoalKinds), std::end(kGoalKinds), [&](const auto& k) { return g.id == k.first; });
      if (kind == std::end(kGoalKinds)) p.error(w + ": id must be hunt, wards, captive or hold");
      else g.kind = kind->second;
      c.delves.goals.push_back(std::move(g));
    }
  if (!docs.delves.contains("props") || !docs.delves.at("props").is_object()) return p.error("delves.json: a 'props' object is required");
  const json& props = docs.delves.at("props");
  c.delves.wards = p.str_list(props, "wards", "delves.props");
  c.delves.captives = p.str_list(props, "captives", "delves.props");
  c.delves.lamp = p.str(props, "lamp", "delves.props");
  c.delves.chest = p.str(props, "chest", "delves.props");
  if (const auto* list = p.list(docs.delves, "hoards", "delves.json"))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const std::string w = "delves.hoards[" + std::to_string(i) + "]";
      c.delves.hoards.push_back({p.integer((*list)[i], "level", w, 1), p.str_list((*list)[i], "mystic", w), p.str_list((*list)[i], "martial", w)});
    }
}

void validate_delves(const Content& c, std::vector<std::string>& e) {
  const DelveContent& dc = c.delves;
  const bool wardens = std::any_of(c.npcs.begin(), c.npcs.end(), [](const NpcDef& n) { return n.role == "delver"; });
  if (dc.places.empty() && dc.twists.empty() && dc.tallies.empty()) {  // (test content)
    if (wardens) e.emplace_back("delves.json: there are delve-wardens, but no delves");
    return;
  }
  const DelveRules& R = dc.rules;
  const auto within = [&e](const std::string& w, const char* name, auto v, auto lo, auto hi) {
    if (!(static_cast<double>(v) >= static_cast<double>(lo) && static_cast<double>(v) <= static_cast<double>(hi))) e.push_back(w + name + " is out of range");
  };
  const std::string wr = "delves.rules: ";
  within(wr, "min_level", R.min_level, 1, c.rules.max_level);
  within(wr, "depths_per_level", R.depths_per_level, 1, kDelveDeepest);
  within(wr, "most_levels", R.most_levels, 0, 10);
  within(wr, "health_per_depth", R.health_per_depth, 0, 1);
  within(wr, "damage_per_depth", R.damage_per_depth, 0, 1);
  within(wr, "health_per_extra", R.health_per_extra, 0, 2);
  within(wr, "keeper_per_extra", R.keeper_per_extra, 0, 2);
  within(wr, "damage_per_extra", R.damage_per_extra, 0, 1);
  within(wr, "rooms", R.rooms, 4, 24);
  within(wr, "depths_per_room", R.depths_per_room, 1, kDelveDeepest);
  within(wr, "most_rooms", R.most_rooms, R.rooms, 24);
  within(wr, "pack", R.pack, 1, 6);
  within(wr, "need_share", R.need_share, 0.1, 1);
  within(wr, "falls", R.falls, 0, 50);
  within(wr, "linger_seconds", R.linger_seconds, 5, 300);
  within(wr, "xp", R.xp, 0, 100);
  within(wr, "xp_per_depth", R.xp_per_depth, 0, 10);
  within(wr, "xp_most", R.xp_most, R.xp, 200);
  within(wr, "coin", R.coin, 0, 10);
  within(wr, "coin_per_depth", R.coin_per_depth, 0, 1);
  within(wr, "tallies", R.tallies, 0, 20);
  within(wr, "depths_per_tally", R.depths_per_tally, 1, kDelveDeepest);
  within(wr, "most_tallies", R.most_tallies, R.tallies, 20);
  within(wr, "most_open", R.most_open, 1, 200);
  within(wr, "empty_seconds", R.empty_seconds, 10, 3600);
  within(wr, "list_size", R.list_size, 1, 20);
  within(wr, "goals_from", R.goals_from, 1, kDelveDeepest);
  within(wr, "goal_share", R.goal_share, 0, 1);
  within(wr, "wards", R.wards, 1, kDelveMostMarks);
  within(wr, "hold_waves", R.hold_waves, 1, 10);
  within(wr, "hold_seconds", R.hold_seconds, 5, 300);
  within(wr, "elder_every", R.elder_every, 0, kDelveDeepest);
  within(wr, "elder_xp", R.elder_xp, 1, 5);
  within(wr, "elder_tallies", R.elder_tallies, 0, 20);
  within(wr, "hoard_tallies", R.hoard_tallies, 0, 50);
  if (!std::is_sorted(R.twists_at.begin(), R.twists_at.end())) e.push_back(wr + "twists_at must rise");
  if (R.twists_at.size() > dc.twists.size()) e.push_back(wr + "twists_at asks for more twists than there are");

  int last = 0;
  for (const DelveTally& t : dc.tallies) {
    const ItemDef* it = c.find_item(t.item);
    if (!it) e.push_back("delves.tallies: unknown item '" + t.item + "'");
    else if (it->kind != "quest" || it->lore) e.push_back("delves.tallies: '" + t.item + "' must be a quest item one may have many of");
    if (t.level <= last || t.level > c.rules.max_level) e.emplace_back("delves.tallies: levels must rise, from 1 to max_level");
    last = t.level;
  }

  const auto words = [&e](const std::string& w, const std::string& id, const std::string& name, const std::string& text, std::set<std::string>& ids) {
    if (id.empty() || id.size() > 32) e.push_back(w + "id must be 1..32 characters");
    if (!ids.insert(id).second) e.push_back(w + "defined twice");
    if (name.empty() || name.size() > 40) e.push_back(w + "name must be 1..40 characters");
    if (text.empty() || text.size() > 160) e.push_back(w + "text must be 1..160 characters");
  };
  std::set<std::string> twist_ids;
  for (const DelveTwist& t : dc.twists) {
    const std::string w = "delve twist '" + t.id + "': ";
    words(w, t.id, t.name, t.text, twist_ids);
    for (const auto& [name, v] : {std::pair{"health", t.health}, {"damage", t.damage}, {"speed", t.speed}, {"pace", t.pace}, {"sight", t.sight}, {"rest", t.rest}, {"coin", t.coin}, {"pay", t.pay}})
      within(w, name, v, 0.25, 4);
    within(w, "crowd", t.crowd, 0, 3);
    if (t.clock != 0.0f) within(w, "clock", t.clock, 20, 600);
    const DelveTwist plain;
    if (t.health == plain.health && t.damage == plain.damage && t.speed == plain.speed && t.pace == plain.pace && t.sight == plain.sight && t.rest == plain.rest && t.coin == plain.coin &&
        t.crowd == 0 && t.clock <= 0.0f && !t.dark && !t.burst && !t.roam)
      e.push_back(w + "changes nothing but what a floor pays");
  }

  // Phase 76: what a floor may ask for, and what stands about on it that is nobody's foe.
  if (dc.goals.empty() || dc.goals.front().kind != DelveGoalKind::Hunt) e.emplace_back("delves.goals: the first must be the hunt");
  std::set<std::string> goal_ids;
  for (const DelveGoal& g : dc.goals) words("delve goal '" + g.id + "': ", g.id, g.name, g.text, goal_ids);
  if (dc.wards.empty()) e.emplace_back("delves.props: there must be a ward");
  for (const std::string& id : dc.wards) {
    const MobDef* m = c.find_mob(id);
    if (!m) e.push_back("delves.props: unknown ward '" + id + "'");
    else if (m->civilian || m->guard || m->aggro_radius > 0.0f || !m->charm_immune) e.push_back("delves.props: ward '" + id + "' must be there to be broken, and come at nobody");
  }
  if (dc.captives.empty()) e.emplace_back("delves.props: there must be a captive");
  std::vector<std::string> still = dc.captives;
  still.push_back(dc.lamp);
  still.push_back(dc.chest);
  for (const std::string& id : still) {
    const MobDef* m = c.find_mob(id);
    if (!m || !m->civilian) e.push_back("delves.props: '" + id + "' must be a mob nobody can fight (civilian)");
  }
  last = 0;
  std::set<std::string_view> lies;
  for (const DelveHoard& h : dc.hoards) {
    if (h.level <= last || h.level > c.rules.max_level) e.emplace_back("delves.hoards: levels must rise, from 1 to max_level");
    last = h.level;
    for (const auto* list : {&h.mystic, &h.martial}) {
      if (list->size() < 2) e.emplace_back("delves.hoards: at least two pieces are needed for those who cast, and for those who fight");
      for (const std::string& id : *list) {
        const ItemDef* it = c.find_item(id);
        if (!it) e.push_back("delves.hoards: unknown item '" + id + "'");
        else if (!it->equippable() || !it->lore || !it->classes.empty()) e.push_back("delves.hoards: '" + id + "' must be a piece of gear for any class, of which one has but one");
        if (!lies.insert(id).second) e.push_back("delves.hoards: '" + id + "' lies in two places");
      }
    }
  }
  if (R.elder_every > 0 && (dc.hoards.empty() || dc.hoards.front().level > R.min_level)) e.emplace_back("delves.hoards: there must be one for every floor with an elder keeper");

  if (static_cast<int>(dc.places.size()) <= kDelveWays) e.push_back("delves.places: at least " + std::to_string(kDelveWays + 1) + " are needed");  // (never the same twice running)
  std::set<std::string> place_ids;
  std::set<std::string> kept;
  for (const DelvePlace& p : dc.places) {
    const std::string w = "delve place '" + p.id + "': ";
    words(w, p.id, p.name, p.text, place_ids);
    if (c.find_zone(p.id)) e.push_back(w + "is a zone's id");
    if (const std::string why = check_dungeon_params(delve_layout(p, R.rooms, 1)); !why.empty()) e.push_back(w + why);
    std::set<std::string> looks;
    std::set<std::string> folk;
    for (const std::string& id : p.folk) {
      const MobDef* m = c.find_mob(id);
      if (!m) {
        e.push_back(w + "folk names unknown mob '" + id + "'");
        continue;
      }
      if (!folk.insert(id).second) e.push_back(w + "folk names '" + id + "' twice");
      if (m->guard || m->civilian || m->boss || m->named || std::find(dc.wards.begin(), dc.wards.end(), id) != dc.wards.end()) e.push_back(w + "folk names '" + id + "', which is not one of many");
      looks.insert(m->model);
    }
    if (looks.size() < 3) e.push_back(w + "needs at least 3 kinds of folk that do not look the same");
    if (p.keepers.empty()) e.push_back(w + "needs a keeper");
    if (R.elder_every > 0 && p.elders.empty()) e.push_back(w + "needs an elder keeper");
    std::vector<std::string> all = p.keepers;
    all.insert(all.end(), p.elders.begin(), p.elders.end());
    for (const std::string& id : all) {
      const MobDef* m = c.find_mob(id);
      if (!m) e.push_back(w + "names unknown keeper '" + id + "'");
      else if (!m->named || m->boss) e.push_back(w + "keeper '" + id + "' must be named, and no dungeon's boss");
      if (!kept.insert(id).second) e.push_back(w + "keeper '" + id + "' keeps another place already");
    }
  }
}

}  // namespace content_detail

}  // namespace ef::game
