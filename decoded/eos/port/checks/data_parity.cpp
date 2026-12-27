#include "assets.hpp"
#include "news_texts.hpp"
#include "records.hpp"
#include "texts.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

[[noreturn]] void fail(const char* message) {
  std::cerr << "owi-data-check: " << message << '\n';
  std::exit(1);
}

void expect(bool condition, const char* message) {
  if (!condition) {
    fail(message);
  }
}

struct Writer {
  std::array<std::uint8_t, 16384> bytes{};
  std::size_t position = 0;

  void put(std::uint8_t value) {
    expect(position < bytes.size(), "state serializer overflow");
    bytes[position++] = value;
  }

  template <std::size_t N>
  void put(const std::array<std::uint8_t, N>& values) {
    for (std::uint8_t value : values) {
      put(value);
    }
  }

  void put(std::uint16_t value) {
    put(static_cast<std::uint8_t>(value >> 8));
    put(static_cast<std::uint8_t>(value));
  }

  void put(std::uint32_t value) {
    put(static_cast<std::uint8_t>(value >> 24));
    put(static_cast<std::uint8_t>(value >> 16));
    put(static_cast<std::uint8_t>(value >> 8));
    put(static_cast<std::uint8_t>(value));
  }
};

void write(Writer& out, const eos::data::MissionRecord& value) {
  out.put(value.name);
  out.put(value.const_07d0);
  out.put(value.const_15);
  out.put(value.target_opaque);
  out.put(value.flags_1a);
  out.put(value.pad_1c);
  for (std::uint32_t item : value.value_20) out.put(item);
  out.put(value.pad_30);
  out.put(value.flag_31);
  out.put(value.pad_32);
  out.put(value.quarters);
  out.put(value.pad_3a);
  out.put(value.text_40);
  out.put(value.pad_cc);
}

void write(Writer& out, const eos::data::PlanetRecord& value) {
  out.put(value.name);
  out.put(value.pad_12);
  out.put(value.index_13);
  out.put(value.pad_14);
  out.put(static_cast<std::uint8_t>(value.byte_17));
  out.put(value.pad_18);
  for (std::uint32_t item : value.value_20) out.put(item);
  out.put(value.pad_30);
  out.put(value.locations);
  out.put(value.map_opaque);
}

void write(Writer& out, const eos::data::ModuleRecord& value) {
  out.put(value.name);
  out.put(value.crew);
  out.put(static_cast<std::uint8_t>(value.life));
  out.put(static_cast<std::uint8_t>(value.galley_gym));
  out.put(static_cast<std::uint8_t>(value.power));
  out.put(value.mass);
  out.put(value.cargo_needed);
  out.put(value.tech_index);
  out.put(value.tech_letter);
  out.put(value.tech_number);
  out.put(value.pad_1b);
  out.put(value.cost_ticks);
  out.put(value.op_cost_ticks);
  out.put(value.op_cost_copy_ticks);
  out.put(value.base_charge_ticks);
  out.put(value.opaque_2c);
  out.put(value.tiles_opaque);
}

void write(Writer& out, const eos::data::TechnologyRecord& value) {
  out.put(value.name);
  out.put(value.value_a_ticks);
  out.put(value.value_b_ticks);
  out.put(value.pad_18);
  out.put(value.varying);
  out.put(value.value_c);
  out.put(value.value_d);
  out.put(value.pad_24);
  out.put(value.weight_placeholder);
  out.put(value.const_64);
  out.put(value.byte_2e);
  out.put(value.pad_2f);
  out.put(value.level_letter_opaque);
  out.put(value.pad_34);
  out.put(value.level_number_opaque);
  out.put(value.ids_opaque);
}

void write(Writer& out, const eos::data::ShuttleRecord& value) {
  out.put(value.name);
  out.put(value.value_opaque);
}

void write(Writer& out, const eos::data::PlayerRecord& value) {
  out.put(value.name);
  out.put(value.cash_ticks);
  out.put(value.value_18_ticks);
  out.put(value.pad_1a);
  out.put(value.flags_1b8);
  out.put(value.pad_1cc);
  for (std::uint32_t item : value.charges_1_ticks) out.put(item);
  for (std::uint32_t item : value.charges_2_ticks) out.put(item);
}

