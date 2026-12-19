"""Lesson 153's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app, built and run as RunApps does (refapp.py: the reference framework, the five stages, the spec of Apps/153a or
Apps/153b). First each app as it is, then every variant; with names after the course folder, only those variants.
    python appvariants.py <your course folder> [a17-coop-no-store ...] > appvariants.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Under each run: refapp's own lines, without the paragraphs under a failed check (Why this matters, Hint) and without
empty lines; `exit:` and refapp's exit code; then the app's own log lines that say which path it took and the subgroups
it found."""
import glob, os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
ANSWER = HERE + '/../answer'
WORK = f'{SCRATCH_DIR}/appvariants153'
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs for the apps built here
sys.stdout.reconfigure(line_buffering=True)


def skip_hints(text):
    """refapp's lines without the paragraphs under a failed check (Why this matters, Hint) and without empty lines."""
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False
        if l: out.append(l)
    return ''.join(l + '\n' for l in out)


def run(name, app, patch):
    d = f'{WORK}/{name}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{ANSWER}/{app}', d], check=True,
                   capture_output=True)
    shutil.copy(f'{C}/Apps/153{app}/expected.spec', d)
    print('==== ' + name)
    if patch:
        with open(patch, encoding='utf-8') as f: sys.stdout.write(''.join(f.readlines()[:2]))   # Mistake, Topic
        if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d).returncode:
            print('the patch does not apply'); return
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], C)
    for folder in {d, os.path.realpath(d)}:   # the run's folder, under either of its names, is left out of every path
        for form in {folder.replace('\\', '/'), folder.replace('/', '\\')}:
            text = re.sub(re.escape(form) + r'[\\/]', '', text, flags=re.I)
    sys.stdout.write(skip_hints(text))
    print(f'exit: {code}')
    log = f'{d}/Build/run.log'
    if os.path.isfile(log):
        with open(log, encoding='utf-8', errors='replace') as f:
            own = [l for l in f.read().splitlines() if re.search(r'(Grade|Upscaler) +path: |subgroups: ', l)]
        for l in own[:2]:
            print(re.sub(r'  *[A-Za-z]*\.cpp:[0-9]*$', '', re.sub(r'^[0-9:.]* *', '', l))[:200])
    if name in ('reference-a', 'reference-b'):
        shutil.copy(f'{d}/Output/RunApps/capture.png', f'{HERE}/{name}.png')
    shutil.rmtree(d, ignore_errors=True)   # each variant's program goes once it has run


shutil.rmtree(WORK, ignore_errors=True)
os.makedirs(WORK)
run('reference-a', 'a', '')
run('reference-b', 'b', '')
names = sys.argv[2:] or [os.path.basename(p)[:-len('.patch')] for p in sorted(glob.glob(HERE + '/variants/*.patch'))]
for name in names:
    name = name[:-len('.patch')] if name.endswith('.patch') else name
    run(name, name[0], f'{HERE}/variants/{name}.patch')
shutil.rmtree(WORK, ignore_errors=True)
