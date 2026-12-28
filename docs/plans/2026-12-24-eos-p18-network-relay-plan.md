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
| T5 | Everything together: load, bad peers, restarts | sonnet | T3, T4 | 4 |
| T5b | (split from T5 after wave 3) Windows, and games between Windows and WSL through a relay | sonnet | T5 | 4, after T5, alone on the machine |
| T5c | (added after the review of 2026-12-27) A full relay lets players in during a flood | sonnet | T5b | 5 |
| T5d | (added after the review of 2026-12-27) The relay is called `owi-relay` | haiku | T5c | 6, after T5c |
| T5e | (added after the phase was closed; Q3, answered 2026-12-27) Connections that their other side leaves open keep nobody out | sonnet | T6 | 9 |
| T5f | (added after the phase was closed; Q4, answered 2026-12-28) The relay raises its own limit of open files | sonnet | T5e | 10 |
| T6 | Close: README, PLAYTEST, exit counts | haiku | T5d | 7 |

Why these models. T1 and T2 are small but must be right with strangers on the line, and T5 judges what a failure means: sonnet. T3 joins finished parts by a fixed
command line, T0, T5d and T6 run fixed commands: haiku. No opus: nothing here is open.

For the coordinator: scripts, memory rules, suite and balance gate as in section 1 of the P17 plan, with `$WORK` = `/home/ubuntu/eos/p18-work`. At most 3 subagents; a
Visual Studio build never beside another build. T0 compared section 3 with the code at b2799bf (2026-12-27) and corrected it: the targets are `owi-*` now; 3.6, the IPv6 rule in 3.3, rule 12 and the steps marked "added by T0" are new. Shared in
wave 2: `$PORT/CMakeLists.txt`. Into the facts of T6 go the items of section 7 and
the criteria of section 5 with their numbers. After T6 the user puts the relay on a machine (section 7).

