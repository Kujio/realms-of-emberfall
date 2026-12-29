// Phase 37: town life you can hear. Townsfolk and guards say a line now and then (social.json town.barks) when
// someone is near enough to hear it, answer a player who hails them, and townsfolk run indoors from a fight,
// crying out for the watch, which comes.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "game/zone.hpp"

namespace ef::game {

namespace {

// At most n bytes, cut at a character boundary (never inside a UTF-8 sequence).
std::string clip(const std::string& s, std::size_t n) {
  if (s.size() <= n) return s;
  while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;  // s[n] continues a character: back off
  return s.substr(0, n);
}

// "an Emberhold townsman" -> "An Emberhold townsman", for the start of a sentence.
std::string capitalized(std::string s) {
  if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 'a' + 'A');
  return s;
}

float facing(float dx, float dz) { return std::atan2(-dx, -dz); }  // as zone_mobs.cpp's yaw_toward: forward is -Z at yaw 0

bool calm_state(AiState s) { return s == AiState::Idle || s == AiState::Wander; }
bool fighting_state(AiState s) { return s == AiState::Chase || s == AiState::Aggro || s == AiState::Flee; }

}  // namespace

bool Zone::off_duty(const MobEntity& m) const {
  return m.spawn_index < groups_.size() && m.owner == 0 && (m.frightened || !on_duty(groups_[m.spawn_index]));
}

const BarkSet* Zone::barks_of(const MobEntity& m) const {
  const int i = m.def ? m.def->bark_set : -1;
  const auto& sets = content_.social.barks;
  return i >= 0 && static_cast<std::size_t>(i) < sets.size() ? &sets[static_cast<std::size_t>(i)] : nullptr;
}

void Zone::say_near(const MobEntity& m, const std::string& text, ZoneSink& sink, EntityId asked) {
  if (text.empty()) return;
  const float radius = content_.social.bark_radius;
  scratch_near_.clear();
  grid_.query(m.pos.x, m.pos.z, radius, scratch_near_);
  proto::encode_packet_into(proto::ChatMessage{kChatSay, clip(m.def->name, 32), clip(text, 256), m.id}, send_buf_);
  bool reached = false;
  for (EntityId id : scratch_near_) {
    const PlayerEntity* p = find(id);
    if (!p || horizontal_distance(p->pos, m.pos) > radius) continue;
    if (id == asked) reached = true;
    else if (!sink.zone_hears(*p, kChatSay)) continue;  // Say switched off: no town chatter either
    sink.zone_send(*p, proto::ChatMessage::kChannel, send_buf_);
  }
  // The one who asked hears the answer even with Say off, or from beyond the bark's reach.
  if (const PlayerEntity* p = asked != 0 && !reached ? find(asked) : nullptr) sink.zone_send(*p, proto::ChatMessage::kChannel, send_buf_);
}

bool Zone::heard_near(const MobEntity& m, ZoneSink& sink) {
  const float radius = content_.social.bark_radius;
  scratch_near_.clear();
  grid_.query(m.pos.x, m.pos.z, radius, scratch_near_);
  return std::any_of(scratch_near_.begin(), scratch_near_.end(), [&](EntityId id) {
    const PlayerEntity* p = find(id);
    return p && horizontal_distance(p->pos, m.pos) <= radius && sink.zone_hears(*p, kChatSay);
  });
}

// Phase 47: a townsperson on its errands, as it comes to a stop of its route or sets off from one. What it carried
// there it sets down; about two times in three it sets off with something to take to the next. Off duty it keeps
// what it has until it is home (one running from a fight has dropped it already).
// Phase 48: what it sets down lies there a while, and setting off it takes up what has waited there since an earlier
// visit, if anything has. With only what it has just brought lying there, it mostly goes on with empty hands.
void Zone::townsperson_load(MobEntity& m, AiState was, ZoneSink& sink) {
  constexpr double kLoaded = 0.65;
  constexpr double kJustUnloaded = 0.35;
  constexpr double kSays = 0.25;  // how often it says so as it puts one down (their day's talk comes first)
  if (off_duty(m)) return;
  if (m.shop != ShopStep::None) return;  // Phase 51: on its way to a hawker's tray, or there
  if (m.state == AiState::Idle && was == AiState::Wander && m.bought) {  // Phase 51: at its next stop it puts it away
    m.bought = nullptr;
    return;
  }
  if (m.state == AiState::Wander && was == AiState::Idle) {
    if (m.carry >= 0 || m.bought) return;
    auto& laid = groups_[m.spawn_index].laid;
    const bool unloaded = std::any_of(laid.begin(), laid.end(), [](const auto& l) { return l.fresh; });
    m.carry = take_up_load(m);
    for (auto& l : laid) l.fresh = false;  // (from its next visit on, it waits to be taken up)
    if (m.carry < 0 && rng_.chance(unloaded ? kJustUnloaded : kLoaded)) m.carry = rng_.range(0, static_cast<int>(m.def->loads.size()) - 1);
  } else if (m.state == AiState::Idle && was == AiState::Wander && m.carry >= 0) {
    lay_load(m, m.pos, true);
    m.carry = -1;
    const BarkSet* b = barks_of(m);
    if (b && !b->set_down.empty() && tick_ >= bark_quiet_until_ && rng_.chance(kSays) && heard_near(m, sink)) {
      say_near(m, b->set_down[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->set_down.size()) - 1))], sink);
      bark_quiet_until_ = tick_ + ticks(content_.social.bark_gap_seconds);
    }
  }
}

