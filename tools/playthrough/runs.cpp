#include "runs.hpp"

#include <algorithm>
#include <functional>
#include <set>

#include "game/items.hpp"
#include <nlohmann/json.hpp>

#include "game/rules.hpp"

namespace ef::playthrough {

using namespace ef::game;

std::vector<const RaceDef*> races_for(const Content& c, const std::string& class_id) {
  std::vector<const RaceDef*> out;
  for (const auto& r : c.races)
    if (r.allowed_classes.empty() || std::find(r.allowed_classes.begin(), r.allowed_classes.end(), class_id) != r.allowed_classes.end()) out.push_back(&r);
  return out;
}

namespace {

// Makes the character, of the `which`-th race that may be of the class. Its id, or 0.
std::int64_t make(World& w, const std::string& class_id, std::size_t which, const std::string& city, Story& s, std::string& why) {
  const Content& c = w.content();
  const auto races = races_for(c, class_id);
  if (races.empty()) return why = "no race may be of the class", 0;
  const RaceDef& r = *races[which % races.size()];
  s.class_id = class_id;
  s.race = r.id;
  s.city = r.cities.empty() ? c.cities.front().id : r.cities.front();
  if (!city.empty() && std::find(r.cities.begin(), r.cities.end(), city) != r.cities.end()) s.city = city;
  return w.make_character("Robot", r.id, class_id, s.city, why);
}

}  // namespace

void grow(const Content& c, db::CharacterRecord& rec, const std::string& class_id, const std::string& race_id, int level, const std::function<bool(const std::string&)>& unknown) {
  const ClassDef& cd = *c.find_class(class_id);
  const RaceDef& race = *c.find_race(race_id);
  rec.level = level;
  rec.xp = total_xp_for_level(level, c.rules.xp);
  rec.coin = static_cast<std::uint64_t>(4 * companion_fee(c.companions.rules, level) + 2000);
  rec.spellbook.clear();
  for (const AbilityDef* a : c.spells_for(class_id))
    if (a->level <= level && !unknown(a->id)) rec.spellbook.push_back(a->id);
  rec.skills.clear();
  for (const auto& [sid, cap] : cd.skills) rec.skills.emplace_back(sid, skill_cap(cap, level));
  std::vector<db::StoredItem> bags;
  for (const auto& it : rec.items)
    if (const ItemDef* d = c.find_item(it.item_id); d && d->is_bag()) bags.push_back(it);
  rec.items = bags;
  for (const auto& [slot, item] : recommended_kit(c, race, cd, level)) {
    const ItemDef* d = c.find_item(item);
    rec.items.push_back({static_cast<int>(slot), item, d && d->kind == "ammo" ? d->stack : 1, 0.0f});
  }
}

namespace {

// From the middle of the road: everything that is for lower levels lies behind them, and they stand at the outpost where the
// land of their level begins.
bool start_at(World& w, std::int64_t id, Story& s, int level, std::string& why) {
  const Content& c = w.content();
  auto rec = w.load(id);
  if (!rec) return why = "the character is not there", false;
  grow(c, *rec, s.class_id, s.race, level, [](const std::string&) { return false; });
  nlohmann::json done = nlohmann::json::array();
  for (const auto& q : c.quests)
    if (!q.repeatable && !q.epic && (q.level < level || q.first_steps)) done.push_back(q.id);
  rec->quests = QuestBook::from_json(nlohmann::json{{"active", nlohmann::json::array()}, {"done", done}, {"first_steps", 2}}.dump()).to_json();
  const ZoneDef* at = nullptr;
  for (const auto& n : c.npcs)
    if (const ZoneDef* z = n.role == "binder" ? c.find_zone(n.zone) : nullptr; z && z->level_min <= level && (!at || z->level_min > at->level_min))
      at = z, rec->x = n.x + 2.0f, rec->z = n.z + 2.0f;
  if (at) rec->zone = at->id, rec->y = at->ground_at(rec->x, rec->z);
  return w.save(*rec) || (why = "the character could not be saved", false);
}

}  // namespace

Story play_road(const Content& c, const std::string& class_id, const RunOptions& opt) {
  Story s;
  World w(c, opt.seed);
  std::string why;
  const std::int64_t id = make(w, class_id, static_cast<std::size_t>(opt.seed), "", s, why);
  if (id == 0) return ++s.notes["no character: " + why], s;
  if (opt.from_level > 1 && !start_at(w, id, s, opt.from_level, why)) return ++s.notes[why], s;
  Robot r(w, s, opt.talkative, opt.hears);
  if (!r.enter(id)) return ++s.notes["could not enter the world"], s;
  while (r.now() < opt.hours * 3600.0 && !s.cut_off && s.levels.back().first < opt.to_level) {
    w.tick();
    r.step();
  }
  return s;
}

std::vector<const QuestDef*> quests_up_to(const Content& c, int level) {
  std::vector<const QuestDef*> out;
  for (const auto& q : c.quests)
    if (q.level <= level && !q.repeatable && !q.epic && !for_raids(c, q) && std::none_of(q.steps.begin(), q.steps.end(), [](const QuestStepDef& s) { return s.type == QuestStepType::Craft; }))
      out.push_back(&q);
  return out;
}

QuestTry play_quest(const Content& c, const std::string& quest, const RunOptions& opt) {
  QuestTry t;
  t.quest = quest;
  const QuestDef* q = c.find_quest(quest);
  if (!q) return t.why = "there is no such quest", t;
  // Of its class, or of one of them all, by the quest's name: so that all classes come up.
  std::vector<std::string> classes = q->classes;
  if (classes.empty())
    for (const auto& cd : c.classes) classes.push_back(cd.id);
  std::size_t mix = static_cast<std::size_t>(opt.seed);
  for (const char ch : quest) mix = mix * 31 + static_cast<unsigned char>(ch);
  t.class_id = classes[mix % classes.size()];
  if (!opt.class_id.empty()) {
    if (std::find(classes.begin(), classes.end(), opt.class_id) == classes.end()) return t.why = "not a quest for a " + opt.class_id, t;
    t.class_id = opt.class_id;
  }
  // From the quest's own city, if it is of one.
  std::size_t which = 0;
  std::string home;
  const auto races = races_for(c, t.class_id);
  const NpcDef* giver = c.find_npc(q->giver);
  for (std::size_t i = 0; i < races.size(); ++i)
    for (const auto& city : races[i]->cities)
      if (const CityDef* at = c.find_city(city); at && giver && at->zone == giver->zone) which = i, home = city;
  World w(c, opt.seed);
  Story& s = t.story;
  const std::int64_t id = make(w, t.class_id, which, home, s, t.why);
  if (id == 0) return t;
  auto rec = w.load(id);
  if (!rec) return t.why = "the character is not there", t;
  t.level = std::max({1, q->level, q->min_level});
  if (q->max_level > 0) t.level = std::min(t.level, q->max_level);

  std::vector<std::string> done;
  const std::function<void(const QuestDef&)> before = [&](const QuestDef& d) {
    for (const auto& p : d.prereqs)
      if (const QuestDef* e = c.find_quest(p); e && std::find(done.begin(), done.end(), p) == done.end()) before(*e), done.push_back(p);
  };
  before(*q);
  nlohmann::json book = {{"active", nlohmann::json::array()}, {"done", done}};
  if (!q->first_steps) book["first_steps"] = 2;  // (they would rather do without)
  // It stands by the giver (a lesson's: the first who teaches it).
  if (const NpcDef* n = giver && !q->first_steps ? giver : nullptr)
    if (const ZoneDef* z = c.find_zone(n->zone)) {
      rec->zone = z->id;
      rec->x = n->x + 2.0f;
      rec->z = n->z + 2.0f;
      rec->y = z->ground_at(rec->x, rec->z);
    }
  if (t.level > 1) {
    // What a lesson is to teach they do not know yet.
    grow(c, *rec, t.class_id, s.race, t.level, [&](const std::string& spell) { return std::any_of(q->steps.begin(), q->steps.end(), [&](const QuestStepDef& st) { return st.act == act::kLearn && st.what == spell; }); });
  }
  if (q->first_steps) {  // They come straight from the steps before it, with what those gave.
    const auto pack = [&](const std::string& item, int count) {
      for (std::size_t i = 0; i < kGeneralSlots; ++i)
        if (const int slot = general_code(i); std::none_of(rec->items.begin(), rec->items.end(), [&](const db::StoredItem& it) { return it.slot == slot; }))
          return rec->items.push_back({slot, item, count, 0.0f});
    };
    for (const auto& p : done) {
      const QuestDef& d = *c.find_quest(p);
      for (const auto& gift : d.items) pack(gift.item, gift.count);
      for (const auto& piece : d.kit) pack(c.find_class(t.class_id)->armor + "_" + piece, 1);
    }
  }
  rec->quests = QuestBook::from_json(book.dump()).to_json();
  if (!w.save(*rec)) return t.why = "the character could not be saved", t;

  Robot r(w, s, opt.talkative, opt.hears);
  r.only(quest);
  if (!r.enter(id)) return t.why = "could not enter the world", t;
  const auto over = [&] {
    const auto it = s.quests.find(quest);
    return it != s.quests.end() && (it->second.done >= 0.0 || !it->second.stuck.empty());
  };
  // Its giver, straight away: the guide points to what suits them best, which may be another.
  while (r.now() < opt.hours * 3600.0 && !s.cut_off && !over()) {
    w.tick();
    r.step();
  }
  if (!s.quests.contains(quest)) t.why = "it was never taken";
  return t;
}

nlohmann::json to_json(const Story& s) {
  nlohmann::json j;
  j["class"] = s.class_id;
  j["race"] = s.race;
  j["city"] = s.city;
  j["seconds"] = s.seconds;
  j["coin"] = s.coin;
  j["cut_off"] = s.cut_off;
  j["levels"] = nlohmann::json::array();
  j["quests"] = nlohmann::json::object();
  for (const auto& [level, at] : s.levels) j["levels"].push_back({level, at});
  for (const auto& [id, q] : s.quests)
    j["quests"][id] = {{"level_taken", q.level_taken}, {"level_done", q.level_done}, {"taken", q.taken}, {"done", q.done}, {"busy", q.busy}, {"walked", q.walked},
                       {"deaths", q.deaths}, {"set_aside", q.set_aside}, {"company", q.company}, {"stuck", q.stuck}};
  for (const auto& d : s.deaths) j["deaths"].push_back({{"level", d.level}, {"zone", d.zone}, {"by", d.by}, {"by_level", d.by_level}, {"at_once", d.at_once}, {"quest", d.quest}});
  j["spent"] = s.spent;
  for (const auto& [level, sec] : s.idle) j["idle"][std::to_string(level)] = sec;
  j["notes"] = s.notes;
  return j;
}

nlohmann::json to_json(const QuestTry& t) {
  nlohmann::json j = to_json(t.story);
  j["quest"] = t.quest;
  j["level"] = t.level;
  j["why"] = t.why;
  j["finished"] = t.done();
  return j;
}

}  // namespace ef::playthrough
