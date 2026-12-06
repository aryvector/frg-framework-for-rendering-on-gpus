#!/usr/bin/env python3
"""Writes each app lesson's finished apps, the way a learner has them after the app's last step, for the reference
runners (run_reference_apps.sh, VerifyReferenceApps.bat) to put through RunApps.

    python3 tools/make_reference_apps.py [BUNDLE]

For every lessons/NN/answer/a (and b): the answer's files are marked by step (lessonkit/appsim.py: "//@@ step K",
"//@@ step K until L", "//@@ end"); each is written as it stands after the app's last step, marker lines left out, to
reference_apps/NNa/Source/... (and NNb), which is emptied first. A file with no line at that step is not written.
Prints one line per app.
"""
import shutil, sys
from pathlib import Path

B = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent).resolve()
sys.path.insert(0, str(B / 'lessonkit'))
from appsim import split, at_step

made = 0
for answer in sorted(B.glob('lessons/*/answer'), key=lambda p: int(p.parent.name)):
    n = answer.parent.name
    for x in ('a', 'b'):
        src = answer / x
        if not (src / 'Source').is_dir(): continue
        files = {p.relative_to(src).as_posix(): split(p.read_text()) for p in sorted(src.rglob('*')) if p.is_file()}
        last = max((v for parts in files.values() for s, u, _ in parts for v in (s, u) if v is not None), default=None)
        if last is None: raise SystemExit(f'{src}: no step markers')
        out = B / 'reference_apps' / f'{n}{x}'
        shutil.rmtree(out, ignore_errors=True)
        written = 0
        for rel, parts in files.items():
            text = at_step(parts, last)
            if text is None: continue
            (out / rel).parent.mkdir(parents=True, exist_ok=True)
            (out / rel).write_text(text)
            written += 1
        made += 1
        print(f'  app {n}{x}: {written} files, as after step {last}')
print(f'  {made} reference apps written to {B / "reference_apps"}')
