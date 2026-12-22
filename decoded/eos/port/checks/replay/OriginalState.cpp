#include "OriginalState.hpp"

#include <algorithm>

#include "../../game/events/Events.hpp"

namespace eos::checks::replay {
namespace {

using eos::model::Megacredits;
using eos::model::Player;

// Original records: base address, stride, slots.
constexpr std::size_t kQuarter = 0x0004, kShuttlesOn = 0x0016, kSponsorsOn = 0x0019,
                      kAdsOn = 0x001A, kResidentBlock = 0x003C, kGrowthRandom = 0x006F;
constexpr std::size_t kNewsQueue = 0x4050, kPlanets = 0x4200, kModules = 0x5400, kProbes = 0x5E00,
                      kTechnologies = 0x6200, kShuttleTypes = 0x6600, kMissions = 0x6800,
                      kPlayers = 0x7200, kHeaders = 0x7C00, kResidentBodies = 0x8600,
                      kPermits = 0x920C, kGrowthBase = 0x921A, kRng = 0xA9B9, kScratch = 0xE05C;
constexpr std::size_t kNewsSize = 7, kProbeSlots = 256, kMissionSlots = 128, kHeaderSize = 20;
constexpr std::uint8_t kFree = 0x64, kNewsFree = 0xFF;
constexpr std::size_t kNameChars = 5; // header +$01..+$05

std::size_t headerAt(std::size_t n) {
  return kHeaders + kHeaderSize * n;
}
std::size_t bodyAt(std::size_t n) {
  return kResidentBodies + kBodySize * (n & 7U);
}

std::string indexed(const char *record, std::size_t index, const char *field) {
  return std::string(record) + "[" + std::to_string(index) + "]." + field;
}

std::string offset(const char *record, std::size_t at) {
  static const char digits[] = "0123456789ABCDEF";
  std::string text = std::string(record) + "+$";
  if (at >= 0x100)
    text += digits[(at >> 8U) & 15U];
  text += digits[(at >> 4U) & 15U];
  text += digits[at & 15U];
  return text;
}

// One direction of the table below: with `out` null a field is read from the RAM (or the
// station body), else its bytes are appended to `out`. Numbers are big-endian.
struct Io {
  const Ram *ram{};
  const Body *body{};
  int station{-1};
  std::vector<Cell> *out{};

  [[nodiscard]] std::uint8_t read(std::size_t addr) const {
    return station < 0 ? (*ram)[addr] : (*body)[addr - bodyAt(static_cast<std::size_t>(station))];
  }
  void put(std::size_t addr, std::string name, std::uint8_t value, bool flag = false) const {
    out->push_back({static_cast<std::uint16_t>(addr), std::move(name), value, station, flag});
  }

