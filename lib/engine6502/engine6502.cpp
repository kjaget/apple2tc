/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// \file
/// An `a2engine.h` engine backed by the `Emu6502` interpreter.
///
/// The counterpart to the C that apple2tc generates: same contract, same host,
/// a completely different way of executing 6502. Which one a program gets is
/// decided at link time.
///
/// It carries a little more than the generated engine does, because the
/// generated engine has its program baked in at decompile time and this one
/// does not: loading a ROM and a `.b33`, mounting disks, and collecting the
/// run data that apple2tc later consumes. Those are the engine's own command
/// line options, reached through `engine_parse_arg`.
///
/// For the same reason it uses `a2host_api.h` as well as the narrow
/// `a2host.h`: mounting a disk and pushing keystrokes need the IO state
/// itself, not just `io_peek`/`io_poke`. Generated code never needs that, which
/// is why the narrow contract stays narrow.

#include "apple2tc/a2engine.h"
#include "apple2tc/a2host.h"
#include "apple2tc/a2host_api.h"
#include "apple2tc/engine6502.h"
#include "apple2tc/probe.h"

#include "apple2tc/DebugState6502.h"
#include "apple2tc/a2io.h"
#include "apple2tc/d6502.h"
#include "apple2tc/apple2iodefs.h"
#include "apple2tc/apple2plus_rom.h"
#include "apple2tc/emu6502.h"
#include "apple2tc/support.h"

#include <cstring>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

/// An Emu6502 whose IO goes to the host rather than to an `a2_iostate_t` of its
/// own. There is exactly one IO state in the process and the host owns it,
/// because the host is what renders it, replays keys into it and hashes it.
class HostedEmu : public Emu6502 {
public:
  HostedEmu() : Emu6502(0xC000, 0xFFFF) {}

  const uint8_t *getTextPage(unsigned pageIndex) const {
    return ram_ + (pageIndex ? A2_TXT2SCRN : A2_TXT1SCRN);
  }
  const uint8_t *getHiresPage(unsigned pageIndex) const {
    return ram_ + (pageIndex ? A2_HGR2SCRN : A2_HGR1SCRN);
  }

  void loadVisibleMemory(uint16_t addr, const uint8_t *data, size_t size) {
    while (size) {
      if (addr < 0xD000) {
        size_t chunk = (size_t)(0xD000u - addr);
        if (chunk > size)
          chunk = size;
        memcpy(ram_ + addr, data, chunk);
        addr = (uint16_t)(addr + chunk);
        data += chunk;
        size -= chunk;
      } else {
        io_write_upper_visible(addr, data, size);
        return;
      }
    }
  }

protected:
  uint8_t ioPeek(uint16_t addr) override {
    return io_peek(addr);
  }
  uint8_t ioInspect(uint16_t addr) override {
    return io_inspect(addr);
  }
  void ioPoke(uint16_t addr, uint8_t value) override {
    io_poke(addr, value);
  }
  void ioLoadROM(const uint8_t *rom, uint16_t size) override {
    io_load_rom(rom, size);
  }
  const a2_language_card *languageCard() const override {
    return &a2host_io()->language_card;
  }
  void refreshMainRAMView() override { 
    io_refresh_main_ram_view(ram_);
  }
};

HostedEmu s_emu;
DebugState6502 s_dbg;
a2_stop_reason_t s_stopReason = A2_STOP_CYCLES;

std::string s_romPath;
std::string s_runPath;
std::string s_outPath;
unsigned s_limit = 0;
bool s_collect = false;
/// Collect from the reset vector rather than from the loaded program, so the
/// trace covers the ROM boot the program is entered from.
bool s_fromRom = false;
/// Put the program in RAM before the machine starts, and then just boot.
///
/// This is what a decompiled build looks like: apple2tc bakes the binary into
/// init_emulated(), so from cycle zero the program is simply *there* and the
/// ROM boots around it. Reproducing that is what makes an interpreter run
/// comparable with a generated one -- otherwise the two differ from frame zero,
/// because 2224 bytes of the binary sit inside hi-res page 1, which the frame
/// hash covers.
///
/// Nothing is injected on the keyboard either. The recorded key file already
/// types "CALL 14160" at the BASIC prompt, which is how the program gets
/// entered in both.
bool s_preload = false;

