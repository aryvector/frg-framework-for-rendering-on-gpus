"""Lesson 143, App B: which normal the closest hit reads. amd-143b-24nov.png (beside this script, in the maintainer's
folder: it is not part of the course) is the learner's capture of App B on an AMD Radeon RX 9070 XT (24 November 2026),
made by the shader of before this run, which wrote the normal for every candidate, also one whose report the ray's
range then refused. Here the finished app (../answer/b, unmarked) is built and run as RunApps does (refapp.py), four
ways: as it is (the normal written only for a report inside [gl_RayTminEXT, gl_RayTmaxEXT]); with the two guards taken
out (the shader of before, run b20); with the guards out and a ball behind the ray not reported at all, its normal
still written; and with the guards out and a ball behind the ray neither reported nor written. The last two differ only
in that one write. For each: every region check's value (regions.py), and how far the picture is from the AMD capture
(the mean of |difference| over every pixel and colour, in 8-bit levels, and the pixels where some colour is more than 8
levels off). Last, the AMD capture itself: its region values, and the course's shadertool's verdict on it.
    python attribute.py <your course folder> > attribute.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name."""
import os, re, shutil, subprocess, sys
from PIL import Image
from wintools import Lock, bat_env
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the programs built here
sys.stdout.reconfigure(line_buffering=True)
WORK = f'{SCRATCH_DIR}/attribute143'
AMD = f'{HERE}/amd-143b-24nov.png'

G1 = ('        if (!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT))\n'
      '            return;   // a report that would be refused (or a NaN): write no attribute for it\n', '')
G2 = ('    if (!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT))\n'
      '        return;   // behind the ray, past a nearer hit, or a NaN: write no attribute for it\n', '')
NOT_REPORTED = ('    reportIntersectionEXT(t, kBall);\n',
                '    if (t < 0.0)\n        return;   // the normal is written; only the report is left out\n'
                '    reportIntersectionEXT(t, kBall);\n')
NEITHER = ('    normal = (oc + t * d) / ball.w;\n',
           '    if (t < 0.0)\n        return;   // neither the normal nor the report\n'
           '    normal = (oc + t * d) / ball.w;\n')


def show_regions(spec, png):
    r = subprocess.run([sys.executable, f'{HERE}/regions.py', spec, png], capture_output=True, text=True)
    sys.stdout.write(r.stdout)


def run(name, edits):
    d = f'{WORK}/{name}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/b', d], stdout=subprocess.DEVNULL)
    shutil.copy(f'{C}/Apps/143b/expected.spec', d)
    print(f'==== {name}')
    if edits:
        p = f'{d}/Source/Shaders/shapes.rint'
        s = open(p, encoding='utf-8').read()
        for old, new in edits:
            assert s.count(old) == 1, old
            s = s.replace(old, new)
        open(p, 'w', encoding='utf-8', newline='\n').write(s)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], C)
    sys.stdout.write(''.join(l + '\n' for l in text.splitlines() if re.search('passing|exit code', l)))
    capture = f'{d}/Output/RunApps/capture.png'
    show_regions(f'{d}/expected.spec', capture)
    pa, pb = Image.open(capture).convert('RGB').tobytes(), Image.open(AMD).convert('RGB').tobytes()
    diffs = [abs(x - y) for x, y in zip(pa, pb)]
    far = sum(1 for i in range(0, len(diffs), 3) if max(diffs[i:i + 3]) > 8)
    print('against the AMD capture: mean |difference| %.3f levels; pixels more than 8 levels off: %d of %d'
          % (sum(diffs) / len(diffs), far, len(diffs) // 3))


shutil.rmtree(WORK, ignore_errors=True)
os.makedirs(WORK)
run('guarded', [])
run('unguarded', [G1, G2])
run('unguarded-behind-not-reported', [G1, G2, NOT_REPORTED])
run('unguarded-behind-neither-written-nor-reported', [G1, G2, NEITHER])
print('==== the AMD capture itself')
spec = f'{C}/Apps/143b/expected.spec'
show_regions(spec, AMD)
r = subprocess.run(['cmd', '/c', (C + '/shadertool.bat').replace('/', '\\'), '--check-image', AMD.replace('/', '\\'),
                    '--spec', spec.replace('/', '\\')],
                   cwd=WORK, env=bat_env({'FRG_NO_RECORD': '1'}), capture_output=True, text=True, errors='replace')
sys.stdout.write(''.join(l + '\n' for l in r.stdout.splitlines() if re.search('FAILED|passing', l)))
shutil.rmtree(WORK, ignore_errors=True)