The name: the relay was called `eos-relay` until T5d. The user decided on 2026-12-27 that it is `owi-relay`, like the game's program; it was installed nowhere, so the old name has no alias. T3, T5, T5b and T5c
were written and done under the old name.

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
   -DFETCHCONTENT_SOURCE_DIR_SDL3=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src`. Only T5b builds on Windows. Do not commit build folders.
9. Run only the checks your task names: `$PORT/checks/run-checks.sh $PORT/build-t <names>` and `git diff --check`. Never `tests/run-tests.sh`. Do not launch
   subagents. Checks connect only to 127.0.0.0/8.
10. Stop and report instead of improvising when a choice is not fixed by your task or a format, a file outside your task must change, a named check fails for a
    reason outside your change, or a result is not what the task expects.
11. Paths: `$ROOT` = your worktree; `$PORT=$ROOT/decoded/eos/port`; scratch only in `/home/ubuntu/eos/p18-work/t<n>/` (`$WORK/t<n>`). Report: check lines, numbers asked
    for, and what a person should see for `PLAYTEST.md`.
12. (Added by T0.) Programs of different builds play together while `kProtocol` in `net/Messages.hpp` is the same: do not change that number, the game's messages or its moves; `n_compatible`
    must pass as it is. Texts for players and readers: American spelling, no em dashes. No name, address or other detail of a person in code, texts or logs.

## 3. Formats

### 3.1 Places and targets

| Place | Target | Holds |
| --- | --- | --- |
| `net/wire/RelayMessages.{hpp,cpp}` | `owi-net-wire` | the messages of 3.2 |
| `net/RelayLink.{hpp,cpp}` | `owi-net` | `RelayHostLink`, `RelayGuestLink`: a `Link` each, made from an inner `Link` |
| `relay/RelayCore.{hpp,cpp}` | `owi-relay-core` (links `owi-net-wire` only) | games, limits; works on `Link`s, time passed in |
| `relay/Main.cpp` | `owi-relay` (links `owi-relay-core`, `owi-net-socket`) | command line, key file, log, signals |
| `relay/README.md`, `relay/owi-relay.service` | - | how to run it |
| `checks/n_relay*.cpp` | `owi-n_relay*` (made by the glob in `checks/CMakeLists.txt`) | in the group `net` |

`owi-relay` builds with `-DEOS_BUILD_APP=OFF` and needs neither SDL nor OpenGL, on Linux and Windows.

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
messages, content u32) on the host's own connection are between the relay and the host's link, each answers the other's Ping with a Pong; a guest's are frames of the game and go through. A guest number is not used twice in a game.

Texts of refusals: "Wrong relay key.", "No game with this code.", "This code is in use." (the host draws another by itself, at most 5 times), "The relay is full.", "Too many attempts. Try
again later." (changed after wave 2: a wrong key is refused for 10 minutes, not one), "This relay has another version."

### 3.3 Limits of the relay

| Limit | Value |
| --- | --- |
| first message within | 5 s |
| open games | 50 (`--max-games`) |
| guests in a game | 8 connections |
| connections in all / from one address | 500 / 16; an IPv6 address counts by its first 64 bits, here and in the two lines below. When all 500 are taken, a new one takes the place of the oldest that has not yet sent its first message (T5c) |
| wrong codes from one address | 20 in 60 s, then refused for 60 s |
| wrong keys from one address | 5 in 60 s, then refused for 10 minutes |
| from a guest | 50 frames and 16 KB a second, saved up at most 200 frames and 64 KB |
| from a host | 400 frames and 512 KB a second, saved up at most 1000 frames and 4 MB |
| waiting to be sent | 1 MB to a guest, 4 MB to a host; more closes that connection |
| silence | 45 s; the relay sends the host a Ping every 5 s |
| life of a game | 24 hours, or until the host's connection ends |

Who breaks a limit is closed; the rest of the game goes on. When the host's connection ends, its guests are closed. The relay stores nothing but its log.

### 3.4 The program `owi-relay`

`owi-relay --keys FILE [--port 24643] [--bind ADDRESS] [--max-games 50]` (port 0: a free one; the log's start line names the port), and `--new-key`, which prints a key of 32 characters of the code's alphabet and ends. The key file has one key a
line, 16 to 64 characters; `#` starts a comment; an empty or missing file, or one that others can read (Linux: mode bits 077), is an error at the start. `SIGHUP` reads it again; running games go
on. `SIGTERM` and `SIGINT` close all with a text and end with status 0. The log goes to the standard output, a line per event with the UTC time: start, game opened and closed (number, address,
number of the key's line, duration, bytes), guest in and out, refusals with their reason, and once an hour the counts. At most 20 lines a second from refusals. Never a key, a code or a
player's name.

(Added with T5f.) At the start, except on Windows, it raises its own soft limit of open files to what its connections can need: every stream the listener may keep, twice (500 + 200), and 16 of its own, so 1416. It goes as far
as the hard limit allows, needs no rights for it and never lowers a limit that is higher. When it may open fewer, it starts anyway, and one line of the log says how many it may open, how many it wants and what to do.

`owi-relay.service`: systemd, `User=owi-relay` (a system user without a login), the keys in `/etc/owi-relay/keys`, owned by it with mode 0600,
`ExecReload=/bin/kill -HUP $MAINPID`, `NoNewPrivileges`, `ProtectSystem=strict`, `ProtectHome`, `PrivateTmp`, `RestrictAddressFamilies=AF_INET
AF_INET6`, `MemoryMax=256M`, `Restart=on-failure`. Not `LoadCredential`: it copies the file at the start, so a reload would not see a changed key.

### 3.5 The relay in the program

* `network.cfg` (now `name=`, `address=`, `timer=`) gets `relay=` (name or name:port, default port 24643) and `relaykey=`. It is plain text, and the screen says so.
* **Hosting.** The Network screen gets, at "Host a new game" and "Host a saved game", a box "Also through a relay" with "Relay" and "Relay key" (settled after wave 2: there and not on the New Game
  form, because a saved game is hosted without that form). It starts ticked when `network.cfg` holds a key. The lobby is open on the LAN and on the relay at once, with **one code**. The lines of `reach` tell the relay's
  state: "Relay relay.example.org: open", "... connecting", "... Wrong relay key." A lost connection to the relay is tried again every 5 s with the same code; the game goes on.
* **Joining.** Under "Join" a choice "Address" or "Relay"; for the relay its name and the code. No key. The relay's name is one setting, shown at both places.
* Everything after that is as over a direct connection, also coming back with the token, or from another machine with the code and the name. (After
  wave 3: a guest of a relay sends only the tokens saved under the same code, since the relay's name does not say who hosts, and a stranger's host should not see the tokens of other games. For a saved
  game with a new code the seat comes back by the name.) A guest of the relay loses its connection when the host's to the relay ends, and tries
  again for 2 minutes as usual, but every 10 s and not every 5 (added after wave 2): each attempt while the host is away is a wrong code for the relay, and three guests behind one address must stay under 20 a
  minute. "No game with this code." ends a first attempt to join with that text, and does not end the attempts after a loss.
* Beside the relay's fields: "Messages, code and key are not encrypted. The relay can read them."

### 3.6 What `net/` gets for the relay (added by T0)

P17's links hold one fixed limit for all connections and have no clock. The relay needs (T1 makes 1 to 4, T2 makes 5 and 6):

1. `Link::setLimits(ConnId, std::uint32_t receiveFrame, std::size_t outbound)`: virtual, does nothing by default. `MemoryLink` and `TcpListener` follow it: from then on a frame with
   a larger `n`, or more than `outbound` bytes waiting, closes that connection. `FrameSplitter` gets a changeable limit for it. A new connection starts with the listener's own limits.
2. `TcpListener` gets a second constructor with `ListenOptions`: address to listen on (empty: every address), port, receive limit, connections at a time, outbound bytes. The first
   constructor and what it does stay as they are (16 connections, 2 MB). A listener holds at most twice its connections in all, counting those it has closed and whose other side has not ended yet (10 s at
   most); at that bound the oldest of these makes room for a new connection (T5e). The relay listens with a receive limit of 1024 and 1 MB outbound; only an accepted host gets 262144 + 16 and 4 MB,
   so that a stranger cannot make it hold much.
3. `TcpConnection` can be given the address it connects from (`sock::connectTcp` binds it first), so that a check on one machine looks like many: 127.0.1.1, 127.0.1.2 and so on.
4. `TokenBucket::take` can take several tokens at once (bytes).
5. `RelayHostLink` and `RelayGuestLink` get the time by `setTime(nowMs)`, called by the owner before the session's tick. What opens the inner `Link` also gives a function for that link's error text
   (`TcpConnection::error()` is not part of `Link`). Both have a text for the player. No answer from the relay within 10 s closes the attempt; 45 s without a frame from the relay is a loss for the
   host's link. Its `ConnId`s are never used twice, also after the relay was lost and the guests' numbers begin again; at a loss every guest is reported closed.
6. `HostSession::newCode()`: draws another code in the lobby while no guest has joined; false otherwise. `RelayHostLink` takes the new code and opens again at once. The program joins the two (T4).

## 4. Tasks

### T0 (haiku): baseline

**Reads:** sections 3.1, 3.2, 3.5; `$PORT/README.md` (Checks, Network games).

1. Build all `owi-*` targets; run all 9 checks; keep the lines in `$WORK/t0/checks.txt`. The balance gate's checksums into `$WORK/t0-gate.txt`.
2. List the public names of `net/wire/*.hpp`, `net/socket/*.hpp` and `frontend/host/NetPlay.hpp` (one line each) in `$WORK/t0/names.txt`, and which names of section 3 already exist there or
   differ. Nothing is committed.

### T1 (sonnet): the relay's core

**Reads:** sections 3.1, 3.2, 3.3, 3.6; `$PORT/net/wire/`; `$PORT/net/socket/{TcpLink,Socket}.{hpp,cpp}`; `$PORT/checks/n_malformed.cpp`; `$PORT/checks/n_socket.cpp`.

0. (Added by T0.) Items 1 to 4 of 3.6, with cases in `n_socket` (both links' limits changed on an open connection, 17 and more connections with `ListenOptions`, an address to
   listen on, two addresses to connect from).
1. `RelayMessages`, with the property of `n_malformed`: what is accepted encodes to the same bytes. Add its samples to that check.
2. `RelayCore`: `RelayCore(keys, limits)`, `tick(nowMs)` over a listening `Link`, `setKeys`, `closeAll(text)`, and a list of events for the log (no key, no code in them).
3. `n_relay`, in memory with a made-up clock: two games side by side, three guests each, frames whole and in order both ways, none to the wrong game; every line of 3.3 at its value and one above; a
   slow guest is closed and the others go on; the host leaves; a code twice; a key removed while its game runs; random bytes and recorded sessions with random changes (100000 frames, fixed seeds)
   on the host's and the guest's side.

**Checks:** `net` in both builds. **Commit:** `net/wire/`, `net/socket/`, `relay/RelayCore.*`, CMake files, checks: `eos port: the relay's core (P18 T1)`.

### T2 (sonnet): the links to a relay

**Reads:** sections 3.1, 3.2, 3.5, 3.6; `$PORT/net/wire/`; `$PORT/net/HostSession.hpp`; `$PORT/net/ClientSession.hpp`; `$PORT/checks/n_session.cpp`. If `RelayMessages` is not in your branch, write it by 3.2; T1's
version wins at the merge.

1. `RelayHostLink`: made from a function that opens an inner `Link`, the key and the code; each GuestOpened is a `kOpened` with its address, each GuestFrame a `kFrame`; `close(id)` sends GuestClosed;
   a state with its text for the lobby; opens again every 5 s after a loss, not after "Wrong relay key.". For "This code is in use." it reports it and takes a new code (3.6, items 5 and 6); without a new
   one it tries the same code again every 5 s.
2. `RelayGuestLink`: RelayJoin first; `kOpened` only after RelayReady; then frames as they are.
3. `n_relay_link`: a scripted relay in memory: whole games of three through both links and a game with one direct and two relay guests, equal to the offline game as in `n_session`; the relay disappears and comes
   back; each refusal; a relay that sends wrong guest numbers, frames before RelayReady and frames above the limit.

**Checks:** `net` in both builds. **Commit:** `net/RelayLink.*`, the check and what `HostSession` needs for a new code: `eos port: links to a relay (P18 T2)`.

### T3 (haiku): the program eos-relay

**Reads:** sections 3.1, 3.2, 3.3, 3.4, 3.6; `$PORT/relay/RelayCore.{hpp,cpp}`; `$PORT/checks/n_relay.cpp`; `$PORT/net/socket/*.hpp`; `$PORT/CMakeLists.txt`.

0. (Added after wave 2.) `RelayEvent` has no key and no bytes, which the log of 3.4 needs: add `key` (index in the list given to the core, for `kGameOpened`) and `bytes` (all frames of the game taken in from
   the host and its guests, for `kGameClosed`), with cases in `n_relay`. Change the text "Too many attempts. Wait a minute." of the relay to that of 3.2 (`relay/`, `net/RelayLink.hpp`, `n_relay*`; not the
   host's own "Too many wrong codes. Wait a minute.").
1. `relay/Main.cpp` and the service file of 3.4. Details: the time given to the core is `steady_clock` in ms; between ticks it sleeps 5 ms; every log line is flushed at once. `kConnected` is not logged; a `kClosed`
   without a game counts as a refusal for the 20 lines a second, and lines left out are counted in a later line. A key file that is wrong at `SIGHUP` leaves the old keys in force and gives a line. Lines of the
   key file: spaces and a carriage return at the ends are taken off; the log's key number is the line's number in the file. A wrong command line ends with status 2, any other failure at the start with 1.
2. `relay/README.md`, for a person who has a rented Linux machine: build there (`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DEOS_BUILD_APP=OFF`, `cmake --build build --target eos-relay -j2`) or copy the program;
   `eos-relay --new-key`; the key file and its mode; installing the service; opening TCP 24643 in the firewall; how to read the log; how to give and take away a key; updating; what the relay
   can see, and that nothing is encrypted.
3. `checks/relay_program.sh BUILD`, called by the group `net`: starts it on 127.0.0.1 with a free port, tests the key file's errors, `--new-key`, `SIGHUP`, `SIGTERM` (status 0), and that the log holds neither key nor
   code. Always ends the processes it started, by their ids. `run-checks.sh --windows` leaves it out and says so.

**Checks:** `net`. `ldd` of `eos-relay` names no SDL and no OpenGL. **Commit:** `relay/`, `net/RelayLink.hpp` (the text), the checks, CMake files, `run-checks.sh`: `eos port: the relay program (P18 T3)`.

### T4 (sonnet): the relay in the program

**Reads:** sections 3.4, 3.5, 3.6; `$PORT/frontend/NetView.hpp`; `$PORT/frontend/host/NetPlay.{hpp,cpp}`; the screens of the network menu and the lobby in `$PORT/frontend/screens/`; `$PORT/net/RelayLink.hpp`; `$PORT/checks/ui_network.cpp`;
`$PORT/checks/n_play.cpp`; `$PORT/README.md` (Network games).

1. The fields, texts and settings of 3.5. The key is shown as dots. It must look right in both looks and at 1024 by 768: pictures with `owi-shot` (its pages are in `checks/demo/Pages.cpp`; add the relay's
   fields to the network pages there) into `$WORK/t4/`, and look at them.
2. `NetPlay` opens the relay link beside the TCP listener and gives both to the session. "Rejoin" and the attempts after a loss use the way the guest came in.
3. `ui_network`: the new fields and lines, host and guest. `n_play`: with a `RelayCore` on 127.0.0.1: one direct and one relay guest, 4 quarters, the relay ended and started again in a quarter.

**Checks:** `ui`, `net`; the application builds. **Commit:** those files: `eos port: host and join through a relay (P18 T4)`.

### T5 (sonnet): everything together

**Reads:** sections 3.3, 3.4, 3.6; `$PORT/relay/README.md`; `$PORT/checks/net_bot.cpp`; `$PORT/windows/build.sh` (read it, do not run it).

0. (Added after wave 3.) The Network screen: under the host's "Relay key", say also that the key is kept in a file as plain text (3.5); while the relay's box is ticked, leave out the old line "Messages and codes
   are not encrypted." at the bottom of the same column. Pictures of the page in both looks at 1024 by 768 (`owi-shot`, page "network-relay" of `checks/demo/Pages.cpp`) into `$WORK/t5/`; look at them; `ui` passes.
1. `owi-net-bot` gets `--relay ADDRESS` and, for the host, `--key KEY`; add `owi-net-load` (a check program, not in a group): N games of a host and 3 guests that send frames of the sizes of real play,
   each game from its own address (3.6, item 3), since one address may have 16 connections only.
2. With the program `eos-relay` on 127.0.0.1: 50 games for 5 minutes at ten times the traffic of a real game. Report the processor time and the largest memory (the service's limit is 256 MB); no frame lost. Beside them: a flood
   of wrong codes, 600 connections that say nothing, a host that sends the largest frames without pause. The 50 games go on.
3. Kill the relay in a quarter and start it again: the same game goes on without a move lost. Then: a game through the relay is saved and hosted again the next day (a new `NetPlay`, a new code), and the guest,
   through the relay, has its seat by its name (`n_play`).
4. Repair what this finds, each with a case in a check.

**Checks:** `net` in both builds, `ui`. **Commit:** the bot, the load program, `frontend/screens/Network.cpp` with its check, repairs: `eos port: the relay under load (P18 T5)`.

### T5b (sonnet): Windows

**Reads:** sections 3.1, 3.4; `$PORT/windows/build.sh`; `$PORT/checks/net_bot.cpp` (its usage text).

1. `windows/build.sh`: `eos-relay` among its default targets. (Added after T5.) `--help` prints its usage and does nothing else; another unknown option is an error, before anything is copied. Run it, alone on the machine: no error, no new warning. MSVC has never seen `relay/`, `net/RelayLink.*`, the new part of `net/socket/`, the new checks.
2. All 9 checks on Windows (`checks/run-checks.sh --windows`), 9 of 9 with the note about `relay_program.sh`.
3. Bots of WSL and of Windows play 8 quarters through `eos-relay` in WSL, once hosted in WSL and once on Windows: the CRC lines of what all see alike equal, `differences 0`. Then `eos-relay.exe` on Windows with a
   host and a guest, 2 quarters; it stops by itself or by its process id, and opens no window.
4. Repair what this finds, each with a case in a check; `net` on Linux again after a repair.

**Checks:** as above. **Commit:** `windows/build.sh`, repairs: `eos port: the relay on Windows (P18 T5b)`.

### T5c (sonnet): a full relay lets players in

(Added after the review of 2026-12-27; the user chose this.)

**Reads:** sections 3.2, 3.3, 3.6; `$PORT/relay/RelayCore.{hpp,cpp}`; `$PORT/checks/n_relay.cpp`; `$PORT/checks/net_load.cpp`; `$PORT/net/socket/TcpLink.{hpp,cpp}` (read it, do not change it).

T5 found: strangers from about 19 addresses can hold all 500 connections, and then everybody else reads "The relay is full.", also hosts, guests and players who come back.

1. `RelayCore::opened`: when `limits_.connections` are taken, close the oldest connection whose role is still `kNew` and take the new one, instead of refusing the new one. Oldest: the smallest `opened`, then the smallest
   id. The closed one gets the text "The relay is full." (`refuse`). The limit for each address comes first and stays as it is: a connection over it is refused, and nobody is closed for it. A connection
   that belongs to a game is never closed for this; when every connection belongs to a game, the new one is refused with the same text. No new message, text, limit or option. Correct the comments that say otherwise
   (`RelayCore.hpp`, `Main.cpp`, the service file) and the line about 500 connections in `relay/README.md`, section 9.
2. `n_relay`, with small limits where that is clearer:
   a) 500 silent connections: the 501st stays, the first one reads the text and is closed, 500 are left. This replaces the old case in which the 501st was refused; no other assertion changes.
   b) The relay is full of silent strangers: a new host opens a game, a guest joins it, the guest's connection ends and it joins again, the host's connection ends and it opens a game with the same code again. The strangers fill up every free place before each step.
   c) Every connection belongs to a game: the new one reads the text, nobody is closed, a frame still goes both ways in each game. With one stranger among them, younger than all others, it is the stranger who goes.
   d) A connection over the limit of its address is refused in a full relay, and nobody is closed for it.
   e) The order: strangers of different age go oldest first; one that hosts or joins meanwhile is left out.
