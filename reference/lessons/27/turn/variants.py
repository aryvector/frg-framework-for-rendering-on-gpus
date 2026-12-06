"""Lesson 27's shader of your own (Step 12): each variant is one mistake made in the answer, shaders/step-12.frag,
alone, run against both of the lesson's specs: shader-specs/lesson27.spec (time 0, texels.png) and
shader-specs/lesson27-far.spec (time 3, texels-6x4.png). The page names each one and says what the checks make of it.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool runs
through the course's shadertool.bat, as a learner runs it, from a temporary folder.
    python3 variants.py COURSE > variants.out"""
import json, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
TOOL = ['cmd', '/c', str(C / 'shadertool.bat')]
SPECS = [('lesson27.spec', 'main'), ('lesson27-far.spec', 'far')]
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
UV = '    vec2 uv = v_uv * 3.0 - 1.0 - pc.u_time;           // -1 to 2 at time 0, scrolling one copy a second'
FLOOR = '    ivec2 t = ivec2(floor(uv * vec2(size)));          // the texel the coordinate lies in'
REP_X = '    t.x = Repeat(t.x, size.x);                        // across: repeat'
MIR_Y = '    t.y = MirroredRepeat(t.y, size.y);                // down: mirrored repeat'
R_LINE = '    int r = int(uint(abs(i)) % uint(n));              // |i| mod n, on unsigned values: defined for every texel number'
BACK = '    return (i < 0 && r != 0) ? n - r : r;             // counted back from the end for a negative i: -1 is n - 1'
REP_BODY = R_LINE + '\n' + BACK
MIRRORED = '    int mirrored = a >= 0 ? a : -(1 + a);             // 0 to n - 1, twice: n - 1 down to 0, then 0 up to n - 1'
TURN = '    return (n - 1) - mirrored;'
MIR_BODY = ('    int a = Repeat(i, 2 * n) - n;                     // -n to n - 1\n' + MIRRORED + '\n' + TURN)
SIZE = '    ivec2 size = textureSize(u_tex, 0);               // 8 by 8 for the first checks\' texture, 6 by 4 for the second'
FETCH = '    out_color = texelFetch(u_tex, t, 0);'
V = [
    ('int() in place of floor', [(FLOOR, '    ivec2 t = ivec2(uv * vec2(size));')]),
    ('clamped, not wrapped', [(REP_X + '\n' + MIR_Y, '    t = clamp(t, ivec2(0), size - 1);')]),
    ('repeat on both axes', [(MIR_Y, '    t.y = Repeat(t.y, size.y);')]),
    ('mirrored repeat on both axes', [(REP_X, '    t.x = MirroredRepeat(t.x, size.x);')]),
    ('the rules swapped: mirror across, repeat down', [(REP_X + '\n' + MIR_Y,
        '    t.x = MirroredRepeat(t.x, size.x);\n    t.y = Repeat(t.y, size.y);')]),
    ('Repeat without r != 0', [(BACK, '    return i < 0 ? n - r : r;')]),
    ('Repeat not counted back', [(REP_BODY, '    return int(uint(abs(i)) % uint(n));')]),
    ('mirror(a) as abs(a)', [(MIRRORED, '    int mirrored = abs(a);')]),
    ('MirroredRepeat not turned round', [(TURN, '    return mirrored;')]),
    ('the scroll left out', [(UV, '    vec2 uv = v_uv * 3.0 - 1.0;')]),
    ('% on int: abs(i) % n', [(R_LINE, '    int r = abs(i) % n;')]),
    ('plain % on a negative number', [(REP_BODY, '    return i % n;')]),
    ('((i % n) + n) % n', [(REP_BODY, '    return ((i % n) + n) % n;')]),
    ('uint(i) % uint(n), no abs', [(REP_BODY, '    return int(uint(i) % uint(n));')]),
    ('wrap A: i < 0 ? i + n : i % n, on uint', [(REP_BODY, '    return i < 0 ? i + n : int(uint(i) % uint(n));')]),
    ('wrap B: one mirror only', [(MIR_BODY, '    return i < 0 ? -(1 + i) : (i >= n ? 2 * n - 1 - i : i);')]),
    ('a hard-coded 8', [(SIZE, '    ivec2 size = ivec2(8, 8);')]),
    ('size.x and size.y swapped', [(REP_X + '\n' + MIR_Y,
        '    t.x = Repeat(t.x, size.y);\n    t.y = MirroredRepeat(t.y, size.x);')]),
    ('the coordinate wrapped in floats', [(FLOOR + '\n' + REP_X + '\n' + MIR_Y,
        '    uv = vec2(fract(uv.x), 1.0 - abs(mod(uv.y, 2.0) - 1.0));\n'
        '    ivec2 t = ivec2(floor(uv * vec2(size)));')]),
    ('texture() with the bound sampler', [(FETCH, '    out_color = texture(u_tex, uv);')]),
    ('textureGather', [(FETCH, '    out_color = textureGather(u_tex, uv, 0);')]),
]
PIX = {'main': [(85, 85), (155, 155), (75, 85), (165, 85), (5, 85), (85, 75), (85, 5), (85, 165), (85, 235), (235, 5)],
       'far': [(6, 229), (233, 9), (233, 229), (125, 125)]}