// Phase 48: beside `by`, where nobody has to walk round it: of the eight places an arm's length off, the one on open
// ground (clear of walls, folk who stand there and other loads) farthest from every route through the zone.
void Zone::lay_load(MobEntity& m, const Vec3& by, bool fresh) {
  constexpr float kReach = 0.85f;
  constexpr float kRoom = 0.35f;       // how far a load reaches from its middle, at most
  constexpr float kClear = 0.55f;      // and how far that middle keeps from any walk, at least
  constexpr float kStop = 2.5f;        // loads this near one another lie at the same stop...
  constexpr std::size_t kAtStop = 2;   // ...which takes this many
  constexpr std::size_t kMostLaid = 3;  // along one route: a city has a dozen or so (CampStock carries 8)
  if (m.carry < 0 || m.spawn_index >= groups_.size() || static_cast<std::size_t>(m.carry) >= m.def->loads.size()) return;
  SpawnGroup& g = groups_[m.spawn_index];
  if (m.def != g.def || camp_of(m)) return;  // (the group's loads are its definition's; a camp's message carries its own piles)
  const Bounds b = bounds();
  const auto to_leg = [](const Vec3& p, const Vec3& u, const Vec3& v) {  // how far p is from the walk from u to v
    const float dx = v.x - u.x;
    const float dz = v.z - u.z;
    const float len2 = dx * dx + dz * dz;
    const float k = len2 > 1e-6f ? std::clamp(((p.x - u.x) * dx + (p.z - u.z) * dz) / len2, 0.0f, 1.0f) : 0.0f;
    return std::hypot(p.x - (u.x + dx * k), p.z - (u.z + dz * k));
  };
  float best = -1.0f;
  Vec3 at{};
  for (int i = 0; i < 8; ++i) {
    const float a = static_cast<float>(i) * kPi / 4.0f;
    const Vec3 p{by.x + std::cos(a) * kReach, 0.0f, by.z + std::sin(a) * kReach};
    if (p.x < b.min_x || p.x > b.max_x || p.z < b.min_z || p.z > b.max_z || !nav_.walkable(p.x, p.z) || !collision_.segment_clear(by, p)) continue;
    if (horizontal_distance(settle(p, kRoom), p) > 0.01f) continue;
    const auto on_it = [&](const Vec3& who) { return horizontal_distance(who, p) < 0.9f; };
    if (std::any_of(npcs_.begin(), npcs_.end(), [&](const auto& n) { return on_it(n.second.pos); }) ||
        std::any_of(players_.begin(), players_.end(), [&](const auto& o) { return on_it(o.second.pos); }) ||
        std::any_of(mobs_.begin(), mobs_.end(), [&](const auto& o) { return o.first != m.id && o.second.alive() && on_it(o.second.pos); }))
      continue;
    bool taken = false;
    float clear = 2.0f;
    for (const SpawnGroup& o : groups_) {
      taken = taken || std::any_of(o.laid.begin(), o.laid.end(), [&](const auto& l) { return horizontal_distance(l.pos, p) < 2.0f * kRoom; });
      const std::size_t n = o.route.size();
      for (std::size_t k = 0; k + 1 < n + (o.spawn.loop ? 1 : 0); ++k) clear = std::min(clear, to_leg(p, o.route[k], o.route[(k + 1) % n]));
    }
    if (taken || clear < kClear || clear <= best) continue;
    best = clear;
    at = p;
  }
  if (best < 0.0f) return;  // no room: it is taken in somewhere
  const auto here = [&](const SpawnGroup::LaidLoad& l) { return horizontal_distance(l.pos, at) < kStop; };
  if (static_cast<std::size_t>(std::count_if(g.laid.begin(), g.laid.end(), here)) >= kAtStop) g.laid.erase(std::find_if(g.laid.begin(), g.laid.end(), here));
  if (g.laid.size() >= kMostLaid) g.laid.erase(g.laid.begin());
  const auto& s = content_.social;
  const float lies = s.load_min_seconds + static_cast<float>(rng_.uniform()) * (s.load_max_seconds - s.load_min_seconds);
  // (Its +Z, the side that was toward the one who carried it, is away from them now: turned to face them.)
  g.laid.push_back({m.carry, at, std::atan2(by.x - at.x, by.z - at.z), tick_ + std::max<std::uint32_t>(1, ticks(lies)), fresh});
  g.stock_dirty = true;
  if (fresh) {  // it bends to it
    m.yaw = facing(at.x - m.pos.x, at.z - m.pos.z);
    m.changed_tick = tick_;
  }
}

int Zone::take_up_load(const MobEntity& m) {
  constexpr double kTakes = 0.85;
  if (m.spawn_index >= groups_.size()) return -1;
  SpawnGroup& g = groups_[m.spawn_index];
  if (m.def != g.def) return -1;
  const auto it = std::find_if(g.laid.begin(), g.laid.end(), [&](const auto& l) { return !l.fresh && horizontal_distance(l.pos, m.pos) < 2.0f; });
  if (it == g.laid.end() || !rng_.chance(kTakes)) return -1;
  const int load = it->load;
  g.laid.erase(it);
  g.stock_dirty = true;
  return load;
}

void Zone::mob_bark(MobEntity& m, ZoneSink& sink) {
  const BarkSet* b = barks_of(m);
  if (!b || tick_ < m.next_bark_tick) return;
  const bool first = m.next_bark_tick == 0;
  // Another talker spoke a moment ago: this one keeps its line for when the town's quiet gap is over.
  if (!first && tick_ < bark_quiet_until_) {
    m.next_bark_tick = bark_quiet_until_;
    return;
  }
  const float wait = b->every_min + static_cast<float>(rng_.uniform()) * (b->every_max - b->every_min);
  m.next_bark_tick = tick_ + std::max<std::uint32_t>(1, ticks(wait));
  if (first || m.frightened || dozing(m) || !calm_state(m.state)) return;  // (a fresh spawn waits a while; Phase 39: the asleep say nothing)
  if (m.chat != ChatStep::None || m.shop != ShopStep::None) return;  // Phase 52: in a talk with another (or at the tray), not to the street
  // Phase 39: at night only a camp's watch talks (the rest are asleep, on their way to bed, or up after a cry).
  if (night_ && m.camp_seat > 0 && camp_of(m)) return;
  // Walking home at the end of its hours, it talks of that; otherwise of the day or the night.
  const std::vector<std::string>& lines = off_duty(m) ? b->homeward : (night_ ? b->night : b->day);
  // Phase 46: a hawker at work may cry its wares.
  const bool hawks = &lines == &b->day && m.service.def && m.service.def->tray_lines > 0 && !b->hawk.empty();
  if (lines.empty() && !hawks) return;
  // Only with someone near enough to hear it.
  if (!heard_near(m, sink)) {  // nobody near listens on Say: keep the line (and the town's quiet gap) for someone who does
    m.next_bark_tick = tick_ + ticks(1.0f);  // ...and look again in a second, not in a minute or two
    return;
  }
  std::string line;
  // One of the goods on its tray (that it still has), every other time, or always if it has no other lines.
  if (hawks && (lines.empty() || rng_.chance(0.5))) {
    std::vector<const ItemDef*> out;
    for (const auto& s : vendor_state(m.service).stock)
      if (s.tray && s.count != 0) out.push_back(s.item);
    if (!out.empty()) {
      line = b->hawk[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->hawk.size()) - 1))];
      const std::string& ware = out[static_cast<std::size_t>(rng_.range(0, static_cast<int>(out.size()) - 1))]->name;
      for (std::size_t at = line.find("{ware}"); at != std::string::npos; at = line.find("{ware}", at + ware.size())) line.replace(at, 6, ware);
    }
  }
  if (line.empty()) {
    if (lines.empty()) return;  // (all sold out, and nothing else to say)
    line = lines[static_cast<std::size_t>(rng_.range(0, static_cast<int>(lines.size()) - 1))];
  }
  say_near(m, line, sink);
  bark_quiet_until_ = tick_ + ticks(content_.social.bark_gap_seconds);
}

