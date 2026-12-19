"""Lesson 62's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app, built and run as RunApps does (refapp.py: the reference framework, the five stages, the spec of Apps/62a or
Apps/62b). First each app as it is, then every variant; last, four runs with the course's GPU asked for subgroups 4
lanes wide (llvmpipe's LP_NATIVE_VECTOR_WIDTH=128: Lesson 62, Step 6).
    python appvariants.py <your course folder> > appvariants.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from appvariants.sh (the model: Lesson 56's renders/appvariants.py)."""
import glob, json, os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
ANSWER = HERE + '/../answer'
WORK = f'{SCRATCH_DIR}/appvariants62'
sys.stdout.reconfigure(line_buffering=True)
shutil.rmtree(WORK, ignore_errors=True)
os.makedirs(WORK)

LAYERS = os.environ.get('VK_LAYER_PATH', SDK.replace('\\', '/') + '/Bin').split(';')[0]
with open(LAYERS + '/VkLayer_khronos_validation.json', encoding='utf-8') as f:
    print('validation layer: ' + json.load(f)['layer']['api_version'] + ', from ' + LAYERS)
info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
print('device: ' + ', '.join(l.split('=', 1)[1].strip() for l in info.splitlines() if l.strip().startswith('deviceName')))


def skip_hints(text):
    """refapp's lines without the paragraphs under a failed check (Why this matters, Hint), and no empty line."""
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False
        if l.strip(): out.append(l)
    return ''.join(l + '\n' for l in out)


def one(name, app, patch='', env=None):
    d = f'{WORK}/{name}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{ANSWER}/{app}', d], capture_output=True)
    shutil.copy(f'{C}/Apps/62{app}/expected.spec', d)
    print('==== ' + name)
    if env: print('Environment: ' + ' '.join(f'{k}={v}' for k, v in env.items()))
    if patch:
        with open(patch, encoding='utf-8') as f: sys.stdout.write(''.join(f.readlines()[:2]))
        if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d).returncode:
            print('the patch does not apply'); return
    old = dict(os.environ)
    os.environ.update(env or {})
    try:
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            code, text = refapp(d, [], C)
    finally:
        os.environ.clear(); os.environ.update(old)
    real = os.path.realpath(d).replace('\\', '/')   # the app logs its folder as Windows resolves it: drop that too
    for p in (d + '/', real + '/', real.replace('/', '\\') + '\\'): text = text.replace(p, '')
    sys.stdout.write(skip_hints(text))
    print(f'exit: {code}')
    log = f'{d}/Build/run.log'
    if os.path.isfile(log):
        with open(log, encoding='utf-8', errors='replace') as f:
            for l in f:
                if re.search(r'Sparkle +subgroups: |Setup failed', l):
                    print(re.sub(r'^[0-9:.]* *[A-Z]* *', '', l.rstrip())[:150])
    capture = f'{d}/Output/RunApps/capture.png'
    if name in ('reference-a', 'reference-b'): shutil.copy(capture, f'{HERE}/{name}.png')   # counts.py reads App B's
    # App B's edge pixel, (46, 18), as the capture holds it: the reference, one sample, and the shader's own encoding.
    if name in ('reference-b',) or name.startswith(('m01-', 'g05-')):
        print('pixel (46, 18) of the capture:', Image.open(capture).convert('RGB').getpixel((46, 18)))


W4 = {'LP_NATIVE_VECTOR_WIDTH': '128'}
one('reference-a', 'a')
one('reference-b', 'b')
for p in sorted(glob.glob(HERE + '/variants/*.patch')):
    p = p.replace('\\', '/')
    name = os.path.basename(p)[:-len('.patch')]
    one(name, 'a' if name[0] in 'ard' else 'b', p)
one('reference-a-4-wide', 'a', '', W4)
one('reference-b-4-wide', 'b', '', W4)
one('a08-place-from-local-index-4-wide', 'a', HERE + '/variants/a08-place-from-local-index.patch', W4)
one('a10-eight-written-in-4-wide', 'a', HERE + '/variants/a10-eight-written-in.patch', W4)
