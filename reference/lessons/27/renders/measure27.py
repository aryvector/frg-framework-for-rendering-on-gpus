"""Lesson 27's measurements: each sample is one pixel of a small headless render, read back from its PNG.

The texture is shader-specs/texels.png, 8 x 8: the texel in column i, row j is rgb(16 + 32 i, 16 + 32 j, 96), so a
pixel's red says which column was read and its green which row. Opaque black is the border colour.
Run on Windows 11 with the Vulkan SDK 1.4.357 (glslangValidator, spirv-dis, the validation layer) and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`. shadertool runs through the course's shadertool.bat, as a learner runs it, from a
temporary folder. Not in your copy: it reads the answer, ../shaders/step-12.frag, and the maintainer's tools.
    python3 measure27.py COURSE > make.out"""
import json, os, re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
from wintools import bat_env

COURSE = Path(sys.argv[1]).resolve()
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
TEX = COURSE / 'shader-specs' / 'texels.png'
WORK = Path(tempfile.mkdtemp(prefix='m27-'))

def st(*args, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result."""
    return subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                          text=True, encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
HEAD = """#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
"""

def render(body, w, h, filt='nearest', address=('repeat', 'repeat'), name='m'):
    src = WORK / f'{name}.frag'
    src.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', src, '--headless', '--strict', '--size', w, h, '--texture', TEX, '--filter', filt, '--no-mips',
           '--address', *address, '--out', out)
    if r.returncode != 0:
        print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB')

def texel(rgb):
    """'c,r' for a texel's colour, '-' for the border, the raw colour otherwise."""
    r, g, b = rgb
    if rgb == (0, 0, 0): return '-'
    if b == 96 and (r - 16) % 32 == 0 and (g - 16) % 32 == 0: return f'{(r - 16) // 32},{(g - 16) // 32}'
    return f'rgb{rgb}'

print('== where (0, 0) is: uv = v_uv, 80 x 80, 10 pixels a texel; the texel (column,row) read')
im = render('void main() { out_color = texture(u_tex, v_uv); }', 80, 80)
for label, (x, y) in [('top-left pixel', (5, 5)), ('top-right pixel', (75, 5)), ('bottom-left pixel', (5, 75))]:
    print(f'  {label:18s} ({x}, {y}): texel {texel(im.getpixel((x, y)))}')
print('  the same with uv.y = 1 - uv.y (a coordinate made for a bottom-left origin):')
im = render('void main() { out_color = texture(u_tex, vec2(v_uv.x, 1.0 - v_uv.y)); }', 80, 80, name='flip')
for label, (x, y) in [('top-left pixel', (5, 5)), ('bottom-left pixel', (5, 75))]:
    print(f'  {label:18s} ({x}, {y}): texel {texel(im.getpixel((x, y)))}')

print('== the five modes: s from -1 to 2 across 240 pixels; the column read every 10 pixels')
for m in ['repeat', 'mirror', 'clamp', 'border', 'mirrorclamp']:
    im = render('void main() { out_color = texture(u_tex, v_uv * 3.0 - 1.0); }', 240, 240, address=(m, m), name=m)
    cols = [texel(im.getpixel((5 + 10 * c, 85))) for c in range(24)]
    cols = [c.split(',')[0] for c in cols]
    print(f'  {m:12s} ' + ' '.join(cols[:8]) + ' | ' + ' '.join(cols[8:16]) + ' | ' + ' '.join(cols[16:]))

print('== nearest at the edges between texels: s = k / 8 exactly, t = 0.5 / 8; column read')
body = 'void main() { float u = floor(gl_FragCoord.x) / 8.0; out_color = texture(u_tex, vec2(u, 0.0625)); }'
for m in ['repeat', 'clamp']:
    im = render(body, 9, 1, address=(m, m), name='edge' + m)
    print(f'  {m:7s} ' + '  '.join(f'k={k}: {texel(im.getpixel((k, 0))).split(",")[0]}' for k in range(9)))

print('== linear, row 0: s at a centre, (i + 0.5) / 8, or at an edge, i / 8; the red read')
body = ('void main() { int k = int(gl_FragCoord.x); float u = (k % 2 == 0) ? (float(k / 2) + 0.5) / 8.0 : float(k / 2 + 1) / 8.0;'
        ' out_color = texture(u_tex, vec2(u, 0.0625)); }')
im = render(body, 8, 1, filt='linear', name='lin')
print('  centre of column 0: red', im.getpixel((0, 0))[0], '  (column 0 is 16)')
print('  edge 1/8, between 0 and 1: red', im.getpixel((1, 0))[0], '  (16 and 48: halfway is 32)')
print('  centre of column 3: red', im.getpixel((6, 0))[0], '  (column 3 is 112)')
print('  edge 4/8, between 3 and 4: red', im.getpixel((7, 0))[0], '  (112 and 144: halfway is 128)')
body = 'void main() { out_color = texture(u_tex, vec2(0.0, 0.0625)); }'
for m in ['repeat', 'clamp']:
    im = render(body, 1, 1, filt='linear', address=(m, m), name='zero' + m)
    print(f'  s = 0 exactly, {m:6s}: red', im.getpixel((0, 0))[0])

print('== % and mod of a negative number at run time (from gl_FragCoord, so not folded)')
body = ('void main() { int i = int(gl_FragCoord.x) - 1; int r = i % 8; float f = mod(float(i), 8.0);'
        ' out_color = vec4(float(r + 128) / 255.0, f / 255.0, 0.0, 1.0); }')
im = render(body, 1, 1, name='mod')
r, g, _ = im.getpixel((0, 0))
print(f'  i = -1:  i % 8 = {r - 128}   mod(float(i), 8.0) = {g}')

print('== i from -9 to 9: i % 8 on the course\'s compiler and GPU, and the lesson\'s Repeat')
body = ('int Repeat(int i, int n) { int r = int(uint(abs(i)) % uint(n)); return (i < 0 && r != 0) ? n - r : r; }\n'
        'void main() { int i = int(gl_FragCoord.x) - 9; out_color = vec4(float((i % 8) + 128) / 255.0, float(Repeat(i, 8)) / 255.0, 0.0, 1.0); }')
im = render(body, 19, 1, name='repeat')
print('  i        ' + ' '.join(f'{x - 9:3d}' for x in range(19)))
print('  i % 8    ' + ' '.join(f'{im.getpixel((x, 0))[0] - 128:3d}' for x in range(19)))
print('  Repeat   ' + ' '.join(f'{im.getpixel((x, 0))[1]:3d}' for x in range(19)))

print('== textureSize(u_tex, 0):', end=' ')
im = render('void main() { ivec2 s = textureSize(u_tex, 0); out_color = vec4(vec2(s) / 255.0, 0.0, 1.0); }', 1, 1, name='size')
print(im.getpixel((0, 0))[:2])

print('== texelFetch outside the image (Vulkan 1.3: an invalid texel, value undefined); RGBA:')
body = 'void main() { int c = int(gl_FragCoord.x) - 1; out_color = texelFetch(u_tex, ivec2(c, 0), 0); }'
src = WORK / 'fetch.frag'
src.write_text(HEAD + body)
out = WORK / 'fetch.png'
r = st('--file', src, '--headless', '--strict', '--size', 10, 1, '--texture', TEX, '--filter', 'nearest', '--no-mips',
       '--out', out)
print('  shadertool exit', r.returncode, '(--strict: non-zero on any validation error)')
im = Image.open(out).convert('RGBA')
for c in (0, 1, 8, 9):
    print(f'  c = {c - 1:2d}: {im.getpixel((c, 0))}')

print('== what glslang makes of i % 8 and mod(float(i), 8.0) (spirv-dis of the -1 % 8 shader)')
spv = WORK / 'mod.spv'
subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(WORK / 'mod.frag'), '-o', str(spv)], capture_output=True, check=True)
dis = subprocess.run(['spirv-dis', str(spv)], capture_output=True, text=True, check=True).stdout
print('  ' + '\n  '.join(l.strip() for l in dis.splitlines() if 'Mod ' in l or 'Rem ' in l))

