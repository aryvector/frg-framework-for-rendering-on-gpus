# Lesson 37: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 37. Each wrong version is one change to the lesson's answer (C8): the ring's header
# (answer/include/Presentation/FrameRing.hpp) or one of the four Framework files (answer/src/Framework).
RING = 'answer:Presentation/FrameRing.hpp'
STEPS = 'answer:src/Framework/Steps.cpp'
FRAME = 'answer:src/Framework/Frame.cpp'
APP = 'answer:src/Framework/App.cpp'
RUN = 'answer:src/Framework/Run.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8
    ('slot_cast_first', RING,
     'return static_cast<uint32_t>(frame % slots_);',
     'return static_cast<uint32_t>(frame) % slots_;'),
    ('slot_two', RING,
     'return static_cast<uint32_t>(frame % slots_);',
     'return static_cast<uint32_t>(frame % 2u);'),
    ('slot_off_by_one', RING,
     'return static_cast<uint32_t>(frame % slots_);',
     'return static_cast<uint32_t>((frame + 1u) % slots_);'),
    # Step 9
    ('first_at_or_below', RING,
     'return frame < slots_; ',
     'return frame <= slots_;'),
    ('wait_always_subtract', RING,
     'return hasPrevious ? frame - slots_ : 0u;',
     'return frame - slots_;'),
    ('has_only_set_true', RING,
     '    hasPrevious = !IsFirstUseOfSlot(frame);\n',
     '    if (!IsFirstUseOfSlot(frame))\n        hasPrevious = true;\n'),
    # Step 10
    ('worst_last', RING,
     '    if (nanoseconds > worstWaitNs_)\n        worstWaitNs_ = nanoseconds;\n',
     '    worstWaitNs_ = nanoseconds;\n'),
    ('mean_is_total', RING,
     'return waitSamples_ == 0u ? 0u : totalWaitNs_ / waitSamples_;',
     'return totalWaitNs_;'),
    # Step 11
    ('two_decimals', STEPS,
     '"%.1f", value',
     '"%.2f", value'),
    ('no_context', STEPS,
     'return std::move(error).Context(std::string(what) + ": " + step.name);',
     'return error;'),
    ('log_every_level', STEPS,
     'if (!logged)                                  // the innermost RunSteps logs it, once',
     'if (true)'),
    ('flag_never_cleared', STEPS,
     '    if (depth == 0)\n        logged = false;                                   // a new run of steps: nothing logged yet\n',
     ''),
    # Step 12
    ('submit_unguarded', FRAME,
     'if (submits_ > 0u)                                    // the fence is already on its way: a second signal is invalid',
     'if (false)'),
    # Step 13
    ('output_folder_fixed', APP,
     'return standard_.outputFolder.empty() ? appFolder_ / "Output" : standard_.outputFolder;',
     'return appFolder_ / "Output";'),
    ('viewport_turned', APP,
     'return {0.f, 0.f, static_cast<float>(e.width), static_cast<float>(e.height), 0.f, 1.f};',
     'return {0.f, 0.f, static_cast<float>(e.height), static_cast<float>(e.width), 0.f, 1.f};'),
    ('shader_beside_source', APP,
     'return appFolder_ / "Source" / std::filesystem::path(relative);',
     'return appFolder_ / std::filesystem::path(relative);'),
    # Step 14
    ('validation_always_off', APP,
     'builder.SetApplicationName(app.name_).SetValidation(o.validation);',
     'builder.SetApplicationName(app.name_).SetValidation(false);'),
    # Step 15
    ('gpu_case_kept', APP,
     '    return lower(name).find(lower(part)) != std::string::npos;',
     '    static_cast<void>(lower);\n    return name.find(part) != std::string::npos;'),
    ('addresses_always', APP,
     'AllocatorBuilder().SetDeviceAddresses(addresses)',
     'AllocatorBuilder().SetDeviceAddresses(true)'),
    ('gpu_index_as_name', APP,
     'const bool index = std::all_of(asked.begin(), asked.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });',
     'const bool index = false;'),
    # Step 16
    ('pool_no_reset', APP,
     '    desc.debugName = app.name_ + " frames";\n',
     '    desc.debugName = app.name_ + " frames";\n    desc.flags = 0u;\n'),
    ('capture_small', APP,
     '.SetSize(VkDeviceSize{e.width} * e.height * 4u)',
     '.SetSize(VkDeviceSize{e.width} * e.height * 2u)'),
    # Step 17: without the width check, ImageBuilder's assertion stops the program, which no trace survives; app.py
    # runs Clear against a framework without it, and app.out shows the assertion and the exit code.
    # Step 18
    ('log_appended', RUN,
     '    std::filesystem::remove(path, ignored);               // FileSink appends: each run replaces the last one\'s log\n',
     ''),
    # Step 19
    ('no_wait', RUN,
     '        if (hasPrevious)\n            if (auto done = finish(slot, true); !done) return done.GetError();\n',
     ''),
    ('no_fence_reset', RUN,
     '        if (auto reset = s.fences[slot].Reset(); !reset) return reset.GetError();\n',
     ''),
    ('capture_unwaited', RUN,
     '            if (auto done = finish(slot, false); !done) return done.GetError();   // the capture reads what the frame drew\n',
     ''),
    # Step 20
    ('no_invalidate', RUN,
     '    if (auto fresh = s.capture->Invalidate(); !fresh) return fresh.GetError();\n',
     ''),
    ('swap_always', RUN,
     '    if (target.Format() == VK_FORMAT_B8G8R8A8_UNORM || target.Format() == VK_FORMAT_B8G8R8A8_SRGB)\n',
     '    if (true)\n'),
    # Step 21
    ('no_count', RUN,
     '    if (validationErrors > 0u)\n',
     '    if (false)\n'),
]

COMPILES = []
