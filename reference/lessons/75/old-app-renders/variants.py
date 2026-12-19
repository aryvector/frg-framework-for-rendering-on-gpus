"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson75) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 75: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up)"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson75')
APP = W / 'apps' / 'lesson75'
V = [
    ('the reference app, unchanged', None, None, None),
    ("the shader's Object without its two uints", 'shader.comp', '    uint     unused0;\n    uint     unused1;    // 16 bytes an object, as the app lays them out\n', ''),
    ('each object the address of material i % 4', 'main.cpp', 'first + 16u * ((3u * i) % 4u)', 'first + 16u * (i % 4u)'),
    ('the buffers without SHADER_DEVICE_ADDRESS usage', 'main.cpp', 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;', 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;'),
    ('the allocator without device addresses', 'main.cpp', 'FRG::GpuMemory::AllocatorBuilder().SetDeviceAddresses(true).Build(device)', 'FRG::GpuMemory::AllocatorBuilder().Build(device)'),
    ('the device without shaderInt64', 'main.cpp', '    int64.features.shaderInt64 = VK_TRUE;\n', ''),
    ("Lesson 71's dispatch kept, one group for each column", 'main.cpp', 'FRG::Pipelines::DispatchFor({W, 1, 1}, local);   // one invocation for each column', 'FRG::Pipelines::DispatchFor({W * local.x, 1, 1}, local);'),
    # Added 11 November (job D): each argument the app cannot work without, and what passes here.
    ('groups of 64 in the shader', 'shader.comp', 'layout(local_size_x = 8) in;', 'layout(local_size_x = 64) in;'),
    ('the pipeline without the push constant range', 'main.cpp',
     '\n                             .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(VkDeviceAddress))', ''),
    ('no vkCmdPushConstants', 'main.cpp',
     '        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(tableAddress), &tableAddress);\n', ''),
    ('no Flush', 'main.cpp', '    if (!materials.Flush() || !objects.Flush()) Fail("Flushing the data failed");\n', ''),
    ('buffer_reference_align left out', 'shader.comp',
     ['layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Material',
      'layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Objects'],
     ['layout(buffer_reference, std430) readonly buffer Material', 'layout(buffer_reference, std430) readonly buffer Objects']),
    # Added 11 November (fix round): the features structure without its sType; an address that is not 16-byte aligned,
    # which the app's check stops.
    ('the features structure without its sType', 'main.cpp',
     'static VkPhysicalDeviceFeatures2 int64{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};', 'static VkPhysicalDeviceFeatures2 int64{};'),
    ("the materials' address taken 4 bytes on", 'main.cpp',
     'const VkDeviceAddress first = Take(materials.DeviceAddress(), "Asking the materials\' address");',
     'const VkDeviceAddress first = Take(materials.DeviceAddress(), "Asking the materials\' address") + 4u;'),
]
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep75', APP) if (W / '..' / 'keep75').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep75' / g, APP / g) if (W / '..' / 'keep75' / g).exists() else None
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g:
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '75'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
