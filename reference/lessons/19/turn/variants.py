"""Lesson 19's shader of your own: each variant is one mistake made in the answer, shaders/step-10.frag, run against
the lesson's checks; the page says which pass. Also the numbers Step 9's questions use, read from real renders.
    python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-10.frag').read_text()
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as the learner runs it; no learner progress is written
TOOL = ['cmd', '/c', str(C / 'shadertool.bat')]
SUM = '    float sum   = subgroupAdd(x);      // every active lane\'s x, added: every lane gets the total\n'
LANES = '    float lanes = subgroupAdd(1.0);    // 1 from every active lane: how many took part\n'
MEAN = '    float mean  = sum / lanes;'
OUT = '    out_color = vec4(mean, mean * 0.5, 1.0 - mean, 1.0);'
EXT = '#extension GL_KHR_shader_subgroup_arithmetic : require   // for subgroupAdd; basic comes with it\n'
V = [
    ('no subgroup add: the ramp alone', [(SUM, ''), (LANES, ''), (MEAN, '    float mean  = x;')]),
    ('the sum left undivided', [(MEAN, '    float mean  = sum;')]),
    ('divided by 32.0', [(MEAN, '    float mean  = sum / 32.0;')]),
    ('divided by 8.0', [(MEAN, '    float mean  = sum / 8.0;')]),
    ('divided by gl_SubgroupSize', [(MEAN, '    float mean  = sum / float(gl_SubgroupSize);')]),
    ('the mean worked out, x drawn', [(OUT, '    out_color = vec4(x, x * 0.5, 1.0 - x, 1.0);')]),
    ('running totals', [('subgroupAdd(x);', 'subgroupInclusiveAdd(x);'), ('subgroupAdd(1.0);', 'subgroupInclusiveAdd(1.0);')]),
    ('clusters of 4 lanes', [(EXT, EXT + '#extension GL_KHR_shader_subgroup_clustered : require\n'),
                             (MEAN, '    float mean  = subgroupClusteredAdd(x, 4u) / 4.0;')]),
    ('the division guarded with ?:', [(MEAN, '    float mean  = lanes > 0.0 ? sum / lanes : x;')]),
    ('the extension line left out', [(EXT, '')]),
]
PIX = [(80, 100), (240, 100), (256, 53), (200, 100)]
def shot(src_file, out, size=(320, 200)):
    subprocess.run([*TOOL, '--file', str(src_file), '--headless', '--size', str(size[0]), str(size[1]),
                    '--frames', '1', '--out', str(out)], capture_output=True, text=True, env=ENV)
def brightness(img):
    px = img.load(); w, h = img.size
    return sum(sum(px[x, y]) / 765 for x in range(w) for y in range(h)) / (w * h)
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9?]+', '_', tag.lower()).replace('?', 'q').strip('_') + '.frag')
    f.write_text(src)
    w = Path(tempfile.mkdtemp(prefix='frg19-'))           # its own folder: the check writes .frg_check.png there
    r = subprocess.run([*TOOL, '--file', str(f), '--check', str(C / 'shader-specs/lesson19.spec')],
                       cwd=w, capture_output=True, text=True, env=ENV)
    text = r.stdout + r.stderr
    out = text.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), None)
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    if count is None:                                      # it did not compile: the compiler's first error line
        count = 'no check ran: ' + next((l.strip() for l in out if 'ERROR' in l), out[-1].strip() if out else '?')
        count = re.sub(r'ERROR: [^ ]*[\\/]', 'ERROR: ', count)   # the file's folder left out, as on the page
    if (w / '.frg_check.png').exists(): (w / '.frg_check.png').rename(w / 'main.png')
    r2 = subprocess.run([*TOOL, '--file', str(f), '--check', str(C / 'shader-specs/lesson19-narrow.spec')],
                        cwd=w, capture_output=True, text=True, env=ENV)
    o2 = (r2.stdout + r2.stderr).splitlines()
    count += '  narrow: ' + next((l.strip().split('passing.')[0] + 'passing.' for l in o2 if 'passing' in l), 'no check ran')
    failed += ['narrow: ' + l.strip()[6:].strip() for l in o2 if l.strip().startswith('FAIL')]
    failed += ['        ' + l.strip() for l in o2 if 'spread' in l and 'expected' in l]
    if (w / '.frg_check.png').exists(): (w / '.frg_check.png').unlink()
    png = w / 'main.png'
    px, mb = {}, None
    if png.exists():
        im = Image.open(png).convert('RGB'); im.save(f.with_suffix('.png')); p = im.load()
        px = {q: p[q] for q in PIX}; mb = round(brightness(im), 4)
        png.unlink()
    w.rmdir()
    return count, failed, px, mb
c, f, p, m = run(REF, 'answer')
print(f'{"the answer":32s} {c}  failing: {f}\n{"":32s} pixels: {p}, mean brightness {m}')
for name, edits in V:
    s = REF
    for a, b in edits:
        assert s.count(a) == 1, (name, a)
        s = s.replace(a, b)
    c, f, p, m = run(s, name)
    print(f'{name:32s} {c}  failing: {f}\n{"":32s} pixels: {p}, mean brightness {m}')

# The numbers the questions use.
w = Path(tempfile.mkdtemp(prefix='frg19-'))
R = H.parent / 'renders'
shot(R / 'ids.frag', w / 'ids.png'); shot(R / 'groups.frag', w / 'groups.png')
shot(H.parent / 'shaders' / 'step-10.frag', w / 'ans.png'); shot(R / 'ramp.frag', w / 'ramp.png')
ids = Image.open(w / 'ids.png').convert('RGB').load(); g = Image.open(w / 'groups.png').convert('RGBA').load()
a = Image.open(w / 'ans.png').convert('RGB').load(); r = Image.open(w / 'ramp.png').convert('RGB').load()
for y in (100, 101):
    print(f'gl_SubgroupInvocationID, row {y}, x 160 to 163:', [round(ids[x, y][0] / 16) for x in range(160, 164)],
          '  x 80 to 83:', [round(ids[x, y][0] / 16) for x in range(80, 84)])
yn = lambda b: 'yes' if b else 'no'   # plain words in the output, not Python's True/False
one = {g[x, y][:3] for x in range(80, 84) for y in (100, 101)}
print('pixels (80 to 83, 100 to 101) share one subgroup:', yn(len(one) == 1), '- its active lanes:', g[80, 100][3],
      '- its neighbours differ:', yn(all(g[q][:3] not in one for q in [(79, 100), (84, 100), (80, 99), (80, 102)])))
print('the answer at (80, 100):', a[80, 100], '  the ramp there:', r[80, 100])
one = {g[x, y][:3] for x in range(200, 204) for y in (100, 101)}
print('pixels (200 to 203, 100 to 101) share one subgroup:', yn(len(one) == 1), '- its active lanes:', g[200, 100][3],
      '- its neighbours differ:', yn(all(g[q][:3] not in one for q in [(199, 100), (204, 100), (200, 99), (200, 102)])))
print('the answer at (200, 100):', a[200, 100], '  the ramp there:', r[200, 100])
print('pixel (256, 53): active lanes in its subgroup', g[256, 53][3], '- the answer there:', a[256, 53])
from PIL import ImageChops
V8 = Image.open(H / 'variants' / 'divided_by_8_0.png').convert('RGB'); VS = Image.open(H / 'variants' / 'divided_by_gl_subgroupsize.png').convert('RGB')
print('divided by 8.0 against divided by gl_SubgroupSize, the two pictures:', 'identical' if ImageChops.difference(V8, VS).getbbox() is None else 'differ')
A = Image.open(H / 'variants' / 'answer.png').convert('RGB').load()
for name in ('divided_by_8_0', 'clusters_of_4_lanes', 'running_totals', 'the_mean_worked_out_x_drawn'):
    q = Image.open(H / 'variants' / (name + '.png')).convert('RGB').load()
    d = [(max(abs(q[x, y][k] - A[x, y][k]) for k in range(3)), g[x, y][3] < 8) for x in range(320) for y in range(200)]
    print(f'{name} against the answer: {sum(1 for v, _ in d if v)} pixels differ ({sum(1 for v, p in d if v and p)} in part-full '
          f'subgroups), by up to {max(v for v, _ in d)} levels; by more than 8 levels: {sum(1 for v, _ in d if v > 8)} '
          f'({sum(1 for v, p in d if v > 8 and p)} in part-full subgroups); by more than 16: {sum(1 for v, _ in d if v > 16)}; in full subgroups by up to '
          f'{max((v for v, p in d if not p), default=0)} levels')
diff = [max(abs(a[x, y][k] - r[x, y][k]) for k in range(3)) for x in range(320) for y in range(200)]
print('the answer against the ramp, the largest change in any channel of any pixel:', max(diff), 'level(s)')
for f in w.iterdir(): f.unlink()
w.rmdir()

# The page's starting declarations (the first code block of its @practice), with the answer's main: they must pass too.
md = (H.parent / 'lesson.md').read_text()
given = md[md.index('\n@practice\n'):].split('```\n')[1]
body = REF[REF.index('void main()'):]
extra = ''.join(l + '\n' for l in REF.splitlines() if l.startswith('#extension'))
src = given.replace('#version 450\n', '#version 450\n' + extra, 1) + '\n' + body
c, f, *_ = run(src, 'the given declarations with the answer main')
print(f'{"the given declarations, answer main":36s} {c}  failing: {f}')
