# Modern substitution rules (research, 2026-11-30)

Research for the 2026/27 substitutions (`docs/specs/2026-12-14-2026-27-substitutions-spec.md`). Read in the clean
3.9.68 cm0102.exe with `tools/research/orig.py` (`dis`, `scan`, `calls`), unless a line says otherwise.

This is the record of the first version, made in steps called phases. Its names differ from the spec's: one option
`modern_substitutions` did both rules (the counts and the opportunities); the options `substitutions` and
`bench_size` are now the rule options `substitutes_used` and `bench_size`; friendlies had their own pair
(`friendly_substitutions`, `friendly_bench`), and now take `bench_size` and `substitutes_used`; `override_fixture`
is now `rule_counts` (`win/season_kind_subs.c`). The facts of the original are the same.

Words: a fixture holds its counts in the word `+0x4d`: the bench (named substitutes) in bits 0 to 3, the
substitutes used in bits 4 to 7. A competition holds its own pair at `+0x49` (bench) and `+0x4a` (substitutes
used). "The wraps" are the four wraps of `src/recomp_rt/win/season_kind_subs.c` (Comp 0x48f2d0, AusNsl
0x4124e0, FraCup/FraLgeCup 0x5bb100, GreCup 0x5ea3d0). "The friendly hook" is `rt_friendly_fixture_subs`, which
`tools/recomp/bench_friendly.py` calls at 0x5c6272. Both run `override_fixture`.

## Where a fixture gets its counts (phase 1)

### 1. Paths that make a fixture

Every fixture goes into the fixture list through `FIXTURE_MANAGER::add_fixture` 0x5aa680. That function sets
only bit 11 of the word (0x5aa72e..0x5aa770) and never touches the counts. So the question is where each caller's
fixture got its low byte. `orig.py calls 5aa680` lists 31 calls in 20 functions (A, B and C below cover all of them). `orig.py scan 4d` lists every
write of `+0x4d`; the stack-built fixtures are written with other displacements (`[esp + base + 0x4d]`), so each
caller was also read where it builds its fixture. A small reachability check over the `dis` output confirmed,
for the builders below, that no path reaches the add without passing the setter or the copy.

The setter slot is vtable `+0x7c`. Its only calls are 0x48f2f4 (inside 0x48f2d0, see "Stages" below), 0x51b72b,
0x51cde0 and 0x6837ae. Every competition class read here holds 0x48f2d0 in that slot: MiniCup 0x96d8ac,
MiniLeague 0x96d94c, Friendly 0x96ae7c, Cup_Stage 0x969468, League_Stage 0x96d0f0, UsaMls 0x970844.

**A. The setter fills the counts (the wraps see these):**

| Caller | Setter call | Adds | Note |
|---|---|---|---|
| `Cup::process_fixture` 0x51a150 | 0x51b72b | 0x51bb73, 0x51bf7e | after the call only bits 8, 9 and 11 change (0x51b751) |
| `Cup::create_tie_fixtures` 0x51cb90 | 0x51cde0 | 0x51cf58, 0x51d296 | after the call only bit 10 (0x51cdfc, 0x51ce03) |
| `League::create_fixtures` 0x6835c0 | 0x6837ae | 0x683a55, 0x683dee | after the call only bits 8, 9, 11 (0x683a1f..0x683a43) |

**B. A copy of a fixture that exists (it keeps the word of the fixture it copies):**

| Caller | Copy | Add | What it is |
|---|---|---|---|
| `Cup::process_fixture` 0x51a150 | 0x51a803..0x51a81c, 0x51ac80..0x51ac8f (from the fixture argument) | 0x51aecc | second leg or replay of the processed fixture |
| `Cup::move_round_fixtures_to_set_dates` 0x51ebe0 | 0x51edcd..0x51edda | 0x51f078 | moved fixture |
| `FinanceTable::daily_update` 0x59b9c0 | the stored fixture itself, removed (0x5abc30) and added again | 0x59bc74, 0x59bec3 | new venue |
| `FIXTURE_MANAGER::add_fixture` 0x5aa680 | itself (0x5aa978, 0x5aab96) or a copy (0x5aaa0a) | 0x5aa978, 0x5aaa33, 0x5aab96 | date clash |
| `reschedule_club_fixtures_near_date` 0x5abb10 | the stored fixture (0x5abbc6, then 0x5abbdc) | 0x5abbdc | new date |
| `resolve_same_day_clash` 0x5ae380, `move_nearby_club_fixtures` 0x5ae9d0 | copies at 0x5ae3fc, 0x5ae40c, 0x5aeb18, 0x5aecdd | 0x5ae507, 0x5ae56a, 0x5ae5e6, 0x5aec1c, 0x5aedd6 | new date |
| `League::move_fixtures_for_tv` 0x685640 | 0x685aa9..0x685ab6 | 0x685c79 | new date |
| `MANAGER_MANAGER::handle_fa_request` 0x6a9e60 | 0x6aa40e..0x6aa428 | 0x6aa45f | new date |
| `MATCH_DAY::MATCH_DAY` 0x6b3c10 | 0x6b3d2d..0x6b3d42 | 0x6b3d71 | postponed match |
| `match_day_apply_match_result` 0x6b5f00 | 0x6b602a..0x6b6041 (the fixture in the match record) | 0x6b6096 | abandoned match (`+0x47 == 0xfd`, 0x6b6021) played again; only bits 12 and 13 change (0x6b6066) |
| `ReserveComp::add_b_or_under21_fixture` 0x7e6720 | 0x7e6767..0x7e6785 | 0x7e6a48 | B or Under 21 match the day before a senior friendly (see 2) |
| `ReserveComp::schedule_reserve_fixtures` 0x7e6380 | 0x7e6503..0x7e6512 | 0x7e665d | reserve match from a senior fixture; for Belgium (nation key 0x9cf244) the low byte becomes 0x44, 4 named and 4 used (0x7e662f..0x7e6648) |

**C. The caller writes the counts itself, from `+0x49`/`+0x4a` or a constant (the wraps do not see these):**