print('== branches in the answer\'s SPIR-V (step-12.frag): OpBranchConditional', end=' ')
spv = WORK / 'answer.spv'
subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(Path(__file__).resolve().parents[1] / 'shaders' / 'step-12.frag'),
                '-o', str(spv)], capture_output=True, check=True)
dis = subprocess.run(['spirv-dis', str(spv)], capture_output=True, text=True, check=True).stdout
print(f"{sum(1 for l in dis.splitlines() if 'OpBranchConditional' in l)}, OpSelect {sum(1 for l in dis.splitlines() if 'OpSelect ' in l)}")

print('== the answer against texture() with REPEAT across, MIRRORED_REPEAT down, 240 x 240')
mine = WORK / 'mine.png'
r = st('--file', Path(__file__).resolve().parents[1] / 'shaders' / 'step-12.frag', '--headless', '--strict',
       '--size', 240, 240, '--texture', TEX, '--filter', 'nearest', '--no-mips', '--address', 'clamp', 'clamp', '--out', mine)
assert r.returncode == 0, r.stdout + r.stderr
gpu = render('void main() { out_color = texture(u_tex, v_uv * 3.0 - 1.0); }', 240, 240, address=('repeat', 'mirror'), name='gpu')
a, b = Image.open(mine).convert('RGB'), gpu
diff = sum(1 for y in range(240) for x in range(240) if a.getpixel((x, y)) != b.getpixel((x, y)))
print(f'  pixels that differ: {diff} of {240 * 240}')

