# EOS: op lists and the routines that run them (P4 T9)

`oplists.tsv` has 757 op lists (436 loaded from a disk coordinate, 321 in RAM
only). T9 filled three columns of every row with
`analysis/oplist_refs.py` (run it again to see them again; it needs the images
of `$WORK/work` and the three `.dsk` files):

* `refs`: what the arguments name. 329 rows name something. Items are
  `OP:what`, separated by `;`: `14:list5:2="To Operate"` (op 14 and 1F: list
  and item through the table at `$9F18`, 314 + 19 items with text, 41 + 10
  without because the list holds no printable text in that image),
  `18:@F3C0` (by-address text ops 18/19/1C/3C: 46 + 5 name a record buffer,
  `$F000-$F5FF` or the number buffer `$A129`, whose text changes; 4 name a
  fixed RAM string and give it), `11:rec1:05` (op 11 kind and index: 145
  items). `?` marks a patched argument (`18:?`, `14:?`) or an op written `?`
  (12 records); the rest of the row is decoded as usual.
* `routine`: the routine that holds the `BRK` before the list. Rule (from the
  reach output of the first image of the row): join the claimed ranges that
  touch; in the block that holds the `BRK`, take the highest JSR target,
  brkseed or `ops.tsv` routine address that is at or below the `BRK` (it is in
  the block, so it reaches the `BRK` by falling through); else the block's
  start. All 757 rows get a routine: 150 addresses, 201 variants (the same
  address with different code in different images, mostly the high-RAM parts
  at `$E000-$FFFF`).
* `name`: see below.

`-` in `refs` means no text op. Every row whose `class` has `text` has refs:
34 rows that had `-` now say `15:@0FC0` (a bare 15 with no 14 in its list; 5
rows), `58:own` / `63:own` (no-argument ops that draw from their routine; 4
rows) or `none` (only position ops 16/17; 26 rows). Text rows with `-`: 0.

**Limits.** A routine entered only by a branch, a `JMP` or an indirect jump
has no JSR target of its own, so it is merged into the nearest one below; some
of the 150 addresses are therefore a bit too low and some routines are one
name too many in one. The address in `routine` is a hypothesis for those.
No by-address text op in any list resolved to a `strings.tsv` row: the strings
that op 18 draws are record buffers or text built at run time; the text that
is on disk is drawn through the lists (op 14/1F) and a few strings in lists
(`list0`-`list2` in `tables.tsv`).

## Names

201 names for 201 routine variants, added to `labels.tsv` as 115 rows (the
variants with a disk coordinate from full sector hits; evidence starts
`P4 T9: oplist_refs.py`).

* 50 names (219 rows, 28 `inferred` labels) are op handlers: the address is
  the dispatch address of an op in `analysis/brk-ops.txt` in an image whose
  first 24 code bytes there equal this image's; the name is the op's name
  from `ops.tsv`: `screen_30`, `screen_31`, `screen_33`-`screen_38`,
  `screen_3A`, `screen_3B`, `screen_40`, `screen_41`, `screen_44`,
  `screen_45`, `screen_47`, `screen_48`, `screen_50`, `screen_51`,
  `screen_53`, `screen_56`, `screen_64`-`screen_66`, `screen_68`,
  `screen_69`, `screen_6A`-`screen_6C`, `screen_6E`, `screen_research`,
  `screen_income_summary`, `fill_record_67`, `record_arith_54`,
  `record_check_59`, `load_record`, `store_record`, ... (the last are the
  routines of the ops that call lists themselves).
* 44 names (203 rows, `hypothesis`) come from the first string of the lists:
  class, then the first three words: `menu_what_space_station` (screen 40),
  `menu_players`, `menu_tools_menu`, `menu_eos_bank`, `menu_eos_news`,
  `menu_who_winning`, `menu_load_module`, `menu_trade_with`,
  `menu_shuttle_mission`, `menu_to_launch`, `menu_use_l_qtr` (charging),
  `menu_in_research`, `menu_modules_in_activity`, `menu_module_summary_for`,
  `menu_next_quarter`, `draw_message_from_eos` (the opening letter),
  `draw_mission_profile`, `draw_what_type_of` (the television question), ...
  The name says what the routine shows, not what it is called in the game.
* 110 names (343 rows, `hypothesis`) are class and address only
  (`menu_E10F`, `draw_4314`, `store_9C03`, `number_E939`): the lists have no
  text. Classes (names): number 34, store 30, menu 27, draw 11, text 6, disk 2.

## Routines that run several screens

A routine whose lists use three or more different screen ops (30-7F, menu
class, without 08/09/0A/0B/39), counted by `ops`:

| Routine name | Lists | Screen ops |
| --- | --- | --- |
| `screen_3A` (Players) | 12 | 30, 31, 3A, 3B, 57, 61, 69 |
| `screen_38` | 13 | 31, 50, 51, 68 |
| `screen_36` | 14 | 31, 64, 71 |
| `menu_start_a` ("Start A..") | 4 | 3A, 5C, 6F |
| `menu_placing` | 5 | 31, 37, 49 |
| `menu_DC5D_1` | 4 | 41, 45, 49 |
| `menu_D24A_1` | 4 | 41, 42, 45 |
| `menu_96A5` | 1 | 30, 3A, 6F |

This agrees with `screens.md` section 1: the select code of a screen op picks
the next screen by patching an op byte of a following list, so one routine
holds the lists of several screens.

## What is left

* 110 routines are named by class and address only, and 87 of the 115 labels
  are `hypothesis`; reading their code (or tracing which op handler calls
  them) would turn most into op or screen names.
* The by-address strings (46 + 5 buffers) are not resolved to text: the
  record that op 11 loaded before the 18 would say which (11 kind index
  precedes them in the same list in most rows).
* 126 rows have `?` in `refs` (patched arguments); they are the ones whose
  strings or items are chosen at run time (screens 31, 33, 34, 37 select code
  patches them, `screens.md`).
* 150 routine addresses may be a few bytes or one routine off (see Limits);
  the name rule uses the first 24 code bytes, so a routine whose first bytes
  are patched gets a class name.
