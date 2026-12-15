# Lesson 88: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 88. Each wrong version is one change to the answer's GpuScene.cpp.
A = 'answer:src/GpuDriven/GpuScene.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7, By hand
    ('vec3_align4', A, '    case GlslType::Vec3: size = 12u; alignment = 16u; return;',
     '    case GlslType::Vec3: size = 12u; alignment = 4u; return;'),
    ('size_not_rounded', A, '    layout.size = RoundUp(offset, layout.alignment);', '    layout.size = offset;'),
    ('std430_from_1', A, '    layout.alignment = rules == BlockRules::Std140 ? 16u : 4u;',
     '    layout.alignment = rules == BlockRules::Std140 ? 16u : 1u;'),
    # Step 8, By hand
    ('by_members_end', A, '    return layout.size == 0u ? 0u : bufferBytes / ArrayStride(layout);',
     '    return layout.size == 0u ? 0u : bufferBytes / (layout.members.back().offset + layout.members.back().size);'),
    # Step 9, By hand
    ('element0_always', A, '        const std::string first = problems.empty() ? "element 0 is read right, " : "";',
     '        const std::string first = "element 0 is read right, ";'),
    ('difference_one_way', A,
     '        const uint32_t off = cppSize > glsl.size ? cppSize - glsl.size : glsl.size - cppSize;',
     '        const uint32_t off = glsl.size - cppSize;'),
    ('size_only_alone', A, '    if (cppSize != glsl.size)\n', '    if (cppSize != glsl.size && problems.empty())\n'),
]

COMPILES = [
    # Step 8, Also required: the definition without the header's noexcept
    ('noexcept_dropped',
     '#include <GpuDriven/GpuScene.hpp>\nnamespace FRG::GpuDriven\n{\n'
     'uint64_t RecordsInBuffer(uint64_t bufferBytes, const StructLayout& layout)\n{\n'
     '    return layout.size == 0u ? 0u : bufferBytes / ArrayStride(layout);\n}\n}\n',
     'error', "error C2382: 'FRG::GpuDriven::RecordsInBuffer': redefinition; different exception specifications"),
]
