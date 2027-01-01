// Phase 82: what the robot player does with its days: the quests it takes and how it goes about each kind of step.
#include <algorithm>
#include <cmath>

#include "game/rules.hpp"
#include "robot.hpp"

namespace ef::playthrough {

using namespace ef::game;

namespace {

// QuestMark.kind and QuestGoal.kind
constexpr std::uint8_t kMarkOffer = 1;
constexpr std::uint8_t kGoalPerson = 1;
constexpr std::uint8_t kGoalHunt = 2;
constexpr std::uint8_t kGoalWayOut = 3;

constexpr double kPatience = 1500.0;  // seconds without headway before something else is tried
constexpr int kMostTries = 3;

bool names(const std::vector<std::string>& ids, const std::string& id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); }

bool crafted(const QuestDef& q) {
  return std::any_of(q.steps.begin(), q.steps.end(), [](const QuestStepDef& s) { return s.type == QuestStepType::Craft; });
}

}  // namespace

bool Robot::outgrown(const QuestDef& q) const { return only_.empty() && !q.lesson() && q.level + 10 < me_->level; }

bool Robot::interesting(const QuestDef& q) {
  if (outgrown(q)) return false;
  if (crafted(q) || q.epic || q.repeatable || for_raids(content_, q)) return false;
  if (only_.empty()) return true;
  if (q.id == only_) return true;
  const QuestDef* o = content_.find_quest(only_);
  return o && names(o->prereqs, q.id) && !me_->quests.is_done(q.id);
}

const NpcDef* Robot::nearest(const std::function<bool(const NpcDef&)>& which) {
  const NpcDef* best = nullptr;
  float least = 1e9f;
  for (const auto& n : content_.npcs) {
    if (!which(n)) continue;
    const int off = zones_off(n.zone);
    if (off > 90) continue;
    const float cost = off > 0 ? 1000.0f * static_cast<float>(off) : std::hypot(n.x - me_->pos.x, n.z - me_->pos.z);
    if (cost < least) {
      least = cost;
      best = &n;
    }
  }
  return best;
}

const NpcEntity* Robot::person(EntityId id) {
  const NpcEntity* out = nullptr;
  zone_->for_each_npc([&](const NpcEntity& e) {
    if (e.id == id) out = &e;
  });
  if (const MobEntity* m = out ? nullptr : mob(id); m && m->service.def) out = &m->service;
  return out;
}

bool Robot::visit(const NpcDef* n, EntityId& id) {
  if (!n || !go_zone(n->zone)) return false;
  const NpcEntity* at = nullptr;
  zone_->for_each_npc([&](const NpcEntity& e) {
    if (e.def == n) at = &e;
  });
  Vec3 where{n->x, 0.0f, n->z};
  if (at) {
    where = at->pos;
    id = at->id;
  } else {
    zone_->for_each_mob([&](const MobEntity& m) {
      if (m.service.def == n && m.alive() && !m.away) where = m.pos, id = m.id;
    });
    if (id == 0) {  // gone home for the night
      doing("waits for somebody");
      halt();
      return false;
    }
  }
  if (!go(where, 3.0f)) return false;
  face(where);
  return true;
}

// Says what there is to be said: hands in, hands over, and takes on what suits.
void Robot::talk(EntityId npc, const NpcDef& n) {
  doing("talks");
  pause(2.0);
  if (n.role == "vendor") return send(proto::VendorOpen{npc});
  if (n.role == "banker") return send(proto::BankOpen{npc});
  if (n.role == "binder" || n.role == "teleporter" || n.role == "ferry") return send(proto::TravelOpen{npc});
  if (n.role == "recruiter") return send(proto::RecruiterOpen{npc});
  auto d = ask<proto::NpcDialog>(proto::NpcTalk{npc});
  std::set<std::string> said;
  for (int turn = 0; turn < 12 && d && me() && !me_->transferring; ++turn) {
    if (hears_)
      for (const auto& o : d->options) say("   [" + o.key + "] " + o.label);
    const proto::DialogOption* pick = nullptr;
    for (const auto& o : d->options) {
      const auto colon = o.key.find(':');
      const std::string verb = o.key.substr(0, colon);
      std::string id = colon == std::string::npos ? "" : o.key.substr(colon + 1);
      if (verb == "choose") {  // the best of the rewards
        static_cast<void>(id);
        const auto item_of = [&](const std::string& key) { return content_.find_item(key.substr(key.rfind(':') + 1)); };
        const auto value = [&](const std::string& key) {
          const ItemDef* it = item_of(key);
          float v = 0.0f;
          for (std::size_t i = 0; it && i < kEquipSlotCount; ++i)
            if (it->fits(static_cast<EquipSlot>(i))) v = std::max(v, worth(*me_, *it, static_cast<EquipSlot>(i)));
          return v;
        };
        if (!pick || pick->key.rfind("choose:", 0) != 0 || value(o.key) > value(pick->key)) pick = &o;
        continue;
      }
      if (pick) continue;
      const QuestDef* q = content_.find_quest(id);
      if (verb == "complete" || verb == "accept" || verb == "again") pick = &o;
      else if (verb == "status" && o.label.rfind("[Hand over]", 0) == 0 && !tried_.contains("status " + id + std::to_string(static_cast<int>(now())))) {
        tried_["status " + id + std::to_string(static_cast<int>(now()))] = now();
        pick = &o;
      } else if (verb == "offer" && q && interesting(*q) && me_->quests.active().size() < 14 &&
                 me_->quests.can_accept(*q, me_->level, me_->class_id) == QuestRefusal::None && now() >= tried_["take " + id]) {
        tried_["take " + id] = now() + 120.0;
        pick = &o;
      }
    }
    if (!pick) break;
    const std::string key = pick->key;
    if (!said.insert(key).second) {  // (said once, and nothing came of it)
      last_refusal_ = d->text;
      if (d->text.find("room in your pack") != std::string::npos || d->text.find("eight places") != std::string::npos) no_room_ = true, tried_["sell"] = 0.0;
      break;
    }
    const std::size_t had = me_->quests.done().size();
    d = ask<proto::NpcDialog>(proto::NpcChoose{npc, key});
    if (!me()) return;
    if (me_->quests.done().size() > had) {
      const std::string& id = me_->quests.done().back();
      QuestStory& s = story_.quests[id];
      s.done = now();
      s.level_done = me_->level;
      s.stuck.clear();
      s.company = s.company || !me_->companions.empty();
      say("hands in " + id);
      if (id == quest_) quest_.clear(), feat_.clear(), to_use_ = nullptr;
      d = ask<proto::NpcDialog>(proto::NpcTalk{npc});
    }
    if (key.rfind("accept:", 0) == 0) {
      const std::string id = key.substr(7);
      if (me_->quests.find(id)) {
        QuestStory& s = story_.quests[id];
        s.taken = now();
        s.level_taken = me_->level;
        say("takes " + id);
      } else {
        const std::string why = d ? d->text.substr(0, 80) : last_refusal_;
        if (why.find("no room") != std::string::npos) no_room_ = true, tried_["sell"] = 0.0;
        else note("could not take " + id + ": " + why);
      }
      d = ask<proto::NpcDialog>(proto::NpcTalk{npc});
    }
  }
}

