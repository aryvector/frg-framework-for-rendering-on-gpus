#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

S = 'Sunflower.cpp'; SS = 'Shaders/sunflower.comp'; K = 'Skyline.cpp'; KS = 'Shaders/skyline.comp'
GREW = '    const bool grew = seeds != builtSeeds_;\n'
MODE = 'grew ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR,'
COPY_POINTS = '    std::memcpy(vertices_->MappedData(), points_.data(), points_.size() * sizeof(glm::vec3));\n'
LEVELS_BARRIER = '''    timer_->End(cb, 1u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                              VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
'''
TOP_BUILD = '''    RecordBuild(cb, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, fieldGeometry_, 1u,
                VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR, field_);
'''
A_TRACE_BARRIER = '''                VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR, field_);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
'''
TIMED = '''    timer_->Begin(cb, 1u);
    RecordBuild(cb, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, headGeometry_.geometry,
                headGeometry_.range.primitiveCount,
                grew ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR,
                head_);
    timer_->End(cb, 1u);
'''
READ_FIRST = '''    if (pending_)
        if (auto read = ReadLastFrame(); !read)
            return read;
'''
SUBMIT_A = '''    pending_ = Bar{grew ? Work::Rebuild : Work::Refit, seeds * kSides, std::nullopt};
    return frame.Submit(cb);
'''
B_BUILD = '''    RecordBuild(cb, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, slot.geometry, drones_, slot.drones);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
'''
B_BARRIER = '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);

    // The trace'''
SLOT = '    Slot& slot = slots_[ring_.SlotFor(frame.Index())];\n'
TOWER_TRANSFORM = ('        desc.transform   = Columns(glm::translate(glm::mat4(1.f), glm::vec3{tower.at.x, 0.5f * tower.height, tower.at.y}) *\n'
                   '                                   glm::scale(glm::mat4(1.f), glm::vec3{kTowerWidth, tower.height, kTowerWidth}));\n')
SETUP_BUILD = ('        if (auto built = BuildNow(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, slot.geometry, drones_, slot.drones); !built)\n'
               '            return built;\n')

