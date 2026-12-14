/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "ir/ValueList.h"
#include "ReplacementRegions.h"

#include "DisassemblyReuse.h"
#include "GenerationState.h"
#include "apple2tc/IteratorRange.h"
#include "apple2tc/d6502.h"

#include <array>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// Forward declarations.
class Disas;
class SimpleCGenerationPlan;

/// Whether an instruction can make a data access that the I/O space (plan
/// 11.26) could answer, so it is timed at the cycles through itself
/// (SetIoOwed / s_io_owed). Absolute, indexed and indirect data accesses only.
/// JMP and JSR are left out: JSR only pushes, and JMP reads no data (JMP (ind)
/// reads its pointer, which is not an I/O location in practice). Leaving JMP
/// out also keeps the Pop8, Pop8, Jmp sequence that matchAltExit() requires
/// adjacent.
inline bool mayAccessIoSpace(CPUInst inst) {
  if (inst.kind == CPUInstKind::JMP || inst.kind == CPUInstKind::JSR)
    return false;
  switch (inst.addrMode) {
  case CPUAddrMode::Abs:
  case CPUAddrMode::Abs_X:
  case CPUAddrMode::Abs_Y:
  case CPUAddrMode::Ind:
  case CPUAddrMode::X_Ind:
  case CPUAddrMode::Ind_Y:
    return true;
  default:
    return false;
  }
}

struct Range {
  uint16_t from;
  /// Inclusive end of range.
  uint16_t to;

  Range(uint16_t from, uint16_t to) : from(from), to(to) {}

  [[nodiscard]] bool empty() const {
    return from > to;
  }

  [[nodiscard]] uint32_t byte_length() const {
    return (uint32_t)to - from + 1;
  }

  [[nodiscard]] bool inside(uint16_t addr) const {
    return addr >= from && addr <= to;
  }

  void operator|=(const Range &o) {
    from = std::min(from, o.from);
    to = std::max(to, o.to);
  }
};

inline bool operator<(const Range &a, const Range &b) {
  return a.from < b.from;
}

Range intersect(const Range &a, const Range &b);

struct CompareRange {
  using is_transparent = void;
  bool operator()(const Range &a, const Range &b) const {
    return a.from < b.from;
  }
  bool operator()(const Range &a, uint16_t b) const {
    return a.from < b;
  }
  bool operator()(uint16_t a, const Range &b) const {
    return a < b.from;
  }
};

/// A "Basic Block" of 6502 Assembler instructions. It contains a maximum of one
/// "terminator instruction" - a branch, subroutine call, return, BRK, or invalid
/// instruction - which, if present, must be last.
///
/// It can optionally "fall" to a "next block", with or without a terminator
/// instruction.
class AsmBlock {
public:
  using BlockList = ir::ValueList<AsmBlock, AsmBlock>;
  static constexpr unsigned kNameSize = 8;

  explicit AsmBlock(uint16_t addr) : addr_(addr), successors_(this) {
    name_[0] = 0;
  }

  /// Set end address of the block (exclusive), before it is finished.
  /// We need this as a separate step before calling `finish()`, because adding
  /// backwards branches might split the block in two.
  void setEndAddress(uint32_t end) {
    assert(size_ == 0 && "block end can only be set once");
    size_ = end - addr_;
  }

  /// "Finish" the block by assigning the terminating branches. The end address
  /// must already have been set.
  void finish(AsmBlock *fall, AsmBlock *branch, bool invalid = false) {
    assert(size_ != 0 && "Block size must have already been set");
    assert(successors_.empty() && "Successors must not have been initialized");
    successors_.push_back(fall);
    if (branch)
      successors_.push_back(branch);
    invalid_ = invalid;
  }

  uint32_t addr() const {
    return addr_;
  }
  /// Exclusive end address (start + size).
  uint32_t endAddr() const {
    return addr_ + size_;
  }
  uint32_t size() const {
    return size_;
  }
  bool invalid() const {
    return invalid_;
  }

  [[nodiscard]] bool misaligned() const {
    return misaligned_;
  }
  void setMisaligned(bool misaligned) {
    misaligned_ = misaligned;
  }

  [[nodiscard]] bool implicit() const {
    return userList_.empty();
  }
  [[nodiscard]] const BlockList::UserListType &userList() const {
    return userList_;
  }

  [[nodiscard]] const char *name() const {
    return name_;
  }
  void setName(const char *name) {
    snprintf(name_, sizeof(name_), "%s", name);
  }

