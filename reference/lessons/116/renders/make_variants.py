#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines git apply ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

M = 'Meadow.cpp'; MS = 'Shaders/meadow.comp'; A = 'Asteroids.cpp'; AS = 'Shaders/asteroids.comp'
REFIT = ('    RecordUpdate(cb, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, grassGeometry_.geometry,\n'
         '                 grassGeometry_.range.primitiveCount, grass_);\n')
UPDATE = ('    RecordUpdate(cb, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, fieldGeometry_, static_cast<uint32_t>(records_.size()),\n'
          '                 field_);\n')
LEVELS_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                              VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
'''
TRACE_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
'''
SECONDS = 'const float seconds = static_cast<float>(frame.Index()) / kFramesPerSecond;'
WRITE_POINTS = ('    ShapeBlades(blades_, wind_, seconds, points_);\n'
                '    std::memcpy(vertices_->MappedData(), points_.data(), points_.size() * sizeof(glm::vec3));\n')
COPY_POINTS = '    std::memcpy(vertices_->MappedData(), points_.data(), points_.size() * sizeof(glm::vec3));\n'
COPY_RECORDS = ('    if (auto written = instances_->Write(std::as_bytes(std::span(records_)), recordsAt_); !written)\n'
                '        return written;\n')
FINAL_LAYOUT = ('    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,\n'
                '                               frame.Target().FinalLayout());\n')
PUSH_FLAG = '\n        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);'
PUSH_CHECK = ('    const auto problems = Descriptors::ValidatePushDescriptorLayout(builder.Desc(), '
              'Descriptors::MaxPushDescriptors(Device()));\n'
              '    if (!problems.empty())\n'
              '        return Failed(ErrorCode::NotSupported, "the push set layout: " + problems.front());\n')
PUSH = ('    if (auto pushed = Descriptors::PushDescriptors(Device(), cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), '
        '0u, writer);\n        !pushed)\n        return pushed;\n')
SCENE_WRITE = ('    writer.WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)\n'
               '        .WriteAccelerationStructure(1, field_.handle);\n')
COPY_CMD = '                vk.vkCmdCopyAccelerationStructureKHR(cb, &copy);\n'
COPY_BARRIER = '''            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR |
                                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        });
        !copied)'''
FREE_ORIGINALS = '''        vk.vkDestroyAccelerationStructureKHR(Device().Handle(), rock.built.handle, nullptr);
        rock.built.handle = VK_NULL_HANDLE;
        rock.built.storage.reset();
'''
READ = ('    const VkResult read = asked ? vkGetQueryPoolResults(Device().Handle(), pool, 0u, 3u, sizeof(results), results,\n'
        '                                                        sizeof(results[0]),\n'
        '                                                        VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT)\n')
SIZE_TYPE = 'VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR'
ROCK_USAGE = ('        const VkBufferUsageFlags usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |\n'
              '                                         VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;\n')
NORMAL = ('        const uint first    = 3u * uint(rayQueryGetIntersectionPrimitiveIndexEXT(query, true));\n'
          '        const vec3 a = frame.points[rock].p[frame.indices[rock].i[first]];\n'
          '        const vec3 b = frame.points[rock].p[frame.indices[rock].i[first + 1u]];\n'
          '        const vec3 c = frame.points[rock].p[frame.indices[rock].i[first + 2u]];\n'
          '        // Its normal, from the rock\'s own space to the world, turned to face the eye.\n'
          '        vec3 normal = normalize(mat3(rayQueryGetIntersectionObjectToWorldEXT(query, true)) * cross(b - a, c - a));\n')
