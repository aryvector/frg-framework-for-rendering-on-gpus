#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step, or after the step a variant names), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy
of the app.

    python3 make_variants.py

Each patch starts with lines patch ignores: the mistake in words, the lesson whose topic it gets wrong, and the step
whose state it changes. Every edit must find its text exactly once, or this script stops: a variant that no longer
matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

R = 'Rampart.cpp'; PY = 'Shaders/pyramid.comp'; CU = 'Shaders/cull.comp'; PF = 'Shaders/panel.frag'
L = 'Lookout.cpp'

FIRST_READ = '''    float farthest = max(max(texelFetch(source, under, 0).r, texelFetch(source, under + ivec2(1, 0), 0).r),
                         max(texelFetch(source, under + ivec2(0, 1), 0).r, texelFetch(source, under + ivec2(1, 1), 0).r));
'''
TREE_STEP = '''            farthest = max(max(tree[slot], tree[slot + stride]),
                           max(tree[slot + 8 * stride], tree[slot + 8 * stride + stride]));
'''
LEVEL = '''    int level = 0;
    while (((last.x >> level) - (first.x >> level)) > 1 || ((last.y >> level) - (first.y >> level)) > 1)
        ++level;
'''
READS = '''    for (int y = first.y >> level; y <= last.y >> level; ++y)
        for (int x = first.x >> level; x <= last.x >> level; ++x)
            farthest = max(farthest, texelFetch(pyramid, ivec2(x, y), level).r);
'''
SECOND = '''    // The second dispatch reads level 3, which the first wrote.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
'''
SECOND_DISPATCH = '''    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pyramidPass_->Layout(), 0, 1, &fromLevel3_, 0, nullptr);
    vkCmdDispatch(cb, kSide / 32u / kPyramidGroup, kSide / 32u / kPyramidGroup, 1u);
'''
VERDICT_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
'''
TREE_BARRIER = '''            StoreLevel(k, texel >> k, farthest);
        }
        barrier();
'''
FIRST_BARRIER = '''    imageStore(levels[0], texel, vec4(farthest));
    barrier();
'''
PROBE = 'ScenePipeline(vertex, fragment, TargetFormat(), *setLayout_, true, false, false)'
COUNT = 'ScenePipeline(vertex, fragment, TargetFormat(), *setLayout_, false, false, false)'
COPIES = '''    for (uint32_t b = 0; b < kBuildings; ++b)
        Commands::RecordPredicateFromOcclusion(cb, queries_->Handle(), 2u * b, predicates_->Handle(), b * sizeof(uint32_t));
'''
TILES = '''    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        conditional_->Begin(cb, predicates_->Handle(), b * sizeof(uint32_t));
        vkCmdDraw(cb, 6u, 1u, 0u, b);
        conditional_->End(cb);
    }
'''
BUILDINGS = '''    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        conditional_->Begin(cb, predicates_->Handle(), b * sizeof(uint32_t));
        drawBoxes(*scene_, 0u, 1u, kOccluders + b);
        conditional_->End(cb);
    }
