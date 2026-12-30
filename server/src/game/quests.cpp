#include "game/quests.hpp"

#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

namespace ef::game {

namespace {

constexpr std::int64_t kDaySeconds = 86400;

// Division rounding down, and the remainder that goes with it (never negative).
std::int64_t floor_div(std::int64_t a, std::int64_t b) { return a / b - (a % b < 0 ? 1 : 0); }
std::int64_t floor_mod(std::int64_t a, std::int64_t b) { return a - floor_div(a, b) * b; }

}  // namespace

const ActiveQuest* QuestBook::find(std::string_view id) const {
  for (const auto& a : active_)
    if (a.id == id) return &a;
  return nullptr;
}

ActiveQuest* QuestBook::find_mut(std::string_view id) {
  for (auto& a : active_)
    if (a.id == id) return &a;
  return nullptr;
}

bool QuestBook::is_done(std::string_view id) const { return std::find(done_.begin(), done_.end(), id) != done_.end(); }

bool QuestBook::done_on(std::string_view id, std::int64_t day) const {
  return std::any_of(daily_.begin(), daily_.end(), [&](const auto& d) { return d.second > day || (d.second == day && d.first == id); });
}

bool QuestBook::done_in(std::string_view id, std::int64_t week) const {
  return std::any_of(weekly_.begin(), weekly_.end(), [&](const auto& d) { return d.second > week || (d.second == week && d.first == id); });
}

bool QuestDef::given_by(std::string_view npc) const {
  return giver == npc || std::find(teachers.begin(), teachers.end(), npc) != teachers.end();
}

bool QuestBook::has_slain(std::string_view boss) const { return std::find(slain_.begin(), slain_.end(), boss) != slain_.end(); }

bool QuestBook::slay(std::string_view boss) {
  if (boss.empty() || has_slain(boss) || slain_.size() >= kMaxSlain) return false;
  slain_.emplace_back(boss);
  return true;
}

QuestRefusal QuestBook::can_accept(const QuestDef& q, int level, std::string_view class_id, std::int64_t day) const {
  if (find(q.id)) return QuestRefusal::Active;
  if (!q.repeatable && is_done(q.id)) return QuestRefusal::Done;
  if (q.daily && done_on(q.id, day)) return QuestRefusal::Today;
  if (q.weekly && done_in(q.id, quest_week(day))) return QuestRefusal::Week;
  // Class and prerequisites first: a "come back at level N" hint is only for quests you could take then.
  if (!q.classes.empty() && std::find(q.classes.begin(), q.classes.end(), class_id) == q.classes.end()) return QuestRefusal::Class;
  for (const auto& pre : q.prereqs)
    if (!is_done(pre)) return QuestRefusal::Prereq;
  if (level < q.min_level) return QuestRefusal::Level;
  if (q.max_level > 0 && level > q.max_level) return QuestRefusal::Grown;  // Phase 78
  if (active_.size() >= kMaxActive) return QuestRefusal::Full;
  return QuestRefusal::None;
}

bool QuestBook::accept(const QuestDef& q) {
  if (find(q.id) || active_.size() >= kMaxActive) return false;
  active_.push_back({q.id, 0, 0});
  return true;
}

bool QuestBook::abandon(std::string_view id) {
  const auto before = active_.size();
  std::erase_if(active_, [&](const ActiveQuest& a) { return a.id == id; });
  return active_.size() != before;
}

std::vector<std::string> QuestBook::on_kill(const std::vector<const QuestDef*>& defs, std::string_view mob_id) {
  return count_up(defs, [&](const QuestStepDef& s) {
    return s.type == QuestStepType::Kill && std::find(s.mobs.begin(), s.mobs.end(), mob_id) != s.mobs.end();
  });
}

std::vector<std::string> QuestBook::on_craft(const std::vector<const QuestDef*>& defs, std::string_view recipe_id) {
  return count_up(defs, [&](const QuestStepDef& s) { return s.type == QuestStepType::Craft && s.recipe == recipe_id; });
}

std::vector<std::string> QuestBook::on_act(const std::vector<const QuestDef*>& defs, std::string_view act, std::string_view what) {
  return count_up(defs, [&](const QuestStepDef& s) { return s.type == QuestStepType::Act && s.act == act && (s.what.empty() || s.what == what); });
}

std::vector<std::string> QuestBook::count_up(const std::vector<const QuestDef*>& defs, const std::function<bool(const QuestStepDef&)>& counts) {
  std::vector<std::string> moved;
  for (auto& a : active_) {
    const QuestDef* q = nullptr;
    for (const QuestDef* d : defs)
      if (d && d->id == a.id) q = d;
    if (!q || a.step >= static_cast<int>(q->steps.size())) continue;
    const QuestStepDef& s = q->steps[static_cast<std::size_t>(a.step)];
    if (!counts(s)) continue;
    ++a.count;
    if (a.count >= s.count) {
      ++a.step;
      a.count = 0;
    }
    moved.push_back(a.id);
  }
  return moved;
}

bool QuestBook::try_collect(const QuestDef& q, int carried) {
  ActiveQuest* a = find_mut(q.id);
  if (!a || a->step >= static_cast<int>(q.steps.size())) return false;
  const QuestStepDef& s = q.steps[static_cast<std::size_t>(a->step)];
  if (s.type != QuestStepType::Collect || carried < s.count) return false;
  ++a->step;
  a->count = 0;
  return true;
}

bool QuestBook::try_talk(const QuestDef& q, std::string_view npc_id, bool has_item) {
  ActiveQuest* a = find_mut(q.id);
  if (!a || a->step >= static_cast<int>(q.steps.size())) return false;
  const QuestStepDef& s = q.steps[static_cast<std::size_t>(a->step)];
  if (s.type != QuestStepType::Talk || s.npc != npc_id) return false;
  if (!s.item.empty() && !has_item) return false;
  ++a->step;
  a->count = 0;
  return true;
}

bool QuestBook::ready(const QuestDef& q) const {
  const ActiveQuest* a = find(q.id);
  return a && a->step >= static_cast<int>(q.steps.size());
}

bool QuestBook::complete(const QuestDef& q, std::int64_t day) {
  const std::int64_t week = quest_week(day);
  if (!ready(q) || (q.daily && done_on(q.id, day)) || (q.weekly && done_in(q.id, week))) return false;
  abandon(q.id);
  if (q.daily) {  // Phase 59: earlier days' are done with
    std::erase_if(daily_, [&](const auto& d) { return d.second < day; });
    daily_.emplace_back(q.id, day);  // (at most one for each daily there is)
  }
  if (q.weekly) {  // Phase 61
    std::erase_if(weekly_, [&](const auto& d) { return d.second < week; });
    weekly_.emplace_back(q.id, week);
    contracts_ = std::min(contracts_ + 1, 1000000);
  }
  if (!q.repeatable && !is_done(q.id)) done_.push_back(q.id);
  return true;
}

std::string QuestBook::to_json() const {
  nlohmann::json j = nlohmann::json::object();
  j["active"] = nlohmann::json::array();
  for (const auto& a : active_) j["active"].push_back({{"id", a.id}, {"step", a.step}, {"count", a.count}});
  j["done"] = done_;
  if (!daily_.empty()) {
    j["daily"] = nlohmann::json::object();
    for (const auto& [id, day] : daily_) j["daily"][id] = day;
  }
  if (!weekly_.empty()) {
    j["weekly"] = nlohmann::json::object();
    for (const auto& [id, week] : weekly_) j["weekly"][id] = week;
  }
  if (contracts_ > 0) j["contracts"] = contracts_;
  if (!slain_.empty()) j["slain"] = slain_;
  if (!title_.empty()) j["title"] = title_;
  if (!deeds_.empty()) j["deeds"] = deeds_.to_json();
  if (!bonds_.empty()) j["bonds"] = bonds_.to_json();
  if (first_steps_ != FirstSteps::None) j["first_steps"] = static_cast<int>(first_steps_);
  return j.dump();
}

QuestBook QuestBook::from_json(std::string_view text) {
  QuestBook b;
  const auto j = nlohmann::json::parse(text, nullptr, false);
  if (!j.is_object()) return b;
  if (j.contains("active") && j.at("active").is_array())
    for (const auto& a : j.at("active")) {
      if (!a.is_object() || !a.contains("id") || !a.at("id").is_string()) continue;
      ActiveQuest q;
      q.id = a.at("id").get<std::string>();
      if (q.id.empty() || q.id.size() > 48 || b.find(q.id)) continue;
      q.step = a.contains("step") && a.at("step").is_number_integer() ? std::clamp(a.at("step").get<int>(), 0, 64) : 0;
      q.count = a.contains("count") && a.at("count").is_number_integer() ? std::clamp(a.at("count").get<int>(), 0, 10000) : 0;
      if (b.active_.size() < kMaxActive) b.active_.push_back(std::move(q));
    }
  if (j.contains("done") && j.at("done").is_array())
    for (const auto& d : j.at("done"))
      if (d.is_string() && !d.get<std::string>().empty() && b.done_.size() < 4096 && !b.is_done(d.get<std::string>())) b.done_.push_back(d.get<std::string>());
  if (j.contains("daily") && j.at("daily").is_object())
    for (const auto& [id, day] : j.at("daily").items())
      if (!id.empty() && id.size() <= 48 && day.is_number_integer() && b.daily_.size() < 4096) b.daily_.emplace_back(id, day.get<std::int64_t>());
  if (j.contains("weekly") && j.at("weekly").is_object())
    for (const auto& [id, week] : j.at("weekly").items())
      if (!id.empty() && id.size() <= 48 && week.is_number_integer() && b.weekly_.size() < 4096) b.weekly_.emplace_back(id, week.get<std::int64_t>());
  if (j.contains("contracts") && j.at("contracts").is_number_integer())
    b.contracts_ = static_cast<int>(std::clamp<std::int64_t>(j.at("contracts").get<std::int64_t>(), 0, 1000000));
  if (j.contains("slain") && j.at("slain").is_array())
    for (const auto& s : j.at("slain"))
      if (s.is_string() && s.get_ref<const std::string&>().size() <= 48) b.slay(s.get_ref<const std::string&>());
  if (j.contains("title") && j.at("title").is_string() && j.at("title").get_ref<const std::string&>().size() <= 32) b.title_ = j.at("title").get<std::string>();
  if (j.contains("deeds")) b.deeds_ = DeedRecord::from_json(j.at("deeds"));
  if (j.contains("bonds")) b.bonds_ = CompanionBonds::from_json(j.at("bonds"));
  if (j.contains("first_steps") && j.at("first_steps").is_number_integer())
    b.first_steps_ = static_cast<FirstSteps>(std::clamp<std::int64_t>(j.at("first_steps").get<std::int64_t>(), 0, 2));
  return b;
}

std::int64_t quest_day(std::int64_t unix_seconds, int reset_hour) { return floor_div(unix_seconds - std::int64_t{reset_hour} * 3600, kDaySeconds); }

std::int64_t quest_day_left(std::int64_t unix_seconds, int reset_hour) {
  return kDaySeconds - floor_mod(unix_seconds - std::int64_t{reset_hour} * 3600, kDaySeconds);
}

// Day 0 (1970-01-01) was a Thursday: three days after a Monday.
std::int64_t quest_week(std::int64_t day) { return floor_div(day + 3, 7); }

std::int64_t quest_week_left(std::int64_t unix_seconds, int reset_hour) {
  return quest_day_left(unix_seconds, reset_hour) + (6 - floor_mod(quest_day(unix_seconds, reset_hour) + 3, 7)) * kDaySeconds;
}

bool title_earned(const TitleDef& t, const QuestBook& book, int level) {
  const auto done = [&](const std::string& id) { return book.is_done(id); };
  return level >= t.level && book.contracts() >= t.contracts && (t.tally.empty() || book.deeds().count(t.tally) >= t.count) &&
         std::all_of(t.quests.begin(), t.quests.end(), done) &&
         (t.any_quest.empty() || std::any_of(t.any_quest.begin(), t.any_quest.end(), done)) &&
         std::all_of(t.slain.begin(), t.slain.end(), [&](const std::string& id) { return book.has_slain(id); });
}

std::vector<const QuestDef*> daily_offers(const std::vector<QuestDef>& quests, std::string_view giver, std::int64_t day, int count) {
  std::vector<const QuestDef*> pool;
  for (const auto& q : quests)
    if (q.daily && q.giver == giver) pool.push_back(&q);
  const auto n = static_cast<std::int64_t>(pool.size());
  if (n <= count) return pool;
  std::vector<const QuestDef*> out;
  out.reserve(static_cast<std::size_t>(std::max(count, 0)));
  for (std::int64_t i = 0; i < count; ++i) out.push_back(pool[static_cast<std::size_t>(floor_mod(floor_mod(day, n) * count + i, n))]);
  return out;
}

int quest_suits(const QuestDef& q, int level, int zones) {
  if (q.level > level + 1) return kNoSuit;
  if (q.first_steps) return zones;
  const int below = std::max(0, level - q.level);
  // One far below them is worth little; a zone's walk weighs as much as two levels.
  return 100 + below * 2 + (q.level > level ? 1 : 0) + zones * 4;
}

std::uint64_t quest_xp(double xp_levels, std::uint64_t xp_for_next_level) {
  if (!(xp_levels > 0.0)) return 0;
  return static_cast<std::uint64_t>(std::llround(static_cast<double>(xp_for_next_level) * std::min(xp_levels, 5.0)));
}

}  // namespace ef::game
