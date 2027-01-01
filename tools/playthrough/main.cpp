// emberfall-playthrough (Phase 82): the robot player.
//   --road [--class X] [--to L]     a new character of each class (or one) from its first steps to level L
//            [--from F]             ... or from level F on, fitted out for it, with all that is for lower levels done
//   --quests [--to L]               every quest up to level L, each with a character fit for it
//   --quest ID [--class X]          one of them
//   --raid ZONE [--size N] [--to L] [--gear shop|rare|raid] [--tries N] [--bosses] [--clumsy P]
//                                   a raid of robots (Phase 85) clears a raid dungeon, N times over with other luck; --bosses:
//                                   with nothing in its way but those with names; --clumsy: one of them misses what a
//                                   strike asks for that often (0.15: as people do)
//   --hours H   at most so much of the game's time each     --seed N
//   --jobs N    so many at once (each a process of its own)  --json FILE   all there is to tell
//   --talk      says what it does as it goes, --hear and what the game tells it (one run)       --strict      exit 1 if somebody did not get to their level in
//                                                              time, or one of --quests could not be done
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include <spdlog/spdlog.h>

#include "raid.hpp"
#include "runs.hpp"

namespace {

using namespace ef::playthrough;

// Runs each of `names` in a process of its own, so many at once (a server keeps some things for the whole process). What
// each has to tell comes back through a file; one that crashed has nothing to tell.
std::vector<nlohmann::json> run_all(const std::vector<std::string>& names, int jobs, const std::function<nlohmann::json(const std::string&)>& run) {
  std::vector<nlohmann::json> out(names.size());
  std::error_code ec;
  std::string made = (std::filesystem::temp_directory_path() / "playthrough.XXXXXX").string();
  if (!mkdtemp(made.data())) throw std::runtime_error("cannot make a folder for what they tell");  // (new, and nobody else's)
  const std::filesystem::path dir = made;
  std::map<pid_t, std::size_t> at_work;
  std::size_t next = 0;
  while (next < names.size() || !at_work.empty()) {
    while (next < names.size() && static_cast<int>(at_work.size()) < jobs) {
      std::cout.flush();
      std::fflush(stdout);
      const pid_t pid = fork();
      if (pid == 0) {
        int code = 0;
        try {
          std::ofstream(dir / std::to_string(next)) << run(names[next]).dump();
        } catch (const std::exception& e) {
          std::cerr << names[next] << ": " << e.what() << "\n";
          code = 1;
        }
        std::_Exit(code);
      }
      if (pid < 0) throw std::runtime_error("cannot start another process");
      at_work[pid] = next++;
    }
    int status = 0;
    const pid_t pid = wait(&status);
    if (pid < 0 && errno != EINTR) throw std::runtime_error("lost those at work");
    const auto it = at_work.find(pid);
    if (it == at_work.end()) continue;
    const std::size_t i = it->second;
    at_work.erase(it);
    std::ifstream in(dir / std::to_string(i));
    out[i] = in ? nlohmann::json::parse(in, nullptr, false) : nlohmann::json();
    if (!out[i].is_object()) out[i] = {{"crashed", true}};
    out[i]["name"] = names[i];
  }
  std::filesystem::remove_all(dir, ec);
  return out;
}

std::string clock_of(double s) {
  char b[32];
  std::snprintf(b, sizeof b, "%d:%02d", static_cast<int>(s) / 3600, static_cast<int>(s) / 60 % 60);
  return b;
}

void tell_road(const nlohmann::json& j) {
  std::printf("\n== %s", j["name"].get<std::string>().c_str());
  if (j.contains("crashed")) return void(std::printf(": crashed\n"));
  const auto& levels = j["levels"];
  if (levels.empty()) {
    std::printf(": never began\n");
    for (const auto& [what, n] : j["notes"].items()) std::printf("   note: %s\n", what.c_str());
    return;
  }
  std::printf(" (%s, %s): level %d after %s, %d deaths\n", j["race"].get<std::string>().c_str(), j["city"].get<std::string>().c_str(), levels.back()[0].get<int>(), clock_of(j["seconds"]).c_str(),
              j.contains("deaths") ? static_cast<int>(j["deaths"].size()) : 0);
  std::printf("   levels:");
  for (const auto& l : levels)
    if (l[0].get<int>() % 5 == 0 || l[0].get<int>() <= 3) std::printf(" %d@%s", l[0].get<int>(), clock_of(l[1]).c_str());
  std::printf("\n   time:");
  for (const auto& [what, sec] : j["spent"].items())
    if (sec.get<double>() > j["seconds"].get<double>() * 0.01) std::printf(" %s %d%%", what.c_str(), static_cast<int>(100.0 * sec.get<double>() / j["seconds"].get<double>()));
  int done = 0;
  for (const auto& [id, q] : j["quests"].items()) done += q["done"].get<double>() >= 0.0;
  std::printf("\n   quests done: %d of %d taken\n", done, static_cast<int>(j["quests"].size()));
  for (const auto& [id, q] : j["quests"].items())
    if (!q["stuck"].get<std::string>().empty()) std::printf("   stuck: %s: %s\n", id.c_str(), q["stuck"].get<std::string>().c_str());
  if (j.contains("idle")) {
    std::printf("   nothing to do at:");
    for (const auto& [level, sec] : j["idle"].items()) std::printf(" %s (%d min)", level.c_str(), static_cast<int>(sec.get<double>() / 60.0));
    std::printf("\n");
  }
  for (const auto& [what, n] : j["notes"].items()) std::printf("   note: %s x%d\n", what.c_str(), n.get<int>());
}

void tell_raid(const nlohmann::json& j) {
  std::printf("\n== %s", j["name"].get<std::string>().c_str());
  if (j.contains("crashed")) return void(std::printf(": crashed\n"));
  std::printf(" %s, %d of level %d: %s after %s, %d of %d rooms, %d fights, %d deaths%s%s\n", j["zone"].get<std::string>().c_str(), j["size"].get<int>(), j["level"].get<int>(), j["done"].get<bool>() ? "done" : "NOT",
              clock_of(j["seconds"]).c_str(), j["cleared"].get<int>(), j["rooms"].get<int>(), j["fights"].get<int>(), j["deaths"].get<int>(), j["why"].get<std::string>().empty() ? "" : ": ", j["why"].get<std::string>().c_str());
  for (const auto& b : j["bosses"]) {
    std::printf("   %-24s %s in %d:%02d, %d deaths", b["mob"].get<std::string>().c_str(), b["won"].get<bool>() ? "fell" : ("stood at " + std::to_string(static_cast<int>(b["left"].get<double>() * 100.0)) + " %").c_str(), b["seconds"].get<int>() / 60, b["seconds"].get<int>() % 60,
                b["deaths"].get<int>());
    std::map<std::string, double> by;
    double all = 0.0;
    for (const auto& [who, n] : b["damage"].items()) by[who.substr(who.find(' ') + 1)] += n.get<double>(), all += n.get<double>();
    for (const auto& [what, n] : by) std::printf(" %s %d%%", what.c_str(), static_cast<int>(100.0 * n / std::max(1.0, all)));
    std::printf("\n");
  }
  if (!j["killed_by"].empty()) {
    std::printf("   killed by:");
    for (const auto& [who, n] : j["killed_by"].items()) std::printf(" %s x%d,", who.c_str(), n.get<int>());
    std::printf("\n");
  }
  for (const auto& [what, n] : j["notes"].items())
    if (n.get<int>() > 20 || what.rfind("refused", 0) != 0) std::printf("   note: %s x%d\n", what.c_str(), n.get<int>());
}

}  // namespace

