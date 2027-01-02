// Quests (Phase 6): definitions come from content/quests.json; a character's progress is a QuestBook.
// Pure and unit-tested: the zone feeds it kills, items and conversations, and acts on what it says.
//
// A quest is a sequence of steps, done in order:
//   kill     slay `count` of the listed mobs (anyone in the kill's loot party counts it)
//   collect  carry `count` of `item` (counted from the pack; handed over when the step completes, at the
//            quest's next NPC). A quest item with `drops_from` falls only while you are on the step.
//   talk     speak to `npc` (deliver: also hand over `item`); Phase 46: a merchant, banker or soulbinder will do too
// After the last step the quest is turned in at `turn_in` (default: the giver) for its rewards.
//
// Phase 59: a *daily* quest (a bounty) can be done again, but once a day: real days, turning at
// rules.quests.daily_reset_hour UTC. A giver shows rules.quests.daily_offers of its dailies each day, in turn.
// And a quest may offer a choice of reward, one of which the player picks when turning it in.
//
// Phase 61: a *weekly* quest (a contract) likewise, once a week, the weeks turning on Mondays. A quest may ask for a
// `group`: its kills count only with that many of one group (or raid) at them. And titles: what a character may put
// after their name, earned by quests done, bosses slain, contracts fulfilled or their level. The book keeps what they
// are judged by, and the one chosen.
//
// Phase 78: a step may also be something to do (`act`): sit down, use an ability, pick up what a creature left, get to a
// zone. And a step may say `how` it is done, for whoever has never done it; {action} in it stands for the key of
// that action, which only the client knows. The quests of a city's first steps are begun for a new character unasked.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <functional>
#include <utility>
#include <vector>

#include "game/companions.hpp"
#include "game/deeds.hpp"

