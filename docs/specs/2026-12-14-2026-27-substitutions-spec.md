# 2026/27 substitutions
Status: Draft. It builds on the bench of 15 (`docs/specs/2026-12-13-bench-15-spec.md`). Every decision below is open for Max to change.

## Problem
A game that starts in 2001/02 plays each competition with the counts of its season: most name 5 substitutes and use 3 (`Comp::Comp` 0x48c5c9, 0x48c5cd). The rules table already holds the 2026/27 counts of each competition, but only a game of 2026/27 (or a long game with changing rules) reaches them. The bench of 15 gives one pair of counts for every fixture; it cannot give the Premier League 9 and 5 and a cup 12 and 5 in the same game.

Law 3 of 2026/27 also limits when a side may bring players on: three opportunities during play, the breaks free, and one more of each in extra time. The original has no such limit: a side may bring on its substitutes one at a time in as many stoppages as it likes.

## Solution
Two rule options for a new game, on the Rules tab under Match engine:
- `modern_substitutions` (off, on), row 2026/27 substitute counts. A new fixture takes the counts of its competition's 2026/27 row in the rules table, in any start season. A count that the row lacks (no row, `unknown`, `na`) comes from `bench_size` and `substitutes_used`; where those are off, the fixture keeps its own. Friendlies have no row, so they take `bench_size` and `substitutes_used` too. With this option on, the game runs with the bench of 15, since some 2026/27 rows name 12 or 15.
- `substitution_opportunities` (off, on), row Substitution opportunities. In a fixture that is not a friendly and whose substitutes used are more than 3, each side has 3 opportunities during play. Several players brought on in one stoppage use one opportunity; half-time, the break before extra time and half-time of extra time use none. Extra time gives one more substitute and one more opportunity, and unused opportunities carry over. The box on return to the match and the tactics screen show "Opportunities left: N". The computer may bring on a second player in the same stoppage, and on its last opportunity from minute 70 it favours the substitutes it has not used, so it does not end a match with players unused because it changed one at a time.

The two options are independent: opportunities also work in a game of 2026/27, which has the counts already.

Where the code is:
- The counts of a new fixture: `rule_counts` in `win/season_kind_subs.c`, called by the four setters, the friendly hook and the MLS hook, with the lookup `season_subs_rule` (`win/season_subs_rule.c`, no game memory). A stage takes the row of its parent competition (`stage_parent`).
- The opportunities: the count in `win/subs_opportunity.c` (no game memory), the live match in `win/match_subs.c`, the readers of the substitutions left in `tools/recomp/subs_opportunity.py`, the line on the tactics screen in `win/columns.c`. The computer's last-opportunity bonus is added in the scorer wrap of `win/teamsel.c`; for that one call the picker 0x6e2000 runs its recompiled code (`native_hold_picker`, `win/native_check.c`), so its calls of the scorer reach the wrap. The script wait `minute:N` (`win/waits.c`) lets a test open the tactics screen at a minute of the match.
- A match in progress is never saved (the match screen is a flagged screen, and both save paths refuse while one is open: 0x7616d8..0x7616e0, 0x762714..0x76274d), so the opportunities live in host memory for the life of the match engine and need no save part.

## User stories
1. As a player in a 2001/02 game, I want each competition to name and use its 2026/27 counts with one switch, so that I do not set each one by hand.
2. As a player, I want a competition that the table does not cover (the World Cup, friendlies and others) to use my bench_size and substitutes_used, so that it still follows my choice.
3. As a player, I want 3 substitution opportunities during play for my side and the computer's, so that the match follows Law 3.
4. As a player, I want half-time and the extra time breaks to be free, so that a change at half-time does not use an opportunity.
5. As a player in extra time, I want one more substitute and one more opportunity.
6. As a player, I want to see how many opportunities I have left, on the tactics screen and in the box on return to the match.
7. As a player, I want the computer to use its substitutes as a person would, not one at a time until its opportunities run out.
8. As a player with both options off, I want the game to play and save as before.
9. Awkward case: a friendly, or a 'B' or Under-21 international. No limit on opportunities, as Law 3 leaves friendlies to agreement.
10. Awkward case: a side allowed 3 or fewer. No limit on opportunities: 3 opportunities cannot limit 3 players.
11. Awkward case: a quick match (Quick Result). No substitutions in the original either; nothing changes.

## Decisions
- D1. Two options, not one: the counts and the opportunities are separate rules, and the opportunities are useful in a game of 2026/27 on their own.
- D2. Friendlies take `bench_size` and `substitutes_used` (the bench of 15), not a pair of their own: one place sets the counts of every match the table does not cover.
- D3. The table's 2026/27 row wins over `bench_size` and `substitutes_used`; those fill only what the row lacks.
- D4. International friendlies count as friendlies. Law 3 allows 8 used in senior A friendlies; the game does not follow it.
- D5. The computer's help acts only under `substitution_opportunities`: a follow-up call in the same stoppage (at most two, while the side has more substitutes left than opportunities left; the original's picker still chooses), and one more call at the last opportunity from minute 70 with a bonus of 30000 for an unused substitute. In a measured season (England 2001/02, 45 days, sides allowed 5) the average brought on went from 3.45 to 3.88, and no side went over its limit.
- D6. No save part: a fixture keeps its counts in its word (+0x4d), and the opportunities end with the match.

## Testing
Seams:
1. CTests without a game: `rules` (the two rows), `subs_opportunity` (the limit, the breaks, one stoppage, extra time), `substitutions` (the setters with the 2026/27 rows, the stages, friendlies with the option on and off).
2. The same-save set with both options off against a build without them.
3. A computer season: `tests/smoke/modern_subs_run.py` (England 2001/02, 14 days, two runs of one new game save the same game and give the same opportunity lines; every fixture has the counts of its row or of the rule options; with forced substitutions no side over its limit). Longer: `--days 170 --quit-ms 2400000 --expect world_cup=15/15 --expect eng_prm=9/5`, and `--all --expect spa_first=12/5 --expect bra_reg_rio=12/12 --expect usa_mls=9/5`.
4. By hand in widescreen: `tests/smoke/subs_opportunity_run.py` on `prematch15o.sav` (Arsenal v W.B.A.: opportunities at minutes 20, 35 and 60, one change at half-time that uses none, a drag at minute 75 refused, the tactics line reads 3, 2, 1, 0).

## Out of scope
- The 8 used in senior A friendlies, and 11 by agreement.
- The 10-second rule and concussion substitutes: the game has no place for them.
- A different count for each competition from the Rules tab.
