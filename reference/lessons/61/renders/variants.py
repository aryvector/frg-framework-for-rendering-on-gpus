# Lesson 61: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 61. Each wrong version is one change to the lesson's answer file (answer/src), which is
# linked before the reference engine, so the answer's definitions are the ones that run.
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

A = 'answer:src/Commands/Secondary.cpp'
_TEXT = Path(f'{REF_DIR}/lessons/61/answer/src/Commands/Secondary.cpp').read_text(encoding='utf-8')
# The depth and the stencil comparisons of ValidateSecondaryInRendering, swapped: taken from the answer itself.
_DEPTH = _TEXT.index('    if (primary.depthFormat != VK_FORMAT_UNDEFINED && primary.depthFormat != secondary.depthFormat)\n')
_STENCIL = _TEXT.index('    if (primary.stencilFormat != VK_FORMAT_UNDEFINED && primary.stencilFormat != secondary.stencilFormat)\n')
_AFTER = _TEXT.index('    bool anyColour = false;')
_DEPTH_THEN_STENCIL = _TEXT[_DEPTH:_AFTER]
_STENCIL_THEN_DEPTH = _TEXT[_STENCIL:_AFTER] + _TEXT[_DEPTH:_STENCIL]

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7
    ('rendering_own_copy', A,
     'info.pColorAttachmentFormats = rendering.colorFormats.data();',
     'static std::vector<VkFormat> copy; copy = rendering.colorFormats; info.pColorAttachmentFormats = copy.data();'),
    ('rendering_no_stype', A,
     '    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO;\n', ''),
    ('rendering_stencil_from_depth', A,
     'info.stencilAttachmentFormat = rendering.stencilFormat;', 'info.stencilAttachmentFormat = rendering.depthFormat;'),
    ('info_not_chained', A, 'info.pNext = rendering;', 'info.pNext = nullptr;'),
    # Step 8
    ('begin_no_continue', A,
     'usage |= VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;', 'usage |= 0u;'),
    ('begin_continue_always', A, '    if (rendering)\n        usage |=', '    usage |='),
    ('begin_rendering_not_passed', A,
     'MakeInheritanceInfo(queries, rendering ? &inheritedRendering : nullptr)', 'MakeInheritanceInfo(queries, nullptr)'),
    ('begin_no_info_outside', A,
     'return cb.Begin(usage, &info);', 'return cb.Begin(usage, rendering ? &info : nullptr);'),
    # Step 9
    ('check_undefined_compared', A, 'primary.colorFormats[i] != VK_FORMAT_UNDEFINED && ', ''),
    ('check_samples_colour_always', A, '    if (anyColour)\n        sampleRules = ', '        sampleRules = '),
    ('check_pairs_after_count', A,
     '    else\n        for (size_t i = 0; i < primary.colorFormats.size(); ++i)',
     '        for (size_t i = 0; i < primary.colorFormats.size(); ++i)'),
    ('check_stencil_first', A, _DEPTH_THEN_STENCIL, _STENCIL_THEN_DEPTH),
    ('check_index_lost', A,
     'std::to_string(i) + ": the secondary was told "', 'std::to_string(0) + ": the secondary was told "'),
    # Step 10
    ('queries_no_stop', A, '00101)");\n        return messages;', '00101)");'),
    ('queries_flags_any', A,
     '(active.occlusionFlags & ~secondary.occlusionFlags) != 0u',
     '(active.occlusionFlags & secondary.occlusionFlags) == 0u && active.occlusionFlags != 0u'),
    ('queries_statistics_alone_ignored', A,
     'if (!active.occlusion && active.statistics == 0u)', 'if (!active.occlusion)'),
    ('queries_statistics_any', A,
     '(active.statistics & ~secondary.statistics) != 0u',
     '(active.statistics & secondary.statistics) == 0u && active.statistics != 0u'),
    ('queries_flags_without_occlusion', A,
     'if (active.occlusion && (active.occlusionFlags', 'if ((active.occlusionFlags'),
    # Step 11
    ('execute_one_only', A, 'static_cast<uint32_t>(secondaries.size())', '1u'),
    ('execute_empty_allowed', A, 'if (secondaries.empty())\n        return Error', 'if (false)\n        return Error'),
]

COMPILES = []
