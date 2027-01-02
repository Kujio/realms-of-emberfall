// Session state machine and message handling. Owns zones; talks to the network through
// net::Transport and to storage through db::DbWorker. Single-threaded: every method runs on
// the game thread (DB completions are drained there too).
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "auth/tickets.hpp"
#include "core/config.hpp"
#include "db/db_worker.hpp"
#include "game/auction.hpp"
#include "game/chat.hpp"
#include "game/commands.hpp"
#include "game/content.hpp"
#include "game/board.hpp"
#include "game/groups.hpp"
#include "game/raids.hpp"
#include "game/guilds.hpp"
#include "game/zone.hpp"
#include "net/protocol.gen.hpp"
#include "net/rate_limiter.hpp"
#include "net/transport.hpp"

namespace ef::game {

// Returns the player-facing rejection message, or nullopt when versions match.
// Phase 35: an out-of-date client is told where to download the new one (download_url, "" = nowhere).
std::optional<std::string> protocol_mismatch_message(std::uint16_t client_version, std::uint16_t server_version,
                                                     std::string_view download_url = {});

class GameServer final : public net::TransportHandler, public ZoneSink {
 public:
  // `tickets` is shared with the TLS login service; `login_port`/`cert_pem` are advertised in
  // HelloResult so clients know where to log in and which certificate to pin.
  GameServer(const Config& cfg, const Content& content, net::Transport& transport, db::DbWorker& db,
             auth::TicketStore& tickets, std::uint16_t login_port, std::string cert_pem);
  ~GameServer() override;

  // net::TransportHandler
  void on_connect(net::PeerId peer, const std::string& address) override;
  void on_disconnect(net::PeerId peer) override;
  void on_packet(net::PeerId peer, std::uint8_t channel, std::span<const std::uint8_t> data) override;

  // Monotonic time in seconds, used for rate limiting.
  void set_time(double now_seconds) { now_ = now_seconds; }
  // Test hook (Phase 15): shifts the real-time clock the zones see (raid lockouts) by `seconds`.
  void advance_wall_clock(std::int64_t seconds) { wall_offset_ += seconds; }
  // Test hook (Phase 24): the world's clock reads this unix time (plus any advance) instead of the real one, so
  // tests can check an exact minute without racing a real minute boundary.
  void freeze_world_clock(std::int64_t unix_seconds) { frozen_unix_ = unix_seconds; }
  // One fixed simulation step.
  void tick();
  // Saves everyone, sends a Kick with `reason` to every session, and schedules disconnects.
  // Saves everyone and stops; returns false when something could not be saved (it is logged).
  bool shutdown(const std::string& reason);

  std::size_t session_count() const { return sessions_.size(); }
  std::size_t players_in_world() const;
  std::uint32_t server_tick() const { return tick_; }
  std::size_t zones_loaded() const { return zones_.size(); }
  // Tick time per phase summed over every zone, plus zones unloaded since the start (cumulative ns).
  TickPhases tick_phases() const;
  // Characters still in the world after their connection dropped mid-fight (Phase 8).
  std::size_t lingering_count() const { return lingering_.size(); }
  // Read-only access for tests and the health endpoint.
  Zone* zone(const std::string& id);
  const AuctionHouse& auctions() const { return auctions_; }
  const GroupRegistry& groups() const { return groups_; }
  const RaidRegistry& raids() const { return raids_; }
  const BoardRegistry& board() const { return board_; }
  const GuildRegistry& guilds() const { return guilds_; }
  bool guilds_loaded() const { return guilds_loaded_; }
  bool groups_loaded() const { return groups_loaded_; }
  bool raids_loaded() const { return raids_loaded_; }

 private:
  enum class State { AwaitHello, AwaitAuth, CharSelect, EnteringWorld, InWorld };

