# EOS: what the game draws (P8 T5)

Status: P8 T5. Claims are marked **measured** (a run shows it) or **inferred**
(read from `ops.tsv` or the code); each `drawops.tsv` row has its own
`confidence` and `evidence`.

## 1. The scene log

`analysis/scene.probe` is added to a normal explore or recording run (the
standard run of P8 3.6). It writes three kinds of line, each with the key-poll
counter `polls` of the explore probe, the `frame` and the CPU `cycles` at that
moment:

| line | when |
| --- | --- |
| `O polls frame cycles depth ip HEX20` | the op call site `$9337` is about to run an op that has a row in `drawops.tsv`; `ip` is `peek16($E0)` in hex, `depth` is `$36`, HEX20 the 10 bytes from `ip` |
| `T polls frame cycles x y len HEX80` | the text core `$9FA4` is about to draw a string; x = `$5A`*2 + `$5B`, y = `$5C`, `len` the length byte of the string at `peek16($58)`, HEX80 its first 40 bytes |
| `S polls frame cycles slot cell op` | op 08 is about to run `BRK op 01 FF` (`$98F3`) for slot `$66`, cell `$67`; cell and op in hex |

All sites are guarded by the bytes of the resident code, as in
`interp-read.probe`. The explore probe also writes `C n polls pc` lines (a key
was accepted). Ops that are not in `drawops.tsv` are not logged, so the log is
small: about 4,000 lines for 100 keys.

How to run (from the repository root, `KB=decoded/eos/kb`; `REC` a recording,
PKEYS and S as in 3.6):

```
python3 tools/re/explore.py probe --waits $KB/waits.tsv --stop-at S > DIR/run.probe
cat $KB/analysis/scene.probe >> DIR/run.probe
python3 tools/re/rerun.py --kb $KB --a2run $A2 --keys PKEYS $IMG REC -- \
  --probe=DIR/run.probe --probe-out=DIR/out.txt
python3 tools/re/scenelog.py decode --spec $KB/drawops.tsv DIR/out.txt > DIR/dec.tsv
```

(measured) On `eos_menu_2` with S = 427139 (the 100th key has stamp 427138)
the run takes under a second and writes 3456 `O`, 411 `T`, 69 `S` and 100 `C`
lines; decoding drops no op. On `eos` (S = 199453) the probe does not change
the per-frame video hashes: two runs, with and without `scene.probe`, give
identical `--hash-frames` files (14,801 lines).

A **scene** is the part of the log between two accepted keys (`C` lines): what
the game drew in answer to one key. `scenelog.py scenes` cuts the decoded files
there and gives each distinct set of calls a signature.

## 2. The draw calls

`drawops.tsv` lists 85 ops by `kind`:

* **Colour state** (inferred): op 00 `c` sets `$54 = c AND $F0` and
  `$55 = c << 4`; the rectangle ops 01, 02, 03, the panel ops 0C, 0D and the
  masked picture 22 draw with these. A scene that fills a rectangle without
  an earlier 00 uses the colours left by the last 00 of an earlier scene.
* **draw** (01, 02, 03, 0B, 0C, 0D, 20-23, 26, 39, 46): rectangles (x in
  pixels as `u16`, y in rows), the selection box (02 EORs it, so it is drawn
  and erased by the same op), pictures (20 builds a bitmap, 21 and 22 copy it,
  26 blits) and icons (23, at the text position).
* **text** (14-19, 1C, 1F, 24, 25, 3C, 58, 63): 16 sets the text position
  (x pixels, y row), 17 sets x and moves y down by `dy` (measured: the `T`
  line x, y equal the position of the last 16 or 17). The string ops draw at
  that position: 18 left, 19 right-aligned, 1C centred, 3C and 1F wrapped; 14
  chooses an item of a list and 15 draws it. Every one of them reaches `$9FA4`,
  so the `T` line carries the text itself.
* **number** (1A, 1B, 1D, 1E, 3D): print a big-endian number in decimal by a
  nested 18 or 19, so each also gives a `T` line.
* **sound** (06): `count d1 d2`, a tone on the speaker.
* **screen** (30-77, one row per handler op): `op 00` draws that screen; the
  argument is `x8` (49 has two). The first screen call with argument 0 is the
  name of the scene in `scenes` output. 05 and 07 (control) redraw screens
  without naming one.
