"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson83) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 83: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up)"""
import re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson83')
APP = W / 'apps' / 'lesson83'
V = [
    ('the reference app, unchanged', None, None, None),
    ('the quads with firstVertex 0', 'main.cpp', ['{6u, 0u, 3u, 1u},', '{6u, 0u, 3u, 2u},'], ['{6u, 0u, 0u, 1u},', '{6u, 0u, 0u, 2u},']),
    ('the quads with vertexCount 3', 'main.cpp', ['{6u, 0u, 3u, 1u},', '{6u, 0u, 3u, 2u},'], ['{3u, 0u, 3u, 1u},', '{3u, 0u, 3u, 2u},']),
    ('every firstInstance 0', 'main.cpp', ['{6u, 0u, 3u, 1u},', '{6u, 0u, 3u, 2u},', '{3u, 0u, 0u, 3u},'], ['{6u, 0u, 3u, 0u},', '{6u, 0u, 3u, 0u},', '{3u, 0u, 0u, 0u},']),
    ('a GPU without multiDrawIndirect, as the app sees it', 'main.cpp', '        limits = FRG::Commands::QueryIndirectLimits(probe.PhysicalHandle());', '        limits = FRG::Commands::QueryIndirectLimits(probe.PhysicalHandle());\n        limits.multiDrawIndirect = false;   // as on a GPU without the feature, whose limit is then 1\n        limits.maxDrawIndirectCount = 1u;'),
    ('a GPU without drawIndirectFirstInstance, as the app sees it', 'main.cpp', '        limits = FRG::Commands::QueryIndirectLimits(probe.PhysicalHandle());', '        limits = FRG::Commands::QueryIndirectLimits(probe.PhysicalHandle());\n        limits.drawIndirectFirstInstance = false;   // as on a GPU without the feature'),
    ('the colour chosen by a branch', 'shader.frag', 'colour = vec4(float(vId & 1u), float((vId >> 1u) & 1u), 1.0, 1.0);', 'if (vId == 0u) colour = vec4(0.0, 0.0, 1.0, 1.0);\n    else if (vId == 1u) colour = vec4(1.0, 0.0, 1.0, 1.0);\n    else if (vId == 2u) colour = vec4(0.0, 1.0, 1.0, 1.0);\n    else colour = vec4(1.0, 1.0, 1.0, 1.0);'),
    # the rules of Steps 7 to 9, each left out (11 November, job D; with the counts filled on the GPU and the order
    # triangle, quad, quad, triangle since the fix round)
    ('four vkCmdDraw from the CPU\'s copy of the commands, no indirect call', 'main.cpp', '''        if (limits.multiDrawIndirect)
            vkCmdDrawIndirect(cb, draws.Handle(), 0u, uint32_t(commands.size()), stride);   // one call, four draws
        else
            for (uint32_t k = 0; k < commands.size(); ++k) vkCmdDrawIndirect(cb, draws.Handle(), k * stride, 1u, stride);
''', '''        for (const VkDrawIndirectCommand& c : commands) vkCmdDraw(cb, c.vertexCount, c.instanceCount, c.firstVertex, c.firstInstance);
'''),
    ('no vkCmdFillBuffer: the counts left at 0', 'main.cpp', '''        for (uint32_t k = 0; k < commands.size(); ++k)   // the GPU makes each draw visible: its instanceCount 1
            vkCmdFillBuffer(cb, draws.Handle(), k * stride + offsetof(VkDrawIndirectCommand, instanceCount), 4u, 1u);
''', ''),
    ('the fills without their barrier', 'main.cpp', '        vkCmdPipelineBarrier2(cb, &di);\n', ''),
    ('the buffer without TRANSFER_DST usage', 'main.cpp', 'const VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;', 'const VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;'),
    ('the features not given to the device', 'main.cpp', '    builder.AddExtensionStruct(&features);\n', ''),
    ('the commands in a buffer without INDIRECT_BUFFER usage', 'main.cpp', 'const VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;', 'const VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;'),
    ('no SetCullMode: the builder culls back faces', 'main.cpp', '\n                             .SetCullMode(FRG::Pipelines::CullMode::None)', '\n                             '),
    ('no vkCmdSetViewport', 'main.cpp', '        vkCmdSetViewport(cb, 0, 1, &vp);\n', ''),
    ('the viewport and scissor set before the rendering begins and before the pipeline is bound', 'main.cpp', '''        vkCmdBeginRendering(cb, &ri);
        pipeline.Bind(cb);
        const VkViewport vp{0.0f, 0.0f, float(W), float(H), 0.0f, 1.0f};
        const VkRect2D sc{{0, 0}, {W, H}};
        vkCmdSetViewport(cb, 0, 1, &vp);
        vkCmdSetScissor(cb, 0, 1, &sc);
''', '''        const VkViewport vp{0.0f, 0.0f, float(W), float(H), 0.0f, 1.0f};
        const VkRect2D sc{{0, 0}, {W, H}};
        vkCmdSetViewport(cb, 0, 1, &vp);
        vkCmdSetScissor(cb, 0, 1, &sc);
        vkCmdBeginRendering(cb, &ri);
        pipeline.Bind(cb);
'''),
    ('storeOp DONT_CARE', 'main.cpp', 'ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;', 'ca.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;'),
    ('the fragment shader without flat', 'shader.frag', 'layout(location = 0) flat in uint vId;', 'layout(location = 0) in uint vId;'),
    ('the vertex shader choosing the shape by the draw\'s number', 'shader.vert', 'kPool[gl_VertexIndex]', 'kPool[(id & 1u) != 0u ? 3 + gl_VertexIndex % 6 : gl_VertexIndex % 3]'),
]
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep83', APP) if (W / '..' / 'keep83').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep83' / g, APP / g) if (W / '..' / 'keep83' / g).exists() else None
    for g in ('main.cpp', 'shader.vert', 'shader.frag'):
        t = (REF / g).read_text()
        if f == g or isinstance(f, list) and g in f:   # a list of files: each change made in the file that has it
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                if isinstance(f, list) and a1 not in t: continue
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '83'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip():   # the time of day and the reference engine's line numbers change from run to run: taken out
            line = re.sub(r'^(\s*)\d\d:\d\d:\d\d\.\d{3}  ', r'\1', line.rstrip().replace(str(W) + '/', ''))
            print('  ' + re.sub(r'refimpl\.cpp:\d+', 'refimpl.cpp', line))
    log = APP / 'build' / 'run.log'                   # what the app itself logged, its time of day taken off
    if r.returncode == 0 and log.exists():
        for line in log.read_text().splitlines():
            if 'draws from' in line: print('  the app logged: ' + line.split(None, 1)[1])
