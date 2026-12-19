"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson62) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 62: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up)"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson62')
APP = W / 'apps' / 'lesson62'
V = [
    ('the reference app, unchanged', None, None, None),
    ('one subgroup\'s sum taken for the group\'s', 'shader.comp', '        for (uint k = 0u; k < gl_NumSubgroups; ++k)\n            all += totals[k];\n', '        all = sum;\n'),
    ('the subgroups counted as if 32 wide', 'shader.comp', '        for (uint k = 0u; k < gl_NumSubgroups; ++k)\n            all += totals[k];\n', '        for (uint k = 0u; k < 64u / 32u; ++k)\n            all += totals[k];\n'),
    ('the size written in as 8', 'shader.comp', ['    const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;', '        for (uint k = 0u; k < gl_NumSubgroups; ++k)\n'],
     ['    const uint place = gl_SubgroupID * 8u + gl_SubgroupInvocationID;', '        for (uint k = 0u; k < 64u / 8u; ++k)\n']),
    ('no barrier', 'shader.comp', '    barrier();                                                   // every subgroup', '    //                                                           every subgroup'),
    ('the place from gl_LocalInvocationID', 'shader.comp', '    const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;', '    const uint place = gl_LocalInvocationID.x;'),
    ('the running totals without the subgroups before', 'shader.comp', '    imageStore(outImage, ivec2(int(group * 64u + place), 1), vec4(vec3(float(before + upTo) / 255.0), 1.0));', '    imageStore(outImage, ivec2(int(group * 64u + place), 1), vec4(vec3(float(upTo) / 255.0), 1.0));'),
    ('every invocation writes its subgroup\'s total', 'shader.comp', '    if (subgroupElect())\n        totals[gl_SubgroupID] = sum;', '    totals[gl_SubgroupID] = sum;'),
    ('the barrier inside the if', 'shader.comp', '    if (subgroupElect())\n        totals[gl_SubgroupID] = sum;                             // one invocation of each subgroup\n    barrier();',
     '    if (subgroupElect())\n    {\n        totals[gl_SubgroupID] = sum;                             // one invocation of each subgroup\n        barrier();\n    }'),
    # Added 11 November (job D): two rules of Step 9 that were not measured.
    ('no extension line', 'shader.comp', '#extension GL_KHR_shader_subgroup_arithmetic : require\n', ''),
    ('the totals array of 8', 'shader.comp', 'shared uint totals[64];', 'shared uint totals[8];'),
    # Added 11 November (fix round): the same two on subgroups 4 wide, llvmpipe asked for 128-bit vectors (renders/width4.out).
    ('the reference app, subgroups 4 wide', None, None, None),
    ('the totals array of 8, subgroups 4 wide', 'shader.comp', 'shared uint totals[64];', 'shared uint totals[8];'),
    ('the subgroup size written at (0, 0), subgroups 4 wide', 'shader.comp', 'vec4(vec3(float(all) / 255.0), 1.0)', 'vec4(vec3(float(gl_SubgroupSize) / 255.0), 1.0)'),
    ('the subgroup size written at (0, 0), as the course runs it', 'shader.comp', 'vec4(vec3(float(all) / 255.0), 1.0)', 'vec4(vec3(float(gl_SubgroupSize) / 255.0), 1.0)'),
    # Added 11 November (fix round): the clear is to red now (Lesson 58's app); without it, and to 0 as before.
    ('no clear', 'main.cpp', '        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);\n', ''),
    ('the clear to 0, not red', 'main.cpp', 'const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};', 'const VkClearColorValue red{};'),
]
# Mesa's shader cache ignores LP_NATIVE_VECTOR_WIDTH: every run here has the cache off, so that no run reuses a shader
# compiled for another width, and the probe runs write gl_SubgroupSize to show the width each setting gives.
ENV = {n: {'LP_NATIVE_VECTOR_WIDTH': '128'} for n in ('the reference app, subgroups 4 wide', 'the totals array of 8, subgroups 4 wide',
                                                    'the subgroup size written at (0, 0), subgroups 4 wide')}
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep62', APP) if (W / '..' / 'keep62').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep62' / g, APP / g) if (W / '..' / 'keep62' / g).exists() else None
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g:
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '62'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin', 'MESA_SHADER_CACHE_DISABLE': 'true', **ENV.get(name, {})})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
