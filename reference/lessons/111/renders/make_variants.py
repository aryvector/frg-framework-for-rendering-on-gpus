#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with lines patch ignores: the mistake in words and the lesson whose topic it gets wrong. Every edit
must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

E = 'Embers.cpp'; SORT = 'Shaders/sort.comp'; SV = 'Shaders/spark.vert'; SF = 'Shaders/spark.frag'
T = 'Toybox.cpp'; CULL = 'Shaders/cull.comp'; BATCH = 'Shaders/batch.comp'

SPARK_STATE = ('.AddColorAttachment(TargetFormat(), Pipelines::BlendMode::PremultipliedAlpha)\n'
               '                        .SetDepthFormat(kDepthFormat)\n'
               '                        .SetDepthTest(true, VK_COMPARE_OP_LESS)\n'
               '                        .SetDepthWrite(false)\n')
STONE_DRAW = ('    stone_->Bind(cb);\n'
              '    vkCmdPushConstants(cb, stone_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(DrawPush), &drawPush_);\n'
              '    stoneVertices_->BindAsVertexBuffer(cb);\n'
              '    stoneIndexBuffer_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);\n'
              '    vkCmdDrawIndexed(cb, stoneIndices_, 1u, 0u, 0, 0u);\n')
SPARK_DRAW = ('    sparks_->Bind(cb);\n'
              '    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, sparks_->Layout(), 0, 1, &set_, 0, nullptr);\n'
              '    vkCmdPushConstants(cb, sparks_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(DrawPush), &drawPush_);\n'
              '    vkCmdDraw(cb, 6u, kEmbers, 0u, 0u);\n')
BALLOT = ('        const uvec4 mask = subgroupBallot(zero);\n'
          '        const uint zerosInSubgroupBefore = subgroupBallotExclusiveBitCount(mask);\n'
          '        if (subgroupElect())\n'
          '            zeros[gl_SubgroupID] = subgroupBallotBitCount(mask);\n')
ARITHMETIC = ('        const uint zerosInSubgroupBefore = subgroupExclusiveAdd(zero ? 1u : 0u);\n'
              '        const uint zerosInSubgroup = subgroupAdd(zero ? 1u : 0u);\n'
              '        if (subgroupElect())\n'
              '            zeros[gl_SubgroupID] = zerosInSubgroup;\n')
A_BARRIER = ('    // The draws\' vertex shaders read where each ember is and the sorted list.\n'
             '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
             '                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n')
B_FLAGS = ('    // The batching reads every toy\'s flag.\n'
           '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
           '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n')
