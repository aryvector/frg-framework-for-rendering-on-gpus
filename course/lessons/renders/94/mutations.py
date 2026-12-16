# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 94's mutations: each one change to the reference engine's Lesson 94 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 10. Test94RenderTargets.cpp must catch every one not marked "(passes)"; the page says "checked only
by reading" for that one.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the test that needs a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 94 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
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
Each name starts with the build step whose rule it breaks; the first twenty-five are the earlier edition's, renamed.
Moved to Windows on 16 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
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
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut94-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '94'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    print(f'{"unchanged":42s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:42s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