VARIANTS = {
    # ---- App A: the lesson's own topic, rebuild or refit as the head grows.
    'a01-refit-after-growth': ('117', 'a head that has grown refitted, mode UPDATE, with the new count: only frame 0 rebuilt',
        [(S, MODE, 'index == 0u ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR,')]),
    'a02-rebuilt-every-frame': ('117', 'the head rebuilt every frame, mode BUILD, even when it only swirled',
        [(S, GREW, '    const bool grew = true;\n')]),
    'a03-first-count-kept': ('117', 'the geometry described every time for the first growth\'s seeds, not this frame\'s',
        [(S, 'DescribeSeeds(*vertices_, *indices_, seeds, headGeometry_)', 'DescribeSeeds(*vertices_, *indices_, growth_, headGeometry_)')]),
    'a04-points-not-copied': ('117', 'the frame\'s points placed but never copied into the vertex buffer',
        [(S, COPY_POINTS, '')]),
    'a05-sized-for-first-head': ('117', 'the bottom level made for the first growth\'s seeds, not the largest head',
        [(S, '    if (auto described = DescribeSeeds(*vertices_, *indices_, most, headGeometry_); !described)',
             '    if (auto described = DescribeSeeds(*vertices_, *indices_, growth_, headGeometry_); !described)')]),
    'a06-top-level-built-once': ('117', 'the top level built in frame 0 only, not after each frame\'s bottom level',
        [(S, TOP_BUILD, '    if (index == 0u)\n' + TOP_BUILD.replace('    RecordBuild', '        RecordBuild').replace('                VK_', '                    VK_'))]),
    'a07-no-allow-update': ('117', 'the head\'s bottom level made without ALLOW_UPDATE',
        [(S, '    VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;',
             '    VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;')]),
    'a08-refit-without-source': ('117', 'the refit\'s source structure not set',
        [(S, '        info.srcAccelerationStructure  = structure.handle;\n', '')]),
    # ---- App A: Lesson 115, structures built by hand and traced.
    'a09-no-barrier-between-levels': ('115', 'no barrier between the bottom level\'s build or refit and the top level\'s build',
        [(S, LEVELS_BARRIER, '    timer_->End(cb, 1u);\n')]),
    'a10-no-barrier-before-trace': ('115', 'no barrier between the top level\'s build and the trace',
        [(S, A_TRACE_BARRIER, '                VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR, field_);\n')]),
    'a11-no-bottom-level-address': ('115', 'the head\'s record made without the bottom level\'s address',
        [(S, '    desc.blas      = head_.address;\n', '')]),
    'a12-never-walked': ('115', 'the ray query started and never walked: no rayQueryProceedEXT',
        [(SS, '    while (rayQueryProceedEXT(query)) {}\n', '')]),
    'a13-stride-16': ('115', 'the points read with a stride of 16 bytes, where a point is 12',
        [(S, '    mesh.vertexStride  = sizeof(glm::vec3);', '    mesh.vertexStride  = 16u;')]),
    # ---- App A: Lesson 80, timestamps.
    'a14-timer-never-reset': ('80', 'the timer\'s queries never reset before they are written',
        [(S, '    timer_->Reset(cb);\n', '')]),
    'a15-begin-end-swapped': ('80', 'the bottom level\'s region ended before it begins: End, the work, then Begin',
        [(S, TIMED, TIMED.replace('    timer_->Begin(cb, 1u);\n', '@@').replace('    timer_->End(cb, 1u);\n', '    timer_->Begin(cb, 1u);\n').replace('@@', '    timer_->End(cb, 1u);\n'))]),
    'a16-read-before-submit': ('80', 'each frame\'s times read in the same frame, after recording and before the submit',
        [(S, READ_FIRST, ''),
         (S, SUBMIT_A, '    pending_ = Bar{grew ? Work::Rebuild : Work::Refit, seeds * kSides, std::nullopt};\n'
                       '    if (auto read = ReadLastFrame(); !read)\n        return read;\n    return frame.Submit(cb);\n')]),
    'a17-region-never-ended': ('80', 'the bottom level\'s region begun and never ended',
        [(S, TIMED, TIMED.replace('    timer_->End(cb, 1u);\n', ''))]),
    'a18-one-region': ('80', 'a timer of one region, where the frame uses two',
        [(S, 'Profiling::GpuTimer::Create(Device(), 2u, *props)', 'Profiling::GpuTimer::Create(Device(), 1u, *props)')]),
    'a19-no-validate-timings': ('80', 'every available region taken as a time, without ValidateTimings, with the region\'s two timestamps swapped',
        [(S, TIMED, TIMED.replace('    timer_->Begin(cb, 1u);\n', '@@').replace('    timer_->End(cb, 1u);\n', '    timer_->Begin(cb, 1u);\n').replace('@@', '    timer_->End(cb, 1u);\n')),
         (S, '        if (problems.empty())\n            bar.nanoseconds = *workTime;\n        else\n            said = problems.front();\n',
             '        bar.nanoseconds = *workTime;\n')]),
    'a20-build-scratch-for-refit': ('117', 'a refit given the build scratch, not the update scratch',
        [(S, '        info.scratchData.deviceAddress = structure.updateScratchAddress;\n',
             '        info.scratchData.deviceAddress = structure.buildScratchAddress;\n')]),
    # ---- App B: the lesson's own topic, a static and a dynamic top level.
    'b01-city-not-traced': ('117', 'the city\'s binding given this slot\'s drones: the towers never traced',
        [(K, '            .WriteAccelerationStructure(1, city_.handle)\n', '            .WriteAccelerationStructure(1, slots_[s].drones.handle)\n')]),
    'b02-drones-built-once': ('117', 'the drones\' top level built in Setup only, never rebuilt in a frame',
        [(K, B_BUILD, '')]),
    'b03-drones-reach-everything': ('117', 'the drones\' query as far as the city\'s, its hit drawn even behind a tower',
        [(KS, 'rayQueryInitializeEXT(droneRay, drones, gl_RayFlagsOpaqueEXT, 0xFF, kEye, 0.0, direction, nearest);',
              'rayQueryInitializeEXT(droneRay, drones, gl_RayFlagsOpaqueEXT, 0xFF, kEye, 0.0, direction, kReach);')]),
    'b04-city-rebuilt-every-frame': ('117', 'the city\'s top level rebuilt every frame too, as the drones\' is',
        [(K, B_BUILD, '    RecordBuild(cb, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, cityGeometry_, towers_, city_);\n' + B_BUILD)]),
    'b05-no-barrier-before-trace': ('117', 'no barrier between the drones\' build and the trace',
        [(K, B_BARRIER, '\n    // The trace')]),
    'b17-never-walked': ('117', 'the three ray queries started and never walked: no rayQueryProceedEXT',
        [(KS, '    while (rayQueryProceedEXT(cityRay)) {}\n', ''), (KS, '    while (rayQueryProceedEXT(droneRay)) {}\n', ''),
         (KS, '    while (rayQueryProceedEXT(trailRay)) {}\n', '')]),
    'b18-drones-not-walked': ('117', 'the drones\' ray query started and never walked; the other two walked',
        [(KS, '    while (rayQueryProceedEXT(droneRay)) {}\n', '')]),
    'b19-trail-reaches-everything': ('117', 'the trail\'s query as far as the city\'s, its hit drawn even behind a tower or a drone',
        [(KS, 'rayQueryInitializeEXT(trailRay, trail, gl_RayFlagsOpaqueEXT, 0xFF, kEye, 0.0, direction, nearest);',
              'rayQueryInitializeEXT(trailRay, trail, gl_RayFlagsOpaqueEXT, 0xFF, kEye, 0.0, direction, kReach);')]),
    'b21-no-barrier-in-setup': ('115', 'no barrier after a build in Setup',
        [(K, '''        RecordBuild(cb, type, geometry, primitives, structure);
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                  VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                                  VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR |
                                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
''', '        RecordBuild(cb, type, geometry, primitives, structure);\n')]),
    # ---- App B: Lesson 114, instances.
    'b06-custom-index-not-set': ('114', 'the towers\' custom index left 0',
        [(K, '        desc.customIndex = tower.colour;\n', '')]),
    'b07-row-by-row': ('114', 'the instances\' transforms copied row by row',
        [(K, '    std::copy_n(glm::value_ptr(m), 16, out.begin());', '    std::copy_n(glm::value_ptr(glm::transpose(m)), 16, out.begin());')]),
    'b08-not-scaled': ('114', 'the towers moved into place but never scaled: every tower the unit cube',
        [(K, TOWER_TRANSFORM, '        desc.transform   = Columns(glm::translate(glm::mat4(1.f), glm::vec3{tower.at.x, 0.5f * tower.height, tower.at.y}));\n')]),
    'b09-scale-after-move': ('114', 'the towers scaled after they are moved: scale x translate',
        [(K, TOWER_TRANSFORM, '        desc.transform   = Columns(glm::scale(glm::mat4(1.f), glm::vec3{kTowerWidth, tower.height, kTowerWidth}) *\n'
                              '                                   glm::translate(glm::mat4(1.f), glm::vec3{tower.at.x, 0.5f * tower.height, tower.at.y}));\n')]),
    'b10-instance-index': ('114', 'the shader colours by the instance\'s index among the records, not its custom index',
        [(KS, 'const uint c     = uint(rayQueryGetIntersectionInstanceCustomIndexEXT(cityRay, true)) % 4u;',
              'const uint c     = uint(rayQueryGetIntersectionInstanceIdEXT(cityRay, true)) % 4u;'),
         (KS, 'const uint  d      = uint(rayQueryGetIntersectionInstanceCustomIndexEXT(query, true)) % 6u;',
              'const uint  d      = uint(rayQueryGetIntersectionInstanceIdEXT(query, true)) % 6u;')]),
    # ---- App B: Lesson 37, the ring.
    'b11-one-slot': ('37', 'slot 0 for every frame: written, built and traced',
        [(K, SLOT, '    Slot& slot = slots_[0];\n')]),
    'b12-other-slots-set': ('37', 'the frame\'s slot built, but the other slot\'s set bound for the trace',
        [(K, '0, 1, &slot.set, 0, nullptr);', '0, 1, &slots_[ring_.SlotFor(frame.Index() + 1u)].set, 0, nullptr);')]),
    'b13-records-into-other-slot': ('37', 'the frame\'s records written into the other slot\'s buffer, the frame\'s slot built',
        [(K, '    if (auto written = WriteDrones(frame.Index(), slot); !written)',
             '    if (auto written = WriteDrones(frame.Index(), slots_[ring_.SlotFor(frame.Index() + 1u)]); !written)')]),
    'b14-one-records-buffer': ('37', 'both slots\' top levels built from slot 0\'s records buffer',
        [(K, '        if (auto described = DescribeInstances(*slot.records, slot.geometry, slot.recordsAt); !described)',
             '        if (auto described = DescribeInstances(*slots_[0].records, slot.geometry, slot.recordsAt); !described)')]),
    'b15-slots-not-built-in-setup': ('37', 'the slots\' top levels made in Setup but not built there',
        [(K, SETUP_BUILD, '')]),
    'b16-ring-of-one': ('37', 'a ring of one slot',
        [(K.replace('.cpp', '.hpp'), '    FRG::Presentation::FrameRing ring_{2u};', '    FRG::Presentation::FrameRing ring_{1u};')]),
    'b20-trail-binds-own-slot': ('37', 'each slot\'s set binds its own slot at binding 3, the trail\'s',
        [(K, '            .WriteAccelerationStructure(3, slots_[(s + 1u) % ring_.Slots()].drones.handle)\n',
             '            .WriteAccelerationStructure(3, slots_[s].drones.handle)\n')]),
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
