// Persistence interface. The SQLite implementation lives in sqlite_repository.*; a Postgres
// implementation can be swapped in later without touching game code.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ef::db {

struct AccountRecord {
  std::int64_t id = 0;
  std::string username;
  std::string password_hash;
  bool is_admin = false;
  // Phase 7 (schema v8): unix seconds; 0 = none, -1 = forever (auth/bans.hpp).
  std::int64_t banned_until = 0;
  std::string ban_reason;
  std::int64_t muted_until = 0;
};

struct StoredItem {
  int slot = 0;  // slot code (game/items.hpp): (container << 8) | index; corpses: where it was worn or packed
  std::string item_id;
  int count = 0;
  float seconds_left = 0.0f;  // summoned items: time until they fade (0 = never)
};

// A lasting beneficial effect or a recast timer, with the time it had left at save.
struct StoredBuff {
  std::string ability_id;
  int caster_level = 1;
  std::string caster_name;
  float seconds_left = 0.0f;
  float next_tick_seconds = 0.0f;  // periodic effects: time until the next tick
};

struct CharacterRecord {
  std::int64_t id = 0;
  std::int64_t account_id = 0;
  std::string name;
  std::string race;
  std::string class_id;
  std::string city;
  int gender = 0;  // 0 = female, 1 = male (fixed at creation)
  // Phase 75 (schema v18): how it looks (game/looks.hpp), and how many visits to a barber cost it nothing.
  std::uint32_t look = 0;
  int free_restyles = 0;
  int level = 1;
  std::string zone;
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
  // Phase 2 state. hp/mana/endurance of -1 mean "full".
  std::uint64_t xp = 0;
  int hp = -1;
  int mana = -1;
  int endurance = -1;
  std::uint64_t coin = 0;
  std::uint64_t bank_coin = 0;  // Phase 5
  std::string bind_zone;  // empty = the starting city's spawn
  float bind_x = 0.0f;
  float bind_y = 0.0f;
  float bind_z = 0.0f;
  float bind_yaw = 0.0f;
  std::vector<std::pair<std::string, int>> skills;
  std::vector<StoredItem> items;  // loaded/saved by load_character / save_characters; create_character stores a new kit; list_characters reads only what is worn
  // Phase 3 state.
  std::vector<std::string> spellbook;
  std::vector<std::string> gems;  // "" = empty gem
  std::vector<StoredBuff> buffs;
  std::vector<std::pair<std::string, float>> timers;  // ability/spell id -> seconds until ready, as of last_saved
  // Phase 21: when this state was taken (unix seconds; the last_saved column). Recast timers run on from it
  // while the character is offline. 0 = now (a save stamps the database clock).
  std::int64_t last_saved = 0;
  // Phase 6 state (schema v7).
  std::vector<std::pair<std::string, int>> factions;  // faction id -> standing (only the ones that moved)
  std::string quests = "{}";                           // quest progress, as the game layer serializes it (JSON)
  // Phase 7 state (schema v8).
  std::string social = "{}";  // friends, ignore list and muted channels, as the game layer serializes it (JSON)
  // Phase 15 state (schema v11).
  std::string lockouts = "{}";  // raid lockouts, as the game layer serializes them (JSON)
  std::vector<std::string> books;  // Phase 16: the recipe books read (item ids)
  std::string companions = "[]";   // Phase 62: hired companions (game/companions.hpp JSON)
};

struct CorpseRecord {
  std::int64_t id = 0;  // chosen by the game server (random); unique across the table
  std::int64_t char_id = 0;
  std::string owner_name;
  int level = 1;
  std::string zone;
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float yaw = 0.0f;
  std::uint64_t coin = 0;
  std::uint64_t xp_lost = 0;
  std::int64_t expires_at = 0;  // unix seconds
  std::vector<StoredItem> items;
};

