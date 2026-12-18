# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 128's mutations: each one change to the reference engine's Lesson 128 code (refimpl.cpp), a mistake against
one of the page's rules, named with its step. Test128HybridFrame.cpp must catch every one not marked "(passes)" or
"(does not build)".
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the test that records two frames on the GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test128HybridFrame.cpp: 4 + 19 = 23 tests) are compiled once, before the
loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set PART=k/n` runs every n-th mutation from
the k-th (part 1 also runs "unchanged"); `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks. A name ending "(does not build)" breaks a rule the compiler
holds. The first line names the validation layer that ran."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    ('8 scope: fragment trace as compute', "    case HybridStep::TraceFromFragment: return VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;", "    case HybridStep::TraceFromFragment: return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;"),
    ('8 scope: pipeline trace as compute', "    case HybridStep::TraceFromPipeline: return VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;", "    case HybridStep::TraceFromPipeline: return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;"),
    ('8 scope: instances read as a structure', "        if (resource == AsResource::Instances) return {kAsBuild, VK_ACCESS_2_SHADER_READ_BIT};\n        if (resource == AsResource::Blas)", "        if (resource == AsResource::Instances) return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};\n        if (resource == AsResource::Blas)"),
    ('8 scope: build reads no bottom level', "        if (resource == AsResource::Blas) return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};\n        return {};", "        return {};"),
    ('8 scope: update reads no instances', "    case HybridStep::UpdateTlas:\n        if (resource == AsResource::Instances) return {kAsBuild, VK_ACCESS_2_SHADER_READ_BIT};\n", "    case HybridStep::UpdateTlas:\n        if (resource == AsResource::Instances) return {};\n"),
    ('8 scope: trace reads instances', "        if (resource == AsResource::Instances) return {};\n        return {TraceStage(step)", "        if (resource == AsResource::Instances) return {TraceStage(step), VK_ACCESS_2_SHADER_READ_BIT};\n        return {TraceStage(step)"),
    ('8 scope: copy as a shader write', "        return {VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT};", "        return {VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT};"),
    ('8 scope: update writes nothing', "    if ((step == HybridStep::BuildTlas || step == HybridStep::UpdateTlas) && resource == AsResource::Tlas)", "    if (step == HybridStep::BuildTlas && resource == AsResource::Tlas)"),
    ('8 scope: BLAS build writes nothing', "    if (step == HybridStep::BuildBlas && resource == AsResource::Blas) return", "    if (false) return"),
    ('9 plan: reads not planned', "            if (!read.stage || t.lastWrite < 0) continue;\n            HybridBarrier* b", "            if (true) continue;\n            HybridBarrier* b"),
    ('9 plan: a barrier for every reader', "            HybridBarrier* b = latestSince(t.lastWrite, i);\n            if (!b) b = &before(i);", "            HybridBarrier* b = &before(i);"),
    ('9 plan: reader joins too early', "            if (int(b.beforeStep) > after && b.beforeStep <= upTo", "            if (int(b.beforeStep) >= after && b.beforeStep <= upTo"),
    ('9 plan: read without its access', "            b->dst.access |= read.access;\n", ""),
    ('9 plan: read waits for no stage', "            b->src.stage |= t.written.stage;\n            b->src.access |= t.written.access;\n            b->dst.stage |= read.stage;", "            b->src.access |= t.written.access;\n            b->dst.stage |= read.stage;"),
    ('9 plan: writes not planned', "            if (!write.stage || (!t.readStages && t.lastWrite < 0)) continue;", "            if (true) continue;"),
    ('9 plan: write waits for no reader', "            b.src.stage |= t.readStages;\n", ""),
    ('9 plan: write waits for no writer', "            if (t.lastWrite >= 0)\n            {\n                b.src.stage |= t.written.stage;", "            if (false)\n            {\n                b.src.stage |= t.written.stage;"),
    ('9 plan: readers kept past a write', "                t.written = write;\n                t.readStages = 0u;", "                t.written = write;"),
    ('9 plan: reads not remembered', "            else if (read.stage) t.readStages |= read.stage;", "            else if (false) t.readStages |= read.stage;"),
    ('9 plan: resources in the other order', "constexpr AsResource kOrder[] = {AsResource::Tlas, AsResource::Blas, AsResource::Instances};", "constexpr AsResource kOrder[] = {AsResource::Instances, AsResource::Blas, AsResource::Tlas};"),
    ('10 check: barrier at the writer counts', "            if (h.beforeStep <= a || h.beforeStep > b) continue;\n            any = true;", "            if (h.beforeStep < a || h.beforeStep > b) continue;\n            any = true;"),
    ('10 check: barrier after the reader counts', "            if (h.beforeStep <= a || h.beforeStep > b) continue;\n            any = true;", "            if (h.beforeStep <= a) continue;\n            any = true;"),
    ('10 check: access ignored', "            if (both && (!accessMatters || (Covers", "            if (both && (true || (Covers"),
    ('10 check: rewrite without its access', "            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, true, r, \"rewrites\");", "            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, false, r, \"rewrites\");"),
    ('10 check: source access ignored', "(Covers(h.src.access, src.access) && Covers(h.dst.access, dst.access))", "(Covers(h.dst.access, dst.access))"),
    ('10 check: stages ignored', "            const bool both = Covers(h.src.stage, src.stage) && Covers(h.dst.stage, dst.stage);", "            const bool both = true;"),
    ('10 check: covers only the same bits', "bool Covers(VkFlags64 have, VkFlags64 need) { return (have & need) == need; }", "bool Covers(VkFlags64 have, VkFlags64 need) { return have == need; }"),
    ('10 check: reader sentence always', "            problems.push_back(reader ? head", "            problems.push_back(true ? head"),
    ('10 check: no read after write', "            if (read.stage && t.lastWrite >= 0) check(", "            if (false) check("),
    ('10 check: no write after read', "            for (uint32_t c : t.readersSince) check(", "            for (uint32_t c : t.readersSince) if (false) check("),
    ('10 check: no write after write', "            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, true, r, \"rewrites\");", ""),
    ('10 check: readers kept past a write', "                t.lastWrite = int(i);\n                t.readersSince.clear();", "                t.lastWrite = int(i);"),
    ('10 check: step names shifted', "    static const char* names[] = {\"WriteInstances\", \"BuildBlas\",", "    static const char* names[] = {\"BuildBlas\", \"WriteInstances\","),
    ('10 check: resource names swapped', "    return r == AsResource::Instances ? \"instance buffer\" : r == AsResource::Blas ? \"bottom levels\" : \"top level\";", "    return r == AsResource::Instances ? \"instance buffer\" : r == AsResource::Blas ? \"top level\" : \"bottom levels\";"),
    ('10 check: access names short', "    add(VK_ACCESS_2_SHADER_READ_BIT, \"SHADER_READ\");", ""),
    ("9 plan: an update's read left out", '            if (!read.stage || t.lastWrite < 0) continue;\n            HybridBarrier* b', '            if (!read.stage || t.lastWrite < 0 || WriteScope(steps[i], r).stage) continue;\n            HybridBarrier* b'),
    # one for each rule that had none
    ('8 scope: BLAS build writes the top level too', '    if (step == HybridStep::BuildBlas && resource == AsResource::Blas) return', '    if (step == HybridStep::BuildBlas && resource != AsResource::Instances) return'),
    ('8 scope: ReadScope not noexcept (does not build)', 'SyncScope ReadScope(HybridStep step, AsResource resource) noexcept\n{', 'SyncScope ReadScope(HybridStep step, AsResource resource)\n{'),
    ('9 plan: barriers in reverse order', '        barriers.push_back(HybridBarrier{step, {}, {}});\n        return barriers.back();', '        barriers.insert(barriers.begin(), HybridBarrier{step, {}, {}});\n        return barriers.front();'),
    ('9 plan: a read with no write before it planned', '            if (!read.stage || t.lastWrite < 0) continue;\n            HybridBarrier* b', '            if (!read.stage) continue;\n            HybridBarrier* b'),
    ('9 plan: a first write gets a barrier', '            if (!write.stage || (!t.readStages && t.lastWrite < 0)) continue;', '            if (!write.stage) continue;'),
    ('10 check: the write before its readers', '            for (uint32_t c : t.readersSince) check(c, i, SyncScope{ReadScope(steps[c], r).stage, 0u}, SyncScope{write.stage, 0u}, false, r, "rewrites");\n            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, true, r, "rewrites");', '            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, true, r, "rewrites");\n            for (uint32_t c : t.readersSince) check(c, i, SyncScope{ReadScope(steps[c], r).stage, 0u}, SyncScope{write.stage, 0u}, false, r, "rewrites");'),
    ('10 check: no-barrier ending never said', '        if (!any)\n        {\n            problems.push_back(head + ", with no barrier between them");', '        if (false)\n        {\n            problems.push_back(head + ", with no barrier between them");'),
    ('10 check: waits-for ending never said', '            problems.push_back(reader ? head', '            problems.push_back(false ? head'),
    ('10 check: access ending reversed', 'AccessNames(src.access) + " to " +\n                           AccessNames(dst.access)', 'AccessNames(dst.access) + " to " +\n                           AccessNames(src.access)'),
]
# a step's writes planned before its reads: the first two of its three loops swapped
_s = REF.index('        for (AsResource r : kOrder)                               // reads: made visible after the last write')
_w = REF.index('        for (AsResource r : kOrder)                               // writes: wait for the reads since, and the write before')
_e = REF.index('        for (AsResource r : kOrder)                               // then this step\'s own write, or reads, become history')
M.append(('9 plan: writes before reads', REF[_s:_e], REF[_w:_e] + REF[_s:_w]))
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut128-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)       # the reference's headers over the course's
F = W / 'frg'
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1',          # TestEngine.bat's, with shaderc
         '/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include']
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test128HybridFrame'):
    subprocess.run(['cl'] + FLAGS + ['/c', f'tests\\{t}.cpp', f'/Fo:{t}.obj'], cwd=F, check=True, capture_output=True)
    TESTS.append(f'{t}.obj')


