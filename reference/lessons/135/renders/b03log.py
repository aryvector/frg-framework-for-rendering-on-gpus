"""Run b03 (the pipeline made for one sample, the images for four) again, as appvariants.py runs it, and keep what its
own log says that appvariants.out does not: refapp.py shows only the first 10 ERROR lines and the spec text of the
last, so here every VUID the layer named, how often, and the spec text of each.
    python b03log.py <your course folder> > b03log.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Converted by sh2py.py from the script of the same name."""
import os, re, shutil, subprocess, sys, tempfile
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

def uniq(text, c=False):
    out = []
    for l in text.splitlines():
        if out and out[-1][1] == l: out[-1][0] += 1
        else: out.append([1, l])
    return ''.join((f'{k:7} {l}' if c else l) + '\n' for k, l in out)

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
d = tempfile.mkdtemp(prefix='b03log-').replace('\\', '/')
st, out = run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE_}/../answer/b', d], out='null')
cp(f'{C}/Apps/135b/expected.spec', f'{d}/')
st, out = run(['git', 'apply', '-p1', '--whitespace=nowarn', f'{HERE_}/variants/b03-pipeline-one-sample.patch'], out='show', cwd=d)
with Lock(f'{SCRATCH_DIR}/app.lock'):
    code, text = refapp(d, [], C)
st = code
print(('exit: ' + str(st)))
st = 0
L = f'{d}/Build/run.log'
print('layer errors the run counted:')
st = 0
g1 = grep(cat(L), r'The validation layer reported [0-9]* error\(s\)', o=True)
sys.stdout.write(g1)
st = (0 if g1 else 1)
print('ERROR lines in its log, by attachment:')
st = 0
g2 = grep(cat(L), r'ERROR .*pColorAttachments\[0\].imageView (?:\(\w+ 0x\w+\[?[^)]*\) )?was created with an image sample count', c=True)
sys.stdout.write(g2)
st = (0 if g2.strip() not in ('', '0') else 1)
g3 = grep(cat(L), 'ERROR .*pDepthAttachment->imageView (?:\(\w+ 0x\w+\[?[^)]*\) )?was created with an image sample count', c=True)
sys.stdout.write(g3)
st = (0 if g3.strip() not in ('', '0') else 1)
print('every VUID named, with how often:')
st = 0
g4 = grep(cat(L), 'VUID-[A-Za-z0-9_-]*', o=True)
out = g4
out = sort(out)
sys.stdout.write(uniq(out, c=True))
st = 0
print('the spec text of each, once:')
st = 0
g5 = grep(cat(L), 'The Vulkan spec states: .*', o=True)
out = g5
sys.stdout.write(sort(out, u=True))
st = 0
rm(d)
# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: cfdccf7e87c91b159747082d94fcf6e53de0a716
