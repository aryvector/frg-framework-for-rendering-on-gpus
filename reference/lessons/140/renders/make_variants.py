#!/usr/bin/env python3
"""Lesson 140's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
G, C = 'Source/Shaders/box.comp', 'Source/SmallLamp.cpp'
L, M, H = 'Source/Shaders/lamps.comp', 'Source/ManyLamps.cpp', 'Source/ManyLamps.hpp'

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-nee-on-the-left', 'next event estimation in the left half too', 'Lesson 140',
  [(G, 'const bool nee       = pixel.x >= halfWidth;', 'const bool nee       = true;', 1)]),
 ('a02-brute-force-on-the-right', 'brute force in the right half too: no next event estimation', 'Lesson 140',
  [(G, 'const bool nee       = pixel.x >= halfWidth;', 'const bool nee       = false;', 1)]),
 ('a03-lamp-counted-twice', 'the lamp counted twice: a bounce that hits it adds its light in the right half too', 'Lesson 140',
  [(G, 'if (!nee && d.y > 0.0)', 'if (d.y > 0.0)', 1)]),
 ('a04-no-cos-at-lamp', 'the cosine at the lamp left out of the weight', 'Lesson 140',
  [(G, 'kLampLight * cosTheta * cosLamp * kLampArea / d2', 'kLampLight * cosTheta * kLampArea / d2', 1)]),
 ('a05-d-not-squared', 'divided by d where d squared belongs', 'Lesson 140',
  [(G, '* kLampArea / d2;', '* kLampArea / d;', 1)]),
 ('a06-no-area', 'the lamp\'s area left out: the pdf over its area taken as 1', 'Lesson 140',
  [(G, 'cosLamp * kLampArea / d2', 'cosLamp / d2', 1)]),
 ('a07-cosines-unchecked', 'the two cosines not checked: a point the lamp cannot light still adds', 'Lesson 140',
  [(G, '    if (cosTheta <= 0.0 || cosLamp <= 0.0)\n        return vec3(0.0);\n', '', 1)]),
 ('a08-no-shadow-ray', 'no shadow ray: every point on the lamp counted as seen', 'Lesson 129',
  [(G, '    float t;\n    if (Trace(origin, w, d * (1.0 - 1e-4), t) >= 0)\n        return vec3(0.0);\n', '', 1)]),
 ('a09-shadow-ray-to-the-lamp', 'the shadow ray run all the way to the point on the lamp', 'Lesson 129',
  [(G, 'Trace(origin, w, d * (1.0 - 1e-4), t)', 'Trace(origin, w, d, t)', 1)]),
 ('a10-shadow-ray-tmax-100', 'the shadow ray run as far as every other ray, 100', 'Lesson 129',
  [(G, 'Trace(origin, w, d * (1.0 - 1e-4), t)', 'Trace(origin, w, 100.0, t)', 1)]),
 ('a11-no-offset', 'every ray started at the point itself, not OffsetRayOrigin\'s', 'Lesson 129',
  [(G, 'const vec3  origin = OffsetRayOrigin(s.p, s.n);', 'const vec3  origin = s.p;', 1),
   (G, 'const vec3 origin = OffsetRayOrigin(here.p, here.n);', 'const vec3 origin = here.p;', 1)]),
 ('a12-not-averaged', 'no average: the picture is this frame\'s estimate alone', 'Lesson 138',
  [(G, 'mean = before + (estimate - before) * push.weight;', 'mean = estimate;', 1)]),
 ('a13-weight-half', 'every frame weighs one half in the average', 'Lesson 138',
  [(G, 'mean = before + (estimate - before) * push.weight;', 'mean = before + (estimate - before) * 0.5;', 1)]),
 ('a14-key-without-bounces', 'the key without this frame\'s bounces: the preview is never thrown away', 'Lesson 138',
  [(C, 'key.maxBounces = bounces;', 'key.maxBounces = bounces_;', 1)]),
 ('a15-reset-ignored', 'the reset ignored: the first frame of an average reads the image too', 'Lesson 138',
  [(G, 'if (push.reset == 0u)', 'if (true)', 1)]),
 ('a17-no-barrier-between-frames', 'no barrier between one frame\'s writes of the average and the next frame\'s reads', 'Lesson 138',
  [(C, '    else\n        Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,\n                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', '', 1)]),
 ('a16-no-proceed', 'no rayQueryProceedEXT: every query commits nothing', 'Lesson 126',
  [(G, '    while (rayQueryProceedEXT(q)) {}\n', '', 1)]),
 # App B
 ('b01-right-uniform', 'the right half\'s lamps chosen uniformly, as the left half\'s', 'Lesson 137',
  [(L, 'const bool byPower   = pixel.x >= halfWidth;', 'const bool byPower   = false;', 1)]),
 ('b13-left-by-power', 'the left half\'s lamps chosen by power too', 'Lesson 137',
  [(L, 'const bool byPower   = pixel.x >= halfWidth;', 'const bool byPower   = true;', 1)]),
 ('b02-power-uniform-chance', 'lamps chosen by power, but divided by the uniform chance 1 / count', 'Lesson 137',
  [(L, 'chance = table.lamp[list.slot[lo]].weight / push.total;', 'chance = 1.0 / float(push.count);', 1)]),
 ('b03-cdf-not-over-total', 'the running totals not divided by the total', 'Lesson 137',
  [(M, '    for (uint32_t i = 0; i < count; ++i)\n        list.cdf[i] /= total;\n', '', 1)]),
 ('b04-no-chance', 'the sample not divided by the lamp\'s chance', 'Lesson 140',
  [(L, 'area / d2 / chance;', 'area / d2;', 1)]),
 ('b05-no-area', 'the lamp\'s area left out', 'Lesson 140',
  [(L, 'cosLamp * area / d2', 'cosLamp / d2', 1)]),
 ('b06-no-cos-at-lamp', 'the cosine at the lamp left out', 'Lesson 140',
  [(L, 'cosTheta * cosLamp * area', 'cosTheta * area', 1)]),
 ('b07-d-not-squared', 'divided by d where d squared belongs', 'Lesson 140',
  [(L, 'area / d2 / chance', 'area / d / chance', 1)]),
 ('b08-list-is-first-slots', 'the list taken as slots 0 to count - 1, not the lit lamps\' slots', 'Lesson 41',
  [(M, 'list.slot[count] = slotOf_[f];', 'list.slot[count] = count;', 1)]),
 ('b09-released-lamp-kept', 'a lamp put out gives its slot back but stays in the list', 'Lesson 41',
  [(M, '        slotOf_[f] = kNone;\n', '', 1)]),
 ('b10-no-endframe', 'EndFrame never called: no slot given back is given out again', 'Lesson 41',
  [(M, '    slots_.EndFrame();\n', '', 1)]),
 ('b11-table-for-lit-only', 'the table sized for the lamps lit at once, 48', 'Lesson 41',
  [(H, 'slots_{kLit + kChanged * 1u, 1u};', 'slots_{kLit, 1u};', 1)]),
 ('b12-reused-at-once', 'a slot given back given out again in the same frame: 0 frames in flight', 'Lesson 41',
  [(H, 'slots_{kLit + kChanged * 1u, 1u};', 'slots_{kLit + kChanged * 1u, 0u};', 1)]),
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
