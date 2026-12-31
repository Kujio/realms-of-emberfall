// Phase 60: quest guidance. What each player's maps and name plates show: who in the zone has a quest for them or is
// waiting for them (marks), and where the step they are on takes them (goals): the person to see, the grounds of what
// they hunt, or the way out towards a zone that has it. Worked out once a second and sent only when it changed.
#include <algorithm>
#include <cmath>
#include <deque>

#include "game/zone.hpp"

namespace ef::game {

namespace {

// Wire values (protocol/messages.json QuestMark.kind and QuestGoal.kind).
constexpr std::uint8_t kMarkOffer = 1;
constexpr std::uint8_t kMarkBounty = 2;
constexpr std::uint8_t kMarkWaiting = 3;
constexpr std::uint8_t kGoalPerson = 1;
constexpr std::uint8_t kGoalHunt = 2;
constexpr std::uint8_t kGoalWayOut = 3;
constexpr std::uint8_t kGoalCorpse = 4;  // Phase 78

constexpr std::size_t kMaxMarks = 128;        // the message's own limits
constexpr std::size_t kMaxGoals = 96;
constexpr std::size_t kMaxHuntPerQuest = 24;  // (the widest-spread quarry of any quest has 22 grounds in a zone)

bool names(const std::vector<std::string>& ids, const std::string& id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); }

bool spawns_any(const ZoneDef& z, const std::vector<std::string>& mobs) {
  return std::any_of(z.spawns.begin(), z.spawns.end(), [&](const MobSpawn& s) { return names(mobs, s.mob) || (!s.rare.empty() && names(mobs, s.rare)); });
}

}  // namespace

// Who is about in the zone (NPCs at their places, and townsfolk who are NPCs on their rounds), and which quests each
// has to give, today's bounties among them. Shared by every player's guide; looked at afresh each second.
void Zone::refresh_guide_people() {
  if (tick_ < guide_people_tick_) return;
  guide_people_tick_ = tick_ + ticks(1.0f);
  guide_people_.clear();
  for (const auto& [id, n] : npcs_) guide_people_.push_back({n.def, id, n.pos});
  for (const auto& [id, m] : mobs_)
    if (m.service.def && m.alive() && !m.away) guide_people_.push_back({m.service.def, id, m.pos});
  guide_fallen_.clear();
  for (const auto& [id, c] : corpses_)
    if (c.player_corpse && !c.empty()) guide_fallen_.push_back({c.owner_char_id, id, c.pos});
  if (guide_day_ == today()) return;
  guide_day_ = today();
  guide_offers_.clear();
  for (const auto& q : content_.quests) {
    const auto has = [&](const std::string& id) {
      const NpcDef* giver = content_.find_npc(id);
      if (giver && giver->zone == def_.id && quest_on_offer(q)) guide_offers_[giver].push_back(&q);
    };
    if (!q.lesson()) has(q.giver);
    for (const auto& id : q.teachers) has(id);  // Phase 79
  }
}

// Where in this zone the mobs of a step live; none do: a zone that has them (the quest's own first, else the nearest).
const Zone::Hunt& Zone::hunt_for(const QuestDef& q, const QuestStepDef& s) {
  if (const auto it = guide_hunts_.find(&s); it != guide_hunts_.end()) return it->second;
  Hunt h;
  const std::vector<std::string>& mobs = s.quarry();
  for (const SpawnGroup& g : groups_) {
    if (!g.def || !(names(mobs, g.def->id) || (g.rare && names(mobs, g.rare->id))) || h.spots.size() >= kMaxHuntPerQuest) continue;
    Hunt::Spot spot{g.spawn.x, g.spawn.z, std::max(6.0f, g.spawn.radius)};
    if (!g.route.empty()) {  // a patrol: all of its way
      float min_x = g.route[0].x, max_x = min_x, min_z = g.route[0].z, max_z = min_z;
      for (const Vec3& p : g.route) {
        min_x = std::min(min_x, p.x);
        max_x = std::max(max_x, p.x);
        min_z = std::min(min_z, p.z);
        max_z = std::max(max_z, p.z);
      }
      spot = {(min_x + max_x) * 0.5f, (min_z + max_z) * 0.5f, 6.0f};
      for (const Vec3& p : g.route) spot.radius = std::max(spot.radius, std::hypot(p.x - spot.x, p.z - spot.z));
    }
    h.spots.push_back(spot);
  }
  if (h.spots.empty()) {
    const ZoneDef* own = content_.find_zone(q.zone);
    if (own && own->id != def_.id && spawns_any(*own, mobs)) {
      h.elsewhere = own->id;
    } else {
      int best = -1;
      for (const auto& z : content_.zones) {
        const auto it = way_out(z.id);
        if (z.kind == "test" || !it || !spawns_any(z, mobs)) continue;
        if (best < 0 || it->steps < best) {
          best = it->steps;
          h.elsewhere = z.id;
        }
      }
    }
  }
  return guide_hunts_.emplace(&s, std::move(h)).first->second;
}