  [[nodiscard]] bool addrInside(uint32_t addr) const {
    return addr >= addr_ && addr < addr_ + size_;
  }

  /// \p nextBlock must be an unfinished empty block (\c size_ == 0). Its address
  /// must correspond to an instruction in this block, other than the first one.
  /// Split this block in two parts at that address and have it "fall" into
  /// \p nextBlock. Move all successors into nextBlock.
  ///
  /// This is essentially what happens when we discover a label in the middle
  /// of an existing block.
  void splitInto(AsmBlock *nextBlock);

  void setDecodedBody(std::shared_ptr<const DecodedInstructionBody> body) {
    decodedBody_ = std::move(body);
  }
  const std::shared_ptr<const DecodedInstructionBody> &decodedBody() const {
    return decodedBody_;
  }

  const AsmBlock *getFallBlock() const {
    return successors_.empty() ? nullptr : successors_[0].value();
  }
  const AsmBlock *getFallBlock(const Disas *) const {
    return getFallBlock();
  }
  size_t successorCount() const {
    return successors_.size();
  }
  const AsmBlock *successor(size_t index) const {
    return successors_[index].value();
  }

  class EndIterator {
    friend class AsmBlock;
    explicit EndIterator(uint32_t addr) : addr_(addr) {}

  public:
    bool operator<(const EndIterator &other) const {
      return addr_ < other.addr_;
    }
    bool operator>(const EndIterator &other) const {
      return addr_ > other.addr_;
    }
    bool operator==(const EndIterator &other) const {
      return addr_ == other.addr_;
    }
    bool operator!=(const EndIterator &other) const {
      return addr_ != other.addr_;
    }

  protected:
    uint32_t addr_;
  };

  class InstIterator : public EndIterator {
    friend class AsmBlock;

    /// Constructor used for begin().
    explicit InstIterator(
        const Disas *disas,
        uint32_t addr,
        std::shared_ptr<const DecodedInstructionBody> body);

  public:
    using Inst = DecodedInstruction;

    InstIterator &operator++();
    const Inst &operator*() {
      return inst_;
    }
    const Inst *operator->() {
      return &inst_;
    }

  private:
    const Disas *disas_;
    Inst inst_;
    std::shared_ptr<const DecodedInstructionBody> body_{};
    size_t bodyIndex_ = 0;
  };

  [[nodiscard]] auto instructions(const Disas *disas) const {
    return makeIteratorRange(
        InstIterator(disas, addr_, decodedBody_), EndIterator(addr_ + size_));
  }

  /// Sum of cpuInstCycles() over every instruction in the block: the cost of
  /// executing it once, straight through. If the block ends in a conditional
  /// branch, this is specifically the *not-taken* cost -- cpuInstCycles()
  /// already excludes the taken-branch +1, which the caller must attribute to
  /// the taken edge itself, not to this total. GenIR.cpp and PrintSimpleC.cpp
  /// both call this rather than each summing it themselves, so the IR and the
  /// generated C cannot drift apart the way the old, unrelated `size() * 1.7`
  /// estimates in each could.
  [[nodiscard]] unsigned baseCycles(const Disas *disas) const;

private:
  friend class ir::ValueListBase<AsmBlock, AsmBlock>;

  BlockList::UserListType userList_{};
  uint32_t addr_;
  uint32_t size_ = 0;
  bool invalid_ = false;
  /// This block starts at the middle of an instruction in an earlier overlapping
  /// block.
  bool misaligned_ = false;
  std::shared_ptr<const DecodedInstructionBody> decodedBody_{};
  /// Successor 0 is always the fall block. It may be empty.
  BlockList successors_;
  char name_[kNameSize];
};

struct CompactAsmBlock {
  uint16_t address_;
  uint32_t endAddress_;
  std::array<uint32_t, 2> successors_{};
  uint8_t successorCount_ = 0;
  bool invalid_ = false;
  bool misaligned_ = false;
  std::shared_ptr<const DecodedInstructionBody> decodedBody_{};

  uint32_t addr() const {
    return address_;
  }
  uint32_t endAddr() const {
    return endAddress_;
  }
  uint32_t size() const {
    return endAddress_ - address_;
  }
  bool invalid() const {
    return invalid_;
  }
  bool misaligned() const {
    return misaligned_;
  }
  const DecodedInstructionBody &instructions(const Disas *) const {
    return *decodedBody_;
  }
  const CompactAsmBlock *getFallBlock(const Disas *disas) const;
  unsigned baseCycles(const Disas *disas) const;
};

