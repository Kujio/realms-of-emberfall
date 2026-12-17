// Phase 37: town life you can hear. Townsfolk and guards say a line now and then (social.json town.barks) when
// someone is near enough to hear it, answer a player who hails them, and townsfolk run indoors from a fight,
// crying out for the watch, which comes.
#include <algorithm>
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
void Zone::townsperson_load(MobEntity& m, AiState was, ZoneSink& sink) {
  constexpr double kLoaded = 0.65;
  constexpr double kSays = 0.25;  // how often it says so as it puts one down (their day's talk comes first)
  if (off_duty(m)) return;
  if (m.state == AiState::Wander && was == AiState::Idle) {
    if (m.carry < 0 && rng_.chance(kLoaded)) m.carry = rng_.range(0, static_cast<int>(m.def->loads.size()) - 1);
  } else if (m.state == AiState::Idle && was == AiState::Wander && m.carry >= 0) {
    m.carry = -1;
    const BarkSet* b = barks_of(m);
    if (b && !b->set_down.empty() && tick_ >= bark_quiet_until_ && rng_.chance(kSays) && heard_near(m, sink)) {
      say_near(m, b->set_down[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->set_down.size()) - 1))], sink);
      bark_quiet_until_ = tick_ + ticks(content_.social.bark_gap_seconds);
    }
  }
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
  if (first || m.frightened || m.sitting || !calm_state(m.state)) return;  // (a fresh spawn waits a while; Phase 39: the asleep say nothing)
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
    return f && f->alive() && !f->away && f->state != AiState::Leash && f->threat.contains(o.id);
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
  if (!m.def->keeps_load) m.carry = -1;  // Phase 47: it drops its load to run
  if (tick_ >= alarm_quiet_until_)
    if (const BarkSet* b = barks_of(m); b && !b->alarm.empty()) {
      say_near(m, b->alarm[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->alarm.size()) - 1))], sink);
      alarm_quiet_until_ = tick_ + ticks(content_.social.alarm_gap_seconds);
    }
  // The watch's foe may not be the nearest fighter: a player's pet nearer than the monster it fights is passed over.
  if (const EntityId foe = fight_near(m.pos, content_.social.fear_radius, true); foe != 0) call_the_watch(m.pos, foe, sink);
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
  const std::string who = capitalized(m.def->name);
  const BarkSet* b = barks_of(m);
  if (!b || b->hail.empty()) return send(sink, p, proto::ChatMessage{kChatSystem, "", who + " has nothing to say to you."});
  if (horizontal_distance(p.pos, m.pos) > rules_.economy.npc_range)
    return send(sink, p, proto::ChatMessage{kChatSystem, "", "You are too far away to talk to " + m.def->name + "."});
  if (tick_ < p.next_hail_tick) return;  // (hailing over and over would fill everyone's chat)
  p.next_hail_tick = tick_ + std::max<std::uint32_t>(1, ticks(content_.social.hail_seconds));
  if (!mob_listens(p, m, sink)) return;
  mob_attend(m, p, 4.0f);
  std::string line = b->hail[static_cast<std::size_t>(rng_.range(0, static_cast<int>(b->hail.size()) - 1))];
  for (std::size_t at = line.find("{player}"); at != std::string::npos; at = line.find("{player}", at + p.name.size())) line.replace(at, 8, p.name);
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
  if (m.sitting) return no(" is asleep.");  // Phase 39: by a camp's fire
  if (!m.def->faction.empty() && content_.find_faction(m.def->faction) && attacks_on_sight(regard(p, m.def->faction))) return no(" glares at you.");
  return true;
}

void Zone::mob_attend(MobEntity& m, const PlayerEntity& p, float seconds) {
  // It turns to them and stops a moment (a pause, not a rest: a patrol keeps the point it was walking to).
  const float dx = p.pos.x - m.pos.x;
  const float dz = p.pos.z - m.pos.z;
  if (dx * dx + dz * dz > 1e-6f) m.yaw = facing(dx, dz);
  if (!off_duty(m)) m.pause_until = tick_ + ticks(seconds);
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
