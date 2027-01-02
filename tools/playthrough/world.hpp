// Phase 82: the world the robot player plays in: the real GameServer with a database in memory, no network and a clock that
// runs as fast as the machine allows. The robot's messages go in through GameServer::on_packet, as they come off the
// wire, and what the server sends back is kept for it to read.
// Phase 85: a whole raid of robots may play in it, each on a line of its own.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "auth/auth_service.hpp"
#include "db/sqlite_repository.hpp"
#include "game/game_server.hpp"

namespace ef::playthrough {

class World final : public net::Transport {
 public:
  static constexpr net::PeerId kPeer = 1;  // the line of one who plays alone

  World(const game::Content& content, std::uint64_t seed, std::uint32_t players = 8);

  // One tick of the server (1/20 s of the game's time).
  void tick();
  double now() const { return now_; }  // seconds since it began
  std::uint32_t ticks() const { return ticks_; }

  template <class M>
  void send(const M& m, net::PeerId peer = kPeer) {
    proto::encode_packet_into(m, out_);
    server_->on_packet(peer, M::kChannel, out_);
  }

  // Signs up, makes a character and leaves it at the character list. Its id, or 0 with `why`.
  std::int64_t make_character(const std::string& name, const std::string& race, const std::string& class_id, const std::string& city, std::string& why, net::PeerId peer = kPeer);
  // The character as saved, and saving it, between making it and entering the world with it (a quest tried on its own).
  std::optional<db::CharacterRecord> load(std::int64_t char_id, net::PeerId peer = kPeer) { return repo_->load_character(lines_[peer].account, char_id); }
  bool save(const db::CharacterRecord& rec) { return repo_->save_characters({rec}) == db::DbStatus::Ok; }

  game::GameServer& server() { return *server_; }
  const game::Content& content() const { return content_; }
  // What has come for the player since they last looked (snapshots, spawns and other things for the eye are left out).
  std::vector<std::vector<std::uint8_t>> take_mail(net::PeerId peer = kPeer);
  bool cut_off(net::PeerId peer = kPeer) const { return lines_.at(peer).cut_off; }  // the server has hung up on the player

  void send(net::PeerId peer, std::uint8_t channel, std::span<const std::uint8_t> data, bool reliable) override;
  void disconnect_later(net::PeerId peer) override;
  void enable_encryption(net::PeerId, const net::SessionKey&) override {}

 private:
  static constexpr double kStep = 0.05;
  struct Line {
    std::int64_t account = 0;
    std::vector<std::vector<std::uint8_t>> mail;
    bool cut_off = false;
  };

  const game::Content& content_;
  Config cfg_;
  db::Repository* repo_ = nullptr;  // (the worker's)
  std::unique_ptr<db::DbWorker> db_;
  auth::TicketStore tickets_;
  std::unique_ptr<auth::AuthService> auth_;
  std::unique_ptr<game::GameServer> server_;
  std::map<net::PeerId, Line> lines_{{kPeer, {}}};
  void set_clocks();

  double now_ = 0.0;
  std::int64_t clock_offset_ = 0;  // from the clock outside to the game's calendar
  std::uint32_t ticks_ = 0;
  std::vector<std::uint8_t> out_;
};

}  // namespace ef::playthrough
