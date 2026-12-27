# Space Station Economics & Research Strategy Game — UI Specification

**Target Resolution:** Variable desktop windowing (1920×1080 baseline, playable down to 1280×720)  
**Tech Stack:** C++17/20, CMake, SDL2, OpenGL 3, Dear ImGui  

> **Status (2026-12-26).** This is the first specification, kept as it was written. It says what each
> page is for; the wireframes no longer show how the pages look. The program uses SDL3, and there is a
> seventh page, Shuttles (F7). `README.md`, "Looks, view and keys", describes the two looks and the
> keys, `GRAPHICS.md` how the pages are drawn and what was decided, and `owi-shot` writes pictures of
> all of them.

## 0. Overall goal
Remove use of a2io layer.  Use tech stack described above to redo existing screens, key IO and so on into the screen definitions 
listed below. Screens 
---

## 1. Navigation Flow & Global Architecture

### 1.1 Application State Machine
1. **Front-End Title Screen (`TitleMenu`)**: New Game, Load Game, Options (Placeholder), Quit.
2. **New Game Setup (`NewGameSetup`)**: 1–4 Player slots (`Human`, `Computer`, `Off`), Game Rule Toggles (`Shuttles`, `Sponsors`, `Ads`), and Mission/Scenario selection.
3. **Active Gameplay (`Gameplay`)**: Persistent top HUD + 6 primary tabs + modal Encyclopedia overlay + modal Launch Probe dialog.

### 1.2 Global Top Telemetry Bar (Persistent in `Gameplay`)
- **Cash Balance & Quarterly Delta:** e.g., `Cash: $4.2M (+120k)`
- **Current Turn / Date:** e.g., `Turn: Q3 2034`
- **Encyclopedia Button (`[? Encyclopedia]`):** Opens the floating modal reference codex over any active tab.
- **Turn Advance Button (`[Next Turn]`):** Processes quarterly production, commerce demand shifts, research points, probe movement, and bank interest.

### 1.3 Primary Tab Bar & Hotkeys
| Key | Tab Name | Purpose |
| :--- | :--- | :--- |
| `F1` | **1. Station Builder** | Multi-station switcher, 12×12 construction grid, 40-module palette, and module inspector. |
| `F2` | **2. Balance Sheet** | Last quarter P&L statement, interest rates, savings transfers, and loan management. |
| `F3` | **3. Commerce** | Active commercial module pricing (max 10 types) + 16-category demand matrix & inspector. |
| `F4` | **4. Research** | Research module focus (`Enhancements` vs. `Breakthroughs`) + 16-area tech level matrix. |
| `F5` | **5. Probes** | Spreadsheet ledger of active/transit probes + modal Launch Probe selector. |
| `F6` | **6. Leaderboard** | 16-row × N-player color-coded tech comparison grid + overall Tech & Mission rankings. |

---

## 2. Screen Layouts & Wireframes

### 2.1 Phase 1: Title Screen (`TitleMenu`)

Skip existing logo and shuttle animation screens along with color/b&w check. The game immediately starts on this screen

```text
+---------------------------------------------------------------------------------------------------+
|                                                                                                   |
|                                   [ GAME TITLE / LOGO ]                                           |
|                              Orbital Economics & Station Strategy                                 |
|                                                                                                   |
|                                  +---------------------------+                                    |
|                                  |         NEW GAME          |                                    |
|                                  +---------------------------+                                    |
|                                  |         LOAD GAME         |                                    |
|                                  +---------------------------+                                    |
|                                  |          OPTIONS          |                                    |
|                                  +---------------------------+                                    |
|                                  |           QUIT            |                                    |
|                                  +---------------------------+                                    |
|                                                                                                   |
| v0.1.0                                                                                            |
+---------------------------------------------------------------------------------------------------+
```
- **Load Game:** Opens a filesystem save browser filtered to game file extension (TBD later) and loads directly into `Gameplay`.
- **Options:** Opens a centered modal popup (`Options — Placeholder`) with a Close button.
- For later - some sort of attractive background, like a still or animated view of earth from orbit. Add appropriate music

