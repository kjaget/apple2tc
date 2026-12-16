# EOS: rules stated in the manual, as hypotheses

Status: P7 (T5), 2026-12-16. Source: `eos.pdf` (15 PDF pages), read from page
images (`pdftoppm -r 110 -png`), every number taken from the image, not from the
OCR text. "PDF p." is the page of `eos.pdf`; the printed page number is one lower.

These are **claims of the manual, not facts about the game.** The disk is what the
game uses (`notes/manual-differences.md`). Every row is a `hypothesis` (a statement
of the manual, with the reason to test it) and `status open`; a later reader marks
it `confirmed`, `refuted` or `open` against the code or a run. The evidence column
says what to look at; no row was measured.

Left out on purpose: the module values of Appendix A (P3, `modules.tsv`), and the
points of `manual-differences.md` (rows 1-10: Life B, Long Connector, Chemical Lab,
Settlement Life, Mass Driver, Space Hospital values; the Probe slot; the Research
end date; the Mars Rescue cash; the mission briefing wording). The manual says
**nothing** about how a quarter is settled (income formula, upkeep amounts, the
events, the computer player's play, how Mission Points are counted); those rules
cannot come from the manual, and the turn group below holds only what it does say.

Columns: `confidence` is `hypothesis` throughout; `evidence` is how to see it
again (screen ops are those of `notes/screens.md` section 5).

## 1. Turn

| id | Statement | PDF p. | Status | Confidence | Evidence |
| --- | --- | --- | --- | --- | --- |
| HT1 | A mission begins in Spring 1996 and time passes in fiscal quarters (four a year). | 2, 13 | open | hypothesis | the quarter counter at mission start (screen op 3A, "It is now ..."); advance four times |
| HT2 | In a mission with a time limit, the game runs until the *beginning* of the final quarter; no player acts in the final quarter itself. | 2 | open | hypothesis | the quarter-end code (`5E`, `30`, `61`/`69`) at the last quarter of a limited mission; a run to the end of Research |
| HT3 | Players may take their turns in any order, and a player may act again after the others have acted; nothing forces all players to act before the quarter ends. | 2 | open | hypothesis | press Next Quarter (op 3A) with one player not yet visited, in a run with two players |
| HT4 | The quarter ends only when a player selects Next Quarter from the Players menu (Tools, Players); there is no other quarter clock. | 3, 4 | open | hypothesis | no quarter-end call outside the Next Quarter handler of op 3A |
| HT5 | The Income Summary reports four things: profit of the last quarter, operating expenses, money in the bank, and total cash available. | 3 | open | hypothesis | op 57 text and the values it formats |
| HT6 | EOS News is a View item that reports research and commerce developments; its text changes from quarter to quarter. | 3, 7 | open | hypothesis | op 69 text before and after a quarter end |
| HT7 | Modules set to Inactive produce neither income nor technology; modules in Commerce or Research have operating costs that are charged each quarter. | 5 | open | hypothesis | cash before and after a quarter end with one module of each state (screen op 47) |
| HT8 | A player whose operating costs exceed the cash and bank money runs "out of money" and heads for bankruptcy; the manual gives no rule or number. | 4, 14 | open | hypothesis | a run with a negative balance; look for a branch that tests cash against zero at quarter end |
| HT9 | Computer players take their actions by themselves when the quarter ends; the manual only says they may be added as opponents, at any time. | 2 | open | hypothesis | a Computer player type (op 3B): do its stations or cash change at Next Quarter without any input |
| HT10 | Who Is Winning lists, for every player, the tech levels and the Mission Points; the standing in Research and in Shuttle! is the technology points. | 7, 13 | open | hypothesis | op 61 text; compare the figures with the tech table after a quarter |
| HT11 | In Dry Dock, Lunar Base and Space Colony the first player to complete the named station wins at once; in Mars Rescue the target is a Space Hospital in Mars orbit; in Search For Life, discoveries are reported over ten years. | 13 | open | hypothesis | the code run when a station is completed (classes of op 41/47 deliveries); the end-of-mission texts |
| HT12 | Lunar Base awards more Mission Points for fuel bases and ore mines than for the base alone. | 13 | open | hypothesis | the Mission Points table, compared for a settlement, a fuel depot and an ore mine |
| HT13 | Probe data and discoveries are worth Mission Points, "on which your success is based". | 6 | open | hypothesis | Mission Points before and after a probe delivers data |

## 2. Construction

| id | Statement | PDF p. | Status | Confidence | Evidence |
| --- | --- | --- | --- | --- | --- |
| HC1 | A basic working station needs one each of Command, Logistics, Life, Galley and Gym, Station Power (or Solar Collector) and a Long or Short Connector. | 3, 4 | open | hypothesis | `records.py` modules; the support test run at Life/Pwr (op 44) on such a station |
| HC2 | Those six modules leave at least 4 excess Life, 24 excess GGym and 15 excess Power for commerce and research modules. | 4 | open | hypothesis | op 44 values for the six-module station with the smallest options; the Appendix A columns summed (P3) |
| HC3 | A player can work on at most 32 stations. | 4 | open | hypothesis | op 40 slot count; the station table size |
| HC4 | The first module can go anywhere in the grid; every later module must join a connection node of the station. | 4, 5 | open | hypothesis | place a second module away from the first (op 45): the "Did not place module" message (op 48) |
| HC5 | A module rotates in steps of 90 degrees (Rotate It) before it is placed. | 4 | open | hypothesis | op 45 rotate value cycles through four states |
| HC6 | A module is bought when it is placed, not when it is looked at under New Module; looking at it shows picture, price, support needs and cash on hand. | 4 | open | hypothesis | cash before and after op 35/37 and after op 45 |
| HC7 | New Module lists only modules whose technology requirement is met; new ones appear as the tech level rises. | 4 | open | hypothesis | the module list (op 37) before and after a tech level rises |
| HC8 | A placed module cannot be removed. | 3, 5 | open | hypothesis | no handler that clears a grid cell once the module is placed |
| HC9 | A support module has two states (Inactive, Active); other modules have three (Inactive, Commerce, Research); a key press (G) sets all modules of one type at once. | 3, 5 | open | hypothesis | op 47 item set for a support and a non-support module |
| HC10 | The grid can be shifted one square per press (Up, Down, Left, Right), never out of the station grid. | 7 | open | hypothesis | op 6D with the station at the grid edge |
| HC11 | With a station on screen the Tools menu gains three items: the station icon (class, size, crew statistics, orbit location, start date of construction), Place Mod and Life/Pwr. | 4 | open | hypothesis | op 31 slot 9 and the items it lists (ops 42, 45, 44) |
| HC12 | Class 2 is Command plus Logistics; Free Form is a station with no module. | 12 | open | hypothesis | the class code at the station record for those two cases (op 42) |
| HC13 | Class 1 needs enough modules to qualify for two or more of the five specialised classes. | 12 | open | hypothesis | the class test for a station that qualifies for one class only, then two |
| HC14 | Sci Lab needs 7 modules from Energy Platform, Chemical Lab, Computer Lab, Space Telescope, Weather Center. | 12 | open | hypothesis | the class counter for the five listed modules |
| HC15 | Com Base needs 7 modules from Communications and Deep Space Relay. | 12 | open | hypothesis | same, for the two listed modules |
| HC16 | Life Sci needs 7 modules from Resource Platform, Forestry Lab, Agriculture Lab, Biology Lab, Pharmaceutical Lab. | 12 | open | hypothesis | same, for the five listed modules |
| HC17 | Trans Base needs 3 Shuttle Ports or 7 Space Tugs. | 12 | open | hypothesis | same; the two thresholds differ |
| HC18 | Const Base needs 7 modules from Space Alloys Lab, Fabrication Lab, Building Platform. | 12 | open | hypothesis | same, for the three listed modules |
| HC19 | Each Trans Base lets a player begin one extra new station per quarter. | 13 | open | hypothesis | op 40 "empty slot buys a license" count per quarter, with and without a Trans Base |
| HC20 | A Cargoliner is a Class 1 or 2 station with one Propulsion module, open docking ports, and a working Dry Dock. | 8, 12 | open | hypothesis | the checks run when the class Cargoliner is chosen (op 35 Advanced page) |
| HC21 | Advanced stations are complete when cargo modules are delivered: Space Hospital 12 modules; Dry Dock 20. | 12 | open | hypothesis | the delivery counters (op 47 "Deliver") for the two classes |
| HC22 | Settlement needs 4 Settlement Life and 8 Settlement Power modules at a planet or moon. | 12 | open | hypothesis | same, class Settlement |
| HC23 | Ore Mine needs 4 Settlement Life, 8 Settlement Power, 8 Mine/Ore and 16 Mass Driver modules at a planet or moon. | 12 | open | hypothesis | same, class Ore Mine |
| HC24 | Fuel Depot needs 4 Settlement Life, 8 Settlement Power and 8 Mine/Ore modules at a planet or moon. | 12 | open | hypothesis | same, class Fuel Depot |
| HC25 | Catcher needs 8 Catcher modules; Materials Plant 32; Fabrication Plant 40. | 12 | open | hypothesis | same, three classes |
| HC26 | Jupiter Explorer needs 15 Jupiter Explorer modules delivered to Low Earth orbit and a functioning Dry Dock. | 12 | open | hypothesis | same, class Jupiter Explorer |
| HC27 | Space Colony needs 100 Space Colony cargo modules and 40 tons of processed ore (Appendix B). Chapter 2 gives it the other way round (100 units of ore, 40 cargo modules, PDF p.9); only one of the two can be the game's rule. | 9, 12 | open | hypothesis | the two thresholds in the Space Colony completion test |
| HC28 | Stations in Low Earth orbit receive cargo directly (New Module, the proper module, Deliver); elsewhere a Cargoliner must carry it. | 8, 12 | open | hypothesis | op 47 "Deliver" in Earth orbit versus another location |
| HC29 | A station's advanced class and destination can be changed until a module has been delivered; after that they are fixed. | 8 | open | hypothesis | change the class (op 42/35) before and after a delivery |
| HC30 | Settlements are placed on the surface; other advanced stations are placed in orbit automatically. | 8 | open | hypothesis | the location field of the station record after choosing each class |
| HC31 | A Cargoliner gets 20 fuel units on completion and 20 again each time it returns to Earth orbit; it spends about 10 units per planet and 2 per moon escaping a gravity well. | 8 | open | hypothesis | the fuel field in the station record; a flight to a planet and to a moon |
| HC32 | A Cargoliner refuels away from Earth by staying one quarter at a world that has a fuel settlement. | 8 | open | hypothesis | the fuel field before and after a quarter at a fuel depot |
| HC33 | Once a destination is set the Cargoliner is launched and cannot be recalled or changed before it arrives. | 8 | open | hypothesis | op 31/36 with a Cargoliner in flight: no destination change offered |
| HC34 | On arrival the cargo is directed automatically to a station or settlement there; Deliver (with G) delivers all cargo of one type. | 8 | open | hypothesis | the cargo counters of the Cargoliner and of the target at arrival |
| HC35 | A Cargoliner returned to Earth becomes a modular station again (New Class, Class 2) to be reloaded. | 8 | open | hypothesis | op 42 class list on a Cargoliner at Earth |
| HC36 | Each quarter a Mine yields 1 ore unit; a Catcher moves 1; the Materials Plant and the Fabrication Plant each process 4. Delivery to the colony is automatic once the chain is complete. | 9, 13 | open | hypothesis | the ore counters over one quarter in a Space Colony mission |
| HC37 | The Dry Dock hint: a player needs at least 200 credits to buy the Dry Dock cargo. | 14 | open | hypothesis | the Dry Dock cargo prices (modules.tsv) times 20, against 200.0 |
| HC38 | The Mars Rescue hint: at least 900 credits are needed to build the Cargoliner and the Space Hospital modules. | 14 | open | hypothesis | the module prices of the Propulsion, Space Hospital (12) and the support set, summed |
| HC39 | The Lunar Base hint: at least 300 credits to build the Cargoliner with Settlement Life and Power modules. | 14 | open | hypothesis | the module prices of the Propulsion, 4 Settlement Life, 8 Settlement Power, summed |

## 3. Activities (commerce and charging, research, probes, shuttles)

| id | Statement | PDF p. | Status | Confidence | Evidence |
| --- | --- | --- | --- | --- | --- |
| HA1 | Each activity's demand index starts at 200. | 5 | open | hypothesis | the activity table at mission start (Activity Library 73, or the table in RAM) |
| HA2 | The price a commerce module can reasonably charge scales with the demand indices of the activities it affects: if both Science and Materials are at 400 the price can double for a Chemical Lab; at 100 it is half the base charge (factor index/200). | 5 | open | hypothesis | the price offered or the use percentage at op 50 at different indices; Base Charge from `modules.tsv` |
| HA3 | Percentage Use of commerce modules never reaches 100% once the modules devoted to an activity supply more than the market needs. | 5 | open | hypothesis | op 50 use percentage in a run with many modules on one activity |
| HA4 | A competitor's lower price takes away use percentage from a player's modules. | 5 | open | hypothesis | two players, same module, different Chrg Up/Dn settings (op 50); use percentages after the quarter |
| HA5 | Commerce shows seven values per module type: Percentage Use of last quarter, current price, modules in commerce, income at 100% use, income received, total operating cost, profit. | 5 | open | hypothesis | the strings and fields drawn by op 50 |
| HA6 | Activities shows, for each activity, the demand index and its movement over the last quarter (up or down), with a colour code for the demand. | 5 | open | hypothesis | op 38 and its Activities screen; the index before and after a quarter |
| HA7 | Every 10 credits spent on advertising one activity raises the player's Percentage Use by 1% and lowers each competitor's by 1%. | 5 | open | hypothesis | cash and use percentage before and after an advertising purchase |
| HA8 | Advertising cannot raise a player's use percentage, or lower an opponent's, by more than 50%. | 5 | open | hypothesis | the clamp in the advertising routine; 51 steps of 10 credits |
| HA9 | The money spent on advertising keeps the ad running for the rest of the mission (a one-time payment). | 5 | open | hypothesis | the ad record after two quarters; cash does not fall again |
| HA10 | Advertising is available only when the Ads toggle is on. | 5, 7 | open | hypothesis | the Activities screen with Ads on and off (op 33 toggle) |
| HA11 | Research shows, per module type: modules in research, operating cost per module, total operating cost, enhancements and breakthroughs of the last quarter, and icons for the totals. | 5 | open | hypothesis | the fields drawn by op 52 |
| HA12 | Research can be set to Enhancements (common, reliable) or Breakthroughs (riskier but worth more). | 5 | open | hypothesis | the goal toggle at op 52 and the result frequencies over many quarters |
| HA13 | A breakthrough is worth four times the technology points of an enhancement. | 5 | open | hypothesis | the tech points added by one of each at a quarter end |
| HA14 | Research by one module type earns tech points in several activity classes; the share in an activity depends on how many module types can contribute to research in that class. | 5, 6 | open | hypothesis | the per-activity tech table (technology records, byte `$2C` of `notes/data.md` 1.3) against the module-to-activity columns |
| HA15 | Research Activities shows each research category's tech level, accumulated tech points, the modules that affect it and the sponsors. | 6 | open | hypothesis | the Activities screen of op 52 |
| HA16 | A Sci Lab station raises the chance of breakthroughs; a Const Base raises it for Materials, Fabrication and Construction. | 13 | open | hypothesis | the breakthrough chance with and without such stations |
| HA17 | A Life Sci station increases the use percentage of all modules engaged in commerce. | 13 | open | hypothesis | use percentages at quarter end with and without a Life Sci station |
| HA18 | With Sponsors on, a player responsible for more than 50% of the research in an activity may have a sponsor pay the operating costs of all that player's research modules in it. | 7 | open | hypothesis | the sponsor record and cash at quarter end, with 51% and 49% of the research |
| HA19 | Probes are launched with Launch Probe, then New Planet, then a destination chosen from the Planets menu. | 6 | open | hypothesis | op 64 then op 36 (a run of probes) |
| HA20 | A Communications Base is required to receive probe data. | 6 | open | hypothesis | discoveries recorded with and without a Com Base |
| HA21 | A Com Base handles 7 probes or 3 stations as far as Jupiter; for Saturn and beyond a Com Base in the Jupiter system is needed. | 13 | open | hypothesis | the probe count limit at launch; a probe to Saturn with and without a Jupiter base |
| HA22 | Discoveries per effort rise in this order: probe, Jupiter Explorer, Cargoliner with enough labs for Sci Lab, Life Sci or Const Base, settlement. | 9 | open | hypothesis | the discovery counters per quarter in Search For Life for each source |
| HA23 | A Jupiter Explorer travels twice as fast as a Cargoliner or a probe and never needs fuel; it needs a Dry Dock, and a Com Base to receive data from Mercury to Jupiter. | 9 | open | hypothesis | flight time fields for the three vehicles; the fuel field |
| HA24 | With Shuttles on, a module is bought in one quarter, loaded on a shuttle for a later quarter, and used in the quarter of delivery. | 6 | open | hypothesis | op 65, op 66 and the module list (op 37) over three quarters |
| HA25 | A shuttle mission has a name and number (Enterprise 100 is the 100th flight), launch date, owner and free cargo space; each unit of space holds one ton and a module takes its mass in units (module mass in Appendix A). | 6 | open | hypothesis | the schedule at op 65; free space before and after Load Module (op 66) |
| HA26 | With Shuttles on, only modules delivered this quarter can be placed; modules not placed that quarter are lost (but may be traded or sold to competitors). | 6 | open | hypothesis | placing and not placing a delivered module, then the next quarter |
| HA27 | With Shuttles off, cargo transport and delivery are scheduled automatically and are not restricted. | 7 | open | hypothesis | buy a module with the toggle off and place it in the same quarter |

## 4. Finance (bank, loans, trade)

| id | Statement | PDF p. | Status | Confidence | Evidence |
| --- | --- | --- | --- | --- | --- |
| HF1 | A savings deposit earns 7% interest per quarter. | 6 | open | hypothesis | bank balance before and after a quarter end (op 56 Deposit) |
| HF2 | A loan costs 10% interest per quarter. | 6 | open | hypothesis | loan balance before and after a quarter end (op 56 Make Loan) |
| HF3 | A player's loan limit depends on the player's income. | 4, 6 | open | hypothesis | the maximum of op 56 Make Loan with different incomes |
| HF4 | All loans must be repaid before a license for a new station is granted. | 6 | open | hypothesis | choose an empty slot at op 40 with an open loan |
| HF5 | Idle money should be put in the bank at the end of a turn to collect interest: interest is paid on the deposit at the quarter end (not per turn). | 3, 6 | open | hypothesis | two deposits within one quarter and the interest at the next quarter end |
| HF6 | Trade lets a player give modules, technology points or cash to a competitor; the game takes no payment in return. | 7 | open | hypothesis | cash totals of both players before and after a trade (ops 6A, 6B, 6C, 6E) |
| HF7 | Technology points are traded per activity: pick the activity in research, then Trade Technology, an amount and a player. | 7 | open | hypothesis | op 6B then op 6E; the per-activity tech points of both players |
| HF8 | Trading modules uses the module chosen in New Module of the Stations menu, then Trade Modules, Trade Now, and the recipient. | 7 | open | hypothesis | op 40, op 35, then op 6A and 6E, the module count of both players |
| HF9 | A Space Director may be forced to pay a module's operating cost out of the bank when all modules are in research and income is zero (Dry Dock hint). | 14 | open | hypothesis | the cash and bank balances over a quarter with every module in research |

## 5. Setup and storage

| id | Statement | PDF p. | Status | Confidence | Evidence |
| --- | --- | --- | --- | --- | --- |
| HS1 | A mission disk is created before play, and a mission is then chosen from a menu of seven (Research recommended as the shortest). | 2 | open | hypothesis | op 5B, op 5C ("Make M-Disk") and the mission list (`notes/screens.md` section 2) |
| HS2 | Up to four players take part; each human player is a New Player, the other positions are Computer or ignored. | 2 | open | hypothesis | op 3A, 3B, four player slots |
| HS3 | New human or computer players can be added at any time with the Players menu. | 2 | open | hypothesis | choose an empty slot of op 3A in a later quarter |
| HS4 | Save Game writes the mission data to the mission disk. | 7 | open | hypothesis | op 5D (disk write) on the d3 mission disk image |
| HS5 | A mission disk holds the data of the current mission only (one saved game per disk). | 7 | open | hypothesis | save twice, with a second mission, on one disk |
| HS6 | The Shuttles option can be switched on at any time and is available in every mission. | 6 | open | hypothesis | op 33 toggle at quarter 1 and at a later quarter |
| HS7 | The Goodies toggles (Shuttles, Sponsors, Ads, Sound) show the opposite of the present state ("Shuttles Off" when on). | 7 | open | hypothesis | op 33 text after each press |
| HS8 | The screen has four windows: menu bar (upper left), information window (upper right), station window (lower left), command window (lower right). | 2 | open | hypothesis | the window rectangles in the screen code (`notes/screens.md` section 1) |
| HS9 | Ten command menus exist; seven are reached from Tools (Players, Stations, Commerce, Research, Probes, Shuttles, Planets), Goodies and View from the upper-left window; the menus list only the options available. | 4 | open | hypothesis | op 31 slots and op 39 items; options absent when unavailable |

## 6. Words of the manual and the screen ops

`notes/screens.md` section 2 (tree) and section 5 (ops). "Clear" means one op fits
the words; "weak" means a guess to check.

| Manual words (PDF p.) | Screen op | Match |
| --- | --- | --- |
| Tools (4) | 31 `screen_tools` | clear |
| Goodies (6) | 33 `screen_goodies` | clear |
| View (7) | 34 `screen_view` | clear |
| Players, Next Quarter (4) | 3A `screen_players` | clear |
| New Player, Computer (2) | 3B `screen_player_type` | clear |
| Stations, "What space station" (4) | 40 `screen_stations` | clear |
| the station grid, Place module (4, 5) | 41 `screen_station_grid` | clear |
| the current-station icon, New Class (4, 8) | 42 `screen_class_info` | clear |
| New Module, Modular / Advanced (4, 8) | 35 `screen_new_module` | clear |
| the module list, Tools Menu, More (4) | 37 `screen_module_list` | clear |
| Place Mod, Place..., Rotate It (4) | 45 `screen_place_module` | clear |
| Life/Pwr, GGym, Power (4) | 44 `screen_life_galley` | clear |
| Use for: Inactive, Commerce, Research (3, 5), Deliver (8) | 47 `screen_module_use` | clear |
| the message when a module cannot be placed (not in the manual) | 48 `screen_place_failed` | none in manual |
| Commerce, Percentage Use, Chrg Up/Dn (5) | 50 `screen_charging` | clear |
| Research, Enhancements, Breakthroughs (5) | 52 `screen_research` | clear |
| Activities sub-menu, Advertising (5) | 38 `screen_modules_activities` | weak (38 is a hypothesis in `screens.md`) |
| Probes, Launch Probe (6) | 64 `screen_probes` | clear |
| Planets, New Planet (6) | 36 `screen_pick_world` | weak (36 is a hypothesis) |
| Shuttles, launch schedule (6) | 65 `screen_shuttles` | clear |
| Load Module (6) | 66 `screen_load_module` | clear |
| EOS Bank, Deposit, Loans (6) | 56 `screen_eos_bank` | clear |
| Trade Modules (7) | 6A `screen_trade_mods` | clear (never drawn) |
| Trade Technology (7) | 6B `screen_trade_tech` | clear |
| Trade Cash (7) | 6C `screen_trade_cash` | clear (never selected) |
| the recipient of a trade (7) | 6E `screen_trade_with` | clear |
| Station Up, Down, Left, Right (7) | 6D `scroll_station` | clear (hypothesis in `screens.md`) |
| Save Game (7) | 5D `save_game` | clear (hypothesis in `screens.md`) |
| Who is Winning (7) | 61 `screen_who_winning` | clear |
| EOS News (7) | 69 (tree, section 2) | clear |
| Income Summary (7) | 57 `screen_income_summary` | clear |
| Mission Goal, Class, Orbit, Module, Activity Library (7) | 6F, 70, 71, 72, 73 (tree, section 2) | clear by name |
| Station Summary, Module Summary (7) | 76, 77 (tree, section 2) | clear by name |
| New Game, mission list (2) | 5B, 5C | clear |
| Shuttles / Sponsors / Ads / Sound On-Off (6-7) | toggles of 33 (no own op) | clear |
