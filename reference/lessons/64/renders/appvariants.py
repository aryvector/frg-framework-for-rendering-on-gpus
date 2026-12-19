"""Lesson 64's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app, built and run as RunApps does (refapp.py: the reference framework, the five stages, the spec of Apps/64a or
Apps/64b). First each app as it is, then each at subgroups of 4, then every variant, then the runs more: three
variants with the spec's stage-3 check they fail left out, so that stage 5 runs, b19 the same way, and two variants at
subgroups of 4.
    python appvariants.py <your course folder> > appvariants.out 2>&1
races.out: the six runs that race or read shared memory nobody wrote (a03 races its adds), run twice more:
    set R=a03-atomic-by-every-invocation b05-no-barrier-end-of-pass b06-no-barrier-after-counts b08-own-subgroup-only
    set R=%R% b09-count-at-invocation-index b19-no-barriers-picture
    python appvariants.py <your course folder> %R% > races.out 2>&1 & python appvariants.py <your course folder> %R% >> races.out 2>&1
Subgroups of 4: llvmpipe with 128-bit vectors (LP_NATIVE_VECTOR_WIDTH=128); this lavapipe keeps no shader cache, so no
shader compiled for 8-wide subgroups is reused.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from appvariants.sh (Lesson 58's appvariants.py is the model)."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
ONLY = sys.argv[2:]   # names of runs to make (all when none)
ANSWER = f'{HERE}/../answer'
WORK = f'{SCRATCH_DIR}/appvariants64'
os.makedirs(WORK, exist_ok=True)
sys.stdout.reconfigure(line_buffering=True)


def skip_hints(text):
    """refapp's lines without the paragraphs under a failed check (Why this matters, Hint), and no empty line."""
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False
        if l.strip(): out.append(l)
    return ''.join(l + '\n' for l in out)


def run(name, app, patch='', how=''):
    """how: 'sg4' for subgroups of 4, or 'without:OpName' for the spec without that stage-3 check."""
    if ONLY and name not in ONLY: return
    d = f'{WORK}/{name}'
    shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{ANSWER}/{app}', d], capture_output=True)
    shutil.copy(f'{C}/Apps/64{app}/expected.spec', d)
    print(f'==== {name}')
    if patch:
        with open(patch, encoding='utf-8') as f: sys.stdout.write(''.join(f.readlines()[:2]))
        r = subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d, capture_output=True, text=True)
        if r.returncode: print('the patch does not apply'); return
    saved = os.environ.get('LP_NATIVE_VECTOR_WIDTH')
    if how == 'sg4':
        os.environ['LP_NATIVE_VECTOR_WIDTH'] = '128'
        print('Run at: subgroups of 4 (LP_NATIVE_VECTOR_WIDTH=128)')
    elif how.startswith('without:'):
        op, p = how[len('without:'):], f'{d}/expected.spec'
        blocks = open(p, encoding='utf-8').read().split('\n\n')
        open(p, 'w', encoding='utf-8', newline='\n').write(
            '\n\n'.join(b for b in blocks if not b.startswith('requires ' + op + '\n')))
        print(f"Spec: without its check 'requires {op}', so that the picture is checked")
    try:
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            code, text = refapp(d, [], C)
    finally:
        if saved is None: os.environ.pop('LP_NATIVE_VECTOR_WIDTH', None)
        else: os.environ['LP_NATIVE_VECTOR_WIDTH'] = saved
    # the app logs the folder's path, maybe its real one (in case a folder on the way is a junction), with / or \ after it
    for p in {d, os.path.realpath(d).replace('\\', '/')}:
        text = re.sub(re.escape(p).replace('/', r'[/\\]') + r'[/\\]', '', text, flags=re.I)
    sys.stdout.write(skip_hints(text))
    print(f'exit: {code}')
    log = f'{d}/Build/run.log'
    if os.path.isfile(log):
        for l in open(log, encoding='utf-8', errors='replace').read().splitlines():
            if re.search(r"subgroups of|the step:|the GPU's sort", l):
                print(re.sub(r'^[0-9:.]* *INFO *', '', l))
    # The two references' captures, which models.py compares with the CPU's pictures.
    if name in ('reference-a', 'reference-b', 'reference-a-at-subgroups-of-4', 'reference-b-at-subgroups-of-4'):
        shutil.copy(f'{d}/Output/RunApps/capture.png', f'{HERE}/{name}.png')


V = f'{HERE}/variants'
patches = sorted(os.listdir(V))
run('reference-a', 'a')
run('reference-b', 'b')
run('reference-a-at-subgroups-of-4', 'a', '', 'sg4')
run('reference-b-at-subgroups-of-4', 'b', '', 'sg4')
for p in patches:
    if p.startswith('a'): run(p[:-len('.patch')], 'a', f'{V}/{p}')
for p in patches:
    if p.startswith('b') and not p.startswith('b19-'): run(p[:-len('.patch')], 'b', f'{V}/{p}')
run('a05-atomic-per-spark-picture', 'a', f'{V}/a05-atomic-per-spark.patch', 'without:OpGroupNonUniformBallot')
run('a06-bits-of-x-counted-picture', 'a', f'{V}/a06-bits-of-x-counted.patch', 'without:OpGroupNonUniformBallotBitCount')
run('b10-counted-with-add-picture', 'b', f'{V}/b10-counted-with-add.patch', 'without:OpGroupNonUniformBallot')
run('b11-32-subgroups-written-in-at-subgroups-of-4', 'b', f'{V}/b11-32-subgroups-written-in.patch', 'sg4')
run('b12-place-from-local-index-at-subgroups-of-4', 'b', f'{V}/b12-place-from-local-index.patch', 'sg4')
run('b19-no-barriers', 'b', f'{V}/b19-no-barriers.patch')
run('b19-no-barriers-picture', 'b', f'{V}/b19-no-barriers.patch', 'without:OpControlBarrier')
