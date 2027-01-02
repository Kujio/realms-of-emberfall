// Phase 85: a raid of robots. Two groups or more of them, each a character of its own with its own line to the server, form a
// raid and clear a raid dungeon together, room by room, to its boss: tanks hold what comes, healers keep them up, one puts
// the surplus to sleep, and the rest bring down whatever the first tank is at. They act by the client's messages alone, and
// talk to each other as a raid does over voice chat (who takes which, whom somebody is healing already).
#pragma once

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "kit.hpp"
#include "world.hpp"

namespace ef::playthrough {

enum class Gear : std::uint8_t {
  Shop,  // what anybody can buy or make: common and uncommon
  Rare,  // ... and rare things, and what the dungeons of a group give
  Raid,  // ... and what the raids give
};

struct RaidOptions {
  std::string zone;
  int size = 12;
  int level = 60;
  Gear gear = Gear::Rare;
  double hours = 4.0;  // of the game's time, at most
  std::uint64_t seed = 1;
  bool talkative = false;
  bool only_boss = false;  // nothing in their way but the bosses (to try those alone, without an hour of clearing first)
  float clumsy = 0.0f;  // how often one of them does not do what a strike asks for
};

// One fight with a named creature.
struct BossFight {
  std::string mob;
  double at = 0.0;       // when it began
  double seconds = 0.0;  // and how long it took
  bool won = false;
  float left = 1.0f;     // the share of its health it still had at the end
  int deaths = 0;
  std::map<std::string, std::int64_t> damage;  // who did how much of it, by name and class
};

struct RaidStory {
  std::string zone, why;  // (why it ended, if the last boss did not fall)
  int size = 0, level = 0;
  bool done = false;
  double seconds = 0.0;
  int rooms = 0, cleared = 0, kills = 0, deaths = 0;
  std::vector<BossFight> bosses;
  int most_worn = 0;                     // how often what wears a tank down lay on one at the most
  std::map<std::string, int> killed_by;  // creature, or the strike of one -> how many of them
  std::map<std::string, int> notes;
};

// The classes of a raid that size: every six of them a group that could stand alone.
std::vector<std::string> raid_classes(int size);
RaidStory play_raid(const game::Content& c, const RaidOptions& opt);
nlohmann::json to_json(const RaidStory& s);

class Raiders {
 public:
  Raiders(World& w, RaidStory& story, const RaidOptions& opt);
  bool muster(std::string& why);  // makes them all, brings them in and forms the raid
  void step();                    // one tick
  bool over() const { return over_; }
  void give_up(const std::string& why) { end_boss(false), story_.why = why; }

 private:
  enum class Role : std::uint8_t { Tank, Healer, Melee, Caster };
  struct Raider {
    net::PeerId peer = 0;
    std::int64_t char_id = 0;
    std::string name, class_id;
    Role role = Role::Melee;
    int group = 0;
    game::EntityId id = 0;
    const PlayerEntity* me = nullptr;
    Kit kit;
    std::vector<const AbilityDef*> set;  // what is to be in the gems in a fight
    double kit_at = -100.0;
    std::uint32_t seq = 0;
    float yaw = 0.0f;
    bool walking = false;
    game::Vec3 goal;
    float within = 1.0f;
    std::vector<game::Vec3> path;
    std::size_t path_at = 0;
    game::Vec3 planned_for;
    double planned_at = -100.0;
    game::Vec3 watched;
    double watched_at = 0.0;
    int stuck = 0;
    double sidestep_until = 0.0;
    double blind_until = 0.0;
    bool pinned = false;  // stands where it has to for now
    double coming = -1.0;  // when it last had to walk to cast something
    std::map<std::string, double> tried;  // things not to do again before then
    game::EntityId own = 0;               // the creature a tank has taken on
    std::size_t song = 0;
    double song_at = 0.0;
    bool counted = false;                 // (this death of theirs)
    std::string refused;
  };
  enum class Phase : std::uint8_t { Gather, Advance, Pull, Fight };

