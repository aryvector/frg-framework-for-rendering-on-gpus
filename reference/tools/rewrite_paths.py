"""Rewrites the engine's old flat paths in prose and comments to the module layout (job A, 11 November).
    frg/include/frg/X.hpp -> frg/include/<Module>/X.hpp      src/X.cpp -> src/<Module>/X.cpp (also with backslashes)
    "frg/X.hpp", <frg/X.hpp> -> <Module/X.hpp>
Only names in tools/modules.py are touched (shadertool's src/ShaderCheck.cpp is not the engine's).
Usage: rewrite_paths.py [--dry] FILE...     prints each file changed and how many paths."""
import re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from modules import MODULE_OF
def sub(t):
    n = 0
    def f(fmt):
        def g(m):
            nonlocal n
            name = m.group('n')
            if name not in MODULE_OF: return m.group(0)
            n += 1
            return fmt.format(M=MODULE_OF[name], n=name, s=m.groupdict().get('s') or '/')
        return g
    t = re.sub(r'include(?P<s>[/\\])frg[/\\](?P<n>\w+)\.hpp', f('include{s}{M}{s}{n}.hpp'), t)
    t = re.sub(r'(?<!\w)src(?P<s>[/\\])(?P<n>\w+)\.cpp', f('src{s}{M}{s}{n}.cpp'), t)
    t = re.sub(r'"frg/(?P<n>\w+)\.hpp"|<frg/(?P<n2>\w+)\.hpp>', lambda m: sub_inc(m), t)
    return t, n
def sub_inc(m):
    name = m.group('n') or m.group('n2')
    return f'<{MODULE_OF[name]}/{name}.hpp>' if name in MODULE_OF else m.group(0)
total = 0
for a in sys.argv[1:]:
    if a == '--dry': continue
    p = Path(a); t = p.read_text(encoding='utf-8')
    new, n = sub(t)
    k = len(re.findall(r'"frg/\w+\.hpp"|<frg/\w+\.hpp>', t)) - len(re.findall(r'"frg/\w+\.hpp"|<frg/\w+\.hpp>', new))
    if new != t:
        total += 1
        print(f'  {p}: {n} paths, {k} includes')
        if '--dry' not in sys.argv: p.write_text(new, encoding='utf-8')
print(f'  {total} files changed')