void Robot::choose() {
  for (const auto& a : me_->quests.active()) {  // (those begun for them unasked)
    const auto [it, fresh] = story_.quests.try_emplace(a.id);
    if (fresh) it->second.taken = now(), it->second.level_taken = me_->level;
  }
  if (delve_ && delve_->phase != 0 && delve()) return;
  if (loot()) return;
  if (fetch_body()) return;
  if (belongings()) return;
  if (keep_up()) return;
  if (rest()) return;
  if (sell_off(false)) return;
  if (learn_spells()) return;
  if (!only_.empty() && !me_->quests.find(only_) && !me_->quests.is_done(only_)) {  // straight to whoever has it
    const QuestDef* q = content_.find_quest(only_);
    const NpcDef* n = nearest([&](const NpcDef& d) { return q->given_by(d.id); });
    EntityId id = 0;
    doing("goes for a quest");
    if (now() >= tried_["ask"] && visit(n, id)) {
      talk(id, *n);
      if (me() && !me_->quests.find(only_)) tried_["ask"] = now() + 30.0, note(n->name + " does not offer it: " + last_refusal_);
    }
    return;
  }
  if (take_offers()) return;
  if (do_quests()) return;
  quest_.clear();
  feat_.clear();
  to_use_ = nullptr;
  if (go_next()) return;
  if (sell_off(true)) return;
  story_.idle[me_->level] += 0.2;
  if (!only_.empty()) {
    doing("has nothing to do");
    halt();
    return;
  }
  doing("grinds");
  grind();
}

// Whoever in this zone is marked as having something for them.
bool Robot::take_offers() {
  if (me_->quests.active().size() >= 14) return false;
  const NpcDef* best = nullptr;
  float near = 1e9f;
  for (const auto& m : guide_.marks) {
    if (m.kind != kMarkOffer) continue;
    const NpcEntity* n = person(m.npc_id);
    if (!n) continue;
    const auto it = nothing_there_.find(n->def->id);
    if (it != nothing_there_.end() && it->second >= me_->level) continue;
    if (!only_.empty() && std::none_of(content_.quests.begin(), content_.quests.end(), [&](const QuestDef& q) { return q.given_by(n->def->id) && interesting(q); })) continue;
    if (const float d = horizontal_distance(n->pos, me_->pos); d < near) {
      near = d;
      best = n->def;
    }
  }
  if (!best) return false;
  doing("goes for a quest");
  EntityId id = 0;
  if (!visit(best, id)) {
    if (stuck_ > 10) nothing_there_[best->id] = me_->level;
    return true;
  }
  const std::size_t had = me_->quests.active().size() + me_->quests.done().size();
  talk(id, *best);
  if (me() && me_->quests.active().size() + me_->quests.done().size() == had) nothing_there_[best->id] = me_->level;
  return true;
}

bool Robot::go_next() {
  if (guide_.next.empty()) return false;
  const proto::QuestNext next = guide_.next.front();
  const QuestDef* q = content_.find_quest(next.quest_id);
  if (!q || !interesting(*q) || now() < tried_["next " + next.quest_id]) return false;
  doing("goes for a quest");
  if (next.zone != zone_id_) {
    go_zone(next.zone);
    return true;
  }
  const NpcEntity* n = person(next.npc_id);
  if (!n) return false;
  EntityId id = 0;
  if (!visit(n->def, id)) return true;
  talk(id, *n->def);
  if (me() && !me_->quests.find(q->id)) {
    note("the guide led to " + q->id + ", and it was not to be had");
    tried_["next " + next.quest_id] = now() + 1800.0;
  }
  return true;
}

