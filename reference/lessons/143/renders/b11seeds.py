"""Lesson 143, App B, run b11 (the balls' boxes 60% of their size) with other random numbers, as seeds.py runs the
finished apps: built once (refapp.py), run as RunApps runs it with --seed 1 to 8 and its default, 143, then with every
value stored rounded down to an 8-bit level, and rounded up; every region check's value (regions.py), and for the two
roundings the course's shadertool's verdict on the capture. The white ball's lower half alone cannot catch b11 when a
GPU rounds up; the ball's top edge does.
    python b11seeds.py <your course folder> > b11seeds.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name."""
import os, re, shutil, subprocess, sys
from wintools import Lock, bat_env
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
sys.stdout.reconfigure(line_buffering=True)
d = f'{SCRATCH_DIR}/b11seeds143'
STORE = 'imageStore(picture, pixel, vec4(1.0 - exp(-light), 1.0));'


def regions(label):
    r = subprocess.run([sys.executable, f'{HERE}/regions.py', f'{d}/expected.spec', f'{d}/seed.png'],
                       capture_output=True, text=True)
    sys.stdout.write(label + r.stdout)


def run_app(args):
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        return subprocess.run([f'{d}/Build/app.exe', '--output_folder', f'{d}/Output', '--output_image', f'{d}/seed.png']
                              + args, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode


def verdict():
    """The course's shadertool on the capture, as RunApps' stage 5 runs it: its 'passing' line."""
    r = subprocess.run(['cmd', '/c', (C + '/shadertool.bat').replace('/', '\\'), '--check-image',
                        (d + '/seed.png').replace('/', '\\'), '--spec', (d + '/expected.spec').replace('/', '\\')],
                       cwd=d, env=bat_env({'FRG_NO_RECORD': '1'}), capture_output=True, text=True, errors='replace')
    sys.stdout.write(''.join(l + '\n' for l in r.stdout.splitlines() if re.search('passing', l)))


shutil.rmtree(d, ignore_errors=True)
os.makedirs(d)
subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/b', d], stdout=subprocess.DEVNULL)
shutil.copy(f'{C}/Apps/143b/expected.spec', d)
if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', f'{HERE}/variants/b11-boxes-small.patch'], cwd=d).returncode:
    print('the patch does not apply')
    sys.exit(1)
with Lock(f'{SCRATCH_DIR}/app.lock'):
    code, _ = refapp(d, ['--build-only'], C)
if code != 0:
    print('b11 did not build')
    sys.exit(1)
spec_args = [l.split()[1:] for l in open(f'{d}/expected.spec') if l.split()[:1] == ['args']][0]
print('==== b11-boxes-small')
for s in ['143'] + [str(i) for i in range(1, 9)]:
    code = run_app(spec_args + ['--seed', s])
    if code != 0:
        print(f'seed {s}: exit {code}')
        continue
    regions('seed %3s  ' % s)
shader = f'{d}/Source/Shaders/paths.rgen'
keep = open(shader, encoding='utf-8').read()
assert keep.count(STORE) == 1, keep.count(STORE)
for way in ('floor', 'ceil'):
    open(shader, 'w', encoding='utf-8', newline='\n').write(keep.replace(
        STORE, 'imageStore(picture, pixel, vec4(%s((1.0 - exp(-light)) * 255.0) / 255.0, 1.0));' % way))
    code = run_app(spec_args)
    if code != 0:
        print(f'{way}: exit {code}')
        continue
    regions('143 %-5s ' % way)
    verdict()
shutil.rmtree(d, ignore_errors=True)
print('b11seeds exit 0')
