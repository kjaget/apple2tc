# EOS: the finance group read (P7 T14)

Bank (op 56), trade (ops 6A, 6B, 6C, 6E) and the income figures the bank
draws. Listings: `tools/re/view.py dis --image <image> [--bank 2] --from A --to B --symbols <syms> --ops decoded/eos/kb/ops.tsv`
(images named in the rows). All statuses are `inferred` from the code unless
a row says `observed`. The additions to `labels.tsv`, `subsys.add.tsv`,
`vars.tsv` and the manual table are merged later.

## 1. Summary

* **Bank (op 56, bank 2 `$DB6E`)**: the four dossiers of `$DB6E` are one routine
  (the listings `$DB6E-$DF00` of I2fe4b65e, I1f5ff73b, I105bc615, I05c1e3bf and
  I4670207f are identical); they differ in what the runs reached. Argument 0
  draws (after `$DEF6`, which computes the figures), nonzero handles a choice.
  Slot 8 cells 0-3 choose the mode (Deposit, Withdrawal, Pay Loan, Make Loan),
  cell 4 leaves. Slot 7 is a keypad: cell `$00` Up, `$10` Dn, `$20` Ok.
* **The money moves are four u32be fields**: cash `$F012` (`$F014` is its low
  half), savings `$F01A`, loans `$F01E`, loan limit `$D0F4`. No interest is
  applied here; `7%` and `10%` are only text.
* **The loan limit** is `max(500, last quarter's profit / 5)`, in tenths: 50.0
  credits for a player without income (observed 500 at node 771).
* **Trade** gives to any of four players with no payment back: cash (6C), one
  ready module (6A), a tech level (6B); op 6E picks the recipient and applies it.
* The earlier reading in `vars.tsv` that `$D0D8` is the amount of a Make Loan is
  wrong: node 771 has `$DB6D` = 0 (Deposit); the same keypad serves all four modes.

## 2. Routines

| key | name | subsys | confidence | what |
| --- | --- | --- | --- | --- |
| `ram:DB6E:2:4a2e2a35` | `handle_bank_screen` | economy | inferred | op 56 handler (see 4.1-4.4) |
| `ram:DB6E:2:e77ecfe3` | `handle_bank_screen` | economy | inferred | same bytes, fewer paths reached |
| `ram:DB6E:2:8bfb91c0` | `handle_bank_screen` | economy | inferred | same bytes |
| `ram:DB6E:2:3cc34b55` | `handle_bank_screen` | economy | inferred | same bytes (28-byte prefix reached) |
| `ram:DBB5:2:6e340b9c` | - | ui | inferred | `$DBB5` draws the balance panel and the slot 8 menu |
| `ram:DBB5:2:e3b0c442` | - | ui | inferred | the same entry, 0 bytes seen |
| `d3:0F:01:8C` | `trade_module` | economy | inferred | op 6A |
| `d3:0F:02:D3` | `trade_tech_level` | economy | inferred | op 6B |
| `d3:0F:04:15` | `trade_cash` | economy | inferred | op 6C |
| `d3:0F:05:5B` | `give_trade_to_player` | economy | inferred | op 6E |
| `d3:0F:02:83` | - | ui | inferred | prints "Adds n" or "Uses n" for a signed byte |
| `d3:0F:03:94` | - | ui | inferred | redraws the offered level of op 6B |
| `ram:DEF6:2:2e6bcd5c` | `compute_income_summary` | economy | inferred | not in the group; called by the bank draw (4.5) |

## 3. Variables

New rows are in `vars.add.tsv`: the bank (`$DB6D` mode, `$D0D8` amount,
`$D0DC` candidate, `$DC49` the patched opcode byte of the keypad step,
`$D0E0-$D0FC` the figures), the player fields (`$F012`, `$F016`, `$F01A`,
`$F01E`, `$F078`, `$F0C8`), zero page `$05` (current player) and `$0B`
(module), and the trade screens (`$E004`, `$E010-$E016`, `$E020`, `$E024`).
Two earlier hypotheses change: `loan_screen_count` `$DC49` is the **opcode**
(`$28` add_imm for Up, `$29` sub_imm for Dn and Ok) of the op list that adds
the step `$DC4A`; `bank_cash_copy` `$D0F2` is the low half of `$D0F0`
(projected cash = `$F016` + profit), not a copy of `$F018` as such.