  // --- raid.cpp: the raid as a whole, mail and walking
  void look();
  void direct();
  void note_damage();
  void read_mail(Raider& r);
  void drive(Raider& r);
  bool go(Raider& r, const game::Vec3& to, float within);
  void halt(Raider& r);
  void face(Raider& r, const game::Vec3& at);
  bool sees(const Raider& r, const game::Vec3& at) const;
  void say(const std::string& what);
  void begin_boss(const game::MobEntity& m);
  void end_boss(bool won);
  Raider* first_tank();
  const Raider* by_id(game::EntityId id) const;
  double now() const { return world_.now(); }
  template <class M>
  void send(Raider& r, const M& m) {
    world_.send(m, r.peer);
  }

  // --- raid_fight.cpp
  void think(Raider& r);
  void learn_set(Raider& r);
  void between(Raider& r);  // no fight: heals, raises, blesses, rests, and keeps up with the rest
  void tank(Raider& r);
  void heal(Raider& r);
  void melee(Raider& r);
  void caster(Raider& r);
  bool dodge(Raider& r);
  bool slips(const Raider& r, std::uint32_t strike) const;
  bool gather(Raider& r, const game::MobEntity& m, const game::MobSpecial& s);  // into what is to be stood in
  int worn(const Raider& r) const;
  bool sleep_one(Raider& r);
  bool mend(Raider& r, bool fighting);
  bool raise(Raider& r);
  bool bless(Raider& r);
  void sing(Raider& r, const game::MobEntity* at);
  void hit(Raider& r, const game::MobEntity& m);  // hand to hand, with all they can press
  bool burn(Raider& r, const game::MobEntity& m);  // spells at it
  bool save_self(Raider& r);
  bool ready(const Raider& r, const AbilityDef& a) const;
  int gem_of(const Raider& r, const AbilityDef& a) const;
  bool have_gem(Raider& r, const AbilityDef& a);  // in the last gem, if it is in none: false until it is there
  bool cast(Raider& r, const AbilityDef* a, game::EntityId target);
  bool press(Raider& r, const AbilityDef* a, game::EntityId target);
  void aim(Raider& r, game::EntityId id);
  void swing(Raider& r, bool on);
  void send_pet(Raider& r, game::EntityId at);
  bool held_back(const Raider& r, const game::MobEntity& m) const;  // so as not to draw it off its tank
  int on_the_way(game::EntityId to) const;  // healing that is being cast at them
  const game::MobEntity* mob(game::EntityId id) const { return id != 0 ? zone_->find_mob(id) : nullptr; }
  bool is_tank(game::EntityId id) const;

  World& world_;
  const Content& content_;
  RaidStory& story_;
  RaidOptions opt_;
  game::Zone* zone_ = nullptr;
  std::vector<Raider> who_;
  bool over_ = false;

  Phase phase_ = Phase::Gather;
  double phase_since_ = 0.0;
  std::vector<int> way_;     // the rooms they mean to go through
  std::size_t at_room_ = 0;
  game::Vec3 camp_;          // where they stand and wait for what is being brought to them
  game::EntityId prey_ = 0;  // what is being brought
  game::EntityId kill_ = 0;  // what everybody is at
  std::vector<const game::MobEntity*> foes_;  // whatever is fighting them
  std::map<std::uint32_t, std::pair<std::string, int>> asked_;  // strikes to be stood in: what they are called, and the kind
  std::set<game::EntityId> down_;
  std::uint32_t sent_for_ = 0;                     // the strike whose marks they were last sent to ...
  std::map<game::EntityId, std::size_t> sent_;     // ... and who to which
  double quiet_since_ = 0.0;
  std::size_t boss_ = SIZE_MAX;  // in story_.bosses, of the named one they are at
  game::EntityId boss_id_ = 0;
  std::vector<std::pair<std::size_t, game::EntityId>> bound_;  // and those who fall together with it: where in story_.bosses, and who
  std::set<game::EntityId> counted_kills_;
  std::map<std::string, double> said_;
};

}  // namespace ef::playthrough
