"""Lesson 34: the numbers the page gives that variants.out and levels.out do not print (22 November review).
Each is read from a headless shadertool render of the answer, shaders/step-12.frag, or of one mistake made in it.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, through the
course's shadertool.bat. Not in your copy: it reads the answer and imports the maintainer's tools.
python3 extra.py COURSE > extra.out"""
import os, subprocess, sys
from pathlib import Path
from PIL import Image
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent; W = H / 'extra'; W.mkdir(exist_ok=True)
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it
RUNS = []   # one entry per shadertool run: True if it said it ran without the validation layer
CUBE = ['--geometry', 'cube', '--time', '1.9635']; PLANE = ['--geometry', 'plane', '--time', '0']
def shot(src, tag, how, *more):
    f = W / (tag + '.frag'); f.write_text(src); png = f.with_suffix('.png')
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--texture', 'shader-specs/height.png', '--headless', '--strict', '--size',
                        '256', '256', '--out', str(png)] + how + list(more), cwd=C, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    if r.returncode != 0: sys.exit(tag + '\n' + r.stdout + r.stderr)
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
    return Image.open(png).convert('RGB')
def edit(*pairs):
    s = REF
    for a, b in pairs:
        assert s.count(a) == 1, a
        s = s.replace(a, b)
    return s
def diff(a, b, over=6):   # the pixels where a and b differ by more than `over` in any channel, with the difference
    out = {}
    for y in range(256):
        for x in range(256):
            d = max(abs(p - q) for p, q in zip(a.getpixel((x, y)), b.getpixel((x, y))))
            if d > over: out[(x, y)] = d
    return out
def range3(im, p):        # the red range of the 3 by 3 pixels around p
    v = [im.getpixel((min(255, max(0, p[0] + i)), min(255, max(0, p[1] + j))))[0] for i in (-1, 0, 1) for j in (-1, 0, 1)]
    return max(v) - min(v)
def bright(im, x0, y0, x1, y1):
    return [sum(im.getpixel((x, y))) / 765 for y in range(y0, y1) for x in range(x0, x1)]
def spread(v):
    m = sum(v) / len(v); return max(0.0, sum(x * x for x in v) / len(v) - m * m) ** 0.5
MAIN = REF.index('void main()'); TAIL = REF[MAIN:]
G = '    vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);'
ALONG = '    vec2 along = Vt.xy / max(Vt.z, 0.05) * kScale;'
SAMPLE = '        seen = textureGrad(u_tex, v_uv + along * height, gx, gy).r;'
def level(src, b): return src.replace(G, G[:-1] + f'; gx *= {2 ** b:.8f}; gy *= {2 ** b:.8f};')

answer = shot(REF, 'answer', CUBE); answer1 = shot(REF, 'answer-onelevel', CUBE, '--no-mips'); answerP = shot(REF, 'answer-plane', PLANE)
faces = shot(REF[:MAIN] + 'void main()\n{\n    out_color = vec4(normalize(v_normal) * 0.5 + 0.5, 1.0);\n}\n', 'faces', CUBE)
top = [(x, y) for y in range(256) for x in range(256) if faces.getpixel((x, y)) == (128, 255, 128)]
rows = sorted(set(y for _, y in top))
print(f'== the top face: {len(top)} pixels, rows {rows[0]} to {rows[-1]}')

noclamp = edit((ALONG, '    vec2 along = Vt.xy / Vt.z * kScale;'))
d = diff(shot(noclamp, 'noclamp', CUBE), answer)
print(f'== no clamp against the answer, with mips: {len(d)} pixels differ by more than 6, by at most {max(d.values())}')
print(f'  on the top face: {sum(p in top for p in d)} of them; their rows: {sorted(set(y for _, y in d))}')
nc1 = shot(noclamp, 'noclamp-onelevel', CUBE, '--no-mips'); d1 = diff(nc1, answer1); d0 = diff(nc1, answer1, 0)
print(f'== no clamp against the answer, on one level (--no-mips): {len(d1)} pixels differ by more than 6; the largest difference anywhere {max(d0.values(), default=0)}')
print(f'  at the {len(d)} pixels above, on one level: largest difference {max(d0.get(p, 0) for p in d)}')
for b in (-0.25, 0.25):
    dl = diff(shot(level(REF, b), f'answer-level{b:+g}', CUBE), answer)
    t = {p: v for p, v in dl.items() if p in top}
    print(f'== the answer with its level moved by {b:+g} against the answer, top face: {len(t)} pixels differ by more than 6, by at most {max(t.values(), default=0)}')

for name, tag, pair in (('> in place of >=', 'greater', ('        if (seen >= height)', '        if (seen > height)')),
                        ('i < kSteps', 'iless', ('    for (int i = 0; i <= kSteps; ++i)', '    for (int i = 0; i < kSteps; ++i)'))):
    d = diff(shot(edit(pair), tag, CUBE), answer)
    r = [range3(answer, p) for p in d]
    print(f'== {name} against the answer: {len(d)} pixels differ by more than 6, by at most {max(d.values())}; the answer\'s own 3 by 3 red range at them: {min(r)} to {max(r)}')

