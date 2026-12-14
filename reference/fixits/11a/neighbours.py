"""Fixit 11a's answer says merging with one neighbour only is not enough, "measured on this same session". This runs the
course's fixit/11a-texture-heap/main.cpp with the fixed TextureHeap.hpp (fixed/), and with it changed to merge with the
range after only, then the range before only.
    python3 neighbours.py C:/home/you/gpud-course > neighbours.out      (in a shell where cl runs)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools): cl /std:c++20 /EHsc /W3, as FixIt.bat compiles,
without its debug information and crash report (/Zi, QuietCrash.cpp); the fixed run prints what fixed.txt, FixIt.bat's
run, prints. Maintainer only."""
import shutil, subprocess, sys, tempfile
from pathlib import Path
C = Path(sys.argv[1]); HERE = Path(__file__).resolve().parent
FIXED = (HERE / 'fixed' / 'TextureHeap.hpp').read_text(encoding='utf-8')
AFTER = ('        if (i + 1 < free_.size() && free_[i].offset + free_[i].size == free_[i + 1].offset) {',)
BEFORE = ('        if (i > 0 && free_[i - 1].offset + free_[i - 1].size == free_[i].offset) {',)
def without(text, start):
    """The fixed header with the if-block that starts with `start` (and its closing brace) removed."""
    assert text.count(start) == 1, start
    a = text.index(start); b = text.index('\n        }\n', a) + len('\n        }\n')
    return text[:a] + text[b:]
W = Path(tempfile.mkdtemp(prefix='fx11a-'))
shutil.copy(next((C / 'originals' / 'fixit').glob('11a-*')) / 'main.cpp', W / 'main.cpp')
for name, text in (('fixed', FIXED), ('merging with the range after only', without(FIXED, BEFORE[0])),
                   ('merging with the range before only', without(FIXED, AFTER[0]))):
    (W / 'TextureHeap.hpp').write_text(text, encoding='utf-8')
    r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', 'main.cpp', '/Fe:main.exe'], cwd=W,
                       capture_output=True, text=True, errors='replace')
    if r.returncode: print(f'{name}: did not build\n{r.stdout}'); sys.exit(1)
    out = subprocess.run([str(W / 'main.exe')], cwd=W, capture_output=True, text=True).stdout
    print(f'== {name}:'); print(out.rstrip())
shutil.rmtree(W, ignore_errors=True)
