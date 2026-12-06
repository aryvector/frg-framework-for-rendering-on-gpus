"""Lesson 28, Step 5: what the one level between the GPU's linear filter and the filter by hand is made of.
Every run binds a linear sampler with clamp to edge; texelFetch does not go through the sampler, so one shader can hold
both the GPU's filter (texture()) and the filter by hand, and compare the two values before either is stored in 8 bits.
Run on Windows 11 with the Vulkan SDK 1.4.357 (its validation layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7,
256 bits)`. shadertool runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it holds the filter by hand, and imports the maintainer's tools.
    python3 precision.py COURSE > precision.out"""
import subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
C = COURSE = Path(sys.argv[1]).resolve(); TEX = C / 'shader-specs' / 'texels.png'
W = WORK = Path(tempfile.mkdtemp(prefix='p28-'))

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
vec4 ByHand(vec2 uv)
{
    ivec2 size = textureSize(u_tex, 0);
    vec2 p = uv * vec2(size) - 0.5;
    vec2 base = floor(p);
    vec2 f = p - base;
    ivec2 i0 = clamp(ivec2(base), ivec2(0), size - 1);
    ivec2 i1 = clamp(ivec2(base) + 1, ivec2(0), size - 1);
    vec4 top = mix(texelFetch(u_tex, ivec2(i0.x, i0.y), 0), texelFetch(u_tex, ivec2(i1.x, i0.y), 0), f.x);
    vec4 bottom = mix(texelFetch(u_tex, ivec2(i0.x, i1.y), 0), texelFetch(u_tex, ivec2(i1.x, i1.y), 0), f.x);
    return mix(top, bottom, f.y);
}
"""
def render(body, w, name):
    f = W / f'{name}.frag'; f.write_text(HEAD + body); o = W / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', w, w, '--texture', TEX, '--filter', 'linear', '--no-mips',
           '--address', 'clamp', 'clamp', '--out', o)
    if r.returncode != 0: print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(o).convert('RGB')

from collections import Counter
print('== is the GPU\'s filtered value a whole level before it is stored? Its distance from the nearest whole level')
for w in (256, 250, 171):
    im = render('void main() { float g = texture(u_tex, v_uv).r * 255.0; out_color = vec4(clamp(abs(g - round(g)) * 2.0, 0.0, 1.0), 0.0, 0.0, 1.0); }', w, f'i{w}')
    v = [im.getpixel((x, y))[0] for y in range(w) for x in range(w)]
    im2 = render('void main() { float g = ByHand(v_uv).r * 255.0; out_color = vec4(clamp(abs(g - round(g)) * 2.0, 0.0, 1.0), 0.0, 0.0, 1.0); }', w, f'j{w}')
    v2 = [im2.getpixel((x, y))[0] for y in range(w) for x in range(w)]
    print(f'  {w} x {w}: GPU largest {max(v) / 510:.3f} of a level ({sum(1 for a in v if a)} pixels above 0.002); by hand largest {max(v2) / 510:.3f} ({sum(1 for a in v2 if a)} pixels above 0.002)')
print('== the GPU\'s value less the value by hand, before either is stored: the largest difference in red, in levels')
for w in (256, 250, 171):
    im = render('void main() { float d = abs(texture(u_tex, v_uv).r - ByHand(v_uv).r) * 255.0; out_color = vec4(clamp(d, 0.0, 1.0), 0.0, 0.0, 1.0); }', w, f'd{w}')
    v = [im.getpixel((x, y))[0] for y in range(w) for x in range(w)]
    print(f'  {w} x {w}: largest {max(v) / 255:.3f} of a level')
print('== 256 x 256, red in columns 16 to 239 (exact value x + 0.5): the value by hand before it is stored, against what is stored')
cls = render('void main() { float a = fract(ByHand(v_uv).r * 255.0); out_color = vec4(a < 0.5 ? 0.0 : (a == 0.5 ? 0.5 : 1.0), 0.0, 0.0, 1.0); }', 256, 'cls')
mine = render('void main() { out_color = ByHand(v_uv); }', 256, 'mine')
gpu = render('void main() { out_color = texture(u_tex, v_uv); }', 256, 'gpu')
n = Counter()
for y in range(256):
    for x in range(16, 240):
        c = cls.getpixel((x, y))[0]; c = 'below the half' if c < 64 else 'exactly the half' if c < 192 else 'above the half'
        m = mine.getpixel((x, y))[0]; g = gpu.getpixel((x, y))[0]
        n[(c, 'x even' if x % 2 == 0 else 'x odd', f'by hand stored x{m - x:+d}', f'GPU stored x{g - x:+d}')] += 1
for k in sorted(n): print('  ' + ', '.join(k) + f': {n[k]}')
print('  red differs at', sum(v for k, v in n.items() if k[2][-2:] != k[3][-2:]), 'of', sum(n.values()))
