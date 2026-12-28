# EOS modern port: playtest list

Run the application with `build/owi` (Debug or Release build). Each
item is one thing to try by hand; note what differs from the expected result
and where. Items 1 to 61 keep their old numbers and were fitted to the new
pages on 2026-12-26; 62 to 69 are new. Items 70 to 79, the relay, came on 2026-12-27, and item 80,
the station templates, on 2026-12-28.

## Results of 2026-12-27

Tried: items 1 to 10 and 18. All of them are good except for what is listed here. Not tried yet: the
Shuttles page (F7 in item 3), items 11 to 17, and 19 to 79.

All of it is changed now. Please look at these again; the items below say what to expect:

| | Where | Found | Now |
| --- | --- | --- | --- |
| A | Any page | A game could not be left for the main menu. | "Main Menu" at the right end of the foot (4). It offers to save first. |
| B | Network game, host (60) | Leaving asked only "Leave the network game?". There was no choice of the file to save to. | "Save and Leave" asks for the file, as Save Game does. |
| C | Title (1) | "INC." had a black checkerboard round it. Against the sky it could not be seen, but "INC." stands on the Earth. | The shadow of the letters only darkens the picture behind them. |
| D | Balance (8) | The streams from the modules were too wide. They overlapped even with a modest income. | They keep clear of each other, and a small income has narrow streams. |
| E | Balance (8) | A double click on a module did nothing. | It opens Commerce with that module marked, so that its price, and with it its use, is quickly changed. |
| F | Research (10), Commerce (9) | An activity stayed highlighted when a module was pressed after it. | Only what was pressed last is highlighted. |
| G | Stations (7) | "It does not fit on the grid" | "Does not fit on the grid" |

The idea of station templates, a partly built station that is saved and loaded into a new one, is
built as well: item 80.

## What to try

1. Window opens: `owi` shows a window with the title screen: the Earth from a low orbit, the
   name, and New Game, Load Game, Network Game, Options and Quit.
2. Mouse: clicks and wheel scrolling work on the title screen and on every page below.
3. F-keys: F1 to F7 switch to the pages below, in order. The keys in the bar have three letters (STN
   FIN COM RES PRB RNK SHU); the full name shows when the mouse is over one. SHU is there only with
   the Shuttles rule.
4. Title: New Game, Load Game, Network Game and Options open and close again (Back, Close or Esc).
   Quit leaves at once from the title. During a game, "Main Menu" at the right end of the foot asks
   "Leave this game?" and then shows the title, and closing the window asks "Quit the game?". Both
   offer to save first. If the file dialog is canceled, the game goes on.
5. New Game: missions with their patches at the left, the briefing with goal, length and end in the
   middle, players and rules at the right. Start begins a game with the chosen mission, players and
   rules.
6. Briefing: it shows at the start of a new game and closes (Begin or Esc), and the News opens at
   item 1; after a load neither shows.
7. F1 Stations: a card for each station at the left, with life support, galley, power and crew; the
   station on its grid in the middle, over the planet or moon it orbits; the modules at the right,
   and below them the chosen one. The grid places modules; the chosen one can be switched to
   Research, Commerce or Inactive: This one, All here or All stations.

   Every module type shows a picture: magenta lights for Research, green for Commerce, dark when
   Inactive, and a docking port at each connection point (Command: three on its first cell, one on
   its second). Hovering one shows its name and use. The three letters above the module list (COR
   ENG TEL RSC SHU FAB CGO OTH) have the colour of the band on the group's modules.

   With a module chosen, hovering an empty cell shows where it would go: green when it can be placed
   there, red when not, with the reason in a tooltip. The cell under the mouse is the module's first
   tile; at rotation 0 a module two tiles tall runs up from it, and R or "Turn (R)" turns it a
   quarter turn clockwise about that cell. A module is accepted only where one of its connection
   points meets one of the station on the facing edge.

   A module that needs a technology says which ("Transport B 50") in the list; hovering it shows
   your own level too.
8. F2 Balance: last quarter's income by module at the left, in the middle the flow of the money from
   the modules into the tank of cash and out to the costs, at the right the bank and the trade. The
   streams from the modules grow with the income and never cover each other. A double click on a
   module opens Commerce with that module marked. The page updates after a turn. A bad amount in a
   money field (two decimals, a minus sign, more than the limit) gets a red outline and a red
   message above it, and its button is greyed; the text stays until you change it, and Esc brings
   back the last good amount. After an action its field is 0.0 again.
