"""Lesson 46: every shadertool.bat line on the page, typed as it stands at a command prompt in a course-shaped folder,
with the answer saved there as yours.frag: its exit code, and what it printed. Then the picture the render line wrote,
mine.png, against the one the checks drew (.frg_check.png, which --check leaves in the folder it runs in), and the
answer compiled by the SDK's glslangValidator, as shadertool compiles it: its pow calls, and its divisions.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
Not in your copy: it reads the lesson's page and the answer, and imports the maintainer's tools.
    python3 commands.py COURSE > commands.out      (COURSE: a scratch copy of the course; yours.frag is written there)"""
import os, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env

C = Path(sys.argv[1]).resolve()
H = Path(__file__).resolve().parent
# The agent's environment sets NoDefaultCurrentDirectoryInExePath; a learner's prompt does not, and without it a
# command prompt finds shadertool.bat in the folder it is in.
ENV = {k: v for k, v in bat_env({'FRG_NO_RECORD': '1'}).items() if k.upper() != 'NODEFAULTCURRENTDIRECTORYINEXEPATH'}
LINES = list(dict.fromkeys(l for l in (H.parent / 'lesson.md').read_text(encoding='utf-8').splitlines()
                           if l.startswith('shadertool.bat ')))
ANSWER = (H.parent / 'shaders' / 'step-11.frag').read_text()
(C / 'yours.frag').write_text(ANSWER)
for f in ('mine.png', '.frg_check.png'): (C / f).unlink(missing_ok=True)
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
    print(f'  exit code {r.returncode}')
    NOLAYER += 'validation layers not installed' in out
    ERRORS += 'validation error(s) were reported' in out
print(f'  runs without the validation layer: {NOLAYER}; runs that reported validation errors: {ERRORS}')

print('== mine.png against the picture the checks drew')
mine = np.asarray(Image.open(C / 'mine.png').convert('RGBA')).astype(int)
chk = np.asarray(Image.open(C / '.frg_check.png').convert('RGBA')).astype(int)
print(f'  mine.png {mine.shape[1]} x {mine.shape[0]}; the checks\' picture {chk.shape[1]} x {chk.shape[0]}')
if mine.shape == chk.shape:
    print(f'  pixels that differ, in any channel: {int((mine != chk).any(axis=2).sum())}')
(C / '.frg_check.png').unlink()

print('== the answer compiled by glslangValidator, disassembled by spirv-dis (the Vulkan SDK\'s)')
SDK = Path(os.environ['VULKAN_SDK']) / 'Bin'
with tempfile.TemporaryDirectory() as d:
    spv = Path(d) / 'a.spv'
    subprocess.run([str(SDK / 'glslangValidator.exe'), '-V', '--target-env', 'vulkan1.3', '-S', 'frag',
                    str(C / 'yours.frag'), '-o', str(spv)], check=True,   # shadertool.cpp's flags
                   capture_output=True)
    dis = subprocess.run([str(SDK / 'spirv-dis.exe'), str(spv)], check=True, capture_output=True, text=True).stdout
ver = subprocess.run([str(SDK / 'glslangValidator.exe'), '--version'], capture_output=True, text=True).stdout.splitlines()[0]
print(f'  {ver.strip()}')
pw = len(re.findall(r'OpExtInst %v3float %\w+ Pow ', dis)); dv = len(re.findall(r'= OpFDiv ', dis))
print(f'  Pow (pow of a vec3): {pw}; OpFDiv (a division left for the GPU): {dv}')

info = subprocess.run('cmd /q /c shadertool.bat --info', cwd=C, capture_output=True, text=True, encoding='utf-8',
                      errors='replace', env=ENV).stdout.splitlines()
print('== the GPU (shadertool --info)')
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))
for f in ('yours.frag', 'mine.png'): (C / f).unlink(missing_ok=True)
