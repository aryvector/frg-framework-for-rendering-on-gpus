# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 133's mutations: each one change to the reference engine's Lesson 133 code; Test133TraceBudget.cpp must catch
every one, except those the page calls checked only by reading them.
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test133TraceBudget) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 133 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died and took the tests after it with it; MISSED
when nothing failed; BUILD FAILED when it does not compile. Every rule of the page's Steps 8 to 10 has at least one
mutation below; the last four were added for the FRG edition (13 November 2026), and 'choose: best ratio first' on
22 November. Under each caught mutation, the first failing test's own lines (its check, and the message it gives)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test133TraceBudget'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or '')), ''
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr), ''
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', [], ''
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    failed = [l.strip() for l in lines if l.strip().startswith('FAILED')]
    says = []                                         # the first failure's own lines: its check and its message
    at = next((k for k, l in enumerate(lines) if l.strip().startswith('FAILED')), None)
    for l in (lines[at + 1:] if at is not None else []):
        if not l.strip(): break
        says.append(l.strip())
    return passing, failed, ' '.join(says)


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    if p.startswith('TIMED OUT'): return p
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f, _ = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f, says = run(REF.replace(a, b))
    v = verdict(p, f)
    shown = p.split(".")[0] if v in ('CAUGHT', 'MISSED', 'CRASHED') else ''
    print(f'{name:40s} {v} {shown}  {f}', flush=True)
    if says: print(f'{"":40s}   the first failure says: {says}', flush=True)
shutil.rmtree(W)
