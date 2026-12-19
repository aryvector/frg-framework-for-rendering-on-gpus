"""Lesson 96's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app (or in the state after the step its "Step:" line names), built and run as RunApps does (refapp.py: the
reference framework, the five stages, the spec of Apps/96a or Apps/96b). First each app as it is, then every variant;
last, two pictures set side by side (the sampler's own anisotropy against one sample).
    python appvariants.py <your course folder> > appvariants.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import os, re, shutil, subprocess, sys
import glob as globmod
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
ARGS = sys.argv[2:]
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
OLDPWD = os.getcwd().replace('\\', '/')
st = ps0 = 0   # the last exit status, and that of the first command of the last pipe
sys.stdout.reconfigure(line_buffering=True)

def put(text, out):
    """Output to where a redirection sends it: None hands it back, 'show' prints it, 'err' to the errors, 'null'
    drops it, (file, mode) writes it."""
    if out is None: return text
    if out == 'show': sys.stdout.write(text)
    elif out == 'err': sys.stderr.write(text)
    elif out != 'null':
        with open(out[0], out[1], encoding='utf-8', newline='') as f: f.write(text)   # \n, not \r\n
    return ''

def one_file():
    """True when this script's output and its errors go to one file (python x.py > x.out 2>&1), not redirected inside
    it."""
    if sys.stdout is not sys.__stdout__ or sys.stderr is not sys.__stderr__: return False
    try: a, b = os.fstat(sys.stdout.fileno()), os.fstat(sys.stderr.fileno())
    except (OSError, ValueError): return False
    return a.st_ino != 0 and os.path.samestat(a, b)

def run(argv, out=None, err=None, merge=False, stdin=None, cwd=None, timeout=None):
    """Runs a program, as put() places its output. err: None lets its errors through, 'null' drops them, (file, mode)
    writes them; merge sends them with its output (2>&1). Exit code 124 when stopped after `timeout` seconds.
    Returns (exit code, output)."""
    sys.stdout.flush(); sys.stderr.flush()
    # errors let through to the file the output goes to as well: one pipe for both keeps the program's order (its
    # output is read whole, so its errors would come first), with \r\n read as \n as before
    if out in ('show', 'err') and err is None and one_file(): merge = True
    e = open(err[0], err[1], encoding='utf-8') if isinstance(err, tuple) else None
    p = subprocess.Popen(argv, cwd=cwd, stdin=subprocess.PIPE if stdin is not None else subprocess.DEVNULL,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT if merge else e or
                         (subprocess.DEVNULL if err == 'null' else None), text=True, encoding='utf-8', errors='replace')
    try:
        text, _ = p.communicate(stdin, timeout=timeout); code = p.returncode
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)
        text, _ = p.communicate(); code = 124
    if e: e.close()
    return code, put(text, out)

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

def tail(text, k, from_k=False):
    """The last k lines; from_k: the lines from line k on (tail -n +k)."""
    lines = text.splitlines()
    return ''.join(l + '\n' for l in (lines[max(k - 1, 0):] if from_k else lines[-k:] if k else []))

def sort(text, u=False, numeric=False, reverse=False):
    """The C locale's sort order: numeric compares the leading number (none: 0), equal numbers by the whole line; u keeps
    the first line, in the input's order, of each run of equal keys (with numeric: equal numbers)."""
    def num(l):
        m = re.match(r'[ \t]*(-?(\d+\.?\d*|\.\d+))', l)
        return float(m.group(1)) if m else 0.0
    key = num if numeric else None
    if u: lines = sorted(text.splitlines(), key=key, reverse=reverse)   # stable: the first of equal keys leads
    else: lines = sorted(text.splitlines(), key=(lambda l: (num(l), l)) if numeric else None, reverse=reverse)
    key = key or (lambda l: l)
    return ''.join(l + '\n' for i, l in enumerate(lines) if not (u and i and key(l) == key(lines[i - 1])))

def globs(pattern):
    """A word with * or ?: the paths it matches, in order, or itself when it matches none."""
    return [p.replace('\\', '/') for p in sorted(globmod.glob(pattern))] or [pattern]

def cp(src, dst, r=False):
    """cp [-r]: dst may be a folder; 'src/.' copies a folder's contents."""
    if src.endswith('/.'): shutil.copytree(src[:-2], dst, dirs_exist_ok=True); return
    target = os.path.join(dst, os.path.basename(src.rstrip('/'))) if os.path.isdir(dst) else dst
    if os.path.isdir(src):
        if not r: raise SystemExit(f'cp: {src} is a folder')
        shutil.copytree(src, target, dirs_exist_ok=True)
    else: shutil.copy(src, target)

def rm(*paths):
    """Deletes files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)

def skip_hints(text):
    """refapp's lines without the paragraphs under a failed check (Why this matters, Hint)."""
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False; out.append(l)
    return ''.join(l + '\n' for l in out)

def strip_suffix(s, suffix):
    return s[:-len(suffix)] if suffix and s.endswith(suffix) and s != suffix else s


