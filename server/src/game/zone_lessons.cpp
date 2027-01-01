// Phase 79: the lessons of a class (content/quests.json, made by tools/class_lessons.py): who teaches them, what a new level
// has opened, and the feats they ask for (quests.hpp feat): not a key pressed, but the thing brought off in a fight.
#include <algorithm>
#include <cmath>
#include <utility>

#include "game/zone.hpp"

namespace ef::game {

namespace {

constexpr float kPullFrom = 12.0f;  // metres: a fight begun from so far is a pull
constexpr float kBeside = 8.0f;     // metres: right by a creature, unseen
constexpr float kHoldReach = 20.0f;  // ... and as far as those one holds at once may be
constexpr float kAsleepReach = 50.0f;
constexpr float kLeftAlone = 0.25f;  // Phase 80: a creature that has lost no more than this share of its health to a group was left alone

constexpr float kThreeDownSeconds = 90.0f;  // Phase 83: from the first of three to the last
constexpr float kAtOnceSeconds = 10.0f;     // Phase 84: between two who are slain at once
constexpr float kStandSeconds = 60.0f;      // ... and as long as they are to stand fast
constexpr std::int64_t kSankPct = 33;       // ... all but beaten themselves: less than this much of their health left
constexpr std::int64_t kRalliedPct = 50;    // ... and back on their feet
constexpr std::int64_t kWholePct = 90;      // ... and somebody who is none the worse for a fight
constexpr int kBestedBy = 2;                // ... and levels above them, for a creature to be the better of the two

constexpr std::int64_t kAllButDeadPct = 30;  // Phase 81: somebody on the brink has less than this much of their health left

bool lowers(const ActiveBuff& b, BuffStat stat, std::uint32_t tick) {
  return std::any_of(b.mods.begin(), b.mods.end(), [&](const StatMod& m) { return m.stat == stat && m.value < 0.0f && m.expires_tick > tick; });
}
bool slows_steps(const ActiveBuff& b, std::uint32_t tick) { return lowers(b, BuffStat::MoveSpeedPct, tick); }

}  // namespace

// ---------------------------------------------------------------- feats

void Zone::feat_done(PlayerEntity& p, std::string_view what, ZoneSink& sink) {
  if (p.feats) quest_on_act(p, act::kFeat, sink, what);
}

void Zone::refresh_feats(PlayerEntity& p) const {
  p.feats = false;
  bool counts = false;
  for (const ActiveQuest& a : p.quests.active()) {
    const QuestDef* q = content_.find_quest(a.id);
    if (!q || a.step < 0 || a.step >= static_cast<int>(q->steps.size())) continue;
    const QuestStepDef& s = q->steps[static_cast<std::size_t>(a.step)];
    if (s.act != act::kFeat) continue;
    p.feats = true;
    counts |= s.what == feat::kThreeDown || s.what == feat::kTwoAtOnce;
  }
  if (counts != p.counts_slain) p.slain_at = {}, p.slain_last = 0;  // (those slain before they were asked are none of the three)
  if (!p.feats) p.pressed_since = 0, p.sank = false;
  p.counts_slain = counts;
}

void Zone::feat_pull(PlayerEntity& p, const MobEntity& m, ZoneSink& sink) {
  if (p.feats && m.threat.empty() && horizontal_distance(p.pos, m.pos) >= kPullFrom && feat_counts(p, m)) feat_done(p, feat::kPull, sink);
}

bool Zone::feat_counts(const PlayerEntity& p, const MobEntity& m) const {
  return !m.def->practice && !m.is_pet() && !m.def->civilian && con_color(p.level, m.def->level, rules_.con) != Con::Grey;
}

// Everybody who shares the kill and had a hand in it (their pet's is theirs).
void Zone::feats_on_kill(const MobEntity& m, const std::vector<std::int64_t>& party, ZoneSink& sink) {
  for (const std::int64_t cid : party) {
    PlayerEntity* p = find_by_char(cid);
    if (!p || !p->feats || p->dead || !feat_counts(*p, m)) continue;
    const bool counts_slain = p->counts_slain;  // (not if this very one brings them to it)
    company_feats(*p, m, sink);
    if (std::none_of(m.damage_by.begin(), m.damage_by.end(), [&](const auto& d) { return d.first == cid; })) continue;
    if (std::any_of(m.buffs.begin(), m.buffs.end(), [&](const ActiveBuff& b) { return b.caster == p->id && ((b.control() & kControlRoot) != 0 || slows_steps(b, tick_)); }))
      feat_done(*p, feat::kCaught, sink);
    if (std::any_of(m.buffs.begin(), m.buffs.end(), [&](const ActiveBuff& b) {
          return b.caster == p->id && std::any_of(b.controls.begin(), b.controls.end(), [&](const ControlLine& c) { return c.bit == kControlFear && c.expires_tick > tick_; });
        }))
      feat_done(*p, feat::kFled, sink);  // Phase 81
    // Phase 83
    if (std::any_of(m.buffs.begin(), m.buffs.end(), [&](const ActiveBuff& b) { return b.caster == p->id && lowers(b, BuffStat::AttackSpeedPct, tick_); })) feat_done(*p, feat::kWearied, sink);
    // (Near the top none are two levels above them: the highest creatures out in the open are of the last level but one.)
    if (m.def->level >= std::min(p->level + kBestedBy, rules_.max_level - 1)) feat_done(*p, feat::kBested, sink);
    if (const std::uint32_t first = counts_slain ? std::exchange(p->slain_at[0], std::exchange(p->slain_at[1], tick_)) : 0; first != 0 && tick_ - first <= ticks(kThreeDownSeconds)) {
      p->slain_at = {};  // (the next three are three others)
      feat_done(*p, feat::kThreeDown, sink);
    }
    if (const std::uint32_t before = counts_slain ? std::exchange(p->slain_last, tick_) : 0; before != 0 && tick_ - before <= ticks(kAtOnceSeconds)) {
      p->slain_last = 0;  // Phase 84 (the next two are two others)
      feat_done(*p, feat::kTwoAtOnce, sink);
    }
    if (!worn(*p, EquipSlot::Primary)) feat_done(*p, feat::kBareWin, sink);
    if (!m.noted(cid, MobEntity::kHurtThem)) {
      feat_done(*p, feat::kUntouched, sink);
      if (m.noted(cid, MobEntity::kPetAtIt)) feat_done(*p, feat::kPetWin, sink);
    }
    std::vector<EntityId> near;
    grid_.query(p->pos.x, p->pos.z, kAsleepReach, near);
    if (std::any_of(near.begin(), near.end(), [&](EntityId id) {
          const MobEntity* o = id != m.id ? find_mob(id) : nullptr;
          return o && o->alive() && feat_counts(*p, *o) &&
                 std::any_of(o->buffs.begin(), o->buffs.end(), [&](const ActiveBuff& b) { return b.caster == p->id && (b.control() & kControlMez) != 0; });
        }))
      feat_done(*p, feat::kAsleepWin, sink);
  }
}

// Phase 80: those who are with them are the others of their group, and everybody's hired companions.
void Zone::company_feats(PlayerEntity& p, const MobEntity& m, ZoneSink& sink) {
  std::vector<std::int64_t> all{p.char_id};
  if (const Group* g = group_of(p))
    for (const auto& member : g->members)
      if (member.char_id != p.char_id) all.push_back(member.char_id);
  bool mate_at_it = false, mate_hurt = false, mate_mended = false;
  for (const std::int64_t cid : all) {
    mate_at_it |= m.noted(cid, MobEntity::kMateAtIt) || (cid != p.char_id && m.noted(cid, MobEntity::kStruckIt));
    mate_hurt |= m.noted(cid, MobEntity::kMateHurt) || (cid != p.char_id && m.noted(cid, MobEntity::kHurtThem));
    mate_mended |= m.noted(cid, MobEntity::kMateMended) || (cid != p.char_id && m.noted(cid, MobEntity::kMendedAgainstIt));
  }
  std::vector<EntityId> bodies, near;
  for (const std::int64_t cid : all)
    if (const PlayerEntity* o = find_by_char(cid)) {
      bodies.push_back(o->id);
      add_companions(*o, bodies);
    }
  if (mate_hurt && m.noted(p.char_id, MobEntity::kMendedAgainstIt)) {
    feat_done(p, feat::kKeptUp, sink);
    // Phase 84: nobody of those who are here is the worse for it, and no companion fell.
    const auto well = [&](const Vec3& at, int hp, int max_hp) { return horizontal_distance(at, p.pos) > kAsleepReach || std::int64_t{hp} * 100 >= kWholePct * max_hp; };
    const bool all_well = std::all_of(bodies.begin(), bodies.end(), [&](EntityId b) {
      if (const PlayerEntity* o = find(b)) return well(o->pos, o->dead ? 0 : o->hp, o->stats.max_hp);
      const MobEntity* o = find_mob(b);
      return !o || well(o->pos, o->hp - (landing_.who == b ? landing_.damage : 0), o->stats.max_hp);
    });
    const bool none_fell = std::all_of(all.begin(), all.end(), [&](std::int64_t cid) {
      const PlayerEntity* o = find_by_char(cid);
      return !o || std::none_of(o->companions.begin(), o->companions.end(), [](const HiredCompanion& h) { return h.away_seconds > 0.0f; });
    });
    if (all_well && none_fell) feat_done(p, feat::kWhole, sink);
  }
  if (!m.noted(p.char_id, MobEntity::kStruckIt)) return;
  const bool hurt = m.noted(p.char_id, MobEntity::kHurtThem);
  if (hurt && !mate_hurt && (mate_at_it || mate_mended)) feat_done(p, feat::kFront, sink);  // (one who only healed them stood behind them too)
  if (!mate_at_it) return;
  feat_done(p, feat::kTogether, sink);
  if (mate_hurt && !hurt) feat_done(p, feat::kBehind, sink);
  grid_.query(m.pos.x, m.pos.z, kHoldReach, near);
  for (const EntityId id : near) {
    const MobEntity* o = id != m.id ? find_mob(id) : nullptr;
    if (!o || !o->alive() || o->state == AiState::Leash || !feat_counts(p, *o)) continue;
    if (std::none_of(bodies.begin(), bodies.end(), [&](EntityId b) { return o->threat.contains(b); })) continue;
    int done = 0;
    for (const auto& [cid, damage] : o->damage_by)
      if (std::find(all.begin(), all.end(), cid) != all.end()) done += damage;
    if (static_cast<float>(done) <= kLeftAlone * static_cast<float>(o->stats.max_hp)) return feat_done(p, feat::kOneDown, sink);
  }
}

void Zone::feat_mended(PlayerEntity& healer, EntityId whom, ZoneSink& sink) {
  feat_done(healer, feat::kMend, sink);
  note_mended(healer, healer.pos, whom, MobEntity::kMendedAgainstIt);
}

void Zone::feat_brink(PlayerEntity& healer, int hp_before, int max_hp, ZoneSink& sink) {
  if (std::int64_t{hp_before} * 100 < kAllButDeadPct * max_hp) feat_done(healer, feat::kBrink, sink);
}

void Zone::note_mended(const PlayerEntity& healer, const Vec3& from, EntityId whom, MobEntity::Fought what) {
  // Somebody's own servant is no company, nor is a stranger.
  const MobEntity* hired = find_mob(whom);
  if (hired && !hired->companion) return;
  const PlayerEntity* friendly = find(hired ? hired->owner : whom);
  if (!friendly) return;
  const Group* g = group_of(healer);
  if (friendly->id != healer.id && (!g || !g->has(friendly->char_id))) return;
  // Only while somebody of them is asked for a feat: this runs with every heal.
  bool asked = healer.feats;
  if (g)
    for (const auto& member : g->members)
      if (const PlayerEntity* o = asked ? nullptr : find_by_char(member.char_id)) asked = o->feats;
  if (!asked) return;
  std::vector<EntityId> near;
  grid_.query(from.x, from.z, rules_.spells.heal_aggro_radius, near);
  for (const EntityId id : near) {
    MobEntity* m = find_mob(id);
    if (!m || !m->alive()) continue;
    const bool hurt = hired ? std::find(m->hurt_hired.begin(), m->hurt_hired.end(), whom) != m->hurt_hired.end() : m->noted(friendly->char_id, MobEntity::kHurtThem);
    if (hurt) m->note(healer.char_id, what);
  }
}

void Zone::feat_sank(PlayerEntity& p) {
  if (std::int64_t{p.hp} * 100 < kSankPct * p.stats.max_hp) p.sank = true;
}

// What is so for a while, rather than done at a stroke.
void Zone::feats_each_second(PlayerEntity& p, ZoneSink& sink) {
  if (p.dead) return void((p.pressed_since = 0, p.sank = false));
  std::vector<EntityId> near;
  grid_.query(p.pos.x, p.pos.z, kAsleepReach, near);
  int after = 0, asleep = 0;
  bool beside = false;
  for (const EntityId id : near) {
    const MobEntity* m = find_mob(id);
    if (!m || !m->alive() || !feat_counts(p, *m)) continue;
    if (std::any_of(m->buffs.begin(), m->buffs.end(), [&](const ActiveBuff& b) { return b.caster == p.id && (b.control() & kControlMez) != 0; })) ++asleep;  // Phase 81
    if (horizontal_distance(p.pos, m->pos) > kHoldReach) continue;
    if (m->threat.top() == p.id && m->state != AiState::Leash) ++after;
    // (as in the search for prey in mob_think: whoever leaves them be, such as a friendly guard, is no danger)
    const bool friendly = !m->def->faction.empty() && content_.find_faction(m->def->faction) && !attacks_on_sight(regard(p, m->def->faction));
    if (m->def->aggro_radius > 0.0f && !friendly && m->threat.empty() && horizontal_distance(p.pos, m->pos) <= kBeside) beside = true;
  }
  if (after >= 2) feat_done(p, feat::kHoldTwo, sink);
  if (after >= 3) feat_done(p, feat::kHoldThree, sink);  // Phase 81
  if (asleep >= 2) feat_done(p, feat::kTwoAsleep, sink);
  if (asleep >= 3) feat_done(p, feat::kThreeAsleep, sink);  // Phase 83
  if (p.hidden && beside) feat_done(p, feat::kUnseen, sink);
  // Phase 84
  if (after == 0) return void((p.pressed_since = 0, p.sank = false));
  if (p.pressed_since == 0) p.pressed_since = tick_;
  if (tick_ - p.pressed_since >= ticks(kStandSeconds)) {
    p.pressed_since = tick_;  // (and another minute, if they are to do it again)
    feat_done(p, feat::kStandFast, sink);
  }
  feat_sank(p);
  if (p.sank && std::int64_t{p.hp} * 100 >= kRalliedPct * p.stats.max_hp) {
    p.sank = false;
    feat_done(p, feat::kRallied, sink);
  }
}

void Zone::feat_songs(PlayerEntity& p, ZoneSink& sink) {
  const auto songs = std::count_if(p.buffs.begin(), p.buffs.end(), [&](const ActiveBuff& b) {
    const AbilityDef* a = b.caster == p.id ? content_.find_spell(b.ability_id) : nullptr;
    return a && a->song;
  });
  if (songs >= 2) feat_done(p, feat::kTwist, sink);
  if (songs >= 3) feat_done(p, feat::kThreeSongs, sink);
}

// ---------------------------------------------------------------- teachers

const NpcDef* Zone::nearest_npc(const std::vector<const NpcDef*>& of) {
  const NpcDef* best = nullptr;
  int least = 0;
  for (const NpcDef* n : of) {
    if (n->zone == def_.id) return n;
    const WayOut* w = way_out(n->zone);
    if (w && (!best || w->steps < least)) {
      best = n;
      least = w->steps;
    }
  }
  return best ? best : of.empty() ? nullptr : of.front();
}

const NpcDef* Zone::quest_person(const QuestDef& q, bool ending) {
  if (!q.lesson()) return content_.find_npc(ending ? q.turn_in_npc() : q.giver);
  std::vector<const NpcDef*> of;
  for (const auto& id : q.teachers)
    if (const NpcDef* n = content_.find_npc(id)) of.push_back(n);
  return nearest_npc(of);
}

bool Zone::lesson_waits(const PlayerEntity& p, const NpcDef& n) const {
  return std::any_of(content_.quests.begin(), content_.quests.end(), [&](const QuestDef& q) {
    if (!q.lesson() || !q.given_by(n.id)) return false;
    return p.quests.find(q.id) != nullptr || p.quests.can_accept(q, p.level, p.class_id, today()) == QuestRefusal::None;
  });
}

void Zone::tell_of_lessons(PlayerEntity& p, int from_level, ZoneSink& sink) {
  for (const QuestDef& q : content_.quests) {
    if (!q.lesson() || q.min_level <= from_level || p.quests.can_accept(q, p.level, p.class_id, today()) != QuestRefusal::None) continue;
    const NpcDef* n = quest_person(q, false);
    const ZoneDef* z = n ? content_.find_zone(n->zone) : nullptr;
    if (z) send(sink, p, proto::ChatMessage{kChatSystem, "", n->name + " in " + z->name + " has a lesson for you: " + q.name + "."});
  }
}

}  // namespace ef::game
