#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

C = 'Chain.cpp'; CS = 'Shaders/chain.comp'; P = 'Planet.cpp'; PS = 'Shaders/planet.comp'
STORAGE = ('.AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR |\n'
           '                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)')
SCRATCH = '.AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)'
ONLY_ADDRESS = '.AddUsage(VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)'
INPUT_A = ('    const VkBufferUsageFlags usage =\n        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | '
           'VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;\n    if (auto made = Resources::HostBuffer(Device(), Allocator(), '
           'std::span<const glm::vec3>(points)')
BARRIER = '''            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR |
                                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
'''
CLEANUP_A = '''    for (Structure* s : {&chain_, &link_})
        if (s->handle != VK_NULL_HANDLE)
        {
            Functions().vkDestroyAccelerationStructureKHR(Device().Handle(), s->handle, nullptr);
            s->handle = VK_NULL_HANDLE;
        }
'''
PLACE_A = ('        glm::mat4 place = glm::translate(glm::mat4(1.f), centre) *\n'
           '                          glm::rotate(glm::mat4(1.f), Common::kPi / 2.f - angle, glm::vec3{0.f, 1.f, 0.f});\n')
COPY_A = '        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());'
PROJ_A = 'Common::Perspective(glm::radians(kFovY), aspect, kNear, kFar) * Common::LookAt(eye, glm::vec3{0.f});'
ROUNDED_A = '    const VkDeviceAddress address = RayTracing::AlignUp(*start, 16u);\n'
SHADOW_B = '''            rayQueryEXT shadowRay;
            rayQueryInitializeEXT(shadowRay, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, kShadowRays,
                                  world + 0.002 * normal, 0.0, toLamp / away, away);
            while (rayQueryProceedEXT(shadowRay)) {}
            const bool shadowed =
                rayQueryGetIntersectionTypeEXT(shadowRay, true) != gl_RayQueryCommittedIntersectionNoneEXT;
            colour = base * (kAmbient + (shadowed ? 0.0 : (1.0 - kAmbient) * facing));
'''
LAMP_B = '{&sphere_, glm::translate(one, LampPosition()) * glm::scale(one, glm::vec3{0.15f}), kLampMaterial, kSeenOnly},'
DISPATCH_B = 'groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});'

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: the lesson's own topic, the two levels built by hand and traced.
    'a01-top-level-count-1': ('115', 'the top level built with a count of 1, not the number of links', [
        (C, 'geometry, links_, chain_); !built)', 'geometry, 1u, chain_); !built)')]),
    'a02-no-custom-index': ('115', 'no instance given its custom index: every one is 0', [
        (C, '        desc.customIndex = i;\n', '')]),
    'a03-query-not-walked': ('115', 'the ray query started and never walked: no rayQueryProceedEXT', [
        (CS, '    while (rayQueryProceedEXT(query)) {}\n', '')]),
    'a04-colour-by-instance-id': ('115', "the colour from the instance id, not the custom index", [
        (CS, 'rayQueryGetIntersectionInstanceCustomIndexEXT', 'rayQueryGetIntersectionInstanceIdEXT')]),
    'a05-storage-without-its-usage': ('115', "a structure's buffer made without ACCELERATION_STRUCTURE_STORAGE usage", [
        (C, STORAGE, ONLY_ADDRESS)]),
    'a06-scratch-without-its-usage': ('115', 'the scratch buffer made without STORAGE_BUFFER usage', [
        (C, SCRATCH, ONLY_ADDRESS)]),
    'a07-inputs-without-their-usage': ('115', "the link's vertices and indices made without BUILD_INPUT_READ_ONLY usage", [
        (C, INPUT_A, INPUT_A.replace('VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | ', ''))]),
    'a08-no-acceleration-structure-feature': ('115', 'the device made without the accelerationStructure feature', [
        (C, '                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)\n', '')]),
    'a09-no-ray-query-feature': ('115', 'the device made without the rayQuery feature', [
        (C, '                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)\n', '')]),
    'a10-no-deferred-host-operations': ('115', 'the device made without VK_KHR_deferred_host_operations', [
        (C, '                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)\n', '')]),
    'a11-no-device-addresses': ('115', 'the device made without the bufferDeviceAddress feature', [
        (C, '                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)\n'
            '                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);',
            '                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery);')]),
    'a12-buffers-without-address-usage': ('115', "the link's vertices and indices made without SHADER_DEVICE_ADDRESS usage", [
        (C, INPUT_A, INPUT_A.replace(' | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT', ''))]),
    'a13-top-level-not-in-the-set': ('115', "the top level not written into the shader's set", [
        (C, '        .WriteAccelerationStructure(1, chain_.handle)\n', '')]),
    'a14-no-barrier-after-a-build': ('115', 'no barrier after a build', [(C, BARRIER, '')]),
    'a15-scratch-not-aligned': ('115', "the scratch address used as it is, not rounded up to the device's alignment", [
        (C, 'info.scratchData.deviceAddress = RayTracing::AlignUp(*scratchAddress, alignment);',
            'info.scratchData.deviceAddress = *scratchAddress;')]),
    'a16-structures-never-destroyed': ('115', 'Cleanup destroys neither structure', [(C, CLEANUP_A, '')]),
    'a17-records-at-the-start': ('115', "the instance records at the buffer's own address, not rounded up to a multiple of 16", [
        (C, ROUNDED_A, '    const VkDeviceAddress address = *start;\n')]),
    'a18-records-off-16': ('115', "the instance records 4 bytes after the first multiple of 16: not a multiple of 16", [
        (C, ROUNDED_A, '    const VkDeviceAddress address = RayTracing::AlignUp(*start, 16u) + 4u;\n')]),
    'a19-normal-left-in-own-space': ('115', "the normal worked out in the link's own space and never taken to the world", [
        (CS, 'normalize(mat3(rayQueryGetIntersectionObjectToWorldEXT(query, true)) * (hit - onRing))', 'normalize(hit - onRing)')]),
    'a20-hit-taken-in-the-world': ('115', "the hit's place in the world used as if it were in the link's own space", [
        (CS, 'rayQueryGetIntersectionObjectRayOriginEXT(query, true) +\n'
             '                         t * rayQueryGetIntersectionObjectRayDirectionEXT(query, true)', 'origin + t * direction')]),
    'a21-hit-not-tested': ('115', 'the committed intersection read without testing that there is one', [
        (CS, 'if (rayQueryGetIntersectionTypeEXT(query, true) == gl_RayQueryCommittedIntersectionTriangleEXT)', 'if (true)')]),
    # ---- App A: Lesson 114, the instance's transform.
    'a22-moved-then-turned': ('114', 'the two matrices in the other order: the link moved first, then turned about y', [
        (C, PLACE_A, '        glm::mat4 place = glm::rotate(glm::mat4(1.f), Common::kPi / 2.f - angle, glm::vec3{0.f, 1.f, 0.f}) *\n'
                     '                          glm::translate(glm::mat4(1.f), centre);\n')]),
    'a23-rows-for-columns': ('114', "the matrix given row by row, where AsInstanceDesc's transform is column by column", [
        (C, COPY_A, '        const glm::mat4 rows = glm::transpose(place);\n'
                    '        std::copy_n(glm::value_ptr(rows), 16, desc.transform.begin());')]),
    'a24-every-link-flat': ('114', 'every link given the quarter turn about x, not only the even ones', [
        (C, '        if (i % 2u == 0u)\n            place = place *', '        place = place *')]),
    'a25-turned-the-other-way': ('114', 'the turn about y the other way: the angle less a quarter turn', [
        (C, 'Common::kPi / 2.f - angle, glm::vec3{0.f, 1.f, 0.f}', 'angle - Common::kPi / 2.f, glm::vec3{0.f, 1.f, 0.f}')]),
    'a26-flat-turn-on-the-left': ('114', 'the quarter turn about x multiplied on the left: made last, after the move', [
        (C, 'place = place * glm::rotate(glm::mat4(1.f), Common::kPi / 2.f, glm::vec3{1.f, 0.f, 0.f});',
            'place = glm::rotate(glm::mat4(1.f), Common::kPi / 2.f, glm::vec3{1.f, 0.f, 0.f}) * place;')]),
    'a27-no-bottom-level-address': ('114', "the instance's bottom level never named: its address left at 0", [
        (C, '        desc.blas        = link_.address;\n', '')]),
    # ---- App A: Lesson 24, the camera's view volume and the way from a pixel back to it.
    'a28-opengl-projection': ('24', "glm's own perspective: OpenGL's clip space, y up and depth from -1 to 1", [
        (C, PROJ_A, PROJ_A.replace('Common::Perspective(', 'glm::perspective('))]),
    'a29-y-flipped-again': ('24', 'y flipped in the shader as well as in the projection', [
        (CS, '    const vec2 clip = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0;\n',
             '    vec2 clip = (vec2(pixel) + 0.5) / vec2(size) * 2.0 - 1.0;\n    clip.y = -clip.y;\n')]),
    'a30-near-plane-at-minus-1': ('24', "the ray started at clip depth -1, OpenGL's near plane, not 0", [
        (CS, 'vec4(clip, 0.0, 1.0)', 'vec4(clip, -1.0, 1.0)')]),
    'a31-no-divide-by-w': ('24', 'the two points not divided by their w', [
        (CS, 'near.xyz / near.w', 'near.xyz'), (CS, 'far.xyz / far.w', 'far.xyz')]),
    'a32-matrix-not-inverted': ('24', "the shader given projection x view itself, not its inverse", [
        (C, 'camera.clipToWorld = glm::inverse(worldToClip);', 'camera.clipToWorld = worldToClip;')]),
    'a33-view-times-projection': ('24', 'view x projection, not projection x view', [
        (C, PROJ_A, 'Common::LookAt(eye, glm::vec3{0.f}) * Common::Perspective(glm::radians(kFovY), aspect, kNear, kFar);')]),
    'a34-pixel-corner': ('24', "the ray through the pixel's corner, not its centre", [
        (CS, '(vec2(pixel) + 0.5) / vec2(size)', 'vec2(pixel) / vec2(size)')]),
    'a36-no-link-flat': ('114', 'no link given the quarter turn about x: every link upright', [
        (C, '        if (i % 2u == 0u)\n            place = place * glm::rotate(glm::mat4(1.f), Common::kPi / 2.f, glm::vec3{1.f, 0.f, 0.f});\n', '')]),
    'a35-no-compute-asked': ('115', 'the device asked for without ComputeOperations', [
        (C, '             features.ComputeOperations()\n                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)',
            '             features.RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)')]),
    # ---- App B: the lesson's own topic, two bottom levels, and what the top level adds to each instance.
    'b01-lamp-mask-03': ('115', "the lamp's mask 0x03: it shares bit 0x02 with the rays towards the lamp", [
        (P, LAMP_B, LAMP_B.replace('kSeenOnly', 'kSeenAndShadows'))]),
    'b02-lamp-mask-02': ('115', "the lamp's mask 0x02: no bit shared with the rays from the eye", [
        (P, LAMP_B, LAMP_B.replace('kSeenOnly', 'uint8_t{0x02u}'))]),
    'b03-every-mask-01': ('115', "every instance's mask 0x01: no bit shared with the rays towards the lamp", [
        (P, '        desc.mask        = row.mask;\n', '        desc.mask        = kSeenOnly;\n')]),
    'b04-masks-left-alone': ('115', "no instance given a mask: every one keeps AsInstanceDesc's 0xFF", [
        (P, '        desc.mask        = row.mask;\n', '')]),
    'b05-shadow-rays-cull-ff': ('115', 'the rays towards the lamp with the cull mask 0xFF', [
        (PS, 'const uint kShadowRays = 0x02u;', 'const uint kShadowRays = 0xFFu;')]),
    'b06-eye-rays-cull-ff': ('115', 'the rays from the eye with the cull mask 0xFF', [
        (PS, 'const uint kEyeRays    = 0x01u;', 'const uint kEyeRays    = 0xFFu;')]),
    'b07-no-shadow-ray': ('115', 'no second ray: every point the lamp faces is lit', [
        (PS, '            // Is anything between this point and the lamp? The lamp itself is not for these rays: its mask '
             'says so.\n' + SHADOW_B, '            colour = base * (kAmbient + (1.0 - kAmbient) * facing);\n')]),
    'b08-shadow-ray-not-walked': ('115', 'the second query started and never walked', [
        (PS, '            while (rayQueryProceedEXT(shadowRay)) {}\n', '')]),
    'b09-shadow-ray-from-the-surface': ('115', 'the second ray started on the surface itself, not a little above it', [
        (PS, 'world + 0.002 * normal, 0.0, toLamp / away, away);', 'world, 0.0, toLamp / away, away);')]),
    'b10-top-level-count-3': ('115', 'the top level built with a count of 3: the last record is left out', [
        (P, 'static_cast<uint32_t>(records.size()), scene_);', '3u, scene_);')]),
    'b11-one-bottom-level': ('115', "every instance of the sphere's bottom level, the floor too", [
        (P, '        desc.blas        = row.mesh->address;', '        desc.blas        = sphere_.address;')]),
    'b12-stride-of-a-position': ('115', "the vertex stride 12, a position's size, where a Vertex3D is 32 bytes", [
        (P, 'desc.vertexStride  = sizeof(Common::Vertex3D);', 'desc.vertexStride  = sizeof(glm::vec3);')]),
    'b13-squares-in-the-world': ('115', "the planet's squares counted from the hit's place in the world", [
        (PS, 'const vec3 p = normalize(own);', 'const vec3 p = normalize(world - vec3(0.0, 0.3, 0.0));')]),
    'b14-normal-left-in-own-space': ('115', "the normal left in the instance's own space", [
        (PS, 'normal = normalize(mat3(rayQueryGetIntersectionObjectToWorldEXT(eyeRay, true)) * own);', 'normal = normalize(own);')]),
    'b15-lamp-scaled-after-the-move': ('115', "the lamp's two matrices in the other order: moved, then scaled", [
        (P, LAMP_B, LAMP_B.replace('glm::translate(one, LampPosition()) * glm::scale(one, glm::vec3{0.15f})',
                                   'glm::scale(one, glm::vec3{0.15f}) * glm::translate(one, LampPosition())'))]),
    'b16-light-not-pushed': ('115', "the lamp's position never pushed", [
        (P, '    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Light), &light);\n', ''),
        (P, '    const Light   light{LampPosition(), 0.f};\n', '')]),
    'b25-no-first-hit-flag': ('115', 'the second query without gl_RayFlagsTerminateOnFirstHitEXT', [
        (PS, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, kShadowRays,', 'gl_RayFlagsOpaqueEXT, kShadowRays,')]),
    # ---- App B: Lesson 114, the custom index.
    'b17-custom-index-the-position': ('114', 'each custom index the place of the record in the top level: 0, 1, 2, 3', [
        (P, 'desc.customIndex = row.material;', 'desc.customIndex = static_cast<uint32_t>(records.size());')]),
    'b18-material-by-instance-id': ('114', 'the material from the instance id, not the custom index', [
        (PS, 'rayQueryGetIntersectionInstanceCustomIndexEXT', 'rayQueryGetIntersectionInstanceIdEXT')]),
    'b19-custom-index-too-large': ('114', 'a custom index that needs more than 24 bits: the material with bit 24 set', [
        (P, 'desc.customIndex = row.material;', 'desc.customIndex = row.material | (1u << 24u);')]),
    'b20-index-not-limited': ('114', 'the custom index used as it comes, not limited to the four materials', [
        (PS, 'min(uint(rayQueryGetIntersectionInstanceCustomIndexEXT(eyeRay, true)), 3u)',
             'uint(rayQueryGetIntersectionInstanceCustomIndexEXT(eyeRay, true))')]),
    # ---- App B: Lesson 56, the dispatch.
    'b21-groups-rounded-down': ('56', 'the group count rounded down on x and y: 62 x 37, not 63 x 38', [
        (P, DISPATCH_B, 'groups_ = {TargetWidth() / kGroup, TargetHeight() / kGroup, 1u};')]),
    'b22-local-id': ('56', "the pixel taken from gl_LocalInvocationID, the place in the group", [
        (PS, 'ivec2(gl_GlobalInvocationID.xy)', 'ivec2(gl_LocalInvocationID.xy)')]),
    'b23-no-bounds-check': ('56', 'no test that the pixel is inside the picture', [
        (PS, '    if (pixel.x >= size.x || pixel.y >= size.y)\n        return;\n', '')]),
    'b24-groups-for-16': ('56', 'the group count worked out for groups of 16 x 16, where the shader says 8 x 8', [
        (P, DISPATCH_B, 'groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {16u, 16u, 1u});')]),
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