---

### 2.2 Phase 2: New Game Setup (`NewGameSetup`)
```text
+---------------------------------------------------------------------------------------------------+
|  NEW GAME SETUP                                                                                   |
|===================================================================================================|
|  PLAYERS (1–4)                                       |  GAME OPTIONS & RULES                      |
|  ----------------------------------------------------|--------------------------------------------|
|  Slot 1: [ Orbital Corp      ]  [ Human    v ]       |  [x] Shuttles                              |
|  Slot 2: [ Aether Dynamics   ]  [ Computer v ]       |      Enable orbital shuttle logistics &     |
|  Slot 3: [ Helios Ventures   ]  [ Computer v ]       |      launch scheduling mechanics.          |
|  Slot 4: [ Empty Slot        ]  [ Off      v ]       |                                            |
|                                                      |  [x] Sponsors                              |
|  * At least 1 Human player required to start.        |      Allow corporate backing and           |
|  * Computer slots control AI opponents.              |      milestone funding contracts.          |
|                                                      |                                            |
|                                                      |  [ ] Ads                                   |
|                                                      |      Enable commercial advertising         |
|                                                      |      revenue streams on station modules.    |
|                                                      |                                            |
|                                                      |  --- SCENARIO / MISSION TYPE ---           |
|                                                      |  Mission: [ Standard Orbital Race    v ]   |
|===================================================================================================|
|  [ <- Back to Main Menu ]                                                    [ Start Game -> ]    |
+---------------------------------------------------------------------------------------------------+
```
- **Validation:** `Start Game ->` is enabled only when at least one player slot is set to `Human`.
- To do in game logic - add player name string vs. existing hard-coded "Player X" and "apple Y"
- Game start jumps to Balance Sheet (Tab 2)

---

### 2.3 Tab 1: Station Builder (`F1`)
```text
+---------------------------------------------------------------------------------------------------+
| [Cash: $4.2M (+120k)]   [Turn/Date: Q3 2034]                       [? Encyclopedia] [Next Turn] |
+---------------------------------------------------------------------------------------------------+
| [1. Station Builder]  [2. Balance Sheet]  [3. Commerce]  [4. Research]  [5. Probes]  [6. Leaderboard] |
+------------------------+-------------------------------------------------+------------------------+
| STATION OUTLINER       |                                                 | MODULE PALETTE (40)    |
|                        |                                                 | [All][Str][Pwr][Lab][Com]|
| * Alpha Station (LEO)  |               12x12 STATION GRID                | +----+ +----+ +----+   |
|   Power: +4 / -3       |           (Custom Bitmap Viewport)              | |Icon| |Icon| |Icon| ^ |
|   Crew:  6 / 8         |                                                 | |1x1 | |2x2 | |2x2 | | |
|   Net:  +$85k/qtr      |   - Left-Click: Place ghost / Select module     | +----+ +----+ +----+ v |
|                        |   - Right-Click: Rotate 90 deg / Cancel ghost   |------------------------|
| * Lunar Gateway        |   - Connection ports shown via edge triangles   | INSPECTOR & BATCH MODE |
|   Power: +2 / -2       |                                                 | Micro-G Lab (2x2) [?]  |
|   Crew:  2 / 4         |                                                 | Cost: $450k | Op: -$20k|
|   Net:  -$20k/qtr      |                                                 | Mode: [Com | Res | Off]|
|                        |                                                 | [Batch Switch All (3)] |
| [+ Launch New Station] |                                                 | [Scrap Module]         |
+------------------------+-------------------------------------------------+------------------------+
| [Overlays: None | Power | Output Mode | Profit]   [Log: Alpha Station Q2 report processed.]       |
+---------------------------------------------------------------------------------------------------+
```
- **40 Modules Available at Start:** Organized by category tabs (`All`, `Structural`, `Power`, `Lab`, `Commerce`). Each icon displays colored edge triangles (yellow? cyan?) indicating valid connection ports.
- **Individual Module Mode Toggle:** Each placed module on a station can be switched between **Commerce** (generates currency), **Research** (generates victory/tech points), or **Off** (conserves operating expenses/power).
- **Batch Mode Switcher:** Selecting a module type in the right panel offers `[Batch Switch All (N)]` to quickly toggle all deployed instances of that module type across stations.
- Placement logic - click on module from pallete to select that type.  Move mouse over 12x12 station grid, module icon is dragged and snapped to grid (no need to hold mouse button). Blend red color to show invalid placement, turn green when valid placement. LMB to place.
- Note, support for multiple stations comes from scrolling left pane to pick a station
- Each outliner entry shows `Life`, `GGym` and `Pwr` as `<used> / <total>` (the demand of the active modules against what they supply). Right-click a station name to rename it: a popup with a text field (at most 9 printable characters), Enter or OK renames, Esc or Cancel keeps the name; the name is stored in the station record and saved.
- Need graphics for station modules
- Add graphics background behind grid - stars, planets, etc?

