#include "Difficulty.hpp"
#include "Rebalanced.hpp"
#include "State.hpp"

#include <algorithm>
#include <cstring>

#include "../data/generated/records.hpp"

namespace eos::state {
namespace {

// Major 2: definitions, provenance bytes and ids are not saved (review T19).
// Major 5: station grids use the original footprint turn and connection sides
// (construction::footprint); a major-4 grid means other cells.
// There is one format: a blob of any other major or minor version is refused.
constexpr std::uint16_t kMajor = 5;
constexpr std::uint16_t kMinor = 0;
constexpr std::size_t kMaxBlobBytes = 2 * 1024 * 1024;
constexpr std::size_t kMaxVariableCount = 4096;

class Writer {
 public:
  void u8(std::uint8_t value) { field(&value, 1); }
  void u16(std::uint16_t value) {
    std::array<std::uint8_t, 2> bytes{
        {static_cast<std::uint8_t>(value),
         static_cast<std::uint8_t>(value >> 8U)}};
    field(bytes.data(), bytes.size());
  }
  void u32(std::uint32_t value) {
    std::array<std::uint8_t, 4> bytes{
        {static_cast<std::uint8_t>(value),
         static_cast<std::uint8_t>(value >> 8U),
         static_cast<std::uint8_t>(value >> 16U),
         static_cast<std::uint8_t>(value >> 24U)}};
    field(bytes.data(), bytes.size());
  }
  void i32(std::int32_t value) { u32(static_cast<std::uint32_t>(value)); }
  void money(const eos::model::Megacredits &value) { u32(value.ticks()); }
  void bytes(const std::uint8_t *data, std::size_t size) { field(data, size); }
  template <std::size_t N>
  void bytes(const std::array<std::uint8_t, N> &value) {
    bytes(value.data(), value.size());
  }
  void bytes(const std::vector<std::uint8_t> &value) {
    bytes(value.data(), value.size());
  }
  Blob take() { return std::move(bytes_); }

 private:
  void field(const std::uint8_t *data, std::size_t size) {
    header_size(static_cast<std::uint32_t>(size));
    bytes_.insert(bytes_.end(), data, data + size);
  }
  void header_size(std::uint32_t size) {
    bytes_.push_back(static_cast<std::uint8_t>(size));
    bytes_.push_back(static_cast<std::uint8_t>(size >> 8U));
    bytes_.push_back(static_cast<std::uint8_t>(size >> 16U));
    bytes_.push_back(static_cast<std::uint8_t>(size >> 24U));
  }
  Blob bytes_;
};

class Reader {
 public:
  explicit Reader(const Blob &blob, std::size_t offset)
      : blob_(blob), offset_(offset) {}

