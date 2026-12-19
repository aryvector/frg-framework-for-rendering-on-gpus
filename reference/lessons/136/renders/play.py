"""Lesson 136, App A as it is, built once against the reference framework and run as RunApps runs it with only --frames
changed: the darts' region of the checks (8, 120) to (136, 248), its mean brightness, four times that (an estimate of
pi), and its spread, against sqrt(0.785 x 0.215 / (4 x frames)).
    python play.py <your course folder> > play.out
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
st = 0   # the last exit status
sys.stdout.reconfigure(line_buffering=True)
PY1 = '''import sys, math
from PIL import Image
px = Image.open(sys.argv[1]).convert('RGB').load(); f = int(sys.argv[2])
v = [sum(px[x, y]) / 765 for y in range(120, 248) for x in range(8, 136)]
m = sum(v) / len(v); sd = (sum((a - m) ** 2 for a in v) / len(v)) ** 0.5
print(f"{f:6d}  {4 * f:13d}  {m:.4f}  {4 * m:.4f}    {sd:.4f}  {math.sqrt(0.785 * 0.215 / (4 * f)):.4f}")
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
    """Delete files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)


HERE_ = HERE
WORK = f'{SCRATCH_DIR}/play136'
rm(WORK)
os.makedirs(WORK, exist_ok=True)
st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE_}/../answer/a', WORK], out='null')
cp(f'{C}/Apps/136a/expected.spec', f'{WORK}/')
with Lock(f'{SCRATCH_DIR}/app.lock'):
    code, text = refapp(WORK, ['--build-only'], C)
st = code
if st != 0:
    print('App A does not build')
    sys.exit(1)
print('frames  darts a pixel  mean    4 x mean  spread  sqrt(0.785 x 0.215 / darts)')
for f in ['1', '4', '16', '64', '256']:
    o = f'{WORK}/out-{f}'
    os.makedirs(o, exist_ok=True)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        st, out = run([f'{WORK}/Build/app.exe', '--output_folder', o, '--output_image', f'{o}/capture.png', '--width', '512', '--height', '256', '--frames', f], out=(f'{o}/log', 'w'), merge=True)
    if st != 0:
        print(f'  --frames {f}: the run failed')
        continue
    st, out = run([sys.executable, '-c', PY1, f'{o}/capture.png', f], out='show')
rm(WORK)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 438751e21fa015dd930cc2631609ee361392e3b4
