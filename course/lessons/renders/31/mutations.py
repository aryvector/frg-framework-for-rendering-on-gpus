# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 31's mutations: each one a change to the reference engine's Lesson 31 code (refimpl.cpp), a mistake a learner
could make or a rule on the page names. Test31Writes.cpp must catch every one, except those marked (passes), which the
page names as "checked only by reading it", each with its reason.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 31 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count). Under a
mutation whose test crashed, indented, the lines that say how.
The mutations are grouped by the build step whose rules they break (FRG edition, 13 November 2026), each name starting
with the step's number. Ten are the earlier edition's: the eight Lesson 31's first review tried, "Update: only the
first write", and the rule "00321: any binding after counts as room". Moved to Windows on 4 December 2026, the list
of mutations unchanged.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    # ---- Step 10: the check of the writes
    ('10 check: a binding of count 0 taken as declared', [
        ('        if (found == layout.end() || found->count == 0u)\n        {\n            const char* vuid',
         '        if (found == layout.end())\n        {\n            const char* vuid')]),
    ('10 check: a write to a binding of count 0 checked further (passes)', [
        ('            continue;                                         // kept out of `written`: it wrote nothing that counts',
         '            if (found == layout.end()) continue;')]),
    ('10 check: the highest binding leaves out those of count 0', [
        ('    for (const DescriptorBinding& b : layout)\n        highest = std::max(highest, b.binding);\n    // A SAMPLER binding',
         '    for (const DescriptorBinding& b : layout)\n        if (b.count != 0u) highest = std::max(highest, b.binding);\n    // A SAMPLER binding')]),
    ('10 check: no 10009 for a set layout of no bindings', [
        ('const char* vuid = layout.empty()          ? " (VUID-VkWriteDescriptorSet-dstBinding-10009)"',
         'const char* vuid = false                   ? " (VUID-VkWriteDescriptorSet-dstBinding-10009)"')]),
    ('10 check: a write of no descriptors not reported', [
        ('        if (w.count == 0u)\n        {\n            problems.push_back("a write to " + name + " of no descriptors',
         '        if (false)\n        {\n            problems.push_back("a write to " + name + " of no descriptors')]),
    ('10 check: a write of no descriptors checked further (passes)', [
        ('of no descriptors (VUID-VkWriteDescriptorSet-descriptorCount-arraylength)");\n            continue;\n',
         'of no descriptors (VUID-VkWriteDescriptorSet-descriptorCount-arraylength)");\n')]),
    ('10 check: type mismatch: one type only in message', [
        ('DescriptorTypeName(w.type) + " (VUID-VkWriteDescriptorSet-descriptorType-00319)");',
         '"uniform buffer (VUID-VkWriteDescriptorSet-descriptorType-00319)");')]),
    ('10 check: a wrong type ends the write\'s checks (passes)', [
        ('        if (found->type != w.type)\n            problems.push_back(name + " is a "',
         '        if (found->type != w.type)\n        {   problems.push_back(name + " is a "'),
        ('DescriptorTypeName(w.type) + " (VUID-VkWriteDescriptorSet-descriptorType-00319)");',
         'DescriptorTypeName(w.type) + " (VUID-VkWriteDescriptorSet-descriptorType-00319)"); continue; }')]),
    ('10 check: 02752 for a write of any type', [
        ('if (fixedSamplers(*found) && w.type == VK_DESCRIPTOR_TYPE_SAMPLER)', 'if (fixedSamplers(*found))')]),
    ('10 check: the end summed in 32 bits', [
        ('const uint64_t end = first + w.count;                  // 64 bits: element plus count cannot wrap',
         'const uint64_t end = uint32_t(w.arrayElement + w.count);')]),
    ('10 check: a write that fills its binding exactly runs past', [
        ('        if (end > found->count)\n            problems.push_back("the write of elements "',
         '        if (end >= found->count)\n            problems.push_back("the write of elements "')]),
    ('10 check: 00321: any binding after counts as room', [
        ('end - found->count <= roomAfter(w.binding)', 'roomAfter(w.binding) != 0u')]),
    ('10 check: overlap: reported once per earlier write, no break', [
        ('                problems.push_back(name + " has elements written twice: the second write wins");\n                break;',
         '                problems.push_back(name + " has elements written twice: the second write wins");')]),
    ('10 check: two writes to one binding meet whatever their elements', [
        ('if (first < otherEnd && otherFirst < end)', 'if (first < otherEnd || otherFirst < end)')]),
    ('10 walk: a PARTIALLY_BOUND binding walked', [
        ('if (b.count == 0u || (b.flags & VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT) != 0u || fixedSamplers(b))',
         'if (b.count == 0u || fixedSamplers(b))')]),
    ('10 walk: a SAMPLER binding with immutable samplers walked', [
        ('if (b.count == 0u || (b.flags & VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT) != 0u || fixedSamplers(b))',
         'if (b.count == 0u || (b.flags & VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT) != 0u)')]),
    ('10 walk: the ranges not sorted', [
        ('        std::sort(ranges.begin(), ranges.end());\n        uint64_t covered = 0u, missing = 0u, firstMissing = b.count;',
         '        uint64_t covered = 0u, missing = 0u, firstMissing = b.count;')]),
    ('10 walk: a gap counted past the binding\'s count', [
        ('missing += std::min<uint64_t>(rangeFirst, b.count) - covered;', 'missing += rangeFirst - covered;')]),
    ('10 walk: the first gap\'s element not kept', [
        ('                firstMissing = std::min(firstMissing, covered);\n            }\n            covered = std::max(',
         '            }\n            covered = std::max(')]),
    ('10 walk: a binding never written said as elements left out', [
        ('        if (missing == b.count)\n            problems.push_back("binding " + std::to_string(b.binding) +',
         '        if (false)\n            problems.push_back("binding " + std::to_string(b.binding) +')]),
    # ---- Step 11: the writes as Vulkan reads them
    ('11 write: first taken after the copy', [
        ('    writes_.push_back({b, t, e, uint32_t(images.size()), Kind::Image, imageInfos_.size()});\n'
         '    imageInfos_.insert(imageInfos_.end(), images.begin(), images.end()); return *this;',
         '    imageInfos_.insert(imageInfos_.end(), images.begin(), images.end());\n'
         '    writes_.push_back({b, t, e, uint32_t(images.size()), Kind::Image, imageInfos_.size()}); return *this;')]),
    ('11 write: WriteImages: count always 1', [
        ('writes_.push_back({b, t, e, uint32_t(images.size()), Kind::Image, imageInfos_.size()});',
         'writes_.push_back({b, t, e, 1u, Kind::Image, imageInfos_.size()});')]),
    ('11 write: an acceleration structure written as another type', [
        ('writes_.push_back({b, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, e, 1u, Kind::AccelerationStructure',
         'writes_.push_back({b, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, e, 1u, Kind::AccelerationStructure')]),
    ('11 make: the array element not set', [
        ('v.dstArrayElement = w.arrayElement; v.descriptorCount = w.count;', 'v.descriptorCount = w.count;')]),
    ('11 make: pImageInfo ignores first', [
        ('case Kind::Image: v.pImageInfo = imageInfos_.data() + w.first; break;',
         'case Kind::Image: v.pImageInfo = imageInfos_.data(); break;')]),
    ('11 make: pBufferInfo ignores first', [
        ('case Kind::Buffer: v.pBufferInfo = bufferInfos_.data() + w.first; break;',
         'case Kind::Buffer: v.pBufferInfo = bufferInfos_.data(); break;')]),
    ('11 make: pTexelBufferView ignores first', [
        ('case Kind::TexelBuffer: v.pTexelBufferView = texelViews_.data() + w.first; break;',
         'case Kind::TexelBuffer: v.pTexelBufferView = texelViews_.data(); break;')]),
    ('11 make: every acceleration structure in one structure', [
        ('auto& a = structureWrites_[k++];', 'auto& a = structureWrites_[k];')]),
    # ---- Step 12: what was planned, and starting again
    ('12 planned: count and element swapped', [
        ('out.push_back(PlannedWrite{w.binding, w.type, w.count, w.arrayElement});',
         'out.push_back(PlannedWrite{w.binding, w.type, w.arrayElement, w.count});')]),
    ('12 planned: element dropped', [
        ('out.push_back(PlannedWrite{w.binding, w.type, w.count, w.arrayElement});',
         'out.push_back(PlannedWrite{w.binding, w.type, w.count, 0u});')]),
    ('12 reset: the writes kept', [
        ('structures_.clear(); structureWrites_.clear(); writes_.clear(); return *this; }',
         'structures_.clear(); structureWrites_.clear(); return *this; }')]),
    ('12 reset: only the writes cleared (passes)', [
        ('imageInfos_.clear(); bufferInfos_.clear(); texelViews_.clear(); structures_.clear(); structureWrites_.clear(); writes_.clear();',
         'writes_.clear();')]),
    # ---- Step 13: the update
    ('13 update: only the first write', [
        ('vkUpdateDescriptorSets(device.Handle(), uint32_t(writes.size()), writes.data(), 0, nullptr);',
         'vkUpdateDescriptorSets(device.Handle(), writes.empty() ? 0u : 1u, writes.data(), 0, nullptr);')]),
]
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, SRC.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut31-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '31'], cwd=W / 'frg', stdout=subprocess.PIPE,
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


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, pairs) for i, (name, pairs) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(SRC)
    print(f'{"unchanged":66s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:66s} {v} {p}  {f}', flush=True)
    show = '.' if os.environ.get('SHOWALL') or v == 'NO COUNT' else \
           CRASH if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f) else None
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
