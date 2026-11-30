#!/usr/bin/env python3
"""2026/27 substitution rules (docs/specs/2026-11-30-modern-subs-plan.md, Phase 3): every new fixture gets the counts
of the Phase 2 rule.

Usage: python3 tests/smoke/modern_subs_run.py <cm0102_recomp> <game folder> <out folder> [--days n] [--all]
       [--quit-ms n] [--force n] [--expect file=bench/used]...

Plays the new game of the same-save check twice (runs normal and again of smoke_run.py) with `modern_substitutions =
on`, `substitutions = 5` and `bench_size = 9` in settings.txt; the friendly pair (`friendly_substitutions`,
`friendly_bench`) keeps its default, 15 and 15. --days n game days are played after the first news screen (default
14). --all loads every league (Select All, England 01/02, Arsenal; the steps of tests/fixtures/fixtures.py make --all),
so La Liga and the Brazil state leagues make their fixtures; without it only England. RECOMP_MODERN_SUBS_LOG=1 prints
one line for each fixture that override_fixture (season_kind_subs.c) sees. The expected counts come from the game's
own lookup on the game folder's rules table: <program folder>/subs2026_list <game>/Seasons/rules.tsv (CMake target
subs2026_list). It passes when, in both runs:
- the program says the bench of 15 is on (main.c: the option turns it on);
- every logged line has the counts of the rule, and names their source as the rule does:
  a friendly ("(friendly)": the friendly hook or Friendly::is_friendly_competition 0x5c6710) 15 from 15, "friendly
  pair"; any other fixture the 2026/27 count of its file where the table gives one ("table"), else 9 named and 5
  used ("counts"); substitutes used never above the bench. The word's low byte holds them (bits 0..3 the bench,
  4..7 substitutes used). Only friendly, mini_cup and mini_league lines may be friendlies, and they must be. A
  stage takes its parent's rule: its line names the parent's file and "(stage)"; a line of league_stage or
  cup_stage (a stage whose parent was not found) fails;
- each --expect file has lines and they all have that bench and substitutes used, and friendly has lines (15/15);
- no message box of the game shows, and the days are played to the end;
- both games save the same game (repeatable);
- the readers of extension rows of tests/smoke/subs15_run.py that friendlies reach pass (RECOMP_SUBS15_FORCE=--force,
  default 5): a friendly side with 12 or more who came on, players who came on in rows 20.., the stats and
  appearance clauses, the club records, board and reaction news, no unused substitute taken, events of players in
  extension rows and none of a logged type. The competition totals and competition stats are printed, not
  required: Comp_Stats::accumulate_match_player_totals 0x4a25f0 is called only from Comp_Stats::record_match_result
  0x49f570 (0x4a19c3), and that only from Cup::process_fixture (0x51a299) and League::add_result (0x685f4a), so a
  friendly never reaches them; a league or cup fixture allows 5 substitutes used here, and the forced substitutes
  come on in row order (rows 11..15), so none in rows 20.. comes on there. The days must start in pre-season, as
  they do, or the friendly readers have nothing to read.

The World Cup makes its fixtures at its group draw on 27 December 2001: update_for_date 0x92f1a0 calls run_group_draw
0x92e7f0 (0x92f1e2..0x92f20e) on the day that set_up_rules 0x92d200 makes at 0x92d2bd (27, month 11 from 0, the year
before the finals). So a run that must see world_cup plays to 28.12.01: --days 167 or more.

--quit-ms moves the same-save steps' quit (400000 ms after the holiday starts) for a long run. The work folder stays
in <out folder>.

The plan's checks (Phase 3):
    python3 tests/smoke/modern_subs_run.py BUILD/cm0102_recomp GAME OUT-england --days 170 --quit-ms 2400000 \
        --expect world_cup=9/5 --expect eng_prm=9/5
    python3 tests/smoke/modern_subs_run.py BUILD/cm0102_recomp GAME OUT-all --all \
        --expect spa_first=12/5 --expect bra_reg_sp=9/5 --expect bra_reg_rio=12/5 --expect usa_mls=9/5
"""
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import smoke_run  # noqa: E402
import subs15_run  # noqa: E402

OPTIONS = {"modern_substitutions": "on", "substitutions": "5", "bench_size": "9"}
COUNTS = (9, 5)            # bench_size, substitutions above
FRIENDLY_PAIR = (15, 15)   # friendly_bench, friendly_substitutions: their defaults
FRIENDLY_FILES = {"friendly", "mini_cup", "mini_league"}
STAGE_FILES = {"league_stage", "cup_stage"}     # a stage takes its parent's file ("(stage)" in the line)
FRIENDLY_READERS = ("club records", "board", "reaction news")    # the readers of subs15_run.REQUIRED friendlies reach

LINE = re.compile(r"recomp: modern subs: (\S+)(?: \(stage\))?( \(friendly\))? (.*?) v (.*?), day (-?\d+) of (-?\d+): "
                  r"bench (\d+) \(([a-z ]+)\), used (\d+) \(([a-z ]+)\), word ([0-9a-f]{4})")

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
    """(bench, its source, used, its source) of the Phase 2 rule with OPTIONS."""
    if friendly:
        return FRIENDLY_PAIR[0], "friendly pair", min(FRIENDLY_PAIR[1], FRIENDLY_PAIR[0]), "friendly pair"
    table_bench, table_used = rows.get(file, (-1, -1))
    bench, bench_from = (table_bench, "table") if table_bench >= 0 else (COUNTS[0], "counts")
    used, used_from = (table_used, "table") if table_used >= 0 else (COUNTS[1], "counts")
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
    expects = {"friendly": FRIENDLY_PAIR}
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
    for env in ("RECOMP_BENCH_LAYOUT", "RECOMP_BENCH_FIXTURE_BENCH", "RECOMP_BENCH_UI_NAMED", "RECOMP_TEST_SUBS_USED"):
        os.environ.pop(env, None)                 # only the options turn the bench of 15 and the counts on
    os.environ.update(RECOMP_MODERN_SUBS_LOG="1", RECOMP_SUBS15_FORCE=force, RECOMP_SUBS15_LOG="1",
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
        sides, most, twelve, extension, allowed, used = subs15_run.summary(text)
        counted, rated, _carded, clauses, _discipline, _booked = subs15_run.readers(text)
        more, unused = subs15_run.more_readers(text)
        events, _names, wrong_names, _mapped, other, logged = subs15_run.event_readers(text)
        print(f"{name}: sides logged {sides}, most came on {most}, sides with 12+ {twelve}, came on in extension rows "
              f"{extension}, most allowed {allowed}; stats {counted} (rated {rated}), clauses {clauses}; "
              + ", ".join(f"{k} {v}" for k, v in sorted(more.items())) + f"; unused taken {unused}; events in "
              f"extension rows {events} ({wrong_names} names not an event, {other} slots of another player, "
              f"{logged} of a logged type)")
        ok = ok and twelve > 0 and extension > 0 and allowed > 9 and counted > 0 and rated > 0 and clauses > 0
        ok = ok and all(more.get(r, 0) > 0 for r in FRIENDLY_READERS) and not unused
        ok = ok and events > 0 and not wrong_names and not other and not logged
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
