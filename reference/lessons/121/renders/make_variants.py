#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py            (every patch, written afresh)
    python3 make_variants.py NAME...    (only those)

Each patch starts with two lines git apply ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

A = 'Leaves.cpp'; AH = 'Shaders/leaf.rahit'; AC = 'Shaders/leaf.rchit'; ACAM = 'Shaders/camera.rgen'
B = 'Ball.cpp'; BC = 'Shaders/surface.rchit'; BSH = 'Shaders/shadow.rmiss'
UV = 'CornerUv(0u) * (1.0 - bary.x - bary.y) + CornerUv(1u) * bary.x + CornerUv(2u) * bary.y'
UV_WRONG = 'CornerUv(0u) * bary.x + CornerUv(1u) * bary.y + CornerUv(2u) * (1.0 - bary.x - bary.y)'
LOD = 'textureLod(leaf, uv, level)'
LEVEL = 'const float level = log2(gl_HitTEXT * pixel * kTexelsPerUnit);'
AT8 = 'const uint at = indices[3u * uint(gl_PrimitiveID) + corner] * 8u;'
UVREAD = 'return vec2(vertices[at + 6u], vertices[at + 7u]);'
HITS = 'const VkShaderStageFlags hits = VK_SHADER_STAGE_ANY_HIT_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;'
USAGE = 'VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;'
FLIP = """    if (dot(B, V) < 0.0)
        B = -B;   // the frame's handedness: B points the way v grows
"""
SHADOW_RAY = '0xFF, 0, 1, 1, point, 0.001, kSunDirection, 1000.0, 1);'
FLAGS = 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT'
BFETCH = """    return Corner(vec3(vertices[at], vertices[at + 1u], vertices[at + 2u]),
                  vec3(vertices[at + 3u], vertices[at + 4u], vertices[at + 5u]), vec2(vertices[at + 6u], vertices[at + 7u]));"""
BFETCH_STRUCT = """    return Corner(vec3(vertices[at], vertices[at + 1u], vertices[at + 2u]),
                  vec3(vertices[at + 4u], vertices[at + 5u], vertices[at + 6u]), vec2(vertices[at + 8u], vertices[at + 9u]));"""
TO_RO = """            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
"""
MISS_GROUPS = """    rt.AddGeneralGroup(sky);           // group 1, kSkyGroup: miss index 0
    rt.AddGeneralGroup(shadow);        // group 2, kShadowGroup: miss index 1
"""
TLAS_BINDING = """                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
                                    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)"""
