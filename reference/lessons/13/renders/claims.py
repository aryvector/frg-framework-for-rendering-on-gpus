"""Lesson 13's claims that checks.out does not print:
  1. Step 10: what exp and an array of terms compile to in SPIR-V (glslangValidator and spirv-dis): the answer,
     ../shaders/step-9.frag, and array.frag, the same eight terms kept in an array.
  2. Step 9: the push-constant block cut after u_resolution, the last member the shader reads (the answer without
     its u_mouse, u_time and u_frame lines), against the spec; run from a scratch folder (CORRECTIONS C9).
Measured on Windows 11, Vulkan SDK 1.4.357, Mesa's lavapipe. Maintainers only (reads ../shaders and frgtools):
    python3 claims.py COURSE > claims.out"""
import re, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
ANSWER = R.parent / 'shaders' / 'step-9.frag'

with tempfile.TemporaryDirectory() as w:
    W = Path(w)
    print('== 1. SPIR-V')
    print('glslangValidator: ' + subprocess.run(['glslangValidator', '--version'], capture_output=True,
                                                text=True).stdout.splitlines()[0])
    for f in (ANSWER, R / 'array.frag'):
        spv = W / (f.name + '.spv')
        if subprocess.run(['glslangValidator', '-V', str(f), '-o', str(spv)], capture_output=True).returncode:
            print(f'{f.name}: did not compile')
            continue
        d = subprocess.run(['spirv-dis', str(spv)], check=True, capture_output=True, text=True).stdout.splitlines()
        exp = [l.strip() for l in d if re.search(r'OpExtInst .* Exp ', l)]
        arr = [l.strip() for l in d if 'OpTypeArray' in l]
        print(f'== {f.name}')
        print('  import line: ' + next(l.strip() for l in d if 'OpExtInstImport' in l))
        print(f'  exp lines: {len(exp)}')
        for l in exp:
            print('    ' + l)
        print(f'  OpTypeArray lines: {len(arr)}')
        for l in arr:
            print('    ' + l)
    print()
    print('== 2. the block cut after u_resolution')
    src = ANSWER.read_text().splitlines(keepends=True)
    cut = [l for l in src if not re.match(r'^    (vec2  u_mouse|float u_time|int   u_frame);', l)]
    (W / 'cut.frag').write_text(''.join(cut))
    print(f'  lines removed: {len(src) - len(cut)}')
    text = ''.join(cut)
    block = text[text.index('layout(push_constant) uniform PC'):text.index('} pc;') + len('} pc;')].splitlines()
    print(f"  the block's members left: {sum(1 for l in block if re.match(r'^ +(mat4|vec4|vec2|float|int) +u_', l))}")
    for l in block:
        print('    ' + l)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'cut.frag', '--check',
                        str(C / 'shader-specs' / 'lesson13.spec')], cwd=w, capture_output=True, text=True,
                       env=bat_env({'FRG_NO_RECORD': '1'}))
    for l in (r.stdout + r.stderr).splitlines():
        if 'passing' in l or 'FAILED' in l:
            print('  ' + l.strip())
