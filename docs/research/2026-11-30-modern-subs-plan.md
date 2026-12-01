# Modern substitution rules: phase plan

Goal: one option gives a 2001/02 game today's substitution rules from the first day. Every competition with a
2026/27 count in the rules table uses it; a competition without one uses the player's counts; friendlies have a
count pair of their own, 15 named and 15 used by default. Later, the game may also limit how substitutions are made
(stoppages), after research and the user's choice (Phase 4).

Background: the option `modern_substitutions` ("2026/27 subs rules") exists. With it on, `override_fixture`
(`src/recomp_rt/win/season_kind_subs.c`) gives each new fixture the 2026/27 counts of its competition
(`season_subs_rule(2026, file)`), after the game's own setters `Comp::set_fixture_substitutes` 0x48f2d0,
`AusNsl` 0x4124e0, `FraCup`/`FraLgeCup` 0x5bb100 and `GreCup` 0x5ea3d0. A count missing from the table keeps the
competition's own (the original's 3 used from 5 named in most), and the counts `substitutions` and `bench_size` are
ignored. On 2026-11-30, with the table of the game folder: of 184 competition classes, 113 get both counts, 11 one,
60 neither (`build-subs-8/subs2026/all.tsv`, made with the game's own lookup). Among the 60: the World Cup and
other national team tournaments, the Brazil state leagues, Irish and Welsh cups, competitions that no longer exist,
and the generic classes (Cup, League, MiniCup, MiniLeague, Friendly, ...), which friendlies use.

Builds on the bench of 15 and up to 15 substitutions (merged into the fork's `main` 2026-11-30,
[2026-11-27-subs-15-plan.md](2026-11-27-subs-15-plan.md)).

Each phase is one session. Run `/clear` between phases and start the next with:

> Read docs/research/2026-11-30-modern-subs-plan.md and do Phase N. Follow its rules.

## Decisions of the user

- 2026-11-30: option 2 of three: a count pair of its own for friendlies, and the counts `substitutions` and
  `bench_size` fill the gaps of the 2026/27 rules for every other competition (the table's count wins where there
  is one).
- 2026-11-30: friendlies default to 15 named and 15 used. International friendlies the same as club friendlies
  ("let's not create more complex stuff"), although Law 3 of 2026/27 allows 8 (11 by agreement) in national A team
  friendlies.
- 2026-11-30: consider how substitutions are made (Phase 4).
- 2026-11-30: the friendly pair and the gap filling apply only while `modern_substitutions` is on, so a game with
  the default options plays and saves as now.
- 2026-11-30 (after Phase 4): (a) 3 substitution opportunities a side during play, the breaks free, for human and
  computer, in every fixture that is not a friendly whose substitutes used are more than 3; (a+) unused ones carry
  into extra time, and every fixture that goes to extra time gives one more substitute and one more opportunity;
  both (b1) a line in the box on return to the match and (b2) a line on the tactics screen; (c) measure the
  computer's use first, a grouping rule only if it often runs out. Only while `modern_substitutions` is on.

## Rules for every phase

- Branch `modern-subs` (from `main` 8fb2437c). Do not commit or push without the user's approval; offer one commit
  per phase, with no attribution lines. PRs go to the fork: `gh pr ... --repo dsamios/cm0102-bosman-edition`.
- Read the original before relying on a function (CLAUDE.md): `~/.venvs/cm0102/bin/python tools/research/orig.py
  dis|scan|calls ...`. Cite addresses.
- Use the words of GLOSSARY.md: bench, substitutes used, fixture, option, options screen, settings file.
- Must stay true: with the default options, the game plays and saves exactly as `main`
  (`tests/smoke/bench_checks.sh` and the same-save checks of docs/TESTING.md). Saves stay readable by older builds.
- At most 16 test games at once; watch the disk (the same-save checks fill it when too many run).
- Never commit CM0102.iso, cm0102_3968.exe or any part of the original game.
- At the end of a phase: append a dated entry to "Progress" (what changed, commands and results, what is left),
  tick the phase, and tell the user the next phase number.

## Phases

### [x] Phase 1: where a fixture gets its counts (research only, no code)

Answer, with addresses, in a section of a new research note `docs/research/2026-11-30-modern-subs.md`:
1. Does every fixture get its substitutes word (`+0x4d`) through one of the four wrapped setters? Scan the writes
   of `+0x4d` (`orig.py scan 4d`) and the calls of vtable `+0x7c`. List any path that makes a fixture without them
   (it would keep the original's counts under any option).
2. Friendlies: the original tells them apart with `Friendly::is_friendly_competition` 0x5c6710 (read 2026-11-30):
   true when the competition record is the Friendly object's own (`[this+4]`, 0x5c6714..0x5c6719) or its id
   (`[rec]`) is at least the record count `[0xae2378]` minus 0x7f, one of the last 127 slots that friendly
   tournaments use (0x5c6723..0x5c6733). Callers pass the global Friendly object `[0xae2c74]` and the
   competition's record `[comp+4]` (0x48f17a..0x48f18c). Check that this holds for the competition the setter
   gets: a single friendly, a friendly tournament (MiniCup, MiniLeague) and its stages (0x48f2d0 may defer to the
   parent), and international friendlies of national teams.
3. Which counts the setters write before `override_fixture` for the generic classes and for friendlies (the
   original's defaults: `Comp::Comp` 0x48c5c9 named 5, 0x48c5cd used 3; others may differ).
4. Network games: the host makes the fixtures; confirm the joiner reads the counts from the fixture, so only the
   host's options count.
Output: the research note, and the rule for the code as a short table (competition kind -> counts).

### [x] Phase 2: the friendly counts and the gap filling (code)

- Two new options (names to settle with the user): `friendly_substitutions` and `friendly_bench`,
  `competition|0..15`, default 15. Rows on the options screen next to "2026/27 subs rules", with help text that
  says they act only while it is on.
- `override_fixture`: with `modern_substitutions` on, a friendly (Phase 1 test) takes the friendly pair; any other
  fixture takes the table's 2026/27 count where there is one, else `substitutions` / `bench_size`, else its own.
  Substitutes used never above the bench (as now). Put the choice in a pure function so a ctest can check every
  case without a game.
- Help texts: `modern_substitutions` no longer "overrides manual counts" (options.c, options_screen.c), CHANGELOG,
  docs/TESTING.md if a check is added.
- Log line (an existing switch or a new `RECOMP_MODERN_SUBS_LOG`): per new fixture, the competition file and the
  counts it got and from where (table, counts, friendly pair, own).
- From Phase 1 (research note, "Rule for the code"): a stage's wrap must not override again after 0x48f2d0
  deferred to the parent; the friendly test needs `[0xae2c74]` not null; cover the fixtures made without the
  wraps that the game plays: UsaMls 0x908c27/0x908d7a, `season_mls.c` make_season, WcEuropeLeague 0x91ddf4,
  WcSouthAmericanLeague 0x9225c1.

### [x] Phase 3: checks

- The gate `tests/smoke/bench_checks.sh` and the same-save checks against `main` (new game, start.sav,
  prematch.sav, `--match`) with the default options: unchanged.
- A run with `modern_substitutions` on, `substitutions = 5`, `bench_size = 9`, the friendly pair at 15: every
  logged fixture has the counts of the Phase 2 rule (World Cup and Brazil state leagues 5 from 9, La Liga 5 from 12,
  friendlies 15 from 15), repeatable, no message box. Pre-season friendlies with 12 or more who came on still pass
  the readers of extension rows (as `tests/smoke/subs15_run.py`).
- Full CTest.

### [x] Phase 4: how substitutions are made (research only, then the user's choice)

Today only the two counts are enforced (bench, substitutes used, `MATCH_MAN +0x17`). Law 3 also limits how:
1. Read the 2026/27 Law 3 text and write down the rules that a match of the game can meet: at most 3 substitution
   opportunities a team during play, half-time and the breaks before extra time not counted; extra time: an extra
   opportunity, and a sixth substitute where the competition allows it; friendlies of national A teams 3
   opportunities. Concussion substitutes have no place in the game (no concussions); say so.
2. Read the code: the tactics screen queue and its apply on return to the match (`queue_substitution` 0x8ac100, the
   drag test 0x89cdf5..0x89ce09, apply 0x8a8630 at 0x8a8657..0x8a8927 and 0x8a80d0); the computer's
   `make_substitutions` 0x6e1090 (called at 0x6d0e3f, 0x6d1647): how many substitutions one call makes, and when it
   is called; how the engine knows half-time and extra time; what a network joiner does.
3. Options for the user, each with what it costs: for example (a) count an opportunity at each return from the
   tactics screen that brings on at least one player, and at each call of the computer that does; (b) a line on the
   tactics screen with the opportunities left; (c) the computer groups its substitutions; (d) leave as now.
Output: a section in the research note; no code until the user chooses. Implementation phases follow from the
choice.

### [x] Phase 5: substitution opportunities (code)

From the user's choice after Phase 4 and the research note, section "Phase 4" (read it first; it cites the sites).
- A per-match count of each side (opportunities used, the clock of the last one), made when a match starts
  (`init_match` 0x6b7f20 or `MATCH_MAN::init` 0x6db500). Check first that a match in progress is never saved.
- The rule as a pure function with a ctest: the limit (3; none for a friendly or for substitutes used 3 or fewer;
  one more after the move to extra time), a break (state `+0x8eb2` 8 with the clock at 0x1ef, 0x3de or 0x483, or the
  clock 0..1 before kick-off), the same stoppage (the same clock).
- Count: a fall of `+0x17` outside a break (after `make_substitutions` 0x6e1090 and after the pairs of
  `apply_changes` 0x8a80d0). With none left outside a break, read `+0x17` as 0 at 0x6e10a1, 0x6d0bff, 0x6d0e2d,
  0x6cdba2, 0x6d163b and the drag test 0x89cdfe (with the fork's INSNS 0x89ce05).
- Extra time: at the move to 0x483 (0x6bdc88, 0x6bdd7e) `+0x17` and the limit up by one, never past the unused bench.
- (b1): "Substitution opportunities left: N" in `build_return_to_match_text` 0x8a8630.
- A log switch (`RECOMP_MODERN_SUBS_LOG` or a new one): per match and side, each opportunity (minute, players on,
  break or not, who: human or computer) and the total.
- Help texts (options.c, options screen), README, CHANGELOG, GLOSSARY ("substitution opportunity").

### [x] Phase 6: the line on the tactics screen (code)

- (b2): the opportunities left on the match tactics screen (`tactics_screen_build` 0x899ea0), in the normal and
  widescreen layouts, only for a live match with the limit. Screenshots of both.

### [x] Phase 7: checks and the measurement

- The gate `tests/smoke/bench_checks.sh` and the same-save checks against `main` with the default options:
  unchanged. Full CTest.
- A run with `modern_substitutions` on and `substitutions = 5`: from the log, no side uses more than 3
  opportunities during play (4 in a match with extra time), breaks not counted, repeatable, no message box. A human
  match (as `tests/smoke/substitutions_run.py`) with substitutions at half-time and in play: the bench stops being
  draggable after the third opportunity, the lines show the count.
- (c) The measurement: how often a computer side ends a match with opportunities used up and substitutes left, and
  how often it then plays an injury with 10. Report it to the user, who decides on a grouping rule (Phase 8).

### [ ] Phase 8: a grouping rule for the computer (only if the user asks after Phase 7)

## Progress

- 2026-11-30: plan written (branch `modern-subs` from `main` 8fb2437c). Facts used: the 2026/27 coverage count
  above (game's own lookup, `build-subs-8/subs2026/list.c`); `Friendly::is_friendly_competition` 0x5c6710 and its
  call pattern at 0x48f17a..0x48f18c read in the original; Law 3 friendly limits (2025/26 Law 3; IFAB changes
  2026/27) found on the web, to read in full in Phase 4.
- 2026-11-30: Phase 1 done (research only): `docs/research/2026-11-30-modern-subs.md`, section "Phase 1".
  1. Not every fixture passes the four wraps. Setter calls: 0x51b72b, 0x51cde0, 0x6837ae (and 0x48f2f4, a stage
     deferring to its parent). Copies keep their source's word (13 callers of add_fixture 0x5aa680). Fixtures that
     the game plays with counts written by their maker: friendlies (0x5c6272, already hooked), the MLS season
     (0x9087eb..0x908822; `season_mls.c:534`), the 2001 World Cup qualifiers of Europe (0x91dbdf..0x91dc0b) and
     South America (0x9223be..0x9223ec). So the option misses the MLS regular season today (its 2026/27 pair is
     5 from 9). EuroChampQual's historic fixtures (1998/99) are all played before the start.
  2. The friendly test holds: single and international friendlies carry `[Friendly+4]` (0x5c616b); MiniCup and
     MiniLeague take one of the last 127 records (0x5c5bf4..0x5c5c1d) and have no stages; B and Under 21 matches
     copy the senior friendly's word (0x7e6773..0x7e6785). Stages defer to the parent in 0x48f2d0, and today the
     outer wrap's second override writes nothing only because `cup_stage`/`league_stage` have no row.
  3. Friendlies and friendly tournaments are 9 and 9 (0x5c625e..0x5c6272, 0x765ca8, 0x766635). The own counts of
     the 62 competitions without a full 2026/27 pair come from a rules report of the first day (2001, all
     nations, build-subs-8): `tests/seasons/rules_report_check.py --run build-subs-8/cm0102_recomp ../clean-3968
     --year 2001 --start-only --nations all` (report complete, 169 competitions; "no expected file" only).
     Mostly 3 from 7 (World Cup, qualifiers, Brazil state leagues) or 3 from 5.
  4. The joiner runs only `run_network_client` 0x7fdc00 (0x81fe16): only the host's options count.
  Left for Phase 2: the items "From Phase 1" above, and the option names with the user. Next: Phase 2.
- 2026-11-30: Phase 2 done (code; commit 143d5546). Build `build-modern` (new; `build-subs-8` kept as the `main`
  reference).
  - Options `friendly_substitutions` and `friendly_bench` (`competition|0..15`, default 15; names as in the plan,
    kept by the user 2026-11-30), rows "Friendly subs" and "Friendly bench" on the Squads tab under "2026/27 subs
    rules", with the note "Only with 2026/27 subs rules". Help texts of `modern_substitutions` (options.c, options
    screen: "counts fill gaps"), README, CHANGELOG, docs/TESTING.md.
  - The choice is the pure `subs_choose` (`src/recomp_rt/win/subs_choice.c`); `override_fixture`
    (season_kind_subs.c) reads the options, the 2026/27 row and the friendly test and writes its word. Friendly:
    the friendly hook, or `Friendly::is_friendly_competition` 0x5c6710 rebuilt in C on `[0xae2c74]` (null test, and
    a record that is readable). A stage skips the outer override when 0x48f2d0 defers (the test of
    0x48f2d0..0x48f2e9, read before the call). The MLS season: hooks at 0x908c1e and 0x908d77 (`push 1` before the
    adds 0x908c27/0x908d7a, `rt_fixture_subs(esi, fixture)`) and a call in `season_mls.c` make_season.
  - Correction of Phase 1: the World Cup qualifier makers 0x91db60 and 0x922350 never run (`load_2002_campaign` is
    skipped: campaign year at least 2004 at 0x9182db..0x9182e6, cmp 0x91846f; seasons.py 0x918473/0x9204b8). A run
    with temporary wraps on 0x91b760, 0x91db60 and 0x9216d0 saw no call, so they got no hook. Research note
    section 1 corrected.
  - Log: `RECOMP_MODERN_SUBS_LOG=1`, one line per call of `override_fixture`: file, "(friendly)", clubs (only
    records of the club table: a Cup/League prototype holds stack bytes), day and year, bench and used with their
    source (own, table, counts, friendly pair, test) and the word. Cup and League log once per prototype, not per
    fixture.
  - Checks: CTest `subs_choice` (new, 2,401,012 cases), `substitutions` (updated: the counts fill the table's
    gaps, the friendly pair), `options`, `season_subs`, `bench_storage`, `layout_reads(_kept)`, `qsort6`: pass.
    Full CTest of `build-modern` (`ctest -j6`): 145 tests, all pass but 4 that skip themselves (cup_east_reach,
    season_club_ids, season_arg_zones_check, dmg_background).
    `tests/smoke/substitutions_run.py build-modern/cm0102_recomp ../clean-3968 OUT`: ok in both modes (screens
    looked at: the two rows fit). Same-save with the default options, 14 days, `--runs normal,again --ref-build
    build-subs-8/cm0102_recomp`: PASS (the save equals `main`'s). The same-save game with
    `modern_substitutions = on`, `substitutions = 5`, `bench_size = 9`: 14 days, both runs the same save, no
    message box; friendly 373 lines all 15 from 15 (friendly pair), european_cup and uefa_cup 5 from 12 (table),
    goldcup, intertoto_cup and wc_oceania_league 5 from 9 (counts). An all-leagues new game to the first news with
    the same options: 1871 lines, no message box; usa_mls 121 fixtures 5 from 9 (table, through the new hook), the
    Brazil state leagues without a 2026/27 count 5 from 9 (counts), Minas Gerais and Rio 5 from 12 (bench from the
    table, used from the counts).
  - Left for Phase 3: the gate `tests/smoke/bench_checks.sh`, the other same-save checks (start.sav,
    prematch.sav, `--match`), the logged run of the plan. No world_cup fixture was logged up to the first news
    (all leagues) or in 14 days (England), so the run must play until the World Cup makes its fixtures, or find
    where it makes them, to see its 5 from 9.
  Next: Phase 3.
- 2026-11-30: Phase 3 done (checks, and one fix; commit 934380bc). Build `build-modern`, reference `build-subs-8`
  (`main`).
  - Found: a stage whose parent is not yet in the competition table `[0xadadfc]` when `League::create_fixtures`
    0x6835c0 packs its prototype (0x6837ae) does not defer in 0x48f2d0, so the wrap gave it the counts of
    `league_stage` (no row: the player's counts) and every fixture of the stage copies that word (0x683a55,
    0x683dee). An all-leagues game had 66 such stages, for example the Italian cup groups (5 from 9 instead of 5
    from 15) and the Brazilian third division (5 from 9 instead of 5 from 12). Fix (season_kind_subs.c): wraps of
    `League_Stage::League_Stage` 0x68b100 and `Cup_Stage::Cup_Stage` 0x522e00 note the parent (first argument,
    read at 0x68b248 and 0x522e77..0x522ea5); `override_fixture` takes the parent's rule for a stage whose note's
    parent holds the stage's record, and the log line names the parent's file with "(stage)". CTest
    `substitutions` checks it (a stage with no note, with its parent, with itself, with another record). Research
    note: correction in section 1, a row in "Rule for the code".
  - New: `tests/smoke/modern_subs_run.py` (the logged run; docs/TESTING.md) and the build target `subs2026_list`
    (`tools/seasons/subs2026_list.c`, the 2026/27 counts of each class by the game's lookup; its output equals
    `build-subs-8/subs2026/all.tsv`). The run requires the readers of extension rows that friendlies reach (club
    records, board, reaction news): the competition totals and stats are read only after league and cup matches
    (0x4a25f0 from 0x49f570 at 0x4a19c3; 0x49f570 from `Cup::process_fixture` 0x51a299 and `League::add_result`
    0x685f4a), where 5 used and row order bring on no one from rows 20.. .
  - The World Cup makes its fixtures at its group draw on 27 December 2001 (`update_for_date` 0x92f1a0 calls
    `run_group_draw` 0x92e7f0 at 0x92f20e, day from `set_up_rules` 0x92d2bd), so the England run plays 170 days.
  - `python3 tests/smoke/modern_subs_run.py build-modern/cm0102_recomp ../clean-3968 build-modern/modern-england
    --days 170 --quit-ms 2400000 --expect world_cup=9/5 --expect eng_prm=9/5` PASS (11 min): 959 fixture lines in 19
    files, none wrong; world_cup 8 (group prototypes) 5 from 9, friendly 431 15 from 15, european_cup and uefa_cup
    5 from 12, eng_prm 5 from 9; both runs the same save, no message box; 413 sides with 12 or more who came on, 2378
    in extension rows, stats 1164, clauses 2378, board 1806, club records 1993, reaction news 1253, unused taken 0,
    1497 events in extension rows, none of a logged type.
  - `... build-modern/modern-all --all --expect spa_first=12/5 --expect bra_reg_sp=9/5 --expect bra_reg_rio=12/5
    --expect usa_mls=9/5` PASS (7 min): 2467 lines in 126 files, none wrong, no `league_stage` line left (the 66
    stages now name their parents); spa_first 5 from 12, the Brazil state leagues without a 2026/27 count 5 from 9,
    Rio, Minas Gerais and Gaúcho 5 from 12, usa_mls 123 lines 5 from 9, ita_cup and ita_c_cup 5 from 15, friendly
    1347 lines 15 from 15; both runs the same save, no message box. On the Phase 2 build the same run had 66
    `league_stage` lines at 5 from 9.
  - Gate `tests/smoke/bench_checks.sh build-modern ../clean-3968 build/bench-15-reference/start.sav
    build/cm0102_recomp-before-bench-15`: PASS, 15 steps (also before the fix).
  - Same-save against `main` (`--ref-build build-subs-8/cm0102_recomp --jobs 6`, saves of
    `build-subs-8/cleanup-fixtures`): new game PASS (31 runs). start.sav, prematch.sav and `--match`: ref-build ok
    (the same save as `main`) and every run ok but season-code-off and kinds-base (start.sav, prematch.sav),
    original-faults-keep (start.sav) and season-code-off (match); `main` itself fails the same runs in the same
    parts (run with build-subs-8 as the program, `--runs`), as at the subs-15 merge.
  - Full CTest of `build-modern` (`ctest -j6`): 145 tests, all pass but 4 that skip themselves (cup_east_reach,
    season_club_ids, season_arg_zones_check, dmg_background).
  - Not checked: whether the season rules (changing_rules on, `apply` in the wraps) give such a stage its parent's
    counts; the plan's runs use changing_rules off. Next: Phase 4.
- 2026-11-30: Phase 4 done (research only, no code): research note, section "Phase 4".
  1. Law 3 of 2026/27 (IFAB site, the-players and law-changes/latest, read 2026-11-30): 3 opportunities a side during
     play where 5 may be used; half-time, the break before extra time and half-time of extra time free; several
     substitutions in one stoppage are one opportunity; unused ones carry into extra time; a sixth substitute and a
     fourth opportunity only where the competition allows it. New for 2026/27: senior A friendlies 8 used (11 by
     agreement) with 3 opportunities (not followed, decision of 2026-11-30), the 10-second rule (no place in the
     game). Concussion substitutes: no place (no concussions).
  2. Code: `make_substitutions` 0x6e1090 can bring on all the substitutions left in one call; it has six calls, not
     two (stoppages 0x6c5854/0x6c59f9 at most every 5 minutes from a random minute 11..60, injury 0x6d0e3f, sending
     off 0x6cdbbc/0x6cdbfa, queued fouls 0x6d164d; the plan's 0x6d1647 is the `lea` before it), only for sides the
     computer runs. The human: one return from the tactics screen = one event 0x8a8264..0x8a82b2 and one
     `apply_substitution` 0x8ac3d0 per pair; the drag test 0x89cde8..0x89ce09. A break: state `+0x8eb2` 8 with the
     clock at 0x1ef, 0x3de or 0x483 (`period_completed` 0x6bd930). Network: the tactics screen of a joiner runs on
     the host.
  3. Options (a) count opportunities, (a+) extra time, (b1) a line in the return box, (b2) a line on the tactics
     screen, (c) the computer groups, (d) leave as now; recommendation (a) + (a+) + (b1) + the measurement of (c).
  The user chose (2026-11-30, "Decisions of the user"): (a) + (a+), (b1) and (b2), and the measurement of (c)
  first; Phases 5 to 8 added. Next: Phase 5.
- 2026-11-30: Phase 5 done (code; commit 779775e3). Build `build-modern`; facts read in the original are in the research
  note, section "Phase 5".
  - A match in progress is never saved: the match screen is a flagged screen (0x718acd), and the autosave
    (0x7616d8) and Save Game (0x762714, "Unable To Save") refuse while one is open. So the count lives in host memory
    for the life of an engine (`src/recomp_rt/win/match_subs.c`): a slot per engine, taken in the wrap of
    `init_match` 0x6b7f20 (season_match_grid.c calls `rt_subs_opp_match_start`), freed by a new wrap of the
    destructor 0x6b97a0. With `modern_substitutions` off no slot is taken and every hook gives the original's value.
  - The rule is the pure `src/recomp_rt/win/subs_opportunity.c` (limit, break, same stoppage, extra time), CTest
    `subs_opportunity` (new, 57,989 checks). Limit 3, none for a friendly or for substitutes used 3 or fewer. A break:
    state 8 with the clock 0..1, 0x1ef, 0x3de or 0x483, never in a quick match (`quick_simulate_match` counts the clock
    in minutes, 0x6beec8, 0x6bfe01).
  - Decision taken in this phase (to confirm with the user): a 'B' or Under 21 International (records `[0x9cf794]`,
    `[0x9cf798]`) has no limit, as a friendly. `ReserveComp::add_b_or_under21_fixture` 0x7e6720 copies the senior's
    word, so before a friendly it has 15 from 15; the first run gave such a match a limit of 3 with 15 substitutes.
  - Count: wraps of `make_substitutions` 0x6e1090 (computer) and `apply_changes` 0x8a80d0 (human; engine at screen +4,
    side +0xde9) note a fall of `+0x17`. Limit: `tools/recomp/subs_opportunity.py` makes the reads 0x6e10a1, 0x6d0bff,
    0x6d0e2d, 0x6cdba2, 0x6d163b and the drag test 0x89cdfe read 0 with none left outside a break. Extra time: at
    0x6bdc88 and 0x6bdd7e `+0x17` up by one (never past the unused bench, rows as 0x6e11f4..0x6e123d) and the limit up
    by one. (b1): at 0x8a8939 `rt_subs_opp_return_text` adds "Substitution opportunities left: N." to the box when
    substitutions are queued and the side has a limit (with a sentence that a break uses none). Log:
    `RECOMP_MODERN_SUBS_LOG=1` adds lines "subs opportunity:" (start, each opportunity with minute, clock, players on,
    break or play, computer or human, extra time, totals at the end).
  - Help texts: options.c, the options screen note ("Per competition; 3 opportunities", screenshots of both layouts
    looked at: it fits), README, CHANGELOG, GLOSSARY ("Substitution opportunity").
  - Checks: CTest `subs_opportunity`, `subs_choice`, `substitutions`, `options` pass; full CTest of `build-modern`
    (`ctest -j6`): 146 tests, all pass but the 4 that skip themselves. Same-save with the default options against
    `main` (`tests/smoke/smoke_run.py build-modern/cm0102_recomp ../clean-3968 --same-save --runs normal,again
    --ref-build build-subs-8/cm0102_recomp`): PASS. `tests/smoke/substitutions_run.py`: ok in both modes.
    `python3 tests/smoke/modern_subs_run.py build-modern/cm0102_recomp ../clean-3968 build-modern/opp-england2 --days 45
    --quit-ms 1200000 --expect eng_prm=9/5` PASS (with its forced substitutions, RECOMP_SUBS15_FORCE=5): both runs the
    same save and the same opportunity lines; 2196 matches, 1300 sides with a limit, none over it
    (752 used 0, 488 used 1, 59 used 2, 1 used 3), 26 sides in extra time (substitutions left 0 -> 1, a 4th
    opportunity), 11 sides with substitutions at half-time logged as "break" (the clock stays at 0x1ef in the break),
    22 B or Under 21 matches without a limit.
  - Not checked yet (Phase 7): a human match (no run drives the tactics screen in a match: `substitutions_run.py` only
    drives the options screen), so the human count, the drag test and the box line have not run; the measurement
    without forced substitutions.
  Next: Phase 6.
- 2026-11-30: Phase 6 done (code; commit ac60c344). Build `build-modern`; facts in the research note, section "Phase 6".
  - The line: `rt_subs_opp_tactics_line` (match_subs.c), called from the wrap of `tactics_screen_build` 0x899ea0
    (columns.c) with the screen = slot 0 of the current node (`node_slot(0)`; the builder reads it first, 0x899fed..0x89a040;
    ecx is not the screen at entry). One text item of the current display (`Display::add_item` 0x55f990, 18 arguments),
    at 800x600 x 110..250, y 108..134: the heading row, left of the formation. Text "Opportunities left: N" (the full
    "Substitution opportunities left: N" clipped in classic: the box is 142 pixels, the text 174). Only for a live match
    with a limit (side 0 or 1 at screen +0xde9); with the option off nothing is added.
  - Screenshots (job folder, not committed; they show the original's graphics): widescreen
    `$JOB/v6-widescreen/shots/3-tactics.png` and classic `$JOB/v6-classic/shots/3-tactics.png` (job folder
    /Users/dsamios/.claude/jobs/cc583ca3/tmp). Both show "Opportunities left: 3" with the 4-4-2 heading unclipped.
  - Default options: the tactics screen of the new build is byte-identical to `main` (build-subs-8, same save, widescreen,
    `cmp` of 3-tactics.bmp and the proceed screen 2b-proceed.bmp); no line logged.
  - Checks: full CTest of `build-modern` (`ctest -j6`): 146 tests, all pass but the 4 that skip themselves.
  - Runs: a live match (prematch15m.sav, Arsenal v W.B.A., `modern_substitutions = on`, `substitutions = 5`, bench 9),
    the tactics screen 4 s after kick-off in both modes: the line shows 3 (no opportunity used yet), one log line
    "tactics line, side 0, 3 left".
  - Not checked: the count after opportunities are used (it reads 3 at the open, so a screen reopened after a
    substitution should show 2; the same code path, not run), the line during a break, the line for the away side
    of a human match (the screen's side), a network joiner. The count is the one at the screen's build: a substitution
    queued on the screen counts only on return, as the box does.
  Next: Phase 7.
- 2026-11-30: Phase 7 done (checks and the measurement; commits 6920cfd6, 3479579c). Build `build-modern`.
  - Code: the injury call of `make_substitutions` (0x6d0e3f, return address 0x6d0e44) is logged under
    `RECOMP_MODERN_SUBS_LOG` as "subs opportunity: injury": the side's state before the call (no substitutes left,
    break, no limit, opportunity left, no opportunity left), used of limit, left, unused bench, made (`match_subs.c`).
    Option off: no slot, no line; the tactics screen and the saves are as before.
  - Checks: full CTest `ctest -j6` of `build-modern`: 146 of 146 pass (4 skip themselves, as before). Gate
    `tests/smoke/bench_checks.sh build-modern ../clean-3968 build/bench-15-reference/start.sav
    build/cm0102_recomp-before-bench-15`: PASS, 15 steps. Same-save, new game, defaults, against `main`
    (`smoke_run.py --same-save --runs normal,again --ref-build build-subs-8/cm0102_recomp`, 14 days): PASS, the save
    equals `main`'s and repeats. start.sav, prematch.sav and `--match` re-run afterwards against build-subs-8 (`--save`, `--match`, `--jobs 6`, saves of build-subs-8/cleanup-fixtures): start.sav and prematch.sav fail only in the runs that fail in Phase 3 (season-code-off, kinds-base, original-faults-keep); `--match` fails only season-code-off; ref-build equal in all three. A first `--match` run with all 25 games at once broke the timing (not repeatable even for the same build); the rerun with six at a time is the result.
  - Human match: `tests/smoke/subs_opportunity_run.py build-modern/cm0102_recomp ../clean-3968 OUT --dir FIXTURES`
    (new; prematch15s.sav with `modern_substitutions = on`, `substitutions = 5`, `bench_size = 9`; the fixture keeps its
    own 15 from 15, so the limit of 3 comes from the option at kick-off). PASS: Arsenal limit 3; play opportunities 1
    (19'), 2 (47'), 3 (77'); the half-time visit a break, counted at 2 (not counted); the tactics line 3, 2, 1, 0; Arsenal
    total 3 of 3 and 1 at breaks; the visit with no opportunity left queued nothing (the dump reads "Opportunities left:
    0", the bench player stayed on the bench); full time, no message box. The first attempt failed on the test, not the
    game: the bench rows shift as players come on, and a target slot had been sent off. Its steps and checks are fixed.
  - Opportunity checks (`modern_subs_run.py`, now also `--natural`: the computer makes its own substitutions): each
    total equals its counted play opportunities (breaks and "same stoppage" are not counted), no side is over its limit,
    the two runs log the same opportunity lines. England, 45 days, both runs of the same save, no message box:
    forced (`RECOMP_SUBS15_FORCE=5`, `--expect eng_prm=9/5`): 2196 matches, 4383 computer sides, 474 ended with the
    opportunities used up and substitutes left, 36 computer injuries (none at the limit), readers and expects pass.
    Natural (`--natural`): 2207 matches, 4406 computer sides, 764 (17 %) ended with the opportunities used up and
    substitutes left, 171 computer injuries, none at the limit, none with no substitute left.
  - (c), for the user: in this sample a computer side that used up its opportunities and still had substitutes did not
    play an injury with 10 men: every computer injury came while the side had an opportunity left, and the substitute
    was made. The sample is one league set (England 2001/02, 45 days, twice the same run) and 171 injuries, so it is a
    small sample of injuries; a grouping rule (Phase 8) is not needed on this evidence. The user decides.
  - Logs: the checker's first run flagged every total of a side with no limit (a friendly, limit 0) as wrong; fixed
    (limited sides only) and re-checked on the same logs: no problem in either run.
  Next: Phase 8 only if the user asks (the measurement above); the phases are otherwise done.
