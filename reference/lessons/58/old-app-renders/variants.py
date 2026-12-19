"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson58) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 58: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up)
    SCRATCH_COURSE/../keep58/ holds the course's apps/lesson58/README.md and expected.spec, copied into each run.
    Under RunApps' output, a variant whose run logged validation errors lists each one from run.log."""
import re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson58')
APP = W / 'apps' / 'lesson58'
V = [
    ('the reference app, unchanged', None, None, None),
    ('no barrier in the reduction loop', 'shader.comp', '            partial[lx] += partial[lx + stride];\n        barrier();                                               // every invocation, whether it added or not\n', '            partial[lx] += partial[lx + stride];\n'),
    ('reduction: the barrier inside the if', 'shader.comp', '        if (lx < stride)\n            partial[lx] += partial[lx + stride];\n        barrier();                                               // every invocation, whether it added or not\n', '        if (lx < stride)\n        {\n            partial[lx] += partial[lx + stride];\n            barrier();                                           // only the invocations that added\n        }\n'),
    ('prefix: no barrier before its loop', 'shader.comp', '    running[lx] = v;\n    barrier();\n', '    running[lx] = v;\n'),
    ('prefix: no barrier after the read', 'shader.comp', '        barrier();                                               // every read of this round before any write\n', ''),
    ('prefix: no barrier after the write', 'shader.comp', '        running[lx] += left;\n        barrier();                                               // every write before the next round reads\n', '        running[lx] += left;\n'),
    ('the sum at the global index', 'shader.comp', 'imageStore(outImage, ivec2(int(group), 0),', 'imageStore(outImage, ivec2(int(gl_GlobalInvocationID.x), 0),'),
    ('every invocation writes the sum', 'shader.comp', '    if (lx == 0u)\n        imageStore(outImage, ivec2(int(group), 0),', '    imageStore(outImage, ivec2(int(group), 0),'),
    ('every invocation writes the sum at its global column', 'shader.comp', '    if (lx == 0u)\n        imageStore(outImage, ivec2(int(group), 0),', '    imageStore(outImage, ivec2(int(gl_GlobalInvocationID.x), 0),'),
    ('the values without the group', 'shader.comp', 'const uint v = Value(lx, group);', 'const uint v = Value(lx, 0u);'),
    ('no TRANSFER_DST usage', 'main.cpp', ' | VK_IMAGE_USAGE_TRANSFER_DST_BIT)', ')'),
    ('no clear', 'main.cpp', '        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);\n', ''),
    ('subgroupAdd for the sum', 'shader.comp', ['#version 450\n', '    if (lx == 0u)\n        imageStore(outImage, ivec2(int(group), 0),'],
     ['#version 450\n#extension GL_KHR_shader_subgroup_arithmetic : require\n', '    if (subgroupAdd(1u) == 0u) partial[0] = 0u;   // a subgroup operation, as an answer using subgroupAdd would have\n    if (lx == 0u)\n        imageStore(outImage, ivec2(int(group), 0),']),
    # Added 11 November (job D): the rules of Step 8 that were not measured.
    ('the groups counted for 256 x 2, not 256 x 1', 'main.cpp', 'FRG::Pipelines::DispatchFor({W, 1, 1}, local)', 'FRG::Pipelines::DispatchFor({W, H, 1}, local)'),
    ('the clear in GENERAL, one transition before it', 'main.cpp',
     ['VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);', 'vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,', '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);\n'],
     ['VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);', 'vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_GENERAL,', '']),
    ('no transition from TRANSFER_DST_OPTIMAL to GENERAL', 'main.cpp', '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);\n', ''),
    ('no transition before the clear', 'main.cpp', '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);\n', ''),
    # Added 11 November (fix round): the clear in GENERAL with a barrier after it, a GENERAL to GENERAL transition.
    ('the clear in GENERAL, a GENERAL to GENERAL barrier after it', 'main.cpp',
     ['VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);', 'vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,', 'VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);'],
     ['VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);', 'vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_GENERAL,', 'VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);']),
    # Added 11 November (fix round): the clear is to red now; the clear to 0 of before.
    ('the clear to 0, not red', 'main.cpp', 'const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};', 'const VkClearColorValue red{};'),
]
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep58', APP) if (W / '..' / 'keep58').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep58' / g, APP / g) if (W / '..' / 'keep58' / g).exists() else None
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g:
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '58'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
    # Every validation error of the run, one line each: RunApps names each VUID once, however often the layer reported it.
    log = APP / 'build' / 'run.log'
    errs = [l for l in log.read_text().splitlines() if 'Validation Error' in l] if log.exists() else []
    if errs: print(f'  in apps/lesson58/build/run.log, {len(errs)} validation errors:')
    for l in errs:
        vuid = re.search(r'\[ (VUID-[^ ]+|UNASSIGNED-[^ ]+) \]', l)
        field = re.search(r'pImageMemoryBarriers\[\d+\]\.(oldLayout|newLayout) \(VK_IMAGE_LAYOUT_([A-Z_]+)\)', l)
        print('    ' + (vuid.group(1) if vuid else '?') + (f', its {field.group(1)} {field.group(2)}' if field else ''))
