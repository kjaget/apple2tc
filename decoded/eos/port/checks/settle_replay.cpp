// Replays the original's quarter end step by step (P12 T12): for each pair of capture
// points the earlier one is imported, the port's code for what lies between runs, and the
// result is compared with the later one, byte by byte.
//
// eos-settle-replay --vectors DIR [--case C] [--verbose]

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#include "Require.hpp"
#include "game/SettlementMapping.hpp"
#include "game/opponents/Opponents.hpp"
#include "replay/OriginalState.hpp"

namespace {

using namespace eos::checks::replay;
namespace settlement = eos::game::settlement;

// D8: the emulator does not keep the game's disk writes, so in these cases the station
// bodies ($8600-$8FFF, $F280) at point `end` are re-read from the pristine disk. They are
// not compared there; station headers and everything else are. A body the run never read
// (no `row:`, never resident) is not compared in any case.
constexpr std::array<const char *, 2> kDiskLostBodiesAtEnd = {
    "computer-plan7-m00",
    "computer-q1-m00"};

struct Change {
  std::size_t addr{};
  std::vector<std::uint8_t> bytes;
};

struct Case {
  std::string name;
  std::vector<std::pair<std::string, std::vector<Change>>> points; // in file order
  Bodies rows;
};

struct Known {
  std::string port, original;
  bool used{};
};
using KnownKey = std::tuple<std::string, std::string, std::string, std::string>;

std::vector<std::string> split(const std::string &line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  for (;;) {
    const auto tab = line.find('\t', start);
    fields.push_back(line.substr(start, tab - start));
    if (tab == std::string::npos)
      return fields;
    start = tab + 1;
  }
}

std::vector<std::vector<std::string>> readTsv(const std::string &path, std::size_t columns) {
  std::ifstream file(path);
  if (!file) {
    std::fprintf(stderr, "cannot read %s\n", path.c_str());
    std::exit(1);
  }
  std::vector<std::vector<std::string>> rows;
  std::string line;
  bool header = true;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#')
      continue;
    if (header) {
      header = false;
      continue;
    }
    rows.push_back(split(line));
    EOS_REQUIRE(rows.back().size() == columns);
  }
  return rows;
}

std::vector<Case> readCases(const std::string &path) {
  std::vector<Case> cases;
  for (const auto &row : readTsv(path, 6)) {
    if (cases.empty() || cases.back().name != row[0])
      cases.push_back({row[0], {}, {}});
    auto &current = cases.back();
    const auto addr = static_cast<std::size_t>(std::stoul(row[2], nullptr, 16));
    std::vector<std::uint8_t> bytes;
    for (std::size_t i = 0; i + 1 < row[3].size(); i += 2)
      bytes.push_back(static_cast<std::uint8_t>(std::stoul(row[3].substr(i, 2), nullptr, 16)));
    if (row[1].rfind("row:", 0) == 0) {
      auto &body = current.rows[std::stoul(row[1].substr(4))];
      EOS_REQUIRE(addr + bytes.size() <= body.size());
      std::copy(bytes.begin(), bytes.end(), body.begin() + static_cast<std::ptrdiff_t>(addr));
      continue;
    }
    if (current.points.empty() || current.points.back().first != row[1])
      current.points.push_back({row[1], {}});
    EOS_REQUIRE(addr + bytes.size() <= 0x10000);
    current.points.back().second.push_back({addr, std::move(bytes)});
  }
  return cases;
}

class StateRandom : public eos::model::RandomSource {
public:
  explicit StateRandom(eos::model::Random &random) : random_(random) {}
  std::uint32_t next(std::uint32_t ceiling, const char *) override {
    return random_.draw(ceiling);
  }

private:
  eos::model::Random &random_;
};

// k for the point `s<k>`, else 0.
int stepOf(const std::string &point) {
  return point.size() > 1 && point[0] == 's' ? std::atoi(point.c_str() + 1) : 0;
}

