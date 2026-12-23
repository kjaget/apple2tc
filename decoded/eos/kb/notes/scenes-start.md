# EOS: screens of the group `start` (P8 T10)

Group `start`: start, turn, top bar, View. Ops 30 31 33 34 39 3A 3B 49 57 5B 5C
61 68 69 6F 70 71 72 73 76 77 (21 rows). Each statement is marked **observed**
(a decoded log shows it) or **inferred** (read from code or from `keys.tsv`).

## 0. How to see it again

* The decoded logs are `$WORK/t9/dec/<run>.tsv`. A scene is one segment:
  `python3 tools/re/scenelog.py segment $WORK/t9/dec/<run>.tsv <seg>`. The `sig`,
  run and seg of each scene are in `scenes.tsv`; the rows below name them.
* Text positions are `text_at x y` (x in pixels, y in rows); `text_at_down x dy`
  moves y down by dy. A `text` row of the log is the string that was drawn.
  "list L item I" is `get_list_item L I` + `print_item`.
* Colours are the `c` byte of op 00 (`set_colours`): `55` is what every right
  panel is cleared with, `00` is what its texts are drawn with (observed in
  every scene below); I do not name the colours. `clear_panel_d` (op 0D) is
  the right panel `x 198-274`, `clear_panel_c` (op 0C) the left panel
  `x 8-188` (observed from the fills that follow; the exact rectangles are
  inside the ops).
* Slot grid byte: high nibble = columns - 1, low nibble = rows - 1 (`01` is
  1x2, `03` is 1x4, `08` is 1x9, `20` is 3x1). A selection cell is
  `column << 4 | row`.
* The tone of a selection (`screen_xx a=01` then `tone count d1 d2`) is in the
  "sound" lines. Where the tone depends on the slot, the table is from every
  decoded log (observed).
* Common shape of a selection (observed): the box is erased (`xor_rect`), a
  `select slot cell op` row, then the handler `xx 01`, then the next screen.

## 1. Start: 5B, 5C (and the loading screens 6F, 30)

### 5B  Start A.. (`screen_start`)

Scene `6c2f154f50af` (eos seg 1, polls 1), reached `rec`.

* Before it (observed, eos seg 0): the television question is on the hi-res
  page: a full-screen fill (op 01 `0,0-279,191`, frames 1901 and 1924), nested
  frames `x 5-191, y 13-188`, the right panel `x 198-274, y 12-189`, the line
  "Earth Orbit Station (C)1983,87 Karl Bu..." at (10,2) and "What type of
  Television? (C) COLOR (B) B & W" at (201,20)-(201,49). 5B draws over the
  right panel only; the rest stays.
* Draws (observed): `set_colours 55`, `clear_panel_d`; texts at x 201: "Start A.."
  y 20 (list 0 item 1), "New Game" y 31 (item 10), "Old Game" y 40 (item 11);
  `set_slot 7` at (199,30) 74x8, dy 9, grid `01` (1x2), handler 5B;
  `set_selection` (199,30)-(273,38) cell 0; `xor_rect` of that box.
  No top bar is drawn.
* Slots: s7 1x2 -> 5B.
* Keys (observed, 466 selections in the decoded logs): s7 c0 New Game ->
  `5C 00`. s7 c1 Old Game: selected once (`x-main-61` seg 8, frame 2132), no screen op
  follows in the segment; the load of a saved game is not drawn by a screen
  op (inferred from `bytecode.md` 4, not read).
* Sound: none.

### 5C  Missions (`screen_missions`)

Scene `b70f8602b5c4` (eos seg 2, polls 2) is the first `5C 00`; the list itself
is drawn in the next segment, scene `3a957cdeca4f` (eos seg 3, no `screen` call:
it is the continuation of `5C 00` after the key). Reached `rec`.

* Seg 2 (observed): `5B 01` then `5C 00`: `menu_bar 00` (clears the top bar),
  `ask_choice a=03` (op 5A, a text prompt until key): `clear_panel_d`; "I Need
  The" (201,24) item 7; "Archive Disk" (201,33) item 9; "Ok.." (201,177)
  item 68; `xor_rect` (199,176)-(273,185). The game asks for the disk with the
  missions; key 3 is the Ok..
* Seg 3 (observed): `clear_panel_d`, "Wait.." (201,18) item 72, again
  `clear_panel_d`; then the list: a rule `fill_rect` (199,91)-(273,91);
  "Missions.." (201,16) item 12; "Make M-Disk" (201,95) item 4;
  `set_slot 8` (199,94) 74x8 grid `00` handler 5C; `fill_rect` (199,27)-(273,90)
  to clear; then seven names with `print_str p=F500` at (201, 27 + 9 k):
  Research, Dry Dock, Shuttle!, Mars Rescue, Lunar Base, Space Colony, Search
  Life; `set_slot 7` (199,26) 74x8 dy 9 grid `06` (1x7) handler 5C;
  `set_selection` (199,26)-(273,34); `xor_rect`. The mission name strings are at
  `$F500` (the string is copied there from the disk; inferred, `news_text`
  shares `$F500` in `vars.tsv`).
* Slots: s7 1x7 -> 5C; s8 1x1 -> 5C.
* Keys: s7 c0-c6 choose a mission (observed: 131, 69, 100, 45, 11, 7, 101
  selections of cells 0..6). The `5C 01` handler draws `menu_bar 00` and
  "Loading " (9,2) item 13 + the mission name (49,2) (`print_str p=F500`, eos seg
  4), then `ask_choice a=02` "I Need The" / "Mission Disk" / "Ok.." (same layout as
  above), then "Wait..", then `30 00` and `6F 02` and `3A 00` (eos seg 5). s8 c0
  Make M-Disk: selected once, no screen op follows; the routine is not read
  (inferred only from the text).
* Sound: none.

### 30  Wait.. (`screen_30`)

Scene `1fb082df14c5` (eos seg 23, polls 23, first `30 00`), reached `rec`.

* Draws (observed): `set_colours 55`, `clear_panel_d`, `set_colours 00`; "Wait.."
  at (201,18) (list 0 item 72); then op 60 (`init_screens a=00`) runs inside it
  (the log shows `60` at depth 3, frames 12031 to 14449, about 2400 frames of work). No slot, no selection.
