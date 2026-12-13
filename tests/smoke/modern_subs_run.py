#!/usr/bin/env python3
"""2026/27 substitutions in a computer season (docs/specs/2026-12-14-2026-27-substitutions-spec.md): every new fixture
gets the counts of the rule options modern_substitutions and substitution_opportunities.

Usage: python3 tests/smoke/modern_subs_run.py <cm0102_recomp> <game folder> <out folder> [--days n] [--all]
       [--quit-ms n] [--force n] [--natural] [--expect file=bench/used]...

Plays the new game of the same-save check twice (runs normal and again of smoke_run.py) with `modern_substitutions =
on`, `substitution_opportunities = on`, `bench_size = 15` and `substitutes_used = 15` in settings.txt. --days n game
days are played after the first news screen (default 14). --all loads every league (Select All, England 01/02, Arsenal;
the steps of tests/fixtures/fixtures.py make --all), so La Liga and the Brazil state leagues make their fixtures;
without it only England. RECOMP_MODERN_SUBS_LOG=1 prints one line for each fixture that rule_counts
(season_kind_subs.c) sees. The expected counts come from the game's own lookup on the game folder's rules table:
<program folder>/subs2026_list <game>/Seasons/rules.tsv (CMake target subs2026_list). It passes when, in both runs:
- the program says the bench of 15 is on (bench_game.c: modern_substitutions turns it on);
- every logged line has the counts of the rule, and names their source as the rule does:
  a friendly ("(friendly)": the friendly hook or Friendly::is_friendly_competition 0x5c6710) bench_size and
  substitutes_used, 15 from 15, "rule option"; any other fixture the 2026/27 count of its file where the table gives
  one ("2026/27"), else the rule option's 15 ("rule option"); substitutes used never above the bench. The word's low
  byte holds them (bits 0..3 the bench, 4..7 substitutes used). Only friendly, mini_cup and mini_league lines may be
  friendlies, and they must be. A stage takes its parent's rule: its line names the parent's file and "(stage)"; a
  line of league_stage or cup_stage (a stage whose parent was not found) fails;
- each --expect file has lines and they all have that bench and substitutes used, and friendly has lines (15/15);
- no message box of the game shows, and the days are played to the end;
- both games save the same game (repeatable);
- the readers of extension rows of tests/smoke/bench_subs_run.py that friendlies reach pass (RECOMP_TEST_SUBS_FORCE=
  --force, default 5): a friendly side with 12 or more who came on, players who came on in rows 20.., the stats and
  appearance clauses, the club records, board and reaction news, no unused substitute taken, events of players in
  extension rows and none of a logged type. The competition totals and competition stats are printed, not
  required: Comp_Stats::accumulate_match_player_totals 0x4a25f0 is called only from Comp_Stats::record_match_result
  0x49f570 (0x4a19c3), and that only from Cup::process_fixture (0x51a299) and League::add_result (0x685f4a), so a
  friendly never reaches them; a league or cup fixture allows 5 substitutes used here, and the forced substitutes
  come on in row order (rows 11..15), so none in rows 20.. comes on there. The days must start in pre-season, as
  they do, or the friendly readers have nothing to read.

--natural makes no forced substitutes (RECOMP_TEST_SUBS_FORCE=0): the computer makes its own. The readers of forced
substitutes (extension rows, 12 or more who came on, unused substitutes) are then not required; the other checks are
the same.

Substitution opportunities (match_subs.c; the lines "subs opportunity:" of RECOMP_MODERN_SUBS_LOG): the total of each
side equals its counted play opportunities (breaks and "same stoppage" are not counted), no side is over its limit (3, or
4 in extra time), and both runs log the same opportunity lines. The same lines give a measurement, printed: per computer
side, how many matches end with the opportunities used up and substitutes left, and of the injuries at the limit, how
many had a bench player unused and no substitute made (the side plays on with 10). The human club is Arsenal
(fixtures.py makes the new game with Arsenal).

The World Cup makes its fixtures at its group draw on 27 December 2001: update_for_date 0x92f1a0 calls run_group_draw
0x92e7f0 (0x92f1e2..0x92f20e) on the day that set_up_rules 0x92d200 makes at 0x92d2bd (27, month 11 from 0, the year
before the finals). So a run that must see world_cup plays to 28.12.01: --days 167 or more.

--quit-ms moves the same-save steps' quit (400000 ms after the holiday starts) for a long run. The work folder stays
in <out folder>.

The checks of the spec:
    python3 tests/smoke/modern_subs_run.py BUILD/cm0102_recomp GAME OUT-england --days 170 --quit-ms 2400000 \
        --expect world_cup=15/15 --expect eng_prm=9/5
    python3 tests/smoke/modern_subs_run.py BUILD/cm0102_recomp GAME OUT-all --all \
        --expect spa_first=12/5 --expect bra_reg_sp=15/15 --expect bra_reg_rio=12/12 --expect usa_mls=9/5
"""
import collections
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import smoke_run  # noqa: E402
import bench_subs_run  # noqa: E402

