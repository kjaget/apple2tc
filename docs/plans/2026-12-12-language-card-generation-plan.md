# Language-card generation: Phase 4 implementation plan

> **Closed (2026-12-13).** Kept as a historical record of the design, evidence
> and decisions; it is not an active plan. Open work from it is tracked in the
> [generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).

Status (2026-12-13): Stage L8 is done (IR-C store units, in Stage I5 and I8 of the
[IR and IR-C generation plan](2026-12-13-ir-generation-plan.md)) and L9 is done
(Stage I11, revised: the legacy mapping is removed and an old-format recording that
carries card state is refused).
Stages L0-L7, the Gate 4 change and review tasks T1-T8
and T10 are implemented (Section 11). T9 is closed: option 2 is not adopted
(11.23). L10 stays gated on evidence (G4). Remaining work is tracked in the
[generation remaining-work plan](2026-12-13-generation-remaining-work-plan.md).
This plan implements Phase 4 ("language-card generation") of the
[generation follow-up plan](2026-12-11-generation-follow-up-plan.md#phase-4-language-card-generation).
It builds on the unit machinery of the
[replacement-regions plan](2026-12-12-replacement-regions-plan.md) (Phase 2) and
resolves the ROM questions that plan left open (Section 5.10). Section 7 lists
the stages and the work in them that is gated by the replacement-regions plan.
Section 9 lists the decisions that need user approval. Write it so that it can
be followed stage by stage by an implementer who has not seen the planning
session.

## 1. Goal

Generation-aware Simple C rejects any recording in which a program writes to
`$D000-$FFFF` and then executes the written bytes:

```text
*** FATAL: generation 1 does not support writes to $C100-$FFFF (segment at $E000)
```

On an Apple II with a language card (a II+ with the 16K card, or any IIe),
`$D000-$FFFF` is not ROM. It is a window onto one of several physical memories,
chosen by soft switches at `$C080-$C08F`. Programs load code into that RAM and
run it: DOS 3.3 on every 64K boot, EOS for much of its runtime code.

The goal is that generation output:

1. runs programs that write to, and execute from, language-card RAM, with the
   same memory, register and cycle behaviour as the interpreter;
2. selects the right code at an upper-memory PC from the **current mapping**
   (ROM, RAM bank 1 or RAM bank 2 at `$D000-$DFFF`, ROM or RAM at
   `$E000-$FFFF`), and inside one physical memory from its bytes, using the
   machinery that already exists for main RAM;
3. reuses the a2io language-card implementation for every mapping decision,
   at collection time, at generation time and in the generated program, rather
   than reimplementing it in `apple2tc`;
4. fails closed whenever the program executes upper-memory code under a mapping,
   or with bytes, that the recording does not cover;
5. leaves output byte-identical for programs that never read code from
   language-card RAM, unless a decision in Section 9 says otherwise.

## 2. Background

### 2.1 The hardware

Source: *Apple IIe Technical Reference Manual*, Chapter 4, "Bank-Switched
Memory", pp. 79-83 (PDF pages 9-13 of
<http://www.applelogic.org/files/AIIETECHREF2.pdf>). The scan is image-only;
the facts below were read from the page images.

Second source, for the II+ card that a2io models (LD1): *Apple Language Card
Installation and Operation Manual* (030-0217-B), Appendix D, "Language Card
Control Codes", pp. 26-27, and Appendix E, "Functional Block Diagram", p. 28
(PDF pages 31-33 of
<https://mirrors.apple2.org.za/Apple%20II%20Documentation%20Project/Interface%20Cards/Language%20Cards/Apple%20Language%20Card/Manuals/Apple%20Language%20Card%20Installation%20and%20Operation%20Manual.pdf>,
also image-only). Where it adds to or settles a point, the bullet says "(LC
manual)".

Third source: *Circuit Schematic, Language Card*, 050-0019-01 rev 01 (1979),
<https://mirrors.apple2.org.za/ftp.apple.asimov.net/documentation/hardware/storage/memory/Apple%20Language%20Card%20-%20Schematics%20050-0019-01.pdf>,
page 2 (one 1-bit scan, 7997x12270). Read by cropping and zooming the
image; nets were traced by eye, so they are marked "(schematic)" only where
the trace was unambiguous. Findings:

* The switch state is held in a **74LS175 quad D flip-flop (D4)**. All four
  flip-flops share one clock (pin 9) and one clear (pin 1). The clock net
  traces directly to bus pin 41, **DEVICE SELECT** (low only for
  `$C080-$C08F`, slot 0). The clear net is `POC`, the card's power-on clear.
  So the card's state changes **only** on a `$C08x` access, and only power-on
  resets it. Opcode fetches, `$D000-$FFFF` accesses and other I/O cannot
  affect the sequence. This settles the point the manuals only implied.
* Bus pin 18, **R/W**, goes through 74LS08 AND gates (D5) into the
  flip-flops' D inputs, together with address-derived signals. The card
  therefore distinguishes reads from writes when it updates its state; a
  write is not treated as a read.
* No gate compares an access's address with the previous one. The only state
  between accesses is the flip-flops. This is consistent with the
  "pre-write" model (an odd read arms the card; a second odd read while
  armed write-enables), in which `$C081` followed by `$C083` write-enables.
  The exact gate equations were not traced, so the plan does not depend on
  them (see the permissive rule below and LD2).

* `$D000-$FFFF` maps 12K of ROM or 16K of RAM. The RAM is a 4K block at
  `$D000-$DFFF` in two banks, plus 8K at `$E000-$FFFF` shared by both banks
  (Figure 4-3).
* Table 4-6, "Bank Select Switches" (R = read once, RR = read twice in
  succession):

  | Address | Action | Function |
  | --- | --- | --- |
  | `$C080` | R | Read RAM; no write; use `$D000` bank 2 |
  | `$C081` | RR | Read ROM; write RAM; use `$D000` bank 2 |
  | `$C082` | R | Read ROM; no write; use `$D000` bank 2 |
  | `$C083` | RR | Read and write RAM; use `$D000` bank 2 |
  | `$C088` | R | Read RAM; no write; use `$D000` bank 1 |
  | `$C089` | RR | Read ROM; write RAM; use `$D000` bank 1 |
  | `$C08A` | R | Read ROM; no write; use `$D000` bank 1 |
  | `$C08B` | RR | Read and write RAM; use `$D000` bank 1 |
  | `$C011` | R7 | (IIe) read whether `$D000` bank 2 (1) or bank 1 (0) |
  | `$C012` | R7 | (IIe) reading RAM (1) or ROM (0) |

  `$C084-$C087` and `$C08C-$C08F` echo the rows above (the function depends on
  address bits 0, 1 and 3). The prose on p. 81 says "if bit 3 is 0, the first
  bank of RAM is used". That contradicts the table. a2io follows the table,
  which is also what software expects. **Settled (LC manual):** the original
  manual has the same table (columns "Second 4K Bank" `$C080-$C083`, "First
  4K Bank" `$C088-$C08B`) and the same contradictory sentence on p. 26. Its
  own program example on p. 27 agrees with the table (`LDA $C083` twice is
  commented "SELECT 2ND 4K BANK & READ/WRITE", `LDA $C08B` "SELECT 1ST 4K
  BANK"). The sentence is an error carried from one manual to the next. The
  block diagram's sequence and control logic takes only `AD0`, `AD1` and
  `AD3` from the low address bits, which confirms that bit 2 is ignored.
* "Even when RAM is not enabled for reading, it can still be written to if it
  is write-enabled" (p. 81). The read and write sources are independent.
* "You can't read one RAM bank and write to the other; if you select either RAM
  bank for reading, you get that one for writing as well" (p. 82).
* Power-on and reset on a **IIe** set "reading the ROM and writing the RAM,
  using the second bank of RAM". The manual adds: "this is different from the
  reset on the Apple II Plus, which didn't affect the bank-switched memory (the
  language card)" (p. 81).
* **II+ power-on and reset (LC manual).** "Power-on RESET initializes ROM to
  read mode and RAM to write mode, and selects the second 4K bank" (p. 27).
  The block diagram shows a power-on clear (POC) circuit on the card and no
  RESET input. So on the II+ the card state is set once at power-on, to the
  same state as `$C081` read twice (read ROM, **write-enabled**, bank 2), and
  pressing RESET leaves it alone. a2io gets the reset half right but powers up
  write-protected (deviation 6 in Section 2.2).
* **ROM placement (LC manual).** With RAM deselected, the top 2K
  (`$F800-$FFFF`) is read from a 2K ROM **on the card**; `$D000-$F7FF` comes
  from the motherboard ROMs (p. 27). Typically the card ROM is the Autostart
  monitor. a2io has one 12K ROM image, which matches as long as the loaded
  image is the one the card would provide. Nothing in this plan depends on the
  split.
* The write-enable sequence is "two consecutive reads" (example on p. 83:
  `LDA $C083` / `LDA $C083`). The LC manual says "two or more successive reads
  to this address write-enables RAM" for `$C081`, `$C083`, `$C089` and
  `$C08B`, and its p. 27 example also reads the same address twice. That
  and the schematic settle three points and leave two open:
  * *Settled:* "successive" means successive *switch* accesses, not adjacent
    bus cycles. In the documented example the CPU fetches three opcode and
    operand bytes between the two `LDA $C083` data reads.
  * *Settled (schematic):* fetches from `$D000-$FFFF`, and every other
    access outside `$C08x`, do not break the sequence. The manuals only
    implied this, because their example runs from main RAM. The schematic
    clocks the switch flip-flops with DEVICE SELECT alone. DOS 3.3 and EOS
    switch from main RAM, so a2io deviation 1 only matters for code that
    switches while running from the card.
  * *Settled:* "or more" means a third and later read keeps RAM
    write-enabled.
  * *Open, resolved by the permissive rule:* whether two *different* odd
    addresses (`$C081` then `$C083`) enable writes. "This address" covers
    only the same address. The schematic has no address comparison, which
    points to "yes". **Decision: yes.**
  * *Open, resolved by the permissive rule:* whether a write cycle to an odd
    switch counts as one of the reads. Neither manual mentions writes. The
    schematic gates R/W into the state, so on hardware a write probably does
    not count. But a2io does not model the 6502's dummy read cycles (for
    example, `STA $C080,X` reads `$C08x` before writing it). Software known to
    work cannot depend on writes *failing* to enable RAM unless it later
    writes to card RAM expecting the write to be dropped, which no known
    program does. **Decision: an odd write counts the same as an odd read.**
    This is also what a2io does today (deviation 3).

  The open points are only undocumented sequences. The schematic answers the
  first one (no address comparison) and the second only partly (R/W reaches
  the D inputs). They are resolved by the permissive rule below, not by
  further research.

* The IIe's `ALTZP` (`$C008/$C009`) also switches the bank-switched area to
  auxiliary memory. a2io models a II+ with a language card, not a IIe, so
  `ALTZP`, `$C011` and `$C012` are out of scope (decision LD1).
