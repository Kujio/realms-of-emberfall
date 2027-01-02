// Phase 7: the small vocabulary shared by content (social.json), the chat and guild rules, and the
// game server: chat channels as they travel on the wire, and guild permissions.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ef::game {

// ChatMessage.channel / ChatSend.channel values. Say, System and Combat keep their Phase 1-2 numbers.
enum class ChatChannel : std::uint8_t {
  Say = 0,
  System = 1,
  Combat = 2,
  Shout = 3,     // the whole zone
  Ooc = 4,       // the whole server
  Tell = 5,      // a private message to you (from_name = the sender)
  TellEcho = 6,  // your own tell, echoed back (from_name = the recipient)
  Group = 7,
  Guild = 8,
  Emote = 9,     // "Name waves." to everyone in say range
  Gm = 10,       // game master announcements
  Raid = 11,     // Phase 14: everyone in your raid
};
inline constexpr std::size_t kChatChannelCount = 12;

constexpr std::uint8_t chat_id(ChatChannel c) { return static_cast<std::uint8_t>(c); }
constexpr std::uint16_t chat_bit(ChatChannel c) { return static_cast<std::uint16_t>(1u << static_cast<unsigned>(c)); }

// The channels a player may speak on (ChatSend).
std::optional<ChatChannel> sendable_channel(std::uint8_t id);
// The channels a player may turn off for themselves (/channel NAME off).
bool mutable_channel(ChatChannel c);
// "say", "shout", "ooc", "tell", "group", "guild", "emote", "gm", "raid" (and a few aliases) -> channel.
std::optional<ChatChannel> channel_by_name(std::string_view name);
const char* channel_name(ChatChannel c);

// Guild rank permissions (GuildRankInfo.permissions bits).
enum class GuildPerm : std::uint16_t {
  Invite = 1,
  Remove = 2,
  Promote = 4,
  Demote = 8,
  Motd = 16,
  Speak = 32,
  Disband = 64,
  BankDeposit = 128,   // Phase 70: the guild bank (every member may look into it)
  BankWithdraw = 256,
  Hall = 512,  // Phase 77: the crest, the hall's doors and where its trophies stand
};
std::optional<GuildPerm> guild_perm_by_name(std::string_view name);

struct GuildRankDef {
  std::string id;
  std::string name;
  std::uint16_t perms = 0;
  bool has(GuildPerm p) const { return (perms & static_cast<std::uint16_t>(p)) != 0; }
};

struct ChannelRate {
  double rate = 1.0;   // messages per second
  double burst = 5.0;  // messages that may be sent at once
};

// content/social.json.
// Phase 37: what a townsperson or guard says (social.json town.barks). Lines are picked at random from the list
// that fits: day, homeward (walking home at the end of its hours), night, hail (a
// player talked to it; "{player}" is their name) and alarm (a townsperson's cry as it runs from a fight, a
// guard's as it answers). Phase 40: warn (a guard ordering off a player its city threatens; "{player}" too).
// Phase 41: errand (a camp's member setting out from its fire on a day errand).
// Phase 43: something a camp member may bring home from a day errand: what it carries in its arms (an item visual
// whose slot is "carry") and the lines it may say as it sets it down by the fire.
// Phase 44: and what it leaves by the fire for a while (an item visual whose slot is "stock"; "" = nothing).
// Phase 48: and what the camp does with it there: feed (one is carried to the fire, which burns high a while), work
// (someone busies itself over it, and it is used up) or sit (someone sits on it), with the lines said then.
enum class CampUse : std::uint8_t { None, Feed, Work, Sit };

// Phase 57: what a supper leaves makes breakfast: it is kept by the fire through the night (kept: an item visual whose slot
// is stock), warmed up at dawn the way it was cooked, and eaten with lines of its own.
struct CampBreakfast {
  std::string kept;
  std::vector<std::string> serve, say;
};