  [[nodiscard]] StateError u8(std::uint8_t &value) {
    const auto field = begin(1);
    if (!field) return error_;
    value = blob_[offset_++];
    return StateError::kNone;
  }
  [[nodiscard]] StateError u16(std::uint16_t &value) {
    const auto field = begin(2);
    if (!field) return error_;
    value = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(blob_[offset_]) |
        static_cast<std::uint16_t>(blob_[offset_ + 1] << 8U));
    offset_ += 2;
    return StateError::kNone;
  }
  [[nodiscard]] StateError u32(std::uint32_t &value) {
    const auto field = begin(4);
    if (!field) return error_;
    value = static_cast<std::uint32_t>(blob_[offset_]) |
            (static_cast<std::uint32_t>(blob_[offset_ + 1]) << 8U) |
            (static_cast<std::uint32_t>(blob_[offset_ + 2]) << 16U) |
            (static_cast<std::uint32_t>(blob_[offset_ + 3]) << 24U);
    offset_ += 4;
    return StateError::kNone;
  }
  [[nodiscard]] StateError i32(std::int32_t &value) {
    std::uint32_t raw{};
    auto error = u32(raw);
    if (error != StateError::kNone) return error;
    value = static_cast<std::int32_t>(raw);
    return StateError::kNone;
  }
  [[nodiscard]] StateError money(eos::model::Megacredits &value) {
    std::uint32_t ticks{};
    auto error = u32(ticks);
    if (error == StateError::kNone) {
      value = eos::model::Megacredits::from_ticks_unchecked(ticks);
    }
    return error;
  }
  template <std::size_t N>
  [[nodiscard]] StateError bytes(std::array<std::uint8_t, N> &value) {
    const auto field = begin(N);
    if (!field) return error_;
    std::copy_n(blob_.data() + offset_, N, value.data());
    offset_ += N;
    return StateError::kNone;
  }
  [[nodiscard]] StateError bytes(std::vector<std::uint8_t> &value) {
    std::size_t size = 0;
    const auto field = variable_begin(size);
    if (!field) return error_;
    value.assign(blob_.data() + offset_, blob_.data() + offset_ + size);
    offset_ += size;
    return StateError::kNone;
  }
  [[nodiscard]] StateError count(std::size_t &value) {
    std::uint32_t raw{};
    auto error = u32(raw);
    if (error != StateError::kNone) return error;
    if (raw > kMaxVariableCount) {
      error_ = StateError::kCountOutOfBounds;
      return error_;
    }
    value = raw;
    return StateError::kNone;
  }
  [[nodiscard]] bool complete() const noexcept {
    return offset_ == blob_.size() && error_ == StateError::kNone;
  }

 private:
  [[nodiscard]] bool begin(std::size_t size) {
    std::size_t actual = 0;
    if (!variable_begin(actual) || actual != size) {
      error_ = StateError::kInvalidEncoding;
      return false;
    }
    return true;
  }
  [[nodiscard]] bool variable_begin(std::size_t &size) {
    if (blob_.size() - offset_ < 4) {
      error_ = StateError::kTruncated;
      return false;
    }
    const std::uint32_t raw =
        static_cast<std::uint32_t>(blob_[offset_]) |
        (static_cast<std::uint32_t>(blob_[offset_ + 1]) << 8U) |
        (static_cast<std::uint32_t>(blob_[offset_ + 2]) << 16U) |
        (static_cast<std::uint32_t>(blob_[offset_ + 3]) << 24U);
    offset_ += 4;
    if (raw > blob_.size() - offset_ || raw > kMaxBlobBytes) {
      error_ = StateError::kTruncated;
      return false;
    }
    size = static_cast<std::size_t>(raw);
    return true;
  }