* **Practice (8bitworkshop).** The 8bitworkshop Apple ][+ platform notes,
  <https://8bitworkshop.com/docs/platforms/apple2/>, "Language Card Bank
  Switching ($C080-$C08F)", are a fourth data point, written from software
  experience rather than from Apple's documentation. Its table matches Table
  4-6 and a2io, including the echoes and the shared `$E000-$FFFF` RAM. It says
  the switches "are accessed by reading (not writing)" and that "writing is
  enabled only after the switch has been read twice in a row". It gives no
  code and says nothing about reset or power-on. Its "Typical usage" list
  describes how DOS 3.3 and ProDOS move themselves into card RAM:
  1. read `$C081` (or `$C089`) twice: read ROM, write RAM;
  2. copy code or data into `$D000-$FFFF`;
  3. read `$C080` (or `$C088`) once: read RAM, write-protected, then run it.

  This agrees with the Section 5.2 model and with a2io today. Software that
  follows it only reads the switches, so the permissive choices in LD2 do not
  change what it sees. It is also exactly the pattern behind the pinball
  artifact (Section 3.2): code in ROM and code in RAM at the same CPU
  address, the second written while the first is visible. Fixture
  `lc-rom-write-ram` (Stage L6) follows these three steps.

**Permissive rule for hardware ambiguity.** apple2tc emulates existing
software that is already known to work on real hardware. It is not a
hardware regression tool and not a target for new code. So where the sources
leave a behaviour open, or an accurate model would need detail a2io does not
model (cycle-level bus accesses such as the 6502's dummy reads), choose the
reading that lets the most software work: enable rather than protect, accept
rather than reject. Behaviour that the sources settle is modelled as
documented, including write protection after an even access. This rule is
about emulated hardware behaviour. It does not relax the fail-closed rules for
*recording coverage* (Section 5.8), which guard against generating wrong code
rather than modelling a device.

### 2.2 What a2io models today

[language_card.c](../../lib/a2io/language_card.c) and `a2_language_card_t` in
[a2io.h](../../include/apple2tc/a2io.h):

* separate stores: `bank1_ram[0x1000]`, `bank2_ram[0x1000]`,
  `high_ram[0x2000]`, `rom[0x3000]`, plus `banked_memory_read_rom`,
  `banked_memory_ram_select` and `banked_memory_write_protect`;
* `a2_language_card_peek/poke` route a CPU access to a store;
  `a2_language_card_decode_peek(lc, addr, prev_addr)` handles a switch access;
  `a2_language_card_sync_ram` copies the visible view into a flat 64K buffer
  (for `get_ram()` and the collector); `a2_language_card_write_visible` loads a
  `.b33` into upper memory;
* `a2_io_peek` and `a2_io_poke` send every `$D000-$FFFF` access and every
  `$C08x` access through the functions above;
* the a2host owns the one `a2_iostate_t` used by the interpreter (`a2run`,
  `a2emu`, `a2mcp`) **and** by generated programs. Generated code already
  reads and writes upper memory through it (`peek`/`poke`/`ram_peek` in
  [system-inc.h](../../include/apple2tc/system-inc.h) call `io_peek`,
  `io_poke` and `io_peek_upper`). Data accesses to the language card are
  therefore already shared and correct in generated code. Only **code
  selection** is missing.

Deviations from the hardware found while reading the code (fixed in Stage L1,
except item 3, which the permissive rule keeps):

1. **Write enable depends on the previous I/O access, not on the previous
   switch access.** `io_peek_impl()` stores every I/O-range address in
   `prev_io_addr`, *including* reads of `$D000-$FFFF`, before it handles the
   language card. The interpreter's I/O range is `$C000-$FFFF`
   (`HostedEmu() : Emu6502(0xC000, 0xFFFF)`), and opcode and operand fetches go
   through `peek()`. So `LDA $C083` / `LDA $C083` **executed from ROM or
   language-card RAM never write-enables**, because the fetches of the second
   instruction overwrite `prev_io_addr`. The same sequence in main RAM works.
   Generated code does not fetch instructions, so the interpreter and the
   generated program disagree for such code.
2. Write enable requires the **same** odd address twice (`addr == prev_addr`).
   That is exactly what the LC manual documents ("successive reads to this
   address"), but `$C081` followed by `$C083` should also enable writes
   (schematic, permissive rule; LD2). Fixed in L1.
3. `a2_io_poke` passes `$C08x` writes to `a2_io_peek`, so `STA $C081` twice
   write-enables. Hardware probably does not, but under the permissive rule
   this is the chosen behaviour (LD2). **Not a defect; kept.**
4. `a2_language_card_poke` prints a line to stderr for every write while
   write-protected. Programs do this legitimately (for example to probe for a
   card). It must be silent unless a debug flag is set.
5. `a2_language_card_peek` has no return value on its invalid-bank path, and
   the truth-table comment in `language_card.c` has a wrong row (`1x11` reads
   RAM, not ROM). Cosmetic.
6. **Power-on state is write-protected.** `a2_language_card_init()` sets
   `banked_memory_write_protect = true`. The LC manual's power-on state is
   ROM read, RAM **write-enabled**, bank 2. `a2_io_init()` is the only caller
   and there is no reset path, which matches the II+ (reset leaves the card
   alone). The visible difference: a write to `$D000-$FFFF` before the first
   switch access lands in card RAM on hardware and is dropped by a2io. It only
   affects the interpreter's initial state. Generated programs start from
   `LanguageCardStart`, not from power-on.

### 2.3 How collection records upper memory today

[DebugState6502.cpp](../../lib/cpuemu/DebugState6502.cpp):

* `collectData()` reads the instruction with `emu->inspect()`, which returns the
  byte from the **currently mapped** store. `FirstInstructions` and
  `InstructionVariants` are keyed by CPU address only.
* `memory.written`, `execStart`, `execFull`, `lastSaved_` and `savedValid_` are
  indexed by **CPU address**. A write to `$E000` in language-card RAM and an
  execution of `$E000` from ROM therefore look like "written, then executed".
* Writes to `$D000-$FFFF` are not seen by the write observer
  (`Emu6502::store()` calls it only for `isOrdinaryWritableRAM`). They are
  handled by the non-deferred path in `collectData()`, which marks
  `written[ea]` even when the card is write-protected and the write is dropped.
* `saveGeneration()` reads segment bytes from `emu->getMainRAM()`, the
  **visible** view at save time, not from the store the code executed from.
* `LanguageCardStart` (all four stores, the mapping and `prevIOAddr`, plus main
  RAM) is recorded at collection start and serialised. apple2tc parses it
  (`RuntimeData.cpp`) and requires it to match across sources
  (`sameMachineMapping()` in `apple2tc.cpp`). Generation output otherwise
  ignores it.

## 3. Evidence (measured 2026-12-12, `cmake-build-release` at `37fd042`)

### 3.1 Current behaviour

| Recording | Upper-memory content | Generation today |
| --- | --- | --- |
| `dsk/pinball_{1,2,3}.json` (DOS 3.3 boot) | ~2230 upper `FirstInstructions`, **all equal to ROM**. One generation segment: `$E000 = 4C 28 F1`, equal to ROM, saved at PC `$F187` (ROM) | Fatal at the `$E000` segment |
| `decoded/eos/eos.json` | 693 upper `FirstInstructions`, **522 not equal to ROM** (code in pages `$D6-$D7`, `$E1-$ED`, `$EF`). 89 upper segments in generations 3, 5, 6, 7. 19 upper `InstructionVariants` | Fatal at `$EF46` (generation 3) |
| Neptune.dsk, Bolo.dsk (new recordings, `--from-rom --preload`, 6000 frames) | 166 upper `FirstInstructions`, all ROM, no upper segments | Works, **0 unsupported entries** |

### 3.2 Pinball: the blocker is a collection artifact

DOS 3.3 writes to `$E000` while the card reads ROM and writes RAM. Later the
ROM's own Applesoft entry at `$E000` executes. The collector's CPU-address
bookkeeping turns this into "executed code was written": it records the visible
(ROM) bytes as a generation segment.

Experiment: a copy of each pinball recording with the ROM-equal upper segment
removed (script in Section 10.2). Results:

| Recording | Generation | Unsupported entries (all in main RAM) |
| --- | --- | --- |
| `pinball_1` | completes | 8 (5 "introduced block is not stable", 3 "site bytes do not distinguish bodies") |
| `pinball_2` | completes | 7 |
| `pinball_3` | completes | 2 |

The generated `pinball_3` compiles and runs 222 frames under `a2host` with the
disk mounted, then stops at `Unsupported local generation at $B747` (DOS, main
RAM). Its frame hashes differ from `a2run` from frame 0. This is the known
start-state comparison problem (regions plan, Section 11.5 item 1), not the
language card.

Conclusion: **mapping-aware collection alone unblocks every DOS 3.3 boot that
only uses language-card RAM as data.** It is cheap and comes first (Stage L2).

### 3.3 EOS: real language-card code

* Switch accesses in `FirstInstructions` (all from main RAM): `$4000/$4003`
  and `$93DB/$93DE` `LDA $C083` twice (bank 2, read/write);
  `$40C9/$40CC` and `$93D2/$93D5` `LDA $C08B` twice (bank 1, read/write);
  `$40BB` `LDA $C08A` (ROM, bank 1). EOS uses both banks.
* Upper code first observed with bytes different from ROM: `$D6E5-$D75A`
  (bank 1 or 2, unknown from the recording), `$E100-$EFEA` (high RAM).
* Generation 3 records 12 bytes at `$FCA8` that are **data**
  (`04 04 07 07 03 ...`). The ROM's `WAIT` routine at `$FCA8` had executed, and
  then EOS stored data in high RAM at the same address. This is the same
  artifact as in pinball.
* Genuine self-modification **inside** high RAM: `$EF46-$EF82` (opcode
  variants, overlay of 58 bytes in generation 7) and `$E600-$E652`. These are
  ordinary local variants within one store.
* The recording cannot say which `$D000` bank the `$D6E5` code ran from, or
  whether `$EF46` ran from ROM or RAM in a given generation. A new recording is
  needed (Stage L2).

### 3.4 ROM boot entries (regions plan D8) no longer reproduce

The regions plan (Section 2.2b) reported 64 `unsupported ROM/I-O entry`
entries at `$FA00-$FFFF` for `--from-rom` recordings. New recordings of
Neptune.dsk and Bolo.dsk, made with both `cmake-build-release` and the older
`build/` `a2run`, generate with 0 unsupported entries at HEAD. The likely cause
is the Stage R4-R6 refactor of `emitKeyed()`, but this was not bisected. D8 is
closed by a regression test in Stage L0, not by code.

### 3.5 The experimental `--language-card` path

`apple2tc --simple-c|--irc1 --language-card` is a separate, older mode
(rejected with generation output). It marks `$D000-$FFFF` "recorded only",
hard-codes the **first observed opcode** at each upper PC and reads every
operand at run time. It restores `LanguageCardStart` with
`io_restore_language_card()`.

It is not fail-closed. In `tests/language-card.s`, bank 2 holds
`LDA #$11 / STA $0200 / RTS` at `$D000` and bank 1 holds
`LDX #$22 / STX $0201 / RTS`. The generated `case 0xd000` executes `LDA` /
`STA` for both. The test passes only because it checks the stored byte, not
`X`. `decoded/eos/README.md` documents the limitation ("the first recorded
opcode at each address is hard-coded"). This path is replaced by the work in
this plan and removed in Stage L9.

### 3.6 Inventory of consumers (follow-up plan 4.1)

| Consumer | Location | Today |
| --- | --- | --- |
| Interpreter reads/writes | `io_peek_impl`, `a2_io_poke` (`lib/a2io/a2io.c`) | Mapped through `a2_language_card_*`; deviations in Section 2.2 |
| Debug/visible view | `a2_language_card_sync_ram`, `io_refresh_main_ram_view` | Visible view copied on demand |
| `.b33` load into upper memory | `HostedEmu::loadVisibleMemory`, `io_write_upper_visible` | Writes the visible store |
| Collector | `DebugState6502::collectData`, `saveGeneration`, `setLanguageCardStart` | CPU-address keyed (Section 2.3) |
| Run-data model | `RuntimeData.cpp`, `Disas::LanguageCardStart` | Parses `LanguageCardStart`; segments have no store |
| Disassembly | `Disas::canDecodeCode`, `seedGenerationFirstInstructions`, `validateGenerationSegment`, `loadROM` | One 64K image per state; ROM at `$D000-$FFFF`; upper code only where observed |
| Simple C init | `printMemoryInitialization` | `io_load_rom(s_ram + 0xd000, 0x3000)`; card RAM at power-on value |
| Simple C planning | `supportedROMByte`, `missingROMEntries`, "variant byte at or above `$C000`" | Upper entries planned from the ROM image |
| Generated runtime | `system-inc.h` | Data accesses through a2io; `select_variant()` reads `s_ram` only |
| Legacy LC path | `Disas` `languageCard_`, `PrintSimpleC.cpp`, IR-C1 | Section 3.5 |
| IR / IR-C | `GenIR.cpp`, `IRC1.cpp` | Legacy LC path only; generation support is Phase 3 |

## 4. Terminology

* **Store**: one physical memory behind `$D000-$FFFF`: `ROM` (`$D000-$FFFF`,
  12K), `BANK1` and `BANK2` (`$D000-$DFFF`, 4K each), `HIGH` (`$E000-$FFFF`,
  8K). Main RAM (`$0000-$BFFF`) is a store as well, `MAIN`, but it is never
  switched.
* **Mapping**: the card's state: read source (ROM or RAM), selected bank (1 or
  2), write enable and the pre-write latch (Section 5.2). The mapping is
  run-time state, not memory content.
* **Read store of a PC**: the store an instruction fetch at that PC reads under
  the current mapping: `ROM` if reading ROM; else `BANK1`/`BANK2` below
  `$E000`, `HIGH` from `$E000`.
* **Physical index**: a `uint32_t` naming one byte of one store (layout in
  Section 5.2). Used by the collector and the run-data model. CPU addresses stay
  `uint16_t` everywhere else.
* **View**: the CPU-visible `$D000-$FFFF` image under one read mapping: `ROM`,
  `RAM1` (`BANK1` + `HIGH`) or `RAM2` (`BANK2` + `HIGH`). Views exist only for
  disassembly; they are how existing `uint16_t` code reads a store.
* **Store unit**: a planning unit (the regions plan's `UnitSpec`) that owns the
  entry PCs of one store's CPU range and is selected at run time by the
  mapping, not by bytes.
* **Mapping-aware recording**: a recording made by a collector with Stage L2,
  marked by the top-level key `"LanguageCardTracking": 1`.

## 5. Design

### 5.1 Overview

Two independent selectors decide which code runs at an upper-memory PC:

1. **the mapping** chooses the store (outer selector; read from a2io at run
   time);
2. **the store's bytes** choose among versions of the code in that store
   (inner selector; the existing local-variant tables, and later regions).

Main RAM needs only the second, which is exactly what generation output does
today. The plan therefore adds the first as one more level of dispatch in
front of upper-memory PCs, and makes everything below it store-aware:

```text
a2io           mapping API (pure functions) + fidelity fixes          (L1)
collector      physical-index bookkeeping, store-tagged evidence      (L2)
run-data       stores in states, store-tagged segments                (L3)
Disas          one view per (state, view with evidence)               (L3)
planner        store units = UnitSpec owning a store's CPU range      (L4)
emitter        upper dispatcher → store functions → shared emitter    (L5)
runtime        store selector + select_variant_upper()                (L5)
```

When a recording never executes from card RAM, there is one store (`ROM`) and
no dispatcher, and the output is the same as today (rule 1 in Section 6).

### 5.2 a2io: semantics and a shared mapping API

All mapping decisions live in `lib/a2io/language_card.c`, and every other layer
calls them.

**Pure mapping API** (new, in `a2io.h`):

```c
typedef enum { A2_LC_STORE_ROM, A2_LC_STORE_BANK1, A2_LC_STORE_BANK2,
               A2_LC_STORE_HIGH, A2_LC_STORE_NONE } a2_lc_store_t;

typedef struct {
  bool read_rom;
  a2_banked_memory_ram_select_t bank;
  bool write_enabled;
  bool prewrite;          /* replaces the prev_io_addr dependency (LD2) */
} a2_lc_mapping_t;

a2_lc_mapping_t a2_language_card_mapping(const a2_language_card_t *lc);
/* Store and offset that a read / a write of CPU address addr ($D000-$FFFF)
   reaches under mapping m. A write while write-protected returns NONE. */
a2_lc_store_t a2_lc_read_store(a2_lc_mapping_t m, uint16_t addr, unsigned *offset);
a2_lc_store_t a2_lc_write_store(a2_lc_mapping_t m, uint16_t addr, unsigned *offset);
/* Apply one access to $C080-$C08F to a mapping (read or write cycle). */
a2_lc_mapping_t a2_lc_switch(a2_lc_mapping_t m, uint16_t addr, bool is_write);
/* Base pointer and size of one store. */
const uint8_t *a2_language_card_store(const a2_language_card_t *lc, a2_lc_store_t s,
                                      unsigned *size);
```

`a2_language_card_peek/poke/decode_peek` are rewritten on top of these, so the
interpreter, the collector, `apple2tc` (which links `a2io` already) and
generated programs share one definition.

**Physical index layout** (constants in `a2io.h`, used by the collector and
`apple2tc`):

| Store | Physical index | CPU addresses |
| --- | --- | --- |
| `MAIN` | `0x00000-0x0CFFF` | same |
| `ROM` | `0x10000-0x12FFF` | `$D000-$FFFF` |
| `BANK1` | `0x13000-0x13FFF` | `$D000-$DFFF` |
| `BANK2` | `0x14000-0x14FFF` | `$D000-$DFFF` |
| `HIGH` | `0x15000-0x16FFF` | `$E000-$FFFF` |

**Switch semantics (LD2).** Replace the `prev_io_addr` comparison with a
pre-write latch that only `$C080-$C08F` accesses change. The model, with the
source of each rule (Section 2.1):

* every access to `$C08x`, read or write, sets the read source and bank from
  address bits 0, 1 and 3 (both manuals' tables; bit 2 ignored per the LC
  block diagram and the schematic);
* an even address clears the latch and write-protects (both tables);
* an odd access write-enables if the latch is set, then sets the latch.
  "Odd access" means a read or a write, at the same or a different odd
  address (manuals for repeated reads of one address; permissive rule for
  the rest, LD2). So the latch is simply "the previous `$C08x` access was
  odd";
* no other access affects the latch: not instruction fetches from
  `$D000-$FFFF`, not other I/O (schematic: DEVICE SELECT is the only clock);
* power-on state: ROM read, RAM write-enabled, bank 2, latch clear (LC manual
  p. 27; schematic `POC`; fixes deviation 6). No reset hook (LD1).

Record this model, with the citations, in the `language_card.c` header
comment.

**Other a2io changes**: silence the write-protect message unless
`io->debug & A2_DEBUG_IO1`; fix the missing return and the truth-table comment.
`LanguageCardStart` gains `"prewrite"`. Loading an old recording derives it
from `prevIOAddr` (latch set if `prevIOAddr` is an odd `$C08x`).
`io_restore_language_card()` takes the latch instead of `prev_io_addr`; keep the
old entry point as a wrapper until Stage L9.

**Interpreter behaviour change.** Only programs that switch from upper memory,
interleave other I/O accesses between the two odd accesses, use two different
odd addresses, or write to upper memory before their first switch access
behave differently. In each case writes that a2io dropped now land; nothing
that worked before is newly protected. Stage L1 checks that the frame hashes
of the EOS, pinball, Neptune and Bolo replays do not change (LD5).

### 5.3 Collector: physical bookkeeping and store-tagged evidence

`DebugState6502` changes, all keyed by physical index rather than CPU address
for `$D000-$FFFF`:

* `GenerationMemoryBits` (`written`, `execStart`, `execFull`) and `lastSaved_` /
  `savedValid_` grow to `0x17000` entries.
* `collectData()` computes the mapping **before** the instruction executes
  (instruction fetch and the instruction's own data access use the pre-switch
  mapping; an instruction that accesses `$C08x` changes only the mapping of
  later instructions). The PC's physical index comes from `a2_lc_read_store`;
  the write target's from `a2_lc_write_store`. A write while write-protected
  marks nothing.
* `saveGeneration()` reads each executed range from its store
  (`a2_language_card_store`), never from the visible view. A segment never
  crosses a store boundary.
* Upper-memory first instructions and variants are keyed by `(store, pc)`.

**Run-data format** (additive; old keys keep their meaning so the legacy path
and old tools still load new files):

```json
"LanguageCardTracking": 1,
"UpperInstructions": [["high", 58880, 177, 224, 240, false], ...],
"UpperInstructionVariants": [{"store": "high", "pc": 61254, "opcodes": [160]}],
"generations": [{"regs": {...},
                 "languageCard": {"readRom": false, "bank": 2,
                                  "writeEnabled": true, "prewrite": true},
                 "code": [{"addr": 61254, "store": "high", "bytes": [...]}, ...]}],
"LanguageCardStart": {..., "prewrite": false}
```

* `UpperInstructions`: one entry per `(store, pc)` executed in `$D000-$FFFF`
  (`[store, pc, b0, b1, b2, operandChanged]`), same semantics as
  `FirstInstructions`. `FirstInstructions` itself is unchanged.
* `store` on a segment is required at and above `$D000` when the tracking
  marker is present, and forbidden below `$D000`.
* `languageCard` on a generation records the mapping at save time, for
  diagnostics and for tests.
* `BranchTargets` and `Branches` stay CPU-addressed. Store units use only
  targets that are also executed PCs of their store.

### 5.4 apple2tc: stores in states, views for disassembly

* `RuntimeData` parses the new keys into a `StoreEvidence` (per store: first
  instructions, variants) and store-tagged segments.
  `validateGenerationSegment()` accepts upper segments only with a store tag;
  `$C000-$CFFF` stays rejected.
* **State content.** A generation state's identity must include the card RAM
  stores, or two generations that differ only in `HIGH` would share a
  representative. Extend the state projection with the three RAM stores
  (`0x4000` bytes, physical indexes `0x13000-0x16FFF`); `ROM` is constant per
  run. Initial content comes from `LanguageCardStart`, not from power-on
  defaults.
* **Views.** For each representative state and each view with execution
  evidence (`ROM` always; `RAM1` if any `BANK1` PC was executed; `RAM2` if any
  `BANK2` PC was executed; if `HIGH` code was executed and neither bank's code
  was, `RAM2` alone, since `HIGH` bytes are the same in both), materialise one
  `Disas` whose
  `$0000-$CFFF` is the state's main image and `$D000-$FFFF` is the view image.
  All existing `uint16_t` code (decoding, tracing, compact blocks, site tables)
  then works unchanged inside a view. `observedCode_` for `$D000-$FFFF` in a
  view comes from that view's stores' `UpperInstructions`, so `canDecodeCode()`
  stays fail-closed per store.
* `HIGH` code is the same bytes in `RAM1` and `RAM2`. It is traced in both
  views but planned once (Section 5.5).
* Recordings with upper-memory segments or non-ROM upper execution but without
  `LanguageCardTracking` are rejected with "re-record with a mapping-aware
  a2run" (LD4). Recordings without the marker whose upper memory only ever ran
  ROM continue to work as today.

### 5.5 Planning: store units

The regions plan's `UnitSpec`/`planUnit()` (Section 4.7 there) is reused.
Units for a run with at least one RAM view:

| Unit | States / views | Owns entries |
| --- | --- | --- |
| common | all states, any view (main RAM is identical in every view) | `$0000-$CFFF`, minus replacement regions |
| region (r, v) | as in the regions plan | inside region r |
| `ROM` store | all states, `ROM` view | `$D000-$FFFF` |
| `BANK1` store | states with `RAM1` view | `$D000-$DFFF` |
| `BANK2` store | states with `RAM2` view | `$D000-$DFFF` |
| `HIGH` store | states with `RAM1` or `RAM2` view, deduplicated by `HIGH` content | `$E000-$FFFF` |

Rules:

* **Unit-local evidence.** Opcode evidence for a store unit comes from that
  store's `UpperInstructions`, `UpperInstructionVariants` and store-tagged
  segments only. Variation in another store is not variation here. This is the
  store analogue of `collectRegionOpcodeEvidence()`.
* **Base.** A store unit's base for the introduced and base-mismatch checks is
  its first state in that view (as for region units).
* **Mapping split.** Inside a store unit, an instruction that may access
  `$C080-$C08F` ends its virtual block, so the next instruction is
  re-dispatched under the new mapping. "May access" means: absolute or
  zero-page operand in `$C080-$C08F`; indexed absolute whose base is within 255
  bytes below or inside `$C08F`; any indirect mode; any instruction with a
  dynamic operand. Implement it as an extra predicate in `splitVirtualBlock()`
  next to the suffix-site rule. It is the same mechanism as the regions plan's
  mid-routine re-dispatch fix (regions 12.3 item 2, gate G2).
* **Main-RAM code** needs no split: a switch never changes the bytes a main-RAM
  fetch sees. Upper-memory *entries* from main RAM always go through the
  dispatcher.
* **Crossing.** A bank-unit block that runs past `$DFFF` into `$E000` is allowed
  (same mapping, deterministic `HIGH` bytes). A block crossing `$CFFF/$D000`
  cannot exist (`$C000-$CFFF` is I/O). A `HIGH` block wrapping past `$FFFF` to
  `$0000` keeps today's behaviour.
* **Interrupt vectors.** BRK and IRQ read `$FFFE/$FFFF` through the mapping
  (`ram_peek16(0xfffe)`), whenever a RAM view exists, because the vector can be
  in card RAM (tested by `tests/language-card.s`).
* The legacy "variant byte at or above `$C000`" reason stays for `$C000-$CFFF`
  only. Upper variants are now planned per store.

### 5.6 Generated C shape

```c
/* Implemented shape (Gate 4, 11.10): the mapping is read once per block, after
   the block. Invariant at the top of the loop: the mapping selects this store
   for s_pc. upper_dispatch() establishes it on entry. */
static bool store_high(void) {
  while (s_remaining_cycles > 0) {
    switch (s_pc) {
    case 0xef46: {                        /* local variants: bytes of HIGH */
      switch (select_variant_upper(s_sites_high_ef46, 2, s_values_high_ef46,
                                   s_bodies_high_ef46, 2)) { /* ... */ }
    }
    case 0xe600: /* shared emitter. A block whose instruction may access $C08x
                    ends early when the next PC is in another store: it gives
                    back the remaining cycles, sets s_pc and returns true. */
    default:                              /* unrecorded PC in this store */
      fprintf(stderr, "Unrecorded code in language-card store high at $%04X\n", s_pc);
      error_handler(s_pc);
      return false;
    }
    s_upper_rechecks++;
    if (upper_read_store(s_pc) != A2_LC_STORE_HIGH) {
      s_upper_recheck_exits++;
      return true;                        /* another store, or main RAM */
    }
  }
  return true;
}

static bool upper_dispatch(void) {
  s_upper_dispatches++;
  switch (upper_read_store(s_pc)) {
  case A2_LC_STORE_ROM:   return store_rom();
  case A2_LC_STORE_BANK2: return store_bank2();
  case A2_LC_STORE_HIGH:  return store_high();
  default:                                /* a store with no unit */
    fprintf(stderr, "Unrecorded language-card mapping at $%04X\n", s_pc);
    error_handler(s_pc);
    return false;
  }
}

void run_emulated(unsigned run_cycles) {
  /* ... */
    switch (s_pc) {
    /* common-unit cases, unchanged; no case at or above $D000 */
    default:
      if (s_pc >= 0xd000) {
        if (!upper_dispatch())
          return;
        break;
      }
      /* regions, then "Unknown code address" as today */
    }
}
```

Runtime additions in `system-inc.h`, additive only:

* `upper_read_store(pc)`: inline. It reads the mapping from the a2host-owned
  card (new accessor `io_language_card()` in `a2host_api.h`) and calls the
  a2io mapping function. LD7 covers making it a field read if measurement
  requires.
* `select_variant_upper()`: as `select_variant()`, but sites at or above
  `$D000` are read with `io_peek_upper()`. Inside a store function the mapping
  equals that store, so this reads the store's bytes.
* Store functions read the mapping at the end of every block and at every mapping
  split (11.10). There is no `recheck` flag. A write to a site of the unit needs
  no extra read: the next block's `select_variant_upper()` reads the bytes.

Initialisation: if `LanguageCardStart` differs from a2io's init state (any RAM
byte not `0xFF`, mapping, or latch), emit
`io_restore_language_card(s_language_card_state, ...)` from the recorded
stores. Otherwise keep `io_load_rom(s_ram + 0xd000, 0x3000)`.

Summary line: `lc_stores=%zu` **only** when a RAM store unit is emitted.

### 5.7 Run-time cost

| Path | Cost |
| --- | --- |
| Main-RAM block | none |
| Upper entry from main RAM, or after leaving a store | one `upper_read_store()` + one function call |
| Block inside a store function | one `bool` test + `switch` (as region versions) |
| Mapping-split instruction in upper code | block exits early if the next PC left the store (one inline mapping read) |
| End of every block in a store function | one inline mapping read (`upper_read_store()`, Gate 4 option 1) |
| ROM-only recording that has `LanguageCardStart` | a ROM-only store unit and `upper_dispatch()` (LD6 option (b), 11.24); recordings without `LanguageCardStart` are unchanged |

No write hooks, no dirty flags and no caching of the mapping, matching the
regions plan's policy. Stage L7 measures EOS; optimise only with measurements.

The expected steady state is very few mapping changes relative to the number
of instructions executed from upper memory. The L7 counters (11.9) agree for
the 167-frame EOS and pinball windows: no switch ran, and 0.02% of the mapping
reads found another store. Those windows are one loop, so the question stays
open for longer replays (T9). Section 5.11 records the candidate optimisations.
The per-block read is inline (11.10), and the replay cost it left is
below measurement.

**Counters are read by the program, not printed (T10, final).** The generated
program exposes `lc_counters()` and the a2io fields through `io_lc_counters()`.
`A2TC_TIMING` stays a generator-side facility: it times the planner and
emitter, and a generated program has no stderr reporting of its own. A driver
or test prints the counters.

### 5.8 Fail-closed behaviour and accepted limits

Fails closed:

* an upper PC entered under a mapping whose store has no recorded code there;
* a mapping that selects a store with no unit ("Unrecorded language-card
  mapping");
* store bytes matching no local-variant row, as in main RAM;
* an upper-memory segment or non-ROM upper execution in a recording without
  `LanguageCardTracking`;
* a block that the existing planner rejects inside a unit.

Accepted limits (CLI help and EOS README):

* The recording-coverage assumption applies per store: a mapping change that
  was never recorded at a PC fails closed; a byte change inside a store that the
  recording never saw is not detected, exactly as in main RAM.
* IIe-only switches (`ALTZP`, `$C011`, `$C012`, `RAMRD/RAMWRT`) are not modelled
  (LD1).
* The extra bus cycles of read-modify-write and indexed instructions on
  `$C08x` (for example `INC $C083`) are not modelled, in the interpreter or in
  generated code.

### 5.9 Determinism, multiple sources and old options

* Store evidence is pooled across sources in sorted source-path order, as for
  regions. `LanguageCardStart` must be identical across sources (existing
  `sameMachineMapping()`, extended with `prewrite`).
* No mapping transition is inferred between sources; mappings are never
  inferred at all, only read at run time.
* `--no-gen` is unaffected. `--language-card` remains the legacy path until
  Stage L9 and stays rejected with generation output.

### 5.10 ROM questions carried over from the replacement-regions plan

| Regions-plan item | Resolution here |
| --- | --- |
| D7 (language-card writes block disk-boot recordings) | Pinball and every DOS 3.3 boot that uses card RAM only as data: resolved by Stage L2 (collector artifact, Section 3.2). EOS and other programs that run card-RAM code: Stages L3-L6 |
| D8 (`unsupported ROM/I-O entry` on the autostart path) | Not reproducible at HEAD (Section 3.4). Closed by a regression test (Stage L0). The regions plan should record this |
| Section 4.3 "ROM and the language card are excluded" | ROM is immutable and never gets regions. Card RAM stores get regions only on evidence (Stage L10, gated) |
| Section 4.12 / 12.1 / 12.3 item 5 (`--rom` input and regions) | Decision LD8. Recommended: keep inference on for `--rom` (it only ever considers `$0200-$BFFF`, and a ROM program may load overlays into RAM). Add a `--rom` fixture in Stage L0 and update the regions plan text |
| 11.5 item 4 ("bank state as an extra selector input of a region over `$D000-$FFFF`") | Realised as store units: the mapping is an outer selector in front of the byte-based selectors, not an extra column in a region signature (Section 5.1, LD3) |

### 5.11 Alternative considered: a switch as a large version change

Recorded so it can be revisited after L7 measures real software. Decided in
favour of option A (LD3).

**Option A (this plan):** per-store functions. At an upper PC,
`upper_read_store()` picks the physical store from the live a2io mapping;
inside the store, `select_variant_upper()` picks the variant from that store's
bytes. The mapping is re-read on entry and after any instruction that may
access `$C08x`.

**Option B:** treat a `$C08x` access that changes the read mapping like code
that replaces a large block of memory (an overlay load). Each combination of
visible `$D000-$FFFF` content becomes a replacement-region version, using the
regions plan's version functions and dispatchers.

Option A, pros:

* Matches the hardware's two independent selectors: the mapping picks the
  physical store, the bytes pick the variant. Neither has to encode the other.
* No combinatorial versions. `HIGH` is one store function used under both
  `$D000` banks. ROM code is emitted once, whatever card RAM holds.
* One source of truth. The mapping is always read from the a2io card state
  that the interpreter also uses. Generated code keeps no copy that could
  drift.
* Read and write mappings are independent at no extra cost. Under read-ROM /
  write-RAM, writes change an invisible store; its bytes are checked when that
  store is mapped in (the DOS/ProDOS loading pattern and the pinball case).
* Switches are found wherever they happen: main RAM, `HIGH`, indexed or
  indirect, an interrupt handler. Nothing has to identify the switching
  instruction statically.
* Precise fail-closed errors: an unrecorded mapping and unrecorded bytes are
  separate errors.
* Main-RAM output and ROM-only programs are unchanged.
* Composes with regions: store units reuse `UnitSpec`/`planUnit()`, and
  overlays in card RAM (L10) are ordinary regions inside a store.

Option A, cons:

* A second selection mechanism: `upper_read_store()`,
  `select_variant_upper()`, `io_language_card()`, more planner and emitter
  paths, and more work for the IR-C port (L8).
* Each entry to upper memory costs one mapping read and one function call,
  including hot ROM calls (`COUT` and similar) from main RAM, when the program
  has RAM views.
* The mapping split is conservative. Any instruction that *may* access
  `$C08x` (indexed, indirect, dynamic operand) ends its block and re-checks,
  so upper code re-dispatches more often than the program actually switches.
* Depends on regions gate G2 (mid-routine re-dispatch).

Option B, pros:

* One concept for "code swapped out in bulk". Version functions, dispatchers,
  evidence, counters, fixtures and IR-C support come from the regions plan.
* Potentially cheaper in steady state. Nearly all real switches use a fixed
  address (`LDA $C08x`: DOS 3.3, EOS), so the code after the switch knows the
  new mapping. Selection could happen once per switch, with no check on later
  entries.

Option B, cons:

* **The key is not in memory (deciding).** Region versions are chosen by
  signature bytes. ROM and card RAM can hold identical bytes (pinball's
  `$E000`, Section 3.2). B needs either a non-memory signature column, or a
  mapping variable kept by the generated program. The variable duplicates
  a2io's state: it must be restored from `LanguageCardStart`, stay correct
  across interrupts and interpreter fallback, and handle switches that are not
  visible statically. Reading the mapping from a2io instead is option A.
* **Split read/write backing stores (deciding).** A region version describes
  what is visible, but under read-ROM / write-RAM the writes go to a store that
  is not visible. When that store is mapped in, its code still has to be
  identified by its bytes, which is store-level byte selection again. B ends up
  needing A's mechanism as well as its own.
* Combinatorial versions. A version of the whole `$D000-$FFFF` window is
  (`$D000` content) × (`HIGH` content) × (ROM or RAM read). Shared `HIGH` code
  is duplicated per bank, unless the window is split in two, which brings back
  the shared-store logic.
* Wrong trigger. Region inference is driven by large writes. A switch is a
  single read of `$C08x` with no write. B would need a new trigger kind, plus
  the same conservative handling of indexed and indirect switches.
* Eager selection at the switch site would be new machinery anyway; the
  regions plan selects lazily, on entry. The core language-card feature would
  depend on speculative region machinery, and regions are only versioned where
  evidence calls for them.
* Coarser fail-closed errors: "unrecorded window combination" instead of two
  precise errors. New combinations appear even when every part was recorded.

**What would reopen this.** B's only real advantage is fixing the mapping at
a known switch site instead of re-reading it on each entry. If L7 shows the
upper checks are costly, that can be added on top of A without adopting B:
after an instruction known to be an absolute `$C08x` access, jump straight to
the store it selects; everywhere else keep the run-time read. Criteria and
the counters that decide it are in Stage L7 item 4 and LD7.

## 6. Rules for the implementer

1. Output stays byte-identical for every input with no RAM view, unless a
   decision says otherwise. Check with `tests/generation-output-digest.sh`
   after every stage. Add `pinball_{1,2,3}` (recollected), Neptune and
   Bolo.dsk recordings to the digest set when they become generatable.
   Recordings stay out of the repository (`dsk/` and the scratch directory).
2. All mapping logic is in a2io. `apple2tc` and the collector call the
   Section 5.2 API. No `0xC08x` decoding anywhere else.
3. The regions rules still hold: one body emitter, no write hooks, no dirty
   flags, bounded loops with diagnostics under `A2TC_VERBOSE=1`, timers and
   counters in `A2TC_TIMING`.
4. Changes to `system-inc.h` are additive. `select_variant()` and the main-RAM
   fast paths are not modified.
5. Every interpreter-visible change (Stage L1) is checked with frame-hash
   replays before and after, and reported in the commit message.
6. Where hardware behaviour is undocumented, or depends on detail a2io does
   not model, follow the permissive rule in Section 2.1: choose the reading
   that lets known-working software run. Record each such choice in the
   `language_card.c` header comment and in the commit message. The rule does
   not apply to the fail-closed rules for recording coverage.
7. Build with `ninja -C cmake-build-debug`. Run
   `cd tests && ./run-tests.sh ../cmake-build-debug` before every commit. Note
   that it stops at the first failure and has two known pre-existing failures
   (regions plan, Section 11.4). One stage per commit.

## 7. Stages

### 7.1 Execution order and gates

Stage numbers are identifiers. Work in this order:

1. **L0** baseline, D8 regression test, `--rom` fixture.
2. **L1** a2io semantics and mapping API.
3. **L2** mapping-aware collection. **Checkpoint**: pinball generates.
4. **L3** run-data and views (no output change without RAM views).
5. **Gate G1/G2** (from the regions plan, Section 8 below) must be closed.
6. **L4** store-unit planning, **L5** emission, **L6** fixtures.
7. **L7** real workloads (EOS) and measurements. Full frame-hash parity needs
   G3.
8. **Gate 4 review** with the user.
9. **L8** IR-C support (gated by follow-up Phase 3, G6).
10. **L9** retire the legacy `--language-card` path (after L7 and L8).
11. **L10** regions inside card RAM stores (only on evidence, G4).

L0-L3 do not depend on the regions plan and can start now.

### Stage L0: baseline and regressions (no generator change)

Files: `tests/run-tests.sh`, `tests/generation-output-digest.sh`, a new small
fixture under `tests/`.

1. Save digest output at HEAD in the scratch directory (`--no-replacement-regions`
   and default).
2. **D8 regression.** Fixture `generation-rom-boot.s`: a few instructions at
   `$0300` reached by `CALL 768` from a `--from-rom` collection (the method of
   `language-card-first.json` in `run-tests.sh`), with no upper-memory writes.
   Assert `unsupported_entries=0` and no `unsupported ROM/I-O entry` in
   `A2TC_VERBOSE=1` output.
3. **`--rom` regions fixture** (LD8): a ROM image that copies a routine into
   `$0300`, runs it, overwrites it with a second routine (≥ T bytes, or use
   `--replacement-min-bytes`) and runs that. Assert the region report and
   interpreter parity.
4. Record the current fatal messages for `pinball_{1,2,3}` and `eos.json`, and
   the legacy-path LDA/LDX defect, in the commit message.

Done when both tests pass and digests are saved.

### Stage L1: a2io semantics and mapping API

Files: `lib/a2io/language_card.c`, `include/apple2tc/a2io.h`, `lib/a2io/a2io.c`,
`lib/a2host/a2host.c`, `include/apple2tc/a2host_api.h`,
`lib/cpuemu/DebugState6502*.cpp`, `tools/apple2tc/RuntimeData.cpp`,
`tests/a2io/language_card_generated_test.c`.

1. Write the Section 5.2 model in the `language_card.c` header comment,
   citing the manual pages, the schematic and the permissive rule, and
   replace the incorrect truth table. No further hardware research is needed
   (LD2 is decided).
2. Add the Section 5.2 API and physical-index constants. Rewrite `peek`, `poke`
   and `decode_peek` on top of it. Replace `prev_io_addr` use for the card with
   the latch; `a2_io_peek` passes `is_write=false`, `a2_io_poke` `true`.
3. Silence write-protect messages behind `A2_DEBUG_IO1`; fix the missing return.
   Change the power-on state in `a2_language_card_init()` to write-enabled
   (deviation 6).
4. `LanguageCardStart.prewrite`: serialise; derive from `prevIOAddr` when
   absent; extend `sameMachineMapping()`; new `io_restore_language_card()`
   signature with a compatibility wrapper.
5. Unit tests in `language_card_generated_test.c`: every row of Table 4-6
   including echoes; RR with the same and with different odd addresses; R then
   an unrelated I/O read then R; R, `$D000` read, R; an even access between two
   odd reads; an even *write* write-protects; two odd writes, and an odd write
   then an odd read, write-enable; ROM read with RAM write; write-protected
   write leaves all stores unchanged; `HIGH` shared by both banks; three
   successive reads stay write-enabled; power-on state is ROM read,
   write-enabled, bank 2, so a write before any switch reaches `BANK2` or
   `HIGH`.
6. Interpreter check: `a2run --hash-frames` for EOS (5000 frames with
   `eos.keys`), the three pinball runs, Neptune and Bolo.dsk before and after.
   Hashes must be identical, or each difference is explained and approved (LD5).
   Re-record `tests/language-card.json` fixtures only if a test depends on the
   old latch.

Done when tests pass and the replay comparison is in the commit message.

### Stage L2: mapping-aware collection

Files: `lib/cpuemu/DebugState6502.cpp`, `include/apple2tc/DebugState6502.h`,
`lib/cpuemu/DebugState6502Serialize.cpp`, `lib/engine6502/engine6502.cpp`
(access to the card from the collector), `tests/run-tests.sh`.

1. Give `DebugState6502` read access to the card (`a2host_io()->language_card`,
   passed in at `setModeCollect` like the emulator pointer).
2. Physical-index bookkeeping (Section 5.3), sized `0x17000`. Keep the CPU
   address as the key for everything below `$D000` so output for main RAM is
   unchanged.
3. Mapping before execution; no mark for write-protected writes; segments read
   from stores and split at store boundaries.
4. Emit `LanguageCardTracking`, `UpperInstructions`,
   `UpperInstructionVariants`, segment `store`, generation `languageCard`.
5. Tests (extend the Python checks after `language-card-first.json` in
   `run-tests.sh`): bank 1 and bank 2 code at `$D000` produce two
   `UpperInstructions` with different stores and no `InstructionVariants` at
   `$D000`; the IRQ vector store; a new fixture with the pinball pattern (read
   ROM / write RAM, `STA $E000`, then `JMP $E000` into ROM) produces **no**
   generation segment; a write-protected store produces nothing.
6. **Checkpoint.** Re-record `pinball_{1,2,3}` with the commands in Section
   10.1. Required: no upper segment, and generation completes with unsupported
   entries only in main RAM (compare Section 3.2). Re-record EOS (5000 frames,
   `eos.keys`) and report: upper segments per store, which store `$D6E5`
   executed from, and whether `$FCA8` still appears (it must not). Add the
   numbers to Section 11 of this plan.

Done when the checkpoint numbers are recorded. Pinball replay beyond its
main-RAM unsupported entries is not part of this plan.

### Stage L3: run-data and views

Files: `tools/apple2tc/RuntimeData.cpp`, `tools/apple2tc/Disas.cpp/.h`,
`tools/apple2tc/GenerationState.h`, `tools/apple2tc/apple2tc.cpp`.

1. Parse the new keys. Reject old recordings per LD4 with the message in
   Section 5.4.
2. Extend the generation projection with the card RAM stores; apply
   store-tagged segments to them; initialise from `LanguageCardStart`.
   Representatives must now distinguish states that differ only in card RAM;
   add a unit test.
3. Materialise views for states with evidence; seed `observedCode_` per view.
4. Report (`A2TC_VERBOSE=1`): views per state, upper first instructions per
   store, and how many upper entries are planned per view.
5. With no RAM view, the output is unchanged (digest). With RAM views, the
   generator still emits only the `ROM` behaviour (L4 is not done), so
   upper-RAM entries become `observed code byte mismatch`. Count them; that is
   the L4 target.

Done when digests are unchanged and EOS gets through disassembly with the count
reported.

### Stage L4: store-unit planning (after G1, G2)

Files: `tools/apple2tc/PrintSimpleC.cpp` (`UnitSpec`, `planUnit`),
`tools/apple2tc/VariantPlan.cpp/.h`.

1. `UnitSpec` gains `std::optional<a2_lc_store_t> store` and the view index per
   state. Build store units as in Section 5.5 only when a RAM view exists.
2. Store-local evidence function (store analogue of
   `collectRegionOpcodeEvidence()`), with unit tests.
3. Mapping split predicate in `splitVirtualBlock()`, with unit tests for each
   addressing mode in Section 5.5.
4. Move upper-memory handling (`missingROMEntries`, `supportedROMByte` for
   `$D000+`) into the `ROM` store unit when store units exist.
5. Unit test: a synthetic two-store plan in which the same PC holds different
   opcodes in `BANK1` and `BANK2` plans two bodies, each with no site table.

Done when planning succeeds for EOS (no emission yet) and the per-store
unsupported counts are reported.

### Stage L5: emission

Files: `tools/apple2tc/PrintSimpleC.cpp`, `include/apple2tc/system-inc.h`,
`lib/a2host/a2host.c`, `include/apple2tc/a2host_api.h`.

1. `upper_read_store()`, `io_language_card()`, `select_variant_upper()`.
2. Store functions, `upper_dispatch()` and the `run_emulated()` default branch
   (Section 5.6). Emission order: prologue → common tables → regions → store
   tables and functions (`ROM`, `BANK1`, `BANK2`, `HIGH`) → `run_emulated()`.
3. Initialisation from `LanguageCardStart` (Section 5.6); BRK/IRQ vector
   through the mapping.
4. Summary counter and `A2TC_TIMING` counters for store units.
5. Language-card overhead counters, to test the steady-state assumption in
   Section 5.7. Read them through `lc_counters()` (T10: final, not printed with
   `A2TC_TIMING`). Emit them only when a RAM store unit exists.
   * `lc_switch_accesses`: `$C08x` accesses. `lc_mapping_changes`: accesses
     that changed the read store or the write target. Count both in a2io (two
     integer fields in `a2_language_card_t`, always on), so the interpreter
     gets the same numbers.
   * `upper_dispatches`: calls to `upper_dispatch()` (entries to upper memory).
   * `upper_rechecks`: mapping re-reads inside store functions (the end of
     every block and every mapping split). `upper_recheck_exits`: re-reads that found a different
     store.
   * `upper_cycles`: cycles executed inside store functions, measured as the
     `s_remaining_cycles` difference on entry and exit. This is a cheap proxy
     for instructions executed from upper memory; there is no per-instruction
     counter.

Done when the L6 fixtures compile, and digests are unchanged for inputs without
RAM views.

### Stage L6: fixtures and fail-closed tests

Extend `tests/generation-local-behavior-test.py` (each case: source, RAM
ranges, probe sites, extra arguments) so that a case can also compare the card
stores and the mapping at the stop PC (dump through `a2host_io()`). Cases,
each compared with the interpreter:

1. `lc-two-banks`: `tests/language-card.s` as a generation fixture. Check `X`
   as well as memory: the legacy defect (Section 3.5) must not exist here.
2. `lc-rom-write-ram`: write under read-ROM/write-RAM, execute ROM at the same
   address, switch to RAM, execute RAM (pinball pattern, both sides). Use
   the DOS 3.3 / ProDOS sequence in Section 2.1: `$C081` twice, copy, `$C080`
   once.
3. `lc-high-shared`: `HIGH` code called with bank 1 and with bank 2 selected.
4. `lc-protect`: writes while write-protected leave code unchanged.
5. `lc-trampoline`: code in `HIGH` switches to ROM (`LDA $C082`) and continues
   at the next PC in ROM (mapping split); and the reverse.
6. `lc-selfmod`: local variant inside `HIGH` (EOS `$EF46` analogue).
7. `lc-vector`: BRK through a vector in card RAM.
8. `lc-latch`: RR with different odd addresses; RR from upper-memory code
   (the L1 deviation; parity only holds after L1).

Fail-closed tests (`generation-region-fail-test.sh` style): upper PC under an
unrecorded mapping; unknown PC in a store; old recording with an upper segment
and no marker; two sources with different `LanguageCardStart`. Determinism: two
sources in both argument orders produce identical output.

Done when all cases pass in `run-tests.sh`.

### Stage L7: real workloads and measurements

Use `cmake-build-release`, scratch directory, recordings from L2.

1. **EOS** (`eos.json` recollected): generation completes; record unsupported
   entries by reason and by store; replay with the disks mounted until the
   first stop; record frame, PC and reason. Compare RAM, card stores and
   registers at that stop with an interpreter run stopped at the same frame
   (`--snapshot-at`). Full frame-hash parity requires G3.
2. **Pinball 1-3**: replay frames and first stop, as for EOS.
3. **No-change set**: digests for all existing inputs plus Neptune and
   Bolo.dsk.
4. **Measurements** for EOS with and without store units (the latter is the L3
   state): representatives, views, units, bodies, unsupported entries,
   generation time, peak RSS, source size, compile time, replay time for N
   frames. Report the L5 item 5 counters per frame and the ratios
   `upper_cycles / lc_mapping_changes`, `upper_dispatches /
   lc_mapping_changes` and `upper_recheck_exits / upper_rechecks`. Collect
   them for EOS, the pinball runs and at least one DOS 3.3 program that runs
   card-RAM code. If the upper dispatch costs more than 5% of replay time,
   evaluate LD7 and the switch-site specialisation in Section 5.11. A high
   cycles-per-change ratio with a low recheck-exit ratio confirms the
   "rare switching" assumption and marks the conservative rechecks as the
   overhead to remove first. Otherwise record the numbers and change nothing.
5. Update `decoded/eos/README.md` with the new workflow (generation output,
   no `--language-card`), keeping the legacy instructions until L9.

**Gate 4 review**: mapped-memory fidelity (L6 cases and the L7 snapshot
comparisons), measured costs, accepted limits, LD decisions, and readiness for
L8-L10.

### Stage L8: IR-C (gated by follow-up Phase 3, G6)

When IR-C consumes `UnitSpec`/`UnitPlan`, store units come with it. Specific
work: `GenIR` lowering of `upper_dispatch` and store functions, and of
`select_variant_upper`; IR-C fixtures for L6 cases 1, 5 and 6; EOS IR-C replay
compared with Simple C.

### Stage L9: retire the legacy `--language-card` path

After L7 (Simple C) and L8 (IR-C): remove `languageCard_`, `recordedOnly_`, the
first-opcode hard-coding and the `--language-card` option (accept it with a
deprecation note for one release, or remove it; LD6). Migrate the
`run-tests.sh` legacy checks to the L6 fixtures. Update both READMEs and CLI
help.

### Stage L10: regions inside card RAM (gated by evidence, G4)

Only if a recording shows a replacement of ≥ T executed bytes inside one card
RAM store (none known; EOS's largest is 58 bytes at `$EF46`). Then run region
inference per store with the store's physical index range in place of
`$0200-$BFFF`, signatures read with `select_variant_upper`, and region
dispatchers called from the store function's `default`. Design review before
work starts.

## 8. Work gated by the replacement-regions plan

| Gate | Regions-plan item | Needed by | Why |
| --- | --- | --- | --- |
| G1 | Gate 2 review (Stage R9): `UnitSpec`/`UnitPlan` accepted as the unit abstraction | L4 | **Closed 2026-12-12** (regions plan 11.6) |
| G2 | 12.3 item 2: mid-routine re-dispatch (signature sites as extra suffix sites in `splitVirtualBlock()`) | L4 | **Waived by the user 2026-12-12.** Fix documented (regions plan 11.6), not implemented. Attempts and why the bug did not reproduce are recorded there. Store units use the same splitter, so the limit applies to L4 |
| G3 | 11.5 item 1: parity harness (start state, key offset) | L7 full frame-hash parity | Generated disk-boot builds differ from `a2run` from frame 0 for reasons unrelated to the card (Section 3.2) |
| G4 | 11.5 item 3: key-driven recordings (EOS mission load, pinball play) | L7 depth, L10 | Evidence of further card-RAM loads and overlays |
| G5 | 12.3 item 4: region-unit counters in `A2TC_TIMING` | L5 counters | Not needed: store-unit counters are runtime counters (T10) |
| G6 | Follow-up Phase 3 (IR-C consumes `UnitSpec`/`UnitPlan`) | L8, L9 | IR-C support and removal of the legacy IR-C path |
| — | D8 and `--rom` (12.1, 12.3 item 5) | resolved here | Section 5.10, Stage L0 |

## 9. Decisions for review

* **LD1, model a II+ with a language card, not a IIe.** **Decided (2026-12-12).** a2io and the built-in
  ROM are II+. `ALTZP`, `$C011`, `$C012` and IIe reset behaviour are out of
  scope; the current "Unsupported IO location read" warning stays. The LC
  manual confirms the II+ card behaviour this implies: state set only by a
  power-on clear on the card, with no RESET input (Section 2.1).
  Recommended: yes. **Decided (2026-12-12): yes.**
* **LD2, switch latch semantics. Decided (2026-12-12).** The manuals and the
  schematic settle most of the model (Section 2.1): table decode with bit 2
  ignored; "two or more successive reads"; only `$C08x` accesses change the
  state; power-on write-enabled. The two undocumented points are decided by
  the permissive rule (Section 2.1): different odd addresses write-enable,
  and an odd write counts the same as an odd read. Model in Section 5.2.
* **LD3, mapping as an outer selector (store units) rather than a column in a
  region signature.** Signatures select by bytes; the mapping is not in memory
  and has separate read and write targets. Store units keep each mechanism doing
  one thing and leave main-RAM output untouched. Recommended: store units.
  **Decided (2026-12-12).** The alternative of treating a switch as a large
  version change, like an overlay swap, is weighed in Section 5.11. The
  deciding factors were that the mapping is not in memory and that card
  memory has separate read and write targets.
* **LD4, old recordings.** Reject upper-memory segments without
  `LanguageCardTracking` and ask for a new recording, rather than guessing
  (for example dropping ROM-equal segments, as the Section 3.2 experiment did).
  Recommended: reject; the experiment script is a diagnostic only. **Decided (2026-12-12): reject.**
* **LD5, interpreter behaviour change in L1.** Accept differences limited to
  programs that switch from upper memory or with writes. Recommended: accept,
  with the replay comparison in the commit. **Decided (2026-12-12): accept.**
* **LD6, fail-open ROM entries and the legacy option.** Today, generated code
  runs ROM bodies at upper PCs even if the program has mapped card RAM there.
  Options: (a) keep that for ROM-only recordings (byte-identical output); (b)
  always route upper PCs through `upper_dispatch()` with a ROM-only store, so an
  unrecorded RAM mapping fails closed (all outputs with upper code change, one
  mapping read per upper entry). Recommended: (b), if L7 measures the cost as
  negligible; otherwise (a) with the limit documented. **Deferred to L7
  measurements (2026-12-12); decided (b) on 2026-12-13, see 11.24.** Separately: remove
  `--language-card` outright in L9 or keep it as a deprecated no-op for one
  release. Recommended: remove, since its output is unsound (Section 3.5). **Not covered by the 2026-12-12 decisions: still open.**
* **LD7, selector implementation.** `upper_read_store()` through an
  `a2host` accessor and the a2io function (one shared definition), or a direct
  field read inlined in `system-inc.h`. Recommended: the shared function, and
  inline only if L7 measures a hot spot. **Deferred to L7 measurements
  (2026-12-12).** If inlining is not enough, the next
  step is the switch-site specialisation in Section 5.11, again only on L7
  numbers.
* **LD8, `--rom` and replacement regions** (regions plan 12.3 item 5). Keep
  inference on for `--rom` input and add a fixture (L0), or disable it as that
  plan's Section 4.12 says. Recommended: keep it on and correct the regions
  plan text. **Decided (2026-12-12): as recommended.**

## 10. Reference

### 10.1 Commands used for the measurements

```shell
S=<scratch dir>; B=cmake-build-release
printf '\x00\x03\x02\x00\x60\x60' > $S/stub2.b33          # 2-byte stub at $0300

# Disk-boot recordings (a2run accepts the same command without the stub).
$B/tools/a2run/a2run --collect --from-rom --preload --frames=6000 \
  --disk1=dsk/Neptune.dsk --out=$S/neptune2.json $S/stub2.b33

# Generation summary and unsupported entries by reason.
A2TC_VERBOSE=1 $B/tools/apple2tc/apple2tc --simple-c --generation-local-validity \
  --run-data=R.json $S/stub2.b33 > $S/out.c 2> $S/out.err
grep "Generation-aware summary" $S/out.c
grep "Unsupported local generation at" $S/out.err | sed 's/.*: //' | sort | uniq -c

# Console build of a generated file (what add_a2_program's NAME-run links).
cc -O1 -std=gnu11 -Iinclude -c $S/pb3.c -o $S/pb3.o
c++ $S/pb3.o $B/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o \
  $B/lib/a2host/liba2host.a $B/lib/a2io/liba2io.a -lpthread -lm -o $S/pb3-run
$S/pb3-run --frames=3000 --hash-frames=$S/pb3.hash \
  --disk1=dsk/RasterBlasterNightMissionDavidsMidnightMagic.dsk

# EOS: see decoded/eos/README.md for the recording command and disk paths.
```

### 10.2 Diagnostic scripts (not for the repository)

Upper-memory summary of a recording: `FirstInstructions` at `$D000+` by 4K
page, how many differ from `LanguageCardStart.rom`, upper segments per
generation, upper `InstructionVariants`. Experiment script for Section 3.2:
delete every upper segment whose bytes equal `LanguageCardStart.rom`, then run
generation. Both are about 30 lines of Python reading the run-data JSON; they
were kept in the planning session's scratch directory.

### 10.3 Facts from reading the code that the plan relies on

* `HostedEmu` uses I/O range `$C000-$FFFF`. `Emu6502::peek` sends every access
  there, including opcode fetches (`emu6502.cpp`, `peek(pc_)`), to `io_peek`.
* `io_peek_impl` assigns `prev_io_addr` before its `$D000-$FFFF` early return.
  `a2_io_inspect` works on a copy and does not change it.
* `a2_io_poke` handles `$D000-$FFFF` with `a2_language_card_poke` and passes
  `$C08x` writes to `a2_io_peek`.
* Generated `peek()` sends `$C000+` to `io_peek`; `ram_peek()` sends `$D000+`
  to `io_peek_upper()` (no latch side effect); `ram_poke_impl()` sends `$D000+`
  to `io_poke`. `select_variant()` reads `s_ram` only.
* `seedGenerationFirstInstructions()` puts PCs at or above `$C100` into
  `observedCode_` only; `canDecodeCode()` in generation mode accepts them only
  if observed. Upper code that differs from the ROM image therefore becomes
  `observed code byte mismatch` rather than wrong code.
* `splitVirtualBlock()` (`VariantPlan.h`) is where suffix-site splits happen;
  `UnitSpec` is in `PrintSimpleC.cpp`.

## 11. Results

### 11.1 Stage L0 (2026-12-12, `cmake-build-debug` at `5a497a0`)

* Digests at HEAD (`tests/generation-output-digest.sh`), default and
  `--no-replacement-regions`: identical except `bolo_base`, which differs
  between the two modes as the regions design intends. Saved outside the
  repository; the digest set in Stage L2 adds pinball, Neptune and Bolo.dsk.
* D8 regression: `tests/generation-rom-boot.s` (ROM calls from a RAM routine
  reached by `CALL 768`, `--from-rom --preload`): `unsupported_entries=0`, no
  "unsupported ROM/I-O" message. Added to `run-tests.sh`.
* `--rom` region (LD8): `tests/generation-rom-region-test.sh`. Inference is on
  for `--rom`: one region `$030A-$0325` with 2 versions. It reports one
  unsupported entry, `$0300: block crosses replacement region boundary`,
  which is the mid-routine limit (regions plan 11.2, Gate 2 item 2). Interpreter
  parity for `--rom` input is not yet checked by this test.
* Fatal messages at HEAD: `pinball_{1,2,3}`: "generation 1 does not support
  writes to $C100-$FFFF (segment at $E000)"; `eos.json`: "generation 3 does not
  support writes to $C100-$FFFF (segment at $EF46)".
* Legacy `--language-card` defect reproduced with `tests/language-card.s` and
  its `CALL 768` recording: `case 0xd000` executes `LDA` (`/* $D000 LDA */
  s_a = update_nz(peek(0xd001))`) for both banks; bank 1's `LDX` is not
  generated.
* Pre-existing failures (unchanged by L0): `generation-local-multi-test.sh`
  (stale SHA-256), `site-control-flow` in the behavior test, and the a2mcp
  transcript reboot comparison. `run-tests.sh` stops at the first of these; the
  suite was also run with a scratch copy that continues past failures.

### 11.2 Stage L1 (2026-12-12)

* Replays before and after (`a2run --hash-frames`, identical frame hashes, LD5
  check): EOS 5000 frames with `decoded/eos/eos.keys`; RasterBlaster
  (`dsk/RasterBlasterNightMissionDavidsMidnightMagic.dsk`) 3000 frames; Neptune
  6000; Bolo.dsk 6000. All four are identical to HEAD, so no interpreter
  behaviour change was observed in these runs. The pinball set is one disk,
  not the three recordings; the other inputs are not replayed.
* Digests (`generation-output-digest.sh`, both modes): identical to HEAD.
* Unit tests (`language-card-generated-test`): switch rows and echoes, power-on
  write-enabled, write before any switch reaches bank 2 and high RAM, protected
  writes, two odd addresses, three reads, even between odd, HIGH shared,
  odd write then odd read, unrelated I/O and upper-memory accesses between odd
  accesses.
* Deviations from the plan text: the latched entry point is
  `io_restore_language_card_latched()`; the old `io_restore_language_card()`
  keeps its signature as a wrapper, because `decoded/eos/*.c` call it. The
  `a2host_api.h` named in the plan is `include/apple2tc/a2host.h`.
* The generated `io_restore_language_card_latched(..., prewrite)` call replaces
  the `prevIOAddr` argument; `RuntimeData` derives the latch from `prevIOAddr`
  for recordings without `prewrite`.
* `a2io-test` fails `and puts nothing on stderr` at HEAD as well (game-port
  sweep prints "Unsupported IO location" for `$C060`). Not caused by Stage L1.

### 11.3 Stage L2 (2026-12-12): checkpoint numbers

Collector: `DebugState6502` keys $D000-$FFFF by card physical index (Section
5.3), using the mapping before each instruction. Recordings use the new
collector with `--collect --from-rom --preload`; the pinball and EOS commands
are in the commit message and Section 10.1.

* **Pinball, not "the same recordings".** The `dsk/pinball_N.json` files are
  not reproducible: their parameters are unknown. They were re-recorded with
  `keysN.txt` (`1`, `2`, `3`), 6000 frames for 1 and 2, and 2000 to 6000 for 3.
  Scratch copies only.
* **Pinball 1**: 4 generations, no upper segment. Generator: 9 unsupported
  entries, all in main RAM (`$0090, $0311, $080A, ...`). Generates.
* **Pinball 2**: 4 generations, no upper segment. Generator: 7 unsupported
  entries, all in main RAM. Generates.
* **Pinball 3: checkpoint not met.** Two `bank2` segments at `$D800` (25 bytes)
  and `$D819` (61 bytes), from frame 2000 on. The code is a real card-RAM
  routine (`BIT $C083` twice, then a copy loop from `$D300` into `$0300`), not a
  collector artifact. HEAD (`da5aed5`) records the same two segments in the same
  recording. Generator: `FATAL: generation 2 does not support writes to
  $C100-$FFFF (segment at $D800)`. This is L3-L5 work, and the plan's assumption
  that pinball is data-only holds only for the older recordings.
  **Decision (2026-12-12): option (a), accept the checkpoint as partly met.**
  Not re-checked after L3; re-run pinball_3 when L4 starts.
* **The `$E000` artifact is gone.** HEAD's pinball_3 recording had a 3-byte
  `$E000` segment, equal to ROM. The new collector produces none, and the
  pinball pattern fixture (`tests/language-card-store-rom.py`) produces no
  segment. HEAD fails that fixture with `FATAL ... (segment at $E0F0)`.
* **EOS** (`eos.json` recollected, 5000 frames, `decoded/eos/eos.keys`): 7
  generations. Upper `UpperInstructions`: `high` 261, `rom` 166, `bank2` 21.
  Upper segments: `high` 37, `bank2` 4. `$D6E5` executes from `bank2` (the
  plan could not tell before). `$FCA8` has no generation segment (HEAD's
  generation 3 had 12 bytes there). The generator still stops, as expected
  until L3-L5: `FATAL: generation 3 does not support writes to $C100-$FFFF
  (segment at $EF46)`.
* **Digests** (both modes): identical to HEAD. **Frame hashes** (EOS, pinball 1
  disk, Neptune, Bolo.dsk): identical to HEAD, the collector does not change
  emulation.
* **Tests**: `tests/language-card-store-test.sh` (added to `run-tests.sh`):
  bank 1 and bank 2 at `$D000` are two `UpperInstructions` with different
  stores, and there is no CPU-keyed `InstructionVariants` entry at `$D000`;
  the pinball pattern gives no segment. The three known pre-existing failures
  are unchanged.
* `cpuemu` now links `a2io`. `Emu6502::languageCard()` returns the card (null
  for the bare emulator, so card-less collection is unchanged).



### 11.4 Stage L3 (2026-12-12): run-data and views

* **Done in L3**: parsing of `LanguageCardTracking`, `UpperInstructions`,
  `UpperInstructionVariants` and store-tagged segments with the LD4 rejection
  (`tools/apple2tc/RuntimeData.cpp`); the card projection (bank 1, bank 2,
  high: `0x4000` bytes, initial content from `LanguageCardStart`, `0xFF` at
  power-on) in `GenerationState.h`; representatives keyed on main and card
  bytes together, so card-only differences are distinct states; per-state card
  image (`Disas::languageCardImage()`); card segments skipped by the main-RAM
  validation and seeding.
* **Deviation (step 3)**: views are not yet separate `Disas` objects. The
  generator emits only ROM behaviour until L4, so a per-view decode would have
  no consumer. L3 materialises each state's card image and counts upper
  entries against it (`Disas::upperStoreCounts()`). Per-view `observedCode_`
  seeding moves to L4 with the store units that use it.
* **Report (step 4)**: `A2TC_VERBOSE=1 apple2tc --simple-c --generation-local-validity`
  prints per state the views (`ROM`, `+RAM1`, `+RAM2`, `+RAM2(high)`) and per
  store `entries`, `planned` (bytes equal the state's card image) and
  `romMismatch` (bytes differ from `LanguageCardStart.rom`).
* **EOS** (the L2 recollection, 5000 frames): generation now
  completes (rc 0). It stopped at `$EF46` before L3. 7 generations fold to 6
  representatives. Every state has views `ROM+RAM2`; there is no `RAM1` view.
  The upper-entry counts per state:

  | state (generation) | bank2 entries / planned | high entries / planned |
  | --- | --- | --- |
  | 0 (0) | 21 / 0 | 261 / 0 |
  | 1 (1) | 21 / 0 | 261 / 0 |
  | 2 (2) | 21 / 0 | 261 / 0 |
  | 3 (3) | 21 / 0 | 261 / 32 |
  | 4 (5) | 21 / 0 | 261 / 161 |
  | 5 (6) | 21 / 21 | 261 / 261 |

  `romMismatch` equals the entry count for `bank2` and `high` in every state.
  The ROM-only generator reports 166 `Unsupported local generation` entries;
  that count is the L4 target. In states 0-2 no bank 2 or
  high entry matches the state's card image. I have not yet confirmed the
  cause; L4 must check it before planning store units.
* **Digests** (both modes): identical to HEAD. Generation-state
  canonicalization unit test: new card-only case added and passing.
* **Test-suite fixes in L3** (both broke at L1/L2 and were not caught at
  the time, so this corrects the L2 note above):
  * `operand-observed` asserted an operand variant at `$D000`. Card-banked
    upper code is keyed by store now, so the test checks the two
    `UpperInstructions` entries instead.
  * `language-card-driver.c` / `language-card-ir-driver.c` checked
    `prev_io_addr` after the latched restore. The latch is now `prewrite`,
    checked directly. The fixture sets `prewrite=True` with `prevIOAddr=0xC081`.
* **Pre-existing failures** (unchanged by L3; checked against `da5aed5`):
  - multi-source generated-C SHA-256 (`generation-local-multi-test.sh`),
  - site-control-flow behaviour case,
  - a2mcp transcript reboot,
  - `seed-conflict` (`run-tests.sh` ~line 430-470): the fixture has no
    `Disk2Mounted`, and the uncovered case then dies with `generation output
    requires at least one recorded state` before the conflict is checked. The
    covered case also expects "Unseeded 2" where the code reports 1. Not fixed
    here.

### 11.5 Decisions and status (2026-12-12)

* **Gates.** G1 closed (regions plan 11.6). G2 waived (regions plan 11.6): the
  fix is documented, not implemented, and L4 proceeds.
* **Pinball_3.** Option (a), accepted as partly met. Re-check when L4 starts.
* **Decided.** LD1 (II+ model), LD2, LD3, LD4 (reject old recordings), LD5
  (accept the L1 behaviour change), LD8 (`--rom` inference stays on), and D7
  option (c) in the regions plan.
* **Deferred to L7 measurements.** LD6 (upper dispatch fail-open or
  fail-closed), LD7 (selector implementation).
* **Still open.** The LD6 sub-question to remove `--language-card` in L9. Regions
  plan 4.11 (fail-closed and accepted limits) and Phase 3/4 readiness.
* **Next.** Per plan Section 7.1, L4, L5 and L6 come after G1/G2. L7 (real
  workloads and measurements) follows L6, and Gate 4 review follows L7. L8 waits
  for follow-up Phase 3 (G6), and L9 waits for L7 and L8. L10 needs evidence
  (G4). So nothing past L3 can start until G2 is waived. (Superseded: G2 was
  waived the same day and L4-L7 are done.)

### 11.6 Stage L4 (2026-12-12): store-unit planning

* **Done in L4**: store views. `apple2tc.cpp` builds one `Disas` per store
  view (`BANK1`, `BANK2` including `HIGH`, and `ROM` only when the recording
  has ROM-store entries and the start ROM is not power-on). Each view has its
  own caches and is materialised with `Disas::materializeStoreView()`, which
  copies the store image into `$D000-$FFFF` and seeds observed code from the
  matching bytes only. Views print no diagnostics (`setQuietDiagnostics`) and
  do not apply code-at edges. `PrintSimpleC.cpp` gains `UnitSpec::storeUnit`
  (the legacy "variant byte at or above $C000" check applies only below
  `$D000` for store units) and plans store units for every `$D000+` entry with
  `planUnit()` over the views. Report line per store: `Store <name>: states=…
  bodies=… unsupported_entries=…`.
* **Results (EOS, `eos-l2.json` with code-at, generation mode)**: `bank2`
  states=6 bodies=105 unsupported=0. No ROM view was built: the committed
  `upperStoreCounts()` counted only BANK1, BANK2 and HIGH, so the `rom` line
  reported earlier in this section was not produced by this code. Corrected
  in the L5 work (see 11.7).
  No `BANK1` view (EOS has no bank-1 entries). `HIGH` is part of the `BANK2`
  view, not a separate unit. EOS C output is byte-identical to the L3 build.
* **Digests**: `tests/generation-output-digest.sh` default and
  `--no-replacement-regions` match the HEAD baseline exactly.
* **Tests**: `tests/run-tests.sh` shows only the known pre-existing failures:
  multi-source SHA-256 (stale), site-control-flow `patched` case, a2mcp
  transcript reboot, and seed-conflict (fails at the baseline fixture too; not
  fixed).
* **Pinball (corrected 2026-12-12, L5 work).** The result first recorded here
  (all three exit 0) is withdrawn. It came from a stale `build/` binary that
  predates the LD4 check, which is committed in L3. The current source rejects
  `decoded/pinball/pinball_{1,2,3}.json`: they have no `LanguageCardTracking`,
  and each has a `$E000` segment in main memory. A mapping-aware recollection of
  pinball 1 (`a2run --collect --from-rom --preload --frames=3000` with
  `decoded/pinball/pinball_1.keys` and the Raster Blaster disk) generates with
  `--simple-c --generation-local-validity`: 4 generations, 8 unsupported
  entries, no store units.
  Pinball 1, 2 and 3 were then re-collected with their own `.keys` files
  (`--frames=3000`) and replaced the repository recordings in `decoded/pinball/`
  (the LD4-rejected originals are not kept in the repository). With the current
  build, `--simple-c --generation-local-validity` on each one generates with no
  fatal error: pinball 1 unsupported 8; pinball 2 unsupported 7; pinball 3
  unsupported 194, with store units `rom` (725 bodies), `bank2` (11) and `high`
  (0), and a replacement region. Whether the generated pinball C runs under
  `a2host` is still open (L7).
* **Deviations from the L4 item list**:
  * Item 1: done.
  * Item 2 (store-local evidence function with unit tests): not done. Views
    make the evidence store-local by construction, but there is no dedicated
    function or unit test yet.
  * Item 3 (mapping split predicate in `splitVirtualBlock()` with per-mode unit
    tests): not done. The current split is unchanged.
  * Item 4 (move `$D000+` handling into the `ROM` unit): not done. The ROM
    store is planned, but the legacy upper handling still runs.
  * Item 5 (synthetic two-store unit test): not done.
  * Store planning is report-only. The emitted C is unchanged, because emission
    is L5.
  * "Done when" is met: planning runs for EOS and per-store unsupported counts
    are reported.
  * The items above are carried into L5, where the store functions exercise
    the split predicate and the ROM handling.

### 11.7 Stage L5 (2026-12-12): emission

* **Implemented.**
  * Runtime (`include/apple2tc/system-inc.h`, `a2host.h`, `lib/a2host/a2host.c`):
    `io_upper_read_store(addr)` returns the A2_LC_STORE a CPU read of addr reaches;
    `upper_read_store()` and `select_variant_upper()` (sites read with
    `ram_peek()`).
  * Emitter (`tools/apple2tc/PrintSimpleC.cpp`): one function per store unit
    (`store_rom`, `store_bank1`, `store_bank2`, `store_high`) planned from its
    views, with BANK1/BANK2 owning `$D000-$DFFF` and HIGH owning `$E000-$FFFF`
    from both bank views. `upper_dispatch()` selects the store for s_pc; an
    unplanned store fails closed ("Unrecorded language-card mapping"). The
    common unit owns main memory only once a RAM store unit exists. The
    `run_emulated()` default dispatches `s_pc >= $D000`. The summary gains
    `lc_stores=N`.
  * Mapping split (plan 5.5), done inside the emitter instead of
    `splitVirtualBlock()`: after an instruction that may access `$C080-$C08F`
    (`mayAccessLanguageCardSwitch`), if the next instruction is no longer in
    this store, the block exits and gives back the remaining cycles. Each store
    function checks the mapping at every block start, so calls and returns
    re-dispatch too. This is a deliberate simplification of plan 5.5/5.7 (no
    `recheck` flag, one mapping read per block); L7 measures whether it matters.
  * Interrupt vector: BRK reads `$FFFE` through the mapping whenever a store
    unit exists (`Disas::setStoreUnits()`), as plan 5.5 requires.
  * ROM view: built for power-on starts too, with the bytes the generated init
    loads (`printMemoryDefinitions` rule). `upperStoreCounts()` now counts ROM
    entries (the committed code did not, so no ROM view was ever built; see the
    correction in 11.6).
  * Operand variants: `UpperInstructionVariants` are used. A variant entry's
    view matches on its opcode only, and its instruction is dynamic in the
    store unit (`extraDynamicOperands`), so the operand is read at run time.
    This is part of L4 item 2, which 11.6 listed as not done.
* **Verified.**
  * `tests/generation-output-digest.sh` default and `--no-replacement-regions`
    match the HEAD baseline (inputs without RAM views unchanged).
  * `tests/run-tests.sh`: only the pre-existing failures (multi-source SHA-256,
    site-control-flow `patched`, a2mcp transcript reboot, seed-conflict).
  * EOS (`eos-l2.json`, code-at, generation mode): `rom` states=6 bodies=64
    unsupported=0; `bank2` states=6 bodies=6; `high` states=6 bodies=99; all
    unsupported 0. Summary `lc_stores=3`. Generated C passes `cc -fsyntax-only`.
    The main-RAM unsupported count (61) is unchanged from L4.
  * `language-card.s` fixture, mapping-aware recording from `a2run`
    (`--from-rom`), generated with `--generation-local-validity` (no
    `--language-card`) and started at `$0300`. The bank-2 and bank-1 routines,
    the HIGH call and the BRK vector all run. At the BRK, `$0200-$0203` and
    `$0205` match the interpreter snapshot (`a2run --snapshot-at=0399`).
    `$0204` and `$0206-$0208` differ because they are unrecorded start RAM, which
    the fixture never reads.
* **Counters (L5 items 4 and 5, done).**
  * Generated code (`emitLanguageCardCounters`, only when a store unit exists):
    `lc_counters(uint64_t out[6])` returns `upper_dispatches` (entries through
    `upper_dispatch()`), `upper_rechecks` (mapping reads in a store function: one per
    block start plus one per mapping split), `upper_recheck_exits` (reads that found
    another store), `upper_cycles` (cycles spent inside store functions, from the
    `s_remaining_cycles` difference), and the two a2io counters below.
    Deviation: the decompiler's `A2TC_TIMING` lines are emitter-side only, so the
    runtime counters are read through `lc_counters()` (the driver prints them), not
    printed by the generated program.
  * a2io (always on, `a2_language_card_t`): `switch_accesses` counts `$C08x`
    accesses; `mapping_changes` counts accesses that changed the read source, bank or
    write enable. Read through `io_lc_counters()`, so the interpreter and generated
    code report the same fields.
  * Measured (harness fixtures, from the generated driver): `lc-high-shared`
    dispatches 2, rechecks 2, exits 0, upper cycles 16, switch accesses 4, mapping
    changes 2. `lc-latch` dispatches 2, rechecks 5, exits 0, upper cycles 20, switch
    accesses 7, mapping changes 5. These are the counts the plan's 5.7 steady-state
    question needs, but they come from tiny fixtures. Real measurements are L7.
* **Still open (L4 items 2, 3 and 5, deferred by 11.6).**
  * Store-local evidence unit tests (L4 item 2) and the synthetic two-store test
    (L4 item 5): not written.
  * The mapping split as a `splitVirtualBlock()` predicate (L4 item 3): not done.
    The emitter performs the split (above), which is the deviation recorded earlier.
* **L6 fixtures (done in this stage).** `tests/language-card-behavior-test.py` runs
  eight cases, each compared with the interpreter: `lc-two-banks`,
  `lc-rom-write-ram`, `lc-high-shared`, `lc-protect`, `lc-trampoline`,
  `lc-selfmod`, `lc-vector`, `lc-latch`. All pass. The harness is wired into
  `tests/run-tests.sh`. Fail-closed cases are in Stage L6, not here.
* **Open decisions.** `--language-card` is rejected with generation output, so
  the store path runs without it. The legacy `language-card.json` tests still
  use the old path. The repository pinball recordings are rejected under LD4, so
  pinball 1 was re-collected in scratch (11.6). Whether to replace the
  repository recordings is the user's decision.

### 11.8 Stage L6 (2026-12-12): fixtures and fail-closed tests

* **Fixtures.** `tests/language-card-behavior-test.py` (with
  `tests/language-card-behavior-driver.c`) runs eight cases, each compared with the
  interpreter at a stop PC: `lc-two-banks` (the legacy defect, Section 3.5, is absent:
  X and memory match), `lc-rom-write-ram`, `lc-high-shared`, `lc-protect`,
  `lc-trampoline` (RAM code switches to ROM, then the next PC is read from ROM; and a
  bank 1 routine switches to bank 2 and continues there), `lc-selfmod`, `lc-vector`
  (BRK through a card-RAM vector), `lc-latch`. All pass. Each case that expects store
  units also checks that the counters count (`upper_dispatches` and `switch_accesses`
  are nonzero).
  The reverse trampoline that Section 7 L6 item 5 names cannot come from ROM code,
  because ROM never touches `$C08x`; the bank-1-to-bank-2 switch is its substitute.
* **Fail-closed tests.** `tests/language-card-fail-test.sh`, with
  `tests/language-card-fail-driver.c` and `tests/lc-bank2-only.s`:
  * An old recording (no `LanguageCardTracking`, no `LanguageCardStart`, no upper
    instruction data, no store tags) with an upper generation segment is refused:
    "no LanguageCardTracking: re-record".
  * Two sources whose `LanguageCardStart` differ in one byte are refused: "Incompatible
    run-data machine mapping" (the existing check in `validateRunDataStartup`).
  * Runtime, through the generated program: switching to bank 1 and running `$D000`,
    where no BANK1 store was recorded, stops with "Unrecorded language-card mapping at
    $D000". Running `$D7F0` under bank 2, which no recording reached, stops with
    "Unrecorded code in language-card store bank2 at $D7F0". Both exit with status 1.
  * Determinism: the same two sources in both argument orders give identical output.
    The fixture generation with two sources uses the full and a 40-cycle-limited
    recording of `language-card.s`.
* **Wired in.** Both harnesses run from `tests/run-tests.sh`, after the generation-local
  behaviour test.
* **Full suite.** Only the pre-existing failures remain: multi-source generated-C
  SHA-256, `site-control-flow` (`patched`), a2mcp transcript reboot, and the seed-conflict
  checks that use `--language-card`.
* **Not done.** L4 items 2 and 5 (store-local evidence unit tests and the synthetic
  two-store test) are still not written. Item 3 (a `splitVirtualBlock()` predicate
  with per-mode tests) is still not done; the emitter's split is the recorded
  deviation. Source-order determinism is tested for one fixture pair only. Stage L7
  measurements come next.

### 11.9 Stage L7 (2026-12-12): real workloads and measurements

Measured with `cmake-build-release` (release build of the working tree at 5dc65a6 plus
L6 tests). Scratch files are under the session scratch directory and are not committed.
The EOS and pinball recordings are fresh mapping-aware collections (not committed).

**Item 1: EOS.** Recording: `a2run --collect --from-rom --preload --frames=5000` with the
README disks and `decoded/eos/eos.keys` (7 generations, 224 code segments, 41 with a
card store). Generation summary: `sources=1 generations=7 representatives=6
variable_sites=279 bodies=1467 keyed_entries=37 unsupported_entries=61
replacement_regions=1 region_versions=2 lc_stores=3`.

* Unsupported entries: 61, none in upper memory. 53 are in region version 0 and 8 in the
  common unit. By reason: 24 "introduced block is not stable across states", 20
  "unrecorded entry opcode variation", 17 "site bytes do not distinguish bodies".
* By store: `rom` states=6 bodies=64 unsupported=0; `bank2` states=6 bodies=6
  unsupported=0; `high` states=6 bodies=99 unsupported=0. No `bank1` store (no bank 1
  code was executed).
* Replay (headless generated binary, 5000 frames requested): stops after 167 completed
  frames at PC `$09C8`, "Unsupported local generation at $09C8" (region version 0).
* Frame hashes: the first hash differs at frame 0 (`0 0 41c0...` interpreter,
  `0 0 2f61...` generated). Parity fails from the first frame; full frame-hash parity
  needs G3.
* State at the stop (interpreter stopped at its first hit of `$09C8`, frame index 167,
  verified by bisection on `--frames`): registers equal (`pc a x y sp status`). Card-visible
  memory `$D000-$FFFF`: no differing bytes. Main RAM: 4490 bytes differ (3479 in
  `$6000-$CFFF`, 947 in HGR page 2 `$4000-$5FFF`, 62 in `$0C00-$1FFF`, 2 in text page 1).
  The generated program has code bytes in `$94A2-$9651` and others that the interpreter
  still holds as `$FF` at that frame. The recording writes those bytes first in
  generation 5, so the generated program's start RAM is seeded with bytes the
  interpreter has not loaded yet. Not diagnosed further; it is not a card-store
  difference.
* Generation cost: 0.06 s, peak RSS 21.7 MB, source 552,807 bytes, `cc -O2` 7.2 s (see
  item 4 for the comparison with the pre-L5 build).

**Item 2: pinball 1-3.** Recordings `decoded/pinball/pinball_N.json` (committed in
75f70c0), keys as committed, disk `dsk/RasterBlasterNightMissionDavidsMidnightMagic.dsk`,
3000 frames. All three stop early, with registers equal to the interpreter at the stop
and no differing bytes in `$D000-$FFFF`.

| run | unsupported | store units | stop frame | stop | differing RAM bytes |
| --- | --- | --- | --- | --- | --- |
| pinball 1 | 8 | none | 114 | `$080A` unsupported (main) | 5814 |
| pinball 2 | 7 | none | 114 | `$081C` unsupported (main) | 5150 |
| pinball 3 | 194 | rom, bank2, high | 139 | `$B700` "Unknown replacement region contents" | 4825 |

Generation: pinball 1 0.05 s, 16.9 MB RSS; pinball 3 0.07 s, 24.8 MB RSS, `cc -O2` about
12 s. The DOS 3.3 card-RAM program for item 4 is taken to be pinball 3, which has bank 2
and HIGH store units from executed card code. Neptune and Bolo disk recordings execute
upper ROM code but no card-RAM store segments, so they do not meet that requirement.

**Item 3: no-change set.** Built the pre-L5 commit `75f70c0` from `git archive` in
scratch and compared generation output (sha256 of stdout) with the working tree:
* `tests/generation-output-digest.sh` default and `--no-replacement-regions`: identical
  for both builds, all fixtures and the Robotron and Bolo inputs.
* Neptune (`dsk/Neptune.dsk`, 6000-frame disk-boot collection with the plan's stub) and
  Bolo (`dsk/Bolo.dsk`, same procedure): identical output for both builds.

**Item 4: measurements.**

*Generation and compile (EOS, with and without store units).* The "without" build is
the pre-L5 commit `75f70c0` (store planning, no emission). Measured on the same
recording and inputs:

| build | time | peak RSS | source bytes | unsupported entries | store units |
| --- | --- | --- | --- | --- | --- |
| without (75f70c0) | 0.04 s | 16.8 MB | 530,959 | 166 | none |
| with (current) | 0.06 s | 21.7 MB | 552,807 | 61 | rom, bank2, high |

Store units add about 22 KB of source, about 5 MB of generator RSS, and 0.02 s. They
make 105 upper-memory entries supported (166 down to 61, all remaining 61 in main
memory). The generated EOS compiles with `cc -O2` in 7.2 s. Without store units
the upper code cannot run, so no replay comparison is possible for that build.

*Counters per frame (store-unit programs).* From the dump build (`lc_counters()` at exit):

| run | frames | upper_dispatches | upper_rechecks | upper_recheck_exits | upper_cycles | switch_accesses | mapping_changes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| EOS | 167 | 183 | 341,991 | 83 | 1,724,715 | 0 | 0 |
| pinball 3 | 139 | 186 | 342,008 | 86 | 1,724,894 | 0 | 0 |

Ratios: `upper_cycles / mapping_changes` and `upper_dispatches / mapping_changes` are
undefined because no card switch ran in either window. `upper_recheck_exits /
upper_rechecks` is 0.024% (EOS) and 0.025% (pinball 3). The recheck counts are about
2,050 per frame, and the cycle counts are nearly identical in both runs. That suggests a
common tight loop in upper memory, most likely a ROM wait loop. This is a hypothesis; the
counters are not split by store.

*Upper dispatch cost against replay time.* Dispatches are 183 and cost nothing
measurable. The rechecks are the cost. A microbenchmark of `io_upper_read_store()` on
the generated EOS object gives 6.0 ns per call (342,008 calls: 2.05 ms). EOS replay to
the stop: median 5.29 ms over 20 runs (process start included). The per-call estimate
is therefore about 39% of the replay, well above the 5% threshold in item 4. This is an
upper bound: the benchmark loop overhead and the function-call cost are included.

*LD7 and Section 5.11 evaluation.*
* The counters show the assumption in Section 5.7 holds for these windows: switches are
  rare (zero mapping changes) and the recheck exits are a tiny fraction of rechecks. So
  the conservative rechecks are the overhead to remove first. Switch-site
  specialisation (5.11) would not help here: the time is spent at block starts where
  no switch happened.
* LD7 (inline `upper_read_store()` as a field read) reduces the per-call cost, which is
  currently a non-inlined host call plus a mapping copy plus the a2io function. It is
  cheap and changes no output. Its gain is not measured yet.
* The better cut is in the generator: the store loop re-reads the mapping at each block
  start. That is needed only when the block before it could have switched, that is when
  its last instruction may access `$C08x`. The split check already covers switches inside
  a block. Skipping the block-start read after a block that cannot switch is sound
  (LD2: only `$C08x` accesses change the mapping). It removes most of the 342,008 reads
  here, and it does not change the output for inputs with no store units (digests
  unchanged). This is a design change, so it is for the Gate 4 decision, not done in L7.

**Item 5: README.** Done later in `111ece1`. The text below is the original note. Not done. `decoded/eos/README.md` has uncommitted changes from the
user (the generate and run sections are being rewritten), so an edit here would be mixed
into their work. Proposed text for the user to apply: generate EOS with
`apple2tc --simple-c --generation-local-validity --code-at=eos_code_at.txt
--run-data=eos.json <b33>`, with `eos.json` recorded by the `a2run --collect --from-rom
--preload --frames=5000 --key-file=eos.keys` command already in the README. Keep the
`--language-card` instructions until L9.

**Gate 4 review items.**
1. Fidelity: the card-visible `$D000-$FFFF` state matches at the first stop for EOS and
   pinball 3. Main RAM does not match, because the generated program seeds bytes that
   the interpreter has not yet loaded at that frame (EOS) and frame 0 hashes differ.
   Full parity needs G3.
2. Costs: recheck overhead is about 39% of the short EOS replay, from the loop-start
   rechecks. Options (not implemented; decide at the review of the commits so far):
   * **Option 1, LD7: inline the selector.** Make `upper_read_store()` a field read
     of the card state (inline in `system-inc.h`, via an `io_language_card()`
     accessor) instead of a call into a2host plus a mapping copy plus the a2io
     function. Changes no output, so the digests stay the same. Cost: a second
     copy of the selector logic to keep in step with `a2_lc_read_store()`, unless
     the field read is generated from the same a2io function. Gain not measured;
     the 6 ns per call measured here is the upper bound for this path.
   * **Option 2: skip block-start rechecks that cannot be needed.** The store loop
     re-reads the mapping at every block start. A block start needs the read only
     when the block before it, in the same store loop, could have changed the
     mapping: its last instruction may access `$C08x` (indexed, indirect, or a
     dynamic operand), or it calls or returns. Blocks that end without such an
     instruction (for example a ROM wait loop) skip the read. Entries from main
     RAM and from other stores keep the read in `run_emulated()`'s dispatch. This
     is sound because only `$C08x` accesses change the mapping (LD2), and the split
     check covers switches inside a block. It removes most of the 342,008 reads
     here and changes the generated code for inputs with store units, but not the
     digests for inputs without them. Cost: a generator change, plus a fixture that
     switches as the last instruction of a block, to test the boundary.
   The counters favour option 2: switches are rare here, so the reads are the cost.
   The user leans towards option 2.
3. Accepted limits: upper code after the stop is unmeasured, because every replay stops
   early (unsupported entries and an unknown replacement region).
4. LD decisions: LD7 needs the decision above. L8 and L9 are unchanged.

### 11.10 Code review of L0-L7 and Gate 4 (2026-12-12)

A review of `da5aed5^..f3a4a94` against this plan measured the Gate 4 options
directly instead of from the L7 microbenchmark. Release build, EOS replay with
`decoded/eos/eos.keys` and the README disks, which stops at frame 167 (`$09C8`),
median of 40 runs, process start included:

| generated program | replay | frame hashes |
| --- | --- | --- |
| `f3a4a94` (call into a2host per block start) | 5.46 ms | reference |
| block-start read removed (timing experiment only) | 4.04 ms | identical |
| inline field read only (option 1) | 4.04 ms | identical |
| **Gate 4 change below** (option 1 + one read per block) | **4.06 ms** | identical |

So the recheck cost about 26% of replay time, not the 39% upper bound in 11.9.
Option 1 alone removes all of it in this window, and option 2 gains nothing
measurable on top. The interpreter is unchanged by L1: `a2run` EOS 5000 frames
takes 0.19 s at `5a497a0` and at `f3a4a94`, with identical hashes.

**Gate 4 decision: option 1, implemented.**

* `a2_language_card_mapping()`, `a2_lc_read_store()` and `a2_lc_write_store()`
  are `static inline` in `a2io.h`. They are still the one definition shared by
  the interpreter, the collector, `apple2tc` and generated programs (rule 2),
  so there is no second copy of the selector to keep in step.
* `io_upper_read_store()` is replaced by the accessor the plan named,
  `io_language_card()` (`a2host.h`). `system-inc.h` fetches the card pointer
  once and `upper_read_store()` calls the inline a2io selector.
* Store functions read the mapping once per block, **after** the block, instead
  of before it. Invariant at the top of the loop: the mapping selects this store
  for `s_pc`. `upper_dispatch()` establishes it on entry and the end-of-block
  read keeps it. So entry no longer reads the mapping twice, and `default`
  no longer reads it a third time: it fails closed directly ("Unrecorded code
  in language-card store ..."). A mapping-split exit now returns from the store
  function directly. `upper_rechecks` counts the end-of-block and split reads.
* Option 2 (skip reads after blocks that cannot switch) is not done. Re-evaluate
  it with longer replays (task T9).

Verified: the L6 behaviour cases (8), the fail-closed and determinism tests (5),
`language-card-store-test.sh` and `language-card-generated-test` pass.
`generation-output-digest.sh` in both modes is identical to the L0 baseline
digests. EOS generates the same summary line, and its generated program stops at
the same frame and PC with identical frame hashes. `run-tests.sh` stops at the
known multi-source SHA-256 failure. A scratch copy that continues past failures
shows the other known failures: `site-control-flow` (`patched`), and the a2mcp
transcripts. All the transcript diffs are "Unsupported IO location read" lines
on stderr; normally the suite stops at the first, `reboot`. No language-card,
region or generation test fails.

Other review findings are tasks in Section 12.

### 11.11 Review tasks T1-T4 (2026-12-12)

* **T1 done.** `apple2tc.cpp` decides `needRamViews` once, from the sources'
  `UpperInstructions` (bank1, bank2 or high), and builds no store views at all
  otherwise, ROM view included. The HIGH unit gets one view per representative
  (the BANK2 view if any, else BANK1), passed through the view map under the
  `HIGH` key. Output (sha256) is identical to the pre-change build for the
  digest set, Neptune, Bolo.dsk, pinball 1-3 and EOS. Generation, peak RSS
  (release): Neptune 0.02 s / 12.3 MB to 0.01 s / 8.8 MB; pinball 1 0.04 s /
  16.7 MB to 0.03 s / 11.9 MB; pinball 2 16.4 MB to 12.1 MB; EOS 21.7 MB to
  19.4 MB (one HIGH view per representative); pinball 3 unchanged (it needs its
  views). Fixture `lc-all-stores`
  (code from bank 1, bank 2 and HIGH) checks that the HIGH unit's `states=`
  equals the representative count (the harness now runs with `A2TC_VERBOSE=1`
  and checks this for every case).
* **T2 done.** `storeUnitEvidence()`: each store unit plans from its own
  evidence (that store's `UpperInstructions`, `UpperInstructionVariants`
  opcodes, store-tagged segments and the opcodes of its own views). Views no
  longer write into `streamedOpcodeEvidence`. The common unit drops upper PCs
  from its evidence when store units exist. `RuntimeData` now keeps the variant
  opcode sets (`upperVariantOpcodes`). Checks in `language-card-behavior-test.py`:
  `lc-two-banks`, `lc-rom-write-ram`, `lc-trampoline` and `lc-all-stores` (the
  same PC with different opcodes in two stores) must not emit
  `select_variant_upper(`.
* **T3 done, and it found two defects that made generated code silently wrong.**
  The `lc-selfmod-opcode` fixture (HIGH `LDA #$11 / RTS`, then `LDX #$22 / RTS`
  at the same PC) generated `LDA` unconditionally and never ran the `LDX`:
  1. A store view accepted code only where the first observation's bytes matched,
     so the state holding the other opcode could not decode it, and the planner saw
     one body. `materializeStoreView()` now decodes whichever recorded opcode
     (first or `UpperInstructionVariants`) the view holds, from the view's bytes.
  2. `variableSites()` ignored every address at or above `$C000`, so a store unit
     had no site for an opcode that changes. It now includes `$D000-$FFFF` for store
     units.
  3. Found on the way: `Disas::run()` auto-loads the built-in ROM over a view's
     `memory_` at `$D000+`, so `peek()` on a view returned ROM bytes in the site
     tables. `restoreStoreViewImage()` puts the view image back after `run()`.
  Fixture result: `select_variant_upper()` is emitted and the replay matches the
  interpreter (A, X, memory).
* **T4 done.** Store units now get the fixed-entry-opcode check (previously
  excluded by `entry >= 0xC000`), except the ROM unit, which is immutable. It
  reads `ram_peek()`. Fixture `lc-selfmod-tail` (entry opcode fixed, a later
  opcode changes) checks the generated C for `ram_peek(0xe310)` and the replay
  against the interpreter.
* Digests (both modes) and the Neptune, Bolo.dsk, pinball 1-3 and EOS outputs
  are identical to the build before T1. `run-tests.sh` shows only the known
  failures (multi-source SHA-256, site-control-flow, a2mcp reboot).

### 11.12 Review task T5 (2026-12-12)

* **T5 done.** The predicate is `variant_plan::mayAccessLanguageCardSwitch()` in
  `VariantPlan.h` (pure, unit-tested in `variant-plan-test.cpp`). A dynamic
  operand now counts only for modes that address memory through an operand
  (absolute, indexed absolute, `JMP (ptr)`). Immediate, implied, accumulator,
  relative and zero-page modes never split. `JMP` and `JSR` absolute transfer
  control without reading their operand, so they do not split. `JMP (ptr)` splits
  only when its pointer bytes are in `$C080-$C08F`; `(zp,X)` and `(zp),Y` always
  split. The tests cover each mode, the boundary 255 bytes below `$C080` (split)
  and 256 below (no split), and the last switch `$C08F`.
* **Where it lives.** The split itself stays in the emitter (a block exit that
  gives back the remaining cycles), not in `splitVirtualBlock()`. A virtual block
  is planned and shared across states; the split depends on the mapping at run
  time, not on the bytes, so it is not part of the body key. Moving it would
  change body identity for no gain. Only the predicate moved out of the emitter.
* Digests, EOS, pinball and Neptune output are unchanged.

### 11.13 Review task T6 (2026-12-12)

* **T6 done.** `RuntimeData::load()` refuses a recording without
  `LanguageCardTracking` when a first instruction at `$D000+` differs from
  `LanguageCardStart.rom` (checked when the start state is not power-on): the
  LD4 message "re-record with a mapping-aware a2run". Case added to
  `language-card-fail-test.sh` (a copy of a tracked recording with the marker
  and upper evidence removed, and one upper first instruction altered). Digests
  and the Neptune, Bolo.dsk, pinball and EOS outputs are unchanged, so no
  existing recording trips the check.

### 11.14 Review tasks T7 and T8 (2026-12-12)

* **T7 done.**
  * `generation-rom-region-test.sh` now compares `--rom` output with the
    interpreter. The generated program cannot pass its known unsupported entry
    at `$0300`, so it is compared where it stops: the first time PC reaches
    `$0300`. Registers and `$0200-$03FF` (the copied routine A) are equal to
    `a2run --snapshot-at=0300`. The test reuses `language-card-behavior-driver.c`.
  * `language-card-store-test.sh`: a BRK whose vector is in HIGH records the
    handler at `$E400` under `high` (and its segments are `high`-tagged); writes
    to `$D000` after `$C080` (protected) leave one bank 2 `UpperInstructions`
    entry with the original bytes, no variant and no segment with the dropped
    bytes.
* **T8 done.** Built `da5aed5^` (the L0 baseline) in scratch and generated the
  Neptune.dsk and Bolo.dsk recordings (6000 frames, the plan's stub) with it and
  with the current tree. The output sha256 is identical for both (Neptune
  `ca567342...`, Bolo `ad9a1819...`), so L1-L4 and the review tasks change
  nothing for ROM-only disk boots.

### 11.15 Review task T10 and what is blocked (2026-12-12)

* **T10 done.** 5.6 shows the generated shape as implemented (mapping read at the
  end of each block, no `recheck` flag). 5.7 and L5 item 5 say the counters are
  read through `lc_counters()` and that this is final. G5 is closed on that basis.
* **T9 not started: it needs longer replays than exist.** The measurement is
  meaningful only past the EOS `$09C8` stop and for pinball play, which need the
  G3 parity harness or G4 key-driven recordings (11.9, Gate 4 item 3). Without them
  the counters would measure the same one-loop window again. LD6 (route ROM-only
  programs through `upper_dispatch()`) is decided by the same measurement: it
  changes every output with upper code, so it is not taken without numbers.
* **L8, L9** wait for follow-up Phase 3 (G6: IR-C consuming `UnitSpec`/`UnitPlan`).
  **L10** waits for a recording with a replacement of 58 or more executed bytes
  in one card store (none known; G4).
* **LD6, second question** (remove `--language-card` in L9, or keep a
  deprecated option) is still the user's: nothing in L9 can start before L8.

## 12. Outstanding tasks (from the 2026-12-12 review)

Each task names the plan item it closes, the change, and how to check it. Rules
in Section 6 apply. In particular, digests must stay identical for inputs
without RAM views.

### T1. (done, 11.11) Generation cost: views that are built and not used (performance point 4)

*Problem.*
* `apple2tc.cpp` builds store views inside the per-representative loop. A ROM
  view is built whenever the recording has ROM-store entries and a
  `LanguageCardStart`. Store units are emitted only when a BANK1 or BANK2 view
  exists (`emitStores` in `SimpleCGenerationPlan::emitKeyed`). So every
  ROM-only disk boot (Neptune, Bolo.dsk, pinball 1 and 2) builds a ROM view per
  representative and discards it. Each view runs `Disas::run()` over the whole
  image, not just upper memory, plus `compactGenerationBlocks()`.
* Those discarded views also add their blocks to the shared
  `streamedOpcodeEvidence`. That is evidence the common unit reads (see T2).
* The HIGH unit's states are the BANK1 views followed by the BANK2 views. When
  both banks have views, every representative appears twice with identical
  `$E000-$FFFF` and main RAM. Plan 5.5 says to deduplicate HIGH by content.

*Proposed fix.*
1. Decide the view set once, before the representative loop, from the run-data
   of all sources: `needRamViews` = any source has `UpperInstructions` in
   `bank1`, `bank2` or `high`. This is exactly the condition under which
   `emitStores` becomes true. Use `RuntimeData::upperFirstInstructions`
   directly; it does not need a materialized state, so `upperStoreCounts()`
   stays a verbose-only report.
2. If `needRamViews` is false, build no views at all, including ROM. If it is
   true, build the views as today: RAM views per the 5.4 rule, plus ROM when
   ROM-store entries exist.
3. HIGH unit states: one view per representative. Take the BANK2 view if there
   is one, else the BANK1 view. Two views of the same representative have equal
   main RAM and equal `HIGH`, so dropping one cannot change what is planned for
   `$E000-$FFFF`. Deduplicating across representatives by `HIGH` content alone
   is not proposed: the introduced-block and base checks are per state, so it
   needs its own analysis. Do it only if measurements call for it.
4. Optional, only if measured to matter after 1-3: trace a view from upper-memory
   roots only. Today `run()` also re-disassembles main RAM in every view.

*Check.*
* Digests in both modes are identical to the L0 baseline.
* Generated output (sha256 of stdout) for Neptune, Bolo.dsk and pinball 1-3 is
  identical before and after. This includes the `streamedOpcodeEvidence` effect
  in item 1. If it differs, the difference is the T2 contamination; record it
  and fix it with T2.
* Report generation time and peak RSS before and after for pinball 1 (ROM-only)
  and EOS (BANK2 only, so expect no change).
* Add a fixture with code executed from both BANK1 and BANK2 and from HIGH. Check
  that the HIGH unit reports `states=` equal to the representative count, not
  twice it.

### T2. (done, 11.11) Store-local opcode evidence (plan 5.5 "unit-local evidence"; L4 item 2)

*Problem.* 11.6 says the evidence is store-local "by construction". It is not.
`planUnit()` calls `variant_plan::collectOpcodeEvidence()` with
`context.streamedOpcodeEvidence`. That map is keyed by CPU address and is
filled by the main states and by every store view (`apple2tc.cpp`,
`compactGenerationBlocks(&streamedOpcodeEvidence)`). The function also merges
`RuntimeData::firstInstructions` (CPU-keyed, includes upper PCs from whichever
store ran first) and the bytes of every generation segment, whatever its
store. A PC where ROM and HIGH hold different opcodes is therefore "changed"
in both units. That can create spurious site tables, or "site bytes do not
distinguish bodies", in store units. No current recording or fixture triggers
it, because EOS has no `UpperInstructionVariants`.

*Fix.*
1. Give each store view its own evidence map, keyed by store, and stop views
   writing into the shared `streamedOpcodeEvidence`.
2. Add a store evidence function, the analogue of
   `collectRegionOpcodeEvidence()`. Its inputs are the views' own blocks, the
   store's `UpperInstructions` and `UpperInstructionVariants`, and the
   segments tagged with that store (HIGH for the HIGH unit). Pass the result as
   `UnitSpec::evidence` for store units.
3. Exclude upper PCs (`>= $D000`) from the common unit's evidence when a
   `LanguageCardTracking` recording is planned with store units.

*Check.* A unit test (L4 item 5) builds a synthetic two-store plan: one PC with
different opcodes in BANK1 and BANK2, and one PC with different opcodes in ROM
and HIGH. Each unit plans one body per PC and no site table. Digests are
unchanged.

### T3. (done, 11.11) Fixture for `select_variant_upper()` (L6 case 6 as intended)

*Problem.* `lc-selfmod` changes only an operand, which becomes a dynamic operand
read. So no fixture or real recording emits `select_variant_upper()` or a
store-unit site table. EOS `$EF46`, the case it stands in for, changes opcodes.

*Fix.* Add `lc-selfmod-opcode`: a HIGH routine whose opcode changes between
two calls, for example `LDA #$11 / RTS` then `LDX #$22 / RTS` at the same PC,
written while RAM is write-enabled. Add it to
`language-card-behavior-test.py` with a check that the generated C contains
`select_variant_upper(`, and compare with the interpreter (A, X, memory).

### T4. (done, 11.11) Fixed-entry opcode check in store units reads `s_ram`

*Problem.* `emitUnitCases()` emits `if (s_ram[0x%04x] != 0x%02x)` for
`fixedEntryOpcodes` in front of a variant switch. In a store unit the entry is
at or above `$D000`. Card bytes are not in `s_ram`: writes to `$D000+` go to
a2io through `io_poke`. So the check compares against stale bytes. It is
latent until T3 produces a store-unit site table with a fixed entry opcode.

*Fix.* When `hooks.storeUnit`, emit `ram_peek(0x%04x)`, which reads the mapped
store. Cover it with the T3 fixture, or with a variant of it whose entry opcode
is fixed and whose later bytes change.

### T5. (done, 11.12) Precise mapping-split predicate (L4 item 3)

*Problem.* `mayAccessLanguageCardSwitch()` returns true for any instruction
with a dynamic operand, whatever its addressing mode. Immediate, implied,
accumulator and relative modes never access memory. JSR and JMP absolute
transfer control without a data access. In `lc-rom-write-ram`, `LDX #imm` at
`$FF58` in `store_high` gets a split check it cannot need. Each one costs a
mapping read and a branch. If option 2 (T9) is adopted, this predicate decides
when reads are skipped, so precision matters more.

*Fix.*
1. Apply the dynamic-operand rule only to modes that address memory: `Abs`,
   `Abs_X`, `Abs_Y`, `Ind`, `X_Ind`, `Ind_Y`. Zero-page modes cannot reach
   `$C08x`.
2. Move the predicate next to the suffix-site rule in `splitVirtualBlock()`, as
   L4 item 3 asked, or record why it stays in the emitter.
3. Add unit tests for each mode in plan 5.5: absolute in range and out of
   range; indexed base 255 bytes below `$C08F` and one byte further down;
   indirect; dynamic operand in immediate (no split) and in absolute (split).

### T6. (done, 11.13) LD4 for old recordings with non-ROM upper execution and no segment

*Problem.* `RuntimeData::load()` refuses a recording without
`LanguageCardTracking` only when it has upper segments. A recording whose card
RAM code was loaded before collection started has no segment. Its upper
`FirstInstructions` differ from `LanguageCardStart.rom`, and it is not refused
with the LD4 message. It still fails closed, as `observed code byte mismatch`
entries, so this is about the message only.

*Fix.* Without the marker, if any `FirstInstructions` entry at `$D000+`
differs from `LanguageCardStart.rom` (when not power-on), refuse with the LD4
"re-record with a mapping-aware a2run" message. Add the case to
`language-card-fail-test.sh`.

### T7. (done, 11.14) Missing tests from L0 and L2

* L0 item 3: `generation-rom-region-test.sh` does not check interpreter parity
  for `--rom` input (11.1). Add a stop-PC comparison of registers and the region
  bytes against `a2run --snapshot-at`, in the style of
  `language-card-behavior-test.py`.
* L2 item 5: `language-card-store-test.sh` has no IRQ/BRK vector store case and
  no write-protected case. Add both: a BRK whose vector is in HIGH must record
  the handler under `high`; writes to `$D000` after `$C080` (protected) must
  produce no segment and no `UpperInstructions` change.

### T8. (done, 11.14) L7 item 3 against the L0 baseline

11.9 compared Neptune and Bolo.dsk output with `75f70c0` (after L4), not with
the L0 baseline, so changes from L1-L4 on those inputs are not covered. Rebuild
`da5aed5^` in scratch and compare the sha256 of the generated output for the
Neptune and Bolo.dsk recordings. Those recordings have no card segments, so
the old build accepts them. Record the result here.

### T9. (closed, 11.23) Re-evaluate option 2 and LD6 with longer replays

The 167-frame EOS window is almost all one loop. Once G3 or G4 give longer
replays (EOS past `$09C8`, pinball play):
* Measure the L5 counters and replay time again. Adopt option 2 only if the
  inlined read is measurable. Option 2 also needs T5 and a fixture that
  switches as the last instruction of a block.
* LD6 (route ROM-only programs through `upper_dispatch()` so an unrecorded RAM
  mapping fails closed) was deferred to these measurements. With the inline
  selector, a dispatch costs a few field loads plus a call. Measure a ROM-only
  program (Neptune) with LD6 option (b) and decide.

### T10. (done, 11.15) Plan bookkeeping

* The L5 counters are read through `lc_counters()`, not printed with
  `A2TC_TIMING` (11.7 deviation). Decide whether that is final, and say so in
  5.7 and L5 item 5.
* When T1-T5 are done, update 5.6 and 5.7: the shape there still shows a
  `recheck` flag, but the implementation reads the mapping at the end of
  every block (11.10).

### 11.16 T9 attempted with the longer `decoded/eos/eos.json` (2026-12-13)

The new recording has 13 generations and `LanguageCardTracking`. Generation
works: `sources=1 generations=13 representatives=12 unsupported_entries=84
lc_stores=4` (rom, bank1, bank2, high; bank1 is new), 0.18 s, 52 MB RSS. Store
unsupported entries: rom 0, bank1 0, bank2 0, high 13. Region version 0 has 53.

**T9 is still blocked.** The generated program stops at the same place as
with the short recording: `Unsupported local generation at $09C8` after 167
frames (region version 0, G3). Registers equal the interpreter's at the stop and
`$D000-$FFFF` has no differing bytes; main RAM differs in 6165 bytes. The
counters are the same one-loop window as 11.9 (`upper_dispatches=183
upper_rechecks=341908 upper_recheck_exits=83 switch_accesses=0
mapping_changes=0`), so they cannot decide option 2 or LD6. A longer recording
does not help because the replay never gets past `$09C8`. T9 needs G3, which is
outside this plan. Nothing was changed in the code.

**L10 evidence check.** The recording has card-store segments larger than 58
bytes (bank2 101 bytes at `$D374` in generation 8, bank1 80 bytes at `$D29C` in
generation 9), but these are first loads, not replacements of code that already
ran. L10 still needs a design review before work starts. L8 and L9 wait for G6.

### 11.17 Why `$09C8` was unsupported, and what the EOS replay does now (2026-12-13)

`$09C8` is in replacement region `$0912-$0BF8`, version 0 (generations 0-4). The
region's first state (generation 0) is **before the overlay is loaded**. It holds
only fragments seeded from the recording's first-observed instructions, and
`$00` everywhere else. The planner treated that state as a state that runs the
code, which caused every one of the region's 53 unsupported entries:

* `unrecorded entry opcode variation`: the state reads `$00` (a valid BRK) at
  the entry, the loaded states read `$0A`.
* `introduced block is not stable across states`: the seeded state holds some
  bytes of the block as different values (an operand byte that changed after
  its first execution), or does not know them (unmapped).
* `site bytes do not distinguish bodies`: the seeded state's body is cut short at
  the first unmapped byte, so it differs from the full body with the same
  (empty) site tuple. Also a JMP whose operand is dynamic: the successor recorded
  for each state was part of the body key.

Changes (all in `apple2tc`, output unchanged for every digest fixture and Bolo):

1. `isUnexecutedUnmappedEntryOpcode()`: a state with no recorded content at the
   entry (unmapped) and an opcode the recording never executed there is skipped
   when collecting entry opcodes, site-table observations and introduced-block
   stability. A *known* byte is never skipped (a first version of this change
   dropped a real opcode variant in `generation-local-unrelated-store`; the
   digests caught it).
2. Site-table observations from a state whose block contains an unmapped byte
   are dropped when another state holds the same entry fully, and the state's
   entry opcode was executed (a seeded fragment, not a different version).
   Bolo showed the executed-opcode condition is needed.
3. `introducedBlockIsStable()` ignores dynamic operand bytes (read at run time)
   and bytes a state does not know.
4. `makeBodyKey()` leaves out the recorded successor of a block ending in an
   absolute JMP with a dynamic operand.

Result with the 500000-frame `eos.json`: region version 0 has 3 unsupported
entries (was 53). The generated program now runs 218 frames (was 167) and stops
at `$AAAE` (common unit, `site bytes do not distinguish bodies`). The same
cause, a seeded early state, probably explains the other `$A8xx-$ABxx`
entries (13 left in the common unit). Registers equal the interpreter's at the
stop and `$D000-$FFFF` has no differing bytes. T9 is still blocked on that
chain.

`tests/run-tests.sh` stops at `P0.4 multi-source generated-C SHA-256` with the
same hash with and without these changes, so that failure was there before
this work. `variant-plan-test`, the generation-local and language-card behaviour
tests pass and `generation-output-digest.sh` is identical to HEAD.

### 11.18 The `$A8xx-$ABxx` entries (2026-12-13)

Same cause as 11.17 (an early state that holds only seeded fragments or another
program's bytes), plus three planner details. All in `apple2tc`:

1. `introducedBlockIsStable()` skips a state whose entry byte is an opcode the
   recording never executed there (`$3A`, `$AC`, `$45` where `$E6`, `$95`, `$F0`
   ran). The generated code does not run such a state's bytes as this block.
2. Site tables ignore an `invalid` source block when another block decodes the
   same entry validly (AAB9 decoded inside AAB8's code, or unloaded bytes).
3. `makeBodyKey()` leaves out the recorded successor of a block ending in an
   absolute JMP/JSR or a relative branch with a dynamic operand. The emitter
   reads that operand at run time, so bodies that differ only in the target are
   one body.

Result: common-unit unsupported entries 13 to 0; region version 0 has 2 left
(`$092A`, `$0986`, "base block mismatch"). EOS now runs 2479 frames (was 218,
originally 167) and stops with `Unknown code address: $000F`. The interpreter
never reaches `$000F`, so the generated program went wrong earlier. The
frame-hash sequences first disagree at frame 203 (the hashes differ in value
from frame 0, so the comparison is by equivalence classes), and cycle counts
differ by a few from frame 1. This is the G3 start-state/parity problem, not
yet attributed to a cause. Dropping item 3 stops the replay at `$07DF` again, so
it is needed.

Digest set: identical to HEAD except the two Bolo inputs, which get simpler
(`bolo_base` 1 unsupported entry to 0; `bolo-patched-3-first1024` 111 keyed
entries to 73) because bodies that differed only in a dynamic JMP/JSR/branch
target are merged. Not verified by replay. `generation-local-behavior-test.py`
reports one failure, `site-control-flow`, which fails identically at HEAD.

### 11.19 The frame-203 divergence (2026-12-13)

Method: a temporary hook in `a2host_record_frame()` dumped RAM and video mode at
frame N from both the interpreter and the generated program (removed again), plus
`--trace`, `--trace-mem` and probes.

* **Frames 0-202 and 203: the start-state seeding, not behaviour.** The generated
  program's initial RAM holds 7345 bytes in `$0000-$BFFF` that the interpreter
  has as `$FF` at frame 0 (code seeded from first-observed instructions: HGR page 2
  `$45D6-$4843`, `$93xx-$9Fxx`, `$0F80-$0FBF`, text bytes `$05FE`, `$0778`). All 7345 are
  generated non-`$FF` against interpreter `$FF`. The frame hash covers both text and
  both hires pages, so it differs from frame 0, and changes class at 203 when the
  interpreter's first write into that area happens. Starting the generated program
  from the interpreter's frame-0 RAM makes the frame hashes equal from frame 0 to
  112, and 2379 of 2479 frames equal in all.
* **The remaining 100 hash differences are one-frame timing skew** (first at 113:
  the generated frame ends 14 cycles later, after the disk boot ROM wrote `$0892`,
  which the interpreter writes in the next frame). None persists.
* **Whether the seeded bytes matter beyond the hash is open.** The program can
  read them before the program loads them. This run gave the same result, but the
  fix belongs in the emitted initial image (G3).
* **The first real execution divergence is at hit 432 of `$9349`** (the task
  switch, frame about 2146): zero-page `$9A` is `$46` in the generated program and `$45` in
  the interpreter. `$9A` is popped from `$01F8` by the `$9300` switch, and the value
  is a counter `$958F` increments (`$0049`: `$45` then `$46`). Control flow is the
  same, the generated program is 22 cycles ahead, so this looks like a timing
  dependent counter. It was not shown to be the cause of the later
  `Unknown code address: $000F` at frame 2479, where the `$EA20` stub's
  `JSR` operand holds `$000F` (the interpreter has `$9300`).

### 11.20 True initial RAM and the `$000F` stub (2026-12-13)

**Initial RAM.** Generation output now emits the recording's starting RAM
(`LanguageCardStart.mainRAM`) as the initial image for `$0000-$BFFF`: only the runs
that are not `$FF`, since the host fills RAM with `$FF` before `init_emulated()`.
The planning image (first-observed bytes seeded into states) is still used for
decoding but no longer for the start state. Recordings without `LanguageCardStart`
(or with power-on state) keep the old emission. Every digest in
`generation-output-digest.sh` changes, since all fixtures carry a
`LanguageCardStart`. The behaviour tests that compare against the interpreter
pass as before (`site-control-flow` and `run-tests.sh` P0.4 still fail as at HEAD).

**The `$000F` stop was caused by one of my 11.18 changes**, not by timing. The
`$EA1B` stub is `LDA #imm / STA $EA22 / BRK` in the interpreter's run and
`JSR` in another. A lone BRK block reads as `invalid` (it falls into an invalid
successor), and the rule that dropped invalid blocks when another state decodes
the entry validly removed the BRK version, leaving only the JSR body with no
check. Fixes: the rule drops an invalid block only if it decodes an
`INVALID` instruction or the same state also decodes it validly; and `invalid`
is no longer part of the body key, because it describes the successor, and
bodies with the same instructions fall into it identically (this cleared the 13
high-store unsupported entries).

**Result for `eos.json` (500000-frame recording):** unsupported entries 84 to 2
(both region `$092A`/`$0986`, "base block mismatch"). The generated program runs
5044 frames (was 167). Frame hashes equal the interpreter's in 4740 of 5044 frames;
the others are one to three frame timing skews (generated frames end up to 14
cycles later). It then stops at `Invalid local code at $EB87`. Registers, the full
64K and the mapping equal the interpreter's at that point. The interpreter runs
`LDA #0 / STA $4031 ...` at `$EB87` (recorded as the first instruction there), but
the HIGH view has only the `LDX abs` version (site table on `$EB95`, rows `$0C`
and `$FF`): code that was written and executed between two saved generations has
no representative state, so no body exists for it. This is the recording-coverage
limit of 5.8, here exposed by an `UpperInstructionVariants` entry for `$EB87`
(`$AE`) with the first observed opcode `$A9`, and is the next thing to decide.

### 11.21 `$EB87`: the code was there, the site table chose a bad site (2026-12-13)

The two options from 11.20 (bodies from `UpperInstructions`, or a collector
change) turned out not to be needed. Generation 6 already holds the `LDA #0`
version of `$EB87` (state 5 of the high unit), and state 11 holds the `LDX abs`
version. Both bodies existed. The site table that told them apart used the byte
at `$EB95` only: `$0C` selects the `LDX` body, `$FF` the `LDA` body. `$EB95` lies
beyond the end of the `LDA` body, so `$FF` was whatever that state held there
(unmapped). At run time it was `$92` and no row matched.

`buildEntrySiteTable()` removed sites in ascending address order, so it kept the
highest address. It now tries to remove the highest first and keeps the lowest,
which is the entry opcode and is inside every body of the entry. The row
selection for `$EB87` is now on `$EB87`. Three digests of the fixture set and the
two Bolo inputs change; the unit tests `greedy site reduction` and `site union
rows` change their expected key to match, and the body-identity test now states
that the successor's invalidity and a dynamic JMP target do not distinguish
bodies (11.20, 11.18).

**Result.** The generated program runs 13121 frames of the 500000-frame
recording's key script and stops at `Unrecorded code in language-card store high
at $E66A`. The interpreter never runs `$E66A`.

**Why the replay now differs.** The first persistent difference is a data value
that depends on the schedule: at the 432nd task switch (`$9349`) the zero-page
byte `$9A` is `$46` and `$45`, a count produced by the scan at `$954B-$9595`
(`$49` incremented until it meets `$4A`). Control flow and registers agree for
17725 task switches; at the 17726th the generated program picks another task.
The generated program is a constant 22-24 cycles later than the interpreter at
every `$9349` from the first hit (10794342 against 10794366), so something in
the first frames shifts the whole schedule, which the program then amplifies. I
did not find what. Candidates: frame-end granularity at the start (cycle diffs
of 3, 8, 9 in frames 1-8), the disk controller's use of the cycle counter, and
key delivery time. The run is then valid but different, and it leaves the
recorded code, where it fails closed as designed.

**Next.** Find the source of the initial 22-24 cycle offset. A fixture with
disk reads at a known cycle count, compared between `a2run` and the generated
build, would show if the disk model reads the cycle counter at block granularity.


### 11.22 The schedule difference is the disk model seeing block-end cycles (2026-12-13)

Corrects 11.21: the "constant 22-24 cycle offset" is a trace artifact (`--trace`
stamps a generated block at its end and an interpreter instruction at its
start). The real cause is a different one, found by comparing `--trace` path
sequences (interpreter lines filtered to the generated program's block heads).

**Cause.** The interpreter charges an instruction's cycles and then performs its
access, so an I/O access sees the cycle count at the end of *that instruction*.
Generated code charges the whole block first (`CYCLES(pc, n)`), so every I/O
access in the block sees the cycle count at the end of the *block*. For a poll
`LDA $C0EC / BPL` the disk model is read 2 cycles late in the generated program
(6 against 4). `lib/a2io/disk2.c` derives nibble readiness from that value
(`elapsed >= 32`), so a poll loop runs one iteration more or less, and the
difference stays: the first path difference is in the self-modified read loop
at `$0A19-$0A25`, at cycle 2.88M, long before the first key (35.4M). It then
shows up as a different scan count at `$954B` (`$9A`) and, much later, as the
other task being chosen. Key delivery is not the cause.

**Check.** Hand-patching the generated EOS C so the 35 six-cycle `$C0EC` poll
blocks and the `$0A20` block read at `s_cycles - 2` moves the end of the run by
5 cycles but does not remove the divergence at the 432nd `$9349`, so other
accesses (`$C0E9+Y`, `$C08C+X`, pokes to the controller) need the same
correction. Not fixed.

**Resolved in 11.26 (the principled fix below was done, and option B was not taken).**
The principled fix gives each memory access that
can reach `$C000-$CFFF` the cycle count after its own instruction: the IR
`Peek`/`Poke` would carry the cycles still owed by the rest of the block, and the
generated runtime would call `io_peek`/`io_poke` with `s_cycles - owed`. That
changes the generated C of every input with absolute, indexed or indirect
accesses (rule 1 does not hold), and `probe-acceptance.sh` and the digests need
a new baseline. Option B is to accept block-granular I/O timing and say so;
EOS's disk loops then cannot be replayed exactly.

### 11.23 T9 closed: option 2 is not adopted (2026-12-13)

**Measurement.** The generated EOS program (11.21) runs 13121 frames, 223.7M
cycles, in 0.19 s of wall time before it stops at `$E66A`. Counters:
upper_dispatches=22331, upper_rechecks=2613996 (21717 exits),
switch_accesses=518, mapping_changes=23, upper_cycles=10.68M (4.8% of all
cycles). The inlined mapping check from L5 already costs close to nothing, so
there is no overhead left for option 2 to remove in this workload.

**Decision (user, 2026-12-13).** Keep the current implementation: the mapping is
read at the end of every block (11.10). Option 2 is not implemented.

**When to revisit.** Move to option 2 if a program shows a measurable cost from
the end-of-block read: a gameplay run with a much higher share of cycles in card
RAM, or a much higher recheck rate than above. Measure it with `lc_counters()`
and repeated headless runs (cycles and counters are deterministic, only wall time
is noisy). Option 2 still needs T5 and a fixture that switches the mapping as the
last instruction of a block (T9 text above).

**LD6.** Not measured. Neptune was not run; it stays deferred because it changes
every output with upper code. Decide it only with a Neptune measurement.

**Limits of the measurement.** The window is mostly boot and disk loading. The
replay diverges from the interpreter at disk reads because the generated code
charges a block's cycles up front (11.22); that is accepted. A faithful
cycle-exact replay is not needed for T9, which measures cost, not equivalence.

### 11.24 LD6 measured on Neptune; option (b) implemented (2026-12-13)

**Measurement.** `dsk/Neptune.dsk`, 6000-frame `--from-rom --preload` collection with
the stub of 10.1, `cmake-build-release`, generated program built with `cc -O1`. "Current" is
the output before this change (no store unit, upper ROM code runs without a
mapping check). "(b)" routes every upper entry through `upper_dispatch()` with a
ROM-only store.

| | current | (b) |
| --- | --- | --- |
| Unsupported entries | 0 | 0 |
| Generated source | 252,996 bytes | 254,870 bytes (+0.7%) |
| Run time, 6000 frames, 40 runs | 0.0620 s min, 0.0632 s median | 0.0619 s min, 0.0630 s median |
| Frame hashes | | identical to current |

Counters for (b): upper_dispatches=2313, upper_rechecks=3,886,652,
upper_recheck_exits=1165, upper_cycles=19.5M (about a fifth of the run),
switch_accesses=0, mapping_changes=0. About 3.9M end-of-block mapping reads make
no measurable difference to the run time, which is the plan's condition for (b).
The frame hashes of the generated program differ from the interpreter's from
frame 1 both before and after the change (block-granular I/O timing, 11.22); this
measurement is of cost, not equivalence.

**Decision (user, 2026-12-13): (b).** An upper PC that a ROM-only recording meets
under an unrecorded RAM mapping now fails closed ("Unrecorded language-card
mapping").

**Change.**
* `apple2tc.cpp`: `needRamViews` is also true when a source has ROM-store upper
  entries and a `LanguageCardStart`. Recordings without `LanguageCardStart`
  build no views and keep the old output.
* `PrintSimpleC.cpp`: `emitStores` is also true when a ROM view exists. There is
  no BANK1/BANK2 view then, so no HIGH unit is built; the program has one store
  unit, `rom`.

**Digests.** `tests/generation-output-digest.sh`, with and without
`--no-replacement-regions`: all 22 fixtures change (they boot through the ROM),
`robotron-1`, `bolo-patched-3-first1024` and `bolo_base` are identical (no
`LanguageCardStart` in those recordings). Neptune's output is the one measured
above. The digest script has no stored baseline file, so there is nothing to
rewrite; the new values are the ones the script prints.

**Tests.** The reachable unit tests pass. `tests/run-tests.sh` stops earlier than
this change, with the same result on the unchanged tree: `generation-local-multi-test.sh`
(its pinned SHA-256 `01fe18...` is stale, and its `$0710` unstable-block check
does not hold), `generation-local-behavior-test.py` (case `site-control-flow`
fails) and the `seed-conflict-uncovered` check in `language-card` tests. They were
not touched here and need their own task; tests after the first failure are not
run by the script.

**Still open.** Whether to remove `--language-card` in L9 (the LD6 sub-question).

### 11.25 `--language-card` removed; the mapping is on when the recording has the card state (2026-12-13)

**Decision (user, 2026-12-13).** The option is removed. It only ever applied to the
legacy (non-generation) `--simple-c` and `--irc1` path; generation output already
rejected it and always uses store units.

**Why not unconditional.** Turning the legacy mapping on for every run was tried
first. It is not free for programs that never touch upper memory: every output
gains the 12 KB card-ROM table (about 770 lines), self-modified operand loads
change from `ram_peek16` to `peek16`, and old recordings without
`LanguageCardStart` are refused. So the legacy path uses the mapping when the
run-data has `LanguageCardStart`, and otherwise keeps the plain output (no
recording, or an old one). `--ir`, `--asm` and `--coverage` do not model the card
and never use it.

**Changes.**
* `apple2tc.cpp`: the option and its three checks are gone; the mapping is set
  from the run-data. Error texts in `Disas.cpp` no longer name the option.
* `tests/run-tests.sh`: the flag is removed from all commands. The
  "accepted without recording" and "refused an old recording" checks now assert
  the plain output instead. The legacy-mapping and IR-C1 tests that ran with no
  recording use a power-on recording written by the script.
* `tests/language-card-driver.c`: the legacy-mapping test expects `$D4` (the real
  ROM byte at `$D100`) where it used to expect `$FF`; the old no-recording mode
  had no ROM image for data reads.
* `decoded/eos/README.md`: command lines rewritten for the current options, with
  the 500,000-frame recording, `lc_stores=4`, and the 11.21 replay result.

**Checks.** With the three tests that already fail at baseline left out
(11.24), `run-tests.sh` passes through all apple2tc and language-card tests and
stops at `a2mcp transcript reboot differs from its baseline`, which this change
does not touch. The `language-card-snapshot` generation steps cannot run either
(that fixture lacks `LanguageCardTracking`, baseline failure), so the
`TEST_LC_RESTORE` cases were skipped. Digests of the generation fixtures are the
same as after 11.24.

**Still open.** Removing the legacy path itself (L9) waits for L8.


### 11.26 I/O accesses are timed at their own instruction (2026-12-13)

**Cause.** The same one as 11.22, seen in a second place. Generated code charges a
block's cycles at its start (`CYCLES(pc, n)`), so an I/O access in the block sees
the block-end count. The interpreter charges an instruction and then accesses, so
it sees the count through that instruction. The speaker is the audible case: the
menu-music loop at `$46FE`/`$470F` does `LDA $C030` and then `STA $C030`, 14
cycles apart. In the generated code both stamps were the block end, so each
square-wave pulse had zero width and the loop came out as clicks. The reset beep
was one toggle per long delay, so it did not show the error.

**Check.** A hand-patch of `eos_full.c` that stamped the two loop accesses at their
own instruction made the menu music play (user, listening). The hand-patch used
2 cycles before the `STA`; the correct value is 4, because the `LDA` at `$4701`
is self-modified into a 2-cycle immediate load. The generator computes it from the
instruction table, so it is not hand-tuned. The `$46FE` loop has the same cycle
gaps in the emulator and the generated code before and after the change.

**Change.**
* `tools/apple2tc/Disas.h`: `mayAccessIoSpace()`: absolute, indexed and indirect
  modes, excluding JMP and JSR. JMP is excluded because `matchAltExit()` needs
  the two PLAs and the JMP adjacent (a JMP with an owed count broke the
  alternate-exit test). JMP (ind) is not timed; its pointer is not an I/O
  location in practice.
* `tools/apple2tc/PrintSimpleC.cpp`: each such instruction is prefixed with
  `s_io_owed = N;`, where N is the block's charged cycles minus the cycles through
  this instruction. Both block printers (`printSimpleCBlock`, `emitUnitCases`)
  pass N.
* `tools/apple2tc/ir/Values.def`, `GenIR.cpp`, `GenIRPlan.cpp`: new IR op
  `SetIoOwed` (Void, so it is kept by DCE and not reordered), emitted by
  `genInst()` before the instruction body. `IRC1.cpp` prints it as `s_io_owed = N`,
  and `Peek8`/`Poke8` now print `peek()`/`poke()` for every address, so the back-off
  applies to literal I/O addresses too.
* `include/apple2tc/system-inc.h`, `system2.h`: `s_io_owed`. `peek()`/`poke()` for
  addresses at or above `$C000` back `s_cycles` off by `s_io_owed` around the
  `io_` call and restore it afterwards. Nothing else changes: the block still
  charges its full cost, and the cycle total is the same.

**Checks.**
* `run-tests.sh`: the 15 IR baselines changed. After dropping the `SetIoOwed`
  lines, normalising value numbers and moving the address comments, each one
  matches its old baseline exactly. They are updated.
* `generation-local-multi-test.sh`: the generated-C digest changed and is updated
  (`fccf0eae...`). The change is the added `s_io_owed` statements.
* `altexit` (`--alt-exit`): with `SetIoOwed` before the `JMP`, the alternate exit
  was no longer recognized. Fixed by the `JMP` exclusion above; the baseline
  now matches.
* Still failing, both also at HEAD: `site-control-flow` (`generation-site-control-flow`
  generates no site table for `$0400` with this recording, so the patched routine
  runs as before; identical result for the HEAD build), and
  `a2mcp transcript reboot differs from its baseline`, which does not use the
  generated runtime.
* EOS: `decoded/eos/eos_full.c` regenerated with the command in `decoded/eos/README.md`
  (the same run-data list). It builds, and the menu music plays (checked by
  listening). The headless menu-0 run still hits `BRK` placeholders at `$AA22`,
  `$AA02`, `$93F7` and others; those menu-0 paths are not in the recordings and
  have not been examined.

**Measured after the change (`eos.keys`, 13,000 frames, against `a2run`).**
* Per-frame video hashes differ on 228 frames, down from 1,660 without the change.
  Every one of the 228 frames ends at a different cycle count from the reference
  (the generated program ends a frame on a block boundary); the other frames
  mostly end at the same count. The difference is where the frame is sampled, not
  what the disk returns.
* The disk-switch reads (`$C0E0-$C0EF`) match the interpreter exactly: all 23,794
  reads up to frame 114 have the same address and cycle stamp in both runs. Disk
  writes to these switches do not occur in this window. With identical inputs the
  disk model gives identical results, so the disk path is exact at the I/O level.
* The first frame's cycle offset of 3 is the same boundary effect. The block at
  `$FB2F` charges 21 cycles and its taken `BEQ` adds the 22nd on the edge, the same
  as the interpreter.
* An earlier reading (that the run enters unrecorded code at `$E241`) was wrong.
  `$E241` is a real `BRK`, which the program jumps to after writing its own code
  into card RAM at `$E244`. The reference executes it 10,603 times, and the
  generated run does too. The generator prints `Warning: BRK at $E241` on each
  one, so the warning is noise, not a coverage gap.

**Done in this pass.**
* `decoded/eos/eos_full.c` is regenerated with the fix. Its menu music plays (user).
  The untracked file was overwritten; the earlier version is in the scratch
  directory (`original/eos_full_pre-11.26.c`).
* `decoded/eos/eos.c` is regenerated with the fix. Its previous contents are saved
  as `original/eos_pre-11.26.c` in the scratch directory. It builds and runs. Its
  unrecorded-code `BRK`s are the same as before the change.
* `decoded/eos/README.md` measurement paragraph is updated to these numbers.
* The eos.json recording was re-collected with the documented command (500,000
  frames) into scratch. It is the same size as the one in the repo, so the repo
  recording was already complete; it was not replaced.
