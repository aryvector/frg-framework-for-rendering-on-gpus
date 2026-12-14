"""Lesson 04's demonstration renders and measurements, from the files beside this script and the page's step shaders.
    python make.py COURSE [FOLDER] > make.out 2> words.out
COURSE is the course folder (the one holding shadertool.bat); FOLDER, if given, is an empty folder to render in, kept
afterwards; without it a temporary folder is used and removed. Needs Python with Pillow, and the Vulkan SDK's
vulkaninfo on PATH. It reads the maintainer's ../shaders/step-*.frag, ../turn/ring.frag and ../sim/, so it runs only
in the maintainer's bundle (renders/.noship); make.out ships.
Made on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe (the layer and device are printed at the end); each
run is shadertool.bat, as typed at a prompt.

uv, hard, smooth and two.frag are the page's Step 1 to 4 code; each picture is compared with lessons/images/04-*.png,
and the two zooms are recomputed (the 16 by 16 pixels at (168, 112), each drawn 16 times larger).
aspect.frag is Step 4's correction on a 2:1 picture; aspect_xonly.frag stretches uv.x and leaves the centre alone.
The four-pixel ramps are the step shaders at --size 4 4; minus_int.frag is Step 9 with "- 1" for "- 1.0";
over.frag writes t - 1.0 into red (Step 10's reason for clamping where the value is used).
aspect_none.frag is Step 4's circle in plain uv; its red extents, and aspect_xonly's, are measured on 128 by 64.
../turn/ring.frag is Step 12's answer; its picture is compared with lessons/images/04-ring.png.
Last, Steps 8 to 10's shaders are checked against lesson04.spec with Step 11's command, and the text and the picture
the checks read are compared with the simulation's record (../sim/step-N.txt, lessons/images/04-step-N.png)."""
import os, re, shutil, subprocess, sys, tempfile, warnings
from pathlib import Path
from PIL import Image
warnings.simplefilter('ignore', DeprecationWarning)   # Pillow's getdata, still right
sys.stdout.reconfigure(newline='\n')                  # make.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent; L = H.parent
W = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else Path(tempfile.mkdtemp())
W.mkdir(parents=True, exist_ok=True)
for f in list(H.glob('*.frag')) + [L / 'turn' / 'ring.frag']: shutil.copy(f, W)
for k in (8, 9, 10): shutil.copy(L / 'shaders' / f'step-{k}.frag', W / f'step{k}.frag')
os.chdir(W)
ENV = dict(os.environ, FRG_NO_RECORD='1')
IMAGES = C / 'lessons' / 'images'


def tool(*args):
    """shadertool.bat with these arguments, as typed at a prompt in this folder; its output (both streams) and exit code."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + list(args), stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.stdout, r.returncode


def render(frag, png, w, h):
    log, rc = tool('--file', frag, '--headless', '--out', png, '--size', str(w), str(h))
    if rc: print(f'  {frag} FAILED'); print(log)


def rgb(png): return Image.open(png).convert('RGB')


for n in ('uv', 'hard', 'smooth', 'two', 'ring'):
    render(f'{n}.frag', f'{n}.png', 256, 256)
    same = Path(f'{n}.png').read_bytes() == (IMAGES / f'04-{n}.png').read_bytes()
    print(f'{n}.png is byte-identical to 04-{n}.png' if same else f'{n}.png DIFFERS from 04-{n}.png')
for n in ('hard', 'smooth'):
    z = rgb(f'{n}.png').crop((168, 112, 184, 128)).resize((256, 256), Image.NEAREST)
    shipped = rgb(IMAGES / f'04-{n}-zoom.png')
    print(f'{n}: the zoom is {"the same as" if z.tobytes() == shipped.tobytes() else "NOT the same as"} 04-{n}-zoom.png')
print('two.png at (128, 128):', rgb('two.png').getpixel((128, 128)))

print()
print("Step 4 on a 128 by 64 picture, with fixit 04a's spec (a circle, radius 19):")
spec04a = next(C.glob('originals/fixit/04a-*')) / 'fixit.spec'
for f in ('aspect_xonly', 'aspect'):
    log, rc = tool('--file', f + '.frag', '--check', str(spec04a))
    line = next((l.strip() for l in log.splitlines() if l.startswith('  ') and ' passing' in l), '?')
    print(f'  {f + ".frag:":18s} ' + line.split('   Add')[0])

print()
print("Step 4's circle on a 128 by 64 picture, where red is above 127 (pixel columns and rows, from 0):")
for f in ('aspect_none', 'aspect_xonly', 'aspect'):
    render(f + '.frag', f + '.png', 128, 64)
    im = rgb(f + '.png')
    pts = [(x, y) for y in range(im.height) for x in range(im.width) if im.getpixel((x, y))[0] > 127]
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
    print(f'  {f + ".frag:":18s} x {min(xs)} to {max(xs)} ({max(xs) - min(xs) + 1} across), '
          f'y {min(ys)} to {max(ys)} ({max(ys) - min(ys) + 1} down)')

print()
print('Red in the four pixels of a 4 by 4 picture (every row is the same):')
for f in ('step8', 'step9', 'step10', 'minus_int', 'over'):
    render(f + '.frag', f + '.png', 4, 4)
    im = rgb(f + '.png')
    rows = {tuple(im.getpixel((x, y))[0] for x in range(4)) for y in range(4)}
    print(f'  {f + ".frag:":18s} ' + (', '.join(map(str, rows.pop())) if len(rows) == 1 else 'rows differ: ' + str(rows)))
render('over.frag', 'over256.png', 256, 256)
print('  over.frag at 256 by 256: the largest red is', max(rgb('over256.png').tobytes()[0::3]))

print()
print("Steps 8 to 10 with Step 11's command, against the simulation's record:")
for k in (8, 9, 10):
    os.makedirs(f'check{k}', exist_ok=True); os.chdir(f'check{k}')   # each check's .frg_check.png in its own folder
    log, rc = tool('--file', f'../step{k}.frag', '--check', str(C / 'shader-specs' / 'lesson04.spec'), '--verbose')
    text = '\n'.join(l for l in log.splitlines() if not l.startswith('[shadertool] wrote')).strip('\n')
    sim = (L / 'sim' / f'step-{k}.txt').read_text(encoding='utf-8').strip('\n')
    count = next((l.strip() for l in text.splitlines() if ' passing' in l), '?')
    pic = Path('.frg_check.png').read_bytes() == (IMAGES / f'04-step-{k}.png').read_bytes()
    print(f'  step{k}.frag: {count} exit {rc}; the text is {"the same as" if text == sim else "NOT the same as"} '
          f'sim/step-{k}.txt; the picture is {"byte-identical to" if pic else "NOT the same as"} 04-step-{k}.png')
    os.chdir(W)

print()
info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
layer = re.search(r'^VK_LAYER_KHRONOS_validation .*?(\d+\.\d+\.\d+)\s+version', info, re.M)
device = re.search(r'deviceName\s*=\s*(.*)', info)
print(f"validation layer: VK_LAYER_KHRONOS_validation {layer.group(1) if layer else 'not found'}; "
      f"device: {device.group(1).strip() if device else 'not found'}")
os.chdir(H)
if len(sys.argv) <= 2: shutil.rmtree(W, ignore_errors=True)
