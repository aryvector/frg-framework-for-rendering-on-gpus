"""Lesson 03's demonstration renders, made with the page's own commands and files.
    python make.py COURSE [FOLDER] > make.out
COURSE is the course folder (the one holding shadertool.bat); FOLDER, if given, is an empty folder to render in, kept
afterwards; without it a temporary folder is used and removed. Needs Python with Pillow, and the Vulkan SDK's
glslangValidator, spirv-dis and vulkaninfo on PATH.
Made on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe (the device and layer are printed at the end).
triangle.vert and triangle.frag are the page's Step 3 blocks, comments and all; flat.vert and flat.frag are the same
pair with the Step 5 qualifier; step1.vert is Step 1's block. The other files are the variations the page's sentences
describe, each named at its run below. Each picture is compared with the one the page shows (lessons/images/03-*.png)."""
import os, re, shutil, subprocess, sys, tempfile, warnings
from pathlib import Path
from PIL import Image
warnings.simplefilter('ignore', DeprecationWarning)   # Pillow 13's getdata, still right
sys.stdout.reconfigure(newline='\n')                  # make.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
W = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else Path(tempfile.mkdtemp())
W.mkdir(parents=True, exist_ok=True)
for f in list(H.glob('*.vert')) + list(H.glob('*.frag')): shutil.copy(f, W)
os.chdir(W)
ENV = dict(os.environ, FRG_NO_RECORD='1')


def fold(line, w=86):
    """fold -s -w 86, trailing spaces dropped: every line is wrapped at 86 columns, so the page can show it as it is."""
    out = []
    while len(line) > w:
        cut = line.rfind(' ', 0, w) + 1 or w
        out.append(line[:cut].rstrip()); line = line[cut:]
    return out + [line.rstrip()]


def say(text):
    for line in text.splitlines(): print('\n'.join(fold(line)))


