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

void Zone::deeds_on_kill(PlayerEntity& p, const MobDef& m) {
  count_deed(p, tally::kKill);
  count_deed(p, "kill:" + m.body);
  if (m.named || m.boss) count_deed(p, tally::kNamed);
}

std::vector<const DeedDef*> Zone::deeds_done(const PlayerEntity& p) const {
  std::vector<const DeedDef*> out;
  for (const DeedDef& d : content_.deeds)
    if (deed_progress(d, p.quests, p.level).done()) out.push_back(&d);
  return out;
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
  if (news) send_deeds(p, sink);
}

void Zone::send_deeds(PlayerEntity& p, ZoneSink& sink) {
  proto::DeedList msg;
  for (const DeedDef& d : content_.deeds) {
    const DeedProgress at = deed_progress(d, p.quests, p.level);
    msg.deeds.push_back({d.id, d.group, d.name, d.text, static_cast<std::uint8_t>(d.points), static_cast<std::uint32_t>(at.have), static_cast<std::uint32_t>(at.want)});
  }
  send(sink, p, msg);
}

void Zone::deeds_open(EntityId player, ZoneSink& sink) {
  if (PlayerEntity* p = find(player)) send_deeds(*p, sink);
}

}  // namespace ef::game