---

### 2.4 Tab 2: Balance Sheet & Banking (`F2`)
```text
+---------------------------------------------------------------------------------------------------+
| [Cash: $4.2M (+120k)]   [Turn/Date: Q3 2034]                       [? Encyclopedia] [Next Turn] |
+---------------------------------------------------------------------------------------------------+
| [1. Station Builder]  [2. Balance Sheet]  [3. Commerce]  [4. Research]  [5. Probes]  [6. Leaderboard] |
+---------------------------------------------------+-----------------------------------------------+
| PART 1: LAST QUARTER STATEMENT (Q2 2034)          | PART 2: BANK & CREDIT OPERATIONS              |
|---------------------------------------------------|-----------------------------------------------|
| Cash on Hand (Start of Quarter):      $3,850,000  |  ACCOUNT BALANCES & RATES                     |
|                                                   |  Cash on Hand:     $4,300,000                 |
| REVENUE & INTEREST                                |  Savings Balance:  $1,200,000  (Rate: 4.0%/yr) |
| Commercial Earnings:  +$680,000  (Est: +$650,000) |    -> Est. Next Qtr Interest:    +$12,000     |
| Savings Interest (4.0%): +$12,000                 |  Current Loans:      $500,000  (Rate: 8.5%/yr) |
|                                                   |    -> Est. Next Qtr Interest:    -$10,625     |
| EXPENSES & DEBT SERVICE                           |  Loan Credit Limit: $2,000,000 ($1.5M Avail)  |
| Module Operating Costs: -$210,000                 |-----------------------------------------------|
| Loan Interest (8.5%):    -$10,625                 |  SAVINGS TRANSFERS                            |
|                                                   |  Deposit:   [$ 100,000]  [Deposit]            |
| ------------------------------------------------- |             [25%]  [50%]  [Max]               |
| Net Profit (Q2 2034):                  +$471,375  |                                               |
| Cash on Hand (End of Quarter):        $4,321,375  |  Withdraw:  [$ 100,000]  [Withdraw]           |
|                                                   |             [25%]  [50%]  [Max]               |
|                                                   |-----------------------------------------------|
|                                                   |  LOAN MANAGEMENT                                |
|                                                   |  Pay Loan:  [$ 100,000]  [Pay Loan]           |
|                                                   |             [25%]  [50%]  [Pay Full]          |
|                                                   |                                               |
|                                                   |  Make Loan: [$ 250,000]  [Borrow]             |
|                                                   |             [+$100k] [+$500k] [Max Avail]   |
+---------------------------------------------------+-----------------------------------------------+
```

Revise these to be MCr, with appropriate number of digits. Scale "make loan values" +5/ +10MCr

---

