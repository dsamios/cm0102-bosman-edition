#!/usr/bin/env python3
"""Up to 15 substitutions (docs/specs/2026-11-27-subs-15-plan.md, Phase 2).

Usage: python3 tests/smoke/subs15_run.py <cm0102_recomp> <game folder> <out folder> [--days n] [--force n]

Plays the new game of the same-save check twice (runs normal and again of smoke_run.py) with `bench_size = 15` and
`substitutions = 15` in settings.txt, for --days game days (default 14: 14.7.01 to 28.7.01, pre-season friendlies).
The test switch RECOMP_SUBS15_FORCE=n (default 5, src/recomp_rt/win/bench_engine.c) makes the computer bring on up to
n unused substitutes at each call of make_substitutions 0x6e1090, for every club. RECOMP_SUBS15_LOG prints, for each
match record with more than 9 named substitutes, the rows of the players who came on (bench_record.c; 20 and above
are extension rows). It passes when:
- the program says the bench of 15 is on (main.c);
- some match has 12 or more substitutes who came on in a side, and the fixture allows more than 9 (+0x4d bits 4..7);
- some player who came on is in an extension row (row 20 or more);
- no message box of the game shows (stderr), and the days are played to the end (the same-save steps save the game);
- both games save the same game (repeatable).
The work folder stays in <out folder>.
"""
import os
from pathlib import Path
import re
import shutil
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import smoke_run  # noqa: E402

LINE = re.compile(r'recomp: subs15: record ([0-9a-f]{8}) fixture word ([0-9a-f]{4}) side (\d): (\d+) came on, rows([ \d]*)')


def summary(text):
    """(sides, most came on in a side, sides with 12+, extension rows used, the largest allowed, rows used)."""
    sides = [(int(word, 16), int(count), [int(r) for r in rows.split()])
             for _record, word, _side, count, rows in LINE.findall(text)]
    most = max((c for _w, c, _r in sides), default=0)
    twelve = sum(c >= 12 for _w, c, _r in sides)
    extension = sum(r >= 20 for _w, _c, rows in sides for r in rows)
    allowed = max(((w >> 4) & 15 for w, _c, _r in sides), default=0)
    used = sorted({r for _w, _c, rows in sides for r in rows})
    return len(sides), most, twelve, extension, allowed, used


def main():
    args = sys.argv[1:]
    days, force = '14', '5'
    if '--days' in args:
        days = args.pop(args.index('--days') + 1); args.remove('--days')
    if '--force' in args:
        force = args.pop(args.index('--force') + 1); args.remove('--force')
    program, game, out = (str(Path(p).resolve()) for p in args[:3])
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    for env in ('RECOMP_BENCH_LAYOUT', 'RECOMP_BENCH_FIXTURE_BENCH', 'RECOMP_BENCH_UI_NAMED', 'RECOMP_TEST_SUBS_USED'):
        os.environ.pop(env, None)                 # only the options turn the bench of 15 and the counts on
    os.environ.update(RECOMP_SUBS15_FORCE=force, RECOMP_SUBS15_LOG='1', RECOMP_BENCH_ENGINE_LOG='1')
    smoke_run.KEEP_FAILED = out
    for i, (name, opts) in enumerate(smoke_run.SAME_SAVE_RUNS):
        if name in ('normal', 'again'):
            smoke_run.SAME_SAVE_RUNS[i] = (name, dict(opts, bench_size='15', substitutions='15'))
    keep, rmtree = [], shutil.rmtree
    shutil.rmtree = lambda path, *a, **k: keep.append(path)   # keep the work folder on a pass too
    try:
        code = smoke_run.main(['smoke_run.py', program, game, '--same-save', '--days', days, '--runs', 'normal,again'])
    finally:
        shutil.rmtree = rmtree
    logs = sorted(Path(out).rglob('stderr.txt'))
    ok = code == 0 and len(logs) == 2
    print(f'same-save runs: exit {code}, logs {len(logs)}')
    for log in logs:
        text = log.read_text(errors='replace')
        sides, most, twelve, extension, allowed, used = summary(text)
        boxes = text.count('message box from')
        on = 'bench of 15 on' in text
        print(f'{log.parent.name}: bench of 15 on {on}, sides logged {sides}, most came on {most}, sides with 12+ '
              f'{twelve}, came on in extension rows {extension}, most allowed {allowed}, message boxes {boxes}')
        print(f'{log.parent.name}: rows of players who came on: {used}')
        ok = ok and on and twelve > 0 and extension > 0 and allowed > 9 and not boxes
    print('PASS' if ok else 'FAIL')
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
