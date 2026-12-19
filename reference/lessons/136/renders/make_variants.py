"""Lesson 136's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
A, B = 'Source/Converge.cpp', 'Source/Shaders/converge.comp'
P, BA, R, BR = 'Source/Poster.cpp', 'Source/Shaders/balls.comp', 'Source/Shaders/reduce.comp', 'Source/Shaders/bars.comp'

V = [  # name, mistake, topic, [(file, old, new, count)]
 ('a01-no-proceed', 'no rayQueryProceedEXT: the queries are never walked', 'Lesson 126',
  [(B, 'while (rayQueryProceedEXT(q)) {}', '', 1), (B, 'while (rayQueryProceedEXT(ray)) {}', '', 1)]),
 ('a02-darts-under-diagonal', 'a dart counted inside when x + y < 1, not x * x + y * y < 1', 'Lesson 136',
  [(B, 'if (x * x + y * y < 1.0)', 'if (x + y < 1.0)', 1)]),
 ('a03-not-averaged', 'the picture shows this frame\'s estimate, not the running mean', 'accumulation',
  [(B, 'imageStore(picture, pixel, vec4(shown.r >= 0.0 ? shown : vec3(mean), 1.0));',
       'imageStore(picture, pixel, vec4(shown.r >= 0.0 ? shown : vec3(estimate), 1.0));', 1)]),
 ('a04-weight-one-half', 'each new frame weighs one half: mean = (before + estimate) / 2', 'accumulation',
  [(B, 'mean = before + (estimate - before) / float(push.frame + 1u);', 'mean = (before + estimate) * 0.5;', 1)]),
 ('a05-sum-not-divided', 'the estimates added up, not averaged: mean = before + estimate', 'accumulation',
  [(B, 'mean = before + (estimate - before) / float(push.frame + 1u);', 'mean = before + estimate;', 1)]),
 ('a06-same-seed-every-frame', 'a new generator made every frame, so every frame gets the same seed', 'CpuRandom',
  [(A, 'const Push push{static_cast<uint32_t>(frame.Index()), random_.Next(), samples_};',
       'const Push push{static_cast<uint32_t>(frame.Index()), Common::CpuRandom(seed_).Next(), samples_};', 1)]),
 ('a07-pixel-not-in-seed', 'the pixel left out of the seed: the state is the frame\'s seed alone', 'per-pixel random',
  [(B, 'uint state = Hash(uint(pixel.y) * uint(size.x) + uint(pixel.x)) ^ push.frameSeed;',
       'uint state = push.frameSeed;', 1)]),
 ('a08-frame-seed-unused', 'the frame\'s seed left out of the shader: the state is the hash of the pixel alone', 'per-pixel random',
  [(B, 'uint state = Hash(uint(pixel.y) * uint(size.x) + uint(pixel.x)) ^ push.frameSeed;',
       'uint state = Hash(uint(pixel.y) * uint(size.x) + uint(pixel.x));', 1)]),
 ('a09-uniform-directions', 'occlusion rays uniform over the hemisphere, still counted 1 or 0', 'Lesson 131',
  [(B, 'return AboutNormal(vec3(cos(phi) * s, sin(phi) * s, sqrt(1.0 - r)), n);',
       'return AboutNormal(vec3(cos(phi) * sqrt(1.0 - r * r), sin(phi) * sqrt(1.0 - r * r), r), n);', 1)]),
 ('a10-rays-one-long', 'occlusion rays only 1 long, a radius as Lesson 131\'s App A uses', 'Lesson 131',
  [(B, 'rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 0xFF, o, 0.0, d, 1000.0);',
       'rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 0xFF, o, 0.0, d, 1.0);', 1)]),
 ('a11-hits-counted', 'the rays that meet something counted, not those that meet nothing', 'Lesson 131',
  [(B, 'if (!Blocked(origin, CosineDirection(n, state)))', 'if (Blocked(origin, CosineDirection(n, state)))', 1)]),
 ('a12-no-offset', 'occlusion rays from the hit point itself, not OffsetRayOrigin', 'Lesson 129',
  [(B, 'const vec3 origin = OffsetRayOrigin(p, n);', 'const vec3 origin = p;', 1)]),
 ('a13-offset-inwards', 'OffsetRayOrigin given the normal turned round: the origin moved into the surface', 'Lesson 129',
  [(B, 'const vec3 origin = OffsetRayOrigin(p, n);', 'const vec3 origin = OffsetRayOrigin(p, -n);', 1)]),
 ('a14-floor-one-square', 'the floor one square of 1000, two triangles whose corners\' coordinates are 500', 'Lesson 129',
  [(A, 'Common::MakePlane(kFloorSize, kFloorSquares)', 'Common::MakePlane(kFloorSize)', 1),
   (A, 'constexpr uint32_t kFloorSquares = 100u;', '[[maybe_unused]] constexpr uint32_t kFloorSquares = 100u;', 1)]),
 ('a15-ball-normal-from-origin', 'the ball\'s normal taken from the origin, not from its centre', 'Lesson 136',
  [(B, ': normalize(p - kBallCentre);', ': normalize(p);', 1)]),
 ('a16-weight-one-over-frame', 'frame k weighed 1 / k, not 1 / (k + 1): frame 0 is dropped at frame 1', 'accumulation',
  [(B, 'mean = before + (estimate - before) / float(push.frame + 1u);',
       'mean = before + (estimate - before) / float(push.frame);', 1)]),
 ('a17-no-barrier-between-frames', 'no barrier before a later frame reads the average', 'accumulation',
  [(A, '''    else
        Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '', 1)]),
 ('a18-average-undefined-every-frame', 'the average moved from UNDEFINED every frame, which lets its contents go', 'accumulation',
  [(A, '''    if (frame.Index() == 0u)
        Resources::TransitionImage(cb, average_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                   VK_IMAGE_LAYOUT_GENERAL);
    else
        Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '''    (void)shader;
    Resources::TransitionImage(cb, average_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_GENERAL);
''', 1)]),
 ('a19-frame-zero-reads-too', 'frame 0 reads the average as well, before anything wrote it', 'accumulation',
  [(B, 'if (push.frame > 0u)\n', 'if (true)\n', 1)]),
 ('a20-sixteen-darts', 'the option --samples defaulting to 16, not 4', 'Lesson 136',
  [('Source/Converge.hpp', 'uint32_t samples_{4u};', 'uint32_t samples_{16u};', 1)]),

 ('b01-no-curve', 'everything stored as linear light: no sRGB curve', 'Lesson 46',
  [(BA, 'vec4(LinearToSrgb(kBackground), 1.0)', 'vec4(kBackground, 1.0)', 1),
   (BA, 'vec4(LinearToSrgb(vec3(shown)), 1.0)', 'vec4(vec3(shown), 1.0)', 1),
   (BR, 'vec4(LinearToSrgb(colour), 1.0)', 'vec4(colour, 1.0)', 1)]),
 ('b02-background-linear', 'the background stored as linear light, the balls through the curve', 'Lesson 46',
  [(BA, 'vec4(LinearToSrgb(kBackground), 1.0)', 'vec4(kBackground, 1.0)', 1)]),
 ('b03-gamma-2-2', 'the 2.2 shortcut, pow(l, 1 / 2.2), for the curve', 'Lesson 46',
  [(BA, 'return mix(l * 12.92, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, greaterThan(l, vec3(0.0031308)));',
        'return pow(l, vec3(1.0 / 2.2));', 1)]),
 ('b04-error-after-curve', 'the error measured on the stored numbers, after the curve, not in light', 'Lesson 46',
  [(BA, 'const float error = shown - exact;',
        'const float error = LinearToSrgb(vec3(shown)).r - LinearToSrgb(vec3(exact)).r;', 1)]),
 ('b05-pdf-one-over-pi', 'the uniform pdf written 1 / pi, not 1 / (2 pi)', 'Lesson 136',
  [(BA, '/ (1.0 / (2.0 * kPi));', '/ (1.0 / kPi);', 1)]),
 ('b06-no-cosine', 'the cosine left out of the sample', 'Lesson 136',
  [(BA, 'sum += (kAlbedo / kPi) * Sky(w) * dot(w, n) / (1.0 / (2.0 * kPi));',
        'sum += (kAlbedo / kPi) * Sky(w) / (1.0 / (2.0 * kPi));', 1)]),
 ('b07-one-sample-everywhere', 'every panel one sample', 'Lesson 136',
  [(BA, 'const uint samples = 1u << (2u * uint(panel));', 'const uint samples = 1u;', 1)]),
 ('b08-sum-divided-by-four', 'the sum divided by 4 whatever the panel\'s count', 'Lesson 136',
  [(BA, 'shown = sum / float(samples);', 'shown = sum / 4.0;', 1)]),
 ('b09-pixel-not-in-seed', 'the pixel left out of the seed: the state is the seed alone', 'Lesson 136',
  [(BA, 'uint state = Hash(index) ^ push.seed;', 'uint state = push.seed;', 1)]),
 ('b10-no-barrier-in-tree', 'no barrier() inside the tree\'s loop', 'Lesson 58',
  [(R, '''            partial[lane] += partial[lane + stride];
        barrier();''', '''            partial[lane] += partial[lane + stride];''', 1)]),
 ('b11-tree-from-64', 'the tree\'s strides starting at 64, not 128', 'Lesson 58',
  [(R, 'for (uint stride = 128u;', 'for (uint stride = 64u;', 1)]),
 ('b12-one-group', 'the reduction dispatched as one group, not one a panel', 'Lesson 58',
  [(P, 'run(*reduce_, kPanels, 1u);', 'run(*reduce_, 1u, 1u);', 1)]),
 ('b13-no-root', 'the root left out: the mean of the squared errors', 'Lesson 58',
  [(R, 'rms[panel] = sqrt(partial[0] / float(push.panel * push.panel));', 'rms[panel] = partial[0] / float(push.panel * push.panel);', 1)]),
 ('b14-one-invocation-sums', 'the first barrier() left out: the tree starts before every sum is in shared memory', 'Lesson 58',
  [(R, '''    partial[lane] = sum;
    barrier();''', '''    partial[lane] = sum;''', 1)]),
 ('b15-no-barrier-before-reduce', 'no barrier between the balls and the reduction', 'Lesson 58',
  [(P, '''    Sync::RecordMemoryBarrier(cb, shader, write, shader, readWrite);
    // One group a panel''', '''    // One group a panel''', 1)]),
 ('b16-no-barrier-before-bars', 'no barrier between the reduction and the bars', 'Lesson 58',
  [(P, '''    Sync::RecordMemoryBarrier(cb, shader, write, shader, readWrite);
    // The bars''', '''    // The bars''', 1)]),
]


def main():
    out = HERE / 'variants'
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
