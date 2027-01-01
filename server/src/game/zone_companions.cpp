// Phase 62: hired companions in the world: the recruiter's window, who of a player's companions has a place at their side,
// how one fights (it keeps up, holds what attacks the others, heals, casts and shoots, and steps out of strikes), orders,
// and the owner's companion window. The rules are in companions.hpp. A companion is a mob its player owns, as a pet is
// (MobEntity::owner), with `companion` set; a player may have both.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

#include "game/zone.hpp"

namespace ef::game {

namespace {

constexpr float kStepMargin = 0.7f;    // it keeps this clear of a strike's edge
constexpr float kStepMost = 32.0f;     // and looks this far for somewhere to stand
constexpr float kLookSeconds = 0.5f;   // how often it looks about for something to do
constexpr float kFollowBreak = 5.0f;   // follows once its player is this far off ...
constexpr float kFollowNear = 1.0f;    // ... up to this near its place beside them
constexpr float kTopUp = 0.97f;        // a heal under way is let go when its target has this much again

std::uint8_t pct(int hp, int max_hp) {
  if (max_hp <= 0 || hp <= 0) return 0;
  return static_cast<std::uint8_t>(std::clamp((hp * 100 + max_hp - 1) / max_hp, 1, 100));
}

std::uint64_t mix(std::uint64_t h, std::uint64_t v) { return (h ^ v) * 0x100000001B3ULL; }

std::string put(std::string line, const std::string& hole, const std::string& with) {
  if (const auto at = line.find(hole); at != std::string::npos) line.replace(at, hole.size(), with);
  return line;
}

std::string span_of(float seconds) {
  const int minutes = std::max(1, static_cast<int>(std::lround(seconds / 60.0f)));
  if (minutes == 1) return "a minute";
  return std::to_string(minutes) + " minutes";
}

// The share of its mana a companion has (1 = whole, or it has none to use).
float companion_mana(const MobEntity& m) {
  if (!m.companion || m.companion->body.max_mana <= 0) return 1.0f;
  return std::clamp(static_cast<float>(m.companion->mana) / static_cast<float>(m.companion->body.max_mana), 0.0f, 1.0f);
}

// One paid for earlier, as it was when saved.
HiredCompanion from_saved(const SavedCompanion& s, const CompanionDef& def, const CompanionKindDef& kind, const CompanionRules& rules) {
  HiredCompanion h;
  h.def = &def;
  h.kind = &kind;
  h.seconds_left = s.seconds_left;
  h.away_seconds = s.away_seconds;
  h.hp = s.hp;
  h.mana = s.mana;
  h.mode = s.mode == CompanionMode::Hold ? CompanionMode::Follow : s.mode;  // (the spot it held is in another place)
  h.warned = s.seconds_left <= rules.warn_seconds;
  return h;
}

}  // namespace

// ---------------------------------------------------------------- hiring

void Zone::companion_say(PlayerEntity& p, const HiredCompanion& h, CompanionLine line, ZoneSink& sink, const std::string& hole, const std::string& with) {
  const auto& lines = content_.companions.lines[static_cast<std::size_t>(line)];
  if (lines.empty()) return;
  std::string text = lines[static_cast<std::size_t>(rng_.range(0, static_cast<int>(lines.size()) - 1))];
  if (!hole.empty()) text = put(text, hole, with);
  if (!text.empty()) text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));  // ("a boar? Gladly." starts a sentence)
  send(sink, p, proto::ChatMessage{kChatSay, h.def->name, text, h.entity});
}

void Zone::recruiter_open(EntityId player, EntityId npc, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return;
  if (p->dead) return send(sink, *p, proto::ChatMessage{kChatSystem, "", "You are dead."});
  const NpcEntity* n = npc_in_reach(*p, npc, "recruiter");
  if (!n) return send(sink, *p, proto::ChatMessage{kChatSystem, "", "There is nobody for hire within reach."});
  if (npc_refuses(*p, *n, sink)) return;
  advance_at_npc(*p, *n, sink);
  send_offers(*p, *n, sink);
}

void Zone::send_offers(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink) {
  const CompanionContent& cc = content_.companions;
  proto::CompanionOffers o;
  o.npc_id = n.id;
  o.title = n.def->name;
  o.text = n.def->greeting;
  o.fee = static_cast<std::uint32_t>(std::min<std::uint64_t>(companion_fee(cc.rules, p.level), 0xFFFFFFFFu));
  o.seconds = static_cast<std::uint32_t>(std::lround(cc.rules.contract_seconds));
  o.hired = static_cast<std::uint8_t>(p.companions.size());
  o.most = static_cast<std::uint8_t>(cc.rules.max_hired);
  o.min_level = static_cast<std::uint8_t>(cc.rules.min_level);
  for (const auto& d : cc.people) {
    const CompanionKindDef* k = cc.find_kind(d.kind);
    if (d.zone != def_.id || !k || o.people.size() >= 16) continue;
    o.people.push_back({d.id, d.name, k->name, k->description, static_cast<std::uint8_t>(k->role), d.text, find_hired(p, d.id) != nullptr,
                        static_cast<std::uint32_t>(std::min<std::uint64_t>(companion_asks(p, d.id), 0xFFFFFFFFu))});
  }
  send(sink, p, o);
}

HiredCompanion* Zone::find_hired(PlayerEntity& p, std::string_view person) {
  const auto it = std::find_if(p.companions.begin(), p.companions.end(), [&](const HiredCompanion& h) { return h.def->id == person; });
  return it == p.companions.end() ? nullptr : &*it;
}

void Zone::companion_hire(EntityId player, EntityId npc, std::string_view person, ZoneSink& sink) {
  PlayerEntity* pp = find(player);
  if (!pp) return;
  PlayerEntity& p = *pp;
  const auto say = [&](const std::string& text) { send(sink, p, proto::ChatMessage{kChatSystem, "", text}); };
  const CompanionContent& cc = content_.companions;
  if (p.dead) return say("You are dead.");
  if (p.transferring) return;
  if (p.trade != 0) return say("You cannot hire anyone while trading.");
  const NpcEntity* n = npc_in_reach(p, npc, "recruiter");
  if (!n) return say("You are too far away.");
  if (npc_refuses(p, *n, sink)) return;
  const CompanionDef* d = cc.find(person);
  if (!d || d->zone != def_.id || !cc.find_kind(d->kind)) return say("Nobody here goes by that name.");
  if (p.level < cc.rules.min_level) return say("Come back at level " + std::to_string(cc.rules.min_level) + ": nobody signs on with a beginner.");
  if (find_hired(p, d->id)) return say(d->name + " is already with you.");
  if (static_cast<int>(p.companions.size()) >= cc.rules.max_hired) return say("You already have as many companions as you can keep.");
  // Paid for already, and kept in the save when there was no room for them (restore_companions)?
  const auto kept = std::find_if(p.companions_kept.begin(), p.companions_kept.end(), [&](const SavedCompanion& s) { return s.id == d->id; });
  if (kept == p.companions_kept.end() && p.companions.size() + p.companions_kept.size() >= kMostSavedCompanions) return say("You have paid as many people as you can keep track of.");
  const std::uint64_t fee = kept != p.companions_kept.end() ? 0 : companion_asks(p, d->id);
  if (p.coin < fee) return say(d->name + " asks " + format_coin(fee) + ", which you do not have.");
  p.coin -= fee;
  p.save_dirty = p.inv_dirty = true;
  HiredCompanion h;
  h.def = d;
  h.kind = cc.find_kind(d->kind);
  h.seconds_left = cc.rules.contract_seconds;
  if (kept != p.companions_kept.end()) {
    h = from_saved(*kept, *d, *h.kind, cc.rules);
    p.companions_kept.erase(kept);
    say(d->name + " still owes you some time, and joins you again.");
  } else {
    say("You pay " + format_coin(fee) + ", and " + d->name + " joins you.");
    count_deed(p, tally::kHire);  // Phase 63
  }
  p.companions.push_back(std::move(h));
  quest_settle_acts(p, sink);  // Phase 78
  dress_bonds(p);
  tick_companions(p, 0.0f, sink);
  const HiredCompanion& now = p.companions.back();
  send(sink, p, proto::ChatMessage{kChatSay, d->name, d->greeting, now.entity});
  if (now.entity == 0) say(d->name + " will be at your side when there is room in your group.");
  send_offers(p, *n, sink);
  send_companions(p, sink, true);
}

