#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step, or after the step a variant names), as a unified diff that appvariants.py applies with `patch -p1` inside a copy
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

B = 'Belt.cpp'; CA = 'Shaders/cull.comp'
F = 'Forest.cpp'; CB = 'Shaders/cull.comp'; LV = 'Shaders/land.vert'; LF = 'Shaders/land.frag'

A_TEST = '''    for (int p = 0; p < 5; ++p)
        if (dot(frustum.planes[p].xyz, r.centre) + frustum.planes[p].w < -r.radius)
            return;
'''
A_SLOT = '''    uint slot = atomicAdd(drawCount, 1u);
    Shape s = shapes[r.shape];
    commands[slot] = Command(s.indexCount, 1u, s.firstIndex, s.vertexOffset, rock);
'''
A_FILL = '''    vkCmdFillBuffer(cb, count_->Handle(), 0u, sizeof(uint32_t), 0u);
'''
A_FILL_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
'''
A_DISPATCH = '''    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
'''
A_DRAW_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
'''
A_PLANES = '''    frustum_.planes = {Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
                       Plane(rows[3] - rows[1]), Plane(rows[3] - rows[2])};
'''
A_FEATURES = '''                 .Require(&VkPhysicalDeviceFeatures::depthClamp)
                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance)
                 .Require(&VkPhysicalDeviceVulkan12Features::drawIndirectCount);
'''
A_CALL = 'vkCmdDrawIndexedIndirectCount(cb, commands_->Handle(), 0u, count_->Handle(), 0u, kRocks, kStride);'
A_VIEWPORT = 'const VkViewport viewport{0.f, 0.f, static_cast<float>(TargetWidth()), static_cast<float>(kSceneHeight), 0.f, 1.f};'
A_SCISSOR = 'const VkRect2D   scissor{{0, 0}, {TargetWidth(), kSceneHeight}};'

B_TEST = '''    for (int p = 0; p < 6; ++p)
        if (dot(planes[p].xyz, centre) + planes[p].w < -radius)
            return;
'''
B_SLOT = '''    uint slot = atomicAdd(drawCount, 1u);
    commands[slot] = Command(mesh.indexCount, 1u, 0u, 0, tree);
'''
B_DRAW_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
'''
B_CAMERA = 'camera_ = Common::Perspective(glm::radians(50.f), 1.f, kFar, kNear) * Common::LookAt(kEye, kLookAt);'
B_STANDARD = 'camera_ = Common::Perspective(glm::radians(50.f), 1.f, kNear, kFar) * Common::LookAt(kEye, kLookAt);'
B_OVERHEAD = 'overhead_ = Common::Orthographic(-kHalf, kHalf, -kHalf, kHalf, 200.f, 1.f) *'
B_CLEAR = 'depth.clearValue.depthStencil = {0.f, 0u};'
B_COMPARE = '.SetDepthTest(true, VK_COMPARE_OP_GREATER_OR_EQUAL)'
B_MAIN_VIEWPORT = '''    beginRendering(VK_ATTACHMENT_LOAD_OP_CLEAR);
    frame.SetViewportAndScissor(cb);
'''
B_TURN = '''        if (!slots_.Release(slotOf_[use]))
            return Failed(ErrorCode::InvalidArgument, "a slot given back that was not in use");
        return AddMaterial(low, high).MoveInto(slotOf_[use]);
'''
B_GREY_PASS = '''    push({overhead_, slotOf_, kDot, 1u, 0u, 0u});
    vkCmdDrawIndexed(cb, treeIndices_, kTrees, 0u, 0, 0u);
'''
B_KEPT_PASS = '''    push({overhead_, slotOf_, kDot, 0u, 0u, 0u});
    vkCmdDrawIndexedIndirectCount(cb, commands_->Handle(), 0u, count_->Handle(), 0u, kTrees, kStride);