### 2.5 Tab 3: Commerce (`F3`)
```text
+-----------------------------------------------------------------------+-----------------------------------+
| PART 1: COMMERCIAL MODULE OPERATIONS & PRICING (Max 10 Active)        | PART 2: MARKET DEMAND (16 CATS)   |
| Active Commerce Modules: [ 6 / 10 ]   Projected Net Profit: +$410k/qtr|                                   |
|-----------------------------------------------------------------------| [++ >10%] [+ 0–10%] [- <10%] [--] |
| Module Name      | Count| Last Qtr (%Use | Rev vs OpCost) | Charge  | Est. Profit| +--------+--------+--------+--------+ |
|------------------+------+---------------------------------+---------+------------+ | Cat 01 | Cat 02 | Cat 03 | Cat 04 | |
| Micro-G Lab      |  3   | 92%  | $180k vs $60k (+$120k)   | [$ 65k] | +$135k     | |  [++ ] |  [+  ] |  [-  ] |  [-- ] | |
| Orbital Hotel    |  2   | 64%  | $140k vs $90k (+$50k)    | [$ 70k] | +$50k      | +--------+--------+--------+--------+ |
| Comms Relay      |  4   | 100% | $200k vs $40k (+$160k)   | [$ 55k] | +$180k     | | Cat 05 | Cat 06 | Cat 07 | Cat 08 | |
| Alloy Foundry    |  1   | 40%  | $40k  vs $50k (-$10k)    | [$ 35k] | +$15k      | |  [+  ] |  [++ ] |  [+  ] |  [-  ] | |
| ... (up to 10)   |      |                                 |         |            | +--------+--------+--------+--------+ |
|                                                                       | | Cat 09 | Cat 10 | Cat 11 | Cat 12 | |
|                                                                       | |  [-- ] |  [-  ] |  [++ ] |  [+  ] | |
|                                                                       | +--------+--------+--------+--------+ |
|                                                                       | | Cat 13 | Cat 14 | Cat 15 | Cat 16 | |
|                                                                       | |  [+  ] |  [+  ] |  [-  ] |  [++ ] | |
|                                                                       | +--------+--------+--------+--------+ |
|                                                                       |-----------------------------------|
|                                                                       | SELECTED CATEGORY DETAIL          |
|                                                                       | Category 01: Orbital Pharma       |
|                                                                       | Demand Index:  194.4 (+18.2 / +10.3%)|
|                                                                       | Contributing Modules:             |
|                                                                       |  * Micro-G Lab (Primary)          |
|                                                                       |  * Bio-Reactor (Secondary)        |
+-----------------------------------------------------------------------+-----------------------------------+
```
- **Commerce Module Limit:** At most **10 module types** (out of 40) can be assigned to Commerce simultaneously.
- **4 Demand Change Buckets:** `> +10%` (Bright Green), `0% to +10%` (Teal/Muted Green), `0% to -10%` (Amber), `< -10%` (Red).
- Replace module names with actual modules which contribute to commerce
- Replace Cat XX with name of commerece activity
- When Cat XX selected, highlight module rows which contribute

---

