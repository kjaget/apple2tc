# EOS construction screen catalogue (P8 T11)

Draw order and text positions below are from the cited `scenelog.py segment`
output. **Observed** means present in that segment; **inferred** marks a route
or interpretation from `keys.tsv`, `vars.tsv`, or the screen/draw-op notes.
Coordinates are the logged text positions (x pixels, y rows). A slot's grid
dimensions and handler are those recorded in `keys.tsv` or the scene's
`set_slot`.

The rows at the end use `rec` for screens present in the recorded scene logs.
The screen calls can be nested: the scene assigned to an op may also draw
another screen, as noted below.

## 35 — Class / module choice

* **Observed — scene/drawing:** `ac331ff673ff`, `eos_menu_2` segment 226.
  Following the selection of slot 7 cell 0 on op 42, op 35 draws without a
  full-screen fill. `menu_bar n=02` draws the header band, its three captions
  (“Tools”, “Goodies”, “View” at x=8, 39, 81; y=2), and their top-bar slots.
  `clear_panel_d` clears the right panel. “Select A New Class” is printed at
  x=128, y=2; the panel offers “Advanced..” at x=201, y=16 and “Free Form”
  at x=218, y=32, with icon 00 at the latter choice. Slot 7 is set at
  x=199,y=15, 74x8; slot 8 at x=199,y=24, 74x15. No tone call occurs in this
  segment.
* **Inferred — values and slots:** the class is chosen from the list indexed
  by `station_class` at `$F46A`; `keys.tsv` says slot 7 switches class pages
  and slot 8 sets the class before drawing 41 and 42. The next segment
  (227) has only a key checkpoint, not a selection or screen call, so the
  class-choice destination is supported by `keys.tsv`, not that following
  segment.

## 37 — Module list

* **Observed — scene/drawing:** `bef60f85bc76`, `eos_menu_0` segment 188.
  After the handler for op 45, `menu_bar n=04` draws the header and the
  “Tools”, “Goodies”, “View” captions at x=8, 39, 81, y=2. `clear_panel_d`
  clears the right panel; “Select A New Module” is at x=128, y=2 and
  “More..” at x=201, y=16. The module list follows at x=201, y=25, 34, 43,
  52, 61, 70, 79 and 88; this example displays “Command”, “Logistics”,
  “Station Power”, “Life A”, “Life B”, “Galley & Gym”, “Short Connector”
  and “Long Connector”. “Tools Menu” is at x=201, y=97. No tone call is
  logged.
* **Observed — values:** the entries are printed from `$F3C0`; `vars.tsv`
  names this module record buffer `module_buf`. In this scene the relevant
  item names are the strings shown above.
* **Inferred — slots:** slot 7 (one cell) advances the list; slot 8 selects
  a listed module and returns to the screen that opened the list (45, 50 or
  52); slot 9 returns to 31, or its second cell enters the caller's
  Activities branch. Segment 189 has only a key checkpoint, with no `S` or
  screen call, so these destinations come from `keys.tsv`.

## 40 — What Space Station?

* **Observed — scene/drawing:** `dd8029064736`, `eos` segment 15. The segment
  begins with the previous op-31 selection and its tone (`06`: count 128,
  d1=1, d2=128). Op 40 clears the top bar with `menu_bar n=00`, draws the
  large framed/filled area (x=4..274, y=12..189), clears panels C and D,
  prints “What Space Station?” at x=8, y=16, then draws icon 00 and the
  centered “New” at x=16, y=50. Slot 7 is set at x=11,y=32, 31x24.
* **Observed — value:** the “New” string is printed from `$F460`;
  `vars.tsv` calls this `station_name` and shows “E 100” as a value written
  by the station choice, while marking the interpretation of that field as
  a hypothesis. This observed scene displays “New”.
* **Observed — slot/next scene:** the next scene, `eos` segment 16, selects
  slot 7 cell 0 on op 40 and draws 41 and 45. `keys.tsv` describes this slot
  as one cell per station and says a choice proceeds to 41+45 or 41+42;
  this run shows the 41+45 path.

## 41 — Station grid

* **Observed — scene/drawing:** `6de6dd4ca0d0`, `eos` segment 16. In this
  response to the op-40 selection, op 40 first draws a narrow fill
  (x=193..197, y=12..189) and `menu_bar n=01` redraws the top-bar captions
  and slots. It clears panel C, then `screen_41 a=00` sets slot 10
  (x=14,y=17, 13x13 cells, dx=dy=14, grid BB). Op 45 is also drawn in this
  segment: panel D is cleared, “Solar Collector” is printed at x=128,y=2,
  a module picture is built and drawn at x-byte 29,y=17, followed by the
  crew/life/GGym/power and cost/cash fields and the “Place...”, “Rotate It”,
  “New Module” and “Tools Menu” entries. Slot 7 is set at x=199,y=150,
  74x8, grid 03. No tone call is logged in the segment.
