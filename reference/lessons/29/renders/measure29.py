"""Lesson 29's measurements, each from a headless shadertool render read back from its PNG.

checks.png: 64 by 64, a checkerboard of 4-texel squares, 230 and 30 grey (Lesson 28). shadertool builds the texture's
mip chain itself, each level blitted from the one before with a linear filter. floor.glsl: Lesson 28's floor as a
function. Pictures the page shows go to the course's lessons/images as 29-*.png.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it.
Not in your copy: it holds the answer's lambda and textureLod lines, and imports the maintainer's tools.
    python3 measure29.py COURSE > make.out"""
import json, math, os, re, shutil, statistics, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
CHECKS = HERE / 'checks.png'
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m29-'))
HEAD = """#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
""" + (HERE / 'floor.glsl').read_text()
SKY = 'vec4(0.35, 0.55, 0.85, 1.0)'

def render(body, w, h, *opts, name='m', tex=CHECKS, extra=None):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), '--file', str(f), '--headless', '--strict', '--size',
                        str(w), str(h), '--texture', str(tex), *map(str, opts), '--out', str(out)], cwd=WORK,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
    LAST[:] = [r.stdout + r.stderr]
    if r.returncode != 0:
        print(r.stdout, r.stderr); sys.exit(1)
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
    return Image.open(out).convert('RGB'), out
RUNS = []   # one entry per render: True if shadertool said it ran without the validation layer
LAST = ['']   # the last render's output

print('== the mip chain shadertool built for checks.png: each level, read with textureLod at an integer level')
print('   (nearest within the level), along the first row of the level; levels have 64, 32, ... 1 texels a side')
for level in range(7):
    side = 64 >> level
    n = min(side, 16)
    body = (f'void main() {{ float x = floor(gl_FragCoord.x); vec2 uv = vec2((x + 0.5) / {side}.0, 0.5 / {side}.0);'
            f' out_color = textureLod(u_tex, uv, {level}.0); }}')
    im, _ = render(body, n, 1, '--filter', 'nearest', name=f'level{level}')
    print(f'  level {level} ({side:2d} x {side:2d}): ' + ' '.join(f'{im.getpixel((x, 0))[0]:3d}' for x in range(n)))

print('== lambda on the floor: the GPU\'s (textureQueryLod) against the specification\'s, worked out with the length of')
print('   each change of the texel position, and with its larger component in place of its length; 256 x 256, rows 124 to 255')
body = """
void main()
{
    vec2 uv = FloorUv();
    vec2 size = vec2(textureSize(u_tex, 0));
    vec2 dx = dFdx(uv * size), dy = dFdy(uv * size);
    float byLength = log2(max(length(dx), length(dy)));
    float byMax = log2(max(max(abs(dx.x), abs(dx.y)), max(abs(dy.x), abs(dy.y))));
    float gpu = textureQueryLod(u_tex, uv).y;
    out_color = vec4(0.5 + (gpu - byLength) * 8.0, 0.5 + (gpu - byMax) * 0.5, gpu / 16.0 + 0.5, 1.0);
}
"""
im, _ = render(body, 256, 256, name='lambda')
dl, dm, lam = [], [], []
for y in range(124, 256):
    for x in range(256):
        r, g, b = im.getpixel((x, y))
        dl.append(abs((r / 255 - 0.5) / 8)); dm.append(abs((g / 255 - 0.5) / 0.5)); lam.append((b / 255 - 0.5) * 16)
print(f'  GPU lambda from {min(lam):.2f} (at the bottom) to {max(lam):.2f} (at row 124)')
print(f'  GPU - by length: at most {max(dl):.3f} (one step of this read-back is {1 / 255 / 8:.4f})')
print(f'  GPU - by max:    at most {max(dm):.2f}')

print('== the floor drawn with textureLod and that lambda, against texture() with the GPU\'s own, 256 x 256')
mine, _ = render("""
void main()
{
    vec2 uv = FloorUv();
    vec2 size = vec2(textureSize(u_tex, 0));
    vec2 dx = dFdx(uv * size), dy = dFdy(uv * size);
    float lambda = log2(max(length(dx), length(dy)));
    vec4 floorColour = textureLod(u_tex, uv, lambda);
    out_color = (v_uv.y * 2.0 - 1.0 + 0.1) > 0.0 ? floorColour : """ + SKY + """;
}
""", 256, 256, name='mine')
gpu, p = render('void main() { vec4 c = texture(u_tex, FloorUv()); out_color = (v_uv.y * 2.0 - 1.0 + 0.1) > 0.0 ? c : '
                + SKY + '; }', 256, 256, name='gpu')
