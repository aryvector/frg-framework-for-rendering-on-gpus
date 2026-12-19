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

S = 'Stipple.cpp'; SF = 'Shaders/stipple.frag'
M = 'Meadow.cpp'; MF = 'Shaders/hedge.frag'

RESOLVING = """    const VkRenderingAttachmentInfo colour =
        Rasterizer::MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{});
"""
INTO_TARGET = """    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
"""
ONE_SAMPLE = [
    ('ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)',
     'ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_1_BIT)'),
    ('if (samples_ != VK_SAMPLE_COUNT_4_BIT)', 'if (samples_ != VK_SAMPLE_COUNT_1_BIT)'),
    (RESOLVING, INTO_TARGET)]
COVERAGE = """    Functions().vkCmdSetAlphaToCoverageEnableEXT(cb, cutout ? VK_FALSE : VK_TRUE);
    tracker.Set(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT);
"""
# name: (lesson, words, step or None for the last, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: the sample mask (105) ----
    'a01-count-as-mask': ('105', 'the count of samples written as the mask: bits = kept, not (1 << kept) - 1', None, [
        (SF, 'const int   bits    = (1 << kept) - 1;', 'const int   bits    = kept;')]),
    'a02-count-as-mask-step-9': ('105', 'the same, in Step 9, before the mask is turned: no shift is left in the shader', 9, [
        (SF, 'const int   bits    = (1 << kept) - 1;', 'const int   bits    = kept;')]),
    'a03-every-pane-from-sample-0': ('105', 'every pane\'s mask starts at sample 0: first not used', None, [
        (SF, 'const int   first   = int(pane.first);', 'const int   first   = 0;')]),
    'a04-no-dither': ('105', 'kept = floor(alpha x 4 + 0.5): rounded, the same in every pixel, no threshold', None, [
        (SF, 'int(floor(pane.colour.a * 4.0 + kThreshold[inBlock.x + 2 * inBlock.y]))', 'int(floor(pane.colour.a * 4.0 + 0.5))')]),
    'a05-round': ('105', 'kept = int(round(alpha x 4)): no floor, no threshold', None, [
        (SF, 'int(floor(pane.colour.a * 4.0 + kThreshold[inBlock.x + 2 * inBlock.y]))', 'int(round(pane.colour.a * 4.0))')]),
    'a06-no-depth-test': ('105', 'the stippled pipeline without the depth test and depth writes', None, [
        (S, """        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
""", '')]),
    'a07-no-depth-writes': ('105', 'the stippled pipeline with the depth test, depth writes off', None, [
        (S, '.SetDepthWrite(true)', '.SetDepthWrite(false)')]),
    'a08-discard': ('105', 'a discard where the pane\'s alpha is below 0.5, the mask kept', None, [
        (SF, 'void main()\n{\n', 'void main()\n{\n    if (pane.colour.a < 0.5)\n        discard;\n')]),
    'a09-demote': ('105', 'a demote where the pane\'s alpha is below 0.5, the mask kept', None, [
        (SF, '#version 450\n', '#version 450\n#extension GL_EXT_demote_to_helper_invocation : require\n'),
        (SF, 'void main()\n{\n', 'void main()\n{\n    if (pane.colour.a < 0.5)\n        demote;\n')]),
    'a10-stippled-far-first': ('105', 'the stippled half drawn far to near, as the blended half is', None, [
        (S, 'DrawPanes(cb, *stippled_, TargetHeight() / 2u, false);', 'DrawPanes(cb, *stippled_, TargetHeight() / 2u, true);')]),
    'a11-mask-and-coverage': ('105', 'the mask ANDed with gl_SampleMaskIn[0]', None, [
        (SF, '((bits << first) | (bits >> (4 - first))) & 15;', '((bits << first) | (bits >> (4 - first))) & 15 & gl_SampleMaskIn[0];')]),
    # ---- App A: blending in order (44) ----
    'a12-blended-not-sorted': ('44', 'the blended half drawn in the list\'s order, nearest first', None, [
        (S, 'DrawPanes(cb, *blended_, 0u, true);', 'DrawPanes(cb, *blended_, 0u, false);')]),
    'a13-blended-opaque': ('44', 'the blended pipeline\'s attachment Opaque, not AlphaBlend', None, [
        (S, 'Pipelines::BlendMode::AlphaBlend', 'Pipelines::BlendMode::Opaque')]),
    # ---- App A: four samples, resolved (45) ----
    'a14-one-sample': ('45', 'one sample a pixel throughout, drawn straight into the target, nothing resolved', None,
                       [(S, o, n) for o, n in ONE_SAMPLE]),
    'a15-no-resolve': ('45', 'the colour attachment with resolve mode NONE: the target is never written', None, [
        (S, 'frame.Target().View(), VkClearColorValue{});', 'frame.Target().View(), VkClearColorValue{},\n                                                 VK_RESOLVE_MODE_NONE);')]),
    'a16-stippled-pipeline-one-sample': ('45', 'the stippled pipeline at one sample, its images at four', None, [
        (S, """        .SetSampleCount(samples_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Pane))
        .SetDebugName("stippled panes")""", """        .SetSampleCount(VK_SAMPLE_COUNT_1_BIT)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Pane))
        .SetDebugName("stippled panes")""")]),
    # ---- App B: alpha to coverage (105) ----
    'b01-coverage-off': ('105', 'alpha to coverage off for both hedges', None, [
        (M, 'cutout ? VK_FALSE : VK_TRUE', 'VK_FALSE')]),
    'b02-coverage-on-both': ('105', 'alpha to coverage on for both hedges, the left one still cut out', None, [
        (M, 'cutout ? VK_FALSE : VK_TRUE', 'VK_TRUE')]),
    'b03-alpha-one': ('105', 'the colour written with alpha 1, not the texel\'s alpha', None, [
        (MF, '    outColour = texel;\n', '    outColour = vec4(texel.rgb, 1.0);\n')]),
    # ---- App B: the cut-out (44) ----
    'b04-no-discard': ('44', 'no discard in the shader: the left hedge not cut out', None, [
        (MF, """    if (side.cutout != 0u && texel.a < 0.5)
        discard;
""", '')]),
    'b05-left-not-cut': ('44', 'the left hedge pushed cutout 0: drawn without discard and without alpha to coverage', None, [
        (M, 'const uint32_t cut = cutout ? 1u : 0u;', 'const uint32_t cut = 0u;')]),
    # ---- App B: mipmaps (29) ----
    'b06-one-level': ('29', 'the grass with level 0 only', None, [
        (M, 'constexpr uint32_t kGrassLevels = 8u;', 'constexpr uint32_t kGrassLevels = 1u;')]),
    'b07-levels-not-averaged': ('29', 'each level\'s texel the top-left of its four, not their mean', None, [
        (M, 'next[y * half + x] = texel;', 'next[y * half + x] = four[0];')]),
    'b08-level-zero-sampled': ('29', 'textureLod at level 0 in place of texture()', None, [
        (MF, 'texture(grass, inUv)', 'textureLod(grass, inUv, 0.0)')]),
    'b09-mipmaps-nearest': ('29', 'the sampler\'s mipmap mode Nearest', None, [
        (M, '.SetMipmapMode(Resources::MipmapMode::Linear)', '.SetMipmapMode(Resources::MipmapMode::Nearest)')]),
    'b10-v-repeats': ('29', 'the sampler repeating in v too, not clamped', None, [
        (M, """.SetAddressModes(Resources::AddressMode::Repeat, Resources::AddressMode::ClampToEdge,
                                         Resources::AddressMode::ClampToEdge)""", '.SetAddressMode(Resources::AddressMode::Repeat)')]),
    # ---- App B: dynamic state (100) ----
    'b11-coverage-never-set': ('100', 'no vkCmdSetAlphaToCoverageEnableEXT, and nothing told to the tracker', None, [
        (M, COVERAGE, '')]),
    'b12-coverage-set-once': ('100', 'alpha to coverage set before the left hedge only: off, and still off for the right', None, [
        (M, COVERAGE, """    if (cutout)
    {
        Functions().vkCmdSetAlphaToCoverageEnableEXT(cb, VK_FALSE);
        tracker.Set(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT);
    }
""")]),
    'b13-not-dynamic': ('100', 'the pipeline without the dynamic state, the command still recorded', None, [
        (M, '        .AddDynamicState(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT)\n', '')]),
    'b14-no-feature': ('100', 'the device without extendedDynamicState3AlphaToCoverageEnable', None, [
        (M, """                 .RequireExtension("VK_EXT_extended_dynamic_state3")
                 .Require(&VkPhysicalDeviceExtendedDynamicState3FeaturesEXT::extendedDynamicState3AlphaToCoverageEnable);""",
            """                 .RequireExtension("VK_EXT_extended_dynamic_state3");""")]),
    # ---- App B: four samples, resolved (45) ----
    'b15-one-sample': ('45', 'one sample a pixel throughout, drawn straight into the target, nothing resolved', None,
                       [(M, o, n) for o, n in ONE_SAMPLE]),
    'b16-no-resolve': ('45', 'the colour attachment with resolve mode NONE: the target is never written', None, [
        (M, 'frame.Target().View(), VkClearColorValue{});', 'frame.Target().View(), VkClearColorValue{},\n                                                 VK_RESOLVE_MODE_NONE);')]),
}


def main():
    only = sys.argv[1] if len(sys.argv) > 1 else ''
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob(f'{only}*.patch'): old.unlink()
    states = {}
    n = 0
    for name, (topic, words, step, edits) in VARIANTS.items():
        if not name.startswith(only): continue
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
        n += 1
    print(f'{n} patches in {out}')


if __name__ == '__main__':
    main()
