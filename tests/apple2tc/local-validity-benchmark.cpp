/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#define A2_LOCAL_TEST_COUNTERS 1
#include "LocalValidityIndex.h"
#include "LocalValidityUnits.h"

#include <array>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string_view>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

struct Fixtures {
  std::vector<std::array<a2_local_constraint_t, 2>> bytes;
  std::vector<std::array<a2_local_signature_t, 2>> signatures;
  std::vector<a2_local_unit_t> units;
  std::vector<a2_local_state_t> states;
  std::array<uint8_t, 0x10000> ram{};
  LocalValidityIndex index;

  explicit Fixtures(size_t count) : bytes(count), signatures(count), units(count), states(count) {
    for (size_t i = 0; i < count; ++i) {
      uint16_t pc = static_cast<uint16_t>(0x2000 + i);
      bytes[i] = {{{pc, 0xea, true}, {pc, 0xe8, true}}};
      signatures[i] = {{{i * 2, &bytes[i][0], 1, true},
                        {i * 2 + 1, &bytes[i][1], 1, true}}};
      units[i] = {signatures[i].data(), 2};
      ram[pc] = 0xea;
    }
    index = buildLocalValidityIndex(units);
    a2_local_initialize(units.data(), units.size(), states.data(), ram.data());
  }
  size_t metadataBytes() const {
    return bytes.size() * sizeof(bytes[0]) + signatures.size() * sizeof(signatures[0]) +
           units.size() * sizeof(units[0]) + states.size() * sizeof(states[0]) +
           index.entries.size() * sizeof(a2_local_index_entry_t) +
           index.dependents.size() * sizeof(size_t) + sizeof(a2_local_index_t);
  }
};

static void runWorkload(const char *name, bool eager, unsigned writesPerGroup,
                        unsigned entriesPerGroup) {
  Fixtures fixture(64);
  const a2_local_index_t index = fixture.index.view();
  s_a2_local_full_resolutions = s_a2_local_changed_writes = s_a2_local_unit_updates = 0;
  size_t entries = 0;
  size_t sink = 0;
  auto start = std::chrono::steady_clock::now();
  for (unsigned group = 0; group < 1000; ++group) {
    const size_t unit = group % fixture.units.size();
    const uint16_t pc = static_cast<uint16_t>(0x2000 + unit);
    for (unsigned w = 0; w < writesPerGroup; ++w) {
      uint8_t oldValue = fixture.ram[pc];
      uint8_t newValue = oldValue == 0xea ? 0xe8 : 0xea;
      fixture.ram[pc] = newValue;
      a2_local_track_write(&index, fixture.states.data(), fixture.states.size(),
                           pc, oldValue, newValue);
      if (eager)
        sink += a2_local_resolve(&fixture.units[unit], &fixture.states[unit],
                                 fixture.ram.data()).body;
    }
    for (unsigned e = 0; e < entriesPerGroup; ++e) {
      sink += a2_local_resolve(&fixture.units[unit], &fixture.states[unit],
                               fixture.ram.data()).body;
      ++entries;
    }
  }
  auto micros = std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now() - start).count();
  check(s_a2_local_changed_writes == s_a2_local_unit_updates,
        "independent sites have one affected unit per write");
  std::cout << name << ' ' << (eager ? "eager" : "lazy") << ": us=" << micros
            << " writes=" << s_a2_local_changed_writes << " updates=" << s_a2_local_unit_updates
            << " resolutions=" << s_a2_local_full_resolutions << " entries=" << entries
            << " sink=" << sink << '\n';
}