// A player auction listing (game/auction.hpp mirrors it in memory).
struct AuctionRecord {
  std::int64_t id = 0;  // chosen by the game server (random); unique across the table
  std::int64_t seller_char = 0;
  std::string seller_name;
  std::string item_id;
  int count = 1;
  std::uint64_t price = 0;
  std::int64_t listed_at = 0;
  std::int64_t expires_at = 0;
  int state = 0;  // 0 open, 1 sold, 2 expired
  std::string buyer;
};

// Phase 66: the deepest floor of a delve a character saw to its end in a week (game/delves.hpp mirrors it in memory).
struct DelveMarkRecord {
  std::int64_t week = 0;
  std::int64_t char_id = 0;
  std::string name;  // of the character (read with it, not stored)
  int depth = 0;
  int seconds = 0;
  int party = 1;
  std::int64_t cleared_at = 0;
  bool solo = false;  // Phase 76: on the list of those who go alone
};

// A guild and its roster (Phase 7). Member name, level and class come from the characters table.
struct GuildMemberRecord {
  std::int64_t char_id = 0;
  std::string name;
  int rank = 0;
  int level = 1;
  std::string class_id;
};
struct GuildRecord {
  std::int64_t id = 0;
  std::string name;
  std::string motd;
  std::vector<GuildMemberRecord> members;
};

// Phase 70: a guild's bank as it is after a change: its coin, every stack, and the newest lines of its list (their seq
// counts up within the guild; lines before the first one here are forgotten).
struct GuildBankItemRecord {
  int slot = 0;
  std::string item_id;
  int count = 1;
};
struct GuildBankLogRecord {
  std::int64_t seq = 0;
  std::int64_t at = 0;
  std::string who;
  int kind = 0;
  std::string item_id;
  std::uint64_t amount = 0;
};
// Phase 71: what a rank may take out in a day (-1 = no limit), and what a character took on a day (days since 1970).
struct GuildBankLimitRecord {
  int rank = 0;
  std::int64_t stacks = -1;
  std::int64_t coin = -1;
};
struct GuildBankTakenRecord {
  std::int64_t char_id = 0;
  std::int64_t day = 0;
  int stacks = 0;
  std::uint64_t coin = 0;
};
struct GuildTrophyRecord {
  std::string id;
  std::string who;
  std::int64_t at = 0;
  int place = 0;
};
struct GuildBankRecord {
  std::int64_t guild_id = 0;
  std::uint64_t coin = 0;
  std::vector<GuildBankItemRecord> items;
  std::vector<GuildBankLogRecord> log;  // oldest first
  int rooms = 0;
  std::vector<GuildBankLimitRecord> limits;
  std::vector<GuildBankTakenRecord> taken;
  // Phase 77: the guild's hall is paid for out of this, so it is stored along with it.
  int hall = 0;  // 0 = none, 1 = the first of content/halls.json, ...
  bool hall_open = false;
  std::uint32_t crest = 0;
  std::vector<GuildTrophyRecord> trophies;
  std::string room = "{}";  // Phase 86: the hall's furniture, as the game layer serializes it (JSON)
};

// Phase 86: a character's home, and what is in it.
struct HomeRecord {
  std::int64_t char_id = 0;
  std::string owner;  // the character's name (read with it, not stored)
  int tier = 0;       // 1 = the first of content/homes.json, ...
  int door = 0;
  // As the game layer serializes them (JSON): the friends let in, the furniture, what the chests hold.
  std::string friends = "[]";
  std::string room = "{}";
  std::string store = "[]";
};

// A group (Phase 12): its leader, loot rule and members in joining order. Name, level and class come
// from the characters table.
struct GroupMemberRecord {
  std::int64_t char_id = 0;
  std::string name;
  int level = 1;
  std::string class_id;
};
struct GroupRecord {
  std::int64_t id = 0;
  std::int64_t leader = 0;
  int loot_rule = 0;
  std::vector<GroupMemberRecord> members;
};

