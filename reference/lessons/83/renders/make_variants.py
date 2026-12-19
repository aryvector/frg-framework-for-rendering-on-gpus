#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every edit
must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

V = 'Village.cpp'; Z = 'Shaders/zoning.comp'; HV = 'Shaders/house.vert'; HF = 'Shaders/house.frag'
S = 'Skyline.cpp'
FILLS = '''    for (uint32_t k = 0; k < kKinds; ++k)
        vkCmdFillBuffer(cb, commands, k * kStride + offsetof(VkDrawIndexedIndirectCommand, instanceCount),
                        sizeof(uint32_t), 0u);
'''
FILL_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
'''
DRAW_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
'''
COTTAGE_ROOF = '''V(0.15f, 0.2f, roofN), V(0.85f, 0.2f, roofN), V(0.15f, 0.5f, roofS), V(0.85f, 0.5f, roofS),'''
B_COLOUR = '''    const VkRenderingAttachmentInfo colour = Rasterizer::MakeResolvingColorAttachment(
        colour_->View(), frame.Target().View(), Common::Colour::FromHex(kSky).AsClearColor());'''
B_PLAIN_COLOUR = '''    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kSky).AsClearValue();'''
B_SAMPLES_CHECK = '''    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the city with 4 samples a pixel");
'''

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # App A, Lesson 83: the commands, their counts, the draws.
    'a01-first-instance-zero': ('83', 'every command made with firstInstance 0: the three kinds share one list', [
        (V, 'commands.push_back({static_cast<uint32_t>(mesh.indices.size()), 0u, firstIndex, vertexOffset, kind * kPlots});',
            'commands.push_back({static_cast<uint32_t>(mesh.indices.size()), 0u, firstIndex, vertexOffset, 0u});')]),
    'a02-list-from-zero': ('83', 'the zoning shader writes each plot at its slot, not at the command\'s firstInstance plus the slot', [
        (Z, 'plots[commands[kind].firstInstance + slot] = plot;', 'plots[slot] = plot;')]),
    'a03-counts-not-reset': ('83', 'no vkCmdFillBuffer: the counts are never set back to 0', [(V, FILLS, '')]),
    'a04-vertex-offset-zero': ('83', 'every command made with vertexOffset 0', [
        (V, 'commands.push_back({static_cast<uint32_t>(mesh.indices.size()), 0u, firstIndex, vertexOffset, kind * kPlots});',
            'commands.push_back({static_cast<uint32_t>(mesh.indices.size()), 0u, firstIndex, 0, kind * kPlots});')]),
    'a05-first-index-zero': ('83', 'every command made with firstIndex 0', [
        (V, 'commands.push_back({static_cast<uint32_t>(mesh.indices.size()), 0u, firstIndex, vertexOffset, kind * kPlots});',
            'commands.push_back({static_cast<uint32_t>(mesh.indices.size()), 0u, 0u, vertexOffset, kind * kPlots});')]),
    'a06-plain-add': ('83', 'the count taken and written back with +=, not atomicAdd', [
        (Z, 'uint slot = atomicAdd(commands[kind].instanceCount, 1u);',
            'uint slot = commands[kind].instanceCount;\n    commands[kind].instanceCount = slot + 1u;')]),
    'a07-no-barrier-before-draws': ('83', 'no barrier between the zoning pass and the draws', [(V, DRAW_BARRIER, '')]),
    'a08-barrier-indirect-only': ('83', 'the barrier after the zoning covers the indirect reads only, not the vertex shader\'s', [
        (V, '''                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);''',
            '''                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);''')]),
    'a09-no-barrier-after-fills': ('83', 'no barrier between the fills and the zoning pass', [(V, FILL_BARRIER, '')]),
    'a10-one-call-of-three': ('83', 'one vkCmdDrawIndexedIndirect of three commands, on a device made without multiDrawIndirect', [
        (V, '''    for (uint32_t k = 0; k < kKinds; ++k)
        vkCmdDrawIndexedIndirect(cb, commands, k * kStride, 1u, kStride);''',
            '''    vkCmdDrawIndexedIndirect(cb, commands, 0u, kKinds, kStride);''')]),
    'a11-no-indirect-usage': ('83', 'the commands\' buffer made without INDIRECT_BUFFER usage', [
        (V, '''        VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;''',
            '''        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;''')]),
    # App A, Lesson 55: the groups.
    'a12-groups-rounded-down': ('55', 'the groups rounded down: 144 / 64 = 2', [
        (V, 'groups_ = Pipelines::DispatchFor({kPlots, 1u, 1u}, {kGroup, 1u, 1u});', 'groups_ = {kPlots / kGroup, 1u, 1u};')]),
    'a13-no-bounds-check': ('55', 'no bounds check: invocations 144 to 191 zone plots that do not exist', [
        (Z, '    if (plot >= kPlots)\n        return;\n', '')]),
    'a14-local-id': ('55', 'the plot from gl_LocalInvocationID, the place in the group', [
        (Z, 'uint plot = gl_GlobalInvocationID.x;', 'uint plot = gl_LocalInvocationID.x;')]),
    'a21-one-group': ('55', 'one group dispatched, whatever the plots: 64 invocations', [
        (V, 'vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);', 'vkCmdDispatch(cb, 1u, 1u, 1u);')]),
    # App A, Lesson 22: strips, restart, the provoking vertex.
    'a15-last-vertex-provokes': ('22', 'the cottage\'s roof coloured as if the last vertex of a triangle provoked it', [
        (V, COTTAGE_ROOF, '''V(0.15f, 0.2f, roofN), V(0.85f, 0.2f, roofN), V(0.15f, 0.5f, roofN), V(0.85f, 0.5f, roofN),''')]),
    'a16-not-flat': ('22', 'the colour passed on without flat: blended across each triangle', [
        (HV, 'layout(location = 0) flat out vec3 shade;', 'layout(location = 0) out vec3 shade;'),
        (HF, 'layout(location = 0) flat in vec3 shade;', 'layout(location = 0) in vec3 shade;')]),
    'a17-no-restart': ('22', 'primitive restart left off: 0xFFFF read as a vertex', [
        (V, '        .SetPrimitiveRestart(true)\n', '')]),
    'a18-list-topology': ('22', 'the houses drawn as a triangle list, restart still on', [
        (V, '.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP)', '.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)')]),
    'a19-index-type-32': ('22', 'the 16-bit indices bound as VK_INDEX_TYPE_UINT32', [
        (V, 'indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT16);', 'indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);')]),
    'a22-back-faces-culled': ('22', 'no SetCullMode for the houses: the builder\'s default culls back faces', [
        (V, '        .SetPrimitiveRestart(true)\n        .SetCullMode(Pipelines::CullMode::None)\n',
            '        .SetPrimitiveRestart(true)\n')]),
    # App B, Lesson 83: one multi-draw.
    'b01-draw-count-one': ('83', 'the call draws one command, not all 65', [
        (S, 'vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, drawCount_, kStride);',
            'vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, 1u, kStride);')]),
    'b02-stride-16': ('83', 'the call\'s stride 16, the size of a VkDrawIndirectCommand', [
        (S, 'vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, drawCount_, kStride);',
            'vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, drawCount_, 16u);')]),
    'b03-first-instance-zero': ('83', 'every building\'s command made with firstInstance 0', [
        (S, 'commands.push_back({indexCount[shape], 1u, firstIndex[shape], vertexOffset[shape], b});',
            'commands.push_back({indexCount[shape], 1u, firstIndex[shape], vertexOffset[shape], 0u});')]),
    'b04-no-multi-draw-feature': ('83', 'the device made without multiDrawIndirect', [
        (S, '''             features.Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);''',
            '''             features.Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);''')]),
    'b05-spire-as-box': ('83', 'the spires\' commands given the box\'s firstIndex and indexCount, their own vertexOffset', [
        (S, 'commands.push_back({indexCount[shape], 1u, firstIndex[shape], vertexOffset[shape], b});',
            'const Shape indexed = shape == kSpire ? kBox : shape;\n'
            '        commands.push_back({indexCount[indexed], 1u, firstIndex[indexed], vertexOffset[shape], b});')]),
    'b06-far-first': ('83', 'the commands sorted far first, not near first', [
        (S, 'return distance(a) < distance(b); });', 'return distance(a) > distance(b); });')]),
    'b16-not-indexed-call': ('83', 'the indexed commands read by vkCmdDrawIndirect, the call for commands without indices', [
        (S, 'vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, drawCount_, kStride);',
            'vkCmdDrawIndirect(cb, commands_->Handle(), 0u, drawCount_, kStride);')]),
    # App B, Lesson 21: the depth test.
    'b07-no-depth-test': ('21', 'the depth test off', [
        (S, '.SetDepthTest(true, VK_COMPARE_OP_LESS)', '.SetDepthTest(false, VK_COMPARE_OP_LESS)')]),
    'b08-depth-cleared-to-0': ('21', 'the depth buffer cleared to 0, not 1', [
        (S, 'depth.clearValue.depthStencil = {1.f, 0u};', 'depth.clearValue.depthStencil = {0.f, 0u};')]),
    'b09-no-depth-attachment': ('21', 'the rendering begun without its depth attachment', [
        (S, '    rendering.pDepthAttachment     = &depth;\n', '')]),
    # App B, Lesson 24: the viewport and the depth range.
    'b10-viewport-not-flipped': ('24', 'the viewport not turned over: the target\'s own, y down', [
        (S, 'viewport_ = Rasterizer::FlippedViewport(static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight()));',
            'viewport_ = TargetViewport();')]),
    'b11-opengl-depth': ('24', 'glm\'s OpenGL projection, depth from -1 at the near plane', [
        (S, 'glm::perspectiveRH_ZO(', 'glm::perspectiveRH_NO(')]),
    'b15-depth-range-reversed': ('24', 'the viewport\'s depth range the wrong way round: 1 at the near plane, 0 at the far one', [
        (S, 'viewport_ = Rasterizer::FlippedViewport(static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight()));',
            'viewport_ = Rasterizer::FlippedViewport(static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight()),\n'
            '                                            1.f, 0.f);')]),
    # App B, Lesson 45: four samples, resolved.
    'b12-one-sample': ('45', 'one sample a pixel: drawn straight into the target, no resolve', [
        (S, 'VK_SAMPLE_COUNT_4_BIT)\n                          .MoveInto(samples_);', 'VK_SAMPLE_COUNT_1_BIT)\n                          .MoveInto(samples_);'),
        (S, B_SAMPLES_CHECK, ''),
        (S, B_COLOUR, B_PLAIN_COLOUR)]),
    'b13-pipeline-one-sample': ('45', 'the pipeline built for one sample, the attachments four', [
        (S, '        .SetSampleCount(samples_)\n', '')]),
    'a20-no-first-instance-feature': ('83', 'the device made without drawIndirectFirstInstance', [
        (V, "features.ComputeOperations().Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);",
            "features.ComputeOperations();")]),
    'b14-depth-one-sample': ('45', 'the depth image made with one sample, the colour image four', [
        (S, '''        .SetFormat(kDepthFormat)
        .SetSamples(samples_)
''', '''        .SetFormat(kDepthFormat)
''')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        x = name[0]
        if x not in states:
            d = Path(tempfile.mkdtemp()) / x
            subprocess.run([sys.executable, UNMARK, str(ANSWER / x), str(d)], check=True, capture_output=True)
            states[x] = d
        src = states[x] / 'Source'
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