// ---------------------------------------------------------------- coming and going

std::vector<SavedCompanion> Zone::saved_companions(const PlayerEntity& p) const {
  std::vector<SavedCompanion> out;
  for (const auto& h : p.companions) {
    const auto it = h.entity != 0 ? mobs_.find(h.entity) : mobs_.end();
    const float hp = it != mobs_.end() && it->second.alive() ? static_cast<float>(it->second.hp) / static_cast<float>(std::max(1, it->second.stats.max_hp)) : h.hp;
    const float mana = it != mobs_.end() && it->second.alive() ? companion_mana(it->second) : h.mana;
    out.push_back({h.def->id, h.seconds_left, h.away_seconds, hp, h.mode, mana});
  }
  out.insert(out.end(), p.companions_kept.begin(), p.companions_kept.end());
  return out;
}

void Zone::restore_companions(PlayerEntity& p, const std::string& saved) {
  for (const auto& s : companions_from_json(saved)) {
    const CompanionDef* d = content_.companions.find(s.id);
    const CompanionKindDef* k = d ? content_.companions.find_kind(d->kind) : nullptr;
    if (find_hired(p, s.id)) continue;
    if (!k || static_cast<int>(p.companions.size()) >= content_.companions.rules.max_hired) {
      p.companions_kept.push_back(s);  // (someone since taken off the list, or a lower limit: what was paid for is not lost)
      continue;
    }
    p.companions.push_back(from_saved(s, *d, *k, content_.companions.rules));
  }
  dress_bonds(p);
}

void Zone::dress_companion(MobEntity& m, const HiredCompanion& h, int level) {
  auto c = std::make_shared<Companion>();
  if (m.companion) *c = *m.companion;  // (its player gained a level: the rest goes on)
  c->def = h.def;
  c->kind = h.kind;
  const float mana = c->body.max_mana > 0 ? static_cast<float>(c->mana) / static_cast<float>(c->body.max_mana) : 1.0f;
  c->body = companion_body(content_, *h.def, *h.kind, level, h.keepsake);
  c->mana = static_cast<int>(std::lround(mana * static_cast<float>(c->body.max_mana)));
  MobDef md;
  md.id = h.def->id;
  md.name = h.def->name;
  md.level = c->body.level;
  md.model = h.def->race;
  md.attack_delay = c->body.attack_delay;
  md.run_speed = rules_.movement.run_speed;
  md.aggro_radius = 0.0f;
  md.assist = false;
  md.faction = "pet";
  md.leash_radius = 1.0e6f;
  md.respawn_seconds = 1.0f;
  md.charm_immune = true;
  md.resists = c->body.resists;
  md.collision_radius = kPlayerRadius;
  m.owned_def = std::make_shared<const MobDef>(std::move(md));
  m.def = m.owned_def.get();
  m.stats.max_hp = c->body.max_hp;
  m.stats.hit = {c->body.hit_min, c->body.hit_max};
  m.stats.ac = c->body.ac;
  m.stats.offense = c->body.offense;
  m.stats.defense = c->body.defense;
  m.stats.avoid_skill = c->body.avoid;
  m.companion = std::move(c);
  m.changed_tick = tick_;
}

Vec3 Zone::companion_spot(const PlayerEntity& p, std::size_t place) const {
  // Beside and a little behind: left, right, behind.
  static constexpr std::array<std::pair<float, float>, 3> kPlaces{{{-2.4f, 1.6f}, {2.4f, 1.6f}, {0.0f, 3.2f}}};
  const auto& [right, back] = kPlaces[place % kPlaces.size()];
  const Vec3 f = forward_of(p.yaw);
  Vec3 at{p.pos.x - f.z * right - f.x * back, p.pos.y, p.pos.z + f.x * right - f.z * back};
  if (!collision_.segment_clear(p.pos, at) || (!nav_.empty() && !nav_.walkable(at.x, at.z))) at = p.pos;
  return at;
}

void Zone::call_companion(PlayerEntity& p, HiredCompanion& h, std::size_t place) {
  MobDef md;  // (dress_companion puts the real one in its stead)
  md.id = h.def->id;
  md.name = h.def->name;
  const EntityId id = spawn_mob(md, companion_spot(p, place));
  MobEntity* m = find_mob(id);
  if (!m) return;
  m->owner = p.id;
  m->owner_char = p.char_id;
  m->yaw = p.yaw;
  m->guard_pos = m->pos;
  dress_companion(*m, h, p.level);
  m->hp = std::clamp(static_cast<int>(std::lround(static_cast<float>(m->stats.max_hp) * h.hp)), 1, m->stats.max_hp);
  m->companion->mana = static_cast<int>(std::lround(static_cast<float>(m->companion->body.max_mana) * h.mana));
  m->companion->cooldowns = h.cooldowns;
  if (h.mode == CompanionMode::Hold) h.mode = CompanionMode::Follow;
  h.entity = id;
}

void Zone::send_away(HiredCompanion& h, ZoneSink& sink) {
  if (h.entity == 0) return;
  if (MobEntity* m = find_mob(h.entity); m && m->alive()) {
    h.hp = static_cast<float>(m->hp) / static_cast<float>(std::max(1, m->stats.max_hp));
    h.mana = companion_mana(*m);
    if (m->companion) h.cooldowns = m->companion->cooldowns;
    remove_pet_entity(*m, sink);
  }
  h.entity = 0;
}

void Zone::companion_falls(MobEntity& m, ZoneSink& sink) {
  combat_event(m.pos, 0, m.id, CombatKind::PetDeath, 0, "", sink);
  for (auto& [id, foe] : mobs_)  // Phase 84: whoever was in that fight (their hirer may send them off before it ends)
    if (foe.threat.contains(m.id) || std::find(foe.hurt_hired.begin(), foe.hurt_hired.end(), m.id) != foe.hurt_hired.end()) foe.note(m.owner_char, MobEntity::kMateFell);
  if (PlayerEntity* p = find(m.owner))
    if (HiredCompanion* h = find_hired(*p, m.companion->def->id)) {
      h->entity = 0;
      h->hp = 0.5f;
      h->mana = std::max(0.5f, companion_mana(m));  // (it has rested, too)
      h->cooldowns.clear();
      h->away_seconds = content_.companions.rules.recover_seconds;
      p->save_dirty = true;
      combat_text(*p, h->def->name + " has fallen, and will be back when the fight is over and the wounds are bound.", sink);
      for (PlayerEntity* o : group_here(*p, m.pos, content_.social.group_xp_range, false))
        if (o->id != p->id) combat_text(*o, h->def->name + " has fallen.", sink);
    }
  remove_pet_entity(m, sink);
}

