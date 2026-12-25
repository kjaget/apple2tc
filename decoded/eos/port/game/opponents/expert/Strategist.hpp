#pragma once

// The Expert computer player, and the simulated person of the balance tool: a player that adapts
// to the values of the game instead of following a build order, so that it stays a fair judge
// after the values change. It asks the settlement steps themselves what a module would earn or
// research (Market, ResearchValue), and puts its money where the score at the end of the mission
// gains most.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Board.hpp"
#include "Layout.hpp"
#include "Rules.hpp"
#include "StreamRandom.hpp"

namespace eos::game::opponents::expert {

// An advanced station to complete, or a class one of the modular stations must have.
struct Project {
  std::uint8_t classCode{};
  Place place{};
};
// The stations that win a mission; empty for the missions won by technology points.
[[nodiscard]] std::vector<Project> missionGoal(std::size_t mission);

// The modules that a freighter carries to an advanced station.
inline constexpr std::size_t kFirstCargo = 27;
inline constexpr std::size_t kLastCargo = 37;

// How a player plays. The text form is "key=value,key=value" (see parsePolicy).
struct Policy {
  enum class Pricing { kFair, kBest };
  Pricing pricing{Pricing::kBest};
  bool trend{true}; // expects each demand index to repeat its last change
  double patience{1.0}; // how much of a module's income is expected to last from quarter to quarter
  double space{1.0}; // weight of station cells against money when purchases are ranked
  bool ads{};
  bool bank{true}; // keeps spare cash in savings
  bool borrow{true}; // takes the loans the bank allows, repays them to open a station
  // For the stations of a person, which the layout did not plan: a planned module counts only
  // when the rules take it there (opponents::playStandIn).
  bool checkPlaces{};
  // From quarter 2 on, with Shuttles from quarter 3 on, the share of its cash that it may use in a
  // quarter, once it has taken its savings out; the rest goes back into savings and stays there
  // until the next quarter.
  double spend{1.0};
  double cargo{1.0}; // with Shuttles the share of its cargo space that it fills in a quarter
  bool hospital{}; // may put Space Hospital modules on a grid
  bool labs{true}; // completes Science Labs and Construction Bases for the research phase
  bool random{}; // buys a random useful module instead of the best one
  int researchLast{-1}; // all modules research in the last n quarters; -1: decided by value
  double researchShare{}; // least share of each module type in research, every quarter
  int finds{}; // 1: always looks for Enhancements, 2: always for Breakthroughs, 0: the better one
  int maxStations{32};
  double cash{}; // mcr at the start on top of what the mission gives
  // 1: at the start of each turn everything but Strategist::Memory is rebuilt from the state, as
  // after loading a saved game. 2: the memory is lost too, but for Memory::opening.
  int forget{};
  std::vector<std::size_t> opening; // modules to buy first, in this order
  // Modules whose technology is researched early, in this order, from quarter `unlockFrom` on.
  std::vector<std::size_t> unlock;
  int unlockFrom{2};
  // For the player's n-th station: the class bits (1 Science Lab, 2 Communications Base,
  // 4 Life Sciences, 8 Transportation Base, 16 Construction Base) to complete before anything
  // else goes on it. The last entry holds for all later stations when `repeatPlan`.
  std::vector<unsigned> plan;
  bool repeatPlan{};
  std::array<double, kModules> bias{}; // factor on the value of each module; 0 = never buys it
  // Stations to complete as soon as possible (MissionGoals.cpp). Until they are, the score does
  // not matter.
  std::vector<Project> goal;
  bool missionGoal{}; // the stations of missionGoal()
  int grow{4}; // quarters of growth before everything goes into the goal
  int horizon{6}; // quarters ahead for which growth is planned
  double margin{1.1}; // levels researched for each one that is needed, against bad luck
  int slack{1}; // quarters before the end of the mission by which the goal should be reached
  int ahead{3}; // with Shuttles: loads the flights of so many coming quarters, at most 3

