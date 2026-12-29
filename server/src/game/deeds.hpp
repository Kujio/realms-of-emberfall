// Phase 63: deeds. What a character has done, counted for its own sake: so many of the undead put down, every zone of
// the frontier walked, a first contract fulfilled. A deed is worth points and nothing else.
// The content is content/quests.json ("deeds"); the record is kept in the quest book (quests.hpp) and saved with it. Whether a deed
// is done is worked out from the record, as titles are, so nothing has to be granted, and new content counts what was
// done before it. Pure and unit-tested; the zone feeds it (zone_deeds.cpp).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace ef::game {

class QuestBook;

// What is counted, by name. Kills are also counted by the creature's body: "kill:undead".
namespace tally {
inline constexpr std::string_view kKill = "kill";
inline constexpr std::string_view kNamed = "named";    // named creatures and bosses, each time
inline constexpr std::string_view kCraft = "craft";    // successful combines
inline constexpr std::string_view kBounty = "bounty";  // daily bounties turned in
inline constexpr std::string_view kHire = "hire";      // companions hired
inline constexpr std::string_view kErrand = "errand";  // companions' errands seen to
// Phase 65: world events won, with a hand in it. Also by their kind: "event:raid", "event:rift", "event:giant", "event:siege".
inline constexpr std::string_view kEvent = "event";
inline constexpr std::string_view kEventRaid = "event:raid";
inline constexpr std::string_view kEventRift = "event:rift";
inline constexpr std::string_view kEventGiant = "event:giant";
inline constexpr std::string_view kEventSiege = "event:siege";  // Phase 69: attacks on a city
inline constexpr std::string_view kEventForemost = "event_foremost";  // ... and among the foremost there
// Phase 66: floors of the delves seen to their end, and (never lowered) the deepest of them.
inline constexpr std::string_view kDelve = "delve";
inline constexpr std::string_view kDelveDepth = "delve_depth";
inline constexpr std::string_view kDelveElder = "delve_elder";  // Phase 76: elder keepers brought down
// Every tally there is but kills by body: what a deed or a title may ask for.
inline constexpr std::string_view kAll[] = {kKill, kNamed, kCraft, kBounty, kHire, kErrand, kEvent, kEventRaid, kEventRift, kEventGiant, kEventSiege, kEventForemost,
                                          kDelve, kDelveDepth, kDelveElder};
}  // namespace tally

class DeedRecord {
 public:
  static constexpr std::size_t kMaxTallies = 64;
  static constexpr std::size_t kMaxPlaces = 128;
  static constexpr int kMostCounted = 1000000;

  int count(std::string_view what) const;
  void add(std::string_view what, int n = 1);
  bool been_to(std::string_view zone) const;
  bool visit(std::string_view zone);  // true if it is the first time
  bool empty() const { return tallies_.empty() && places_.empty(); }

  nlohmann::json to_json() const;                     // {"tally":{"kill":12},"places":[..]}
  static DeedRecord from_json(const nlohmann::json& j);  // never throws; what is malformed is left out

 private:
  std::vector<std::pair<std::string, int>> tallies_;
  std::vector<std::string> places_;
};

// All a deed asks for must be there. A deed asks for one kind of thing (the content checks it).
struct DeedDef {
  std::string id;
  std::string group;  // the heading it is listed under
  std::string name;
  std::string text;   // what it takes, in words
  int points = 5;
  std::string tally;  // so many (`count`) of this
  int count = 0;
  std::vector<std::string> places;  // every one of these zones visited
  std::vector<std::string> slain;   // every one of these bosses slain
  std::vector<std::string> quests;  // every one of these quests done
  int quests_done = 0;              // so many quests done, whichever
  int contracts = 0;                // so many weekly contracts fulfilled
  int level = 0;
};

struct DeedProgress {
  int have = 0;  // never more than want
  int want = 1;
  bool done() const { return have >= want; }
};
DeedProgress deed_progress(const DeedDef& d, const QuestBook& book, int level);

// Phase 69: what the points show for themselves: a mark over the name, for all to see. By rising points.
struct DeedMark {
  int points = 0;
  std::string name;
};
// Which of `marks` so many points have earned: 0 none, 1 the first of them, ...
int deed_mark(const std::vector<DeedMark>& marks, int points);

}  // namespace ef::game
