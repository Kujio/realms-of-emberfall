#include "game/content.hpp"
#include "game/content_parser.hpp"
#include "game/factions.hpp"
#include "game/items.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <initializer_list>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string_view>

namespace ef::game {

namespace {

using nlohmann::json;

template <class T>
const T* find_by_id(const std::vector<T>& v, std::string_view id) {
  auto it = std::find_if(v.begin(), v.end(), [&](const T& t) { return t.id == id; });
  return it == v.end() ? nullptr : &*it;
}

using content_detail::Parser;

[[noreturn]] void throw_errors(const std::vector<std::string>& errors) {
  std::ostringstream os;
  os << "content validation failed (" << errors.size() << " problem" << (errors.size() == 1 ? "" : "s") << "):";
  for (const auto& e : errors) os << "\n  - " << e;
  throw ContentError(os.str());
}

// Joins strings with one allocation (for messages built inside loops).
std::string cat(std::initializer_list<std::string_view> parts) {
  std::size_t n = 0;
  for (const auto part : parts) n += part.size();
  std::string out;
  out.reserve(n);
  for (const auto part : parts) out += part;
  return out;
}

bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > 32) return false;
  return std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}

template <class T>
void check_ids(const std::vector<T>& v, const char* kind, std::vector<std::string>& errors) {
  std::set<std::string> seen;
  for (const auto& t : v) {
    if (!valid_id(t.id)) errors.push_back(std::string(kind) + " id '" + t.id + "' must be 1-32 chars of [a-z0-9_]");
    if (!seen.insert(t.id).second) errors.push_back(std::string("duplicate ") + kind + " id '" + t.id + "'");
    if constexpr (requires { t.name; }) {
      if (t.name.empty() || t.name.size() > 48) errors.push_back(std::string(kind) + " '" + t.id + "': name must be 1-48 chars");
    }
  }
}

json read_json(const std::filesystem::path& path, std::vector<std::string>& errors) {
  std::ifstream in(path);
  if (!in) {
    errors.push_back("cannot open " + path.string());
    return json::object();
  }
  try {
    return json::parse(in);
  } catch (const json::exception& e) {
    errors.push_back(path.string() + ": invalid JSON: " + e.what());
    return json::object();
  }
}

const json& section(const json& j, const char* key) {
  static const json kEmpty = json::object();
  return j.is_object() && j.contains(key) && j.at(key).is_object() ? j.at(key) : kEmpty;
}

// Phase 24: rules.json "world", the clock and the climates. Malformed entries are errors; validate_content
// checks the values.
void parse_world(Parser& p, const json& wo, WorldRules& W) {
  const std::string ww = "rules.world";
  W.real_ms_per_game_minute = p.integer(wo, "real_ms_per_game_minute", ww, W.real_ms_per_game_minute, false);
  W.epoch_minute = p.integer(wo, "epoch_minute", ww, W.epoch_minute, false);
  // Hours are range-checked before they become minutes (no overflow); out of range gives -1, which the
  // validation reports.
  const auto hour = [&](const char* key, int fallback_minute) {
    const int h = p.integer(wo, key, ww, fallback_minute / 60, false);
    return h < 0 || h > 23 ? -1 : h * 60;
  };
  W.dawn_minute = hour("dawn_hour", W.dawn_minute);
  W.dusk_minute = hour("dusk_hour", W.dusk_minute);
  if (wo.contains("weather_kinds")) {
    const json& k = wo.at("weather_kinds");
    if (!k.is_array()) p.errors().push_back(ww + ".weather_kinds must be a list");
    else
      for (const json& v : k) {
        if (v.is_string()) W.weather_kinds.push_back(v.get<std::string>());
        else p.errors().push_back(ww + ".weather_kinds: every entry must be a string");
      }
  }
  if (wo.contains("climates")) {
    const json& cl = wo.at("climates");
    if (!cl.is_object()) p.errors().push_back(ww + ".climates must be an object");
    else
      for (const auto& [id, cj] : cl.items()) {
        const std::string wc = ww + ".climates." + id;
        if (!cj.is_object()) {
          p.errors().push_back(wc + " must be an object");
          continue;
        }
        if (id.empty()) {
          p.errors().push_back(ww + ".climates: a climate id must not be empty (an empty climate means no weather)");
          continue;
        }
        Climate c;
        c.id = id;
        const int spell_hours = p.integer(cj, "spell_hours", wc, 3, false);
        c.spell_minutes = spell_hours < 1 || spell_hours > 48 ? 0 : spell_hours * 60;  // 0: reported by validation
        const json& odds = section(cj, "odds");
        if (!cj.contains("odds") || !cj.at("odds").is_object()) p.errors().push_back(wc + ": 'odds' must be an object of weather kind -> weight");
        for (const auto& [kind, wt] : odds.items()) {
          // Range-checked as JSON before narrowing: a huge unsigned value must not wrap into 0..1000.
          if (!wt.is_number_integer() || (wt.is_number_unsigned() ? wt.get<std::uint64_t>() > 1000 : (wt.get<std::int64_t>() < 0 || wt.get<std::int64_t>() > 1000))) {
            p.errors().push_back(wc + ".odds." + kind + " must be a whole number 0..1000");
            continue;
          }
          c.odds.push_back({kind, wt.get<int>()});
        }
        W.climates.push_back(std::move(c));
      }
  }
  if (wo.contains("biomes")) {
    const json& b = wo.at("biomes");
    if (!b.is_object()) p.errors().push_back(ww + ".biomes must be an object of biome -> climate");
    else
      for (const auto& [biome, cv] : b.items()) {
        if (cv.is_string()) W.biomes.emplace_back(biome, cv.get<std::string>());
        else p.errors().push_back(ww + ".biomes." + biome + " must name a climate");
      }
  }
}

void parse_rules(Parser& p, const json& rules, Rules& r) {
  r.max_level = p.integer(rules, "max_level", "rules", 60);
  r.max_characters_per_account = p.integer(rules, "max_characters_per_account", "rules", 4);
  r.starting_coin = p.integer(rules, "starting_coin", "rules", 0, false);
  if (rules.is_object() && rules.contains("movement")) {
    const auto& m = rules.at("movement");
    r.movement.run_speed = p.num(m, "run_speed", "rules.movement", 7.0f);
    r.movement.input_budget_max = static_cast<std::uint32_t>(std::max(1, p.integer(m, "input_budget_max", "rules.movement", 4)));
    r.movement.desync_tolerance = p.num(m, "desync_tolerance", "rules.movement", 2.0f);
    r.movement.teleport_tolerance = p.num(m, "teleport_tolerance", "rules.movement", 1.5f);
    r.movement.road_speed_pct = p.opt(m, "road_speed_pct", "rules.movement", 0.0f);
  } else {
    p.errors().emplace_back("rules: missing 'movement'");
  }

  // The remaining sections are optional in the parser (defaults match content/rules.json);
  // tools/validate_content.py requires them in the shipped files. Present but malformed is an error.
  for (const char* key : {"xp", "con", "combat", "death", "mob_scaling", "spells", "pets", "songs", "stealth", "economy", "content", "world", "quests"})
    if (rules.is_object() && rules.contains(key) && !rules.at(key).is_object())
      p.errors().push_back(std::string("rules: '") + key + "' must be an object");
  for (const auto& [outer, inner] : {std::pair{"xp", "con_multipliers"}, std::pair{"xp", "pace"}, std::pair{"combat", "regen"}})
    if (const auto& o = section(rules, outer); o.contains(inner) && !o.at(inner).is_object())
      p.errors().push_back(std::string("rules.") + outer + ": '" + inner + "' must be an object");
  const auto& xp = section(rules, "xp");
  r.xp.base = p.dbl(xp, "base", "rules.xp", r.xp.base);
  r.xp.level_exponent = p.dbl(xp, "level_exponent", "rules.xp", r.xp.level_exponent);
  r.xp.growth = p.dbl(xp, "growth", "rules.xp", r.xp.growth);
  r.xp.kill_base = p.dbl(xp, "kill_base", "rules.xp", r.xp.kill_base);
  r.xp.group_bonus_per_member = p.dbl(xp, "group_bonus_per_member", "rules.xp", r.xp.group_bonus_per_member);
  r.xp.toughness_weight = p.dbl(xp, "toughness_weight", "rules.xp", r.xp.toughness_weight);
  r.xp.toughness_min = p.dbl(xp, "toughness_min", "rules.xp", r.xp.toughness_min);
  r.xp.toughness_max = p.dbl(xp, "toughness_max", "rules.xp", r.xp.toughness_max);
  if (r.xp.toughness_weight < 0.0 || r.xp.toughness_min <= 0.0 || r.xp.toughness_max < r.xp.toughness_min || r.xp.toughness_max > 100.0)
    p.errors().emplace_back("rules.xp: toughness_weight must be >= 0 and 0 < toughness_min <= toughness_max <= 100");
  const auto& pace = section(xp, "pace");
  r.xp.pace_from = p.integer(pace, "from_level", "rules.xp.pace", r.xp.pace_from, false);
  r.xp.pace_to = p.integer(pace, "to_level", "rules.xp.pace", r.xp.pace_to, false);
  r.xp.kill_pace = p.number(pace, "kills", "rules.xp.pace", r.xp.kill_pace, false);
  r.xp.quest_pace = p.number(pace, "quests", "rules.xp.pace", r.xp.quest_pace, false);
  const auto& cm = section(xp, "con_multipliers");
  const char* con_names[kConCount] = {"grey", "green", "blue", "white", "yellow", "red"};
  for (std::size_t i = 0; i < kConCount; ++i) r.xp.con_multipliers[i] = p.dbl(cm, con_names[i], "rules.xp.con_multipliers", r.xp.con_multipliers[i]);

  const auto& con = section(rules, "con");
  r.con.blue_divisor = p.integer(con, "blue_divisor", "rules.con", r.con.blue_divisor, false);
  r.con.green_divisor = p.integer(con, "green_divisor", "rules.con", r.con.green_divisor, false);

  const auto& c = section(rules, "combat");
  const std::string w = "rules.combat";
  auto& cr = r.combat;
  cr.gcd_seconds = p.opt(c, "gcd_seconds", w, cr.gcd_seconds);
  cr.melee_range = p.opt(c, "melee_range", w, cr.melee_range);
  cr.loot_range = p.opt(c, "loot_range", w, cr.loot_range);
  cr.event_radius = p.opt(c, "event_radius", w, cr.event_radius);
  cr.in_combat_seconds = p.opt(c, "in_combat_seconds", w, cr.in_combat_seconds);
  cr.base_hit_chance = p.opt(c, "base_hit_chance", w, cr.base_hit_chance);
  cr.hit_per_skill_point = p.opt(c, "hit_per_skill_point", w, cr.hit_per_skill_point);
  cr.hit_per_level = p.opt(c, "hit_per_level", w, cr.hit_per_level);
  cr.min_hit_chance = p.opt(c, "min_hit_chance", w, cr.min_hit_chance);
  cr.max_hit_chance = p.opt(c, "max_hit_chance", w, cr.max_hit_chance);
  cr.crit_multiplier = p.opt(c, "crit_multiplier", w, cr.crit_multiplier);
  cr.mitigation_base = p.opt(c, "mitigation_base", w, cr.mitigation_base);
  cr.mitigation_per_level = p.opt(c, "mitigation_per_level", w, cr.mitigation_per_level);
  cr.max_mitigation = p.opt(c, "max_mitigation", w, cr.max_mitigation);
  cr.avoid_skill_divisor = p.opt(c, "avoid_skill_divisor", w, cr.avoid_skill_divisor);
  cr.avoid_level_scale = p.opt(c, "avoid_level_scale", w, cr.avoid_level_scale);
  cr.avoid_base = p.opt(c, "avoid_base", w, cr.avoid_base);
  cr.max_avoid_chance = p.opt(c, "max_avoid_chance", w, cr.max_avoid_chance);
  cr.riposte_scale = p.opt(c, "riposte_scale", w, cr.riposte_scale);
  cr.double_attack_divisor = p.opt(c, "double_attack_divisor", w, cr.double_attack_divisor);
  cr.stun_level_margin = p.integer(c, "stun_level_margin", w, cr.stun_level_margin, false);
  cr.taunt_base_chance = p.opt(c, "taunt_base_chance", w, cr.taunt_base_chance);
  cr.taunt_per_level = p.opt(c, "taunt_per_level", w, cr.taunt_per_level);
  cr.skill_up_base = p.opt(c, "skill_up_base", w, cr.skill_up_base);
  cr.skill_up_scale = p.opt(c, "skill_up_scale", w, cr.skill_up_scale);
  cr.behind_arc_degrees = p.opt(c, "behind_arc_degrees", w, cr.behind_arc_degrees);
  cr.facing_arc_degrees = p.opt(c, "facing_arc_degrees", w, cr.facing_arc_degrees);
  cr.ranged_weapon_share = p.opt(c, "ranged_weapon_share", w, cr.ranged_weapon_share);
  cr.offhand_damage_mult = p.opt(c, "offhand_damage_mult", w, cr.offhand_damage_mult);
  cr.dual_wield_divisor = p.opt(c, "dual_wield_divisor", w, cr.dual_wield_divisor);
  cr.max_dual_wield_chance = p.opt(c, "max_dual_wield_chance", w, cr.max_dual_wield_chance);
  cr.enhanced_damage_max = p.opt(c, "enhanced_damage_max", w, cr.enhanced_damage_max);
  const auto& rg = section(c, "regen");
  const std::string wr = "rules.combat.regen";
  cr.regen.hp_base = p.opt(rg, "hp_base", wr, cr.regen.hp_base);
  cr.regen.hp_per_level = p.opt(rg, "hp_per_level", wr, cr.regen.hp_per_level);
  cr.regen.endurance_base = p.opt(rg, "endurance_base", wr, cr.regen.endurance_base);
  cr.regen.endurance_per_level = p.opt(rg, "endurance_per_level", wr, cr.regen.endurance_per_level);
  cr.regen.mana_base = p.opt(rg, "mana_base", wr, cr.regen.mana_base);
  cr.regen.mana_per_level = p.opt(rg, "mana_per_level", wr, cr.regen.mana_per_level);
  cr.regen.out_of_combat_multiplier = p.opt(rg, "out_of_combat_multiplier", wr, cr.regen.out_of_combat_multiplier);
  cr.regen.sitting_multiplier = p.opt(rg, "sitting_multiplier", wr, cr.regen.sitting_multiplier);

  const auto& d = section(rules, "death");
  const std::string wd = "rules.death";
  r.death.xp_loss_fraction = p.opt(d, "xp_loss_fraction", wd, r.death.xp_loss_fraction);
  r.death.min_level_for_xp_loss = p.integer(d, "min_level_for_xp_loss", wd, r.death.min_level_for_xp_loss, false);
  r.death.player_corpse_seconds = p.opt(d, "player_corpse_seconds", wd, r.death.player_corpse_seconds);
  r.death.mob_corpse_seconds = p.opt(d, "mob_corpse_seconds", wd, r.death.mob_corpse_seconds);
  r.death.empty_mob_corpse_seconds = p.opt(d, "empty_mob_corpse_seconds", wd, r.death.empty_mob_corpse_seconds);

  const auto& ms = section(rules, "mob_scaling");
  const std::string wm = "rules.mob_scaling";
  auto& m = r.mob_scaling;
  m.hp_base = p.opt(ms, "hp_base", wm, m.hp_base);
  m.hp_per_level = p.opt(ms, "hp_per_level", wm, m.hp_per_level);
  m.hp_quad = p.opt(ms, "hp_quad", wm, m.hp_quad);
  m.max_hit_base = p.opt(ms, "max_hit_base", wm, m.max_hit_base);
  m.max_hit_per_level = p.opt(ms, "max_hit_per_level", wm, m.max_hit_per_level);
  m.max_hit_quad = p.opt(ms, "max_hit_quad", wm, m.max_hit_quad);
  m.ac_per_level = p.opt(ms, "ac_per_level", wm, m.ac_per_level);
  m.skill_per_level = p.opt(ms, "skill_per_level", wm, m.skill_per_level);
  m.avoid_skill_per_level = p.opt(ms, "avoid_skill_per_level", wm, m.avoid_skill_per_level);
  m.chase_seconds = p.opt(ms, "chase_seconds", wm, m.chase_seconds);
  m.flee_seconds = p.opt(ms, "flee_seconds", wm, m.flee_seconds);
  m.aggro_scan_ticks = p.integer(ms, "aggro_scan_ticks", wm, m.aggro_scan_ticks, false);
  m.resist_base = p.opt(ms, "resist_base", wm, m.resist_base);
  m.resist_per_level = p.opt(ms, "resist_per_level", wm, m.resist_per_level);

  const auto& sp = section(rules, "spells");
  const std::string wsp = "rules.spells";
  auto& s = r.spells;
  s.tick_seconds = p.opt(sp, "tick_seconds", wsp, s.tick_seconds);
  s.buff_slots = p.integer(sp, "buff_slots", wsp, s.buff_slots, false);
  s.debuff_slots = p.integer(sp, "debuff_slots", wsp, s.debuff_slots, false);
  s.spellbook_size = p.integer(sp, "spellbook_size", wsp, s.spellbook_size, false);
  if (!sp.contains("gem_unlock_levels")) {
    // The defaults must still fit a lower level cap (explicit lists are validated as given).
    for (int& l : s.gem_unlock_levels) l = std::clamp(l, 1, std::max(1, r.max_level));
  } else {
    const auto& g = sp.at("gem_unlock_levels");
    if (!g.is_array()) {
      p.errors().emplace_back("rules.spells: 'gem_unlock_levels' must be an array of integers");
    } else {
      s.gem_unlock_levels.clear();
      for (const auto& v : g) {
        if (!v.is_number_integer()) {
          p.errors().emplace_back("rules.spells: 'gem_unlock_levels' must contain only integers");
          continue;
        }
        s.gem_unlock_levels.push_back(static_cast<int>(std::clamp<long long>(v.get<long long>(), -1, 1000)));
      }
    }
  }
  s.memorize_seconds = p.opt(sp, "memorize_seconds", wsp, s.memorize_seconds);
  s.move_interrupt_distance = p.opt(sp, "move_interrupt_distance", wsp, s.move_interrupt_distance);
  s.range_slack = p.opt(sp, "range_slack", wsp, s.range_slack);
  s.damage_spread = p.opt(sp, "damage_spread", wsp, s.damage_spread);
  s.resist_scale_base = p.opt(sp, "resist_scale_base", wsp, s.resist_scale_base);
  s.resist_scale_per_level = p.opt(sp, "resist_scale_per_level", wsp, s.resist_scale_per_level);
  s.resist_per_level_diff = p.opt(sp, "resist_per_level_diff", wsp, s.resist_per_level_diff);
  s.min_resist = p.opt(sp, "min_resist", wsp, s.min_resist);
  s.max_resist = p.opt(sp, "max_resist", wsp, s.max_resist);
  s.partial_resist_min = p.opt(sp, "partial_resist_min", wsp, s.partial_resist_min);
  s.concentration_base = p.opt(sp, "concentration_base", wsp, s.concentration_base);
  s.concentration_skill_bonus = p.opt(sp, "concentration_skill_bonus", wsp, s.concentration_skill_bonus);
  s.concentration_skill_scale = p.opt(sp, "concentration_skill_scale", wsp, s.concentration_skill_scale);
  s.concentration_damage_scale = p.opt(sp, "concentration_damage_scale", wsp, s.concentration_damage_scale);
  s.min_concentration = p.opt(sp, "min_concentration", wsp, s.min_concentration);
  s.max_concentration = p.opt(sp, "max_concentration", wsp, s.max_concentration);
  s.root_break_chance = p.opt(sp, "root_break_chance", wsp, s.root_break_chance);
  s.heal_aggro_radius = p.opt(sp, "heal_aggro_radius", wsp, s.heal_aggro_radius);
  s.buff_threat_per_level = p.opt(sp, "buff_threat_per_level", wsp, s.buff_threat_per_level);
  s.rez_offer_seconds = p.opt(sp, "rez_offer_seconds", wsp, s.rez_offer_seconds);
  s.rez_hp_pct = p.opt(sp, "rez_hp_pct", wsp, s.rez_hp_pct);
  s.max_area_targets = p.integer(sp, "max_area_targets", wsp, s.max_area_targets, false);
  s.meditate_bonus = p.opt(sp, "meditate_bonus", wsp, s.meditate_bonus);

  const auto& pe = section(rules, "pets");
  const std::string wpe = "rules.pets";
  auto& pr = r.pets;
  pr.follow_distance = p.opt(pe, "follow_distance", wpe, pr.follow_distance);
  pr.leash_distance = p.opt(pe, "leash_distance", wpe, pr.leash_distance);
  pr.assist_radius = p.opt(pe, "assist_radius", wpe, pr.assist_radius);
  pr.back_off_seconds = p.opt(pe, "back_off_seconds", wpe, pr.back_off_seconds);
  pr.charm_check_seconds = p.opt(pe, "charm_check_seconds", wpe, pr.charm_check_seconds);
  pr.charm_break_base = p.opt(pe, "charm_break_base", wpe, pr.charm_break_base);
  pr.charm_break_per_level = p.opt(pe, "charm_break_per_level", wpe, pr.charm_break_per_level);
  pr.charm_break_cha_scale = p.opt(pe, "charm_break_cha_scale", wpe, pr.charm_break_cha_scale);
  pr.min_charm_break = p.opt(pe, "min_charm_break", wpe, pr.min_charm_break);
  pr.max_charm_break = p.opt(pe, "max_charm_break", wpe, pr.max_charm_break);

  r.songs.pulse_seconds = p.opt(section(rules, "songs"), "pulse_seconds", "rules.songs", r.songs.pulse_seconds);

  const auto& st = section(rules, "stealth");
  const std::string wst = "rules.stealth";
  auto& sr = r.stealth;
  sr.sneak_speed_mult = p.opt(st, "sneak_speed_mult", wst, sr.sneak_speed_mult);
  sr.sneak_aggro_mult = p.opt(st, "sneak_aggro_mult", wst, sr.sneak_aggro_mult);
  sr.hide_base = p.opt(st, "hide_base", wst, sr.hide_base);
  sr.hide_per_skill = p.opt(st, "hide_per_skill", wst, sr.hide_per_skill);
  sr.feign_base = p.opt(st, "feign_base", wst, sr.feign_base);
  sr.feign_per_skill = p.opt(st, "feign_per_skill", wst, sr.feign_per_skill);
  sr.feign_per_level = p.opt(st, "feign_per_level", wst, sr.feign_per_level);
  sr.pick_base = p.opt(st, "pick_base", wst, sr.pick_base);
  sr.pick_per_skill = p.opt(st, "pick_per_skill", wst, sr.pick_per_skill);
  sr.pick_per_level = p.opt(st, "pick_per_level", wst, sr.pick_per_level);
  sr.min_chance = p.opt(st, "min_chance", wst, sr.min_chance);
  sr.max_chance = p.opt(st, "max_chance", wst, sr.max_chance);

  const auto& ec = section(rules, "economy");
  const std::string wec = "rules.economy";
  auto& er = r.economy;
  er.buy_base = p.opt(ec, "buy_base", wec, er.buy_base);
  er.buy_per_cha = p.opt(ec, "buy_per_cha", wec, er.buy_per_cha);
  er.min_buy = p.opt(ec, "min_buy", wec, er.min_buy);
  er.max_buy = p.opt(ec, "max_buy", wec, er.max_buy);
  er.sell_base = p.opt(ec, "sell_base", wec, er.sell_base);
  er.sell_per_cha = p.opt(ec, "sell_per_cha", wec, er.sell_per_cha);
  er.min_sell = p.opt(ec, "min_sell", wec, er.min_sell);
  er.max_sell = p.opt(ec, "max_sell", wec, er.max_sell);
  er.buyback_slots = p.integer(ec, "buyback_slots", wec, er.buyback_slots, false);
  er.npc_range = p.opt(ec, "npc_range", wec, er.npc_range);
  er.bank_slots = p.integer(ec, "bank_slots", wec, er.bank_slots, false);
  er.trade_range = p.opt(ec, "trade_range", wec, er.trade_range);
  er.trade_invite_seconds = p.opt(ec, "trade_invite_seconds", wec, er.trade_invite_seconds);
  er.auction_fee_pct = p.opt(ec, "auction_fee_pct", wec, er.auction_fee_pct);
  er.auction_min_fee = p.integer(ec, "auction_min_fee", wec, er.auction_min_fee, false);
  er.auction_hours = p.opt(ec, "auction_hours", wec, er.auction_hours);
  er.auction_max_listings = p.integer(ec, "auction_max_listings", wec, er.auction_max_listings, false);
  er.auction_page_size = p.integer(ec, "auction_page_size", wec, er.auction_page_size, false);
  er.loot_roll_seconds = p.opt(ec, "loot_roll_seconds", wec, er.loot_roll_seconds);
  er.round_robin_free_seconds = p.opt(ec, "round_robin_free_seconds", wec, er.round_robin_free_seconds);
  er.loot_party_max = p.integer(ec, "loot_party_max", wec, er.loot_party_max, false);

  const auto& qr = section(rules, "quests");
  r.quests.daily_offers = p.integer(qr, "daily_offers", "rules.quests", r.quests.daily_offers, false);
  r.quests.daily_reset_hour = p.integer(qr, "daily_reset_hour", "rules.quests", r.quests.daily_reset_hour, false);

  const auto& cn = section(rules, "content");
  r.content.min_class_abilities = p.integer(cn, "min_class_abilities", "rules.content", r.content.min_class_abilities, false);
  r.content.max_level_gap = p.integer(cn, "max_level_gap", "rules.content", r.content.max_level_gap, false);
  r.content.min_items = p.integer(cn, "min_items", "rules.content", r.content.min_items, false);
  parse_world(p, section(rules, "world"), r.world);
}

