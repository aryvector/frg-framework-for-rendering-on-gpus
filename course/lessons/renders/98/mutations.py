# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 98's mutations: each one change to the reference engine's Lesson 98 code (refimpl.cpp); Test98FramePlan.cpp
must catch every one not marked "(passes)".
    python mutations.py <course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, with cl and TestEngine.bat's flags.
The tests (TestMain.cpp, TestCraft.cpp and Test98FramePlan.cpp: 4 + 17 = 21 tests) are compiled once, before the
loop, against the reference's headers copied over the course's; each mutation compiles the changed refimpl.cpp again,
links, and runs the tests. A name with "sanitize" in it is built as `TestEngine.bat 98 sanitize` builds (cl's
/fsanitize=address, the tests compiled the same way): AddressSanitizer stops a read past the end of a vector where it
happens.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set KEEP=file` keeps the whole test output of
the last run in that file.
Verdicts: CAUGHT when a test fails or crashes, the sanitizer stops the run, or the whole program ends before the tests'
summary (its exit code and last line printed); MISSED when every test passed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks. "9 check: on past a wrong shape" reads past the end of the
plan's vectors in an ordinary build: what lies there decides whether a test fails."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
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
    ('9 check: on past a wrong shape, sanitize', '    if (!problems.empty()) return problems;\n    // Each used resource in a slot', '    // Each used resource in a slot'),
    ('9 check: stops at the first kind of problem', HIST_AT, '    if (!problems.empty()) return problems;\n' + HIST_AT),
    ('9 check: the pass named by its position', 'passes[plan.order[from]].name', 'passes[from].name'),
    ('9 check: history lines before pairs', REF[_i:_e], REF[_h:_e] + REF[_i:_h]),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut98-'))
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
    for t in ('TestMain', 'TestCraft', 'Test98FramePlan'):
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
