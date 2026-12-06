"""Lesson 131: the reference app's trace.comp with other rotations and hashes, the reference app's mistakes with 20 of
    them, and changes the size of a rounding. It needs the maintainer's files: a scratch course with the reference engine,
    as run_reference_apps.sh builds it, with the reference app (/tmp/bundle/reference_apps/lesson131) in apps/lesson131,
    already built there by ./RunApps.sh 131. The built app is run directly, one frame a case (it loads its two shaders
    when it runs, so a change to them needs no rebuild), and each frame is checked as RunApps' stage 5 checks it:
    shadertool --check-image with the lesson's expected.spec, given as SPEC.
    The rotations: the reference app's, then Lesson 126's 55 others (its measure126.cpp's generator, seed 126: the same
    Hash fed other multiples of the pixel's x and y), then eight other hashes: 64. Each mistake runs with 20 of them:
    the reference app's, rotations 1 to 11 and the eight other hashes. The values: the region (45, 54) to (55, 58), its
    mean and spread of (r + g + b) / (3 x 255), as shadertool takes them; the red byte at (73, 57), (36, 45), (64, 19).
    python3 rotations.py SCRATCH_COURSE SPEC > rotations.out"""
import re, subprocess, sys
from pathlib import Path
from PIL import Image
W = Path(sys.argv[1]); SPEC = Path(sys.argv[2]).resolve(); APP = W / 'apps' / 'lesson131'
ROT = 'vec2 rotate = vec2(Hash(uint(px.x) * 1973u + uint(px.y) * 9277u), Hash(uint(px.x) * 26699u + uint(px.y) * 3181u)) * 2.3283064365386963e-10;'
PCG = 'uint Pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }\n'
ONE = """  vec2 u = fract(vec2(0.5, 0.0) + rotate);
  float r = sqrt(u.x), phi = 6.2831853 * u.y;
  vec3 d = vec3(r * cos(phi), r * sin(phi), sqrt(1.0 - u.x));   // cosine-weighted about the normal, +z
  rayQueryEXT a;
  rayQueryInitializeEXT(a, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, hit, 0.001, d, 0.3);
  while (rayQueryProceedEXT(a)) {}
  g.ao[k] = rayQueryGetIntersectionTypeEXT(a, true) == gl_RayQueryCommittedIntersectionNoneEXT ? 1.0 : 0.0;
"""
SIXTEEN = """  int open = 0;
  for (int i = 0; i < 16; ++i) {
    vec2 u = fract(vec2((float(i) + 0.5) / 16.0, float(bitfieldReverse(uint(i))) * 2.3283064365386963e-10) + rotate);
    float r = sqrt(u.x), phi = 6.2831853 * u.y;
    vec3 d = vec3(r * cos(phi), r * sin(phi), sqrt(1.0 - u.x));
    rayQueryEXT a;
    rayQueryInitializeEXT(a, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, hit, 0.001, d, 0.3);
    while (rayQueryProceedEXT(a)) {}
    if (rayQueryGetIntersectionTypeEXT(a, true) == gl_RayQueryCommittedIntersectionNoneEXT) ++open;
  }
  g.ao[k] = float(open) / 16.0;
"""
seed = 126
def nxt():
    global seed
    seed = (seed * 1664525 + 1013904223) & 0xffffffff
    return (seed >> 1) | 1
rotations = [("the reference app's", [])]
for k in range(1, 56):
    a, b, c, d, e = nxt(), nxt(), nxt(), nxt(), nxt()
    rotations.append((f'rotation {k}', [('trace.comp', ROT, f'vec2 rotate = vec2(Hash(uint(px.x) * {a}u + uint(px.y) * {b}u + {e}u), Hash(uint(px.x) * {c}u + uint(px.y) * {d}u)) * 2.3283064365386963e-10;')]))
for k, (a, b) in enumerate([(1, 128), (1, 4096), (7, 1031), (13, 977)]):
    rotations.append((f'PCG hash {k + 1}: of x * {a} + y * {b}, and of that again', [('trace.comp', 'uint Hash(uint x)', PCG + 'uint Hash(uint x)'),
        ('trace.comp', ROT, f'vec2 rotate = vec2(Pcg(uint(px.x) * {a}u + uint(px.y) * {b}u), Pcg(Pcg(uint(px.x) * {a}u + uint(px.y) * {b}u))) * 2.3283064365386963e-10;')]))
