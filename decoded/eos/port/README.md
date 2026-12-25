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
ninja -j6 -C build $(ninja -C build -t targets all | grep -E '^eos[-_][A-Za-z0-9_-]+: phony' | cut -d: -f1) eos-modern
```

Build explicit targets, as above. A bare `ninja` builds everything at once,
which is slow and can exhaust memory on a small machine. The application is
`build/eos-modern`. Its first build compiles SDL3 (about 470 steps).

The application asks for vsync and also caps its own frame rate at the
display's refresh rate, because vsync is unavailable under WSL2/WSLg (Mesa's
d3d12 driver). Set `EOS_FRAME_STATS=1` to print the video driver, the OpenGL
renderer, and once a second the frame rate, draw size and OpenGL error count.

## Build on Windows

The port also builds with Visual Studio 2022 (the C++ workload) and the Windows
CMake. From WSL:

```sh
windows/build.sh               # eos-modern and all checks
windows/build.sh eos-modern    # or only the targets named
sh checks/run-checks.sh --windows "$(wslpath -u 'C:\Users\<you>\eos-win')"
```

The script copies the port and the SDL3 sources to `%USERPROFILE%\eos-win\`
(`EOS_WIN_DIR` names another folder), since Visual Studio builds poorly on the
WSL file system, and builds Release x64 in its `build\` folder. It takes the
SDL3 sources from `EOS_SDL3_SRC`, else from a Linux build of the port
(`build*/_deps/sdl3-src`), else CMake fetches them. It does not start with less
than 20 GB of free RAM. The application is `build\Release\eos-modern.exe`, a
window program without a console; it needs no other file of the folder (the
pictures are resources inside it).

`run-checks.sh --windows <dir> [name ...]` runs the built checks from WSL.

### OpenGL under WSL2/WSLg

Under WSL the only hardware OpenGL is Mesa's d3d12 driver, which forwards to
the Windows GPU driver. On the development machine (Mesa 23.2.1, AMD Radeon)
eos-modern on that driver ends in a GPU timeout ("D3D12: Removing Device.",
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
saying so. llvmpipe keeps 60 frames/s on every screen, at about one CPU core;
a 240-second played session on it had no fault. `EOS_GL` overrides the choice
on any system:

* `EOS_GL=gpu`: the default (hardware) driver, also under WSL;
* `EOS_GL=software`: llvmpipe everywhere.

A `GALLIUM_DRIVER` or `LIBGL_ALWAYS_SOFTWARE` already set is left alone. A
newer Mesa (for example from the kisak-mesa PPA) or AMD driver may fix the
d3d12 path; try it with `EOS_GL=gpu EOS_FRAME_STATS=1`.

If the GPU device is lost anyway, the d3d12 driver crashes inside
`SDL_GL_SwapWindow` (SIGSEGV in `swrast_dri.so`). The application traps a
fault there (and a device reset the context reports, on drivers that report
one), prints why it stopped, writes a game in progress to `recovery.eos` in
SDL's preference folder (`~/.local/share/EOS/eos-modern/` on Linux) and exits
with status 3 instead of dumping core. `frontend/host/GlDevice.*` holds this.

## Directories

* `CMakeLists.txt`: the `eos_port` project; the `eos-port-core`, `eos-frontend`,
  `eos-imgui`, `eos-imgui-backends` and `eos-modern` targets; `checks/` and `balance/`
  are added as subdirectories.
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
* `frontend/`: `UiState`, `Intents`, `Format`, `MoneyEntry` (no ImGui). `NetView.hpp` is the
  plain data the network screens show. `frontend/host/NetPlay.*` is the program's network
  layer: it holds the settings and the autosave files and drives `net/`.
  `frontend/imgui/` holds the headless harness, the widgets, `Layout.*` (the one
  layout of the windows and modals) and `eos_imconfig.h`. `frontend/screens/` holds one `<Name>.{hpp,cpp}` per screen.
  `frontend/art/` holds the pictures of the modules and of the cargo-built stations
  (`module_art.png`, `station_art_25.png` to `station_art_100.png`, embedded in `eos-modern` at build time) and
  `ModuleArt.*` and `StationArt.*`, which find and draw them; `art/pack.py` and
  `art/pack_stations.py` write the images and their `.inc` tables (see `GRAPHICS.md`).
  `frontend/host/` holds `ArtTexture.*`, `Main.cpp`, `FileDialogs.*`, `GlDevice.*` and `Frame.hpp`, the only
  SDL users.
* `data/generated/`: deterministic embedded game data (`texts.hpp`,
  `records.hpp`, `assets.hpp`, `startup_assets.hpp`) and `manifest.tsv`,
  checked in. `data/StartupAssets.hpp` wraps `generated/startup_assets.hpp`.
* `checks/`: the check programs, `run-checks.sh`, the vectors and the flows.
* `balance/`: not part of the game. A simulator that plays thousands of games on
  `eos-port-core`, and `balance.py`, which shows what a change of the game's values does to
  the balance (`balance/README.md`, results in `balance/FINDINGS.md`).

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
and the frontend headers, because they drive the screens headless. The
fourth grep lists them.

The network rules (5 and 6) have greps too, from this directory; each should print nothing:

```sh
grep -rnE '#include *[<"][^>"]*(socket|sys/|winsock|ws2|netinet|arpa/|unistd|netdb|pthread)' net --exclude-dir=socket
grep -rnE '#include *<(thread|mutex|condition_variable|chrono|random|fstream|filesystem|iostream|cstdio|stdio|ctime|time|atomic|future)>' net --exclude-dir=socket
grep -rnE '#include *"\.\./' net --exclude-dir=socket | grep -vE '"\.\./(model|state|game|app)/'
grep -rnE '#include *[<"][^>"]*(frontend/|imgui|SDL)' net
grep -rnE '#include *"\.\./' net/wire
grep -rnE '#include *[<"][^>"]*net/' frontend --exclude-dir=host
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
preference folder, `~/.local/share/EOS/eos-modern/`. `sudo apt install zenity`
gives the system dialog; the game finds it without a restart.

