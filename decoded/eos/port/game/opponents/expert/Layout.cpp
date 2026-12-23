#include "Layout.hpp"

namespace eos::game::opponents::expert {

using game::construction::FootprintCell;
using game::construction::kSideColumnStep;
using game::construction::kSideRowStep;

namespace {

constexpr std::array<int, 2> kSpines{4, 9};
constexpr int kCommandRow = 5;
constexpr int kCommandColumn = 5;

bool isSpine(int column) {
  return column == kSpines[0] || column == kSpines[1];
}

// The two cells between the Command module and the second spine, kept for a Life B.
bool isBridge(int row, int column) {
  return row == kCommandRow && (column == kCommandColumn + 2 || column == kCommandColumn + 3);
}

} // namespace

Shapes::Shapes(const eos::state::GameState &state) {
  for (std::size_t m = 0; m < cells_.size(); ++m) {
    const auto &definition = state.module_definitions[m];
    for (unsigned r = 0; r < 4; ++r) {
      cells_[m][r] = game::construction::footprint(
          definition.tiles, definition.connections, static_cast<game::construction::Rotation>(r));
    }
  }
}

std::optional<Layout::Fit>
Layout::fit(const std::vector<FootprintCell> &cells, int row, int column, bool onSpine) const {
  const auto inside = [](int r, int c) { return r >= 0 && c >= 0 && r < kSide && c < kSide; };
  for (const auto &cell : cells) {
    const int r = row + cell.row;
    const int c = column + cell.column;
    if (!inside(r, c) || isSpine(c) != onSpine || isBridge(r, c) ||
        (cells_[static_cast<std::size_t>(r * kSide + c)] & kTaken) != 0)
      return std::nullopt;
  }
  Fit result;
  for (const auto &cell : cells) {
    for (unsigned side = 0; side < 4; ++side) {
      const int r = row + cell.row + kSideRowStep[side];
      const int c = column + cell.column + kSideColumnStep[side];
      const bool port = (cell.sides & (1U << side)) != 0;
      if (!inside(r, c)) {
        ++result.contact;
        continue;
      }
      const auto neighbour = cells_[static_cast<std::size_t>(r * kSide + c)];
      if ((neighbour & kTaken) == 0) {
        if (port)
          ++result.opened;
        if (isSpine(c))
          ++result.contact; // a connector will stand there
        continue;
      }
      ++result.contact;
      if ((neighbour & (1U << ((side + 2) % 4))) != 0) {
        if (port)
          result.joined = true;
        else
          ++result.blocked;
      }
    }
  }
  return result;
}

std::optional<Layout::Spot> Layout::find(const Shapes &shapes, std::size_t module) const {
  // The Command module and the first Life B make the bridge between the spines.
  constexpr int kAnchor = kCommandRow * kSide + kCommandColumn;
  if (used_ == 0)
    return module == kCommand ? std::optional<Spot>(Spot{kAnchor, 0}) : std::nullopt;
  if (module == kLifeB && (cells_[kAnchor + 2] & kTaken) == 0)
    return Spot{kAnchor + 2, 0};
  std::optional<Spot> best;
  int bestScore = 0;
  for (unsigned rotation = 0; rotation < 4; ++rotation) {
    const auto &cells = shapes.of(module, rotation);
    for (int cell = 0; cell < kSide * kSide; ++cell) {
      const auto found = fit(cells, cell / kSide, cell % kSide, false);
      if (!found || !found->joined)
        continue;
      // A module that ends the row in the wide outer strip leaves the cells behind it out of
      // reach, so the outer strip is for wide modules and for modules one can dock behind.
      int behind = 0;
      if (found->opened == 0) {
        for (const auto &tile : cells) {
          const int column = cell % kSide + tile.column;
          const int row = cell / kSide + tile.row;
          for (int c = column - 1; column < kSpines[0] && c >= 0; --c) {
            if ((cells_[static_cast<std::size_t>(row * kSide + c)] & kTaken) != 0)
              break;
            ++behind;
          }
        }
      }
      const int score = 2 * found->contact - 5 * found->blocked + 3 * found->opened - 2 * behind;
      if (!best || score > bestScore) {
        best = Spot{static_cast<std::uint8_t>(cell), static_cast<std::uint8_t>(rotation)};
        bestScore = score;
      }
    }
  }
  return best;
}

std::optional<Layout::Spot> Layout::nextConnector(const Shapes &shapes) const {
  // Rows nearest the Command module first; each connector covers rows 2n and 2n + 1.
  for (const int row : {4, 6, 2, 8, 0, 10}) {
    for (const int column : kSpines) {
      for (unsigned rotation = 0; rotation < 4; ++rotation) {
        const auto &cells = shapes.of(kLongConnector, rotation);
        for (const int anchor : {row, row + 1}) {
          bool covers = true;
          for (const auto &cell : cells)
            covers = covers && cell.column == 0 && (anchor + cell.row) / 2 == row / 2 &&
                anchor + cell.row >= 0;
          if (!covers)
            continue;
          const auto found = fit(cells, anchor, column, true);
          if (found && found->joined)
            return Spot{
                static_cast<std::uint8_t>(anchor * kSide + column),
                static_cast<std::uint8_t>(rotation)};
        }
      }
    }
  }
  return std::nullopt;
}

void Layout::add(const Shapes &shapes, std::size_t module, Spot spot) {
  for (const auto &cell : shapes.of(module, spot.rotation)) {
    const int r = spot.cell / kSide + cell.row;
    const int c = spot.cell % kSide + cell.column;
    cells_.at(static_cast<std::size_t>(r * kSide + c)) =
        static_cast<std::uint8_t>(kTaken | cell.sides);
    ++used_;
  }
}

void Layout::remove(const Shapes &shapes, std::size_t module, Spot spot) {
  for (const auto &cell : shapes.of(module, spot.rotation)) {
    const int r = spot.cell / kSide + cell.row;
    const int c = spot.cell % kSide + cell.column;
    cells_[static_cast<std::size_t>(r * kSide + c)] = 0;
    --used_;
  }
}

} // namespace eos::game::opponents::expert
