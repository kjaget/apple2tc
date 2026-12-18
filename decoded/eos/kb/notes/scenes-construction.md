# EOS: construction screens

All positions below are the draw-op positions (pixels, rows).  Each claim is
marked **observed** when the cited decoded segment shows the calls, or
**inferred** when it comes from `keys.tsv`, `vars.tsv`, or code evidence.

## 35 — Select A New Class

- **Representative:** scene `ac331ff673ff`, `eos_menu_2` segment 226, reached
  after op 42's `New Class` selection.  **Observed evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos_menu_2.tsv 226`.
- **Draw order (observed):** erase the prior selection; op 42 invokes 35 00;
  draw the top-bar rectangles and texts “Tools”, “Goodies”, “View”, then the
  top-bar continuation “Select A New Class”; clear panel D; place
  “Advanced..” at (201,16), a class icon at (201,25), and the first class
  “Free Form” at (218,32); show the selection box at (199,15)-(273,23).
- **Values (inferred):** the paging choice comes from the `class_choice_list`
  list at `ADD4`; choosing a class stores `station_class` at `F46A`.
- **Slots and keys (observed/inferred):** slot 7 is 1x1 (`Advanced..`, toggles
  the other class page); slot 8 is 1xN (N 1-9) and class choice goes to the
  station grid and class info, 41 00 then 42 00.  The slot-7 page switch is
  inferred from code and the slot-8 transition was observed.
- **Sound (observed):** none in this scene.

## 37 — Select A New Module

- **Representative:** scene `bef60f85bc76`, `eos_menu_0` segment 188.
  **Observed evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos_menu_0.tsv 188`.
- **Draw order (observed):** after erasing the op-45 selection, draw the
  top-bar texts and “Select A New Module”; clear panel D; draw “More..” at
  (201,16); draw the eight module names at y 25,34,43,52,61,70,79,88:
  Command, Logistics, Station Power, Life A, Life B, Galley & Gym, Short
  Connector and Long Connector; draw “Tools Menu” at (201,97), then show the
  slot-7 selection.
- **Values (observed/inferred):** names come from the `module_choice_list` at
  `B1C3`; each chosen index is used to load the 64-byte `module_buf` at `F3C0`.
- **Slots and keys (observed/inferred):** slot 7 1x1 is “More..” and advances
  the page; slot 8 1xN is the module list and returns to the requesting
  screen in `$60` (45 placement, 50 charging, or 52 research); slot 9 is
  “Tools Menu” (31) and, where enabled, “Activities..” (requesting op + 1).
- **Sound (observed):** none in this scene.

## 40 — What Space Station?

- **Representative:** scene `dd8029064736`, `eos` segment 15.  **Observed
  evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos.tsv 15`.
- **Draw order (observed):** the prior menu selection is erased and the
  one-selection-entry tone plays; clear the top bar with 39 00; fill and frame
  the full main area; clear panels C and D; draw “What Space Station?” at
  (8,16), icon 0 at (20,34), and station label “New” from the `station_name`
  buffer; define the 31x24 card and XOR its selection.
- **Values (inferred):** the label is read from `F460`, whose `station_name`
  name is explicitly a hypothesis in `vars.tsv`; an occupied card identifies
  a station, while an empty card buys a new license for 250 credits.
- **Slots and keys (observed):** one slot 7 card per station, laid out with
  dx 32; selecting a station leads to 41 00 with either 45 00 or 42 00.
- **Sound (observed):** `tone(count=128,d1=1,d2=128)` from the entering menu
  selection.

## 41 — Station grid

- **Representative:** scene `6de6dd4ca0d0`, `eos` segment 16.  **Observed
  evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos.tsv 16`.
  This scene keeps the full-screen frame made by the preceding op-40
  segment, then redraws the top bar and panels.
- **Draw order (observed):** on the station choice, paint the vertical
  separator at x 193-197; draw top bar 39 01 and its three labels/slots;
  fill x 4-192 and frame it three times; fill/frame the right panel;
  clear panel C; define the 12x12 grid slot; invoke 45 00, which clears panel
  D and draws the first module (“Solar Collector”), module attributes and
  purchase/placement menu in the right panel, ending with a module picture at
  xbyte 29, y 17.  The grid is represented by slot 10 in this empty-grid
  representative.
- **Values (inferred):** grid module state is stored in
  `station_grid_state` at `F330`; `grid_has_module` at `D002` says whether
  the grid contains a module, and the drawn class depends on
  `station_class` (`F46A`).
- **Slots and keys (observed):** slot 10 is 12x12, each 13x13 cell;
  `cell = column<<4 | row`.  Selecting a square leads to use-for screen 47 00
  or failure/message screen 48 00; exactly which condition chooses each is
  not determined by the allowed evidence.
- **Sound (observed):** none in this scene.

## 42 — Class information

- **Representative:** scene `4875d1b359e0`, `eos_menu_2` segment 225; op 42
  does not head the scene because op 41 and 31 precede it in the segment.
  **Observed evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos_menu_2.tsv 225`.