// What the original does between `nq` and `op30` besides the computer turns, none of it
// port code. Each key poll steps the generator once before the turns (kb/notes/rng.md
// sections 4 and 5): three for the keys W, Return, Return of settle-scenarios.tsv from root
// m00 and two from roots m04 and m05 (the generator bytes at `op30` of the cases with no
// computer player show both counts); none in natural-x8713, whose root is the P6 state 271:
// its 22 draws are all op 5E's (kb/notes/opponents.md C8). Root m05 was saved inside the generator,
// before it stored its first state byte (rng.md section 5), so that byte is completed first. Op
// 5E's overlay also lies over the settlement's scratch and holds zeros there (the `E0xx` changes of
// settlement-replay.tsv); step 1 clears the scratch again.
void beforeComputerTurns(const std::string &name, Imported &imported) {
  const auto growth_base = imported.scratch.growth_base;
  imported.scratch = {};
  imported.scratch.growth_base = growth_base;
  auto rng = imported.state.random.state();
  std::size_t polls = 3;
  if (name == "natural-x8713")
    polls = 0;
  else if (name == "colony-m05" || name == "points-m04")
    polls = 2;
  if (name == "colony-m05")
    rng[0] = 0xBB;
  imported.state.random.restore(rng);
  while (polls-- > 0)
    (void)imported.state.random.draw(16);
}

// Runs the port's code between the point `from` and the next one.
Imported runPort(const std::string &name, const std::string &from, Imported imported) {
  const int k = stepOf(from);
  if (from == "nq") {
    beforeComputerTurns(name, imported);
    StateRandom rng(imported.state.random);
    for (std::size_t p = 0; p < 4; ++p)
      eos::game::opponents::playComputerTurn(imported.state, p, rng);
    return imported;
  }
  if (k == 0)
    return imported; // op30: nothing lies between
  auto &state = imported.state;
  auto &scratch = imported.scratch;
  auto work = eos::game::toSettlementState(state);
  work.research_tries = scratch.research_tries;
  work.advanced_research_tries = scratch.advanced_research_tries;
  work.station_quotas = scratch.station_quotas;
  work.probe_quotas = scratch.probe_quotas;
  work.outer_planet_permission = scratch.outer_planet_permission;
  work.growth_base = scratch.growth_base;
  for (const auto &item : state.news) {
    const auto &b = item.opaque;
    EOS_REQUIRE(work.news.append({b[0], b[1], b[2], b[3], b[4], b[5], b[6]}));
  }
  StateRandom rng(state.random);
  settlement::SettlementService service;
  EOS_REQUIRE(
      service.runStep(static_cast<settlement::SettlementStep>(k - 1), work, rng) ==
      eos::model::MoneyError::kNone);
  if (k == 15)
    eos::game::quarterEndTopic(state, work, rng); // op 30's topic news, after step 15
  eos::game::applySettlement(state, work);
  scratch.research_tries = work.research_tries;
  scratch.advanced_research_tries = work.advanced_research_tries;
  scratch.station_quotas = work.station_quotas;
  scratch.probe_quotas = work.probe_quotas;
  scratch.outer_planet_permission = work.outer_planet_permission;
  scratch.growth_base = work.growth_base;
  return imported;
}

// Whether a difference that no known row covers counts as skipped.
bool skipped(const std::string &from) {
  const int k = stepOf(from);
  if (k == 0)
    return false;
  const auto step = static_cast<settlement::SettlementStep>(k - 1);
  return settlement::statusOf(step) != settlement::RuleStatus::kImplemented;
}

struct Totals {
  std::size_t cases{}, pairs{}, match{}, known{}, skip{}, mismatch{};
};

