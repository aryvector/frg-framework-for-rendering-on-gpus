"""Lesson 98, Step 9: what ValidateFrame takes from the plan unchecked. No GPU is used.
It compiles used98.cpp with the course's own FramePlan.cpp, RenderGraph.cpp (Lesson 65) and RenderTargets.cpp (Lesson 94).
    python used98.py <your course folder> > used98.out      (in a shell where cl runs: a VS Developer prompt)
used98.out is the maintainer's run: USED98_SOURCES named the answer files of Lessons 98, 65 and 94 in place of the
course's three (the answers are not in your copy), set in cmd first:
    set "USED98_SOURCES=<file> <file> <file>"
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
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

def rm(*paths):
    """Removes files and folders; a missing one is no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)


D = HERE
B = tempfile.mkdtemp(prefix='used98-').replace('\\', '/')
S = f'{C}/frg/src/FrameGraph'
F = (os.environ.get('USED98_SOURCES', '') or f'{S}/FramePlan.cpp {S}/RenderGraph.cpp {S}/RenderTargets.cpp')
st, msgs = cl(['/std:c++20', '/O2', '/I', SDK + '\\Include', f'-I{C}/frg/include', f'-I{S}', f'{D}/used98.cpp', *F.split(), '/Fe:' + f'{B}/u98.exe', '/Fo:' + os.path.dirname(f'{B}/u98') + '/', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'])
put(msgs, (f'{B}/build.log', 'w'))
if st != 0:
    sys.stderr.write(cat(f'{B}/build.log'))
    sys.exit(1)
st, out = run([f'{B}/u98.exe'], out='show')
if st: sys.exit(st)
rm(B)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 46c0ea217be4cd5765714c6f6d42ca1d9211b600