| Caller | Write | Add | Matches the game plays? |
|---|---|---|---|
| `Friendly::process_friendly_reply` 0x5c5f40 | 0x5c625e..0x5c6272: low byte 0x99, 9 named and 9 used | 0x5c628b | yes, every friendly. The friendly hook already covers it. |
| `UsaMls::create_season_fixtures` 0x9086e0 | 0x9087eb..0x908822 packs `+0x49`/`+0x4a` into the prototype (`[esp+0x81]` = fixture `[esp+0x34]` + 0x4d) | 0x908c27, 0x908d7a | **yes**: the MLS regular season |
| the fork's MLS season of 2002 on (`src/recomp_rt/win/season_mls.c:534`, `make_season`) | the same packing in C | `season_mls.c:552` | **yes**, in a season game |
| `WcEuropeLeague::add_fixed_result` 0x91db60 | 0x91dbdf..0x91dc0b | 0x91ddf4 | **yes**: the 2002 World Cup qualifiers of Europe (`load_2002_campaign` 0x91b760, years 2000 and 2001 only, 0x91dbba..0x91dbc8). A date after today is added unplayed (0x91ddab..0x91dde3). |
| `WcSouthAmericanLeague::add_fixed_fixture` 0x922350 | 0x9223be..0x9223ec | 0x9225c1 | **yes**: the South American qualifiers (`load_2002_campaign` 0x9216d0, same years and the same date test 0x92258c..0x9225b0) |
| `EuroChampQual::add_historic_fixture` 0x582ef0 | 0x582f6f..0x582f9b | 0x583184 | no: years 1998 and 1999 only (0x582f43..0x582f58), all before any start |

So, apart from friendlies, four paths make fixtures that the game plays without the wraps: the MLS season (original
and fork) and the World Cup qualifiers of Europe and South America that remain on the first day. Under any option
they keep the competition's own counts. UsaMls has a 2026/27 row in the rules table (5 used, bench 9), so today the
option already misses the MLS regular season. The two World Cup qualifier classes have no row; with the gap
filling of Phase 2 they would miss the counts `substitutions` / `bench_size` unless the code covers them.

**Correction (2026-11-30, Phase 2).** The two World Cup qualifier rows above are wrong: no game plays those
fixtures. `add_fixed_result` 0x91db60 and `add_fixed_fixture` 0x922350 run only from `load_2002_campaign` (0x91b760,
0x9216d0), and the constructors (`WcEuropeLeague` 0x918200, `WcSouthAmericanLeague` 0x9202b0, both called from
0x830520 with the year `[0xae2c92]`, 0x830964) call it only when that year is not before the competition's year
`+0x40` (0x91846f, 0x9204b4). The constructor sets `+0x40` to the campaign year, 2004 at least (0x9182db..0x9182e6),
so a 2001 game skips it. In any other start year the fork skips it too (`tools/recomp/seasons.py`, 0x918473 and
0x9204b8, "the original never calls it"). A run with wraps on 0x91b760, 0x91db60 and 0x9216d0 (a new England game,
2 days, `build-modern` of Phase 2) saw no call. So only the MLS season (original and fork) needs a hook.

Copies (B) need nothing: the copy keeps the counts that its source got when it was made. The reserve fixtures
copy a senior fixture (Belgium: 4 and 4). The plan does not name reserve matches, so Phase 2 leaves them as they
are (they follow the senior fixture they copy).

**Stages.** `Comp::set_fixture_substitutes` 0x48f2d0 does not pack when the competition is a stage: when
`[comp+0x44]` is not 0xff and the competition table `[0xadadfc]` holds an object for the stage's record id
(`[[comp+4]]`), it calls that object's `+0x7c` with the same fixture and returns (0x48f2d0..0x48f2f7). The stage
constructors set `+4` to the record they get and `+0x44` to the stage number (`Cup_Stage::Cup_Stage` 0x522e40,
0x522e5b; `League_Stage::League_Stage` 0x68b173, 0x68b206) and copy the parent's `+0x49`/`+0x4a` (0x522ea5..0x522ebf,
0x68b24d..0x68b261). So a stage's fixture takes the parent's counts. With the wraps this runs as: wrap(stage) ->
wrap(parent) -> original packs, `override_fixture(parent)` -> back in wrap(stage), `override_fixture(stage)`.
The stage's file is `cup_stage` or `league_stage`, which has no row, so today the second call writes nothing.
**For Phase 2 this matters:** with gap filling, the second call would put `substitutions` / `bench_size` over the
parent's 2026/27 counts. Phase 2 must skip the override of the outer call when 0x48f2d0 deferred (the same test as
0x48f2d0..0x48f2e9), or resolve a stage to its parent before the lookup.

**Correction (2026-11-30, Phase 3).** A stage does not always defer. `League::create_fixtures` 0x6835c0 packs the
prototype of a stage (0x6837ae) while the stage is made, and the stage's parent is not yet in the competition table
`[0xadadfc]` when its constructor or set-up makes its stages, so 0x48f2d0 packs the stage's own counts (copied from
the parent, see above) and the wrap sees the stage; every fixture of the stage copies the prototype's word
(0x683a55, 0x683dee). In an all-leagues new game 66 such prototypes were logged as `league_stage` with the player's
counts (5 from 9), next to their parents (for example the Italian cup, 5 from 15 in the table, and the Brazilian
third division, 5 from 12). The stage keeps only the record at `+4`, not the parent (`League_Stage::League_Stage`
0x68b100: parent `[esp+0x228]`, read at 0x68b248; `Cup_Stage::Cup_Stage` 0x522e00: parent `[esp+0x22c]`, read at
0x522e77..0x522ea5). Phase 3 wraps both constructors to note the parent, and `override_fixture` takes the parent's
rule for a stage (a note whose parent holds the stage's record). The World Cup's group stages, made at its draw on
27 December, defer as described.

### 2. Friendlies

`Friendly::is_friendly_competition` 0x5c6710 (thiscall on the Friendly object, argument a competition record):
true when the record is the Friendly object's own `[this+4]` (0x5c6714..0x5c6719), or its id `[rec]` is at least
`[0xae2378] - 0x7f` (0x5c6723..0x5c6733). The original calls it with the global Friendly object `[0xae2c74]`
after a null test (0x48f17a..0x48f18c, also 0x5aaaef..0x5aaafe). Phase 2 must make the same null test.

- `Friendly::Friendly` 0x5c1f80 sets `[this+4]` to the record of key 0x9cf668 (0x5c20db..0x5c2102) and
  `[this+0xaf]` to `[0xae2378] - 0x7f`, the first friendly record (0x5c2105..0x5c210d).
- **A single friendly** (pre-season friendlies and tours, a friendly the human arranges or accepts):
  `process_friendly_reply` puts `[Friendly+4]` into the fixture's record `+0x14` (0x5c6166..0x5c616b, fixture at
  `[esp+0x14]`, 0x5c6262), so the test is true by its first branch. The friendly hook gets the Friendly object
  (`ebp`) as the competition: every call of the hook is a friendly. Its callers reach it through 0x5c25fa (the
  friendlies that the game arranges), 0x4746fc (the invitation screen), 0x784326 (`NewsItem::auto_respond`) and
  0x5cc241.
