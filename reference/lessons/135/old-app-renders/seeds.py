"""Lesson 135: the reference app's shader with seven seeds of the random state and three seeds that leave pixel (0, 0)'s
    state at 0. It needs the maintainer's files: a scratch course with the reference engine, as run_reference_apps.sh
    builds it, with the reference app (/tmp/bundle/reference_apps/lesson135) in apps/lesson135, already built there by
    ./RunApps.sh 135. The built app is run directly, one frame a case (it loads its shader when it runs), and each frame
    is checked as RunApps' stage 5 checks it: shadertool --check-image with the lesson's expected.spec, given as SPEC.
    For each: the checks, pixel (0, 0), and the least and most red byte of the uniform half's 16,384 pixels.
    python3 seeds.py SCRATCH_COURSE SPEC > seeds.out"""
import re, subprocess, sys
from pathlib import Path
from PIL import Image
W = Path(sys.argv[1]); SPEC = Path(sys.argv[2]).resolve(); APP = W / 'apps' / 'lesson135'
S = 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);'
cases = [("the reference app's seed", S),
         ('seed: Hash of the index plus 1', 'uint state = Hash(uint(px.y) * 256u + uint(px.x) + 1u);'),
         ('seed: Hash of x * 1973 ^ y * 9277 ^ 0x2545F491', 'uint state = Hash(uint(px.x) * 1973u ^ uint(px.y) * 9277u ^ 0x2545F491u);'),
         ('seed: Hash of x + 7919 y + 12345', 'uint state = Hash(uint(px.x) + uint(px.y) * 7919u + 12345u);'),
         ('seed: Hash of (Hash of x) ^ y, then ^ 1', 'uint state = Hash(Hash(uint(px.x)) ^ uint(px.y)) ^ 1u;'),
         ('seed: x * 747796405 + y * 2891336453 + 1', 'uint state = uint(px.x) * 747796405u + uint(px.y) * 2891336453u + 1u;'),
         ('seed: Hash of the index * 2654435761 + 7', 'uint state = Hash((uint(px.y) * 256u + uint(px.x)) * 2654435761u + 7u);'),
         ('mistake: the seed without its constant', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u);'),
         ('mistake: Hash of the pixel index', 'uint state = Hash(uint(px.y) * 256u + uint(px.x));'),
         ('mistake: the pixel index itself', 'uint state = uint(px.y) * 256u + uint(px.x);')]
orig = (APP / 'shader.comp').read_text()
assert orig.count(S) == 1
try:
    print(f'{"case":48s} checks   (0, 0)            the uniform half\'s red bytes')
    for name, seed in cases:
        (APP / 'shader.comp').write_text(orig.replace(S, seed))
        out = (W / 'seeds.png').resolve()
        subprocess.run([str(APP / 'build' / 'app'), '--out', str(out)], capture_output=True, check=True)
        c = subprocess.run(['./shadertool.sh', '--check-image', str(out), '--spec', str(SPEC)], cwd=W, capture_output=True, text=True).stdout
        m = re.search(r'(\d+) of (\d+) passing', c)
        im = Image.open(out).convert('RGB')
        reds = [im.getpixel((x, y))[0] for y in range(128) for x in range(128)]
        print(f'{name:48s} {m.group(1)} of {m.group(2)}   {str(im.getpixel((0, 0))):16s}  {min(reds)} to {max(reds)}')
finally:
    (APP / 'shader.comp').write_text(orig)