* It is the waiting screen between the quarter work and the next screen: in
  eos seg 23 `3A 01` (Next Quarter) ran `5E` four times (the fills
  `clear_panel_d`/`clear_panel_c` at frames 11879-11995 are `5E`'s, not 30's),
  then `30 00`, then `69 02` (EOS News), then `3A 00` (observed). In eos seg 5 it
  follows the mission load and precedes `6F 02`. At the end of a mission it is
  followed by `61 02` instead of `69 02` (14 times in the decoded logs, e.g.
  `x-m00-2798` seg 21).
* Keys: none. Sound: none.
* No `30 01` is drawn in any log.

### 6F  Mission Goal (`screen_6F`)

Scene `813c7b238b35` (eos seg 5, polls 5, first `6F 00`), reached `rec`. The
op has two drawings (observed):

* **`6F 00` at the start of the game** (eos seg 5, frame 3787): `clear_panel_c`;
  rule `fill_rect` (8,31)-(188,32) (c 55); a header "MESSAGE FROM EOS
  CENTRAL.." at (28,21) (print_item_wrap list 6 item 16, c 55) drawn four times, each time followed
  by three tones `160,1,96`, `160,1,128`, `160,1,96` and then the header
  rectangle (12,20)-(184,30) erased; then the letter in list 6 items 17-21 at x 14 from y 38
  in steps of 9 (wrapped by word): "I welcome you to the Federation of Earth Orbit
  Stations. You have been chosen to become a Space Director because of your
  abilities to build a profitable space business. The creation of private
  enterprise in space is our goal. Once you have achieved this objective, we
  encourage you to develop advanced technology and colonize the rest of our star
  system." signed "Robert Kann" (14,165), "Director of the Federation" (14,174). No slot
  follows: the next draw is `30 00` after the mission load.
* **`6F 02` after the load** (eos seg 5, frame 9121, `Mission Profile`): `clear_panel_c`,
  the same rule, "MISSION PROFILE" (14,21) (list 6 item 25), the text "You have started the
  <mission name> Mission. Summary of the mission: You have two years to build a space
  station in Earth Orbit. After developing a steady income, research for
  technology points. The Space Director with the most technology points by
  Spring 1998 is declared winner." The name comes from
  `print_str_wrap p=4000` ("Research" in eos, "Shuttle!" in `s-s44-1069`; the year
  and "two years" are those of these two runs only). No button; `3A 00` follows after about 75 frames.
* **`6F 00` from the View menu** (`s-s44-1069` seg 447, path): the same
  MISSION PROFILE text, then `clear_panel_d`, the box lines `fill_rect`
  (8,162)-(188,163) and (8,166)-(188,179), "Exit Profile" at (122,170),
  `set_slot 10` (116,167) 72x11 grid `00` handler 6F.
* Which text `6F 00` draws (letter or profile) depends on state; the code was not read to find
  the flag (hypothesis: a flag that is set before the first game screen).
* Slots: s10 1x1 -> 6F (View form only).
* Keys: s10 c0 Exit Profile -> `31 00` (observed, 5 selections in the
  decoded logs, `s-s44-1118`, `s-s44-1114`, `s-s44-1069`, `s-s44-950`, `x-m00-663`).
* Sound: the three tones of the letter header (observed); `6F 01` plays none.

## 2. The turn: 3A, 3B, 57, 61, 69

### 3A  Players (`screen_3A`)

Scene `8b76f006ae54` (eos seg 21, polls 21), reached `rec`.

* Draws (observed): `menu_bar 00` (clears the bar); at (9,2) "It is now " (list 0 item 79),
  `print_quarter q=1 n=8` giving "Spring " at x 53, then
  the year (`print_num p=A7AA n=3`, "1996 ") at x 88; `set_colours 55`, `clear_panel_d`;
  "Players" at (201,20) (item 53) and ".." (item 76) at x 242; `set_slot 7`
  (199,32) 74x15 dy 16 grid `03` handler 3A; `set_selection` (199,32)-(273,47);
  for each of the four players an icon (`draw_icon 3D`) at (199, 33 + 16 k) and
  the player name (`print_str p=F000`, `text_at_down 214 7`) at x 214,
  y 40, 56, 72, 88 ("Player 1", then "New Player" for unused records);
  "Next Quarter" (201,117) (item 78); `set_slot 8` (199,116) 74x8 grid `00`
  handler 3A; `show_selection`, `xor_rect` (199,32)-(273,47).
* Slots: s7 1x4 -> 3A; s8 1x1 -> 3A. The top bar is not drawn (the bar of
  the previous screen is cleared by `menu_bar 00`).
