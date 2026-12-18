# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 133's mutations: each one change to the reference engine's Lesson 133 code (refimpl.cpp), a mistake against
one of the page's rules of Steps 8 to 10. Test133TraceBudget.cpp must catch every one not marked "(passes)".
    python mutations.py <your course folder> <the engine reference folder> > mutations.out   (where cl runs)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools) and the Vulkan SDK 1.4.357. No test of Lesson 133
needs a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test133TraceBudget.cpp) are compiled once, before the loop, with
TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles the changed
refimpl.cpp again, links, and runs the tests in one process, as TestEngine.bat runs a lesson whose functions are all
written. A run still going after 120 seconds is stopped: the mutation made a loop that never ends.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the program ends before the tests' summary (its exit code and last
line printed); MISSED when every test passed; TIMED OUT when it never ended; BUILD FAILED when it does not compile.
Under a crashed test, the line the test framework printed under it.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading", and the
run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path(sys.argv[2])
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    ('fit: one ray count fits', "    if (!twoCounts) return std::nullopt;", "    if (false) return std::nullopt;"),
    ('fit: one ray count by the spread alone', "    bool twoCounts = false;\n    for (const CostSample& s : samples) twoCounts = twoCounts || s.rays != samples.front().rays;\n    if (!twoCounts) return std::nullopt;",
     "    const bool twoCounts = [&] { double m = 0.0, v = 0.0; for (const CostSample& s : samples) m += s.rays / 1e6; m /= double(samples.size());\n"
     "        for (const CostSample& s : samples) v += (s.rays / 1e6 - m) * (s.rays / 1e6 - m); return v > 0.0; }();\n    if (!twoCounts) return std::nullopt;"),
    ('fit: slope through two points', "    cost.msPerMillionRays = sxy / sxx;", "    cost.msPerMillionRays = (samples.back().milliseconds - samples.front().milliseconds) / ((samples.back().rays - samples.front().rays) / 1e6);"),
    ('fit: intercept from the first point', "    cost.fixedMs = meanY - cost.msPerMillionRays * meanX;", "    cost.fixedMs = samples.front().milliseconds - cost.msPerMillionRays * samples.front().rays / 1e6;"),
    ('fit: rays not in millions', "        const double dx = s.rays / 1e6 - meanX;", "        const double dx = s.rays - meanX;"),
    ('predict: negative allowed', "    return ms > 0.0 ? ms : 0.0;", "    return ms;"),
    ('predict: rays not in millions', "    const double ms = cost.fixedMs + cost.msPerMillionRays * rays / 1e6;", "    const double ms = cost.fixedMs + cost.msPerMillionRays * rays / 1e3;"),
    ('rays: scale once', "    const uint64_t w = uint64_t(double(width) * scale), h = uint64_t(double(height) * scale);", "    const uint64_t w = uint64_t(double(width) * scale), h = uint64_t(double(height));"),
    ('rays: rounded up', "    const uint64_t w = uint64_t(double(width) * scale), h = uint64_t(double(height) * scale);", "    const uint64_t w = uint64_t(std::ceil(double(width) * scale)), h = uint64_t(std::ceil(double(height) * scale));"),
    ('rays: negative scale kept', "    const double scale = option.resolutionScale > 0.0f ? double(option.resolutionScale) : 0.0;", "    const double scale = std::fabs(double(option.resolutionScale));"),
    ('rays: per pixel ignored', "    return w * h * option.raysPerPixel;", "    return w * h;"),
    ('option: fixed cost when off', "    return (rays > 0u ? PredictMs(cost, double(rays)) : 0.0) + option.extraMs;", "    return PredictMs(cost, double(rays)) + option.extraMs;"),
    ('option: extra ignored', "    return (rays > 0u ? PredictMs(cost, double(rays)) : 0.0) + option.extraMs;", "    return (rays > 0u ? PredictMs(cost, double(rays)) : 0.0);"),
    ('choose: empty effect allowed', "        if (e.empty()) return std::nullopt;\n    const double eps", "        if (false) return std::nullopt;\n    const double eps"),
    ('choose: over budget allowed', "        if (ms <= budgetMs + eps &&", "        if (ms <= budgetMs + 1.0 &&"),
    ('choose: equal quality not to the cheaper', "(sameQuality && ms < bestMs - eps) || ", ""),
    ('choose: ties not to the smaller list', " || (sameQuality && sameMs && at < best))", ")"),
    ('choose: last of equals', "(sameQuality && sameMs && at < best)", "(sameQuality && sameMs && at > best)"),
    ('choose: found by the list', "    if (!found) return std::nullopt;", "    if (best.empty()) return std::nullopt;"),
    ('choose: best total ratio', "        if (ms <= budgetMs + eps &&\n            (!found || quality > bestQuality + eps", "        if (ms <= budgetMs + eps &&\n            (!found || quality / (ms + 1e-9) > bestQuality / (bestMs + 1e-9) + eps"),
    ('choose: the carry never moves on', "        while (k < at.size() && ++at[k] == effects[k].size()) at[k++] = 0u;", "        while (k < at.size() && ++at[k] == effects[k].size()) at[k] = 0u;"),
    ('choose: first effect only', "        while (k < at.size() && ++at[k] == effects[k].size()) at[k++] = 0u;", "        while (k < 1u && k < at.size() && ++at[k] == effects[k].size()) at[k++] = 0u;\n        if (k == 1u) k = at.size();"),
    # added for the FRG edition (13 November 2026), one for each rule of Steps 9 and 10 that had none. The tolerance of 0
    # is expected to pass: every test's totals are exact. The product in 32 bits is caught since Test133 checks
    # RaysFor at 65,536 by 65,536 (2^32 rays, which 32 bits wrap to 0).
    ('rays: product in 32 bits', "    return w * h * option.raysPerPixel;", "    return uint32_t(w) * uint32_t(h) * option.raysPerPixel;"),
    ('choose: one fixed cost a frame', "            ms += OptionMs(effects[k][at[k]], cost, width, height);",
     "            ms += OptionMs(effects[k][at[k]], LinearCost{0.0, cost.msPerMillionRays}, width, height) + (k == 0 ? cost.fixedMs : 0.0);"),
    ('choose: none fits, an empty list', "    if (!found) return std::nullopt;\n", ""),
    # added 22 November (review E3): 'choose: best total ratio' keeps the combination of the most total quality a millisecond;
    # this one is the shortcut of Step 4's figure, each effect in turn taking its best-ratio option that still fits.
    ('choose: best ratio first', "    std::vector<uint32_t> at(effects.size(), 0u), best;\n",
     "    {\n        std::vector<uint32_t> greedy;\n        double left = budgetMs;\n"
     "        for (const std::vector<EffectOption>& e : effects)\n        {\n            uint32_t pick = 0u;\n            double ratio = -1.0;\n"
     "            for (uint32_t i = 0u; i < e.size(); ++i)\n            {\n"
     "                const double m = OptionMs(e[i], cost, width, height), r = m > 0.0 ? e[i].quality / m : 0.0;\n"
     "                if (m <= left + 1e-9 && r > ratio) { ratio = r; pick = i; }\n            }\n"
     "            greedy.push_back(pick);\n            left -= OptionMs(e[pick], cost, width, height);\n        }\n"
     "        if (left < -1e-9) return std::nullopt;\n        return greedy;\n    }\n"
     "    std::vector<uint32_t> at(effects.size(), 0u), best;\n"),
    ('choose: no tolerance (passes)', "    const double eps = 1e-9;", "    const double eps = 0.0;"),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut133-'))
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
for t in ('TestMain', 'TestCraft', 'Test133TraceBudget'):
    subprocess.run(['cl'] + FLAGS + ['/c', f'tests\\{t}.cpp', f'/Fo:{t}.obj'], cwd=F, check=True, capture_output=True)
    TESTS.append(f'{t}.obj')


