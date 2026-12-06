"""Lesson 13's shader of your own: each variant is one mistake made in the answer, shaders/step-9.frag; the lesson's
checks must fail on each one the page names, or the page says it passes. python3 variants.py COURSE > variants.out"""
import re, subprocess, sys
from pathlib import Path
from PIL import Image, ImageChops
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as the learner runs it; no learner progress is written
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-9.frag').read_text()
LOOP = '    for (int i = 0; i < 8; ++i)'
ADD = '        light += exp(-dot(d, d) * 120.0);'
ANGLE = '        float a = 0.7853982 * float(i);'
CENTRE = '        vec2 d = uv - (vec2(0.5) + 0.35 * vec2(cos(a), sin(a)));'
SUM = '    float light = 0.0;'
OUT = '    out_color = vec4(light * vec3(1.0, 0.8, 0.5), 1.0);'
ARRAY = """    float terms[8];
    for (int i = 0; i < 8; ++i)
    {
        float a = 0.7853982 * float(i);
        vec2 d = uv - (vec2(0.5) + 0.35 * vec2(cos(a), sin(a)));
        terms[i] = exp(-dot(d, d) * 120.0);
    }
    float light = 0.0;
    for (int i = 0; i < 8; ++i)
        light += terms[i];
"""
def body(src):   # the lines from the running sum to the loop's closing brace
    a = src.index(SUM); b = src.index('    }\n', a) + len('    }\n'); return src[a:b]
V = [
    ('the size written in, 200', [('gl_FragCoord.xy / pc.u_resolution;', 'gl_FragCoord.xy / 200.0;')]),
    ('divided by 256', [('gl_FragCoord.xy / pc.u_resolution;', 'gl_FragCoord.xy / 256.0;')]),
    ('the position not divided', [('gl_FragCoord.xy / pc.u_resolution;', 'gl_FragCoord.xy;')]),
    ('max instead of +=', [(ADD, '        light = max(light, exp(-dot(d, d) * 120.0));')]),
    ('= instead of +=', [(ADD, '        light = exp(-dot(d, d) * 120.0);')]),
    ('a loop to i <= 8', [(LOOP, '    for (int i = 0; i <= 8; ++i)')]),
    ('a loop to i < 7', [(LOOP, '    for (int i = 0; i < 7; ++i)')]),
    ('a loop of one pass, i < 1', [(LOOP, '    for (int i = 0; i < 1; ++i)')]),
    ('a loop from i = 1', [(LOOP, '    for (int i = 1; i < 8; ++i)')]),
    ('degrees, not radians', [(ANGLE, '        float a = 45.0 * float(i);')]),
    ('the int not converted', [(ANGLE, '        float a = 0.7853982 * i;')]),
    ('the distance, not its square', [(ADD, '        light += exp(-length(d) * 120.0);')]),
    ('no minus in the exp', [(ADD, '        light += exp(dot(d, d) * 120.0);')]),
    ('the eight terms in an array', [('BODY', ARRAY)]),
]
PIX = [(169, 100), (149, 149), (29, 100), (149, 50), (159, 124), (100, 100)]
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    png = f.with_suffix('.png')
    subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--headless', '--size', '200', '200', '--out', str(png)],
                   cwd=H / 'variants', capture_output=True, text=True, env=ENV)
    img = Image.open(png).convert('RGB'); px = img.load()
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(C / 'shader-specs' / 'lesson13.spec')],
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
        if a == 'BODY': a = body(src)
        assert src.count(a) == 1, name
        src = src.replace(a, b)
    c, f, p, img = run(src, name)
    box = ImageChops.difference(ref_img, img).getbbox()
    print(f'{name:30s} {c}  failing: {f}\n{"":30s} pixels: {p}\n{"":30s} against the answer at 200 x 200: '
          + ('no pixel differs' if box is None else f'pixels differ, within {box}'))