NORMAL_CENTRE = ('        // Its normal, from the rock\'s own space to the world, turned to face the eye.\n'
                 '        const vec3 hit = rayQueryGetIntersectionObjectRayOriginEXT(query, true) +\n'
                 '                         rayQueryGetIntersectionTEXT(query, true) * rayQueryGetIntersectionObjectRayDirectionEXT(query, true);\n'
                 '        vec3 normal = normalize(mat3(rayQueryGetIntersectionObjectToWorldEXT(query, true)) * hit);\n')

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A: the lesson's own topic, the refit and the update.
    'a01-no-refit': ('116', 'the bottom level never refitted: no update of it in the frame', [(M, REFIT, '')]),
    'a02-no-top-level-update': ('116', 'the top level never updated: no update of it in the frame', [(M, UPDATE, '')]),
    'a03-points-not-copied': ('116', "the frame's new points made but never copied into the vertex buffer", [(M, COPY_POINTS, '')]),
    'a04-records-not-copied': ('116', "the leaf's new record made but never copied into the instance buffer", [(M, COPY_RECORDS, '')]),
    'a05-top-level-first': ('116', 'the top level updated first, then the bottom level refitted', [
        (M, REFIT + LEVELS_BARRIER + UPDATE, UPDATE + LEVELS_BARRIER + REFIT)]),
    'a06-meadow-built-without-allow-update': ('116', "the meadow's bottom level built without ALLOW_UPDATE", [
        (M, 'grassGeometry_.range.primitiveCount, kUpdatable, grass_);',
            'grassGeometry_.range.primitiveCount, VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR, grass_);')]),
    'a07-top-level-built-without-allow-update': ('116', 'the top level built without ALLOW_UPDATE', [
        (M, 'static_cast<uint32_t>(records_.size()), kUpdatable, field_);',
            'static_cast<uint32_t>(records_.size()), VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR, field_);')]),
    'a08-update-flags-differ': ('116', 'the updates made with ALLOW_UPDATE alone, not the flags the structures were built with', [
        (M, '    info.flags                     = structure.flags;',
            '    info.flags                     = VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;')]),
    'a09-update-without-source': ('116', "the updates' source structure not set", [
        (M, '    info.srcAccelerationStructure  = structure.handle;\n', '')]),
    'a10-rebuilt-every-frame': ('116', 'both levels built anew every frame, mode BUILD, in place of the updates', [
        (M, '    info.mode                      = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;\n'
            '    info.srcAccelerationStructure  = structure.handle;\n',
            '    info.mode                      = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;\n')]),
    'a11-no-barrier-between-levels': ('116', 'no barrier between the refit and the update of the top level', [
        (M, REFIT + LEVELS_BARRIER, REFIT)]),
    'a12-no-barrier-before-trace': ('116', 'no barrier between the update of the top level and the trace', [
        (M, UPDATE + TRACE_BARRIER, UPDATE)]),
    'a13-query-not-walked': ('116', 'the ray query started and never walked: no rayQueryProceedEXT', [
        (MS, '    while (rayQueryProceedEXT(query)) {}\n', '')]),
    # ---- App A: Lesson 37, the frame loop.
    'a14-time-always-0': ('37', "every frame at time 0: the frame's index not used", [(M, SECONDS, 'const float seconds = 0.f;')]),
    'a15-time-in-frames': ('37', "the frame's index taken as seconds, not divided by 24", [
        (M, SECONDS, 'const float seconds = static_cast<float>(frame.Index());')]),
    'a16-points-written-after-submit': ('37', "the frame's points written after the frame's submit, while the GPU may run it", [
        (M, WRITE_POINTS, ''),
        (M, '    vkEndCommandBuffer(cb);\n    return frame.Submit(cb);\n',
            '    vkEndCommandBuffer(cb);\n    auto submitted = frame.Submit(cb);\n' + WRITE_POINTS + '    return submitted;\n')]),
    'a17-target-not-to-final-layout': ('37', 'the target left in TRANSFER_DST_OPTIMAL, not taken to its final layout', [
        (M, FINAL_LAYOUT, '')]),
    # ---- App A: Lesson 32, push descriptors.
    'a18-layout-not-for-push': ('32', 'the set layout made without the push-descriptor flag', [(M, PUSH_FLAG, ';')]),
    'a19-layout-not-for-push-unchecked': ('32', "the same, without the app's ValidatePushDescriptorLayout", [
        (M, PUSH_FLAG, ';'), (M, PUSH_CHECK, '')]),
    'a20-pushed-to-set-1': ('32', 'the descriptors pushed as set 1; the layout has only set 0', [
        (M, 'pipeline_->Layout(), 0u, writer);', 'pipeline_->Layout(), 1u, writer);')]),
    'a21-no-push-descriptor-extension': ('32', 'the device made without VK_KHR_push_descriptor', [
        (M, '                 .RequireExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME)\n', '')]),
    'a22-pushed-on-the-first-frame-only': ('32', 'the descriptors pushed in the first frame only', [
        (M, PUSH, '    if (frame.Index() == 0u)\n' + PUSH.replace('\n    ', '\n        ').replace('    if (auto', '        if (auto', 1))]),
    'a23-scene-not-pushed': ('32', 'only the picture pushed: the top level left out of the push', [
        (M, SCENE_WRITE, '    writer.WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);\n')]),
    # ---- App B: the lesson's own topic, compaction (and the structures' memory, by hand).
    'b01-rocks-built-without-allow-compaction': ('116', 'the rocks built without ALLOW_COMPACTION', [
        (A, 'geometry.range.primitiveCount, kCompactable, rock.built);',
            'geometry.range.primitiveCount, VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, rock.built);')]),
    'b02-copies-not-recorded': ('116', 'the compacting copies never recorded: the compacted structures never written', [(A, COPY_CMD, '')]),
    'b03-copy-mode-clone': ('116', 'the copies made in mode CLONE, not COMPACT', [
        (A, 'VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR', 'VK_COPY_ACCELERATION_STRUCTURE_MODE_CLONE_KHR')]),
    'b04-originals-named': ('116', 'the top level built over the originals, which Compact has destroyed', [
        (A, '        desc.blas        = rocks_[rock].compacted.address;', '        desc.blas        = rocks_[rock].built.address;')]),
    'b05-originals-destroyed-first': ('116', 'the originals destroyed before the copies are recorded', [
        (A, '    if (auto copied = Commands::ImmediateSubmit(',
            '    for (Rock& rock : rocks_)\n        vk.vkDestroyAccelerationStructureKHR(Device().Handle(), rock.built.handle, nullptr);\n'
            '    if (auto copied = Commands::ImmediateSubmit('),
        (A, FREE_ORIGINALS, '        rock.built.handle = VK_NULL_HANDLE;\n        rock.built.storage.reset();\n')]),
    'b06-no-barrier-after-copies': ('116', 'no barrier after the compacting copies', [
        (A, COPY_BARRIER, '        });\n        !copied)')]),
    'b07-compacted-of-built-size': ('118', 'each compacted structure made on a buffer of the size as built', [
        (A, 'compactedBytes_[k], rocks_[k].compacted);', 'rocks_[k].built.bytes, rocks_[k].compacted);')]),
    'b08-originals-kept': ('118', 'the originals kept after compaction: their memory never given back', [
        (A, FREE_ORIGINALS, '')]),
    # ---- App B: Lesson 81, queries.
    'b09-pool-not-reset': ('81', 'the query pool never reset before the sizes are written', [
        (A, '        vkCmdResetQueryPool(cb, pool, 0u, 3u);\n', '')]),
    'b10-results-stride-8': ('81', 'the results read with a stride of 8 bytes: one value a query, with availability asked too', [
        (A, '                                                        sizeof(results[0]),\n',
            '                                                        sizeof(uint64_t),\n')]),
    'b11-results-32-bit': ('81', 'the results read without VK_QUERY_RESULT_64_BIT, into 64-bit values', [
        (A, 'VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT)', 'VK_QUERY_RESULT_WITH_AVAILABILITY_BIT)')]),
    'b12-availability-not-asked': ('81', 'the results read without VK_QUERY_RESULT_WITH_AVAILABILITY_BIT', [
        (A, 'VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT)', 'VK_QUERY_RESULT_64_BIT)')]),
    'b13-serialization-size': ('81', 'the pool and the command of the serialization-size type, not the compacted size', [
        (A, 'create.queryType  = ' + SIZE_TYPE, 'create.queryType  = VK_QUERY_TYPE_ACCELERATION_STRUCTURE_SERIALIZATION_SIZE_KHR'),
        (A, '                                                         ' + SIZE_TYPE + ', pool, 0u);',
            '                                                         VK_QUERY_TYPE_ACCELERATION_STRUCTURE_SERIALIZATION_SIZE_KHR, pool, 0u);')]),
    'b14-one-size-written': ('81', "only the first rock's size written: a count of 1", [
        (A, 'vk.vkCmdWriteAccelerationStructuresPropertiesKHR(cb, 3u, structures,', 'vk.vkCmdWriteAccelerationStructuresPropertiesKHR(cb, 1u, structures,')]),
    # ---- App B: Lesson 75, buffer device addresses.
    'b15-points-std430': ('75', "the points' block declared std430: a vec3 of 16 bytes where the CPU wrote 12", [
        (AS, 'layout(buffer_reference, scalar, buffer_reference_align = 4) readonly buffer Points',
             'layout(buffer_reference, std430, buffer_reference_align = 4) readonly buffer Points')]),
    'b16-rock-0-points-for-all': ('75', "rock 0's points' address pushed for all three rocks", [
        (A, '        constants.points[k]  = rocks_[k].pointsAddress;', '        constants.points[k]  = rocks_[0].pointsAddress;')]),
    'b17-rocks-without-address-usage': ('75', "the rocks' buffers made without SHADER_DEVICE_ADDRESS usage", [
        (A, ROCK_USAGE, '        const VkBufferUsageFlags usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;\n')]),
    'b18-no-scalar-layout-feature': ('75', 'the device made without the scalarBlockLayout feature', [
        (A, '\n                 .Require(&VkPhysicalDeviceVulkan12Features::scalarBlockLayout);', ';')]),
    'b19-indices-not-times-3': ('75', "the triangle's first index taken at its primitive index, not three times it", [
        (AS, 'const uint first    = 3u * uint(rayQueryGetIntersectionPrimitiveIndexEXT(query, true));',
             'const uint first    = uint(rayQueryGetIntersectionPrimitiveIndexEXT(query, true));')]),
    'b21-shares-not-pushed': ('116', "the shares never put in the push constants: every bar's share 0", [
        (A, '    constants.kept        = kept_;\n', '')]),
    'b22-shares-over-rock-0': ('116', "every rock's share divided by rock 0's built size", [
        (A, 'static_cast<float>(compactedBytes_[k]) / static_cast<float>(rock.built.bytes);',
            'static_cast<float>(compactedBytes_[k]) / static_cast<float>(rocks_[0].built.bytes);')]),
    'b20-normal-from-the-centre': ('116', "the normal taken from the rock's centre to the hit, not from the struck triangle", [
        (AS, NORMAL, NORMAL_CENTRE)]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        key = name[0]
        if key not in states:
            d = Path(tempfile.mkdtemp()) / key
            subprocess.run([sys.executable, UNMARK, str(ANSWER / key), str(d)], check=True, capture_output=True)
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
