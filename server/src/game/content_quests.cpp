// Quest content (Phase 6): content/quests.json parsing and the checks that tie quests to NPCs, mobs,
// items, factions and each other (prerequisites exist and never loop).
#include <algorithm>
#include <functional>
#include <map>
#include <numeric>
#include <set>

#include "game/content.hpp"
#include "game/content_parser.hpp"
#include "game/items.hpp"

namespace ef::game {

const QuestDef* Content::find_quest(std::string_view id) const {
  for (const auto& q : quests)
    if (q.id == id) return &q;
  return nullptr;
}

const TitleDef* Content::find_title(std::string_view id) const {
  for (const auto& t : titles)
    if (t.id == id) return &t;
  return nullptr;
}

namespace content_detail {

namespace {

std::vector<QuestRewardItem> reward_items(Parser& p, const json& j, const char* key, const std::string& w) {
  std::vector<QuestRewardItem> out;
  if (!j.is_object() || !j.contains(key)) return out;
  const auto& a = j.at(key);
  if (!a.is_array()) {
    p.error(w + ": '" + key + "' must be an array of {item, count}");
    return out;
  }
  for (std::size_t i = 0; i < a.size(); ++i) {
    const std::string wi = w + "." + key + "[" + std::to_string(i) + "]";
    out.push_back({p.str(a[i], "item", wi), p.integer(a[i], "count", wi, 1, false)});
  }
  return out;
}

}  // namespace

void parse_quests(Parser& p, const ContentDocs& docs, Content& c) {
  const auto* list = p.list(docs.quests, "quests", "quests.json");
  if (!list) return;
  for (std::size_t i = 0; i < list->size(); ++i) {
    const auto& j = (*list)[i];
    const std::string w = "quests[" + std::to_string(i) + "]";
    QuestDef q;
    q.id = p.str(j, "id", w);
    q.name = p.str(j, "name", w);
    q.giver = p.str(j, "giver", w);
    q.turn_in = p.str(j, "turn_in", w, false);
    if (j.is_object() && j.contains("teachers")) q.teachers = p.str_list(j, "teachers", w);  // Phase 79
    q.level = p.integer(j, "level", w, 1);
    q.min_level = p.integer(j, "min_level", w, std::max(1, q.level - 5), false);
    if (j.is_object() && j.contains("classes")) q.classes = p.str_list(j, "classes", w);
    if (j.is_object() && j.contains("prereqs")) q.prereqs = p.str_list(j, "prereqs", w);
    q.max_level = p.integer(j, "max_level", w, 0, false);  // Phase 78
    q.first_steps = p.boolean(j, "first_steps", w, false, false);
    q.daily = p.boolean(j, "daily", w, false, false);
    q.weekly = p.boolean(j, "weekly", w, false, false);
    q.group = p.integer(j, "group", w, 1, false);
    q.repeatable = p.boolean(j, "repeatable", w, false, false) || q.daily || q.weekly;
    q.epic = p.boolean(j, "epic", w, false, false);
    q.zone = p.str(j, "zone", w, false);
    q.offer = p.str(j, "offer", w);
    q.accepted = p.str(j, "accepted", w, false);
    q.progress = p.str(j, "progress", w, false);
    q.complete = p.str(j, "complete", w);
    q.give = reward_items(p, j, "give", w);
    if (j.is_object() && j.contains("steps") && j.at("steps").is_array()) {
      const auto& st = j.at("steps");
      for (std::size_t k = 0; k < st.size(); ++k) {
        const std::string ws = w + ".steps[" + std::to_string(k) + "]";
        QuestStepDef s;
        const std::string type = p.str(st[k], "type", ws);
        if (type == "kill") s.type = QuestStepType::Kill;
        else if (type == "collect") s.type = QuestStepType::Collect;
        else if (type == "talk" || type == "deliver") s.type = QuestStepType::Talk;
        else if (type == "craft") s.type = QuestStepType::Craft;
        else if (type == "act") s.type = QuestStepType::Act;
        else p.error(ws + ": type must be kill, collect, talk, deliver, craft or act");
        if (st[k].is_object() && st[k].contains("mobs")) s.mobs = p.str_list(st[k], "mobs", ws);
        if (st[k].is_object() && st[k].contains("drops_from")) s.drops_from = p.str_list(st[k], "drops_from", ws);
        s.item = p.str(st[k], "item", ws, false);
        s.recipe = p.str(st[k], "recipe", ws, false);
        s.count = p.integer(st[k], "count", ws, 1, false);
        s.npc = p.str(st[k], "npc", ws, false);
        s.chance = p.opt(st[k], "chance", ws, 0.5f);
        s.text = p.str(st[k], "text", ws);
        s.say = p.str(st[k], "say", ws, false);
        s.act = p.str(st[k], "act", ws, false);  // Phase 78
        s.what = p.str(st[k], "what", ws, false);
        s.how = p.str(st[k], "how", ws, false);
        q.steps.push_back(std::move(s));
      }
    } else {
      p.error(w + ": steps must be a non-empty array");
    }
    if (j.is_object() && j.contains("rewards")) {
      const auto& r = j.at("rewards");
      const std::string wr = w + ".rewards";
      q.xp_levels = p.dbl(r, "xp", wr, 0.0);
      q.coin = p.integer(r, "coin", wr, 0, false);
      q.items = reward_items(p, r, "items", wr);
      if (r.is_object() && r.contains("kit")) q.kit = p.str_list(r, "kit", wr);  // Phase 78
      if (r.is_object() && r.contains("choices")) q.choices = p.str_list(r, "choices", wr);
      if (r.is_object() && r.contains("faction")) {
        const auto& f = r.at("faction");
        if (!f.is_object()) p.error(wr + ": faction must be an object of faction -> change");
        for (auto it = f.begin(); f.is_object() && it != f.end(); ++it) q.faction.emplace_back(it.key(), p.integer(f, it.key().c_str(), wr + ".faction", 0));
      }
    }
    c.quests.push_back(std::move(q));
  }
  if (docs.quests.contains("deeds"))  // Phase 63
    if (const auto* deeds = p.list(docs.quests, "deeds", "quests.json"))
      for (std::size_t i = 0; i < deeds->size(); ++i) {
        const auto& j = (*deeds)[i];
        const std::string w = "deeds[" + std::to_string(i) + "]";
        DeedDef d;
        d.id = p.str(j, "id", w);
        d.group = p.str(j, "group", w);
        d.name = p.str(j, "name", w);
        d.text = p.str(j, "text", w);
        d.points = p.integer(j, "points", w, 5);
        d.tally = p.str(j, "tally", w, false);
        d.count = p.integer(j, "count", w, 0, false);
        for (const auto& [key, into] : {std::pair{"places", &d.places}, std::pair{"slain", &d.slain}, std::pair{"quests", &d.quests}})
          if (j.is_object() && j.contains(key)) *into = p.str_list(j, key, w);
        d.quests_done = p.integer(j, "quests_done", w, 0, false);
        d.contracts = p.integer(j, "contracts", w, 0, false);
        d.level = p.integer(j, "level", w, 0, false);
        c.deeds.push_back(std::move(d));
      }
  if (docs.quests.contains("deed_marks"))  // Phase 69
    if (const auto* marks = p.list(docs.quests, "deed_marks", "quests.json"))
      for (std::size_t i = 0; i < marks->size(); ++i) {
        const std::string w = "deed_marks[" + std::to_string(i) + "]";
        c.deed_marks.push_back({p.integer((*marks)[i], "points", w, 0), p.str((*marks)[i], "name", w)});
      }
  if (!docs.quests.contains("titles")) return;  // Phase 61
  const auto* titles = p.list(docs.quests, "titles", "quests.json");
  if (!titles) return;
  for (std::size_t i = 0; i < titles->size(); ++i) {
    const auto& j = (*titles)[i];
    const std::string w = "titles[" + std::to_string(i) + "]";
    TitleDef t;
    t.id = p.str(j, "id", w);
    t.text = p.str(j, "text", w);
    t.how = p.str(j, "how", w);
    if (j.is_object() && j.contains("quests")) t.quests = p.str_list(j, "quests", w);
    if (j.is_object() && j.contains("any_quest")) t.any_quest = p.str_list(j, "any_quest", w);
    if (j.is_object() && j.contains("slain")) t.slain = p.str_list(j, "slain", w);
    t.contracts = p.integer(j, "contracts", w, 0, false);
    t.tally = p.str(j, "tally", w, false);  // Phase 65
    t.count = p.integer(j, "count", w, 0, false);
    t.level = p.integer(j, "level", w, 0, false);
    c.titles.push_back(std::move(t));
  }
}

namespace {

// Phase 79: a lesson is one class's, taught by those who teach it, and asks for nothing its pupils cannot have yet.
void check_lesson(const Content& c, const QuestDef& q, const std::string& w, std::vector<std::string>& e) {
  if (q.classes.size() != 1 || q.repeatable || q.epic || q.first_steps || !q.turn_in.empty() || !q.give.empty())
    e.push_back(w + "a lesson is for one class, once, and ends with those who teach it");
  if (q.teachers.front() != q.giver) e.push_back(w + "a lesson's giver is the first of its teachers");
  std::set<std::string> seen;
  for (const auto& id : q.teachers) {
    const NpcDef* n = c.find_npc(id);
    if (!seen.insert(id).second) e.push_back(w + "names teacher '" + id + "' twice");
    if (!n) e.push_back(w + "teacher '" + id + "' is not an NPC");
    else if (!lesson_giver_role(n->role)) e.push_back(w + "teacher '" + id + "' must have role trainer or questgiver");
    else if (n->role == "trainer" && !q.classes.empty() && std::find(n->classes.begin(), n->classes.end(), q.classes.front()) == n->classes.end())
      e.push_back(w + "teacher '" + id + "' does not teach a " + q.classes.front());
  }
  for (const auto& s : q.steps) {
    if (s.type != QuestStepType::Act || (s.act != act::kLearn && s.act != act::kAbility) || s.what.empty()) continue;
    const AbilityDef* a = c.find_spell(s.what) ? c.find_spell(s.what) : c.find_ability(s.what);
    if (a && (a->passive() || q.classes.empty() || a->class_id != q.classes.front() || a->level > q.min_level))
      e.push_back(w + "asks for '" + s.what + "', which its pupils cannot have at level " + std::to_string(q.min_level));
  }
}

}  // namespace

// Phase 82: who carries what a quest collects without a word of where it comes from: common creatures about its level
// that have it on them at least one time in five, so that the guide can show their grounds.
void find_carriers(Content& c) {
  constexpr float kOften = 0.2f;
  constexpr int kBelow = 10, kAbove = 3;
  for (auto& q : c.quests)
    for (auto& s : q.steps) {
      if (s.type != QuestStepType::Collect || !s.drops_from.empty()) continue;
      for (const auto& m : c.mobs) {
        if (m.named || m.practice || m.level < q.level - kBelow || m.level > q.level + kAbove) continue;
        const LootTable* t = c.find_loot(m.loot);
        if (t && std::any_of(t->drops.begin(), t->drops.end(), [&](const LootDrop& d) { return d.item == s.item && d.chance >= kOften; })) s.carried_by.push_back(m.id);
      }
    }
}

void validate_quests(const Content& c, std::vector<std::string>& e) {
  std::set<std::string> ids;
  auto quest_npc = [&](const std::string& id, const std::string& w, const char* what) {
    const NpcDef* n = c.find_npc(id);
    if (!n) e.push_back(w + what + " '" + id + "' is not an NPC");
    else if (!quest_giver_role(n->role)) e.push_back(w + what + " '" + id + "' must have role questgiver, delver or deedkeeper");
  };
  // Phase 46: a talk or delivery step may also be at a city's merchant, banker or soulbinder.
  auto talk_npc = [&](const std::string& id, const std::string& w) {
    const NpcDef* n = c.find_npc(id);
    if (!n) e.push_back(w + "talk step npc '" + id + "' is not an NPC");
    else if (!quest_talk_role(n->role)) e.push_back(w + "talk step npc '" + id + "' must have role questgiver, vendor, banker or binder");
  };
  // Handing one over would take what is in it too, or leave that nowhere.
  auto no_bag = [](const ItemDef* it, const std::string& w, std::vector<std::string>& out) {
    if (it && it->bag_slots > 0) out.push_back(w + "a quest cannot ask for a bag ('" + it->id + "')");
  };
  for (const auto& q : c.quests) {
    const std::string w = "quest '" + q.id + "': ";
    if (!ids.insert(q.id).second) e.push_back(w + "defined twice");
    if (q.id.size() > 48 || q.name.size() > 64) e.push_back(w + "id at most 48 and name at most 64 characters");
    if (!q.lesson()) quest_npc(q.giver, w, "giver");
    else check_lesson(c, q, w, e);
    if (!q.turn_in.empty()) quest_npc(q.turn_in, w, "turn_in");
    if (q.level < 1 || q.level > c.rules.max_level || q.min_level < 1 || q.min_level > q.level) e.push_back(w + "levels must satisfy 1 <= min_level <= level <= max_level");
    for (const auto& cl : q.classes)
      if (!c.find_class(cl)) e.push_back(w + "unknown class '" + cl + "'");
    for (const auto& pre : q.prereqs) {
      const QuestDef* pq = c.find_quest(pre);
      if (!pq) e.push_back(w + "unknown prerequisite '" + pre + "'");
      else if (pq->repeatable) e.push_back(w + "prerequisite '" + pre + "' is repeatable, which never counts as done");
    }
    if (q.max_level != 0 && (q.max_level < q.level || q.max_level > c.rules.max_level)) e.push_back(w + "max_level must be 0, or from its level to the highest");  // Phase 78
    if (q.first_steps && (q.repeatable || q.epic)) e.push_back(w + "first steps are taken once, by anybody");
    if (q.kit.size() > 3) e.push_back(w + "at most 3 pieces of a kit");
    for (const auto& piece : q.kit)
      for (const auto& cl : c.classes)
        if (const ItemDef* it = c.find_item(cl.armor + "_" + piece); !it) e.push_back(w + "kit names '" + piece + "', and there is no '" + cl.armor + "_" + piece + "'");
        else if (it->req_level > q.min_level || it->lore) e.push_back(w + "kit piece '" + it->id + "' must be for anybody the quest is for, and one may have several");
        else if (std::any_of(c.races.begin(), c.races.end(), [&](const RaceDef& r) { return std::find(r.allowed_classes.begin(), r.allowed_classes.end(), cl.id) != r.allowed_classes.end() && !usable_by(*it, r, cl); }))
          e.push_back(w + "kit piece '" + it->id + "' cannot be worn by every " + cl.id);
    if (q.daily && q.weekly) e.push_back(w + "is daily or weekly, not both");  // Phase 61
    if (q.group < 1 || q.group > c.social.group_max) e.push_back(w + "group must be 1.." + std::to_string(c.social.group_max));
    if (q.steps.empty() || q.steps.size() > 12) e.push_back(w + "needs 1..12 steps");
    if (q.offer.size() > 1000 || q.complete.size() > 1000 || q.progress.size() > 1000 || q.accepted.size() > 1000) e.push_back(w + "texts are at most 1000 characters");
    for (const auto& s : q.steps) {
      if (s.text.empty() || s.text.size() > 120) e.push_back(w + "each step needs a journal text of at most 120 characters");
      if (s.how.size() > 240) e.push_back(w + "how a step is done is told in at most 240 characters");  // Phase 78
      if (s.type != QuestStepType::Act && (!s.act.empty() || !s.what.empty())) e.push_back(w + "only an act step has 'act' and 'what'");
      if (s.count < 1 || s.count > 100) e.push_back(w + "step counts must be 1..100");
      switch (s.type) {
        case QuestStepType::Kill:
          if (s.mobs.empty()) e.push_back(w + "a kill step needs mobs");
          for (const auto& m : s.mobs)
            if (!c.find_mob(m)) e.push_back(w + "kill step names unknown mob '" + m + "'");
          break;
        case QuestStepType::Collect: {
          const ItemDef* it = c.find_item(s.item);
          if (!it) e.push_back(w + "collect step names unknown item '" + s.item + "'");
          else if (static_cast<long long>(s.count) > static_cast<long long>(it->stack) * 8) e.push_back(w + "collect count cannot fit in a pack");  // (64-bit: no overflow)
          no_bag(it, w, e);
          for (const auto& m : s.drops_from)
            if (!c.find_mob(m)) e.push_back(w + "drops_from names unknown mob '" + m + "'");
          if (!s.drops_from.empty() && it && it->kind != "quest") e.push_back(w + "only quest items drop from 'drops_from' (kind quest)");
          if (s.chance <= 0.0f || s.chance > 1.0f) e.push_back(w + "drop chance must be (0, 1]");
          break;
        }
        case QuestStepType::Craft:  // Phase 16
          if (!c.crafts.find_recipe(s.recipe)) e.push_back(w + "craft step names unknown recipe '" + s.recipe + "'");
          break;
        case QuestStepType::Act: {  // Phase 78
          if (std::find(std::begin(act::kAll), std::end(act::kAll), s.act) == std::end(act::kAll)) e.push_back(w + "nobody can do '" + s.act + "' for an act step");
          const ZoneDef* place = s.act == act::kVisit ? c.find_zone(s.what) : nullptr;
          if (s.act == act::kVisit && (!place || place->kind == "test")) e.push_back(w + "visit names '" + s.what + "', which is no zone of the world");
          EquipSlot slot{};
          if (s.act == act::kWear && !equip_slot_from(s.what, slot)) e.push_back(w + "wear names '" + s.what + "', which is no slot");
          if (s.act == act::kLearn && !c.find_spell(s.what)) e.push_back(w + "learn names '" + s.what + "', which is no spell");  // Phase 79
          if (s.act == act::kFeat && std::find(std::begin(feat::kAll), std::end(feat::kAll), s.what) == std::end(feat::kAll)) e.push_back(w + "feat names '" + s.what + "', which nobody can bring off");
          if (s.act == act::kAbility && !s.what.empty() && !c.find_ability(s.what) && !c.find_spell(s.what)) e.push_back(w + "ability names '" + s.what + "', which is none");
          if (s.act != act::kVisit && s.act != act::kWear && s.act != act::kLearn && s.act != act::kFeat && s.act != act::kAbility && !s.what.empty())
            e.push_back(w + "act '" + s.act + "' has no 'what'");
          if (!s.npc.empty() && !c.find_npc(s.npc)) e.push_back(w + "act step npc '" + s.npc + "' is not an NPC");
          break;
        }
        case QuestStepType::Talk:
          talk_npc(s.npc, w);
          if (!s.item.empty() && !c.find_item(s.item)) e.push_back(w + "delivery names unknown item '" + s.item + "'");
          no_bag(c.find_item(s.item), w, e);
          break;
      }
    }
    for (const auto& r : q.give) {
      const ItemDef* it = c.find_item(r.item);
      if (!it) e.push_back(w + "gives unknown item '" + r.item + "'");
      else if (it->kind != "quest") e.push_back(w + "only quest items are handed out on accepting");
      else if (!it->no_trade) e.push_back(w + "items handed out on accepting must be no-trade");  // abandoning takes them back
      // PR #13 review: and worth nothing to a vendor (sell, abandon, accept again would mint coin).
      else if (it->value > 0) e.push_back(w + "items handed out on accepting must have no vendor value");
      if (r.count < 1 || r.count > 100) e.push_back(w + "given counts must be 1..100");  // Phase 19 (audit M12)
    }
    for (const auto& r : q.items) {
      if (!c.find_item(r.item)) e.push_back(w + "rewards unknown item '" + r.item + "'");
      if (r.count < 1 || r.count > 100) e.push_back(w + "reward counts must be 1..100");
    }
    if (q.items.size() > 4) e.push_back(w + "at most 4 reward items");
    // Phase 59: a choice of one among these. Each is an option in the giver's window ("choose:QUEST:ITEM").
    if (!q.choices.empty() && (q.choices.size() < 2 || q.choices.size() > kMaxQuestChoices)) e.push_back(w + "a choice of rewards is of 2.." + std::to_string(kMaxQuestChoices));
    std::set<std::string> choice_ids;
    for (const auto& id : q.choices) {
      const ItemDef* it = c.find_item(id);
      if (!it) e.push_back(w + "offers unknown item '" + id + "'");
      else if (const auto same = [&](const QuestRewardItem& r) { return r.item == id; };
               it->lore && (std::any_of(q.items.begin(), q.items.end(), same) || std::any_of(q.give.begin(), q.give.end(), same)))
        e.push_back(w + "lore item '" + id + "' may be granted only once, one at a time");
      if (!choice_ids.insert(id).second) e.push_back(w + "offers '" + id + "' twice");
      if (quest_choice_key(q.id, id).size() > 64) e.push_back(w + "its id and the offered item '" + id + "' are too long together");
    }
    // Phase 19 (PR #13 review): a lore item is granted one at a time (the check at accepting and at the
    // reward compares with what is carried, so a grant must never add two). Across the gift and the reward
    // too: a lore gift still carried would block the same item as a reward, leaving the quest unfinishable.
    std::set<std::string> lore_seen;
    for (const auto* list : {&q.give, &q.items})
      for (const auto& r : *list)
        if (const ItemDef* it = c.find_item(r.item); it && it->lore && (r.count != 1 || !lore_seen.insert(r.item).second))
          e.push_back(w + "lore item '" + r.item + "' may be granted only once, one at a time");
    for (const auto& [f, v] : q.faction) {
      if (!c.find_faction(f)) e.push_back(w + "rewards standing with unknown faction '" + f + "'");
      if (v < -500 || v > 500) e.push_back(w + "faction rewards must be -500..500");
    }
    if (q.xp_levels < 0.0 || q.xp_levels > 3.0 || q.coin < 0 || q.coin > 10000000) e.push_back(w + "xp must be 0..3 levels and coin 0..10000000");
  }
  // Phase 61: titles, each earned by something that can be done.
  std::set<std::string> title_ids;
  if (c.titles.size() > 64) e.emplace_back("at most 64 titles");
  for (const auto& t : c.titles) {
    const std::string w = "title '" + t.id + "': ";
    if (!title_ids.insert(t.id).second) e.push_back(w + "defined twice");
    if (t.id.empty() || t.id.size() > 32) e.push_back(w + "id must be 1..32 characters");
    if (t.text.empty() || t.text.size() > 48 || t.how.empty() || t.how.size() > 128) e.push_back(w + "text must be 1..48 and how 1..128 characters");
    if (t.quests.empty() && t.any_quest.empty() && t.slain.empty() && t.contracts == 0 && t.level == 0 && t.tally.empty()) e.push_back(w + "asks for nothing");
    if (!t.tally.empty() && std::find(std::begin(tally::kAll), std::end(tally::kAll), t.tally) == std::end(tally::kAll)) e.push_back(w + "nothing counts '" + t.tally + "'");
    if (t.tally.empty() ? t.count != 0 : t.count < 1 || t.count > DeedRecord::kMostCounted) e.push_back(w + "a tally, and only a tally, needs a count of 1..1000000");
    for (const auto* list : {&t.quests, &t.any_quest})
      for (const auto& id : *list) {
        const QuestDef* q = c.find_quest(id);
        if (!q) e.push_back(w + "names unknown quest '" + id + "'");
        else if (q->repeatable) e.push_back(w + "names '" + id + "', which is repeatable and never counts as done");
      }
    for (const auto& id : t.slain)
      if (const MobDef* m = c.find_mob(id); !m || !m->boss) e.push_back(w + "slain names '" + id + "', which is no boss");
    if (t.contracts < 0 || t.contracts > 10000) e.push_back(w + "contracts must be 0..10000");
    if (t.level < 0 || t.level > c.rules.max_level) e.push_back(w + "level must be 0..max_level");
  }
  // Phase 63: deeds, each asking for one kind of thing that can be done.
  std::set<std::string> deed_ids;
  if (c.deeds.size() > 96) e.emplace_back("at most 96 deeds");
  for (const auto& d : c.deeds) {
    const std::string w = "deed '" + d.id + "': ";
    if (!deed_ids.insert(d.id).second) e.push_back(w + "defined twice");
    if (d.id.empty() || d.id.size() > 32) e.push_back(w + "id must be 1..32 characters");
    if (d.group.empty() || d.group.size() > 32 || d.name.empty() || d.name.size() > 48 || d.text.empty() || d.text.size() > 128)
      e.push_back(w + "group must be 1..32, name 1..48 and text 1..128 characters");
    if (d.points < 1 || d.points > 100) e.push_back(w + "points must be 1..100");
    const int kinds = int{!d.tally.empty()} + int{!d.places.empty()} + int{!d.slain.empty()} + int{!d.quests.empty()} + int{d.quests_done != 0} + int{d.contracts != 0} + int{d.level != 0};
    if (kinds != 1) e.push_back(w + "must ask for exactly one kind of thing");
    if (!d.tally.empty()) {
      const bool body = d.tally.starts_with("kill:") && std::any_of(c.mobs.begin(), c.mobs.end(), [&](const MobDef& m) { return m.body == std::string_view(d.tally).substr(5); });
      if (!body && std::find(std::begin(tally::kAll), std::end(tally::kAll), d.tally) == std::end(tally::kAll)) e.push_back(w + "nothing counts '" + d.tally + "'");
    }
    if (d.tally.empty() ? d.count != 0 : d.count < 1 || d.count > DeedRecord::kMostCounted) e.push_back(w + "a tally, and only a tally, needs a count of 1..1000000");
    for (const auto& z : d.places)
      if (const ZoneDef* zone = c.find_zone(z); !zone || zone->kind == "test") e.push_back(w + "places names '" + z + "', which is no zone of the world");
    for (const auto& id : d.slain)
      if (const MobDef* m = c.find_mob(id); !m || !m->boss) e.push_back(w + "slain names '" + id + "', which is no boss");
    for (const auto& id : d.quests)
      if (const QuestDef* q = c.find_quest(id); !q || q->repeatable) e.push_back(w + "quests names '" + id + "', which is no quest that stays done");
    const auto once = std::count_if(c.quests.begin(), c.quests.end(), [](const QuestDef& q) { return !q.repeatable && q.classes.empty(); });
    if (d.quests_done < 0 || d.quests_done > once) e.push_back(w + "quests_done must be 0.." + std::to_string(once) + ", as many as anyone can do");
    if (d.contracts < 0 || d.contracts > 10000) e.push_back(w + "contracts must be 0..10000");
    if (d.level < 0 || d.level > c.rules.max_level) e.push_back(w + "level must be 0..max_level");
  }
  // Phase 69: the marks their points earn.
  if (c.deed_marks.size() > 5) e.emplace_back("at most 5 deed marks");
  const std::int64_t all_points = std::accumulate(c.deeds.begin(), c.deeds.end(), std::int64_t{0}, [](std::int64_t n, const DeedDef& d) { return n + d.points; });
  int last_points = 0;
  for (const DeedMark& m : c.deed_marks) {
    if (m.name.empty() || m.name.size() > 24) e.emplace_back("deed_marks: a name must be 1..24 characters");
    if (m.points <= last_points || m.points > all_points) e.push_back("deed mark '" + m.name + "': points must rise, and be no more than all deeds give");
    last_points = m.points;
  }
  // Prerequisites never form a loop.
  std::map<std::string, int> state;  // 0 unvisited, 1 visiting, 2 done
  std::function<bool(const QuestDef&)> visit = [&](const QuestDef& q) {
    int& s = state[q.id];
    if (s == 1) return false;
    if (s == 2) return true;
    s = 1;
    for (const auto& pre : q.prereqs)
      if (const QuestDef* pq = c.find_quest(pre); pq && !visit(*pq)) return false;
    state[q.id] = 2;
    return true;
  };
  for (const auto& q : c.quests)
    if (!visit(q)) {
      e.push_back("quest '" + q.id + "': its prerequisites loop back to it");
      break;
    }
  for (const auto& n : c.npcs)
    if (quest_giver_role(n.role) && (!n.classes.empty() || !n.sells.empty() || !n.stock.empty() || !n.wares.empty() || !n.travel.empty()))
      e.push_back("npc '" + n.id + "': quest givers teach, sell and carry no one");
}

}  // namespace content_detail

}  // namespace ef::game
