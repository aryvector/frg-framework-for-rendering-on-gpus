#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written.
A run named a.. changes App A (Apps/131a, ClayCity), b.. App B (Apps/131b, Courtyard)."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

C = 'ClayCity.cpp'; H = 'ClayCity.hpp'; T = 'Shaders/trace.comp'; F = 'Shaders/filter.comp'
Y = 'Courtyard.cpp'; AO = 'Shaders/ao.comp'; TL = 'Shaders/tiles.comp'; PI = 'Shaders/picture.comp'

ROTATE = ('vec2(Hash(x * 1973u + y * 9277u + f * 26699u), Hash(x * 26699u + y * 3181u + f * 1973u))')

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # Lesson 131: one occlusion ray a pixel a frame, the running sum, the guides, the edge-aware filter.
    'a01-occlusion-tmin-0': ('131', "the occlusion ray's tmin 0", [
        (T, 'kTmin    = 0.001;', 'kTmin    = 0.0;'),
    ]),
    'a02-radius-100': ('131', 'the occlusion ray 100 long, not 1', [
        (T, 'kRadius  = 1.0;', 'kRadius  = 100.0;'),
    ]),
    'a03-no-rotation': ('131', 'the same direction at every pixel and every frame', [
        (T, ROTATE + ' *\n                      2.3283064365386963e-10;', 'vec2(0.5, 0.0);'),
    ]),
    'a04-rotation-without-frame': ('131', 'the rotation by the pixel only: the same direction every frame', [
        (T, ROTATE, 'vec2(Hash(x * 1973u + y * 9277u), Hash(x * 26699u + y * 3181u))'),
    ]),
    'a05-occlusion-from-eye': ('131', 'the occlusion ray started from the eye, not the hit point', [
        (T, 'hit, kTmin,', 'kEye, kTmin,'),
    ]),
    'a06-sum-overwritten': ('131', 'no running sum: each frame overwrites it, and the filter still divides by the frames', [
        (T, 'const float before = push.frame == 0u ? 0.0 : pixels.pixel[k].sum;', 'const float before = 0.0;'),
    ]),
    'a07-sum-not-divided': ('131', 'the running sum not divided by the frames', [
        (F, 'sum / max(weights, 1e-6) / float(push.frame + 1u);', 'sum / max(weights, 1e-6);'),
    ]),
    'a08-one-frame-only': ('131', 'no running sum, and no division: the last frame alone', [
        (T, 'const float before = push.frame == 0u ? 0.0 : pixels.pixel[k].sum;', 'const float before = 0.0;'),
        (F, 'sum / max(weights, 1e-6) / float(push.frame + 1u);', 'sum / max(weights, 1e-6);'),
    ]),
    'a09-sum-not-restarted': ('131', 'frame 0 adds to what the buffer held, not to 0', [
        (T, 'const float before = push.frame == 0u ? 0.0 : pixels.pixel[k].sum;', 'const float before = pixels.pixel[k].sum;'),
    ]),
    'a10-no-filter': ('131', 'no filter: the radius 0', [
        (H, 'int32_t radius_{3};', 'int32_t radius_{0};'),
    ]),
    'a11-plain-gaussian': ('131', 'the plain Gaussian filter: no guides', [
        (H, 'int32_t radius_{3};\n    bool    plain_{false};', 'int32_t radius_{3};\n    bool    plain_{true};'),
    ]),
    'a12-surface-only': ('131', 'the filter by surface alone: no normal guide', [
        (F, '(pixels.pixel[j].id != id || dot(pixels.pixel[j].normal, normal) < kFace)', '(pixels.pixel[j].id != id)'),
    ]),
    'a13-normal-only': ('131', 'the filter by normal alone: no surface guide', [
        (F, '(pixels.pixel[j].id != id || dot(pixels.pixel[j].normal, normal) < kFace)', '(dot(pixels.pixel[j].normal, normal) < kFace)'),
    ]),
    'a14-sky-averaged': ('131', 'a neighbour that is sky not left out', [
        (F, '            if (pixels.pixel[j].id == kSky)\n                w = 0.0;   // the sky has no estimate\n            else if', '            if'),
    ]),
    'a15-sigma-radius': ('131', "the Gaussian's width the radius, not half of it", [
        (F, 'max(float(push.radius) * 0.5, 0.5)', 'max(float(push.radius), 0.5)'),
    ]),
    'a16-eye-first-hit': ('131', "the camera's ray ended at its first hit", [
        (T, 'rayQueryInitializeEXT(eyeRay, city, gl_RayFlagsOpaqueEXT, 0xFF', 'rayQueryInitializeEXT(eyeRay, city, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF'),
    ]),
    'a17-never-walked': ('131', 'no query walked: no rayQueryProceedEXT at all', [
        (T, '    while (rayQueryProceedEXT(eyeRay)) {}\n', ''),
        (T, '    while (rayQueryProceedEXT(occlusionRay)) {}\n', ''),
    ]),
    'a18-version-450': ('131', 'trace.comp at #version 450', [
        (T, '#version 460', '#version 450'),
    ]),
    'a19-no-barrier': ('131', 'no barrier between the trace and the filter', [
        (C, '    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', ''),
    ]),
    'a20-normal-always-up': ('131', "a building's normal taken as the ground's, up", [
        (T, '    if (id != 0u)\n    {\n        const vec3 local', '    if (false)\n    {\n        const vec3 local'),
    ]),
    'a31-no-first-hit-flag': ('131', 'the occlusion ray without gl_RayFlagsTerminateOnFirstHitEXT', [
        (T, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, hit', 'gl_RayFlagsOpaqueEXT, 0xFF, hit'),
    ]),
    # Lesson 126: cosine-weighted directions about the normal.
    'a21-uniform-hemisphere': ('126', 'the direction uniform over the hemisphere, not cosine-weighted', [
        (T, 'const float r   = sqrt(u.x);', 'const float r   = sqrt(1.0 - (1.0 - u.x) * (1.0 - u.x));'),
        (T, 'sqrt(1.0 - u.x) * normal;', '(1.0 - u.x) * normal;'),
    ]),
    'a22-about-z': ('126', 'the direction about +z, not turned to stand on the normal', [
        (T, 'const vec3  d   = r * cos(phi) * tangent + r * sin(phi) * other + sqrt(1.0 - u.x) * normal;', 'const vec3  d   = vec3(r * cos(phi), r * sin(phi), sqrt(1.0 - u.x));'),
    ]),
    'a23-r-not-root': ('126', 'r = u.x, not its square root', [
        (T, 'const float r   = sqrt(u.x);', 'const float r   = u.x;'),
    ]),
    # Lesson 115: one bottom level, many instances.
    'a24-transform-transposed': ('115', "each instance's matrix copied row by row", [
        (C, 'std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());', 'std::copy_n(glm::value_ptr(glm::transpose(place)), 16, desc.transform.begin());'),
    ]),
    'a25-scale-then-move-swapped': ('115', 'the building moved first and scaled after', [
        (C, 'glm::translate(one, {b.x, b.height * 0.5f, b.z}) * glm::scale(one, {b.width, b.height, b.depth})', 'glm::scale(one, {b.width, b.height, b.depth}) * glm::translate(one, {b.x, b.height * 0.5f, b.z})'),
    ]),
    'a26-not-lifted': ('115', 'each building moved to (x, 0, z): half of it under the ground', [
        (C, 'glm::translate(one, {b.x, b.height * 0.5f, b.z})', 'glm::translate(one, {b.x, 0.f, b.z})'),
    ]),
    'a27-same-custom-index': ('115', 'every building given custom index 1', [
        (C, '*box_,\n                 ++k))', '*box_,\n                 (++k, 1u)))'),
    ]),
    'a28-instance-id': ('115', 'the surface told by the instance id, its place, not the custom index', [
        (T, 'uint(rayQueryGetIntersectionInstanceCustomIndexEXT(eyeRay, true))', 'uint(rayQueryGetIntersectionInstanceIdEXT(eyeRay, true))'),
    ]),
    # Not mistakes: other hashes, to show that the checks do not read the reference app's own grain.
    'a29-hash-pcg': ('131', 'another hash, PCG, in place of lowbias32 (not a mistake)', [
        (T, '    x ^= x >> 16; x *= 0x7feb352du;\n    x ^= x >> 15; x *= 0x846ca68bu;\n    x ^= x >> 16;\n    return x;', '    uint state = x * 747796405u + 2891336453u;\n    uint word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;\n    return (word >> 22u) ^ word;'),
    ]),
    'a30-hash-multipliers': ('131', 'other multipliers for the pixel and the frame (not a mistake)', [
        (T, ROTATE, 'vec2(Hash(x * 7919u + y * 104729u + f * 15485863u), Hash(x * 49979687u + y * 7727u + f * 611953u))'),
    ]),
    # Lesson 131 in App B: the bent normal, the sum of the directions that got out.
    'b01-bent-is-normal': ('131', 'each open ray adds the normal, not its own direction', [
        (AO, '            sum += d;', '            sum += normal;'),
    ]),
    'b02-blocked-added': ('131', 'every traced direction added to the sum, open or blocked', [
        (AO, '        if (rayQueryGetIntersectionTypeEXT(occlusionRay, true) == gl_RayQueryCommittedIntersectionNoneEXT)\n        {\n            sum += d;\n            open += 1.0;\n        }', '        sum += d;\n        if (rayQueryGetIntersectionTypeEXT(occlusionRay, true) == gl_RayQueryCommittedIntersectionNoneEXT)\n            open += 1.0;'),
    ]),
    'b03-below-surface-traced': ('131', 'a direction below the surface itself traced like any other', [
        (AO, '        if (dot(d, surface) <= 0.0)\n            continue;\n', ''),
    ]),
    'b04-occlusion-tmin-0': ('131', "the occlusion rays' tmin 0", [
        (AO, 'kTmin    = 0.001;', 'kTmin    = 0.0;'),
    ]),
    'b05-radius-100': ('131', 'the occlusion rays 100 long, not 0.8', [
        (AO, 'kRadius  = 0.8;', 'kRadius  = 100.0;'),
    ]),
    'b06-ball-normal-up': ('131', "a ball's normal taken as the floor's, up", [
        (AO, '        surface = normalize(hit - rayQueryGetIntersectionObjectToWorldEXT(eyeRay, true)[3]);', '        surface = vec3(0.0, 1.0, 0.0);'),
    ]),
    'b07-no-rotation': ('131', 'the same sixteen directions at every pixel', [
        (AO, 'const vec2 rotate = vec2(Hash(x * 1973u + y * 9277u), Hash(x * 26699u + y * 3181u)) * 2.3283064365386963e-10;', 'const vec2 rotate = vec2(0.0);'),
    ]),
    'b08-never-walked': ('131', 'no query walked: no rayQueryProceedEXT at all', [
        (AO, '    while (rayQueryProceedEXT(eyeRay)) {}\n', ''),
        (AO, '        while (rayQueryProceedEXT(occlusionRay)) {}\n', ''),
    ]),
    'b09-version-450': ('131', 'ao.comp at #version 450', [
        (AO, '#version 460', '#version 450'),
    ]),
    'b10-texture-implicit': ('131', 'the normal map read with texture(), an implicit level of detail', [
        (AO, 'textureLod(cobbles, hit.xz / kCobble, 0.0)', 'texture(cobbles, hit.xz / kCobble)'),
    ]),
    # Lesson 33: the normal map, decoded and turned by the tangent frame.
    'b11-not-decoded': ('33', 'the map read as it is stored, not times 2 less 1', [
        (AO, 'textureLod(cobbles, hit.xz / kCobble, 0.0).rgb * 2.0 - 1.0;', 'textureLod(cobbles, hit.xz / kCobble, 0.0).rgb;'),
    ]),
    'b12-bitangent-flipped': ('33', 'B taken as cross(N, T), (0, 0, -1): the way v grows reversed', [
        (AO, 'tn.y * vec3(0.0, 0.0, 1.0)', 'tn.y * vec3(0.0, 0.0, -1.0)'),
    ]),
    'b13-tangent-bitangent-swapped': ('33', "the map's x along B and its y along T", [
        (AO, 'tn.x * vec3(1.0, 0.0, 0.0) + tn.y * vec3(0.0, 0.0, 1.0)', 'tn.y * vec3(1.0, 0.0, 0.0) + tn.x * vec3(0.0, 0.0, 1.0)'),
    ]),
    'b14-srgb-map': ('33', 'the normal map made VK_FORMAT_R8G8B8A8_SRGB', [
        (Y, '        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)\n        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT', '        .SetFormat(VK_FORMAT_R8G8B8A8_SRGB)\n        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT'),
    ]),
    'b15-not-normalized': ('33', "the map's normal not made unit length after the turn", [
        (AO, 'normal = normalize(tn.x * vec3(1.0, 0.0, 0.0) + tn.y * vec3(0.0, 0.0, 1.0) + tn.z * surface);', 'normal = tn.x * vec3(1.0, 0.0, 0.0) + tn.y * vec3(0.0, 0.0, 1.0) + tn.z * surface;'),
    ]),
    'b16-map-left-in-transfer-dst': ('33', 'the normal map left in TRANSFER_DST_OPTIMAL after the copy', [
        (Y, '            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,\n                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);\n', ''),
    ]),
    # Lesson 58: the tree in shared memory, a tile a group.
    'b17-no-step-barrier': ('58', 'no barrier() at the end of each step of the tree', [
        (TL, '            part[lane] += part[lane + stride];\n        barrier();', '            part[lane] += part[lane + stride];'),
    ]),
    'b18-no-first-barrier': ('58', 'no barrier() between writing the values and the tree', [
        (TL, '    part[lane] = value;\n    barrier();', '    part[lane] = value;'),
    ]),
    'b19-stride-64': ('58', 'the strides from 64, not 128', [
        (TL, 'stride = 128u;', 'stride = 64u;'),
    ]),
    'b20-edge-returns': ('58', 'an invocation with no pixel inside returns before the barriers', [
        (TL, '    vec4 value = vec4(0.0);\n', '    if (gl_GlobalInvocationID.x * 2u >= push.width || gl_GlobalInvocationID.y * 2u >= push.height)\n        return;\n    vec4 value = vec4(0.0);\n'),
    ]),
    'b21-count-whole-tile': ('58', "a cut tile's openness divided by a whole tile's 1024 pixels", [
        (TL, 'const uint  count  = min(32u, push.width - corner.x) * min(32u, push.height - corner.y);', 'const uint  count  = 1024u;'),
    ]),
    'b22-groups-rounded-down': ('58', "the reduction's groups rounded down", [
        (Y, 'tileGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kTile, kTile, 1u});', 'tileGroups_ = {TargetWidth() / kTile, TargetHeight() / kTile, 1u};'),
    ]),
    'b23-one-pixel-each': ('58', 'each invocation brings one pixel, not its square of four', [
        (TL, 'for (uint i = 0u; i < 4u; ++i)', 'for (uint i = 0u; i < 1u; ++i)'),
    ]),
    'b24-tile-index-swapped': ('58', "the tile's index counted down the columns, not along the rows", [
        (TL, 'tiles.tile[gl_WorkGroupID.y * gl_NumWorkGroups.x + gl_WorkGroupID.x]', 'tiles.tile[gl_WorkGroupID.x * gl_NumWorkGroups.y + gl_WorkGroupID.y]'),
    ]),
    'b25-no-barrier-ao-tiles': ('58', 'no barrier between ao.comp and tiles.comp', [
        (Y, '    run(*ao_, pixelGroups_);        // each pixel\'s bent sum and openness\n    written();\n', '    run(*ao_, pixelGroups_);        // each pixel\'s bent sum and openness\n'),
    ]),
    'b26-no-barrier-tiles-picture': ('58', 'no barrier between tiles.comp and picture.comp', [
        (Y, '    run(*average_, tileGroups_);    // each tile\'s mean\n    written();\n', '    run(*average_, tileGroups_);    // each tile\'s mean\n'),
    ]),
    'b27-hash-pcg': ('131', 'another hash, PCG, in place of lowbias32 (not a mistake)', [
        (AO, '    x ^= x >> 16; x *= 0x7feb352du;\n    x ^= x >> 15; x *= 0x846ca68bu;\n    x ^= x >> 16;\n    return x;', '    uint state = x * 747796405u + 2891336453u;\n    uint word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;\n    return (word >> 22u) ^ word;'),
    ]),
    'b28-instance-id': ('131', 'the floor told from a ball by the instance id, its place, not the custom index', [
        (AO, 'rayQueryGetIntersectionInstanceCustomIndexEXT(eyeRay, true) == int(kFloor)', 'rayQueryGetIntersectionInstanceIdEXT(eyeRay, true) == int(kFloor)'),
    ]),
    'b29-no-occlusion': ('131', 'no occlusion ray traced: every direction above the surface counted open', [
        (AO, '        while (rayQueryProceedEXT(occlusionRay)) {}\n        if (rayQueryGetIntersectionTypeEXT(occlusionRay, true) == gl_RayQueryCommittedIntersectionNoneEXT)\n        {', '        while (rayQueryProceedEXT(occlusionRay)) {}\n        {'),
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
