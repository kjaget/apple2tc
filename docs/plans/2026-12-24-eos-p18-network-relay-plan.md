# P18: network play, part 2: the relay server

Our own relay lets people play without forwarding ports: the host and the guests all connect outwards to a small program on a public machine, and
the guests find the game by its code. P17 (`2026-12-24-eos-p17-network-direct-plan.md`) must be closed first; this plan changes no rule, message
or screen of the game itself.

Decided by the user (2026-12-24): the relay is ours and part of this work; hosting on it needs a relay key, joining needs the game's random code; strict
limits on the size and rate of every message; no encryption. **Whoever is on the path between a player and the relay, or runs the relay, can read the
game, the code and the relay key.** Putting the relay on a public machine is the user's step.

## 0. What shapes this phase

* P17 leaves `net/wire/` (frames, limits, `Link`, `MemoryLink`), `net/socket/` (TCP for Linux and Windows) and sessions that work over any `Link` and use several
  at once. So the relay is two more `Link`s in the program and one server that knows nothing of the game.
* The relay passes frames on unread. It checks only their length and rate, so it serves every version of the game; only the relay's own protocol number must fit.
* A state is 25 to 80 KB for each guest and quarter, a move under 100 bytes: a game of four needs a few hundred KB an hour.
* The host's code is drawn from 31 characters: 887 million codes. With 50 games and 20 wrong codes a minute from an address, guessing takes far longer than a game lasts.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T0 | Baseline after P17: checks, names of `net/`, work folder | haiku | P17 closed | 1, alone |
| T1 | The relay's core: games, codes, keys, limits, in memory | sonnet | T0 | 2 |
| T2 | The links of host and guest to a relay | sonnet | T0 | 2 |
| T3 | The program `eos-relay`, its service file and its manual | haiku | T1 | 3 |
| T4 | The relay in the program: settings, lobby, joining | sonnet | T2 | 3 |
| T5 | Everything together: load, bad peers, restarts, Windows | sonnet | T3, T4 | 4 |
| T6 | Close: README, PLAYTEST, exit counts | haiku | T5 | 5 |

Why these models. T1 and T2 are small but must be right with strangers on the line, and T5 judges what a failure means: sonnet. T3 joins finished parts by a fixed
command line, T0 and T6 run fixed commands: haiku. No opus: nothing here is open.

For the coordinator: scripts, memory rules, suite and balance gate as in section 1 of the P17 plan, with `$WORK` = `/home/ubuntu/eos/p18-work`. At most 3 subagents; a
Visual Studio build never beside another build. T0 compares every name of section 3 with the code P17 left; a name that differs is corrected here before wave 2. Shared in
wave 2: `$PORT/CMakeLists.txt`. Into the facts of T6 go the items of section 7 and
the criteria of section 5 with their numbers. After wave 5 the user puts the relay on a machine (section 7).

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names, never `git add -A`, `git add .` or `git commit -a`. Run
   `git status --short` before committing. Do not push.
2. Change files only under `decoded/eos/port/`. No file there uses a path outside it at build or check time.
3. C++17 that GCC 11 and Visual Studio 2022 both accept; no third-party library; no POSIX call outside `net/socket/`, `relay/Main.cpp` and `frontend/host/`.
   `.clang-format` (`git clang-format` on your staged files only). No `assert(`: checks use `EOS_REQUIRE`.
4. Layers: `net/wire/` includes nothing of the game; `net/` without `net/socket/` has no sockets, files, threads, clocks or random devices (time and random bytes are passed
   in); only `net/socket/` includes system socket headers. `relay/` includes only `net/wire/`, `net/socket/` and the standard library, never the game, ImGui or SDL.
   `frontend/` outside `frontend/host/` includes nothing of `net/`.
5. **Everything read from a connection or a file is hostile.** Check every length, index and count before use; never allocate by an unchecked number; refuse what is not exactly
   as section 3 says. Keys and codes are compared in constant time and never written to a log.