### 2.6 Tab 4: Research (`F4`)
```text
+-----------------------------------------------------------------------+-----------------------------------+
| PART 1: RESEARCH MODULE ALLOCATION & FOCUS                            | PART 2: TECH AREAS (16 AREAS)     |
| Active Research Modules: [ 8 ]    Est. Research Output: +42 VP/qtr    |                                   |
|-----------------------------------------------------------------------| [Lvl 1] [Lvl 2] [Lvl 3] [Lvl 4]   |
| Module Name      | Count| Last Qtr (%Use | VP Yield vs OpCost) | Focus| +--------+--------+--------+--------+ |
|------------------+------+--------------------------------------+------+ | Tech 01| Tech 02| Tech 03| Tech 04| |
| Micro-G Lab      |  2   | 95%  | +18 VP vs $40k                | [Enh]| | [Lvl 3]| [Lvl 1]| [Lvl 2]| [Lvl 4]| |
| Deep Sensor      |  3   | 100% | +24 VP vs $45k                | [Brk]| +--------+--------+--------+--------+ |
| Bio-Reactor      |  1   | 75%  | +6 VP  vs $25k                | [Enh]| | Tech 05| Tech 06| Tech 07| Tech 08| |
| Particle Ring    |  2   | 88%  | +16 VP vs $60k                | [Brk]| | [Lvl 2]| [Lvl 2]| [Lvl 1]| [Lvl 3]| |
| ...              |      |                                      |      | +--------+--------+--------+--------+ |
|                                                                       | | Tech 09| Tech 10| Tech 11| Tech 12| |
|                                                                       | | [Lvl 1]| [Lvl 4]| [Lvl 2]| [Lvl 1]| |
|                                                                       | +--------+--------+--------+--------+ |
|                                                                       | | Tech 13| Tech 14| Tech 15| Tech 16| |
|                                                                       | | [Lvl 2]| [Lvl 1]| [Lvl 3]| [Lvl 2]| |
|                                                                       | +--------+--------+--------+--------+ |
|                                                                       |-----------------------------------|
|                                                                       | SELECTED TECH AREA DETAIL         |
|                                                                       | Tech 01: Orbital Materials        |
|                                                                       | Tech Level: Level 3 / 4           |
|                                                                       | Tech Points: 420 / 600 pts        |
|                                                                       | Contributing Modules:             |
|                                                                       |  * Micro-G Lab (Primary)          |
|                                                                       |  * Particle Ring (Secondary)      |
+-----------------------------------------------------------------------+-----------------------------------+
```
- **Research Focus Toggle:** Each active research module type toggles between **Enhancements (`[Enh]`)** and **Breakthroughs (`[Brk]`)**.
- Replace module names with actual modules that contribute to tech
- Replace tech names with 16 tech activies from game
- Selecting a tech highlights module rows which contribute

---

### 2.7 Tab 5: Probes (`F5`)
```text
+---------------------------------------------------------------------------------------------------+
| ACTIVE & TRANSIT PROBES (4 Active)                                             [+ Launch Probe]   |
|---------------------------------------------------------------------------------------------------|
| Probe ID / Name     | Dir         | Planet / Body | Orbit         | ETA / Status                  |
|---------------------+-------------+---------------+---------------+-------------------------------|
| Pioneer-IV          | Outbound -> | Mars          | Low Orbit     | 2 Quarters (Q1 2035)          |
| Surveyor-02         | On Station  | Europa        | High Orbit    | Active (Transmitting Data)    |
| Helios-1            | Inbound  <- | Venus         | Aerobraking   | 1 Quarter  (Q4 2034)          |
| DeepScan-7          | Outbound -> | Titan         | Polar Orbit   | 5 Quarters (Q4 2035)          |
+---------------------------------------------------------------------------------------------------+
```
- **`[+ Launch Probe]` Modal:** Opens a centered two-column popup with a **Planets/Moons/Orbits Tree** on the left and **Launch Cost, Transit ETA, & Confirm Launch** on the right.
- Add a way to name Probes
- Confirm Orbit types, Status text
---

### 2.8 Tab 6: Leaderboard (`F6`)
```text
+-------------------------------------------------------+-------------------------------------------+
| PART 1: TECH LEVEL COMPARISON (16 AREAS)              | PART 2: OVERALL STANDINGS & MISSION RULES |
| Legend: [ ] Lvl 1  [░] Lvl 2  [▒] Lvl 3  [█] Lvl 4    |                                           |
|-------------------------------------------------------| --- SCENARIO: COMMERCIAL DOMINANCE ---    |
| Technology Area       | You   | Rival A | Rival B | R-C| Target: First to 1,000 Combined Score      |
|-----------------------+-------+---------+---------+----+ (Mission Weight: 60% | Tech Weight: 40%) |
| 01. Orbital Materials | [█ 4] |  [▒ 3]  |  [░ 2]  |[ 1]|                                           |
| 02. Micro-G Pharma    | [▒ 3] |  [█ 4]  |  [░ 2]  |[░ 2]| --- PLAYER RANKINGS ---                   |
| 03. Deep Telemetry    | [░ 2] |  [░ 2]  |  [▒ 3]  |[ 1]|                                           |
| ... (16 rows total)   |       |         |         |    | #1  [You] Orbital Corp                    |
| 16. Heavy Lift Tech   | [░ 2] |  [░ 2]  |  [ 1]   |[ 1]|     Tech Score:    410 pts                |
|                       |       |         |         |    |     Mission Score: 485 pts                |
|                       |       |         |         |    |     Total Score:   895 / 1,000  [89.5%]   |
+-----------------------+-------+---------+---------+----+-------------------------------------------+
```

