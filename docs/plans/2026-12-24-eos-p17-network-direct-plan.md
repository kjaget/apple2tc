# P17: network play, part 1: Windows build, protocol, the direct game

Several people play one game over a network. One player's `eos-modern` is the host: it plays the computers, settles the quarter and keeps
the save. Everybody plays the quarter at the same time on a private copy; the host then processes the end of the quarter once for all.
This plan ends with a complete direct game (LAN list or typed address): saving, coming back, missing players. The relay server is
`2026-12-24-eos-p18-network-relay-plan.md`. The cut is here because after P17 the game can be played and tested without a public machine,
and the relay only adds one more way to connect: no rule, message or screen of the game itself changes for it.

Decided by the user (2026-12-24): one host; LAN list, typed address and later our own relay; live and resumable; gifts stay, offers come
later; a player receives at most one technology a quarter, up to D 00; the host decides about a slow or missing player; everything on
the screens stays visible as of the start of the quarter; joining needs a code; no encryption; Visual Studio 2022 and CMake on Windows.

## 0. What shapes this phase

* **The order of moves does not matter** in a Rebalanced game (`rules.sameTime`, P15 sections 3.4 and 3.5; `checks/q_same_time.cpp`).
  Commands name a station by its index, which differs between copies, so the network sends the station's id.
* **Windows cannot build today** (measured 2026-12-24). Visual Studio 2022 Community 17.13 is there, but its C++ workload is not:
  `vswhere -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64` finds nothing, only the remains of toolset 14.34 are on the disk,
  and there is no Windows SDK (no `Windows Kits/10`). CMake 3.31.7 is installed. **The user must install the workload first (U1).**
* **The code has few GCC-only parts**: `sigsetjmp` and `setenv` in `frontend/host/`, already behind `EOS_GL_FAULT_GUARD`. The pictures are
  the risk: 29.5 MB of PNG are compiled as C++ arrays.
* **A computer can take over a person's position, with one bug.** Trial (`$WORK/probe/probe.cpp`): seats of four people with random moves
  handed to the level Advanced: 144 turns in 18 games, none failed; the games with seed 3 (mission 3) crash in
  `Strategist::supportPrice` (`sites_.back()` of an empty list: no station to build on). Novice, Average and Skilled cannot take over in general: outside the
  missions with a goal they follow the original's plans, ignore a person's stations, and get 7 % on their cash each quarter.
