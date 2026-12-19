#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../model/Random.hpp"
#include "../model/RecordTypes.hpp"

namespace eos::state {

enum class StateError {
  kNone,
  kInvalidMagic,
  kIncompatibleMajorVersion,
  kTruncated,
  kInvalidEncoding,
  kCountOutOfBounds,
  kInvalidPrerequisite,
  kInvalidModuleCount,
  kInvalidPlayerReference,
  kDuplicateId,
};

struct GameState {
  // Version 0 denotes a state without playable-session metadata.
  struct PlayMetadata {
    std::uint8_t version{};
    std::uint8_t mission{};
    std::uint64_t seed{};
    std::array<std::uint8_t, 4> kinds{};
    std::array<std::uint8_t, 4> colors{};
    std::uint8_t ended{};
    std::uint8_t winners{};
  };

  eos::model::Mission mission;
  std::array<eos::model::Planet, 9> planets;
  std::array<eos::model::ModuleDefinition, 40> module_definitions;
  std::array<eos::model::Technology, 16> technologies;
  std::array<eos::model::VehicleDefinition, 32> vehicle_definitions;
  std::array<eos::model::Player, 4> players;
  std::array<std::uint8_t, 1024> source_gap_1e00{};
  std::array<std::uint8_t, 2560> source_gap_2800{};
  std::array<std::uint8_t, 1024> source_tail_3c00{};
  std::vector<eos::model::Station> stations;
  std::vector<eos::model::VehicleState> vehicles;
  std::vector<eos::model::Probe> probes;
  std::vector<eos::model::Account> accounts;
  std::vector<eos::model::MarketValue> market_values;
  eos::model::Progress progress;
  std::vector<eos::model::Event> events;
  std::vector<eos::model::NewsItem> news;
  std::int32_t score{};
  std::uint8_t quarter{};
  eos::model::Random random;
  std::array<std::uint8_t, 16384> source_opaque{};
  PlayMetadata play;
};

[[nodiscard]] StateError validate(const GameState &state) noexcept;
[[nodiscard]] GameState game_state_from_record(std::size_t mission_index);

using Blob = std::vector<std::uint8_t>;
struct SaveResult {
  Blob blob;
  StateError error{StateError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == StateError::kNone;
  }
};
struct LoadResult {
  StateError error{StateError::kNone};
  [[nodiscard]] explicit operator bool() const noexcept {
    return error == StateError::kNone;
  }
};

[[nodiscard]] SaveResult save(const GameState &state);
[[nodiscard]] LoadResult load(GameState &state, const Blob &blob);

}  // namespace eos::state