  Policy() {
    bias.fill(1.0);
  }
};
// Throws std::invalid_argument for an unknown key.
[[nodiscard]] Policy parsePolicy(const std::string &text);
// The same on a policy that exists: only the keys of the text change it.
void applyPolicy(Policy &policy, const std::string &text);

// What makes one expert computer player different from the next. Each leaves it about as strong.
enum class Habit : std::uint8_t {
  kAdvertises,
  kIgnoresTrend, // buys what the others leave
  kResearchesLater, // sells for longer than the others
  kResearchesEarlier,
  kLifeSciences, // on its second station, where others put a Transportation Base
  kNoStationPlan,
  kBiologist, // researches the Biology Lab early
  kLikesResourcePlatforms,
  kLikesShuttlePorts,
  kLikesCommunications,
  kPharmaceuticsFirst,
  kFillsStations, // opens a new one late
};
inline constexpr std::size_t kHabits = 12;
// Those that fit the game: on the way to a goal, nothing that changes the plan.
[[nodiscard]] std::vector<Habit> habitsFor(const state::GameState &state, unsigned lastQuarter);
// One or two of them.
[[nodiscard]] std::vector<Habit>
drawHabits(const state::GameState &state, unsigned lastQuarter, model::RandomSource &rng);
// The best known play for the mission and its length, with the habits: towards its goal where
// computersSeekGoal, else for points.
[[nodiscard]] Policy
expertPolicy(const state::GameState &state, unsigned lastQuarter, const std::vector<Habit> &habits);

// The station class bit the module counts for, 0 for none.
[[nodiscard]] unsigned classBitOf(std::size_t module);

// Score points per quarter of one module in research, by module type and Science Lab count,
// measured by running the research and technology steps.
class ResearchValue {
public:
  static constexpr std::size_t kMaxTries = 12;
  // What the two goals find per module and quarter; measured once per process.
  struct Finds {
    double enhancements{};
    double breakthroughs{};
  };
  // The share of what is found in each technology that still counts.
  using Scale = std::array<double, kTechnologies>;
  // Enhancements are found as the state's rules say (BalanceRules::equalGoals); `only`:
  // Policy::finds.
  explicit ResearchValue(const state::GameState &state, int only = 0);
  // The better goal's points.
  [[nodiscard]] double points(std::size_t module, std::size_t tries) const;
  [[nodiscard]] double points(std::size_t module, std::size_t tries, const Scale &scale) const;
  [[nodiscard]] bool breakthroughsBetter(std::size_t module, std::size_t tries) const;
  // Levels the module adds to the technology per quarter, with the better goal.
  [[nodiscard]] double levels(std::size_t module, std::size_t technology, std::size_t tries) const;

private:
  struct Yield {
    std::array<double, kTechnologies> points{};
    std::array<double, kTechnologies> levels{};
  };
  [[nodiscard]] double
  points(std::size_t module, std::size_t tries, std::size_t goal, const Scale &scale) const;
  [[nodiscard]] Finds findsOf(std::size_t tries, std::size_t goal) const;
  // The larger of the two goals' values, or that of the only goal.
  [[nodiscard]] double better(double enhancements, double breakthroughs) const noexcept;
  std::array<Yield, kModules> perEnhancement_{};
  std::array<Yield, kModules> perBreakthrough_{};
  bool fairGoals_{};
  int only_{};
};

// What the player's modules would earn in the coming settlement.
class Market {
public:
  Market(const Board &board, std::size_t player, bool trend);

  using Counts = std::array<int, kModules>;
  struct Offer {
    double income{}; // of all modules of the type, in ticks per quarter
    std::uint32_t charge{};
  };
  using Offers = std::array<Offer, kModules>;
  // The income with `counts` modules of each type in commerce, at the best charge or at the
  // fair one.
  [[nodiscard]] Offers offers(const Counts &counts, Policy::Pricing pricing);
  // The same for one type with `count` modules. A type's income does not depend on the other
  // types, so one run of the rules answers for all types with the same number of modules
  // beyond the counts given to startCounts(). A few such numbers are run and kept until a
  // strength changes; the income between two of them is on the line that joins them.
  void startCounts(const Counts &counts, Policy::Pricing pricing);
  [[nodiscard]] double income(std::size_t module, int count);
  [[nodiscard]] int strength(std::size_t technology) const;
  void setStrength(std::size_t technology, int strength);

private:
  [[nodiscard]] double incomeAt(std::size_t level, std::size_t module);
  void run(const Counts &counts, const std::array<std::uint32_t, kModules> &charges, Offers &best);
  state::GameState probe_;
  const Rules &rules_;
  std::size_t player_;
  std::array<std::uint32_t, kModules> fair_{};
  Counts start_{};
  Policy::Pricing pricing_{};
  static constexpr std::array<int, 14> kLevels{0, 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 64, 128, 512};
  std::array<std::optional<Offers>, kLevels.size()> levels_; // that many modules beyond start_
};

class Strategist {
public:
  Strategist(Policy policy, std::size_t player, const Shapes &shapes);

