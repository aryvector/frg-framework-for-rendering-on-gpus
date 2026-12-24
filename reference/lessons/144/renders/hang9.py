"""Lesson 144: the hang of Step 9's rule, measured in Step 9's own state: what `TestEngine.bat 144` prints when
SobolDimension1's loop never shifts i.
    python hang9.py <your course folder> > hang9.out
Needs the maintainer's simulator (lessonkit/simulate.py) and the lesson's answer, not in your copy; hang9.out is its run.
The learner's state as simulate.py builds it (Lessons 1 to 143 from the reference, this lesson's answer up to Step 9, so
IsStratified, OwenScramble and ScrambledSobol still missing: TestEngine.bat links stand-ins and runs every test in a
process of its own, --frg-isolate), with Step 9's loop changed to leave `i >>= 1u` out. A run whose test program,
build\\FrgTests.exe, is still running 60 s after it started is ended with its whole process tree (taskkill /T /F), and
everything it had printed is shown.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`."""
import contextlib, glob, os, shutil, subprocess, sys, tempfile, time
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
sys.path.insert(0, f'{REF_DIR}/lessonkit')
import simulate
from wintools import bat_env       # frgtools, put on the path by simulate

COURSE = sys.argv[1]
ANSWER = Path(__file__).resolve().parents[1] / 'answer'
GOOD = '    for (; i != 0u; i >>= 1u, v ^= v >> 1u)'
BAD = '    for (; i != 0u; v ^= v >> 1u)'

tmp = Path(tempfile.mkdtemp(prefix='hang9-'))
shutil.copytree(ANSWER, tmp / 'answer')
src = tmp / 'answer' / 'src' / 'PathTracing' / 'LowDiscrepancy.cpp'
text = src.read_text(encoding='utf-8')
assert text.count(GOOD) == 1, 'the answer no longer has the loop this script changes'
src.write_text(text.replace(GOOD, BAD), encoding='utf-8')

made = []
_workdir = simulate.workdir
simulate.workdir = lambda course: made.append(_workdir(course)) or made[-1]


class Hung(Exception):
    pass


def tests_running(v):
    """True while a build\\FrgTests.exe of the folder v is running (other runs on this machine have their own folders)."""
    if sys.platform == 'linux':
        want = str(v / 'build' / 'FrgTests')
        return any(os.path.realpath(p) == want for p in glob.glob('/proc/[0-9]*/exe') if os.access(p, os.R_OK))
    r = subprocess.run(['powershell', '-NoProfile', '-Command',
                        "Get-CimInstance Win32_Process -Filter \"Name='FrgTests.exe'\" | ForEach-Object { $_.ExecutablePath }"],
                       capture_output=True, text=True, errors='replace')
    want = str(v / 'build' / 'FrgTests.exe').lower()
    return any(l.strip().lower() == want for l in r.stdout.splitlines())


runs = []
_test_engine = simulate.test_engine
def test_engine(v, *args):
    if args != ('144',): return _test_engine(v, *args)
    v = Path(v).resolve()
    out, err = tempfile.TemporaryFile(), tempfile.TemporaryFile()
    p = subprocess.Popen(['cmd', '/c', str(v / 'TestEngine.bat'), *args], cwd=v, stdout=out, stderr=err,
                         env=bat_env({'FRG_NO_RECORD': '1'}))
    # The first build compiles the whole engine, which takes minutes: the 60 s count from the moment the test program
    # is running, not from the start.
    t0, tests = time.time(), None
    while p.poll() is None:
        time.sleep(2)
        if tests is None and tests_running(v):
            tests = time.time()
        if (tests and time.time() - tests > 60) or time.time() - t0 > 3600:
            subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)
            p.wait()
            out.seek(0)
            runs.append(('HUNG: the tests still running 60 s after they started, ended' if tests else 'ended after an hour',
                         out.read().decode('utf-8', 'replace')))
            raise Hung()
    out.seek(0); err.seek(0)
    o, e = out.read().decode('utf-8', 'replace'), err.read().decode('utf-8', 'replace')
    runs.append((f'finished, exit {p.returncode}', o))
    return subprocess.CompletedProcess(p.args, p.returncode, o, e)
simulate.test_engine = test_engine

try:
    with contextlib.redirect_stdout(sys.stderr):      # simulate's own progress lines: not part of the result
        simulate.run(COURSE, 144, tmp / 'answer', tmp / 'out')
except Hung:
    pass
finally:
    for w in made: shutil.rmtree(w, ignore_errors=True)
    shutil.rmtree(tmp, ignore_errors=True)

steps = [0] + sorted(int(s) for s in simulate.split_answer(ANSWER / 'src' / 'PathTracing' / 'LowDiscrepancy.cpp')[1])
for k, (how, out) in zip(steps, runs):
    print(f'step {k}: TestEngine.bat 144 {how}')
    if 'ended' in how:
        print('  everything it printed:')
        for line in out.splitlines(): print('    ' + line)
