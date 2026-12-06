# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 145's mutations: each one change to the reference implementation's Lesson 145 code; Test145Reservoir.cpp must
catch every one, the compiler must refuse every one whose name ends "(does not build)", and one whose name ends
"(passes)" breaks a rule no test can see (the page says that rule is checked only by reading it).
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test145Reservoir) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run, one
mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 145 counts the search
strings without running anything.
Each line: the mutation, CAUGHT (a test failed, or crashed: a crash ends the run on Linux, and the test framework prints
CRASHED for the test it was in) or MISSED, the passing count, and the FAILED and CRASHED lines; or BUILD FAILED and the
compiler's first two error lines. The last six were added for the FRG edition (13 November 2026), one for each rule that
had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test145Reservoir'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', []
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), 'the run ended: 0 of ?')   # a crash ends the run on Linux
    return passing, [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]


p, f = run(REF)
print(f'{"unchanged":44s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED' or p.startswith('TIMED OUT'):
        print(f'{name:44s} {p}  {f}', flush=True)
    else:
        print(f'{name:44s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
