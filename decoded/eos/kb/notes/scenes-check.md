# Scene picture hand check (P8 T13)

The fixed sample was `random.Random(11).sample` of the 455 eligible rows
sorted by `sig`. For each scene, I replayed its run with the composed
explore/`analysis/scene.probe`, snapshotting `next_frame - 1`, then rendered
main-memory HGR page `$2000-$3FFF` at scale 2.

Replay used:

```sh
python3 tools/re/explore.py probe --waits decoded/eos/kb/waits.tsv --stop-at "$S"
# Compose that output with decoded/eos/kb/analysis/scene.probe.
systemd-run --user --scope -p MemoryMax=32G -p MemorySwapMax=0 \
  python3 tools/re/rerun.py --kb decoded/eos/kb \
  --a2run /home/ubuntu/eos/apple2tc/cmake-build-release/tools/a2run/a2run \
  --keys "$PKEYS" \
  d1=/home/ubuntu/eos/EOS_Crack/d1_boot.dsk \
  d2=/home/ubuntu/eos/EOS_Crack/d2_archive.dsk \
  d3=/home/ubuntu/eos/EOS_Crack/d3_mission.dsk "$REC" -- \
  --probe="$DIR/$RUN.probe" --probe-out="$DIR/$SIG.txt" \
  --snapshot-frames="$DIR/$SIG.frames" \
  --snapshot-dir="$DIR/snapshots/$SIG"
python3 tools/re/view.py hgr --image "$DIR/snapshots/$SIG/$FRAME8" \
  --addr 2000 --out "$DIR/$SIG.png" --scale 2
```

`$DIR` was `/home/ubuntu/eos/p8-work/t13`; `FRAME8` is the eight-digit
`next_frame - 1`. Stop values were `eos_menu_6=352340`,
`s-s6B-1193=426827`, `eos_menu_0=429139`, `x-m01-3911=425475`,
`eos=199453`, and `eos_menu_2=436838`. The two explore paths used their
T9 path key files and root recordings (`s-s6B-1193` from `eos_menu_0`;
`x-m01-3911` from `eos_menu_1`).

| sig | run / seg | snapshot frame | result and reason | confidence | evidence |
| --- | --- | ---: | --- | --- | --- |
| `80e639ae06ab` | `eos_menu_6` / 327 | 19922 | Right: Long Connector picture is present; its title, purchase details, amount and Support text appear in the right panel at the logged positions. | observed | `80e639ae06ab.png`, HGR `$2000-$3FFF`; decoded `eos_menu_6.tsv`, segment 327. |
| `f3e43e6e8eb7` | `s-s6B-1193` / 565 | 28820 | Right: Building Platform heading, table values and labels are visible, with the drawn module picture and the module list. | observed | `f3e43e6e8eb7.png`, HGR `$2000-$3FFF`; decoded `s-s6B-1193.tsv`, segment 565. |
| `a2de5daec0b6` | `eos_menu_0` / 35 | 12229 | Right: Bank summary amounts and the Deposit/Withdrawal/loan options match the text calls; no unexplained picture content. | observed | `a2de5daec0b6.png`, HGR `$2000-$3FFF`; decoded `eos_menu_0.tsv`, segment 35. |
| `f28ccf4e896c` | `x-m01-3911` / 32 | 47587 | Wrong: the segment calls `Wait..` at x=201, y=18 (frame 44812), but that text is absent in the snapshot; the later Players panel occupies that area. The other news, date and sidebar text is visible. | observed | `f28ccf4e896c.png`, HGR `$2000-$3FFF`; decoded `x-m01-3911.tsv`, segment 32 (`Wait..` at frame 44812; later `Players` at frame 47565). |
| `df6b034e586b` | `eos` / 12 | 10430 | Right: Probe/Dir/Planet/Orbit/ETA headings and the launch instructions and options are visible; the empty table agrees with the picture. | observed | `df6b034e586b.png`, HGR `$2000-$3FFF`; decoded `eos.tsv`, segment 12. |
| `8335cb639d75` | `eos_menu_0` / 25 | 11652 | Right: Income Summary labels and values, menu bar, and category icons are visible at the logged positions. | observed | `8335cb639d75.png`, HGR `$2000-$3FFF`; decoded `eos_menu_0.tsv`, segment 25. |
| `8fbdd737c3cc` | `eos_menu_0` / 88 | 12745 | Right: the text call `4.3` appears at the loan panel's logged position; the surrounding panel is present. | observed | `8fbdd737c3cc.png`, HGR `$2000-$3FFF`; decoded `eos_menu_0.tsv`, segment 88. |
| `f20303bd4fff` | `eos_menu_2` / 382 | 25088 | Right: mission rows, Cargo Bay entries, module details and menu text appear in their table and sidebar positions; the module picture is present. | observed | `f20303bd4fff.png`, HGR `$2000-$3FFF`; decoded `eos_menu_2.tsv`, segment 382. |
| `aa408e762978` | `eos_menu_0` / 102 | 12790 | Right: the loan panel displays the text call `5.7` at its logged position; no unexplained content. | observed | `aa408e762978.png`, HGR `$2000-$3FFF`; decoded `eos_menu_0.tsv`, segment 102. |
| `33b12116a6da` | `eos_menu_0` / 511 | 27128 | Right: Solar Collector graphic, purchase details, and Use for options are visible at the called positions. | observed | `33b12116a6da.png`, HGR `$2000-$3FFF`; decoded `eos_menu_0.tsv`, segment 511. |

**Wrong: 1 of 10.**