class CompactAsmBlockStore {
public:
  using Handle = uint32_t;
  struct MemoryStats {
    uint64_t blockCount = 0;
    uint64_t blockCapacity = 0;
    uint64_t handleBucketCount = 0;
  };

  Handle intern(CompactAsmBlock block);
  const CompactAsmBlock &at(Handle handle) const {
    return blocks_.at(handle);
  }
  size_t size() const {
    return blocks_.size();
  }
  MemoryStats memoryStats() const;

private:
  struct Key {
    uint16_t address;
    uint32_t endAddress;
    std::array<uint32_t, 2> successors;
    uint8_t successorCount;
    bool invalid;
    bool misaligned;
    const DecodedInstructionBody *decodedBody;

    friend bool operator==(const Key &a, const Key &b) {
      return a.address == b.address && a.endAddress == b.endAddress &&
          a.successors == b.successors && a.successorCount == b.successorCount &&
          a.invalid == b.invalid && a.misaligned == b.misaligned &&
          a.decodedBody == b.decodedBody;
    }
  };
  struct KeyHash {
    size_t operator()(const Key &key) const;
  };

  static Key keyFor(const CompactAsmBlock &block);

  std::deque<CompactAsmBlock> blocks_{};
  std::unordered_map<Key, Handle, KeyHash> handles_{};
};

struct MemRange : public Range {
  bool writable;

  MemRange(uint16_t from, uint16_t to, bool writable) : Range(from, to), writable(writable) {}
};

struct Regs {
  /// Negative.
  static constexpr uint8_t STATUS_N = 0x80;
  /// Overflow.
  static constexpr uint8_t STATUS_V = 0x40;
  /// Ignored..
  static constexpr uint8_t STATUS_IGNORED = 0x20;
  /// Break.
  static constexpr uint8_t STATUS_B = 0x10;
  /// Decimal.
  static constexpr uint8_t STATUS_D = 0x08;
  /// Interrupt.
  static constexpr uint8_t STATUS_I = 0x04;
  /// Zero.
  static constexpr uint8_t STATUS_Z = 0x02;
  /// Carry.
  static constexpr uint8_t STATUS_C = 0x01;

  uint16_t pc = 0;
  uint8_t a = 0;
  uint8_t x = 0;
  uint8_t y = 0;
  uint8_t status = 0;
  uint8_t sp = 0;
};

struct RuntimeData {
  struct BaseStats {
    /// The limit on collection of branch target.
    unsigned limit;
    /// Registers when start of collecting.
    Regs startRegs = {};
    /// Was any instruction executed with the D flag set. Derived from any source
    /// of the recording: only IR reads it (GenIR, GenIRPlan), and Simple C always
    /// emits decimal code. Not part of the machine mapping (remaining-work plan B3).
    bool decimalSet = false;
    /// Was ADC ever executed with D flag set.
    bool decimalADC = false;
    /// Was SBC ever executed with D flag set.
    bool decimalSBC = false;
    /// Did the stack ever overflow?
    bool stackOverflow = false;
    /// Did the stack ever underflow?
    bool stackUnderflow = false;
  };
  /// Store of a generation segment: main RAM, or a language-card store
  /// (a2_lc_store_t values 0-3, named "rom", "bank1", "bank2", "high" in JSON).
  static constexpr uint8_t kMainStore = 0xFF;
  struct Segment {
    /// CPU address of the first byte.
    uint16_t addr;
    std::vector<uint8_t> bytes;
    /// kMainStore, or the card store that the bytes belong to (at $D000-$FFFF).
    uint8_t store = kMainStore;
  };
  struct Generation {
    Regs regs{};
    std::vector<Segment> code{};
    Generation() {};
  };
  struct InstructionEvidence {
    std::map<uint16_t, std::array<bool, 3>> dynamicOperands;
    std::map<uint16_t, std::set<uint8_t>> opcodes;
  };
  struct LanguageCardStart {
    bool powerOn = false;
    std::vector<uint8_t> bank1, bank2, high, rom, mainRAM;
    bool readRom = true;
    unsigned bank = 2;
    bool writeProtected = true;
    uint16_t prevIOAddr = 0;
    /// The switch latch (a2_language_card_t::prewrite) at collection start.
    bool prewrite = false;
  };

