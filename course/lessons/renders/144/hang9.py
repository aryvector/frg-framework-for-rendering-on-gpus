# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 144: the hang of Step 9's rule, measured in Step 9's own state: what `./TestEngine.sh 144` prints when
SobolDimension1's loop never shifts i.
    python3 hang9.py COURSE > hang9.out
The learner's state as lessonkit/simulate.py builds it (lessons 1 to 143 from the reference, this lesson's answer up to
Step 9, so IsStratified, OwenScramble and ScrambledSobol still missing: TestEngine links stand-ins and runs every test
in a child of its own, --frg-isolate), with Step 9's loop changed to leave `i >>= 1u` out. A TestEngine run whose test
program is still running 60 s after it started is killed (its whole process group), and what it had printed is shown."""
import contextlib, os, signal, shutil, subprocess, sys, tempfile, time
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import simulate

COURSE = sys.argv[1]
ANSWER = Path(__file__).resolve().parents[1] / 'answer'
GOOD = '    for (; i != 0u; i >>= 1u, v ^= v >> 1u)'
BAD = '    for (; i != 0u; v ^= v >> 1u)'

tmp = Path(tempfile.mkdtemp(prefix='hang9-'))
shutil.copytree(ANSWER, tmp / 'answer')
src = tmp / 'answer' / 'src' / 'PathTracing' / 'LowDiscrepancy.cpp'
text = src.read_text()
assert text.count(GOOD) == 1, 'the answer no longer has the loop this script changes'
src.write_text(text.replace(GOOD, BAD))

made = []
_workdir = simulate.workdir
simulate.workdir = lambda course: made.append(_workdir(course)) or made[-1]


class Hung(Exception):
    pass


runs = []
_sh = simulate.sh
def sh(cmd, cwd, env=None, check=False):
    if 'TestEngine.sh' not in cmd: return _sh(cmd, cwd, env, check)
    log = tempfile.TemporaryFile('w+')
    p = subprocess.Popen(cmd, cwd=cwd, shell=True, stdout=log, stderr=subprocess.DEVNULL, text=True,
                         env={**os.environ, **(env or {})}, start_new_session=True)
    # The first build compiles the whole engine, which takes minutes here: the 60 s count from the moment the test
    # program (build/FrgTests) is running in the run's session, not from the start.
    t0, tests = time.time(), None
    while p.poll() is None:
        time.sleep(2)
        if tests is None and subprocess.run(['pgrep', '-s', str(p.pid), '-f', r'^\./build/FrgTests'], capture_output=True).returncode == 0:
            tests = time.time()
        if (tests and time.time() - tests > 60) or time.time() - t0 > 3600:
            os.killpg(p.pid, signal.SIGKILL)
            p.wait()
            log.seek(0)
            runs.append(('HUNG: the tests still running 60 s after they started, killed' if tests else 'killed after an hour', log.read()))
            raise Hung()
    log.seek(0); out = log.read()
    runs.append((f'finished, exit {p.returncode}', out))
    return subprocess.CompletedProcess(cmd, p.returncode, out, '')
simulate.sh = sh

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
    print(f'step {k}: ./TestEngine.sh 144 {how}')
    if 'killed' in how:
        print('  everything it printed:')
        for line in out.splitlines(): print('    ' + line)