/// Cycles owed to, or borrowed from, the caller of run_emulated().
///
/// Emu6502::runFor() re-baselines on entry, so it overshoots its budget by the
/// last instruction and forgets. Over a frame that is a couple of cycles, and
/// over a replay it is a steady drift -- enough to move where a cycle-stamped
/// keystroke lands. The generated engine carries the debt instead
/// (s_remaining_cycles += run_cycles), so this does the same at the adapter,
/// leaving Emu6502 itself alone for a2emu and textemu.
int s_cycleDebt = 0;

std::vector<uint8_t> readFileOrDie(const std::string &path) {
  FILE *f = fopen(path.c_str(), "rb");
  if (!f) {
    perror(path.c_str());
    exit(2);
  }
  auto data = readAll<std::vector<uint8_t>>(f);
  fclose(f);
  return data;
}

/// Load a DOS 3.3 binary: two bytes of load address, two of length, then the
/// image. Returns the load address.
std::optional<uint16_t> loadB33(const std::vector<uint8_t> &data) {
  if (data.size() > 4) {
    uint16_t start = data[0] + data[1] * 256;
    if (data.size() - 4 <= 0x10000u - start) {
      s_emu.loadVisibleMemory(start, data.data() + 4, data.size() - 4);
      fprintf(stderr, "Loaded %zu bytes at $%04X (%u)\n", data.size() - 4, start, start);
      return start;
    }
  }
  fprintf(stderr, "%s: invalid b33 format\n", s_runPath.c_str());
  return std::nullopt;
}

void startCollecting() {
  s_emu.addDebugFlags(Emu6502::DebugASM);
  s_dbg.setModeCollect(&s_emu, s_limit);
  const auto *io = a2host_io();
  s_dbg.setLanguageCardStart(io->language_card, io->prev_io_addr, s_emu.getMainRAM());
  s_dbg.setDisk2Mounted(io->disk2.drive[0].mounted || io->disk2.drive[1].mounted);
}

/// Write out what was collected. Called when the engine stops itself, which is
/// how the collection limit reports completion.
void finishCollecting() {
  if (s_dbg.getMode() != DebugState6502::Mode::Collect)
    return;

  fflush(stdout);
  std::ofstream of;
  std::ostream *os = &std::cout;
  if (!s_outPath.empty()) {
    of.open(s_outPath, std::ios_base::out);
    if (!of) {
      perror(s_outPath.c_str());
      exit(2);
    }
    os = &of;
  }
  s_dbg.finishCollection(&s_emu, *os);
  s_dbg.clearCollectedData();
  os->flush();
  fprintf(stderr, "Collection written to %s\n", s_outPath.empty() ? "stdout" : s_outPath.c_str());

  // DebugASM has three independent reasons to be set -- --trace, --collect
  // (this function's own caller), and probes -- and clearing it here used to
  // assume collection was the only one. It is not: a probe script installed
  // for the whole run still needs the per-instruction callback after
  // collection finishes. Verified directly (not just by absence of a
  // symptom): instrumented this line to print the flag right after clearing
  // it, with a probe installed -- the unconditional clear left DebugASM 0;
  // this guarded version leaves it 1. Whoever turned a flag on owns turning
  // it off; this only owns the bit it set.
  //
  // Both `a2run --headless` and the windowed front end currently stop the
  // whole process the moment collection's block limit is reached (`--collect
  // --limit=N`: engine_stopped_ / A2_STOP_REQUESTED, honored in
  // a2host_run_headless and in a2host_gui.c's frame_cb), so neither shows a
  // truncated-versus-untruncated probe report today -- there is nothing left
  // to dispatch to either way once that happens. That stop-the-process
  // behavior is deliberate (see a2engine.h's a2_stop_reason_t) and out of
  // scope here. The bug this guards against is real regardless: any host
  // that keeps driving frames past a collection limit -- which is exactly
  // what a fixed-size --limit is for, unlike --frames -- must not have its
  // probes go silently dead because collection happened to finish first.
  if (!probe_installed() && !io_access_map())
    s_emu.setDebugFlags(s_emu.getDebugFlags() & ~Emu6502::DebugASM);
  s_dbg.setModeNone();
}

