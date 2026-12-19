"""Lesson 31's measurements on the course's machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan
SDK 1.4.357 (headers, loader, validation layer 1.4.357, shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
It reads the maintainer's reference engine, not in your copy, so it does not ship (renders/.noship); make.out ships.
measure31.cpp is built with cl and TestEngine.bat's flags, together with the tests' TestMain.cpp and TestCraft.cpp,
against the reference engine, as TestEngine.bat builds the tests, in a copy of the course's frg folder.
"Lesson 31 measurements" runs in one process; in it, the layer stops every update it reports (measure31.cpp says why).
Only its own lines are kept (those starting "==" or two spaces), without doctest's "ok" lines and its summary.
Then the writes the layer or the driver may not survive, each case 20 times, every run a process of its own: "no
descriptors" (Step 3) with the validation layer (the update stopped once reported) and with every layer turned off
(VK_LOADER_LAYERS_DISABLE=~all~); "let through" with the layer, the update passed on to lavapipe. For each: the messages
(the same in every run, or it says so), whether the call returned in every run or how many of the runs died in it, and
for a run that died, the module whose instruction faulted (measure31.cpp's exception handler names it). The compiler's
own line comes last, so that the line numbers the page quotes stay put."""
import collections, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make31-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1']             # TestEngine.bat's, with shaderc
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']

shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))    # src/Core/Macros.hpp is read too
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)   # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'frg' / 'refimpl.cpp')                   # beside its headers: one copy of each
shutil.copy(R / 'measure31.cpp', W / 'frg' / 'measure31.cpp')
F = W / 'frg'
r = subprocess.run(['cl'] + FLAGS + ['/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include',
                    'tests\\TestMain.cpp', 'tests\\TestCraft.cpp', 'measure31.cpp', 'refimpl.cpp', '/Fe:m.exe'] + LINK,
                   cwd=F, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('measure31 did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)
ENV = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
ENV.pop('VK_LOADER_LAYERS_DISABLE', None)


def run(test, layers_off=False):
    env = {**ENV, 'VK_LOADER_LAYERS_DISABLE': '~all~'} if layers_off else ENV
    p = subprocess.run([str(F / 'm.exe'), '-r=plain', '-tc=' + test], cwd=F, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True, errors='replace', env=env)
    return p.stdout, p.returncode


out, _ = run('Lesson 31 measurements')
for line in out.splitlines():
    if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line):
        print(line)

RUNS = 20


def run_case(case, layers_off, title):
    """One case, RUNS times, with the layer on or every layer off: the outcome of each run, then the messages."""
    how = 'every layer off' if layers_off else 'layer on'
    returned = died = before = 0
    msgs, differ, faults, first = None, False, collections.Counter(), True
    for _ in range(RUNS):
        text, code = run('Lesson 31 ' + case, layers_off)
        lines = text.splitlines()
        if first and title:
            for l in lines:
                if l.startswith('== '): print(l)
        first = False
        m = [l for l in lines if l.startswith('  validation: ')]
        if msgs is None: msgs = m
        elif m != msgs: differ = True
        if '  vkUpdateDescriptorSets returned' in lines: returned += 1
        elif any(l.startswith('== ') for l in lines) and (code != 0 or any('CRASHED' in l for l in lines)):
            died += 1
            fault = next((l.split(', in ', 1)[1] for l in lines if l.startswith('  access violation, in ')), None)
            faults[fault or 'no access violation reported'] += 1
        else: before += 1
    if returned == RUNS: print(f'  {how}: the call returned, in all {RUNS} runs')
    elif before == 0: print(f'  {how}: the process died in the call in {died} of {RUNS} runs, and returned in {returned}')
    else: print(f'  {how}: {before} of {RUNS} runs ended before the call')
    if differ: print('  validation: the messages differed between runs')
    else:
        for l in msgs or []: print(l)
    for fault, n in sorted(faults.items()):
        print(f'    where it died: an access violation in {fault}' + ('' if n == died else f', in {n} of them'))


for c in ('skipped', 'count 0 then 2', 'count 0 last', 'no bindings'):
    run_case('no descriptors: ' + c, False, True)
    run_case('no descriptors: ' + c, True, False)
for c in ('past the last binding', 'count 0 then 2', 'a uniform buffer after'):
    run_case('let through: ' + c, False, True)
    if c == 'past the last binding':
        print(f'  a second series of {RUNS}:')
        run_case('let through: ' + c, False, False)
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
