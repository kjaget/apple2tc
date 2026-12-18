# EOS: activities and finance screens (P8 T12)

`Observed` means a scene-log segment contains the call/text/selection;
`inferred` means the routing or value name comes from `keys.tsv`,
`drawops.tsv`, or `vars.tsv`. Positions are pixel x and text-row y. The
`screen_xx 00` calls below draw; nonzero calls handle a selection.

## 36 — screen_36 (world picker)

- **Observed, draw order:** segment 445 first has the preceding probe screen's
  “Probe is launched. Select World to Expl…” text; `screen_36 00` then clears
  panel D, draws the selected world (icon 1A and “Earth”), the Lagrange-point
  markers and labels at x=218, y=33/43, “The Moon” at y=53, and the “New
  Planet” option at x=201/225, y=168. Segment 446 redraws this picker with
  “Mars”, “Phobos”, and “Deimos”.
- **Observed slots:** slot 8 is a 1x3 world list; slot 9 is a 1x1 “New
  Planet” choice. Slot 7 is the non-grid world heading. **Observed route:**
  segment 446 selects slot 9 cell 00; `screen_36 01` redraws the picker with
  Mars. The world-list selection's destination is not shown in these
  segments; no `keys.tsv` row documents op 36's selection.
- **Observed sound:** the slot-9 selection in segment 446 calls tone
  `128,1,176`; none in the initial picker segment.

## 38 — screen_38 (activities)

- **Observed, draw order:** in segment 444 `screen_51 00` draws the demand and
  module-activity information first (see 51 below). `screen_38 00` then draws
  the top menu bar and clears panel D; it prints “Select A New Activity” and
  the 16 activity names in a one-column list at x=215, y=16 onward. It prints
  “Tools Menu”, “Modules..”, and “Advertise..” at x=204, y=160/169/178.
- **Observed slots:** top-bar slots 0–2 are handlers 31/33/34; slot 7 is a
  1x16 list (handler 38) and slot 8 is a 1x3 list (handler 38). **Observed
  selection:** the segment draws the initial slot-7 selection, but contains no
  subsequent selection. No `keys.tsv` row documents op 38's destinations.
- **Observed sound:** no tone call in segment 444.

## 50 — screen_50 (charging)

- **Observed, draw order:** segment 520 clears panel C, frames the module and
  charging panels, draws the module picture, then prints the module name,
  percent used last quarter, use in commerce, operating cost, charging
  control, last-quarter charge/cost, expected/received income, total
  operating cost and profit. The charging controls are “Chrg Up” and “Chrg
  Dn”; the scene then calls `screen_37 00` and draws the module list.
  Printed values come from the operands shown in the log (`008C`, `0080`,
  `F3E0`, `0084`, `0082`, `0088`, `F3E4`, `D0C0`–`D0CC`); these addresses
  are not named in the permitted `vars.tsv` rows.
- **Observed slots/routes:** slot 10 is 2x1 (handler 50), the Up/Down charge
  controls. The following module list is screen 37, not a slot owned by
  screen 50. **Inferred from `keys.tsv`:** its cells adjust the current
  module's charge.
- **Observed sound:** the incoming Tools-menu selection calls tone
  `128,1,128` in segment 520.

## 51 — screen_51 (demand and index)

- **Observed, draw order:** segment 444 draws two framed panels at
  x=8–188, y=15–58 and 62–186; four colored demand swatches and the labels
  “Demand / Up over 10%”, “Up or Even”, “Down”, and “Down over 10%”; then
  “Energy / Demand” and “Energy / Index” with values 217.4 and 17.4 at
  y=84/93. It prints “Modules In Activity:” and the active module details.
  The logged numeric calls use `F410` and `D0D0`; `vars.tsv` names `D0D0`
  `demand_change`.
- **Observed slots/routes:** this call is followed by screen 38, whose slots
  7 and 8 own the activity list. No separate screen-51 selection was logged;
  no `keys.tsv` row documents one.
- **Observed sound:** no tone call in segment 444.

## 52 — screen_research (research goal)