// A raid (Phase 14): its leader, loot rule and groups in joining order.
struct RaidRecord {
  std::int64_t id = 0;
  std::int64_t leader = 0;
  int loot_rule = 0;
  std::vector<std::int64_t> groups;
  std::int64_t main_assist = 0;  // Phase 15 (schema v11): 0 = none
  std::array<std::int64_t, 3> tanks{};  // Phase 20 (schema v13): main tanks 1..3, 0 = an empty slot
  std::int64_t puller = 0;              // Phase 20 (schema v13): 0 = none
};

// One game master action (Phase 7), kept for review.
struct AuditRecord {
  std::int64_t at = 0;  // unix seconds
  std::string account;
  std::string character;
  std::string command;  // "ban", "setlevel", ...
  std::string target;
  std::string detail;
};

enum class DbStatus { Ok, Duplicate, NotFound, LimitReached, Error };

class Repository {
 public:
  virtual ~Repository() = default;
  Repository() = default;
  Repository(const Repository&) = delete;
  Repository& operator=(const Repository&) = delete;

  // Phase 19 (PR #13 review): Ok with the account, or with nullopt when there is no such account; Error when
  // the read failed (which a login must not count as a wrong password).
  virtual DbStatus read_account(std::string_view username, std::optional<AccountRecord>& out) = 0;
  // The account, or nullopt when there is none or the read failed.
  std::optional<AccountRecord> find_account(std::string_view username) {
    std::optional<AccountRecord> out;
    read_account(username, out);
    return out;
  }
  // On success sets out_id.
  virtual DbStatus create_account(std::string_view username, std::string_view password_hash, std::int64_t& out_id) = 0;

  // Summaries for character select (no inventory).
  // Phase 19: nullopt when the read failed (a partial list would hide characters the account has).
  virtual std::optional<std::vector<CharacterRecord>> list_characters(std::int64_t account_id) = 0;
  // Atomically enforces max_per_account and name uniqueness. On success sets rec.id.
  virtual DbStatus create_character(CharacterRecord& rec, int max_per_account) = 0;
  virtual DbStatus delete_character(std::int64_t account_id, std::int64_t char_id) = 0;
  // Full record including inventory.
  virtual std::optional<CharacterRecord> load_character(std::int64_t account_id, std::int64_t char_id) = 0;
  // Saves position, progress, vitals, coin, skills, and inventory for each character in one transaction.
  virtual DbStatus save_characters(const std::vector<CharacterRecord>& chars) = 0;

  // Death: stores the corpse and the stripped character together, so a crash cannot duplicate
  // or lose what moved onto the corpse.
  virtual DbStatus create_corpse(const CorpseRecord& corpse, const CharacterRecord& owner_after) = 0;
  // Looting: the corpse's remaining contents and the looter's new state, in one transaction.
  virtual DbStatus update_corpse(const CorpseRecord& corpse, const CharacterRecord& looter) = 0;
  virtual DbStatus delete_corpse(std::int64_t corpse_id) = 0;
  // Deletes corpses that expired before `now_unix`, then returns the rest. Phase 19 (PR #13 review):
  // nullopt when the read failed (never an empty or partial set the game would take as all of them).
  virtual std::optional<std::vector<CorpseRecord>> load_corpses(std::int64_t now_unix) = 0;

  // Auctions (Phase 5). Listing changes are always written together with the characters whose items or
  // coin moved, in one transaction, so an item is either on the board or in a pack, never both.
  // nullopt when the read did not complete (a partial board must never look like the whole board).
  virtual std::optional<std::vector<AuctionRecord>> load_auctions() = 0;
  // missing_ok: a delete of a listing that is not there is skipped instead of failing the whole change
  // (the game server's retries re-send its current state, which may already be partly stored).
  virtual DbStatus apply_auction(const std::vector<AuctionRecord>& upserts, const std::vector<std::int64_t>& deletes,
                                 const std::vector<CharacterRecord>& chars, bool missing_ok) = 0;
  // Phase 18: characters, listings and corpses in one transaction (a death, a corpse looted or a
  // resurrection, together with every save still waiting), so a failure keeps them all for the retry
  // and a crash never stores one side of a move without the other. Missing listings and corpses are skipped.
  // Phase 70: guild banks too (the bank of a guild that is gone is skipped). Phase 86: and homes.
  virtual DbStatus apply_batch(const std::vector<CharacterRecord>& chars, const std::vector<AuctionRecord>& auction_upserts,
                               const std::vector<std::int64_t>& auction_deletes, const std::vector<CorpseRecord>& corpse_upserts,
                               const std::vector<std::int64_t>& corpse_deletes, const std::vector<GuildBankRecord>& guild_banks,
                               const std::vector<HomeRecord>& homes = {}) = 0;

