#include "game/events.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>
#include <utility>

#include "game/content.hpp"
#include "game/content_parser.hpp"
#include "game/rules.hpp"

namespace ef::game {

bool parse_event_kind(std::string_view name, EventKind& out) {
  if (name == "march") out = EventKind::March;
  else if (name == "rift") out = EventKind::Rift;
  else if (name == "giant") out = EventKind::Giant;
  else if (name == "siege") out = EventKind::Siege;
  else return false;
  return true;
}

const char* event_kind_text(EventKind k) {
  switch (k) {
    case EventKind::March: return "raid";
    case EventKind::Rift: return "rift";
    case EventKind::Giant: return "wandering giant";
    case EventKind::Siege: return "city attack";
  }
  return "";
}

const EventDef* EventContent::find(std::string_view id) const {
  const auto it = std::find_if(events.begin(), events.end(), [&](const EventDef& e) { return e.id == id; });
  return it == events.end() ? nullptr : &*it;
}

const EventToken* EventContent::token_for(const EventDef& e) const {
  const EventToken* best = nullptr;
  for (const EventToken& t : tokens)
    if (t.level <= e.max_level) best = &t;
  return best;
}

// ---------------------------------------------------------------- how big it is

namespace {
int extra_players(const EventRules& r, int players) { return std::clamp(players, 1, std::max(1, r.most_counted)) - 1; }
}  // namespace

int event_company(int players, int companions) { return players <= 0 ? 0 : players + std::max(0, companions) / 2; }

float event_health_mult(const EventRules& r, int players) { return 1.0f + r.health_per_extra * static_cast<float>(extra_players(r, players)); }

int event_pack_size(const EventRules& r, int base, int players) {
  if (base <= 0) return 0;
  const float size = static_cast<float>(base) * (1.0f + r.pack_per_extra * static_cast<float>(extra_players(r, players)));
  return std::max(base, static_cast<int>(std::floor(size + 0.001f)));
}

int siege_blow(const EventRules& r, int full_health, bool by_guard, bool at_leader) {
  const float share = !by_guard ? r.raider_blow : at_leader ? r.watch_blow_leader : r.watch_blow;
  return std::max(1, static_cast<int>(std::lround(static_cast<float>(std::max(0, full_health)) * share)));
}

// ---------------------------------------------------------------- who did what

double event_score(const EventRules& r, const EventPart& p) {
  return p.dealt + p.healed * static_cast<double>(r.heal_share) + p.taken * static_cast<double>(r.taken_share);
}

namespace {
constexpr double kLeastShare = 0.05;  // of an even share
}

int event_tier(const EventRules& r, double score, double total, int players) {
  if (score <= 0.0 || total <= 0.0 || players <= 0) return 0;
  const double share = score / (total / static_cast<double>(players));
  if (share < kLeastShare) return 0;  // Phase 68: one scratch is not a part in it
  if (share >= static_cast<double>(r.great_share)) return 3;
  return share >= static_cast<double>(r.good_share) ? 2 : 1;
}

const char* event_tier_text(int tier) {
  switch (tier) {
    case 1: return "You lent a hand.";
    case 2: return "You did your share.";
    case 3: return "You were among the foremost.";
    default: return "";
  }
}

EventReward event_reward(const EventRules& r, int tier, int level, bool won) {
  EventReward out;
  if (tier < 1) return out;
  const auto t = static_cast<std::size_t>(std::min(tier, 3) - 1);
  const double share = won ? 1.0 : static_cast<double>(r.lost_share);
  const double base = 10.0 + static_cast<double>(level) * static_cast<double>(level) * 1.0;
  out.xp_levels = static_cast<double>(r.xp[t]) * share;
  out.coin = static_cast<int>(std::lround(base * static_cast<double>(r.coin[t]) * share));
  out.tokens = won ? r.tokens[t] : 0;
  return out;
}

bool event_counts_for(int max_level, int level, const ConRules& con) { return con_color(level, max_level, con) != Con::Grey; }

bool event_open_to(const EventDef& e, int level, const ConRules& con) {
  return level >= e.min_level - kEventLevelsShort && event_counts_for(e.max_level, level, con);
}

// ---------------------------------------------------------------- what comes next

std::string event_stakes(const EventDef& next, const Content& c) {
  const ZoneDef* z = c.find_zone(next.zone);
  const std::string where = z ? z->name : next.zone;
  return next.kind == EventKind::Siege ? "If it is lost, " + where + " is next." : "If it is lost, worse will follow.";
}

void EventDirector::over(const EventDef& e, double now, Rng& rng, const EventDef* next) {
  const double gap = static_cast<double>(rules_.gap_min) + rng.uniform() * static_cast<double>(std::max(0.0f, rules_.gap_max - rules_.gap_min));
  follows_ = next;
  next_at_ = now + (next ? static_cast<double>(rules_.follow_seconds) : gap);
  std::erase(last_, e.id);
  last_.push_back(e.id);
  if (last_.size() > kRemembered) last_.erase(last_.begin());
}

const EventDef* EventDirector::pick(const std::vector<EventDef>& events, const std::vector<int>& levels, double now, Rng& rng, const ConRules& con) {
  if (now < next_at_ || (levels.empty() && !follows_)) return nullptr;
  if (const EventDef* e = std::exchange(follows_, nullptr); e) {
    if (std::any_of(levels.begin(), levels.end(), [&](int l) { return event_open_to(*e, l, con); })) return e;
    next_at_ = now + static_cast<double>(rules_.gap_min);  // those it would have been for have gone: it comes to nothing
    return nullptr;
  }
  std::vector<std::pair<const EventDef*, int>> fit;
  for (const EventDef& e : events) {
    if (e.only_after) continue;
    const auto suits = static_cast<int>(std::count_if(levels.begin(), levels.end(), [&](int l) { return l >= e.min_level && l <= e.max_level; }));
    if (suits > 0) fit.emplace_back(&e, suits);
  }
  if (fit.empty()) return nullptr;
  // Leave out what was on lately, the latest first, for as long as something is left.
  for (auto it = last_.rbegin(); it != last_.rend() && fit.size() > 1; ++it)
    std::erase_if(fit, [&](const auto& f) { return f.first->id == *it; });
  int all = 0;
  for (const auto& [e, n] : fit) all += n;
  int roll = rng.range(1, all);
  for (const auto& [e, n] : fit) {
    roll -= n;
    if (roll <= 0) return e;
  }
  return fit.back().first;
}

// ---------------------------------------------------------------- content/events.json

namespace content_detail {

namespace {

EventPoint parse_point(Parser& p, const json& j, const std::string& w) {
  EventPoint out;
  if (!j.is_array() || j.size() != 2 || !j[0].is_number() || !j[1].is_number()) {
    p.error(w + ": a point must be [x, z]");
    return out;
  }
  const double x = j[0].get<double>();
  const double z = j[1].get<double>();
  if (!std::isfinite(x) || !std::isfinite(z) || std::fabs(x) > 1e5 || std::fabs(z) > 1e5) {
    p.error(w + ": a point must be [x, z]");
    return out;
  }
  return {static_cast<float>(x), static_cast<float>(z)};
}

EventPack parse_pack(Parser& p, const json& j, const std::string& w) {
  EventPack out;
  out.mobs = p.str_list(j, "mobs", w);
  out.count = p.integer(j, "count", w, 0);
  return out;
}

template <typename T, typename Read>
void parse_tiers(Parser& p, const json& r, const char* key, T (&out)[3], Read read) {
  if (!r.contains(key)) return;
  const json& j = r.at(key);
  if (!j.is_array() || j.size() != 3 || !std::all_of(j.begin(), j.end(), read)) return p.error("events.rules." + std::string(key) + ": must be three numbers, one for each tier");
  for (std::size_t i = 0; i < 3; ++i) {
    const double v = j[i].get<double>();
    if (!std::isfinite(v) || std::fabs(v) > 1e6) return p.error("events.rules." + std::string(key) + ": must be three numbers, one for each tier");
    out[i] = static_cast<T>(v);
  }
}

EventDef parse_event(Parser& p, const json& j, const std::string& w) {
  EventDef e;
  e.id = p.str(j, "id", w);
  if (const std::string kind = p.str(j, "kind", w); !parse_event_kind(kind, e.kind)) p.error(w + ": kind must be march, rift, giant or siege");
  e.name = p.str(j, "name", w);
  e.zone = p.str(j, "zone", w);
  e.place = p.str(j, "place", w);
  e.min_level = p.integer(j, "min_level", w, 1);
  e.max_level = p.integer(j, "max_level", w, 1);
  e.seconds = p.num(j, "seconds", w, e.seconds);
  e.call = p.str(j, "call", w);
  e.goal = p.str(j, "goal", w);
  e.won = p.str(j, "won", w);
  e.lost = p.str(j, "lost", w);
  if (!j.is_object() || !j.contains("way") || !j.at("way").is_array()) {
    p.error(w + ": 'way' must be a list of [x, z] points");
  } else {
    for (const auto& pt : j.at("way")) {
      if (e.way.size() >= 256) break;  // (refused below)
      e.way.push_back(parse_point(p, pt, w + ".way"));
    }
  }
  const SpawnPoint at = p.spawn(j, "muster", w);
  e.muster = {at.x, at.z};
  e.muster_yaw = at.yaw;
  if (j.is_object() && j.contains("waves")) {
    if (!j.at("waves").is_array()) p.error(w + ": 'waves' must be a list");
    else
      for (const auto& one : j.at("waves")) {
        if (e.waves.size() >= 32) break;  // (refused below)
        e.waves.push_back(parse_pack(p, one, w + ".waves"));
      }
  }
  e.wave_seconds = p.opt(j, "wave_seconds", w, e.wave_seconds);
  e.bears = p.integer(j, "bears", w, 0, false);
  e.shard = p.str(j, "shard", w, false);
  if (j.is_object() && j.contains("through")) e.through = parse_pack(p, j.at("through"), w + ".through");
  e.through_seconds = p.opt(j, "through_seconds", w, e.through_seconds);
  e.leader = p.str(j, "leader", w, false);
  if (j.is_object() && j.contains("watch")) {
    const json& watch = j.at("watch");
    e.watch = p.str(watch, "mob", w + ".watch");
    if (!watch.is_object() || !watch.contains("posts") || !watch.at("posts").is_array()) p.error(w + ".watch: 'posts' must be a list of [x, z] points");
    else
      for (const auto& pt : watch.at("posts")) {
        if (e.posts.size() >= 32) break;  // (refused below)
        e.posts.push_back(parse_point(p, pt, w + ".watch.posts"));
      }
  }
  e.if_lost = p.str(j, "if_lost", w, false);
  e.only_after = p.boolean(j, "only_after", w, false, false);
  return e;
}

}  // namespace

void parse_events(Parser& p, const ContentDocs& docs, Content& c) {
  if (docs.events.is_null()) return;  // (test content)
  if (!docs.events.is_object() || !docs.events.contains("rules") || !docs.events.at("rules").is_object()) return p.error("events.json: a 'rules' object is required");
  const json& r = docs.events.at("rules");
  const std::string wr = "events.rules";
  EventRules& R = c.events.rules;
  const std::pair<const char*, float*> numbers[] = {
      {"first_seconds", &R.first_seconds}, {"gap_min", &R.gap_min}, {"gap_max", &R.gap_max}, {"muster_seconds", &R.muster_seconds},
      {"linger_seconds", &R.linger_seconds}, {"radius", &R.radius}, {"health_per_extra", &R.health_per_extra}, {"pack_per_extra", &R.pack_per_extra},
      {"taken_share", &R.taken_share}, {"heal_share", &R.heal_share}, {"good_share", &R.good_share}, {"great_share", &R.great_share}, {"lost_share", &R.lost_share},
      {"follow_seconds", &R.follow_seconds}, {"watch_blow", &R.watch_blow}, {"watch_blow_leader", &R.watch_blow_leader}, {"raider_blow", &R.raider_blow},
      {"watch_hits", &R.watch_hits}, {"arrive_grace", &R.arrive_grace}};
  for (const auto& [key, at] : numbers) *at = p.opt(r, key, wr, *at);
  R.most_counted = p.integer(r, "most_counted", wr, R.most_counted, false);
  parse_tiers(p, r, "xp", R.xp, [](const json& v) { return v.is_number(); });
  parse_tiers(p, r, "coin", R.coin, [](const json& v) { return v.is_number(); });
  parse_tiers(p, r, "tokens", R.tokens, [](const json& v) { return v.is_number_integer(); });
  if (const auto* list = p.list(docs.events, "tokens", "events.json"))
    for (std::size_t i = 0; i < list->size(); ++i) {
      const std::string w = "events.tokens[" + std::to_string(i) + "]";
      c.events.tokens.push_back({p.integer((*list)[i], "level", w, 1), p.str((*list)[i], "item", w)});
    }
  if (const auto* list = p.list(docs.events, "events", "events.json"))
    for (std::size_t i = 0; i < list->size(); ++i) c.events.events.push_back(parse_event(p, (*list)[i], "events[" + std::to_string(i) + "]"));
}

void validate_events(const Content& c, std::vector<std::string>& e) {
  const EventContent& ec = c.events;
  if (ec.events.empty() && ec.tokens.empty()) return;  // (test content)
  const EventRules& R = ec.rules;
  const auto within = [&e](const char* name, auto v, auto lo, auto hi) {
    if (!(static_cast<double>(v) >= static_cast<double>(lo) && static_cast<double>(v) <= static_cast<double>(hi))) e.push_back("events.rules: " + std::string(name) + " is out of range");
  };
  within("first_seconds", R.first_seconds, 0, 86400);
  within("gap_min", R.gap_min, 60, 86400);
  within("gap_max", R.gap_max, R.gap_min, 86400);
  within("muster_seconds", R.muster_seconds, 10, 1800);
  within("linger_seconds", R.linger_seconds, 15, 120);  // (longer than any raider's poison lasts: Zone::event_fell_at_gate)
  within("radius", R.radius, 20, 200);
  within("health_per_extra", R.health_per_extra, 0, 2);
  within("pack_per_extra", R.pack_per_extra, 0, 2);
  within("most_counted", R.most_counted, 1, 72);
  within("taken_share", R.taken_share, 0, 2);
  within("heal_share", R.heal_share, 0, 2);
  within("good_share", R.good_share, 0, 1);
  within("great_share", R.great_share, R.good_share, 1);
  within("lost_share", R.lost_share, 0, 1);
  within("follow_seconds", R.follow_seconds, 10, 3600);
  within("watch_blow", R.watch_blow, 0.001f, 0.5);
  within("watch_blow_leader", R.watch_blow_leader, 0.0001f, 0.5);
  within("raider_blow", R.raider_blow, 0.001f, 0.5);
  within("watch_hits", R.watch_hits, 0, 1);
  within("arrive_grace", R.arrive_grace, 0, 60);
  for (std::size_t i = 0; i < 3; ++i) {
    within("xp", R.xp[i], i ? R.xp[i - 1] : 0.0f, 1);
    within("coin", R.coin[i], i ? R.coin[i - 1] : 0.0f, 10);
    within("tokens", R.tokens[i], i ? R.tokens[i - 1] : 0, 20);
  }
  int last = 0;
  for (const EventToken& t : ec.tokens) {
    const ItemDef* it = c.find_item(t.item);
    if (!it) e.push_back("events.tokens: unknown item '" + t.item + "'");
    else if (it->kind != "quest" || it->lore) e.push_back("events.tokens: '" + t.item + "' must be a quest item one may have many of");
    if (t.level <= last || t.level > c.rules.max_level) e.emplace_back("events.tokens: levels must rise, from 1 to max_level");
    last = t.level;
  }
  std::set<std::string> ids;
  for (const EventDef& v : ec.events) {
    const std::string w = "event '" + v.id + "': ";
    if (v.id.empty() || v.id.size() > 32) e.push_back(w + "id must be 1..32 characters");
    if (!ids.insert(v.id).second) e.push_back(w + "defined twice");
    if (v.name.empty() || v.name.size() > 48) e.push_back(w + "name must be 1..48 characters");
    if (v.place.empty() || v.place.size() > 64 || v.goal.empty() || v.goal.size() > 64) e.push_back(w + "place and goal must be 1..64 characters");
    for (const auto* text : {&v.call, &v.won, &v.lost})
      if (text->empty() || text->size() > 200) e.push_back(w + "call, won and lost must be 1..200 characters");
    if (v.min_level < 1 || v.max_level < v.min_level || v.max_level > c.rules.max_level) e.push_back(w + "levels must be 1..max_level, min first");
    if (!(v.seconds >= 60.0f && v.seconds <= 3600.0f)) e.push_back(w + "seconds must be 60..3600");
    const ZoneDef* z = c.find_zone(v.zone);
    if (!z) {
      e.push_back(w + "unknown zone '" + v.zone + "'");
      continue;
    }
    const bool siege = v.kind == EventKind::Siege;
    if (z->has_dungeon || (z->kind == "hub") != siege) e.push_back(w + (siege ? "only a city's gate is attacked, not '" : "events are for the open country, not '") + v.zone + "'");
    const auto inside = [&](const EventPoint& at) { return at.x > z->min_x && at.x < z->max_x && at.z > z->min_z && at.z < z->max_z; };
    if (!std::all_of(v.way.begin(), v.way.end(), inside) || !inside(v.muster)) e.push_back(w + "its way or muster point is outside the zone");
    const auto mob = [&](const std::string& id, const char* what, bool lead) {
      const MobDef* m = c.find_mob(id);
      if (!m) return e.push_back(w + what + " names unknown mob '" + id + "'");
      if (m->guard || m->civilian) e.push_back(w + what + " names '" + id + "', which is no monster");
      if (m->boss && !lead) e.push_back(w + what + " names '" + id + "', a boss");
    };
    const auto pack = [&](const EventPack& k, const char* what) {
      if (k.mobs.empty() || k.count < 1 || k.count > 12) e.push_back(w + what + " needs mobs and a count of 1..12");
      for (const auto& id : k.mobs) mob(id, what, false);
    };
    if (!v.leader.empty()) mob(v.leader, "leader", true);
    const bool march = event_has_waves(v.kind);
    const bool rift = v.kind == EventKind::Rift;
    if (march != !v.waves.empty()) e.push_back(w + "a march, and only a march, has waves");
    if (march) {
      if (v.waves.size() > 12) e.push_back(w + "at most 12 waves");
      for (const EventPack& k : v.waves) pack(k, "waves");
      if (v.bears < 1 || v.bears > 100) e.push_back(w + "a march needs 'bears' of 1..100");
      if (!(v.wave_seconds >= 10.0f && v.wave_seconds <= 300.0f)) e.push_back(w + "wave_seconds must be 10..300");
    } else if (v.bears != 0) {
      e.push_back(w + "only a march has 'bears'");
    }
    if (rift != !v.shard.empty()) e.push_back(w + "a rift, and only a rift, has a shard");
    if (rift) {
      mob(v.shard, "shard", false);
      pack(v.through, "through");
      if (!(v.through_seconds >= 3.0f && v.through_seconds <= 120.0f)) e.push_back(w + "through_seconds must be 3..120");
      if (v.way.empty() || v.way.size() > 8) e.push_back(w + "a rift has 1..8 shards");
    } else {
      if (!v.through.mobs.empty()) e.push_back(w + "only a rift lets creatures through");
      if (v.way.size() < 2 || v.way.size() > 64) e.push_back(w + "its way needs 2..64 points");
    }
    if (v.kind == EventKind::Giant && v.leader.empty()) e.push_back(w + "a giant needs a leader (itself)");
    if (siege != !v.watch.empty()) e.push_back(w + "an attack on a city, and only that, has a watch");
    if (siege) {
      if (const MobDef* m = c.find_mob(v.watch); !m || !m->guard) e.push_back(w + "watch names '" + v.watch + "', which is no guard");
      if (v.posts.empty() || v.posts.size() > 12) e.push_back(w + "its watch needs 1..12 posts");
      if (!std::all_of(v.posts.begin(), v.posts.end(), inside)) e.push_back(w + "a post of its watch is outside the zone");
    }
    if (const EventDef* next = v.if_lost.empty() ? nullptr : ec.find(v.if_lost); !v.if_lost.empty() && !next) e.push_back(w + "if_lost names unknown event '" + v.if_lost + "'");
    if (v.only_after && std::none_of(ec.events.begin(), ec.events.end(), [&](const EventDef& o) { return o.if_lost == v.id; })) e.push_back(w + "it only comes after another, but none leads to it");
    // (What comes of losing one must come to an end.)
    const EventDef* at = &v;
    for (std::size_t n = 0; at && n <= ec.events.size(); ++n) at = at->if_lost.empty() ? nullptr : ec.find(at->if_lost);
    if (at) e.push_back(w + "losing it leads round in a circle");
  }
}

}  // namespace content_detail

}  // namespace ef::game
