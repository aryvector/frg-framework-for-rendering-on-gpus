"""Renders the pictures Lesson 08 shows outside its build steps, and prints the numbers the page quotes.
    python make.py COURSE IMAGES > make.out
COURSE is the course folder (the one holding shadertool.bat). IMAGES is where the page's pictures (08-first0.png and
the like) are written: the course's lessons/images to remake them, or a scratch folder; either way each is compared,
pixel by pixel, with the course's lessons/images copy. The renders (.png) and defaults/ are written next to this script.
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357, vulkaninfoSDK) and Mesa 25.2.8's lavapipe,
llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318 (printed below). Each render is shadertool.bat, as typed at a prompt,
run in a scratch folder (shadertool --check writes .frg_check.png where it runs).
Maintainer only (renders/.noship): it reads ../shaders (Steps 7 and 8's answers) and ../sim, and imports wintools from
frgtools. The Linux make.sh it replaces is kept in frgtools/pre-style4/renders-linux/08."""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # make.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); IMAGES = Path(sys.argv[2]).resolve(); R = Path(__file__).resolve().parent
L = R.parent; S = L / 'shaders'; COURSE_IMAGES = C / 'lessons' / 'images'
ENV = bat_env({'FRG_NO_RECORD': '1'})
W = Path(tempfile.mkdtemp())


def tool(*args, cwd=W):
    """shadertool.bat with these arguments: its standard output and exit code."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + [str(a) for a in args], cwd=cwd,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.stdout.replace('\r\n', '\n'), r.returncode


def render(*args):
    out, rc = tool(*args, '--headless')
    if rc != 0: sys.exit(f'shadertool failed ({rc}): {args}\n{out}')


inst = ('--vert', R / 'inst.vert', '--size', 256, 128)
render('--file', R / 'inst.frag', *inst, '--indirect-table', R / 'first0.txt', '--out', R / 'first0.png')
render('--file', R / 'inst.frag', *inst, '--indirect-table', R / 'first16.txt', '--out', R / 'first16.png')
render('--file', R / 'prim.frag', *inst, '--indirect-table', R / 'first0.txt', '--out', R / 'prim.png')
cube = ('--geometry', 'cube', '--size', 256, 256)
render('--file', R / 'face.frag', *cube, '--out', R / 'face.png')
render('--file', R / 'face.frag', '--vert', R / 'mirror.vert', *cube, '--out', R / 'face-mirror.png')
render('--file', S / 'step-8.frag', *cube, '--time', 1.9635, '--out', R / 'faces.png')
# Step 6: the same shader without --geometry cube. Step 8: the face number without its / 2 (the file is the answer
# with one change, so it is not kept).
render('--file', S / 'step-8.frag', '--time', 1.9635, '--size', 256, 256, '--out', R / 'nogeo.png')
A = (S / 'step-8.frag').read_text()
assert A.count('int face = gl_PrimitiveID / 2;') == 1
(W / 'nohalf.frag').write_text(A.replace('int face = gl_PrimitiveID / 2;', 'int face = gl_PrimitiveID;'), newline='\n')
render('--file', W / 'nohalf.frag', *cube, '--time', 1.9635, '--out', R / 'nohalf.png')
shutil.rmtree(R / 'defaults', ignore_errors=True)
out, rc = tool('--dump-defaults', R / 'defaults')
if rc != 0: sys.exit(f'--dump-defaults failed ({rc})\n{out}')

# What drew these: the GPU, its driver and the validation layer (runs of spaces made one).
info = subprocess.run(['vulkaninfoSDK', '--summary'], capture_output=True, text=True, encoding='utf-8',
                      errors='replace').stdout.splitlines()
for l in info:
    if re.search('VK_LAYER_KHRONOS_validation|apiVersion|deviceName|driverInfo', l): print(re.sub(r'\s+', ' ', l.strip()))
mirror = (R / 'mirror.vert').read_text().replace(
    '    gl_Position = pc.u_mvp * vec4(-in_pos.x, in_pos.y, in_pos.z, 1.0);   // mirrored: x is negated',
    '    gl_Position = pc.u_mvp * vec4(in_pos, 1.0);')
if mirror == (R / 'defaults' / 'default_mesh.vert').read_text(): print('mirror.vert = the default mesh vertex shader with x negated')

IMAGES.mkdir(parents=True, exist_ok=True)
saved = []
for f in ['first0', 'first16', 'prim']:
    a = Image.open(R / f'{f}.png').convert('RGB')
    print(f, 'greys left to right:', [a.getpixel((int((0.125 + 0.25 * i) * 256), 64))[0] for i in range(4)])
    if f != 'prim': a.save(IMAGES / f'08-{f}.png'); saved.append(f'08-{f}.png')
for f in ['face', 'face-mirror', 'faces']:
    a = Image.open(R / f'{f}.png').convert('RGB'); a.save(IMAGES / f'08-{f}.png'); saved.append(f'08-{f}.png')
    print(f, 'centre pixel', a.getpixel((128, 150)))
a = Image.open(R / 'nogeo.png').convert('RGB')
print('step-8.frag without --geometry, (pixels, colour):', a.getcolors())
a = Image.open(R / 'nohalf.png').convert('RGB')
print('face = gl_PrimitiveID, no / 2: check pixels in triangles 0, 1, 6, 7, 8, 9:',
      [a.getpixel(p) for p in [(67, 177), (98, 101), (187, 166), (159, 119), (115, 67), (161, 67)]])
for f in saved:
    same = Image.open(IMAGES / f).convert('RGB').tobytes() == Image.open(COURSE_IMAGES / f).convert('RGB').tobytes()
    print(f'{f}: {"pixel-identical to" if same else "DIFFERS from"} the course\'s lessons/images/{f}')

# Steps 7 and 8's answers with Step 6's check command, against the simulation's record (sim/step-N.txt, and the
# picture the checks read, .frg_check.png, against lessons/images/08-step-N.png). Each check in its own folder.
print()
print("Steps 7 and 8's answers with Step 6's check command, against the simulation's record:")
for k in (7, 8):
    d = W / f'check{k}'; d.mkdir()
    shutil.copy(S / f'step-{k}.frag', d / 'yours.frag')
    log, rc = tool('--file', 'yours.frag', '--check', C / 'shader-specs' / 'lesson08.spec', '--verbose', cwd=d)
    text = '\n'.join(l for l in log.splitlines() if not l.startswith('[shadertool] wrote')).strip('\n')
    sim = (L / 'sim' / f'step-{k}.txt').read_text(encoding='utf-8').strip('\n')
    count = next((l.strip() for l in text.splitlines() if ' passing' in l), '?')
    pic = Image.open(d / '.frg_check.png').convert('RGB').tobytes() == \
        Image.open(COURSE_IMAGES / f'08-step-{k}.png').convert('RGB').tobytes()
    print(f'  step-{k}.frag: {count} exit {rc}; the text is {"the same as" if text == sim else "NOT the same as"} '
          f'sim/step-{k}.txt; the picture is {"pixel-identical to" if pic else "NOT the same as"} 08-step-{k}.png')
shutil.rmtree(W, ignore_errors=True)