3. `owi-net-load`: `--newcomers N`: N players, each from an address of its own, who again and again open a game with the key, let a guest join it, end the guest's connection and join again, end the host's connection
   and open the game again with the same code. For each of the four steps: how often, how often at the first try, the texts of refusals, the longest time until in. `--hold N`: N new connections a second that say
   nothing and leave their end open for 12 s, also after the relay has closed its own.
4. Measure with a release build, 60 s each, nothing else running, `--max-games 60`: 50 games with `--wrong-codes 100 --silent 600 --largest --newcomers 4` against the relay of T5 (the facts name the program) and against the new one. The
   share of "The relay is full." among the answered wrong codes (T5: 91 %), the four steps, the frames of the 50 games (none lost), processor time, memory, open files. Then `--hold 40` and `--hold 200` with
   `--newcomers 4` and no games, against both. `TcpListener` keeps a closed connection up to 10 s while the other side leaves it open, and takes at most twice its connections in all: `--hold 200` probably shuts the newcomers out
   again. Do not repair that: report the numbers, and what the smallest repair would be.

**Checks:** `net` in Debug and with the sanitizers; `relay_program.sh` is part of it. **Commit:** `relay/`, `checks/n_relay.cpp`, `checks/net_load.cpp`: `eos port: a full relay lets players in (P18 T5c)`.

