"""Lesson 07's measured claims that make.py and turn/variants.py do not print.
    python claims.py COURSE > claims.out
  1. Step 1: road.vert without in_normal, and what the validation layer says.
  2. Step 13: noperspective on the fragment shader's v_uv only, and what the validation layer says.
  3. Step 4 and the box after Step 12: fwidth, fwidthFine and fwidthCoarse draw the same pictures on this GPU.
  4. Step 13's answer: the colours it quotes for three mistakes, and the mirror count.
  5. Step 2's command as the page prints it, typed in a copy of the course folder's lessons/renders/07 (shadertool.bat
     itself run from the course), so its relative paths mean what they mean in the course folder.
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357, vulkaninfoSDK) and Mesa 25.2.8's lavapipe,
llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318: "the machine" below prints them. Each render is shadertool.bat, as
typed at a prompt, in a scratch folder (never the course folder: shadertool --check writes .frg_check.png where it runs).
Maintainer only (renders/.noship): sections 3 and 4 read the maintainer's turn/ folder (grid.frag and turn/variants,
which turn/variants.py writes: run it first), and it imports wintools from frgtools. The Linux claims.sh it replaces is
kept in frgtools/pre-style4/renders-linux/07."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # claims.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); R = Path(__file__).resolve().parent
V = R.parent / 'turn' / 'variants'; G = R.parent / 'turn' / 'grid.frag'
D = Path(tempfile.mkdtemp())
ENV = bat_env({'FRG_NO_RECORD': '1', 'MESA_SHADER_CACHE_DISABLE': 'true'})


def clean(text):
    """The tool's output with the scratch and renders folders taken out of its paths, as claims.sh's sed did."""
    for d in (D, R):
        for form in (str(d) + '\\', str(d).replace('\\', '/') + '/'): text = text.replace(form, '')
    return text.replace('\r\n', '\n').rstrip('\n')


def tool(*args, cwd=D):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + [str(a) for a in args], cwd=cwd, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace', env=ENV)
    return clean(r.stdout)


def plane(frag, vert, png, show=True):
    out = tool('--file', frag, '--vert', vert, '--geometry', 'plane', '--headless', '--out', D / png, '--size', 256, 256)
    if show and out: print(out)


def same(a, b): return (D / a).read_bytes() == (D / b).read_bytes()


def edit(src, old, new):
    """The first old in src replaced by new (claims.sh's sed: grid.frag's line has fwidth(g) again in its comment)."""
    text = Path(src).read_text()
    if old not in text: sys.exit(f'{src}: not found: {old}')
    return text.replace(old, new, 1)


print('== the machine')
info = subprocess.run(['vulkaninfoSDK'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout.splitlines()
for key in ('deviceName', 'apiVersion', 'VK_LAYER_KHRONOS_validation'):
    print(next(l for l in info if key in l))
print(f"VK_KHR_shader_quad_control in vulkaninfoSDK: {sum('VK_KHR_shader_quad_control' in l for l in info)} lines")
XML = Path(os.environ['VULKAN_SDK']) / 'share' / 'vulkan' / 'registry' / 'vk.xml'
print(f"VK_KHR_shader_quad_control in {XML}: {sum('VK_KHR_shader_quad_control' in l for l in XML.read_text(encoding='utf-8').splitlines())} lines")

print('\n== 1. road.vert as it is, then without the in_normal line')
plane(R / 'checks.frag', R / 'road.vert', 'road.png')
(D / 'road-nonormal.vert').write_text(''.join(l for l in (R / 'road.vert').read_text().splitlines(True) if 'in_normal' not in l))
plane(R / 'checks.frag', D / 'road-nonormal.vert', 'road-nonormal.png')
if same('road.png', 'road-nonormal.png'): print('the two pictures: identical files')

print('\n== 2. noperspective in checks-np.frag, smooth out in road.vert')
plane(R / 'checks-np.frag', R / 'road.vert', 'np-frag-only.png')
plane(R / 'checks-np.frag', R / 'road-np.vert', 'np-both.png')
if same('np-frag-only.png', 'np-both.png'): print('noperspective on the input only, and on both: identical files')
print('   and the other way round: noperspective out in road-np.vert, smooth in checks.frag')
plane(R / 'checks.frag', R / 'road-np.vert', 'np-vert-only.png')
if same('np-vert-only.png', 'road.png'): print('noperspective on the output only, and on neither: identical files')

print('\n== 3. fwidth, fwidthFine, fwidthCoarse')
for k in ('Fine', 'Coarse'):
    (D / f'disc-{k}.frag').write_text(edit(R / 'disc-fwidth.frag', 'fwidth(d)', f'fwidth{k}(d)'))
    (D / f'grid-{k}.frag').write_text(edit(G, 'fwidth(g)', f'fwidth{k}(g)'))
for s in (64, 256, 1024):
    tool('--file', R / 'disc-fwidth.frag', '--headless', '--out', D / f'd-{s}.png', '--size', s, s)
    for k in ('Fine', 'Coarse'):
        tool('--file', D / f'disc-{k}.frag', '--headless', '--out', D / f'd{k}-{s}.png', '--size', s, s)
        print(f'disc {s} by {s}: fwidth and fwidth{k}', 'identical files' if same(f'd-{s}.png', f'd{k}-{s}.png') else 'DIFFER')
plane(G, R / 'road.vert', 'grid.png', show=False)
for k in ('Fine', 'Coarse'):
    plane(D / f'grid-{k}.frag', R / 'road.vert', f'grid-{k}.png', show=False)
    print(f'grid: fwidth and fwidth{k}', 'identical files' if same('grid.png', f'grid-{k}.png') else 'DIFFER')

print("\n== 4. Step 13's answer: colours and the mirror count")
COARSE = 'fwidth_of_the_distance_coarse_both_at_p0_vulkan_should'
for v in ('fwidth_of_the_distance', COARSE, 'added_not_max'): plane(V / f'{v}.frag', R / 'road.vert', f'{v}.png', show=False)
def px(n, p): return 'rgb' + str(Image.open(D / f'{n}.png').convert('RGB').getpixel(p))
print('the answer:                   (194, 217)', px('grid', (194, 217)), ' (154, 236)', px('grid', (154, 236)), ' (190, 211)', px('grid', (190, 211)), ' (100, 225)', px('grid', (100, 225)))
print('fwidth of the distance:       (194, 217)', px('fwidth_of_the_distance', (194, 217)), ' (154, 236)', px('fwidth_of_the_distance', (154, 236)))
print('the same, coarse at P0:       (194, 217)', px(COARSE, (194, 217)), ' (154, 236)', px(COARSE, (154, 236)))
print('added, not the larger:        (190, 211)', px('added_not_max', (190, 211)))
g = Image.open(D / 'grid.png').convert('RGB'); W, H = g.size
edge, level = {}, []
for y in range(H):
    for x in range(W // 2):
        a, b = g.getpixel((x, y)), g.getpixel((W - 1 - x, y))
        if a == b: continue
        if (0, 0, 0) in (a, b): edge.setdefault(y, []).append((x, a, b))
        else: level.append(max(abs(p - q) for p, q in zip(a, b)))
print('the answer against its mirror image:', sum(len(v) for v in edge.values()) + len(level), 'pixels differ')
print('  floor on one side, black (no floor) on the other:', sum(len(v) for v in edge.values()), 'pixels, in', len(edge), 'rows, rows', min(edge), 'to', max(edge),
      '; most in one row:', max(len(v) for v in edge.values()), '; black on the right in', sum(1 for v in edge.values() for x, a, b in v if b == (0, 0, 0)))
print('  both floor, colours differ:', len(level), 'pixels, by at most', max(level), 'of 255 in a channel')
x, a, b = edge[200][0]
print(f'  row 200: pixel ({x}, 200) is rgb{a} and its mirror image ({W - 1 - x}, 200) is rgb{b}')
page = Image.open(C / 'lessons' / 'images' / '07-grid.png').convert('RGB')
print('the page picture 07-grid.png and this render: pixels', 'identical' if page.tobytes() == g.tobytes() else 'DIFFER')

print("\n== 5. Step 2's command, from the course folder")
M = D / 'course'; (M / 'lessons' / 'renders' / '07').mkdir(parents=True)
for f in ('checks.frag', 'road.vert', 'checks-np.frag', 'road-np.vert'):
    shutil.copy(C / 'lessons' / 'renders' / '07' / f, M / 'lessons' / 'renders' / '07' / f)
for frag, vert, png, n, ref in (('checks.frag', 'road.vert', 'road.png', 1, 'road.png'),
                                ('checks-np.frag', 'road-np.vert', 'road-np.png', 2, 'np-both.png')):
    args = ['--file', f'lessons/renders/07/{frag}', '--vert', f'lessons/renders/07/{vert}', '--geometry', 'plane',
            '--headless', '--out', png, '--size', '256', '256']
    print('$ shadertool.bat ' + ' '.join(args))
    print(tool(*args, cwd=M))
    if (M / png).read_bytes() == (D / ref).read_bytes(): print(f"the same file as section {n}'s {ref}")
shutil.rmtree(D, ignore_errors=True)
