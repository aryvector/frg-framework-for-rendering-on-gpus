"""Lesson 132, Step 7: mistakes that changed as many pixels as another one. Are they the same pixels, the same colours?
Each variant of variants/*.patch made in App A as appvariants.py makes it, built and run as RunApps does
(refapp.py), its capture kept; then the captures of each pair compared pixel by pixel.
    python samepixels.py <your course folder> > samepixels.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
st = 0   # the last exit status
sys.stdout.reconfigure(line_buffering=True)
PY1 = '''import sys
from PIL import Image
import numpy as np
w, here = sys.argv[1], sys.argv[2]
def load(path): return np.asarray(Image.open(path).convert('RGB'))
for a, b in (('a02-right-moon-unshifted', 'a03-shift-max'), ('a09-from-point-tmin-0', 'a27-no-offset-function'),
             ('a13-no-depth-bias', 'a14-constant-bias-only'), ('a13-no-depth-bias', 'a17-less-or-equal-no-bias')):
    p, q, r = load(f'{w}/{a}.png'), load(f'{w}/{b}.png'), load(f'{here}/reference-a.png')
    def differ(x, y): return int((x != y).any(axis=2).sum())   # pixels with any channel different
    print(f'{b} against {a}: {differ(p, q)} pixels differ between them; '
          f'{differ(p, r)} and {differ(q, r)} differ from the reference app')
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
W = f'{SCRATCH_DIR}/samepixels132'
rm(W)
os.makedirs(W, exist_ok=True)
for name in ['a02-right-moon-unshifted', 'a03-shift-max', 'a09-from-point-tmin-0', 'a27-no-offset-function', 'a13-no-depth-bias', 'a14-constant-bias-only', 'a17-less-or-equal-no-bias']:
    d = f'{W}/{name}'
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE_}/../answer/a', d], out='null')
    cp(f'{C}/Apps/132a/expected.spec', f'{d}/')
    st, out = run(['git', 'apply', '-p1', '--whitespace=nowarn', f'{HERE_}/variants/{name}.patch'], out='show', cwd=d)
    if st != 0:
        print(f'{name}: the patch does not apply')
        st = 0
        continue
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], C)
        put(text, (f'{d}/refapp.txt', 'w'))
    st = code
    g2 = grep(cat(f'{d}/refapp.txt'), '.', c=True)
    out1 = g2
    print((name + ': refapp exit ' + str(st) + ', ' + out1.rstrip('\n') + ' lines'))
    st = 0
    cp(f'{d}/Output/RunApps/capture.png', f'{W}/{name}.png')
    if st != 0:
        print(f'{name}: no capture')
        st = 0
    rm(d)
st, out = run([sys.executable, '-c', PY1, W, HERE_], out='show')
rm(W)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 2b1578d40208384cc3db1476785d6bc4303b3326