* **slot** (09, 0A): set up the slots and the selection box; with the `S` lines
  they say what a key can select.
* **control** (05, 07, 08, 6D): not draws themselves; 08 is the input loop.

## 3. Drawing outside the bytecode (P8 T8)

The 40 rows of T6's `writers.tsv` (stores that can reach `$2000-$3FFF` or
`$0400-$07FF`, shown only when the interpreter was not running or the current op
is not a draw, text or number op; 2,692,080 stores in `eos` and `eos_menu_0..6`)
fall into 10 groups (23 store sites). Each row has one decision. `d` and `o` are meaningless
when the interpreter is not running. The code of every row was read in image
`I17ea75be` (`$4000-$47FF`, `$BC00`), `I1ab8870c` (boot, `$A898`, `$ABAA`,
`$BCD1`) or `I02ce945b` (resident, `$94BC`, `$EE91`):
`view.py dis --image $IMGDIR/I... --from LO --to HI`. All decisions are
**inferred** (read from code) unless a hook run is cited (**observed**).

| pc (rows) | stores | what | decision | reason | hook |
| --- | --- | --- | --- | --- | --- |
| `0564 0643 065A 06CD 06EB 07B4` (12 rows) | 4,920 | copy-protection check (`$0500-$07E0`); `ea` `$064C`, `$07E0-$07F6` | not drawing | the zero-page swap area and variables of the protection interpreter; the page is not shown (graphics) | - |
| `08FC 0966` (10 rows) | 1,022,208 | write/read RWTS (`$08ED` split, `$0912` combine): `$0700-$07FF` is the 256-byte nibble buffer | not drawing | a disk buffer | - |
| `4188` (2 rows, `o` AD/E0) | 1,598,784 | copies 12 bytes (`Y` `$0C-$17`) of one hi-res row to another, rows from the tables `$0C00/$0CC0`, once per step of the counter `$42AF` | **drawing**: the title animation (a screen routine writing the screen itself) | `ea` `$200C-$3FBF` is the hi-res page | `ttl` |
| `42B8 42BB 42BE 42C1` | 8,192 | `$42B4`: fills `$0400-$07FF` with `$A0` and sets TEXT (`$C051`) | **drawing**: a blank text screen | text mode is on afterwards (frame 1900-2030, section 4.6 of data.md) | `txtclr` |
| `43B4 43C2 43CE 43D3` | 392 | `$43B2`: builds a table of 16 x 3 bytes at `$0600-$062F` from `$F7` after the key of the television question | not drawing | a table; graphics mode is on (`$4259` `LDA $C050`) so the text page is not shown | - |
| `94CE` (2 rows, d3 and d5) | 42,496 | op 10 (copy): `STA ($C2),Y` to `$0400-$05FF` | not drawing | a memory copy of the interpreter; the destination is the text page, which is not shown in graphics mode (hypothesis for what it holds: an off-screen buffer; not checked) | - |
| `A8A4` | 8,192 | boot code `$A898`: zeroes `$0400-$07FF` | **drawing**: clears the lo-res screen (frame 386); lo-res graphics is on in frames 392-630 | loader display, not the splash | `lrclr` |
| `ABAE` | 6,144 | boot interpreter op `$ABAA`: `LDA ($4C,X); STA ($4E,X)` copies bytes into `$0500-$07FF` | **drawing**: loader data copied from `$A300-$A5FF` (frames 573-583, inside 392-630) | observed with `lrcopy`; its colored squares are not the splash | `lrcopy` |
| `BCD1` (2 rows) | 512 | early RWTS `$BC10`: last byte of each sector, `STA ($44),Y` with `Y = $55`; the sector goes to `$2000-$3FFF` (32 pages) | **drawing**: the title picture is read from disk straight onto the hi-res page (group B of data.md 3.1) | the sector reads into `$4000-$7FFF` (coded block, logo) use the same site and are not printed | `tpic` |
| `EE9D EEA3` | 240 | overlay `$EE91`: stores pairs of bytes at `($58),Y`, `ea` `$04CC-$05FB`, only seen in `eos_menu_6`, op 5C | not drawing | `$58` is the text core's string pointer; this builds a string in the text page and the text is drawn by an op 18 (which gives a `T` line) | - |