### T5d (haiku): the relay's name

(Added after the review of 2026-12-27; the user chose this.)

**Reads:** sections 3.1, 3.4.

1. `git mv relay/eos-relay.service relay/owi-relay.service`; then `eos-relay` becomes `owi-relay` in every file under `$PORT` (`git grep -l eos-relay -- $PORT`): the program, the target `owi-relay-core`, the service, its user and group,
   `/etc/owi-relay/keys`, `/usr/local/bin/owi-relay`, the usage and log texts, the checks, `windows/build.sh`, the manual, `README.md`. The service's `Description=` becomes "owi-relay, the relay of network play". No alias for the
   old name. Nothing else that begins with `eos` changes (`eos::`, `EOS_`, `*.eos`, the folder `decoded/eos`, the clone's folder `eos` in the manual).
2. Wrap again what the new name pushes over the width of its file (both names have nine letters, so probably nothing). Read the changed lines of `relay/README.md` once: every command must still fit the service file.
3. `NAMES.md`, the table "The game itself": a line under "Program": "Relay program, its service, user and folder | `owi-relay` | `relay/`, `CMakeLists.txt`, `windows/build.sh`".
4. In `README.md` change only the line with the name; `PLAYTEST.md`, `UI.md` and `manual/` have no such line and stay as they are.

**Checks:** a new build folder, so that nothing old is left in it: configure, then `owi-relay`, `owi-relay-core`, `owi-net-bot`, `owi-net-load`, `owi-n_relay`, `owi-n_relay_link`, `owi-n_play` build; `net`; `systemd-analyze verify` of the service
file, whose only complaint may be the missing program; `git grep -i 'eos[-_ ]relay' -- $PORT` finds nothing. **Commit:** the changed files: `eos port: the relay is called owi-relay (P18 T5d)`.

### T5e (sonnet): connections that the other side leaves open keep nobody out

(Added after the phase was closed; the user chose this on 2026-12-27.)

**Reads:** sections 3.3, 3.6; `$PORT/net/socket/TcpLink.{hpp,cpp}`; `$PORT/checks/n_socket.cpp`; `$PORT/relay/Main.cpp` (`run`); `$PORT/checks/net_load.cpp` (its first comment); the scripts the facts name.

`TcpListener` keeps a connection that its owner has closed for up to 10 s (`kDrainTime`) while the other side leaves its end open, and holds at most `2 * connections_` streams in all; above that a new connection is closed at
once, without a text. So somebody who opens connections and never ends them keeps players out: measured, up to 8 s with 200 a second from 40 addresses and up to 3.5 s with 150 a second from a single one.

0. Before any change: a release build (`-B $PORT/build-rel -DCMAKE_BUILD_TYPE=Release -DEOS_BUILD_APP=OFF`, targets `owi-relay` and `owi-net-load`); copy both programs to `$WORK/t5e/bin/before/`. This `owi-net-load` is the load for all runs.
1. `TcpListener::poll`: when a new connection may be taken (`open < connections_`) but `streams_` is at its bound, remove the stream that has been closing the longest (the earliest `close()`, then the smallest id) and take the new one.
   Only a stream whose owner has called `close()` is ever removed for this, never one that is open. When `connections_` streams are open, the new one is closed at once as before, and nothing is removed for it. No new option, no other
   bound, `kDrainTime` stays. The listener is also the one of the game's own program: everything else about it stays as it is. Correct its comments in `TcpLink.hpp`.
2. `relay/Main.cpp`: 200 connections above the relay's 500 instead of 16, as a named constant, with a comment that says what they are for. The comments and numbers that name the 16 follow: `RelayCore.hpp`, `owi-relay.service`,
   `checks/relay_program.sh` (its count for `LimitNOFILE` must be what the new program can really hold: say in the report how many files that is, and whether 4096 fits). `git grep` for others.
3. `n_socket`, new cases with a small `ListenOptions::connections`; the existing cases stay as they are:
   a) The bound: connections that the listener has closed and whose other side reads nothing and ends nothing fill it up; the next new connection is taken, a frame goes both ways, `streams()` stays at the bound, and the one that went is
      the one closed first (let the order of closing differ from the order of opening), not another.
   b) Connections in use are never given up: some open ones, all older than those that are closing; many more come and are closed, several times the bound; after that each open one still sends and receives, and nobody was reported closed.
      Then all places are open ones: a new connection is closed at once, no closing one is removed for it, and each open one still works.
   c) Below the bound a text on its way arrives: a connection that gets a last frame and is closed, with other closing ones beside it up to one below the bound, reads this frame in full and then the end, also when it reads only later
      and when it had sent something that the listener never read.
   Show once, by changing the code for the try, that a) fails with the old listener, that b) fails when the oldest stream of all is taken, and that c) fails when a stream goes at `close()`; put the code back.