## New Game options

The New Game form has these options:

* **Technology growth uses each technology's own spread** (on by default). When the
  growth of a technology is drawn again, the original draws it with the spread of
  the technology it loaded before that one; ticked, the port uses the technology's
  own. With it comes a price floor: at the end of settlement step 5 a technology
  below 100.0 whose growth factor is below 10100 gets 260 added, at most up to
  10100, so a falling technology turns upward again. Off, both are as in the
  original.
* **Rebalanced rules and modules** (on by default, with a tooltip, independent
  of the growth box). It changes the rules of the next section and the values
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
    buys. A note below the slots says who works towards the goal.
  * With Shuttles and Rebalanced, whoever plays as the Expert does with less money
    also leaves cargo space empty: Average fills at most 85 % of its space on the
    flights of a quarter, Skilled and Advanced 95 %.

  With a computer in a slot, Shuttles ticked and Rebalanced not, a note says that
  computers ignore the shuttles and build at once, as in the original.

## What "Rebalanced" changes

With the box ticked, each of these holds. Unticked, the game plays the original.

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

## The Station panel and the Encyclopedia

The Station panel of an ore station (an Ore Mine, a Catcher, a plant or a Space
Colony) says what the station does with ore: how much a quarter, or for a Space
Colony how many quarters are left until it has 40 units. It shows the ore chain
of the station's planet, the stations of each class there with the ore each
gives a quarter, and what holds the chain up. Where no Space Colony is being
built the panel says that the ore is lost. Of two Space Colonies at one planet,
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
| `data` | `eos-data-check`: embedded data against `manifest.tsv` |
| `model` | `eos-model-check` |
| `rules` | `eos-rules-check --vectors checks/vectors --filter ...` (core vectors) |
| `flow` | `eos-flow-check`: the `checks/flows` scripts |
| `playable-rules` | `eos-playable-rules-check` |
| `queries` | every `eos-q_*` program |
| `replay` | `eos-settle-replay --vectors checks/vectors` |
| `ui` | every `eos-ui_*` program |
| `net` | every `eos-n_*` program: the network games (`checks/n_*.cpp`) |

`queries` runs 33 `eos-q_*` programs and `ui` runs 16 `eos-ui_*` programs
(`ls checks/q_*.cpp | wc -l`, `ls checks/ui_*.cpp | wc -l`). This phase added
`q_costs`, `q_gifts`, `q_ore_chain`, `q_research_rules` and `q_same_time`; the
last phase added `q_building_rules`, `q_computer_shuttles`, `q_expert_player` and
`ui_limits`. `q_expert_player` runs its games side by side through
`checks/Parallel.hpp`. `net` runs the nine `eos-n_*` programs (`ls checks/n_*.cpp | wc -l`).

Before this phase the port's checks also included a startup check, a
generated-data check (`embed`) and the input gate. They now live on the
knowledge-base side: see the next section.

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

**Same build.** Everybody needs the same build. A program of another version or
build is refused with "Everybody needs the same build."

**Files.** The preference folder (`~/.local/share/EOS/eos-modern/` on Linux, under
`%APPDATA%` on Windows) holds:

* `network.cfg`: the name, the address and the turn timer last used.
* `seats.cfg`: one line per game, `gameid token code host`, the newest 20.
* `network-<game id>.eos`: the autosave, written after every settlement and when
  the host leaves. The host can open it with "Host a saved game".

**Lost connections.** A guest that loses the connection is tried again every 5 s
for 2 minutes, with "Connection lost. Trying again."; then "Rejoin" is offered.
A program started again and joined with the same address and code has its seat
again. A saved game opens a lobby with a NEW code.

**Trying it on one machine.** Several guests for one address on the same
computer and user share `seats.cfg`, so the second takes the first one's seat.
For a try-out on one machine use one guest and `eos-net-bot`, the test player in
`checks/net_bot.cpp` (`eos-net-bot join ADDRESS CODE --quarters Q --seed S`; its
usage text lists the other options).

**Known limits.** 16 connections, the host's own included. Somebody without the
code can keep the free places busy. The discovery port 24642 can be held by one
program per machine. A list entry shows at most 18 characters of the host's name.

## Playtest

Manual checks for each screen are in `PLAYTEST.md`.
