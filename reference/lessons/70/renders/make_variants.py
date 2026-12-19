#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines git apply ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

# name: (topic, words, [(file under Source/, old, new), ...])
A = 'Clouds.cpp'; AC = 'Shaders/clouds.comp'; B = 'Relay.cpp'; BC = 'Shaders/relay.comp'
SKY_WAIT = '                             .AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CloudsWritten(k))\n'
CLOUDS_SIGNAL = '.AddSignal(timeline_->Handle(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, CloudsWritten(k))'
VARIANTS = {
    # Lesson 70: the semaphore between the two sides.
    'a01-sky-waits-for-nothing': ('70', 'the sky\'s submission waits for nothing', [(A, SKY_WAIT, '')]),
    'a02-sky-waits-at-colour-output': ('70', 'the sky waits for the clouds at COLOR_ATTACHMENT_OUTPUT, a stage after the '
                                       'fragment shader that reads them', [
        (A, '.AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,',
            '.AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,')]),
    'a03-clouds-signal-at-vertex-shader': ('70', 'the clouds\' submission signals at VERTEX_SHADER, a stage no dispatch '
                                           'runs at', [
        (A, CLOUDS_SIGNAL, '.AddSignal(timeline_->Handle(), VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, CloudsWritten(k))')]),
    'a04-sky-waits-for-1': ('70', 'the sky waits for the value 1 in every frame, not for this frame\'s clouds', [
        (A, 'VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CloudsWritten(k))', 'VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 1u)')]),
    'a05-barrier-instead-of-semaphore': ('70', 'no wait: a barrier at the start of the sky\'s command buffer instead, '
                                         'from the clouds\' write to the fragment shader\'s read', [
        (A, SKY_WAIT, ''),
        (A, '    const VkCommandBuffer cb = skyCb_.Handle();\n',
            '    const VkCommandBuffer cb = skyCb_.Handle();\n'
            '    Record(cb, Whole(clouds_->Handle(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                     VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,\n'
            '                     VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL));\n')]),
    'a06-no-host-wait': ('70', 'the host does not wait for the last frame\'s sky before it records again', [
        (A, '    if (auto waited = timeline_->WaitFor(SkyDrawn(k - 1u)); !waited)\n        return waited;\n', '')]),
    # Lesson 59: the timeline.
    'a07-clouds-signal-1-every-frame': ('59', 'the clouds signal the value 1 in every frame', [
        (A, CLOUDS_SIGNAL, '.AddSignal(timeline_->Handle(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 1u)')]),
    'a08-no-timeline-feature': ('59', 'the device made without the timelineSemaphore feature', [
        (A, 'features.GraphicsOperations().ComputeOperations().AsyncCompute().Require(\n'
            '                 &VkPhysicalDeviceTimelineSemaphoreFeatures::timelineSemaphore);',
            'features.GraphicsOperations().ComputeOperations().AsyncCompute();')]),
    # Lesson 59: submissions of your own.
    'a09-clouds-not-in-submission': ('59', 'the clouds\' command buffer recorded but not added to its submission', [
        (A, '                             .AddCommandBuffer(cloudsCb_.Handle())\n', '')]),
    'a10-compute-pool-family-1': ('59', 'the compute side\'s pool made for queue family 1, not its queue\'s', [
        (A, '                        .SetQueueFamily(computeQueue_->FamilyIndex())',
            '                        .SetQueueFamily(computeQueue_->FamilyIndex() + 1u)')]),
    'a11-pools-not-resettable': ('59', 'both pools made with SetResettable(false)', [
        (A, '                        .SetQueueFamily(computeQueue_->FamilyIndex())\n                        .SetResettable(true)\n',
            '                        .SetQueueFamily(computeQueue_->FamilyIndex())\n                        .SetResettable(false)\n'),
        (A, '                        .SetQueueFamily(graphicsQueue_->FamilyIndex())\n                        .SetResettable(true)\n',
            '                        .SetQueueFamily(graphicsQueue_->FamilyIndex())\n                        .SetResettable(false)\n')]),
    'a12-no-mark-complete': ('59', 'the clouds\' command buffer never marked complete', [
        (A, '    cloudsCb_.MarkComplete();\n', '')]),
    # The app's own picture.
    'a13-no-image-store': ('70, the picture', 'the compute shader works out the density and stores nothing', [
        (AC, '    imageStore(clouds, texel, vec4(vec3(density), 1.0));\n', '')]),
    'a14-time-of-frame-0': ('70, the picture', 'the time worked out without the frame: 0 in every frame', [
        (A, 'const float time = speed_ * static_cast<float>(k);', 'const float time = 0.f;')]),
    'a15-no-octaves': ('70, the picture', 'the octave loop runs no times: a density of 0 everywhere', [
        (AC, 'const int kOctaves = 5;', 'const int kOctaves = 0;')]),
    'a16-no-blit': ('70, the picture', 'the frame\'s submission moves the target but blits nothing onto it', [
        (A, '    vkCmdBlitImage(cb, sky, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,\n'
            '                   VK_FILTER_NEAREST);\n', '')]),
    # Lesson 59, Step 3: sharing between families.
    # Lesson 59, Step 20: the compute queue of its own (added 20 November). Neither can show on a GPU with one family.
    'a18-no-async-compute-wish': ('59', 'the device made without AsyncCompute(): no compute queue of its own is asked '
                                  'for', [
        (A, '.ComputeOperations().AsyncCompute().Require(', '.ComputeOperations().Require(')]),
    'a19-clouds-on-the-graphics-queue': ('59', 'the compute side given the graphics queue, not ComputeQueue()', [
        (A, '    computeQueue_  = &Device().ComputeQueue();', '    computeQueue_  = &Device().GraphicsQueue();')]),
    'a17-clouds-for-both-families-always': ('59', 'the clouds\' image made for both sides\' families even when they are '
                                            'one family', [
        (A, '    if (computeQueue_->FamilyIndex() != graphicsQueue_->FamilyIndex())\n        clouds.AddQueueFamily',
            '    clouds.AddQueueFamily')]),

    # Lesson 70: the hand-overs.
    'b01-graphics-leg-waits-for-nothing': ('70', 'each graphics leg waits for nothing', [
        (B, '                                 .AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, Traced(k, lap))\n', '')]),
    'b02-compute-leg-waits-for-nothing': ('70', 'each compute leg waits for nothing: not for the graphics leg before it', [
        (B, '                                 .AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, before)\n', '')]),
    'b03-graphics-wait-at-vertex-shader': ('70', 'each graphics leg waits at VERTEX_SHADER, after the vertex input that '
                                           'reads the baton', [
        (B, '.AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, Traced(k, lap))',
            '.AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, Traced(k, lap))')]),
    'b04-graphics-wait-at-vertex-input': ('70', 'each graphics leg waits at VERTEX_ATTRIBUTE_INPUT, the stage that reads '
                                          'the baton, not at ALL_COMMANDS', [
        (B, '.AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, Traced(k, lap))',
            '.AddWait(timeline_->Handle(), VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, Traced(k, lap))')]),
    'b05-no-acquire-on-graphics-side': ('70', 'the graphics leg takes the baton without an acquire', [
        (B, '    // Acquire: the second half of the compute side\'s release.\n'
            '    Record(cb, BufferBarrier(baton, 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,\n'
            '                             VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT,\n'
            '                             compute, graphics));\n', '')]),
    'b06-no-release-on-compute-side': ('70', 'the compute leg gives the baton without a release', [
        (B, '    // Release: the first half; the graphics side\'s acquire is the second.\n'
            '    Record(cb, BufferBarrier(baton, 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
            '                             VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, compute,\n'
            '                             graphics));\n', '')]),
    'b07-no-release-in-setup': ('70', 'no release before the first lap: the first acquire has none to match', [
        (B, '    return Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {\n'
            '        Record(cb, BufferBarrier(baton, 0u, VK_WHOLE_SIZE, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,\n'
            '                                 VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, from, to));\n'
            '    });\n', '    (void)from;\n    (void)to;\n    return Ok();\n')]),
    'b08-baton-for-both-families': ('70', 'the baton made for both sides\' families (CONCURRENT), which here are one', [
        (B, '                        .SetSize(kBatonBytes)\n',
            '                        .SetSize(kBatonBytes)\n'
            '                        .AddQueueFamily(computeQueue_->FamilyIndex())\n'
            '                        .AddQueueFamily(graphicsQueue_->FamilyIndex())\n')]),
    'b09-descriptors-to-the-end': ('70', 'each part\'s descriptor from its offset to the end of the baton, not its '
                                    'own bytes', [
        (B, '        .WriteBuffer(0, baton, kTrailPositions, kPositionBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n'
            '        .WriteBuffer(1, baton, kEchoPositions, kPositionBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n'
            '        .WriteBuffer(2, baton, kTrailColours, kColourBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n'
            '        .WriteBuffer(3, baton, kEchoColours, kColourBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n',
            '        .WriteBuffer(0, baton, kTrailPositions, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n'
            '        .WriteBuffer(1, baton, kEchoPositions, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n'
            '        .WriteBuffer(2, baton, kTrailColours, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n'
            '        .WriteBuffer(3, baton, kEchoColours, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n')]),
    # Lesson 69: the event.
    'b10-wait-with-another-info': ('69', 'the wait given another dependency than the set\'s: FRAGMENT_SHADER as its '
                                   'second stage', [
        (B, '    Sync::RecordWaitEvent(cb, *traced_, dependency);\n',
            '    VkBufferMemoryBarrier2 other = written;\n'
            '    other.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;\n'
            '    const VkDependencyInfo otherDependency = Dependency(other);\n'
            '    Sync::RecordWaitEvent(cb, *traced_, otherDependency);\n')]),
    'b11-no-reset': ('69', 'no reset: not recorded, and not in the steps CheckEventSteps is given', [
        (B, '    Sync::RecordResetEvent(cb, *traced_, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);\n', ''),
        (B, ',\n                                             {Sync::EventCommand::Reset, 0u, 0u}};', '};')]),
    'b12-reset-only-in-the-steps': ('69', 'no reset recorded, though the steps CheckEventSteps is given have one', [
        (B, '    Sync::RecordResetEvent(cb, *traced_, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);\n', '')]),
    'b37-no-barrier-after-the-reset': ('69', 'no execution barrier after the reset, before the next leg\'s set', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_NONE,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE);\n', '')]),
    'b13-tint-before-the-wait': ('69', 'the tint dispatched before the event\'s wait', [
        (B, '    Sync::RecordWaitEvent(cb, *traced_, dependency);\n    tint_->Bind(cb);\n    vkCmdDispatch(cb, groups, 1u, 1u);\n',
            '    tint_->Bind(cb);\n    vkCmdDispatch(cb, groups, 1u, 1u);\n    Sync::RecordWaitEvent(cb, *traced_, dependency);\n')]),
    'b14-set-before-the-trace': ('69', 'the event set before the trace, not after it', [
        (B, '    trace_->Bind(cb);\n    vkCmdDispatch(cb, groups, 1u, 1u);\n\n', '\n'),
        (B, '    Sync::RecordSetEvent(cb, *traced_, dependency);\n',
            '    Sync::RecordSetEvent(cb, *traced_, dependency);\n    trace_->Bind(cb);\n    vkCmdDispatch(cb, groups, 1u, 1u);\n')]),
    # Lesson 68: the barriers.
    'b20-blit-barrier-at-copy': ('68', 'the canvas\'s barrier before the blit names COPY, not BLIT', [
        (B, '                     VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,\n',
            '                     VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,\n')]),
    'b21-canvas-write-not-made-available': ('68', 'the canvas\'s barrier before the blit with no source access', [
        (B, 'Record(cb, Whole(canvas, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,',
            'Record(cb, Whole(canvas, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_NONE,')]),
    'b22-event-barrier-on-the-echo': ('68', 'the event\'s barrier on the echo\'s positions, not the trail\'s', [
        (B, '        BufferBarrier(baton, kTrailPositions, kPositionBytes, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,',
            '        BufferBarrier(baton, kEchoPositions, kPositionBytes, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,')]),
    'b23-event-barrier-for-uniform-reads': ('68', 'the event\'s barrier makes the writes visible to uniform reads, not '
                                            'storage reads', [
        (B, '                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED);',
            '                      VK_ACCESS_2_UNIFORM_READ_BIT, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED);')]),
    # The app's own picture.
    'b30-tint-ignores-speed': ('70, the picture', 'the tint at full brightness everywhere: the speed not used', [
        (BC, '    trailColours[i]    = vec4(LapColour(push.lap) * bright, 1.0);',
             '    trailColours[i]    = vec4(LapColour(push.lap), 1.0);')]),
    'b31-no-echo-draw': ('70, the picture', 'one draw a lap: the echo not drawn', [
        (B, '    vkCmdDraw(cb, kPoints, 1u, kPoints, 0u);   // its echo\n', '')]),
    'b32-one-lap-number': ('70, the picture', 'every lap pushes lap 0', [
        (B, '    const Push push{lap, kLaps};', '    const Push push{0u, kLaps};')]),
    'b33-canvas-never-cleared': ('70, the picture', 'lap 0 loads the canvas too: nothing clears it', [
        (B, '    colour.loadOp           = lap == 0u ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;',
            '    colour.loadOp           = VK_ATTACHMENT_LOAD_OP_LOAD;')]),
    'b15-compute-side-on-the-graphics-queue': ('59', 'the compute side given the graphics queue, not ComputeQueue()', [
        (B, '    computeQueue_  = &Device().ComputeQueue();', '    computeQueue_  = &Device().GraphicsQueue();')]),
    'b35-no-wide-lines-feature': ('70, the picture', 'the device made without the wideLines feature', [
        (B, '                 .Require(&VkPhysicalDeviceTimelineSemaphoreFeatures::timelineSemaphore)\n'
            '                 .Require(&VkPhysicalDeviceFeatures::wideLines);',
            '                 .Require(&VkPhysicalDeviceTimelineSemaphoreFeatures::timelineSemaphore);')]),
    'b36-clear-value-left-zero': ('70, the picture', 'lap 0 clears the canvas without a clear value: to zero, black', [
        (B, '    colour.clearValue.color = Common::Colour::FromHex(kNight).AsClearColor();\n', '')]),
    'b34-colours-from-the-echo': ('70, the picture', 'vertex binding 1 at the echo\'s colours, not the trail\'s', [
        (B, '    const std::array<VkDeviceSize, 2> offsets{kTrailPositions, kTrailColours};',
            '    const std::array<VkDeviceSize, 2> offsets{kTrailPositions, kEchoColours};')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    finals = {}
    for x in 'ab':
        d = Path(tempfile.mkdtemp()) / x
        subprocess.run([sys.executable, UNMARK, str(ANSWER / x), str(d)], check=True, capture_output=True)
        finals[x] = d
    for name, (topic, words, edits) in VARIANTS.items():
        src = finals[name[0]] / 'Source'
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