* **The save format takes hostile bytes well**: 1445 altered states loaded under the address and undefined-behaviour sanitizers, all
  screens drawn, commands and a quarter played: no fault. The command handlers check their indexes; a few links between fields are not
  checked on load (a station's id and its owner, for one).
* **Clients need neither the seed nor the random state.** With them, the computers' memory, the growth factors and the others' shuttle
  loads blanked, 48000 random commands gave the same answers and texts as on the full state (same trial).
* A state is about 25 KB, with 128 stations 78 KB. The host machine has 63 GB RAM, of which WSL may take 48.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Baseline: checks, checksums, work folder | haiku | - | 1, alone |
| T1 | Windows build with a script, checks run on Windows | sonnet | T0, U1 | 1, alone |
| T2 | One technology gift a quarter, up to D 00; what givers and receivers are told | sonnet | T0 | 2 |
| T3 | Frames, messages, moves, malformed-input check | haiku | T0 | 2 |
| T4 | A computer stands in for a person; hostile states | sonnet | T0 | 2 |
| T5 | Host and client sessions: lobby, turns, moves, settling, in memory | sonnet | T2, T3, T4 | 3 |
| T6 | TCP links and the LAN list | sonnet | T3 | 3 |
| T7 | Screens: network menu, lobby, players, top bar | sonnet | T0 | 3 |
| T8 | The program plays over the network; a test player | sonnet | T5, T6, T7 | 4 |
| T8b | (added after wave 4) The test player shows and offers what T12 needs | haiku | T8 | 5 |
| T9 | Rejoin, missing players, timer, network save | sonnet | T8 | 5 |
| T10 | The program resumes, rejoins and autosaves | sonnet | T9 | 6 |
| T11 | Hostile peers against the sessions and the sockets | sonnet | T9 | 6 |
| T12 | All checks on Windows, games between Windows and Linux | haiku | T1, T10, T11 | 7 |
| T13 | Close: README, PLAYTEST, exit counts | haiku | T12 | 7 |

Why these models. T3 is fully fixed by the formats, with tests that prove it (a decoder must reproduce every accepted byte string): haiku.
T0, T12 and T13 run fixed commands. T1 meets unknown compiler errors, T4 repairs the strategist, T5 to T11 fit new parts into code with its
own habits: sonnet. The design is settled in section 3, nothing is open-ended: no opus.

For the coordinator:

* **U1, the user's step before T1**: Visual Studio Installer, Modify, "Desktop development with C++" (with its Windows SDK). Ask before
  wave 1. If it is not done, run wave 2 and later without it and T1 as soon as it is, always alone; T12 cannot run without it.
* `$WORK` = `/home/ubuntu/eos/p17-work`. Take `ram.sh launch.sh merge.sh suite.sh gate.sh run.sh` from `/home/ubuntu/eos/p15-work` and
  change the paths and the plan's name. The suite worktree is `/home/ubuntu/eos/p14-wt/suite`.
* **Memory.** At most 3 subagents, builds in 8G scopes. `ram.sh` before each batch; under 30 (GB) free up, under it still: ask the user
  (it said 27.8 while this plan was written). **A Visual Studio build takes host RAM: never beside a WSL build, a suite or a subagent.**
* **Milestones.** After wave 4 run `windows/build.sh` yourself (the first time MSVC sees `net/`; give its errors to a new sonnet task T8b) and tell the user that a first direct game can be tried (section 7, items
  1-3). After wave 7 the full list.
* Shared files inside a wave, different functions: T2 and T4 `game/Quarter.cpp`, `state/State.cpp`, `port-gaps.md`; T10 and T11
  `net/HostSession.cpp` (T11 only repairs). Keep both sides there; any other conflict is a stop.
* **Facts for T13**: copy the items of section 7 and the criteria of section 5 with their numbers into `$WORK/facts/t13.md`.
* The balance gate (`gate.sh`) runs after wave 2 only: T2 and T4 may change no checksum, since no computer gives gifts or stands in there.

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names, never `git add -A`, `git add .` or `git commit -a`. Run
   `git status --short` before committing. Do not push.
2. Change files only under `decoded/eos/port/` and, where your task says so, `decoded/eos/kb/notes/port-gaps.md`. Never `tools/`,
   `tests/`, `lib/` or `include/`. No file under `$PORT` uses a path outside `$PORT` at build or check time.
3. C++17 that GCC 11 and Visual Studio 2022 both accept: no compiler extensions, no POSIX call outside `net/socket/` and
   `frontend/host/`. `.clang-format` (`git clang-format` on your staged files only). No `assert(`: checks use `EOS_REQUIRE`.
4. Layers: `model/`, `state/`, `game/` include nothing of `app/`, `net/`, `frontend/`, ImGui or SDL and do no I/O. `net/` (without
   `net/socket/`) includes only `model/ state/ game/ app/ net/` and the standard library: no sockets, files, threads, clocks or random
   devices; time and random bytes are passed in. `net/wire/` includes nothing of the game. Only `net/socket/` includes system socket headers.
   `frontend/` outside `frontend/host/` includes nothing of `net/`; only `frontend/host/` includes SDL. `frontend/` holds no game rule.
5. **Everything read from a connection or a file is hostile.** Check every length, index, enum and count before use; never allocate by an
   unchecked number; refuse a message that is not exactly as section 3 says. The sender's seat comes from the connection, never from a message.
6. A rule this phase adds is a "deliberate difference (user decision, 2026-12-24)" with a row in `$KB/notes/port-gaps.md`, worded as the
   rows there, only with "Rebalanced" on. With it off the game plays the original. Other facts need evidence (a run, `file:line`).
7. Never delete or weaken an assertion. An expected value changes only in the checks your task names, with one line of reason each. A check
   that uses chance uses `std::mt19937` with fixed seeds and prints the same text twice.
8. Read only what your **Reads:** line names, the files you edit, and what `grep` shows of a name you use. Never read `docs/plans/`.
9. Every cmake, ninja, compiler and check command runs as `systemd-run --user --scope -q -p MemoryMax=8G -p MemorySwapMax=0 <command>`, one
   at a time. Configure once: `cmake -G Ninja -S $PORT -B $PORT/build-t -DCMAKE_BUILD_TYPE=Debug -DEOS_BUILD_APP=OFF`, then `ninja -j6 -C
   $PORT/build-t <targets>`, never bare `ninja`. With sanitizers: `build-asan`, `-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -O1"`,
   `ASAN_OPTIONS=detect_leaks=0`. The application, only when your task builds it: `-B $PORT/build-app -DEOS_BUILD_APP=ON
   -DFETCHCONTENT_SOURCE_DIR_SDL3=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src`. Only T1 and T12 build on Windows.
   Do not commit build folders. A command that dies without output has hit the cap: report it.
10. Run only the checks your task names: `$PORT/checks/run-checks.sh $PORT/build-t <names>` and `git diff --check`. Never
    `tests/run-tests.sh`. Do not launch subagents.
11. Stop and report instead of improvising when a choice is not fixed by your task or a format, a file outside your task must change, a
    named check fails for a reason outside your change, or a result is not what the task expects.
12. Paths: `$ROOT` = your worktree; `$PORT=$ROOT/decoded/eos/port`; `$KB=$ROOT/decoded/eos/kb`; scratch only in
    `/home/ubuntu/eos/p17-work/t<n>/` (`$WORK/t<n>`). Report: check lines, numbers asked for, changed expected values with reasons, and what
    a person should see for `PLAYTEST.md`.

## 3. Formats

### 3.1 Places and targets

| Place | Target | Holds |
| --- | --- | --- |
| `app/Version.hpp` | `eos-port-core` | `kVersion` = "0.2", shown on the title as "Version 0.2 (port)" |
| `net/wire/` | `eos-net-wire`, no game | `Bytes.hpp` (writer, reader), `Frame.{hpp,cpp}`, `Link.hpp`, `MemoryLink.{hpp,cpp}`, `Limits.{hpp,cpp}` |
| `net/` | `eos-net` (core + wire) | `Move`, `Messages`, `SeatView`, `HostSession`, `ClientSession`, `NetSave`, `Fingerprint` |
| `net/socket/` | `eos-net-socket` (wire; Windows: `ws2_32`, `iphlpapi`) | `Socket`, `TcpLink`, `LanList` |
| `frontend/NetView.hpp` | `eos-frontend` | what the screens show and ask (3.8) |
| `frontend/host/NetPlay.{hpp,cpp}` | `eos-modern`, some checks | joins sessions, links and screens; no SDL in it |
| `checks/n_*.cpp` | `eos-n_<name>` | network checks, group `net` of `run-checks.sh` |

`net/*.cpp`, `net/wire/*.cpp`, `net/socket/*.cpp` and `checks/n_*.cpp` are globbed with `CONFIGURE_DEPENDS`, as the others are.

**Fingerprint.** `net/fingerprint.cmake`, run by a custom command at build time, writes a `.cpp` with the first 8 bytes of one SHA-256 over
"path, newline, SHA-256 of the file, newline" of every `*.cpp` and `*.hpp` of `model/ state/ game/ app/ net/` (without `net/socket/`) and of
`data/generated/manifest.tsv`, paths relative to the port and sorted. It rewrites the file only when the value changes. For the same value on
both systems the port has a `.gitattributes` that gives all its text files `eol=lf`.

### 3.2 Bytes, frames, limits

Integers are little-endian and unsigned; `bool` is a byte 0 or 1; `text` is a u8 length and printable ASCII ($20-$7E); `blob` is a u32
length and bytes. The reader has a sticky error and `complete()`; a message with bytes left over is malformed.
A **frame** is a u32 length n, a u8 type, and n - 1 bytes of content. n is 1 to the limit of the direction: **1024** from a client,
**262144** from the host. A longer or malformed frame closes the connection.

| Limit | Value |
| --- | --- |
| Hello must arrive within | 5 s |
| connections to one host | 16 |
| frames from one client | 50 a second, at most 200 saved up; beyond that the connection is closed |
| wrong codes from one address | 10 in 60 s, then refused for 60 s |
| moves of one seat in one quarter | 1000 (four seats stay below the 4096 gifts a state may hold) |
| waiting to be sent to one peer | 2 MB, then closed |
| Ping | every 5 s; a peer that is silent for 45 s is closed (a settlement may block the host for some seconds) |

`Limits` holds these numbers and a token bucket that is given the time.

### 3.3 Links

```cpp
using ConnId = std::uint32_t;
struct LinkEvent { enum class Kind { kOpened, kFrame, kClosed } kind; ConnId id; Bytes frame; std::string peer; };
class Link { // one listener or one connection; never blocks
 public:
  virtual ~Link() = default;
  virtual void poll(std::vector<LinkEvent> &events) = 0;
  virtual void send(ConnId id, const Bytes &frame) = 0; // a whole frame
  virtual void close(ConnId id) = 0; // sends what waits, then closes; no kClosed for it
};
```
`peer` is the address without the port. `MemoryLink::pair()` gives two joined ends. A host uses several links at once (memory for its own
player, TCP, in P18 the relay); a client uses one. A link splits the stream into frames and applies the size limits; the sessions apply the rest.

### 3.4 Moves

`struct Move { game::Command command; std::uint16_t station; }`: with a station the id from `StationId` (32 x player + slot), else 0xFFFF.
`moveOf(command, state)` takes the index to the id; `commandOf(move, state, player)` takes the id to the index in that state and **sets
`player`**, and is empty when the station does not exist or belongs to another. On the wire: a u8 code and the fields in this order. `station`
is u16, `amount` u32 (ticks, not 0), everything else u8; a value outside the bound is malformed.

| Code | Command | Fields (bound) |
| --- | --- | --- |
| 1 | PlaceModule | station, row (<12), column (<12), module (<40), rotation (<4), use (<3), fromReadyStock |
| 2 | ChangeUse | station, cell (<144), use (<3), allOfType |
| 3 | Bank | operation (<4), amount |
| 4 / 5 / 6 | TradeCash / TradeModule / TradeTechnology | recipient (<4), then amount / module (<40) / technology (<16) |
| 7 | LaunchProbe | planet (<9), body (<14) |
| 8 | LoadShuttle | flight (u16, <4096), module (<40) |
| 9 | SetCharge | module (<40), increase, amount |
| 10 | SetResearchGoal | module (<40), goal (<2) |
| 11 | NewStation | planet (<9), body (<14), classCode |
| 12 | ShiftStation | station, direction (<4) |
| 13 | Advertise | activity (<16), kind (<7) |
| 14 | OpenShuttles | - |
| 15 | ChooseClass | station, classCode |
| 16 | Deliver | station, module (<40), fromReadyStock |
| 17 | DeliverPlaced | station, cell (<144), allOfType |
| 18 | MoveStation | station, location (<14), planet (<9 or 255) |
| 19 | RenameStation | station, name (text, 1-9) |
| 20 | LaunchCargoliner | station, planet (<9), body (<14) |

`SetupGame` and `NextQuarter` have no code: nobody can send them.

### 3.5 Messages

Protocol number 1. `epoch` is a u32 that grows with every TurnStart sent to that seat. The host ignores a Command, EndQuarter or TakeBack
with an older epoch: it was sent before the client saw the new state.

| Type | From | Content |
| --- | --- | --- |
| 1 Hello | client | `EOSN` (4 bytes), protocol (u16), version (text), fingerprint (8 bytes); then code (text), name (text, 1-18), token (16 bytes, all 0: none) |
| 2 Command | client | epoch, number (u32, from 1 in each epoch), move |
| 3 EndQuarter | client | epoch, count of moves (u32), CRC-32 of the client's copy as saved |
| 4 TakeBack | client | epoch |
| 5 Ping / 6 Pong | both | u32, sent back in the Pong |
| 7 Leave | client | - |
| 16 Refused | host | text; then the host closes |
| 17 Welcome | host | seat (u8), token (16 bytes), game id (8 bytes) |
| 18 Roster | host | phase (u8: 0 lobby, 1 playing, 2 mission over), quarter (u8), 4 seats, seconds left (u16, 65535: no timer), mission, difficulty, rule bits (u8 each) |
| 19 TurnStart | host | epoch, why (u8: 0 new game, 1 next quarter, 2 restart, 3 catching up), state (blob, 3.6), ended (bool), count (u16), the seat's own moves of this quarter |
| 20 MoveRefused | host | epoch, number, text; a TurnStart with why 3 follows |
| 21 Bye | host | text; then the host closes |
| 32-47 | - | kept for offers (a later phase); 64-79 for the relay (P18) |

A seat in the Roster: kind (u8: `PlayerKind`), level, colour, name (text), presence (u8: 0 open, 1 here, 2 away), progress (u8: 0 playing,
1 ended, 2 ended by the host, 3 a computer stands in).
The first four fields of Hello never change in any version. When one differs, the host reads no further and answers: "This game runs version
0.2 (build 1a2b3c4d), you have version 0.1 (build 5e6f7a8b). Everybody needs the same build." Other refusals: "Wrong code.", "No open seat.",
"Too many wrong codes. Wait a minute."

### 3.6 What a client gets: `net/SeatView`

`seatView(state, seat)` is a copy with what no screen shows taken out: `play.seed` 0, `random` at its initial value, `play.growth_random` 0,
every `growth_factor` 10000, `play.experts` cleared, other players' `loads` on the flights removed, `gift_results` only those where the seat gives
or receives, and one more (user decision, 2026-12-25): when a gift of the seat did not arrive, the gift of the same kind that did arrive at that receiver
stays, at the end, with `giver` = the receiver and `letter` and `progress` 0, so that the Balance Sheet can say that another gift helped more without
the data naming who gave it. The host's own player gets the same view.

### 3.7 Rules of the sessions

* **Seats.** The four slots of the New Game form; every Human slot is a seat. The host's player takes the first. A joiner with a known token
  gets its seat, anybody else the first open one; with none open: refused. The joiner's name becomes the player's name.
* **Code.** 6 characters of `ABCDEFGHJKMNPQRSTUVWXYZ23456789`, drawn when the lobby opens; typed letters count in both cases. Every way in needs it.
* **Rules.** The session sets `rebalanced` and `ownTechnologySpread` to true, whatever the form says.
* **Turn.** The host keeps `start`, the state at the start of the quarter. It makes `seatView(start, seat)` for each seat, keeps a private copy
  of the game from it, and sends it. The client plays each command on its own copy at once and sends the accepted ones. The host plays them on the
  seat's copy; if it refuses one: MoveRefused and a TurnStart with the moves accepted so far.
* **End.** A seat has ended by EndQuarter, by the host or the timer ("with the moves made so far"), or while a computer stands in. TakeBack undoes
  its own or the host's, also for a stand-in. If the count in EndQuarter is not the host's, the seat has not ended and gets a TurnStart (why 3). When all Human seats have ended, the host settles at once.
* **Settling.** A game from `start`; the moves of seats 0 to 3 in this order through `commandOf`; then `NextQuarter` with the bits of the
  stand-ins. No refusal is possible there (P15); one that happens is skipped and counted (`refusedAtSettle()`, 0 in every check). The CRC of
  EndQuarter is compared with the seat's copy; a difference is counted (`differences()`, 0 in every check), and the host's copy counts.
* **Host only.** Start, end for a seat, computer for a seat, wait again, release a seat, restart, save: calls of `HostSession`, not messages.

### 3.8 What the screens show and ask

`frontend/NetView.hpp`, plain data in `UiState::net`: `enum class NetPhase { Off, Connecting, Lobby, Playing }`; `host`, `seat`, `code`, `reach`
(lines such as "On this network: 192.168.1.20, port 24642"), four seats as in the Roster, `ended`, `standIn`, `secondsLeft`, `lanGames` (name, address,
mission, open seats, whether it runs), `message`, and the form (`name`, `address`, `joinCode`, `timerMinutes`). What a button asks goes to
`UiState::netRequests`, a vector of a variant that `NetPlay` empties each frame: `OpenLobby`, `HostSaved`, `Search{on}`, `Join{address, code}`,
`StartGame`, `TakeBack`, `EndFor{seat}`, `StandIn{seat}`, `WaitFor{seat}`, `Release{seat}`, `Rejoin`, `Leave`.

| Screen | Holds |
| --- | --- |
| Title | a button "Network Game" under "Load Game" |
| Network | "Your name"; "Host a new game", "Host a saved game"; "Join": the list "Games on this network" with a button per game, "Address" and "Code"; a line "Messages and codes are not encrypted."; "Back" |
| New Game, for a lobby | today's form with "Open lobby" for "Start", "Human" slots are seats for people, the two boxes replaced by "Network games use the rebalanced rules.", and "Turn timer": Off, 2, 5, 10, 15, 30 minutes |
| Lobby | the code in large letters, `reach`, the seats ("open", "Ann is here"), host: "Start" (when no seat is open; for a saved game always), "Release seat"; all: "Leave" |
| Top bar in a game | the player's name instead of the selector, a button "Players", "End Quarter" for "Next Quarter", "Save Game" for the host only, the time left |
| Players (modal; opens after End Quarter) | each player with "playing", "has ended", "away", "ended by the host", "a computer stands in"; "Take back" for oneself; for the host per seat "End with moves so far", "Computer plays", "Wait for them", "Release seat"; "Close" to look around |

After End Quarter a command is refused with "You have ended the quarter. Take it back to change something." "Restart mission" is the host's only;
"Title" and closing the window ask first: "Leave the network game?", for the host "This ends the game for everybody. It is saved."

### 3.9 Technology gifts (Rebalanced)

* `BalanceRules` gets `oneTechnologyGift` (bool) and `giftLevelCap` (u16, 300 = D 00, counted as `lastLevel`: letter x 100 + number).
* What is offered is the giver's level at that time, at most the cap. Refused: the receiver already has that level ("They already have this level.",
  or at D 00 and above "Gifts raise a technology to D 00 at most."); a second technology from the same giver to the same receiver in a quarter
  ("You already give this player a technology this quarter."). The tests use only what the giver knows: its own gifts and the start of the
  quarter. It is **not** told about another giver's gift, so the order cannot matter.
