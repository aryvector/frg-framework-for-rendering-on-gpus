"""Lesson 43: every shadertool.bat line on the page, typed as it stands at a command prompt in a course-shaped folder,
with the answer saved there as yours.frag: its exit code, and what it printed. Then the answer's compiled shader, made
as shadertool makes it, read back: its divisions and the operations `precise` marks.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
Not in your copy: it reads the lesson's page and the answer, and imports the maintainer's tools.
    python3 commands.py COURSE > commands.out      (COURSE: a scratch copy of the course; yours.frag is written there)"""
import re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
from wintools import bat_env
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]).resolve()
H = Path(__file__).resolve().parent
# The agent's environment sets NoDefaultCurrentDirectoryInExePath; a learner's prompt does not, and without it a
# command prompt finds shadertool.bat in the folder it is in.
ENV = {k: v for k, v in bat_env({'FRG_NO_RECORD': '1'}).items() if k.upper() != 'NODEFAULTCURRENTDIRECTORYINEXEPATH'}
ANSWER = (H.parent / 'shaders' / 'step-11.frag').read_text()
LINES = [l for l in (H.parent / 'lesson.md').read_text().splitlines() if l.startswith('shadertool.bat ')]
(C / 'yours.frag').write_text(ANSWER)
(C / 'mine.png').unlink(missing_ok=True)
print(f'== the page\'s shadertool.bat lines: {len(LINES)}, each typed into cmd in the course folder, yours.frag the answer')
NOLAYER = ERRORS = 0   # runs that said they ran without the validation layer; runs that reported validation errors
for line in LINES:
    # one string, so cmd reads the line as typed, unquoted
    r = subprocess.run('cmd /q /c ' + line, cwd=C, capture_output=True, text=True, encoding='utf-8',
                       errors='replace', env=ENV)
    out = r.stdout + r.stderr
    print(f'> {line}')
    heading = next((l.strip() for l in out.splitlines() if l.startswith('Lesson ')), None)
    passing = re.search(r'(\d+) of (\d+) passing', out)
    if heading: print(f'  {heading}')
    for l in out.splitlines():
        if l.strip().startswith(('ok ', 'FAILED ')): print(f'  {l.strip()}')
    if passing: print(f'  {passing.group(0)}')
    if '--out mine.png' in line:
        png = C / 'mine.png'
        if png.exists():
            with Image.open(png) as im:
                print(f'  mine.png: {im.size[0]} by {im.size[1]}, the same pixels as the checks\' picture: ', end='')
            r2 = subprocess.run('cmd /q /c shadertool.bat --file yours.frag --check shader-specs/lesson43.spec',
                                cwd=C, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
            cmp = subprocess.run([sys.executable, f'{TOOLS_DIR}/piccmp.py', str(png),
                                  str(C / '.frg_check.png')], capture_output=True, text=True)
            print('yes' if cmp.returncode == 0 else 'no: ' + cmp.stdout.strip())
        else:
            print('  mine.png: not written')
    print(f'  exit code {r.returncode}')
    NOLAYER += 'validation layers not installed' in out
    ERRORS += 'validation error(s)' in out
print(f'  runs without the validation layer: {NOLAYER}; runs that reported validation errors: {ERRORS}')

# the compiled shader, as shadertool compiles it (shadertool/src/shadertool.cpp: glslangValidator -V --target-env
# vulkan1.3 -S frag), disassembled with the SDK's spirv-dis
W = Path(tempfile.mkdtemp(prefix='c43-'))
def spirv(src, name):
    f = W / f'{name}.frag'; f.write_text(src)
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', '-S', 'frag', str(f), '-o', str(W / f'{name}.spv')],
                   check=True, capture_output=True)
    return subprocess.run(['spirv-dis', str(W / f'{name}.spv')], check=True, capture_output=True, text=True).stdout
NOPRECISE = ANSWER.replace('precise float', 'float')
assert NOPRECISE.count('precise') == 0 and ANSWER.count('precise float') == 3
print('== the compiled shader (glslangValidator -V --target-env vulkan1.3, as shadertool compiles; spirv-dis)')
for name, src in (('the answer', ANSWER), ('the answer without precise', NOPRECISE)):
    dis = spirv(src, name.replace(' ', '_'))
    nc = re.findall(r'OpDecorate (%\w+) NoContraction', dis)
    ops = []
    for idn in nc:   # the instruction each NoContraction decorates
        m = re.search(rf'^\s*{re.escape(idn)} = (Op\w+)', dis, re.M)
        ops.append(m.group(1) if m else '?')
    print(f'  {name}: OpFDiv {len(re.findall(r"= OpFDiv ", dis))}; NoContraction on {len(nc)} instructions: '
          f'{", ".join(sorted(ops)) if ops else "none"}')
print('== the GPU (shadertool --info)')
info = subprocess.run('cmd /q /c shadertool.bat --info', cwd=C, capture_output=True, text=True, encoding='utf-8',
                      errors='replace', env=ENV).stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))
for f in ('yours.frag', 'mine.png', '.frg_check.png'):
    (C / f).unlink(missing_ok=True)