- **International friendlies** of national teams: `Friendly::arrange_international_friendlies` 0x5cbdf0 calls
  `process_friendly_reply` at 0x5cc241, so they are single friendlies as above. When both nations have a
  reputation above 2499, `add_fixture` adds a B or Under 21 match the day before (0x5aaaef..0x5aab09, only when the
  senior fixture is a friendly) through 0x7e6720. That match has the record of key 0x9cf794 (B) or 0x9cf798
  (Under 21) (0x7e688c..0x7e68c1, 0x7e6988..0x7e69b5), which is not a friendly record, but it copies the senior
  fixture's word (0x7e6773..0x7e6785) and changes only bits 8 and 9 (0x7e68b0, 0x7e69a4). So it takes the
  friendly pair from the senior friendly with no code of its own.
- **A friendly tournament** (MiniCup, MiniLeague): `Friendly::process_tournament_replies` 0x5c5820 builds the
  competition with record index `[Friendly+0xaf] + [tournament+0x64]` (0x5c5bf4..0x5c5c1d), one of the last 127
  records, and puts the object into `[0xadadfc]` at that index (0x5c5db0..0x5c5dcb). `MiniCup::MiniCup` 0x765bf0
  and `MiniLeague::MiniLeague` 0x766500 set `+0x44` to 0xff (0x765c77, 0x7665f3), so they have no stages and the
  setter packs for them directly; their fixtures come from `Cup::create_tie_fixtures` and
  `League::create_fixtures` through the wraps, with the MiniCup or MiniLeague object as the competition. The test
  is true by its second branch. A loaded game makes them again in `Friendly::load_from_temp_file` 0x5c8a00
  (0x5c8c88, 0x5c8ccf).
- The fork's new competition records go before the friendly records and add their count to `[0xae2378]`
  (docs/research/2026-10-18-new-comp-records.md, recommended design 1 and 2), so the last 127 are still the
  friendly records.

Rule for the code: a fixture is a friendly when it comes through the friendly hook, or when the wraps' competition
gives `is_friendly_competition([0xae2c74], [comp+4])` true (with `[0xae2c74]` not null). A stage never needs the
test (friendly tournaments have none, and stages defer as in 1).

### 3. The counts before `override_fixture`

The setters pack what the competition holds at `+0x49`/`+0x4a` (0x48f2fa..0x48f32d), except for the fixed values
of three setters: FraCup and FraLgeCup name 5 when the fixture's round word `+0x30` is 0x96 (0x5bb104..0x5bb119),
and GreCup writes 0x37 (7 named, 3 used) or, in round 10, 0x77 (7 and 7) (0x5ea3d4..0x5ea3fc). `Comp::Comp` gives 5 named and 3 used (0x48c5c9,
0x48c5cd), and most class constructors set their own pair after it (`orig.py scan 49 4a` lists 354 byte writes,
for example 7 named at 0x401b2e, 4 named at 0x411d70). Friendly paths:

| Fixture | Named, used | Where |
|---|---|---|
| A single friendly, an international friendly | 9, 9 | 0x5c625e..0x5c6272 (the word, not the Friendly object's own 5 and 3) |
| MiniCup, MiniLeague | 9, 9 | 0x765ca8..0x765cb4, 0x766635..0x76663a |
| B or Under 21 before a senior friendly | the senior's: 9, 9 | 0x7e6773..0x7e6785 |
| Stage | the parent's | 0x48f2d0 defers; constructors copy (1) |

To get the counts of the competitions that have no 2026/27 pair, the rules report (which prints `+0x4a` and
`+0x49` of each competition the game holds) was run on the first day of a 2001 base game with every nation:
`python3 tests/seasons/rules_report_check.py --run build-subs-8/cm0102_recomp ../clean-3968 --year 2001
--start-only --nations all` (the subs-15 build of 2026-11-30; the run ends "no expected file", as there is none
for this pair, and the report is complete: 169 competitions on 2001-07-14). In a 2001 game with fixed rules the
season kind does not change them (`active()` in season_kind_subs.c), so these are the constructors' values.
Joined with `build-subs-8/subs2026/all.tsv` (the 2026/27 pair of each class): 107 competitions have both counts,
10 one, 52 neither.

Neither 2026/27 count (52). Unless a line says otherwise, 3 used from 7 named:

| Used, named | Competitions |
|---|---|
| 3 from 7 | World Cup, World Cup qualifiers of Africa, Asia, CONCACAF, Europe, Oceania and South America, European Championship, Confederations Cup, Copa America (`goldcup`), Oceania Nations Cup, Olympic Games, Club World Championship, Intercontinental Cup, Inter-American Cup, Copa Mercosur, Intertoto Cup, Asian Super Cup, Brazilian Champions Cup, the Brazil state leagues of Bahia, Central, Goiás, North, Northeast, Paraná, Pernambuco, Santa Catarina and São Paulo, Croatian Second Division South, Polish League Cup, Spanish Lower Division |
| 3 from 5 | Asian Cup Winners' Cup, Merconorte Cup, Irish First Division, Leinster Senior Cup, Irish League Cup, Munster Senior Cup, Japanese Super Cup, Korean FA Cup, Korean League Cup, MLS All-Stars, Welsh League Cup, Welsh Premier Cup, the Friendly object, 'B' International, Reserve, Under 21 International |
| 5 from 7 | Irish Super Cup |
| 3 from 6 | German League Cup |
| 3 from 4 | Belgian Third Division |
| 3 from 3 | French League Cup (5 named in its final), Northern Irish First Division |

The Friendly, 'B' International, Reserve and Under 21 objects never pack a fixture of their own: their fixtures
come from 0x5c5f40, 0x7e6720 and 0x7e6380 (1 and 2).

One 2026/27 count (10): the table gives the bench of African Cup of Nations (12), Minas Gerais and Rio de Janeiro
state leagues (12), French Champions Trophy (9), Irish Presidents Cup (9), Irish Premier Division (9), Northern
Irish Charity Shield (10) and US Open Cup (9), and the substitutes used of the Japanese Emperor's Cup (5) and the
Welsh Cup (5). Their own pair: 3 from 7 (the first three), 3 from 3 (Charity Shield), 3 from 5 (the rest).

So with the plan's Phase 3 run (`substitutions = 5`, `bench_size = 9`): the World Cup and the Brazil state
leagues 5 from 9, the African Cup of Nations 5 from 12, the French Champions Trophy 5 from 9, the Japanese
Emperor's Cup 5 from 9.

### 4. Network games

The host makes every fixture and plays every match. The joiner holds no game: after a good join it runs only
`ScreenManager::run_network_client` 0x7fdc00 until it leaves (0x81fe16..0x81fe2a). Its calls are the network,
`Display::process_command_packet` 0x564080 and the screen, sound and input code; none reads a fixture or the
match engine. No packet opcode carries a file, a save or records
(docs/research/2026-10-27-network-code-reading.md, sections 3 and 6). So the counts of a network game are the
host's options; the joiner's settings file plays no part.

### Rule for the code (phase 2)

With `modern_substitutions` on:

| Fixture | Counts |
|---|---|
| A friendly: the friendly hook, or a MiniCup / MiniLeague (test of 2) | the friendly pair (`friendly_substitutions`, `friendly_bench`, default 15 and 15) |
| B or Under 21 match before a senior friendly | the senior friendly's (copied, no code) |
| Any other competition, the table has a 2026/27 count | that count |
| Any other competition, no 2026/27 count | `substitutions` / `bench_size` when set (not `competition`) |
| Neither | the competition's own (see 3) |
| A stage (0x48f2d0 deferred) | the parent's result; no second override |
| A stage (0x48f2d0 did not defer: parent not yet in the table) | the parent's rule (Phase 3, see the correction in 1) |
| A copy (B of 1) | unchanged |
| MLS season (C of 1) | not covered today; Phase 2 should add it (see below; the World Cup qualifiers of C are never played, see the correction in 1) |

Substitutes used never above the bench. With the option off, nothing changes.

For the paths of C, Phase 2 can call `override_fixture` with the competition and the fixture just before each add:
0x908c27 and 0x908d7a (UsaMls, `esi` the competition, fixture `[esp+0x34]`), `season_mls.c` before line 552,
0x91ddf4 (WcEuropeLeague, `esi`, `[esp+0x18]`) and 0x9225c1 (WcSouthAmericanLeague, `esi`, `[esp+0x14]`), in the
way `bench_friendly.py` hooks 0x5c6272. EuroChampQual's historic fixtures are all played before the start and need
nothing. (Phase 2: only the UsaMls and `season_mls.c` hooks were made; the qualifier paths never run, see the
correction in 1.)

## How substitutions are made (2026-11-30, phase 4)

Research only, no code changed. The code was read in the clean 3.9.68 cm0102.exe with `tools/research/orig.py`. The
Law text comes from the IFAB site (read 2026-11-30): Law 3 at https://www.theifab.com/laws/latest/the-players/ and
the 2026/27 changes at https://www.theifab.com/law-changes/latest/ ("Law changes 26/27"). The concussion and
time-limited substitution protocols under "Notes and modifications" were not read.

Words: engine = `CM3_MATCH_ENGINE`. Its `MATCH_MAN` of side s is at engine `+0x9032 + s*0xd0` (0x6c56ba, 0x6c584e,
0x6c59f3). `MATCH_MAN +0x17` is the substitutions left, `+0x19` is 1 for a reserve side (2026-10-14 inventory),
`+0x1b` the manager. The clock `+0x8ed0` counts 11 a minute (the minute is `clock / 11`, 0x6c55b5..0x6c55cc). A
**substitution opportunity** is the Law's word: one stoppage in which a team brings on one or more substitutes.

### 1. What Law 3 of 2026/27 says, and what a match of the game can meet

| Rule (Law 3, 2026/27) | In the game? |
|---|---|
| 3.2: up to 5 substitutes used in an official competition, set by the competition; 3 to 15 named | Yes: the counts of Phases 1 to 3 (bench, substitutes used). |
| 3.2: a team that may use 5 "has a maximum of three substitution opportunities", and "may additionally make substitutions at half-time" | **Not enforced.** The engine counts only substitutes used (`+0x17`). |
| Footnote: "Multiple substitutions (and requests) by a team during the same stoppage in play count as one used substitution opportunity"; when both teams substitute at once, it counts for both | Not enforced (each side would count its own). |
| "Substitutions may also be made in the period between full-time and the start of extra time, and at half-time in extra time – these do not count" | The engine knows each break (section 2.3). |
| Extra time: "any unused substitutes and substitution opportunities may be used in extra time" | Would follow from a count kept for the match. |
| Extra time: the competition rules say "whether one additional substitute may be used"; "Where competition rules permit teams to use one additional substitute in extra time, each team will have one additional substitution opportunity" | Not in the game: no rule or table column holds it. |
| Senior A international friendlies (changed for 2026/27): 15 named, "a maximum of six eight may be used" (8, up to 11 by agreement); "The restrictions and procedures in place in relation to substitution opportunities in official competitions will apply" (3 opportunities) | Not followed, by the user's decision of 2026-11-30: international friendlies take the friendly pair (15 from 15), as club friendlies. |
| Other friendlies: up to 6 used when no agreement; the Law states no opportunity limit for them | The friendly pair (15 from 15). No limit to add. |
| Additional permanent concussion substitutes, by competition protocol | **No place in the game:** it has no concussions. Its injuries (events 0x1f56 and 0x1f57, 0x6d0be8, 0x6d0c4a) take a player off as now and use a normal substitution. |
| 3.3 and 3.5, new for 2026/27: the player who is replaced must be off within 10 seconds of the board, else the substitute may enter only at the first stoppage after one minute | No place: the game has no substitution board and no walk off. A human's substitution happens at once when the tactics screen closes, even in open play (section 2.2). |
| 3.3: the substitute enters "during a stoppage in play" | The computer's substitutions come at stoppages, injuries and sendings off (section 2.1). The human's come at the moment of return (section 2.2). The original never waits for a stoppage. |
| Return substitutions (only youth, veterans, disability and grassroots football) | No place. |

So what a match of the game can meet: at most 3 opportunities a side during play, the breaks not counted (half-time,
before extra time, half-time of extra time), unused ones carried into extra time, and, where a competition allows
it, a sixth substitute (one more than its count) with one more opportunity in extra time.

### 2. The code

#### 2.1 The computer: `MATCH_MAN::make_substitutions` 0x6e1090

**What one call does.** It returns at once when `+0x17` is 0 (0x6e10a1..0x6e10af). It lists the side's players on
the pitch (and those off for treatment, `+0x19 == 0xfe` without `+0x1e`, 0x6e10c4..0x6e10ee), sorts them (qsort
0x945333 with 0x6e0df0 or 0x6e0fe0, 0x6e10f0..0x6e1117) and takes the first `min(+0x17, players)` of them as the
places to fill (0x6e111c..0x6e1129). It adds every unused bench player (`+0x19 == 0xff`, rows 11 to 11 + bench,
0x6e11f4..0x6e123d) and lets the picker `match_man_assign_players_to_positions` 0x6e2000 (0x6e1415) choose the best
player for each place. Then for each place: a bench player chosen is brought on, `+0x17` goes down by one
(0x6e14f6..0x6e1509), and he enters (`place_player_at_entry_cell` 0x6cdd00, 0x6e150c); a player on the pitch not
chosen goes off (`remove_player_from_pitch` 0x6cdd50 at 0x6e15d5, `+0x19 = 0xfc`). So **one call can bring on from 0
up to all the substitutions left**, in one moment: it already is one opportunity in the Law's sense. It ends with
the captain and positions (0x6e1927, `reassign_positions` 0x6e1aa0 at 0x6e192e).

**When it is called.** Six calls (`orig.py calls 6e1090`), not two as the plan had (its 0x6d1647 is the `lea`
before the call at 0x6d164d):

| Call | Function | When | Argument |
|---|---|---|---|
| 0x6c5854 (side 0), 0x6c59f9 (side 1) | `CM3_MATCH_ENGINE::handle_stoppage` 0x6c54a0 | Every engine step while the ball is not in play (`run_match_steps` 0x6b98c0 calls it when the state `+0x8eb2` is not 0, 0x6b9dc5..0x6b9dd1), also in the breaks (state 8). The side's call needs minute > 10 + random(50) (0x6c581f..0x6c5835) and more than 55 clock units (5 minutes) since its last call (`+0x8ecc` / `+0x8ece`, 0x6c5837..0x6c584a, set again at 0x6c5862, 0x6c5a09) | 0 |
| 0x6d0e3f | `CM3_MATCH_ENGINE::process_injured_players` 0x6d0b60 (from 0x6ba73e when `+0x8eb5` is set) | An injured player of the side was taken off (events 0x1f56, 0x1f57); only when `+0x17` is not 0 (0x6d0e2d..0x6d0e35), else `reassign_positions` (0x6d0e60) | 0 |
| 0x6cdbbc, 0x6cdbfa | `CM3_MATCH_ENGINE::send_off_player` 0x6cda20 | A player of the side is sent off: with substitutions left and a goalkeeper sent off, a call that fills the goal (0x6cdba2..0x6cdbbc); else `reassign_positions` and a call with 0 (0x6cdbd8..0x6cdbfa), in a full match only (0x6cdbcf) | 1, 0 |
| 0x6d164d | `CM3_MATCH_ENGINE::process_queued_fouls` 0x6d1210 | After queued fouls, for a side marked at engine `+0x1cb + side` (0x6d1594), when `+0x17` is not 0 (0x6d163b..0x6d1643) | 1 |

Each call is made only for a side that the computer runs: the manager `+0x1b` is not a human manager (one of the
last 16 staff records with `+0x5f` set, 0x6c57b1..0x6c57d3), or is on holiday (`HUMAN_MANAGER::is_on_holiday`
0x5fd210, 0x6c57dc), or the side is a reserve side (`+0x19`) of a club team whose reserve team the human does not
control (0x6c57e5..0x6c581d; `controls_reserve_team` 0x5fd480). The same test is at 0x6d0dae..0x6d0e27,
0x6cdaf8..0x6cdb7f and 0x6d15b1..0x6d1635. For the human's first team the engine never calls it.

A quick match (engine byte `+0`, set by `init_match` 0x6b7f20 from its second argument at 0x6b85ec..0x6b85f9, and
always when the match engine is off, 0x6b85fb..0x6b8604) goes to `quick_simulate_match` 0x6beeb0 (0x6b98ce..0x6b98d7),
which calls only `send_off_player` (0x6bf589, 0x6bf673); there only the goalkeeper call 0x6cdbbc can run (0x6cdbc1,
0x6cdbcf). `MATCH_DAY::play_matches` passes `match_day_can_quick_simulate` 0x6b66a0 (0x6b4ae3..0x6b4af2), which is
false for a match of a human manager's club (0x6b6706..0x6b6728). So quick matches make almost no substitutions now,
and a limit changes nothing there.

How many opportunities the computer uses today was not measured. From the code: from its random start minute on,
it can call at every stoppage 5 minutes apart, plus each injury and sending off, and a call may bring on one player
only. With 3 substitutes used that rarely matters; with 5 or more it can take more than 3 opportunities.

#### 2.2 The human: the tactics screen

- The match screen's Tactics button opens the tactics screen with the live match (`open_match_screen` 0x718aa0,
  0x71ab6c..0x71abae; in a shoot-out the penalty takers screen, 0x71aada..0x71ab57). The watched match runs one
  engine step from the match screen's input (0x71a4fd -> 0x6b55c0 -> 0x6b98c0 at 0x6b5736), so it waits while the
  tactics screen is open (inference from that call chain).