4. `relay/README.md`, section 9: one short point about this for the person who runs the relay, in the words of its neighbors. Any other text that states the old number or the old behavior: `git grep` over `$PORT`; `README.md`,
   `PLAYTEST.md`, `UI.md` and `manual/` probably have none.
5. Measure, release builds, nothing else running, about 60 s a run, the relay with `--max-games 60` and 4096 open files, always `--newcomers 4`, each run with the program from step 0 and with the new one:
   * without games: `--hold 40`; `--hold 200`; one address with 150 a second (`one-address.py`);
   * with `--games 50` beside it: no flood; the same three; one address with 1000 a second.
   * the new program alone: T5's flood, `--wrong-codes 100 --silent 600 --largest`, beside 50 games.
   For each: for each of the four steps how often in, at the first try, closed without a text, the longest wait; with games: frames sent, lost, the longest delay (and the 99 % one), games that ended; the relay's processor time, largest
   memory, most open files. One script does all runs and prints one line for each. A result that cannot be explained is run once more.
6. One run without games of the new program with one address and 150 a second and only 1024 open files, which a start by hand has: report what happens; repair nothing.
7. If a single address can still keep players waiting for more than about a second in any run, or running games lose frames or wait, report the numbers and what the smallest repair would be. Do not make it.

**Checks:** `net` in Debug and with the sanitizers (`n_socket` 20 times in each, for its timing); `git diff --check`. **Commit:** `net/socket/TcpLink.{hpp,cpp}`, `checks/n_socket.cpp`, `checks/relay_program.sh`, `relay/`: `eos port:
connections left open keep nobody out (P18 T5e)`.