* Keys (observed, decoded logs): s7 c0-c3 select a player; c1, c2, c3 always lead
  to `3B 00`, c0 to `3B 00` (303 times) or, when the player is already typed, to
  `57 02` then `31 00` (163 times) or `3A 00` (2). `keys.tsv` says "redraw 3A 00" for the typed case;
  the logs show the income summary and the Tools Menu (code `$B638-$B66F`, not
  re-read; see the comment of the 3B row). s8 c0 Next Quarter: `5E` x4, `30 00`, `69 02`,
  `3A 00` (1382 times); or `30 00`, `61 02` at the end of a mission (14); 21 times four
  `41 00` redraws (computer players' stations; not followed further).
* Sound: tone 128,1,192 on `3A 01` (observed, 2335 times).

### 3B  Player Type? (`screen_3B`)

Scene `0b2d6d298c57` (eos seg 6, polls 6), reached `rec`.

* Draws (observed): `clear_panel_d`; "Player Type?" (201,20) (item 43); "New Player"
  (201,34) (item 44); "Computer" (201,43) (item 45); `set_slot 7` (199,33) 74x8
  dy 9 grid `01` handler 3B; `set_selection` (199,33)-(273,41); `xor_rect`. No top bar.
  The scene starts with the `3A 01` selection and its tone.
* Slots: s7 1x2 -> 3B.
* Keys (observed): c0 New Player (sets the type to 1 and the name "Player n",
  `keys.tsv`) -> `3B 01`, `menu_bar 00`, `57 02` (which draws the bar, `39 01`) and `31 00` (244
  times, eos seg 7); c1 Computer (type 3) -> `3A 00` (442 times).
* Sound: tone 128,1,192 on `3B 01` (observed).

### 57  Income Summary (`screen_income_summary`)

Scene `7762c7348f20` (`s-s44-1111` seg 448, `57 00` from the View menu), reached
`rec` (the form `57 02` is drawn in `eos` seg 7, scene `ceec56ceea0c`, and 15
times in the recordings).

* Draws (observed): `menu_bar 01` (the bar), `clear_panel_c`, rule `fill_rect`
  (8,31)-(188,32), "INCOME SUMMARY" (14,21) (list 5 item 67); rows of label at x 14
  and a right-aligned number (`print_num_d1_right`, tenths with one decimal):
  y 39 "Last Qtr Cash/On/Hand" (`$F016` last_quarter_cash); y 52 "Expected
  Earnings" (`$D0E0`); y 61 "Actual Earnings" (`$D0E4`); y 70 "Operating
  Expenses" (`$D0E8`); y 81 "Profit Last Qtr" (`$D0EC`; the label becomes "Loss" when
  negative, `vars.tsv`); y 94 "This Qtr Cash/On/Hand" (`$D0F0`); y 112 "Cash/On/Hand
  Now" (`$F012`); y 121 "Cash In Savings" (`$F01A`); y 130 "Cash To Loan"
  (`$D0F8`); y 139 "Total Cash Available" (`$D0FC`). Names from `vars.tsv`.
* `57 00` then adds (observed): `clear_panel_d`, the lines `fill_rect` (8,162)-(188,163)
  and (8,166)-(188,179), "Exit IncSum" (122,170), `set_slot 10` (116,167) 72x11 grid
  `00` handler 57.
* `57 02` (observed, eos seg 7): `menu_bar 00` first, then the same page and
  `menu_bar 01`; no button, no slot; `31 00` follows after about 80 frames.
* Slots: s10 1x1 -> 57 (form 00 only).
* Keys: s10 c0 Exit IncSum -> `31 00` (observed, 5 selections: `s-s44-1205`, `s-s44-1111`, `s-s44-1212`).
* Sound: none.

### 61  Who Winning (`screen_who_winning`)

Scene `b8daf40f03bc` (`t7-61` seg 24, via View cell 6), reached `path`. The
form `61 02` is the end of a mission (`x-m00-2798` seg 21).

* Draws (observed): `menu_bar 80` (clears the title area `x 122-278, y 2-8`),
  title "Who Winning" at (128,2); `clear_panel_c`; `frame_rect` (8,15)-(188,172)
  and (8,175)-(188,186) (each drawn by four `fill_rect` edges); the
  legend row at y 178: "Tech" (14), "A" (43), "B" (78), "C" (113), "D" (148), four
  colour swatches `fill_rect` (51-74), (86-109), (121-144), (156-179) x y 178-183 with
  colours 33, 22, 44, 11; the column heads "Dir 1" .. "Dir 4" at y 18, x 43, 78, 113,
  148; 16 technology rows at x 14, y 29 + 9 k: Energy, Sciences, Physics,
  Information, Communications, Entertainment, Resources, Forestry, Agriculture,
  Biology, Pharmaceutics, Medical, Transport, Materials, Fabrication, Construction,
  each with a bar `fill_rect` per direction (x 42-74, 77-109, 112-144, 147-179, 7
  rows high, colour 33); `clear_panel_d`; for each of the four players a block at x 204 from y 19
  in steps of 31: the name, "Tech" (206,+9) with `$F022` right-aligned at x 263, "Mission" (206,+18) with `$F024`;
  "Leave WhoWin" (201,178); `set_slot 7` (199,177) 74x8 grid `00` handler 61;
  `xor_rect` (199,177)-(273,185). The bar lengths and what colour 33/22/44/11 stand for were not
  analysed.
* Slots: s7 1x1 -> 61.
* Keys: s7 c0 Leave WhoWin -> `3A 00` (observed in `x-m00-2798` seg 22; 12
  selections in the scene `b9430e9ad289`).
* Sound: none. (`keys.tsv` row 61 is "inferred"; the log makes it observed.)

### 69  EOS News (`screen_69`)

Scene `741529dafc28` (`t7-69` seg 23, `69 00` via View cell 5), reached `rec`
(the form `69 02` in `eos` seg 23, scene `1fb082df14c5`).