// ---------------------------------------------------------------- the quests on hand

bool Robot::wants_company(const QuestDef& q, const QuestStepDef* s) {
  if (q.group > 1) return true;
  if (!s) return false;
  // Into a dungeon nobody sensible goes alone, unless it has long been beneath them.
  if (me_->level >= 8 && !s->quarry().empty() && q.level + 5 >= me_->level) {
    const ZoneDef* z = content_.find_zone(q.zone);
    const auto lives = [&](const ZoneDef& at) { return std::any_of(at.spawns.begin(), at.spawns.end(), [&](const MobSpawn& m) { return names(s->quarry(), m.mob) || (!m.rare.empty() && names(s->quarry(), m.rare)); }); };
    if (!z || !lives(*z)) {
      z = nullptr;
      for (const auto& at : content_.zones)
        if (at.kind != "test" && lives(at) && (!z || at.kind == "outdoor")) z = &at;
    }
    if (z && z->kind == "dungeon") return true;
  }
  if (s->act == act::kDelve) return true;
  if (s->act != act::kFeat) return false;
  for (const auto f : {feat::kGuard, feat::kShed, feat::kFront, feat::kBehind, feat::kKeptUp, feat::kWhole, feat::kBrink, feat::kOneDown, feat::kTogether, feat::kMend, feat::kBested})
    if (s->what == f) return true;
  return false;
}

void Robot::set_aside(const QuestDef& q, const std::string& why) {
  QuestStory& s = story_.quests[q.id];
  ++s.set_aside;
  const int tries = ++tries_[q.id];
  const ActiveQuest* a = me_->quests.find(q.id);
  const std::string step = a && a->step < static_cast<int>(q.steps.size()) ? q.steps[static_cast<std::size_t>(a->step)].text : "handing it in";
  say("sets " + q.id + " aside at \"" + step + "\": " + why);
  if (tries >= kMostTries) {
    s.stuck = "step " + std::to_string(a ? a->step + 1 : 0) + " (" + step + "): " + why;
    aside_until_[q.id] = 1e12;
    aside_level_[q.id] = tries >= kMostTries + 1 ? 99 : me_->level + 3;  // one more go when they have grown
  } else {
    aside_until_[q.id] = now() + (only_.empty() ? 1800.0 : 60.0);
    aside_level_[q.id] = me_->level + 1;
  }
  if (quest_ == q.id) quest_.clear(), feat_.clear(), to_use_ = nullptr;
  progress_.clear();
  headway_.erase(q.id);
}

std::string Robot::where_in_quest() {
  const ActiveQuest* a = me_->quests.find(quest_);
  return a ? a->id + "/" + std::to_string(a->step) + "/" + std::to_string(a->count) : "";
}

// (Also in the midst of a fight: a step may be done, and the next ask for something else of the same creatures.)
void Robot::mind_step() {
  const QuestDef* q = quest_.empty() ? nullptr : content_.find_quest(quest_);
  const ActiveQuest* a = q ? me_->quests.find(quest_) : nullptr;
  const QuestStepDef* s = a && a->step >= 0 && a->step < static_cast<int>(q->steps.size()) ? &q->steps[static_cast<std::size_t>(a->step)] : nullptr;
  feat_ = s && s->act == act::kFeat ? s->what : "";
  if (!s || s->act != act::kAbility) to_use_ = nullptr;
  const AbilityDef* asked = s && s->act == act::kAbility && !s->what.empty() ? content_.find_spell(s->what) : nullptr;
  to_charm_ = asked && asked->has(EffectType::Charm);
}

