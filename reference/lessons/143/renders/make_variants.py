#!/usr/bin/env python3
"""Lesson 143's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
G = 'Source/Shaders/glass.comp'
R, I, C = 'Source/Shaders/paths.rgen', 'Source/Shaders/shapes.rint', 'Source/SnellsWindow.cpp'

NEE = '    return albedo / kPi * kLightLight * cosTheta / (pdfLight + pdfFloor);'
NEE_OWN = '    return albedo / kPi * kLightLight * cosTheta / pdfLight;'
HIT = '                    radiance += throughput * kLightLight * pdfFloor / (pdfFloor + pdfLight);'
HIT_FULL = '                    radiance += throughput * kLightLight;'
ROULETTE = '''                const float survive = min(max(throughput.r, max(throughput.g, throughput.b)), 0.95);
                if (NextFloat(rng) >= survive)
                    break;
                throughput /= survive;
'''

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-ratio-upside-down', 'the index ratio upside down: 1.5 going in, 1 / 1.5 coming out', 'Lesson 143',
  [(G, 'const float eta     = inside ? kGlass : 1.0 / kGlass;', 'const float eta     = inside ? 1.0 / kGlass : kGlass;', 1)]),
 ('a02-outward-normal', 'inside the glass, the outward normal used, not turned round', 'Lesson 143',
  [(G, 'const vec3  n       = inside ? -outward : outward;', 'const vec3  n       = outward;', 1)]),
 ('a03-snell-plus', "the refracted direction with eta cos(i) + cos(t), not minus", 'Lesson 143',
  [(G, 'd = normalize(eta * d + (eta * cosi - cost) * n);', 'd = normalize(eta * d + (eta * cosi + cost) * n);', 1)]),
 ('a04-weighted-too', 'the path weighted by F or 1 - F as well as chosen with it', 'Lesson 143',
  [(G, '                d = d + 2.0 * cosi * n;\n', '                d = d + 2.0 * cosi * n;\n                throughput *= F;\n', 1),
   (G, '                d = normalize(eta * d + (eta * cosi - cost) * n);\n',
    '                d = normalize(eta * d + (eta * cosi - cost) * n);\n                throughput *= 1.0 - F;\n', 1)]),
 ('a05-tir-ends', 'a path ended at total internal reflection', 'Lesson 143',
  [(G, '            if (sint2 < 1.0)\n', '            if (sint2 >= 1.0)\n                break;\n            if (sint2 < 1.0)\n', 1)]),
 ('a06-no-nudge-in', 'the refracted ray started on the near side of the surface, not past it', 'Lesson 143',
  [(G, '                o = p - n * kNudge;\n', '                o = p + n * kNudge;\n', 1)]),
 ('a07-fresnel-ignored', 'Fresnel ignored: F 0 wherever a refracted ray exists', 'Lesson 38',
  [(G, '    return kF0 + (1.0 - kF0) * pow(1.0 - c, 5.0);', '    return 0.0;', 1)]),
 ('a08-f0-not-squared', 'F0 as (n - 1) / (n + 1), 0.2, not its square', 'Lesson 38',
  [(G, 'const float kF0         = 0.04;', 'const float kF0         = 0.2;', 1)]),
 ('a09-glass-side-angle', "Schlick's F taken at the angle on the glass side coming out, i, not t", 'Lesson 38',
  [(G, '    const float c = inside ? cost : cosi;', '    const float c = cosi;', 1)]),
 ('a10-schlick-power-2', "Schlick's power 2 in place of 5", 'Lesson 38',
  [(G, 'pow(1.0 - c, 5.0)', 'pow(1.0 - c, 2.0)', 1)]),
 ('a11-no-mis', 'MIS left out: both ways counted in full, each over its own pdf', 'Lesson 141',
  [(G, NEE, NEE_OWN, 1), (G, HIT, HIT_FULL, 1)]),
 ('a12-light-own-pdf', "MIS: the point on the light over its own pdf alone", 'Lesson 141', [(G, NEE, NEE_OWN, 1)]),
 ('a13-floor-hit-full', "MIS: the floor's direction that meets the light counted in full", 'Lesson 141', [(G, HIT, HIT_FULL, 1)]),
 ('a14-no-light-sample', 'MIS: the point on the light left out', 'Lesson 141',
  [(G, '                radiance += throughput * FromLight(p, n, albedo, rng);\n', '', 1)]),
 ('a15-no-floor-hit', "MIS: the floor's direction that meets the light left out", 'Lesson 141',
  [(G, HIT, '', 1)]),
 ('a16-glass-weighed', 'MIS: a light met through the glass weighed as if met from the floor', 'Lesson 141',
  [(G, '            sharp = true;\n        }', '        }', 1)]),
 ('a17-no-shadow', 'the point on the light: the glass ball not tested in the way', 'Lesson 141',
  [(G, '    if (glassT > 0.0 && glassT * glassT < d2)\n        return vec3(0.0);\n', '', 1)]),
 # App B
 ('b01-ratio-upside-down', 'the index ratio upside down: 1 / 1.33 from the water to the air', 'Lesson 143',
  [(R, 'const float eta   = kWater;', 'const float eta   = 1.0 / kWater;', 1)]),
 ('b02-tir-ends', 'a path ended at total internal reflection', 'Lesson 143',
  [(R, '                if (sint2 < 1.0)\n', '                if (sint2 >= 1.0)\n                    break;\n                if (sint2 < 1.0)\n', 1)]),
 ('b03-fresnel-ignored', 'Fresnel ignored: F 0 wherever a refracted ray exists', 'Lesson 143',
  [(R, 'F    = Fresnel(cosi, cost, eta);', 'F    = 0.0;', 1)]),
 ('b04-weighted-too', 'the path weighted by F or 1 - F as well as chosen with it', 'Lesson 143',
  [(R, '                    d = d + 2.0 * cosi * n;\n', '                    d = d + 2.0 * cosi * n;\n                    throughput *= F;\n', 1),
   (R, 'radiance += throughput * Sky(', 'radiance += throughput * (1.0 - F) * Sky(', 1)]),
 ('b05-glass-index', "glass's index, 1.5, in place of water's 1.33", 'Lesson 143',
  [(R, 'const float kWater   = 1.33;', 'const float kWater   = 1.5;', 1)]),
 ('b06-schlick', "Schlick's F (F0 0.02, at the angle on the air side) in place of the exact one", 'Lesson 143',
  [(R, 'F    = Fresnel(cosi, cost, eta);', 'F    = 0.02 + 0.98 * pow(1.0 - cost, 5.0);', 1)]),
 ('b07-sky-unbent', 'the sky looked up along the ray under water, not along the refracted ray', 'Lesson 143',
  [(R, 'Sky(normalize(eta * d + (eta * cosi - cost) * n))', 'Sky(d)', 1)]),
 ('b08-no-report', 'no reportIntersectionEXT: the shapes found, never reported', 'Lesson 122',
  [(I, '        reportIntersectionEXT(t, axis != 1 ? kWall : (d.y > 0.0 ? kSurface : kFloor));\n', '', 1),
   (I, '    reportIntersectionEXT(t, kBall);\n', '', 1)]),
 ('b09-far-root', "the balls: the farther root reported, not the nearer", 'Lesson 122',
  [(I, 'const float t = (-b - sqrt(disc)) / dot(d, d);', 'const float t = (-b + sqrt(disc)) / dot(d, d);', 1)]),
 ('b10-normal-not-unit', "the balls' normal not divided by the radius", 'Lesson 122',
  [(I, 'normal = (oc + t * d) / ball.w;', 'normal = oc + t * d;', 1)]),
 ('b11-boxes-small', "the balls' boxes 60% of their size", 'Lesson 122',
  [(C, '        const float     r = ball.centreRadius.w;', '        const float     r = 0.6f * ball.centreRadius.w;', 1)]),
 ('b12-pool-near-planes', "the pool: the farthest of its near planes reported, not the nearest far plane", 'Lesson 122',
  [(I, 'const vec3  far = max((kPoolMin - o) / d, (kPoolMax - o) / d);', 'const vec3  far = min((kPoolMin - o) / d, (kPoolMax - o) / d);', 1),
   (I, 'const float t   = min(far.x, min(far.y, far.z));', 'const float t   = max(far.x, max(far.y, far.z));', 1)]),
 ('b13-pool-normal-along', "the pool's normal along the ray, not against it", 'Lesson 122',
  [(I, 'normal[axis] = -sign(d[axis]);', 'normal[axis] = sign(d[axis]);', 1)]),
 ('b14-surface-as-floor', "the surface reported with the floor's hit kind", 'Lesson 122',
  [(I, '(d.y > 0.0 ? kSurface : kFloor)', 'kFloor', 1)]),
 ('b20-no-guard', "the normal written for every report, also for one the ray's range refuses", 'Lesson 143',
  [(I, '        if (!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT))\n            return;   // a report that would be refused (or a NaN): write no attribute for it\n', '', 1),
   (I, '    if (!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT))\n        return;   // behind the ray, past a nearer hit, or a NaN: write no attribute for it\n', '', 1)]),
 ('b15-not-divided', 'the roulette: a path that goes on not divided by its chance', 'Lesson 142',
  [(R, '                throughput /= survive;\n', '', 1)]),
 ('b16-divided-by-ending', 'the roulette: divided by the chance of ending, not of going on', 'Lesson 142',
  [(R, 'throughput /= survive;', 'throughput /= 1.0 - survive;', 1)]),
 ('b17-wrong-way-round', 'the roulette: the path ended when the number is below the chance', 'Lesson 142',
  [(R, 'if (NextFloat(rng) >= survive)', 'if (NextFloat(rng) < survive)', 1)]),
 ('b18-stop-after-three', 'no roulette: every path stopped after its three sure bounces', 'Lesson 142',
  [(R, ROULETTE, '                break;\n', 1)]),
 ('b19-no-sure-bounces', 'the roulette from the first bounce, with no sure bounces', 'Lesson 142',
  [(R, 'const int   kSureBounces  = 3;', 'const int   kSureBounces  = 1;', 1)]),
]


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    with tempfile.TemporaryDirectory() as t:
        for app in 'ab':
            if (HERE / '../answer' / app / 'Source').exists():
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
