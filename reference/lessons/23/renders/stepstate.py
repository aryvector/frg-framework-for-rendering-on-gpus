"""Lesson 23, Step 13: the mistake of the first By-hand question measured where a learner makes it, with Steps 14 and
15's functions still missing, so that TestEngine.bat 23 runs each test in a process of its own (--frg-isolate) and
lists what is left to write. The answer up to Step 13, with BresenhamLine's loop drawing `to` too (`k <= steps`).
    python stepstate.py <course folder> > lastdrawn.out
(maintainer's: reads the bundle's answer and its simulate.py, which builds a step's state as lessons/23/sim does; does
not ship.) TestEngine.bat 23 is run twice; printed: each run from the line that starts the tests to the list of
functions still to write.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`."""
import contextlib, json, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

COURSE = sys.argv[1]
B = Path(REF_DIR); L = B / 'lessons' / '23'
sys.path.insert(0, str(B / 'lessonkit')); import simulate
STEP, FILE = 13, 'src/Rasterizer/LinesAndPoints.cpp'
OLD, NEW = 'for (int64_t k = 0; k < steps; ++k)', 'for (int64_t k = 0; k <= steps; ++k)'
T = Path(tempfile.mkdtemp(prefix='stepstate23-'))
shutil.copytree(L / 'answer', T / 'answer')
f = T / 'answer' / FILE; s = f.read_text(encoding='utf-8'); assert s.count(OLD) == 1; f.write_text(s.replace(OLD, NEW), encoding='utf-8')


class Reached(Exception): pass

calls = []
def at_step(v, *args):
    """simulate.run places the answer step by step and runs TestEngine after each; only the step asked for runs."""
    steps = [0] + sorted(int(k) for k in json.loads((T / 'out' / 'chunks.json').read_text()))
    k = steps[len(calls)]; calls.append(k)
    if k < STEP: return subprocess.CompletedProcess([], 0, '', '')
    raise Reached(Path(v))
simulate.test_engine = at_step
try:
    with contextlib.redirect_stdout(sys.stderr):      # simulate's own progress lines are not this run's output
        simulate.run(COURSE, '23', str(T / 'answer'), str(T / 'out'))
    sys.exit('the step was never reached')
except Reached as e:
    v = e.args[0]

print(f'== Step {STEP}\'s state (the answer up to Step {STEP}; later functions missing), with: {NEW}', flush=True)
v = v.resolve()
for i in (1, 2):
    r = subprocess.run(['cmd', '/c', str(v / 'TestEngine.bat'), '23'], cwd=v, capture_output=True, text=True,
                       errors='replace', env=simulate.bat_env({'FRG_NO_RECORD': '1'}))
    print(f'== TestEngine.bat 23, run {i}: exit code {r.returncode}')
    out = r.stdout.splitlines()
    first = next(i for i, l in enumerate(out) if l.startswith('Lesson 23'))
    last = next(i for i, l in enumerate(out) if l.startswith('Not implemented yet'))
    print('\n'.join(out[first:last + 1]), flush=True)
shutil.rmtree(v.parent, ignore_errors=True)
shutil.rmtree(T, ignore_errors=True)
