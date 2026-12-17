# Lesson 109: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 109. Each wrong version is one change to the answer's LayerTools.cpp.
A = 'answer:src/Debug/LayerTools.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand
    ('best_first', A,
     '    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);\n'
     '    if (asked(LayerTool::GpuAssisted)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);\n'
     '    if (asked(LayerTool::DebugPrintf)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);\n'
     '    if (asked(LayerTool::BestPractices)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT);\n',
     '    if (asked(LayerTool::BestPractices)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT);\n'
     '    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);\n'
     '    if (asked(LayerTool::GpuAssisted)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);\n'
     '    if (asked(LayerTool::DebugPrintf)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);\n'),
    ('empty_leaves', A,
     '    _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());',
     '    if (!enables.empty()) _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());'),
    # Step 9, By hand
    ('general_only', A,
     '    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |\n'
     '                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;',
     '    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;'),
    ('line_break_kept', A,
     '    return message.text.substr(header + 13u);',
     '    return message.text.substr(header + 12u);'),
    ('last_line_break', A,
     '    const size_t header = message.text.find("DebugPrintf:\\n");   // the call, then this line, then the words\n'
     '    if (header == std::string::npos) return {};\n'
     '    return message.text.substr(header + 13u);',
     "    const size_t header = message.text.rfind('\\n');\n"
     '    if (header == std::string::npos) return {};\n'
     '    return message.text.substr(header + 1u);'),
]

COMPILES = []
