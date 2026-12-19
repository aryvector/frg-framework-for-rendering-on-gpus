# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 145's mutations: each one change to the reference engine's Lesson 145 code (refimpl.cpp), a mistake against
one of the page's rules of Steps 8 to 11. Test145Reservoir.cpp must catch every one, except the one whose name ends
"(passes)", which breaks a rule the page says is checked only by reading, and the one whose name ends "(does not
build)", which must not compile (a definition repeats its declaration's noexcept).
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test145Reservoir.cpp: 4 + 10 = 14 tests) are compiled once, before the
loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set KEEP=file` keeps the whole test output
of the last run in that file; `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile, with cl's first error.
The first line names the validation layer that ran.
The last six were added for the FRG edition (13 November 2026), one for each rule that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    ('update: a division', "    if (u * r.weightSum < weight) { r.sample = candidate;", "    if (u < weight / r.weightSum) { r.sample = candidate;"),
    ('update: the sum after the test', "    r.weightSum += weight; r.count += 1u;\n    if (u * r.weightSum < weight) { r.sample = candidate; r.targetPdf = targetPdf; return true; }",
     "    const bool keep = u * r.weightSum < weight; r.weightSum += weight; r.count += 1u;\n    if (keep) { r.sample = candidate; r.targetPdf = targetPdf; return true; }"),
    ('update: <= in the test', "    if (u * r.weightSum < weight) {", "    if (u * r.weightSum <= weight) {"),
    ('update: the count not kept', "    r.weightSum += weight; r.count += 1u;\n    if (u * r.weightSum", "    r.weightSum += weight;\n    if (u * r.weightSum"),
    ('update: the target not kept', "{ r.sample = candidate; r.targetPdf = targetPdf; return true; }", "{ r.sample = candidate; return true; }"),
    ('update: always reports kept', "    return false;\n}\nvoid FinalizeReservoir", "    return true;\n}\nvoid FinalizeReservoir"),
    ('finalize: W without M', "r.weightSum / (float(r.count) * r.targetPdf);", "r.weightSum / r.targetPdf;"),
    ('finalize: no guard', "    r.contributionWeight = (r.count == 0u || r.targetPdf <= 0.0f) ? 0.0f : r.weightSum / (float(r.count) * r.targetPdf);",
     "    r.contributionWeight = r.weightSum / (float(r.count) * r.targetPdf);"),
    ('finalize: M times the target over the sum', "r.weightSum / (float(r.count) * r.targetPdf);", "(float(r.count) * r.targetPdf) / r.weightSum;"),
    ('combine: without the other M', "targetPdfHere * other.contributionWeight * float(other.count)", "targetPdfHere * other.contributionWeight"),
    ('combine: the count not summed', "    into.count = before + other.count;\n", ""),
    ('combine: the other target', "targetPdfHere * other.contributionWeight * float(other.count), targetPdfHere, u);", "other.targetPdf * other.contributionWeight * float(other.count), targetPdfHere, u);"),
    ('gpu: W and the sum swapped', "GpuReservoir ToGpu(const Reservoir& r) noexcept { return {r.sample, r.weightSum, r.count, r.contributionWeight}; }",
     "GpuReservoir ToGpu(const Reservoir& r) noexcept { return {r.sample, r.contributionWeight, r.count, r.weightSum}; }"),
    ('plan: one buffer', "p.totalBytes = p.bytesPerBuffer * p.buffers;", "p.totalBytes = p.bytesPerBuffer;"),
    ('plan: 32 bits', "p.bytesPerBuffer = uint64_t(e.width) * e.height * sizeof(GpuReservoir);", "p.bytesPerBuffer = uint32_t(e.width * e.height * sizeof(GpuReservoir));"),
    # Added 11 November, with the test checks that close the gaps the reviews found (B_NOTES, FOR THE MAINTAINER).
    ('finalize: no count guard', '(r.count == 0u || r.targetPdf <= 0.0f) ? 0.0f', '(r.targetPdf <= 0.0f) ? 0.0f'),
    # Added for the FRG edition (13 November 2026), one for each rule that had none. A name ending "(does not build)"
    # breaks a rule the compiler holds the code to; one ending "(passes)" breaks a rule no test can see.
    ('update: noexcept left off (does not build)', "bool UpdateReservoir(Reservoir& r, uint32_t candidate, float weight, float targetPdf, float u) noexcept {",
     "bool UpdateReservoir(Reservoir& r, uint32_t candidate, float weight, float targetPdf, float u) {"),
    ('finalize: the sum cleared as well', "r.weightSum / (float(r.count) * r.targetPdf);\n}", "r.weightSum / (float(r.count) * r.targetPdf);\n    r.weightSum = 0.0f;\n}"),
    ('combine: the other target kept', "float(other.count), targetPdfHere, u);", "float(other.count), other.targetPdf, u);"),
    ("combine: not the caller's u (0.5)", "float(other.count), targetPdfHere, u);", "float(other.count), targetPdfHere, 0.5f);"),
    ('combine: always reports kept', "    into.count = before + other.count;\n    return kept;", "    into.count = before + other.count;\n    return true;"),
    ('combine: finalises into (passes)', "    into.count = before + other.count;\n    return kept;", "    into.count = before + other.count;\n    FinalizeReservoir(into);\n    return kept;"),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut145-'))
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
for t in ('TestMain', 'TestCraft', 'Test145Reservoir'):
    subprocess.run(['cl'] + FLAGS + ['/c', f'tests\\{t}.cpp', f'/Fo:{t}.obj'], cwd=F, check=True, capture_output=True)
    TESTS.append(f'{t}.obj')


def errors(text):
    """cl's first error, without the folder the file was compiled in."""
    return [re.sub(r'^.*[\\/]', '', l.strip()) for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:1]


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
    if os.environ.get('KEEP'):                        # the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr, encoding='utf-8')
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


ONLY = os.environ.get('ONLY', '')
layer = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
found = re.search(r'VK_LAYER_KHRONOS_validation\b.*?(\d+\.\d+\.\d+)', layer)
print(f'the validation layer: {found.group(1) if found else "not found"}', flush=True)
p, f = run(REF)
print(f'{"unchanged":44s} {p.split(".")[0]}  {f}', flush=True)
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:44s} BUILD FAILED  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:44s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