rotations += [
    ('one Hash of the index, its two halves', [('trace.comp', ROT, 'uint h = Hash(uint(px.y) * 128u + uint(px.x)); vec2 rotate = vec2(float(h & 0xFFFFu), float(h >> 16u)) / 65536.0;')]),
    ('Hash of the index, then Hash of that', [('trace.comp', ROT, 'uint h0 = Hash(uint(px.y) * 128u + uint(px.x)); vec2 rotate = vec2(h0, Hash(h0)) * 2.3283064365386963e-10;')]),
    ('Hash of x + 1973 y and of x + 9277 y', [('trace.comp', ROT, 'vec2 rotate = vec2(Hash(uint(px.x) + uint(px.y) * 1973u), Hash(uint(px.x) + uint(px.y) * 9277u)) * 2.3283064365386963e-10;')]),
    ('Hash of the index and of the index + 16384', [('trace.comp', ROT, 'vec2 rotate = vec2(Hash(uint(px.y) * 128u + uint(px.x)), Hash(uint(px.y) * 128u + uint(px.x) + 16384u)) * 2.3283064365386963e-10;')]),
]
TWENTY = rotations[:12] + rotations[56:]
mistakes = [
    ('no filter: radius 0', [('shader.comp', 'pc.radius', '0')]),
    ('a plain Gaussian filter: the edge flag 0', [('shader.comp', 'pc.edges != 0u', 'false')]),
    ('the same direction at every pixel', [('trace.comp', 'vec2 u = fract(vec2(0.5, 0.0) + rotate);', 'vec2 u = vec2(0.5, 0.0);')]),
    ('the occlusion ray from tmin 0', [('trace.comp', 'hit, 0.001, d, 0.3', 'hit, 0.0, d, 0.3')]),
    ("the instance's own index for its custom index", [('trace.comp', 'rayQueryGetIntersectionInstanceCustomIndexEXT(q, true) * 2u', 'uint(rayQueryGetIntersectionInstanceIdEXT(q, true)) * 2u')]),
    ('the edge-aware filter of radius 8', [('shader.comp', 'pc.radius', '8')]),
    ('the depth factor left out', [('shader.comp', '        w *= exp(-abs(g.depth[j] - g.depth[k]) / (0.02 * g.depth[k]));        // a depth step\n', '')]),
    ('a sigma of the radius, not half of it', [('shader.comp', 'sigma = max(float(pc.radius) * 0.5, 0.5);', 'sigma = max(float(pc.radius), 0.5);')]),
    ('the occlusion ray to tmax 100', [('trace.comp', 'hit, 0.001, d, 0.3', 'hit, 0.001, d, 100.0')]),
    ("sixteen occlusion rays, Lesson 126's", [('trace.comp', ONE, SIXTEEN)]),
]
ONE_RAY = 'rayQueryInitializeEXT(a, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, hit, 0.001, d, 0.3);'
roundings = [
    ('the occlusion ray from tmin 0.0011, not 0.001', [('trace.comp', 'hit, 0.001, d, 0.3', 'hit, 0.0011, d, 0.3')]),
    ('the occlusion ray to tmax 0.3001, not 0.3', [('trace.comp', 'hit, 0.001, d, 0.3', 'hit, 0.001, d, 0.3001')]),
    ('its direction normalised once more', [('trace.comp', ONE_RAY, ONE_RAY.replace(' d, 0.3', ' normalize(d), 0.3'))]),
    ('2 pi written 6.283185307179586', [('trace.comp', 'phi = 6.2831853 * u.y', 'phi = 6.283185307179586 * u.y')]),
    ("the camera's k written 0.5773502691896258", [('trace.comp', 'p.x * 0.57735027, -p.y * 0.57735027', 'p.x * 0.5773502691896258, -p.y * 0.5773502691896258')]),
]
orig = {f: (APP / f).read_text() for f in ('trace.comp', 'shader.comp')}
def run(pairs):
    t = dict(orig)
    for f, a, b in pairs:
        assert t[f].count(a) >= 1, a
        t[f] = t[f].replace(a, b)
    for f in t: (APP / f).write_text(t[f])
    out = W / 'rotation.png'
    r = subprocess.run([str(APP / 'build' / 'app'), '--out', str(out)], capture_output=True, text=True)
    if r.returncode: return None
    c = subprocess.run(['./shadertool.sh', '--check-image', str(out), '--spec', str(SPEC)], cwd=W, capture_output=True, text=True).stdout
    m = re.search(r'(\d+) of (\d+) passing', c)
    fails = [l.strip() for l in c.splitlines() if l.strip().startswith('FAILED')]
    im = Image.open(out).convert('RGB')
    b = [sum(im.getpixel((x, y))) / (3 * 255) for y in range(54, 58) for x in range(45, 55)]
    mean = sum(b) / len(b); spread = max(0.0, sum(v * v for v in b) / len(b) - mean * mean) ** 0.5
    red = [im.getpixel(p)[0] for p in ((73, 57), (36, 45), (64, 19))]
    return int(m.group(1)), int(m.group(2)), mean, spread, red, [f.replace('FAILED', '').strip() for f in fails]
def line(name, v):
    if v is None: return f'{name}: the app failed'
    ok, tot, mean, spread, red, fails = v
    return f'{name:60s} {ok} of {tot}  {mean:.4f}  {spread:.4f}  {red[0]:3d}  {red[1]:3d}  {red[2]:3d}  ' + ('; '.join(fails) or '-')
def summary(name, vs):
    good = [v for v in vs if v]
    passing = sum(1 for v in good if v[0] == v[1])
    rng = lambda xs, f: f.format(min(xs)) + '..' + f.format(max(xs))
    print(f'  {name}: {passing} of {len(vs)} pass all checks; mean {rng([v[2] for v in good], "{:.4f}")}, spread {rng([v[3] for v in good], "{:.4f}")}, '
          f'(73,57) {rng([v[4][0] for v in good], "{}")}, (36,45) {rng([v[4][1] for v in good], "{}")}, (64,19) {rng([v[4][2] for v in good], "{}")}')
try:
    print('the checks of expected.spec, and: the region (45, 54) to (55, 58), its mean and spread; the red byte at (73, 57), (36, 45), (64, 19)')
    print(f'{"case":60s} checks  mean    spread  (73,57) (36,45) (64,19)  failing')
    print('64 rotations and hashes, the shaders right:')
    correct = []
    for name, pairs in rotations:
        v = run(pairs); correct.append(v); print(line(name, v))
    groups = [('the 64 right ones', correct)]
    for mname, mpairs in mistakes:
        print(f'{mname}, with 20 of the rotations and hashes:')
        vs = []
        for name, pairs in TWENTY:
            v = run(pairs + mpairs); vs.append(v); print(line('  ' + name, v))
        groups.append((mname, vs))
    print('changes the size of a rounding, to the reference app\'s trace.comp:')
    for name, pairs in roundings:
        print(line(name, run(pairs)))
    print('summary:')
    for name, vs in groups: summary(name, vs)
finally:
    for f, t in orig.items(): (APP / f).write_text(t)
