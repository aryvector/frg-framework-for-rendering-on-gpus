"""Lesson 19's measurements, on the course's GPU: Windows 11, the Vulkan SDK 1.4.357, Mesa's lavapipe. What the GPU
reports about subgroups, which stages and lanes, a compile without the arithmetic extension, how many pixels are in
subgroups that are not full (with the default triangle and six others), and ten ways to write the shader against the
lesson's two specs (the last, step-10.frag, the lesson's answer). It also makes the two pictures the page shows in
Steps 3 and 4, 19-corner.png and 19-partial.png, from the same run that is measured: into COURSE/lessons/images, where
the page reads them, or into IMAGES when that is given (to measure without touching the course). Everything else goes
to a temporary folder, removed at the end. shadertool runs through the course's shadertool.bat, as the learner runs it.
Maintainers only (it reads the answer, ../shaders/step-10.frag, and imports frgtools):
    python3 make.py COURSE [IMAGES] > make.out"""
import os, re, shutil, subprocess, sys, tempfile
from collections import Counter
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env

R = Path(__file__).resolve().parent
C = Path(sys.argv[1]).resolve()
IMG = Path(sys.argv[2]) if len(sys.argv) > 2 else C / 'lessons' / 'images'
B = Path(tempfile.mkdtemp(prefix='frg19-'))
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written


