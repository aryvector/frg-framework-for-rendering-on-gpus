"""Lesson 28's measurements, each from a headless shadertool render read back from its PNG.

texels.png (shader-specs/): 8 by 8, texel (i, j) = rgb(16 + 32 i, 16 + 32 j, 96). checks.png (here): 64 by 64, a
checkerboard of 4-texel squares, 230 and 30 grey. The pictures the page shows are written to the course's lessons/images
as 28-*.png.
Run on Windows 11 with the Vulkan SDK 1.4.357 (its validation layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7,
256 bits)`. shadertool runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it holds the filter by hand (BYHAND), and imports the maintainer's tools.
    python3 measure28.py COURSE > make.out"""
import shutil, statistics, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
TEXELS = COURSE / 'shader-specs' / 'texels.png'
CHECKS = HERE / 'checks.png'
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m28-'))

sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written

def st(*args):
    """shadertool.bat with these arguments, run from WORK; the run's result."""
    return subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                          text=True, encoding='utf-8', errors='replace', env=ENV)
HEAD = """#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
"""

def render(src, w, h, tex, *opts, name='m'):
    f = WORK / f'{name}.frag'
    f.write_text(src if src.startswith('#version') else HEAD + src)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', w, h, '--texture', tex, *opts, '--out', out)
    if r.returncode != 0:
        print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB'), out

def diff(a, b):
    d = [max(abs(x - y) for x, y in zip(a.getpixel((i, j)), b.getpixel((i, j))))
         for j in range(a.height) for i in range(a.width)]
    return sum(1 for v in d if v), max(d)

BYHAND = """
vec4 Bilinear(vec2 uv, float shift)
{
    ivec2 size = textureSize(u_tex, 0);
    vec2 p = uv * vec2(size) - shift;
    vec2 base = floor(p);
    vec2 f = p - base;
    ivec2 i0 = clamp(ivec2(base), ivec2(0), size - 1);
    ivec2 i1 = clamp(ivec2(base) + 1, ivec2(0), size - 1);
    vec4 top = mix(texelFetch(u_tex, ivec2(i0.x, i0.y), 0), texelFetch(u_tex, ivec2(i1.x, i0.y), 0), f.x);
    vec4 bottom = mix(texelFetch(u_tex, ivec2(i0.x, i1.y), 0), texelFetch(u_tex, ivec2(i1.x, i1.y), 0), f.x);
    return mix(top, bottom, f.y);
}
"""

print('== texels.png magnified to 256 x 256 (32 pixels a texel), clamp to edge: nearest and linear, red along row 100')
near, p1 = render('void main() { out_color = texture(u_tex, v_uv); }', 256, 256, TEXELS, '--filter', 'nearest', '--no-mips',
                  '--address', 'clamp', 'clamp', name='near')
lin, p2 = render('void main() { out_color = texture(u_tex, v_uv); }', 256, 256, TEXELS, '--filter', 'linear', '--no-mips',
                 '--address', 'clamp', 'clamp', name='lin')
shutil.copy(p1, IMAGES / '28-nearest.png'); shutil.copy(p2, IMAGES / '28-linear.png')
xs = [0, 8, 15, 16, 17, 31, 32, 47, 48, 63, 64, 239, 240, 247, 255]
print('  x        ' + ' '.join(f'{x:4d}' for x in xs))
print('  nearest  ' + ' '.join(f'{near.getpixel((x, 100))[0]:4d}' for x in xs))
print('  linear   ' + ' '.join(f'{lin.getpixel((x, 100))[0]:4d}' for x in xs))

print('== linear by hand (four texelFetch: texels from floor(u - 0.5), weights from its fraction) against the GPU\'s linear filter')
for w in (256, 250, 171):
    gpu, _ = render('void main() { out_color = texture(u_tex, v_uv); }', w, w, TEXELS, '--filter', 'linear', '--no-mips',
                    '--address', 'clamp', 'clamp', name=f'gpu{w}')
    mine, _ = render(BYHAND + 'void main() { out_color = Bilinear(v_uv, 0.5); }', w, w, TEXELS, '--filter', 'nearest',
                     '--no-mips', '--address', 'clamp', 'clamp', name=f'mine{w}')
    n, m = diff(gpu, mine)
    print(f'  {w} x {w}: {n} of {w * w} pixels differ, by at most {m} in a channel')

