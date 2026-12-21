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
6. Briefing modal: it shows at the start of a new game and closes.
7. F1 Stations: the station builder places and removes a module; the station
   panel shows the station's data; the advanced classes screen opens from it.
   Every connection point of a placed module shows as a small yellow triangle on
   the edge of the cell it leaves from, pointing out (Command: three on its first
   cell, one on its second). With a module chosen, the inspector shows its
   footprint and points at the current rotation, and hovering an empty cell
   shows where it would go. The clicked cell is the module's first tile; at
   rotation 0 a module two tiles tall runs up from it, and R turns it a quarter
   turn clockwise about that cell. A module is accepted only where one of its
   triangles meets a triangle of the station on the facing edge.
   Module use: a support or commerce module is placed with the inspector's
   "Place as" pick (Support/Inactive, or Research/Commerce/Inactive), with no
   Apply step; if it cannot be turned on, it is placed Inactive and the status line
   says why ("Did not activate.. Need to place Command and Logistic Mods", or
   "You need more Pwr modules to activate it"). A right click on such a placed
   module opens a menu of each use for This module, All <type> modules on this
   station and All <type> modules (every station); a left click shows the same
   choices in the inspector. Command, Logistics, connectors and cargo show just
   "Placed", with no use and no menu.
8. F2 Balance: the balance sheet shows the current cash, savings and loans, and
   updates after a turn.
9. F3 Commerce: the Advertise action updates the screen and the balance.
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