  struct Session {
    Session(net::PeerId p, std::string addr, const Config& cfg, const SocialRules& rules)
        : peer(p), address(std::move(addr)),
          limiter(cfg.packets_per_second, cfg.packet_burst, cfg.bytes_per_second, cfg.byte_burst), chat(rules) {}
    net::PeerId peer;
    std::string address;
    State state = State::AwaitHello;
    net::PeerRateLimiter limiter;
    ChatGuard chat;                               // per-channel chat rates and repeat (spam) detection
    net::TokenBucket command_limiter{4.0, 10.0};  // slash commands
    net::TokenBucket furnish_limiter{6.0, 12.0};  // Phase 86: pieces of furniture set down, moved or put away
    net::TokenBucket action_limiter{10.0, 20.0};  // combat/loot intents per second
    net::TokenBucket item_limiter{20.0, 40.0};    // item moves (dragging things around is quick)
    std::uint32_t violations = 0;
    std::uint32_t rate_drops = 0;
    std::uint32_t failed_logins = 0;
    std::uint32_t inflight = 0;  // outstanding DB requests
    bool closing = false;
    std::int64_t account_id = 0;
    std::string username;
    bool is_admin = false;
    std::int64_t char_id = 0;
    std::string char_name;
    std::vector<std::int64_t> listed_chars;  // Phase 18: the account's characters it has been shown (and not deleted)
    std::string city;
    std::string zone_id;
    EntityId entity = 0;
    std::string nonce;  // binds TLS login tickets to this connection
    auth::NonceLease nonce_lease;  // Phase 19: the nonce is live (a TLS login may use it) until the login completes
    // Phase 7
    std::int64_t muted_until = 0;  // account mute (auth/bans.hpp)
    SocialLists social;            // friends, ignore list, muted channels (saved with the character)
    std::string reply_to;          // who last sent this character a tell (/reply)
    std::string race;              // for /who
    std::uint32_t chest_open = 0;  // Phase 86: the chest of their home they look into (0 = none)
    bool guild_bank_open = false;  // Phase 70: they look at their guild's bank, and are shown what changes in it
    bool guild_pending = false;    // a guild creation is waiting on the database
    bool friends_dirty = false;    // send FriendsList with the next social tick
    std::uint64_t group_hash = 0;  // the last GroupState sent
    std::uint64_t raid_hash = 0;   // Phase 14: the last RaidState sent
    bool board_open = false;       // Phase 64: the group board is on their screen
    std::uint64_t board_hash = 0;  // the last BoardState sent
    std::uint64_t events_hash = 0;  // Phase 65: the last WorldEvents sent
    // Phase 20 (audit, low): leaving the world (a dead logout moving to a bind in another zone): the move
    // sends no EnterWorldResult and saves nothing itself; leave_world saves once.
    bool leaving = false;
    // Phase 8: the connection dropped mid-fight and the character stays in the world until this tick.
    // The transport no longer knows the peer (ids are never reused), so anything sent to it is dropped.
    bool lingering = false;
    std::uint32_t linger_until = 0;
    double connected_at = 0.0;  // GameServer time (seconds) the connection arrived
  };

  // Handlers. The template catches server->client types, which a client must never send.
  template <class M>
  void handle(Session& s, const M& /*msg*/) {
    violation(s, "unexpected message type");
  }
  void handle(Session& s, const proto::Hello& m);
  void handle(Session& s, const proto::TicketLogin& m);
  void handle(Session& s, const proto::CharListRequest& m);
  void handle(Session& s, const proto::CharCreate& m);
  void handle(Session& s, const proto::CharDelete& m);
  void handle(Session& s, const proto::EnterWorld& m);
  void handle(Session& s, const proto::Logout& m);
  void handle(Session& s, const proto::MoveInput& m);
  void handle(Session& s, const proto::ChatSay& m);
  void handle(Session& s, const proto::SetTarget& m);
  void handle(Session& s, const proto::Consider& m);
  void handle(Session& s, const proto::AutoAttack& m);
  void handle(Session& s, const proto::UseAbility& m);
  void handle(Session& s, const proto::RespawnRequest& m);
  void handle(Session& s, const proto::LootOpen& m);
  void handle(Session& s, const proto::LootTake& m);
  void handle(Session& s, const proto::LootClose& m);
  void handle(Session& s, const proto::SetSitting& m);
  void handle(Session& s, const proto::CastSpell& m);
  void handle(Session& s, const proto::StopCast& m);
  void handle(Session& s, const proto::MemorizeSpell& m);
  void handle(Session& s, const proto::ScribeSpell& m);
  void handle(Session& s, const proto::TrainerOpen& m);
  void handle(Session& s, const proto::TrainerBuy& m);
  void handle(Session& s, const proto::RezResponse& m);
  void handle(Session& s, const proto::PetCommand& m);
  void handle(Session& s, const proto::MoveItem& m);
  void handle(Session& s, const proto::DestroyItem& m);
  void handle(Session& s, const proto::UseItem& m);
  void handle(Session& s, const proto::VendorOpen& m);
  void handle(Session& s, const proto::VendorBuy& m);
  void handle(Session& s, const proto::VendorSell& m);
  void handle(Session& s, const proto::BankOpen& m);
  void handle(Session& s, const proto::CraftOpen& m);
  void handle(Session& s, const proto::CraftCombine& m);
  void handle(Session& s, const proto::BankCoin& m);
  void handle(Session& s, const proto::GuildBankOpen& m);  // Phase 70
  void handle(Session& s, const proto::GuildBankMove& m);
  void handle(Session& s, const proto::GuildBankCoin& m);
  void handle(Session& s, const proto::GuildBankRoom& m);  // Phase 71
  void handle(Session& s, const proto::GuildBankLimit& m);
  void handle(Session& s, const proto::TradeRequest& m);
  void handle(Session& s, const proto::TradeRespond& m);
  void handle(Session& s, const proto::TradeSetItem& m);
  void handle(Session& s, const proto::TradeSetCoin& m);
  void handle(Session& s, const proto::TradeAccept& m);
  void handle(Session& s, const proto::TradeCancel& m);
  void handle(Session& s, const proto::AuctionOpen& m);
  void handle(Session& s, const proto::AuctionSearch& m);
  void handle(Session& s, const proto::AuctionPost& m);
  void handle(Session& s, const proto::AuctionBuy& m);
  void handle(Session& s, const proto::AuctionCancel& m);
  void handle(Session& s, const proto::LootRollChoice& m);
  void handle(Session& s, const proto::LootGive& m);
  void handle(Session& s, const proto::SetLootRule& m);
  void handle(Session& s, const proto::RecruiterOpen& m);
  void handle(Session& s, const proto::BarberOpen& m);
  void handle(Session& s, const proto::BarberRestyle& m);
  void handle(Session& s, const proto::CompanionHire& m);
  void handle(Session& s, const proto::CompanionCommand& m);
  void handle(Session& s, const proto::TravelOpen& m);
  void handle(Session& s, const proto::TravelChoose& m);
  void handle(Session& s, const proto::NpcTalk& m);
  void handle(Session& s, const proto::NpcChoose& m);
  void handle(Session& s, const proto::QuestAbandon& m);
  void handle(Session& s, const proto::QuestShare& m);
  void handle(Session& s, const proto::TitleChoose& m);
  void handle(Session& s, const proto::HelmetShow& m);
  void show_helmet(Session& s, bool show);
  void handle(Session& s, const proto::DeedsOpen& m);
  void handle(Session& s, const proto::CompanionGift& m);
  void handle(Session& s, const proto::BoardOpen& m);
  void handle(Session& s, const proto::BoardPost& m);
  void handle(Session& s, const proto::BoardTakeDown& m);
  void handle(Session& s, const proto::EventGo& m);
  void handle(Session& s, const proto::DelveOpen& m);
  void handle(Session& s, const proto::DelveBegin& m);
  void handle(Session& s, const proto::DelveAct& m);
  void handle(Session& s, const proto::HallOpen& m);
  void handle(Session& s, const proto::HallAct& m);
  void handle(Session& s, const proto::HomeOpen& m);
  void handle(Session& s, const proto::HomeAct& m);
  void handle(Session& s, const proto::Furnish& m);
  void handle(Session& s, const proto::HomeStoreOpen& m);
  void handle(Session& s, const proto::HomeStoreMove& m);
  void handle(Session& s, const proto::BoardJoin& m);
  void handle(Session& s, const proto::BoardAnswer& m);
  void handle(Session& s, const proto::ChatSend& m);
  void handle(Session& s, const proto::SlashCommand& m);