EntityId Zone::fight_near(const Vec3& at, float radius, bool for_watch) {
  // A pet at work fights too: once it has engaged its foe (an order alone is not a fight yet), while that foe
  // is still there to fight (a stun can leave a stale target behind).
  auto pet_at_work = [&](const MobEntity& o) {
    if (!o.is_pet() || o.pet_target == 0) return false;
    const MobEntity* f = find_mob(o.pet_target);
    return f && f->alive() && !f->away && !f->def->practice && f->state != AiState::Leash && f->threat.contains(o.id);
  };
  scratch_near_.clear();
  grid_.query(at.x, at.z, radius, scratch_near_);
  EntityId pick = 0;
  float best = 0.0f;
  for (EntityId id : scratch_near_) {
    const MobEntity* o = find_mob(id);
    if (!o || !o->alive() || o->away || o->def->civilian || (for_watch && o->is_pet())) continue;
    if (!fighting_state(o->state) && !pet_at_work(*o)) continue;
    const float d = horizontal_distance(o->pos, at);
    if (d > radius || (pick != 0 && d >= best) || !collision_.segment_clear(at, o->pos)) continue;  // seen, not heard through a wall
    pick = o->id;
    best = d;
  }
  return pick;
}

void Zone::townsfolk_watch(MobEntity& m, ZoneSink& sink) {
  // Only someone with a door to run to (a hand-placed townsperson has none, and stays put).
  if (m.spawn_index >= groups_.size() || m.owner != 0 || m.frightened) return;
  const EntityId fighter = fight_near(m.pos, content_.social.fear_radius);
  if (fighter == 0) return;
  m.frightened = true;  // off duty from now: mob_think sends it home along its route, running
  m.pause_until = 0;
  if (!m.def->keeps_load) {  // Phase 47: it drops its load to run
    lay_load(m, m.pos, false);  // (Phase 48: there it lies)
    m.carry = -1;
  }
  m.bought = nullptr;  // Phase 51: what it bought goes with it
  end_shop(m);
  end_chat(m);  // Phase 52: and any word it was having
  if (tick_ >= alarm_quiet_until_)
    if (const BarkSet* b = barks_of(m); b && !b->alarm.empty()) {
      say_near(m, b->alarm[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->alarm.size()) - 1))], sink);
      alarm_quiet_until_ = tick_ + ticks(content_.social.alarm_gap_seconds);
    }
  // The watch's foe may not be the nearest fighter: a player's pet nearer than the monster it fights is passed over.
  if (const EntityId foe = fight_near(m.pos, content_.social.fear_radius, true); foe != 0) {
    // Phase 53: the monster it ran from (one a guard fights, if that is who it saw) is the talk of the town after.
    const MobEntity* f = find_mob(foe);
    if (f && f->def->guard && !f->is_pet()) f = find_mob(f->threat.top());
    if (f && f->alive() && !f->is_pet() && !f->def->civilian && !f->def->guard)
      learn(m, MobEntity::News{true, true, NewsKind::Fight, f->id, f->def->name, {}, tick_, 0, f->id}, true);
    call_the_watch(m.pos, foe, sink);
  }
}

void Zone::call_the_watch(const Vec3& at, EntityId fighter, ZoneSink& sink) {
  const MobEntity* f = find_mob(fighter);
  if (!f) return;
  // A guard in a fight: the others come for whoever it is fighting. Anything else fighting is what they go for,
  // if it is a monster (never a player's pet at work, never townsfolk).
  const bool guard_fight = f->def->guard && !f->is_pet();
  const EntityId foe = guard_fight ? f->threat.top() : fighter;
  if (foe == 0) return;
  scratch_near_.clear();
  grid_.query(at.x, at.z, content_.social.call_radius, scratch_near_);
  const std::vector<EntityId> near(scratch_near_.begin(), scratch_near_.end());  // engage() reuses scratch_near_
  bool answered = false;
  for (EntityId id : near) {
    MobEntity* g = find_mob(id);
    if (!g || g->id == foe || g->id == fighter || !g->def->guard || g->is_pet() || !g->alive() || g->away || !calm_state(g->state) || off_duty(*g)) continue;
    if (horizontal_distance(g->pos, at) > content_.social.call_radius) continue;
    if (PlayerEntity* p = find(foe)) {
      if (!guard_fight || p->dead) continue;
      engage(*g, *p, 1.0, sink);
    } else {
      const MobEntity* fm = find_mob(foe);
      if (!fm || !fm->alive() || fm->def->civilian || (fm->def->guard && !fm->is_pet())) continue;
      if (!guard_fight && !mobs_hostile(*g, *fm)) continue;
      engage_id(*g, foe, 1.0);
    }
    if (!answered)  // the first to come answers the cry
      if (const BarkSet* b = barks_of(*g); b && !b->alarm.empty()) say_near(*g, b->alarm[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->alarm.size()) - 1))], sink);
    answered = true;
  }
}

Zone::GuardStance Zone::guard_stance(const MobEntity& g, const PlayerEntity& p) {
  const BarkSet* b = barks_of(g);
  if (!b || b->warn.empty()) return GuardStance::Attack;  // a guard with no words for it attacks at once
  // (Compared as differences, so a deadline past the tick counter's wrap still lies ahead.)
  const auto reached = [&](std::uint32_t deadline) { return static_cast<std::int32_t>(tick_ - deadline) >= 0; };
  std::erase_if(guard_warnings_, [&](const GuardWarning& w) { return reached(w.forget); });
  for (const auto& w : guard_warnings_)
    if (w.player == p.id && w.faction == g.def->faction) return reached(w.until) ? GuardStance::Attack : GuardStance::Hold;
  return GuardStance::Warn;
}

bool Zone::guard_spares(const MobEntity& g, const PlayerEntity& p) {
  if (!g.def->guard || g.def->faction.empty() || !content_.find_faction(g.def->faction)) return false;
  return regard(p, g.def->faction) == Regard::Threatening && guard_stance(g, p) != GuardStance::Attack;
}

void Zone::guard_warn(const MobEntity& g, const PlayerEntity& p, ZoneSink& sink) {
  const BarkSet* b = barks_of(g);
  if (!b || b->warn.empty()) return;
  const std::uint32_t grace = std::max<std::uint32_t>(1, ticks(content_.social.warn_seconds));
  const std::uint32_t until = tick_ + grace;
  // Forgotten no sooner than every guard has scanned once after the grace (a guard looks only every few ticks: with
  // no forget time at all, the record must not be gone before one of them could act on it).
  const auto scan = static_cast<std::uint32_t>(std::max(1, rules_.mob_scaling.aggro_scan_ticks));
  guard_warnings_.push_back({p.id, g.def->faction, until, until + std::max(ticks(content_.social.warn_forget_seconds), scan) + 1});
  witness(MobEntity::News{true, true, NewsKind::Warned, p.id, p.name, {}, tick_, p.char_id, ++news_seen_}, p.pos);  // Phase 53: townsfolk who see it
  std::string line = b->warn[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->warn.size()) - 1))];
  for (std::size_t at = line.find("{player}"); at != std::string::npos; at = line.find("{player}", at + p.name.size())) line.replace(at, 8, p.name);
  say_near(g, line, sink, p.id);  // (they hear it even with Say off: it is meant for them)
  // The whole seconds they really have (2.5 s is told as 2, never as 3: no guard attacks before the time it gave).
  const int secs = std::max(1, static_cast<int>(std::floor(static_cast<double>(grace) * static_cast<double>(dt_) + 1e-6)));
  send(sink, p, proto::ChatMessage{kChatSystem, "", capitalized(g.def->name) + " orders you off. You have " + std::to_string(secs) +
                                                        (secs == 1 ? " second" : " seconds") + " to get out of the guards' sight."});
}

