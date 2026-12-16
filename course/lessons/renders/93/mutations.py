# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 93's mutations: each one change to the reference engine's Lesson 93 code (refimpl.cpp); Test93DrawGeneration.cpp
must catch every one not marked "(passes)".
    python mutations.py <course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, with cl and TestEngine.bat's flags.
The tests (TestMain.cpp, TestCraft.cpp and Test93DrawGeneration.cpp: 4 + 15 = 19 tests) are compiled once, before the
loop, against the reference's headers copied over the course's; each mutation compiles the changed refimpl.cpp again,
links, and runs the tests. A name with "sanitize" in it is built as `TestEngine.bat 93 sanitize` builds (cl's
/fsanitize=address, the tests compiled the same way): such a mutation reads past the end of a vector, which
AddressSanitizer stops on where it happens.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set KEEP=file` keeps the whole test output of
the last run in that file.
Verdicts: CAUGHT when a test fails or crashes, the sanitizer stops the run, or the whole program ends before the tests'
summary (its exit code and last line printed); MISSED when every test passed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks. A name ending "(passes)" breaks a rule no test of this
lesson can see: the page says "checked only by reading it", and the run shows that the tests pass. The two "normal
run" copies of the sanitize mutations read past the end of a vector in an ordinary build: what lies there decides
whether a test fails."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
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
    ('8 generate: object id unchecked, normal run', '        if (object >= meshOfObject.size() || meshOfObject[object] >= meshes.size()) return {};', '        if (meshOfObject[object] >= meshes.size()) return {};'),
    ('9 validate: lines sorted', '        else if (visible && extra > 0) problems.push_back(name + ": in the list " + std::to_string(extra + 1) + " times");\n    }\n    return problems;', '        else if (visible && extra > 0) problems.push_back(name + ": in the list " + std::to_string(extra + 1) + " times");\n    }\n    std::sort(problems.begin(), problems.end());\n    return problems;'),
    ('9 validate: end in 32 bits (passes)', '        const uint64_t begin = cmd.firstInstance, end = uint64_t(cmd.firstInstance) + cmd.instanceCount;', '        const uint64_t begin = cmd.firstInstance, end = uint32_t(cmd.firstInstance + cmd.instanceCount);'),
    ('9 validate: end at the list\'s end refused', '        if (end > draws.instances.size())\n        {\n            problems.push_back(name + ": " + Slots(', '        if (end >= draws.instances.size())\n        {\n            problems.push_back(name + ": " + Slots('),
    ('10 compare: lines sorted', ' : " in the reference\'s range, not the GPU\'s"));\n    }\n    return problems;', ' : " in the reference\'s range, not the GPU\'s"));\n    }\n    std::sort(problems.begin(), problems.end());\n    return problems;'),
    ('10 compare: lists\' lengths compared', '    const size_t both = std::min(expected.commands.size(), actual.commands.size());', '    if (expected.instances.size() != actual.instances.size()) problems.push_back("the lists differ in length");\n    const size_t both = std::min(expected.commands.size(), actual.commands.size());'),
    ('10 compare: past not checked, normal run', '        if (!inside) continue;', ''),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut93-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)       # the reference's headers over the course's
F = W / 'frg'
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1',          # TestEngine.bat's, with shaderc
         '/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include']
SAN = ['/fsanitize=address']                          # as TestEngine.bat's sanitize mode
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
TESTS = {}                                            # compiled once for each build: no mutation touches them
for san in (False, True):
    for t in ('TestMain', 'TestCraft', 'Test93DrawGeneration'):
        obj = f'{t}{"-san" if san else ""}.obj'
        subprocess.run(['cl'] + FLAGS + (SAN if san else []) + ['/c', f'tests\\{t}.cpp', f'/Fo:{obj}'], cwd=F, check=True,
                       capture_output=True)
        TESTS.setdefault(san, []).append(obj)


def errors(text):
    return [l.strip() for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:2]


def run(src, tag):
    san = 'sanitize' in tag
    (F / 'refimpl.cpp').write_text(src, encoding='utf-8')
    c = subprocess.run(['cl'] + FLAGS + (SAN if san else []) + ['/c', 'refimpl.cpp', '/Fo:refimpl.obj'], cwd=F,
                       capture_output=True, text=True, errors='replace')
    if c.returncode: return 'BUILD FAILED', errors(c.stdout)
    b = subprocess.run(['cl', '/nologo', *(SAN if san else []), *TESTS[san], 'refimpl.obj', '/Fe:t.exe'] + LINK, cwd=F,
                       capture_output=True, text=True, errors='replace')
    if b.returncode: return 'BUILD FAILED', errors(b.stdout)
    try:
        r = subprocess.run([str(F / 't.exe'), '-r=plain'], cwd=F, capture_output=True, text=True, errors='replace',
                           env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        t = tempfile.gettempdir()                     # the temporary folder holds the account's name: shown as %TEMP%
        Path(os.environ['KEEP']).write_text((r.stdout + r.stderr).replace(t.replace('\\', '/'), '%TEMP%').replace(t, '%TEMP%'),
                                            encoding='utf-8')
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    stop = next((l.strip() for l in (r.stdout + r.stderr).splitlines() if re.search(r'ERROR: AddressSanitizer', l, re.I)), None)
    if san and stop:
        return 'stopped by the sanitizer', named + [re.sub(r'0x[0-9a-f]+', '0x...', stop, flags=re.I)[:120]]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


p, f = run(REF, 'unchanged')
print(f'{"unchanged":52s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    if p == 'BUILD FAILED':
        print(f'{name:52s} BUILD FAILED  {f}', flush=True); continue
    caught = f or p.startswith(('no summary', 'stopped'))
    print(f'{name:52s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
