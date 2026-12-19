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

T = 'Tiles.cpp'; TH = 'Tiles.hpp'; TG = 'Shaders/gbuffer.frag'; TR = 'Shaders/resolve.frag'
M = 'Mosaic.cpp'; MI = 'Shaders/ids.frag'; MR = 'Shaders/resolve.frag'

TILES_HANDOVER = '''    // The hand-over: written as attachments, read by the second pass.
    for (const VkImage image : images)
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
'''
MOSAIC_HANDOVER = '''    // The hand-over: written as an attachment, read by the second pass.
    Resources::TransitionImage(cb, ids_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
'''
NEAREST_GB = '''                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetDebugName("g-buffer")'''
NEAREST_IDS = '''                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetDebugName("ids")'''
SAMPLE = 'sum += textureGrad(materials[nonuniformEXT(place)], at, step, shorter).rgb;'
RESOLVE_CULL_A = '''        .AddShader(ShaderPath("Shaders/resolve.frag"))
        .SetCullMode(Pipelines::CullMode::None)
'''
B_RATES = '''    const vec2 dx   = UVAt(gl_FragCoord.xy + vec2(1.0, 0.0), s, c, uv) - here;
    const vec2 dy   = UVAt(gl_FragCoord.xy + vec2(0.0, 1.0), s, c, uv) - here;
'''

