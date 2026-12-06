"""Renders Lesson 09's background pictures and prints every number the page quotes.
    python make.py COURSE IMAGES > make.out
COURSE is the course folder (the one holding shadertool.bat). IMAGES is a scratch folder where measure.py writes the
page's pictures (09-*.png); the last five lines compare them, pixel by pixel, with the course's lessons/images/09-*.png.
IMAGES may not be the course's lessons/images: that would overwrite them and compare each file with itself. The
renders (.png, and the generated exp*.frag, maxaround.frag and nomvp.frag) are written next to this script.
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357, vulkaninfoSDK) and Mesa 25.2.8's lavapipe,
llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318: the first lines below print them. Each render is shadertool.bat, as
typed at a prompt, run in a scratch folder (never the course folder: shadertool --check writes .frg_check.png where it
runs). Maintainer only (renders/.noship): it reads ../shaders/step-9.frag (the answer), spells the answer's specular
line in its replacements, and imports wintools from frgtools. The Linux make.sh it replaces is kept in
frgtools/pre-style4/renders-linux/09."""
import platform, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # make.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); IMAGES = Path(sys.argv[2]).resolve(); R = Path(__file__).resolve().parent
if IMAGES == (C / 'lessons' / 'images').resolve(): sys.exit('IMAGES must be a scratch folder, not the course\'s lessons/images')
A = R.parent / 'shaders' / 'step-9.frag'
ENV = bat_env({'FRG_NO_RECORD': '1'})
WORK = tempfile.mkdtemp()


def tool(*args):
    """shadertool.bat with these arguments in the scratch folder: its standard output, error output and exit code."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + [str(a) for a in args], cwd=WORK,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.stdout, r.stderr, r.returncode


def r(frag, geometry, png):
    out, err, rc = tool('--file', R / frag, '--geometry', geometry, '--headless', '--out', R / png, '--size', 256, 256)
    if rc != 0: sys.exit(f'shadertool failed ({rc}): {frag}\n{out}{err}')


def changed(text, old, new):
    """text with old replaced by new; old must be there exactly once (make.sh's sed, which also had to change something)."""
    if text.count(old) != 1: sys.exit(f'not found once: {old}')
    return text.replace(old, new)


def write(name, text): (R / name).write_text(text, encoding='utf-8', newline='\n')


# what ran: the system, the validation layer's version and the GPU (the page names layer 1.4.357 on lavapipe)
print('system:', platform.platform())
info = subprocess.run(['vulkaninfoSDK', '--summary'], capture_output=True, text=True, encoding='utf-8',
                      errors='replace').stdout.splitlines()
for l in info:
    if any(k in l for k in ('VK_LAYER_KHRONOS_validation', 'deviceName', 'apiVersion', 'driverInfo')): print(' '.join(l.split()))
r(A, 'sphere-low', 'lit-low.png')
r('nonorm.frag', 'sphere-low', 'nonorm-low.png')
r(A, 'sphere', 'lit-fine.png')
r('nonorm.frag', 'sphere', 'nonorm-fine.png')
r('ambient1.frag', 'sphere-low', 'ambient1.png')
r('length.frag', 'sphere-low', 'length-low.png')
r('length.frag', 'sphere', 'length-fine.png')
r('ndotl.frag', 'sphere-low', 'ndotl.png')
r('specular.frag', 'sphere-low', 'specular.png')
r('lv.frag', 'sphere-low', 'lv.png')
r('phong8.frag', 'sphere-low', 'phong8.png')
r('phong10.frag', 'sphere-low', 'phong10.png')
r('phong32.frag', 'sphere-low', 'phong32.png')
# the answer with other exponents, and with the max around the pow instead of inside it
ANSWER = A.read_text()
for n in (16, 24, 28, 36, 40, 64):
    write(f'exp{n}.frag', changed(ANSWER, 'dot(N, H)), 32.0)', f'dot(N, H)), {n}.0)'))
    r(f'exp{n}.frag', 'sphere-low', f'exp{n}.png')
write('maxaround.frag', changed(ANSWER, 'pow(max(0.0, dot(N, H)), 32.0)', 'max(0.0, pow(dot(N, H), 32.0))'))
r('maxaround.frag', 'sphere-low', 'maxaround.png')
# Step 5: the answer with u_mvp left out of its block. --strict: a validation error would make the exit code not 0;
# its error output is everything shadertool and the validation layer wrote there.
write('nomvp.frag', changed(ANSWER, '    mat4  u_mvp;\n', ''))
out, err, rc = tool('--file', R / 'nomvp.frag', '--geometry', 'sphere-low', '--headless', '--out', R / 'nomvp.png',
                    '--size', 256, 256, '--strict')
print(f'nomvp.frag: render exit code {rc} with --strict; validation messages (lines with [vulkan:): '
      f'{sum("[vulkan:" in l for l in err.splitlines())}')
print('nomvp.frag: validation layer loaded for that run:', 'no' if 'validation layers not installed' in err else 'yes')
# the variants against the lesson's checks
for f in ('exp16', 'exp24', 'exp28', 'exp36', 'exp40', 'exp64', 'maxaround', 'nomvp'):
    out, err, rc = tool('--file', R / f'{f}.frag', '--check', C / 'shader-specs' / 'lesson09.spec', '--verbose')
    n, failed = '', ''
    for l in (out + err).splitlines():
        if 'FAILED' in l: failed += '\n    fails: ' + l.lstrip(' ')[len('FAILED'):].lstrip(' ')
        if ' passing' in l: w = l.split(); n = f'{w[0]} of {w[2]}'
    print(f'{f}.frag: {n}{failed}')
for script, args in (('edges.py', []), ('measure.py', [R, IMAGES])):
    m = subprocess.run([sys.executable, str(R / script)] + [str(a) for a in args], capture_output=True, text=True)
    if m.returncode != 0: sys.exit(m.stderr)
    print(m.stdout.replace('\r\n', '\n'), end='')
# the page's pictures: measure.py's copies of these renders against the files the course shows (lessons/images)
from PIL import Image
for n in ('lit-low', 'nonorm-low', 'length-low', 'ndotl', 'specular'):
    a, b = (Image.open(d / f'09-{n}.png').convert('RGBA') for d in (IMAGES, C / 'lessons' / 'images'))
    same = a.size == b.size and a.tobytes() == b.tobytes()
    print(f"09-{n}.png as measure.py writes it from these renders, and the course's lessons/images/09-{n}.png: pixels",
          'identical' if same else 'DIFFER')
