#include "apple2tc/DebugState6502.h"

#include "nlohmann/json.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static void testTracking() {
  GenerationMemoryTracking tracking;
  check(tracking.size() == 1, "initial entry");
  tracking[0].written.set(0x10, true);
  tracking[0].execStart.set(0x20, true);
  tracking[0].execFull.setMulti(0x20, 0x23, true);
  tracking.appendCopy();
  check(tracking.size() == 2, "append");
  check(tracking[1].written.get(0x10), "inherited written bit");
  check(tracking[1].execStart.get(0x20), "inherited instruction start");
  check(tracking[1].execFull.get(0x22), "inherited instruction bytes");

  tracking[1].written.set(0x10, false);
  tracking[1].execStart.set(0x21, true);
  tracking[1].execFull.set(0x22, false);
  tracking[0].written.set(0x30, true);
  tracking[0].execStart.set(0x20, false);
  tracking[0].execFull.set(0x21, false);
  check(tracking[0].written.get(0x10), "later write does not affect earlier entry");
  check(!tracking[1].written.get(0x30), "earlier write does not affect later entry");
  check(tracking[1].execStart.get(0x20), "earlier clear does not affect later entry");
  check(!tracking[0].execStart.get(0x21), "later start does not affect earlier entry");
  check(tracking[0].execFull.get(0x22), "later clear does not affect earlier bytes");
  check(tracking[1].execFull.get(0x21), "earlier clear does not affect later bytes");

  tracking.appendCopy();
  check(!tracking[2].written.get(0x10) && tracking[2].execStart.get(0x21) &&
            !tracking[2].execFull.get(0x22),
        "append inherits the latest entry, including cleared bits");
  tracking[2].execFull.set(0xffff, true);
  check(!tracking[1].execFull.get(0xffff), "appended entries are independent");

  tracking.reset();
  check(tracking.size() == 1, "reset removes later entries");
  check(!tracking[0].written.get(0x10) && !tracking[0].written.get(0x30) &&
            !tracking[0].execStart.get(0x21) && !tracking[0].execFull.get(0x20),
        "reset clears the initial entry");
  tracking.appendCopy();
  check(!tracking[1].written.get(0x30) && !tracking[1].execFull.get(0xffff),
        "append after reset does not inherit old entries");
}

