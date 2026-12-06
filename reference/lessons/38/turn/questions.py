"""Lesson 38, Step 10's questions: every answer, and the usual slips, worked out here and, for the pixels, read from
shadertool's own pictures of the parts of the answer (shadertool.bat --strict, through stwin.py). F at the pixels is
read twice: as grey, to 1/255, and as two channels, its 255ths in red and the rest of it in green, to 1/65025.
Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 questions.py COURSE > questions.out"""
import math, re, sys
from pathlib import Path
import numpy as np
from PIL import Image
from stwin import st, report
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent; W = H / 'variants'; W.mkdir(exist_ok=True)
REF = (H.parent / 'shaders' / 'step-11.frag').read_text()
F0 = 0.04
def schlick(c, f0=F0, p=5): return f0 + (1 - f0) * (1 - c) ** p

print('Q1 L and V 130 degrees apart: the angle between H and V is half of it')
print(f'   cos 65 = {math.cos(math.radians(65)):.4f}   slips: cos 130 = {math.cos(math.radians(130)):.4f}, '
      f'cos 130 / 2 = {math.cos(math.radians(130)) / 2:.4f}, cos 25 = {math.cos(math.radians(25)):.4f}, cos 0 = 1')
c = math.cos(math.radians(65))
print('Q2 Schlick at 65 degrees')
print(f'   1 - cos = {1 - c:.4f}, its fifth power {(1 - c) ** 5:.4f}, times 0.96 = {0.96 * (1 - c) ** 5:.4f}, plus F0: {schlick(c):.4f}')
print(f'   slips: cos for 1 - cos {schlick(1 - c):.4f}; the power alone {(1 - c) ** 5:.4f}; F0 plus the whole power '
      f'{F0 + (1 - c) ** 5:.4f}; power 4 {schlick(c, p=4):.4f}; F0 {F0:.4f}; Step 2 at 60 and 70: {schlick(0.5):.4f} {schlick(math.cos(math.radians(70))):.4f}')

# the parts of the answer, drawn by shadertool and read at the check pixels
DL = '    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(F * norm * lobe);           // the share F to the lobe, the rest to the diffuse'
OUT = '    out_color = vec4(f * kLight * cosL, 1.0);      // the BRDF times the light arriving'
assert REF.count(DL) == 1 and REF.count(OUT) == 1
PARTS = {'diffuse alone': REF.replace(DL, '    vec3 f = kAlbedo / kPi;'),
         'diffuse times 1 - F': REF.replace(DL, '    vec3 f = (1.0 - F) * kAlbedo / kPi;'),
         'specular alone': REF.replace(DL, '    vec3 f = vec3(F * norm * lobe);'),
         'F as grey': REF.replace(OUT, '    out_color = vec4(vec3(F), 1.0);'),
         'the answer': REF}
FINE = REF.replace(OUT, '    out_color = vec4(floor(F * 255.0) / 255.0, fract(F * 255.0), 0.0, 1.0);')
px = {}
for name, src in list(PARTS.items()) + [('F fine', FINE)]:
    f = W / ('q_' + re.sub(r'[^a-z0-9]+', '_', name) + '.frag'); f.write_text(src)
    png = f.with_suffix('.png')
    r = st(C, '--file', f, '--geometry', 'plane', '--light', '0', '1', '-3', '--headless', '--strict',
           '--size', '256', '256', '--out', png, cwd=W, kind='renders with --strict')
    if r.returncode != 0: print(r.stdout, r.stderr); sys.exit(1)
    px[name] = Image.open(png).convert('RGB').load()
def fine(p): return (px['F fine'][p][0] + px['F fine'][p][1] / 255) / 255
for p in ((126, 117), (142, 117), (84, 117)):
    print(f'   pixel {p}: ' + '  '.join(f'{k} {px[k][p]}' for k in PARTS) + f'  F = {px["F as grey"][p][0] / 255:.3f}'
          f' (grey); {fine(p):.4f} (to 1/65025)')