* **Observed — values:** `Solar Collector` is read from `$F3C0`
  (`module_buf` in `vars.tsv`). The log prints numeric values from `$F3D2`,
  `$D97D`, `$F3DC` and `$F012`; only `$F012` is named in `vars.tsv`
  (`cur_player_cash32`, shown next to “COH”). The scene's labels identify
  crew, life, G.Gym, power, “Buy” and “COH”; no field meaning is assigned
  here to the other numeric pointers.
* **Observed — slot/next scene:** the grid is selectable through slot 10.
  In `eos_menu_0` segment 212, a selection of cell 35 on op 41 is followed
  by op 47. The `keys.tsv` evidence also records cells 05, 11, 13, 15, 16,
  22, 23, 24 and 35 leading to 47, and cells 00, 04 and 14 leading to 48;
  it explicitly says the mapping of other squares is not understood.

## 42 — Class info

* **Observed — scene/drawing:** `4875d1b359e0`, `eos_menu_2` segment 225.
  The segment first redraws the grid (41) and then draws 42 over the right
  panel; `menu_bar n=01` draws the top-bar captions and slots and
  `clear_panel_d` clears the panel. The panel prints “Space Station” at
  x=128,y=2, “E 100” at x=199,y=2, then “Free Form” at x=202,y=34 and
  “120m x 120m” at x=202,y=43. A `print_quarter` call precedes “Start”,
  “Spring” and “1996” at y=52; the panel also prints crew counts, “/Orbiting:”,
  “Low Earth”, “Earth” and “Sys”. “New Class” and “Tools Menu” appear at
  y=168 and y=177. Slot 7 is set at x=199,y=167, 74x8, grid 01. The tone
  (`06`: count 128, d1=1, d2=144) is from the preceding op-31 selection in
  this segment.
* **Observed — values:** “E 100” is printed from `$F460` (`station_name`).
  “Free Form” is the class named by `station_class` at `$F46A` in
  `vars.tsv`. `print_quarter` and numeric/string calls produce the displayed
  date, counts and orbit labels; the log's other pointers are not given
  additional meanings here.
* **Observed — slot/next scene:** `keys.tsv` records slot 7 cell 0 -> 35 and
  cell 1 -> 31. The next scene, `eos_menu_2` segment 226, selects slot 7
  cell 0 on op 42 and draws 35.

## 44 — Life / Galley / Power summary

* **Observed — scene/drawing:** `803deb7b8f43`, `eos_menu_2` segment 443.
  The segment has a tone (`06`: count 128, d1=1, d2=144) during the
  preceding op-31 selection, redraws the top-bar captions/slots with
  `menu_bar n=01`, clears panel D, and draws op 41's grid slot before the
  op-44 summary. The panel shows three groups: “/Living:” at x=201,y=20,
  “/Galley:” at y=54, and “/Power:” at y=88. Each group prints “Have” and
  “Using” counts and its Life, G.Gym or Pwr label. “Place Mod” is at
  x=201,y=177; slot 7 is x=199,y=176, 74x8.
* **Observed — values:** `vars.tsv` identifies `$F282` onward as
  `support_totals`, storing each category's demand and supply. The logged
  pairs are Life Have `$F284` / Using `$F282`, G.Gym Have `$F288` / Using
  `$F286`, and Power Have `$F28C` / Using `$F28A`.
* **Inferred — slot:** slot 7 cell 0 returns to 45, as recorded in
  `keys.tsv`. The following segment 444 has only a key checkpoint, not an
  `S` row or screen call.

## 45 — Place module

* **Observed — scene/drawing:** `5f46dc7c658f`, `eos_menu_0` segment 200.
  The run redraws the top-bar captions/slots with `menu_bar n=01`, clears
  panel D, and titles the right panel with the selected module (“Life B” at
  x=128,y=2 in this example). It draws the module picture at x-byte 29,
  y=17, prints the crew/life/G.Gym/power/cost/cash fields and the four
  entries “Place...”, “Rotate It”, “New Module” and “Tools Menu”. Slot 7
  is at x=199,y=150, 74x8, grid 03. The picture builder is logged as
  `build_picture m=4 s=0`; no tone call is logged.
* **Observed — values:** “Life B” is read from `$F3C0` (`module_buf`).
  The log prints `$F3DC` and `$F012` for the displayed buy/cash figures;
  `$F012` is the current player's cash variable in `vars.tsv`.
* **Observed — slot/next scene:** the chosen scene came from selecting a
  module in slot 8 of 37. In the next scene, `eos_menu_0` segment 201,
  slot 7 cell 0 on op 45 is selected and the grid selection is shown.
  `keys.tsv` gives the four-cell mapping: Place, Rotate, 37, 31; its
  two-cell form has 37 and 31. No destination screen is logged for the
  Place/Rotate actions in segment 201.

## 47 — Use for

* **Observed — scene/drawing:** `d46ebcbfb3d1`, `eos_menu_0` segment 212.
  The preceding grid selection calls `draw_46`, builds and draws the module
  picture, then op 47 clears panel D. “Life B” is at x=201,y=20; “To buy,
  you spent” and the cost/cash figures are at y=36,45,59. “Use for:” is at
  x=201,y=80. Two outlined choices, “Support” and “Inactive”, appear at
  y=94 and y=108; slot 7 is set at x=213,y=92, 57x9, grid 01, with the
  selection on Support. No tone call is logged.