static std::string collectNop(DebugState6502 &debug, Emu6502 &emu) {
  emu.setRegs(Emu6502::Regs{0x0900, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  emu.poke(0x0900, 0xea);
  debug.setModeCollect(&emu, 0);
  DebugState6502::debugStateCB(&debug, &emu, 0x0900);
  std::ostringstream result;
  debug.finishCollection(&emu, result);
  return result.str();
}

static void testCollectionReset() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 reused;
  emu.setRegs(Emu6502::Regs{0x0300, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  emu.poke(0x0300, 0x8d);
  emu.poke(0x0301, 0x00);
  emu.poke(0x0302, 0x09);
  reused.setModeCollect(&emu, 0);
  DebugState6502::debugStateCB(&reused, &emu, 0x0300);
  std::ostringstream ignored;
  reused.finishCollection(&emu, ignored);
  reused.clearCollectedData();

  const std::string repeated = collectNop(reused, emu);
  DebugState6502 fresh;
  check(repeated == collectNop(fresh, emu), "repeated collection retains no tracking state");

  DebugState6502 restarted;
  emu.setRegs(Emu6502::Regs{0x0300, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  restarted.setModeCollect(&emu, 0);
  DebugState6502::debugStateCB(&restarted, &emu, 0x0300);
  emu.poke(0x0900, 0xea);
  DebugState6502::debugStateCB(&restarted, &emu, 0x0900);
  check(repeated == collectNop(restarted, emu), "restarting clears unsaved instruction tracking");
}

static void testInstructionEvidence() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 debug;
  auto execute = [&](uint16_t pc) {
    emu.setRegs(Emu6502::Regs{pc, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
    DebugState6502::debugStateCB(&debug, &emu, pc);
  };
  emu.poke(0x0300, 0x8d);
  emu.poke(0x0301, 0x00);
  emu.poke(0x0302, 0x09);
  emu.poke(0x0900, 0xa9);
  emu.poke(0x0901, 0x11);
  emu.poke(0x0902, 0x60);
  debug.setModeCollect(&emu, 0);
  execute(0x0300);
  execute(0x0900);
  emu.poke(0x0901, 0x22);
  execute(0x0900);
  execute(0x0900);
  execute(0x0300);
  emu.poke(0x0900, 0xea);
  emu.poke(0x0901, 0x11);
  execute(0x0900);
  emu.poke(0x0901, 0x22);
  execute(0x0900);

  std::ostringstream result;
  debug.finishCollection(&emu, result);
  const auto json = nlohmann::json::parse(result.str());
  const auto &evidence = json.at("GenerationInstructionEvidence");
  check(evidence.at("version") == 1, "evidence schema version");
  const auto &totals = evidence.at("totals");
  check(totals.at("sameOpcodeDifferentOperands").at("executions") == 2 &&
            totals.at("sameOpcodeDifferentOperands").at("pcGenerations") == 1,
        "same-opcode operand differences are counted per execution and PC/generation");
  check(totals.at("differentOpcode").at("executions") == 2 &&
            totals.at("ambiguousLegacyOperandChange").at("executions") == 1,
        "opcode changes and ambiguous legacy comparisons are counted separately");
  const auto &generations = evidence.at("generations");
  check(generations.size() == 1 && generations[0].at("generation") == 0,
        "evidence is attributed to the generation active at execution");
  const auto &firstSite = generations[0].at("sites").at(0);
  check(firstSite.at("pc") == 0x0900 &&
            firstSite.at("firstBytes") == nlohmann::json::array({0xa9, 0x11, 0x60}) &&
            firstSite.at("sameOpcodeDifferentOperands").at("instructionIndex") == 2 &&
            firstSite.at("sameOpcodeDifferentOperands").at("regs").at("pc") == 0x0900,
        "same-opcode sample preserves baseline, instruction index and registers");
  check(firstSite.at("differentOpcode").at("bytes") ==
            nlohmann::json::array({0xea, 0x11, 0x60}) &&
            firstSite.at("ambiguousLegacyOperandChange").at("bytes") ==
                nlohmann::json::array({0xea, 0x22, 0x60}) &&
            firstSite.at("ambiguousLegacyOperandChange").at("instructionIndex") == 6,
        "opcode and ambiguous samples retain separate first examples");
  const auto &legacy = json.at("FirstInstructions");
  bool legacyChanged = false;
  for (const auto &instruction : legacy)
    if (instruction.at(0) == 0x0900)
      legacyChanged = instruction.at(4).get<bool>();
  check(legacyChanged, "legacy operandChanged remains populated");

  const auto &variants = json.at("ExecutedInstructionVariants");
  check(variants.at("version") == 1 &&
            variants.at("generations").size() == json.at("generations").size(),
        "executed instruction variants use a versioned per-generation schema");
  const auto &variantGenerations = variants.at("generations");
  const auto &firstGenerationSite = variantGenerations[0].at("sites").at(0);
  auto executionsFor = [&](const nlohmann::json &site, std::vector<uint8_t> bytes) {
    for (const auto &variant : site.at("variants"))
      if (variant.at("bytes") == bytes)
        return variant.at("executions").get<uint64_t>();
    return uint64_t{0};
  };
  check(firstGenerationSite.at("pc") == 0x0900 &&
            firstGenerationSite.at("mapping") == "main-ram" &&
            executionsFor(firstGenerationSite, {0xa9, 0x22}) == 2 &&
            executionsFor(firstGenerationSite, {0xea}) == 2,
        "distinct changed instruction bytes and their execution counts are retained");
  check(variantGenerations[1].at("sites").empty(),
        "the separate final generation contains no unexecuted variants");
}

static void testOpcodeChangeCanMimicOperandChange() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 debug;
  emu.setRegs(Emu6502::Regs{0x0900, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  emu.poke(0x0900, 0xa9);
  emu.poke(0x0901, 0x11);
  debug.setModeCollect(&emu, 0);
  DebugState6502::debugStateCB(&debug, &emu, 0x0900);
  emu.poke(0x0900, 0xd0);
  emu.poke(0x0901, 0x02);
  DebugState6502::debugStateCB(&debug, &emu, 0x0900);
  std::ostringstream result;
  debug.finishCollection(&emu, result);
  const auto json = nlohmann::json::parse(result.str());
  const auto &totals = json.at("GenerationInstructionEvidence").at("totals");
  check(totals.at("ambiguousLegacyOperandChange").at("executions") == 1 &&
            totals.at("sameOpcodeDifferentOperands").at("executions") == 0,
        "a changed opcode can trigger the legacy flag without an observed operand change");
  check(json.at("FirstInstructions").at(0).at(4).get<bool>(),
        "opcode length changes preserve the legacy operand flag");
  const auto &variant = json.at("ExecutedInstructionVariants").at("generations")[0]
                            .at("sites")[0].at("variants")[0];
  check(variant.at("bytes") == nlohmann::json::array({0xd0, 0x02}) &&
            variant.at("branchTargets") == nlohmann::json::array({0x0904}),
        "variant evidence associates the branch destination with the changed branch");
}

struct ObservedWrites {
  std::vector<Emu6502::MemoryWrite> writes;
};

static void observeWrite(void *ctx, const Emu6502::MemoryWrite &write) {
  static_cast<ObservedWrites *>(ctx)->writes.push_back(write);
}

static void testOrdinaryRAMWriteObserver() {
  Emu6502 emu(0xc000, 0xcfff);
  ObservedWrites observed;
  const uint8_t program[] = {
      0xa9, 0x22,       // LDA #$22
      0x8d, 0x00, 0x04, // STA $0400
      0x8d, 0x00, 0x04, // STA $0400 (same value)
      0xee, 0x00, 0x04, // INC $0400 (excluded RMW)
      0x8d, 0x00, 0xc0, // STA $C000 (excluded I/O)
  };
  for (size_t i = 0; i < sizeof(program); ++i)
    emu.poke(static_cast<uint16_t>(0x0300 + i), program[i]);
  emu.poke(0x0400, 0x11);
  emu.setRegs(Emu6502::Regs{0x0300, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  emu.setWriteObserver(&observed, observeWrite);

  for (unsigned instruction = 0; instruction < 5; ++instruction)
    check(emu.runFor(1) == Emu6502::StopReason::CyclesExpired,
          "write observer fixture advances one instruction");

  check(observed.writes.size() == 2, "only explicit stores to ordinary RAM are observed");
  check(observed.writes[0].pc == 0x0302 && observed.writes[0].address == 0x0400 &&
            observed.writes[0].oldValue == 0x11 && observed.writes[0].newValue == 0x22 &&
            observed.writes[1].pc == 0x0305 && observed.writes[1].address == 0x0400 &&
            observed.writes[1].oldValue == 0x22 && observed.writes[1].newValue == 0x22,
        "write events preserve the actual address and old/new values, including same-value stores");
}

struct RepeatedOpcodeWriteFixture {
  DebugState6502 *debug;
  unsigned targetExecutions = 0;
};

static Emu6502::StopReason repeatedOpcodeWriteCB(void *ctx, Emu6502 *emu, uint16_t pc) {
  auto &fixture = *static_cast<RepeatedOpcodeWriteFixture *>(ctx);
  const auto reason = DebugState6502::debugStateCB(fixture.debug, emu, pc);
  if (pc == 0x0400)
    ++fixture.targetExecutions;
  if (pc == 0x0328 && fixture.targetExecutions == 5)
    return Emu6502::StopReason::StopRequesed;
  return reason;
}

static void testRepeatedSameValueOpcodeWrites() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 debug;
  RepeatedOpcodeWriteFixture fixture{&debug};
  const uint8_t program[] = {
      0xa9, 0xea,                   // LDA #$EA
      0x8d, 0x00, 0x04,             // STA $0400
      0x20, 0x00, 0x04,             // JSR $0400
      0xa9, 0xea,                   // LDA #$EA
      0x8d, 0x00, 0x04,             // STA $0400 (same value)
      0x20, 0x00, 0x04,             // JSR $0400
      0xa9, 0xea,                   // LDA #$EA
      0x8d, 0x00, 0x04,             // STA $0400 (same value)
      0x20, 0x00, 0x04,             // JSR $0400
      0xa9, 0x38,                   // LDA #$38
      0x8d, 0x00, 0x04,             // STA $0400 (different opcode)
      0x20, 0x00, 0x04,             // JSR $0400
      0xa9, 0xea,                   // LDA #$EA (restore)
      0x8d, 0x00, 0x04,             // STA $0400
      0x20, 0x00, 0x04,             // JSR $0400
      0xea,                         // Stop at $0328 after the fifth RTS
  };
  for (size_t i = 0; i < sizeof(program); ++i)
    emu.poke(static_cast<uint16_t>(0x0300 + i), program[i]);
  emu.poke(0x0400, 0xea);           // NOP
  emu.poke(0x0401, 0x60);           // RTS after either one-byte opcode
  emu.setRegs(Emu6502::Regs{0x0300, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  emu.setDebugStateCB(&fixture, repeatedOpcodeWriteCB);
  emu.addDebugFlags(Emu6502::DebugASM);
  debug.setModeCollect(&emu, 0);

  check(emu.runFor(10000) == Emu6502::StopReason::StopRequesed &&
            fixture.targetExecutions == 5,
        "fixture executes each written opcode before stopping");

  std::ostringstream result;
  debug.finishCollection(&emu, result);
  const auto json = nlohmann::json::parse(result.str());
  const auto &generations = json.at("generations");
  check(generations.size() == 4 && generations[0].at("code").empty(),
        "same-value stores avoid saves while changed writes and the final record remain");

  const std::vector<std::vector<uint8_t>> expectedSnapshots{
      {0xea}, {0x38}, {0xea}};
  check(generations[1].at("regs").at("pc") == 0x031a &&
            generations[1].at("regs").at("a") == 0x38 &&
            generations[2].at("regs").at("pc") == 0x0322 &&
            generations[2].at("regs").at("a") == 0xea,
        "changed writes save the pre-instruction registers at the store PCs");
  std::vector<std::vector<uint8_t>> savedSnapshots;
  std::vector<std::vector<uint8_t>> uniqueExecutedBodies;
  size_t savedBytes = 0;
  for (size_t i = 1; i < generations.size(); ++i) {
    const auto &code = generations[i].at("code");
    check(code.size() == 1 && code[0].at("addr") == 0x0400,
          "each save captures the executed opcode site");
    const auto bytes = code[0].at("bytes").get<std::vector<uint8_t>>();
    savedBytes += bytes.size();
    savedSnapshots.push_back(bytes);
    if (std::find(uniqueExecutedBodies.begin(), uniqueExecutedBodies.end(), bytes) ==
        uniqueExecutedBodies.end())
      uniqueExecutedBodies.push_back(bytes);
  }
  check(savedBytes == 3, "only changed, restored and final one-byte bodies are saved");
  if (savedSnapshots != expectedSnapshots) {
    std::cerr << "Unexpected opcode snapshots:";
    for (const auto &snapshot : savedSnapshots) {
      std::cerr << " [";
      for (uint8_t byte : snapshot)
        std::cerr << std::hex << static_cast<unsigned>(byte) << ' ';
      std::cerr << ']';
    }
    std::cerr << std::dec << '\n';
    check(false, "changed opcode, restoration and final snapshots retain their order");
  }
  check(uniqueExecutedBodies == std::vector<std::vector<uint8_t>>{{0xea}, {0x38}},
        "normalized saved evidence retains the original and changed executed opcodes");

  bool foundFirstInstruction = false;
  for (const auto &instruction : json.at("FirstInstructions"))
    if (instruction.at(0) == 0x0400) {
      foundFirstInstruction =
          instruction.at(1) == 0xea && instruction.at(2) == 0x60 && instruction.at(3) == 0xff;
      break;
    }
  check(foundFirstInstruction, "initial executed bytes remain in FirstInstructions");
  const auto &evidence = json.at("GenerationInstructionEvidence");
  check(evidence.at("totals").at("differentOpcode").at("executions") == 1 &&
            evidence.at("generations").size() == 1 &&
            evidence.at("generations")[0].at("generation") == 1 &&
            evidence.at("generations")[0].at("sites")[0].at("differentOpcode").at("bytes") ==
                nlohmann::json::array({0x38, 0x60, 0xff}),
        "execution-time evidence records the changed opcode before restoration");
  const auto &variants = json.at("ExecutedInstructionVariants").at("generations")[1]
                             .at("sites")[0].at("variants")[0];
  check(variants.at("bytes") == nlohmann::json::array({0x38}) &&
            variants.at("executions") == 1,
        "changed opcode evidence remains available after redundant saves are suppressed");
}

struct DelayedSaveFixture {
  DebugState6502 *debug;
  uint16_t stopPC;
  unsigned expectedTargetExecutions;
  unsigned targetExecutions = 0;
};

static Emu6502::StopReason delayedSaveCB(void *ctx, Emu6502 *emu, uint16_t pc) {
  auto &fixture = *static_cast<DelayedSaveFixture *>(ctx);
  const auto reason = DebugState6502::debugStateCB(fixture.debug, emu, pc);
  if (pc == 0x0400 || pc == 0x0500)
    ++fixture.targetExecutions;
  if (pc == fixture.stopPC &&
      fixture.targetExecutions == fixture.expectedTargetExecutions)
    return Emu6502::StopReason::StopRequesed;
  return reason;
}

static void testDelayedSameValueSavePreservesIntermediateOperands() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 debug;
  std::vector<uint8_t> program;
  auto emit = [&](uint8_t byte) { program.push_back(byte); };
  auto write = [&](uint16_t address, uint8_t value) {
    emit(0xa9);
    emit(value);
    emit(0x8d);
    emit(static_cast<uint8_t>(address));
    emit(static_cast<uint8_t>(address >> 8));
  };
  auto execute = [&](uint16_t address) {
    emit(0x20);
    emit(static_cast<uint8_t>(address));
    emit(static_cast<uint8_t>(address >> 8));
  };

  write(0x0400, 0xa9);
  execute(0x0400);
  write(0x0500, 0xa9);
  execute(0x0500);
  write(0x0400, 0xa9);
  write(0x0401, 0x22);
  execute(0x0400);
  write(0x0401, 0x33);
  execute(0x0400);
  write(0x0500, 0xa9);
  write(0x0501, 0x55);
  execute(0x0500);
  write(0x0501, 0x66);
  execute(0x0500);
  write(0x0400, 0xa9);
  write(0x0401, 0x77);
  execute(0x0400);
  write(0x0500, 0xa9);
  write(0x0501, 0x88);
  execute(0x0500);
  const uint16_t stopPC = static_cast<uint16_t>(0x0300 + program.size());
  emit(0xea);

  for (size_t i = 0; i < program.size(); ++i)
    emu.poke(static_cast<uint16_t>(0x0300 + i), program[i]);
  for (uint16_t address : {0x0400, 0x0500}) {
    emu.poke(address, 0xa9);
    emu.poke(static_cast<uint16_t>(address + 1), address == 0x0400 ? 0x11 : 0x44);
    emu.poke(static_cast<uint16_t>(address + 2), 0x60);
  }
  emu.setRegs(Emu6502::Regs{0x0300, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  DelayedSaveFixture fixture{&debug, stopPC, 8};
  emu.setDebugStateCB(&fixture, delayedSaveCB);
  emu.addDebugFlags(Emu6502::DebugASM);
  debug.setModeCollect(&emu, 0);

  check(emu.runFor(100000) == Emu6502::StopReason::StopRequesed &&
            fixture.targetExecutions == 8,
        "two operand-changing code sites execute before the recording stops");
  check(emu.getRegs().a == 0x88 && emu.peek(0x0401) == 0x77 && emu.peek(0x0501) == 0x88,
        "interpreter result reflects the final executed operands at both sites");

  std::ostringstream result;
  debug.finishCollection(&emu, result);
  const auto json = nlohmann::json::parse(result.str());
  const auto &generations = json.at("generations");
  check(generations.size() == 2 && generations[0].at("code").empty(),
        "same-value opcode stores are coalesced into the separate final record");

  auto segmentAt = [](const nlohmann::json &generation, uint16_t address) {
    for (const auto &segment : generation.at("code"))
      if (segment.at("addr") == address)
        return segment.at("bytes").get<std::vector<uint8_t>>();
    return std::vector<uint8_t>{};
  };
  const std::map<uint16_t, std::vector<uint8_t>> expectedSnapshot{
      {0x0400, {0xa9, 0x77}}, {0x0500, {0xa9, 0x88}}};
  size_t savedBytes = 0;
  for (const auto &[address, bytes] : expectedSnapshot) {
    check(segmentAt(generations[1], address) == bytes,
          "the final save retains both code segments' current executed operands");
    savedBytes += segmentAt(generations[1], address).size();
  }
  check(savedBytes == 4, "the final snapshot retains both two-byte code segments");

  const auto &evidence = json.at("GenerationInstructionEvidence").at("generations");
  check(evidence.size() == 1 && evidence[0].at("generation") == 0,
        "operand evidence remains attached to the unsplit execution interval");
  auto checkOperandSample = [&](uint16_t pc, uint8_t operand, uint64_t executions) {
    for (const auto &site : evidence[0].at("sites"))
      if (site.at("pc") == pc) {
        const auto &sample = site.at("sameOpcodeDifferentOperands");
        check(sample.at("executions") == executions &&
                  sample.at("bytes") == nlohmann::json::array({0xa9, operand, 0x60}),
              "operand evidence stores the first observed sample and total execution count");
        return;
      }
    check(false, "operand-change site is present in generation evidence");
  };
  checkOperandSample(0x0400, 0x22, 3);
  checkOperandSample(0x0500, 0x55, 3);

  const auto &variantGenerations = json.at("ExecutedInstructionVariants").at("generations");
  auto hasVariant = [&](size_t generation, uint16_t pc, uint8_t operand) {
    for (const auto &site : variantGenerations[generation].at("sites")) {
      if (site.at("pc") != pc)
        continue;
      for (const auto &variant : site.at("variants"))
        if (variant.at("bytes") == nlohmann::json::array({0xa9, operand}))
          return variant.at("executions") == 1;
    }
    return false;
  };
  check(hasVariant(0, 0x0400, 0x22) && hasVariant(0, 0x0400, 0x33) &&
            hasVariant(0, 0x0400, 0x77) && hasVariant(0, 0x0500, 0x55) &&
            hasVariant(0, 0x0500, 0x66) && hasVariant(0, 0x0500, 0x88),
        "all intermediate operand versions survive in the coalesced generation");
}

static void testComputedStoresAndRestore() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 debug;
  const uint8_t program[] = {
      0xa9, 0xea,                   // LDA #$EA
      0x8d, 0x00, 0x04,             // STA $0400
      0x20, 0x00, 0x04,             // JSR $0400
      0xa2, 0x01,                   // LDX #$01
      0xa9, 0xea,                   // LDA #$EA
      0x9d, 0xff, 0x03,             // STA $03FF,X (same value)
      0xa0, 0x00,                   // LDY #$00
      0x91, 0x10,                   // STA ($10),Y (same value)
      0xa9, 0x38,                   // LDA #$38
      0x91, 0x10,                   // STA ($10),Y (changed value)
      0x20, 0x00, 0x04,             // JSR $0400
      0xa9, 0xea,                   // LDA #$EA
      0x91, 0x10,                   // STA ($10),Y (restore)
      0x20, 0x00, 0x04,             // JSR $0400
      0xea,                         // Stop at $0321
  };
  for (size_t i = 0; i < sizeof(program); ++i)
    emu.poke(static_cast<uint16_t>(0x0300 + i), program[i]);
  emu.poke(0x0010, 0x00);
  emu.poke(0x0011, 0x04);
  emu.poke(0x0400, 0xea);
  emu.poke(0x0401, 0x60);
  emu.setRegs(Emu6502::Regs{0x0300, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  emu.addDebugFlags(Emu6502::DebugASM);
  DelayedSaveFixture fixture{&debug, 0x0321, 3};
  emu.setDebugStateCB(&fixture, delayedSaveCB);
  debug.setModeCollect(&emu, 0);

  check(emu.runFor(10000) == Emu6502::StopReason::StopRequesed &&
            fixture.targetExecutions == 3,
        "indexed and indirect stores execute through the expected target variants");

  std::ostringstream result;
  debug.finishCollection(&emu, result);
  const auto json = nlohmann::json::parse(result.str());
  const auto &generations = json.at("generations");
  check(generations.size() == 4 && generations[0].at("code").empty(),
        "same-value computed stores do not save; changed and restored stores still do");
  auto segmentAt = [](const nlohmann::json &generation, uint16_t address) {
    for (const auto &segment : generation.at("code"))
      if (segment.at("addr") == address)
        return segment.at("bytes").get<std::vector<uint8_t>>();
    return std::vector<uint8_t>{};
  };
  check(segmentAt(generations[1], 0x0400) == std::vector<uint8_t>{0xea} &&
            segmentAt(generations[2], 0x0400) == std::vector<uint8_t>{0x38} &&
            segmentAt(generations[3], 0x0400) == std::vector<uint8_t>{0xea},
        "computed changed and restore writes snapshot the prior byte and final code");
  check(generations[1].at("regs").at("pc") == 0x0315 &&
            generations[2].at("regs").at("pc") == 0x031c,
        "indirect writes retain their pre-instruction save registers");
}

static void testReadModifyWriteRemainsConservative() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 debug;
  const uint8_t program[] = {
      0xa9, 0xa8,       // LDA #TAY opcode
      0x8d, 0x00, 0x04, // STA $0400
      0x20, 0x00, 0x04, // JSR $0400
      0xee, 0x00, 0x04, // INC $0400 (RMW remains unsuppressed)
      0x20, 0x00, 0x04, // JSR $0400 (now LDA #$60)
      0xea,             // Stop at $030E
  };
  for (size_t i = 0; i < sizeof(program); ++i)
    emu.poke(static_cast<uint16_t>(0x0300 + i), program[i]);
  emu.poke(0x0400, 0xa8);
  emu.poke(0x0401, 0x60);
  emu.poke(0x0402, 0x60);
  emu.setRegs(Emu6502::Regs{0x0300, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  DelayedSaveFixture fixture{&debug, 0x030e, 2};
  emu.setDebugStateCB(&fixture, delayedSaveCB);
  emu.addDebugFlags(Emu6502::DebugASM);
  debug.setModeCollect(&emu, 0);

  check(emu.runFor(10000) == Emu6502::StopReason::StopRequesed &&
            fixture.targetExecutions == 2 && emu.getRegs().a == 0x60,
        "RMW keeps the original execution behavior");

  std::ostringstream result;
  debug.finishCollection(&emu, result);
  const auto json = nlohmann::json::parse(result.str());
  const auto &generations = json.at("generations");
  check(generations.size() == 3 && generations[1].at("code").size() == 1 &&
            generations[1].at("code")[0].at("addr") == 0x0400 &&
            generations[1].at("code")[0].at("bytes") == nlohmann::json::array({0xa8}) &&
            generations[2].at("code")[0].at("bytes") ==
                nlohmann::json::array({0xa9, 0x60}),
        "RMW retains its pre-write save and final executed version");
}

struct OverlapWriteFixture {
  DebugState6502 *debug;
  uint16_t stopPC;
  unsigned executions = 0;
};

static Emu6502::StopReason overlapWriteCB(void *ctx, Emu6502 *emu, uint16_t pc) {
  auto &fixture = *static_cast<OverlapWriteFixture *>(ctx);
  const auto reason = DebugState6502::debugStateCB(fixture.debug, emu, pc);
  if (pc == 0x0400 || pc == 0x0401)
    ++fixture.executions;
  if (pc == fixture.stopPC && fixture.executions == 3)
    return Emu6502::StopReason::StopRequesed;
  return reason;
}

static void testOverlappingExecutedStartsKeepPreWriteSnapshot() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 debug;
  const uint8_t program[] = {
      0xa9, 0xa9,       // LDA #$A9
      0x8d, 0x00, 0x04, // STA $0400
      0xa9, 0xea,       // LDA #$EA
      0x8d, 0x01, 0x04, // STA $0401
      0x20, 0x00, 0x04, // JSR $0400: LDA #$EA
      0x20, 0x01, 0x04, // JSR $0401: overlapping NOP
      0xa9, 0x38,       // LDA #$38
      0x8d, 0x01, 0x04, // STA $0401
      0x20, 0x01, 0x04, // JSR $0401: SEC
      0xea,             // Stop at $0318
  };
  for (size_t i = 0; i < sizeof(program); ++i)
    emu.poke(static_cast<uint16_t>(0x0300 + i), program[i]);
  emu.poke(0x0400, 0xa9);
  emu.poke(0x0401, 0xea);
  emu.poke(0x0402, 0x60);
  emu.setRegs(Emu6502::Regs{0x0300, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  OverlapWriteFixture fixture{&debug, 0x0318};
  emu.setDebugStateCB(&fixture, overlapWriteCB);
  emu.addDebugFlags(Emu6502::DebugASM);
  debug.setModeCollect(&emu, 0);

  check(emu.runFor(10000) == Emu6502::StopReason::StopRequesed &&
            fixture.executions == 3,
        "both overlapping instruction starts execute before and after the write");

  std::ostringstream result;
  debug.finishCollection(&emu, result);
  const auto json = nlohmann::json::parse(result.str());
  const auto &generations = json.at("generations");
  check(generations.size() == 3 && generations[1].at("code").size() == 1 &&
            generations[1].at("code")[0].at("addr") == 0x0400 &&
            generations[1].at("code")[0].at("bytes") ==
                nlohmann::json::array({0xa9, 0xea}),
        "a changed overlapping byte is restored in the complete pre-write segment");
  check(generations[2].at("code").size() == 1 &&
            generations[2].at("code")[0].at("addr") == 0x0401 &&
            generations[2].at("code")[0].at("bytes") == nlohmann::json::array({0x38}),
        "the overlapping changed instruction is captured by the final save");
}

int main() {
  testTracking();
  testCollectionReset();
  testInstructionEvidence();
  testOpcodeChangeCanMimicOperandChange();
  testOrdinaryRAMWriteObserver();
  testRepeatedSameValueOpcodeWrites();
  testDelayedSameValueSavePreservesIntermediateOperands();
  testComputedStoresAndRestore();
  testReadModifyWriteRemainsConservative();
  testOverlappingExecutedStartsKeepPreWriteSnapshot();
  return 0;
}
