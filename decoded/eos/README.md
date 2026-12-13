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
with the mapping-aware `a2run`. There is no option to switch the mapping on: the
generator uses it whenever the recording has the card state, and a recording made
before the mapping-aware collection is refused ("re-record with a mapping-aware
a2run").

Record from the repository root (the `build` directory used above):

```shell
build/tools/a2run/a2run --collect --from-rom --frames=500000 --out=decoded/eos/eos.json \
  --key-file=decoded/eos/eos.keys \
  --disk1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk \
  --disk2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk \
  --disk2-alt=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk
```

Generate Simple C. The generator emits per-store functions for the card ROM,
bank 1, bank 2 and high RAM stores that the recording covers:

```shell
build/tools/apple2tc/apple2tc --simple-c \
  --code-at=decoded/eos/eos_code_at.txt --run-data=decoded/eos/eos.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > decoded/eos/eos.c
```

Check the summary with `A2TC_VERBOSE=1`: the `Generation-aware summary` line
shows `lc_stores=4` (rom, bank1, bank2, high) for the 500,000-frame recording, and
the unsupported entries are listed on stderr.

Measured with that recording (plan sections 11.16 and 11.21): generation takes
about 0.2 s. The generated program runs 13,121 frames of the key script and then
stops at `Unrecorded code in language-card store high at $E66A`, code the
interpreter never reaches. The replay diverges from the interpreter at disk
reads, because generated code charges a block's cycles before its I/O accesses
(plan 11.22), so frame hashes do not match exactly.

### IR-based C (legacy path)

IR-based C (`--irc1`) does not use store units yet (plan stage L8). It, and
Output from a recording that is not generation-capable (`--no-gen`, or an old
recording) uses the older language-card
mapping. That path is unsound for card code (plan section 3.5) and cannot be
combined with generation output. It is used automatically when the
run-data has the card state; with no recording, or a recording without it, the
output has no language-card support. It needs a recording of the same input
binary preloaded:

```shell
build/tools/a2run/a2run --collect --from-rom --preload --frames=5000 \
  --out=decoded/eos/eos-legacy.json --key-file=decoded/eos/eos.keys \
  --disk1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk \
  --disk2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk \
  --disk2-alt=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33

build/tools/apple2tc/apple2tc --irc1 -O1 \
  --code-at=decoded/eos/eos_code_at.txt --run-data=decoded/eos/eos-legacy.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > decoded/eos/eos-irc1.c
```

For optimized IR-based C:

```shell
build/tools/apple2tc/apple2tc --irc1 -O3 --ret-addr \
  --code-at=decoded/eos/eos_code_at.txt --run-data=decoded/eos/eos-legacy.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > decoded/eos/eos-irc1-lc.c
```

`--ret-addr` matters for EOS: the disk boot code examines a return address on
the emulated stack to determine its slot. Without this option, recovered IR
routines may use a dummy return address and boot from the wrong slot. Review the
generated file before replacing the source used by the `eos` target.

Use the same input binary and any keyboard replay for recording and execution.
A recording must cover each upper-memory instruction address that will execute.
The first recorded opcode at each address is hard-coded; later opcode changes
are not supported or detected. Other device state is not restored from the
recording, so collect from startup.

EOS remains a work in progress: in the 5,000-frame no-input legacy recording,
the opcode at `$A806` changes during execution. This is not yet supported, and
the first 1,500 frames also have some video-hash differences from the
interpreter (78 with Simple C and 72 with IR-C1 in one no-input comparison).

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

