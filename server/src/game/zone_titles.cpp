// Phase 61: titles in the zone: which a player has earned (the rules are in quests.hpp), telling them of a new one,
// and the one they choose to go by, which everybody sees after their name.
#include <algorithm>
#include <cctype>

#include "game/zone.hpp"

namespace ef::game {

namespace {

std::string lower(std::string_view s) {
  std::string out(s);
  std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return out;
}

}  // namespace

std::string Zone::title_of(const PlayerEntity& p) const {
  if (p.quests.title().empty()) return {};
  const TitleDef* t = content_.find_title(p.quests.title());
  return t && title_earned(*t, p.quests, p.level) ? t->text : std::string();
}

void Zone::refresh_titles(PlayerEntity& p, ZoneSink& sink) {
  p.titles_dirty = false;
  std::vector<const TitleDef*> now;
  proto::TitleList msg;
  for (const TitleDef& t : content_.titles) {
    const bool earned = title_earned(t, p.quests, p.level);
    msg.titles.push_back({t.id, t.text, t.how, earned});
    if (!earned) continue;
    now.push_back(&t);
    if (p.titles && std::find(p.titles->begin(), p.titles->end(), &t) == p.titles->end())
      send(sink, p, proto::ChatMessage{kChatSystem, "", "You have earned a title: " + p.name + " " + t.text + ". Choose it in your journal, or with /title."});
  }
  p.titles = std::move(now);
  const std::string shown = title_of(p);
  if (!shown.empty()) msg.chosen = p.quests.title();
  if ((p.title_shown && *p.title_shown != shown) || p.mark_shown != p.deed_mark) respawn_spot_watchers(p.id, sink);  // chosen, or gone with a level lost
  p.title_shown = shown;
  p.mark_shown = p.deed_mark;  // Phase 69
  msg.mark = static_cast<std::uint8_t>(p.deed_mark);
  send(sink, p, msg);
}

void Zone::title_choose(EntityId player, std::string_view title_id, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p || p->quests.title() == title_id) return;
  const TitleDef* t = title_id.empty() ? nullptr : content_.find_title(title_id);
  if (!title_id.empty() && (!t || !title_earned(*t, p->quests, p->level)))
    return send(sink, *p, proto::ChatMessage{kChatSystem, "", "You have not earned that title."});
  p->quests.set_title(title_id);
  p->save_dirty = true;
  p->titles_dirty = true;  // (and those who see them are told, at the end of the tick)
  send(sink, *p, proto::ChatMessage{kChatSystem, "", t ? "You are now known as " + p->name + " " + t->text + "." : std::string("You go by your name alone.")});
}

void Zone::title_command(EntityId player, std::string_view what, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return;
  const auto tell = [&](const std::string& text) { send(sink, *p, proto::ChatMessage{kChatSystem, "", text}); };
  const std::string want = lower(what);
  if (want == "off" || want == "none") return title_choose(player, "", sink);
  if (want.empty()) {
    int n = 0;
    for (const TitleDef& t : content_.titles) {
      if (!title_earned(t, p->quests, p->level)) continue;
      ++n;
      tell("  " + p->name + " " + t.text + (t.id == p->quests.title() ? "  (chosen)" : ""));
    }
    return tell(n == 0 ? "You have earned no title yet. Your journal tells how." : "/title NAME to choose one, /title off for none.");
  }
  for (const TitleDef& t : content_.titles) {  // by its words, with or without the first ("the", "of"), or its id
    const std::string text = lower(t.text);
    const auto space = text.find(' ');
    if (want == text || want == t.id || (space != std::string::npos && want == text.substr(space + 1))) return title_choose(player, t.id, sink);
  }
  tell("There is no such title. /title lists those you have earned.");
}

}  // namespace ef::game
