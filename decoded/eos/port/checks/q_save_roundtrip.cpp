// A save keeps the whole game: after three played quarters every member of GameState
// survives save and load, and both games then run the same next quarter.
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Commerce.hpp"
#include "../game/queries/Research.hpp"
#include "../state/Rebalanced.hpp"
#include "ExpectedRules.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::NextQuarter;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::game::construction::Rotation;
using eos::game::construction::UseState;
using eos::state::GameState;
namespace q = eos::game::queries;

int differences = 0;

void differ(const std::string &name) {
  std::cout << "differs: " << name << '\n';
  ++differences;
}

#define SAME(member)             \
  do {                           \
    if (!(a.member == b.member)) \
      differ(prefix + #member);  \
  } while (false)

void compare(const GameState &a, const GameState &b) {
  std::string prefix = "mission.";
  SAME(mission.name.bytes);
  SAME(mission.const_07d0);
  SAME(mission.const_15);
  SAME(mission.flags);
  SAME(mission.value_20);
  SAME(mission.flag_31);
  SAME(mission.quarter_limit);
  SAME(mission.goal_a);
  SAME(mission.goal_b);
  for (std::size_t i = 0; i < a.planets.size(); ++i) {
    prefix = "planets[" + std::to_string(i) + "].";
    const auto &x = a.planets[i];
    const auto &y = b.planets[i];
    if (x.id != y.id || x.name.bytes != y.name.bytes || x.orbit != y.orbit ||
        x.value_20 != y.value_20 || x.locations != y.locations)
      differ(prefix + "record");
    for (std::size_t l = 0; l < x.sites.size(); ++l) {
      const auto &s = x.sites[l];
      const auto &t = y.sites[l];
      bool same = s.probe_type == t.probe_type && s.probe_points == t.probe_points &&
          s.probe_claimed == t.probe_claimed && s.pad_15 == t.pad_15;
      for (std::size_t e = 0; e < s.stations.size(); ++e) {
        const auto &u = s.stations[e];
        const auto &v = t.stations[e];
        same = same && u.required_class == v.required_class && u.type == v.type &&
            u.points == v.points && u.claimed == v.claimed && u.pad_04 == v.pad_04;
      }
      if (!same)
        differ(prefix + "sites[" + std::to_string(l) + "]");
    }
  }
  for (std::size_t i = 0; i < a.module_definitions.size(); ++i) {
    prefix = "module_definitions[" + std::to_string(i) + "].";
    const auto &x = a.module_definitions[i];
    const auto &y = b.module_definitions[i];
    if (x.id != y.id || x.name.bytes != y.name.bytes || x.crew != y.crew || x.life != y.life ||
        x.galley_gym != y.galley_gym || x.power != y.power || x.mass != y.mass ||
        x.cargo_needed != y.cargo_needed ||
        x.prerequisite_technology != y.prerequisite_technology ||
        x.prerequisite_letter != y.prerequisite_letter ||
        x.prerequisite_number != y.prerequisite_number || x.connections != y.connections ||
        x.tiles != y.tiles)
      differ(prefix + "record");
    if (x.purchase_price != y.purchase_price)
      differ(prefix + "purchase_price");
    if (x.operating_cost != y.operating_cost)
      differ(prefix + "operating_cost");
    if (x.operating_cost_last != y.operating_cost_last)
      differ(prefix + "operating_cost_last");
    if (x.base_charge != y.base_charge)
      differ(prefix + "base_charge");
    if (x.first_operating_cost != y.first_operating_cost)
      differ(prefix + "first_operating_cost");
    if (x.first_purchase_price != y.first_purchase_price)
      differ(prefix + "first_purchase_price");
  }
  for (std::size_t i = 0; i < a.technologies.size(); ++i) {
    prefix = "technologies[" + std::to_string(i) + "].";
    const auto &x = a.technologies[i];
    const auto &y = b.technologies[i];
    if (x.id != y.id || x.name.bytes != y.name.bytes)
      differ(prefix + "record");
#define FIELD(member)          \
  if (!(x.member == y.member)) \
  differ(prefix + #member)
    FIELD(demand);
    FIELD(demand_previous);
    FIELD(growth_factor);
    FIELD(value_c);
    FIELD(value_d);
    FIELD(weight);
    FIELD(sponsor);
    FIELD(spread);
    FIELD(level_letter);
    FIELD(level_progress);
    FIELD(ad_strength);
    FIELD(ads_bought);
    FIELD(modules);
  }
  for (std::size_t i = 0; i < a.vehicle_definitions.size(); ++i) {
    prefix = "vehicle_definitions[" + std::to_string(i) + "].";
    const auto &x = a.vehicle_definitions[i];
    const auto &y = b.vehicle_definitions[i];
    if (x.id != y.id || x.name.bytes != y.name.bytes)
      differ(prefix + "record");
    FIELD(cargo_slots);
    FIELD(flight_counter);
  }
  for (std::size_t i = 0; i < a.players.size(); ++i) {
    prefix = "players[" + std::to_string(i) + "].";
    const auto &x = a.players[i];
    const auto &y = b.players[i];
    if (x.id != y.id)
      differ(prefix + "id");
    FIELD(name.bytes);
    FIELD(cash);
    FIELD(last_quarter_cash);
    FIELD(savings);
    FIELD(loans);
    FIELD(tech_points);
    FIELD(mission_points);
    FIELD(type);
    FIELD(module_count);
    FIELD(module_count_prev);
    FIELD(ready_stock);
    FIELD(research_count);
    FIELD(research_count_prev);
    FIELD(enhancements);
    FIELD(breakthroughs);
    FIELD(research_goal);
    FIELD(use_percent);
    FIELD(charge);
    FIELD(charge_last_quarter);
  }
  if (a.stations.size() != b.stations.size())
    differ("stations.size");
  for (std::size_t i = 0; i < a.stations.size() && i < b.stations.size(); ++i) {
    prefix = "stations[" + std::to_string(i) + "].";
    const auto &x = a.stations[i];
    const auto &y = b.stations[i];
    FIELD(id);
    FIELD(planet);
    FIELD(name);
    FIELD(station_class);
    FIELD(complete);
    FIELD(start_quarter);
    FIELD(owner);
    FIELD(arrival);
    FIELD(location);
    FIELD(computer_plan);
    FIELD(computer_build_step);
    FIELD(crew);
    FIELD(life.demand);
    FIELD(life.supply);
    FIELD(galley_gym.demand);
    FIELD(galley_gym.supply);
    FIELD(power.demand);
    FIELD(power.supply);
    FIELD(fuel);
    FIELD(ore_units);
    FIELD(delivery_counters);
    FIELD(module_cells);
    FIELD(state_cells);
    FIELD(pad_header_06);
    FIELD(pad_header_11);
    FIELD(pad_body_14);
  }
  if (a.vehicles.size() != b.vehicles.size())
    differ("vehicles.size");
  for (std::size_t i = 0; i < a.vehicles.size() && i < b.vehicles.size(); ++i) {
    prefix = "vehicles[" + std::to_string(i) + "].";
    const auto &x = a.vehicles[i];
    const auto &y = b.vehicles[i];
    FIELD(definition);
    FIELD(owner);
    FIELD(type);
    FIELD(flight_number);
    FIELD(launch_quarter);
    FIELD(pad_03);
    FIELD(cargo);
    FIELD(cargo_owner);
    FIELD(loads);
  }
  if (a.probes.size() != b.probes.size())
    differ("probes.size");
  for (std::size_t i = 0; i < a.probes.size() && i < b.probes.size(); ++i) {
    prefix = "probes[" + std::to_string(i) + "].";
    const auto &x = a.probes[i];
    const auto &y = b.probes[i];
    FIELD(id);
    FIELD(owner);
    FIELD(quarters_to_arrival);
    FIELD(world);
    FIELD(body);
  }
  if (a.gifts.size() != b.gifts.size())
    differ("gifts.size");
  for (std::size_t i = 0; i < a.gifts.size() && i < b.gifts.size(); ++i) {
    prefix = "gifts[" + std::to_string(i) + "].";
    const auto &x = a.gifts[i];
    const auto &y = b.gifts[i];
    FIELD(giver);
    FIELD(recipient);
    FIELD(kind);
    FIELD(item);
    FIELD(amount);
    FIELD(letter);
    FIELD(progress);
  }
  if (a.gift_results.size() != b.gift_results.size())
    differ("gift_results.size");
  for (std::size_t i = 0; i < a.gift_results.size() && i < b.gift_results.size(); ++i) {
    prefix = "gift_results[" + std::to_string(i) + "].";
    const auto &x = a.gift_results[i];
    const auto &y = b.gift_results[i];
    FIELD(giver);
    FIELD(recipient);
    FIELD(kind);
    FIELD(item);
    FIELD(amount);
    FIELD(letter);
    FIELD(progress);
    FIELD(arrived);
  }
  if (a.news.size() != b.news.size())
    differ("news.size");
  for (std::size_t i = 0; i < a.news.size() && i < b.news.size(); ++i) {
    prefix = "news[" + std::to_string(i) + "].";
    const auto &x = a.news[i];
    const auto &y = b.news[i];
    FIELD(id);
    FIELD(opaque);
  }
  for (std::size_t i = 0; i < a.play.experts.size(); ++i) {
    prefix = "play.experts[" + std::to_string(i) + "].";
    const auto &x = a.play.experts[i];
    const auto &y = b.play.experts[i];
    FIELD(habits);
    FIELD(deadline);
    FIELD(expected);
    FIELD(reinvested);
    FIELD(opening);
    FIELD(failed_turns);
  }
#undef FIELD
  prefix.clear();
  SAME(score);
  SAME(quarter);
  SAME(random.state());
  SAME(play.version);
  SAME(play.mission);
  SAME(play.seed);
  SAME(play.kinds);
  SAME(play.colors);
  SAME(play.levels);
  SAME(play.ended);
  SAME(play.winners);
  SAME(play.shuttles);
  SAME(play.sponsors);
  SAME(play.ads);
  SAME(play.own_technology_spread);
  SAME(play.rebalanced);
  SAME(play.station_permits);
  SAME(play.growth_random);
  SAME(play.difficulty);
}

#undef SAME

void compareRows(const Controller &a, const Controller &b) {
  for (std::size_t p = 0; p < 4; ++p) {
    const auto player = "[" + std::to_string(p) + "]";
    const auto commerce = q::commerceRows(a.game(), p);
    const auto commerceLoaded = q::commerceRows(b.game(), p);
    bool same = commerce.size() == commerceLoaded.size();
    for (std::size_t i = 0; same && i < commerce.size(); ++i) {
      const auto &x = commerce[i];
      const auto &y = commerceLoaded[i];
      same = x.id == y.id && x.name == y.name && x.count == y.count &&
          x.usePercent == y.usePercent && x.charge == y.charge && x.chargedLast == y.chargedLast &&
          x.opCostEach == y.opCostEach && x.totalOp == y.totalOp && x.expect == y.expect &&
          x.receive == y.receive && x.profit.has_value() == y.profit.has_value() &&
          (!x.profit || x.profit->ticks() == y.profit->ticks());
    }
    if (!same)
      differ("commerceRows" + player);
    const auto research = q::researchRows(a.game(), p);
    const auto researchLoaded = q::researchRows(b.game(), p);
    same = research.size() == researchLoaded.size();
    for (std::size_t i = 0; same && i < research.size(); ++i) {
      const auto &x = research[i];
      const auto &y = researchLoaded[i];
      same = x.id == y.id && x.name == y.name && x.count == y.count &&
          x.opCostEach == y.opCostEach && x.totalOp == y.totalOp &&
          x.enhancements == y.enhancements && x.breakthroughs == y.breakthroughs &&
          x.goal == y.goal && x.sponsored == y.sponsored;
    }
    if (!same)
      differ("researchRows" + player);
  }
}

template <typename C>
C forPlayer0() {
  C out;
  out.player = 0;
  return out;
}

// Places the module wherever it first fits on station 0 and sets it to Commerce.
bool placeInCommerce(Controller &controller, std::size_t module) {
  for (std::size_t row = 0; row < 12; ++row) {
    for (std::size_t column = 0; column < 12; ++column) {
      for (unsigned rotation = 0; rotation < 4; ++rotation) {
        auto place = forPlayer0<eos::game::PlaceModule>();
        place.module = module;
        place.row = row;
        place.column = column;
        place.rotation = static_cast<Rotation>(rotation);
        if (!controller.process(Command{place}))
          continue;
        auto use = forPlayer0<eos::game::ChangeUse>();
        use.cell = row * 12 + column;
        use.use = UseState::kCommerce;
        return controller.process(Command{use}).allowed;
      }
    }
  }
  return false;
}

void roundTrip(bool rebalanced) {
  Controller controller;
  SetupGame setup;
  setup.rebalanced = rebalanced;
  if (rebalanced)
    setup.difficulty = eos::game::MissionDifficulty::kHard;
  setup.mission = 1;
  using eos::game::ComputerLevel;
  // A person's level is ignored and saved as Novice.
  setup.players[0] = {"Ann", PlayerKind::kHuman, {}, ComputerLevel::kSkilled};
  setup.players[1] = {"Bob", PlayerKind::kComputer, {}, ComputerLevel::kAverage};
  setup.players[2] = {"Cid", PlayerKind::kComputer, {}, ComputerLevel::kAdvanced};
  setup.players[3] = {"Dee", PlayerKind::kComputer, {}, ComputerLevel::kExpert};
  setup.shuttles = false; // modules are bought on the spot
  setup.sponsors = true;
  setup.ads = true;
  EOS_REQUIRE(controller.process(Command{setup}));
  for (const auto &[module, row, column, rotation] :
       {std::array<unsigned, 4>{0, 4, 4, 0}, {1, 4, 6, 0}, {2, 3, 4, 3}}) {
    auto place = forPlayer0<eos::game::PlaceModule>();
    place.module = module;
    place.row = row;
    place.column = column;
    place.rotation = static_cast<Rotation>(rotation);
    EOS_REQUIRE(controller.process(Command{place}));
  }
  {
    GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(90000);
    // What an Expert remembers, and Average to Advanced in a mission with a goal.
    state.play.experts[2] = {0x0802, 14250000, 3750000, 812500, 1, 2};
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
    compare(state, controller.game().state());
  }
  std::size_t placed = 0;
  for (std::size_t module = 9; module <= 28; ++module)
    placed += placeInCommerce(controller, module) ? 1 : 0;
  std::cout << "commerce modules placed: " << placed << '\n';
  EOS_REQUIRE(placed > 0);
  for (int quarter = 0; quarter < 3; ++quarter) {
    for (std::size_t module : {std::size_t{9}, std::size_t{11}, std::size_t{12}}) {
      auto charge = forPlayer0<eos::game::SetCharge>();
      charge.module = module;
      charge.increase = true;
      charge.amount = eos::model::Megacredits::from_ticks_unchecked(10);
      EOS_REQUIRE(controller.process(Command{charge}));
    }
    EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  }

  // Not vacuous: the player's use percentages and last charges are set.
  const auto &ann = controller.game().state().players[0];
  bool used = false;
  for (std::size_t m = 9; m <= 28; ++m)
    used = used || ann.use_percent[m - eos::model::Player::kFirstCommerceType] != 0;
  EOS_REQUIRE(used);
  EOS_REQUIRE(ann.charge_last_quarter[0].ticks() != 0);

  const auto saved = controller.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  Controller loaded;
  EOS_REQUIRE(static_cast<bool>(loaded.load(saved.blob)));
  compare(controller.game().state(), loaded.game().state());
  compareRows(controller, loaded);
  requireRules(controller.game().state().play.rules, rebalanced);
  requireRules(loaded.game().state().play.rules, rebalanced);
  EOS_REQUIRE((loaded.game().state().play.levels == std::array<std::uint8_t, 4>{0, 1, 3, 4}));
  EOS_REQUIRE(loaded.game().playerSetups()[2].level == ComputerLevel::kAdvanced);

  EOS_REQUIRE(controller.process(Command{NextQuarter{}}));
  EOS_REQUIRE(loaded.process(Command{NextQuarter{}}));
  if (controller.save().blob != loaded.save().blob)
    differ("save after the next quarter");
  compare(controller.game().state(), loaded.game().state());
  compareRows(controller, loaded);

  if (rebalanced) {
    // Not vacuous: a price the option set has risen since, and the load kept the rise.
    auto table = eos::state::game_state_from_record(setup.mission);
    table.play.mission = static_cast<std::uint8_t>(setup.mission);
    eos::state::applyRebalanced(table);
    const auto rose = [&table](const GameState &state) {
      std::size_t count = 0;
      for (std::size_t m = 9; m <= 26; ++m)
        count += state.module_definitions[m].purchase_price.ticks() >
            table.module_definitions[m].purchase_price.ticks();
      return count;
    };
    EOS_REQUIRE(rose(controller.game().state()) != 0);
    EOS_REQUIRE(rose(loaded.game().state()) == rose(controller.game().state()));
  }
}

} // namespace

int main() {
  roundTrip(false);
  roundTrip(true);

  if (differences != 0) {
    std::cerr << differences << " differences\n";
    return 1;
  }
  std::cout << "q_save_roundtrip passed\n";
  return 0;
}
