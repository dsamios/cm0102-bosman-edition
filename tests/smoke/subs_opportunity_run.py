#!/usr/bin/env python3
"""Substitution opportunities in a watched match (docs/research/2026-11-30-modern-subs-plan.md, Phase 7).

Usage: python3 tests/smoke/subs_opportunity_run.py <cm0102_recomp> <game folder> <out folder> --dir <fixtures folder>

Loads prematch15s.sav (the save of tests/smoke/subs15_drag_run.py: Arsenal on the morning of Arsenal v W.B.A., 18.8.01,
a fixture that names 15 and allows 15) with `modern_substitutions = on`, `substitutions = 5` and `bench_size = 9` in
settings.txt. The fixture keeps its own counts (15 from 15); the option gives a side of a fixture that allows more than
3 the limit of 3 opportunities at kick-off (match_subs.c). The computer makes its natural substitutions (no
RECOMP_SUBS15_FORCE). RECOMP_MODERN_SUBS_LOG=1 prints each opportunity.

Arsenal (side 0) is the human. The match runs in widescreen at the fastest speed. The visits, in the order the match
gives them (the first half runs on past minute 45 in stoppage time, so the half-time pause comes after visit 2):
- visit 1 (minute 20) and visit 2 (minute 35), in play: each drags one bench player onto the pitch, Ok, Yes on the
  substitution box, Resume. The box reads 2 and 1 opportunities left.
- half-time (the match menu reads "Re-start Match"): one substitute brought on. A break uses no opportunity, so the box
  still reads 1.
- visit 3 in play after half-time: one substitute, the last opportunity. The box reads 0.
- visit 4 in play: a drag with no opportunity left. The game refuses it (the drag test reads none left), so nothing is
  queued.
Each drag takes a bench player who is not yet on and a pitch player still on (the list of Arsenal Tactics: bench rows
12..26, the starting eleven 1..11). The tactics line (b2) reads 3, 2, 1, 0 (each build may come twice; they merge).

Passes when, in the log: Arsenal's limit is 3 at the start; the human side has exactly three play opportunities, numbered
1, 2, 3; one break, counted at 2 (the number then used), and none over the limit; the tactics line reads 3, 2, 1, 0; the
Arsenal total says 3 opportunities of 3 and 1 at breaks; the match reaches full time with exit code 0 and no message box.
The dumps (with a .png of each) are in <out folder>/limit/shots: the boxes show the counts, and the refused drag leaves
the bench as it was.

Each visit waits for its minute of the match (`minute:N` in waits.c, the clock of the live match), not for real time,
so a faster or slower machine does not move it. The minutes are in MINUTE. Visits 3 and 4 come after the half-time
pause (minute 60 and 75). A visit at the same clock is the same stoppage and does not count.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import bench_drag_run as drag  # noqa: E402
import fixtures  # noqa: E402
import smoke_run  # noqa: E402
import subs15_drag_run as sd  # noqa: E402

SETTINGS = [("bench_size", "9"), ("modern_substitutions", "on"), ("substitutions", "5")]
# The minute of the match at which each visit opens the tactics screen (the minute:N wait of waits.c).
MINUTE = {"a": 20, "b": 35, "d": 60, "e": 75}
OPP = re.compile(r"recomp: subs opportunity: (.+?) v (.+?), side (\d) \((.*?)\), human, minute (\d+) \(clock (-?\d+)\), "
                 r"(\d+) on, (break|play(?:, same stoppage)?), opportunity (\d+) of (\d+)( \(over the limit\))?")
START = re.compile(r"recomp: subs opportunity: start (.+?) v (.+?)( \(friendly\)| \(B or Under 21\))?( \(quick\))?, used "
                   r"(\d+), limit (\d+), left (\d+) and (\d+)")
TACTICS = re.compile(r"recomp: subs opportunity: tactics line, side (\d), (-?\d+) left")
TOTAL = re.compile(r"recomp: subs opportunity: total (.+?) v (.+?), side (\d) \((.*?)\): (\d+) opportunities of (\d+)"
                   r"( \(extra time\))?, (\d+) at breaks, substitutions left (\d+)")


def steps():
    """The match from the squad screen to full time: the drag leg's start, then the visits."""
    to_match = []
    for t in drag.TO_MATCH:
        if t == "4000 click 45 210":        # Arsenal Tactics, 4 s after kick-off in the other scripts
            to_match += [f"wait minute:{MINUTE['a']} 600000", "1000 click 45 165"]
        else:
            to_match.append(t)
    to_match[to_match.index(smoke_run.SPEED_CLICKS["very-fast"])] = smoke_run.SPEED_CLICKS["fastest"]
    start = (smoke_run.without_intro_click(smoke_run.load_steps(fixtures)) + drag.TO_MATCH_DAY + drag.NAME_15
             + to_match)

    def open_tactics(tag, minute):
        # The match clock, not real time: the visit opens at the minute of the match (the minute:N wait).
        return [f"wait minute:{minute} 600000", "1000 click 45 165", "wait screen:0x899ea0",
                f"1500 dump {{d}}/{tag}-tactics.bmp"]

    def resume(tag):
        return ["wait label:Resume 4000", f"1000 dump {{d}}/{tag}-resume.bmp", "1500 click 45 120"]

    def visit(tag, pair):
        # drags() ends with the Ok button; with a substitute queued, each box is Yes (sd.confirm).
        return open_tactics(tag, MINUTE[tag]) + sd.drags([pair], tag) + sd.confirm(tag, 1) + resume(tag)

    def refused(tag, pair):
        # With no opportunity left the drag does nothing, and Ok returns to the match with nothing queued.
        return open_tactics(tag, MINUTE[tag]) + sd.drags([pair], tag) + resume(tag)

    # Half-time: the menu reads "Re-start Match" (45,120) and Arsenal Tactics stays at (45,165).
    half = (["wait label:Re-start 600000", "1000 dump {d}/h-half.bmp", "1000 click 45 165",
             "wait screen:0x899ea0", "1500 dump {d}/h-tactics.bmp"]
            + sd.drags([(24, 4)], "h") + sd.confirm("h", 1)
            + ["wait label:Re-start 4000", "1500 click 45 120"])     # Re-start: the second half
    return (start
            + sd.drags([(26, 2)], "a") + sd.confirm("a", 1) + resume("a")        # visit 1: 30 s into the match
            + visit("b", (25, 3))                                               # visit 2, still in the first half
            + half
            + visit("d", (23, 6))                                               # the last opportunity
            + refused("e", (22, 7))
            + sd.END[2:])                                                       # full time, Match Stats


