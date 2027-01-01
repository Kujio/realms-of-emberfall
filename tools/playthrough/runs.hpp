// Phase 82: what the robot player is set to do. The road: a new character of a class, from its first steps to a level, by
// whatever quests the game leads it to. One quest: a character fit for it, with what comes before it done, who takes it, does
// it and hands it in.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "robot.hpp"

namespace ef::playthrough {

struct RunOptions {
  int from_level = 1;
  int to_level = 35;
  double hours = 60.0;  // of the game's time, at most
  std::uint64_t seed = 1;
  std::string class_id;  // of this class (only if said: a quest picks one by its name)
  bool talkative = false;
  bool hears = false;  // ... and repeats what the game tells it
};

// Races that may be of the class, in order.
std::vector<const game::RaceDef*> races_for(const game::Content& c, const std::string& class_id);

// Somebody of that level, with what one has by then: the skills, the spells (but for those left out), gear that suits, and coin.
void grow(const game::Content& c, db::CharacterRecord& rec, const std::string& class_id, const std::string& race_id, int level, const std::function<bool(const std::string&)>& unknown);

Story play_road(const game::Content& c, const std::string& class_id, const RunOptions& opt);

struct QuestTry {
  std::string quest, class_id;
  int level = 0;
  std::string why;  // it could not even be begun
  Story story;
  bool done() const {
    const auto it = story.quests.find(quest);
    return it != story.quests.end() && it->second.done >= 0.0;
  }
};
// The quests of its own there are up to a level (none that is done again and again, or takes a craft).
std::vector<const game::QuestDef*> quests_up_to(const game::Content& c, int level);
QuestTry play_quest(const game::Content& c, const std::string& quest, const RunOptions& opt);

nlohmann::json to_json(const Story& s);
nlohmann::json to_json(const QuestTry& t);

}  // namespace ef::playthrough
