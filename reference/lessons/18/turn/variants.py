"""Lesson 18's shader of your own: each variant is one mistake made in the answer, shaders/step-9.frag; the lesson's
checks must fail on each one the page names, and the page says which pass. python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as the learner runs it; no learner progress is written
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-9.frag').read_text()
COL = '    vec3 colour = (gl_ViewportIndex == 0) ? vec3(1.0, 0.5, 0.0) : vec3(0.0, 0.5, 1.0);'
VP = '    vec2 viewport = vec2(pc.u_resolution.x * 0.5, pc.u_resolution.y);'
DISC = '    if (length(pixel - 0.5 * viewport) < 40.0)'
V = [
    ('colour chosen by gl_FragCoord.x', COL,
     '    vec3 colour = (gl_FragCoord.x < 0.5 * pc.u_resolution.x) ? vec3(1.0, 0.5, 0.0) : vec3(0.0, 0.5, 1.0);'),
    ('the two colours swapped', '(gl_ViewportIndex == 0)', '(gl_ViewportIndex == 1)'),
    ('disc placed in framebuffer pixels', DISC, '    if (length(gl_FragCoord.xy - 0.5 * pc.u_resolution) < 40.0)'),
    ('radius 0.25 in v_uv units', DISC, '    if (length(v_uv - 0.5) < 0.25)'),
    ('a square, max of the two axes', DISC,
     '    if (max(abs(pixel.x - 0.5 * viewport.x), abs(pixel.y - 0.5 * viewport.y)) < 40.0)'),
    ('the whole framebuffer as the size', VP, '    vec2 viewport = pc.u_resolution;'),
    ('the size written in, 160 by 200', VP, '    vec2 viewport = vec2(160.0, 200.0);'),
    ('the centre in v_uv units', DISC, '    if (length(pixel - 0.5) < 40.0)'),
    ('squared distance against 40', DISC,
     '    if (dot(pixel - 0.5 * viewport, pixel - 0.5 * viewport) < 40.0)'),
]
PIX = [(80, 100), (240, 100), (150, 100), (119, 100), (120, 100), (80, 139), (80, 145), (110, 130)]
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    w = Path(tempfile.mkdtemp(prefix='frg18-'))           # its own folder: the check writes .frg_check.png there
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(C / 'shader-specs/lesson18.spec')],
                       cwd=w, capture_output=True, text=True, env=ENV)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    if (w / '.frg_check.png').exists(): (w / '.frg_check.png').rename(w / 'main.png')
    r2 = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(C / 'shader-specs/lesson18-size.spec')],
                        cwd=w, capture_output=True, text=True, env=ENV)
    o2 = r2.stdout.splitlines()
    count += '  lesson18-size.spec: ' + next((l.strip().split('passing.')[0] + 'passing.' for l in o2 if 'passing' in l), '?')
    failed += ['size: ' + l.strip()[6:].strip() for l in o2 if l.strip().startswith('FAIL')]
    (w / '.frg_check.png').rename(w / 'size.png') if (w / '.frg_check.png').exists() else None
    png = w / 'main.png'
    if (w / 'size.png').exists(): (w / 'size.png').unlink()
    px = {}
    if png.exists():
        im = Image.open(png).convert('RGB'); im.save(f.with_suffix('.png')); p = im.load()
        px = {q: p[q] for q in PIX}
        png.unlink()
    w.rmdir()
    return count, failed, px
w = Path(tempfile.mkdtemp(prefix='frg18-'))
subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(H / 'probe.frag'), '--viewports', '2', '--headless', '--size', '320',
                '200', '--out', str(w / 'probe.png')], cwd=w, capture_output=True, text=True, env=ENV)
q = Image.open(w / 'probe.png').convert('RGB').load()
for xy in [(200, 100), (250, 100), (80, 100), (240, 100)]:
    print(f'probe.frag at {xy}: v_uv.x {q[xy][0]} of 255 = {q[xy][0] / 255:.4f}; corner {q[xy][1]} of 255 = {q[xy][1] / 255 * 320:.1f} pixels')
(w / 'probe.png').unlink(); w.rmdir()
c, f, p = run(REF, 'answer')
print(f'{"the answer":36s} {c}  failing: {f}\n{"":36s} pixels: {p}')
for name, a, b in V:
    assert REF.count(a) == 1, name
    c, f, p = run(REF.replace(a, b), name)
    print(f'{name:36s} {c}  failing: {f}\n{"":36s} pixels: {p}')

# The page's starting declarations (the first code block of its @practice), with the answer's main: they must pass too.
md = (H.parent / 'lesson.md').read_text()
given = md[md.index('\n@practice\n'):].split('```\n')[1]
body = REF[REF.index('void main()'):]
extra = ''.join(l + '\n' for l in REF.splitlines() if l.startswith('#extension'))
src = given.replace('#version 450\n', '#version 450\n' + extra, 1) + '\n' + body
c, f, *_ = run(src, 'the given declarations with the answer main')
print(f'{"the given declarations, answer main":36s} {c}  failing: {f}')

# How big the disc of "the size written in" is at 480 by 200 (the answer's bullet and lesson18-size.spec's why say so).
w = Path(tempfile.mkdtemp(prefix='frg18-'))
subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(H / 'variants' / 'the_size_written_in_160_by_200.frag'), '--viewports', '2',
                '--headless', '--size', '480', '200', '--out', str(w / 'wide.png')], cwd=w, capture_output=True, text=True, env=ENV)
q = Image.open(w / 'wide.png').convert('RGB').load()
xs = [x for x in range(240) if q[x, 100] == (255, 255, 255)]; ys = [y for y in range(200) if q[120, y] == (255, 255, 255)]
print(f'the size written in, at 480 by 200: white on row 100 from x {xs[0]} to {xs[-1]} ({len(xs)} pixels), on column 120 from y {ys[0]} to {ys[-1]} ({len(ys)} pixels)')
(w / 'wide.png').unlink(); w.rmdir()
