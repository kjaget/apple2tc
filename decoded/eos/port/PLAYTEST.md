# EOS modern port: playtest list

Run the application with `build/eos-modern` (Debug or Release build). Each
line is one thing to try by hand; note what differs from the expected result
and where.

1. Window opens: `eos-modern` shows a window with the title screen; it has not
   been confirmed on a desktop before this list.
2. Mouse: clicks, drags and wheel scrolling work on the title screen and on
   every screen below.
3. F-keys: F1 to F7 switch to the tabs below, in order.
4. Title/Options modal: New, Load and Options open and close.
5. New Game Setup modal: it starts a game with the chosen player type and
   options.
6. Briefing modal: it shows at the start of a new game and closes (Begin or Esc), and EOS News opens at item 1; after a load neither shows.
7. F1 Stations: the station builder places and removes a module; the station
   panel shows the station's data; the advanced classes screen opens from it.
   Every module type shows a picture: magenta lights for Research,
   green for Commerce, dark when Inactive, and a docking port at each connection
   point (Command: three on its first cell, one on its second). Hovering one shows its
   name and use. If the pictures cannot be loaded, the program says so on standard error
   and shows coloured cells, with a small yellow triangle at each connection point. The
   headings of the module list have the colour of the band on the group's modules.
   With a module chosen, the inspector shows its footprint and points at the
   current rotation, and hovering an empty cell shows where it would go: green
   when it can be placed there, red when not, with the reason in a tooltip. The clicked cell is the module's first tile; at
   rotation 0 a module two tiles tall runs up from it, and R turns it a quarter
   turn clockwise about that cell. A module is accepted only where one of its
   connection points meets one of the station on the facing edge.
   For a module that needs a technology, the inspector shows Needs (activity and level) and
   your level; hovering a greyed name in the module list shows the same.
8. F2 Balance: the balance sheet shows the current cash, savings and loans, and
   updates after a turn. A bad amount in a money field (two decimals, a minus sign, more than
   the limit) gets a red outline and a red message beside the row, and its button is greyed;
   the text stays until you change it, and Esc brings back the last good amount. After an action its
   field is 0.0 again.
9. F3 Commerce: the table has two groups, "This quarter" (modules, price, cost to operate, and
   Expected = modules x price at 100% use) and "Last quarter's results". The Projected This Quarter
   pane, right of the table, sets all expenses against the total income at 100% use and at last
   quarter's use, and follows a change of price or of a module's use at once. With Ads on, the Advertising pane at the bottom right lists the ads for the selected activity, and Advertise updates the screen and the balance. The modules of the activity are listed one per line. A price typed in the Price column applies on Enter or on a click elsewhere; the four buttons beside it step it; a bad price is red.
10. F4 Research: research projects can be chosen and the progress updates. The modules of the activity are listed one per line.
11. F5 Probes: the launch modal opens, lists the probe options, and launches a
    probe.
12. F6 Standings: the standings table shows all players. When a mission ends the game goes to this
    page, which then starts with the result: the winner and the margin, a ranking with each player's
    gap to the first, and Restart mission and Title. The other tabs can still be opened.
13. F7 Shuttles: the shuttle list shows shuttles and their state.
14. New Station modal: Launch places a new station, selects it and closes the modal. Free Form is
    a station of modules on a grid. Advanced opens a menu of the ten cargo-built types; choosing
    one also picks its usual place (the Catcher: Lagrange 2), and another place may be clicked.
    On the station's page, Change Type is there until a module is placed or cargo is delivered. A
    station with modules has no type to choose: the page counts its active modules towards Science
    Lab and the others, and has a button for the Cargoliner, greyed with a reason.
15. Encyclopedia modal: the search box finds an entry and shows its text.
16. Save through the dialog: Save opens the file dialog, a name without a suffix
    gets `.eos`, and the file is written.
17. Load through the dialog: Load opens the file dialog, the saved `.eos` file
    loads, and the screen matches the save. Without a system file dialog (no zenity and no
    desktop portal) Save and Load open the game's own prompt: it lists the saved games of its
    folder, and the button says Overwrite for a name that exists.
18. Full Research mission: start a game, play turns until a Research mission
    runs from launch to its end, then check the result on
    Standings.
19. Money field, typed and not sent: in a Balance Sheet field type an amount and do not press
    its button: cash, savings and loans do not change. Press the button, without Enter: the
    amount is applied once, the balances above change by it, and the field goes back to 0.0.
20. Commerce price, typed and not sent: type a price in the Price column, do not press Enter or
    click elsewhere, then press one of the step buttons: the step counts from the typed price,
    and the price shown is the typed price plus or minus the step.
21. Income figures: on F2 Balance and F3 Commerce, the last quarter's figures show a value
    wherever the original shows one; no row or column shows "--" for a figure the original
    shows. Last quarter's expenses never show below 0.
22. Modal over a page: open a modal (for example Encyclopedia or the New Station modal) while
    an F-key page is shown: the page stays drawn behind it, clicks and keys reach only the
    modal, and closing it returns to the same page with its values unchanged.
23. Two-player win: start a two-player game (two Human players, or a Human and a computer
    player), play to the end of a mission that a player wins: Standings names one
    winner, the player who reached the mission's goals and leads in the points (both on a tie).
24. EOS News: Previous is greyed on the first item and Next on the last.
25. Cargo from the grid: place Dry Dock modules on a modular station, open a New Station
    with Advanced and Dry Dock. Select a placed Dry Dock module on the first station: the
    inspector's "All N" delivers up to 20 of them, they leave the grid, no cash is paid, and
    the Dry Dock is complete at 20. Before the new station exists the buttons are greyed and
    the text below them says what is needed.
26. Cargo-built stations: a station whose class is Space Hospital, Dry Dock, Settlement, Fuel
    Depot, Ore Mine, Catcher, Materials Plant, Fabrication Plant, Space Colony or Jupiter
    Explorer shows its picture in place of the grid, with a line such as "Dry Dock 7 of 20" and
    a bar. The picture is a dim blue plan at first, then shows the station a quarter, half and
    three quarters built, and complete. It has no Shift buttons, takes no module from the
    list, and is counted in Stations by class.