* **Several givers, one receiver.** At the start of the next quarter, after the settlement, the gift counts that raises the receiver most (level
  given less level then); at a tie the lower technology number, then the lower seat of the giver. The others do nothing. No giver loses anything.
* **What is told.** `GameState::gift_results` (saved; replaced each quarter end): giver, recipient, kind, item, amount, letter, progress, `arrived`,
  in the order of `gifts`. The Balance Sheet shows under "Gifts of last quarter", to the giver: "Medicine to Ann: arrived, C 40" or "Medicine to Ann:
  did not count, another gift helped more" or "... no longer helped"; to the receiver, only what arrived: "Medicine from Bob, to C 40"; cash and modules
  in the same way. The pane says before: "A player receives one technology a quarter, up to D 00. Of several, the one that helps most counts."

### 3.10 Network save

A file starting with `EOSN`: u16 format 1, game id (8 bytes), turn timer in minutes (u8), quarters settled (u32), 4 seats {token (16 bytes), name (text),
ended (bool), stand-in (bool)}, `start` (blob, the full state), restart state (blob), and for each seat a u16 count and its moves as in 3.4. The suffix is
`.eos`; "Load Game" on the title opens a lobby when the file starts with `EOSN`. There is one format; no migrations. Tokens are secrets of the
seats: the file is the host's.

