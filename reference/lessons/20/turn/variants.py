"""Lesson 20's shader of your own: each variant is one mistake made in the answer, shaders/step-10.frag, run against
the lesson's checks; the page says which pass. Then the numbers Step 9's questions use, read from real renders, and
the page's starting declarations with the answer's main.     python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-10.frag').read_text()
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as the learner runs it; no learner progress is written
LEFT = '    vec3 left  = vec3(1.0, 0.3, 0.1) * uv.y;\n'
RIGHT = '    vec3 right = vec3(0.1, 0.4, 1.0) * (1.0 - uv.y);\n'
OUT = '    out_color = vec4(mix(left, right, step(0.5, uv.x)), 1.0);'
V = [
    ('the if version', [(OUT, '    vec3 colour;\n    if (uv.x < 0.5) colour = left; else colour = right;\n    out_color = vec4(colour, 1.0);')]),
    ('a ternary between left and right', [(OUT, '    out_color = vec4(uv.x < 0.5 ? left : right, 1.0);')]),
    ('a ternary over the two expressions', [(LEFT, ''), (RIGHT, ''),
        (OUT, '    out_color = vec4(uv.x < 0.5 ? vec3(1.0, 0.3, 0.1) * uv.y : vec3(0.1, 0.4, 1.0) * (1.0 - uv.y), 1.0);')]),
    ('a switch', [(OUT, '    vec3 colour;\n    switch (int(uv.x * 2.0)) { case 0: colour = left; break; default: colour = right; break; }\n'
                        '    out_color = vec4(colour, 1.0);')]),
    ('step\'s arguments swapped', [('step(0.5, uv.x)', 'step(uv.x, 0.5)')]),
    ('mix\'s colours swapped', [('mix(left, right,', 'mix(right, left,')]),
    ('the two factors swapped', [('* uv.y;', '* (1.0 - uv.y);'), ('* (1.0 - uv.y);\n    out', '* uv.y;\n    out')]),
    ('a soft split', [('step(0.5, uv.x)', 'smoothstep(0.49, 0.51, uv.x)')]),
    ('mixed by uv.x itself', [('step(0.5, uv.x)', 'uv.x')]),
    ('split along uv.y', [('step(0.5, uv.x)', 'step(0.5, uv.y)')]),
    ('the size written in', [('gl_FragCoord.xy / pc.u_resolution', 'gl_FragCoord.xy / vec2(320.0, 200.0)')]),
]
PIX = [(80, 50), (80, 150), (240, 50), (240, 150), (159, 100), (160, 100)]
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    w = Path(tempfile.mkdtemp(prefix='frg20-'))           # its own folder: the check writes .frg_check.png there
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(C / 'shader-specs/lesson20.spec')],
                       cwd=w, capture_output=True, text=True, env=ENV)
    out = (r.stdout + r.stderr).splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    if (w / '.frg_check.png').exists(): (w / '.frg_check.png').rename(w / 'main.png')
    r2 = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(C / 'shader-specs/lesson20-size.spec')],
                        cwd=w, capture_output=True, text=True, env=ENV)
    o2 = (r2.stdout + r2.stderr).splitlines()
    count += '  lesson20-size.spec: ' + next((l.strip().split('passing.')[0] + 'passing.' for l in o2 if 'passing' in l), '?')
    failed += ['size: ' + l.strip()[6:].strip() for l in o2 if l.strip().startswith('FAIL')]
    if (w / '.frg_check.png').exists(): (w / '.frg_check.png').unlink()
    png = w / 'main.png'; px = {}
    if png.exists():
        im = Image.open(png).convert('RGB'); im.save(f.with_suffix('.png')); p = im.load()
        px = {q: p[q] for q in PIX}; png.unlink()
    w.rmdir()
    return count, failed, px
c, f, p = run(REF, 'answer')
print(f'{"the answer":36s} {c}  failing: {f}\n{"":36s} pixels: {p}')
for name, edits in V:
    s = REF
    for a, b in edits:
        assert s.count(a) == 1, (name, a)
        s = s.replace(a, b)
    c, f, p = run(s, name)
    print(f'{name:36s} {c}  failing: {f}\n{"":36s} pixels: {p}')

# The if version and the answer draw the same picture, every pixel
from PIL import ImageChops
c, f, _ = run((H.parent / 'renders' / 'branch.frag').read_text(), 'the answer first shader branch frag')
print(f'{"the first shader, branch.frag":36s} {c}  failing: {f}')
for other in ('the_answer_first_shader_branch_frag', 'the_if_version'):
    same = ImageChops.difference(Image.open(H / 'variants' / 'answer.png'), Image.open(H / 'variants' / (other + '.png'))).getbbox()
    print(f'{other}.png against answer.png, pixels that differ anywhere in the picture:', 'none' if same is None else same)

# Step 9's last question: how many subgroups have lanes on both sides of the split, at three widths
w = Path(tempfile.mkdtemp(prefix='frg20-'))
for width in (320, 321, 322):
    subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(H.parent / 'renders' / 'agree.frag'), '--headless', '--size',
                    str(width), '200', '--frames', '1', '--out', str(w / 'a.png')], capture_output=True, text=True, env=ENV)
    px = Image.open(w / 'a.png').convert('RGB').load()
    red = [(x, y) for x in range(width) for y in range(200) if px[x, y][0] > 200]
    last = max(x for x in range(width) if (x + 0.5) / width < 0.5)
    print(f'agree.frag at {width} by 200: the last pixel left of the split is {last}; pixels in a subgroup whose lanes '
          f'disagree: {len(red)}, so {len(red) // 8} subgroups, in columns {sorted({x for x, y in red})}')
    (w / 'a.png').unlink()
w.rmdir()

# Step 9's fifth question: the constants branch.frag's else side and output use, from its full SPIR-V listing
w = Path(tempfile.mkdtemp(prefix='frg20-'))
subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(H.parent / 'renders' / 'branch.frag'), '-o',
                str(w / 'b.spv')], capture_output=True, text=True)
dis = subprocess.run(['spirv-dis', '--raw-id', '--no-color', str(w / 'b.spv')], capture_output=True, text=True).stdout
print('branch.frag, every line that names %38:')
for line in dis.splitlines():
    if re.search(r'%38\b', line): print('   ', line.strip())
(w / 'b.spv').unlink(); w.rmdir()

# Step 8's last sentence: the first shader written under the page's given declarations, its function in SPIR-V
md0 = (H.parent / 'lesson.md').read_text()
given0 = md0[md0.index('\n@practice\n'):].split('```\n')[1]
BR = (H.parent / 'renders' / 'branch.frag').read_text()
w = Path(tempfile.mkdtemp(prefix='frg20-'))
def fn(src):
    (w / 's.frag').write_text(src)
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(w / 's.frag'), '-o', str(w / 's.spv')],
                   capture_output=True, text=True)
    d = subprocess.run(['spirv-dis', '--raw-id', '--no-color', str(w / 's.spv')], capture_output=True, text=True).stdout
    return d[d.index('OpFunction '):]
mine, ref = fn(given0 + '\n' + BR[BR.index('void main()'):]), fn(BR)
print('branch.frag\'s main under the page\'s given declarations: its function in SPIR-V, ids and all, is',
      'identical to branch.frag\'s' if mine == ref else 'different from branch.frag\'s')
for f in w.iterdir(): f.unlink()
w.rmdir()

# The page's starting declarations (the first code block of its @practice), with the answer's main: they must pass too.
md = (H.parent / 'lesson.md').read_text()
given = md[md.index('\n@practice\n'):].split('```\n')[1]
c, f, _ = run(given + '\n' + REF[REF.index('void main()'):], 'the given declarations with the answer main')
print(f'{"the given declarations, answer main":36s} {c}  failing: {f}')

# Two sentences of the answer's list: the swapped mix draws the swapped step's picture, every pixel; and what the size
# written in stores beside the split at 400 by 200
same = ImageChops.difference(Image.open(H / 'variants' / 'step_s_arguments_swapped.png'),
                             Image.open(H / 'variants' / 'mix_s_colours_swapped.png')).getbbox()
print('mix_s_colours_swapped.png against step_s_arguments_swapped.png, pixels that differ anywhere in the picture:',
      'none' if same is None else same)
w = Path(tempfile.mkdtemp(prefix='frg20-'))
subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(H / 'variants' / 'the_size_written_in.frag'), '--headless', '--size',
                '400', '200', '--frames', '1', '--out', str(w / 'a.png')], capture_output=True, text=True, env=ENV)
px = Image.open(w / 'a.png').convert('RGB').load()
print('the size written in, drawn at 400 by 200: pixel (199, 100) is', px[199, 100], 'and pixel (200, 100) is', px[200, 100])
(w / 'a.png').unlink(); w.rmdir()