OPTIONS = {"modern_substitutions": "on", "substitution_opportunities": "on", "bench_size": "15",
           "substitutes_used": "15"}
COUNTS = (15, 15)          # bench_size, substitutes_used above: a friendly's counts, and a count the table lacks
FRIENDLY_FILES = {"friendly", "mini_cup", "mini_league"}
STAGE_FILES = {"league_stage", "cup_stage"}     # a stage takes its parent's file ("(stage)" in the line)
FRIENDLY_READERS = ("club records", "board", "reaction news")    # the readers of bench_subs_run.REQUIRED friendlies reach

LINE = re.compile(r"recomp: modern subs: (\S+)(?: \(stage\))?( \(friendly\))? (.*?) v (.*?), day (-?\d+) of (-?\d+): "
                  r"bench (\d+) \(([a-z0-9/ ]+)\), used (\d+) \(([a-z0-9/ ]+)\), word ([0-9a-f]{4})")

# Substitution opportunities (match_subs.c; RECOMP_MODERN_SUBS_LOG): the start, each opportunity, the injury call of
# make_substitutions for a computer side, and the total of a side at the end of its match.
OPP_START = re.compile(r"recomp: subs opportunity: start (.+?) v (.+?)( \(friendly\)| \(B or Under 21\))?( \(quick\))?, "
                       r"used (\d+), limit (\d+), left (\d+) and (\d+)")
OPP_NOTE = re.compile(r"recomp: subs opportunity: (.+?) v (.+?), side (\d) \((.*?)\), (computer|human), minute (\d+) "
                      r"\(clock (-?\d+)\), (\d+) on, (break|play(?:, same stoppage)?), opportunity (\d+) of (\d+)"
                      r"( \(over the limit\))?")
OPP_INJURY = re.compile(r"recomp: subs opportunity: injury, (.+?) v (.+?), side (\d) \((.*?)\), minute (\d+) "
                        r"\(clock (-?\d+)\), (no substitutes left|break|no limit|opportunity left|no opportunity left), "
                        r"used (\d+) of (\d+), left (\d+), unused bench (\d+), made (\d+)")
OPP_TOTAL = re.compile(r"recomp: subs opportunity: total (.+?) v (.+?), side (\d) \((.*?)\): (\d+) opportunities of "
                       r"(\d+)( \(extra time\))?, (\d+) at breaks, substitutions left (\d+)")
HUMAN_CLUB = "Arsenal"


def opportunity_checks(text):
    """(problems, stats, the opportunity lines) of one run's log. A line that breaks a rule is a problem."""
    problems, stats, plays, lines = [], collections.Counter(), {}, []
    for ln in text.splitlines():
        if "subs opportunity:" not in ln:
            continue
        lines.append(ln)
        m = OPP_START.search(ln)
        if m:
            plays[(m.group(1), m.group(2))] = {0: 0, 1: 0}
            stats["matches"] += 1
            continue
        m = OPP_NOTE.search(ln)
        if m:
            key, side = (m.group(1), m.group(2)), int(m.group(3))
            stats["lines"] += 1
            if m.group(12):
                problems.append(f"over the limit: {ln}")
            if m.group(9) == "play":
                plays.setdefault(key, {0: 0, 1: 0})[side] += 1
            continue
        m = OPP_TOTAL.search(ln)
        if m:
            key, side = (m.group(1), m.group(2)), int(m.group(3))
            opps, limit, left = int(m.group(5)), int(m.group(6)), int(m.group(9))
            counted = plays.get(key, {}).get(side)
            if counted is None:
                problems.append(f"total without its start: {ln}")
            elif counted != opps:
                problems.append(f"total {opps}, but {counted} play opportunities counted: {ln}")
            if limit and (limit not in (3, 4) or (limit == 4) != bool(m.group(7)) or opps > limit):
                problems.append(f"limit or total wrong: {ln}")     # a side with no limit (0) counts without one
            if m.group(4) != HUMAN_CLUB:
                stats["computer sides"] += 1
                if opps == limit and left > 0:
                    stats["computer sides used up with substitutes left"] += 1
            continue
        m = OPP_INJURY.search(ln)
        if m and m.group(4) != HUMAN_CLUB:
            stats["injuries"] += 1
            if m.group(7) == "no opportunity left":
                stats["injuries at the limit"] += 1
                if int(m.group(10)) > 0:
                    stats["injuries at the limit, substitutes left"] += 1
                    if int(m.group(11)) > 0 and int(m.group(12)) == 0:
                        stats["injuries at the limit, bench unused, no substitute made (10 men)"] += 1
    return problems, stats, lines


