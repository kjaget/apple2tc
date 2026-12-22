#include "State.hpp"

#include <algorithm>
#include <cstring>

#include "../data/generated/records.hpp"

namespace eos::state {
namespace {

// Major 2: definitions, provenance bytes and ids are not saved (review T19).
// Major 5: station grids use the original footprint turn and connection sides
// (construction::footprint); a major-4 grid means other cells.
constexpr std::uint16_t kMajor = 5;
// Minor 1 appends the economy block (write_economy): $6F and each technology's demand
// index now and before, growth factor and sponsor. A minor-0 save loads with the
// mission record's values (demand 200.0, factor 0: drawn at the next settlement).
// Minor 2 appends byte +$0F of the 32 shuttle-type records, which the quarter end's
// topic news sets (turn.md 4.1 step 2); before minor 2 it is the mission record's.
// Minor 3 appends each module type's cost, op_cost and op_cost of last quarter (+$1C,
// +$20, +$24), which settlement step 13 raises (turn.md 4.3 step 13); before minor 3
// they are the mission record's.
constexpr std::uint16_t kMinor = 3;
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
void write_u32_array(Writer &writer, const std::array<std::uint32_t, N> &values) {
  writer.u32(static_cast<std::uint32_t>(values.size()));
  for (const auto value : values) writer.u32(value);
}

template <std::size_t N>
StateError read_u32_array(Reader &reader, std::array<std::uint32_t, N> &values) {
  std::size_t count{};
  auto error = reader.count(count);
  if (error != StateError::kNone) return error;
  if (count != N) return StateError::kInvalidEncoding;
  for (auto &value : values) {
    error = reader.u32(value);
    if (error != StateError::kNone) return error;
  }
  return StateError::kNone;
}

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

void write_play(Writer &writer, const GameState &state) {
  writer.u8(state.play.version);
  writer.u8(state.play.mission);
  writer.u32(static_cast<std::uint32_t>(state.play.seed));
  writer.u32(static_cast<std::uint32_t>(state.play.seed >> 32U));
  writer.bytes(state.play.kinds);
  writer.bytes(state.play.colors);
  writer.u8(state.play.ended);
  writer.u8(state.play.winners);
  writer.u8(state.play.shuttles ? 1 : 0);
  writer.u8(state.play.sponsors ? 1 : 0);
  writer.u8(state.play.ads ? 1 : 0);
  writer.u8(state.play.own_technology_spread ? 1 : 0);
  writer.bytes(state.play.station_permits);
}

// Minor 1: the values the settlement changes in the technology records (turn.md 4.3
// steps 5 and 11) and $6F.
void write_economy(Writer &writer, const GameState &state) {
  writer.u8(state.play.growth_random);
  for (const auto &technology : state.technologies) {
    writer.u32(technology.value_a_opaque);
    writer.u32(technology.value_b_opaque);
    writer.u32(technology.growth_factor());
    writer.u8(technology.const_64);
  }
  std::array<std::uint8_t, 32> flags{};
  for (std::size_t r = 0; r < flags.size(); ++r)
    flags[r] = state.vehicle_definitions[r].flight_counter;
  writer.bytes(flags);
  for (const auto &module : state.module_definitions) {
    writer.money(module.purchase_price);
    writer.money(module.operating_cost);
    writer.money(module.operating_cost_copy);
  }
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
    writer.bytes(technology.level_letter_opaque);
    writer.bytes(technology.pad_34);
    writer.bytes(technology.level_number_opaque); // +$38+p, the ad byte of op 68
  }
  for (const auto &player : state.players) {
    writer.bytes(player.name.bytes);
    writer.money(player.cash);
    writer.money(player.last_quarter_cash);
    writer.bytes(player.pad_1a);
    for (const auto count : player.module_count_prev)
      writer.u16(count);
    writer.bytes(player.pad_c8);
    writer.bytes(player.research_goal);
    write_money_array(writer, player.charges_1);
  }
  writer.u32(static_cast<std::uint32_t>(state.stations.size()));
  for (const auto &station : state.stations) {
    writer.u16(station.id.value());
    writer.u8(eos::model::raw(station.planet));
    write_station(writer, station);
    writer.u32(static_cast<std::uint32_t>(station.modules.size()));
    for (const auto &module : station.modules) {
      writer.u8(module.definition.value());
      writer.bytes(module.opaque);
    }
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
  }
  writer.u32(static_cast<std::uint32_t>(state.probes.size()));
  for (const auto &probe : state.probes) {
    writer.u16(probe.id.value());
    writer.u8(probe.owner.value());
    writer.u8(probe.quarters_to_arrival);
    writer.u8(probe.world);
    writer.u8(probe.body);
  }
  writer.u32(static_cast<std::uint32_t>(state.accounts.size()));
  for (const auto &account : state.accounts) {
    writer.u16(account.id.value());
    writer.u8(account.owner.value());
    writer.money(account.cash);
    writer.money(account.savings);
    writer.money(account.loans);
    writer.bytes(account.opaque);
  }
  writer.u32(static_cast<std::uint32_t>(state.market_values.size()));
  for (const auto &market : state.market_values) {
    writer.u8(market.module.value());
    writer.money(market.value);
  }
  writer.u16(state.progress.completed);
  writer.bytes(state.progress.opaque);
  writer.u32(static_cast<std::uint32_t>(state.events.size()));
  for (const auto &event : state.events) {
    writer.u16(event.id.value());
    writer.bytes(event.opaque);
  }
  writer.u32(static_cast<std::uint32_t>(state.news.size()));
  for (const auto &news : state.news) {
    writer.u16(news.id.value());
    writer.bytes(news.opaque);
  }
  writer.i32(state.score);
  writer.u8(state.quarter);
  writer.bytes(state.random.state());
  write_economy(writer, state);
}

StateError read_play(Reader &reader, GameState &state) {
  std::uint32_t low{}, high{};
  EOS_READ(reader.u8(state.play.version));
  EOS_READ(reader.u8(state.play.mission));
  EOS_READ(reader.u32(low));
  EOS_READ(reader.u32(high));
  state.play.seed = static_cast<std::uint64_t>(low) | (static_cast<std::uint64_t>(high) << 32U);
  EOS_READ(reader.bytes(state.play.kinds));
  EOS_READ(reader.bytes(state.play.colors));
  EOS_READ(reader.u8(state.play.ended));
  EOS_READ(reader.u8(state.play.winners));
  std::uint8_t flags[4]{};
  for (auto &flag : flags) {
    EOS_READ(reader.u8(flag));
    if (flag > 1)
      return StateError::kInvalidEncoding;
  }
  state.play.shuttles = flags[0] != 0;
  state.play.sponsors = flags[1] != 0;
  state.play.ads = flags[2] != 0;
  state.play.own_technology_spread = flags[3] != 0;
  EOS_READ(reader.bytes(state.play.station_permits));
  return StateError::kNone;
}

StateError read_state(Reader &reader, GameState &state, std::uint16_t minor) {
  GameState resolved;
  EOS_READ(read_play(reader, resolved));
  if (resolved.play.mission >= eos::data::kGameStates.size())
    return StateError::kInvalidEncoding;
  state = game_state_from_record(resolved.play.mission);
  state.play = resolved.play;
  EOS_READ(read_sites(reader, state));
  for (auto &technology : state.technologies) {
    EOS_READ(reader.bytes(technology.level_letter_opaque));
    EOS_READ(reader.bytes(technology.pad_34));
    EOS_READ(reader.bytes(technology.level_number_opaque));
  }
  for (auto &player : state.players) {
    EOS_READ(reader.bytes(player.name.bytes));
    EOS_READ(reader.money(player.cash));
    EOS_READ(reader.money(player.last_quarter_cash));
    EOS_READ(reader.bytes(player.pad_1a));
    for (auto &module_count : player.module_count_prev)
      EOS_READ(reader.u16(module_count));
    EOS_READ(reader.bytes(player.pad_c8));
    EOS_READ(reader.bytes(player.research_goal));
    EOS_READ(read_money_array(reader, player.charges_1));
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
    std::size_t module_count{};
    EOS_READ(reader.count(module_count));
    if (module_count > state.module_definitions.size()) {
      return StateError::kInvalidModuleCount;
    }
    station.modules.resize(module_count);
    for (auto &module : station.modules) {
      std::uint8_t definition{};
      EOS_READ(reader.u8(definition));
      module.definition = eos::model::ModuleDefinitionId(definition);
      EOS_READ(reader.bytes(module.opaque));
    }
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
  state.accounts.resize(count);
  for (auto &account : state.accounts) {
    std::uint16_t id{};
    std::uint8_t owner{};
    EOS_READ(reader.u16(id));
    EOS_READ(reader.u8(owner));
    account.id = eos::model::AccountId(id);
    account.owner = eos::model::PlayerId(owner);
    EOS_READ(reader.money(account.cash));
    EOS_READ(reader.money(account.savings));
    EOS_READ(reader.money(account.loans));
    EOS_READ(reader.bytes(account.opaque));
  }
  EOS_READ(reader.count(count));
  if (count > state.module_definitions.size()) return StateError::kCountOutOfBounds;
  state.market_values.resize(count);
  for (auto &market : state.market_values) {
    std::uint8_t module{};
    EOS_READ(reader.u8(module));
    market.module = eos::model::ModuleDefinitionId(module);
    EOS_READ(reader.money(market.value));
  }
  EOS_READ(reader.u16(state.progress.completed));
  EOS_READ(reader.bytes(state.progress.opaque));
  EOS_READ(reader.count(count));
  state.events.resize(count);
  for (auto &event : state.events) {
    std::uint16_t id{};
    EOS_READ(reader.u16(id));
    event.id = eos::model::EventId(id);
    EOS_READ(reader.bytes(event.opaque));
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
  if (minor >= 1) {
    EOS_READ(reader.u8(state.play.growth_random));
    for (auto &technology : state.technologies) {
      std::uint32_t factor{};
      EOS_READ(reader.u32(technology.value_a_opaque));
      EOS_READ(reader.u32(technology.value_b_opaque));
      EOS_READ(reader.u32(factor));
      technology.set_growth_factor(factor);
      EOS_READ(reader.u8(technology.const_64));
    }
  }
  if (minor >= 2) {
    std::array<std::uint8_t, 32> flags{};
    EOS_READ(reader.bytes(flags));
    for (std::size_t r = 0; r < flags.size(); ++r)
      state.vehicle_definitions[r].flight_counter = flags[r];
  }
  if (minor >= 3) {
    for (auto &module : state.module_definitions) {
      std::uint32_t cost{}, op_cost{}, op_cost_last{};
      EOS_READ(reader.u32(cost));
      EOS_READ(reader.u32(op_cost));
      EOS_READ(reader.u32(op_cost_last));
      module.purchase_price = eos::model::Megacredits::from_ticks_unchecked(cost);
      module.operating_cost = eos::model::Megacredits::from_ticks_unchecked(op_cost);
      module.operating_cost_copy = eos::model::Megacredits::from_ticks_unchecked(op_cost_last);
    }
  }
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
  if (minor > kMinor) return {StateError::kInvalidEncoding};
  if (blob.size() > kMaxBlobBytes) return {StateError::kCountOutOfBounds};
  GameState decoded;
  Reader reader(blob, 8);
  const StateError error = read_state(reader, decoded, minor);
  if (error != StateError::kNone) return {error};
  state = std::move(decoded);
  return {};
}

}  // namespace eos::state
