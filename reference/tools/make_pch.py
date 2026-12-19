"""Writes frg/src/<Module>/Pch.hpp in the course: the standard headers the module's own code uses, from the answers
(lessons/*/answer/src/<Module>/*.cpp, and Reference-style files), and moves each answer's unconditional standard includes
into it. python3 make_pch.py COURSE [--answers]  (--answers also rewrites the answers' includes)"""
import re, sys, glob, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from modules import MODULES, MODULE_OF
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = sys.argv[1]; B = REF_DIR
STD = re.compile(r'^#include\s*<([a-z_0-9]+)>\s*$')   # a standard header: <vector>, <cstdint>; no slash, no .h
def top_level_std(text):
    """The standard includes outside any #if, and the lines they are on."""
    depth, found = 0, []
    for i, l in enumerate(text.split('\n')):
        s = l.strip()
        if re.match(r'#\s*if', s): depth += 1
        elif re.match(r'#\s*endif', s): depth -= 1
        elif depth == 0 and STD.match(s): found.append((i, STD.match(s).group(1)))
    return found
use = collections.defaultdict(set)
answers = sorted(glob.glob(f'{B}/lessons/*/answer/src/*/*.cpp'))
for p in answers:
    m = p.split('/')[-2]
    for _, h in top_level_std(open(p).read()): use[m].add(h)
for m in MODULES:
    hs = sorted(use[m])
    text = (f'/**\n * @file    Pch.hpp\n * @brief   The standard library headers the {m} module\'s .cpp files use: each of them starts with\n'
            f' *          #include "Pch.hpp", then the engine headers it needs. A header of the engine includes only what its\n'
            f' *          own declarations need; what an implementation needs comes from here.\n'
            f' * @details One file per module, so a build can precompile it (CMake\'s target_precompile_headers, MSVC\'s /Yu).\n'
            f' *          Add to it what your own code in {m}/ needs.\n */\n#pragma once\n\n' + ''.join(f'#include <{h}>\n' for h in hs))
    d = f'{C}/frg/src/{m}'; os.makedirs(d, exist_ok=True)
    open(f'{d}/Pch.hpp', 'w').write(text)
    print(f'{m:16s} {len(hs):2d} headers')
if '--answers' in sys.argv:
    for p in answers:
        s = open(p).read(); lines = s.split('\n')
        drop = {i for i, _ in top_level_std(s)}
        if not drop: continue
        first = min(drop)
        out = []
        for i, l in enumerate(lines):
            if i == first: out.append('#include "Pch.hpp"')
            if i in drop: continue
            out.append(l)
        t = '\n'.join(out)
        t = re.sub(r'\n{3,}', '\n\n', t)
        open(p, 'w').write(t)
    print(len(answers), 'answers rewritten')
