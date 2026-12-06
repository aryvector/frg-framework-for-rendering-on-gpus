"""Lesson 29: the GPU's own lambda (textureQueryLod(...).y) over the whole floor, for Step 10's table and Step 11's
third question. lambda is written as (lambda + 4) / 12 in 16 bits over two channels.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it.
    python3 lambda_range.py COURSE > lambda_range.out"""
import os, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written
C = Path(sys.argv[1]).resolve()
SRC = '''#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
vec2 FloorUv()
{
    vec2 p = v_uv * 2.0 - 1.0;
    float below = p.y + 0.1;
    float depth = 1.0 / max(below, 0.02);
    return vec2(p.x * depth, depth) * 0.25;
}
void main()
{
    float e = clamp((textureQueryLod(u_tex, FloorUv()).y + 4.0) / 12.0, 0.0, 1.0);
    float hi = floor(e * 255.0);
    out_color = vec4(hi / 255.0, fract(e * 255.0), 0.0, 1.0);
}
'''
w = Path(tempfile.mkdtemp(prefix='l29q-')); (w / 'q.frag').write_text(SRC)
subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'q.frag', '--headless', '--size', '256', '256', '--out', 'q.png',
                '--texture', str(C / 'shader-specs' / 'checks.png'), '--filter', 'linear'], cwd=w, capture_output=True,
               env=ENV)
im = Image.open(w / 'q.png').convert('RGB').load()
lam = lambda x, y: (im[x, y][0] + im[x, y][1] / 255.0) / 255.0 * 12.0 - 4.0
print('== the GPU\'s lambda on the floor (rows 115 to 255); one step of this read-back is', round(12 / 255 / 255, 5))
for y in (115, 116, 117, 118, 119, 120, 121, 122, 124, 126, 140, 200, 255):
    row = [lam(x, y) for x in range(256)]
    print(f'  row {y:3d}: column 128 {lam(128, y):6.2f}   largest in the row {max(row):6.2f}   smallest {min(row):6.2f}')
allv = [(lam(x, y), x, y) for y in range(115, 256) for x in range(256)]
print('  the whole floor: largest %.2f at (%d, %d), smallest %.2f at (%d, %d)' % (max(allv) + min(allv)))
for p in ((128, 240), (248, 158), (232, 144), (52, 134), (36, 156), (16, 146), (8, 146), (128, 126), (64, 140), (128, 140)):
    print(f'  pixel {p}: {lam(*p):.2f}')