  const Blob &blob_;
  std::size_t offset_;
  StateError error_{StateError::kNone};
};

template <std::size_t N>
void write_money_array(Writer &writer,
                       const std::array<eos::model::Megacredits, N> &values) {
  writer.u32(static_cast<std::uint32_t>(values.size()));
  for (const auto &value : values) writer.money(value);
}

template <std::size_t N>
StateError read_money_array(
    Reader &reader, std::array<eos::model::Megacredits, N> &values) {
  std::size_t count{};
  auto error = reader.count(count);
  if (error != StateError::kNone) return error;
  if (count != N) return StateError::kInvalidEncoding;
  for (auto &value : values) {
    error = reader.money(value);
    if (error != StateError::kNone) return error;
  }
  return StateError::kNone;
}

template <std::size_t N>
void write_words(Writer &writer, const std::array<std::uint16_t, N> &values) {
  for (const auto value : values)
    writer.u16(value);
}

template <std::size_t N>
StateError read_words(Reader &reader, std::array<std::uint16_t, N> &values) {
  for (auto &value : values) {
    const auto error = reader.u16(value);
    if (error != StateError::kNone)
      return error;
  }
  return StateError::kNone;
}

void write_play(Writer &writer, const GameState &state) {
  writer.u8(state.play.version);
  writer.u8(state.play.mission);
  writer.u16(state.play.seed);
  writer.bytes(state.play.kinds);
  writer.bytes(state.play.colors);
  writer.bytes(state.play.levels);
  for (const auto &expert : state.play.experts) {
    writer.u16(expert.habits);
    writer.u32(expert.deadline);
    writer.u32(expert.expected);
    writer.u32(expert.reinvested);
    writer.u8(expert.opening);
    writer.u16(expert.failed_turns);
  }
  writer.u8(state.play.ended);
  writer.u8(state.play.winners);
  writer.u8(state.play.shuttles ? 1 : 0);
  writer.u8(state.play.sponsors ? 1 : 0);
  writer.u8(state.play.ads ? 1 : 0);
  writer.u8(state.play.own_technology_spread ? 1 : 0);
  writer.u8(state.play.rebalanced ? 1 : 0);
  writer.bytes(state.play.station_permits);
  writer.u8(state.play.growth_random); // $6F
  writer.u8(static_cast<std::uint8_t>(state.play.difficulty));
}

// Only canonical state is written: the definitions (mission, planets, module,
// technology and vehicle tables, the player ids) come from play.mission on load.
#define EOS_READ(expression)                    \
  do {                                          \
    const StateError read_error = (expression); \
    if (read_error != StateError::kNone)        \
      return read_error;                        \
  } while (false)

// Every field of a station; the grid and pads as their bytes.
void write_station(Writer &writer, const eos::model::Station &station) {
  writer.bytes(std::vector<std::uint8_t>(station.name.begin(), station.name.end()));
  writer.u8(station.station_class);
  writer.u8(station.complete ? 1 : 0);
  writer.u8(station.start_quarter);
  writer.u8(station.owner);
  writer.u8(station.arrival);
  writer.u8(station.location);
  writer.u8(station.computer_plan);
  writer.u8(station.computer_build_step);
  writer.u16(station.crew);
  for (const auto *totals : {&station.life, &station.galley_gym, &station.power}) {
    writer.u16(totals->demand);
    writer.u16(totals->supply);
  }
  writer.u8(station.fuel);
  writer.u8(station.ore_units);
  writer.bytes(station.delivery_counters);
  writer.bytes(station.module_cells);
  writer.bytes(station.state_cells);
  writer.bytes(station.pad_header_06);
  writer.bytes(station.pad_header_11);
  writer.bytes(station.pad_body_14);
}

StateError read_station(Reader &reader, eos::model::Station &station) {
  std::vector<std::uint8_t> name;
  EOS_READ(reader.bytes(name));
  if (name.size() > eos::model::Station::kNameMax)
    return StateError::kInvalidEncoding;
  station.name.assign(name.begin(), name.end());
  EOS_READ(reader.u8(station.station_class));
  std::uint8_t complete{};
  EOS_READ(reader.u8(complete));
  if (complete > 1)
    return StateError::kInvalidEncoding;
  station.complete = complete != 0;
  EOS_READ(reader.u8(station.start_quarter));
  EOS_READ(reader.u8(station.owner));
  EOS_READ(reader.u8(station.arrival));
  EOS_READ(reader.u8(station.location));
  EOS_READ(reader.u8(station.computer_plan));
  EOS_READ(reader.u8(station.computer_build_step));
  EOS_READ(reader.u16(station.crew));
  for (auto *totals : {&station.life, &station.galley_gym, &station.power}) {
    EOS_READ(reader.u16(totals->demand));
    EOS_READ(reader.u16(totals->supply));
  }
  EOS_READ(reader.u8(station.fuel));
  EOS_READ(reader.u8(station.ore_units));
  EOS_READ(reader.bytes(station.delivery_counters));
  EOS_READ(reader.bytes(station.module_cells));
  EOS_READ(reader.bytes(station.state_cells));
  EOS_READ(reader.bytes(station.pad_header_06));
  EOS_READ(reader.bytes(station.pad_header_11));
  EOS_READ(reader.bytes(station.pad_body_14));
  return StateError::kNone;
}

// The planets' location entries: a Search Life New Game re-rolls them, so they are not
// the mission record's.
void write_sites(Writer &writer, const GameState &state) {
  for (const auto &planet : state.planets) {
    for (const auto &site : planet.sites) {
      writer.u8(site.probe_type);
      writer.u8(site.probe_points);
      writer.u8(site.probe_claimed);
      for (const auto &entry : site.stations) {
        writer.u8(entry.required_class);
        writer.u8(entry.type);
        writer.u8(entry.points);
        writer.u8(entry.claimed);
        writer.bytes(entry.pad_04);
      }
      writer.u8(site.pad_15);
    }
  }
}

StateError read_sites(Reader &reader, GameState &state) {
  for (auto &planet : state.planets) {
    for (auto &site : planet.sites) {
      EOS_READ(reader.u8(site.probe_type));
      EOS_READ(reader.u8(site.probe_points));
      EOS_READ(reader.u8(site.probe_claimed));
      for (auto &entry : site.stations) {
        EOS_READ(reader.u8(entry.required_class));
        EOS_READ(reader.u8(entry.type));
        EOS_READ(reader.u8(entry.points));
        EOS_READ(reader.u8(entry.claimed));
        EOS_READ(reader.bytes(entry.pad_04));
      }
      EOS_READ(reader.u8(site.pad_15));
    }
  }
  return StateError::kNone;
}

void write_state(Writer &writer, const GameState &state) {
  write_play(writer, state);
  write_sites(writer, state);
  for (const auto &technology : state.technologies) {
    // The fields the settlement changes (turn.md 4.3 steps 5 and 11), in record order.
    writer.u32(technology.demand);
    writer.u32(technology.demand_previous);
    writer.u32(technology.growth_factor);
    writer.u8(technology.sponsor);
    writer.bytes(technology.level_letter);
    writer.bytes(technology.level_progress);
    for (const auto part : technology.level_part)
      writer.u32(part);
    writer.bytes(technology.ad_strength); // the ad byte of op 68
    for (const auto points : technology.ads_bought)
      writer.u16(points);
  }
  // Byte +$0F of the shuttle-type records, which the quarter end's topic news sets
  // (turn.md 4.1 step 2).
  for (const auto &vehicle : state.vehicle_definitions)
    writer.u8(vehicle.flight_counter);
  // Settlement step 13 raises each module type's cost, op_cost and op_cost of last
  // quarter (+$1C, +$20, +$24; turn.md 4.3 step 13).
  for (const auto &module : state.module_definitions) {
    writer.money(module.purchase_price);
    writer.money(module.operating_cost);
    writer.money(module.operating_cost_last);
  }
  for (const auto &player : state.players) {
    writer.bytes(player.name.bytes);
    writer.money(player.cash);
    writer.money(player.last_quarter_cash);
    writer.money(player.savings);
    writer.money(player.loans);
    writer.u16(player.tech_points);
    writer.u16(player.mission_points);
    writer.u8(eos::model::raw(player.type));
    write_words(writer, player.module_count);
    write_words(writer, player.module_count_prev);
    write_words(writer, player.ready_stock);
    write_words(writer, player.research_count);
    write_words(writer, player.research_count_prev);
    write_words(writer, player.enhancements);
    write_words(writer, player.breakthroughs);
    writer.bytes(player.research_goal);
    writer.bytes(player.use_percent);
    write_money_array(writer, player.charge);
    write_money_array(writer, player.charge_last_quarter);
  }
  writer.u32(static_cast<std::uint32_t>(state.stations.size()));
  for (const auto &station : state.stations) {
    writer.u16(station.id.value());
    writer.u8(eos::model::raw(station.planet));
    write_station(writer, station);
  }
  writer.u32(static_cast<std::uint32_t>(state.vehicles.size()));
  for (const auto &vehicle : state.vehicles) {
    writer.u8(vehicle.definition.value());
    writer.u8(vehicle.owner.value());
    writer.u8(vehicle.type);
    writer.u8(vehicle.flight_number);
    writer.u8(vehicle.launch_quarter);
    writer.u8(vehicle.pad_03);
    writer.bytes(vehicle.cargo);
    writer.bytes(vehicle.cargo_owner);
    writer.u32(static_cast<std::uint32_t>(vehicle.loads.size()));
    for (const auto &load : vehicle.loads) {
      writer.u8(load.player);
      writer.u8(load.module);
    }
  }
  writer.u32(static_cast<std::uint32_t>(state.probes.size()));
  for (const auto &probe : state.probes) {
    writer.u16(probe.id.value());
    writer.u8(probe.owner.value());
    writer.u8(probe.quarters_to_arrival);
    writer.u8(probe.world);
    writer.u8(probe.body);
  }
  writer.u32(static_cast<std::uint32_t>(state.gifts.size()));
  for (const auto &gift : state.gifts) {
    writer.u8(gift.giver);
    writer.u8(gift.recipient);
    writer.u8(static_cast<std::uint8_t>(gift.kind));
    writer.u8(gift.item);
    writer.money(gift.amount);
    writer.u8(gift.letter);
    writer.u8(gift.progress);
  }
  writer.u32(static_cast<std::uint32_t>(state.gift_results.size()));
  for (const auto &gift : state.gift_results) {
    writer.u8(gift.giver);
    writer.u8(gift.recipient);
    writer.u8(static_cast<std::uint8_t>(gift.kind));
    writer.u8(gift.item);
    writer.money(gift.amount);
    writer.u8(gift.letter);
    writer.u8(gift.progress);
    writer.u8(gift.arrived ? 1 : 0);
  }
  writer.u32(static_cast<std::uint32_t>(state.news.size()));
  for (const auto &news : state.news) {
    writer.u16(news.id.value());
    writer.bytes(news.opaque);
  }
  writer.i32(state.score);
  writer.u8(state.quarter);
  writer.bytes(state.random.state());
}

StateError read_play(Reader &reader, GameState &state) {
  EOS_READ(reader.u8(state.play.version));
  EOS_READ(reader.u8(state.play.mission));
  EOS_READ(reader.u16(state.play.seed));
  EOS_READ(reader.bytes(state.play.kinds));
  EOS_READ(reader.bytes(state.play.colors));
  EOS_READ(reader.bytes(state.play.levels));
  for (const auto level : state.play.levels) {
    if (level > 4)
      return StateError::kInvalidEncoding;
  }
  for (auto &expert : state.play.experts) {
    EOS_READ(reader.u16(expert.habits));
    EOS_READ(reader.u32(expert.deadline));
    EOS_READ(reader.u32(expert.expected));
    EOS_READ(reader.u32(expert.reinvested));
    EOS_READ(reader.u8(expert.opening));
    EOS_READ(reader.u16(expert.failed_turns));
  }
  EOS_READ(reader.u8(state.play.ended));
  EOS_READ(reader.u8(state.play.winners));
  std::uint8_t flags[5]{};
  for (auto &flag : flags) {
    EOS_READ(reader.u8(flag));
    if (flag > 1)
      return StateError::kInvalidEncoding;
  }
  state.play.shuttles = flags[0] != 0;
  state.play.sponsors = flags[1] != 0;
  state.play.ads = flags[2] != 0;
  state.play.own_technology_spread = flags[3] != 0;
  state.play.rebalanced = flags[4] != 0;
  EOS_READ(reader.bytes(state.play.station_permits));
  EOS_READ(reader.u8(state.play.growth_random));
  std::uint8_t difficulty{};
  EOS_READ(reader.u8(difficulty));
  if (difficulty > static_cast<std::uint8_t>(MissionDifficulty::kHard))
    return StateError::kInvalidEncoding;
  state.play.difficulty = static_cast<MissionDifficulty>(difficulty);
  return StateError::kNone;
}

StateError read_state(Reader &reader, GameState &state) {
  GameState resolved;
  EOS_READ(read_play(reader, resolved));
  if (resolved.play.mission >= eos::data::kGameStates.size())
    return StateError::kInvalidEncoding;
  state = game_state_from_record(resolved.play.mission);
  state.play = resolved.play;
  if (state.play.rebalanced)
    applyRebalanced(state); // before the saved prices are read
  setTimeLimit(state);
  EOS_READ(read_sites(reader, state));
  for (auto &technology : state.technologies) {
    EOS_READ(reader.u32(technology.demand));
    EOS_READ(reader.u32(technology.demand_previous));
    EOS_READ(reader.u32(technology.growth_factor));
    EOS_READ(reader.u8(technology.sponsor));
    EOS_READ(reader.bytes(technology.level_letter));
    EOS_READ(reader.bytes(technology.level_progress));
    for (auto &part : technology.level_part)
      EOS_READ(reader.u32(part));
    EOS_READ(reader.bytes(technology.ad_strength));
    for (auto &points : technology.ads_bought)
      EOS_READ(reader.u16(points));
  }
  for (auto &vehicle : state.vehicle_definitions)
    EOS_READ(reader.u8(vehicle.flight_counter));
  for (auto &module : state.module_definitions) {
    EOS_READ(reader.money(module.purchase_price));
    EOS_READ(reader.money(module.operating_cost));
    EOS_READ(reader.money(module.operating_cost_last));
  }
  for (auto &player : state.players) {
    EOS_READ(reader.bytes(player.name.bytes));
    EOS_READ(reader.money(player.cash));
    EOS_READ(reader.money(player.last_quarter_cash));
    EOS_READ(reader.money(player.savings));
    EOS_READ(reader.money(player.loans));
    EOS_READ(reader.u16(player.tech_points));
    EOS_READ(reader.u16(player.mission_points));
    std::uint8_t type{};
    EOS_READ(reader.u8(type));
    player.type = static_cast<eos::model::PlayerType>(type);
    EOS_READ(read_words(reader, player.module_count));
    EOS_READ(read_words(reader, player.module_count_prev));
    EOS_READ(read_words(reader, player.ready_stock));
    EOS_READ(read_words(reader, player.research_count));
    EOS_READ(read_words(reader, player.research_count_prev));
    EOS_READ(read_words(reader, player.enhancements));
    EOS_READ(read_words(reader, player.breakthroughs));
    EOS_READ(reader.bytes(player.research_goal));
    EOS_READ(reader.bytes(player.use_percent));
    EOS_READ(read_money_array(reader, player.charge));
    EOS_READ(read_money_array(reader, player.charge_last_quarter));
  }
  std::size_t count{};
  EOS_READ(reader.count(count));
  state.stations.resize(count);
  for (auto &station : state.stations) {
    std::uint16_t id{};
    std::uint8_t planet{};
    EOS_READ(reader.u16(id));
    EOS_READ(reader.u8(planet));
    station.id = eos::model::StationId(id);
    station.planet = static_cast<eos::model::PlanetId>(planet);
    EOS_READ(read_station(reader, station));
  }
  EOS_READ(reader.count(count));
  state.vehicles.resize(count);
  for (auto &vehicle : state.vehicles) {
    std::uint8_t definition{}, owner{};
    EOS_READ(reader.u8(definition));
    EOS_READ(reader.u8(owner));
    vehicle.definition = eos::model::VehicleDefinitionId(definition);
    vehicle.owner = eos::model::PlayerId(owner);
    EOS_READ(reader.u8(vehicle.type));
    EOS_READ(reader.u8(vehicle.flight_number));
    EOS_READ(reader.u8(vehicle.launch_quarter));
    EOS_READ(reader.u8(vehicle.pad_03));
    EOS_READ(reader.bytes(vehicle.cargo));
    EOS_READ(reader.bytes(vehicle.cargo_owner));
    std::size_t loads{};
    EOS_READ(reader.count(loads));
    vehicle.loads.resize(loads);
    for (auto &load : vehicle.loads) {
      EOS_READ(reader.u8(load.player));
      EOS_READ(reader.u8(load.module));
    }
  }
  EOS_READ(reader.count(count));
  state.probes.resize(count);
  for (auto &probe : state.probes) {
    std::uint16_t id{};
    std::uint8_t owner{};
    EOS_READ(reader.u16(id));
    EOS_READ(reader.u8(owner));
    probe.id = eos::model::ProbeId(id);
    probe.owner = eos::model::PlayerId(owner);
    EOS_READ(reader.u8(probe.quarters_to_arrival));
    EOS_READ(reader.u8(probe.world));
    EOS_READ(reader.u8(probe.body));
  }
  EOS_READ(reader.count(count));
  state.gifts.resize(count);
  for (auto &gift : state.gifts) {
    std::uint8_t kind{};
    EOS_READ(reader.u8(gift.giver));
    EOS_READ(reader.u8(gift.recipient));
    EOS_READ(reader.u8(kind));
    gift.kind = static_cast<Gift::Kind>(kind);
    EOS_READ(reader.u8(gift.item));
    EOS_READ(reader.money(gift.amount));
    EOS_READ(reader.u8(gift.letter));
    EOS_READ(reader.u8(gift.progress));
  }
  EOS_READ(reader.count(count));
  state.gift_results.resize(count);
  for (auto &gift : state.gift_results) {
    std::uint8_t kind{};
    std::uint8_t arrived{};
    EOS_READ(reader.u8(gift.giver));
    EOS_READ(reader.u8(gift.recipient));
    EOS_READ(reader.u8(kind));
    gift.kind = static_cast<Gift::Kind>(kind);
    EOS_READ(reader.u8(gift.item));
    EOS_READ(reader.money(gift.amount));
    EOS_READ(reader.u8(gift.letter));
    EOS_READ(reader.u8(gift.progress));
    EOS_READ(reader.u8(arrived));
    if (arrived > 1)
      return StateError::kInvalidEncoding;
    gift.arrived = arrived != 0;
  }
  EOS_READ(reader.count(count));
  state.news.resize(count);
  for (auto &news : state.news) {
    std::uint16_t id{};
    EOS_READ(reader.u16(id));
    news.id = eos::model::NewsId(id);
    EOS_READ(reader.bytes(news.opaque));
  }
  EOS_READ(reader.i32(state.score));
  EOS_READ(reader.u8(state.quarter));
  eos::model::RngState rng{};
  EOS_READ(reader.bytes(rng));
  state.random.restore(rng);
  if (!reader.complete()) return StateError::kInvalidEncoding;
  return validate(state);
}

#undef EOS_READ

std::uint16_t read_header_u16(const Blob &blob, std::size_t offset) {
  return static_cast<std::uint16_t>(
      static_cast<std::uint16_t>(blob[offset]) |
      static_cast<std::uint16_t>(blob[offset + 1] << 8U));
}

}  // namespace

