#!/usr/bin/env python3
"""Events of players in extension rows on the match screens (docs/specs/2026-11-27-subs-15-plan.md, Phase 5). Manual.

Usage: python3 tests/smoke/subs15_events_run.py <cm0102_recomp> <game folder> <out folder> --dir <fixtures folder>
       [seed ...]

Each seed (default 5 and 16) loads prematch15s.sav (as tests/smoke/subs15_drag_run.py: Arsenal v W.B.A., 18.8.01, 15
named and 15 allowed), names 15 substitutes and watches the match at the fastest speed in widescreen, with
RECOMP_SUBS15_FORCE=5 (the computer brings on up to 5 unused substitutes at each call of make_substitutions, W.B.A.
bring on 15) and RECOMP_SUBS15_EVENTS_OUT=1 (src/recomp_rt/win/bench_engine.c: with more than 9 who came on, those with
a logged event give up rows 11..19 first, so goals, red cards and injuries of substitutes name extension rows and the
slots after them show at other rows; the game does the reverse). At half time and full time it dumps Match Overview,
Match Report, Latest Scores and Player Ratings; at full time also the report a page and then a line at a time.
RECOMP_SUBS15_LOG gives the events of the watched match (the record filled most often) whose player is in an extension
row, the names the event readers take from rows 20.. and the commentary and report lines of a slot mapped to another
row. For each seed it prints them and checks:
- the match reaches full time, exit code 0, no message box;
- every name read from a row 20.. is the player of a logged event there, and every mapped commentary or report line
  names the slot's own player.
It passes when every seed passes those and some seed has a logged event in a row 20.. that Match Overview names.
Not in bench_checks.sh: the match plays in real time, so a seed's events can differ between runs (2026-11-28: seed 5
gave a goal of Balis from row 20 with slots 17..20 mapped to rows 20, 17, 18, 19 twice; seed 16 a red card of
Sigurdsson in row 20; seed 1 once two goals in row 20, once an injury pause of Arsenal's that the steps do not
answer). Look at the dumps in <out folder>/seed<n>/shots.
"""
import collections
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import bench_drag_run as drag  # noqa: E402
import fixtures  # noqa: E402
import smoke_run  # noqa: E402
import subs15_drag_run as subs  # noqa: E402

SCREENS = [("ov", "185 97"), ("report", "703 97"), ("latest", "445 527"), ("ratings", "307 527"), ("ov2", "185 97")]
RECORD = re.compile(r"recomp: subs15: record ([0-9a-f]{8}) fixture word \w+ side (\d): (\d+) came on, rows([ \d]*)")
EVENT = re.compile(r"recomp: subs15: event code (\w+) side (\d) slot (\d+) row (\d+) staff (-?\d+)")
NAME = re.compile(r"recomp: subs15: event name (\S+) side (\d) row (\d+) staff (-?\d+)")
MAPPED = re.compile(r"recomp: subs15: commentary (\S+) side (\d) slot (\d+) row (\d+) staff (-?\d+), slot staff (-?\d+)")
# The codes fill_match_record 0x729ff0 logs, by kind (research doc, "Event readers"; logged_code in bench_engine.c).
KINDS = [("goal", 0x1fcc, 0x1fcc), ("goal", 0x2013, 0x201b), ("goal", 0x2114, 0x2114), ("own goal", 0x1fcd, 0x1fcd),
         ("missed penalty", 0x1fce, 0x1fce), ("penalty", 0x1fcf, 0x1fcf), ("sent off", 0x1ff5, 0x1ff8),
         ("injured", 0x1f56, 0x1f57), ("shoot-out", 0x2000, 0x2000), ("shoot-out", 0x2008, 0x2008)]


def kind(code):
    return next((name for name, low, high in KINDS if low <= code <= high), None)


def tabs(tag, t=1500):
    """Clicks and dumps after a wait (the times of a script count from the last wait)."""
    out = []
    for name, at in SCREENS:
        out += [f"{t} click {at}", f"{t + 2500} dump {{d}}/{tag}-{name}.bmp"]
        t += 3500
    if tag == "ft":       # the report: two pages down (the track below the thumb), then the down arrow a line at a time
        out += [f"{t} click 703 97", f"{t + 2500} dump {{d}}/ft-report-00.bmp"]
        t += 3500
        for k in range(1, 3):
            out += [f"{t} click 773 400", f"{t + 1500} dump {{d}}/ft-report-{k:02d}.bmp"]
            t += 2000
        for k in range(1, 25):
            out.append(f"{t} click 773 493")
            t += 400
            if k % 4 == 0:
                out.append(f"{t + 1000} dump {{d}}/ft-report-line-{k:02d}.bmp")
                t += 1500
    return out, t


def steps():
    to_match = [t.replace("4000 click 45 210", "4000 click 45 165") for t in drag.TO_MATCH]
    to_match[to_match.index(smoke_run.SPEED_CLICKS["very-fast"])] = smoke_run.SPEED_CLICKS["fastest"]
    start = smoke_run.without_intro_click(smoke_run.load_steps(fixtures)) + drag.TO_MATCH_DAY + drag.NAME_15 + to_match
    half, t1 = tabs("ht")
    full, t2 = tabs("ft")
    return (start + ["1500 click 705 573", "wait label:Resume 4000", "1000 click 45 120", "wait label:Re-start 600000"]
            + half + [f"{t1} click 45 120", "wait label:Continue 600000"] + full
            + [f"{t2} click 45 120", f"{t2 + 2000} quit"])