## 4. Rules

4.1 **Bank screen entry (op 56).** `(op_ptr),Y = 0`: call `$DEF6`, draw the
title (list0 item 15 "EOS Bank"), draw list5 items 47-51 (Deposit,
Withdrawal, Pay Loan, Make Loan, Leave Bank) with a loop `X = $2F..$33`, then
the balance panel (`$DBB5`): Cash/O/Hand `$F012`, Savings `$F01A`, Loans
`$F01E`, Loan Limit `$D0F4`. Nonzero: dispatch on `sel_slot` (`$66`) and
`sel_cell` (`$67`).

4.2 **Choosing a mode (slot 8).** Cell 4 jumps through `($900E)` (leave). Cells
0-3: `$DB6D` = cell, `$D0D8` = 0, the keypad is drawn (slot 7, title list5 item
`$2F + mode`, the amount, Up, Dn, Ok).

4.3 **Keypad (slot 7).** The step is 100 when `input_code` is `$82` or `$47`
(button 1 or G), else 1 (`$DC4D`). Up writes `$28` into `$DC49`, Dn and Ok
write `$29`. Up and Dn: `candidate = $D0D8 +/- step` (`$D0DC`); a negative
result becomes 0. The candidate is rejected (the screen stays) when the limit
test gives a negative result, by mode:
* Deposit: `cash - candidate < 0`;
* Withdrawal: `savings - candidate < 0`;
* Pay Loan: `cash - candidate < 0` or `loans - candidate < 0`;
* Make Loan: `loan limit - loans - candidate < 0`.
Otherwise `$D0D8 = candidate` and the amount is redrawn. (Observed: Up with
Return adds 1, node 771 > 776; Dn and Ok give `$29`, runs 1888, 2126.)

4.4 **Ok (cell `$20`).** Redraws the keypad, then runs one op list whose
operation bytes were patched by the mode: Deposit cash -= amount, savings +=
amount; Withdrawal cash += amount, savings -= amount; Pay Loan cash -= amount,
loans -= amount; Make Loan cash += amount, loans += amount. Then the balance
panel is redrawn. No interest, fee or limit other than 4.3 applies here.
Settles: HF5 (the bank does nothing per turn or per quarter); HF1 and HF2 are
not touched.

4.5 **Income figures (`$DEF6`, run on each draw of op 56).** Amounts are
ticks (1 tick = 0.1 mcr). For player P and module type m, counts are u16 and
money u32, big-endian. Clears `$D0E0-$D0FF`. For `$0B` = 9..27 it calls `$D374`
(activities R4):

* `n(m) = count_prev[m] - research_prev[m]` (`P+$78+2m`, `P+$12E+2m`), the
  modules in commerce last quarter;
* `expect(m) = n(m) x charge_last(m)` (`P+$20C+4m`);
* `receive(m) = expect(m) x use%(m) / 100` (`P+$1C3+m`, integer division per
  module);
* `total_op(m) = n(m) x op_last(m)` (module record `$5400+$40m+$24`);
* `profit(m) = receive(m) - total_op(m)`.

`$D0C0-$D0CC` hold these four for the last module of the loop (27; `$D0CC` is
made positive on a loss). Then:

* expected `$D0E0` = sum of `expect`; actual `$D0E4` = sum of `receive`;
* expenses `$D0E8` = sum over m = 0..39 of `count_prev[m] x op_last(m)`, minus,
  for each m = 9..27 of a technology P sponsors (op 59, activities R13, which
  sets `$8C`), `research_now[m] x op_last(m)` (`P+$106+2m`; `$88`, computed by
  `$D75B`). The current research count is used with last quarter's cost;
* profit = actual - expenses (`$D0EC` holds the absolute value; the label item
  at `$DE44` is Profit `$3B` or Loss `$3C`);
* this quarter's cash `$D0F0` = last_quarter_cash (`$F016`) + profit, 0 when
  negative;
* **loan limit `$D0F4` = max(500, profit / 5)**, 500 on a loss;
* loan room `$D0F8` = loan limit - loans (`$F01E`), 0 when negative;
* total cash `$D0FC` = cash (`$F012`) + savings (`$F01A`) + loan room.