  // Plays one turn. `lastQuarter` is the number of the last quarter of the game. With Shuttles on
  // the turn places what the shuttles brought, and loads what the next turns will place; it starts
  // from the state, as with Policy::forget 1.
  void playTurn(Board &board, unsigned lastQuarter, model::RandomSource &choice);
  // Notes which stations of the goal are complete; `quarter` is the one in progress.
  void observe(const state::GameState &state, unsigned quarter);
  // The goal's stations: the quarter in which each was completed, 0 for not yet.
  struct Milestone {
    Project project;
    unsigned quarter{};
  };
  [[nodiscard]] const std::vector<Milestone> &milestones() const noexcept {
    return milestones_;
  }
  // What the goal still took at the end of the last turn, for the trace.
  struct Progress {
    double quarters{}; // the estimate
    double wealth{};
    double cost{};
    std::array<double, kTechnologies> levels{};
  };
  [[nodiscard]] const Progress &progress() const noexcept {
    return progress_;
  }

  // What a turn needs of the turns before it that the state does not hold.
  struct Memory {
    double deadline{1e9}; // the earliest win that was ever expected, as a quarter number
    double expected{}; // quarters to the win as estimated at the end of the last turn
    double reinvested{1}; // the share of the money that found a use in the last turn
    std::size_t opening{}; // how many modules of Policy::opening it is done with
  };
  [[nodiscard]] Memory memory() const noexcept {
    return {deadline_, progress_.quarters, reinvested_, opening_};
  }
  // Takes over from a player that remembered `memory`, or, without it, one that remembers nothing:
  // finds its stations, what stands on them and which of them the goal needs. A new object with
  // the same policy plays on as the old one would have.
  void recall(const state::GameState &state, const Memory &memory);

  [[nodiscard]] const std::array<int, kModules> &bought() const noexcept {
    return bought_;
  }
  [[nodiscard]] int adsBought() const noexcept {
    return ads_;
  }

private:
  void act(Board &board, unsigned lastQuarter, model::RandomSource &choice);
  // Throws when a station of the player has a plan of the computer's.
  void requireNoPlan(const state::GameState &state) const;
  // Whether a station of the goal is missing.
  [[nodiscard]] bool seeking() const;
  // Lists the stations of the goal, once per object.
  void nameTargets(const state::GameState &state);
  struct Totals {
    int life{};
    int gym{};
    int power{};
  };
  struct Step {
    std::size_t module{};
    Layout::Spot spot;
  };
  struct Site {
    std::size_t station{}; // index in state.stations
    Layout layout;
    Totals spare; // supply less demand
    unsigned classBits{}; // still to complete first
    std::array<bool, kModules> full{}; // the module no longer fits
    std::vector<Step> cargo; // aboard, for an advanced station at `bound`
    std::optional<Place> bound; // Low Earth: kept free for cargo
  };
  // The spare supply of the newest station; with no station that of a new one, which has none.
  [[nodiscard]] Totals lastSpare() const {
    return sites_.empty() ? Totals{} : sites_.back().spare;
  }
  struct Bundle {
    std::vector<Step> steps;
    std::uint32_t price{};
    Layout layout;
    Totals spare;
  };
  struct Candidate {
    // Module, kModules + technology for an ad, or kFirstClass + class bit for a class.
    std::size_t id{};
    std::size_t module{}; // what completes the class, `count` of them
    int count{1};
    double price{}; // with its share of the support modules
    double cells{}; // the same in station cells
    double tons{}; // the same in cargo space
    double upkeep{};
    double income{}; // what the next one adds per quarter
    double points{}; // per quarter in research
    double extra{}; // the same for the player's other modules, once they all research
    double keep{}; // what it is still worth at the end, in ticks
    double worth{}; // score points over the rest of the game
    double rank{};
  };

  [[nodiscard]] bool
  placeable(const state::GameState &state, const Site &site, const Bundle &bundle) const;

