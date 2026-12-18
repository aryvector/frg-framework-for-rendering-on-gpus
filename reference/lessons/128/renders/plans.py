"""Lesson 128's check on the five sets of barriers
plans.cpp is compiled with the lesson's answer (answer/src/RayTracing/HybridFrame.cpp), against the course's headers;
the answer's "Pch.hpp" is the course's frg/src/RayTracing/Pch.hpp.
    python plans.py <your course folder> > plans.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device.
Reads the lesson's answer (not in your copy); plans.out is its run."""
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

def rm(*paths):
    """rm -rf: files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)


D = HERE
B = tempfile.mkdtemp(prefix='plans-').replace('\\', '/')
st, msgs = cl(['/std:c++20', '/I', f'{C}/frg/include', '/I', f'{C}/frg/src/RayTracing', '/I', SDK + '\\Include', f'{D}/plans.cpp', f'{D}/../answer/src/RayTracing/HybridFrame.cpp', '/Fe:' + f'{B}/plans.exe', '/Fo:' + os.path.dirname(f'{B}/plans') + '/', '/link', '/LIBPATH:' + SDK + '\\Lib'])
sys.stderr.write(msgs)
if st: sys.exit(st)
st, out = run([f'{B}/plans.exe'], out='show')
if st: sys.exit(st)
rm(B)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: a6e3cb7a7c4f77ba8868e495f4cfb75eb38858c8
