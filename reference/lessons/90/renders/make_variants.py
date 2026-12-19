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

C = 'Bunny.cpp'; T = 'Shaders/bunny.task'; M = 'Shaders/bunny.mesh'; F = 'Shaders/bunny.frag'
D = 'Meadow.cpp'; DH = 'Meadow.hpp'; U = 'Shaders/meadow.task'; V = 'Shaders/meadow.mesh'

ZERO = '''    if (gl_LocalInvocationIndex == 0u)
        kept = 0u;
    barrier();   // the count is 0 before anyone adds to it
'''
BEFORE_LAUNCH = '    barrier();   // every meshlet kept is counted and written before anyone reads the count\n'
KEEP = '    if (meshlet < view.meshletCount && InView(MeshletBound(meshlet)))\n'
# What the mesh shader needs to cull for itself: the task shader's bound and its test.
CULL_IN_MESH = '''
vec4 MeshletBound(uint m)
{
    uint  sphere = m / 18u, block = m % 18u;
    uint  i = (block / 6u) * kBlock, j = (block % 6u) * kBlock;
    vec3  middle = GridPoint(sphere, i + 2u, j + 2u);
    float radius = distance(middle, GridPoint(sphere, i, j));
    radius = max(radius, distance(middle, GridPoint(sphere, i, j + kBlock)));
    radius = max(radius, distance(middle, GridPoint(sphere, i + kBlock, j)));
    radius = max(radius, distance(middle, GridPoint(sphere, i + kBlock, j + kBlock)));
    return vec4(middle, radius);
}

bool InView(vec4 bound)
{
    mat4 rows = transpose(view.viewProjection);
    vec4 sides[4] = vec4[4](rows[3] + rows[0], rows[3] - rows[0], rows[3] + rows[1], rows[3] - rows[1]);
    for (int k = 0; k < 4; ++k)
        if (dot(sides[k], vec4(bound.xyz, 1.0)) < -bound.w * length(sides[k].xyz))
            return false;
    return true;
}

void main()
{
    uint meshlet = payload.meshlet[gl_WorkGroupID.x];   // this workgroup's number is a slot of the payload
    if (!InView(MeshletBound(meshlet)))
    {
        SetMeshOutputsEXT(0u, 0u);
        return;
    }
'''
WRITE_EACH_FRAME = '''    if (auto written = sceneBuffer_->Write(std::as_bytes(std::span<const Scene>(&scene_, 1u))); !written)
        return written;
    if (auto flushed = sceneBuffer_->Flush(); !flushed)
        return flushed;
'''
SET_WRITTEN = '''    Descriptors::DescriptorWriter()
        .WriteBuffer(0, sceneBuffer_->Handle(), 0, sizeof(Scene), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        .Update(Device(), set_);
'''
# name: (lesson, the mistake in words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A, this lesson: the task shader culls and launches, the mesh shader makes the meshlet ----
    'a01-slot-as-meshlet': ('90', 'the mesh shader takes its workgroup number, a slot, as its meshlet', [
        (M, 'uint meshlet = payload.meshlet[gl_WorkGroupID.x];', 'uint meshlet = gl_WorkGroupID.x;')]),
    'a02-launch-all-32': ('90', 'the task shader launches 32 mesh workgroups, not the count it kept', [
        (T, 'EmitMeshTasksEXT(kept, 1u, 1u);', 'EmitMeshTasksEXT(32u, 1u, 1u);')]),
    'a03-nothing-culled': ('90', 'every meshlet kept: no test against the view', [
        (T, KEEP, '    if (meshlet < view.meshletCount)\n')]),
    'a04-centre-alone': ('90', 'the meshlet\'s centre tested against the view, its radius ignored', [
        (T, '< -bound.w * length(sides[k].xyz))', '< 0.0)')]),
    'a05-culled-in-the-mesh-shader': ('90', 'every meshlet launched; the mesh shader tests it and makes an empty mesh for one out of view', [
        (T, KEEP, '    if (meshlet < view.meshletCount)\n'),
        (M, '''
void main()
{
    uint meshlet = payload.meshlet[gl_WorkGroupID.x];   // this workgroup's number is a slot of the payload
''', CULL_IN_MESH)]),
    'a06-no-barrier-before-the-launch': ('90', 'no barrier between the count and the launch', [(T, BEFORE_LAUNCH, '')]),
    'a07-no-barrier-after-the-zero': ('90', 'no barrier after the count is set to 0', [
        (T, ZERO, '    if (gl_LocalInvocationIndex == 0u)\n        kept = 0u;\n')]),
    'a08-no-barrier-at-all': ('90', 'no barrier at all', [
        (T, ZERO, '    if (gl_LocalInvocationIndex == 0u)\n        kept = 0u;\n'), (T, BEFORE_LAUNCH, '')]),
    'a09-zero-by-every-invocation': ('90', 'the count set to 0 by every invocation, and no barrier after it', [
        (T, ZERO, '    kept = 0u;\n')]),
    'a10-zero-by-the-last-invocation': ('90', 'the count set to 0 by invocation 31, and no barrier after it', [
        (T, ZERO, '    if (gl_LocalInvocationIndex == 31u)\n        kept = 0u;\n')]),
    'a11-plain-count': ('90', 'the slot from a plain addition, not atomicAdd', [
        (T, 'payload.meshlet[atomicAdd(kept, 1u)] = meshlet;', 'payload.meshlet[kept++] = meshlet;')]),
    'a12-never-launches': ('90', 'the task shader never calls EmitMeshTasksEXT', [
        (T, '\n    EmitMeshTasksEXT(kept, 1u, 1u);\n', '')]),
    'a13-workgroup-forgotten': ('90', 'the invocation\'s number alone taken as the meshlet, in every task workgroup', [
        (T, 'uint meshlet = group * 32u + gl_LocalInvocationIndex;', 'uint meshlet = gl_LocalInvocationIndex;')]),
    'a15-no-task-feature': ('90', 'the device made without the taskShader feature', [
        (C, '''        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::taskShader);''',
            '''        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader);''')]),
    'a16-no-set-mesh-outputs': ('90', 'the mesh shader never calls SetMeshOutputsEXT', [
        (M, '    SetMeshOutputsEXT(25u + 4u, triangles + 2u);\n', '')]),
    'a17-always-32-triangles': ('90', 'SetMeshOutputsEXT given 32 triangles for every block, a block at a pole too', [
        (M, 'SetMeshOutputsEXT(25u + 4u, triangles + 2u);', 'SetMeshOutputsEXT(25u + 4u, 32u + 2u);')]),
    # ---- App A, Lesson 89: the mesh pipeline's rules ----
    'a14-no-guard-past-the-end': ('89', 'no test of the meshlet\'s number against the count: 224 invocations for 198 meshlets', [
        (T, KEEP, '    if (InView(MeshletBound(meshlet)))\n')]),
    'a20-no-maintenance4': ('89', 'maintenance4 never asked for, whatever the SPIR-V declares', [
        (C, '''    if (maintenance4)
        features.Require(&VkPhysicalDeviceVulkan13Features::maintenance4);
''', '')]),
    'a21-push-constants-for-vertex': ('89', 'the push-constant range, and the push, for the VERTEX stage', [
        (C, '.AddPushConstantRange(MeshShading::PushConstantStages(stages_), 0u, sizeof(View))',
            '.AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(View))'),
        (C, 'vkCmdPushConstants(cb, pipeline_->Layout(), MeshShading::PushConstantStages(stages_), 0u, sizeof(View), &view_);',
            'vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(View), &view_);')]),
    'a22-launch-by-the-mesh-limits': ('89', 'SplitGroupCount told there is no task shader: the mesh limits', [
        (C, 'MeshShading::SplitGroupCount(groups, support.limits, true)', 'MeshShading::SplitGroupCount(groups, support.limits, false)')]),
    'a23-one-task-workgroup': ('89', 'one task workgroup launched, not seven', [
        (C, 'MeshShading::SplitGroupCount(groups, support.limits, true)', 'MeshShading::SplitGroupCount(1u, support.limits, true)')]),
    'a24-a-vertex-stage-too': ('89', 'the stages said to hold a vertex shader beside the task and mesh shaders', [
        (C, '    stages_.fragment = true;\n', '    stages_.fragment = true;\n    stages_.vertex   = true;\n')]),
    # ---- App A, Lesson 22: each triangle's vertices in order, and the provoking vertex ----
    'a30-colour-by-flat-vertices': ('22', 'the colour a flat output of the vertices, written at each triangle\'s first vertex', [
        (M, 'layout(location = 0) perprimitiveEXT out vec3 pColour[];', 'layout(location = 0) flat out vec3 pColour[];'),
        (M, 'pColour[gTriangles] = tint * (0.25 + 0.75 * max(dot(normal, kLight), 0.0));',
            'pColour[a] = tint * (0.25 + 0.75 * max(dot(normal, kLight), 0.0));'),
        (M, '    pColour[gTriangles] = cell;\n', '    pColour[25] = cell;\n'),
        (M, '    pColour[gTriangles + 1u] = cell;\n', ''),
        (F, 'layout(location = 0) perprimitiveEXT in vec3 pColour;', 'layout(location = 0) flat in vec3 pColour;')]),
    'a31-triangles-clockwise': ('22', 'each triangle\'s second and third vertex swapped: clockwise seen from outside', [
        (M, 'Triangle(a, b, d, tint);', 'Triangle(a, d, b, tint);'), (M, 'Triangle(d, b, c, tint);', 'Triangle(d, c, b, tint);')]),
    'a32-front-face-clockwise': ('22', 'the pipeline told that clockwise triangles are the front faces', [
        (C, 'Pipelines::FrontFace::CounterClockwise', 'Pipelines::FrontFace::Clockwise')]),
    'a33-normal-from-swapped-edges': ('22', 'the normal from the two edges in the other order: it points into the sphere', [
        (M, 'cross(gPoint[b] - gPoint[a], gPoint[c] - gPoint[a])', 'cross(gPoint[c] - gPoint[a], gPoint[b] - gPoint[a])')]),
    'a34-no-depth-test': ('90', 'the pipeline made without the depth test', [
        (C, '.SetDepthTest(true, VK_COMPARE_OP_LESS)', '.SetDepthTest(false)')]),
    'a35-cell-clockwise': ('22', 'the map cell\'s two triangles clockwise on the screen', [
        (M, 'uvec3(25u, 26u, 27u)', 'uvec3(25u, 27u, 26u)'), (M, 'uvec3(25u, 27u, 28u)', 'uvec3(25u, 28u, 27u)')]),
    # ---- App B, this lesson: the task shader's level of detail, the mesh shader's blades ----
    'b01-level-without-distance': ('90', 'every plot in view given level 2, whatever its distance', [
        (U, 'uint  lod  = away < 8.0 ? 0u : away < 24.0 ? 1u : away < 56.0 ? 2u : 3u;', 'uint  lod  = away < 0.0 ? 0u : 2u;')]),
    'b02-one-workgroup-a-plot': ('90', 'one mesh workgroup a plot, whatever its level: 16 blades, never 64', [
        (U, 'groups = lod == 3u ? 1u : 4u >> lod;', 'groups = 1u;')]),
    'b03-no-plot-culled': ('90', 'no test against the view: every plot of the field launches', [
        (U, 'if (InView(vec4(middle.x, 0.3, middle.y, 1.0)))', 'if (true)')]),
    'b04-one-piece-a-blade': ('90', 'every blade one triangle, whatever the level', [
        (V, 'uint pieces = 3u - min(lod, 2u);', 'uint pieces = 1u;')]),
    'b05-no-set-mesh-outputs': ('90', 'the mesh shader never calls SetMeshOutputsEXT', [
        (V, '''    SetMeshOutputsEXT(blades * (2u * pieces + 1u) + (first ? 4u : 0u) + (onMap ? 4u : 0u),
                      blades * (2u * pieces - 1u) + (first ? 2u : 0u) + (onMap ? 2u : 0u));
''', '')]),
    'b06-the-same-16-blades': ('90', 'every mesh workgroup of a plot makes blades 0 to 15', [
        (V, 'Blade(gl_WorkGroupID.x * 16u + b, corner, pieces, 1.0 + 0.8 * float(lod));',
            'Blade(b, corner, pieces, 1.0 + 0.8 * float(lod));')]),
    'b08-no-blades': ('90', 'the mesh shader makes no blade: the ground and the map alone', [
        (V, 'uint blades = lod == 3u ? 0u : 16u;', 'uint blades = 0u;')]),
    'b09-levels-8-16-32': ('90', 'the levels change at 8, 16 and 32 metres, each limit double the last, not at 8, 24 and 56', [
        (U, 'away < 8.0 ? 0u : away < 24.0 ? 1u : away < 56.0 ? 2u : 3u;', 'away < 8.0 ? 0u : away < 16.0 ? 1u : away < 32.0 ? 2u : 3u;')]),
    'b07-no-launch-for-a-culled-plot': ('90', 'a task workgroup whose plot is out of view returns without calling EmitMeshTasksEXT', [
        (U, '''        if (InView(vec4(middle.x, 0.3, middle.y, 1.0)))   // a sphere round the plot and its grass
        {''', '''        if (!InView(vec4(middle.x, 0.3, middle.y, 1.0)))
            return;
        {''')]),
    # ---- App B, Lesson 30: the uniform buffer, its set, and writing it ----
    'b10-uniform-written-once': ('30', 'the uniform buffer written in Setup alone: no frame writes its time', [
        (D, WRITE_EACH_FRAME, '')]),
    'b11-layout-for-the-task-stage-alone': ('30', 'the set layout\'s binding for the task stage alone, though the mesh shader reads it too', [
        (D, 'readers = VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT;', 'readers = VK_SHADER_STAGE_TASK_BIT_EXT;')]),
    'b12-set-never-written': ('30', 'the set allocated and bound, never written', [(D, SET_WRITTEN, '')]),
    'b13-layout-says-storage-buffer': ('30', 'the set layout says STORAGE_BUFFER; the shaders and the write say uniform', [
        (D, '.AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, readers)', '.AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, readers)')]),
    'b14-buffer-without-uniform-usage': ('30', 'the buffer made with storage usage, not uniform', [
        (D, 'VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "scene")', 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "scene")')]),
    'b15-set-not-bound': ('30', 'the set never bound before the draw', [
        (D, '    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);\n', '')]),
    'b16-eye-as-three-floats': ('30', 'the C++ block\'s eye a vec3: everything after it 4 bytes early, the block 92 bytes', [
        (DH, 'glm::vec4 eye;              ///< where the camera is; w is not used', 'glm::vec3 eye;'),
        (D, 'scene_.eye            = glm::vec4{kEye, 1.f};', 'scene_.eye            = kEye;')]),
    'b17-written-after-the-submit': ('30', 'each frame\'s time written after the frame is submitted: the frame draws with the time before', [
        (D, WRITE_EACH_FRAME + '\n', ''),
        (D, '    vkEndCommandBuffer(cb);\n    return frame.Submit(cb);\n',
            '    vkEndCommandBuffer(cb);\n    if (auto submitted = frame.Submit(cb); !submitted)\n        return submitted;\n'
            + WRITE_EACH_FRAME + '    return Ok();\n')]),
    # ---- App B, Lesson 89: the launch on two axes ----
    'b20-number-from-x-alone': ('89', 'the plot\'s number from gl_WorkGroupID.x alone, in a launch of two rows', [
        (U, 'uint plot   = gl_WorkGroupID.x + gl_WorkGroupID.y * gl_NumWorkGroups.x;', 'uint plot   = gl_WorkGroupID.x;')]),
    'b21-launch-in-one-row': ('89', 'all 81 920 task workgroups launched on x, without SplitGroupCount', [
        (D, 'launch_ = MeshShading::SplitGroupCount(kPlots, limits, true);', 'launch_ = {kPlots, 1u, 1u};')]),
    'b22-no-maintenance4': ('89', 'maintenance4 never asked for, whatever the SPIR-V declares', [
        (D, '''    if (MeshShading::NeedsMaintenance4(taskCode_->spirv) || MeshShading::NeedsMaintenance4(meshCode_->spirv))
        features.Require(&VkPhysicalDeviceVulkan13Features::maintenance4);
''', '')]),
    'b23-launch-by-the-mesh-limits': ('89', 'SplitGroupCount told there is no task shader: the mesh limits', [
        (D, 'MeshShading::SplitGroupCount(kPlots, limits, true)', 'MeshShading::SplitGroupCount(kPlots, limits, false)')]),
    # ---- App B, Lesson 90: an axis trusted only as far as Vulkan promises ----
    'b24-axis-not-capped': ('90', 'the x axis taken as the GPU reports it, not capped at the 65 535 Vulkan promises', [
        (D, '    limits.maxTaskWorkGroupCount[0] = std::min(limits.maxTaskWorkGroupCount[0], kAxisPromised);\n', ''),
        (D, 'constexpr uint32_t kAxisPromised  = 65535u; // task workgroups on one axis of a launch: what Vulkan promises every GPU\n', '')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        if name[0] not in states:
            d = Path(tempfile.mkdtemp()) / name[0]
            subprocess.run([sys.executable, UNMARK, str(ANSWER / name[0]), str(d)], check=True, capture_output=True)
            states[name[0]] = d
        src = states[name[0]] / 'Source'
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