# fixtures.py make --all: Select All and the start season; Arsenal is the first row of Select Team.
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "fixtures"))
import fixtures  # noqa: E402


def table(program, game):
    """{file: (bench or -1, used or -1)}: the 2026/27 counts of each class file (subs2026_list)."""
    lister = Path(program).parent / "subs2026_list"
    out = subprocess.run([str(lister), str(Path(game) / "Seasons" / "rules.tsv")], capture_output=True, text=True,
                         check=True).stdout
    rows = {}
    for line in out.splitlines():
        file, _cls, _kind, _which, used, _uf, bench, _bf = line.split("\t")
        rows[file] = (int(bench), int(used))
    return rows


def expected(rows, file, friendly):
    """(bench, its source, used, its source) of the rule with OPTIONS: a friendly the rule options, any other fixture
    its file's 2026/27 row where the table gives the count, else the rule option."""
    table_bench, table_used = (-1, -1) if friendly else rows.get(file, (-1, -1))
    bench, bench_from = (table_bench, "2026/27") if table_bench >= 0 else (COUNTS[0], "rule option")
    used, used_from = (table_used, "2026/27") if table_used >= 0 else (COUNTS[1], "rule option")
    return bench, bench_from, min(used, bench), used_from


def check_lines(text, rows, expects):
    """(lines, {file: [lines, wrong, set of (bench, used)]}, wrong lines printed, missing expects)."""
    files, bad = {}, []
    lines = LINE.findall(text)
    for file, friendly, home, away, day, year, bench, bench_from, used, used_from, word in lines:
        friendly = bool(friendly)
        want = expected(rows, file, friendly)
        got = (int(bench), bench_from, int(used), used_from)
        word = int(word, 16)
        ok = got == want and word & 0xff == (got[2] << 4 | got[0]) and friendly == (file in FRIENDLY_FILES)
        ok = ok and file not in STAGE_FILES
        entry = files.setdefault(file + (" (friendly)" if friendly else ""), [0, 0, set()])
        entry[0] += 1
        entry[1] += not ok
        entry[2].add((int(bench), int(used)))
        if not ok and len(bad) < 20:
            bad.append(f"{file}{' (friendly)' if friendly else ''} {home} v {away} day {day} of {year}: got {got} "
                       f"word {word:04x}, want {want}")
    missing = []
    for file, (bench, used) in expects.items():
        entry = files.get(file + (" (friendly)" if file in FRIENDLY_FILES else ""))
        if not entry or entry[2] != {(bench, used)}:
            got = ", ".join(f"{u} from {b}" for b, u in sorted(entry[2])) if entry else "no line"
            missing.append(f"{file}: want {used} from {bench}, got {got}")
    return len(lines), files, bad, missing


