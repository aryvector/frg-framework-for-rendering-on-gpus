"""Lesson 12's repeatable evidence (no timings, so the output is the same on every run):
  the vector width and subgroup size lavapipe reports at each LP_NATIVE_VECTOR_WIDTH (Step 1),
  the CPU and its vector instruction sets, as Windows reports them (IsProcessorFeaturePresent; Step 1),
  a ternary with a computation on one side (Step 5's Deeper box),
  learner variants of the answer, ../shaders/step-9.frag, against shader-specs/lesson12.spec (Steps 6, 7, 9 and 10),
  and the reversed-edges variant's picture against the answer's (Step 9).
Measured on Windows 11, Vulkan SDK 1.4.357, Mesa's lavapipe. Maintainers only (reads ../shaders and frgtools):
    python3 checks.py COURSE > checks.out"""
import ctypes, os, re, subprocess, sys, tempfile
if os.name == 'nt': import winreg
from pathlib import Path
from PIL import Image, ImageChops
from wintools import bat_env

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
T = str(C / 'shadertool.bat')


def tool(args, cwd, extra=None):
    r = subprocess.run(['cmd', '/c', T, *args], cwd=cwd, capture_output=True, text=True,
                       env=bat_env({'FRG_NO_RECORD': '1', **(extra or {})}))
    return r.stdout + r.stderr


with tempfile.TemporaryDirectory() as w:
    W = Path(w)
    print('shadertool --info: by default, then with LP_NATIVE_VECTOR_WIDTH=512 and =128:')
    for tag, extra in (('default', None), ('512    ', {'LP_NATIVE_VECTOR_WIDTH': '512'}),
                       ('128    ', {'LP_NATIVE_VECTOR_WIDTH': '128'})):
        for line in tool(['--info'], w, extra).splitlines():
            if line.startswith(('device  ', 'subgroup size')):
                print(f'  {tag}  {line}')

    if os.name == 'nt':
        k = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'HARDWARE\DESCRIPTION\System\CentralProcessor\0')
        print('the CPU:', winreg.QueryValueEx(k, 'ProcessorNameString')[0].strip())
        present = ctypes.windll.kernel32.IsProcessorFeaturePresent
        print('vector instruction sets Windows reports (IsProcessorFeaturePresent):')
        print('  ' + ', '.join(f'{name} {"yes" if present(pf) else "no"}'
                               for name, pf in (('AVX', 39), ('AVX2', 40), ('AVX-512F', 41))))
    else:
        cpu = Path('/proc/cpuinfo').read_text()
        print('the CPU:', re.search(r'model name\s*: (.*)', cpu)[1].strip())
        flags = re.search(r'flags\s*: (.*)', cpu)[1].split()
        print('vector instruction sets Linux reports (/proc/cpuinfo):')
        print('  ' + ', '.join(f'{name} {"yes" if f in flags else "no"}' for name, f in (('AVX', 'avx'), ('AVX2', 'avx2'), ('AVX-512F', 'avx512f'))))

    print('a ternary with a computation on one side (x < 0.5 ? red : blue * 0.5):')
    src = (R / 'ternary.frag').read_text()
    assert src.count('x < 0.5 ? red : blue;') == 1
    (W / 'ternary_mul.frag').write_text(src.replace('x < 0.5 ? red : blue;', 'x < 0.5 ? red : blue * 0.5;'))
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', '-S', 'frag', str(W / 'ternary_mul.frag'),
                    '-o', str(W / 't.spv')], check=True, capture_output=True)
    d = subprocess.run(['spirv-dis', str(W / 't.spv')], check=True, capture_output=True, text=True).stdout
    n = {op: len(re.findall(r'\b' + op + r'\b', d)) for op in ('OpBranchConditional', 'OpSelectionMerge', 'OpSelect')}
    print('  ' + ', '.join(f'{op} {k}' for op, k in n.items()))

    print('variants of shaders/step-9.frag against shader-specs/lesson12.spec:')
    A = (R.parent / 'shaders' / 'step-9.frag').read_text()
    for name, old, new in (('answer', '#version 450', '#version 450'),
                           ('width320', 'gl_FragCoord.x / pc.u_resolution.x', 'gl_FragCoord.x / 320.0'),
                           ('by256', 'gl_FragCoord.x / pc.u_resolution.x', 'gl_FragCoord.x / 256.0'),
                           ('byheight', 'gl_FragCoord.x / pc.u_resolution.x', 'gl_FragCoord.x / pc.u_resolution.y'),
                           ('reversed', 'smoothstep(0.35, 0.65, x)', '1.0 - smoothstep(0.65, 0.35, x)'),
                           ('ternary', 'mix(red, blue, t)', '(x < 0.5 ? red : blue)')):
        assert A.count(old) == 1, name
        f = W / f'{name}.frag'
        f.write_text(A.replace(old, new))
        out = tool(['--file', str(f), '--check', str(C / 'shader-specs' / 'lesson12.spec')], w).splitlines()
        count = next(l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l)
        print(f'  {name:11s} {count}')
        for l in out:
            if l.startswith('  FAILED'):
                print('              FAILED  ' + l[8:].strip())

    print("the reversed variant's picture against the answer's, both drawn at 320 x 200:")
    for v in ('answer', 'reversed'):
        tool(['--file', str(W / f'{v}.frag'), '--headless', '--size', '320', '200', '--frames', '1',
              '--out', str(W / f'{v}.png')], w)
    a, b = (Image.open(W / f'{v}.png').convert('RGB') for v in ('answer', 'reversed'))
    box = ImageChops.difference(a, b).getbbox()
    print('  pixels that differ:', 'none' if box is None else box)