9. F3 Commerce: the table has two groups, "This quarter" (No., Price, To operate, and Expected =
   modules x price at 100% use) and "Last quarter" (No., Charged, Use, Received, Total op, Profit).
   "This quarter" at the right sets all costs against the income at 100% use and at last quarter's
   use, and follows a change of price or of a module's use at once. Below it are the demand and the
   modules of the activity that is chosen in "Market demand". Only what was pressed last, an
   activity or a module, is highlighted. With Ads on, Advertising lists the ads for that activity,
   and "Advertise ..." updates the screen and the cash. A price typed in the Price column applies on
   Enter or on a click elsewhere; the four buttons beside it step it; a bad price is red.
10. F4 Research: your labs at the left, each with Enhancements or Breakthroughs, the 16 technologies
    at the right with your level, the marks of the other players and the module that opens next.
    Lines run from a lab to the technologies it works on. Pressing either one lights its own lines
    and takes the highlight from the one before; above them are the technology's text, the levels of
    all players, and the Tech points your level is worth, with how many each letter brings (20 in
    Research, 2 to 25 in Search Life).
11. F5 Probes: a press on a world on the map, or on a place at the right, chooses the destination;
    the page shows the quarters until the probe is there, the cost and the cash after it, and
    "Launch Probe" launches it. Your own probes are listed at the left, with the way they have gone.
12. F6 Standings: the mission and the ranking at the left, a shuttle for each player that is higher
    the more points it has, the technologies of all players at the right. When a mission ends the
    game goes to this page, which then has the result at the top: the winner and the margin, Play
    on, Restart mission and Main Menu; the ranking says how far each player is behind the first. The
    other pages can still be opened. "Play on" goes back to the Stations page with the news of the
    quarter; the game then has no end, and the result does not come again.
13. F7 Shuttles: the flights by quarter at the left, with "Ready on shuttles" below them; the cargo
    bay of the chosen flight in the middle, with your modules at their places; "Modules to send" at
    the right. A chosen module shows dimly where it would go in the bay; "Load Module", or a press
    on it there, loads it.
14. New Station: eleven cards for the type (Free Form is a station of modules on a grid, the others
    are built from cargo), and a world and a place for it. Choosing a type also picks its usual
    place (the Catcher: Lagrnge 2), and another place may be pressed. Launch places the station,
    selects it and closes the window. On the station's page, Change Type is there until a module is
    placed or cargo is delivered. A station with modules has no type to choose: above the grid it
    counts the modules at work towards Science Lab and the others, and "Details" explains this and
    has the key "Make it a Cargoliner", greyed with a reason.
15. Encyclopedia: five lists (planets, station classes, modules, activities, missions); the search
    box finds an entry in all of them. An entry shows its picture and its text, and the cards below
    the text (what it takes, what needs it) lead to their own entries.
16. Save through the dialog: Save Game opens the file dialog, a name without a suffix gets `.eos`,
    and the file is written.
17. Load through the dialog: Load Game opens the file dialog, the saved `.eos` file loads, and the
    screen matches the save. Without a system file dialog (no zenity and no desktop portal) both
    open the game's own list: the saved games of its folder, the newest first, each with its
    mission, date, quarter and players. Two clicks on a game load it. The button says Overwrite for
    a name that exists.
18. Full Research mission: start a game, play turns until a Research mission runs from launch to its
    end, then check the result on Standings.
19. Money field, typed and not sent: in a field of the Balance page type an amount and do not press
    its button: cash, savings and loans do not change. Press the button, without Enter: the amount
    is applied once, the balances change by it, and the field goes back to 0.0. The keys 25%, 50%
    and Max only fill the field.
20. Commerce price, typed and not sent: type a price in the Price column, do not press Enter or
    click elsewhere, then press one of the step buttons: the step counts from the typed price, and
    the price shown is the typed price plus or minus the step.
21. Income figures: on F2 Balance and F3 Commerce, the last quarter's figures show a value wherever
    the original shows one; a "-" stands only where nothing was in commerce. Last quarter's costs
    never show below 0.
22. Dialog over a page: open one (for example the Encyclopedia or New Station) while a page is
    shown: the page stays drawn darker behind it, clicks and keys reach only the dialog, and closing
    it returns to the same page with its values unchanged.
23. Two-player win: start a two-player game (two Human players, or a Human and a computer
    player), play to the end of a mission that a player wins: Standings names one
    winner, the player who reached the mission's goals and leads in the points (both on a tie).
