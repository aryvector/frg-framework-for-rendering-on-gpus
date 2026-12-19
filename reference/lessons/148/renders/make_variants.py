#!/usr/bin/env python3
"""Lesson 148's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py
(BASE=folder: take the working copies BASE/148a and BASE/148b in place of the answers)."""
import difflib, os, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
G, C = 'Source/Shaders/carousel.comp', 'Source/Carousel.cpp'
N, B = 'Source/Shaders/neighbours.comp', 'Source/Neighbours.cpp'

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-no-temporal-reuse', 'no temporal reuse: last frame\'s reservoir never combined', 'Lesson 148',
  [(G, 'if (camera.hasHistory != 0u && all(', 'if (false && camera.hasHistory != 0u && all(', 1)]),
 ('a02-reuse-on-the-left', 'the left panel shaded with the combined reservoir too', 'Lesson 148',
  [(G, '    Put(pixel, Shade(s, fresh));', '    Put(pixel, Shade(s, merged));', 1)]),
 ('a03-count-not-summed', 'the combine counts 1 for the other reservoir, not its count', 'Lesson 148',
  [(G, '    into.count = before + other.count;\n', '', 1)]),
 ('a04-weight-without-target-here', 'the other reservoir weighed by its W and count alone, without the target here', 'Lesson 148',
  [(G, 'UpdateReservoir(into, other.light, targetHere * other.W * float(other.count), targetHere, u);',
       'UpdateReservoir(into, other.light, other.W * float(other.count), targetHere, u);', 1)]),
 ('a05-history-not-capped', 'the history\'s count not capped at 20 frames\' candidates', 'Lesson 148',
  [(G, '            history.count = min(history.count, kCapFrames * camera.candidates);\n', '', 1)]),
 ('a06-history-from-this-part', 'last frame\'s reservoirs read from the part this frame writes', 'Lesson 148',
  [(G, 'const uint at = previous + uint(from.y * size + from.x);', 'const uint at = current + uint(from.y * size + from.x);', 1)]),
 ('a07-no-motion-vector', 'no reprojection: the history read at this pixel, not where last frame\'s camera put the point', 'Lesson 147',
  [(G, 'const ivec2 from = ivec2(floor((last.xy / last.w * 0.5 + 0.5) * float(size)));', 'const ivec2 from = pixel;', 1)]),
 ('a08-last-matrix-not-kept', 'last frame\'s view-projection not kept: this frame\'s sent in its place', 'Lesson 147',
  [(C, 'camera.previousViewProjection = frame.Index() == 0u ? viewProjection : previousViewProjection_;',
       'camera.previousViewProjection = viewProjection;', 1)]),
 ('a09-no-divide-by-w', 'last frame\'s clip position not divided by w', 'Lesson 147',
  [(G, 'ivec2(floor((last.xy / last.w * 0.5 + 0.5) * float(size)))', 'ivec2(floor((last.xy * 0.5 + 0.5) * float(size)))', 1)]),
 ('a10-no-depth-test', 'no depth test: every pixel on screen takes the history it lands on', 'Lesson 147',
  [(G, 'if (abs(depths.d[at] - last.w) <= 0.01 * last.w)', 'if (true)', 1)]),
 ('a11-no-off-screen-test', 'no off-screen test: a point last frame did not see reads the buffer outside the picture', 'Lesson 147',
  [(G, 'if (camera.hasHistory != 0u && all(greaterThanEqual(from, ivec2(0))) && all(lessThan(from, ivec2(size))))',
       'if (camera.hasHistory != 0u)', 1)]),
 ('a12-depth-of-this-frame', 'the depth test against the point\'s depth in this frame\'s view, not last frame\'s', 'Lesson 147',
  [(G, 'if (abs(depths.d[at] - last.w) <= 0.01 * last.w)',
       'if (abs(depths.d[at] - (camera.viewProjection * vec4(s.p, 1.0)).w) <= 0.01 * last.w)', 1)]),
 ('a13-seed-without-frame', 'the frame left out of the seed: every frame draws the same candidates', 'Lesson 139',
  [(G, 'camera.frame + 65536u * camera.seed);', '65536u * camera.seed);', 1)]),
 ('a14-one-stream', 'one stream for every pixel: the pixel left out of the seed', 'Lesson 139',
  [(G, 'PixelRng(uint(pixel.x), uint(pixel.y), uint(size), camera.frame', 'PixelRng(0u, 0u, uint(size), camera.frame', 1)]),
 ('a15-no-barrier', 'no barrier at the start of the frame', 'Lesson 148',
  [(C, '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '', 1)]),
 # App B
 ('b01-no-spatial-reuse', 'no spatial reuse: the neighbours counted but never combined', 'Lesson 148',
  [(N, '            CombineReservoirs(byRandom, other, Target(p, other.light), u);\n', '', 1),
   (N, '            CombineReservoirs(bySobol, other, Target(p, other.light), u);\n', '', 1)]),
 ('b02-count-not-summed', 'the combine counts 1 for the other reservoir, not its count', 'Lesson 148',
  [(N, '    into.count = before + other.count;\n', '', 1)]),
 ('b03-weight-without-target-here', 'a neighbour weighed by its W and count alone, without the target here', 'Lesson 148',
  [(N, 'UpdateReservoir(into, other.light, targetHere * other.W * float(other.count), targetHere, u);',
       'UpdateReservoir(into, other.light, other.W * float(other.count), targetHere, u);', 1)]),
 ('b04-any-surface', 'neighbours on another surface not left out', 'Lesson 148',
  [(N, '    return abs(heights.h[q.y * size + q.x] - height) <= kSameSurface;', '    return true;', 1)]),
 ('b05-itself-a-neighbour', 'the pixel itself not left out of its neighbours', 'Lesson 148',
  [(N, ' || q == p)', ')', 1)]),
 ('b06-own-not-first', 'the pixel\'s own reservoir not combined in', 'Lesson 148',
  [(N, '    CombineReservoirs(byRandom, own, Target(p, own.light), NextFloat(rng));\n    CombineReservoirs(bySobol, own, Target(p, own.light), NextFloat(rng));\n',
       '', 1)]),
 ('b07-dimension-1-as-0', 'the Sobol set\'s second dimension the same as its first', 'Lesson 144',
  [(N, 'ToUnitFloat(OwenScramble(SobolDimension1(k), seedY))', 'ToUnitFloat(OwenScramble(SobolDimension0(k), seedY))', 1)]),
 ('b08-no-scramble', 'the Sobol points not scrambled: every pixel the same 16 neighbours', 'Lesson 144',
  [(N, 'return Offset(vec2(ToUnitFloat(OwenScramble(SobolDimension0(k), seedX)),\n                       ToUnitFloat(OwenScramble(SobolDimension1(k), seedY))));',
       'return Offset(vec2(ToUnitFloat(SobolDimension0(k)), ToUnitFloat(SobolDimension1(k))));', 1)]),
 ('b09-scramble-not-reversed', 'the scramble without its two bit reversals', 'Lesson 144',
  [(N, '    x = bitfieldReverse(x);\n    x += seed;', '    x += seed;', 1),
   (N, '    x ^= x * 0x8d22f6e6u;\n    return bitfieldReverse(x);', '    x ^= x * 0x8d22f6e6u;\n    return x;', 1)]),
 ('b10-every-lane-adds', 'every invocation adds its subgroup\'s sum, not one of them', 'Lesson 62',
  [(N, '    if (subgroupElect())\n    {\n        atomicAdd(counts.n[0], randomSum);\n        atomicAdd(counts.n[1], sobolSum);\n    }',
       '    atomicAdd(counts.n[0], randomSum);\n    atomicAdd(counts.n[1], sobolSum);', 1)]),
 ('b11-no-subgroup-sum', 'one invocation a subgroup adds its own count, not the subgroup\'s sum', 'Lesson 62',
  [(N, 'const uint randomSum = subgroupAdd(takenRandom), sobolSum = subgroupAdd(takenSobol);',
       'const uint randomSum = takenRandom, sobolSum = takenSobol;', 1)]),
 ('b12-counts-not-cleared', 'the counters not filled with 0 at the start of each frame', 'Lesson 62',
  [(B, '    vkCmdFillBuffer(cb, counts_->Handle(), 0u, VK_WHOLE_SIZE, 0u);\n', '', 1)]),
 ('b13-no-barrier-before-reuse', 'no barrier between the fresh reservoirs and their reuse', 'Lesson 148',
  [(B, '        if (pass > 0u)', '        if (pass == 2u)', 1)]),
 ('b14-no-barrier-before-poster', 'no barrier between the counts and the poster', 'Lesson 62',
  [(B, '        if (pass > 0u)', '        if (pass == 1u)', 1)]),
]

def unmarked(app):
    if os.environ.get('BASE'):   # a folder of working copies, 148a and 148b, in place of the answers
        return Path(os.environ['BASE']) / f'148{app}'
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
