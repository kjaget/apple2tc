# Names and texts still to decide

The game is called "Orbital Works, Inc." for now, but its texts are those of the original Earth Orbit
Stations. This is the list for a later pass over them. Nothing here is decided unless it says so.
Collected on 2026-12-27.

When a decision is made, write it under its heading with the date, and delete the entry once it is
built.

## To decide first

1. **What the player works for.** The story has a Federation of Earth Orbit Stations that hires
   "Space Directors" for "private enterprise in space". If the player's company is Orbital Works,
   Inc., then who writes the briefing: the board, a regulator, an investor? Most entries below
   follow from this.
2. **How the original's texts stay.** They could remain for a comparison with the original (as the
   rules may, with a start option such as `--original`), or go altogether.
3. **How far to go before other people get the game.** The texts, the module data and the planet
   data come from the original's disks. Changing names does not settle whether they may be passed
   on. That is a question of its own.

## The game itself

| What | Now | Where |
| --- | --- | --- |
| Name and tag line | "Orbital Works, Inc.", "Vertical Integration in the Space Age"; may change | `art/skin/name.py` |
| Mark in the top bar | "OW" | the same |
| Program | `owi` | `CMakeLists.txt`, `windows/build.sh`, `packaging/` |
| Relay program, its service, user and folder | `owi-relay` | `relay/`, `CMakeLists.txt`, `windows/build.sh` |
| Settings folder | `OWI/owi`; another name loses the settings and the seats of network games unless they are moved | `frontend/host/Main.cpp` |
| Saved games | `*.eos`, `network-<id>.eos`, `recovery.eos` | `frontend/host/`, `frontend/screens/FilePrompt.cpp` |
| Text for testers | says "Earth Orbit Stations" | `packaging/README-testers.txt` |

Names inside the source (`eos::`, `EOS_`, the marks in network messages) are never shown and can stay.

## The organisation: EOS and the Federation

| Text | Where it is seen |
| --- | --- |
| "Message from EOS Central", "FEDERATION OF EARTH ORBIT STATIONS" | head of the briefing (`frontend/screens/Briefing.cpp`) |
| "I welcome you to the Federation of Earth Orbit Stations. You have been chosen to become a Space Director ..." signed "Robert Kann, Director of the Federation" | the letter of the briefing |
| "The Federation recommends that a Space Hospital be built ..." | briefing of Mars Rescue |
| "EOS NEWS", "EOS Central", "EOS officials", "a special EOS Committee", "an exclusive EOS report" | the news |
| "EOS Bank", "EOS Bank officials", "EOS Bank Chmn James Buchanon" | news on loans |
| "Space Director" for the player | briefings of Research, Shuttles and Mars Rescue |

The port added two sentences of its own with "EOS Central": for falling costs and falling prices
(`game/queries/News.cpp`).

## Computer players

They are called "Apple 1" to "Apple 4" by their slot (`frontend/UiState.cpp`), after the computer the
original ran on. Ideas: rival companies with a name each, perhaps one that suits the level (Novice to
Expert). A player can already type another name on New Game.

## Real companies

| Name | Where |
| --- | --- |
| Apple Computer, "its top-selling Apple // line" | news on information technology and its market |
| Electronic Arts, publisher of the original | news on entertainment, twice |
| "E&A Broker", "E & A Broker analysts" | who is quoted; perhaps a joke on Electronic Arts |

These two companies are the clearest candidates to go. Some of the invented names below could also
belong to a real company by now; check them before a release.

## Invented companies

The sponsors, one for each of the 16 activities, who also appear in the news:

| Activity | Company | Activity | Company |
| --- | --- | --- | --- |
| 0 Energy | Valley Energy | 8 Agriculture | Spring Garden Farms |
| 1 Sciences | Middle Fork Chemical | 9 Biology | Western Biology |
| 2 Physics | Sierra Linear Motors | 10 Pharmaceutics | BlueMont Pharms |
| 3 Information | KedCom Computer | 11 Medical | Mooreville Medical |
| 4 Communications | Cascade Telephone | 12 Transport | Bailey Transport |
| 5 Entertainment | American Holovision | 13 Materials | Clipper Mill Alloys |
| 6 Resources | Lunar Sea Mining | 14 Fabrication | Wolf Fabrication |
| 7 Forestry | Pacific Lumber | 15 Construction | Hopkins Construction |

* Not sponsors: TMasters Inc ("builders of station modules"), IntraSol Aerospace, Alleghany Resources.
* The original is not consistent: the sponsor for resources is Lunar Sea Mining, but the news on
  resources speaks of Alleghany Resources. "BlueMont" and "Clipper Mill Alloy" occur beside the longer
  forms.

Many of these could stay: they are invented and have some charm.

## People

* Quoted in the news: EOS Dir Robert Kann, NASA Dir Dan Lokinar, Station Dirs Robert Maxwell and Anne
  Baxter, KSC Director Jason Depard, Mission Dir William Grager, Douglas Grayper, Rodney Pearson,
  Dave Ward, Kevin Vetter, Jeff Patton, James Buchanon, Jane Walters, Stephanie Daniels.
* Some may be people who worked on the original. Anne Baxter and Robert Maxwell are also names of
  well-known people.

## Real space programmes

| Name | Where |
| --- | --- |
| Shuttles Enterprise, Columbia, "Challenger 7", Discovery, Atlantis, "Endeavor"; the other 18 names of the fleet are invented (America, Halley, Eagle, Tycho, ...) | shuttle list, news |
| NASA, ESA, DoD, "Sat" | who else has taken a flight (`game/queries/Shuttles.cpp`), news |
| Kennedy Space Center, Cape Canaveral, Edwards Air Force Base | news |
| Wall Street | sender of the market news |

To think about: Challenger was lost in 1986 and Columbia in 2003. The game is set from 1996 on. It
could keep the real programme as a period setting, or have a fleet of its own.

## Texts that need an eye anyway

* Five news texts about disasters (meteors, debris, fire, explosion) are on the disk, and nothing
  uses them. Launch risk is not to be a theme of the game (decided 2026-12-27); whether disasters
  become a rule at all is open.
* Spelling and grammar of the original: "moniter", "enthusiam", "at a IntraSol Aerospace", "an
  materials plant", "KedCom Computer has forecasted".
* Dated content: "sequels to a 1970's space fantasy movie", personal telephones as a prototype.

## How to change them

* The original's texts are in `data/generated/` (`news_texts.hpp`, `texts.hpp`, `records.hpp`). These
  files are written by a generator from the disks and checked against them, so do not edit them. A
  replacement belongs in a table of the port's own that is looked up first. That also keeps the
  original's texts for item 2 at the top.
* Names of shuttles, modules, technologies and missions are not in a saved state, which holds only
  their numbers. New ones leave saved games and network games between versions as they are. The names
  of players and stations are saved, as they were typed or offered.
* News is put together from parts, so a new name has to fit in every sentence and on its line.
* Checks that name today's texts: `q_news`, `q_costs`, `q_session`, `ui_setup`, `ui_standings`,
  `ui_network`.