bool Robot::do_quests() {
  const QuestDef* best = nullptr;
  int best_step = 0;
  float least = 1e9f;
  for (const auto& a : me_->quests.active()) {
    const QuestDef* q = content_.find_quest(a.id);
    if (!q || crafted(*q) || for_raids(content_, *q) || (outgrown(*q) && !me_->quests.ready(*q))) continue;
    if (const auto it = aside_until_.find(a.id); it != aside_until_.end() && now() < it->second && me_->level < aside_level_[a.id]) continue;
    float cost = 0.0f;
    if (q->level > me_->level + 1) {
      if (only_.empty()) continue;
      cost += 500.0f;
    }
    float near = 5000.0f;
    for (const auto& g : guide_.goals)
      if (g.quest_id == a.id) {
        const float d = g.kind == kGoalWayOut ? 1200.0f * static_cast<float>(std::min(9, zones_off(g.zone))) : std::hypot(g.x - me_->pos.x, g.z - me_->pos.z);
        near = std::min(near, d);
      }
    cost += near + 150.0f * static_cast<float>(std::max(0, q->level - me_->level));
    if (q->group > 1) cost += 800.0f;
    if (q->first_steps) cost -= 5000.0f;
    if (a.id == quest_) cost -= 2600.0f;  // (more than a border's worth either way: or two errands pull them to and fro)
    if (cost < least) {
      least = cost;
      best = q;
      best_step = a.step;
    }
  }
  if (!best) return false;
  if (quest_ != best->id) {
    quest_ = best->id;
    spot_since_ = -1.0;
    progress_.clear();
    tried_["gems"] = 0.0;
  }
  const QuestStepDef* s = best_step < static_cast<int>(best->steps.size()) ? &best->steps[static_cast<std::size_t>(best_step)] : nullptr;
  const std::string at = best->id + "/" + std::to_string(best_step) + "/" + std::to_string(me_->quests.find(best->id)->count) + "/" + (s && !s->item.empty() ? std::to_string(zone_->carried(*me_, s->item)) : "");
  if (at != progress_) {
    progress_ = at;
    progress_at_ = now();
    progress_deaths_ = 0;
  }
  Headway& h = headway_[best->id];
  const double busy = story_.quests[best->id].busy;
  if (h.at != at) h = {at, busy};
  if (busy - h.busy > kPatience) return set_aside(*best, "no headway in " + std::to_string(static_cast<int>(kPatience / 60.0)) + " minutes"), true;
  if (crossings_.size() >= 8 && now() - crossings_.front() < 240.0) {
    crossings_.clear();
    note("goes to and fro at " + zone_id_ + " (" + best->id + ")");
    return set_aside(*best, "goes to and fro"), true;
  }
  if (progress_deaths_ >= 3) return set_aside(*best, "died three times at it"), true;
  mind_step();
  if (bare_ && feat_ != feat::kBareWin) bare_ = false, inv_seen_ = 0;
  return pursue(*best, best_step);
}

std::vector<Robot::Spot> Robot::spots_of(const QuestDef& q) {
  std::vector<Spot> out;
  for (const auto& g : guide_.goals)
    if (g.quest_id == q.id && g.kind == kGoalHunt) out.push_back({g.x, g.z, g.radius});
  return out;
}

// The guide shows nothing for the quest: for a moment that is how it is after a step or a gate. True if it stays so.
bool Robot::dark(const std::string& what, const QuestDef& q) {
  if (dark_since_ < 0.0 || now() - dark_seen_ > 2.0) dark_since_ = now();
  dark_seen_ = now();
  if (now() - dark_since_ < 20.0) return false;
  dark_since_ = -1.0;
  return set_aside(q, "the guide shows " + what), true;
}

bool Robot::pursue(const QuestDef& q, int step) {
  const QuestStepDef* s = step < static_cast<int>(q.steps.size()) ? &q.steps[static_cast<std::size_t>(step)] : nullptr;
  // What has failed twice alone is tried with somebody at their side.
  const bool helped = tries_[q.id] > 0 && !(s && (s->what == feat::kStandFast || s->what == feat::kRallied)) && me_->level >= content_.companions.rules.min_level;
  if (s && (wants_company(q, s) || (helped && s->type != QuestStepType::Talk)) && s->act != act::kHire && s->act != act::kLearn) {
    const bool tank_only = s->what == feat::kBrink || s->what == feat::kKeptUp || s->what == feat::kWhole || s->what == feat::kMend || s->what == feat::kBehind || s->what == feat::kShed || s->what == feat::kGuard || s->what == feat::kUntouched;
    const int many = q.group > 1 && zone_->def().kind != "outdoor" ? 3 : q.group > 1 ? 3 : s->act == act::kDelve ? 2 : tank_only ? 1 : 2;
    if (!company(many, !tank_only)) return true;
    story_.quests[q.id].company = true;
  }
  // To whom?
  const proto::QuestGoal* who = nullptr;
  const proto::QuestGoal* way = nullptr;
  for (const auto& g : guide_.goals) {
    if (g.quest_id != q.id) continue;
    if (g.kind == kGoalPerson) who = &g;
    if (g.kind == kGoalWayOut) way = &g;
  }
  if (who || way) dark_since_ = -1.0;
  if (s && s->type == QuestStepType::Act) return do_act(q, *s);
  if (who) {
    doing("walks to somebody");
    const NpcEntity* n = person(who->npc_id);
    if (!n) return doing("waits for somebody"), true;
    EntityId id = 0;
    if (!visit(n->def, id)) return true;
    talk(id, *n->def);
    if (!me()) return true;
    const ActiveQuest* a = me_->quests.find(q.id);
    if (a && a->step == step) {
      if (++tries_["talk " + q.id] > 6) {
        tries_["talk " + q.id] = 0;
        set_aside(q, n->def->name + " does not take it: " + last_refusal_);
      }
    }
    return true;
  }
  if (way) {
    go_zone(way->zone);
    return true;
  }
  if (!s) {  // the guide has not caught up yet
    if (dark("nobody to hand it to", q)) return true;
    doing("looks about");
    return true;
  }
  if (s->type == QuestStepType::Kill || s->type == QuestStepType::Collect) {
    const std::vector<std::string>& prey = s->quarry();
    if (prey.empty()) return set_aside(q, "nobody is known to have " + s->item), true;
    const auto spots = spots_of(q);
    if (spot_for_ != q.id + std::to_string(step) + zone_id_) {
      spot_for_ = q.id + std::to_string(step) + zone_id_;
      spot_since_ = -1.0;
      spot_ = 0;
      for (std::size_t i = 1; i < spots.size(); ++i)
        if (std::hypot(spots[i].x - me_->pos.x, spots[i].z - me_->pos.z) < std::hypot(spots[spot_].x - me_->pos.x, spots[spot_].z - me_->pos.z)) spot_ = i;
    }
    // One that is not always about: whoever holds its place has to go first (as the quest's hint says).
    const auto in_its_place = [&](const MobEntity& m) {
      for (const auto& at : zone_->def().spawns)
        if (!at.rare.empty() && names(prey, at.rare) && at.mob == m.def->id && std::hypot(at.x - m.home.x, at.z - m.home.z) <= at.radius + 2.0f) return true;
      return false;
    };
    if (hunt([&](const MobEntity& m) { return names(prey, m.def->id) || in_its_place(m); }, spots, true)) return dark_since_ = -1.0, true;
    if (!dark("nowhere to go", q)) doing("looks about");
    return true;
  }
  // Something to be carried to somebody, and it is not in their pack (nor on a body the guide would show)?
  if (!dark("nobody to take it to", q)) doing("looks about");
  return true;
}

