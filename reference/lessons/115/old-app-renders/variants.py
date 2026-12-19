"""Lesson 115: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson115) and a scratch course with
    the reference engine, as run_reference_apps.sh assembles it; a learner's copy of the course has neither.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson115')
APP = W / 'apps' / 'lesson115'
V = [
    ('the reference app, unchanged', [], 1),
    ('material by instance id', [('shader.comp', 'rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)', 'rayQueryGetIntersectionInstanceIdEXT(q, true)')], 1),
    ('cull mask 0xFF', [('shader.comp', 'gl_RayFlagsOpaqueEXT, 0x01,', 'gl_RayFlagsOpaqueEXT, 0xFF,')], 1),
    ("the glass's mask 0x03", [('main.cpp', '{{glass, TurnAndMove(0.f, 0.f, 0.f), 3u, 0x02u}', '{{glass, TurnAndMove(0.f, 0.f, 0.f), 3u, 0x03u}')], 1),
    ('custom index the TLAS position', [('main.cpp', '        id.customIndex = r.custom;', '        id.customIndex = uint32_t(&r - rows);')], 1),
    # Added 11 November (job D): what each argument the app cannot do without does when it is left out, and what passes.
    ("Lesson 112's red clear kept, with transfer-destination usage", [
        ('main.cpp', '.AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)', '.AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)'),
        ('main.cpp', '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n',
         '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);\n'
         '        const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};\n'
         '        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};\n'
         '        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);\n'
         '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);\n')], 1),
    ('the accelerationStructure feature off', [('main.cpp', 'asFeatures.accelerationStructure = VK_TRUE;', 'asFeatures.accelerationStructure = VK_FALSE;')], 1),
    ('the rayQuery feature off', [('main.cpp', 'rqFeatures.rayQuery = VK_TRUE;', 'rqFeatures.rayQuery = VK_FALSE;')], 1),
    ('the device without buffer device addresses', [('main.cpp', '.SetBufferDeviceAddress(true)', '')], 1),
    ('the allocator without device addresses', [('main.cpp', 'AllocatorBuilder().SetDeviceAddresses(true)', 'AllocatorBuilder()')], 1),
    ('without VK_KHR_deferred_host_operations', [('main.cpp', '.AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)', '')], 1),
    ('the device without SetComputeRequired', [('main.cpp', '.SetComputeRequired(true)', '')], 1),
    ("the pool at its default queue family", [('main.cpp', 'pd.queueFamily = device.GraphicsQueue().FamilyIndex();', '')], 1),
    ('the buffers without SHADER_DEVICE_ADDRESS usage', [('main.cpp', 'AddUsage(usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)', 'AddUsage(usage)')], 1),
    ("the structures' buffer without ACCELERATION_STRUCTURE_STORAGE usage", [('main.cpp', 'buffer(sizes.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr)', 'buffer(sizes.accelerationStructureSize, 0u, nullptr)')], 1),
    ('the scratch without STORAGE_BUFFER usage', [('main.cpp', 'buffer(sizes.buildScratchSize + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr)', 'buffer(sizes.buildScratchSize + align, 0u, nullptr)')], 1),
    ('the vertex and index buffers without BUILD_INPUT_READ_ONLY usage', [('main.cpp', 'const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;', 'const VkBufferUsageFlags input = 0u;')], 1),
    ('the instance buffer without BUILD_INPUT_READ_ONLY usage', [('main.cpp', 'VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR,\n                                         instances.data());', '0u,\n                                         instances.data());')], 1),
    ('the scratch address not aligned up', [('main.cpp', 'info.scratchData.deviceAddress = FRG::RayTracing::AlignUp(Take(scratch.DeviceAddress(), "Reading the scratch\'s address"), align);', 'info.scratchData.deviceAddress = Take(scratch.DeviceAddress(), "Reading the scratch\'s address");')], 1),
    ('no barrier after a build', [('main.cpp', 'vkCmdPipelineBarrier2(cb, &di);', '(void)di;')], 1),
    ('the descriptor allocator without an acceleration structure', [('main.cpp', '.SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)', '')], 1),
    ('the top level not written to the set', [('main.cpp', '.WriteAccelerationStructure(1, scene)', '')], 1),
    ('the turn the other way: the matrix transposed', [('main.cpp', 'return {c, s, 0.f, 0.f, -s, c, 0.f, 0.f,', 'return {c, -s, 0.f, 0.f, s, c, 0.f, 0.f,')], 1),
    ('the shader at #version 450', [('shader.comp', '#version 460', '#version 450')], 1),
    ('the shader without GL_EXT_ray_query', [('shader.comp', '#extension GL_EXT_ray_query : require\n', '')], 1),
    ("rays through the pixels' corners", [('shader.comp', '(vec2(p) + 0.5) / 64.0', 'vec2(p) / 64.0')], 1),
    ('y not flipped', [('shader.comp', 'vec3(xy.x, -xy.y, 1.0)', 'vec3(xy.x, xy.y, 1.0)')], 1),
    ('ray flags gl_RayFlagsNoneEXT', [('shader.comp', 'gl_RayFlagsOpaqueEXT, 0x01,', 'gl_RayFlagsNoneEXT, 0x01,')], 1),
    ('one rayQueryProceedEXT, no loop', [('shader.comp', 'while (rayQueryProceedEXT(q)) {}', 'rayQueryProceedEXT(q);')], 1),
    ('no rayQueryProceedEXT at all', [('shader.comp', 'while (rayQueryProceedEXT(q)) {}', '')], 1),
    ('the committed type not tested', [('shader.comp', 'if (rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionTriangleEXT)', 'if (true)')], 1),
    ('the index not limited to 3', [('shader.comp', 'kMaterial[min(rayQueryGetIntersectionInstanceCustomIndexEXT(q, true), 3)]', 'kMaterial[rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)]')], 1),
    ('no bounds check', [('shader.comp', '    if (p.x >= 64 || p.y >= 64) return;\n', '')], 1),
    ('a function called by its name, not loaded', [('main.cpp', 'getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sizes);', 'vkGetAccelerationStructureBuildSizesKHR(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sizes);')], 1),
    # Added in the fix round (11 November): the records' address 4 bytes off a multiple of 16, with the app's check and without it.
    ("the instances' address 4 bytes on, off the 16", [('main.cpp', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address");', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address") + 4u;')], 1),
    ("the instances' address 4 bytes on, and no check", [('main.cpp', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address");', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address") + 4u;'),
                                                       ('main.cpp', '    if (instancesAt % 16u != 0u) Fail("The instances\' address is not 16-byte aligned");\n', '')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson115' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '115'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
