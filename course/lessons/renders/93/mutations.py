# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 93's mutations: each one change to the reference engine's Lesson 93 code; Test93DrawGeneration.cpp must catch every
one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test93DrawGeneration: 4 + 15 = 19 tests) are compiled once, before the loop, at -O0 as
before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces,
so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
A name with "sanitize" in it is built as TestEngine's sanitize mode builds (AddressSanitizer and UBSan, on the reference
engine's pieces and at the link): such a mutation reads past the end of a vector, which the sanitizer stops on where it happens.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of the last run; python3 /home/you/frgtools/mutcheck.py 93 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails (or the sanitizer stops the run); MISSED when nothing failed; CRASHED when nothing
failed but the run died (no "passing" line); BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-seven are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says
"checked only by reading it" (or, for the two normal-run copies of the sanitize mutations, that only sanitize mode stops
on them), and the run shows that the tests pass. Of those two, Step 8's passes; Step 10's, measured 21 November, is
caught in a normal run too: what lies past the list is counted as the GPU's objects, and the test gets lines it did not
expect (ONLY='10 compare: past not checked, normal run' KEEP=keep10.out shows them)."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('8 generate: no mesh check', '        if (object >= meshOfObject.size() || meshOfObject[object] >= meshes.size()) return {};', '        (void)object;'),
    ('8 generate: object id unchecked, sanitize', '        if (object >= meshOfObject.size() || meshOfObject[object] >= meshes.size()) return {};', '        if (meshOfObject[object] >= meshes.size()) return {};'),
    ('8 generate: inclusive', '        first[m] = total;   // before adding this mesh\'s own count\n        total += count[m];', '        total += count[m];\n        first[m] = total;'),
    ('8 generate: firstInstance 0', '        draws.commands.push_back({meshes[m].vertexCount, count[m], meshes[m].firstVertex, first[m]});', '        draws.commands.push_back({meshes[m].vertexCount, count[m], meshes[m].firstVertex, 0u});'),
    ('8 generate: compact ignored', '        if (mode == EmptyMeshes::Compact && count[m] == 0u) continue;', ''),
    ('8 generate: compact always', '        if (mode == EmptyMeshes::Compact && count[m] == 0u) continue;', '        if (count[m] == 0u) continue;'),
    ('8 generate: cursor not moved', '    for (const uint32_t object : visibleObjects) draws.instances[cursor[meshOfObject[object]]++] = object;', '    for (const uint32_t object : visibleObjects) draws.instances[cursor[meshOfObject[object]]] = object;'),
    ('8 generate: placed in order of visibility', '    for (const uint32_t object : visibleObjects) draws.instances[cursor[meshOfObject[object]]++] = object;', '    draws.instances = visibleObjects;'),
    ('9 validate: vertex range', '        if (mesh == meshes.size())\n        {', '        if (false)\n        {'),
    ('9 validate: firstVertex only', '            if (meshes[m].firstVertex == cmd.firstVertex && meshes[m].vertexCount == cmd.vertexCount) mesh = m;', '            if (meshes[m].firstVertex == cmd.firstVertex) mesh = m;'),
    ('9 validate: owner overwritten', '"\'s range and command " + std::to_string(c) + "\'s");\n            else\n', '"\'s range and command " + std::to_string(c) + "\'s");\n'),
    ('9 validate: past the list', '        if (end > draws.instances.size())\n        {\n            problems.push_back(name + ": " + Slots(', '        if (false)\n        {\n            problems.push_back(name + ": " + Slots('),
    ('9 validate: overlap', '            if (owner[s] >= 0)\n                problems.push_back(slot + ": in command "', '            if (false)\n                problems.push_back(slot + ": in command "'),
    ('9 validate: object past', '            if (object >= meshOfObject.size())\n                problems.push_back(slot + ": object "', '            if (false)\n                problems.push_back(slot + ": object "'),
    ('9 validate: wrong mesh', '            else if (meshOfObject[object] != mesh)', '            else if (false)'),
    ('9 validate: gaps each', '        problems.push_back(Slots("instance", s, e) + ": in no command\'s range");\n        s = e;', '        problems.push_back(Slots("instance", s, e) + ": in no command\'s range");'),
    ('9 validate: gaps none', '        problems.push_back(Slots("instance", s, e) + ": in no command\'s range");\n        s = e;', '        s = e;'),
    ('9 validate: not visible', '        if (!visible && extra > 0) problems.push_back(name + ": in the list, not visible");', '        if (false) {}'),
    ('9 validate: lost', '        else if (visible && extra < 0) problems.push_back(name + ": visible, not in the list");', ''),
    ('9 validate: twice', '        else if (visible && extra > 0) problems.push_back(name + ": in the list " + std::to_string(extra + 1) + " times");', ''),
    ('10 compare: number', '    if (expected.commands.size() != actual.commands.size())\n        problems.push_back(', '    if (false)\n        problems.push_back('),
    ('10 compare: fields', '            if (values.first != values.second)\n            {', '            if (false)\n            {'),
    ('10 compare: differing range read', '        if (!same) continue;   // already reported: its objects would say the same again, or add nothing', ''),
    ('10 compare: past not checked, sanitize', '        if (!inside) continue;', ''),
    ('10 compare: once per object', '            for (int64_t k = 0; k < (extra < 0 ? -extra : extra); ++k)', '            for (int64_t k = 0; k < (extra != 0 ? 1 : 0); ++k)'),
    ('10 compare: element by element', '            ++times[actual.instances[s]];\n            --times[expected.instances[s]];', '            if (actual.instances[s] != expected.instances[s]) { ++times[actual.instances[s]]; --times[expected.instances[s]]; ++times[~0u]; }'),
    ('10 compare: one set for all', '        for (uint64_t s = e.firstInstance; s < end; ++s)\n        {\n            ++times[actual.instances[s]];', '        for (uint64_t s = 0; s < std::min(actual.instances.size(), expected.instances.size()) && c == 0u; ++s)\n        {\n            ++times[actual.instances[s]];'),
    # FRG edition (13 November): one for each rule that had none, and the two sanitize mutations built normally
    ('8 generate: nothing visible, nothing made', '    for (const uint32_t object : visibleObjects)   // every visible object must have a mesh, before anything is counted', '    if (visibleObjects.empty()) return {};\n    for (const uint32_t object : visibleObjects)'),
    ('8 generate: room for every object', '    draws.instances.assign(total, 0u);', '    draws.instances.assign(meshOfObject.size(), 0u);'),
    ('8 generate: object id unchecked, normal run (passes)', '        if (object >= meshOfObject.size() || meshOfObject[object] >= meshes.size()) return {};', '        if (meshOfObject[object] >= meshes.size()) return {};'),
    ('9 validate: lines sorted', '        else if (visible && extra > 0) problems.push_back(name + ": in the list " + std::to_string(extra + 1) + " times");\n    }\n    return problems;', '        else if (visible && extra > 0) problems.push_back(name + ": in the list " + std::to_string(extra + 1) + " times");\n    }\n    std::sort(problems.begin(), problems.end());\n    return problems;'),
    ('9 validate: end in 32 bits (passes)', '        const uint64_t begin = cmd.firstInstance, end = uint64_t(cmd.firstInstance) + cmd.instanceCount;', '        const uint64_t begin = cmd.firstInstance, end = uint32_t(cmd.firstInstance + cmd.instanceCount);'),
    ('9 validate: end at the list\'s end refused', '        if (end > draws.instances.size())\n        {\n            problems.push_back(name + ": " + Slots(', '        if (end >= draws.instances.size())\n        {\n            problems.push_back(name + ": " + Slots('),
    ('10 compare: lines sorted', ' : " in the reference\'s range, not the GPU\'s"));\n    }\n    return problems;', ' : " in the reference\'s range, not the GPU\'s"));\n    }\n    std::sort(problems.begin(), problems.end());\n    return problems;'),
    ('10 compare: lists\' lengths compared', '    const size_t both = std::min(expected.commands.size(), actual.commands.size());', '    if (expected.instances.size() != actual.instances.size()) problems.push_back("the lists differ in length");\n    const size_t both = std::min(expected.commands.size(), actual.commands.size());'),
    ('10 compare: past not checked, normal run', '        if (!inside) continue;', ''),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
SAN = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer']   # as TestEngine's sanitize mode
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'ASAN_OPTIONS': 'detect_leaks=0'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test93DrawGeneration'):
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src, tag):
    san = SAN if 'sanitize' in tag else []
    try:
        objs = fastref.objects(src, FLAGS + san, cwd=V)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *san, *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=V, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
    if san and r.returncode != 0 and not any(l.strip().startswith('FAILED') for l in r.stdout.splitlines()):
        stop = next((l.strip() for l in r.stderr.splitlines() if 'ERROR: AddressSanitizer' in l or 'runtime error' in l), 'stopped')
        return 'stopped by the sanitizer', [stop[:120]]
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


p, f = run(REF, 'unchanged')
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    verdict = 'CAUGHT' if f else ('CRASHED' if p == '?' else 'MISSED')
    print(f'{name:40s} {verdict} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
for fl in (FLAGS, FLAGS + SAN):                       # this run's objects
    shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(fl) + '|' + str(V)), ignore_errors=True)