Settles: **HF3** (the limit depends on last quarter's income; it never goes
below 50.0 credits). `observed`: `analysis/bank_capture.py`, 12 cases, 0
differing figures (`port/checks/vectors/bank-figures.tsv`); cases `sponsored`
and `refund-over` show the sponsor part.

The sponsor part can exceed the cost: it has no clamp, and `$D0E8` wraps below
zero (`observed`, module 9, operating cost 20 ticks, all its modules
sponsored):

| Case | Owned last quarter | In research now | `$D0E8` | Profit | Loan limit |
| --- | --- | --- | --- | --- | --- |
| `refund-over` | 2 | 5 | 4294967236 (-60) | 60 | 500 |
| `refund-over-big` | 1 | 200 | 4294963316 (-3980) | 3980 | 796 instead of 500 |

The Income Summary then prints "Operating Expenses 1677715.6". Command:
`python3 /home/ubuntu/eos/p13-work/o1/run.py --a2 <a2run> --images <EOS_Crack>
--states <root states> --work <dir> --out <file>` (a scratch script outside the
repository that runs its own cases through `analysis/bank_capture.py`;
`refund-over` is also a case of `bank_capture.py`).

The port deliberately differs here (user decision 2026-12-22): it subtracts
`research_prev[m] x op_last(m)`, so the refund never exceeds the cost
(`port/game/finance/LastQuarter.cpp`, `port/checks/q_bank_figures.cpp`). The
cash at the quarter end (`settlement/Upkeep.cpp`) is not affected.

4.6 **Trade cash (6C).** Draw: amount `$E020` = 0, `$E004` = `$6C`. Up/Dn: step
as in 4.3 on `$E020`; negative becomes 0; refused if `$F012 - candidate` is
negative. Trade Now (slot 8 cell 0): `$F012 -= $E020`, then op 6E; Leave: `($900E)`.

4.7 **Trade module (6A).** `$0B` is the module; the count `$F0C8 + 2*$0B` is
shown as "n Ready on shuttles". If it is 0, Trade Now is not offered (the Leave
cell becomes cell 0, `$E008` = 1). Trade Now: count -= 1, then op 6E.

4.8 **Trade tech (6B).** The offered level starts at `A` 0 (`$E014` = `$41`,
`$E016` = 0). Up: while it is not equal to the donor's level (`$F430+$05`,
`$F434+$05`), number += 1 and at 100 the letter advances; Dn: number -= 1 with
borrow, not below A 0. Trade Now: op 6E. The donor's level never changes.

4.9 **Recipient (6E).** Stores the donor record, lists the four players
(`load_record` kind 6), and on a choice loads that player. By `$E004`: 6A the
recipient's `$F0C8 + 2*$0B` += 1; 6B if the recipient's level (letter, then
number) is lower than the offer it becomes the offer, else nothing changes; 6C
(else) `$F012 += $E020`. Then the record is stored, the donor reloaded
(`$E62C` from `$05`), and the screen is left through `($900E)`. Choosing the
donor gives net zero for cash. Settles: **HF6** (no payment returns; every
trade is a gift of cash, one module or a level).

## 5. Differences from the manual

No disagreement with the manual was found. Wording differences that do not
change a rule: the manual says Technology points are traded by "an amount"
(HF7); the code lets Up and Dn pick a level (letter and number up to the
donor's own) and copies it only if it is higher. Differences with
`vars.md`/`vars.tsv`, not the manual, are in section 3.

## 6. Open

* HF1, HF2, HF5 (interest), HF4 (license), HF9 (forced payment): in the
  quarter-end and station code, not in this group. Candidates: writers of
  `$F01A` and `$F01E` over a quarter end.
* HF7, HF8: the caller of ops 6A/6B (`d1:10:03:4A`, listed as `screen_33`)
  sets `$0B` and the record in `record_buf`; whether `$0B` is the New Module
  choice, and which record op 6B uses, were not read.
* The effect of the modes 1-3 (Withdrawal, Pay Loan, Make Loan) was not probed;
  4.4 is read from the patch bytes (`$DD28`, `$DD2E`, `$DD35`, `$DD37`) only.
