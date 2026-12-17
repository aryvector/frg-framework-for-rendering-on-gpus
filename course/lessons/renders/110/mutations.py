# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 110's mutations: each one change to the reference engine's Lesson 110 code (refimpl.cpp), a mistake against
one rule of Steps 7 to 9. Test110CommandTally.cpp must catch every one.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3. No test of this
lesson needs a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 110 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation itself
is wrong), NO COUNT (no summary line: nothing to count).
Every rule of the page's Steps 7 to 9 has at least one mutation below; the comments above the last four say when and
why they were added."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('tally: commands not counted', '        ++t.commands;\n        switch (c.op)', '        switch (c.op)'),
    ('tally: push calls not bytes', '            case CmdOp::PushConstants: t.pushConstantBytes += c.arg; break;   // bytes, not calls', '            case CmdOp::PushConstants: ++t.pushConstantBytes; break;   // bytes, not calls'),
    ('tally: indirect by draws', '            case CmdOp::DrawIndirect: ++t.indirectDraws; break;               // calls; arg is the draws in each', '            case CmdOp::DrawIndirect: t.indirectDraws += c.arg; break;               // calls; arg is the draws in each'),
    ('tally: sets as pipelines', '            case CmdOp::BindDescriptors: ++t.descriptorBinds; break;', '            case CmdOp::BindDescriptors: ++t.pipelineBinds; break;'),
    ('tally: dispatch lost', '            case CmdOp::Dispatch: ++t.dispatches; break;', '            case CmdOp::Dispatch: break;'),
    ('cpu: binds every object', '        if (!anyBound || o.material != bound)', '        if (true)'),
    ('cpu: first never bound', '        if (!anyBound || o.material != bound)', '        if (anyBound && o.material != bound)'),
    ('cpu: no set bind', '            cmds.push_back({CmdOp::BindDescriptors, o.material});\n            bound = o.material;', '            bound = o.material;'),
    ('cpu: push not given bytes', '        cmds.push_back({CmdOp::PushConstants, pushBytes});', '        cmds.push_back({CmdOp::PushConstants, 64u});'),
    ('cpu: no draw', '        cmds.push_back({CmdOp::Draw, 1u});\n    }\n    return cmds;', '    }\n    return cmds;'),
    ('sort: unstable', '    std::stable_sort(objects.begin(), objects.end(), [](const ObjectDraw& a, const ObjectDraw& b) {', '    std::sort(objects.begin(), objects.end(), [](const ObjectDraw& a, const ObjectDraw& b) {'),
    ('sort: mesh first', '        return a.material != b.material ? a.material < b.material : a.mesh < b.mesh;', '        return a.mesh != b.mesh ? a.mesh < b.mesh : a.material < b.material;'),
    ('sort: material only', '        return a.material != b.material ? a.material < b.material : a.mesh < b.mesh;', '        return a.material < b.material;'),
    ('gpu: no culling set', '{CmdOp::BindPipeline, UINT32_MAX}, {CmdOp::BindDescriptors, UINT32_MAX}, {CmdOp::Dispatch, 1u}};', '{CmdOp::BindPipeline, UINT32_MAX}, {CmdOp::Dispatch, 1u}};'),
    ('gpu: culling arg 0', '{CmdOp::BindPipeline, UINT32_MAX}, {CmdOp::BindDescriptors, UINT32_MAX}, {CmdOp::Dispatch, 1u}};', '{CmdOp::BindPipeline, 0u}, {CmdOp::BindDescriptors, 0u}, {CmdOp::Dispatch, 1u}};'),
    ('gpu: draws per mesh', '        cmds.push_back({CmdOp::DrawIndirect, meshCount});', '        for (uint32_t k = 0; k < meshCount; ++k) cmds.push_back({CmdOp::DrawIndirect, 1u});'),
    ('gpu: no material set', '        cmds.push_back({CmdOp::BindDescriptors, m});\n        cmds.push_back({CmdOp::DrawIndirect', '        cmds.push_back({CmdOp::DrawIndirect'),
    ('cpu: draw of 0 instances', "        cmds.push_back({CmdOp::Draw, 1u});\n    }\n    return cmds;", "        cmds.push_back({CmdOp::Draw, 0u});\n    }\n    return cmds;"),
    ('cpu: pipeline of the mesh', '            cmds.push_back({CmdOp::BindPipeline, o.material});', '            cmds.push_back({CmdOp::BindPipeline, o.mesh});'),
    ('cpu: set of the object', '            cmds.push_back({CmdOp::BindDescriptors, o.material});', '            cmds.push_back({CmdOp::BindDescriptors, o.object});'),
    ('cpu: draw before push', "        cmds.push_back({CmdOp::PushConstants, pushBytes});\n        cmds.push_back({CmdOp::Draw, 1u});", "        cmds.push_back({CmdOp::Draw, 1u});\n        cmds.push_back({CmdOp::PushConstants, pushBytes});"),
    ('sort: returns nothing', '        return a.material != b.material ? a.material < b.material : a.mesh < b.mesh;\n    });\n    return objects;', '        return a.material != b.material ? a.material < b.material : a.mesh < b.mesh;\n    });\n    return {};'),
    # added for the FRG edition (13 November 2026): the trap Step 8's first rule names, a bound that starts at 0 with no flag
    ('cpu: bound starts at 0, no flag', '        if (!anyBound || o.material != bound)', '        if (o.material != bound)'),
    # added after the independent review (22 November 2026): the two fields of Step 7's second rule that had no mutation
    ('tally: draws lost', '            case CmdOp::Draw: ++t.draws; break;', '            case CmdOp::Draw: break;'),
    ('tally: pipeline binds lost', '            case CmdOp::BindPipeline: ++t.pipelineBinds; break;', '            case CmdOp::BindPipeline: break;'),
    # added 17 December 2026: Step 7's By hand, a switch with no case for one of the six kinds (cl says nothing at /W3)
    ('tally: no case for DrawIndirect', '            case CmdOp::DrawIndirect: ++t.indirectDraws; break;               // calls; arg is the draws in each\n', ''),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut110-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
KEEP = Path(os.environ['KEEP']) if os.environ.get('KEEP') else None
if KEEP: KEEP.mkdir(parents=True, exist_ok=True)
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '110'], cwd=W / 'frg', stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, errors='replace', env=env)
    stopped = False
    try:
        out, _ = p.communicate(timeout=LIMIT)
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)   # the run and every process it started
        stopped = True
        out, _ = p.communicate()
    lines = out.splitlines()
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]], lines
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'no summary')
    if passing == 'no summary' and any('they crashed' in l for l in lines):   # the whole run died: TestEngine.bat says so
        return 'CAUGHT', 'the run crashed, no summary', failed, lines
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if set(failed) - BASE else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


BASE = {x for x in os.environ.get('BASE', '').split('|') if x}   # the unchanged run's failures
ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, a, b) for i, (name, a, b) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    BASE = set(f)
    print(f'{"unchanged":40s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:40s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
