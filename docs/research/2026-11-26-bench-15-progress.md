# Bench of 15: progress checklist

Goal: 26 players per team in a match (11 starters and up to 15 named substitutes). The latest work and verification are under [Takeover validation](#takeover-validation-2026-11-27). Earlier sections retain the original implementation log.

Resume here. Each line says what is done, what checks it and where the code is.

## Build and checks

- Build: `cmake -S . -B build-b15 -DCM0102_EXE=<clean-3968>/cm0102.exe -DRECOMP_PYTHON=$HOME/.venvs/cm0102/bin/python`, then `cmake --build build-b15 -j 8 --target cm0102_recomp options_test season_subs_test`. The recompiler runs Python with `-I`, so `capstone` must be in that venv (a user-site install is not seen).
- The folders `build` and `build-bench` were copied from `../cm0102-bosman-edition-main` and point there; do not build in them. `build/cm0102_recomp-before-bench-15` is the reference program from before the bench work, and `build/bench-15-reference/start.sav` the test save.
- The six targeted checks:
  1. `RECOMP_BENCH_CAPACITY_TEST=1` (ctest `bench_storage`): engine constructor/destructor, player getter, pitch counter, tactics copy/destructor and the screen queries, both layouts.
  2. ctest `substitutions` (`tests/recomp/test_substitutions.c`): fixture counts from the options.
  3. `build-b15/options_test`.
  4. `tests/smoke/bench_screen_run.py PROGRAM GAME SAVE OUT classic screen`: normal tactics constructor 0x8a7440 in a loaded world, human and computer clubs, both layouts.
  5. `tests/smoke/bench_screen_run.py ... classic selection`: the Tactics selection store (record 0x91 bytes, 16 undo records), both layouts, on a private clone.
  6. `tests/smoke/substitutions_run.py PROGRAM GAME OUT`: the Options UI rows.
- Same save: `tests/smoke/smoke_run.py PROGRAM GAME --same-save --days 2 --ref-build build/cm0102_recomp-before-bench-15 --runs normal` (ref-build is added by `--ref-build`). Must stay byte for byte the same while the cap is 9.
- All of it: `tests/smoke/bench_checks.sh build-b15 ../clean-3968 build/bench-15-reference/start.sav build/cm0102_recomp-before-bench-15` (logs in `build-b15/bench-checks`).

## Layout switches

`src/recomp_rt/bench_layout.h` owns the expanded sizes and offsets. Three flags select the layouts when a setting or save needs more than nine substitutes.

- `rt_bench_engine_probe` selects the relocated match-player bank and penalty marks (constructor 0x6b7e50).
- `rt_bench_storage_probe` selects the Tactics_Screen extension at +0xc4e4.
- `rt_bench_selection_probe`: Tactics selection store (global object at 0xde1d08; 20 → 26 named players per record).

## Layout decision (2026-11-26)

The first layouts inserted the growth in the middle of each object and moved every later field. Counted against the code, that does not scale:

- Engine: about 2836 instructions read engine fields after the bank (+0x8d46..+0xf63b), against about 213 that touch the bank (engine agent table, 0x6b5260..0x6c0c60 and on).
- Tactics_Screen: 451 unpatched screen-relative sites, of which 29 touch a bank; the rest are fields that move only because of the insertion.
- Selection store: about 180 tail sites (already solved by appending the undo records).

So every expanded layout appends instead of inserting, and no existing field moves:

- Engine: the bank of 52 match players (and the 52 penalty marks) moves to the end of the engine object; the old bank region stays allocated and unused. Only bank sites change: base displacement, side*26 indexing, constant side-1 rows (0x6a6e), side*1115 (x8) forms.
- Tactics_Screen and Tactics_Team_Data keep their size. Rows 20..25 of the three preview banks and roster entries 20..25 live in an extension area per live screen, found from any address inside the screen (registry filled by the constructors 0x8a7440/0x8a7e00, cleared by the destructor 0x8a2ca0). Sites that address a row >= 20, and the 0xf07-word snapshot copies, use it.
- MATCH_MAN (0xd0 bytes at engine +0x9032/+0x9102) keeps IDs 0..19 of the selection record; IDs 20..25 go to an engine extension.

### When the layouts are on (decision 2026-11-26)

The expanded layouts are on only in a game whose bench can be over 9. A game with a bench of 9 or fewer keeps every original layout, so its saves stay byte for byte the same as before (the same-save check). Reason: with the engine layout on and a bench of 9, two days of play make exactly the same decisions (the RECOMP_RANDOM_TRACE trace of every random call and every player roll is the same, 12 million calls), but four save parts (injury.dat, injury_history.tmp, club records.dat, staff history.tmp) still differ in bytes that the original never sets: they keep what an earlier, freed block held, and an expanded engine leaves other bytes behind. The expanded engine is allocated in the zone (heap.c, rt_bench_engine_alloc) so that the heap addresses of the game stay the same (Q152).

Checks for an expanded layout with a bench of 9: the trace of random calls is the same as with the layout off (`RECOMP_RANDOM_TRACE=<file>` writes `<file>.<pid>`; `RECOMP_BENCH_LAYOUT=engine,screen,selection` turns layouts on for a test run).

### Engine layout status (2026-11-26)

- `tools/recomp/bench_engine.py` (generated from a scan of every bank displacement and docs/research/2026-11-26-bench-15-engine-sites.md, then corrected by hand): 405 patches, 35 replaced instructions. Per-side loops use `rt_bench_engine_loop_rows()` (20 while the cap is 9); six walks through both sides use the full stride (0x6b99b3, 0x6bbffd, 0x6c432a, 0x6ce4f2, 0x6ce6ca, 0x6ce8a2).
- Found by the trace: scale-1 forms `[engine + side offset + 0x4796]` (0x703e6d, 0x716ab2) were missing from the first scan; a patch whose constant is also the stack displacement (`mov [esp + 0x14], 0x14`) changed both (translate.py now refuses that).
- Still to do for a bench over 9: make_substitutions 0x6e1090 (20-entry local arrays), pick_team 0x6dbc50 (20 row flags at [esp+0x90]), the action list at +0x8f7e (room for 45 players before MATCH_MAN at +0x9032; 52 needed), fill_match_record 0x729ff0 (20-row record), the unrolled 20-row walks 0x6c30e0 and 0x6c3aa0.

### Work in progress (2026-11-26, parallel agents, each with its own build folder)

| Part | Files | Build | Check |
|---|---|---|---|
| Selection store in play (convert after 0x893dc0, legacy tactics.dat, extra IDs in a runtime part, MATCH_MAN copy) | bench_selections.py, src/recomp_rt/win/bench_selection.c, tests/recomp/test_bench_selection_play.c | build-sel | gate + selection same-save/trace |
| Tactics_Screen appended layout (extension at screen + 0xc4e2, registry, own-row sites, copies) | bench_storage.py, src/recomp_rt/win/bench_screen.c, screen checks in test_bench_capacity.c | build-scr | gate + engine,screen trace |
| Engine for a bench over 9 (docs/research/2026-11-26-bench-15-over-9-design.md) | bench_engine.py, src/recomp_rt/win/bench_engine.c, tests/recomp/test_bench_engine15.c | build-eng | gate + 14 days at cap 15 |
| Screens that draw and pick the bench (tactics builder rows, squad strip 0x456900/0x4671f0, pre-match 0x7260f0) | tools/recomp/bench_ui.py, src/recomp_rt/win/bench_ui.c, tests/smoke/bench_ui_run.py | build-ui | gate + screenshots |
| prematch.sav fixture by script (`fixtures.py make-prematch`) for the live-match checks | tests/fixtures/fixtures.py | uses build-b15 | smoke_run.py --match |

Test switches: `RECOMP_BENCH_LAYOUT=engine,screen,selection,cap=15` (main.c), `RECOMP_BENCH_FIXTURE_BENCH=15` (every new fixture names 15, season_kind_subs.c), `RECOMP_RANDOM_TRACE=<file>` (user32.c). `tests/smoke/bench_trace_run.py` compares the random calls of layouts off and on.

Last step, not started: player options for a bench up to 15 (options.c bench_size, the modern preset's cap of 9 in season_kind_subs.c, options_screen.c, README), and turning the layouts on at start when the cap is over 9 (all three together; the selection layout is required by the engine when the cap is over 9).

## Checklist

- [x] Engine constructor 0x6b7e50 / destructor 0x6b97a0, getter 0x6c2fe0, pitch counter 0x6cbbb0 (`tools/recomp/bench_storage.py`).
- [x] Tactics_Screen opponent queries 0x8aa9d0..0x8aadad, copy constructor 0x8a7e00, destructor 0x8a2ca0, own-side queries.
- [x] Normal Tactics_Screen constructor 0x8a7440, predict_opponent_lineup 0x8abe30 roster clear, five allocations of 0xc4e2 (check 4).
- [x] Tactics_Screen row lookup 0x8ab480 and position search 0x8ab670, live-match and own-side paths (check 1 failed before this; 2026-11-26).
- [x] Selection store methods 0x8968f0..0x8984d0 and the undo records (`tools/recomp/bench_selections.py`, check 5).
- [x] Tactics_Screen appended layout (2026-11-26): extension at +0xc4e4 (screen 0xe4a8 bytes, in the zone): the whole roster as 26 pointers (0x6e2000 writes 11 + bench entries in one run), then rows 20..25 of the three banks. Registry of up to 64 live screens (src/recomp_rt/win/bench_screen.c): added after 0x8a7440/0x8a7e00 build their banks, removed at 0x8a2ca0 and six inlined destructor copies (0x899bd0, 0x899cb0, 0x89ff92, 0x8a008c, 0x8a29e4, 0x8a2b18); 42 snapshot copies (`mov ecx, 0xf07; rep movsd`) also copy the extension rows. Row bound rt_bench_tactics_rows(match): 20 for a saved match (the match record has 20 rows), 26 only with screen and engine layouts on. Gate PASS with BENCH_TRACE_LAYOUT=engine,screen (16,195,426 random calls identical).
  - Still 20: drawing/builder loops (0x899ea0, 0x8a2db0, 0x8a5330, 0x8a9120, 0x8a9370) -> bench_ui.py; 0x6e2000's searches `cmp .., 0x14` at 0x6e21ab, 0x6e2bc7, 0x6e2c9c -> engine.
- [x] Selection store in play (src/recomp_rt/win/bench_selection.c; 2026-11-27): RT_WRAP 0x893dc0 copies the table to 0xa9-byte records in the zone after the original (load and new game) and applies `bosman_bench.dat`; RT_WRAP 0x8961e0 frees it; RT_WRAP 0x8995d0 writes tactics.dat from a temporary 0x91 table and adds `bosman_bench.dat` (u32 version 1, u32 length, u32 count, 6 IDs per record) only when a slot 20..25 holds a player. Store object in the zone with a 0x610-byte heap placeholder, so heap addresses stay the same. MATCH_MAN+0x3f keeps the 0x91 view; IDs 20..25 wait in a side table (INSNS 0x6dbaf0, 0x6dbafc, 0x6dbb60). Missed reader found: 0x896413 in 0x896290 (end of a match, 0x6ba9a0) read the formation index at club*0x91. best_xi.c stride. Tests: tests/recomp/test_bench_selection_play.c + tests/smoke/bench_selection_play_run.py (slot 25 survives MATCH_MAN copy, save, reload; old save loads with IDs 20..25 empty; tactics.dat identical with and without extras). Trace identical (16,195,426 calls). A layout-on save differs from layout-off only in general.dat, 20 bytes holding the store and table addresses.
  - Limits: a save with extra substitutes opened by a build without the layout (or 3.9.68) drops them silently; a failed write of the part only logs.
- [x] Match engine: every reader of the bank at +0x4796 (appended layout, 28 rows a side). Same decisions as the original with a bench of 9 (trace).
- [x] Match engine for a bench over 9 (src/recomp_rt/win/bench_engine.c, design docs/research/2026-11-26-bench-15-over-9-design.md; 2026-11-27): init_match cap 0x6b7feb/0x6b7ff9/0x6b7fff to 11 + cap (substitutes used stay <= 9, 0x6b800f); pick_team row flags and make_substitutions lists A/B in 28-entry buffers; fill_match_record maps 26 slots to the 20-row record (starters, substitutes who came on via +0x453a, unused named); 0x6c30e0 and 0x6c3aa0 in C above 20 rows. Self-tests RECOMP_BENCH_ENGINE15_TEST and tests/smoke/bench_engine15_run.py.
- [x] Screens (tools/recomp/bench_ui.py, src/recomp_rt/win/bench_ui.c, tests/smoke/bench_ui_run.py; 2026-11-26): tactics builder 0x899ea0 draws max(20, 11 + named) rows (list areas 0x89c86b, 0x89c8b1, 0x89c91a, 0x89c952; captain searches 0x89cbd4, 0x89cc0d, 0x89cc7d; assert 0x89cd93; loop 0x89e3f7); squad strip 0x456900 has one cell per store slot (0x459a60, 0x459ab5, 0x459c38; input 0x4671f0 loop 0x468606), classic labels S1..S15 when 26 cells; pre-match check 0x7260f0 loop 0x7263e1 with its seven 20-pointer lists capped at 20; NationalTeams::select_squad 0x76c120 loop 0x76d409. Layouts off: 8 screenshots identical to the pre-bench build. Test switch RECOMP_BENCH_UI_NAMED=n.
  - Open: "Pick best team" (assistant 0x6e2000) still names 9; drag and drop onto rows 20..25 not tried on screen; network table 0x5feb60/0x7615d0 holds 16 players (original limit, a network bench stays at most 5).
- [x] Match record keeps 20 rows (decision above); fill_match_record remaps; the action list +0x8f7e holds at most 44 (no change).
- [x] Saved games: old saves load (IDs 20..25 empty); tactics.dat stays 3.9.68; bosman_bench.dat only with extra substitutes; reload keeps them (selection-play).
- [x] All three layouts on, cap 9: same random calls as layouts off (layout-trace, 16.2 million calls in 2 days).
- [x] Cap 15 for the player (2026-11-27): bench_size 0..15 (options.c, options_screen.c cycles 17 values), the 2026/27 preset no longer capped at 9, season_subs_bench_max (rules table) 15; main.c turns all three layouts on at start when bench_size > 9 or the preset is on. option-15 check: 14 days from settings.txt bench_size = 15, 3 of 9 live matches with more than 9 named, no message box, repeatable. Gate PASS (11 steps) on build-all.
- [x] Full ctest on build-all (2026-11-27): 142 of 144 pass or skip; relay_tls (test certificate hash refused by this machine's TLS) and future_run_set (needs /Users/max/.../test-fixtures/databases) fail for reasons outside this work.
- [x] The season-long run, Assistant selection and watched-match drag checks are recorded below. The takeover validation extends the watched-match check to substitute 15.

## Findings

(Added as each investigation ends.)

### Selection store: save and load (read 2026-11-26)

- Store object 0x609 bytes: `push 0x609` at 0x828986 (new game) and 0x82b8f7 (load). Freed 0x830048..0x830062 (free_data 0x8961e0).
- Constructor 0x893dc0: on both paths clears the undo flags (0x893eda..0x893ee8, stride 0x5c) and +0x5f0 (0x893ef1). New game: count = [0xae235c] + 0x20 to +0x605 (0x896000), malloc count*0x91 (0x896006..0x89600f), init loop 0x896055..0x8960ce (`mov ecx, 0x24` at 0x89606b, 20 IDs to -1 at 0x89607a, stride 0x91 at 0x896096).
- tactics.dat (one part). write_to_save 0x8995d0: +0x5f5 count and 0x18e3 blocks from +0x5f1; +0x5fd count and blocks from +0x5f9; +0x605 count (0x899874) and n*0x91 from +0x601 (0x8998c1); +4 count and n*0x28 stats; 10 u32 from +8. read_from_save 0x8985c0 reads in the same order; version < 0x3e021 converts 0x89 records (0x898d66..0x898fb5). Each load adds 16 records (0x89947f..0x899517); keep that, the same-save output depends on it. IDs >= [0xae2364] are set to -1 at 0x899519..0x89959e.
- Save version: first u32 of general.dat ([0xdd7110], 0x82e796); gates are abs(v) >= N, nothing refuses a newer save. So never write 0xa9 records into tactics.dat.
- Plan: tactics.dat stays in the 3.9.68 format (IDs 0..19). IDs 20..25 go to a runtime part (like `bosman_season.dat` in season.c, added in RT_WRAP(008395b0)), written only when some extra slot holds a player, so a save without extra substitutes is byte for byte the same. Load: rebuild the expanded table after 0x8985c0, filling 20..25 from the part or -1, check IDs against [0xae2364].
- Expanded layout choice: the 16 undo records move to after +0x609 (16 * 0x74, object 0xd49) so the tail +0x5f0..+0x609 keeps its offsets (about 180 sites in the constructor, load, save, 0x6e0230, 0x89a3b0, 0x8a9977, tactics.c need no change).
- MATCH_MAN::init 0x6db500 copies the record (0x8983f0 at 0x6dbafc) to MATCH_MAN+0x3f (MATCH_MAN is 0xd0 bytes at engine +0x9032 and +0x9102), written back by 0x8984d0 at 0x6dbb6c. An 0xa9 copy overflows by 0x18. Must be fixed before the selection layout is on in a match.
- Runtime readers with old offsets: src/recomp_rt/win/best_xi.c:148 (`club*0x91`, log only), src/recomp_rt/win/tactics.c:50-51.

### Match record (read 2026-11-26)

- 0x625 is one team block of the 0xd7a-byte match record of Match_Stats: 0x71 header + 20 rows of 0x49 (0x453be0 builds 2 blocks at record+0x11f; 0x453c30 builds 20 rows, `push 0x14` at 0x453c3d). Events at +0x57 (50 x 4 bytes: side, row, type, minute). Second block at +0x744.
- Saved: `match_stats_matches.tmp` = record count x 0xd7a (0x729000, read 0x729600, write 0x729820). Embedded copies: global 0xad9db8 (club squad tab 0x456900), Tactics_Screen +0x18..+0xd92, live screen snapshots, stack records. About 35 reader loops of 20.
- Decision: the match record keeps 20 rows. Only fill_match_record 0x729ff0 changes: walk all 26 engine slots, rows 0..10 the starters, then the substitutes who came on, then unused bench players until row 19; map the slot index in event byte [1] (0x72a2e6 and the matching stores), block +0x33 (0x72a672) and +0x34 (0x72a6e0/0x72a6e8); fix its own engine reads (0x22d8 at 0x72a7cc, side*20 at 0x72a6be, fields after +0x8d46). Safe while substitutions used <= 9 (4-bit fixture field, cap 0x6b800f): 11 + 9 = 20. Known limit: unused substitutes beyond 20 rows are missing from the stored match details.
- Still to check: 0x4ca6d0 (contracts) and 0x8c39f0 (appearance clauses) for "named but not used".
- Other 20s: Tactics_Team_Data stack copies in 0x89f710 (`push 0x14` at 0x8a29f3, 0x8a2a1c, 0x8a2b27, 0x8a2b50, 0x8a2b81), not in bench_storage.py yet. Selection reader `cmp bl, 0x14` at 0x468606 in 0x4671f0.

### Screens (read 2026-11-26)

FIX = reads the fixture +0x4d byte (screen +0xddf is fixture +0x4d: +0xd92 is a 0x4f-byte fixture copy, 0x8a775d, 0x8a798e), so it follows the cap. HARD = a fixed 20/19/21.

- Tactics screen builder 0x899ea0..0x89f6ff: list areas `push 0x15` 0x89c86b, 0x89c8b1 (rows + heading), `push 0x14` 0x89c91a, 0x89c952; row loop 0x89e3f7; assert 0x89cd93; captain searches 0x89cbd4, 0x89cc0d, 0x89cc7d (HARD). Bench rows greyed past 11 + named at 0x89cda5 (FIX); drag allowed while engine side +0x17 minus +0x4a1f > 0 (0x89cdfe, reads engine +0x9049, which moves).
- Labels 0x8aa200: "SB%d" with row-10 (0x8aa48f), so SB10..SB15 need nothing; bound 0x8aa21b HARD.
- Before the match swap_slots 0x8ab7e0 swaps only rows below 11 (0x8ab9a1/0x8ab9aa); in a match bench to pitch calls queue_substitution 0x8ac100. Queues are 9 bytes (off +0x4a0d, on +0x4a16, count +0x4a1f): fine while substitutions allowed <= 9.
- Unpatched slot queries (0x13 bound and row + side*20): 0x8aa200, 0x8aa550, 0x8aa830, 0x8aadb0, 0x8aafd0, 0x8ab150, 0x8ab260, 0x8ab360, 0x8ab7e0, 0x8aba70, 0x8abb50, 0x8abd00 (loop 0x8abd91), 0x8ac100, 0x8ac3d0. Captain loops 0x8a0050, 0x8a18b1.
- Dialog screen copies: 0x8a4840 (0x8a499e `mov edx, 0x14`, 0x8a49c0 `mov ecx, 0xf07`), 0x8a6f80 (0x8a711e). Loops 0x8a55a3, 0x8a6e79, 0x8a4187, 0x8a462c, 0x8a8506, 0x8a85ce, 0x8a9395, 0x8a939e, 0x8a946c; bounds 0x8a6c9f, 0x8a914f. Return-to-match 0x8a8630: 0x8a8963, 0x8a89d6, 0x8a8ba1, 0x8a8af3.
- RISK: with the inserted screen layout about 489 instructions in 0x899a50..0x8ae000 use screen displacements +0xe40..+0xc4e2 that are not patched (0x89f710 125, builder 60). Engine fields read from screen code: +0x9049 (0x89cdfe, 0x8ac520), +0x8ed0 (0x8ac1e1, 0x8ac462), +0x8ed4 (0x8ac1fe, 0x8ac47f), +0x8f7a (0x8a82ac, 0x8ac567), +0x91e2 (0x8abbde, 0x8abc36), +0x9032 (0x8ac527).
- Squad screen 0x456900: selection strip of 20 cells (`push 0x14` 0x459a60, loop 0x459c38, 0x459ab5). Input 0x4671f0 adds a player to the first free slot, loop 0x468606 `cmp bl, 0x14` (HARD, never checks +0x4d).
- Pre-match check 0x7260f0: slot loop 0x7263e1 HARD; seven 20-pointer stack lists (esp+0x110, 0x228, 0x278, 0x2c8, 0x318, 0x368, 0x3b8): clamp each count at 20.
- Match screens 0x722ed0, 0x723350, 0x7217a0, 0x721cd0 read the match record (20 rows), which stays 20.
- AI: 0x6db500 copies the record to side +0x3f (side object 0xd0, 0x3f + 0x91 = 0xd0 exactly). 0x6e2000 bank searches `cmp .., 0x14` at 0x6e21ab, 0x6e2bc7, 0x6e2c9c (HARD).
- Fit: list font 15 px. Classic list rect 145..545 (400 px), Cancel bar at 555..590: 27 rows = 14.8 px each, too tight; draw max(20, 11 + named) rows, so a 9-sub fixture looks as now. Widescreen rect 534 px: 27 rows = 19.8 px, fine. Display area init 0x402ac0 handles counts below 30.

## Resume here (2026-11-27 11:10)

Usage limit nearly reached. State:

- Everything through "Cap 15 for the player" is done and verified on build-all (gate 11 steps PASS, full ctest 142/144, option-15 PASS).
- Running when the limit hit (resume these; their work is in the tree, nothing committed):
  - "Pick best team" names 15: tools/recomp/bench_pick.py, src/recomp_rt/win/bench_pick.c, tests/smoke/bench_pick_run.py, build folder build-pick. Not yet merged or verified.
  - Match details for all named substitutes + contract/appearance check (0x8c39f0, 0x4ca6d0): src/recomp_rt/win/bench_record.c, tools/recomp/bench_record.py, tests/recomp/test_bench_record.c, build folder build-rec. Not yet merged or verified.
  - prematch.sav by script (`tests/fixtures/fixtures.py make-prematch`, save in build-b15/fixtures/prematch.sav), then the live-match check with the bench of 15 and the drag test tests/smoke/bench_drag_run.py.
  - [x] Season run (2026-11-27): `python3 tests/smoke/bench_option_run.py build-all/cm0102_recomp-season <clean-3968> build-all/season15c --days 330 --quit-ms 2400000`: 14.7.01 to June 2002 with bench_size = 15, 270 of 316 live matches with more than 9 named substitutes, no message box, the two games save the same (1295 s each).
- After those: rebuild build-all from the tree, run `tests/smoke/bench_checks.sh build-all ../clean-3968 build/bench-15-reference/start.sav build/cm0102_recomp-before-bench-15`, add the pick/record/drag runners to the gate, update README limits, final report.
- Known limit kept on purpose: network games carry 16 players (original message format).

## Final state (2026-11-27 12:30)

Final gate on build-all (the whole tree): `tests/smoke/bench_checks.sh build-all ../clean-3968 build/bench-15-reference/start.sav build/cm0102_recomp-before-bench-15` PASS, 14 steps (storage-and-substitutions, options, screen, selection, options-ui, selection-play, engine15, engine15-world, pick, record, same-save, layout-trace, option-15, record-play). Season run: 330 days at bench_size = 15, 270 of 316 live matches over 9 named, no message box, repeatable.

Added after "Cap 15 for the player":
- [x] "Pick best team" names up to 15 (the runtime picker: src/recomp_rt/win/picker.c MAX_SUBS 15, assignment rows, cap rt_bench_selection_slots() - 11; win.h PICK_SLOTS 26). Test hooks tools/recomp/bench_pick.py; tests/smoke/bench_pick_run.py (layouts off: pixel-identical to the pre-bench build). Substitutes 10..15 use fixed positions D, M, F, D, M, F (a choice; the original draws positions at random).
- [x] Match record keeps every named substitute (src/recomp_rt/win/bench_record.c, tools/recomp/bench_record.py): up to 6 extension rows a side outside the 0xd7a record, saved as bosman_match_rows.dat only when used. Consumers that read them: contracts 0x4ca6d0 (before: an unused 10..15 substitute counted as left out of the squad: omission count +0x3e, morale -8, reserves after 8/14 omissions), injury condition 0x62c080, cup final honours 0x86a800/0x86b0b0/0x86b710, squad tab SB marks 0x456900. Tests: RECOMP_BENCH_RECORD_TEST, tests/smoke/bench_record_run.py (14,039 rows compared with the original fill, 0 differ; reload keeps 182 records).
- [x] prematch.sav by script: `tests/fixtures/fixtures.py make-prematch <program> <game> --dir <folder>` (seed 107: friendly at PSV on 20.7.01, not Basel); smoke_run.py --match PASS.

Remaining limits:
- Player Ratings panel (0x722ed0): lists up to 26 rows a side (verified 2026-11-27 on Arsenal 2-1 Blackburn, 15 named a side, 26 + 26 rows counted in classic and widescreen: build-rec/bench-checks/record-play/4-shots-{classic,widescreen}/details.png). An earlier screenshot with 20 rows was a match with 9 named a side (a misreading, not a fault). During a live match the extra rows are drawn when the panel is built and not refreshed. Still 20 rows: scout pass 0x7b5be0, Team Stats tabs 0x7217a0/0x721cd0, the tactics screen showing a saved match.
- Network games carry 16 players (original message format). Decided 2026-11-27: left as it is (the user).
- Drag onto rows 21..26 in a watched match: in progress (tests/smoke/bench_drag_run.py; squad-screen naming and swapping pass).

## Resume here (2026-11-27 12:50)

Two tasks in progress when the usage limit was near (both independent of the verified state above):
- Player Ratings panel 0x722ed0 to list up to 26 rows a side (classic and widescreen; pixel-identical with the layouts off). Files: src/recomp_rt/win/bench_record.c, tools/recomp/bench_record.py, maybe a minimal change in src/recomp_rt/win/columns.c; build folder build-rec. Verify by counting rows in a screenshot of a finished match (tests/smoke/bench_record_run.py writes out/4-shots/details.png).
- Drag test in a watched match (tests/smoke/bench_drag_run.py): uses build-b15/fixtures/prematch15.sav (new game with bench_size = 15, own friendly; made 12:46 by `fixtures.py make-prematch` variant). Must show "tactics rows 26", bring on a substitute from rows 21..26, play to full time with no message box; plus two repeats of the bench-15 match check (one earlier run had `again` differ in transfer.dat, possibly machine load).
After both: rebuild build-all, add bench_drag_run.py to the gate if it is fast enough, run the gate, check the screenshots.

## Final gate (2026-11-27 17:07)

Fresh build of the whole tree in build-final (new folder, configured from scratch): `tests/smoke/bench_checks.sh build-final ../clean-3968 build/bench-15-reference/start.sav build/cm0102_recomp-before-bench-15` PASS, all 14 steps. Only open item: the watched-match drag test (tests/smoke/bench_drag_run.py, agent working on it with build-b15/fixtures/prematch15.sav).

## Drag test in a watched match (2026-11-27 17:40) — done

`python3 tests/fixtures/fixtures.py make-prematch build-all/cm0102_recomp <clean-3968> --dir build-b15/fixtures --set bench_size=15 --out prematch15.sav` (new game with bench_size = 15; Arsenal v W.B.A., Premier Division, 18.8.01), then `python3 tests/smoke/bench_drag_run.py build-all/cm0102_recomp <clean-3968> <out> --dir build-b15/fixtures`: PASS. On: squad screen names SB1..SB15 and swaps two by drag; the pre-match check accepts 15 named; the in-match tactics screen has 26 rows; dragging row 21 (Moritz Volz, substitute 10) onto Edu: "41 Moritz Volz has been brought on to replace 17 Edu." (Edu "sub 4", Volz "on 4"); full time 0-0, no message box. Off control (row 20) passes. The bench-15 match check repeated twice more with identical saves (the earlier transfer.dat difference was under heavy load and did not come back). The drag test is not in bench_checks.sh: it reads ~51 news items with soft waits (RECOMP_SCRIPT_SOFT_WAIT=1) and is a manual check.

Found: friendlies keep the competition count (9) even with bench_size = 15; bench_size applies to fixtures that competitions create (season_kind_subs.c override_fixture wraps the four set_fixture_substitutes). A friendly's bench is not changed by the option.

## Takeover validation (2026-11-27)

- Recovered the uncommitted tree and all local build folders. `git worktree list --porcelain` reports only the main checkout. The later work in `build-fr` and `tools/recomp/bench_record.py` postdates the 14-step `build-final` gate above.
- Friendlies already had a working override in the recovered tree. `Friendly::process_friendly_reply` writes the original 9/9 at `0x5c6272` and calls `rt_friendly_fixture_subs` before adding the fixture at `0x5c628b`. The same override as competitions applies manual counts, with the 2026/27 preset falling back to the friendly's default in the absence of a rules-table row. `ctest --test-dir build-fr --output-on-failure -R '^substitutions$'` passed. `python3 tests/smoke/bench_option_run.py build-fr/cm0102_recomp ../clean-3968 build-fr/friendly-resume --check-friendlies` passed. Each of the two 14-day runs wrote the 9/15 word for 377 of 377 friendly fixtures, played 11 matches with expanded benches and produced identical saves. The 14-step gate now includes the friendly assertion in `option-15`.
- The remaining view checks started with live drag validation for substitute 15, following the earlier substitute 10 check.

### Live Player Ratings (passed)

- The recovered `tools/recomp/bench_record.py` extends the refresh at `0x7233dc`, `0x7233e5`, `0x723857` and `0x72386c`. `0x723350` refreshes statistics, while `0x722ed0` builds each player's shirt and name. When a substitute comes on, `record_order` in `bench_engine.c` can move them from an extension row into the first 20, leaving the original widgets associated with the wrong players.
- Added a legacy-row ID comparison against the screen snapshot at `0x7233b7`, only for the calls that update a live panel. The existing screen rebuild flag at `0xb6b7b0` makes the game redraw the names and values together. `columns.c` now sizes the condition labels from the actual ratings row count and looks in the relocated match player bank.
- The baseline screenshot from `build-fr` misattributes David Bentley's substitution to Ryan Garry and shows default ratings on unused extra rows. `python3 tests/smoke/bench_drag_run.py build-bench-resume/cm0102_recomp ../clean-3968 build-bench-resume/drag-ratings --dir build-b15/fixtures` passed both legs. Substitute 15 Bentley replaced Edu at minute 6, his own row showed `on 6`, the extra condition values were populated, and both matches reached full time without message boxes. `ctest --test-dir build-bench-resume -R '^(bench_storage|substitutions)$' --output-on-failure` and `RECOMP_BENCH_RECORD_TEST=1` passed. Artifacts in `build-bench-resume/drag-ratings`.

### Team Stats and historical tactics (2026-11-27)

- The recovered Team Stats patches in `0x7217a0` and `0x721cd0` drew 26 rows for each team in classic and widescreen, verified on Arsenal v Blackburn in `build-fr/team-stats-resume`. The live updater sets name text at `0x722d03` but only the draw sets its click target, so the live tab now uses the same roster-change redraw as Player Ratings. `bench_record_run.py` now opens both stats tabs and checks the logged row counts.
- Opening the Arsenal header of the same saved match ran `0x899a50` from `0x71befe` and showed all 26 named players in both layouts (`build-fr/history-resume`). Historical readers `0x8aa200`, `0x8aa550` and `0x8ab480` find extension rows through `rt_bench_record_row_from`. Added screenshots of both teams' historical tactics to `bench_record_run.py` for final gate validation.
- `bench_record_run.pictures()` against `build-bench-resume/cm0102_recomp` and the 14-day save under `build-final/bench-checks/record-play/1-bench15` returned `(True, 26, True)` in both layouts. It opened the squad screen, Player Ratings, both Team Stats tabs and both historical tactics screens. See `build-bench-resume/views`.

### Scout fixture selection (passed)

- The recovered patch uses side `BL`, row `ESI / 0x49` and the record loaded from `[esp+0x324]` in `PLAYER_SEARCH::scout_match` (`0x7b5eed`, `0x7b5f2d`). The report pass at `0x7b5fa1` and club history at `0x7bd41a` skip unused substitutes, so their legacy row bounds still cover all players who appeared.
- Added a regression in `tests/recomp/test_bench_record.c` through the translated `0x7b5be0`. A due request for the player in away row 26 selects the fixture. A future request and a record without the extension do not select it. The same due request in legacy row 20 selects it. `RECOMP_BENCH_RECORD_TEST=1` passed on `build-bench-resume/cm0102_recomp`.

### Stored fixtures and remaining limits

- `python3 tests/smoke/bench_selection_play_run.py build-fr/cm0102_recomp ../clean-3968 build/bench-15-reference/start.sav build-fr/lowered-bench-baseline` reproduced the defect with bench_size = 9. The player at slot 25 was lost because `0x893dc0` did not expand the selection store, and the match init at `0x6b7feb` also clamped stored wide fixtures.
- `save_parts.c` detects either extension member or a fixture with more than nine named substitutes during the load's successful extraction at `0x82acbc`, before selection allocation at `0x82b8f7`. It reads the 0x4f-byte fixture records used by `0x5ac3b0`. `season.c` resets this activation after teardown at `0x82ff40`. Current settings still govern new fixtures.
- `bench_engine.c` scopes active rows to the fixture at init `0x6b7f20`, match steps `0x6b98c0`, and tactics operations outside match steps. The watched and background engines may alternate at `0x6b5736` and `0x6b5986`. The engine banks use the expanded physical stride when needed, and fixtures with at most nine substitutes still use 20 active rows.
- The capacity inventory found 495 candidates and checked the original instruction anchors. `columns.c` had a 24-entry tactics-label cache, which omitted rows 25–26. `season_match_grid.c` used the old mark-array address and stride when filling a missing penalty taker (`0x6be520`) and the old player bank in its shootout log (`0x6be710`). Both now use the bench layout. The original network tables at `0x5feb60` and `0x7615d0` retain 16 rows.
- `python3 tests/smoke/bench_selection_play_run.py build-bench-resume/cm0102_recomp ../clean-3968 build/bench-15-reference/start.sav build-bench-resume/lowered-bench` passed. With bench_size = 9 the loader restored staff 7418 in slot 25 and kept tactics.dat in the 3.9.68 format. The pre-expansion build at `build/cm0102_recomp-before-bench-15` also opened the same extended save and reached first news.
- `python3 tests/smoke/bench_drag_run.py build-bench-resume/cm0102_recomp ../clean-3968 build-bench-resume/drag-fixture-only --dir build-bench-resume/fixture-only` passed. The test copy uses the original prematch15.sav fixtures and hides both bench extension members. Loading it at bench_size = 9 still opened 26 tactics rows and reached full time after the substitute 15 drag. The 9-substitute control passed.

### Clean-build acceptance (2026-11-27)

- `cmake -S . -B build-bench-resume -DCM0102_EXE=../clean-3968/cm0102.exe -DRECOMP_PYTHON="$HOME/.venvs/cm0102/bin/python"` and `cmake --build build-bench-resume --clean-first -j 8` passed.
- `sh tests/smoke/bench_checks.sh build-bench-resume ../clean-3968 build/bench-15-reference/start.sav build/cm0102_recomp-before-bench-15` passed all 14 steps. Its same-save check matched the reference byte for byte. Its eight-day trace matched all 34,487,508 calls with `engine,screen,selection,cap=15` and default fixture rules.
- The `option-15` leg played 14 days twice and produced identical saves. Both runs stored 9 allowed and 15 named for all 377 new friendly fixtures and logged 11 expanded matches without a message box. `record-play` checked 14,039 original row encodings with zero differences and preserved all 393 untouched extended records through reload. Its screenshots and logs under `build-bench-resume/bench-checks/record-play/4-shots-{classic,widescreen}` cover Player Ratings, both Team Stats tabs and both historical tactics screens. The final two tactics rows include position labels.
- The pre-expansion build also opened the actual `build-b15/fixtures/prematch15.sav`, which contains both bench extension members, and reached first news without a message box.

## Acceptance recovery (2026-11-27, third agent)

- Binary: `build-bench-resume/cm0102_recomp` linked 21:45:48. No file under src, tools, tests or CMakeLists.txt is newer, and `cmake --build build-bench-resume -- -n` has nothing to build. The 14-step gate logs (21:45:49..21:58) all postdate the link.
- Full CTest (`build-bench-resume/ctest-final.log`, 22:01): 142 of 144 passed, 4 skipped. The two failures are outside the bench work, in files this tree does not change:
  - `season_load_check`: the test was configured with the relative `-DCM0102_EXE=../clean-3968/cm0102.exe` and runs from the build folder, so it gets the usage error. Run by hand with absolute paths: PASS (6 checks).
  - `future_run_set`: `tests/seasons/gate_run.py:52` hard-codes `/Users/max/Projects/cm0102/...`; FileNotFoundError on this machine.
- Final live drag replay: the run in `build-bench-resume/drag-final` (started with the CTest run) left both legs' full-time pictures but no verdict, so it was run again: `python3 tests/smoke/bench_drag_run.py build-bench-resume/cm0102_recomp ../clean-3968 build-bench-resume/drag-final2 --dir build-b15/fixtures` PASS in 150 s. The on leg logged 26 tactics rows, and Player Ratings showed `sub 6` for Edu and `on 6` for David Bentley (substitute 15), with 26 rows a side. Arsenal 2-0 W.B.A. at full time, no message box. The off control passed.
- `record-play.log` prints FAIL once: the inner verdict of `bench_option_run` for the bench-of-9 control (step 3), which `bench_record_run.py:188` says is ignored there. The step's own check (no `bosman_match_rows.dat`) passed.
- The older open notes above are closed by later work: engine arrays 0x6e1090, 0x6dbc50, 0x6c30e0, 0x6c3aa0 (bench_engine.c), contracts 0x4ca6d0 (bench_record.c), appearance clauses 0x8c39f0 (read and left at 20 rows: unused substitutes are skipped, omissions come from the squad list, tools/recomp/bench_record.py:45), screen displacement RISK (the screen layout is appended at +0xc4e2, not inserted).
- Untracked files that must not be committed: `CM0102.iso`, `cm0102_3968.exe` (game files), and `gitignore`, `gitignore-1` (stray copies identical to `.gitignore`, dated 2026-11-26 13:05).