24. News: Previous is greyed on the first item and Next on the last. The left and right arrow keys
    do the same as the two buttons, and a press on an item in the list shows it.
25. Cargo from the grid: place Dry Dock modules on a modular station, open a New Station of the type
    Dry Dock. Select a placed Dry Dock module on the first station: the inspector's "Deliver all N"
    delivers up to 20 of them, they leave the grid, no cash is paid, and the Dry Dock is complete at
    20. Before the new station exists the buttons are greyed and the text above them says what is
    needed.
26. Cargo-built stations: a station whose class is Space Hospital, Dry Dock, Settlement, Fuel Depot,
    Ore Mine, Catcher, Materials Plant, Fabrication Plant, Space Colony or Jupiter Explorer shows
    its picture in place of the grid. The picture is a dim blue plan at first, then shows the
    station a quarter, half and three quarters built, and complete; the panel "Cargo" at the right
    counts what is delivered ("7/20"). It has no Shift keys and no module list, and is counted below
    the list of the stations by its class.
27. Building rules: a station outside Low Earth Orbit greys Deliver ("Deliver from Low Earth Orbit;
    ..."), and hovering its grid with a module shows red with "Only stations in Low Earth Orbit can
    be built up". On a Cargoliner in flight the keys for the use of its modules are greyed, with the
    reason. After the 12th Space Hospital module, Commerce shows 24 Hospital modules, 12 in
    research.
28. Money and technology limits: a debt or savings at 429,496,729.5 stays there and Next Quarter
    still works, with 0.0 interest shown for next quarter. With "Rebalanced rules and modules" off,
    a technology past Z reads like "Z+3 45" and stops at "Z+165 99", keeping the level-D colour. On,
    it ends at Z 99 (item 41).
29. New Game has a second switch that is on, "Rebalanced rules and modules", with a tooltip,
    independent of "Own growth for each technology". With it on, Mars Rescue's briefing (New Game,
    the letter at the start and the Encyclopedia) says "by Spring 2000", and the changed modules
    show their new prices and technology levels (a price may already be 10-20 % higher at the
    start). Off, it says "by Fall 1999" with the original values.
30. With Shuttles on, nothing can be placed in quarter 1, and the inspector says to load on the
    Shuttles page. A module loaded on a shuttle of the coming quarter is ready then, places without
    costing cash, and is gone the quarter after if left unplaced; "End this quarter?" warns of that.
31. New Game: a player set to Computer offers Novice, Average, Skilled, Advanced and Expert, all
    five in one row, with Average selected. In a mission won by points (Research, Shuttle!, Search
    Life) a Skilled computer has loans from the first quarters, and Average and Skilled computers
    switch their modules to research near the end.
32. New Game in Dry Dock, Mars Rescue, Lunar Base and Space Colony: under the briefing stands
    "Computers from Average to Expert work towards this mission's goal.", whatever the two switches
    say. In these missions computers build the goal's stations: an Expert has its Dry Dock by about
    quarter 10, with Shuttles on by about quarter 16. With a computer among the players, Shuttles on
    and Rebalanced off, a second note says "Computers ignore the shuttles and build at once, as in
    the original."
33. An Expert builds stations of its own layout, not the ones the other computers build, and Next
    Quarter answers within about a second.
34. Shuttle! (Shuttles and Rebalanced on): computer stations are still empty at the end of quarter 1
    and then grow. New flights appear at the start of each quarter. What the computers load is not
    shown (item 44).
35. Lunar Base with Shuttles on: computers gather cargo on a freighter for some quarters. The first of
    three Skilled or Expert computers finishes the Lunar Settlement around quarter 28 to 32, the first of
    three Average ones around quarter 31 to 34.
36. Shuttle! with Shuttles on and Rebalanced off: computers at every level build at once from
    quarter 1 and put nothing on the shuttles, as the original's do, while you wait for your
    shuttles. The note under the briefing on New Game says "Computers ignore the shuttles and build
    at once, as in the original."