### T5f (sonnet): the relay raises its own limit of open files

(Added after the phase was closed; the user chose this on 2026-12-28.)

**Reads:** sections 3.3, 3.4; `$PORT/relay/Main.cpp` (its first 60 lines, `run`); `$PORT/net/socket/TcpLink.{hpp,cpp}` (`TcpListener`); `$PORT/checks/relay_program.sh`; `$PORT/relay/README.md`; `$PORT/relay/owi-relay.service`.

A program started by hand in a Linux shell usually has a soft limit of 1024 open files and a much higher hard limit. The relay needs up to 1416: at about 1000 connections it runs out of files, before the bound at which its listener gives
up the longest closing one for a newcomer. Measured with 1024 files: one address that opens 150 connections a second and leaves them open lets a player wait up to 5.2 s. Every program may raise its soft limit up to the hard one itself.

0. Before any change: a release build (`-B $PORT/build-rel -DCMAKE_BUILD_TYPE=Release -DEOS_BUILD_APP=OFF`, target `owi-relay`); copy it to `$WORK/t5f/bin/before/`.
1. `net/socket/TcpLink.{hpp,cpp}`: the 2 of "twice `connections`" becomes a named public constant of `TcpListener`, used by `poll` (both places) and by the relay. Nothing else changes there, and no behavior.
2. `relay/Main.cpp`: in `run`, before the listener is made, raise the soft limit of open files (`getrlimit`, `setrlimit`, `RLIMIT_NOFILE`) to that constant times `listen.connections`, plus 16 for its own (a named constant: standard input and
   output, the listening socket, the key file, a connection just accepted). As far as the hard limit allows; the hard limit itself is never changed; a soft limit that is high enough stays as it is (also an unlimited one). All of it
   under the file's `#ifndef _WIN32`; Windows has no such limit. No option. When fewer files are allowed than wanted, or a call fails, the relay starts anyway and writes one line right after the line "owi-relay started", which says how many files it may
   open, how many it wants, what can happen, and what to do (start it as a service with `LimitNOFILE`, or have the administrator raise the hard limit, `ulimit -Hn`). When the limit is enough: no line.
3. `checks/relay_program.sh`: a new part, with a helper to start the relay with given limits and wait for its port. The wanted number is a single variable, also for the service's `LimitNOFILE` in part 7 (that assertion stays as strong as it is).
   a) soft 1024 and the shell's own hard limit: `/proc/<pid>/limits` shows the wanted number as the soft limit and the hard limit unchanged; no line about the files. If the machine's own hard limit is below the wanted number, the script says in one
      line that this case is left out, and goes on; the same for c).
   b) a hard limit of 1024 (soft 512): the soft limit is 1024 now, the relay runs, answers a guest with a wrong code, writes the line once, with 1024 and the wanted number in it, and ends with status 0 at SIGTERM.
   c) a soft limit above the wanted number stays exactly as it was, and there is no line.
   Every process it starts ends with the script, also when it fails. Show once, by changing the code for the try, that a) fails without the raise, b) without the line, and c) when the limit is always set to the wanted number; put the code back.
4. `relay/README.md`: the new line in the list of section 5, in the form of its neighbors, and one or two sentences where they help somebody who starts the relay by hand. `relay/owi-relay.service` keeps `LimitNOFILE=4096`; its comment stays true.
   `git grep` over `$PORT` for other text that this changes; probably there is none.
5. Measure, release builds, nothing else running, about 75 s a run, without games: one address with 150 connections a second, `--newcomers 4`, the relay started with a soft limit of 1024 and a hard limit of 524288 (what a shell on Debian and Ubuntu gives):
   the program from step 0, then the new one. For each of the four steps: how often in, at the first try, closed without a text, the longest wait; the relay's processor time, largest memory, most open files, and its log lines at the start.
   Expected: before about as in the facts; after: every attempt in at the first try, within 0.1 s, up to about 1405 files. If the new program still keeps players waiting, stop and report.

**Checks:** `net` in Debug and with the sanitizers; `relay_program.sh` 10 times in each; `git diff --check`. **Commit:** `net/socket/TcpLink.{hpp,cpp}`, `relay/Main.cpp`, `relay/README.md`, `checks/relay_program.sh`: `eos port: the relay raises its
own limit of open files (P18 T5f)`.

### T6 (haiku): close

**Reads:** `$PORT/README.md`; `$PORT/relay/README.md`; `$PORT/PLAYTEST.md` (the network items); the reports in the facts.

1. `README.md`: `relay/` in the directories, layer rules and greps; "Network games": the way through a relay and what it can read; a pointer to `relay/README.md`.
2. `PLAYTEST.md`: the items of section 7 as given in the facts file, with the next free numbers.
3. (Added by T0.) `UI.md` 2.10: the relay's fields and lines. The player manual (written after this plan): `manual/manual.typ`, "Over a network": how a guest and a host use a relay, in a few
   sentences and without the words of a programmer; set it again with the target `owi-manual` and look at the page. `packaging/README-testers.txt`: one sentence.
4. All 9 checks; the numbers of section 5 into the report.

**Commit:** those files: `eos port: the relay documented (P18 T6)`.

## 5. Exit criteria

* 9 of 9 checks on Linux and Windows; `net` also with the sanitizers; `n_relay` 100000 changed frames without a fault.
* A game over the relay ends equal to the same game offline; mixed direct and relay guests too.
* 50 games at ten times the real traffic under 256 MB, no frame lost, while the attacks of T5 run.
* (Added with T5c.) During a flood from strangers a new host, a new guest and a returning player get in.
* Neither a key nor a code in the log (searched by the check).
* `owi-relay` builds without SDL and OpenGL; every line of 3.3 has a case in `n_relay`.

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
5. `systemctl restart owi-relay` in the middle of a quarter: both sides come back by themselves and no move is lost.
6. A guest pulls the network cable for a minute. 7. The host quits; the next day the saved game is hosted again over the relay with a new code.
8. Take a key out of the file, `systemctl reload owi-relay`: hosting with it is refused.

## Run state (coordinator)

