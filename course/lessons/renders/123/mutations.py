# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 123's mutations: each one change to the reference engine's Lesson 123 code (refimpl.cpp), a mistake against
one rule of Steps 8 to 11, named with its step. Test123ShaderBindingTable.cpp must catch every one not marked
"(passes)"; one marked "(does not build)" is refused by the compiler.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the two tests that need a GPU, with validation layer 1.4.357 and the
tests' messenger, which returns VK_TRUE: the layer skips each call it reports.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it",
and the run shows that the tests pass.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 123 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation
does not compile), NO COUNT (no summary line: nothing to count). Under a CRASHED test, the lines of the run that name
the crash follow, each after "|"."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('8 query: handle size lost', '    l.handleSize = rt.shaderGroupHandleSize;\n', ''),
    ('8 query: base alignment from the handle', '    l.baseAlignment = rt.shaderGroupBaseAlignment;', '    l.baseAlignment = rt.shaderGroupHandleAlignment;'),
    ('8 query: handle alignment lost', '    l.handleAlignment = rt.shaderGroupHandleAlignment;\n', ''),
    ('8 query: stride limit lost', '    l.maxStride = rt.maxShaderGroupStride;\n', ''),
    ('8 align: 0 not taken as 1', '    return a > 1u ? (v + a - 1u) / a * a : v;', '    return (v + a - 1u) / a * a;'),
    ('8 strided: empty region kept', '    if (region.size == 0u) return {0u, 0u, 0u};\n', ''),
    ('8 strided: table address left out', '    return {tableAddress + region.offset, region.stride, region.size};', '    return {region.offset, region.stride, region.size};'),
    ('9 plan: record data ignored', 'SbtAlign(VkDeviceSize(limits.handleSize) + recordDataBytes, limits.handleAlignment);', 'SbtAlign(VkDeviceSize(limits.handleSize), limits.handleAlignment);'),
    ('9 plan: stride not aligned', 'SbtAlign(VkDeviceSize(limits.handleSize) + recordDataBytes, limits.handleAlignment);', 'VkDeviceSize(limits.handleSize) + recordDataBytes;'),
    ('9 plan: ray generation not rounded', '    const VkDeviceSize first = SbtAlign(stride, limits.baseAlignment);', '    const VkDeviceSize first = stride;'),
    ('9 plan: ray generation size not its stride', '    layout.raygen = {0u, first, first};', '    layout.raygen = {0u, stride, first};'),
    ('9 plan: regions not on the alignment', '        region.offset = SbtAlign(end, limits.baseAlignment);', '        region.offset = end;'),
    ('9 plan: size one record', '        region.size = VkDeviceSize(count) * stride;', '        region.size = count ? stride : 0u;'),
    ('9 plan: empty region moves the end', '        if (count > 0u) end = region.offset + region.size;', '        end = region.offset + region.size;'),
    ('9 plan: empty region stride 0 (passes)', '        region.stride = stride;\n', '        region.stride = count ? stride : 0u;\n'),
    ('10 validate: unread limits not alone', '    if (limits.handleSize == 0u) return {"shaderGroupHandleSize is 0: the limits were never read"};\n', ''),
    ('10 validate: offset alone', '(tableAddress + r.region.offset) % limits.baseAlignment', 'r.region.offset % limits.baseAlignment'),
    ('10 validate: table address alone', '(tableAddress + r.region.offset) % limits.baseAlignment', 'tableAddress % limits.baseAlignment'),
    ('10 validate: empty regions checked', '        if (r.region.size == 0u) continue;\n', ''),
    ('10 validate: ray generation stride checked', '{layout.raygen, "ray generation", "pRayGenShaderBindingTable-03682", nullptr, nullptr}', '{layout.raygen, "ray generation", "pRayGenShaderBindingTable-03682", "stride-03686", nullptr}'),
    ('10 validate: stride multiple unchecked', '        if (r.multiple && limits.handleAlignment > 1u && r.region.stride % limits.handleAlignment != 0u)', '        if (false)'),
    ('10 validate: stride limit >=', '        if (r.most && r.region.stride > limits.maxStride)', '        if (r.most && r.region.stride >= limits.maxStride)'),
    ('10 validate: end >=', '        if (end > layout.totalSize)', '        if (end >= layout.totalSize)'),
    ('10 validate: end unchecked', '        if (end > layout.totalSize)', '        if (false)'),
    ('10 validate: empty ray generation not said', '    if (layout.raygen.size == 0u)\n        problems.push_back', '    if (false)\n        problems.push_back'),
    ('10 validate: size and stride unchecked', '    else if (layout.raygen.size != layout.raygen.stride)', '    else if (false)'),
    ('10 validate: first problem only', '        if (r.region.size == 0u) continue;\n', '        if (r.region.size == 0u || !problems.empty()) continue;\n'),
    ('10 validate: hit VUID for miss', '{layout.miss, "miss", "pMissShaderBindingTable-03685", "stride-03686", "stride-04029"}', '{layout.miss, "miss", "pMissShaderBindingTable-03685", "stride-03690", "stride-04029"}'),
    ('11 fill: handle size 0 accepted', '    if (limits.handleSize == 0u) return false;\n    const size_t groups', '    if (limits.handleSize == 0u) return true;\n    const size_t groups'),
    ('11 fill: index <=', '            if (p.ids[k] >= groups) return false;', '            if (p.ids[k] > groups) return false;'),
    ('11 fill: overlap allowed', '        if (p.ids.size() > 1u && p.region.stride < limits.handleSize) return false;\n', ''),
    ('11 fill: overlap for one record', '        if (p.ids.size() > 1u && p.region.stride < limits.handleSize) return false;', '        if (p.ids.size() > 0u && p.region.stride < limits.handleSize) return false;'),
    ('11 fill: region size unchecked', '            if (end > p.region.size || p.region.offset + end > table.size()) return false;', '            if (p.region.offset + end > table.size()) return false;'),
    ('11 fill: table size unchecked', '            if (end > p.region.size || p.region.offset + end > table.size()) return false;', '            if (end > p.region.size) return false;'),
    ('11 fill: handle by record number', '&handles[size_t(p.ids[k]) * limits.handleSize]', '&handles[size_t(k) * limits.handleSize]'),
    ('11 fill: records a handle apart', '            std::memcpy(&table[p.region.offset + k * p.region.stride]', '            std::memcpy(&table[p.region.offset + k * limits.handleSize]'),
    ('11 fill: callable not written', '    for (const Part& p : parts)\n        for (size_t k = 0; k < p.ids.size(); ++k)\n            std::memcpy', '    for (const Part& p : std::span<const Part>(parts, 3u))\n        for (size_t k = 0; k < p.ids.size(); ++k)\n            std::memcpy'),
    ('11 fill: written while checking','            if (p.ids[k] >= groups) return false;', '            if (p.ids[k] >= groups) return false;\n            if (k == 0u) std::memcpy(&table[p.region.offset], &handles[0], 1u);'),
    # Added 11 November, with the test checks that close the gaps the reviews found (B_NOTES, FOR THE MAINTAINER).
    ('10 validate: base alignment 0 divides', 'limits.baseAlignment > 1u ? (tableAddress + r.region.offset) % limits.baseAlignment : 0u;', '(tableAddress + r.region.offset) % limits.baseAlignment;'),
    ('10 validate: handle alignment 0 divides', 'if (r.multiple && limits.handleAlignment > 1u && r.region.stride % limits.handleAlignment != 0u)', 'if (r.multiple && r.region.stride % limits.handleAlignment != 0u)'),
    # FRG edition (13 November 2026): one for each rule that had none
    # Step 8, "StridedRegion is noexcept, as the header declares it": the compiler refuses a definition without it
    ('8 strided: noexcept dropped (does not build)', 'VkStridedDeviceAddressRegionKHR StridedRegion(const SbtRegion& region, VkDeviceAddress tableAddress) noexcept\n{', 'VkStridedDeviceAddressRegionKHR StridedRegion(const SbtRegion& region, VkDeviceAddress tableAddress)\n{'),
    # Step 9, "PlanSbt is noexcept"
    ('9 plan: noexcept dropped (does not build)', '                  uint32_t recordDataBytes) noexcept\n{', '                  uint32_t recordDataBytes)\n{'),
    # Step 9, "totalSize is where the last region with records ends": not where the callable region would end
    ('9 plan: total at the callable region', '    layout.totalSize = end;\n', '    layout.totalSize = layout.callable.offset + layout.callable.size;\n'),
    # Step 11, "only the handle is written": the byte after it, your data's, overwritten
    ('11 fill: your data overwritten', '                        limits.handleSize);\n    return true;', '                        limits.handleSize), (p.region.stride > limits.handleSize ? void(table[p.region.offset + k * p.region.stride + limits.handleSize] = std::byte{0xFF}) : void());\n    return true;'),
]
# one region's stride rules in the other order: the limit's sentence before the multiple's
_m0 = REF.index('        if (r.multiple && limits.handleAlignment > 1u && r.region.stride % limits.handleAlignment != 0u)')
_l0 = REF.index('        if (r.most && r.region.stride > limits.maxStride)')
_l1 = REF.index('        const VkDeviceSize end = r.region.offset + r.region.size;')
M.append(('10 validate: limit before multiple', REF[_m0:_l1], REF[_l0:_l1] + REF[_m0:_l0]))
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut123-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '123'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    print(f'{"unchanged":44s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:44s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