def errors(text):
    return [l.strip() for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:2]


def run(src):
    (F / 'refimpl.cpp').write_text(src, encoding='utf-8')
    c = subprocess.run(['cl'] + FLAGS + ['/c', 'refimpl.cpp', '/Fo:refimpl.obj'], cwd=F, capture_output=True, text=True,
                       errors='replace')
    if c.returncode: return 'BUILD FAILED', errors(c.stdout)
    b = subprocess.run(['cl', '/nologo', *TESTS, 'refimpl.obj', '/Fe:t.exe'] + LINK, cwd=F, capture_output=True,
                       text=True, errors='replace')
    if b.returncode: return 'BUILD FAILED', errors(b.stdout)
    try:
        r = subprocess.run([str(F / 't.exe'), '-r=plain'], cwd=F, capture_output=True, text=True, errors='replace',
                           env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
if k == 1:
    layer = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
    found = re.search(r'VK_LAYER_KHRONOS_validation\b.*?(\d+\.\d+\.\d+)', layer)
    print(f'the validation layer: {found.group(1) if found else "not found"}', flush=True)
    p, f = run(REF)
    print(f'{"unchanged":48s} {p.split(".")[0]}  {f}', flush=True)
for i, (name, a, b) in enumerate(M):
    if i % n != k - 1 or (ONLY and name not in ONLY.split('|')): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:48s} BUILD FAILED  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:48s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
