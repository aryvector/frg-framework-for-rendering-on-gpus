#!/usr/bin/env python3
"""presweep.py OUT NN [NN ...]: the coordinator's sweep before a batch starts (9 Dec 2026). No agents, changes nothing
in the bundle or the course; writes OUT/SWEEP.md (and OUT/vf, a scratch bundle for the fixit runs).

1. Fixits: each batch lesson's own NNa and every fixit a batch page shows (@fixit), run by verify_fixits.py from a
   scratch bundle copy (the real one would overwrite the kept outputs), then the fresh broken.txt / fixed.txt compared
   with the kept ones, digits masked (times). A difference = the page quotes a stale output: decide before the writers.
2. Old-platform words: 1.3.275, LLVM 20, Linux, g++/GCC, .sh commands, /home/, /proc in the coordinator's files the
   writers do not redo: the course's Apps/NNa NNb, fixit/NNa-*, shader-specs, and another lesson's fixit a page shows.
3. Step citations: every "lesson:NN#step-K" / "Lesson NN, Step K" that points INTO a batch lesson (from any page,
   fixit page, frg/include, frg/tests, engine_reference) or OUT of one, checked against that lesson's "## Step K".
Run it through heavy.py (part 1 builds): python3 heavy.py python3 style4/presweep.py work/scratch/sweep71 71"""
import re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

B, C, T = Path(REF_DIR), Path(COURSE_DIR), Path(TOOLS_DIR)
OUT, NUMS = Path(sys.argv[1]), [int(n) for n in sys.argv[2:]]
if not NUMS: sys.exit(__doc__)
OUT.mkdir(parents=True, exist_ok=True)
nn = lambda n: f'{n:02d}'
report = [f'# Pre-batch sweep: Lessons {", ".join(map(nn, NUMS))}', '']

# Citation patterns, shared by part 3 and its self-check.
CITE = re.compile(r'lesson:(\d+)#step-(\d+)|Lesson (\d+),? Step (\d+)')


def cites(text):
    return [(int(a or c), int(b or d)) for a, b, c, d in CITE.findall(text)]


assert cites('see [x](lesson:6#step-16) and Lesson 57, Step 9; Lesson 70 Step 2') == [(6, 16), (57, 9), (70, 2)]


def steps_of(n):
    f = B / 'lessons' / nn(n) / 'lesson.md'
    return {int(k) for k in re.findall(r'^## Step (\d+) ', f.read_text(encoding='utf-8'), re.M)} if f.exists() else None


# 1. Fixits
ids = set()
for n in NUMS:
    if (B / 'fixits' / f'{nn(n)}a').is_dir(): ids.add(f'{nn(n)}a')
    ids |= set(re.findall(r'^@fixit (\w+)', (B / 'lessons' / nn(n) / 'lesson.md').read_text(encoding='utf-8'), re.M))
ids = sorted(ids)
report += ['## 1. Fixits (fresh run vs kept output, digits masked)', '']
if ids:
    vf = OUT / 'vf'
    if vf.exists(): shutil.rmtree(vf)
    vf.mkdir()
    shutil.copy(B / 'verify_fixits.py', vf)
    shutil.copytree(B / 'engine_reference', vf / 'engine_reference')
    for i in ids: shutil.copytree(B / 'fixits' / i, vf / 'fixits' / i)
    r = subprocess.run([sys.executable, str(vf / 'verify_fixits.py'), str(C), *ids], capture_output=True, text=True,
                       errors='replace')
    report += ['```', (r.stdout + r.stderr).strip(), '```', '']
    # Times, handles and column padding differ every run; the first-run shadertool build line only in a fresh copy.
    mask = lambda s: [re.sub(r' +', ' ', re.sub(r'0x[0-9a-fA-F]+|\d+', '#', x)).rstrip() for x in s.splitlines()
                      if not x.startswith('building shadertool (first run only')]
    for i in ids:
        for name in ('broken.txt', 'fixed.txt'):
            old, new = B / 'fixits' / i / name, vf / 'fixits' / i / name
            if not old.exists(): report.append(f'- {i} {name}: NO KEPT FILE'); continue
            a, b = mask(old.read_text(encoding='utf-8', errors='replace')), mask(new.read_text(encoding='utf-8', errors='replace'))
            if a == b: report.append(f'- {i} {name}: same'); continue
            diff = [f'    kept: {x}\n    now:  {y}' for x, y in zip(a, b) if x != y][:4]
            report.append(f'- {i} {name}: DIFFERS ({len(a)} vs {len(b)} lines)\n' + '\n'.join(diff))
else:
    report.append('none')
report.append('')

# 2. Old-platform words
WORDS = re.compile(r'1\.3\.275|LLVM 20|\bLinux\b|\bg\+\+|\bGCC\b|\.sh\b|/home/|/proc/|\bTestEngine \d')
report += ['## 2. Old-platform words', '']
hits = 0
# Only the coordinator's files: the writer redoes its own lesson and fixit folders (linuxlines.py lists those), but not
# the course's Apps, fixit folders and specs, nor a fixit of another lesson that a batch page shows.
others = [i for i in ids if int(i[:-1]) not in NUMS]
for n in NUMS + [int(i[:-1]) for i in others]:
    places = [*C.glob(f'Apps/{nn(n)}[ab]'), *C.glob(f'originals/fixit/{nn(n)}a-*'), *C.glob(f'shader-specs/lesson{nn(n)}*')]
    if n not in NUMS: places = [B / 'fixits' / f'{nn(n)}a' / 'page.md', *C.glob(f'originals/fixit/{nn(n)}a-*')]
    for p in places:
        for f in ([p] if p.is_file() else sorted(x for x in p.rglob('*') if x.is_file())):
            if f.suffix.lower() in ('.png', '.bin', '.spv', '.exe', '.obj', '.pdb', '.lib') or 'build' in f.parts: continue
            if f.name.endswith(('.preD', '.linux')) or f.name in ('REVIEW1.txt', 'REVIEW_D.txt', 'FIXES1.txt', 'D_NOTES.txt'): continue
            for k, line in enumerate(f.read_text(encoding='utf-8', errors='replace').splitlines(), 1):
                if WORDS.search(line):
                    hits += 1
                    report.append(f'- {f}:{k}: {line.strip()[:140]}')
report += ['', f'{hits} lines', '']

# 3. Step citations
report += ['## 3. Step citations into and out of the batch', '']
sources = [*B.glob('lessons/*/lesson.md'), *B.glob('fixits/*/page.md'), *C.glob('frg/include/**/*.hpp'),
           *C.glob('frg/tests/*.cpp'), *B.glob('engine_reference/**/*.hpp'), *B.glob('engine_reference/*.cpp')]
batch, bad, seen = set(NUMS), 0, 0
known = {}
for f in sources:
    own = int(f.parent.name) if f.name == 'lesson.md' and f.parent.name.isdigit() else None
    for k, line in enumerate(f.read_text(encoding='utf-8', errors='replace').splitlines(), 1):
        for n, s in cites(line):
            if n not in batch and own not in batch: continue
            seen += 1
            if n not in known: known[n] = steps_of(n)
            if known[n] is None or s not in known[n]:
                bad += 1
                report.append(f'- {f}:{k}: Lesson {n} Step {s} does not exist ({line.strip()[:110]})')
report += ['', f'{seen} citations checked, {bad} broken', '']

(OUT / 'SWEEP.md').write_text('\n'.join(report) + '\n', encoding='utf-8')
print(f'fixits {ids}; old-platform lines {hits}; citations {seen} checked, {bad} broken -> {OUT / "SWEEP.md"}')
