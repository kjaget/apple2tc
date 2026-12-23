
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

# Status: module graphics (updated 2026-12-22)

All 39 modules that can be placed have pictures in the game, in the round 3 style, which is settled.
The ten stations built from delivered cargo have pictures in the same style (see "Cargo-built
stations"), after one round of feedback.
**To resume:** play with them and note what doesn't work (see "To watch while playing"), or start on
one of the parts listed as not started.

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
cross, Dry Dock girders and a folded crane, Settlement Life two domes, Settlement Power a reactor
and folded panels, Mine/Ore a drill and ore bins, Mass Driver copper coils on a rail, Catcher a net
in a hoop, Materials Plant two smelting pots, Fabrication Plant a gear and a robot arm, Space Colony
habitat drums, Jupiter Explorer a dish and an engine.

## In the game

* `frontend/art/module_art.png` holds every state and rotation at 64 px per cell. The build embeds
  it in `eos-modern`; `frontend/art/ModuleArt.cpp` finds and draws the sprites, and also holds the
  group colours for the list headings (keep them equal to the bands in `style()`).
* The preview under the pointer is tinted green where the module can be placed and red where it
  can't, with the reason in a tooltip (`Game::checkPlaceModule`, the same rule as the placement).
* The station grid, the preview under the pointer and the inspector use the pictures. If the image
  fails to load, all modules show plain cells.
* Cells are 18-64 px: 64 px at 1920x1080, about 34 px at 1280x720, where the pictures are scaled
  down.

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
  domes break the surface and a hangar opens on it. The Dry Dock is a cradle of two
  girders and five bowed ribs round a great ship, half plated and half bare frames. The Catcher is a
  vast net, seen a little from the front, with ore flying in and gathering at the neck; the works
  there load a carrier, and a mast holds the power wings and the silos. The Materials
  Plant has a tower, a works drum, three green-banded tanks and a melting hall that eats an asteroid. The Fabrication Plant is a vast sphere
  with a great roller door, partly raised. The Space Colony is a wheel with four spokes and a
  land of fields, woods, rivers and towns under its glass. The Jupiter
  Explorer is a long thin ship after Discovery in 2001, with a round head and a segmented spine.
* The Settlement, Fuel Depot and Ore Mine share the Moon and one set of parts, but each has its own
  layout: a town; a ring of tanks with tanker pads and a fuel plant; an open pit with ore works and a
  mass driver. The original only added parts to the Settlement's picture, probably to save disk space.
* These stations are much larger than a module. Small windows, close hull lines and a tiny ship or
  truck show that; big portholes and machines make them look small. `decked()` adds decks of small
  windows to a hull, `girder()` draws light trusses along any curve, `arm()` a small crane and `tug()`
  a craft for scale.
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

## To watch while playing

* Yellow still marks both the docking collars and the Energy band.
* In Commerce use the Biology Lab has green lights between its green plant bays.
* The Energy group also has the Chemical Lab, Space Telescope, Weather Center and Computer Lab,
  so its band covers very different modules.

Not started: UI skin, splash screen, backgrounds (the Earth and stars in the mock-ups are only
placeholders), encyclopedia pictures, tech and commerce icons.

## Tools

Python 3 with numpy and Pillow, run from this directory:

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
* `python3 art/round1/extract_original.py RAM OUT.png` redraws the original pictures.

`RAM` is a 64 KB memory image of the running game. The one used is
`/home/ubuntu/eos/p6-work/work/I00249dee.ram`, outside the repository;
`decoded/eos/kb/analysis/make-images.sh` can rebuild it.