inloop = edit((G, '    float seenFirst = 0.0;'), (SAMPLE, '        vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);\n' + SAMPLE))
print(f'== the derivatives taken in the loop against the answer: pixels that differ at all: cube {len(diff(shot(inloop, "inloop", CUBE), answer, 0))}, plane {len(diff(shot(inloop, "inloop-plane", PLANE), answerP, 0))}')
tex = shot(edit((SAMPLE, '        seen = texture(u_tex, v_uv + along * height).r;')), 'texture', CUBE)
PIX = [(119, 160), (125, 205), (163, 76), (205, 99), (206, 76)]
print('== texture() in the loop against the answer at the five pixels the checks read: largest difference',
      max(max(abs(a - b) for a, b in zip(tex.getpixel(p), answer.getpixel(p))) for p in PIX),
      f'; the wall (134, 78) to (138, 82): {sum(bright(tex, 134, 78, 138, 82)) / 16:.4f} against {sum(bright(answer, 134, 78, 138, 82)) / 16:.4f}')
print('== the five pixels in the answer: red, and the red range of the 3 by 3 pixels around each')
for p in PIX: print(f'  {p}: {answer.getpixel(p)[0]}, range {range3(answer, p)}')

print('== the far top face, region (122, 62) to (134, 74): the spread of its brightness')
print(f'  the answer {spread(bright(answer, 122, 62, 134, 74)):.4f}')
for b in (-1, -0.5, -0.25, 0.25, 0.5, 1):
    print(f'  the answer, level {b:+g}: {spread(bright(shot(level(REF, b), f"answer-level{b:+g}", CUBE), 122, 62, 134, 74)):.4f}')
lod = shot(edit((SAMPLE, '        seen = textureLod(u_tex, v_uv + along * height, 0.0).r;')), 'texturelod', CUBE)
print(f'  textureLod at level 0: {spread(bright(lod, 122, 62, 134, 74)):.4f}; red there: {sorted(set(lod.getpixel((x, y))[0] for y in range(62, 74) for x in range(122, 134)))}')

c3 = shot(edit((ALONG, ALONG.replace('0.05', '0.3'))), 'clamp03-onelevel', CUBE, '--no-mips')
print(f'== one level, region (110, 64) to (146, 71), mean brightness: the answer {sum(bright(answer1, 110, 64, 146, 71)) / 252:.4f}, the clamp at 0.3 {sum(bright(c3, 110, 64, 146, 71)) / 252:.4f}')
vz = shot(REF[:REF.index('    vec2 along')] + '    out_color = vec4(vec3(Vt.z * 10.0), 1.0);\n}\n', 'vtz10', CUBE)
v = [vz.getpixel((x, y))[0] / 2550 for y in range(64, 71) for x in range(110, 146)]
print(f'== Vt.z on that region (drawn times 10, so to 0.0004): {min(v):.4f} to {max(v):.4f}')

nh = shot(edit(('    vec3 B = cross(N, T) * handedness;', '    vec3 B = cross(N, T);')), 'nohand-plane', PLANE)
ff = shot(edit(('    vec3 T = normalize(dpdu - N * dot(N, dpdu));', '    vec3 T = vec3(1.0, 0.0, 0.0);'),
               ('    vec3 B = cross(N, T) * handedness;', '    vec3 B = vec3(0.0, 1.0, 0.0);')), 'frontframe-plane', PLANE)
m3 = shot(edit(('    vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));', '    vec3 Vt = mat3(T, B, N) * V;')), 'mat3-plane', PLANE)
print(f'== the plane: pixel (66, 143) red: the answer {answerP.getpixel((66, 143))[0]}, B without the handedness {nh.getpixel((66, 143))[0]}')
print(f'  pixel (78, 128) red: the answer {answerP.getpixel((78, 128))[0]}, the front face\'s frame written in {ff.getpixel((78, 128))[0]}')
print(f'  V turned by mat3(T, B, N) against the answer: pixels that differ at all: {len(diff(m3, answerP, 0))}')
ref = shot(edit(('const int kSteps = 32;', 'const int kSteps = 512;'), (ALONG, ALONG.replace('0.05', '0.001'))), 'march512-plane', PLANE)
print(f'  the 512-step march (the clamp at 0.001), red: (66, 143) {ref.getpixel((66, 143))[0]}, (78, 128) {ref.getpixel((78, 128))[0]}')
ql = shot(REF[:MAIN] + 'void main()\n{\n    out_color = vec4(vec3((textureQueryLod(u_tex, v_uv).y + 4.0) / 8.0), 1.0);\n}\n', 'querylod', CUBE)
lod = lambda p: ql.getpixel(p)[0] / 255 * 8 - 4
w = [lod((x, y)) for y in range(78, 82) for x in range(134, 138)]
print('== the level of detail lavapipe works out for texture(u_tex, v_uv) (textureQueryLod, drawn to 0.03 of a level)')
print('  ' + ', '.join(f'{p} {lod(p):+.2f}' for p in PIX) + f'; the wall (134, 78) to (138, 82): {min(w):+.2f} to {max(w):+.2f}')
qd = shot(REF[:MAIN] + 'void main()\n{\n    float len = max(length(dFdx(v_uv)), length(dFdy(v_uv))) * 64.0;\n'
          '    out_color = vec4(vec3((textureQueryLod(u_tex, v_uv).y - log2(len)) * 2.0 + 0.5), 1.0);\n}\n', 'querylod-exact', CUBE)
cube = [(x, y) for y in range(256) for x in range(256) if faces.getpixel((x, y)) != (0, 0, 0)]
e = [(qd.getpixel(p)[0] / 255 - 0.5) / 2 for p in cube]
print(f'  textureQueryLod minus log2(64 times the longer of |dFdx(v_uv)| and |dFdy(v_uv)|), over the cube\'s {len(cube)} pixels (drawn to 0.002 of a level): {min(e):+.3f} to {max(e):+.3f}')

print(f'== shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(RUNS)}')