namespace ef::game {

// Phase 16: Craft counts successful combines of a recipe (made, not bought).
enum class QuestStepType : std::uint8_t { Kill, Collect, Talk, Craft, Act };

// Phase 78: what an act step may ask for. `what` says which: the slot worn on (wear), the zone (visit), the spell (learn), the feat
// (feat, below), or which ability (ability; empty = any); else it is empty.
namespace act {
inline constexpr std::string_view kAbility = "ability";  // use an ability, or finish casting a spell
inline constexpr std::string_view kSit = "sit";
inline constexpr std::string_view kWear = "wear";        // something in slot `what`
inline constexpr std::string_view kConsider = "consider";  // size up a creature that can fight
inline constexpr std::string_view kLoot = "loot";        // open the corpse of a creature
inline constexpr std::string_view kVisit = "visit";      // be in zone `what`
inline constexpr std::string_view kHire = "hire";        // have a companion join
inline constexpr std::string_view kDelve = "delve";      // see a delve's floor to its end
inline constexpr std::string_view kLearn = "learn";      // Phase 79: have spell `what` in the spellbook
inline constexpr std::string_view kFeat = "feat";        // Phase 79: bring off feat `what`
inline constexpr std::string_view kAll[] = {kAbility, kSit, kWear, kConsider, kLoot, kVisit, kHire, kDelve, kLearn, kFeat};
}  // namespace act

// Phase 79: what a class's lessons ask to be brought off (zone_lessons.cpp sees to it): against creatures worth the trouble,
// no straw dummy and nothing far beneath the player.
namespace feat {
inline constexpr std::string_view kGuard = "guard";              // taunt a creature off somebody else
inline constexpr std::string_view kHoldTwo = "hold_two";         // two creatures at once are after them
inline constexpr std::string_view kShed = "shed";                // make a creature turn from them to somebody else
inline constexpr std::string_view kPull = "pull";                // begin a fight from afar
inline constexpr std::string_view kCaught = "caught";            // slain while rooted or slowed in its steps by them
inline constexpr std::string_view kTwoIlls = "two_ills";         // two of their lasting harms on one creature
inline constexpr std::string_view kUnseen = "unseen";            // hidden, right by a creature that would attack
inline constexpr std::string_view kBareWin = "bare_win";         // slain with nothing in their main hand
inline constexpr std::string_view kUntouched = "untouched";      // slain without having hurt them
inline constexpr std::string_view kPetWin = "pet_win";           // ... and their pet was at it
inline constexpr std::string_view kMend = "mend";                // heal somebody else who is hurt
inline constexpr std::string_view kWardOther = "ward_other";     // a lasting blessing on somebody else
inline constexpr std::string_view kTwist = "twist";              // two songs of theirs on them at once
inline constexpr std::string_view kThreeSongs = "three_songs";
inline constexpr std::string_view kSlept = "slept";              // a creature slept their sleep to its end
inline constexpr std::string_view kAsleepWin = "asleep_win";     // slain while they kept another asleep
inline constexpr std::string_view kFeigned = "feigned";          // play dead, and what was after them believes it
// Phase 80: and in company (a group, or a hired companion):
inline constexpr std::string_view kTogether = "together";        // slain by them and somebody with them
inline constexpr std::string_view kFront = "front";              // slain by them, with help, having hurt them and nobody with them
inline constexpr std::string_view kBehind = "behind";            // ... having hurt somebody with them, and not them
inline constexpr std::string_view kKeptUp = "kept_up";           // ... having hurt somebody with them, whom they healed while it lasted
inline constexpr std::string_view kOneDown = "one_down";         // ... while another was after them all, and left alone till then
// Phase 81: what the abilities learned after level 20 are for.
inline constexpr std::string_view kHoldThree = "hold_three";     // three creatures at once are after them
inline constexpr std::string_view kThreeIlls = "three_ills";     // three of their lasting harms on one creature
inline constexpr std::string_view kTwoAsleep = "two_asleep";     // two creatures sleep their sleep at once
inline constexpr std::string_view kFled = "fled";                // slain while it ran from them in fear
inline constexpr std::string_view kManyStruck = "many_struck";   // three creatures caught by one spell of theirs
inline constexpr std::string_view kBrink = "brink";              // heal somebody else who was all but dead
// Phase 83: and after level 35.
inline constexpr std::string_view kThreeAsleep = "three_asleep";  // three creatures sleep their sleep at once
inline constexpr std::string_view kBested = "bested";             // slain, and two levels above them or more
inline constexpr std::string_view kThreeDown = "three_down";      // the third they have slain within a minute and a half
inline constexpr std::string_view kWearied = "wearied";           // slain while they kept its blows slow
// Phase 84: and after level 50.
inline constexpr std::string_view kRallied = "rallied";        // all but beaten, and with half their health again, with a creature at them all the while
inline constexpr std::string_view kStandFast = "stand_fast";   // something has been after them for a whole minute
inline constexpr std::string_view kTwoAtOnce = "two_at_once";  // the second they have slain within ten seconds
inline constexpr std::string_view kWhole = "whole";            // slain, having hurt somebody with them, and by their doing nobody is the worse for it
inline constexpr std::string_view kAll[] = {kGuard, kHoldTwo, kShed, kPull, kCaught, kTwoIlls, kUnseen, kBareWin, kUntouched, kPetWin,
                                            kMend, kWardOther, kTwist, kThreeSongs, kSlept, kAsleepWin, kFeigned, kTogether, kFront, kBehind, kKeptUp, kOneDown,
                                            kHoldThree, kThreeIlls, kTwoAsleep, kFled, kManyStruck, kBrink, kThreeAsleep, kBested, kThreeDown, kWearied,
                                            kRallied, kStandFast, kTwoAtOnce, kWhole};
}  // namespace feat

// Phase 46: the NPC roles a talk or delivery step may name (speaking to one opens its window as ever).
// Phase 66: a delve-warden trades for tallies as any quest giver does for tokens.
inline bool quest_giver_role(std::string_view role) { return role == "questgiver" || role == "delver" || role == "deedkeeper"; }
// Phase 79: ... and a class's lessons are given by its teachers, who may be trainers.
inline bool lesson_giver_role(std::string_view role) { return role == "questgiver" || role == "trainer"; }
inline bool quest_talk_role(std::string_view role) { return role == "questgiver" || role == "vendor" || role == "banker" || role == "binder"; }

struct QuestStepDef {
  QuestStepType type = QuestStepType::Kill;
  std::vector<std::string> mobs;        // kill: any of these
  std::string item;                     // collect / deliver
  std::string recipe;                   // craft: the recipe whose successful combines count
  int count = 1;
  std::string npc;                      // talk / deliver; act: whom to see about it (may be nobody)
  std::string act;                      // act (Phase 78): one of act::kAll
  std::string what;                     // act: which slot or zone
  std::string how;                      // Phase 78: how it is done, for a beginner ("" = said nowhere)
  std::vector<std::string> drops_from;  // collect: mobs that drop `item` while on the step
  float chance = 0.5f;                  // ... with this chance per kill
  std::vector<std::string> carried_by;  // Phase 82, not in the content: who has `item` on them anyway, near the quest's level