- A drag from the bench is allowed while `+0x17` minus the queued count `+0x4a1f` is above 0 (0x89cde8..0x89ce09;
  the fork adds "fewer than 9 queued", `tools/recomp/bench_engine.py` INSNS 0x89ce05). Otherwise the bench player is
  drawn as a plain name that cannot be dragged (0x89ce0f..0x89ce25, 0x89cea5..0x89ceb0). There is no message.
- `Tactics_Screen::queue_substitution` 0x8ac100 only records the pair in the screen's copy (off `+0x4a0d`, on
  `+0x4a16`, count `+0x4a1f`, 0x8ac188..0x8ac1a8); a change that brings on a player already queued to go off is
  merged into that pair (0x8ac172..0x8ac17c, 0x8ac242..0x8ac2e8).
- On return to the match, `Tactics_Screen::apply_changes` 0x8a80d0 (called at 0x8a2d85 in `tactics_screen_close_and_apply`
  0x8a2d70, and at 0x8a007b and 0x8a2b07 in `tactics_screen_handle_event` 0x89f710) posts **one** event for all the queued changes when the count is not 0
  (0x8a8264..0x8a82b2: 0x1f5a for one, 0x1f5c for two, 0x1f59 for more), then calls
  `Tactics_Screen::apply_substitution` 0x8ac3d0 for each pair (0x8a82c3..0x8a82e9). Each brings the player on at
  once (0x6cdd00 at 0x8ac45a), takes the other off (0x6cdd50 at 0x8ac4f9) and lowers `+0x17` by one (0x8ac51a..0x8ac530).
  `build_return_to_match_text` 0x8a8630 lists them in the confirmation box first (0x8a8657..0x8a8927).