- **Observed, draw order:** segment 602 clears panel C and frames the module
  panel, draws the selected module picture and name, then prints research
  use, operating cost, last-quarter use/cost, total operating cost,
  “Enhncmnts” and “Breakthrus”, and the “Research Goal:” indicators. The
  numeric operands are `0080`, `F3E0`, `0082`, `F3E4`, `0088`, `0084`, and
  `0086`; these printed values have no names in the permitted `vars.tsv`
  entries. It then calls `screen_37 00` and draws the module list.
- **Observed slot:** slot 10 is 1x2 (handler 52). **Inferred from `keys.tsv`:**
  cell 0 is Enhncmnts and cell 1 Breakthrus. The following module list is
  screen 37.
- **Observed sound:** the incoming Tools-menu selection calls tone
  `128,1,128` in segment 602.

## 53 — screen_53 (technology level)

- **Observed, draw order:** segment 445 draws the same two framed panels and
  colored swatches as 51, but lists Technology D/C/B/A. It prints the
  selected technology's “Tech Level” and “Tech Points” (logged operands
  `0085` and `0080`), followed by “Modules In Activity:” and its module
  details. `screen_38 00` then draws the activity menu (the same list
  described for 38). The numeric addresses are not named in the permitted
  `vars.tsv` rows.
- **Observed slots/routes:** top-bar slots 0–2 and activity slots 7 (1x16)
  and 8 (1x2) are set by the following screen 38 call. No separate
  screen-53 selection was logged.
- **Observed sound:** no tone call in segment 445.

## 56 — screen_56 (EOS Bank)

- **Observed, draw order:** segment 35 clears panel D, draws the top menu,
  outlines the four account-value rows and the five-item bank menu, then
  prints Cash/O/Hand, Savings (7%), Loans (10%), Loan Limit and their values
  at x=201 onward. The values come from `F012` (current-player cash),
  `F01A` (savings), `F01E` (loan), and `D0F4` (loan limit), named in
  `vars.tsv`.
- **Observed slot:** slot 8 is 1x5 (handler 56): Deposit, Withdrawal, Pay
  Loan, Make Loan, Leave Bank. **Routing from `keys.tsv`:** cell 4
  -> `31 00`, cell 3 opens the loan screen, and says cells 0–2 were not
  selected in its probe. Its loan screen has slot 7, 3x1: Up/Down adjust
  `D0D8` (`loan_amount`); Ok.. makes the loan. The loan form is not drawn
  in this selected segment.
- **Observed sound:** entering from Goodies calls tone `128,1,176` in
  segment 35.

## 64 — screen_64 (probes)

- **Observed, draw order:** segment 12 draws the top bar and two framed
  panels, “Probe / Dir / Planet / Orbit / ETA” headings and column rules,
  then the probe-launch instructions, cash, and Launch Probe / List Forward /
  List Backward / Tools Menu choices. It fills the list area and column
  dividers afterward. The cash value is printed from `F012` (`cur_player_cash32`
  in `vars.tsv`).
- **Observed slots/routes:** top-bar slots 0–2; slot 7 is 1x4 when launch is
  available and 1x3 otherwise (handler 64). `keys.tsv` reports Launch Probe
  -> `36 00`, list forward/backward stay on or redraw the list, and Tools
  Menu -> `31 00`; the probe launch selection was not seen in that key
  probe. In segment 445 of `s-s44-3106`, the Launch Probe path is observed:
  `64 01` is followed by `36 00`.
- **Observed sound:** no tone call in segment 12.

## 65 — screen_65 (shuttle mission)

- **Observed, draw order:** segment 365 draws the top bar, the three shuttle
  mission panels and column headings (Launch, Own, Ton), then the shuttle
  rows with name, launch cost, date, mission and tonnage. It immediately
  calls `screen_66 00`, which draws the module picture/details, the shuttle
  cargo area, and Load Module / list / New Module / Tools Menu choices.
  Logged values include `F451`, `A7AA`, and `0088`; their names are not in
  the permitted `vars.tsv` entries. **Inferred source:** the displayed
  module data uses the working module record at `F3C0` (`module_buf`,
  `vars.tsv`).
- **Observed slots/routes:** slot 10 is 1x8 (handler 65), for shuttle rows.
  `keys.tsv` reports selecting a shuttle row -> `66 00`. Screen 66 sets
  slot 7 for its module/list choices.
- **Observed sound:** the incoming Tools-menu selection calls tone
  `128,1,128` in segment 365.

