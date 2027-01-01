#include "robot.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <queue>

#include "game/rules.hpp"
#include "game/spells.hpp"

namespace ef::playthrough {

using namespace ef::game;

namespace {

constexpr int kThinkEvery = 4;           // ticks: five times a second
constexpr float kReach = 7.0f;           // metres from a body to loot it
constexpr std::uint8_t kGoalCorpse = 4;  // QuestGoal.kind

float frac(int have, int most) { return most > 0 ? static_cast<float>(have) / static_cast<float>(most) : 1.0f; }

}  // namespace

Robot::Robot(World& world, Story& story, bool talkative, bool hears) : world_(world), content_(world.content()), story_(story), talkative_(talkative), hears_(hears) {}

void Robot::note(const std::string& what) {
  ++story_.notes[what];
  say("! " + what);
}

void Robot::say(const std::string& what) {
  if (!talkative_) return;
  const int s = static_cast<int>(now());
  const Zone* z = zone_id_.empty() ? nullptr : world_.server().zone(zone_id_);  // (not me_: this may be said while they are on the way)
  const PlayerEntity* p = z ? z->find(id_) : nullptr;
  std::printf("%3d:%02d:%02d L%-2d %-18s %s\n", s / 3600, s / 60 % 60, s % 60, p ? p->level : 0, zone_id_.c_str(), what.c_str());
  std::fflush(stdout);
}

bool Robot::enter(std::int64_t char_id) {
  send(proto::EnterWorld{static_cast<std::uint64_t>(char_id)});
  for (int i = 0; i < 40 && id_ == 0; ++i) {
    world_.tick();
    read_mail();
  }
  if (!me()) return false;
  story_.levels.emplace_back(me_->level, now());
  return true;
}

const PlayerEntity* Robot::me() {
  zone_ = zone_id_.empty() ? nullptr : world_.server().zone(zone_id_);
  me_ = zone_ ? zone_->find(id_) : nullptr;
  return me_;
}

// ---------------------------------------------------------------- mail

void Robot::read_mail() {
  for (const auto& data : world_.take_mail()) open(data);
}

void Robot::open(const std::vector<std::uint8_t>& data) {
  if (proto::EnterWorldResult in; proto::decode_packet(data, in)) {
    if (!in.ok) return note("could not enter: " + in.message);
    id_ = in.entity_id;
    crossings_.push_back(now());
    if (crossings_.size() > 8) crossings_.pop_front();
    zone_id_ = in.zone_id;
    if (in.zone_change) seq_ += Zone::kZoneChangeSeqGap;  // (as the client counts on: anything lower is taken for old)
    guide_ = {};
    guided_ = false;
    delve_.reset();
    halt();
    quarry_ = 0;
    leave_be_.clear();
    looted_.clear();
    last_foes_.clear();
    spot_since_ = -1.0;
    spot_for_.clear();
    stuck_ = 0;
    trail_.clear();
    flee_until_ = 0.0;
    return;
  }
  if (proto::QuestGuide g; proto::decode_packet(data, g)) {
    guide_ = std::move(g);
    guided_ = true;
    if (hears_) {
      std::string all = "   guide:";
      for (const auto& at : guide_.goals) all += " " + at.quest_id + "/" + std::to_string(at.kind) + (at.zone != zone_id_ ? ">" + at.zone : "");
      for (const auto& at : guide_.next) all += " next " + at.quest_id;
      say(all + " marks " + std::to_string(guide_.marks.size()));
    }
    return;
  }
  if (proto::DelveState d; proto::decode_packet(data, d)) {
    delve_ = std::move(d);
    return;
  }
  if (proto::AbilityResult r; proto::decode_packet(data, r)) {
    if (!r.ok) last_refusal_ = r.message;
    if (!r.ok && r.message == "You cannot see your target.") blind_until_ = now() + 4.0;
    if (hears_ && !r.ok) say("   (" + r.message + ")");
    return;
  }
  if (proto::ChatMessage c; proto::decode_packet(data, c)) {
    if (c.channel == chat_id(ChatChannel::System)) last_refusal_ = c.text;
    if (hears_ && c.channel != chat_id(ChatChannel::Combat)) say("   \"" + c.text + "\"");
    return;
  }
  if (proto::Kick k; proto::decode_packet(data, k)) note("was thrown out: " + k.reason);
}

// ---------------------------------------------------------------- one tick

void Robot::step() {
  read_mail();
  if (world_.cut_off()) story_.cut_off = true;
  story_.seconds = now();
  if (!me()) return;
  if (me_->level > story_.levels.back().first) {
    say("reaches level " + std::to_string(me_->level) + " (" + std::to_string(me_->coin) + " copper)");
    for (int l = story_.levels.back().first + 1; l <= me_->level; ++l) story_.levels.emplace_back(l, now());
  }
  story_.coin = me_->coin;
  if (world_.ticks() % kThinkEvery == 0) {
    if (now() >= pause_until_ || !last_foes_.empty()) think();
    if (!me()) return;  // (a word at the right place may have taken it to another zone)
  }
  story_.spent[doing_] += 0.05;
  if (!quest_.empty()) {
    QuestStory& q = story_.quests[quest_];
    q.busy += 0.05;
    if (walking_ && last_foes_.empty()) q.walked += 0.05;
  }
  drive();
}

void Robot::think() {
  if (me_->dead) return when_dead();
  dead_since_ = -1.0;
  if (now() - kit_at_ > 2.0) {
    kit_ = kit_of(content_, *me_);
    kit_at_ = now();
  }
  look_out();
  mind_step();
  if (last_foes_.empty() && !resting_ && (trail_.empty() || horizontal_distance(trail_.back(), me_->pos) > 8.0f)) {
    trail_.push_back(me_->pos);
    if (trail_.size() > 40) trail_.erase(trail_.begin());
  }
  if (fight()) {
    resting_ = false;
    return;
  }
  if (me_->cast.casting()) return doing("casts");
  if (me_->auto_attack) swing(false);
  choose();
}

// ---------------------------------------------------------------- walking

void Robot::halt() {
  walking_ = false;
  path_.clear();
  path_at_ = 0;
}

void Robot::face(const Vec3& at) {
  const float dx = at.x - me_->pos.x, dz = at.z - me_->pos.z;
  if (dx * dx + dz * dz > 0.01f) yaw_ = std::atan2(-dx, -dz);
}

bool Robot::go(const Vec3& to, float within) {
  if (horizontal_distance(me_->pos, to) <= within) {
    halt();
    return true;
  }
  if (!walking_) {
    watched_ = me_->pos;
    watched_at_ = now();
  }
  walking_ = true;
  goal_ = to;
  within_ = within;
  return false;
}

void Robot::drive() {
  float dx = 0.0f, dz = 0.0f;
  const bool held = me_->dead || me_->stunned_until > zone_->now() || (control_bits(me_->buffs) & (kControlRoot | kControlMez | kControlFear)) != 0;
  if (walking_ && !me_->cast.casting() && !held) {
    if (horizontal_distance(me_->pos, goal_) <= within_) {
      halt();
    } else if (now() < sidestep_until_) {
      const Vec3 f = forward_of(yaw_);
      dx = f.x;
      dz = f.z;
    } else {
      bool moved_on = horizontal_distance(planned_for_, goal_) > 1.5f;
      if (!moved_on && !danger_.empty() && now() - planned_at_ > 1.0 && path_at_ < path_.size())  // somebody has come into the way
        moved_on = near_danger(me_->pos, path_[path_at_]);
      if (path_at_ >= path_.size() || (moved_on && now() - planned_at_ > 0.5)) {
        path_.clear();
        path_at_ = 0;
        planned_for_ = goal_;
        planned_at_ = now();
        plan();
        if (hears_) {
          std::string all = "   way from " + std::to_string(me_->pos.x) + ", " + std::to_string(me_->pos.z) + ":";
          for (std::size_t i = 0; i < path_.size() && i < 6; ++i) all += " " + std::to_string(std::lround(path_[i].x)) + "," + std::to_string(std::lround(path_[i].z));
          say(all + " (" + std::to_string(path_.size()) + ") for " + std::to_string(std::lround(goal_.x)) + "," + std::to_string(std::lround(goal_.z)));
        }
      }
      while (path_at_ < path_.size() && horizontal_distance(me_->pos, path_[path_at_]) < (path_at_ + 1 == path_.size() ? 0.3f : 0.8f)) ++path_at_;
      if (path_at_ < path_.size()) {
        dx = path_[path_at_].x - me_->pos.x;
        dz = path_[path_at_].z - me_->pos.z;
        const float d = std::hypot(dx, dz);
        const float pace = content_.rules.movement.run_speed * move_speed_multiplier(me_->buffs) * 0.05f;
        const float k = d > 0.001f ? std::min(1.0f, d / std::max(pace, 0.01f)) / d : 0.0f;
        dx *= k;
        dz *= k;
        yaw_ = std::atan2(-dx, -dz);
      }
      if (now() - watched_at_ >= 3.0) {
        if (horizontal_distance(watched_, me_->pos) < 1.5f) {
          ++stuck_;
          if (hears_) say("   stuck at " + std::to_string(me_->pos.x) + ", " + std::to_string(me_->pos.z) + " for " + std::to_string(goal_.x) + ", " + std::to_string(goal_.z) + ", " + std::to_string(path_.size() - std::min(path_at_, path_.size())) + " more points, " + std::to_string(danger_.size()) + " to shun");
          static constexpr float kTurns[] = {1.57f, -1.57f, 3.14f, 0.8f, -0.8f, 2.4f, -2.4f};
          yaw_ += kTurns[static_cast<std::size_t>(stuck_) % std::size(kTurns)];
          sidestep_until_ = now() + 0.6 + 0.2 * (stuck_ % 5);
          path_.clear();
          path_at_ = 0;
          if (stuck_ == 8) note("cannot get through in " + zone_id_ + " near " + std::to_string(std::lround(me_->pos.x / 10.0f) * 10) + ", " + std::to_string(std::lround(me_->pos.z / 10.0f) * 10));
        } else {
          stuck_ = 0;
        }
        watched_ = me_->pos;
        watched_at_ = now();
      }
    }
  }
  proto::MoveInput m;
  m.seq = ++seq_;
  m.move_x = dx;
  m.move_z = dz;
  m.yaw = yaw_;
  m.pred_x = me_->pos.x;
  m.pred_y = me_->pos.y;
  m.pred_z = me_->pos.z;
  send(m);
}

// Creatures that would set upon them, but for the one they mean to fight and those by the place they mean to be.
void Robot::look_out() {
  danger_.clear();
  if (!walking_) return;
  zone_->for_each_mob([&](const MobEntity& m) {
    if (m.id == quarry_ || !m.alive() || m.away || m.is_pet() || m.def->guard || m.def->civilian || m.def->practice || m.def->aggro_radius <= 0.0f) return;
    if (horizontal_distance(m.pos, me_->pos) > 70.0f || con_color(me_->level, m.def->level, content_.rules.con) == Con::Grey) return;
    const Spot s{m.pos.x, m.pos.z, m.def->aggro_radius * 1.1f + 2.0f};
    if (std::hypot(goal_.x - s.x, goal_.z - s.z) < s.radius) return;
    danger_.push_back(s);
  });
}

bool Robot::near_danger(const Vec3& a, const Vec3& b) const {
  const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
  return std::any_of(danger_.begin(), danger_.end(), [&](const Spot& s) {
    const float t = l2 > 0.001f ? std::clamp(((s.x - a.x) * dx + (s.z - a.z) * dz) / l2, 0.0f, 1.0f) : 0.0f;
    const float d = std::hypot(a.x + dx * t - s.x, a.z + dz * t - s.z);
    return d < s.radius && d < std::hypot(a.x - s.x, a.z - s.z) - 0.5f;  // (one who stands in it already is let out)
  });
}

void Robot::plan() {
  const NavGrid& nav = zone_->nav();
  const ZoneDef& z = zone_->def();
  const auto gate = [&](float x, float zz) {
    return std::any_of(z.zone_lines.begin(), z.zone_lines.end(), [&](const ZoneLineDef& l) {
      if (l.contains(goal_.x, goal_.z)) return false;
      return l.contains(x, zz) || l.contains(x + 0.7f, zz) || l.contains(x - 0.7f, zz) || l.contains(x, zz + 0.7f) || l.contains(x, zz - 0.7f);
    });
  };
  const auto clear = [&](const Vec3& a, const Vec3& b) {
    if (!nav.line_walkable(a, b) || near_danger(a, b)) return false;
    const float d = horizontal_distance(a, b);
    const int steps = static_cast<int>(std::ceil(d / 0.4f));
    for (int i = 0; i < steps; ++i) {
      const float t = static_cast<float>(i) / static_cast<float>(steps);
      if (gate(a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t)) return false;
    }
    return true;
  };
  if (nav.empty() || clear(me_->pos, goal_)) return path_.push_back(goal_);
  const int w = nav.width(), h = nav.height();
  const float cell = nav.cell();
  const auto col = [&](float x) { return std::clamp(static_cast<int>((x - z.min_x) / cell), 0, w - 1); };
  const auto row = [&](float zz) { return std::clamp(static_cast<int>((zz - z.min_z) / cell), 0, h - 1); };
  const auto middle = [&](std::int32_t i) {
    const int c = i % w, r = i / w;
    return Vec3{z.min_x + (static_cast<float>(c) + 0.5f) * cell, 0.0f, z.min_z + (static_cast<float>(r) + 0.5f) * cell};
  };
  cost_.assign(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 1e18f);
  from_.assign(cost_.size(), -1);
  using Node = std::pair<float, std::int32_t>;
  std::priority_queue<Node, std::vector<Node>, std::greater<>> open_now;
  const std::int32_t start = row(me_->pos.z) * w + col(me_->pos.x), end = row(goal_.z) * w + col(goal_.x);
  const Vec3 to = middle(end);
  const auto left = [&](std::int32_t i) { return horizontal_distance(middle(i), to); };
  std::int32_t best = start;
  float best_left = left(start);
  cost_[static_cast<std::size_t>(start)] = 0.0f;
  open_now.emplace(best_left, start);
  while (!open_now.empty()) {
    const auto [f, at] = open_now.top();
    open_now.pop();
    const float g = cost_[static_cast<std::size_t>(at)], l = left(at);
    if (f > g + l + 0.01f) continue;
    if (l < best_left) best_left = l, best = at;
    if (at == end) break;
    const int cx = at % w, cz = at / w;
    for (int dz = -1; dz <= 1; ++dz)
      for (int dx = -1; dx <= 1; ++dx) {
        const int nx = cx + dx, nz = cz + dz;
        if ((dx == 0 && dz == 0) || nx < 0 || nz < 0 || nx >= w || nz >= h || !nav.walkable_cell(nx, nz)) continue;
        if (dx != 0 && dz != 0 && (!nav.walkable_cell(cx + dx, cz) || !nav.walkable_cell(cx, cz + dz))) continue;
        const std::int32_t n = nz * w + nx;
        const Vec3 p = middle(n);
        if (gate(p.x, p.z)) continue;
        float step = cell * (dx != 0 && dz != 0 ? 1.414f : 1.0f);
        for (const Spot& s : danger_)
          if (std::hypot(p.x - s.x, p.z - s.z) < s.radius) step += 12.0f * cell;
        if (g + step < cost_[static_cast<std::size_t>(n)]) {
          cost_[static_cast<std::size_t>(n)] = g + step;
          from_[static_cast<std::size_t>(n)] = at;
          open_now.emplace(g + step + left(n), n);
        }
      }
  }
  std::vector<Vec3> cells;
  for (std::int32_t i = best; i != start && i >= 0; i = from_[static_cast<std::size_t>(i)]) cells.push_back(middle(i));
  std::reverse(cells.begin(), cells.end());
  if (best == end) cells.push_back(goal_);
  // Straight on for as long as there is nothing in the way.
  Vec3 at = me_->pos;
  for (std::size_t i = 0; i < cells.size();) {
    std::size_t far = i;
    for (std::size_t j = i + 1; j < cells.size() && j < i + 60; ++j)
      if (clear(at, cells[j])) far = j;
    at = cells[far];
    path_.push_back(at);
    i = far + 1;
  }
  if (path_.empty()) path_.push_back(goal_);
}

const ZoneLineDef* Robot::way_to(const std::string& zone, int* steps) {
  const ZoneDef& here = zone_->def();
  std::map<std::string, std::pair<const ZoneLineDef*, int>> seen;
  std::deque<const ZoneDef*> next;
  for (const auto& l : here.zone_lines) {
    const ZoneDef* z = content_.find_zone(l.to);
    if (z && !z->raid && z->kind != "test" && z->id != here.id && seen.try_emplace(z->id, &l, 1).second) next.push_back(z);
  }
  while (!next.empty()) {
    const ZoneDef* at = next.front();
    next.pop_front();
    const auto via = seen.at(at->id);
    for (const auto& l : at->zone_lines) {
      const ZoneDef* z = content_.find_zone(l.to);
      if (z && !z->raid && z->kind != "test" && z->id != here.id && seen.try_emplace(z->id, via.first, via.second + 1).second) next.push_back(z);
    }
  }
  const auto it = seen.find(zone);
  if (it == seen.end()) return nullptr;
  if (steps) *steps = it->second.second;
  return it->second.first;
}

int Robot::zones_off(const std::string& zone) {
  if (zone == zone_id_) return 0;
  int steps = 99;
  way_to(zone, &steps);
  return steps;
}

bool Robot::go_zone(const std::string& zone) {
  if (zone == zone_id_) return true;
  const ZoneLineDef* l = way_to(zone);
  if (!l) {
    note("no way on foot from " + zone_id_ + " to " + zone);
    pause(60);
    return false;
  }
  doing("travels");
  go({l->x, 0.0f, l->z}, 0.5f);
  return false;
}

// ---------------------------------------------------------------- staying alive

void Robot::when_dead() {
  doing("dead");
  halt();
  resting_ = false;
  if (dead_since_ < 0.0) {
    dead_since_ = now();
    let_lie_.erase(zone_id_);  // (there is one here now that is worth the way)
    Death d;
    d.level = me_->level;
    d.zone = zone_id_;
    d.quest = quest_;
    d.at_once = static_cast<int>(last_foes_.size());
    for (const EntityId id : last_foes_)
      if (const MobEntity* m = mob(id); m && m->def->level >= d.by_level) {
        d.by = m->def->id;
        d.by_level = m->def->level;
      }
    say("dies to " + (d.by.empty() ? "something" : d.by + " (level " + std::to_string(d.by_level) + ")") + ", " + std::to_string(d.at_once) + " at them");
    story_.deaths.push_back(d);
    if (!quest_.empty()) ++story_.quests[quest_].deaths;
    else if (!d.by.empty()) {
      Dread& r = dreads_[d.by];
      r = {r.deaths + 1, me_->level};
    }
    if (body_since_ >= 0.0 && ++body_deaths_ >= 3) {  // on the way to one body each go leaves another: later, then
      note("gives up their body for now, after three deaths on the way");
      tried_["bodies"] = now() + 1200.0;
      body_deaths_ = 0;
      body_since_ = -1.0;
    }
    crossings_.clear();  // (the way back to their body is no wavering between errands)
    ++progress_deaths_;
    quarry_ = 0;
    last_foes_.clear();
    return;
  }
  if (now() - dead_since_ > 5.0) {
    send(proto::RespawnRequest{});
    dead_since_ = now();
  }
}

bool Robot::asks_for(const std::string& item) const {
  return std::any_of(me_->quests.active().begin(), me_->quests.active().end(), [&](const ActiveQuest& a) {
    const QuestDef* q = content_.find_quest(a.id);
    return q && std::any_of(q->steps.begin(), q->steps.end(), [&](const QuestStepDef& s) { return s.item == item; });
  });
}

bool Robot::fetch_body() {
  for (const auto& g : guide_.goals) {
    if (g.kind != kGoalCorpse) continue;
    if (now() < tried_["bodies"]) return false;
    // (From another zone the guide knows only that something of theirs lies there, not which.)
    if (const auto lie = let_lie_.find(g.zone); lie != let_lie_.end() && (g.npc_id == 0 || lie->second.contains(g.npc_id))) continue;
    if (body_tries_ > 2) {
      if (now() < tried_["body"]) return false;
      body_tries_ = 0;
      body_since_ = -1.0;
    }
    if (body_since_ < 0.0) body_since_ = now();
    if (now() - body_since_ > 900.0) {  // it lies where they cannot get to, or not alive
      note("could not get to their body");
      body_since_ = -1.0;
      body_tries_ = 3;
      tried_["body"] = now() + 420.0;
      return false;
    }
    doing("fetches their body");
    if (g.zone != zone_id_) {
      go_zone(g.zone);
      return true;
    }
    if (!go({g.x, 0.0f, g.z}, 5.0f)) return true;
    send(proto::LootOpen{g.npc_id});
    send(proto::LootTake{g.npc_id, kLootAll});
    send(proto::LootClose{g.npc_id});
    if (++body_tries_ > 2) {  // no room for it all: what is to spare goes to a shop first
      note("could not take everything from their body");
      tried_["body"] = now() + 420.0;
      tried_["sell"] = 0.0;
      // With what they wear on them again, the rest is not worth another way there.
      const auto body = zone_->corpses().find(g.npc_id);
      const bool asked_for = body != zone_->corpses().end() && std::any_of(body->second.items.begin(), body->second.items.end(), [&](const CorpseItem& i) { return !i.empty() && asks_for(i.stack.item_id); });
      if (!asked_for && !me_->inv.equip[static_cast<std::size_t>(EquipSlot::Primary)].empty() && !me_->inv.equip[static_cast<std::size_t>(EquipSlot::Chest)].empty()) let_lie_[g.zone].insert(g.npc_id);
    }
    pause(2.0);
    return true;
  }
  if (!guided_) return false;  // (just come into this zone: not told yet where it lies)
  body_tries_ = 0;
  body_since_ = -1.0;
  body_deaths_ = 0;
  return false;
}

bool Robot::rest() {
  const float hp = frac(me_->hp, me_->stats.max_hp), mana = frac(me_->mana, me_->stats.max_mana);
  const bool caster = kit_.mana && !kit_.melee;
  bool mates_hurt = false;
  for (const EntityId id : mates())
    if (const MobEntity* m = mob(id); m && m->companion && frac(m->hp, m->stats.max_hp) < 0.6f) mates_hurt = true;
  // With two of three down there is no time to sit, unless it must be.
  const bool in_haste = feat_ == feat::kThreeDown && std::any_of(me_->slain_at.begin(), me_->slain_at.end(), [&](std::uint32_t at) { return at != 0 && zone_->now() - at < 60 * 20; });
  const bool low = in_haste ? hp < 0.4f || (caster && mana < 0.15f) : hp < 0.7f || (kit_.mana && mana < (caster ? 0.5f : 0.25f)) || mates_hurt;
  const bool full = hp >= 0.95f && (!kit_.mana || mana >= (caster ? 0.9f : 0.6f)) && !mates_hurt;
  if (full || (!resting_ && !low)) {
    if (resting_ && me_->sitting) send(proto::SetSitting{false});
    resting_ = false;
    return false;
  }
  resting_ = true;
  doing("rests");
  halt();
  if (!me_->sitting) send(proto::SetSitting{true});
  return true;
}

// ---------------------------------------------------------------- belongings

std::vector<const AbilityDef*> Robot::wanted() {
  std::vector<const AbilityDef*> out;
  const auto add = [&](Use u, std::size_t most) {
    const auto all = kit_.of(u);
    for (std::size_t i = 0; i < all.size() && i < most; ++i) out.push_back(all[i]);
  };
  for (const auto& a : me_->quests.active()) {
    const QuestDef* q = content_.find_quest(a.id);
    if (!q || a.step < 0 || a.step >= static_cast<int>(q->steps.size()) || a.id != quest_) continue;
    const QuestStepDef& s = q->steps[static_cast<std::size_t>(a.step)];
    if (s.act == act::kAbility)
      if (const AbilityDef* w = content_.find_spell(s.what)) out.push_back(w);
    if (s.act != act::kFeat) continue;
    if (s.what == feat::kCaught || s.what == feat::kUntouched) add(Use::Root, 1), add(Use::Snare, 1);
    if (s.what == feat::kSlept || s.what == feat::kAsleepWin || s.what == feat::kTwoAsleep) add(Use::Mez, 1);
    if (s.what == feat::kThreeAsleep) add(Use::AreaMez, 1), add(Use::Mez, 1);
    if (s.what == feat::kWearied) add(Use::Slow, 1);
    if (s.what == feat::kFled) add(Use::Fear, 1);
    if (s.what == feat::kFeigned) add(Use::Feign, 1);
    if (s.what == feat::kWardOther) add(Use::FriendBuff, 1);
    if (s.what == feat::kTwist || s.what == feat::kThreeSongs) add(Use::Song, 3);
    if (s.what == feat::kManyStruck) add(Use::AreaNuke, 1), add(Use::SongDot, 2);
    if (s.what == feat::kTwoIlls || s.what == feat::kThreeIlls) add(Use::Dot, 3);
    if (s.what == feat::kPetWin) {
      add(Use::Pet, 1);
      if (kit_.of(Use::Pet).empty()) add(Use::Charm, 1);
    }
    if (s.what == feat::kMend || s.what == feat::kBrink || s.what == feat::kKeptUp || s.what == feat::kWhole || s.what == feat::kRallied) add(Use::Heal, 1);
    if (s.what == feat::kRallied) add(Use::Tap, 1);
  }
  return out;
}

bool Robot::keep_up() {
  // The right spells in the gems.
  if (now() >= tried_["gems"]) {
    tried_["gems"] = now() + 2.0;
    const auto want = gems_for(content_, *me_, kit_, wanted());
    const auto has = [&](const std::string& id) { return std::any_of(want.begin(), want.end(), [&](const AbilityDef* a) { return a->id == id; }); };
    for (const AbilityDef* a : want) {
      if (std::find(me_->gems.begin(), me_->gems.end(), a->id) != me_->gems.end()) continue;
      const int room = std::min<int>(gem_count(me_->level, content_.rules.spells), static_cast<int>(kMaxGems));
      for (int g = 0; g < room; ++g)
        if (me_->gems[static_cast<std::size_t>(g)].empty() || !has(me_->gems[static_cast<std::size_t>(g)])) {
          send(proto::MemorizeSpell{static_cast<std::uint8_t>(g), a->id});
          break;
        }
    }
  }
  if (me_->mana * 10 < me_->stats.max_mana * 3) return false;
  const auto lasting = [&](const std::vector<ActiveBuff>& buffs, const AbilityDef& a) {
    return std::any_of(buffs.begin(), buffs.end(), [&](const ActiveBuff& b) { return b.stack_group == a.stack_group && b.expires_tick > zone_->now() + 600; });
  };
  const auto lay = [&](const AbilityDef* a, EntityId on, double again) {
    if (gem_of(*a) < 0 || now() < tried_[a->id] || !ready(*a)) return false;
    halt();
    if (me_->sitting) send(proto::SetSitting{false});
    if (!cast(a, on)) return false;
    tried_[a->id] = now() + again;
    doing("casts");
    return true;
  };
  if (const AbilityDef* a = kit_.best(Use::Pet); a && !to_charm_ && !by_themselves() && (me_->pet == 0 || !mob(me_->pet)))
    if (lay(a, id_, 15.0)) return true;
  for (const Use u : {Use::SelfBuff, Use::FriendBuff})
    for (const AbilityDef* a : kit_.of(u))
      if (!lasting(me_->buffs, *a) && lay(a, id_, 240.0)) return true;
  if (const MobEntity* pet = me_->pet != 0 ? mob(me_->pet) : nullptr)
    for (const AbilityDef* a : kit_.of(Use::PetBuff))
      if (!lasting(pet->buffs, *a) && lay(a, pet->id, 240.0)) return true;
  return false;
}

// One of the eight places of the pack itself is kept free, for a bag or whatever else comes.
bool Robot::tidy() {
  if (std::any_of(me_->inv.general.begin(), me_->inv.general.end(), [](const ItemStackState& s) { return s.empty(); })) return false;
  SlotCode to = kNoSlot;
  for (std::size_t g = 0; g < kGeneralSlots && to == kNoSlot; ++g)
    for (int i = 0; i < bag_capacity(me_->inv, general_code(g), content_); ++i)
      if (me_->inv.general_bags[g][static_cast<std::size_t>(i)].empty()) {
        to = bag_code(false, g, static_cast<std::size_t>(i));
        break;
      }
  if (to == kNoSlot || now() < tried_["tidy"]) return false;
  for (std::size_t g = 0; g < kGeneralSlots; ++g)
    if (const ItemDef* it = content_.find_item(me_->inv.general[g].item_id); it && !it->is_bag()) {
      send(proto::MoveItem{general_code(g), to, 0});
      tried_["tidy"] = now() + 2.0;
      return true;
    }
  return false;
}

// The least of eight bags, if there is nothing in it: that place is worth more empty.
SlotCode Robot::spare_bag() const {
  SlotCode least = kNoSlot;
  int slots = 1000;
  for (std::size_t g = 0; g < kGeneralSlots; ++g) {
    const ItemDef* it = content_.find_item(me_->inv.general[g].item_id);
    if (!it || !it->is_bag()) return kNoSlot;
    const auto& in = me_->inv.general_bags[g];
    if (it->bag_slots < slots && std::all_of(in.begin(), in.end(), [](const ItemStackState& s) { return s.empty(); })) {
      slots = it->bag_slots;
      least = general_code(g);
    }
  }
  return least;
}

bool Robot::belongings() {
  std::size_t seen = 17;
  me_->inv.for_each([&](SlotCode s, const ItemStackState& st) { seen = seen * 31 + std::hash<std::string>{}(st.item_id) + s + static_cast<std::size_t>(st.count); });
  seen = seen * 31 + static_cast<std::size_t>(me_->level) + (bare_ ? 7u : 0u);
  if (seen == inv_seen_) return false;
  bool did = false;
  const Wearer w{me_->race_def, me_->class_def, me_->level, me_->skill("dual_wield") > 0};
  me_->inv.for_each([&](SlotCode from, const ItemStackState& st) {
    if (did || slot_container(from) == kContEquip || in_bank(from)) return;
    const ItemDef* it = content_.find_item(st.item_id);
    if (!it || now() < tried_["wear " + it->id]) return;
    if (it->kind == "scroll") {
      const AbilityDef* a = content_.find_spell(it->spell);
      if (!a || a->class_id != me_->class_id || a->level > me_->level || me_->knows_spell(a->id)) return;
      send(proto::ScribeSpell{from});
      say("learns " + a->name);
      kit_at_ = -100.0;
      tried_["wear " + it->id] = now() + 60.0;
      did = true;
      return;
    }
    if (it->kind == "ammo") {  // (what is on the string is shot first)
      if (!me_->inv.equip[static_cast<std::size_t>(EquipSlot::Ammo)].empty() || !shoots() || it->weapon != "archery") return;
      send(proto::MoveItem{from, equip_code(EquipSlot::Ammo), 0});
      tried_["wear " + it->id] = now() + 2.0;
      did = true;
      return;
    }
    if (!it->equippable()) return;
    float gain = 0.0f;
    SlotCode best = kNoSlot;
    for (std::size_t i = 0; i < kEquipSlotCount; ++i) {
      const auto e = static_cast<EquipSlot>(i);
      std::string why;
      if (!it->fits(e) || !can_wear(*it, e, w, why) || (bare_ && e == EquipSlot::Primary)) continue;
      const auto worn = [&](EquipSlot s) { return content_.find_item(me_->inv.equip[static_cast<std::size_t>(s)].item_id); };
      const ItemDef* now_on = worn(e);
      float has = now_on ? worth(*me_, *now_on, e) : -0.5f;
      if (it->two_handed() && worn(EquipSlot::Secondary)) continue;  // (it keeps to one hand and a shield)
      if (e == EquipSlot::Secondary && worn(EquipSlot::Primary) && worn(EquipSlot::Primary)->two_handed()) continue;
      if (e == EquipSlot::Ranged && now_on && (it->weapon == "archery") != (now_on->weapon == "archery")) {
        // A bow and a charm share the slot: an archer keeps to the bow, and to others it is worth little.
        const bool better = (it->weapon == "archery") == archer();
        has += better ? -50.0f : 50.0f;
      }
      const float g = worth(*me_, *it, e) - has;
      if (g > gain + 0.2f) {
        gain = g;
        best = equip_code(e);
      }
    }
    if (best == kNoSlot) return;
    send(proto::MoveItem{from, best, 0});
    tried_["wear " + it->id] = now() + 60.0;
    did = true;
  });
  if (!did) did = tidy();
  if (did) pause(0.6);
  else inv_seen_ = seen;
  return did;
}

// Whether they carry a bow and know a shot for it.
bool Robot::archer() const {
  return std::any_of(kit_.abilities.begin(), kit_.abilities.end(), [](const AbilityDef* a) { return a->requires_weapon == "archery"; });
}

bool Robot::shoots() const {
  const ItemDef* bow = content_.find_item(me_->inv.equip[static_cast<std::size_t>(EquipSlot::Ranged)].item_id);
  return bow && bow->weapon == "archery" && archer();
}

int Robot::arrows() const {
  int n = 0;
  me_->inv.for_each([&](SlotCode s, const ItemStackState& st) {
    if (const ItemDef* it = content_.find_item(st.item_id); it && it->kind == "ammo" && !in_bank(s)) n += st.count;
  });
  return n;
}

int Robot::room() const {
  int empty = 0;
  for (std::size_t g = 0; g < kGeneralSlots; ++g) {
    if (me_->inv.general[g].empty()) ++empty;
    for (int i = 0; i < bag_capacity(me_->inv, general_code(g), content_); ++i)
      if (me_->inv.general_bags[g][static_cast<std::size_t>(i)].empty()) ++empty;
  }
  return empty;
}

bool Robot::loot() {
  const CorpseEntity* best = nullptr;
  float near = 30.0f;
  for (const auto& [id, c] : zone_->corpses()) {
    if (c.player_corpse || looted_.contains(id) || c.empty()) continue;
    if (c.party.size() > 1 ? !c.shared_with(me_->char_id) : c.loot_char_id != me_->char_id) continue;
    if (const float d = horizontal_distance(me_->pos, c.pos); d < near) {
      near = d;
      best = &c;
    }
  }
  if (!best) return false;
  doing("loots");
  if (!go(best->pos, kReach - 2.0f)) {
    if (stuck_ > 3) looted_.insert(best->id);
    return true;
  }
  const EntityId id = best->id;
  looted_.insert(id);
  send(proto::LootOpen{id});
  if (room() > 0) send(proto::LootTake{id, kLootAll});
  send(proto::LootClose{id});
  pause(1.0);
  return true;
}

// Sells what is of no use, buys what is better than what they wear.
bool Robot::sell_off(bool now_that_we_are_here) {
  const int empty = room();
  const bool wants_arrows = shoots() && arrows() < 10 && me_->coin >= 200 && now() >= tried_["arrows"];
  if ((now() < tried_["sell"] && !wants_arrows) || (!now_that_we_are_here && !no_room_ && !wants_arrows && empty > 2 && spare_bag() == kNoSlot)) return false;
  const bool for_arrows = wants_arrows && !now_that_we_are_here && !no_room_;
  const auto sells_arrows = [&](const NpcDef& d) {
    return std::any_of(d.stock.begin(), d.stock.end(), [&](const VendorStock& s) {
      const ItemDef* it = content_.find_item(s.item);
      return it && it->kind == "ammo" && it->weapon == "archery";
    });
  };
  const NpcDef* n = nearest([&](const NpcDef& d) { return d.role == "vendor" && d.walks.empty() && now() >= tried_["shop " + d.id] && (!for_arrows || sells_arrows(d)); });
  if (!n || (now_that_we_are_here && n->zone != zone_id_)) return false;
  doing("trades");
  EntityId npc = 0;
  if (!visit(n, npc)) return true;
  tried_["sell"] = now() + 600.0;
  no_room_ = false;
  looted_.clear();  // (what they had no room for may be had now; those with nothing left are passed over anyway)
  const auto shop = ask<proto::VendorWindow>(proto::VendorOpen{npc});
  if (!shop) {
    tried_["shop " + n->id] = now() + 3600.0;
    return true;
  }
  // What some quest of theirs still asks for is kept.
  const auto kept = [&](const ItemDef& it) {
    if (it.kind == "quest" || it.kind == "bag" || it.kind == "ammo" || it.kind == "mount" || it.kind == "keepsake" || it.value <= 0) return true;
    if (it.kind == "scroll") {
      const AbilityDef* a = content_.find_spell(it.spell);
      return a && a->class_id == me_->class_id && !me_->knows_spell(a->id);
    }
    return asks_for(it.id);
  };
  std::vector<std::pair<SlotCode, int>> out;
  me_->inv.for_each([&](SlotCode s, const ItemStackState& st) {
    const ItemDef* it = content_.find_item(st.item_id);
    if (slot_container(s) == kContEquip || in_bank(s) || !it || kept(*it) || (bare_ && it->kind == "weapon")) return;
    out.emplace_back(s, st.count);
  });
  if (const SlotCode s = spare_bag(); s != kNoSlot) out.emplace_back(s, 1);
  const std::uint64_t before = me_->coin;
  for (const auto& [s, count] : out) send(proto::VendorSell{npc, s, static_cast<std::uint16_t>(count)});
  if (wants_arrows) {  // (the plainest will do)
    tried_["arrows"] = now() + 600.0;
    const proto::VendorEntry* plain = nullptr;
    for (const auto& e : shop->entries)
      if (const ItemDef* it = content_.find_item(e.item_id); it && it->kind == "ammo" && it->weapon == "archery" && e.stock != 0 && std::uint64_t{e.price} * 100 <= me_->coin && (!plain || e.price < plain->price)) plain = &e;
    if (plain) send(proto::VendorBuy{npc, plain->item_id, 100, false}), say("buys arrows");
  }
  // One better thing at a time, with money to spare for lessons.
  const Wearer w{me_->race_def, me_->class_def, me_->level, me_->skill("dual_wield") > 0};
  const proto::VendorEntry* buy = nullptr;
  std::string bought;
  float gain = 1.5f;
  for (const auto& e : shop->entries) {
    const ItemDef* it = content_.find_item(e.item_id);
    if (!it || e.stock == 0 || e.buyback || std::uint64_t{e.price} * 2 > me_->coin || !it->equippable() || it->kind == "ammo" || it->two_handed()) continue;
    for (std::size_t i = 0; i < kEquipSlotCount; ++i) {
      const auto slot = static_cast<EquipSlot>(i);
      std::string why;
      if (!it->fits(slot) || !can_wear(*it, slot, w, why)) continue;
      const ItemDef* on = content_.find_item(me_->inv.equip[i].item_id);
      if (on && on->two_handed()) continue;
      const std::string once = it->id + " " + std::to_string(i) + " at " + std::to_string(me_->level);
      if (bought_.contains(once)) continue;  // (bought, and yet not put on: no use buying another)
      if (const float g = worth(*me_, *it, slot) - (on ? worth(*me_, *on, slot) : 0.0f); g > gain) {
        gain = g;
        buy = &e;
        bought = once;
      }
    }
  }
  if (buy) {
    bought_.insert(bought);
    send(proto::VendorBuy{npc, buy->item_id, 1, false});
    tried_["sell"] = now() + 3.0;  // (and a look at what else there is)
    say("buys " + buy->item_id + " for " + std::to_string(buy->price));
  }
  if (me_->coin > before) say("sells for " + std::to_string(me_->coin - before));
  pause(3.0);
  return true;
}

bool Robot::buy_scroll(const std::string& spell) {
  const NpcDef* n = nearest([&](const NpcDef& d) {
    return d.role == "trainer" && std::find(d.classes.begin(), d.classes.end(), me_->class_id) != d.classes.end() &&
           std::any_of(d.sells.begin(), d.sells.end(), [&](const std::string& id) {
             const ItemDef* it = content_.find_item(id);
             return it && it->spell == spell;
           });
  });
  if (!n) return false;
  EntityId npc = 0;
  doing("learns");
  if (!visit(n, npc)) return true;
  if (spell != last_lesson_) last_lesson_ = spell, lesson_tries_ = 0;
  if (++lesson_tries_ > 3) {  // (refused: no room for it, or it is not theirs to have)
    lesson_tries_ = 0;
    note("cannot buy the scroll of " + spell + ": " + last_refusal_);
    tried_["school"] = now() + 300.0;
    return true;
  }
  for (const auto& id : n->sells)
    if (const ItemDef* it = content_.find_item(id); it && it->spell == spell) send(proto::TrainerBuy{npc, id});
  pause(1.0);
  return true;
}

// The spells of their class they have the level and the money for, the nearest teacher's.
bool Robot::learn_spells() {
  if (schooled_at_ >= me_->level || now() < tried_["school"]) return false;
  const AbilityDef* next = nullptr;
  std::uint64_t price = 0;
  int missing = 0;
  for (const auto& it : content_.items) {
    const AbilityDef* a = it.kind == "scroll" ? content_.find_spell(it.spell) : nullptr;
    if (!a || a->class_id != me_->class_id || a->level > me_->level || me_->knows_spell(a->id)) continue;
    if (std::none_of(content_.npcs.begin(), content_.npcs.end(), [&](const NpcDef& n) { return n.role == "trainer" && std::find(n.sells.begin(), n.sells.end(), it.id) != n.sells.end(); })) continue;
    if (use_of(*a) == Use::Other && a->song == false) continue;
    ++missing;
    if (static_cast<std::uint64_t>(it.value) > me_->coin || (next && a->level <= next->level)) continue;
    next = a;
    price = static_cast<std::uint64_t>(it.value);
  }
  if (missing == 0) {
    schooled_at_ = me_->level;
    return false;
  }
  if (!next) {
    tried_["school"] = now() + 300.0;
    return false;
  }
  // Not for one spell across the world: when they are by, or when there are a few.
  const NpcDef* n = nearest([&](const NpcDef& d) { return d.role == "trainer" && std::find(d.classes.begin(), d.classes.end(), me_->class_id) != d.classes.end(); });
  if (!n) return false;
  const int off = zones_off(n->zone);
  if (off > 0 && missing < 1 + off) return false;
  static_cast<void>(price);
  return buy_scroll(next->id);
}

}  // namespace ef::playthrough