Updated 2026-12-28, after the Windows build from 0cd3d9b: the phase is closed, no task and no question is open. Left: the user's own steps, items 70 to 79 of `PLAYTEST.md`.

Waves: wave 1: T0 at b2799bf: suite Success!, 9 of 9 port checks, gate checksums in `$WORK/t0-gate.txt` (verify PASS, 99 games). Wave 2: T1, T2 merged at d4c80b3: suite Success!, 9 of 9, gate equal to T0's.
Wave 3: T3, T4 merged at 6447e21, the relay's manual corrected at 6ce0b30: suite Success!, 9 of 9, gate equal to T0's.
Wave 4: T5 merged at 6e4181e, T5b at 7c022d6 with a repair of `windows/build.sh` at 1cf987a: suite Success!, 9 of 9, gate equal to T0's after each (the last at 1cf987a); 9 of 9 on Windows (before the repair at 1cf987a).
Waves 5 to 7: `pt-all` (9bb7654) went into `eos_port` as a fast-forward on the user's yes; T5c (5a837fd) and T5d (b7055c2) were rebased onto it. At b7055c2: suite Success!, 9 of 9 on Linux, gate equal to T0's
(so `pt-all` and P18 pass together); the Windows build from b7055c2, 139 s, 9 of 9 checks.
Answers of the user (2026-12-28): "yes, have the relay raise its own limit" (Q4, option b: T5f). (2026-12-27): "yes, make the connection fix now" (Q3, option b: T5e), "yes, rename to owi-relay and add the full relay fix" (T5c, T5d); "yes, merge the playtest fixes" (`pt-all`).
The Windows program: `%USERPROFILE%\eos-win\build\Release\owi.exe`, built from 0cd3d9b after the user's playtest (md5 a3ad4716b7324048f2ecb381e3b0620c), with `owi-relay.exe` beside it. The playtest had the one from b7055c2.

Wave 8: T6 merged at 3141c5e, its playtest items wrapped at a0eadfc: suite Success!, 9 of 9, gate equal to T0's. Only documents changed since b7055c2, so the Windows program and its 9 checks stay valid.

Wave 9: T5e merged at 1bfd4eb: suite Success!, 9 of 9, gate equal to T0's. MSVC compiled the relay, `owi-net-load`, `owi-net-bot` and all `n_*` in a folder of its own (108 s, one known warning, folder removed); nothing was run there,
because `owi-n_socket.exe` and `owi-n_play.exe` listen on every address, and Windows then asks the user and adds firewall rules for each new path (those of `eos-win` have theirs).

Wave 10: T5f merged at a4d72eb: suite Success!, 9 of 9, gate equal to T0's. MSVC compiled the relay, `owi-net-load`, `owi-net-bot` and all `n_*` in a folder of its own (191 s beside the user's game, the one known warning, folder removed); nothing was run there, for the reason of wave 9.

After the playtest (2026-12-28): `pt-templates` (f29d949, 0cd3d9b: the station templates, nothing in `net/` or `relay/`) went into `eos_port` as a fast-forward on the user's yes: 9 of 9 on Linux; suite and gate were not run again.
Then, on the user's "yes, rebuild the Linux and Windows programs", the Windows build from 0cd3d9b: 162 s, no warning in what was compiled anew, 9 of 9 checks in 75 s. The new cases of `n_socket` (T5e) ran on Windows for the first time and pass.
`owi.exe` was not started.

To build Windows again: `/home/ubuntu/eos/p18-work/win7/build-and-check.sh /home/ubuntu/eos/apple2tc; cat /home/ubuntu/eos/p18-work/win7/result.txt` (it builds what is checked out in the tree that it names, else in `p18-wt/suite`; about 5 minutes with
the 9 checks; `ram.sh` first; it replaces `owi.exe` and `owi-relay.exe`, and stops when a program of the port runs).

The criteria of section 5, all met: 9 of 9 on Linux (a4d72eb) and on Windows (0cd3d9b, with all of P18); `net` with the sanitizers (T5f, a4d72eb); `n_relay` 2 x 100000 changed frames; `n_relay_link` 67 quarters equal to the offline game and
`n_play` with a direct and a relay guest; 50 games for 300 s at ten times the traffic during three attacks, 1388178 frames, none lost, 26 MB; players get in during that flood within 0.43 s (T5c); neither key nor code in the log
(`relay_program.sh`); `owi-relay` without SDL and OpenGL; every line of 3.3 has a case in `n_relay` (`testCounts`, `testFull`, `testWrongAttempts`, `testRates`, `testWaiting`, `testTimes`).
Never tried: a real public machine, a real systemd, Ctrl+C of `owi-relay.exe`, one relay with players on really different networks: items 70 to 79.

What T0 changed in this plan: names (`owi-*`), 3.6 (what the links need so that the limits of 3.3 can be kept), the IPv6 rule in 3.3, rule 12, step 0 of T1, step 3 of T6. b1f66f6 (join a running game, other versions)
needs nothing more: the relay passes the game's frames unread. After wave 2: the relay box stands on the Network screen, guests of a relay try again every 10 s, one text of 3.2, step 0 of T3. After wave 3: T5b split from T5,
step 0 of T5, tokens through a relay (3.5).

The user (2026-12-27): go on through all waves without a pause. A merged wave or a milestone is no reason to stop; after two merged waves a session still writes Run state and hands over, and the main session starts
a fresh coordinator at once. A real question (a failed check, an open design choice, a rule that blocks a correct result) still goes to the user, after the other tasks of the wave that do not depend on it.
Unchanged: the memory limits, local commits only, no push, no public deployment. `origin/eos_port` is at 9915927 since 2026-12-27, pushed by the user or another session, not by P18.

