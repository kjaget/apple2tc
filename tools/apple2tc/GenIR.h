/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "Disas.h"
#include "ir/IR.h"

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <unordered_map>

using namespace ir;

struct GenerationPlan;
struct UnitPlan;
struct StoreUnitPlan;
struct RegionUnits;

class GenIR {
  std::shared_ptr<Disas> dis_;
  const RuntimeData *const runData_;
  const RuntimeData::BaseStats *const baseStats_;
  IRContext *const ctx_;
  IRBuilder builder_;

  /// Current PC.
  uint16_t pc_ = 0;
  /// Whether the current operand supports self modification.
  bool selfModOperand_ = false;
  /// Cycles the rest of the enclosing block still owes after the instruction
  /// being generated; genInst() emits it as SetIoOwed for I/O-capable accesses.
  unsigned ioOwed_ = 0;

  /// Map from an AsmBlock to an IR BasicBlock.
  std::unordered_map<const AsmBlock *, BasicBlock *> asmBlockMap_{};

  /// The state the instruction being generated was taken from. `dis_` for the
  /// single-state path; the body's own state when generating from a plan.
  const Disas *bodyState_ = nullptr;
  /// Operands the plan reads at run time (plan mode only).
  const std::set<uint16_t> *dynamicOperands_ = nullptr;
  /// Whether decimal-mode ADC/SBC code must be generated.
  bool decimalPossible_ = true;

  // --- Generation from a plan (docs/plans/2026-12-13-ir-generation-plan.md) ---
  const GenerationPlan *plan_ = nullptr;
  /// The unit whose body is being generated.
  const UnitPlan *curUnit_ = nullptr;
  std::map<std::pair<const UnitPlan *, uint16_t>, BasicBlock *> entryBlocks_{};
  std::map<std::pair<const UnitPlan *, int>, BasicBlock *> bodyBlocks_{};
  std::map<std::pair<uint16_t, uint8_t>, BasicBlock *> planAborts_{};
  std::map<std::pair<uint16_t, uint8_t>, BasicBlock *> upperDispatches_{};
  /// Blocks that count the exit from a store to main RAM, by target pc.
  std::map<uint16_t, BasicBlock *> storeLeaves_{};
  /// Region dispatch blocks by (region index, pc) and the signature table index
  /// of each region (created on first use).
  std::map<std::pair<size_t, uint16_t>, BasicBlock *> regionDispatches_{};
  std::map<size_t, uint32_t> regionTables_{};
  /// The region version unit being generated, and whether the body being
  /// generated has a store that may change the region's signature.
  const RegionUnits *curRegion_ = nullptr;
  uint32_t curVersion_ = 0;
  bool bodyRecheck_ = false;
  /// Branch targets of each dynamic instruction: the union over every state.
  std::map<uint16_t, std::vector<uint16_t>> planBranches_{};
  /// Blocks whose contents are still to be generated.
  std::vector<std::function<void()>> work_{};
  Module *module_ = nullptr;

public:
  GenIR(const std::shared_ptr<Disas> &disas, IRContext *ctx);
  ~GenIR();

  Module *run();
  /// Generate from the generation plan; `dis` (the constructor's) is its base state.
  Module *runPlan(const GenerationPlan &plan, std::optional<bool> disk2ROM);

private:
  const std::vector<uint16_t> *branchTargetsFrom(uint16_t addr) const {
    if (plan_) {
      const auto it = planBranches_.find(addr);
      return it != planBranches_.end() ? &it->second : nullptr;
    }
    return dis_->branchTargetsFrom(addr);
  }

  void emitInitRegs(const Regs &regs);
  void genAsmBlock(const AsmBlock &asmBlock);
  void genInst(uint16_t pc, const CPUInst &inst, const AsmBlock *asmBlock);

  // Plan mode.
  /// The block an edge from the body being generated to \p pc must target.
  BasicBlock *resolvePlan(uint16_t pc);
  /// The block that handles control arriving at \p pc from anywhere (dynamic
  /// targets, return addresses): the common entry, or an upper-memory selector.
  BasicBlock *dispatchPlan(uint16_t pc);
  /// A SelectStore block for \p pc. kind: see SelectStore in ir/Values.def.
  BasicBlock *upperDispatch(uint16_t pc, uint8_t kind);
  const StoreUnitPlan *storeOf(const UnitPlan &unit) const;
  /// The region (and version) whose unit this is, or null.
  const RegionUnits *regionOf(const UnitPlan &unit, uint32_t *version) const;
  /// The region that covers \p pc, or null.
  const RegionUnits *regionCovering(uint16_t pc) const;
  /// The dispatch block for \p pc inside \p region: selects the version.
  BasicBlock *regionDispatch(const RegionUnits &region, uint16_t pc);
  bool inStoreUnit() const;
  BasicBlock *planAbort(uint16_t pc, const char *text, uint16_t target);
  BasicBlock *planEntryBlock(const UnitPlan &unit, uint16_t pc);
  BasicBlock *planBodyBlock(const UnitPlan &unit, int bodyId);
  void genPlanEntry(const UnitPlan &unit, uint16_t pc, BasicBlock *entry);
  void genPlanBody(const UnitPlan &unit, int bodyId, BasicBlock *block);
  /// The block after the instruction at \p pc: the next asm block, or in plan mode
  /// the plan's block for the address that follows it.
  BasicBlock *resolveFall(const AsmBlock *asmBlock, uint16_t pc, const CPUInst &inst);

  void addBranchTargets(Instruction * inst, const std::vector<uint16_t> *targets);
  BasicBlock *createBB(uint32_t addr, bool real);
  BasicBlock *createAbortBlock(uint16_t target, uint8_t reason);
  BasicBlock *basicBlockFor(const AsmBlock *asmBlock);
  BasicBlock *resolveBranch(uint16_t addr);
  BasicBlock *resolveFallBranch(const AsmBlock &curAsmBlock);

  Value *emitUpdateNZ(Value *value8);
  Value *emitUpdateNZC(Value *value16);

  Value *emitEncodeFlags();
  void emitDecodeFlags(Value *value8);
  void emitADC(const CPUInst &inst);
  void emitSBC(const CPUInst &inst);
  Value *emitLoadReg8(CPURegKind cpuReg);
  void emitStoreReg8(CPURegKind cpuReg, Value *value);
  void emitCmpCPUReg(const CPUInst &inst, CPURegKind cpuReg);
  void emitJCond(bool jTrue, const CPUInst &inst, Value *cond, const AsmBlock *asmBlock);
  void emitWrite(const CPUInst &inst, Value *addr, Value *value);
  Value *genRead(const CPUInst &inst);
  Value *genAddr(const CPUInst &inst);

  /// Load from non-IO.
  Value *emitRamPeek16(uint16_t addr);
  Value *emitAutoPeek16(uint16_t addr);
  Value *emitAutoPeek16(Value *addr);
  Value *emitPeek16_zpg(uint8_t addr);
  Value *emitPeek16_zpg(Value *addr);
  Value *emitAutoPeek8(Value *addr);
  void emitAutoPoke8(Value *addr, Value *value);

  /// Check if the specified address with specified width is guaranteed to be
  /// outside of the Apple2 IO range
  ///
  /// \param width offset to subtract from the IO range (to account for 16-bit
  ///     loads).
  /// \return true if the specified 16-bit address is guaranteed to be less than
  ///     A2_IO_RANGE_START.
  static bool isAddrNonIO(Value *addr, unsigned width = 1);
};