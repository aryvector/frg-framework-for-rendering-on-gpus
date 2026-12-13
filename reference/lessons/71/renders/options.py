"""Lesson 71: the apps' option --mistake as the command line sees it: --help's lines for it, and a name not in its table.
Uses the finished reference apps that repeat.py builds (run repeat.py first).
    python options.py <your course folder> > options.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe. It
reads the maintainer's files (the answers, frgtools), not in your copy, so it does not ship (renders/.noship)."""
import os, sys
from app71 import WORK, start, field

for x in 'ab':
    if not os.path.isfile(f'{WORK}/{x}/Build/app.exe'):
        print('run repeat.py first'); sys.exit(1)
    print(f'== 71{x} --help, the lines about --mistake')
    code, lines = start(f'{WORK}/{x}', ['--help'], f'{WORK}/options-{x}')
    print(f'exit code {code}')
    for i, l in enumerate(lines):   # grep -A2 -- --mistake, with -- between groups apart
        if '--mistake' in l:
            print('\n'.join(lines[i:i + 3]))
    print(f'== 71{x} --mistake nothing')
    code, lines = start(f'{WORK}/{x}', ['--mistake', 'nothing'], f'{WORK}/options-{x}')
    print(f'exit code {code}')
    for l in lines: print(field(l, 2))
