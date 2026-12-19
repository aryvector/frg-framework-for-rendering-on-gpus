"""Lesson 116: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson116) and a scratch course with
    the reference engine, as run_reference_apps.sh assembles it; a learner's copy of the course has neither.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson116')
APP = W / 'apps' / 'lesson116'
V = [
    ('the reference app, unchanged', [], 1),
    ('the BLAS not refitted', [('main.cpp', '    update(blas, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, updatable);\n', '')], 1),
    ('the TLAS not updated', [('main.cpp', '    update(tlas, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), updatable);\n', '')], 1),
    ('the BLAS built without ALLOW_UPDATE', [('main.cpp', 'const Built blas = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, updatable);', 'const Built blas = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, 0u);'),
                                          ('main.cpp', '    update(blas, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, updatable);', '    update(blas, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, 0u);')], 1),
    ('the TLAS updated before the BLAS refit', [('main.cpp', '    update(blas, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, updatable);\n    update(tlas, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), updatable);', '    update(tlas, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), updatable);\n    update(blas, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, updatable);')], 1),
    ('the primitive index not read', [('shader.comp', '        if (rayQueryGetIntersectionPrimitiveIndexEXT(q, true) == 1) colour *= 0.6;   // the mesh\'s second triangle\n', '')], 1),
    # Added 11 November (job D): what each argument the app cannot do without does when it is left out, and what passes.
    ('the new vertices not written into the vertex buffer', [('main.cpp', '    std::memcpy(vb.MappedData(), vertices, sizeof vertices);\n', '')], 1),
    ('the new records not written into the instance buffer', [('main.cpp', '    std::memcpy(instanceBuffer.MappedData(), records.data(), records.size() * sizeof(records[0]));\n', '')], 1),
    ('the update with flags 0', [('main.cpp', '        info.flags = flags;\n        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;', '        info.flags = 0u;\n        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;')], 1),
    ('the TLAS built without ALLOW_UPDATE', [('main.cpp', 'const Built tlas = build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), updatable);', 'const Built tlas = build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), 0u);'),
                                             ('main.cpp', '    update(tlas, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), updatable);', '    update(tlas, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), 0u);')], 1),
    ("the update's source not set", [('main.cpp', '        info.srcAccelerationStructure = s.handle;\n', '')], 1),
    ('both levels built anew in place, mode BUILD, not updated', [('main.cpp', 'info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;', 'info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;'),
                                                                  ('main.cpp', 'info.scratchData.deviceAddress = scratch(s.updateScratch);', 'info.scratchData.deviceAddress = scratch(VkDeviceSize(1) << 20);')], 1),
    ('the query pool not reset', [('main.cpp', '        vkCmdResetQueryPool(cb, queries, 0u, 1u);\n', '')], 1),
    ('the result read without WAIT_BIT', [('main.cpp', 'VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT', 'VK_QUERY_RESULT_64_BIT')], 1),
    ('the result read as 32 bits', [('main.cpp', 'VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT', 'VK_QUERY_RESULT_WAIT_BIT')], 1),
    ('the compacting copy not recorded', [('main.cpp', '        copyAs(cb, &cp);\n', '        (void)cp;\n')], 1),
    ('cull mask 0x01', [('shader.comp', 'gl_RayFlagsOpaqueEXT, 0xFF,', 'gl_RayFlagsOpaqueEXT, 0x01,')], 1),
    ('the index not limited to 1', [('shader.comp', 'kMaterial[min(rayQueryGetIntersectionInstanceCustomIndexEXT(q, true), 1)]', 'kMaterial[rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)]')], 1),
    ("rays through the pixels' corners", [('shader.comp', '(vec2(p) + 0.5) / 64.0', 'vec2(p) / 64.0')], 1),
    # Added in the fix round (11 November): the records' address 4 bytes off a multiple of 16, with the app's check and without it.
    ("the instances' address 4 bytes on, off the 16", [('main.cpp', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address");', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address") + 4u;')], 1),
    ("the instances' address 4 bytes on, and no check", [('main.cpp', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address");', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address") + 4u;'),
                                                       ('main.cpp', '    if (instancesAt % 16u != 0u) Fail("The instances\' address is not 16-byte aligned");\n', '')], 1),
    ('the original grid instanced, not the compacted copy', [('main.cpp', 'sai.accelerationStructure = small;', 'sai.accelerationStructure = grid.handle;')], 1),
    ('no barrier after the compacting copy', [('main.cpp', '        vkCmdPipelineBarrier2(cb, &di);\n    })) Fail("Compacting failed");', '        (void)di;\n    })) Fail("Compacting failed");')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson116' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '116'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
