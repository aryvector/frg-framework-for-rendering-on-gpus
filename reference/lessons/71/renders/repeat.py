"""Lesson 71: each race put in on purpose, three runs each, as the learner makes them: the finished reference app (built
with the reference framework, app71.py) started with --mistake, then its capture checked against the app's
expected.spec with the course's shadertool.bat. Prints, for each run: the exit code; each hazard the validation layer
reported (its kind, the call and the resource), and in the first run each report whole; App B's report; the capture's
MD5; and the checks' summary line.
    python repeat.py <your course folder> > repeat.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the answers, frgtools), not in your copy, so it does not ship (renders/.noship)."""
import glob, re, textwrap
from app71 import WORK, build, start, shadertool, md5, field, layer_errors

HAZARD = re.compile(r'^(.*hazard detected\. Shader stage [A-Z_]+ [a-z ]+ Vk[A-Za-z]+) 0x[0-9a-f]+(\[[a-z]+\])?')


def once(x, mistake, run):
    out = f'{WORK}/{x}-{mistake}-{run}'
    code, lines = start(f'{WORK}/{x}', ['--mistake', mistake], out)
    print(f'-- 71{x} --mistake {mistake}, run {run}: exit code {code}')
    errors = layer_errors(lines)
    for e in errors:
        m = HAZARD.match(e[0])
        if m: print('   ' + m.group(1) + (m.group(2) or ''))
    if run == 1:   # the first run's reports in full, handles as 0x...
        for e in errors:
            for l in e:
                for w in textwrap.wrap(re.sub(r'0x[0-9a-f]+', '0x...', l), 100, break_on_hyphens=False):
                    print('      ' + w)
    for l in lines:
        if ' ring ' in l and l.split()[:2] == ['INFO', 'Lanterns']: print('   ' + field(l, 2))
    pngs = sorted(glob.glob(f'{out}/*_frame0000.png'))
    if pngs:
        print(f'   capture {md5(pngs[0])}')
        for l in shadertool(pngs[0], f'{WORK}/{x}/expected.spec'):
            if 'passing' in l: print('   ' + re.sub(r'   Add --verbose.*', '', l).strip())


for x in 'ab':
    build(x)
for m in ['none', 'scene', 'tiles', 'mean', 'tree']:
    for r in (1, 2, 3): once('a', m, r)
for m in ['none', 'subject', 'detector', 'total']:
    for r in (1, 2, 3): once('b', m, r)
