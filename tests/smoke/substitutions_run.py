#!/usr/bin/env python3
"""Exercise both substitution controls through the Options UI in classic and widescreen mode.
Usage: python3 tests/smoke/substitutions_run.py PROGRAM GAME OUTPUT
Each run uses its own user folder; settings and screen captures stay in OUTPUT.
"""
import os
from pathlib import Path
import struct
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import smoke_run
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'fixtures'))
import fixtures


def run(program, game, output, mode):
    output.mkdir(parents=True, exist_ok=True)
    user = output / 'user'
    user.mkdir()
    fixtures.write_settings(str(user), mode, [('online_play', 'off')])
    steps = fixtures.LOAD_STEPS[:fixtures.LOAD_STEPS.index('wait setup') + 1] + [
        '1000 click 277 425', '2500 click 400 155']
    ms = 3500
    for count, y in [(6, 227), (10, 262)]:
        for _ in range(count):
            steps.append(f'{ms} click 452 {y}')
            ms += 400
    steps += [f'{ms} click 371 297', f'{ms + 500} dump {{d}}/options.bmp', f'{ms + 1000} quit']
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy',
               RECOMP_NO_BOX='1', RECOMP_USER_DIR=str(user),
               RECOMP_SCRIPT='; '.join(smoke_run.scaled_steps(mode, str(output), steps)))
    result = subprocess.run([program, '--game', game], env=env, capture_output=True,
                            text=True, errors='replace', timeout=90)
    (output / 'stderr.txt').write_text(result.stderr)
    assert result.returncode == 0, result.stderr[-2000:]
    settings = (user / 'settings.txt').read_text()
    assert '\nsubstitutions = 5\n' in settings, settings
    assert '\nbench_size = 9\n' in settings, settings
    assert '\nmodern_substitutions = on\n' in settings, settings
    shot = (output / 'options.bmp').read_bytes()
    assert struct.unpack_from('<ii', shot, 18) == ((800, 600) if mode == 'classic' else (1280, 800))
    assert 'recomp: option substitutions = 5 (1)' in result.stderr
    assert 'recomp: option bench_size = 9 (1)' in result.stderr
    assert 'recomp: option modern_substitutions = on (1)' in result.stderr
    print(f'ok: {mode} UI saved manual counts and enabled the 2026/27 preset')


if __name__ == '__main__':
    program, game, output = (str(Path(p).resolve()) for p in sys.argv[1:])
    for mode in ['classic', 'widescreen']:
        run(program, game, Path(output) / mode, mode)