'''

# name: (lesson, words, step or None for the last, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: this lesson's topic ----
    'a01-centre-only': ('85', 'the centre tested, not the sphere: culled as soon as the centre is outside a plane', None, [
        (CA, '< -r.radius)', '< 0.0)')]),
    'a02-nothing-culled': ('85', 'no test: every rock is kept', None, [(CA, A_TEST, '')]),
    'a03-radius-twice': ('85', 'the sphere tested with twice its radius', None, [(CA, '< -r.radius)', '< -2.0 * r.radius)')]),
    'a04-planes-not-scaled': ('85', "the planes not scaled to a normal of length 1: the sum is not a distance", None, [
        (B, '    return row / glm::length(glm::vec3(row));', '    return row;')]),
    'a05-slot-as-first-instance': ('85', "the command's firstInstance the slot, not the rock", None, [
        (CA, 's.vertexOffset, rock);', 's.vertexOffset, slot);')]),
    'a06-no-atomic': ('85', 'the slot read from the count and the count written back, no atomicAdd', None, [
        (CA, '    uint slot = atomicAdd(drawCount, 1u);\n', '    uint slot = drawCount;\n    drawCount = slot + 1u;\n')]),
    'a07-every-rock-a-command': ('85', 'every rock takes a slot; a culled one writes an instance count of 0', None, [
        (CA, A_TEST + A_SLOT, '''    uint instances = 1u;
    for (int p = 0; p < 5; ++p)
        if (dot(frustum.planes[p].xyz, r.centre) + frustum.planes[p].w < -r.radius)
            instances = 0u;
    uint slot = atomicAdd(drawCount, 1u);
    Shape s = shapes[r.shape];
    commands[slot] = Command(s.indexCount, instances, s.firstIndex, s.vertexOffset, rock);
''')]),
    'a08-no-fill': ('85', 'the count never set back to 0: no fill, nor its barrier', None, [(B, A_FILL + A_FILL_BARRIER, '')]),
    'a09-fill-after-dispatch': ('85', 'the fill recorded after the dispatch, the barriers where they were', None, [
        (B, A_FILL, ''), (B, A_DISPATCH, A_DISPATCH + A_FILL)]),
    'a10-no-barrier-after-fill': ('85', 'no barrier from the fill to the culling shader', None, [(B, A_FILL_BARRIER, '')]),
    'a11-no-barrier-to-draw': ('85', 'no barrier from the culling shader to the draw and the tally', None, [(B, A_DRAW_BARRIER, '')]),
    'a12-barrier-from-clear': ('85', "the fill's barrier from the CLEAR stage, not ALL_TRANSFER", None, [
        (B, 'Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,', 'Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT,')]),
    'a13-one-group': ('55', 'one group dispatched, not the eight DispatchFor gives', None, [
        (B, A_DISPATCH, '    vkCmdDispatch(cb, 1u, 1u, 1u);\n')]),
    'a14-far-not-tested': ('85', 'four planes: the far plane left out', None, [
        (B, A_PLANES, '''    frustum_.planes = {Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
                       Plane(rows[3] - rows[1]), Plane(rows[3] - rows[1])};
