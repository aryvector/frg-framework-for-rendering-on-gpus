"""Lesson 32's measurements on the course's machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan
SDK 1.4.357 (headers, loader, validation layer, shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
measure32.cpp, built with cl and TestEngine.bat's flags together with the tests' TestMain.cpp and TestCraft.cpp against
the reference engine, as TestEngine.bat builds the tests, and run in a copy of the course's frg folder: push
descriptors, dynamic offsets and descriptor copies, each working and each with a rule broken.
"Lesson 32 measurements" runs in one process, then "Lesson 32 let through" (Step 6's four cases and the copy onto
itself, the tests' stopping messenger removed) in one of its own. Then the copy from a binding of count 0, 20 times,
each run a process of its own: the messages (the same in every run, or it says so), and whether the call returned in
every run. Then a push at set 1 of a one-set pipeline layout, 10 runs of each case, each a process of its own: with a
dispatch after it under the tests' messenger, then let through, then let through with no dispatch. For a process that
ended without its last line: where it stopped (before the line "recorded", between "recorded" and "submitted", or after
"submitted"), its exit code, and doctest's own report of the crash, if it printed one.
Only the measurements' own lines are kept (those starting "==" or two spaces), without doctest's "ok" lines and its
summary. The compiler's own line comes last.
It reads the maintainer's reference engine and test shaders, not in your copy, so it does not ship (renders/.noship);
make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from collections import Counter
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make32-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1']             # TestEngine.bat's, with shaderc
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']

shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))    # src/Core/Macros.hpp is read too
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)   # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'frg' / 'refimpl.cpp')
shutil.copy(R / 'measure32.cpp', W / 'frg' / 'measure32.cpp')
F = W / 'frg'
r = subprocess.run(['cl'] + FLAGS + ['/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include',
                    'tests\\TestMain.cpp', 'tests\\TestCraft.cpp', 'measure32.cpp', 'refimpl.cpp', '/Fe:m.exe'] + LINK,
                   cwd=F, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('measure32 did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)
ENV = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
MINE = re.compile(r'^(==|  )'); NOISE = re.compile(r'^  (ok|[0-9]+ of)')
CRASH = re.compile(r'(?i)SIG[A-Z]+ - [^\n]*|exception|access violation')


def run(tc):
    p = subprocess.run([str(F / 'm.exe'), '-r=plain', '-tc=' + tc], cwd=F, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True, errors='replace', env=ENV)
    return p.stdout, p.returncode


def mine(out):
    return [l for l in out.splitlines() if MINE.match(l) and not NOISE.match(l)]


def how(out, code):   # the exit code in hex, and doctest's own words for the crash, if any
    words = sorted({m.group(0).strip() for m in CRASH.finditer(out)})
    return f'exit code 0x{code & 0xFFFFFFFF:08X}' + (', doctest: ' + '; '.join(words) if words else '')


def messages(out):
    return [l for l in out.splitlines() if l.startswith('  validation: ') or l.startswith('    (in ')]


out, code = run('Lesson 32 measurements')
print('\n'.join(mine(out)))
out, code = run('Lesson 32 let through')
print('\n'.join(mine(out)))
if code != 0: print(f'  the process ended early, after the lines above: {how(out, code)}')

RUNS = 20; returned = 0; ended = Counter(); first = None; differ = False
for i in range(RUNS):
    out, code = run('Lesson 32 copy from count 0')
    if i == 0: print('\n'.join(l for l in out.splitlines() if l.startswith('== ')))
    m = messages(out)
    if i == 0: first = m
    elif m != first: differ = True
    if '  vkUpdateDescriptorSets returned' in out.splitlines(): returned += 1
    else: ended[how(out, code)] += 1
if returned == RUNS: print(f'  layer on: the call returned, in all {RUNS} runs')
for h, n in ended.items(): print(f'  layer on: the process ended without returning from the call, in {n} of {RUNS} runs: {h}')
print('  validation: the messages differed between runs' if differ else '\n'.join(first) if first else '  validation: nothing')

for tc in ('Lesson 32 push at set 1', 'Lesson 32 push at set 1 let through', 'Lesson 32 push at set 1 no dispatch let through'):
    RUNS = 10; idle = Counter(); died = Counter(); first = None; differ = False
    for i in range(RUNS):
        out, code = run(tc)
        lines = out.splitlines()
        if i == 0: print('\n'.join(l for l in lines if l.startswith('== ')))
        m = messages(out)
        if i == 0: first = m
        elif m != first: differ = True
        done = [l.strip() for l in lines if l.startswith('  vkQueueSubmit returned')]
        if done: idle[done[0]] += 1
        else:
            where = ('after vkQueueSubmit returned, before vkQueueWaitIdle did' if '  submitted' in lines else
                     'after the recording, before vkQueueSubmit returned' if '  recorded' in lines else
                     'before the recording ended')
            died[(where, how(out, code))] += 1
    print('  validation: the messages differed between runs' if differ else '\n'.join(first) if first else '  validation: nothing')
    for line, n in sorted(idle.items()): print(f'  {line}, in {n} of {RUNS} runs')
    for (where, h), n in sorted(died.items()): print(f'  the process ended {where}, in {n} of {RUNS} runs: {h}')
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
