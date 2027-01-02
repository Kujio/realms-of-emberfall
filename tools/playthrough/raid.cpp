#include "raid.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "game/items.hpp"
#include "game/rules.hpp"
#include "game/spells.hpp"
#include "runs.hpp"

namespace ef::playthrough {

using namespace ef::game;

namespace {

constexpr std::uint32_t kThinkEvery = 4;  // ticks: five times a second each, taking turns
constexpr float kPullFrom = 34.0f;        // metres: what is this near and in sight is fetched before they go on
constexpr double kLongestRest = 420.0;    // seconds: then they go on however they are

float frac(int have, int most) { return most > 0 ? static_cast<float>(have) / static_cast<float>(most) : 1.0f; }
bool hostile(const MobEntity& m) {
  return m.alive() && !m.away && !m.is_pet() && !m.def->civilian && !m.def->guard && !m.def->practice && m.state != AiState::Dead && m.state != AiState::Respawn;
}

// Raiders wear the best there is for them, up to what the raid is said to have by then.
void dress(const Content& c, db::CharacterRecord& rec, const std::string& class_id, const std::string& race_id, int level, Gear gear) {
  if (gear == Gear::Shop) return;
  const auto of_raid = [&](const ItemDef& it) {
    for (const auto& z : c.zones)
      if (z.raid && it.source == "dungeon:" + z.id) return true;
    return false;
  };
  PlayerEntity p;  // (only to ask what suits them)
  p.class_def = c.find_class(class_id);
  p.class_id = class_id;
  p.race_def = c.find_race(race_id);
  p.level = level;
  p.stats = derive_stats(*p.race_def, *p.class_def, level);
  const SkillCap* dw = p.class_def->skill("dual_wield");
  const bool dual = dw && skill_cap(*dw, level) > 0, tank = p.class_def->archetype == "tank";
  const Wearer w{p.race_def, p.class_def, level, dual};
  const auto at = [&](EquipSlot s) -> db::StoredItem* {
    for (auto& it : rec.items)
      if (it.slot == static_cast<int>(equip_code(s))) return &it;
    return nullptr;
  };
  std::set<std::string> taken;
  for (std::size_t i = 0; i < kEquipSlotCount; ++i) {
    const auto slot = static_cast<EquipSlot>(i);
    if (slot == EquipSlot::Ammo) continue;
    db::StoredItem* had = at(slot);
    const ItemDef* best = had ? c.find_item(had->item_id) : nullptr;
    const ItemDef* main = nullptr;
    if (slot == EquipSlot::Secondary)
      if (const db::StoredItem* m = at(EquipSlot::Primary)) main = c.find_item(m->item_id);
    if (main && main->two_handed()) continue;
    for (const auto& it : c.items) {
      std::string why;
      if (!it.equippable() || it.summoned || !it.fits(slot) || it.req_level > level || it.two_handed() || !can_wear(it, slot, w, why) || taken.contains(it.id)) continue;
      if (it.rarity == "epic" && gear != Gear::Raid) continue;
      if (of_raid(it) && gear != Gear::Raid) continue;
      if (tank && slot == EquipSlot::Secondary && it.kind != "shield") continue;
      if (slot == EquipSlot::Ranged && best && (it.weapon == "archery") != (best->weapon == "archery")) continue;
      if (best && best->two_handed()) continue;
      if (!best || worth(p, it, slot) > worth(p, *best, slot)) best = &it;
    }
    if (!best) continue;
    if (best->lore) taken.insert(best->id);
    if (had) had->item_id = best->id;
    else rec.items.push_back({static_cast<int>(equip_code(slot)), best->id, 1, 0.0f});
  }
}

std::string letters(int n) {
  std::string out;
  do out.insert(out.begin(), static_cast<char>('a' + n % 26)), n /= 26;
  while (n > 0);
  return out;
}

}  // namespace

std::vector<std::string> raid_classes(int size) {
  static const std::vector<std::string> kOrder = {
      "warrior", "cleric", "shaman", "bard", "wizard", "rogue",              // the first tank's
      "paladin", "cleric", "druid", "enchanter", "monk", "magician",         //
      "shadow_knight", "cleric", "bard", "ranger", "necromancer", "rogue",   //
      "warrior", "druid", "shaman", "wizard", "monk", "ranger",              //
  };
  std::vector<std::string> out;
  out.reserve(static_cast<std::size_t>(size));
  for (int i = 0; i < size; ++i) out.push_back(kOrder[static_cast<std::size_t>(i) % kOrder.size()]);
  return out;
}

Raiders::Raiders(World& w, RaidStory& story, const RaidOptions& opt) : world_(w), content_(w.content()), story_(story), opt_(opt) {
  story_.zone = opt.zone;
  story_.size = opt.size;
  story_.level = opt.level;
}

void Raiders::say(const std::string& what) {
  if (!opt_.talkative) return;
  const int s = static_cast<int>(now());
  std::printf("%2d:%02d:%02d %s\n", s / 3600, s / 60 % 60, s % 60, what.c_str());
  std::fflush(stdout);
}

bool Raiders::muster(std::string& why) {
  const ZoneDef* z = content_.find_zone(opt_.zone);
  if (!z || !z->raid || !z->layout || z->entries.empty()) return why = "there is no raid dungeon " + opt_.zone, false;
  const auto classes = raid_classes(opt_.size);
  const SpawnPoint in = z->entries.front().at;
  for (std::size_t i = 0; i < classes.size(); ++i) {
    Raider r;
    r.peer = static_cast<net::PeerId>(i + 1);
    r.class_id = classes[i];
    r.name = "Raider" + letters(static_cast<int>(i));
    // (Nobody is a group of their own: one left over takes the last of the group before along.)
    const std::size_t per = static_cast<std::size_t>(content_.social.group_max);
    r.group = static_cast<int>((classes.size() % per == 1 && i + 2 == classes.size() ? i + 1 : i) / per);
    const std::string& kind = content_.find_class(r.class_id)->archetype;
    r.role = kind == "tank" ? Role::Tank : kind == "healer" ? Role::Healer : kind == "caster" ? Role::Caster : Role::Melee;
    const auto races = races_for(content_, r.class_id);
    if (races.empty()) return why = "no race may be a " + r.class_id, false;
    const RaceDef& race = *races[(i + static_cast<std::size_t>(opt_.seed)) % races.size()];
    r.char_id = world_.make_character(r.name, race.id, r.class_id, race.cities.empty() ? content_.cities.front().id : race.cities.front(), why, r.peer);
    if (r.char_id == 0) return why = r.name + ": " + why, false;
    auto rec = world_.load(r.char_id, r.peer);
    if (!rec) return why = r.name + " is not there", false;
    grow(content_, *rec, r.class_id, race.id, opt_.level, [](const std::string&) { return false; });
    dress(content_, *rec, r.class_id, race.id, opt_.level, opt_.gear);
    rec->zone = z->id;
    rec->x = in.x + 0.8f * static_cast<float>(static_cast<int>(i % 4) - 1);
    rec->z = in.z + 0.8f * static_cast<float>(static_cast<int>(i / 4 % 4) - 1);
    rec->y = z->ground_at(rec->x, rec->z);
    if (!world_.save(*rec)) return why = r.name + " could not be saved", false;
    who_.push_back(std::move(r));
  }
  for (auto& r : who_) send(r, proto::EnterWorld{static_cast<std::uint64_t>(r.char_id)});
  const auto wait = [&](int ticks) {
    for (int i = 0; i < ticks; ++i) {
      world_.tick();
      for (auto& r : who_) read_mail(r);
    }
  };
  wait(10);
  for (const auto& r : who_)
    if (r.id == 0) return why = r.name + " could not enter: " + r.refused, false;
  // The groups, each by its first member, and then the raid, by the first of them all.
  // All of them at once, as a raid dungeon soon puts out whoever is in no raid.
  std::vector<std::vector<Raider*>> groups(static_cast<std::size_t>(who_.back().group) + 1);
  for (auto& r : who_) groups[static_cast<std::size_t>(r.group)].push_back(&r);
  const auto in_turn = [&](std::size_t k, const auto& say_to) {
    for (auto& g : groups)
      if (k < g.size()) say_to(*g.front(), *g[k]);
    wait(25);
  };
  for (std::size_t k = 1; k < static_cast<std::size_t>(content_.social.group_max); ++k) {
    in_turn(k, [&](Raider& first, Raider& r) { send(first, proto::SlashCommand{"invite " + r.name}); });
    in_turn(k, [&](Raider&, Raider& r) { send(r, proto::SlashCommand{"join"}); });
  }
  const auto into_raid = [&](std::size_t from, std::size_t to) {
    for (std::size_t g = from; g < to; ++g) send(who_[0], proto::SlashCommand{"raidinvite " + groups[g].front()->name}), wait(5);
    wait(20);
    for (std::size_t g = from; g < to; ++g) send(*groups[g].front(), proto::SlashCommand{"raidaccept"});
    wait(25);
  };
  into_raid(1, 2);  // (an invitation is to the raid there is then: the first two groups make it)
  into_raid(2, groups.size());
  const Zone* inside = world_.server().zone(opt_.zone);
  for (const auto& r : who_)
    if (const PlayerEntity* p = inside->find(r.id); !p || !inside->raid_of(*p)) return why = r.name + " did not get into the raid", false;
  // From the first room to the last, by the way that leads there.
  const DungeonLayout& d = *z->layout;
  for (int at = d.boss; at >= 0; at = d.rooms[static_cast<std::size_t>(at)].parent) way_.insert(way_.begin(), at);
  story_.rooms = static_cast<int>(way_.size());
  std::string rooms;
  for (const int at : way_) {
    const Vec3 c = d.room_center(at);
    rooms += " " + std::to_string(at) + " (" + std::to_string(static_cast<int>(c.x)) + ", " + std::to_string(static_cast<int>(c.z)) + ", " + std::to_string(static_cast<int>(d.rooms[static_cast<std::size_t>(at)].w)) + " x " + std::to_string(static_cast<int>(d.rooms[static_cast<std::size_t>(at)].h)) + " cells)";
  }
  say("the way:" + rooms);
  for (const auto& r : who_)
    if (const PlayerEntity* p = world_.server().zone(opt_.zone)->find(r.id)) say(r.name + " " + r.class_id + ": " + std::to_string(p->stats.max_hp) + " health, " + std::to_string(p->stats.max_mana) + " mana, armour " + std::to_string(p->stats.ac));
  phase_since_ = quiet_since_ = now();
  look();
  return true;
}

const Raiders::Raider* Raiders::by_id(EntityId id) const {
  for (const auto& r : who_)
    if (r.id == id) return &r;
  return nullptr;
}

Raiders::Raider* Raiders::first_tank() {
  for (auto& r : who_)
    if (r.role == Role::Tank && r.me && !r.me->dead) return &r;
  for (auto& r : who_)
    if (r.me && !r.me->dead) return &r;
  return nullptr;
}

bool Raiders::is_tank(EntityId id) const {
  const Raider* r = by_id(id);
  return r && r->role == Role::Tank;
}

// ---------------------------------------------------------------- one tick

void Raiders::read_mail(Raider& r) {
  for (const auto& data : world_.take_mail(r.peer)) {
    if (proto::EnterWorldResult in; proto::decode_packet(data, in)) {
      if (!in.ok) r.refused = in.message;
      else r.id = in.entity_id;
      if (in.ok && in.zone_id != opt_.zone) ++story_.notes["taken to " + in.zone_id], over_ = true, story_.why = r.name + " is no longer in the dungeon";
    } else if (proto::RezOffer o; proto::decode_packet(data, o)) {
      send(r, proto::RezResponse{o.offer_id, true});
    } else if (proto::AbilityResult a; proto::decode_packet(data, a)) {
      if (!a.ok) ++story_.notes["refused: " + a.message];
      if (!a.ok && a.message == "You cannot see your target.") r.blind_until = now() + 2.5;
    } else if (proto::AreaWarning strike; r.peer == who_.front().peer && proto::decode_packet(data, strike)) {
      if (strike.kind != 0) asked_[strike.strike_id] = {strike.ability, strike.kind};
    } else if (proto::AreaWarningEnd end; r.peer == who_.front().peer && proto::decode_packet(data, end)) {
      if (const auto it = asked_.find(end.strike_id); it != asked_.end()) {
        ++story_.notes[it->second.first + (it->second.second == 1 ? ": shared" : end.landed ? ": NOT held" : ": held")];
        asked_.erase(it);
      }
    } else if (proto::PlayerDied dead; proto::decode_packet(data, dead)) {
      ++story_.deaths;
      ++story_.killed_by[dead.killer];
      if (boss_ != SIZE_MAX) ++story_.bosses[boss_].deaths;
      say(r.name + " (" + r.class_id + ") dies to " + dead.killer);
    }
  }
}

void Raiders::look() {
  zone_ = world_.server().zone(opt_.zone);
  foes_.clear();
  std::set<EntityId> ours;
  for (auto& r : who_) {
    r.me = zone_ ? zone_->find(r.id) : nullptr;
    if (!r.me) continue;
    ours.insert(r.id);
    if (r.me->pet != 0) ours.insert(r.me->pet);
  }
  if (!zone_) return;
  zone_->for_each_mob([&](const MobEntity& m) {
    if (!hostile(m) || m.untouchable()) return;
    if (std::any_of(m.threat.entries().begin(), m.threat.entries().end(), [&](const auto& e) { return ours.contains(e.id); })) foes_.push_back(&m);
  });
}

void Raiders::step() {
  story_.seconds = now();
  for (auto& r : who_) read_mail(r);
  if (over_) return;
  look();
  if (!zone_ || std::any_of(who_.begin(), who_.end(), [](const Raider& r) { return !r.me; })) {
    over_ = true;
    if (story_.why.empty()) story_.why = "somebody is no longer there";
    return;
  }
  note_damage();
  if (world_.ticks() % kThinkEvery == 0) direct();
  if (over_) return;
  for (auto& r : who_)
    if (world_.ticks() % kThinkEvery == r.peer % kThinkEvery) think(r);
  for (auto& r : who_) drive(r);
}

void Raiders::begin_boss(const MobEntity& m) {
  boss_id_ = m.id;
  boss_ = story_.bosses.size();
  story_.bosses.push_back({m.def->id, now(), 0.0, false, 1.0f, 0, {}});
  say("== they are at " + m.def->name);
}

void Raiders::end_boss(bool won) {
  if (boss_ == SIZE_MAX) return;
  BossFight& b = story_.bosses[boss_];
  b.seconds = now() - b.at;
  b.won = won;
  if (won) b.left = 0.0f;
  say("== " + b.mob + (won ? " has fallen" : " still stands, at " + std::to_string(static_cast<int>(b.left * 100.0f)) + " %") + " after " + std::to_string(static_cast<int>(b.seconds)) + " s, " + std::to_string(b.deaths) + " deaths");
  const int fell = b.deaths;
  boss_ = SIZE_MAX;
  boss_id_ = 0;
  for (const auto& [index, id] : bound_) {
    BossFight& o = story_.bosses[index];
    o.seconds = now() - o.at;
    o.won = won;
    o.deaths = fell;  // (of the fight, which is one)
    if (won) o.left = 0.0f;
  }
  bound_.clear();
}

// Who did how much so far. (With every tick, as a creature that falls forgets it at once.)
void Raiders::note_damage() {
  const auto note = [&](std::size_t index, EntityId id) {
    const MobEntity* who = zone_->find_mob(id);
    if (!who || !who->alive()) return;
    BossFight& b = story_.bosses[index];
    b.left = frac(who->hp, who->stats.max_hp);
    for (const auto& [cid, dmg] : who->damage_by)
      for (const auto& r : who_)
        if (r.char_id == cid) b.damage[r.name + " " + r.class_id] = dmg;
  };
  if (boss_ != SIZE_MAX) note(boss_, boss_id_);
  for (const auto& [index, id] : bound_) note(index, id);
}

// What the raid does next.
void Raiders::direct() {
  const auto living = std::count_if(who_.begin(), who_.end(), [](const Raider& r) { return !r.me->dead; });
  // The named one they are at.
  if (boss_ != SIZE_MAX) {
    const MobEntity* m = zone_->find_mob(boss_id_);
    // Whoever is bound to it is in the same fight, and has a place of their own in the report.
    for (const MobEntity* o : foes_)
      if (m && o->id != boss_id_ && std::any_of(o->def->specials.begin(), o->def->specials.end(), [&](const MobSpecial& s) { return s.type == MobSpecialType::Bond && s.mob == m->def->id; }) &&
          std::none_of(bound_.begin(), bound_.end(), [&](const auto& x) { return x.second == o->id; })) {
        bound_.emplace_back(story_.bosses.size(), o->id);
        story_.bosses.push_back({o->def->id, now(), 0.0, false, 1.0f, 0, {}});
      }
    if (m && m->down_until != 0) quiet_since_ = now();  // (it is not over)
    if (!m || !m->alive()) end_boss(true);
    else if (foes_.empty() && now() - quiet_since_ > 3.0) end_boss(false);
  } else {
    for (const MobEntity* m : foes_)
      if (m->def->named && boss_ == SIZE_MAX) begin_boss(*m);
  }
  if (living == 0) {
    end_boss(false);
    over_ = true;
    const int room = at_room_ < way_.size() ? static_cast<int>(at_room_) : story_.rooms;
    std::string by;
    for (const MobEntity* m : foes_)
      if (by.find(m->def->id) == std::string::npos) by += " " + m->def->id;
    story_.why = "all dead in room " + std::to_string(room + 1) + " of " + std::to_string(story_.rooms) + " against" + by;
    say(story_.why);
    return;
  }
  // Two that fall together: whether they did. What wears a tank down: how far it got.
  std::set<EntityId> down;
  zone_->for_each_mob([&](const MobEntity& m) {
    if (m.down_until != 0) down.insert(m.id);
    else if (down_.contains(m.id)) ++story_.notes[m.def->name + (m.alive() ? " got up again" : " fell with the other")];
  });
  down_ = std::move(down);
  for (const auto& r : who_) story_.most_worn = std::max(story_.most_worn, worn(r));
  if (!foes_.empty()) quiet_since_ = now();
  const auto turn = [&](Phase p) {
    if (phase_ == p) return;
    phase_ = p;
    phase_since_ = now();
  };
  Raider& lead = *first_tank();
  // Whom everybody is at: the same one until it falls; what guards a boss comes before the boss itself.
  const MobEntity* k = mob(kill_);
  const auto asleep = [&](const MobEntity& m) { return (control_bits(m.buffs) & kControlMez) != 0; };
  if (!k || std::find(foes_.begin(), foes_.end(), k) == foes_.end() || (asleep(*k) && foes_.size() > 1) || (k->def->boss && foes_.size() > 1)) {  // (of two bosses, the one with more left: they have to fall together)
    const MobEntity* best = nullptr;
    const auto rank = [&](const MobEntity& m) { return (asleep(m) ? 1000.0f : 0.0f) + (m.def->boss ? 500.0f - 400.0f * frac(m.hp, m.stats.max_hp) + (m.id == kill_ ? -8.0f : 0.0f) : 0.0f) + (is_tank(m.threat.top()) ? 0.0f : 100.0f) + frac(m.hp, m.stats.max_hp) * 50.0f + horizontal_distance(m.pos, lead.me->pos); };
    for (const MobEntity* m : foes_)
      if (!best || rank(*m) < rank(*best)) best = m;
    kill_ = best ? best->id : 0;
  }
  if (!foes_.empty()) return turn(Phase::Fight);
  if (phase_ == Phase::Fight) {
    if (now() - quiet_since_ < 1.5) return;
    ++story_.kills;
    say("quiet again, " + std::to_string(living) + " of " + std::to_string(who_.size()) + " standing");
    turn(Phase::Gather);
  }
  const auto& spawns = content_.find_zone(opt_.zone)->spawns;
  const auto dead_boss = [&] {  // the one in the last room, not one of those on the way
    return std::any_of(story_.bosses.begin(), story_.bosses.end(), [&](const BossFight& b) {
      return b.won && content_.find_mob(b.mob)->boss && std::any_of(spawns.begin(), spawns.end(), [&](const MobSpawn& s) { return s.room == "boss" && s.mob == b.mob; });
    });
  };
  if (phase_ == Phase::Gather) {
    if (at_room_ >= way_.size()) {
      over_ = true;
      story_.done = dead_boss();
      if (!story_.done) story_.why = "nobody was in the last room";
      return;
    }
    std::string waits;
    for (const auto& r : who_) {
      const PlayerEntity& p = *r.me;
      if (p.dead) waits = r.name + " is dead";
      else if (horizontal_distance(p.pos, lead.me->pos) > 16.0f) waits = r.name + " is behind";
      else if (frac(p.hp, p.stats.max_hp) < 0.9f) waits = r.name + " is hurt";
      else if (r.role != Role::Melee && r.role != Role::Tank && frac(p.mana, p.stats.max_mana) < 0.9f) waits = r.name + " rests";
      else if (p.cast.casting() && !p.cast.ability->song) waits = r.name + " casts";
      if (!waits.empty()) break;
    }
    if (!waits.empty() && now() - phase_since_ < kLongestRest) return;
    if (!waits.empty()) ++story_.notes["went on although " + waits.substr(waits.find(' ') + 1)];
    turn(Phase::Advance);
  }
  // Something near and in sight: it is fetched, and what stands by a boss before the boss.
  const MobEntity* next = nullptr;
  const auto off = [&](const MobEntity& m) { return horizontal_distance(m.pos, lead.me->pos) + (m.def->boss ? 30.0f : 0.0f); };
  zone_->for_each_mob([&](const MobEntity& m) {
    if (!hostile(m) || m.def->aggro_radius <= 0.0f || horizontal_distance(m.pos, lead.me->pos) > kPullFrom || !sees(lead, m.pos)) return;
    if (!next || off(m) < off(*next)) next = &m;
  });
  if (phase_ == Phase::Pull) {
    const MobEntity* prey = mob(prey_);
    if (!prey || !hostile(*prey) || now() - phase_since_ > 45.0) turn(Phase::Advance);
    return;
  }
  if (next) {
    prey_ = next->id;
    camp_ = next->def->boss ? next->pos : lead.me->pos;
    say("fetches " + next->def->id + " at " + std::to_string(static_cast<int>(horizontal_distance(next->pos, lead.me->pos))) + " m");
    return turn(Phase::Pull);
  }
  const DungeonLayout& d = *zone_->def().layout;
  const Vec3 to = d.room_center(way_[at_room_]);
  const auto straggles = std::any_of(who_.begin(), who_.end(), [&](const Raider& r) { return !r.me->dead && horizontal_distance(r.me->pos, lead.me->pos) > 22.0f; });
  if (straggles) return halt(lead);
  if (go(lead, to, 2.5f)) {
    ++story_.cleared;
    say("room " + std::to_string(at_room_ + 1) + " of " + std::to_string(way_.size()) + " is clear");
    ++at_room_;
    turn(Phase::Gather);
  } else if (lead.stuck > 8) {
    lead.stuck = 0;
    ++story_.notes["the first tank cannot get through"];
  }
}

// ---------------------------------------------------------------- walking

void Raiders::halt(Raider& r) {
  r.walking = false;
  r.path.clear();
  r.path_at = 0;
}

void Raiders::face(Raider& r, const Vec3& at) {
  const float dx = at.x - r.me->pos.x, dz = at.z - r.me->pos.z;
  if (dx * dx + dz * dz > 0.01f) r.yaw = std::atan2(-dx, -dz);
}

bool Raiders::sees(const Raider& r, const Vec3& at) const { return zone_->nav().empty() || zone_->nav().line_walkable(r.me->pos, at); }

bool Raiders::go(Raider& r, const Vec3& to, float within) {
  if (horizontal_distance(r.me->pos, to) <= within) {
    halt(r);
    return true;
  }
  if (r.pinned) return halt(r), false;
  if (!r.walking) r.watched = r.me->pos, r.watched_at = now();
  r.walking = true;
  r.goal = to;
  r.within = within;
  return false;
}

void Raiders::drive(Raider& r) {
  const PlayerEntity& p = *r.me;
  float dx = 0.0f, dz = 0.0f;
  const bool held = p.dead || p.stunned_until > zone_->now() || (control_bits(p.buffs) & (kControlRoot | kControlMez | kControlFear)) != 0;
  if (r.walking && !p.cast.casting() && !held) {
    if (horizontal_distance(p.pos, r.goal) <= r.within) {
      halt(r);
    } else if (now() < r.sidestep_until) {
      const Vec3 f = forward_of(r.yaw);
      dx = f.x, dz = f.z;
    } else {
      if (r.path_at >= r.path.size() || (horizontal_distance(r.planned_for, r.goal) > 1.0f && now() - r.planned_at > 0.4)) {
        r.path.clear();
        r.path_at = 0;
        r.planned_for = r.goal;
        r.planned_at = now();
        const NavGrid& nav = zone_->nav();
        if (nav.empty() || nav.line_walkable(p.pos, r.goal) || !nav.find_path(p.pos, r.goal, r.path, 20000)) r.path.assign(1, r.goal);
      }
      while (r.path_at < r.path.size() && horizontal_distance(p.pos, r.path[r.path_at]) < (r.path_at + 1 == r.path.size() ? 0.2f : 0.8f)) ++r.path_at;
      if (r.path_at < r.path.size()) {
        dx = r.path[r.path_at].x - p.pos.x;
        dz = r.path[r.path_at].z - p.pos.z;
        const float d = std::hypot(dx, dz);
        const float pace = content_.rules.movement.run_speed * move_speed_multiplier(p.buffs) * 0.05f;
        const float k = d > 0.001f ? std::min(1.0f, d / std::max(pace, 0.01f)) / d : 0.0f;
        dx *= k, dz *= k;
        r.yaw = std::atan2(-dx, -dz);
      }
      if (now() - r.watched_at >= 2.0) {
        if (horizontal_distance(r.watched, p.pos) < 0.8f) {
          static constexpr float kTurns[] = {1.57f, -1.57f, 3.14f, 0.8f, -0.8f, 2.4f, -2.4f};
          r.yaw += kTurns[static_cast<std::size_t>(++r.stuck) % std::size(kTurns)];
          r.sidestep_until = now() + 0.4 + 0.2 * (r.stuck % 4);
          r.path.clear();
          r.path_at = 0;
        } else {
          r.stuck = 0;
        }
        r.watched = p.pos;
        r.watched_at = now();
      }
    }
  }
  proto::MoveInput m;
  m.seq = ++r.seq;
  m.move_x = dx;
  m.move_z = dz;
  m.yaw = r.yaw;
  m.pred_x = p.pos.x;
  m.pred_y = p.pos.y;
  m.pred_z = p.pos.z;
  send(r, m);
}

RaidStory play_raid(const Content& c, const RaidOptions& opt) {
  RaidStory s;
  World w(c, opt.seed, static_cast<std::uint32_t>(opt.size) + 8);
  Raiders raid(w, s, opt);
  if (!raid.muster(s.why)) return s;
  while (!raid.over() && w.now() < opt.hours * 3600.0) {
    w.tick();
    raid.step();
  }
  if (!raid.over()) raid.give_up("out of time");
  return s;
}

nlohmann::json to_json(const RaidStory& s) {
  nlohmann::json j = {{"zone", s.zone}, {"why", s.why}, {"size", s.size}, {"level", s.level}, {"done", s.done}, {"seconds", s.seconds}, {"rooms", s.rooms}, {"cleared", s.cleared}, {"fights", s.kills}, {"deaths", s.deaths},
                      {"most_worn", s.most_worn}, {"killed_by", s.killed_by}, {"notes", s.notes}, {"bosses", nlohmann::json::array()}};
  for (const auto& b : s.bosses) j["bosses"].push_back({{"mob", b.mob}, {"at", b.at}, {"seconds", b.seconds}, {"won", b.won}, {"left", b.left}, {"deaths", b.deaths}, {"damage", b.damage}});
  return j;
}

}  // namespace ef::playthrough
