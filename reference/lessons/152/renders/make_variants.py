"""Lesson 152's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python3 make_variants.py
(BASE=folder: take the working copies BASE/152a and BASE/152b in place of the answers)."""
import difflib, os, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
T, F, S, C = 'Source/Shaders/trace.comp', 'Source/Shaders/filter.comp', 'Source/Shaders/show.comp', 'Source/Denoised.cpp'
P, K, R = 'Source/Shaders/scene.comp', 'Source/Shaders/footprint.comp', 'Source/Footprints.cpp'
G, Q = 'Source/Shaders/compose.comp', 'Source/Shaders/ring.vert'

BARRIER = '''        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
'''

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-no-accumulation', 'no accumulation: every frame replaces the history', 'Lesson 152',
  [(T, 'const float alpha = max(1.0 / float(length + 1u), kAlphaFloor);', 'const float alpha = 1.0;', 1)]),
 ('a02-no-alpha-floor', 'alpha without its floor of 0.2: a plain average of every frame', 'Lesson 152',
  [(T, 'const float alpha = max(1.0 / float(length + 1u), kAlphaFloor);', 'const float alpha = 1.0 / float(length + 1u);', 1)]),
 ('a03-square-missing', 'the variance E[x^2] - E[x]: the mean not squared', 'Lesson 152',
  [(T, 'max(m.y - m.x * m.x, 0.0)', 'max(m.y - m.x, 0.0)', 1)]),
 ('a04-no-brightness-guide', 'the brightness guide left out: depth and normal alone', 'Lesson 152',
  [(F, '            if (pass.byNoise != 0u)\n                w *= BrightnessWeight(bP, Brightness(tap.rgb), centre.a);\n', '', 1)]),
 ('a05-variance-not-carried', 'the variance not carried: each pass passes on what it read', 'Lesson 152',
  [(F, 'vec4(sum / weights, varianceSum / (weights * weights))', 'vec4(sum / weights, centre.a)', 1)]),
 ('a06-variance-not-root', 'the guide divides by the variance, not its square root', 'Lesson 152',
  [(F, 'kSigmaBrightness * sqrt(max(variance, 0.0))', 'kSigmaBrightness * max(variance, 0.0)', 1)]),
 ('a07-short-history-trusted', 'a history under 4 frames trusted: its variance from its moments, 0 after one frame', 'Lesson 152',
  [(T, 'length + 1u < 4u ? 1.0 : max(', 'false ? 1.0 : max(', 1)]),
 ('a08-moments-not-averaged', 'the moments not averaged: this frame\'s alone', 'Lesson 152',
  [(T, '        m    = mix(imageLoad(lastMoments, from).xy, m, alpha);\n', '', 1)]),
 ('a09-no-reprojection', 'no reprojection: the history read at this pixel, not where last frame\'s camera put the point', 'Lesson 147',
  [(T, 'const ivec2 from = ivec2(floor((last.xy / last.w * 0.5 + 0.5) * float(size)));', 'const ivec2 from = pixel;', 1)]),
 ('a10-last-matrix-not-kept', 'last frame\'s view-projection not kept: this frame\'s sent in its place', 'Lesson 147',
  [(C, 'camera.previousViewProjection = frame.Index() == 0u ? viewProjection : previousViewProjection_;',
       'camera.previousViewProjection = viewProjection;', 1)]),
 ('a11-no-divide-by-w', 'last frame\'s clip position not divided by w', 'Lesson 147',
  [(T, 'ivec2(floor((last.xy / last.w * 0.5 + 0.5) * float(size)))', 'ivec2(floor((last.xy * 0.5 + 0.5) * float(size)))', 1)]),
 ('a12-no-depth-test', 'no depth test: every pixel on screen takes the history it lands on', 'Lesson 147',
  [(T, ' &&\n        abs(imageLoad(lastDepth, from).x - last.w) <= 0.01 * last.w)', ')', 1)]),
 ('a13-no-off-screen-test', 'no off-screen test: a point last frame did not see reads outside last frame\'s images', 'Lesson 147',
  [(T, 'camera.hasHistory != 0u && all(greaterThanEqual(from, ivec2(0))) && all(lessThan(from, ivec2(size))) &&',
       'camera.hasHistory != 0u &&', 1)]),
 ('a14-depth-of-this-frame', 'the depth test against the point\'s depth in this frame\'s view, not last frame\'s', 'Lesson 147',
  [(T, 'abs(imageLoad(lastDepth, from).x - last.w) <= 0.01 * last.w', 'abs(imageLoad(lastDepth, from).x - w) <= 0.01 * last.w', 1)]),
 ('a15-no-depth-weight', 'the depth weight left out', 'Lesson 151',
  [(F, '                      DepthWeight(zP, zQ, gradient, length(vec2(dx, dy)) * float(pass.gap)) *\n', '', 1)]),
 ('a16-no-normal-weight', 'the normal weight left out', 'Lesson 151',
  [(F, ' *\n                      NormalWeight(nP, OctDecode(imageLoad(normal, q).xy));', ';', 1)]),
 ('a17-no-gradient', 'the depth weight with a gradient of 0: every surface taken as seen straight on', 'Lesson 151',
  [(F, 'const float gradient = DepthGradient(pixel, size, zP);', 'const float gradient = 0.0;', 1)]),
 ('a18-gaps-of-1', 'the gaps not the plan\'s: taps 1 apart in every pass', 'Lesson 151',
  [(F, 'ivec2(dx, dy) * int(pass.gap)', 'ivec2(dx, dy)', 1), (F, 'length(vec2(dx, dy)) * float(pass.gap)', 'length(vec2(dx, dy))', 1)]),
 ('a19-not-divided', 'the sum not divided by the weights', 'Lesson 151',
  [(F, 'vec4(sum / weights, varianceSum / (weights * weights))', 'vec4(sum, varianceSum / (weights * weights))', 1)]),
 ('a20-four-passes-shown', 'the noise-guided panel read from ping: four passes\' result', 'Lesson 151',
  [(S, 'layout(set = 0, binding = 16, rgba16f) uniform readonly image2D pong;',
       'layout(set = 0, binding = 15, rgba16f) uniform readonly image2D pong;   // ping, under pong\'s name', 1)]),
 ('a21-no-barrier-after-trace', 'no barrier between the trace and the filter', 'Lesson 152',
  [(C, '    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);\n    between();\n\n    // The filter',
       '    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);\n\n    // The filter', 1)]),
 ('a22-images-not-general', 'the history images left in UNDEFINED: never moved to GENERAL', 'Lesson 152',
  [(C, '    if (frame.Index() == 0u)\n        for', '    if (false)\n        for', 1)]),
]
HEAT = "const float w = kB3[dx + 2] * kB3[dy + 2] * DepthWeight(guide.w, g.w, gradient, length(vec2(dx, dy)) * float(gap)) *\n                            NormalWeight(guide.xyz, g.xyz) * BrightnessWeight(bP, Brightness(tap.rgb), c.w);"
V += [
 # App B
 ('b01-no-brightness-guide', 'the brightness guide left out: depth and normal alone', 'Lesson 152',
  [(K, HEAT, HEAT.replace(' * BrightnessWeight(bP, Brightness(tap.rgb), c.w)', ''), 1)]),
 ('b02-variance-not-carried', 'the variance not carried: each pass passes on what it read', 'Lesson 152',
  [(K, 'vec4(sum / weights, varianceSum / (weights * weights))', 'vec4(sum / weights, c.w)', 1)]),
 ('b03-variance-not-root', 'the guide divides by the variance, not its square root', 'Lesson 152',
  [(K, 'kSigmaBrightness * sqrt(max(variance, 0.0))', 'kSigmaBrightness * max(variance, 0.0)', 1)]),
 ('b04-moments-not-averaged', 'the moments not averaged: this frame\'s alone, so the variance is 0', 'Lesson 152',
  [(P, '        moment = mix(imageLoad(moments, pixel).xy, moment, alpha);\n', '', 1)]),
 ('b05-square-missing', 'the variance E[x^2] - E[x]: the mean not squared', 'Lesson 152',
  [(P, 'max(moment.y - moment.x * moment.x, 0.0)', 'max(moment.y - moment.x, 0.0)', 1)]),
 ('b06-sparks-not-divided', 'the sparks summed with the weights but not divided by them', 'Lesson 152',
  [(K, 'const float sparkOut  = spark / weights;', 'const float sparkOut  = spark;', 1)]),
 ('b07-no-barrier-in-tile', 'no barrier() between loading the tile and reading it', 'Lesson 57',
  [(K, '    barrier();   // every point loaded before any is read\n', '', 1)]),
 ('b08-no-halo', 'one point loaded an invocation: 64 of the tile\'s 144, no halo', 'Lesson 57',
  [(K, 'k < kTile * kTile; k += 64)', 'k < kTile * kTile; k += kTile * kTile)', 1)]),
 ('b09-pixels-as-a-plain-dispatch', 'the group\'s pixels taken as 8 x 8 neighbours, as a plain dispatch, the tile still the lattice', 'Lesson 57',
  [(K, 'const ivec2 pixel  = lattice + gap * (block * 8 + local);', 'const ivec2 pixel  = group * 8 + local;', 1)]),
 ('b10-tile-not-spaced', 'the tile loaded from neighbouring pixels, not spaced by the gap', 'Lesson 57',
  [(K, 'const ivec2 at = first + gap * ivec2(k % kTile, k / kTile);', 'const ivec2 at = first + ivec2(k % kTile, k / kTile);', 1)]),
 ('b11-one-sample', 'the rings drawn with one sample a pixel, straight into the image, no resolve', 'Lesson 45',
  [(R, 'Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)',
       'Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_1_BIT)', 1),
   (R, 'if (samples_ != VK_SAMPLE_COUNT_4_BIT)', 'if (samples_ != VK_SAMPLE_COUNT_1_BIT)', 1),
   (R, """    const VkRenderingAttachmentInfo colour =
        Rasterizer::MakeResolvingColorAttachment(ringSamples_->View(), rings_->View(), VkClearColorValue{{0.f, 0.f, 0.f, 0.f}});""",
       """    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = rings_->View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = VkClearColorValue{{0.f, 0.f, 0.f, 0.f}};""", 1)]),
 ('b12-pipeline-one-sample', 'the pipeline made for one sample a pixel, the image of 4', 'Lesson 45',
  [(R, '.SetSampleCount(samples_)', '.SetSampleCount(VK_SAMPLE_COUNT_1_BIT)', 1)]),
 ('b13-rings-not-general', 'the resolved rings left in COLOR_ATTACHMENT_OPTIMAL for the compose pass', 'Lesson 45',
  [(R, """    Resources::TransitionImage(cb, rings, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_GENERAL);
""", '', 1)]),
 ('b14-no-barrier-after-scene', 'no barrier between the scene pass and the first filter pass', 'Lesson 152',
  [(R, '    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);\n    between();\n\n    // Five passes',
       '    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);\n\n    // Five passes', 1)]),
]
if os.environ.get('ONLYAPP'):
    V = [v for v in V if v[0][0] == os.environ['ONLYAPP']]

def unmarked(app):
    if os.environ.get('BASE'):   # a folder of working copies, 152a and 152b, in place of the answers
        return Path(os.environ['BASE']) / f'152{app}'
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
