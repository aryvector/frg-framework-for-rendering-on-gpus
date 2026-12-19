"""Lesson 83: what the picture did in the runs that stop at stage 4 or pass, which appvariants.out does not show.
Each app as it is, then each named mistake (variants/NAME.patch), built and run as RunApps does (refapp.py: the
reference framework, the five stages, the spec of Apps/83a or Apps/83b); the capture the run wrote is compared with the
reference app's capture of this same run of the script, pixel by pixel. The framework's messenger returns VK_FALSE:
the layer reports, the call still reaches the driver, and the frame is captured before the framework counts the layer's
errors and ends the run. For a run that stopped at stage 4 the capture is then checked against expected.spec as stage
5 would have checked it. Also measured: the census's three bars (rows of the bar's colour up from row 399 at x = 432,
464, 496, and that height / 3, the count it shows), and App A with one frame against two.
    python compare.py <your course folder> > compare.out 2>&1
    python compare.py diff REFERENCE.png OTHER.png      python compare.py bars CAPTURE.png      (the two measures alone)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device; needs Pillow. It
reads the maintainer's files (the answers and frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from compare.sh."""
import os, re, shutil, subprocess, sys
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)


def diff(ref, other):
    a = Image.open(ref).convert("RGB"); b = Image.open(other).convert("RGB")
    assert a.size == b.size, (a.size, b.size)
    pa = a.load(); pb = b.load(); w, h = a.size
    n = 0; largest = 0; first = None
    for y in range(h):
        for x in range(w):
            if pa[x, y] != pb[x, y]:
                n += 1
                largest = max(largest, max(abs(p - q) for p, q in zip(pa[x, y], pb[x, y])))
                if first is None: first = (x, y, pa[x, y], pb[x, y])
    return (f"{n} of {w * h} pixels differ" + ("" if n == 0 else
            f"; largest difference of one channel {largest} of 255; first at ({first[0]}, {first[1]}): rgb{first[2]} in the reference, rgb{first[3]} here"))


def bars(png):
    p = Image.open(png).convert("RGB").load()
    for name, x, colour in (("cottages", 432, (217, 100, 74)), ("barns", 464, (181, 131, 90)), ("towers", 496, (143, 168, 200))):
        rows = 0
        while 399 - rows >= 0 and p[x, 399 - rows] == colour: rows += 1
        assert rows % 3 == 0, rows
        print(f"bar of {name}: {rows} rows of rgb{colour} at x = {x}, a count of {rows // 3}")


if sys.argv[1] == 'diff': print(diff(sys.argv[2], sys.argv[3])); sys.exit(0)
if sys.argv[1] == 'bars': bars(sys.argv[2]); sys.exit(0)

from wintools import Lock
from refapp import refapp, shadertool

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
COURSE = os.path.abspath(sys.argv[1]).replace('\\', '/')
ANSWER = HERE + '/../answer'
WORK = f'{SCRATCH_DIR}/compare83'
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs for the apps
sys.stdout.reconfigure(line_buffering=True)
shutil.rmtree(WORK, ignore_errors=True); os.makedirs(WORK)

V = subprocess.run(['vulkaninfo'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout.splitlines()
print(next(re.sub(r'  +', ' ', l.strip()) for l in V if 'deviceName' in l))
print(next(l.strip() for l in V if 'VK_LAYER_KHRONOS_validation' in l))


def check(png, d):
    """What stage 5 says of a capture: the FAILED lines and the count."""
    _, text = shadertool(COURSE, ['--check-image', png, '--spec', f'{d}/expected.spec'], d)
    return [l for l in text.splitlines() if re.search(r'passing|FAILED', l)]


def build(name, app, patch):
    """The app's folder, made from the answer (and the patch), run once as RunApps does: (folder, the run's lines)."""
    d = f'{WORK}/{name}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{ANSWER}/{app}', d], capture_output=True)
    shutil.copy(f'{COURSE}/Apps/83{app}/expected.spec', d)
    print(f'==== {name}')
    if patch:
        print(''.join(open(patch, encoding='utf-8').readlines()[:2]), end='')
        if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d).returncode:
            print('the patch does not apply'); return None, ''
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        rc, text = refapp(d, [], COURSE)
    stage = [l for l in text.splitlines() if re.match(r'^\[[0-9]/5\]', l)][-1]
    said = []
    for m in re.finditer(r'[0-9]+ of [0-9]+ passing|The validation layer reported [0-9]+ error\(s\)|^ *exit code [0-9]+', text, re.M):
        if m.group(0).strip() not in said: said.append(m.group(0).strip())
    print(f'refapp: exit {rc}; {stage}' + ''.join('; ' + s for s in said))
    return d, text


def again(d, frames):
    """The app of d run once more with that many frames, its capture in d/frames<N>.png, checked."""
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        rc = subprocess.run([f'{d}/Build/app.exe', '--output_folder', f'{d}/out{frames}', '--output_image',
                             f'{d}/frames{frames}.png', '--frames', str(frames)], capture_output=True).returncode
    print(f'--frames {frames}: exit code {rc}')
    for l in check(f'{d}/frames{frames}.png', d): print(l)


def log(d):
    return open(f'{d}/Build/run.log', encoding='utf-8', errors='replace').read()


d, _ = build('reference-a', 'a', '')
print(re.search(r'validation o[nf]*', log(d)).group(0))
ref_a = f'{WORK}/reference-a/Output/RunApps/capture.png'
print(f'against renders/reference-a.png: {diff(HERE + "/reference-a.png", ref_a)}')
bars(ref_a)
again(d, 1)
print(f'one frame against two: {diff(ref_a, d + "/frames1.png")}')

d, _ = build('reference-b', 'b', '')
for l in log(d).splitlines():
    if 'drawing with' in l: print(re.sub(r' *[A-Za-z]*\.cpp:[0-9]*$', '', re.sub(r'^[0-9:.]* *[A-Z]* *', '', l)))
print(f'against renders/reference-b.png: {diff(HERE + "/reference-b.png", WORK + "/reference-b/Output/RunApps/capture.png")}')

for name in ('a03-counts-not-reset', 'a07-no-barrier-before-draws', 'a08-barrier-indirect-only', 'a09-no-barrier-after-fills',
             'a10-one-call-of-three', 'b02-stride-16', 'b06-far-first', 'b11-opengl-depth', 'b13-pipeline-one-sample',
             'b14-depth-one-sample'):
    app = name[0]
    d, text = build(name, app, f'{HERE}/variants/{name}.patch')
    if d is None: continue
    cap = f'{d}/Output/RunApps/capture.png'
    if os.path.isfile(cap):
        print(f'against reference-{app}: {diff(f"{WORK}/reference-{app}/Output/RunApps/capture.png", cap)}')
        if '[5/5]' not in text:   # stopped at stage 4: what stage 5 would have said of the capture
            said = [re.sub(r'^ *FAILED *', 'FAILED: ', re.sub(r'   Add --verbose.*', '', l)).strip() for l in check(cap, d)]
            print('the capture against expected.spec: ' + '; '.join(said))
    else:
        print('no capture was written')
    if name.startswith('a03-'):
        bars(cap)
        again(d, 1)
        print(f"one frame against the reference's one frame: {diff(WORK + '/reference-a/frames1.png', d + '/frames1.png')}")
