"""Lesson 141: every region check's value, passing or not, in each step's capture: your course folder's
lessons/images/141a-step-K.png and 141b-step-K.png, each app as RunApps captured it with the answer at step K, read
by regions.py (beside this script) against Apps/141a or 141b/expected.spec
    python stepregions.py <your course folder> > stepregions.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import fnmatch, os, subprocess, sys
import glob as globmod

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
ARGS = sys.argv[1:]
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

def globs(pattern):
    """A word with * or ?: the paths it matches, in order, or itself when it matches none."""
    return [p.replace('\\', '/') for p in sorted(globmod.glob(pattern))] or [pattern]

def trim(s, pattern, op):
    """${s%pattern} ${s%%pattern} ${s#pattern} ${s##pattern}: the shortest or longest match taken off the end or start."""
    if op.startswith('#'):
        cut = [i for i in range(len(s) + 1) if fnmatch.fnmatchcase(s[:i], pattern)]
        return s[(min if op == '#' else max)(cut):] if cut else s
    cut = [i for i in range(len(s) + 1) if fnmatch.fnmatchcase(s[i:], pattern)]
    return s[:(max if op == '%' else min)(cut)] if cut else s

def strip_suffix(s, suffix):
    return s[:-len(suffix)] if suffix and s.endswith(suffix) and s != suffix else s


D = HERE
for f in [*globs(((ARGS[0] if len(ARGS) > 0 else "") + '/lessons/images/141[ab]-step-*.png'))]:
    n = strip_suffix(os.path.basename(f.rstrip('/')), '.png')
    app = trim(n, '-step-*', '%%')
    st, out1 = run([sys.executable, f'{D}/regions.py', ((ARGS[0] if len(ARGS) > 0 else "") + '/Apps/' + app + '/expected.spec'), f])
    print((n + ': ' + out1.rstrip('\n')))
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 718fb09bd64e8c1b1a8e285870de899e2b18a733
