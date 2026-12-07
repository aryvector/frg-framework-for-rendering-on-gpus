"""Checks that no page, script or document still names the engine's old flat layout.

    python tools/check_layout.py          exit 1 and list each mention found

The headers live in frg/include/<Module>/X.hpp and are included as <Module/X.hpp>; an implementation lives in
frg/src/<Module>/X.cpp. Flagged: frg/include/frg/..., "frg/X.hpp" or <frg/X.hpp>, a bare frg/X.hpp, and src/X.cpp
without its module folder, for any X that is an engine header. Names that are not engine headers (shadertool's
src/ShaderCheck.cpp, an app's main.cpp) are left alone.
"""
import re, sys
from pathlib import Path
from readpage import read_page
root = Path(__file__).resolve().parent.parent
inc = root / 'frg' / 'include'
ENGINE = {p.stem for p in inc.glob('*/*.hpp')}
PATTERNS = [
    re.compile(r'include[/\\]frg[/\\](\w+)\.hpp'),
    re.compile(r'(?<![\w/\\.])frg/(\w+)\.hpp'),
    re.compile(r'(?<!\w)src[/\\](\w+)\.cpp'),
]
SKIP_DIRS = {'build', 'progress', '__pycache__', '.git'}
SKIP_FILES = {'STATUS.md', 'STATUS.html', 'check_layout.py'}     # STATUS is the course's history: it names the old layout
EXT = {'.html', '.md', '.sh', '.bat', '.py', '.cpp', '.hpp', '.txt', '.js', '.json', '.spec', '.cmake'}
found = []
for p in sorted(root.rglob('*')):
    if not p.is_file() or p.suffix not in EXT and p.name != 'CMakeLists.txt': continue
    if SKIP_DIRS & set(p.relative_to(root).parts) or p.name in SKIP_FILES: continue
    text = read_page(p, encoding='utf-8', errors='replace')
    for n, line in enumerate(text.split('\n'), 1):
        for pat in PATTERNS:
            for m in pat.finditer(line):
                if m.group(1) in ENGINE:
                    found.append(f'    {p.relative_to(root)}:{n}: {m.group(0)}')
if found:
    print("\n".join(found[:int(sys.argv[1]) if len(sys.argv) > 1 else 200]))
    sys.exit(f'  layout: {len(found)} mentions of the old flat layout (frg/include/frg, frg/X.hpp, src/X.cpp)')
print(f'  layout: no mention of the old flat layout ({len(ENGINE)} engine headers)')