static void runOverlayWorkload(bool eager) {
  std::array<a2_local_constraint_t, 16> original{}, replacement{};
  std::array<uint8_t, 0x10000> ram{};
  for (size_t i = 0; i < original.size(); ++i) {
    uint16_t address = static_cast<uint16_t>(0x4000 + i);
    original[i] = {address, 0x11, true};
    replacement[i] = {address, 0x22, true};
    ram[address] = 0x11;
  }
  const std::array<a2_local_signature_t, 2> signatures{{
      {0, original.data(), original.size(), true},
      {1, replacement.data(), replacement.size(), true}}};
  const std::vector<a2_local_unit_t> units{{signatures.data(), signatures.size()}};
  const LocalValidityIndex storage = buildLocalValidityIndex(units);
  const a2_local_index_t index = storage.view();
  a2_local_state_t state;
  a2_local_initialize(units.data(), units.size(), &state, ram.data());
  s_a2_local_full_resolutions = s_a2_local_changed_writes = s_a2_local_unit_updates = 0;
  size_t sink = 0;
  auto start = std::chrono::steady_clock::now();
  for (unsigned group = 0; group < 1000; ++group) {
    for (size_t i = 0; i < original.size(); ++i) {
      uint16_t address = original[i].address;
      uint8_t oldValue = ram[address];
      uint8_t newValue = oldValue == 0x11 ? 0x22 : 0x11;
      ram[address] = newValue;
      a2_local_track_write(&index, &state, 1, address, oldValue, newValue);
      if (eager)
        sink += a2_local_resolve(units.data(), &state, ram.data()).kind;
    }
    a2_local_match_t result = a2_local_resolve(units.data(), &state, ram.data());
    check(result.kind == A2_LOCAL_MATCH, "completed overlay must resolve");
    sink += result.body;
  }
  auto micros = std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now() - start).count();
  size_t metadata = sizeof(original) + sizeof(replacement) + sizeof(signatures) +
                    sizeof(a2_local_unit_t) + sizeof(state) + sizeof(index) +
                    storage.entries.size() * sizeof(a2_local_index_entry_t) +
                    storage.dependents.size() * sizeof(size_t);
  std::cout << "overlay " << (eager ? "eager" : "lazy") << ": us=" << micros
            << " writes=" << s_a2_local_changed_writes << " updates=" << s_a2_local_unit_updates
            << " resolutions=" << s_a2_local_full_resolutions
            << " entries=1000 metadata_bytes=" << metadata << " sink=" << sink << '\n';
}

static size_t estimatedCandidateBytes(const semantic_body::Inventory &inventory) {
  size_t bytes = inventory.evidenceSourcePaths.capacity() * sizeof(std::string) +
                 inventory.candidates.capacity() * sizeof(semantic_body::Candidate);
  for (const auto &source : inventory.evidenceSourcePaths)
    if (source.capacity() >= sizeof(std::string))
      bytes += source.capacity() + 1;
  for (const auto &candidate : inventory.candidates) {
    bytes += candidate.sourceFiles.capacity() * sizeof(std::string);
    if (candidate.sourceFile.capacity() >= sizeof(std::string))
      bytes += candidate.sourceFile.capacity() + 1;
    for (const auto &source : candidate.sourceFiles)
      if (source.capacity() >= sizeof(std::string))
        bytes += source.capacity() + 1;
    bytes += candidate.entries.capacity() * sizeof(semantic_body::EntryEvidence);
    for (const auto &entry : candidate.entries)
      bytes += entry.bytes.capacity() * sizeof(semantic_body::ByteEvidence);
  }
  return bytes;
}

static size_t estimatedBodyBytes(const semantic_body::Inventory &inventory) {
  using namespace semantic_body;
  size_t bytes = inventory.templates.values().capacity() * sizeof(OpcodeTemplate) +
                 inventory.bodies.values().capacity() * sizeof(BodyDescriptor);
  for (const auto &opcodeTemplate : inventory.templates.values())
    bytes += opcodeTemplate.instructions.capacity() * sizeof(Instruction);
  for (const auto &body : inventory.bodies.values()) {
    bytes += body.opcodes.instructions.capacity() * sizeof(Instruction);
    bytes += body.operands.capacity() * sizeof(OperandBinding);
    bytes += body.entry.edges.capacity() * sizeof(Edge);
    bytes += body.context.bytes.capacity() * sizeof(MappedByte);
  }
  return bytes;
}