print('== the same by hand without the half-texel shift (p = uv * size), against the GPU, 256 x 256')
gpu, _ = render('void main() { out_color = texture(u_tex, v_uv); }', 256, 256, TEXELS, '--filter', 'linear', '--no-mips',
                '--address', 'clamp', 'clamp', name='gpu256b')
noshift, p3 = render(BYHAND + 'void main() { out_color = Bilinear(v_uv, 0.0); }', 256, 256, TEXELS, '--filter', 'nearest',
                     '--no-mips', '--address', 'clamp', 'clamp', name='noshift')
shutil.copy(p3, IMAGES / '28-noshift.png')
n, m = diff(gpu, noshift)
print(f'  {n} of 65536 pixels differ, by at most {m}; red along row 100:')
xs = [16, 48, 80, 112]
print('  x          ' + ' '.join(f'{x:4d}' for x in xs))
print('  GPU        ' + ' '.join(f'{gpu.getpixel((x, 100))[0]:4d}' for x in xs))
print('  no shift   ' + ' '.join(f'{noshift.getpixel((x, 100))[0]:4d}' for x in xs))

print('== a floor to the horizon (floor.frag), checks.png, 256 x 256: five samplers. Brightness spread (standard deviation)')
print('   of the rows near the horizon (rows 116 to 123) and of rows near the bottom (rows 224 to 255)')
floor = (HERE / 'floor.frag').read_text()
for name, opts in [('nearest', ['--filter', 'nearest', '--no-mips']), ('linear-nomips', ['--filter', 'linear', '--no-mips']),
                   ('trilinear', ['--filter', 'linear']), ('anisotropy16', ['--filter', 'linear', '--anisotropy', '16']),
                   ('magnearest', ['--mag-filter', 'nearest', '--min-filter', 'linear', '--mip-filter', 'linear'])]:
    im, p = render(floor, 256, 256, CHECKS, *opts, name='floor-' + name)
    shutil.copy(p, IMAGES / f'28-floor-{name}.png')
    def spread(y0, y1):
        v = [sum(im.getpixel((x, y))) / 3 for y in range(y0, y1) for x in range(256)]
        return statistics.pstdev(v)
    print(f'  {name:14s} {" ".join(opts):58s} far {spread(116, 124):6.1f}   near {spread(224, 256):6.1f}')

print('== Step 7\'s five commands, read from the lesson\'s page and typed as it gives them, from a folder laid out as')
print('   the course\'s (lessons/renders/28/floor.frag, shader-specs/checks.png): each floor.png against the picture above')
T = Path(tempfile.mkdtemp(prefix='m28t-'))
(T / 'lessons' / 'renders' / '28').mkdir(parents=True)
shutil.copy(HERE / 'floor.frag', T / 'lessons' / 'renders' / '28' / 'floor.frag')
(T / 'shader-specs').mkdir(); shutil.copy(CHECKS, T / 'shader-specs' / 'checks.png')
PREFIX = ('shadertool.bat --file lessons/renders/28/floor.frag --headless --out floor.png --size 256 256 '
          '--texture shader-specs/checks.png ')
LINES = [l for l in (HERE.parent / 'lesson.md').read_text(encoding='utf-8').splitlines() if l.startswith(PREFIX)]
SAMPLERS = {'--filter nearest --no-mips': 'nearest', '--filter linear --no-mips': 'linear-nomips',
            '--mag-filter nearest --min-filter linear --mip-filter linear': 'magnearest', '--filter linear': 'trilinear',
            '--filter linear --anisotropy 16': 'anisotropy16'}
print(f'  lines on the page: {len(LINES)}')
for line in LINES:
    name = SAMPLERS.get(line[len(PREFIX):], '(no sampler of the rows above)')
    r = subprocess.run(f'cmd /c "{COURSE / "shadertool.bat"}" ' + line.split(' ', 1)[1], cwd=T, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=ENV)
    same = (r.returncode == 0 and name in SAMPLERS.values() and
            list(Image.open(T / 'floor.png').convert('RGB').getdata()) ==
            list(Image.open(IMAGES / f'28-floor-{name}.png').convert('RGB').getdata()))
    print(f'  {name:14s} exit code {r.returncode}; the same picture: {"yes" if same else "no"}')
    (T / 'floor.png').unlink(missing_ok=True)
shutil.rmtree(T)
