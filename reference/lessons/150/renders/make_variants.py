#!/usr/bin/env python3
"""Lesson 150's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py
(BASE=folder: take the working copies BASE/150a and BASE/150b in place of the answers)."""
import difflib, os, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
G, C = 'Source/Shaders/room.comp', 'Source/BounceRoom.cpp'
K, R = 'Source/Shaders/check.comp', 'Source/ReferenceCheck.cpp'

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-no-temporal-reuse', 'no temporal reuse: last frame\'s reservoir never combined', 'Lesson 150',
  [(G, '        if (push.frame > 0u)\n        {\n            merged = Empty();',
       '        if (false)\n        {\n            merged = Empty();', 1)]),
 ('a02-no-spatial-reuse', 'no spatial reuse: no neighbour taken in', 'Lesson 150',
  [(G, 'for (uint k = 0u; k < push.neighbours; ++k)', 'for (uint k = 0u; k < 0u; ++k)', 1)]),
 ('a03-no-jacobian', 'a neighbour\'s weight not multiplied by the Jacobian', 'Lesson 150',
  [(G, '            jacobian = Jacobian(h.p, there.point.xyz, other.point, other.normal);\n', '', 1)]),
 ('a04-jacobian-upside-down', 'the Jacobian upside down: here and there swapped', 'Lesson 150',
  [(G, 'jacobian = Jacobian(h.p, there.point.xyz, other.point, other.normal);',
       'jacobian = Jacobian(there.point.xyz, h.p, other.point, other.normal);', 1)]),
 ('a05-count-not-summed', 'the combined count not summed', 'Lesson 150',
  [(G, '    into.count += other.count;\n', '', 1)]),
 ('a06-miss-not-counted', 'a bounce that meets no wall not counted', 'Lesson 150',
  [(G, '        fresh.count     = 1u;\n', '', 1),
   (G, '            Offer(fresh, h2.p, h2.n, L, Luminance(L) * kPi,',
       '            fresh.count = 1u;\n            Offer(fresh, h2.p, h2.n, L, Luminance(L) * kPi,', 1)]),
 ('a07-offer-counts', 'an offer adding 1 to the count, as Lesson 145\'s UpdateReservoir does', 'Lesson 150',
  [(G, '    r.weightSum += weight;\n    if (u * r.weightSum < weight)',
       '    r.weightSum += weight;\n    r.count += 1u;\n    if (u * r.weightSum < weight)', 1)]),
 ('a08-weight-is-target', 'the bounce\'s candidate weighed by its target, not its target over its pdf', 'Lesson 150',
  [(G, 'Luminance(L) * kPi, Target(h.p, h.n, h2.p, L), 0.0);',
       'Target(h.p, h.n, h2.p, L), Target(h.p, h.n, h2.p, L), 0.0);', 1)]),
 ('a09-any-surface', 'neighbours on another surface not left out', 'Lesson 150',
  [(G, 'if (there.point.w == 0.0 || dot(there.normal.xyz, h.n) < 0.9 || abs(dot(h.n, there.point.xyz - h.p)) > 0.05)',
       'if (there.point.w == 0.0)', 1)]),
 ('a10-history-not-capped', 'the stored count not capped at 20', 'Lesson 150',
  [(G, '    merged.count = min(merged.count, kCap);   // what next frame reads counts at most kCap\n', '', 1)]),
 ('a11-reuse-in-the-middle', 'the middle panel shaded with the reused reservoir too', 'Lesson 150',
  [(G, '    Put(pixel + ivec2(size, 0), direct + Shade(h, fresh));', '    Put(pixel + ivec2(size, 0), direct + Shade(h, merged));', 1)]),
 ('a12-ris-weight-is-target', 'a point on the lamp weighed by its target alone, not its target over its pdf', 'Lesson 146',
  [(G, '        const float weight = target * kLampArea;', '        const float weight = target;', 1)]),
 ('a13-ris-w-without-count', 'the lamp reservoir\'s W without the count: the sum over the target alone', 'Lesson 146',
  [(G, 'pick.weightSum / (float(pick.count) * pick.targetPdf);', 'pick.weightSum / pick.targetPdf;', 1)]),
 ('a14-no-shadow-ray', 'no shadow ray for the lamp point kept', 'Lesson 146',
  [(G, '    if (pick.W > 0.0 && Visible(o, pick.y))', '    if (pick.W > 0.0)', 1)]),
 ('a15-keep-test-reversed', 'the keep test reversed: a point kept when u x the sum is above its weight', 'Lesson 146',
  [(G, '        if (u * pick.weightSum < weight)', '        if (u * pick.weightSum > weight)', 1)]),
 ('a16-no-mis-weights', 'no MIS weights: both of the bounce point\'s samples counted in full', 'Lesson 141',
  [(G, 'sum += h.albedo / kPi * kLe * cosHere / pdfLamp * (pdfLamp / (pdfLamp + pdfCosine));',
       'sum += h.albedo / kPi * kLe * cosHere / pdfLamp;', 1),
   (G, 'sum += h.albedo / kPi * kLe * cosW / pdfCosine * (pdfCosine / (pdfLamp + pdfCosine));',
       'sum += h.albedo / kPi * kLe * cosW / pdfCosine;', 1)]),
 ('a17-lamp-pdf-per-area', 'the lamp\'s pdf per unit of area, 1 / area, not per solid angle', 'Lesson 141',
  [(G, 'const float pdfLamp = d2 / (cosLamp * kLampArea), pdfCosine = cosHere / kPi;',
       'const float pdfLamp = 1.0 / kLampArea, pdfCosine = cosHere / kPi;', 1),
   (G, 'const float pdfLamp = t * t / (w.y * kLampArea), pdfCosine = cosW / kPi;',
       'const float pdfLamp = 1.0 / kLampArea, pdfCosine = cosW / kPi;', 1)]),
 ('a18-no-cosine-hits', 'a cosine-weighted direction that meets the lamp not counted', 'Lesson 141',
  [(G, '    if (Trace(o, w, 10.0, t, primitive) == kLamp && w.y > 0.0)', '    if (false && Trace(o, w, 10.0, t, primitive) == kLamp && w.y > 0.0)', 1)]),
 ('a19-weights-swapped', 'each sample weighed by the other\'s share of the pdfs', 'Lesson 141',
  [(G, '* (pdfLamp / (pdfLamp + pdfCosine));', '* (pdfCosine / (pdfLamp + pdfCosine));', 1),
   (G, '* (pdfCosine / (pdfLamp + pdfCosine));\n    }\n    return sum;', '* (pdfLamp / (pdfLamp + pdfCosine));\n    }\n    return sum;', 1)]),
 ('a20-no-pass-barrier', 'no barrier between the two passes', 'Lesson 150',
  [(C, '        storageBarrier();   // pass 1 reads what pass 0 wrote, at other pixels\n', '', 1)]),
 ('a21-ray-to-the-point', 'the shadow and visibility rays to the point\'s full distance', 'Lessons 146 and 150',
  [(G, 'return Trace(o, d / l, l * (1.0 - 1e-4), t, primitive) < 0;', 'return Trace(o, d / l, l, t, primitive) < 0;', 1)]),
 # App B
 ('b01-no-jacobian', 'a neighbour\'s weight not multiplied by the Jacobian', 'Lesson 150',
  [(K, '                jacobian = Jacobian(h.p, there.point.xyz, samplePoints.s[at].point.xyz, samplePoints.s[at].normal.xyz);\n', '', 1)]),
 ('b02-jacobian-upside-down', 'the Jacobian upside down: here and there swapped', 'Lesson 150',
  [(K, 'jacobian = Jacobian(h.p, there.point.xyz,', 'jacobian = Jacobian(there.point.xyz, h.p,', 1)]),
 ('b03-count-not-summed', 'the combined count not summed', 'Lesson 150',
  [(K, '    into.count += other.count;\n', '', 1)]),
 ('b04-history-not-capped', 'the stored count not capped at 20', 'Lesson 150',
  [(K, '        merged.count = min(merged.count, kCap);   // what next frame reads counts at most kCap\n', '', 1)]),
 ('b05-any-surface', 'neighbours on another surface not left out', 'Lesson 150',
  [(K, 'if (there.point.w == 0.0 || dot(there.normal.xyz, h.n) < 0.9 || abs(dot(h.n, there.point.xyz - h.p)) > 0.05)',
       'if (there.point.w == 0.0)', 1)]),
 ('b06-reference-this-frame', 'the reference not summed over the frames: this frame\'s bounces alone', 'Lesson 150',
  [(K, 'const vec4 before = push.frame == 0u ? vec4(0.0) : sums.s[index].reference;', 'const vec4 before = vec4(0.0);', 1)]),
 ('b07-reference-without-albedo', 'the reference\'s bounces not multiplied by the albedo here', 'Lesson 150',
  [(K, '                sum += h.albedo * Bounced(hk, OffsetRayOrigin(hk.p, hk.n), rng);',
       '                sum += Bounced(hk, OffsetRayOrigin(hk.p, hk.n), rng);', 1)]),
 ('b08-no-guard', 'W without its guard: the sum over count x target even when nothing was kept', 'Lesson 149',
  [(K, 'r.W = (r.count == 0u || r.targetPdf <= 0.0) ? 0.0 : r.weightSum / (float(r.count) * r.targetPdf);',
       'r.W = r.weightSum / (float(r.count) * r.targetPdf);', 1)]),
 ('b09-surface-plus-one', 'the side of the room stored one too high', 'Lesson 149',
  [(K, 'Offer(fresh, h2.p, h2.n, uint(what2), L,', 'Offer(fresh, h2.p, h2.n, uint(what2) + 1u, L,', 1)]),
 ('b10-validate-surfaces-minus-one', 'ValidateReservoirs given the last side\'s index, 4, not the count of sides, 5', 'Lesson 149',
  [(R, 'ValidateReservoirs(written, kSurfaces, kCap)', 'ValidateReservoirs(written, kSurfaces - 1u, kCap)', 1)]),
 ('b11-validate-cap-minus-one', 'ValidateReservoirs given a cap of 19, not 20', 'Lesson 149',
  [(R, 'ValidateReservoirs(written, kSurfaces, kCap)', 'ValidateReservoirs(written, kSurfaces, kCap - 1u)', 1)]),
 ('b12-validate-part-zero', 'part 0 checked, pass 0\'s, not the part last frame\'s results went to', 'Lesson 149',
  [(R, 'const size_t part   = 1u + (frame - 1u) % 2u;', 'const size_t part   = 0u;', 1)]),
 ('b13-validate-this-frames-part', 'the part this frame will write checked, not the part last frame wrote', 'Lesson 149',
  [(R, 'const size_t part   = 1u + (frame - 1u) % 2u;', 'const size_t part   = 1u + frame % 2u;', 1)]),
 ('b14-no-host-barrier', 'no barrier from the shader\'s writes to the host\'s reads', 'Lesson 149',
  [(R, '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
''', '', 1)]),
 ('b15-eta-upside-down', 'the ratio of the indices upside down', 'Lesson 143',
  [(K, 'const float eta      = entering ? 1.0 / kEta : kEta;', 'const float eta      = entering ? kEta : 1.0 / kEta;', 1)]),
 ('b16-normal-not-flipped', 'the normal not turned to the side the ray comes from, on the way out', 'Lesson 143',
  [(K, 'const vec3  facing   = entering ? n : -n;', 'const vec3  facing   = n;', 1)]),
 ('b17-not-bent', 'the ray not bent: straight on through the glass', 'Lesson 143',
  [(K, 'const vec3  bent     = refract(d, facing, eta);', 'const vec3  bent     = d;', 1)]),
 ('b18-no-pass-barrier', 'no barrier between the two passes', 'Lesson 150',
  [(R, '        storageBarrier();   // pass 1 reads what pass 0 wrote, at other pixels\n', '', 1)]),
]

def unmarked(app):
    if os.environ.get('BASE'):   # a folder of working copies, 150a and 150b, in place of the answers
        return Path(os.environ['BASE']) / f'150{app}'
    d = Path(tempfile.mkdtemp())
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(HERE.parent / 'answer' / app), str(d)],
                   check=True, capture_output=True)
    return d

(HERE / 'variants').mkdir(exist_ok=True)
for old in (HERE / 'variants').glob('*.patch'):
    old.unlink()
bases = {}
for name, mistake, topic, edits in V:
    app = name[0]
    base = bases.setdefault(app, unmarked(app))
    texts = {}
    for f, old, new, count in edits:
        t = texts.get(f, (base / f).read_text())
        assert t.count(old) == count, (name, f, old, t.count(old))
        texts[f] = t.replace(old, new)
    out = [f'Mistake: {mistake}\n', f'Topic: {topic}\n']
    for f, t in texts.items():
        out += difflib.unified_diff((base / f).read_text().splitlines(True), t.splitlines(True), 'a/' + f, 'b/' + f)
    (HERE / 'variants' / f'{name}.patch').write_text(''.join(out))
print(len(V), 'patches')