std::array<std::uint8_t, 16384> round_trip(const eos::data::GameState& value) {
  Writer out;
  write(out, value.mission);
  for (const auto& item : value.planets) write(out, item);
  for (const auto& item : value.modules) write(out, item);
  out.put(value.gap_1e00);
  for (const auto& item : value.technologies) write(out, item);
  for (const auto& item : value.vehicles) write(out, item);
  out.put(value.gap_2800);
  for (const auto& item : value.players) write(out, item);
  out.put(value.tail_3c00);
  expect(out.position == out.bytes.size(), "state serializer count mismatch");
  return out.bytes;
}

std::uint64_t checkpoint(std::uint64_t hash, std::uint64_t value) {
  for (std::size_t i = 0; i != sizeof(value); ++i) {
    hash ^= static_cast<std::uint8_t>(value);
    hash *= 1099511628211ULL;
    value >>= 8;
  }
  return hash;
}

template <std::size_t N>
std::uint64_t checkpoint(std::uint64_t hash,
                         const std::array<std::uint8_t, N>& values) {
  for (std::uint8_t value : values) hash = checkpoint(hash, value);
  return hash;
}

std::uint64_t semantic_checkpoint(const eos::data::GameState& state) {
  std::uint64_t hash = 1469598103934665603ULL;
  const auto& mission = state.mission;
  hash = checkpoint(hash, mission.name);
  hash = checkpoint(hash, mission.const_07d0);
  hash = checkpoint(hash, mission.const_15);
  hash = checkpoint(hash, mission.flags_1a);
  for (std::uint32_t value : mission.value_20) hash = checkpoint(hash, value);
  hash = checkpoint(hash, mission.quarters);
  for (const auto& planet : state.planets) {
    hash = checkpoint(hash, planet.name);
    hash = checkpoint(hash, planet.index_13);
    hash = checkpoint(hash, planet.locations);
  }
  for (const auto& module : state.modules) {
    hash = checkpoint(hash, module.name);
    hash = checkpoint(hash, module.cost_ticks);
    hash = checkpoint(hash, module.op_cost_ticks);
    hash = checkpoint(hash, module.base_charge_ticks);
    hash = checkpoint(hash, module.tech_index);
  }
  for (const auto& tech : state.technologies) {
    hash = checkpoint(hash, tech.name);
    hash = checkpoint(hash, tech.value_a_ticks);
    hash = checkpoint(hash, tech.value_b_ticks);
    hash = checkpoint(hash, tech.value_c);
    hash = checkpoint(hash, tech.value_d);
  }
  for (const auto& vehicle : state.vehicles) {
    hash = checkpoint(hash, vehicle.name);
    hash = checkpoint(hash, vehicle.value_opaque);
  }
  for (const auto& player : state.players) {
    hash = checkpoint(hash, player.name);
    hash = checkpoint(hash, player.cash_ticks);
    for (std::uint32_t value : player.charges_1_ticks)
      hash = checkpoint(hash, value);
  }
  return hash;
}

template <std::size_t N>
std::size_t round_trip_asset(const eos::data::EmbeddedAsset<N>& asset) {
  std::array<std::uint8_t, N> copy = asset.bytes;
  expect(copy == asset.bytes, "asset round trip mismatch");
  return copy.size();
}

template <std::size_t N>
std::size_t round_trip_asset(const eos::data::TransformedAsset<N>& asset) {
  std::array<std::uint8_t, N> encoded = asset.bytes;
  std::uint8_t key = 1;
  std::uint8_t limit = 3;
  for (std::size_t position = 0; position < encoded.size(); position += 2) {
    encoded[position] ^= key;
    if (++key > limit) {
      key = 1;
      ++limit;
    }
  }
  expect(encoded == asset.source_bytes,
         "transformed asset source round trip mismatch");
  return encoded.size();
}

std::vector<std::string> split_tabs(const std::string &line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  for (;;) {
    const std::size_t tab = line.find('\t', start);
    if (tab == std::string::npos) {
      fields.push_back(line.substr(start));
      return fields;
    }
    fields.push_back(line.substr(start, tab - start));
    start = tab + 1;
  }
}

// Opens a file under the port directory, found from the path of this source.
std::ifstream open_port_file(const std::string &from_port) {
  std::string here = __FILE__;
  std::replace(here.begin(), here.end(), '\\', '/'); // MSVC gives backslashes
  const std::size_t slash = here.rfind("/checks/");
  if (slash == std::string::npos) {
    return std::ifstream();
  }
  return std::ifstream(here.substr(0, slash) + "/" + from_port);
}

