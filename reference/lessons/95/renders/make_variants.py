#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step, or after the step a variant names), as a unified diff that appvariants.sh applies with `patch -p1` inside a copy
of the app.

    python3 make_variants.py

Each patch starts with lines patch ignores: the mistake in words, the lesson whose topic it gets wrong, and the step
whose state it changes. Every edit must find its text exactly once, or this script stops: a variant that no longer
matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

M = 'Marbles.cpp'; MM = 'Shaders/scene.mesh'; MV = 'Shaders/vis.frag'; MR = 'Shaders/resolve.frag'
MF = 'Shaders/fullscreen.vert'
P = 'Picker.cpp'; PV = 'Shaders/toy.vert'; PI = 'Shaders/ids.frag'; PS = 'Shaders/show.frag'

HANDOVER = '''    // The hand-over: written as an attachment, read by the second pass.
    Resources::TransitionImage(cb, ids_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
'''
NEAREST = '''                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
'''
PICK_AFTER = '''    if (auto submitted = frame.Submit(cb); !submitted)
        return submitted;
    // The frame is on its way: now its ids are read, for the next frame to show.
    return Pick(frame.Index());
'''
PICK_INDEX = 'sizeof(uint32_t) * (size_t{pickY_} * TargetWidth() + pickX_)'