6. Never delete or weaken an assertion. A check that uses chance uses `std::mt19937` with fixed seeds.
7. Read only what your **Reads:** line names, the files you edit, and what `grep` shows of a name you use. Never read `docs/plans/`.
8. Every cmake, ninja, compiler and check command runs as `systemd-run --user --scope -q -p MemoryMax=8G -p MemorySwapMax=0 <command>`, one
   at a time. Configure once: `cmake -G Ninja -S $PORT -B $PORT/build-t -DCMAKE_BUILD_TYPE=Debug -DEOS_BUILD_APP=OFF`, then `ninja -j6 -C
   $PORT/build-t <targets>`, never bare `ninja`. With sanitizers: `build-asan`, `-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -O1"`,
   `ASAN_OPTIONS=detect_leaks=0`. The application, only when your task builds it: `-B $PORT/build-app -DEOS_BUILD_APP=ON
   -DFETCHCONTENT_SOURCE_DIR_SDL3=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src`. Only T5 builds on Windows. Do not commit build folders.
9. Run only the checks your task names: `$PORT/checks/run-checks.sh $PORT/build-t <names>` and `git diff --check`. Never `tests/run-tests.sh`. Do not launch
   subagents. Checks connect only to 127.0.0.1.
10. Stop and report instead of improvising when a choice is not fixed by your task or a format, a file outside your task must change, a named check fails for a
    reason outside your change, or a result is not what the task expects.
11. Paths: `$ROOT` = your worktree; `$PORT=$ROOT/decoded/eos/port`; scratch only in `/home/ubuntu/eos/p18-work/t<n>/` (`$WORK/t<n>`). Report: check lines, numbers asked
    for, and what a person should see for `PLAYTEST.md`.

## 3. Formats

### 3.1 Places and targets

| Place | Target | Holds |
| --- | --- | --- |
| `net/wire/RelayMessages.{hpp,cpp}` | `eos-net-wire` | the messages of 3.2 |
| `net/RelayLink.{hpp,cpp}` | `eos-net` | `RelayHostLink`, `RelayGuestLink`: a `Link` each, made from an inner `Link` |
| `relay/RelayCore.{hpp,cpp}` | `eos-relay-core` (wire only) | games, limits; works on `Link`s, time passed in |
| `relay/Main.cpp` | `eos-relay` (core, socket) | command line, key file, log, signals |
| `relay/README.md`, `relay/eos-relay.service` | - | how to run it |
| `checks/n_relay*.cpp` | `eos-n_relay*` | in the group `net` |

`eos-relay` builds with `-DEOS_BUILD_APP=OFF` and needs neither SDL nor OpenGL, on Linux and Windows.

### 3.2 Relay messages

Frames, integers and `text` as in the game's own messages (u32 length, u8 type, content; little-endian). Relay protocol number 1. Largest frame to the relay: from a guest
1024, from a host 262144 + 16.

| Type | From | Content |
| --- | --- | --- |
| 64 RelayHost | host | `EOSR` (4 bytes), relay protocol (u16), key (text, 16-64), code (text, 6) |
| 65 RelayJoin | guest | `EOSR`, relay protocol (u16), code (text, 6) |
| 66 RelayReady | relay | - ; to a host: the game is open; to a guest: it is connected to the host |
| 67 RelayRefused | relay | text; then the relay closes |
| 68 GuestOpened | relay to host | guest (u16), address (text, without the port) |
| 69 GuestClosed | both, on the host's side | guest (u16); from the host it closes that guest |
| 70 GuestFrame | both, on the host's side | guest (u16), one whole frame of the game (blob, with its own length and type) |

After RelayReady a guest and the relay exchange the game's own frames without a wrapping; the relay wraps them for the host. Ping and Pong (types 5 and 6 of the game's
messages) on the host's own connection are answered by the relay; a guest's are frames of the game and go through. A guest number is not used twice in a game.