  // --- Phase 7: social (game_server_social.cpp)
  void chat(Session& s, ChatChannel channel, const std::string& target, std::string_view raw);
  void system_to(Session& s, const std::string& text);
  void send_chat(const Session& to, ChatChannel channel, const std::string& from, const std::string& text);
  void command(Session& s, const Command& c);
  Session* in_world_by_name(std::string_view name);
  Session* in_world_by_char(std::int64_t char_id);
  // The player `s` means by NAME, or by their current target when no name is given ("" = none).
  std::string name_or_target(Session& s, const Command& c, std::size_t arg = 0);
  PlayerEntity* player_of(Session& s);
  std::string zone_display(const std::string& zone_id) const;
  void social_tick();
  void on_world_enter_social(Session& s);
  void on_world_leave_social(Session& s);
  // Groups.
  void group_invite(Session& s, const std::string& name);
  void group_accept(Session& s);
  void group_decline(Session& s);
  void group_leave(Session& s);
  void group_kick(Session& s, const std::string& name);
  void group_make_leader(Session& s, const std::string& name);
  void group_loot_rule(Session& s, LootRule rule);
  void group_changed(const GroupChange& c, const std::string& message, std::int64_t except = 0);
  void send_group_state(Session& s, bool force);
  // The group board (Phase 64, game_server_board.cpp).
  bool board_action(Session& s, const char* what);  // the gate for every board message
  bool board_command(Session& s, const Command& c);
  bool board_shows(const Session& viewer, const Notice& n);
  void board_reconcile();
  void board_tick();
  void board_close_popups();
  void board_post(Session& s, NoticeKind kind, const std::string& zone, int min_level, int max_level, std::uint8_t roles, const std::string& raw);
  void board_take_down(Session& s);
  void board_answer(Session& s, BoardError found, const BoardAsk& a, bool accept);
  void board_tell(const Session& s, const Notice& n);
  std::string board_line(const Notice& n) const;
  void send_board(Session& s, bool force);
  void heralds_cry();
  // World events (Phase 65, game_server_events.cpp).
  bool event_suits(const EventDef& e, int level) const;
  Zone* event_zone();  // where event_ goes on (nullptr: it does not, any more)
  bool begin_event(const EventDef& e, float muster_seconds);
  void events_tick();  // once a second
  void heralds_call();
  bool may_go(const Session& s, const PlayerEntity& p, std::string& why);
  void event_go(Session& s);
  void send_world_events();
  bool events_command(Session& s, const Command& c);
  void gm_event(Session& s, const Command& c);
  // Delves (Phase 66, game_server_delves.cpp).
  // One delve, floor after floor, for as long as somebody is in it (and a while longer).
  struct DelveRun {
    std::uint32_t id = 0;
    std::string zone;               // of the floor it is at
    int depth = 1;
    Destination door;               // where its way up comes out
    std::int64_t leader = 0;        // who opened it
    std::set<std::int64_t> been;    // everyone who has been in it (they, and their groups, may join)
    std::set<std::int64_t> away;    // those of them who left the world while in it: they come back to it
    std::map<std::int64_t, int> on_floor;  // Phase 68: who has set foot on this floor, and at what level
    bool shared = false;            // Phase 76: more than one player has been on this floor
    bool settled = false;           // the floor's end has been put on the week's list
    double empty_since = -1.0;      // nobody is in it since (below 0: somebody is)
  };
  struct DelveChoice {              // what the wardens have to offer a character
    std::uint64_t seed = 0;
    std::string last_place;         // not there again at once
  };
  int delve_most(const PlayerEntity& p) const;  // the deepest they may begin at
  std::vector<Session*> delve_party(Session& s);  // who would come along now, themselves first
  int delve_company(const std::vector<Session*>& party);
  DelveChoice& delve_choice(std::int64_t char_id);
  void send_delve_offers(Session& s, const NpcEntity& warden, int depth);
  Zone* add_delve_floor(DelveRun& run, const DelveWay& way, int depth, int party_level, int company);
  bool begin_delve(Session& s, const DelveWay& way, int depth);
  DelveRun* delve_open_to(const Session& s, std::uint32_t id = 0);  // one they may join: the latest, or just that one
  DelveRun* delve_run_of(const std::string& zone_id);
  void delve_join(Session& s, std::uint32_t id = 0);
  void delve_deeper(Session& s);
  void delve_leave(Session& s);
  void delve_enter(Session& s, DelveRun& run);
  void delves_tick();  // once a second
  void close_delve_floor(const std::string& zone_id);  // (nobody is in it)
  void settle_delve(DelveRun& run, const Zone& z);
  void save_delve_marks(std::vector<db::DelveMarkRecord> rows);
  void retry_delve_marks();  // those that could not be saved, as the list has them now
  // Phase 68: out of the group: no way back into what those of it (`openers`) have open.
  void delve_forsake(std::int64_t char_id, const std::set<std::int64_t>& openers);
  std::set<std::int64_t> group_ids(std::int64_t char_id) const;  // everyone in their group
  // Phase 68: why somebody of this level may not come down to its floor now ("": they may).
  std::string delve_shut_to(const DelveRun& run, std::int64_t char_id, int level);
  void load_delve_marks();
  std::int64_t delve_week() const;
  const Destination* delve_door(const std::string& zone_id) const;  // nullptr: that zone is no delve
  bool delve_command(Session& s, const Command& c);
  void gm_delve(Session& s, const Command& c);
  // Guild halls (Phase 77, game_server_halls.cpp).
  struct HallCopy {                 // a guild's hall or somebody's home, while anybody is in it (and a little longer)
    std::int64_t guild = 0;
    std::int64_t home = 0;          // Phase 86: whose home it is; 0 = it is a guild's
    int tier = 0;
    std::unique_ptr<ZoneDef> def;   // (its zone lives in here)
    std::unique_ptr<RoomPlan> plan; // Phase 86: where furniture may stand in it
    double empty_since = -1.0;      // nobody is in it since (below 0: somebody is)
  };
  int guild_places(const Guild& g) const;  // in its bank: what was bought there, and the hall's vault
  const HallCopy* hall_copy(const std::string& zone_id) const;  // nullptr: that zone is no guild's hall and nobody's home
  Destination hall_door(std::int64_t char_id) const;  // where they come out of the hall they are in
  Zone* open_hall(const Guild& g);
  void close_hall(const std::string& zone_id);  // (nobody is in it)
  void hall_enter(Session& s, const Guild& g);
  void hall_move(Session& s, const Zone& to);
  void hall_leave(Session& s);
  void halls_tick();  // once a second
  void hall_changed(const Guild& g);
  void hall_buy(Session& s, Guild& g, const std::string& what);
  void hall_doors(Session& s, Guild& g, bool open);
  void hall_crest(Session& s, Guild& g, std::uint32_t crest);
  void hall_trophy(Session& s, Guild& g, const std::string& what, std::uint32_t place);
  void send_hall_window(Session& s, const NpcEntity& steward);
  void send_hall_state(Session& s);
  bool hall_command(Session& s, const Command& c);
  void gm_hall(Session& s, const Command& c);
  // Homes, and the furniture in them and in halls (Phase 86, game_server_homes.cpp).
  static db::HomeRecord home_record(const Home& h);
  void load_homes();
  Home* home_of(std::int64_t char_id);  // nullptr: they have none
  bool may_visit(const Home& h, const Session& s) const;
  void home_friends(const Session& s);
  Zone* open_home(const Home& h);
  FurnishedRoom* room_in(const HallCopy& copy);
  void furniture_stands(const std::string& zone_id);
  void home_enter(Session& s, const Home& h);
  void home_visit(Session& s, const std::string& who);
  void home_buy(Session& s, const std::string& what);
  void home_door(Session& s, Home& h, std::uint32_t who);
  void send_home_window(Session& s, const NpcEntity& keeper);
  void send_room_state(Session& s);
  bool has_won(const PlayerEntity& p, const TrophyDef& t) const;
  void room_changed(const HallCopy& copy, const std::string& zone_id);
  Home* home_chest(Session& s, std::uint32_t uid, float reach);
  void send_home_store(Session& s, const Home& h);
  bool home_command(Session& s, const Command& c);
  void gm_home(Session& s, const Command& c);
  Zone* add_zone(const ZoneDef& def, std::uint64_t seed);
  static std::uint64_t bytes_hash(const std::vector<std::uint8_t>& b);  // never 0 (0 = nothing sent yet)
  // Raids (Phase 14, game_server_raids.cpp).
  bool raid_command(Session& s, const Command& c);
  void raid_invite(Session& s, const std::string& name);
  void raid_accept(Session& s);
  void raid_decline(Session& s);
  void raid_leave(Session& s);
  void raid_kick(Session& s, const std::string& name);
  void raid_make_leader(Session& s, const std::string& name);
  void raid_loot(Session& s, RaidLoot loot);
  void raid_disband(Session& s);
  void raid_info(Session& s);
  // Phase 15: the main assist, target marks and lockouts.
  void raid_assist(Session& s, const std::string& name);
  void raid_mark(Session& s, const Command& c);
  // Phase 20: main tanks 1..3, the puller, and targeting a main tank.
  void raid_tank(Session& s, const Command& c);
  void raid_puller(Session& s, const std::string& name);
  void target_main_tank(Session& s, const Command& c);
  // The raid member named `name` (any case), and their name as spelled; 0 if none.
  std::int64_t raid_member_named(const Raid& r, const std::string& name, std::string& spelled) const;
  // A raid member's name as spelled ("" for 0 or someone no longer in a group).
  std::string raid_member_name(std::int64_t char_id) const;
  void show_lockouts(Session& s);
  // Refreshes, tells and saves everyone a raid change touched.
  // `quiet`: members told already in their own words (a group removed): no second message.
  void raid_changed(const RaidChange& c, const std::string& message, std::int64_t except = 0, const std::vector<std::int64_t>& quiet = {});
  // After any group change: groups gone, leaders gone or offline (RaidRegistry::reconcile).
  void raids_reconcile();
  void send_raid_state(Session& s, bool force);
  void persist_raid(std::uint32_t id);
  // Restores the saved raids once the groups are back (called from load_groups).
  void load_raids();
  void raid_tick();
  // Guilds.
  void load_guilds();
  // Phase 12: groups are saved on every change and restored (members offline) at startup.
  void load_groups();
  void persist_group(std::uint32_t id);
  void guild_create(Session& s, const std::string& raw_name);
  void guild_invite(Session& s, const std::string& name);
  void guild_accept(Session& s);
  void guild_decline(Session& s);
  void guild_leave(Session& s);
  void guild_remove(Session& s, const std::string& name);
  void guild_rank(Session& s, const std::string& name, int how);  // +1 promote, -1 demote, 0 make leader
  void guild_motd(Session& s, const std::string& text);
  void guild_disband(Session& s);
  void send_guild_info(Session& s);
  void guild_dirty(std::int64_t guild_id);
  void guild_broadcast(const Guild& g, const std::string& text);
  void guild_after_character_deleted(std::int64_t char_id);
  // One change per guild at a time: answers `s` and returns true while one is being stored.
  bool guild_busy(Session& s, std::int64_t guild_id);
  db::DbStatus end_guild(db::Repository& repo, std::int64_t guild_id);  // DB thread
  // Stores a guild change, then applies it in memory (and announces it) only once it is saved.
  // `failed` (optional) runs instead of `apply` when the write is refused.
  void guild_write(std::int64_t guild_id, net::PeerId actor, std::function<db::DbStatus(db::Repository&)> write, std::function<void()> apply,
                   std::function<void()> failed = {});
  void set_guild_tag(Session& s, const std::string& tag);
  // Phase 70: the guild bank (game_server_guild_bank.cpp).
  bool guild_bank_holds(const Guild& g) const;  // anything that would be lost with the guild
  // Their guild, if they stand at a banker, their rank may do this, and nothing about the guild is being stored; else
  // nullptr, and they are told why.
  Guild* guild_bank_for(Session& s, Zone& z, GuildPerm perm);
  // Phase 71: the same, for what only the guild's leader does (buying room, setting limits).
  Guild* guild_bank_led_by(Session& s, Zone& z);
  void guild_bank_changed(Session& s, Guild& g);  // stores it with the character, and shows it to those looking
  void send_guild_bank(Session& s);
  // Friends, ignore, channels, /who.
  // mode: +1 add only, -1 remove only, 0 toggle.
  void friend_toggle(Session& s, const std::string& raw, int mode);
  void ignore_toggle(Session& s, const std::string& raw, int mode);
  // `name` is in the world and does not ignore `viewer` (otherwise they look offline to them).
  bool friend_visible(const Session& viewer, const std::string& name);
  void channel_toggle(Session& s, const Command& c);
  void send_friends(Session& s);
  void notify_friends(const Session& s, bool online);
  void who(Session& s, const Command& c);
  void assist(Session& s, const Command& c);

