"""Lesson 03's Your turn: each variant is one mistake made in the solution, corners.vert and corners.frag, run
against the triangle's checks (shader-specs/lesson03-corners.spec). The page names each one and what the checks say.
python variants.py COURSE > ../renders/turn.out   (the output ships to the learner; this script does not)
Made on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe (the layer and device are printed at the end); each
run is shadertool.bat, as typed at a prompt.

Each run happens in a fresh folder of its own, so the .frg_check.png that --check writes cannot be overwritten by
another run in the course folder at the same time; FRG_NO_RECORD keeps the runs out of the course's progress files."""
import os, re, subprocess, sys, tempfile, warnings
warnings.simplefilter('ignore', DeprecationWarning)   # Pillow's getdata, still right in 13.0
sys.stdout.reconfigure(newline='\n')                  # turn.out has the same line ends on every system
from pathlib import Path
from PIL import Image
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
SPEC = C / 'shader-specs' / 'lesson03-corners.spec'
VERT = (H / 'corners.vert').read_text()
FRAG = (H / 'corners.frag').read_text()
P0, P1, P2 = '    vec2( 0.0,  -0.75),', '    vec2( 0.75,  0.75),', '    vec2(-0.75,  0.25)'
VOUT = '    v_color = colors[gl_VertexIndex];'
FIN = 'layout(location = 0) in vec3 v_color;'
VDECL = 'layout(location = 0) out vec3 v_color;'
FBODY = '    out_color = vec4(v_color, 1.0);      // the blend the rasteriser made for this pixel'
FROMPOS = '''    vec2 p = gl_FragCoord.xy;   // the colour worked out from where the pixel is, not read from the wire
    vec2 a = vec2(128.0, 32.0), b = vec2(224.0, 224.0), c = vec2(32.0, 160.0);
    float d = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
    float w0 = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / d;
    float w1 = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / d;
    out_color = vec4(w0, w1, 1.0 - w0 - w1, 1.0);'''
