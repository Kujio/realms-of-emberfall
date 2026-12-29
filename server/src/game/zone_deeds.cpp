// Phase 63: deeds in the zone: what counts towards them, telling a player of a new one, and the list for their journal.
// The rules are in deeds.hpp.
#include <algorithm>

#include "game/zone.hpp"

namespace ef::game {

void Zone::count_deed(PlayerEntity& p, std::string_view what, int n) {
  const auto before = p.quests.deeds().count(what);
  p.quests.deeds().add(what, n);
  p.deeds_dirty = p.save_dirty = true;
  // Phase 65: a title may ask for so many of it. (Only then: the whole list of titles is sent again.)
  const auto now = p.quests.deeds().count(what);
  for (const TitleDef& t : content_.titles)
    if (t.tally == what && before < t.count && now >= t.count) p.titles_dirty = true;
}

void Zone::deeds_on_kill(PlayerEntity& p, const MobDef& m, ZoneSink& sink) {
  count_deed(p, tally::kKill);
  count_deed(p, "kill:" + m.body);
  if (!m.named && !m.boss) return;
  count_deed(p, tally::kNamed);
  if (const TrophyDef* t = content_.halls.trophy_for_mob(m.id)) sink.zone_trophy_won(p, *t);  // Phase 77
}

std::vector<const DeedDef*> Zone::deeds_done(const PlayerEntity& p) const {
  std::vector<const DeedDef*> out;
  for (const DeedDef& d : content_.deeds)
    if (deed_progress(d, p.quests, p.level).done()) out.push_back(&d);
  return out;
}

int Zone::mark_of(const PlayerEntity& p) const {
  int points = 0;
  for (const DeedDef* d : p.deeds) points += d->points;
  return deed_mark(content_.deed_marks, points);
}

void Zone::refresh_deeds(PlayerEntity& p, ZoneSink& sink) {
  p.deeds_dirty = false;
  std::vector<const DeedDef*> now = deeds_done(p);
  bool news = false;
  for (const DeedDef* d : now) {
    if (std::find(p.deeds.begin(), p.deeds.end(), d) != p.deeds.end()) continue;
    news = true;
    send(sink, p, proto::ChatMessage{kChatSystem, "", "Deed done: " + d->name + " (" + std::to_string(d->points) + " points). " + d->text});
  }
  p.deeds = std::move(now);
  if (const int mark = mark_of(p); mark != p.deed_mark) {  // Phase 69
    if (mark > p.deed_mark && mark <= static_cast<int>(content_.deed_marks.size()))
      send(sink, p, proto::ChatMessage{kChatSystem, "", "Your deeds have earned you a mark for all to see: the " + content_.deed_marks[static_cast<std::size_t>(mark) - 1].name + "."});
    p.deed_mark = mark;
    p.titles_dirty = true;  // (their name plate is drawn anew with it)
  }
  if (news) send_deeds(p, sink);
}

void Zone::send_deeds(PlayerEntity& p, ZoneSink& sink) {
  proto::DeedList msg;
  for (const DeedDef& d : content_.deeds) {
    const DeedProgress at = deed_progress(d, p.quests, p.level);
    msg.deeds.push_back({d.id, d.group, d.name, d.text, static_cast<std::uint8_t>(d.points), static_cast<std::uint32_t>(at.have), static_cast<std::uint32_t>(at.want)});
  }
  for (const DeedMark& m : content_.deed_marks) msg.marks.push_back({static_cast<std::uint16_t>(m.points), m.name});
  send(sink, p, msg);
}

void Zone::deeds_open(EntityId player, ZoneSink& sink) {
  if (PlayerEntity* p = find(player)) send_deeds(*p, sink);
}

}  // namespace ef::game
