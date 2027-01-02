// Quests in the zone (Phase 6): talking to quest givers (dialogue with offers, turn-ins and news),
// accepting and completing quests with their rewards, kill credit for the whole loot party, quest
// items that drop only while you need them, and the journal the client shows. The rules are in quests.hpp.
#include <algorithm>
#include <cmath>

#include "game/crafting.hpp"
#include "game/lockouts.hpp"
#include "game/zone.hpp"

namespace ef::game {

namespace {

constexpr std::size_t kMaxOptions = 16;

// The pack and its bags: not the bank, and not what is worn.
bool carry_slot(SlotCode code) { return !in_bank(code) && (code >> 8) != 0; }

std::string cut(const std::string& s, std::size_t n) { return s.size() <= n ? s : s.substr(0, n); }

}  // namespace

int Zone::carried(const PlayerEntity& p, std::string_view item_id) const {
  int n = 0;
  p.inv.for_each([&](SlotCode code, const ItemStackState& st) {
    if (st.item_id == item_id && carry_slot(code)) n += st.count;
  });
  return n;
}

bool Zone::take_carried(PlayerEntity& p, std::string_view item_id, int count) {
  if (count <= 0) return true;
  if (carried(p, item_id) < count) return false;
  int left = count;
  std::vector<SlotCode> slots;
  p.inv.for_each([&](SlotCode code, const ItemStackState& st) {
    if (st.item_id == item_id && carry_slot(code)) slots.push_back(code);
  });
  for (SlotCode code : slots) {
    if (left <= 0) break;
    ItemStackState* st = p.inv.at(code);
    if (!st) continue;
    const int take = std::min(left, st->count);
    st->count -= take;
    left -= take;
    if (st->count <= 0) *st = ItemStackState{};
  }
  mark_inventory(p);
  p.save_dirty = true;
  return true;
}

std::vector<const QuestDef*> Zone::active_quest_defs(const PlayerEntity& p) const {
  std::vector<const QuestDef*> out;
  for (const auto& a : p.quests.active())
    if (const QuestDef* q = content_.find_quest(a.id)) out.push_back(q);
  return out;
}

void Zone::quest_say(PlayerEntity& p, const NpcEntity& n, const std::string& text, ZoneSink& sink) {
  if (!text.empty()) send(sink, p, proto::ChatMessage{kChatSay, n.def->name, text, n.id});
}

// Talk and delivery steps naming this NPC, and collect steps finished at it (the turn-in NPC).
void Zone::advance_at_npc(PlayerEntity& p, const NpcEntity& npc, ZoneSink& sink, const QuestDef* chosen) {
  const NpcDef& n = *npc.def;
  // Phase 63: two trades may want the same seals. With enough for all, all are taken; else none are, until the player
  // says which it is for (by accepting it, or by asking about it).
  const auto enough_for_all = [&](const std::string& item) {
    std::int64_t wanted = 0;
    for (const QuestDef* q : active_quest_defs(p)) {
      const ActiveQuest* a = p.quests.find(q->id);
      if (!a || a->step >= static_cast<int>(q->steps.size())) continue;
      const QuestStepDef& s = q->steps[static_cast<std::size_t>(a->step)];
      if (s.item != item) continue;
      if (s.type == QuestStepType::Collect && q->ends_at(n.id)) wanted += s.count;
      if (s.type == QuestStepType::Talk && s.npc == n.id) wanted += std::max(1, s.count);  // (a delivery here goes first)
    }
    return carried(p, item) >= wanted;
  };
  bool moved = true;
  for (int guard = 0; moved && guard < 32; ++guard) {
    moved = false;
    for (const QuestDef* q : active_quest_defs(p)) {
      const ActiveQuest* a = p.quests.find(q->id);
      if (!a || a->step >= static_cast<int>(q->steps.size())) continue;
      const QuestStepDef& s = q->steps[static_cast<std::size_t>(a->step)];
      if (s.type == QuestStepType::Talk && s.npc == n.id) {
        const bool has = s.item.empty() || carried(p, s.item) >= std::max(1, s.count);
        if (p.quests.try_talk(*q, n.id, has)) {
          if (!s.item.empty()) take_carried(p, s.item, std::max(1, s.count));
          quest_say(p, npc, s.say, sink);
          send(sink, p, proto::ChatMessage{kChatSystem, "", q->name + ": " + s.text + " - done."});
          p.journal_dirty = true;
          p.save_dirty = true;  // Phase 19 (audit, low): a talk step is progress to save
          moved = true;
        }
      } else if (s.type == QuestStepType::Collect && q->ends_at(n.id)) {
        if ((q == chosen || enough_for_all(s.item)) && p.quests.try_collect(*q, carried(p, s.item))) {
          take_carried(p, s.item, s.count);
          send(sink, p, proto::ChatMessage{kChatSystem, "", q->name + ": you hand over " + std::to_string(s.count) + " " + item_name(s.item) + "."});
          p.journal_dirty = true;
          moved = true;
        }
      }
    }
  }
}

void Zone::npc_talk(EntityId player, EntityId npc, ZoneSink& sink) {
  PlayerEntity* pp = find(player);
  if (!pp) return;
  PlayerEntity& p = *pp;
  if (p.dead) return send(sink, p, proto::ChatMessage{kChatSystem, "", "You are dead."});
  const NpcEntity* who = service_npc(npc);
  if (MobEntity* m = who ? nullptr : find_mob(npc)) return hail_mob(p, *m, sink);  // Phase 37: townsfolk and guards answer a hail
  // Phase 46: a hawker hailed shows its tray (a client's Talk on any townsperson is this message).
  if (who && who->def->role == "vendor" && !npcs_.contains(npc)) return vendor_open(player, npc, sink);
  if (who && who->def->role == "trainer") return trainer_open(player, npc, sink);  // Phase 79
  if (who && who->def->role == "mount") return mount_look(p, *who, sink);  // Phase 50
  if (const NpcEntity* h = who && who->def->role == "herald" ? npc_in_reach(p, npc, "herald") : nullptr) {  // Phase 64 (the board itself is the game server's)
    if (!npc_refuses(p, *h, sink)) send(sink, p, proto::ChatMessage{kChatSay, cut(h->def->name, 32), cut(h->def->greeting, 256), h->id});
    return;
  }
  if (!who || !quest_giver_role(who->def->role) || !std::binary_search(p.known.begin(), p.known.end(), npc))
    return send(sink, p, proto::ChatMessage{kChatSystem, "", "They have nothing to say to you."});
  const NpcEntity* n = npc_in_reach(p, npc, who->def->role.c_str());
  if (!n) return send(sink, p, proto::ChatMessage{kChatSystem, "", "You are too far away to talk to " + who->def->name + "."});
  if (!walker_receives(p, npc, sink) || npc_refuses(p, *n, sink)) return;
  walker_attend(npc, p);
  const auto steps_on = [&] {  // Phase 78: how far the first steps are, -1 without any under way
    for (const QuestDef* q : active_quest_defs(p))
      if (q->first_steps && !p.quests.ready(*q)) return p.quests.find(q->id)->step;
    return -1;
  };
  const int before = steps_on();
  advance_at_npc(p, *n, sink);
  if (const int now = steps_on(); before >= 0 && now > before) return;  // (what to do next has been said, and a window would only be in the way)
  send_dialog(p, *n, n->def->greeting, sink);
}

const NpcEntity* Zone::herald() const {
  const auto it = std::find_if(npcs_.begin(), npcs_.end(), [](const auto& kv) { return kv.second.def->role == "herald"; });
  return it == npcs_.end() ? nullptr : &it->second;
}

// Phase 59: a daily is on offer on the days its giver's turn comes round to it; the rest always.
bool Zone::quest_on_offer(const QuestDef& q) const {
  if (!q.daily) return true;
  const auto up = daily_offers(content_.quests, q.giver, today(), rules_.quests.daily_offers);
  return std::find(up.begin(), up.end(), &q) != up.end();
}

std::string Zone::bounties_change_in() const { return format_span(quest_day_left(wall_now_, rules_.quests.daily_reset_hour)); }
std::string Zone::contracts_change_in() const { return format_span(quest_week_left(wall_now_, rules_.quests.daily_reset_hour)); }

// Phase 59: what the player may pick from: the choices their race and class can use, or all if they can use none.
std::vector<const ItemDef*> Zone::quest_choices(const PlayerEntity& p, const QuestDef& q) const {
  std::vector<const ItemDef*> all;
  std::vector<const ItemDef*> mine;
  for (const auto& id : q.choices)
    if (const ItemDef* d = content_.find_item(id)) {
      all.push_back(d);
      if (p.race_def && p.class_def && usable_by(*d, *p.race_def, *p.class_def)) mine.push_back(d);
    }
  return mine.empty() ? all : mine;
}

void Zone::send_dialog(PlayerEntity& p, const NpcEntity& n, const std::string& text, ZoneSink& sink) {
  proto::NpcDialog d;
  d.npc_id = n.id;
  d.name = cut(n.def->name, 64);
  d.text = cut(text, 1024);
  auto add = [&](const std::string& key, const std::string& label) {
    if (d.options.size() < kMaxOptions) d.options.push_back({cut(key, 64), cut(label, 96)});
  };
  for (const QuestDef* q : active_quest_defs(p)) {
    if (const QuestStepDef* s = q->given_by(n.def->id) ? quest_goods_lost(p, *q) : nullptr) add("again:" + q->id, "I have lost what you gave me: " + item_name(s->item));
    if (!q->ends_at(n.def->id)) continue;
    if (p.quests.ready(*q)) add("complete:" + q->id, "[Complete] " + q->name);
    else {
      const ActiveQuest* a = p.quests.find(q->id);
      const QuestStepDef* s = a && a->step < static_cast<int>(q->steps.size()) ? &q->steps[static_cast<std::size_t>(a->step)] : nullptr;
      const bool waits = s && s->type == QuestStepType::Collect && carried(p, s->item) >= s->count;  // (another wants the same)
      add("status:" + q->id, (waits ? "[Hand over] " : "[In progress] ") + q->name);
    }
  }
  const auto bounties = daily_offers(content_.quests, n.def->id, today(), rules_.quests.daily_offers);
  if (!bounties.empty() && text == n.def->greeting) {
    const bool contract = std::any_of(content_.quests.begin(), content_.quests.end(), [&](const QuestDef& q) { return q.weekly && q.giver == n.def->id; });
    d.text = cut(text + "\n\n(New bounties go up in " + bounties_change_in() + (contract ? ", contracts in " + contracts_change_in() : "") + ".)", 1024);
  }
  for (const auto& q : content_.quests) {
    if (!q.given_by(n.def->id) || (q.daily && std::find(bounties.begin(), bounties.end(), &q) == bounties.end())) continue;
    const QuestRefusal r = p.quests.can_accept(q, p.level, p.class_id, today());
    if (r == QuestRefusal::Today) add("offer:" + q.id, "[Done today] " + q.name);
    else if (r == QuestRefusal::Week) add("offer:" + q.id, "[Done this week] " + q.name);
    // Offers you can take now, and (to tell you there is more) ones only a few levels away.
    else if (r == QuestRefusal::None) add("offer:" + q.id, q.name + " (level " + std::to_string(q.level) + ")");
    else if (r == QuestRefusal::Level && q.min_level <= p.level + 3) add("offer:" + q.id, q.name + " (from level " + std::to_string(q.min_level) + ")");
  }
  if (n.def->role == "trainer") add("train", "Show me what you can teach.");  // Phase 79
  send(sink, p, d);
}

std::string Zone::take_quest(PlayerEntity& p, const QuestDef& q, ZoneSink& sink) {
  // Phase 19 (audit M11): a lore item they already have is not handed over again.
  for (const auto& g : q.give)
    if (const ItemDef* d = content_.find_item(g.item); d && lore_conflict(p.inv, *d))
      return "You already carry " + d->name + ", and there can be only one.";
  // Whatever the giver hands over must fit; nothing is given unless all of it does.
  Inventory trial = p.inv;
  for (const auto& g : q.give) {
    ItemStackState st{g.item, g.count, 0};
    if (!game::give_item(trial, content_, st)) return "You have no room for what I would give you. Make some space first.";
  }
  for (const auto& g : q.give) {
    ItemStackState st{g.item, g.count, 0};
    give_item(p, st);
  }
  if (!q.give.empty()) mark_inventory(p);
  p.quests.accept(q);
  if (q.first_steps) p.quests.set_first_steps(QuestBook::FirstSteps::Begun);  // Phase 78 (one who skipped them has come back)
  p.journal_dirty = true;
  p.save_dirty = true;
  send(sink, p, proto::ChatMessage{kChatSystem, "", "You have accepted the quest: " + q.name + "."});
  return {};
}

const QuestStepDef* Zone::quest_goods_lost(const PlayerEntity& p, const QuestDef& q) const {
  const ActiveQuest* a = p.quests.find(q.id);
  if (!a || a->step < 0 || a->step >= static_cast<int>(q.steps.size())) return nullptr;
  const QuestStepDef& s = q.steps[static_cast<std::size_t>(a->step)];
  const bool given = std::any_of(q.give.begin(), q.give.end(), [&](const QuestRewardItem& g) { return g.item == s.item; });
  return s.type == QuestStepType::Talk && given && count_item(p.inv, s.item) < std::max(1, s.count) ? &s : nullptr;
}

std::ptrdiff_t Zone::count_goods_lost(const PlayerEntity& p) const {
  return std::count_if(p.quests.active().begin(), p.quests.active().end(), [&](const ActiveQuest& a) {
    const QuestDef* q = content_.find_quest(a.id);
    return q && quest_goods_lost(p, *q);
  });
}

void Zone::quest_goods_again(PlayerEntity& p, const NpcEntity& n, const QuestDef& q, ZoneSink& sink) {
  const QuestStepDef* s = q.given_by(n.def->id) ? quest_goods_lost(p, q) : nullptr;
  if (!s) return send_dialog(p, n, n.def->greeting, sink);
  ItemStackState st{s->item, std::max(1, s->count) - count_item(p.inv, s->item), 0};
  if (!can_give(p.inv, content_, st)) return send_dialog(p, n, "You have no room for what I would give you. Make some space first.", sink);
  give_item(p, st);
  mark_inventory(p);
  p.journal_dirty = true;
  p.save_dirty = true;
  send(sink, p, proto::ChatMessage{kChatSystem, "", "You receive " + item_name(s->item) + "."});
  send_dialog(p, n, "It happens. I had put another by, just in case. Mind this one.", sink);
}

bool Zone::could_take(const PlayerEntity& p, const QuestDef& q) const {
  if (!quest_on_offer(q) || p.quests.can_accept(q, p.level, p.class_id, today()) != QuestRefusal::None) return false;
  const NpcDef* giver = content_.find_npc(q.giver);
  return !giver || giver->faction.empty() || !content_.find_faction(giver->faction) || !refuses_service(regard(p, giver->faction));
}

void Zone::quest_share(EntityId player, std::string_view quest_id, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  const QuestDef* q = p ? content_.find_quest(quest_id) : nullptr;
  if (!q || !p->quests.find(quest_id)) return;
  const auto tell = [&](const std::string& text) { send(sink, *p, proto::ChatMessage{kChatSystem, "", text}); };
  if (q->epic) return tell("That task is yours alone.");
  if (!quest_on_offer(*q)) return tell("That bounty is no longer up.");  // taken on another day
  const Group* g = group_of(*p);
  if (!g) return tell("You are not in a group.");
  int offered = 0;
  int busy = 0;
  for (const auto& mate : g->members) {
    PlayerEntity* o = mate.char_id == p->char_id ? nullptr : find_by_char(mate.char_id);
    if (!o || !could_take(*o, *q) || sink.zone_ignores(*o, *p)) continue;
    // An offer they have not answered stays: their answer names no quest, so it must not change under them.
    if (o->shared.quest && tick_ < o->shared.expires_tick) {
      if (o->shared.quest == q) {
        ++offered;  // asked already
      } else {
        ++busy;
        tell(o->name + " is still thinking over another quest.");
      }
      continue;
    }
    ++offered;
    const float seconds = content_.social.group_invite_seconds;
    o->shared = {q, p->char_id, tick_ + ticks(seconds)};
    send(sink, *o, proto::SocialInvite{3, p->name, q->name, static_cast<std::uint32_t>(std::lround(seconds * 1000.0f))});
    send(sink, *o, proto::ChatMessage{kChatSystem, "", p->name + " shares a quest with you: " + q->name + ". (/questaccept to take it, /questdecline to refuse)"});
  }
  if (offered == 0 && busy > 0) return;
  if (offered == 0) return tell("Nobody else of your group here could take on " + q->name + ".");
  tell("You share " + q->name + " with your group.");
}

void Zone::quest_share_answer(EntityId player, bool accept, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return;
  const auto tell = [&](PlayerEntity& to, const std::string& text) { send(sink, to, proto::ChatMessage{kChatSystem, "", text}); };
  const PlayerEntity::SharedQuest s = std::exchange(p->shared, {});
  if (!s.quest || tick_ >= s.expires_tick) return tell(*p, "Nobody is sharing a quest with you.");
  const QuestDef& q = *s.quest;
  PlayerEntity* from = find_by_char(s.from_char);
  if (!accept) {
    if (from) tell(*from, p->name + " does not take on " + q.name + ".");
    return tell(*p, "You leave " + q.name + " to them.");
  }
  if (p->dead) return tell(*p, "You are dead.");
  if (p->trade != 0) return tell(*p, "You cannot do that while trading.");  // Phase 68
  // It may have changed since they were asked: the day, their level, their journal, their name with the giver's people.
  if (!could_take(*p, q))
    return tell(*p, "You cannot take on " + q.name + " now.");
  if (!take_quest(*p, q, sink).empty()) return tell(*p, "You have no room for what comes with " + q.name + ", or carry it already.");
  if (from) tell(*from, p->name + " takes on " + q.name + ".");
}

void Zone::npc_choose(EntityId player, EntityId npc, std::string_view key, ZoneSink& sink) {
  PlayerEntity* pp = find(player);
  if (!pp) return;
  PlayerEntity& p = *pp;
  if (p.dead) return;
  if (p.trade != 0) return send(sink, p, proto::ChatMessage{kChatSystem, "", "You cannot do that while trading."});  // Phase 68
  const NpcEntity* n = npc_in_reach(p, npc, "questgiver");
  if (!n) n = npc_in_reach(p, npc, "delver");  // Phase 66
  if (!n) n = npc_in_reach(p, npc, "deedkeeper");  // Phase 86
  if (!n) n = npc_in_reach(p, npc, "trainer");  // Phase 79
  if (n && n->def->role == "trainer" && std::find(n->def->classes.begin(), n->def->classes.end(), p.class_id) == n->def->classes.end()) return;
  if (!n) return send(sink, p, proto::ChatMessage{kChatSystem, "", "You are too far away."});
  if (!walker_receives(p, npc, sink) || npc_refuses(p, *n, sink)) return;
  walker_attend(npc, p);
  const auto colon = key.find(':');
  const std::string_view verb = key.substr(0, colon);
  std::string_view qid = colon == std::string_view::npos ? std::string_view{} : key.substr(colon + 1);
  std::string_view picked;  // Phase 59: "choose:QUEST:ITEM"
  if (verb == "choose")
    if (const auto at = qid.find(':'); at != std::string_view::npos) {
      picked = qid.substr(at + 1);
      qid = qid.substr(0, at);
    }
  const QuestDef* q = qid.empty() ? nullptr : content_.find_quest(qid);
  auto back = [&](const std::string& text) { send_dialog(p, *n, text, sink); };
  if (verb == "train" && n->def->role == "trainer") return send_trainer_window(p, *n, sink);  // Phase 79
  if (verb == "back" || !q) return back(n->def->greeting);
  if (verb == "offer") {
    if (!q->given_by(n->def->id) || !quest_on_offer(*q)) return back(n->def->greeting);
    proto::NpcDialog d;
    d.npc_id = n->id;
    d.name = cut(n->def->name, 64);
    std::string text = q->offer;
    const QuestRefusal r = p.quests.can_accept(*q, p.level, p.class_id, today());
    if (r == QuestRefusal::Today) text = "That one is done for today, and paid for. New bounties go up in " + bounties_change_in() + ".";
    if (r == QuestRefusal::Week) text = "That contract is fulfilled, and paid for. It is up again in " + contracts_change_in() + ".";
    if (r == QuestRefusal::Level) text += "\n\n(Come back when you are level " + std::to_string(q->min_level) + ".)";
    if (q->group > 1) text += "\n\n(Kills count only with " + std::to_string(q->group) + " or more of your group at them.)";
    d.text = cut(text, 1024);
    if (r == QuestRefusal::None) d.options.push_back({cut("accept:" + q->id, 64), "I will do it."});
    d.options.push_back({"back", "Perhaps another time."});
    return send(sink, p, d);
  }
  if (verb == "accept") {
    if (!q->given_by(n->def->id) || !quest_on_offer(*q)) return back(n->def->greeting);
    const QuestRefusal r = p.quests.can_accept(*q, p.level, p.class_id, today());
    if (r == QuestRefusal::Full) return back("Your mind is already full of errands. Finish or abandon one first.");
    if (r != QuestRefusal::None) return back(n->def->greeting);
    if (const std::string why = take_quest(p, *q, sink); !why.empty()) return back(why);
    advance_at_npc(p, *n, sink, q);  // a first step that is "talk to me" is already done
    return back(q->accepted.empty() ? n->def->greeting : q->accepted);
  }
  if (verb == "again") return quest_goods_again(p, *n, *q, sink);
  if (verb == "status") {
    if (!q->ends_at(n->def->id) || !p.quests.find(q->id)) return back(n->def->greeting);
    advance_at_npc(p, *n, sink, q);
    if (p.quests.ready(*q)) return npc_choose(player, npc, "complete:" + q->id, sink);
    return back(q->progress.empty() ? "Have you finished what I asked?" : q->progress);
  }
  if (verb == "complete") {
    if (!q->ends_at(n->def->id) || !p.quests.ready(*q)) return back(n->def->greeting);
    const auto choices = quest_choices(p, *q);
    if (choices.size() <= 1) return complete_quest(p, *n, *q, choices.empty() ? std::string_view{} : std::string_view(choices.front()->id), sink);
    proto::NpcDialog d;  // Phase 59: which of them will it be?
    d.npc_id = n->id;
    d.name = cut(n->def->name, 64);
    d.text = cut(q->complete + "\n\nChoose your reward:", 1024);
    for (const ItemDef* it : choices) d.options.push_back({quest_choice_key(q->id, it->id), cut(it->name, 96)});
    d.options.push_back({"back", "Let me think about it."});
    return send(sink, p, d);
  }
  if (verb == "choose") {
    if (!q->ends_at(n->def->id) || !p.quests.ready(*q)) return back(n->def->greeting);
    const auto choices = quest_choices(p, *q);
    if (std::none_of(choices.begin(), choices.end(), [&](const ItemDef* it) { return it->id == picked; })) return back(n->def->greeting);
    return complete_quest(p, *n, *q, picked, sink);
  }
  back(n->def->greeting);
}

void Zone::complete_quest(PlayerEntity& p, const NpcEntity& n, const QuestDef& q, std::string_view choice, ZoneSink& sink) {
  if (q.daily && p.quests.done_on(q.id, today()))  // (only a clock set back brings this about)
    return send_dialog(p, n, "That one is paid for today. Come back when new bounties go up.", sink);
  if (q.weekly && p.quests.done_in(q.id, quest_week(today())))
    return send_dialog(p, n, "That one is paid for this week. Come back when the contract is up again.", sink);
  std::vector<QuestRewardItem> rewards = q.items;
  if (!choice.empty()) rewards.push_back({std::string(choice), 1});
  for (const auto& piece : q.kit) rewards.push_back({p.class_def->armor + "_" + piece, 1});  // Phase 78
  for (const auto& r : rewards)  // Phase 19 (audit M11): a lore reward they already hold waits
    if (const ItemDef* d = content_.find_item(r.item); d && lore_conflict(p.inv, *d))
      return send_dialog(p, n, "You already hold " + d->name + ", and there can be only one. Part with it, then come back.", sink);
  Inventory trial = p.inv;
  for (const auto& r : rewards) {
    ItemStackState st{r.item, r.count, 0};
    if (game::give_item(trial, content_, st)) continue;
    // Phase 82: with room in their bags, "make room" says nothing to one who is to have another bag.
    const ItemDef* d = content_.find_item(r.item);
    if (d && d->is_bag())
      return send_dialog(p, n, "Your reward is a bag, and bags do not go inside bags. Free one of the eight places of the pack itself, then come back.", sink);
    return send_dialog(p, n, "Make room in your pack for your reward, then come back.", sink);
  }
  if (!p.quests.complete(q, today())) return;
  send(sink, p, proto::ChatMessage{kChatSystem, "", "You have completed the quest: " + q.name + "!"});
  for (const auto& r : rewards) {
    ItemStackState st{r.item, r.count, 0};
    give_item(p, st);
    send(sink, p, proto::ChatMessage{kChatSystem, "", "You receive " + (r.count > 1 ? std::to_string(r.count) + " " : std::string()) + item_name(r.item) + "."});
  }
  if (!rewards.empty()) mark_inventory(p);
  if (q.coin > 0) add_coin(p.id, static_cast<std::uint64_t>(q.coin), sink);
  for (const auto& [f, v] : q.faction) adjust_faction(p.id, f, v, sink);
  // Phase 18: a quest of the top level is sized on the last level that still has a step (59 to 60), so
  // its experience reaches those still levelling; award_xp gives nothing to someone already at the top.
  if (const std::uint64_t xp = quest_xp(q.xp_levels, q.level, rules_.max_level, rules_.xp); xp > 0 && p.xp < total_xp_for_level(rules_.max_level, rules_.xp)) {
    send(sink, p, proto::ChatMessage{kChatSystem, "", "You gain experience!"});
    award_xp(p, xp, sink);
  }
  p.journal_dirty = true;
  p.titles_dirty = p.deeds_dirty = true;  // Phase 61, 63
  if (q.daily) count_deed(p, tally::kBounty);
  p.save_dirty = true;
  sink.zone_character_changed(p);
  send_dialog(p, n, q.complete, sink);
}

void Zone::quest_abandon(EntityId player, std::string_view quest_id, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return;
  const QuestDef* q = content_.find_quest(quest_id);
  const ActiveQuest* a = q ? p->quests.find(quest_id) : nullptr;
  if (!a) return;
  // Phase 68: goods change hands here, so not from beyond the grave nor under an open trade.
  if (p->dead) return send(sink, *p, proto::ChatMessage{kChatSystem, "", "You are dead."});
  if (p->trade != 0) return send(sink, *p, proto::ChatMessage{kChatSystem, "", "You cannot do that while trading."});
  // Phase 59: goods of the player's own already handed over (trade loot, bounty seals) are given back; what the quest
  // itself had creatures drop is not. All or nothing: with no room for them, the quest is kept.
  Inventory back = p->inv;
  bool returned = false;
  for (std::size_t i = 0; i < q->steps.size() && static_cast<int>(i) < a->step; ++i) {
    const QuestStepDef& s = q->steps[i];
    if (s.type != QuestStepType::Collect || !s.drops_from.empty()) continue;
    if (const ItemDef* d = content_.find_item(s.item); d && lore_conflict(back, *d))  // Phase 68
      return send(sink, *p, proto::ChatMessage{kChatSystem, "", "You hold another " + d->name + " by now, and there can be only one. Part with it, then abandon this."});
    ItemStackState st{s.item, s.count, 0};
    if (!game::give_item(back, content_, st))
      return send(sink, *p, proto::ChatMessage{kChatSystem, "", "Make room in your pack for what you handed over, then abandon it."});
    returned = true;
  }
  if (!p->quests.abandon(quest_id)) return;
  if (q->first_steps && p->quests.first_steps() != QuestBook::FirstSteps::Skipped) {  // Phase 78
    p->quests.set_first_steps(QuestBook::FirstSteps::Skipped);
    const NpcDef* guide = content_.find_npc(q->giver);
    send(sink, *p, proto::ChatMessage{kChatSystem, "", "You will find your own way. " + (guide ? guide->name : std::string("Your guide")) + " is there if you change your mind."});
  }
  if (returned) {
    p->inv = std::move(back);
    mark_inventory(*p);
    send(sink, *p, proto::ChatMessage{kChatSystem, "", "You are given back what you handed over for it."});
  }
  // Phase 19 (audit M11): what the giver handed over goes back with the errand (as much as is still
  // carried or banked), or accepting and abandoning again would mint it without end. Gifts are no-trade
  // (the content checks it), so the pack and the bank are everywhere they can be.
  bool took = false;
  for (const auto& g : q->give) {
    int taken = take_from_pack(p->inv, g.item, g.count);
    p->inv.for_each_mut([&](SlotCode s, ItemStackState& st) {
      if (taken >= g.count || !in_bank(s) || st.item_id != g.item) return;
      const int take = std::min(g.count - taken, st.count);
      st.count -= take;
      taken += take;
      if (st.count <= 0) st = {};
    });
    took = taken > 0 || took;
  }
  if (took) {
    mark_inventory(*p);
    send(sink, *p, proto::ChatMessage{kChatSystem, "", "You hand back what you were given for it."});
  }
  p->journal_dirty = true;
  p->save_dirty = true;
  send(sink, *p, proto::ChatMessage{kChatSystem, "", "You abandon the quest: " + q->name + "."});
}

void Zone::quest_progress(PlayerEntity& p, const std::vector<std::string>& moved, ZoneSink& sink) {
  for (const auto& id : moved) {
    const QuestDef* q = content_.find_quest(id);
    const ActiveQuest* a = p.quests.find(id);
    if (!q || !a) continue;
    p.journal_dirty = true;
    p.save_dirty = true;
    // The step just finished (count reset) or advanced.
    const int done_step = a->count == 0 ? a->step - 1 : a->step;
    if (done_step < 0 || done_step >= static_cast<int>(q->steps.size())) continue;
    const QuestStepDef& s = q->steps[static_cast<std::size_t>(done_step)];
    const int have = a->count == 0 ? s.count : a->count;
    send(sink, p, proto::ChatMessage{kChatSystem, "", q->name + ": " + s.text + " (" + std::to_string(have) + "/" + std::to_string(s.count) + ")"});
  }
  if (!moved.empty()) refresh_feats(p);  // Phase 79: at once: what moved it on may be the beginning of the next
}

// Phase 78: what a player does, for the quests that ask for it.
void Zone::quest_on_act(PlayerEntity& p, std::string_view act, ZoneSink& sink, std::string_view what, int party) {
  if (p.quests.active().empty()) return;
  auto defs = active_quest_defs(p);
  if (party > 0)  // Phase 84
    std::erase_if(defs, [&](const QuestDef* q) {
      if (party >= q->group) return false;
      const ActiveQuest* a = p.quests.find(q->id);
      if (a && a->step >= 0 && a->step < static_cast<int>(q->steps.size()) && q->steps[static_cast<std::size_t>(a->step)].act == act)
        send(sink, p, proto::ChatMessage{kChatSystem, "", q->name + ": this does not count, it takes " + std::to_string(q->group) + " of a group."});
      return true;
    });
  quest_progress(p, p.quests.on_act(defs, act, what), sink);
}

void Zone::quest_settle_acts(PlayerEntity& p, ZoneSink& sink) {
  for (bool moved = !p.quests.active().empty(); moved;) {  // (it ends: every turn takes a quest a step on)
    moved = false;
    for (const QuestDef* q : active_quest_defs(p)) {
      const ActiveQuest* a = p.quests.find(q->id);
      if (!a || a->step >= static_cast<int>(q->steps.size())) continue;
      const QuestStepDef& s = q->steps[static_cast<std::size_t>(a->step)];
      if (s.type != QuestStepType::Act) continue;
      EquipSlot slot{};
      const bool so = (s.act == act::kVisit && !delve_ && def_.id == s.what) || (s.act == act::kHire && !p.companions.empty()) ||
                      (s.act == act::kLearn && p.knows_spell(s.what)) ||  // Phase 79
                      (s.act == act::kWear && equip_slot_from(s.what, slot) && worn(p, slot) != nullptr);
      if (!so) continue;
      quest_progress(p, p.quests.on_act({q}, s.act, s.what), sink);
      moved = true;
      break;
    }
  }
}

bool Zone::begin_first_steps(EntityId player, std::string_view quest, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  const QuestDef* q = p ? content_.find_quest(quest) : nullptr;
  if (!q || p->level > 1 || !p->quests.untouched() || p->quests.first_steps() != QuestBook::FirstSteps::None || !could_take(*p, *q)) return false;
  p->quests.set_first_steps(QuestBook::FirstSteps::Begun);
  if (!take_quest(*p, *q, sink).empty()) return false;
  for (const auto& [id, n] : npcs_)
    if (n.def->id == q->giver) quest_say(*p, n, q->offer, sink);
  return true;
}

void Zone::quest_on_craft(PlayerEntity& p, const RecipeDef& r, ZoneSink& sink) {
  count_deed(p, tally::kCraft);  // Phase 63
  if (p.quests.active().empty()) return;
  quest_progress(p, p.quests.on_craft(active_quest_defs(p), r.id), sink);
}

void Zone::quest_on_kill(PlayerEntity& p, const MobDef& m, int party, ZoneSink& sink) {
  if (p.quests.active().empty()) return;
  auto defs = active_quest_defs(p);
  // Phase 61: a contract for a group moves only with enough of one at the kill; say so when this one would have counted.
  std::erase_if(defs, [&](const QuestDef* q) {
    if (q->group <= 1 || party >= q->group) return false;  // (one of their own counts however far off the kill is)
    const ActiveQuest* a = p.quests.find(q->id);
    if (a && a->step >= 0 && a->step < static_cast<int>(q->steps.size())) {
      const QuestStepDef& s = q->steps[static_cast<std::size_t>(a->step)];
      const auto& wanted = s.type == QuestStepType::Kill ? s.mobs : s.drops_from;
      if (std::find(wanted.begin(), wanted.end(), m.id) != wanted.end())
        send(sink, p, proto::ChatMessage{kChatSystem, "", q->name + ": this does not count, it takes " + std::to_string(q->group) + " of a group."});
    }
    return true;
  });
  quest_progress(p, p.quests.on_kill(defs, m.id), sink);
  // Quest items fall only for those who need them.
  for (const QuestDef* q : defs) {
    const ActiveQuest* a = p.quests.find(q->id);
    if (!a || a->step >= static_cast<int>(q->steps.size())) continue;
    const QuestStepDef& s = q->steps[static_cast<std::size_t>(a->step)];
    if (s.type != QuestStepType::Collect || std::find(s.drops_from.begin(), s.drops_from.end(), m.id) == s.drops_from.end()) continue;
    // Phase 19 (audit M11): counted everywhere (a stash in the bank is still had), and never a second lore copy.
    if (count_item(p.inv, s.item) >= s.count || !rng_.chance(s.chance)) continue;
    if (const ItemDef* qd = content_.find_item(s.item); qd && lore_conflict(p.inv, *qd)) continue;
    ItemStackState st{s.item, 1, 0};
    if (!give_item(p, st)) {
      send(sink, p, proto::ChatMessage{kChatSystem, "", "You see " + item_name(s.item) + " but have no room to carry it."});
      continue;
    }
    mark_inventory(p);
    p.save_dirty = true;
    p.journal_dirty = true;
    send(sink, p, proto::ChatMessage{kChatSystem, "", q->name + ": you find " + item_name(s.item) + " (" + std::to_string(carried(p, s.item)) + "/" +
                                                      std::to_string(s.count) + ")."});
  }
}

void Zone::send_journal(PlayerEntity& p, ZoneSink& sink) {
  p.journal_dirty = false;
  p.goods_lost = count_goods_lost(p);
  refresh_feats(p);  // Phase 79
  proto::QuestJournal j;
  j.completed = static_cast<std::uint16_t>(std::min<std::size_t>(p.quests.done().size(), 65535));
  for (const auto& a : p.quests.active()) {
    const QuestDef* q = content_.find_quest(a.id);
    if (!q || j.quests.size() >= 20) continue;
    proto::QuestEntry e;
    e.id = cut(q->id, 48);
    e.name = cut(q->name, 64);
    e.level = static_cast<std::uint8_t>(std::clamp(q->level, 1, 255));
    e.zone = cut(q->zone, 32);
    e.steps = static_cast<std::uint8_t>(q->steps.size());
    e.step = static_cast<std::uint8_t>(std::clamp(a.step, 0, 255));
    e.ready = a.step >= static_cast<int>(q->steps.size());
    e.epic = q->epic;
    e.group = static_cast<std::uint8_t>(std::clamp(q->group, 1, 255));
    e.first_steps = q->first_steps;
    const NpcDef* ti = quest_person(*q, true);
    e.turn_in = ti ? cut(ti->name, 64) : "";
    if (e.ready) {
      // Phase 46: one on a townsperson's rounds is not about at every hour.
      const SpawnHours hours = ti ? content_.npc_hours(*ti) : SpawnHours::Any;
      e.text = cut("Return to " + e.turn_in + "." + (hours == SpawnHours::Day ? " (Out and about by day.)" : hours == SpawnHours::Night ? " (Out and about by night.)" : ""), 128);
      if (std::any_of(q->steps.begin(), q->steps.end(), [](const QuestStepDef& s) { return !s.how.empty(); }))  // Phase 78
        e.how = "Go to them, talk ({interact}), and choose the quest to finish it. What you have earned is handed over then.";
    } else {
      const QuestStepDef& s = q->steps[static_cast<std::size_t>(a.step)];
      e.text = cut(s.text, 128);
      e.how = cut(s.how, 256);  // Phase 78
      e.need = static_cast<std::uint16_t>(s.count);
      if (s.type == QuestStepType::Kill || s.type == QuestStepType::Craft || s.type == QuestStepType::Act) e.have = static_cast<std::uint16_t>(std::min(a.count, s.count));
      else if (s.type == QuestStepType::Collect) e.have = static_cast<std::uint16_t>(std::min(carried(p, s.item), s.count));
      if (s.type == QuestStepType::Talk) {
        const NpcDef* who = content_.find_npc(s.npc);
        e.turn_in = who ? cut(who->name, 64) : e.turn_in;
        e.need = 0;
        if (quest_goods_lost(p, *q) && p.bodies.empty())
          if (const NpcDef* giver = quest_person(*q, false)) e.text = cut("Ask " + giver->name + " for another " + item_name(s.item) + ": yours is gone.", 128);
      }
      if (s.type == QuestStepType::Act && s.count == 1) e.need = 0;  // (nothing to count)
    }
    j.quests.push_back(std::move(e));
  }
  send(sink, p, j);
}

}  // namespace ef::game
