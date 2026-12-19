#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written.
A run named a.. changes App A (Apps/126a, Pebbles), b.. App B (Apps/126b, Beacon)."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

P = 'Pebbles.cpp'; AO = 'Shaders/ao.comp'; AV = 'Shaders/average.comp'; CL = 'Shaders/clay.comp'
B = 'Beacon.cpp'; V = 'Shaders/visibility.comp'; BAR = 'Shaders/bar.comp'

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-occlusion-tmin-0': ('126', "the occlusion rays' tmin 0", [
        (AO, 'kTmin    = 0.001;', 'kTmin    = 0.0;'),
    ]),
    'a02-radius-100': ('126', 'a radius of 100', [
        (AO, 'kRadius  = 0.5;', 'kRadius  = 100.0;'),
    ]),
    'a03-no-rotation': ('126', 'the same directions at every pixel, every frame', [
        (AO, '    const vec2 rotate = vec2(Hash(x * 1973u + y * 9277u + f * 26699u), Hash(x * 26699u + y * 3181u + f * 1973u)) *\n                        2.3283064365386963e-10;', '    const vec2 rotate = vec2(0.0);'),
    ]),
    'a04-rotation-without-frame': ('126', 'the rotation by the pixel only: the same directions every frame', [
        (AO, 'Hash(x * 1973u + y * 9277u + f * 26699u), Hash(x * 26699u + y * 3181u + f * 1973u)', 'Hash(x * 1973u + y * 9277u), Hash(x * 26699u + y * 3181u)'),
    ]),
    'a05-no-occlusion': ('126', 'no occlusion rays: every ray counted open', [
        (AO, '            ++open;', '            ++open;\n        open = i + 1u;'),
    ]),
    'a06-occlusion-from-eye': ('126', 'the occlusion rays started from the eye, not the hit point', [
        (AO, 'hit,\n                              kTmin, d, kRadius);', 'kEye,\n                              kTmin, d, kRadius);'),
    ]),
    'a07-occlusion-not-walked': ('126', 'the occlusion queries never walked: no rayQueryProceedEXT', [
        (AO, '        while (rayQueryProceedEXT(occlusionRay)) {}\n', ''),
    ]),
    'a08-never-walked': ('126', 'no query walked: no rayQueryProceedEXT at all', [
        (AO, '    while (rayQueryProceedEXT(eyeRay)) {}\n', ''),
        (AO, '        while (rayQueryProceedEXT(occlusionRay)) {}\n', ''),
    ]),
    'a09-normal-always-up': ('126', "a stone's normal taken as the floor's, up", [
        (AO, '        normal = normalize(hit - rayQueryGetIntersectionObjectToWorldEXT(eyeRay, true)[3]);', '        normal = vec3(0.0, 1.0, 0.0);'),
    ]),
    'a10-normal-inwards': ('126', "a stone's normal pointing in, towards its centre", [
        (AO, 'normalize(hit - rayQueryGetIntersectionObjectToWorldEXT(eyeRay, true)[3])', 'normalize(rayQueryGetIntersectionObjectToWorldEXT(eyeRay, true)[3] - hit)'),
    ]),
    'a11-instance-id': ('126', 'the floor told from a stone by the instance id', [
        (AO, 'rayQueryGetIntersectionInstanceCustomIndexEXT(eyeRay, true) != int(kFloor)', 'rayQueryGetIntersectionInstanceIdEXT(eyeRay, true) != int(kFloor)'),
    ]),
    'a12-eye-first-hit': ('126', "the camera's ray ended at its first hit", [
        (AO, 'rayQueryInitializeEXT(eyeRay, scene, gl_RayFlagsOpaqueEXT, 0xFF', 'rayQueryInitializeEXT(eyeRay, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF'),
    ]),
    'a13-uniform-hemisphere': ('126', 'the directions uniform over the hemisphere, not cosine-weighted', [
        (AO, 'const float r   = sqrt(u.x);', 'const float r   = sqrt(1.0 - (1.0 - u.x) * (1.0 - u.x));'),
        (AO, 'sqrt(1.0 - u.x) * normal;', '(1.0 - u.x) * normal;'),
    ]),
    'a14-four-rays': ('126', 'four rays a pixel', [
        (AO, 'kSamples = 16u;', 'kSamples = 4u;'),
        (CL, 'kSamples = 16u;', 'kSamples = 4u;'),
    ]),
    'a15-random-not-stratified': ('126', "each ray's second number a hash, not the van der Corput sequence", [
        (AO, 'float Radical(uint i) { return float(bitfieldReverse(i)) * 2.3283064365386963e-10; }', 'float Radical(uint i) { return float(Hash(i * 7919u + 1u)) * 2.3283064365386963e-10; }'),
    ]),
    'a16-occlusion-no-first-hit-flag': ('126', 'the occlusion rays without gl_RayFlagsTerminateOnFirstHitEXT', [
        (AO, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, hit', 'gl_RayFlagsOpaqueEXT, 0xFF, hit'),
    ]),
    'a17-eye-not-tested': ('126', "the camera's committed intersection read without the test for a hit", [
        (AO, '    if (rayQueryGetIntersectionTypeEXT(eyeRay, true) != gl_RayQueryCommittedIntersectionTriangleEXT)\n    {\n        imageStore(layer, pixel, uvec4(kSamples));   // nothing there: all open\n        return;\n    }\n', ''),
    ]),
    'a18-version-450': ('126', 'the shader at #version 450', [
        (AO, '#version 460', '#version 450'),
    ]),
    'a19-no-ray-query-feature': ('126', 'the device without rayQuery', [
        (P, '                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)\n', ''),
    ]),
    'a20-every-view-layer-0': ('48', "every layer's view of layer 0", [
        (P, 'view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, k, 1u};', 'view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};'),
    ]),
    'a21-own-view-written': ('48', "the image's own view, all four layers, bound for writing", [
        (P, '.WriteImage(0, layer_[k]->Handle(),', '.WriteImage(0, occlusion_->View(),'),
    ]),
    'a22-views-2d-array': ('48', "the layers' views of type VK_IMAGE_VIEW_TYPE_2D_ARRAY", [
        (P, 'view.type      = VK_IMAGE_VIEW_TYPE_2D;', 'view.type      = VK_IMAGE_VIEW_TYPE_2D_ARRAY;'),
    ]),
    'a23-one-layer': ('48', 'the image made with one layer', [
        (P, '        .SetArrayLayers(kLayers)\n', ''),
    ]),
    'a24-only-layer-0-read': ('48', 'the clay picture reads layer 0 only', [
        (CL, 'open += imageLoad(occlusion, ivec3(pixel, int(k))).r;', 'open += imageLoad(occlusion, ivec3(pixel, 0)).r;'),
    ]),
    'a25-image-r32-sfloat': ('48', 'the image made R32_SFLOAT, not R32_UINT', [
        (P, '.SetFormat(VK_FORMAT_R32_UINT)', '.SetFormat(VK_FORMAT_R32_SFLOAT)'),
    ]),
    'a26-never-general': ('48', 'the buffer never moved to GENERAL', [
        (P, '            Resources::TransitionImage(cb, occlusion_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,\n                                       VK_IMAGE_LAYOUT_GENERAL);', ''),
    ]),
    'a27-no-barrier-in-tree': ('58', 'no barrier() at the end of each step of the tree', [
        (AV, '            part[lane] += part[lane + stride];\n        barrier();', '            part[lane] += part[lane + stride];'),
    ]),
    'a28-no-barrier-before-tree': ('58', 'no barrier() between writing the values and the tree', [
        (AV, '    part[lane] = value;\n    barrier();', '    part[lane] = value;'),
    ]),
    'a29-edge-returns': ('58', 'an invocation past the edge returns before the barriers', [
        (AV, '    uint value = 0u;\n    if (pixel.x < size.x && pixel.y < size.y)\n', '    if (pixel.x >= size.x || pixel.y >= size.y)\n        return;\n    uint value = 0u;\n'),
    ]),
    'a30-edge-brings-open': ('58', 'an invocation past the edge brings every ray open, not 0', [
        (AV, '    uint value = 0u;\n    if (pixel.x < size.x && pixel.y < size.y)\n', '    uint value = kAll;\n    if (pixel.x < size.x && pixel.y < size.y)\n    {\n        value = 0u;\n'),
        (AV, '            value += imageLoad(occlusion, ivec3(pixel, int(k))).r;\n', '            value += imageLoad(occlusion, ivec3(pixel, int(k))).r;\n    }\n'),
        (AV, 'shared uint part[256];', 'shared uint part[256];\nconst uint kAll = 64u;'),
    ]),
    'a31-stride-from-64': ('58', 'the strides from 64, not 128', [
        (AV, 'stride = 128u;', 'stride = 64u;'),
    ]),
    'a32-groups-rounded-down': ('58', "the reduction's groups rounded down", [
        (P, 'averageGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kAverageGroup, kAverageGroup, 1u});', 'averageGroups_ = {TargetWidth() / kAverageGroup, TargetHeight() / kAverageGroup, 1u};'),
    ]),
    'a33-mean-over-invocations': ('58', 'the mean divided by the invocations dispatched, not the pixels', [
        (CL, 'float(size.x) * float(size.y) * float(kSamples * push.layers)', 'float(size.x) * float((size.y + 15) / 16 * 16) * float(kSamples * push.layers)'),
    ]),
    'a34-plain-store': ('58', "the group's sum stored, not added with atomicAdd", [
        (AV, 'atomicAdd(total.open, part[0]);', 'total.open = part[0];'),
    ]),
    'a35-total-not-cleared': ('58', 'the total not cleared each frame', [
        (P, '    vkCmdFillBuffer(cb, total_->Handle(), 0u, sizeof(uint32_t), 0u);\n', ''),
    ]),
    'a36-no-barrier-after-clear': ('58', 'no barrier between the clear and the reduction', [
        (P, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, shader,\n                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', ''),
    ]),
    'a37-no-barrier-before-average': ('58', 'no barrier between the trace and the reduction', [
        (P, '    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n    // The reduction', '    // The reduction'),
    ]),
    'a38-no-barrier-before-clay': ('58', 'no barrier between the reduction and the picture', [
        (P, '    run(*average_, averageGroups_);\n    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', '    run(*average_, averageGroups_);\n'),
    ]),
    'b01-shadow-not-walked': ('126', 'the query towards the lamp never walked', [
        (V, '        while (rayQueryProceedEXT(shadowRay)) {}\n', ''),
    ]),
    'b02-shadow-from-above': ('126', 'the ray towards the lamp started where the downward ray did', [
        (V, 'rayQueryInitializeEXT(shadowRay, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, point,', 'rayQueryInitializeEXT(shadowRay, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, vec3(xz.x, kAbove, xz.y),'),
    ]),
    'b03-shadow-tmin-0': ('126', 'the ray towards the lamp with tmin 0', [
        (V, 'kTmin    = 0.001;', 'kTmin    = 0.0;'),
    ]),
    'b04-shadow-past-lamp': ('126', 'the ray towards the lamp going on past it, to 100', [
        (V, 'towards, reach);', 'towards, 100.0);'),
    ]),
    'b05-not-normalised': ('126', 'the direction towards the lamp not normalised', [
        (V, 'const vec3  towards  = toLamp / reach;', 'const vec3  towards  = toLamp;'),
    ]),
    'b06-normal-down': ('126', "the normal's cross product the other way round: it points down", [
        (V, 'normalize(cross(vec3(0.0, hz - h, push.texel), vec3(push.texel, hx - h, 0.0)))', 'normalize(cross(vec3(push.texel, hx - h, 0.0), vec3(0.0, hz - h, push.texel)))'),
    ]),
    'b07-down-from-low': ('126', 'the downward rays started at height 0.5, below the hilltops', [
        (V, 'kAbove   = 10.0;', 'kAbove   = 0.5;'),
    ]),
    'b08-lamp-y-z-swapped': ('126', 'the lamp pushed as (x, z, height), not (x, height, z)', [
        (B, 'const Push push{{lampX_, lampHeight_, lampZ_}', 'const Push push{{lampX_, lampZ_, lampHeight_}'),
    ]),
    'b09-shadow-no-first-hit-flag': ('126', 'the ray towards the lamp without gl_RayFlagsTerminateOnFirstHitEXT', [
        (V, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, point', 'gl_RayFlagsOpaqueEXT, 0xFF, point'),
    ]),
    'b10-down-not-tested': ('126', "the downward query's distance read without the test for a hit", [
        (V, '    return rayQueryGetIntersectionTypeEXT(down, true) == gl_RayQueryCommittedIntersectionTriangleEXT;', '    return true;'),
    ]),
    'b11-version-450': ('126', 'the shader at #version 450', [
        (V, '#version 460', '#version 450'),
    ]),
    'b12-every-lane-adds': ('62', "every lane adds its subgroup's sum: no subgroupElect", [
        (V, '    if (subgroupElect())\n        atomicAdd(lit.texels, sum);', '    atomicAdd(lit.texels, sum);'),
    ]),
    'b13-add-inside-elect': ('62', 'subgroupAdd called inside the subgroupElect branch', [
        (V, '    const uint sum = subgroupAdd(seen);\n    if (subgroupElect())\n        atomicAdd(lit.texels, sum);', '    if (subgroupElect())\n        atomicAdd(lit.texels, subgroupAdd(seen));'),
    ]),
    'b14-inclusive-add': ('62', 'subgroupInclusiveAdd, not subgroupAdd', [
        (V, 'const uint sum = subgroupAdd(seen);', 'const uint sum = subgroupInclusiveAdd(seen);'),
    ]),
    'b15-no-subgroup': ('62', 'no subgroup operation: every lane adds its own 0 or 1', [
        (V, '    const uint sum = subgroupAdd(seen);\n    if (subgroupElect())\n        atomicAdd(lit.texels, sum);', '    atomicAdd(lit.texels, seen);'),
    ]),
    'b16-plain-add': ('62', "the subgroup's sum added with +=, not atomicAdd", [
        (V, '        atomicAdd(lit.texels, sum);', '        lit.texels += sum;'),
    ]),
    'b17-not-cleared': ('62', 'the count not cleared each frame', [
        (B, '    vkCmdFillBuffer(cb, lit_->Handle(), 0u, sizeof(uint32_t), 0u);\n', ''),
    ]),
    'b18-no-clear-barrier': ('62', 'no barrier between the clear and the count', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, shader,\n                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', ''),
    ]),
    'b19-operations-equal': ('62', "the device's subgroup operations compared with ==, not Contains", [
        (B, '!Devices::SubgroupOps::FromMask(subgroups.supportedOperations).Contains(needed)', 'Devices::SubgroupOps::FromMask(subgroups.supportedOperations) != needed'),
    ]),
    'b20-groups-rounded-down': ('56', 'the group counts rounded down', [
        (B, 'mapGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});', 'mapGroups_ = {TargetWidth() / kGroup, TargetHeight() / kGroup, 1u};'),
    ]),
    'b21-no-bounds-test': ('56', "no test of the map's size in the shader", [
        (V, '    if (texel.x >= size.x || texel.y >= size.y)\n        return;\n\n    // 1.', '\n    // 1.'),
    ]),
    'b22-local-id': ('56', 'the texel from gl_LocalInvocationID', [
        (V, 'const ivec2 texel = ivec2(gl_GlobalInvocationID.xy);\n    const ivec2 size  = imageSize(map);\n    if (texel.x >= size.x || texel.y >= size.y)\n        return;\n\n    // 1.', 'const ivec2 texel = ivec2(gl_LocalInvocationID.xy);\n    const ivec2 size  = imageSize(map);\n    if (texel.x >= size.x || texel.y >= size.y)\n        return;\n\n    // 1.'),
    ]),
    'b23-groups-for-16': ('56', 'the groups worked out for 16 by 16', [
        (B, 'mapGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});', 'mapGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {16u, 16u, 1u});'),
    ]),
    'b25-never-walked': ('126', 'no query walked: no rayQueryProceedEXT at all', [
        (V, '    while (rayQueryProceedEXT(down)) {}\n', ''),
        (V, '        while (rayQueryProceedEXT(shadowRay)) {}\n', ''),
    ]),
    'b24-texel-corner': ('56', "the texel's world position from its corner, not its centre", [
        (V, '(vec2(texel) + 0.5) * push.texel', 'vec2(texel) * push.texel'),
    ]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        key = name[0]
        if key not in states:
            d = Path(tempfile.mkdtemp()) / key
            subprocess.run([sys.executable, UNMARK, str(ANSWER / key), str(d)], check=True, capture_output=True)
            states[key] = d
        src = states[key] / 'Source'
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