/// Bits of the access map (io_access_map() in a2host.h).
enum : uint8_t {
  AccX = 1, ///< An opcode was fetched here.
  AccR = 2, ///< Read as data.
  AccW = 4, ///< Written.
  AccB = 8, ///< Base address of an indexed access (abs,X or abs,Y).
};

/// Index into the access map of the byte that CPU address `addr` reaches: under
/// the read mapping, or under the write mapping when `write`. -1 where nothing
/// is recorded: I/O at $C000-$CFFF, ROM, and a write the card drops.
long accessIndex(uint16_t addr, bool write) {
  if (addr < 0xC000)
    return addr;
  if (addr < 0xD000)
    return -1;
  const a2_lc_mapping_t m = a2_language_card_mapping(&a2host_io()->language_card);
  unsigned offset = 0;
  // The same layout as the .lc file: bank 1, bank 2, then high RAM.
  switch (write ? a2_lc_write_store(m, addr, &offset) : a2_lc_read_store(m, addr, &offset)) {
  case A2_LC_STORE_BANK1:
    return 0xC000 + offset;
  case A2_LC_STORE_BANK2:
    return 0xC000 + 0x1000 + offset;
  case A2_LC_STORE_HIGH:
    return 0xC000 + 0x2000 + offset;
  default:
    return -1;
  }
}

void markAccess(uint8_t *map, uint16_t addr, bool write, uint8_t bits) {
  const long i = accessIndex(addr, write);
  if (i >= 0)
    map[i] |= bits;
}

/// Record what the instruction at pc is about to touch. Runs before the
/// instruction executes, so the registers are the ones it will use. Operands
/// come through inspect(), which has no side effects, so the program is not
/// changed by being observed. The pointer forms follow the emulator, which
/// reads both pointer bytes without a page wrap for JMP (abs).
void recordAccess(uint8_t *map, Emu6502 &e, uint16_t pc) {
  const ThreeBytes b{{e.inspect(pc), e.inspect((uint16_t)(pc + 1)),
                      e.inspect((uint16_t)(pc + 2))}};
  const CPUInst inst = decodeInst(pc, b);
  if (inst.isInvalid())
    return;
  markAccess(map, pc, false, AccX);

  const CPUInstKind kind = inst.kind;
  const CPUAddrMode am = inst.addrMode;
  const uint16_t operand = inst.operand;

  if (kind == CPUInstKind::JMP) {
    if (am == CPUAddrMode::Ind) {
      markAccess(map, operand, false, AccR);
      markAccess(map, (uint16_t)(operand + 1), false, AccR);
    }
    return;
  }

  bool rd = false;
  bool wr = false;
  switch (kind) {
  case CPUInstKind::ADC:
  case CPUInstKind::AND:
  case CPUInstKind::BIT:
  case CPUInstKind::CMP:
  case CPUInstKind::CPX:
  case CPUInstKind::CPY:
  case CPUInstKind::EOR:
  case CPUInstKind::LDA:
  case CPUInstKind::LDX:
  case CPUInstKind::LDY:
  case CPUInstKind::ORA:
  case CPUInstKind::SBC:
    rd = true;
    break;
  case CPUInstKind::STA:
  case CPUInstKind::STX:
  case CPUInstKind::STY:
    wr = true;
    break;
  case CPUInstKind::ASL:
  case CPUInstKind::LSR:
  case CPUInstKind::ROL:
  case CPUInstKind::ROR:
    if (am == CPUAddrMode::A)
      return;
    rd = wr = true;
    break;
  case CPUInstKind::DEC:
  case CPUInstKind::INC:
    rd = wr = true;
    break;
  default:
    return; // Branches, JSR, RTS, RTI, BRK, the stack pushes and pulls, NOP.
  }

  const Emu6502::Regs r = e.getRegs();
  uint16_t ea = 0;
  switch (am) {
  case CPUAddrMode::Abs:
    ea = operand;
    break;
  case CPUAddrMode::Abs_X:
    markAccess(map, operand, false, AccB);
    ea = (uint16_t)(operand + r.x);
    break;
  case CPUAddrMode::Abs_Y:
    markAccess(map, operand, false, AccB);
    ea = (uint16_t)(operand + r.y);
    break;
  case CPUAddrMode::Zpg:
    ea = (uint8_t)operand;
    break;
  case CPUAddrMode::Zpg_X:
    ea = (uint8_t)(operand + r.x);
    break;
  case CPUAddrMode::Zpg_Y:
    ea = (uint8_t)(operand + r.y);
    break;
  case CPUAddrMode::X_Ind: {
    // The pointer sits in zero page, and both of its bytes wrap there.
    const uint8_t p = (uint8_t)(operand + r.x);
    const uint8_t p1 = (uint8_t)(p + 1);
    markAccess(map, p, false, AccR);
    markAccess(map, p1, false, AccR);
    ea = (uint16_t)(e.inspect(p) + (e.inspect(p1) << 8));
    break;
  }
  case CPUAddrMode::Ind_Y: {
    const uint8_t z = (uint8_t)operand;
    const uint8_t z1 = (uint8_t)(z + 1);
    markAccess(map, z, false, AccR);
    markAccess(map, z1, false, AccR);
    ea = (uint16_t)(e.inspect(z) + (e.inspect(z1) << 8) + r.y);
    break;
  }
  default:
    return;
  }
  if (rd)
    markAccess(map, ea, false, AccR);
  if (wr)
    markAccess(map, ea, true, AccW);
}

