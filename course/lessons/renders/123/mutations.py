# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 123's mutations: each one change to the reference implementation's Lesson 123 code;
Test123ShaderBindingTable.cpp must catch every one, except those marked "(passes)", predicted to pass (what they break
is checked only by reading it), and "(does not build)", which the compiler refuses.
    python3 mutations.py COURSE > mutations.out
    ONLY='name|name' KEEP=file python3 mutations.py COURSE: only those, each run's whole output appended to file
The tests are compiled once; each mutation recompiles only the piece of refimpl.cpp it changed (lessonkit/fastref.py),
at -O0 (the tests' results do not depend on the optimisation), one mutation at a time; a name with "sanitize" builds
its pieces with TestEngine's sanitize flags. Names start with the step of the rule they break.
The counts in mutations.out are of 24 tests: Lesson 123's 20 and the 4 of TestCraft.cpp, built into the same program."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
    ('10 validate: base alignment 0 divides, sanitize', 'limits.baseAlignment > 1u ? (tableAddress + r.region.offset) % limits.baseAlignment : 0u;', '(tableAddress + r.region.offset) % limits.baseAlignment;'),
    ('10 validate: handle alignment 0 divides, sanitize', 'if (r.multiple && limits.handleAlignment > 1u && r.region.stride % limits.handleAlignment != 0u)', 'if (r.multiple && r.region.stride % limits.handleAlignment != 0u)'),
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
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
SAN = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer']   # as TestEngine.sh's sanitize mode
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'ASAN_OPTIONS': 'detect_leaks=0'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test123ShaderBindingTable'):
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src, san):
    try:
        objs = fastref.objects(src, FLAGS + san, cwd=V)      # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *san, *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=V, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    if os.environ.get('KEEP'):   # KEEP=file: the run's whole output, to see why a mutation fails
        with open(os.environ['KEEP'], 'a') as k: k.write(f'=== exit {r.returncode}\n{r.stdout}\n--- stderr\n{r.stderr}\n')
    failed = [l.strip() for l in r.stdout.splitlines() if l.strip().startswith('FAILED')]
    if san and r.returncode != 0 and not failed:
        stop = next((l.strip() for l in r.stderr.splitlines() if 'ERROR: AddressSanitizer' in l or 'runtime error' in l), 'stopped')
        return 'stopped by the sanitizer', [stop[:120]]
    if san and 'runtime error' in r.stderr and not failed:
        said = next(l.strip() for l in r.stderr.splitlines() if 'runtime error' in l)   # UBSan reports and carries on, as in TestEngine's sanitize mode
        return 'reported by the sanitizer', [said[said.index('runtime error'):][:120]]
    passing = next((l.strip() for l in r.stdout.splitlines() if 'passing' in l), '?')
    return passing, failed


p, f = run(REF, [])
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), SAN if 'sanitize' in name else [])
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    if p.endswith('by the sanitizer'):
        print(f'{name:40s} CAUGHT {p}  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
for flags in (FLAGS, FLAGS + SAN):   # this run's objects
    shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(flags) + '|' + str(V)), ignore_errors=True)
