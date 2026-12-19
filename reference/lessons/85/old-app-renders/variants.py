"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson85) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 85: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    Every file of the app, the two draw shaders among them, comes from the reference app (job D, 11 November: the learner
    writes shader.vert and shader.frag, so the course no longer ships them); README.md and expected.spec from the course.
    A variant may carry a fifth item, environment variables for its run (LP_NATIVE_VECTOR_WIDTH=128: llvmpipe's subgroups of 4). Every run has MESA_SHADER_CACHE_DISABLE=true: Mesa's shader cache ignores the vector
    width, so a cached shader of the other width would come back (measured 11 November).
    python3 variants.py SCRATCH_COURSE COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up;
    COURSE: where the README and expected.spec are taken from)"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson85')
APP = W / 'apps' / 'lesson85'
FILL = '            vkCmdFillBuffer(cb, count.Handle(), 0, sizeof(uint32_t), 0u);\n'
DISPATCH = '            vkCmdDispatch(cb, groups.x, groups.y, groups.z);\n'
FILL_BARRIER = '''            Barrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
'''
FRAME_BARRIER = '''            if (frame > 0u)   // the frame before has finished with the commands and the count before this one starts
                Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
'''
COUNT_BARRIER = '''        Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT);
'''
IMAGE_COPY = '        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);\n'
COUNT_COPY = '''        const VkBufferCopy countCopy{0, 0, sizeof(uint32_t)};
        vkCmdCopyBuffer(cb, count.Handle(), readback.Handle(), 1, &countCopy);
'''
USAGE = '.AddUsage(shared | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT)'
CPU_DRAW = '''            for (uint32_t i = 0; i < kObjects; ++i) {   // culled on the CPU, each kept object drawn by its own call
            const float cx = -0.875f + 0.25f * float(i % 8u), cy = -0.875f + 0.25f * float(i / 8u);
            const float nx = std::clamp(cx, -0.5f, 0.5f), ny = std::clamp(cy, -0.5f, 0.5f);
            if (std::hypot(cx - nx, cy - ny) <= 0.15f) vkCmdDraw(cb, 3u, 1u, 0u, i);
        }
'''
INDIRECT_DRAW = '        vkCmdDrawIndirectCount(cb, commands.Handle(), 0, count.Handle(), 0, kObjects, stride);   // as many as the shader kept\n'
CPU_INC = ('#include <cstdlib>\n', '#include <cstdlib>\n#include <algorithm>\n#include <cmath>\n')
DRAW_BARRIER = '''        Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,
                VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
'''
V = [
    ('the reference app, unchanged', None, None, None),
    ('the slot from the object, no atomicAdd', 'shader.comp', 'const uint slot = atomicAdd(drawCount, 1u);', 'const uint slot = i;'),
    ('the centre tested, not the circle', 'shader.comp', 'if (distance(c, nearest) > kRadius) return;', 'if (distance(c, nearest) > 0.0) return;'),
    ('the centre tested against the region grown by the radius', 'shader.comp', 'if (distance(c, nearest) > kRadius) return;',
     'if (any(lessThan(c, kRegionMin - kRadius)) || any(greaterThan(c, kRegionMax + kRadius))) return;'),
    ('nothing culled', 'shader.comp', 'if (distance(c, nearest) > kRadius) return;', ''),
    ('clamped against the minimum only', 'shader.comp', 'clamp(c, kRegionMin, kRegionMax)', 'max(c, kRegionMin)'),
    ('x tested only', 'shader.comp', 'if (distance(c, nearest) > kRadius) return;', 'if (abs(c.x - nearest.x) > kRadius) return;'),
    ('firstInstance the slot', 'shader.comp', 'cmds[slot] = DrawCommand(3u, 1u, 0u, i);', 'cmds[slot] = DrawCommand(3u, 1u, 0u, slot);'),
    ('no barrier from the shader to the draw', 'main.cpp', DRAW_BARRIER, ''),
    ('no barrier from the fill to the shader', 'main.cpp', FILL_BARRIER, ''),
    ('that barrier from CLEAR, not ALL_TRANSFER', 'main.cpp', 'Barrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,', 'Barrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT,'),
    ('the fill after the dispatch', 'main.cpp', [FILL, DISPATCH], ['', DISPATCH + FILL]),
    ('no fill, and no barrier after it', 'main.cpp', [FILL, FILL_BARRIER], ['', '']),
    ('no barrier to the draw, and the commands not writeonly', ['main.cpp', 'shader.comp'], [DRAW_BARRIER, 'writeonly buffer Commands'],
     ['', 'buffer Commands']),
    ('every object a slot, the culled ones with instanceCount 0', 'shader.comp',
     ['if (distance(c, nearest) > kRadius) return;', 'cmds[slot] = DrawCommand(3u, 1u, 0u, i);'],
     ['', 'cmds[slot] = DrawCommand(3u, distance(c, nearest) > kRadius ? 0u : 1u, 0u, i);']),
    # Added 11 November (job D): what the app cannot work without, and the two draw shaders the learner now writes.
    ('the culling pipeline without the set layout', 'main.cpp', '.SetShader(code).AddDescriptorSetLayout(setLayout).Build(device)',
     '.SetShader(code).Build(device)'),
    ('drawIndirectCount not enabled', 'main.cpp', '    features12.drawIndirectCount = VK_TRUE;\n', ''),
    ('drawIndirectFirstInstance not enabled', 'main.cpp', '    features.features.drawIndirectFirstInstance = VK_TRUE;\n', ''),
    ('the count without INDIRECT_BUFFER', 'main.cpp', USAGE,
     '.AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT)'),
    ('the count without TRANSFER_DST', 'main.cpp', USAGE, '.AddUsage(shared | VK_BUFFER_USAGE_TRANSFER_SRC_BIT)'),
    ('the commands without STORAGE_BUFFER', 'main.cpp', '.SetSize(kObjects * stride).AddUsage(shared)',
     '.SetSize(kObjects * stride).AddUsage(VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT)'),
    ('the vertex shader with the grid\'s x and y swapped', 'shader.vert',
     'return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u));',
     'return vec2(-0.875 + 0.25 * float(i / 8u), -0.875 + 0.25 * float(i % 8u));'),
    ('the reference app, subgroups of 4', None, None, None, {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
    # Added in the fix round (11 November, decisions of REVIEW_D): the frame before, the count in pixel (0, 0), the colour
    # of each object's cell; and the app culling on the CPU (the reviewer's patch).
    ('one frame only', 'main.cpp', 'for (uint32_t frame = 0; frame < 2u; ++frame)', 'for (uint32_t frame = 0; frame < 1u; ++frame)'),
    ('one frame only, and no fill', 'main.cpp', ['for (uint32_t frame = 0; frame < 2u; ++frame)', FILL, FILL_BARRIER],
     ['for (uint32_t frame = 0; frame < 1u; ++frame)', '', '']),
    ('no barrier between the two frames', 'main.cpp', FRAME_BARRIER, ''),
    ('the count without TRANSFER_SRC', 'main.cpp', USAGE, '.AddUsage(shared | VK_BUFFER_USAGE_TRANSFER_DST_BIT)'),
    ('the count copied without its barrier', 'main.cpp', COUNT_BARRIER, ''),
    ('the count copied before the image', 'main.cpp', [COUNT_BARRIER + COUNT_COPY, IMAGE_COPY], ['', COUNT_BARRIER + COUNT_COPY + IMAGE_COPY]),
    ('the count not copied', 'main.cpp', COUNT_BARRIER + COUNT_COPY, ''),
    ('every object white', ['shader.frag'], ['o = vec4(vColour, 1.0);'], ['o = vec4(1.0);']),
    ('culled on the CPU, a vkCmdDraw for each kept object, the dispatch kept', 'main.cpp', [INDIRECT_DRAW, CPU_INC[0]],
     [CPU_DRAW.replace('            for (uint32_t i', '        for (uint32_t i', 1), CPU_INC[1]]),
    ('culled on the CPU, a vkCmdDraw for each kept object, no dispatch', 'main.cpp', [INDIRECT_DRAW, CPU_INC[0], DISPATCH],
     [CPU_DRAW.replace('            for (uint32_t i', '        for (uint32_t i', 1), CPU_INC[1], '']),
]
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for v in V:
    name, f, a, b = v[:4]
    env = v[4] if len(v) > 4 else {}
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        if (C / 'apps' / 'lesson85' / g).exists(): shutil.copy(C / 'apps' / 'lesson85' / g, APP / g)
    for g in ('main.cpp', 'shader.comp', 'shader.vert', 'shader.frag'):
        t = (REF / g).read_text()
        pairs = []
        if f is not None:
            fs = f if isinstance(f, list) else [f] * (len(a) if isinstance(a, list) else 1)
            aa = a if isinstance(a, list) else [a]
            bb = b if isinstance(b, list) else [b]
            pairs = [(a1, b1) for f1, a1, b1 in zip(fs, aa, bb) if f1 == g]
        for a1, b1 in pairs:
            assert t.count(a1) == 1, (name, a1)
            t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '85'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin', 'MESA_SHADER_CACHE_DISABLE': 'true', **env})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