## 4. Tasks

### T0 (haiku): baseline

**Reads:** `$PORT/README.md` (sections Build and Checks); `$PORT/balance/README.md` (commands).

1. Build all `eos-*` targets in `$PORT/build-t`; run all 8 checks; note the 8 PASS lines and the replay counts in `$WORK/t0/checks.txt`.
2. Build the balance tool, run `verify` and `$WORK/gate.sh t0`; keep the checksums in `$WORK/t0-gate.txt`.
3. Nothing is committed. A failing check is a stop.

### T1 (sonnet): the Windows build

**Reads:** section 3.1; `$PORT/CMakeLists.txt`, `$PORT/checks/CMakeLists.txt`, `$PORT/balance/CMakeLists.txt`; `$PORT/checks/run-checks.sh`;
`$PORT/frontend/host/`; `$PORT/frontend/art/embed.cmake`; `$PORT/README.md` (Build).

1. Confirm that the C++ workload is there: `"/mnt/c/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe" -requires
   Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath` prints a path, and `/mnt/c/Program Files (x86)/Windows
   Kits/10/Include` exists. If not, stop. Install nothing.
2. `$PORT/windows/build.sh [target ...]`, started from WSL: copies the port with `rsync -a --delete` (without `build*/`, `balance/build/`, `art/`) and
   the SDL sources to `%USERPROFILE%\eos-win\` (`EOS_WIN_DIR` overrides), configures with the Windows `cmake.exe`, `-G "Visual Studio 17 2022" -A x64` and
   `FETCHCONTENT_SOURCE_DIR_SDL3`, and builds `--config Release` with `-- /m:6 /p:CL_MPCount=1`. Paths go through `wslpath -w`. Without
   arguments: `eos-modern` and all checks. It first prints the host's free RAM and stops below 20 GB.
3. For MSVC: `/utf-8 /permissive- /EHsc /bigobj`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`. `eos-modern` becomes a window program: `WIN32_EXECUTABLE`,
   `SDL3/SDL_main.h`, `int main(int, char **)`; Linux stays as it is.
4. Pictures: on MSVC embed the five PNG files as `RCDATA` resources of a generated `.rc`, behind one function in `frontend/host/ArtTexture.cpp`; on
   other compilers as today. If `data/generated/records.hpp` alone needs more than 4 GB or 3 minutes, stop with the numbers.
5. Repair what MSVC refuses, with changes that keep GCC's result. SDL gives UTF-8 paths: open files through `std::filesystem::u8path` in `Main.cpp`, so a
   user folder with an umlaut works.
6. `run-checks.sh --windows <dir> [name ...]` runs the `.exe` files of `<dir>\build\checks\Release` from WSL, with the vectors' path through `wslpath -w`.
7. `.gitattributes` of 3.1. `git add --renormalize` must change no file; if it does, stop.
8. Start `eos-modern.exe` once for 10 s: the process lives, then end it by the process id you started.

**Checks:** all 8 on Linux and all 8 on Windows. A check that differs on Windows is a finding: report the first differing value, do not adapt the check.
Report the build's time and the lowest free RAM. **Commit:** the files above and `README.md` (a section "Build on Windows"):
`eos port: builds and passes its checks on Windows (P17 T1)`.

### T2 (sonnet): one technology gift a quarter

**Reads:** section 3.9; `$PORT/state/{State.hpp,State.cpp,serialization.cpp,Rebalanced.cpp}`; `$PORT/game/commands/Money.cpp`; `$PORT/game/Quarter.cpp`;
`$PORT/game/queries/Trading.{hpp,cpp}`; `$PORT/frontend/screens/BalanceSheet.cpp`; `$PORT/frontend/screens/NewGameSetup.cpp` (the tooltip);
`$PORT/checks/{q_gifts,q_same_time,q_setup,q_save_roundtrip,ui_balance}.cpp` and `ExpectedRules.hpp`; `$KB/notes/port-gaps.md` (the row "gifts arrive next quarter").

1. The rules, the state fields and the texts of 3.9. `tradableTechnologies` offers only what `tradeTechnology` accepts, and shows the level that arrives.
2. `q_gifts`: cap (giver at F 10, receiver at C 20: arrives as D 00; receiver at D 00: refused); second gift of one giver to one receiver refused, to another
   accepted; two and three givers to one receiver, every order of commands gives the same state, the biggest rise counts, both ties; a gift overtaken by the
   receiver's own research; results saved and loaded; without Rebalanced everything as before.
3. `q_same_time` keeps passing with its random gifts; it must play at least one case of two givers for one receiver (print the count).
4. `ui_balance`: the lines of 3.9 for giver and receiver. Tooltip of the box: "a player receives one technology a quarter, up to D 00". A row in `port-gaps.md`.

**Checks:** `queries`, `ui`, `playable-rules`, `flow`. Expected values may change in `ExpectedRules.hpp`, `q_gifts`, `ui_balance`. **Commit:** those files:
`eos port: one technology gift a quarter, up to D 00 (P17 T2)`.

### T3 (haiku): frames, messages, moves

**Reads:** sections 3.1, 3.2, 3.3, 3.4, 3.5; `$PORT/game/Game.hpp` (the command structs); `$PORT/game/Controller.hpp`; `$PORT/state/State.hpp`; `$PORT/CMakeLists.txt`;
`$PORT/checks/CMakeLists.txt`; `$PORT/checks/run-checks.sh`; `$PORT/checks/Require.hpp`.

1. The targets `eos-net-wire` and `eos-net`, the glob for `n_*.cpp`, the group `net` in `run-checks.sh` (then 9 names), `app/Version.hpp` (and the title's
   line with it), the fingerprint.
2. `net/wire/` as in 3.2 and 3.3, with `MemoryLink`. `net/Move` and `net/Messages`: one struct per message, `encode(message)` and
   `std::optional<Message> decode(type, bytes)`; for Hello also a decoder of its first four fields.
3. `n_messages`: every message and every move code survives encode and decode; `moveOf` and `commandOf` on two states with the same stations in different
   order; `commandOf` with a foreign and a missing station is empty; `player` is always the one given.
4. `n_malformed`, deterministic: for one sample of each message and of each move code, every shortened form, every form with one byte more, and every byte
   replaced by 0, 1, 0x7F, 0x80 and 0xFF; then 300000 samples with 1 to 8 random changes. No fault, and **whatever is accepted encodes to exactly the same
   bytes**. Frames: length 0, limit, limit + 1, 0xFFFFFFFF, a frame given byte by byte.
5. Run both also in `build-asan`.