* Draws (observed, `69 00`): `clear_panel_c`, `clear_panel_d`; rule `fill_rect`
  (8,31)-(188,32); "EOS NEWS" (14,21) (list 6 item 1) and "Via Satellite" (120,21)
  (item 2); lines `fill_rect` (8,162)-(188,163) and (8,166)-(188,179); buttons
  "Next" (24,170), "Previous" (75,170), "Exit News" (134,170); `set_slot 10`
  (8,167) 59x11 dx 60 grid `20` (3x1) handler 69; `set_selection`; the body
  `fill_rect` (8,38)-(188,161) cleared, then the item: the quarter ("Spring
  1996 -" from `print_quarter` and `print_num`) at (14,38), "From:" (14,50) +
  source, "Topic :" (14,59) + topic, then the text wrapped by word (list 6/4
  items) from y 73. The news text is built at `$F500` (`news_text`).
* `69 02` (observed): the same, without "Exit News" (grid `10`, 2x1). The screen is
  followed by `3A 00` about 80 frames later with no key (eos seg 23, frames
  14674-14755).
* Slots: s10 2x1 or 3x1 -> 69.
* Keys: s10 c00 Next and c10 Previous redraw the item (observed, 7 and 2
  selections, no screen op); c20 Exit News not observed (hypothesis: leaves to the Tools Menu).
* Sound: none.

## 3. The top bar and the Tools, Goodies and View menus: 39, 31, 33, 34

### 39  top bar (`menu_bar`, kind draw)

Scene `ceec56ceea0c` (eos seg 7, polls 7; it holds `menu_bar n=00` and `n=01`),
reached `rec`. Counts of `menu_bar` rows in all decoded logs: n=00 4320, n=01
9806, n=02 1443, n=03 1, n=04 2714, n=05 9, n=80 2051.

* n=00 (observed): `set_colours 55`, `fill_rect` (7,0)-(272,8), `set_colours 00`,
  `fill_rect` (0,9)-(279,9): the bar is erased and a rule is drawn under it. No slot is set, so the three buttons are gone.
* n=01 (observed): `set_colours 44`, `fill_rect` (117,0)-(121,9);
  `set_colours 55`, `fill_rect` (122,2)-(278,8); `set_colours 00`; "Tools" (8,2)
  (list 0 item 52) and `set_slot 0` (6,0) 30x8 handler 31; "Goodies" (39,2) (item 14)
  and `set_slot 1` (37,0) 41x8 handler 33; "View" (81,2) (item 30) and
  `set_slot 2` (79,0) 26x8 handler 34. All three slots have grid `00` (1x1).
  Only slots 0-2 occur in the logs; the comment of `drawops.tsv` says slots 0-4
  (inferred from code, not read here).
* n=02, 03, 04, 05 (observed): as n=01, and after `set_slot 2`: "Select A New "
  at (128,2) (list 0 item 0) and a word at (196,2) (list 0 item 46..): "Class" (n=02, screen 35),
  "Orbit" (n=03, 36), "Module" (n=04, 37), "Activity" (n=05, 38). The title is
  drawn by 39 itself (depth of the `text_at` is the one inside `menu_bar`).
* n=80 (observed): `set_colours 55`, `fill_rect` (122,2)-(278,8), `set_colours
  00`: only the title area is cleared; the calling screen prints its own title at
  (128,2) ("Who Winning", "Advertise..", ...). The bar buttons stay.
* Slots: s0 1x1 -> 31, s1 1x1 -> 33, s2 1x1 -> 34 (observed in every n=01 call).
* Keys: `W` goes to the bar and `K` moves along it (`scene-paths.md` 1,
  inferred from code, observed in runs). Selecting a bar button runs
  `31 01`, `33 01` or `34 01`.
* Sound: none.

### 31  Tools Menu (`screen_31`)

Scene `ceec56ceea0c` (eos seg 7, polls 7), reached `rec`.

* Draws (observed): after `57 02` (see 3B): `31 00` calls `menu_bar 01`, prints the current player's
  name at (128,2) (`print_str p=F000`, "Player 1"), `clear_panel_d`; draws six
  frame bands `frame_rect` (198,15-17), (198,36-38), (198,41-43), (198,126-128),
  (198,131-133), (198,184-186), each x 198-274 (flag 80, four `fill_rect` edges each) and four
  `fill_rect` bars of colour 33 at y 13-14, 39-40, 129-130, 187-188 (x 199-273); then five
  entries, each an icon at (201, y) and a label at x 218, y + 7:
  Players (icon 3D, y 20), Stations (36, y 46), Commerce (37, y 62), Research
  (38, y 78), Probes (39, y 94); `set_slot 7` (199,19) 74x15 dy 16 grid `00`
  handler 31; `set_slot 8` (199,45) 74x15 dy 16 grid `03` handler 31;
  `set_selection` (199,45)-(273,60) slot 8 cell 0; `xor_rect`. Slot 9
  (station detail, 1x3, y near 126-130) and a fifth row of slot 8 (Shuttles) appear
  only in other states: observed in `keys.tsv`, not in this scene.
* Slots: s7 1x1 -> 31; s8 1x4 or 1x5 -> 31; s9 1x3 -> 31.
* Keys (observed, from the decoded logs; `31 01` then the first screens drawn): s0 c0 redraw of the
  bar (no screen); s7 c0 Players -> `3A 00` (181); s8 c0 Stations -> `40 00` (283);
  c1 Commerce -> `50 00` + `37 00` (61); c2 Research -> `52 00` + `37 00` (10);
  c3 Probes -> `64 00` (105); c4 Shuttles -> `65 00` + `66 00` (111, only when
  `$16` is set); s9 c0 Class -> `41 00 42 00 41 00` (284), c1 Place Mod ->
  `41 00 45 00` (89), c2 Life/Pwr -> `41 00 44 00` (45). The op table is
  `$ABCF` (`screens.md` 2, inferred).
* Sound: tone 128,1,d2 on `31 01`: d2 112 for slot 7, 128 for slot 8, 144 for
  slot 9 (observed).

### 33  Goodies (`screen_33`)

Scene `2ad92d50a80b` (eos_menu_0 seg 32, polls 32, `33 01`: no log runs `33 00`;
the draw part is reached from the bar button, slot 1), reached `rec`.

* Draws (observed): `menu_bar 01`, `set_colours 55`, `clear_panel_d`,
  `set_colours 00`; `text_at` (201,7) then nine `text_at_down 201 9` entries: "EOS
  Bank" y 16, "Trade Mods" 25, "Trade Tech" 34, "Trade Cash" 43, "Shuttles" 52,
  "Sponsors" 61, "Ads" 70, "Sound" 79, "Save Game" 88; after the four toggles a
  word " On"/" Off" at x 246, 249, 219, 231 (here Shuttles On, Sponsors On, Ads On,
  Sound Off; the flags are `$16`, `$19`, `$1A`, `$1F`, `vars.tsv`, inferred);
  `set_slot 7` (199,15) 74x8 dy 9 grid `08` (1x9) handler 33; `set_selection`
  (199,15)-(273,23); `xor_rect`.
* Slots: s7 1x9 (1x13 when `$60` is 4x: Station Up/Down/Left/Right, inferred,
  `keys.tsv`) -> 33; s1 1x1 -> 33 (the bar button).
* Keys (observed; first screens drawn after `33 01`): c0 EOS Bank -> `56 00`
  (171); c1 Trade Mods -> `6A 00` (2); c2 Trade Tech -> `6B 00` (55); c3 Trade Cash ->
  `6C 00` (3); c4-c7 the toggles `$16`, `$19`, `$1A`, `$1F` (27, 1, 1, 1 selections, no
  screen op follows; inferred from code, `keys.tsv`); c8 Save Game (`5D`) is
  followed by `50 00` and `37 00` (6 selections; hypothesis: the save routine
  returns to the screen it was opened from). c9-c12 not seen.
* Sound: tone 128,1,176 on `33 01` (observed, 267 times).

### 34  View (`screen_34`)

Scene `c22a88ba5a03` (`s-s44-1069` seg 446, polls 446, `34 01`: no log runs
`34 00`), reached `path`. The recordings never open it.

* Draws (observed): `menu_bar 01`, `set_colours 55`, `clear_panel_d`,
  `set_colours 00`; `set_slot 7` (199,15) 74x8 dy 9 grid `09` (1x10) handler 34;
  `set_selection` (199,15)-(273,23); ten entries at x 201, y 16 + 9 k (list 0
  items 31-): Mission Goal, Class Lib, Orbit Lib, Module Lib, Activity Lib, EOS
  News, Who Winning, Stn Summary, Mod Summary, Inc Summary; `show_selection`
  and `xor_rect`.
* Slots: s7 1x10 -> 34; s2 1x1 -> 34 (the bar button).
* Keys (observed in the `t7-*` and `s-s44-*` routes, first screens after
  `34 01`): c0 -> `6F 00`; c1 -> `70 00` + `35 00`; c2 -> `71 00` + `36 00`;
  c3 -> `72 00` + `37 00`; c4 -> `73 00` + `38 00`; c5 -> `69 00`; c6 -> `61 00`;
  c7 -> `76 00`; c8 -> `77 00`; c9 -> `57 00`. The ops come from the table
  `$AD96` (`scene-paths.md` 2).
* Sound: tone 128,1,176 on `34 01` (observed, 18 times).

## 4. View screens: 6F (above), 70-73, 76, 77, 68, 49

All of 70-73, 76, 77 are reached by the route `13.13.87.75.75.13` plus `M` n
times and Return (`scene-paths.md` 2): reached `path`. The View items were never
selected in a recording. Their `keys` are not in `keys.tsv`; no selection of
their slots is in any log, so what each button does is **not observed**.

### 70  Class Lib (`screen_70`)

Scene `01f1fd7f4cd9` (`t7-70` seg 19), reached `path`.

* Draws (observed): `menu_bar 01`; `clear_panel_c`; rule `fill_rect` (8,31)-(188,32);
  "EOS LIBRARY" (14,21); lines `fill_rect` (8,162)-(188,163), (8,166)-(188,179);
  buttons "Next" (24,170), "Previous" (75,170), "Exit Lib" (139,170);
  `set_slot 10` (8,167) 59x11 dx 60 grid `20` (3x1) handler 70; `set_selection`;
  title box `fill_rect` (80,15)-(188,30) and body `fill_rect` (8,33)-(188,161)
  cleared; class name "Free Form" at (132,21); "Description:" (14,39) and the
  wrapped description (list 6 item 16 words) from y 51; "Requirements:" (14,85)
  and the wrapped requirement (list 6 item 37) from y 97 ("No modules have been
  placed and station is not an advanced station."). Then `35 00` draws itself
  (`menu_bar 02`, title "Select A New Class", the class list in the right panel).
* Slots: s10 3x1 -> 70; then those of 35.
* Keys: not observed. (inferred from the labels: Next and Previous page through
  classes, Exit Lib leaves; not read.)
* Sound: none.

Item numbers of the library text list (static; `d3_mission.dsk` track `$17`, loaded at
`$E000`; the list starts at `$E100`, bit 7 off, items separated by `*`, 58 items 0-57):

* With n the class entry number (`$08`), the description of class n is item 16 + n and its
  requirements item 37 + n (`$EF44-$EF53`: `LDA $08; STA $EF6E; CLC; ADC #$10; STA $EF80;
  CLC; ADC #$15; STA $EF93`; `$EF80` and `$EF93` are operands of the wrapped-text commands
  `1F 06 nn`, `$EF6E` that of the class name, list 1: `14 01 nn`).
* The entry numbers: 0 Free Form (class byte 0), 1 the basic modular class (`$20`), 2-6 the
  classes `$21 $22 $24 $28 $30`, 7-15 the class bytes `$07-$0F`, 19 the Fuel Depot (`$13`),
  20 the Ore Mine (`$14`). Next and Previous skip 16-18 and wrap after 20 (`$EFC3-$EFEC`).
  Items 32-34 and 53-55 are blank.
* With n the activity number (`$0D`, 0-15), item n is the activity text of screen 73
  (`$EE00-$EE05`: `LDA $0D; STA $EE35; STA $EE79`), drawn as name + item 63
  (" activities involve ") + item n + item 66 (".").

### 71  Orbit Lib (`screen_71`)

Scene `158c06d9f460` (`t7-71` seg 20), reached `path`.

* Draws (observed): as 70 up to the buttons (slot 10 handler 71; here the rules come
  before the title); the world name "Mercury" at (140,21); the description wrapped
  (list 6 item 0) from y 39: "Mercury is formed from high temp minerals and was once
  geologically active." Then `36 00` (`menu_bar 03`, "Select A New Orbit").
* Slots: s10 3x1 -> 71; then those of 36. Keys: not observed. Sound: none.

### 72  Module Lib (`screen_72`)

Scene `8b23fbf6d759` (`t7-72` seg 21), reached `path`.

* Draws (observed): as 70 for the bar, title ("EOS LIBRARY"), buttons and slot 10
  (handler 72); extra rules `fill_rect` (8,96)-(188,96) and (8,138)-(188,138); three
  body areas cleared: (8,33)-(188,95), (8,97)-(188,137), (8,139)-(188,161); module
  name "Solar Collector" at (103,21); `build_picture m=9` and `draw_picture` at
  x byte 2, y 37 (the module's bitmap); attribute lines at x 90: "0 Crew", "Adds
  0 Life", "Adds 0 GGym", "Adds 100 Pwr", "4 Shuttle Tons", "60.0 Buy"; the wrapped
  description from y 110 (list 6 words); "2.0 To Op" (14,143); "20.0 Base Chrg"
  (14,152). Then `37 00` (`menu_bar 04`, "Select A New Module", the module list).
* Slots: s10 3x1 -> 72; then those of 37. Keys: not observed. Sound: none.

### 73  Activity Lib (`screen_73`)

Scene `aa992fac9301` (`t7-73` seg 22), reached `path`.

* Draws (observed): bar, "EOS LIBRARY", buttons and slot 10 (handler 73) as 70; rules
  (8,80)-(188,80) and (8,147)-(188,147); three body areas; activity name "Energy" at
  (149,21); "Modules in Activity:" (14,39); a list at x 20 from y 50: "/ Energy
  Platform  ( Energy A- 50 )", "/ Solar Collector" ... (`print_record_58` after each
  name); the description from y 85 ("Energy activities involve the generation and
  distribution of solar power in space."); "2 Tech Points per Level" (14,152). Then
  `38 00` (`menu_bar 05`, "Select A New Activity", the activity list with icons).
* Slots: s10 3x1 -> 73; then those of 38. Keys: not observed. Sound: none.

### 76  Station Summary (`screen_76`)

Scene `c6b234d6c0f7` (`t7-76` seg 25), reached `path`.

* Draws (observed): `menu_bar 01`; `clear_panel_c`; `clear_panel_d`; rule `fill_rect`
  (8,31)-(188,32); lines (8,162)-(188,163), (8,166)-(188,179); "STATION SUMMARY"
  (14,21); "Exit StnSum" (122,170); `set_slot 10` (116,167) 72x11 grid `00`
  handler 76; `set_selection`; two columns of "count class name": left (x 14, 30) from y 39 in steps of 9:
  Free Form, Class 2, Sci Lab, Com Base, Life Sci, TransBase, ConstBase,
  Cargoliner (8 rows); right (x 108, 124): Sp Hsptal, Dry Dock, Settlmnt, Catcher,
  Mat Plant, Fab Plant, Sp Colony, Explorer, Fuel Depot, Ore Mine (10 rows, y 39-120). The count is
  `print_num p=E00A n=0` (one byte per class); here "32" for Free Form and 0 for
  the others (a state with no stations placed).
* Slots: s10 1x1 -> 76. Keys: not observed (label: Exit StnSum). Sound: none.

### 77  Module Summary (`screen_77`)

Scene `589492c1d4dc` (`t7-77` seg 26), reached `path`.

* Draws (observed): `menu_bar 01`; `clear_panel_c`; 19 rows at x 14, y 17 + 9 k
  (k 0-18) with the module name (Solar Collector, Energy Platform, Chemical Lab,
  Space Telescope, Weather Center, Computer Lab, Communications, Deep Space Relay,
  Resource Platform, Forestry Lab, Agriculture Lab, Biology Lab, Pharmaceutic
  Lab, ShuttlePort, SpaceTug, ...) and three numbers: a count right-aligned at x 90
  (`print_num_right p=E004 n=1`), a one-decimal number at x 108 (`p=E006`, e.g. "20.0", the
  values equal the module costs seen in 72), a count at x 143 (`p=E002 n=1`)
  followed by "Enh" (list 6 item 50) at x 162. No title text. `clear_panel_d`;
  "Leave ModSum" (201,178); `set_slot 7` (199,177) 74x8 grid `00` handler 77;
  `set_selection`, `xor_rect`. The meaning of the three columns is not
  established (hypothesis: number owned, price, number enhanced).
* Slots: s7 1x1 -> 77. Keys: not observed (label: Leave ModSum). Sound: none.

### 68  Advertise.. (`screen_68`)

Scene `2d46a29747f9` (`t7-68` seg 22: `screen_38 a=01` after selection of slot 8
cell 2 then `68 00`), reached `path`.

* Draws (observed): `set_selection` (199,30)-(273,39) first, `clear_panel_d`;
  `menu_bar 80` and the title "Advertise.." at (128,2); "Type of Ad?" (201,18);
  seven ad types with the price right of the name: Pamphlet 10.0, NwsPapr
  20.0, Magazine 30.0, Radio 40.0, Televsn 50.0, Holovsn 60.0, Orbital 70.0 at
  (201, 31 + 9 k) and the price at x 252-254; "Activities.." (201,94); the
  cash "200.0 " (201,110) and "COH" (230,110); `set_slot 7` (199,30) 74x8 dy 9
  grid `07` (1x8) handler 68; `show_selection`, `xor_rect`.
* Slots: s7 1x8 -> 68. Keys: not observed (hypothesis from the labels: c0-c6 buy
  an ad, c7 Activities.. -> 38). Sound: none.
* Reached from the third row of the Activities menu (38 slot 8 cell 2,
  `scene-paths.md` 2, which needs the Ads toggle `$1A` non-zero).

### 49  (no screen: delivery step, `screen_49`)

Reached `forced`: scene `12b46499c410` (`t7-49` seg 3, `screen_49 a=01 b=3F` inside
`47 01`). No recording runs it, and **no log shows `49 00`**.

* Observed (`t7-49`): `47 01` (slot 8 cell 0, the Deliver button of Use for)
  runs `49 01 3F`; from frame 75 to 262 nothing is drawn (the game works on records);
  then `48 00` draws "Did not deliver.." at (128,2) and "Couldn't find / that
  station / in orbit" at (201,20-38), "Ok.." (201,177), `set_slot 7` (199,176)
  74x8 handler 48; then `41 00` and `45 00` redraw the grid and the placement
  screen (not 49's own draws).
* Inferred from code (image `Ic15f17bb`, `view.py dis --image $IMGDIR/Ic15f17bb
  --from E10F --to E2D0 --ops decoded/eos/kb/ops.tsv`): op 49 contains no
  drawing op. `49 00` (`$E11C`) reads the 16-bit count at `$F0C8 + 2*$0B`, runs a short op list (ops 2C and 2D on `$F012` and `$F3DC`) and may end in message code 0C (`JMP $E340`) or go on to the code at `$E146`; `49 01 b` (`$E113`) stores `b` at `$E072`,
  loads module records (ops 11, 12, 3F), searches the station table `$F2A0`, and
  ends with a message via `$E340` (stores the code in `$6D`, runs `48 00`; code 05 at `$E23F` when no station matched, code 04 at `$E14B`) or with `47 00`. The text observed ("Couldn't find that station in orbit") fits code 05 (hypothesis: the code-to-text table was not read). So the screen of
  op 49 is the message screen 48 or the Use-for screen 47; 49 draws nothing itself.
* Slots: none of its own. Keys: none. Sound: none.

## 5. Rows for screens.tsv

```
op	name	group	scene	reached	draws	slots	keys	sound	confidence	evidence	comment
30	screen_30	start	1fb082df14c5	rec	clear_panel_d; text Wait.. at 201,18 (list0 item72); then op 60 (init_screens 00) runs for about 2400 frames	-	-	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 23 (frames 12012-14449)	waiting screen between quarter work and next screen; followed by 69 02 or, at mission end, 61 02; no 30 01 seen
31	screen_31	start	ceec56ceea0c	rec	39 01 bar; player name at 128,2; clear_panel_d; six frame bands x198-274; icon+label rows Players, Stations, Commerce, Research, Probes (icons 3D,36-39, labels x218); selection box on s8 cell 0	s7 1x1 -> 31; s8 1x4 -> 31; s9 1x3 -> 31 (not in this scene)	s7 c0 -> 3A; s8 c0 -> 40, c1 -> 50+37, c2 -> 52+37, c3 -> 64, c4 -> 65+66; s9 c0 -> 41+42, c1 -> 41+45, c2 -> 41+44	tone 128,1,d2 on 31 01: d2 112 (s7), 128 (s8), 144 (s9)	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 7	s9 and the Shuttles row only in other states (keys.tsv)
33	screen_33	start	2ad92d50a80b	rec	39 01 bar; clear_panel_d; list at x201 from y16 step 9: EOS Bank, Trade Mods, Trade Tech, Trade Cash, Shuttles, Sponsors, Ads, Sound, Save Game; On/Off word after the four toggles; selection box cell 0	s7 1x9 -> 33; s1 1x1 -> 33	s7 c0 -> 56, c1 -> 6A, c2 -> 6B, c3 -> 6C, c4-c7 toggles $16 $19 $1A $1F, c8 Save Game (then 50+37 drawn)	tone 128,1,176 on 33 01	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos_menu_0.tsv 32	only 33 01 is run, never 33 00; c4-c7 effect inferred from code (keys.tsv); 1x13 with Station Up/Down/Left/Right when $60 is 4x is inferred only
34	screen_34	start	c22a88ba5a03	path	39 01 bar; clear_panel_d; ten entries at x201 from y16 step 9: Mission Goal, Class Lib, Orbit Lib, Module Lib, Activity Lib, EOS News, Who Winning, Stn Summary, Mod Summary, Inc Summary	s7 1x10 -> 34; s2 1x1 -> 34	s7 c0 -> 6F, c1 -> 70+35, c2 -> 71+36, c3 -> 72+37, c4 -> 73+38, c5 -> 69, c6 -> 61, c7 -> 76, c8 -> 77, c9 -> 57	tone 128,1,176 on 34 01	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/s-s44-1069.tsv 446; routes t7-61..t7-77 in scene-paths.tsv	only 34 01 is run, never 34 00; no recording opens the View menu; ops from table $AD96
39	menu_bar	start	ceec56ceea0c	rec	n=00 erase bar (fill 7,0-272,8) and rule y9; n=01 bar: Tools 8,2; Goodies 39,2; View 81,2; n=02-05 plus title Select A New + Class/Orbit/Module/Activity at 128,2; n=80 clears only the title area x122-278	s0 1x1 -> 31; s1 1x1 -> 33; s2 1x1 -> 34	button s0 -> 31 01, s1 -> 33 01, s2 -> 34 01	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 7 (n=00, n=01); counts over all decoded logs by n	slots 3-4 (drawops.tsv comment) never set in any log; n=03 seen once (t7-71)
3A	screen_3A	start	8b76f006ae54	rec	39 00; It is now <season> <year> at 9,2; clear_panel_d; Players.. at 201,20; four rows icon 3D + player name from y33 step 16; Next Quarter at 201,117; selection box on s7 cell 0	s7 1x4 -> 3A; s8 1x1 -> 3A	s7 c0-c3 -> 3B (c0 also -> 57 02+31 when the player is typed); s8 c0 -> 5E x4, 30, 69 02, 3A (or 30, 61 02 at mission end)	tone 128,1,192 on 3A 01	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 21	keys.tsv says redraw 3A for a typed player; the logs show 57 02 then 31 00 (163 of 303+163)
3B	screen_3B	start	0b2d6d298c57	rec	clear_panel_d; Player Type? at 201,20; New Player at 201,34; Computer at 201,43; selection box on cell 0	s7 1x2 -> 3B	s7 c0 New Player -> 57 02 + 31 00; c1 Computer -> 3A 00	tone 128,1,192 on 3B 01	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 6; python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 7	-
49	screen_49	start	12b46499c410	forced	no drawing op of its own; 49 01 3F ran 187 frames with no draw, then 48 00 drew the message Did not deliver.. / Couldn't find that station in orbit	-	-	-	inferred	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-49.tsv 3; view.py dis --image $IMGDIR/Ic15f17bb --from E10F --to E2D0 --ops decoded/eos/kb/ops.tsv	only 49 01 seen (from op 47 slot 8, forced state with pokes); no 49 00 in any log; draws come from 47 or 48; cause of the failure is a hypothesis (scene-paths.md 2)
57	screen_income_summary	start	7762c7348f20	rec	39 01; clear_panel_c; INCOME SUMMARY at 14,21; ten label rows at x14 y39-139 with right-aligned numbers ($F016 $D0E0 $D0E4 $D0E8 $D0EC $D0F0 $F012 $F01A $D0F8 $D0FC); 57 00 adds clear_panel_d, Exit IncSum at 122,170	s10 1x1 -> 57 (form 00 only)	s10 c0 -> 31 00	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/s-s44-1111.tsv 448; python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 7 (form 57 02, no button)	57 02 is drawn in recordings (no slot, 31 00 follows); 57 00 only from the View menu
5B	screen_start	start	6c2f154f50af	rec	set_colours 55; clear_panel_d; Start A.. at 201,20; New Game at 201,31; Old Game at 201,40; selection box on cell 0; the television-question picture stays on the left	s7 1x2 -> 5B	s7 c0 New Game -> 5C 00; c1 Old Game -> no screen op follows	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 1; python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 0 (picture before)	Old Game selected once only (x-main-61 seg 8)
5C	screen_missions	start	b70f8602b5c4	rec	scene: menu_bar 00; ask_choice 03 (I Need The / Archive Disk / Ok.. at 201,24-177). List in the next segment (sig 3a957cdeca4f): Missions.. at 201,16; 7 mission names from y27 step 9; Make M-Disk at 201,95	s7 1x7 -> 5C; s8 1x1 -> 5C	s7 c0-c6 -> Loading <name> (9,2), then I Need The Mission Disk, Wait.., 30 00, 6F 02, 3A 00; s8 c0 Make M-Disk -> no screen op	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 2; python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 3; python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 4	the mission list is not in the scene of this row but in sig 3a957cdeca4f
61	screen_who_winning	start	b8daf40f03bc	path	menu_bar 80, title Who Winning at 128,2; clear_panel_c; two frames; legend Tech A-D and Dir 1-4; 16 technology rows with bars; per-player blocks (name, Tech $F022, Mission $F024); Leave WhoWin at 201,178	s7 1x1 -> 61	s7 c0 Leave WhoWin -> 3A 00	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-61.tsv 24; python3 tools/re/scenelog.py segment $WORK/t9/dec/x-m00-2798.tsv 21 (61 02) and seg 22 (the key)	61 02 is the end of a mission (also drawn after Next Quarter, 14 times); meaning of bar colours not analysed
68	screen_68	start	2d46a29747f9	path	menu_bar 80, title Advertise.. at 128,2; clear_panel_d; Type of Ad? at 201,18; seven ad names at 201,31 step 9 with prices 10.0-70.0 at x252; Activities.. at 201,94; cash 200.0 COH at 201,110	s7 1x8 -> 68	-	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-68.tsv 22	keys not observed; reached from op 38 slot 8 cell 2 (needs $1A non-zero)
69	screen_69	start	741529dafc28	rec	clear_panel_c; clear_panel_d; EOS NEWS at 14,21; Via Satellite at 120,21; buttons Next 24,170, Previous 75,170, Exit News 134,170 (00 only); body cleared; dateline, From:, Topic: and wrapped text from y38	s10 3x1 -> 69 (00); s10 2x1 -> 69 (02)	s10 c00 Next and c10 Previous redraw the item; c20 Exit News not seen; form 02 returns to 3A 00 by itself	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-69.tsv 23; python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 23 (form 02)	form 02 (quarter end) has no Exit News; 3A 00 follows about 80 frames later
6F	screen_6F	start	813c7b238b35	rec	clear_panel_c; rule y31-32; 00 at game start: header MESSAGE FROM EOS CENTRAL.. flashed 4 times with tones, then the letter at 14,38-174; 02 and View form: MISSION PROFILE text; View form adds Exit Profile at 122,170	s10 1x1 -> 6F (View form only)	s10 c0 Exit Profile -> 31 00	tone 160,1,96 / 160,1,128 / 160,1,96 per header flash (letter form)	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/eos.tsv 5; python3 tools/re/scenelog.py segment $WORK/t9/dec/s-s44-1069.tsv 447	which text 6F 00 shows depends on state (cause not read); 6F 02 has no button and 3A 00 follows after about 75 frames
70	screen_70	start	01f1fd7f4cd9	path	39 01; clear_panel_c; EOS LIBRARY at 14,21; buttons Next 24,170, Previous 75,170, Exit Lib 139,170; class name at 132,21; Description: and Requirements: with wrapped text; then 35 00 draws the class list	s10 3x1 -> 70; then slots of 35	-	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-70.tsv 19	keys not observed; sub-screen 35 follows in the same segment
71	screen_71	start	158c06d9f460	path	39 01; clear_panel_c; EOS LIBRARY at 14,21; the three buttons; world name Mercury at 140,21; wrapped description from y39; then 36 00 draws the world list	s10 3x1 -> 71; then slots of 36	-	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-71.tsv 20	keys not observed; sub-screen 36 follows
72	screen_72	start	8b23fbf6d759	path	39 01; clear_panel_c; EOS LIBRARY; three buttons; module name Solar Collector at 103,21; build_picture m=9 + draw_picture at xbyte2,y37; attribute lines at x90; description; To Op / Base Chrg lines; then 37 00	s10 3x1 -> 72; then slots of 37	-	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-72.tsv 21	keys not observed; sub-screen 37 follows
73	screen_73	start	aa992fac9301	path	39 01; clear_panel_c; EOS LIBRARY; three buttons; activity name Energy at 149,21; Modules in Activity: list from y50; wrapped description from y85; Tech Points per Level at 14,152; then 38 00	s10 3x1 -> 73; then slots of 38	-	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-73.tsv 22	keys not observed; sub-screen 38 follows
76	screen_76	start	c6b234d6c0f7	path	39 01; clear_panel_c; clear_panel_d; STATION SUMMARY at 14,21; two columns of count and class name (8 + 10 rows from y39); Exit StnSum at 122,170	s10 1x1 -> 76	-	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-76.tsv 25	keys not observed; the count of Free Form is 32 in this state
77	screen_77	start	589492c1d4dc	path	39 01; clear_panel_c; 19 module rows at x14 from y17 step 9 with three numbers (x90, x108, x143) and Enh at x162; clear_panel_d; Leave ModSum at 201,178	s7 1x1 -> 77	-	-	observed	python3 tools/re/scenelog.py segment $WORK/t9/dec/t7-77.tsv 26	keys not observed; meaning of the number columns not established
```
