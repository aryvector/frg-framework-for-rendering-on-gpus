# Lesson 67: the page blocks that are not run, and the wrong versions its By-hand answers and tables describe.
# Read by frgtools/traces.py 67. Each wrong version is one change to one of the lesson's answer files (answer/src), which
# are linked before the reference engine, so the answer's definitions are the ones that run.
R = 'answer:src/FrameGraph/RenderPass.cpp'
P = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'
S = 'answer:src/Commands/Secondary.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7: the input list looked at first
    ('input_first', R,
     '    for (uint32_t c : subpass.colour)\n        if (c == attachment)\n            return AttachmentUse::Colour;\n'
     '    for (uint32_t i : subpass.input)\n        if (i == attachment)\n            return AttachmentUse::Input;\n',
     '    for (uint32_t i : subpass.input)\n        if (i == attachment)\n            return AttachmentUse::Input;\n'
     '    for (uint32_t c : subpass.colour)\n        if (c == attachment)\n            return AttachmentUse::Colour;\n'),
    # Step 8
    ('reads_in_source', R,
     'Merge(out, DependencyDesc{e, s, before.stage, before.access & kWriteAccesses,',
     'Merge(out, DependencyDesc{e, s, before.stage, before.access,'),
    ('no_store', R, 'if (storeWrites && s == *lastUse)', 'if (false)'),
    ('none_never_writes', R,
     'desc.attachments[a].store != VK_ATTACHMENT_STORE_OP_NONE || written;',
     'desc.attachments[a].store != VK_ATTACHMENT_STORE_OP_NONE;'),
    ('store_everywhere', R, 'if (storeWrites && s == *lastUse)', 'if (storeWrites)'),
    ('unsorted', R, '    std::stable_sort(out.begin(), out.end(), [](', '    if (false) std::stable_sort(out.begin(), out.end(), []('),
    # Step 9
    ('no_all_graphics', R,
     '    if ((stage & (VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT)) != 0u)\n        return true;\n',
     ''),
    ('first_writer', R, '                    writer = e;', '                    if (!writer) writer = e;'),
    # Step 10
    ('no_barrier_chain', R, '        x.pNext = &storage.barriers.back();                  // the synchronization2 masks\n', ''),
    ('no_reserve', R, '    storage.references.reserve(references);                 // its whole size before the first pointer into it\n', ''),
    # Step 11: Create without its checks; the layer is left to find the missing dependency
    ('no_validation', R,
     'if (const std::vector<std::string> problems = ValidateRenderPass(desc); !problems.empty())',
     'if (const std::vector<std::string> problems = ValidateRenderPass(desc); false)'),
    # Step 12
    ('next_records_nothing', R, '    vkCmdNextSubpass2(commandBuffer, &begin, &end);', '    (void)begin; (void)end;'),
    ('one_clear', R, 'begin.clearValueCount = static_cast<uint32_t>(clears.size());', 'begin.clearValueCount = 1u;'),
    # Step 13: the rendering structure left in the chain beside the render pass
    ('rendering_too', P,
     '        out.info.pNext = out.rendering.pNext;             // ... so no rendering structure: your structures follow directly\n',
     ''),
    # Step 14: the two early returns
    ('no_stop_without_pass', S, '        return problems;   // nothing else to compare\n', ''),
    ('no_stop_past', S, '        return problems;   // no such subpass to compare with the primary\'s\n', ''),
]

COMPILES = []
