"""Lesson 71: what repeat.py, options.py, width4.py and sized_array.py share: the finished reference apps built as RunApps
builds them (refapp.py, with the reference framework), an app run as the learner starts it, and the course's
shadertool.bat. It reads the maintainer's files (the answers, frgtools), not in your copy, so it does not ship."""
import hashlib, os, re, shutil, subprocess, sys, tempfile
from wintools import Lock, bat_env
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the apps
WORK = f'{SCRATCH_DIR}/repeat71'
LOCK = f'{SCRATCH_DIR}/app.lock'
STAMP = re.compile(r'^\d\d:\d\d:\d\d\.\d+\s+')
sys.stdout.reconfigure(line_buffering=True)


def build(x, d=None, patch=None):
    """App 71x of the answer in d (default WORK/x), with a patch of variants/ made in it if given, built with the
    reference framework. Returns d; stops the script when it does not build."""
    d = d or f'{WORK}/{x}'
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{x}', d],
                   stdout=subprocess.DEVNULL, check=True)
    shutil.copy(f'{C}/Apps/71{x}/expected.spec', d)
    if patch:
        subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d, check=True)
    with Lock(LOCK):
        code, text = refapp(d, ['--build-only'], C)
    if code != 0:
        print(f'71{x} did not build'); sys.exit(1)
    return d


def start(d, args, out, env=None):
    """d/Build/app.exe with args, its output folder out, as the learner starts it. Returns (exit code, its log's lines,
    each without its time stamp)."""
    shutil.rmtree(out, ignore_errors=True)
    with Lock(LOCK):
        r = subprocess.run([f'{d}/Build/app.exe', *args, '--output_folder', out], stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace',
                           env=dict(os.environ, **(env or {})))
    return r.returncode, [STAMP.sub('', l) for l in r.stdout.splitlines()]


def shadertool(png, spec):
    """shadertool.bat --check-image png --spec spec, run as the learner runs it, from a scratch folder. Its lines."""
    work = tempfile.mkdtemp(prefix='bat-')
    r = subprocess.run(['cmd', '/c', C.replace('/', '\\') + '\\shadertool.bat', '--check-image', png, '--spec', spec],
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding='utf-8',
                       errors='replace', cwd=work, env=bat_env({'FRG_NO_RECORD': '1'}))
    shutil.rmtree(work, ignore_errors=True)
    return r.stdout.splitlines()


def md5(path):
    with open(path, 'rb') as f: return hashlib.md5(f.read()).hexdigest()[:12]


def field(line, n):
    """A log line's words from its n-th column on (0: the level, 1: the source, 2: the message), its file:line dropped."""
    parts = line.split(None, n)
    text = parts[n] if len(parts) > n else ''
    return re.sub(r'\s+[A-Za-z]+\.cpp:\d+$', '', text)


def layer_errors(lines):
    """Each message the validation layer reported at ERROR, its own lines under it, as one list per message."""
    out, cur = [], None
    for l in lines:
        if re.match(r'^[A-Z]+\s+\S+\s', l) and not l.startswith(' '):
            cur = None
            if l.split()[:2] == ['ERROR', 'Validation']:
                cur = [field(l, 2)]; out.append(cur)
        elif cur is not None:
            cur.append(re.sub(r'\s+refimpl\.cpp:\d+$', '', l.strip()))
    return out