// ---------------------------------------------------------------- steps that are something to do

bool Robot::use(const AbilityDef& a) {
  if (!content_.find_spell(a.id) && a.level > me_->level) return false;
  if (a.spell || content_.find_spell(a.id)) {
    if (!me_->knows_spell(a.id)) return buy_scroll(a.id);
    if (gem_of(a) < 0) return true;  // (keep_up sees to it)
  }
  to_use_ = &a;
  doing("tries an ability");
  if ((a.has(EffectType::SummonPet) || a.has(EffectType::Charm)) && me_->pet != 0) {  // one at a time: the one they have is sent away
    if (now() >= tried_["dismiss"]) {
      send(proto::PetCommand{static_cast<std::uint8_t>(PetOrder::Dismiss), 0});
      tried_["dismiss"] = now() + 3.0;
    }
    return true;
  }
  if (a.target == TargetType::Self || a.target == TargetType::Friendly || a.target == TargetType::Group || (a.target == TargetType::Area && a.range <= 0.0f)) {
    halt();
    if (me_->sitting) send(proto::SetSitting{false});
    press(&a, id_);
    return true;
  }
  if (a.target == TargetType::Pet) return press(&a, me_->pet), true;
  // On a creature: a straw dummy if there is one about, else what is worth fighting.
  const bool alive = a.has(EffectType::Charm) || a.has(EffectType::Mez) || !a.requires_body.empty();
  if (!alive) {
    const MobEntity* dummy = nullptr;
    zone_->for_each_mob([&](const MobEntity& m) {
      if (m.def->practice && m.alive() && (!dummy || horizontal_distance(m.pos, me_->pos) < horizontal_distance(dummy->pos, me_->pos))) dummy = &m;
    });
    if (dummy) {
      quarry_ = dummy->id;
      quarry_since_ = now();
      quarry_for_ = where_in_quest();
      return true;
    }
  }
  if (!a.requires_body.empty()) {
    std::vector<Spot> spots;
    const ZoneDef* to = nullptr;
    int off = 99;
    const auto of = [&](const MobSpawn& m) {
      const MobDef* d = content_.find_mob(m.mob);
      return d && d->body == a.requires_body && d->level <= me_->level + 1 && d->level >= me_->level - 12 && !d->boss;
    };
    for (const auto& z : content_.zones)
      if (z.kind == "outdoor" && zones_off(z.id) < off && std::any_of(z.spawns.begin(), z.spawns.end(), of)) to = &z, off = zones_off(z.id);
    if (!to) return false;
    if (!go_zone(to->id)) return true;
    for (const auto& m : to->spawns)
      if (of(m)) spots.push_back({m.x, m.z, std::max(6.0f, m.radius)});
    return hunt([&](const MobEntity& m) { return m.def->body == a.requires_body; }, spots, false);
  }
  return grind();
}