int Zone::companion_room(const PlayerEntity& p) {
  if (def_.raid || raid_of(p)) return 0;  // Phase 15: a raid is for players
  const Group* g = group_of(p);
  std::vector<int> wants;
  std::size_t mine = 0;
  const auto count = [](const PlayerEntity& o) {
    return static_cast<int>(std::count_if(o.companions.begin(), o.companions.end(), [](const HiredCompanion& h) { return h.away_seconds <= 0.0f; }));
  };
  if (g) {
    for (const auto& mem : g->members) {
      const PlayerEntity* o = mem.char_id == p.char_id ? &p : find_by_char(mem.char_id);
      if (!o || o->transferring) continue;
      if (o == &p) mine = wants.size();
      wants.push_back(count(*o));
    }
  } else {
    wants.push_back(count(p));
  }
  if (wants.empty()) return 0;
  return companion_places(g ? static_cast<int>(g->members.size()) : 1, content_.social.group_max, wants)[mine];
}

// Once a second for each player who has any (and at once when something changed).
void Zone::tick_companions(PlayerEntity& p, float seconds, ZoneSink& sink) {
  if (p.companions.empty() || p.transferring) return;
  const CompanionRules& R = content_.companions.rules;
  const auto say = [&](const std::string& text) { send(sink, p, proto::ChatMessage{kChatSystem, "", text}); };
  const bool fighting = in_combat(p);
  for (auto it = p.companions.begin(); it != p.companions.end();) {
    HiredCompanion& h = *it;
    const MobEntity* m = h.entity != 0 ? find_mob(h.entity) : nullptr;
    if (!m || !m->alive()) h.entity = 0;
    if (h.away_seconds > 0.0f && !fighting && !p.dead) {
      h.away_seconds = std::max(0.0f, h.away_seconds - seconds);
      if (h.away_seconds <= 0.0f) h.returning = true;
    }
    if (h.entity != 0) h.seconds_left = std::max(0.0f, h.seconds_left - seconds);
    if (!h.warned && h.seconds_left <= R.warn_seconds && h.entity != 0) {
      h.warned = true;
      companion_say(p, h, CompanionLine::Warn, sink, "{time}", span_of(h.seconds_left));
    }
    if (h.seconds_left <= 0.0f && !fighting) {  // (nobody walks off in the middle of a fight)
      companion_say(p, h, CompanionLine::Farewell, sink);
      say(h.def->name + "'s time with you is over.");
      send_away(h, sink);
      const std::string who = h.def->id;
      it = p.companions.erase(it);
      companions_left(p, who);
      p.save_dirty = true;
      continue;
    }
    ++it;
  }
  const int room = companion_room(p);
  int here = 0;
  for (std::size_t i = 0; i < p.companions.size(); ++i) {
    HiredCompanion& h = p.companions[i];
    if (h.away_seconds > 0.0f) continue;
    if (here < room) {
      ++here;
      if (h.entity == 0 && !p.dead) {
        call_companion(p, h, i);
        if (h.returning) companion_say(p, h, CompanionLine::Back, sink);
        else if (h.aside) say(h.def->name + " is at your side again.");
        h.returning = h.aside = false;
      }
    } else if (!h.aside) {
      h.aside = true;
      send_away(h, sink);
      say(h.def->name + (def_.raid ? " waits outside: this is no place for hired hands." : raid_of(p) ? " steps aside: a raid is no place for hired hands." : " steps aside: there is no room in your group."));
    }
    // As strong as whoever hired it.
    if (MobEntity* m = h.entity != 0 ? find_mob(h.entity) : nullptr; m && m->companion && m->companion->body.level != std::clamp(p.level, 1, rules_.max_level)) {
      const float hp = static_cast<float>(m->hp) / static_cast<float>(std::max(1, m->stats.max_hp));
      dress_companion(*m, h, p.level);
      m->hp = std::clamp(static_cast<int>(std::lround(static_cast<float>(m->stats.max_hp) * hp)), 1, m->stats.max_hp);
      respawn_spot_watchers(m->id, sink);
    }
  }
  if (seconds > 0.0f) companions_talk(p, seconds, sink);
}

// ---------------------------------------------------------------- a word on the road (Phase 64)

void Zone::companions_hush(PlayerEntity& p) {
  const CompanionRules& R = content_.companions.rules;
  p.companion_talk.now = nullptr;
  p.companion_talk.wait = R.talk_min + static_cast<float>(rng_.uniform()) * (R.talk_max - R.talk_min);
}

void Zone::companions_left(PlayerEntity& p, const std::string& person) {
  const CompanionTalk& t = p.companion_talk;
  if (t.now && std::find(t.who.begin(), t.who.end(), person) != t.who.end()) companions_hush(p);
}

// Two of a player's companions, by their side and with no fight on, talk now and then: one opens, the other answers.
// A fight, or either of them going, ends it. Everyone near hears it, as they do the townsfolk's talk.
void Zone::companions_talk(PlayerEntity& p, float seconds, ZoneSink& sink) {
  constexpr float kTogether = 14.0f;  // both this near their player
  constexpr std::size_t kRemembers = 12;
  const CompanionContent& cc = content_.companions;
  CompanionTalk& t = p.companion_talk;
  const auto rest = [&] { companions_hush(p); };
  if (cc.talk.empty() || p.companions.size() < 2) return;
  if (t.wait <= 0.0f && !t.now) rest();
  t.wait -= seconds;
  if (t.wait > 0.0f && !(t.now && in_combat(p))) return;
  std::vector<const HiredCompanion*> here;
  if (!in_combat(p) && !p.dead)
    for (const auto& h : p.companions)
      if (const MobEntity* m = h.entity != 0 ? find_mob(h.entity) : nullptr; m && m->alive() && horizontal_distance(m->pos, p.pos) <= kTogether) here.push_back(&h);
  if (!t.now) {
    if (here.size() < 2) {
      t.wait = 5.0f;  // (not the moment: look again shortly)
      return;
    }
    const auto a = static_cast<std::size_t>(rng_.range(0, static_cast<int>(here.size()) - 1));
    const auto b = (a + 1 + static_cast<std::size_t>(rng_.range(0, static_cast<int>(here.size()) - 2))) % here.size();
    const TalkPlace place = def_.kind == "dungeon" ? TalkPlace::Dungeon : def_.kind == "hub" || def_.kind == "hall" ? TalkPlace::Town : TalkPlace::Wild;
    const auto may = companion_exchanges(cc, *here[a]->def, *here[b]->def, place, night_, t.said);
    if (may.empty()) return rest();
    t.now = may[static_cast<std::size_t>(rng_.range(0, static_cast<int>(may.size()) - 1))];
    t.line = 0;
    t.who = {here[a]->def->id, here[b]->def->id};
    if (t.said.size() >= kRemembers) t.said.erase(t.said.begin());
    t.said.push_back(t.now);
  }
  const auto by_side = [&](const std::string& id) { return std::find_if(here.begin(), here.end(), [&](const HiredCompanion* h) { return h->def->id == id; }); };
  const auto speaker = by_side(t.who[t.line % 2]);
  if (speaker == here.end() || by_side(t.who[(t.line + 1) % 2]) == here.end() || t.line >= t.now->lines.size()) return rest();
  if (const MobEntity* m = find_mob((*speaker)->entity)) say_near(*m, t.now->lines[t.line], sink);
  if (++t.line >= t.now->lines.size()) return rest();
  t.wait = cc.rules.talk_line_seconds;
}

// ---------------------------------------------------------------- whom it stands with