  // Whom to go after for it (empty: made or traded for, anywhere).
  const std::vector<std::string>& quarry() const { return type == QuestStepType::Kill ? mobs : drops_from.empty() ? carried_by : drops_from; }
  std::string text;                     // the journal line ("Slay ember rats")
  std::string say;                      // what `npc` says when the step completes (talk)
};

struct QuestRewardItem {
  std::string item;
  int count = 1;
};

struct QuestDef {
  std::string id;
  std::string name;
  std::string giver;      // npc id
  std::string turn_in;    // npc id ("" = the giver)
  std::vector<std::string> teachers;  // Phase 79: a lesson: any of these (the giver among them) gives it and hears of its end
  int level = 1;          // recommended level (the journal shows it; XP rewards scale from it)
  int min_level = 1;
  int max_level = 0;      // Phase 78: nobody above it is asked any more (0 = no such level)
  bool first_steps = false;  // Phase 78: of a city's chain for its newcomers
  std::vector<std::string> classes;  // empty = any class (epic chains name one)
  std::vector<std::string> prereqs;  // quests that must be done first
  bool repeatable = false;
  bool daily = false;     // Phase 59: a bounty, once a day (repeatable too)
  bool weekly = false;    // Phase 61: a contract, once a week (repeatable too)
  int group = 1;          // Phase 61: how many of a group must be at a kill for it to count
  std::string zone;       // where it happens (journal hint)
  std::string offer;      // the giver's pitch
  std::string accepted;   // said on accepting
  std::string progress;   // said by the turn-in NPC while unfinished
  std::string complete;   // said on turning in
  std::vector<QuestRewardItem> give;  // handed over on accepting (letters, keys)
  std::vector<QuestStepDef> steps;
  // Rewards
  double xp_levels = 0.0;  // XP reward as a fraction of the XP needed to level at `level` (0.5 = half a level)
  int coin = 0;
  std::vector<QuestRewardItem> items;
  std::vector<std::string> kit;      // Phase 78: armour in the kind their class wears ("t1_chest": cloth_t1_chest, plate_t1_chest, ...)
  std::vector<std::string> choices;  // Phase 59: the player picks one of these items besides
  std::vector<std::pair<std::string, int>> faction;
  bool epic = false;      // a class epic chain's step
  const std::string& turn_in_npc() const { return turn_in.empty() ? giver : turn_in; }
  bool lesson() const { return !teachers.empty(); }
  bool given_by(std::string_view npc) const;
  bool ends_at(std::string_view npc) const { return turn_in.empty() ? given_by(npc) : turn_in == npc; }
};

struct ActiveQuest {
  std::string id;
  int step = 0;   // index of the current step (== steps.size(): ready to turn in)
  int count = 0;  // kills (or combines) so far on a kill (or craft) step
};

enum class QuestRefusal : std::uint8_t { None, Unknown, Level, Class, Prereq, Active, Done, Full, Today, Week, Grown };  // Today, Week: a daily or weekly already done; Grown: too high a level

// Phase 61: a title (content/quests.json "titles"), earned when all it asks for is there.
struct TitleDef {
  std::string id;
  std::string text;                     // follows the name ("the Road-Warden")
  std::string how;                      // how it is earned, in words
  std::vector<std::string> quests;      // every one of these done
  std::vector<std::string> any_quest;   // one of these done
  std::vector<std::string> slain;       // every one of these bosses slain
  int contracts = 0;                    // so many weekly contracts fulfilled
  std::string tally;                    // Phase 65: so many (`count`) of this (deeds.hpp)
  int count = 0;
  int level = 0;                        // at least this level
};

class QuestBook {
 public:
  static constexpr std::size_t kMaxActive = 20;
  static constexpr std::size_t kMaxSlain = 256;

  const std::vector<ActiveQuest>& active() const { return active_; }
  const std::vector<std::string>& done() const { return done_; }
  const ActiveQuest* find(std::string_view id) const;
  bool is_done(std::string_view id) const;

  // Why a character of `level` and `class_id` may not take the quest on quest day `day` (None = they may).
  QuestRefusal can_accept(const QuestDef& q, int level, std::string_view class_id, std::int64_t day = 0) const;
  // Phase 59: whether daily quest `id` was turned in on `day`, or any daily on a later one: a day that is over stays
  // over, so a clock set back gives no second go (none is on until the clock has caught up).
  bool done_on(std::string_view id, std::int64_t day) const;
  bool done_in(std::string_view id, std::int64_t week) const;  // Phase 61: the same of a weekly quest and its week
  bool accept(const QuestDef& q);
  bool abandon(std::string_view id);
  // A kill of `mob_id`: advances every kill step it counts for. Returns the quests that moved.
  std::vector<std::string> on_kill(const std::vector<const QuestDef*>& defs, std::string_view mob_id);
  // Phase 16: a successful combine of `recipe_id`: advances every craft step it counts for.
  std::vector<std::string> on_craft(const std::vector<const QuestDef*>& defs, std::string_view recipe_id);
  // Phase 78: the player has done `what` of `act`: advances every act step it counts for.
  std::vector<std::string> on_act(const std::vector<const QuestDef*>& defs, std::string_view act, std::string_view what = {});
  // Collect steps are satisfied by what the player carries; returns true if the step moved on.
  bool try_collect(const QuestDef& q, int carried);
  // Talking to `npc_id`: completes a talk step naming it (deliveries need `has_item`). True if it moved.
  bool try_talk(const QuestDef& q, std::string_view npc_id, bool has_item);
  // Every step done: ready to turn in at q.turn_in_npc().
  bool ready(const QuestDef& q) const;
  // Turns the quest in on quest day `day` (it must be ready, and a daily one not done_on the day already).
  // Repeatable quests do not count as done; a daily one is remembered until a later day's is done.
  bool complete(const QuestDef& q, std::int64_t day = 0);

