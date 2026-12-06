# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 144: a mistake that hangs the test run, measured: the tests built against the reference engine with
SobolDimension1's loop never shifting i, and run directly with a 60-second limit.
    python3 hang.py COURSE > hang.out
Built as mutations.py builds: the tests (TestMain, TestCraft, Test144LowDiscrepancy) compiled once, refimpl.cpp as
lessonkit/fastref.py's pieces, flags -O0. A run still going after 60 s is killed, and its last two lines are shown."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('dimension 1: i never shifted', "    for (; i; i >>= 1u, v ^= v >> 1u) if (i & 1u) r ^= v;", "    for (; i; v ^= v >> 1u) if (i & 1u) r ^= v;"),
]
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []
for t in ('TestMain', 'TestCraft', 'Test144LowDiscrepancy'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', [l for l in ((e.output or '') + (e.stderr or '')).splitlines() if 'error' in l][:2]
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', [l for l in b.stderr.splitlines() if 'error' in l][:2]
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=60)
    except subprocess.TimeoutExpired as x:
        out = x.stdout.decode() if isinstance(x.stdout, bytes) else (x.stdout or '')
        return 'HUNG: still running after 60 s, killed', [l.strip() for l in out.splitlines() if l.strip()][-2:]
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
for name, a, b in M:
    p, f = run(REF.replace(a, b))
    print(f'{name:40s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)