int main(int argc, char** argv) {
  RunOptions opt;
  std::string content = EF_DEFAULT_CONTENT_DIR, class_id, quest, file;
  bool road = false, quests = false, strict = false, hours_said = false;
  int jobs = 1, tries = 1;
  RaidOptions raid;
  try {
    for (int i = 1; i < argc; ++i) {
      const std::string a = argv[i];
      const auto value = [&]() -> std::string {
        if (i + 1 >= argc) throw std::runtime_error(a + " wants a value");
        return argv[++i];
      };
      if (a == "--road") road = true;
      else if (a == "--quests") quests = true;
      else if (a == "--quest") quest = value();
      else if (a == "--raid") raid.zone = value();
      else if (a == "--size") raid.size = std::stoi(value());
      else if (a == "--tries") tries = std::max(1, std::stoi(value()));
      else if (a == "--clumsy") raid.clumsy = std::stof(value());
      else if (a == "--bosses") raid.only_boss = true;
      else if (a == "--gear") {
        const std::string g = value();
        if (g != "shop" && g != "rare" && g != "raid") throw std::runtime_error("--gear is shop, rare or raid");
        raid.gear = g == "shop" ? Gear::Shop : g == "rare" ? Gear::Rare : Gear::Raid;
      }
      else if (a == "--class") class_id = opt.class_id = value();
      else if (a == "--to") opt.to_level = raid.level = std::stoi(value());
      else if (a == "--from") opt.from_level = std::stoi(value());
      else if (a == "--hours") opt.hours = raid.hours = std::stod(value()), hours_said = true;
      else if (a == "--seed") opt.seed = std::stoull(value());
      else if (a == "--jobs") jobs = std::max(1, std::stoi(value()));
      else if (a == "--json") file = value();
      else if (a == "--content") content = value();
      else if (a == "--talk") opt.talkative = true;
      else if (a == "--hear") opt.talkative = opt.hears = true;
      else if (a == "--strict") strict = true;
      else throw std::runtime_error("unknown option " + a);
    }
    if (!road && !quests && quest.empty() && raid.zone.empty()) throw std::runtime_error("one of --road, --quests, --quest, --raid");
    if (raid.size < 7 || raid.size > 72) throw std::runtime_error("--size is 7 to 72 (two groups at the least)");
    raid.talkative = opt.talkative;
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 2;
  }
  spdlog::set_level(spdlog::level::err);
  bool all_well = true;
  try {
    const ef::game::Content c = ef::game::load_content(content);
    nlohmann::json all = nlohmann::json::object();
    if (!raid.zone.empty()) {
      ef::game::Content less;
      if (raid.only_boss) {  // what has no name is left out, but for those who stand by one that has
        less = ef::game::load_content(content);
        for (auto& z : less.zones) {
          if (z.id != raid.zone) continue;
          const auto named = [&](const ef::game::MobSpawn& s) { const auto* m = less.find_mob(s.mob); return m && m->named; };
          const auto all_of = z.spawns;
          std::erase_if(z.spawns, [&](const ef::game::MobSpawn& s) {
            return !named(s) && std::none_of(all_of.begin(), all_of.end(), [&](const ef::game::MobSpawn& b) { return named(b) && std::hypot(b.x - s.x, b.z - s.z) < 2.0f; });
          });
        }
      }
      std::vector<std::string> names;
      names.reserve(static_cast<std::size_t>(tries));
      for (int i = 0; i < tries; ++i) names.push_back("raid " + std::to_string(i + 1));
      const auto told = run_all(names, jobs, [&](const std::string& name) {
        RaidOptions o = raid;
        o.seed = opt.seed + static_cast<std::uint64_t>(std::stoi(name.substr(5)) - 1);
        return to_json(play_raid(raid.only_boss ? less : c, o));
      });
      int done = 0;
      for (const auto& j : told) tell_raid(j), done += !j.contains("crashed") && j["done"].get<bool>();
      std::printf("\n%d of %d raids done\n", done, tries);
      all_well = all_well && done == tries;
      all["raids"] = told;
    }
    if (road) {
      std::vector<std::string> names;
      for (const auto& cd : c.classes)
        if (class_id.empty() || cd.id == class_id) names.push_back(cd.id);
      if (names.empty()) throw std::runtime_error("no such class: " + class_id);
      const auto told = run_all(names, jobs, [&](const std::string& id) { return to_json(play_road(c, id, opt)); });
      for (const auto& j : told) {
        tell_road(j);
        all_well = all_well && !j.contains("crashed") && !j["cut_off"].get<bool>() && !j["levels"].empty() && j["levels"].back()[0].get<int>() >= opt.to_level;
      }
      all["road"] = told;
    }
    if (quests || !quest.empty()) {
      if (!hours_said) opt.hours = 4.0;
      std::vector<std::string> names;
      for (const auto* q : quests_up_to(c, opt.to_level))
        if (quest.empty() || q->id == quest) names.push_back(q->id);
      if (names.empty()) names.push_back(quest);
      const auto told = run_all(names, jobs, [&](const std::string& id) { return to_json(play_quest(c, id, opt)); });
      int done = 0;
      std::printf("\n");
      for (const auto& j : told) {
        const std::string id = j["name"];
        if (j.contains("crashed")) {
          std::printf("%-26s crashed\n", id.c_str());
          continue;
        }
        const bool ok = j["finished"];
        done += ok;
        std::string why = j["why"];
        double busy = 0.0, walked = 0.0;
        if (j.contains("quests") && j["quests"].contains(id)) {
          const auto& q = j["quests"][id];
          if (why.empty()) why = q["stuck"];
          busy = q["busy"];
          walked = q["walked"];
        }
        if (!ok && why.empty()) why = "out of time";
        std::printf("%-26s L%-2d %-13s %s %s (walked %s), %d deaths%s%s\n", id.c_str(), j["level"].get<int>(), j["class"].get<std::string>().c_str(), ok ? "done  " : "NOT   ", clock_of(busy).c_str(),
                    clock_of(walked).c_str(), j.contains("deaths") ? static_cast<int>(j["deaths"].size()) : 0, ok ? "" : ": ", ok ? "" : why.c_str());
        for (const auto& [what, n] : j["notes"].items()) std::printf("%-26s   note: %s x%d\n", "", what.c_str(), n.get<int>());
      }
      std::printf("%d of %d quests done\n", done, static_cast<int>(names.size()));
      all_well = all_well && done == static_cast<int>(names.size());
      all["quests"] = told;
    }
    if (!file.empty()) {
      std::ofstream to(file);
      to << all.dump(1) << "\n";
      to.close();
      if (!to) throw std::runtime_error("cannot write " + file);
    }
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 2;
  }
  return strict && !all_well ? 1 : 0;
}
