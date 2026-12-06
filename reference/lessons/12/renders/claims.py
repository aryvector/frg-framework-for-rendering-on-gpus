"""Lesson 12's claims that make.py, checks.py and turn/variants.out do not print (style-4 rewrite, 27 November;
Windows 11, Vulkan SDK 1.4.357, Mesa's lavapipe, 3 December):
  the if's disassembly around the choice (Step 5's block), and that x is %27;
  that a switch's OpSelectionMerge comes just before its OpSwitch, and what mix with step compiles to (Step 5);
  two pictures of turn/variants.py, read back (the answer's held list): the block cut to u_resolution, and 60 not
  divided by 255; the edges-swapped picture against the mix-the-wrong-way-round one.
    python3 -I claims.py COURSE > claims.out      (maintainers only; after turn/variants.py has written turn/variants/*.png)"""
import re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image

R = Path(__file__).resolve().parent
V = R.parent / 'turn' / 'variants'


def dis(frag):
    with tempfile.TemporaryDirectory() as w:
        spv = Path(w) / 'a.spv'
        subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', '-S', 'frag', str(R / frag), '-o', str(spv)],
                       check=True, capture_output=True)
        return subprocess.run(['spirv-dis', str(spv)], check=True, capture_output=True, text=True).stdout.splitlines()


print(subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
d = dis('if.frag')
i = next(k for k, l in enumerate(d) if 'OpBranchConditional' in l)
print('if.frag, the lines up to the branch:')
for l in d[i - 3:i + 1]:
    print('  ' + l.strip())
print('switch.frag, the line after OpSelectionMerge:', next(d2[k + 1].split()[0] for d2 in [dis('switch.frag')]
                                                         for k, l in enumerate(d2) if 'OpSelectionMerge' in l))
print('mixstep.frag, its OpExtInst lines:', [re.sub(r'^.*%1 (\w+).*$', r'\1', l.strip()) for l in dis('mixstep.frag')
                                             if ' OpExtInst ' in l])
for name in ('the_block_cut_to_u_resolution', '60_not_divided_by_255'):
    im = Image.open(V / f'{name}.png').convert('RGB')
    w, h = im.size
    px = im.load()
    col0 = sorted({px[0, y] for y in range(h)})
    rest = sorted({px[x, y] for x in range(1, w) for y in range(h)})
    print(f'{name}: {w} x {h}; column 0: {col0}; columns 1 to {w - 1}: {rest}')

# Two wrong versions said to draw the same picture (the answer's held list): compared pixel for pixel
from PIL import ImageChops
a, b = (Image.open(V / f'{n}.png').convert('RGB') for n in ('edges_swapped', 'mix_the_wrong_way_round'))
box = ImageChops.difference(a, b).getbbox()
print('edges swapped against mix the wrong way round:', 'no pixel differs' if box is None else f'pixels differ, within {box}')

# A failing check's output, with --verbose (Step 9's task): run from a scratch folder, so shadertool's
# .frg_check.png lands there; FRG_NO_RECORD keeps learner progress unwritten. COURSE is the first argument.
if len(sys.argv) > 1:
    sys.path.insert(0, 'C:/home/you/frgtools')
    from wintools import bat_env
    with tempfile.TemporaryDirectory() as w:
        r = subprocess.run(['cmd', '/c', str(Path(sys.argv[1]) / 'shadertool.bat'), '--file', str(V / 'step_a_hard_edge.frag'), '--check',
                            str(Path(sys.argv[1]) / 'shader-specs' / 'lesson12.spec'), '--verbose'],
                           cwd=w, capture_output=True, text=True, env=bat_env({'FRG_NO_RECORD': '1'}))
    out = r.stdout.splitlines()
    k = next(i for i, l in enumerate(out) if l.strip().startswith('FAILED'))
    print('step, a hard edge, with --verbose: the first FAILED check and what follows it:')
    for l in out[k:k + 15]:
        print('  ' + l.rstrip())
