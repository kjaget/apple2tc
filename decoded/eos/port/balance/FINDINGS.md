# Balance review of EOS

December 2026, on the port at `e7ac157`. The numbers come from thousands of simulated games on the
port's own rules. `README.md` explains the tool. The command that repeats a table stands next to it,
and the files in `scenarios/` hold the games behind single numbers. The game itself was not changed
for it. Section 9 answers the questions of 2026-12-23.

**Which state of the game each part describes.** The finished game, with all rules of P14 and P15, is
in **section 11, "After P15"**: read it first for today's numbers. "In short" and sections 1-9
describe the game before P14 (their tables were measured at eea76b5), and section 9 tries the rules of
P15 before they were built. Section 10 describes the game after P14. These older tables stay as they
were.

**The names of the computers' levels.** Until 2026-12-23 they were Easy, Normal, Hard and Expert. Now
they are **Novice, Average, Skilled, Advanced and Expert**; Advanced is new. This document uses the new
names everywhere, also where it describes the older game, which had no Advanced. Easy, Normal and Hard
only mean the difficulty of the mission.

Every game starts from what New Game offers, so the checkbox for the own spread is ticked. "Good
player" is the simulated player of the tool: it asks the game's own rules what each module would
earn or discover, and buys accordingly. A "point" is a point of the final score. No mission lasts 24
quarters; that length stands for long games.

## In short

1. **Rules missing in the port break four missions.** Cargo modules can be delivered without their
   technology and at any place, so the Dry Dock mission is won in the first turn with the 200.0 mcr
   of the start. And with Shuttles on, modules can still be bought directly, which the original
   refuses, so Shuttle! plays like a longer Research. This is the one urgent fix. In the original
   the computers ignore the shuttle rule, and a good player then wins 35 % of the games instead of
   99 % (section 6.1).
2. **Two small rules make the computer players two to three times as strong**: take the bank's
   loans, and sell everything until about the last 30 % of the mission, then research with
   everything. A good player then still wins 90-94 % of the games, but an average one only 28-29 %
   instead of 69-93 % (section 3).
3. **The technology scale has no end, and that narrows long games to a few modules.** The best plan
   piles up levels far beyond Z 99, mostly with Resource Platforms and Communications. With an end
   at Z 99 a player needs all technologies and uses 10 to 11 module types instead of 8. No other
   single change helps variety as much (section 6.5).
4. **One number forces the opening.** The Solar Collector's +100 power makes it pay for itself in
   1.3 quarters; everything else takes 1.8 to 3.9. With +60 the other openings cost 3-24 % of the
   score instead of 16-43 % (section 1).
5. **Researching early seldom pays**, because the eight modules it unlocks are hardly better than
   the basic ones. The exception is the Biology Lab in long games. Otherwise the only good plan is
   to sell with everything and research at the very end (sections 1 and 2).
6. **The commodity price "bug" was an accident, but a lucky one.** The intended rule lets commodity
   markets die in long games, because prices have a ceiling and no floor. The best of both is the
   intended rule plus a floor (section 4).
7. **Among four good players the last to move wins half of the games**, because they know what the
   others did this quarter. If all move at the same time, that is gone (sections 6.2 and 9.1).
8. **A modern random generator would change nothing** you can notice (section 5).
9. **Of the missions with advanced stations, only Mars Rescue is out of balance**: about 40 % won in
   time. The manual's hints are good, but the one for Mars, played literally, almost never wins.
   Space Colony has no hint, and there the plan decides: a good one wins in quarter 31, an obvious
   one in quarter 58 or never (section 7).

### Decided on 2026-12-23

**Phase P14** builds these (`docs/plans/2026-12-23-eos-p14-rebalanced-plan.md`):

