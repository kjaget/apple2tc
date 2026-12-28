# EOS modern C++ port

A clean-sheet C++17 reimplementation of Earth Orbit Stations. It builds on its
own: no file under this directory uses a path outside it, and it includes no
apple2tc header or library. Knowledge-base references in evidence comments
(`decoded/eos/kb/...`) are plain text.

## Build

The port needs CMake 3.20 or newer, Ninja, a C++17 compiler and, on Linux, the
packages `libx11-dev libxi-dev libxcursor-dev libxtst-dev libasound2-dev
mesa-common-dev libglvnd-dev`.

SDL3 is taken from the system when version 3.4 or newer is installed. Otherwise
CMake fetches SDL 3.4.22 (`release-3.4.22`, SHA256-pinned) and builds it static.
Dear ImGui is vendored under `external/imgui/`. `EOS_BUILD_APP` (default ON)
turns the SDL3 application on or off.

From this directory (or pass `-S` with its path):

```sh
cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Debug
ninja -j6 -C build $(ninja -C build -t targets all | grep -E '^owi[-_][A-Za-z0-9_-]+: phony' | cut -d: -f1) owi
```

Build explicit targets, as above. A bare `ninja` builds everything at once,
which is slow and can exhaust memory on a small machine. The application is
`build/owi`. Its first build compiles SDL3 (about 470 steps).

The application asks for vsync and also caps its own frame rate at the
display's refresh rate, because vsync is unavailable under WSL2/WSLg (Mesa's
d3d12 driver). Set `EOS_FRAME_STATS=1` to print the video driver, the OpenGL
renderer, and once a second the frame rate, draw size and OpenGL error count.

## Build on Windows

The port also builds with Visual Studio 2022 (the C++ workload) and the Windows
CMake. From WSL:

```sh
windows/build.sh               # owi and all checks
windows/build.sh owi    # or only the targets named
sh checks/run-checks.sh --windows "$(wslpath -u 'C:\Users\<you>\eos-win')"
```

