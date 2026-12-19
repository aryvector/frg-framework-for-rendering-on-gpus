#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with lines patch ignores: the mistake in words and the lesson whose topic it gets wrong. Every edit
must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

S = 'Spotlight.cpp'; RC = 'Shaders/rates.comp'; SF = 'Shaders/street.frag'
M = 'Mandala.cpp'; PF = 'Shaders/petal.frag'
EMULATED_POINT = 'return (floor(gl_FragCoord.xy / size) + 0.5) * size;'
# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: the street under the lamp
    'a01-sizes-not-logs': ('102', 'the codes written with the sizes, not their logarithms: (2 << 2) | 2 and (2 << 2) | 1', [
        (RC, 'uint code = (1u << 2) | 1u;      // 2 x 2', 'uint code = (2u << 2) | 2u;      // 2 x 2'),
        (RC, 'code = (1u << 2) | 0u;       // 2 x 1', 'code = (2u << 2) | 1u;       // 2 x 1')]),
    'a02-every-tile-full': ('102', 'every tile written as 1 x 1: the decision made, its result not used', [
        (RC, 'imageStore(rates, tile, uvec4(code));', 'imageStore(rates, tile, uvec4(0u));')]),
    'a03-tile-centre-decides': ('102', "the tile's light measured at its centre, not at its point nearest the lamp", [
        (RC, 'const vec2  nearest = clamp(lamp.foot, lo, lo + kTile);', 'const vec2  nearest = lo + 0.5 * kTile;')]),
    'a04-rates-read-not-used': ('102', "the emulation reads the tile's rate, then shades at the pixel's own centre", [
        (SF, EMULATED_POINT, 'return gl_FragCoord.xy + 0.0 * size;')]),
    'a05-area-corner': ('102', "the emulation shades at the fragment area's corner, not its centre", [
        (SF, EMULATED_POINT, 'return floor(gl_FragCoord.xy / size) * size;')]),
    'a06-two-by-one-as-one-by-two': ('102', 'the edge of the light written as 1 x 2, (0 << 2) | 1, not 2 x 1', [
        (RC, 'code = (1u << 2) | 0u;       // 2 x 1', 'code = (0u << 2) | 1u;       // 2 x 1')]),
    'a07-width-height-swapped': ('102', "the emulation decodes the code's width from bits 0 and 1 and its height from bits 2 and 3", [
        (SF, 'const vec2 size = vec2(float(1u << ((code >> 2) & 3u)), float(1u << (code & 3u)));',
             'const vec2 size = vec2(float(1u << (code & 3u)), float(1u << ((code >> 2) & 3u)));')]),
    'a08-no-barrier-to-the-street': ('102', "no barrier between the decision's writes and the street's reads", [
        (S, '''    else
        RateBarrier(cb, rates, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL);
''', '')]),
    'a09-rate-image-unorm': ('102', 'the rate image made R8_UNORM, while the shaders declare it r8ui', [
        (S, '.SetFormat(VK_FORMAT_R8_UINT)', '.SetFormat(VK_FORMAT_R8_UNORM)')]),
    'a10-no-size-guard': ('102', "no guard: every invocation stores, whatever the rate image's size", [
        (RC, '''    if (any(greaterThanEqual(tile, imageSize(rates))))
        return;   // past the last tile: an invocation of a group that sticks out
''', '')]),
    'a11-no-store': ('102', 'the code worked out and never stored', [
        (RC, 'imageStore(rates, tile, uvec4(code));', '')]),
    'a12-no-extended-formats': ('102', 'the device asked for without shaderStorageImageExtendedFormats', [
        (S, '''                 .ComputeOperations()
                 .Require(&VkPhysicalDeviceFeatures::shaderStorageImageExtendedFormats)
''', '''                 .ComputeOperations()
''')]),
    'a13-normal-not-normalized': ('09', "the stone's normal used as it is made, longer than 1 on the slopes", [
        (SF, 'N      = normalize(vec3(2.0 * kDome * local / (kStone * kStone), 1.0));',
             'N      = vec3(2.0 * kDome * local / (kStone * kStone), 1.0);')]),
    'a14-phong-reflection': ('09', "Phong's reflected vector in place of the halfway vector", [
        (SF, 'pow(max(dot(N, H), 0.0), 32.0)', 'pow(max(dot(reflect(-L, N), V), 0.0), 32.0)')]),
    'a15-highlight-tinted': ('09', "the highlight multiplied by the stone's albedo", [
        (SF, 'pow(max(dot(N, H), 0.0), 32.0) * light * 0.5;', 'pow(max(dot(N, H), 0.0), 32.0) * light * 0.5 * albedo;')]),
    'a16-beam-in-texels': ('48', 'the beam read at u x 256, a texel number, where a 1D image is read from 0 to 1', [
        (SF, 'textureLod(beam, u, 0.0).r', 'textureLod(beam, u * 256.0, 0.0).r')]),
    'a17-beam-image-2d': ('48', 'the beam made a 2D image of 256 x 1, while the shaders read a sampler1D', [
        (S, 'builder.SetType(VK_IMAGE_TYPE_1D)', 'builder.SetType(VK_IMAGE_TYPE_2D)')]),
    'a18-beam-view-2d': ('48', 'the beam a 1D image, its view made 2D', [
        (S, 'builder.SetType(VK_IMAGE_TYPE_1D)', 'builder.SetType(VK_IMAGE_TYPE_1D)\n        .SetViewType(VK_IMAGE_VIEW_TYPE_2D)')]),
    # ---- App B: the foveated mandala
    'b01-sizes-not-logs': ('102', 'the codes written with the sizes, not their logarithms', [
        (M, 'return static_cast<uint8_t>(std::countr_zero(width) << 2 | std::countr_zero(height));',
            'return static_cast<uint8_t>(width << 2 | height);')]),
    'b02-every-tile-full': ('102', 'every tile written as 1 x 1', [
        (M, 'ring == 0u ? RateCode(1u, 1u) : ring == 1u ? RateCode(2u, 1u) : RateCode(2u, 2u);', 'RateCode(1u, 1u);')]),
    'b03-rate-read-at-pixel': ('102', "the emulation reads the rate image at the pixel, not at its tile", [
        (PF, 'texelFetch(rates, ivec2(gl_FragCoord.xy) / 8, 0).r', 'texelFetch(rates, ivec2(gl_FragCoord.xy), 0).r')]),
    'b04-width-height-swapped': ('102', "RateCode with the height's logarithm in bits 2 and 3 and the width's in bits 0 and 1", [
        (M, 'return static_cast<uint8_t>(std::countr_zero(width) << 2 | std::countr_zero(height));',
            'return static_cast<uint8_t>(std::countr_zero(height) << 2 | std::countr_zero(width));')]),
    'b05-rate-filtered': ('102', 'the rate read through the sampler with texture(), not texelFetch', [
        (PF, 'texelFetch(rates, ivec2(gl_FragCoord.xy) / 8, 0).r',
             'texture(rates, (vec2(ivec2(gl_FragCoord.xy) / 8) + 0.5) / vec2(textureSize(rates, 0))).r')]),
    'b06-resolve-sample-zero': ('45', 'the samples resolved by taking sample 0, not their average', [
        (M, 'Rasterizer::MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{});',
            'Rasterizer::MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{},\n'
            '                                             VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);')]),
    'b15-one-sample': ('45', 'one sample a pixel: the petals drawn straight into the target, nothing to resolve', [
        (M, 'Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)',
            'Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_1_BIT)'),
        (M, 'if (samples_ != VK_SAMPLE_COUNT_4_BIT)', 'if (samples_ != VK_SAMPLE_COUNT_1_BIT)'),
        (M, '''    const VkRenderingAttachmentInfo colour =
        Rasterizer::MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{});''',
            '''    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;''')]),
    'b07-pipeline-one-sample': ('45', "the pipeline's sample count left at 1, the colour image at 4", [
        (M, '        .SetSampleCount(samples_)\n', '')]),
    'b08-image-one-sample': ('45', 'the colour image made with 1 sample, the pipeline at 4', [
        (M, '        .SetSamples(samples_)\n', '')]),
    'b09-sample-shading': ('45', 'sample shading turned on, with its feature: the shader run once for each sample', [
        (M, '             features.GraphicsOperations()\n                 .OptionalExtension',
            '             features.GraphicsOperations()\n                 .Require(&VkPhysicalDeviceFeatures::sampleRateShading)\n                 .OptionalExtension'),
        (M, '        .SetSampleCount(samples_)\n', '        .SetSampleCount(samples_)\n        .SetSampleShading(true)\n')]),
    'b10-offsets-all-zero': ('32', 'every draw bound with the offset 0: the ground slice four times', [
        (M, 'const std::array<uint32_t, 1> offset{static_cast<uint32_t>(k * stride_)};',
            'const std::array<uint32_t, 1> offset{0u};')]),
    'b11-offsets-reversed': ('32', 'the offsets in the wrong order: draw k given slice 3 - k', [
        (M, 'const std::array<uint32_t, 1> offset{static_cast<uint32_t>(k * stride_)};',
            'const std::array<uint32_t, 1> offset{static_cast<uint32_t>((3u - k) * stride_)};')]),
    'b12-range-whole-buffer': ('32', "the descriptor written with the whole buffer as its range, not one slice", [
        (M, 'writer.WriteBuffer(0, slices_->Handle(), 0u, sizeof(Slice), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC);',
            'writer.WriteBuffer(0, slices_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC);')]),
    'b13-not-dynamic': ('32', 'the binding a plain uniform buffer, written and bound as before with an offset', [
        (M, '''                        .AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1,''', '''                        .AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1,''')]),
    'b14-stride-unaligned': ('32', "the stride the slice's size, not rounded up to the device's alignment", [
        (M, 'stride_ = Descriptors::DynamicStride(sizeof(Slice), Device().Properties().limits.minUniformBufferOffsetAlignment);',
            'stride_ = sizeof(Slice);')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        app = name[0]
        if app not in states:
            d = Path(tempfile.mkdtemp()) / app
            subprocess.run([sys.executable, UNMARK, str(ANSWER / app), str(d)], check=True, capture_output=True)
            states[app] = d
        src = states[app] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n'
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
