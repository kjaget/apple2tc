# The relay of network play

The relay is a small program that lets two or more players play one game over the internet
when the host cannot open its own port. The host connects to the relay and gets a code; the
guests connect to the relay with that code, and the relay passes the game's messages between
them.

**Read this first.** The relay is not secret. It sees every message of the game, the key, the
codes and the addresses of the players, and it does not encrypt anything. The same is true of
everybody on the network path between the players and the relay. Only run a relay you trust,
and give keys only to people you know.

This guide is for a person with a rented Linux server (Ubuntu or Debian are assumed; the
commands are typed as they are shown). Every command is typed in a terminal on the server.
`sudo` asks for your password.

## 1. Get the program

Either build it on the server, or copy a built program there.

**Build it on the server.** Install the tools first:

    sudo apt update
    sudo apt install -y cmake g++ make git

Get the source. It is the folder `decoded/eos/port` of the game's repository:

    git clone <address of the repository> eos
    cd eos/decoded/eos/port

Configure and build only the relay (about a minute; no game files are built):

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DEOS_BUILD_APP=OFF
    cmake --build build --target owi-relay -j2

The program is now `build/owi-relay`. Install it where the service looks for it:

    sudo install -m 755 build/owi-relay /usr/local/bin/owi-relay

**Copy a built program.** If the program was built on another machine of the same kind
(Linux, 64-bit), copy it to the server and run the last command above with that file.

Check that it runs and names its options:

    /usr/local/bin/owi-relay --help

You should see two lines that begin with `usage: owi-relay`.

## 2. Make the user and the key file

The relay runs as its own user, with no login. Create it once:

    sudo useradd --system --no-create-home --shell /usr/sbin/nologin owi-relay

A key is the password that a host must show to open a game. Make one with:

    /usr/local/bin/owi-relay --new-key

It prints 32 letters and digits, for example `6NA8DVFR4MYN6P5X46E8ND48PHR7AEP2`. Keep one key
for each host you trust, and give it to that person by a private message.

The keys go into a file, one key a line. A `#` starts a comment, and empty lines are
allowed. Make the folder and the file:

    sudo mkdir -p /etc/owi-relay
    sudo nano /etc/owi-relay/keys

Type one key a line, save and leave the editor (in `nano`: Ctrl+O, Enter, Ctrl+X). Then give
the file to the relay user, and make it readable by that user only:

    sudo chown owi-relay:owi-relay /etc/owi-relay/keys
    sudo chmod 600 /etc/owi-relay/keys

The file must have mode 600. If others can read it, or the file is empty, or a line is not
16 to 64 characters, the relay does not start and says why.

Check the mode:

    ls -l /etc/owi-relay/keys

You should see `-rw-------` and `owi-relay owi-relay` in the line.

## 3. Install the service

The service starts the relay when the server starts, and starts it again if it stops with an
error. Copy the service file from the port's folder `relay/` (the file `owi-relay.service`):

    sudo install -m 644 relay/owi-relay.service /etc/systemd/system/owi-relay.service
    sudo systemctl daemon-reload
    sudo systemctl enable --now owi-relay

If you start the relay by hand instead, it raises its own limit of open files to the 1416 it may
need, as far as the hard limit of your shell (`ulimit -Hn`) allows. When that is too low, a line
of the log says so (section 5); the service file allows enough.

Check that it runs:

    systemctl status owi-relay

You should see `Active: active (running)` in green, and a line that says the relay is
listening on port 24643.

If it does not start, look at the log of the service:

    journalctl -u owi-relay -n 50 --no-pager

Common causes:

- `the file has no key`, or `a key is 16 to 64 characters`: the key file has a bad line. Fix it
  (section 2).
- `others or the group can read it`: run the `chmod 600` command of section 2 again.
- `cannot listen on port 24643`: another program uses the port. Find it with
  `sudo ss -ltnp | grep 24643`.
- `status=203/EXEC` in the status: the program is not at `/usr/local/bin/owi-relay`, or it
  cannot run here. Check with `ls -l /usr/local/bin/owi-relay`, and build it again on this
  kind of server (section 1).

## 4. Open the port in the firewall

Players reach the relay on TCP port 24643. Open that port in the server's firewall. On Ubuntu
with `ufw`:

    sudo ufw allow 24643/tcp
    sudo ufw status