void Zone::add_companions(const PlayerEntity& p, std::vector<EntityId>& out) const {
  for (const auto& h : p.companions)
    if (h.entity != 0)
      if (const auto it = mobs_.find(h.entity); it != mobs_.end() && it->second.alive()) out.push_back(h.entity);
}

int Zone::companions_near(const PlayerEntity& p, const Vec3& where) const {
  return static_cast<int>(std::count_if(p.companions.begin(), p.companions.end(), [&](const HiredCompanion& h) {
    const auto it = h.entity != 0 ? mobs_.find(h.entity) : mobs_.end();
    return it != mobs_.end() && it->second.alive() && horizontal_distance(it->second.pos, where) <= content_.social.group_xp_range;
  }));
}

const Vec3* Zone::aim_at(EntityId id) const {
  if (const PlayerEntity* p = find(id)) return p->dead ? nullptr : &p->pos;
  const auto it = mobs_.find(id);
  return it != mobs_.end() && it->second.alive() && it->second.companion ? &it->second.pos : nullptr;
}

// Phase 68: what a creature held by an ordinary pet aims its spells at: whoever else it hates most, of those it can reach
// and see, or the pet itself when there is nobody. (`target` becomes whom it aims at.)
const Vec3* Zone::aim_past_pet(const MobEntity& m, EntityId& target, float reach) const {
  if (const Vec3* at = aim_at(target)) return at;
  const auto it = mobs_.find(target);
  if (it == mobs_.end() || !it->second.alive() || !it->second.is_pet()) return nullptr;
  const Vec3* best = &it->second.pos;
  double most = -1.0;
  for (const auto& e : m.threat.entries()) {
    const Vec3* at = e.threat > most ? aim_at(e.id) : nullptr;
    if (!at || horizontal_distance(m.pos, *at) > reach || !collision_.segment_clear(m.pos, *at)) continue;
    best = at;
    most = e.threat;
    target = e.id;
  }
  return best;
}

bool Zone::fights_any_of(const MobEntity& m, const std::vector<EntityId>& party) {
  return std::any_of(party.begin(), party.end(), [&](EntityId id) { return m.threat.contains(id); });
}

// Everyone on its player's side here: the players of the group (or raid), their companions and their pets.
void Zone::companion_party(const PlayerEntity& owner, std::vector<EntityId>& out) {
  out.clear();
  for (const PlayerEntity* o : allies_here(owner, owner.pos, rules_.pets.leash_distance, true)) {
    if (!o->dead) out.push_back(o->id);
    add_companions(*o, out);
    if (o->pet != 0) out.push_back(o->pet);
  }
}

double Zone::pet_threat_mult(const MobEntity& pet) const {
  if (pet.companion) return static_cast<double>(pet.companion->kind->threat_mult) * threat_scale(1.0f, stat_total(pet.buffs, BuffStat::ThreatPct));
  return pet.pet_def ? static_cast<double>(pet.pet_def->threat_mult) : 1.0;
}

// ---------------------------------------------------------------- strikes

void Zone::warn_companions(const MobEntity& m) {
  const CompanionRules& R = content_.companions.rules;
  for (auto& [id, o] : mobs_) {
    if (!o.companion || !o.alive() || horizontal_distance(o.pos, m.pos) > def_.interest_radius) continue;
    float wait = R.react_min + static_cast<float>(rng_.uniform()) * (R.react_max - R.react_min);
    if (rng_.chance(R.slow_chance)) wait += R.slow_extra;
    auto& seen = o.companion->seen;
    std::erase_if(seen, [&](const Companion::Seen& s) { return s.mob == m.id; });
    seen.push_back({m.id, m.windup.id, tick_ + ticks(wait)});
    o.companion->clear_spot = false;  // look again where to stand
  }
}

bool Zone::companion_warned(const MobEntity& m, std::uint32_t strike) const {
  return m.companion && std::any_of(m.companion->seen.begin(), m.companion->seen.end(), [&](const Companion::Seen& s) { return s.strike == strike; });
}

// The strikes it has taken in and that have not landed yet.
void Zone::noticed_strikes(MobEntity& m, std::vector<StrikeArea>& out) {
  out.clear();
  auto& seen = m.companion->seen;
  std::erase_if(seen, [&](const Companion::Seen& s) {
    const MobEntity* by = find_mob(s.mob);
    return !by || by->windup.id != s.strike;
  });
  for (const auto& s : seen)
    if (tick_ >= s.notice_tick) {
      const auto& areas = find_mob(s.mob)->windup.areas;
      out.insert(out.end(), areas.begin(), areas.end());
    }
}

// Walks, but never into a strike it has noticed.
void Zone::companion_move(MobEntity& m, const Vec3& to, float speed, float stop, const std::vector<StrikeArea>& strikes) {
  const Vec3 before = m.pos;
  mob_move_toward(m, to, speed, stop);
  if (!strikes.empty() && !strikes_cover(strikes, before.x, before.z, kStepMargin * 0.5f) && strikes_cover(strikes, m.pos.x, m.pos.z, kStepMargin * 0.5f)) m.pos = before;
}

// True while it is on its way out of one (it does nothing else then).
bool Zone::companion_dodge(MobEntity& m, const std::vector<StrikeArea>& strikes, ZoneSink& sink) {
  Companion& c = *m.companion;
  if (strikes.empty() || !strikes_cover(strikes, m.pos.x, m.pos.z, c.clear_spot ? kStepMargin * 0.9f : kStepMargin * 0.5f)) {
    c.clear_spot = false;
    return false;
  }
  if (!c.clear_spot) {
    const auto can_stand = [&](float x, float z) {
      const Bounds b = bounds();
      if (x < b.min_x || x > b.max_x || z < b.min_z || z > b.max_z) return false;
      return (nav_.empty() || nav_.walkable(x, z)) && collision_.segment_clear(m.pos, {x, m.pos.y, z});
    };
    if (!step_out(strikes, m.pos.x, m.pos.z, kStepMargin, kStepMost, can_stand, c.spot.x, c.spot.z)) return false;  // nowhere to go: it stands its ground
    c.clear_spot = true;
  }
  companion_stop_cast(m, sink);
  mob_move_toward(m, c.spot, m.def->run_speed, 0.0f);
  return true;
}

// ---------------------------------------------------------------- casting

void Zone::companion_stop_cast(MobEntity& m, ZoneSink& sink) {
  Companion& c = *m.companion;
  if (!c.casting) return;
  broadcast(m.pos, proto::CastEnd{m.id, c.casting->id, static_cast<std::uint8_t>(CastResult::Interrupted), ""}, sink);
  c.casting = nullptr;
}

bool Zone::companion_ready(const MobEntity& m, const AbilityDef& a) const {
  const Companion& c = *m.companion;
  if (a.gcd && tick_ < c.gcd_until) return false;
  if (a.resource == Resource::Mana && c.mana < a.cost) return false;
  const auto it = std::find_if(c.cooldowns.begin(), c.cooldowns.end(), [&](const auto& e) { return e.first == &a; });
  return it == c.cooldowns.end() || tick_ >= it->second;
}

void Zone::companion_pay(MobEntity& m, const AbilityDef& a) {
  Companion& c = *m.companion;
  if (a.resource == Resource::Mana) c.mana = std::max(0, c.mana - a.cost);
  if (a.gcd) c.gcd_until = tick_ + ticks(rules_.combat.gcd_seconds);
  if (a.cooldown <= 0.0f) return;
  std::erase_if(c.cooldowns, [&](const auto& e) { return e.first == &a; });
  c.cooldowns.emplace_back(&a, tick_ + ticks(a.cooldown));
}

