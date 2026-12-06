"""Lesson 14's learner variants of the answer, ../shaders/step-10.frag, against shader-specs/lesson14.spec, and their
pictures against the answer's at 320 x 200 (no timings, so the output is the same on every run). Steps 10 and 11.
Windows 11, Mesa's lavapipe, the course's shadertool.bat run through cmd. Maintainers only (it reads the answer and
imports frgtools):
    python3 checks.py COURSE > checks.out"""
import subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
W = Path(tempfile.mkdtemp())
A = (R.parent / 'shaders' / 'step-10.frag').read_text()


def tool(*args):
    return subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *args], cwd=W, capture_output=True, text=True, env=ENV).stdout


def picture(frag, png):
    tool('--file', str(frag), '--headless', '--size', '320', '200', '--frames', '1', '--out', str(png))
    return np.asarray(Image.open(png).convert('RGB')).astype(int)


(W / 'answer.frag').write_text(A)
answer = picture(W / 'answer.frag', W / 'answer.png')


def variant(name, *pairs):
    src = A
    for a, b in pairs:
        assert src.count(a) == 1, a
        src = src.replace(a, b)
    f = W / f'{name}.frag'
    f.write_text(src)
    out = tool('--file', str(f), '--check', str(C / 'shader-specs' / 'lesson14.spec')).splitlines()
    d = np.abs(answer - picture(f, W / f'{name}.png')).max(axis=2)
    count = next(l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l)
    print(f'  {name:13s} {count}  picture: {int((d > 0).sum())} pixels differ, by up to {d.max()} of 255')
    for l in out:
        if l.startswith('  FAILED'):
            print('                FAILED  ' + l[len('  FAILED'):].strip())


GUARD = """        if (c.x < 0 || c.y < 0 || c.x > 7 || c.y > 7)
            continue;                                 // no light there: the grid is 8 by 8
"""
print('variants of shaders/step-10.frag against shader-specs/lesson14.spec, and their pictures')
print("against the answer's, all drawn at 320 x 200 (64000 pixels):")
variant('answer', ('#version 450', '#version 450'))
variant('truncate', ('ivec2(floor(grid))', 'ivec2(grid)'))
variant('noguard', (GUARD, ''))
variant('truncnoguard', ('ivec2(floor(grid))', 'ivec2(grid)'), (GUARD, ''))
variant('clamp', (GUARD, '        c = clamp(c, ivec2(0), ivec2(7));\n'))
variant('size320', ('gl_FragCoord.xy / pc.u_resolution', 'gl_FragCoord.xy / vec2(320.0, 200.0)'))
