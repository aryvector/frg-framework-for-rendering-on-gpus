"""Lesson 142's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
M, A = 'Source/Shaders/mirrors.comp', 'Source/MirrorBox.cpp'
P, B = 'Source/Shaders/poster.comp', 'Source/VariancePoster.cpp'

HIT = ('                radiance += throughput * kLightLight * pdfLobe / (pdfLobe + PdfLight(t * t, '
       'dot(normalize(q - kLightAt), -l)));')
NEE = '    return Brdf(n, v, w, f0, roughness) * kLightLight * cosTheta / (pdfLight + PdfLobe(n, v, w, roughness));'
NEE_OWN = '    return Brdf(n, v, w, f0, roughness) * kLightLight * cosTheta / pdfLight;'
HIT_FULL = '                radiance += throughput * kLightLight;'
LOOP = '''        for (uint s = 0u; s < push.samples; ++s)
        {
            const float x = Path(at, band, rng);'''

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-not-divided', 'the roulette: a path that goes on not divided by its chance of going on', 'Lesson 142',
  [(M, '                throughput /= survive;\n', '', 1)]),
 ('a02-divided-by-ending', 'the roulette: divided by the chance of ending, not of going on', 'Lesson 142',
  [(M, 'throughput /= survive;', 'throughput /= 1.0 - survive;', 1)]),
 ('a03-wrong-way-round', 'the roulette: the test the wrong way round, the path ending when the number is below the chance', 'Lesson 142',
  [(M, 'if (NextFloat(rng) >= survive)', 'if (NextFloat(rng) < survive)', 1)]),
 ('a04-no-sure-walls', 'the roulette played from the first wall, with no sure walls', 'Lesson 142',
  [(M, 'if (panel == 1 && wall >= kSureWalls)', 'if (panel == 1 && wall >= 1)', 1)]),
 ('a05-left-plays-too', 'the left panel plays the roulette too, with no limit', 'Lesson 142',
  [(M, '            if (panel == 0 && wall == kSureWalls)\n                break;\n', '', 1),
   (M, 'if (panel == 1 && wall >= kSureWalls)', 'if (wall >= kSureWalls)', 1)]),
 ('a06-right-stops-too', 'the right panel stops after three walls too', 'Lesson 142',
  [(M, 'if (panel == 0 && wall == kSureWalls)', 'if (wall == kSureWalls)', 1)]),
 ('a07-no-mis', 'MIS left out: both strategies counted in full, each over its own pdf', 'Lesson 141',
  [(M, HIT, HIT_FULL, 1), (M, NEE, NEE_OWN, 1)]),
 ('a08-light-own-pdf', "MIS: the light's sample over its own pdf alone", 'Lesson 141', [(M, NEE, NEE_OWN, 1)]),
 ('a09-lobe-hit-full', "MIS: the lobe's direction that meets the light counted in full", 'Lesson 141', [(M, HIT, HIT_FULL, 1)]),
 ('a10-no-light-sample', "MIS: the light's sample left out", 'Lesson 141',
  [(M, '            radiance += throughput * FromLight(origin, n, v, f0, roughness, rng);\n', '', 1)]),
 ('a11-no-lobe-hit', "MIS: the lobe's direction that meets the light left out", 'Lesson 141', [(M, HIT, '', 1)]),
 ('a12-light-pdf-d', "the light's pdf with d where d squared belongs", 'Lesson 141',
  [(M, 'd2 / (cosLight * 4.0', 'sqrt(d2) / (cosLight * 4.0', 1)]),
 ('a13-weight-one', 'the average: every frame given the weight 1', 'Lesson 138',
  [(A, 'static_cast<uint32_t>(frame.Index()), step.weight};', 'static_cast<uint32_t>(frame.Index()), 1.f};', 1)]),
 ('a14-same-numbers', 'the average: every frame the same random numbers, frame 0 pushed every time', 'Lesson 138',
  [(A, 'static_cast<uint32_t>(frame.Index()), step.weight};', '0u, step.weight};', 1)]),
 ('a15-key-every-frame', "the average: the key's scene version set to the frame's number", 'Lesson 138',
  [(A, '    key.maxBounces = kSureWalls;\n', '    key.maxBounces = kSureWalls;\n    key.sceneVersion = frame.Index();\n', 1)]),
 ('a16-update-swapped', 'the average: the update the wrong way round, estimate + (average - estimate) x weight', 'Lesson 138',
  [(M, 'after = before + (estimate - before) * push.weight;', 'after = estimate + (before - estimate) * push.weight;', 1)]),
 ('a17-two-steps-a-frame', 'the average: NextAccumulationFrame called twice a frame', 'Lesson 138',
  [(A, '    const PathTracing::AccumulationStep step = PathTracing::NextAccumulationFrame(accumulated_, key, samples_);\n',
    '    (void)PathTracing::NextAccumulationFrame(accumulated_, key, samples_);\n'
    '    const PathTracing::AccumulationStep step = PathTracing::NextAccumulationFrame(accumulated_, key, samples_);\n', 1)]),
 ('a18-no-barrier', "the average: no barrier before a frame reads the frame before's average", 'Lesson 138',
  [(A, '''    else
        Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '', 1)]),
 ('a19-floor-ceiling-swapped', "the box's floor and ceiling swapped in the corners' order", 'the box',
  [(A, '''    glm::vec3{-1, -1, -1}, glm::vec3{1, -1, -1}, glm::vec3{1, -1, 1},  glm::vec3{-1, -1, 1},    // floor, y = -1
    glm::vec3{-1, 1, -1},  glm::vec3{1, 1, -1},  glm::vec3{1, 1, 1},   glm::vec3{-1, 1, 1},     // ceiling, y = 1''',
    '''    glm::vec3{-1, 1, -1},  glm::vec3{1, 1, -1},  glm::vec3{1, 1, 1},   glm::vec3{-1, 1, 1},     // ceiling, y = 1
    glm::vec3{-1, -1, -1}, glm::vec3{1, -1, -1}, glm::vec3{1, -1, 1},  glm::vec3{-1, -1, 1},    // floor, y = -1''', 1)]),
 ('a20-floor-corners-across', "the floor's corners across the face, not round it", 'the box',
  [(A, 'glm::vec3{-1, -1, -1}, glm::vec3{1, -1, -1}, glm::vec3{1, -1, 1},  glm::vec3{-1, -1, 1},    // floor',
    'glm::vec3{-1, -1, -1}, glm::vec3{1, -1, -1}, glm::vec3{-1, -1, 1}, glm::vec3{1, -1, 1},    // floor', 1)]),
 ('a21-no-proceed', 'no rayQueryProceedEXT', 'Lesson 126',
  [(M, '    while (rayQueryProceedEXT(q)) {}\n', '', 1)]),
 # App B
 ('b01-not-divided', 'the roulette: a path that goes on not divided by 0.8', 'Lesson 142',
  [(P, '            throughput /= kSurvive;\n', '', 1)]),
 ('b02-divided-by-ending', 'the roulette: divided by 0.2, the chance of ending', 'Lesson 142',
  [(P, 'throughput /= kSurvive;', 'throughput /= 1.0 - kSurvive;', 1)]),
 ('b03-wrong-way-round', 'the roulette: the test the wrong way round', 'Lesson 142',
  [(P, 'if (NextFloat(rng) >= kSurvive)', 'if (NextFloat(rng) < kSurvive)', 1)]),
 ('b04-one-sure-bounce', 'band D with 1 sure bounce, not 3', 'Lesson 142',
  [(P, 'int[4](0, 0, 0, 3);', 'int[4](0, 0, 0, 1);', 1)]),
 ('b05-limit-kept', "bands C and D still ending their paths at band B's limit, with no roulette", 'Lesson 142',
  [(P, '''        else if (wall >= kSure[band])
        {
            if (NextFloat(rng) >= kSurvive)
                break;
            throughput /= kSurvive;
        }''', '''        else if (wall == kLimit[1])
            break;''', 1)]),
 ('b06-sum-not-divided', "the pixel's estimate: its paths added, not averaged", 'Lesson 136',
  [(P, 'imageStore(picture, pixel, vec4(vec3(mean), 1.0));', 'imageStore(picture, pixel, vec4(vec3(sum), 1.0));', 1)]),
 ('b07-error-not-over-root-n', "the standard error: the paths' spread, not divided by the square root of their number", 'Lesson 136',
  [(P, 'const float error    = sqrt(variance / n);', 'const float error    = sqrt(variance);', 1)]),
 ('b08-variance-over-n', 'the variance: over n, not n - 1', 'Lesson 136',
  [(P, '(squares - n * mean * mean) / (n - 1.0)', '(squares - n * mean * mean) / n', 1)]),
 ('b09-mean-not-taken-off', 'the variance: the squares without the mean taken off', 'Lesson 136',
  [(P, '(squares - n * mean * mean) / (n - 1.0)', 'squares / (n - 1.0)', 1)]),
 ('b10-same-numbers-each-path', "every path of a pixel the same numbers: the pixel's stream started again for each", 'Lesson 136',
  [(P, LOOP, LOOP.replace('            const float x', '            rng = PixelRng(uint(pixel.x), uint(pixel.y), uint(size.x), '
                                                    'PcgHash(push.seed) + push.frame);\n            const float x'), 1)]),
 ('b11-no-reset', "the timer's queries never reset", 'Lesson 80', [(B, '    timer_->Reset(cb);\n', '', 1)]),
 ('b12-band-never-ended', "band C's region never ended", 'Lesson 80',
  [(B, '        timer_->End(cb, b);\n', '        if (b != 2u)\n            timer_->End(cb, b);\n', 1)]),
 ('b13-begin-end-swapped', "each band's End recorded before its Begin", 'Lesson 80',
  [(B, '        timer_->Begin(cb, b);\n', '        timer_->End(cb, b);\n', 1),
   (B, '        vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);\n        timer_->End(cb, b);\n',
    '        timer_->Begin(cb, b);\n        vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);\n', 1)]),
 ('b14-no-whole', 'the region of the four bands together never written', 'Lesson 80',
  [(B, '    timer_->Begin(cb, kWhole);\n', '', 1), (B, '    timer_->End(cb, kWhole);\n', '', 1)]),
 ('b15-one-region', "all four bands timed in band A's region", 'Lesson 80',
  [(B, '        timer_->Begin(cb, b);\n', '', 1), (B, '        timer_->End(cb, b);\n', '', 1),
   (B, '    timer_->Begin(cb, kWhole);\n', '    timer_->Begin(cb, kWhole);\n    timer_->Begin(cb, 0u);\n', 1),
   (B, '    timer_->End(cb, kWhole);\n', '    timer_->End(cb, 0u);\n    timer_->End(cb, kWhole);\n', 1)]),
 ('b16-over-shortest', "the bars: each time over the shortest, not the longest", 'Lesson 80',
  [(B, '    double longest = 0.0;', '    double longest = 1e300;', 1),
   (B, '            longest = std::max(longest, *took);', '            longest = std::min(longest, *took);', 1)]),
 ('b17-no-barrier', 'no barrier between one band and the next', 'the bands',
  [(B, '''        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '', 1)]),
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