s, Fg = px['specular alone'][126, 117][0], round(fine((126, 117)), 3)
print('Q3 the glare pixel (126, 117), the lobe with F0 in place of F')
print(f'   specular red {s}, F {Fg:.3f}: {s} x 0.04 / {Fg:.3f} = {s * 0.04 / Fg:.2f}   slips: {s} (F kept), '
      f'{s * Fg / 0.04:.1f} (the ratio upside down)')
d, Fd = px['diffuse alone'][84, 117][0], round(fine((84, 117)), 3)
print('Q4 the diffuse pixel (84, 117), the diffuse times 1 - F')
print(f'   diffuse red {d}, F {Fd:.3f}: {d} x (1 - {Fd:.3f}) = {d * (1 - Fd):.2f}   slips: {d} (whole), {d * Fd:.2f} (times F), '
      f'{d * (1 - Fd) + px["specular alone"][84, 117][0]:.2f} (with the specular, the check\'s red)')

# Q5: white albedo, light square on, s = 8: the sums of Lesson 38, Step 4, split into their parts
n = 1000; S = 8.0; NORM = (S + 8) / (8 * np.pi)
th = (np.arange(n) + 0.5) / n * np.pi / 2; ph = (np.arange(2 * n) + 0.5) / (2 * n) * 2 * np.pi
T, P = np.meshgrid(th, ph, indexing='ij')
V = np.stack([np.sin(T) * np.cos(P), np.sin(T) * np.sin(P), np.cos(T)], -1)
dw = (np.pi / 2 / n) * (2 * np.pi / (2 * n)) * np.sin(T)
L = np.array([0.0, 0.0, 1.0]); Hv = V + L; Hv /= np.linalg.norm(Hv, axis=-1, keepdims=True)
lobe = np.clip(Hv[..., 2], 0, None) ** S; F = schlick(np.clip((Hv * V).sum(-1), 0, 1))
sum_ = lambda f: float((f * np.cos(T) * dw).sum())
spec, dif1f, dif = sum_(F * NORM * lobe), sum_((1 - F) / np.pi), sum_(np.full_like(T, 1 / np.pi))
F8 = lambda c: schlick(c, f0=0.08)
F8v = F8(np.clip((Hv * V).sum(-1), 0, 1))
spec8, dif8 = sum_(F8v * NORM * lobe), sum_((1 - F8v) / np.pi)
print('Q5 white albedo, the light square on, F0 = 0.08: what the model sends back')
print(f'   F over the hemisphere: {F8v.min():.4f} to {F8v.max():.4f}; the lobe times F sends back {spec8:.4f}; the diffuse times 1 - F {dif8:.4f}')
print(f'   by hand: (1 - 0.08) x 1 + 0.086 = {0.92 + 0.086:.3f}; summed: {dif8 + spec8:.4f}   slips: {1 + spec8:.3f} (no 1 - F), '
      f'{0.92:.3f} (the lobe left out), {dif1f + spec:.3f} (F0 = 0.04, Step 4), {1 - 0.08 + 0.043:.3f} (the lobe kept at F0 = 0.04)')
print(f'   F0 = 0.04 for comparison: the lobe {spec:.4f}, the diffuse {dif1f:.4f}, together {dif1f + spec:.4f}')

# the other arithmetic in the worked answers
print('worked: Q1 1 - cos 130 =', round(1 - math.cos(math.radians(130)), 3), '; F there', round(schlick(math.cos(math.radians(130))), 2),
      '; cos 63.5 =', round(math.cos(math.radians(127 / 2)), 3), 'cos 71.5 =', round(math.cos(math.radians(143 / 2)), 3))
print('worked: Q3 95 + 15 =', 95 + 15, '; 62 x 0.165 / 0.04 =', round(62 * 0.165 / 0.04, 1), '; 96 - 56 =', 96 - 56,
      '; Q4 80 + 6 =', 80 + 6, ', 9.9 + 6 =', round(9.9 + 6, 1), ', 90 + 6 =', 90 + 6, ', 86 - 15 =', 86 - 15, ', 96 - 86 =', 96 - 86)
report(C, W / 'q_the_answer.frag', W)
