# EOS network play: notes on trading

Notes of 2026-12-23 for whoever plans the network game. Nothing here is built, and no phase has it yet. The user asked how trades between
people should work without bringing back an advantage of the seat, and whether computer players should trade. The answers below are
recommendations; the last section says what the user still has to decide.

## What is there

* **The plan for play** (user, 2026-12-23): one person against computers now, several people over a network later. Several people at one
  screen are no concern.
* **Phase P15** (`2026-12-23-eos-p15-balance-rules-plan.md`, sections 3.4 and 3.5) makes all players move at the same time. Each player
  can play a quarter on a private copy of the state; the host then plays all commands and settles once. Ads count at the end of the
  quarter. A gift leaves the giver at once and arrives at the start of the next quarter.
* **The host has to play the computers.** The Expert plans with floating point, so two builds of the program could come to different turns
  from the same state (P14 T9).
* **The original's trades are gifts.** The manual (page 7) lets a player give modules, technology or cash to a competitor and says "EOS
  does not police the payment portion of trades. It's up to you to collect your payment." Giving technology copies it: the receiver's
  level rises, at most to the giver's own, and the giver loses nothing. The original's computers never give anything.

## Recommendation

1. **Offers are made and answered during the quarter; the goods arrive at its end.** An offer names the partner, what the sender gives and
   what the sender wants for it: cash, ready modules, a technology. The partner sees it at once and accepts, declines or sends another
   offer in its place. The sender can take it back.
2. **What is offered is set aside**: the sender's part when the offer is made, the partner's when it is accepted. So an accepted offer can
   always be carried out, and it is binding.
3. **Both parts arrive together at the start of the next quarter**, where P15 delivers gifts. Nobody can use, sell or pass on in the same
   quarter what a trade brings, so neither the seat nor a fast hand gives an advantage. A trade in the last quarter brings nothing.
4. **An offer that is still open when the quarter ends lapses before the settlement**, and its goods are back in time for it. Otherwise an
   offer could save a module that is lost at the end of the quarter with Shuttles on.
5. **A player who has ended the quarter can take that back** while somebody else still plays, to answer a late offer.
6. **Only the two partners see an offer.** The other moves of a quarter stay hidden, as P15 plans it.
7. **Gifts without a return stay.** They allow trade on credit, with the risk the manual describes.
8. **Technology needs a limit, in trades and in gifts:** a player receives at most one technology per quarter, and it raises the level to
   D 00 at most, the last level that unlocks a module. Cash and modules need no limit, because the partner gains only what the giver
   loses. (P15 leaves gifts of technology without a limit.)
9. **Computers do not trade**, as in the original. The page offers only people as partners and says so.

## Why technology needs a limit

Four equal good players; two of them give each other technology after every quarter. Wins of each of the two / of each of the others, %:

| | 8 quarters | 16 quarters | 24 quarters |
| --- | ---: | ---: | ---: |
| nobody trades | 25 / 27 | 26 / 26 | 27 / 25 |
| the two give each other everything | 36 / 16 | 48 / 4 | 54 / 0 |
| everything up to D 00 | 36 / 16 | 38 / 13 | 37 / 15 |
| one technology per quarter | 28 / 25 | 36 / 16 | 42 / 10 |
| **one technology per quarter, up to D 00** | 28 / 25 | 32 / 19 | 32 / 20 |
| all four give each other everything | 28 / 26 | 28 / 25 | 28 / 28 |

Without a limit two friends win almost every longer game, at no cost. With both limits an alliance still helps, but it no longer decides
the game. A pair that also splits the research between them does no better (16 quarters: 47 / 4 without a limit, 33 / 18 with both).

## Why computers should not trade

One person against three computers of one level. Wins of the person, %, a good player / one with random useful modules:

| 8 quarters | Average | Skilled | Expert |
| --- | ---: | ---: | ---: |
| nobody trades | 92 / 40 | 80 / 16 | 35 / 2 |
| all four give each other all technology | 91 / 39 | 79 / 15 | 23 / 2 |
| the person gets all technology and gives nothing | 99 / 74 | 94 / 46 | 81 / 19 |

| 16 quarters | Average | Skilled | Expert |
| --- | ---: | ---: | ---: |
| nobody trades | 97 / 46 | 93 / 26 | 18 / 0 |
| all four give each other all technology | 99 / 57 | 96 / 35 | 2 / 0 |
| the person gets all technology and gives nothing | 100 / 82 | 99 / 72 | 43 / 2 |

A fair exchange changes little against Average and Skilled (in 24 quarters the weaker person even loses by it) and makes the Expert stronger.
A one-sided exchange makes Average and Skilled weaker than the level below them, and the Expert in 8 quarters about as weak as Skilled. So
trading with computers has little to give, and every mistake in how a computer judges an offer would become the best move of the game.

If computers shall trade one day, begin with the Expert: it can plan its game with and without an offer, and accept only what helps it
more than the partner. Measure that with the balance tool before it goes into the game.

## How far to trust the numbers

* Trial of 2026-12-23 with a copy of the balance tool: 400, 240 and 120 games for 8, 16 and 24 quarters, so allow about 6 points, for 24
  quarters 9. A tie counts for each of the winners.
* The rules of P14 and P15 as the tool had them that day, Shuttles off. Missions with a goal were not tried.
* The players do not plan with the trades they will get. People who do will gain more from them.
* Trades of cash and modules were not tried.
* Patch, scripts and results: `/home/ubuntu/eos/p15-work/trade-trial/` (outside the repository).

## For the user to decide, when the network game is planned

* The limit on technology. It would belong to "Rebalanced"; an unticked game would trade technology freely, as the original does.
* Whether the others learn, at the start of the next quarter, that two players have traded. Recommended: no.
