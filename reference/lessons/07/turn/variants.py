"""Lesson 07's Your turn: each variant is one mistake made in the solution, grid.frag; the grid's checks must fail on
each, with a title that points at the mistake, or the page says it passes. python variants.py COURSE > variants.out
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357) and Mesa 25.2.8's lavapipe, llvmpipe (LLVM
21.1.7, 256 bits). Each check is shadertool.bat, as typed at a prompt, in a scratch folder of its own (--check writes
.frg_check.png where it runs), with the spec and road.vert named by their full paths in the course folder. Maintainer
only: it imports wintools from frgtools, and it is the answer's own file."""
import re, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # variants.out has the same line ends on every system
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
REF = (H / 'grid.frag').read_text()
D = '    vec2 inPixels = inSquares / fwidth(g);'
V = [
    ('a width in squares, right near you', D, '    vec2 inPixels = inSquares / 0.03;'),
    ('a width in squares, right far away', D, '    vec2 inPixels = inSquares / 0.3;'),
    ('fwidth of v_uv, not of v_uv * 8', D, '    vec2 inPixels = inSquares / fwidth(v_uv);'),
    ('fwidth of the distance', D, '    vec2 inPixels = inSquares / fwidth(inSquares);'),
    ('dFdx alone', D, '    vec2 inPixels = inSquares / abs(dFdx(g));'),
    ('dFdy alone', D, '    vec2 inPixels = inSquares / abs(dFdy(g));'),
    ('one side of the line: fract alone', '    vec2 inSquares = min(fract(g), 1.0 - fract(g));', '    vec2 inSquares = fract(g);'),
    ('one direction only', '    float line = max(lines.x, lines.y);', '    float line = lines.x;'),
    ('both at once: min', '    float line = max(lines.x, lines.y);', '    float line = min(lines.x, lines.y);'),
    ('added, not max', '    float line = max(lines.x, lines.y);', '    float line = lines.x + lines.y;'),
    ('two pixels wide', '    vec2 lines = 1.0 - smoothstep(0.0, 1.0, inPixels);', '    vec2 lines = 1.0 - smoothstep(0.0, 2.0, inPixels);'),
    ('a hard edge, with step', '    vec2 lines = 1.0 - smoothstep(0.0, 1.0, inPixels);', '    vec2 lines = 1.0 - step(0.5, inPixels);'),
    ('an if', '    out_color = vec4(mix(floorColor, lineColor, line), 1.0);', '    if (line > 0.5) out_color = vec4(lineColor, 1.0); else out_color = vec4(floorColor, 1.0);'),
    ('noperspective', 'layout(location = 0) in vec2 v_uv;', 'layout(location = 0) noperspective in vec2 v_uv;'),
    ('fwidthFine, not plain fwidth', D, '    vec2 inPixels = inSquares / fwidthFine(g);'),
    ('the colours swapped', '    out_color = vec4(mix(floorColor, lineColor, line), 1.0);', '    out_color = vec4(mix(lineColor, floorColor, line), 1.0);'),
]
def run(src, tag, vert=True):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src, newline='\n')
    cmd = ['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(C / 'shader-specs' / 'lesson07-grid.spec')]
    if vert: cmd += ['--vert', str(C / 'lessons' / 'renders' / '07' / 'road.vert')]
    with tempfile.TemporaryDirectory() as d:
        r = subprocess.run(cmd, cwd=d, capture_output=True, text=True, encoding='utf-8', errors='replace',
                           env=bat_env({'FRG_NO_RECORD': '1'}))
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    return count, failed
c, f = run(REF, 'solution')
print(f'{"the solution":36s} {c}  failing: {f}')
for name, a, b in V:
    assert REF.count(a) == 1, name
    c, f = run(REF.replace(a, b), name)
    print(f'{name:36s} {c}  failing: {f}')
c, f = run(REF, 'solution, run without --vert', vert=False)
print(f'{"the solution, run without --vert":36s} {c}  failing: {f}')

# Coarse derivatives, emulated (the reviewer's method, REVIEW_C finding 1): fwidth rebuilt from the quad's four values
# with subgroupQuadBroadcast, in the fine way and in the four ways a coarse fwidth may pair a quad's pixels. P0 is the
# top-left pixel, P1 top-right, P2 bottom-left, P3 bottom-right. The fwidth check fails by construction in every
# emulation (no OpFwidth), and the fine one also fails the branch-free check (its own ?:).
HEAD = '''#version 450
#extension GL_KHR_shader_subgroup_quad : require
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
vec2 q(vec2 x, uint i) { return subgroupQuadBroadcast(x, i); }
bool right() { return (int(gl_FragCoord.x) & 1) == 1; }
bool bottom() { return (int(gl_FragCoord.y) & 1) == 1; }
vec2 fw(vec2 x) {
    vec2 q0 = q(x, 0u), q1 = q(x, 1u), q2 = q(x, 2u), q3 = q(x, 3u);
    vec2 dx, dy;
    MODE
    return abs(dx) + abs(dy);
}
'''
MODES = [('fine', 'dx = bottom() ? q3 - q2 : q1 - q0; dy = right() ? q3 - q1 : q2 - q0;'),
         ('coarse, both at P0 (Vulkan: should)', 'dx = q1 - q0; dy = q2 - q0;'),
         ('coarse, dx bottom row, dy right column', 'dx = q3 - q2; dy = q3 - q1;'),
         ('coarse, dx top row, dy right column', 'dx = q1 - q0; dy = q3 - q1;'),
         ('coarse, dx bottom row, dy left column', 'dx = q3 - q2; dy = q2 - q0;')]
body = REF[REF.index('void main()'):]
for mode, code in MODES:
    head = HEAD.replace('MODE', code)
    for what, src in (('the solution', body.replace('fwidth(g)', 'fw(g)')),
                      ('fwidth of the distance', body.replace('fwidth(g)', 'fw(inSquares)'))):
        c, f = run(head + src, f'{what}, {mode}')
        print(f'{what + ", " + mode:66s} {c}  failing: {f}')
