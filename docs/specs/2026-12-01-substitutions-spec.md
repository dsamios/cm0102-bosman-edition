# Substitutions: bench of 15, up to 15 substitutions, 2026/27 rules
Status: Built on branch `modern-subs` (pushed to `origin`). The bench and the 15 substitutions are on `main` (merged 2026-11-30, PR #1). The 2026/27 rules are not merged yet.

Written after the work, from the three working documents, which stay as the log of each phase: [bench of 15](../research/2026-11-26-bench-15-progress.md), [up to 15 substitutions](../research/2026-11-27-subs-15-plan.md) and [2026/27 rules](../research/2026-11-30-modern-subs-plan.md). The research behind the 2026/27 rules is in [docs/research/2026-11-30-modern-subs.md](../research/2026-11-30-modern-subs.md).

## Problem

The game gives most competitions 5 named substitutes and 3 used (`Comp::Comp` 0x48c5c9), with per-competition exceptions, and friendlies 9 and 9. The game's own limit is 9 substitutions a fixture, so the 10th to 15th named players could never come on. The 2026/27 rules (Law 3 of the IFAB laws) set counts per competition and limit when substitutions can be made. A player who wants the 2026/27 counts in a 2001/02 game has no way to set them.

## Solution

Three steps, each on top of the last.

1. **Bench of 15.** The Squads tab sets the players on the bench, up to 15 named substitutes, and the game holds 26 players a side in a match. Squad selection, the Assistant, the player ratings, team stats and saved-match tactics all reach the 26.
2. **Up to 15 substitutions.** The substitutions setting goes to 15, never above the bench. Every substitute who comes on counts as a player who played, everywhere a player who played counts. Saves stay readable by older builds with their original limits.
3. **2026/27 rules.** One option, `modern_substitutions` ("2026/27 subs rules"), gives each new fixture the 2026/27 counts of its competition from the rules table (`Seasons/rules.tsv`). Friendlies have a pair of their own. In a match that is not a friendly, a side that may use more than 3 substitutes has 3 substitution opportunities during play, and the breaks are free. The box on return to the match and the tactics screen show how many are left.

With the default options the game plays and saves as before.

## User stories

1. As a player, I want up to 15 named substitutes, so that a squad can sit 15 on the bench.
2. As a player, I want up to 15 substitutions in a match, so that a match with the 2026/27 counts can use them.
3. As a player, I want every substitute who comes on counted as a player who played (appearances, ratings, cards, appearance clauses, club records, the board, competition totals, the news), so that the 10th to 15th count like the rest.
4. As a player in a 2001/02 game, I want the 2026/27 counts of each competition with one switch, so that I do not set each competition by hand.
5. As a player, I want the competitions the rules table lacks (the World Cup, the Brazil state leagues and others) to use my own counts, so that they still follow my choice.
6. As a player in a friendly, I want 15 named and 15 used by default, and two settings to change them, so that friendlies follow the friendly limits and not the competition's.
7. As a player in a match that is not a friendly, I want the 3 substitution opportunities for my team and the computer's, so that the match follows the 2026/27 limit.
8. As a player, I want the breaks (half-time, before extra time, half-time of extra time) to be free, so that a substitute at half-time does not use up an opportunity.
9. As a player, I want the box on return to the match and the tactics screen to show "Opportunities left", so that I know how many I have.
10. As a player in extra time, I want one more substitute and one more opportunity, so that extra time works as the rules say.
11. As a player with the default options, I want the game to play and save exactly as it did, so that nothing changes unless I turn the option on.
12. As a player with an older release, I want a save made with the new options to load in that release with its original limits, so that it does not break.

## Decisions

### Counts and options (user, 2026-11-30)

- The 2026/27 preset takes each competition's counts from the rules table. A count the table lacks comes from **Substitutions** and **Players on bench**; where those are Competition, the competition's own count stays. (Option 2 of the three the user was offered, 2026-11-30.)
- Friendlies and friendly tournaments have their own pair, `friendly_substitutions` and `friendly_bench`, 15 and 15 by default. International friendlies are the same as club friendlies: Law 3 allows 8 used in senior A friendlies, and the game does not follow it ("let's not create more complex stuff").
- The friendly pair and the gap filling apply only while `modern_substitutions` is on.
- The names of the two friendly options are kept as in the plan.

### Opportunities (user, 2026-11-30, after Phase 4)

- Three opportunities a side during play, for the human and the computer, in every fixture that is not a friendly whose substitutes used are more than 3 (a 'B' or Under 21 international counts as a friendly).
- Several substitutes brought on together in one stoppage are one opportunity. The breaks (half-time, before extra time, half-time of extra time) use none.
- Extra time gives each team one more substitute and one more opportunity, and unused opportunities carry into extra time.
- A line in the box on return to the match, and a line on the tactics screen ("Opportunities left: N").
- The computer's use is measured first. A grouping rule for the computer (Phase 8) is only made if the user asks; the measurement does not show the need.
- All of this only while `modern_substitutions` is on.

### Computer balance (user, 2026-12-02)

- Problem seen by the user: in a watched match the computer brought on fewer substitutes than allowed. With 3 opportunities the computer brings on one player in 75% of its opportunities, so a side allowed 5 mostly stopped at 3, where the human brings on two or three at once.
- Kept, only under `modern_substitutions`: a follow-up in the same stoppage (at most twice, while the side has more substitutes left than opportunities left; the game's picker still decides), and on the last opportunity at minute 70 or later one more call that favours the unused bench (a picker bonus of 30000).
- Rejected: a shorter gap between the computer's calls (no effect) and a bench bonus at every call (the first change moved to minute 23).
- Not changed: quick matches, which make no substitutions in the original either.
- Research: [docs/research/2026-11-30-modern-subs.md](../research/2026-11-30-modern-subs.md), section "Computer balance".

### Where the code is

- The counts are chosen in the pure `subs_choose` (`src/recomp_rt/win/subs_choice.c`) and written by `override_fixture` (`src/recomp_rt/win/season_kind_subs.c`) at the setters of each competition and the friendly hook. The MLS regular season has its own hooks (`rt_fixture_subs`).
- The opportunities are the pure `subs_opportunity.c`. The engine is followed in `src/recomp_rt/win/match_subs.c`, in host memory, because a match in progress is never saved.
- The readers of the substitutions left are patched with `tools/recomp/subs_opportunity.py`.
- The addresses are in the research note and each file's comment (CLAUDE.md: each one read in the original).

## Testing

- CTest in `build-modern`: 146 tests, all pass, 4 skip themselves (`cup_east_reach`, `season_club_ids`, `season_arg_zones_check`, `dmg_background`). The new unit tests are `subs_choice` (`tests/recomp/test_subs_choice.c`), `subs_opportunity` (`tests/recomp/test_subs_opportunity.c`) and the cases in `substitutions` (`tests/recomp/test_substitutions.c`).
- Gate: `tests/smoke/bench_checks.sh build-modern ../clean-3968 build/bench-15-reference/start.sav build/cm0102_recomp-before-bench-15` passes (15 steps).
- Same save with the default options against `main`: `tests/smoke/smoke_run.py --same-save --runs normal,again --ref-build build-subs-8/cm0102_recomp`, 14 days. The save equals `main`'s and repeats.
- The tactics screen with the default options is byte-identical to `main` (the screenshots compared with `cmp`).
- A human match: `tests/smoke/subs_opportunity_run.py` (Arsenal v W.B.A., 3 play opportunities at minutes 25, 45 and 70, one break counted at 2, the tactics line reads 3, 2, 1, 0, the total reads 3 of 3 and 1 at breaks, full time with no message box). The visits wait for the match minute (`minute:N` in `waits.c`, read from the one live match engine that `match_subs.c` follows, so it needs `modern_substitutions = on`), not for real seconds. Passes on two runs of one build (2026-12-01). Earlier runs failed because the visits were timed in real seconds and landed before kick-off on this machine.
- A computer season: `tests/smoke/modern_subs_run.py`, England 2001/02, 45 days, two runs of one save with the same opportunity lines. With forced substitutions: 2196 matches, none over the limit. Natural (the computer's own): 2207 matches, 764 sides ended with the opportunities used up and substitutes left, 171 injuries, none at the limit, none with no substitute left.

- Computer balance (2026-12-02, `tests/smoke/modern_subs_run.py --natural`, England, 45 days, sides allowed 5 in full-engine matches): average brought on 3.45 before, 3.88 after; 4 or more 43% to 64%; all 5 13% to 33%; median minutes of the three changes 51/60/70 before, 52/61/71 after; no side over its limit. In 105 last-opportunity calls no goalkeeper was put in an outfield place (`subs last:` lines). CTest 146 of 146, the bench gate (15 steps) and the default-option same-save check against `main` pass on the same build.

## Out of scope

- A grouping rule for the computer (Phase 8). Only if the user asks.
- The 8 used in senior A friendlies (Law 3, 2026/27) and the 11 by agreement. Friendlies use the friendly pair.
- The 10-second rule and concussion substitutes: the game has no place for them.
- A joiner's count in a network game. The host's options count (the joiner runs the host's match).
- Upstream PR: PRs go to the fork (`dsamios/cm0102-bosman-edition`).

## Open decisions

- Merge `modern-subs` into the fork's `main`, and whether to open a PR.
- Keep or remove the injury measurement in `match_subs.c` (`RECOMP_MODERN_SUBS_LOG` only; the default build does not print it).
- Phase 8 (the grouping rule), if the user asks after the measurement.

## Slices

Commits on `modern-subs`, from `main` 8fb2437c.

### 1. Plan and research for the 2026/27 rules
- `67722740` phase plan. `487a1257` Phase 1 research: where a fixture gets its counts.

### 2. Friendly pair and gap filling
- `143d5546` Phase 2: the options `friendly_substitutions` and `friendly_bench`, `subs_choose`, `override_fixture`.

### 3. Checks of the first counts
- `934380bc` Phase 3: checks of the counts of each logged fixture in a run. The check found that a stage (a league or cup stage) can be written before its parent, so the stage takes its parent's table row (`stage_parent` in `season_kind_subs.c`).

### 4. How substitutions are made (research)
- `c13d6265` Phase 4: Law 3 and the code of `make_substitutions`; the options the user chose.

### 5. Substitution opportunities
- `779775e3` Phase 5: `subs_opportunity.c`, the engine in `match_subs.c`, the return box line, extra time.

### 6. The line on the tactics screen
- `ac60c344` Phase 6: "Opportunities left: N" beside the formation.

### 7. Checks and the measurement
- `6920cfd6` Phase 7: the injury log, the human match run, the computer measurement.
- `3479579c` Phase 7: the saved-match checks re-run.

### 8. Phase 8 (not started)
- A grouping rule for the computer, only if the user asks.
