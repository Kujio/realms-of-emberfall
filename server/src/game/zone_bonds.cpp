// Phase 63: what grows between a player and the companions they hire: errands, counted while that companion is at their
// side, and keepsakes given to a friend to carry. The rules are in companions.hpp (CompanionBonds, companion_body).
#include <algorithm>

#include "game/zone.hpp"

namespace ef::game {

std::uint64_t Zone::companion_asks(const PlayerEntity& p, std::string_view person) const {
  // Phase 78: the first ever, for one sent to hire somebody, has been paid for by whoever sent them.
  if (p.companions.empty() && p.quests.deeds().count(tally::kHire) == 0)
    for (const auto& a : p.quests.active())
      if (const QuestDef* q = content_.find_quest(a.id); q && a.step >= 0 && a.step < static_cast<int>(q->steps.size()))
        if (const QuestStepDef& s = q->steps[static_cast<std::size_t>(a.step)]; s.type == QuestStepType::Act && s.act == act::kHire) return 0;
  return companion_fee(content_.companions.rules, p.level, p.quests.bonds().is_friend(person));
}

void Zone::errands_on_kill(PlayerEntity& p, const MobDef& m, const Vec3& where, ZoneSink& sink) {
  for (const HiredCompanion& h : p.companions) {
    const MobEntity* c = h.entity != 0 ? find_mob(h.entity) : nullptr;
    if (!c || !c->alive() || horizontal_distance(c->pos, where) > content_.social.group_xp_range) continue;
    if (!p.quests.bonds().on_kill(*h.def, m.id)) continue;
    p.ties_dirty = p.save_dirty = true;
    const CompanionBond* b = p.quests.bonds().find(h.def->id);
    send(sink, p, proto::ChatMessage{kChatSystem, "", h.def->name + "'s errand: " + m.name + " (" + std::to_string(b->count) + "/" + std::to_string(h.def->errand.count) + ")"});
    if (!b->done) continue;
    count_deed(p, tally::kErrand);
    send(sink, p, proto::ChatMessage{kChatSay, h.def->name, h.def->errand.thanks, h.entity});
    send(sink, p, proto::ChatMessage{kChatSystem, "", h.def->name + " is a friend now: they ask less of you, and will carry a keepsake if you give them one."});
  }
}

void Zone::dress_bonds(PlayerEntity& p) {
  for (HiredCompanion& h : p.companions) {
    const CompanionBond* b = p.quests.bonds().find(h.def->id);
    const ItemDef* it = b && !b->keepsake.empty() ? content_.find_item(b->keepsake) : nullptr;
    h.keepsake = it && it->kind == "keepsake" ? it : nullptr;
  }
  p.ties_dirty = true;
}

void Zone::companion_gift(EntityId player, std::string_view person, std::string_view item, ZoneSink& sink) {
  PlayerEntity* pp = find(player);
  if (!pp || pp->transferring) return;
  PlayerEntity& p = *pp;
  const auto say = [&](const std::string& text) { send(sink, p, proto::ChatMessage{kChatSystem, "", text}); };
  HiredCompanion* h = find_hired(p, person);
  if (!h) return say("No companion of yours goes by that name.");
  if (p.dead) return say("You are dead.");
  if (in_combat(p)) return say("Not in the middle of a fight.");
  if (p.trade != 0) return say("You cannot do that while trading.");
  CompanionBonds& bonds = p.quests.bonds();
  const CompanionBond* b = bonds.find(person);
  const std::string had = b ? b->keepsake : std::string();
  const ItemDef* gift = item.empty() ? nullptr : content_.find_item(item);
  if (item.empty() ? had.empty() : had == item) return say(h->def->name + (item.empty() ? " carries nothing of yours." : " carries one of those already."));
  if (!item.empty()) {
    if (!gift || gift->kind != "keepsake" || carried(p, item) < 1) return say("You have no such keepsake with you.");
    if (!bonds.is_friend(person)) return say(h->def->name + " takes no presents from an employer. See to their errand first.");
    if (p.level < gift->req_level) return say("You must be level " + std::to_string(gift->req_level) + " for that one to be of any use to them.");
  }
  if (const ItemDef* d = content_.find_item(had); d && lore_conflict(p.inv, *d))  // Phase 68
    return say("You hold another " + d->name + " by now, and there can be only one.");
  // What they had comes back first, into a pack that has given up the new one: nothing is lost for want of room.
  const Inventory before = p.inv;
  if (gift && !take_carried(p, item, 1)) return say("You have no such keepsake with you.");
  if (content_.find_item(had)) {
    ItemStackState back{had, 1, 0};
    if (!give_item(p, back)) {
      p.inv = before;
      return say("You have no room for what they carry now.");
    }
  }
  bonds.set_keepsake(person, item);
  mark_inventory(p);
  p.save_dirty = true;
  dress_bonds(p);
  if (MobEntity* m = h->entity != 0 ? find_mob(h->entity) : nullptr; m && m->alive()) {
    const float hp = static_cast<float>(m->hp) / static_cast<float>(std::max(1, m->stats.max_hp));
    dress_companion(*m, *h, p.level);
    m->hp = std::clamp(static_cast<int>(std::lround(hp * static_cast<float>(m->stats.max_hp))), 1, m->stats.max_hp);
  }
  say(gift ? h->def->name + " will carry the " + gift->name + "." : h->def->name + " gives you back the " + item_name(had) + ".");
  sink.zone_character_changed(p);
}

void Zone::send_ties(PlayerEntity& p, ZoneSink& sink) {
  p.ties_dirty = false;
  proto::CompanionTies msg;
  for (const HiredCompanion& h : p.companions) {
    const CompanionBond* b = p.quests.bonds().find(h.def->id);
    msg.ties.push_back({h.def->id, h.def->errand.text, static_cast<std::uint16_t>(b ? std::min(b->count, h.def->errand.count) : 0),
                        static_cast<std::uint16_t>(h.def->errand.count), b && b->done, b ? b->keepsake : std::string(),
                        static_cast<std::uint32_t>(std::min<std::uint64_t>(companion_asks(p, h.def->id), 0xFFFFFFFFu))});
  }
  send(sink, p, msg);
}

}  // namespace ef::game
