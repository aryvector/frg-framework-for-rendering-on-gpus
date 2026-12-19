"""Lesson 115: seven more measurements of the two finished reference apps, each with one change, built and run with
the reference framework as appvariants.py does (refapp.py).
    python more.py <your course folder> > more.out 2>&1
  a-depth, a-not-walked: the app is built, then run as stage 4 runs it, without the checks of the shader or the
  picture, and pixels of its capture are printed. The others: the five stages, as in appvariants.out.
  b-one-bottom-level's capture is kept as b11-one-bottom-level.png.
Run on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 (validation layer 1.4.357) and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the maintainer's files (the answers, frgtools), not
in your copy, so it does not ship (renders/.noship). Ported by hand from more.sh."""
import os, re, shutil, subprocess, sys
from PIL import Image
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
COURSE = os.path.abspath(sys.argv[1]).replace('\\', '/')
ANSWER = f'{HERE}/../answer'
WORK = f'{SCRATCH_DIR}/more115'
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']
sys.stdout.reconfigure(line_buffering=True)
shutil.rmtree(WORK, ignore_errors=True); os.makedirs(WORK)
print('validation layer: 1.4.357, the Vulkan SDK\'s')


def fresh(name, app, words):
    d = f'{WORK}/{name}'
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{ANSWER}/{app}', d], capture_output=True, check=True)
    shutil.copy(f'{COURSE}/Apps/115{app}/expected.spec', d)
    print(f'==== {name}\nChange: {words}')
    return d


def change(d, file, old, new):
    path = f'{d}/Source/{file}'
    text = open(path, encoding='utf-8').read()
    if text.count(old) != 1: sys.exit(f'{file}: the text to change is there {text.count(old)} times')
    open(path, 'w', encoding='utf-8', newline='').write(text.replace(old, new))


def strip_dir(text, d):
    """text without the run's folder in front of a path: as given, as the app resolves it (work/scratch is a link to
    another folder), with either slash."""
    for base in {d, os.path.realpath(d)}:
        for form in {base.replace('\\', '/'), base.replace('/', '\\')}:
            text = text.replace(form + '/', '').replace(form + '\\', '')
    return text

def skip_hints(text):   # refapp's lines without the paragraphs under a failed check (Why this matters, Hint)
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False
        if l: out.append(l)
    return out


def stages(d):
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], COURSE)
    for l in skip_hints(strip_dir(text, d)): print(l)
    print(f'exit: {code}')
    log = open(f'{d}/Build/run.log', encoding='utf-8', errors='replace').read() if os.path.isfile(f'{d}/Build/run.log') else ''
    ids = sorted(set(re.findall(r'VUID-[A-Za-z0-9_-]*', log)))
    if ids: print('VUIDs: ' + ' '.join(ids))


def alone(d):
    """Built, then run as stage 4 runs it, with no check of the shader or the picture. The capture's path, or None."""
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--build-only'], COURSE)
    if code: print('did not build'); return None
    out = f'{d}/Output/RunApps'; os.makedirs(out, exist_ok=True)
    p = subprocess.run([f'{d}/Build/app.exe', '--output_folder', out, '--output_image', f'{out}/capture.png'],
                       capture_output=True, text=True, errors='replace', timeout=300)
    log = p.stdout + p.stderr
    print(f'exit code: {p.returncode}, validation errors: {len(re.findall(r"ERROR +Validation", log))}')
    return f'{out}/capture.png'


def clean(d):
    shutil.rmtree(f'{d}/Build', ignore_errors=True); shutil.rmtree(f'{d}/Output', ignore_errors=True)


d = fresh('a-depth', 'a', "the pixel's colour is t / reach, the hit's depth between the planes, in all three channels")
change(d, 'Shaders/chain.comp', 'colour = mix(lit, kSky, 0.85 * t / reach);', 'colour = vec3(t / reach);')
png = alone(d)
if png:
    im = Image.open(png).convert('RGB')
    for x, y, what in ((209, 184, 'link 9, the far side'), (402, 379, 'link 2, the near side')):
        r, g, b = im.getpixel((x, y))
        print(f'pixel ({x}, {y}), {what}: rgb({r}, {g}, {b}), t / reach = {r} / 255 = {r / 255:.3f}')
clean(d)

d = fresh('a-not-walked', 'a', "no rayQueryProceedEXT: the query is never walked (appvariants' a03, which stage 3 stops "
          "before the app runs)")
change(d, 'Shaders/chain.comp', '    while (rayQueryProceedEXT(query)) {}\n', '')
png = alone(d)
if png:
    im = Image.open(png).convert('RGB')
    colours = im.getcolors(1 << 20)
    print(f'{im.width} x {im.height} pixels, {len(colours)} colour(s): '
          + ', '.join(f'rgb{c} {n} times' for n, c in colours[:4]))
clean(d)

d = fresh('a-range-64', 'a', 'the push-constant range 64 bytes, not the 68 of Camera')
change(d, 'Chain.cpp', '.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Camera))',
       '.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 64u)')
stages(d); clean(d)

d = fresh('b-one-bottom-level', 'b', "every record naming the sphere's bottom level (appvariants' b11), for its picture")
if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', f'{HERE}/variants/b11-one-bottom-level.patch'],
                  cwd=d, capture_output=True).returncode:
    print('the patch does not apply')
stages(d)
if os.path.isfile(f'{d}/Output/RunApps/capture.png'):
    shutil.copy(f'{d}/Output/RunApps/capture.png', f'{HERE}/b11-one-bottom-level.png')
clean(d)

d = fresh('b-range-12', 'b', 'Light is the glm::vec3 alone: a push-constant range of 12 bytes, and 12 bytes pushed')
change(d, 'Planet.hpp', '        float     unused;\n', '')
change(d, 'Planet.cpp', 'const Light   light{LampPosition(), 0.f};', 'const Light   light{LampPosition()};')
stages(d); clean(d)

d = fresh('b-no-aspect', 'b', "the ray's x not multiplied by the aspect")
change(d, 'Shaders/planet.comp', 'screen.x * aspect * kTanHalf', 'screen.x * kTanHalf')
stages(d); clean(d)

d = fresh('b-y-added', 'b', "the ray's y added, not subtracted")
change(d, 'Shaders/planet.comp', '- screen.y * kTanHalf * up', '+ screen.y * kTanHalf * up')
stages(d); clean(d)
shutil.rmtree(WORK, ignore_errors=True)