37. Difficulty: below the missions on New Game, Easy, Normal (selected) and Hard, and a line such as
    "People start with 150.0, computers with 200.0." (Mars Rescue adds "The mission lasts 16
    quarters." with "Rebalanced rules and modules" on, 14 without it). The bar shows your money at
    the start, and quarter 1 begins with it. The briefing names the real end date of Mars Rescue
    (Rebalanced with Shuttles on Normal: Spring 2004), Standings shows the difficulty under the
    mission, and Restart mission keeps it.
38. Ore: select an Ore Mine, a Catcher, a plant or a Space Colony. "Ore supply" at the right shows
    the ore chain of that planet from the mines to the colony, what the station does with ore, the
    quarters left to 40 units and what holds the chain up.
39. Encyclopedia: every class has its picture, a description and its requirements, every activity
    its sentence.
40. Two Space Colonies at one planet: "Ore supply" of the second says "Another Space Colony here
    gets all the ore until it is complete." A colony that has its ore but not its modules says "The
    colony has its 40 units of ore."
41. Research page, from D on: with an activity chosen the page says "Each level takes 1.10 times the
    research of a level below D."; at Z 99 it says "This is the highest level. More research brings
    nothing." Hover over the two goal buttons of a lab: Enhancements says "Four chances per module
    and quarter for 5 points each. Science Labs raise them."; Breakthroughs says "One chance per
    module and quarter for 20 points. Science Labs raise it."
42. News, over a few quarters: the News also reports upkeep or prices going down (for example "EOS
    Central lowered the operating cost for the ..."). The Stations page shows the new value, never
    below half of the first one.
43. Commerce with Ads and "Rebalanced rules and modules" on: Advertise takes the money and "Works
    when the quarter ends. Ordered so far: N" rises, but Use moves only after Next Quarter. With
    Rebalanced off the ad works at once, and this line is missing.
44. Rebalanced game with Shuttles and two or more people: the flights are listed from the start of
    each quarter. Each player sees the full free tons of a flight (less the cargo of outside users)
    and only their own modules in the bay, also after another player has filled the same flight.
45. Rebalanced game with Shuttles in Lunar Base, against one Average, one Skilled and one Expert
    computer: the Expert usually wins (about 70 of 100 games, around quarter 30), Skilled sometimes
    (27), Average hardly ever (6). In Mars Rescue it is 52, 34 and 9 of 100.
46. Rebalanced game with Shuttles in a mission without a goal: Expert computers switch their
    modules to research earlier than before, in about the last 4 of 8, 6 of 16 or 9 of 24 quarters,
    one more or one less with a habit.
47. Rebalanced game with two people: the Balance page says "A gift arrives at the start of next
    quarter." Give cash, a module and a technology: your cash and ready stock drop at once, and the
    other player has all three only after Next Quarter. After the gift the page no longer offers that
    technology in the same quarter.
48. Mars Rescue, Rebalanced, Shuttles on, difficulty Normal, against three computers, doing
    nothing: in most games one of them has the Space Hospital before quarter 32, usually around
    quarter 29 or 30. With the difficulty Hard the mission lasts 28 quarters, and in more than half
    of the games none of them has it in time.
49. The level Advanced, between Skilled and Expert: play the same mission against three Skilled, then
    three Advanced, then three Expert computers. Each should feel harder than the one before. Known
    exceptions with Shuttles on: Advanced plays about as well as Skilled in Mars Rescue and little
    better in Space Colony, and in Research it is nearly as strong as Expert.
50. Windows: `owi.exe` starts, an offline game plays, saves and loads as on Linux; also from a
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
    Then quit at one machine and join at another one (Windows and Linux) with the code
    from "Players" and the same name: the same seat. With another name: "No open seat."
56. A guest is away: the host ends the quarter for it ("End with moves so far"); next time a computer
    plays for it for two quarters ("Computer plays"), then the person comes back. "Wait for them" and
    "Release seat" too.
57. The timer at 2 minutes: the time left counts down under the own name in the bar and flashes in
    the last minute; at zero the quarter ends by itself.
58. The host saves, everybody quits, the next day the host opens the file ("Host a saved game", or
    "Load Game" on the title): a lobby with a new code, all have their seats.
59. Give a technology; two people give the same person one each: the texts on the Balance page of
    all three. The sentence on technologies (below the list, or as the hint of "Trade Technology"
    where there is little room), the empty list after a gift, a partner gets D 00 at most, "Gifts of
    last quarter" for giver and receiver.
60. The host leaves, with "Main Menu" or by closing the window: "This ends the game for everybody."
    "Save and Leave" asks for a file first, and the game ends only when it is written; "Leave" ends
    it at once. The guests see "The host has ended the game." Either way the file
    `network-<game id>.eos` is in the preference folder and can be hosted.
61. The network screens on a real display at 1024 and larger: Network Game, the host's form, the
    lobby, the own name and the time in the bar, the Players window, the question on leaving. A
    minimised host window: the game goes on for the guests.
62. The two looks: F10 changes between Mission Control (blue) and Flight Deck (grey), F8 between
    Open and Whole screen (not on the title), F11 the size of the text, on every screen. "Options"
    has the same three. After a restart the game looks as it was left.
63. Window sizes: drag the window from full screen down to 1024 x 768 on every page: nothing is cut
    off or lies over something else, and a small window has the large text. Scaling of the display
    at 125 % and 150 % on Windows.
64. Leave the mouse alone on the Stations page: after 5 seconds the grid, its letters and the Shift
    keys fade and the station is alone over its planet. The first movement brings them back. With a
    module chosen, over an empty cell, it takes 15 seconds. A click without a movement places
    nothing.
65. Without the mouse: Tab and the arrow keys go from button to button with a frame round the chosen
    one, Space or Enter presses it, on every page and in every dialog.
66. "End this quarter?": a report for each page with GO, or HOLD where something is forgotten or
    missing. A press on a report goes to that page; Enter means Yes.
67. Right click on the name of a station in the list changes the name; right click on a placed
    module opens the menu of its use.
68. The pictures: behind the grid is what the station orbits. Low Earth Orbit, the Moon, the Lagrange
    points and each planet have a picture of their own. The text over them can be read in both views,
    and nothing in the hardware is impossible.
69. The program on the Windows graphics card for an hour: no stutter, memory use stays about the
    same.
70. Follow `relay/README.md` on a public machine: `journalctl -u owi-relay` shows the line that says
    the relay started and listens on port 24643, and `systemctl status owi-relay` shows it running.
71. The Network screen: "Also through a relay" shows "Relay" and "Relay key", the key as dots. Type,
    select and scroll in a long key: the dots follow the cursor. With a key kept from last time the
    box starts ticked.
72. Host with the relay's name and key: the lobby's lines say "Relay <name>: connecting", then
    "open", with the same code as on the local network. A friend elsewhere picks "Relay" under
    "Join" and joins with the code and no key. Play four quarters.
73. One guest on the local network and one through the relay in the same game: both see the same
    quarter and the same moves.
74. A wrong key: the lobby says "Relay <name>: Wrong relay key." and stays open on the local
    network. A wrong code: "No game with this code."
75. `sudo systemctl restart owi-relay` in the middle of a quarter: the guests see "Connection lost.
    Trying again.", both sides come back by themselves within about 20 s, and no move is lost. A
    player on the local network notices nothing.
76. A guest pulls the network cable for a minute and plugs it in again: the game goes on for that
    guest without a restart of the program.
77. The host quits; the next day the saved game is hosted again over the relay with a new code, and
    the guests have their seats by their names.
78. Take a key out of `/etc/owi-relay/keys` and run `sudo systemctl reload owi-relay`: hosting with
    that key is refused, and a game that runs goes on.
79. (Optional, one Windows PC, no public machine.) In a console: `owi-relay.exe --new-key`, put the
    key into a text file, then `owi-relay.exe --keys FILE --bind 127.0.0.1`: it says that it listens
    on port 24643. Start `owi.exe` twice. Host in one with the relay 127.0.0.1 and the key; join in
    the other with "Relay", 127.0.0.1 and the code. The console names each game and guest, never the
    key or the code. End the relay with Ctrl+C.
80. Station templates: on F1 Stations the tab "Templates", beside "Modules" at the right, opens a
    list that is empty at first. Build a small station and press "Save This Station": it is in the
    list with a picture, its name, its cost and the number of its modules.

    Go to an empty station and choose the template. It shows on the grid, green when it can be
    placed. Move the mouse over the grid: the template goes with it, and at the edge it stays inside
    the grid. A press buys all its modules at that place and switches them as they were. "Place
    Template" does the same at the place where the template was saved.

    When the cash is not enough for all of it, or something is in the way, nothing is placed and
    nothing is paid: it is red on the grid, and a text at the mouse and above the button says why. In
    the list the cost is red when you cannot pay it.

    On a station with other modules the template has to dock to them, as a single module does. When
    the mouse is on a module that is in the way, the template is not drawn, and a press chooses that
    module. On a station that has some of the template's modules already, "Place Template" puts it
    over them, and only the others are bought.

    The first station of a new game is empty, so the quickest way to try this is to save a template
    for less than 200.0, go to the main menu and start another game: the template is there. It is
    also there after the program was closed. "Rename" and "Delete" change the list.

    With Shuttles on, "3 of 9 ready" stands in place of the number of modules. Those that are ready
    are placed, and the rest in the quarters in which they arrive.