So one return from the tactics screen with at least one substitution is one opportunity, and one place
(0x8a8264) sees it.

#### 2.3 How the engine knows half-time and extra time

`+0x8ed4` holds the end of the current period: 0x1ef (45 minutes) in the first half (set at kick-off, 0x6b82a8),
0x3de (90) in the second, 0x483 (105) and 0x528 (120) in extra time, 1 for a shoot-out, 0 at the end.
`CM3_MATCH_ENGINE::period_completed` 0x6bd930 (from 0x6b9ee8) moves it when the clock passes the period's end plus
the added time `+0x8eb7`:

| Break | Clock `+0x8ed0` set to | `+0x8ed4` set to | Where |
|---|---|---|---|
| Half-time | 0x1ef | 0x3de | 0x6bd9d6, 0x6bda2b |
| Full time, extra time follows (fixture flags `+0x38`, 0x6bda9e..0x6bdb37) | 0x3de | 0x483 | 0x6bdc78..0x6bdc88, 0x6bdd6e..0x6bdd7e |
| Half-time of extra time | 0x483 | 0x528 | 0x6be0ca..0x6be0dc |

Each sets the state `+0x8eb2` to 8 (kick-off to come). The next engine step only posts the kick-off line (0x6b9b6e..0x6b9bc3,
0x1f74) and the one after kicks off. So **a break is: state 8 and the clock at 0x1ef, 0x3de or 0x483**; before the
match starts the clock is 0 or 1 (0x6b9b81). A human who opens the tactics screen during the half-time lines returns
in a break; the computer's stoppage call also runs there (state 8 is not 0).

#### 2.4 Network games

The host plays every match and runs every screen; a joiner only shows what the host sends
(`run_network_client` 0x7fdc00, section 4 of Phase 1). `MATCH_DAY::play_matches` opens a joiner's screens on its
channel (0x6b4566, docs/research/2026-10-27-network-code-reading.md section 16), so a joiner's tactics screen is the
same code (0x89cde8, 0x8a80d0) running on the host. A count kept in the host's engine covers every human manager,
and a line on the tactics screen reaches a joiner as widgets. Only the host's options count, as for the counts.

### 3. Options for the user

Each acts only while `modern_substitutions` is on, so a game with the default options plays and saves as now.

**(a) Count opportunities: 3 a side during play, the breaks free.** For every fixture that is not a friendly (the
Phase 1 test) whose substitutes used are more than 3. A per-match count of each side lives in the runtime (made at
`init_match` 0x6b7f20 or `MATCH_MAN::init` 0x6db500; a match is played within one day and is not saved, an
inference to check). An opportunity is used when `+0x17` goes down outside a break, and a second fall at the same
clock is the same opportunity (the Law's "same stoppage"). When none is left outside a break, the engine and the
screen read `+0x17` as 0 at its readers 0x6e10a1, 0x6d0bff, 0x6d0e2d, 0x6cdba2, 0x6d163b and the drag test 0x89cdfe:
then the original's own "no substitutions left" paths run (`reassign_positions`, an injured player not replaced, the
bench not draggable), paths it already plays when `+0x17` is 0. The rule as a pure function with a ctest, a log
line per match (opportunities used per side), and the checks of Phase 3. Cost: one code phase and one checks phase.
Risk: the computer may use its 3 opportunities early and then play an injury with 10 (see (c)).

**(a+) Extra time.** "Unused opportunities carry into extra time" comes free with (a). A sixth substitute with a
fourth opportunity needs a rule per competition that the game does not have. Choices: none; for every fixture with
extra time under the option (one more at the move to 0x483: `+0x17` and the limit up by one at 0x6bdc88 and
0x6bdd7e, never past the unused bench); or a new option to switch it. A column of the rules table per competition
would need research of each competition's 2026/27 rules: not proposed. Cost: small, inside (a)'s phases.

**(b) Show the opportunities left.** Without it, a human sees the bench become not draggable with no reason.
- (b1) A line in the box on return to the match (`build_return_to_match_text` 0x8a8630), for example "Substitution
  opportunities left: 1", and in the half-time box. Small, inside (a)'s phases.