void Zone::hail_mob(PlayerEntity& p, MobEntity& m, ZoneSink& sink) {
  if (!m.alive() || m.away || !std::binary_search(p.known.begin(), p.known.end(), m.id))
    return send(sink, p, proto::ChatMessage{kChatSystem, "", "They have nothing to say to you."});
  if (delve_ && m.id == delve_->chest) return hoard_open(p.id, sink);  // Phase 76
  const std::string who = capitalized(m.def->name);
  const BarkSet* b = barks_of(m);
  if (!b || b->hail.empty()) return send(sink, p, proto::ChatMessage{kChatSystem, "", who + " has nothing to say to you."});
  if (horizontal_distance(p.pos, m.pos) > rules_.economy.npc_range)
    return send(sink, p, proto::ChatMessage{kChatSystem, "", "You are too far away to talk to " + m.def->name + "."});
  if (tick_ < p.next_hail_tick) return;  // (hailing over and over would fill everyone's chat)
  p.next_hail_tick = tick_ + std::max<std::uint32_t>(1, ticks(content_.social.hail_seconds));
  if (!mob_listens(p, m, sink)) return;
  mob_attend(m, p, 4.0f);
  // Phase 53: one with news tells it, now and then (never to the one it is about).
  constexpr double kHailNews = 0.5;
  std::string line = fresh(m.news) && !m.news.about_player(p) && rng_.chance(kHailNews) ? news_line(m, m.news) : std::string();
  if (line.empty()) {
    line = b->hail[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->hail.size()) - 1))];
    for (std::size_t at = line.find("{player}"); at != std::string::npos; at = line.find("{player}", at + p.name.size())) line.replace(at, 8, p.name);
  }
  say_near(m, line, sink, p.id);
}

bool Zone::mob_listens(PlayerEntity& p, const MobEntity& m, ZoneSink& sink) {
  const std::string who = capitalized(m.def->name);
  auto no = [&](const char* why) {
    send(sink, p, proto::ChatMessage{kChatSystem, "", who + why});
    return false;
  };
  if (!calm_state(m.state) || m.frightened) return no(" has no time to talk now.");
  if (m.stunned_until > tick_ || (control_bits(m.buffs) & kControlMez) != 0) return no(" does not answer.");  // stunned or mesmerized: notices nothing
  if (dozing(m)) return no(" is asleep.");  // Phase 39: by a camp's fire
  if (!m.def->faction.empty() && content_.find_faction(m.def->faction) && attacks_on_sight(regard(p, m.def->faction))) return no(" glares at you.");
  return true;
}

void Zone::mob_attend(MobEntity& m, const PlayerEntity& p, float seconds) {
  // It turns to them and stops a moment (a pause, not a rest: a patrol keeps the point it was walking to).
  const float dx = p.pos.x - m.pos.x;
  const float dz = p.pos.z - m.pos.z;
  if (dx * dx + dz * dz > 1e-6f) m.yaw = facing(dx, dz);
  end_chat(m);  // Phase 52: it breaks off a word with another townsperson to answer
  end_task(m, true);  // Phase 54: or its work
  if (!off_duty(m)) {
    m.hail_until = std::max(m.hail_until, tick_ + ticks(seconds));
    m.pause_until = std::max(m.pause_until, m.hail_until);  // (Phase 51: never cut short)
  }
  m.changed_tick = tick_;
}

const NpcEntity* Zone::service_npc(EntityId id) const {
  if (const auto it = npcs_.find(id); it != npcs_.end()) return &it->second;
  const auto it = mobs_.find(id);
  return it != mobs_.end() && it->second.service.def && it->second.alive() && !it->second.away ? &it->second.service : nullptr;
}

bool Zone::walker_receives(PlayerEntity& p, EntityId npc, ZoneSink& sink) {
  const MobEntity* m = find_mob(npc);
  if (!m) return true;
  if (!mob_listens(p, *m, sink)) return false;
  if (!off_duty(*m)) return true;
  const auto& g = groups_[m->spawn_index];
  send(sink, p, proto::ChatMessage{kChatSystem, "", capitalized(m->def->name) + " is on the way home. Come back by " + (g.spawn.hours == SpawnHours::Night ? "night." : "day.")});
  return false;
}

void Zone::walker_attend(EntityId npc, const PlayerEntity& p) {
  if (MobEntity* m = find_mob(npc)) mob_attend(*m, p, content_.social.deal_seconds);
}

}  // namespace ef::game

// ---------------------------------------------------------------- Phase 51: at the tray

