"""Lesson 71: the same races on the course's GPU with its subgroups made 4 lanes wide (LP_NATIVE_VECTOR_WIDTH=128,
llvmpipe's own setting; Lesson 62's width4.py). The finished reference apps (app71.py), each with every barrier in
place and then with the race of --mistake tree (App A) or --mistake subject (App B); each capture checked against the
app's expected.spec with the course's shadertool.bat, and copied here as width4-<app>-<mistake>.png.
    python width4.py <your course folder> > width4.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device; this lavapipe keeps
no shader cache, so every shader is compiled at that width. It reads the maintainer's files (the answers, frgtools),
not in your copy, so it does not ship (renders/.noship)."""
import glob, os, re, shutil
from app71 import HERE, WORK, build, start, shadertool, field


def once(x, mistake):
    out = f'{WORK}/w4-{x}-{mistake}'
    code, lines = start(f'{WORK}/{x}', ['--mistake', mistake], out, env={'LP_NATIVE_VECTOR_WIDTH': '128'})
    print(f'-- 71{x} --mistake {mistake}, subgroups made 4 wide: exit code {code}')
    for l in lines:
        if l.split()[:2] == ['INFO', 'Lanterns'] and ('subgroups of' in l or ' ring ' in l): print('   ' + field(l, 2))
    png = sorted(glob.glob(f'{out}/*_frame0000.png'))[0]
    checks = shadertool(png, f'{WORK}/{x}/expected.spec')
    i = 0
    while i < len(checks):   # a check's line wraps at about 70 columns: joined again
        l = checks[i]
        if 'pixel (' in l and i + 1 < len(checks) and checks[i + 1].strip() and 'Why this' not in checks[i + 1]:
            l += ' ' + checks[i + 1].strip(); i += 1
        if 'pixel (' in l or 'passing' in l or 'FAILED' in l:
            print('   ' + re.sub(r'   Add --verbose.*', '', l).strip())
        i += 1
    shutil.copy(png, f'{HERE}/width4-{x}-{mistake}.png')


for x in 'ab':
    if not os.path.isfile(f'{WORK}/{x}/Build/app.exe'): build(x)
once('a', 'none')
once('a', 'tree')
once('b', 'none')
once('b', 'subject')