  // Moderation (Phase 7).
  // The account that owns a character (case-insensitive name), for bans and mutes by character name.
  virtual std::optional<AccountRecord> find_account_by_character(std::string_view char_name) = 0;
  virtual DbStatus set_account_ban(std::int64_t account_id, std::int64_t until, std::string_view reason) = 0;
  virtual DbStatus set_account_mute(std::int64_t account_id, std::int64_t until) = 0;
  // The operator's switch for game master rights (emberfall-server --grant-admin / --revoke-admin).
  virtual DbStatus set_account_admin(std::string_view username, bool admin) = 0;
  virtual DbStatus append_audit(const AuditRecord& entry) = 0;
  // Newest first (nullopt: it could not be read).
  virtual std::optional<std::vector<AuditRecord>> recent_audit(int limit) = 0;

  // Guilds (Phase 7). nullopt when the read did not complete (a partial roster must not look whole).
  virtual std::optional<std::vector<GuildRecord>> load_guilds() = 0;
  // Phase 70: every guild bank that holds or ever held something. nullopt when the read did not complete.
  virtual std::optional<std::vector<GuildBankRecord>> load_guild_banks() = 0;
  // Phase 86: every home there is. nullopt when the read did not complete.
  virtual std::optional<std::vector<HomeRecord>> load_homes() = 0;
  // Creates the guild with `leader_char` as its leader (rank 0). Duplicate if the name is taken (any case).
  virtual DbStatus create_guild(std::string_view name, std::int64_t leader_char, std::int64_t& out_id) = 0;
  virtual DbStatus delete_guild(std::int64_t guild_id) = 0;
  virtual DbStatus set_guild_motd(std::int64_t guild_id, std::string_view motd) = 0;
  // Adds the character to the guild, or changes their rank there. Duplicate if they are in another guild.
  virtual DbStatus set_guild_member(std::int64_t guild_id, std::int64_t char_id, int rank) = 0;
  virtual DbStatus remove_guild_member(std::int64_t char_id) = 0;
  // Several rank changes in one guild (a leadership handover is two), all or none.
  virtual DbStatus set_guild_ranks(std::int64_t guild_id, const std::vector<std::pair<std::int64_t, int>>& ranks) = 0;

  // Groups (Phase 12). nullopt when the read did not complete.
  virtual std::optional<std::vector<GroupRecord>> load_groups() = 0;
  // Writes the group as it is now: its row, and exactly these members (taking each out of any other group).
  virtual DbStatus save_group(const GroupRecord& group) = 0;
  virtual DbStatus delete_group(std::int64_t group_id) = 0;
  // Phase 14: raids. nullopt when reading failed.
  virtual std::optional<std::vector<RaidRecord>> load_raids() = 0;
  // Writes the raid as it is now: its row, and exactly these groups (taking each out of any other raid).
  virtual DbStatus save_raid(const RaidRecord& raid) = 0;
  virtual DbStatus delete_raid(std::int64_t raid_id) = 0;
  // Phase 66: the delves' weekly lists. Deletes those of weeks before `from_week`, then returns the rest; nullopt when
  // reading failed.
  virtual std::optional<std::vector<DelveMarkRecord>> load_delve_marks(std::int64_t from_week) = 0;
  // Kept only where it is better than what the character has for that week (and only while there is such a character).
  virtual DbStatus save_delve_marks(const std::vector<DelveMarkRecord>& marks) = 0;
};

}  // namespace ef::db
