"""Lesson 76's two reference apps, run for the values the page and the specs quote that their own runs do not keep:
 - App A with trace.patch (one more log line a frame: the tiles wanted, loaded and evicted), --frames 88: its lines about
   the map and the budget, and the history of the tiles the checks read, worked out from those lines by trace_tiles.py;
 - App B at --frames 9 and --frames 11: every line it logs of its levels, the checks of its spec, and the mean and spread
   of the near floor's brightness (rows 400 to 511), the region the near floor's check reads.
    python trace.py <your course folder> > trace.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and the AMD Radeon RX 9070 XT (driver 26.10.1) as the only Vulkan device: lavapipe has no sparse binding.
It reads the maintainer's files (the answers and frgtools), not in your copy, so it does not ship (renders/.noship)."""
import os, re, shutil, statistics, subprocess, sys
from wintools import Lock
from refapp import refapp
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']
sys.stdout.reconfigure(line_buffering=True)
W = f'{SCRATCH_DIR}/trace76'
shutil.rmtree(W, ignore_errors=True)

def make(app, d, frames=None):
    os.makedirs(d, exist_ok=True)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', d],
                   stdout=subprocess.DEVNULL, check=True)
    spec = open(f'{C}/Apps/76{app}/expected.spec', encoding='utf-8').read()
    if frames is not None:
        spec = re.sub(r'(?m)^args --frames \d+$', f'args --frames {frames}', spec)
    open(f'{d}/expected.spec', 'w', encoding='utf-8', newline='\n').write(spec)

def run(d):
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], C)
    for line in text.splitlines():
        if re.search(r'passing|FAILED|exit code', line): print(line)
    return open(f'{d}/Build/run.log', encoding='utf-8', errors='replace').read()

def logged(log, pattern):
    for line in log.splitlines():
        if re.search(pattern, line):
            line = re.sub(r'^[0-9:.]* *INFO *', '', line)
            print(re.sub(r' *[A-Za-z]*\.cpp:[0-9]*$', '', line))

d = f'{W}/a'
make('a', d)
r = subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', f'{HERE}/trace.patch'], cwd=d)
if r.returncode:
    print('trace.patch does not apply'); sys.exit(1)
print('==== 76a with trace.patch, --frames 88')
log = run(d)
logged(log, r'Explorer +(runs on|the map|the budget)')
sys.stdout.flush()
subprocess.run([sys.executable, f'{HERE}/trace_tiles.py', f'{d}/Build/run.log'])
for frames in (9, 11):
    d = f'{W}/b{frames}'
    make('b', d, frames)
    print(f'==== 76b --frames {frames}')
    log = run(d)
    logged(log, r'Glass +(runs on|the glass|the texture|level [0-9]+|the mip tail)')
    im = Image.open(f'{d}/Output/RunApps/capture.png').convert('RGB')
    b = [sum(im.getpixel((x, y))) / 3 / 255 for y in range(400, 512) for x in range(512)]
    print(f'near floor, rows 400 to 511: mean brightness {statistics.mean(b):.4f}, spread {statistics.pstdev(b):.4f}')
