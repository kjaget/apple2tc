# EOS: the random number generator (op 2F)

Status: P5 (T5), 2026-12-16. Written from the code at
`$A9B9-$AA40` (snapshot at `$A9C5` of `eos_menu_1`), `analysis/rng.probe`
(2,020 calls logged, all reproduced by `analysis/rng.py`), the interpreter
trace of `eos_menu_1` (`analysis/interp-trace.probe`, 500,000 frames), and a
static scan of the 435 images (`analysis/rng_writers.py`). Measured = a probe,
a run or an image shows it; inferred = read from code.

## 1. The generator (measured: probe; inferred: code)

Op 2F (`2F c32`, 5 bytes) runs the routine at `$A9C5`. It is native 6502 code
that steps the state and then runs two small op lists with `BRK`:

```
A9C5  INC $A9BD                 SD += 1 (a counter)
      copy $A9BA,$A9BB,$A9BC to $A9BE,$A9BF,$A9C0     (E=SA, F=SB, G=SC)
      SC = ROL(SC) EOR SD       carry in = the carry on entry (0 in every call seen)
      SB = ROL(SB) SBC G        carry chained from the ROL, binary mode
      SA = ROL(SA) EOR F
      S9 = ROL(S9) ADC E        carry chained from the ROL
AA02  BRK list: 2C B9 A9 03     A = S9 SA SB SC as a 32-bit big-endian number r
                2B 10000        A = r / 10000
                2A 10000        A = (r / 10000) * 10000
                2E C1 A9 03     store A at $A9C1-$A9C4 (scratch)
                2C B9 A9 03     A = r
                2D C1 A9 03 01  A = r - A          (r mod 10000)
                FF
AA1F  JSR $A8BC                 A = A * c (the argument of the 2F op, read at
                                (E0)+1..+4; 32 bit, wraps at 2^32)
AA22  BRK list: 2B 10000 FF     A = A / 10000
AA29  LDY #5 / RTS              the op used 5 bytes
```

Result: `((r mod 10000) * c mod 2^32) / 10000` (integer division), left in the
accumulator `$F4-$F7` (big-endian), so a number below `c` for `c` up to 2^32/10000.
`analysis/rng.py` has `step(state, c, carry=0)` returning the new 5 state
bytes and the result; `rng.py --check LOG` compares a log of `rng.probe`.

