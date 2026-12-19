"""Lesson 102, Step 5: do the checks depend on where a fragment area starts? The specification does not say which pixels
group into an area, and the emulation lays the areas from the target's corner. Here each finished reference app is
built with the emulation's areas started 1 pixel to the right, 1 pixel down, and both, and run as RunApps does
(refapp.py: the reference framework, the five stages, the spec of Apps/102a or Apps/102b), on the course's GPU.
    python starts.py <your course folder> > starts.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Written by hand: sh2py could not convert the shell script it replaces."""
import os, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
COURSE = os.path.abspath(sys.argv[1]).replace('\\', '/')
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']
sys.stdout.reconfigure(line_buffering=True)
WORK = f'{SCRATCH_DIR}/starts102'
shutil.rmtree(WORK, ignore_errors=True)
os.makedirs(WORK)
OLD = 'return (floor(gl_FragCoord.xy / size) + 0.5) * size;'

for x, shader in (('a', 'street.frag'), ('b', 'petal.frag')):
    for sx, sy in ((1, 0), (0, 1), (1, 1)):
        d = f'{WORK}/{x}-{sx}-{sy}'
        os.makedirs(d)
        subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{x}', d],
                       stdout=subprocess.DEVNULL, check=True)
        shutil.copy(f'{COURSE}/Apps/102{x}/expected.spec', d)
        print(f'==== 102{x}, the areas started at pixel ({sx}, {sy})')
        path = f'{d}/Source/Shaders/{shader}'
        text = open(path, encoding='utf-8').read()
        if text.count(OLD) != 1:
            print('the line to change was not found once')
            continue
        new = (f'const vec2 start = vec2({sx}.0, {sy}.0); '
               'return (floor((gl_FragCoord.xy - start) / size) + 0.5) * size + start;')
        with open(path, 'w', encoding='utf-8', newline='') as f:
            f.write(text.replace(OLD, new))
        print('changed line: ' + new)
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            code, out = refapp(d, [], COURSE)
        for p in (d, os.path.realpath(d).replace('\\', '/')):
            out = out.replace(p + '/', '').replace(p + '\\', '')
        sys.stdout.write(''.join(l + '\n' for l in out.splitlines() if l.strip()))
        print(f'exit: {code}')
shutil.rmtree(WORK, ignore_errors=True)