- (b2) A line on the tactics screen itself: a new text in `tactics_screen_build` 0x899ea0 (7198 bytes, with the
  widescreen layout). One phase more, and screenshots for both layouts.

**(c) The computer groups its substitutions.** One call already brings on several players when the picker wants
them (2.1). Grouping more means a policy: for example no tactical call (the stoppage calls 0x6c5854, 0x6c59f9) while
only one opportunity is left before minute 80, so one stays for an injury. First measure how many opportunities
the computer uses with 5 substitutes (a log of each call that brings on players, a run like Phase 3's). Cost: the
measurement inside (a)'s checks phase; a policy, if needed, one phase more.

**(d) Leave as now.** Only the counts. No cost. The 3-opportunity rule of today's game is missing.

Not proposed: holding a human's substitution until the next stoppage (Law 3.3) or the 10-second rule. The
original brings players on at once, and holding them would change how the tactics screen works for little gain.

Recommendation: (a) with (a+) "for every fixture with extra time", (b1), and the measurement of (c) in the checks
phase, with a policy only if the computer often runs out. Friendlies stay without a limit (the Law sets none for club
friendlies, and the user put international friendlies with them).

The user's choice (2026-11-30): (a) with (a+) "for every fixture with extra time", both (b1) and (b2), and the
measurement of (c) before any grouping rule. The plan's Phases 5 to 8 follow from it.

## Facts read for the opportunities (2026-11-30, phase 5)

Read in the clean 3.9.68 cm0102.exe with `tools/research/orig.py`; the code is `src/recomp_rt/win/match_subs.c`,
`subs_opportunity.c` and `tools/recomp/subs_opportunity.py`.

- **A match in progress is never saved.** `open_match_screen` 0x718aa0 pushes the match screen with flag 1
  (`push 1` at 0x718acd, push 0x7fe4a0 at 0x718adf: key, build 0x718e90, input 0x71a240, flag, leave 0x71b120).
  Both save paths of `menubar_handle_command` 0x7615d0 call `ScreenManager::count_flagged_screens` 0x803d50 first:
  the autosave skips the save when it is not 0 (0x7616d8..0x7616e0, save at 0x7617d8), and Save Game shows "Unable To
  Save" (0x99081c) instead (0x762714..0x76274d, save at 0x76276a). The third caller of `save_game_data` 0x82e430 is
  `create_game_from_setup_file` 0x827110 (0x827b71), before any match. Background matches are played inside one call
  of the day's pass. So a count kept in host memory for the life of an engine is enough.
- **MATCH_MAN fields.** `MATCH_MAN::init` 0x6db500 (called on engine +0x9032 at 0x6b8866 and +0x9102 at 0x6b89b9, the
  engine pushed as the first argument) sets +0x23 to the side's first match player (0x6db76e) and +0x17 to the
  substitutes used of the fixture, at most the bench (0x6dbac0..0x6dbaed). `make_substitutions` reads the fixture at
  +0x37 and walks the bench rows from +0x23 + 11 * 0x1be to 11 + the fixture's bench (0x6e11f4..0x6e123d), unused
  when row +0x19 is 0xff; it lowers +0x17 at 0x6e1500..0x6e1509.
- **The readers of +0x17.** `orig.py scan 9049` gives the engine-relative reads 0x6cdba2, 0x6d0bff, 0x6d0e2d,
  0x6d163b, 0x89cdfe and the write 0x8ac520/0x8ac530 (apply_substitution); 0x6e10a1 and 0x6e1500 read it through the
  MATCH_MAN pointer. The other `[reg + 0x17]` reads of the engine and match screens (0x6e199b, 0x6e878c, 0x6d1dba,
  0x6deed4, 0x71f3ac, ...) are player fields (they go to 0x544410, or copy a player record), not MATCH_MAN.
- **The tactics screen in a match.** `apply_changes` 0x8a80d0 (thiscall, `ret` at 0x8a80e6 and 0x8a832c, no
  arguments) has the engine at screen +4 (0x8a8259, the event at 0x8a82ac) and the side at +0xde9 (0x8a8279); the drag
  test has the engine in ecx from `[edi + 4]` (0x89cdda). Callers: 0x8a007b, 0x8a2b07 (`tactics_screen_handle_event`
  0x89f710), 0x8a2d85; `apply_substitution` 0x8ac3d0 is called only from 0x8a82da.
- **The box on return to the match.** `build_return_to_match_text` 0x8a8630 (frame 0x3a74, from 0x8a2a97) builds the
  text at [esp+0x1374]: the queued substitutions (0x8a8657..0x8a8933: "You have made <n> substitutions." 0xa8c6a8 for
  more than 3, else a line each, 0xa8c64c), then the captain (0xa16fec) and set piece takers (0xa8c5ec, 0xa8c594),
  paragraphs joined by "\n\n" (0x9ed918). It shows the box (0x4ae660 at 0x8a8e9e) only when the text is not empty
  (0x8a8df6..0x8a8dff). 0x8a8939 is the first instruction after the substitution lines.
- **Quick matches.** `quick_simulate_match` 0x6beeb0 sets the clock to 0 (0x6beec8) and counts it in minutes
  (`cmp clock, 0x3c` at 0x6bf76c, `inc` at 0x6bfe01); the state is not read there. So a quick match has no break:
  `subs_opp_break` takes the engine's quick byte (+0, 0x6b85ec..0x6b8604).
- **The fixture's competition** is the record at fixture +0x14 (`process_friendly_reply` puts `[Friendly+4]` there,
  0x5c6166..0x5c616b), so the friendly test at match time is `Friendly::is_friendly_competition` on that record
  (`rt_subs_friendly_record`, season_kind_subs.c).
- Not read: whether the clock moves while the state is 8 between half-time and the kick-off. The break test needs
  the clock to stay at the end of the period; the log of Phase 7 shows whether substitutions in the half-time box are
  logged as "break".

## Facts read for the tactics line (2026-11-30, phase 6)

Read in the clean 3.9.68 cm0102.exe with `tools/research/orig.py`; the code is `src/recomp_rt/win/match_subs.c`
(`rt_subs_opp_tactics_line`) and the wrap `tactics_build` in `src/recomp_rt/win/columns.c`.

