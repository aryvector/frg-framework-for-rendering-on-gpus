"""unmark.py ANSWER_DIR OUT_DIR [step]: writes an app's marked answer files (//@@ step K markers, as lessonkit/appsim.py
reads them) as they stand after a step (the last step by default) into OUT_DIR, keeping relative paths. A file with no
line yet at that step is not written. OUT_DIR's Source/ is emptied first; its expected.spec and README.md are kept."""
import shutil, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
sys.path.insert(0, f'{REF_DIR}/lessonkit')
from appsim import split, at_step

src, out = Path(sys.argv[1]), Path(sys.argv[2])
files = {p.relative_to(src).as_posix(): split(p.read_text()) for p in sorted(src.rglob('*')) if p.is_file()}
steps = sorted({v for parts in files.values() for s, u, _ in parts for v in (s, u) if v is not None})
k = int(sys.argv[3]) if len(sys.argv) > 3 else (steps[-1] if steps else 0)
if (out / 'Source').exists(): shutil.rmtree(out / 'Source')
n = 0
for rel, parts in files.items():
    text = at_step(parts, k)
    if text is None: continue
    (out / rel).parent.mkdir(parents=True, exist_ok=True)
    (out / rel).write_text(text); n += 1
print(f'{n} files as after step {k} (steps: {steps})')
