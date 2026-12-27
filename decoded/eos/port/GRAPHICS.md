
Thoughts about graphics

Classes 
  - skin the UI
  - graphics for modules in the station
  - splash screen?
  - background graphics
    - first screen / new game
    - star field / planets behind station after user is idle there for a bit
  - encyclopedia graphics for planets & moons
  - not in original game - perhaps icons / pictograms for tech / commerce activites?


General feel is what the future might look like from someone in the mid 80s, influenced by NASA marketing as well as movies like 2001.  Should be optimisic with realism, trending more speculative but still grounded for modules which unlock later.  

Modules should be vaguely influenced by the feel of the original artwork, but not just a copy or direct moderinzation with more resolution and color.  

A bit better than 8-bit retro pixel graphics, but not photorealism either. And not cartoony.  Should be believable enough without showing too much detail. We're not recreating the specifics of the ISS, instead, it should be the feel of space to someone with imagination based on that reality.

Module graphics should be functional as well - attachment points should be obvious and mate up well with each other

Skin will need some iteration. The original game can again be an inspiration but not something to copy.  Want to add a space feel rather than feeling like we're playing a spreadsheet.

Perhaps first step is to extract original module graphics for reference, then come up with a handful of different designs for a few modules which match the goals in this doc. We can iterate from the good points of each - expanding the doc and keeping the best examples.

---

# Status: the looks of the pages (2026-12-26)

Every page and dialog is drawn new, in two looks the player can choose (Options, or F10): Mission
Control (blue) and Flight Deck (grey). The title shows the Earth from a low orbit, and behind the
grid of a station is the planet or moon it orbits. The code that drew the old pages is gone; it is in
git before the commit "eos port: two looks for the screens".

**To look at everything:** `build/eos-shot FOLDER` writes pictures of 153 pages, each in both looks
(`README.md`, "Looks, view and keys"). `PLAYTEST.md` says what to try by hand.

## Decided (Kevin)

* Blue and grey both stay, for the player to choose. The white look is out.
* The font is Chakra Petch, in the text size of round 2.
* The menu keeps the codes of three letters: STN FIN COM RES PRB RNK SHU.
* F8: Open (the page beside the picture) is what a new player sees; Whole screen stays an option.
* The backdrops are pixel pictures of moderate resolution, not photographs.
* The grid hides when nobody has used it for a time, so that the station stands alone over its
  planet.
* Hardware must be possible. The first solid rocket boosters went through the wings of the orbiter.
* The game will not be called EOS or Space Program Manager. It is "Orbital Works, Inc." with the
  tag line "Vertical Integration in the Space Age" until a better idea comes (2026-12-27).

## How it is made

* Sizes in the code are pixels at 1920 x 1080; `skin::px` scales them to the window.
* The pages draw only with `frontend/skin/`: panels, keys, tiles, meters and texts in the look that
  is on. The colours are in `kColours` in `Skin.cpp`, and the same ones in `art/skin/pieces.py`, which
  draws the frames and keys. Change both.
* A backdrop has 960 x 540 dots of 2 x 2 px in 96 colours. It is loaded when it is first shown.
* A new page also goes into `checks/demo/Pages.cpp`: then `ui_layout` checks its texts in ten window
  sizes and `eos-shot` takes its picture.
* The name is in one place, `art/skin/name.py`: change `TEXT`, `ROWS` and `MARK` there, run
  `python3 art/skin/name.py frontend/skin/data`, and rebuild. The title of the window comes from it
  too. A letter that is not in `LETTERS` yet has to be drawn there.

`art/draw-looks.sh [OUTDIR]` draws all of it again in about three and a half minutes, the same files
byte for byte. Without OUTDIR it writes into `frontend/skin/data/`, which the program is built from.
Each script can also run alone (`python3 art/backdrops/render.py OUTDIR moon`); its first lines say
how.

| Script in `art/` | Draws | Seconds |
| --- | --- | --- |
| `skin/pieces.py` | frames, keys, lamps and meters of both looks | 2 |
| `skin/name.py` | the name on the title and the mark in the bar | 1 |
| `skin/marks.py` | the icons, the metal and the map of the world behind the pages | 2 |
| `skin/cargo.py` | the modules in the bay of a shuttle, from `art/round3/sprites` | 2 |
| `skin/patches.py` | the patches of the seven missions | 3 |
| `vehicles/render.py` | shuttle, heavy lifter, probe and relay | 60 |
| `backdrops/ground.py` | the desert, the Cape and the launch pad, for the News | 37 |
| `backdrops/moons.py` | the moons, for the Encyclopedia | 41 |
| `backdrops/globes.py` | the Sun and the planets of the Probes page | 19 |
| `backdrops/render.py` | the title and what the stations orbit | 44 |