namespace ef::game {

namespace {

constexpr float kShopReach = 24.0f;       // a hawker this near, in plain sight, may be walked over to from a stop
constexpr float kShopPassing = 12.0f;     // or this near, from its way to the next
constexpr float kAtTray = 1.3f;           // where the buyer stands, from the hawker (the tray between them)
constexpr float kShopArrived = 0.5f;      // as the AI's own at_destination
constexpr double kShops = 0.5;            // how often a townsperson with a hawker in sight goes over
constexpr float kShopFirst[2] = {20.0f, 90.0f};   // seconds before a fresh townsperson first may
constexpr float kShopGap[2] = {180.0f, 420.0f};   // and between its stops at a tray
constexpr float kShopLook = 4.0f;         // with no hawker in sight, it looks again this much later
constexpr float kHawkerGap = 45.0f;       // a hawker serves one townsperson at a time, this long apart at least
constexpr float kAskSeconds = 2.5f;       // it asks; the hawker hands it over this much later
constexpr float kHandedSeconds = 2.0f;    // and it stands a moment more before going on

// The line, its "{ware}" made `ware`.
std::string with_ware(std::string line, const std::string& ware) {
  for (std::size_t at = line.find("{ware}"); at != std::string::npos; at = line.find("{ware}", at + ware.size())) line.replace(at, 6, ware);
  return line;
}

}  // namespace

Zone::VendorStockState* Zone::shop_line(const MobEntity& hawker, const ItemDef* item) {
  if (!hawker.service.def || hawker.service.def->tray_lines <= 0) return nullptr;
  std::vector<VendorStockState*> lines;
  for (auto& s : vendor_state(hawker.service).stock)
    if (s.tray && s.shows && (s.count < 0 || s.count > 1) && (!item || s.item == item)) lines.push_back(&s);
  if (lines.empty()) return nullptr;
  return lines[static_cast<std::size_t>(rng_.range(0, static_cast<int>(lines.size()) - 1))];
}

bool Zone::held_still(const MobEntity& m) const {
  return m.stunned_until > tick_ || (control_bits(m.buffs) & kControlMez) != 0;
}

bool Zone::start_shop(MobEntity& m) {
  if (m.next_shop_tick == 0) {  // a fresh one waits a while (not every townsperson of a new day at once)
    m.next_shop_tick = tick_ + ticks(kShopFirst[0] + static_cast<float>(rng_.uniform()) * (kShopFirst[1] - kShopFirst[0]));
    return false;
  }
  if (tick_ < m.next_shop_tick || m.task_until != 0) return false;  // (Phase 54: nor from its work)
  // Phase 58: nor at all, one whose round is its work (a groom, a smith, a washer): its hands are full of it.
  if (const SpawnGroup* g = patrol_of(m); g && !g->spawn.tasks.empty()) return false;
  m.next_shop_tick = tick_ + ticks(kShopLook);
  const BarkSet* mine = barks_of(m);
  if (!mine || mine->buy.empty()) return false;
  // The nearest hawker in sight that is about its rounds, calm, and serving nobody (a player dealing with it, or
  // hailing it, has it standing: that one is busy too).
  const bool at_stop = m.state == AiState::Idle;
  const float reach = at_stop ? kShopReach : kShopPassing;
  scratch_near_.clear();
  grid_.query(m.pos.x, m.pos.z, reach, scratch_near_);
  MobEntity* h = nullptr;
  float best = 0.0f;
  for (EntityId id : scratch_near_) {
    MobEntity* o = find_mob(id);
    if (!o || o == &m || !o->alive() || o->away || !o->def->keeps_load || !o->service.def || o->service.def->tray_lines <= 0) continue;
    if (!calm_state(o->state) || off_duty(*o) || o->serving != 0 || tick_ < o->pause_until || tick_ < o->next_shop_tick) continue;
    const float d = horizontal_distance(o->pos, m.pos);
    if (d > reach || (h && d >= best) || held_still(*o) || !collision_.segment_clear(m.pos, o->pos) || !shop_line(*o, nullptr)) continue;
    h = o;
    best = d;
  }
  if (!h || held_still(m) || !rng_.chance(kShops)) return false;
  VendorStockState* line = shop_line(*h, nullptr);
  if (!line) return false;  // nothing it has plenty of
  // Its place: in front of the hawker, on the side it comes from.
  const float dx = m.pos.x - h->pos.x;
  const float dz = m.pos.z - h->pos.z;
  const float d = std::max(0.001f, std::hypot(dx, dz));
  const Vec3 spot{h->pos.x + dx / d * kAtTray, m.pos.y, h->pos.z + dz / d * kAtTray};
  if (!nav_.walkable(spot.x, spot.z) || !collision_.segment_clear(m.pos, spot)) return false;
  const float walk = horizontal_distance(m.pos, spot) / std::max(0.1f, m.def->run_speed * 0.4f) + 4.0f;
  m.shop = ShopStep::ToTray;
  m.shop_at = h->id;
  m.shop_item = line->item;
  m.shop_until = tick_ + ticks(walk);
  m.shop_spot = spot;
  if (m.state != AiState::Wander) set_mob_state(m, AiState::Wander);
  m.dest = spot;  // (set_mob_state picked the route's next point)
  // The hawker stops for it, turned to it.
  h->serving = m.id;
  h->pause_until = std::max(h->pause_until, tick_ + ticks(walk + kAskSeconds + kHandedSeconds));
  h->yaw = facing(dx, dz);  // (dx, dz: from the hawker to it)
  h->changed_tick = tick_;
  return true;
}

void Zone::end_shop(MobEntity& m) {
  if (m.shop == ShopStep::None) return;
  if (MobEntity* h = find_mob(m.shop_at); h && h->serving == m.id) {
    h->serving = 0;
    // Phase 68: nobody is coming any more: it need not stand there (unless a player had it wait).
    h->pause_until = std::max(tick_, h->hail_until);
    h->next_shop_tick = tick_ + ticks(kHawkerGap);
  }
  m.shop = ShopStep::None;
  m.shop_at = 0;
  m.shop_item = nullptr;
  m.shop_until = 0;
  m.next_shop_tick = tick_ + ticks(kShopGap[0] + static_cast<float>(rng_.uniform()) * (kShopGap[1] - kShopGap[0]));
}

bool Zone::town_shop(MobEntity& m, ZoneSink& sink) {
  // Only a townsperson about its errands (a hawker, a walking vendor or quest giver, does not), calm, at a stop and
  // with its hands empty.
  if (!m.def->civilian || m.def->loads.empty() || m.def->keeps_load || m.service.def || m.owner != 0) return false;
  const SpawnGroup* pg = patrol_of(m);
  if (!pg || !pg->spawn.linger) return false;
  if (m.shop == ShopStep::None) {
    if (!calm_state(m.state) || off_duty(m) || m.carry >= 0 || m.bought || m.pause_until > tick_ || m.chat != ChatStep::None) return false;
    return start_shop(m);
  }
  MobEntity* h = find_mob(m.shop_at);
  // (Stunned or mesmerized, either of them: the sale is off, nothing changes hands.)
  const bool hawker_there = h && h->alive() && !h->away && h->serving == m.id && calm_state(h->state) && !off_duty(*h) && !held_still(*h) && !held_still(m);
  if (!calm_state(m.state) || off_duty(m) || !hawker_there) {  // a fight, its hours over, or the hawker gone
    const bool resume = calm_state(m.state) && !off_duty(m) && !held_still(m);
    end_shop(m);
    if (resume) set_mob_state(m, AiState::Wander);  // (on to the stop it was bound for, not to the tray)
    return resume;
  }
  const auto face = [&](MobEntity& who, const Vec3& to) {
    const float dx = to.x - who.pos.x;
    const float dz = to.z - who.pos.z;
    if (dx * dx + dz * dz > 1e-6f) who.yaw = facing(dx, dz);
    who.changed_tick = tick_;
  };
  // Done (or given up): on to the stop of its round it was bound for (from a stop, setting off for the tray already
  // chose the next one).
  const auto go_on = [&] {
    end_shop(m);
    set_mob_state(m, AiState::Wander);
  };
  const auto say = [&](const MobEntity& who, const std::vector<std::string>& lines) {
    if (lines.empty() || !m.shop_item) return;
    say_near(who, with_ware(lines[static_cast<std::size_t>(rng_.range(0, static_cast<int>(lines.size()) - 1))], m.shop_item->name), sink);
    bark_quiet_until_ = std::max(bark_quiet_until_, tick_ + ticks(content_.social.bark_gap_seconds));
  };
  switch (m.shop) {
    case ShopStep::ToTray: {
      const Vec3 spot = m.shop_spot;
      if (horizontal_distance(m.pos, spot) < kShopArrived) {
        if (m.state != AiState::Idle) set_mob_state(m, AiState::Idle);
        face(m, h->pos);
        face(*h, m.pos);
        h->pause_until = std::max(h->pause_until, tick_ + ticks(kAskSeconds + kHandedSeconds + 1.0f));
        m.shop = ShopStep::Asking;
        m.shop_until = tick_ + ticks(kAskSeconds);
        if (const BarkSet* b = barks_of(m)) say(m, b->buy);
      } else if (tick_ >= m.shop_until) {
        go_on();  // it never got there (held up, or no way through)
      } else {
        if (m.state != AiState::Wander) set_mob_state(m, AiState::Wander);
        m.dest = spot;
      }
      break;
    }
    case ShopStep::Asking:
      if (m.state != AiState::Idle) set_mob_state(m, AiState::Idle);
      if (tick_ < m.shop_until) break;
      // The hawker hands one over (a line it still has more than one of), and says so.
      if (VendorStockState* line = shop_line(*h, m.shop_item)) {
        if (line->count > 0) {
          if (line->count == line->max) line->next_restock = tick_ + std::max<std::uint32_t>(1, line->restock_ticks);
          --line->count;
        }
        m.bought = line->shows;
        if (const BarkSet* b = barks_of(*h)) say(*h, b->sell);
        for (auto& [pid, p] : players_)  // anyone with its goods open sees one fewer
          if (p.vendor == h->id) send_vendor_window(p, h->service, sink);
      }
      m.shop = ShopStep::Handed;
      m.shop_until = tick_ + ticks(kHandedSeconds);
      break;
    case ShopStep::Handed:
      if (m.state != AiState::Idle) set_mob_state(m, AiState::Idle);
      if (tick_ >= m.shop_until) go_on();
      break;
    case ShopStep::None:
      break;
  }
  return m.shop != ShopStep::None || m.state == AiState::Wander;
}

}  // namespace ef::game