void Zone::companion_cast(MobEntity& m, const AbilityDef& a, EntityId target, ZoneSink& sink) {
  Companion& c = *m.companion;
  if (a.cast_time <= 0.0f) {
    companion_pay(m, a);
    companion_land(m, a, target, sink);
    return;
  }
  const std::uint32_t t = std::max<std::uint32_t>(1, ticks(a.cast_time));
  c.casting = &a;
  c.cast_at = target;
  c.cast_done = tick_ + t;
  Vec3 at;
  if (target != m.id && foe_position(target, at)) m.yaw = std::atan2(-(at.x - m.pos.x), -(at.z - m.pos.z));
  m.changed_tick = tick_;
  broadcast(m.pos, proto::CastStart{m.id, target, a.id, a.name, static_cast<std::uint32_t>(std::lround(static_cast<float>(t) * dt_ * 1000.0f)), static_cast<std::uint8_t>(a.resist)}, sink);
}

// Goes on with the cast under way; true while there is one.
bool Zone::companion_casting(MobEntity& m, ZoneSink& sink) {
  Companion& c = *m.companion;
  if (!c.casting) return false;
  const AbilityDef& a = *c.casting;
  Vec3 at;
  bool on = foe_position(c.cast_at, at) && horizontal_distance(m.pos, at) <= a.range * rules_.spells.range_slack;
  if (a.has(EffectType::Heal)) on = on && health_of(c.cast_at) < kTopUp;
  else on = on && hostile_mob(c.cast_at) != nullptr;
  if (!on) {
    companion_stop_cast(m, sink);
    return false;
  }
  if (tick_ < c.cast_done) return true;
  const EntityId target = c.cast_at;
  c.casting = nullptr;
  companion_pay(m, a);
  broadcast(m.pos, proto::CastEnd{m.id, a.id, static_cast<std::uint8_t>(CastResult::Completed), ""}, sink);
  if (collision_.segment_clear(m.pos, at)) companion_land(m, a, target, sink);
  return true;
}

// The share of its health a player, companion or pet has (1 = whole, or not there to be healed).
float Zone::health_of(EntityId id) const {
  if (const PlayerEntity* p = find(id)) return p->dead ? 1.0f : static_cast<float>(p->hp) / static_cast<float>(std::max(1, p->stats.max_hp));
  if (const auto it = mobs_.find(id); it != mobs_.end() && it->second.alive()) return static_cast<float>(it->second.hp) / static_cast<float>(std::max(1, it->second.stats.max_hp));
  return 1.0f;
}

void Zone::companion_land(MobEntity& m, const AbilityDef& a, EntityId target, ZoneSink& sink) {
  const Companion& c = *m.companion;
  const int L = c.body.level;
  PlayerEntity* owner = find(m.owner);
  if (!owner) return;
  if (a.has(EffectType::Heal)) {
    int amount = 0;
    for (const auto& e : a.effects)
      if (e.type == EffectType::Heal) amount += roll_spread(effect_amount(e, L), rules_.spells.damage_spread, rng_);
    amount = static_cast<int>(std::lround(static_cast<float>(amount) * c.body.heal_mult));
    int healed = 0;
    if (PlayerEntity* t = find(target); t && !t->dead) {
      healed = std::clamp(t->stats.max_hp - t->hp, 0, amount);
      t->hp += healed;
      t->changed_tick = tick_;
      event_note_healed(*owner, t->event_hurt, healed);  // Phase 65
      combat_event(t->pos, m.id, target, CombatKind::Heal, static_cast<std::uint32_t>(healed), a.name, sink, a.resist);
    } else if (MobEntity* o = find_mob(target); o && o->alive() && o->is_pet()) {
      healed = std::clamp(o->stats.max_hp - o->hp, 0, amount);
      o->hp += healed;
      o->changed_tick = tick_;
      event_note_healed(*owner, o->event_hurt, healed);
      combat_event(o->pos, m.id, target, CombatKind::Heal, static_cast<std::uint32_t>(healed), a.name, sink, a.resist);
    }
    if (healed > 0) note_mended(*owner, m.pos, target, MobEntity::kMateMended);  // Phase 80
    // Whatever is fighting the healed one is as angry as at any healer.
    std::vector<EntityId> engaged;
    scratch_scan_.clear();
    grid_.query(m.pos.x, m.pos.z, rules_.spells.heal_aggro_radius, scratch_scan_);
    for (const EntityId id : scratch_scan_)
      if (const MobEntity* o = hostile_mob(id); o && o->state != AiState::Leash && o->threat.contains(target)) engaged.push_back(id);
    const double per = heal_threat(healed, engaged.size()) * pet_threat_mult(m);
    if (per > 0.0) {
      m.companion->fought_tick = tick_;  // healing those who fight is fighting: no rest for it, and its time does not run out in it
      mark_combat(*owner);
      for (const EntityId id : engaged)
        if (MobEntity* o = find_mob(id)) engage_id(*o, m.id, per);
    }
    return;
  }
  if (a.has(EffectType::AreaThreat)) {
    for (const auto& e : a.effects) {
      if (e.type != EffectType::AreaThreat) continue;
      std::vector<EntityId> near;
      grid_.query(m.pos.x, m.pos.z, e.radius, near);
      std::vector<EntityId> party;
      companion_party(*owner, party);
      for (const EntityId id : near) {
        MobEntity* o = hostile_mob(id);
        // Phase 68: what fights its own side, in sight, and awake (nor does it draw a rift's shard, which goes nowhere).
        if (!o || o->state == AiState::Leash || o->inert() || !fights_any_of(*o, party) || (control_bits(o->buffs) & kControlMez) != 0 ||
            !collision_.segment_clear(m.pos, o->pos))
          continue;
        engage_id(*o, m.id, static_cast<double>(e.base + e.per_level * static_cast<float>(L)) * pet_threat_mult(m));
        combat_event(o->pos, m.id, id, CombatKind::Taunt, 0, a.name, sink);
      }
    }
    return;
  }
  MobEntity* t = hostile_mob(target);
  if (!t) return;
  mark_combat(*owner);
  if (t->state == AiState::Leash) {
    combat_event(t->pos, m.id, target, CombatKind::Evade, 0, a.name, sink, a.resist);
    return;
  }
  const auto& cr = rules_.combat;
  float fraction = 1.0f;
  if (a.spell) {
    const ResistRoll rr = roll_resist(resist_chance(a.resist, mob_resist(*t, a.resist) + a.resist_adjust, L, t->def->level, rules_.spells), a.has(EffectType::Damage), rules_.spells, rng_);
    if (rr.resisted) {
      combat_event(t->pos, m.id, target, CombatKind::Resist, 0, a.name, sink, a.resist);
      engage_id(*t, m.id, 1.0);
      return;
    }
    fraction = rr.fraction;
  }
  for (const auto& e : a.effects) {
    t = hostile_mob(target);
    if (!t || !m.alive()) return;
    switch (e.type) {
      case EffectType::Damage: {
        int dmg = 0;
        if (a.spell) {
          dmg = std::max(1, static_cast<int>(std::lround(static_cast<float>(roll_spread(effect_amount(e, L), rules_.spells.damage_spread, rng_)) * fraction * c.body.damage_mult)));
        } else {
          if (!rng_.chance(hit_chance(m.stats.offense, t->stats.defense, L, t->def->level, cr))) {
            combat_event(t->pos, m.id, target, CombatKind::AbilityMiss, 0, a.name, sink);
            engage_id(*t, m.id, 1.0);
            return;
          }
          const float raw = static_cast<float>(ability_damage(e, L, rng_)) + (a.requires_weapon == "archery" ? c.body.shot_extra : 0.0f);
          dmg = mitigate(std::max(1, static_cast<int>(std::lround(raw * c.body.damage_mult))), mob_ac(*t), L, 1.0f, cr);
        }
        combat_event(t->pos, m.id, target, a.spell ? CombatKind::SpellHit : CombatKind::AbilityHit, static_cast<std::uint32_t>(dmg), a.name, sink, a.resist);
        damage_mob(*t, *owner, dmg, 0.0, sink, true, &m);
        break;
      }
      case EffectType::Threat:
        engage_id(*t, m.id, static_cast<double>(e.base + e.per_level * static_cast<float>(L)) * pet_threat_mult(m));
        break;
      case EffectType::Taunt:
        engage_id(*t, m.id, 1.0);
        if (rng_.chance(taunt_chance(c.body.taunt, c.body.taunt, L, t->def->level, cr))) {
          t->threat.taunt(m.id);
          combat_event(t->pos, m.id, target, CombatKind::Taunt, 0, a.name, sink);
        } else {
          combat_event(t->pos, m.id, target, CombatKind::TauntFail, 0, a.name, sink);
        }
        break;
      default: break;
    }
  }
}

