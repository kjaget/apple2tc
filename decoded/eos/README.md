# Earth Orbit Stations

This directory contains a work-in-progress decompilation in `eos.c`.

## Build

From the repository root, configure a Ninja build directory (once) and build
the windowed executable:

```shell
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
ninja -C build eos
```

Re-run the `ninja` command after changing `eos.c`. The build needs CMake, Ninja,
a C11/C++17 compiler and the platform dependencies listed in the
[project README](../../README.md#building).

### Language-card support - required to get to intro animation

EOS runs code from the language-card banks, so generation needs a recording made
with the mapping-aware `a2run`. Without a recording, the generator assumes
power-on state and cannot discover code loaded into card RAM later.

Record from `build`:

```shell
tools/a2run/a2run --collect --from-rom --preload --frames=5000 --out=eos.json \
  --key-file=eos.keys \
  --disk1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk \
  --disk2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk \
  --disk2-alt=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33
```

Generate Simple C without `--language-card`. The generator emits per-store
functions for the card ROM, bank 2 and high RAM stores that the recording covers:

```shell
tools/apple2tc/apple2tc --simple-c --generation-local-validity \
  --code-at=eos_code_at.txt --run-data=eos.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > eos.c
```

`eos.json` must be the new recording. Recordings made before the mapping-aware
collection are refused ("re-record with a mapping-aware a2run"). Check the
summary with `A2TC_VERBOSE=1`: the `Generation-aware summary` line should show
`lc_stores=3` for EOS, with 61 unsupported entries, all in main memory.

Measured with this recording (plan section 11.9): the generated program runs
167 frames, then stops at `$09C8` ("Unsupported local generation at $09C8"),
an entry in a replacement region. Registers and card-visible memory
(`$D000-$FFFF`) match the interpreter at that frame. Main-RAM bytes differ.
Frame hashes differ from frame 0, so full frame-hash parity needs the
replacement-regions gate G3. Generation takes about 0.06 s; replay to the stop
takes about 5 ms.

IR-based C does not yet support store units (plan stage L8). For it, keep using
the legacy `--language-card` command below.

### Legacy language-card path (`--language-card`, to be removed in stage L9)

This path is unsound for card code (plan section 3.5), and it cannot be combined with
`--generation-local-validity`. Simple C should use the workflow above. The IR-C commands
still need it until L8, and the whole path is removed in L9.

```shell
tools/a2run/a2run --collect --from-rom --preload --frames=5000 --out=eos.json \
  --key-file=eos.keys \
  --disk1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk \
  --disk2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk \
  --disk2-alt=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33

tools/apple2tc/apple2tc --simple-c --language-card \
  --code-at=eos_code_at.txt --run-data=eos.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > eos.c

tools/apple2tc/apple2tc --irc1 -O1 --language-card \
  --code-at=eos_code_at.txt --run-data=eos.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > eos-irc1.c
```

For optimized IR-based C instead (legacy path, until L8):

```shell
tools/apple2tc/apple2tc --irc1 -O3 --ret-addr --language-card \
  --code-at=eos_code_at.txt --run-data=eos.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > eos-irc1-lc.c
```

`--ret-addr` matters for EOS: the disk boot code examines a return address on
the emulated stack to determine its slot. Without this option, recovered IR
routines may use a dummy return address and boot from the wrong slot. The
generated file is in `build`; review it before replacing the source used by
the `eos` target.

Use the same input binary and any keyboard replay for recording and execution.
When a recording is provided, it must include the startup state and
first-observed instructions. Older recordings must be recollected. Without a
recording, the generator assumes power-on state and uses the supplied or
built-in ROM; it cannot discover code loaded into language-card RAM later.
Both C backends support this mode, and a recording must cover each upper-memory
instruction address that will execute. The first recorded opcode at each
address is hard-coded; later opcode changes are not supported or detected.
Record with the current interpreter to capture control-transfer destinations,
including RTI continuations, needed as upper-memory block entries. Current
recordings also capture the first instruction bytes at every executed PC and
whether an operand was observed to change. Generated operands are read
dynamically only when static analysis detects a write to their bytes or the
recording observes a different operand on a later execution. Both C backends
use these observations even without `--language-card`. Recordings made
before operand-change tracking should be recollected; they cannot detect changes
missed by static analysis. Indirect writes or bank changes not exercised during
collection can still be missed. Other device state is not restored from the
recording, so collect from startup.

EOS remains a work in progress: in the 5,000-frame no-input recording above,
the opcode at `$A806` changes during execution. This is not yet supported,
and the first 1,500 frames also have some video-hash differences from the
interpreter (78 with Simple C and 72 with IR-C1 in one no-input comparison).
Passing the earlier `$FA59` failure is not a full verification.

## Run

From the `build` directory:

```shell
decoded/eos/eos \
  --disk1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk \
  --disk2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk \
  --disk2-alt=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk
```

Replace the paths with the locations of your disk images. The program opens a
window; drive 1 starts with the boot disk and drive 2 with the archive disk.
Press F9 to swap drive 2 between the archive and mission disks.