bool Robot::do_act(const QuestDef& q, const QuestStepDef& s) {
  if (s.act == act::kSit) {
    doing("sits");
    halt();
    if (!me_->sitting) send(proto::SetSitting{true});
    return true;
  }
  if (s.act == act::kAbility) {
    if (!s.what.empty()) {
      const AbilityDef* a = content_.find_ability(s.what);
      if (!a) a = content_.find_spell(s.what);
      if (!a || !use(*a)) set_aside(q, "cannot use " + s.what);
      return true;
    }
    // Any of theirs.
    for (const AbilityDef* a : kit_.abilities)
      if (a->target == TargetType::Enemy && a->requires_weapon.empty() && a->position.empty()) return use(*a), true;
    for (const AbilityDef* a : kit_.spells)
      if (gem_of(*a) >= 0) return use(*a), true;
    for (const AbilityDef* a : kit_.abilities)
      if (a->target != TargetType::Enemy) return use(*a), true;
    return set_aside(q, "has nothing to use"), true;
  }
  if (s.act == act::kWear) {
    doing("dresses");
    inv_seen_ = 0;
    if (now() - progress_at_ > 60.0) set_aside(q, "has nothing to wear there");
    return true;
  }
  if (s.act == act::kVisit) {
    go_zone(s.what);
    return true;
  }
  if (s.act == act::kHire) {
    if (!company(static_cast<int>(me_->companions.size()) + 1, true)) return true;
    return true;
  }
  if (s.act == act::kLearn) {
    if (me_->knows_spell(s.what)) return true;
    for (const auto& it : content_.items)
      if (it.kind == "scroll" && it.spell == s.what) {
        if (zone_->carried(*me_, it.id) > 0) return inv_seen_ = 0, true;
        if (static_cast<std::uint64_t>(it.value) > me_->coin) {
          if (now() >= tried_["poor " + it.id]) {
            tried_["poor " + it.id] = 1e12;
            note("cannot pay for " + it.id + " at level " + std::to_string(me_->level) + " (" + std::to_string(it.value) + " copper, has " + std::to_string(me_->coin) + ")");
          }
          aside_until_[q.id] = now() + 600.0;
          aside_level_[q.id] = me_->level + 1;
          return true;
        }
      }
    if (!buy_scroll(s.what)) set_aside(q, "nobody sells " + s.what);
    return true;
  }
  if (s.act == act::kDelve) {
    const NpcDef* n = nearest([&](const NpcDef& d) { return d.role == "delver"; });
    EntityId id = 0;
    doing("walks to somebody");
    if (!visit(n, id)) return true;
    const auto offers = ask<proto::DelveOffers>(proto::DelveOpen{id, 1});
    if (offers && !offers->ways.empty()) {
      std::uint8_t way = 0;  // the plainest: a hunt
      for (std::size_t i = 0; i < offers->ways.size(); ++i)
        if (offers->ways[i].goal == 0) way = static_cast<std::uint8_t>(i);
      send(proto::DelveBegin{id, 1, way});
      say("goes down a delve: " + offers->ways[way].name);
    } else {
      note("the delve-warden offers no way down: " + last_refusal_);
    }
    pause(3.0);
    return true;
  }
  if (s.act == act::kConsider || s.act == act::kLoot) {
    if (s.act == act::kLoot) {
      looted_.clear();  // (nothing to be had from it, but it is to be opened all the same)
      const CorpseEntity* c = nullptr;
      for (const auto& [id, at] : zone_->corpses())
        if (!at.player_corpse && at.loot_char_id == me_->char_id) c = &at;
      if (c) {
        if (go(c->pos, 5.0f)) send(proto::LootOpen{c->id}), pause(1.0);
        return true;
      }
    }
    for (const auto& g : guide_.goals)
      if (g.quest_id == q.id && g.kind == kGoalWayOut) return go_zone(g.zone), true;
    if (s.act == act::kConsider) {
      const MobEntity* near = nullptr;
      zone_->for_each_mob([&](const MobEntity& m) {
        if (fit(m, true) && (!near || horizontal_distance(m.pos, me_->pos) < horizontal_distance(near->pos, me_->pos))) near = &m;
      });
      if (near && horizontal_distance(near->pos, me_->pos) < 40.0f) {
        aim(near->id);
        send(proto::Consider{});
        pause(1.0);
        return true;
      }
    }
    std::vector<std::string> prey;
    for (const auto& later : q.steps)
      if (later.type == QuestStepType::Kill) prey = later.mobs;
    return hunt([&](const MobEntity& m) { return prey.empty() || names(prey, m.def->id); }, spots_of(q), true), true;
  }
  if (s.act == act::kFeat) return do_feat(q, s);
  return set_aside(q, "a deed it does not know: " + s.act), true;
}