HERE_ = HERE
ANSWER = f'{HERE_}/../answer'
COURSE = C
WORK = f'{SCRATCH_DIR}/appvariants96'
if not int(str(len(ARGS)) or 0) > int('0' or 0):
    rm(WORK)
os.makedirs(WORK, exist_ok=True)
def run_(*args):
    global OLDPWD_
    st = ps0 = 0
    d = (WORK + '/' + (args[0] if len(args) > 0 else ""))
    step = ''
    os.makedirs(d, exist_ok=True)
    if bool((args[2] if len(args) > 2 else "")):
        out1 = sed(cat((args[2] if len(args) > 2 else "")), [(None, None, 's', ('^Step: ', '', False, True))], n=True)
        step = out1.rstrip('\n')
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', (ANSWER + '/' + (args[1] if len(args) > 1 else "")), d, *step.split()], out='null')
    ps0 = st
    cp((COURSE + '/Apps/96' + (args[1] if len(args) > 1 else "") + '/expected.spec'), f'{d}/')
    print(('==== ' + (args[0] if len(args) > 0 else "")))
    ps0 = 0
    if bool((args[2] if len(args) > 2 else "")):
        sys.stdout.write(sed(cat((args[2] if len(args) > 2 else "")), [(1, 3, '{', [(('re', '^---'), None, 'q', None), (None, None, 'p', None)])], n=True))
        ps0 = 0
        g2 = grep(cat((args[2] if len(args) > 2 else "")), '^--- ')
        sys.stdout.write('')
        ps0 = (0 if g2 else 1)
        st = (0 if g2 else 1)
        if st == 0:
            st, out = run(['git', 'apply', '-p1', '--whitespace=nowarn', (args[2] if len(args) > 2 else "")], out='show', cwd=d)
            ps0 = st
            if st != 0:
                print('the patch does not apply')
                ps0 = 0
                return
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], C)
        out = text
    ps0 = code
    # the app's folder as given and as Windows resolves it (in case a folder on the way is a junction): the log names the second
    for p in (d, os.path.realpath(d).replace('\\', '/')):
        out = out.replace(p + '/', '').replace(p + '\\', '').replace(p.replace('/', '\\') + '\\', '')
    out = skip_hints(out)
    g3 = grep(out, '^$', v=True)
    sys.stdout.write(g3)
    st = (0 if g3 else 1)
    print(('exit: ' + str(ps0)))
    ps0 = 0
    g4 = grep(cat(f'{d}/Build/run.log', missing_ok=True), 'Tiles .* materials and the missing|Tiles .* tiles, |Mosaic .* stones in a BC1|Mosaic .* tesserae, ')
    out = g4
    ps0 = (0 if g4 else 1)
    out = tail(out, 2)
    sys.stdout.write(sed(out, [(None, None, 's', ('^[0-9:.]* *INFO *', '', False, False)), (None, None, 's', (' *[A-Za-z]*\\.cpp:[0-9]*$', '', False, False))]))
    ids = ''
    g6 = grep(cat(f'{d}/Build/run.log', missing_ok=True), 'VUID-[A-Za-z0-9_-]*', o=True)
    out5 = g6
    out5 = sort(out5, u=True)
    out5 = out5.replace('\n', ' ')
    ids = out5.rstrip('\n')
    if bool(ids):
        print(f'VUIDs: {ids}')
        ps0 = 0
    case7 = (args[0] if len(args) > 0 else "")
    if case7 == 'reference-a' or case7 == 'reference-b':
        cp(f'{d}/Output/RunApps/capture.png', (HERE_ + '/' + (args[0] if len(args) > 0 else "") + '.png'))
    elif True:
        if os.path.isfile(f'{d}/Output/RunApps/capture.png'):
            st, out = run([sys.executable, f'{HERE_}/unlike.py', (HERE_ + '/reference-' + (args[1] if len(args) > 1 else "") + '.png'), f'{d}/Output/RunApps/capture.png'], out='show')
            ps0 = st
    rm(f'{d}/Build')

if int(str(len(ARGS)) or 0) > int('0' or 0):
    for name in [*ARGS]:
        run_(name, name[0:1], f'{HERE_}/variants/{name}.patch')
        ps0 = 0
    sys.exit(0)
run_('reference-a', 'a', '')
ps0 = 0
run_('reference-b', 'b', '')
ps0 = 0
for p in [*globs(f'{HERE_}/variants/*.patch')]:
    name = strip_suffix(os.path.basename(p.rstrip('/')), '.patch')
    run_(name, name[0:1], p)
    ps0 = 0
print("==== a35 against a30: the sampler's own anisotropy of 16 against no anisotropy, both one sample through textureGrad")
ps0 = 0
st, out = run([sys.executable, f'{HERE_}/unlike.py', f'{WORK}/a30-one-sample/Output/RunApps/capture.png', f'{WORK}/a35-sampler-anisotropy/Output/RunApps/capture.png'], out='show')
ps0 = st
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: dd1e443dbb96174e9e23b3c368458ccabbfab50a