- **Draw order (observed):** the Tools-menu selection sounds, clear panel C
  and draw grid op 41; draw/refresh the top bar; clear panel D; draw
  “Space Station E 100” at y 2, a horizontal rule, a station icon and
  “Free Form”; draw “120m x 120m”, “Start Spring 1996”, “0 S Crew”,
  “0 M Crew”, and “/Orbiting: Low Earth / Earth Sys”; clear and redraw
  panel C/grid, then draw “New Class” and “Tools Menu” at y 168 and 177 and
  show the selection.
- **Values (observed/inferred):** the designation is the `station_name`
  buffer at `F460`; class is `station_class` (`F46A`); start quarter is
  `station_start_quarter` (`F46C`) rendered by `print_quarter`; orbit is the
  station record string.  The two crew lines are printed from `E002` and
  `F282`; the evidence available here gives the addresses but no definitive
  `vars.tsv` names for these two class-info readings.
- **Slots and keys (observed):** slot 7 is 1x2: cell 0 “New Class” goes to
  35 00; cell 1 “Tools Menu” goes to 31 00.  The representative's next
  scene 226 is the observed 35 00 path.
- **Sound (observed):** `tone(count=128,d1=1,d2=144)` occurs on entry from the
  prior Tools-menu selection.

## 44 — Life/Galley/Power summary

- **Representative:** scene `803deb7b8f43`, `eos_menu_2` segment 443; op 44
  follows op 41 in the segment.  **Observed evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos_menu_2.tsv 443`.
- **Draw order (observed):** entering from Tools sounds and clears panel C;
  draw the grid slot, then the top bar; clear panel D; at x 201 draw
  “/Living:” at y 20, “Have”/Life and “Using”/Life at y 29/38;
  “/Galley:” at y 54 with Have/Using GGym at y 63/72; “/Power:” at y 88 with
  Have/Using Pwr at y 97/106; draw “Place Mod” at y 177 and show slot 7.
- **Values (inferred):** all six numbers are the `support_totals` words at
  `F282-F28D`: demand/supply pairs.  The observed print addresses are
  Life demand `F282`, supply `F284`; GGym demand `F286`, supply `F288`;
  Power demand `F28A`, supply `F28C`.
- **Slots and keys (observed):** slot 7 is 1x1 “Ok..” (shown as “Place Mod”
  in this instance) and returns to placement screen 45 00.
- **Sound (observed):** `tone(count=128,d1=1,d2=144)` occurs on entry from the
  Tools menu.

## 45 — Place module

- **Representative:** scene `5f46dc7c658f`, `eos_menu_0` segment 200.
  **Observed evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos_menu_0.tsv 200`.
- **Draw order (observed):** op 37 selects Life B and invokes 45 00; draw the
  top bar and clear panel D; print “Life B” at (128,2), the picture area,
  and a rule above the menu; print crew 0, Life +8, GGym +0 and Pwr use 10,
  then purchase price 18.0 and cash-on-hand 212.4; draw “Place...”,
  “Rotate It”, “New Module”, “Tools Menu”; build and draw the module picture
  at xbyte 29, y 17; show the slot-7 selection.
- **Values (observed/inferred):** module text and picture come from
  `module_buf` (`F3C0`), purchase price is read at `F3DC`, and COH is
  `cur_player_cash32` (`F012`, tenths).  Crew/Life/GGym/Power are fields of
  the selected module record.
- **Slots and keys (observed):** slot 7 is 1x4 when placement is available:
  Place..., Rotate It, New Module -> 37 00, Tools Menu -> 31 00.  The 1x2
  form has only New Module and Tools Menu.  The Place and Rotate paths
  remain on the grid; no next screen is required.
- **Sound (observed):** none in this scene.

## 47 — Use for