  /// Statistics.
  std::unique_ptr<BaseStats> baseStats{};
  /// All branch targets seen at runtime, sorted by address.
  std::vector<uint16_t> branchTargets;
  /// All branches indexed by address of the origin.
  std::unordered_map<uint16_t, std::vector<uint16_t>> allBranches{};
  /// First-observed instruction bytes and operand changes, indexed by CPU address.
  std::optional<std::map<uint16_t, ObservedInstruction>> firstInstructions{};
  std::optional<LanguageCardStart> languageCardStart{};
  /// Set when the recording has LanguageCardTracking: upper-memory evidence and
  /// segments carry their card store (plan Section 5.3).
  bool languageCardTracking = false;
  /// First-observed bytes of instructions in $D000-$FFFF, per (store, CPU address).
  std::map<std::pair<uint8_t, uint16_t>, ObservedInstruction> upperFirstInstructions{};
  /// Keys of UpperInstructionVariants entries (their opcode and operand evidence is
  /// not used by Stage L3).
  std::set<std::pair<uint8_t, uint16_t>> upperVariantKeys{};
  /// Opcodes executed at a (store, pc) other than the first observed one.
  std::map<std::pair<uint8_t, uint16_t>, std::set<uint8_t>> upperVariantOpcodes{};
  std::optional<bool> disk2Mounted{};
  /// All executable generations.
  std::vector<Generation> generations;
  InstructionEvidence instructionEvidence{};

  /// Return the start regs if present or nullptr.
  const Regs *getStartRegs() const;

  /// Return the branch targets for a given instruction, or nullptr.
  const std::vector<uint16_t> *branchTargetsFrom(uint16_t origin) const {
    auto it = allBranches.find(origin);
    return it != allBranches.end() ? &it->second : nullptr;
  }

  static std::unique_ptr<RuntimeData> load(const std::string &path);
};

/// An extra dynamic control-flow edge, supplied with `--code-at`: the branch at
/// \c origin can transfer control to \c target.
///
/// A recording only ever proves that an edge *was* taken. Some edges are never
/// taken in a given session even though the code is plainly there -- the
/// classic case is the Apple II "inline string after JSR" idiom, where the
/// printer pops its own return address, walks the string, pushes the address of
/// the terminator and RTSes past it. That RTS target cannot be resolved
/// statically, so if the session never ran it the bytes after the string are
/// classified as data and never decompiled.
///
/// These edges are asserted by hand rather than observed, so they belong in
/// their own file and not in the recording, which must stay a faithful record
/// of what actually happened.
struct CodeAtEdge {
  uint16_t origin;
  uint16_t target;
};

/// Parse a `--code-at` file. Each non-empty line is "ORIGIN TARGET", both
/// hexadecimal with an optional '$' prefix; '#' starts a comment.
std::vector<CodeAtEdge> loadCodeAt(const std::string &path);

/// Parse an `--inline-str` file: one routine address per line, hexadecimal with
/// an optional '$' prefix, '#' starts a comment.
///
/// Each address names a routine that takes its argument as NUL-terminated bytes
/// placed immediately after the `JSR` that calls it, and returns *past* them --
/// the Apple II inline-string idiom, described at CodeAtEdge above.
///
/// Declaring one changes two things. The bytes stop being traced as code, which
/// is where a listing's "ERROR: Invalid instruction" at the head of a string
/// comes from; and the call's fall-through becomes the byte after the
/// terminator, which is the address control actually resumes at.
///
/// The routine must also be externalized with `--extern-routines`, and
/// apple2tc refuses the combination otherwise. A generated body would still
/// pop its return address off the emulated stack, and that address has just
/// been moved past the string -- so it would print from the wrong place, and
/// nothing about the output would look wrong. The hand-written replacement
/// receives the original address as its `ret_addr` argument, because
/// ExternRoutines derives that from the call site rather than from the
/// fall-through.
std::vector<uint16_t> loadInlineStr(const std::string &path);

/// A region identified as something other than code: an asset, a table, a
/// buffer. Declared by hand, because deciding that bytes are data is a
/// conclusion about the program, not something the disassembler can derive.
struct KnownDataRange {
  uint16_t from;
  uint16_t to;
  std::string name;
};

/// Parse a `--known-data` file. Each non-empty line is "FROM TO name", the
/// addresses hexadecimal with an optional '$' prefix; '#' starts a comment.
std::vector<KnownDataRange> loadKnownData(const std::string &path);

/// The replacement regions of a generation run and which versions of each
/// region every representative state holds (plan section 4.6).
struct RegionLayout {
  const replacement_regions::Plan *plan = nullptr;
  /// state -> region -> versions
  std::vector<std::vector<std::set<uint32_t>>> stateVersions;
};