// ---------------------------------------------------------------- the companion AI

MobEntity* Zone::companion_foe(MobEntity& m, const PlayerEntity& owner, const std::vector<EntityId>& party) {
  const Companion& c = *m.companion;
  const Vec3 from = c.hired_mode == CompanionMode::Hold ? m.guard_pos : owner.dead ? m.pos : owner.pos;
  std::vector<EntityId> near;
  grid_.query(from.x, from.z, rules_.pets.assist_radius, near);
  const auto ours = [&](EntityId id) { return std::find(party.begin(), party.end(), id) != party.end(); };
  const bool tank = c.kind->role == CompanionRole::Tank;
  MobEntity* best = nullptr;
  float best_rank = 0.0f;
  for (const EntityId id : near) {
    MobEntity* o = hostile_mob(id);
    if (!o || o->state == AiState::Leash || (control_bits(o->buffs) & kControlMez) != 0) continue;
    if (std::none_of(o->threat.entries().begin(), o->threat.entries().end(), [&](const auto& en) { return ours(en.id); })) continue;
    // What its player is at comes first, so everyone strikes the same one; a tank first turns to what has gone for
    // someone who cannot take it.
    float rank = 100.0f - horizontal_distance(m.pos, o->pos);
    if (id == owner.target) rank += 200.0f;
    if (id == m.pet_target) rank += 50.0f;
    if (tank && !o->inert()) {  // (a shard goes for nobody)
      const MobEntity* on = find_mob(o->threat.top());
      const bool held = on && on->companion && on->companion->kind->role == CompanionRole::Tank;
      if (!held && ours(o->threat.top())) rank += 300.0f;
    }
    if (!best || rank > best_rank) {
      best = o;
      best_rank = rank;
    }
  }
  return best;
}

EntityId Zone::companion_patient(const MobEntity& m, const std::vector<EntityId>& party) {
  const float reach_to = 55.0f;
  EntityId worst = 0;
  float least = content_.companions.rules.heal_below;
  for (const EntityId id : party) {
    float share = health_of(id);
    if (share >= 1.0f) continue;
    if (const MobEntity* o = find_mob(id); o && !o->companion) share += 0.2f;  // pets last
    Vec3 at;
    if (share >= least || !foe_position(id, at) || horizontal_distance(m.pos, at) > reach_to || !collision_.segment_clear(m.pos, at)) continue;
    least = share;
    worst = id;
  }
  return worst;
}

void Zone::companion_recover(MobEntity& m, bool resting) {
  Companion& c = *m.companion;
  const auto& r = rules_.combat.regen;
  const auto step = [&](int& value, int max, float& acc, float per_second) {
    if (value >= max) {
      acc = 0.0f;
      return;
    }
    acc += std::max(0.0f, per_second) * dt_;
    if (acc < 1.0f) return;
    const int whole = static_cast<int>(acc);
    value = std::min(max, value + whole);
    acc -= static_cast<float>(whole);
    m.changed_tick = tick_;
  };
  step(m.hp, m.stats.max_hp, m.hp_acc, hp_regen(c.body.level, !resting, resting, r) + stat_total(m.buffs, BuffStat::HpRegen));
  if (c.body.max_mana <= 0) return;
  const float med = resting ? meditate_multiplier(c.body.meditate, c.body.meditate, rules_.spells) : 1.0f;
  step(c.mana, c.body.max_mana, c.mana_acc, mana_regen(c.body.level, !resting, resting, r) * med + stat_total(m.buffs, BuffStat::ManaRegen));
}

void Zone::companion_think(MobEntity& m, ZoneSink& sink) {
  PlayerEntity* owner = find(m.owner);
  HiredCompanion* h = owner ? find_hired(*owner, m.companion->def->id) : nullptr;
  if (!owner || !h || h->entity != m.id) {
    remove_pet_entity(m, sink);
    return;
  }
  Companion& c = *m.companion;
  c.hired_mode = h->mode;
  const CompanionRules& R = content_.companions.rules;
  const std::uint8_t ctl = control_bits(m.buffs);
  std::erase_if(c.cooldowns, [&](const auto& e) { return tick_ >= e.second; });
  // A fight is what it is at, or what is at it.
  if (m.pet_target != 0) c.fought_tick = tick_;
  const bool fighting = c.fought_tick != 0 && tick_ - c.fought_tick < ticks(rules_.combat.in_combat_seconds);
  companion_recover(m, !fighting);
  if (m.stunned_until > tick_ || (ctl & kControlMez) != 0) {
    companion_stop_cast(m, sink);
    return;
  }
  if ((ctl & kControlFear) != 0) {
    companion_stop_cast(m, sink);
    pet_flee(m, *owner);
    return;
  }
  std::vector<StrikeArea>& strikes = scratch_strikes_;
  noticed_strikes(m, strikes);
  if (companion_dodge(m, strikes, sink)) return;
  if (companion_casting(m, sink)) return;

  const float owner_d = horizontal_distance(m.pos, owner->pos);
  const bool holding = h->mode == CompanionMode::Hold;
  if (!owner->dead && !holding && owner_d > rules_.pets.leash_distance) {
    m.pet_target = 0;
    c.ordered = false;
  }
  // Its foe: gone, walking home, or put to sleep by someone (unless it was sent at that one)?
  MobEntity* foe = hostile_mob(m.pet_target);
  if (foe && (foe->state == AiState::Leash || (!c.ordered && (control_bits(foe->buffs) & kControlMez) != 0))) foe = nullptr;
  if (!foe) {
    m.pet_target = 0;
    c.ordered = false;
  }
  if (tick_ >= c.next_look) {
    c.next_look = tick_ + std::max<std::uint32_t>(1, ticks(kLookSeconds));
    std::vector<EntityId>& party = scratch_party_;
    companion_party(*owner, party);
    if (c.kind->role == CompanionRole::Healer && h->mode != CompanionMode::StandDown) {  // (told to leave it all alone: a heal draws them into a fight)
      if (const EntityId hurt = companion_patient(m, party); hurt != 0) {
        const float share = health_of(hurt);
        int max_hp = 1;
        if (const PlayerEntity* p = find(hurt)) max_hp = p->stats.max_hp;
        else if (const MobEntity* o = find_mob(hurt)) max_hp = o->stats.max_hp;
        const int missing = static_cast<int>(static_cast<float>(max_hp) * (1.0f - share));
        const AbilityDef* a = companion_heal(content_, *c.kind, c.body.level, missing, share < 0.4f, c.mana, c.body.heal_mult);
        if (a && companion_ready(m, *a)) {
          companion_cast(m, *a, hurt, sink);
          return;
        }
      }
    }
    if (h->mode != CompanionMode::StandDown && !c.ordered) {
      foe = companion_foe(m, *owner, party);
      m.pet_target = foe ? foe->id : 0;
    }
  }
  if (foe) {
    stand_up(m);
    companion_fight(m, *foe, strikes, sink);
    return;
  }

  // Nothing to fight: beside its player, or where it was told to stand.
  if (holding) {
    if (horizontal_distance(m.pos, m.guard_pos) > 0.6f) companion_move(m, m.guard_pos, m.def->run_speed, 0.3f, strikes);
    return;
  }
  if (owner->dead) return;
  const std::size_t place = static_cast<std::size_t>(h - owner->companions.data());
  if (owner_d > R.teleport_distance && !fighting) {
    m.pos = settle(companion_spot(*owner, place), kMobBodyRadius);
    m.path.clear();
    m.path_next = 0;
    m.changed_tick = tick_;
    return;
  }
  if (owner_d > kFollowBreak) c.following = true;
  if (c.following) {
    stand_up(m);
    const Vec3 to = companion_spot(*owner, place);
    companion_move(m, to, owner_pace(*owner, m.def->run_speed) * (owner_d > 15.0f ? 1.5f : 1.0f), kFollowNear * 0.8f, strikes);
    if (horizontal_distance(m.pos, to) <= kFollowNear) c.following = false;
    return;
  }
  if (m.sitting != owner->sitting && !fighting) {
    m.sitting = owner->sitting;
    m.changed_tick = tick_;
  }
}

