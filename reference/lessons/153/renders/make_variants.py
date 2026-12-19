#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step, or after the step a variant names), as a unified diff that appvariants.py applies with `git apply -p1` inside a
copy of the app.

    python make_variants.py

Each patch starts with lines patch ignores: the mistake in words, the lesson whose topic it gets wrong, and the step
whose state it changes. Every edit must find its text exactly once, or this script stops: a variant that no longer
matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

G = 'Grade.cpp'; GS = 'Shaders/grade.comp'; GC = 'Shaders/grade_coop.comp'
U = 'Upscaler.cpp'; US = 'Shaders/upscale.comp'; SH = 'Shaders/show.comp'
# name: (lesson, words, step or None for the last, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-subgroup-of-32': ('19', 'the lanes step through the tile by 32, the subgroup size written in, not gl_SubgroupSize', None, [
        (GS, 'e += gl_SubgroupSize)', 'e += 32u)')]),
    'a02-tile-by-group': ('19', 'the tile numbered by the group alone: every subgroup of a group grades the same tile', None, [
        (GS, 'const uint tile = gl_WorkGroupID.x * gl_NumSubgroups + gl_SubgroupID;', 'const uint tile = gl_WorkGroupID.x;')]),
    'a03-lane-by-local-index': ('19', 'the lanes numbered by gl_LocalInvocationIndex, not gl_SubgroupInvocationID', None, [
        (GS, 'for (uint e = gl_SubgroupInvocationID;', 'for (uint e = gl_LocalInvocationIndex;')]),
    'a04-a-tile-an-invocation': ('19', 'the groups counted as if each invocation graded a tile: 64 groups', None, [
        (G, 'multiplyGroups_ = kTiles / (kGroup / maxSubgroupSize_);', 'multiplyGroups_ = kTiles / kGroup;')]),
    'a05-no-full-subgroups-feature': ('19', 'full subgroups asked of the pipeline, but computeFullSubgroups not required of the device', None, [
        (G, '                 .Require(&VkPhysicalDeviceVulkan13Features::computeFullSubgroups)\n', '')]),
    'a06-no-full-subgroups-flag': ('19', 'the pipeline made without REQUIRE_FULL_SUBGROUPS', None, [
        (G, '        .AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT)\n', '')]),
    'a07-halves-wrong-fields': ('49', 'the halves made with 8 exponent bits and 7 fraction bits, not 5 and 10', None, [
        (G, 'Formats::FloatToSmallFloat(value, 5u, 10u, true)', 'Formats::FloatToSmallFloat(value, 8u, 7u, true)')]),
    'a08-halves-read-as-floats': ('49', 'the shader reads A and B as 32-bit floats, though they hold halves', None, [
        (GS, 'readonly buffer Features { float16_t a[]; };', 'readonly buffer Features { float a[]; };'),
        (GS, 'readonly buffer Looks { float16_t b[]; };', 'readonly buffer Looks { float b[]; };')]),
    'a09-no-16-bit-storage': ('49', 'the device made without storageBuffer16BitAccess', None, [
        (G, '                 .Require(&VkPhysicalDeviceVulkan11Features::storageBuffer16BitAccess)\n', '')]),
    'a10-looks-transposed': ('153', 'B read transposed: element (column, k), not (k, column)', None, [
        (GS, 'float(b[k * 16u + column])', 'float(b[column * 16u + k])')]),
    'a11-tile-rows-wrong': ('153', "a tile's first row taken as the tile's number, not 16 times it", None, [
        (GS, 'const uint row = tile * 16u + e / 16u', 'const uint row = tile + e / 16u')]),
    'a12-real-path-always': ('153', 'the real path taken without asking the GPU', None, [
        (G, '    if (real_)\n        LogInfo()', '    real_ = true;\n    if (real_)\n        LogInfo()')]),
    'a13-terms-by-channel': ('153', "A's terms in the wrong order: channel by channel, not power by power", None, [
        (G, 'row[p * 4u + k] = Half(colour[k] * power);', 'row[k * 4u + p] = Half(colour[k] * power);')]),
    'a14-no-powers': ('153', 'the powers of L never raised: every term is the plain colour', None, [
        (G, 'for (uint32_t p = 0u; p < 4u; ++p, power *= l)', 'for (uint32_t p = 0u; p < 4u; ++p)')]),
    'a15-looks-by-channel': ('153', "B's columns numbered 4 x channel + look, not 4 x look + channel", None, [
        (G, 'b[term * 16u + look * 4u + channel] = weight;', 'b[term * 16u + channel * 4u + look] = weight;')]),
    'a16-no-barrier-to-picture': ('26', 'no barrier between the product and the picture that reads it', None, [
        (G, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', '')]),
    'a17-coop-no-store': ('153', 'grade_coop.comp without its store', None, [
        (GC, '    coopMatStore(graded, c, tile * 256u, 16u, gl_CooperativeMatrixLayoutRowMajor);\n', '')]),
    'a18-coop-no-multiply': ('153', 'grade_coop.comp without its multiply-add: the accumulator stored as it started', None, [
        (GC, '    graded = coopMatMulAdd(features, looks, graded);\n', '')]),
    'a19-coop-no-scope-extension': ('153', 'grade_coop.comp without GL_KHR_memory_scope_semantics', None, [
        (GC, '#extension GL_KHR_memory_scope_semantics : require\n', '')]),
    'a20-coop-looks-column-major': ('153', 'grade_coop.comp loads B column-major: B transposed, on the real path', None, [
        (GC, 'coopMatLoad(looks, b, 0u, 16u, gl_CooperativeMatrixLayoutRowMajor);',
             'coopMatLoad(looks, b, 0u, 16u, gl_CooperativeMatrixLayoutColumnMajor);')]),
    'a21-extension-required': ('153', 'VK_KHR_cooperative_matrix required of the device, not optional', None, [
        (G, '.OptionalExtension(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME)', '.RequireExtension(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME)')]),
    'a22-coop-tiles-not-loaded': ('153', 'grade_coop.comp makes its two tiles from a constant, never loading them', None, [
        (GC, '    coopMatLoad(features, a, tile * 256u, 16u, gl_CooperativeMatrixLayoutRowMajor);\n'
             '    coopMatLoad(looks, b, 0u, 16u, gl_CooperativeMatrixLayoutRowMajor);\n',
             '    features = coopmat<float16_t, gl_ScopeSubgroup, 16, 16, gl_MatrixUseA>(float16_t(1.0));\n'
             '    looks = coopmat<float16_t, gl_ScopeSubgroup, 16, 16, gl_MatrixUseB>(float16_t(1.0));\n')]),
    'b01-no-barrier-after-gather': ('57', 'no barrier between gathering the inputs and layer 1', None, [
        (US, '        inputs[i * 16u + k] = float16_t(low[y * 64 + x]);\n    }\n    barrier();\n',
             '        inputs[i * 16u + k] = float16_t(low[y * 64 + x]);\n    }\n')]),
    'b02-no-barrier-after-hidden': ('57', 'no barrier between the hidden layer and layer 2', None, [
        (US, '        hidden[e] = float16_t(max(sum, 0.0));\n    }\n    barrier();\n', '        hidden[e] = float16_t(max(sum, 0.0));\n    }\n')]),
    'b03-no-barriers': ('57', 'no barrier() anywhere in upscale.comp', None, [
        (US, '    }\n    barrier();\n    // 2.', '    }\n    // 2.'),
        (US, '    }\n    barrier();\n    // 3.', '    }\n    // 3.'),
        (US, '    }\n    barrier();\n    // 4.', '    }\n    // 4.'),
        (US, '    tree[i] = error;\n    barrier();\n', '    tree[i] = error;\n'),
        (US, '            tree[i] += tree[i + stride];\n        barrier();\n', '            tree[i] += tree[i + stride];\n')]),
    'b04-inputs-column-major': ('57', "the inputs written into shared memory column by column, read row by row", None, [
        (US, 'inputs[i * 16u + k] = float16_t(', 'inputs[k * 64u + i] = float16_t(')]),
    'b05-no-relu': ('153', 'no ReLU: the hidden layer kept negative where it is', None, [
        (US, 'hidden[e] = float16_t(max(sum, 0.0));', 'hidden[e] = float16_t(sum);')]),
    'b06-layer1-transposed': ('153', 'layer 1 read transposed: element (column, k), not (k, column)', None, [
        (US, 'float(w1[k * 16u + column])', 'float(w1[column * 16u + k])')]),
    'b07-layers-swapped': ('153', 'the layers in the other order: layer 2 first', None, [
        (US, 'float(w1[k * 16u + column])', 'float(SWAP[k * 16u + column])'),
        (US, 'float(w2[k * 16u + column])', 'float(w1[k * 16u + column])'),
        (US, 'float(SWAP[k * 16u + column])', 'float(w2[k * 16u + column])')]),
    'b08-tree-starts-at-16': ('58', "the tree's first stride 16, not 32: half the invocations' errors never added", None, [
        (US, 'for (uint stride = 32u;', 'for (uint stride = 16u;')]),
    'b09-no-barrier-in-tree': ('58', "no barrier between the tree's steps", None, [
        (US, '            tree[i] += tree[i + stride];\n        barrier();\n', '            tree[i] += tree[i + stride];\n')]),
    'b10-own-error-kept': ('58', "invocation 0 keeps its own error, not the tree's sum", None, [
        (US, '        rowError[row] = tree[0];', '        rowError[row] = error;')]),
    'b11-total-half-the-rows': ('58', "the whole picture's error added over 32 rows, not 64", None, [
        (SH, 'for (uint r = 0u; r < 64u; ++r)', 'for (uint r = 0u; r < 32u; ++r)')]),
    'b12-barrier-inside-if': ('58', "the tree's barrier inside its if: only the adding invocations reach it", None, [
        (US, '        if (i < stride)\n            tree[i] += tree[i + stride];\n        barrier();\n',
             '        if (i < stride)\n        {\n            tree[i] += tree[i + stride];\n            barrier();\n        }\n')]),
    'b13-real-path-always': ('153', 'the real path taken without asking the GPU', None, [
        (U, '    if (real_)\n        LogInfo()', '    real_ = true;\n    if (real_)\n        LogInfo()')]),
    'b14-no-float16': ('153', 'the device made without shaderFloat16, which the shared halves need', None, [
        (U, '                 .Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16)\n', '')]),
    'b15-coop-no-scope-extension': ('153', 'upscale_coop.comp without GL_KHR_memory_scope_semantics', None, [
        ('Shaders/upscale_coop.comp', '#extension GL_KHR_memory_scope_semantics : require\n', '')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, step, edits) in VARIANTS.items():
        key = (name[0], step)
        if key not in states:
            d = Path(tempfile.mkdtemp()) / name[0]
            subprocess.run([sys.executable, UNMARK, str(ANSWER / name[0]), str(d)] + ([str(step)] if step else []),
                           check=True, capture_output=True)
            states[key] = d
        src = states[key] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n' + (f'Step: {step}\n' if step else '')
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff, encoding='utf-8', newline='\n')
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