std::optional<EffectType> effect_type(const std::string& s) {
  static const std::map<std::string, EffectType, std::less<>> kTypes{
      {"damage", EffectType::Damage},       {"stun", EffectType::Stun},
      {"threat", EffectType::Threat},       {"taunt", EffectType::Taunt},
      {"buff", EffectType::Buff},           {"heal_pct", EffectType::HealPct},
      {"restore_endurance_pct", EffectType::RestoreEndurancePct}, {"area_threat", EffectType::AreaThreat},
      {"heal", EffectType::Heal},           {"dot", EffectType::Dot},
      {"hot", EffectType::Hot},             {"debuff", EffectType::Debuff},
      {"slow", EffectType::Slow},           {"snare", EffectType::Snare},
      {"root", EffectType::Root},           {"mez", EffectType::Mez},
      {"fear", EffectType::Fear},           {"dispel", EffectType::Dispel},
      {"resurrect", EffectType::Resurrect}, {"teleport", EffectType::Teleport},
      {"restore_mana_pct", EffectType::RestoreManaPct},
      {"summon_pet", EffectType::SummonPet}, {"charm", EffectType::Charm},
      {"illusion", EffectType::Illusion},    {"summon_item", EffectType::SummonItem},
      {"lifetap", EffectType::Lifetap},      {"drain", EffectType::Drain},
      {"feign_death", EffectType::FeignDeath}, {"hide", EffectType::Hide},
      {"sneak", EffectType::Sneak},          {"threat_drop", EffectType::ThreatDrop},
      {"track", EffectType::Track},          {"pick_lock", EffectType::PickLock},
      {"hp_to_mana", EffectType::HpToMana}, {"mount", EffectType::Mount}};
  auto it = kTypes.find(s);
  if (it == kTypes.end()) return std::nullopt;
  return it->second;
}

std::optional<BuffStat> buff_stat(const std::string& s) {
  static const std::map<std::string, BuffStat, std::less<>> kStats{
      {"damage_taken_pct", BuffStat::DamageTakenPct}, {"melee_damage_pct", BuffStat::MeleeDamagePct},
      {"crit_chance_pct", BuffStat::CritChancePct},   {"ac", BuffStat::Ac},
      {"max_hp", BuffStat::MaxHp},                    {"max_mana", BuffStat::MaxMana},
      {"hp_regen", BuffStat::HpRegen},                {"mana_regen", BuffStat::ManaRegen},
      {"str", BuffStat::Str}, {"sta", BuffStat::Sta}, {"agi", BuffStat::Agi}, {"dex", BuffStat::Dex},
      {"wis", BuffStat::Wis}, {"int", BuffStat::Int}, {"cha", BuffStat::Cha},
      {"attack_speed_pct", BuffStat::AttackSpeedPct}, {"move_speed_pct", BuffStat::MoveSpeedPct},
      {"resist_magic", BuffStat::ResistMagic},        {"resist_fire", BuffStat::ResistFire},
      {"resist_cold", BuffStat::ResistCold},          {"resist_poison", BuffStat::ResistPoison},
      {"resist_disease", BuffStat::ResistDisease},    {"resist_all", BuffStat::ResistAll},
      {"damage_shield", BuffStat::DamageShield},      {"threat_pct", BuffStat::ThreatPct},
      {"invisible", BuffStat::Invisible}};
  auto it = kStats.find(s);
  if (it == kStats.end()) return std::nullopt;
  return it->second;
}

std::optional<ResistType> resist_type(const std::string& s) {
  for (std::size_t i = 0; i < kResistCount; ++i)
    if (s == resist_name(static_cast<ResistType>(i))) return static_cast<ResistType>(i);
  return std::nullopt;
}

std::optional<TargetType> target_type(const std::string& s) {
  static const std::map<std::string, TargetType, std::less<>> kTargets{
      {"enemy", TargetType::Enemy}, {"self", TargetType::Self},   {"friendly", TargetType::Friendly},
      {"group", TargetType::Group}, {"area", TargetType::Area},   {"corpse", TargetType::Corpse},
      {"pet", TargetType::Pet}};
  auto it = kTargets.find(s);
  if (it == kTargets.end()) return std::nullopt;
  return it->second;
}

// `class_ability`: an entry of abilities.json, used through Zone::use_ability (the only path that checks facing).
AbilityDef parse_ability(Parser& p, const json& j, const std::string& w, bool spell, bool class_ability = false) {
  AbilityDef a;
  a.spell = spell;
  a.id = p.str(j, "id", w);
  a.name = p.str(j, "name", w);
  a.class_id = p.str(j, "class", w);
  a.level = p.integer(j, "level", w, 1);
  a.type = p.str(j, "type", w);
  a.description = p.str(j, "description", w, false);
  a.skill = p.str(j, "skill", w, false);
  if (a.passive()) {
    if (spell) p.errors().push_back(w + ": spells cannot be passive");
    if (a.skill.empty()) p.errors().push_back(w + ": passive abilities must name a skill");
    return a;
  }
  a.song = p.boolean(j, "song", w, false, false);
  a.position = p.str(j, "position", w, false);
  const std::string res = p.str(j, "resource", w, false, spell && !a.song ? "mana" : "none");
  if (res == "endurance") a.resource = Resource::Endurance;
  else if (res == "mana") a.resource = Resource::Mana;
  else if (res == "none") a.resource = Resource::None;
  else p.errors().push_back(w + ": resource must be none, endurance, or mana");
  a.cost = p.integer(j, "cost", w, 0);
  a.cast_time = p.num(j, "cast_time", w, 0.0f);
  a.cooldown = p.num(j, "cooldown", w, 0.0f);
  a.gcd = p.boolean(j, "gcd", w, true);
  a.range = p.num(j, "range", w, 0.0f);
  if (const auto t = target_type(p.str(j, "target", w))) a.target = *t;
  else p.errors().push_back(w + ": target must be enemy, self, friendly, group, area, corpse, or pet");
  if (const auto r = resist_type(p.str(j, "resist", w, false, "none"))) a.resist = *r;
  else p.errors().push_back(w + ": resist must be none, magic, fire, cold, poison, or disease");
  a.resist_adjust = p.integer(j, "resist_adjust", w, 0, false);
  a.stack_group = p.str(j, "stack_group", w, false, a.id);
  a.rank = p.integer(j, "rank", w, 1, false);
  a.radius = p.opt(j, "radius", w, 0.0f);
  a.max_targets = p.integer(j, "max_targets", w, 0, false);
  a.requires_body = p.str(j, "requires_body", w, false);
  a.requires_weapon = p.str(j, "requires_weapon", w, false);
  a.outdoors = p.boolean(j, "outdoors", w, false, false);
  // Phase 21: kicks, bashes, shots and poisoned strikes are weapon attacks; spells, songs, item effects, mob
  // spells and calls such as taunts are not. A user on the move needs a weapon attack's target in front.
  const bool weapon_attack = class_ability && !a.spell && !a.song && a.target == TargetType::Enemy &&
                             (a.type == "nuke" || a.type == "cc" || a.type == "debuff" || a.type == "dot");
  a.facing = p.boolean(j, "facing", w, weapon_attack, false);
  if (a.facing && (!class_ability || a.spell || a.song || a.target != TargetType::Enemy))  // only use_ability checks it
    p.errors().push_back(w + ": 'facing' applies only to enemy-target class abilities (abilities.json), not spells, songs or item effects");
  if (!j.contains("effects") || !j.at("effects").is_array() || j.at("effects").empty()) {
    p.errors().push_back(w + ": effects must be a non-empty array");
    return a;
  }
  const auto& effects = j.at("effects");
  for (std::size_t k = 0; k < effects.size(); ++k) {
    const auto& e = effects[k];
    const std::string we = w + ".effects[" + std::to_string(k) + "]";
    EffectDef ef;
    const auto t = effect_type(p.str(e, "type", we));
    if (!t) {
      p.errors().push_back(we + ": unknown effect type");
      continue;
    }
    ef.type = *t;
    ef.base = p.opt(e, "base", we, 0.0f);
    ef.per_level = p.opt(e, "per_level", we, 0.0f);
    ef.max = p.opt(e, "max", we, 0.0f);
    ef.value = p.opt(e, "value", we, 0.0f);
    ef.duration = p.opt(e, "duration", we, 0.0f);
    ef.radius = p.opt(e, "radius", we, 0.0f);
    ef.tick = p.opt(e, "tick", we, 0.0f);
    ef.max_target_level = p.integer(e, "max_target_level", we, 0, false);
    ef.destination = p.str(e, "destination", we, false);
    ef.form = p.boolean(e, "form", we, false, false);
    // One reference per effect, named for what it points at.
    int refs = 0;
    for (const char* key : {"pet", "item", "model"})
      if (e.is_object() && e.contains(key)) {
        ef.ref = p.str(e, key, we);
        ++refs;
      }
    if (refs > 1) p.errors().push_back(we + ": an effect names at most one of pet, item, or model");
    if (ef.type == EffectType::Buff || ef.type == EffectType::Debuff) {
      const auto st = buff_stat(p.str(e, "stat", we));
      if (!st) p.errors().push_back(we + ": unknown buff stat");
      else ef.stat = *st;
    }
    if (ef.type == EffectType::Slow) ef.stat = BuffStat::AttackSpeedPct;
    if (ef.type == EffectType::Snare) ef.stat = BuffStat::MoveSpeedPct;
    a.effects.push_back(ef);
  }
  return a;
}

std::optional<EquipSlot> equip_slot(std::string_view s) {
  for (std::size_t i = 0; i < kEquipSlotNames.size(); ++i)
    if (s == kEquipSlotNames[i]) return static_cast<EquipSlot>(i);
  return std::nullopt;
}

// Bits for an item "slots" name: "wrist", "finger" and "ear" cover both of a pair.
std::uint32_t slot_bits(std::string_view s) {
  auto bit = [](EquipSlot e) { return 1u << static_cast<unsigned>(e); };
  if (s == "wrist") return bit(EquipSlot::Wrist1) | bit(EquipSlot::Wrist2);
  if (s == "finger") return bit(EquipSlot::Finger1) | bit(EquipSlot::Finger2);
  if (s == "ear") return bit(EquipSlot::Ear1) | bit(EquipSlot::Ear2);
  if (s == "wrist1" || s == "wrist2" || s == "finger1" || s == "finger2" || s == "ear1" || s == "ear2") return 0;
  if (const auto e = equip_slot(s)) return bit(*e);
  return 0;
}

ItemDef parse_item(Parser& p, const json& j, const std::string& w) {
  ItemDef it;
  it.id = p.str(j, "id", w);
  it.name = p.str(j, "name", w);
  it.kind = p.str(j, "kind", w);
  it.stack = p.integer(j, "stack", w, 1);
  it.value = p.integer(j, "value", w, 0);
  it.rarity = p.str(j, "rarity", w, false, "common");
  it.description = p.str(j, "description", w, false);
  it.spell = p.str(j, "spell", w, false);
  it.visual = p.str(j, "visual", w, false);
  it.summoned = p.boolean(j, "summoned", w, false, false);
  if (j.is_object() && j.contains("slots")) it.slots = p.str_list(j, "slots", w);
  for (const auto& sl : it.slots) {
    const std::uint32_t b = slot_bits(sl);
    if (b == 0) p.error(cat({w, ": unknown slot '", sl, "'"}));
    it.slot_mask |= b;
  }
  it.armor = p.str(j, "armor", w, false);
  it.weapon = p.str(j, "weapon", w, false);
  it.damage = p.integer(j, "damage", w, 0, false);
  it.delay = p.opt(j, "delay", w, 0.0f);
  it.range = p.opt(j, "range", w, 0.0f);
  it.ac = p.integer(j, "ac", w, 0, false);
  it.hp = p.integer(j, "hp", w, 0, false);
  it.mana = p.integer(j, "mana", w, 0, false);
  it.endurance = p.integer(j, "endurance", w, 0, false);
  if (j.is_object() && j.contains("stats")) {
    if (!j.at("stats").is_object()) p.error(w + ": stats must be an object");
    else it.stats = p.stats(j.at("stats"), w + ".stats", StatBlock{0, 0, 0, 0, 0, 0, 0}, false);
  }
  if (j.is_object() && j.contains("resists")) {
    const auto& rs = j.at("resists");
    if (!rs.is_object()) {
      p.error(w + ": resists must be an object");
    } else {
      for (const auto& [k, v] : rs.items()) {
        const auto rt = resist_type(k);
        if (!rt || *rt == ResistType::None) {
          p.error(cat({w, ".resists: unknown resist '", k, "'"}));
          continue;
        }
        it.resists[static_cast<std::size_t>(*rt)] = p.integer(rs, k.c_str(), w + ".resists", 0);
      }
    }
  }
  it.haste = p.integer(j, "haste", w, 0, false);
  for (const char* key : {"proc", "click"})
    if (j.is_object() && j.contains(key) && !j.at(key).is_object()) p.error(w + ": '" + key + "' must be an object");
  if (j.is_object() && j.contains("proc") && j.at("proc").is_object()) {
    const auto& pr = j.at("proc");
    it.proc.effect = p.str(pr, "effect", w + ".proc");
    it.proc.rate = p.num(pr, "rate", w + ".proc", 0.0f);
  }
  if (j.is_object() && j.contains("click") && j.at("click").is_object()) {
    const auto& cl = j.at("click");
    it.click.effect = p.str(cl, "effect", w + ".click");
    it.click.cast_time = p.opt(cl, "cast_time", w + ".click", 0.0f);
    it.click.recast = p.opt(cl, "recast", w + ".click", 0.0f);
  }
  if (j.is_object() && j.contains("keepsake")) {  // Phase 63
    const auto& k = j.at("keepsake");
    if (!k.is_object()) p.error(w + ": 'keepsake' must be an object");
    it.keepsake.hp = p.opt(k, "hp", w + ".keepsake", 0.0f);
    it.keepsake.damage = p.opt(k, "damage", w + ".keepsake", 0.0f);
    it.keepsake.heal = p.opt(k, "heal", w + ".keepsake", 0.0f);
  }
  it.no_trade = p.boolean(j, "no_trade", w, false, false);
  it.lore = p.boolean(j, "lore", w, false, false);
  it.magic = p.boolean(j, "magic", w, false, false);
  if (j.is_object() && j.contains("classes")) it.classes = p.str_list(j, "classes", w);
  if (j.is_object() && j.contains("races")) it.races = p.str_list(j, "races", w);
  it.req_level = p.integer(j, "req_level", w, 0, false);
  it.bag_slots = p.integer(j, "bag_slots", w, 0, false);
  it.source = p.str(j, "source", w, false);
  it.tradeskill = p.str(j, "tradeskill", w, false);
  return it;
}