/// Record the instruction at a new entry point. The per-instruction callback
/// does not run for it: a breakpoint callback that sets the PC runs inside the
/// callback for the old PC, and the loop executes the new one straight after.
void recordEntry(uint16_t pc) {
  if (uint8_t *map = io_access_map())
    recordAccess(map, s_emu, pc);
}

/// The program is loaded once the ROM has finished booting, at the warm-restart
/// entry. Loading it any earlier would have BASIC's initialisation overwrite
/// it.
void onWarmRestart() {
  auto addr = loadB33(readFileOrDie(s_runPath));
  if (!addr)
    exit(2);

  if (s_fromRom) {
    // Enter it the way a person would, so the trace includes the boot.
    char buf[32];
    snprintf(buf, sizeof(buf), "CALL %u\r", *addr);
    a2_io_push_str(a2host_io(), buf);
  } else {
    auto r = s_emu.getRegs();
    r.pc = *addr;
    r.status = Emu6502::STATUS_IGNORED;
    s_emu.setRegs(r);
    recordEntry(*addr);
    fprintf(stderr, "Executing at $%04X\n", *addr);
  }

  if (s_collect && !s_fromRom)
    startCollecting();
}

/// Called at every instruction once Emu6502::DebugASM is on. Fans out to the
/// host's tracer, the probes, the access map and the collector, any of which
/// may be inactive.
Emu6502::StopReason debugCB(void *ctx, Emu6502 *emu, uint16_t pc) {
  if (g_debug & DebugASM)
    debug_asm(pc);
  if (g_probe_sites)
    probe_dispatch(pc);
  if (uint8_t *map = io_access_map())
    recordAccess(map, *emu, pc);
  return DebugState6502::debugStateCB(ctx, emu, pc);
}

} // namespace

/* --- a2engine.h ----------------------------------------------------------- */

uint8_t g_debug = 0;

void reset_regs(void) {
  s_emu.reset();
}

void set_regs(regs_t r) {
  s_emu.setRegs(Emu6502::Regs{
      .pc = r.pc, .a = r.a, .x = r.x, .y = r.y, .status = r.status, .sp = r.sp});
}

regs_t get_regs(void) {
  auto r = s_emu.getRegs();
  return regs_t{.pc = r.pc, .a = r.a, .x = r.x, .y = r.y, .status = r.status, .sp = r.sp};
}

unsigned get_cycles(void) {
  return s_emu.getCycles();
}

const uint8_t *get_ram(void) {
  return s_emu.getMainRAM();
}