static size_t estimatedCodeViewBytes(const std::vector<LocalValidityUnit> &units,
                                     const semantic_body::Inventory &inventory) {
  size_t bytes = units.capacity() * sizeof(LocalValidityUnit);
  for (const auto &unit : units) {
    bytes += unit.codeViews.capacity() * sizeof(LocalCodeView);
    for (const auto &view : unit.codeViews) {
      if (view.identity().sourceFile.capacity() >= sizeof(std::string))
        bytes += view.identity().sourceFile.capacity() + 1;
      bytes += view.identity().context.bytes.capacity() * sizeof(semantic_body::MappedByte);
      bytes += view.fixedConstraints().capacity() * sizeof(a2_local_constraint_t);
      bytes += view.options().capacity() * sizeof(LocalCodeOption);
      if (!view.options().empty()) {
        const auto &body = inventory.bodies.values().at(view.options().front().body);
        bytes += body.opcodes.instructions.size() *
                 sizeof(std::pair<uint16_t, uint8_t>);
      }
      for (const auto &option : view.options()) {
        bytes += option.changes.capacity() * sizeof(a2_local_constraint_t);
        bytes += option.provenance.capacity() * sizeof(LocalCodeProvenance);
      }
    }
  }
  return bytes;
}

static uint64_t grayCode(size_t value) {
  return static_cast<uint64_t>(value) ^ (static_cast<uint64_t>(value) >> 1);
}

static int runCodeViewBenchmark(size_t sites, size_t records, bool distinct,
                                size_t massifSnapshotPulses = 0) {
  using namespace semantic_body;
  if (!sites || sites > 64 || !records || records > 10000) {
    std::cerr << "Code-view benchmark requires 1..64 sites and 1..10000 records\n";
    return 2;
  }

  Inventory inventory;
  inventory.evidenceSourcePaths.push_back("synthetic.json");
  std::vector<std::array<size_t, 2>> bodyIDs(sites);
  std::vector<std::array<size_t, 2>> templateIDs(sites);
  for (size_t site = 0; site < sites; ++site) {
    const uint16_t pc = static_cast<uint16_t>(0x2000 + site * 4);
    for (size_t option = 0; option < 2; ++option) {
      const uint8_t opcode = option ? 0xe8 : 0xea;
      const CPUInstKind kind = option ? CPUInstKind::INX : CPUInstKind::NOP;
      BodyDescriptor body{
          {{{pc, opcode, kind, CPUAddrMode::Implied, 1}}},
          {},
          {pc, pc, EntryKind::Block, 2, true, false, false, {}},
          {false, {{pc, MemoryKind::Writable}}}};
      templateIDs[site][option] = inventory.templates.intern(body.opcodes);
      bodyIDs[site][option] = inventory.bodies.intern(body);
    }
  }

  const auto start = std::chrono::steady_clock::now();
  for (size_t record = 0; record < records; ++record) {
    Candidate candidate{record, static_cast<unsigned>(record), "synthetic.json", {}};
    candidate.sourceFiles.push_back(candidate.sourceFile);
    candidate.entries.reserve(sites);
    const uint64_t pattern = grayCode(record);
    for (size_t site = 0; site < sites; ++site) {
      const size_t option = !distinct || record == 0 ? 0
                            : record == 1             ? 1
                                                     : (pattern >> site) & 1;
      const uint16_t pc = static_cast<uint16_t>(0x2000 + site * 4);
      const uint8_t opcode = option ? 0xe8 : 0xea;
      candidate.entries.push_back(
          {templateIDs[site][option], bodyIDs[site][option],
           {{pc, 0, pc, opcode, EvidenceSource::FirstExecution, record,
             MemoryKind::Writable, Mutability::Writable, true, 0}}});
    }
    inventory.candidates.push_back(std::move(candidate));
  }
  const auto units = buildLocalValidityUnits(inventory);
  const auto elapsed =
      std::chrono::duration_cast<std::chrono::milliseconds>(
          std::chrono::steady_clock::now() - start)
          .count();

  size_t options = 0;
  size_t provenance = 0;
  size_t sparseChanges = 0;
  for (const auto &unit : units)
    for (const auto &view : unit.codeViews)
      for (const auto &option : view.options()) {
        ++options;
        provenance += option.provenance.size();
        sparseChanges += option.changes.size();
      }

  const size_t bodyBytes = estimatedBodyBytes(inventory);
  const size_t inputBytes = estimatedCandidateBytes(inventory) + bodyBytes;
  const size_t modelBytes = estimatedCodeViewBytes(units, inventory);
  std::cout << "code-view mode=" << (distinct ? "distinct" : "repeated")
            << " sites=" << sites << " records=" << records
            << " distinct_joint_vectors=" << (distinct ? records : 1)
            << " elapsed_ms=" << elapsed << " disas_runs=0"
            << " bodies=" << inventory.bodies.values().size()
            << " templates=" << inventory.templates.values().size()
            << " code_views=" << units.size() << " options=" << options
            << " sparse_changes=" << sparseChanges << " provenance_refs=" << provenance
            << " estimated_input_bytes=" << inputBytes
            << " estimated_code_view_bytes=" << modelBytes
            << " estimated_retained_bytes=" << inputBytes + modelBytes << '\n';
  constexpr size_t snapshotMarkerBytes = 4 * 1024 * 1024;
  void *snapshotMarker = nullptr;
  if (massifSnapshotPulses) {
    snapshotMarker = std::malloc(snapshotMarkerBytes);
    check(snapshotMarker != nullptr, "Massif snapshot marker allocation succeeds");
  }
  // Trigger profiler snapshots while the completed inventory is still alive.
  for (size_t i = 0; i < massifSnapshotPulses; ++i) {
    void *allocationPulse = std::malloc(64);
    check(allocationPulse != nullptr, "Massif snapshot allocation pulse succeeds");
    std::free(allocationPulse);
  }
  std::free(snapshotMarker);
  return 0;
}

