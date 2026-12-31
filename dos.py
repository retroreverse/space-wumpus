"""Headless DOSBox Staging runner for the GWWSW.DLL (Space Wumpus 1.1) build.

    dos.py <workdir> <batch-file-in-workdir> [timeout]

Mounts  K: the build kit, read-only (TLINK 5.1 of Borland C++ 3.1, Phar Lap 286 3.12, the Major BBS 6.2 SDK)
        E: Borland C++ 3.0, read-only   C: workdir (cwd)
No window, no sound (SDL dummy drivers, DISPLAY unset).  Nothing but the batch runs.
"""
import os, subprocess, sys
from pathlib import Path

KIT = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/point-patches-fromtag/work/td/build/drive'
BC30 = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'toolchains/bc30'
CONF = "[sdl]\noutput=texture\n[dosbox]\nmemsize=32\n[cpu]\ncore=normal\ncpu_cycles=max\n[mixer]\nnosound=true\n"


def run(work, batch, timeout=600):
    work = Path(work).resolve()
    conf = work / 'dosbox.conf'
    conf.write_text(CONF)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', TZ='UTC')
    env.pop('DISPLAY', None); env.pop('WAYLAND_DISPLAY', None)
    for kind in ('CONFIG', 'STATE', 'CACHE', 'DATA'):
        q = work / ('xdg-' + kind.lower()); q.mkdir(exist_ok=True); env['XDG_' + kind + '_HOME'] = str(q)
    args = ['timeout', str(timeout), 'dosbox-staging', '-conf', str(conf), '-noprimaryconf',
            '-c', f'mount k "{KIT}" -ro', '-c', f'mount e "{BC30}" -ro', '-c', f'mount c "{work}"', '-c', 'c:', '-c', batch, '-c', 'exit']
    with (work / 'dosbox.log').open('w') as f:
        return subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode


if __name__ == '__main__':
    sys.exit(run(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 600))
