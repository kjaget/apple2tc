/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#define A2_LOCAL_TEST_COUNTERS 1
#include "LocalValidityIndex.h"
#include "LocalValidityShadow.h"

#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace semantic_body;

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static std::string renderInventory(const Inventory &inventory) {
  FILE *file = tmpfile();
  check(file != nullptr, "create temporary source");
  emitLocalValidityShadow(file, inventory);
  check(!ferror(file) && fflush(file) == 0, "write temporary source");
  const long length = ftell(file);
  check(length >= 0 && fseek(file, 0, SEEK_SET) == 0, "size temporary source");
  std::string result(static_cast<size_t>(length), '\0');
  check(fread(result.data(), 1, result.size(), file) == result.size(), "read temporary source");
  check(fclose(file) == 0, "close temporary source");
  return result;
}

static std::string sourceFor(size_t siteCount, size_t candidateCount) {
  Inventory inventory;
  for (size_t candidateIndex = 0; candidateIndex < candidateCount; ++candidateIndex) {
    Candidate candidate{candidateIndex, std::nullopt, {}};
    for (size_t site = 0; site < siteCount; ++site) {
      uint16_t pc = static_cast<uint16_t>(0x2000 + site);
      bool alternate = candidateIndex == 1 ||
                       (candidateIndex > 1 && ((candidateIndex >> (site % 6)) & 1));
      uint8_t opcode = alternate ? 0xe8 : 0xea;
      BodyDescriptor body{
          {{{pc, opcode, alternate ? CPUInstKind::INX : CPUInstKind::NOP,
             CPUAddrMode::Implied, 1}}},
          {}, {pc, pc, EntryKind::Block, 2, true, false, false, {}},
          {false, {{pc, MemoryKind::Writable}}}};
      const size_t templateID = inventory.templates.intern(body.opcodes);
      const size_t bodyID = inventory.bodies.intern(body);
      candidate.entries.push_back(
          {templateID, bodyID,
           {{pc, 0, pc, opcode, EvidenceSource::InitialImage, std::nullopt,
             MemoryKind::Writable, Mutability::Writable, true}}});
    }
    inventory.candidates.push_back(std::move(candidate));
  }
  return renderInventory(inventory);
}

static void checkSharedDependencies() {
  Inventory inventory;
  Candidate candidate{0, std::nullopt, {}};
  for (uint16_t entryPC : {0x400, 0x401}) {
    BodyDescriptor body{
        {{{0x400, 0x60, CPUInstKind::RTS, CPUAddrMode::Implied, 1}}},
        {}, {entryPC, entryPC, EntryKind::Block, 6, true, false, false, {}},
        {false, {{0x400, MemoryKind::Writable}}}};
    size_t templateID = inventory.templates.intern(body.opcodes);
    size_t bodyID = inventory.bodies.intern(body);
    candidate.entries.push_back(
        {templateID, bodyID,
         {{0x400, 0, 0x400, 0x60, EvidenceSource::InitialImage, std::nullopt,
           MemoryKind::Writable, Mutability::Writable, true}}});
  }
  inventory.candidates.push_back(std::move(candidate));
  const std::string source = renderInventory(inventory);
  check(source.find("s_local_constraints_0[]") != std::string::npos &&
            source.find("s_local_constraints_1[]") == std::string::npos,
        "identical dependency lists are shared across distinct units");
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

int main() {
  checkSharedDependencies();
  for (size_t sites : {4u, 16u, 64u, 128u}) {
    const auto two = sourceFor(sites, 2);
    const auto many = sourceFor(sites, 64);
    check(two == many, "joint candidate combinations must not expand local metadata");
    const Fixtures fixture(sites);
    std::cout << "sites=" << sites << " combinations=2,64 source_bytes=" << two.size()
              << " metadata_bytes=" << fixture.metadataBytes()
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