// The zone line that starts the shortest way on foot to `zone`, and how many zones off it is (nullptr: no way on foot).
const Zone::WayOut* Zone::way_out(const std::string& zone) {
  if (!guide_ways_known_) {
    guide_ways_known_ = true;
    std::deque<const ZoneDef*> next;
    for (std::size_t i = 0; i < def_.zone_lines.size(); ++i) {
      const ZoneDef* z = content_.find_zone(def_.zone_lines[i].to);
      if (z && z->id != def_.id && guide_ways_.try_emplace(z->id, WayOut{i, 1}).second) next.push_back(z);
    }
    while (!next.empty()) {
      const ZoneDef* at = next.front();
      next.pop_front();
      const WayOut via = guide_ways_.at(at->id);
      for (const auto& l : at->zone_lines) {
        const ZoneDef* z = content_.find_zone(l.to);
        if (z && z->id != def_.id && guide_ways_.try_emplace(z->id, WayOut{via.line, via.steps + 1}).second) next.push_back(z);
      }
    }
  }
  const auto it = guide_ways_.find(zone);
  return it == guide_ways_.end() ? nullptr : &it->second;
}

proto::QuestGuide Zone::quest_guide(const PlayerEntity& p) {
  refresh_guide_people();
  proto::QuestGuide out;
  std::vector<const NpcDef*> waiting;

  const auto towards = [&](const QuestDef& q, const std::string& zone) {
    const WayOut* w = way_out(zone);
    const ZoneDef* z = content_.find_zone(zone);
    if (!w || !z || out.goals.size() >= kMaxGoals) return;
    const ZoneLineDef& l = def_.zone_lines[w->line];
    out.goals.push_back({q.id, kGoalWayOut, l.x, l.z, std::max(l.hx, l.hz), 0, zone, z->name.substr(0, 64)});
  };
  const auto see_them = [&](const QuestDef& q, const NpcDef* n) {
    if (!n) return;
    if (n->zone != def_.id) return towards(q, n->zone);
    waiting.push_back(n);
    for (const auto& who : guide_people_)
      if (who.def == n && out.goals.size() < kMaxGoals) {
        // A walker's place in steps of 4 m: enough for a map, and not a message for every pace it takes.
        const bool walks = !n->walks.empty();
        const float x = walks ? std::round(who.pos.x / 4.0f) * 4.0f : who.pos.x;
        const float z = walks ? std::round(who.pos.z / 4.0f) * 4.0f : who.pos.z;
        out.goals.push_back({q.id, kGoalPerson, x, z, 0.0f, who.id, def_.id, n->name.substr(0, 64)});
      }
  };
  const auto see = [&](const QuestDef& q, const std::string& npc_id) { see_them(q, content_.find_npc(npc_id)); };

  // Phase 78: first of all, where they left what they carried.
  for (const GuideFallen& f : guide_fallen_)
    if (f.owner == p.char_id && out.goals.size() < 8) out.goals.push_back({"", kGoalCorpse, f.pos.x, f.pos.z, 0.0f, f.id, def_.id, "Your body"});
  for (const std::string& zone : p.bodies)  // (and the way to it from where they woke)
    if (const WayOut* w = zone != def_.id ? way_out(zone) : nullptr; w && out.goals.size() < 8) {
      const ZoneLineDef& l = def_.zone_lines[w->line];
      out.goals.push_back({"", kGoalCorpse, l.x, l.z, std::max(l.hx, l.hz), 0, zone, "Your body"});
    }

  for (const auto& a : p.quests.active()) {
    const QuestDef* q = content_.find_quest(a.id);
    if (!q || a.step < 0) continue;
    if (a.step >= static_cast<int>(q->steps.size())) {
      see_them(*q, quest_person(*q, true));
      continue;
    }
    const QuestStepDef& s = q->steps[static_cast<std::size_t>(a.step)];
    const bool have = !s.item.empty() && carried(p, s.item) >= std::max(1, s.count);
    if (s.type == QuestStepType::Talk) {
      if (s.item.empty() || have) see(*q, s.npc);
      else if (p.bodies.empty() && std::none_of(guide_fallen_.begin(), guide_fallen_.end(), [&](const GuideFallen& f) { return f.owner == p.char_id; }) && quest_goods_lost(p, *q))
        see_them(*q, quest_person(*q, false));  // Phase 82: gone for good: its giver has another
      continue;
    }
    if (s.type == QuestStepType::Act) {  // Phase 78: to a place, to somebody, or (sizing up, picking up) among what is hunted next
      if (s.act == act::kVisit) towards(*q, s.what);
      else if (!s.npc.empty()) see(*q, s.npc);
      else if (s.act == act::kLearn && q->lesson()) see_them(*q, quest_person(*q, false));  // Phase 79: its scroll is theirs to sell
      else if (s.act == act::kHire) {
        std::vector<const NpcDef*> hirers;
        for (const auto& n : content_.npcs)
          if (n.role == "recruiter") hirers.push_back(&n);
        see_them(*q, nearest_npc(hirers));
      }
      else if (s.act == act::kConsider || s.act == act::kLoot)
        for (std::size_t i = static_cast<std::size_t>(a.step) + 1; i < q->steps.size(); ++i)
          if (q->steps[i].type == QuestStepType::Kill) {
            const Hunt& hunt = hunt_for(*q, q->steps[i]);
            if (hunt.spots.empty() && !hunt.elsewhere.empty()) towards(*q, hunt.elsewhere);
            for (const auto& spot : hunt.spots)
              if (out.goals.size() < kMaxGoals) out.goals.push_back({q->id, kGoalHunt, spot.x, spot.z, spot.radius, 0, def_.id, ""});
            break;
          }
      continue;
    }
    if (s.type == QuestStepType::Collect && have) {
      see(*q, q->turn_in_npc());
      continue;
    }
    if (s.type != QuestStepType::Kill && s.quarry().empty()) continue;  // made or traded for, anywhere
    const Hunt& h = hunt_for(*q, s);
    for (const auto& spot : h.spots)
      if (out.goals.size() < kMaxGoals) out.goals.push_back({q->id, kGoalHunt, spot.x, spot.z, spot.radius, 0, def_.id, ""});
    if (h.spots.empty() && !h.elsewhere.empty()) towards(*q, h.elsewhere);
  }

  for (const auto& who : guide_people_) {
    if (out.marks.size() >= kMaxMarks) break;
    if (!who.def->faction.empty() && content_.find_faction(who.def->faction) && refuses_service(regard(p, who.def->faction))) continue;
    std::uint8_t mark = 0;
    if (std::find(waiting.begin(), waiting.end(), who.def) != waiting.end()) {
      mark = kMarkWaiting;
    } else if (const auto it = guide_offers_.find(who.def); it != guide_offers_.end()) {
      for (const QuestDef* q : it->second) {
        if (p.quests.can_accept(*q, p.level, p.class_id, guide_day_) != QuestRefusal::None) continue;
        // What can be done again and again (a clerk's trade for seals) is always on offer: told of only with the goods in hand.
        if (q->repeatable && !q->daily && !q->weekly &&
            !std::all_of(q->steps.begin(), q->steps.end(), [&](const QuestStepDef& s) { return !s.item.empty() && carried(p, s.item) >= std::max(1, s.count); }))
          continue;
        mark = q->repeatable ? std::max(mark, kMarkBounty) : kMarkOffer;
        if (!q->repeatable) break;  // a quest of its own comes before a bounty
      }
    }
    if (mark != 0) out.marks.push_back({who.id, mark});
  }
  if (const QuestDef* q = p.next_quest) {  // Phase 78
    const NpcDef* n = quest_person(*q, false);
    const ZoneDef* z = n ? content_.find_zone(n->zone) : nullptr;
    const WayOut* w = z && z->id != def_.id ? way_out(z->id) : nullptr;
    const auto here = std::find_if(guide_people_.begin(), guide_people_.end(), [&](const GuidePerson& g) { return g.def == n; });
    proto::QuestNext next{q->id, q->name, static_cast<std::uint8_t>(std::clamp(q->level, 1, 255)), n ? n->name.substr(0, 64) : "", 0, "", "", 0.0f, 0.0f};
    if (z) next.zone = z->id, next.zone_name = z->name.substr(0, 64);
    if (w) next.x = def_.zone_lines[w->line].x, next.z = def_.zone_lines[w->line].z;
    else if (here != guide_people_.end()) next.npc_id = here->id, next.x = std::round(here->pos.x / 4.0f) * 4.0f, next.z = std::round(here->pos.z / 4.0f) * 4.0f;
    if (w || next.npc_id != 0) out.next.push_back(std::move(next));
  }
  return out;
}

