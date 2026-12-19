"""Lesson 154, App A: the states after Steps 9, 10 and 11, which RunApps stops at stage 3 (bounce.comp is Step 12's),
built against the reference framework and run by hand with the spec's arguments; each one's log lines of its own and
whether the validation layer said anything. The pictures go to stepruns/step-K.png.
    python stepruns.py <your course folder> > stepruns.out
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

def sort(text, u=False, numeric=False, reverse=False):
    """GNU sort in the C locale: numeric compares the leading number (none: 0), equal numbers by the whole line; u keeps
    the first line, in the input's order, of each run of equal keys (with numeric: equal numbers)."""
    def num(l):
        m = re.match(r'[ \t]*(-?(\d+\.?\d*|\.\d+))', l)
        return float(m.group(1)) if m else 0.0
    key = num if numeric else None
    if u: lines = sorted(text.splitlines(), key=key, reverse=reverse)   # stable: the first of equal keys leads
    else: lines = sorted(text.splitlines(), key=(lambda l: (num(l), l)) if numeric else None, reverse=reverse)
    key = key or (lambda l: l)
    return ''.join(l + '\n' for i, l in enumerate(lines) if not (u and i and key(l) == key(lines[i - 1])))

def rm(*paths):
    """rm -rf: files and folders; missing ones are no error."""
    for p in paths:
        if os.path.isdir(p) and not os.path.islink(p): shutil.rmtree(p, ignore_errors=True)
        elif os.path.lexists(p): os.remove(p)


HERE_ = HERE
W = f'{SCRATCH_DIR}/stepruns154'
rm(W)
os.makedirs(W, exist_ok=True)
os.makedirs(f'{HERE_}/stepruns', exist_ok=True)
for k in ['9', '10', '11']:
    st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE_}/../answer/a', f'{W}/{k}', k], out='null')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(f'{W}/{k}', ['--build-only'], C)
    st = code
    if st != 0:
        print(f'step {k}: build failed')
        st = 0
        continue
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        st, out = run([f'{W}/{k}/Build/app.exe', '--output_folder', f'{W}/{k}/out', '--output_image', f'{HERE_}/stepruns/step-{k}.png', '--width', '1024', '--height', '640', '--frames', '3'], out=(f'{W}/{k}/run.log', 'w'), merge=True)
    g2 = grep(cat(f'{W}/{k}/run.log'), 'ERROR', c=True)
    out1 = g2
    print(('step ' + k + ': exit code ' + str(st) + ', ' + out1.rstrip('\n') + ' ERROR lines'))
    st = 0
    g3 = grep(cat(f'{W}/{k}/run.log'), '  Courtyard  ')
    out = ''.join(l for l in g3.splitlines(True) if 'Courtyard.cpp:' in l)   # the app's own lines, not the framework's
    out = sed(out, [(None, None, 's', ('^.*Courtyard  *', '', False, False)), (None, None, 's', ('  *Courtyard.cpp:[0-9]*$', '', False, False))])
    sys.stdout.write(sort(out, u=True))
    st = 0
rm(W)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: c0dc159e0ac9a09fee8e66e35b07490261898241
