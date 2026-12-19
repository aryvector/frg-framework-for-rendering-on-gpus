"""What the validation layer named in each run of appvariants.py: every VUID and hazard in the run's own log (the lines
of appvariants.out are cut at the terminal's width), with how many times, run by run.
Reads the runs' folders, work/scratch/appvariants75/<run>/Build/run.log, as the last appvariants.py left them.
    python vuids.py > vuids.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Converted by
sh2py.py from the script of the same name."""
import os, re, sys
import glob as globmod
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
st = 0   # the last exit status
sys.stdout.reconfigure(line_buffering=True)

def cat(*paths, missing_ok=False):
    """The files' text, one after another."""
    text = ''
    for p in paths:
        if missing_ok and not os.path.isfile(p): continue
        with open(p, encoding='utf-8', errors='replace') as f: text += f.read()
    return text

def grep(text, pattern, v=False, c=False, o=False, m=None, n=False, after=0, flags=0):
    """The lines of text that match (v: that do not), or how many (c), or each match (o); at most m matches; n puts
    each line's number in front; after: that many lines after each match, groups apart marked by --."""
    rx, out, hits, last, left = re.compile(pattern, flags), [], 0, None, 0
    for i, line in enumerate(text.splitlines()):
        if bool(rx.search(line)) != v and (m is None or hits < m):
            hits += 1
            if o: out += [x.group(0) for x in rx.finditer(line) if x.group(0)]; continue
            if after and last is not None and i > last + 1: out.append('--')
            out.append(f'{i + 1}:{line}' if n else line); last, left = i, after
        elif left:
            out.append(f'{i + 1}-{line}' if n else line); last, left = i, left - 1
        elif m is not None and hits >= m: break
    return f'{hits}\n' if c else ''.join(l + '\n' for l in out)

def sed(text, cmds, n=False):
    """sed on text. cmds: (address, address, command, argument); an address is None, a line number, '$' or
    ('re', pattern); the commands are s (pattern, replacement, every match, print), d, p, q and { (a list)."""
    lines, out, inside = text.splitlines(), [], {}
    def at(a, i, line):
        return a == i + 1 or (a == '$' and i == len(lines) - 1) or (isinstance(a, tuple) and re.search(a[1], line))
    def apply(cmds, i, line, depth):
        for k, (a1, a2, c, arg) in enumerate(cmds):
            if a1 is not None:
                key = (id(cmds), k)   # each {} block its own ranges
                if a2 is None:
                    if not at(a1, i, line): continue
                elif inside.get(key):
                    if at(a2, i, line) or (isinstance(a2, int) and i + 1 >= a2): inside[key] = False
                elif at(a1, i, line): inside[key] = not (isinstance(a2, int) and i + 1 >= a2) and not (
                        isinstance(a2, tuple) and False)
                else: continue
            if c == '{':
                line, act = apply(arg, i, line, depth + 1)
                if act: return line, act
            elif c == 's':
                line, count = re.subn(arg[0], arg[1], line, count=0 if arg[2] else 1)
                if count and arg[3]: out.append(line)
            elif c == 'p': out.append(line)
            elif c in 'dq': return line, c
        return line, None
    for i, line in enumerate(lines):
        line, act = apply(cmds, i, line, 0)
        if act == 'd': continue
        if not n: out.append(line)
        if act == 'q': break
    return ''.join(l + '\n' for l in out)

def sort(text, u=False, numeric=False, reverse=False):
    """GNU sort in the C locale: numeric compares the leading number (none: 0), equal numbers by the whole line; u keeps
    the first line, in the input's order, of each run of equal keys (with numeric: equal numbers)."""
    def num(l):
        m = re.match(r'[ \t]*(-?(\d+\.?\d*|\.\d+))', l)
        return float(m.group(1)) if m else 0.0
    key = num if numeric else None
    if u: lines = sorted(text.splitlines(), key=key, reverse=reverse)   # stable: the first of equal keys leads
    else: lines = sorted(text.splitlines(), key=(lambda l: (num(l), l)) if numeric else None, reverse=reverse)
    key = key or (lambda l: l)
    return ''.join(l + '\n' for i, l in enumerate(lines) if not (u and i and key(l) == key(lines[i - 1])))

def uniq(text, c=False):
    out = []
    for l in text.splitlines():
        if out and out[-1][1] == l: out[-1][0] += 1
        else: out.append([1, l])
    return ''.join((f'{k:7} {l}' if c else l) + '\n' for k, l in out)

def globs(pattern):
    """A word with * or ?: the paths it matches, in order, or itself when it matches none."""
    return [p.replace('\\', '/') for p in sorted(globmod.glob(pattern))] or [pattern]


W = f'{SCRATCH_DIR}/appvariants75'
for d in [*globs(f'{W}/*/')]:
    name = os.path.basename(d.rstrip('/'))
    g2 = grep(cat(f'{d}/Build/run.log', missing_ok=True), 'VUID-[A-Za-z0-9_-]*|SYNC-HAZARD-[A-Z_-]*', o=True)
    out1 = g2
    out1 = sort(out1)
    out1 = uniq(out1, c=True)
    out1 = sed(out1, [(None, None, 's', ('^ *', '    ', False, False))])
    ids = out1.rstrip('\n')
    if bool(ids):
        print(name)
        print(ids)
sys.exit(0)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 432121f1258d1d0e5a764e9639dceb541059adeb