// Per-effect checks that do not need the rest of the content.
void check_effect(const AbilityDef& a, const EffectDef& e, std::vector<std::string>& out) {
  const std::string w = "ability '" + a.id + "': ";
  const bool lasting = is_lasting(e.type);
  if (lasting && (e.duration <= 0.0f || e.duration > 86400.0f)) out.push_back(w + "lasting effects need a duration of (0, 86400] s");
  if (e.type == EffectType::Stun && (e.duration <= 0.0f || e.duration > 30.0f)) out.push_back(w + "stun duration must be (0, 30] s");
  if (e.type == EffectType::AreaThreat && e.radius <= 0.0f) out.push_back(w + "area_threat radius must be > 0");
  if ((e.type == EffectType::Slow || e.type == EffectType::Snare) && (e.value <= 0.0f || e.value > 90.0f))
    out.push_back(w + "slow/snare value is a percentage in (0, 90]");
  if ((e.type == EffectType::Dot || e.type == EffectType::Hot || e.type == EffectType::Heal) && e.base <= 0.0f && e.per_level <= 0.0f)
    out.push_back(w + "heal/dot/hot needs a positive base or per_level");
  if ((e.type == EffectType::Dot || e.type == EffectType::Hot) && e.tick != 0.0f && (e.tick < 1.0f || e.tick > e.duration))
    out.push_back(w + "dot/hot tick must be at least 1 s and no longer than the duration");
  if (e.max < 0.0f) out.push_back(w + "effect max must be >= 0");
  if (e.type == EffectType::Dispel && (e.value < 1.0f || e.value > 15.0f)) out.push_back(w + "dispel value (count) must be 1..15");
  if (e.type == EffectType::Resurrect && (e.value <= 0.0f || e.value > 100.0f)) out.push_back(w + "resurrect value (XP percent) must be (0, 100]");
  if ((e.type == EffectType::RestoreManaPct || e.type == EffectType::RestoreEndurancePct || e.type == EffectType::HealPct) &&
      (e.value <= 0.0f || e.value > 100.0f))
    out.push_back(w + "restore/heal percentages must be (0, 100]");
  if (e.type == EffectType::Teleport && e.destination.empty()) out.push_back(w + "teleport needs a destination");
  if (e.max_target_level < 0 || e.max_target_level > 255) out.push_back(w + "max_target_level must be 0..255");
  if (e.type == EffectType::SummonPet && (e.ref.empty() || (e.base <= 0.0f && e.per_level <= 0.0f)))
    out.push_back(w + "summon_pet needs a pet and a positive base or per_level (the pet's level)");
  if (e.type == EffectType::SummonItem && (e.ref.empty() || e.value < 1.0f || e.value > 100.0f || e.duration < 0.0f || e.duration > 86400.0f))
    out.push_back(w + "summon_item needs an item, a count (value) of 1..100, and a duration of 0..86400 s");
  if (e.type == EffectType::Illusion && e.ref.empty()) out.push_back(w + "illusion needs a model");
  if (e.type == EffectType::Mount && (e.ref.empty() || e.value <= 0.0f || e.value > 100.0f || !a.outdoors || a.target != TargetType::Self))
    out.push_back(w + "mount needs a model, a speed (value) of (0, 100] percent, target self and outdoors");
  if (e.form && e.type != EffectType::Mount) out.push_back(w + "only a mount can be a form");
  if ((e.type == EffectType::Lifetap || e.type == EffectType::Drain) && (e.base <= 0.0f && e.per_level <= 0.0f))
    out.push_back(w + "lifetap/drain needs a positive base or per_level");
  if ((e.type == EffectType::Lifetap || e.type == EffectType::Drain || e.type == EffectType::ThreatDrop) && (e.value < 0.0f || e.value > 100.0f))
    out.push_back(w + "lifetap/drain/threat_drop value is a percentage in [0, 100]");
  if (e.type == EffectType::ThreatDrop && e.value <= 0.0f) out.push_back(w + "threat_drop needs a value");
  if ((e.type == EffectType::FeignDeath || e.type == EffectType::Hide || e.type == EffectType::Sneak) && a.target != TargetType::Self)
    out.push_back(w + "feign_death, hide, and sneak target self");
  if ((e.type == EffectType::Track || e.type == EffectType::HpToMana) && a.target != TargetType::Self)
    out.push_back(w + "track and hp_to_mana target self");
  if (e.type == EffectType::Track && e.radius <= 0.0f) out.push_back(w + "track needs a radius");
  if (e.type == EffectType::HpToMana && e.base <= 0.0f && e.per_level <= 0.0f) out.push_back(w + "hp_to_mana needs a positive base or per_level");
  if ((e.type == EffectType::Charm || e.type == EffectType::PickLock) && a.target != TargetType::Enemy)
    out.push_back(w + "charm and pick_lock need an enemy (targeted) ability");
  // Polarity: beneficial spells cannot harm their target and detrimental spells cannot help it.
  static const std::set<EffectType> kHarm{EffectType::Damage, EffectType::Stun, EffectType::Taunt, EffectType::Dot,
                                          EffectType::Debuff, EffectType::Slow, EffectType::Snare, EffectType::Root,
                                          EffectType::Mez, EffectType::Fear, EffectType::Charm, EffectType::Lifetap,
                                          EffectType::Drain};
  // Effects only the beneficial resolver applies: on a detrimental spell they would silently do nothing.
  static const std::set<EffectType> kHelp{EffectType::Heal,           EffectType::Hot,           EffectType::Resurrect,
                                          EffectType::HealPct,        EffectType::RestoreManaPct, EffectType::RestoreEndurancePct,
                                          EffectType::Teleport,       EffectType::SummonPet,     EffectType::SummonItem,
                                          EffectType::Illusion,       EffectType::FeignDeath,    EffectType::Hide,
                                          EffectType::Sneak,          EffectType::Track,         EffectType::HpToMana,
                                          EffectType::Mount};
  if (a.beneficial() && kHarm.contains(e.type)) out.push_back(w + "a beneficial spell cannot carry harmful effects");
  if (!a.beneficial() && kHelp.contains(e.type)) out.push_back(w + "a detrimental spell cannot heal, restore, teleport, summon, or resurrect");
  if (a.target == TargetType::Corpse && e.type != EffectType::Resurrect) out.push_back(w + "a corpse-target spell can only resurrect");
  if (a.spell && !a.beneficial() && e.type == EffectType::Buff) out.push_back(w + "use 'debuff' for stat changes on enemies");
  if (a.spell && a.beneficial() && e.type == EffectType::Debuff) out.push_back(w + "use 'buff' for stat changes on friends");
}

}  // namespace

const SkillCap* ClassDef::skill(std::string_view skill_id) const {
  for (const auto& [sid, cap] : skills)
    if (sid == skill_id) return &cap;
  return nullptr;
}

const RaceDef* Content::find_race(std::string_view id) const { return find_by_id(races, id); }
const ClassDef* Content::find_class(std::string_view id) const { return find_by_id(classes, id); }
bool equip_slot_from(std::string_view name, EquipSlot& out) {
  const auto s = equip_slot(name);
  if (s) out = *s;
  return s.has_value();
}

const CityDef* Content::find_city(std::string_view id) const { return find_by_id(cities, id); }
const ZoneDef* Content::find_zone(std::string_view id) const { return find_by_id(zones, id); }
const SkillDef* Content::find_skill(std::string_view id) const { return find_by_id(skills, id); }
const AbilityDef* Content::find_ability(std::string_view id) const { return find_by_id(abilities, id); }
const AbilityDef* Content::find_spell(std::string_view id) const { return find_by_id(spells, id); }
const NpcDef* Content::find_npc(std::string_view id) const { return find_by_id(npcs, id); }
const NpcDef* Content::walking_npc(std::string_view zone, std::string_view mob) const {
  for (const auto& n : npcs)
    if (!n.walks.empty() && n.walks == mob && n.zone == zone) return &n;
  return nullptr;
}
SpawnHours Content::npc_hours(const NpcDef& n) const {
  if (const ZoneDef* z = n.walks.empty() ? nullptr : find_zone(n.zone))
    for (const auto& sp : z->spawns)
      if (sp.mob == n.walks) return sp.hours;
  return SpawnHours::Any;
}
const PetDef* Content::find_pet(std::string_view id) const { return find_by_id(pets, id); }
const ModelDef* Content::find_model(std::string_view id) const { return find_by_id(models, id); }
const ItemVisualDef* Content::find_item_visual(std::string_view id) const { return find_by_id(item_visuals, id); }
const ItemDef* Content::find_item(std::string_view id) const {
  if (!item_index_.empty()) {
    // The index stores positions, verified here, so a stale index can only miss (then the scan finds it).
    if (auto it = item_index_.find(std::string(id)); it != item_index_.end() && it->second < items.size() && items[it->second].id == id)
      return &items[it->second];
  }
  return find_by_id(items, id);
}
const AbilityDef* Content::find_item_effect(std::string_view id) const { return find_by_id(item_effects, id); }
const AbilityDef* Content::find_mob_spell(std::string_view id) const { return find_by_id(mob_spells, id); }
const FactionDef* Content::find_faction(std::string_view id) const { return find_by_id(factions, id); }

int FactionDef::standing_for(std::string_view race, int earned) const {
  int s = base + earned;
  for (const auto& [r, v] : race_mods)
    if (r == race) s += v;
  return clamp_standing(s);
}

void Content::index_items() {
  item_index_.clear();
  item_index_.reserve(items.size());
  for (std::size_t i = 0; i < items.size(); ++i) item_index_.emplace(items[i].id, i);
}
const LootTable* Content::find_loot(std::string_view id) const { return find_by_id(loot_tables, id); }
const MobDef* Content::find_mob(std::string_view id) const { return find_by_id(mobs, id); }

std::vector<const AbilityDef*> Content::abilities_for(std::string_view class_id) const {
  std::vector<const AbilityDef*> out;
  for (const auto& a : abilities)
    if (a.class_id == class_id) out.push_back(&a);
  std::stable_sort(out.begin(), out.end(), [](const AbilityDef* a, const AbilityDef* b) { return a->level < b->level; });
  return out;
}

std::vector<const AbilityDef*> Content::spells_for(std::string_view class_id) const {
  std::vector<const AbilityDef*> out;
  for (const auto& a : spells)
    if (a.class_id == class_id) out.push_back(&a);
  std::stable_sort(out.begin(), out.end(), [](const AbilityDef* a, const AbilityDef* b) { return a->level < b->level; });
  return out;
}

const ItemDef* Content::scroll_for(std::string_view spell_id) const {
  for (const auto& it : items)
    if (it.kind == "scroll" && it.spell == spell_id) return &it;
  return nullptr;
}

bool is_lasting(EffectType t) {
  switch (t) {
    case EffectType::Buff: case EffectType::Debuff: case EffectType::Slow: case EffectType::Snare:
    case EffectType::Root: case EffectType::Mez: case EffectType::Fear: case EffectType::Dot: case EffectType::Hot:
    case EffectType::Charm: case EffectType::Illusion: case EffectType::Drain: case EffectType::Mount:
      return true;
    default:
      return false;
  }
}

bool AbilityDef::has(EffectType t) const {
  return std::any_of(effects.begin(), effects.end(), [&](const EffectDef& e) { return e.type == t; });
}

float AbilityDef::lasting_seconds() const {
  float d = 0.0f;
  for (const auto& e : effects)
    if (is_lasting(e.type)) d = std::max(d, e.duration);
  return d;
}

const char* resist_name(ResistType r) {
  switch (r) {
    case ResistType::None: return "none";
    case ResistType::Magic: return "magic";
    case ResistType::Fire: return "fire";
    case ResistType::Cold: return "cold";
    case ResistType::Poison: return "poison";
    case ResistType::Disease: return "disease";
  }
  return "none";
}