  template <typename T>
  void number(
      std::size_t addr,
      std::size_t bytes,
      const std::string &port,
      const std::string &original,
      T &value) const {
    if (out == nullptr) {
      std::uint32_t read_value = 0;
      for (std::size_t i = 0; i < bytes; ++i)
        read_value = (read_value << 8U) | read(addr + i);
      value = static_cast<T>(read_value);
      return;
    }
    for (std::size_t i = 0; i < bytes; ++i) {
      const auto shift = 8U * (bytes - 1 - i);
      put(addr + i,
          port + "(" + original + ")",
          static_cast<std::uint8_t>(static_cast<std::uint32_t>(value) >> shift));
    }
  }
  void u8(std::size_t a, const std::string &p, const std::string &o, std::uint8_t &v) const {
    number(a, 1, p, o, v);
  }
  void u16(std::size_t a, const std::string &p, const std::string &o, std::uint16_t &v) const {
    number(a, 2, p, o, v);
  }
  void u32(std::size_t a, const std::string &p, const std::string &o, std::uint32_t &v) const {
    number(a, 4, p, o, v);
  }
  void money(std::size_t a, const std::string &p, const std::string &o, Megacredits &v) const {
    std::uint32_t ticks = v.ticks();
    u32(a, p, o, ticks);
    v = Megacredits::from_ticks_unchecked(ticks);
  }
  void flag(std::size_t a, const std::string &p, const std::string &o, bool &v) const {
    if (out == nullptr)
      v = read(a) != 0;
    else
      put(a, p + "(" + o + ")", v ? 1 : 0, true);
  }
};

// A value behind a getter and a setter.
template <typename T, typename Get, typename Set>
void via(
    const Io &io,
    std::size_t addr,
    const std::string &port,
    const std::string &original,
    Get get,
    Set set) {
  T value = get();
  io.number(addr, sizeof(T), port, original, value);
  set(value);
}

void globals(const Io &io, Imported &in) {
  auto &state = in.state;
  io.u8(kQuarter, "quarter", "$0004", state.quarter);
  io.flag(kShuttlesOn, "play.shuttles", "$0016", state.play.shuttles);
  io.flag(kSponsorsOn, "play.sponsors", "$0019", state.play.sponsors);
  io.flag(kAdsOn, "play.ads", "$001A", state.play.ads);
  io.u8(kGrowthRandom, "play.growth_random", "$006F", state.play.growth_random);
  for (std::size_t p = 0; p < 4; ++p)
    io.u8(
        kPermits + p,
        indexed("play.station_permits", p, "n"),
        offset("$920C", p),
        state.play.station_permits[p]);
  io.u16(kGrowthBase, "scratch.growth_base", "$921A", in.scratch.growth_base);
  eos::model::RngState rng = state.random.state();
  for (std::size_t i = 0; i < rng.size(); ++i)
    io.u8(kRng + i, indexed("random", i, "byte"), offset("$A9B9", i), rng[i]);
  state.random.restore(rng);
  auto &scratch = in.scratch;
  for (std::size_t p = 0; p < 4; ++p) {
    io.u8(
        kScratch + p,
        indexed("scratch.research_tries", p, "n"),
        "$E05C",
        scratch.research_tries[p]);
    io.u8(
        kScratch + 4 + p,
        indexed("scratch.advanced_research_tries", p, "n"),
        "$E060",
        scratch.advanced_research_tries[p]);
    io.u8(
        kScratch + 8 + p,
        indexed("scratch.station_quotas", p, "n"),
        "$E064",
        scratch.station_quotas[p]);
    io.u8(
        kScratch + 12 + p,
        indexed("scratch.probe_quotas", p, "n"),
        "$E068",
        scratch.probe_quotas[p]);
    io.flag(
        kScratch + 16 + p,
        indexed("scratch.outer_planet_permission", p, "n"),
        "$E06C",
        scratch.outer_planet_permission[p]);
  }
}

void players(const Io &io, eos::state::GameState &state) {
  for (std::size_t p = 0; p < state.players.size(); ++p) {
    auto &player = state.players[p];
    const std::size_t base = kPlayers + 0x280 * p;
    const auto name = [&](const char *field) { return indexed("player", p, field); };
    const auto rec = [](std::size_t at) { return offset("player", at); };
    for (std::size_t i = 0; i < player.name.bytes.size(); ++i)
      io.u8(base + i, name("name"), rec(i), player.name.bytes[i]);
    io.money(base + 0x12, name("cash"), rec(0x12), player.cash);
    io.money(base + 0x16, name("last_quarter_cash"), rec(0x16), player.last_quarter_cash);
    via<std::uint32_t>(
        io,
        base + 0x1A,
        name("savings"),
        rec(0x1A),
        [&] { return player.savings().ticks(); },
        [&](std::uint32_t v) { player.set_savings(Megacredits::from_ticks_unchecked(v)); });
    via<std::uint32_t>(
        io,
        base + 0x1E,
        name("loans"),
        rec(0x1E),
        [&] { return player.loans().ticks(); },
        [&](std::uint32_t v) { player.set_loans(Megacredits::from_ticks_unchecked(v)); });
    via<std::uint16_t>(
        io,
        base + 0x22,
        name("tech_points"),
        rec(0x22),
        [&] { return player.tech_points(); },
        [&](std::uint16_t v) { player.set_tech_points(v); });
    via<std::uint16_t>(
        io,
        base + 0x24,
        name("mission_points"),
        rec(0x24),
        [&] { return player.mission_points(); },
        [&](std::uint16_t v) { player.set_mission_points(v); });
    via<std::uint8_t>(
        io,
        base + 0x26,
        name("type"),
        rec(0x26),
        [&] { return eos::model::raw(player.type()); },
        [&](std::uint8_t v) { player.set_type(static_cast<eos::model::PlayerType>(v)); });
    for (std::size_t m = 0; m < 40; ++m) {
      const auto module = "[" + std::to_string(m) + "]";
      via<std::uint16_t>(
          io,
          base + 0x28 + 2 * m,
          name("module_count") + module,
          rec(0x28 + 2 * m),
          [&] { return player.module_count(m); },
          [&](std::uint16_t v) { player.set_module_count(m, v); });
      via<std::uint16_t>(
          io,
          base + 0x78 + 2 * m,
          name("module_count_prev") + module,
          rec(0x78 + 2 * m),
          [&] { return player.module_count_prev[m]; },
          [&](std::uint16_t v) { player.module_count_prev[m] = v; });
      // Entries 31-39 lie on research_count entries 0-8, which are not commerce types.
      via<std::uint16_t>(
          io,
          base + 0xC8 + 2 * m,
          name("ready_stock") + module,
          rec(0xC8 + 2 * m),
          [&] { return player.ready_stock(m); },
          [&](std::uint16_t v) { player.set_ready_stock(m, v); });
      if (!Player::has_commerce_tables(m))
        continue;
      via<std::uint16_t>(
          io,
          base + 0x106 + 2 * m,
          name("research_count") + module,
          rec(0x106 + 2 * m),
          [&] { return player.research_count(m); },
          [&](std::uint16_t v) { player.set_research_count(m, v); });
      via<std::uint16_t>(
          io,
          base + 0x12E + 2 * m,
          name("research_count_prev") + module,
          rec(0x12E + 2 * m),
          [&] { return player.research_count_prev(m); },
          [&](std::uint16_t v) { player.set_research_count_prev(m, v); });
      via<std::uint16_t>(
          io,
          base + 0x156 + 2 * m,
          name("enhancements") + module,
          rec(0x156 + 2 * m),
          [&] { return player.enhancements(m); },
          [&](std::uint16_t v) { player.set_enhancements(m, v); });
      via<std::uint16_t>(
          io,
          base + 0x17E + 2 * m,
          name("breakthroughs") + module,
          rec(0x17E + 2 * m),
          [&] { return player.breakthroughs(m); },
          [&](std::uint16_t v) { player.set_breakthroughs(m, v); });
      const std::size_t c = m - Player::kFirstCommerceType;
      io.u8(
          base + 0x1B8 + c,
          name("research_goal") + module,
          rec(0x1B8 + c),
          player.research_goal[c]);
      io.u8(base + 0x1CC + c, name("use_percent") + module, rec(0x1CC + c), player.pad_1cc[c]);
      io.money(
          base + 0x1E0 + 4 * c, name("charge") + module, rec(0x1E0 + 4 * c), player.charges_1[c]);
      io.money(
          base + 0x230 + 4 * c,
          name("charge_last_quarter") + module,
          rec(0x230 + 4 * c),
          player.charges_2[c]);
    }
  }
}

void planetsAndModules(const Io &io, eos::state::GameState &state) {
  for (std::size_t p = 0; p < state.planets.size(); ++p) {
    std::size_t at = 0xCC;
    const std::size_t base = kPlanets + 0x200 * p;
    const auto field = [&](const char *name, std::uint8_t &value) {
      io.u8(base + at, indexed("planet", p, name), offset("planet", at), value);
      ++at;
    };
    for (auto &site : state.planets[p].sites) {
      field("site.probe_type", site.probe_type);
      field("site.probe_points", site.probe_points);
      field("site.probe_claimed", site.probe_claimed);
      for (auto &entry : site.stations) {
        field("site.station.required_class", entry.required_class);
        field("site.station.type", entry.type);
        field("site.station.points", entry.points);
        field("site.station.claimed", entry.claimed);
        for (auto &byte : entry.pad_04)
          field("site.station.pad_04", byte);
      }
      field("site.pad_15", site.pad_15);
    }
  }
  for (std::size_t m = 0; m < state.module_definitions.size(); ++m) {
    auto &module = state.module_definitions[m];
    const std::size_t base = kModules + 0x40 * m;
    const auto name = [&](const char *field) { return indexed("module", m, field); };
    const auto rec = [](std::size_t at) { return offset("module", at); };
    const auto small = [&](std::size_t at, const char *field, std::int8_t &value) {
      auto byte = static_cast<std::uint8_t>(value);
      io.u8(base + at, name(field), rec(at), byte);
      value = static_cast<std::int8_t>(byte);
    };
    io.u8(base + 0x12, name("crew"), rec(0x12), module.crew);
    small(0x13, "life", module.life);
    small(0x14, "galley_gym", module.galley_gym);
    small(0x15, "power", module.power);
    io.u8(base + 0x16, name("mass"), rec(0x16), module.mass);
    io.u8(base + 0x17, name("cargo_needed"), rec(0x17), module.cargo_needed);
    io.money(base + 0x1C, name("purchase_price"), rec(0x1C), module.purchase_price);
    io.money(base + 0x20, name("operating_cost"), rec(0x20), module.operating_cost);
    io.money(base + 0x24, name("operating_cost_copy"), rec(0x24), module.operating_cost_copy);
    io.money(base + 0x28, name("base_charge"), rec(0x28), module.base_charge);
  }
  for (std::size_t r = 0; r < state.vehicle_definitions.size(); ++r) {
    auto &definition = state.vehicle_definitions[r];
    const std::size_t base = kShuttleTypes + 0x10 * r;
    io.u8(
        base + 0x0E,
        indexed("vehicle_definition", r, "cargo_slots"),
        offset("shuttle", 0x0E),
        definition.cargo_slots);
    io.u8(
        base + 0x0F,
        indexed("vehicle_definition", r, "flight_counter"),
        offset("shuttle", 0x0F),
        definition.flight_counter);
  }
}

void technologies(const Io &io, eos::state::GameState &state) {
  for (std::size_t t = 0; t < state.technologies.size(); ++t) {
    auto &technology = state.technologies[t];
    const std::size_t base = kTechnologies + 0x40 * t;
    const auto name = [&](const char *field) { return indexed("technology", t, field); };
    const auto rec = [](std::size_t at) { return offset("technology", at); };
    io.u32(base + 0x10, name("demand_now"), rec(0x10), technology.value_a_opaque);
    io.u32(base + 0x14, name("demand_previous"), rec(0x14), technology.value_b_opaque);
    via<std::uint32_t>(
        io,
        base + 0x18,
        name("growth_factor"),
        rec(0x18),
        [&] { return technology.growth_factor(); },
        [&](std::uint32_t v) { technology.set_growth_factor(v); });
    io.u32(base + 0x1C, name("value_c"), rec(0x1C), technology.value_c_opaque);
    io.u32(base + 0x20, name("value_d"), rec(0x20), technology.value_d_opaque);
    io.u8(base + 0x2C, name("weight"), rec(0x2C), technology.weight_placeholder_opaque);
    io.u8(base + 0x2D, name("sponsor"), rec(0x2D), technology.const_64);
    io.u8(base + 0x2E, name("spread"), rec(0x2E), technology.byte_2e_opaque);
    for (std::size_t p = 0; p < 4; ++p) {
      io.u8(
          base + 0x30 + p, name("level_letter"), rec(0x30 + p), technology.level_letter_opaque[p]);
      io.u8(base + 0x34 + p, name("level_progress"), rec(0x34 + p), technology.pad_34[p]);
      io.u8(
          base + 0x38 + p, name("level_number"), rec(0x38 + p), technology.level_number_opaque[p]);
      io.u8(base + 0x3C + p, name("linked_module"), rec(0x3C + p), technology.ids_opaque[p]);
    }
  }
}

// The station's id is its record index.
void station(Io io, eos::model::Station &station) {
  const std::size_t n = station.id.value();
  const std::size_t head = headerAt(n);
  const auto name = [&](const char *field) { return indexed("station", n, field); };
  const auto header = [](std::size_t at) { return offset("header", at); };
  if (io.out == nullptr) {
    const std::size_t length = std::min<std::size_t>(io.read(head), kNameChars);
    station.name.clear();
    for (std::size_t i = 0; i < length; ++i)
      station.name += static_cast<char>(io.read(head + 1 + i));
  } else {
    io.put(head, name("name") + "(header+$00)", static_cast<std::uint8_t>(station.name.size()));
    for (std::size_t i = 0; i < station.name.size(); ++i)
      io.put(
          head + 1 + i,
          name("name") + "(" + header(1 + i) + ")",
          static_cast<std::uint8_t>(station.name[i]));
  }
  for (std::size_t i = 0; i < station.pad_header_06.size(); ++i)
    io.u8(head + 0x06 + i, name("pad_header_06"), header(0x06 + i), station.pad_header_06[i]);
  io.u8(head + 0x08, name("computer_plan"), header(0x08), station.computer_plan);
  io.u8(head + 0x09, name("computer_build_step"), header(0x09), station.computer_build_step);
  io.u8(head + 0x0A, name("station_class"), header(0x0A), station.station_class);
  io.flag(head + 0x0B, name("complete"), header(0x0B), station.complete);
  io.u8(head + 0x0C, name("start_quarter"), header(0x0C), station.start_quarter);
  io.u8(head + 0x0D, name("owner"), header(0x0D), station.owner);
  io.u8(head + 0x0E, name("arrival"), header(0x0E), station.arrival);
  auto planet = eos::model::raw(station.planet);
  io.u8(head + 0x0F, name("planet"), header(0x0F), planet);
  station.planet = static_cast<eos::model::PlanetId>(planet);
  io.u8(head + 0x10, name("location"), header(0x10), station.location);
  for (std::size_t i = 0; i < station.pad_header_11.size(); ++i)
    io.u8(head + 0x11 + i, name("pad_header_11"), header(0x11 + i), station.pad_header_11[i]);

  io.station = static_cast<int>(n);
  const std::size_t base = bodyAt(n);
  const auto body = [](std::size_t at) { return offset("body", at); };
  io.u16(base + 0x00, name("crew"), body(0x00), station.crew);
  io.u16(base + 0x02, name("life.demand"), body(0x02), station.life.demand);
  io.u16(base + 0x04, name("life.supply"), body(0x04), station.life.supply);
  io.u16(base + 0x06, name("galley_gym.demand"), body(0x06), station.galley_gym.demand);
  io.u16(base + 0x08, name("galley_gym.supply"), body(0x08), station.galley_gym.supply);
  io.u16(base + 0x0A, name("power.demand"), body(0x0A), station.power.demand);
  io.u16(base + 0x0C, name("power.supply"), body(0x0C), station.power.supply);
  io.u8(base + 0x0E, name("fuel"), body(0x0E), station.fuel);
  io.u8(base + 0x0F, name("ore_units"), body(0x0F), station.ore_units);
  for (std::size_t i = 0; i < station.delivery_counters.size(); ++i)
    io.u8(base + 0x10 + i, name("delivery_counters"), body(0x10 + i), station.delivery_counters[i]);
  for (std::size_t i = 0; i < station.pad_body_14.size(); ++i)
    io.u8(base + 0x14 + i, name("pad_body_14"), body(0x14 + i), station.pad_body_14[i]);
  for (std::size_t i = 0; i < eos::model::Station::kCellCount; ++i) {
    io.u8(base + 0x20 + i, name("module_cells"), body(0x20 + i), station.module_cells[i]);
    io.u8(base + 0xB0 + i, name("state_cells"), body(0xB0 + i), station.state_cells[i]);
  }
}

void probe(const Io &io, eos::model::Probe &probe) {
  const std::size_t n = probe.id.value();
  const std::size_t base = kProbes + 4 * n;
  auto owner = probe.owner.value();
  io.u8(base, indexed("probe", n, "owner"), offset("probe", 0), owner);
  probe.owner = eos::model::PlayerId(owner);
  static const char *const fields[] = {"quarters_to_arrival", "planet", "location"};
  std::uint8_t *const values[] = {&probe.quarters_to_arrival, &probe.world, &probe.body};
  for (std::size_t i = 0; i < std::size(values); ++i)
    io.u8(base + 1 + i, indexed("probe", n, fields[i]), offset("probe", 1 + i), *values[i]);
}

constexpr std::size_t kMissionOwners = 4;

// The original record has 16 bytes: owners for cargo slots 0-3 only (+$0C..+$0F).
void mission(const Io &io, std::size_t n, eos::model::VehicleState &vehicle) {
  const std::size_t base = kMissions + 20 * n;
  const auto field = [&](std::size_t i, const char *what, std::uint8_t &value) {
    io.u8(base + i, indexed("mission", n, what), offset("mission", i), value);
  };
  field(0, "type", vehicle.type);
  field(1, "flight", vehicle.flight_number);
  field(2, "launch_quarter", vehicle.launch_quarter);
  field(3, "pad_03", vehicle.pad_03);
  for (std::size_t slot = 0; slot < vehicle.cargo.size(); ++slot)
    field(4 + slot, "cargo", vehicle.cargo[slot]);
  for (std::size_t slot = 0; slot < kMissionOwners; ++slot)
    field(12 + slot, "cargo_owner", vehicle.cargo_owner[slot]);
}

void newsItem(const Io &io, std::size_t k, eos::model::NewsItem &item) {
  for (std::size_t i = 0; i < kNewsSize; ++i)
    io.u8(
        kNewsQueue + kNewsSize * k + i,
        indexed("news", k, "byte"),
        offset("news", i),
        item.opaque[i]);
}

// The table: every fixed record, then the entries the lists hold.
void table(const Io &io, Imported &in) {
  globals(io, in);
  players(io, in.state);
  planetsAndModules(io, in.state);
  technologies(io, in.state);
  for (auto &entry : in.state.stations)
    station(io, entry);
  for (auto &entry : in.state.probes)
    probe(io, entry);
  // Missions are kept in record order, from record 0.
  for (std::size_t n = 0; n < in.state.vehicles.size(); ++n)
    mission(io, n, in.state.vehicles[n]);
  for (std::size_t k = 0; k < in.state.news.size(); ++k)
    newsItem(io, k, in.state.news[k]);
}

} // namespace

void updateBodies(const Ram &ram, Bodies &bodies) {
  for (std::size_t n = 0; n < kStationSlots; ++n) {
    if (ram[headerAt(n)] == 0 || (n >> 3U) != ram[kResidentBlock])
      continue;
    auto &body = bodies[n];
    std::copy_n(ram.begin() + static_cast<std::ptrdiff_t>(bodyAt(n)), kBodySize, body.begin());
  }
}

Imported importState(const Ram &ram, const Bodies &bodies) {
  Imported in;
  auto &state = in.state;
  for (std::size_t i = 0; i < state.players.size(); ++i)
    state.players[i].id = eos::model::PlayerId(static_cast<std::uint8_t>(i));
  for (std::size_t i = 0; i < state.planets.size(); ++i)
    state.planets[i].id = static_cast<eos::model::PlanetId>(i);
  for (std::size_t i = 0; i < state.module_definitions.size(); ++i)
    state.module_definitions[i].id = eos::model::ModuleDefinitionId(static_cast<std::uint8_t>(i));
  for (std::size_t i = 0; i < state.technologies.size(); ++i)
    state.technologies[i].id = eos::model::TechnologyId(static_cast<std::uint8_t>(i));
  for (std::size_t i = 0; i < state.vehicle_definitions.size(); ++i)
    state.vehicle_definitions[i].id = eos::model::VehicleDefinitionId(static_cast<std::uint8_t>(i));
  state.play.own_technology_spread = false; // the original's rule is the one replayed

  Io io;
  io.ram = &ram;
  globals(io, in);
  players(io, state);
  planetsAndModules(io, state);
  technologies(io, state);
  Body empty{};
  std::fill_n(
      empty.begin() + 0x20, eos::model::Station::kCellCount, eos::model::Station::kEmptyCell);
  // An unused slot has name length 0 and makes no station.
  for (std::size_t n = 0; n < kStationSlots; ++n) {
    if (ram[headerAt(n)] == 0)
      continue;
    const auto found = bodies.find(n);
    eos::model::Station entry;
    entry.id = eos::model::StationId(static_cast<std::uint16_t>(n));
    Io with_body = io;
    with_body.body = found == bodies.end() ? &empty : &found->second;
    station(with_body, entry);
    state.stations.push_back(std::move(entry));
  }
  for (std::size_t n = 0; n < kProbeSlots; ++n) {
    if (ram[kProbes + 4 * n] == kFree)
      continue;
    eos::model::Probe entry;
    entry.id = eos::model::ProbeId(static_cast<std::uint16_t>(n));
    probe(io, entry);
    state.probes.push_back(std::move(entry));
  }
  for (std::size_t n = 0; n < kMissionSlots && ram[kMissions + 20 * n] != kFree; ++n) {
    eos::model::VehicleState entry;
    mission(io, n, entry);
    // Slots 4-7 have no owner in the original record: none.
    std::fill(entry.cargo_owner.begin() + kMissionOwners, entry.cargo_owner.end(), kFree);
    entry.definition = eos::model::VehicleDefinitionId(entry.type);
    // 0-3 a player, 4 EOS, 5-8 an outside user (activities.md R9).
    entry.owner = eos::model::PlayerId(entry.cargo_owner[0] <= 8 ? entry.cargo_owner[0] : 0);
    state.vehicles.push_back(std::move(entry));
  }
  for (std::size_t k = 0;
       k < eos::game::events::kNewsCapacity && ram[kNewsQueue + kNewsSize * k] != kNewsFree;
       ++k) {
    eos::model::NewsItem entry;
    entry.id = eos::model::NewsId(static_cast<std::uint16_t>(k));
    entry.opaque.assign(kNewsSize, 0);
    newsItem(io, k, entry);
    state.news.push_back(std::move(entry));
  }
  return in;
}

std::vector<Cell> exportState(const Imported &imported) {
  Imported copy = imported; // the table takes references; writing changes nothing
  std::vector<Cell> cells;
  Io io;
  io.out = &cells;
  table(io, copy);

  // Free slots.
  std::array<bool, kStationSlots> stations{};
  for (const auto &entry : copy.state.stations)
    stations[entry.id.value()] = true;
  for (std::size_t n = 0; n < kStationSlots; ++n) {
    if (!stations[n])
      io.put(headerAt(n), indexed("station", n, "name") + "(header+$00)", 0);
  }
  std::array<bool, kProbeSlots> probes{};
  for (const auto &entry : copy.state.probes)
    probes[entry.id.value()] = true;
  for (std::size_t n = 0; n < kProbeSlots; ++n) {
    if (!probes[n])
      io.put(kProbes + 4 * n, indexed("probe", n, "owner") + "(probe+$00)", kFree);
  }
  for (std::size_t n = copy.state.vehicles.size(); n < kMissionSlots; ++n) {
    io.put(kMissions + 20 * n, indexed("mission", n, "type") + "(mission+$00)", kFree);
    io.put(kMissions + 20 * n + 2, indexed("mission", n, "launch_quarter") + "(mission+$02)", 0);
  }
  for (std::size_t k = copy.state.news.size(); k < eos::game::events::kNewsCapacity; ++k) {
    for (std::size_t i = 0; i < kNewsSize; ++i)
      io.put(
          kNewsQueue + kNewsSize * k + i,
          indexed("news", k, "byte") + "(" + offset("news", i) + ")",
          kNewsFree);
  }
  return cells;
}

std::optional<std::uint8_t> originalByte(const Cell &cell, const Ram &ram, const Bodies &bodies) {
  if (cell.station < 0)
    return ram[cell.addr];
  const auto n = static_cast<std::size_t>(cell.station);
  const auto found = bodies.find(n);
  if (found == bodies.end())
    return std::nullopt;
  return found->second[cell.addr - bodyAt(n)];
}

} // namespace eos::checks::replay
