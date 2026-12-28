#include "game/companions.hpp"

#include <algorithm>
#include <cmath>
#include <set>

#include <nlohmann/json.hpp>

#include "game/class_rules.hpp"
#include "game/content.hpp"
#include "game/content_parser.hpp"
#include "game/items.hpp"
#include "game/rules.hpp"
#include "game/spells.hpp"

namespace ef::game {

namespace {

constexpr float kMaxSavedSeconds = 7.0f * 86400.0f;

int cap_of(const ClassDef& cls, std::string_view skill, int level) {
  const SkillCap* cap = cls.skill(skill);
  return cap ? skill_cap(*cap, level) : 0;
}

int scaled(int v, float mult) { return std::max(1, static_cast<int>(std::lround(static_cast<float>(v) * mult))); }

}  // namespace

bool parse_companion_role(std::string_view name, CompanionRole& out) {
  if (name == "tank") out = CompanionRole::Tank;
  else if (name == "healer") out = CompanionRole::Healer;
  else if (name == "caster") out = CompanionRole::Caster;
  else if (name == "archer") out = CompanionRole::Archer;
  else return false;
  return true;
}

const CompanionKindDef* CompanionContent::find_kind(std::string_view id) const {
  const auto it = std::find_if(kinds.begin(), kinds.end(), [&](const CompanionKindDef& k) { return k.id == id; });
  return it == kinds.end() ? nullptr : &*it;
}

const CompanionDef* CompanionContent::find(std::string_view id) const {
  const auto it = std::find_if(people.begin(), people.end(), [&](const CompanionDef& d) { return d.id == id; });
  return it == people.end() ? nullptr : &*it;
}

std::uint64_t companion_fee(const CompanionRules& r, int level, bool is_friend) {
  const double l = std::max(1, level);
  const double fee = static_cast<double>(r.fee_per_level) * l + static_cast<double>(r.fee_quad) * l * l;
  return static_cast<std::uint64_t>(std::llround(std::max(0.0, is_friend ? fee * static_cast<double>(r.friend_fee) : fee)));
}

std::vector<int> companion_places(int group_size, int group_max, const std::vector<int>& wants) {
  std::vector<int> out(wants.size(), 0);
  int free = group_max - std::max(1, group_size);
  for (bool dealt = true; dealt && free > 0;) {
    dealt = false;
    for (std::size_t i = 0; i < wants.size() && free > 0; ++i)
      if (out[i] < wants[i]) {
        ++out[i];
        --free;
        dealt = true;
      }
  }
  return out;
}

CompanionBody companion_body(const Content& c, const CompanionDef& who, const CompanionKindDef& kind, int level, const ItemDef* keepsake) {
  CompanionBody b;
  b.level = std::clamp(level, 1, c.rules.max_level);
  const KeepsakeBonus gift = keepsake && keepsake->req_level <= b.level ? keepsake->keepsake : KeepsakeBonus{};
  const float damage_mult = kind.damage_mult * (1.0f + gift.damage);
  b.damage_mult = damage_mult;
  b.heal_mult = kind.heal_mult * (1.0f + gift.heal);
  const RaceDef* race = c.find_race(who.race);
  const ClassDef* cls = c.find_class(kind.class_id);
  if (!race || !cls) return b;
  Inventory inv;
  for (const auto& [slot, id] : recommended_kit(c, *race, *cls, b.level))
    if (ItemStackState* at = inv.at(slot)) *at = {id, 1, 0};
  const auto equipped = [&](EquipSlot s) -> std::string& { return inv.equip[static_cast<std::size_t>(s)].item_id; };
  if (kind.role == CompanionRole::Tank) {  // a shield, whatever the class may do with its other hand
    const ItemDef* main = c.find_item(equipped(EquipSlot::Primary));
    const ItemDef* shield = nullptr;
    for (const auto& it : c.items)
      if (it.kind == "shield" && it.req_level <= b.level && it.source.empty() && !it.summoned && (it.rarity == "common" || it.rarity == "uncommon") &&
          usable_by(it, *race, *cls) && (!shield || it.ac > shield->ac))
        shield = &it;
    if (shield && !(main && main->two_handed())) inv.equip[static_cast<std::size_t>(EquipSlot::Secondary)] = {shield->id, 1, 0};
  }
  DerivedStats d = apply_gear(derive_stats(*race, *cls, b.level), gear_totals(inv, c));
  const HandWeapon main = main_hand(inv, *cls, b.level, c);
  d.weapon_damage = main.damage;
  d.weapon_delay = main.delay;
  const float melee = damage_mult * enhanced_damage_mult(cap_of(*cls, "enhanced_damage", b.level), c.rules.combat);
  const HitRange hit = player_hit_range(d, b.level);
  b.max_hp = scaled(d.max_hp, kind.hp_mult * (1.0f + gift.hp));
  b.max_mana = d.max_mana;
  b.hit_min = scaled(hit.min, melee);
  b.hit_max = std::max(b.hit_min, scaled(hit.max, melee));
  b.ac = d.ac;
  b.offense = cap_of(*cls, "offense", b.level);
  b.defense = cap_of(*cls, "defense", b.level);
  b.avoid = (cap_of(*cls, "dodge", b.level) + cap_of(*cls, "parry", b.level)) / 2;
  b.crit = d.crit_chance;
  b.attack_delay = swing_delay(d.weapon_delay, d.haste, 0.0f);
  if (const int da = cap_of(*cls, "double_attack", b.level); da > 0) b.double_attack = double_attack_chance(da, c.rules.combat);
  if (const RangedWeapon bow = ranged_weapon(inv, *cls, c); bow.item && kind.role == CompanionRole::Archer) {
    const HitRange shot = ranged_hit_range(bow.damage, d.stats.dex, b.level);
    b.shot_min = scaled(shot.min, damage_mult);
    b.shot_max = std::max(b.shot_min, scaled(shot.max, damage_mult));
    b.shot_delay = swing_delay(bow.delay, d.haste, 0.0f);
    b.shot_extra = static_cast<float>(bow.item->damage + (bow.ammo ? bow.ammo->damage : 0)) * cls->combat.weapon_mult * c.rules.combat.ranged_weapon_share;
  }
  b.taunt = cap_of(*cls, "taunt", b.level);
  b.channeling = cap_of(*cls, "channeling", b.level);
  b.meditate = cap_of(*cls, "meditate", b.level);
  b.resists = d.resists;
  b.held = {equipped(EquipSlot::Primary), equipped(EquipSlot::Secondary), equipped(EquipSlot::Ranged), kind.seen_in.empty() ? equipped(EquipSlot::Chest) : kind.seen_in, equipped(EquipSlot::Head),
            equipped(EquipSlot::Shoulders), equipped(EquipSlot::Hands), equipped(EquipSlot::Waist), equipped(EquipSlot::Feet), equipped(EquipSlot::Legs), equipped(EquipSlot::Arms),
            equipped(EquipSlot::Wrist1), equipped(EquipSlot::Wrist2), equipped(EquipSlot::Back), equipped(EquipSlot::Face)};
  return b;
}

namespace {
const AbilityDef* ability_of(const Content& c, std::string_view id) {
  const AbilityDef* a = c.find_spell(id);
  return a ? a : c.find_ability(id);
}
}  // namespace

const AbilityDef* companion_best(const Content& c, const std::vector<std::string>& ids, int level) {
  const AbilityDef* best = nullptr;
  for (const auto& id : ids)
    if (const AbilityDef* a = ability_of(c, id); a && a->level <= level && (!best || a->level >= best->level)) best = a;
  return best;
}

const AbilityDef* companion_nuke(const Content& c, const std::vector<std::string>& ids, int level, int mana, std::string_view body) {
  const AbilityDef* best = nullptr;
  for (const auto& id : ids)
    if (const AbilityDef* a = ability_of(c, id); a && a->level <= level && a->cost <= mana && (a->requires_body.empty() || a->requires_body == body) && (!best || a->level >= best->level)) best = a;
  return best;
}

const AbilityDef* companion_heal(const Content& c, const CompanionKindDef& kind, int level, int missing, bool urgent, int mana, float heal_mult) {
  const float mult = heal_mult > 0.0f ? heal_mult : kind.heal_mult;
  // The greatest that is not wasted (or the greatest of all, when it is urgent); if every one would be, the least.
  const AbilityDef* pick = nullptr;
  const AbilityDef* least = nullptr;
  float pick_amount = 0.0f, least_amount = 0.0f;
  for (const auto& id : kind.heals) {
    const AbilityDef* a = ability_of(c, id);
    if (!a || a->level > level || a->cost > mana) continue;
    float amount = 0.0f;
    for (const auto& e : a->effects)
      if (e.type == EffectType::Heal) amount += static_cast<float>(effect_amount(e, level)) * mult;
    if (!least || amount < least_amount) {
      least = a;
      least_amount = amount;
    }
    if ((urgent || amount <= static_cast<float>(missing) * 1.2f) && (!pick || amount >= pick_amount)) {
      pick = a;
      pick_amount = amount;
    }
  }
  return pick ? pick : least;
}

std::string companions_to_json(const std::vector<SavedCompanion>& list) {
  nlohmann::json out = nlohmann::json::array();
  for (const auto& s : list)
    out.push_back({{"id", s.id}, {"left", std::lround(s.seconds_left)}, {"away", std::lround(s.away_seconds)}, {"hp", std::lround(s.hp * 100.0f)}, {"mana", std::lround(s.mana * 100.0f)}, {"mode", static_cast<int>(s.mode)}});
  return out.dump();
}

std::vector<SavedCompanion> companions_from_json(std::string_view text) {
  std::vector<SavedCompanion> out;
  const auto doc = nlohmann::json::parse(text, nullptr, false);
  if (!doc.is_array()) return out;
  const auto number = [](const nlohmann::json& j, const char* key, float fallback, float lo, float hi) {
    const auto it = j.find(key);
    if (it == j.end() || !it->is_number()) return fallback;
    const double v = it->get<double>();
    return std::isfinite(v) ? static_cast<float>(std::clamp(v, static_cast<double>(lo), static_cast<double>(hi))) : fallback;
  };
  for (const auto& j : doc) {
    if (out.size() >= kMostSavedCompanions) break;
    if (!j.is_object() || !j.contains("id") || !j.at("id").is_string()) continue;
    SavedCompanion s;
    s.id = j.at("id").get<std::string>();
    s.seconds_left = number(j, "left", 0.0f, 0.0f, kMaxSavedSeconds);
    s.away_seconds = number(j, "away", 0.0f, 0.0f, kMaxSavedSeconds);
    s.hp = number(j, "hp", 100.0f, 1.0f, 100.0f) / 100.0f;
    s.mana = number(j, "mana", 100.0f, 0.0f, 100.0f) / 100.0f;
    s.mode = static_cast<CompanionMode>(static_cast<int>(number(j, "mode", 0.0f, 0.0f, 2.0f)));
    if (s.seconds_left > 0.0f) out.push_back(std::move(s));
  }
  return out;
}

// ---------------------------------------------------------------- Phase 63: errands and keepsakes

const CompanionBond* CompanionBonds::find(std::string_view person) const {
  const auto it = std::find_if(bonds_.begin(), bonds_.end(), [&](const CompanionBond& b) { return b.person == person; });
  return it == bonds_.end() ? nullptr : &*it;
}

CompanionBond* CompanionBonds::at(std::string_view person) {
  const auto it = std::find_if(bonds_.begin(), bonds_.end(), [&](const CompanionBond& b) { return b.person == person; });
  if (it != bonds_.end()) return &*it;
  if (person.empty() || person.size() > 32 || bonds_.size() >= kMost) return nullptr;
  bonds_.push_back({std::string(person), 0, false, ""});
  return &bonds_.back();
}

bool CompanionBonds::is_friend(std::string_view person) const {
  const CompanionBond* b = find(person);
  return b && b->done;
}

bool CompanionBonds::on_kill(const CompanionDef& who, std::string_view mob) {
  const CompanionErrand& e = who.errand;
  if (e.count < 1 || is_friend(who.id) || std::find(e.mobs.begin(), e.mobs.end(), mob) == e.mobs.end()) return false;
  CompanionBond* b = at(who.id);
  if (!b) return false;
  b->count = std::min(b->count + 1, e.count);
  b->done = b->count >= e.count;
  return true;
}

void CompanionBonds::set_keepsake(std::string_view person, std::string_view item) {
  if (CompanionBond* b = at(person)) b->keepsake = std::string(item);
}

nlohmann::json CompanionBonds::to_json() const {
  nlohmann::json j = nlohmann::json::object();
  for (const auto& b : bonds_) {
    nlohmann::json one = nlohmann::json::object();
    if (b.count > 0) one["count"] = b.count;
    if (b.done) one["done"] = true;
    if (!b.keepsake.empty()) one["keepsake"] = b.keepsake;
    j[b.person] = std::move(one);
  }
  return j;
}

CompanionBonds CompanionBonds::from_json(const nlohmann::json& j) {
  CompanionBonds out;
  if (!j.is_object()) return out;
  for (const auto& [person, one] : j.items()) {
    if (!one.is_object()) continue;
    CompanionBond* b = out.at(person);
    if (!b) continue;
    if (const auto it = one.find("count"); it != one.end() && it->is_number_integer()) b->count = static_cast<int>(std::clamp<std::int64_t>(it->get<std::int64_t>(), 0, 10000));
    if (const auto it = one.find("done"); it != one.end() && it->is_boolean()) b->done = it->get<bool>();
    if (const auto it = one.find("keepsake"); it != one.end() && it->is_string() && it->get_ref<const std::string&>().size() <= 48) b->keepsake = it->get<std::string>();
  }
  return out;
}

std::vector<const CompanionExchange*> companion_exchanges(const CompanionContent& c, const CompanionDef& first, const CompanionDef& second, TalkPlace here, bool night,
                                                          const std::vector<const CompanionExchange*>& said) {
  const auto is = [](const std::string& who, const CompanionDef& d) { return who.empty() || who == d.kind || who == d.id; };
  std::vector<const CompanionExchange*> fresh;
  std::vector<const CompanionExchange*> all;
  for (const auto& x : c.talk) {
    if (!is(x.who[0], first) || !is(x.who[1], second) || x.lines.empty()) continue;
    if (x.place != TalkPlace::Any && x.place != here && !(x.place == TalkPlace::Night && night && here != TalkPlace::Dungeon)) continue;
    all.push_back(&x);
    if (std::find(said.begin(), said.end(), &x) == said.end()) fresh.push_back(&x);
  }
  return fresh.empty() ? all : fresh;
}

// ---------------------------------------------------------------- content/companions.json

namespace content_detail {

void parse_companions(Parser& p, const ContentDocs& docs, Content& c) {
  if (docs.companions.is_null()) return;  // (test content)
  auto& errors = p.errors();
  CompanionContent& cc = c.companions;
  if (!docs.companions.is_object() || !docs.companions.contains("rules") || !docs.companions.at("rules").is_object()) {
    errors.emplace_back("companions.json: a 'rules' object is required");
    return;
  }
  const json& r = docs.companions.at("rules");
  const std::string wr = "companions.rules";
  CompanionRules& R = cc.rules;
  R.min_level = p.integer(r, "min_level", wr, R.min_level);
  R.max_hired = p.integer(r, "max_hired", wr, R.max_hired);
  const std::pair<const char*, float*> numbers[] = {
      {"contract_seconds", &R.contract_seconds}, {"warn_seconds", &R.warn_seconds}, {"fee_per_level", &R.fee_per_level}, {"fee_quad", &R.fee_quad},
      {"xp_weight", &R.xp_weight}, {"recover_seconds", &R.recover_seconds}, {"react_min", &R.react_min}, {"react_max", &R.react_max},
      {"slow_chance", &R.slow_chance}, {"slow_extra", &R.slow_extra}, {"heal_below", &R.heal_below}, {"nuke_mana", &R.nuke_mana},
      {"teleport_distance", &R.teleport_distance}, {"friend_fee", &R.friend_fee},
      {"talk_min", &R.talk_min}, {"talk_max", &R.talk_max}, {"talk_line_seconds", &R.talk_line_seconds}};
  for (const auto& [key, value] : numbers) *value = p.num(r, key, wr, *value);
  if (docs.companions.contains("lines") && docs.companions.at("lines").is_object()) {
    for (std::size_t i = 0; i < kCompanionLineNames.size(); ++i) cc.lines[i] = p.str_list(docs.companions.at("lines"), kCompanionLineNames[i], "companions.lines");
  } else {
    errors.emplace_back("companions.json: a 'lines' object is required");
  }
  if (const json* list = p.list(docs.companions, "talk", "companions.json")) {  // Phase 64
    for (std::size_t i = 0; i < list->size(); ++i) {
      const json& j = (*list)[i];
      const std::string w = "companions.talk[" + std::to_string(i) + "]";
      CompanionExchange x;
      if (const auto who = p.str_list(j, "who", w); who.size() == 2) std::copy(who.begin(), who.end(), x.who.begin());
      else errors.push_back(w + ": 'who' must name two speakers");
      const std::string where = p.str(j, "where", w);
      const auto at = std::find_if(kTalkPlaceNames.begin(), kTalkPlaceNames.end(), [&](const char* n) { return where == n; });
      if (at == kTalkPlaceNames.end()) errors.push_back(w + ": where must be any, wild, dungeon, town or night");
      else x.place = static_cast<TalkPlace>(at - kTalkPlaceNames.begin());
      x.lines = p.str_list(j, "lines", w);
      cc.talk.push_back(std::move(x));
    }
  }
  if (const json* list = p.list(docs.companions, "kinds", "companions.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const json& j = (*list)[i];
      const std::string w = "companions.kinds[" + std::to_string(i) + "]";
      CompanionKindDef k;
      k.id = p.str(j, "id", w);
      k.name = p.str(j, "name", w);
      if (const std::string role = p.str(j, "role", w); !parse_companion_role(role, k.role)) errors.push_back(w + ": role must be tank, healer, caster or archer");
      k.class_id = p.str(j, "class", w);
      k.description = p.str(j, "description", w);
      k.seen_in = p.str(j, "seen_in", w, false);
      k.hp_mult = p.num(j, "hp_mult", w, 1.0f);
      k.damage_mult = p.num(j, "damage_mult", w, 1.0f);
      k.heal_mult = p.num(j, "heal_mult", w, 1.0f);
      k.threat_mult = p.num(j, "threat_mult", w, 1.0f);
      k.range = p.num(j, "range", w, 0.0f);
      if (j.is_object() && j.contains("uses") && j.at("uses").is_object()) {
        const std::pair<const char*, std::vector<std::string>*> uses[] = {
            {"taunt", &k.taunts}, {"roar", &k.roars}, {"strike", &k.strikes}, {"heal", &k.heals}, {"nuke", &k.nukes}};
        for (const auto& [key, value] : j.at("uses").items()) {
          const auto it = std::find_if(std::begin(uses), std::end(uses), [&k2 = key](const auto& u) { return k2 == u.first; });
          if (it == std::end(uses)) errors.push_back(w + ".uses: unknown use '" + key + "'");
          else *it->second = p.str_list(j.at("uses"), it->first, w + ".uses");
        }
      } else {
        errors.push_back(w + ": a 'uses' object is required");
      }
      cc.kinds.push_back(std::move(k));
    }
  }
  if (const json* list = p.list(docs.companions, "people", "companions.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const json& j = (*list)[i];
      const std::string w = "companions.people[" + std::to_string(i) + "]";
      CompanionDef d;
      d.id = p.str(j, "id", w);
      d.name = p.str(j, "name", w);
      d.kind = p.str(j, "kind", w);
      d.race = p.str(j, "race", w);
      const std::string g = p.str(j, "gender", w);
      if (g != "female" && g != "male") errors.push_back(w + ": gender must be female or male");
      d.gender = g == "male" ? 1 : 0;
      if (j.is_object() && j.contains("look")) {  // Phase 75: a number for each part, in LookPart's order
        const json& l = j.at("look");
        Look look{};
        bool ok = l.is_array() && l.size() == kLookParts;
        for (std::size_t k = 0; ok && k < kLookParts; ++k) {
          ok = l[k].is_number_integer() && l[k].get<std::int64_t>() >= 0 && l[k].get<std::int64_t>() < kMostLooks;
          if (ok) look[k] = l[k].get<std::uint8_t>();
        }
        if (!ok) errors.push_back(w + ": look must be 7 numbers from 0 to 15");
        else d.look = pack_look(look);
      }
      d.zone = p.str(j, "zone", w);
      d.text = p.str(j, "text", w);
      d.greeting = p.str(j, "greeting", w);
      if (j.is_object() && j.contains("errand")) {  // Phase 63
        const json& r2 = j.at("errand");
        const std::string we = w + ".errand";
        d.errand.text = p.str(r2, "text", we);
        d.errand.mobs = p.str_list(r2, "mobs", we);
        d.errand.count = p.integer(r2, "count", we, 0);
        d.errand.thanks = p.str(r2, "thanks", we);
      }
      cc.people.push_back(std::move(d));
    }
  }
}

void validate_companions(const Content& c, std::vector<std::string>& e) {
  const CompanionContent& cc = c.companions;
  if (cc.kinds.empty() && cc.people.empty()) {
    for (const auto& n : c.npcs)
      if (n.role == "recruiter") e.push_back("npc '" + n.id + "': a recruiter, and there is nobody to hire (companions.json)");
    return;
  }
  const CompanionRules& R = cc.rules;
  const std::string wr = "companions.rules: ";
  const auto within = [&](const char* key, float v, float lo, float hi) {
    if (!(v >= lo && v <= hi)) e.push_back(wr + key + " is out of range");
  };
  if (R.min_level < 1 || R.min_level > c.rules.max_level) e.push_back(wr + "min_level must be 1..max_level");
  if (R.max_hired < 1 || R.max_hired > 5) e.push_back(wr + "max_hired must be 1..5");
  within("contract_seconds", R.contract_seconds, 60.0f, 86400.0f);
  within("warn_seconds", R.warn_seconds, 0.0f, R.contract_seconds);
  within("fee_per_level", R.fee_per_level, 0.0f, 1.0e5f);
  within("fee_quad", R.fee_quad, 0.0f, 1.0e4f);
  within("xp_weight", R.xp_weight, 0.0f, 2.0f);
  within("recover_seconds", R.recover_seconds, 1.0f, 3600.0f);
  within("react_min", R.react_min, 0.0f, 5.0f);
  within("react_max", R.react_max, R.react_min, 5.0f);
  within("slow_chance", R.slow_chance, 0.0f, 1.0f);
  within("slow_extra", R.slow_extra, 0.0f, 5.0f);
  within("heal_below", R.heal_below, 0.05f, 1.0f);
  within("nuke_mana", R.nuke_mana, 0.0f, 1.0f);
  within("teleport_distance", R.teleport_distance, 20.0f, 500.0f);
  within("friend_fee", R.friend_fee, 0.0f, 1.0f);
  within("talk_min", R.talk_min, 10.0f, 86400.0f);
  within("talk_max", R.talk_max, R.talk_min, 86400.0f);
  within("talk_line_seconds", R.talk_line_seconds, 1.0f, 30.0f);
  for (std::size_t i = 0; i < cc.talk.size(); ++i) {
    const CompanionExchange& x = cc.talk[i];
    const std::string w = "companions.talk[" + std::to_string(i) + "]: ";
    for (const auto& who : x.who)
      if (!who.empty() && !cc.find_kind(who) && !cc.find(who)) e.push_back(w + "nobody is called '" + who + "'");
    if (x.lines.size() < 2 || x.lines.size() > 4) e.push_back(w + "needs 2..4 lines");
    for (const auto& line : x.lines)
      if (line.empty() || line.size() > 160) e.push_back(w + "each line must be 1..160 characters");
  }
  for (std::size_t i = 0; i < cc.lines.size(); ++i) {
    const std::string w = std::string("companions.lines.") + kCompanionLineNames[i] + ": ";
    if (cc.lines[i].empty()) e.push_back(w + "needs at least one line");
    for (const auto& line : cc.lines[i])
      if (line.empty() || line.size() > 160) e.push_back(w + "each line must be 1..160 characters");
  }
  std::set<std::string> seen;
  for (const auto& k : cc.kinds) {
    const std::string w = "companion kind '" + k.id + "': ";
    if (k.id.empty() || k.id.size() > 32 || !seen.insert(k.id).second) e.push_back(w + "ids must be 1..32 characters and unique");
    if (k.name.empty() || k.name.size() > 32) e.push_back(w + "name must be 1..32 characters");
    if (k.description.empty() || k.description.size() > 160) e.push_back(w + "description must be 1..160 characters");
    if (!c.find_class(k.class_id)) e.push_back(w + "unknown class '" + k.class_id + "'");
    for (const float m : {k.hp_mult, k.damage_mult, k.heal_mult, k.threat_mult})
      if (!(m > 0.0f && m <= 20.0f)) e.push_back(w + "its shares must be over 0 and at most 20");
    if (!(k.range >= 0.0f && k.range <= 60.0f)) e.push_back(w + "range must be 0..60");
    if (const ItemDef* worn = c.find_item(k.seen_in); !k.seen_in.empty() && (!worn || std::find(worn->slots.begin(), worn->slots.end(), "chest") == worn->slots.end())) e.push_back(w + "seen_in must be something worn on the chest");
    const std::pair<const char*, const std::vector<std::string>*> uses[] = {
        {"taunt", &k.taunts}, {"roar", &k.roars}, {"strike", &k.strikes}, {"heal", &k.heals}, {"nuke", &k.nukes}};
    for (const auto& [use, ids] : uses) {
      int before = 0;
      for (const auto& id : *ids) {
        const AbilityDef* a = ability_of(c, id);
        if (!a) {
          e.push_back(w + "unknown ability '" + id + "'");
          continue;
        }
        if (a->class_id != k.class_id) e.push_back(w + "'" + id + "' is not one of its class's abilities");
        if (a->level < before) e.push_back(w + use + ": list them weakest first");
        before = a->level;
        const bool friendly = std::string_view(use) == "heal";
        const TargetType wanted = friendly ? TargetType::Friendly : std::string_view(use) == "roar" ? TargetType::Self : TargetType::Enemy;
        if (a->target != wanted || a->passive()) e.push_back(w + "'" + id + "' cannot be used as a " + use);
        const EffectType needs = friendly ? EffectType::Heal
                                 : std::string_view(use) == "taunt" ? EffectType::Taunt
                                 : std::string_view(use) == "roar"  ? EffectType::AreaThreat
                                                                    : EffectType::Damage;
        if (!a->has(needs)) e.push_back(w + "'" + id + "' does not do what a " + use + " must");
        for (const auto& fx : a->effects)  // (what zone_companions.cpp knows how to apply)
          if (fx.type != needs && fx.type != EffectType::Threat && fx.type != EffectType::Damage) e.push_back(w + "'" + id + "' does more than a companion can");
      }
    }
    const std::vector<std::string>& living = k.role == CompanionRole::Healer ? k.heals : k.role == CompanionRole::Caster ? k.nukes : k.strikes;
    if (!companion_best(c, living, R.min_level)) e.push_back(w + "has nothing to do its work with at min_level");
    if (k.role == CompanionRole::Tank && !companion_best(c, k.taunts, R.min_level)) e.push_back(w + "a tank needs a taunt at min_level");
  }
  seen.clear();
  for (const auto& d : cc.people) {
    const std::string w = "companion '" + d.id + "': ";
    if (d.id.empty() || d.id.size() > 32 || !seen.insert(d.id).second) e.push_back(w + "ids must be 1..32 characters and unique");
    if (d.name.empty() || d.name.size() > 32) e.push_back(w + "name must be 1..32 characters");
    if (d.text.empty() || d.text.size() > 160 || d.greeting.empty() || d.greeting.size() > 160) e.push_back(w + "text and greeting must be 1..160 characters");
    if (const CompanionErrand& r = d.errand; !r.text.empty() || !r.mobs.empty() || r.count != 0) {  // Phase 63
      if (r.text.empty() || r.text.size() > 160 || r.thanks.empty() || r.thanks.size() > 160) e.push_back(w + "errand: text and thanks must be 1..160 characters");
      if (r.count < 1 || r.count > 1000 || r.mobs.empty()) e.push_back(w + "errand: needs mobs and a count of 1..1000");
      for (const auto& id : r.mobs)
        if (!c.find_mob(id)) e.push_back(w + "errand: unknown mob '" + id + "'");
        else if (std::none_of(c.zones.begin(), c.zones.end(), [&](const ZoneDef& z) {
                   return !z.raid && z.kind != "test" && std::any_of(z.spawns.begin(), z.spawns.end(), [&](const auto& s) { return s.mob == id || (s.rare == id && s.rare_chance > 0.0f); });
                 }))
          e.push_back(w + "errand: '" + id + "' lives nowhere companions go");
    }
    const CompanionKindDef* k = cc.find_kind(d.kind);
    if (!k) e.push_back(w + "unknown kind '" + d.kind + "'");
    const RaceDef* race = c.find_race(d.race);
    if (!race) e.push_back(w + "unknown race '" + d.race + "'");
    else if (k && std::find(race->allowed_classes.begin(), race->allowed_classes.end(), k->class_id) == race->allowed_classes.end())
      e.push_back(w + "a " + d.race + " cannot be a " + k->class_id);
    if (std::none_of(c.npcs.begin(), c.npcs.end(), [&](const NpcDef& n) { return n.role == "recruiter" && n.zone == d.zone; }))
      e.push_back(w + "no recruiter stands in '" + d.zone + "'");
  }
  for (const auto& n : c.npcs)
    if (n.role == "recruiter") {
      const auto there = std::count_if(cc.people.begin(), cc.people.end(), [&](const CompanionDef& d) { return d.zone == n.zone; });
      if (there < 1 || there > 16) e.push_back("npc '" + n.id + "': a recruiter offers 1..16 people of its zone (companions.json)");
    }
}

}  // namespace content_detail

}  // namespace ef::game