  // --- Phase 7: game masters (game_server_admin.cpp)
  void gm_command(Session& s, const Command& c);
  void audit(const Session& s, const std::string& command, const std::string& target, const std::string& detail);
  void audit_as(const std::string& account, const std::string& character, const std::string& command, const std::string& target,
                const std::string& detail);
  void gm_restrict(Session& s, const Command& c, bool ban, bool lift);

  void complete_login(Session& s, const db::AccountRecord& account);
  // --- Phase 8: reconnects. A lingering character is reclaimed by its account's next EnterWorld for it,
  // and leaves the world (saved, like a logout) when its timer runs out or another of the account's
  // characters is chosen.
  bool start_linger(Session& s);
  // The message of the day and population, for the login screen (after every HelloResult).
  void send_server_status(const Session& s);
  Session* lingering_for_account(std::int64_t account_id);
  void end_linger(net::PeerId peer);
  void expire_lingers();
  void expire_logins();  // drops connections still not logged in after cfg.login_timeout_seconds
  void reclaim(Session& s, Session& old);
  void request_char_list(Session& s);
  void on_enter_world(net::PeerId peer, const std::optional<db::CharacterRecord>& rec);
  // Builds what a zone needs to place a character from its stored (or snapshotted) record. `from_storage`: the
  // character was offline since rec.last_saved (a login), so recast timers lose that time; a zone change passes
  // false (the player never left, and their timers are exactly as snapshotted).
  ZonePlayerInit init_from_record(net::PeerId peer, const db::CharacterRecord& rec, bool from_storage) const;
  void send_enter_result(Session& s, Zone& zone, const PlayerEntity& p, bool zone_change);
  // Phase 24: the world's clock and weather (game_server_world.cpp). game_now: game minutes since the world
  // began; zone_weather: what the zone has now (a GM's override, else its climate's, else none), as last
  // told to its players once known; world_time_tick (once a second) tells a zone's players when its weather
  // changes and everyone at each game hour.
  std::int64_t game_now() const;
  Weather zone_weather(const ZoneDef& zd, std::int64_t total) const;
  void send_world_time(const Session& s, const ZoneDef& zd, std::int64_t total, bool fade);
  void world_time_tick();
  void time_command(Session& s);
  void gm_time(Session& s, const Command& c);
  void gm_weather(Session& s, const Command& c);
  // Zones (Phase 6): loaded on demand, unloaded when empty for cfg.zone_idle_seconds.
  Zone* ensure_zone(const std::string& id);
  void unload_idle_zones();
  // Moves every player the zones asked to move (zone lines, travel, portals, cross-zone respawns).
  void process_transfers();
  void transfer(Session& s, Zone& from, const ZoneTransfer& t);
  void leave_world(Session& s);
  void autosave();
  void load_corpses();
  void load_auctions();
  // The one save path for in-world characters and the auction board: every dirty character (all of them
  // with `all`), every character whose last save failed, and every listing changed since, in one
  // transaction. A failed batch is retried (from current state) with the next flush, so related changes
  // (both sides of a trade, a listing and its seller) are never stored apart.
  // Phase 18: corpse writes (a death, a corpse looted, a resurrection, a decay) go in the same transaction.
  void flush_item_saves(bool all = false, std::vector<db::CorpseRecord> corpse_up = {}, std::vector<std::int64_t> corpse_del = {});
  void mark_dirty(const Session& s);
  // DB thread: commit a batch together with whatever failed before (carry_); on failure the whole merged
  // batch becomes the new carry. Returns true when everything is stored.
  bool commit_with_carry(db::Repository& repo, std::vector<db::CharacterRecord> chars, std::vector<db::AuctionRecord> up,
                         const std::vector<std::int64_t>& del, std::vector<db::CorpseRecord> corpse_up = {},
                         const std::vector<std::int64_t>& corpse_del = {}, std::vector<db::GuildBankRecord> banks = {},
                         std::vector<db::HomeRecord> homes = {});
  // Auctions: collect what sold or expired for this seller, then show the board.
  void collect_auctions(Session& s, Zone& z);
  void send_auction_page(Session& s, const AuctionQuery& q);
  void expire_auctions();
  std::optional<db::CharacterRecord> snapshot_in_world(const Session& s);
  Session* session_of_char(std::int64_t char_id);
  // A held-tighter gate for item intents (their own rate bucket).
  Zone* item_action(Session& s, const char* what);
  // Gate for in-world intents: state check (violation if wrong) plus a soft rate limit.
  Zone* world_action(Session& s, const char* what);