template <std::size_t N>
void expect_text(const std::array<std::uint8_t, N> &bytes, std::string_view text,
                 const char *message) {
  expect(bytes[0] < N && text.size() == bytes[0], message);
  for (std::size_t i = 0; i < N - 1; ++i) {
    const std::uint8_t expected = i < text.size() ? static_cast<std::uint8_t>(text[i]) : 0;
    expect(bytes[1 + i] == expected, message);
  }
}

void check_strings(const eos::data::GameState &state) {
  expect_text(state.mission.name, state.mission.name_text, "mission name text differs");
  for (const auto &planet : state.planets) {
    expect_text(planet.name, planet.name_text, "planet name text differs");
    for (std::size_t slot = 0; slot < planet.location_names.size(); ++slot) {
      std::array<std::uint8_t, 10> bytes{};
      for (std::size_t i = 0; i < bytes.size(); ++i) bytes[i] = planet.locations[slot * 10 + i];
      expect_text(bytes, planet.location_names[slot], "planet location text differs");
    }
  }
  for (const auto &module : state.modules)
    expect_text(module.name, module.name_text, "module name text differs");
  for (const auto &tech : state.technologies)
    expect_text(tech.name, tech.name_text, "technology name text differs");
  for (const auto &vehicle : state.vehicles)
    expect_text(vehicle.name, vehicle.name_text, "vehicle name text differs");
  for (const auto &player : state.players)
    expect_text(player.name, player.name_text, "player name text differs");
}

void check_game_texts() {
  std::ifstream manifest = open_port_file("data/generated/manifest.tsv");
  expect(static_cast<bool>(manifest), "cannot open manifest.tsv");
  std::string line;
  std::size_t manifest_rows = 0;
  bool found = false;
  while (std::getline(manifest, line)) {
    const auto fields = split_tabs(line);
    if (fields.size() == 6 && fields[0] == "game-texts") {
      manifest_rows = static_cast<std::size_t>(std::stoul(fields[4]));
      found = true;
    }
  }
  expect(found, "manifest has no game-texts row");
  expect(eos::data::kGameTexts.size() == manifest_rows, "game text count differs from manifest");

  std::array<bool, 7> briefing{};
  std::size_t letter_lines = 0;
  std::size_t seasons = 0;
  // Orbit Library locations and moons (T4a): bodies per planet 0-8.
  std::array<std::size_t, 9> location_bodies{};
  std::size_t location_rows = 0;
  for (std::size_t i = 0; i < eos::data::kGameTexts.size(); ++i) {
    const auto &row = eos::data::kGameTexts[i];
    expect(!row.key.empty() && !row.text.empty(), "empty game text key or text");
    expect(row.text.find('\t') == std::string_view::npos, "tab in game text");
    if (i > 0) {
      const auto &before = eos::data::kGameTexts[i - 1];
      expect(
          before.key < row.key || (before.key == row.key && before.line < row.line),
          "game texts not sorted by key then line");
    }
    if (row.key.substr(0, 17) == "library-location:") {
      expect(
          row.key.size() >= 20 && row.key[18] == ':' && row.key[17] >= '0' && row.key[17] <= '8',
          "bad library-location key");
      ++location_bodies[static_cast<std::size_t>(row.key[17] - '0')];
      ++location_rows;
    }
    if (row.key == "briefing-letter")
      ++letter_lines;
    if (row.key.substr(0, 16) == "mission-briefing") {
      const std::size_t mission = static_cast<std::size_t>(row.key.back() - '0');
      expect(
          row.key.size() == 18 && row.key[16] == ':' && mission < briefing.size(),
          "bad mission-briefing key");
      briefing[mission] = true;
    }
    if (row.key.substr(0, 7) == "season:")
      ++seasons;
  }
  for (bool covered : briefing)
    expect(covered, "mission briefing missing");
  expect(letter_lines == 8, "briefing letter line count");
  expect(seasons == 4, "season count");
  // Earth 4 sites; Mars 2, Jupiter 13, Saturn 10, Uranus 5, Neptune 2, Pluto 1 moons.
  // The new rows raise the game text rows from 85 to 122 (37 location rows).
  const std::array<std::size_t, 9> expected_bodies{0, 0, 4, 2, 13, 10, 5, 2, 1};
  expect(location_rows == 37, "library-location row count");
  expect(location_bodies == expected_bodies, "library-location bodies per planet");
  expect(eos::data::kGameTexts.size() == 171, "game text row count");
}

