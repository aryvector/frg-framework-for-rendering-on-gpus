#!/usr/bin/env python3
"""Lesson 146's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python3 make_variants.py"""
import difflib, os, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
G, C = 'Source/Shaders/lights.comp', 'Source/ThousandLights.cpp'
R, D, Dh = 'Source/Shaders/reservoirs.comp', 'Source/ReservoirDebug.cpp', 'Source/ReservoirDebug.hpp'

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-uniform-on-the-right', 'no reservoir on the right either: one light chosen uniformly a shadow ray', 'Lesson 146',
  [(G, 'const bool reservoir = pixel.x >= halfWidth;', 'const bool reservoir = false;', 1)]),
 ('a02-reservoir-on-the-left', 'the reservoir on the left too', 'Lesson 146',
  [(G, 'const bool reservoir = pixel.x >= halfWidth;', 'const bool reservoir = true;', 1)]),
 ('a03-target-brightness-only', 'the target the light\'s brightness alone, without cos(theta) / d^2', 'Lesson 146',
  [(G, 'return lights.light[k].brightness * max(dot(s.n, toLight) / sqrt(d2), 0.0) / d2;', 'return lights.light[k].brightness;', 1)]),
 ('a04-target-as-the-sample', 'the sample is the target times W, not the light\'s contribution times W', 'Lesson 146',
  [(G, 'sum += Unshadowed(s, r.kept) * r.contributionWeight;', 'sum += vec3(Target(s, r.kept) * r.contributionWeight);', 1)]),
 ('a05-w-without-m', 'W without M: the weight sum over the kept target alone', 'Lesson 145',
  [(G, 'r.weightSum / (float(r.count) * r.targetPdf);', 'r.weightSum / r.targetPdf;', 1)]),
 ('a06-weight-target-alone', 'each candidate weighed by its target alone, not its target over its chance', 'Lesson 145',
  [(G, 'UpdateReservoir(r, k, target * float(kLights), target, NextFloat(rng));', 'UpdateReservoir(r, k, target, target, NextFloat(rng));', 1)]),
 ('a07-keep-test-reversed', 'the keep test reversed: a candidate kept when u x sum is above its weight', 'Lesson 145',
  [(G, 'if (u * r.weightSum < weight)', 'if (u * r.weightSum > weight)', 1)]),
 ('a08-weight-after-test', 'the weight added to the sum after the keep test, not before', 'Lesson 145',
  [(G, '    r.weightSum += weight;\n    r.count += 1u;\n    if (u * r.weightSum < weight)\n    {\n        r.kept      = candidate;\n        r.targetPdf = targetPdf;\n        return true;\n    }\n    return false;',
       '    r.count += 1u;\n    const bool keep = u * r.weightSum < weight;\n    r.weightSum += weight;\n    if (keep)\n    {\n        r.kept      = candidate;\n        r.targetPdf = targetPdf;\n        return true;\n    }\n    return false;', 1)]),
 ('a09-no-guard', 'W without the guard: a reservoir that kept nothing divides 0 by 0', 'Lesson 145',
  [(G, '(r.count == 0u || r.targetPdf <= 0.0) ? 0.0 : r.weightSum', 'r.weightSum', 1)]),
 ('a10-no-chance', 'the light chosen uniformly not divided by its chance: counted once, not 1,024 times', 'Lesson 140',
  [(G, 'sum += c * float(kLights);', 'sum += c;', 1)]),
 ('a11-no-cosine', 'the contribution without cos(theta)', 'Lesson 140',
  [(G, 'return s.albedo / kPi * lights.light[k].intensity * cosTheta / d2;', 'return s.albedo / kPi * lights.light[k].intensity / d2;', 1)]),
 ('a12-d-not-squared', 'divided by d where d squared belongs, in the contribution and the target', 'Lesson 140',
  [(G, 'return s.albedo / kPi * lights.light[k].intensity * cosTheta / d2;', 'return s.albedo / kPi * lights.light[k].intensity * cosTheta / sqrt(d2);', 1),
   (G, 'max(dot(s.n, toLight) / sqrt(d2), 0.0) / d2;', 'max(dot(s.n, toLight) / sqrt(d2), 0.0) / sqrt(d2);', 1)]),
 ('a13-no-shadow-ray', 'no shadow ray: every light counted as seen', 'Lesson 140',
  [(G, 'return Trace(s.origin, toLight / d, d * (1.0 - 1e-4), t) < 0;', 'return true;', 1)]),
 ('a14-shadow-ray-tmax-100', 'the shadow ray run on past the light, to 100', 'Lesson 140',
  [(G, 'Trace(s.origin, toLight / d, d * (1.0 - 1e-4), t)', 'Trace(s.origin, toLight / d, 100.0, t)', 1)]),
 ('a15-no-proceed', 'no rayQueryProceedEXT: every query commits nothing', 'Lesson 126',
  [(G, '    while (rayQueryProceedEXT(q)) {}\n', '', 1)]),
 # App B
 ('b01-target-brightness-only', 'the target the lamp\'s brightness alone, without cos(theta) / d^2 and its falloff', 'Lesson 146',
  [(R, 'return lamp.brightness * max(toLamp.y / d, 0.0) / d2 * Falloff(d, lamp.range);', 'return lamp.brightness;', 1)]),
 ('b02-weight-target-alone', 'each candidate weighed by its target alone, not its target over its chance 1 / count', 'Lesson 146',
  [(R, 'UpdateReservoir(r, s, target * float(push.count), target, NextFloat(rng));', 'UpdateReservoir(r, s, target, target, NextFloat(rng));', 1)]),
 ('b03-w-without-m', 'W without M: the weight sum over the kept target alone', 'Lesson 146',
  [(R, 'r.weightSum / (float(r.count) * r.targetPdf);', 'r.weightSum / r.targetPdf;', 1)]),
 ('b04-no-guard', 'W without the guard: a reservoir that kept nothing divides 0 by 0', 'Lesson 146',
  [(R, '(r.count == 0u || r.targetPdf <= 0.0) ? 0.0 : r.weightSum', 'r.weightSum', 1)]),
 ('b05-list-is-first-slots', 'the list taken as slots 0 to 39, not the lit lamps\' slots', 'Lesson 41',
  [(D, '            list.slot[count++] = slotOf_[f];', '        {\n            list.slot[count] = count;\n            ++count;\n        }', 1)]),
 ('b06-out-lamp-kept-in-list', 'a lamp put out gives its slot back but stays in the list', 'Lesson 41',
  [(D, '            return Failed(ErrorCode::InvalidArgument, "lamp " + std::to_string(f) + " had no slot to give back");\n        slotOf_[f] = kNone;',
       '            return Failed(ErrorCode::InvalidArgument, "lamp " + std::to_string(f) + " had no slot to give back");', 1)]),
 ('b07-no-end-frame', 'no EndFrame: the slots given back never come free', 'Lesson 41',
  [(D, '    slots_.EndFrame();\n', '', 1)]),
 ('b08-table-of-40', 'a table of 40 slots, the lamps lit, with no room for those changed', 'Lesson 41',
  [(Dh, 'slots_{kLit + kChanged * 1u, 1u};', 'slots_{kLit, 1u};', 1),
   (D, 'constexpr uint32_t kSlots = ReservoirDebug::kLit + ReservoirDebug::kChanged * 1u;', 'constexpr uint32_t kSlots = ReservoirDebug::kLit;', 1)]),
 ('b09-check-no-isfinite', 'the checks without the test for NaN and infinity', 'Lesson 149, by hand',
  [(D, '    if (!std::isfinite(r.contributionWeight) || !std::isfinite(r.weightSum))\n        problems |= kNotFinite;\n', '', 1)]),
 ('b10-check-no-negative', 'the checks without the test for a negative W or sum', 'Lesson 149, by hand',
  [(D, '    if (r.contributionWeight < 0.f || r.weightSum < 0.f)\n        problems |= kNegative;\n', '', 1)]),
 ('b11-check-lamp-without-w', 'the lamp tested even when W is 0: an empty reservoir called bad', 'Lesson 149, by hand',
  [(D, 'if (r.contributionWeight > 0.f && (r.sample >= lit.size() || !lit[r.sample]))', 'if (r.sample >= lit.size() || !lit[r.sample])', 1)]),
 ('b12-check-slot-in-table', 'the lamp tested only as a slot of the table, lit or not', 'Lesson 149, by hand',
  [(D, 'if (r.contributionWeight > 0.f && (r.sample >= lit.size() || !lit[r.sample]))', 'if (r.contributionWeight > 0.f && r.sample >= lit.size())', 1)]),
 ('b13-check-no-cap', 'the checks without the test of the count against the candidates', 'Lesson 149, by hand',
  [(D, '    if (r.count > cap)\n        problems |= kCountOverCap;\n', '', 1)]),
 ('b14-check-no-weight-without-count', 'the checks without the test for a W with no candidate seen', 'Lesson 149, by hand',
  [(D, '    if (r.contributionWeight > 0.f && r.count == 0u)\n        problems |= kWeightWithoutCount;\n', '', 1)]),
 ('b15-checked-after-the-lamps-change', 'the last frame\'s reservoirs checked after this frame\'s lamps change', 'Lesson 149, by hand',
  [(D, '    const uint32_t k     = static_cast<uint32_t>(frame.Index());\n    uint32_t       tiles = 0u;\n    if (auto checked = CheckReservoirs(k).MoveInto(tiles); !checked)\n        return checked;\n',
       '    const uint32_t k     = static_cast<uint32_t>(frame.Index());\n    uint32_t       tiles = 0u;\n', 1),
   (D, '    uint32_t count = 0u;\n    if (auto written = WriteList().MoveInto(count); !written)\n        return written;\n',
       '    if (auto checked = CheckReservoirs(k).MoveInto(tiles); !checked)\n        return checked;\n    uint32_t count = 0u;\n    if (auto written = WriteList().MoveInto(count); !written)\n        return written;\n', 1)]),
 ('b16-no-barrier-between-passes', 'no barrier between pass 0\'s writes of the reservoirs and pass 1\'s reads', 'Lesson 146',
  [(D, '    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,\n                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', '', 1)]),
 ('b17-no-host-read-barrier', 'no barrier from the shader\'s writes to the CPU\'s reads of the reservoirs', 'Lesson 149, by hand',
  [(D, '    Resources::RecordHostReadBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', '', 1)]),
]

def unmarked(app):
    if os.environ.get('BASE'):   # a folder of working copies, 146a and 146b, in place of the answers
        return Path(os.environ['BASE']) / f'146{app}'
    d = Path(tempfile.mkdtemp())
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(HERE.parent / 'answer' / app), str(d)],
                   check=True, capture_output=True)
    return d

(HERE / 'variants').mkdir(exist_ok=True)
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