  db::CharacterRecord snapshot(const Session& s, const PlayerEntity& p) const;
  db::CorpseRecord corpse_record(const std::string& zone_id, const CorpseEntity& c, const Zone& zone) const;
  void save_soon(const PlayerEntity& p);

  void violation(Session& s, const char* reason);
  void kick(Session& s, const std::string& reason);
  void close_silently(Session& s);
  void process_closes();
  Session* find_session(net::PeerId peer);
  Zone* zone_for(const Session& s);
  Zone* zone_of_player(const PlayerEntity& p, std::string* zone_id = nullptr);

  template <class M>
  void send(net::PeerId peer, const M& msg) {
    proto::encode_packet_into(msg, send_buf_);
    transport_.send(peer, M::kChannel, send_buf_, M::kChannel == proto::kChannelReliable);
  }

  // ZoneSink
  void zone_send(const PlayerEntity& to, std::uint8_t channel, std::span<const std::uint8_t> packet) override;
  bool zone_hears(const PlayerEntity& to, std::uint8_t channel) const override;
  bool zone_ignores(const PlayerEntity& to, const PlayerEntity& from) const override;
  void zone_correction(const PlayerEntity& to, const char* reason) override;
  void zone_violation(const PlayerEntity& who, const char* reason) override;
  void zone_player_died(const PlayerEntity& p, const CorpseEntity& corpse) override;
  void zone_corpse_looted(const CorpseEntity& corpse, const PlayerEntity& looter) override;
  void zone_corpse_removed(const CorpseEntity& corpse) override;
  std::vector<std::string> zone_bodies_of(std::int64_t char_id) const override;
  void zone_character_changed(const PlayerEntity& p) override;
  void zone_corpse_resurrected(const CorpseEntity& corpse, const PlayerEntity& owner) override;
  void zone_trade_completed(const PlayerEntity& a, const PlayerEntity& b) override;
  void zone_items_awarded(const PlayerEntity& p) override;
  void zone_mob_died(const std::string& zone, EntityId mob) override;
  void zone_hall_exit(const PlayerEntity& p) override;
  void zone_trophy_won(const PlayerEntity& p, const TrophyDef& t) override;

