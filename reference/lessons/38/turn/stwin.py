"""Lesson 38's turn/ scripts run shadertool through this: the course's shadertool.bat, as a learner runs it, on Windows
11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe. Each run is recorded, so a script can end with report(): how many
runs, how many without the validation layer, the layer's version, and the GPU (shadertool --info).
Not in your copy: it imports the maintainer's tools (wintools)."""
import json, re, subprocess, sys
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
RUNS = []   # one entry per run: (kind, True if shadertool said it ran without the validation layer)


def st(course, *args, cwd, kind, extra=None):
    """shadertool.bat with these arguments, run from cwd; the run's result."""
    r = subprocess.run(['cmd', '/c', str(Path(course) / 'shadertool.bat'), *map(str, args)], cwd=cwd,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
    RUNS.append((kind, 'validation layers not installed' in r.stdout + r.stderr))
    return r


def report(course, frag, cwd):
    """The layer (from the loader's log of one more --strict render of frag) and the GPU, after the runs above."""
    kinds = {k for k, _ in RUNS}
    counts = ', '.join(f'{sum(1 for k, _ in RUNS if k == kind)} {kind}' for kind in sorted(kinds))
    print('== the validation layer and the GPU of the runs above')
    print(f'  shadertool runs: {len(RUNS)} ({counts}), of which it ran without the validation layer: '
          f'{sum(n for _, n in RUNS)}')
    r = st(course, '--file', frag, '--headless', '--strict', '--size', 2, 2, '--geometry', 'plane',
           '--out', Path(cwd) / 'layer.png', cwd=cwd, kind='layer', extra={'VK_LOADER_DEBUG': 'layer'})
    RUNS.pop()
    log = r.stdout + r.stderr
    lib = next((l.split('Loading layer library ')[1].strip() for l in log.splitlines()
                if 'Loading layer library' in l and 'khronos_validation' in l), None)
    if lib:
        man = Path(re.sub(r'\.dll$', '.json', lib.replace('\\.\\', '\\')))
        layer = json.loads(man.read_text())['layer']
        print(f"  {layer['name']} {layer['api_version']}")
    else:
        print('  the loader loaded no validation layer')
    (Path(cwd) / 'layer.png').unlink(missing_ok=True)
    info = st(course, '--info', cwd=cwd, kind='info').stdout.splitlines()
    RUNS.pop()
    for key in ('device ', 'api version'):
        print('  ' + next(l.strip() for l in info if l.startswith(key)))