def tool(*args, extra=None):
    """shadertool.bat with these arguments, from the temporary folder; its exit code and its output, stdout then stderr."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=B, capture_output=True, text=True,
                       encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
    return r.returncode, (r.stdout + r.stderr).splitlines()


def shot(frag, out, *more, extra=None):
    return tool('--file', frag, *more, '--headless', '--size', '320', '200', '--frames', '1', '--out', out, extra=extra)[0]


def info(extra=None):
    return [re.sub(r' +:', ':', l) for l in tool('--info', extra=extra)[1]]   # its alignment spaces collapsed


for l in info():
    if l.startswith('device') or 'subgroup' in l:
        print(l)
print('== vulkaninfo, the subgroup lines')
def subgroup_lines(program):
    vi = subprocess.run([program], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout.splitlines()
    at = next(i for i, l in enumerate(vi) if 'subgroupSupportedStages' in l)
    return ([l.lstrip('\t') for l in vi[at:at + 5]]
            + [re.sub(r' +', ' ', l.lstrip('\t')) for l in vi if re.match(r'^\s*(minSubgroupSize|maxSubgroupSize)', l)])


VI = subgroup_lines('vulkaninfo')
print('\n'.join(VI))
subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(R.parent / 'shaders' / 'step-10.frag'),
                '-o', str(B / 'step10.spv')], capture_output=True, check=True)
dis = subprocess.run(['spirv-dis', str(B / 'step10.spv')], capture_output=True, text=True, check=True).stdout
version = next(l for l in dis.splitlines() if 'Version' in l).split(' ')[2]
print(f'step-10.frag, compiled as shadertool does (--target-env vulkan1.3): SPIR-V {version}')
print('== compiling the mean shader without GL_KHR_shader_subgroup_arithmetic')
src = (R.parent / 'shaders' / 'step-10.frag').read_text().splitlines(keepends=True)
(B / 'no_arithmetic.frag').write_text(''.join(l for l in src if 'subgroup_arithmetic' not in l))
r = subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(B / 'no_arithmetic.frag'), '-o',
                    str(B / 'x.spv')], capture_output=True, text=True)
err = next(l for l in (r.stdout + r.stderr).splitlines() if 'ERROR' in l)
err = re.sub(r'^ERROR: .*no_arithmetic\.frag', 'ERROR: no_arithmetic.frag', err)
while len(err) > 80:                                     # wrapped at 80 columns, at a space (the space ends the line)
    cut = err.rindex(' ', 0, 80) + 1
    print(err[:cut]); err = err[cut:]
print(err)
shot(R / 'ids.frag', B / 'ids.png')
px = Image.open(B / 'ids.png').convert('RGB').load()
for y in (100, 101):
    print('gl_SubgroupInvocationID, row', y, 'x 160 to 167:', [round(px[x, y][0] / 16) for x in range(160, 168)])
shot(R / 'groups.frag', B / 'groups.png')
IMG.mkdir(parents=True, exist_ok=True)
print(subprocess.run([sys.executable, str(R / 'lanes.py'), str(B / 'groups.png'), str(IMG / '19-corner.png'),
                      str(IMG / '19-partial.png')], capture_output=True, text=True, check=True).stdout, end='')
for c in ('1.9', '2.1', '3', '4.5', '6', '10'):
    (B / 'corner.vert').write_text((R / 'corner.vert').read_text().replace('CORNER', c))
    shot(R / 'groups.frag', B / 'corner.png', '--vert', B / 'corner.vert')
    print(subprocess.run([sys.executable, str(R / 'corners.py'), str(B / 'corner.png'), c], capture_output=True,
                         text=True, check=True).stdout, end='')
print('== LP_NATIVE_VECTOR_WIDTH=512 (Lesson 12): the size reported, then four shaders drawn at that width')
W512 = {'LP_NATIVE_VECTOR_WIDTH': '512'}
for l in info(W512):
    if l.startswith('subgroup size'):
        print(l)
for f, what in ((R / 'groups.frag', 'counts the active lanes'), (R / 'size.frag', 'reads gl_SubgroupSize'),
                (R / 'ramp.frag', 'no subgroup operation'), (R.parent / 'shaders' / 'step-10.frag', 'the answer')):
    out = B / f'wide-{f.stem}.png'
    rc = shot(f, out, extra=W512)
    print(f'{f.name} ({what}): shadertool exited with {rc} (0x{rc & 0xFFFFFFFF:08X}), '
          + ('a picture' if out.exists() else 'no picture'))
    if out.exists() and f.stem == 'groups':              # alpha: the active lanes
        p = Image.open(out).convert('RGBA').load()
        print('    pixels by active lanes:', dict(sorted(Counter(p[x, y][3] for x in range(320) for y in range(200)).items())))
    if out.exists() and f.stem == 'size':                # red: gl_SubgroupSize * 8
        s = Image.open(out).convert('RGB').load()
        print('    gl_SubgroupSize read:', dict(sorted(Counter(round(s[x, y][0] / 8) for x in range(320) for y in range(200)).items())))
for f in (R.parent / 'shaders' / 'step-10.frag', R / 'dsize.frag'):
    shot(f, B / (f.stem + '.png'))
a = Image.open(B / 'step-10.png').convert('RGB').load(); b = Image.open(B / 'dsize.png').convert('RGB').load()
g = Image.open(B / 'groups.png').convert('RGBA').load()
diff = [(x, y) for x in range(320) for y in range(200) if a[x, y] != b[x, y]]
print('pixels that differ, divided by subgroupAdd(1.0) or by gl_SubgroupSize:', len(diff))
print('    all in part-full subgroups:', 'yes' if all(g[x, y][3] < 8 for x, y in diff) else 'no')
same = [(x, y) for x in range(320) for y in range(200) if g[x, y][3] < 8 and a[x, y] == b[x, y]]
print('part-full pixels that come out the same either way:', len(same)); print('   ', same)
for f in ('ramp', 'sum', 'd32', 'd8', 'dsize', 'unused', 'running', 'clustered', 'ternary', '../shaders/step-10'):
    frag = (R / f'{f}.frag').resolve()
    print(f'== {frag.name}')
    for l in tool('--file', frag, '--check', C / 'shader-specs' / 'lesson19.spec')[1]:
        if re.search(r'FAILED|passing|mean brightness is [0-9]', l):
            print(l)
    for l in tool('--file', frag, '--check', C / 'shader-specs' / 'lesson19-narrow.spec')[1]:
        if re.search(r'FAILED|passing|spread [0-9]|^ +[0-9.]+ and [0-9.]+$', l):
            print('  narrow:' + l)
print("== vulkaninfoSDK, the Vulkan SDK's own copy (" + (shutil.which('vulkaninfoSDK') or 'not found') + ')')
print('vulkaninfoSDK prints the same subgroup lines as vulkaninfo (' + (shutil.which('vulkaninfo') or '?') + '): '
      + ('yes' if subgroup_lines('vulkaninfoSDK') == VI else 'no'))
shutil.rmtree(B)