**Checks:** `net` in both builds; `ui` (the title's line). The fingerprint is the same after a second build and after `touch`, and another after a changed character
in `game/Game.cpp` (undo it). **Commit:** `net/`, `app/Version.hpp`, the CMake files, `run-checks.sh`, the checks, `Title.cpp`:
`eos port: messages and moves for the network (P17 T3)`.

### T4 (sonnet): a computer stands in for a person; hostile states

**Reads:** `$PORT/game/opponents/Opponents.{hpp,cpp}`; `$PORT/game/opponents/expert/Strategist.{hpp,cpp}`, `MissionGoals.cpp` (uses of `sites_`); `$PORT/game/Quarter.cpp`;
`$PORT/game/Game.hpp` (`NextQuarter`); `$PORT/state/{State.cpp,serialization.cpp}`; `$PORT/game/Setup.cpp` (`restore`); `$PORT/checks/q_same_time.cpp`;
`$PORT/frontend/host/Frame.hpp`; `$PORT/frontend/imgui/Headless.hpp`; `/home/ubuntu/eos/p17-work/probe/probe.cpp`.

1. The strategist without a station it can build on: every use of `sites_.back()` is safe when the list is empty, and such a player may still open a station,
   bank, research and set charges. Reproduce first: the probe with the arguments `standin 3` (its first lines say how to build it) crashes at `Strategist.cpp:627`.
2. `struct NextQuarter { std::uint8_t standIns{}; }`: bit p for a **person** whose turn a computer plays after the moves made so far. New
   `opponents::playStandIn(state, player)`: the turn of the level Advanced, by the rules of a person: no bonus in quarter 1, no 7 % on cash. The kind and type of
   the player stay Human. A turn that throws leaves the state as it was and is counted in `failed_turns`; it is **not** played as Skilled. The memory in
   `play.experts[p]` stays while the bit is set each quarter and is cleared for a person whose bit is not set.
3. `q_stand_in`: all 7 missions, Shuttles off and on, 3 seeds: four people make 20 random commands a quarter (as `q_same_time` does), seats 2 and 3 are stood in for
   from quarter 3 to 8, then play on themselves. No failed turn, the state valid and saved each quarter, no change to the other seats before the
   settlement. Print the counts. Stand-ins after moves in either order give the same state.
4. Hostile states. `validate` also checks: a station's id is below 128 and id / 32 is its owner; `location` below 14; a flight's outside cargo and its owners;
   what `queries/News.cpp` uses as an index. Then `ui_hostile_state`: the probe's field-aware changes on four base states (it changes field bytes, not the
   lengths), 600 cases; each state that loads is drawn on all tabs for all players, plays random commands and one quarter. A refused load leaves the game unchanged.

**Checks:** `queries`, `ui`, `flow`, `playable-rules`, `model` (added after the review: its save round trip gets a station id, cargo and cargo owner that
step 4 accepts; three inputs and the two expected values that repeat them), and `ui_hostile_state` and `q_stand_in` also in `build-asan`; `$WORK/gate.sh t4` equal to `t0-gate.txt` except
its first line. **Commit:** those files and a row in `port-gaps.md`: `eos port: a computer can stand in for a person (P17 T4)`.

### T5 (sonnet): host and client sessions

**Reads:** sections 3.2, 3.3, 3.5, 3.6, 3.7; `$PORT/net/`; `$PORT/app/GameSession.{hpp,cpp}`; `$PORT/game/Controller.hpp`; `$PORT/game/Game.hpp`; `$PORT/checks/q_same_time.cpp`;
`$PORT/state/State.hpp`.

1. `net/SeatView` (3.6).
2. `HostSession`: made from a `SetupGame`, a source of random bytes and links; `tick(nowMs)` polls, answers and settles. In this task: code, seats, lobby, start, turns,
   moves, EndQuarter, TakeBack, settling, Ping, Leave, a closed connection in the lobby (the seat is open again) and in a game (away; the game waits), `restart()`, the
   limits. Leave the rest of 3.7 (tokens on return, host's decisions, timer, save) to T9, but keep `start`, the restart state and the moves so that T9 can save them.
3. `ClientSession`: one link; `tick(nowMs)`; owns an `app::GameSession` with the seat's copy; `apply(command)` plays it, sends it when accepted and returns the
   `Outcome`; `endQuarter()`, `takeBack()`, `leave()`; the last Roster; a flag for "a new TurnStart arrived" with its `why`.
4. `n_session`, all in memory with a made-up clock: 2, 3 and 4 people and computers in the other slots, Shuttles off and on, 6 seeds, 6 quarters, 30 random moves each, the
   order of the messages mixed by the seed. After every quarter the host's state equals the same game played offline by the direct way (`Controller`, seats in order, then
   `NextQuarter`); every client's copy equals `seatView` of it; `refusedAtSettle()` and `differences()` are 0.
5. `n_rules_of_play`: wrong code, other protocol, other fingerprint, no open seat (the texts); a client that sends a move twice, one for a foreign station, one after
   EndQuarter, one with an old epoch; a client whose copy was changed gets MoveRefused and has the right state again; TakeBack before and after the last player ends.
6. `ui_seat_view`: for 4 seeds with Shuttles, all tabs show the same texts from the full state and from the view, for that seat.

**Checks:** `net`, `queries` in `build-t`; `net` in `build-asan`. **Commit:** `net/` and the checks: `eos port: host and client sessions (P17 T5)`.

### T6 (sonnet): TCP and the LAN list

**Reads:** sections 3.1, 3.2, 3.3; `$PORT/net/wire/`; `$PORT/checks/CMakeLists.txt`.

1. `Socket`: one thin layer over POSIX and Winsock, non-blocking, `poll`/`WSAPoll`, `TCP_NODELAY`; on Linux no `SIGPIPE`; on Windows `WSAStartup` once and
   `SO_EXCLUSIVEADDRUSE` for listeners, on Linux `SO_REUSEADDR`. The names of the calls come from the manual pages and the headers, not from memory; no third-party library.
2. `TcpListener` and `TcpConnection`, both a `Link`. Listening: port 24642, IPv4 and IPv6 where one socket can do both, else IPv4. Connecting: "name", "name:port",
   "[ipv6]:port"; the name is looked up on a thread, the connection then waits without blocking, 10 s at most, with a text for each failure ("No answer from ...",
   "... refused the connection. Is the game open there?").
3. `LanList`. The host answers on UDP 24642; a searcher asks every 2 s at 255.255.255.255, at the broadcast address of each interface (`getifaddrs`,
   `GetAdaptersAddresses`) and at 127.0.0.1, and drops a game after 6 s without an answer. Question: `EOSL`, u8 1, nonce (u32), filled with 0 to 128 bytes; anything shorter is
   ignored. Answer, never longer than the question: `EOSL`, u8 2, nonce, protocol (u16), fingerprint, TCP port (u16), mission, open seats, phase (u8 each), host's name (text).
   No code in it. At most 20 answers a second. The searcher takes the address from the packet, not from its content.
4. `n_socket` over 127.0.0.1 with a free port: 8 connections; 20000 frames of random sizes both ways, whole and in order; a reader that stops for a while; a peer that
   closes in the middle of a frame; a frame above the limit; nobody listening; a full send queue. `n_lan`: question and answer over 127.0.0.1, short, foreign and random packets.

**Checks:** `net` in both builds, three times in a row; each network check ends within 20 s. **Commit:** `net/socket/`, CMake files, checks: `eos port: TCP links and the
LAN list (P17 T6)`.

### T7 (sonnet): screens

**Reads:** sections 3.8, 3.7; `$PORT/frontend/{UiState.hpp,UiState.cpp,Intents.hpp}`; `$PORT/frontend/screens/{Title,NewGameSetup,TopBar,Standings}.cpp` and their headers;
`$PORT/frontend/host/Frame.hpp`; `$PORT/frontend/imgui/{Widgets,Layout,Headless}.hpp`; `$PORT/checks/ui_setup.cpp`; `$PORT/UI.md`.

