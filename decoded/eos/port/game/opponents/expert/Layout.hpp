#pragma once

// Finds places for modules on a station grid, so that the Expert computer player (the simulated
// person of the balance tool) can build any mix of modules. The rules' own ConstructionService
// still places every module: this only proposes the cell and the rotation.
//
// The plan is the one the original's designers used for the computer's stations
// (data/generated/computer_plans.hpp): two spines of long connectors in columns 4 and 9,
// with modules docked in the strips of 4, 4 and 2 columns between them. The Command module
// and a Life module in one row join the two spines.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "../../../state/State.hpp"
#include "../../construction/Construction.hpp"

namespace eos::game::opponents::expert {

inline constexpr std::size_t kCommand = 0;
inline constexpr std::size_t kLogistics = 1;
inline constexpr std::size_t kStationPower = 2;
inline constexpr std::size_t kLifeB = 4;
inline constexpr std::size_t kLongConnector = 8;

// The footprint of every module at every rotation.
class Shapes {
public:
  explicit Shapes(const eos::state::GameState &state);
  [[nodiscard]] const std::vector<game::construction::FootprintCell> &of(
      std::size_t module,
      unsigned rotation) const {
    return cells_[module][rotation];
  }

private:
  std::array<std::array<std::vector<game::construction::FootprintCell>, 4>, 40> cells_;
};

class Layout {
public:
  struct Spot {
    std::uint8_t cell{};
    std::uint8_t rotation{};
  };

  // The tightest place for the module that joins the station and keeps off the spines; none
  // when nothing fits. The first module of a station must be the Command module.
  [[nodiscard]] std::optional<Spot> find(const Shapes &shapes, std::size_t module) const;

  // The next long connector of a spine; none when both spines are complete or not reached.
  [[nodiscard]] std::optional<Spot> nextConnector(const Shapes &shapes) const;

  // Throws std::out_of_range for a module that reaches beyond the grid (a damaged record).
  void add(const Shapes &shapes, std::size_t module, Spot spot);
  // Frees the cells of a module that was unloaded.
  void remove(const Shapes &shapes, std::size_t module, Spot spot);
  [[nodiscard]] std::size_t cellsUsed() const noexcept {
    return used_;
  }

private:
  static constexpr int kSide = static_cast<int>(game::construction::kGridWidth);
  static constexpr std::uint8_t kTaken = 0x80;

  struct Fit {
    int contact{}; // sides that touch a module or the edge
    int blocked{}; // docking ports of other modules covered without a match
    int opened{}; // own docking ports that face an empty cell
    bool joined{};
  };
  [[nodiscard]] std::optional<Fit> fit(
      const std::vector<game::construction::FootprintCell> &cells,
      int row,
      int column,
      bool onSpine) const;

  // Per cell: kTaken and the docking sides of the tile on it.
  std::array<std::uint8_t, 144> cells_{};
  std::size_t used_{};
};

} // namespace eos::game::opponents::expert