Memory: `ram.sh` before each batch, idle: 30 or more, up to 3 subagents; 24 to 30, at most 2; under 24, nothing new. WSL gives memory back slowly: 23 to 32 within minutes on 2026-12-27.
`python3 $WORK/dropcache.py /home/ubuntu/eos/{apple2tc,p18-wt,p18-work}` gives the page cache back (3 GB on 2026-12-27).

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | done | - | the balance tool is `owi-balance-sim`; `gate.sh` stops when it is missing |
| T1 | merged | 8fdec07 | `n_relay`: 5938 frames in order, 2 x 100000 changed frames, also in ASan. A removed key does not end its game; the 9th guest and the 17th connection read "The relay is full."; ends by age, silence or rate have no text; at most 65536 addresses remembered |
| T2 | merged | d4c80b3 | `n_relay_link`: 67 quarters, 7110 moves equal to the offline game, also in ASan but for a small last repair. The host's link to the relay holds at most 2 MB (three guests need under 1 MB) |
| T3 | merged | 6d02711, 6ce0b30 | `eos-relay` 221 KB (release), no SDL or OpenGL; `relay_program.sh` in the group `net`. The coordinator followed the manual's build steps in a clean Debian 12 container: builds, runs as its user, `systemd-analyze verify` finds no fault. Not tried: a real systemd, ASan, Windows |
| T4 | merged | 6447e21 | `n_play` "relay": one direct and one relay guest, 4 quarters against a real `RelayCore`, the relay ended and started in quarter 2, a wrong code and key, coming back by token and by name. Pictures in `$WORK/t4/`. No check reaches "This code is in use." in `NetPlay`, or Rejoin after 2 minutes through a relay |
| T5 | merged | 6e4181e | 50 games for 300 s at ten times the traffic (a 3 s quarter instead of 30 s; 80 KB to each guest) beside 100 wrong-code connections, 600 silent ones and a host of largest frames: 1388178 frames, none lost; relay 9.1 % of a core, 26 MB peak, 538 open files; idle 0.2 %, 3 MB. Relay killed at three points of a game of bots: no move refused, no copy differs. `LimitNOFILE=4096` in the service. `owi-net-bot --relay --key`, `owi-net-load` |
| T5b | merged | 7c022d6, 1cf987a | 9 of 9 on Windows, one known warning; bots of WSL and Windows, 8 quarters through a relay in WSL, hosted on either side: all checksums equal, no copy differs; `eos-relay.exe` with a Windows host and guest, 2 quarters. `owi.exe` compiled, not started. Not tried: Ctrl+C of `eos-relay.exe`, `windows/build.sh` after 1cf987a (its copy step alone was tried) |
| T5c | merged | 5a837fd | `net` in Debug and with the sanitizers. T5's flood beside 50 games, 60 s each: "The relay is full." among the answered wrong codes 85 % before, 0 of 34275 now; players who come and go: 31 games opened, 29 guests back in, up to 21 s of waiting before, 263 and 260, up to 0.43 s now; 318677 frames of the games, none lost; 10.0 % of a core (8.4 % before), 26 MB, 536 open files. `owi-net-load --newcomers N`, `--hold N`. What was left: T5e |
| T5d | merged | b7055c2 | the old name is nowhere under `decoded/eos/port`; `systemd-analyze verify` complains only about the missing program; `NAMES.md` has a row |
| T6 | merged | 3141c5e, a0eadfc | `README.md`, `UI.md` 2.10, `PLAYTEST.md` 70 to 79, the manual (still 25 pages), the testers' text |
| T5e | merged | 1bfd4eb | the longest wait of 4 players who come and go, before and after, without games: 40 connections a second left open: 15 and 40 ms; 200 a second from 40 addresses: 7.5 s and 17 ms; 150 a second from one address: 4.2 s and 15 ms. Beside 50 games: 33 and 15 ms, 7.6 s and 16 ms, 6.0 s and 15 ms; one address with 1000 a second: 9.5 s and 15 ms. After it every attempt was in at the first try. The games never suffered, also not before: no frame lost in 13 runs of 62 to 75 s, all within 13 ms. The relay: at most 13.7 % of a core, 26 MB, 1405 open files (1400 connections and its own; the service allows 4096). T5's flood: 4 of about 1030 attempts closed without a text (8 in a second run), as 700 strangers and the players came at the same moment; 0 with the players 5 s later. Not tried: more than 1000 a second, more than about 45 addresses. With 1024 open files (a start by hand on Linux) one address with 150 a second still let players wait 5.2 s: T5f |
| T5f | merged | a4d72eb | the relay raises its soft limit of open files to 1416 (`TcpListener::kStreamsPerConnection` x (500 + 200) + 16), as far as the hard limit allows; `relay_program.sh` part 7, 20 of 20 runs (10 with the sanitizers). One address with 150 connections a second, soft limit 1024, hard 524288, 55 s, without games, beside the user's running game (10 of 32 cores). Before: open 12, join 12, rejoin 8, reopen 8 times in, up to 5.26 s of waiting, 4 not in at the end, 1024 files, 17.9 % of a core. After: 256, 256, 255, 252, all at the first try, 28 ms at most, 1404 files, 22.4 %. The processor shares are not comparable with T5e's (6.9 and 9.9 %, without the game). Not tried: the same beside running games, a relay started from a real Debian or Ubuntu login |

Worktrees and scratch: `$WORK` = `/home/ubuntu/eos/p18-work`: `launch.sh <n>...` (worktree and prompt; `TREE=<worktree>` for another working branch, also for `merge.sh` and `runstate.py`; facts = `facts/common.md` + `facts/t<n>.extra.md`), `merge.sh <n>...`,
`wave.sh <name> [gate] [branch]` (build, then port checks, suite and gate side by side in `/home/ubuntu/eos/p18-wt/suite`; 5 minutes, ends with WAVEDONE in `$WORK/<name>-wave.txt`), `scope.sh <GB> <name> <command>` (own scope, says time and peak), `gate.sh`, `run.sh`, `ram.sh`, `runstate.py <file>`
(replaces this section; its last text is `$WORK/rs.md`), `win7/build-and-check.sh` (Windows build and checks of a worktree). `t5e/bin/` holds the release programs before and after T5e, `t5e/all.py` makes its measurements (`t5e/all.log`, `t5e/later.log`); `win10/proof.sh` compiles with MSVC in a folder of its own (`eos-win-t5f`; remove it afterwards). `t5f/all.py` and `t5f/all.log`: the two runs of T5f.