1. `NetView.hpp`, the requests, the screens Network and Lobby, the modal Players, the changes of New Game, Title, top bar and Standings (3.8). Plain, in today's style, with the
   widgets of `frontend/imgui/`; no new colours or fonts: the look is being redesigned elsewhere.
2. Nothing changes when `net.phase` is `Off`, except the button on the title. The two New Game boxes will be replaced soon: the lobby form only hides them; no code may depend
   on them.
3. `fe::afterTurnStart(ui, why, before, after)` in `UiState.cpp`: new game and restart open the briefing, next quarter the News (Standings at the mission's end), catching up
   nothing. The selected station is kept **by its id**, since its index differs in the new state; every other selection is held in range. `ui.player` is always `net.seat`.
4. Text fields take only what the messages allow: the name 1 to 18 printable ASCII characters (`sanitizeName`), the code 6 characters, turned into capitals.
5. `ui_network`: each screen from a made-up `NetView`, host and guest: the texts are there, each button makes exactly its request, host buttons are missing for a guest, no player
   selector, no second seat can be played, "End Quarter" asks first as today, all with 1280 x 720 and 1024 x 640.

**Checks:** `ui`, `queries`. **Commit:** those files: `eos port: screens for network games (P17 T7)`.

### T8 (sonnet): the program plays over the network

**Reads:** sections 3.1, 3.7, 3.8; `$PORT/net/{HostSession,ClientSession}.hpp`; `$PORT/net/wire/Link.hpp`; `$PORT/net/socket/*.hpp`; `$PORT/frontend/NetView.hpp`; `$PORT/frontend/UiState.hpp`;
`$PORT/frontend/host/Main.cpp`; `$PORT/app/GameSession.hpp`; `$PORT/CMakeLists.txt`.

1. `NetPlay`: owns the links and sessions; `poll(ui, nowMs)` runs them, fills `ui.net`, handles `ui.netRequests`; `active()`; `game()` for the screens; `apply(intents)` for commands,
   `NextQuarter` (it means EndQuarter), leaving. The host's own player is a `ClientSession` over a `MemoryLink`, so it sees what everybody sees. Random bytes from `std::random_device`.
2. `Main.cpp`: polls it every frame, **also while the window is minimised or hidden** (the loop leaves early there), and shows `NetPlay::game()` when active. Save, load and restart by a
   guest are refused. An offline game runs exactly the old path.
3. The name of the player, the last address and the timer are kept in `network.cfg` (lines `key=value`, unknown keys ignored) in SDL's preference folder; `NetPlay` gets the folder's path.
4. `eos-net-bot` (`checks/net_bot.cpp`): `host --players N --port P --code CODE --quarters Q --seed S` and `join ADDRESS CODE --quarters Q --seed S`; plays random moves, ends its quarters, prints
   one line for each quarter with the CRC of its copy, and with `--slow MS` waits between moves. It is the second player for a person who tests alone.
5. `n_play`: two and three `NetPlay` objects over 127.0.0.1 from the lobby through 4 quarters. By hand, as a command: one bot hosts, two join; all print the same quarters.

**Checks:** all 9; the application builds, and `eos-modern` hosts while a bot joins (`timeout 60`, a log is enough). **Commit:** those files: `eos port: network games over TCP (P17 T8)`.

### T8b (haiku): the test player for T12

(Added after wave 4. MSVC took all of `net/` as it was, so no repair task was needed.)

**Reads:** `$PORT/checks/net_bot.cpp`; `$PORT/checks/NetGame.hpp`; `$PORT/windows/build.sh`; `$PORT/net/HostSession.hpp`.

1. `eos-net-bot` prints first, as host and as joiner, `build <version> <fingerprint in 16 hex digits>`.
2. For the host: `--shuttles` (0 or 1, default 0, as today) and `--experts N` (0 to 3, default 0): the slots after the people are computers already (`netSetup`); the first N of them get the
   level Expert. People and experts together at most 4, else the usage text. The usage text and the comment at the top name both.
3. The host prints at its end `longest settlement <n> ms`: the longest single `HostSession::tick` in which the quarter changed, by `steady_clock`.
4. `windows/build.sh` without a target also builds `eos-net-bot`; its comment says so.
5. By hand with free ports: host with two people and a joiner as before; host with one person, `--experts 3 --shuttles 1`, 8 quarters, alone. Both exit 0, refused 0, differed 0. Give the output.

**Checks:** `net`; `sh -n windows/build.sh`. Do not build on Windows. **Commit:** `checks/net_bot.cpp`, `windows/build.sh`: `eos port: the test player shows its build and plays with computers (P17 T8b)`.

### T9 (sonnet): coming back, missing players, saving

**Reads:** sections 3.5, 3.7, 3.10; `$PORT/net/`; `$PORT/checks/n_session.cpp`; `$PORT/checks/n_rules_of_play.cpp`.

1. **Coming back.** A Hello with a seat's token gets that seat again, a TurnStart (why 3) with its moves and whether it had ended; an older connection of the seat is closed. A stand-in ends. An end
   made before the connection was lost stays. In the lobby of a loaded game a seat is kept for its token until the host releases it; tokens are compared in constant time.
2. **The host decides**: `endFor(seat)`, `standIn(seat)`, `waitFor(seat)`, `release(seat)`, for others only. `endFor` holds for this quarter, `standIn` until the person returns or takes it
   back or the host waits again. A released seat is open for anybody with the code, with its moves of this quarter and its name in the game.
3. **Timer**: 0 is off; at its end every seat that still plays is ended with its moves so far. It starts with each turn and in full after a load.
4. **Save**: `NetSave` (3.10), read as hostile; `HostSession::save()` at any time of a quarter, a constructor from it that opens a lobby with a new code.
4b. (Added after wave 4.) **Goodbye**: `HostSession::close(text)` sends Bye with the text to every guest, then closes their links (3.5). A check: the guest's `closedText()` is that text.
5. `n_return`: a connection lost before, between and after moves and after EndQuarter, back in the same and in a later quarter: the game ends equal to the one without the loss. A stand-in for
   one quarter and for three, then the person again. Timer with a made-up clock. Save after some moves, load, everybody returns, the game ends equal to the one that ran through. Release. A
   second connection with the same token. Changed and shortened save files (as `n_malformed`, 20000 cases).

**Checks:** `net` in both builds. **Commit:** `net/` and the checks: `eos port: rejoin, missing players and network saves (P17 T9)`.

### T10 (sonnet): the program resumes, rejoins, autosaves

**Reads:** sections 3.8, 3.10; `$PORT/net/{HostSession,ClientSession,NetSave}.hpp`; `$PORT/frontend/host/{NetPlay.hpp,NetPlay.cpp,Main.cpp}`; `$PORT/frontend/UiState.cpp` (save, load, quit).

1. Every request of 3.8 works. "Host a saved game" and "Load Game" with an `EOSN` file open its lobby. "Save Game" of the host writes 3.10, also in the rescue save after a lost GPU device.
2. Autosave of the host after every settlement and when it leaves: `network-<game id>.eos` in the preference folder, first to a temporary name, then renamed. A failure shows in the status line.
3. The guest keeps its token per game id in `seats.cfg` (the newest 20) and uses it by itself. A lost connection: the screens stay, "Connection lost. Trying again.", a new attempt every 5 s for 2
   minutes, then the button "Rejoin". The program started again and joined with the address and code has its seat again.
3b. (Added after wave 4.) A leaving host calls `HostSession::close("The host has ended the game.")` after its autosave and keeps polling its links until the Bye is out, at most 2 s; then
   the window may close. The question on leaving says "It is saved.": it must be true then.
4. Extend `n_play`: the guest's object is destroyed and made again in the middle of a quarter; the host's is destroyed after the autosave and hosts the file again; quitting asks as in 3.8.

**Checks:** all 9; the application builds. **Commit:** those files: `eos port: network games resume (P17 T10)`.

### T11 (sonnet): hostile peers

**Reads:** sections 3.2, 3.5, 3.7; `$PORT/net/`; `$PORT/net/socket/`; `$PORT/checks/{n_malformed,n_rules_of_play}.cpp`.

1. Read `HostSession`, `ClientSession`, `NetSave` and the links as an attacker who has the code and a changed client, and as a hostile host. List each input with where it is checked, in
   `$WORK/t11/inputs.md`.
2. `n_hostile`: a scripted peer inside a running game of three: valid messages in wrong phases and orders, all types sent by the wrong side, random changes of recorded sessions (100 sessions,
   fixed seeds), 1001 moves, floods above each limit, 17 connections, silence, wrong codes until the pause, and a hostile host whose TurnStart holds changed states and moves. After each: no
   fault, the other two finish their quarter, and their states are those of the game without the attacker's refused messages.
3. Repair what it finds, each repair with its case in the check.

**Checks:** `net` in both builds. **Commit:** the check and the repairs: `eos port: network games withstand bad peers (P17 T11)`.

### T12 (haiku): Windows and Linux together

**Reads:** `$PORT/README.md` (Build on Windows); the header comment of `$PORT/windows/build.sh` (it has no `--help`: any argument starts a build); `$PORT/checks/net_bot.cpp` (its usage text).

1. Alone on the machine. `$WORK/ram.sh`, then `windows/build.sh`; `run-checks.sh --windows <dir>`: 9 passed.
2. The fingerprint is the same in both builds (the bot prints it).
3. A game of 8 quarters: the bot of WSL hosts, two bots of Windows join at `127.0.0.1` (WSL forwards it) and one of WSL. Then the other way round, the Windows bot as host, joined from WSL at the
   address of `ip route show default`; if the firewall blocks it, report that, change nothing, and play this game with Windows bots only. Compare the `shared` CRC of all players per quarter (`copy` differs by
   seat: gifts and Shuttle loads): no difference, `differences 0`, `refused 0`.
4. The same with one person, `--experts 3 --shuttles 1`. Report the longest time of a settlement.

No commit. A difference between the systems is a stop: report the quarter and both lines.

### T13 (haiku): close

**Reads:** sections 3.6, 3.8; `$PORT/README.md`; `$PORT/PLAYTEST.md` (items 44 to 49, as the model); the facts below the task.

1. `README.md`: directories and layer rules of rule 4 above with greps for `net/`, `net/wire/`, `net/socket/`; the check `net`; a section "Network games": how to host and join, port 24642 TCP and UDP, the
   Windows firewall's question (allow private networks), what a guest's program is not sent (section 3.6), **that nothing is encrypted: whoever is on the path can read the game and the code**, that everybody
   needs the same build, where `network.cfg`, `seats.cfg` and the autosave are.
2. `PLAYTEST.md`: the items of the facts file as numbers from 50 on; correct item 47 (the page no longer offers the technology a second time).
2b. (Added after wave 6.) `UI.md`: one section "Network Game" of at most 40 lines, in the style of its neighbours: the title's button, the Network screen, the host's form, the
   lobby, "Players" and the time left on the tab row, the Players window with the host's buttons, the question on leaving. Texts and places from `$PORT/frontend/screens/` by `grep`, not from memory.
3. Run the greps and all 9 checks. Report the numbers for each exit criterion of the facts file.

**Commit:** the three files: `eos port: network games documented (P17 T13)`.

## 5. Exit criteria

* `windows/build.sh` builds `eos-modern.exe` and all checks; 9 of 9 checks pass on Windows and on Linux.
* `net` passes with the sanitizers; `n_malformed` 300000 samples, `n_hostile` 100 sessions, `ui_hostile_state` 600 cases, no fault.
* `n_session`: host, offline game and every client equal after each of 6 quarters; `refusedAtSettle` 0, `differences` 0.
* `n_return`: every interrupted game ends equal to the uninterrupted one, also through a save.
* Windows and Linux bots play 8 quarters with equal CRC lines in both directions, or the firewall is named as the reason.
* The checksums of the balance gate equal T0's; an offline game changes only by 3.9 and the title's new button.
* The greps of the layer rules print nothing; the whole suite passes.

## 6. Not in this phase

* **The relay**: P18. **Offers** (offer, accept, counter-offer): a later phase, with the types 32-47; the rules are in `2026-12-23-eos-network-play-notes.md`.
* **Encryption**: considered and declined by the user. **Play by turns at different times**: declined.
* **Network games with the original's rules**: there the order of moves matters. **Chat, spectators, moving the host to another player.**
* **Hosting an offline save**: possible later (it has no tokens); a network save can be hosted again by whoever has the file.
* **Finding ports by itself** (UPnP): the relay answers the same need. **The New Game boxes, the look of the screens**: their own efforts.
* **Several guests of one user on one computer** (possible later, the user has not decided): they share `seats.cfg`, so the second to join a game takes the first one's seat; documented in the README. A
  possible answer: a program marks the seat it holds as in use, and a second one there asks for a new seat; it needs care with marks left by a crash.
* **A signed or packed Windows program**: `eos-modern.exe` is copied by hand.
* A changed guest program can still send any legal move and read the state it is sent; 3.6 takes the rest away. The host must be trusted.

## 7. What the user tests (into `PLAYTEST.md` by T13; WSL sits behind NAT, so a real LAN needs two machines)

1. Windows: `eos-modern.exe` starts, an offline game plays, saves and loads as on Linux.
2. One machine: host on Windows, join from WSL or with a second window at `127.0.0.1`, code typed. Allow the firewall's question for private networks.
3. Two people play four quarters: neither sees the other's moves before the quarter ends; both see the same Standings after it.
4. Two machines in one LAN: the game is in the list "Games on this network"; Windows with Linux.
5. End the quarter, take it back, change something, end it again.
6. A guest closes the program in the middle of a quarter and joins again: its moves are there.
7. A guest is away: the host ends the quarter for it; next time a computer plays for it for two quarters, then the person comes back.
8. The timer at 2 minutes. 9. The host saves, everybody quits, the next day the host opens the file and all have their seats.
10. Give a technology; two people give the same person one each: the texts on the Balance Sheet of all three. 11. The host quits: the guests are told.

## Run state (coordinator)

Updated 2026-12-25, after wave 7: **the phase is closed.**

Waves: wave 1: T0, T1, merged at 71dea8e, suite Success!. Wave 2: T2, T3, T4, merged at e198086, the check `model` adapted at 2bf401f (user's answer to
Q1: option a, those three inputs only); suite at 2bf401f: 9 of 9 port checks, Success!; balance gate equal to T0's. Wave 3: T6 and T7 merged at 58e38b4,
T5 at 34fd44e with the user's answer to Q2 (the extra gift without giver and level, see 3.6); suite at 34fd44e: 9 of 9 port checks, Success!.
Wave 4: T8 merged at 7a8f36b, suite: 9 of 9 port checks, Success!. `windows/build.sh` there: 211 s, no error, only the known warning C4805; 9 of 9 checks on
Windows; bot games of 4 quarters Windows-Windows, WSL host with Windows guest, Windows host with WSL guest: `shared` CRC equal, refused 0, differed 0, no firewall block.
Wave 5: T9 and T8b merged at a8177f9, suite there: 9 of 9 port checks, Success!.
Wave 6: T10 and T11 merged at 6cb6595, suite there: 9 of 9 port checks, Success!.
Wave 7: T12 at 67e91d6 (the code of 6cb6595), T13 merged at 7e8cf1a; suite there: 9 of 9 port checks, Success!; balance gate equal to T0's; `net` with both sanitizers at 67e91d6: passed.
Next: nothing in this phase. The user tests `PLAYTEST.md` items 50 to 61 by hand; P18 (the relay) is a new session.

Exit criteria (section 5):

* Windows: `windows/build.sh` 219 s, no error, one warning (C4805, `model/Rng.cpp`); 9 of 9 checks on Windows and on Linux.
* `net` with sanitizers passed; `n_malformed` 300000 samples, `n_hostile` 100 sessions, `ui_hostile_state` 600 cases (506 loaded and played; T4's 512 was before T5 changed the check's random commands): no fault.
* `n_session`: 6 rows, `refusedAtSettle` 0, `differences` 0. `n_return`: 36 games, 216 quarters equal, also through a save.
* 8 quarters, 4 players, fingerprint `ee34d9a2618a40a0` in both builds: hosted in WSL with 2 Windows bots, and hosted on Windows with 1 WSL bot: `shared` equal for all four in all 8 quarters, refused 0,
  differences 0, no firewall block. One person, 3 Experts, Shuttles: longest settlement 125.0 ms (WSL, debug), 30.7 ms (Windows, release), `shared` equal in both.
* Balance gate equal to T0's; the greps of the layer rules print nothing (the README names the one that lists only `checks/ui_*.cpp`); suite Success!.

The user (2026-12-24): go on through all waves without a pause unless their input is needed. After two merged waves the session hands over to a
fresh coordinator; the milestone after wave 4 is information, not a stop.

Memory, the main session's instruction (not a user decision): `ram.sh` before each batch, idle: 30 or more, up to 3 subagents; 24 to 30, at most 2; under
24, nothing new. On 2026-12-25 it said 29.5 idle, so T7 started when T6 and T5 were done (26.5 then).

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | done | - | 8 of 8; replay 13 cases, 212 pairs, 210 match, 55 known, 0 mismatch; verify 99 games PASS; checksums in `$WORK/t0-gate.txt` |
| T1 | merged | 71dea8e | 8 of 8 on Windows, logs equal to Linux; first build 234 s, `eos-modern.exe` 34 MB; no crash guard on Windows; umlaut path compiled, not tried; one warning C4805 in `model/Rng.cpp` |
| T2 | merged | d20c584 | rule in `queries::technologyGift`; two givers for one receiver: 3 cases with shuttles off, 4 on; PLAYTEST: tooltip and Trading text, empty Technology list after a gift, partner gets D 00 at most, "Gifts of last quarter" for giver and receiver, long lines wrap |
| T3 | merged | 0e5c0b0 | 13 messages, 20 moves; 982 forms accepted, 9714 refused; 300000 random samples, 41462 accepted, also in ASan |
| T4 | merged | e198086, 2bf401f | stand-in turns 242 (shuttles off) and 252 (on), 0 failed; hostile states 600: 512 loaded and played, 88 refused; also in ASan. `standIns` does nothing without Rebalanced. It also fixed `Strategist::receive` using `research_` before it was set. `checks/RandomPlay.hpp` copies `randomCommand` of `q_same_time.cpp` |
| T5 | merged | 70589d7, 34fd44e | `ui_seat_view`: 3402 screens equal, 557 gift results hidden, 2 without giver and level. `n_session`: 198 quarters, 18090 moves, `refusedAtSettle` 0, `differences` 0; also in ASan. 27 and not 36 quarters where a mission ends before quarter 6. For T9: the start state is in `controller_`, the restart state in `restart_`, each seat's `moves`; `replaceStart(blob)` may become the load; tokens are drawn, not yet honoured; Leave in a game makes the seat away |
| T6 | merged | 42fc2d1 | 8 connections, 20000 frames each way; `n_socket` 0.7 s, `n_lan` 0.4 s; also in ASan. The 17th connection is closed at once, without a text. Host names in LAN answers are cut to 18 characters; UDP is IPv4 only. Not tried: the Windows half (not compiled), a broadcast to another machine, `[::1]`, a failing name lookup. PLAYTEST: a game appears on a second machine within about 2 s and goes about 6 s after the host quits; the firewall question for TCP and UDP 24642 |
| T7 | merged | 58e38b4 | `ui_setup`: the title's button width is now that of "Network Game", the widest label. "Players" and the time left are on the tab row (no room above at 1024). The Players modal lists people only. `UI.md` not updated (for T13). PLAYTEST: nothing seen on a real display yet: Network screen, lobby form, lobby, top bar, Players, the question on leaving |
| T8 | merged | 7a8f36b | `n_play`: 2 people 80 moves, 3 people 120 moves over 127.0.0.1. `eos-modern` hosted 4 quarters with a bot, by temporary code that is not committed. Not tried: a minimised window, the screens by hand. "It is saved." on leaving is untrue until T10. The host sends no Bye: step 4b of T9, 3b of T10 |
| T8b | merged | a8177f9 | host with a joiner: longest settlement 119.7 ms; one person, three Experts, Shuttles, 8 quarters: 183.9 ms (debug build); refused 0, differed 0. Not built on Windows yet |
| T9 | merged | fb962ca, f07e000 | `n_return`: 36 games, 216 quarters equal to those without the loss; stand-in for one and three quarters equal to the offline game; save 55340 bytes, every shortened form refused, 20000 changed: 845 accepted, no fault; also in ASan. The coordinator's f07e000: a saved game starts also with a released seat (3.8 "for a saved game always"; T9 had refused it). A save does not tell the host's end from the person's own. PLAYTEST: rejoin with moves and "ended" kept; the host's four buttons; timer at zero; a save opens a lobby with a new code |
| T10 | merged | 2222ac8 | "It is saved." is true now (`n_play`, `resume`: the autosave holds the guest's unfinished moves and is hosted again to the same state); a failed autosave shows in the status line, on closing the window on stderr only. `seats.cfg` lines: `gameid token code host`; join tries the entry with the same code, then those of the same host. Added `TcpListener::streams()`. Two guests of one user on one PC share `seats.cfg`: the second takes the first one's seat |
| T11 | merged | 6cb6595 | `n_hostile`: 100 changed sessions, 6000 hostile turns, 6000 changed saves, 130 quarters finished by the others, no fault, also in ASan. One repair: a TurnStart with more than 1000 moves is refused. Not limited: reconnecting renews the frame allowance and can keep the 15 guest places busy; a name in the roster may have 255 characters. Inputs: `$WORK/t11/inputs.md` |
| T12 | done | - | numbers above; logs in `$WORK/t12/`; the build is in `eos-win` |
| T13 | merged | 7e8cf1a | README "Network games", `PLAYTEST.md` 50 to 61, `UI.md` 2.10 |

Worktrees and scratch: `$WORK` = `/home/ubuntu/eos/p17-work`: `launch.sh <n>...` (worktree and prompt; facts = `facts/common.md` + `facts/t<n>.extra.md`),
`merge.sh <n>...`, `wave.sh <name> [gate]` (suite, and the gate against T0; run it detached, then `wait.sh $WORK/<name>-wave.txt`), `run.sh`, `ram.sh`;
`python3 $WORK/dropcache.py /home/ubuntu/eos/{apple2tc,p17-wt,p17-work}` gives the page cache back to Windows (about 2 GB) when `ram.sh` is just under 30.
`runstate.py <file>` replaces this section. The suite worktree is `/home/ubuntu/eos/p17-wt/suite`, already built (`p14-wt/suite` is not used: left as it
was). The Windows copy and build: `/mnt/c/Users/kjage/eos-win`. For `windows/build.sh` set `EOS_SDL3_SRC=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src`. `check-disks.sh` needs bash.