  const Config& cfg_;
  const Content& content_;
  net::Transport& transport_;
  db::DbWorker& db_;
  auth::TicketStore& tickets_;
  std::uint16_t login_port_;
  std::string cert_pem_;

  double now_ = 0.0;
  std::int64_t wall_offset_ = 0;  // advance_wall_clock
  std::optional<std::int64_t> frozen_unix_;  // freeze_world_clock
  // Phase 24: a GM's shift of the clock (game minutes), forced weather by zone id, the weather each loaded
  // zone's players were last told, the game hour last announced, and a GM change waiting to be told.
  std::int64_t clock_offset_minutes_ = 0;
  std::unordered_map<std::string, Weather> weather_override_;
  std::unordered_map<std::string, Weather> zone_weather_;
  std::int64_t clock_hour_ = -1;
  bool clock_dirty_ = false;
  std::uint32_t tick_ = 0;
  std::uint32_t autosave_every_ticks_;
  float dt_;
  std::unordered_map<net::PeerId, Session> sessions_;
  std::unordered_map<std::int64_t, net::PeerId> online_accounts_;
  std::unordered_map<std::string, std::unique_ptr<ZoneDef>> delve_defs_;  // Phase 66: a floor's zone lives in here (before zones_: it outlives them)
  std::unordered_map<std::string, HallCopy> hall_copies_;  // Phase 77: likewise, by its zone's id
  std::unordered_map<std::int64_t, Destination> hall_from_;  // where each character went into a hall
  std::unordered_map<std::string, std::unique_ptr<Zone>> zones_;
  std::unordered_map<std::string, std::uint32_t> zone_empty_since_;  // zone id -> tick it was last seen busy
  std::unordered_map<std::string, std::vector<CorpseInit>> parked_corpses_;  // corpses in zones not loaded
  std::vector<net::PeerId> pending_close_;
  proto::CreateOptions create_options_;
  AuctionHouse auctions_;
  bool auctions_loaded_ = false;
  std::unordered_map<std::int64_t, Home> homes_;  // Phase 86: everybody's, by character
  std::set<std::int64_t> pending_homes_;          // ... changed since the last flush
  bool homes_loaded_ = false;
  bool homes_loading_ = false;
  std::uint32_t home_retry_tick_ = 0;
  std::set<std::int64_t> pending_banks_;     // Phase 70: guilds whose bank changed since the last flush
  std::set<std::int64_t> pending_auctions_;  // listing ids changed since the last flush (game thread)
  bool retry_saves_ = false;                  // a save batch failed: flush again even with nothing new (game thread)
  bool shutting_down_ = false;                // Phase 18: no new connections or packets, and no lingering
  std::size_t pending_rereads_ = 0;           // Phase 18: login account re-reads on the DB worker
  std::set<net::PeerId> char_list_retry_;     // Phase 19: character lists to read again (the last read failed)
  static constexpr std::size_t kMaxPendingRereads = 256;
  std::uint32_t auction_retry_tick_ = 0;      // a failed board load is retried at this tick
  bool corpses_loaded_ = false;               // Phase 19: stored corpses are in the world (it opens then)
  bool corpses_loading_ = false;
  std::uint32_t corpse_retry_tick_ = 0;       // a failed corpse load is retried at this tick
  bool auctions_loading_ = false;
  // Writes that failed and must go out with the next transaction, newest per character and listing.
  // Touched only by DB jobs, which run one at a time and in order.
  struct SaveCarry {
    std::map<std::int64_t, db::CharacterRecord> chars;
    std::map<std::int64_t, db::AuctionRecord> up;
    std::set<std::int64_t> del;
    std::map<std::int64_t, db::CorpseRecord> corpse_up;  // Phase 18: newest per corpse
    std::set<std::int64_t> corpse_del;
    std::map<std::int64_t, db::GuildBankRecord> banks;  // Phase 70: newest per guild
    std::map<std::int64_t, db::HomeRecord> homes;       // Phase 86: newest per character
    bool empty() const { return chars.empty() && up.empty() && del.empty() && corpse_up.empty() && corpse_del.empty() && banks.empty() && homes.empty(); }
  };
  SaveCarry carry_;
  std::vector<std::uint8_t> send_buf_;