// Phase 55: what a find makes for supper, when it is food: cooked over the fire at nightfall (cook: an item visual whose
// slot is cook, drawn over the campfire), then eaten at the seats from the hand (portion: an item visual whose slot is
// carry, one-handed), with a line as it is served (serve) and now and then as it is eaten (say).
struct CampMeal {
  std::string cook, portion;
  std::vector<std::string> serve, say;
  CampBreakfast breakfast;  // Phase 57: none when its kept is empty
  bool has_breakfast() const { return !breakfast.kept.empty(); }
};

struct CampFind {
  std::string carry;
  std::vector<std::string> home;
  std::string left;
  CampUse use = CampUse::None;
  std::vector<std::string> say;  // Phase 48: lines said as it is used
  CampMeal meal;                 // Phase 55: none when its cook is empty
  bool has_meal() const { return !meal.cook.empty(); }
};

// Phase 53: what townsfolk see happen in their city, and pass on: a monster fought in its streets, a stranger the watch
// ordered off, a player who bought the last of something. Each kind has lines for one who saw it and one who heard it.
enum class NewsKind : std::uint8_t { Fight, Warned, SoldOut };
inline constexpr std::size_t kNewsKinds = 3;
inline constexpr std::array<const char*, kNewsKinds> kNewsKindNames = {"fight", "warned", "sold_out"};
struct NewsLines {
  std::vector<std::string> saw, heard;  // "{name}" is who it was about (and, for sold_out, "{ware}" what they bought)
};

struct BarkSet {
  std::string id;
  float every_min = 60.0f;  // seconds between one mob's lines (when someone is there to hear)
  float every_max = 150.0f;
  std::vector<std::string> day, homeward, night, hail, alarm, warn, errand;
  std::vector<std::string> stoke;  // Phase 50: a camp's watch building the fire up at dusk
  std::vector<std::string> wake;   // Phase 57: a camp's watch calling the others up at dawn (with no breakfast to serve)
  std::vector<std::string> startle;  // Phase 58: a camp's watch waking with a start from nodding off at its seat
  std::vector<CampFind> finds;  // Phase 43
  std::vector<std::string> set_down;  // Phase 47: a townsperson setting down, at a stop, the load it carried there
  std::vector<std::string> hawk;  // Phase 46: said by day by one with a tray of wares; "{ware}" is one of today's
  // Phase 51: a townsperson stopped at a hawker's tray, asking for one of its goods ("{ware}"), and the hawker handing it
  // over.
  std::vector<std::string> buy, sell;
  std::vector<std::string> greet, gossip, answer, part;  // Phase 52: townsfolk stopping for a word
  std::array<NewsLines, kNewsKinds> news;  // Phase 53: by NewsKind
  // Phase 54: what one at a task on its round says as it works (a route's tasks name a list here by its key: "fill").
  std::vector<std::pair<std::string, std::vector<std::string>>> chores;
  const std::vector<std::string>* chore(std::string_view key) const {
    for (const auto& [k, lines] : chores)
      if (k == key) return &lines;
    return nullptr;
  }
  bool has_news() const {
    for (const auto& n : news)
      if (!n.saw.empty() || !n.heard.empty()) return true;
    return false;
  }
};

// Phase 64: the group board (social.json board). Which classes can take which part in a group (for "healer wanted").
inline constexpr std::size_t kBoardRoles = 4;
inline constexpr std::array<const char*, kBoardRoles> kBoardRoleNames = {"tank", "healer", "damage", "support"};  // bits 1, 2, 4, 8
inline constexpr std::uint8_t kBoardAllRoles = (1u << kBoardRoles) - 1;

struct BoardRules {
  bool given = false;              // the content has a board section (the tests' own may do without)
  float notice_seconds = 3600.0f;  // a notice stays up this long (posting it again starts over)
  float ask_seconds = 180.0f;      // an ask waits this long for its answer
  int text_max = 100;              // UTF-8 bytes of a notice's own words
  float tell_seconds = 300.0f;     // a new notice is told to those it suits, but one player's at most this often
  float cry_min = 45.0f;           // seconds between a herald's cries of a notice (with someone there to hear)
  float cry_max = 90.0f;
  std::vector<std::string> cries;  // what a herald cries: "{name}" and "{what}" (one of each)
  std::array<std::vector<std::string>, kBoardRoles> roles;  // class ids, by role
};