B_DRAWS = ('    // The draws read the commands as their parameters; the vertex shaders read the sorted list and the counts.\n'
           '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
           '                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,\n'
           '                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n')

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-own-order': ('111', 'the embers drawn in their own order: instance k is ember k, not slot k of the sorted list', [
        (SV, 'const uint ember = sorted[gl_InstanceIndex].y;', 'const uint ember = uint(gl_InstanceIndex);')]),
    'a02-near-first': ('111', 'the key grows with the depth: sorted near to far', [
        (SORT, 'return 65535u - uint(round(t * 65535.0));', 'return uint(round(t * 65535.0));')]),
    'a03-key-from-start': ('111', 'the key made from where the ember was at frame 0, not where it is now', [
        (SORT, 'keyAt[place] = DepthKey(-dot(push.depthRow, vec4(p, 1.0)));',
         'keyAt[place] = DepthKey(-dot(push.depthRow, vec4(e.radius * cos(e.angle), e.height, e.radius * sin(e.angle), 1.0)));')]),
    'a04-ones-first': ('64', 'each pass puts the keys whose bit is 1 first, then the zeros', [
        (SORT, 'const uint to = zero ? zerosBefore : allZeros + (place - zerosBefore);',
         'const uint to = zero ? (256u - allZeros) + zerosBefore : place - zerosBefore;')]),
    'a05-inclusive-count': ('64', 'a zero\'s place counted with the inclusive count, its own bit too', [
        (SORT, 'subgroupBallotExclusiveBitCount(mask)', 'subgroupBallotInclusiveBitCount(mask)')]),
    'a06-eight-passes': ('64', 'eight passes, the key\'s low byte only', [
        (SORT, 'const uint  kBits    = 16u;', 'const uint  kBits    = 8u; ')]),
    'a07-no-second-barrier': ('64', 'no barrier after the keys are moved: the next pass may read before every key is in place', [
        (SORT, '        barrier();   // every key moved before the next pass reads, and every count read before it is written again\n', '')]),
    'a08-no-barriers': ('64', 'no barrier in the passes at all', [
        (SORT, '        barrier();   // every key read and every count written before any key moves\n', ''),
        (SORT, '        barrier();   // every key moved before the next pass reads, and every count read before it is written again\n', '')]),
    'a09-no-ballot': ('64', 'the zeros counted with subgroupExclusiveAdd and subgroupAdd, not a ballot', [
        (SORT, '#extension GL_KHR_shader_subgroup_ballot : require\n',
         '#extension GL_KHR_shader_subgroup_ballot : require\n#extension GL_KHR_shader_subgroup_arithmetic : require\n'),
        (SORT, BALLOT, ARITHMETIC)]),
    'a10-alpha-blend': ('44', 'the embers\' blend AlphaBlend, on colour the shader already multiplied by alpha', [
        (E, 'Pipelines::BlendMode::PremultipliedAlpha', 'Pipelines::BlendMode::AlphaBlend')]),
    'a11-additive': ('44', 'the embers added, not put over: blend Additive', [
        (E, 'Pipelines::BlendMode::PremultipliedAlpha', 'Pipelines::BlendMode::Additive')]),
    'a12-straight-colour': ('44', 'the shader writes straight colour, not multiplied by alpha, under PremultipliedAlpha', [
        (SF, 'result = vec4(colour * alpha, alpha);', 'result = vec4(colour, alpha);')]),
    'a13-no-depth-test': ('44', 'the embers not depth tested', [
        (E, SPARK_STATE, SPARK_STATE.replace('.SetDepthTest(true, VK_COMPARE_OP_LESS)', '.SetDepthTest(false)'))]),
    'a14-depth-written': ('44', 'the embers write depth', [
        (E, SPARK_STATE, SPARK_STATE.replace('.SetDepthWrite(false)', '.SetDepthWrite(true)'))]),
    'a15-embers-first': ('44', 'the embers drawn before the pillar', [
        (E, STONE_DRAW + SPARK_DRAW, SPARK_DRAW + STONE_DRAW)]),
    'a16-no-barrier': ('111', 'no barrier between the sort\'s writes and the draws\' reads', [
        (E, A_BARRIER, '')]),
    'a17-target-not-moved': ('111', 'the target not moved to COLOR_ATTACHMENT_OPTIMAL before the rendering', [
        (E, '    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,\n'
            '                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);\n', '')]),
    'a18-target-not-final': ('111', 'the target left in COLOR_ATTACHMENT_OPTIMAL, not moved to its FinalLayout()', [
        (E, '    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,\n'
            '                               frame.Target().FinalLayout());\n', '')]),
    'a19-pillar-no-depth-write': ('44', 'the pillar drawn without writing depth', [
        (E, '                        .SetDepthWrite(true)\n                        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(DrawPush))\n                        .SetDebugName("stone")',
            '                        .SetDepthWrite(false)\n                        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(DrawPush))\n                        .SetDebugName("stone")')]),
    'b01-centre-only': ('85', 'a toy culled when its centre is outside a plane: the radius left out', [
        (CULL, '< -toys[t].radius)', '< 0.0)')]),
    'b02-no-culling': ('85', 'every toy kept: the test\'s answer not used', [
        (CULL, 'visible[t] = kept;', 'visible[t] = 1u;')]),
    'b03-left-plane-out': ('85', 'the left plane\'s normal pointing out of the volume', [
        (T, 'Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0])', 'Plane(-(rows[3] + rows[0])), Plane(rows[3] - rows[0])')]),
    'b04-draw-count-1': ('83', 'each batch one draw of its first command: a draw count of 1', [
        (T, 'm * kShapes * kStride, kShapes, kStride);', 'm * kShapes * kStride, 1u, kStride);')]),
    'b05-no-multi-draw': ('83', 'the device made without multiDrawIndirect', [
        (T, '                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)\n', '')]),
    'b06-no-first-instance': ('83', 'the device made without drawIndirectFirstInstance', [
        (T, '\n                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);', ';')]),
    'b07-first-instance-0': ('83', 'every command\'s firstInstance 0', [
        (BATCH, 's.firstIndex, s.vertexOffset, before);', 's.firstIndex, s.vertexOffset, 0u);')]),
    'b08-stride-16': ('83', 'the multi-draw\'s stride 16, not 20', [
        (T, 'm * kShapes * kStride, kShapes, kStride);', 'm * kShapes * kStride, kShapes, 16u);')]),
    'b09-shape-major': ('111', 'command s x 3 + m for material m and shape s: the commands laid out shape by shape', [
        (BATCH, 'commands[t] = Command(', 'commands[(t % 4u) * 3u + t / 4u] = Command(')]),
    'b10-ties-not-broken': ('111', 'toys of one key not told apart by their numbers: equal keys share a rank', [
        (BATCH, 'if (other < key || (other == key && k < t))', 'if (other < key)')]),
    'b11-culled-counted': ('111', 'the culled toys counted in the ranks', [
        (BATCH, '        if (visible[k] == 0u)\n            continue;\n        const uint other = Key(k);',
         '        const uint other = Key(k);')]),
    'b12-atomic-slots': ('111', 'each kept toy takes the next slot with atomicAdd, not its rank', [
        (BATCH, '// The key: the material', 'shared uint taken;\n\n// The key: the material'),
        (BATCH, 'sorted[rank] = t;', 'sorted[atomicAdd(taken, 1u)] = t;')]),
    'b13-no-flags-barrier': ('85', 'no barrier between the culling\'s flags and the batching\'s reads', [
        (T, B_FLAGS, '')]),
    'b14-no-draws-barrier': ('111', 'no barrier between the batching\'s writes and the draws\' reads', [
        (T, B_DRAWS, '')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        key = name[0]
        if key not in states:
            d = Path(tempfile.mkdtemp()) / name[0]
            subprocess.run([sys.executable, UNMARK, str(ANSWER / name[0]), str(d)], check=True, capture_output=True)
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
