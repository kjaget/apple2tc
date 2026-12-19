# Earth Orbit Stations

This directory contains a work-in-progress decompilation in `eos.c`.

## Build

From the repository root, configure a Ninja build directory (once) and build
the modern port and its focused checks:

```shell
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
ninja -C build eos-modern eos-modern-run eos-data-check eos-vector-check eos-model-check eos-rules-check eos-flow-check eos-scene-check
```

The modern executable starts the host adapter; it does not require disk
arguments. It also keeps `eos` and `eos-irc1` available as differential
oracles. The build needs CMake, Ninja, a C11/C++17 compiler and the platform
dependencies listed in the [project README](../../README.md#building).

## Verification: oracle regeneration

The generated C programs below are legacy differential oracles, not sources for
the C++17 implementation.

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

Measured with that recording (plan sections 11.16, 11.21 and 11.26): generation
takes about 0.2 s. Every I/O access is timed at the cycles through its own
instruction (plan 11.26), which is what makes the menu music play. The disk-switch
reads (`$C0E0-$C0EF`) of the generated program carry the same cycle stamps as the
interpreter's: all 23,794 of them, up to frame 114. Against `a2run` on `eos.keys`
for 13,000 frames, per-frame video hashes differ on 228 frames, down from 1,660
before 11.26. Each of those frames ends at a different cycle count (the generated
program ends a frame on a block boundary), so the difference is where the frame is
sampled, not what the disk returns. The `Warning: BRK at $E241` lines are real
`BRK`s that the program executes (10,603 in both runs); the generator prints a
warning for each one. The earlier stop at `Unrecorded code ... $E66A` no longer
reproduces.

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
language-card store high at $E66A`) with identical frame hashes (measured before plan 11.26; not re-measured)
(ir-generation plan, Stage I8). An old-format recording that carries card state
(no `FirstInstructions`/`Disk2Mounted`) is refused: re-record it with a current
`a2run`. The legacy language-card mapping no longer exists.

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

Build and launch the self-contained modern version from the repository root:

```shell
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
ninja -C build eos-modern eos-modern-run eos-playthrough-check eos-visual-state-check
build/decoded/eos/port/eos-modern-run
```

The modern target does not need disk or image arguments. Use `C` for color or
`B` for monochrome at the display question; use `I/J/K/M` to move and Return to
select. Escape backs out where supported. The host save slot is stored under
`EOS_SAVE_DIR` when set, otherwise `${XDG_DATA_HOME}/eos`, otherwise
`~/.local/share/eos`. The legacy `eos` and `eos-run` targets are differential
oracles only.

Regenerate the embedded modern-port data with:

```shell
python3 decoded/eos/port/data/embed_data.py
```

Then run the focused checks:

```shell
build/decoded/eos/port/checks/eos-data-check
build/decoded/eos/port/checks/eos-vector-check --check decoded/eos/port/checks/vectors
build/decoded/eos/port/checks/eos-model-check
build/decoded/eos/port/checks/eos-rules-check --filter finance
build/decoded/eos/port/checks/eos-rules-check --filter construction
build/decoded/eos/port/checks/eos-flow-check decoded/eos/port/checks/flows
build/decoded/eos/port/checks/eos-scene-check
python3 decoded/eos/port/checks/gate.py
```

### Full Set of Earth Orbit Station Game Modes

There are a number of different game modes, with each potentially following a different
code path.  The eos_menu_X.key files start different game modes (each simply has one
more M key moving through the initial game selection menu) then random keypresses once
the game is loaded to do various actions and move to the next turn. This is a work in
progress to generate various paths through the code, hopefully hitting many of them.
The initial keypresses are 'C' for color mode, enter for new game, then 0-6 m characters
to move down the mission list, followed by enter. After a long wait, start pressing keys
to move around the game itself.

`eos_menu_0.keys` was corrected on 2026-12-15 (it had one `M`, so it was the
same as `eos_menu_1.keys`). `eos_menu_0.json` was made from the old keys and has
not been regenerated yet; see P4.0 of
[the EOS understanding plan](../../docs/plans/2026-12-14-eos-understanding-plan.md).

There's also a eos_no_color_bw_select.json which just sits at the main menu and lets the
credits run instead of immediately selecting color/b&w and a mission type.  Added since we
saw the eos.json-only run crash pretty quickly if color/b&w wasn't selected, indicating there's
unique code in the credits screen which isn't seen if you move past it too quickly.

Use a2run to generate run-data .json files for each, then supply all json files when
running apple2tc to generate C or IR-C code.

In the decoded/eos directory:

  for i in 0 1 2 3 4 5 6 ; do ../../build/tools/a2run/a2run --collect --from-rom --frames=500000 --out=eos_menu_$i.json   --key-file=eos_menu_$i.keys   --disk1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk   --disk2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk   --disk2-alt=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk; done

Then 

  ../../build/tools/apple2tc/apple2tc --simple-c --code-at=eos_code_at.txt --run-data=eos.json --run-data=eos_menu_1.json --run-data=eos_menu_2.json --run-data=eos_menu_3.json --run-data=eos_menu_4.json --run-data=eos_menu_5.json --run-data=eos_menu_6.json --run-data=eos_no_color_bw_select.json  /home/ubuntu/eos/trace_3_no_boring_gen2_gen01_block01_0000_0001.b33 | tee eos_full.c