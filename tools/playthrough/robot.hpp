// Phase 82: the robot player. It does what a newcomer does who follows the game's own guide: takes the quests it is
// pointed to, walks there, fights, rests, loots, wears what is better, learns its spells, hires company, and hands in. It
// acts by the client's messages alone. What it may look at besides is what a player has on screen: its own character, the
// creatures about it, and the content everybody has a copy of (where a zone's ways lead, what a spell does).
#pragma once

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "kit.hpp"
#include "world.hpp"

namespace ef::playthrough {

using game::EntityId;
using game::MobEntity;
using game::NpcDef;
using game::QuestDef;
using game::QuestStepDef;
using game::Vec3;
using game::Zone;
using game::ZoneDef;

struct QuestStory {
  int level_taken = 0;
  int level_done = 0;
  double taken = 0.0;
  double done = -1.0;    // when it was handed in (-1: it was not)
  double busy = 0.0;     // seconds the robot was at it
  double walked = 0.0;   // ... and of those on its feet towards something
  int deaths = 0;
  int set_aside = 0;     // how often it was put off (no headway, or too many deaths)
  bool company = false;  // done with hired companions
  std::string stuck;     // given up, and at what
};

struct Death {
  int level = 0;
  std::string zone, by, quest;
  int by_level = 0;
  int at_once = 0;  // how many were at them
};

// What the robot has to tell.
struct Story {
  std::string class_id, race, city;
  std::vector<std::pair<int, double>> levels;  // each level and when it was reached
  std::map<std::string, QuestStory> quests;
  std::vector<Death> deaths;
  std::map<std::string, double> spent;  // seconds by what it was doing
  std::map<int, double> idle;           // level -> seconds with no quest to go on with
  std::map<std::string, int> notes;     // what it stumbled over, and how often
  std::uint64_t coin = 0;
  double seconds = 0.0;
  bool cut_off = false;
};

class Robot {
 public:
  Robot(World& world, Story& story, bool talkative, bool hears = false);
  // Into the world with a character that is at the character list.
  bool enter(std::int64_t char_id);
  // One tick: reads its mail, makes up its mind (a few times a second) and takes a step.
  void step();
  const PlayerEntity* me();
  // Only this quest (and what has to come before it) is of any interest.
  void only(const std::string& quest_id) { only_ = quest_id; }
  double now() const { return world_.now(); }

 private:
  struct Spot {
    float x = 0.0f, z = 0.0f, radius = 6.0f;
  };

  // --- robot.cpp: mail, walking, staying alive, belongings
  void read_mail();
  void think();
  void drive();
  bool go(const Vec3& to, float within);  // true once there
  void look_out();                        // who had better be given a wide berth
  bool near_danger(const Vec3& a, const Vec3& b) const;
  void plan();                            // the way to the goal, round those, and through no gate that is not meant
  bool flee(const std::vector<const MobEntity*>& all);
  bool go_zone(const std::string& zone);  // true once there
  const game::ZoneLineDef* way_to(const std::string& zone, int* steps = nullptr);
  int zones_off(const std::string& zone);
  void halt();
  void face(const Vec3& at);
  void when_dead();
  bool fetch_body();
  bool rest();
  bool keep_up();     // pet, blessings, gems
  bool no_room_ = false;  // somebody had something for them, and their pack was full
  int room() const;
  bool archer() const;  // (has abilities that take a bow)
  bool asks_for(const std::string& item) const;  // some quest of theirs does
  bool shoots() const;
  int arrows() const;  // places free in the pack and its bags
  bool tidy();
  game::SlotCode spare_bag() const;
  bool belongings();  // wear, scribe
  bool loot();
  bool sell_off(bool now_that_we_are_here);
  bool learn_spells();
  bool buy_scroll(const std::string& spell);
  void note(const std::string& what);
  void say(const std::string& what);
  void pause(double seconds) { pause_until_ = now() + seconds; }
  void doing(const char* what) { doing_ = what; }
  std::vector<const AbilityDef*> wanted();

  template <class M>
  void send(const M& m) {
    world_.send(m);
  }
  // Sends and reads the answer, if one of that kind comes at once.
  template <class R, class M>
  std::optional<R> ask(const M& m) {
    read_mail();
    world_.send(m);
    std::optional<R> out;
    for (auto& data : world_.take_mail()) {
      if (R r; proto::decode_packet(data, r)) out = std::move(r);
      else open(data);
    }
    return out;
  }
  void open(const std::vector<std::uint8_t>& data);

  // --- robot_fight.cpp
  std::vector<const MobEntity*> foes();
  std::vector<EntityId> mates();  // hired companions and their own servant
  bool fight();
  bool feat_play(const MobEntity& m, const std::vector<const MobEntity*>& all);
  void attack(const MobEntity& m, bool gently);
  bool look_after();                                            // heals who needs it
  bool cast(const AbilityDef* a, EntityId target, float slack = 1.0f);
  bool press(const AbilityDef* a, EntityId target);
  bool ready(const AbilityDef& a);
  int gem_of(const AbilityDef& a);
  void aim(EntityId id);
  void swing(bool on);
  void send_mates(EntityId at);
  bool dodge(const std::vector<const MobEntity*>& all);
  bool has_ill(const MobEntity& m, const AbilityDef& a);
  const AbilityDef* next_song(const MobEntity& m);
  bool fit(const MobEntity& m, bool asked_for);
  int crowd(const MobEntity& m, float radius);
  const MobEntity* mob(EntityId id);
  bool hunt(const std::function<bool(const MobEntity&)>& which, const std::vector<Spot>& spots, bool asked_for, int together = 1);
  bool grind();