def errors(text):
    return [l.strip() for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:2]


def run(src):
    (F / 'refimpl.cpp').write_text(src, encoding='utf-8')
    c = subprocess.run(['cl'] + FLAGS + ['/c', 'refimpl.cpp', '/Fo:refimpl.obj'], cwd=F, capture_output=True, text=True,
                       errors='replace')
    if c.returncode: return 'BUILD FAILED', errors(c.stdout)
    b = subprocess.run(['cl', '/nologo', *TESTS, 'refimpl.obj', '/Fe:t.exe'] + LINK, cwd=F, capture_output=True,
                       text=True, errors='replace')
    if b.returncode: return 'BUILD FAILED', errors(b.stdout)
    p = subprocess.Popen([str(F / 't.exe'), '-r=plain'], cwd=F, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, errors='replace', env=env)
    try:
        out, _ = p.communicate(timeout=120)
    except subprocess.TimeoutExpired:                 # a loop that never ends: stop the program and all it started
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)
        p.communicate()
        return 'TIMED OUT', ['(still running after 120 s: stopped)']
    if os.environ.get('KEEP'):                        # the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(out, encoding='utf-8')
    lines = out.splitlines()
    named = []
    for i, l in enumerate(lines):
        if l.strip().startswith('FAILED'): named.append(l.strip())
        elif l.strip().startswith('CRASHED'):         # the crash, and the line the test framework printed under it
            named.append(l.strip())
            under = next((x.strip() for x in lines[i + 1:] if x.strip()), '')
            if under: named.append(under)
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{p.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


ONLY = os.environ.get('ONLY', '')
p, f = run(REF)
print(f'{"unchanged":48s} {p.split(".")[0]}  {f}', flush=True)
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p in ('BUILD FAILED', 'TIMED OUT'):
        print(f'{name:48s} {p}  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:48s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