''')]),
    'a15-barrier-to-draw-only': ('85', "the barrier after the culling names the draw's read alone, not the tally's vertex shader", None, [
        (B, A_DRAW_BARRIER, '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
''')]),
    # ---- App A: Lesson 24, the camera's volume, the viewport, depth clamp ----
    'a20-near-tested': ('24', "the near plane tested too, as if nothing nearer could be drawn", None, [
        (B, A_PLANES, '''    frustum_.planes = {Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
                       Plane(rows[3] - rows[1]), Plane(rows[3] - rows[2])};
    frustum_.near = Plane(rows[2]);
'''),
        ('Belt.hpp', '        std::array<glm::vec4, 5> planes;   ///< left, right, top, bottom, far: xyz a normal pointing in, w a distance\n',
         '        std::array<glm::vec4, 5> planes;   ///< left, right, top, bottom, far: xyz a normal pointing in, w a distance\n        glm::vec4 near;\n'),
        (CA, '    vec4 planes[5];   // left, right, top, bottom, far: xyz the normal, pointing in; w the distance\n',
         '    vec4 planes[5];   // left, right, top, bottom, far: xyz the normal, pointing in; w the distance\n    vec4 near;\n'),
        (CA, A_TEST, A_TEST + '    if (dot(frustum.near.xyz, r.centre) + frustum.near.w < -r.radius)\n        return;\n')]),
    'a21-no-depth-clamp': ('24', 'the pipeline without depth clamp', None, [(B, '        .SetDepthClamp(true)\n', '')]),
    'a22-clamp-feature-not-asked': ('24', 'depth clamp in the pipeline, the depthClamp feature not asked of the device', None, [
        (B, '                 .Require(&VkPhysicalDeviceFeatures::depthClamp)\n', '')]),
    'a23-aspect-of-target': ('24', "the projection's aspect the target's, 512 / 512, not the viewport's", None, [
        (B, 'const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(kSceneHeight);',
         'const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());')]),
    'a24-viewport-whole-target': ('24', "the scene drawn through the whole target's viewport and scissor", None, [
        (B, '    vkCmdSetViewport(cb, 0u, 1u, &viewport);\n    vkCmdSetScissor(cb, 0u, 1u, &scissor);\n', '    frame.SetViewportAndScissor(cb);\n'),
        (B, '    ' + A_VIEWPORT + '\n', ''), (B, '    ' + A_SCISSOR + '\n', '')]),
    'a25-depth-range-turned': ('24', "the viewport's depth range turned round, 1 to 0", None, [
        (B, 'static_cast<float>(kSceneHeight), 0.f, 1.f};', 'static_cast<float>(kSceneHeight), 1.f, 0.f};')]),
    # ---- App A: Lesson 83, the pool and the indirect call ----
    'a30-vertex-offset-zero': ('83', "every command's vertexOffset 0", None, [
        (CA, 's.firstIndex, s.vertexOffset, rock);', 's.firstIndex, 0, rock);')]),
    'a31-first-index-zero': ('83', "every command's firstIndex 0", None, [
        (CA, 'Command(s.indexCount, 1u, s.firstIndex,', 'Command(s.indexCount, 1u, 0u,')]),
    'a32-not-indexed-call': ('83', 'the indexed commands read by vkCmdDrawIndirectCount', None, [
        (B, A_CALL, A_CALL.replace('vkCmdDrawIndexedIndirectCount', 'vkCmdDrawIndirectCount'))]),
    'a33-stride-16': ('83', 'a stride of 16 bytes, the size of the command that is not indexed', None, [
        (B, A_CALL, A_CALL.replace('kRocks, kStride', 'kRocks, 16u'))]),
    'a34-no-count-feature': ('83', 'the device without drawIndirectCount', None, [
        (B, A_FEATURES, A_FEATURES.replace('''
                 .Require(&VkPhysicalDeviceVulkan12Features::drawIndirectCount);''', ';'))]),
    'a35-no-indirect-usage': ('83', 'the commands without the indirect usage', None, [
        (B, '.AddUsage(VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)\n                        .SetDebugName("commands")',
         '.AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)\n                        .SetDebugName("commands")')]),
    'a36-max-draw-count-64': ('83', 'a maxDrawCount of 64', None, [(B, A_CALL, A_CALL.replace('0u, kRocks, kStride', '0u, 64u, kStride'))]),
    'a37-no-first-instance-feature': ('83', 'the device without drawIndirectFirstInstance', None, [
        (B, '                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance)\n', '')]),
    'a38-count-no-indirect-usage': ('83', 'the count without the indirect usage', None, [
        (B, '''VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT,''', '''VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT,''')]),
    'a39-cpu-draws-kept': ('83', "Step 12's state: the culling runs, and the CPU still draws all 512 rocks", 12, []),
    'a41-no-multi-draw-feature': ('83', 'the device without multiDrawIndirect', None, [
        (B, '                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)\n', '')]),
    'a42-first-instance-not-checked': ('83', "the device without drawIndirectFirstInstance, and the app's own check of it left out", None, [
        (B, '                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance)\n', ''),
        (B, '''    if (!limits.drawIndirectFirstInstance)
        return Failed(ErrorCode::NotSupported,
                      "each command's firstInstance is its rock: drawIndirectFirstInstance is needed");
''', '')]),
    'a43-planet-first-instance-zero': ('83', "the planet's own draw with a first instance of 0", None, [
        (B, 'vkCmdDrawIndexed(cb, planet.indexCount, 1u, planet.firstIndex, planet.vertexOffset, kPlanet);',
         'vkCmdDrawIndexed(cb, planet.indexCount, 1u, planet.firstIndex, planet.vertexOffset, 0u);')]),
    # ---- App A: the tally ----
    'a45-tally-no-depth-format': ('21', "the tally's pipeline without the depth buffer's format", None, [
        (B, '''        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(false)
''', '''        .SetDepthTest(false)
''')]),
    'a46-tally-in-scene-viewport': ('24', "the tally drawn through the scene's viewport, 512 x 480", None, [
        (B, '''    frame.SetViewportAndScissor(cb);
    tally_->Bind(cb);
''', '''    tally_->Bind(cb);
''')]),
    # ---- App A: the depth test (Lesson 21), which the order of the slots needs ----
    'a40-no-depth-test': ('21', 'the rocks drawn with no depth test', None, [
        (B, '        .SetDepthTest(true, VK_COMPARE_OP_LESS)\n        .SetDepthWrite(true)\n        .AddDescriptorSetLayout(*setLayout_)\n        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT',
         '        .SetDepthTest(false)\n        .SetDepthWrite(false)\n        .AddDescriptorSetLayout(*setLayout_)\n        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT')]),

    # ---- App B: this lesson's topic ----
    'b01-centre-only': ('85', 'the centre tested, not the sphere', None, [(CB, '< -radius)', '< 0.0)')]),
    'b02-nothing-culled': ('85', 'no test: every tree is kept', None, [(CB, B_TEST, '')]),
    'b03-slot-as-first-instance': ('85', "the command's firstInstance the slot, not the tree", None, [
        (CB, '1u, 0u, 0, tree);', '1u, 0u, 0, slot);')]),
    'b04-no-fill': ('85', 'the count never set back to 0: no fill, nor its barrier', None, [
        (F, A_FILL + A_FILL_BARRIER, '')]),
    'b05-no-barrier-to-draw': ('85', 'no barrier from the culling shader to the draws', None, [(F, B_DRAW_BARRIER, '')]),
    'b06-kept-before-grey': ('85', 'the map: the kept trees drawn first, the grey ones over them', None, [
        (F, B_GREY_PASS + B_KEPT_PASS, B_KEPT_PASS + B_GREY_PASS)]),
    'b07-map-with-camera-planes-off': ('85', "the map's ground drawn without the planes' test: no wedge", None, [
        (F, 'push({overhead_, slotOf_, kDot, 0u, 1u, 0u});', 'push({overhead_, slotOf_, kDot, 0u, 0u, 0u});')]),
    'b08-foot-as-centre': ('85', "the sphere's centre the tree's foot, not its middle", None, [
        (CB, 'vec3  centre = t.foot + vec3(0.0, 0.5 * t.height, 0.0);', 'vec3  centre = t.foot;')]),
    'b09-map-depth-kept': ('85', "the map drawn on the picture's depth: the second rendering loads the depth, the first stores it", None, [
        (F, 'depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;', 'depth.loadOp                  = colourLoad;'),
        (F, 'depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;', 'depth.storeOp                 = VK_ATTACHMENT_STORE_OP_STORE;')]),
    'b10-greater-on-the-map': ('85', "the test GREATER, not GREATER_OR_EQUAL: a kept tree's second copy never passes", None, [
        (F, B_COMPARE, '.SetDepthTest(true, VK_COMPARE_OP_GREATER)')]),
    'b11-planes-of-standard-depth': ('85', "the far plane written as row 3 plus row 2, OpenGL's near plane", None, [
        (F, 'Plane(rows[3] - rows[1]), Plane(rows[2]),           Plane(rows[3] - rows[2])};',
         'Plane(rows[3] - rows[1]), Plane(rows[3] + rows[2]), Plane(rows[3] - rows[2])};')]),
    'b12-wedge-turned': ('85', "the map's fragment shader tests the planes the wrong way round: inside when the sum is below 0", None, [
        (LF, 'dot(planes[p].xyz, world) + planes[p].w >= 0.0;', 'dot(planes[p].xyz, world) + planes[p].w < 0.0;')]),
    'b13-all-trees-coloured': ('85', "the map's coloured trees drawn by the CPU's own draw of all 512, not by the culling's commands", None, [
        (F, B_KEPT_PASS, '''    push({overhead_, slotOf_, kDot, 0u, 0u, 0u});
    vkCmdDrawIndexed(cb, treeIndices_, kTrees, 0u, 0, 0u);
''')]),
    'b14-no-atomic': ('85', 'the slot read from the count and the count written back, no atomicAdd', None, [
        (CB, '    uint slot = atomicAdd(drawCount, 1u);\n', '    uint slot = drawCount;\n    drawCount = slot + 1u;\n')]),
    # ---- App B: Lesson 41, the table's slots ----
    'b20-use-as-slot': ('41', "the vertex shader takes the use's number for the slot, not the slot the app pushed", None, [
        (LV, '    slot = draw.slots[use];\n', '    slot = use;\n')]),
    'b21-slot-not-taken': ('41', "a season's new material added, its new slot not kept: the old slot is still pushed", None, [
        (F, '        return AddMaterial(low, high).MoveInto(slotOf_[use]);', '''        uint32_t ignored = 0u;
        return AddMaterial(low, high).MoveInto(ignored);''')]),
    'b22-written-to-old-row': ('41', "a season's new colours written into the row just given back, the new slot pushed", None, [
        (F, B_TURN, '''        const uint32_t old = slotOf_[use];
        if (!slots_.Release(old))
            return Failed(ErrorCode::InvalidArgument, "a slot given back that was not in use");
        const std::optional<uint32_t> slot = slots_.Acquire();
        if (!slot)
            return Failed(ErrorCode::OutOfMemory, "the table of materials is full");
        slotOf_[use] = *slot;
        const Material material{Common::Colour::FromHex(low).AsVec4(), Common::Colour::FromHex(high).AsVec4()};
        return materials_->Write(std::as_bytes(std::span<const Material>(&material, 1u)), old * sizeof(Material));
''')]),
    'b23-no-end-frame': ('41', 'EndFrame never called', None, [
        (F, '    slots_.EndFrame();\n', '')]),
    'b24-never-released': ('41', 'a material that changes never gives its slot back', None, [
        (F, B_TURN, '        return AddMaterial(low, high).MoveInto(slotOf_[use]);\n')]),
    'b25-no-frames-in-flight': ('41', 'the allocator made for 0 frames in flight: a slot given back is free at once', None, [
        (F, 'slots_(kTableSize, 1u)', 'slots_(kTableSize, 0u)')]),
    'b26-row-not-written': ('41', "a season's new material takes a slot, and its colours are never written into that row", None, [
        (F, '        return AddMaterial(low, high).MoveInto(slotOf_[use]);', '''        const std::optional<uint32_t> slot = slots_.Acquire();
        if (!slot)
            return Failed(ErrorCode::OutOfMemory, "the table of materials is full");
        slotOf_[use] = *slot;
        return Ok();''')]),
    'b27-reused-in-place': ('41', "no allocator at a change: the new colours written over the old row, which the frame being drawn reads", None, [
        (F, B_TURN, '''        const Material material{Common::Colour::FromHex(low).AsVec4(), Common::Colour::FromHex(high).AsVec4()};
        return materials_->Write(std::as_bytes(std::span<const Material>(&material, 1u)), slotOf_[use] * sizeof(Material));
''')]),
    'b28-season-before-submit': ('41', "the next season made ready before the frame is recorded, not after it is submitted", None, [
        (F, '''    if (auto submitted = frame.Submit(cb); !submitted)
        return submitted;
    // While that frame is drawn, the next frame's season: spring, summer, autumn, winter, and round again.
    return TurnSeason(static_cast<uint32_t>((frame.Index() + 1u) % kYear.size()));
''', '''    return frame.Submit(cb);
'''),
        (F, '''    slots_.EndFrame();

''', '''    slots_.EndFrame();
    if (auto turned = TurnSeason(static_cast<uint32_t>((frame.Index() + 1u) % kYear.size())); !turned)
        return turned;

''')]),
    # ---- App B: Lesson 43, depth reversed ----
    'b30-standard-depth': ('43', 'standard depth: the projection as it was, cleared to 1, LESS_OR_EQUAL', None, [
        (F, B_CAMERA, B_STANDARD), (F, B_OVERHEAD, B_OVERHEAD.replace('200.f, 1.f', '1.f, 200.f')),
        (F, B_CLEAR, 'depth.clearValue.depthStencil = {1.f, 0u};'), (F, B_COMPARE, '.SetDepthTest(true, VK_COMPARE_OP_LESS_OR_EQUAL)')]),
    'b31-reversed-by-viewport': ('43', "the projection standard, the picture's viewport with the depth range 1 to 0", None, [
        (F, B_CAMERA, B_STANDARD),
        (F, B_MAIN_VIEWPORT, '''    beginRendering(VK_ATTACHMENT_LOAD_OP_CLEAR);
    const VkViewport turned{0.f, 0.f, static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight()), 1.f, 0.f};
    const VkRect2D   whole = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &turned);
    vkCmdSetScissor(cb, 0u, 1u, &whole);
''')]),
    'b32-cleared-to-one': ('43', 'the depth buffer cleared to 1', None, [(F, B_CLEAR, 'depth.clearValue.depthStencil = {1.f, 0u};')]),
    'b33-test-not-turned': ('43', 'the projection reversed, the buffer cleared to 1 and the test LESS_OR_EQUAL as before', None, [
        (F, B_CLEAR, 'depth.clearValue.depthStencil = {1.f, 0u};'), (F, B_COMPARE, '.SetDepthTest(true, VK_COMPARE_OP_LESS_OR_EQUAL)')]),
    'b34-depth-16-bits': ('43', 'the depth buffer D16_UNORM: reversed depth in 16 bits of fixed point', None, [
        (F, 'constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;', 'constexpr VkFormat kDepthFormat = VK_FORMAT_D16_UNORM;')]),
    'b35-depth-24-bits': ('43', 'the depth buffer X8_D24_UNORM_PACK32: reversed depth in 24 bits of fixed point', None, [
        (F, 'constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;', 'constexpr VkFormat kDepthFormat = VK_FORMAT_X8_D24_UNORM_PACK32;')]),
    'b36-standard-depth-24-bits': ('43', 'standard depth in X8_D24_UNORM_PACK32', None, [
        (F, B_CAMERA, B_STANDARD), (F, B_OVERHEAD, B_OVERHEAD.replace('200.f, 1.f', '1.f, 200.f')),
        (F, B_CLEAR, 'depth.clearValue.depthStencil = {1.f, 0u};'), (F, B_COMPARE, '.SetDepthTest(true, VK_COMPARE_OP_LESS_OR_EQUAL)'),
        (F, 'constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;', 'constexpr VkFormat kDepthFormat = VK_FORMAT_X8_D24_UNORM_PACK32;')]),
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
