# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 42's mutations: each one change to the reference engine's Lesson 42 code; Test42BindlessTable.cpp must catch
every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
Each mutation edits refimpl.cpp and runs ./TestEngine.sh 42 in a copy of the course's frg/ whose only sources are
refimpl.cpp's pieces (lessonkit/fastref.py): the tests, TestMain and every piece a mutation did not touch are compiled
once and reused, so a mutation recompiles one piece. ONLY='name|name' runs only those (a name that matches none runs
only "unchanged"). A mutation is a list of (search, replace) pairs; each search string must occur exactly once in
refimpl.cpp (python3 /home/you/frgtools/mutcheck.py 42 counts them without running anything).
The mutations are grouped by the build step whose rules they break (FRG edition, 13 November 2026), each name starting
with the step's number: one for each rule of the page's Steps 8 to 11.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass.
A name in SHOW also keeps, under its line, each failed test's report as TestEngine printed it (the check, its message,
the validation layer's last error), up to "Why this matters": the page quotes the reason a test failed from there."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text()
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
    ('10 create: a device without descriptor indexing not refused (passes)', [
        ('if (!device.EnabledFeatures().descriptorIndexing)', 'if (false)')]),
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
        '10 create: the pool without UPDATE_AFTER_BIND'}
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, a[:60], SRC.count(a))
W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
env = {**os.environ, 'FRG_NO_RECORD': '1'}
def run(text):
    fastref.write_sources(text, W / 'frg' / 'src')        # only the pieces whose text changed are rewritten, and rebuilt
    r = subprocess.run('./TestEngine.sh 42', cwd=W / 'frg', shell=True, capture_output=True, text=True, env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'BUILD FAILED')
    report, on = [], False                 # each failed test's report, from its FAILED or CRASHED line to "Why this matters"
    for l in lines:
        if l.startswith('  FAILED') or l.startswith('  CRASHED'): on = True
        elif on and (not l.strip() or l.strip() in ('Why this matters', 'Hint', 'A crash is not a failed check')): on = False
        if on: report.append(l.rstrip())
    return passing, [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')], report
p, f, _ = run(SRC)
print(f'{"unchanged":72s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, pairs in M:
    if ONLY and name not in ONLY.split('|'): continue
    t = SRC
    for a, b in pairs: t = t.replace(a, b)
    p, f, report = run(t)
    print(f'{name:72s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
    if name in SHOW:
        for l in report: print('    |' + l, flush=True)
shutil.rmtree(W)