The Earth is drawn from real coasts and heights. `art/geodata/fetch.py` fetches them once (about 65 MB,
not in git); `draw-looks.sh` does it when they are missing.

## Open

* The name and the tag line. The game's own texts still say "EOS Central", and the letter at the start
  "Earth Orbit Stations".
* So far the pages have run without a window only: on Linux with software OpenGL, and on Windows in
  the checks, which use no OpenGL. They have not been seen on a display with a graphics card.
* Under WSL the pages use 5 to 9 CPU cores, because OpenGL is computed there (`README.md`, "OpenGL
  under WSL2/WSLg").
* There is no sound.

---

# Status: module graphics (updated 2026-12-24)

All 39 modules that can be placed have pictures in the game, in the round 3 style, which is settled.
The ten stations built from delivered cargo have pictures in the same style (see "Cargo-built
stations"), after one round of feedback.
The fixes of "Review of the pictures in the game" are in the pictures (see "Round 4 (P16)"), with the
three changes Kevin asked for after them and the faces on six more modules.
**To resume:** see what is left in the plan P16 (`docs/plans/2026-12-23-eos-p16-art-fixes-twice-plan.md`);
its changes to the modules are done. Or play with the pictures and note what doesn't
work (see "To watch while playing").

## Images

Round 3, the chosen style (view the station images at 100% zoom):

* [In the game, 1920x1080](art/round3/in-game-1080p.png),
  [the cargo modules](art/round3/in-game-cargo-1080p.png) and
  [the last 13](art/round3/in-game-others-1080p.png)
* [All 39 modules, original next to each state](art/round3/modules.png)
* [Full 12x12 station, 64 px cells](art/round3/station-64px.png), the size at 1080p
* [Full 12x12 station, 44 px cells](art/round3/station-44px.png), for smaller windows
* `art/round3/sprites/` (transparent, 128 px per cell, every state and rotation) and
  `art/round3/small/` (64 and 44 px, unrotated only) are not in git: `render.py` writes them

![Round 3 modules](art/round3/modules.png)
![Round 3 station](art/round3/station-64px.png)

Round 2, for comparison: [modules](art/round2/modules.png), [station](art/round2/station-64px.png).

Round 1, five modules in three styles, kept for reference:

* [Comparison sheet](art/round1/compare.png)
* Stations: [A, NASA concept painting](art/round1/station-concept.png),
  [B, 2001 model work](art/round1/station-model.png),
  [C, 16-bit pixel art](art/round1/station-pixel.png)
* [All 40 original module pictures](art/round1/original-modules.png)

## Feedback so far (Kevin)

* A was the least favourite: not enough contrast, too much plain white.
* B has good crispness and detail, but may be too busy at real size, and its colours are muted.
* C has the best colours, greys and contrast, but is less crisp than B.
* Solar panels should be blue, not realistic black.
* Don't go much further into the future: the game covers only about a decade.
* Show module state with coloured lights or windows, plus some shading.
* The shapes are fine so far.
* Identify modules by shape plus a coloured band, with no text on the hulls.

On round 2:

* A step in the right direction, but a bit too cartoony: bring back a little more of B's detail.
* Inactive modules look about right in context. Don't change them.
* Use 64 px cells: definitely an improvement.

On round 3:

* Much better with more of B. Stick with this level of detail.
* Commerce lights are green, not yellow.
* Bands follow the game's module groups for now; look again after playing with them. The module
  list's headings have the same colours.
* Put these ten in the game and play with them before drawing the rest. Keep everything needed to
  generate the rest.

On the lights, after a playtest (2026-12-22):

* Cyan for Research and green for Commerce are hard to tell apart. Research is now magenta;
  Commerce stays green.

On the review of 2026-12-23 (see "Review of the pictures in the game"):

* The scale target is approximate. This is a game, not hard science fiction: try to be plausible,
  but a stretch for artistic reasons is not a big deal.
* Leave the Jupiter Explorer alone: we call it an homage.
* Colours can be revised in a separate step if needed. First a pass over the overall scale.

On the P16 comparison of the two sets of fixes (2026-12-24), in his words:

```text
1. opus for everything. Requested changes :
 - energy platform, space telescope and chemical lab, resource platform, agriculture lab use opus' right side new window location, but have them curved to match the surface they're on
 - for the surface stations (settlement, depot, mine) the cranes (yellow arms) should look like they're coming up from the surface rather than working in a flat 2d plane
 - Dry dock ship at 75%
```

and his correction, the same day:

```text
right side windows was my mistake - should be left side windows, on the round part of the module
```

Asked for, and **done** (see "Round 4 (P16)"):

* (T15) Energy Platform, Space Telescope, Chemical Lab, Resource Platform and Agriculture Lab: the
  windows in the new place of the Opus pictures, on the left side, on the round part of the module,
  curved to match its surface.
* (T16) Settlement, Fuel Depot and Ore Mine: the cranes (yellow arms) should look as if they come up
  from the surface, not as if they work in a flat plane.
* (T16) Dry Dock: the ship at 75%.

## Round 4 (P16)

The fixes of the review of 2026-12-23 were done twice, by two models, and compared beside the
pictures before them. Kevin chose arm a (Opus) for both the modules and the stations.

* Modules: porthole panes and state lights no longer make faces on the modules the review named, and
  `cupola()` has seven panes lit alike. Dishes have thin struts and a feed horn. The Forestry Lab is
  a crew cabin with a big unlit camera that looks down, the Computer Lab a crystal furnace and a
  sealed chamber with wafers, the Chemical Lab a ribbed reactor, a feed tank, a column and pipes.
  The cargo loads of the Fabrication Plant, Mine/Ore and Jupiter Explorer are new and can be told
  apart at 34 px.
* The windows on the ball of every module drawn with `node()` (Energy Platform, Space Telescope, Chemical
  Lab, Resource Platform, Agriculture Lab, Space Alloys Lab, Building Platform) are cells of the hull's own
  grid: `gore()` gives the three panes straight sides, and edges that bend exactly as the hull's horizontal
  seams do. (A first version bent the whole strip with the ball's outline; that was too much.) The Energy
  Platform's two lit strips are one row of windows, low on the drum.
* Faces on five more modules (T14), named while the first ones were fixed (Kevin kept the Pharmaceutic
  Lab's two drums):
  * Settlement Life: one garden dome and a ribbed hut, joined by a lock, in place of two domes. The hut's
    row of lights is to one side, or dome, lock and lights make a figure.
  * Life B: porthole, a row of four windows and an oblong airlock hatch (`hatch()`) in one line, as on Life A.
  * Deep Space Relay: thin struts that follow the mesh and a small grey feed horn, as in `dish()`; the
    drum's two lit strips are one row of four.
  * Long Connector: one porthole; the other ball has an oblong hatch.
  * Solar Collector: one row of four windows in place of two panes.
* Stations: drawn at about half the old scale of small things (windows of 4 x 6 px in rows .25 cells
  apart, a tug of 52 px). Hangars hold their craft in arms, with no floor or lane lines. The Catcher
  is seen from one viewpoint. The Space Colony shows floors edge-on behind glass. The Dry Dock
  builds a Jupiter Explorer. Work lamps are few and amber, and plating goes on in ragged courses.
* Cranes on the Moon (Kevin's request): tower cranes that stand on the soil. The mast rises towards
  the viewer, the jib covers what it passes over, a line goes down to the load, and a long
  shadow on the ground shows how high it stands. The Ore Mine's digger has a boom that rises and comes down.
* The Dry Dock's ship is there from 75% (Kevin's request), in the grip of the cranes, its head still a
  bare frame. The radiators come at 100%.
* Left as they are: the Catcher's open holds are heaped with ore, and its dish's shadow on the drum
  looks like a bite. The Materials Plant's melting hall is unjoined at 50%. The Explorer's tugs are
  .4 cells long and its stores float beside the cradle. The Hospital has a shadow under its stack.

## Round 3 changes

* Less cartoony: much lighter outlines, quieter colours, less blue in the shadows, big lights
  split into panes.
* From B: a second, finer set of panel lines, bolts and bellows on the docking ports, truss
  lattice, handrails, wing tiles, and small hull equipment, mostly in one patch per hull.
* Commerce lights are green, and the Pharmaceutic Lab's sample ports are grey so they don't look
  like lights.
* Same shapes, states, bands and docking port as round 2. Inactive uses the same dimming, and its
  average brightness is within a few levels of round 2.

## Round 2 style (still the base)

* C's greys, colour, outlines and contrast; B's crisp edges and panel lines; A's smooth
  shading without the paint texture. Important detail is at least about 1 px at 44 px cells.
* One standard docking port everywhere: white flange flush with the middle of the cell edge,
  amber collar behind it.
* The sun stays at the upper left, so each rotation is rendered separately instead of
  turning one image. Rotation K is K clockwise quarter turns, as in the game.
* States: Research has magenta lights (cyan until 2026-12-22), Commerce green lights (amber in round 2), Inactive no lights and the whole
  module dimmed and greyed.
* Bands follow the game's module groups: core orange, energy yellow (modules 9-14), resource
  green (17-21), shuttle red (22-23), cargo tan (27-37). Also comm blue (15-16)
  and fabrication purple (24-26). Round 1's blue band on the Space Telescope was a mistake; the
  game has it in Energy.

Drawn: all 39 module types that can be placed. Module 39 (Probe) is never in the list, so it has no
picture.

The original uses the same crate for all cargo modules, with different letters on it. Here
`carrier()` draws the shared crate and the load tells them apart: Space Hospital a ward with a blue
cross, Dry Dock girders and a folded crane, Settlement Life a dome and a hut, Settlement Power a reactor
and folded panels, Mine/Ore a tracked digger with a toothed scoop and an ore bin, Mass Driver copper coils on a rail, Catcher a net
in a hoop, Materials Plant a furnace, a caster and ingots, Fabrication Plant a purple press on four rods, Space Colony
habitat drums, Jupiter Explorer a gold body with a dish on it and an engine bell.

## In the game

* `frontend/art/module_art.png` holds every state and rotation at 64 px per cell. The build embeds
  it in `eos-modern`; `frontend/art/ModuleArt.cpp` finds and draws the sprites, and also holds the
  group colours for the list headings (keep them equal to the bands in `style()`).
* The preview under the pointer is tinted green where the module can be placed and red where it
  can't, with the reason in a tooltip (`Game::checkPlaceModule`, the same rule as the placement).
* Every page that shows a module uses the pictures. If the image fails to load, the grid shows plain
  cells.
* Cells are 64 px at 1920x1080 and larger in a larger window. They are 42 px at 1280x720 and 30 px at
  1024x768, where the pictures are scaled down.

### Changing or adding a module

1. In `art/round3/render.py`, edit its function, or write one and add it to `MODULES`.
2. Run `python3 art/round3/render.py` and look at `modules.png`, then run `art/check_ports.py`.
3. Run `python3 art/pack.py` and rebuild, `eos-modern` included: it holds the image, and an old
   one with the new table shows scrambled pictures. No C++ change is needed.
4. Run the `ui` checks: `eos-ui_module_art` compares each picture with the module's footprint.

## Cargo-built stations

A Space Hospital, Dry Dock, Settlement, Fuel Depot, Ore Mine, Catcher, Materials Plant, Fabrication
Plant, Space Colony or Jupiter Explorer is built from delivered cargo and never has a module on its
grid. The original shows a picture of it in place of the grid, and so does the port, with a line and
a bar for how far it is ("Dry Dock 20 of 20, complete"). Each station has four pictures: a quarter,
half and three quarters built, and complete. Below a quarter the complete picture is shown as a plan,
dim and blue.

* [The new pictures](art/stations/stations.png) and
  [the original ones](art/stations/original-stations.png)

![Cargo-built stations](art/stations/stations.png)

![The stages of building](art/stations/stages.png)

* They are made with round 3's parts, sun, colours and docking port. The picture is 12 x 12 cells of
  64 px.
* Each follows the idea of its original. The Space Hospital is an asteroid with wards sunk into it:
  domes break the surface and a hangar opens on it, with its craft held in arms. The Dry Dock is a cradle of two
  girders and five bowed ribs; from 75% a part-built Jupiter Explorer lies in it, held by its cranes (engine
  block, one engine, half the containers; the head is a bare frame at first and half plated at 100%). The Catcher is a
  vast net, seen a little from the front, with ore flying in and gathering at the neck; the works
  there load a carrier, and a mast holds the power wings and the silos. The Materials
  Plant has a tower, a works drum, three green-banded tanks and a melting hall that eats an asteroid. The Fabrication Plant is a vast sphere
  with a great door of two sliding leaves. The Space Colony is a wheel with four spokes; behind the
  glass of its rim the floors are edge-on, with the ground on the outer side, farms by the spokes and
  parks between. The Jupiter
  Explorer is a long thin ship after Discovery in 2001, with a round head and a segmented spine.
* The Settlement, Fuel Depot and Ore Mine share the Moon and one set of parts, but each has its own
  layout: a town; a ring of tanks with tanker pads and a fuel plant; an open pit with ore works and a
  mass driver. The original only added parts to the Settlement's picture, probably to save disk space.
* These stations are much larger than a module. Windows of 4 x 6 px in rows .25 cells apart, close
  hull lines and a tug of 52 px show that; big portholes and machines make them look small.
  `decked()` adds decks of windows to a hull, `girder()` draws light trusses along any curve, `arm()` a small crane and `tug()`
  a craft for scale.
* The Moon is seen from straight above. `crane()` (a tower crane) and `digger()` are not drawn in the height
  field, where a high thing is a wall and its shadow the shadow of a wall. They are beams and slabs in space, and
  `raised()` draws them over the lit picture as seen from `EYE` cells over its middle: the higher a point, the further
  out it lies and the larger it looks. So a crane near the middle hardly leans; put its foot where the mast,
  the jib and the shadow go different ways. `arm()` is for stations in orbit.
* Fittings on a sphere go through `wrap()`, which lays them along its meridians, so that their sides
  curve with the hull. Avoid two round things side by side over a row of windows: the first drafts of
  the hospital and the Materials Plant looked like faces.

Feedback on the first version (Kevin, 2026-12-22), all applied:

* The hospital looked like a ship attached to an asteroid; the spheres belong in and under the
  surface, and the rectangle is a hangar. Then: a slightly smaller hangar, for scale.
* The Jupiter Explorer should be closer to Discovery: longer and thinner, but not too much.
* The Fabrication Plant's large window should curve with the sphere, and the scale should be much
  larger. Then: it is a giant hangar door, not a window.
* The Fuel Depot and Ore Mine may differ from the Settlement: same theme, other arrangements.
* No craters on the lunar roads: they are plowed through, and the rest of a crater stays on both
  sides (`terrain()` does this for any road and crater). The mine's spoil heaps stay clear of the
  roads.
* An empty landing pad shows an alignment target, not a helicopter's H; a pad in use shows only the
  amber pointers.
* The Dry Dock was too close a copy of the original and looked cartoony, all rectangles; the Space
  Colony and the Materials Plant less so. All three should look much larger, like the hospital and
  the Fabrication Plant.
* The Catcher, redrawn at the same larger scale as the rest. Then: its top looked like an
  Escher drawing, and a net with an opaque back cannot have an open front. Now both sides are the same
  open mesh, the back dimmer; it is drawn strictly from the back to the front. Then: a
  real girder would not wrap round the top like a ribbon. The ring is now a square girder placed in
  space and projected, with only the faces turned to us drawn. `girder()` keeps one width along its
  line, so do not use it for a ring seen on the slant. Then: at a quarter built, long girders with no
  support looked unstable, so that picture has only the hoop next to the works and its braces.

The stages come from the same code as the complete picture. In a station's function, `step(first,
done)` says that what is drawn from there on arrives at stage `first` (1 to 4) and is plated by stage
`done`: until then its round hulls and big boxes are bare frames with some of their plates.
`step(1, until=4)` is for cranes, stores and tugs that leave when the station is complete, and
`by_stage(a, b, c, d)` picks a value. The order follows how each could be built: the hospital's pits
are dug first, the mine's pit grows and its mass driver is laid from the loader up, the colony's rim
grows from the ends of its spokes, the Fabrication Plant's frames grow down from its neck, the
Catcher starts with the braced hoop next to its works and its net is made from the neck out, and
the Jupiter Explorer lies in a cradle.

To change one: edit its function in `art/stations/render.py`, run
`python3 art/stations/render.py` and look at `stations.png` and `stages.png`, then run `python3 art/pack_stations.py`
and rebuild, `eos-modern` included. `frontend/art/StationArt.cpp` draws them.

## Review of the pictures in the game (2026-12-23)

A review of the art the game ships: `module_art.png` (39 modules, every state and rotation) and
`station_art_25.png` to `_100.png` (ten stations, four stages). By Claude; the two findings marked
(Kevin) are his. Each finding is marked **fixed (P16)** or **open**; the text of a finding describes
the pictures as they were reviewed. The fixes were done twice, by two models, and Kevin chose one set
(see "Round 4 (P16)" and "Feedback so far"). The scale fix goes against the feedback of 2026-12-22
("much larger"); Kevin took its target as approximate, for a first pass.

**Fixed (P16)**, modules with a face or a fan that the review did not name (see "Round 4 (P16)"):

| Module | What it read as |
| --- | --- |
| Settlement Life (29) | two domes side by side |
| Life B (04) | a porthole over a row of panes |
| Deep Space Relay (16) | struts like a three-bladed fan |
| Long Connector (08) | two round ports side by side |
| Solar Collector (09) | two lit panes |
| Energy Platform (10) | two lit strips |
| Pharmaceutic Lab (21) | two drums with lit centres |

What is good and should stay:

* The modules read as one set. Hull, docking port, sun and lights are the same on all 324 sprites,
  and every rotation is lit from the upper left.
* The mid-80s NASA feel is there: the Shuttle, the habitat made from an external tank, truss arrays,
  the dish that beams power to Earth.
* The three Moon pictures and the Jupiter Explorer are at a believable scale.

### Scale of the cargo-built stations

**Fixed (P16).**

The module grid is about 10 m per cell: the Shuttle orbiter (37 m) is 3.8 cells long, and Life LH2
matches the real 8.4 m external tank. A full 12 x 12 station is about 115 m.

The station pictures are drawn smaller than that. Taking the scale tug as the 11 m craft of the
SpaceTug module (it is 20 to 40 px long) and the decks of windows as 3 to 4 m apart (the rows are
about 10 px apart), a pixel is 0.3 to 0.5 m and a cell is 20 to 30 m. The sizes below come from that
and are good to about 50% either way.

| Picture | Reads as | Cargo | Verdict |
| --- | --- | --- | --- |
| Settlement, Fuel Depot, Ore Mine | picture 115 m across, domes 15 m | 12, 20, 36 | right |
| Jupiter Explorer | ship of 75 to 140 m | 15 | right |
| Catcher | net 250 m, works 70 m | 8 | net fine (it is light); works have too many windows |
| Space Hospital | rock 200 m, largest sphere 80 m | 12 | too big |
| Dry Dock | ship of 250 to 300 m in a frame of 350 m | 20 | frame fine (trusses are light); ship too big |
| Materials Plant | tower 300 m | 32 | too big |
| Fabrication Plant | sphere 200 to 250 m, about 50 decks | 40 | far too big |
| Space Colony | 300 m by its tugs and windows, several km by its rivers and towns | 100, and 40 ore | does not agree with itself |

So five of them read as the size of a town, not as a decade after the first modules. Three facts of
the game speak against that size:

* The Space Hospital can be complete 3.5 years after the first Command module (the Mars mission asks
  for it by Fall 1999; the game starts in Spring 1996).
* Life LH2 houses sixteen crew in a tank 29 m long.
* A cargo module is 2 cells, so forty of them hold about 60,000 cubic metres at most. The
  Fabrication Plant as drawn encloses several million.

Recommended fix. The shapes can stay: the scale comes from the small things drawn on them. Aim for
about 12 to 15 m per cell, so that a picture is 150 to 180 m across and the Fabrication Plant's
sphere is about 100 to 130 m. The numbers are a guide: the pictures should be plausible, and may
stretch a little where that looks better (Kevin, 2026-12-23).

* In `decked()`, double the size of a window (`hw`, `hh`) and the distance between the rows, and
  give each hull about half as many rows.
* Draw `tug()` about twice as big wherever it is used.
* Take `decked()` off the things nobody lives in: the Catcher's silos and the Materials Plant's
  three tanks.
* Dry Dock: put a Jupiter Explorer in the cradle, or a module station with a Propulsion Unit (a
  Cargoliner), in place of the liner. The game says the Dry Dock builds these two, and the liner is
  two to three times the Explorer's size.
* Space Colony: see the next list; the land is what makes it read as kilometres.
* "Small windows, close hull lines and a tiny ship" in the section above was the way to the present
  size. If this fix is accepted, change that sentence too.

### Stations: wrong or impossible things

* *Fixed (P16).* **Catcher: the net is turned to us and the rest is not (Kevin).** The net is drawn with
  `slant = .17`, about 10 degrees, so its hoops are ellipses. The neck collar, the works drum, the
  ore carrier, the mast and the silos are drawn square-on. Fix: keep the slant (side-on, the net
  loses its open mouth) and give the same slant to everything on the net's axis. A ring of radius r
  round that axis becomes an ellipse `slant * r` wide: the amber collar, the drum's seams and bands
  (12 px for the drum, `wr` = 1.12), and the drum's end toward the net shows as a thin ellipse. The
  hangar window moves with the hull. Upright cylinders (mast, silos) keep their shape; only shift
  them by `slant` times how far they stand in front of or behind the axis.
* *Fixed (P16).* **Catcher: the right power wing is the same at 50%, 75% and 100% (Kevin).** `step(2 if x0 > 8
  else 3)` brings the whole right wing at stage 2 and the whole left wing at stage 3. Kevin's two
  ways to fix it: fill the panels in bit by bit, or show the bare truss at one stage and all panels
  at the next, both before 100%. Recommended: the second, for both wings. The two cross girders of
  each wing arrive at 50% with no panels, and all panels are on at 75%. For the first way, give
  `array()` its number of rows from `by_stage()`, as `depot()` does for its solar field.
* *Fixed (P16).* **Space Colony: the land faces us like a map.** The wheel is seen along its axis. With spin for
  gravity the ground is the inside of the outer rim, which is edge-on from here, and rivers could
  not lie on the face we see. The rivers, field patterns and towns also say "kilometres" next to
  tugs and windows that say 300 m. Fix: keep the view, and make the strip a glazed wall with crops
  behind it, like the Agriculture Lab's pods: rows under panes, no rivers and no towns. (The other
  way is to tilt the wheel and show the floor on the far side of the rim; that is a new picture.)
* *Fixed (P16).* **Hangars have floors.** `hangar()` shows a floor in perspective with craft standing on it and
  lane lines, in the Hospital, the Fabrication Plant, the Colony's hub (which is on the spin axis),
  the Catcher's works and the Materials Plant. Nothing stands on a floor in free fall. Fix: hold the
  craft at a docking port or in arms, and drop the lane lines. On the Fabrication Plant, replace
  the roller door and its hazard stripe by two sliding doors. Low priority: 2001 did the same.
* *Fixed (P16).* **Fuel Depot: fans on the Moon.** The two discs with spokes on the fuel plant in `depot()` read as
  cooling fans, which do nothing without air. Fix: a radiator in their place, such as the louvres
  on the Explorer's engine block.
* *Fixed (P16).* **Work lamps in the bare frames read as lit windows.** `bare()` puts a small lamp in some of the
  missing plates, in the window colour, so a hull with no skin seems lived in (Fabrication Plant
  and Catcher works at 25%). Fix: fewer of them, on the joints of the frame, and amber.
* *Fixed (P16).* **Fabrication Plant at 25%: three hoops float under the dome,** joined to nothing. This is the
  same fault as the Catcher's unsupported girders. Fix: tie them to the core with spokes, or leave
  them out until 50%.
* *Fixed (P16).* **Plating goes on at random.** `bare()` decides each plate with 55% chance and 45% position, so a
  half-built hull is a checkerboard. Fix: weight `along` much more (about 80%), so that the plates
  go on in courses with a ragged edge.
* *Fixed (P16).* **Equipment patches are noise at this size.** The `kit()` patches on the Materials Plant's tower
  and the Fabrication Plant's neck look like a QR code. Fix: a few fittings with a purpose there (a
  hatch, a radiator, an antenna), or a larger kit cell on a large hull.
* *Fixed (P16).* **Materials Plant tanks: odd shadows.** Under each of the two walkways the tanks carry a dark band
  with a bright arch cut out of it, and the right third of each tank is a hard-edged dark strip, so
  they do not read as round. Find what casts these in `materials()` and soften or remove it.
* *Fixed (P16).* **Jupiter Explorer: the engine nozzles nearly vanish** against the background. Fix: the silver of
  the Propulsion Unit's nozzles. The ship also fills only a quarter of its square; that follows the
  original, so leave it unless it looks lost in the game.

### Modules

* *Fixed (P16)*, also on the modules in the table above. **Faces.** Logistics and Life A have the glowing porthole (`cupola()`) over a curved row of panes:
  one eye and a grin. Every sphere made by `node()` has two slanted lit panes that read as eyes,
  more so in magenta. The Materials Plant cargo module has two round orange pots side by side:
  goggles. The rule for the stations ("avoid two round things side by side") holds here too. Fix:
  on `node()`, one straight strip of three panes, or put the panes to one side; on Logistics and
  Life A, a straight row placed beside the porthole, not under it; in the cargo module, one pot
  and a ladle, or the pots one above the other.
* *Fixed (P16)* in `dish()`, and in the Deep Space Relay, which draws its own struts. **Dishes read as three-bladed fans.** In `dish()` the three feed struts and their shadows are as
  bold as blades; the one on Command looks like a desk fan. Fix: struts about half as thick, a much
  lighter shadow, a small feed horn where they meet, and one or two rings on the bowl.
* *Fixed (P16).* **State lights on things that cannot glow.** The Space Telescope's opening holds a lit magenta or
  green ball and reads as a weapon; the Weather Center's lens reads as HAL's eye. Fix: keep the
  opening and the lens dark with a small glint, and show the state in windows on the body, as the
  other modules do.
* *Fixed (P16).* **Two pictures do not match the game's own text.** The Forestry Lab is "equipment for manned
  study of Earth's forests" but shows trees growing in a box: draw a sensor that looks down at
  Earth, with the green band. The Computer Lab is "semiconductor research" but shows computer
  racks: draw furnaces or sealed process cells.
* *Fixed (P16).* **Some modules are icons, not hardware.** The Computer Lab is a stack of hi-fi units with LED
  bars, the Chemical Lab three gas bottles in three colours, the Fabrication Plant cargo module a
  cog, the Mine cargo module a cartoon cone drill. They sit oddly next to Command, the Life modules
  and the ShuttlePort. Fix when the scale work is done: white tanks with coloured bands for the
  Chemical Lab, a press or a lathe bed for the cog, a folded digging rig for the drill.

### Other

* *Fixed (P16)* as far as the scale fix goes; the Explorer stays. **Film likeness.** The Jupiter Explorer is Discovery in all but name (asked for on 2026-12-22):
  the round head with three pod doors, the spine, one large dish between two small ones, the engine
  block. Kevin, 2026-12-23: leave it, it is an homage. The Fabrication Plant, with its band, its
  dish and a town of windows, is close to the Death Star; the scale fix removes most of that.
* *Open.* **Colours that can be confused.** The purple Fabrication band is next to magenta Research lights
  on the Space Alloys Lab and the Fabrication Lab. The Fuel Depot's hub has a green light, and green
  means Commerce: make it white. Look at the first one while playing, with the list below. Kevin,
  2026-12-23: colours can be revised in a separate step, after a first pass over the scale.
* *Fixed (P16).* **Small windows (1280x720, cells of 34 px).** The Fabrication Plant and Jupiter Explorer cargo
  modules turn to mud; the other nine can still be told apart. Fix: one large shape and one colour
  in each.
* *Open.* **Memory.** `loadArt()` decodes the modules and the four sheets of the cargo-built stations at
  the start, about 40 MB for each sheet with mipmaps, while only one station picture is ever on the
  screen. The looks of the pages add their own pictures; of those, the backdrops are loaded when they
  are first shown. The program uses about 400 MB in all with software OpenGL (2026-12-26). Fix: load a
  stage's image when it is first shown, or pack one image for each station.
* *Open.* **Old screenshots.** `art/round3/in-game-*.png` still show cyan Research lights. Take them again
  after the next change to the art.

## To watch while playing

* Yellow still marks both the docking collars and the Energy band.
* In Commerce use the Biology Lab has green lights between its green plant bays.
* The Energy group also has the Chemical Lab, Space Telescope, Weather Center and Computer Lab,
  so its band covers very different modules.

The parts listed here as not started (the skin, the title, the backgrounds, the pictures of the
Encyclopedia, the icons of the activities) are done: see "Status: the looks of the pages".

## Tools

Python 3 with numpy and Pillow, run from this directory. The pictures of the looks have a script of
their own, `art/draw-looks.sh` (see "How it is made" at the top).

* `python3 art/round3/render.py` redraws round 3 in about 20 seconds. Each module is a small
  function; colours are in `style()` and `LAMP`, the mock-up layout in `STATION`. It uses
  `art/round1/render.py` as a library, so keep that file.
* `python3 art/pack.py` writes the image and table the game uses, in about 25 seconds.
* `python3 art/stations/render.py [OUTDIR] [NAME ...]` draws the cargo-built stations at all four
  stages in about a minute: `stations.png`, `stages.png`, and `pictures/` (768 x 768, transparent, not
  in git). With names it draws only those; give another OUTDIR then, as the sheets show only them too.
  `python3 art/pack_stations.py` packs `pictures/` into the four images (one for each stage, 24 MB
  together) and the table the game uses, in about 5 seconds.
* `python3 art/stations/extract_original.py d3_mission.dsk OUT.png` draws the original station
  pictures from disk 3.
* `python3 art/check_ports.py RAM art/round3/sprites` checks that docking faces appear only
  where the game has connections. Last run: 324 sprites, 0 bad.
* `python3 art/check_cells.py BASE_SPRITES SPRITES` checks that no sprite draws on other cells
  than before: a `BAD` line and exit code 1 for each that does.
* `python3 art/compare.py --out DIR --label NAME=ARTDIR --label NAME=ARTDIR` (two or three labels)
  lays sets of pictures side by side, with `diff.tsv` and `index.html`.
* `python3 art/round1/extract_original.py RAM OUT.png` redraws the original pictures.

`RAM` is a 64 KB memory image of the running game. The one used is
`/home/ubuntu/eos/p6-work/work/I00249dee.ram`, outside the repository;
`decoded/eos/kb/analysis/make-images.sh` can rebuild it.