void replay(const Case &current, std::map<KnownKey, Known> &known, bool verbose, Totals &totals) {
  auto ram = std::make_unique<Ram>();
  ram->fill(0);
  Bodies bodies = current.rows;
  // A body row is what the run first read; the resident block then overrides it.
  const auto apply = [&](const std::vector<Change> &changes) {
    for (const auto &change : changes)
      std::copy(
          change.bytes.begin(),
          change.bytes.end(),
          ram->begin() + static_cast<std::ptrdiff_t>(change.addr));
    updateBodies(*ram, bodies);
  };
  EOS_REQUIRE(!current.points.empty() && current.points.front().first == "nq");
  apply(current.points.front().second);
  ++totals.cases;
  const bool diskLost =
      std::find(kDiskLostBodiesAtEnd.begin(), kDiskLostBodiesAtEnd.end(), current.name) !=
      kDiskLostBodiesAtEnd.end();

  for (std::size_t i = 0; i + 1 < current.points.size(); ++i) {
    const auto &from = current.points[i].first;
    const auto &to = current.points[i + 1].first;
    const auto result = runPort(current.name, from, importState(*ram, bodies));
    apply(current.points[i + 1].second);
    ++totals.pairs;

    const bool skipBodies = diskLost && to == "end";
    if (skipBodies)
      std::printf(
          "skip bodies %s %s: disk writes lost by the emulator (D8)\n",
          current.name.c_str(),
          to.c_str());
    auto cells = exportState(result);
    std::stable_sort(
        cells.begin(), cells.end(), [](const Cell &a, const Cell &b) { return a.addr < b.addr; });
    std::size_t differences = 0, modelled = 0;
    for (const auto &cell : cells) {
      if (skipBodies && cell.station >= 0)
        continue;
      const auto seen = originalByte(cell, *ram, bodies);
      if (!seen)
        continue;
      ++modelled;
      const auto original = *seen;
      if (cell.flag ? (cell.value != 0) == (original != 0) : cell.value == original)
        continue;
      ++differences;
      char address[8], port_text[4], original_text[4];
      std::snprintf(address, sizeof address, "%04X", cell.addr);
      std::snprintf(port_text, sizeof port_text, "%02x", cell.value);
      std::snprintf(original_text, sizeof original_text, "%02x", original);
      const char *status = "mismatch";
      const auto found = known.find({current.name, from, to, address});
      if (found != known.end() && found->second.port == port_text &&
          found->second.original == original_text) {
        status = "known";
        found->second.used = true;
        ++totals.known;
      } else if (skipped(from)) {
        status = "skip";
        ++totals.skip;
      } else {
        ++totals.mismatch;
      }
      std::printf(
          "%s %s %s $%s %s %s %s %s\n",
          current.name.c_str(),
          from.c_str(),
          to.c_str(),
          address,
          cell.name.c_str(),
          port_text,
          original_text,
          status);
    }
    if (differences == 0)
      ++totals.match;
    if (verbose)
      std::printf(
          "# %s %s %s: %zu of %zu modelled bytes differ\n",
          current.name.c_str(),
          from.c_str(),
          to.c_str(),
          differences,
          modelled);
  }
}

} // namespace

int main(int argc, char **argv) {
  std::string vectors, only;
  bool verbose = false;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--vectors" && i + 1 < argc) {
      vectors = argv[++i];
    } else if (arg == "--case" && i + 1 < argc) {
      only = argv[++i];
    } else if (arg == "--verbose") {
      verbose = true;
    } else {
      std::fprintf(stderr, "usage: %s --vectors DIR [--case C] [--verbose]\n", argv[0]);
      return 2;
    }
  }
  if (vectors.empty()) {
    std::fprintf(stderr, "--vectors is required\n");
    return 2;
  }

  std::map<KnownKey, Known> known;
  for (const auto &row : readTsv(vectors + "/settlement-known.tsv", 9)) {
    if (only.empty() || row[0] == only)
      EOS_REQUIRE(
          known.emplace(KnownKey{row[0], row[1], row[2], row[3]}, Known{row[5], row[6], false})
              .second);
  }

  Totals totals;
  for (const auto &current : readCases(vectors + "/settlement-replay.tsv")) {
    if (only.empty() || current.name == only)
      replay(current, known, verbose, totals);
  }
  EOS_REQUIRE(totals.cases > 0);

  std::size_t stale = 0;
  for (const auto &[key, row] : known) {
    if (row.used)
      continue;
    ++stale;
    std::printf(
        "stale known row: %s %s %s $%s\n",
        std::get<0>(key).c_str(),
        std::get<1>(key).c_str(),
        std::get<2>(key).c_str(),
        std::get<3>(key).c_str());
  }
  std::printf(
      "replay: %zu cases, %zu pairs, %zu match, %zu known, %zu skip, %zu mismatch\n",
      totals.cases,
      totals.pairs,
      totals.match,
      totals.known,
      totals.skip,
      totals.mismatch);
  return totals.mismatch > 0 || stale > 0 ? 1 : 0;
}
