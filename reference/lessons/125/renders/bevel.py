"""Lesson 125, App B: what the floor's shader works out at the pixel of the check "A tile's far bevel mirrors the
horizon", (265, 273). The finished reference app, with one line added at the end of floor.frag's main that writes
three of its values as the colour: red 0.5 + 0.5 (n . V), green 0.5 + 0.5 of the y of reflect(-V, n), the ray the
app sends, blue 0.5 + 0.5 of the y of reflect(V, n), run b02's wrong ray. Built and run as RunApps does
(refapp.py); the picture's checks fail, as they must, and the capture is read.
    python bevel.py <your course folder> > bevel.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import REF_DIR, SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
st = ps0 = 0   # the last exit status, and that of the first command of the last pipe
sys.stdout.reconfigure(line_buffering=True)
PY1 = r'''import sys
p = sys.argv[1]; t = open(p).read().rstrip()
assert t.endswith('}')
line = '    outColour = vec4(0.5 + 0.5 * dot(n, V), 0.5 + 0.5 * reflect(-V, n).y, 0.5 + 0.5 * reflect(V, n).y, 1.0);\n'
open(p, 'w').write(t[:-1] + line + '}\n')
print('added to floor.frag, last in main:'); print(line, end='')
'''
PY2 = '''import sys
from PIL import Image
r, g, b = Image.open(sys.argv[1]).convert('RGB').getpixel((265, 273))
print(f'pixel (265, 273) is rgb({r}, {g}, {b})')
for name, c in (('n . V', r), ('y of reflect(-V, n)', g), ('y of reflect(V, n)', b)):
    print(f'    {name}: {c / 255 * 2 - 1:+.2f}  (one step of the colour is 0.008)')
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


WORK = f'{SCRATCH_DIR}/bevel125'
rm(WORK)
os.makedirs(WORK, exist_ok=True)
st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{REF_DIR}/lessons/125/answer/b', WORK], out='null')
ps0 = st
cp(f'{C}/Apps/125b/expected.spec', f'{WORK}/')
st, out = run([sys.executable, '-c', PY1, f'{WORK}/Source/Shaders/floor.frag'], out='show')
ps0 = st
with Lock(f'{SCRATCH_DIR}/app.lock'):
    code, text = refapp(WORK, [], C)
    out = text
ps0 = code
g1 = grep(out, r'^\[|passing')
sys.stdout.write(g1)
st = (0 if g1 else 1)
print(('exit: ' + str(ps0)))
ps0 = 0
g3 = grep(cat(f'{WORK}/Build/run.log'), 'Validation Error|ERROR', c=True)
out2 = g3
print(('validation errors: ' + out2.rstrip('\n')))
ps0 = 0
st, out = run([sys.executable, '-c', PY2, f'{WORK}/Output/RunApps/capture.png'], out='show')
ps0 = st
rm(WORK)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 93eabae75326e548ef5f0587f444a8b474171fb1