# name: (lesson, words, step or None for the last, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: this lesson's topic ----
    'a01-rates-in-resolve': ('96', "the rates taken in the second pass, dFdx and dFdy of the stored coordinate", None, [
        (TR, 'const vec4 rate = texelFetch(rates, pixel, 0);', 'const vec4 rate = vec4(dFdx(uv), dFdy(uv));')]),
    'a02-level-zero': ('96', 'every sample at level 0, textureLod, the rates not used for the level', None, [
        (TR, SAMPLE, 'sum += textureLod(materials[nonuniformEXT(place)], at, 0.0).rgb;')]),
    'a03-rates-8-bit': ('96', 'the rates stored in an 8-bit target, R8G8B8A8_UNORM', None, [
        (T, 'constexpr VkFormat kRateFormat  = VK_FORMAT_R16G16B16A16_SFLOAT;',
            'constexpr VkFormat kRateFormat  = VK_FORMAT_R8G8B8A8_UNORM;')]),
    'a04-one-rate': ('96', 'one rate stored, the longer, as both', None, [
        (TG, 'outRates = vec4(dFdx(uv), dFdy(uv));', '''const vec2 longer = dot(dFdx(uv), dFdx(uv)) >= dot(dFdy(uv), dFdy(uv)) ? dFdx(uv) : dFdy(uv);
    outRates = vec4(longer, longer);''')]),
    'a05-no-plus-one': ('96', 'the place stored without its 1', None, [
        (TG, 'outPlace = place + 1u;', 'outPlace = place;')]),
    'a06-y-rate-is-x': ('96', 'the vertical rate stored as dFdx again', None, [
        (TG, 'outRates = vec4(dFdx(uv), dFdy(uv));', 'outRates = vec4(dFdx(uv), dFdx(uv));')]),
    'a07-no-hand-over': ('96', 'no hand-over between the passes', None, [(T, TILES_HANDOVER, '')]),
    'a08-gbuffer-linear': ('96', "the G-buffer's sampler left linear, the builder's default", None, [
        (T, NEAREST_GB, '''                        .SetDebugName("g-buffer")''')]),
    'a09-texture': ('96', 'each sample with texture(), the level left to the GPU', None, [
        (TR, SAMPLE, 'sum += texture(materials[nonuniformEXT(place)], at).rgb;')]),
    'a10-never-fetched': ('96', 'the G-buffer read through its sampler, with texture()', None, [
        (TR, 'const uint  place = texelFetch(places, pixel, 0).r;',
             'const uint  place = texture(places, gl_FragCoord.xy / vec2(textureSize(places, 0))).r;'),
        (TR, 'const vec2 uv   = texelFetch(uvs, pixel, 0).xy;',
             'const vec2 uv   = texture(uvs, gl_FragCoord.xy / vec2(textureSize(uvs, 0))).xy;'),
        (TR, 'const vec4 rate = texelFetch(rates, pixel, 0);',
             'const vec4 rate = texture(rates, gl_FragCoord.xy / vec2(textureSize(rates, 0)));')]),
    'a11-resolve-culled': ('96', "the second pass's pipeline with the builder's default cull mode", None, [
        (T, RESOLVE_CULL_A, '''        .AddShader(ShaderPath("Shaders/resolve.frag"))
''')]),
    'a14-first-pass-culled': ('96', "the first pass's pipeline with the builder's default cull mode", None, [
        (T, '''        .AddVertexAttribute(2, 0, VK_FORMAT_R32_UINT, offsetof(TileVertex, place))
        .SetCullMode(Pipelines::CullMode::None)
''', '''        .AddVertexAttribute(2, 0, VK_FORMAT_R32_UINT, offsetof(TileVertex, place))
''')]),
    'a12-places-not-cleared': ('96', 'the place target not cleared, loaded with DONT_CARE', None, [
        (T, '''        Attachment(places_->View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ATTACHMENT_LOAD_OP_CLEAR,''',
            '''        Attachment(places_->View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ATTACHMENT_LOAD_OP_DONT_CARE,''')]),
    'a13-one-level': ('96', 'only level 0 of each texture copied: one region of the seven', None, [
        (T, 'static_cast<uint32_t>(regions.size()), regions.data());', '1u, regions.data());')]),
    # ---- App A: Lesson 42, the table ----
    'a20-numbers-not-places': ('42', "a tile given its material's number, not its place in the table", None, [
        (T, 'const uint32_t place = materialSlots_[material];', 'const uint32_t place = material;')]),
    'a21-no-nonuniform': ('42', 'the index into the table without nonuniformEXT', None, [
        (TR, 'materials[nonuniformEXT(place)]', 'materials[place]')]),
    'a22-no-runtime-array': ('42', 'the device without runtimeDescriptorArray', None, [
        (T, '''    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)''',
            '''    features.Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)''')]),
    'a23-no-nonuniform-feature': ('42', 'the device without shaderSampledImageArrayNonUniformIndexing', None, [
        (T, '''    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)''',
            '''    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)''')]),
    'a24-pool-no-flag': ('42', "the table's pool without UPDATE_AFTER_BIND", None, [
        (T, '''                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kTableCapacity)
                        .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT)''',
            '''                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kTableCapacity)''')]),
    'a25-table-of-4': ('42', 'a table with room for 4 textures', None, [
        (TH, 'static constexpr uint32_t kTableCapacity = 16u;', 'static constexpr uint32_t kTableCapacity = 4u;')]),
    'a26-all-at-place-0': ('42', 'every texture written to place 0 of the table', None, [
        (T, 'VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, *slot)', 'VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0u)')]),
    'a27-no-binding-flags': ('42', "the table's binding without its four flags", None, [
        (T, '''                        .SetBindingFlags(Descriptors::RequiredBindingFlags())
''', '')]),
    # ---- App A: Lesson 28, anisotropic filtering ----
    'a30-one-sample': ('28', 'one sample a pixel: --taps 1, no anisotropic filtering', None, [
        (TH, 'uint32_t taps_{16u};', 'uint32_t taps_{1u};')]),
    'a31-along-short': ('28', 'the samples spread along the short side', None, [
        (TR, 'const vec2  step    = longer / float(count);', 'const vec2  step    = shorter / float(count);')]),
    'a32-step-not-cut': ('28', 'each sample read with the whole long rate, not cut by their number', None, [
        (TR, SAMPLE, 'sum += textureGrad(materials[nonuniformEXT(place)], at, longer, shorter).rgb;')]),
    'a33-not-centred': ('28', 'the samples started at the coordinate, not centred on it', None, [
        (TR, 'const vec2 at = uv + step * (float(k) + 0.5 - 0.5 * float(count));', 'const vec2 at = uv + step * float(k);')]),
    'a34-no-cap': ('28', 'the count of samples not capped by --taps', None, [
        (TR, 'const uint  count   = uint(clamp(ceil(ratio), 1.0, float(filtering.taps)));',
             'const uint  count   = uint(max(ceil(ratio), 1.0));')]),
    'a35-sampler-anisotropy': ('28', "the sampler's own anisotropy, 16, with samplerAnisotropy, and one sample", None, [
        (TH, 'uint32_t taps_{16u};', 'uint32_t taps_{1u};'),
        (T, '''    features.GraphicsOperations();
''', '''    features.GraphicsOperations();
    features.Require(&VkPhysicalDeviceFeatures::samplerAnisotropy);
'''),
        (T, '''                        .SetAddressMode(Resources::AddressMode::Repeat)
''', '''                        .SetAddressMode(Resources::AddressMode::Repeat)
                        .SetAnisotropy(16.f)
''')]),
    'a36-anisotropy-no-feature': ('28', "the sampler's own anisotropy, 16, on a device without samplerAnisotropy", None, [
        (T, '''                        .SetAddressMode(Resources::AddressMode::Repeat)
''', '''                        .SetAddressMode(Resources::AddressMode::Repeat)
                        .SetAnisotropy(16.f)
''')]),
    # ---- App B: this lesson's topic ----
    'b01-rates-hardware': ('96', 'the rates taken with dFdx and dFdy of the rebuilt coordinate', None, [
        (MR, B_RATES, '''    const vec2 dx   = dFdx(here);
    const vec2 dy   = dFdy(here);
''')]),
    'b02-rates-not-moved': ('96', "the rates left as the stone's own, not a quarter as large", None, [
        (MR, 'const vec2 ddx    = dx * kShare;', 'const vec2 ddx    = dx;'),
        (MR, 'const vec2 ddy    = dy * kShare;', 'const vec2 ddy    = dy;')]),
    'b03-no-inset': ('96', "Step 16's state: the coordinate not kept inside its stone", 16, []),
    'b04-seven-levels': ('96', 'the atlas with 7 levels, down to 4 by 4', None, [
        (M, 'constexpr uint32_t kLevels = 5u;', 'constexpr uint32_t kLevels = 7u;')]),
    'b05-inset-floor': ('96', 'the inset of the finer level, the level rounded down', None, [
        (MR, 'exp2(clamp(ceil(lambda), 0.0, kLastLevel))', 'exp2(clamp(floor(lambda), 0.0, kLastLevel))')]),
    'b06-stone-origin-swapped': ('96', "the stone's part of the atlas with its column and row swapped", None, [
        (MR, 'const vec2 origin = vec2(float(stone % 4u), float(stone / 4u)) * kShare;',
             'const vec2 origin = vec2(float(stone / 4u), float(stone % 4u)) * kShare;')]),
    'b07-texture': ('96', 'the atlas sampled with texture(), the level left to the GPU', None, [
        (MR, 'colour = vec4(textureGrad(atlas, at, ddx, ddy).rgb, 1.0);', 'colour = vec4(texture(atlas, at).rgb, 1.0);')]),
    # ---- App B: Lesson 95, the visibility buffer ----
    'b10-no-plus-one': ('95', 'the first pass writes the number itself, without the 1', None, [
        (MI, 'id = uint(gl_PrimitiveID) + 1u;', 'id = uint(gl_PrimitiveID);')]),
    'b11-no-minus-one': ('95', 'the second pass takes nothing off the id', None, [
        (MR, 'const uint triangle = id - 1u;', 'const uint triangle = id;')]),
    'b12-no-perspective': ('95', 'the weights not corrected for perspective', None, [
        (MR, '''    vec3 w = vec3(1.0 - b1 - b2, b1, b2) / vec3(c[0].w, c[1].w, c[2].w);
    w /= w.x + w.y + w.z;
''', '''    vec3 w = vec3(1.0 - b1 - b2, b1, b2);
''')]),
    'b13-no-hand-over': ('95', 'no hand-over between the passes', None, [(M, MOSAIC_HANDOVER, '')]),
    'b14-ids-linear': ('95', "the ids' sampler left linear, the builder's default", None, [
        (M, NEAREST_IDS, '''                        .SetDebugName("ids")''')]),
    'b15-no-geometry-feature': ('95', 'the device without geometryShader', None, [
        (M, '''    features.Require(&VkPhysicalDeviceFeatures::geometryShader);
''', '')]),
    'b16-resolve-culled': ('95', "the second pass's pipeline with the builder's default cull mode", None, [
        (M, '''        .AddShader(ShaderPath("Shaders/resolve.frag"))
        .SetCullMode(Pipelines::CullMode::None)
''', '''        .AddShader(ShaderPath("Shaders/resolve.frag"))
''')]),
    'b18-first-pass-culled': ('95', "the first pass's pipeline with the builder's default cull mode", None, [
        (M, '''        .AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Corner, position))
        .SetCullMode(Pipelines::CullMode::None)
''', '''        .AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Corner, position))
''')]),
    'b17-id-sampled': ('95', 'the id read through the sampler, with texture()', None, [
        (MR, 'const uint  id    = texelFetch(ids, pixel, 0).r;',
             'const uint  id    = texture(ids, gl_FragCoord.xy / vec2(textureSize(ids, 0))).r;')]),
    # ---- App B: Lesson 51, compressed textures ----
    'b20-colours-other-order': ('51', "each block's smaller colour first", None, [
        (M, 'const uint16_t   color0 = To565(high), color1 = To565(low);',
            'const uint16_t   color0 = To565(low), color1 = To565(high);')]),
    'b21-codes-by-column': ('51', "a block's codes taken column by column", None, [
        (M, 'const uint32_t t = level[(by + k / 4u) * size + bx + k % 4u];',
            'const uint32_t t = level[(by + k % 4u) * size + bx + k / 4u];')]),
    'b22-red-and-blue': ('51', 'R5G6B5 with red and blue the other way round', None, [
        (M, 'return static_cast<uint16_t>(((c.r >> 3u) << 11u) | ((c.g >> 2u) << 5u) | (c.b >> 3u));',
            'return static_cast<uint16_t>(((c.b >> 3u) << 11u) | ((c.g >> 2u) << 5u) | (c.r >> 3u));')]),
    'b23-srgb': ('51', 'the atlas made as BC1_RGB_SRGB', None, [
        (M, 'constexpr VkFormat kAtlasFormat = VK_FORMAT_BC1_RGB_UNORM_BLOCK;',
            'constexpr VkFormat kAtlasFormat = VK_FORMAT_BC1_RGB_SRGB_BLOCK;')]),
    'b24-offsets-in-texels': ('51', "each level's offset counted at 4 bytes a texel, as for R8G8B8A8", None, [
        (M, '''    std::vector<uint32_t>          level = PaintAtlas();
''', '''    std::vector<uint32_t>          level = PaintAtlas();
    VkDeviceSize                   offset = 0u;
'''),
        (M, 'regions.push_back(Resources::MakeBufferImageCopy(builder.Desc(), k, 0u, 1u, bytes.size()));',
            'regions.push_back(Resources::MakeBufferImageCopy(builder.Desc(), k, 0u, 1u, offset));\n        offset += VkDeviceSize{size} * size * 4u;')]),
    'b25-no-bc-feature': ('51', 'the device without textureCompressionBC', None, [
        (M, '''    features.Require(&VkPhysicalDeviceFeatures::textureCompressionBC);
''', '')]),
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
