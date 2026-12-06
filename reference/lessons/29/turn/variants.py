"""Lesson 29's shader of your own (Step 12): each variant is one mistake made in the answer, shaders/step-12.frag,
alone, run against shader-specs/lesson29.spec and shader-specs/lesson29-wide.spec (checks-256x4.png). The page
names each one and says what the checks make of it.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it.
    python3 variants.py COURSE > variants.out"""
import os, re, shutil, subprocess, sys, tempfile
os.environ['FRG_NO_RECORD'] = '1'
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
SPEC = C / 'shader-specs' / 'lesson29.spec'
SPEC2 = C / 'shader-specs' / 'lesson29-wide.spec'
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
UVL = '    vec2 uv = FloorUv();'
TEX = '    vec2 texels = uv * vec2(textureSize(u_tex, 0));    // the position in texels of level 0'
DX = '    vec2 dx = dFdx(texels);                            // how far it moves to the next pixel across'
DY = '    vec2 dy = dFdy(texels);                            // and to the next pixel down'
RHO = '    float rho = max(length(dx), length(dy));           // texels per pixel, the larger of the two'
LAM = '    float lambda = log2(rho);                          // the level of detail: 0 at one texel a pixel'
SAMPLE = '    vec4 floorColour = textureLod(u_tex, uv, lambda);'
FLOOR = '    bool isFloor = v_uv.y * 2.0 - 1.0 + 0.1 > 0.0;     // below the horizon'
OUT = '    out_color = isFloor ? floorColour : vec4(0.35, 0.55, 0.85, 1.0);'
V = [
    ('level 0 everywhere', [(SAMPLE, '    vec4 floorColour = textureLod(u_tex, uv, 0.0);')]),
    ('derivatives of uv, not of the texel position', [(TEX, '    vec2 texels = uv;')]),
    ('the smaller of the two lengths', [(RHO, '    float rho = min(length(dx), length(dy));')]),
    ('the larger component, not the length', [(RHO, '    float rho = max(max(abs(dx.x), abs(dx.y)), max(abs(dy.x), abs(dy.y)));')]),
    ('the change down alone', [(RHO, '    float rho = length(dy);')]),
    ('the change across alone', [(RHO, '    float rho = length(dx);')]),
    ('the two lengths added', [(RHO, '    float rho = length(dx) + length(dy);')]),
    ('rho itself, no log2', [(LAM, '    float lambda = rho;')]),
    ('log(rho) / log(2.0) in place of log2', [(LAM, '    float lambda = log(rho) / log(2.0);')]),
    ('a guard: log2(max(rho, 1e-6))', [(LAM, '    float lambda = log2(max(rho, 1e-6));')]),
    ('dFdxFine and dFdyFine', [(DX, '    vec2 dx = dFdxFine(texels);'), (DY, '    vec2 dy = dFdyFine(texels);')]),
    ('texture(), the GPU choosing', [(SAMPLE, '    vec4 floorColour = texture(u_tex, uv);')]),
    ('textureGrad with the derivatives of uv, and no lambda', [(TEX + '\n' + DX + '\n' + DY + '\n' + RHO + '\n' + LAM + '\n' + SAMPLE,
        '    vec4 floorColour = textureGrad(u_tex, uv, dFdx(uv), dFdy(uv));')]),
    ('textureQueryLod for lambda', [(LAM, '    float lambda = textureQueryLod(u_tex, uv).y;')]),
    ('no sky', [(OUT, '    out_color = floorColour;')]),
    ('an if around the sample', [(UVL + '\n' + TEX + '\n' + DX + '\n' + DY + '\n' + RHO + '\n' + LAM + '\n' + SAMPLE + '\n' + FLOOR + '\n' + OUT,
        FLOOR + '\n    if (isFloor)\n    {\n    ' + UVL.strip() + '\n    ' + TEX.strip() + '\n    ' + DX.strip() + '\n    ' + DY.strip() +
        '\n    ' + RHO.strip() + '\n    ' + LAM.strip() + '\n    ' + SAMPLE.strip() + '\n        out_color = floorColour;\n    }\n'
        '    else\n    {\n        out_color = vec4(0.35, 0.55, 0.85, 1.0);\n    }')]),
    ('the horizon in the middle, no + 0.1', [(FLOOR, '    bool isFloor = v_uv.y * 2.0 - 1.0 > 0.0;')]),
]
PIX = [(128, 240), (248, 158), (232, 144), (52, 134), (36, 156), (16, 146), (8, 146), (128, 126), (128, 114)]
ANSWER_PNG = H / 'variants' / 'answer.png'
def run(src, tag):
    w = Path(tempfile.mkdtemp(prefix='v29-'))
    name = re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_')
    (w / 'yours.frag').write_text(src)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'yours.frag', '--check', str(SPEC)], cwd=w,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout.splitlines()
    count = next((l.strip() for l in out if 'passing' in l), '? ' + (r.stdout + r.stderr)[-300:])
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    r2 = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'yours.frag', '--check', str(SPEC2)], cwd=w, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    count2 = next((l.strip() for l in r2.stdout.splitlines() if 'passing' in l), '?')
    px2 = Image.open(w / '.frg_check.png').convert('RGB').getpixel((128, 160))[0] if (w / '.frg_check.png').exists() else None
    count = f'{count.split(" passing")[0]} passing;  wide: {count2.split(" passing")[0]} passing, (128, 160) {px2}'
    if (w / '.frg_check.png').exists(): (w / '.frg_check.png').unlink()
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'yours.frag', '--check', str(SPEC)], cwd=w, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    shutil.copy(w / 'yours.frag', H / 'variants' / f'{name}.frag')
    px, d = {}, None
    if (w / '.frg_check.png').exists():
        shutil.copy(w / '.frg_check.png', H / 'variants' / f'{name}.png')
        im = Image.open(w / '.frg_check.png').convert('RGB').load()
        px = {p: im[p] for p in PIX}
        if ANSWER_PNG.exists():
            a = Image.open(ANSWER_PNG).convert('RGB').load()
            diffs = [max(abs(p - q) for p, q in zip(im[x, y], a[x, y])) for x in range(256) for y in range(256)]
            d = (sum(1 for v in diffs if v), max(diffs))
    shutil.rmtree(w)
    return count, failed, px, d
