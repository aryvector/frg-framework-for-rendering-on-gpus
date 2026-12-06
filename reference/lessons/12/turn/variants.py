"""Lesson 12's shader of your own: each variant is one mistake made in the answer, shaders/step-9.frag; the lesson's
checks must fail on each one the page names, or the page says it passes. python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys
from pathlib import Path
from PIL import Image, ImageChops
sys.path.insert(0, '/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as the learner runs it; no learner progress is written
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-9.frag').read_text()
T = '    float t = smoothstep(0.35, 0.65, x);'
OUT = '    out_color = vec4(mix(red, blue, t), 1.0);'
V = [
    ('the width written in, 320', [('gl_FragCoord.x / pc.u_resolution.x', 'gl_FragCoord.x / 320.0')]),
    ('divided by 256', [('gl_FragCoord.x / pc.u_resolution.x', 'gl_FragCoord.x / 256.0')]),
    ('divided by the height', [('gl_FragCoord.x / pc.u_resolution.x', 'gl_FragCoord.x / pc.u_resolution.y')]),
    ('the block cut to u_resolution', [('    mat4  u_mvp;\n    vec4  u_camera;\n    vec4  u_light;\n', ''),
                                       ('    vec2  u_mouse;\n    float u_time;\n    int   u_frame;\n', '')]),
    ('60 not divided by 255', [('vec3(1.0, 60.0 / 255.0, 60.0 / 255.0)', 'vec3(1.0, 60.0, 60.0)'),
                               ('vec3(60.0 / 255.0, 60.0 / 255.0, 1.0)', 'vec3(60.0, 60.0, 1.0)')]),
    ('step, a hard edge', [(T, '    float t = step(0.5, x);')]),
    ('step, arguments swapped', [(T, '    float t = step(x, 0.5);')]),
    ('a ternary, a hard edge', [(OUT, '    out_color = vec4(x < 0.5 ? red : blue, 1.0);')]),
    ('an if, a hard edge', [(OUT, '    vec3 c;\n    if (x < 0.5) c = red; else c = blue;\n    out_color = vec4(c, 1.0);')]),
    ('an if that skips the curve', [(T, '    float t = 0.0;\n    if (x > 0.35) t = smoothstep(0.35, 0.65, x);')]),
    ('mix the wrong way round', [(OUT, '    out_color = vec4(mix(blue, red, t), 1.0);')]),
    ('edges swapped', [(T, '    float t = smoothstep(0.65, 0.35, x);')]),
    ('edges swapped, 1.0 minus', [(T, '    float t = 1.0 - smoothstep(0.65, 0.35, x);')]),
    ('a straight ramp', [(T, '    float t = clamp((x - 0.35) / 0.3, 0.0, 1.0);')]),
    ('a narrower band, 0.4 to 0.6', [(T, '    float t = smoothstep(0.4, 0.6, x);')]),
    ('a switch, a hard edge', [(OUT, '    vec3 c = blue;\n    switch (int(x * 2.0)) { case 0: c = red; break; default: c = blue; break; }\n'
                                     '    out_color = vec4(c, 1.0);')]),
]
PIX = [(50, 100), (135, 100), (160, 100), (185, 100), (270, 100)]
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    png = f.with_suffix('.png')
    subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--headless', '--size', '320', '200', '--out', str(png)],
                   cwd=H / 'variants', capture_output=True, text=True, env=ENV)
    img = Image.open(png).convert('RGB'); px = img.load()
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(C / 'shader-specs' / 'lesson12.spec')],
                       cwd=H / 'variants', capture_output=True, text=True, env=ENV)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    return count, failed, {p: px[p] for p in PIX}, img
c, f, p, ref_img = run(REF, 'answer')
print(f'{"the answer":30s} {c}  failing: {f}\n{"":30s} pixels: {p}')
for name, pairs in V:
    src = REF
    for a, b in pairs:
        assert src.count(a) == 1, name
        src = src.replace(a, b)
    c, f, p, img = run(src, name)
    box = ImageChops.difference(ref_img, img).getbbox()
    print(f'{name:30s} {c}  failing: {f}\n{"":30s} pixels: {p}\n{"":30s} against the answer at 320 x 200: '
          + ('no pixel differs' if box is None else f'pixels differ, within {box}'))