def play(program, game, folder, out, seed):
    run = os.path.join(out, f"seed{seed}")
    shutil.rmtree(run, ignore_errors=True)
    user, home, shots = (os.path.join(run, d) for d in ("user", "home", "shots"))
    for d in (user, home, shots):
        os.makedirs(d)
    shutil.copyfile(os.path.join(folder, subs.SAVE), os.path.join(user, subs.SAVE))
    fixtures.write_settings(user, "widescreen", [("bench_size", "9")])
    env = dict(os.environ, HOME=home, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", RECOMP_NO_BOX="1",
               RECOMP_SCREEN_LOG="1", RECOMP_USER_DIR=user, RECOMP_FIXED_CLOCK="1", RECOMP_SCRIPT_SOFT_WAIT="1",
               RECOMP_BENCH_RECORD_LOG="1", RECOMP_SUBS15_LOG="1", RECOMP_SUBS15_FORCE="5",
               RECOMP_SUBS15_EVENTS_OUT="1",
               RECOMP_SCRIPT="; ".join(smoke_run.scaled_steps("widescreen", shots, steps())))
    for key in ("RECOMP_BENCH_LAYOUT", "RECOMP_BENCH_UI_NAMED", "RECOMP_BENCH_FIXTURE_BENCH"):
        env.pop(key, None)
    log = os.path.join(run, "stderr.txt")
    with open(log, "wb") as f:
        try:
            code = subprocess.run([program, "--game", game, "-seed", str(seed)], env=env, stdout=subprocess.DEVNULL,
                                  stderr=f, timeout=1500).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
    for name in sorted(os.listdir(shots)):
        if name.endswith(".bmp") and shutil.which("sips"):
            subprocess.run(["sips", "-s", "format", "png", os.path.join(shots, name), "--out",
                            os.path.join(shots, name[:-4] + ".png")], capture_output=True)
    return code, open(log, encoding="latin-1").read()


def verdict(code, err):
    """(checks, named: an event of a row 20.. that Match Overview names, summary lines)."""
    lines = err.splitlines()
    current, fills, events = None, collections.Counter(), collections.defaultdict(set)
    for line in lines:
        m = RECORD.match(line)
        if m:
            current = m.group(1)
            fills[current] += m.group(2) == "1"
            continue
        m = EVENT.match(line)
        if m and current:
            events[current].add(m.groups())
    live = fills.most_common(1)[0][0] if fills else None
    logged = sorted((kind(int(c, 16)), side, slot, row, staff) for c, side, slot, row, staff in events[live]
                    if kind(int(c, 16)))
    names = sorted(set(NAME.findall(err)))
    every_event = {(side, row, staff) for ev in events.values() for _c, side, _s, row, staff in ev}
    wrong_names = [n for n in names if n[1:] not in every_event]
    mapped = MAPPED.findall(err)
    moved = sorted({m[:5] for m in mapped if m[2] != m[3]})
    wrong_mapped = [m for m in mapped if m[5] != "-1" and m[4] != m[5]]
    reached = "script reached label:Continue" in err
    checks = {"full time": reached, "exit 0": code == 0, "no message box": "message box from" not in err,
              "names are the event's player": not wrong_names, "mapped lines name the slot's player": not wrong_mapped}
    shown = {(side, row, staff) for site, side, row, staff in names if site == "overview"}
    named = any((side, row, staff) in shown for _k, side, _s, row, staff in logged)
    summary = [f"logged events of the watched match in rows 20.. (kind, side, slot, row, staff): {logged or 'none'}",
               f"names read from rows 20..: {names or 'none'}",
               f"commentary and report lines of a slot at another row: {len(mapped)}, slots {moved or 'none'}"]
    return checks, named, summary


def main(argv):
    if len(argv) < 4 or "--dir" not in argv:
        print(__doc__)
        return 2
    i = argv.index("--dir")
    folder = argv[i + 1]
    rest = argv[1:i] + argv[i + 2:]
    program, game, out = (os.path.abspath(a) for a in rest[:3])
    seeds = rest[3:] or ["5", "16"]
    if not os.path.exists(os.path.join(folder, subs.SAVE)):
        print(f"FAIL: no saved test game {os.path.join(folder, subs.SAVE)} (see tests/smoke/subs15_drag_run.py)")
        return 1
    os.makedirs(out, exist_ok=True)
    failed, any_named = 0, False
    with concurrent.futures.ThreadPoolExecutor(len(seeds)) as pool:
        for seed, (code, err) in zip(seeds, pool.map(lambda s: play(program, game, folder, out, s), seeds)):
            checks, named, summary = verdict(code, err)
            bad = [k for k, ok in checks.items() if not ok]
            failed += bool(bad)
            any_named |= named
            print(f"{'ok  ' if not bad else 'FAIL'} seed {seed}: failed {bad or 'nothing'}; "
                  f"dumps in {os.path.join(out, f'seed{seed}', 'shots')}")
            for line in summary:
                print(f"     {line}")
    if not any_named:
        print("FAIL: no seed has a logged event in a row 20.. that Match Overview names")
    print("PASS" if not failed and any_named else "FAIL")
    return 0 if not failed and any_named else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
