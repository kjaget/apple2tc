# EOS: what timing changes

Status: P5 (T7, T8, T8b, T9), 2026-12-16. Measured = a probe or a run shows
it; inferred = read from code. The data: `timing-runs.tsv` (one row per run
against the `observe` run of the recording), `iosites.tsv`, `waits.tsv`,
`ckpt-exclude.tsv`, `vars.tsv`, `notes/rng.md`.

## 1. The argument: a program here sees time only through I/O reads

The emulated machine is an Apple II+ with no clock card, no interrupts and no
vertical-blank register; reads of unmapped `$C0xx` locations return 0 (no
floating bus). A program can therefore learn the time only through:

* the keyboard (`$C000`, `$C010`): when a key arrives;
* the disk data latch (`$C0EC`): it advances one nibble every 32 cycles, so a
  read loop sees the rotation;
* the paddle timers (`$C064-$C067` after a trigger at `$C070`): they depend on
  the paddle value and on the cycles since the trigger, not on when the
  program reads them.

Everything else the program computes is a function of its inputs, whatever
the cycle count. Consequences, measured in T7 on the 8 recordings:

* `--fast` (5 times the cycles per frame) and `--disk-phase=N` (the latch
  starts at nibble N) change **nothing the program can see** at a checkpoint:
  `differ 0` and `polls_differ 0` at every checkpoint of all 8 recordings,
  for `fast`, `phase:1`, `phase:1000`, `phase:3331`. Their frame hash files
  differ from the plain run (a load that takes other cycles puts the frame
  boundaries elsewhere), the state at the checkpoints does not. So there was
  nothing to dump for them (T9 step 3: no pages to dump).
* Cycle-stamped keys are delivered at frame boundaries, so with `--fast` a
  key arrives up to 85,000 cycles later; on `eos_menu_1` the frame hashes at
  equal cycle counts agree to cycle 39.98 M and then differ in 1,483 of 2,131
  aligned frames. A key file stamped in cycles also loses keys to the latch
  (`eos_menu_1`: 801 keys, 635 accepted: a repeat that arrives before the game
  polls overwrites the pending key). Poll-stamped keys (`ckpt-record.probe`,
  coordinate: the number of polls of the three wait sites so far) have neither
  problem and reproduce every recording.
* Headless runs are fast anyway: 36,000 frames of `eos_menu_1` take 1.3 s
  without `--fast`.

## 2. The I/O sites by `timing` tag (iosites.tsv, 104 rows)

| tag | rows | what |
|---|---|---|
| critical | 52 | the data latch in the read loops (29 `$C0EC`, 8+2+1 `$C08C`), the write sequence (`$C08C`, `$C08D`, `$C08F`: cycle exact), the paddle trigger `$C070`, the speaker `$C030` (5, sound only, not state) |
| seed | 11 | the three key polls (`$93FE`, `$4677`, `$EC8F`), the buttons `$C061/$C062` (4), the paddle count reads `$C064/$C065` (4): the reads whose result enters the game |
| irrelevant | 34 | strobe clears, soft switches whose value is unused, drive motor, write-protect sense, a `BIT $C000` used as a pad |
| unknown | 7 | the disk stepper phase switches of the seek code (`$C080 $C081 $C0E0 $C0E2 $C0E4 $C0E6`): the delay between phases was not examined; the `phase:N` runs seek in every recording and changed nothing at a checkpoint |

"critical" does not mean the game depends on the value: it means the loop
measures cycles. The recordings read the disk through the standard latch
loops, which only need the latch to advance, and `phase:N` shows they do not
care where it starts.

## 3. Measured results

Per variant, over the 8 recordings (`timing-runs.tsv`; "checkpoints" are
those of the `observe` run; `poll` is the poll-stamped reproduction):

| variant | recordings | checkpoints | same | differ | first differing | frame hashes |
|---|---|---|---|---|---|---|
| `poll` | 8 | 4368 | 4368 | 0 | - | equal 8 |
| `fast` | 8 | 4368 | 4368 | 0 | - | differ 8 |
| `phase:1`, `phase:1000`, `phase:3331` | 8 each | 4368 | 4368 | 0 | - | differ 8 |
| `delay:1` (all keys 1 poll later) | 8 | 4368 | 4307 | 61 | 1 | differ 8 |
| `delay:37` | 8 | 4368 | 936 | 3432 | 1 | differ 8 |
| `delay:1@2` (keys 2 and later) | 8 | 4368 | 8 | 4360 | 2 | differ 8 |
| `delay:37@2` | 8 | 4368 | 8 | 4360 | 2 | differ 8 |

