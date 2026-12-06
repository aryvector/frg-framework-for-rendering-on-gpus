# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 128's mutations: each one change to the reference implementation's Lesson 128 code; the tests of
Test128HybridFrame.cpp must catch every one not marked "(passes)" or "(does not build)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test128HybridFrame: 4 + 19 = 23 tests) are compiled once, before the loop, at -O0 as
before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces,
so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"). python3 /home/you/frgtools/mutcheck.py 128 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first thirty-seven are the
earlier edition's, renamed ("scope:" is now "8 scope:", "plan:" "9 plan:", "validate:" "10 check:"). A name ending
"(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and the run shows
that the tests pass. A name ending "(does not build)" breaks a rule the compiler holds."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
    # Added 13 November (FRG edition): one for each rule that had none.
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

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
for name, a, b in M: assert REF.count(a) == 1, name
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test128HybridFrame'):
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
    failed = [l.strip() for l in r.stdout.splitlines() if l.strip().startswith('FAILED')]
    passing = next((l.strip() for l in r.stdout.splitlines() if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, failed


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED' or p.startswith('TIMED OUT'):
        print(f'{name:40s} {p}  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