class Disas {
public:
  struct GenerationWarnings {
    std::map<uint16_t, uint64_t> undefinedMemory;
    std::map<uint16_t, uint64_t> invalidInstruction;
  };
  struct GenerationMemoryStats {
    uint64_t objectBytes = 0;
    uint64_t fixedMemoryBytes = 0;
    uint64_t memRangesSize = 0;
    uint64_t memRangesCapacity = 0;
    uint64_t asmBlocksSize = 0;
    uint64_t compactHandlesSize = 0;
    uint64_t compactHandlesCapacity = 0;
    uint64_t workDequeSize = 0;
    uint64_t workDequeCapacity = 0;
    uint64_t dataLabelsSize = 0;
    uint64_t selfModifiersBuckets = 0;
    uint64_t selfModifiedSize = 0;
    uint64_t selfModifiedBuckets = 0;
    uint64_t observedCodeSize = 0;
    uint64_t branchOverlayBranches = 0;
    uint64_t branchOverlayBuckets = 0;
  };
  enum class SelfModifiedKind : uint8_t {
    Indexed,
    Certain,
  };

  explicit Disas(std::string runDataPath);
  ~Disas();

  void loadBinary(uint16_t addr, const uint8_t *data, size_t len, bool announce = true);
  void loadROM(const uint8_t *data, size_t len, bool inputROM = false);
  void loadDisk2ROM(void);

  [[nodiscard]] std::optional<uint16_t> getStart() const {
    return start_;
  }
  void setStart(uint16_t start) {
    start_ = start;
  }

  const RuntimeData *getRunData() const {
    return runData_.get();
  }
  const std::string &runDataPath() const {
    return runDataPath_;
  }
  void setRunData(std::shared_ptr<const RuntimeData> runData) {
    runData_ = std::move(runData);
  }
  const std::unordered_map<uint16_t, std::vector<uint16_t>> &allBranches() const {
    return branchOverlay_ ? branchOverlay_->allBranches : runData_->allBranches;
  }
  const std::vector<uint16_t> *branchTargetsFrom(uint16_t origin) const {
    if (!runData_)
      return nullptr;
    const auto &branches = allBranches();
    const auto it = branches.find(origin);
    return it != branches.end() ? &it->second : nullptr;
  }

  /// Record hand-asserted dynamic control-flow edges, to be merged into the
  /// runtime data at the start of run(). See CodeAtEdge and loadCodeAt().
  void setCodeAt(std::vector<CodeAtEdge> edges) {
    codeAt_ = std::move(edges);
  }

  /// Set when the generated program has language-card store units (plan 5.6):
  /// its interrupt vector is then read through the mapping.
  void setStoreUnits(bool present) {
    storeUnits_ = present;
  }

  void setDisk2ROM(bool present) {
    disk2ROM_ = present;
  }

  void setUseFirstObserved(bool enabled) {
    useFirstObserved_ = enabled;
  }

  void setGenerationMode(bool enabled) {
    generationMode_ = enabled;
  }
  void setGenerationIndex(unsigned index) {
    generationIndex_ = index;
  }
  void materializeFromProjection(const generation_state::Projection &projection,
                                 const std::vector<int16_t> &values,
                                 const std::vector<int16_t> &cardValues);
  /// Card RAM of the materialized state: bank 1, bank 2, then high RAM, as in
  /// generation_state::kCardBank1Base. Empty until materializeFromProjection().
  const std::vector<uint8_t> &languageCardImage() const {
    return languageCardImage_;
  }
  /// Per card store, how many upper first-observed instructions it has, how many
  /// match this state's card image (planned by a RAM view), and how many differ
  /// from the card ROM (what the ROM-only generator reports as a byte mismatch).
  /// romMismatch is 0 when the start state has no ROM image (power-on).
  struct UpperStoreCount {
    uint8_t store;
    unsigned entries;
    unsigned matchView;
    unsigned romMismatch;
  };
  std::vector<UpperStoreCount> upperStoreCounts() const;
  /// Makes $D000-$FFFF of a generation state show one card store (plan 5.4):
  /// ROM view = the start ROM; RAM views = that bank plus HIGH. Observed code
  /// there comes from that store's entries (and HIGH's for RAM views).
  /// Call after materializeFromProjection() and before run().
  void materializeStoreView(uint8_t store);
  /// Put the view's $D000-$FFFF image back into memory. run() auto-loads the
  /// built-in ROM over it when it meets a ROM call, and later planning reads
  /// the view's bytes with peek() (site tables, store evidence).
  void restoreStoreViewImage() {
    if (!viewUpper_.empty())
      std::copy(viewUpper_.begin(), viewUpper_.end(), memory_ + 0xD000);
  }
  /// Store views are planning inputs, not output: no stdout diagnostics.
  void setQuietDiagnostics(bool quiet) { quietDiagnostics_ = quiet; }
  void setDisassemblyBodyCache(std::shared_ptr<DisassemblyBodyCache> cache) {
    disassemblyBodyCache_ = std::move(cache);
  }
  void setCompactAsmBlockStore(std::shared_ptr<CompactAsmBlockStore> store);
  std::shared_ptr<CompactAsmBlockStore> compactAsmBlockStore() const {
    return compactAsmBlockStore_;
  }
  static generation_state::RepresentativeMap findGenerationStateRepresentatives(
      const std::string &runDataPath, uint16_t binaryStart, const uint8_t *binary, size_t len,
      std::optional<bool> disk2ROM = std::nullopt, bool inputROM = false,
      std::shared_ptr<const RuntimeData> runData = nullptr,
      const std::vector<replacement_regions::Fold> *folds = nullptr);

