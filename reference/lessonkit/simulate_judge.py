"""The simulation of a testing lesson: the learner's MyTests.cpp after each step, judged as JudgeTests would judge it.

    python3 simulate_judge.py COURSE N ANSWER_MYTESTS OUT

ANSWER_MYTESTS is the reference MyTests.cpp, its code in //@@ step K ... //@@ end regions. At step K the file holds
every region of step K or before; a later region is the shipped file's test of the same title (the empty body), or,
for a helper, nothing. Each step's judge output is OUT/step-K.txt (step-0.txt: MyTests.cpp as shipped), and
OUT/summary.json holds, per step, the "checks": one per test (correct in every world: passing, skipping where it
should) and one per planted bug (caught); passing counts them, ok lists them by test title or "bug NN".
passing and total count the planted bugs caught; problems counts the judge's objections on the correct code.
OUT/chunks.json: each step's code, for "Compare with mine"; OUT/final.txt: the finished file's judge output.
"""
import json, re, shutil, subprocess, sys, tempfile
from pathlib import Path

# Windows (from 3 December 2026): the course's JudgeTests.bat, run as the learner runs it (wintools.bat_env).
sys.path.insert(0, '/home/you/frgtools')
from wintools import bat_env

course, n, answer, out = Path(sys.argv[1]), int(sys.argv[2]), Path(sys.argv[3]), Path(sys.argv[4])
H = Path(__file__).resolve().parent.parent
lesson = next((course / 'testing').glob(f'{n:02d}-*'))
shipped = (course / 'originals' / 'testing' / lesson.name / 'MyTests.cpp').read_text()   # the course's; yours: testing/
text = answer.read_text()
regions = [(int(m.group(1)), m.group(2)) for m in re.finditer(r'//@@ step (\d+)\n(.*?)//@@ end\n', text, re.S)]
steps = sorted({k for k, _ in regions})

def shipped_test(code):
    m = re.match(r'FRG_TEST\("([^"]+)"', code)
    if not m: return ''
    t = re.search(r'FRG_TEST\("' + re.escape(m.group(1)) + r'".*?\n\}\n', shipped, re.S)
    if not t: sys.exit(f'the shipped MyTests.cpp has no test "{m.group(1)}"')
    return t.group(0)

def file_at(step):
    return re.sub(r'//@@ step (\d+)\n(.*?)//@@ end\n', lambda m: m.group(2) if int(m.group(1)) <= step else shipped_test(m.group(2)),
                  text, flags=re.S)

def parse(judge):
    tests, cur, bugs = {}, None, {}
    for l in judge.splitlines():
        m = re.match(r'^  (ok|FAILED|skipped|CRASHED|waiting) +(\S.*)$', l)
        if m:
            cur = m.group(2).strip(); tests.setdefault(cur, True); continue
        if cur and re.match(r'^ {12}-> ', l): tests[cur] = False; continue
        m = re.match(r'^  bug (\w+)(, caught|: NOT CAUGHT)', l)
        if m: bugs[m.group(1)] = m.group(2) == ', caught'
        if not l.strip(): cur = None
    return tests, bugs

W = Path(tempfile.mkdtemp())
shutil.copytree(course, W / 'course')
for f in (H / 'engine_reference' / 'include').rglob('*.hpp'): shutil.copy(f, W / 'course' / 'frg' / 'include' / f.relative_to(H / 'engine_reference' / 'include'))
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
env = bat_env({'FRG_PROGRESS_DIR': str(W / 'progress')})
wl = W / 'course' / lesson.relative_to(course)
out.mkdir(parents=True, exist_ok=True)
summary, chunks = {}, {}
for step in [0] + steps:
    (wl / 'MyTests.cpp').write_text(shipped if step == 0 else file_at(step))
    r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), str(n)], cwd=W / 'course', capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=env)
    judge = r.stdout + r.stderr
    (out / f'step-{step}.txt').write_text(judge)
    tests, bugs = parse(judge)
    ok = [t for t, good in tests.items() if good] + [f'bug {b}' for b, c in bugs.items() if c]
    caught = sum(1 for c in bugs.values() if c)
    problems = len(re.findall(r'^ {12}-> ', judge, re.M)) + len(re.findall(r'has no test named', judge))
    summary[str(step)] = {'passing': caught, 'total': len(bugs), 'problems': problems, 'ok': ok, 'exit': r.returncode}
    if step: chunks[str(step)] = {'MyTests.cpp': ''.join(code for k, code in regions if k == step)}
    print(f'  step {step:2d}: {caught} of {len(bugs)} bugs caught, {problems} problems; judge exit {r.returncode}')
summary['final'] = summary[str(steps[-1])]
(out / 'final.txt').write_text((out / f'step-{steps[-1]}.txt').read_text())
(out / 'summary.json').write_text(json.dumps(summary, indent=1))
(out / 'chunks.json').write_text(json.dumps(chunks, indent=1))
shutil.rmtree(W)