- **Representative:** scene `d46ebcbfb3d1`, `eos_menu_0` segment 212.
  **Observed evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos_menu_0.tsv 212`.
- **Draw order (observed):** op 41's grid selection runs op 46, which XORs the
  grid boundaries, then builds/draws the selected Life B picture on the grid;
  clear panel D; draw “Life B”; “To buy, you spent 18.0” and “194.4 COH”;
  draw “Use for:” and two framed radio rows “Support” and “Inactive” at y
  94/108, set slot 7, and show its selection.
- **Values (observed/inferred):** the selected module is the `module_buf`
  record (`F3C0`); cost is read at `F3DC`, current cash at `F012`, and its
  use choices depend on `module_use_kind` at `DA8A`.
- **Slots and keys (observed/inferred):** slot 7 is 1x3, 1x2, or 1x1 according
  to module kind: Research / Commerce / Inactive, or Support / Inactive, or
  Support.  The selected use returns to 41 00 + 45 00, or to 48 00.  Slot 8
  “Deliver” is present when inferred by code and leads to shuttle delivery.
  G applies the choice to every module of the same kind; that behaviour is a
  code hypothesis not exercised in the logs.
- **Sound (observed):** none in this scene.

## 48 — Did not activate

- **Representative:** scene `25809f6d94be`, `eos_menu_0` segment 213.
  **Observed evidence:**
  `python3 tools/re/scenelog.py segment /home/ubuntu/eos/p8-work/t9/dec/eos_menu_0.tsv 213`.
- **Draw order (observed):** the op-47 selection invokes 48 00; draw/refresh
  the top bar; clear panel D; assemble “Did not activate..” in the top bar;
  at x 201 draw “Need to place” y 20, “Command and” y 29 and
  “Logistic Mods” y 38; draw “Ok..” at y 177 and show slot 7.
- **Slots and keys (observed):** slot 7 1x1 “Ok..” returns to the grid and
  placement, 41 00 + 45 00.  Segment 214 is the representative's observed
  next scene with those calls.
- **Sound (observed):** none in this scene.

## Rows for screens.tsv

```tsv
op	name	group	scene	reached	draws	slots	keys	sound	confidence	evidence	comment
35	screen_35	construction	ac331ff673ff	rec	top bar; title Select A New Class; clear panel D; Advanced.., icon, class items	s7 1x1 -> screen_35; s8 1x9 -> screen_35	s7 -> page switch; s8 c0-8 -> 41+42	-	observed	scenelog segment eos_menu_2.tsv 226	42 New Class entry
37	screen_37	construction	bef60f85bc76	rec	top bar/title; clear panel D; More..; up to 16 module names; Tools Menu	s7 1x1 -> screen_37; s8 1x8 -> screen_37; s9 1x2 -> screen_37	s7 -> next page; s8 -> $60; s9 c0 -> 31, c1 -> $60+1	-	observed	scenelog segment eos_menu_0.tsv 188	-
40	screen_40	construction	dd8029064736	rec	clear bar; full outer frame; clear panels C,D; title; station icon and New label	s7 1x1/card -> screen_40	s7 c0 -> 41+45 or 41+42	128,1,128	observed	scenelog segment eos.tsv 15	one card per station
41	screen_41	construction	6de6dd4ca0d0	rec	separator, top bar, grid and right frames; 45 module panel; grid cells and module picture	s10 12x12 -> screen_41	s10 -> 47 or 48	-	observed	scenelog segment eos.tsv 16	also draws 45 00
42	screen_42	construction	4875d1b359e0	rec	top bar; station/grid; Space Station, class, size, start, crew, orbit; New Class and Tools Menu	s7 1x2 -> screen_42	s7 c0 -> 35, c1 -> 31	128,1,144	observed	scenelog segment eos_menu_2.tsv 225	op 42 follows 41 in scene
44	screen_44	construction	803deb7b8f43	rec	top bar/grid; Life, Galley and Power Have/Using totals; Place Mod	s7 1x1 -> screen_44	s7 c0 -> 45	128,1,144	observed	scenelog segment eos_menu_2.tsv 443	op 44 follows 41 in scene
45	screen_45	construction	5f46dc7c658f	rec	top bar; clear panel D; module name/picture; crew/support/power, Buy, COH; action menu	s7 1x4 -> screen_45	s7 c0 -> place, c1 -> rotate, c2 -> 37, c3 -> 31	-	observed	scenelog segment eos_menu_0.tsv 200	also has 1x2 form
47	screen_47	construction	d46ebcbfb3d1	rec	grid placement picture; module, purchase, COH; Use for radio rows; optional Deliver	s7 1x3 -> screen_47; s8 1x1 -> screen_47	s7 -> 41+45 or 48; s8 -> Deliver	-	observed	scenelog segment eos_menu_0.tsv 212	representative has Support/Inactive
48	screen_48	construction	25809f6d94be	rec	top bar; Did not activate; Need to place Command and Logistic Mods; Ok..	s7 1x1 -> screen_48	s7 c0 -> 41+45	-	observed	scenelog segment eos_menu_0.tsv 213	-
```
