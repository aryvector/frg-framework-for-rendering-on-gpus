"""Lesson 71's two apps, run as RunApps runs them (refapp.py: the reference framework, the five stages, the spec
of Apps/71a or Apps/71b), with the reference framework: first each finished app as it is; then each with every value
of its --mistake option, the races put in on purpose; then every mistake of variants/*.patch (written by
make_variants.py), made in the finished app, some of them run with the option their patch names ("Run with:").
`set PART=refs`, `set PART=a` or `set PART=b` first runs one part only (the references and their --mistake runs; App A's patches; App B's),
for a run made in pieces, each appended to appvariants.out in that order; no PART runs all three.
    python appvariants.py <your course folder> > appvariants.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import fnmatch, os, re, shutil, subprocess, sys
import glob as globmod
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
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

def head(text, k):
    return ''.join(l + '\n' for l in text.splitlines()[:k])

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
    """rm -rf: files and folders; missing ones are no error."""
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


PART = os.environ.get('PART', '') or 'all'
HERE_ = HERE
ANSWER = f'{HERE_}/../answer'
COURSE = C
WORK = f'{SCRATCH_DIR}/appvariants71'
os.makedirs(WORK, exist_ok=True)
def run_(*args):
    global OLDPWD_
    st = ps0 = 0
    d = (WORK + '/' + (args[0] if len(args) > 0 else ""))
    rm(d)
    os.makedirs(d, exist_ok=True)
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', (ANSWER + '/' + (args[1] if len(args) > 1 else "")), d], out='null')
    ps0 = st
    cp((COURSE + '/Apps/71' + (args[1] if len(args) > 1 else "") + '/expected.spec'), f'{d}/')
    print(('==== ' + (args[0] if len(args) > 0 else "")))
    ps0 = 0
    if bool((args[2] if len(args) > 2 else "")):
        sys.stdout.write(sed(cat((args[2] if len(args) > 2 else "")), [(('re', '^Mistake: '), None, 'p', None), (('re', '^Topic: '), None, 'p', None), (('re', '^Run with: '), None, 'p', None)], n=True))
        ps0 = 0
        st, out = run(['git', 'apply', '-p1', '--whitespace=nowarn', (args[2] if len(args) > 2 else "")], out='show', cwd=d)
        ps0 = st
        if st != 0:
            print('the patch does not apply')
            ps0 = 0
            return
    elif bool((args[3] if len(args) > 3 else "")):
        print(('Run with: ' + (args[3] if len(args) > 3 else "")))
        ps0 = 0
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [*(args[3] if len(args) > 3 else "").split()], C)
        out = text
    ps0 = code
    # the run's folder, also as Windows resolves the folder (in case of a junction): no account name in the output
    out = out.replace(d + '/', '').replace(os.path.realpath(d).replace(chr(92), '/') + '/', '')
    out = skip_hints(out)
    g1 = grep(out, '^$', v=True)
    sys.stdout.write(g1)
    st = (0 if g1 else 1)
    print(('exit: ' + str(ps0)))
    ps0 = 0
    g2 = grep(cat(f'{d}/Build/run.log', missing_ok=True), ' ring ')
    out = g2
    ps0 = (0 if g2 else 1)
    sys.stdout.write(sed(out, [(None, None, 's', ('^[0-9:.]* *INFO *', '', False, False)), (None, None, 's', (' *Lanterns\\.cpp:[0-9]*$', '', False, False))]))
    case3 = (args[0] if len(args) > 0 else "")
    if fnmatch.fnmatchcase(case3, 'reference-a*') or fnmatch.fnmatchcase(case3, 'reference-b*'):
        cp(f'{d}/Output/RunApps/capture.png', (HERE_ + '/' + (args[0] if len(args) > 0 else "") + '.png'))

if (PART == 'all' or PART == 'refs'):
    run_('reference-a', 'a', '', '')
    ps0 = 0
    run_('reference-b', 'b', '', '')
    ps0 = 0
    for m in ['scene', 'tiles', 'mean', 'tree']:
        run_(f'reference-a-{m}', 'a', '', f'--mistake {m}')
        ps0 = 0
    for m in ['subject', 'detector', 'total']:
        run_(f'reference-b-{m}', 'b', '', f'--mistake {m}')
        ps0 = 0
for p in [*globs(f'{HERE_}/variants/*.patch')]:
    name = strip_suffix(os.path.basename(p.rstrip('/')), '.patch')
    if not (PART == 'all' or PART == name[0:1]):
        continue
    if not (not (os.environ.get('ONLY', '') or '') or name == os.environ.get('ONLY', '')):
        continue
    rm(f'{WORK}/{name}')
    out4 = sed(cat(p), [(None, None, 's', ('^Run with: ', '', False, True))], n=True)
    out4 = head(out4, 1)
    run_(name, name[0:1], p, out4.rstrip('\n'))
    ps0 = 0
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 6dc758c0fa82977be773212b96f670275546fddd
