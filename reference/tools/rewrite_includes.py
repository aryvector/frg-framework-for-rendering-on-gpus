"""Rewrites #include "frg/X.hpp" and <frg/X.hpp> to <Module/X.hpp> (<Frg.hpp> for the umbrella) in the files given or
under the folders given. Prints how many files and lines changed. python3 rewrite_includes.py PATH..."""
import re, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from modules import path_of, MODULE_OF
KNOWN = set(MODULE_OF) | {'Frg'}
INC = re.compile(r'#(\s*)include(\s*)["<]frg/(\w+)\.hpp[">]')
EXT = ('.cpp', '.hpp', '.h', '.cc', '.inl', '.comp', '.frag', '.py', '.sh', '.bat', '.txt', '.json', '.md', '.in')
files = lines = 0
def fix(p):
    global files, lines
    try: s = open(p, encoding='utf-8').read()
    except (UnicodeDecodeError, IsADirectoryError): return
    n = len(INC.findall(s))
    if not n: return
    t = INC.sub(lambda m: f'#{m.group(1)}include{m.group(2)}<{path_of(m.group(3))}>' if m.group(3) in KNOWN else m.group(0), s)
    with open(p, 'w', encoding='utf-8', newline='') as f: f.write(t)
    files += 1; lines += n
for a in sys.argv[1:]:
    if os.path.isfile(a): fix(a); continue
    for root, dirs, fs in os.walk(a):
        dirs[:] = [d for d in dirs if d not in ('build', 'cache', '.git', 'node_modules', '__pycache__')]
        for f in fs:
            if f.endswith(EXT) and not f.endswith('.html'): fix(os.path.join(root, f))
print(f'{files} files, {lines} includes rewritten')
