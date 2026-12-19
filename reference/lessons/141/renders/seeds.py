"""Lesson 141's two apps with other random numbers: each finished reference app (../answer, unmarked) built once against
the reference framework (refapp.py), then run as RunApps runs it (the spec's args) with --seed 1 to 20 and with its
default, 141; every region check's value in each run (regions.py). Then the default seed again with every pixel stored
already rounded down to an 8-bit level, and rounded up, as a GPU may store a value that falls between two levels as
either ("should round to nearest").
    python seeds.py <your course folder> > seeds.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name."""
import glob, os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
sys.stdout.reconfigure(line_buffering=True)
WORK = f'{SCRATCH_DIR}/seeds141'
STORE = re.compile(r'imageStore\(picture, pixel, vec4\((clamp\(estimate, 0\.0, 1\.0\)|min\(shown, vec3\(1\.0\)\)), 1\.0\)\);')


def regions(d, label):
    """One run's line: the label, then regions.py's values of the capture."""
    r = subprocess.run([sys.executable, f'{HERE}/regions.py', f'{d}/expected.spec', f'{d}/seed.png'],
                       capture_output=True, text=True)
    sys.stdout.write(label + r.stdout)


def run_app(d, args):
    """The built app, run as RunApps runs it; its exit code."""
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        return subprocess.run([f'{d}/Build/app.exe', '--output_folder', f'{d}/Output', '--output_image', f'{d}/seed.png']
                              + args, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode


shutil.rmtree(WORK, ignore_errors=True)
os.makedirs(WORK)
for app in ('a', 'b'):
    d = f'{WORK}/{app}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', d],
                   stdout=subprocess.DEVNULL)
    shutil.copy(f'{C}/Apps/141{app}/expected.spec', d)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, _ = refapp(d, ['--build-only'], C)
    if code != 0:
        print(f'141{app} did not build')
        sys.exit(1)
    spec_args = [l.split()[1:] for l in open(f'{d}/expected.spec') if l.split()[:1] == ['args']][0]
    print(f'==== 141{app}')
    for s in ['141'] + [str(i) for i in range(1, 21)]:
        code = run_app(d, spec_args + ['--seed', s])
        if code != 0:
            print(f'seed {s}: exit {code}')
            continue
        regions(d, 'seed %3s  ' % s)
    shader = glob.glob(f'{d}/Source/Shaders/*.comp')
    assert len(shader) == 1, shader
    keep = open(shader[0], encoding='utf-8').read()
    for way in ('floor', 'ceil'):
        # The picture's store, its value rounded to a level first: the shader is compiled when the app runs.
        s, n = STORE.subn(lambda m: 'imageStore(picture, pixel, vec4(%s(%s * 255.0) / 255.0, 1.0));' % (way, m.group(1)),
                          keep)
        assert n == 1, n
        open(shader[0], 'w', encoding='utf-8', newline='\n').write(s)
        code = run_app(d, spec_args)
        if code != 0:
            print(f'{way}: exit {code}')
            continue
        regions(d, '141 %-5s ' % way)
shutil.rmtree(WORK, ignore_errors=True)
print('seeds exit 0')