  /// Record the inline-string routines declared with `--inline-str`.
  void setInlineStr(std::vector<uint16_t> addrs) {
    inlineStr_ = std::set<uint16_t>(addrs.begin(), addrs.end());
  }

  const std::set<uint16_t> &getInlineStr() const {
    return inlineStr_;
  }
  size_t generationStateCount() const {
    return runData_ ? runData_->generations.size() : 0;
  }

  auto asmBlocks() const {
    return makeIteratorRange(asmBlocks_.cbegin(), asmBlocks_.cend());
  }
  void compactGenerationBlocks(
      std::map<uint16_t, std::set<uint8_t>> *streamedOpcodeEvidence = nullptr);
  generation_state::GenerationObservation makeGenerationObservation(
      const generation_state::Projection &projection,
      const std::vector<int16_t> &values,
      const std::vector<int16_t> &cardValues,
      unsigned representativeIndex) const;
  void releasePostCompactionState();
  const std::vector<CompactAsmBlockStore::Handle> &compactBlocks() const {
    return compactBlocks_;
  }
  const GenerationWarnings &generationWarnings() const {
    return generationWarnings_;
  }
  GenerationMemoryStats generationMemoryStats() const;
  const CompactAsmBlock &compactBlock(CompactAsmBlockStore::Handle handle) const {
    return compactAsmBlockStore_->at(handle);
  }
  const CompactAsmBlock *findCompactBlock(uint16_t addr) const;
  const AsmBlock *cfindAsmBlockContaining(uint16_t addr) const {
    auto it = asmBlocks_.upper_bound(addr);
    // Check if the target overlaps the previous range.
    if (it != asmBlocks_.begin()) {
      --it;
      if (it->second.addrInside(addr))
        return &it->second;
    }
    return nullptr;
  }
  const AsmBlock *cfindAsmBlockAt(uint16_t addr) const {
    auto it = asmBlocks_.find(addr);
    return it != asmBlocks_.end() ? &it->second : nullptr;
  }

  std::optional<SelfModifiedKind> checkSelfModified(uint16_t addr) const {
    auto it = selfModified_.find(addr);
    if (it != selfModified_.end())
      return it->second;
    return std::nullopt;
  }

  bool operandChanged(uint16_t pc, bool requireObserved) const {
    if (requireObserved && !observedCode_.count(pc))
      return false;
    if (!runData_ || !runData_->firstInstructions)
      return false;
    auto it = runData_->firstInstructions->find(pc);
    return it != runData_->firstInstructions->end() && it->second.operandChanged;
  }

  /// Mapping of \p addr: std::nullopt if unmapped, otherwise whether it is writable.
  std::optional<bool> memoryWritability(uint16_t addr) const {
    using State = generation_state::PackedMemoryMapping::State;
    switch (memoryMapping_.get(addr)) {
    case State::Writable:
      return true;
    case State::ReadOnly:
      return false;
    case State::Unmapped:
      return std::nullopt;
    }
    return std::nullopt;
  }

  bool canDecodeCode(uint16_t addr) const {
    if (generationMode_ && addr >= 0xC100) {
      if (inputROMRange_ && addr >= inputROMRange_->from && addr <= inputROMRange_->to)
        return true;
      if (addr >= 0xC600 && addr <= 0xC6FF) {
        if (memoryWritability(addr) == false)
          return true;
      }
      return observedCode_.count(addr) != 0;
    }
    return true;
  }

