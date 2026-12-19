#!/usr/bin/env python3
"""blockscan.py [NN ...]: step 1 of traces.py alone (page code blocks against traces), for every lesson with a
renders/traces.cpp, or the ones named. Builds nothing. Prints each lesson's faults; exit 1 if any."""
import runpy, sys
from pathlib import Path
from frgpaths import REF_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
src = Path(f'{TOOLS_DIR}/traces.py').read_text().split('\ndef run(')[0]
ns = {'__file__': f'{TOOLS_DIR}/traces.py'}
sys_argv = sys.argv[:]; sys.argv = ['traces.py', '01']
exec(compile(src, 'traces.py', 'exec'), ns)
sys.argv = sys_argv
B = Path(f'{REF_DIR}/lessons')
names = sys.argv[1:] or sorted(p.parent.parent.name for p in B.glob('*/renders/traces.cpp'))
bad = 0
for n in names:
    L = B / n; R = L / 'renders'
    tr = ns['traces']((R / 'traces.cpp').read_text())
    spec = runpy.run_path(str(R / 'variants.py')) if (R / 'variants.py').exists() else {}
    nc = spec.get('NOT_CODE', {})
    bodies = {v: k for k, v in tr.items()}; used = set(); faults = []
    for line, text in ns['blocks']((L / 'lesson.md').read_text()):
        first = text.split('\n')[0].strip() if text else ''
        if text in bodies: used.add(bodies[text])
        elif first not in nc: faults.append(f'line {line}: NOT A TRACE: {first[:70]}')
    for k in tr:
        if k not in used and not k.startswith('byhand_'): faults.append(f'trace {k}: on no page block')
    print(f'{n}: {"ok" if not faults else str(len(faults)) + " faults"}')
    for f in faults: print('   ', f)
    bad += bool(faults)
sys.exit(1 if bad else 0)
