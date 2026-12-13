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

### IR-based C

`--irc1` uses the same generation output as Simple C, store units included, so
the recording of the previous section is the input. The measured commands
(`-O1`, and `-O3 --ret-addr`) are:

```shell
build/tools/apple2tc/apple2tc --irc1 -O1 \
  --code-at=decoded/eos/eos_code_at.txt --run-data=decoded/eos/eos.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > decoded/eos/eos-irc1.c
```

Both back ends stop at the same place (13121 frames, `Unrecorded code in
language-card store high at $E66A`) with identical frame hashes
(ir-generation plan, Stage I8). An old-format recording that carries card state
(`--no-gen`, or no `FirstInstructions`/`Disk2Mounted`) still gets the legacy
language-card mapping with a warning; it is unsound for card code.

For optimized IR-based C:

```shell
build/tools/apple2tc/apple2tc --irc1 -O3 --ret-addr \
  --code-at=decoded/eos/eos_code_at.txt --run-data=decoded/eos/eos.json \
  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 > decoded/eos/eos-irc1-lc.c
```

`--ret-addr` matters for EOS: the disk boot code examines a return address on
the emulated stack to determine its slot. Without this option, recovered IR
routines may use a dummy return address and boot from the wrong slot. Review the
generated file before replacing the source used by the `eos` target.

Use the same input binary and any keyboard replay for recording and execution.
A recording must cover each upper-memory instruction address that will execute;
code the recording never reached stops the program with an "Unrecorded code"
message. Other device state is not restored from the recording, so collect from
startup.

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

