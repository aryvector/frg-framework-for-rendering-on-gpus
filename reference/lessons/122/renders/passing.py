"""The variants that pass every check (appvariants.out), run again with their captures kept: how many pixels each
changed against its reference app's picture, by any amount and by more than 12 levels in a channel.
    python passing.py <your course folder> > passing.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import os, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
OLDPWD = os.getcwd().replace('\\', '/')
st = 0   # the last exit status
sys.stdout.reconfigure(line_buffering=True)
PY1 = '''import sys
import numpy as np
from PIL import Image
w = sys.argv[1]
load = lambda n: np.asarray(Image.open(f'{w}/{n}.png').convert('RGB')).astype(int)
for app, names in (('a', ['a03-normal-after-report', 'a12-geometry-not-opaque']),
                   ('b', ['b01-whole-height-steps', 'b02-no-halving', 'b06-entry-under-ground-ignored', 'b22-recursion-depth-1'])):
    ref = load(f'reference-{app}')
    for n in names:
        d = np.abs(load(n) - ref).max(axis=2)
        print(f'{n}: {int((d > 0).sum())} pixels changed, {int((d > 12).sum())} by more than 12 levels, the most {int(d.max())}')
'''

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


HERE_ = HERE
WORK = f'{SCRATCH_DIR}/passing122'
rm(WORK)
os.makedirs(WORK, exist_ok=True)
def run_(*args):
    global OLDPWD_
    st = 0
    d = (WORK + '/' + (args[0] if len(args) > 0 else ""))
    os.makedirs(d, exist_ok=True)
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', (HERE_ + '/../answer/' + (args[1] if len(args) > 1 else "")), d], out='null')
    cp((C + '/Apps/122' + (args[1] if len(args) > 1 else "") + '/expected.spec'), f'{d}/')
    if os.path.isfile((HERE_ + '/variants/' + (args[0] if len(args) > 0 else "") + '.patch')):
        st, out = run(['git', 'apply', '-p1', '--whitespace=nowarn', (HERE_ + '/variants/' + (args[0] if len(args) > 0 else "") + '.patch')], out='show', cwd=d)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], C)
        put(text, (f'{d}.log', 'w'))
    st = code
    cp(f'{d}/Output/RunApps/capture.png', (WORK + '/' + (args[0] if len(args) > 0 else "") + '.png'))
    rm(d)

for v in ['reference-a', 'a03-normal-after-report', 'a12-geometry-not-opaque']:
    run_(*v.split(), 'a')
for v in ['reference-b', 'b01-whole-height-steps', 'b02-no-halving', 'b06-entry-under-ground-ignored', 'b22-recursion-depth-1']:
    run_(*v.split(), 'b')
st, out = run([sys.executable, '-c', PY1, WORK], out='show')
rm(WORK)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: d3691a730f06e3645984f9f7b934f5f8b298beca