Checked: 2,020 logged calls of `eos_menu_1` (the first 2,000 calls, and the
first 200 calls whose op is not at `$93F8`; they overlap) reproduce exactly:
new state (the next call's state, for consecutive calls) and result. The
carry on entry was 0 in all of them (the op dispatch is `ASL` of the op byte
$2F, whose bit 7 is 0: inferred, not read from the dispatcher). The decimal
flag is clear.

Scratch bytes: `$A9BE-$A9C0` (copies of SA, SB, SC taken in the step; only
used inside it) and `$A9C1-$A9C4` (`(r / 10000) * 10000`, 4 bytes, used by the
first list). `$A9BD` is a plain counter that is also mixed into SC.

## 2. State, initial value, writers (measured)

* State: 5 bytes `$A9B9-$A9BD` = S9 SA SB SC SD (SD the counter).
* Initial value: `19 82 37 64 19` (`$A9BE-$A9C0` = `82 37 64`, `$A9C1-$A9C4` = 0).
  The bytes are in the code sector that the loader reads at frame 442
  (`loads.tsv` L03): **d1 track $10 sector $06 offset $B9** (`provenance.py` on
  image I1ab8870c, where the sector is at `$3900`, so the bytes are at
  `$39B9`). The sector is **not** read straight into `$A900`: page `$A9` is
  first loaded at frame 191 (L02, d1 track $01 sector $06, `loads.tsv`), which
  puts `03 .. .. .. 25` at `$A9B9-$A9BD` (the disk reader's store at `$099F`),
  and later the block-copy op at `$94BC-$94E7` (`STA ($C2),Y` at `$94CE`)
  copies the staged sector over them. T9 watched `$A9B9` and `$A9BD` in every
  instruction of `eos_menu_1` (`$WORK/t9/w3.probe`, 6,051 executed addresses
  hooked): exactly two changes of each byte outside the generator, both before the first
  key poll (after the initial 0): `$099F` (to the frame-191 bytes), then `$94CE` (to `19 ..`,
  the initial value). Nothing else writes them for the rest of the run
  (observed, `eos_menu_1`). The state at the first call is identical in `eos`,
  `eos_menu_1`, `eos_menu_3` and `eos_menu_6` (T5).
* Writers: of every executed instruction in the 435 images (X flag), the only
  ones that store to `$A9B9-$A9C0` by absolute or indexed address (STA, STX,
  STY, INC, DEC, ASL, LSR, ROL, ROR) are the eight instructions of the
  generator itself (`$A9C5 INC`, the seven `STA`s). The stores that the scan
  cannot see are the two above (the disk reader and the `$94CE` copy, both
  through a pointer) and op 2E (`2E lo hi n`), whose argument in `$A9B9-$A9C4`
  occurs only in the generator's own list (`2E C1 A9 03`, scratch). There is
  **no reseed from the time, a key or the keyboard** in the recordings
  (observed for `eos_menu_1`, inferred for the rest by the same code; beyond
  the recordings: hypothesis). The RNG is a pure function of the number of
  calls so far.
* Re-convergence (T9, `eos_menu_1`, keys 2 and later one poll later,
  `delay:1@2`): page `$A9` differs at checkpoints 2-6 and is equal from 7
  on. This is not a reseed. Calls are counted by a counter at `$A9C5`:
  checkpoint 7 has 848 calls in both runs, checkpoint 6 has 504 (poll-stamped
  run) and 505 (delayed run), checkpoints 2-5 differ by one call as well. The
  state is a function of the call number, and between checkpoints 6 and 7 the
  two runs make 344 and 343 calls: the routine `$EDE7` (strings with `2F`
  at `$EDF8 $EE05 $EE1D $EE34 $EE41 $EE59`) takes other paths when the state
  is one step further, and uses a different number of draws, so from call
  567 the runs are aligned again (both have state `B10BDC4353` at the call
  from `$EF70`, call 571, `$WORK/t9/g.poll.txt`, `g.d1.txt`). Everything the
  runs draw before that point (the record list written by `$EF46`,
  `vars.tsv` gen_records) stays different. So: the same random sequence,
  consumed from another place.
* Saved data: nothing writes the state except the generator, and nothing
  reads it except the generator and the 2C in its own list. Whether a disk
  write copies `$A9B9` was not checked here (no write of the
  recordings came from `$A9xx`; see `analysis/disk-write.probe`, not rerun):
  unknown, not claimed.

## 3. Callers (measured: interpreter trace of `eos_menu_1`, 500,000 frames)

636,252 calls of op 2F in the whole run (by the address of the 2F op byte,
mapped to the op list in `oplists.tsv`). It is **not** "almost all from
`$93F8`": the key poll is 38 %, the loading screen's wait loop is 62 %.

| op address | calls | routine, list name |
|---|---|---|
| EB03 | 249,055 | EA9E, number_EA9E (the loading screen's loop) |
| 93F8 | 239,605 | 93F7, number_93F7 (the key poll, `2F 00 00 00 10`) |
| EB17 | 147,153 | EA9E, number_EA9E |
| E877 | 54 | E725 (menu_is_changing_status / menu_who_winning) |
| E798 | 31 | E725 |
| D701 | 24 | D6E5 (number_D6E5_2) |
| EF97, EFBB, EFC7 | 23 each | EF46 (number_EF46) |
| EF70 | 20 | EF46 |
| 43B8, 43C6 | 16 each | 43B2 (menu_43B2) |
| EDF8, EE34 | 78 each | EDE7 (number_EDE7; EDED draw_write_error) |
| E640 | 8, E644 3 | E62D (draw_message_from_eos_E62D) |
| EC9E | 8 | EC95 (number_EC95) |
| EE05, EE1D | 5 each; EE41, EE59 4 each | EDE7 |
| EF13 | 3, EF32 2 | EEDE (number_EEDE) |
| EC75, EC81 | 2 each | EBA6 (number_EBA6, draw_i_need_the) |
| EADC | 2, EAE9 1, EAEC 1 | EA9E |
| B7D2 | 2, B7E9 1 | B7B8 (screen_30) |

The first calls of the run are from `$43B8` and `$43C6` (calls 1 and 2). The
op list at `$93F8` runs once per pass of op 08's key poll, so its call count
(and therefore the state) at a given point depends on how many passes the
poll made before the key. `$EB03` and `$EB17` do not read the keyboard (P5
T6): each draws a number below 100 as a probability test per cell, in a loop
over 28 cells (`$82` up to `$1C`) of `menu_loading`. How many times that
routine runs between two keys is not established here.

## 4. For the C++

* The RNG is an **input** of the rule functions: each 2F in an op list reads
  the 5 state bytes, writes them back and returns a number. Port it as
  `step` of `analysis/rng.py` (8-bit adds and shifts, 32-bit multiply and
  divide, binary mode, carry on entry 0).
* The state at each checkpoint must be **recorded** with the checkpoint (5
  bytes `$A9B9-$A9BD`, `rng_state` in `vars.tsv`): the poll at `$93F8`
  consumes it once per pass, a number set by when a key arrives, so a rule
  function cannot be replayed from the inputs alone, only from the state
  of the checkpoint.
* No reseed is needed: the initial value is the constant above.

## 5. The root states and port seeds (observed, P12 T8)

A port seed `n` (0-65535) is `n` draws of 16 from the initial state before New
Game's own draws: it stands for the key polls before New Game. For each root
state of `explore-roots.tsv` (m00-m06), a game started by the port's
`setupGame` with the mission's default rule flags and the seed below has the
generator state that the original has 2-3 steps (key polls) before the root's
5 bytes, and those steps then give the root's bytes
(`port/checks/q_seed_roots.cpp`, `run-checks.sh <build> queries`; four human
players). Count and position are generator steps from the initial state.

| root | count | port seed | position before the last key polls |
|---|---|---|---|
| m00 | 629 | 484 | 627 |
| m01 | 637 | 487 | 635 |
| m02 | 632 | 481 | 630 |
| m03 | 621 | 475 | 618 |
| m04 | 620 | 470 | 618 |
| m05 | 618 | 464 | 616 |
| m06 | 740 | 458 | 738 |

The m05 snapshot was saved inside the generator (at `$A9FF`, before S9 is
stored: it reads `D8 DD DB F3 83`); the count is that of the completed step
(`BB DD DB F3 83`). This fixes the number of draws of New Game, not every
bound: the port passes other bounds than the original to some technology
factor draws (`$D701`), which does not change the state.

New Game draws a varying number of times, so two port seeds can leave the
generator in the same state afterwards (of the seeds 4000-4999 with one human
and one computer player on m00, 311 distinct states), though all 1,000 games
differ in their saved state apart from the stored seed (observed in the port,
P12 T8).

## 6. How to see it again

```
rerun.py --kb decoded/eos/kb --a2run $A2 $IMG eos_menu_1 -- \
    --probe=decoded/eos/kb/analysis/rng.probe --probe-out=OUT
decoded/eos/kb/analysis/rng.py --check OUT
decoded/eos/kb/analysis/rng_writers.py --work $WORK/work
```
