"""Lesson 150's measurements, in plain Vulkan
(<your course folder>: the course folder, for the engine's PathTracer.hpp and ReservoirValidation.hpp; EstimateBias is Lesson 149's
answer.) The shader is read from shaders/ here: shader.comp, Part 1's shader (the old single app's). The pictures shown
on the page go to 150-*.png here.
Needs the maintainer's files (Lessons 134, 55 and 149's answers); a learner's course does not have them.
    python make.py <your course folder> > make.out 2> words.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
ARGS = sys.argv[1:]
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
CL_FLAGS = ['/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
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
    """rm -rf: files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)

def answer_tree(course, out, f):
    """An answer's source copied to out/src/<Module>/, beside the course's Pch.hpp of that module and Core/Macros.hpp
    (its first line includes "Pch.hpp"); returns the copy's path."""
    m = os.path.basename(os.path.dirname(f))
    pch = os.path.join(course, 'frg', 'src', m, 'Pch.hpp')
    if not os.path.isfile(pch): raise SystemExit(f'answer_tree: no {pch} for {f}')
    for d in (m, 'Core'): os.makedirs(os.path.join(out, 'src', d), exist_ok=True)
    shutil.copy(pch, os.path.join(out, 'src', m)); shutil.copy(f, os.path.join(out, 'src', m))
    shutil.copy(os.path.join(course, 'frg', 'src', 'Core', 'Macros.hpp'), os.path.join(out, 'src', 'Core'))
    return f'{out}/src/{m}/{os.path.basename(f)}'


D = HERE
B = tempfile.mkdtemp(prefix='make-').replace('\\', '/')
st, msgs = cl(['/std:c++20', '/O2', '/I', ((ARGS[0] if len(ARGS) > 0 else "") + '/frg/include'), '/I', SDK + '\\Include', f'{D}/measure150.cpp', answer_tree((ARGS[0] if len(ARGS) > 0 else ""), B, f'{D}/../../134/answer/src/PathTracing/PathTracer.cpp'), answer_tree((ARGS[0] if len(ARGS) > 0 else ""), B, f'{D}/../../55/answer/src/Pipelines/Compute.cpp'), answer_tree((ARGS[0] if len(ARGS) > 0 else ""), B, f'{D}/../../149/answer/src/PathTracing/ReservoirValidation.cpp'), '/Fe:' + f'{B}/m150.exe', '/Fo:' + os.path.dirname(f'{B}/m150') + '/', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'])
put(msgs, (f'{B}/build.log', 'w'))
if st != 0:
    sys.stderr.write(cat(f'{B}/build.log'))
    sys.exit(1)
st, out = run([f'{B}/m150.exe', f'{D}/shaders', B], err=(f'{B}/words', 'w'))
g1 = grep(out, 'Loader Message', v=True)
sys.stdout.write(g1)
st = (0 if g1 else 1)
if st: sys.exit(st)
g2 = grep(cat(f'{B}/words'), 'Loader Message', v=True)
sys.stderr.write(g2)
st = (0 if g2 else 1)
if st != 0:
    st = 0
st, out = run([sys.executable, '-c', "\nfrom PIL import Image; import sys\nfor n in ('given', 'nojacobian'):\n    im = Image.frombytes('RGBA', (256, 128), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')\n    im.resize((512, 256), Image.NEAREST).save(sys.argv[2] + '/150-' + n + '.png')", B, D], out='show')
if st: sys.exit(st)
rm(B)
# The machine the runs above were made on: the validation layer's version and the device, as vulkaninfo reports them.
info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
layer = re.search(r'^VK_LAYER_KHRONOS_validation .*?(\d+\.\d+\.\d+)\s+version', info, re.M)
device = re.search(r'deviceName\s*=\s*(.*)', info)
api = re.search(r'apiVersion\s*=\s*(\S+)', info)
print(f"the runs above: validation layer {layer.group(1) if layer else 'not found'}; "
      f"device {device.group(1).strip() if device else 'not found'}, Vulkan {api.group(1) if api else 'not found'}")
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 554776ed6b038e3c9b4cb0f41ec643c8bd5d9c4e
