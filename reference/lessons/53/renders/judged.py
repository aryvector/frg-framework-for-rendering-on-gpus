"""Lesson 53: MyTests.cpp files that are not the answer, each judged by JudgeTests.bat 53 against the reference engine,
as the learner's would be. Each one's whole judge output is printed under a "== name" line.
    python judged.py <the course folder> > judged.out      (Git Bash with the maintainer's env.sh: cl and the SDK)
  loose      the answer with two checks loosened: a code one either way of the rounded exact value, a mean within one
             percent (Step 5)
  retitle    the answer with every title renamed "Renamed: ...": does the judge find the tests by their titles? (Step 7)
  exposure1  the answer, with the nearest-code test run at exposure 1 instead of 1.5 (Step 8)
  lround     the answer, with the nearest-code test checking code == std::lround(r), no slack (Step 8)
  seed209    the answer, with the mean test's seed 209 instead of 54: a last value of 0.019 (seeds.out; Step 10)
  n4096      the answer, with the mean test on 4096 values instead of 256 (Step 10)
  no255      the answer, with the histogram test's codes and checks from 0 to 254, without 255 (Step 11)
It reads the maintainer's reference engine and the lesson's answer, and imports frgtools: not in your copy, so it does
not ship (renders/.noship); judged.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]).resolve()
H = Path(REF_DIR)
ANSWER = (H / 'lessons' / '53' / 'answer' / 'MyTests.cpp').read_text(encoding='utf-8')


def changed(*pairs, text=None):
    """The answer with pieces of text changed: (old, new, how many times old must occur)."""
    text = ANSWER if text is None else text
    for old, new, times in pairs:
        assert text.count(old) == times, (old, text.count(old))
        text = text.replace(old, new)
    return text


# The nearest-code test, from its title to the next test: exposure1 changes its 1.5f only, not the other tests'.
start = ANSWER.index('FRG_TEST("TonemapToUnorm8 writes the code nearest the exact one"')
end = ANSWER.index('FRG_TEST("TonemapToUnorm8 writes 0 and 255 exactly at the ends"')
NEAREST = ANSWER[start:end]
assert NEAREST.count('1.5f') == 3
VERSIONS = [
    ('loose', changed(('if (std::abs(double((*codes)[i]) - r) > 0.5 + slack && wrong++ == 0u) first = i;',
                       'if (std::abs(double((*codes)[i]) - std::round(r)) > 1.0 && wrong++ == 0u) first = i;   // LOOSE: one code either way', 1),
                      ('CHECK_MESSAGE(std::abs(double(*mean) - exact) <= bound,',
                       'CHECK_MESSAGE(std::abs(double(*mean) - exact) <= 0.01 * exact,   /* LOOSE: one percent */', 1))),
    ('retitle', changed(('FRG_TEST("', 'FRG_TEST("Renamed: ', 4))),
    ('exposure1', changed((NEAREST, NEAREST.replace('1.5f', '1.0f').replace('" x 1.5 gave "', '" x 1 gave "'), 1))),
    ('lround', changed(('if (std::abs(double((*codes)[i]) - r) > 0.5 + slack && wrong++ == 0u) first = i;',
                        'if (int((*codes)[i]) != std::lround(r) && wrong++ == 0u) first = i;   // no slack', 1))),
    ('seed209', changed(('Values(256u, 8.0f, 54u)', 'Values(256u, 8.0f, 209u)', 1))),
    ('n4096', changed(('Values(256u, 8.0f, 54u)', 'Values(4096u, 8.0f, 54u)', 1))),
    ('no255', changed(('for (uint32_t c = 0; c < 256u; ++c)', 'for (uint32_t c = 0; c < 255u; ++c)', 2))),
]

W = Path(tempfile.mkdtemp(prefix='judged53-'))
shutil.copytree(C, W / 'course', ignore=shutil.ignore_patterns('build', '.frg'))
shutil.copytree(H / 'engine_reference' / 'include', W / 'course' / 'frg' / 'include', dirs_exist_ok=True)
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()   # the reference stands in for frg/src/<Module>/*.cpp
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
D = next((W / 'course' / 'testing').glob('53-*'))
only = sys.argv[2:]   # names to run; all when none
for name, text in VERSIONS:
    if only and name not in only: continue
    (D / 'MyTests.cpp').write_text(text, encoding='utf-8')
    r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), '53'], cwd=W / 'course', capture_output=True,
                       text=True, errors='replace', env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
    print(f'== {name}: JudgeTests.bat 53, exit code {r.returncode}')
    # From the judge's [1/4] line on: the lines before it name this machine's compiler folder.
    lines = (r.stdout + r.stderr).splitlines()
    start = next((i for i, l in enumerate(lines) if l.startswith('[1/4]')), 0)
    print('\n'.join(l.rstrip() for l in lines[start:]).rstrip())
    print()
shutil.rmtree(W, ignore_errors=True)