| Question | Decision |
| --- | --- |
| The missing delivery, building and shuttle rules | Added, without a switch. The original has them. |
| How to treat deviations from the original | One "Rebalanced" switch on New Game, on by default, so that the original stays playable |
| Should computers obey the shuttle rule too? | Yes, with "Rebalanced" |
| Solar Collector from +100 to +60 power, and the rest of the values in `../state/Rebalanced.cpp` | Yes, with "Rebalanced" |
| Time limit of Mars Rescue | 16 instead of 14 quarters, with "Rebalanced" |
| A floor for commodity prices | Yes, with the checkbox of the own spread |
| Stronger computer players | Yes: Novice (today's), Average, Skilled or Expert for each computer on New Game (9.8) |
| Average and Skilled in the missions with a goal | They work towards the goal as the Expert does, but spend only half of their money per quarter; Average also takes no loans (9.10) |

**Phase P15** has built these after it (`docs/plans/2026-12-23-eos-p15-balance-rules-plan.md`;
measured in section 11). The
rules belong to "Rebalanced", so that an unticked game still plays the original:

| Question | Decision |
| --- | --- |
| Shall all players move at the same time? | Yes, and their ads are added up before the limits apply (9.1) |
| Make Enhancements as good as Breakthroughs? | Yes: four chances, each like the one for a Breakthrough (9.2) |
| Make high technology levels harder? | Yes: from D on 10 % more finds per letter, and an end at Z 99 (9.3) |
| Let prices and upkeep fall too? | Yes: as often as they rise, never below half of their start (9.4) |
| Add the ad strengths in 16 bits? | Yes (9.5) |
| A difficulty for the mission? | Yes, separate from the level of the computers and from "Rebalanced" (9.6) |
| Show how the ore chain of Space Colony works? | Yes: what each station makes, and which one holds up the rest (9.7) |

### Decided after P15

You answered the review on 2026-12-23, all as recommended. The numbers behind each answer are in 11.6.

| Question | Decision |
| --- | --- |
| A computer level between Skilled and Expert? | Yes, and it is built: **Advanced** plays as the Expert does, with 75 % of its money per quarter and, with Shuttles, 95 % of its cargo space (11.1) |
| Count unpaid loans in the score? | No. No rate fits every length. |
| When does the "Rebalanced" box go away, and what about the box for the own spread? | Both go after your playtest. A start option then plays the original's rules for comparison. **Not built yet.** |
| Research beyond a full level counts for the next one? | Yes, as it is |
| One draw per cost, so a cost never rises and falls in one quarter? | Yes, as it is |
| Class and activity texts from the original's disk; the ore chain shown with and without "Rebalanced"? | Both stay, unless something looks wrong to you on the screens |
| The difficulty selected on New Game | Normal, as it is |

## 1. Modules

`balance.py values`, `modules`, `prices`, `sizes`; the proposed values are in `../state/Rebalanced.cpp`

A module needs life support, gym and power, so its real price includes the modules that provide
them. "Pays back" is at demand index 200, near which every game starts. "Without it" is how the
score of a good player changes when the type does not exist. "First or early" is the change of the
score when a basic module is the first purchase (8 quarters), or when the technology of a locked one
(*in italics*) is researched on purpose (16 quarters). The last column is the same with the proposed
values.

| Module | Price / with support, mcr | Pays back in, quarters | Earns per 10 cells | Points per 100 mcr | Without it, % (8 / 16 / 24 quarters) | First or early, % | Proposed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Solar Collector | 60 / 31 | 1.3 | 104 | 1.4 | -6 / -9 / -12 | 0 | -3 |
| ShuttlePort | 77 / 116 | 2.0 | 28 | 0.4 | 0 / -44 / -39 | -30 | -17 |
| Building Platform | 34 / 47 | 2.3 | 35 | 0.9 | 0 / -1 / -3 | -28 | -8 |
| Computer Lab | 40 / 61 | 2.7 | 33 | 0.7 | -1 / -3 / -4 | -30 | -6 |
| Space Telescope | 37 / 58 | 3.1 | 28 | 1.3 | 0 / -1 / -3 | -34 | -9 |
| Pharmaceutic Lab | 32 / 46 | 3.1 | 38 | 1.6 | -22 / -25 / -18 | -16 | -8 |
| Chemical Lab | 26 / 40 | 3.2 | 33 | 1.8 | 0 / -1 / -3 | -22 | -2 |
| Resource Platform | 21 / 28 | 3.9 | 24 | 3.8 | -19 / -14 / -20 | -16 | -5 |
| Weather Center | 17 / 26 | 3.9 | 31 | 2.9 | -22 / -11 / -9 | -16 | -4 |
| Communications | 36 / 46 | 3.9 | 21 | 3.9 | 0 / -2 / -12 | -43 | -19 |
| *SpaceTug* (Transport B00) | 23 / 30 | 1.8 | 54 | 1.5 | 0 / 0 / 0 | -28 | -18 |
| *Energy Platform* (Energy A50) | 30 / 40 | 2.1 | 33 | 1.1 | 0 / 0 / 0 | -7 | -1 |
| *Deep Space Relay* (Communications A50) | 40 / 53 | 2.2 | 41 | 0.8 | 0 / 0 / 0 | 0 | 0 |
| *Forestry Lab* (Forestry A50) | 14 / 19 | 2.4 | 46 | 3.9 | 0 / +1 / 0 | -8 | -1 |
| *Biology Lab* (Sciences A50) | 36 / 50 | 2.4 | 54 | 3.0 | 0 / 0 / -2 | +2 | +4 |
| *Space Alloys Lab* (Materials B00) | 44 / 65 | 2.6 | 36 | 0.7 | 0 / 0 / 0 | +2 | +5 |
| *Fabrication Lab* (Construction B00) | 41 / 62 | 3.0 | 30 | 2.2 | 0 / 0 / 0 | -8 | -5 |
| *Agriculture Lab* (Agriculture A50) | 56 / 86 | 3.1 | 22 | 0.7 | 0 / 0 / 0 | -18 | -8 |

Differences of about ±2 are noise, up to ±6 in the 8 quarter games.

What it says:

* **The Solar Collector is the must-buy.** Its 100 power replaces about 29 mcr of Station Power, so
  it really costs half its price. Every other module costs 26-56 % more than its price. With 60
  power instead of 100 the scores fall by 8-10 %, and the other openings become real choices.
* **Two kinds of modules, and that works.** Expensive ones earn (ShuttlePort, Building Platform,
  Computer Lab), cheap ones discover (Communications, Resource, Forestry, Weather). Points per mcr
  differ by a factor of ten, because they depend on how many technologies a module is linked to, and
  the prices do not. The manual gives this away on page 13: "modules that affect several activities
  generate more technology points".
* **What limits a player changes during the game.** Up to quarter 11 a good player spends all it
  has. Then station cells and the one permit per quarter become the limit: in quarter 13 a quarter
  of the income stays unused, and from quarter 17 on more than all of it.
* **So prices are a strong dial in short games and a weaker one in long games** (`prices`). In 8
  quarters, 20 % more cost takes Communications from 12 to 1 % of all purchases. After 16 quarters
  the same step moves most modules by a tenth to a quarter, and only the favourites still react
  strongly: Communications (17 to 5 %), Resource Platform (27 to 16 %), Solar Collector (12 to 8 %).
* **Size is a dial of its own, above all for the modules that discover** (`sizes`). After 16
  quarters, Communications on 8 cells instead of 4 would fall from 17 to 4 % of the purchases, and
  on 2 cells rise to 42 %. The Resource Platform on 4 cells instead of 2 falls from 27 to 6 %. The
  14 cells of the ShuttlePort hardly matter: on one cell it would rise from 8 to 10 %.
* **The market size keeps strong modules in check.** Each type sells the output of 18 to 45 modules
  of all players together, so nobody can live on one type.
* **ShuttlePort and Pharmaceutic Lab are hard to do without**: the first is the only early way to a
  second permit per quarter, the second the only early way into two of the six commodity markets.
* **The locked modules are hardly worth their research.** Over 16 quarters only Biology and Alloys
  gain, 2 % each. Over 24 quarters they gain 9 and 7 %, the others nothing. The exception is Search
  For Life, where Biology counts a quarter of the technology points and only the Biology Lab finds
  it: unlocked from quarter 8 on, it brings a third more (13,300 points instead of 10,100).

**The proposal** (now in the game, `../state/Rebalanced.cpp`, each line with today's value) weakens the Solar
Collector, makes the weak basic modules cheaper and the favourites slightly dearer, and the locked
modules earlier and better. Measured with `modules` and `compare`:

* As a fixed opening most basic modules cost 2-9 % (before: 16-34 %), ShuttlePort 17 % and
  Communications 19 % (before: 30 and 43 %). Each one is the better opening in 19-40 % of the games
  (before: 10-29 %).
* Researched early, the locked modules cost at most 8 % or gain up to 5 %. Only the SpaceTug costs
  18 % (its technology comes from ShuttlePorts, the modules you least want to take out of commerce).
* Scores fall by 14, 7 and 5 % after 8, 16 and 24 quarters. The number of types in use does not
  change; that takes the end of the technology scale (section 6.5).
* Mars Rescue is won in 50 % of the games instead of 42 % (same sample), Lunar Base one quarter
  earlier.

## 2. What good play looks like

`balance.py strategies`. Scores against three computer players. The last column is the share of wins
against three good players in 16 quarters, where 25 % is a draw.

| The good player, but ... | 8 quarters | 16 | 24 | Wins against 3 good |
| --- | ---: | ---: | ---: | ---: |
| (nothing changed) | 219 | 5,065 | 18,534 | 25 % |
| no loans | -35 % | -27 % | -14 % | 4 % |
| no Science Labs | -43 % | -34 % | -22 % | 1 % |
| no Transportation Base | 0 % | -27 % | -22 % | 32 % |
| ignores the trend of the demand | -22 % | -14 % | -5 % | 49 % |
| charges the fair price, not the best one | -2 % | -4 % | -4 % | 14 % |
| buys random useful modules | -74 % | -74 % | -51 % | 1 % |
| advertises | -10 % | -3 % | -3 % | 52 % |
| Life Sciences on every station but the first | -1 % | -41 % | -37 % | 29 % |
| Science Labs first on every station | -39 % | -57 % | -51 % | 11 % |
| half of the modules always in research | -90 % | -98 % | -99 % | 0 % |
| *a computer player* | 32 | 417 | 1,596 | |

The recipe:

1. Solar Collector first, then what earns best at today's demand, following rising commodities.
2. Take every loan the bank allows (10 %) and invest it: a module returns 25-50 % per quarter. Repay
   only to open a station, because that needs zero loans.
3. From 16 quarters on, three ShuttlePorts on the second station: a second permit per quarter.
4. No research at all until the last 2 of 8 quarters, 4-5 of 16, 7-9 of 24, about 22 of 40. This
   answers the manual's "The trick is: when?".
5. Just before that, complete Science Labs (seven modules of the types Energy Platform to Computer
   Lab on one station). Each gives every module another research try: 1.7, 2.3, 2.7 times the finds
   with one, two, three of them.

Among good players other things count. Ads win half of the games there although they cost score,
because they lower the use rate of the rivals. A player who ignores the trend also wins more often,
probably because the three others crowd the same rising markets.

`balance.py search 8` (or 16, 24) tries a few hundred variations by chance. The best it found were
2-3 % better in the typical game, all by fine tuning. So no hidden super-strategy among these
ingredients.

## 3. Computer players

`balance.py computers`

They pick one of eight fixed station plans at random, never borrow, and go into research by a table
of quarter numbers that knows nothing about the length of the mission. Each improvement below was
switched on for one of four computers:

| One improved computer among three of today's | 8 quarters | 16 | 24 | Wins (8 / 16 / 24) |
| --- | ---: | ---: | ---: | ---: |
| as today | 33 | 441 | 1,675 | 29 / 27 / 25 % |
| takes every loan | 48 | 584 | 2,182 | 54 / 52 / 54 % |
| sells, then researches in the last 2 / 5 / 7 quarters | 40 | 926 | 4,790 | 44 / 69 / 91 % |
| builds the plan with the best return, not a random one | 30 | 432 | 1,733 | 22 / 30 / 34 % |
| **loans and research at the end** | **61** | **1,274** | **5,633** | **71 / 84 / 95 %** |

| Wins of a player, % (8 / 16 / 24 quarters) | against three of today's | against three improved ones |
| --- | ---: | ---: |
| good player | 98 / 99 / 100 | 90 / 94 / 92 |
| good player without loans | 90 / 95 / 99 | 60 / 75 / 76 |
| random useful modules, loans, good timing | 69 / 73 / 93 | 28 / 28 / 29 |
| random useful modules, no loans | 28 / 45 / 77 | 6 / 12 / 17 |

Plan, in the order of gain for effort:

1. **Two rules in `game/opponents/Opponents.cpp`.** At the start of its turn, except in the last
   three quarters, a computer takes the loan room the bank shows. In `changeStatus`, instead of the
   odds table, everything sells until the last 2 of 8, 5 of 16, 7 of 24 or 14-16 of 40 quarters
   (about 30 % of the mission), then everything researches. `playComputer()` in `Sim.cpp` is a
   working model of both. It has to be an option, because the replay checks compare the computer
   turns with the original.
2. **Difficulty levels.** Novice: today's table. Average: research at the end. Skilled: both rules.
3. **Expert: the simulated good player.** `Strategist` needs only the game's rules and one to two
   milliseconds per turn. Section 9.8 has the measurements of all four levels.
4. **Missions with advanced stations.** Computers never build one, so they cannot win Dry Dock, Mars
   Rescue, Lunar Base or Space Colony. `MissionGoals.cpp` plays all four, so the expert could. A cheap
   first step is a computer that works towards the Dry Dock only: Building Platforms, then research
   (section 7).

Letting them choose the station plan with the best return is not worth the work: it brings a few
more wins in long games and fewer in short ones.

## 4. Commodity prices: the New Game checkbox

`balance.py market growth=original`, `market` (the floor is now part of the own spread)

Your question was whether the "bug" may have been a deliberate balance fix whose news items were
never updated. I think it was an accident, for three reasons:

* **The news formula needs the intended rule.** The wording is chosen by twice the drawn number
  divided by the technology's own spread. With the intended rule all five wordings occur. With the
  original one the six commodities can only ever get the middle one ("steady"), even though their
  indices move by 12 % in a normal quarter.
* **The bound is whatever record was read last**, not a chosen value: 20 during the game, but at New
  Game the spread of the next technology in the list. So Entertainment, a calm market, starts with a
  commodity's swing, and Medical, a commodity, with a calm one. Nobody would design that.
* The spreads in the data (250 for commodities, 20 or 50 for the rest) would have been the simple
  thing to change.

But your instinct about the balance is right, because the accident plays better in long games:

| Six commodities, median index as a multiple of the start | 8 quarters | 16 | 24 | 40 | Normal change per quarter |
| --- | ---: | ---: | ---: | ---: | ---: |
| original rule | 1.2-1.3 | 1.1-1.4 | 1.1-1.4 | 1.1-1.3 | 12 % |
| own spread | 1.0-1.3 | 0.6-0.7 | 0.5 | **0.4** | 23 % |
| own spread with a floor at index 100 | 1.4-1.5 | 1.3-1.5 | 1.2-1.4 | 1.3-1.4 | 20 % |

The cause is one-sided: above index 1100.8 the game slows a rising technology down, but nothing
stops a falling one. The larger the swings, the more markets fall and stay down.

**Recommendation:** keep the own spread, so that the news tells the truth, and add a mirror of the
ceiling: below index 100 a falling technology turns upward again. Commodities then stay alive, still
swing (after 40 quarters between 0.4 and 5 times the start in 80 % of the games), and following the
news is a skill. A good player scores 27, 17 and 11 % more than with the original rule after 8, 16
and 24 quarters. The alternative without a new rule, smaller spreads of about 110, also keeps the
markets alive but takes the excitement out of the openings: 8 quarter scores fall by half, and Mars
Rescue is won in 12 % of the games instead of 42 %.

## 5. The random generator

`balance.py random`

* The original generator is sound: it repeats only after 3.5 million draws, and for the draws the
  rules make it is as even as a modern one. The scores of whole games with each showed no
  difference.
* Its weak side is the start: the 65,536 seeds of New Game lead to only about 18,400 different
  starts. Enough for people, thin for simulations.
* Recommendation: keep it. The replay checks against the original depend on it. If you ever change
  it, the useful step is not a better generator but a separate stream per purpose, so that one more
  draw in one rule does not change the luck of all others. The simulator does this (`StreamRandom`),
  which is why its comparisons need so few games.

## 6. Game breakers and what to do about them

### 6.1 Rules missing in the port (urgent)

| Missing test | Effect | The original |
| --- | --- | --- |
| `Deliver` does not ask for the module's technology (`planDelivery` in `game/commands/Stations.cpp`) | Dry Dock mission won in turn 1: change the first station to Dry Dock, deliver 20 modules for 200.0, Next Quarter. Settlement at the Moon and Hospital at Mars also complete in turn 1. | lists only modules whose technology is reached (`construction.md` R3) |
| `Deliver` for cash works at any place | no Cargoliner, Propulsion Unit or Dry Dock needed | offers Place Mod only in Low Earth (`stations-advanced.md` S3, S5) |
| `PlaceModule` works on a station in flight or at another world, `ChangeUse` in flight | building anywhere | no cell can be selected in flight (S8), Place Mod only in Low Earth |
| `PlaceModule` and `Deliver` sell for cash while Shuttles is on (`checkPlaceModule` in `game/commands/Placement.cpp`) | flights, cargo space and the trade in spare modules have no purpose; Shuttle! is a longer Research | refuses: with Shuttles on and none ready it shows "0 Ready on shuttles" and offers only another module (`$D8AE-$D8E8`, then `$D902`) |

I sent these commands to `game::Controller` and it accepted them; the station panel offers the same
deliveries, so no trick is needed. What the original does is taken from the notes, except for the
last row: that one I read in its code, in images `I0039ceb5` and `I00980901`. It settles the open
rows HA26 and HA27 of `manual-rules.md`, and the manual agrees (pages 12-13: "Schedule modules on
shuttles at least one turn in advance", sell surplus modules "for outrageous prices").

The simulator plays by the original's delivery rules, so its results do not depend on the first
three rows. The shuttle rule is an option (`rule.shuttles=1`), off in all other tables.

Three smaller faults:

* **A completed Space Hospital does nothing.** In the original it counts as 24 Hospital modules,
  half of them in research (`$E30D-$E336` in image `Ic15f17bb`, `construction.md` R7), and the
  manual says that it "generates research and revenue" (page 12). In the port one brought no income,
  no finds and no upkeep, because `updateCounts` in `game/commands/Placement.cpp` counts only what
  stands on station cells. How good a business it would be is not measured.
* **A game can get stuck.** Debts grow by 10 % per quarter and computers never repay them. When one
  passes about 390 million mcr, the interest no longer fits, and the port refuses Next Quarter from
  then on (`accounts` in `game/settlement/Accounts.cpp`). Space Colony with three computers stopped
  this way in quarter 151 to 167 in all of 8 games. Fix: hold a debt at the largest amount.
* **Levels beyond Z 99** show as `[ 02`, `\ 15` and so on, later as unreadable characters
  (`levelText` in `frontend/screens/ActivityPanel.cpp`). At level 19,100 the technology drops below
  A00 and unlocks nothing (`game/settlement/TechnologyLevels.cpp`). The original counts on to level
  25,599 (`$EC24-$EC57`). An end at Z 99 cures both (section 6.5).

**What the shuttle rule will do to the game.** The flights bring one person about 14 tons in quarter
2, 8 in quarter 3 and 23 in quarter 16. A module with its support takes 1.5 to 8 tons (`values`). So
a good player places about 50 modules in 16 quarters, and pays for them a quarter ahead, while a
computer builds whatever it can pay, 100 and more. The score falls from about 5,000 to 470 points.

| Shuttle!, wins of one person against three computers | Good player | Good, no loans | Random modules |
| --- | ---: | ---: | ---: |
| the port today, without the rule | 99 % | 95 % | 74 % |
| the rule as in the original: computers ignore it | 35 % | 22 % | 14 % |
| computers obey it too | 100 % | 98 % | 94 % |
| computers obey it and are improved as in section 3 | 98 % | 82 % | 55 % |
| improved computers that ignore it | 7 % | 4 % | 2 % |

More cargo space helps as well: with computers that ignore the rule, 1.5, 2 and 3 times the tons
give the good player 68, 83 and 92 %. My advice is computers that obey it, because then one rule
holds for everybody, and the improved computers make a good harder level. With the rule, mass
decides: Weather Centers and Communications are two thirds of what a good player places besides
support, the Transportation Base is a waste (stations are never short), and the best time for
research is the last 5 or 6 quarters. The option can be switched on in every mission, with the same
effect.

### 6.2 The last to move wins too often

The players move one after another, and the last one knows what the others did this quarter: which
markets are full, and whom an ad will hurt before the settlement. Four equal good players, 16
quarters, wins in the order of their moves:

| | First | Second | Third | Last |
| --- | ---: | ---: | ---: | ---: |
| without ads | 8 % | 15 % | 25 % | 52 % |
| all advertise | 5 % | 12 % | 20 % | 64 % |
| without ads, another player begins each quarter | 25 % | 24 % | 25 % | 26 % |
| all advertise, another player begins each quarter | 28 % | 21 % | 26 % | 25 % |

In 8 quarters the last one wins 34-38 %. Players who choose their modules at random have no such
advantage (22-28 % each). **Fix:** `rule.rotate=1`, another player begins each quarter. Better, now
that several people at one screen are no aim: all move at the same time (9.1).

### 6.3 Debts cost nothing at the end

Loans do not count in the final score, so everybody should owe as much as possible (a good player
owes 540, 7,100 and 31,100 mcr after 8, 16 and 24 quarters). **Fix:** 1 point less per 10 mcr of
unpaid loans (`rule.debt_score=10`). A good player who goes on borrowing to the end then loses 24,
14 and 17 % of its score. Borrowing still beats not borrowing, by 50, 34 and 9 %, so loans stay
useful without being free.

### 6.4 Everything into research at the end

Switching a module is free and works at once, and research has no diminishing returns, so all
research is done in the last quarters. The manual teases it, so I would not forbid it. What helps is
a reason to research earlier: better unlocked modules (section 1) and an end of the scale (6.5) or a
harder one (9.3). Not tested: a limit on the levels one technology can gain per quarter, as commerce
has a market size.

### 6.5 The technology scale has no end

A level is a letter and a number, but nothing stops at Z 99 (level 2,599). A good player passes it
with 3 technologies in 16 quarters, 8 in 24 and 14 of the 16 in 40; its highest level is typically
5,200, 18,300 and 19,100. So it never needs a second kind of discovery: more of the same always
counts, and the cheapest discoverers win.

**Fix:** the scale ends at Z 99, and what a technology finds beyond is lost (`rule.level_cap=2599`).
Section 9.3 compares this with a scale that gets harder.

| | Today | Scale ends at Z 99 | With all proposals |
| --- | ---: | ---: | ---: |
| module types in use after 8 / 16 / 24 quarters | 5.9 / 8.2 / 8.2 | 5.9 / 10.4 / 11.3 | 6.1 / 10.3 / 11.5 |
| money for Resource Platforms and Communications, 16 / 24 quarters | 45 / 47 % | 29 / 15 % | 31 / 17 % |
| score of a good player, 16 / 24 quarters | 5,175 / 18,641 | 4,114 / 7,521 | 4,081 / 7,694 |

* Chemical Labs, ShuttlePorts and Building Platforms gain the most, and the locked Biology,
  Fabrication and Agriculture Labs come into use.
* 8 quarter games and the missions with advanced stations stay as they are.
* Search For Life changes most. Today technology brings a good player about 13,300 points, and the
  whole solar system is worth about 4,700. With the cap technology gives at most 2,599, so the
  search decides the mission that is named after it.
* The price: in 40 quarters a good player fills the whole scale with 10 quarters of research, so
  technology no longer separates good players there. The simulated player does not search, so play
  this mission yourself before you decide.

`proposals/rules.txt` holds this rule and the one of 6.2. `compare` with all three proposals:
openings cost 2-20 % instead of 16-43 %, the last to move wins 28 % instead of 55 % (16 quarters),
Mars Rescue is won in 53 % of the games instead of 42 %, and scores fall by 12 % in 8 quarters.

### 6.6 Long games end in debt

`balance.py play @scenarios/scale.txt`, the lines `40.computers` to `100.computers`

In every quarter each module type has a 5 % chance that its upkeep rises by 20-30 %. It never falls,
the markets do not grow, and a placed module can never be removed. So the upkeep per commerce
module, with its support, goes from 6 mcr in quarter 8 to 9 in quarter 40 and 16 in quarter 99, and
sooner or later it passes the income. Of today's computers 41 % are out of money in quarter 40, 64 %
in quarter 60 and 72 % in quarter 99. What is missing becomes a loan at 10 %, and nothing stops that
spiral. It matters in Space Colony, where a person may need 60 quarters and more.

**Fix:** prices and upkeep that also fall (9.4). Not tested: letting a player scrap a module.

### 6.7 The advertising overflow

The strengths of a module's technologies are added in one byte. When the sum passes 255 it starts
again at 0: at a strength of 128 in both technologies of a two-technology module, or 86 in all
three, the use rate drops from 100 % to 50 %. This is a trap, not an exploit, and hits exactly those
who invest most (ads, or many Life Sciences stations). **Fix:** add in 16 bits, or stop at 255; both
play the same (9.5).

### 6.8 Looked suspicious, but fine

* Hospital modules on an ordinary station: 0 to -1 %.
* The same class on every station is worse than a mixture: Transportation Base -34 and -43 % (16 and
  24 quarters), Life Sciences and Science Labs as in section 2.
* Advanced cargo modules as life support (a Space Colony module gives 25 life, 25 gym and 100 power
  in 2 cells): too much upkeep to matter before money has no use anyway. Calculated, not played.
* Trading a technology level costs the giver nothing, so two people can split the technologies and
  swap levels. That is a deal among people, and part of the fun. Computers do not trade, and the
  simulator does not play it.

## 7. Missions won with advanced stations, and the manual's hints

`balance.py missions`. A good player against three computers:

| Mission | Won | Quarter of the win (10 / 50 / 90 % of games) | What it takes |
| --- | ---: | ---: | --- |
| Dry Dock | 99 % | 9 / 11 / 17 | Construction B50; 450 mcr |
| Mars Rescue (14 quarters) | 41 % | 13 / - / - | Medical, Transport, Construction B50; launch by quarter 10, about 1,300 mcr until then |
| Lunar Base | 100 % | 14 / 17 / 22 | Fabrication C00, Energy C00, Transport and Construction B50 |
| Space Colony | 100 % | 27 / 31 / 40 | technologies up to D00, seven kinds of stations, 40 ore |

* **Dry Dock** is a good short mission. The manual's hint (Building Platforms only, sell, put money
  aside, then all into research) works: played literally it wins in quarter 13, in 87 % of the
  games; free play in quarter 11. The manual speaks of 200 credits, but the station licence adds
  250.
* **Mars Rescue** is too tight. The hint names the right modules, but played literally it wins 0.2 %
  of the games, because those modules do not earn enough. With Solar Collectors, Weather Centers and
  Resource Platforms added it is 20 %, with free choice about 40 %. The hint also leaves out that
  you need a Communications Base to get the points (page 12 suggests it), and that the flight takes
  4 quarters. The time limit is a clean dial (600 games each):

  | Quarters | 14 | 15 | 16 | 17 | 18 | 20 |
  | --- | ---: | ---: | ---: | ---: | ---: | ---: |
  | Won | 39 % | 54 % | 60 % | 68 % | 72 % | 81 % |

  Starting money is another: 1,500 mcr instead of 1,000 gives 45 %, 2,000 gives 61 %. **I suggest 16
  quarters**, and the two missing facts in the briefing.
* **Lunar Base** works well. The hint alone wins 74 % of the games within 40 quarters, typically in
  quarter 24. With a few cheap earners added (Resource, Weather, Pharmaceutic) it nearly always
  wins, in quarter 17 like free play. Settlement and Dry Dock make exactly the 250 points of the
  goal, so the Ore Mine and Fuel Depot the manual advertises for extra points never matter: the
  mission is over first.
* **Space Colony** needs nearly everything on the list (820 points exist, 800 are needed), although
  the manual says the colony alone wins. The manual gives no hint, and here one would help. What
  works:
  1. Four pairs of Ore Mine and Catcher on one Materials Plant and one Fabrication Plant. The
     numbers on page 12 point there: a mine and a catcher move one unit of ore per quarter, a plant
     processes four.
  2. Open the colony's station as soon as those stations are on their way. It collects ore while it
     is still empty. Keep one of the 32 station slots free for it.
  3. Buy the colony's 100 modules last. Their upkeep is 4,400 mcr per quarter, and a player who buys
     them first pays it for as long as the ore takes.

  Before the simulated player knew this, it won in quarter 62, and in 18 % of the games it never
  did, ruined by the upkeep or without a free slot.

  | Pairs of Ore Mine and Catcher | 1 | 2 | 3 | 4 |
  | --- | ---: | ---: | ---: | ---: |
  | Median quarter of the win | 58 | 39 | 33 | 31 |

* **Research**: the hint is right, and the answer to "when" is the last 2 of the 8 quarters (226
  points; 169 with 1, 193 with 3, 141 with 4).
* **Shuttle!**: the hint (bring up more support modules than you need and sell them to directors who
  misjudged theirs) cannot work in the port today, because everybody can simply buy them. With the
  rule it makes sense, but only among several people: computers do not trade. What the rule does to
  the mission is in section 6.1.
* **Search For Life** is decided by technology points, about 13,300 for a good player. The whole
  solar system is worth about 4,700 after New Game has shuffled it (42 places; all probes together
  283 points for 1,680 mcr). The end of the scale (6.5) turns that around.

## 8. How far to trust this

* `eos-balance-sim verify` replays 30 of its games, 36,400 commands, through the game's own command
  layer and compares the saved states after each quarter: all equal. Three wrong rules planted on
  purpose were all found.
* The results describe one kind of good player. It plans well, but it is a program with rules of
  thumb. What it calls worthless may be worth something to a cleverer player, and its 40 % for Mars
  Rescue is a lower bound. Space Colony is a warning: with one better idea its win moved from
  quarter 62 to 31. Trust large differences and directions, not single percents.
* **All 16 and 24 quarter games are played as if Shuttles were off**, except in section 6.1. They
  use the data of the Shuttle! mission, but modules are bought directly. They show how the values
  balance at that length, not how Shuttle! will play once its rule works.
* The simulated player is less proven with the shuttle rule. It uses a quarter of its cargo for
  connectors, and it chooses the modules when they arrive, not when it loads them. A person may get
  more out of the same tons; the best computer that ignores the rule scores about 600 against its
  470.
* It does not trade, launch probes or explorers, or aim ads at a rival.
* Sponsors are on where the mission has them, but the simulated player does not steer for them.

## 9. The questions of 2026-12-23

The new rules are in the simulator, all off by default; `proposals/questions.txt` holds the
recommended set. The tables of 9.1, 9.2, 9.4, 9.5 and 9.6 come from `balance.py play
@scenarios/questions.txt`.

### 9.1 If all players move at the same time, is the advantage of the last one gone?

Yes, but it takes two parts: nobody sees the moves of the others before Next Quarter, and the ads of
all players are added up before their limits apply.

| Four equal good players, wins in the order of their moves, % | One after another | At the same time |
| --- | ---: | ---: |
| 8 quarters | 20 / 22 / 26 / 35 | 25 / 26 / 26 / 27 |
| 8 quarters, all advertise | 21 / 22 / 25 / 35 | 25 / 27 / 26 / 27 |
| 16 quarters | 8 / 15 / 25 / 52 | 22 / 28 / 29 / 23 |
| 16 quarters, all advertise | 5 / 12 / 20 / 65 | 23 / 28 / 27 / 24 |
| 24 quarters | 12 / 17 / 21 / 50 | 24 / 26 / 22 / 28 |
| 24 quarters, all advertise | 4 / 6 / 14 / 76 | 24 / 29 / 25 / 25 |

* Hiding the moves alone is enough without ads. With ads the last one still wins 54 %. An ad raises
  the own strength and lowers that of the others at once, and the strengths stop at 0 and at 200, so
  the order counts: nobody takes away again what the last one adds.
* The settlement itself favours no seat.
* **It matters for one person against computers as well.** A computer that moves after the person
  must not use what the person did this quarter. The Expert plans from the figures of last quarter;
  the game keeps them already (`module_count_prev`, `research_count_prev`, `charge_last_quarter`).
* **It fits a game over the network.** Each player works on a private copy of the state at the start
  of the quarter and sends the commands when done; the host plays them all and settles once. Three
  things need a rule there, because players share them during the quarter today: the slots of the
  shuttle flights, trades (an offer that the other one answers next quarter), and the random numbers
  that the flight schedule draws when a player looks at it.

### 9.2 Breakthroughs or Enhancements?

This had not been looked at. A module in research looks for one or the other, and every module
starts with Enhancements. The choice is a trap: as soon as a player has a Science Lab, Breakthroughs
are far better, and never worse.

| Points per module and quarter, by the number of Science Labs | 0 | 1 | 2 | 3 |
| --- | ---: | ---: | ---: | ---: |
| Enhancements | 4.40 | 4.76 | 5.08 | 5.38 |
| Breakthroughs | 4.40 | 7.52 | 10.02 | 12.01 |

| Score of a good player | 8 quarters | 16 | 24 |
| --- | ---: | ---: | ---: |
| all modules look for Enhancements | 116 | 1,921 | 7,057 |
| all modules look for Breakthroughs | 231 | 5,174 | 18,650 |
| Enhancements with fair chances (below) | 233 | 5,348 | 19,054 |

The cause: each Science Lab gives one more roll for a Breakthrough, at 20 %. For an Enhancement
there is one roll at 80 %, and no Science Lab adds another.

**Fix:** a module that looks for Enhancements makes four rolls, each with the chance that a
Breakthrough would have with the same Science Labs (`rule.fair_goals=1`). Both then bring the same
on average, and the choice becomes a real one: steady progress, or luck. Without a new rule, a hint
in the game and Breakthroughs as the default would do.

### 9.3 A technology scale that gets harder

`balance.py scale`

Tested as: up to C 99 nothing changes, because the highest level that unlocks something is D 00.
From D on, each letter takes X % more finds than the one before.

| Score / module types in use | 8 quarters | 16 | 24 | 40 (Search For Life) |
| --- | ---: | ---: | ---: | ---: |
| today | 228 / 5.9 | 5,060 / 8.2 | 18,326 / 8.2 | 12,776 / 10.4 |
| +5 % per letter | 225 / 6.0 | 3,361 / 9.6 | 7,780 / 9.6 | 4,909 / 8.4 |
| +10 % | 224 / 6.0 | 2,822 / 10.0 | 5,768 / 9.8 | 3,230 / 8.6 |
| +20 % | 221 / 5.9 | 2,321 / 10.4 | 4,199 / 10.3 | 2,104 / 8.5 |
| +50 % | 217 / 5.9 | 1,765 / 10.7 | 2,791 / 10.1 | 1,254 / 8.4 |
| end at Z 99 | 228 / 5.9 | 4,091 / 10.3 | 7,354 / 11.1 | 2,575 / 11.6 |
| **+10 % and the end** | 224 / 6.0 | 2,824 / 10.1 | 5,703 / 10.0 | 2,437 / 10.0 |

* **It does what you want.** Short games and the missions with advanced stations stay as they are.
  At +10 % the highest level after 24 quarters falls from 18,200 to 3,030, and more kinds of modules
  are worth buying. The letter Z then takes 895 finds instead of 100, all levels up to Z 99 9,050
  instead of 2,600.
* **Growth alone does not end the odd letters.** At +10 % a good player still passes Z 99 with 3
  technologies in 24 quarters and with 10 in 40.
* **The end alone makes the last mission easy.** After 40 quarters a good player has filled the
  scale with 10 quarters of research. With +10 % it takes 18, so "when?" stays a question.
* The price: a good choice of modules counts for less. In 16 quarters a good player has 2.3 times
  the score of one with random modules, instead of 3.5 times (all rules of
  `proposals/questions.txt`).

**Recommendation:** +10 % per letter from D on, and the end at Z 99.

### 9.4 Prices that can fall too

Each quarter every module type has a chance of 5 % that its upkeep rises by 20-30 %, and one of 5 %
that its price rises by 10-20 %. Tested: the same chances that a rise is taken back.

| | Today | Falls as often as it rises | ... but never below the start |
| --- | ---: | ---: | ---: |
| computers without money after 40 quarters | 41 % | 16 % | 27 % |
| after 60 quarters | 64 % | 28 % | 42 % |
| after 99 quarters | 71 % | 19 % | 35 % |
| score of a good player, 8 / 16 / 24 quarters | | +6 / +8 / +6 % | +1 / +2 / +1 % |

Variety and the missions with advanced stations do not change. A limit at half of the start plays
like no limit and keeps the prices from looking odd. **Recommendation:** 5 %, never below half
(`rule.price_falls=0.05`, `rule.price_least=0.5`).

### 9.5 Ad strengths in 16 bits

You are right that nobody meant this. The strengths of a module's technologies can add up to 600 by
the game's own limits, and they are stored in one byte.

| Wins against three good players, % | One byte | Stops at 255 | 16 bits |
| --- | ---: | ---: | ---: |
| advertises, 16 / 24 quarters | 56 / 76 | 61 / 82 | 61 / 83 |
| advertises and has many Life Sciences stations, 16 / 24 quarters | 34 / 54 | 53 / 77 | 53 / 79 |

16 bits and a stop at 255 are the same within the noise, and either removes the trap. No further
limit is needed: each strength ends at 200, and the use rate at 250 %. Ads do not become a must
either: one player without ads among three who advertise wins 61 and 84 %. **Recommendation:** 16
bits (`rule.ad_sum=65535`), the simpler rule.

### 9.6 Difficulty by starting money and mission length

Both work, but in different missions.

| Mars Rescue won in time, %: good player / random modules | 1,000 mcr (today) | 1,500 | 2,000 |
| --- | ---: | ---: | ---: |
| 14 quarters (the original) | 41 / 1 | 46 / 11 | 63 / 29 |
| 16 quarters (decided) | 62 / 10 | 75 / 36 | 84 / 61 |
| 18 quarters | 74 / 25 | 83 / 60 | 91 / 76 |

* **Mars Rescue** is the only mission with a goal and a time limit, so it is the only one where the
  length is a dial. More money helps an average player more than two more quarters do.
* **Research and Shuttle!** (most points at the end): the same extra money for all changes little.
  Extra money for the person alone is strong: a player with random modules wins 29 % against three
  Skilled computers, 59 % with 100 mcr more and 85 % with 200 mcr more (16 quarters: 28, 61 and 78 %).
* **Dry Dock, Lunar Base and Space Colony** have no limit. More money only saves 1 to 4 quarters.

**Recommendation:** a difficulty of the mission, next to the level of each computer. Normal: as
decided. Easy: twice the starting money for people, and 18 quarters for Mars Rescue. Hard: the
original's 14 quarters.

### 9.7 What the game tells about the ore chain of Space Colony

What it shows today:

| Place | Text |
| --- | --- |
| Station panel | "Delivered: Ore Mine 3 of 5", "Ore: 12", "Fuel: 4" |
| Below the picture of the station | "Space Colony 37 of 100, ore 12 of 40" |
| Encyclopedia, modules | where the station is built ("This station is built at Lagrange 2") |
| Encyclopedia, classes of stations | name and number, but "Class Library --": the texts were not ported |
| Briefing | "Use Cargoliners to build Mining Settlements, Catchers, Materials Plants and Fabrication Plants that deliver lunar ore to the colony." |

What it tells nowhere:

* how much each station does per quarter: a mine digs 1 unit, a catcher moves 1, each plant takes up
  to 4;
* what "Ore: 12" means: at a mine, a catcher or a plant the units of the last quarter, at the colony
  the total so far;
* that the stations work together by planet, not by which one you would connect;
* which station holds up the others;
* that the colony collects ore while it is still empty, and that it needs 40 units to open.

The first and the last cost a player the most: with one pair of mine and catcher the mission takes
58 quarters, with four 31 (section 7). **Recommendation:** a line of production on each of these
stations, a summary of the chain with its bottleneck, and the class texts from the manual's
appendices B and C.

### 9.8 The four levels of computer players

`balance.py levels`, `habits` and `race` (with the values of `../state/Rebalanced.cpp`)

Novice plays as today. Average sells with everything until the last 2 of 8, 5 of 16 or 14 of 40
quarters and then researches with everything. Skilled also takes every loan until three quarters before
the end. The Expert is the simulated good player with one or two habits drawn at New Game, so that
it is not the same opponent every time.

| Wins of a person against three computers, % (8 / 16 / 40 quarters) | Novice | Average | Skilled | Expert |
| --- | ---: | ---: | ---: | ---: |
| good player | 95 / 100 / 100 | 94 / 96 / 100 | 81 / 93 / 97 | 35 / 24 / 17 |
| good player without loans | 76 / 94 / 100 | 70 / 85 / 97 | 44 / 74 / 97 | 6 / 2 / 3 |
| random useful modules | 61 / 76 / 100 | 52 / 47 / 93 | 24 / 26 / 87 | 4 / 1 / 0 |
| random useful modules, no loans | 32 / 56 / 97 | 22 / 22 / 77 | 6 / 13 / 77 | 1 / 0 / 0 |

* **The step from Skilled to Expert is large.** Three Experts are for players who know the game. One
  Expert among easier computers is the better first choice, so the level belongs to each computer.
* **An Expert needs no memory.** Rebuilt each quarter from the saved game and three saved numbers,
  it plays as well as without a break.
* **Habits instead of switches.** You suggested one or two switches at random. Weak ones would make
  the Expert easy to beat, so I kept twelve that win 20 % or more against three Experts without one:
  it ignores the trend, researches a quarter earlier or later, builds Life Sciences on its second
  station or no planned station at all, prefers Resource Platforms, ShuttlePorts or Communications,
  and so on. Most even win more often, because the three others all crowd the same markets.
* **"When?" has no fixed answer among good players.** In 8 quarters it is the last 2. In longer
  games whoever sells one or two quarters longer than three equal others has the markets alone and
  usually wins, until only about 3 of 16 or 4 of 24 quarters are left for research.
* **Of these computers only the Expert can win a mission with advanced stations:** Dry Dock 100 %,
  Mars Rescue 77 % (16 quarters), Lunar Base 98 %, Space Colony 88 % of the games. That would leave
  only two real levels in four missions, so there Average and Skilled get the goal too (9.10).

### 9.9 All together

The values of `../state/Rebalanced.cpp` and the price floor are now the default: "P14" is what
`balance.py` measures, "P14 and P15" is `compare @proposals/questions.txt`.

| | Now | P14 | P14 and P15 |
| --- | ---: | ---: | ---: |
| score of a good player, 8 / 16 / 24 quarters | 228 / 5,175 / 18,641 | 200 / 5,026 / 18,729 | 212 / 3,079 / 6,228 |
| module types in use | 5.9 / 8.2 / 8.2 | 6.1 / 8.0 / 8.3 | 6.3 / 10.4 / 10.9 |
| Mars Rescue won in 14 quarters | 42 % | 53 % | 56 % |
| Lunar Base, quarter of the win (mean) | 17.7 | 16.2 | 15.7 |

### 9.10 Average and Skilled in the missions with a goal

The Expert alone would leave only two real levels in Dry Dock, Mars Rescue, Lunar Base and Space
Colony. **Decided:** there Average and Skilled play as the Expert does, with one or two habits, but from
the second quarter on they use only half of their money per quarter and leave the rest in the bank.
Average also takes no loans, so Skilled differs from Average as in the other missions.

Measured with a trial copy of the tool (policy key `spend`), which P14 brings into it: 120 games per
number, 50 for Space Colony; allow 5 to 10 points either way. Shuttles off.

| Wins of a person against three computers, %: good player / good player without loans / random useful modules / random, no loans | Novice | Average | Skilled | Expert |
| --- | ---: | ---: | ---: | ---: |
| Dry Dock | 100 / 98 / 98 / 97 | 92 / 80 / 62 / 52 | 74 / 42 / 37 / 20 | 39 / 13 / 12 / 7 |
| Mars Rescue, 16 quarters | 72 / 72 / 42 / 41 | 60 / 53 / 19 / 15 | 48 / 48 / 19 / 13 | 17 / 11 / 7 / 8 |
| Lunar Base | 98 / 98 / 96 / 96 | 93 / 83 / 68 / 52 | 82 / 49 / 30 / 20 | 31 / 9 / 11 / 3 |
| Space Colony | 88 / 92 / 96 / 92 | 88 / 74 / 64 / 50 | 68 / 60 / 38 / 20 | 22 / 8 / 4 / 2 |

The person's time limit is the first of the three computers to reach the goal:

| Quarter in which it does, median (10-90 % of games) | Average | Skilled | Expert |
| --- | ---: | ---: | ---: |
| Dry Dock | 14 (10-20) | 12 (10-15) | 10 (9-13) |
| Lunar Base | 20 (16-25) | 17 (14-22) | 15 (13-20) |
| Space Colony | 33 (29-46) | 32 (28-37) | 30 (27-43) |
| Mars Rescue: share of games in which one does | 79 % | 82 % | 87 % |

* **Even steps in all four missions** with one setting. In Mars Rescue Average and Skilled are close,
  because the 1,000 mcr of the start leave little for loans to add.
* **The dial is smooth, if a level should move.** Average with 35 % of its money: a good player wins
  98 / 63 / 98 / 90 % (Dry Dock, Mars, Lunar, Colony). Skilled with 60 %: 68 / 45 / 67 / 62 %.
* **It is no hidden penalty.** The money stays the computer's own, and the person can see it.

Other ways to hold a computer back, one player against three Novice ones, median quarter of the goal
(share of games for Mars Rescue):

| | Dry Dock | Lunar Base | Space Colony | Mars Rescue |
| --- | ---: | ---: | ---: | ---: |
| nothing (the Expert without habits) | 11 | 16 | 30 | 72 % |
| no loans | 12 | 17 | 30 | 70 % |
| random useful modules, no loans | 14 | 20 | 34 | 38 % |
| **half of its money, no loans** | 16 | 21 | 35 | 52 % |
| 35 % of its money, no loans | 19 | 25 | 37 | 32 % |
| does nothing in half of the quarters | 14 | 24 | 45 | 11 % |
| loses half of its profits | 17 | 28 | 45 | 9 % |
| plays as the original until quarter 12, then for the goal | 16 | 20 | 34 | 0 % |
| plays as the original until quarter 16, then for the goal | 19 | 23 | 37 | 0 % |

* **Worse choices hardly slow it down.** Random modules, fixed charges or no loans cost 1 to 4
  quarters.
* **Skipped quarters and lost profits work, but unevenly:** both nearly rule out Mars Rescue.
  Skipped quarters also look odd, and lost profits are a penalty nobody sees.
* **A late start is the most predictable** (10-90 %: quarter 17-22 in Dry Dock), but the quarter
  would have to be set for each mission, and Mars Rescue is over before it begins.

**In the missions won by points** the half-spending player is about as strong as Average and Skilled
there, so those stay as planned. Three quarters of its money would fill the large step from Skilled to
Expert (after P15 this became the level Advanced, 11.1):

| Wins of a person against three computers, %: good player / without loans / random modules / random, no loans | Skilled | half of its money | three quarters | Expert |
| --- | ---: | ---: | ---: | ---: |
| 8 quarters | 81 / 42 / 22 / 6 | 88 / 50 / 25 / 11 | 72 / 21 / 11 / 5 | 37 / 6 / 5 / 1 |
| 16 quarters | 92 / 72 / 25 / 13 | 98 / 81 / 32 / 13 | 93 / 22 / 4 / 1 | 19 / 2 / 1 / 0 |
| 40 quarters | 100 / 93 / 87 / 77 | 100 / 83 / 30 / 17 | 93 / 27 / 7 / 3 | 17 / 3 / 3 / 0 |

## 10. After P14

**The tables of sections 1-9 were measured at eea76b5; the game has since gained the rules of
P14.** The tool now plays them: "Rebalanced" (`../state/Rebalanced.cpp`) and the price floor by
default, the delivery and building rules, the computer levels, and Shuttles with `shuttles=1`.

`./measure-all.sh OUT --games 0.2` was run once on it. What no longer holds as written:

* **6.1, Shuttles.** The simulated person now takes the same shuttle turn as the game's Expert: it
  places what the shuttles brought and loads for up to three quarters ahead. One person against
  three computers of a level, who obey the rule too, `shuttles=1`, 16 quarters of mission 2, 600
  games each:

  | Wins of the person, % | Novice | Average | Skilled | Expert |
  | --- | ---: | ---: | ---: | ---: |
  | good player (`research=5`) | 99 | 97 | 94 | 48 |
  | without loans | 92 | 74 | 63 | 6 |
  | random modules | 95 | 79 | 64 | 9 |

  In a game that is not Rebalanced the computers build at once, as the original's do, and the
  person waits for the shuttles: the good player wins 23, 10, 4 and 0 % there. Whoever loads first
  takes the room: four equal computers win 59, 25, 8 and 9 % by seat at Skilled, 34, 26, 20 and 22 %
  at Expert.
* **9.10, the levels in the missions with a goal.** The game's Average and Skilled give the numbers of
  9.10 within 4.5 and 3.8 points on average (the largest difference is 16). With Shuttles on
  (`balance.py levels --base shuttles=1`) a good player wins against Novice, Average, Skilled and Expert:
  Dry Dock 100, 89, 71, 42 %; Lunar Base 98, 88, 63, 31 %; Space Colony 96, 84, 78, 62 %. The goals
  take longer: three Skilled computers have the Dry Dock in quarter 17 instead of 12, the Lunar
  Settlement in 29 instead of 17, the Space Colony in 52 instead of 32 (medians).
* **Mars Rescue with Shuttles on is out of reach.** In 16 quarters neither a simulated person nor a
  computer of any level reaches the goal (0 of 100 games each). With more time a good player alone
  reaches it in 27, 73 and 85 of 100 games of 28, 32 and 36 quarters, and one of three such players
  in 67, 95 and 100. Without Shuttles the same player reaches it in 86 of 100 games of 16 quarters.
  The mission starts with Shuttles off.
* **7 and 9.6, Mars Rescue.** With the new values and 16 quarters it is easier than the trials
  said: a good player wins 72-78 %, one with random modules 38 % (9.6: 10 %). With 1,500 mcr they
  win 90 and 73 % (75 and 36 %).
* **4, smaller spreads.** They no longer spoil Mars Rescue (80 % against 82 %; section 4: 12 %
  against 42 %). They still halve the scores of 8 quarter games.
* **1, the opening.** As the proposal predicted, the Solar Collector is no longer the must-buy.

The rest points the same way as before, within the noise of a run with a fifth of the games: the
computer rules (3), the end of the technology scale (6.5, 9.3), the advantage of the last to move
(6.2, 9.1), Breakthroughs (9.2), falling prices (9.4), ad strengths (9.5), the random generator (5),
the pairs of Ore Mine and Catcher (7) and the step from Skilled to Expert (9.8).

## 11. After P15

The finished game: code of commit 840efbf, "Rebalanced" on, the difficulty Normal, Shuttles off where
not said otherwise. `balance.py verify` passes (90 games, 85,144 commands). `./measure-all.sh OUT` ran
once in full and needed no repair. "Good player / no loans / random" means the good player, the same
without loans, and one that buys random useful modules.

The level Advanced was built after these runs (11.6), and its columns were measured with the same games
and seeds. It changed nothing for the other levels: `levels` with seed 1 gives the same tables as
before, without and with Shuttles. `verify` passes with it too (99 games, 90,567 commands).

### 11.1 The levels of the computers

`balance.py --seed 1 levels` to `--seed 4`, the mean of the four. Wins of a person against three
computers of one level, %, good player / no loans / random. No cell of the four older levels is more than
5 points from the numbers the phase had to meet (section 3.9 of its plan).

| | Novice | Average | Skilled | Advanced | Expert |
| --- | ---: | ---: | ---: | ---: | ---: |
| 8 quarters | 96 / 76 / 56 | 93 / 68 / 46 | 80 / 46 / 18 | 73 / 21 / 6 | 38 / 6 / 2 |
| 16 quarters | 100 / 95 / 77 | 98 / 88 / 50 | 92 / 72 / 29 | 67 / 10 / 3 | 16 / 2 / 1 |
| 40 quarters | 100 / 99 / 98 | 100 / 98 / 90 | 99 / 97 / 88 | 29 / 9 / 1 | 14 / 5 / 0 |
| Dry Dock | 99 / 96 / 97 | 94 / 88 / 70 | 77 / 56 / 36 | 56 / 29 / 19 | 44 / 19 / 14 |
| Mars Rescue, 16 quarters | 77 / 76 / 48 | 63 / 62 / 27 | 57 / 55 / 26 | 36 / 32 / 13 | 16 / 14 / 9 |
| Lunar Base | 97 / 97 / 96 | 91 / 87 / 70 | 81 / 62 / 38 | 59 / 24 / 16 | 33 / 9 / 8 |
| Space Colony | 94 / 94 / 95 | 84 / 84 / 72 | 84 / 61 / 36 | 52 / 18 / 12 | 26 / 6 / 6 |

Advanced is a step between Skilled and Expert in all seven games: a good player wins 29 to 73 % against
three of them, 57 to 99 % against Skilled and 14 to 44 % against Expert computers.

The good player of 40 quarters researches in the last 16. That was the best length under the old
rules. It is not any more: with 12 (`research=12,plan=0/8,unlock=20,from=8`, the same seeds, 120 games
each) the 40 quarter row is

| | Novice | Average | Skilled | Expert |
| --- | ---: | ---: | ---: | ---: |
| 40 quarters, research in the last 12 | 100 / 100 / 98 | 100 / 98 / 95 | 99 / 98 / 88 | 32 / 15 / 0 |

So the Expert column of 40 quarters is lower with 16 than a player who knows this would have it. That is
no reason to change the Experts: whoever researches for another length than the other three has the
markets alone. A person against three Experts that research in the last 12, in the last 14 or as the
game's own do (`play`, for example `mission=6 quarters=40 p0=research=12,plan=0/8,unlock=20,from=8
p1=expert:research=14 p2=expert:research=14 p3=expert:research=14`; seeds 1 to 4, 800 games each, 25 %
is even):

| The person researches in the last | 10 | 12 | 14 | 16 | 18 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Experts with 12 | 23 | 18 | 29 | 27 | 25 |
| Experts with 14 | 22 | 29 | 18 | 23 | 20 |
| the game's Experts (16, with some habits 15 or 17) | 13 | 32 | 29 | 16 | 16 |

With 12 or 14 the best other length would still win 29 % instead of 32 %. So the Experts stay at 16. In
16 quarters no length wins more than 18 % against three Experts (400 games each, measured earlier in
P15, Shuttles off), so theirs is right there.

With Shuttles on (`balance.py --base shuttles=1 levels`), in the missions with a goal, the mean of the
same four seeds (the games won by points are in 11.6):

| | Novice | Average | Skilled | Advanced | Expert |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dry Dock | 100 / 99 / 100 | 92 / 80 / 87 | 70 / 43 / 54 | 52 / 30 / 40 | 36 / 21 / 32 |
| Mars Rescue, 32 quarters | 73 / 75 / 76 | 63 / 61 / 50 | 35 / 42 / 24 | 37 / 40 / 23 | 25 / 29 / 16 |
| Lunar Base | 97 / 92 / 95 | 85 / 68 / 75 | 55 / 31 / 43 | 43 / 23 / 29 | 24 / 17 / 22 |
| Space Colony | 97 / 99 / 98 | 93 / 85 / 95 | 58 / 44 / 45 | 53 / 39 / 40 | 34 / 22 / 21 |

Here Advanced is a clear step in Dry Dock and Lunar Base. In Space Colony it is only about 5 points from
Skilled, and in Mars Rescue it plays as Skilled does.

All seven games with Shuttles on, beside the same command on the game of P14, which had no Advanced
(seed 1 of each, one seed can be 14 points off):

| Shuttles on | | Novice | Average | Skilled | Advanced | Expert |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 8 quarters | P14 | 96 / 70 / 85 | 84 / 49 / 64 | 69 / 35 / 43 | - | 25 / 6 / 8 |
| | now | 95 / 79 / 89 | 92 / 63 / 75 | 83 / 51 / 63 | 34 / 4 / 12 | 23 / 4 / 10 |
| 16 quarters | P14 | 99 / 94 / 94 | 93 / 62 / 64 | 84 / 46 / 48 | - | 8 / 1 / 2 |
| | now | 100 / 92 / 100 | 96 / 81 / 81 | 94 / 68 / 67 | 53 / 6 / 8 | 27 / 2 / 4 |
| 40 quarters | P14 | 100 / 100 / 100 | 100 / 93 / 83 | 100 / 87 / 83 | - | 10 / 0 / 0 |
| | now | 100 / 100 / 100 | 100 / 100 / 100 | 100 / 97 / 100 | 63 / 43 / 0 | 40 / 20 / 0 |
| Dry Dock | P14 | 100 / 98 / 99 | 89 / 73 / 72 | 71 / 43 / 51 | - | 42 / 15 / 28 |
| | now | 100 / 99 / 100 | 92 / 82 / 83 | 67 / 40 / 52 | 44 / 29 / 33 | 39 / 24 / 32 |
| Mars Rescue | P14, 16 q. | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | - | 0 / 0 / 0 |
| | now, 32 q. | 77 / 76 / 78 | 65 / 57 / 53 | 35 / 31 / 22 | 38 / 42 / 21 | 22 / 32 / 15 |
| Lunar Base | P14 | 98 / 86 / 98 | 88 / 57 / 69 | 63 / 23 / 44 | - | 31 / 8 / 20 |
| | now | 94 / 92 / 94 | 84 / 70 / 72 | 57 / 25 / 39 | 39 / 23 / 25 | 24 / 18 / 15 |
| Space Colony | P14 | 96 / 98 / 100 | 84 / 82 / 70 | 78 / 54 / 44 | - | 62 / 20 / 26 |
| | now | 98 / 98 / 100 | 94 / 82 / 96 | 62 / 38 / 44 | 58 / 26 / 40 | 36 / 26 / 18 |

The persons differ in the two short games: P14's researched in the last 2 of 8 and 4 of 16 quarters, as
without Shuttles, today's in the last 4 and 6 (`GOOD_SHUTTLES`). In P14 the person sat in the first
seat and took the room on the flights first; now everybody has the whole room.

### 11.2 The difficulty of the mission

New Game's Easy, Normal and Hard (`state/Difficulty.hpp`) with the tool's key `difficulty=`. Wins of a
good player / one with random modules against three computers, %. Seed 1, 480, 280 and 240 games, for
Space Colony 120. Mars Rescue lasts 18, 16 and 14 quarters.

| Difficulty, computers | 8 quarters | 16 quarters | Dry Dock | Lunar Base | Space Colony | Mars Rescue |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Easy, Novice | 100 / 96 | 100 / 98 | 100 / 100 | 96 / 99 | 92 / 94 | 96 / 94 |
| Normal, Novice | 96 / 55 | 99 / 78 | 99 / 97 | 96 / 94 | 91 / 96 | 82 / 50 |
| Hard, Novice | 76 / 26 | 95 / 49 | 93 / 86 | 97 / 82 | 88 / 88 | 50 / 12 |
| Easy, Average | 100 / 93 | 100 / 89 | 98 / 95 | 97 / 94 | 85 / 89 | 92 / 78 |
| Normal, Average | 94 / 44 | 97 / 49 | 93 / 71 | 89 / 66 | 84 / 71 | 64 / 26 |
| Hard, Average | 67 / 19 | 85 / 21 | 78 / 45 | 86 / 38 | 83 / 46 | 35 / 12 |
| Easy, Skilled | 99 / 79 | 99 / 74 | 95 / 82 | 90 / 86 | 83 / 81 | 91 / 82 |
| Normal, Skilled | 84 / 19 | 93 / 29 | 80 / 34 | 80 / 37 | 80 / 38 | 57 / 23 |
| Hard, Skilled | 48 / 5 | 70 / 13 | 42 / 18 | 50 / 12 | 52 / 14 | 30 / 12 |
| Easy, Advanced | 99 / 62 | 96 / 38 | 90 / 72 | 88 / 70 | 81 / 58 | 87 / 60 |
| Normal, Advanced | 75 / 6 | 67 / 1 | 51 / 19 | 62 / 13 | 52 / 11 | 35 / 11 |
| Hard, Advanced | 19 / 1 | 12 / 0 | 24 / 8 | 22 / 3 | 15 / 2 | 20 / 6 |
| Easy, Expert | 98 / 39 | 88 / 17 | 82 / 60 | 84 / 56 | 72 / 38 | 85 / 50 |
| Normal, Expert | 41 / 2 | 14 / 1 | 46 / 10 | 35 / 9 | 28 / 2 | 19 / 9 |
| Hard, Expert | 5 / 0 | 3 / 0 | 18 / 4 | 10 / 2 | 4 / 1 | 10 / 6 |

For a player with random modules Easy, Normal and Hard are clear steps almost everywhere. A good player
against Novice computers hardly notices them in Lunar Base and Space Colony.

At the difficulty Normal, a good player's chance comes nearest to one half against Advanced computers:
35 to 75 % by game, against 57 to 93 % with Skilled and 14 to 46 % with Expert computers.

### 11.3 Four equal players

Wins by seat, %, in the order of the moves. A tie counts for each winner, so a row adds up to a little
more than 100. Good players, seeds 1 to 4, 2,400 games per row:

| | First | Second | Third | Last |
| --- | ---: | ---: | ---: | ---: |
| 8 quarters | 26.2 | 26.5 | 25.6 | 26.9 |
| 8 quarters, all advertise | 26.0 | 26.6 | 25.4 | 27.2 |
| 16 quarters | 26.4 | 26.6 | 25.9 | 25.0 |
| 16 quarters, all advertise | 25.3 | 28.3 | 25.8 | 23.3 |
| 24 quarters | 26.4 | 25.5 | 26.1 | 27.2 |
| 24 quarters, all advertise | 24.4 | 26.4 | 25.7 | 25.5 |
| 16 quarters, all advertise, seeds 5 to 24 (12,000 games) | 25.7 | 26.4 | 25.2 | 25.6 |

The row "16 quarters, all advertise" looked uneven (chi-square against equal seats 11.7, where 7.8
happens by chance in 1 of 20 cases). 12,000 further games do not repeat it (3.5), so it was chance.
No seat comes near 33 %.

Four equal computers with Shuttles on, 16 quarters of mission 2, seeds 1 to 12, 6,000 games:

| | First | Second | Third | Last |
| --- | ---: | ---: | ---: | ---: |
| four Skilled computers | 25.3 | 24.5 | 25.5 | 26.0 |
| four Expert computers | 25.4 | 25.2 | 24.2 | 26.5 |

Before the rule that gives everybody the whole cargo space, four Skilled computers won 59, 25, 8 and 9 %
by seat (section 10).

### 11.4 The good player, and the missions with a goal

| Good player against three Novice computers, 8 / 16 / 24 quarters | Expected | Measured |
| --- | ---: | ---: |
| score (`balance.py modules`, 400 games) | 222 / 3,079 / 6,228 (± 5 %) | 224 / 3,140 / 6,267 |
| module types in use | 6.3 / 10.4 / 10.9 (± 0.5) | 6.3 / 10.4 / 10.7 |

This player spends 0.0 % of its money on four of the eighteen commerce modules: Energy Platform, Deep
Space Relay, Agriculture Lab and Space Alloys Lab (`modules`).

Without Shuttles (`balance.py missions`, 300 games, three Novice computers): Dry Dock is won in 99 % of
the games (median quarter 10), Mars Rescue in 83 % of 16 quarters (14), Lunar Base in 100 % (15) and
Space Colony in 100 % (29).

Mars Rescue with Shuttles on, wins of a person against three computers, good player / random modules,
%, 120 games each:

| Difficulty | Novice | Average | Skilled | Advanced | Expert |
| --- | ---: | ---: | ---: | ---: | ---: |
| Easy, 36 quarters | 99 / 100 | 82 / 54 | 53 / 22 | 51 / 17 | 32 / 15 |
| Normal, 32 quarters | 69 / 78 | 65 / 54 | 38 / 22 | 32 / 20 | 25 / 17 |
| Hard, 28 quarters | 29 / 26 | 23 / 25 | 19 / 17 | 18 / 14 | 17 / 12 |

How often one of three equal computers reaches the goal of Mars Rescue with Shuttles on (a person who
does nothing; 240 games, the Expert on Hard 720):

| Difficulty of the mission | Average | Skilled | Advanced | Expert |
| --- | ---: | ---: | ---: | ---: |
| Easy, 36 quarters | 98 % | 99 % | 99 % | 98 % |
| Normal, 32 quarters | 84 % | 93 % | 90 % | 92 % |
| Hard, 28 quarters | 20 % | 38 % | 42 % | 48 % |

How much longer the goals take with Shuttles: the median of the first quarter in which any of three
Skilled computers reaches it, without and with Shuttles (60 games each): Dry Dock 11 and 18, Lunar Base 17
and 30, Space Colony 31 and 53.

The ore count of an unfinished Space Colony starts again from 0 at 256, as in the original. No game of
240 came near: the highest count was 43. So there is no rule for it.

### 11.5 What changed in the conclusions

* **The last to move has no advantage any more** (11.3). Sections 6.2 and 9.1 are settled. With all
  rules of P15 off, the last of four good players wins 66 % in 16 quarters (`compare`, 200 games,
  nobody advertises). With them it is 25 % (4,800 games; the 200 of `compare` alone say 20).
* **The rules of P15 together** (`compare`, rules off and on): the score of a good player is 12 % higher
  in 8 quarters and 38 and 67 % lower in 16 and 24. Module types in use rise from 8.0 to 10.4 in 16
  quarters. A good player now has 2.3 times the score of one with random modules there, instead of 3.5
  times. Mars Rescue is won in 84 % instead of 81 %, within the noise.
* **Shuttles changed the most.** Everybody has the whole cargo space, so the first seat no longer takes
  the room. Persons research longer: 4, 6 and 9 of 8, 16 and 24 quarters, and Experts switch to
  research in the last three eighths of the game. Mars Rescue can now be won (32 quarters on Normal).
  The row "Mars Rescue with Shuttles on is out of reach" of section 10 and the numbers of 9.10 are the
  old state.
* **Average and Skilled leave cargo space empty** in the missions with a goal, when Shuttles is on: Average
  fills at most 85 % of its space, Skilled 95 %. Half of the money alone hardly held them back, because
  there the cargo space limits everybody more than money does. Without this rule a good player won less
  often against them in Lunar Base and Space Colony than without Shuttles, and in Mars Rescue it made
  no difference whether the three were Average, Skilled or Expert. A trial with smaller shares of the money
  instead gave no steps in Mars Rescue.
* **"When to research?" in long games.** A player who differs from the others has the markets alone.
  In 40 quarters without Shuttles a good player does better with 12 quarters than the Experts with 16
  (11.1). In Search For Life with Shuttles, a person who researches in the last 18 quarters wins 45 %
  against three Experts who research in the last 16 (200 games; 12, 14, 16 and 20 win 10, 18, 18 and
  36 %). 18 is no better length for the Experts: one Expert with 16 wins 48 % against three with 18. The
  habits of the Experts move the length by one quarter only. Decided: it stays at 16.
* **Unchanged:** loans and research at the end are still what makes a computer strong (with both, one
  computer wins 64, 87 and 97 % against three of today's in 8, 16 and 24 quarters). Most habits still
  make an Expert stronger against three Experts without one, because those three crowd the same markets
  (`habits`, 25 % is even): in 16 and 24 quarters advertising wins 68 and 92 %, ignoring the trend 67
  and 81 %, researching the Biology Lab early 76 and 99 %. The modern random
  generator still makes no difference. The end of the technology scale with 10 % per letter still does
  what section 9.3 said.

### 11.6 The decisions after P15

You decided all of these on 2026-12-23 as recommended. The level Advanced is built. The two boxes on New
Game wait for your playtest. Everything else stays as it is.

The measurements were made before that, on the game of 11.1 (code of 840efbf). "Good / no loans /
random" means the three persons of 11.1. The numbers of the game's Average, Skilled and Expert computers
without a new rule are those of 11.1. A wins figure is a mean of seeds 1 to 4: 1,200 games for 8
quarters, 640 for 16, 120 for 40, 480 for Dry Dock, Mars Rescue and Lunar Base, 200 for Space Colony.
`scenarios/open.txt` holds single games.

#### Advanced, the level between Skilled and Expert

For a player: in the games won by points and in the missions with a goal, Skilled is often easy and Expert
is very hard. Advanced is an Expert that spends only 75 % of its money per quarter.

The level was tried before it was built. The computers here are the tool's own Experts with habits
(`expert:spend=.75`). Without the limit they give the same results as the game's Expert, within the noise
(the last two columns). Shuttles off.

| Good / no loans / random, % | Skilled | **three quarters** | Expert (game) | Expert (tool) |
| --- | ---: | ---: | ---: | ---: |
| 8 quarters | 80 / 46 / 18 | **73 / 22 / 7** | 38 / 6 / 2 | 39 / 5 / 2 |
| 16 quarters | 92 / 72 / 29 | **67 / 11 / 3** | 16 / 2 / 1 | 16 / 1 / 1 |
| 40 quarters | 99 / 97 / 88 | **37 / 7 / 2** | 14 / 5 / 0 | 18 / 2 / 0 |
| Dry Dock | 77 / 56 / 36 | **56 / 29 / 21** | 44 / 19 / 14 | 41 / 16 / 14 |
| Mars Rescue, 16 quarters | 57 / 55 / 26 | **34 / 31 / 12** | 16 / 14 / 9 | 13 / 15 / 8 |
| Lunar Base | 81 / 62 / 38 | **56 / 20 / 14** | 33 / 9 / 8 | 33 / 8 / 8 |
| Space Colony | 84 / 61 / 36 | **58 / 20 / 10** | 26 / 6 / 6 | 28 / 5 / 4 |

In all seven games at least one person's wins lie between Skilled's and Expert's with 10 points or more
to each. For the good player this holds in six; in 8 quarters it is 7 points under Skilled. The 40 quarter
figure is the least certain one (23 to 47 % by seed).

Other shares of the money, in the four games tried:

| Good / no loans / random, % | 6 tenths | three quarters | 9 tenths |
| --- | ---: | ---: | ---: |
| 8 quarters | 85 / 45 / 12 | 73 / 22 / 7 | 56 / 9 / 3 |
| 16 quarters | 93 / 46 / 10 | 67 / 11 / 3 | 35 / 3 / 1 |
| Dry Dock | 70 / 42 / 30 | 56 / 29 / 21 | 45 / 19 / 15 |
| Lunar Base | 69 / 41 / 26 | 56 / 20 / 14 | 41 / 12 / 10 |
| games with a person between, by 10 points or more | 3 of 4 (not 8 quarters) | 4 of 4 | 2 of 4 (8 and 16 quarters) |

With Shuttles on, in the missions with a goal (480 games, Space Colony 200; Skilled and the game's Expert
from 11.1):

| Good / no loans / random, % | Skilled | Expert (game) | Expert (tool) | three quarters |
| --- | ---: | ---: | ---: | ---: |
| Dry Dock | 70 / 43 / 54 | 36 / 21 / 32 | 39 / 21 / 32 | 48 / 26 / 38 |
| Mars Rescue, 32 quarters | 35 / 42 / 24 | 25 / 29 / 16 | 20 / 28 / 16 | 28 / 23 / 18 |
| Lunar Base | 55 / 31 / 43 | 24 / 17 / 22 | 28 / 16 / 21 | 35 / 16 / 24 |
| Space Colony | 58 / 44 / 45 | 34 / 22 / 21 | 30 / 16 / 19 | 24 / 14 / 20 |

There it is no clear step. Beside the tool's Expert, the same kind of player, the good player wins 7 to
9 points more in three missions and 6 fewer in Space Colony, about the size of the noise (6 to 10
points). Beside the game's Expert the differences are +12, +3, +11 and -10. In Mars Rescue and Space
Colony no person lies 10 points from both Skilled and Expert. The cargo space counts there more than the
money. So the level was tried there with a share of its cargo space too: at most 95 %, which is Skilled's
share (`expert:spend=.75,cargo=.95`, the same games and seeds):

| Good / no loans / random, % | Skilled | **three quarters, 95 % of the cargo space** | Expert (game) |
| --- | ---: | ---: | ---: |
| Dry Dock | 70 / 43 / 54 | **52 / 29 / 40** | 36 / 21 / 32 |
| Mars Rescue, 32 quarters | 35 / 42 / 24 | **37 / 40 / 22** | 25 / 29 / 16 |
| Lunar Base | 55 / 31 / 43 | **41 / 22 / 30** | 24 / 17 / 22 |
| Space Colony | 58 / 44 / 45 | **52 / 37 / 35** | 34 / 22 / 21 |

Now it is a step in three of the four missions: in Dry Dock and Lunar Base the good player lies 14
points or more from both, in Space Colony the one with random modules 10 and 14. In Mars Rescue it
plays as Skilled does. There Skilled and Expert themselves are only 8 to 13 points apart.

With Shuttles on in the games won by points (seeds 1 to 4, 1,200, 640 and 120 games, the persons of
`balance.py --base shuttles=1 levels`), with three quarters of the money and three shares of the cargo
space:

| Good / no loans / random, % | Skilled | **95 %** | 90 % | 85 % | Expert (game) |
| --- | ---: | ---: | ---: | ---: | ---: |
| 8 quarters | 84 / 51 / 61 | **35 / 6 / 14** | 39 / 8 / 16 | 56 / 19 / 26 | 26 / 3 / 11 |
| 16 quarters | 94 / 69 / 69 | **50 / 5 / 7** | 64 / 11 / 8 | 85 / 33 / 25 | 26 / 2 / 4 |
| 40 quarters | 100 / 99 / 100 | **60 / 46 / 0** | 80 / 58 / 0 | 89 / 75 / 4 | 37 / 26 / 0 |

So the same 95 % does here too: in 16 and 40 quarters the good player lies 23 points or more from both.
In 8 quarters the level is close to the Expert, 9 points easier. 85 % would be a better step there, but
hardly one from Skilled in the longer games. Against the level as it was built the three persons win
36 / 5 / 14, 53 / 5 / 7 and 68 / 40 / 1 % in 8, 16 and 40 quarters.

* **Decided:** the level spends 75 % of its money and, with Shuttles on, fills 95 % of its cargo space, the
  same in every mission. It fills the large step from Skilled to Expert in every game without
  Shuttles, and with them in the games won by points and in three of the four missions with a goal.
* **The names:** the working name was "Very Hard", which you did not like. Novice, Average, Skilled,
  Advanced and Expert describe a player, so nobody can take them for the difficulty of the mission, which
  stands on the same form.
* **Built:** `ComputerLevel::kAdvanced` (saved), played by the Expert's code (`playsAsExpert` and `meansOf`
  in `game/opponents/Opponents.cpp`), five buttons on New Game, `computer:advanced` in this tool, and
  cases in `q_computer_player`, `q_expert_player`, `q_same_time`, `q_save_roundtrip` and `ui_setup`.
* **The built level plays as the trial did.** Its numbers (11.1, and above for the games won by points with
  Shuttles) are within 5 points of the trial's, except in the two games with the fewest runs: 40 quarters
  (29 instead of 37 %, with Shuttles 68 instead of 60 and 40 instead of 46 %) and Space Colony without
  Shuttles (52 instead of 58 %). That is within their noise.

#### Unpaid loans in the score

For a player: at the end, 1 point comes off for every 10 mcr still owed (`rule.debt_score=10`). The
simulated players and the computers do not know the rule. They play the same games as without it.

Wins against three computers, good / no loans / random, %, without the rule and with it:

| | Average | Skilled | Expert |
| --- | ---: | ---: | ---: |
| 8 quarters, without | 93 / 68 / 46 | 80 / 46 / 18 | 39 / 6 / 2 |
| 8 quarters, with | 87 / 71 / 28 | 79 / 61 / 19 | 36 / 11 / 2 |
| 16 quarters, without | 98 / 88 / 51 | 92 / 72 / 29 | 17 / 2 / 1 |
| 16 quarters, with | 97 / 89 / 43 | 91 / 75 / 25 | 10 / 2 / 0 |
| 24 quarters, without | 96 / 81 / 37 | 86 / 61 / 21 | 11 / 1 / 0 |
| 24 quarters, with | 67 / 60 / 14 | 53 / 41 / 6 | 5 / 1 / 0 |
| 40 quarters, without | 100 / 99 / 91 | 99 / 98 / 87 | 14 / 4 / 0 |
| 40 quarters, with | 0 / 83 / 0 | 0 / 76 / 0 | 0 / 1 / 0 |

640 games for 24 quarters, 160 for 40. A game in which no score is above 0 has no winner.

A good player against three Novice computers (the other rows of the same runs):

| | 8 quarters | 16 | 24 | 40 |
| --- | ---: | ---: | ---: | ---: |
| score without the rule | 209 | 3,022 | 6,284 | 2,512 |
| score with it | 159 | 2,365 | 3,385 | -11,421 |
| loans at the end, mcr | 503 | 6,568 | 28,989 | 139,324 |
| module types in use | 6.4 | 10.3 | 10.8 | 10.2 |
| the same player without loans: score without / with | 129 / 103 | 2,367 / 1,970 | 5,841 / 4,363 | 2,501 / 2,102 |
| its loans at the end (debts the game forces) | 264 | 3,976 | 14,780 | 3,989 |
| its module types | 6.1 | 10.1 | 10.9 | 10.2 |

The module types are the same with and without the rule, because no simulated player changes its play
for it. The game keeps scores without a sign (`scoring::Score`), so it would show 0 where the table
shows a negative score.

* **What Skilled loses.** The mean score of the three Skilled computers falls from 78 to 39 (8 quarters),
  1,116 to 778 (16), 2,677 to 1,535 (24) and from 1,162 to less than 0 (40). Average falls about as
  much, although it takes no loans: the game turns unpaid costs into debts.
* **Does Skilled stay between Average and Expert?** Yes, in all four lengths, for each person who can win at
  all.
* **With the rule borrowing no longer always pays.** In 24 quarters against Novice computers the player
  without loans then scores more (4,363 against 3,385). This differs from 6.3, which was measured on the
  older game.
* **Without the rule loans already matter less in long games.** They raise the good player's score by
  62 % in 8 quarters (129 to 209), 28 % in 16, 8 % in 24 and 0 % in 40.
* **Decided:** loans are not counted. The technology scale now ends, so long games have scores of a few
  thousand points and debts of 29,000 to 139,000 mcr. A much lighter rate was not played. By the loans
  above, 1 point per 100 mcr would still cost the good player 5, 66, 290 and 1,390 points, the last more
  than half of its score.
* **No rate fits every length.** In the table above, loans add 80, 654, 443 and 11 points for 240,
  2,592, 14,209 and 135,335 mcr of further debts. So borrowing stops paying at 1 point per 3 mcr in 8
  quarters, per 4 in 16, per 32 in 24 and per 12,000 in 40.
* **What it would take:** the score at the quarter end with a floor of 0 (`game/Quarter.cpp`,
  `scoring::Score`), the figure on Standings, Skilled and Expert computers that repay before the end, the
  persons of the tool likewise, checks, and a row in the port gaps note.

#### All new rules under the one box "Rebalanced"

**Decided, not built yet.** All new rules go with the one box. After your playtest this box and the one
for the own spread go away together, and a start option for comparing with the original takes their
place. Until then the box is the quickest way to compare. What it takes:

* **Where the comparison could live:** an option at program start, for example `eos-modern --original`.
  The program takes no arguments today (`main` in `frontend/host/Main.cpp`). The option would set both
  fields in the New Game form (`newSetupForm`). The game, its saves and the command `SetupGame` keep the
  fields. The balance tool already has `rebalanced=0` and `growth=original`.
* **Checks that start a game with the box unticked through the form:** `ui_shuttles` (its default
  fixture), `ui_commerce` (the case where an ad works at once), `ui_limits` (the case of the original's
  level scale). These set the form's field and keep working while the field stays. `ui_setup` clicks
  both boxes (the notes test and the growth box test) and would have to set the fields instead; its
  cases about the boxes themselves would change. `ui_research` plays with the box ticked. `q_setup`,
  `q_research_rules`, `q_advertise` and `q_expert_player` use the command, not the form.
* **Also:** the heading "Changed from the original" and the tooltip go, and the playtest list's lines
  about the boxes change.
* **The other box, "Technology growth uses each technology's own spread",** goes with it. Unticked it is
  the original's price rule, so it belongs to the comparison and not to the game. On today's game,
  unticking it lowers the good player's score by 23, 12 and 6 % in 8, 16 and 24 quarters and Mars
  Rescue's wins from 84 to 75 % (`compare growth=original`). The news can then only call the six
  commodities "steady", and commodities have no floor (section 4).

#### Research left over after a full level

For a player: from D on a level costs more research. What is left after the last full level counts for
the next quarter. The trial key `rule.lose_part=1` throws it away after each settlement. Good player
against three Novice computers, seeds 1 and 2, 800 games (200 for 40 quarters):

| kept / lost | 8 quarters | 16 | 24 | 40 |
| --- | ---: | ---: | ---: | ---: |
| score | 215.7 / 215.7 | 3,090 / 3,088 | 6,244 / 6,239 | 2,512 / 2,511 |
| mean technology level (300 = D 00) | 68 / 68 | 967 / 967 | 1,953 / 1,952 | 2,419 / 2,419 |
| highest level | 255 / 255 | 1,734 / 1,733 | 2,545 / 2,545 | 2,599 / 2,599 |

* **Decided:** the leftover stays. It costs nothing in play, and throwing it away would surprise
  a player whose research gives almost a level each quarter. Removing it would be a few lines in the
  settlement and changes in `q_research_rules`.

#### A cost rises or falls in a quarter, never both

One draw decides for each cost: below 5 of 100 it rises, from 95 it falls. With two draws, one for the
rise and one for the fall, a cost would do both with 5 % x 5 % = 0.25 % per quarter. A game has 39
module types with an upkeep and a price, 78 costs. Both would happen about once in 5 quarters somewhere
(3 times in 16 quarters, 8 times in 40). For the 18 modules that sell and research it is about 1.4 times
in 16 quarters. The two changes would nearly cancel, and the news would report a rise and a fall of the
same cost.

* **Decided:** it stays one draw. Two draws would be a change in `priceRises` and `q_costs`.

#### Texts from the original's disk, and the ore chain on screen

Nothing to measure. To look at:

* **Class and activity texts:** the Encyclopedia, the entries of the station classes ("Class Library"
  and "Requirements") and of the activities ("... activities involve ...").
* **Ore chain, with and without "Rebalanced":** F1 Stations, the station panel of an Ore Mine, Catcher,
  Materials Plant, Fabrication Plant and Space Colony ("Ore chain at ...", "Held up by: ...").

* **Decided:** both stay, unless something looks wrong to you on these screens. The texts are the
  original's own words, and the ore chain panel changes no rule, so it helps in a comparison game too.

#### The difficulty of the mission

It depends neither on "Rebalanced" nor on the computers' levels, and New Game selects Normal. From the
table of 11.2 (Shuttles off), the pairs "difficulty, computers" that give a chance of 40 to 60 %:

| Pair | Good player, games with 40-60 % | Player with random modules, games with 40-60 % |
| --- | --- | --- |
| Normal, Average | none (64 to 97 %) | 8 and 16 quarters (44, 49); others 26 to 71 |
| Hard, Average | none (35 to 86 %) | Dry Dock 45, Space Colony 46; others 12 to 38 |
| Hard, Skilled | 8 quarters 48, Dry Dock 42, Lunar Base 50, Space Colony 52; 16 quarters 70, Mars 30 | none (5 to 18 %) |
| Normal, Advanced | Dry Dock 51, Space Colony 52; others 35 to 75 | none (1 to 19 %) |
| Easy, Advanced | none (81 to 99 %) | Space Colony 58, Mars 60; others 38 to 72 |
| Normal, Expert | 8 quarters 41, Dry Dock 46; others 14 to 35 | none (1 to 10 %) |
| Easy, Expert | none (72 to 98 %) | Dry Dock 60, Lunar Base 56, Mars 50; others 17 to 39 |
| single games | Hard, Novice: Mars 50. Normal, Skilled: Mars 57 | Normal, Novice: 8 quarters 55, Mars 50. Hard, Novice: 16 quarters 49 |

With Shuttles on, in the missions with a goal at the difficulty Normal (11.1), a good player is in 40 to
60 % against Skilled computers in Lunar Base (55) and Space Colony (58), and against Advanced ones in Dry
Dock (52), Lunar Base (43) and Space Colony (53). A player with random modules is there in Mars Rescue
against Average computers (50), in Dry Dock (54), Lunar Base (43) and Space Colony (45) against Skilled,
and in Dry Dock and Space Colony (40 each) against Advanced. Across the difficulties of Mars Rescue
(11.4), a good player gets 53 % on Easy against Skilled and 51 % against Advanced computers, and a random
one 54 % against Average computers on Easy and on Normal.

* **Decided:** Normal stays selected. With the form's own choice of Average computers, a player
  who chooses modules badly wins between a quarter and seven tenths of the games, and a player who
  plays well can turn up both the difficulty and the computers. A real person was not measured.
  Changing the default would be one line in the form and `ui_setup`.