const uint8_t *get_text_page(unsigned page_index) {
  return s_emu.getTextPage(page_index);
}

const uint8_t *get_hires_page(unsigned page_index) {
  return s_emu.getHiresPage(page_index);
}

void ram_poke(uint16_t addr, uint8_t value) {
  s_emu.ram_poke(addr, value);
}

uint8_t ram_peek(uint16_t addr) {
  return s_emu.ram_peek(addr);
}

uint16_t ram_peek16(uint16_t addr) {
  return (uint16_t)(s_emu.ram_peek(addr) + s_emu.ram_peek((uint16_t)(addr + 1)) * 256);
}

void init_emulated(void) {
  if (s_romPath.empty()) {
    s_emu.loadROM(apple2plus_rom, apple2plus_rom_len);
  } else {
    auto rom = readFileOrDie(s_romPath);
    s_emu.loadROM(rom.data(), rom.size());
  }

  s_emu.setDebugStateCB(&s_dbg, debugCB);
  // Collecting wants a complete picture; tracing does not want the keyboard and
  // delay loops.
  if (!s_collect)
    s_dbg.addDefaultNonDebug();
  s_dbg.setResolveApple2Symbols(false);

  // Probes need the per-instruction callback even when tracing is off.
  if ((g_debug & DebugASM) || probe_installed() || io_access_map())
    s_emu.addDebugFlags(Emu6502::DebugASM);

  if (s_collect && s_fromRom)
    startCollecting();

  if (!s_runPath.empty() && s_preload) {
    // Straight into RAM, before anything runs. The ROM boot then proceeds
    // around it exactly as it does in a decompiled build.
    if (!loadB33(readFileOrDie(s_runPath)))
      exit(2);
    if (s_collect)
      startCollecting();
  } else if (!s_runPath.empty()) {
    s_emu.addDebugFlags(Emu6502::DebugASM);
    s_dbg.setBreakpoint(0xD43C); // Warm restart, i.e. the BASIC prompt.
    s_dbg.setBreakpointCB([](uint16_t addr) {
      s_dbg.clearBreakpoint(addr);
      s_dbg.setBreakpointCB({});
      onWarmRestart();
      return Emu6502::StopReason::None;
    });
  }
}

void run_emulated(unsigned run_cycles) {
  s_cycleDebt += (int)run_cycles;
  if (s_cycleDebt <= 0) {
    s_stopReason = A2_STOP_CYCLES;
    return;
  }
  unsigned before = s_emu.getCycles();
  auto reason = s_emu.runFor((unsigned)s_cycleDebt);
  s_cycleDebt -= (int)(s_emu.getCycles() - before);
  if (reason == Emu6502::StopReason::StopRequesed) {
    s_stopReason = A2_STOP_REQUESTED;
    finishCollecting();
  } else {
    s_stopReason = A2_STOP_CYCLES;
  }
}

void shutdown_emulated(void) {
  // A run that ends on the frame limit rather than the collection limit still
  // has data worth keeping.
  finishCollecting();
  // Undo the ROM load so a following init_emulated() (a2host_reboot(), the
  // only caller that survives past this point) may load one again --
  // loadROM() otherwise asserts against a double load, a guard meant to catch
  // a programming error in a process that boots once. It also zeroes the
  // cycle counter, which is the other half of a2host_reboot()'s promise that
  // frame and cycle counters restart at zero.
  s_emu.unloadROM();
  // The other half of that same promise: s_cycleDebt is this adapter's own
  // leftover state, not Emu6502's, and unloadROM() has no reason to know
  // about it. A fresh process starts at 0; left non-zero across a reboot, the
  // very first run_emulated() of the new session runs a few cycles more or
  // fewer than a fresh process would -- easily enough to diverge which
  // instruction is mid-flight at a frame boundary, and so which byte lands on
  // screen. Found by a2host_reboot() failing to reproduce a fresh boot
  // byte-for-byte even after it started clearing RAM (dz issue 01a07cd8).
  s_cycleDebt = 0;
}

a2_stop_reason_t engine_stop_reason(void) {
  return s_stopReason;
}