print('== two wraps that go wrong further out (n = 8): the checks, and i = -17 and 24')
ANSWER = (Path(__file__).resolve().parents[1] / 'shaders' / 'step-12.frag').read_text()
WRONG = {
    'A': ('Repeat as  i < 0 ? i + n : i % n',
          '    int r = int(uint(abs(i)) % uint(n));              // |i| mod n, on unsigned values: defined for every texel number\n'
          '    return (i < 0 && r != 0) ? n - r : r;             // counted back from the end for a negative i: -1 is n - 1',
          '    return i < 0 ? i + n : int(uint(i) % uint(n));'),
    'B': ('MirroredRepeat as  i < 0 ? -(1 + i) : (i >= n ? 2 * n - 1 - i : i)',
          '    int a = Repeat(i, 2 * n) - n;                     // -n to n - 1\n'
          '    int mirrored = a >= 0 ? a : -(1 + a);             // 0 to n - 1, twice: n - 1 down to 0, then 0 up to n - 1\n'
          '    return (n - 1) - mirrored;',
          '    return i < 0 ? -(1 + i) : (i >= n ? 2 * n - 1 - i : i);'),
}
counts = {}
for key, (label, old, new) in WRONG.items():
    assert ANSWER.count(old) == 1, key
    print(f'  {key}: {label}')
    src = WORK / f'wrong{key}.frag'
    src.write_text(ANSWER.replace(old, new))
    counts[key] = []
    for spec in ('lesson27.spec', 'lesson27-far.spec'):
        r = st('--file', src, '--check', COURSE / 'shader-specs' / spec)
        counts[key].append(next(l.strip().split('passing')[0] + 'passing' for l in (r.stdout + r.stderr).splitlines() if 'passing' in l))
print('  each as the only change to shaders/step-12.frag, against shader-specs/lesson27.spec and lesson27-far.spec:')
for key in counts: print(f'  {key}  {counts[key][0]:20s} {counts[key][1]}')
body = ('int Repeat(int i, int n) { int r = int(uint(abs(i)) % uint(n)); return (i < 0 && r != 0) ? n - r : r; }\n'
        'int Mirrored(int i, int n) { int a = Repeat(i, 2 * n) - n; int m = a >= 0 ? a : -(1 + a); return (n - 1) - m; }\n'
        'int A(int i, int n) { return i < 0 ? i + n : int(uint(i) % uint(n)); }\n'
        'int B(int i, int n) { return i < 0 ? -(1 + i) : (i >= n ? 2 * n - 1 - i : i); }\n'
        'void main() { int i = int(gl_FragCoord.x) == 0 ? -17 : 24; bool m = int(gl_FragCoord.y) == 1;'
        ' int lesson = m ? Mirrored(i, 8) : Repeat(i, 8); int wrong = m ? B(i, 8) : A(i, 8);'
        ' out_color = vec4(float(lesson + 128) / 255.0, float(wrong + 128) / 255.0, 0.0, 1.0); }')
src = WORK / 'far.frag'
src.write_text(HEAD + body)
out = WORK / 'far.png'
r = st('--file', src, '--headless', '--strict', '--size', 2, 2, '--texture', TEX, '--filter', 'nearest', '--no-mips',
       '--out', out)
assert r.returncode == 0, r.stdout + r.stderr
im = Image.open(out).convert('RGB')
print('  i                              -17   24')
for name, y, c in [('Repeat, the lesson\'s', 0, 0), ('A', 0, 1), ('MirroredRepeat, the lesson\'s', 1, 0), ('B', 1, 1)]:
    print(f'  {name:29s}' + ''.join(f'{im.getpixel((x, y))[c] - 128:5d}' for x in range(2)))
# which validation layer ran: the library the loader loaded for the last --strict render, and its manifest's version
r = st('--file', src, '--headless', '--strict', '--size', 2, 2, '--texture', TEX, '--filter', 'nearest', '--no-mips',
       '--out', out, extra={'VK_LOADER_DEBUG': 'layer'})
lib = next((l.split('Loading layer library ')[1].strip() for l in (r.stdout + r.stderr).splitlines()
            if 'Loading layer library' in l and 'khronos_validation' in l), None)
if lib:
    man = Path(re.sub(r'\.dll$', '.json', lib.replace('\\.\\', '\\')))
    if sys.platform != 'win32': man = Path('/usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json')   # Linux's loader gives the library's name alone
    where = "the Vulkan SDK's" if 'VulkanSDK' in man.parts else str(man.parent)   # the folder the loader found it in
    print(f"== validation layer: {json.loads(man.read_text())['layer']['api_version']} ({man.name}, {where})")
else:
    print('== validation layer: the loader loaded none')
