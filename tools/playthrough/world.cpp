#include "world.hpp"

#include <ctime>
#include <stdexcept>

namespace ef::playthrough {

namespace {

// A Monday morning: day and night, and the days' bounties, run on from here with the robot's own time.
constexpr std::int64_t kBegins = 1767600000;

template <class M>
std::optional<M> last_of(const std::vector<std::vector<std::uint8_t>>& mail) {
  std::optional<M> out;
  for (const auto& data : mail)
    if (M m; proto::decode_packet(data, m)) out = std::move(m);
  return out;
}

bool for_the_eye(std::uint16_t id) {
  switch (static_cast<proto::MsgId>(id)) {
    case proto::MsgId::Snapshot:
    case proto::MsgId::EntitySpawn:
    case proto::MsgId::EntityDespawn:
      return true;
    default:
      return false;
  }
}

}  // namespace

World::World(const game::Content& content, std::uint64_t seed, std::uint32_t players) : content_(content) {
  if (!auth::init_crypto()) throw std::runtime_error("no crypto");
  cfg_.rng_seed = seed == 0 ? 1 : seed;
  cfg_.max_players = players;
  cfg_.start_zone = "";  // the real cities
  auto repo = std::make_unique<db::SqliteRepository>(":memory:");
  repo_ = repo.get();
  db_ = std::make_unique<db::DbWorker>(std::move(repo), db::DbWorker::Mode::Inline);
  auth_ = std::make_unique<auth::AuthService>(*db_, tickets_, auth::PasswordParams::minimum());
  server_ = std::make_unique<game::GameServer>(cfg_, content_, *this, *db_, tickets_, std::uint16_t{7779}, "robot");
  set_clocks();
}

// Both the world's clock and the calendar the bounties go by follow the game's time from the same day on, whatever day it
// is outside: or a run would not come out the same tomorrow.
void World::set_clocks() {
  const std::int64_t want = kBegins + static_cast<std::int64_t>(now_);
  const std::int64_t off = want - static_cast<std::int64_t>(std::time(nullptr));
  server_->advance_wall_clock(off - clock_offset_);
  clock_offset_ = off;
  server_->freeze_world_clock(want - off);  // (the offset is added to it)
}

void World::tick() {
  ++ticks_;
  now_ = ticks_ * kStep;
  if (ticks_ % 20 == 0) set_clocks();
  server_->set_time(now_);
  server_->tick();
}

std::int64_t World::make_character(const std::string& name, const std::string& race, const std::string& class_id, const std::string& city, std::string& why, net::PeerId peer) {
  Line& line = lines_[peer];
  const std::string ip = "127.0.0." + std::to_string(peer), user = peer == kPeer ? "robot" : "robot" + std::to_string(peer);
  server_->on_connect(peer, ip + ":1");
  send(proto::Hello{proto::kProtocolVersion, "robot"}, peer);
  const auto hello = last_of<proto::HelloResult>(line.mail);
  if (!hello || !hello->ok) return why = "no greeting", 0;
  const auto in = auth_->authenticate({user, "robot-password", true, hello->session_nonce, ip}, std::chrono::seconds(5));
  if (!in.ok) return why = "no account", 0;
  send(proto::TicketLogin{in.ticket}, peer);
  tick();
  send(proto::CharCreate{name, race, class_id, city, 0, 0}, peer);
  tick();
  const auto made = last_of<proto::CharCreateResult>(line.mail);
  line.mail.clear();
  if (!made || !made->ok) return why = made ? made->message : "no answer", 0;
  const auto account = repo_->find_account_by_character(name);
  if (!account) return why = "the account is gone", 0;
  line.account = account->id;
  return static_cast<std::int64_t>(made->character.id);
}

std::vector<std::vector<std::uint8_t>> World::take_mail(net::PeerId peer) {
  std::vector<std::vector<std::uint8_t>> out;
  out.swap(lines_[peer].mail);
  return out;
}

void World::send(net::PeerId peer, std::uint8_t, std::span<const std::uint8_t> data, bool) {
  std::uint16_t id = 0;
  const auto line = lines_.find(peer);
  if (line == lines_.end() || !proto::peek_id(data, id) || for_the_eye(id)) return;
  line->second.mail.emplace_back(data.begin(), data.end());
}

void World::disconnect_later(net::PeerId peer) {
  if (const auto line = lines_.find(peer); line != lines_.end()) line->second.cut_off = true;
}

}  // namespace ef::playthrough
