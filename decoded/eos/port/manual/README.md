# The game manual

`manual.pdf` is the manual for players: 25 pages, US Letter. Its text is in `manual.typ`, its look in
`style.typ`. It describes the rules as the game plays them by default and says nothing of older versions. The
spelling is American.

## Making the PDF

    ninja -C build owi-manual

The target writes `modules.json` from the game's own data (`Modules.cpp`) and sets `manual.pdf` with Typst, which
CMake fetches the first time (Linux x86-64). Both files are kept in the repository and stay as they are when
nothing changed. The release targets run it first and put the PDF in the archives
(`packaging/release.cmake`).

Only the fonts of the repository are used: Lato in `fonts/` for the text and Chakra Petch in
`frontend/skin/data/fonts` for the headings.

## What to change when

* **The game's name, tag line or organization** (`../NAMES.md`): the names at the top of `manual.typ`. The
  words "Federation" and "Space Director" also occur in the text. The lettering on the cover comes from
  `frontend/skin/data/name.png`.
* **A module's values** (`state/Rebalanced.cpp`): the tables of Appendix A and the views of Appendix D follow by
  themselves. A value named in the text has to be changed by hand.
* **A rule**: the chapter about it. The example game has to be played again if commerce or the random numbers
  change.

The hints are general on purpose: nothing from `balance/` belongs in the manual.

## Pictures

`python3 pictures.py` (needs Pillow) makes the ones that come from the game's art. With a folder of screen shots it cuts
those to size as well; the table `SHOTS` names them. All are 2560x1440 in the look Mission Control, and those
that start with `large-` have the larger text.

* Pages of the demo game: `owi-shot FOLDER --size 2560x1440 [--large] PAGE`; take `mission-control-` off the
  names.
* `start-market`, `q1-...`, `q2-...` and `q3-balance` show the example game of Chapter 1, played by the moves in
  the text: Research, Normal, seed 1987, an Average computer in seat 2. No tool in the repository makes them.
