"""Lesson 147's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
H, S, R = 'Source/Hindsight.cpp', 'Source/Shaders/scene.comp', 'Source/Shaders/reproject.comp'
G, A = 'Source/Ghosts.cpp', 'Source/Shaders/accumulate.comp'

HAND_OVER = '''    // Pass 2 reads what pass 1 wrote: the hand-over.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

'''
FRAME_BARRIER = '''    // Last frame's writes before this frame reads them, and its reads before this frame writes over them.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
'''
RIGHT = 'Accumulate(imageLoad(previousAverage, from + ivec2(2 * size.x, 0)), s)'

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-no-depth-test', 'no depth test: every pixel on screen valid', 'Lesson 147',
  [(R, 'if (abs(seen - m.z) > 0.01 * m.z)', 'if (false)', 1)]),
 ('a02-absolute-tolerance', 'the depths compared to an absolute 0.000001, not 1% of the depth', 'Lesson 147',
  [(R, 'if (abs(seen - m.z) > 0.01 * m.z)', 'if (abs(seen - m.z) > 0.000001)', 1)]),
 ('a03-depth-in-this-view', 'the point\'s depth taken in this frame\'s view, not last frame\'s', 'Lesson 147',
  [(S, 'vec4(previousPixel - (vec2(pixel) + 0.5), previous.w, 0.0)',
       'vec4(previousPixel - (vec2(pixel) + 0.5), (camera.viewProjection * vec4(p, 1.0)).w, 0.0)', 1)]),
 ('a04-truncated', 'last frame\'s pixel by a conversion to int, which rounds towards 0, not floor', 'Lesson 147',
  [(R, 'ivec2(floor(vec2(pixel) + 0.5 + m.xy))', 'ivec2(vec2(pixel) + 0.5 + m.xy)', 1)]),
 ('a05-no-off-screen-test', 'no off-screen test: last frame\'s targets read wherever the position falls', 'Lesson 147',
  [(R, 'if (camera.hasHistory != 0u && all(greaterThanEqual(from, ivec2(0))) && all(lessThan(from, size)))',
       'if (camera.hasHistory != 0u)', 1)]),
 ('a06-position-from-corner', 'last frame\'s position from the pixel\'s corner: the motion vector added to pixel, not pixel + 0.5', 'Lesson 147',
  [(R, 'ivec2(floor(vec2(pixel) + 0.5 + m.xy))', 'ivec2(floor(vec2(pixel) + m.xy))', 1)]),
 ('a07-no-divide-by-w', 'last frame\'s clip position not divided by its w', 'Lesson 24',
  [(S, '(previous.xy / previous.w * 0.5 + 0.5) * vec2(size)', '(previous.xy * 0.5 + 0.5) * vec2(size)', 1)]),
 ('a08-y-flipped', 'the viewport transform with y turned over: y_f = (1 - y_d) / 2 x height', 'Lesson 24',
  [(S, '(previous.xy / previous.w * 0.5 + 0.5) * vec2(size)',
       'vec2(previous.x / previous.w * 0.5 + 0.5, 0.5 - previous.y / previous.w * 0.5) * vec2(size)', 1)]),
 ('a09-previous-is-this-frame', 'last frame\'s matrix not kept: this frame\'s given as last frame\'s', 'Lesson 24',
  [(H, 'camera.previousViewProjection = frame.Index() == 0u ? viewProjection : previousViewProjection_;',
       'camera.previousViewProjection = viewProjection;', 1)]),
 ('a10-motion-from-corner', 'the motion vector measured from the pixel\'s corner, not its centre', 'Lesson 24',
  [(S, 'previousPixel - (vec2(pixel) + 0.5)', 'previousPixel - vec2(pixel)', 1)]),
 ('a11-ray-through-corner', 'the camera\'s ray through the pixel\'s corner, not its centre', 'Lesson 24',
  [(S, 'const vec2 ndc = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0;', 'const vec2 ndc = vec2(pixel) / vec2(size) * 2.0 - 1.0;', 1)]),
 ('a12-targets-output-size', 'the targets the output\'s size: scale 1, not 0.5', 'Lesson 94',
  [(H, 'half.scale = 0.5f;', 'half.scale = 1.0f;', 1)]),
 ('a13-poster-no-copy-source', 'the poster made without the CopySource use', 'Lesson 94',
  [(H, 'shown{TargetUse::Storage, TargetUse::CopySource}', 'shown{TargetUse::Storage}', 1)]),
 ('a14-targets-sampled', 'the targets made for Sampled, not Storage', 'Lesson 94',
  [(H, 'storage{TargetUse::Storage}', 'storage{TargetUse::Sampled}', 1)]),
 ('a15-no-hand-over', 'no barrier between pass 1\'s writes and pass 2\'s reads', 'Lesson 94',
  [(H, HAND_OVER, '', 1)]),
 ('a16-history-is-this-frame', 'last frame\'s bindings written with this frame\'s targets', 'Lesson 94',
  [(H, 'image(colour_[last])', 'image(colour_[k])', 1), (H, 'image(depth_[last])', 'image(depth_[k])', 1)]),
 ('a17-never-swapped', 'the same set every frame: the pairs never swap', 'Lesson 94',
  [(H, 'const VkDescriptorSet set = set_[frame.Index() % 2u];', 'const VkDescriptorSet set = set_[0];', 1)]),
 ('a18-targets-from-undefined', 'the targets moved from UNDEFINED every frame, not only the first', 'Lesson 94',
  [(H, '    if (frame.Index() == 0u)\n        for (const auto* image : {&colour_[0]', '    for (const auto* image : {&colour_[0]', 1)]),
 ('a19-no-frame-barrier', 'no barrier at the start of a frame, after last frame\'s writes', 'Lesson 94',
  [(H, FRAME_BARRIER, '', 1)]),
 # App B
 ('b01-middle-tested', 'the middle panel with the depth test too', 'Lesson 147',
  [(A, 'Show(1, pixel, size, onScreen ? Accumulate', 'Show(1, pixel, size, onScreen && sameSurface ? Accumulate', 1)]),
 ('b02-right-not-tested', 'the right panel with no depth test', 'Lesson 147',
  [(A, 'onScreen && sameSurface ? ' + RIGHT, 'onScreen ? ' + RIGHT, 1)]),
 ('b03-not-reprojected', 'last frame\'s average read at the same pixel, not where the motion vector leads', 'Lesson 147',
  [(A, 'const ivec2 from = ivec2(floor((previous.xy / previous.w * 0.5 + 0.5) * vec2(size)));', 'const ivec2 from = pixel;', 1)]),
 ('b04-off-screen-not-tested', 'no off-screen test: last frame read wherever the position falls', 'Lesson 147',
  [(A, 'const bool onScreen = camera.hasHistory != 0u && all(greaterThanEqual(from, ivec2(0))) && all(lessThan(from, size));',
       'const bool onScreen = camera.hasHistory != 0u;', 1)]),
 ('b05-thrown-away-still-counted', 'history thrown away, but its frames still counted', 'Lesson 138',
  [(A, 'onScreen && sameSurface ? ' + RIGHT + ' : none);',
       'onScreen && sameSurface ? ' + RIGHT + '\n         : onScreen ? vec4(s, imageLoad(previousAverage, from + ivec2(2 * size.x, 0)).a + 1.0) : none);', 1)]),
 ('b06-share-one-half', 'each frame\'s share a fixed 1/2, not 1 / (frames + 1)', 'Lesson 138',
  [(A, 'history.rgb + (s - history.rgb) / frames', 'history.rgb + (s - history.rgb) * 0.5', 1)]),
 ('b07-share-without-plus-one', 'each frame\'s share 1 / frames so far, not 1 / (frames so far + 1)', 'Lesson 138',
  [(A, 'const float frames = history.a + 1.0;', 'const float frames = max(history.a, 1.0);', 1)]),
 ('b08-key-without-camera', 'Lesson 138\'s key without the camera\'s matrix', 'Lesson 138',
  [(G, '    std::memcpy(key.viewProjection.data(), glm::value_ptr(viewProjection), sizeof(key.viewProjection));\n', '', 1)]),
 ('b09-depth-compared-as-stored', 'the depths compared as stored, z / w, 1% apart', 'Lesson 43',
  [(A, '''        const float seen = ViewDepth(imageLoad(previousDepth, from).r);
        sameSurface = abs(seen - previous.w) <= 0.01 * previous.w;''',
       '''        const float seen = imageLoad(previousDepth, from).r, expected = previous.z / previous.w;
        sameSurface = abs(seen - expected) <= 0.01 * expected;''', 1)]),
 ('b10-depth-as-linear', 'the stored depth taken as running evenly from near to far: n + z (f - n)', 'Lesson 43',
  [(A, 'return kNear * kFar / (kFar - z * (kFar - kNear));', 'return kNear + z * (kFar - kNear);', 1)]),
 ('b11-depth-as-reversed', 'the stored depth turned back as if it were reversed depth: n f / (n + z (f - n))', 'Lesson 43',
  [(A, 'return kNear * kFar / (kFar - z * (kFar - kNear));', 'return kNear * kFar / (kNear + z * (kFar - kNear));', 1)]),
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
