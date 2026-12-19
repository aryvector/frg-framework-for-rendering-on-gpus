#!/usr/bin/env python3
"""Lesson 141's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
P = 'Source/Shaders/plates.comp'
W, S = 'Source/Shaders/weights.comp', 'Source/SkyWeights.cpp'

MIS = '                sum += Over(a.g, a.pdfLobe + a.pdfLight) + Over(b.g, b.pdfLobe + b.pdfLight);'
LEFT = '''            if (panel == 0)
            {
                const Sample a = FromLobe(origin, n, v, roughness, rng), b = FromLobe(origin, n, v, roughness, rng);
                sum += 0.5 * (Over(a.g, a.pdfLobe) + Over(b.g, b.pdfLobe));'''
MIDDLE = '''            else if (panel == 1)
            {
                const Sample a = FromLight(origin, n, v, roughness, rng), b = FromLight(origin, n, v, roughness, rng);
                sum += 0.5 * (Over(a.g, a.pdfLight) + Over(b.g, b.pdfLight));'''
COS = '        cosineShare += Over(g1, PdfCosine(n, l1) + PdfMap(l1));'
MAP = '        mapShare    += Over(g2, PdfCosine(n, l2) + PdfMap(l2));'
DIV = '    cosineShare /= float(push.samples);\n    mapShare    /= float(push.samples);'
RNG = 'uint rng = PixelRng(x, uint(pixel.y), uint(panelWidth), push.seed);'

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-no-weights', 'MIS: both samples added, each over its own pdf', 'Lesson 141',
  [(P, MIS, '                sum += Over(a.g, a.pdfLobe) + Over(b.g, b.pdfLight);', 1)]),
 ('a02-lobe-sample-own-pdf', "MIS: the lobe's sample over its own pdf alone", 'Lesson 141',
  [(P, MIS, '                sum += Over(a.g, a.pdfLobe) + Over(b.g, b.pdfLobe + b.pdfLight);', 1)]),
 ('a03-light-sample-own-pdf', "MIS: the light's sample over its own pdf alone", 'Lesson 141',
  [(P, MIS, '                sum += Over(a.g, a.pdfLobe + a.pdfLight) + Over(b.g, b.pdfLight);', 1)]),
 ('a04-other-direction', "MIS: each sample's other pdf taken at the other sample's direction", 'Lesson 141',
  [(P, MIS, '                sum += Over(a.g, a.pdfLobe + b.pdfLight) + Over(b.g, a.pdfLobe + b.pdfLight);', 1)]),
 ('a05-pair-halved', "MIS: the pair halved, as a single strategy's pair is", 'Lesson 141',
  [(P, MIS, '                sum += 0.5 * (Over(a.g, a.pdfLobe + a.pdfLight) + Over(b.g, b.pdfLobe + b.pdfLight));', 1)]),
 ('a06-mis-left-out', "MIS left out: one sample of each, averaged, each over its own pdf", 'Lesson 141',
  [(P, MIS, '                sum += 0.5 * (Over(a.g, a.pdfLobe) + Over(b.g, b.pdfLight));', 1)]),
 ('a07-power-heuristic', "the power heuristic in place of the balance heuristic (not a mistake)", 'Lesson 141',
  [(P, MIS, '                sum += Over(a.g * a.pdfLobe, a.pdfLobe * a.pdfLobe + a.pdfLight * a.pdfLight)\n'
            '                     + Over(b.g * b.pdfLight, b.pdfLobe * b.pdfLobe + b.pdfLight * b.pdfLight);', 1)]),
 ('a08-left-towards-lights', 'the left panel draws its directions towards the lights, as the middle one', 'Lesson 141',
  [(P, LEFT, LEFT.replace('FromLobe', 'FromLight').replace('pdfLobe', 'pdfLight'), 1)]),
 ('a09-middle-from-lobe', "the middle panel draws its directions from the lobe, as the left one", 'Lesson 141',
  [(P, MIDDLE, MIDDLE.replace('FromLight', 'FromLobe').replace('pdfLight', 'pdfLobe'), 1)]),
 ('a10-no-area', "the light's area left out of its pdf", 'Lesson 140',
  [(P, 'return 0.25 * d2 / (cosLight * 4.0 * kPi * r * r);', 'return 0.25 * d2 / cosLight;', 1)]),
 ('a11-d-not-squared', 'd where d squared belongs', 'Lesson 140',
  [(P, 'PdfLight(j, d2, cosLight));', 'PdfLight(j, d, cosLight));', 1)]),
 ('a12-no-cos-at-light', 'the cosine at the light left out of its pdf', 'Lesson 140',
  [(P, 'return 0.25 * d2 / (cosLight * 4.0 * kPi * r * r);', 'return 0.25 * d2 / (4.0 * kPi * r * r);', 1)]),
 ('a13-no-chance', "the light's chance, 1 / 4, left out of its pdf", 'Lesson 140',
  [(P, 'return 0.25 * d2 / (cosLight', 'return d2 / (cosLight', 1)]),
 ('a14-no-shadow-ray', 'no shadow ray: every point on a light counted as seen', 'Lesson 140',
  [(P, '    if (Trace(origin, w, d * (1.0 - 1e-4), t) >= 0)\n        return s;\n', '', 1)]),
 ('a15-a-is-roughness', "GGX's a taken as the roughness, not its square", 'Lesson 39',
  [(P, 'return D(nh, roughness * roughness) * G1(nl, roughness)', 'return D(nh, roughness) * G1(nl, roughness)', 1)]),
 ('a16-g-eye-only', "G with the eye's factor only", 'Lesson 39',
  [(P, '* G1(nl, roughness) * G1(nv, roughness) * f', '* G1(nv, roughness) * f', 1)]),
 ('a17-no-4-cos-cos', 'the division by 4 cos cos left out', 'Lesson 39',
  [(P, '* f / max(0.001, 4.0 * nl * nv);', '* f;', 1)]),
 ('a18-d-no-pi', "D without the pi in its denominator", 'Lesson 39',
  [(P, 'return a * a / (kPi * d * d);', 'return a * a / (d * d);', 1)]),
 ('a19-pdf-of-h', "the lobe's pdf of h, not of l: no division by 4 (v . h)", 'Lesson 137',
  [(P, 'return D(nh, roughness * roughness) * nh / max(1e-8, 4.0 * hv);', 'return D(nh, roughness * roughness) * nh;', 1)]),
 ('a20-no-proceed', 'no rayQueryProceedEXT: every query commits nothing', 'Lesson 126',
  [(P, '    while (rayQueryProceedEXT(q)) {}\n', '', 1)]),
 # App B
 ('b01-no-weights', 'MIS: both samples added, each over its own pdf', 'Lesson 141',
  [(W, COS, '        cosineShare += Over(g1, PdfCosine(n, l1));', 1), (W, MAP, '        mapShare    += Over(g2, PdfMap(l2));', 1)]),
 ('b02-cosine-own-pdf', "MIS: the cosine-weighted sample over its own pdf alone", 'Lesson 141',
  [(W, COS, '        cosineShare += Over(g1, PdfCosine(n, l1));', 1)]),
 ('b03-map-own-pdf', "MIS: the map's sample over its own pdf alone", 'Lesson 141',
  [(W, MAP, '        mapShare    += Over(g2, PdfMap(l2));', 1)]),
 ('b04-other-direction', "MIS: each sample's other pdf taken at the other sample's direction", 'Lesson 141',
  [(W, COS, '        cosineShare += Over(g1, PdfCosine(n, l1) + PdfMap(l2));', 1),
   (W, MAP, '        mapShare    += Over(g2, PdfCosine(n, l1) + PdfMap(l2));', 1)]),
 ('b05-weights-swapped', "MIS: each sample weighed by the other strategy's share", 'Lesson 141',
  [(W, COS, '        cosineShare += Over(g1 * PdfMap(l1), (PdfCosine(n, l1) + PdfMap(l1)) * PdfCosine(n, l1));', 1),
   (W, MAP, '        mapShare    += Over(g2 * PdfCosine(n, l2), (PdfCosine(n, l2) + PdfMap(l2)) * PdfMap(l2));', 1)]),
 ('b06-pair-halved', 'MIS: the pair halved', 'Lesson 141',
  [(W, DIV, '    cosineShare /= 2.0 * float(push.samples);\n    mapShare    /= 2.0 * float(push.samples);', 1)]),
 ('b07-power-heuristic', 'the power heuristic in place of the balance heuristic', 'Lesson 141',
  [(W, COS, '        { const float c = PdfCosine(n, l1), m = PdfMap(l1); cosineShare += Over(g1 * c, c * c + m * m); }', 1),
   (W, MAP, '        { const float c = PdfCosine(n, l2), m = PdfMap(l2); mapShare    += Over(g2 * m, c * c + m * m); }', 1)]),
 ('b08-no-sin-theta', "the map's pdf without sin(theta)", 'Lesson 137',
  [(W, '/ (2.0 * kPi * kPi * sinTheta);', '/ (2.0 * kPi * kPi);', 1)]),
 ('b09-no-texel-count', "the map's pdf without the texel count, 256 x 128", 'Lesson 137',
  [(W, '/ marginal.total * float(kWidth * kHeight) /', '/ marginal.total /', 1)]),
 ('b10-rows-not-over-total', "every row's running sum not divided by the row's total", 'Lesson 137',
  [(S, '            rows[row * kMapWidth + column] = static_cast<float>(rows[row * kMapWidth + column] / running);',
       '            rows[row * kMapWidth + column] = rows[row * kMapWidth + column];', 1)]),
 ('b11-marginal-not-over-total', "the rows' running sum not divided by the map's total", 'Lesson 137',
  [(S, '        marginal.cdf[row] = static_cast<float>(running / total);', '        marginal.cdf[row] = static_cast<float>(running);', 1)]),
 ('b12-reseeded', "the pixel's stream started again for every pair", 'Lesson 139',
  [(W, '        const vec3 l1 = CosineDirection(n, rng);\n        const vec3 l2 = MapDirection(rng);',
       '        rng = PixelRng(x, uint(pixel.y), uint(panelWidth), push.seed);\n'
       '        const vec3 l1 = CosineDirection(n, rng);\n        const vec3 l2 = MapDirection(rng);', 1)]),
 ('b13-state-by-value', "NextFloat given the stream's state by value, not inout", 'Lesson 139',
  [(W, 'float NextFloat(inout uint rng) {', 'float NextFloat(uint rng) {', 1)]),
 ('b14-one-stream', 'every pixel the same stream: the pixel left out of its seed', 'Lesson 139',
  [(W, RNG, 'uint rng = PixelRng(0u, 0u, uint(panelWidth), push.seed);', 1)]),
 ('b15-picture-pixel', "the stream of the picture's pixel, not the panel's (not a mistake)", 'Lesson 139',
  [(W, RNG, 'uint rng = PixelRng(uint(pixel.x), uint(pixel.y), uint(size.x), push.seed);', 1)]),
]


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    with tempfile.TemporaryDirectory() as t:
        for app in 'ab':
            subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(HERE / '../answer' / app), f'{t}/{app}'],
                           check=True, capture_output=True)
        for name, mistake, topic, edits in V:
            root = Path(t) / name[0]
            texts = {}
            for f, old, new, n in edits:
                text = texts.get(f, (root / f).read_text())
                if text.count(old) != n:
                    sys.exit(f'{name}: {f}: {old!r} found {text.count(old)} times, not {n}')
                texts[f] = text.replace(old, new)
            diff = ''.join(''.join(difflib.unified_diff((root / f).read_text().splitlines(True), t2.splitlines(True),
                                                        'a/' + f, 'b/' + f)) for f, t2 in texts.items())
            (out / f'{name}.patch').write_text(f'Mistake: {mistake}\nTopic: {topic}\n{diff}')
    print(f'{len(V)} patches written')

main()