struct SocialRules {
  BoardRules board;
  // Groups.
  int group_max = 6;
  float group_invite_seconds = 60.0f;
  float group_status_seconds = 0.5f;  // how often a member's bars may refresh for the others
  // Phase 12: how long a member who left the world stays in their group, offline (0 = they leave at once).
  float group_offline_grace_seconds = 900.0f;
  float group_xp_range = 120.0f;      // metres from the kill a member must be to share XP and loot
  int group_level_window = 5;         // a member this many levels (or level_fraction of the highest) below the
  float group_level_fraction = 0.25f; // highest member still shares experience; lower than that gets none
  // Raids (Phase 14): whole groups joined together for the raid dungeons.
  int raid_max_groups = 12;
  float raid_invite_seconds = 60.0f;
  // Phase 15: hours a raider stays locked out of a raid boss's treasure after sharing its kill (0 = never).
  float raid_lockout_hours = 20.0f;
  float raid_health_per_extra = 0.08f;  // Phase 85: of a raid dungeon's creatures, for each beyond two groups
  float raid_damage_per_extra = 0.01f;  // and the harm they do
  float raid_damage_most = 0.35f;       // ... up to this much more: one tank takes the blows, however many have come
  float raid_evict_seconds = 30.0f;  // Phase 17: how long someone not in a raid may stay in a raid dungeon
  // Chat.
  std::array<ChannelRate, kChatChannelCount> rates{};
  float repeat_window_seconds = 30.0f;
  int repeat_limit = 3;  // a line said this many times within the window may not be said again (spam)
  float emote_radius = 30.0f;
  std::string filter_mask = "*";
  std::vector<std::string> filter_words;  // lower case
  // Guilds.
  int guild_name_min = 4;
  int guild_name_max = 24;
  int guild_max_members = 250;
  float guild_invite_seconds = 60.0f;
  int motd_max = 200;
  int guild_bank_slots = 48;  // Phase 70
  struct GuildBankRoom {
    int slots = 0;  // places in all once it is bought
    std::uint64_t cost = 0;
  };
  std::vector<GuildBankRoom> guild_bank_more;  // Phase 71: what a guild may buy, in turn
  // How many places a bank has with `rooms` of them bought, and the next to buy (nullptr = none).
  int guild_bank_places(int rooms) const {
    return rooms <= 0 || guild_bank_more.empty() ? guild_bank_slots : guild_bank_more[std::min(static_cast<std::size_t>(rooms), guild_bank_more.size()) - 1].slots;
  }
  const GuildBankRoom* guild_bank_next(int rooms) const {
    const auto at = static_cast<std::size_t>(std::max(0, rooms));
    return at < guild_bank_more.size() ? &guild_bank_more[at] : nullptr;
  }
  int guild_bank_log = 100;   // how many moves its list keeps
  std::vector<GuildRankDef> guild_ranks;  // [0] = leader
  // Friends and /who.
  int max_friends = 50;
  int max_ignored = 50;
  int who_max_results = 50;
  // Phase 37: the towns' barks and alarms (social.json town).
  float bark_radius = 25.0f;        // metres a bark carries (only someone this near sets one off)
  float bark_gap_seconds = 8.0f;    // a zone says at most one bark in this long
  float alarm_gap_seconds = 4.0f;   // and at most one townsperson's alarm in this long
  float fear_radius = 18.0f;        // a fight this near (and in sight) sends townsfolk running indoors
  float call_radius = 40.0f;        // guards this near a frightened townsperson come to the fight
  float hail_seconds = 3.0f;        // how often one player may hail
  float deal_seconds = 45.0f;       // Phase 46: how long a hawker or porter on its rounds stands for someone dealing with it
  float hide_min_seconds = 30.0f;   // how long the frightened stay indoors (after the last fight seen by their door)
  float hide_max_seconds = 60.0f;
  float load_min_seconds = 240.0f;  // Phase 48: how long a load a townsperson has set down lies there
  float load_max_seconds = 540.0f;
  // Phase 40: a guard with warn lines orders off a player its city threatens (not one it scowls at), who then has
  // warn_seconds to get out of its sight; the warning holds warn_forget_seconds after that (a player back sooner is
  // attacked unwarned).
  float warn_seconds = 8.0f;
  float warn_forget_seconds = 60.0f;
  float news_seconds = 1200.0f;  // Phase 53: how long townsfolk talk of what they saw (or heard) happen
  std::vector<BarkSet> barks;
  int find_barks(std::string_view id) const;  // index into barks, -1 = none
  // Phase 39: wild camps (social.json camp). A camp's members sleep round its fire at night, each on a seat
  // seat_radius metres out (seat 0 keeps watch, awake); asleep, they notice a player only within
  // doze_aggro_mult of their aggro radius. A member who spots someone cries out, and the camp stays up
  // rouse_seconds.
  float camp_seat_radius = 2.8f;
  float camp_doze_aggro_mult = 0.4f;
  float camp_rouse_seconds = 30.0f;
  // Phase 41: by day, now and then (errand_gap_seconds [min, max] after the last came home) one member of a camp
  // walks out errand_distance [min, max] metres from the fire, lingers there errand_linger_seconds [min, max], and
  // walks back, saying one of its bark set's errand lines as it sets out.
  float camp_errand_gap_min = 60.0f;
  float camp_errand_gap_max = 150.0f;
  float camp_errand_min_distance = 18.0f;
  float camp_errand_max_distance = 32.0f;
  float camp_errand_linger_min = 8.0f;
  float camp_errand_linger_max = 20.0f;
  // Phase 44: what errand-goers bring home is left by the fire, each find for stock_seconds [min, max], in up to
  // stock_piles piles (one per kind of find) of up to stock_pile_max each, on a ring stock_radius metres out from
  // the fire (past the bedrolls, short of the tents). A find of a kind whose pile is full takes the place of its
  // oldest; a new kind with every pile taken, the place of the pile that would go soonest.
  float camp_stock_min = 480.0f;
  float camp_stock_max = 900.0f;
  int camp_stock_piles = 3;
  int camp_stock_pile_max = 3;
  float camp_stock_radius = 4.5f;
  // Phase 48: now and then (use_gap_seconds [min, max] after the last) someone awake by the fire puts one of the piles
  // to use (CampFind::use), busy over it, or sitting on it, for use_seconds [min, max]; a fed fire burns high
  // fire_high_seconds.
  float camp_use_gap_min = 60.0f;
  float camp_use_gap_max = 150.0f;
  float camp_use_min = 12.0f;
  float camp_use_max = 25.0f;
  float camp_fire_high = 120.0f;
  // Phase 55: at nightfall a camp with food by its fire (a find with a meal) has supper before it turns in: once the
  // fire is built up, one member takes one from the pile to the fire and cooks it there cook_seconds [min, max]; then
  // all of them eat at their seats supper_seconds [min, max]. Optional (partial test content keeps the defaults).
  float camp_cook_min = 15.0f;
  float camp_cook_max = 25.0f;
  float camp_supper_min = 45.0f;
  float camp_supper_max = 75.0f;
  // Phase 57: how long breakfast lasts at dawn, on what supper left (it is warmed up as long as supper is cooked).
  float camp_breakfast_min = 30.0f;
  float camp_breakfast_max = 50.0f;
  // Phase 58: once nod_from of the night is past (0..1), the watch nods off at its seat now and then: nod_seconds
  // [min, max] at a time, nod_gap_seconds [min, max] apart. Nodding, it notices a player only as the sleepers do.
  float camp_nod_from = 0.5f;
  float camp_nod_min = 20.0f;
  float camp_nod_max = 45.0f;
  float camp_nod_gap_min = 90.0f;
  float camp_nod_gap_max = 240.0f;

  SocialRules();
};

}  // namespace ef::game