def show(tag, res):
    c, f, p, d = res
    print(f'== {tag}')
    print(f'  {c}')
    for x in f: print(f'  FAILED  {x}')
    print('  pixels: ' + '  '.join(f'({a}, {b}) {v[0]}' + ('' if v[0] == v[1] == v[2] else f' {v}') for (a, b), v in p.items()))
    if d is not None and tag != 'the answer':
        print(f'  against the answer\'s picture: {d[0]} of 65536 pixels differ, by at most {d[1]}')
if ANSWER_PNG.exists(): ANSWER_PNG.unlink()
show('the answer', run(REF, 'answer'))
for name, edits in V:
    src = REF
    for a, b in edits:
        assert src.count(a) == 1, (name, a)
        src = src.replace(a, b)
    show(name, run(src, name))

# Pairs the page compares over the whole picture.
def whole(a, b):
    x_ = Image.open(H / 'variants' / f'{a}.png').convert('RGB').load(); y_ = Image.open(H / 'variants' / f'{b}.png').convert('RGB').load()
    d = [(j, max(abs(p - q) for p, q in zip(x_[i, j], y_[i, j]))) for i in range(256) for j in range(256)]
    rows = sorted({j for j, v in d if v})
    return sum(1 for _, v in d if v), max(v for _, v in d), (rows[0], rows[-1]) if rows else None
for a, b in (('level_0_everywhere', 'derivatives_of_uv_not_of_the_texel_position'),
             ('the_smaller_of_the_two_lengths', 'the_change_across_alone')):
    n, m, r = whole(a, b)
    print(f'== {a} against {b}, the whole picture')
    print(f'  {n} of 65536 pixels differ, by at most {m}' + (f', in rows {r[0]} to {r[1]}' if r else ''))
