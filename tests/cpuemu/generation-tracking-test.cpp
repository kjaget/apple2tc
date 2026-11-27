#include "apple2tc/DebugState6502.h"

#include "nlohmann/json.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>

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
  check(generations.size() == 2 && generations[0].at("generation") == 0 &&
            generations[1].at("generation") == 1,
        "evidence is attributed to the generation active at execution");
  const auto &firstSite = generations[0].at("sites").at(0);
  check(firstSite.at("pc") == 0x0900 &&
            firstSite.at("firstBytes") == nlohmann::json::array({0xa9, 0x11, 0x60}) &&
            firstSite.at("sameOpcodeDifferentOperands").at("instructionIndex") == 2 &&
            firstSite.at("sameOpcodeDifferentOperands").at("regs").at("pc") == 0x0900,
        "same-opcode sample preserves baseline, instruction index and registers");
  const auto &changedSite = generations[1].at("sites").at(0);
  check(changedSite.at("differentOpcode").at("bytes") ==
            nlohmann::json::array({0xea, 0x11, 0x60}) &&
            changedSite.at("ambiguousLegacyOperandChange").at("bytes") ==
                nlohmann::json::array({0xea, 0x22, 0x60}) &&
            changedSite.at("ambiguousLegacyOperandChange").at("instructionIndex") == 6,
        "opcode and ambiguous samples retain separate first examples");
  const auto &legacy = json.at("FirstInstructions");
  bool legacyChanged = false;
  for (const auto &instruction : legacy)
    if (instruction.at(0) == 0x0900)
      legacyChanged = instruction.at(4).get<bool>();
  check(legacyChanged, "legacy operandChanged remains populated");
}

static void testOpcodeChangeCanMimicOperandChange() {
  Emu6502 emu(0xc000, 0xcfff);
  DebugState6502 debug;
  emu.setRegs(Emu6502::Regs{0x0900, 0, 0, 0, Emu6502::STATUS_IGNORED, 0xff});
  emu.poke(0x0900, 0xa9);
  emu.poke(0x0901, 0x11);
  debug.setModeCollect(&emu, 0);
  DebugState6502::debugStateCB(&debug, &emu, 0x0900);
  emu.poke(0x0900, 0xea);
  emu.poke(0x0901, 0x22);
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
}

int main() {
  testTracking();
  testCollectionReset();
  testInstructionEvidence();
  testOpcodeChangeCanMimicOperandChange();
  return 0;
}
