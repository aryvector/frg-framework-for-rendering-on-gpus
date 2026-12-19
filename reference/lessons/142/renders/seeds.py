"""Lesson 142's two apps with other random numbers: each finished reference app (../answer, unmarked) built once against
the reference framework (refapp.py), then run as RunApps runs it (the spec's args) with --seed 1 to 10 and with its
default, 142; every region check's value in each run (regions.py), and App B's three bar pixels. Then the default seed
again with every value stored already rounded down to an 8-bit level, and rounded up, as a GPU may store a value that
falls between two levels as either ("should round to nearest").
    python seeds.py <your course folder> > seeds.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name."""
import glob, os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
sys.stdout.reconfigure(line_buffering=True)
WORK = f'{SCRATCH_DIR}/seeds142'
# Every value a shader gives the picture: App A's one store, App B's three (the mean, the standard error, the bar).
STORE = re.compile(r'imageStore\(picture, (pixel(?: \+ ivec2\(0, kRows\))?), vec4\((1\.0 - exp\(-after\)|vec3\(mean\)|'
                   r'vec3\(4\.0 \* error\)|inBar \? colour : vec3\(0\.08\)), 1\.0\)\);')


def show(d, label):
    """One run's lines: the label and regions.py's values of the capture, then the colour of any pixel check."""
    r = subprocess.run([sys.executable, f'{HERE}/regions.py', f'{d}/expected.spec', f'{d}/seed.png'],
                       capture_output=True, text=True)
    sys.stdout.write(label + r.stdout)
    im = Image.open(f'{d}/seed.png').convert('RGB')
    seen = [f'({w[1]}, {w[2]}) rgb{im.getpixel((int(w[1]), int(w[2])))}'
            for w in map(str.split, open(f'{d}/expected.spec', encoding='utf-8')) if w[:1] == ['pixel']]
    if seen:
        print('          pixels: ' + ', '.join(seen))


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
    shutil.copy(f'{C}/Apps/142{app}/expected.spec', d)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, _ = refapp(d, ['--build-only'], C)
    if code != 0:
        print(f'142{app} did not build')
        sys.exit(1)
    spec_args = [l.split()[1:] for l in open(f'{d}/expected.spec', encoding='utf-8') if l.split()[:1] == ['args']][0]
    print(f'==== 142{app}')
    for s in ['142'] + [str(i) for i in range(1, 11)]:
        code = run_app(d, spec_args + ['--seed', s])
        if code != 0:
            print(f'seed {s}: exit {code}')
            continue
        show(d, 'seed %3s  ' % s)
    shader = glob.glob(f'{d}/Source/Shaders/*.comp')
    assert len(shader) == 1, shader
    keep = open(shader[0], encoding='utf-8').read()
    for way in ('floor', 'ceil'):
        # Every value the picture is given, rounded to a level first: the shader is compiled when the app runs.
        s, n = STORE.subn(lambda m: 'imageStore(picture, %s, vec4(%s((%s) * 255.0) / 255.0, 1.0));'
                          % (m.group(1), way, m.group(2)), keep)
        assert n in (1, 3), n
        open(shader[0], 'w', encoding='utf-8', newline='\n').write(s)
        code = run_app(d, spec_args)
        if code != 0:
            print(f'{way}: exit {code}')
            continue
        show(d, '142 %-5s ' % way)
shutil.rmtree(WORK, ignore_errors=True)
print('seeds exit 0')