The script copies the port and the SDL3 sources to `%USERPROFILE%\eos-win\`
(`EOS_WIN_DIR` names another folder), since Visual Studio builds poorly on the
WSL file system, and builds Release x64 in its `build\` folder. It takes the
SDL3 sources from `EOS_SDL3_SRC`, else from a Linux build of the port
(`build*/_deps/sdl3-src`), else CMake fetches them. It does not start with less
than 20 GB of free RAM. The application is `build\Release\owi.exe`, a
window program without a console; it needs no other file of the folder (the
pictures and fonts are inside it).

`windows/build.sh` builds `owi-relay` too, by default (`--help` lists the options).
`run-checks.sh --windows <dir> [name ...]` runs the built checks from WSL.

### OpenGL under WSL2/WSLg

Under WSL the only hardware OpenGL is Mesa's d3d12 driver, which forwards to
the Windows GPU driver. On the development machine (Mesa 23.2.1, AMD Radeon)
owi on that driver ends in a GPU timeout ("D3D12: Removing Device.",
the AMD bug report tool reports a driver timeout, Windows logs a
`LiveKernelEvent 141`) within seconds of reaching the gameplay screens, at a
capped 60 frames/s and a few thousand vertices; the Title screen alone lasted
143 seconds once. Every other OpenGL client of the driver (VS Code's GPU
process, for one) loses its device at the same moment. The OpenGL stream is
valid: no OpenGL errors, and the draw data has no degenerate clip rectangle,
non-finite vertex or out-of-range index. Uploading all windows in one buffer
pair instead of one per window did not help, and a bare SDL3 + ImGui window
on the same driver ran 240 seconds without a timeout. A timeout from valid
OpenGL is a driver fault (Mesa 23.2 d3d12 or the Windows AMD driver), which
the application can only avoid.

So under WSL the application uses Mesa's software rasterizer (llvmpipe): it
sets `GALLIUM_DRIVER=llvmpipe` before OpenGL is loaded and prints a line
saying so. llvmpipe keeps 60 frames/s on every page at 1920 x 1080 (1 to 13 ms
a frame on the development machine), but the pages of the two looks are
pictures over pictures, so it uses 5 to 9 CPU cores for that. On a system with
a working GPU driver, such as the Windows build, the GPU does this. `EOS_GL`
overrides the choice on any system:

* `EOS_GL=gpu`: the default (hardware) driver, also under WSL;
* `EOS_GL=software`: llvmpipe everywhere.

A `GALLIUM_DRIVER` or `LIBGL_ALWAYS_SOFTWARE` already set is left alone. A
newer Mesa (for example from the kisak-mesa PPA) or AMD driver may fix the
d3d12 path; try it with `EOS_GL=gpu EOS_FRAME_STATS=1`.

If the GPU device is lost anyway, the d3d12 driver crashes inside
`SDL_GL_SwapWindow` (SIGSEGV in `swrast_dri.so`). The application traps a
fault there (and a device reset the context reports, on drivers that report
one), prints why it stopped, writes a game in progress to `recovery.eos` in
SDL's preference folder (`~/.local/share/OWI/owi/` on Linux) and exits
with status 3 instead of dumping core. `frontend/host/GlDevice.*` holds this.

## Release builds

From a build folder of the port, in WSL:

```sh
ninja -C build owi-release           # Linux tar.gz, built in Docker
ninja -C build owi-release-windows   # Windows zip, built with Visual Studio
```

Both archives go to `build-dist/`, named after `app/Version.hpp`, and hold the
program, the manual, `packaging/README-testers.txt` and the licenses. They build the
working tree as it is, uncommitted changes included, so commit first. Both set the
manual anew before anything else (`owi-manual`, see `manual/README.md`), so the PDF in
an archive always fits its sources and the game's data.

The Linux build runs in the Ubuntu 22.04 container of `packaging/Dockerfile`, so
upgrading the build machine does not raise what a tester needs (glibc 2.35).
The Windows build uses `%USERPROFILE%\eos-win-release\`, apart from the folder
of everyday builds, and links the C++ runtime statically.
`packaging/release.cmake` holds both targets.

## Directories

* `CMakeLists.txt`: the `eos_port` project; the `owi-port-core`, `owi-frontend`,
  `owi-imgui`, `owi-imgui-backends`, `owi`, `owi-shot`, `owi-relay-core` and `owi-relay`
  targets; `checks/` and `balance/` are added as subdirectories.
* `external/imgui/`: Dear ImGui sources and SDL3/OpenGL3 backends, unmodified.
* `model/`: value types (`Megacredits`, `Rng`, `PlayerType`, record types).
* `state/`: the game state (`State`) and its save format (`serialization.cpp`).
* `game/`: the rules. `game/queries/` holds the read-only queries the frontend
  calls; `game/commands/` holds the `Game` command handlers, one file per group;
  `Controller` applies `Command`s. Rule modules: `activities`, `construction`,
  `events`, `finance`, `opponents`, `scoring`, `settlement`.
* `game/opponents/expert/`: the strategist of the Expert computer player, which plans its turns
  (also used by `balance/`).
* `app/`: `GameSession` owns the `game::Controller`, applies intents, and
  provides `save()` (bytes) and `load(blob)`. It does no file I/O.
* `net/`: the network game. `HostSession` and `ClientSession` (with `Session`) run one game
  over the wire; `Messages`, `Move`, `SeatView` (what a guest is sent), `NetSave` (the
  autosave's bytes) and `Fingerprint`. It includes only `model/`, `state/`, `game/`, `app/`,
  `net/` and the standard library, and does no I/O: time and random bytes are passed in.
* `net/wire/`: frames, limits, links and the in-memory link the checks use. It includes nothing
  of the game.
* `net/socket/`: the only code with socket headers: the TCP link and the LAN list (UDP).
* `relay/`: `owi-relay`, the program that passes the messages of a network game between
  its host and its guests (see "Through a relay" and `relay/README.md`, the guide for the
  person who runs one). It includes `net/wire/`, `net/socket/` and the standard library, never
  the game, ImGui or SDL.
* `frontend/`: `UiState`, `Intents`, `Format`, `MoneyEntry` and `Templates`, the list of station
  templates (no ImGui). `NetView.hpp` is the plain data the network screens show.
  `frontend/host/NetPlay.*` is the program's network layer: it holds the settings and the autosave
  files and drives `net/`.
  * `frontend/skin/`: what every page is drawn with. `Skin.*` has the looks: colours, sizes,
    texts, buttons and other pieces; `Scene.*` the view of a planet and the panels round it;
    `Shell.*` the bar, the foot and the dialogs; `Flow.*` and `Stage.*` the moving parts;
    `Fonts.cpp` the fonts. `skin/data/` holds their pictures, `.inc` tables and fonts. No page
    uses ImGui's own windows, buttons and tables.
  * `frontend/screens/`: the pages and dialogs. `Parts.hpp` has what several of them share.
  * `frontend/art/`: the pictures of the modules and of the cargo-built stations
    (`module_art.png`, `station_art_25.png` to `station_art_100.png`) and `ModuleArt.*` and
    `StationArt.*`, which find and draw them.
  * `frontend/imgui/`: the headless harness, the money field, the recorder that tells the checks
    what was drawn where, and `eos_imconfig.h`.
  * `frontend/host/`: the program itself. `Main.cpp`, `Frame.hpp` (which page is drawn),
    `ArtTexture.*`, `FileDialogs.*`, `GlDevice.*`, `NetPlay.*`, `SavedGames.*` (what the list of
    saved games says), `Settings.*` (`settings.cfg`), `TemplateFile.*` (`templates.cfg`),
    `KeptFile.hpp`, which reads and writes both of them, and `Shot.cpp` (`owi-shot`). Only this
    folder uses SDL.
* `art/`: the scripts that draw all pictures, and pictures to look at. The build does not need it.
  `GRAPHICS.md` says what is where.
* `data/generated/`: deterministic embedded game data (`texts.hpp`,
  `records.hpp`, `assets.hpp`, `startup_assets.hpp`) and `manifest.tsv`,
  checked in. `data/StartupAssets.hpp` wraps `generated/startup_assets.hpp`.
* `checks/`: the check programs, `run-checks.sh`, the vectors and the flows.
* `manual/`: the game manual, `manual.pdf`, and what it is made from (`manual/README.md`).
* `balance/`: not part of the game. A simulator that plays thousands of games on
  `owi-port-core`, and `balance.py`, which shows what a change of the game's values does to
  the balance (`balance/README.md`, results in `balance/FINDINGS.md`).

Dear ImGui is under the MIT licence. The fonts, Chakra Petch and DSEG14 Classic, are under the SIL
Open Font License 1.1; the texts are beside them in `frontend/skin/data/fonts/`. The Earth is drawn
from Natural Earth's coasts, NASA's Blue Marble and the heights of Terrain Tiles;
`art/geodata/fetch.py` names the sources. That data is neither in git nor in the program.

## Looks, view and keys

The pages have two looks, Mission Control (blue) and Flight Deck (grey). "Options" and three keys
change how everything looks, on every screen. The choice is kept in `settings.cfg` in the
preference folder (`~/.local/share/OWI/owi/` on Linux, under `%APPDATA%` on Windows).

| Key | |
| --- | --- |
| F1 to F7 | the pages: Stations, Balance, Commerce, Research, Probes, Standings, Shuttles (with the Shuttles rule only) |
| F8 | the view. Open: the page stands on panels round the view of a planet. Whole screen: the planet fills the screen and the panels lie over it. The title has one view only. |
| F10 | the look: Mission Control or Flight Deck |
| F11 | the size of the text: Normal or Large. A window narrower than 1536 or lower than 864 always has the large text. |
| Esc | closes a dialog |
| Enter | "Yes" to "End this quarter?" |
| R, right click | on the grid of a station: turns the module that is being placed. On a placed module the right click opens the menu of its use. |
| arrow keys | on the grid: shift the station; in the News and the Encyclopedia: the next item |
| double click | on a module of the Balance page: opens Commerce with that module marked, to change its price. Enter does the same without the mouse. |
| Tab, arrow keys, Space, Enter | go to any button and press it, without the mouse |

The grid of a station fades out when the mouse has not moved over the page for 5 seconds (15 while
a module is being placed) and comes back with the next movement. A click on the bare picture only
brings it back.

"Main Menu", the last key in the foot of every page, leads from a game back to the title. Like
closing the window it asks first, and it offers to save the game.

`owi-shot` writes pictures of the pages, each in both looks, without a window:

```sh
ninja -C build owi-shot
build/owi-shot FOLDER [--size 1920x1080] [--whole] [--large] [PAGE...]
```

`PAGE` is a page or the beginning of its name, such as `balance` or `news-3`; a name that does not
exist lists all 168. Without a display, set `SDL_VIDEO_DRIVER=offscreen`.

The name, "Orbital Works, Inc.", and its tag line are there until better ones come up.
`art/skin/name.py` has them in one place and writes the letters and the texts the program uses.
`NAMES.md` collects what still has to be decided: EOS in the briefing and the news, the names of the
computer players, companies, people and shuttles.

## Station templates

The Stations page has two tabs at the right, "Modules" and "Templates". "Save This Station" keeps
the modules of a station with their places, turns and uses under a name. A press on a template
chooses it, and a press on the grid of the station that is selected places it there: its middle goes
where the mouse is, or as near to it as the grid allows. "Place Template" puts it where it was
saved, or over those of its modules that the station already has. Modules that stand there already
are not paid again. It is all or nothing, and it is refused when the cash is not enough for all of
it. Only with the Shuttles rule it can come in parts: the modules that are ready are placed, and the
rest when they have arrived.

The templates belong to the person at the computer, not to a game. They are kept in `templates.cfg`
beside `settings.cfg`, at most 50 of them with at most 100 modules each. There are none to begin
with. No saved game holds them and none is sent in a network game: a template is placed by the same
commands as single modules (`game/queries/Blueprint.*` works them out).

## Layer rules

1. `model/`, `state/` and `game/` (with `game/queries/`) include no
   `frontend/`, `app/` or third-party (ImGui, SDL) header and do no file I/O.
2. `app/` includes no `frontend/` or ImGui header.
3. Only `frontend/` includes ImGui headers, and only `frontend/host/` includes
   SDL headers.
4. `frontend/` holds no game rule: every number it shows comes from a
   `game::queries` function, and every change goes through a `game::Command`.
5. `net/` (without `net/socket/`) includes only `model/`, `state/`, `game/`, `app/`, `net/`
   and the standard library, and does no I/O: no sockets, files, threads, clocks or random
   devices. Time and random bytes are passed in.
6. `net/wire/` includes nothing of the game. Only `net/socket/` includes system socket headers,
   and `frontend/` outside `frontend/host/` includes nothing of `net/`.
7. `relay/` includes only `net/wire/`, `net/socket/` and the standard library, never the
   game, ImGui or SDL. Its one program file, `relay/Main.cpp`, also includes the POSIX
   headers for signals and file modes.

The checks can be verified with these greps, run from this directory. Each
should print nothing (or, for the last one, only `checks/`):

```sh
grep -rnE '#include *[<"][^>"]*(frontend/|imgui|SDL)' model state game
grep -rnE '#include *[<"][^>"]*(frontend/|imgui)' app
grep -rnE '#include *[<"][^>"]*SDL' --exclude-dir=external . | grep -v 'frontend/host/'
grep -rlE '#include *[<"][^>"]*imgui' --exclude-dir=external --exclude-dir=frontend .
```

Rule 4 is a design rule that the greps cannot check. `checks/` is outside
rules 1-3: the `checks/ui_*.cpp` programs include `frontend/imgui/Headless.hpp`
and the frontend headers, because they drive the screens headless
(`checks/UiFixture.hpp`). The fourth grep lists them.

The network rules (5 and 6) and the relay rule (7) have greps too, from this directory; each
should print nothing:

```sh
grep -rnE '#include *[<"][^>"]*(socket|sys/|winsock|ws2|netinet|arpa/|unistd|netdb|pthread)' net --exclude-dir=socket
grep -rnE '#include *<(thread|mutex|condition_variable|chrono|random|fstream|filesystem|iostream|cstdio|stdio|ctime|time|atomic|future)>' net --exclude-dir=socket
grep -rnE '#include *"\.\./' net --exclude-dir=socket | grep -vE '"\.\./(model|state|game|app)/'
grep -rnE '#include *[<"][^>"]*(frontend/|imgui|SDL)' net
grep -rnE '#include *"\.\./' net/wire
grep -rnE '#include *[<"][^>"]*net/' frontend --exclude-dir=host
grep -rnE '#include *"' relay | grep -vE '#include *"(\.\./net/(wire|socket)/|RelayCore\.hpp")'
grep -rnE '#include *[<"][^>"]*(SDL|imgui|frontend/|model/|state/|game/|app/)' relay
```

## Saves

The `.eos` file is the save format: a blob starting with the magic `EOSP` and
the format version, major 5, minor 0 (`state/serialization.cpp`). There is one
format: a blob of any other version is rejected without changing the state, so
older saves do not load. The file dialog adds the `.eos` suffix when the name
has none (`withEosSuffix` in `frontend/host/FileDialogs.cpp`); the save location
is whatever the file dialog chooses.

On Linux SDL shows the file dialog through a desktop portal or `zenity`. With
neither (a plain WSL install), the game opens its own prompt instead
(`frontend/screens/FilePrompt.cpp`), which saves to and loads from SDL's
preference folder, `~/.local/share/OWI/owi/`. `sudo apt install zenity`
gives the system dialog; the game finds it without a restart.

## New Game options

The New Game form has these options:

* **Own growth for each technology** (on by default). When the growth of a
  technology is drawn again, the original draws it with the spread of the
  technology it loaded before that one, which during a game is always Energy. On,
  the port uses the technology's own. With it comes a price floor: at the end of
  settlement step 5 a technology below 100.0 whose growth factor is below 10100
  gets 260 added, at most up to 10100, so a falling technology turns upward
  again. Off, both are as in the original.
* **Rebalanced rules and modules** (on by default, with a tooltip, independent
  of the growth switch). It changes the rules of the next section and the values
  of 19 module types, and Mars Rescue lasts 16 quarters instead of 14, or 32
  with Shuttles; its briefing then names that end (at 16 quarters "by Spring
  2000" where the original says "by Fall 1999"). Off, the game plays the
  original rules and values.
* **Difficulty** of the mission: Easy, Normal or Hard, with Normal selected and
  independent of the other choices. A person starts with 400.0, the mission's
  200.0 or 150.0 (Mars Rescue: 2000.0, 1000.0, 1000.0); a computer always with
  the mission's. Mars Rescue lasts 18, 16 or 14 quarters (with Shuttles 36, 32
  or 28); without Rebalanced 18, 14 or 14.
* **Shuttles**: the shuttle rule, below.
* **A level for each computer slot**: Novice, Average, Skilled, Advanced or
  Expert, with Average selected.
  * Novice is the original's computer.
  * Average sells all its modules, and at the end of a mission with a time limit it
    switches them to research. Skilled does the same and borrows as well.
  * Expert plans each turn and plays by the rules for a person.
  * Advanced plays as the Expert does, with 75 % of its money a quarter.
  * In the four missions with a goal (Dry Dock, Mars Rescue, Lunar Base and Space
    Colony) Average and Skilled work towards the goal as the Expert does, with 50 %
    of their money a quarter. Average takes no loans and repays a debt before it
    buys. A note under the briefing says who works towards the goal.
  * With Shuttles and Rebalanced, whoever plays as the Expert does with less money
    also leaves cargo space empty: Average fills at most 85 % of its space on the
    flights of a quarter, Skilled and Advanced 95 %.

  With a computer in a slot, Shuttles on and Rebalanced off, a note there says that
  computers ignore the shuttles and build at once, as in the original.

## What "Rebalanced" changes

Switched on, each of these holds. Switched off, the game plays the original.

* 19 module types have new prices, charges, life, gym, power or technology
  needs.
* Enhancements find as much as Breakthroughs on average: four chances of 5 points
  instead of one of 20.
* Technology levels get harder from D on: from D each level takes 1.10 times the
  research of the level one letter below it, and Z 99 is the highest level.
* Upkeep and prices can fall as well as rise. A fall stops at half of the value
  at New Game.
* Ads take effect at the end of the quarter. The ad strengths of a module type
  add up without wrapping at 256, so more advertising never lowers its use.
* All players move at the same time. Each player has the whole cargo space of a
  flight, less what outside users take, and the flights of a quarter are made
  when the quarter begins. Gifts arrive at the start of the next quarter, and
  each player numbers its probes from 1.
* Mars Rescue lasts 16 quarters, or 32 with Shuttles (see Difficulty above).

## The shuttle rule

With Shuttles on, a module is placed or delivered only from what a shuttle brought
this quarter. A module is paid when it is loaded, is ready in the quarter its
shuttle flies (one to three quarters later), places without costing cash, and is
gone the quarter after if left unplaced. So nothing can be
placed in quarter 1, and buying on the spot is refused ("None ready on shuttles").
With Shuttles off, buying places at once.

For computers the rule holds in a Rebalanced game only. In any other game they
build at once, as in the original, and the Expert ignores the shuttles too.

## Ore stations and the Encyclopedia

The Stations page of an ore station (an Ore Mine, a Catcher, a plant or a Space
Colony) says what the station does with ore: how much a quarter, or for a Space
Colony how many quarters are left until it has 40 units. It shows the ore chain
of the station's planet, the stations of each class there with the ore each
gives a quarter, and what holds the chain up. Where no Space Colony is being
built it says that the ore is lost. Of two Space Colonies at one planet,
the second gets all the ore only after the first is complete.

The Encyclopedia has a description and the requirements of every class, and a
sentence for every activity. These are the original's own texts from the disk.

## Checks

`checks/run-checks.sh <build-dir> [name ...]` runs the named checks, or all
nine when no name is given, and prints `PASS`/`FAIL` per name and a
`N passed, M failed` line. Each check's output goes to
`<build-dir>/eos-check-logs/<name>.log`. The `build-dir` is the build folder
and the script finds the port from its own location, so it works inside
apple2tc and standalone.

| Name | Runs |
| --- | --- |
| `data` | `owi-data-check`: embedded data against `manifest.tsv` |
| `model` | `owi-model-check` |
| `rules` | `owi-rules-check --vectors checks/vectors --filter ...` (core vectors) |
| `flow` | `owi-flow-check`: the `checks/flows` scripts |
| `playable-rules` | `owi-playable-rules-check` |
| `queries` | every `owi-q_*` program |
| `replay` | `owi-settle-replay --vectors checks/vectors` |
| `ui` | every `owi-ui_*` program, in each of the two looks |
| `net` | every `owi-n_*` program: the network games (`checks/n_*.cpp`), then `checks/relay_program.sh`: the program `owi-relay` as a whole (left out with `--windows`) |

There are 38 `owi-q_*`, 25 `owi-ui_*` and 12 `owi-n_*` programs (`ls checks/q_*.cpp | wc -l` and
so on). `q_expert_player` runs its games side by side through `checks/Parallel.hpp`.

The `ui` programs draw the pages without a window and press what they find there by its label.
Most do so in both views, in a large and in a small window. One takes its look from
`EOS_CHECK_LOOK` ("Mission Control" or "Flight Deck"), which `run-checks.sh` sets. `ui_layout`
draws the 168 pages of `checks/demo/Pages.cpp` and fails when a text is cut off, leaves the window
or lies on another one. `checks/demo/DemoGame.cpp` makes the games they show; `owi-shot` takes its
pictures of the same pages.

The generated-data check (`embed`) and the input gate live on the knowledge-base side: see the
next section.

## Generated data and the KB side

The port keeps only the generator's output. The generator, the embed check and
the input gate live in the knowledge base:

* `decoded/eos/kb/port-data/embed_data.py --image-dir DIR --output-dir DIR`
  writes `data/generated/`. The image directory defaults to
  `/home/ubuntu/eos/EOS_Crack`, which is outside the port; pass `--image-dir`
  to use another copy of the disk images.
* `decoded/eos/kb/port-data/check-embed.sh [image-dir [output-dir]]` reruns the
  generator and fails if any generated file changes.
* `python3 decoded/eos/kb/port-data/gate.py` runs the closed P8/P9 input gate.

A generator run twice changes no tracked file.

## Network games

Up to four people play one game over the network. One program hosts it and
the others join. The host's program runs the game; each guest's program shows
only what its own player may see.

**Hosting and joining.** On the title, "Network Game" opens the Network screen.
Type a name. To host, "Host a new game" opens the New Game form, whose button
"Open lobby" starts the lobby: the Human slots are seats for people, and a
network game always uses the rebalanced rules. The turn timer is set there too
(Off, 2, 5, 10, 15 or 30 minutes). "Host a saved game" opens a saved `.eos` file
as a lobby. The lobby shows the code in large letters and the addresses the
host can be reached at. A guest types the code, then either picks the game in
"Games on this network" or types the host's address under "Address" and presses
"Join". "Start" begins the game when no seat is open; a saved game can always
be started.

**Through a relay.** For players who cannot reach the host, a relay
(`owi-relay`) passes the messages on. To host, tick "Also through a relay" on
the Network screen and give the relay's name (`name` or `name:port`, port 24643
if none is given) and a key that the relay knows. The lobby is then open on the
local network and on the relay, with one code, and says whether the relay is
open. A guest picks "Relay" under "Join", gives the relay's name and the code,
and needs no key. Messages, code and key are not encrypted, and the relay can
read them. A guest who loses the connection tries again for 2 minutes, every
10 seconds through a relay and every 5 seconds otherwise. Whoever runs a relay finds how to
set it up, keep its keys and read its log in `relay/README.md`, with its limits.

**Ports and the firewall.** The host listens on TCP port 24642, and the list
"Games on this network" is found over UDP port 24642. The first time, Windows
asks whether to allow the program through its firewall: allow it on private
networks, for TCP and UDP 24642. The program does not limit connections to
private networks itself; the firewall decides.

**Not encrypted.** Messages and codes are not encrypted. Whoever is on the path
can read the game and the code.

**What a guest's program is not sent.** A guest's program is not sent the
random seed, the state of the random generator, the random numbers and factors
of technology growth, the Expert computers' data, the other players' cargo on
the flights, or the gifts that do not involve its own seat. A gift to the guest's
player that did not arrive is replaced, on its Balance Sheet, by a gift of the
same kind that did arrive at that player, without the giver named.

**Versions.** Programs of different versions play together as long as their
protocol number is the same (`kProtocol` in `net/Messages.hpp`). It goes up only
when the messages, the form of a saved state or the effect of a player's move
change; new screens, texts, prices, settlement rules and computer players do not
need that, for the host works them out. Otherwise the list and the answer to
"Join" say whose game needs an update. The check `n_compatible` replays moves
that the first build of the number recorded, and fails when the number should
have gone up; then raise it and run `owi-n_compatible --record`.

**Files.** The preference folder (see "Looks, view and keys") holds:

* `network.cfg`: the name, the address and the turn timer last used, and the
  relay's name and key, in plain text. With a key in it the relay box starts
  ticked.
* `seats.cfg`: one line per game, `gameid token code host`, the newest 20.
* `network-<game id>.eos`: the autosave, written after every settlement and when
  the host leaves. The host can open it with "Host a saved game". "Save Game" and
  "Save and Leave" write a file of the host's choice beside it.

**Lost connections.** A guest that loses the connection is tried again every 5 s
for 2 minutes, with "Connection lost. Trying again."; then "Rejoin" is offered.
A program started again and joined with the same address and code has its seat
again. At another machine, the code and the name the player has in the game give
the seat back while nobody plays there. The code is shown during the game too,
under "Players" in the top bar. For somebody with another name the host presses
"Release seat" there first. A saved game opens a lobby with a NEW code.

**Trying it on one machine.** Several guests for one address on the same
computer and user share `seats.cfg`, so the second takes the first one's seat.
For a try-out on one machine use one guest and `owi-net-bot`, the test player in
`checks/net_bot.cpp` (`owi-net-bot join ADDRESS CODE --quarters Q --seed S`; its
usage text lists the other options).

**Known limits.** 16 connections, the host's own included. Somebody without the
code can keep the free places busy. The discovery port 24642 can be held by one
program per machine. A list entry shows at most 18 characters of the host's name.

## Playtest

Manual checks for each screen are in `PLAYTEST.md`.
