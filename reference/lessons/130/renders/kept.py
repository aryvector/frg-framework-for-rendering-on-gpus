"""Lesson 130: what the page says of a capture, kept.  python kept.py <your course folder> FOLDER > kept.out 2>&1
  1. Every check of the two reference apps and runs b05, b15, b16, b17 and b18 (shadertool --check-image --verbose),
     and each of those captures compared with its app's reference, pixel for pixel.
  2. Run b14 five times: is its picture the same each time?
  3. The options the page and the READMEs say to try: App A with --bounces 0, 1 and 12, App B with --rays 1 and 256;
     and the limits: App A with --bounces 31 and 30, App B with --rays 0.
With names given, only those runs of part 3: python kept.py <your course folder> FOLDER bounces30 >> kept.out 2>&1
(FOLDER must still hold reference-a.png and reference-b.png from a whole run).
FOLDER keeps every capture. It reads the maintainer's files (the answer, appvariants.py, frgtools), not in your copy,
so it does not ship (renders/.noship). Run on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 (validation layer
1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Ported by hand from kept.sh."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp, shadertool
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
K = os.path.abspath(sys.argv[2]).replace('\\', '/')
ONLY = sys.argv[3:]   # names of part 3's runs: only those
os.makedirs(K, exist_ok=True)
sys.stdout.reconfigure(line_buffering=True)

def spec(app): return f'{C}/Apps/130{app}/expected.spec'

def checks(capture, app):
    """Every check's value, passed or not."""
    rc, text = shadertool(C, ['--check-image', capture, '--spec', spec(app), '--verbose'], K)
    sys.stdout.write(''.join(l + '\n' for l in text.splitlines() if l.strip()))

def compare(a, b, name):
    """How many pixels differ, and the largest difference in any channel."""
    a, b = Image.open(a).convert('RGB'), Image.open(b).convert('RGB')
    pa, pb = a.load(), b.load(); n = most = 0
    for y in range(a.size[1]):
        for x in range(a.size[0]):
            d = max(abs(p - q) for p, q in zip(pa[x, y], pb[x, y])); n += d > 0; most = max(most, d)
    print(f'    pixels unlike {name}: {n} of {a.size[0] * a.size[1]}, the largest difference {most} of 255')

def variants(*names):
    env = dict(os.environ, KEEP=K)
    subprocess.run([sys.executable, f'{HERE}/appvariants.py', C, *names], env=env, stdout=subprocess.DEVNULL)

if not ONLY: print('== 1. the references and five runs, every check\'s value')
first = [] if ONLY else ['reference-a', 'reference-b', 'b05-same-numbers-everywhere', 'b15-data-over-handle', 'b16-no-data-bytes',
         'b17-one-ray-type', 'b18-bars-not-shared']
if first: variants(*first)   # no names would run every variant
for n in first:
    app = n[-1] if n.startswith('reference-') else n[0]
    print(f'==== {n}')
    checks(f'{K}/{n}.png', app)
    if n.startswith('b'): compare(f'{K}/{n}.png', f'{K}/reference-b.png', 'reference-b')

if not ONLY: print('== 2. run b14, five times')
for i in range(1, 1 if ONLY else 6):
    variants('b14-data-in-lobe-records')
    shutil.move(f'{K}/b14-data-in-lobe-records.png', f'{K}/b14-run{i}.png')
    print(f'==== b14, run {i}')
    checks(f'{K}/b14-run{i}.png', 'b')
    if i > 1: compare(f'{K}/b14-run{i}.png', f'{K}/b14-run1.png', 'run 1')

if not ONLY: print('== 3. the options to try')
def try_(app, name, *args):
    if ONLY and name not in ONLY: return
    d = f'{K}/try-{name}'
    shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', d],
                   stdout=subprocess.DEVNULL)
    shutil.copy(spec(app), d)
    print(f'==== App {app.upper()} {" ".join(args)}')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, list(args), C)
    print(f'    exit: {code}')
    log = f'{d}/Build/run.log'
    if os.path.isfile(log):
        for l in open(log, encoding='utf-8', errors='replace').read().splitlines():
            if re.search(r'INFO  *(Mirrors|Neon)  |ERROR +Steps ', l):
                l = re.sub(r'^[0-9:.]* *(INFO *)?', '', l); l = re.sub(r' *[A-Za-z]*\.cpp:[0-9]*$', '', l)
                print('    ' + l)
    cap = f'{d}/Output/RunApps/capture.png'
    if os.path.isfile(cap):
        shutil.copy(cap, f'{K}/try-{name}.png')
        checks(f'{K}/try-{name}.png', app)
        compare(f'{K}/try-{name}.png', f'{K}/reference-{app}.png', f'reference-{app}')
    shutil.rmtree(d, ignore_errors=True)

try_('a', 'bounces0', '--bounces', '0')
try_('a', 'bounces1', '--bounces', '1')
try_('a', 'bounces12', '--bounces', '12')
try_('a', 'bounces31', '--bounces', '31')
try_('b', 'rays0', '--rays', '0')
try_('b', 'rays1', '--rays', '1')
try_('b', 'rays256', '--rays', '256')
try_('a', 'bounces30', '--bounces', '30')
