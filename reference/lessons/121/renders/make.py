"""Lesson 121's measurements, in plain Vulkan
(SHADERS: the folder of the app's four shaders, C:/tmp/bundle/reference_apps/lesson121). The pictures shown on the page go to 121-*.png here.
Needs the maintainer's reference app for its argument; a learner's course does not have it.
    python make.py SHADERS > make.out 2>&1      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Converted by
sh2py.py from the script of the same name."""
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

def rm(*paths):
    """rm -rf: files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)


D = HERE
B = tempfile.mkdtemp(prefix='make-').replace('\\', '/')
st, msgs = cl(['/std:c++20', '/O2', '/I', SDK + '\\Include', f'{D}/measure121.cpp', '/Fe:' + f'{B}/m121.exe', '/Fo:' + os.path.dirname(f'{B}/m121') + '/', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'])
put(msgs, (f'{B}/build.log', 'w'))
if st != 0:
    sys.stderr.write(cat(f'{B}/build.log'))
    sys.exit(1)
st, out = run([f'{B}/m121.exe', (ARGS[0] if len(ARGS) > 0 else ""), B], err=(f'{B}/words', 'w'))
g1 = grep(out, 'Loader Message', v=True)
sys.stdout.write(g1)
st = (0 if g1 else 1)
if st: sys.exit(st)
g2 = grep(cat(f'{B}/words'), 'Loader Message', v=True)
sys.stderr.write(g2)
st = (0 if g2 else 1)
if st != 0:
    st = 0
st, out = run([sys.executable, '-c', "\nfrom PIL import Image; import sys\nfor n in ('right', 'opaqueray', 'swapped'):\n    im = Image.frombytes('RGBA', (64, 64), open(sys.argv[1] + '/' + n + '.rgba', 'rb').read()).convert('RGB')\n    im.resize((256, 256), Image.NEAREST).save(sys.argv[2] + '/121-' + n + '.png')", B, D], out='show')
if st: sys.exit(st)
st, out3 = run(['vulkaninfo', '--summary'], err='null')
g4 = grep(out3, 'VK_LAYER_KHRONOS_validation')
out3 = g4
out3 = sed(out3, [(None, None, 's', ('  *', ' ', True, False))])
print(('validation layer: ' + out3.rstrip('\n')))
rm(B)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: 397d907b53768c641dd49a6cf9068692a1a83daa
