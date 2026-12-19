"""Lesson 62's two finished apps on the window path, in a real window: --window
makes the framework use a surface, a swapchain and its images as the targets, and present them.
Each capture is then checked against the app's expected.spec.
    python window.py <your course folder> > window.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. The apps are built
with GLFW 3.4, compiled from the course's shadertool/third_party/glfw (refapp.py, glfw=True), and run with --window:
each run opens a window on the desktop for its frames (lavapipe on Windows has no VK_EXT_headless_surface). It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import contextlib, fnmatch, io, os, re, shutil, subprocess, sys, tempfile
from wintools import Lock, bat_env
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
st = 0   # the last exit status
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

def bat(name, args, out=None, err=None, merge=False, timeout=None):
    """A course .bat as the learner runs it, from a scratch folder (never the course folder: shadertool writes there)."""
    work = tempfile.mkdtemp(prefix='bat-')
    r = run(['cmd', '/c', os.path.join(C, name).replace('/', '\\')] + args, out=out, err=err, merge=merge, cwd=work,
            timeout=timeout)
    shutil.rmtree(work, ignore_errors=True)
    return r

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

def capture(f, *args):
    """What f(*args) prints, as text (a function's output in a pipe or a substitution)."""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf): f(*args)
    return buf.getvalue()

def trim(s, pattern, op):
    """${s%pattern} ${s%%pattern} ${s#pattern} ${s##pattern}: the shortest or longest match taken off the end or start."""
    if op.startswith('#'):
        cut = [i for i in range(len(s) + 1) if fnmatch.fnmatchcase(s[:i], pattern)]
        return s[(min if op == '#' else max)(cut):] if cut else s
    cut = [i for i in range(len(s) + 1) if fnmatch.fnmatchcase(s[i:], pattern)]
    return s[:(max if op == '%' else min)(cut)] if cut else s


HERE_ = HERE
W = f'{SCRATCH_DIR}/window62'
rm(W)
def part1():
    st = 0
    g2 = grep(cat((trim(os.environ.get('VK_LAYER_PATH', SDK.replace('\\', '/') + '/Bin'), ';*', '%%') + '/VkLayer_khronos_validation.json'), missing_ok=True), '"api_version": "[0-9.]*"', o=True)
    sys.stdout.write(g2)
    st = (0 if g2 else 1)
    if st != 0:
        print('none')
        st = 0
print(('validation layer found: ' + capture(part1).rstrip('\n')))
st = 0
for x in ['a', 'b']:
    d = f'{W}/{x}'
    os.makedirs(d, exist_ok=True)
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE_}/../answer/{x}', d], out='null')
    cp(f'{C}/Apps/62{x}/expected.spec', f'{d}/')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--build-only'], C, glfw=True)
    st = code
    if st != 0:
        print(f'62{x} did not build')
        st = 0
        continue
    def part3():
        st = 0
        st = 0 if x == 'b' else 1
        if st == 0:
            print('2')
            st = 0
        if st != 0:
            print('1')
            st = 0
    frames = capture(part3).rstrip('\n')
    print(f'==== 62{x} --window --frames {frames}')
    st = 0
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        st, out = run([f'{d}/Build/app.exe', '--window', '--frames', *frames.split(), '--output_folder', f'{d}/out', '--output_image', f'{d}/out/capture.png'], out=(f'{d}/run.log', 'w'), merge=True)
    print(('exit code ' + str(st)))
    st = 0
    g4 = grep(cat(f'{d}/run.log'), 'Instance created|runs on|Swapchain created|lanes, between|samples a pixel')
    out = g4
    sys.stdout.write(sed(out, [(None, None, 's', ('^[0-9:.]* *INFO *[A-Za-z]* *', '', False, False)), (None, None, 's', ('  *[A-Za-z]*\\.cpp:[0-9]*$', '', False, False))]))
    st = 0
    g6 = grep(cat(f'{d}/run.log'), 'ERROR +Validation', c=True)
    out5 = g6
    print(('validation errors and hazards: ' + out5.rstrip('\n')))
    st = 0
    st, out = bat('shadertool.bat', ['--check-image', f'{d}/out/capture.png', '--spec', f'{d}/expected.spec'])
    g7 = grep(out, 'passing|FAILED')
    sys.stdout.write(g7)
    st = (0 if g7 else 1)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 299b7a710c4a8f19e9dd31319a5283ad5c48b2d3