Texts of refusals: "Wrong relay key.", "No game with this code.", "This code is in use." (the host draws another by itself, at most 5 times), "The relay is full.", "Too many attempts. Wait
a minute.", "This relay has another version."

### 3.3 Limits of the relay

| Limit | Value |
| --- | --- |
| first message within | 5 s |
| open games | 50 (`--max-games`) |
| guests in a game | 8 connections |
| connections in all / from one address | 500 / 16 |
| wrong codes from one address | 20 in 60 s, then refused for 60 s |
| wrong keys from one address | 5 in 60 s, then refused for 10 minutes |
| from a guest | 50 frames and 16 KB a second, saved up at most 200 frames and 64 KB |
| from a host | 400 frames and 512 KB a second, saved up at most 1000 frames and 4 MB |
| waiting to be sent | 1 MB to a guest, 4 MB to a host; more closes that connection |
| silence | 45 s; the relay sends the host a Ping every 5 s |
| life of a game | 24 hours, or until the host's connection ends |

Who breaks a limit is closed; the rest of the game goes on. When the host's connection ends, its guests are closed. The relay stores nothing but its log.

### 3.4 The program `eos-relay`

`eos-relay --keys FILE [--port 24643] [--bind ADDRESS] [--max-games 50]`, and `--new-key`, which prints a key of 32 characters of the code's alphabet and ends. The key file has one key a
line, 16 to 64 characters; `#` starts a comment; an empty or missing file, or one that others can read (Linux: mode bits 077), is an error at the start. `SIGHUP` reads it again; running games go
on. `SIGTERM` and `SIGINT` close all with a text and end with status 0. The log goes to the standard output, a line per event with the UTC time: start, game opened and closed (number, address,
number of the key's line, duration, bytes), guest in and out, refusals with their reason, and once an hour the counts. At most 20 lines a second from refusals. Never a key, a code or a
player's name.

`eos-relay.service`: systemd, `User=eos-relay` (a system user without a login), the keys in `/etc/eos-relay/keys`, owned by it with mode 0600,
`ExecReload=/bin/kill -HUP $MAINPID`, `NoNewPrivileges`, `ProtectSystem=strict`, `ProtectHome`, `PrivateTmp`, `RestrictAddressFamilies=AF_INET
AF_INET6`, `MemoryMax=256M`, `Restart=on-failure`. Not `LoadCredential`: it copies the file at the start, so a reload would not see a changed key.

### 3.5 The relay in the program

* `network.cfg` gets `relay=` (name or name:port, default port 24643) and `relaykey=`. It is plain text, and the screen says so.
* **Hosting.** The form gets a box "Also through a relay" with "Relay" and "Relay key". The lobby is open on the LAN and on the relay at once, with **one code**. The lines of `reach` tell the relay's
  state: "Relay relay.example.org: open", "... connecting", "... Wrong relay key." A lost connection to the relay is tried again every 5 s with the same code; the game goes on.
* **Joining.** Under "Join" a choice "Address" or "Relay"; for the relay its name and the code. No key.
* Everything after that is as over a direct connection, also coming back with the token. A guest of the relay loses its connection when the host's to the relay ends, and tries again as usual.
* Beside the relay's fields: "Messages, code and key are not encrypted. The relay can read them."

## 4. Tasks

### T0 (haiku): baseline

**Reads:** sections 3.1, 3.2, 3.5; `$PORT/README.md` (Checks, Network games).

1. Build all `eos-*` targets; run all 9 checks; keep the lines in `$WORK/t0/checks.txt`. The balance gate's checksums into `$WORK/t0-gate.txt`.
2. List the public names of `net/wire/*.hpp`, `net/socket/*.hpp` and `frontend/host/NetPlay.hpp` (one line each) in `$WORK/t0/names.txt`, and which names of section 3 already exist there or
   differ. Nothing is committed.

### T1 (sonnet): the relay's core

**Reads:** sections 3.1, 3.2, 3.3; `$PORT/net/wire/`; `$PORT/checks/n_malformed.cpp`.

1. `RelayMessages`, with the property of `n_malformed`: what is accepted encodes to the same bytes. Add its samples to that check.
2. `RelayCore`: `RelayCore(keys, limits)`, `tick(nowMs)` over a listening `Link`, `setKeys`, `closeAll(text)`, and a list of events for the log (no key, no code in them).
3. `n_relay`, in memory with a made-up clock: two games side by side, three guests each, frames whole and in order both ways, none to the wrong game; every line of 3.3 at its value and one above; a
   slow guest is closed and the others go on; the host leaves; a code twice; a key removed while its game runs; random bytes and recorded sessions with random changes (100000 frames, fixed seeds)
   on the host's and the guest's side.

**Checks:** `net` in both builds. **Commit:** `net/wire/`, `relay/RelayCore.*`, CMake files, checks: `eos port: the relay's core (P18 T1)`.

### T2 (sonnet): the links to a relay

**Reads:** sections 3.1, 3.2, 3.5; `$PORT/net/wire/`; `$PORT/net/HostSession.hpp`; `$PORT/net/ClientSession.hpp`; `$PORT/checks/n_session.cpp`. If `RelayMessages` is not in your branch, write it by 3.2; T1's
version wins at the merge.

1. `RelayHostLink`: made from a function that opens an inner `Link`, the key and the code; each GuestOpened is a `kOpened` with its address, each GuestFrame a `kFrame`; `close(id)` sends GuestClosed;
   a state with its text for the lobby; opens again every 5 s after a loss, not after "Wrong relay key.". For "This code is in use." it reports it, and the session draws a new code while no
   guest has joined.
2. `RelayGuestLink`: RelayJoin first; `kOpened` only after RelayReady; then frames as they are.
3. `n_relay_link`: a scripted relay in memory: whole games of three through both links and a game with one direct and two relay guests, equal to the offline game as in `n_session`; the relay disappears and comes
   back; each refusal; a relay that sends wrong guest numbers, frames before RelayReady and frames above the limit.

**Checks:** `net` in both builds. **Commit:** `net/RelayLink.*`, the check and what `HostSession` needs for a new code: `eos port: links to a relay (P18 T2)`.

### T3 (haiku): the program eos-relay

**Reads:** sections 3.1, 3.3, 3.4; `$PORT/relay/RelayCore.hpp`; `$PORT/net/socket/*.hpp`; `$PORT/CMakeLists.txt`.

1. `relay/Main.cpp` and the service file of 3.4.
2. `relay/README.md`, for a person who has a rented Linux machine: build there (`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DEOS_BUILD_APP=OFF`, `cmake --build build --target eos-relay -j2`) or copy the program;
   `eos-relay --new-key`; the key file and its mode; installing the service; opening TCP 24643 in the firewall; how to read the log; how to give and take away a key; updating; what the relay
   can see, and that nothing is encrypted.
3. `checks/relay_program.sh BUILD`, called by the group `net`: starts it on 127.0.0.1 with a free port, tests the key file's errors, `--new-key`, `SIGHUP`, `SIGTERM` (status 0), and that the log holds neither key nor
   code. Always ends the processes it started, by their ids. `run-checks.sh --windows` leaves it out and says so.

**Checks:** `net`. `ldd` of `eos-relay` names no SDL and no OpenGL. **Commit:** `relay/`, the check, CMake files, `run-checks.sh`: `eos port: the relay program (P18 T3)`.

### T4 (sonnet): the relay in the program

**Reads:** sections 3.4, 3.5; `$PORT/frontend/NetView.hpp`; `$PORT/frontend/host/NetPlay.{hpp,cpp}`; the screens of the network menu and the lobby in `$PORT/frontend/screens/`; `$PORT/net/RelayLink.hpp`; `$PORT/checks/ui_network.cpp`;
`$PORT/checks/n_play.cpp`.

1. The fields, texts and settings of 3.5. The key is shown as dots.
2. `NetPlay` opens the relay link beside the TCP listener and gives both to the session. "Rejoin" and the attempts after a loss use the way the guest came in.
3. `ui_network`: the new fields and lines, host and guest. `n_play`: with a `RelayCore` on 127.0.0.1: one direct and one relay guest, 4 quarters, the relay ended and started again in a quarter.

**Checks:** `ui`, `net`; the application builds. **Commit:** those files: `eos port: host and join through a relay (P18 T4)`.

### T5 (sonnet): everything together

**Reads:** sections 3.3, 3.4; `$PORT/relay/README.md`; `$PORT/checks/net_bot.cpp`; `$PORT/windows/build.sh --help`.

1. `eos-net-bot` gets `--relay ADDRESS` and, for the host, `--key KEY`; add `eos-net-load` (a check program, not in a group): N games of a host and 3 guests that send frames of the sizes of real play.
2. With the program `eos-relay` on 127.0.0.1: 50 games for 5 minutes at ten times the traffic of a real game. Report the processor time and the largest memory (the service's limit is 256 MB); no frame lost. Beside them: a flood
   of wrong codes, 600 connections that say nothing, a host that sends the largest frames without pause. The 50 games go on.
3. Alone on the machine: `windows/build.sh` (all checks, `eos-relay` too), 9 of 9 with the note of T3. Bots of WSL and of Windows play 8 quarters through a relay in WSL: equal CRC lines, `differences 0`.
4. Kill the relay in a quarter and start it again: the same game goes on without a move lost.
5. Repair what this finds, each with a case in a check.

**Checks:** `net` in both builds. **Commit:** the bot, the load program, repairs: `eos port: the relay under load (P18 T5)`.

### T6 (haiku): close

**Reads:** `$PORT/README.md`; `$PORT/relay/README.md`; `$PORT/PLAYTEST.md` (the network items); the reports in the facts.

1. `README.md`: `relay/` in the directories, layer rules and greps; "Network games": the way through a relay and what it can read; a pointer to `relay/README.md`.
2. `PLAYTEST.md`: the items of section 7 as given in the facts file, with the next free numbers.
3. All 9 checks; the numbers of section 5 into the report.

**Commit:** both files: `eos port: the relay documented (P18 T6)`.

## 5. Exit criteria

* 9 of 9 checks on Linux and Windows; `net` also with the sanitizers; `n_relay` 100000 changed frames without a fault.
* A game over the relay ends equal to the same game offline; mixed direct and relay guests too.
* 50 games at ten times the real traffic under 256 MB, no frame lost, while the attacks of T5 run.
* Neither a key nor a code in the log (searched by the check).
* `eos-relay` builds without SDL and OpenGL; every line of 3.3 has a case in `n_relay`.

## 6. Not in this phase

* **Encryption** (declined by the user): anybody on the path can read and in principle change the messages. If that ever matters, a tunnel (for example a VPN between the players) works without a change here.
* **Putting the relay on a public machine, a domain name, payment**: the user's step. **Accounts, a public list of games, statistics.**
* **A relay that keeps games while the host is away**: the host plays the computers and holds the save.
* **Offers between players**: the next phase for network play; it needs only the host and the clients, not the relay.
* **Direct connections made through the relay** (hole punching): the traffic is too small to matter.

## 7. What the user does and tests (into `PLAYTEST.md` by T6)

1. Follow `relay/README.md` on a public machine; the log says that it started.
2. Host with the relay's name and key; a friend elsewhere joins with the code and no key. Play four quarters.
3. One guest in the LAN and one through the relay in the same game. 4. A wrong key and a wrong code: clear texts.
5. `systemctl restart eos-relay` in the middle of a quarter: both sides come back by themselves and no move is lost.
6. A guest pulls the network cable for a minute. 7. The host quits; the next day the saved game is hosted again over the relay with a new code.
8. Take a key out of the file, `systemctl reload eos-relay`: hosting with it is refused.

## Run state (coordinator)

Not started.
