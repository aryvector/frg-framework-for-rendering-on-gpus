# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 98's mutations: each one change to the reference engine's Lesson 98 code; Test98FramePlan.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test98FramePlan) are compiled once, before the loop, at -O0 as before (the tests'
results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a mutation
recompiles only the piece it changed, then everything is linked and run, one mutation at a time. ONLY='name|name' runs
only those (with "unchanged"); DRYRUN=1 only counts the search strings (python3 /home/you/frgtools/mutcheck.py 98
does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); twenty-three are the earlier
edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only
by reading it", and the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
# ValidateFrame's last two checks, the pairs and then history, as one block of the reference, to swap them
PAIRS_AT = '    for (size_t x = 0; x < n; ++x)\n        for (size_t y = x + 1; y < n; ++y)'
HIST_AT = '    for (size_t x = 0; x < n; ++x)\n    {\n        if (!known[x] || !t[x].loadsPreviousContents) continue;'
HIST_END = 'what it held last frame is lost");\n    }\n'
_i = REF.index(PAIRS_AT); _h = REF.index(HIST_AT, _i); _e = REF.index(HIST_END, _h) + len(HIST_END)
SIDE = 'std::find(sideEffectPasses.begin(), sideEffectPasses.end(), uint32_t(i)) != sideEffectPasses.end()'
M = [
    # Step 7: LivePasses
    ('7 live: side effects ignored', '        bool isLive = std::find(sideEffectPasses.begin(), sideEffectPasses.end(), uint32_t(i)) != sideEffectPasses.end();', '        bool isLive = false;'),
    ('7 live: reads of read-writes ignored', '            if (u.access != Access::Write) needed.insert(u.resource);', '            if (u.access == Access::Read) needed.insert(u.resource);'),
    ('7 live: reads before writes', '        for (const ResourceUse& u : passes[i].uses)   // first what it overwrites: no longer needed from before it\n            if (u.access == Access::Write) needed.erase(u.resource);\n        for (const ResourceUse& u : passes[i].uses)   // then what it reads: needed from before it\n            if (u.access != Access::Write) needed.insert(u.resource);', '        for (const ResourceUse& u : passes[i].uses)\n            if (u.access != Access::Write) needed.insert(u.resource);\n        for (const ResourceUse& u : passes[i].uses)\n            if (u.access == Access::Write) needed.erase(u.resource);'),
    ('7 live: writes never dropped', '            if (u.access == Access::Write) needed.erase(u.resource);', '            if (false) needed.erase(u.resource);'),
    ('7 live: read-only pass live', '            if (u.access != Access::Read && needed.count(u.resource)) isLive = true;', '            if (needed.count(u.resource)) isLive = true;'),
    ('7 live: the set starts empty', 'std::set<uint32_t> needed(outputs.begin(), outputs.end());   // resources whose value is still needed', 'std::set<uint32_t> needed;'),
    ('7 live: first pass forward', 'for (size_t i = passes.size(); i-- > 0;)                     // from the last pass back', 'for (size_t i = 0; i < passes.size(); ++i)'),
    ('7 live: a side-effect pass\'s reads not put in', '        for (const ResourceUse& u : passes[i].uses)   // then what it reads: needed from before it\n', '        if (' + SIDE + ') continue;\n        for (const ResourceUse& u : passes[i].uses)   // then what it reads: needed from before it\n'),
    ('7 live: a pass not live changes the set', '        if (!isLive) continue;\n        live[i] = true;', '        live[i] = isLive;'),
    ('7 live: the order as walked, last first', '    std::vector<uint32_t> order;\n    for (uint32_t i = 0; i < passes.size(); ++i)\n        if (live[i]) order.push_back(i);', '    std::vector<uint32_t> order;\n    for (uint32_t i = uint32_t(passes.size()); i-- > 0;)\n        if (live[i]) order.push_back(i);'),
    # Step 8: PlanFrame
    ('8 plan: output to its last write', '        if (std::find(outputs.begin(), outputs.end(), r) != outputs.end()) t.lastPass = end;   // read after the frame', ''),
    ('8 plan: history ignored', '        if (std::find(history.begin(), history.end(), r) != history.end()) t.loadsPreviousContents = true;\n        plan.lifetimes[r] = t;', '        plan.lifetimes[r] = t;'),
    ('8 plan: unused given a slot', '        if (r >= lives.size() || !lives[r]) continue;\n        plan.used[r] = true;', '        if (r >= lives.size() || !lives[r]) { plan.slotOf[r] = 0u; continue; }\n        plan.used[r] = true;'),
    ('8 plan: total not copied', '    plan.totalBytes = aliases.totalBytes;', ''),
    ('8 plan: every pass in the order', '    plan.order = LivePasses(passes, outputs, sideEffectPasses);', '    for (uint32_t i = 0; i < passes.size(); ++i) plan.order.push_back(i);'),
    ('8 plan: lengths from the lifetimes', '    const size_t n = bytes.size();\n    plan.used.assign(n, false);', '    const size_t n = lives.size();\n    plan.used.assign(n, false);'),
    ('8 plan: pass numbers for positions', '        TargetLifetime t{lives[r]->first, lives[r]->last, bytes[r], false};', '        TargetLifetime t{plan.order[lives[r]->first], plan.order[lives[r]->last], bytes[r], false};'),
    ('8 plan: bytes left 0', '        TargetLifetime t{lives[r]->first, lives[r]->last, bytes[r], false};', '        TargetLifetime t{lives[r]->first, lives[r]->last, 0u, false};'),
    # Step 9: ValidateFrame
    ('9 check: lengths', '    if (plan.slotOf.size() != plan.used.size())\n        problems.push_back', '    if (false)\n        problems.push_back'),
    ('9 check: lifetimes length', '    if (plan.lifetimes.size() != plan.used.size())\n        problems.push_back', '    if (false)\n        problems.push_back'),
    ('9 check: a pass past the frame', '        if (p >= passes.size())\n            problems.push_back', '        if (false)\n            problems.push_back'),
    ('9 check: a slot past the plan', '        if (s >= plan.slotBytes.size())\n            problems.push_back', '        if (false)\n            problems.push_back'),
    ('9 check: a slot too small', '        else if (plan.slotBytes[s] < plan.lifetimes[r].bytes)', '        else if (false)'),
    ('9 check: history against later only', '        for (size_t y = 0; y < n; ++y)\n            if (y != x && known[y]', '        for (size_t y = x + 1; y < n; ++y)\n            if (y != x && known[y]'),
    ('9 check: writes before reads', '        for (const ResourceUse& u : passes[p].uses)\n            if (u.access != Access::Write && !written.count(u.resource))\n                problems.push_back("pass \'" + passes[p].name + "\' reads resource " + std::to_string(u.resource) +\n                                   ", which no live pass before it writes");\n        for (const ResourceUse& u : passes[p].uses)\n            if (u.access != Access::Read) written.insert(u.resource);', '        for (const ResourceUse& u : passes[p].uses)\n            if (u.access != Access::Read) written.insert(u.resource);\n        for (const ResourceUse& u : passes[p].uses)\n            if (u.access != Access::Write && !written.count(u.resource))\n                problems.push_back("pass \'" + passes[p].name + "\' reads resource " + std::to_string(u.resource) +\n                                   ", which no live pass before it writes");'),
    ('9 check: unwritten read', '            if (u.access != Access::Write && !written.count(u.resource))', '            if (false)'),
    ('9 check: history not written', '    std::set<uint32_t> written(history.begin(), history.end());   // history was written last frame', '    std::set<uint32_t> written;'),
    ('9 check: output', '        if (!written.count(o))', '        if (false)'),
    ('9 check: output not to end', '        if (std::find(outputs.begin(), outputs.end(), uint32_t(r)) != outputs.end()) t[r].lastPass = end;', ''),
    ('9 check: the plan\'s lives', '        t[r] = TargetLifetime{lives[r]->first, lives[r]->last, 0u, false};\n        if (std::find(outputs.begin(), outputs.end(), uint32_t(r)) != outputs.end()) t[r].lastPass = end;\n        if (std::find(history.begin(), history.end(), uint32_t(r)) != history.end()) t[r].loadsPreviousContents = true;', '        t[r] = plan.lifetimes[r];'),
    ('9 check: overlap off by one', '            if (from <= to)\n                problems.push_back("resources "', '            if (from < to)\n                problems.push_back("resources "'),
    ('9 check: history sharing', '                problems.push_back("history resource " + std::to_string(x) + " shares slot " + std::to_string(plan.slotOf[x]) +', '                if (false) problems.push_back("history resource " + std::to_string(x) + " shares slot " + std::to_string(plan.slotOf[x]) +'),
    ('9 check: on past a wrong shape', '    if (!problems.empty()) return problems;\n    // Each used resource in a slot', '    // Each used resource in a slot'),
    ('9 check: stops at the first kind of problem', HIST_AT, '    if (!problems.empty()) return problems;\n' + HIST_AT),
    ('9 check: the pass named by its position', 'passes[plan.order[from]].name', 'passes[from].name'),
    ('9 check: history lines before pairs', REF[_i:_e], REF[_h:_e] + REF[_i:_h]),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test98FramePlan'):
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=V)      # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=V, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