'''
# name: (lesson, words, step or None for the last, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: this lesson's topic ----
    'a01-nearest-of-four': ('86', 'each texel keeps the nearest of four, not the farthest: min in the first read and in the tree', None, [
        (PY, FIRST_READ, FIRST_READ.replace('max(', 'min(')), (PY, TREE_STEP, TREE_STEP.replace('max(', 'min('))]),
    'a02-top-level': ('86', 'every building tested at the top level, 7', None, [(CU, LEVEL, '    const int level = 7;\n')]),
    'a03-one-texel': ('86', 'the test reads one texel, the rectangle\'s first, not every texel it touches at its level', None, [
        (CU, READS, '    farthest = texelFetch(pyramid, first >> level, level).r;\n')]),
    'a04-comparison-reversed': ('86', 'the comparison turned round: culled when the building is nearer than what was read', None, [
        (CU, 'kept[building] = nearest > farthest ? 0u : 1u;', 'kept[building] = nearest < farthest ? 0u : 1u;')]),
    'a05-one-texel-span': ('86', 'the level where the rectangle spans one texel each way, not two', None, [
        (CU, LEVEL, LEVEL.replace('> 1', '> 0'))]),
    'a06-level-zero': ('86', 'no level chosen: every texel of level 0 under the rectangle is read (exact, and hundreds of reads)', None, [
        (CU, LEVEL, '    const int level = 0;\n')]),
    'a07-farthest-corner': ('86', 'the depth of the box\'s farthest corner, not its nearest', None, [
        (CU, '    float nearest = 1.0;\n', '    float nearest = 0.0;\n'),
        (CU, 'nearest = min(nearest, ndc.z);', 'nearest = max(nearest, ndc.z);')]),
    'a08-no-second-dispatch': ('86', 'the second dispatch left out: levels 4 to 7 never written', None, [
        (R, SECOND + SECOND_DISPATCH, '')]),
    'a11-no-barrier-between-dispatches': ('86', 'no barrier between the two dispatches of the pyramid', None, [(R, SECOND, '')]),
    'a12-pyramid-not-general': ('86', 'the pyramid written while still in UNDEFINED: no move to GENERAL', None, [
        (R, '    Resources::TransitionImage(cb, pyramid, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n', '')]),
    'a13-depth-read-as-attachment': ('86', 'the depth buffer read by the pyramid\'s shader while still in the depth attachment layout', None, [
        (R, '''    Resources::TransitionImage(cb, depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
''', ''),
        (R, '''    Resources::TransitionImage(cb, depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
''', '')]),
    'a14-dynamic-index': ('86', 'a level\'s image chosen by the loop\'s number, levels[k]: an array of storage images indexed by a number that is not a constant', None, [
        (PY, '            StoreLevel(k, texel >> k, farthest);\n', '            imageStore(levels[k], texel >> k, vec4(farthest));\n')]),
    'a15-no-verdict-barrier': ('86', 'no barrier from the test\'s writes of the verdicts to the vertex shader\'s reads', None, [
        (R, VERDICT_BARRIER, '')]),
    'a16-pyramid-left-general': ('86', 'the pyramid left in GENERAL: read by the test and the panels in a layout the set does not name', None, [
        (R, '''    Resources::TransitionImage(cb, pyramid, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
''', '')]),
    'a17-one-group': ('55', 'the test dispatched as one group of 16 for 24 buildings', None, [
        (R, 'cullGroups_ = Pipelines::DispatchFor({kBuildings, 1u, 1u}, {kCullGroup, 1u, 1u});', 'cullGroups_ = {1u, 1u, 1u};')]),
    # ---- App A: Lesson 58, the tree in shared memory ----
    'a20-no-barrier-in-tree': ('58', 'no barrier after the steps of the tree: only the one after the first level', None, [
        (PY, TREE_BARRIER, TREE_BARRIER.replace('        barrier();\n', ''))]),
    'a21-no-barrier': ('58', 'no barrier at all in the pyramid\'s shader', None, [
        (PY, TREE_BARRIER, TREE_BARRIER.replace('        barrier();\n', '')),
        (PY, FIRST_BARRIER, FIRST_BARRIER.replace('    barrier();\n', ''))]),
    'a22-barrier-inside-if': ('58', 'the tree\'s barrier inside the if: only the invocations that take a step reach it', None, [
        (PY, TREE_BARRIER, '''            StoreLevel(k, texel >> k, farthest);
            barrier();
        }
''')]),
    'a23-two-of-four': ('58', 'a step of the tree takes two depths, its own and the one to the right, not four', None, [
        (PY, TREE_STEP, '            farthest = max(tree[slot], tree[slot + stride]);\n')]),
    'a24-stride-one': ('58', 'every step of the tree reads its neighbours 1 away, whatever the step', None, [
        (PY, 'const int stride = 1 << (k - 1);', 'const int stride = 1;')]),
    'a25-no-first-barrier': ('58', 'no barrier after the first level\'s writes, before the tree\'s first step', None, [
        (PY, FIRST_BARRIER, FIRST_BARRIER.replace('    barrier();\n', ''))]),
    # ---- App A: Lesson 29, the chain of levels and the level read ----
    'a30-panel-implicit-level': ('29', 'the panels read with texture(): the GPU chooses the level', None, [
        (PF, 'textureLod(pyramid, inPanel / 128.0, panel.firstLevel + 2.0 * float(p)).r', 'texture(pyramid, inPanel / 128.0).r')]),
    'a31-sampler-level-clamped': ('29', 'the sampler\'s range of levels left at 0 to 0', None, [
        (R, '                        .SetMipmapMode(Resources::MipmapMode::Nearest)\n',
            '                        .SetMipmapMode(Resources::MipmapMode::Nearest)\n                        .SetLodRange(0.f, 0.f)\n')]),
    'a32-one-level-image': ('29', 'the pyramid made with one level: no SetMipLevels', None, [
        (R, '        .SetMipLevels(kLevels)\n', '')]),
    'a33-views-of-level-0': ('29', 'every level\'s view a view of level 0', None, [
        (R, 'view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, level, 1u, 0u, 1u};', 'view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};')]),
    'a34-linear-filter': ('29', 'the sampler\'s filter linear: a texel blended with its neighbours', None, [
        (R, '.SetFilter(Resources::Filter::Nearest)', '.SetFilter(Resources::Filter::Linear)')]),
    'a35-linear-mipmap-mode': ('29', 'the sampler\'s mipmap mode linear, its filter still nearest', None, [
        (R, '.SetMipmapMode(Resources::MipmapMode::Nearest)', '.SetMipmapMode(Resources::MipmapMode::Linear)')]),
    # ---- App B: this lesson's topic ----
    'b01-probe-not-tested': ('86', 'the probe drawn with no depth test: nothing hides anything', None, [
        (L, PROBE, COUNT)]),
    'b02-probe-writes-depth': ('86', 'the probe writes depth: a building hides the ones probed after it', None, [
        (L, PROBE, 'ScenePipeline(vertex, fragment, TargetFormat(), *setLayout_, true, true, false)')]),
    # ---- App B: Lesson 81, the queries ----
    'b10-not-precise': ('81', 'the queries begun without PRECISE', None, [
        (L, 'queries_->Begin(cb, 2u * b, true);', 'queries_->Begin(cb, 2u * b);'),
        (L, 'queries_->Begin(cb, 2u * b + 1u, true);', 'queries_->Begin(cb, 2u * b + 1u);')]),
    'b11-no-precise-feature': ('81', 'the device made without occlusionQueryPrecise', None, [
        (L, '''                 .Require(&VkPhysicalDeviceConditionalRenderingFeaturesEXT::conditionalRendering)
                 .Require(&VkPhysicalDeviceFeatures::occlusionQueryPrecise);''',
            '                 .Require(&VkPhysicalDeviceConditionalRenderingFeaturesEXT::conditionalRendering);')]),
    'b12-no-reset': ('81', 'the queries never reset', None, [(L, '    queries_->Reset(cb);\n', '')]),
    'b13-share-upside-down': ('81', 'the share worked out as all the samples over the samples seen', None, [
        (L, 'Heat(static_cast<float>((*seen)[0]) / static_cast<float>((*all)[0]))',
            'Heat(static_cast<float>((*all)[0]) / static_cast<float>((*seen)[0]))')]),
    'b16-threshold-500': ('81', 'the threshold 500 samples, not 1', None, [
        ('Lookout.hpp', 'uint32_t threshold_{1u};', 'uint32_t threshold_{500u};')]),
    'b17-never-read': ('81', 'the queries never read', None, [
        (L, '''    if (frame.Index() >= 1u)
        if (auto read = ReadQueries(frame.Index()); !read)
            return read;
''', '')]),
    'b18-colours-not-written': ('81', 'the colours worked out, and never written into the boxes\' buffer', None, [
        (L, 'return boxBuffer_->Write(std::as_bytes(std::span<const Box>(boxes_)));', 'return Ok();')]),
    'b19-count-tested': ('81', 'the second query\'s draw tested against the depth too: both count the samples seen', None, [
        (L, COUNT, PROBE)]),
    'b20-one-query-both-draws': ('81', 'both draws of a building inside its first query; the second query round nothing', None, [
        (L, '''        queries_->End(cb, 2u * b);
        queries_->Begin(cb, 2u * b + 1u, true);
        drawBoxes(*count_, 0u, 1u, kOccluders + b);
        queries_->End(cb, 2u * b + 1u);
''', '''        drawBoxes(*count_, 0u, 1u, kOccluders + b);
        queries_->End(cb, 2u * b);
        queries_->Begin(cb, 2u * b + 1u, true);
        queries_->End(cb, 2u * b + 1u);
''')]),
    # ---- App B: Lesson 84, conditional rendering ----
    'b30-tiles-unconditional': ('84', 'the tiles drawn outside any condition', None, [
        (L, TILES, '    vkCmdDraw(cb, 6u, kBuildings, 0u, 0u);\n')]),
    'b31-stripes-not-inverted': ('84', 'the stripes\' condition not inverted', None, [
        (L, 'conditional_->Begin(cb, predicates_->Handle(), b * sizeof(uint32_t), true);',
            'conditional_->Begin(cb, predicates_->Handle(), b * sizeof(uint32_t));')]),
    'b32-copies-to-offset-0': ('84', 'every count copied into the first predicate', None, [
        (L, COPIES, COPIES.replace('predicates_->Handle(), b * sizeof(uint32_t));', 'predicates_->Handle(), 0u);'))]),
    'b33-no-copy': ('84', 'the predicates never written: no copy from the queries', None, [(L, COPIES, '')]),
    'b34-no-extension': ('84', 'the device made without VK_EXT_conditional_rendering', None, [
        (L, '''             features.GraphicsOperations()
                 .RequireExtension(VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceConditionalRenderingFeaturesEXT::conditionalRendering)
                 .Require(&VkPhysicalDeviceFeatures::occlusionQueryPrecise);''',
            '             features.GraphicsOperations().Require(&VkPhysicalDeviceFeatures::occlusionQueryPrecise);')]),
    'b35-no-feature': ('84', 'the device made with the extension and without its conditionalRendering feature', None, [
        (L, '                 .Require(&VkPhysicalDeviceConditionalRenderingFeaturesEXT::conditionalRendering)\n', '')]),
    'b36-no-transfer-dst': ('84', 'the predicates\' buffer made without transfer destination usage', None, [
        (L, '''constexpr VkBufferUsageFlags kPredicateUsage =
    VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;''',
            'constexpr VkBufferUsageFlags kPredicateUsage = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT;')]),
    'b37-copy-inside-rendering': ('84', 'the counts copied before the first rendering has ended', None, [
        (L, '''    vkCmdEndRendering(cb);

    // 2. Each building's count of samples seen, copied on the GPU into its predicate.
''' + COPIES, '''    // 2. Each building's count of samples seen, copied on the GPU into its predicate.
''' + COPIES + '    vkCmdEndRendering(cb);\n')]),
    'b38-buildings-unconditional': ('84', 'the buildings drawn outside any condition, hidden or not', None, [
        (L, BUILDINGS, '    drawBoxes(*scene_, 0u, kBuildings, kOccluders);\n')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, step, edits) in VARIANTS.items():
        key = (name[0], step)
        if key not in states:
            d = Path(tempfile.mkdtemp()) / name[0]
            subprocess.run([sys.executable, UNMARK, str(ANSWER / name[0]), str(d)] + ([str(step)] if step else []),
                           check=True, capture_output=True)
            states[key] = d
        src = states[key] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n' + (f'Step: {step}\n' if step else '')
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
