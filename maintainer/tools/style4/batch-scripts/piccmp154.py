"""Batch 142-154 (copy of piccmp141.py): compare every picture on pages 142..154 (endcheck pictures.txt) with a render made here: the porter's
appsim pictures (style4w-NN/course/lessons/images) or the bundle's renders/ (name with or without the 'NN-' prefix).
Usage: piccmp121.py PICTURES_TXT"""
import subprocess
import sys
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(f'{COURSE_DIR}/lessons/images')
B = Path(f'{REF_DIR}/lessons')
S = Path(SCRATCH_DIR)
PIC = f'{TOOLS_DIR}/piccmp.py'
counts = {}
for line in Path(sys.argv[1]).read_text(encoding='utf-8').splitlines():
    f = line.split()
    if len(f) < 2 or not f[0].isdigit():
        continue
    n, name = f[0], f[1]
    short = name[len(n) + 1:] if name.startswith(n + '-') else name
    cands = [S / f'style4w-{n}/course/lessons/images/{name}', B / n / 'renders' / name, B / n / 'renders' / short]
    ref = next((c for c in cands if c.exists()), None)
    if ref is None:
        verdict = 'NO RENDER FOUND'
    else:
        r = subprocess.run([sys.executable, PIC, str(C / name), str(ref)], capture_output=True, text=True)
        verdict = (r.stdout.strip().splitlines() or ['?'])[-1]
        verdict = 'identical' if r.returncode == 0 else verdict
    key = 'identical' if verdict == 'identical' else 'OTHER'
    counts[key] = counts.get(key, 0) + 1
    print(f'{n} {name} vs {ref}: {verdict}')
print('summary:', counts)