bool Robot::do_feat(const QuestDef& q, const QuestStepDef& s) {
  if (s.what == feat::kWardOther) {
    doing("tries a feat");
    const AbilityDef* a = kit_.best(Use::FriendBuff);
    auto with = mates();
    if (with.empty()) {
      if (kit_.best(Use::Pet)) return keep_up(), true;
      return company(1, false), true;
    }
    if (!a) a = kit_.best(Use::PetBuff);
    if (!a) return set_aside(q, "knows no blessing for others"), true;
    // A servant's own blessing lasts: another of them, or in time the same again.
    if (gem_of(*a) >= 0 && ready(*a)) cast(a, with.back());
    return true;
  }
  if (s.what == feat::kTwist || s.what == feat::kThreeSongs) {
    doing("tries a feat");
    std::vector<const AbilityDef*> songs;
    for (const AbilityDef* a : kit_.of(Use::Song))
      if (gem_of(*a) >= 0) songs.push_back(a);
    if (songs.size() < (s.what == feat::kTwist ? 2u : 3u)) {
      if (now() - progress_at_ > 120.0) set_aside(q, "knows only " + std::to_string(songs.size()) + " songs that help");
      return true;
    }
    if (now() < song_at_ || !ready(*songs[song_ % songs.size()])) return true;
    const AbilityDef* a = songs[song_++ % songs.size()];
    send(proto::CastSpell{static_cast<std::uint8_t>(gem_of(*a)), id_});
    song_at_ = now() + 0.6 * static_cast<double>(content_.rules.songs.pulse_seconds);
    return true;
  }
  if (s.what == feat::kUnseen) {
    doing("tries a feat");
    const AbilityDef* hide = kit_.ability_with(EffectType::Hide);
    const AbilityDef* sneak = kit_.ability_with(EffectType::Sneak);
    if (!hide || !sneak) return set_aside(q, "cannot hide"), true;
    const MobEntity* near = nullptr;
    zone_->for_each_mob([&](const MobEntity& m) {
      if (fit(m, false) && m.def->aggro_radius > 0.0f && m.threat.empty() && (!near || horizontal_distance(m.pos, me_->pos) < horizontal_distance(near->pos, me_->pos))) near = &m;
    });
    if (!near) return grind();
    quarry_ = 0;
    if (!me_->hidden || !me_->sneaking) {
      halt();
      if (!me_->sneaking) press(sneak, id_);
      else press(hide, id_);
      return true;
    }
    go(near->pos, 6.0f);
    return true;
  }
  if (s.what == feat::kBareWin && !bare_) {
    bare_ = true;
    if (!me_->inv.equip[static_cast<std::size_t>(EquipSlot::Primary)].empty())
      for (std::size_t g = 0; g < kGeneralSlots; ++g)
        if (me_->inv.general[g].empty()) {
          send(proto::MoveItem{equip_code(EquipSlot::Primary), general_code(g), 0});
          break;
        }
  }
  if (s.what == feat::kPetWin && !kit_.best(Use::Pet)) {  // a borrowed one
    const AbilityDef* charm = kit_.best(Use::Charm);
    if (!charm) return set_aside(q, "has no servant"), true;
    if (me_->pet == 0 && gem_of(*charm) >= 0) {
      const MobEntity* near = nullptr;
      zone_->for_each_mob([&](const MobEntity& m) {
        if (fit(m, false) && !m.def->charm_immune && m.def->level < me_->level && m.def->body != "undead" && m.def->body != "construct" && (!near || horizontal_distance(m.pos, me_->pos) < horizontal_distance(near->pos, me_->pos))) near = &m;
      });
      if (near) return aim(near->id), cast(charm, near->id), true;
    }
  }
  if (s.what == feat::kBested) {  // the nearest land where something is better than they are, by a little
    const auto better = [&](const MobSpawn& g) {
      const MobDef* d = content_.find_mob(g.mob);
      return d && !d->civilian && !d->guard && !d->practice && !d->boss && !d->named && d->level >= better_than_me() && d->level <= me_->level + 3;
    };
    const ZoneDef* to = nullptr;
    int least = 90;
    for (const auto& z : content_.zones) {
      if (z.kind != "outdoor" || std::none_of(z.spawns.begin(), z.spawns.end(), better)) continue;
      if (const int off = zones_off(z.id); !to || off < least) least = off, to = &z;
    }
    if (!to) return set_aside(q, "nobody is better than they are"), true;
    if (!go_zone(to->id)) return true;
    std::vector<Spot> spots;
    for (const auto& g : to->spawns)
      if (better(g)) spots.push_back({g.x, g.z, std::max(6.0f, g.radius)});
    return hunt([](const MobEntity&) { return true; }, spots, false), true;
  }
  if (s.what == feat::kManyStruck || s.what == feat::kThreeAsleep) {  // where three stand close together, if they do anywhere near
    const auto close = [&](const MobSpawn& g) {
      const MobDef* d = content_.find_mob(g.mob);
      return d && !d->civilian && !d->guard && !d->practice && !d->boss && g.count >= 3 && g.radius <= 8.0f && d->level <= me_->level + 1 && d->level >= me_->level - 4 && !dreads(d->id);
    };
    const ZoneDef* to = nullptr;
    int least = 90;
    for (const auto& z : content_.zones) {
      if (z.kind != "outdoor" || std::none_of(z.spawns.begin(), z.spawns.end(), close)) continue;
      if (const int off = zones_off(z.id); off < least) least = off, to = &z;
    }
    if (to) {
      if (!go_zone(to->id)) return true;
      std::vector<Spot> spots;
      for (const auto& g : to->spawns)
        if (close(g) && spots.empty()) spots.push_back({g.x, g.z, 30.0f});
      // They come back one at a time: those who take each as it comes never see three.
      const float off = std::hypot(me_->pos.x - spots[0].x, me_->pos.z - spots[0].z);
      int there = 0;
      zone_->for_each_mob([&](const MobEntity& m) { there += m.alive() && !m.away && !m.is_pet() && !m.def->guard && !m.def->civilian && !m.def->practice && std::hypot(m.pos.x - spots[0].x, m.pos.z - spots[0].z) < 30.0f; });
      if (off < 75.0f && there < 3) {
        doing("waits for them to gather");
        if (off < 50.0f) {
          const float l = std::max(0.1f, off);
          go({spots[0].x + (me_->pos.x - spots[0].x) / l * 62.0f, 0.0f, spots[0].z + (me_->pos.z - spots[0].z) / l * 62.0f}, 4.0f);
        } else {
          halt();
        }
        return true;
      }
      return hunt([&](const MobEntity& m) { return std::any_of(spots.begin(), spots.end(), [&](const Spot& at) { return std::hypot(m.pos.x - at.x, m.pos.z - at.z) < 30.0f; }); }, spots, false, 3), true;
    }
  }
  // The rest is brought off in fights with whatever suits them.
  const int together = s.what == feat::kHoldThree || s.what == feat::kManyStruck || s.what == feat::kThreeAsleep || s.what == feat::kThreeDown ? 3 : s.what == feat::kHoldTwo || s.what == feat::kAsleepWin || s.what == feat::kTwoAsleep || s.what == feat::kOneDown || s.what == feat::kTwoAtOnce ? 2 : 1;
  const ZoneDef& z = zone_->def();
  if (z.kind == "outdoor" && me_->level >= z.level_min - 1 && me_->level <= z.level_max + 1) {
    std::vector<Spot> spots;
    for (const auto& g : z.spawns)
      if (const MobDef* d = content_.find_mob(g.mob); d && !d->civilian && !d->guard && !d->practice && !d->boss && d->level <= me_->level - (s.what == feat::kStandFast ? 3 : by_themselves() ? 1 : 0) && d->level >= me_->level - (by_themselves() ? 7 : 4) &&
          con_color(me_->level, d->level, content_.rules.con) != Con::Grey && g.count >= together)
        spots.push_back({g.x, g.z, std::max(6.0f, g.radius)});
    if (!spots.empty()) return hunt([](const MobEntity&) { return true; }, spots, false, together), true;
  }
  return grind();
}