---

### 2.9 Modal Overlay: Mini Encyclopedia (`[? Encyclopedia]`)
- **Size & Position:** Centered floating window (`~70%` viewport width, `~75%` viewport height) accessible from any screen or via `[?]` context buttons.
- **Structure:** Two-column split with a searchable topic tree on the left (**Planets & Orbits**, **40 Station Modules**, **16 Tech Areas**, **16 Commerce Categories**, **Rules**) and formatted descriptions, stat tables, and module port diagrams on the right.
- Exact contents TBD, based on game tables.
---

### 2.10 Network Game (`Network`, `Lobby`, Players window)
Title: a button "Network Game" under "Load Game". The Network screen has "Your name", "Host a new game" and "Host a saved game", then "Join" with "Code", the list "Games on this network" (a button per game, "None found." when empty), "Address" and "Join". Below it "Messages and codes are not encrypted.", "Connecting..." while it connects, and "Rejoin", "Leave" and "Back".
```text
+---------------------------------------------------------------------------------------------------+
| NETWORK GAME                                                                                      |
| Your name [ Orbital Corp        ]                                                                 |
| [ Host a new game ]  [ Host a saved game ]                                                        |
| JOIN   Code [ ABC123 ]                                                                            |
| +---------------------------------------------------------------------------------------------+   |
| | Ann's game, Mars Rescue, 2 seats open, running                                              |   |
| +---------------------------------------------------------------------------------------------+   |
| Address [ 192.168.1.20      ]  [ Join ]                                                           |
| Messages and codes are not encrypted.                                                             |
| [ Back ]                                                                                          |
+---------------------------------------------------------------------------------------------------+
```
- **Host form:** the New Game form with "Open lobby" for "Start", the Human slots as seats for people, "Network games use the rebalanced rules." in place of the two boxes, and "Turn timer": Off, 2 min, 5 min, 10 min, 15 min, 30 min.
- **Lobby:** "Lobby", the code in large letters, the address lines, "Seats" ("Slot 2: Ann is here", "open", "Ann is away"). The host has "Release seat" per seat and "Start" (greyed while a seat is open, always for a saved game); all have "Leave".
- **Relay** (a tick box "Also through a relay" on the host form, and "Join" with "Relay" or "Address" as its choice): "Relay" (the name, `name` or `name:port`) and "Relay key" (typed as dots; the box starts ticked when a key was kept, with "The key is kept in a file as plain text."). Under both: "Messages, code and key are not encrypted. The relay can read them." Joining through it needs no key: "Type the relay's name and press Join." or "Press Join to reach the game through the relay.". On the lobby, one line per link: "Relay <name>: connecting", then "open" or the relay's answer ("Wrong relay key.", "No game with this code.", "The relay is full.", "This relay has another version.", "This code is in use."). A relay that is not named says "Relay: none is named, so this game is not on one.". A lost link says "The connection to the relay is lost." and is tried again.
- **Top bar in a game:** the player's name instead of the selector, "Players", "End Quarter" for "Next Quarter", "Save Game" for the host only, and "Time left m:ss" when a timer runs.
- **Players window** (opens after End Quarter): one line per person, "playing", "has ended", "away", "ended by the host" or "a computer stands in". "Take back" for oneself. The host has "End with moves so far", "Computer plays", "Wait for them" and "Release seat" per seat. "Close".
- A command after End Quarter is refused with "You have ended the quarter. Take it back to change something."
- **Leaving:** "Main Menu" (in the foot of every page, and beside the result on Standings) and closing the window ask "Leave the network game?", with "Leave" and "Cancel". For the host the question adds "This ends the game for everybody." and "It is saved by itself. Save and Leave also saves it to a file you choose.", and the first key is "Save and Leave": the game goes on until the file is written. Standings' "Restart mission" and "Play on" are the host's only.
