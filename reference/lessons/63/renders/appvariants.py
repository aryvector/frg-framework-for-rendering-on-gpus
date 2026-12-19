"""Lesson 63's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app, built and run as RunApps does (refapp.py: the reference framework, the five stages, the spec of
Apps/63a or Apps/63b). First each app as it is, then each at subgroups of 4, then every variant, then three runs more:
a05 at subgroups of 4, and a06 and b07 with the spec's barrier check left out, so that stage 5 runs.
Subgroups of 4: llvmpipe with 128-bit vectors (LP_NATIVE_VECTOR_WIDTH=128); this lavapipe keeps no shader cache.
The two references' captures are kept as reference-a.png and reference-b.png, which models.py compares.
    python appvariants.py <your course folder> > appvariants.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name (Lesson 58's appvariants.py as the model)."""
import os, re, shutil, subprocess, sys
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




ANSWER = f'{HERE}/../answer'
WORK = f'{SCRATCH_DIR}/appvariants63'
rm(WORK)
os.makedirs(WORK, exist_ok=True)

def drop_barrier_check(spec):
    """The spec without its check 'requires OpControlBarrier' (the blocks are separated by blank lines)."""
    blocks = cat(spec).split('\n\n')
    with open(spec, 'w', encoding='utf-8', newline='') as f:
        f.write('\n\n'.join(b for b in blocks if not b.startswith('requires OpControlBarrier')))

def run_(name, app, patch, how=''):
    """how: 'sg4' for subgroups of 4, 'nobarrier' for the spec without its barrier check."""
    d = f'{WORK}/{name}'
    os.makedirs(d, exist_ok=True)
    run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{ANSWER}/{app}', d], out='null')
    cp(f'{C}/Apps/63{app}/expected.spec', f'{d}/')
    print(f'==== {name}')
    if patch:
        sys.stdout.write(sed(cat(patch), [(1, 2, 'p', None)], n=True))
        st, _ = run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], out='show', cwd=d)
        if st != 0:
            print('the patch does not apply')
            return
    if how == 'sg4':
        os.environ['LP_NATIVE_VECTOR_WIDTH'] = '128'
        print('Run at: subgroups of 4 (LP_NATIVE_VECTOR_WIDTH=128)')
    elif how == 'nobarrier':
        drop_barrier_check(f'{d}/expected.spec')
        print("Spec: without its check 'requires OpControlBarrier', so that the picture is checked")
    try:
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            code, out = refapp(d, [], C)
    finally:
        os.environ.pop('LP_NATIVE_VECTOR_WIDTH', None)
    out = out.replace(d + '/', '')
    real = os.path.realpath(d)   # the app logs the folder's real path, then backslashes or slashes
    for form in (real, real.replace('\\', '/')): out = re.sub(re.escape(form) + r'[\\/]', '', out)
    sys.stdout.write(grep(skip_hints(out), '^$', v=True))
    print(f'exit: {code}')
    log = cat(f'{d}/Build/run.log', missing_ok=True)
    sys.stdout.write(sed(grep(log, 'subgroups of'), [(None, None, 's', ('^[0-9:.]* *INFO *', '', False, False))]))
    first = sed(grep(log, 'ERROR    Validation', m=1), [(None, None, 's', ('^[0-9:.]* *ERROR *', '', False, False))])
    sys.stdout.write(''.join(l[0:400] + '\n' for l in first.splitlines()))
    if name in ('reference-a', 'reference-b'):   # the captures models.py compares with the CPU's pictures
        shutil.copy(f'{d}/Output/RunApps/capture.png', f'{HERE}/{name}.png')
    rm(d)   # the build and the capture are not kept: disk

run_('reference-a', 'a', '')
run_('reference-b', 'b', '')
run_('reference-a-at-subgroups-of-4', 'a', '', 'sg4')
run_('reference-b-at-subgroups-of-4', 'b', '', 'sg4')
for p in globs(f'{HERE}/variants/*.patch'):
    name = strip_suffix(os.path.basename(p), '.patch')
    run_(name, name[0], p)
run_('a05-own-subgroup-only-at-subgroups-of-4', 'a', f'{HERE}/variants/a05-own-subgroup-only.patch', 'sg4')
run_('a06-no-barrier-picture', 'a', f'{HERE}/variants/a06-no-barrier.patch', 'nobarrier')
run_('b07-no-barriers-picture', 'b', f'{HERE}/variants/b07-no-barriers.patch', 'nobarrier')
