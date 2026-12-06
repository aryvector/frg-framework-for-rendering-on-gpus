# Lesson 36: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 36. Each wrong version is one change to one of the lesson's answer files (answer/src), which are
# linked before the reference engine, so the answer's definitions are the ones that run.
P = 'answer:src/Presentation/Swapchain.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 10
    ('one_pass', P,
     '    for (const VkSurfaceFormatKHR& f : available)                     // 1: the format, in the ordinary colour space\n'
     '        if (f.format == wanted && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)\n'
     '            return f;\n'
     '    for (const VkSurfaceFormatKHR& f : available)                     // 2: the format, in any colour space\n'
     '        if (f.format == wanted)\n'
     '            return f;\n'
     '    for (const VkSurfaceFormatKHR& f : available)                     // 3: an _SRGB format: the GPU encodes on write\n'
     '        if (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB)\n'
     '            return f;\n',
     '    for (const VkSurfaceFormatKHR& f : available)                     // one pass: the first entry of any level\n'
     '        if (f.format == wanted || f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB)\n'
     '            return f;\n'),
    ('min_zero', P,
     '    if (capabilities.maxImageCount != 0u)                             // 0 means no limit, not "at most 0"\n'
     '        count = std::min(count, capabilities.maxImageCount);\n',
     '    count = std::min(count, capabilities.maxImageCount);\n'),
    ('clamp_always', P,
     '    if (capabilities.currentExtent.width != 0xFFFFFFFFu)              // the surface has decided: use it exactly\n'
     '        return capabilities.currentExtent;\n', ''),
    ('surface_order', P,
     '    for (VkPresentModeKHR wanted : preferences)                       // your order, not the surface\'s\n'
     '        for (VkPresentModeKHR m : available)\n',
     '    for (VkPresentModeKHR m : available)\n'
     '        for (VkPresentModeKHR wanted : preferences)\n'),
    ('alpha_skip_wanted', P, '    if (supported & wanted)\n        return wanted;\n', ''),
    # Step 11
    ('add_joins', P,
     '    if (!presentModesSet_)                                            // your first mode replaces the default FIFO\n'
     '    {\n        desc_.presentModes.clear();\n        presentModesSet_ = true;\n    }\n', ''),
    ('zero_stored', P,
     '        AssertionFailed("count > 0", "a swapchain of 0 images");\n        return *this;\n',
     '        AssertionFailed("count > 0", "a swapchain of 0 images");\n'),
    # Step 12
    ('fell_never', P,
     '    plan.formatFellBack = plan.format.format != desc.preferredFormat || plan.format.colorSpace != desc.preferredColorSpace;',
     '    plan.formatFellBack = false;'),
    ('minimised_final', P, '        return Error(ErrorCode::WindowMinimized, "the window', '        return Error(ErrorCode::NotSupported, "the window'),
    # Step 13
    ('concurrent_one', P, '    if (desc.queueFamilies.size() >= 2u)', '    if (desc.queueFamilies.size() >= 1u)'),
    # Step 14
    ('surface_kept', P,
     '        vkDestroySurfaceKHR(owner, handle, nullptr);                  // a surface belongs to the instance, not a device\n',
     '        ;                                                             // nothing destroyed\n'),
    # Step 15
    ('wrap_format', P, '        id.format = colorFormat_;\n', '        id.format = VK_FORMAT_R8G8B8A8_UNORM;\n'),
    # Step 16
    ('colour_src_none', P,
     '    barriers[0].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;   // the stage EndFrame\'s submit waits at\n', ''),
    ('depth_src_none', P,
     '        barriers[1].srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;\n'
     '        barriers[1].srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;\n', ''),
    ('no_fence_wait', P, '    if (auto waited = f.inFlight.Wait(); !waited)\n        return waited.GetError();\n', ''),
    # Step 17
    ('wait_bottom', P,
     '    wait.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;   // what waits: the first write to the image',
     '    wait.stageMask = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;   // what waits: the first write to the image'),
    ('present_no_wait', P, '    present.waitSemaphoreCount = 1u;\n    present.pWaitSemaphores = &renderFinished;\n', ''),
    ('no_present_layout', P,
     '    TransitionImage(frame.commandBuffer, frame.colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,\n'
     '                    VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);\n', ''),
    ('slot_stays', P, '    frameIndex_ = (frameIndex_ + 1u) % static_cast<uint32_t>(frames_.size());\n', ''),
    # Step 18
    ('recreate_no_wait', P,
     '    if (auto idle = device_->WaitIdle(); !idle)                       // nothing of the old swapchain may still be in use\n'
     '        return idle.GetError();\n', ''),
]