  void run(bool noGenerations);
  void printAsmListing();
  void printSimpleC(FILE *f);
  void printSimpleCGeneration(FILE *f, const std::vector<Disas *> &states,
                              uint16_t initialAddress,
                              const std::vector<uint8_t> &initialBytes,
                              bool disk2ROM, bool inputROM,
                              const std::map<uint16_t, std::set<uint8_t>>
                                  &streamedOpcodeEvidence,
                              const RegionLayout *layout = nullptr,
                              const std::map<uint8_t, std::vector<Disas *>> *storeViews = nullptr);
  /// One range of the starting memory image that generation output emits.
  struct StartRange {
    uint16_t from;
    unsigned len;
    const uint8_t *recorded; ///< recorded bytes, or null to read the planning image
  };
  std::vector<StartRange> startImage() const;
  bool useRecordedStartRAM() const;
  void printMemoryDeclarations(FILE *f);
  void printMemoryInitialization(FILE *f);
  void printMemoryDefinitions(FILE *f);
  /// Report, per loaded memory range, how many bytes the disassembler
  /// classified as code and where the gaps are. See the definition for what the
  /// numbers do and do not mean.
  ///
  /// \p knownData are identified non-code regions (assets, tables, buffers).
  /// Accounting for them separately is what makes the report answer "what is
  /// left to identify" rather than merely "what is not code" -- for a game, most
  /// of the binary is legitimately not code.
  void printCoverage(FILE *f, const std::vector<KnownDataRange> &knownData);

  uint8_t peek(uint16_t addr) const {
    return memory_[addr];
  }
  uint8_t observedOpcodeByte(uint16_t addr) const {
    const auto observed = observedCode_.find(addr);
    return observed == observedCode_.end() ? peek(addr) : observed->second.d[0];
  }
  bool observedCodeMatches(uint16_t pc, const CPUInst &inst) const {
    const auto observed = observedCode_.find(pc);
    if (observed == observedCode_.end())
      return true;
    // A store view compares against the image it was built from: running the
    // state can write to its own memory, and that must not count as a change.
    for (unsigned offset = 0; offset < inst.size; ++offset) {
      const uint16_t address = static_cast<uint16_t>(pc + offset);
      const uint8_t actual = !viewUpper_.empty() && address >= 0xD000
                                 ? viewUpper_[address - 0xD000]
                                 : peek(address);
      if (observed->second.d[offset] != actual)
        return false;
    }
    return true;
  }
  uint16_t peek16(uint16_t addr) const {
    return peek(addr) + peek(addr + 1) * 256;
  }
  ThreeBytes peek3(uint16_t addr) const {
    return {{peek(addr), peek(addr + 1), peek(addr + 2)}};
  }
  CPUInst decodeCode(uint16_t addr) const;

  /// Return a view of the memory ranges.
  auto memRanges() {
    return makeIteratorRange(memRanges_.cbegin(), memRanges_.cend());
  }
  auto memRanges() const {
    return makeIteratorRange(memRanges_.cbegin(), memRanges_.cend());
  }

private:
  friend class SimpleCGenerationPlan;

  /// Merge `--code-at` edges into a private branch overlay before disassembly.
  void applyCodeAt();
  void seedGenerationFirstInstructions();
  /// Check that every `--code-at` edge actually landed: the target has to be the
  /// start of a block, and the origin has to be an instruction that can carry
  /// extra targets. Must run after the final identifyAsmBlocks().
  void validateCodeAt() const;

  void addMemRange(MemRange range);
  /// Return an iterator to the memory range containing the specified address.
  [[nodiscard]] std::vector<MemRange>::const_iterator findMemRange(uint16_t addr) const;
  [[nodiscard]] std::vector<bool> codeCoverage() const;

  AsmBlock *findAsmBlockAt(uint16_t addr) {
    auto it = asmBlocks_.find(addr);
    return it != asmBlocks_.end() ? &it->second : nullptr;
  }
  /// If an AsmBlock for the specified address doesn't exist, create a new one
  /// and add it to the work queue. If the address is in the middle of an existing
  /// block and it aligns with an existing instruction, the existing block is
  /// split in two at the address.
  ///
  /// \param addr  the address of the block
  /// \param curBlock if non-null, points to the current block we are working on.
  ///     It might happen that the current block splits it two (if it ends with
  ///     a branch pointing inside it), in which case this value will be updated.
  /// \return the block at that address, whether it was just created or already existed.
  AsmBlock *addWork(uint16_t addr, AsmBlock **curBlock);