## 66 — screen_66 (load module)

- **Observed, draw order:** segment 366 redraws the shuttle row and cargo
  information, then the shuttle list and its dividers, module picture and
  detail rows (“Uses”, “Buy”, cash). Data operands include `F451`, `A7AA`,
  `0088`, `E814`, `F3D6`, `F3DC`, and `F012`; `F012` is current-player cash.
- **Observed slots/routes:** slot 7 is 1x5 or 1x4 (handler 66), and slot 10
  is the 1x8 shuttle list (handler 65). `keys.tsv` reports cell 0 reloads
  `66 00`, list forward/backward, New Module -> `37 00`, Tools Menu ->
  `31 00`; its probe observed cell 3 followed by `31 00`, so the cell index
  for those labels varies with the displayed 1x4/1x5 layout.
- **Observed sound:** no tone call in segment 366.

## 6A — screen_6A (trade modules)

- **Observed, draw order:** segment 556 clears panel D, draws a module
  picture/details and the selected module name (“Solar Collector” in the
  trace), then its Adds/Uses rows, shuttle readiness, and “Leave Trading”.
  Numeric operands include `E282`, `F3D6`, and `E006`. **Inferred source:**
  the selected module record is `F3C0` (`module_buf`, `vars.tsv`).
- **Observed slots/routes:** the trace sets slot 7 as 1x1 (handler 6A),
  with the selection on the “Leave Trading” row. No subsequent selection is
  in this segment. `keys.tsv` hypothesizes a two-choice Trade Now/Leave
  Trading slot; that layout/destination was not confirmed by this trace.
- **Observed sound:** entering from Goodies calls tone `128,1,176` in
  segment 556.

## 6B — screen_6B (trade technology)

- **Observed, draw order:** segment 556 clears panel D and draws the top
  bar, “Trade Tech”, current technology (“Energy”), and the offered
  technology/level. It draws Trade.., the Up and Down buttons, and Trade
  Now / Leave Trading. The offer amount is read at `E016`
  (`trade_level_number`, `vars.tsv`); `E012` supplies the displayed tech
  letter in this trace.
- **Observed slots/routes:** slot 7 is 2x1 (handler 6B) for Up/Down; slot 8
  is 1x2 (handler 6B) for Trade Now / Leave Trading. `keys.tsv` reports
  Up/Down adjust the amount; cell 0 -> `6E 00`, cell 1 -> `37 00` and
  `50 00`.
- **Observed sound:** entering from Goodies calls tone `128,1,176` in
  segment 556.

## 6C — screen_6C (trade cash)

- **Observed, draw order:** segment 555 draws the top bar and “Trade Cash”,
  then Cash/O/Hand and Trade amounts, the Up/Down buttons and Trade Now /
  Leave Trading. Cash is read from `F012` (`cur_player_cash32`); the offer
  amount is `E020` (`trade_cash_amount`), both named in `vars.tsv`.
- **Observed slots:** slot 7 is 2x1 (handler 6C) for Up/Down; slot 8 is
  1x2 (handler 6C) for Trade Now / Leave Trading. No `keys.tsv` row for
  op 6C documents the selection destinations, and none was selected in
  this segment.
- **Observed sound:** entering from Goodies calls tone `128,1,176` in
  segment 555.

## 6E — screen_6E (trade with player)

- **Observed, draw order:** segment 500 calls `screen_6E 00`, clears panel
  D, prints “Trade With..”, then draws four player icons (3D) and the
  player names at x=214, y=40/56/72/88.
- **Observed slots/routes:** slot 7 is 1x4 (handler 6E), one row per player.
  `keys.tsv` reports cells 0–3 are players 1–4; cell 3 was followed by
  `41 00` and `45 00`.
- **Observed sound:** no tone call in segment 500.

## Rows for screens.tsv