void Zone::companion_fight(MobEntity& m, MobEntity& foe, const std::vector<StrikeArea>& strikes, ZoneSink& sink) {
  Companion& c = *m.companion;
  const CompanionKindDef& k = *c.kind;
  const EntityId fid = foe.id;
  const float d = horizontal_distance(m.pos, foe.pos);
  const auto alive = [&] { return m.alive() && hostile_mob(fid) != nullptr; };
  if (k.range <= 0.0f) {  // hand to hand
    const float r = std::max(reach(m), reach(foe));
    const bool sight = d <= r * 1.5f && collision_.segment_clear(m.pos, foe.pos);
    companion_move(m, foe.pos, m.def->run_speed, sight ? r * 0.7f : 0.0f, strikes);
    const float now = horizontal_distance(m.pos, foe.pos);
    // Whatever has gone for someone else is called back.
    if (foe.threat.top() != m.id && now <= 20.0f && collision_.segment_clear(m.pos, foe.pos)) {
      const MobEntity* on = find_mob(foe.threat.top());
      const bool other_tank = on && on->companion && on->companion->kind->role == CompanionRole::Tank;
      const AbilityDef* a = companion_best(content_, k.taunts, c.body.level);
      if (a && !other_tank && companion_ready(m, *a)) {
        companion_cast(m, *a, fid, sink);
        if (!alive()) return;
      }
    }
    if (now > r || !collision_.segment_clear(m.pos, foe.pos)) return;
    if (const AbilityDef* a = companion_best(content_, k.roars, c.body.level); a && companion_ready(m, *a)) {
      // Only against several: one is held well enough without it.
      std::vector<EntityId> near;
      grid_.query(m.pos.x, m.pos.z, 12.0f, near);
      const auto loose = std::count_if(near.begin(), near.end(), [&](EntityId id) {
        const MobEntity* o = hostile_mob(id);
        return o && o->state != AiState::Leash && !o->threat.empty() && o->threat.top() != m.id;
      });
      if (loose >= 2) companion_cast(m, *a, m.id, sink);
    }
    if (tick_ >= m.swing_ready_tick) {
      m.swing_ready_tick = tick_ + std::max<std::uint32_t>(1, ticks(m.def->attack_delay * attack_delay_multiplier(m.buffs)));
      pet_swing(m, foe, sink);
      if (alive() && rng_.chance(c.body.double_attack)) pet_swing(m, foe, sink);
      if (!alive()) return;
    }
    companion_strike(m, fid, sink);
    return;
  }
  // From afar: near enough, and in sight.
  if (d > k.range || !collision_.segment_clear(m.pos, foe.pos)) {
    companion_move(m, foe.pos, m.def->run_speed, 0.0f, strikes);
    return;
  }
  if (d > 0.5f) {
    const float yaw = std::atan2(-(foe.pos.x - m.pos.x), -(foe.pos.z - m.pos.z));
    if (std::abs(wrap_angle(yaw - m.yaw)) > 0.05f) {
      m.yaw = yaw;
      m.changed_tick = tick_;
    }
  }
  if (k.role == CompanionRole::Archer) {
    if (c.body.shot_max > 0 && tick_ >= m.swing_ready_tick) {
      m.swing_ready_tick = tick_ + std::max<std::uint32_t>(1, ticks(c.body.shot_delay * attack_delay_multiplier(m.buffs)));
      companion_shot(m, foe, sink);
      if (!alive()) return;
    }
    companion_strike(m, fid, sink);
    return;
  }
  const AbilityDef* a = companion_nuke(content_, k.nukes, c.body.level, c.mana, foe.def->body);
  if (!a || !companion_ready(m, *a)) return;
  // A healer keeps its mana for the wounded.
  if (k.role == CompanionRole::Healer && static_cast<float>(c.mana) < content_.companions.rules.nuke_mana * static_cast<float>(c.body.max_mana)) return;
  companion_cast(m, *a, fid, sink);
}

void Zone::companion_strike(MobEntity& m, EntityId foe, ZoneSink& sink) {
  const Companion& c = *m.companion;
  const MobEntity* t = hostile_mob(foe);
  if (!t) return;
  const auto& ids = c.kind->strikes;
  for (auto it = ids.rbegin(); it != ids.rend(); ++it) {  // the strongest that is ready
    const AbilityDef* a = any_ability(*it);
    if (!a || a->level > c.body.level || !companion_ready(m, *a) || (!a->requires_body.empty() && a->requires_body != t->def->body)) continue;
    if (horizontal_distance(m.pos, t->pos) > std::max(a->range, reach(*t))) continue;
    companion_cast(m, *a, foe, sink);
    return;
  }
}

void Zone::companion_shot(MobEntity& m, MobEntity& foe, ZoneSink& sink) {
  PlayerEntity* owner = find(m.owner);
  if (!owner || foe.state == AiState::Leash) return;
  mark_combat(*owner);
  const Companion& c = *m.companion;
  const AttackerView a{c.body.level, m.stats.offense, {c.body.shot_min, c.body.shot_max}, c.body.crit,
                       std::max(0.1f, 1.0f + stat_total(m.buffs, BuffStat::MeleeDamagePct) / 100.0f)};
  const DefenderView d{foe.def->level, foe.stats.defense, mob_ac(foe), 0, 0, 0, 1.0f};
  const SwingOutcome out = resolve_swing(a, d, rules_.combat, rng_);
  combat_event(foe.pos, m.id, foe.id, out.damage > 0 ? CombatKind::Shot : CombatKind::ShotMiss, static_cast<std::uint32_t>(out.damage), "", sink);
  if (out.damage > 0) damage_mob(foe, *owner, out.damage, 0.0, sink, true, &m);
  else engage_id(foe, m.id, 1.0);
}