  void identifyAsmBlocks();
  void cacheDisassemblyBodies();
  std::map<uint16_t, ThreeBytes> observedCode_{};
  GenerationWarnings generationWarnings_{};

  void printAsmCodeRange(const AsmBlock &block, std::optional<uint32_t> &lastAddr);
  void printAsmDataRange(Range r);

public:
  void printSimpleCPrologue(FILE *f, std::optional<bool> disk2ROM = std::nullopt);
  void printSimpleCEpilogue(FILE *f);
  void printSimpleCRange(FILE *f, const AsmBlock &block);
  /// \return true if the generated instruction "falls through" to whatever
  ///     follows.
  /// \param ioOwed cycles the rest of the enclosing block still owes after this
  ///     instruction. Memory accesses that can reach $C000-$CFFF are stamped
  ///     with the cycles through this instruction, not the block end.
  bool printSimpleCInst(
      FILE *f,
      uint16_t pc,
      CPUInst inst,
      const std::set<uint16_t> *dynamicOperands = nullptr,
      unsigned ioOwed = 0);
  /// Starts a Simple C block: the CYCLES() the block prints resets the
  /// generated s_io_owed to 0, so the next access needs no statement for 0.
  void beginSimpleCBlock() { scIoOwed_ = 0; }
  std::string simpleCRead(CPUInst inst) const;
  static const char *simpleCReadOp(CPUInst inst);
  static const char *simpleCWriteOp(CPUInst inst);
  std::string simpleCAddr(CPUInst inst) const;

private:
  /// Current PC in simple C mode.
  uint16_t scPC_ = 0;
  /// Whether the current operand supports self modification.
  bool scSelfModOperand_ = false;
  bool scDynamicOperand_ = false;
  /// The s_io_owed value the generated code holds at this point in the block.
  unsigned scIoOwed_ = 0;

private:
  /// Optional path to a JSON file with runtime data.
  std::string runDataPath_;
  bool storeUnits_ = false;
  std::optional<bool> disk2ROM_{};
  bool useFirstObserved_ = false;
  bool generationMode_ = false;
  std::optional<unsigned> generationIndex_{};
  std::optional<Range> inputROMRange_{};

  /// Optional runtime execution data.
  std::shared_ptr<const RuntimeData> runData_;

  struct BranchOverlay {
    std::vector<uint16_t> branchTargets;
    std::unordered_map<uint16_t, std::vector<uint16_t>> allBranches;
  };
  std::optional<BranchOverlay> branchOverlay_;

  /// Hand-asserted dynamic control-flow edges from `--code-at`.
  std::vector<CodeAtEdge> codeAt_{};

  /// Routines declared with `--inline-str`. See loadInlineStr().
  std::set<uint16_t> inlineStr_{};

  /// Where control resumes after a call to an inline-string routine whose
  /// argument starts at \p strAddr: the byte after the first $00.
  uint16_t inlineStrContinuation(uint16_t strAddr) const;

  /// Whether to name labels by their address or their order of definition.
  bool labelsByAddr_ = true;
  std::vector<MemRange> memRanges_{};
  generation_state::PackedMemoryMapping memoryMapping_{};

  struct LabelDesc {
    char name[8];
    std::set<uint16_t> comingFrom{};

    LabelDesc() {
      name[0] = 0;
    }

    [[nodiscard]] bool implicit() const {
      return comingFrom.empty();
    }
  };

  std::optional<uint16_t> start_{};
  /// AsmBlocks ordered in increasing starting address. Their ranges may overlap,
  /// if a second block refers to a misaligned offset within the first.
  std::map<uint16_t, AsmBlock> asmBlocks_{};
  std::vector<CompactAsmBlockStore::Handle> compactBlocks_{};
  std::shared_ptr<DisassemblyBodyCache> disassemblyBodyCache_{};
  std::shared_ptr<CompactAsmBlockStore> compactAsmBlockStore_{};
  std::deque<AsmBlock *> work_{};
  /// NOTE: we rely in the labels being sorted by address.
  std::map<uint16_t, LabelDesc> dataLabels_{};

  /// Instructions that modify code.
  std::unordered_set<uint16_t> selfModifers_{};
  /// Code addresses that are being modified.
  std::unordered_map<uint16_t, SelfModifiedKind> selfModified_{};

  uint8_t memory_[0x10000];
  /// $D000-$FFFF as the store view was built (empty outside store views).
  std::vector<uint8_t> viewUpper_;
  bool quietDiagnostics_ = false;
  std::vector<uint8_t> languageCardImage_;
};