  // What is left of the modules that the shuttles brought.
  using Stock = std::array<std::uint16_t, kModules>;
  // What the module adds to the supply of its station.
  [[nodiscard]] Totals supplyOf(const state::GameState &state, std::size_t module, bool cargo)
      const;
  // With `stock` the support and the connectors come from there, and there is no bundle when it
  // lacks one.
  [[nodiscard]] std::optional<Bundle> bundleFor(
      const state::GameState &state,
      const Site &site,
      std::size_t module,
      bool cargo = false,
      const Stock *stock = nullptr) const;
  bool build(Board &board, Site &site, const Bundle &bundle);
  // The modules every station starts with.
  [[nodiscard]] std::vector<std::size_t> firstModules(const Board &board) const;
  bool startStation(Board &board, Site &site);
  // Gives a site that was started its part of Policy::plan and adds it to the sites.
  void addSite(Site site);
  // What a new station costs before anything useful stands on it: the licence, Command,
  // Logistics and the Life module that joins the connectors.
  [[nodiscard]] double newStationPrice(const state::GameState &state) const;
  // Pays the loans and opens a started station when `more` ticks would remain. All but a
  // freighter leave the slots free that the goal still needs.
  Site *newSite(Board &board, double more, bool freighter = false);
  void updateShadowPrices(const Board &board);
  [[nodiscard]] double supportPrice(const state::GameState &state, std::size_t module) const;
  [[nodiscard]] double supportUpkeep(const state::GameState &state, std::size_t module) const;
  // Cells of the module with its share of support modules and connectors.
  [[nodiscard]] double cellsOf(const state::GameState &state, std::size_t module) const;
  // The same in tons of cargo.
  [[nodiscard]] double tonsOf(const state::GameState &state, std::size_t module) const;
  // The cells still free, with those of the station that could be opened now.
  [[nodiscard]] double freeCells(const state::GameState &state) const;
  // Fills Candidate::worth and returns the value of one tick kept until the next quarter.
  // `terminal` is the value of a tick after the last of the quarters.
  double appraise(std::vector<Candidate> &candidates, unsigned quartersLeft, double terminal) const;
  static constexpr std::size_t kFirstClass = kModules + kTechnologies;
  enum class Purchase { kDone, kTooDear, kNoRoom };
  Purchase buyModule(Board &board, std::size_t module, double minimumLeft);
  void borrowAll(Board &board);
  // Buys what is worth more than the money. Returns what a tick will be worth next quarter.
  // `keep`: Candidate::keep of each module.
  double invest(
      Board &board,
      Market &market,
      Market::Counts &counts,
      unsigned quartersLeft,
      double terminal,
      const std::array<double, kModules> &keep,
      model::RandomSource &choice);
  void assignUses(Board &board, Market &market, double hold, unsigned quartersLeft);
  // Takes modules out of `selling` for the next technology of Policy::unlock.
  void researchUnlock(const Board &board, Market &market, Market::Counts &selling) const;
  // Sets the uses so that `selling` modules of each type sell, at the best charges.
  void applyUses(
      Board &board,
      Market &market,
      const Market::Counts &owned,
      const Market::Counts &selling);
  // Extra research tries of all modules, and of the modules 24-26.
  struct Tries {
    std::size_t labs{};
    std::size_t bases{};
    [[nodiscard]] std::size_t of(std::size_t module) const noexcept {
      return labs + (module >= 24 && module <= 26 ? bases : 0);
    }
  };
  [[nodiscard]] Tries triesOf(const Board &board) const;
  // Less than 1 for each technology that `counts` modules would bring near the end of its scale
  // before the mission ends, 0 when they reach it.
  [[nodiscard]] ResearchValue::Scale scaleLeft(
      const Board &board,
      const Market::Counts &counts,
      const Tries &tries,
      unsigned quartersLeft) const;
  // Lets modules sell that would push a technology beyond the end of its scale, or find nothing
  // that counts.
  void leaveFullTechnologies(
      const Board &board,
      const Market::Counts &owned,
      Market::Counts &selling) const;
  // Withdraws the savings, and puts back what Policy::spend leaves out.
  void takeMoney(Board &board);
  // The end of a turn: repays, and puts the rest of the cash into savings.
  void saveMoney(Board &board);
  // What a player that takes no loans owes: the settlement lent it for the operating costs.
  void repayAll(Board &board);

  // --- Shuttles ---
  // Starts the stations that were opened for a module on the way.
  void startWaiting(Board &board);
  // Places what the shuttles brought.
  void receive(Board &board);
  // The same with one of several orders of the modules.
  static constexpr std::size_t kOrders = 4;
  void placeStock(Board &board, std::size_t order);
  // Places one module of the type, with the support it needs, all from stock.
  bool placeReady(Board &board, std::size_t module);
  // Loads what the next turns will place.
  void loadShuttles(Board &board, unsigned lastQuarter, model::RandomSource &choice);

  // In Low Earth, not a Cargoliner: modules can be placed on it.
  [[nodiscard]] bool isHome(const state::GameState &state, const Site &site) const;

