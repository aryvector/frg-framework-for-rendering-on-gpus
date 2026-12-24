#!/usr/bin/env python3
"""The engine tests, built exactly as a learner on day one builds them: the course's own headers and frg/src as shipped, its
module folders holding only Pch.hpp and no .cpp. It must reach "Not implemented yet" — a compile error here means some
test cannot compile until a later lesson is written, which blocks every lesson. And TestEngine must list every lesson
that has a test file. Then tools/check_lesson_order.py: the course taken in order.

    python tools/check_learner_build.py        exit 1 on any fault
"""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import msvc

TOOLS = Path(__file__).resolve().parent
COURSE = TOOLS.parent


def main():
    r = subprocess.run([sys.executable, str(TOOLS / 'sync_test_titles.py'), '--check'])
    if r.returncode: return 1
    # A copy of frg, never the course's own: moving the real frg/src aside left it stranded whenever a run was killed, and
    # two runs at once lost it (26 November). TestEngine.bat reads ..\lessons, ..\testing and ..\Apps for its messages,
    # the tests ..\tools\course: joined to the course's own (directory junctions).
    t = Path(tempfile.mkdtemp(prefix='frg-learner-'))
    links = []
    try:
        shutil.copytree(COURSE / 'frg', t / 'frg', ignore=lambda d, n: ['build'] if Path(d) == COURSE / 'frg' else [])
        for d in ('lessons', 'testing', 'Apps', 'tools'):
            if os.name != 'nt': (t / d).symlink_to(COURSE / d, True)
            else: subprocess.run(f'mklink /J "{t / d}" "{COURSE / d}"', shell=True, capture_output=True, check=True)
            links.append(t / d)
        frg = t / 'frg'
        for f in (frg / 'src').rglob('*.cpp'): f.unlink()
        return check(frg)
    finally:
        for l in links: os.rmdir(l) if os.name == 'nt' else l.unlink()          # the junction only, never the course folder it points to
        shutil.rmtree(t, ignore_errors=True)


def check(frg):
    te = f'"{frg / "TestEngine.bat"}"'
    _, out = msvc.bat(te + ' list', frg, 600)
    m = re.search(r'^Tests written so far: (.*)$', out, re.M)
    listed = set(m.group(1).split()) if m else set()
    tests = sorted((frg / 'tests').glob('Test[0-9][0-9]*.cpp'))
    files = sorted({re.match(r'Test(\d+)', f.name).group(1) for f in tests})     # one entry per lesson, however many files
    missing = [n for n in files if n not in listed]
    # every test file's suite must be named for its lesson, or TestEngine N selects nothing
    misnamed = [f.name for f in tests
                if f'TEST_SUITE("L{re.match(r"Test(\d+)", f.name).group(1)}")' not in f.read_text(encoding='utf-8')]
    if misnamed:
        print(f"  learner build: suites not named for their lesson (TestEngine N would run nothing): {' '.join(misnamed)}"); return 1
    try:
        rc, out = msvc.bat(te, frg, 1200)
    except subprocess.TimeoutExpired:
        print('  learner build: TestEngine.bat took more than 20 minutes'); return 1
    if 'Not implemented yet' not in out:
        print('  learner build: FAILS before the tests can run')
        for l in [l for l in out.splitlines() if 'error' in l][:3]: print('    ' + l)
        return 1
    if rc != 1:
        print(f'  learner build: TestEngine.bat says "Not implemented yet" but exits {rc}, not 1'); return 1
    if missing:
        print(f"  learner build: TestEngine does not list lessons {' '.join(missing)}"); return 1
    print(f'  learner build: reaches "Not implemented yet" from an empty frg/src (exit 1); TestEngine lists all {len(files)} lessons with tests', flush=True)
    # The course taken in order: each lesson links with its own functions and earlier ones, never a later lesson's.
    return subprocess.run([sys.executable, str(TOOLS / 'check_lesson_order.py')]).returncode


if __name__ == '__main__':
    sys.exit(main())
