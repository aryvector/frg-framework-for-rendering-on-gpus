"""Lesson 154: every shader of both finished apps compiled with glslangValidator (Vulkan 1.3 target) and checked with
spirv-val; light.frag twice, as the emulation and with DEVICE_RATES (the GPU's path, which this machine cannot run).
    python shaders.py > shaders.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import os, shutil, subprocess, sys, tempfile
import glob as globmod
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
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

def cat(*paths, missing_ok=False):
    """The files' text, one after another."""
    text = ''
    for p in paths:
        if missing_ok and not os.path.isfile(p): continue
        with open(p, encoding='utf-8', errors='replace') as f: text += f.read()
    return text

def globs(pattern):
    """A word with * or ?: the paths it matches, in order, or itself when it matches none."""
    return [p.replace('\\', '/') for p in sorted(globmod.glob(pattern))] or [pattern]

def rm(*paths):
    """rm -rf: files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)


HERE_ = HERE
W = tempfile.mkdtemp(prefix='shaders-').replace('\\', '/')
for app in ['a', 'b']:
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE_}/../answer/{app}', f'{W}/{app}'], out='null')
def check(*args):
    st = 0
    st, out = run(['glslangValidator', '--target-env', 'vulkan1.3', *(args[2] if len(args) > 2 else "").split(), '-o', f'{W}/x.spv', (args[0] if len(args) > 0 else "")], out=(f'{W}/log', 'w'), merge=True)
    if st == 0:
        st, out = run(['spirv-val', '--target-env', 'vulkan1.3', f'{W}/x.spv'], out=(f'{W}/log', 'a'), merge=True)
    if st == 0:
        print(((args[1] if len(args) > 1 else "") + ': compiled, spirv-val ok'))
    else:
        print(((args[1] if len(args) > 1 else "") + ': FAILED'))
        sys.stdout.write(cat(f'{W}/log'))

for f in [*globs(f'{W}/a/Source/Shaders/*'), *globs(f'{W}/b/Source/Shaders/*')]:
    app = os.path.basename(os.path.dirname(os.path.dirname(os.path.dirname(f))).rstrip('/'))
    check(f, ('154' + app + ' ' + os.path.basename(f.rstrip('/'))), '')
check(f'{W}/b/Source/Shaders/light.frag', '154b light.frag with DEVICE_RATES', '-DDEVICE_RATES=1')
rm(W)
print('shaders exit 0')
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: efc5ff3b10823163020d2e085ae1200b86330ce8