  // --- robot_quests.cpp
  void choose();
  bool take_offers();
  bool do_quests();
  bool dark(const std::string& what, const QuestDef& q);
  bool pursue(const QuestDef& q, int step);
  bool do_act(const QuestDef& q, const QuestStepDef& s);
  bool do_feat(const QuestDef& q, const QuestStepDef& s);
  bool use(const AbilityDef& a);
  bool delve();
  const game::NpcEntity* person(EntityId id);  // an NPC, or the townsperson who is one
  bool visit(const NpcDef* n, EntityId& id);  // true once beside them
  std::string where_in_quest();
  void talk(EntityId npc, const NpcDef& n);
  bool company(int how_many, bool healer);
  bool go_next();
  bool interesting(const QuestDef& q);
  bool outgrown(const QuestDef& q) const;  // so far beneath them that nobody would still go
  std::vector<Spot> spots_of(const QuestDef& q);
  void set_aside(const QuestDef& q, const std::string& why);
  bool wants_company(const QuestDef& q, const QuestStepDef* s);
  const NpcDef* nearest(const std::function<bool(const NpcDef&)>& which);

  World& world_;
  const Content& content_;
  Story& story_;
  bool talkative_;
  bool hears_;
  std::string only_;

  EntityId id_ = 0;
  std::string zone_id_;
  Zone* zone_ = nullptr;
  const PlayerEntity* me_ = nullptr;
  std::uint32_t seq_ = 0;
  proto::QuestGuide guide_;
  bool guided_ = false;  // one has come since they entered this zone
  std::optional<proto::DelveState> delve_;
  std::string last_refusal_;
  double blind_until_ = 0.0;  // something stands between them and what they aim at: closer, then

  // Walking
  bool walking_ = false;
  Vec3 goal_;
  float within_ = 1.0f;
  std::vector<Vec3> path_;
  std::vector<Spot> danger_;
  std::vector<Vec3> trail_;  // where it has come by, while nothing was after it
  double flee_until_ = 0.0;
  double away_until_ = 0.0;  // ... and they are to get away whatever it takes
  std::vector<float> cost_;  // (of plan(): kept to save the room)
  std::vector<std::int32_t> from_;
  std::size_t path_at_ = 0;
  Vec3 planned_for_;
  double planned_at_ = -100.0;
  Vec3 watched_;
  double watched_at_ = 0.0;
  int stuck_ = 0;
  double sidestep_until_ = 0.0;
  float yaw_ = 0.0f;

  // Mind
  Kit kit_;
  double kit_at_ = -100.0;
  double pause_until_ = 0.0;
  const char* doing_ = "looks about";
  EntityId quarry_ = 0;
  double quarry_since_ = 0.0;
  double fight_since_ = -1.0;  // since when somebody has been at them without a break
  std::string quarry_for_;  // where in the quest it was as it chose a straw dummy (hit no longer than that)
  std::map<EntityId, double> leave_be_;  // creatures not to bother with until then
  std::set<EntityId> looted_;
  std::map<std::string, double> tried_;  // things not to try again before then
  std::set<std::string> bought_;  // item, slot and level, of what was bought to wear
  double dead_since_ = -1.0;
  int body_tries_ = 0;
  int body_deaths_ = 0;            // on the way to it
  std::map<std::string, std::set<EntityId>> let_lie_;  // by zone: bodies with nothing in them worth another way
  double body_since_ = -1.0;
  std::string last_lesson_;
  int lesson_tries_ = 0;
  bool resting_ = false;
  std::size_t inv_seen_ = 0;
  int schooled_at_ = 0;  // the level at which the trainer had nothing more they could pay for
  std::size_t spot_ = 0;
  double spot_since_ = -1.0;
  std::string spot_for_;
  std::size_t song_ = 0;  // (of a twist)
  double song_at_ = 0.0;
  int songs_at_foe_ = 0;  // in a row
  std::map<const AbilityDef*, double> sung_;  // and when each was sung last
  bool bare_ = false;       // fights with empty hands for now
  bool holding_ = false;    // lets others do the fighting
  double feigned_until_ = 0.0;
  std::vector<EntityId> last_foes_;

  // Quests
  std::string quest_;  // the one it is at
  void mind_step();  // sees what the quest they are at asks for by now
  std::string feat_;   // the feat its step asks for ("" = none)
  const AbilityDef* to_use_ = nullptr;
  bool to_charm_ = false;  // their step asks for a charm: no servant of their own meanwhile
  std::string progress_;
  double progress_at_ = 0.0;
  struct Headway {
    std::string at;     // how far they were with it
    double busy = 0.0;  // and how long they had been at it by then
  };
  std::map<std::string, Headway> headway_;  // by quest: a look at another one in between does not start the wait anew
  int progress_deaths_ = 0;
  struct Dread {
    int deaths = 0;
    int level = 0;
  };
  std::map<std::string, Dread> dreads_;  // what has killed them while they hunted for no quest, and at what level
  bool dreads(const std::string& mob) const;
  // A feat that a servant or a companion would only spoil.
  bool by_themselves() const;
  // From what level on a creature is the better of the two (as zone_lessons.cpp has it, near the top too).
  int better_than_me() const { return std::min(me_->level + 2, content_.rules.max_level - 1); }
  bool lull(const MobEntity& m, const std::vector<const MobEntity*>& all);  // puts one to sleep that is after them besides m
  double dark_seen_ = -1.0;
  double dark_since_ = -1.0;  // since when the guide has shown nowhere to go
  std::deque<double> crossings_;  // when they last came into a zone
  std::map<std::string, int> tries_;
  std::map<std::string, double> aside_until_;
  std::map<std::string, int> aside_level_;
  std::map<std::string, int> nothing_there_;  // npc -> the level at which they had nothing for it
};

}  // namespace ef::playthrough