def main():
    args = sys.argv[1:]

    def option(name, default):
        if name not in args:
            return default
        value = args.pop(args.index(name) + 1)
        args.remove(name)
        return value

    days, force, quit_ms = option("--days", "14"), option("--force", "5"), option("--quit-ms", None)
    natural = "--natural" in args
    if natural:
        args.remove("--natural")
        force = "0"
    expects = {"friendly": COUNTS}
    while "--expect" in args:
        file, counts = option("--expect", None).split("=")
        bench, used = counts.split("/")
        expects[file] = (int(bench), int(used))
    all_leagues = "--all" in args
    if all_leagues:
        args.remove("--all")
    program, game, out = (str(Path(p).resolve()) for p in args[:3])
    rows = table(program, game)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    for env in ("RECOMP_TEST_BENCH_LAYOUT", "RECOMP_TEST_FIXTURE_BENCH", "RECOMP_TEST_BENCH_UI_NAMED",
                "RECOMP_TEST_SUBS_USED"):
        os.environ.pop(env, None)                 # only the options turn the bench of 15 and the counts on
    os.environ.update(RECOMP_MODERN_SUBS_LOG="1", RECOMP_TEST_SUBS_FORCE=force, RECOMP_BENCH_ROWS_LOG="1",
                      RECOMP_BENCH_ENGINE_LOG="1")
    smoke_run.KEEP_FAILED = out

    # The new game of the same-save check (smoke_run.same_save), with every league when --all.
    steps = [s for s in smoke_run.STEPS if "5-holiday" not in s and "quit" not in s]
    if all_leagues:
        k = steps.index("2500 click 705 572")
        steps[k:k + 1] = fixtures.ALL_LEAGUES
        k = steps.index("1000 click 155 163")
        steps[k:k + 3] = fixtures.ALL_TEAM
        steps = [s + " 1500000" if s in ("wait typing", "wait first-news") else s for s in steps]
    steps = smoke_run.without_intro_click(steps) + [f"{quit_ms or 400000} quit"]
    runs = smoke_run.new_game_runs([(name, dict({"faster_days": "off"}, **OPTIONS)) for name in ("normal", "again")])
    timeout = (int(quit_ms) // 1000 if quit_ms else 400) + (1800 if all_leagues else 300)
    keep, rmtree = [], shutil.rmtree
    shutil.rmtree = lambda path, *a, **k: keep.append(path)   # keep the work folder on a pass too
    try:
        code = smoke_run.compare_runs(program, game, "classic", runs, steps, int(days), timeout=timeout)
    finally:
        shutil.rmtree = rmtree
    logs = sorted(Path(out).rglob("stderr.txt"))
    ok = code == 0 and len(logs) == 2
    print(f"same-save runs: exit {code}, logs {len(logs)}")
    opp_logs = []
    for log in logs:
        text = log.read_text(errors="replace")
        name = log.parent.name
        on = "bench of 15 on" in text
        boxes = text.count("message box from")
        count, files, bad, missing = check_lines(text, rows, expects)
        wrong = sum(e[1] for e in files.values())
        print(f"{name}: bench of 15 on {on}, fixture lines {count}, files {len(files)}, wrong {wrong}, "
              f"message boxes {boxes}")
        for file, (n, w, pairs) in sorted(files.items()):
            pairs = ", ".join(f"{u} from {b}" for b, u in sorted(pairs))
            print(f"{name}:   {file}: {n} lines, {pairs}" + (f", {w} WRONG" if w else ""))
        for line in bad:
            print(f"{name}: wrong: {line}")
        for line in missing:
            print(f"{name}: expected: {line}")
        ok = ok and on and count > 0 and not wrong and not missing and not boxes
        problems, stats, lines = opportunity_checks(text)
        opp_logs.append(lines)
        for line in problems[:10]:
            print(f"{name}: opportunity: {line}")
        print(f"{name}: opportunity lines {len(lines)}: " + ", ".join(f"{k} {v}" for k, v in sorted(stats.items())))
        ok = ok and not problems and stats["lines"] > 0
        sides, most, twelve, extension, allowed, used = bench_subs_run.summary(text)
        counted, rated, _carded, clauses, _discipline, _booked = bench_subs_run.readers(text)
        more, unused = bench_subs_run.more_readers(text)
        events, _names, wrong_names, _mapped, other, logged = bench_subs_run.event_readers(text)
        print(f"{name}: sides logged {sides}, most came on {most}, sides with 12+ {twelve}, came on in extension rows "
              f"{extension}, most allowed {allowed}; stats {counted} (rated {rated}), clauses {clauses}; "
              + ", ".join(f"{k} {v}" for k, v in sorted(more.items())) + f"; unused taken {unused}; events in "
              f"extension rows {events} ({wrong_names} names not an event, {other} slots of another player, "
              f"{logged} of a logged type)")
        if not natural:     # the readers of forced substitutes
            ok = ok and twelve > 0 and extension > 0 and allowed > 9 and counted > 0 and rated > 0 and clauses > 0
            ok = ok and all(more.get(r, 0) > 0 for r in FRIENDLY_READERS) and not unused
            ok = ok and events > 0 and not wrong_names and not other and not logged
    same = len(opp_logs) == 2 and opp_logs[0] == opp_logs[1]
    print(f"opportunity lines equal in both runs: {same}")
    ok = ok and same
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