  // --- MissionGoals.cpp ---
  struct Target {
    Project project;
    std::optional<std::size_t> station; // once it is open
    bool done{};
  };
  // What the goal still takes.
  struct Outlook {
    double cost{}; // ticks
    double moneyLead{}; // quarters before the win by which most of it must be paid
    std::array<double, kTechnologies> levels{};
    std::array<double, kTechnologies> lead{}; // the same for each technology level
    double least{}; // quarters it takes in any case
    double stations{}; // still to open, each with a permit
    double shipLead{}; // quarters between the launch of the first freighter and the win
    bool shipping{}; // cargo for another place is missing
  };
  // What the player has to get there.
  struct Fleet {
    std::array<double, kModules> counts{};
    double wealth{}; // cash and savings less loans
    double upkeep{};
    double permits{1}; // for new stations, per quarter
    Tries tries;
  };
  class IncomeTable;
  void
  playGoalTurn(Board &board, Market &market, Market::Counts &counts, model::RandomSource &choice);
  void supplyGoal(Board &board);
  void repayForGoal(Board &board);
  [[nodiscard]] std::vector<std::array<int, kModules>> missingCargo(
      const state::GameState &state,
      bool loaded = true) const;
  [[nodiscard]] int levelsMissing(const state::GameState &state, std::size_t module) const;
  [[nodiscard]] bool cargoKnown(const Board &board, const Project &project) const;
  [[nodiscard]] Outlook outlook(const Board &board, const Tries &tries) const;
  [[nodiscard]] double oreQuarters(const state::GameState &state, bool working) const;
  bool openTarget(Board &board, Target &target, double reserve);
  void unloadCargo(Board &board);
  void loadCargo(Board &board);
  void loadShip(Board &board, Site &site, std::array<int, kModules> &missing);
  void shipCargo(Board &board);
  [[nodiscard]] Site *shipFor(Board &board, Place place, std::size_t module);
  // Where the goal needs a cargo module.
  [[nodiscard]] Place placeFor(std::size_t module) const;
  struct Load {
    int modules{};
    double price{}; // with the drive and the support it takes
  };
  [[nodiscard]] Load
  loadFor(const Board &board, const Site &site, std::array<int, kModules> missing) const;
  // The home station that needs the fewest modules of the type for the class bit, among those
  // that lack it and have the room.
  [[nodiscard]] Site *nearestTo(const Board &board, unsigned bit, std::size_t module);
  // How many modules of the type the station needs for the class.
  [[nodiscard]] int
  lackingFor(const Board &board, const Site &site, unsigned bit, std::size_t module) const;
  // Places up to `count` modules of the type on the station; how many it bought.
  int addTo(Board &board, Site &site, std::size_t module, int count);
  bool completeClass(Board &board, unsigned bit);
  [[nodiscard]] bool reachable(
      const IncomeTable &income,
      const Fleet &fleet,
      const Outlook &outlook,
      double quarters) const;
  struct Estimate {
    double quarters{}; // to the win
    double rank{}; // the same with a small share of every single delay, to compare purchases
  };
  [[nodiscard]] Estimate
  quartersToGoal(const Board &board, const IncomeTable &income, Fleet fleet, Outlook outlook) const;
  void openStations(Board &board);
  void reserveShip(Board &board, double quartersToLaunch);
  void investInGoal(Board &board, const IncomeTable &income, Market::Counts &counts, Fleet &fleet);
  [[nodiscard]] Fleet fleetOf(const Board &board, const Market::Counts &counts) const;
  void assignForGoal(Board &board, Market &market, const IncomeTable &income, const Fleet &fleet);

  Policy policy_;
  std::size_t player_;
  const Shapes &shapes_;
  std::optional<ResearchValue> research_;
  std::vector<Site> sites_;
  std::size_t opening_{}; // how many modules of Policy::opening are bought
  std::size_t opened_{};
  std::array<int, kModules> bought_{};
  int ads_{};
  std::vector<Target> targets_;
  std::vector<Milestone> milestones_;
  Progress progress_;
  double deadline_{1e9}; // the earliest win that was ever expected, as a quarter number
  // The share of the money that found a use in the last turn. Late in a long game, or with little
  // cargo space, there is more of it than the stations have room for.
  double reinvested_{1};
  // With Shuttles: the stations without a module, by index in state.stations.
  std::vector<std::size_t> waiting_;
  // Price, upkeep, cells and tons of one unit of life, gym and power.
  std::array<double, 3> unitPrice_{};
  std::array<double, 3> unitUpkeep_{};
  std::array<double, 3> unitCells_{};
  std::array<double, 3> unitTons_{};
  std::array<std::size_t, 3> unitModule_{};
};

} // namespace eos::game::opponents::expert