// Phase 78: what would suit a player with nothing on hand: a quest of its own (no bounty, no trade, nothing that takes
// a craft), whose giver can be walked to and is about.
const QuestDef* Zone::find_next_quest(const PlayerEntity& p) {
  for (const auto& a : p.quests.active())
    if (const QuestDef* q = content_.find_quest(a.id); q && (!q->repeatable || q->daily || q->weekly)) return nullptr;
  if (delve_) return nullptr;
  const QuestDef* best = nullptr;
  int least = kNoSuit;
  for (const QuestDef& q : content_.quests) {
    if (q.repeatable || q.epic || q.group > 1 || (q.first_steps && p.quests.first_steps() == QuestBook::FirstSteps::Skipped)) continue;
    if (q.first_steps && q.prereqs.empty() && !p.quests.untouched()) continue;  // (another city's: they have had theirs)
    if (quest_suits(q, p.level, 0) >= least || p.quests.can_accept(q, p.level, p.class_id, guide_day_) != QuestRefusal::None) continue;
    if (std::any_of(q.steps.begin(), q.steps.end(), [](const QuestStepDef& s) { return s.type == QuestStepType::Craft; })) continue;
    const NpcDef* n = quest_person(q, false);
    if (!n || (!n->faction.empty() && content_.find_faction(n->faction) && refuses_service(regard(p, n->faction)))) continue;
    int zones = 0;
    if (n->zone == def_.id) {
      if (std::none_of(guide_people_.begin(), guide_people_.end(), [&](const GuidePerson& g) { return g.def == n; })) continue;
    } else if (const WayOut* w = way_out(n->zone)) {
      zones = w->steps;
    } else {
      continue;
    }
    if (const int suits = quest_suits(q, p.level, zones); suits < least) {
      least = suits;
      best = &q;
    }
  }
  return best;
}

void Zone::send_quest_guide(PlayerEntity& p, ZoneSink& sink) {
  refresh_guide_people();
  if (p.guide_dirty || tick_ >= p.next_quest_tick) {  // Phase 78: (it reads every quest there is, so not each second)
    p.next_quest = find_next_quest(p);
    auto bodies = sink.zone_bodies_of(p.char_id);
    if (bodies != p.bodies) p.journal_dirty = true;  // (what was lost with one may now be had again)
    p.bodies = std::move(bodies);
    p.next_quest_tick = tick_ + ticks(10.0f);
  }
  p.guide_dirty = false;
  proto::encode_packet_into(quest_guide(p), send_buf_);
  if (send_buf_ == p.guide_sent) return;
  p.guide_sent = send_buf_;
  sink.zone_send(p, proto::QuestGuide::kChannel, send_buf_);
}

}  // namespace ef::game