namespace {

// models.json (models, animation_maps, item_visuals) and appearance.json (races, classes).
void parse_visuals(Parser& p, const ContentDocs& docs, Content& c) {
  if (const auto* list = p.list(docs.models, "models", "models.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "models[" + std::to_string(i) + "]";
      ModelDef m;
      m.id = p.str(j, "id", w);
      p.str(j, "scene", w);  // client path ("" = placeholder); checked by tools/validate_content.py
      m.scale = p.opt(j, "scale", w, 1.0f);
      m.nameplate_height = p.num(j, "nameplate_height", w, 2.2f);
      m.collision_radius = p.num(j, "collision_radius", w, 0.5f);
      m.animations = p.str(j, "animations", w, false);
      c.models.push_back(std::move(m));
    }
    if (const auto* maps = p.list(docs.models, "animation_maps", "models.json")) {
      for (std::size_t i = 0; i < maps->size(); ++i) {
        const auto& j = (*maps)[i];
        const std::string w = "animation_maps[" + std::to_string(i) + "]";
        AnimationMapDef a;
        a.id = p.str(j, "id", w);
        if (!j.is_object() || !j.contains("clips") || !j.at("clips").is_object()) p.error(w + ": 'clips' must be an object");
        c.animation_maps.push_back(std::move(a));
      }
    }
    if (const auto* vis = p.list(docs.models, "item_visuals", "models.json")) {
      for (std::size_t i = 0; i < vis->size(); ++i) {
        const auto& j = (*vis)[i];
        const std::string w = "item_visuals[" + std::to_string(i) + "]";
        ItemVisualDef v;
        v.id = p.str(j, "id", w);
        p.str(j, "scene", w);
        v.slot = p.str(j, "slot", w);
        if (v.slot == kStockSlot) v.scale = p.opt(j, "scale", w, 1.0f);  // (elsewhere it may be a vector; the client's alone)
        v.seat = p.opt(j, "seat", w, 0.0f);
        c.item_visuals.push_back(std::move(v));
      }
    }
  }
  if (const auto* list = p.list(docs.appearance, "races", "appearance.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "appearance.races[" + std::to_string(i) + "]";
      RaceAppearance r;
      r.race = p.str(j, "race", w);
      for (std::size_t g = 0; g < kGenders.size(); ++g) {
        const std::string wg = w + "." + kGenders[g];
        if (!j.is_object() || !j.contains(kGenders[g]) || !j.at(kGenders[g]).is_object()) {
          p.error(wg + ": missing object");
          continue;
        }
        const auto& gj = j.at(kGenders[g]);
        r.models[g] = p.str(gj, "model", wg);
        if (!gj.contains("outfits")) continue;
        if (!gj.at("outfits").is_object()) {
          p.error(wg + ": 'outfits' must be an object of armour type -> look");
          continue;
        }
        for (const auto& [armor, look] : gj.at("outfits").items()) {
          const auto at = std::find_if(kArmorTypes.begin(), kArmorTypes.end(), [&](const char* k) { return armor == k; });
          if (at == kArmorTypes.end() || !look.is_object()) {
            p.error(cat({wg, ".outfits.", armor, ": must be an armour type (cloth, leather, chain, plate) -> object"}));
            continue;
          }
          if (look.contains("model"))
            r.outfit_models[g][static_cast<std::size_t>(at - kArmorTypes.begin())] = p.str(look, "model", wg + ".outfits." + armor);
        }
      }
      c.race_appearance.push_back(std::move(r));
    }
  }
  if (const auto* list = p.list(docs.appearance, "classes", "appearance.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "appearance.classes[" + std::to_string(i) + "]";
      ClassAppearance a;
      a.class_id = p.str(j, "class", w);
      if (j.is_object() && j.contains("held")) {
        if (!j.at("held").is_object()) {
          p.error(w + ": 'held' must be an object of slot -> item id");
        } else {
          for (const auto& [slot, item] : j.at("held").items()) {
            if (!item.is_string()) {
              p.error(cat({w, ".held.", slot, ": must be an item id"}));
              continue;
            }
            a.held.emplace_back(slot, item.get<std::string>());
          }
        }
      }
      c.class_appearance.push_back(std::move(a));
    }
  }
}

bool valid_slot(const std::string& s) {
  return std::any_of(kAttachSlots.begin(), kAttachSlots.end(), [&](const char* k) { return s == k; });
}

// Model, animation map, item visual and appearance checks. Skipped when no models are defined at all
// (unit tests that build partial content); load_content() requires models.json on disk.
void validate_visuals(const Content& c, std::vector<std::string>& e) {
  if (c.models.empty()) return;
  check_ids(c.models, "model", e);
  check_ids(c.animation_maps, "animation map", e);
  check_ids(c.item_visuals, "item visual", e);
  for (const auto& m : c.models) {
    const std::string w = "model '" + m.id + "': ";
    if (m.scale < 0.05f || m.scale > 20.0f) e.push_back(w + "scale must be 0.05..20");
    if (m.nameplate_height < 0.2f || m.nameplate_height > 30.0f) e.push_back(w + "nameplate_height must be 0.2..30");
    if (m.collision_radius < 0.05f || m.collision_radius > 15.0f) e.push_back(w + "collision_radius must be 0.05..15");
    if (!m.animations.empty() && !find_by_id(c.animation_maps, m.animations))
      e.push_back(w + "unknown animation map '" + m.animations + "'");
  }
  // Phase 43: a "carry" visual is held in both arms by a camp member bringing something home (no item shows one).
  for (const auto& v : c.item_visuals)
    if (!valid_slot(v.slot) && v.slot != kCarrySlot && v.slot != kStockSlot && v.slot != kWareSlot && v.slot != kCookSlot)
      e.push_back("item visual '" + v.id + "': slot must be main_hand, off_hand, back, head, carry, stock, ware or cook");
  for (const auto& v : c.item_visuals) {  // Phase 48
    if (v.seat != 0.0f && v.slot != kStockSlot) e.push_back("item visual '" + v.id + "': only a stock visual has a seat");
    if (v.seat < 0.0f || v.seat > 3.0f) e.push_back("item visual '" + v.id + "': seat must be 0..3");
    if (v.scale < 0.05f || v.scale > 20.0f) e.push_back("item visual '" + v.id + "': scale must be 0.05..20");
  }
  for (const auto& it : c.items) {
    if (it.visual.empty()) continue;
    const ItemVisualDef* v = c.find_item_visual(it.visual);
    if (!v) e.push_back("item '" + it.id + "': unknown visual '" + it.visual + "'");
    else if (v->slot == kCarrySlot) e.push_back("item '" + it.id + "': visual '" + it.visual + "' is carried in the arms, not worn");
    else if (v->slot == kStockSlot) e.push_back("item '" + it.id + "': visual '" + it.visual + "' is left by a camp's fire, not worn");
    else if (v->slot == kWareSlot) e.push_back("item '" + it.id + "': visual '" + it.visual + "' lies on a hawker's tray, it is not worn");
    else if (v->slot == kCookSlot) e.push_back("item '" + it.id + "': visual '" + it.visual + "' cooks over a camp's fire, it is not worn");
  }
  for (const auto& b : c.social.barks)
    for (const auto& f : b.finds) {
      const ItemVisualDef* v = c.find_item_visual(f.carry);
      if (!v) e.push_back("social.town.barks '" + b.id + "': find '" + f.carry + "': unknown item visual");
      else if (v->slot != kCarrySlot) e.push_back("social.town.barks '" + b.id + "': find '" + f.carry + "': its visual's slot must be carry");
      if (f.has_meal()) {  // Phase 55
        const std::string wm = "social.town.barks '" + b.id + "': find '" + f.carry + "': meal ";
        const ItemVisualDef* ck = c.find_item_visual(f.meal.cook);
        if (!ck) e.push_back(wm + "cook: unknown item visual '" + f.meal.cook + "'");
        else if (ck->slot != kCookSlot) e.push_back(wm + "cook '" + f.meal.cook + "': its slot must be cook");
        const ItemVisualDef* po = c.find_item_visual(f.meal.portion);
        if (!po) e.push_back(wm + "portion: unknown item visual '" + f.meal.portion + "'");
        else if (po->slot != kCarrySlot) e.push_back(wm + "portion '" + f.meal.portion + "': its slot must be carry");
        if (const std::string& kept = f.meal.breakfast.kept; !kept.empty()) {  // Phase 57
          const ItemVisualDef* kv = c.find_item_visual(kept);
          if (!kv) e.push_back(wm + "breakfast kept: unknown item visual '" + kept + "'");
          else if (kv->slot != kStockSlot) e.push_back(wm + "breakfast kept '" + kept + "': its slot must be stock");
        }
      }
      if (f.left.empty()) continue;  // Phase 44: nothing left by the fire
      const ItemVisualDef* l = c.find_item_visual(f.left);
      if (!l) e.push_back("social.town.barks '" + b.id + "': find '" + f.carry + "': unknown left visual '" + f.left + "'");
      else if (l->slot != kStockSlot) e.push_back("social.town.barks '" + b.id + "': find '" + f.carry + "': its left visual's slot must be stock");
      else if (f.use == CampUse::Sit && l->seat <= 0.0f)  // Phase 48
        e.push_back("social.town.barks '" + b.id + "': find '" + f.carry + "': its left visual '" + f.left + "' has no seat to sit on");
    }
  for (const auto& m : c.mobs) {
    if (!c.find_model(m.model)) e.push_back("mob '" + m.id + "': unknown model '" + m.model + "'");
    for (const auto& id : m.loads) {  // Phase 47
      if (id.empty() || id.size() > 32) e.push_back("mob '" + m.id + "': a load must be an item visual id of 1-32 characters");
      const ItemVisualDef* v = c.find_item_visual(id);
      if (!v) e.push_back("mob '" + m.id + "': load '" + id + "': unknown item visual");
      else if (v->slot != kCarrySlot) e.push_back("mob '" + m.id + "': load '" + id + "': its visual's slot must be carry");
    }
  }
  for (const auto& n : c.npcs) {
    if (!c.find_model(n.model)) e.push_back("npc '" + n.id + "': unknown model '" + n.model + "'");
    for (const auto& ware : n.wares) {  // Phase 49: every ware shows on the tray
      const std::string w = "npc '" + n.id + "': ware '" + ware.item + "': ";
      const ItemVisualDef* v = ware.shows.empty() || ware.shows.size() > 32 ? nullptr : c.find_item_visual(ware.shows);
      if (ware.shows.empty() || ware.shows.size() > 32) e.push_back(w + "shows must be an item visual id of 1-32 characters");
      else if (!v) e.push_back(w + "shows unknown item visual '" + ware.shows + "'");
      else if (v->slot != kWareSlot) e.push_back(w + "shows '" + ware.shows + "', whose slot is not ware");
    }
  }
  // Corpses restored from the database use the generic humanoid model.
  if (!c.find_model("humanoid")) e.emplace_back("models.json: a 'humanoid' model is required (restored player corpses use it)");
  std::set<std::string> seen;
  for (const auto& r : c.race_appearance) {
    const std::string w = "appearance race '" + r.race + "': ";
    if (!c.find_race(r.race)) e.push_back(w + "unknown race");
    if (!seen.insert(r.race).second) e.push_back(w + "listed twice");
    for (std::size_t g = 0; g < kGenders.size(); ++g)
    {
      if (!r.models[g].empty() && !c.find_model(r.models[g]))
        e.push_back(w + kGenders[g] + " uses unknown model '" + r.models[g] + "'");
      for (std::size_t a = 0; a < kArmorTypes.size(); ++a)
        if (const std::string& m = r.outfit_models[g][a]; !m.empty() && !c.find_model(m))
          e.push_back(cat({w, kGenders[g], " ", kArmorTypes[a], " outfit uses unknown model '", m, "'"}));
    }
  }
  for (const auto& r : c.races)
    if (!seen.contains(r.id)) e.push_back("race '" + r.id + "': no entry in appearance.json");
  seen.clear();
  for (const auto& a : c.class_appearance) {
    const std::string w = "appearance class '" + a.class_id + "': ";
    if (!c.find_class(a.class_id)) e.push_back(w + "unknown class");
    if (!seen.insert(a.class_id).second) e.push_back(w + "listed twice");
    for (const auto& [slot, item] : a.held) {
      if (!valid_slot(slot)) e.push_back(cat({w, "held slot '", slot, "' must be main_hand, off_hand, back or head"}));
      const ItemDef* it = c.find_item(item);
      if (!it) {
        e.push_back(cat({w, "holds unknown item '", item, "'"}));
      } else if (it->visual.empty()) {
        e.push_back(cat({w, "holds item '", item, "', which has no visual"}));
      } else if (const ItemVisualDef* v = c.find_item_visual(it->visual); v && v->slot != slot) {
        e.push_back(cat({w, "item '", item, "' belongs in ", v->slot, ", not ", slot}));
      }
    }
  }
}

}  // namespace

namespace content_detail {

NpcDef parse_npc(Parser& p, const json& j, const std::string& w) {
  NpcDef n;
  n.id = p.str(j, "id", w);
  n.name = p.str(j, "name", w);
  n.role = p.str(j, "role", w);
  n.model = p.str(j, "model", w, false, "humanoid");
  n.level = p.integer(j, "level", w, 50, false);
  n.zone = p.str(j, "zone", w);
  n.x = p.num(j, "x", w, 0.0f);
  n.z = p.num(j, "z", w, 0.0f);
  n.yaw = p.opt(j, "yaw", w, 0.0f);
  if (j.is_object() && j.contains("classes")) n.classes = p.str_list(j, "classes", w);
  if (j.is_object() && j.contains("sells")) n.sells = p.str_list(j, "sells", w);
  n.greeting = p.str(j, "greeting", w, false);
  n.lock_level = p.integer(j, "lock_level", w, 0, false);
  n.band_min = p.integer(j, "band_min", w, 0, false);
  n.band_max = p.integer(j, "band_max", w, 0, false);
  n.faction = p.str(j, "faction", w, false);
  n.station = p.str(j, "station", w, false);
  if (j.is_object() && j.contains("travel")) {
    const auto& tr = j.at("travel");
    if (!tr.is_array()) p.error(w + ": travel must be an array");
    for (std::size_t k = 0; tr.is_array() && k < tr.size(); ++k) {
      const std::string wt = w + ".travel[" + std::to_string(k) + "]";
      TravelOptionDef t;
      t.dest = p.str(tr[k], "dest", wt);
      t.fee = p.integer(tr[k], "fee", wt, 0, false);
      t.delay = p.opt(tr[k], "delay", wt, 0.0f);
      n.travel.push_back(std::move(t));
    }
  }
  auto goods = [&](const json& lines, const std::string& wl, std::vector<VendorStock>& out) {
    if (!lines.is_array()) p.error(wl + " must be an array");
    for (std::size_t k = 0; lines.is_array() && k < lines.size(); ++k) {
      const std::string ws = wl + "[" + std::to_string(k) + "]";
      VendorStock v;
      v.item = p.str(lines[k], "item", ws);
      v.count = p.integer(lines[k], "count", ws, -1, false);
      v.restock = p.opt(lines[k], "restock", ws, 0.0f);
      v.shows = p.str(lines[k], "shows", ws, false);
      out.push_back(std::move(v));
    }
  };
  if (j.is_object() && j.contains("stock")) goods(j.at("stock"), w + ".stock", n.stock);
  n.walks = p.str(j, "walks", w, false);  // Phase 46
  n.offers = p.str(j, "offers", w, false);  // Phase 50
  n.keeper = p.str(j, "keeper", w, false);
  if (j.is_object() && j.contains("tray")) {
    const auto& tray = j.at("tray");
    if (!tray.is_object() || !tray.contains("wares")) {
      p.error(w + ".tray must be an object with 'lines' and 'wares'");
    } else {
      n.tray_lines = p.integer(tray, "lines", w + ".tray", 0);
      goods(tray.at("wares"), w + ".tray.wares", n.wares);
    }
  }
  return n;
}

}  // namespace content_detail