/// The `CPU ` section of a state file: pc (u16), a, x, y, status, sp (u8 each),
/// the low 32 bits of the cycle counter (u32), and the adapter's cycle debt
/// (i32), all little-endian. 15 bytes.
const char *engine_save_state(uint8_t **data, size_t *len) {
  const auto r = s_emu.getRegs();
  const uint32_t cycles = s_emu.getCycles();
  const uint32_t debt = (uint32_t)s_cycleDebt;
  uint8_t *p = (uint8_t *)malloc(15);
  if (!p)
    return "out of memory";
  p[0] = (uint8_t)r.pc;
  p[1] = (uint8_t)(r.pc >> 8);
  p[2] = r.a;
  p[3] = r.x;
  p[4] = r.y;
  p[5] = r.status;
  p[6] = r.sp;
  for (unsigned i = 0; i < 4; ++i) {
    p[7 + i] = (uint8_t)(cycles >> (8 * i));
    p[11 + i] = (uint8_t)(debt >> (8 * i));
  }
  *data = p;
  *len = 15;
  return nullptr;
}

const char *engine_load_state(const uint8_t *data, size_t len) {
  if (s_collect)
    return "cannot be combined with --collect";
  if (len != 15)
    return "the CPU section has the wrong size";
  Emu6502::Regs r;
  r.pc = (uint16_t)(data[0] | (data[1] << 8));
  r.a = data[2];
  r.x = data[3];
  r.y = data[4];
  r.status = data[5];
  r.sp = data[6];
  uint32_t cycles = 0, debt = 0;
  for (unsigned i = 0; i < 4; ++i) {
    cycles |= (uint32_t)data[7 + i] << (8 * i);
    debt |= (uint32_t)data[11 + i] << (8 * i);
  }
  s_emu.setRegs(r);
  s_emu.setCycles(cycles);
  s_cycleDebt = (int)debt;
  return nullptr;
}

bool engine_parse_arg(const char *arg) {
  auto prefix = [arg](const char *p, std::string *out) {
    size_t n = strlen(p);
    if (strncmp(arg, p, n) != 0)
      return false;
    *out = arg + n;
    return true;
  };

  if (prefix("--rom=", &s_romPath))
    return true;
  if (prefix("--out=", &s_outPath))
    return true;
  if (strcmp(arg, "--collect") == 0) {
    s_collect = true;
    return true;
  }
  if (strcmp(arg, "--from-rom") == 0) {
    s_fromRom = true;
    return true;
  }
  if (strcmp(arg, "--preload") == 0) {
    s_preload = true;
    return true;
  }
  if (strncmp(arg, "--limit=", 8) == 0) {
    s_limit = (unsigned)strtoul(arg + 8, nullptr, 10);
    return true;
  }
  // A bare argument is the program to run.
  if (arg[0] != '-' && s_runPath.empty()) {
    s_runPath = arg;
    return true;
  }
  return false;
}

void engine_print_help(void) {
  printf("\n 6502 interpreter engine:\n");
  printf(" <file>           DOS3.3 binary to load and run\n");
  printf(" --rom=path       Use this ROM instead of the built-in Apple II+\n");
  printf(" --from-rom       Enter the program via CALL from BASIC, so a\n");
  printf("                  collection covers the ROM boot as well\n");
  printf(" --preload        Put the program in RAM before the machine starts\n");
  printf("                  and just boot, the way a decompiled build does.\n");
  printf("                  Nothing is typed for you; the key file does that\n");
  printf(" --collect        Collect run data for apple2tc\n");
  printf(" --limit=n        Stop collecting after n basic blocks\n");
  printf(" --out=path       Write collected data here instead of stdout\n");
}

/* --- engine6502.h --------------------------------------------------------- */

void engine6502_run_b33(const uint8_t *data, size_t len) {
  std::vector<uint8_t> v(data, data + len);
  if (auto addr = loadB33(v)) {
    auto r = s_emu.getRegs();
    r.pc = *addr;
    r.status = Emu6502::STATUS_IGNORED;
    s_emu.setRegs(r);
    recordEntry(*addr);
    fprintf(stderr, "Executing at $%04X\n", *addr);
  }
}