// ---------------------------------------------------------------- company, and delves

// True once so many of them are at their side.
bool Robot::company(int how_many, bool healer) {
  const CompanionContent& cc = content_.companions;
  how_many = std::min(how_many, cc.rules.max_hired);
  if (static_cast<int>(me_->companions.size()) >= how_many) return true;
  if (me_->level < cc.rules.min_level) {
    if (const QuestDef* q = content_.find_quest(quest_)) set_aside(*q, "too young to hire anybody");
    return false;
  }
  if (!zone_->def().is_dungeon() || me_->companions.empty()) {
    const std::uint64_t fee = companion_fee(cc.rules, me_->level);
    if (me_->coin < fee) {
      if (!me_->companions.empty()) return true;  // (those there are will have to do)
      if (now() >= tried_["poor company"]) {
        tried_["poor company"] = now() + 3600.0;
        note("cannot pay for company at level " + std::to_string(me_->level) + " (" + std::to_string(fee) + " copper, has " + std::to_string(me_->coin) + ")");
      }
      aside_until_[quest_] = now() + 900.0;
      aside_level_[quest_] = me_->level + 1;
      quest_.clear();
      return false;
    }
    const NpcDef* n = nearest([](const NpcDef& d) { return d.role == "recruiter"; });
    EntityId npc = 0;
    doing("hires");
    if (!visit(n, npc)) return false;
    const auto offers = ask<proto::CompanionOffers>(proto::RecruiterOpen{npc});
    pause(2.0);
    if (!offers) return note("the recruiter says nothing: " + last_refusal_), false;
    const auto has = [&](CompanionRole r) { return std::any_of(me_->companions.begin(), me_->companions.end(), [&](const HiredCompanion& h) { return h.kind->role == r; }); };
    const bool tank = me_->class_def->archetype == "tank", heals = me_->class_def->archetype == "healer";
    std::vector<CompanionRole> order;
    if (!tank || !healer) order.push_back(CompanionRole::Tank);
    if (!heals && healer) order.push_back(CompanionRole::Healer);
    order.push_back(CompanionRole::Caster);
    order.push_back(CompanionRole::Archer);
    order.push_back(CompanionRole::Tank);
    order.push_back(CompanionRole::Healer);
    for (const CompanionRole r : order) {
      if (has(r)) continue;
      for (const auto& o : offers->people)
        if (!o.hired && o.role == static_cast<std::uint8_t>(r)) {
          send(proto::CompanionHire{npc, o.id});
          say("hires " + o.name + " (" + o.kind + ") for " + std::to_string(o.fee));
          return false;  // (and the next one in a moment)
        }
    }
    note("nobody left to hire in " + zone_id_);
    return true;
  }
  return true;
}

bool Robot::delve() {
  if (!zone_->delve() || !delve_) return false;
  const proto::DelveState d = *delve_;  // (a copy: what is done below may bring a new one)
  if (d.phase >= 3) {  // won or lost
    if (loot()) return true;
    say(d.phase == 3 ? "has won the delve" : "has lost the delve");
    send(proto::DelveAct{2, 0, ""});
    pause(3.0);
    return true;
  }
  if (loot() || belongings() || keep_up() || rest()) return true;
  const MobEntity* best = nullptr;
  float least = 1e9f;
  zone_->for_each_mob([&](const MobEntity& m) {
    if (!m.alive() || m.is_pet() || m.delve_role == DelveRole::Prop || m.state == AiState::Leash) return;
    if (m.delve_role == DelveRole::Keeper && d.phase < 2) return;
    if (const float off = horizontal_distance(m.pos, me_->pos); off < least) least = off, best = &m;
  });
  if (!best) {
    for (const auto& mark : d.marks)
      if (!mark.done) return doing("seeks"), go({mark.x, 0.0f, mark.z}, 1.5f), true;
    doing("looks about");
    go({d.keeper_x, 0.0f, d.keeper_z}, 6.0f);
    return true;
  }
  doing("seeks");
  if (least < 30.0f && (zone_->nav().empty() || zone_->nav().line_walkable(me_->pos, best->pos))) {
    quarry_ = best->id;
    quarry_since_ = now();
  } else {
    go(best->pos, 6.0f);
  }
  return true;
}

}  // namespace ef::playthrough