SaveResult save(const GameState &state) {
  if (validate(state) != StateError::kNone) {
    return {{}, validate(state)};
  }
  Blob blob{'E', 'O', 'S', 'P', static_cast<std::uint8_t>(kMajor),
            static_cast<std::uint8_t>(kMajor >> 8U),
            static_cast<std::uint8_t>(kMinor),
            static_cast<std::uint8_t>(kMinor >> 8U)};
  Writer writer;
  write_state(writer, state);
  auto fields = writer.take();
  blob.insert(blob.end(), fields.begin(), fields.end());
  return {std::move(blob), StateError::kNone};
}

LoadResult load(GameState &state, const Blob &blob) {
  if (blob.size() < 8 || blob[0] != 'E' || blob[1] != 'O' ||
      blob[2] != 'S' || blob[3] != 'P') {
    return {StateError::kInvalidMagic};
  }
  const std::uint16_t major = read_header_u16(blob, 4);
  if (major != kMajor) return {StateError::kIncompatibleMajorVersion};
  const std::uint16_t minor = read_header_u16(blob, 6);
  if (minor != kMinor)
    return {StateError::kInvalidEncoding};
  if (blob.size() > kMaxBlobBytes) return {StateError::kCountOutOfBounds};
  GameState decoded;
  Reader reader(blob, 8);
  const StateError error = read_state(reader, decoded);
  if (error != StateError::kNone) return {error};
  state = std::move(decoded);
  return {};
}

}  // namespace eos::state
