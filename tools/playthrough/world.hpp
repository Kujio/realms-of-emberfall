// Phase 82: the world the robot player plays in: the real GameServer with a database in memory, no network and a clock that
// runs as fast as the machine allows. The robot's messages go in through GameServer::on_packet, as they come off the
// wire, and what the server sends back is kept for it to read.
#pragma once

#include <cstdint>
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
  World(const game::Content& content, std::uint64_t seed);

  // One tick of the server (1/20 s of the game's time).
  void tick();
  double now() const { return now_; }  // seconds since it began
  std::uint32_t ticks() const { return ticks_; }

  template <class M>
  void send(const M& m) {
    proto::encode_packet_into(m, out_);
    server_->on_packet(kPeer, M::kChannel, out_);
  }

  // Signs up, makes a character and leaves it at the character list. Its id, or 0 with `why`.
  std::int64_t make_character(const std::string& name, const std::string& race, const std::string& class_id, const std::string& city, std::string& why);
  // The character as saved, and saving it, between making it and entering the world with it (a quest tried on its own).
  std::optional<db::CharacterRecord> load(std::int64_t char_id) { return repo_->load_character(account_, char_id); }
  bool save(const db::CharacterRecord& rec) { return repo_->save_characters({rec}) == db::DbStatus::Ok; }

  game::GameServer& server() { return *server_; }
  const game::Content& content() const { return content_; }
  // What has come for the player since they last looked (snapshots, spawns and other things for the eye are left out).
  std::vector<std::vector<std::uint8_t>> take_mail();
  bool cut_off() const { return cut_off_; }  // the server has hung up on the player

  void send(net::PeerId peer, std::uint8_t channel, std::span<const std::uint8_t> data, bool reliable) override;
  void disconnect_later(net::PeerId peer) override;
  void enable_encryption(net::PeerId, const net::SessionKey&) override {}

 private:
  static constexpr net::PeerId kPeer = 1;
  static constexpr double kStep = 0.05;

  const game::Content& content_;
  Config cfg_;
  db::Repository* repo_ = nullptr;  // (the worker's)
  std::unique_ptr<db::DbWorker> db_;
  auth::TicketStore tickets_;
  std::unique_ptr<auth::AuthService> auth_;
  std::unique_ptr<game::GameServer> server_;
  std::int64_t account_ = 0;
  void set_clocks();

  double now_ = 0.0;
  std::int64_t clock_offset_ = 0;  // from the clock outside to the game's calendar
  std::uint32_t ticks_ = 0;
  std::vector<std::uint8_t> out_;
  std::vector<std::vector<std::uint8_t>> mail_;
  bool cut_off_ = false;
};

}  // namespace ef::playthrough
