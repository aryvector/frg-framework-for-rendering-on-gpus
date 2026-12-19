"""Lesson 41's measurements: measure41.cpp built against the reference engine, with TestEngine.bat's flags and includes,
optimised (/O2), together with the tests' TestMain.cpp and TestCraft.cpp, and run in a copy of the course's frg folder:
a slot of a stand-in table reused too early with two frames in flight (deferred by 0, 1 and 2, released in the frame of
the draw or a frame later), synchronization validation on; the check that it is on (a hazard made on purpose); the
slots a deferral costs (the allocator alone, no GPU); a slot released twice; the validation layer the loader found.
Only the measurements' own lines are kept (those starting "==" or two spaces). Which frames read wrong is a matter of
timing, so it can differ from run to run.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import contextlib, os, re, shutil, subprocess, sys, tempfile
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
CL_FLAGS = ['/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
OLDPWD = os.getcwd().replace('\\', '/')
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

def cl(args, cwd=None):
    """cl with TestEngine.bat's flags. Returns (exit code, its messages, without the names of the files it compiles)."""
    r = subprocess.run(['cl'] + CL_FLAGS + args, cwd=cwd, capture_output=True, text=True, errors='replace')
    names = {os.path.basename(a).lower() for a in args if not a.startswith('/')}
    keep = [l for l in (r.stdout + r.stderr).splitlines()
            if l.strip().lower() not in names and not l.startswith(('Generating Code', '   Creating library'))]
    return r.returncode, ''.join(l + '\n' for l in keep)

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

def rm(*paths):
    """Deletes files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)

@contextlib.contextmanager
def environ(**values):
    """Variables set for one command (VAR=value command)."""
    old = {k: os.environ.get(k) for k in values}
    os.environ.update(values)
    try: yield
    finally:
        for k, v in old.items():
            if v is None: os.environ.pop(k, None)
            else: os.environ[k] = v

def reference_frg(course, w):
    """w/frg: a copy of the course's frg folder with the reference engine's headers laid over its own and refimpl.cpp
    beside them, and w/tools/course (TestMain.cpp reads Progress.hpp): the tests build there as TestEngine.bat builds."""
    shutil.copytree(os.path.join(course, 'frg'), os.path.join(w, 'frg'), ignore=shutil.ignore_patterns('build'),
                    dirs_exist_ok=True)
    shutil.copytree(os.path.join(course, 'tools', 'course'), os.path.join(w, 'tools', 'course'), dirs_exist_ok=True)
    shutil.copytree(f'{REF_DIR}/engine_reference/include', os.path.join(w, 'frg', 'include'), dirs_exist_ok=True)
    shutil.copy(f'{REF_DIR}/engine_reference/refimpl.cpp', os.path.join(w, 'frg', 'refimpl.cpp'))


OLDPWD = os.getcwd().replace('\\', '/')
os.chdir(HERE)
R = os.getcwd().replace('\\', '/')
H = f'{REF_DIR}/engine_reference'
W = tempfile.mkdtemp(prefix='make-').replace('\\', '/')
reference_frg(C, W)   # the course's frg, the reference engine laid over it, in W/frg
st, msgs = cl(['/std:c++20', '/O2', '/I', f'{W}/frg/include', '/I', 'third_party', '/I', 'tests', '/DFRG_HAS_SHADERC=1', '/external:I', 'third_party', '/external:W0', '/I', SDK + '\\Include', 'tests/TestMain.cpp', 'tests/TestCraft.cpp', f'{R}/measure41.cpp', f'{W}/frg/refimpl.cpp', '/Fe:' + f'{W}/m.exe', '/Fo:' + os.path.dirname(f'{W}/m') + '/', '/link', '/LIBPATH:' + SDK + '\\Lib', 'shaderc_shared.lib', 'vulkan-1.lib'], cwd=f'{W}/frg')
put(msgs, (f'{W}/build.log', 'w'))
if st != 0:
    g1 = grep(cat(f'{W}/build.log'), 'error', m=8, after=3)
    sys.stdout.write(g1)
    st = (0 if g1 else 1)
    if st: sys.exit(st)
    sys.exit(1)
def run_(*args):
    st = 0
    with environ(FRG_NO_RECORD='1'):
        st, out = run([f'{W}/m.exe', '-r=plain'], merge=True, timeout=600)
    g2 = grep(out, '^(==|  )')
    out = g2
    g3 = grep(out, '^  (ok|[0-9]+ of)', v=True)
    sys.stdout.write(g3)
    st = (0 if g3 else 1)
    if st: sys.exit(st)

run_()
rm(W)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: ff22391efb78e877ccba1ba2c259b5694b7d2297