INPIXELS_DECL = '''vec2 positions[3] = vec2[](
    vec2(128.0,  32.0),
    vec2(224.0, 224.0),
    vec2( 32.0, 160.0)
);'''
# name, [(file, old, new), ...]
V = [
    ('upside down: y as OpenGL has it', [('v', P0, '    vec2( 0.0,   0.75),'), ('v', P1, '    vec2( 0.75, -0.75),'), ('v', P2, '    vec2(-0.75, -0.25)')]),
    ('pixels / 128, without the - 1', [('v', P0, '    vec2( 1.0,   0.25),'), ('v', P1, '    vec2( 1.75,  1.75),'), ('v', P2, '    vec2( 0.25,  1.25)')]),
    ('pixels / 256: 0 to 1 used as clip', [('v', P0, '    vec2( 0.5,   0.125),'), ('v', P1, '    vec2( 0.875, 0.875),'), ('v', P2, '    vec2( 0.125, 0.625)')]),
    ('flat on both sides', [('v', VDECL, 'layout(location = 0) flat out vec3 v_color;'), ('f', FIN, 'layout(location = 0) flat in vec3 v_color;')]),
    ('flat in the fragment shader only', [('f', FIN, 'layout(location = 0) flat in vec3 v_color;')]),
    ('flat in the vertex shader only', [('v', VDECL, 'layout(location = 0) flat out vec3 v_color;')]),
    ('the wire at two locations', [('v', VDECL, 'layout(location = 1) out vec3 v_color;')]),
    ('colours in the other order', [('v', 'vec3[](vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), vec3(0.0, 0.0, 1.0))',
                                       'vec3[](vec3(0.0, 0.0, 1.0), vec3(0.0, 1.0, 0.0), vec3(1.0, 0.0, 0.0))')]),
    ('w = 0', [('v', 'vec4(positions[gl_VertexIndex], 0.0, 1.0)', 'vec4(positions[gl_VertexIndex], 0.0, 0.0)')]),
    ('the colour from gl_FragCoord', [('f', FBODY, FROMPOS)]),
    ('not a mistake: pixels, converted in the shader', [
        ('v', 'vec2 positions[3] = vec2[](\n' + P0 + '   // pixel (128, 32), near the top\n' + P1 + '   // pixel (224, 224), bottom right\n' + P2 + '    // pixel (32, 160), on the left\n);', INPIXELS_DECL),
        ('v', 'vec4(positions[gl_VertexIndex], 0.0, 1.0)', 'vec4(positions[gl_VertexIndex] / 128.0 - 1.0, 0.0, 1.0)')]),
]
PIX = [(128, 44), (212, 214), (44, 158), (128, 138), (174, 128), (200, 64), (64, 224)]
ENV = dict(os.environ, FRG_NO_RECORD='1')
REFPIC = [None]   # the solution's picture, the first one run
def run(vert, frag, tag, own_vert=True):
    base = re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_')
    fv, ff = H / 'variants' / (base + '.vert'), H / 'variants' / (base + '.frag')
    fv.write_text(vert); ff.write_text(frag)
    with tempfile.TemporaryDirectory() as d:
        png = Path(d) / 'out.png'
        vv = ['--vert', str(fv)] if own_vert else []
        h = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(ff)] + vv + ['--headless', '--size', '256', '256',
                            '--out', str(png)], cwd=d, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
        im = Image.open(png).convert('RGB') if png.exists() else None
        px = im.load() if im else None
        whole = None
        if im:
            data = list(im.getdata())
            lit = sum(1 for q in data if sum(q) > 0)
            if REFPIC[0] is None: REFPIC[0] = data
            diff = [max(abs(a - b) for a, b in zip(q, r)) for q, r in zip(data, REFPIC[0])]
            xs = [i % 256 for i, q in enumerate(data) if sum(q) > 0]; ys = [i // 256 for i, q in enumerate(data) if sum(q) > 0]
            sums = [sum(q) for q in data if sum(q) > 0]
            box = f'x {min(xs)} to {max(xs)}, y {min(ys)} to {max(ys)}; r+g+b {min(sums)} to {max(sums)}' if xs else 'nothing lit'
            whole = f'lit pixels {lit} ({box}); differing from the solution {sum(1 for x in diff if x)}, by at most {max(diff)}'
        r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(ff)] + vv + ['--check', str(SPEC)],
                           cwd=d, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    vuids = sorted(set(re.findall(r'VUID-[A-Za-z0-9_-]+', h.stdout + h.stderr + r.stdout + r.stderr)))
    errs = [l.strip() for l in (h.stderr + r.stderr).splitlines() if 'ERROR' in l or 'error:' in l][:3]
    # the validation layer's own words about the stage interface, as far as the first full stop
    said = re.search(r'has a declared Input at Location \d+ Component \d+[^.]*\.', ' '.join((h.stdout + h.stderr).split()))
    if said: errs = [said.group(0)] + errs
    return count, failed, ({p: px[p] for p in PIX} if px else 'no picture'), vuids, errs, r.returncode, whole
def show(name, res):
    c, f, p, v, e, rc, w = res
    print(f'{name:46s} {c}  exit {rc}  failing: {f}')
    print(f'{"":46s} pixels: {p}')
    print(f'{"":46s} {w}')
    if v: print(f'{"":46s} validation: {v}')
    for line in e: print(f'{"":46s} {line[:200]}')
show('the solution', run(VERT, FRAG, 'solution'))
for name, edits in V:
    vert, frag = VERT, FRAG
    for which, a, b in edits:
        src = vert if which == 'v' else frag
        assert src.count(a) == 1, (name, a)
        src = src.replace(a, b)
        if which == 'v': vert = src
        else: frag = src
    show(name, run(vert, frag, name))
show('--vert forgotten: corners.frag alone', run(VERT, FRAG, 'no vert', own_vert=False))
# Which validation layer and which device these runs used, as the Vulkan loader reports them.
info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
layer = re.search(r'^VK_LAYER_KHRONOS_validation .*?(\d+\.\d+\.\d+)\s+version', info, re.M)
device = re.search(r'deviceName\s*=\s*(.*)', info)
print(f"validation layer: VK_LAYER_KHRONOS_validation {layer.group(1) if layer else 'not found'}; "
      f"device: {device.group(1).strip() if device else 'not found'}")
