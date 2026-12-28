// Phase 75: barbers. They tell what they ask, and make a customer look as they wish: another face, hair, beard, marking or
// colouring of their own people (looks.hpp). Characters from before there was a choice have one visit free.
#include <algorithm>

#include "game/zone.hpp"

namespace ef::game {

void Zone::send_barber(PlayerEntity& p, const NpcEntity& n, ZoneSink& sink) {
  proto::BarberWindow w;
  w.npc_id = n.id;
  w.name = n.def->name;
  w.text = n.def->greeting;
  w.free = static_cast<std::uint8_t>(std::clamp(p.free_restyles, 0, 255));
  w.cost = restyle_cost(content_.looks, p.level);
  w.look = p.look;
  send(sink, p, w);
}

void Zone::barber_open(EntityId player, EntityId npc, ZoneSink& sink) {
  PlayerEntity* p = find(player);
  if (!p) return;
  if (p->dead) return send(sink, *p, proto::ChatMessage{kChatSystem, "", "You are dead."});
  const NpcEntity* n = npc_in_reach(*p, npc, "barber");
  if (!n) return send(sink, *p, proto::ChatMessage{kChatSystem, "", "There is no barber within reach."});
  if (npc_refuses(*p, *n, sink)) return;
  advance_at_npc(*p, *n, sink);
  send_barber(*p, *n, sink);
}

void Zone::barber_restyle(EntityId player, EntityId npc, std::uint32_t look, std::uint64_t cost, ZoneSink& sink) {
  PlayerEntity* pp = find(player);
  if (!pp) return;
  PlayerEntity& p = *pp;
  const auto say = [&](const std::string& text) { send(sink, p, proto::ChatMessage{kChatSystem, "", text}); };
  if (p.dead) return say("You are dead.");
  if (p.transferring) return;
  if (p.trade != 0) return say("You cannot sit still for that while trading.");
  const NpcEntity* n = npc_in_reach(p, npc, "barber");
  if (!n) return say("You are too far away.");
  if (npc_refuses(p, *n, sink)) return;
  if (illusion_of(p)) return say("That is not your own face. Come back when the illusion has gone.");
  if (!look_allowed(content_.looks, p.race, p.gender, look)) return say("That is beyond any barber.");
  if (look == p.look) return say("You look like that already.");
  const std::uint64_t asks = p.free_restyles > 0 ? 0 : restyle_cost(content_.looks, p.level);
  if (asks != cost) {  // (they gained a level with the window open, or the free visit is used up)
    say("The price is " + (asks == 0 ? std::string("nothing, this once") : format_coin(asks)) + ". Choose again if you agree.");
    return send_barber(p, *n, sink);
  }
  if (p.coin < asks) return say("That costs " + format_coin(asks) + ", which you do not have.");
  const bool gift = p.free_restyles > 0;
  if (gift) --p.free_restyles;
  p.coin -= asks;
  p.look = look;
  p.save_dirty = p.inv_dirty = true;
  say(gift ? "There you are. The next time is not free." : asks == 0 ? "There you are." : "You pay " + format_coin(asks) + ". There you are.");
  proto::encode_packet_into(proto::EntityLook{p.id, p.look}, send_buf_);
  for (auto& [oid, o] : players_)
    if (oid == p.id || std::binary_search(o.known.begin(), o.known.end(), p.id)) sink.zone_send(o, proto::EntityLook::kChannel, send_buf_);
  send_barber(p, *n, sink);
}

}  // namespace ef::game
