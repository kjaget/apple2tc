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
27. Building rules: a station outside Low Earth Orbit greys Deliver ("Deliver from Low Earth
    Orbit; ..."), and hovering its grid with a module shows red with "Only stations in Low Earth
    Orbit can be built up". A Cargoliner in flight greys the use buttons ("Cargoliner in flight").
    After the 12th Space Hospital module, Commerce shows 24 Hospital modules, 12 in research.
28. Money and technology limits: a debt or savings at 429,496,729.5 stays there and Next Quarter
    still works, with 0.0 interest shown for next quarter. With "Rebalanced rules and modules"
    unticked, a technology past Z reads like "Z+3 45" and stops at "Z+165 99", keeping the level-D
    colour. Ticked, it ends at Z 99 (item 41).
29. New Game shows a second ticked box, "Rebalanced rules and modules", with a tooltip, independent of
    the growth box. With it on, Mars Rescue's briefing (setup screen, start message and Encyclopedia)
    says "by Spring 2000", and the changed modules show their new prices and technology levels (a price
    may already be 10-20 % higher at the start). Unticked, it says "by Fall 1999" with the original
    values.
30. With Shuttles on, nothing can be placed in quarter 1, and the inspector says to load on the
    Shuttles page. A module loaded on a shuttle of the coming quarter is ready then, places without
    costing cash, and is gone the quarter after if left unplaced.
31. New Game: a Computer slot offers Novice, Average, Skilled, Advanced and Expert, all five in one
    row, with Average selected. In a mission won by points (Research, Shuttle!, Search Life) a Skilled
    computer has loans from the first quarters, and Average and Skilled computers switch their modules
    to research near the end.
32. New Game in Dry Dock, Mars Rescue, Lunar Base and Space Colony: a note below the slots says
    "Computers from Average to Expert work towards this mission's goal.", whatever the two boxes say. In
    these missions computers build the goal's stations: an Expert has its Dry Dock by about quarter 10,
    with Shuttles on by about quarter 16. With a computer in a slot, Shuttles ticked and Rebalanced
    unticked, a second note says "Computers ignore the shuttles and build at once, as in the original."
33. An Expert builds stations of its own layout, not the ones the other computers build, and Next
    Quarter answers within about a second.
34. Shuttle! (Shuttles and Rebalanced ticked): computer stations are still empty at the end of quarter
    1 and then grow. New flights appear at the start of each quarter, and their modules
    show as cargo ("Filled") on F7 Shuttles; an Expert's on flights up to three quarters ahead.
35. Lunar Base with Shuttles on: computers gather cargo on a freighter for some quarters. The first of
    three Skilled or Expert computers finishes the Lunar Settlement around quarter 28 to 32, the first of
    three Average ones around quarter 31 to 34.
36. Shuttle! with Shuttles ticked and Rebalanced unticked: computers at every level build at once from
    quarter 1 and put nothing on the shuttles, as the original's do, while you wait for your
    shuttles. The note below the slots on New Game says "Computers ignore the shuttles and build
    at once, as in the original."
37. Difficulty: below the mission list on New Game, Easy, Normal (selected) and Hard, and a line such as
    "People start with 150.0, computers with 200.0." (Mars Rescue adds "The mission lasts 16
    quarters." with "Rebalanced rules and modules" ticked, 14 without it). The money of quarter 1
    is as the line says, the briefing names the real end date of Mars Rescue (Rebalanced with
    Shuttles on Normal: Spring 2004), Standings shows "Difficulty: ..." under the mission's name,
    and Restart mission keeps it.
38. Station panel, ore: select an Ore Mine, a Catcher, a plant or a Space Colony. The Station
    panel says what the station does with ore, shows the ore chain of that planet, the quarters
    left to 40 units and what holds the chain up.
39. Encyclopedia: every class has a description and its requirements, every activity its sentence.
40. Two Space Colonies at one planet: the panel of the second says "Another Space Colony here gets
    all the ore until it is complete." A colony that has its ore but not its modules says "Ore 40
    of 40. It still needs modules."
41. Research page, from D on: an activity shows "Each level takes 1.10 times the research of a
    level below D."; at Z 99 it says "This is the highest level. More research brings nothing."
    Hover over the two goal buttons: Enhancements says "Four chances per module and quarter for 5
    points each. Science Labs raise them."; Breakthroughs says "One chance per module and quarter
    for 20 points. Science Labs raise it."
42. News, over a few quarters: EOS News also reports upkeep or prices going down (for example "EOS
    Central lowered the operating cost for the ..."). The module list shows the new value, never
    below half of the first one.
43. Commerce with Ads on and "Rebalanced rules and modules" ticked: Advertise takes the money and
    "Ordered this quarter" rises, but % Use moves only after Next Quarter. The page says "Ads take
    effect when the quarter ends." With the box unticked the ad works at once, and these two lines
    are missing.
44. Rebalanced game with Shuttles and two or more people: the flights are listed from the start of
    each quarter. Each player sees the full free tons of a flight (less the cargo of outside users)
    and only their own "Your cargo", also after another player has filled the same flight.
45. Rebalanced game with Shuttles in Lunar Base, against one Average, one Skilled and one Expert
    computer: the Expert usually wins (about 70 of 100 games, around quarter 30), Skilled sometimes
    (27), Average hardly ever (6). In Mars Rescue it is 52, 34 and 9 of 100.
46. Rebalanced game with Shuttles in a mission without a goal: Expert computers switch their
    modules to research earlier than before, in about the last 4 of 8, 6 of 16 or 9 of 24 quarters,
    one more or one less with a habit.
47. Rebalanced game with two people: the Balance Sheet says "A gift arrives at the start of next
    quarter." Give cash, a module and a technology: your cash and ready stock drop at once, and the
    other player has all three only after Next Quarter. After the gift the page no longer offers that
    technology in the same quarter. On the Probes page each player's probes are numbered
    from 1.
48. Mars Rescue, Rebalanced, Shuttles on, difficulty Normal, against three computers, doing
    nothing: in most games one of them has the Space Hospital before quarter 32, usually around
    quarter 29 or 30. With the difficulty Hard the mission lasts 28 quarters, and in more than half
    of the games none of them has it in time.
49. The level Advanced, between Skilled and Expert: play the same mission against three Skilled, then
    three Advanced, then three Expert computers. Each should feel harder than the one before. Known
    exceptions with Shuttles on: Advanced plays about as well as Skilled in Mars Rescue and little
    better in Space Colony, and in Research it is nearly as strong as Expert.
50. Windows: `eos-modern.exe` starts, an offline game plays, saves and loads as on Linux; also from a
    folder with an umlaut in its name (only compiled, never tried).
51. One machine: host on Windows, join from WSL or with a second window at `127.0.0.1`, code typed.
    The firewall's question for TCP and UDP 24642: allow private networks.
52. Two people play four quarters: neither sees the other's moves before the quarter ends; both see
    the same Standings after it.
53. Two machines in one LAN: the game is in the list "Games on this network" within about 2 s and goes
    about 6 s after the host quits; Windows with Linux.
54. End the quarter, take it back, change something, end it again.
55. A guest closes the program in the middle of a quarter and joins again with the same address and
    code: its moves and its "ended" are there. The network cable out for a moment: the screen stays
    with "Connection lost. Trying again."; after 2 minutes "Rejoin".
56. A guest is away: the host ends the quarter for it ("End with moves so far"); next time a computer
    plays for it for two quarters ("Computer plays"), then the person comes back. "Wait for them" and
    "Release seat" too.
57. The timer at 2 minutes: "Time left" counts, at zero the quarter ends by itself.
58. The host saves, everybody quits, the next day the host opens the file ("Host a saved game", or
    "Load Game" on the title): a lobby with a new code, all have their seats.
59. Give a technology; two people give the same person one each: the texts on the Balance Sheet of all
    three. The tooltip and the text on Trading, the empty Technology list after a gift, a partner gets
    D 00 at most, "Gifts of last quarter" for giver and receiver, long lines wrap.
60. The host quits ("It is saved."): the guests see "The host has ended the game."; the file
    `network-<game id>.eos` is in the preference folder and can be hosted.
61. The look of the new screens on a real display at 1024 and larger, nobody has seen them there:
    Network screen, the host's form, lobby, "Players" and time on the tab row, the Players window, the
    question on leaving. A minimised host window: the game goes on for the guests.
