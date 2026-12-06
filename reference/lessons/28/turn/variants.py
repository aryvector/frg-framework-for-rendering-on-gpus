"""Lesson 28's shader of your own (Step 13): each variant is one mistake made in the answer, shaders/step-13.frag,
alone, run against shader-specs/lesson28.spec and shader-specs/lesson28-6x4.spec (texels-6x4.png). The page names
each one and says what the checks make of it.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool runs
through the course's shadertool.bat, as a learner runs it.
    python3 variants.py COURSE > variants.out"""
import os, re, shutil, subprocess, sys, tempfile
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
from pathlib import Path
from PIL import Image
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
SPEC = C / 'shader-specs' / 'lesson28.spec'
SPEC2 = C / 'shader-specs' / 'lesson28-6x4.spec'
REF = (H.parent / 'shaders' / 'step-13.frag').read_text()
P = '    vec2 p = v_uv * vec2(size) - 0.5;                 // the position in texels, measured from texel centres'
BASE = '    vec2 base = floor(p);                             // the centre up and to the left of it'
I0 = '    ivec2 i0 = clamp(ivec2(base), ivec2(0), size - 1);          // clamp to edge, both texels, both axes'
I1 = '    ivec2 i1 = clamp(ivec2(base) + 1, ivec2(0), size - 1);'
TR = '    vec4 topRight    = texelFetch(u_tex, ivec2(i1.x, i0.y), 0);'
BL = '    vec4 bottomLeft  = texelFetch(u_tex, ivec2(i0.x, i1.y), 0);'
TOP = '    vec4 top    = mix(topLeft, topRight, f.x);        // across, with the x weight'
BOT = '    vec4 bottom = mix(bottomLeft, bottomRight, f.x);'
OUT = '    out_color = mix(top, bottom, f.y);                // then down, with the y weight'
SIZE = '    ivec2 size = textureSize(u_tex, 0);'
V = [
    ('no half texel: p = v_uv * size', [(P, '    vec2 p = v_uv * vec2(size);')]),
    ('int() in place of floor', [(BASE, '    vec2 base = vec2(ivec2(p));')]),
    ('the first texel not clamped', [(I0, '    ivec2 i0 = ivec2(base);')]),
    ('the second texel not clamped', [(I1, '    ivec2 i1 = ivec2(base) + 1;')]),
    ('clamped to size, not size - 1', [(I0, '    ivec2 i0 = clamp(ivec2(base), ivec2(0), size);'),
                                        (I1, '    ivec2 i1 = clamp(ivec2(base) + 1, ivec2(0), size);')]),
    ('the mix down with the x weight', [(OUT, '    out_color = mix(top, bottom, f.x);')]),
    ('every weight from the other axis', [(TOP, '    vec4 top    = mix(topLeft, topRight, f.y);'),
                                          (BOT, '    vec4 bottom = mix(bottomLeft, bottomRight, f.y);'),
                                          (OUT, '    out_color = mix(top, bottom, f.x);')]),
    ('top-right and bottom-left swapped', [(TR, '    vec4 topRight    = texelFetch(u_tex, ivec2(i0.x, i1.y), 0);'),
                                           (BL, '    vec4 bottomLeft  = texelFetch(u_tex, ivec2(i1.x, i0.y), 0);')]),
    ('the weights the wrong way round', [(TOP, '    vec4 top    = mix(topLeft, topRight, 1.0 - f.x);'),
                                         (BOT, '    vec4 bottom = mix(bottomLeft, bottomRight, 1.0 - f.x);'),
                                         (OUT, '    out_color = mix(top, bottom, 1.0 - f.y);')]),
    ('one texel only, no mixes', [(OUT, '    out_color = topLeft;')]),
    ('texture() with the bound sampler', [(OUT, '    out_color = texture(u_tex, v_uv);')]),
    ('a hard-coded 8', [(SIZE, '    ivec2 size = ivec2(8, 8);')]),
    ('repeat in place of clamp', [(I0, '    ivec2 i0 = ivec2(mod(base, vec2(size)));'),
                                  (I1, '    ivec2 i1 = ivec2(mod(base + 1.0, vec2(size)));')]),
    ('size.x and size.y swapped', [(SIZE, '    ivec2 size = textureSize(u_tex, 0).yx;')]),
]
PIX = [(100, 100), (40, 210), (210, 40), (5, 100), (250, 100), (100, 5), (100, 250), (3, 3), (252, 252), (48, 100)]
ANSWER_PNG = H / 'variants' / 'answer.png'
GPU_PNG = H / 'variants' / 'gpu_linear.png'
def run(src, tag, extra=None):
    w = Path(tempfile.mkdtemp(prefix='v28-'))
    name = re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_')
    (w / 'yours.frag').write_text(src)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'yours.frag', '--check', str(SPEC)], cwd=w,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout.splitlines()
    count = next((l.strip() for l in out if 'passing' in l), '? ' + (r.stdout + r.stderr)[-300:])
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    r2 = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'yours.frag', '--check', str(SPEC2)], cwd=w, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    count2 = next((l.strip() for l in r2.stdout.splitlines() if 'passing' in l), '?')
    px2 = Image.open(w / '.frg_check.png').convert('RGB').getpixel((100, 100))
    count = f'{count.split(" passing")[0]} passing;  6x4: {count2.split(" passing")[0]} passing, (100, 100) {px2}'
    if (w / '.frg_check.png').exists(): (w / '.frg_check.png').unlink()
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'yours.frag', '--check', str(SPEC)], cwd=w, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    shutil.copy(w / 'yours.frag', H / 'variants' / f'{name}.frag')
    px, d = {}, None
    if (w / '.frg_check.png').exists():
        shutil.copy(w / '.frg_check.png', H / 'variants' / f'{name}.png')
        im = Image.open(w / '.frg_check.png').convert('RGB').load()
        px = {p: im[p] for p in PIX}
        if GPU_PNG.exists():
            g = Image.open(GPU_PNG).convert('RGB').load()
            diffs = [max(abs(a - b) for a, b in zip(im[x, y], g[x, y])) for x in range(256) for y in range(256)]
            d = (sum(1 for v in diffs if v), max(diffs))
    shutil.rmtree(w)
    return count, failed, px, d