def verdict(err, code):
    """(checks, summary) of the run from its stderr and exit code."""
    lines = err.splitlines()
    reached = [ln.split("reached ")[1].split(" after")[0] for ln in lines if "script reached" in ln]
    human = [m.groups() for m in map(OPP.search, lines) if m and m.group(3) == "0"]
    start = [m.groups() for m in map(START.search, lines) if m]
    tactics = [int(m.group(2)) for m in map(TACTICS.search, lines) if m and m.group(1) == "0"]
    total = [m.groups() for m in map(TOTAL.search, lines) if m and m.group(3) == "0"]
    play_ = [int(o[8]) for o in human if o[7] == "play"]
    breaks = [o for o in human if o[7] == "break"]
    over = [o for o in human if o[10]]
    merged = [t for i, t in enumerate(tactics) if i == 0 or tactics[i - 1] != t]     # each build may come twice
    arsenal = [t for t in total if t[0] == "Arsenal"]                               # the watched match only
    checks = {
        "limit 3 at the start": any(s[0] == "Arsenal" and s[5] == "3" for s in start),
        "three play opportunities, 1 2 3": play_ == [1, 2, 3],
        "one break, counted at 2": len(breaks) == 1 and breaks[0][8] == "2",
        "none over the limit": not over,
        "tactics line 3 2 1 0": merged == [3, 2, 1, 0],
        "Arsenal total 3 of 3, 1 at breaks": bool(arsenal) and arsenal[-1][4] == "3" and arsenal[-1][5] == "3"
        and arsenal[-1][7] == "1",
        "full time": "label:Continue" in reached,
        "exit 0": code == 0,
        "no message box": "message box from" not in err,
    }
    summary = (f"human opportunities (minute, state, number) {[(o[4], o[7], o[8]) for o in human]}; "
               f"tactics line {merged}; Arsenal total {arsenal[-1][4:8] if arsenal else 'none'}")
    return checks, summary


def main(argv):
    if len(argv) < 4 or "--dir" not in argv:
        print(__doc__)
        return 2
    program, game, out = (os.path.abspath(a) for a in argv[1:4])
    folder = argv[argv.index("--dir") + 1]
    if not os.path.exists(os.path.join(folder, sd.SAVE)):
        print(f"FAIL: no saved test game {os.path.join(folder, sd.SAVE)} (see the docstring of subs15_drag_run.py)")
        return 1
    os.makedirs(out, exist_ok=True)
    code, err, shots = sd.play(program, game, folder, os.path.join(out, "limit"), steps(),
                               switches={"RECOMP_MODERN_SUBS_LOG": "1"}, settings=SETTINGS, timeout=1800)
    checks, summary = verdict(err, code)
    bad = [k for k, ok in checks.items() if not ok]
    print(f"{'ok  ' if not bad else 'FAIL'} limit: {summary}; failed {bad or 'nothing'}; dumps in {shots}")
    print("PASS" if not bad else "FAIL")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
