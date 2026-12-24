"""The whole test matrix of Lesson 52, kept as a run (Step 6's figure, Steps 8 to 11 and Step 12's table are drawn from
it): the reference tests (lessons/52/answer/MyTests.cpp), built by JudgeTests.bat against the reference engine, then
every build (the correct PlanTexture and each planted bug) run in every world of judge.txt, as the judge runs them
(the validation layer above the pretend layer), printing every test that fails, and then the first failing test's
message for each bug in each world. The judge itself stops at the first world, and the first test, that catches a bug;
this prints them all.
    python matrix.py <the course folder> > matrix.out      (Git Bash with the maintainer's env.sh: cl and the SDK)
It reads the maintainer's reference engine and the lesson's answer, and imports frgtools: not in your copy, so it does
not ship (renders/.noship); matrix.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]).resolve()
H = Path(REF_DIR)
W = Path(tempfile.mkdtemp(prefix='matrix52-'))
shutil.copytree(C, W / 'course', ignore=shutil.ignore_patterns('build', '.frg'))
shutil.copytree(H / 'engine_reference' / 'include', W / 'course' / 'frg' / 'include', dirs_exist_ok=True)
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()   # the reference stands in for frg/src/<Module>/*.cpp
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
D = next((W / 'course' / 'testing').glob('52-*'))
shutil.copy(H / 'lessons' / '52' / 'answer' / 'MyTests.cpp', D / 'MyTests.cpp')
r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), '52'], cwd=W / 'course', capture_output=True, text=True,
                   errors='replace', env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
if r.returncode:
    print('the judge did not pass:'); print(r.stdout + r.stderr); sys.exit(1)
BIN, LAYER = D / 'build' / 'bin', D / 'build' / 'layer'
EXE = '.exe' if os.name == 'nt' else ''
titles = re.findall(r'^FRG_TEST\("([^"]*)"', (D / 'MyTests.cpp').read_text(encoding='utf-8'), re.M)
print(f'== the reference tests, T1 to T{len(titles)} in MyTests.cpp\'s order')
for i, t in enumerate(titles): print(f'  T{i + 1} {t}')
worlds = [(m.group(1), m.group(2).strip()) for m in
          re.finditer(r'^world: *([^ |]*) *\|[^|]*\| *(.*)$', (D / 'judge.txt').read_text(encoding='utf-8'), re.M)]
print("== the tests that fail, each build in each world ('-': none)")
print('  ' + 'build'.ljust(6) + ''.join(w.ljust(26) for w, _ in worlds).rstrip())
caught = {w: [] for w, _ in worlds}
first = []   # (bug, world, test, its first message line)
builds = ['good'] + sorted(p.stem for p in BIN.glob('[0-9][0-9]' + EXE))
for exe in builds:
    row = '  ' + exe.ljust(6)
    for w, pretend in worlds:
        env = {k: v for k, v in bat_env({'FRG_NO_RECORD': '1'}).items() if k not in ('VK_ADD_LAYER_PATH', 'VK_INSTANCE_LAYERS', 'FRG_PRETEND')}
        if pretend:   # the judge's order, the validation layer first; the loader splits the list at ';'
            env.update(VK_ADD_LAYER_PATH=str(LAYER), FRG_PRETEND=pretend,
                       VK_INSTANCE_LAYERS='VK_LAYER_KHRONOS_validation;VK_LAYER_FRG_pretend')
        out = subprocess.run([str(BIN / (exe + EXE)), '-r=plain', '--frg-isolate', '-ts=L52'], cwd=W / 'course' / 'frg', env=env,
                             capture_output=True, text=True, errors='replace').stdout
        lines = out.splitlines()
        failed = []
        for i, t in enumerate(titles):
            for k, l in enumerate(lines):
                if l.startswith(f'  FAILED   {t}') or l.startswith(f'  CRASHED  {t}'):
                    failed.append(f'T{i + 1}')
                    if exe != 'good' and len(failed) == 1:
                        detail = []   # the indented lines under it, to the next test's line
                        for x in lines[k + 1:]:
                            if not x.strip() or re.match(r'^  (ok|FAILED|skipped|CRASHED|waiting) ', x): break
                            detail.append(x.rstrip()[4:] if x.startswith('    ') else x.strip())
                        first.append((exe, w, f'T{i + 1}', detail))
                    break
        if failed and exe != 'good': caught[w].append(exe)
        row += (' '.join(failed) + ' ' if failed else '-').ljust(26)
    print(row.rstrip())
print('== the bugs caught in each world')
for w, _ in worlds: print(f'  {w}: {" ".join(caught[w]) or "none"}')
print("== each bug in each world: the first test that fails, and what it prints under its FAILED line")
for exe, w, t, detail in first:
    print(f'  {exe} {w} {t}:')
    for d in detail: print(f'    {d}')
shutil.rmtree(W, ignore_errors=True)