// ---------------------------------------------------------------- orders and the owner's window

void Zone::companion_command(EntityId player, CompanionOrder order, std::string_view person, EntityId target, ZoneSink& sink) {
  PlayerEntity* pp = find(player);
  if (!pp || pp->transferring) return;
  PlayerEntity& p = *pp;
  const auto say = [&](const std::string& text) { send(sink, p, proto::ChatMessage{kChatSystem, "", text}); };
  if (p.companions.empty()) send_companions(p, sink, true);  // (a panel still showing some has missed the news)
  if (p.companions.empty()) return say("You have no companions. Recruiters in the cities know who is for hire.");
  if (p.dead) return say("You are dead.");
  HiredCompanion* one = person.empty() ? nullptr : find_hired(p, person);
  if (!person.empty() && !one) return say("No companion of yours goes by that name.");
  if (order == CompanionOrder::Dismiss) {
    if (!one) return say("Say whom you mean to send home.");
    companion_say(p, *one, CompanionLine::Farewell, sink);
    say(one->def->name + " leaves you.");
    send_away(*one, sink);
    const std::string who = one->def->id;
    p.companions.erase(p.companions.begin() + (one - p.companions.data()));
    companions_left(p, who);
    p.save_dirty = true;
    send_companions(p, sink, true);
    return;
  }
  if (order == CompanionOrder::Renew) {
    if (!one) return say("Say whom you mean to keep on.");
    const CompanionRules& R = content_.companions.rules;
    if (in_combat(p)) return say("Not in the middle of a fight.");
    if (p.trade != 0) return say("You cannot do that while trading.");
    if (one->seconds_left > R.contract_seconds) return say(one->def->name + " is already paid well ahead.");
    const std::uint64_t fee = companion_asks(p, one->def->id);
    if (p.coin < fee) return say(one->def->name + " asks " + format_coin(fee) + ", which you do not have.");
    p.coin -= fee;
    p.save_dirty = p.inv_dirty = true;
    one->seconds_left += R.contract_seconds;
    one->warned = one->seconds_left <= R.warn_seconds;
    companion_say(p, *one, CompanionLine::Renew, sink);
    say("You pay " + format_coin(fee) + ". " + one->def->name + " stays another " + span_of(R.contract_seconds) + ".");
    send_companions(p, sink, true);
    return;
  }
  MobEntity* foe = nullptr;
  if (order == CompanionOrder::Attack) {
    const EntityId tid = target != 0 ? target : p.target;
    foe = hostile_mob(tid);
    if (!foe || !std::binary_search(p.known.begin(), p.known.end(), tid)) return say(tid == 0 ? "You have nothing targeted to send them at." : "They cannot attack that.");
    if (foe->state == AiState::Leash || horizontal_distance(p.pos, foe->pos) > rules_.pets.leash_distance) return say("That is too far away.");
    break_stealth(p, true, sink);  // sending someone in is an attack, as with a pet
    if (p.feigned) stand_from_feign(p, sink);
  }
  const HiredCompanion* speaker = nullptr;
  for (auto& h : p.companions) {
    MobEntity* m = h.entity != 0 ? find_mob(h.entity) : nullptr;
    if ((one && &h != one) || !m || !m->alive() || !m->companion) continue;
    if (!speaker) speaker = &h;
    Companion& c = *m->companion;
    const CompanionMode before = h.mode;
    c.ordered = false;
    switch (order) {
      case CompanionOrder::Attack:
        if (h.mode == CompanionMode::StandDown) h.mode = CompanionMode::Follow;
        m->pet_target = foe->id;
        c.ordered = true;
        break;
      case CompanionOrder::Follow:
        h.mode = CompanionMode::Follow;
        c.following = true;
        break;
      case CompanionOrder::Hold:
        h.mode = CompanionMode::Hold;
        m->guard_pos = m->pos;
        break;
      case CompanionOrder::StandDown:
        h.mode = CompanionMode::StandDown;
        m->pet_target = 0;
        c.fought_tick = 0;
        companion_stop_cast(*m, sink);
        break;
      case CompanionOrder::Dismiss:
      case CompanionOrder::Renew: break;
    }
    if (h.mode != before) p.save_dirty = true;  // (one told to leave things alone does so after a crash, too)
  }
  if (!speaker) return say("None of them is here to hear you.");
  static constexpr CompanionLine kAnswer[] = {CompanionLine::Attack, CompanionLine::Follow, CompanionLine::Hold, CompanionLine::StandDown};
  companion_say(p, *speaker, kAnswer[static_cast<std::size_t>(order)], sink, "{foe}", foe ? foe->def->name : "");
  send_companions(p, sink, true);
}

void Zone::send_companions(PlayerEntity& p, ZoneSink& sink, bool force) {
  if (!force && tick_ - p.companions_sent_tick < 4) return;
  proto::CompanionState s;
  s.fee = static_cast<std::uint32_t>(std::min<std::uint64_t>(companion_fee(content_.companions.rules, p.level), 0xFFFFFFFFu));
  std::uint64_t hash = 0xCBF29CE484222325ULL;
  const auto add = [&](const PlayerEntity& o) {
    for (const auto& h : o.companions) {
      if (s.companions.size() >= 10) return;
      const auto it = h.entity != 0 ? mobs_.find(h.entity) : mobs_.end();
      const MobEntity* m = it != mobs_.end() && it->second.alive() ? &it->second : nullptr;
      if (!m && o.id != p.id) continue;  // (a mate's: only those who are here)
      proto::CompanionInfo c;
      c.id = h.def->id;
      c.name = h.def->name;
      c.kind = h.kind->name;
      c.role = static_cast<std::uint8_t>(h.kind->role);
      c.owner = o.id == p.id ? "" : o.name;
      c.level = static_cast<std::uint8_t>(std::clamp(o.level, 1, 255));
      c.mana_pct = 255;
      c.mode = static_cast<std::uint8_t>(h.mode);
      c.state = m ? 0 : h.away_seconds > 0.0f ? 2 : 1;
      c.hp_pct = m ? pct(m->hp, m->stats.max_hp) : 0;
      if (m) {
        c.entity_id = m->id;
        c.target_id = m->pet_target;
        if (m->companion->body.max_mana > 0) c.mana_pct = pct(m->companion->mana, m->companion->body.max_mana);
      }
      c.seconds = static_cast<std::uint32_t>(std::lround(c.state == 2 ? h.away_seconds : h.seconds_left));
      for (const std::uint64_t v : {std::uint64_t{c.entity_id}, std::uint64_t{c.hp_pct}, std::uint64_t{c.mana_pct}, std::uint64_t{c.state}, std::uint64_t{c.mode},
                                    std::uint64_t{c.target_id}, std::uint64_t{c.level}, std::hash<std::string>{}(c.id)})
        hash = mix(hash, v);
      s.companions.push_back(std::move(c));
    }
  };
  add(p);
  if (group_of(p))
    for (const PlayerEntity* o : group_here(p, p.pos, 1.0e6f, false))
      if (o->id != p.id) add(*o);
  const bool changed = hash != p.companions_hash;
  if (!s.companions.empty()) p.companions_gone = 3;  // (that there are none any more is said three times over: a packet may be lost)
  else if (!changed && p.companions_gone == 0 && !force) return;
  if (!force && !changed && tick_ - p.companions_sent_tick < kHeartbeatTicks) return;
  if (s.companions.empty() && p.companions_gone > 0) --p.companions_gone;
  p.companions_hash = hash;
  p.companions_sent_tick = tick_;
  send(sink, p, s);
}

}  // namespace ef::game
