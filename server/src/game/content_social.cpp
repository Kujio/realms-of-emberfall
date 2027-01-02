// Social content (Phase 7): content/social.json parsing and checks, plus the channel and permission
// vocabulary from social_types.hpp.
#include <algorithm>
#include <cctype>
#include <set>

#include "game/content.hpp"
#include "game/content_parser.hpp"

namespace ef::game {

namespace {

std::string lower(std::string_view s) {
  std::string out(s);
  for (char& ch : out) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  return out;
}

constexpr std::uint16_t kAllPerms = 1023;

// The channels players speak on, as social.json's chat.channels names them (each needs a rate).
constexpr const char* kRateChannels[] = {"say", "shout", "ooc", "tell", "group", "guild", "emote", "raid"};

// Phase 37: a bark set's id (like every content id: 1-32 of [a-z0-9_]).
bool bark_id_ok(const std::string& id) {
  return !id.empty() && id.size() <= 32 && std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}

// A bark line goes out as one say line (ChatMessage text): printable, not too long, and holding no placeholder but its
// list's own: "{player}" in hail and (Phase 40) warn lines, the only times there is someone to name, and (Phase 46)
// "{ware}" in hawk lines (Phase 51: and buy and sell lines); Phase 53: "{name}" in news lines, and "{ware}" too in
// sold_out ones. `names` is those words, '|' between ("" = none).
std::string bark_line_problem(const std::string& line, const std::string& names) {
  if (line.empty() || line.size() > 200) return "must be 1-200 characters";
  for (char ch : line)
    if (static_cast<unsigned char>(ch) < 0x20 || ch == 0x7F) return "must not hold control characters";
  // Every brace must belong to a placeholder as written (scanned in place, so "{pla{player}yer}" is refused).
  std::vector<std::string> holes;
  std::string shown;
  for (std::size_t from = 0; from < names.size();) {
    const std::size_t bar = names.find('|', from);
    const std::string word = names.substr(from, bar == std::string::npos ? std::string::npos : bar - from);
    holes.push_back("{" + word + "}");
    shown += (shown.empty() ? "" : " or ") + holes.back();
    if (bar == std::string::npos) break;
    from = bar + 1;
  }
  for (std::size_t i = 0; i < line.size(); ++i) {
    if (line[i] != '{' && line[i] != '}') continue;
    const auto hole = std::find_if(holes.begin(), holes.end(), [&](const std::string& h) { return line.compare(i, h.size(), h) == 0; });
    if (hole != holes.end()) {
      i += hole->size() - 1;
      continue;
    }
    return holes.empty() ? "may hold no placeholder (only hail and warn lines name the player, hawk, buy and sell lines a ware, and news lines who it was about)"
                         : "may hold no placeholder but " + shown;
  }
  return {};
}

}  // namespace

int SocialRules::find_barks(std::string_view id) const {
  for (std::size_t i = 0; i < barks.size(); ++i)
    if (barks[i].id == id) return static_cast<int>(i);
  return -1;
}

SocialRules::SocialRules() {
  rates.fill({1.0, 5.0});
  rates[chat_id(ChatChannel::Shout)] = {0.2, 2.0};
  rates[chat_id(ChatChannel::Ooc)] = {0.2, 2.0};
  rates[chat_id(ChatChannel::Emote)] = {0.5, 3.0};
  guild_ranks = {{"leader", "Leader", kAllPerms},
                 {"officer", "Officer", static_cast<std::uint16_t>(kAllPerms & ~static_cast<std::uint16_t>(GuildPerm::Disband))},
                 {"member", "Member", static_cast<std::uint16_t>(static_cast<std::uint16_t>(GuildPerm::Invite) | static_cast<std::uint16_t>(GuildPerm::Speak) |
                                                                static_cast<std::uint16_t>(GuildPerm::BankDeposit))},
                 {"recruit", "Recruit", static_cast<std::uint16_t>(GuildPerm::Speak)}};
}

std::optional<ChatChannel> sendable_channel(std::uint8_t id) {
  switch (static_cast<ChatChannel>(id)) {
    case ChatChannel::Say:
    case ChatChannel::Shout:
    case ChatChannel::Ooc:
    case ChatChannel::Tell:
    case ChatChannel::Group:
    case ChatChannel::Guild:
    case ChatChannel::Emote:
    case ChatChannel::Raid:
      return id < kChatChannelCount ? std::optional<ChatChannel>(static_cast<ChatChannel>(id)) : std::nullopt;
    default:
      return std::nullopt;
  }
}

bool mutable_channel(ChatChannel c) {
  return c == ChatChannel::Shout || c == ChatChannel::Ooc || c == ChatChannel::Emote || c == ChatChannel::Say || c == ChatChannel::Guild;
}

std::optional<ChatChannel> channel_by_name(std::string_view name) {
  const std::string n = lower(name);
  if (n == "say" || n == "s") return ChatChannel::Say;
  if (n == "shout" || n == "sh") return ChatChannel::Shout;
  if (n == "ooc") return ChatChannel::Ooc;
  if (n == "tell" || n == "t") return ChatChannel::Tell;
  if (n == "group" || n == "g" || n == "gsay") return ChatChannel::Group;
  if (n == "guild" || n == "gu" || n == "guildsay") return ChatChannel::Guild;
  if (n == "emote" || n == "em" || n == "me") return ChatChannel::Emote;
  if (n == "gm") return ChatChannel::Gm;
  if (n == "raid" || n == "rs" || n == "rsay") return ChatChannel::Raid;
  return std::nullopt;
}

const char* channel_name(ChatChannel c) {
  switch (c) {
    case ChatChannel::Say: return "say";
    case ChatChannel::System: return "system";
    case ChatChannel::Combat: return "combat";
    case ChatChannel::Shout: return "shout";
    case ChatChannel::Ooc: return "ooc";
    case ChatChannel::Tell:
    case ChatChannel::TellEcho: return "tell";
    case ChatChannel::Group: return "group";
    case ChatChannel::Guild: return "guild";
    case ChatChannel::Emote: return "emote";
    case ChatChannel::Gm: return "gm";
    case ChatChannel::Raid: return "raid";
  }
  return "?";
}

std::optional<GuildPerm> guild_perm_by_name(std::string_view name) {
  if (name == "invite") return GuildPerm::Invite;
  if (name == "remove") return GuildPerm::Remove;
  if (name == "promote") return GuildPerm::Promote;
  if (name == "demote") return GuildPerm::Demote;
  if (name == "motd") return GuildPerm::Motd;
  if (name == "speak") return GuildPerm::Speak;
  if (name == "disband") return GuildPerm::Disband;
  if (name == "bank_deposit") return GuildPerm::BankDeposit;
  if (name == "bank_withdraw") return GuildPerm::BankWithdraw;
  if (name == "hall") return GuildPerm::Hall;
  return std::nullopt;
}

namespace content_detail {

void parse_social(Parser& p, const ContentDocs& docs, Content& c) {
  SocialRules& s = c.social;
  const json& doc = docs.social;
  if (doc.is_null()) return;  // partial test content: the defaults
  if (!doc.is_object()) {
    p.error("social.json: must be a JSON object");
    return;
  }
  auto object = [&](const json& parent, const char* key, const std::string& where) -> const json* {
    if (!parent.contains(key) || !parent.at(key).is_object()) {
      p.error(where + ": missing object '" + key + "'");
      return nullptr;
    }
    return &parent.at(key);
  };
  if (const json* g = object(doc, "group", "social.json")) {
    const std::string w = "social.group";
    s.group_max = p.integer(*g, "max_members", w, s.group_max);
    s.group_invite_seconds = p.num(*g, "invite_seconds", w, s.group_invite_seconds);
    s.group_status_seconds = p.num(*g, "status_seconds", w, s.group_status_seconds);
    s.group_xp_range = p.num(*g, "xp_range", w, s.group_xp_range);
    s.group_level_window = p.integer(*g, "level_window", w, s.group_level_window);
    s.group_level_fraction = p.num(*g, "level_fraction", w, s.group_level_fraction);
    s.group_offline_grace_seconds = p.num(*g, "offline_grace_seconds", w, s.group_offline_grace_seconds);
  }
  if (const json* r = object(doc, "raid", "social.json")) {
    const std::string w = "social.raid";
    s.raid_max_groups = p.integer(*r, "max_groups", w, s.raid_max_groups);
    s.raid_invite_seconds = p.num(*r, "invite_seconds", w, s.raid_invite_seconds);
    s.raid_lockout_hours = p.num(*r, "lockout_hours", w, s.raid_lockout_hours);
    s.raid_health_per_extra = p.num(*r, "health_per_extra", w, s.raid_health_per_extra);
    s.raid_damage_per_extra = p.num(*r, "damage_per_extra", w, s.raid_damage_per_extra);
    s.raid_damage_most = p.num(*r, "damage_most", w, s.raid_damage_most);
    s.raid_evict_seconds = p.num(*r, "evict_seconds", w, s.raid_evict_seconds);
  }
  if (const json* ch = object(doc, "chat", "social.json")) {
    const std::string w = "social.chat";
    if (const json* rates = object(*ch, "channels", w)) {
      for (const char* name : kRateChannels) {
        const auto id = channel_by_name(name);
        const std::string wc = w + ".channels." + name;
        if (!rates->contains(name) || !rates->at(name).is_object()) {
          p.error(wc + ": missing (every channel players speak on needs a rate)");
          continue;
        }
        if (!id) continue;  // every name in the list above is a channel
        ChannelRate& r = s.rates[chat_id(*id)];
        r.rate = p.dbl(rates->at(name), "rate", wc, r.rate);
        r.burst = p.dbl(rates->at(name), "burst", wc, r.burst);
        if (!rates->at(name).contains("rate") || !rates->at(name).contains("burst")) p.error(wc + ": needs 'rate' and 'burst'");
      }
      for (const auto& [k, v] : rates->items()) {
        const auto known = channel_by_name(k);
        if (!known || !sendable_channel(chat_id(*known))) p.error(w + ".channels: unknown channel '" + k + "'");
      }
    }
    s.repeat_window_seconds = p.num(*ch, "repeat_window_seconds", w, s.repeat_window_seconds);
    s.repeat_limit = p.integer(*ch, "repeat_limit", w, s.repeat_limit);
    s.emote_radius = p.num(*ch, "emote_radius", w, s.emote_radius);
  }
  if (const json* f = object(doc, "filter", "social.json")) {
    s.filter_mask = p.str(*f, "mask", "social.filter", true, s.filter_mask);
    s.filter_words.clear();
    for (const auto& word : p.str_list(*f, "words", "social.filter")) s.filter_words.push_back(lower(word));
  }
  if (const json* g = object(doc, "guild", "social.json")) {
    const std::string w = "social.guild";
    s.guild_name_min = p.integer(*g, "name_min", w, s.guild_name_min);
    s.guild_name_max = p.integer(*g, "name_max", w, s.guild_name_max);
    s.guild_max_members = p.integer(*g, "max_members", w, s.guild_max_members);
    s.guild_invite_seconds = p.num(*g, "invite_seconds", w, s.guild_invite_seconds);
    s.motd_max = p.integer(*g, "motd_max", w, s.motd_max);
    s.guild_bank_slots = p.integer(*g, "bank_slots", w, s.guild_bank_slots);
    s.guild_bank_log = p.integer(*g, "bank_log", w, s.guild_bank_log);
    if (g->contains("bank_more")) {  // Phase 71, optional
      const json& more = g->at("bank_more");
      if (!more.is_array()) p.error(w + ": 'bank_more' must be an array");
      else
        for (std::size_t i = 0; i < more.size(); ++i) {
          const std::string wm = w + ".bank_more[" + std::to_string(i) + "]";
          if (!more[i].is_object()) {
            p.error(wm + ": must be an object");
            continue;
          }
          s.guild_bank_more.push_back({p.integer(more[i], "slots", wm, 0), static_cast<std::uint64_t>(std::max(0, p.integer(more[i], "cost", wm, 0)))});
        }
    }
    if (!g->contains("ranks") || !g->at("ranks").is_array()) {
      p.error(w + ": 'ranks' must be an array");
    } else {
      s.guild_ranks.clear();
      const auto& ranks = g->at("ranks");
      for (std::size_t i = 0; i < ranks.size(); ++i) {
        const std::string wr = w + ".ranks[" + std::to_string(i) + "]";
        GuildRankDef r;
        r.id = p.str(ranks[i], "id", wr);
        r.name = p.str(ranks[i], "name", wr);
        for (const auto& perm : p.str_list(ranks[i], "permissions", wr)) {
          if (const auto bit = guild_perm_by_name(perm)) r.perms |= static_cast<std::uint16_t>(*bit);
          else p.error(wr + ": unknown permission '" + perm + "'");
        }
        s.guild_ranks.push_back(std::move(r));
      }
    }
  }
  if (const json* f = object(doc, "friends", "social.json")) {
    s.max_friends = p.integer(*f, "max_friends", "social.friends", s.max_friends);
    s.max_ignored = p.integer(*f, "max_ignored", "social.friends", s.max_ignored);
  }
  if (const json* who = object(doc, "who", "social.json")) s.who_max_results = p.integer(*who, "max_results", "social.who", s.who_max_results);
  // [min, max] (seconds or metres, `unit`), both finite numbers within the parser's bounds.
  auto span = [&](const json& j, const char* key, const std::string& wj, float& lo, float& hi, const char* unit = "seconds") {
    if (!j.contains(key) || !j.at(key).is_array() || j.at(key).size() != 2 || !j.at(key)[0].is_number() || !j.at(key)[1].is_number()) {
      p.error(wj + ": '" + key + "' must be [min, max] " + unit);
      return;
    }
    const json pair = {{"min", j.at(key)[0]}, {"max", j.at(key)[1]}};
    lo = p.num(pair, "min", wj + "." + key, lo);
    hi = p.num(pair, "max", wj + "." + key, hi);
  };
  // Phase 64: the group board. Optional here, like the towns' section below.
  if (doc.contains("board")) {
    const std::string w = "social.board";
    const json& b = doc.at("board");
    if (!b.is_object()) {
      p.error(w + ": must be an object");
      return;
    }
    BoardRules& R = s.board;
    R.given = true;
    R.notice_seconds = p.num(b, "notice_seconds", w, R.notice_seconds);
    R.ask_seconds = p.num(b, "ask_seconds", w, R.ask_seconds);
    R.text_max = p.integer(b, "text_max", w, R.text_max);
    R.tell_seconds = p.num(b, "tell_seconds", w, R.tell_seconds);
    span(b, "cry_seconds", w, R.cry_min, R.cry_max);
    R.cries = p.str_list(b, "cries", w);
    if (const json* roles = object(b, "roles", w)) {
      for (std::size_t i = 0; i < kBoardRoles; ++i) R.roles[i] = p.str_list(*roles, kBoardRoleNames[i], w + ".roles");
      for (const auto& [k, v] : roles->items())
        if (k != "_comment" && std::none_of(kBoardRoleNames.begin(), kBoardRoleNames.end(), [&k2 = k](const char* n) { return k2 == n; }))
          p.error(w + ".roles: unknown role '" + k + "'");
    }
  }
  // Phase 37: the towns' barks and alarms. Optional here (partial test content keeps the defaults);
  // tools/validate_content.py requires it in the shipped file.
  if (doc.contains("town")) {
    const std::string w = "social.town";
    const json& t = doc.at("town");
    if (!t.is_object()) {
      p.error(w + ": must be an object");
      return;
    }
    s.bark_radius = p.num(t, "bark_radius", w, s.bark_radius);
    s.bark_gap_seconds = p.num(t, "bark_gap_seconds", w, s.bark_gap_seconds);
    s.alarm_gap_seconds = p.num(t, "alarm_gap_seconds", w, s.alarm_gap_seconds);
    s.fear_radius = p.num(t, "fear_radius", w, s.fear_radius);
    s.call_radius = p.num(t, "call_radius", w, s.call_radius);
    s.hail_seconds = p.num(t, "hail_seconds", w, s.hail_seconds);
    s.deal_seconds = p.num(t, "deal_seconds", w, s.deal_seconds);
    s.warn_seconds = p.num(t, "warn_seconds", w, s.warn_seconds);
    s.warn_forget_seconds = p.num(t, "warn_forget_seconds", w, s.warn_forget_seconds);
    span(t, "hide_seconds", w, s.hide_min_seconds, s.hide_max_seconds);
    if (t.contains("news_seconds")) s.news_seconds = p.num(t, "news_seconds", w, s.news_seconds);  // Phase 53
    if (t.contains("load_seconds")) span(t, "load_seconds", w, s.load_min_seconds, s.load_max_seconds);  // Phase 48
    if (!t.contains("barks") || !t.at("barks").is_array()) {
      p.error(w + ": 'barks' must be an array");
      return;
    }
    s.barks.clear();
    const json& list = t.at("barks");
    for (std::size_t i = 0; i < list.size(); ++i) {
      const std::string wb = w + ".barks[" + std::to_string(i) + "]";
      const json& b = list[i];
      if (!b.is_object()) {
        p.error(wb + ": must be an object");
        continue;
      }
      BarkSet set;
      set.id = p.str(b, "id", wb);
      span(b, "every", wb, set.every_min, set.every_max);
      // Each list is optional (a guard needs no alarm, a day crowd no night lines); present, it holds strings.
      auto lines = [&](const char* key, std::vector<std::string>& out) {
        if (b.contains(key)) out = p.str_list(b, key, wb);
      };
      lines("day", set.day);
      lines("homeward", set.homeward);
      lines("night", set.night);
      lines("hail", set.hail);
      lines("alarm", set.alarm);
      lines("warn", set.warn);
      lines("errand", set.errand);
      lines("stoke", set.stoke);
      lines("wake", set.wake);  // Phase 57
      lines("startle", set.startle);  // Phase 58
      lines("hawk", set.hawk);
      lines("buy", set.buy);    // Phase 51
      lines("sell", set.sell);
      lines("greet", set.greet);  // Phase 52
      lines("gossip", set.gossip);
      lines("answer", set.answer);
      lines("part", set.part);
      lines("set_down", set.set_down);
      // Phase 54: {"fill": [...], "brush": [...]}: what one at a task on its round says, by the task's `say`.
      if (b.contains("chores")) {
        const json& cj = b.at("chores");
        if (!cj.is_object()) p.error(wb + ".chores: must be an object");
        else
          for (const auto& [k, v] : cj.items())
            if (k != "_comment") set.chores.emplace_back(k, p.str_list(cj, k.c_str(), wb + ".chores"));
      }
      // Phase 53: {"fight": {"saw": [...], "heard": [...]}, "warned": {...}, "sold_out": {...}}, each kind optional.
      if (b.contains("news")) {
        const json& nj = b.at("news");
        if (!nj.is_object()) {
          p.error(wb + ".news: must be an object");
        } else {
          for (const auto& [k, v] : nj.items()) {
            const auto at = std::find_if(kNewsKindNames.begin(), kNewsKindNames.end(), [&](const char* n) { return k == n; });
            if (at == kNewsKindNames.end()) {
              if (k != "_comment") p.error(wb + ".news: unknown kind '" + k + "' (fight, warned or sold_out)");
              continue;
            }
            const std::string wk = wb + ".news." + k;
            if (!v.is_object()) {
              p.error(wk + ": must be an object");
              continue;
            }
            NewsLines& out = set.news[static_cast<std::size_t>(at - kNewsKindNames.begin())];
            if (v.contains("saw")) out.saw = p.str_list(v, "saw", wk);
            if (v.contains("heard")) out.heard = p.str_list(v, "heard", wk);
            for (const auto& [kk, vv] : v.items())
              if (kk != "saw" && kk != "heard" && kk != "_comment") p.error(wk + ": unknown key '" + kk + "'");
          }
        }
      }
      // Phase 43: what a camp's errand-goer may bring home: [{carry: item visual id, home: [lines]}].
      if (b.contains("finds")) {
        const json& fl = b.at("finds");
        if (!fl.is_array()) {
          p.error(wb + ".finds: must be an array");
        } else {
          for (std::size_t f = 0; f < fl.size(); ++f) {
            const std::string wf = wb + ".finds[" + std::to_string(f) + "]";
            const json& fj = fl[f];
            if (!fj.is_object()) {
              p.error(wf + ": must be an object");
              continue;
            }
            CampFind find;
            find.carry = p.str(fj, "carry", wf);
            find.home = p.str_list(fj, "home", wf);
            if (fj.contains("left")) find.left = p.str(fj, "left", wf);  // Phase 44: optional
            if (fj.contains("use")) {  // Phase 48: optional
              const std::string use = p.str(fj, "use", wf);
              if (use == "feed") find.use = CampUse::Feed;
              else if (use == "work") find.use = CampUse::Work;
              else if (use == "sit") find.use = CampUse::Sit;
              else p.error(wf + ": use must be feed, work or sit");
            }
            if (fj.contains("say")) find.say = p.str_list(fj, "say", wf);
            if (fj.contains("meal")) {  // Phase 55: optional
              const json& mj = fj.at("meal");
              const std::string wm = wf + ".meal";
              if (!mj.is_object()) {
                p.error(wm + ": must be an object");
              } else {
                find.meal.cook = p.str(mj, "cook", wm);
                find.meal.portion = p.str(mj, "portion", wm);
                find.meal.serve = p.str_list(mj, "serve", wm);
                find.meal.say = p.str_list(mj, "say", wm);
                if (find.meal.cook.empty()) p.error(wm + ": cook must not be empty");
                if (mj.contains("breakfast")) {  // Phase 57: optional
                  const json& bj = mj.at("breakfast");
                  const std::string wk = wm + ".breakfast";
                  if (!bj.is_object()) {
                    p.error(wk + ": must be an object");
                  } else {
                    auto& br = find.meal.breakfast;
                    br.kept = p.str(bj, "kept", wk);
                    br.serve = p.str_list(bj, "serve", wk);
                    br.say = p.str_list(bj, "say", wk);
                    if (br.kept.empty()) p.error(wk + ": kept must not be empty");
                    for (const auto& [k, v] : bj.items())
                      if (k != "kept" && k != "serve" && k != "say" && k != "_comment") p.error(wk + ": unknown key '" + k + "'");
                  }
                }
                for (const auto& [k, v] : mj.items())
                  if (k != "cook" && k != "portion" && k != "serve" && k != "say" && k != "breakfast" && k != "_comment")
                    p.error(wm + ": unknown key '" + k + "'");
              }
            }
            for (const auto& [k, v] : fj.items())
              if (k != "carry" && k != "home" && k != "left" && k != "use" && k != "say" && k != "meal" && k != "_comment")
                p.error(wf + ": unknown key '" + k + "'");
            set.finds.push_back(std::move(find));
          }
        }
      }
      for (const auto& [k, v] : b.items())
        if (k != "id" && k != "every" && k != "day" && k != "homeward" && k != "night" && k != "hail" && k != "alarm" && k != "warn" && k != "errand" && k != "stoke" && k != "wake" && k != "startle" &&
            k != "hawk" && k != "buy" && k != "sell" && k != "greet" && k != "gossip" && k != "answer" && k != "part" && k != "set_down" && k != "finds" &&
            k != "news" && k != "chores" && k != "_comment")
          p.error(wb + ": unknown key '" + k + "'");
      s.barks.push_back(std::move(set));
    }
  }
  // Phase 39: wild camps. Optional here like town (tools/validate_content.py requires it in the shipped file).
  if (doc.contains("camp")) {
    const std::string w = "social.camp";
    const json& cj = doc.at("camp");
    if (!cj.is_object()) return p.error(w + ": must be an object");
    s.camp_seat_radius = p.num(cj, "seat_radius", w, s.camp_seat_radius);
    s.camp_doze_aggro_mult = p.num(cj, "doze_aggro_mult", w, s.camp_doze_aggro_mult);
    s.camp_rouse_seconds = p.num(cj, "rouse_seconds", w, s.camp_rouse_seconds);
    // Phase 41: day errands.
    span(cj, "errand_gap_seconds", w, s.camp_errand_gap_min, s.camp_errand_gap_max);
    span(cj, "errand_distance", w, s.camp_errand_min_distance, s.camp_errand_max_distance, "metres");
    span(cj, "errand_linger_seconds", w, s.camp_errand_linger_min, s.camp_errand_linger_max);
    // Phase 44: what is left by the fire.
    span(cj, "stock_seconds", w, s.camp_stock_min, s.camp_stock_max);
    s.camp_stock_piles = p.integer(cj, "stock_piles", w, s.camp_stock_piles);
    s.camp_stock_pile_max = p.integer(cj, "stock_pile_max", w, s.camp_stock_pile_max);
    s.camp_stock_radius = p.num(cj, "stock_radius", w, s.camp_stock_radius);
    // Phase 48: what is done with it.
    span(cj, "use_gap_seconds", w, s.camp_use_gap_min, s.camp_use_gap_max);
    span(cj, "use_seconds", w, s.camp_use_min, s.camp_use_max);
    s.camp_fire_high = p.num(cj, "fire_high_seconds", w, s.camp_fire_high);
    // Phase 55: supper (optional here; tools/validate_content.py requires it in the shipped file).
    if (cj.contains("cook_seconds")) span(cj, "cook_seconds", w, s.camp_cook_min, s.camp_cook_max);
    if (cj.contains("supper_seconds")) span(cj, "supper_seconds", w, s.camp_supper_min, s.camp_supper_max);
    if (cj.contains("breakfast_seconds")) span(cj, "breakfast_seconds", w, s.camp_breakfast_min, s.camp_breakfast_max);  // Phase 57
    // Phase 58: the watch nodding off (optional here, as supper is).
    if (cj.contains("nod_from")) s.camp_nod_from = p.num(cj, "nod_from", w, s.camp_nod_from);
    if (cj.contains("nod_seconds")) span(cj, "nod_seconds", w, s.camp_nod_min, s.camp_nod_max);
    if (cj.contains("nod_gap_seconds")) span(cj, "nod_gap_seconds", w, s.camp_nod_gap_min, s.camp_nod_gap_max);
    for (const auto& [k, v] : cj.items())
      if (k != "seat_radius" && k != "doze_aggro_mult" && k != "rouse_seconds" && k != "errand_gap_seconds" && k != "errand_distance" &&
          k != "errand_linger_seconds" && k != "stock_seconds" && k != "stock_piles" && k != "stock_pile_max" && k != "stock_radius" &&
          k != "use_gap_seconds" && k != "use_seconds" && k != "fire_high_seconds" && k != "cook_seconds" && k != "supper_seconds" &&
          k != "breakfast_seconds" && k != "nod_from" && k != "nod_seconds" && k != "nod_gap_seconds" && k != "_comment")
        p.error(w + ": unknown key '" + k + "'");
  }
}

void validate_social(const Content& c, std::vector<std::string>& e) {
  const SocialRules& s = c.social;
  if (s.group_max < 2 || s.group_max > 6) e.emplace_back("social.group.max_members must be 2..6 (the wire carries six)");
  if (c.rules.economy.loot_party_max < s.group_max) e.emplace_back("rules.economy.loot_party_max must be at least social.group.max_members");
  if (s.group_invite_seconds < 5.0f || s.group_invite_seconds > 600.0f) e.emplace_back("social.group.invite_seconds must be 5..600");
  if (s.group_status_seconds < 0.05f || s.group_status_seconds > 10.0f) e.emplace_back("social.group.status_seconds must be 0.05..10");
  if (s.group_xp_range < 10.0f || s.group_xp_range > 1000.0f) e.emplace_back("social.group.xp_range must be 10..1000");
  if (s.group_offline_grace_seconds < 0.0f || s.group_offline_grace_seconds > 86400.0f)
    e.emplace_back("social.group.offline_grace_seconds must be 0..86400");
  if (s.group_level_window < 0 || s.group_level_window > 59) e.emplace_back("social.group.level_window must be 0..59");
  if (s.group_level_fraction < 0.0f || s.group_level_fraction > 1.0f) e.emplace_back("social.group.level_fraction must be 0..1");
  if (s.raid_max_groups < 2 || s.raid_max_groups > 12) e.emplace_back("social.raid.max_groups must be 2..12 (the wire carries twelve)");
  if (s.raid_invite_seconds < 5.0f || s.raid_invite_seconds > 600.0f) e.emplace_back("social.raid.invite_seconds must be 5..600");
  if (!(s.raid_health_per_extra >= 0.0f && s.raid_health_per_extra <= 1.0f)) e.emplace_back("social.raid.health_per_extra must be 0..1");
  if (!(s.raid_damage_per_extra >= 0.0f && s.raid_damage_per_extra <= 0.1f)) e.emplace_back("social.raid.damage_per_extra must be 0..0.1");
  if (!(s.raid_damage_most >= 0.0f && s.raid_damage_most <= 2.0f)) e.emplace_back("social.raid.damage_most must be 0..2");
  if (s.raid_lockout_hours < 0.0f || s.raid_lockout_hours > 336.0f) e.emplace_back("social.raid.lockout_hours must be 0..336 (two weeks)");
  if (s.raid_evict_seconds < 5.0f || s.raid_evict_seconds > 600.0f) e.emplace_back("social.raid.evict_seconds must be 5..600");
  for (const char* name : kRateChannels) {
    const auto channel = channel_by_name(name);
    if (!channel) {  // kRateChannels lists only real channels; checked so a typo there fails loudly
      e.push_back(std::string("social.chat.channels.") + name + ": not a chat channel");
      continue;
    }
    const ChannelRate& r = s.rates[chat_id(*channel)];
    if (r.rate <= 0.0 || r.rate > 100.0 || r.burst < 1.0 || r.burst > 100.0)
      e.push_back(std::string("social.chat.channels.") + name + ": rate must be in (0, 100] and burst in [1, 100]");
  }
  if (s.repeat_window_seconds < 0.0f || s.repeat_window_seconds > 3600.0f) e.emplace_back("social.chat.repeat_window_seconds must be 0..3600");
  if (s.repeat_limit < 1 || s.repeat_limit > 16) e.emplace_back("social.chat.repeat_limit must be 1..16");
  if (s.emote_radius < 1.0f || s.emote_radius > 500.0f) e.emplace_back("social.chat.emote_radius must be 1..500");
  if (s.filter_mask.size() != 1 || static_cast<unsigned char>(s.filter_mask[0]) < 0x21 || static_cast<unsigned char>(s.filter_mask[0]) > 0x7E)
    e.emplace_back("social.filter.mask must be one printable ASCII character");
  std::set<std::string> words;
  for (const auto& w : s.filter_words) {
    if (w.empty() || w.size() > 32 || !std::all_of(w.begin(), w.end(), [](char ch) { return ch >= 'a' && ch <= 'z'; }))
      e.push_back("social.filter.words: '" + w + "' must be 1-32 ASCII letters");
    if (!words.insert(w).second) e.push_back("social.filter.words: '" + w + "' is listed twice");
  }
  if (s.guild_name_min < 3 || s.guild_name_max > 32 || s.guild_name_min > s.guild_name_max)
    e.emplace_back("social.guild: name_min/name_max must satisfy 3 <= name_min <= name_max <= 32");
  if (s.guild_max_members < 2 || s.guild_max_members > 256) e.emplace_back("social.guild.max_members must be 2..256 (the roster carries 256)");
  if (s.guild_invite_seconds < 5.0f || s.guild_invite_seconds > 600.0f) e.emplace_back("social.guild.invite_seconds must be 5..600");
  if (s.motd_max < 1 || s.motd_max > 256) e.emplace_back("social.guild.motd_max must be 1..256");
  if (s.guild_bank_slots < 1 || s.guild_bank_slots > 64) e.emplace_back("social.guild.bank_slots must be 1..64 (the window carries 64)");
  int places = s.guild_bank_slots;
  for (const auto& m : s.guild_bank_more) {
    if (m.slots <= places || m.slots > 128) e.emplace_back("social.guild.bank_more: each must have more slots than the one before it, 128 at most");
    if (m.cost < 1) e.emplace_back("social.guild.bank_more: each must cost something");
    places = m.slots;
  }
  if (s.guild_bank_log < 1 || s.guild_bank_log > 100) e.emplace_back("social.guild.bank_log must be 1..100");
  if (s.guild_ranks.size() < 2 || s.guild_ranks.size() > 8) e.emplace_back("social.guild.ranks must list 2..8 ranks (leader first)");
  std::set<std::string> rank_ids;
  for (const auto& r : s.guild_ranks) {
    if (r.id.empty() || r.name.empty() || r.name.size() > 24) e.push_back("social.guild.ranks: rank '" + r.id + "' needs an id and a name of 1-24 characters");
    if (!rank_ids.insert(r.id).second) e.push_back("social.guild.ranks: '" + r.id + "' is listed twice");
  }
  if (!s.guild_ranks.empty()) {
    const auto& lead = s.guild_ranks.front();
    if (lead.perms != kAllPerms) e.emplace_back("social.guild.ranks[0] (the leader) must hold every permission");
    for (std::size_t i = 1; i < s.guild_ranks.size(); ++i)
      if (s.guild_ranks[i].has(GuildPerm::Disband)) e.push_back("social.guild.ranks: only the leader may disband ('" + s.guild_ranks[i].id + "')");
  }
  if (s.max_friends < 0 || s.max_friends > 64 || s.max_ignored < 0 || s.max_ignored > 64)
    e.emplace_back("social.friends: max_friends and max_ignored must be 0..64 (the list carries 64)");
  if (s.who_max_results < 1 || s.who_max_results > 64) e.emplace_back("social.who.max_results must be 1..64");
  // Phase 64: the group board.
  const BoardRules& B = s.board;
  if (!(B.notice_seconds >= 60.0f && B.notice_seconds <= 86400.0f)) e.emplace_back("social.board.notice_seconds must be 60..86400");
  if (!(B.ask_seconds >= 10.0f && B.ask_seconds <= 3600.0f)) e.emplace_back("social.board.ask_seconds must be 10..3600");
  if (B.text_max < 0 || B.text_max > 160) e.emplace_back("social.board.text_max must be 0..160 (the wire carries 160)");
  if (!(B.tell_seconds >= 0.0f && B.tell_seconds <= 86400.0f)) e.emplace_back("social.board.tell_seconds must be 0..86400");
  if (!(B.cry_min >= 5.0f && B.cry_max >= B.cry_min && B.cry_max <= 3600.0f)) e.emplace_back("social.board.cry_seconds must be [min, max] with 5 <= min <= max <= 3600");
  for (const auto& line : B.cries) {
    const auto once = [&](std::string_view hole) { return line.find(hole) != std::string::npos && line.find(hole) == line.rfind(hole); };
    if (line.size() > 120 || !once("{name}") || !once("{what}")) e.push_back("social.board.cries: '" + line + "' must name {name} and {what} once each, in at most 120 characters");
    else if (const std::string why = bark_line_problem(line, "name|what"); !why.empty()) e.push_back("social.board.cries: '" + line + "' " + why);
  }
  for (std::size_t i = 0; i < kBoardRoles; ++i)
    for (const auto& id : B.roles[i])
      if (!c.find_class(id)) e.push_back(std::string("social.board.roles.") + kBoardRoleNames[i] + ": unknown class '" + id + "'");
  // Every class has a part to take.
  if (B.given)
    for (const auto& cl : c.classes)
      if (std::none_of(B.roles.begin(), B.roles.end(), [&](const auto& ids) { return std::find(ids.begin(), ids.end(), cl.id) != ids.end(); }))
        e.push_back("social.board.roles: class '" + cl.id + "' has no part to take");
  for (const auto& n : c.npcs)
    if (n.role == "herald" && B.cries.empty()) e.push_back("npc '" + n.id + "': a herald, and social.board has no cries");
  // Phase 37: the towns' barks.
  if (s.bark_radius < 5.0f || s.bark_radius > 100.0f) e.emplace_back("social.town.bark_radius must be 5..100");
  if (s.bark_gap_seconds < 0.0f || s.bark_gap_seconds > 600.0f) e.emplace_back("social.town.bark_gap_seconds must be 0..600");
  if (s.alarm_gap_seconds < 0.0f || s.alarm_gap_seconds > 600.0f) e.emplace_back("social.town.alarm_gap_seconds must be 0..600");
  if (s.fear_radius < 1.0f || s.fear_radius > 100.0f) e.emplace_back("social.town.fear_radius must be 1..100");
  if (s.call_radius < 1.0f || s.call_radius > 200.0f) e.emplace_back("social.town.call_radius must be 1..200");
  if (s.hail_seconds < 0.5f || s.hail_seconds > 60.0f) e.emplace_back("social.town.hail_seconds must be 0.5..60");
  if (s.deal_seconds < 1.0f || s.deal_seconds > 300.0f) e.emplace_back("social.town.deal_seconds must be 1..300");
  if (s.hide_min_seconds < 1.0f || s.hide_max_seconds < s.hide_min_seconds || s.hide_max_seconds > 3600.0f)
    e.emplace_back("social.town.hide_seconds must be [min, max] with 1 <= min <= max <= 3600");
  if (s.load_min_seconds < 10.0f || s.load_max_seconds < s.load_min_seconds || s.load_max_seconds > 86400.0f)
    e.emplace_back("social.town.load_seconds must be [min, max] with 10 <= min <= max <= 86400");
  if (s.warn_seconds < 2.0f || s.warn_seconds > 60.0f) e.emplace_back("social.town.warn_seconds must be 2..60");
  if (s.warn_forget_seconds < 0.0f || s.warn_forget_seconds > 3600.0f) e.emplace_back("social.town.warn_forget_seconds must be 0..3600");
  if (s.news_seconds < 60.0f || s.news_seconds > 86400.0f) e.emplace_back("social.town.news_seconds must be 60..86400");
  if (s.barks.size() > 64) e.emplace_back("social.town.barks: at most 64 sets");
  // Phase 39: wild camps.
  if (s.camp_seat_radius < 1.5f || s.camp_seat_radius > 8.0f) e.emplace_back("social.camp.seat_radius must be 1.5..8");
  if (s.camp_doze_aggro_mult < 0.0f || s.camp_doze_aggro_mult > 1.0f) e.emplace_back("social.camp.doze_aggro_mult must be 0..1");
  if (s.camp_rouse_seconds < 0.0f || s.camp_rouse_seconds > 600.0f) e.emplace_back("social.camp.rouse_seconds must be 0..600");
  if (s.camp_errand_gap_min < 10.0f || s.camp_errand_gap_max < s.camp_errand_gap_min || s.camp_errand_gap_max > 3600.0f)
    e.emplace_back("social.camp.errand_gap_seconds must be [min, max] with 10 <= min <= max <= 3600");
  if (s.camp_errand_min_distance < 8.0f || s.camp_errand_max_distance < s.camp_errand_min_distance || s.camp_errand_max_distance > 60.0f)
    e.emplace_back("social.camp.errand_distance must be [min, max] with 8 <= min <= max <= 60");
  if (s.camp_errand_linger_min < 0.0f || s.camp_errand_linger_max < s.camp_errand_linger_min || s.camp_errand_linger_max > 300.0f)
    e.emplace_back("social.camp.errand_linger_seconds must be [min, max] with 0 <= min <= max <= 300");
  // Phase 44: the piles by the fire (CampStock carries at most 8 piles). Their ring is past the bedrolls (which
  // reach a metre past the seats); tools/gen_world.py stands the tents out past it.
  if (s.camp_stock_min < 10.0f || s.camp_stock_max < s.camp_stock_min || s.camp_stock_max > 86400.0f)
    e.emplace_back("social.camp.stock_seconds must be [min, max] with 10 <= min <= max <= 86400");
  // (Phase 55: and a place more for what cooks over the fire.)
  if (s.camp_stock_piles < 0 || s.camp_stock_piles > 7) e.emplace_back("social.camp.stock_piles must be 0..7");
  if (s.camp_stock_pile_max < 1 || s.camp_stock_pile_max > 5) e.emplace_back("social.camp.stock_pile_max must be 1..5");
  if (s.camp_stock_radius < s.camp_seat_radius + 1.5f || s.camp_stock_radius > 20.0f)
    e.emplace_back("social.camp.stock_radius must be at least seat_radius + 1.5 (past the bedrolls) and at most 20");
  // Phase 48: the piles put to use.
  if (s.camp_use_gap_min < 5.0f || s.camp_use_gap_max < s.camp_use_gap_min || s.camp_use_gap_max > 3600.0f)
    e.emplace_back("social.camp.use_gap_seconds must be [min, max] with 5 <= min <= max <= 3600");
  if (s.camp_use_min < 1.0f || s.camp_use_max < s.camp_use_min || s.camp_use_max > 600.0f)
    e.emplace_back("social.camp.use_seconds must be [min, max] with 1 <= min <= max <= 600");
  if (s.camp_fire_high < 1.0f || s.camp_fire_high > 3600.0f) e.emplace_back("social.camp.fire_high_seconds must be 1..3600");
  // Phase 55: supper.
  if (s.camp_cook_min < 1.0f || s.camp_cook_max < s.camp_cook_min || s.camp_cook_max > 300.0f)
    e.emplace_back("social.camp.cook_seconds must be [min, max] with 1 <= min <= max <= 300");
  if (s.camp_supper_min < 1.0f || s.camp_supper_max < s.camp_supper_min || s.camp_supper_max > 600.0f)
    e.emplace_back("social.camp.supper_seconds must be [min, max] with 1 <= min <= max <= 600");
  if (s.camp_breakfast_min < 1.0f || s.camp_breakfast_max < s.camp_breakfast_min || s.camp_breakfast_max > 600.0f)  // Phase 57
    e.emplace_back("social.camp.breakfast_seconds must be [min, max] with 1 <= min <= max <= 600");
  if (!(s.camp_nod_from >= 0.0f && s.camp_nod_from <= 1.0f)) e.emplace_back("social.camp.nod_from must be 0..1");  // Phase 58
  if (!(s.camp_nod_min >= 1.0f && s.camp_nod_max >= s.camp_nod_min && s.camp_nod_max <= 120.0f))
    e.emplace_back("social.camp.nod_seconds must be [min, max] with 1 <= min <= max <= 120");
  if (!(s.camp_nod_gap_min >= 5.0f && s.camp_nod_gap_max >= s.camp_nod_gap_min && s.camp_nod_gap_max <= 3600.0f))
    e.emplace_back("social.camp.nod_gap_seconds must be [min, max] with 5 <= min <= max <= 3600");
  std::set<std::string> bark_ids;
  for (const auto& b : s.barks) {
    const std::string w = "social.town.barks '" + b.id + "': ";
    if (!bark_id_ok(b.id)) e.push_back(w + "id must be 1-32 chars of [a-z0-9_]");
    if (!bark_ids.insert(b.id).second) e.push_back(w + "is listed twice");
    if (b.every_min < 10.0f || b.every_max < b.every_min || b.every_max > 3600.0f)
      e.push_back(w + "every must be [min, max] seconds with 10 <= min <= max <= 3600");
    if (b.day.empty() && b.homeward.empty() && b.night.empty() && b.hail.empty() && b.alarm.empty() && b.warn.empty() && b.errand.empty() && b.hawk.empty() &&
        b.set_down.empty() && b.stoke.empty() && b.wake.empty() && b.startle.empty() && b.buy.empty() && b.sell.empty() && b.greet.empty() && b.gossip.empty() && b.answer.empty() && b.part.empty() && !b.has_news() &&
        b.chores.empty())
      e.push_back(w + "has no lines");
    const std::pair<const char*, const std::vector<std::string>*> lists[] = {
        {"day", &b.day}, {"homeward", &b.homeward}, {"night", &b.night}, {"hail", &b.hail}, {"alarm", &b.alarm}, {"warn", &b.warn}, {"errand", &b.errand}, {"hawk", &b.hawk},
        {"set_down", &b.set_down}, {"stoke", &b.stoke}, {"wake", &b.wake}, {"startle", &b.startle}, {"buy", &b.buy}, {"sell", &b.sell},
        {"greet", &b.greet}, {"gossip", &b.gossip}, {"answer", &b.answer}, {"part", &b.part}};
    for (const auto& [name, list] : lists) {
      const std::string names = list == &b.hail || list == &b.warn ? "player" : list == &b.hawk || list == &b.buy || list == &b.sell ? "ware" : "";
      if (list->size() > 32) e.push_back(w + name + " holds at most 32 lines");
      for (const auto& line : *list)
        if (const std::string why = bark_line_problem(line, names); !why.empty()) e.push_back(w + name + " line '" + line.substr(0, 40) + "' " + why);
    }
    // Phase 54: chores: up to 16 keys (as ids), each 1..32 lines naming nobody.
    if (b.chores.size() > 16) e.push_back(w + "chores holds at most 16 lists");
    for (const auto& [key, list] : b.chores) {
      const std::string wc = w + "chores." + key;
      if (!bark_id_ok(key)) e.push_back(w + "chores key '" + key.substr(0, 40) + "' must be 1-32 chars of [a-z0-9_]");
      if (list.empty() || list.size() > 32) e.push_back(wc + " must hold 1..32 lines");
      for (const auto& line : list)
        if (const std::string why = bark_line_problem(line, ""); !why.empty()) e.push_back(wc + " line '" + line.substr(0, 40) + "' " + why);
    }
    // Phase 53: news lines name who it was about; sold_out ones may say what they bought, too.
    for (std::size_t k = 0; k < kNewsKinds; ++k) {
      const std::string names = static_cast<NewsKind>(k) == NewsKind::SoldOut ? "name|ware" : "name";
      for (const auto& [part, list] : {std::pair{"saw", &b.news[k].saw}, std::pair{"heard", &b.news[k].heard}}) {
        const std::string wn = w + "news." + kNewsKindNames[k] + "." + part;
        if (list->size() > 32) e.push_back(wn + " holds at most 32 lines");
        for (const auto& line : *list) {
          if (const std::string why = bark_line_problem(line, names); !why.empty()) e.push_back(wn + " line '" + line.substr(0, 40) + "' " + why);
          else if (line.find("{name}") == std::string::npos) e.push_back(wn + " line '" + line.substr(0, 40) + "' must say who it was about ({name})");
        }
      }
    }
    // Phase 43: finds come home only from errands (which take errand lines to set out), and say a home line.
    if (b.finds.size() > 16) e.push_back(w + "finds holds at most 16");
    if (!b.finds.empty() && b.errand.empty()) e.push_back(w + "has finds but no errand lines (only an errand brings one home)");
    std::set<std::string> carried;
    for (const auto& f : b.finds) {
      const std::string wf = w + "find '" + f.carry + "': ";
      if (f.carry.empty() || f.carry.size() > 32) e.push_back(wf + "carry must be an item visual id of 1-32 characters");
      if (!carried.insert(f.carry).second) e.push_back(wf + "is listed twice");
      if (f.home.empty()) e.push_back(wf + "needs at least one home line");
      if (f.home.size() > 32) e.push_back(wf + "home holds at most 32 lines");
      if (f.left.size() > 32) e.push_back(wf + "left must be an item visual id of at most 32 characters");
      for (const auto& line : f.home)
        if (const std::string why = bark_line_problem(line, ""); !why.empty()) e.push_back(wf + "home line '" + line.substr(0, 40) + "' " + why);
      // Phase 48.
      if (f.use != CampUse::None && f.left.empty()) e.push_back(wf + "use needs a left visual (only what lies by the fire is used)");
      if (f.use == CampUse::None && !f.say.empty()) e.push_back(wf + "say needs a use");
      if (f.say.size() > 32) e.push_back(wf + "say holds at most 32 lines");
      for (const auto& line : f.say)
        if (const std::string why = bark_line_problem(line, ""); !why.empty()) e.push_back(wf + "say line '" + line.substr(0, 40) + "' " + why);
      // Phase 55: a meal is cooked from what lies by the fire, and never from a seat.
      if (!f.has_meal()) continue;
      if (f.left.empty()) e.push_back(wf + "meal needs a left visual (only what lies by the fire is cooked)");
      if (f.use == CampUse::Sit) e.push_back(wf + "a find one sits on is no meal");
      if (f.meal.cook.size() > 32) e.push_back(wf + "meal cook must be an item visual id of 1-32 characters");
      if (f.meal.portion.empty() || f.meal.portion.size() > 32) e.push_back(wf + "meal portion must be an item visual id of 1-32 characters");
      // Phase 57: what it leaves for breakfast.
      const CampBreakfast& br = f.meal.breakfast;
      if (br.kept.size() > 32) e.push_back(wf + "meal breakfast kept must be an item visual id of 1-32 characters");
      for (const auto* lines : {&f.meal.serve, &f.meal.say, &br.serve, &br.say}) {
        const bool morning = lines == &br.serve || lines == &br.say;
        if (morning && !f.meal.has_breakfast()) continue;
        const std::string what = std::string(morning ? "breakfast " : "") + (lines == &f.meal.serve || lines == &br.serve ? "serve" : "say");
        if (lines->empty()) e.push_back(wf + "meal " + what + " needs at least one line");
        if (lines->size() > 32) e.push_back(wf + "meal " + what + " holds at most 32 lines");
        for (const auto& line : *lines)
          if (const std::string why = bark_line_problem(line, ""); !why.empty())
            e.push_back(wf + "meal " + what + " line '" + line.substr(0, 40) + "' " + why);
      }
    }
  }
}

}  // namespace content_detail
}  // namespace ef::game
