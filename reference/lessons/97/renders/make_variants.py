#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step, or after the step a variant names), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy
of the app.

    python make_variants.py

Each patch starts with lines patch ignores: the mistake in words, the lesson whose topic it gets wrong, and the step
whose state it changes. Every edit must find its text exactly once, or this script stops: a variant that no longer
matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

G = 'Gems.cpp'; GL = 'Shaders/lighting.frag'; GR = 'Shaders/resolve.frag'; GB = 'Shaders/gbuffer.frag'; GV = 'Shaders/vis.frag'
C = 'Copper.cpp'; CP = 'Shaders/pack.frag'; CS = 'Shaders/show.frag'

LIGHT_LOOP = '''        for (int s = 0; s < int(counts.samples); ++s)
        {
            const vec3 albedo = texelFetch(albedoTarget, texel, s).rgb;
            const vec3 n      = texelFetch(normalTarget, texel, s).xyz;
            colour += dot(n, n) < 0.25 ? kVelvet : Shade(albedo, normalize(n));
        }
        colour /= float(counts.samples);
'''
LIGHT_AVERAGED = '''        vec3 albedo = vec3(0.0);
        vec3 n      = vec3(0.0);
        for (int s = 0; s < int(counts.samples); ++s)
        {
            albedo += texelFetch(albedoTarget, texel, s).rgb;
            n      += texelFetch(normalTarget, texel, s).xyz;
        }
        albedo /= float(counts.samples);
        n      /= float(counts.samples);
        colour = dot(n, n) < 0.25 ? kVelvet : Shade(albedo, normalize(n));
'''
RESOLVE_LOOP = '''        for (int s = 0; s < int(counts.samples); ++s)
        {
            const uint id = texelFetch(idTarget, texel, s).r;
            if (id == 0u)
            {
                colour += kVelvet;
                continue;
            }
            const Facet facet = facets[id - 1u];
            colour += Shade(facet.albedo.rgb, facet.normal.xyz);
        }
        colour /= float(counts.samples);
'''
RESOLVE_ZERO = '''        const uint id = texelFetch(idTarget, texel, 0).r;
        if (id == 0u)
            colour = kVelvet;
        else
        {
            const Facet facet = facets[id - 1u];
            colour = Shade(facet.albedo.rgb, facet.normal.xyz);
        }
'''
CHOOSE = '''    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats,
                                                    static_cast<VkSampleCountFlagBits>(wanted_))
                          .MoveInto(samples_);
        !chosen)
        return chosen;
'''
FROM_LIMITS = '''    const Rasterizer::MultisampleLimits limits = Rasterizer::ReadMultisampleLimits(Device().PhysicalHandle());
    const std::array<VkSampleCountFlags, 3> kinds{limits.color, limits.integerColor, limits.depth};
    samples_ = Rasterizer::HighestSampleCount(Rasterizer::CommonSampleCounts(kinds),
                                              static_cast<VkSampleCountFlagBits>(wanted_));
    (void)formats;
'''
DEPTH_BARRIER = '''    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, depth, depth);
'''
HANDOVER = '''    for (const auto* image : {&*albedo_, &*normal_, &*ids_})
        Resources::TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, colour,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
'''
# name: (lesson, words, step or None for the last, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: the topic (Lesson 97) ----
    'a01-normal-in-rgba8': ('97', 'the G-buffer\'s normal stored in RGBA8 UNORM: 4 bytes, and no negative numbers', None, [
        (G, 'constexpr VkFormat kNormalFormat = VK_FORMAT_R16G16B16A16_SFLOAT;', 'constexpr VkFormat kNormalFormat = VK_FORMAT_R8G8B8A8_UNORM;')]),
    'a02-outputs-swapped': ('97', 'gbuffer.frag\'s two outputs the other way round: the normal at location 0', None, [
        (GB, 'layout(location = 0) out vec4 outAlbedo;\nlayout(location = 1) out vec4 outNormal;',
             'layout(location = 1) out vec4 outAlbedo;\nlayout(location = 0) out vec4 outNormal;')]),
    'a03-id-without-one': ('97', 'vis.frag writes the triangle\'s number as it is: triangle 0 writes 0, "nothing here"', None, [
        (GV, 'outId = uint(gl_PrimitiveID) + 1u;', 'outId = uint(gl_PrimitiveID);')]),
    'a04-one-not-taken-off': ('97', 'the resolve looks up facets[id]: the 1 the first pass added is not taken off', None, [
        (GR, 'const Facet facet = facets[id - 1u];', 'const Facet facet = facets[id];')]),
    'a05-lighting-no-nothing-test': ('97', 'the lighting pass lights every sample: no test for a normal of 0', None, [
        (GL, 'colour += dot(n, n) < 0.25 ? kVelvet : Shade(albedo, normalize(n));', 'colour += Shade(albedo, normalize(n));')]),
    'a06-resolve-no-nothing-test': ('97', 'the resolve looks up every sample\'s id: no test for 0', None, [
        (GR, '''            if (id == 0u)
            {
                colour += kVelvet;
                continue;
            }
            const Facet facet = facets[id - 1u];''', '''            const Facet facet = facets[id - 1u];''')]),
    'a07-ids-counted-as-twelve': ('97', 'the visibility buffer\'s bytes counted as the G-buffer\'s: 12 a sample', None, [
        (G, 'vCounts_ = {static_cast<uint32_t>(samples_), BytesOf(kIdFormat)};',
            'vCounts_ = {static_cast<uint32_t>(samples_), BytesOf(kAlbedoFormat) + BytesOf(kNormalFormat)};')]),
    'a08-depth-counted': ('97', 'the depth target\'s 4 bytes counted into the G-buffer\'s bar', None, [
        (G, 'gCounts_ = {static_cast<uint32_t>(samples_), BytesOf(kAlbedoFormat) + BytesOf(kNormalFormat)};',
            'gCounts_ = {static_cast<uint32_t>(samples_), BytesOf(kAlbedoFormat) + BytesOf(kNormalFormat) + BytesOf(kDepthFormat)};')]),
    'a09-no-geometry-shader-feature': ('97', 'the device made without geometryShader, which gl_PrimitiveID in a fragment shader needs', None, [
        (G, 'features.GraphicsOperations().Require(&VkPhysicalDeviceFeatures::geometryShader);', 'features.GraphicsOperations();')]),
    'a10-no-depth-test': ('97', 'the first passes without a depth test: a pixel keeps whichever triangle came last', None, [
        (G, '            .SetDepthTest(true, VK_COMPARE_OP_LESS)\n            .SetDepthWrite(true)\n', '')]),
    # ---- App A: several samples (Lesson 45) ----
    'a11-lit-after-averaging': ('45', 'the lighting pass averages the samples\' albedo and normal, then lights once', None, [
        (GL, LIGHT_LOOP, LIGHT_AVERAGED)]),
    'a12-resolve-sample-zero': ('45', 'the resolve lights sample 0\'s triangle alone', None, [
        (GR, RESOLVE_LOOP, RESOLVE_ZERO)]),
    'a13-count-from-limits': ('45', 'the sample count from the device\'s limits, not from each format\'s own counts', None, [
        (G, CHOOSE, FROM_LIMITS)]),
    'a25-one-sample-not-refused': ('45', 'the sample count from the limits, and a count of 1 not refused', None, [
        (G, CHOOSE, FROM_LIMITS),
        (G, '''    if (samples_ == VK_SAMPLE_COUNT_1_BIT)
        return Failed(ErrorCode::NotSupported, "these targets can have 1 sample a pixel only, with --samples " +
                                                   std::to_string(wanted_) + ": the second passes need several");
''', '')]),
    'a14-pipelines-one-sample': ('45', 'the first passes\' pipelines without SetSampleCount: 1 sample, the targets 4', None, [
        (G, '            .SetSampleCount(samples_)\n', '')]),
    'a15-bar-of-one-sample': ('45', 'the bars count one sample\'s bytes: the sample count pushed as 1', None, [
        (G, 'gCounts_ = {static_cast<uint32_t>(samples_), BytesOf(kAlbedoFormat) + BytesOf(kNormalFormat)};',
            'gCounts_ = {1u, BytesOf(kAlbedoFormat) + BytesOf(kNormalFormat)};'),
        (G, 'vCounts_ = {static_cast<uint32_t>(samples_), BytesOf(kIdFormat)};', 'vCounts_ = {1u, BytesOf(kIdFormat)};')]),
    'a16-ids-averaged': ('45', 'the id shown below is the average of the samples\' ids', None, [
        (GR, '''        const uint id = texelFetch(idTarget, texel, 0).r;
        colour = id == 0u ? kVelvet : IdColour(id);''', '''        uint id = 0u;
        for (int s = 0; s < int(counts.samples); ++s)
            id += texelFetch(idTarget, texel, s).r;
        id /= counts.samples;
        colour = id == 0u ? kVelvet : IdColour(id);''')]),
    'a17-samples-not-stored': ('45', 'the colour targets\' samples not stored (DONT_CARE), as a resolving attachment\'s are', None, [
        (G, '''        Cleared(albedo_->View(), colour, VK_ATTACHMENT_STORE_OP_STORE, {}),
        Cleared(normal_->View(), colour, VK_ATTACHMENT_STORE_OP_STORE, {})};''', '''        Cleared(albedo_->View(), colour, VK_ATTACHMENT_STORE_OP_DONT_CARE, {}),
        Cleared(normal_->View(), colour, VK_ATTACHMENT_STORE_OP_DONT_CARE, {})};'''),
        (G, 'Cleared(ids_->View(), colour, VK_ATTACHMENT_STORE_OP_STORE, {})', 'Cleared(ids_->View(), colour, VK_ATTACHMENT_STORE_OP_DONT_CARE, {})')]),
    'a18-single-sampled-in-shader': ('45', 'lighting.frag declares its targets sampler2D, and reads level 0', None, [
        (GL, 'layout(set = 0, binding = 0) uniform sampler2DMS albedoTarget;\nlayout(set = 0, binding = 1) uniform sampler2DMS normalTarget;',
             'layout(set = 0, binding = 0) uniform sampler2D albedoTarget;\nlayout(set = 0, binding = 1) uniform sampler2D normalTarget;'),
        (GL, 'const ivec2 size  = textureSize(albedoTarget);', 'const ivec2 size  = textureSize(albedoTarget, 0);'),
        (GL, '''            const vec3 albedo = texelFetch(albedoTarget, texel, s).rgb;
            const vec3 n      = texelFetch(normalTarget, texel, s).xyz;''', '''            const vec3 albedo = texelFetch(albedoTarget, texel, 0).rgb;
            const vec3 n      = texelFetch(normalTarget, texel, 0).xyz;''')]),
    # ---- App A: render targets (Lesson 94) ----
    'a19-not-sampled': ('94', 'the colour targets\' uses without Sampled: drawn into, then read all the same', None, [
        (G, 'const std::vector<TargetUse> drawnThenRead{TargetUse::ColourWrite, TargetUse::Sampled};',
            'const std::vector<TargetUse> drawnThenRead{TargetUse::ColourWrite};')]),
    'a20-full-size-targets': ('94', 'the targets the output\'s whole size: scale 1', None, [
        (G, 'half.scale = 0.5f;', 'half.scale = 1.0f;')]),
    'a21-depth-as-colour-use': ('94', 'the depth target made with the colour targets\' uses', None, [
        (G, 'target(kDepthFormat, depthOnly, "depth", depth_)', 'target(kDepthFormat, drawnThenRead, "depth", depth_)')]),
    # ---- App A: orderings and layouts (checked by stage 4) ----
    'a22-no-depth-barrier': ('26', 'no barrier on depth between the two first passes', None, [
        (G, DEPTH_BARRIER, '')]),
    'a23-no-hand-over': ('26', 'the targets left in COLOR_ATTACHMENT_OPTIMAL when the second passes read them', None, [
        (G, HANDOVER, '')]),
    'a24-linear-sampler': ('26', 'the targets\' sampler linear', None, [
        (G, '.SetFilter(Resources::Filter::Nearest)', '.SetFilter(Resources::Filter::Linear)')]),
    # ---- App B: the topic (Lesson 97), octahedral packing ----
    'b01-encode-no-fold': ('97', 'OctEncode without the fold: a normal with z below 0 stored as its mirror above', None, [
        (CP, """    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return n.xy;""", """    return n.xy;""")]),
    'b02-decode-no-fold': ('97', 'OctDecode without the fold back', None, [
        (CS, """    vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return normalize(n);""", """    vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    return normalize(n);""")]),
    'b03-fold-not-swapped': ('97', 'the fold in OctEncode takes 1 - |x| for x and 1 - |y| for y: not swapped', None, [
        (CP, 'n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);\n    return n.xy;',
             'n.xy = (1.0 - abs(n.xy)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);\n    return n.xy;')]),
    'b04-not-on-the-octahedron': ('97', 'OctEncode without the division by |x| + |y| + |z|', None, [
        (CP, '    n /= abs(n.x) + abs(n.y) + abs(n.z);\n', '')]),
    'b05-decode-not-unit': ('97', 'OctDecode returns the point of the octahedron, not made unit length', None, [
        (CS, '        n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);\n    return normalize(n);',
             '        n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);\n    return n;')]),
    'b06-both-octahedral-in-8-bits': ('97', 'the fourth target R8G8_UNORM too: octahedral in 16 bits stored in 8', None, [
        (C, '{"octahedral in 16 bits", VK_FORMAT_R16G16_UNORM, true, 16u},', '{"octahedral in 16 bits", VK_FORMAT_R8G8_UNORM, true, 16u},')]),
    'b28-octahedral-in-four-bytes': ('97', 'the two 8-bit octahedral numbers stored in an R8G8B8A8_UNORM target: 4 bytes', None, [
        (C, '{"octahedral in 8 bits", VK_FORMAT_R8G8_UNORM, true, 8u},', '{"octahedral in 8 bits", VK_FORMAT_R8G8B8A8_UNORM, true, 8u},')]),
    'b07-nothing-test-missing': ('97', 'show.frag lights every pixel: no test of the albedo\'s alpha', None, [
        (CS, 'if (albedo.a >= 0.5)', 'if (true)')]),
    'b08-measure-no-fold': ('97', 'the CPU\'s OctEncode without the fold', None, [
        (C, """    if (n.z < 0.0)
        return {(1.0 - std::abs(n.y)) * (n.x >= 0.0 ? 1.0 : -1.0), (1.0 - std::abs(n.x)) * (n.y >= 0.0 ? 1.0 : -1.0)};
    return {n.x, n.y};""", """    return {n.x, n.y};""")]),
    'b09-angle-from-acos': ('97', 'the angle from acos of the dot product, in floats', None, [
        (C, 'return glm::degrees(std::atan2(glm::length(glm::cross(a, b)), glm::dot(a, b)));',
            'return glm::degrees(std::acos(std::min(1.f, static_cast<float>(glm::dot(a, b)))));')]),
    # ---- App B: formats (Lesson 49) ----
    'b10-bytes-without-bias': ('49', 'x, y, z written to the UNORM target as they are: no move from -1..1 to 0..1', None, [
        (CP, 'outBytes  = vec4(n * 0.5 + 0.5, 1.0);', 'outBytes  = vec4(n, 1.0);')]),
    'b11-bytes-read-without-bias': ('49', 'the UNORM target\'s x, y, z read as they are: not moved back to -1..1', None, [
        (CS, 'n = normalize(texelFetch(bytesTarget, texel, 0).xyz * 2.0 - 1.0);', 'n = normalize(texelFetch(bytesTarget, texel, 0).xyz);')]),
    'b12-oct-without-bias': ('49', 'the octahedral pair written to the UNORM targets as it is', None, [
        (CP, 'const vec2 oct = OctEncode(n) * 0.5 + 0.5;', 'const vec2 oct = OctEncode(n);')]),
    'b13-measure-wrong-bits': ('49', 'the measurement rounds the 8-bit x, y, z to 16 bits', None, [
        (C, '{"x, y, z in 8 bits", VK_FORMAT_R8G8B8A8_UNORM, false, 8u},', '{"x, y, z in 8 bits", VK_FORMAT_R8G8B8A8_UNORM, false, 16u},')]),
    'b14-measure-truncates': ('49', 'the measurement cuts the fraction off instead of rounding to the nearest', None, [
        (C, 'const uint32_t stored = Formats::FloatToUnorm(static_cast<float>(value * 0.5 + 0.5), bits);',
            'const uint32_t stored = static_cast<uint32_t>((value * 0.5 + 0.5) * ((1u << bits) - 1u));')]),
    'b15-measure-no-bias': ('49', 'the measurement gives FloatToUnorm the number from -1 to 1 as it is', None, [
        (C, """    const uint32_t stored = Formats::FloatToUnorm(static_cast<float>(value * 0.5 + 0.5), bits);
    return static_cast<double>(Formats::UnormToFloat(stored, bits)) * 2.0 - 1.0;""",
            """    const uint32_t stored = Formats::FloatToUnorm(static_cast<float>(value), bits);
    return static_cast<double>(Formats::UnormToFloat(stored, bits));""")]),
    'b16-half-without-sign': ('49', 'the 16-bit float read and written as if it had no sign bit', None, [
        (C, '''    const uint32_t stored = Formats::FloatToSmallFloat(static_cast<float>(value), 5u, 10u, true);
    return static_cast<double>(Formats::SmallFloatToFloat(stored, 5u, 10u, true));''',
            '''    const uint32_t stored = Formats::FloatToSmallFloat(static_cast<float>(value), 5u, 10u, false);
    return static_cast<double>(Formats::SmallFloatToFloat(stored, 5u, 10u, false));''')]),
    'b17-bytes-by-components': ('49', 'the bytes bar counts components, not bytes', None, [
        (C, 'bars_.bytes[w] = Formats::FindFormat(kWays[w].format)->blockBytes;', 'bars_.bytes[w] = Formats::FindFormat(kWays[w].format)->componentCount;')]),
    'b18-pipeline-formats-swapped': ('49', 'the pipeline\'s attachments name the two octahedral formats the other way round', None, [
        (C, """    for (const Way& way : kWays)
        pack.AddColorAttachment(way.format);""", """    for (const size_t w : {0u, 1u, 3u, 2u})
        pack.AddColorAttachment(kWays[w].format);""")]),
    # ---- App B: tangent space (Lesson 33) ----
    'b19-dent-normal-as-world': ('33', 'the dent\'s normal used as a world direction: no frame', None, [
        (CP, 'const vec3  n     = normalize(tn.x * T + tn.y * B + tn.z * N);', 'const vec3  n     = normalize(tn);')]),
    'b20-no-handedness': ('33', 'B = cross(N, T), its sign not worked out', None, [
        (CP, 'const vec3  B     = cross(N, T) * handedness;', 'const vec3  B     = cross(N, T);')]),
    'b21-no-det': ('33', 'dP/du and dP/dv not divided by det', None, [
        (CP, 'const vec3  dpdu  = (dpdx * duvdy.y - dpdy * duvdx.y) / det;\n    const vec3  dpdv  = (dpdy * duvdx.x - dpdx * duvdy.x) / det;',
             'const vec3  dpdu  = (dpdx * duvdy.y - dpdy * duvdx.y);\n    const vec3  dpdv  = (dpdy * duvdx.x - dpdx * duvdy.x);')]),
    'b22-t-from-the-step-across': ('33', 'T from dP/dx in place of dP/du', None, [
        (CP, 'const vec3  T     = normalize(dpdu - N * dot(N, dpdu));', 'const vec3  T     = normalize(dpdx - N * dot(N, dpdx));')]),
    'b23-no-gram-schmidt': ('33', 'T = normalize(dP/du): N\'s part not taken away', None, [
        (CP, 'const vec3  T     = normalize(dpdu - N * dot(N, dpdu));', 'const vec3  T     = normalize(dpdu);')]),
    'b24-lit-with-n': ('33', 'the dent\'s normal worked out and not used: n = N', None, [
        (CP, 'const vec3  n     = normalize(tn.x * T + tn.y * B + tn.z * N);', 'const vec3  n     = N;')]),
    'b25-fine-derivatives': ('33', 'dFdxFine and dFdyFine in place of dFdx and dFdy', None, [
        (CP, 'const vec3  dpdx  = dFdx(v_world), dpdy = dFdy(v_world);\n    const vec2  duvdx = dFdx(v_uv), duvdy = dFdy(v_uv);',
             'const vec3  dpdx  = dFdxFine(v_world), dpdy = dFdyFine(v_world);\n    const vec2  duvdx = dFdxFine(v_uv), duvdy = dFdyFine(v_uv);')]),
    # ---- App B: the hand-over (checked by stage 4) ----
    'b26-no-hand-over': ('26', 'the five targets left in COLOR_ATTACHMENT_OPTIMAL when show.frag reads them', None, [
        (C, """    // The hand-over: written as attachments, read by the second pass.
    for (uint32_t t = 0u; t < 5u; ++t)
        Resources::TransitionImage(cb, (t == 0u ? *albedo_ : *normals_[t - 1u]).Handle(), VK_IMAGE_ASPECT_COLOR_BIT, written,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
""", '')]),
    'b27-not-sampled': ('94', 'the targets\' usage without Sampled', None, [
        (C, 'FrameGraph::RequiredUsage({FrameGraph::TargetUse::ColourWrite, FrameGraph::TargetUse::Sampled});',
            'FrameGraph::RequiredUsage({FrameGraph::TargetUse::ColourWrite});')]),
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
