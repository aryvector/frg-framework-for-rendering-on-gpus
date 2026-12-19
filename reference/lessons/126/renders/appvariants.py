"""Lesson 126's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app, built and run as RunApps does (refapp.py: the reference framework, the five stages, the spec of
Apps/126a or Apps/126b). First each app as it is, then every variant.
With names given, only those variants: python appvariants.py <your course folder> NAME... >> appvariants.out 2>&1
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

def strip_dir(text, d):
    """text without the run's folder in front of a path: as given, as the app resolves it (work/scratch is a link to
    another folder), with either slash."""
    for base in {d, os.path.realpath(d)}:
        for form in {base.replace('\\', '/'), base.replace('/', '\\')}:
            text = text.replace(form + '/', '').replace(form + '\\', '')
    return text

def strip_suffix(s, suffix):
    return s[:-len(suffix)] if suffix and s.endswith(suffix) and s != suffix else s


HERE_ = HERE
ANSWER = f'{HERE_}/../answer'
COURSE = C
WORK = f'{SCRATCH_DIR}/appvariants126'
if not int(str(len(ARGS)) or 0) > int('0' or 0):
    rm(WORK)
os.makedirs(WORK, exist_ok=True)
def run_(*args):
    global OLDPWD_
    st = ps0 = 0
    d = (WORK + '/' + (args[0] if len(args) > 0 else ""))
    rm(d)
    os.makedirs(d, exist_ok=True)
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', (ANSWER + '/' + (args[1] if len(args) > 1 else "")), d], out='null')
    ps0 = st
    cp((COURSE + '/Apps/126' + (args[1] if len(args) > 1 else "") + '/expected.spec'), f'{d}/')
    print(('==== ' + (args[0] if len(args) > 0 else "")))
    ps0 = 0
    if bool((args[2] if len(args) > 2 else "")):
        sys.stdout.write(sed(cat((args[2] if len(args) > 2 else "")), [(1, 2, 'p', None)], n=True))
        ps0 = 0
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
    out = strip_dir(out, d)
    out = skip_hints(out)
    g1 = grep(out, '^$', v=True)
    sys.stdout.write(g1)
    st = (0 if g1 else 1)
    print(('exit: ' + str(ps0)))
    ps0 = 0
    g2 = grep(cat(f'{d}/Build/run.log', missing_ok=True), 'INFO  *(Pebbles|Beacon)  ')
    out = g2
    ps0 = (0 if g2 else 1)
    sys.stdout.write(sed(out, [(None, None, 's', ('^[0-9:.]* *INFO *', '', False, False)), (None, None, 's', (' *[A-Za-z]*\\.cpp:[0-9]*$', '', False, False))]))
    ids = ''
    g4 = grep(cat(f'{d}/Build/run.log', missing_ok=True), 'VUID-[A-Za-z0-9_-]*', o=True)
    out3 = g4
    out3 = sort(out3, u=True)
    out3 = out3.replace('\n', ' ')
    ids = out3.rstrip('\n')
    if bool(ids):
        print(f'VUIDs: {ids}')
        ps0 = 0
    case5 = (args[0] if len(args) > 0 else "")
    if case5 == 'reference-a' or case5 == 'reference-b' or case5 == 'a03-no-rotation' or case5 == 'a13-uniform-hemisphere' or case5 == 'b04-shadow-past-lamp' or case5 == 'b20-groups-rounded-down':
        if os.path.isfile(f'{d}/Output/RunApps/capture.png'):
            cp(f'{d}/Output/RunApps/capture.png', (HERE_ + '/' + (args[0] if len(args) > 0 else "") + '.png'))
            cp(f'{d}/Output/RunApps/capture.png', (COURSE + '/lessons/images/126-' + (args[0] if len(args) > 0 else "") + '.png'))
    if (args[1] if len(args) > 1 else "") == 'a' and os.path.isfile(f'{d}/Output/RunApps/capture.png'):
        st, out = run([sys.executable, '-c', "\nfrom PIL import Image; import sys\nim = Image.open(sys.argv[1]).convert('RGB'); n = 0\nwhile n < im.width and all(abs(a - b) <= 3 for a, b in zip(im.getpixel((n, 245)), (245, 158, 41))): n += 1\nprint('the bar: filled through x = %d' % (n - 1) if n else 'the bar: not filled at all')", f'{d}/Output/RunApps/capture.png'], out='show')
        ps0 = st
    if (args[1] if len(args) > 1 else "") == 'a' and os.path.isfile(f'{d}/Output/RunApps/capture.png'):
        st, out = run([sys.executable, '-c', "\nfrom PIL import Image; import sys\nim = Image.open(sys.argv[1]).convert('RGB')\nv = [sum(im.getpixel((x, y))) / 765.0 for y in range(132, 144) for x in range(244, 260)]\nm = sum(v) / len(v)\nprint('the grain: region (244, 132) to (260, 144), spread %.4f' % max(0.0, sum(a * a for a in v) / len(v) - m * m) ** 0.5)", f'{d}/Output/RunApps/capture.png'], out='show')
        ps0 = st
    if (args[1] if len(args) > 1 else "") == 'b' and os.path.isfile(f'{d}/Output/RunApps/capture.png'):
        st, out = run([sys.executable, '-c', "\nfrom PIL import Image; import sys\nim = Image.open(sys.argv[1]).convert('RGB'); n = 0\nwhile n < im.width and all(abs(a - b) <= 2 for a, b in zip(im.getpixel((n, 4)), (255, 219, 76))): n += 1\nprint('the bar: filled through x = %d' % (n - 1) if n else 'the bar: not filled at all')", f'{d}/Output/RunApps/capture.png'], out='show')
        ps0 = st
    rm(f'{d}/Build', f'{d}/Output')

if int(str(len(ARGS)) or 0) > int('0' or 0):
    for name in [*ARGS]:
        run_(name, name[0:1], f'{HERE_}/variants/{name}.patch')
        ps0 = 0
    sys.exit(0)
st, out = run([sys.executable, '-c', "\nimport json, sys\nprint('the validation layer:', json.load(open(sys.argv[1] + '/VkLayer_khronos_validation.json'))['layer']['api_version'], 'from', sys.argv[1])", os.environ.get('VK_LAYER_PATH', SDK.replace('\\', '/') + '/Bin')], out='show')
ps0 = st
run_('reference-a', 'a', '')
ps0 = 0
run_('reference-b', 'b', '')
ps0 = 0
for p in [*globs(f'{HERE_}/variants/*.patch')]:
    name = strip_suffix(os.path.basename(p.rstrip('/')), '.patch')
    run_(name, name[0:1], p)
    ps0 = 0
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 11d61727bb4391e736966ab35a28687c1778d4b7
