"""Lesson 146's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app, built and run as RunApps does (refapp.py: the reference framework, the five stages, the spec of Apps/146a or
Apps/146b). First each app as it is, then every variant. For each run: the stages, the exit code, every region check's
value (regions.py), how many pixels differ from the reference app's capture, and App B's own log lines about its
reservoirs.
    python appvariants.py <your course folder> > appvariants.out 2>&1      (set ONLY=b04* first to run a few)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name."""
import glob, os, re, shutil, subprocess, sys
import numpy as np
from PIL import Image
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
ANSWER = f'{HERE}/../answer'
WORK = f'{SCRATCH_DIR}/appvariants146'
SHOTS = os.environ.get('SHOTS', '')   # a folder to keep every capture in, when set
KEEP = ('reference-a', 'reference-b', 'b04-no-guard')   # the captures the page shows
OWN = re.compile(r"frame \d+'s \d+ reservoirs checked: \d+ with a problem|the first, reservoir \d+, problems \d+")
sys.stdout.reconfigure(line_buffering=True)


def skip_hints(text):
    """refapp's lines without the paragraphs under a failed check (Why this matters, Hint), and no empty lines."""
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False
        if l: out.append(l)
    return ''.join(l + '\n' for l in out)


def run(name, app, patch):
    d = f'{WORK}/{name}'
    os.makedirs(d, exist_ok=True)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{ANSWER}/{app}', d], capture_output=True)
    shutil.copy(f'{C}/Apps/146{app}/expected.spec', d)
    print(f'==== {name}')
    if patch:
        sys.stdout.write(''.join(open(patch, encoding='utf-8').readlines()[:2]))
        if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d).returncode:
            print('the patch does not apply'); return
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], C)
    for p in (d, os.path.realpath(d).replace('\\', '/')):   # WORK may be a junction: glslang names its real path
        text = text.replace(p + '/', '').replace(p + '\\', '').replace(p.replace('/', '\\') + '\\', '')
    sys.stdout.write(skip_hints(text))
    print(f'exit: {code}')
    cap = f'{d}/Output/RunApps/capture.png'
    if os.path.isfile(cap):
        sys.stdout.flush()
        subprocess.run([sys.executable, f'{HERE}/regions.py', f'{d}/expected.spec', cap])
        ref = f'{HERE}/reference-{app}.png'
        if os.path.isfile(ref):
            a = np.asarray(Image.open(cap).convert('RGB')); b = np.asarray(Image.open(ref).convert('RGB'))
            print('pixels that differ from the reference capture:', int((a != b).any(axis=2).sum()), 'of',
                  a.shape[0] * a.shape[1])
    lines = set()
    for f in [f'{d}/Build/run.log'] + glob.glob(f'{d}/Output/**/*', recursive=True):
        if os.path.isfile(f) and not f.endswith('.png'):
            lines |= set(OWN.findall(open(f, encoding='utf-8', errors='replace').read()))
    for l in sorted(lines): print('log: ' + l)
    if name in KEEP and os.path.isfile(cap): shutil.copy(cap, f'{HERE}/{name}.png')
    if SHOTS and os.path.isfile(cap): shutil.copy(cap, f'{SHOTS}/{name}.png')
    shutil.rmtree(d, ignore_errors=True)


shutil.rmtree(WORK, ignore_errors=True); os.makedirs(WORK)
if not os.environ.get('ONLY'):
    run('reference-a', 'a', ''); run('reference-b', 'b', '')
for p in sorted(glob.glob(f"{HERE}/variants/{os.environ.get('ONLY') or '*'}.patch")):
    name = os.path.basename(p)[:-len('.patch')]
    run(name, name[0], p.replace('\\', '/'))
shutil.rmtree(WORK, ignore_errors=True)
print('appvariants exit 0')
