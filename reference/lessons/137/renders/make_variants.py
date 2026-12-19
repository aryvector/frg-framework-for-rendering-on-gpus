#!/usr/bin/env python3
"""Lesson 137's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
G = 'Source/Shaders/glossy.comp'
S, R, M, P = 'Source/SkyLight.cpp', 'Source/Shaders/rows.comp', 'Source/Shaders/marginal.comp', 'Source/Shaders/picture.comp'

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-lobe-panel-cosine', 'the right panel\'s directions cosine-weighted, as the middle panel\'s', 'Lesson 137',
  [(G, 'else if (panel == 1)', 'else if (panel >= 1)', 1)]),
 ('a02-no-jacobian', 'the lobe\'s pdf left as the pdf of h: D(h) cos(theta_h), without the 4 (v . h)', 'Lesson 137',
  [(G, 'pdf = D(nh) * nh / max(1e-8, 4.0 * hv);', 'pdf = D(nh) * nh;', 1)]),
 ('a03-lobe-cosine-pdf', 'the lobe\'s directions divided by the cosine pdf, cos(theta) / pi', 'Lesson 137',
  [(G, 'pdf = D(nh) * nh / max(1e-8, 4.0 * hv);', 'pdf = max(dot(n, l), 0.0) / kPi;', 1)]),
 ('a04-draw-a-not-squared', 'the lobe drawn with a where the draw needs a squared: a wider lobe than the pdf\'s', 'Lesson 137',
  [(G, 'sqrt((1.0 - u) / (1.0 + (a * a - 1.0) * u))', 'sqrt((1.0 - u) / (1.0 + (a - 1.0) * u))', 1)]),
 ('a05-light-is-h', 'the facet normal h taken as the light\'s direction, not the eye reflected about it', 'Lesson 137',
  [(G, 'l = reflect(-v, h);', 'l = h;', 1)]),
 ('a06-uniform-pdf-one-over-pi', 'the uniform pdf written 1 / pi, not 1 / (2 pi)', 'Lesson 136',
  [(G, 'pdf = 1.0 / (2.0 * kPi);', 'pdf = 1.0 / kPi;', 1)]),
 ('a07-cosine-pdf-one-over-pi', 'the cosine-weighted pdf written 1 / pi, without its cos(theta)', 'Lesson 136',
  [(G, 'pdf = max(dot(n, l), 0.0) / kPi;', 'pdf = 1.0 / kPi;', 1)]),
 ('a08-pixel-not-in-seed', 'the pixel left out of the seed: every pixel the same directions', 'Lesson 136',
  [(G, 'uint state = Hash(uint(pixel.y) * uint(size.x) + uint(pixel.x)) ^ push.seed;', 'uint state = Hash(push.seed);', 1)]),
 ('a09-no-cosine', 'the sample without its cos(theta): f x L / pdf', 'Lesson 136',
  [(G, 'sum += Brdf(n, v, l) * Sky(l) * cosTheta / pdf;', 'sum += Brdf(n, v, l) * Sky(l) / pdf;', 1)]),
 ('a10-skipped-not-counted', 'a direction below the surface not counted: the sum over the samples that count', 'Lesson 136',
  [(G, '    vec3 sum = vec3(0.0);\n', '    vec3 sum = vec3(0.0);\n    uint counted = 0u;\n', 1),
   (G, '        sum += Brdf(n, v, l) * Sky(l) * cosTheta / pdf;\n', '        sum += Brdf(n, v, l) * Sky(l) * cosTheta / pdf;\n        ++counted;\n', 1),
   (G, 'const vec3 estimate = sum / float(push.samples);', 'const vec3 estimate = sum / float(max(counted, 1u));', 1)]),
 ('a11-no-g', 'no G: Smith\'s shadowing and masking left out', 'Lesson 39',
  [(G, 'return D(nh) * G1(nl) * G1(nv) * f / max(0.001, 4.0 * nl * nv);', 'return D(nh) * f / max(0.001, 4.0 * nl * nv);', 1)]),
 ('a12-no-fresnel', 'no Fresnel: F held at F0', 'Lesson 39',
  [(G, 'const vec3  f  = kF0 + (1.0 - kF0) * pow(1.0 - hv, 5.0);', 'const vec3  f  = kF0;', 1)]),
 ('a13-a-is-roughness', 'GGX with a = roughness, not its square, in D and in the draw', 'Lesson 39',
  [(G, '    const float a = kRoughness * kRoughness;\n    const float d', '    const float a = kRoughness;\n    const float d', 1),
   (G, '    const float a = kRoughness * kRoughness;\n    vec3 sum', '    const float a = kRoughness;\n    vec3 sum', 1)]),
 ('a14-no-four-cos-cos', 'the BRDF not divided by 4 cos cos', 'Lesson 39',
  [(G, 'return D(nh) * G1(nl) * G1(nv) * f / max(0.001, 4.0 * nl * nv);', 'return D(nh) * G1(nl) * G1(nv) * f;', 1)]),
 ('a15-no-pdf-guard', 'no guard on the pdf: every direction above the surface divided by its pdf', 'Lesson 137',
  [(G, 'if (cosTheta <= 0.0 || pdf <= 0.0)', 'if (cosTheta <= 0.0)', 1)]),
 # App B
 ('b01-map-panel-cosine', 'the right ball\'s directions cosine-weighted, as the left ball\'s', 'Lesson 137',
  [(P, 'if (!fromMap)', 'if (true)', 1)]),
 ('b02-pdf-no-sin', 'the pdf over directions without its sin(theta)', 'Lesson 137',
  [(P, '/ (2.0 * kPi * kPi * sin(theta));', '/ (2.0 * kPi * kPi);', 1)]),
 ('b03-pdf-no-area', 'the pdf over directions without the 256 x 128 of the texel\'s area', 'Lesson 137',
  [(P, 'pdf = map.texel[row * kWidth + column].a / marginal.total * float(kWidth * kHeight)', 'pdf = map.texel[row * kWidth + column].a / marginal.total', 1)]),
 ('b04-pdf-not-over-total', 'the texel\'s weight not divided by the map\'s total', 'Lesson 137',
  [(P, 'pdf = map.texel[row * kWidth + column].a / marginal.total * float(kWidth * kHeight)', 'pdf = map.texel[row * kWidth + column].a * float(kWidth * kHeight)', 1)]),
 ('b05-weight-no-sin', 'the weights without sin(theta): each texel drawn by its brightness alone', 'Lesson 137',
  [(R, 'const float weight = dot(light, vec3(0.2126, 0.7152, 0.0722)) * sin(theta);', 'const float weight = dot(light, vec3(0.2126, 0.7152, 0.0722));', 1)]),
 ('b06-texel-centre', 'every direction from a texel at its centre, not a point drawn inside it', 'Lesson 137',
  [(P, 'const float theta  = kPi * (float(row) + Random(state)) / float(kHeight);', 'const float theta  = kPi * (float(row) + 0.5) / float(kHeight);', 1),
   (P, 'const float phi    = 2.0 * kPi * (float(column) + Random(state)) / float(kWidth);', 'const float phi    = 2.0 * kPi * (float(column) + 0.5) / float(kWidth);', 1)]),
 ('b07-not-counted', 'a direction below the surface not counted: the sum over the samples that count', 'Lesson 137',
  [(P, '    vec3 sum = vec3(0.0);\n', '    vec3 sum = vec3(0.0);\n    uint counted = 0u;\n', 1),
   (P, '        sum += kAlbedo / kPi * Lookup(l) * cosTheta / pdf;\n', '        sum += kAlbedo / kPi * Lookup(l) * cosTheta / pdf;\n        ++counted;\n', 1),
   (P, 'const vec3 estimate = sum / float(push.samples);', 'const vec3 estimate = sum / float(max(counted, 1u));', 1)]),
 ('b08-no-barrier-after-read', 'no barrier() between a round\'s reads and its writes, in the rows\' scan', 'Lesson 58',
  [(R, '''        barrier();   // every read of this round before any write
''', '', 1)]),
 ('b09-no-barrier-after-write', 'no barrier() between a round\'s writes and the next round\'s reads, in the rows\' scan', 'Lesson 58',
  [(R, '''        barrier();   // every write of this round before the next round reads
''', '', 1)]),
 ('b10-no-barrier-before-loop', 'no barrier() between the weights\' writes and the first round, in the rows\' scan', 'Lesson 58',
  [(R, '''    running[column] = weight;
    barrier();''', '''    running[column] = weight;''', 1)]),
 ('b11-exclusive', 'an exclusive sum: each entry without its own weight', 'Lesson 58',
  [(R, 'rows.cdf[row * kWidth + column] = running[column] / total;', 'rows.cdf[row * kWidth + column] = (running[column] - weight) / total;', 1)]),
 ('b12-rows-not-divided', 'the rows\' running totals not divided by the row\'s total', 'Lesson 58',
  [(R, 'rows.cdf[row * kWidth + column] = running[column] / total;', 'rows.cdf[row * kWidth + column] = running[column];', 1)]),
 ('b13-distances-to-64', 'the rounds stop at distance 64, not 128', 'Lesson 58',
  [(R, 'for (uint distance = 1u; distance < kWidth; distance <<= 1)', 'for (uint distance = 1u; distance < kWidth / 2u; distance <<= 1)', 1)]),
 ('b20-marginal-no-barrier-after-read', 'no barrier() between a round\'s reads and its writes, in the marginal scan', 'Lesson 58',
  [(M, '''        const float add = row >= distance ? running[row - distance] : 0.0;
        barrier();
''', '''        const float add = row >= distance ? running[row - distance] : 0.0;
''', 1)]),
 ('b21-marginal-not-divided', 'the marginal running totals not divided by the map\'s total', 'Lesson 58',
  [(M, 'marginal.cdf[row] = running[row] / total;', 'marginal.cdf[row] = running[row];', 1)]),
 ('b22-marginal-distances-to-32', 'the marginal scan\'s rounds stop at distance 32, not 64', 'Lesson 58',
  [(M, 'for (uint distance = 1u; distance < 128u; distance <<= 1)', 'for (uint distance = 1u; distance < 64u; distance <<= 1)', 1)]),
 ('b14-no-barrier-rows-marginal', 'no barrier between the rows\' pass and the marginal pass', 'Lesson 58',
  [(S, '''    Sync::RecordMemoryBarrier(cb, shader, write, shader, readWrite);
    // One group: the prefix sum''', '''    // One group: the prefix sum''', 1)]),
 ('b15-no-barrier-marginal-picture', 'no barrier between the marginal pass and the picture', 'Lesson 58',
  [(S, '''    Sync::RecordMemoryBarrier(cb, shader, write, shader, readWrite);
    // The picture: the map''', '''    // The picture: the map''', 1)]),
 ('b16-no-over-pi', 'the diffuse BRDF albedo, not albedo / pi', 'Lesson 40',
  [(P, 'sum += kAlbedo / kPi * Lookup(l) * cosTheta / pdf;', 'sum += kAlbedo * Lookup(l) * cosTheta / pdf;', 1)]),
 ('b17-lookup-from-nadir', 'the map looked up with theta from the nadir, not the zenith', 'Lesson 40',
  [(P, 'const float theta = acos(clamp(d.y, -1.0, 1.0));', 'const float theta = acos(clamp(-d.y, -1.0, 1.0));', 1)]),
 ('b18-map-from-nadir', 'the map made with row 0 at the nadir: theta from the bottom', 'Lesson 40',
  [(R, 'const vec3  d     = vec3(sin(theta) * cos(phi), cos(theta), sin(theta) * sin(phi));', 'const vec3  d     = vec3(sin(theta) * cos(phi), -cos(theta), sin(theta) * sin(phi));', 1)]),
 ('b19-lookup-phi-swapped', 'the map looked up with phi from atan(x, z), not atan(z, x)', 'Lesson 40',
  [(P, 'float phi = atan(d.z, d.x);', 'float phi = atan(d.x, d.z);', 1)]),
]


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for p in out.glob('*.patch'): p.unlink()
    with tempfile.TemporaryDirectory() as t:
        for app in 'ab':
            subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(HERE.parent / 'answer' / app), f'{t}/{app}'],
                           check=True, capture_output=True)
        for name, mistake, topic, edits in V:
            root = Path(t) / name[0]
            before = {f: (root / f).read_text() for f, *_ in edits}
            after = dict(before)
            for f, old, new, n in edits:
                if after[f].count(old) != n: sys.exit(f'{name}: {f}: found {after[f].count(old)} times, not {n}: {old!r}')
                after[f] = after[f].replace(old, new)
            text = f'Mistake: {mistake}\nTopic: {topic}\n'
            for f in before:
                text += ''.join(difflib.unified_diff(before[f].splitlines(True), after[f].splitlines(True), f'a/{f}', f'b/{f}'))
            (out / f'{name}.patch').write_text(text)
    print(f'{len(V)} patches in {out}')


main()