int main(int argc, char **argv) {
  if ((argc == 5 || argc == 7) && std::string_view(argv[1]) == "--code-view") {
    const size_t sites = std::strtoull(argv[2], nullptr, 10);
    const size_t records = std::strtoull(argv[3], nullptr, 10);
    const std::string_view mode(argv[4]);
    if (mode != "repeated" && mode != "distinct") {
      std::cerr << "Code-view benchmark mode must be repeated or distinct\n";
      return 2;
    }
    size_t massifSnapshotPulses = 0;
    if (argc == 7) {
      if (std::string_view(argv[5]) != "--massif-snapshot-pulses") {
        std::cerr << "Expected --massif-snapshot-pulses before pulse count\n";
        return 2;
      }
      char *end = nullptr;
      const unsigned long pulseCount = std::strtoul(argv[6], &end, 10);
      if (end == argv[6] || *end != '\0' || pulseCount > 100000) {
        std::cerr << "Massif snapshot pulse count must be in the range 0..100000\n";
        return 2;
      }
      massifSnapshotPulses = static_cast<size_t>(pulseCount);
    }
    return runCodeViewBenchmark(sites, records, mode == "distinct",
                                massifSnapshotPulses);
  }
  if (argc != 1) {
    std::cerr << "Usage: " << argv[0]
              << " [--code-view <sites> <records> <repeated|distinct> "
                 "[--massif-snapshot-pulses <count>]]\n";
    return 2;
  }
  for (size_t sites : {4u, 16u, 64u, 128u}) {
    const Fixtures fixture(sites);
    std::cout << "sites=" << sites << " metadata_bytes=" << fixture.metadataBytes()
              << " index_addresses=" << fixture.index.entries.size()
              << " index_dependents=" << fixture.index.dependents.size() << '\n';
  }
  runWorkload("entry-heavy", false, 1, 1000);
  runWorkload("entry-heavy", true, 1, 1000);
  runWorkload("write-heavy", false, 1000, 1);
  runWorkload("write-heavy", true, 1000, 1);
  runOverlayWorkload(false);
  runOverlayWorkload(true);
}