OUTDIR = H / 'variants'; OUTDIR.mkdir(exist_ok=True)
def run(src, tag, spec, which):
    w = Path(tempfile.mkdtemp(prefix='v27-'))
    name = re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + ('' if which == 'main' else '_far')
    (w / 'yours.frag').write_text(src)
    r = subprocess.run(TOOL + ['--file', 'yours.frag', '--check', str(C / 'shader-specs' / spec)], cwd=w,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing')[0] + 'passing' for l in out if 'passing' in l), '? ' + (r.stdout + r.stderr)[-300:])
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    shutil.copy(w / 'yours.frag', OUTDIR / f'{name}.frag')
    px, d = {}, None
    if (w / '.frg_check.png').exists():
        shutil.copy(w / '.frg_check.png', OUTDIR / f'{name}.png')
        im = Image.open(w / '.frg_check.png').convert('RGB').load()
        px = {p: im[p] for p in PIX[which]}
        ans = OUTDIR / ('answer.png' if which == 'main' else 'answer_far.png')
        a = Image.open(ans).convert('RGB').load()
        d = sum(im[x, y] != a[x, y] for x in range(240) for y in range(240))
    shutil.rmtree(w)
    return count, failed, px, d
def show(tag, src):
    print(f'== {tag}')
    for spec, which in SPECS:
        c, f, p, d = run(src, tag, spec, which)
        print(f'  {spec}: {c}')
        for x in f: print(f'    FAILED  {x}')
        print('    pixels: ' + '  '.join(f'({a}, {b}) {v}' for (a, b), v in p.items()))
        if d is not None and tag != 'the answer': print(f'    pixels that differ from the answer\'s picture: {d} of 57600')
for f in ('answer.png', 'answer_far.png'):
    if (OUTDIR / f).exists(): (OUTDIR / f).unlink()
# the answer first: its pictures are what the others are compared with
for spec, which in SPECS:
    run(REF, 'answer', spec, which)
show('the answer', REF)
for name, edits in V:
    src = REF
    for a, b in edits:
        assert src.count(a) == 1, (name, a)
        src = src.replace(a, b)
    show(name, src)

# The answer against the GPU's own sampler (texture(), REPEAT across and MIRRORED_REPEAT down) in both scenes.
GPU = REF[:REF.index('// i mod n')] + 'void main()\n{\n' + UV + '\n    out_color = texture(u_tex, uv);\n}\n'
print('== the answer against the GPU\'s own sampler, REPEAT across and MIRRORED_REPEAT down, the whole picture')
for tex, time, ans in (('texels.png', '0', 'answer.png'), ('texels-6x4.png', '3', 'answer_far.png')):
    w = Path(tempfile.mkdtemp(prefix='v27g-')); (w / 'g.frag').write_text(GPU)
    r = subprocess.run(TOOL + ['--file', 'g.frag', '--headless', '--size', '240', '240', '--time', time,
                    '--out', str(w / 'g.png'), '--texture', str(C / 'shader-specs' / tex), '--filter', 'nearest', '--no-mips',
                    '--address', 'repeat', 'mirror', '--strict'], cwd=w, capture_output=True, text=True, encoding='utf-8',
                       errors='replace', env=ENV)
    assert r.returncode == 0, r.stdout + r.stderr   # --strict: non-zero on any validation error
    g = Image.open(w / 'g.png').convert('RGB').load(); a = Image.open(OUTDIR / ans).convert('RGB').load()
    n = sum(g[x, y] != a[x, y] for x in range(240) for y in range(240))
    print(f'  {tex} at time {time}: {n} of 57600 pixels differ')
    shutil.rmtree(w)
# which validation layer ran: the library the loader loaded for one --check run, and its manifest's version
w = Path(tempfile.mkdtemp(prefix='v27l-')); (w / 'yours.frag').write_text(REF)
r = subprocess.run(TOOL + ['--file', 'yours.frag', '--check', str(C / 'shader-specs' / 'lesson27.spec')], cwd=w,
                   capture_output=True, text=True, encoding='utf-8', errors='replace', env={**ENV, 'VK_LOADER_DEBUG': 'layer'})
shutil.rmtree(w)
lib = next((l.split('Loading layer library ')[1].strip() for l in (r.stdout + r.stderr).splitlines()
            if 'Loading layer library' in l and 'khronos_validation' in l), None)
if lib:
    man = Path(re.sub(r'\.dll$', '.json', lib.replace('\\.\\', '\\')))
    where = "the Vulkan SDK's" if 'VulkanSDK' in man.parts else str(man.parent)   # the folder the loader found it in
    print(f"== validation layer: {json.loads(man.read_text())['layer']['api_version']} ({man.name}, {where})")
else:
    print('== validation layer: the loader loaded none')
