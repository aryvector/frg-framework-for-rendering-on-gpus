"""Lesson 13's learner variants against shader-specs/lesson13.spec (no timings, so the output is the same on every run):
variants of the answer, ../shaders/step-9.frag (Steps 7 and 9), and three whole shaders that keep the eight terms,
array.frag, twovec4.frag and eightfloats.frag (Step 10's Done when).
Measured on Windows 11, Vulkan SDK 1.4.357, Mesa's lavapipe. Maintainers only (reads ../shaders and frgtools):
    python3 checks.py COURSE > checks.out"""
import subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
SPEC = str(C / 'shader-specs' / 'lesson13.spec')


def check(name, frag, w):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(frag), '--check', SPEC], cwd=w,
                       capture_output=True, text=True, env=bat_env({'FRG_NO_RECORD': '1'}))
    out = (r.stdout + r.stderr).splitlines()
    print(f'  {name:11s} ' + next(l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l))
    for l in out:
        if l.startswith('  FAILED'):
            print('              FAILED  ' + l[8:].strip())
        elif l.startswith('           pixel'):
            print('                pixel' + l[16:])


with tempfile.TemporaryDirectory() as w:
    print('variants of shaders/step-9.frag against shader-specs/lesson13.spec:')
    A = (R.parent / 'shaders' / 'step-9.frag').read_text()
    for name, old, new in (('answer', '#version 450', '#version 450'),
                           ('by200', 'gl_FragCoord.xy / pc.u_resolution;', 'gl_FragCoord.xy / 200.0;'),
                           ('by256', 'gl_FragCoord.xy / pc.u_resolution;', 'gl_FragCoord.xy / 256.0;'),
                           ('max', 'light += exp(-dot(d, d) * 120.0);', 'light = max(light, exp(-dot(d, d) * 120.0));'),
                           ('intangle', '0.7853982 * float(i)', '0.7853982 * i')):
        assert A.count(old) == 1, name
        f = Path(w) / f'{name}.frag'
        f.write_text(A.replace(old, new))
        check(name, f, w)
    print('the eight terms kept, in an array, in two vec4s and in eight separate floats:')
    for name in ('array', 'twovec4', 'eightfloats'):
        check(name, R / f'{name}.frag', w)