If the rented server has a firewall in its control panel, open the port there too. Then check
from another computer that the port answers (this shows only that the port is open; it does not
show that the relay works):

    nc -vz <address of the server> 24643

## 5. Read the log

The relay writes one line for each event, with the time in UTC. To see the newest lines as they
come:

    journalctl -u owi-relay -f

Press Ctrl+C to stop following. The lines are:

- `owi-relay started: ... listening on port 24643 ...`: the relay runs.
- `the relay may open 1024 files and wants 1416: ...`: written right after the start when the
  system allows too few open files. The relay runs, but with many connections at once players may
  have to wait (section 3).
- `game 1 opened: address ..., key line 2`: a host opened a game. The key line is the line of
  the key file that the host used. No key and no code is ever written to the log.
- `guest 1 in: game 1, address ...`: a guest joined game 1.
- `guest 1 out: ...`: a guest left.
- `game 1 closed: ..., after 1200 s, 350000 bytes, ...`: a game ended, with its length and the
  bytes of the game's messages that went through the relay.
- `refused, address ...: Wrong relay key.` (or another text): a connection was turned away, and
  why. The relay writes at most 20 of these a second; the number left out is written in the
  next one.
- `the last hour: ...`: the counts of the last hour.
- `keys read again: 3 keys`: the key file was read again after a reload.
- `keys not read again, the keys in force stay: ...`: the new key file has a fault, so the
  old keys still work. Fix the file, then reload (section 6).

To read the log of earlier hours, use `journalctl -u owi-relay --since "2 hours ago"`.

## 6. Give a key, take a key away, reload

To give a key, add a line with the key to `/etc/owi-relay/keys`, as in section 2. Then reload
the relay. A reload reads the key file again, and the games that are open go on:

    sudo nano /etc/owi-relay/keys
    sudo chown owi-relay:owi-relay /etc/owi-relay/keys
    sudo chmod 600 /etc/owi-relay/keys
    sudo systemctl reload owi-relay

Check the log for `keys read again: N keys`, with the number of keys you expect.

To take a key away, delete its line, then reload the same way. A game that is open goes on
until it ends. The host of that game cannot open a new game with the removed key.

## 7. Update the relay

Update when a new version of the relay is released. The relay answers `This relay has another
version.` to a player whose version of the relay protocol is not the relay's own; an update
of the relay is then needed. Get the new source, build, install and restart:

    cd eos/decoded/eos/port
    git pull
    cmake --build build --target owi-relay -j2
    sudo install -m 755 build/owi-relay /usr/local/bin/owi-relay
    sudo systemctl restart owi-relay

A restart ends every connection, but no game: the programs of the players connect again by
themselves, the host after about 5 seconds and the guests within about 20, and the quarter goes
on with every move that was made. A guest's program tries for 2 minutes; if the relay is away for
longer, the guest presses "Rejoin". A reload ends no connection.

## 8. Stop the relay

    sudo systemctl stop owi-relay

The relay tells everybody still connected that it stops, and waits a few seconds for that to
go out. To start it again, use `sudo systemctl start owi-relay`. To stop it from starting when
the server starts, use `sudo systemctl disable owi-relay`.

## 9. Limits

The relay is built to hold little for anybody who is not in a game:

- A host must show a key within 5 seconds of connecting. A guest must show a code within the
  same time.
- At most 50 games are open at once (`--max-games` in the command line changes this).
- A game has at most 8 guests, and a game ends after 24 hours.
- At most 500 connections at a time, and at most 16 from one address. When all 500 are taken,
  a new one takes the place of the oldest connection that has not yet said what it wants.
  Nobody in a game is disconnected for a newcomer.
- A connection that the relay has closed and that the other side leaves open is kept for up to
  10 seconds. When there are many of these, the one closed first is given up for a newcomer, so
  connections left open keep nobody out.
- A wrong code from one address: after 20 in a minute, that address is refused for a minute.
  A wrong key: after 5 in a minute, that address is refused for 10 minutes.
- A connection that is silent for 45 seconds is closed. The relay sends each host a ping every
  5 seconds.
- A connection that sends too much is closed. The rest of the game goes on.

The relay stores nothing but its log. After a restart it knows no games until their hosts have
connected again.