def show(tag, res):
    c, f, p, d = res
    print(f'== {tag}')
    print(f'  {c}')
    for x in f: print(f'  FAILED  {x}')
    print('  pixels: ' + '  '.join(f'({a}, {b}) {v}' for (a, b), v in p.items()))
    if d is not None: print(f'  against the GPU\'s own linear filter: {d[0]} of 65536 pixels differ, by at most {d[1]}')
# The GPU's own linear filter, clamp to edge, for the comparison: texture() with a linear sampler.
w = Path(tempfile.mkdtemp(prefix='v28g-'))
(w / 'g.frag').write_text('#version 450\nlayout(location = 0) in vec2 v_uv;\nlayout(location = 0) out vec4 out_color;\n'
                          'layout(set = 0, binding = 0) uniform sampler2D u_tex;\n'
                          'void main() { out_color = texture(u_tex, v_uv); }\n')
subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'g.frag', '--headless', '--size', '256', '256', '--out', str(GPU_PNG),
                '--texture', str(C / 'shader-specs' / 'texels.png'), '--filter', 'linear', '--no-mips', '--address', 'clamp',
                'clamp'], cwd=w, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
shutil.rmtree(w)
show('the answer', run(REF, 'answer'))
for name, edits in V:
    src = REF
    for a, b in edits:
        assert src.count(a) == 1, (name, a)
        src = src.replace(a, b)
    show(name, run(src, name))

# Two pairs the page compares over the whole picture, and the swapped sizes on a texture that is not square.
def whole(a, b, size=256):
    x_ = Image.open(a).convert('RGB').load(); y_ = Image.open(b).convert('RGB').load()
    d = [max(abs(p - q) for p, q in zip(x_[i, j], y_[i, j])) for i in range(size) for j in range(size)]
    return sum(1 for v in d if v), max(d)
n, m = whole(H / 'variants' / 'every_weight_from_the_other_axis.png', H / 'variants' / 'top_right_and_bottom_left_swapped.png')
print('== every weight from the other axis, against top-right and bottom-left swapped, the whole picture')
print(f'  {n} of 65536 pixels differ, by at most {m}')
rect = H / 'variants' / 'rect16x8.png'
im = Image.new('RGBA', (16, 8))
for i in range(16):
    for j in range(8): im.putpixel((i, j), (8 + 16 * i, 16 + 32 * j, 96, 255))
im.save(rect)
outs = []
for tag in ('answer', 'size_x_and_size_y_swapped'):
    o = H / 'variants' / f'{tag}_16x8.png'
    subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(H / 'variants' / f'{tag}.frag'), '--headless', '--size', '256', '256',
                    '--out', str(o), '--texture', str(rect), '--filter', 'nearest', '--no-mips', '--address', 'clamp', 'clamp'],
                   cwd=H / 'variants', capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    outs.append(o)
n, m = whole(*outs)
print('== the two sizes swapped, on a texture 16 by 8 (texel (i, j) = rgb(8 + 16 i, 16 + 32 j, 96)), against the answer')
print(f'  {n} of 65536 pixels differ, by at most {m}')
