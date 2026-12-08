"""Lesson 66, Step 7: what MSVC says of a switch over an enum class (switch.cpp), compiled as TestEngine.bat compiles,
with only the warning level changed. switch.cpp misses one of the enum's values: at TestEngine.bat's /W3, at /W4, and
with warning C4062 turned on (/w14062: off by default, even at /W4); then the same switch with a `default` added, C4062
on. Last, a switch that returns in every case of the enum and has no `return` after it, at /W3.
    python switch.py > switch.out      (from a prompt where cl runs: a Developer Command Prompt for Visual Studio)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools)."""
import subprocess, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']
W = Path(tempfile.mkdtemp(prefix='switch66-'))
src = (R / 'switch.cpp').read_text(encoding='utf-8')
(W / 'switch.cpp').write_text(src, encoding='utf-8')
MORE = {
    'withdefault.cpp': ('switch.cpp with "default: return 0;" added',
                        src.replace('case U::B: return 2; }', 'case U::B: return 2; default: return 0; }')),
    'noreturn.cpp': ('every value returned, and no return after the switch',
                     src.replace('case U::B: return 2; } return 0; }', 'case U::B: return 2; case U::C: return 3; } }')),
}
for name, (what, text) in MORE.items():
    assert text != src, name
    (W / name).write_text(text, encoding='utf-8')
print('switch.cpp:')
print(src.rstrip())
print('noreturn.cpp, its last line:')
print(MORE['noreturn.cpp'][1].rstrip().splitlines()[-1])
for flags, name in ((['/W3'], 'switch.cpp'), (['/W4'], 'switch.cpp'), (['/W3', '/w14062'], 'switch.cpp'),
                    (['/W3', '/w14062'], 'withdefault.cpp'), (['/W3'], 'noreturn.cpp')):
    r = subprocess.run(['cl', *FLAGS, *flags, '/c', name], cwd=W, capture_output=True, text=True, errors='replace')
    print(f'$ cl {" ".join(flags)} /c {name}' + (f'   ({MORE[name][0]})' if name in MORE else ''))
    lines = [l.replace(str(W) + '\\', '') for l in r.stdout.splitlines() if l.strip() and l.strip() != name]
    print('\n'.join('  ' + l for l in lines) if lines else '  (no warning)')
v = subprocess.run(['cl'], capture_output=True, text=True, errors='replace')
print(next(l for l in v.stderr.splitlines() if 'Version' in l).strip())
