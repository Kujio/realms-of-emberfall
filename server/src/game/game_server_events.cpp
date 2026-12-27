// GameServer, Phase 65: world events. Which comes next, and when, is EventDirector's (events.hpp, pure), and how one goes
// on in its zone is the zone's (zone_events.cpp). This file starts them, tells everybody, has the cities' heralds call for
// help, and brings those who heed them from a city to the place.
#include <algorithm>
#include <cmath>

#include <spdlog/spdlog.h>

#include "game/game_server.hpp"

namespace ef::game {

namespace {

constexpr double kHeraldEvery = 35.0;  // seconds between a herald's calls for help

std::string time_words(int seconds) {
  if (seconds < 90) return std::to_string(std::max(0, seconds)) + " seconds";
  return std::to_string((seconds + 30) / 60) + " minutes";
}

}  // namespace

bool GameServer::event_suits(const EventDef& e, int level) const {
  return event_open_to(e, level, content_.rules.con);
}

Zone* GameServer::event_zone() {
  if (!event_) return nullptr;
  Zone* z = zone(event_->zone);
  return z && z->event() && z->event()->def == event_ ? z : nullptr;
}

bool GameServer::begin_event(const EventDef& e, float muster_seconds) {
  if (event_) return false;
  Zone* z = ensure_zone(e.zone);
  if (!z || !z->start_event(e, muster_seconds, *this)) return false;
  event_ = &e;
  event_phase_ = EventPhase::Muster;
  event_cry_at_.clear();
  spdlog::info("world event '{}' called in '{}'", e.id, e.zone);
  for (auto& [peer, s] : sessions_)
    if (const PlayerEntity* p = s.state == State::InWorld ? player_of(s) : nullptr; p && event_suits(e, p->level)) {
      system_to(s, e.call);
      system_to(s, e.name + ", " + e.place + " in " + zone_display(e.zone) + ", begins in " + time_words(static_cast<int>(muster_seconds)) + ". The heralds will send you there from any city (/events go).");
    }
  send_world_events();
  return true;
}

void GameServer::events_tick() {
  if (!events_awake_) {  // (times are by the server's own clock)
    events_awake_ = true;
    events_.put_off(now_ + static_cast<double>(content_.events.rules.first_seconds));
  }
  if (event_) {
    const Zone* z = event_zone();
    const EventPhase phase = z ? z->event()->phase : EventPhase::None;
    if (phase != event_phase_) {
      const EventDef& e = *event_;
      const bool was_lost = event_phase_ == EventPhase::Lost;
      event_phase_ = phase;
      if (phase == EventPhase::Won || phase == EventPhase::Lost) {
        spdlog::info("world event '{}' {} ({} took part)", e.id, phase == EventPhase::Won ? "won" : "lost", z->event()->parts.size());
        for (auto& [peer, s] : sessions_)  // (those there are told by the zone)
          if (const PlayerEntity* p = s.state == State::InWorld && s.zone_id != e.zone ? player_of(s) : nullptr; p && event_suits(e, p->level))
            system_to(s, "Word from " + zone_display(e.zone) + ": " + (phase == EventPhase::Won ? e.won : e.lost));
      }
      if (phase == EventPhase::None) {
        event_ = nullptr;
        const EventDef* next = was_lost && !e.if_lost.empty() ? content_.events.find(e.if_lost) : nullptr;  // Phase 69
        if (next) spdlog::info("world event '{}' was lost: '{}' follows", e.id, next->id);
        events_.over(e, now_, event_rng_, next);
      }
    }
  } else if (now_ >= events_.next_at()) {
    std::vector<int> levels;
    for (auto& [peer, s] : sessions_)
      if (const PlayerEntity* p = s.state == State::InWorld && !s.lingering ? player_of(s) : nullptr) levels.push_back(p->level);
    if (const EventDef* e = events_.pick(content_.events.events, levels, now_, event_rng_, content_.rules.con); e && !begin_event(*e, content_.events.rules.muster_seconds))
      events_.over(*e, now_, event_rng_);  // (its zone would not have it: another, later)
  }
  heralds_call();
  send_world_events();
}

void GameServer::heralds_call() {
  if (!event_ || (event_phase_ != EventPhase::Muster && event_phase_ != EventPhase::Running)) return;
  for (auto& [zone_id, z] : zones_) {
    const NpcEntity* h = z->herald();
    if (!h) continue;
    double& at = event_cry_at_[zone_id];
    if (now_ < at) continue;
    std::vector<EntityId> near;
    z->players_near(h->pos, content_.social.bark_radius, near);
    for (const EntityId id : near) {
      const PlayerEntity* p = z->find(id);
      const Session* to = p ? find_session(p->session) : nullptr;
      if (!to || !to->social.hears(ChatChannel::Say) || !event_suits(*event_, p->level)) continue;
      send(to->peer, proto::ChatMessage{chat_id(ChatChannel::Say), h->def->name.substr(0, 32), event_->call, h->id});
      at = now_ + kHeraldEvery;
    }
  }
}

// Whether EventGo would take them there now; `why`: the reason, if not.
bool GameServer::may_go(const Session& s, const PlayerEntity& p, std::string& why) {
  const Zone* z = event_zone();
  if (!z || (z->event()->phase != EventPhase::Muster && z->event()->phase != EventPhase::Running)) return why = "There is nothing to go to.", false;
  if (s.zone_id == event_->zone) return why = "You are in " + zone_display(event_->zone) + " already: it is " + event_->place + ".", false;
  if (const ZoneDef* here = content_.find_zone(s.zone_id); !here || here->kind != "hub") return why = "Only from a city do the heralds send people on.", false;
  if (!event_suits(*event_, p.level)) return why = p.level < event_->min_level ? "That is beyond you yet." : "That is beneath you: leave it to those it is a match for.", false;
  if (p.dead) return why = "You are dead.", false;
  if (p.transferring) return why = "You are on your way already.", false;
  Zone* here = zone(s.zone_id);
  if (here && here->player_in_combat(p.id)) return why = "Not in the middle of a fight.", false;
  return true;
}

void GameServer::event_go(Session& s) {
  const PlayerEntity* p = player_of(s);
  Zone* z = zone_for(s);
  if (!p || !z) return;
  std::string why;
  if (!may_go(s, *p, why)) return system_to(s, why);
  const ZoneDef* to = content_.find_zone(event_->zone);
  if (!to) return;
  const EventPoint& at = event_->muster;
  system_to(s, "The herald's rider takes you to " + to->name + ".");
  z->gm_move(s.entity, {to->id, {at.x, to->ground_at(at.x, at.z), at.z}, event_->muster_yaw}, *this);
}

void GameServer::handle(Session& s, const proto::EventGo& m) {
  if (s.state != State::InWorld) {
    if (s.state != State::CharSelect) violation(s, "event in wrong state");
    return;
  }
  if (!s.command_limiter.consume(1.0, now_)) return system_to(s, "You are sending commands too quickly.");
  if (!event_ || event_->id != m.id) return system_to(s, "That is over.");
  event_go(s);
}

// What is on, to everybody to whom that is news.
void GameServer::send_world_events() {
  for (auto& [peer, s] : sessions_) {
    const PlayerEntity* p = s.state == State::InWorld ? player_of(s) : nullptr;
    if (!p) continue;
    proto::WorldEvents msg;
    if (event_ && (event_phase_ == EventPhase::Muster || event_phase_ == EventPhase::Running)) {
      const EventDef& e = *event_;
      proto::WorldEvent w;
      w.id = e.id;
      w.kind = static_cast<std::uint8_t>(e.kind);
      w.phase = static_cast<std::uint8_t>(event_phase_);
      w.name = e.name;
      w.zone_id = e.zone;
      w.zone = zone_display(e.zone);
      w.place = e.place;
      w.call = e.call;
      w.min_level = static_cast<std::uint8_t>(e.min_level);
      w.max_level = static_cast<std::uint8_t>(e.max_level);
      w.suits = event_suits(e, p->level);
      if (const EventDef* next = e.if_lost.empty() ? nullptr : content_.events.find(e.if_lost)) w.stakes = event_stakes(*next, content_);
      std::string why;
      w.may_go = may_go(s, *p, why);
      msg.events.push_back(std::move(w));
    }
    proto::encode_packet_into(msg, send_buf_);
    const std::uint64_t h = bytes_hash(send_buf_);
    if (h == s.events_hash) continue;
    s.events_hash = h;
    if (!msg.events.empty())  // the time left is told along with news, and is none itself
      if (const Zone* z = event_zone()) msg.events.front().seconds = static_cast<std::uint16_t>(std::clamp(z->event_seconds_left(), 0, 65535));
    send(peer, msg);
  }
}

// /events: what is on. /events go: there, from a city.
bool GameServer::events_command(Session& s, const Command& c) {
  if (c.name != "events" && c.name != "event") return false;
  if (c.arg(0) == "go") return event_go(s), true;
  const Zone* z = event_zone();
  if (!z || (event_phase_ != EventPhase::Muster && event_phase_ != EventPhase::Running)) return system_to(s, "All is quiet just now. The heralds will call when it is not."), true;
  const EventDef& e = *event_;
  system_to(s, e.name + " (a " + event_kind_text(e.kind) + "), " + e.place + " in " + zone_display(e.zone) + ", for levels " + std::to_string(e.min_level) + " to " +
                   std::to_string(e.max_level) + ". " + (event_phase_ == EventPhase::Muster ? "It begins in " : "Time left: ") + time_words(z->event_seconds_left()) + ".");
  std::string why;
  const PlayerEntity* p = player_of(s);
  if (p) system_to(s, may_go(s, *p, why) ? std::string("/events go takes you there.") : why);
  return true;
}

// /gm event list | start ID [now] | stop
void GameServer::gm_event(Session& s, const Command& c) {
  const std::string& what = c.arg(1);
  if (what == "stop") {
    Zone* z = event_zone();
    if (!z) return system_to(s, "No world event is on.");
    audit(s, "event", event_->id, "stop");
    z->stop_event(*this);
    if (event_phase_ == EventPhase::Lost) event_phase_ = EventPhase::Running;  // called off: nothing follows, though it was lost already
    events_tick();
    return system_to(s, "It is over.");
  }
  if (what == "start") {
    const EventDef* e = content_.events.find(c.arg(2));
    if (!e) return system_to(s, "Usage: /gm event start ID [now] (unknown event '" + c.arg(2) + "'; /gm event list).");
    if (event_) return system_to(s, "'" + event_->id + "' is on already (/gm event stop).");
    if (!begin_event(*e, c.arg(3) == "now" ? 3.0f : content_.events.rules.muster_seconds)) return system_to(s, "It could not be started.");
    audit(s, "event", e->id, "start");
    return system_to(s, e->name + " is called in " + zone_display(e->zone) + ".");
  }
  if (what != "list") return system_to(s, "Usage: /gm event list | start ID [now] | stop");
  std::string line;
  for (const EventDef& e : content_.events.events) {
    const std::string one = e.id + " (" + std::to_string(e.min_level) + "-" + std::to_string(e.max_level) + ")";
    if (line.size() + one.size() > 240) system_to(s, std::exchange(line, ""));
    line += (line.empty() ? "" : ", ") + one;
  }
  system_to(s, line.empty() ? "There are no world events." : line);
  const int wait = static_cast<int>(std::max(0.0, events_.next_at() - now_));
  system_to(s, event_ ? "On now: " + event_->id + "." : "The next may come in " + time_words(wait) + ".");
}

}  // namespace ef::game
