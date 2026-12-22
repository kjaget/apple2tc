#include "eos_probe_adapter.h"
#include "vector_codec.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

namespace fs = std::filesystem;
using eos::checks::Bytes;
using eos::checks::Capture;

struct Row {
  Capture capture;
  std::string inputs_hex;
  std::string rng_before_hex;
  std::string outputs_hex;
  std::string rng_after_hex;
};

std::vector<std::string> split(std::string_view line, char delimiter) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  for (;;) {
    const auto end = line.find(delimiter, begin);
    if (end == std::string_view::npos) {
      fields.emplace_back(line.substr(begin));
      return fields;
    }
    fields.emplace_back(line.substr(begin, end - begin));
    begin = end + 1;
  }
}

std::string strip_cr(std::string line) {
  if (!line.empty() && line.back() == '\r') {
    line.pop_back();
  }
  return line;
}

std::string canonical_rng(const eos::checks::RngState &rng) {
  eos::checks::Encoder encoder;
  encoder.bytes(rng);
  return eos::checks::hex(encoder.take());
}

bool same_capture(const Capture &a, const Capture &b) {
  return a.vector == b.vector && a.routine == b.routine &&
         a.operation == b.operation && a.inputs == b.inputs &&
         a.rng_before == b.rng_before && a.outputs == b.outputs &&
         a.rng_after == b.rng_after && a.scenes == b.scenes &&
         a.confidence == b.confidence && a.evidence == b.evidence;
}

void write_row(std::ostream &out, const Capture &capture) {
  out << capture.vector << '\t' << capture.routine << '\t'
      << capture.operation << '\t' << eos::checks::hex(capture.inputs) << '\t'
      << canonical_rng(capture.rng_before) << '\t'
      << eos::checks::hex(capture.outputs) << '\t'
      << canonical_rng(capture.rng_after) << '\t' << capture.scenes << '\t'
      << capture.confidence << '\t' << capture.evidence << '\n';
}

void verify_checkpoint_exclusions() {
  eos::checks::CheckpointState state;
  state.rng = {0x19, 0x82, 0x37, 0x64, 0x19};
  state.opaque = {0xde, 0xad, 0xbe, 0xef};
  state.screen = {1, 2, 3, 4};
  state.animation = {5};
  state.ui_wait = {6, 7};
  state.scratch = {8, 9};
  const auto before = eos::checks::canonical_checkpoint_hash(state);
  state.screen = {0xff, 0, 0xff};
  state.animation = {0};
  state.ui_wait = {0xff, 0xff, 0xff};
  state.scratch = {0};
  if (before != eos::checks::canonical_checkpoint_hash(state)) {
    throw std::runtime_error(
        "screen, animation, UI-wait or scratch mutation changed checkpoint");
  }
  state.rng[0] ^= 1;
  if (before == eos::checks::canonical_checkpoint_hash(state)) {
    throw std::runtime_error("RNG mutation did not change checkpoint");
  }
  state.rng[0] ^= 1;
  state.opaque.push_back(0);
  if (before == eos::checks::canonical_checkpoint_hash(state)) {
    throw std::runtime_error("opaque-state mutation did not change checkpoint");
  }
}

std::vector<Row> read_rows(const fs::path &path) {
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("cannot open " + path.string());
  }
  const std::string expected_header =
      "vector\troutine\toperation\tinputs\trng_before\toutputs\trng_after\t"
      "scenes\tconfidence\tevidence";
  std::string line;
  if (!std::getline(in, line) || strip_cr(line) != expected_header) {
    throw std::runtime_error(path.string() + ": invalid header");
  }

  std::vector<Row> rows;
  std::set<std::string> ids;
  std::string previous;
  std::size_t line_number = 1;
  while (std::getline(in, line)) {
    ++line_number;
    line = strip_cr(line);
    if (line.empty()) {
      throw std::runtime_error(path.string() + ":" +
                               std::to_string(line_number) + ": empty row");
    }
    const auto fields = split(line, '\t');
    if (fields.size() != 10) {
      throw std::runtime_error(path.string() + ":" +
                               std::to_string(line_number) +
                               ": expected 10 columns");
    }
    if (fields[0].empty() || !ids.insert(fields[0]).second) {
      throw std::runtime_error(path.string() + ": duplicate or empty vector");
    }
    if (!previous.empty() && fields[0] <= previous) {
      throw std::runtime_error(path.string() + ": vectors are not sorted");
    }
    previous = fields[0];
    if (fields[8] != "observed" && fields[8] != "inferred" &&
        fields[8] != "hypothesis") {
      throw std::runtime_error(path.string() + ": invalid confidence");
    }
    if (fields[9].empty()) {
      throw std::runtime_error(path.string() + ": empty evidence");
    }
    const auto inputs = eos::checks::parse_hex(fields[3]);
    const auto rng_before = eos::checks::parse_hex(fields[4]);
    const auto outputs = eos::checks::parse_hex(fields[5]);
    const auto rng_after = eos::checks::parse_hex(fields[6]);
    if (rng_before.size() != 9 || rng_after.size() != 9 ||
        rng_before[0] != 5 || rng_after[0] != 5 ||
        rng_before[1] != 0 || rng_before[2] != 0 ||
        rng_before[3] != 0 || rng_after[1] != 0 || rng_after[2] != 0 ||
        rng_after[3] != 0) {
      throw std::runtime_error(path.string() + ": invalid canonical RNG");
    }
    rows.push_back({{fields[0],
                     fields[1],
                     fields[2],
                     std::move(inputs),
                     {rng_before[4], rng_before[5], rng_before[6],
                      rng_before[7], rng_before[8]},
                     std::move(outputs),
                     {rng_after[4], rng_after[5], rng_after[6], rng_after[7],
                      rng_after[8]},
                     fields[7],
                     fields[8],
                     fields[9]},
                    fields[3],
                    fields[4],
                    fields[5],
                    fields[6]});
  }
  return rows;
}

