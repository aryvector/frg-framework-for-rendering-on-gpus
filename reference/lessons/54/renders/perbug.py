"""Lesson 54, Step 12's table, Step 8's 07978 check and Step 11's aspect. The judge names, for each planted bug, only the
first test that fails on it; JudgeTests.bat leaves each build's whole run in testing\\54-*\\build\\bin\\NN-this.txt (the
correct code's in good-this.txt). This prints the validation layer the loader finds; for the lesson's tests
(answer/MyTests.cpp), every test's outcome on each bug; then the judge's verdicts with Step 8's 07978 check taken out
(the two lines that add it), to show which test then names bug 02; then the tests with both of Step 11's transitions
given VK_IMAGE_ASPECT_COLOR_BIT in place of the format's aspect, on the correct code.
Judged on a copy of the course whose engine is the reference, as simulate_judge.py does:
    python perbug.py <the course folder> > perbug.out      (Git Bash with the maintainer's env.sh: cl and the SDK)
It reads the maintainer's reference engine and the lesson's answer, and imports frgtools: not in your copy, so it does
not ship (renders/.noship); perbug.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

sys.stdout.reconfigure(line_buffering=True)
C = Path(sys.argv[1]).resolve()
H = Path(REF_DIR)
W = Path(tempfile.mkdtemp(prefix='perbug54-'))
shutil.copytree(C, W / 'course', ignore=shutil.ignore_patterns('build', '.frg', 'lessons'))
shutil.copytree(H / 'engine_reference' / 'include', W / 'course' / 'frg' / 'include', dirs_exist_ok=True)
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()   # the reference stands in for frg/src/<Module>/*.cpp
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
D = next((W / 'course' / 'testing').glob('54-*'))
BIN = D / 'build' / 'bin'
ANSWER = (H / 'lessons' / '54' / 'answer' / 'MyTests.cpp').read_text(encoding='utf-8')


def judge(text):
    """JudgeTests.bat 54 on this MyTests.cpp; its printed lines."""
    (D / 'MyTests.cpp').write_text(text, encoding='utf-8')
    r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), '54'], cwd=W / 'course', capture_output=True,
                       text=True, errors='replace', env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
    return (r.stdout + r.stderr).splitlines()


def section(lines, start, stop=None):
    """The judge's lines from the one starting with `start` up to (not with) the one starting with `stop`."""
    i = next(k for k, l in enumerate(lines) if l.startswith(start))
    j = next((k for k, l in enumerate(lines) if stop and k > i and l.startswith(stop)), len(lines))
    return '\n'.join(l.rstrip() for l in lines[i:j]).rstrip() + '\n'


def report(path):
    """One run's file: the GPU test's failed checks (up to "Why this matters"), the lines that name a VUID (a
    validation layer report would; so does a CPU test's message), and whether a test said the layer was not installed."""
    t = path.read_text(encoding='utf-8', errors='replace')
    m = re.search(r'^  FAILED   A sample of formats[^\n]*\n(.*?)(?=^\s*Why this matters|^  \S|\Z)', t, re.S | re.M)
    if m: print("    the GPU test's failed checks:\n" + '\n'.join('    ' + l[:150] for l in m.group(1).rstrip().splitlines()))
    v = [l.strip() for l in t.splitlines() if 'VUID-' in l]
    print(f'    lines naming a VUID in this run: {len(v)}')
    for l in v[:3]: print('      ' + l[:150])
    print(f"    lines saying the validation layer is not installed: {t.count('validation layer is not installed')}")


vi = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
line = next((' '.join(l.split()) for l in vi.splitlines() if 'VK_LAYER_KHRONOS_validation' in l), 'none')
print(f'the validation layer the loader finds (vulkaninfo --summary): {line}')
print()

lines = judge(ANSWER)
print("the lesson's tests, judged: [4/4] as the judge prints it")
sys.stdout.write(section(lines, '[4/4]')); print()
print("the lesson's tests on the correct code (build\\bin\\good-this.txt):")
report(BIN / 'good-this.txt')
print("the lesson's tests, every test's outcome on each planted bug (build\\bin\\NN-this.txt):")
for n in ('01', '02', '03', '04', '05'):
    print(f'  bug {n}:')
    f = BIN / f'{n}-this.txt'
    if not f.exists(): print(f'    (no {n}-this.txt: the judge did not run this bug)'); continue
    for l in f.read_text(encoding='utf-8', errors='replace').splitlines():
        if re.match(r'^  (ok|FAILED|skipped|CRASHED|waiting) ', l): print('    ' + l[2:])
    report(f)

cut = ('            if (DepthOrStencil(f) && plan.regions[k].bufferOffset % 4u != 0u)\n'
       '                p.push_back("bufferOffset " + std::to_string(plan.regions[k].bufferOffset) + " is not a multiple of 4 (07978)");\n')
if ANSWER.count(cut) != 1: sys.exit('perbug.py: the 07978 check is not in answer/MyTests.cpp exactly once')
lines = judge(ANSWER.replace(cut, ''))
print()
print("the lesson's tests without Step 8's 07978 check, judged: [4/4] as the judge prints it")
sys.stdout.write(section(lines, '[4/4]')); print()

text = ANSWER
for old in ('TransitionImage(cb, image->Handle(), aspect, VK_IMAGE_LAYOUT_UNDEFINED,',
            'TransitionImage(cb, image->Handle(), aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,'):
    if text.count(old) != 1: sys.exit('perbug.py: a transition is not in answer/MyTests.cpp exactly once')
    text = text.replace(old, old.replace('aspect', 'VK_IMAGE_ASPECT_COLOR_BIT'))
lines = judge(text)
print()
print("the lesson's tests with both transitions through VK_IMAGE_ASPECT_COLOR_BIT: [3/4] as the judge prints it")
sys.stdout.write(section(lines, '[3/4]', '[4/4]')); print()
print('the same, on the correct code (build\\bin\\good-this.txt):')
report(BIN / 'good-this.txt')
shutil.rmtree(W, ignore_errors=True)
