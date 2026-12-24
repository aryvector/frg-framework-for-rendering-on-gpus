"""Lesson 77: what llvmpipe compiled for the intensity kernels of make.py's cases 2 and 3, from lavapipe's own print of
each compute shader's final NIR (GALLIVM_DEBUG=ir)
For each kernel: whether a loop is left, how many float multiplies and adds it holds, any ffma, and whether the loop
reads the push constant on each pass. The LLVM IR made from it, and what LLVM did next, is not printed by this build.
    python compiled.py > compiled.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Converted by
sh2py.py from the script of the same name."""
import contextlib, os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
CL_FLAGS = ['/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
st = 0   # the last exit status
sys.stdout.reconfigure(line_buffering=True)
PY1 = r'''import re, sys
text = open(sys.argv[1]).read()
nir = text[text.index('shader: MESA_SHADER_COMPUTE'):]
nir = nir[:nir.index('; ModuleID')] if '; ModuleID' in nir else nir
loop = re.search(r'\n\s*loop \{(.*?)\n    \}', nir, re.S)
count = lambda op, t: len(re.findall(r'= ' + op + r' ', t))
reads = loop is not None and '@load_ubo' in loop.group(1)
print(f'  {"in the code" if sys.argv[3] == "0" else "pushed":11s}{int(sys.argv[2]):5d}  {"yes" if loop else "no":6s}  '
      f'{count("fmul", nir):4d}  {count("fadd", nir):4d}  {count("ffma(?:_weak)?", nir):4d}  {"yes" if reads else "no" if loop else "no loop"}')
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
    """Deletes files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)

@contextlib.contextmanager
def environ(**values):
    """Variables set for one command (VAR=value command)."""
    old = {k: os.environ.get(k) for k in values}
    os.environ.update(values)
    try: yield
    finally:
        for k, v in old.items():
            if v is None: os.environ.pop(k, None)
            else: os.environ[k] = v


D = HERE
B = tempfile.mkdtemp(prefix='compiled-').replace('\\', '/')
st, msgs = cl(['/std:c++20', '/O2', '/I', SDK + '\\Include', f'{D}/measure77.cpp', '/Fe:' + f'{B}/m77.exe', '/Fo:' + os.path.dirname(f'{B}/m77') + '/', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'])
put(msgs, (f'{B}/build.log', 'w'))
if st != 0:
    sys.stderr.write(cat(f'{B}/build.log'))
    sys.exit(1)
print('the NIR lavapipe compiled for each kernel (GALLIVM_DEBUG=ir):')
print('  the count    FMAs  a loop  fmul  fadd  ffma  the push constant read on each pass')
for mode in ['0', '1']:
    for k in ['4', '16', '64', '256', '1024']:
        with environ(GALLIVM_DEBUG='ir'):
            st, out = run([f'{B}/m77.exe', 'ir', *mode.split(), *k.split()], out='null', err=(f'{B}/ir.txt', 'w'))
        if st: sys.exit(st)
        st, out = run([sys.executable, '-c', PY1, f'{B}/ir.txt', k, mode], out='show')
        if st: sys.exit(st)
rm(B)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 1ffad07d5e9b3a1840f9fb5efec69e55bbaa2c67