// ------------------------------------------------------------------ Phase 52: a word in passing

namespace ef::game {

namespace {

constexpr float kChatReach = 24.0f;        // another townsperson this near, in plain sight, may be walked over to from a stop
constexpr float kChatPassing = 12.0f;      // or this near, on its way to the next
constexpr float kChatApart = 1.4f;         // how far apart the two stand to talk
constexpr float kChatArrived = 0.5f;       // as the AI's own at_destination
constexpr float kChatQuiet = 24.0f;        // no two talks this near each other at once (their lines would run together)
constexpr double kChats = 0.5;             // how often a townsperson with another in sight goes over
constexpr float kChatFirst[2] = {30.0f, 150.0f};  // seconds before a fresh townsperson first may
constexpr float kChatGap[2] = {150.0f, 330.0f};   // and between its talks
constexpr float kChatLook = 3.0f;          // with nobody in sight, it looks again this much later
constexpr float kLineSeconds = 3.0f;       // between one line and the next
constexpr float kLastSeconds = 1.5f;       // after the last, before they go on
constexpr int kChatLines = 6;              // a greeting each, a piece of news and its answer, a farewell each

// One of `lines` whose words differ from `not_this` (the line just said) where there is one; else any of them.
const std::string& any_line(const std::vector<std::string>& lines, Rng& rng, const std::string* not_this = nullptr) {
  const int n = static_cast<int>(lines.size());
  const auto differs = [&](int k) { return !not_this || lines[static_cast<std::size_t>(k)] != *not_this; };
  const int others = static_cast<int>(std::count_if(lines.begin(), lines.end(), [&](const std::string& l) { return !not_this || l != *not_this; }));
  if (others == 0 || others == n) return lines[static_cast<std::size_t>(rng.range(0, n - 1))];
  int pick = rng.range(0, others - 1);
  for (int k = 0; k < n; ++k)
    if (differs(k) && pick-- == 0) return lines[static_cast<std::size_t>(k)];
  return lines.front();  // (not reached)
}

}  // namespace

bool Zone::about_town(const MobEntity& m) const {
  // The same townsfolk who shop (Phase 51): about their errands, carrying loads; not a hawker, a walking vendor or quest
  // giver, nor anyone's pet.
  if (!m.def->civilian || m.def->loads.empty() || m.def->keeps_load || m.service.def || m.owner != 0) return false;
  const SpawnGroup* pg = patrol_of(m);
  return pg && pg->spawn.linger;
}

bool Zone::free_to_talk(const MobEntity& m) const {
  if (!m.alive() || m.away || !calm_state(m.state) || off_duty(m) || held_still(m) || m.shop != ShopStep::None) return false;
  if (m.task_until != 0) return false;  // Phase 54: busy at a task of its round
  const BarkSet* b = barks_of(m);
  return b && !b->greet.empty() && !b->gossip.empty() && !b->answer.empty() && !b->part.empty();
}

bool Zone::start_chat(MobEntity& m) {
  if (m.next_chat_tick == 0) {  // a fresh one waits a while (not every townsperson of a new day at once)
    m.next_chat_tick = tick_ + ticks(kChatFirst[0] + static_cast<float>(rng_.uniform()) * (kChatFirst[1] - kChatFirst[0]));
    return false;
  }
  // (It looks round every few seconds, each on its own beat: next_chat_tick is when others may stop it too.)
  if (tick_ < m.next_chat_tick || tick_ < m.pause_until || (tick_ + m.id) % std::max<std::uint32_t>(1, ticks(kChatLook)) != 0) return false;
  // The nearest other townsperson in sight, free to talk and not lately talked; none if others are talking near either.
  const float reach = m.state == AiState::Idle ? kChatReach : kChatPassing;
  scratch_near_.clear();
  grid_.query(m.pos.x, m.pos.z, reach + kChatQuiet, scratch_near_);
  MobEntity* o = nullptr;
  float best = 0.0f;
  bool near_talk = false;
  for (EntityId id : scratch_near_) {
    MobEntity* c = find_mob(id);
    if (!c || c == &m || c->chat != ChatStep::None) continue;
    const float d = horizontal_distance(c->pos, m.pos);
    if (d > reach || (o && d >= best) || !about_town(*c) || !free_to_talk(*c)) continue;
    if (c->next_chat_tick == 0 || tick_ < c->next_chat_tick || tick_ < c->pause_until || !collision_.segment_clear(m.pos, c->pos)) continue;
    o = c;
    best = d;
  }
  if (!o) return false;
  for (EntityId id : scratch_near_)
    if (const MobEntity* c = find_mob(id); c && c->chat != ChatStep::None)
      near_talk = near_talk || horizontal_distance(c->pos, m.pos) <= kChatQuiet || horizontal_distance(c->pos, o->pos) <= kChatQuiet;
  if (near_talk || !rng_.chance(kChats)) return false;
  // Its place: beside the other, on the side it comes from (where it stands, if it is that near already).
  const float dx = m.pos.x - o->pos.x;
  const float dz = m.pos.z - o->pos.z;
  const float d = std::max(0.001f, std::hypot(dx, dz));
  Vec3 spot{o->pos.x + dx / d * kChatApart, m.pos.y, o->pos.z + dz / d * kChatApart};
  if (d <= kChatApart + kChatArrived) spot = m.pos;
  if (!nav_.walkable(spot.x, spot.z) || !collision_.segment_clear(m.pos, spot)) return false;
  m.chat = ChatStep::ToMeet;
  m.chat_leads = true;
  m.chat_with = o->id;
  m.chat_line = 0;
  m.chat_spot = spot;
  m.chat_until = tick_ + ticks(horizontal_distance(m.pos, spot) / std::max(0.1f, m.def->run_speed * 0.4f) + 4.0f);
  if (horizontal_distance(m.pos, spot) >= kChatArrived) {
    if (m.state != AiState::Wander) set_mob_state(m, AiState::Wander);
    m.dest = spot;  // (set_mob_state picked the route's next point)
  }
  // The other stops where it is, turned to it.
  o->chat = ChatStep::Waiting;
  o->chat_leads = false;
  o->chat_with = m.id;
  o->yaw = facing(dx, dz);  // (dx, dz: from it to the one coming over)
  o->changed_tick = tick_;
  return true;
}

void Zone::end_chat(MobEntity& m) {
  if (m.chat == ChatStep::None) return;
  // Each goes on with its round: a walker on to the stop it was bound for (the one who came over, too), and one
  // standing where no stop is sets off for its next (at a stop, it rests out its rest there).
  const auto go_on = [&](MobEntity& x) {
    x.chat = ChatStep::None;
    x.chat_leads = false;
    x.chat_with = 0;
    x.chat_line = 0;
    x.chat_until = 0;
    x.chat_said = nullptr;
    x.chat_news = 0;
    x.next_chat_tick = tick_ + ticks(kChatGap[0] + static_cast<float>(rng_.uniform()) * (kChatGap[1] - kChatGap[0]));
    const SpawnGroup* pg = patrol_of(x);
    if (!pg || !x.alive() || !calm_state(x.state) || off_duty(x)) return;
    const Vec3 bound = patrol_point(*pg, x.patrol_at);
    if (x.state == AiState::Wander) x.dest = bound;  // (stunned on its way over: once it can, on to that, not over to talk)
    else if (!held_still(x) && horizontal_distance(x.pos, bound) >= kChatArrived) set_mob_state(x, AiState::Wander);
  };
  MobEntity* o = find_mob(m.chat_with);
  go_on(m);
  if (o && o->chat != ChatStep::None && o->chat_with == m.id) go_on(*o);
}

bool Zone::town_chat(MobEntity& m, ZoneSink& sink) {
  if (!about_town(m)) return false;
  if (m.chat == ChatStep::None) return free_to_talk(m) && start_chat(m);
  MobEntity* o = find_mob(m.chat_with);
  if (!o || o->chat == ChatStep::None || o->chat_with != m.id || !free_to_talk(*o) || !free_to_talk(m)) {
    end_chat(m);  // a fright, a fight, its hours over, a hail, or the other gone
    return false;
  }
  if (!m.chat_leads) return true;  // the one who came over keeps the turns; this one stands and listens
  const auto face = [&](MobEntity& who, const Vec3& to) {
    const float dx = to.x - who.pos.x;
    const float dz = to.z - who.pos.z;
    if (dx * dx + dz * dz > 1e-6f) who.yaw = facing(dx, dz);
    who.changed_tick = tick_;
  };
  switch (m.chat) {
    case ChatStep::ToMeet:
      if (horizontal_distance(m.pos, m.chat_spot) < kChatArrived) {
        // Another talk begun near meanwhile (its own one walking over may stand a stride nearer yet): this one is put off.
        bool near_talk = false;
        scratch_near_.clear();
        grid_.query(m.pos.x, m.pos.z, kChatQuiet + 2.0f * kChatApart, scratch_near_);
        for (EntityId id : scratch_near_)
          if (const MobEntity* c = find_mob(id); c && c != &m && c != o && c->chat != ChatStep::None)
            near_talk = near_talk || horizontal_distance(c->pos, m.pos) <= kChatQuiet + kChatApart || horizontal_distance(c->pos, o->pos) <= kChatQuiet + kChatApart;
        if (near_talk) {
          end_chat(m);
          return false;
        }
        if (m.state != AiState::Idle) set_mob_state(m, AiState::Idle);
        face(m, o->pos);
        face(*o, m.pos);
        m.chat = ChatStep::Talking;
        o->chat = ChatStep::Talking;
        m.chat_said = nullptr;
        // Phase 53: news one of them has that the other has not heard is told in place of the town's gossip (the one
        // who came over first, if both have).
        m.chat_news = has_news_for(m, *o) ? 1 : has_news_for(*o, m) ? 2 : 0;
        m.chat_until = tick_;  // the first word at once
      } else if (tick_ >= m.chat_until) {
        end_chat(m);  // it never got there (held up, or no way through)
        return false;
      } else {
        if (m.state != AiState::Wander) set_mob_state(m, AiState::Wander);
        m.dest = m.chat_spot;
        break;
      }
      [[fallthrough]];
    case ChatStep::Talking: {
      if (m.state != AiState::Idle) set_mob_state(m, AiState::Idle);
      if (tick_ < m.chat_until) break;
      if (m.chat_line >= kChatLines) {
        end_chat(m);
        return false;
      }
      // Turn about: this one, then the other. A greeting each, news and an answer to it, a farewell each.
      MobEntity* who = m.chat_line % 2 == 0 ? &m : o;
      std::string told;  // Phase 53: news of its own to tell, by whichever has it, and the other answers
      if (m.chat_line == 2) {  // (looked at again: both may have seen something since they met, the same thing)
        const bool mine = has_news_for(m, *o);
        const bool theirs = has_news_for(*o, m);
        m.chat_news = m.chat_news == 2 && theirs ? 2 : mine ? 1 : theirs ? 2 : 0;
      }
      if (m.chat_news != 0 && (m.chat_line == 2 || m.chat_line == 3)) {
        MobEntity& teller = m.chat_news == 1 ? m : *o;
        MobEntity& listener = m.chat_news == 1 ? *o : m;
        who = m.chat_line == 2 ? &teller : &listener;
        if (m.chat_line == 2 && fresh(teller.news)) {
          told = news_line(teller, teller.news);
          if (!told.empty()) learn(listener, teller.news, false);
        }
      }
      if (!told.empty()) {
        say_near(*who, told, sink);
        m.chat_said = nullptr;
      } else {
        const BarkSet* b = barks_of(*who);
        const std::vector<std::string>* lists[kChatLines] = {&b->greet, &b->greet, &b->gossip, &b->answer, &b->part, &b->part};
        const std::string& line = any_line(*lists[m.chat_line], rng_, m.chat_said);
        say_near(*who, line, sink);
        m.chat_said = &line;
      }
      bark_quiet_until_ = std::max(bark_quiet_until_, tick_ + ticks(content_.social.bark_gap_seconds));
      ++m.chat_line;
      m.chat_until = tick_ + ticks(m.chat_line >= kChatLines ? kLastSeconds : kLineSeconds);
      break;
    }
    case ChatStep::Waiting:
    case ChatStep::None:
      break;
  }
  return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Phase 53: talk of the town. Townsfolk about their errands remember the latest thing they saw happen in their city (a
// monster fought in its streets, a stranger the watch ordered off, the last of something bought), for news_seconds, and
// tell it: in a word with another who has not heard it (who then knows it too, and may tell it on), or to a player who
// hails them.

namespace {

// `line` with each `hole` made `with`; one that starts a sentence ("Did you see it? {name}, ...") with a capital.
std::string filled(std::string line, const std::string& hole, const std::string& with) {
  for (std::size_t at = line.find(hole); at != std::string::npos; at = line.find(hole, at + with.size())) {
    line.replace(at, hole.size(), with);
    std::size_t before = at;
    while (before > 0 && line[before - 1] == ' ') --before;
    if ((before == 0 || line[before - 1] == '.' || line[before - 1] == '?' || line[before - 1] == '!') && at < line.size())
      line[at] = static_cast<char>(std::toupper(static_cast<unsigned char>(line[at])));
  }
  return line;
}

}  // namespace

bool Zone::fresh(const MobEntity::News& n) const {
  return n.known && tick_ - n.tick < ticks(content_.social.news_seconds);
}

bool Zone::has_news_for(const MobEntity& teller, const MobEntity& listener) const {
  return fresh(teller.news) && !listener.news.same(teller.news);
}

void Zone::learn(MobEntity& m, const MobEntity::News& n, bool saw) {
  if (!n.known) return;
  if (m.news.same(n)) {
    m.news.saw = m.news.saw || saw;  // (heard of it, then saw it for itself: it says so)
    return;
  }
  if (fresh(m.news) && m.news.tick > n.tick) return;  // it knows of something newer
  m.news = n;
  m.news.saw = saw;
}

void Zone::witness(const MobEntity::News& what, const Vec3& at) {
  const float reach = content_.social.bark_radius;
  scratch_near_.clear();
  grid_.query(at.x, at.z, reach, scratch_near_);
  for (EntityId id : scratch_near_) {
    MobEntity* m = find_mob(id);
    if (!m || !m->alive() || m->away || !about_town(*m) || off_duty(*m)) continue;  // (one on its way home sees nothing)
    if (horizontal_distance(m->pos, at) > reach || !collision_.segment_clear(m->pos, at)) continue;
    learn(*m, what, true);
  }
}

std::string Zone::news_line(const MobEntity& teller, const MobEntity::News& n) {
  const BarkSet* b = barks_of(teller);
  if (!b || !n.known) return {};
  const NewsLines& nl = b->news[static_cast<std::size_t>(n.kind)];
  const std::vector<std::string>* lines = n.saw ? &nl.saw : &nl.heard;
  if (lines->empty()) lines = n.saw ? &nl.heard : &nl.saw;
  if (lines->empty()) return {};
  const std::string& line = (*lines)[static_cast<std::size_t>(rng_.range(0, static_cast<int>(lines->size()) - 1))];
  return filled(filled(line, "{name}", n.name), "{ware}", n.ware);  // ("an ember rat came..." may start a sentence)
}


// ------------------------------------------------------------------ Phase 54: seeing to the animals

// Arrived at a stop of a round with tasks (a groom at the stablemaster's pen): with what the task holds in hand (or
// none), it turns to what it works at and is busy there a while (told as kFlag2Working), now and then saying so. It
// carries on to the next stop what the task then takes up (what it held, unless the task says otherwise); a stop without
// a task is an ordinary one. Stopped short of the point (a fight, a word on the way), it does nothing there.
void Zone::route_task(MobEntity& m, AiState was, ZoneSink& sink) {
  constexpr double kSays = 1.0 / 3.0;
  const auto load = [&](const std::string& v) {
    const auto it = std::find(m.def->loads.begin(), m.def->loads.end(), v);
    return it == m.def->loads.end() ? -1 : static_cast<int>(it - m.def->loads.begin());
  };
  if (m.state == AiState::Wander && was == AiState::Idle) return end_task(m, !off_duty(m));  // (on its way: done; home: called off)
  if (m.state != AiState::Idle || was != AiState::Wander || off_duty(m) || m.shop != ShopStep::None) return;
  const SpawnGroup* g = patrol_of(m);
  if (!g || m.patrol_at < 0 || static_cast<std::size_t>(m.patrol_at) >= g->spawn.tasks.size()) return;
  const MobSpawn::RouteTask& t = g->spawn.tasks[static_cast<std::size_t>(m.patrol_at)];
  if (horizontal_distance(m.pos, patrol_point(*g, m.patrol_at)) > 0.6f) return;
  if (!t.set) {  // (an ordinary stop: what it bought at a tray is put away here, as at any townsperson's stop)
    if (m.bought) {
      m.bought = nullptr;
      m.changed_tick = tick_;
    }
    return;
  }
  m.carry = load(t.hold);
  m.bought = nullptr;
  if (const float dx = t.face_x - m.pos.x, dz = t.face_z - m.pos.z; dx * dx + dz * dz > 1e-6f) m.yaw = facing(dx, dz);
  m.working = true;
  m.task_until = tick_ + std::max<std::uint32_t>(1, ticks(t.work));
  m.task_at = m.patrol_at;
  m.next_wander_tick = m.task_until + ticks(static_cast<float>(rng_.range(1, 3)));
  m.changed_tick = tick_;
  const BarkSet* b = t.say.empty() ? nullptr : barks_of(m);
  const std::vector<std::string>* lines = b ? b->chore(t.say) : nullptr;
  if (lines && !lines->empty() && tick_ >= bark_quiet_until_ && rng_.chance(kSays) && heard_near(m, sink)) {
    say_near(m, (*lines)[static_cast<std::size_t>(rng_.range(0, static_cast<int>(lines->size()) - 1))], sink);
    bark_quiet_until_ = tick_ + ticks(content_.social.bark_gap_seconds);
  }
}

// Done, it takes up what the task then carries; called off, it keeps what it has (zone.hpp).
void Zone::end_task(MobEntity& m, bool finished) {
  if (m.task_until == 0) return;
  const SpawnGroup* g = patrol_of(m);
  if (finished && g && m.task_at >= 0 && static_cast<std::size_t>(m.task_at) < g->spawn.tasks.size()) {
    const MobSpawn::RouteTask& t = g->spawn.tasks[static_cast<std::size_t>(m.task_at)];
    if (t.has_then) {
      const auto it = std::find(m.def->loads.begin(), m.def->loads.end(), t.then);
      m.carry = it == m.def->loads.end() ? -1 : static_cast<int>(it - m.def->loads.begin());
    }
  }
  m.task_until = 0;
  m.task_at = -1;
  m.working = false;
  m.changed_tick = tick_;
}

}  // namespace ef::game
