#!/usr/bin/env python3
"""checkstage.py SCRATCH KIT LESSON...: simulate.py run()'s check stage only, for each lesson: the reference made from the
function table (WRITTEN_IN applied), pruned, the "earlier-lesson functions that call later ones" and "no definition
found" checks, the answer's own functions removed and pruned again. It stops at the first TestEngine run (the ~10
minutes of steps). Prints per lesson: PASS, or FAIL and simulate's message; exit 1 if any lesson fails. KIT is the
lessonkit folder whose simulate.py is checked (a scratch copy, or reference/lessonkit itself to check the shipped
tool). PB_LESSONS=root checks the answers under a scratch lessons root.
Each call makes a new SCRATCH/run-<time>-*/ (never an earlier run's): check/NN is run()'s output, tmp/ its frgsim-*
copies, moved to work/scratch/trash/checkstage/ after each lesson. SCRATCH may not be in the course or the bundle.
Before the first lesson, a KIT/cache/every.tsv not built from the course's frg/tests and frg/include as they are now
(simulate.every_stale: the hash in every.tsv.sha1) is rebuilt with simulate.every() (~3.5 min, one line says so); a
missing one is not (FX-D; hash: FX-E, 6 December).

Self-check: python3 checkstage.py --selftest SCRATCH KIT  runs Lesson 27 for real (~25 s) and requires PASS, reached
from inside run(). Then it runs 27 again with KIT's cache pointed at a missing folder (run() reads the table only
through simulate.CACHE, so that is KIT without cache/) and requires the "called from every()" FAIL: the guard's own
bite. It fails for a kit with no cache/every.tsv, a kit whose run() calls TestEngine through another name, a kit with
WRITTEN_IN = {}, and this tool with the run()-origin check removed (TF, 6 December). Last, a copy of KIT's cache whose
every.tsv.sha1 names other inputs must be rebuilt (the line above) and 27 must PASS after it (~4 min more; TR2 G6)."""
import os, shutil, sys, tempfile, time
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

sys.dont_write_bytecode = True                  # no __pycache__ in KIT (the bundle's lessonkit), with or without env.sh
COURSE = COURSE_DIR
TRASH = Path(f'{SCRATCH_DIR}/trash/checkstage')
selftest = sys.argv[1:2] == ['--selftest']
args = sys.argv[2:] if selftest else sys.argv[1:]
if len(args) < (2 if selftest else 3): raise SystemExit(__doc__)
scratch, kit, lessons = Path(args[0]).resolve(), Path(args[1]).resolve(), ['27'] if selftest else args[2:]
for p in (COURSE, REF_DIR):
    if scratch.is_relative_to(Path(p).resolve()): raise SystemExit(f'SCRATCH {scratch} is inside {p}')
sys.path.insert(0, str(kit))
import simulate
if Path(simulate.__file__).resolve().parent != kit: raise SystemExit(f'imported {simulate.__file__}, not KIT\'s simulate.py')

simulate.REF = Path(f'{REF_DIR}/engine_reference')      # the bundle's reference, also for a scratch kit
# The hook replaces the name test_engine only: a run() that reaches TestEngine another way would start the 10-minute run.
te = simulate.test_engine
aliases = [k for k, x in vars(simulate).items() if x is te and k != 'test_engine']
if aliases or 'test_engine' not in simulate.run.__code__.co_names:
    raise SystemExit(f"KIT's run() does not call test_engine by that name (other names for it: {aliases})")


class Reached(Exception):
    """The check stage is over: run() asked for its first TestEngine run."""


def stop(v, *args):
    caller = sys._getframe(1).f_code
    if caller is not simulate.run.__code__:     # every() calls it when KIT has no cache/every.tsv: not the check stage
        raise SystemExit(f'TestEngine called from {caller.co_name}(), not run() (no cache/every.tsv in KIT?)')
    raise Reached()


scratch.mkdir(parents=True, exist_ok=True)
out = Path(tempfile.mkdtemp(prefix=time.strftime('run-%Y%m%d-%H%M%S-'), dir=scratch))
tmp = out / 'tmp'
tmp.mkdir()
tempfile.tempdir = str(tmp)
TRASH.mkdir(parents=True, exist_ok=True)
trash = Path(tempfile.mkdtemp(prefix=out.name + '-', dir=TRASH))
print(f'output: {out}  temp folders moved to: {trash}', flush=True)
root = os.environ.get('PB_LESSONS', f'{REF_DIR}/lessons')


def refresh():
    """run() rebuilds a stale table through every(), which stop() refuses: rebuild it here first, as `simulate.py every`
    does (simulate writes it via tmp + os.replace, so two runs at once are safe). A missing table stays missing: a FAIL
    (TF-B). True when it rebuilt."""
    table = simulate.CACHE / 'every.tsv'
    if not (table.exists() and simulate.every_stale(COURSE)): return False
    print(f'{table} was not built from {COURSE}/frg/tests and include as they are now (every.tsv.sha1): rebuilding it '
          f'(simulate.every, ~3.5 min)', flush=True)
    hook, simulate.test_engine = simulate.test_engine, te
    try: simulate.every(COURSE)
    finally: simulate.test_engine = hook
    return True


refresh()
simulate.test_engine = stop


def check(n, name):
    """One lesson's check stage, output in check/<name>; prints and returns the verdict."""
    t = time.time()
    try:
        simulate.run(COURSE, n, f'{root}/{n}/answer', out / 'check' / name)
        verdict = 'FAIL run() finished without a TestEngine run'
    except Reached:
        verdict = 'PASS'
    except SystemExit as e:
        verdict = f'FAIL {str(e).strip()}'
    finally:
        for d in list(tmp.iterdir()):
            shutil.move(str(d), str(Path(tempfile.mkdtemp(prefix=f'{name}-', dir=trash)) / d.name))
    print(f'{name}\t{round(time.time() - t)}s\t{verdict}', flush=True)
    return verdict


if selftest:
    if check('27', '27') != 'PASS': raise SystemExit('selftest FAILED: Lesson 27 must PASS')
    simulate.CACHE = out / 'no-cache'           # KIT without cache/: run() calls every(), which must not count as reached
    if 'called from every()' not in check('27', '27-nocache'):
        raise SystemExit('selftest FAILED: Lesson 27 with no cache/every.tsv must FAIL "called from every()"')
    # TR2 G6: a stale table (fresh date, hash of other inputs) is rebuilt before the check, which then PASSes
    simulate.CACHE = out / 'stale-cache'; simulate.CACHE.mkdir()
    shutil.copy(kit / 'cache' / 'every.tsv', simulate.CACHE)                # copied now: a date says nothing
    shutil.copy2(kit / 'cache' / 'fullref.syms', simulate.CACHE)
    (simulate.CACHE / 'every.tsv.sha1').write_text('0' * 40 + ' ' + '0' * 40 + '\n')
    if not refresh() or simulate.every_stale(COURSE):
        raise SystemExit('selftest FAILED: a table with another hash must be rebuilt, and be fresh after')
    if check('27', '27-stale') != 'PASS': raise SystemExit('selftest FAILED: Lesson 27 after the rebuild must PASS')
    print('selftest ok')
    sys.exit(0)
sys.exit(1 if sum(check(n, n) != 'PASS' for n in lessons) else 0)