`delay:1` differs only at checkpoints 1 to 5 (`eos`, `eos_menu_0`), 6
(`eos_menu_1`), 7, 8, 9, 10, 11 (`eos_menu_2` to `eos_menu_6`) and then
converges. Key 1 is the first key of the recording, accepted at `$4677` (the
television question, a loop that does not step the RNG); key 2 is the first one
accepted at `$9405` in all 8 recordings. The `delay:37` rows count `$A7DE
$A7DF` at every checkpoint; those two bytes are display scratch and are now in
`ckpt-exclude.tsv` (see 4), so the 3432 is an upper bound; re-diffed with the
exclusion, `eos_menu_1` and `eos_menu_6` differ at 6 and 11 checkpoints (the
same as `delay:1`).

## 4. What the delays change (T9: every differing byte of `eos_menu_1` and `eos_menu_6`)

Classes: `rng` the generator state or scratch (`notes/rng.md`); `counter`
advanced or rewritten per pass for animation, sound or display and read only
for that; `state` game state that has another value because a random number
was another. Writers were found by `analysis/store_writers.py` (static, for
absolute and indexed stores) and by a probe of every executed address that
prints the address that preceded a change of the byte (`$WORK/t9/w1.txt`,
`w2.txt`, `w3.txt`: `eos_menu_1`).

**`delay:D` (all keys; T8): the television question only.** Differing bytes,
checkpoints 1 to 6 (`eos_menu_1`) or 1 to 11 (`eos_menu_6`) and then none:

| bytes | class | writer and meaning |
|---|---|---|
| `$80-$8C` (even), `$4713 $4772 $4778 $47EA`, `$4F00-$4FFF` | counter (sound only) | the loop `$4677-$4726` that plays a tune through `$C030`: script pointers and durations in `$80-$8E`, operands patched by the code itself (`$471A $4740 $475E $4764 $47D6`), tune tables `$4E00-$4FFF` written at `$477B-$4833` (inferred, code in image I473292fc). `$4F00` is overwritten by the disk load at frame 313, which is why they converge. |
| `$34 $35 $40-$4A $4E $58 $59 $98 $9B $E0 $E1` at checkpoint 1 only | counter (display scratch) | registers of the last draw op (`$A7E1-$A82D`: `STA $48`, `$A7E9`, `$A7FA`) and of the BRK interpreter at the moment the key is taken; rewritten by the next op (inferred) |
| `$A7DE $A7DF` (`delay:37`, every checkpoint) | counter (display scratch) | arguments of the draw op, stored at `$A7E3 $A7EE`, read at `$A806 $A80B` (inferred). Their value after a delay differs because another draw ran last. |

No `rng` byte differs (page `$A9` never differs): none of the keys that is
later takes the RNG's per-poll step.

**`delay:D@2` (keys 2 and later; T8b): every checkpoint from 2 on, in all 8
recordings.** Differing bytes of `eos_menu_1` (poll against `delay:37@2`; the
list of `eos_menu_6` adds `$3E`, `$4057...`, `$57E3`, `$585F`, `$58E3`):

| bytes | class | writer and meaning |
|---|---|---|
| `$A9B9-$A9BD` and scratch `$A9BE-$A9C4` | rng | the generator; a function of the number of 2F calls so far (section 5) |
| `$DC-$DF`, `$FC-$FF` | rng (scratch) | scratch of the divide at `$A8FE` and the multiply at `$A8BC`, read only inside them (zpuse.py) |
| `$F7` | rng-derived | last random number (`calc_a`); at a key checkpoint it is the result of the poll's `2F` (< 16). Not excluded: game code reads `$F4-$F7` after other ops |
| `$9B $9F $A7 $AF` | state | saved status of the BRK interpreter at depth 1, 2, 4, 6 (`vars.tsv` saved_regs): the flags left by an op on random data |
| `$10`, `$6F` | state | `$10`: index of the 16-byte record, `STA $10` at `$9CAE`; `$6F`: stored by op 2E (`$A9B0`) |
| `$4050-$4095` (64 bytes) | state | record list filled by `$EF46` with random numbers (`STA ($3E),Y`, `$EF7A-$EFC3`) |
| `$6213-$65DB` (the same offsets in each 64-byte record), `$F413-$F44F` | state | the record table and its working buffer: ops `$9C98` and `$9D94` copy a record to or from `$F400` (`$9CA3`, `$9DA0`) |
| `$D012 $D0BC-$D0BF $D6F3`, `$921C` | state | variables written by `$D88F`, `$D8C9` (INC), `$D6E7`, `$D73F` and by op 2E |
| `$2B` (one checkpoint) | counter | idle timer `$2A:$2B`, `$05FF` reset at `$9A4D`, one decrement per pass, at 0 a screen effect starts (`$9AF4`) |
| `$57E3 $585F $58E3 $5923` | unknown | 4 bytes in loaded pages `$57-$59`, changed at checkpoints 6-7 by something that writes through a pointer; not placed |
| pages `$55 $5A $F3` (`eos_menu_1`); `$05 $42-$52 $5B $5C $72 $A1 $F0 $F3` (`eos_menu_6`) | unknown | pages that T8b did not dump byte by byte (only the hash differs); not placed |

