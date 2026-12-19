"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lessonNN) and a scratch course with the
    reference engine on which RunApps has built that app once. A learner's course has neither; this script is here so
    that what the page cites can be read.
    How much the picture's checks move with the random stream: the reference app's shader.comp with the frame index its
    PixelRng is seeded with set to 1, 2, ..., N in turn (each another stream of numbers), the app run as
    RunApps' stage 4 runs it (synchronisation validation on), and every image check of expected.spec read from the
    picture as shadertool reads it: a pixel check's red, green and blue; a region's mean brightness, (r + g + b) / 3 / 255
    a pixel, and its standard deviation over the region's pixels. A learner's own shader draws its numbers in its own order, so its stream is another one again: the spread
    over these N streams is how far a correct shader's numbers can move from the reference's.
    "No validation message" in what it prints means no line with "Validation Error" and none with "SYNC-HAZARD", the
    two stage 4 of RunApps fails on (a "Validation Warning" passes there, and is not looked for here).
    python3 streams.py SCRATCH_COURSE LESSON N [VARIANT ...] > streams.out
    VARIANT: a name from VARIANTS below (default: the reference shader alone)."""
import math, os, re, subprocess, sys
from pathlib import Path
from PIL import Image
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

W = Path(sys.argv[1]).resolve(); N = int(sys.argv[2]); STREAMS = int(sys.argv[3]); WANT = sys.argv[4:]
REF = Path(f'{REF_DIR}/reference_apps/lesson{N}')
APP = W / 'apps' / f'lesson{N}'
SEED = 'PixelRng(uint(px.x), uint(px.y), uint(size.x), 0u)'

STORE = "  imageStore(frame, px, vec4(vec3(sum / float(pc.samples)), 1.0));"
# A GPU may store a value between two 8-bit levels as either of them ("Implementations should round to nearest"): these
# two variants store every pixel already rounded down, or up, to a level, as a GPU that truncates or rounds up would.
ROUNDED = {'the store rounded down, as a GPU that truncates': [(STORE, STORE.replace("vec3(sum / float(pc.samples))", "vec3(floor(sum / float(pc.samples) * 255.0) / 255.0)"))],
           'the store rounded up, as a GPU that rounds up': [(STORE, STORE.replace("vec3(sum / float(pc.samples))", "vec3(ceil(sum / float(pc.samples) * 255.0) / 255.0)"))]}
VARIANTS = {
    141: {
        'reference': [],
        '32 pairs pushed, not 16': [('main.cpp', "const uint32_t pushed[2] = {1u, 16u};", "const uint32_t pushed[2] = {1u, 32u};")],
        'MIS left out: the two samples averaged, each over its own pdf':
            [("      sum += g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w1.y)) + g2 / (PdfBrdf(k, w2.y) + PdfLight(k, w2.y));",
              "      sum += 0.5 * (g1 / PdfBrdf(k, w1.y) + g2 / PdfLight(k, w2.y));")],
        "the power heuristic, Veach's other weighting":
            [("      sum += g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w1.y)) + g2 / (PdfBrdf(k, w2.y) + PdfLight(k, w2.y));",
              "      { const float a1 = PdfBrdf(k, w1.y), b1 = PdfLight(k, w1.y), a2 = PdfBrdf(k, w2.y), b2 = PdfLight(k, w2.y);\n"
              "        sum += g1 * a1 / (a1 * a1 + b1 * b1) + g2 * b2 / (a2 * a2 + b2 * b2); }")],
        "MIS: the other pdf taken at the other sample's direction":
            [("      sum += g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w1.y)) + g2 / (PdfBrdf(k, w2.y) + PdfLight(k, w2.y));",
              "      sum += g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w2.y)) + g2 / (PdfBrdf(k, w1.y) + PdfLight(k, w2.y));")],
        "the lobe's directions cosine-weighted, the pdf still the lobe's":
            [("const vec3 w1 = firstFromLobe ? Around(pow(1.0 - NextFloat(state), 1.0 / (k.n + 1.0))", "const vec3 w1 = firstFromLobe ? Around(sqrt(1.0 - NextFloat(state))"),
             ("const vec3 w2 = secondFromLobe ? Around(pow(1.0 - NextFloat(state), 1.0 / (k.n + 1.0))", "const vec3 w2 = secondFromLobe ? Around(sqrt(1.0 - NextFloat(state))")],
        "the lobe's pdf normalised with n":
            [("return (k.n + 1.0) / (2.0 * kPi) * pow(mu, k.n); }", "return k.n / (2.0 * kPi) * pow(mu, k.n); }")],
    },
    142: {
        'reference': [],
        'band D with 1 sure bounce': [("k >= (band == 2u ? 0u : 3u)", "k >= (band == 2u ? 0u : 1u)")],
        'bands C and D stopped after 64 bounces, as band B (no roulette)':
            [("      if (band == 1u && k >= 64u) break;", "      if (band >= 1u && k >= 64u) break;")],
    },
    143: {
        'reference': [],
        '16 paths pushed, not 256': [('main.cpp', "const uint32_t pushed[2] = {1u, 256u};", "const uint32_t pushed[2] = {1u, 16u};")],
        "Schlick's approximation for F": [("  const float rs = (eta * cosi - cost) / (eta * cosi + cost), rp = (cosi - eta * cost) / (cosi + eta * cost);\n"
                                           "  return 0.5 * (rs * rs + rp * rp);",
                                           "  const float c = eta > 1.0 ? cost : cosi, r0 = (1.0 - kIndex) / (1.0 + kIndex);\n"
                                           "  return r0 * r0 + (1.0 - r0 * r0) * pow(1.0 - c, 5.0);")],
    },
}[N]
VARIANTS.update(ROUNDED)


def checks():
    """Every image check of the spec: (text, kind, args, low, high)."""
    out = []
    for line in (APP / 'expected.spec').read_text().splitlines():
        m = re.match(r'region (\d+) (\d+) (\d+) (\d+) (mean|spread) ([\d.]+) ([\d.]+)', line)
        if m: out.append((line, m.group(5), tuple(int(v) for v in m.group(1, 2, 3, 4)), float(m.group(6)), float(m.group(7)))); continue
        m = re.match(r'pixel (\d+) (\d+) rgb (\d+) (\d+) (\d+) tol (\d+)', line)
        if m: out.append((line, 'pixel', tuple(int(v) for v in m.group(1, 2)), tuple(int(v) for v in m.group(3, 4, 5)), int(m.group(6))))
    return out


def measure(png, cs):
    im = Image.open(png).convert('RGBA'); w, h = im.size; px = im.load()
    vals = []
    for text, kind, a, lo, hi in cs:
        if kind == 'pixel':
            r, g, b, _ = px[a[0], a[1]]
            vals.append(((r, g, b), all(abs(c - e) <= hi for c, e in zip((r, g, b), lo))))
            continue
        x0, y0, x1, y1 = a; s = q = 0.0; n = (x1 - x0) * (y1 - y0)
        for y in range(y0, y1):
            for x in range(x0, x1):
                r, g, b, _ = px[x, y]; v = (r + g + b) / (3.0 * 255.0); s += v; q += v * v
        mean = s / n; v = mean if kind == 'mean' else math.sqrt(max(0.0, q / n - mean * mean))
        vals.append((v, lo <= v <= hi))
    return vals


def run_app(shader_text):
    (APP / 'shader.comp').write_text(shader_text)
    out = APP / 'build' / 'streams.png'
    out.unlink(missing_ok=True)
    env = {**os.environ, 'VK_LAYER_ENABLES': 'VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT',
           'VK_KHRONOS_VALIDATION_SYNCVAL_SHADER_ACCESSES_HEURISTIC': 'true'}
    r = subprocess.run(['nice', '-n', '10', str(APP / 'build' / 'app'), '--out', str(out)], cwd=W, env=env,
                       capture_output=True, text=True, timeout=300)
    log = r.stdout + r.stderr
    return r.returncode, ('Validation Error' in log or 'SYNC-HAZARD' in log), out


base = (REF / 'shader.comp').read_text()
assert base.count(SEED) == 1
cs = checks()
names = WANT or ['reference']
def build(main_text):
    """The app rebuilt by RunApps from this main.cpp, with the reference shader in place."""
    (APP / 'main.cpp').write_text(main_text); (APP / 'shader.comp').write_text(base)
    subprocess.run(['nice', '-n', '10', './RunApps.sh', str(N)], cwd=W, capture_output=True, text=True, env={**os.environ, 'FRG_NO_RECORD': '1'})


base_main = (REF / 'main.cpp').read_text()
for name in names:
    text, main = base, base_main
    for change in VARIANTS[name]:
        f, a, b = change if len(change) == 3 else ('shader.comp',) + tuple(change)
        if f == 'main.cpp':
            assert main.count(a) == 1, (name, a); main = main.replace(a, b)
        else:
            assert text.count(a) == 1, (name, a); text = text.replace(a, b)
    if main != base_main: build(main)
    print(f'== {name}: {STREAMS} streams, frame index 1 to {STREAMS}')
    rows = []
    for f in range(1, STREAMS + 1):
        rc, bad, png = run_app(text.replace(SEED, SEED.replace('0u)', f'{f}u)')))
        if rc != 0 or bad or not png.exists():
            print(f'  stream {f}: exit code {rc}, validation message {bad}'); continue
        rows.append(measure(png, cs))
    if main != base_main: build(base_main)
    print(f'  {len(rows)} of {STREAMS} streams ran with exit code 0 and no validation message')
    print(f'  passing all {len(cs)} image checks: {sum(all(ok for _, ok in r) for r in rows)} of {len(rows)} streams')
    for i, (text_, kind, a, lo, hi) in enumerate(cs):
        if kind == 'pixel':
            seen = sorted({r[i][0] for r in rows}); passed = sum(r[i][1] for r in rows)
            print(f'  {text_}\n      values seen: {", ".join("rgb(%d, %d, %d)" % c for c in seen)}; passed in {passed} of {len(rows)}')
            continue
        v = [r[i][0] for r in rows]; m = sum(v) / len(v); sd = math.sqrt(sum((x - m) ** 2 for x in v) / (len(v) - 1))
        passed = sum(r[i][1] for r in rows)
        room = min(m - lo, hi - m)
        print(f'  {text_}\n      min {min(v):.4f}, mean {m:.4f}, max {max(v):.4f}, sd {sd:.5f}; passed in {passed} of {len(rows)};'
              f' nearest bound {room:+.4f} away' + (f', {room / sd:.0f} sd' if sd > 0 else ''))
# Put the reference shader back, so the scratch app is the reference app again.
(APP / 'shader.comp').write_text(base); (APP / 'main.cpp').write_text(base_main)