```tsv
op	name	group	scene	reached	draws	slots	keys	sound	confidence	evidence	comment
36	screen_36	activities	a45c7dd709e4	path	Clears panel D; selected-world icon/name and rows; world markers, names, New Planet.	s8 1x3 -> 36; s9 1x1 -> 36	s9 c0 -> 36 01 (Mars redraw); s8 destination not seen	tone 128,1,176	observed	s-s44-3106.tsv segments 445-446	-
38	screen_38	activities	f451421cb05a	path	Menu bar; Select A New Activity and 16 names; Tools Menu, Modules.., Advertise..	s7 1x16 -> 38; s8 1x3 -> 38	s7 c0-15/s8 c0-2 -> not observed	-	observed	s-s44-2378.tsv segment 444	Composed after screen 51
50	screen_50	activities	e014061260f8	rec	Clears panel C; framed module picture, usage/cost and charging controls; quarter income/expense values.	s10 2x1 -> 50	s10 c0/c1 -> adjust charge	tone 128,1,128	observed	eos_menu_0.tsv segment 520	Then screen 37 module list
51	screen_51	activities	f451421cb05a	path	Framed demand swatches and labels; Energy Demand/Index values and active-module details.	s7/s8 belong to following 38 menu	-	-	observed	s-s44-2378.tsv segment 444	Then screen 38
52	screen_research	activities	80464808c96d	rec	Clears panel C; framed module picture, research/cost values, Enhncmnts/Breakthrus goal indicators.	s10 1x2 -> 52	s10 c0/c1 -> Enhncmnts/Breakthrus	tone 128,1,128	observed	eos_menu_0.tsv segment 602	Then screen 37 module list
53	screen_53	activities	d37290f45573	path	Framed technology D/C/B/A swatches and Tech Level/Tech Points; active-module details.	s7/s8 belong to following 38 menu	-	-	observed	s-s44-5318.tsv segment 445	Then screen 38
56	screen_56	activities	a2de5daec0b6	rec	Top menu; account-value panel and bank choices Deposit, Withdrawal, Pay Loan, Make Loan, Leave Bank.	s8 1x5 -> 56; s7 3x1 -> 56	s8 c4 -> 31; c3 -> loan form; s7 00/10 adjust, 20 make loan	tone 128,1,176	observed	eos_menu_0.tsv segment 35	Loan form not drawn in this segment
64	screen_64	activities	df6b034e586b	rec	Top bar; framed probe table/headings and dividers; launch instructions, cash and probe/list/tools choices.	s7 1x4 or 1x3 -> 64	s7 c0 -> 36; c1/c2 list; c3 -> 31	-	observed	eos.tsv segment 12	Launch route also in s-s44-3106 segment 445
65	screen_65	activities	5b2aa6d1f907	rec	Three framed shuttle columns; mission rows with name, cost, date, mission and tonnage; then screen 66.	s10 1x8 -> 65	s10 row -> 66	tone 128,1,128	observed	eos_menu_2.tsv segment 365	Screen 66 draws immediately after
66	screen_66	activities	a8e3525ae8a0	rec	Shuttle/cargo panel and list; module picture/details, Uses, Buy and cash.	s7 1x5 or 1x4 -> 66; s10 1x8 -> 65	s7 c0 -> 66; c3 observed -> 31; New Module -> 37 per keys.tsv	-	observed	eos_menu_2.tsv segment 366	Cell mapping varies with layout
6A	screen_6A	activities	7320ad56fc52	path	Module picture/details, Adds/Uses rows and shuttle status; Leave Trading.	s7 1x1 -> 6A	s7 c0 -> not observed	tone 128,1,176	observed	s-s6B-13921.tsv segment 556	keys.tsv two-choice layout is hypothesis
6B	screen_6B	activities	4b6facdfd05d	rec	Top bar; technology and offer; Trade, Up/Down and Trade Now/Leave Trading.	s7 2x1 -> 6B; s8 1x2 -> 6B	s8 c0 -> 6E; c1 -> 37 and 50; s7 adjusts level	tone 128,1,176	observed	eos_menu_0.tsv segment 556	-
6C	screen_6C	activities	721048ff5aa1	path	Top bar; cash/offer values; Trade, Up/Down and Trade Now/Leave Trading.	s7 2x1 -> 6C; s8 1x2 -> 6C	s7 Up/Down, s8 c0/c1 -> not observed	tone 128,1,176	observed	s-s6B-2546.tsv segment 555	No keys.tsv row for 6C
6E	screen_6E	activities	a55cd36ba231	rec	Trade With.. and four player icons/names.	s7 1x4 -> 6E	s7 c0-3 -> players 1-4; c3 -> 41 and 45	-	observed	eos_menu_2.tsv segment 500	-
```