The record bytes are `state`: they are produced at the loading screen and the
generator routine from random draws (in `eos_menu_1` the first draw of `$EF70` after checkpoint 6 uses state
`3802338313` in the poll run and `7237E31214` in the `delay:1@2` run), and
nothing in the program looks at the time again. After the exclusion of `rng`
and `counter` ranges, `checkpoint.py diff --exclude ckpt-exclude.tsv` (pairs
poll against `delay:37` and poll against `delay:37@2`, for `eos_menu_1` and
`eos_menu_6`, `$WORK/t9/diff.*`) reports:

* `delay:37`: 6 and 11 differing checkpoints (1-6, 1-11), pages `$00 $43 $47
  $4F`, all television question bytes (the `counter` rows above that are not
  excluded because the pages hold other data after the question);
* `delay:37@2`: 634 and 639 differing checkpoints, `state` pages only (the
  rows above), plus the undumped pages.

## 5. The RNG depends on the number of calls

`$93F7` is `BRK 2F 00 00 00 10 FF`, run at the top of every pass of op 08,
just before the key poll `LDA $C000` at `$93FE`; the loading screen's loop
(`$EB03 $EB17`) and a few routines (`$EF46`, `$EDE7`) call it too (`notes/rng.md`
section 3). The state is a function of the number of calls (`$A9BD` counts
them), so it depends on when each key arrives (in polls). One poll later per
key moves the draws by one call.

The state is nevertheless equal again at later checkpoints in some runs
(`eos_menu_1`, `delay:1@2`, from checkpoint 7): there is no reseed (`rng.md`
section 2: nothing writes the state after the boot copy). The routines that
run between the keys draw a number of times that depends on the draws, so the
runs lose or gain a call and reach the same call number again; page `$A9` is
equal from that checkpoint, while everything drawn before it stays different.
Whether the runs re-converge is therefore not a property of the delay, only
of the paths: in `delay:37@2` page `$A9` differs to the end in all 8
recordings.

## 6. What follows

* **P6 (explore):** drive the game with poll-stamped keys, never cycle-stamped
  ones. A key's poll index (the count of polls of the three wait sites at the
  moment the key is read) is an input of the game, like the key itself: the
  same keys at other poll indexes give another random sequence and another
  game. `--fast` and `--disk-phase` are safe for speed.
* **P9 (oracle):** the RNG state at each checkpoint (`$A9B9-$A9BD`) is part of
  the oracle's input, and so are the generator's scratch bytes (`$A9B9-$A9C4`, 12 bytes); the state bytes of section 4 are outputs that depend on
  it. `ckpt-exclude.tsv` lists what a comparison must leave out (stack, screen,
  the generator's scratch, display scratch, the idle timer).
* Open: the stepper delay (`unknown` rows), the pages of section 4 marked
  unknown, and the `$4E00-$4FFF` and `$80-$8E` ranges, which hold animation
  state in the question and other data later and therefore are not excluded.

## General lessons

* An emulated machine with no clock source can show a program time only
  through reads of input devices; list those reads first, and then speed and
  disk rotation phase can be varied freely, if the state at the observation
  points does not change.
* Replay keys by the count of polls of the wait loop, not by cycles or
  frames: frame-aligned delivery moves a key by up to a frame, and a latch
  that holds one key loses repeats.
* A random generator that steps once per key poll makes the poll index of each
  key an input of the program; record it with the key, and record the
  generator state at each checkpoint.
* To find what writes a byte, hook every executed address and print the
  address that preceded the change; a static scan misses stores through
  pointers and copy ops.
* Classify a byte that differs between runs as generator state, a counter
  (animation, sound, display scratch) or game state before excluding it from
  a comparison; exclude only the first two, and only where the same address
  never holds other data.
* Two runs whose generator state is equal at a later checkpoint do not
  prove a reseed: look at the call counts; routines that draw a variable
  number of times let the counts meet again.