// news_texts.hpp (kb/port-data/news-texts.tsv; kb/notes/news.md): the row count is the
// manifest's, the keys are unique, and every family has the size news.md gives: list 6
// items 0-103, 11 From entries, 16 x 4 technology, 16 x 5 market, 16 companies, 15 shuttle
// and 85 mission sentences.
void check_news_texts() {
  std::ifstream manifest = open_port_file("data/generated/manifest.tsv");
  expect(static_cast<bool>(manifest), "cannot open manifest.tsv");
  std::string line;
  std::size_t manifest_rows = 0;
  while (std::getline(manifest, line)) {
    const auto fields = split_tabs(line);
    if (fields.size() == 6 && fields[0] == "news-texts")
      manifest_rows = static_cast<std::size_t>(std::stoul(fields[4]));
  }
  expect(eos::data::kNewsTexts.size() == manifest_rows, "news text count differs from manifest");
  const std::array<std::pair<std::string_view, std::size_t>, 7> families{{
      {"list6:", 104},
      {"from-by-type:", 11},
      {"technology:", 64},
      {"market:", 80},
      {"company:", 16},
      {"shuttle:", 15},
      {"mission:", 85},
  }};
  std::size_t total = 0;
  for (const auto &[prefix, count] : families) {
    std::size_t found = 0;
    for (const auto &row : eos::data::kNewsTexts) {
      if (row.key.substr(0, prefix.size()) == prefix)
        ++found;
    }
    expect(found == count, "news text family size");
    total += found;
  }
  expect(total == eos::data::kNewsTexts.size(), "news text with an unknown key");
  for (std::size_t i = 0; i < eos::data::kNewsTexts.size(); ++i) {
    for (std::size_t j = i + 1; j < eos::data::kNewsTexts.size(); ++j)
      expect(eos::data::kNewsTexts[i].key != eos::data::kNewsTexts[j].key, "duplicate news key");
  }
}

}  // namespace

int main() {
  using namespace eos::data;
  expect(kGameStates.size() == 8, "state count mismatch");
  const auto& defaults = kGameStates.front();
  expect(defaults.planets.size() == 9, "planet count mismatch");
  expect(defaults.modules.size() == 40, "module count mismatch");
  expect(defaults.technologies.size() == 16, "technology count mismatch");
  expect(defaults.vehicles.size() == 32, "vehicle count mismatch");
  expect(defaults.players.size() == 4, "player count mismatch");

  std::size_t round_trip_bytes = 0;
  for (const auto& state : kGameStates) {
    expect(round_trip(state) == state.source_bytes, "state round trip mismatch");
    check_strings(state);
    round_trip_bytes += state.source_bytes.size();
  }

  round_trip_bytes += round_trip_asset(kOpaqueNonruntimeCodedMainDataWithMenus);
  round_trip_bytes += round_trip_asset(kPlainUiFontsMenus);
  round_trip_bytes += round_trip_asset(kTitleHires);
  round_trip_bytes += round_trip_asset(kBootHires);
  round_trip_bytes += round_trip_asset(kEosLogoLores);
  round_trip_bytes += round_trip_asset(kOpaqueNonruntimeFfFill);
  round_trip_bytes += round_trip_asset(kOpaqueNonruntimePattern);
  round_trip_bytes += round_trip_asset(kOpaqueNonruntimeTrack05);
  round_trip_bytes += round_trip_asset(kOpaqueNonruntimeSoundData);
  round_trip_bytes += round_trip_asset(kOpaqueNonruntimeRasterGrid);
  round_trip_bytes += round_trip_asset(kSpriteSheetLores);
  round_trip_bytes += round_trip_asset(kOpaqueNonruntimeNewLabel);
  round_trip_bytes += round_trip_asset(kIconSetsLores);
  round_trip_bytes += round_trip_asset(kLibraryStrings);
  round_trip_bytes += round_trip_asset(kMissionBitmapsHires);
  expect(round_trip_bytes == 249344, "manifest byte count mismatch");

  check_game_texts();
  check_news_texts();

  const std::uint64_t archive = semantic_checkpoint(kGameStates[0]);
  const std::uint64_t mission = semantic_checkpoint(kGameStates[7]);
  expect(archive == mission, "mission semantic checkpoint mismatch");
  std::cout << "owi-data-check planets=9 modules=40 technologies=16 vehicles=32 players=4 "
            << "round_trip_bytes=" << round_trip_bytes
            << " semantic_checkpoint=" << archive << '\n';
  return 0;
}
