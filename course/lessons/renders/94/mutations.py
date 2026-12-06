# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 94's mutations: each one change to the reference engine's Lesson 94 code; Test94RenderTargets.cpp must catch every
one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test94RenderTargets: 4 + 16 = 20 tests) are compiled once, before the loop, at -O0 as
before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces,
so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
A name with "sanitize" in it would be built as TestEngine's sanitize mode builds (none of this lesson's has).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 94 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails (or the sanitizer stops the run); MISSED when nothing failed; CRASHED when nothing
failed but the run died (no "passing" line); BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-five are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says
"checked only by reading it", and the run shows that the tests pass."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('7 extent: absolute scaled', '    if (size.mode == TargetSize::Mode::Absolute) return {size.width, size.height};', ''),
    ('7 extent: always down', '    const float rounded = rounding == TargetSize::Rounding::Up ? std::ceil(exact) : std::floor(exact);', '    const float rounded = std::floor(exact);'),
    ('7 extent: in double', '    const float exact = float(size) * scale;', '    const double exact = double(size) * double(scale);   // the product, and its ceiling or floor, in double'),
    ('7 extent: no floor of 1', '    return rounded < 1.0f ? 1u : uint32_t(rounded);   // never below one pixel', '    return uint32_t(rounded);'),
    ('7 extent: height from width', '    return {Scaled(output.width, size.scale, size.rounding), Scaled(output.height, size.scale, size.rounding)};', '    return {Scaled(output.width, size.scale, size.rounding), Scaled(output.width, size.scale, size.rounding)};'),
    ('7 extent: up as round', '    const float rounded = rounding == TargetSize::Rounding::Up ? std::ceil(exact) : std::floor(exact);', '    const float rounded = rounding == TargetSize::Rounding::Up ? std::round(exact) : std::floor(exact);'),
    ('7 recreate: width only', '        if (before.width != after.width || before.height != after.height) recreate.push_back(i);   // only a real change', '        if (before.width != after.width) recreate.push_back(i);'),
    ('7 recreate: every relative', '        if (before.width != after.width || before.height != after.height) recreate.push_back(i);   // only a real change', '        if (sizes[i].mode == TargetSize::Mode::RelativeToOutput || before.width != after.width) recreate.push_back(i);'),
    ('8 usage: sampled missing', '            case TargetUse::Sampled: flags |= VK_IMAGE_USAGE_SAMPLED_BIT; break;', '            case TargetUse::Sampled: break;'),
    ('8 usage: copy as dst', '            case TargetUse::CopySource: flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT; break;', '            case TargetUse::CopySource: flags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT; break;'),
    ('8 uses: empty', '    if (uses.empty()) problems.push_back("no use: an image\'s usage cannot be 0");', ''),
    ('8 uses: both', '    if (colour && depth) problems.push_back(', '    if (false) problems.push_back('),
    ('9 plan: no sort', '    std::stable_sort(order.begin(), order.end(),', '    if (false) std::stable_sort(order.begin(), order.end(),'),
    ('9 plan: same pass shares', '                if (!own[s] && busyUntil[s] < t.firstPass) slot = s;', '                if (!own[s] && busyUntil[s] <= t.firstPass) slot = s;'),
    ('9 plan: own slot reused', '                if (!own[s] && busyUntil[s] < t.firstPass) slot = s;', '                if (busyUntil[s] < t.firstPass) slot = s;'),
    ('9 plan: loader shares', '        if (!t.loadsPreviousContents)\n            for (size_t s = 0;', '        if (true)\n            for (size_t s = 0;'),
    ('9 plan: slot not grown', '        plan.slotBytes[slot] = std::max(plan.slotBytes[slot], t.bytes);', '        if (plan.slotBytes[slot] == 0u) plan.slotBytes[slot] = t.bytes;'),
    ('9 plan: total not summed', '    for (const VkDeviceSize bytes : plan.slotBytes) plan.totalBytes += bytes;\n    return plan;', '    return plan;'),
    ('10 check: length', '    if (plan.slotOf.size() != targets.size())\n    {', '    if (false)\n    {'),
    ('10 check: slot number', '        if (s >= plan.slotBytes.size())\n        {', '        if (false)\n        {'),
    ('10 check: slot number off by one', '        if (s >= plan.slotBytes.size())\n        {', '        if (s > plan.slotBytes.size())\n        {'),
    ('10 check: slot size', '        else if (plan.slotBytes[s] < targets[i].bytes)', '        else if (false)'),
    ('10 check: total', '    if (sum != plan.totalBytes)', '    if (false)'),
    ('10 check: overlap off by one', '            if (from <= to)\n                problems.push_back("targets "', '            if (from < to)\n                problems.push_back("targets "'),
    ('10 check: loader', '                problems.push_back("target " + std::to_string(a) + " loads what it held last frame, and slot " +', '                if (false) problems.push_back("target " + std::to_string(a) + " loads what it held last frame, and slot " +'),
    # FRG edition (13 November): one for each rule that had none
    ('8 usage: Storage added, not ORed', '            case TargetUse::Storage: flags |= VK_IMAGE_USAGE_STORAGE_BIT; break;', '            case TargetUse::Storage: flags += VK_IMAGE_USAGE_STORAGE_BIT; break;'),
    ('8 uses: either attachment reported', '    if (colour && depth) problems.push_back(', '    if (colour || depth) problems.push_back('),
    ('9 plan: ties in reverse', '[&](uint32_t a, uint32_t b) { return targets[a].firstPass < targets[b].firstPass; });', '[&](uint32_t a, uint32_t b) { return targets[a].firstPass < targets[b].firstPass || (targets[a].firstPass == targets[b].firstPass && a > b); });'),
    ('9 plan: the last free slot', '            for (size_t s = 0; s < busyUntil.size() && slot == busyUntil.size(); ++s)', '            for (size_t s = 0; s < busyUntil.size(); ++s)'),
    ('9 plan: slot by place in the order', '        plan.slotOf[i] = uint32_t(slot);', '        plan.slotOf[size_t(std::find(order.begin(), order.end(), i) - order.begin())] = uint32_t(slot);'),
    ('10 check: lines sorted', ' + " holds target " + std::to_string(b) + " too");\n    }\n    return problems;', ' + " holds target " + std::to_string(b) + " too");\n    }\n    std::sort(problems.begin(), problems.end());\n    return problems;'),
    ('10 check: no stop after a target past the slots (passes)', '    if (!placed) return problems;', ''),
    ('10 check: neighbours reported', '            if (from <= to)\n                problems.push_back("targets "', '            if (from <= to + 1u)\n                problems.push_back("targets "'),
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
for t in ('TestMain', 'TestCraft', 'Test94RenderTargets'):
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
