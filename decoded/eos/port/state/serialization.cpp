#include "State.hpp"

#include <algorithm>
#include <cstring>

namespace eos::state {
namespace {

constexpr std::uint16_t kMajor = 1;
constexpr std::uint16_t kMinor = 1;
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

void write_state(Writer &writer, const GameState &state) {
  const auto &mission = state.mission;
  writer.bytes(mission.name.bytes);
  writer.u16(mission.const_07d0);
  writer.u32(mission.const_15);
  writer.bytes(mission.target_opaque);
  writer.u16(mission.flags);
  writer.bytes(mission.pad_1c);
  write_u32_array(writer, mission.value_20);
  writer.bytes(mission.pad_30);
  writer.u8(mission.flag_31);
  writer.bytes(mission.pad_32);
  writer.u8(mission.quarter_limit);
  writer.bytes(mission.pad_3a);
  writer.bytes(mission.text_opaque);
  writer.bytes(mission.pad_cc);
  for (const auto &planet : state.planets) {
    writer.u8(eos::model::raw(planet.id));
    writer.bytes(planet.name.bytes);
    writer.bytes(planet.pad_12);
    writer.u8(planet.index_opaque);
    writer.bytes(planet.pad_14);
    writer.u8(static_cast<std::uint8_t>(planet.byte_opaque));
    writer.bytes(planet.pad_18);
    write_u32_array(writer, planet.value_20);
    writer.bytes(planet.pad_30);
    writer.bytes(planet.locations);
    writer.bytes(planet.map_opaque);
  }
  for (const auto &module : state.module_definitions) {
    writer.u8(module.id.value());
    writer.bytes(module.name.bytes);
    writer.u8(module.crew);
    writer.u8(static_cast<std::uint8_t>(module.life));
    writer.u8(static_cast<std::uint8_t>(module.galley_gym));
    writer.u8(static_cast<std::uint8_t>(module.power));
    writer.u8(module.mass);
    writer.u8(module.cargo_needed);
    writer.u8(module.prerequisite_technology);
    writer.u8(module.prerequisite_letter);
    writer.u8(module.prerequisite_number);
    writer.bytes(module.pad_1b);
    writer.money(module.purchase_price);
    writer.money(module.operating_cost);
    writer.money(module.operating_cost_copy);
    writer.money(module.base_charge);
    writer.bytes(module.opaque_2c);
    writer.bytes(module.tiles_opaque);
  }
  writer.bytes(state.source_gap_1e00);
  for (const auto &technology : state.technologies) {
    writer.u8(technology.id.value());
    writer.bytes(technology.name.bytes);
    writer.u32(technology.value_a_opaque);
    writer.u32(technology.value_b_opaque);
    writer.bytes(technology.pad_18);
    writer.u16(technology.varying_opaque);
    writer.u32(technology.value_c_opaque);
    writer.u32(technology.value_d_opaque);
    writer.bytes(technology.pad_24);
    writer.u8(technology.weight_placeholder_opaque);
    writer.u8(technology.const_64);
    writer.u8(technology.byte_2e_opaque);
    writer.bytes(technology.pad_2f);
    writer.bytes(technology.level_letter_opaque);
    writer.bytes(technology.pad_34);
    writer.bytes(technology.level_number_opaque);
    writer.bytes(technology.ids_opaque);
  }
  for (const auto &vehicle : state.vehicle_definitions) {
    writer.u8(vehicle.id.value());
    writer.bytes(vehicle.name.bytes);
    writer.u16(vehicle.value_opaque);
  }
  writer.bytes(state.source_gap_2800);
  for (const auto &player : state.players) {
    writer.u8(player.id.value());
    writer.bytes(player.name.bytes);
    writer.money(player.cash);
    writer.money(player.last_quarter_cash);
    writer.bytes(player.pad_1a);
    writer.bytes(player.flags_opaque);
    writer.bytes(player.pad_1cc);
    write_money_array(writer, player.charges_1);
    write_money_array(writer, player.charges_2);
  }
  writer.bytes(state.source_tail_3c00);
  writer.u32(static_cast<std::uint32_t>(state.stations.size()));
  for (const auto &station : state.stations) {
    writer.u16(station.id.value());
    writer.u8(eos::model::raw(station.planet));
    writer.bytes(station.metadata);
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
    writer.bytes(vehicle.opaque);
  }
  writer.u32(static_cast<std::uint32_t>(state.probes.size()));
  for (const auto &probe : state.probes) {
    writer.u16(probe.id.value());
    writer.u8(probe.owner.value());
    writer.bytes(probe.opaque);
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
  writer.bytes(state.source_opaque);
  writer.u8(state.play.version);
  writer.u8(state.play.mission);
  writer.u32(static_cast<std::uint32_t>(state.play.seed));
  writer.u32(static_cast<std::uint32_t>(state.play.seed >> 32U));
  writer.bytes(state.play.kinds);
  writer.bytes(state.play.colors);
  writer.u8(state.play.ended);
  writer.u8(state.play.winners);
}

#define EOS_READ(expression)                         \
  do {                                              \
    const StateError read_error = (expression);     \
    if (read_error != StateError::kNone) return read_error; \
  } while (false)

StateError read_state(Reader &reader, GameState &state, std::uint16_t minor) {
  auto &mission = state.mission;
  EOS_READ(reader.bytes(mission.name.bytes));
  EOS_READ(reader.u16(mission.const_07d0));
  EOS_READ(reader.u32(mission.const_15));
  EOS_READ(reader.bytes(mission.target_opaque));
  EOS_READ(reader.u16(mission.flags));
  EOS_READ(reader.bytes(mission.pad_1c));
  EOS_READ(read_u32_array(reader, mission.value_20));
  EOS_READ(reader.bytes(mission.pad_30));
  EOS_READ(reader.u8(mission.flag_31));
  EOS_READ(reader.bytes(mission.pad_32));
  EOS_READ(reader.u8(mission.quarter_limit));
  EOS_READ(reader.bytes(mission.pad_3a));
  EOS_READ(reader.bytes(mission.text_opaque));
  EOS_READ(reader.bytes(mission.pad_cc));
  for (auto &planet : state.planets) {
    std::uint8_t id{};
    EOS_READ(reader.u8(id));
    EOS_READ(reader.bytes(planet.name.bytes));
    planet.id = static_cast<eos::model::PlanetId>(id);
    EOS_READ(reader.bytes(planet.pad_12));
    EOS_READ(reader.u8(planet.index_opaque));
    EOS_READ(reader.bytes(planet.pad_14));
    EOS_READ(reader.u8(id));
    planet.byte_opaque = static_cast<std::int8_t>(id);
    EOS_READ(reader.bytes(planet.pad_18));
    EOS_READ(read_u32_array(reader, planet.value_20));
    EOS_READ(reader.bytes(planet.pad_30));
    EOS_READ(reader.bytes(planet.locations));
    EOS_READ(reader.bytes(planet.map_opaque));
  }
  for (auto &module : state.module_definitions) {
    std::uint8_t id{};
    EOS_READ(reader.u8(id));
    module.id = eos::model::ModuleDefinitionId(id);
    EOS_READ(reader.bytes(module.name.bytes));
    EOS_READ(reader.u8(module.crew));
    EOS_READ(reader.u8(id));
    module.life = static_cast<std::int8_t>(id);
    EOS_READ(reader.u8(id));
    module.galley_gym = static_cast<std::int8_t>(id);
    EOS_READ(reader.u8(id));
    module.power = static_cast<std::int8_t>(id);
    EOS_READ(reader.u8(module.mass));
    EOS_READ(reader.u8(module.cargo_needed));
    EOS_READ(reader.u8(module.prerequisite_technology));
    EOS_READ(reader.u8(module.prerequisite_letter));
    EOS_READ(reader.u8(module.prerequisite_number));
    EOS_READ(reader.bytes(module.pad_1b));
    EOS_READ(reader.money(module.purchase_price));
    EOS_READ(reader.money(module.operating_cost));
    EOS_READ(reader.money(module.operating_cost_copy));
    EOS_READ(reader.money(module.base_charge));
    EOS_READ(reader.bytes(module.opaque_2c));
    EOS_READ(reader.bytes(module.tiles_opaque));
  }
  EOS_READ(reader.bytes(state.source_gap_1e00));
  for (auto &technology : state.technologies) {
    std::uint8_t id{};
    EOS_READ(reader.u8(id));
    technology.id = eos::model::TechnologyId(id);
    EOS_READ(reader.bytes(technology.name.bytes));
    EOS_READ(reader.u32(technology.value_a_opaque));
    EOS_READ(reader.u32(technology.value_b_opaque));
    EOS_READ(reader.bytes(technology.pad_18));
    EOS_READ(reader.u16(technology.varying_opaque));
    EOS_READ(reader.u32(technology.value_c_opaque));
    EOS_READ(reader.u32(technology.value_d_opaque));
    EOS_READ(reader.bytes(technology.pad_24));
    EOS_READ(reader.u8(technology.weight_placeholder_opaque));
    EOS_READ(reader.u8(technology.const_64));
    EOS_READ(reader.u8(technology.byte_2e_opaque));
    EOS_READ(reader.bytes(technology.pad_2f));
    EOS_READ(reader.bytes(technology.level_letter_opaque));
    EOS_READ(reader.bytes(technology.pad_34));
    EOS_READ(reader.bytes(technology.level_number_opaque));
    EOS_READ(reader.bytes(technology.ids_opaque));
  }
  for (auto &vehicle : state.vehicle_definitions) {
    std::uint8_t id{};
    EOS_READ(reader.u8(id));
    vehicle.id = eos::model::VehicleDefinitionId(id);
    EOS_READ(reader.bytes(vehicle.name.bytes));
    EOS_READ(reader.u16(vehicle.value_opaque));
  }
  EOS_READ(reader.bytes(state.source_gap_2800));
  for (auto &player : state.players) {
    std::uint8_t id{};
    EOS_READ(reader.u8(id));
    player.id = eos::model::PlayerId(id);
    EOS_READ(reader.bytes(player.name.bytes));
    EOS_READ(reader.money(player.cash));
    EOS_READ(reader.money(player.last_quarter_cash));
    EOS_READ(reader.bytes(player.pad_1a));
    EOS_READ(reader.bytes(player.flags_opaque));
    EOS_READ(reader.bytes(player.pad_1cc));
    EOS_READ(read_money_array(reader, player.charges_1));
    EOS_READ(read_money_array(reader, player.charges_2));
  }
  EOS_READ(reader.bytes(state.source_tail_3c00));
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
    EOS_READ(reader.bytes(station.metadata));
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
    EOS_READ(reader.bytes(vehicle.opaque));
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
    EOS_READ(reader.bytes(probe.opaque));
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
  EOS_READ(reader.bytes(state.source_opaque));
  if (minor >= 1) {
    std::uint32_t low{}, high{};
    EOS_READ(reader.u8(state.play.version));
    EOS_READ(reader.u8(state.play.mission));
    EOS_READ(reader.u32(low));
    EOS_READ(reader.u32(high));
    state.play.seed = static_cast<std::uint64_t>(low) |
                      (static_cast<std::uint64_t>(high) << 32U);
    EOS_READ(reader.bytes(state.play.kinds));
    EOS_READ(reader.bytes(state.play.colors));
    EOS_READ(reader.u8(state.play.ended));
    EOS_READ(reader.u8(state.play.winners));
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