Content parse_content(const ContentDocs& docs) {
  std::vector<std::string> errors;
  Parser p(errors);
  Content c;
  parse_rules(p, docs.rules, c.rules);

  // Skill defaults first: classes merge them with their own overrides.
  std::vector<std::pair<std::string, SkillCap>> default_skills;
  if (const auto* list = p.list(docs.skills, "skills", "skills.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "skills[" + std::to_string(i) + "]";
      SkillDef s;
      s.id = p.str(j, "id", w);
      s.name = p.str(j, "name", w);
      s.kind = p.str(j, "kind", w);
      s.description = p.str(j, "description", w, false);
      c.skills.push_back(std::move(s));
    }
    if (docs.skills.contains("defaults") && !docs.skills.at("defaults").is_object()) errors.emplace_back("skills.json: 'defaults' must be an object");
    const auto& defs = section(docs.skills, "defaults");
    for (const auto& [k, v] : defs.items()) default_skills.emplace_back(k, p.skill_cap(v, "skills.defaults." + k));
  }

  if (const auto* list = p.list(docs.races, "races", "races.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "races[" + std::to_string(i) + "]";
      RaceDef r;
      r.id = p.str(j, "id", w);
      r.name = p.str(j, "name", w);
      r.description = p.str(j, "description", w, false);
      r.allowed_classes = p.str_list(j, "allowed_classes", w);
      r.cities = p.str_list(j, "cities", w);
      if (j.is_object() && j.contains("stats")) r.stats = p.stats(j.at("stats"), w + ".stats", r.stats, true);
      c.races.push_back(std::move(r));
    }
  }
  if (const auto* list = p.list(docs.classes, "classes", "classes.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "classes[" + std::to_string(i) + "]";
      ClassDef d;
      d.id = p.str(j, "id", w);
      d.name = p.str(j, "name", w);
      d.archetype = p.str(j, "archetype", w);
      d.description = p.str(j, "description", w, false);
      for (const char* key : {"combat", "skills"})
        if (j.is_object() && j.contains(key) && !j.at(key).is_object()) errors.push_back(w + ": '" + key + "' must be an object");
      const auto& cb = section(j, "combat");
      const std::string wc = w + ".combat";
      auto& k = d.combat;
      k.hp_base = p.opt(cb, "hp_base", wc, k.hp_base);
      k.hp_per_level = p.opt(cb, "hp_per_level", wc, k.hp_per_level);
      k.mana_base = p.opt(cb, "mana_base", wc, k.mana_base);
      k.mana_per_level = p.opt(cb, "mana_per_level", wc, k.mana_per_level);
      k.endurance_base = p.opt(cb, "endurance_base", wc, k.endurance_base);
      k.endurance_per_level = p.opt(cb, "endurance_per_level", wc, k.endurance_per_level);
      k.ac_per_level = p.opt(cb, "ac_per_level", wc, k.ac_per_level);
      k.weapon_damage_base = p.opt(cb, "weapon_damage_base", wc, k.weapon_damage_base);
      k.weapon_damage_per_level = p.opt(cb, "weapon_damage_per_level", wc, k.weapon_damage_per_level);
      k.weapon_delay = p.opt(cb, "weapon_delay", wc, k.weapon_delay);
      k.crit_chance = p.opt(cb, "crit_chance", wc, k.crit_chance);
      k.threat_mult = p.opt(cb, "threat_mult", wc, k.threat_mult);
      k.weapon_mult = p.opt(cb, "weapon_mult", wc, k.weapon_mult);
      k.unarmed_mult = p.opt(cb, "unarmed_mult", wc, k.unarmed_mult);
      d.armor = p.str(j, "armor", w, false, d.armor);
      if (j.is_object() && j.contains("weapons")) d.weapons = p.str_list(j, "weapons", w);
      if (cb.contains("stats")) k.stats = p.stats(cb.at("stats"), wc + ".stats", StatBlock{}, false);
      if (j.is_object() && j.contains("starter_spells")) d.starter_spells = p.str_list(j, "starter_spells", w);
      if (j.is_object() && j.contains("starting_items")) {
        if (!j.at("starting_items").is_array()) {
          errors.push_back(w + ": starting_items must be an array");
        } else {
          const auto& kit = j.at("starting_items");
          for (std::size_t k2 = 0; k2 < kit.size(); ++k2) {
            const std::string wk = w + ".starting_items[" + std::to_string(k2) + "]";
            ClassDef::StartingItem si;
            si.item = p.str(kit[k2], "item", wk);
            si.count = p.integer(kit[k2], "count", wk, 1, false);
            si.equip = p.boolean(kit[k2], "equip", wk, false, false);
            d.starting_items.push_back(std::move(si));
          }
        }
      }
      d.skills = default_skills;
      for (const auto& [sid, v] : section(j, "skills").items()) {
        std::string where = w;
        where += ".skills.";
        where += sid;
        const SkillCap cap = p.skill_cap(v, where);
        auto it = std::find_if(d.skills.begin(), d.skills.end(), [&](const auto& e) { return e.first == sid; });
        if (it != d.skills.end()) it->second = cap;
        else d.skills.emplace_back(sid, cap);
      }
      c.classes.push_back(std::move(d));
    }
  }
  if (const auto* list = p.list(docs.cities, "cities", "cities.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "cities[" + std::to_string(i) + "]";
      CityDef d;
      d.id = p.str(j, "id", w);
      d.name = p.str(j, "name", w);
      d.description = p.str(j, "description", w, false);
      d.zone = p.str(j, "zone", w);
      d.spawn = p.spawn(j, "spawn", w);
      d.first_quest = p.str(j, "first_quest", w, false);
      c.cities.push_back(std::move(d));
    }
  }
  content_detail::parse_zones(p, docs, c);
  content_detail::parse_travel(p, docs, c);
  content_detail::parse_quests(p, docs, c);
  content_detail::parse_social(p, docs, c);
  content_detail::parse_crafts(p, docs, c);
  content_detail::parse_companions(p, docs, c);
  content_detail::parse_looks(p, docs, c);
  content_detail::parse_events(p, docs, c);
  content_detail::parse_delves(p, docs, c);
  content_detail::parse_halls(p, docs, c);
  content_detail::parse_homes(p, docs, c);
  if (const auto* list = p.list(docs.abilities, "abilities", "abilities.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) c.abilities.push_back(parse_ability(p, (*list)[i], "abilities[" + std::to_string(i) + "]", false, true));
  }
  if (const auto* list = p.list(docs.spells, "spells", "spells.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) c.spells.push_back(parse_ability(p, (*list)[i], "spells[" + std::to_string(i) + "]", true));
  }
  if (const auto* list = p.list(docs.items, "items", "items.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) c.items.push_back(parse_item(p, (*list)[i], "items[" + std::to_string(i) + "]"));
  }
  if (const auto* list = p.list(docs.item_effects, "effects", "item_effects.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      AbilityDef a = parse_ability(p, (*list)[i], "item_effects[" + std::to_string(i) + "]", false);
      a.item_effect = true;
      c.item_effects.push_back(std::move(a));
    }
  }
  if (const auto* list = p.list(docs.factions, "factions", "factions.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "factions[" + std::to_string(i) + "]";
      FactionDef f;
      f.id = p.str(j, "id", w);
      f.name = p.str(j, "name", w);
      f.description = p.str(j, "description", w, false);
      f.base = p.integer(j, "default", w, 0, false);
      auto pairs = [&](const char* key, std::vector<std::pair<std::string, int>>& out) {
        if (!j.is_object() || !j.contains(key)) return;
        const auto& o = j.at(key);
        if (!o.is_object()) {
          errors.push_back(w + ": '" + key + "' must be an object of id -> integer");
          return;
        }
        for (const auto& [k, v] : o.items()) out.emplace_back(k, p.integer(o, k.c_str(), w + "." + key, 0));
      };
      pairs("race_mods", f.race_mods);
      pairs("hits", f.hits);
      c.factions.push_back(std::move(f));
    }
  }
  if (const auto* list = p.list(docs.mob_spells, "spells", "mob_spells.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      AbilityDef a = parse_ability(p, (*list)[i], "mob_spells[" + std::to_string(i) + "]", false);
      a.item_effect = true;  // cast by something that never learns it
      c.mob_spells.push_back(std::move(a));
    }
  }
  if (const auto* list = p.list(docs.loot, "loot_tables", "loot.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "loot_tables[" + std::to_string(i) + "]";
      LootTable t;
      t.id = p.str(j, "id", w);
      t.coin_min = p.integer(j, "coin_min", w, 0);
      t.coin_max = p.integer(j, "coin_max", w, 0);
      t.max_drops = p.integer(j, "max_drops", w, 1);
      if (j.is_object() && j.contains("drops") && j.at("drops").is_array()) {
        const auto& drops = j.at("drops");
        for (std::size_t k = 0; k < drops.size(); ++k) {
          const std::string wd = w + ".drops[" + std::to_string(k) + "]";
          LootDrop d;
          d.item = p.str(drops[k], "item", wd);
          d.chance = p.num(drops[k], "chance", wd, 0.0f);
          d.min = p.integer(drops[k], "min", wd, 1);
          d.max = p.integer(drops[k], "max", wd, 1);
          t.drops.push_back(std::move(d));
        }
      } else {
        errors.push_back(w + ": drops must be an array");
      }
      if (j.is_object() && j.contains("pools")) {
        const auto& pools = j.at("pools");
        if (!pools.is_array()) errors.push_back(w + ": pools must be an array");
        for (std::size_t k = 0; pools.is_array() && k < pools.size(); ++k) {
          const std::string wp = w + ".pools[" + std::to_string(k) + "]";
          LootPool pool;
          pool.rolls = p.integer(pools[k], "rolls", wp, 1, false);
          pool.chance = p.opt(pools[k], "chance", wp, 1.0f);
          if (!pools[k].is_object() || !pools[k].contains("entries") || !pools[k].at("entries").is_array()) {
            errors.push_back(wp + ": entries must be an array");
          } else {
            const auto& es = pools[k].at("entries");
            for (std::size_t q = 0; q < es.size(); ++q) {
              const std::string we = wp + ".entries[" + std::to_string(q) + "]";
              LootPoolEntry en;
              en.item = p.str(es[q], "item", we, false);
              en.weight = p.num(es[q], "weight", we, 1.0f);
              en.min = p.integer(es[q], "min", we, 1, false);
              en.max = p.integer(es[q], "max", we, en.min, false);
              pool.entries.push_back(std::move(en));
            }
          }
          t.pools.push_back(std::move(pool));
        }
      }
      c.loot_tables.push_back(std::move(t));
    }
  }
  if (const auto* list = p.list(docs.mobs, "mobs", "mobs.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "mobs[" + std::to_string(i) + "]";
      MobDef m;
      m.id = p.str(j, "id", w);
      m.name = p.str(j, "name", w);
      m.level = p.integer(j, "level", w, 1);
      m.model = p.str(j, "model", w);
      m.scale = p.num(j, "scale", w, 1.0f);
      m.hp_mult = p.num(j, "hp_mult", w, 1.0f);
      m.damage_mult = p.num(j, "damage_mult", w, 1.0f);
      m.attack_delay = p.num(j, "attack_delay", w, 2.5f);
      m.run_speed = p.num(j, "run_speed", w, 6.0f);
      m.aggro_radius = p.num(j, "aggro_radius", w, 0.0f);
      m.assist = p.boolean(j, "assist", w, false);
      m.assist_radius = p.num(j, "assist_radius", w, 0.0f);
      m.faction = p.str(j, "faction", w);
      m.flee_hp_pct = p.num(j, "flee_hp_pct", w, 0.0f);
      m.wander_radius = p.num(j, "wander_radius", w, 0.0f);
      m.leash_radius = p.num(j, "leash_radius", w, 80.0f);
      m.respawn_seconds = p.num(j, "respawn_seconds", w, 60.0f);
      m.stun_immune = p.boolean(j, "stun_immune", w, false);
      m.charm_immune = p.boolean(j, "charm_immune", w, false, false);
      m.spell_mult = p.opt(j, "spell_mult", w, 1.0f);
      m.guard = p.boolean(j, "guard", w, false, false);
      m.civilian = p.boolean(j, "civilian", w, false, false);
      m.practice = p.boolean(j, "practice", w, false, false);
      if (j.is_object() && j.contains("loads")) m.loads = p.str_list(j, "loads", w);  // Phase 47
      m.keeps_load = p.boolean(j, "keeps_load", w, false, false);
      m.barks = p.str(j, "barks", w, false);
      m.loot = p.str(j, "loot", w, false);
      m.body = p.str(j, "body", w, false, "humanoid");
      m.named = p.boolean(j, "named", w, false, false);
      m.boss = p.boolean(j, "boss", w, false, false);
      if (j.is_object() && j.contains("specials")) {
        const auto& sp = j.at("specials");
        if (!sp.is_array()) errors.push_back(w + ": specials must be an array");
        for (std::size_t k = 0; sp.is_array() && k < sp.size(); ++k) {
          const std::string ws = w + ".specials[" + std::to_string(k) + "]";
          static const std::pair<const char*, MobSpecialType> kTypes[] = {
              {"proc", MobSpecialType::Proc},       {"cast", MobSpecialType::Cast},        {"aoe", MobSpecialType::Aoe},
              {"enrage", MobSpecialType::Enrage},   {"enrage_timer", MobSpecialType::EnrageTimer},
              {"rampage", MobSpecialType::Rampage}, {"summon", MobSpecialType::Summon},    {"adds", MobSpecialType::Adds},
              {"support", MobSpecialType::Support}, {"stage", MobSpecialType::Stage},
              {"bond", MobSpecialType::Bond}};
          MobSpecial s;
          const std::string type = p.str(sp[k], "type", ws);
          bool known = false;
          for (const auto& [name, t] : kTypes)
            if (type == name) {
              s.type = t;
              known = true;
            }
          if (!known && !type.empty()) errors.push_back(ws + ": unknown special type '" + type + "'");
          s.effect = p.str(sp[k], "effect", ws, false);
          s.chance = p.opt(sp[k], "chance", ws, 0.0f);
          s.every = p.opt(sp[k], "every", ws, 0.0f);
          s.range = p.opt(sp[k], "range", ws, 0.0f);
          s.below = p.opt(sp[k], "below", ws, 0.0f);
          s.value = p.opt(sp[k], "value", ws, 0.0f);
          s.seconds = p.opt(sp[k], "seconds", ws, 0.0f);
          s.mob = p.str(sp[k], "mob", ws, false);
          s.count = p.integer(sp[k], "count", ws, 1, false);
          s.on_self = p.str(sp[k], "center", ws, false, "target") == "self";
          s.warn = p.opt(sp[k], "warn", ws, 0.0f);
          s.width = p.opt(sp[k], "width", ws, 0.0f);
          s.arms = p.integer(sp[k], "arms", ws, 1, false);
          s.spots = p.integer(sp[k], "spots", ws, 1, false);
          s.charge = p.boolean(sp[k], "charge", ws, false, false);
          s.need = p.integer(sp[k], "need", ws, 0, false);
          s.apart = p.opt(sp[k], "apart", ws, 0.0f);
          s.stacks = p.integer(sp[k], "stacks", ws, 1, false);
          if (const std::string kind = p.str(sp[k], "kind", ws, false, "leave"); !parse_strike_kind(kind, s.kind))
            errors.push_back(ws + ": unknown kind '" + kind + "'");
          s.name = p.str(sp[k], "name", ws, false);
          s.from = p.opt(sp[k], "from", ws, 1.0f);
          s.until = p.opt(sp[k], "until", ws, 0.0f);
          if (const std::string shape = p.str(sp[k], "shape", ws, false, "circle"); !parse_strike_shape(shape, s.shape))
            errors.push_back(ws + ": unknown shape '" + shape + "'");
          s.message = p.str(sp[k], "message", ws, false);
          if (sp[k].is_object() && sp[k].contains("at")) {
            const auto& at = sp[k].at("at");
            if (!at.is_array()) errors.push_back(ws + ": 'at' must be an array of health fractions");
            for (std::size_t q = 0; at.is_array() && q < at.size(); ++q) {
              if (!at[q].is_number()) {
                errors.push_back(ws + ": 'at' must be an array of health fractions");
                continue;
              }
              s.at.push_back(at[q].get<float>());
            }
          }
          m.specials.push_back(std::move(s));
        }
      }
      if (j.is_object() && j.contains("resists")) {
        const auto& rs = j.at("resists");
        if (!rs.is_object()) {
          errors.push_back(w + ": resists must be an object");
        } else {
          for (const auto& [k, v] : rs.items()) {
            const auto rt = resist_type(k);
            if (!rt || *rt == ResistType::None) {
              errors.push_back(cat({w, ".resists: unknown resist '", k, "'"}));
              continue;
            }
            m.resists[static_cast<std::size_t>(*rt)] = p.integer(rs, k.c_str(), w + ".resists", -1);
          }
        }
      }
      c.mobs.push_back(std::move(m));
    }
  }

  if (const auto* list = p.list(docs.npcs, "npcs", "npcs.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) c.npcs.push_back(content_detail::parse_npc(p, (*list)[i], "npcs[" + std::to_string(i) + "]"));
  }

  if (const auto* list = p.list(docs.pets, "pets", "pets.json")) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      const auto& j = (*list)[i];
      const std::string w = "pets[" + std::to_string(i) + "]";
      PetDef d;
      d.id = p.str(j, "id", w);
      d.name = p.str(j, "name", w);
      d.variant = p.str(j, "variant", w);
      d.model = p.str(j, "model", w);
      d.body = p.str(j, "body", w, false, d.body);
      d.scale = p.opt(j, "scale", w, d.scale);
      d.hp_mult = p.opt(j, "hp_mult", w, d.hp_mult);
      d.damage_mult = p.opt(j, "damage_mult", w, d.damage_mult);
      d.attack_delay = p.opt(j, "attack_delay", w, d.attack_delay);
      d.run_speed = p.opt(j, "run_speed", w, d.run_speed);
      d.threat_mult = p.opt(j, "threat_mult", w, d.threat_mult);
      d.damage_shield_per_level = p.opt(j, "damage_shield_per_level", w, d.damage_shield_per_level);
      d.description = p.str(j, "description", w, false);
      if (j.is_object() && j.contains("resists")) {
        const auto& rs = j.at("resists");
        if (!rs.is_object()) {
          errors.push_back(w + ": resists must be an object");
        } else {
          for (const auto& [k, v] : rs.items()) {
            const auto rt = resist_type(k);
            if (!rt || *rt == ResistType::None) {
              errors.push_back(cat({w, ".resists: unknown resist '", k, "'"}));
              continue;
            }
            d.resists[static_cast<std::size_t>(*rt)] = p.integer(rs, k.c_str(), w + ".resists", -1);
          }
        }
      }
      c.pets.push_back(std::move(d));
    }
  }

  parse_visuals(p, docs, c);

  if (!errors.empty()) throw_errors(errors);
  content_detail::finalize_world(c, errors);
  if (!errors.empty()) throw_errors(errors);
  c.index_items();
  // Mobs take their body radius from their model (melee reach scales with it).
  for (auto& m : c.mobs) {
    if (const ModelDef* md = c.find_model(m.model)) m.collision_radius = md->collision_radius;
    if (!m.barks.empty()) m.bark_set = c.social.find_barks(m.barks);  // Phase 37 (an unknown set is reported below)
  }
  content_detail::find_carriers(c);
  auto problems = validate_content(c);
  if (!problems.empty()) throw_errors(problems);
  return c;
}

namespace {

bool listed(const std::vector<std::string>& v, std::string_view x) { return std::find(v.begin(), v.end(), x) != v.end(); }

template <std::size_t N>
bool one_of(const std::array<const char*, N>& names, std::string_view x) {
  return std::any_of(names.begin(), names.end(), [&](const char* n) { return x == n; });
}

void validate_item_effects(const Content& c, std::vector<std::string>& e) {
  check_ids(c.item_effects, "item effect", e);
  for (const auto& a : c.item_effects) {
    const std::string w = "item effect '" + a.id + "': ";
    if (c.find_spell(a.id) || c.find_ability(a.id)) e.push_back(w + "id is also a spell or ability id");
    if (a.passive() || a.song) e.push_back(w + "item effects cannot be passive or songs");
    if (a.resource != Resource::None || a.cost != 0) e.push_back(w + "item effects cost nothing");
    if (a.cast_time != 0.0f) e.push_back(w + "the item sets the cast time (click.cast_time), not the effect");
    if (a.level != 1) e.push_back(w + "level must be 1 (the item's req_level gates it)");
    if ((a.target == TargetType::Enemy || a.target == TargetType::Corpse) && a.range <= 0.0f) e.push_back(w + "enemy targets need a range");
    if (a.target == TargetType::Area && a.radius <= 0.0f) e.push_back(w + "area effects need a radius");
    if (a.target == TargetType::Corpse) e.push_back(w + "items cannot resurrect");
    if (!valid_id(a.stack_group)) e.push_back(w + "stack_group must be 1-32 chars of [a-z0-9_]");
    for (const auto& ef : a.effects) {
      check_effect(a, ef, e);
      if (ef.type == EffectType::SummonPet || ef.type == EffectType::Charm || ef.type == EffectType::Resurrect ||
          ef.type == EffectType::Teleport || ef.type == EffectType::PickLock || ef.type == EffectType::FeignDeath)
        e.push_back(w + "items cannot summon pets, charm, resurrect, teleport, pick locks, or feign death");
      if (ef.type == EffectType::SummonItem) {
        const ItemDef* it = c.find_item(ef.ref);
        if (!it || !it->summoned) e.push_back(w + "summon_item needs a summoned item");
        else if (ef.value > static_cast<float>(it->stack)) e.push_back(w + "summons more than one stack holds");
      }
      if (ef.type == EffectType::Mount && !ef.ref.empty() && !c.find_model(ef.ref) && !c.models.empty())
        e.push_back(w + "mount '" + ef.ref + "' is not a model");
    }
  }
}

void validate_items(const Content& c, std::vector<std::string>& e) {
  const auto& R = c.rules;
  int non_scrolls = 0;
  for (const auto& it : c.items) {
    const std::string w = "item '" + it.id + "': ";
    if (it.kind != "scroll") ++non_scrolls;
    if (!one_of(kItemKinds, it.kind)) e.push_back(w + "unknown kind '" + it.kind + "'");
    if (!one_of(kRarities, it.rarity)) e.push_back(w + "rarity must be common, uncommon, rare, or epic");
    if (it.stack < 1 || it.stack > 1000) e.push_back(w + "stack must be 1..1000");
    if (it.value < 0 || it.value > 100000000) e.push_back(w + "value must be 0..100000000");
    if (it.description.size() > 256) e.push_back(w + "description must be at most 256 chars");
    if ((it.kind == "scroll") != !it.spell.empty()) e.push_back(w + "scrolls (and only scrolls) name a spell");
    if ((it.kind == "book") != !it.tradeskill.empty()) e.push_back(w + "books (and only books) name a tradeskill");
    if (it.kind == "book" && it.stack != 1) e.push_back(w + "a book does not stack");
    if ((it.kind == "keepsake") != it.keepsake.any()) e.push_back(w + "keepsakes (and only keepsakes) add something to a companion");
    if (it.kind == "keepsake" && (it.stack != 1 || it.equippable())) e.push_back(w + "a keepsake does not stack and is not worn");
    for (const float s : {it.keepsake.hp, it.keepsake.damage, it.keepsake.heal})
      if (!(s >= 0.0f && s <= 0.5f)) e.push_back(w + "a keepsake adds shares of 0..0.5");
    if (!it.spell.empty() && !c.find_spell(it.spell)) e.push_back(w + "unknown spell '" + it.spell + "'");
    if (it.summoned && it.kind == "scroll") e.push_back(w + "scrolls cannot be summoned items");
    const bool worn = it.kind == "weapon" || it.kind == "armor" || it.kind == "shield" || it.kind == "jewelry" || it.kind == "ammo";
    if (worn != it.equippable()) e.push_back(w + "weapons, armor, shields, jewelry and ammo (and only they) have slots");
    // Phase 17: thrown weapons stack too (each throw spends one from the ranged slot).
    if (it.equippable() && it.stack != 1 && !it.stacks_when_worn())
      e.push_back(w + "worn items other than ammo and thrown weapons do not stack");
    if (it.kind == "armor" && !one_of(kArmorTypes, it.armor)) e.push_back(w + "armor needs an armor type (cloth, leather, chain, plate)");
    if (it.kind != "armor" && !it.armor.empty()) e.push_back(w + "only armor has an armor type");
    if (it.kind == "weapon" || it.kind == "shield") {
      if (!one_of(kWeaponTypes, it.weapon)) e.push_back(w + "weapons and shields need a weapon type");
      if ((it.kind == "shield") != (it.weapon == "shield")) e.push_back(w + "shields (and only shields) have weapon type 'shield'");
    } else if (!it.weapon.empty() && it.kind != "ammo") {
      e.push_back(w + "only weapons, shields and ammo name a weapon type");
    }
    if (it.kind == "weapon") {
      if (it.damage < 1 || it.damage > 1000 || it.delay < 0.5f || it.delay > 10.0f) e.push_back(w + "weapons need damage 1..1000 and delay 0.5..10 s");
      const bool ranged = it.weapon == "archery" || it.weapon == "throwing";
      if (ranged && !it.fits(EquipSlot::Ranged)) e.push_back(w + "bows and thrown weapons go in the ranged slot");
      if (!ranged && !it.fits(EquipSlot::Primary)) e.push_back(w + "melee weapons go in the primary slot");
      if (it.two_handed() && it.fits(EquipSlot::Secondary)) e.push_back(w + "two-handed weapons cannot go in the secondary slot");
      if (ranged && it.range <= 0.0f) e.push_back(w + "bows and thrown weapons need a range");
    } else if (it.damage != 0 && it.kind != "ammo") {
      e.push_back(w + "only weapons and ammo have damage");
    }
    if (it.kind == "shield" && (it.slot_mask != (1u << static_cast<unsigned>(EquipSlot::Secondary))))
      e.push_back(w + "shields go in the secondary slot only");
    if (it.kind == "ammo" && it.slot_mask != (1u << static_cast<unsigned>(EquipSlot::Ammo))) e.push_back(w + "ammo goes in the ammo slot only");
    for (int v : {it.ac, it.hp, it.mana, it.endurance})
      if (v < -1000 || v > 10000) e.push_back(w + "ac, hp, mana and endurance must be -1000..10000");
    for (int v : {it.stats.str, it.stats.sta, it.stats.agi, it.stats.dex, it.stats.wis, it.stats.intel, it.stats.cha})
      if (v < -100 || v > 100) e.push_back(w + "stat bonuses must be -100..100");
    for (int v : it.resists)
      if (v < -100 || v > 200) e.push_back(w + "resist bonuses must be -100..200");
    if (it.haste < 0 || it.haste > 100) e.push_back(w + "haste must be 0..100");
    if (!it.proc.effect.empty()) {
      const AbilityDef* pe = c.find_item_effect(it.proc.effect);
      if (!pe) e.push_back(w + "unknown proc effect '" + it.proc.effect + "'");
      else if (pe->beneficial()) e.push_back(w + "a proc must be a detrimental (enemy) effect");
      if (it.kind != "weapon") e.push_back(w + "only weapons proc");
      if (it.proc.rate <= 0.0f || it.proc.rate > 0.5f) e.push_back(w + "proc rate must be in (0, 0.5]");
    }
    if (!it.click.effect.empty()) {
      if (!c.find_item_effect(it.click.effect)) e.push_back(w + "unknown click effect '" + it.click.effect + "'");
      if (it.click.cast_time < 0.0f || it.click.cast_time > 30.0f || it.click.recast < 0.0f || it.click.recast > 86400.0f)
        e.push_back(w + "click cast_time must be 0..30 s and recast 0..86400 s");
    }
    if (it.kind == "consumable" && it.click.effect.empty()) e.push_back(w + "consumables need a click effect");
    for (const auto& cl : it.classes)
      if (!c.find_class(cl)) e.push_back(cat({w, "unknown class '", cl, "'"}));
    for (const auto& r : it.races)
      if (!c.find_race(r)) e.push_back(cat({w, "unknown race '", r, "'"}));
    if (it.req_level < 0 || it.req_level > R.max_level) e.push_back(w + "req_level must be 0..max_level");
    if (it.is_bag() != (it.bag_slots > 0)) e.push_back(w + "bags (and only bags) have bag_slots");
    if (it.bag_slots < 0 || it.bag_slots > 16) e.push_back(w + "bag_slots must be 1..16");
    if (it.is_bag() && it.stack != 1) e.push_back(w + "bags do not stack");
    if (it.lore && it.stack != 1) e.push_back(w + "lore items do not stack");
    if (it.summoned && it.value != 0) e.push_back(w + "summoned items are worth nothing");
  }
  if (R.content.min_items > 0 && non_scrolls < R.content.min_items)
    e.push_back("items: " + std::to_string(non_scrolls) + " items besides spell scrolls, needs at least " + std::to_string(R.content.min_items));
  for (const auto& cl : c.classes) {
    // The whole kit must fit in the pack and the bags it brings (worn pieces only make more room).
    Inventory kit;
    bool fits = true;
    for (const auto& si : cl.starting_items)
      if (const ItemDef* it = c.find_item(si.item); it && it->is_bag()) {
        ItemStackState st{si.item, 1, 0};
        fits = give_item(kit, c, st) && fits;
      }
    for (const auto& si : cl.starting_items)
      if (const ItemDef* it = c.find_item(si.item); it && !it->is_bag()) {
        ItemStackState st{si.item, std::max(1, si.count), 0};
        fits = give_item(kit, c, st) && fits;
      }
    if (!fits) e.push_back(cat({"class '", cl.id, "': starting items do not fit in the pack and its bags"}));
  }
  for (const auto& cl : c.classes)
    for (const auto& si : cl.starting_items) {
      const ItemDef* it = c.find_item(si.item);
      if (!it) e.push_back(cat({"class '", cl.id, "': unknown starting item '", si.item, "'"}));
      else if (si.count < 1 || si.count > it->stack) e.push_back(cat({"class '", cl.id, "': starting item '", si.item, "' count must be 1..stack"}));
      else if (si.equip && !it->equippable()) e.push_back(cat({"class '", cl.id, "': starting item '", si.item, "' cannot be worn"}));
      else if (it->summoned) e.push_back(cat({"class '", cl.id, "': starting item '", si.item, "' is summoned"}));
    }
}

void validate_loot(const Content& c, std::vector<std::string>& e) {
  for (const auto& t : c.loot_tables) {
    const std::string w = "loot table '" + t.id + "': ";
    if (t.coin_min < 0 || t.coin_max < t.coin_min) e.push_back(w + "need 0 <= coin_min <= coin_max");
    if (t.max_drops < 0 || t.max_drops > 16) e.push_back(w + "max_drops must be 0..16");
    auto check_item = [&](const std::string& id, int min, int max) {
      const auto* item = c.find_item(id);
      if (!item) e.push_back(cat({w, "unknown item '", id, "'"}));
      else if (item->summoned) e.push_back(cat({w, "summoned item '", id, "' cannot drop"}));
      if (min < 1 || max < min || (item && max > item->stack)) e.push_back(w + "need 1 <= min <= max <= stack");
    };
    for (const auto& d : t.drops) {
      check_item(d.item, d.min, d.max);
      if (d.chance < 0.0f || d.chance > 1.0f) e.push_back(w + "chance must be 0..1");
    }
    if (t.pools.size() > 8) e.push_back(w + "at most 8 pools");
    for (const auto& pool : t.pools) {
      if (pool.rolls < 1 || pool.rolls > 8) e.push_back(w + "pool rolls must be 1..8");
      if (pool.chance < 0.0f || pool.chance > 1.0f) e.push_back(w + "pool chance must be 0..1");
      if (pool.entries.empty() || pool.entries.size() > 256) e.push_back(w + "a pool needs 1..256 entries");
      float total = 0.0f;
      for (const auto& en : pool.entries) {
        if (en.weight <= 0.0f || en.weight > 1.0e6f) e.push_back(w + "pool weights must be in (0, 1e6]");
        total += en.weight;
        if (!en.item.empty()) check_item(en.item, en.min, en.max);
      }
      if (total <= 0.0f) e.push_back(w + "a pool needs a positive total weight");
    }
  }
}

void validate_npcs(const Content& c, std::vector<std::string>& e) {
  static const std::set<std::string, std::less<>> kRoles{"trainer", "lockbox", "vendor", "banker", "auctioneer", "teleporter", "ferry", "binder", "questgiver",
                                                         "station", "mount", "recruiter", "herald", "delver", "barber", "steward", "deedkeeper"};
  std::vector<std::pair<const NpcDef*, const ZoneDef*>> rows;
  rows.reserve(c.npcs.size() + 16);
  for (const auto& n : c.npcs) rows.emplace_back(&n, c.find_zone(n.zone));
  for (const auto& h : c.halls.halls)  // Phase 77: those who stand in a guild hall
    for (const auto& n : h.npcs) rows.emplace_back(&n, h.room && n.zone == h.room->id ? h.room.get() : nullptr);
  for (const auto& [row, z] : rows) {
    const NpcDef& n = *row;
    const std::string w = "npc '" + n.id + "': ";
    if (!kRoles.contains(n.role))
      e.push_back(w + "role must be trainer, lockbox, vendor, banker, auctioneer, teleporter, ferry, binder, questgiver, station, mount, recruiter, herald, delver, barber, steward, or deedkeeper");
    if (n.role != "station" && !n.station.empty()) e.push_back(w + "only stations name a station kind");
    if (n.level < 1 || n.level > 255) e.push_back(w + "level must be 1..255");
    if (n.greeting.size() > 256) e.push_back(w + "greeting must be at most 256 chars");
    if (!z) e.push_back(w + "unknown zone '" + n.zone + "'");
    else if (n.x < z->min_x || n.x > z->max_x || n.z < z->min_z || n.z > z->max_z) e.push_back(w + "position is outside the zone");
    // Phase 46: one out on a townsperson's rounds is that townsperson, of whom its zone has exactly one.
    if (!n.walks.empty()) {
      if (n.role != "vendor" && n.role != "questgiver") e.push_back(w + "only vendors and quest givers walk a townsperson's rounds");
      const MobDef* m = c.find_mob(n.walks);
      if (!m) e.push_back(cat({w, "walks as unknown mob '", n.walks, "'"}));
      else if (!m->civilian) e.push_back(cat({w, "walks as '", n.walks, "', which is not a townsperson (civilian)"}));
      else if (m->name != n.name) e.push_back(cat({w, "must have the name of '", n.walks, "', the townsperson it is"}));
      int about = 0;
      if (z)
        for (const auto& sp : z->spawns)
          if (sp.mob == n.walks) about += sp.count;
      if (m && z && about != 1) e.push_back(cat({w, "its zone must have exactly one '", n.walks, "'"}));
      if (c.walking_npc(n.zone, n.walks) != &n) e.push_back(cat({w, "'", n.walks, "' is already another NPC of its zone"}));
    }
    if (n.role != "vendor" && (n.tray_lines != 0 || !n.wares.empty())) e.push_back(w + "only vendors carry a tray");
    if (n.role != "mount" && (!n.offers.empty() || !n.keeper.empty())) e.push_back(w + "only a mount for sale names what it offers and its keeper");
    if (n.role == "mount") {  // Phase 50: what it looks like is what one gets, from someone near enough to pay
      if (!n.classes.empty() || !n.sells.empty() || !n.stock.empty() || !n.travel.empty()) e.push_back(w + "a mount teaches, sells and offers travel to nothing");
      const ItemDef* it = c.find_item(n.offers);
      const AbilityDef* fx = it && it->kind == "mount" ? c.find_item_effect(it->click.effect) : nullptr;
      if (!fx) {
        e.push_back(cat({w, "offers '", n.offers, "', which is not a mount's item"}));
      } else if (std::any_of(fx->effects.begin(), fx->effects.end(), [&](const EffectDef& ef) { return ef.type == EffectType::Mount && ef.ref != n.model; }) ||
                 std::none_of(fx->effects.begin(), fx->effects.end(), [](const EffectDef& ef) { return ef.type == EffectType::Mount; })) {
        e.push_back(cat({w, "must have the model of the mount '", n.offers, "' calls"}));
      }
      const auto k = std::find_if(c.npcs.begin(), c.npcs.end(), [&](const NpcDef& o) { return o.id == n.keeper; });
      if (k == c.npcs.end() || k->role != "vendor" || k->zone != n.zone || !k->walks.empty())
        e.push_back(cat({w, "its keeper '", n.keeper, "' must be a vendor who stands in its zone"}));
      else if (std::none_of(k->stock.begin(), k->stock.end(), [&](const VendorStock& s) { return s.item == n.offers; }))
        e.push_back(cat({w, "its keeper '", n.keeper, "' does not sell '", n.offers, "'"}));
      continue;
    }
    if (quest_giver_role(n.role) || n.role == "station") continue;  // content_quests.cpp and content_crafts.cpp check these
    const bool travels = n.role == "teleporter" || n.role == "ferry" || n.role == "binder";
    if (!travels && !n.travel.empty()) e.push_back(w + "only teleporters, ferries and binders offer travel");
    if (travels) {
      if (!n.classes.empty() || !n.sells.empty() || !n.stock.empty()) e.push_back(w + "travel NPCs teach and sell nothing");
      if (n.role == "binder" && (n.travel.size() != 1 || n.travel[0].dest != "bind")) e.push_back(w + "a binder offers exactly one option, dest 'bind'");
      if (n.role != "binder" && (n.travel.empty() || n.travel.size() > 16)) e.push_back(w + "a teleporter or ferry needs 1..16 destinations");
      for (const auto& t : n.travel) {
        if (t.fee < 0 || t.fee > 1000000) e.push_back(w + "travel fee must be 0..1000000");
        if (t.delay < 0.0f || t.delay > 120.0f) e.push_back(w + "travel delay must be 0..120 s");
        if (t.dest == "bind") {
          if (n.role != "binder") e.push_back(w + "only binders offer 'bind'");
          continue;
        }
        const ZoneDef* tz = nullptr;
        if (const CityDef* city = c.find_city(t.dest)) tz = c.find_zone(city->zone);
        else if (const TravelPointDef* tp = c.find_travel_point(t.dest)) tz = c.find_zone(tp->zone);
        else e.push_back(cat({w, "travels to unknown destination '", t.dest, "'"}));
        if (tz && tz->id == n.zone && n.role != "binder") e.push_back(cat({w, "travels to '", t.dest, "' in its own zone"}));
      }
      continue;
    }
    if (n.role != "vendor" && !n.stock.empty()) e.push_back(w + "only vendors have stock");
    if (n.role == "lockbox") {
      if (n.lock_level < 1 || n.lock_level > 255) e.push_back(w + "a lockbox needs a lock_level of 1..255");
      if (!n.classes.empty() || !n.sells.empty()) e.push_back(w + "a lockbox teaches and sells nothing");
      continue;
    }
    if (n.role == "banker" || n.role == "auctioneer" || n.role == "recruiter" || n.role == "herald" || n.role == "barber" || n.role == "steward") {
      if (!n.classes.empty() || !n.sells.empty()) e.push_back(w + "bankers, auctioneers, recruiters, heralds, barbers and stewards teach and sell nothing");
      continue;
    }
    if (n.role == "vendor") {
      if (!n.sells.empty() || !n.classes.empty()) e.push_back(w + "vendors list their goods in 'stock' and teach nothing");
      // Phase 46: a tray's day's goods are stock lines too.
      const bool tray = n.tray_lines != 0 || !n.wares.empty();
      if (tray && (n.tray_lines < 1 || n.tray_lines > 16 || n.wares.size() > 64 || static_cast<std::size_t>(std::max(0, n.tray_lines)) > n.wares.size()))
        e.push_back(w + "a tray shows 1..16 lines of its wares, of which there are at least that many and at most 64");
      if ((n.stock.empty() && !tray) || n.stock.size() + static_cast<std::size_t>(std::clamp(n.tray_lines, 0, 128)) > 128)
        e.push_back(w + "a vendor needs 1..128 stock lines");
      std::set<std::string> seen;
      std::vector<VendorStock> goods = n.stock;
      goods.insert(goods.end(), n.wares.begin(), n.wares.end());
      for (const auto& st : goods) {
        const ItemDef* it = c.find_item(st.item);
        if (!it) e.push_back(cat({w, "stocks unknown item '", st.item, "'"}));
        else if (it->summoned) e.push_back(cat({w, "cannot stock summoned item '", st.item, "'"}));
        else if (it->value <= 0) e.push_back(cat({w, "stocks '", st.item, "', which has no value"}));
        if (!seen.insert(st.item).second) e.push_back(cat({w, "stocks '", st.item, "' twice"}));
        if (st.count == 0 || st.count < -1 || st.count > 1000) e.push_back(w + "stock count must be -1 (unlimited) or 1..1000");
        if (st.count > 0 && (st.restock < 1.0f || st.restock > 86400.0f)) e.push_back(w + "limited stock needs a restock time of 1..86400 s");
      }
      if (n.band_min < 0 || n.band_max < n.band_min || n.band_max > c.rules.max_level) e.push_back(w + "band must satisfy 0 <= band_min <= band_max <= max_level");
      continue;
    }
    if (n.classes.empty()) e.push_back(w + "a trainer needs at least one class");
    for (const auto& cl : n.classes)
      if (!c.find_class(cl)) e.push_back(cat({w, "unknown class '", cl, "'"}));
    if (n.sells.size() > 128) e.push_back(w + "sells at most 128 items");
    for (const auto& id : n.sells) {
      const ItemDef* it = c.find_item(id);
      if (!it) {
        e.push_back(cat({w, "sells unknown item '", id, "'"}));
        continue;
      }
      const AbilityDef* sp = it->kind == "scroll" ? c.find_spell(it->spell) : nullptr;
      if (sp && !listed(n.classes, sp->class_id)) e.push_back(cat({w, "sells '", id, "' to a class it does not teach"}));
    }
  }
}

}  // namespace

namespace {

// Phase 24: rules.json "world", and every zone under a sky having a climate (as tools/validate_content.py does):
// content without weather fails here, rather than running with every sky clear.
void validate_world_rules(const WorldRules& W, const std::vector<ZoneDef>& zones, std::vector<std::string>& e) {
  if (W.real_ms_per_game_minute < 100 || W.real_ms_per_game_minute > 60000) e.emplace_back("rules.world.real_ms_per_game_minute must be 100..60000");
  if (W.epoch_minute < 0 || W.epoch_minute >= kMinutesPerDay) e.emplace_back("rules.world.epoch_minute must be 0..1439");
  if (!(W.dawn_minute >= 0 && W.dawn_minute < W.dusk_minute && W.dusk_minute < kMinutesPerDay))
    e.emplace_back("rules.world: dawn_hour and dusk_hour must satisfy 0 <= dawn < dusk <= 23");
  if (W.weather_kinds.empty()) e.emplace_back("rules.world.weather_kinds must list the weather kinds, \"clear\" first");
  else if (W.weather_kinds.front() != "clear") e.emplace_back("rules.world.weather_kinds must start with \"clear\"");
  if (W.climates.empty()) e.emplace_back("rules.world.climates must define at least one climate");
  for (std::size_t i = 0; i < W.weather_kinds.size(); ++i) {
    const std::string& k = W.weather_kinds[i];
    const bool ok = !k.empty() && k.size() <= 16 &&
                    std::all_of(k.begin(), k.end(), [](char ch) { return (ch >= 'a' && ch <= 'z') || ch == '_'; });
    if (!ok) e.push_back("rules.world.weather_kinds: '" + k + "' must be 1-16 lowercase letters or _ (WorldTime.weather)");
    if (std::find(W.weather_kinds.begin(), W.weather_kinds.begin() + static_cast<std::ptrdiff_t>(i), k) != W.weather_kinds.begin() + static_cast<std::ptrdiff_t>(i))
      e.push_back("rules.world.weather_kinds: '" + k + "' is listed twice");
  }
  for (const Climate& c : W.climates) {
    const std::string wc = "rules.world.climates." + c.id;
    if (c.id.empty()) e.emplace_back("rules.world.climates: a climate id must not be empty");
    if (c.spell_minutes < 60 || c.spell_minutes > 48 * 60) e.push_back(wc + ".spell_hours must be 1..48");
    int sum = 0;
    for (const WeatherOdds& o : c.odds) {
      if (!W.known_kind(o.kind)) e.push_back(wc + ".odds: unknown weather '" + o.kind + "' (not in weather_kinds)");
      if (o.weight < 0 || o.weight > 1000) e.push_back(wc + ".odds." + o.kind + " must be 0..1000");
      else sum += o.weight;
    }
    if (sum <= 0) e.push_back(wc + ".odds must give some weather a weight above 0");
  }
  for (const auto& [biome, climate] : W.biomes)
    if (!W.find_climate(climate)) e.push_back("rules.world.biomes." + biome + ": unknown climate '" + climate + "'");
  for (const ZoneDef& z : zones) {
    if (z.kind == "dungeon" || z.has_dungeon) continue;
    if (z.climate.empty())
      e.push_back("zone '" + z.id + "': no climate (give it 'climate', or its biome '" + z.biome + "' one in rules.world.biomes)");
    else if (!W.find_climate(z.climate))
      e.push_back("zone '" + z.id + "': unknown climate '" + z.climate + "'");
  }
}

}  // namespace

std::vector<std::string> validate_content(const Content& c) {
  std::vector<std::string> e;
  const auto& R = c.rules;
  validate_visuals(c, e);
  if (R.max_level < 1 || R.max_level > 255) e.emplace_back("rules.max_level must be 1..255");
  if (R.max_characters_per_account < 1 || R.max_characters_per_account > 16) e.emplace_back("rules.max_characters_per_account must be 1..16");
  if (R.starting_coin < 0 || R.starting_coin > 1000000) e.emplace_back("rules.starting_coin must be 0..1000000");
  if (R.movement.run_speed <= 0.0f || R.movement.run_speed > 50.0f) e.emplace_back("rules.movement.run_speed must be in (0, 50]");
  if (R.movement.desync_tolerance <= 0.0f) e.emplace_back("rules.movement.desync_tolerance must be > 0");
  if (R.movement.teleport_tolerance < 1.0f) e.emplace_back("rules.movement.teleport_tolerance must be >= 1");
  if (!(R.movement.road_speed_pct >= 0.0f && R.movement.road_speed_pct <= 100.0f)) e.emplace_back("rules.movement.road_speed_pct must be 0..100");
  if (R.xp.base <= 0.0 || R.xp.kill_base <= 0.0) e.emplace_back("rules.xp.base and kill_base must be > 0");
  if (R.xp.growth < 1.0 || R.xp.growth > 1.5) e.emplace_back("rules.xp.growth must be in [1, 1.5]");
  if (R.xp.level_exponent < 0.0 || R.xp.level_exponent > 4.0) e.emplace_back("rules.xp.level_exponent must be in [0, 4]");
  {
    // The whole curve up to max_level must stay representable (see rules.hpp: kMaxXp).
    double total = 0.0;
    for (int l = 1; l < std::max(1, R.max_level) && l <= 255; ++l)
      total += R.xp.base * std::pow(static_cast<double>(l), R.xp.level_exponent) * std::pow(R.xp.growth, static_cast<double>(l - 1));
    if (!std::isfinite(total) || total >= 1.0e15) e.emplace_back("rules.xp: total XP to max_level must stay below 1e15");
  }
  for (double m : R.xp.con_multipliers)
    if (m < 0.0 || m > 10.0) e.emplace_back("rules.xp.con_multipliers must be in [0, 10]");
  if (R.xp.pace_from < 1 || R.xp.pace_to <= R.xp.pace_from) e.emplace_back("rules.xp.pace: from_level must be at least 1 and below to_level");
  for (double m : {R.xp.kill_pace, R.xp.quest_pace})
    if (!(m >= 0.01 && m <= 10.0)) e.emplace_back("rules.xp.pace: kills and quests must be in [0.01, 10]");
  if (R.con.blue_divisor < 1 || R.con.green_divisor < 1) e.emplace_back("rules.con divisors must be >= 1");
  const auto& cr = R.combat;
  if (cr.gcd_seconds < 0.0f || cr.gcd_seconds > 10.0f) e.emplace_back("rules.combat.gcd_seconds must be 0..10");
  if (cr.melee_range <= 0.0f || cr.loot_range <= 0.0f || cr.event_radius <= 0.0f) e.emplace_back("rules.combat ranges must be > 0");
  if (!(cr.min_hit_chance >= 0.0f && cr.min_hit_chance <= cr.max_hit_chance && cr.max_hit_chance <= 1.0f))
    e.emplace_back("rules.combat hit chance bounds must satisfy 0 <= min <= max <= 1");
  if (cr.max_mitigation < 0.0f || cr.max_mitigation > 0.95f) e.emplace_back("rules.combat.max_mitigation must be 0..0.95");
  if (cr.max_avoid_chance < 0.0f || cr.max_avoid_chance > 0.75f) e.emplace_back("rules.combat.max_avoid_chance must be 0..0.75");
  if (cr.avoid_skill_divisor <= 0.0f || cr.double_attack_divisor <= 0.0f || cr.mitigation_base <= 0.0f)
    e.emplace_back("rules.combat divisors must be > 0");
  if (R.death.player_corpse_seconds < 60.0f) e.emplace_back("rules.death.player_corpse_seconds must be >= 60");
  if (R.death.xp_loss_fraction < 0.0f || R.death.xp_loss_fraction > 1.0f) e.emplace_back("rules.death.xp_loss_fraction must be 0..1");
  if (R.mob_scaling.aggro_scan_ticks < 1) e.emplace_back("rules.mob_scaling.aggro_scan_ticks must be >= 1");
  {
    const auto& S = R.spells;
    if (S.tick_seconds < 0.5f || S.tick_seconds > 60.0f) e.emplace_back("rules.spells.tick_seconds must be 0.5..60");
    if (S.buff_slots < 1 || S.buff_slots > 15) e.emplace_back("rules.spells.buff_slots must be 1..15");
    if (S.debuff_slots < 1 || S.debuff_slots > 30) e.emplace_back("rules.spells.debuff_slots must be 1..30");
    if (S.spellbook_size < 1 || S.spellbook_size > 128) e.emplace_back("rules.spells.spellbook_size must be 1..128");
    if (S.gem_unlock_levels.empty() || S.gem_unlock_levels.size() > 8) e.emplace_back("rules.spells.gem_unlock_levels needs 1..8 entries");
    for (std::size_t i = 0; i < S.gem_unlock_levels.size(); ++i) {
      const int l = S.gem_unlock_levels[i];
      if (l < 1 || l > R.max_level || (i > 0 && l < S.gem_unlock_levels[i - 1])) {
        e.emplace_back("rules.spells.gem_unlock_levels must be non-decreasing levels within 1..max_level");
        break;
      }
    }
    if (S.memorize_seconds < 0.0f || S.memorize_seconds > 60.0f) e.emplace_back("rules.spells.memorize_seconds must be 0..60");
    if (S.range_slack < 1.0f) e.emplace_back("rules.spells.range_slack must be >= 1");
    if (S.damage_spread < 0.0f || S.damage_spread > 0.5f) e.emplace_back("rules.spells.damage_spread must be 0..0.5");
    if (S.resist_scale_base <= 0.0f || S.resist_scale_per_level < 0.0f) e.emplace_back("rules.spells resist scale must be > 0");
    if (!(S.min_resist >= 0.0f && S.min_resist <= S.max_resist && S.max_resist <= 1.0f)) e.emplace_back("rules.spells resist bounds must satisfy 0 <= min <= max <= 1");
    if (!(S.min_concentration >= 0.0f && S.min_concentration <= S.max_concentration && S.max_concentration <= 1.0f))
      e.emplace_back("rules.spells concentration bounds must satisfy 0 <= min <= max <= 1");
    if (S.concentration_skill_scale <= 0.0f) e.emplace_back("rules.spells.concentration_skill_scale must be > 0");
    if (S.partial_resist_min < 0.0f || S.partial_resist_min > 1.0f) e.emplace_back("rules.spells.partial_resist_min must be 0..1");
    if (S.root_break_chance < 0.0f || S.root_break_chance > 1.0f) e.emplace_back("rules.spells.root_break_chance must be 0..1");
    if (S.rez_hp_pct <= 0.0f || S.rez_hp_pct > 1.0f) e.emplace_back("rules.spells.rez_hp_pct must be (0, 1]");
    if (S.rez_offer_seconds < 5.0f) e.emplace_back("rules.spells.rez_offer_seconds must be >= 5");
    if (S.max_area_targets < 1 || S.max_area_targets > 50) e.emplace_back("rules.spells.max_area_targets must be 1..50");
  }
  {
    if (cr.behind_arc_degrees <= 0.0f || cr.behind_arc_degrees > 360.0f) e.emplace_back("rules.combat.behind_arc_degrees must be (0, 360]");
    if (cr.facing_arc_degrees <= 0.0f || cr.facing_arc_degrees > 360.0f) e.emplace_back("rules.combat.facing_arc_degrees must be (0, 360]");
    if (cr.offhand_damage_mult < 0.0f || cr.offhand_damage_mult > 2.0f) e.emplace_back("rules.combat.offhand_damage_mult must be 0..2");
    if (cr.dual_wield_divisor <= 0.0f) e.emplace_back("rules.combat.dual_wield_divisor must be > 0");
    if (cr.max_dual_wield_chance < 0.0f || cr.max_dual_wield_chance > 1.0f) e.emplace_back("rules.combat.max_dual_wield_chance must be 0..1");
    if (cr.enhanced_damage_max < 0.0f || cr.enhanced_damage_max > 2.0f) e.emplace_back("rules.combat.enhanced_damage_max must be 0..2");
    const auto& P = R.pets;
    if (P.follow_distance < 0.5f || P.follow_distance > 20.0f) e.emplace_back("rules.pets.follow_distance must be 0.5..20");
    if (P.leash_distance < 20.0f || P.assist_radius <= 0.0f) e.emplace_back("rules.pets.leash_distance must be >= 20 and assist_radius > 0");
    if (P.back_off_seconds < 0.0f || P.back_off_seconds > 60.0f) e.emplace_back("rules.pets.back_off_seconds must be 0..60");
    if (P.charm_check_seconds < 1.0f || P.charm_check_seconds > 120.0f) e.emplace_back("rules.pets.charm_check_seconds must be 1..120");
    if (!(P.min_charm_break >= 0.0f && P.min_charm_break <= P.max_charm_break && P.max_charm_break <= 1.0f))
      e.emplace_back("rules.pets charm break bounds must satisfy 0 <= min <= max <= 1");
    if (R.songs.pulse_seconds < 1.0f || R.songs.pulse_seconds > 30.0f) e.emplace_back("rules.songs.pulse_seconds must be 1..30");
    validate_world_rules(R.world, c.zones, e);
    const auto& T = R.stealth;
    if (T.sneak_speed_mult <= 0.0f || T.sneak_speed_mult > 1.0f || T.sneak_aggro_mult < 0.0f || T.sneak_aggro_mult > 1.0f)
      e.emplace_back("rules.stealth sneak multipliers must be in (0, 1]");
    if (!(T.min_chance >= 0.0f && T.min_chance <= T.max_chance && T.max_chance <= 1.0f))
      e.emplace_back("rules.stealth chance bounds must satisfy 0 <= min <= max <= 1");
    if (R.content.min_class_abilities < 0 || R.content.min_class_abilities > 200 || R.content.max_level_gap < 0 || R.content.max_level_gap > 60)
      e.emplace_back("rules.content: min_class_abilities must be 0..200 and max_level_gap 0..60");
    if (R.content.min_items < 0 || R.content.min_items > 100000) e.emplace_back("rules.content.min_items must be 0..100000");
    const auto& E = R.economy;
    if (!(E.min_buy > 0.0f && E.min_buy <= E.max_buy) || !(E.min_sell >= 0.0f && E.min_sell <= E.max_sell))
      e.emplace_back("rules.economy price bounds must satisfy 0 < min <= max");
    if (E.max_sell >= E.min_buy) e.emplace_back("rules.economy.max_sell must be below min_buy (no buy-low, sell-high loop)");
    if (E.buyback_slots < 0 || E.buyback_slots > 64) e.emplace_back("rules.economy.buyback_slots must be 0..64");
    if (E.npc_range < 2.0f || E.trade_range < 2.0f) e.emplace_back("rules.economy npc_range and trade_range must be >= 2");
    if (E.bank_slots < 1 || E.bank_slots > 16) e.emplace_back("rules.economy.bank_slots must be 1..16");
    if (E.trade_invite_seconds < 5.0f) e.emplace_back("rules.economy.trade_invite_seconds must be >= 5");
    if (E.auction_fee_pct < 0.0f || E.auction_fee_pct > 50.0f || E.auction_min_fee < 0) e.emplace_back("rules.economy auction fee must be 0..50% and min fee >= 0");
    if (E.auction_hours < 1.0f || E.auction_hours > 720.0f) e.emplace_back("rules.economy.auction_hours must be 1..720");
    if (E.auction_max_listings < 1 || E.auction_max_listings > 200) e.emplace_back("rules.economy.auction_max_listings must be 1..200");
    if (E.auction_page_size < 1 || E.auction_page_size > 50) e.emplace_back("rules.economy.auction_page_size must be 1..50");
    if (E.loot_roll_seconds < 5.0f || E.loot_roll_seconds > 300.0f) e.emplace_back("rules.economy.loot_roll_seconds must be 5..300");
    if (E.round_robin_free_seconds < 10.0f) e.emplace_back("rules.economy.round_robin_free_seconds must be >= 10");
    if (E.loot_party_max < 1 || E.loot_party_max > 6) e.emplace_back("rules.economy.loot_party_max must be 1..6");
    if (R.quests.daily_offers < 1 || R.quests.daily_offers > 8) e.emplace_back("rules.quests.daily_offers must be 1..8");
    if (R.quests.daily_reset_hour < 0 || R.quests.daily_reset_hour > 23) e.emplace_back("rules.quests.daily_reset_hour must be 0..23");
    if (cr.ranged_weapon_share < 0.0f || cr.ranged_weapon_share > 2.0f) e.emplace_back("rules.combat.ranged_weapon_share must be 0..2");
  }

  if (c.races.empty()) e.emplace_back("at least one race is required");
  if (c.classes.empty()) e.emplace_back("at least one class is required");
  if (c.cities.empty()) e.emplace_back("at least one city is required");
  if (c.zones.empty()) e.emplace_back("at least one zone is required");
  check_ids(c.races, "race", e);
  check_ids(c.classes, "class", e);
  check_ids(c.cities, "city", e);
  check_ids(c.zones, "zone", e);
  check_ids(c.skills, "skill", e);
  check_ids(c.abilities, "ability", e);
  check_ids(c.items, "item", e);
  check_ids(c.loot_tables, "loot table", e);
  check_ids(c.mobs, "mob", e);
  check_ids(c.spells, "spell", e);
  check_ids(c.npcs, "npc", e);
  check_ids(c.pets, "pet", e);
  validate_item_effects(c, e);
  for (const auto& s : c.spells)
    if (c.find_ability(s.id)) e.push_back("spell '" + s.id + "': id is also an ability id");

  content_detail::validate_world(c, e);
  content_detail::validate_quests(c, e);
  content_detail::validate_social(c, e);
  content_detail::validate_crafts(c, e);
  content_detail::validate_companions(c, e);
  content_detail::validate_looks(c, e);
  content_detail::validate_events(c, e);
  content_detail::validate_delves(c, e);
  content_detail::validate_halls(c, e);
  content_detail::validate_homes(c, e);
  for (const auto& city : c.cities) {
    const auto* z = c.find_zone(city.zone);
    if (!z) {
      e.push_back("city '" + city.id + "': unknown zone '" + city.zone + "'");
      continue;
    }
    const auto& s = city.spawn;
    if (s.x < z->min_x || s.x > z->max_x || s.z < z->min_z || s.z > z->max_z) e.push_back("city '" + city.id + "': spawn is outside zone bounds");
    if (city.first_quest.empty()) continue;
    const QuestDef* q = c.find_quest(city.first_quest);  // Phase 78: anybody who starts there can take it
    const NpcDef* giver = q ? c.find_npc(q->giver) : nullptr;
    if (!q || !q->first_steps || q->min_level > 1 || !q->classes.empty() || !q->prereqs.empty() || !q->give.empty())
      e.push_back("city '" + city.id + "': first_quest '" + city.first_quest + "' must be a quest of first steps that anybody can begin with nothing in hand");
    else if (!giver || giver->zone != city.zone) e.push_back("city '" + city.id + "': first_quest '" + city.first_quest + "' is given in another place");
  }
  for (const auto& r : c.races) {
    if (r.allowed_classes.empty()) e.push_back("race '" + r.id + "': allowed_classes must not be empty");
    if (r.cities.empty()) e.push_back("race '" + r.id + "': cities must not be empty");
    if (r.allowed_classes.size() > 32 || r.cities.size() > 8) e.push_back("race '" + r.id + "': too many classes (max 32) or cities (max 8)");
    for (const auto& cl : r.allowed_classes)
      if (!c.find_class(cl)) e.push_back("race '" + r.id + "': unknown class '" + cl + "'");
    for (const auto& ci : r.cities)
      if (!c.find_city(ci)) e.push_back("race '" + r.id + "': unknown city '" + ci + "'");
    for (int v : {r.stats.str, r.stats.sta, r.stats.agi, r.stats.dex, r.stats.wis, r.stats.intel, r.stats.cha})
      if (v < 1 || v > 255) {
        e.push_back("race '" + r.id + "': stats must be 1..255");
        break;
      }
  }
  for (const auto& cl : c.classes) {
    const auto& k = cl.combat;
    if (k.hp_base < 1.0f || k.hp_per_level <= 0.0f) e.push_back("class '" + cl.id + "': hp_base must be >= 1 and hp_per_level > 0");
    if (k.weapon_delay < 0.5f || k.weapon_delay > 10.0f) e.push_back("class '" + cl.id + "': weapon_delay must be 0.5..10 s");
    if (k.weapon_damage_base < 1.0f) e.push_back("class '" + cl.id + "': weapon_damage_base must be >= 1");
    if (k.crit_chance < 0.0f || k.crit_chance > 0.5f) e.push_back("class '" + cl.id + "': crit_chance must be 0..0.5");
    for (const auto& [sid, cap] : cl.skills) {
      if (!c.find_skill(sid)) e.push_back("class '" + cl.id + "': unknown skill '" + sid + "'");
      if (cap.level < 1 || cap.level > R.max_level || cap.per_level <= 0.0f || cap.max < 1 || cap.max > 1000)
        e.push_back("class '" + cl.id + "': skill '" + sid + "' has an invalid cap");
    }
    if (!cl.skill("offense") || !cl.skill("defense")) e.push_back("class '" + cl.id + "': needs offense and defense skills");
    if (k.threat_mult <= 0.0f || k.threat_mult > 10.0f) e.push_back("class '" + cl.id + "': threat_mult must be in (0, 10]");
    if (k.weapon_mult <= 0.0f || k.weapon_mult > 3.0f || k.unarmed_mult <= 0.0f || k.unarmed_mult > 3.0f)
      e.push_back("class '" + cl.id + "': weapon_mult and unarmed_mult must be in (0, 3]");
    if (std::find_if(kArmorTypes.begin(), kArmorTypes.end(), [&](const char* t) { return cl.armor == t; }) == kArmorTypes.end())
      e.push_back("class '" + cl.id + "': armor must be cloth, leather, chain, or plate");
    for (const auto& wpn : cl.weapons)
      if (std::find_if(kWeaponTypes.begin(), kWeaponTypes.end(), [&](const char* t) { return wpn == t; }) == kWeaponTypes.end())
        e.push_back(cat({"class '", cl.id, "': unknown weapon type '", wpn, "'"}));
  }
  std::vector<const AbilityDef*> all_abilities;
  all_abilities.reserve(c.abilities.size() + c.spells.size());
  for (const auto& a : c.abilities) all_abilities.push_back(&a);
  for (const auto& a : c.spells) all_abilities.push_back(&a);
  for (const AbilityDef* ap : all_abilities) {
    const AbilityDef& a = *ap;
    const auto* cl = c.find_class(a.class_id);
    if (!cl) e.push_back("ability '" + a.id + "': unknown class '" + a.class_id + "'");
    if (a.level < 1 || a.level > R.max_level) e.push_back("ability '" + a.id + "': level must be 1..max_level");
    static const std::set<std::string, std::less<>> kTypes{"nuke", "heal", "dot", "hot", "buff", "debuff", "cc", "pet", "utility", "passive", "discipline"};
    if (!kTypes.contains(a.type)) e.push_back("ability '" + a.id + "': unknown type '" + a.type + "'");
    if (!a.skill.empty()) {
      if (!c.find_skill(a.skill)) e.push_back("ability '" + a.id + "': unknown skill '" + a.skill + "'");
      const SkillCap* cap = cl ? cl->skill(a.skill) : nullptr;
      if (cl && !cap) e.push_back("ability '" + a.id + "': class '" + cl->id + "' lacks skill '" + a.skill + "'");
      if (a.passive() && cap && cap->level != a.level)
        e.push_back("ability '" + a.id + "': passive level must match the class skill unlock level (" + std::to_string(cap->level) + ")");
    }
    if (a.passive()) continue;
    if (a.cost < 0 || a.cost > 10000) e.push_back("ability '" + a.id + "': cost must be 0..10000");
    if (a.cooldown < 0.0f || a.cooldown > 86400.0f) e.push_back("ability '" + a.id + "': cooldown must be 0..86400 s");
    if (a.range < 0.0f || a.range > 200.0f) e.push_back("ability '" + a.id + "': range must be 0..200");
    if (a.cast_time < 0.0f || a.cast_time > 30.0f) e.push_back("ability '" + a.id + "': cast_time must be 0..30 s");
    if ((a.target == TargetType::Enemy || a.target == TargetType::Corpse) && a.range <= 0.0f)
      e.push_back("ability '" + a.id + "': enemy and corpse targets need a range");
    if (a.target == TargetType::Area && a.radius <= 0.0f) e.push_back("ability '" + a.id + "': area spells need a radius");
    if (a.radius < 0.0f || a.radius > 100.0f) e.push_back("ability '" + a.id + "': radius must be 0..100");
    if (a.max_targets < 0 || a.max_targets > 50) e.push_back("ability '" + a.id + "': max_targets must be 0..50");
    if (a.rank < 1 || a.rank > 100) e.push_back("ability '" + a.id + "': rank must be 1..100");
    if (!valid_id(a.stack_group)) e.push_back("ability '" + a.id + "': stack_group must be 1-32 chars of [a-z0-9_]");
    if (a.resist_adjust < -1000 || a.resist_adjust > 1000) e.push_back("ability '" + a.id + "': resist_adjust must be -1000..1000");
    if (a.description.size() > 256) e.push_back("ability '" + a.id + "': description must be at most 256 chars");
    if (a.spell && !a.song && a.resource != Resource::Mana) e.push_back("spell '" + a.id + "': spells cost mana");
    if (a.spell && !a.song && cl && cl->combat.mana_per_level <= 0.0f) e.push_back("spell '" + a.id + "': class '" + cl->id + "' has no mana");
    if (a.song) {
      if (!a.spell) e.push_back("ability '" + a.id + "': songs are spells (spells.json)");
      if (a.resource != Resource::None || a.cost != 0 || a.cast_time != 0.0f) e.push_back("song '" + a.id + "': songs have no cost and no cast time");
      if (a.target == TargetType::Corpse || a.has(EffectType::SummonPet) || a.has(EffectType::Charm) || a.has(EffectType::SummonItem))
        e.push_back("song '" + a.id + "': songs cannot resurrect, summon, or charm");
    }
    if (!a.requires_weapon.empty() && (a.requires_weapon != "archery" || a.target != TargetType::Enemy))
      e.push_back("ability '" + a.id + "': requires_weapon must be 'archery' on an enemy-target ability");
    if (!a.position.empty() && (a.position != "behind" || a.target != TargetType::Enemy))
      e.push_back("ability '" + a.id + "': position must be 'behind' on an enemy-target ability");
    if (a.target == TargetType::Pet && !a.has(EffectType::Heal) && !a.has(EffectType::HealPct) && !a.has(EffectType::Hot) && !a.has(EffectType::Buff))
      e.push_back("ability '" + a.id + "': pet-target abilities heal or buff the pet");
    const bool rez = std::any_of(a.effects.begin(), a.effects.end(), [](const EffectDef& x) { return x.type == EffectType::Resurrect; });
    if (rez != (a.target == TargetType::Corpse)) e.push_back("ability '" + a.id + "': corpse targets go with a resurrect effect, and only them");
    for (const auto& ef : a.effects) {
      check_effect(a, ef, e);
      if (ef.type == EffectType::Teleport && ef.destination != "safe_spot" && ef.destination != "bind" && !c.find_city(ef.destination) &&
          !c.find_travel_point(ef.destination))
        e.push_back("ability '" + a.id + "': unknown teleport destination '" + ef.destination + "'");
      if (ef.type == EffectType::SummonPet && !ef.ref.empty() && !c.find_pet(ef.ref)) e.push_back(cat({"ability '", a.id, "': unknown pet '", ef.ref, "'"}));
      if (ef.type == EffectType::SummonItem && !ef.ref.empty()) {
        const ItemDef* it = c.find_item(ef.ref);
        if (!it) e.push_back(cat({"ability '", a.id, "': unknown item '", ef.ref, "'"}));
        else if (!it->summoned) e.push_back(cat({"ability '", a.id, "': item '", ef.ref, "' must be marked summoned"}));
        else if (ef.value > static_cast<float>(it->stack)) e.push_back(cat({"ability '", a.id, "': summons more '", ef.ref, "' than one stack holds"}));
      }
      if (ef.type == EffectType::Illusion && !ef.ref.empty() && !c.find_race(ef.ref) && !c.find_model(ef.ref) && !c.models.empty())
        e.push_back(cat({"ability '", a.id, "': illusion '", ef.ref, "' is neither a race nor a model"}));
      if (ef.type == EffectType::Mount && !ef.ref.empty() && !c.find_model(ef.ref) && !c.models.empty())
        e.push_back(cat({"ability '", a.id, "': mount '", ef.ref, "' is not a model"}));
    }
  }
  // Loot tables that can award an item: used by a mob that some zone spawns, with max_drops > 0.
  std::set<std::string> live_tables;
  for (const auto& z : c.zones)
    for (const auto& sp : z.spawns)
      if (const MobDef* m = c.find_mob(sp.mob); m && !m->loot.empty()) live_tables.insert(m->loot);
  // Spells: each one must be learnable at its level (a starter spell, sold by a trainer, or dropped).
  for (const auto& s : c.spells) {
    // Any scroll that teaches the spell counts as a route.
    std::vector<const ItemDef*> scrolls;
    for (const auto& it : c.items)
      if (it.kind == "scroll" && it.spell == s.id) scrolls.push_back(&it);
    const ClassDef* cl = c.find_class(s.class_id);
    const bool starter = cl && std::find(cl->starter_spells.begin(), cl->starter_spells.end(), s.id) != cl->starter_spells.end();
    bool sold = false;
    bool dropped = false;
    for (const ItemDef* scroll : scrolls) {
      for (const auto& n : c.npcs)
        if (c.find_zone(n.zone) && std::find(n.sells.begin(), n.sells.end(), scroll->id) != n.sells.end() &&
            std::find(n.classes.begin(), n.classes.end(), s.class_id) != n.classes.end())
          sold = true;
      for (const auto& t : c.loot_tables)
        if (t.max_drops > 0 && live_tables.contains(t.id))
        {
          for (const auto& d : t.drops)
            if (d.item == scroll->id && d.chance > 0.0f) dropped = true;
          for (const auto& pool : t.pools)
            for (const auto& en : pool.entries)
              if (en.item == scroll->id && pool.chance > 0.0f) dropped = true;
        }
    }
    if (!starter && !sold && !dropped) e.push_back("spell '" + s.id + "': not reachable (no starter grant, trainer, or loot drop teaches it)");
  }
  for (const auto& cl : c.classes) {
    for (const auto& sid : cl.starter_spells) {
      const AbilityDef* sp = c.find_spell(sid);
      if (!sp) e.push_back("class '" + cl.id + "': unknown starter spell '" + sid + "'");
      else if (sp->class_id != cl.id || sp->level != 1) e.push_back("class '" + cl.id + "': starter spell '" + sid + "' must be its own level-1 spell");
    }
    // Starters are memorized at level 1, so they must fit the gems open at level 1, and the book.
    const std::set<std::string> distinct(cl.starter_spells.begin(), cl.starter_spells.end());
    const auto level1_gems = static_cast<std::size_t>(std::count(R.spells.gem_unlock_levels.begin(), R.spells.gem_unlock_levels.end(), 1));
    if (distinct.size() > level1_gems) e.push_back("class '" + cl.id + "': more starter spells than gems open at level 1");
    if (distinct.size() > static_cast<std::size_t>(std::max(0, R.spells.spellbook_size))) e.push_back("class '" + cl.id + "': starter spells do not fit the spellbook");
    // Every class that has any abilities or spells has some in each level band.
    int total = 0;
    std::array<int, kLevelBands.size()> per_band{};
    for (const AbilityDef* a : all_abilities) {
      if (a->class_id != cl.id) continue;
      ++total;
      for (std::size_t b = 0; b < kLevelBands.size(); ++b)
        if (a->level >= kLevelBands[b].first && a->level <= kLevelBands[b].second) ++per_band[b];
    }
    if (total == 0) {
      // Partial test content leaves classes empty; shipped content (min_class_abilities > 0) may not.
      if (R.content.min_class_abilities > 0) e.push_back("class '" + cl.id + "': has no abilities or spells");
      continue;
    }
    for (std::size_t b = 0; b < kLevelBands.size(); ++b)
      if (per_band[b] == 0 && kLevelBands[b].first <= R.max_level)
        e.push_back("class '" + cl.id + "': no abilities in levels " + std::to_string(kLevelBands[b].first) + "-" + std::to_string(kLevelBands[b].second));
    if (R.content.min_class_abilities > 0 && total < R.content.min_class_abilities)
      e.push_back("class '" + cl.id + "': " + std::to_string(total) + " abilities and spells, needs at least " + std::to_string(R.content.min_class_abilities));
    if (R.content.max_level_gap > 0) {
      // Something new at level 1 and then at least every max_level_gap levels up to max_level.
      std::set<int> levels;
      for (const AbilityDef* a : all_abilities)
        if (a->class_id == cl.id) levels.insert(a->level);
      int prev = 1;
      if (!levels.contains(1)) e.push_back("class '" + cl.id + "': needs an ability at level 1");
      for (int l : levels) {
        if (l - prev > R.content.max_level_gap)
          e.push_back("class '" + cl.id + "': nothing new between levels " + std::to_string(prev) + " and " + std::to_string(l));
        prev = l;
      }
      if (R.max_level - prev > R.content.max_level_gap)
        e.push_back("class '" + cl.id + "': nothing new after level " + std::to_string(prev));
    }
  }
  validate_items(c, e);
  for (const auto& pt : c.pets) {
    const std::string w = "pet '" + pt.id + "': ";
    static const std::set<std::string, std::less<>> kVariants{"elemental", "undead", "spirit", "animated", "beast"};
    if (!kVariants.contains(pt.variant)) e.push_back(w + "variant must be elemental, undead, spirit, animated, or beast");
    if (!c.models.empty() && !c.find_model(pt.model)) e.push_back(cat({w, "unknown model '", pt.model, "'"}));
    if (pt.name.empty() || pt.name.size() > 24) e.push_back(w + "name must be 1..24 chars");
    if (pt.scale < 0.1f || pt.scale > 10.0f) e.push_back(w + "scale must be 0.1..10");
    if (pt.hp_mult <= 0.0f || pt.damage_mult <= 0.0f || pt.threat_mult <= 0.0f) e.push_back(w + "hp_mult, damage_mult and threat_mult must be > 0");
    if (pt.attack_delay < 0.5f || pt.attack_delay > 10.0f) e.push_back(w + "attack_delay must be 0.5..10 s");
    if (pt.run_speed <= 0.0f || pt.run_speed > 20.0f) e.push_back(w + "run_speed must be in (0, 20]");
    if (pt.damage_shield_per_level < 0.0f || pt.damage_shield_per_level > 20.0f) e.push_back(w + "damage_shield_per_level must be 0..20");
    if (!valid_id(pt.body)) e.push_back(w + "body must be 1-32 chars of [a-z0-9_]");
    for (int r : pt.resists)
      if (r < -1 || r > 1000) e.push_back(w + "resists must be 0..1000");
  }
  validate_npcs(c, e);
  validate_loot(c, e);
  for (const auto& m : c.mobs) {
    const std::string w = "mob '" + m.id + "': ";
    if (m.level < 1 || m.level > R.max_level) e.push_back(w + "level must be 1..max_level");
    if (m.scale < 0.1f || m.scale > 10.0f) e.push_back(w + "scale must be 0.1..10");
    if (m.hp_mult <= 0.0f || m.damage_mult <= 0.0f) e.push_back(w + "hp_mult and damage_mult must be > 0");
    if (m.attack_delay < 0.5f || m.attack_delay > 10.0f) e.push_back(w + "attack_delay must be 0.5..10 s");
    if (m.run_speed <= 0.0f || m.run_speed > 20.0f) e.push_back(w + "run_speed must be in (0, 20]");
    if (m.aggro_radius < 0.0f || m.aggro_radius > 100.0f || m.assist_radius < 0.0f || m.assist_radius > 100.0f)
      e.push_back(w + "aggro/assist radius must be 0..100");
    if (m.flee_hp_pct < 0.0f || m.flee_hp_pct >= 1.0f) e.push_back(w + "flee_hp_pct must be in [0, 1)");
    if (m.wander_radius < 0.0f || m.leash_radius < 10.0f) e.push_back(w + "wander_radius must be >= 0 and leash_radius >= 10");
    if (m.respawn_seconds < 1.0f) e.push_back(w + "respawn_seconds must be >= 1");
    if (m.faction.empty()) e.push_back(w + "faction is required");
    if (!m.loot.empty() && !c.find_loot(m.loot)) e.push_back(w + "unknown loot table '" + m.loot + "'");
    if (!valid_id(m.body)) e.push_back(w + "body must be 1-32 chars of [a-z0-9_]");
    for (int r : m.resists)
      if (r < -1 || r > 1000) e.push_back(w + "resists must be 0..1000");
    // Phase 36: townsfolk never fight, so nothing about them may start a fight or drop loot.
    if (m.civilian && (m.guard || m.aggro_radius > 0.0f || m.assist || !m.specials.empty() || m.named || m.boss || !m.loot.empty()))
      e.push_back(w + "a civilian has no aggro, assist, specials or loot, and is no guard, named or boss");
    // Phase 78: a dummy stands where it was put, and nothing comes of it.
    if (m.practice && (m.civilian || m.guard || m.aggro_radius > 0.0f || m.wander_radius > 0.0f || m.assist || !m.specials.empty() || m.named || m.boss || !m.loot.empty() || !m.charm_immune))
      e.push_back(w + "a practice dummy has no aggro, assist, specials or loot, cannot walk or be charmed, and is nobody");
    // Phase 47: what they carry about.
    if (!m.loads.empty() && !m.civilian) e.push_back(w + "only townsfolk (civilian) carry loads about");
    if (m.loads.size() > 8 || std::set<std::string>(m.loads.begin(), m.loads.end()).size() != m.loads.size()) e.push_back(w + "carries at most 8 loads, each listed once");
    if (m.keeps_load && m.loads.size() != 1) e.push_back(w + "keeps_load needs exactly one load, the one it keeps");
    // (What a mob carries is an index into one list or the other.)
    if (const int bi = c.social.find_barks(m.barks); !m.loads.empty() && bi >= 0 && !c.social.barks[static_cast<std::size_t>(bi)].finds.empty())
      e.push_back(w + "has loads, and barks '" + m.barks + "' with a camp's finds: it may carry only one kind");
    // Phase 51: townsfolk stop at a hawker's tray to buy (buy lines), and the hawker hands it over (sell lines).
    if (const int bi = c.social.find_barks(m.barks); !m.loads.empty() && bi >= 0) {
      const BarkSet& bs = c.social.barks[static_cast<std::size_t>(bi)];
      if (m.keeps_load && bs.sell.empty()) e.push_back(w + "keeps its load (a hawker's tray), and barks '" + m.barks + "' has no sell lines");
      if (!m.keeps_load && bs.buy.empty()) e.push_back(w + "carries loads about (and buys at a hawker's tray), and barks '" + m.barks + "' has no buy lines");
      // Phase 52: and stops for a word with another on its rounds: a greeting, news or an answer to it, a farewell.
      const std::pair<const char*, const std::vector<std::string>*> talk[] = {{"greet", &bs.greet}, {"gossip", &bs.gossip}, {"answer", &bs.answer}, {"part", &bs.part}};
      for (const auto& [name, list] : talk)
        if (!m.keeps_load && list->empty()) e.push_back(w + "carries loads about (and stops for a word on its rounds), and barks '" + m.barks + "' has no " + name + " lines");
      // Phase 53: and passes on what it saw happen, or heard of.
      for (std::size_t k = 0; k < kNewsKinds && !m.keeps_load; ++k) {
        if (bs.news[k].saw.empty()) e.push_back(w + "carries loads about (and passes on news), and barks '" + m.barks + "' has no news." + kNewsKindNames[k] + ".saw lines");
        if (bs.news[k].heard.empty()) e.push_back(w + "carries loads about (and passes on news), and barks '" + m.barks + "' has no news." + kNewsKindNames[k] + ".heard lines");
      }
    }
    if (!m.barks.empty() && c.social.find_barks(m.barks) < 0) e.push_back(w + "unknown barks '" + m.barks + "'");
  }
  return e;
}

namespace {

// Every *.json in `dir` (sorted by name), each one object, as {"<key>": [...]}.
nlohmann::json read_dir(const std::filesystem::path& dir, const char* key, std::vector<std::string>& errors, bool required = true) {
  nlohmann::json out = nlohmann::json::object();
  out[key] = nlohmann::json::array();
  std::error_code ec;
  if (!std::filesystem::is_directory(dir, ec)) {
    if (required) errors.push_back(dir.string() + ": directory is missing");
    return out;
  }
  std::vector<std::filesystem::path> files;
  for (const auto& entry : std::filesystem::directory_iterator(dir, ec))
    if (entry.is_regular_file() && entry.path().extension() == ".json") files.push_back(entry.path());
  std::sort(files.begin(), files.end());
  for (const auto& f : files) {
    auto j = read_json(f, errors);
    if (!j.is_object()) {
      errors.push_back(f.string() + ": must be a JSON object");
      continue;
    }
    out[key].push_back(std::move(j));
  }
  if (required && out[key].empty()) errors.push_back(dir.string() + ": no zone files");
  return out;
}

}  // namespace

ContentDocs read_content_docs(const std::filesystem::path& dir) {
  std::vector<std::string> errors;
  ContentDocs d;
  d.rules = read_json(dir / "rules.json", errors);
  d.races = read_json(dir / "races.json", errors);
  d.classes = read_json(dir / "classes.json", errors);
  d.cities = read_json(dir / "cities.json", errors);
  d.zones = read_dir(dir / "zones", "zones", errors);
  d.zone_scenes = read_dir(dir / "zones" / "scenes", "scenes", errors, false);
  d.travel = read_json(dir / "travel.json", errors);
  d.mob_spells = read_json(dir / "mob_spells.json", errors);
  d.factions = read_json(dir / "factions.json", errors);
  d.quests = read_json(dir / "quests.json", errors);
  d.social = read_json(dir / "social.json", errors);
  d.crafts = read_json(dir / "crafts.json", errors);
  d.companions = read_json(dir / "companions.json", errors);
  d.looks = read_json(dir / "looks.json", errors);
  d.events = read_json(dir / "events.json", errors);
  d.delves = read_json(dir / "delves.json", errors);
  d.halls = read_json(dir / "halls.json", errors);
  d.homes = read_json(dir / "homes.json", errors);
  d.skills = read_json(dir / "skills.json", errors);
  d.abilities = read_json(dir / "abilities.json", errors);
  d.items = read_json(dir / "items.json", errors);
  d.loot = read_json(dir / "loot.json", errors);
  d.mobs = read_json(dir / "mobs.json", errors);
  d.spells = read_json(dir / "spells.json", errors);
  d.npcs = read_json(dir / "npcs.json", errors);
  d.pets = read_json(dir / "pets.json", errors);
  d.models = read_json(dir / "models.json", errors);
  d.appearance = read_json(dir / "appearance.json", errors);
  d.item_effects = read_json(dir / "item_effects.json", errors);
  // parse_content treats a null document as "absent" (handy in tests); on disk every file must be
  // an object with its list.
  const std::pair<const char*, const nlohmann::json*> files[] = {
      {"rules.json", &d.rules}, {"races.json", &d.races},         {"classes.json", &d.classes}, {"cities.json", &d.cities},
      {"zones/", &d.zones}, {"zones/scenes/", &d.zone_scenes}, {"travel.json", &d.travel}, {"mob_spells.json", &d.mob_spells}, {"factions.json", &d.factions}, {"quests.json", &d.quests}, {"social.json", &d.social}, {"crafts.json", &d.crafts}, {"companions.json", &d.companions}, {"looks.json", &d.looks}, {"events.json", &d.events}, {"delves.json", &d.delves}, {"halls.json", &d.halls}, {"homes.json", &d.homes}, {"skills.json", &d.skills},       {"abilities.json", &d.abilities}, {"items.json", &d.items},
      {"loot.json", &d.loot},   {"mobs.json", &d.mobs},             {"spells.json", &d.spells},   {"npcs.json", &d.npcs},
      {"pets.json", &d.pets},
      {"models.json", &d.models}, {"appearance.json", &d.appearance}, {"item_effects.json", &d.item_effects}};
  for (const auto& [name, doc] : files)
    if (!doc->is_object()) errors.push_back(std::string(name) + ": must be a JSON object");
  // Visual checks are skipped when no models are defined (partial test content); on disk the
  // catalog must not be empty, or every model reference would go unchecked.
  if (d.models.is_object() && d.models.contains("models") && d.models.at("models").is_array() && d.models.at("models").empty())
    errors.emplace_back("models.json: 'models' must list at least one model");
  if (!errors.empty()) throw_errors(errors);
  return d;
}

Content load_content(const std::filesystem::path& dir) { return parse_content(read_content_docs(dir)); }

}  // namespace ef::game