def tool(*args):
    """shadertool.bat with these arguments, as typed at a prompt in this folder; its output (both streams) and exit code."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + list(args), stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.stdout, r.returncode


def run(out, *args):
    say('$ shadertool.bat ' + ' '.join(args) + f' --headless --out {out} --size 256 256')
    log, rc = tool(*args, '--headless', '--out', out, '--size', '256', '256')
    say('\n'.join(l for l in log.splitlines() if not l.startswith('[shadertool] wrote')))
    print(f'  exit code {rc}')


def same(png, page):
    ok = Path(png).read_bytes() == (C / 'lessons' / 'images' / page).read_bytes()
    print(f'  {png} is byte-identical to {page}' if ok else f'  {png} DIFFERS from {page}')


def check(frag):
    print(f'$ shadertool.bat --file {frag} --check shader-specs/lesson03.spec')
    log, rc = tool('--file', frag, '--check', str(C / 'shader-specs' / 'lesson03.spec'))
    for l in log.splitlines():
        if re.search('passing|FAIL', l): print('  ' + l.lstrip())
    print(f'  exit code {rc}')


def pixels(png): return list(Image.open(png).convert('RGB').getdata())


run('smooth.png', '--file', 'triangle.frag', '--vert', 'triangle.vert');        same('smooth.png', '03-smooth.png')
run('flat.png', '--file', 'flat.frag', '--vert', 'flat.vert');                  same('flat.png', '03-flat.png')
run('flatin.png', '--file', 'flat.frag', '--vert', 'triangle.vert');            same('flatin.png', '03-flat.png')
run('nowire.png', '--file', 'triangle.frag', '--geometry', 'plane');            same('nowire.png', '03-nowire.png')
print('  nowire.png: the blue channel takes the values', sorted({q[2] for q in pixels('nowire.png')}))
# Step 8's count: range.frag paints red where v_uv is outside 0 to 1 and green elsewhere, on this lesson's plane.
run('range.png', '--file', 'range.frag', '--geometry', 'plane')
d = pixels('range.png')
print('  range.png:', d.count((0, 255, 0)), 'green pixels,', d.count((255, 0, 0)), 'red pixels,',
      sum(1 for q in d if q not in ((0, 255, 0), (255, 0, 0), (0, 0, 0))), 'of any other colour but black')
# Step 1's vertex shader (step1.vert, the page's block) with Lesson 02, Step 2's red fragment shader (red.frag).
run('step1.png', '--file', 'red.frag', '--vert', 'step1.vert')
im = Image.open('step1.png').convert('RGB'); w, h = im.size
lit = [(x, y) for y in range(h) for x in range(w) if im.getpixel((x, y)) != (0, 0, 0)]
red = sum(1 for p in lit if im.getpixel(p) == (255, 0, 0))
print('  step1.png:', len(lit), 'lit pixels,', red, 'of them red; x', min(p[0] for p in lit), 'to', max(p[0] for p in lit),
      ', y', min(p[1] for p in lit), 'to', max(p[1] for p in lit))
# Step 8's other spelling: min(max(v_uv, 0.0), 1.0) in place of clamp, against the lesson's own spec.
check('minmax.frag')
# Step 5: an integer input of a fragment shader, declared without flat.
print('$ glslangValidator -V intnoflat.frag')
r = subprocess.run(['glslangValidator', '-V', 'intnoflat.frag', '-o', 'int.spv'], capture_output=True, text=True)
for l in [l for l in (r.stdout + r.stderr).splitlines() if 'ERROR' in l][:2]: print('  ' + l)
print(f'  exit code {r.returncode}')
# Step 9's red along row 128, read from the answer's picture (Step 8's, made by the simulation).
im = Image.open(C / 'lessons' / 'images' / '03-step-8.png').convert('RGB')
lit = [x for x in range(im.width) if im.getpixel((x, 128)) != (0, 0, 0)]
print('  03-step-8.png row 128: lit from x =', min(lit), 'to', max(lit), '; red', im.getpixel((70, 128))[0], 'at x = 70,',
      im.getpixel((185, 128))[0], 'at x = 185')
# Step 3: the input renamed (renamed.frag is triangle.frag with v_color called colour_in): the wire is the location.
run('renamed.png', '--file', 'renamed.frag', '--vert', 'triangle.vert');        same('renamed.png', '03-smooth.png')
# Step 6: the same mismatch with the validation layer off.
run('nowire-off.png', '--file', 'triangle.frag', '--geometry', 'plane', '--no-validation')
same('nowire-off.png', '03-nowire.png')
# Step 7: the coordinate rebuilt from gl_FragCoord (fragcoord.frag), against the lesson's spec.
check('fragcoord.frag')
run('fragcoord.png', '--file', 'fragcoord.frag', '--geometry', 'plane')
print('  fragcoord.png: pixel (60, 150) is', Image.open('fragcoord.png').convert('RGB').getpixel((60, 150)))
# Going deeper: if, ?: and step(), compiled by glslang; the opcodes each one's SPIR-V holds.
for f in ('branch', 'select', 'stepfn'):
    if subprocess.run(['glslangValidator', '-V', f + '.frag', '-o', f + '.spv'], capture_output=True).returncode:
        print(f'  {f}.frag does not compile')
    dis = subprocess.run(['spirv-dis', f + '.spv'], capture_output=True, text=True).stdout
    ops = {'OpSelect' if m.startswith('OpSelect') else 'OpExtInst Step' if m.startswith('OpExtInst') else m
           for m in re.findall(r'OpBranchConditional|OpSelect %|OpExtInst.* Step ', dis)}
    print(f'  {f}.frag: ' + ''.join(o + ' ' for o in sorted(ops)))
print('  ' + subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
# Going deeper: the three give the same answer, 0.5 included (stepeq.frag: green where they agree, red where not).
run('stepeq.png', '--file', 'stepeq.frag')
d = pixels('stepeq.png'); print('  stepeq.png:', d.count((0, 255, 0)), 'green pixels,', d.count((255, 0, 0)), 'red, of', len(d))
# ... and with > in place of >= (stepgt.frag), they differ: step() is 1 at its edge.
run('stepgt.png', '--file', 'stepgt.frag')
d = pixels('stepgt.png'); print('  stepgt.png:', d.count((0, 255, 0)), 'green pixels,', d.count((255, 0, 0)), 'red, of', len(d))
# Which validation layer and which device these runs used, as the Vulkan loader reports them.
info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
layer = re.search(r'^VK_LAYER_KHRONOS_validation .*?(\d+\.\d+\.\d+)\s+version', info, re.M)
device = re.search(r'deviceName\s*=\s*(.*)', info)
print(f"  validation layer: VK_LAYER_KHRONOS_validation {layer.group(1) if layer else 'not found'}; "
      f"device: {device.group(1).strip() if device else 'not found'}")
os.chdir(H)
if len(sys.argv) <= 2: shutil.rmtree(W, ignore_errors=True)
