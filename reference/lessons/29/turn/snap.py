"""Lesson 29, Step 7: why the six checks where two mip levels blend allow 5 and not 3. The answer (shaders/step-12.frag)
is drawn again with what Vulkan allows another GPU to do, emulated in the shader. The two levels either side of lambda
are read with textureLod at whole levels and blended by hand, so that the blend is a float and not this GPU's 8-bit
result: with lambda's fraction as it is or snapped to 4 bits (mipmapPrecisionBits may be 4; down, to the nearest, or
up, since the specification does not say which way), and the 8-bit store rounded to the nearest, up or down (it may
return either neighbour). The first row, nothing snapped, is the hand blend itself, to compare with the answer. The colours at the six pixels of lesson29.spec and at
the one of lesson29-wide.spec are compared with the old centres and tolerance (texture()'s colours on the course's GPU,
within 3) and with the ones the specs have now (within 5).
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it.
    python3 snap.py COURSE > snap.out"""
import os, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
LAM = '    float lambda = log2(rho);                          // the level of detail: 0 at one texel a pixel'
SAMPLE = '    vec4 floorColour = textureLod(u_tex, uv, lambda);'
OUT = '    out_color = isFloor ? floorColour : vec4(0.35, 0.55, 0.85, 1.0);'
assert LAM in REF and OUT in REF and SAMPLE in REF
# The blend by hand: the level clamped into the chain of seven, its whole part and the next level, mixed by the fraction.
HAND = ('    float d = clamp(lambda, 0.0, 6.0);\n    float hi = floor(d);\n    float f = d - hi;\n    f = SNAP;\n'
        '    vec4 floorColour = mix(textureLod(u_tex, uv, hi), textureLod(u_tex, uv, min(hi + 1.0, 6.0)), f);')
SNAP = {'not snapped': 'f', 'to 4 bits, down': 'floor(f * 16.0) / 16.0',
        'to 4 bits, nearest': 'floor(f * 16.0 + 0.5) / 16.0', 'to 4 bits, up': 'ceil(f * 16.0) / 16.0'}
# 0.001 keeps a colour that is already a whole 8-bit step where it is.
STORE = {'nearest': '', 'up': 'ceil(floorColour * 255.0 - 0.001) / 255.0',
         'down': 'floor(floorColour * 255.0 + 0.001) / 255.0'}
PIX = [(248, 158), (232, 144), (52, 134), (36, 156), (16, 146), (8, 146)]
OLD = [196, 58, 158, 53, 56, 203]; NEW = [197, 60, 157, 55, 57, 202]      # centres: before 12 November (tol 3), and now (tol 5)
WIDE = (128, 160); OLDW, NEWW = 215, 216
def draw(src, texture):
    w = Path(tempfile.mkdtemp(prefix='l29s-')); (w / 's.frag').write_text(src)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 's.frag', '--headless', '--size', '256', '256', '--out', 's.png',
                        '--texture', str(C / 'shader-specs' / texture), '--filter', 'linear'], cwd=w, capture_output=True,
                       text=True, env=ENV)
    if r.returncode != 0: print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(w / 's.png').convert('RGB').load()
print('== the answer with its two levels blended by hand, lambda\'s fraction snapped and the store rounded, as Vulkan allows')
print('   another GPU (validation layer 1.4.357, lavapipe: llvmpipe, Vulkan 1.4.318); grey at the six pixels of')
print('   lesson29.spec where two levels blend, and at (128, 160) of lesson29-wide.spec')
print('   ' + ' ' * 46 + '  '.join(f'{str(p):>10}' for p in PIX) + '   wide   past 3 of old   past 5 of new')
print('   ' + f'{"old centres (texture() here), within 3":46}' + '  '.join(f'{v:10d}' for v in OLD) + f'   {OLDW:4d}')
print('   ' + f'{"centres now, within 5":46}' + '  '.join(f'{v:10d}' for v in NEW) + f'   {NEWW:4d}')
worst_old = worst_new = 0
for sn, se in SNAP.items():
    for tn, te in STORE.items():
        src = REF.replace(SAMPLE, HAND.replace('SNAP', se))
        if te: src = src.replace(OUT, f'    floorColour = {te};\n' + OUT)
        a = draw(src, 'checks.png'); b = draw(src, 'checks-256x4.png')
        v = [a[p][0] for p in PIX]; wv = b[WIDE][0]
        po = sum(1 for x, c in zip(v + [wv], OLD + [OLDW]) if abs(x - c) > 3)
        pn = sum(1 for x, c in zip(v + [wv], NEW + [NEWW]) if abs(x - c) > 5)
        worst_old = max(worst_old, max(abs(x - c) for x, c in zip(v + [wv], OLD + [OLDW])))
        worst_new = max(worst_new, max(abs(x - c) for x, c in zip(v + [wv], NEW + [NEWW])))
        print('   ' + f'{"fraction " + sn + "; store " + tn:46}' + '  '.join(f'{x:10d}' for x in v) + f'   {wv:4d}   {po:13d}   {pn:13d}')
print(f'   furthest from an old centre: {worst_old}; furthest from a centre now: {worst_new}')
