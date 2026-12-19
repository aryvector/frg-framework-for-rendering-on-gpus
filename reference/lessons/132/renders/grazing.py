"""Lesson 132, App B: where the rays that leave the flat meet it again. The finished reference app (answer/b) built with
the reference framework (refapp.py), run with --ray_start offset and --ray_start tmin; then the same app with
the flat moved to a height of 0 (kHeight 0, the camera's eye 1.6 above it), and with the flat at 3,000 but level
(kTilt 0), each run both ways. Each tmin picture is compared with the offset picture of the same app, pixel by pixel,
in bands of rows.
    python grazing.py <your course folder> > grazing.out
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
a = Image.open(sys.argv[1]).convert('RGB'); b = Image.open(sys.argv[2]).convert('RGB')
print(('the flat at 3000, level' if sys.argv[3] == 'level' else f'height {sys.argv[3]}') + ': pixels of the tmin picture that differ from the offset picture, by rows')
total = 0
for y0, y1 in ((0, 98), (98, 110), (110, 130), (130, 160), (160, 200), (200, 256)):
    n = sum(1 for y in range(y0, y1) for x in range(a.width) if a.getpixel((x, y)) != b.getpixel((x, y)))
    total += n
    print(f'  rows {y0:3d} to {y1 - 1:3d}: {n:6d} of {(y1 - y0) * a.width}')
print(f'  in all: {total} of {a.width * a.height}')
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


HERE_ = HERE
W = f'{SCRATCH_DIR}/grazing132'
rm(W)
os.makedirs(W, exist_ok=True)
for h in ['3000', '0', 'level']:
    d = f'{W}/h{h}'
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE_}/../answer/b', d], out='null')
    if h == '0':
        put(sed(cat(f'{d}/Source/Saltflat.cpp'), [(None, None, 's', ('constexpr float kHeight = 3000.f;', 'constexpr float kHeight = 0.f;', False, False))]), (f'{d}/Source/Saltflat.cpp', 'w'))
        st = 0
        put(sed(cat(f'{d}/Source/Shaders/camera.rgen'), [(None, None, 's', ('const vec3  kEye      = vec3\\(0.0, 3001.6, 0.0\\);', 'const vec3  kEye      = vec3(0.0, 1.6, 0.0);', False, False))]), (f'{d}/Source/Shaders/camera.rgen', 'w'))
        st = 0
    if h == 'level':
        put(sed(cat(f'{d}/Source/Saltflat.cpp'), [(None, None, 's', ('constexpr float kTilt   = -2.f;', 'constexpr float kTilt   = 0.f;', False, False))]), (f'{d}/Source/Saltflat.cpp', 'w'))
        st = 0
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--build-only'], C)
        put(text, (f'{d}/build.txt', 'w'))
    st = code
    if st != 0:
        print(f'height {h}: the build failed')
        st = 0
        sys.stdout.write(cat(f'{d}/build.txt'))
        st = 0
        continue
    for s in ['offset', 'tmin']:
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            st, out = run([f'{d}/Build/app.exe', '--width', '512', '--height', '256', '--ray_start', *s.split(), '--output_folder', f'{d}/{s}', '--output_image', f'{d}/{s}.png'], out=(f'{d}/{s}.log', 'w'), merge=True)
        print((h + ', --ray_start ' + s + ': exit ' + str(st)))
        st = 0
    st, out = run([sys.executable, '-c', PY1, f'{d}/offset.png', f'{d}/tmin.png', h], out='show')
cp(f'{W}/h3000/tmin.png', f'{HERE_}/132-b-tmin.png')
cp(f'{W}/h0/tmin.png', f'{HERE_}/132-b-tmin-height0.png')
rm(W)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: c8091efcc40d7767a370ea315b83536ec33fbf60
