"""Lesson 08's Your turn: each variant is one mistake made in the solution, ball.frag; the ball's checks must fail on
each, with a title that points at the mistake, or the page says it passes. python variants.py COURSE > variants.out
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357, vulkaninfoSDK, glslangValidator) and Mesa
25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318. Each run is shadertool.bat, as typed at a prompt,
in a scratch folder of its own (--check writes .frg_check.png where it runs), with the spec named by its full path in
the course folder. Maintainer only: it imports wintools from frgtools, and it is the answer's own file."""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # variants.out has the same line ends on every system
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
ENV = bat_env({'FRG_NO_RECORD': '1'})
SPEC = C / 'shader-specs' / 'lesson08-ball.spec'


def tool(*args):
    """shadertool.bat with these arguments, in a scratch folder of its own: its standard output."""
    with tempfile.TemporaryDirectory() as d:
        return subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + [str(a) for a in args], cwd=d, capture_output=True,
                              text=True, encoding='utf-8', errors='replace', env=ENV).stdout


# what drew these: the GPU, its driver and the validation layer (runs of spaces made one)
for l in subprocess.run(['vulkaninfoSDK', '--summary'], capture_output=True, text=True, encoding='utf-8',
                        errors='replace').stdout.splitlines():
    if re.search('VK_LAYER_KHRONOS_validation|apiVersion|deviceName|driverInfo', l): print(re.sub(r'\s+', ' ', l.strip()))
REF = (H / 'ball.frag').read_text()
Q = '    int tile = gl_PrimitiveID / 2;'
R = '    int ring = tile / 12;'
S = '    int sector = tile % 12;'
O = '    float odd = float((ring + sector) % 2);'
OUT = '    out_color = vec4(mix(white, red, odd), 1.0);'
V = [   # name, then the lines it changes: (as in the answer, as in the mistake)
    ('no / 2: a tile per triangle', [(Q, '    int tile = gl_PrimitiveID;')]),
    ('the triangle decides: gl_PrimitiveID % 2', [(O, '    float odd = float(gl_PrimitiveID % 2);')]),
    ('the sector alone', [(O, '    float odd = float(sector % 2);')]),
    ('the ring alone', [(O, '    float odd = float(ring % 2);')]),
    ('13 to a ring, as the vertices', [(R, '    int ring = tile / 13;'), (S, '    int sector = tile % 13;')]),
    ('six to a ring: / 6 and % 6', [(R, '    int ring = tile / 6;'), (S, '    int sector = tile % 6;')]),
    ('the ring from the triangle: / 12', [(R, '    int ring = gl_PrimitiveID / 12;')]),
    ('the sector from the triangle: % 12', [(S, '    int sector = gl_PrimitiveID % 12;')]),
    ('floats, with the halves kept', [(Q, '    float tile = float(gl_PrimitiveID) / 2.0;'), (R, '    float ring = floor(tile / 12.0);'),
                                      (S, '    float sector = mod(tile, 12.0);'), (O, '    float odd = mod(ring + sector, 2.0);')]),
    ('an if', [(OUT, '    if (odd > 0.5) out_color = vec4(red, 1.0); else out_color = vec4(white, 1.0);')]),
    ('a ?: with its sides built in place', [(OUT, '    out_color = odd > 0.5 ? vec4(red, 1.0) : vec4(white, 1.0);')]),
    ('a ?: between two plain variables (passes)', [(OUT, '    out_color = vec4(odd > 0.5 ? red : white, 1.0);')]),
    ('the colours swapped', [(OUT, '    out_color = vec4(mix(red, white, odd), 1.0);')]),
]
def run(src, tag, vert=None):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src, newline='\n')
    out = tool('--file', f, '--check', SPEC, *(['--vert', vert] if vert else [])).splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    return count, failed
c, f = run(REF, 'solution')
print(f'{"the solution":40s} {c}  failing: {f}')
for name, changes in V:
    src = REF
    for a, b in changes:
        assert src.count(a) == 1, name
        src = src.replace(a, b)
    c, f = run(src, name)
    print(f'{name:40s} {c}  failing: {f}')

# A correct shader on a GPU that places edges a little differently (REVIEW_C finding 1): shadertool's own mesh vertex
# shader (shadertool --dump-defaults) with the whole picture moved right by a fraction of a pixel.
dump = H / 'variants' / 'defaults'
shutil.rmtree(dump, ignore_errors=True)
tool('--dump-defaults', dump)
base = (dump / 'default_mesh.vert').read_text()
G = '    gl_Position = pc.u_mvp * vec4(in_pos, 1.0);'
assert base.count(G) == 1
for px in ('1/512', '1/256', '1/64', '1/2'):
    a, b = map(float, px.split('/'))
    v = H / 'variants' / f'shift_{px.replace("/", "_")}.vert'
    v.write_text(base.replace(G, G + f'\n    gl_Position.x += {2.0 * a / b / 256.0:.9f} * gl_Position.w;   // {px} of a pixel right'),
                 newline='\n')
    c, f = run(REF, f'solution shifted {px} px', vert=v)
    print(f'{"the solution, moved " + px + " of a pixel":40s} {c}  failing: {f}')

# The numbers the page and the spec quote: the two pixels of the floats mistake, and the answer's picture counted.
from PIL import Image
def render(frag, out):
    tool('--file', frag, '--geometry', 'sphere-low', '--time', '1.9635', '--headless', '--out', out, '--size', '256', '256')
    return Image.open(out).convert('RGB')
a = render(H / 'variants' / 'floats_with_the_halves_kept.frag', H / 'variants' / 'floats.png')
print('floats, with the halves kept: pixel (124, 100) is', a.getpixel((124, 100)), 'and pixel (121, 139) is', a.getpixel((121, 139)))
a = render(H / 'ball.frag', H / 'variants' / 'ball.png')
px = [a.getpixel((x, y)) for y in range(256) for x in range(256)]
mean = lambda ps: sum(sum(p) for p in ps) / 3 / 255 / len(ps)
ball = [p for p in px if p != (0, 0, 0)]
print(f'the solution: {len(ball)} pixels of the ball, {len(ball) / 65536:.4f} of the picture; {ball.count((255, 255, 255))} white '
      f'(255, 255, 255), {ball.count((230, 51, 51))} red (230, 51, 51), {len(ball) - ball.count((255, 255, 255)) - ball.count((230, 51, 51))} other')
print(f'the solution: mean brightness {mean(px):.4f}; left half {mean([px[y * 256 + x] for y in range(256) for x in range(128)]):.4f}; '
      f'right half {mean([px[y * 256 + x] for y in range(256) for x in range(128, 256)]):.4f}')
print('the solution is the picture the page shows, 08-ball.png:', Image.open(C / 'lessons/images/08-ball.png').convert('RGB').tobytes() == a.tobytes())
print(subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
