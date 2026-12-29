// Phase 65: a world event in its zone: raiders on the march, a rift and its shards, a giant on its way; who is there,
// what each of them did, and what they get for it. The rules are in events.hpp; when and where one comes is the game
// server's (game_server_events.cpp).
#include <algorithm>
#include <cmath>

#include "game/zone.hpp"

namespace ef::game {

namespace {
constexpr float kArrived = 3.0f;        // so near a point of the way is there
constexpr std::size_t kMostCreatures = 60;  // no more of an event's at once (but for whoever leads them, who always comes)
constexpr float kForget = 8.0f;         // a shard left alone so long is no longer fought
constexpr float kHurtLately = 20.0f;    // healing one hurt so long ago still counts
// Phase 69: who counts as being at a city's gate, and not only in the city: near where help gathers, the gate, or a raider.
constexpr float kSiegeMusterRadius = 25.0f;
constexpr float kSiegeGateRadius = 60.0f;
constexpr float kSiegeRaiderRadius = 40.0f;
constexpr int kLeaderWeighs = 3;        // a raid's leader getting through is as bad as so many of the others

std::string counted(int n, const char* one, const char* many) { return std::to_string(n) + " " + (n == 1 ? one : many); }
}  // namespace

bool Zone::start_event(const EventDef& def, float muster_seconds, ZoneSink& sink) {
  if (event_ || def.zone != def_.id || def.way.empty()) return false;
  event_ = std::make_unique<ZoneEvent>();
  event_->def = &def;
  // Wounds from an earlier one are nothing to this one.
  for (auto& [id, p] : players_) p.event_hurt = {};
  for (auto& [id, m] : mobs_) m.event_hurt = {};
  event_->until = tick_ + std::max<std::uint32_t>(1, ticks(muster_seconds));
  if (def.kind == EventKind::Siege) event_turn_out(sink);
  for (const auto& [id, p] : players_) send_event(p, sink);
  return true;
}

void Zone::stop_event(ZoneSink& sink) {
  if (!event_) return;
  event_clear_creatures(sink);
  event_stand_down(sink);
  event_.reset();
  for (const auto& [id, p] : players_) send_event(p, sink);
}

int Zone::event_seconds_left() const {
  if (!event_ || event_->until <= tick_) return 0;
  return static_cast<int>(std::ceil(static_cast<float>(event_->until - tick_) * dt_));
}

void Zone::event_say(const std::string& text, ZoneSink& sink) {
  for (const auto& [id, p] : players_) send(sink, p, proto::ChatMessage{kChatSystem, "", text});
}

// ---------------------------------------------------------------- its course

void Zone::event_tick(ZoneSink& sink) {
  if (event_->phase == EventPhase::Muster && tick_ >= event_->until) {
    event_->phase = EventPhase::Running;
    event_->until = tick_ + std::max<std::uint32_t>(1, ticks(event_->def->seconds));
    event_say(event_->def->name + ": it begins! " + event_->def->goal + ".", sink);
    if (event_->def->kind == EventKind::Rift)
      for (const EventPoint& at : event_->def->way) {
        const MobEntity* m = event_spawn(event_->def->shard, EventRole::Shard, {at.x, 0.0f, at.z}, sink);
        if (m) event_->shards.push_back({m->id, tick_ + ticks(2.0f), false});
      }
  }
  if (event_->phase == EventPhase::Muster || event_->phase == EventPhase::Running) {
    const auto stood = event_->watch.size();
    std::erase_if(event_->watch, [this](EntityId id) {
      const MobEntity* m = find_mob(id);
      return !m || !m->alive();
    });
    if (event_->watch.size() < stood)
      event_say(event_->watch.empty() ? "The last of the watch at the gate has fallen!" : "One of the watch falls! " + counted(static_cast<int>(event_->watch.size()), "still holds", "still hold") + " the gate.", sink);
  }
  if (event_->phase == EventPhase::Running) {
    std::erase_if(event_->creatures, [this](EntityId id) {
      const MobEntity* m = find_mob(id);
      return !m || !m->alive();
    });
    event_size(sink);
    switch (event_->def->kind) {
      case EventKind::March:
      case EventKind::Siege: event_march(sink); break;
      case EventKind::Rift: event_rift(sink); break;
      case EventKind::Giant: event_giant(sink); break;
    }
    if (event_->phase == EventPhase::Running && tick_ >= event_->until) event_over(false, sink);
  } else if (event_->phase != EventPhase::Muster && tick_ >= event_->until) {
    event_stand_down(sink);
    event_.reset();
  }
  for (const auto& [id, p] : players_) send_event(p, sink);
}

MobEntity* Zone::event_spawn(const std::string& mob, EventRole role, const Vec3& at, ZoneSink& /*sink*/) {
  const MobDef* base = content_.find_mob(mob);
  if (!base || (event_->creatures.size() >= kMostCreatures && role != EventRole::Leader)) return nullptr;
  MobDef d = *base;
  d.flee_hp_pct = 0.0f;  // nobody has to run after them
  // Phase 68: a raider charmed away was one fewer to stop: the raid could end with it still on its feet.
  if (role == EventRole::Raider || role == EventRole::Leader) d.charm_immune = true;
  if (role == EventRole::Shard) {
    d.aggro_radius = d.wander_radius = 0.0f;
    d.assist = false;
    d.charm_immune = true;
  }
  MobEntity* m = find_mob(spawn_mob(d, at));
  if (!m) return nullptr;
  m->event_role = role;
  const bool walks = role == EventRole::Raider || (role == EventRole::Leader && event_->def->kind != EventKind::Rift);
  if (walks) {
    m->event_at = 1;
    m->event_pace = m->def->run_speed * 0.4f;
    if (event_->def->kind == EventKind::Giant) {  // so slow that it is on its way for most of the time there is
      float way = 0.0f;
      for (std::size_t i = 1; i < event_->def->way.size(); ++i)
        way += std::hypot(event_->def->way[i].x - event_->def->way[i - 1].x, event_->def->way[i].z - event_->def->way[i - 1].z);
      m->event_pace = std::clamp(way / (event_->def->seconds * 0.75f), 0.4f, m->def->run_speed * 0.5f);
    }
  }
  if (role == EventRole::Leader || role == EventRole::Shard) {
    int& full = role == EventRole::Leader ? event_->leader_hp : event_->shard_hp;
    full = m->stats.max_hp;
    m->stats.max_hp = m->hp = static_cast<int>(std::lround(static_cast<float>(full) * event_health_mult(content_.events.rules, event_->players)));
  }
  if (role == EventRole::Leader) event_->leader = m->id;
  event_->creatures.push_back(m->id);
  return m;
}

// Those near one of its creatures, or near what it is all about, and to whom it is worth something.
void Zone::event_size(ZoneSink& /*sink*/) {
  const EventRules& R = content_.events.rules;
  const EventDef& d = *event_->def;
  struct Place {
    Vec3 at;
    float radius;
  };
  // A city has people in it who came to shop: they do not make it any harder for those who fight. (Its road ends near the plaza.)
  const bool siege = d.kind == EventKind::Siege;
  std::vector<Place> places;
  if (siege) {
    places.push_back({{d.muster.x, 0.0f, d.muster.z}, kSiegeMusterRadius});
    for (const auto& at : d.posts) places.push_back({{at.x, 0.0f, at.z}, kSiegeGateRadius});
  } else if (d.kind != EventKind::Giant) {
    places.push_back({{d.way.back().x, 0.0f, d.way.back().z}, R.radius});
  }
  for (const EntityId id : event_->creatures)
    if (const MobEntity* m = find_mob(id)) places.push_back({m->pos, siege ? kSiegeRaiderRadius : R.radius});
  int here = 0;
  int companions = 0;
  for (const auto& [id, p] : players_) {
    if (p.dead || p.transferring || !event_open_to(d, p.level, rules_.con)) continue;
    if (std::none_of(places.begin(), places.end(), [&](const Place& near) { return horizontal_distance(near.at, p.pos) <= near.radius; })) continue;
    ++here;
    companions += static_cast<int>(std::count_if(p.companions.begin(), p.companions.end(), [](const HiredCompanion& c) { return c.entity != 0; }));
  }
  here = std::min(event_company(here, companions), R.most_counted);
  if (here <= event_->players) return;
  event_->players = here;
  const float mult = event_health_mult(R, here);
  const auto grow = [&](EntityId id, int full) {
    MobEntity* m = find_mob(id);
    if (!m || !m->alive()) return;
    const int now = std::max(m->stats.max_hp, static_cast<int>(std::lround(static_cast<float>(full) * mult)));
    // As hurt as it was: what they did to it so far is not undone.
    m->hp = std::max(1, static_cast<int>(static_cast<double>(m->hp) * now / std::max(1, m->stats.max_hp)));
    m->hurt_to = std::numeric_limits<int>::max();
    m->stats.max_hp = now;
    m->changed_tick = tick_;
  };
  grow(event_->leader, event_->leader_hp);
  for (const auto& s : event_->shards) grow(s.id, event_->shard_hp);
}

bool Zone::event_arrived(const MobEntity& m) const {
  return m.alive() && !m.is_pet() && m.event_pace > 0.0f && m.event_at >= event_->def->way.size() && (m.state == AiState::Idle || m.state == AiState::Wander);
}

void Zone::event_march(ZoneSink& sink) {
  const EventDef& d = *event_->def;
  int lost = 0;
  for (const EntityId id : std::vector<EntityId>(event_->creatures)) {
    MobEntity* m = find_mob(id);
    if (!m || !event_arrived(*m)) continue;
    lost += m->event_role == EventRole::Leader ? kLeaderWeighs : 1;
    remove_pet_entity(*m, sink);
  }
  if (lost > 0) {
    event_->got_through += lost;
    const int left = d.bears - event_->got_through;
    if (left <= 0) return event_over(false, sink);
    event_say(counted(lost, "raider gets", "raiders get") + " through! " + counted(left, "more", "more") + ", and all is lost.", sink);
  }
  const auto fighting = std::count_if(event_->creatures.begin(), event_->creatures.end(), [this](EntityId id) {
    const MobEntity* m = find_mob(id);
    return m && m->alive() && !m->is_pet();  // (one charmed is out of it, for as long as it is)
  });
  if (event_->waves >= d.waves.size()) {
    if (fighting == 0) event_over(true, sink);
    return;
  }
  if (event_->waves > 0 && fighting > 0 && tick_ < event_->next_wave) return;
  const EventPack& w = d.waves[event_->waves];
  const int n = std::min(event_pack_size(content_.events.rules, w.count, event_->players), static_cast<int>(kMostCreatures));
  if (fighting > 0 && event_->creatures.size() + static_cast<std::size_t>(n) > kMostCreatures) return;  // no room yet: it waits
  ++event_->waves;
  event_->next_wave = tick_ + ticks(d.wave_seconds);
  // They come on in rows of three.
  const float dx = d.way[1].x - d.way[0].x;
  const float dz = d.way[1].z - d.way[0].z;
  const float len = std::max(0.001f, std::hypot(dx, dz));
  const auto at = [&](int i) {
    const int row = i / 3;
    const auto side = static_cast<float>(i % 3 - 1) * 1.8f;
    const auto back = static_cast<float>(row) * 2.2f;
    return Vec3{d.way[0].x - dx / len * back - dz / len * side, 0.0f, d.way[0].z - dz / len * back + dx / len * side};
  };
  for (int i = 0; i < n; ++i) event_spawn(w.mobs[static_cast<std::size_t>(i) % w.mobs.size()], EventRole::Raider, at(i), sink);
  if (event_->waves == d.waves.size() && !d.leader.empty()) {
    if (const MobEntity* m = event_spawn(d.leader, EventRole::Leader, at(n + 1), sink)) {
      event_->leader_came = true;
      event_say(m->def->name + " comes with the last of them!", sink);
    }
  } else if (event_->waves > 1) {
    event_say("More raiders are on the way!", sink);
  }
}

void Zone::event_rift(ZoneSink& sink) {
  const EventDef& d = *event_->def;
  int whole = 0;
  bool broke = false;
  for (auto& s : event_->shards) {
    if (s.broken) continue;
    MobEntity* m = find_mob(s.id);
    if (!m || !m->alive()) {
      s.broken = broke = true;
      continue;
    }
    ++whole;
    if (tick_ - m->changed_tick > ticks(kForget)) m->threat.clear();
  }
  if (broke) event_say(whole > 0 ? "A shard breaks! " + counted(whole, "still holds", "still hold") + " the rift open." : "The last shard breaks!", sink);
  for (std::size_t i = 0; i < event_->shards.size(); ++i) {
    auto& s = event_->shards[i];
    if (s.broken || tick_ < s.next_through) continue;
    const auto mine = std::count_if(event_->creatures.begin(), event_->creatures.end(), [&](EntityId id) {
      const MobEntity* m = find_mob(id);
      return m && m->event_role == EventRole::Through && m->event_at == i;
    });
    if (mine >= event_pack_size(content_.events.rules, d.through.count, event_->players)) continue;
    s.next_through = tick_ + std::max<std::uint32_t>(1, ticks(d.through_seconds));
    const float ang = static_cast<float>(rng_.uniform()) * 6.2831853f;
    const Vec3 at{d.way[i].x + std::cos(ang) * 4.0f, 0.0f, d.way[i].z + std::sin(ang) * 4.0f};
    if (MobEntity* m = event_spawn(d.through.mobs[static_cast<std::size_t>(rng_.range(0, static_cast<int>(d.through.mobs.size()) - 1))], EventRole::Through, at, sink)) m->event_at = i;
  }
  if (whole > 0 || event_->phase != EventPhase::Running) return;
  if (d.leader.empty() || event_->leader_slain) return event_over(true, sink);
  if (!event_->leader_came) {
    const EventPoint mid = d.way[d.way.size() / 2];
    const MobEntity* m = event_spawn(d.leader, EventRole::Leader, {mid.x, 0.0f, mid.z}, sink);
    event_->leader_came = true;
    if (m) event_say(m->def->name + " forces a way through before it closes!", sink);
  } else if (const MobEntity* m = find_mob(event_->leader); !m || !m->alive()) {
    event_over(true, sink);  // (gone some other way)
  }
}

void Zone::event_giant(ZoneSink& sink) {
  if (event_->leader_slain) return event_over(true, sink);
  if (!event_->leader_came) {
    const EventPoint& at = event_->def->way.front();
    event_->leader_came = true;
    event_spawn(event_->def->leader, EventRole::Leader, {at.x, 0.0f, at.z}, sink);
    return;
  }
  const MobEntity* m = find_mob(event_->leader);
  if (!m || !m->alive() || event_arrived(*m)) event_over(false, sink);
}

bool Zone::event_walk(MobEntity& m) {
  if (m.event_pace <= 0.0f || !event_ || m.is_pet()) return false;
  if (m.state != AiState::Idle && m.state != AiState::Wander) return true;
  m.home = m.pos;
  const auto& way = event_->def->way;
  // Each keeps its own place beside the others, so they do not walk inside one another.
  const float off = m.event_role == EventRole::Leader ? 0.0f : 1.6f;
  const auto spot = [&](std::size_t i) {
    return Vec3{way[i].x + off * static_cast<float>(static_cast<int>(m.id % 3) - 1), 0.0f, way[i].z + off * static_cast<float>(static_cast<int>(m.id / 3 % 3) - 1)};
  };
  while (m.event_at < way.size() && horizontal_distance(m.pos, spot(m.event_at)) <= kArrived) ++m.event_at;
  if (m.event_at >= way.size()) return true;
  if (m.state == AiState::Idle) set_mob_state(m, AiState::Wander);
  m.dest = spot(m.event_at);
  return true;
}

void Zone::event_on_death(const MobEntity& m) {
  if (!event_ || event_->phase != EventPhase::Running) return;
  if (m.id == event_->leader) event_->leader_slain = true;
  if (m.event_role == EventRole::Raider || m.event_role == EventRole::Leader) ++event_->slain;
}

// ---------------------------------------------------------------- who did what

EventPart* Zone::event_part(PlayerEntity& p) {
  if (!event_ || event_->phase != EventPhase::Running || !event_open_to(*event_->def, p.level, rules_.con)) return nullptr;
  EventPart& part = event_->parts[p.char_id];
  if (part.name.empty()) part.name = p.name;
  return &part;
}

void Zone::event_note_dealt(PlayerEntity& p, const MobEntity& /*m*/, int amount) {
  if (EventPart* part = event_part(p)) part->dealt += amount;
}

void Zone::event_note_healed(PlayerEntity& healer, EventHurt& hurt, double amount) {
  if (!event_ || amount <= 0.0 || hurt.tick == 0 || tick_ - hurt.tick > ticks(kHurtLately)) return;
  const double counts = std::min(amount, hurt.wounds);  // Phase 68: other wounds (a fall, one's own spells) are not the event's
  hurt.wounds -= counts;
  if (counts <= 0.0) return;
  if (EventPart* part = event_part(healer)) part->healed += counts;
}

void Zone::event_note_taken(PlayerEntity& p, EventHurt& hurt, EntityId source, int amount) {
  if (!event_ || source == 0) return;
  const MobEntity* m = find_mob(source);
  if (!m || !event_foe(m->event_role) || m->is_pet()) return;
  if (hurt.tick == 0 || tick_ - hurt.tick > ticks(kHurtLately)) hurt.wounds = 0.0;
  hurt.tick = tick_;
  hurt.wounds += std::max(0, amount);
  if (EventPart* part = event_part(p)) part->taken += amount;
}

// ---------------------------------------------------------------- its end

void Zone::event_clear_creatures(ZoneSink& sink) {
  for (const EntityId id : std::exchange(event_->creatures, {})) {
    MobEntity* m = find_mob(id);
    if (!m || !m->alive()) continue;
    for (auto& [pid, p] : players_)
      if (p.target == id) stop_attacks(p);
    remove_pet_entity(*m, sink);  // no corpse, off every hate list
  }
}

// ---------------------------------------------------------------- Phase 69: at a city's gate

void Zone::event_turn_out(ZoneSink& /*sink*/) {
  const MobDef* base = content_.find_mob(event_->def->watch);
  if (!base) return;
  const auto& way = event_->def->way;
  for (const EventPoint& at : event_->def->posts) {
    MobEntity* m = find_mob(spawn_mob(*base, {at.x, 0.0f, at.z}));
    if (!m) continue;
    m->event_role = EventRole::Watch;
    m->yaw = std::atan2(-(way.front().x - at.x), -(way.front().z - at.z));
    event_->watch.push_back(m->id);
  }
}

void Zone::event_stand_down(ZoneSink& sink) {
  for (const EntityId id : std::exchange(event_->watch, {}))
    if (MobEntity* m = find_mob(id); m && m->alive()) {
      for (auto& [pid, p] : players_)
        if (p.target == id) stop_attacks(p);
      remove_pet_entity(*m, sink);
    }
}

bool Zone::event_spares(const MobEntity& m, const PlayerEntity& p) const {
  if (!event_ || event_->def->kind != EventKind::Siege || !event_foe(m.event_role) || m.threat.contains(p.id)) return false;
  return !event_open_to(*event_->def, p.level, rules_.con) || tick_ - p.arrived_tick < ticks(content_.events.rules.arrive_grace);
}

bool Zone::event_at_gate(const MobEntity& a, const MobEntity& b) const {
  if (!event_ || event_->def->kind != EventKind::Siege) return false;
  return (a.def->guard && event_foe(b.event_role)) || (b.def->guard && event_foe(a.event_role));
}

bool Zone::event_fell_at_gate(EntityId killer) const {
  if (!event_ || event_->def->kind != EventKind::Siege) return false;
  const auto it = mobs_.find(killer);
  // (One that is gone for good was one of them: its poison outlives it, and nothing else in a city is ever taken off the list.)
  if (it == mobs_.end()) return killer != 0 && !find(killer);
  return event_foe(it->second.event_role);
}

void Zone::event_over(bool won, ZoneSink& sink) {
  event_->settled = event_done_by_all();
  event_->phase = won ? EventPhase::Won : EventPhase::Lost;
  event_->until = tick_ + std::max<std::uint32_t>(1, ticks(content_.events.rules.linger_seconds));
  event_clear_creatures(sink);
  event_say(event_->def->name + ": " + (won ? event_->def->won : event_->def->lost), sink);
  if (!won && !event_->def->if_lost.empty()) event_say("It does not end here.", sink);
  event_reward_all(won, sink);
}

// What all who are here did, and how many they are. Whoever has gone is not paid, and takes nothing from the shares of
// those who stayed; what they did is kept for them until the end.
std::pair<double, int> Zone::event_done_by_all() const {
  if (event_->phase == EventPhase::Won || event_->phase == EventPhase::Lost) return event_->settled;
  double total = 0.0;
  int players = 0;
  for (const auto& [id, p] : players_)
    if (const auto it = event_->parts.find(p.char_id); it != event_->parts.end())
      if (const double s = event_score(content_.events.rules, it->second); s > 0.0) {
        total += s;
        ++players;
      }
  return {total, players};
}

void Zone::event_reward_all(bool won, ZoneSink& sink) {
  const EventContent& ec = content_.events;
  const EventDef& d = *event_->def;
  const auto [total, players] = event_done_by_all();
  const EventToken* token = ec.token_for(d);
  const ItemDef* item = token ? content_.find_item(token->item) : nullptr;
  for (const auto& [cid, part] : event_->parts) {
    PlayerEntity* p = find_by_char(cid);
    const int tier = event_tier(ec.rules, event_score(ec.rules, part), total, players);
    if (!p || tier == 0) continue;
    const auto say = [&](const std::string& text) { send(sink, *p, proto::ChatMessage{kChatSystem, "", text}); };
    const int level = std::clamp(std::min(p->level, d.max_level), 1, std::max(1, rules_.max_level - 1));
    const EventReward r = event_reward(ec.rules, tier, level, won);
    say(event_tier_text(tier));
    std::uint64_t coin = static_cast<std::uint64_t>(std::max(0, r.coin));
    if (item && r.tokens > 0) {
      int got = 0;
      for (int i = 0; i < r.tokens; ++i) got += give(p->id, item->id, 1, sink) ? 1 : 0;
      if (got > 0) {
        say("You receive " + (got > 1 ? std::to_string(got) + " " : std::string()) + item->name + ".");
        mark_inventory(*p);
      }
      if (const int over = r.tokens - got; over > 0) {
        coin += static_cast<std::uint64_t>(over) * vendor_sell_price(item->value, p->stats.stats.cha, rules_.economy);  // (Phase 68: what a vendor gives)
        say("Your pack is full: you are paid for " + counted(over, "token", "tokens") + " instead.");
      }
    }
    if (coin > 0) add_coin(p->id, coin, sink);
    if (won) {
      count_deed(*p, tally::kEvent);
      switch (d.kind) {
        case EventKind::March: count_deed(*p, tally::kEventRaid); break;
        case EventKind::Rift: count_deed(*p, tally::kEventRift); break;
        case EventKind::Giant: count_deed(*p, tally::kEventGiant); break;
        case EventKind::Siege: count_deed(*p, tally::kEventSiege); break;
      }
      if (tier >= 3 && players > 1) count_deed(*p, tally::kEventForemost);
      if (const TrophyDef* t = content_.halls.trophy_for_event(d.kind)) sink.zone_trophy_won(*p, *t);  // Phase 77
    }
    award_xp(*p, quest_xp(r.xp_levels, total_xp_for_level(level + 1, rules_.xp) - total_xp_for_level(level, rules_.xp)), sink);
    p->save_dirty = true;
  }
  // (Saved together: the first of them brings all the others along.)
  for (const auto& [cid, part] : event_->parts)
    if (const PlayerEntity* p = find_by_char(cid); p && p->save_dirty) sink.zone_character_changed(*p);
}

// ---------------------------------------------------------------- what is shown of it

void Zone::send_event(const PlayerEntity& p, ZoneSink& sink) {
  proto::EventState st;
  if (!event_) return send(sink, p, st);
  const EventDef& d = *event_->def;
  const EventRules& R = content_.events.rules;
  const auto word = [](int n) { return static_cast<std::uint16_t>(std::clamp(n, 0, 65535)); };
  st.id = d.id;
  st.kind = static_cast<std::uint8_t>(d.kind);
  st.phase = static_cast<std::uint8_t>(event_->phase);
  st.name = d.name;
  st.place = d.place;
  st.goal = d.goal;
  st.seconds = word(event_seconds_left());
  st.players = static_cast<std::uint8_t>(std::clamp(event_->players, 0, 255));
  st.counts = event_open_to(d, p.level, rules_.con);
  st.note = event_->phase == EventPhase::Won ? d.won : event_->phase == EventPhase::Lost ? d.lost : d.call;
  if (const EventDef* next = d.if_lost.empty() ? nullptr : content_.events.find(d.if_lost)) st.stakes = event_stakes(*next, content_);
  st.watch = static_cast<std::uint8_t>(std::min<std::size_t>(event_->watch.size(), 255));
  st.watch_of = static_cast<std::uint8_t>(std::min<std::size_t>(d.posts.size(), 255));
  const auto mark = [&](const Vec3& at, std::uint8_t what) {
    if (st.marks.size() < 24) st.marks.push_back({at.x, at.z, what});
  };
  const bool on = event_->phase == EventPhase::Muster || event_->phase == EventPhase::Running;
  const MobEntity* leader = find_mob(event_->leader);
  if (leader && !leader->alive()) leader = nullptr;
  switch (d.kind) {
    case EventKind::March:
    case EventKind::Siege: {
      st.done = word(event_->slain);
      int coming = 0;
      for (const EntityId id : event_->creatures)
        if (const MobEntity* m = find_mob(id); m && m->alive()) ++coming;
      for (std::size_t i = event_->waves; i < d.waves.size(); ++i) coming += event_pack_size(R, d.waves[i].count, event_->players);
      if (event_->waves < d.waves.size() && !d.leader.empty()) ++coming;
      st.want = word(event_->slain + (event_->phase == EventPhase::Won || event_->phase == EventPhase::Lost ? 0 : coming));
      st.lost = word(event_->got_through);
      st.bears = word(d.bears);
      mark({d.way.back().x, 0.0f, d.way.back().z}, 3);
      break;
    }
    case EventKind::Rift:
      st.want = word(static_cast<int>(d.way.size()));
      st.done = word(static_cast<int>(std::count_if(event_->shards.begin(), event_->shards.end(), [](const auto& s) { return s.broken; })));
      if (leader) st.goal = std::string("Slay ") + leader->def->name.substr(0, 58);
      if (on) {  // the rift itself, amid where its shards stand or stood
        Vec3 mid;
        for (const auto& at : d.way) mid = {mid.x + at.x, 0.0f, mid.z + at.z};
        const auto n = static_cast<float>(d.way.size());
        mark({mid.x / n, 0.0f, mid.z / n}, 4);
      }
      for (std::size_t i = 0; i < d.way.size(); ++i)
        if (on && (event_->shards.empty() || (i < event_->shards.size() && !event_->shards[i].broken))) mark({d.way[i].x, 0.0f, d.way[i].z}, 2);
      break;
    case EventKind::Giant:
      st.want = 100;
      st.done = event_->phase == EventPhase::Won ? 100 : !leader ? 0 : word(100 - static_cast<int>(std::ceil(100.0f * static_cast<float>(leader->hp) / static_cast<float>(std::max(1, leader->stats.max_hp)))));
      if (event_->phase == EventPhase::Muster) mark({d.way.front().x, 0.0f, d.way.front().z}, 1);
      break;
  }
  if (event_->phase == EventPhase::Running)
    for (const EntityId id : event_->creatures)
      if (const MobEntity* m = find_mob(id); m && m->alive() && (m->event_role == EventRole::Leader || m->event_role == EventRole::Raider))
        mark(m->pos, m->event_role == EventRole::Leader ? 1 : 0);
  if (const auto it = event_->parts.find(p.char_id); it != event_->parts.end()) {
    const auto [total, players] = event_done_by_all();
    st.tier = static_cast<std::uint8_t>(event_tier(R, event_score(R, it->second), total, players));
  }
  send(sink, p, st);
}

}  // namespace ef::game