- **The screen object is node slot 0.** The builder `tactics_screen_build` 0x899ea0 has no argument and its ecx is
  not the screen at entry (the runtime wrap saw an unreadable value). It reads slot 0 of the current screen node
  first, `ScreenManager::get_screen_param(0)` 0x7ff010 called at 0x899fed..0x89a03b, and keeps it in edi (0x89a040,
  0x89a049). The wrap reads the same slot after the original build (`node_slot(0)`, columns.c). The object is the
  Tactics_Screen of the constructor 0x8a7440 (called from 0x899b67, 0x89a0cc, 0x89f7ca). Checked at run time: slot 0
  holds the screen whose +4 is the live engine, and +0xde9 is side 0 (the human's side).
- **Where the line goes.** A free text item is added to the current channel's display with `Display::add_item`
  0x55f990 (18 arguments, the same pattern as `text_at` in compare.c and `item` in best_xi.c). The display is
  `[SCREENS + 0x7fc + channel * 0x300]` with the channel at `[SCREENS + 0x382a]` (0x804100, 0x803f30 read it so);
  `SCREENS` is 0xb74450. Coordinates are 800x600 numbers, scaled by the widget create wrapper.
  Position: the heading row of the list, left of the formation name ("4-4-2", centred at x 261..289 in 800x600
  numbers): rectangle x 110..250, y 108..134. A wider rectangle clipped the text in classic mode (the text is 174
  pixels, the box 142); the text "Substitution opportunities left: N" is too wide for the space left of the formation,
  so the line reads "Opportunities left: N" (both layouts checked on screen: `build-modern` runs of 2026-11-30).
- **What it shows.** `subs_opp_left` (the used count against the limit), at the build. A substitution queued in the
  screen counts on return (0x8a8630, the box of Phase 5), so the number is the one at the open of the screen. Only
  for a live match with a limit (`match_of` on the engine, side 0 or 1, `limit` above 0); with the option off no
  engine is followed and the line is not added.
- **Default options.** The tactics screen of the new build is byte-identical to `main`'s (build-subs-8) with the
  option off (same save, `tac_run` at widescreen, `cmp` of 3-tactics.bmp).

## Computer balance (2026-12-02)

The user saw the computer bring on fewer substitutes than allowed in a watched match under the 2026/27 rules. Facts
read in the original and measured with logs (`RECOMP_MODERN_SUBS_LOG`, the line `subs call:` per computer call of a
followed match; England 2001/02, 45 days, `tests/smoke/modern_subs_run.py --natural`, and a new game in 2026/27 with
changing rules on).

1. **When the computer calls.** `CM3_MATCH_ENGINE::handle_stoppage` 0x6c54a0 calls `make_substitutions` 0x6e1090 at
   0x6c5854 (side 0) and 0x6c59f9 (side 1) only from minute 10 + random(50) (`push 0x32`, `call 0x90cfc0`, `add eax,
   0xa` at 0x6c581f..0x6c582a) and when more than 55 clock units have passed since its last call (`cmp eax, 0x37` at
   0x6c5847). A shorter gap (33) changed nothing measurable (17% to 18% of sides used up with substitutes left).
2. **Quick matches make no substitutions.** In the measured runs every limited side that used no opportunity was in a
   quick match (`quick_simulate_match` 0x6beeb0, the engine byte +0): it has no stoppage calls. This is the original's
   behaviour and the same with the option off.
3. **Most calls change nothing, by design.** 68% of computer calls with substitutes left brought nobody on in the
   2026/27 run, 75% in the changing-rules run (no limit). The picker `match_man_assign_players_to_positions` 0x6e2000
   scores each candidate with `match_man_score_player_for_role` 0x6e2f20 (calls at 0x6e2406 and 0x6e2482) and keeps the
   player on the pitch unless a bench player scores higher (`cmp`/`jle` at 0x6e2422, `cmp`/`jge` at 0x6e248e). The scorer
   adds a table value `[0xa15cfc + rating * 4]` (0x6e30d5) and, with flag 0x800, the condition from 0x62c590
   (0x6e2fc6, divided by 100 at 0x6e2fda..0x6e2fe9). A score log per candidate (removed after the check) showed: the
   best bench candidate has the same key position rating (20) and condition (mean 9664 against 9645) as the player on
   the pitch, the slot arguments (8 to 10) and the match record (argument 2) are set alike for both, yet the player on
   the pitch leads by about 7000 to 12000 (medians per slot). The term was not traced: only parts of the scorer's 3836
   lines were read (its start, the condition call and the flag 0x200 branch at 0x6e34a0). Inference: it reads
   per-player match state.
4. **Per side the computer uses its opportunities.** In full-engine matches with 5 allowed: 66% of sides use all 3
   opportunities, at median minutes 51, 60 and 70, and bring on 3.45 on average (3: 48%, 4: 30%, 5: 13%): 75% of its
   opportunities bring on one player, so with 3 opportunities it mostly stops at 3, where the human brings two or three
   at once.
5. **A bonus for the bench at every call** (RECOMP_SUBS_BENCH_BONUS, removed): 12000 raised the sides using all 3 to
   79% but moved the first change from minute 51 to 23. Not kept.

**Kept (match_subs.c), only under `modern_substitutions`:** (a) after a stoppage call that brought someone on, while
the side has more substitutes left than opportunities left, `make_substitutions` runs again at the same clock, at most
twice (the same stoppage, so no new opportunity, and the picker still decides); (b) when that stoppage used the side's
last opportunity at minute 70 or later, one more call gives each unused bench player 30000 in the picker's score, so
the remaining places the picker weighs are filled from the bench. Measured (same 45 days): average brought on 3.45 ->
3.69 (a) -> 3.88 (a and b); 4 or more 43% -> 59% -> 64%; all 5 13% -> 19% -> 33%; median change minutes 51/60/70 ->
52/61/71. The opportunity checks pass and no side goes over its limit. The line `subs last:` logs who came on and who
went off in the call of (b), with a flag when a goalkeeper comes on and no goalkeeper goes off.
