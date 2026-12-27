Orbital Works, Inc.: test release

The version is shown on the title screen. Please include it in every report.


THE MANUAL

manual.pdf explains the game, with an example of the first turns. Read chapter 1
before your first game.


RUNNING

Windows (64-bit): unzip the whole folder, then run owi.exe.
  The program is not signed, so Windows may say "Windows protected your PC".
  Choose "More info", then "Run anyway".

Linux (x86-64): unpack and run.
    tar xzf owi-*.tar.gz
    cd owi-*/
    ./owi
  It needs a desktop with OpenGL 3.3, and Ubuntu 22.04, Debian 12 or newer
  (or another distribution of that age). If the file dialogs do not appear,
  install zenity; the game asks for file names itself without it.


NETWORK GAMES

The host uses port 24642 (TCP for the game, UDP to be found on the local
network). If a firewall asks, allow the program on private networks. Different
releases can often play together; if not, the game says who needs an update.
A relay can carry a game when the host cannot be reached; whoever runs the
relay can read the game.


FILES

Settings, the autosaves of network games, and recovery.eos (written if the
graphics device fails), are in
  Windows: %APPDATA%\OWI\owi\
  Linux:   ~/.local/share/OWI/owi/

Saved games from a test release may not load in a later one.


REPORTING A PROBLEM

Send it to the person who gave you the game, with:
  * the version, and Windows or which Linux;
  * what you did, what you expected and what happened;
  * a screenshot, and a saved game if you have one.
If the program does not start on Linux, run it from a terminal and copy what it
prints.