The store counts are the sums of the `writers.tsv` rows of each group; the table covers all 40 rows.
The television question itself is **not** on the text page: its list at
`$4230` (ops 16, 14, 15, 17) is drawn on the hi-res page and runs after `$4259`
`LDA $C050`, so it shows as `O` and `T` lines (`O` lines with `ip` `4200-4258`
in `eos`, frame 1985 onward; observed). After the title animation the game
clears the text page (`txtclr`) and then draws the question in graphics mode.

### The hooks

An `H` line is `H polls frame cycles name k=v ...` (3.4); values are **hex**.
`scenelog.py decode` puts the name in `call` and the rest in `args`. All are in
`analysis/scene.probe` and guarded by the bytes of the code they sit in.

| name | site | arguments | when |
| --- | --- | --- | --- |
| `ttl` | `$4195` | `n` = `$42AF`, the step counter | one animation step of the title picture finished; the code at `$40E2-$4195` draws the step, the copy loop is `$4172-$418D` |
| `txtclr` | `$42B4` | `fill` = the fill byte | entry of the routine that fills the text page and switches to TEXT |
| `tpic` | `$BCD1` | `dst` = address of the last byte of a sector | a sector for `$2000-$3FFF` was read; 32 sectors per load |
| `lrclr` | `$A898` | `first` = the first page cleared | boot: text page zeroed |
| `lrcopy` | `$ABAA` | `src`, `dst` | boot: copy of the lo-res picture, one line per 256 bytes |

(observed, 3.6 run on `eos` to 199453 and `eos_menu_2` to 427139; both give
the same counts) `lrclr` 1 (frame 386), `lrcopy` 3 (frames 573, 578, 583:
`A300->0500`, `A400->0600`, `A500->0700`), `tpic` 64 (frames 305-827, two
loads of 32 sectors), `ttl` 228 (frames 916-1845, `n` from `E4` to `01`),
`txtclr` 1 (frame 1900). With the hooks `eos` still gives hash files
identical to the run without the probe (14,801 lines).

The earlier hi-res EA splash is visible at frames 225-375. Its 64 rows of
32 bytes come from d1 T02 S0F-S08, interleaved in eight 256-byte pages, and
occupy byte columns 4-35 at y=64-127 on a white page. Reconstructing that
page matches the frame 225 snapshot byte-for-byte. It is distinct from the
later EOS bitmap at T14/T1F.

## 4. Sound

Sound is done in two places (`iosites.tsv` kind `speaker`, `subsystems.md` 2.3
and data.md group J):

* **op 06** `count d1 d2`: an `O` line already (drawops.tsv kind sound).
* **the television-question tune** `$46FE-$4717` (inferred from the code, the
  hook is observed). The loop at `$46FE` toggles `$C030` twice per pass: the
  first time after adding `$4E00,X` to the delay byte at `$4702`, the second
  after `$4F00,X` and `$4713` (tables of 64 bytes four times, built by
  `$474F`, `$479F`, `$47C7` from the note table `$4887` and the durations
  `$48C6`). Two voices: voice 1 reads its notes from `($80)` (start `$48CE`,
  from `$464E`) and voice 2 from `($82)` (start `$4B04`, `$4650`); `$84` and
  `$86` count down the length of the current half note, `$8C` is the smaller
  of them and `Y` of the loop, so one pass of `$46FE` is a chunk of `Y * 256`
  steps. The low five bits of the note byte (plus `$4600`) index `$4887`.
  What the other bits mean is not read here (hypothesis: a duration index
  into `$48C6`; not checked).
* **hook `tune`** (`$46FE`): `H polls frame cycles tune p1= p2= n1= n2= c1=
  c2= len=`: `p1 p2` the note pointers, `n1 n2` the note bytes they point to,
  `c1 c2` = `$84 $86`, `len` = Y. A line is printed only when a voice has
  moved to another note byte, so a note is one line. Observed: `eos` 2 lines
  (first `p1=48CF p2=4B05 n1=49 n2=4C` at frame 2035), `eos_menu_2` 7 lines.
  The tune ends when a key is accepted (`$4677` reads `$C000`), so a run
  that answers the question at once prints few lines.
* The `$C030` site `$96C8` (resident code, `iosites.tsv` kind `speaker`) is
  the op 06 tone loop (inferred); no hook is needed there.