void check_file(const fs::path &path, std::set<std::string> &global_ids) {
  const auto rows = read_rows(path);
  const auto &expected = eos::checks::probe_captures();
  const auto &repeated = eos::checks::repeat_probe_captures();
  if (rows.size() != expected.size()) {
    throw std::runtime_error(path.string() + ": fixture count mismatch");
  }
  for (std::size_t i = 0; i < expected.size(); ++i) {
    if (!global_ids.insert(rows[i].capture.vector).second) {
      throw std::runtime_error(path.string() + ": duplicate vector across files: " +
                               rows[i].capture.vector);
    }
    if (!same_capture(expected[i], rows[i].capture)) {
      throw std::runtime_error(path.string() + ": vector differs at " +
                               expected[i].vector);
    }
    const Capture &first = expected[i];
    const Capture &second = repeated[i];
    if (!same_capture(first, second) ||
        rows[i].inputs_hex != eos::checks::hex(first.inputs) ||
        rows[i].outputs_hex != eos::checks::hex(first.outputs) ||
        rows[i].rng_before_hex != canonical_rng(first.rng_before) ||
        rows[i].rng_after_hex != canonical_rng(first.rng_after)) {
      throw std::runtime_error(expected[i].vector +
                               ": duplicate capture is not byte-identical");
    }
  }
}

void write_fixtures(const fs::path &directory) {
  fs::create_directories(directory);
  std::ofstream out(directory / "core.tsv", std::ios::binary | std::ios::trunc);
  if (!out) {
    throw std::runtime_error("cannot write fixture file");
  }
  out << "vector\troutine\toperation\tinputs\trng_before\toutputs\trng_after\t"
         "scenes\tconfidence\tevidence\n";
  const auto &captures = eos::checks::probe_captures();
  const auto &repeated = eos::checks::repeat_probe_captures();
  if (captures.size() != repeated.size()) {
    throw std::runtime_error("capture counts differ");
  }
  std::size_t i = 0;
  for (const auto &capture : captures) {
    const Capture &first = capture;
    const Capture &second = repeated[i++];
    if (!same_capture(first, second)) {
      throw std::runtime_error(capture.vector + ": non-repeatable capture");
    }
    write_row(out, capture);
  }
}

}  // namespace

int main(int argc, char **argv) {
  try {
    if (argc != 3 || (std::string_view(argv[1]) != "--check" &&
                       std::string_view(argv[1]) != "--write")) {
      std::cerr << "usage: eos-vector-check --check <vectors-dir>\n"
                   "       eos-vector-check --write <vectors-dir>\n";
      return 2;
    }
    verify_checkpoint_exclusions();
    if (std::string_view(argv[1]) == "--write") {
      write_fixtures(argv[2]);
    } else {
      bool found = false;
      std::set<std::string> global_ids;
      for (const auto &entry : fs::directory_iterator(argv[2])) {
        // These vectors have their own columns; other checks read them.
        static const std::set<std::string> kOtherVectors{
            "flight-launch.tsv",
            "settlement-known.tsv",
            "settlement-replay.tsv",
            "shuttle-schedule.tsv",
            "station-fields.tsv"};
        if (entry.is_regular_file() && entry.path().extension() == ".tsv" &&
            !kOtherVectors.count(entry.path().filename().string())) {
          check_file(entry.path(), global_ids);
          std::cout << "checked " << entry.path().filename().string() << '\n';
          found = true;
        }
      }
      if (!found) {
        throw std::runtime_error("no vector fixtures found");
      }
    }
    std::cout << eos::checks::probe_captures().size()
              << " vectors; canonical checkpoint exclusions ok\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr << "eos-vector-check: " << error.what() << '\n';
    return 1;
  }
}