  // Phase 78: whether the first steps were begun for this character, and whether they would rather do without.
  enum class FirstSteps : std::uint8_t { None = 0, Begun = 1, Skipped = 2 };
  FirstSteps first_steps() const { return first_steps_; }
  void set_first_steps(FirstSteps f) { first_steps_ = f; }
  bool untouched() const { return active_.empty() && done_.empty(); }

  // Phase 61: what titles are judged by, and the title gone by ("" = none).
  int contracts() const { return contracts_; }
  bool has_slain(std::string_view boss) const;
  bool slay(std::string_view boss);  // true if it is the first time
  const std::string& title() const { return title_; }
  void set_title(std::string_view id) { title_ = std::string(id); }

  // Phase 63: what deeds are judged by, besides the above.
  const DeedRecord& deeds() const { return deeds_; }
  DeedRecord& deeds() { return deeds_; }
  // ... and what there is between them and the people they hire (companions.hpp).
  const CompanionBonds& bonds() const { return bonds_; }
  CompanionBonds& bonds() { return bonds_; }

  // {"active":[{"id":..,"step":..,"count":..}],"done":[..],"daily":{"id":day},"weekly":{"id":week},"contracts":n,
  // "slain":[..],"title":"..","deeds":{..},"bonds":{..},"first_steps":n} (those after "done" only when there are any). Parsing drops anything malformed.
  std::string to_json() const;
  static QuestBook from_json(std::string_view text);

 private:
  // Bumps the count of every active quest whose current step `counts` (finishing the step at its count).
  std::vector<std::string> count_up(const std::vector<const QuestDef*>& defs, const std::function<bool(const QuestStepDef&)>& counts);
  ActiveQuest* find_mut(std::string_view id);
  std::vector<ActiveQuest> active_;
  std::vector<std::string> done_;
  std::vector<std::pair<std::string, std::int64_t>> daily_;  // Phase 59: dailies turned in -> the quest day
  std::vector<std::pair<std::string, std::int64_t>> weekly_;  // Phase 61: weeklies turned in -> the quest week
  int contracts_ = 0;
  std::vector<std::string> slain_;
  std::string title_;
  DeedRecord deeds_;
  CompanionBonds bonds_;
  FirstSteps first_steps_ = FirstSteps::None;
};

// Phase 59: the quest day at unix time `unix_seconds`, a new one starting at `reset_hour` (0..23, UTC), and
// the seconds left of it (1..86400).
std::int64_t quest_day(std::int64_t unix_seconds, int reset_hour);
std::int64_t quest_day_left(std::int64_t unix_seconds, int reset_hour);

// Phase 61: the week quest day `day` is in (they start on Mondays), and the seconds left of the one at `unix_seconds`.
std::int64_t quest_week(std::int64_t day);
std::int64_t quest_week_left(std::int64_t unix_seconds, int reset_hour);

bool title_earned(const TitleDef& t, const QuestBook& book, int level);

// Phase 59: which of `giver`'s dailies are up on `day`: `count` of them, a different run each day, so that all
// come round in turn (all of them when there are no more than that).
std::vector<const QuestDef*> daily_offers(const std::vector<QuestDef>& quests, std::string_view giver, std::int64_t day, int count);

// Phase 78: how well a quest suits somebody of `level` with nothing else to do, its giver being `zones` zones off: the
// least is the best, and none at all (kNoSuit) are those above them. First steps come before everything.
inline constexpr int kNoSuit = 1 << 20;
int quest_suits(const QuestDef& q, int level, int zones);

// Phase 59: the giver's window option that picks `item` as the reward (at most 64 characters: the content checks it).
inline constexpr std::size_t kMaxQuestChoices = 8;
inline std::string quest_choice_key(std::string_view quest_id, std::string_view item) {
  return "choose:" + std::string(quest_id) + ":" + std::string(item);
}

}  // namespace ef::game
