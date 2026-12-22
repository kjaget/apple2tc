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
   Every module type shows a picture: cyan lights for Research,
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
8. F2 Balance: the balance sheet shows the current cash, savings and loans, and
   updates after a turn. A bad amount in a money field (two decimals, a minus sign, more than
   the limit) gets a red outline and a red message beside the row, and its button is greyed;
   the text stays until you change it, and Esc brings back the last good amount.
9. F3 Commerce: the Advertise action updates the screen and the balance. A price typed in the Price column applies on Enter or on a click elsewhere; the four buttons beside it step it; a bad price is red.
10. F4 Research: research projects can be chosen and the progress updates.
11. F5 Probes: the launch modal opens, lists the probe options, and launches a
    probe.
12. F6 Standings: the standings table shows all players; the News panel and
    the MissionEnd panel show after a mission ends.
13. F7 Shuttles: the shuttle list shows shuttles and their state.
14. New Station modal: it places a new station and closes.
15. Encyclopedia modal: the search box finds an entry and shows its text.
16. Save through the dialog: Save opens the file dialog, a name without a suffix
    gets `.eos`, and the file is written.
17. Load through the dialog: Load opens the file dialog, the saved `.eos` file
    loads, and the screen matches the save.
18. Full Research mission: start a game, play turns until a Research mission
    runs from launch to its end, then check the MissionEnd result and the
    Standings.
