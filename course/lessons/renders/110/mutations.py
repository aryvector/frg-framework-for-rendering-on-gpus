# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 110's mutations: each one change to the reference engine's Lesson 110 code; Test110CommandTally.cpp must catch
every one.
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test110CommandTally) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 110 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died and took the tests after it with it; MISSED
when nothing failed; BUILD FAILED when it does not compile. Every rule of the page's Steps 7 to 9 has at least one
mutation below; the last three were added later (the comments above them say when and why)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
]
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test110CommandTally'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', []
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    if p.startswith('TIMED OUT'): return p
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    v = verdict(p, f)
    shown = p.split(".")[0] if v in ('CAUGHT', 'MISSED', 'CRASHED') else ''
    print(f'{name:40s} {v} {shown}  {f}', flush=True)
shutil.rmtree(W)