* **Observed — values:** “Life B” is read from `$F3C0` (`module_buf`);
  the log prints the displayed cost from `$F3DC` and cash from `$F012`
  (`cur_player_cash32`).
* **Observed / inferred — slots:** the next scene, `eos_menu_0` segment 213,
  selects slot 7 cell 0 on op 47 and draws 48. The logged choice is thus
  the message path for this module. `keys.tsv` documents the other
  module-specific choices (Research/Commerce/Inactive or Support/Inactive)
  and possible returns to 41+45 or 48; only cell 0 is observed in its
  evidence. Slot 8 cell 0 is Deliver (inferred from `keys.tsv`).

## 48 — Placement failure message

* **Observed — scene/drawing:** `25809f6d94be`, `eos_menu_0` segment 213.
  After the op-47 selection, `menu_bar n=01` redraws the top-bar captions
  and slots and `clear_panel_d` clears the right panel. The heading reads
  “Did not activate..” at x=128,y=2; the body reads “Need to place”,
  “Command and” and “Logistic Mods” at x=201, y=20,29,38. “Ok..” is at
  x=201,y=177 and slot 7 is at x=199,y=176, 74x8. No tone call is logged.
* **Observed — slot/next scene:** the next segment, `eos_menu_0` segment
  214, selects slot 7 cell 0 on op 48 and draws 41 and 45. This agrees
  with `keys.tsv`'s Ok.. route back to the grid and placement screen.

## Rows for screens.tsv

```tsv
op	name	group	scene	reached	draws	slots	keys	sound	confidence	evidence	comment
35	screen_new_module	construction	ac331ff673ff	rec	menu_bar header and captions; clear_panel_d; class title, Advanced.., icon and Free Form	s7 1x1 -> 35; s8 1xN -> 35	s7 c0 -> toggle class page; s8 c0-8 -> 41+42	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos_menu_2.tsv 226; keys.tsv 35	Class destination follows keys.tsv; next segment 227 has no selection
37	screen_module_list	construction	bef60f85bc76	rec	menu_bar header/captions; clear_panel_d; module title, More.., module list and Tools Menu	s7 1x1 -> 37; s8 1xN -> 37; s9 1x1/1x2 -> 37	s7 c0 -> next page; s8 c0-7 -> caller ($60); s9 c0 -> 31, c1 -> $60+1	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos_menu_0.tsv 188; keys.tsv 37	next segment 189 has no selection
40	screen_stations	construction	dd8029064736	rec	clear top bar; frame/fill main area; clear panels C/D; What Space Station? and New	s7 1x1 per station -> 40	s7 station cell -> 41+45 or 41+42	06 80 01 80	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 15; next segment 16	Next segment shows cell 0 -> 41+45; tone precedes screen 40
41	screen_station_grid	construction	6de6dd4ca0d0	rec	fill grid area; set grid slot; draw module picture/details and placement choices	s10 12x12 -> 41; s7 1x4/1x2 -> 45	s10 c05,11,13,15,16,22,23,24,35 -> 47; c00,04,14 -> 48	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 16; keys.tsv 41	Observed scene also draws screen 45; other grid-cell mapping unknown
42	screen_class_info	construction	4875d1b359e0	rec	top-bar captions; clear panel D; station/class/date/crew/orbit details and two choices	s7 1x2 -> 42	s7 c0 -> 35; c1 -> 31	06 80 01 90	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos_menu_2.tsv 225; keys.tsv 42	Next segment 226 observes c0 -> 35; tone precedes screen 42
44	screen_life_galley	construction	803deb7b8f43	rec	top-bar captions; clear panel D; Life, G.Gym and Power have/using totals; Place Mod	s7 1x1 -> 44	s7 c0 -> 45	06 80 01 90	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos_menu_2.tsv 443; keys.tsv 44	Tone precedes screen 44
45	screen_place_module	construction	5f46dc7c658f	rec	top-bar captions; clear panel D; module picture/details and Place, Rotate, New Module, Tools Menu	s7 1x4/1x2 -> 45	s7 c0 -> place; c1 -> rotate; c2 -> 37; c3 -> 31 (2-cell: c0 -> 37, c1 -> 31)	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos_menu_0.tsv 200; keys.tsv 45	Next segment 201 observes c0 handler and grid selection
47	screen_module_use	construction	d46ebcbfb3d1	rec	draw_46 and module picture; clear panel D; cost/cash and Use for choices	s7 1x3/1x2/1x1 -> 47; s8 1x1 -> 47	s7 cell -> set use, then 41+45 or 48; s8 c0 -> Deliver	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos_menu_0.tsv 212; keys.tsv 47	Next segment 213 observes c0 -> 48; other cell routes are not observed
48	screen_place_failed	construction	25809f6d94be	rec	top-bar captions; clear panel D; Did not activate.. message and Ok..	s7 1x1 -> 48	s7 c0 -> 41+45	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos_menu_0.tsv 213; keys.tsv 48	Next segment 214 observes c0 -> 41+45
```
