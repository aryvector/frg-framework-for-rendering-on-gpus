# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 42's mutations: each one a change to the reference engine's Lesson 42 code (refimpl.cpp); Test42BindlessTable.cpp
must catch every one not marked "(passes)". Under a mutation's line, indented, any crash lines it printed, and for a name
in SHOW each failed test's report as TestEngine.bat printed it (the page quotes why a test failed from there).
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357) and
Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 42 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
The mutations are grouped by the build step whose rules they break, each name starting with the step's number.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    # ---- Step 8: the flags and the runs
    ('8 flags: UPDATE_UNUSED_WHILE_PENDING left out', [
        ('\n         | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT', '')]),
    ('8 group: the updates not sorted', [
        ('    std::sort(updates.begin(), updates.end(),\n'
         '              [](const BindlessUpdate& a, const BindlessUpdate& b){ return a.index < b.index; });\n', '')]),
    ('8 group: a duplicate taken as a gap', [
        ('else if (idx == cur.firstIndex + cur.count - 1u) { /* duplicate */ }', '')]),
    ('8 group: the next index taken as a gap', [
        ('if (idx == cur.firstIndex + cur.count) { ++cur.count; }', 'if (false) { ++cur.count; }')]),
    ('8 group: a gap spanned by the run', [
        ('else { runs.push_back(cur); cur = WriteRun{idx, 1u}; }', 'else { cur.count = idx - cur.firstIndex + 1u; }')]),
    ('8 group: an empty list gives one run of 0', [
        ('if (updates.empty()) return runs;', 'if (updates.empty()) return {WriteRun{0u, 0u}};')]),
    ('8 group: the last run not added', [
        ('    runs.push_back(cur);\n    return runs;', '    return runs;')]),
    # ---- Step 9: descriptor indexing, and the variable count
    ('9 setter: enabled not stored', [
        ('{ desc_.features.descriptorIndexing = enabled; return *this; }', '{ (void)enabled; return *this; }')]),
    ('9 allocate: descriptorSetCount left 0', [
        ('vc.descriptorSetCount = 1; vc.pDescriptorCounts = &variableCount;', 'vc.pDescriptorCounts = &variableCount;')]),
    # ---- Step 10: the table, made
    ('10 missing: the names joined with no ", "', [
        ('if (on != VK_TRUE) missing += (missing.empty() ? "" : ", ") + std::string(name);',
         'if (on != VK_TRUE) missing += std::string(name);')]),
    ('10 missing: shaderSampledImageArrayNonUniformIndexing not asked', [
        ('        {enabled.shaderSampledImageArrayNonUniformIndexing, "shaderSampledImageArrayNonUniformIndexing"},\n', '')]),
    ('10 create: a device without descriptor indexing not refused', [
        ('    if (!missing.empty())\n        return fail(Error(ErrorCode::FeatureUnsupported,',
         '    if (false)\n        return fail(Error(ErrorCode::FeatureUnsupported,')]),
    ('10 create: the device judged by EnabledFeatures().descriptorIndexing', [
        ('const std::string missing = MissingDescriptorIndexing(device.EnabledVulkan12Features());',
         'const std::string missing = device.EnabledFeatures().descriptorIndexing ? "" : "descriptorIndexing";')]),
    ('10 create: a capacity of 0 not refused (passes)', [
        ('if (capacity == 0u) return fail(Error(ErrorCode::InvalidArgument, "a bindless table of capacity 0"));', '')]),
    ('10 create: the slots wait no frames', [
        ('out.slots_ = BindlessIndexAllocator{capacity, framesInFlight};', 'out.slots_ = BindlessIndexAllocator{capacity, 0u};')]),
    ('10 create: the layout without UPDATE_AFTER_BIND_POOL', [
        ('.SetBindingFlags(RequiredBindingFlags()).AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).Build(device);',
         '.SetBindingFlags(RequiredBindingFlags()).Build(device);')]),
    ('10 create: the pool without UPDATE_AFTER_BIND', [
        ('.AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT).Build(device);', '.Build(device);')]),
    ('10 create: the set allocated with no variable count', [
        ('auto set = out.sets_->Allocate(out.layout_, capacity);', 'auto set = out.sets_->Allocate(out.layout_);')]),
    ('10 create: the allocator not kept, so its pool goes with Create', [
        ('out.sets_.emplace(std::move(sets).Value());\n    auto set = out.sets_->Allocate(out.layout_, capacity);',
         'auto set = sets->Allocate(out.layout_, capacity);')]),
    ('10 accessors: the capacity not kept', [
        ('out.capacity_ = capacity;', '')]),
    # ---- Step 11: Add, Remove, EndFrame
    ('11 add: every texture written to element 0', [
        ('w.dstArrayElement = *index;', 'w.dstArrayElement = 0u;')]),
    ('11 add: the descriptor says GENERAL, not SHADER_READ_ONLY_OPTIMAL (passes)', [
        ('const VkDescriptorImageInfo ii{sampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};',
         'const VkDescriptorImageInfo ii{sampler, view, VK_IMAGE_LAYOUT_GENERAL};')]),
    ('11 add: a full table not refused, slot 0 written instead', [
        ('const std::optional<uint32_t> index = slots_.Acquire();',
         'const std::optional<uint32_t> index = slots_.Acquire().value_or(0u);')]),
    ('11 remove: always true', [
        ('{ return slots_.Release(index); }', '{ (void)slots_.Release(index); return true; }')]),
    ('11 endframe: not passed on to the slots', [
        ('void BindlessTable::EndFrame() { slots_.EndFrame(); }', 'void BindlessTable::EndFrame() { }')]),
    ('11 used: a removed texture still counted', [
        ('uint32_t BindlessTable::Used() const noexcept { return slots_.InUse(); }',
         'uint32_t BindlessTable::Used() const noexcept { return slots_.InUse() + slots_.Pending(); }')]),
    ('11 add: full refused with another code and message (passes)', [
        ('Error e(ErrorCode::OutOfMemory, "the bindless table is full: " + std::to_string(capacity_) + " slots, " +',
         'Error e(ErrorCode::InvalidArgument, std::string() +')]),
]
SHOW = {'9 allocate: descriptorSetCount left 0', '10 create: the layout without UPDATE_AFTER_BIND_POOL',
        '10 create: the pool without UPDATE_AFTER_BIND', '10 create: a device without descriptor indexing not refused'}
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, SRC.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut42-'))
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
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '42'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


def report(lines):
    """Each failed test's report, from its FAILED or CRASHED line up to "Why this matters"."""
    out, on = [], False
    for l in lines:
        if l.startswith('  FAILED') or l.startswith('  CRASHED'): on = True
        elif on and (not l.strip() or l.strip() in ('Why this matters', 'Hint', 'A crash is not a failed check')): on = False
        if on: out.append(l.rstrip())
    return out


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, pairs) for i, (name, pairs) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(SRC)
    print(f'{"unchanged":72s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:72s} {v} {p}  {f}', flush=True)
    if name in SHOW:
        for l in report(lines): print(f'    |{l}', flush=True)
    elif p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