d = [max(abs(a - b) for a, b in zip(mine.getpixel((x, y)), gpu.getpixel((x, y)))) for y in range(256) for x in range(256)]
rows = sorted({i // 256 for i, v in enumerate(d) if v})
print(f'  {sum(1 for v in d if v)} of 65536 pixels differ, by at most {max(d)} in a channel, all in rows {rows[0]} to {rows[-1]}')

print('== the same floor with mipmap mode nearest (one level a pixel) and linear (two levels blended), and with a bias of')
lam, _ = render('void main() { out_color = vec4(textureQueryLod(u_tex, FloorUv()).y / 16.0 + 0.5, 0.0, 0.0, 1.0); }', 256, 256, name='lamb')
def lam_range(y0, y1):
    v = [(lam.getpixel((x, y))[0] / 255 - 0.5) * 16 for y in range(y0, y1) for x in range(256)]
    return f'{min(v):.1f} to {max(v):.1f}'
print(f'   -1 and +1 given to texture(); brightness spread of rows 130 to 137 (lambda {lam_range(130, 138)}) and of rows 142 to 154'
      f' (lambda {lam_range(142, 155)})')
for name, opts, bias in [('mip-nearest', ['--mip-filter', 'nearest'], 0), ('mip-linear', [], 0),
                         ('bias-minus1', [], -1), ('bias-plus1', [], 1)]:
    b = f', {bias}.0' if bias else ''
    im, p = render('void main() { vec4 c = texture(u_tex, FloorUv()' + b + '); out_color = (v_uv.y * 2.0 - 1.0 + 0.1) > 0.0 ? c : '
                   + SKY + '; }', 256, 256, *opts, name=name)
    shutil.copy(p, IMAGES / f'29-floor-{name}.png')
    def spread(y0, y1):
        return statistics.pstdev([sum(im.getpixel((x, y))) / 3 for y in range(y0, y1) for x in range(256)])
    print(f'  {name:12s} rows 130-137 {spread(130, 138):6.1f}   rows 142-154 {spread(142, 155):6.1f}')

print('== which mip level each pixel reads (textureQueryLod(...).x, the level accessed), as a colour per level:')
body = """
void main()
{
    float level = textureQueryLod(u_tex, FloorUv()).x;
    vec3 colours[7] = vec3[7](vec3(0.85, 0.25, 0.25), vec3(0.95, 0.6, 0.2), vec3(0.95, 0.9, 0.3), vec3(0.4, 0.8, 0.4),
                              vec3(0.3, 0.6, 0.9), vec3(0.5, 0.4, 0.85), vec3(0.6, 0.6, 0.6));
    int k = int(floor(level));
    vec3 c = mix(colours[clamp(k, 0, 6)], colours[clamp(k + 1, 0, 6)], fract(level));
    out_color = (v_uv.y * 2.0 - 1.0 + 0.1) > 0.0 ? vec4(c, 1.0) : """ + SKY + """;
}
"""
im, p = render(body, 256, 256, name='levels')
shutil.copy(p, IMAGES / '29-floor-levels.png')
lv, _ = render('void main() { out_color = vec4(textureQueryLod(u_tex, FloorUv()).x / 8.0, 0.0, 0.0, 1.0); }', 256, 256, name='lv')
rows = (250, 200, 170, 160, 150, 140, 132, 126, 120, 116)
print('  at column 128, row:   ' + ' '.join(f'{y:5d}' for y in rows))
print('  level:                ' + ' '.join(f'{lv.getpixel((128, y))[0] / 255 * 8:5.2f}' for y in rows))

print('== on the floor (every pixel where isFloor is true: rows 115 to 255), where the change across is the larger')
im, _ = render("""
void main()
{
    vec2 t = FloorUv() * vec2(textureSize(u_tex, 0));
    float a = length(dFdx(t)), b = length(dFdy(t));
    bool isFloor = v_uv.y * 2.0 - 1.0 + 0.1 > 0.0;
    out_color = vec4(isFloor ? 1.0 : 0.0, a > b ? 1.0 : 0.0, b == 0.0 ? 1.0 : 0.0, 1.0);
}
""", 256, 256, name='across')
floor_px = [(x, y) for y in range(256) for x in range(256) if im.getpixel((x, y))[0] > 128]
larger = [(x, y) for (x, y) in floor_px if im.getpixel((x, y))[1] > 128]
flat = [(x, y) for (x, y) in larger if im.getpixel((x, y))[2] > 128]
rest = [(x, y) for (x, y) in larger if im.getpixel((x, y))[2] <= 128]
print(f'  floor pixels: {len(floor_px)}, rows {min(y for _, y in floor_px)} to {max(y for _, y in floor_px)}')
print(f'  the change across larger: {len(larger)}; of those, {len(flat)} where the change down is 0 (rows '
      f'{min(y for _, y in flat)} to {max(y for _, y in flat)}, where FloorUv holds the distance), and {len(rest)} in rows '
      f'{min(y for _, y in rest)} to {max(y for _, y in rest)}')

# which validation layer the runs above had (the library the loader loaded for one more --strict render, and its
# manifest), and whether shadertool loaded it in every run: it prints "validation layers not installed; continuing
# without" when it cannot
print('== the validation layer of the runs above')
render('void main() { out_color = texture(u_tex, v_uv); }', 2, 2, name='layer', extra={'VK_LOADER_DEBUG': 'layer'})
RUNS.pop()   # this render only names the layer; the count below is of the renders that measured
lib = next((l.split('Loading layer library ')[1].strip() for l in LAST[0].splitlines()
            if 'Loading layer library' in l and 'khronos_validation' in l), None)
if lib:
    man = Path(re.sub(r'\.dll$', '.json', lib.replace('\\.\\', '\\')))
    if sys.platform != 'win32': man = Path('/usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json')   # Linux's loader gives the library's name alone
    layer = json.loads(man.read_text())['layer']
    where = "the Vulkan SDK's" if 'VulkanSDK' in man.parts else str(man.parent)   # the folder the loader found it in
    print(f"  {layer['name']} {layer['api_version']}, {man.name} ({where})")
else:
    print('  the loader loaded no validation layer')
print(f'  renders: {len(RUNS)}, of which shadertool ran without the validation layer: {sum(RUNS)}; all with --strict')