  // Phase 7
  GroupRegistry groups_;
  GuildRegistry guilds_;
  bool groups_loaded_ = false;
  bool groups_loading_ = false;
  std::uint32_t group_retry_tick_ = 0;
  bool guilds_loaded_ = false;
  bool guilds_loading_ = false;
  std::uint32_t guild_retry_tick_ = 0;
  std::set<std::int64_t> dirty_guilds_;  // rosters to re-send with the next social tick
  std::set<std::uint32_t> group_write_failed_;  // Phase 12: group saves to retry (their latest state)
  RaidRegistry raids_;                          // Phase 14
  BoardRegistry board_;                         // Phase 64
  std::uint64_t board_seen_version_ = 0;        // as last shown to those with the board open
  double board_refresh_at_ = 0.0;
  std::unordered_map<std::uint32_t, std::int64_t> board_popups_;  // asks someone was shown a popup of -> who
  struct BoardAsked {
    double until = 0.0;
    int times = 0;
  };
  std::map<std::pair<std::int64_t, std::uint32_t>, BoardAsked> board_asked_;  // Phase 68: who asked at which notice, and how often lately
  std::unordered_map<std::int64_t, double> board_told_;  // who posted lately -> when their next notice is told to others
  struct HeraldTurn {
    double next_at = 0.0;
    std::uint32_t last = 0;   // the notice cried last
    std::uint32_t cried = 0;
  };
  std::unordered_map<std::string, HeraldTurn> heralds_;  // by zone
  // Phase 65: the world event that is on (nullptr = none; one at a time), as last seen, and what comes after it.
  EventDirector events_{content_.events.rules};
  const EventDef* event_ = nullptr;
  EventPhase event_phase_ = EventPhase::None;
  bool events_awake_ = false;
  Rng event_rng_;
  std::unordered_map<std::string, double> event_cry_at_;  // by zone: when its herald next calls for help
  // Phase 66: the delves that are open, by their zones' ids; what is on offer to whom; and the weeks' lists.
  std::vector<std::unique_ptr<DelveRun>> delves_;
  std::uint32_t next_delve_ = 1;
  std::unordered_map<std::int64_t, DelveChoice> delve_choices_;
  DelveList delve_list_;
  DelveList delve_solo_;  // Phase 76: of those who went alone
  std::set<std::tuple<std::int64_t, std::int64_t, bool>> delve_marks_failed_;  // Phase 68: week, character and which list: not saved yet
  bool delve_marks_loaded_ = false;
  bool delve_marks_loading_ = false;
  std::uint32_t delve_marks_retry_tick_ = 0;
  RaidEvictTable raid_evict_due_;               // Phase 17: outlives the raid dungeons that unload
  std::set<std::uint32_t> raid_write_failed_;   // raid saves to retry (their latest state)
  // Raids are restored after the groups; until then nobody may form one (a new raid could take a saved id).
  bool raids_loaded_ = false;
  bool raids_loading_ = false;
  std::uint32_t raid_retry_tick_ = 0;
  std::set<std::int64_t> guild_busy_;    // guilds with a change being stored
  std::set<std::int64_t> guild_promote_pending_;  // Phase 18: leaderless guilds waiting for that change
  void guild_promote_if_leaderless(std::int64_t gid);
  std::unique_ptr<ChatFilter> filter_;
  std::unordered_map<std::int64_t, net::PeerId> online_chars_;  // in-world character -> session
  std::unordered_map<std::string, std::int64_t> online_names_;  // lower-case name -> in-world character
  std::uint32_t next_social_tick_ = 0;

  // Phase 8
  std::vector<std::string> start_zones_;  // cfg.start_zone, split on commas
  std::set<net::PeerId> lingering_;        // sessions whose characters linger in the world
  TickPhases unloaded_phases_{};           // phase time of zones since unloaded
};

}  // namespace ef::game