# name: (lesson, words, step or None for the last, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: this lesson's topic ----
    'a01-no-perspective': ('95', 'the weights not corrected for perspective', None, [
        (MR, '''        vec3 w = vec3(1.0 - b1 - b2, b1, b2) / vec3(clip[0].w, clip[1].w, clip[2].w);
        w /= w.x + w.y + w.z;
''', '''        vec3 w = vec3(1.0 - b1 - b2, b1, b2);
''')]),
    'a02-no-plus-one': ('95', 'the first pass writes the number itself, without the 1', None, [
        (MV, 'id = uint(gl_PrimitiveID) + 1u;', 'id = uint(gl_PrimitiveID);')]),
    'a03-no-minus-one': ('95', 'the second pass takes nothing off the id', None, [
        (MR, 'const uint   packed   = id - 1u;', 'const uint   packed   = id;'),
        (MR, 'return id == 0u ? kNoObject : (id - 1u) >> 8;', 'return id == 0u ? kNoObject : id >> 8;')]),
    'a04-no-one-at-all': ('95', 'no 1 added and none taken off', None, [
        (MV, 'id = uint(gl_PrimitiveID) + 1u;', 'id = uint(gl_PrimitiveID);'),
        (MR, 'const uint   packed   = id - 1u;', 'const uint   packed   = id;'),
        (MR, 'return id == 0u ? kNoObject : (id - 1u) >> 8;', 'return id == 0u ? kNoObject : id >> 8;')]),
    'a05-resolve-culled': ('95', "the second pass's pipeline with the builder's default cull mode", None, [
        (M, '''        .AddShader(ShaderPath("Shaders/resolve.frag"))
        .SetCullMode(Pipelines::CullMode::None)
''', '''        .AddShader(ShaderPath("Shaders/resolve.frag"))
''')]),
    'a06-id-sampled': ('95', 'the id read through the sampler, with texture()', None, [
        (MR, 'const uint  id    = texelFetch(ids, pixel, 0).r;',
             'const uint  id    = texture(ids, gl_FragCoord.xy / vec2(size)).r;')]),
    'a41-ids-never-fetched': ('95', "every id read through the sampler, with texture(): the pixel's and the outline's", None, [
        (MR, 'const uint  id    = texelFetch(ids, pixel, 0).r;',
             'const uint  id    = texture(ids, gl_FragCoord.xy / vec2(size)).r;'),
        (MR, 'ObjectOf(texelFetch(ids, there, 0).r)', 'ObjectOf(texture(ids, (vec2(there) + 0.5) / vec2(size)).r)')]),
    'a07-no-hand-over': ('95', 'no hand-over between the passes', None, [(M, HANDOVER, '')]),
    'a08-ids-not-sampled': ('95', 'the id target made without SAMPLED', None, [
        (M, '.AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)',
            '.AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)')]),
    'a09-id-sampler-linear': ('95', "the ids' sampler left linear, the builder's default", None, [(M, NEAREST, '')]),
    'a10-no-depth-test': ('95', 'the first pass without its depth test', None, [
        (M, '.SetDepthTest(true, VK_COMPARE_OP_LESS)', '.SetDepthTest(false, VK_COMPARE_OP_LESS)')]),
    'a11-other-camera': ('95', "the second pass puts the corners on the screen without the object's matrix", None, [
        (MR, 'const mat4   toClip   = camera.viewProjection * object.model;',
             'const mat4   toClip   = camera.viewProjection;')]),
    'a12-object-bits': ('95', 'the object taken from the upper 16 bits, not the upper 24', None, [
        (MR, 'const Object object   = objects[packed >> 8];', 'const Object object   = objects[packed >> 16];')]),
    'a13-no-outline': ('95', 'Step 13\'s state: no outline', 13, []),
    'a14-no-clamp': ('95', 'the outline reads past the edge of the target', None, [
        (MR, 'const ivec2 there = clamp(pixel + kAround[k], ivec2(0), size - 1);',
             'const ivec2 there = pixel + kAround[k];')]),
    'a15-no-geometry-feature': ('95', 'the device without geometryShader', None, [
        (M, '''        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
        .Require(&VkPhysicalDeviceFeatures::geometryShader);''',
            '''        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader);''')]),
    'a16-half-screen': ('95', 'the full-screen triangle over half the screen', None, [
        (MF, 'gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);', 'gl_Position = vec4(corner - 1.0, 0.0, 1.0);')]),
    'a17-implicit-level': ('95', 'the material sampled with texture(): the level left to the GPU', None, [
        (MR, 'textureLod(materials[nonuniformEXT(object.material)], uv * object.uvScale, 0.0).rgb;',
             'texture(materials[nonuniformEXT(object.material)], uv * object.uvScale).rgb;')]),
    'a18-outline-one-way': ('95', 'the outline looks to the right only', None, [
        (MR, 'for (int k = 0; k < 4; ++k)\n    {\n        const ivec2 there = clamp(',
             'for (int k = 0; k < 1; ++k)\n    {\n        const ivec2 there = clamp(')]),
    'a19-zero-not-tested': ('95', 'the second pass rebuilds a pixel whose id is 0', None, [
        (MR, '    if (id != 0u)\n    {\n        const uint   packed   = id - 1u;', '    if (true)\n    {\n        const uint   packed   = id - 1u;')]),
    # ---- App A: Lesson 90, mesh shaders ----
    'a20-one-meshlet-short': ('90', 'the launch one workgroup short of the meshlets', None, [
        (M, 'Functions().vkCmdDrawMeshTasksEXT(cb, meshletCount_, 1u, 1u);',
            'Functions().vkCmdDrawMeshTasksEXT(cb, meshletCount_ - 1u, 1u, 1u);')]),
    'a21-always-32': ('90', 'every meshlet written as 32 triangles, whatever its count', None, [
        (MM, 'SetMeshOutputsEXT(3u * meshlet.triangleCount, meshlet.triangleCount);', 'SetMeshOutputsEXT(96u, 32u);'),
        (MM, 'for (uint t = 0u; t < meshlet.triangleCount; ++t)', 'for (uint t = 0u; t < 32u; ++t)')]),
    'a22-id-not-written': ('90', "the mesh shader does not write its triangles' gl_PrimitiveID", None, [
        (MM, '''        // Nothing counts a mesh shader's triangles for it: the number the fragment shader reads is written here.
        gl_MeshPrimitivesEXT[t].gl_PrimitiveID = int((meshlet.object << 8) | triangle);
''', '')]),
    'a23-id-in-meshlet': ('90', "the triangle's number in its meshlet, not in the buffers", None, [
        (MM, 'gl_MeshPrimitivesEXT[t].gl_PrimitiveID = int((meshlet.object << 8) | triangle);',
             'gl_MeshPrimitivesEXT[t].gl_PrimitiveID = int((meshlet.object << 8) | t);')]),
    'a24-wound-backwards': ('90', "each triangle's three vertices named in the other order", None, [
        (MM, 'gl_PrimitiveTriangleIndicesEXT[t] = uvec3(3u * t, 3u * t + 1u, 3u * t + 2u);',
             'gl_PrimitiveTriangleIndicesEXT[t] = uvec3(3u * t, 3u * t + 2u, 3u * t + 1u);')]),
    'a25-no-mesh-feature': ('90', 'the device with the extension, without the meshShader feature', None, [
        (M, '''    features.RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
        .Require(&VkPhysicalDeviceFeatures::geometryShader);''',
            '''    features.RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
        .Require(&VkPhysicalDeviceFeatures::geometryShader);''')]),
    'a26-no-maintenance4': ('90', 'the device without maintenance4, whatever the SPIR-V needs', None, [
        (M, '''    if (MeshShading::NeedsMaintenance4(meshCode_->spirv))
        features.Require(&VkPhysicalDeviceVulkan13Features::maintenance4);
''', '')]),
    'a27-meshlets-not-advanced': ('90', "every meshlet of an object starts at the object's first triangle", None, [
        (M, 'meshlets.push_back({object, first + done, std::min(kMeshletTriangles, count - done), 0u});',
            'meshlets.push_back({object, first, std::min(kMeshletTriangles, count - done), 0u});')]),
    'a28-shared-vertices-count': ('90', 'the vertex count given as the triangle count: one vertex a triangle', None, [
        (MM, 'SetMeshOutputsEXT(3u * meshlet.triangleCount, meshlet.triangleCount);',
             'SetMeshOutputsEXT(meshlet.triangleCount, meshlet.triangleCount);')]),
    # ---- App A: Lesson 42, the bindless table ----
    'a30-number-not-slot': ('42', "an object given its material's number, not the place the allocator gave it", None, [
        (M, 'objects.push_back({model, materialSlots_[material], uvScale, {0u, 0u}});',
            'objects.push_back({model, material, uvScale, {0u, 0u}});')]),
    'a31-no-binding-flags': ('42', "the table's binding without the four flags", None, [
        (M, '                        .SetBindingFlags(Descriptors::RequiredBindingFlags())\n', '')]),
    'a32-no-runtime-array': ('42', 'the device without runtimeDescriptorArray', None, [
        (M, '''    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)''',
            '''    features.Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)''')]),
    'a33-no-nonuniform-feature': ('42', 'the device without shaderSampledImageArrayNonUniformIndexing', None, [
        (M, '''    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)''',
            '''    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)''')]),
    'a34-no-nonuniform': ('42', 'the index into the table without nonuniformEXT', None, [
        (MR, 'materials[nonuniformEXT(object.material)]', 'materials[object.material]')]),
    'a35-texture-left-in-transfer': ('42', 'a texture left in TRANSFER_DST_OPTIMAL after its upload', None, [
        (M, '''            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
''', '')]),
    'a36-table-too-small': ('42', 'a table with room for 4 textures', None, [
        ('Marbles.hpp', 'static constexpr uint32_t kTableCapacity = 16u;', 'static constexpr uint32_t kTableCapacity = 4u;')]),
    'a37-pool-not-update-after-bind': ('42', "the table's pool without UPDATE_AFTER_BIND", None, [
        (M, '                        .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT)\n', '')]),
    'a38-every-slot-zero': ('42', 'every texture written to place 0 of the table', None, [
        (M, 'VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, *slot)', 'VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0u)')]),
    'a39-no-uv-scale': ('42', "the object's texture coordinate without its uvScale", None, [
        (MR, 'uv * object.uvScale, 0.0).rgb;', 'uv, 0.0).rgb;')]),
    'a40-table-class': ('42', "Lesson 42's BindlessTable::Create asked for a table, on the framework's device", None, [
        (M, '''    if (auto made = Resources::SamplerBuilder().SetDebugName("materials").Build(Device()).MoveInto(textureSampler_); !made)
        return made;
''', '''    if (auto made = Resources::SamplerBuilder().SetDebugName("materials").Build(Device()).MoveInto(textureSampler_); !made)
        return made;
    if (auto table = Descriptors::BindlessTable::Create(Device(), kTableCapacity, 1u); !table)
        return table.GetError();
''')]),
    # ---- App B: this lesson's topic ----
    'b01-no-plus-one': ('95', 'the first pass writes the number itself, without the 1', None, [
        (PI, 'id = ((toy << 16) | uint(gl_PrimitiveID)) + 1u;', 'id = (toy << 16) | uint(gl_PrimitiveID);')]),
    'b02-no-minus-one': ('95', 'the second pass takes nothing off the id', None, [
        (PS, 'return id == 0u ? kNoToy : (id - 1u) >> 16;', 'return id == 0u ? kNoToy : id >> 16;'),
        (PS, 'shaded = ToyColour(mine) * Tone((id - 1u) & 0xffffu);', 'shaded = ToyColour(mine) * Tone(id & 0xffffu);'),
        (PS, 'const uint packed = pick.picked - 1u;', 'const uint packed = pick.picked;')]),
    'b03-toy-in-8-bits': ('95', 'the first pass puts the toy 8 bits up, the second pass reads it 16 bits up', None, [
        (PI, 'id = ((toy << 16) | uint(gl_PrimitiveID)) + 1u;', 'id = ((toy << 8) | uint(gl_PrimitiveID)) + 1u;')]),
    'b04-no-hand-over': ('95', 'no hand-over between the passes', None, [(P, HANDOVER, '')]),
    'b05-id-sampler-linear': ('95', "the ids' sampler left linear, the builder's default", None, [(P, NEAREST, '')]),
    'b06-no-geometry-feature': ('95', 'the device without geometryShader', None, [
        (P, '''    // gl_PrimitiveID read in a fragment shader declares SPIR-V's Geometry capability.
    features.Require(&VkPhysicalDeviceFeatures::geometryShader);
''', '')]),
    'b07-not-culled': ('95', "the first pass's pipeline with no culling, and no depth target", None, [
        (P, '.SetCullMode(Pipelines::CullMode::Back)', '.SetCullMode(Pipelines::CullMode::None)')]),
    'b08-no-rim-no-tiles': ('95', "Step 19's state: no rim, no tiles", 19, []),
    'b09-tiles-lowest-first': ('95', 'the tiles show the lowest bit first', None, [
        (PS, '((packed >> 16) >> uint(5 - tile) & 1u)', '((packed >> 16) >> uint(tile - 2) & 1u)'),
        (PS, '((packed & 0xffffu) >> uint(14 - tile) & 1u)', '((packed & 0xffffu) >> uint(tile - 7) & 1u)')]),
    'b10-tiles-with-the-one': ('95', 'the tiles show the id as read, the 1 not taken off', None, [
        (PS, 'const uint packed = pick.picked - 1u;', 'const uint packed = pick.picked;')]),
    'b11-whole-toy-white': ('95', 'the picked toy compared, not the picked id: the whole toy white', None, [
        (PS, 'if (id == pick.picked)', 'if (mine == theirs)')]),
    'b12-id-sampled': ('95', 'the id read through the sampler, with texture()', None, [
        (PS, 'const uint  id    = texelFetch(ids, pixel, 0).r;',
             'const uint  id    = texture(ids, gl_FragCoord.xy / vec2(size)).r;')]),
    'b39-ids-never-fetched': ('95', "every id read through the sampler, with texture(): the pixel's and the rim's", None, [
        (PS, 'const uint  id    = texelFetch(ids, pixel, 0).r;',
             'const uint  id    = texture(ids, gl_FragCoord.xy / vec2(size)).r;'),
        (PS, 'ToyOf(texelFetch(ids, there, 0).r)', 'ToyOf(texture(ids, (vec2(there) + 0.5) / vec2(size)).r)')]),
    'b13-rim-no-clamp': ('95', 'the rim reads past the edge of the target', None, [
        (PS, 'const ivec2 there = clamp(pixel + kAround[k], ivec2(0), size - 1);', 'const ivec2 there = pixel + kAround[k];')]),
    'b14-toy-not-flat': ('95', "the toy's number handed to the fragment shader without flat", None, [
        (PV, 'layout(location = 0) flat out uint toy;', 'layout(location = 0) out uint toy;'),
        (PI, 'layout(location = 0) flat in uint toy;', 'layout(location = 0) in uint toy;')]),
    'b15-zero-not-tested': ('95', 'the second pass colours a pixel whose id is 0 as a toy', None, [
        (PS, '    if (id != 0u)\n    {\n        shaded = ToyColour(mine)', '    if (true)\n    {\n        shaded = ToyColour(mine)')]),
    'b16-show-culled': ('95', "the second pass's pipeline with the builder's default cull mode", None, [
        (P, '''        .AddShader(ShaderPath("Shaders/show.frag"))
        .SetCullMode(Pipelines::CullMode::None)
''', '''        .AddShader(ShaderPath("Shaders/show.frag"))
''')]),
    # ---- App B: Lesson 26, ReadBack ----
    'b20-wrong-layout': ('26', 'ReadBack told the ids are in COLOR_ATTACHMENT_OPTIMAL', None, [
        (P, '                                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TargetExtent(), sizeof(uint32_t))',
            '                                        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, TargetExtent(), sizeof(uint32_t))')]),
    'b21-no-transfer-src': ('26', 'the id target made without TRANSFER_SRC', None, [
        (P, '.AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)',
            '.AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)')]),
    'b22-x-y-swapped': ('26', "the texel's place worked out with x and y swapped", None, [
        (P, PICK_INDEX, 'sizeof(uint32_t) * (size_t{pickX_} * TargetWidth() + pickY_)')]),
    'b23-texels-not-bytes': ('26', "the texel's place counted in texels, not in bytes", None, [
        (P, PICK_INDEX, '(size_t{pickY_} * TargetWidth() + pickX_)')]),
    'b24-rows-from-the-bottom': ('26', 'the rows counted from the bottom', None, [
        (P, PICK_INDEX, 'sizeof(uint32_t) * (size_t{TargetHeight() - 1u - pickY_} * TargetWidth() + pickX_)')]),
    'b25-read-before-submit': ('26', 'the ids read back before the frame is submitted', None, [
        (P, PICK_AFTER, '''    if (auto picked = Pick(frame.Index()); !picked)
        return picked;
    return frame.Submit(cb);
''')]),
    'b26-one-byte-a-texel': ('26', 'ReadBack told a texel is 1 byte', None, [
        (P, 'VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TargetExtent(), sizeof(uint32_t))',
            'VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TargetExtent(), 1u)')]),
    'b27-low-byte-only': ('26', 'one byte of the texel copied out, not its four', None, [
        (P, 'sizeof(picked_));\n    if (picked_ == 0u)', '1u);\n    if (picked_ == 0u)')]),
    # ---- App B: Lesson 83, indirect draws ----
    'b30-first-instance-zero': ('83', "every command's firstInstance 0", None, [
        (P, 'VkDrawIndexedIndirectCommand{dieIndices, 1u, 0u, 0, toy}', 'VkDrawIndexedIndirectCommand{dieIndices, 1u, 0u, 0, 0u}'),
        (P, 'VkDrawIndexedIndirectCommand{ballIndices, 1u, dieIndices, ballVertex, toy}',
            'VkDrawIndexedIndirectCommand{ballIndices, 1u, dieIndices, ballVertex, 0u}')]),
    'b31-draw-count-one': ('83', 'the call draws 1 command', None, [
        (P, 'vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, drawCount_, kStride);',
            'vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, 1u, kStride);')]),
    'b32-stride-16': ('83', "a stride of 16 bytes, VkDrawIndirectCommand's", None, [
        (P, 'constexpr uint32_t kStride      = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes',
            'constexpr uint32_t kStride      = sizeof(VkDrawIndirectCommand);')]),
    'b33-no-multi-draw': ('83', 'the device without multiDrawIndirect', None, [
        (P, '''    features.Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
        .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);''',
            '''    features.Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);''')]),
    'b34-no-first-instance-feature': ('83', 'the device without drawIndirectFirstInstance', None, [
        (P, '''    features.Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
        .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);''',
            '''    features.Require(&VkPhysicalDeviceFeatures::multiDrawIndirect);''')]),
    'b35-vertex-offset-zero': ('83', "the ball's command with a vertexOffset of 0", None, [
        (P, 'VkDrawIndexedIndirectCommand{ballIndices, 1u, dieIndices, ballVertex, toy}',
            'VkDrawIndexedIndirectCommand{ballIndices, 1u, dieIndices, 0, toy}')]),
    'b36-first-index-zero': ('83', "the ball's command with a firstIndex of 0", None, [
        (P, 'VkDrawIndexedIndirectCommand{ballIndices, 1u, dieIndices, ballVertex, toy}',
            'VkDrawIndexedIndirectCommand{ballIndices, 1u, 0u, ballVertex, toy}')]),
    'b37-not-an-indirect-buffer': ('83', 'the commands in a buffer without INDIRECT_BUFFER usage, the check not asked', None, [
        (P, '''    return Resources::HostBuffer(Device(), Allocator(), std::span<const VkDrawIndexedIndirectCommand>(commands), usage,
                                 "commands")''',
            '''    return Resources::HostBuffer(Device(), Allocator(), std::span<const VkDrawIndexedIndirectCommand>(commands),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "commands")''')]),
    'b38-index-type-16': ('83', 'the index buffer bound as 16-bit indices', None, [
        (P, 'indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);', 'indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT16);')]),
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
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