BLEND = 'const vec3   n  = normalize(c0.normal * w.x + c1.normal * w.y + c2.normal * w.z);'
COPY = 'static_cast<uint32_t>(regions.size()), regions.data());'

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A, this lesson: the any hit, the hit group, what is not opaque.
    'a01-terminate-in-place-of-ignore': ('121', 'terminateRayEXT in place of ignoreIntersectionEXT', [
        (AH, '        ignoreIntersectionEXT;', '        terminateRayEXT;')]),
    'a02-ignore-written-as-a-call': ('121', 'ignoreIntersectionEXT written as a call, with brackets', [
        (AH, '        ignoreIntersectionEXT;', '        ignoreIntersectionEXT();')]),
    'a03-card-left-opaque': ('121', "the card's bottom level left opaque, the engine's default", [
        (A, '    desc.opaque        = false;   // every candidate goes to the any-hit shader\n', '')]),
    'a04-camera-ray-opaque': ('121', "the camera's ray traced with gl_RayFlagsOpaqueEXT", [
        (ACAM, 'traceRayEXT(scene, gl_RayFlagsNoneEXT,', 'traceRayEXT(scene, gl_RayFlagsOpaqueEXT,')]),
    'a05-hit-group-without-any-hit': ('121', 'the hit group of the closest hit alone', [
        (A, 'rt.AddTriangleHitGroup(colour, cut);', 'rt.AddTriangleHitGroup(colour);')]),
    'a06-hit-group-the-other-way-round': ('121', 'the hit group given the any hit first and the closest hit second', [
        (A, 'rt.AddTriangleHitGroup(colour, cut);', 'rt.AddTriangleHitGroup(cut, colour);')]),
    'a07-alpha-test-the-other-way': ('121', 'the candidate ignored where the alpha is 0.5 or more', [
        (AH, 'if (textureLod(leaf, uv, level).a < 0.5)', 'if (textureLod(leaf, uv, level).a >= 0.5)')]),
    'a08-weights-on-the-wrong-corners': ('121', 'the weights given to corners 0, 1, 2 as bary.x, bary.y and the rest, in both hit shaders', [
        (AH, UV, UV_WRONG), (AC, UV, UV_WRONG)]),
    'a09-closest-hit-weights-wrong': ('121', 'the weights on the wrong corners in the closest hit only', [
        (AC, UV, UV_WRONG)]),
    'a10-vertex-read-as-a-struct': ('121', 'the vertex read as a std430 struct of vec3, vec3, vec2: 12 floats a vertex, the uv at 8 and 9', [
        (AH, AT8, AT8.replace('* 8u;', '* 12u;')), (AH, UVREAD, UVREAD.replace('6u', '8u').replace('7u', '9u')),
        (AC, AT8, AT8.replace('* 8u;', '* 12u;')), (AC, UVREAD, UVREAD.replace('6u', '8u').replace('7u', '9u'))]),
    'a11-buffers-without-storage-usage': ('121', "the card's two buffers without storage-buffer usage", [
        (A, USAGE, 'VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;')]),
    'a12-set-without-any-hit-stage': ('121', "the set's bindings 2 to 4 for the closest-hit stage only", [
        (A, HITS, 'const VkShaderStageFlags hits = VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;')]),
    'a24-turns-the-other-way-round': ('121', 'each card turned about the vertical first, then about its own normal', [
        (A, '''        const glm::mat4 place = glm::translate(one, {l.x, l.y, l.z}) *
                                glm::rotate(one, glm::radians(l.tilt), glm::vec3{0.f, 1.f, 0.f}) *
                                glm::rotate(one, glm::radians(l.spin), glm::vec3{0.f, 0.f, 1.f}) *''', '''        const glm::mat4 place = glm::translate(one, {l.x, l.y, l.z}) *
                                glm::rotate(one, glm::radians(l.spin), glm::vec3{0.f, 0.f, 1.f}) *
                                glm::rotate(one, glm::radians(l.tilt), glm::vec3{0.f, 1.f, 0.f}) *''')]),
    # ---- App A, Lessons 28, 31 and 26: the sampled texture (the filter; the descriptor's layout; the image's layout and usage).
    'a13-nearest-filter': ('28', "the sampler's filter nearest", [
        (A, '.SetFilter(Resources::Filter::Linear)', '.SetFilter(Resources::Filter::Nearest)')]),
    'a14-descriptor-says-general': ('31', "the leaf's descriptor written with the layout GENERAL; the image is in SHADER_READ_ONLY_OPTIMAL", [
        (A, '.WriteImage(2, leaf_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)',
            '.WriteImage(2, leaf_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_GENERAL)')]),
    'a15-leaf-left-transfer-dst': ('26', 'the leaf left in TRANSFER_DST_OPTIMAL after its copy', [(A, TO_RO, '')]),
    'a16-leaf-without-sampled-usage': ('26', "the leaf's image without sampled usage", [
        (A, '.AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)', '.AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT)')]),
    # ---- App A, Lesson 29: the mip chain and the level.
    'a17-level-0-always': ('29', 'both hit shaders read level 0 always', [
        (AH, LOD, 'textureLod(leaf, uv, 0.0)'), (AC, LOD, 'textureLod(leaf, uv, 0.0)')]),
    'a18-level-without-log2': ('29', 'the level the texels a pixel itself, without log2, in both hit shaders', [
        (AH, LEVEL, 'const float level = gl_HitTEXT * pixel * kTexelsPerUnit;'),
        (AC, LEVEL, 'const float level = gl_HitTEXT * pixel * kTexelsPerUnit;')]),
    'a19-level-without-the-pixel': ('29', "the level from the distance and the texels per unit, without the pixel's angle, in both hit shaders", [
        (AH, LEVEL, 'const float level = log2(gl_HitTEXT * kTexelsPerUnit);'),
        (AC, LEVEL, 'const float level = log2(gl_HitTEXT * kTexelsPerUnit);')]),
    'a20-only-level-0-copied': ('29', 'only level 0 copied: the image has 8 levels, and 7 are never written', [
        (A, COPY, '1u, regions.data());')]),
    'a21-one-level-image': ('29', 'the image made with one level, and only level 0 copied', [
        (A, '.SetMipLevels(kLevels)', '.SetMipLevels(1u)'), (A, COPY, '1u, regions.data());')]),
    'a22-nearest-level': ('29', 'the sampler takes the nearest level, not a blend of two', [
        (A, '.SetMipmapMode(Resources::MipmapMode::Linear)', '.SetMipmapMode(Resources::MipmapMode::Nearest)')]),
    'a23-any-hit-at-level-0': ('29', 'the any hit reads the alpha at level 0; the closest hit at the level worked out', [
        (AH, LOD, 'textureLod(leaf, uv, 0.0)')]),
    # ---- App B, this lesson: the normal from the barycentric weights.
    'b01-flat-normal': ('121', "the triangle's own normal, the cross product of its edges, in place of the corners' blended", [
        (BC, BLEND, 'const vec3   n  = normalize(cross(c1.position - c0.position, c2.position - c0.position));')]),
    'b02-weights-on-the-wrong-corners': ('121', 'the weights given to corners 0, 1, 2 as bary.x, bary.y and the rest', [
        (BC, 'const vec3   w  = vec3(1.0 - bary.x - bary.y, bary.x, bary.y);', 'const vec3   w  = vec3(bary.x, bary.y, 1.0 - bary.x - bary.y);')]),
    'b03-normal-in-object-space': ('121', "the normal and the edges left in the ball's own space", [
        (BC, 'const mat3 toWorld = mat3(gl_ObjectToWorldEXT);', 'const mat3 toWorld = mat3(1.0);')]),
    'b04-instance-in-place-of-primitive': ('121', 'gl_InstanceID in place of gl_PrimitiveID', [
        (BC, 'indices[3u * uint(gl_PrimitiveID) + corner]', 'indices[3u * uint(gl_InstanceID) + corner]')]),
    'b05-vertex-read-as-a-struct': ('121', 'the vertex read as a std430 struct of vec3, vec3, vec2: 12 floats a vertex', [
        (BC, 'const uint at = indices[3u * uint(gl_PrimitiveID) + corner] * 8u;', 'const uint at = indices[3u * uint(gl_PrimitiveID) + corner] * 12u;'),
        (BC, BFETCH, BFETCH_STRUCT)]),
    'b06-blend-not-normalised': ('121', 'the blended normal not made of length 1', [
        (BC, BLEND, 'const vec3   n  = c0.normal * w.x + c1.normal * w.y + c2.normal * w.z;'),
        (BC, 'const vec3 N = normalize(toWorld * n);', 'const vec3 N = toWorld * n;')]),
    'b07-buffers-without-storage-usage': ('121', "the ball's two buffers without storage-buffer usage", [
        (B, USAGE, 'VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;')]),
    'b22-ball-turns-the-other-way-round': ('121', 'the ball turned about y first, then about x', [
        (B, '''    const glm::mat4 ball = glm::translate(one, {0.f, 1.f, -4.5f}) *
                           glm::rotate(one, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f}) *
                           glm::rotate(one, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f});''', '''    const glm::mat4 ball = glm::translate(one, {0.f, 1.f, -4.5f}) *
                           glm::rotate(one, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f}) *
                           glm::rotate(one, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f});''')]),
    'b24-custom-indices-swapped': ('121', 'the custom indices the other way round: 1 for the ball, 0 for the green', [
        (B, 'add(ball, kBall, *ball_)', 'add(ball, kGreen, *ball_)'),
        (B, 'add(glm::scale(one, glm::vec3{200.f}), kGreen, *green_)', 'add(glm::scale(one, glm::vec3{200.f}), kBall, *green_)')]),
    'b25-ball-buffers-for-raygen-stage': ('121', "the set's bindings 2 and 3, the ball's buffers, for the ray generation stage only", [
        (B, '.AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)',
            '.AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR)'),
        (B, '.AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)',
            '.AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR)')]),
    # ---- App B, Lesson 33: the tangent frame.
    'b23-b-without-cross': ('33', 'B = dP/dv made of length 1, with no cross product', [
        (BC, 'vec3       B = cross(N, T);', 'vec3       B = normalize(V);'), (BC, FLIP, '')]),
    'b08-no-handedness': ('33', 'B = cross(N, T), never turned round', [(BC, FLIP, '')]),
    'b09-handedness-assumed-minus': ('33', 'B = -cross(N, T), never tested', [
        (BC, 'vec3       B = cross(N, T);', 'vec3       B = -cross(N, T);'), (BC, FLIP, '')]),
    'b10-map-used-as-world': ('33', "the map's normal used as the world's, without the frame", [
        (BC, 'const vec3 shading = normalize(T * m.x + B * m.y + N * m.z);', 'const vec3 shading = m;')]),
    'b11-u-and-v-swapped': ('33', 'T from dP/dv and the handedness from dP/du: u and v the other way round', [
        (BC, 'const vec3 U = toWorld * dPdu, V = toWorld * dPdv;', 'const vec3 U = toWorld * dPdv, V = toWorld * dPdu;')]),
    'b12-no-gram-schmidt': ('33', 'T = dP/du made of length 1, not made square to N', [
        (BC, 'const vec3 T = normalize(U - N * dot(N, U));', 'const vec3 T = normalize(U);')]),
    'b13-map-y-flipped': ('33', "the map's y the other way: the dimple's normal tilted along -B", [
        (BC, 'return normalize(vec3(-d * kDimpleSlope, 1.0));', 'return normalize(vec3(-d.x * kDimpleSlope, d.y * kDimpleSlope, 1.0));')]),
    # ---- App B, Lesson 120: the closest hit's shadow ray, and its miss shader.
    'b14-shadow-ray-miss-index-0': ('120', "the shadow ray sent to miss index 0, the sky's", [
        (BC, SHADOW_RAY, SHADOW_RAY.replace('0xFF, 0, 1, 1, point', '0xFF, 0, 1, 0, point'))]),
    'b15-payload-not-set-before': ('120', 'sunSeen not set to 0 before the shadow ray', [(BC, '        sunSeen = 0.0;\n', '')]),
    'b16-shadow-miss-writes-nothing': ('120', 'the shadow miss shader leaves its payload alone', [(BSH, '    sunSeen = 1.0;\n', '')]),
    'b17-no-skip-closest-hit': ('120', 'the shadow ray without gl_RayFlagsSkipClosestHitShaderEXT', [
        (BC, FLAGS, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT')]),
    'b18-recursion-depth-1': ('120', "recursion depth 1, the camera's ray only", [
        (B, 'return rt.SetMaxRecursionDepth(2u)', 'return rt.SetMaxRecursionDepth(1u)')]),
    'b19-miss-groups-swapped': ('120', "the shadow miss's group added before the sky's, the table as it is", [
        (B, MISS_GROUPS, '    rt.AddGeneralGroup(shadow);\n    rt.AddGeneralGroup(sky);\n')]),
    'b20-scene-not-for-closest-hit': ('120', "the top level's binding for the ray generation stage only", [
        (B, TLAS_BINDING, '                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)')]),
    'b21-miss-region-one-record': ('120', "the miss region's size one record, not two", [
        (B, 'missRegion_   = {start + missAt, stride, kMissRecords * stride};', 'missRegion_   = {start + missAt, stride, stride};')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    only = sys.argv[1:]   # names given: write only those, and leave the others as they are
    if not only:
        for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        if only and name not in only: continue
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
    print(f'{len(only) if only else len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
