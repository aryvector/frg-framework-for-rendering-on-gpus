# Lesson 114: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 114. Each wrong version is one change to the answer's AccelerationInputs.cpp, or to AlignUp
# in the answer's header.
A = 'answer:src/RayTracing/AccelerationInputs.cpp'
H = 'answer:RayTracing/AccelerationInputs.hpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 4 and Step 8, By hand: the counts one step off
    ('max_count', A, '    t.maxVertex = mesh.vertexCount == 0u ? 0u : mesh.vertexCount - 1u;',
     '    t.maxVertex = mesh.vertexCount;'),
    ('primitives_as_indices', A, '    g.range.primitiveCount = mesh.indexCount / 3u;', '    g.range.primitiveCount = mesh.indexCount;'),
    ('max_wraps', A, '    t.maxVertex = mesh.vertexCount == 0u ? 0u : mesh.vertexCount - 1u;',
     '    t.maxVertex = mesh.vertexCount - 1u;'),
    # Step 8, By hand: a check that returns at the first fault it finds (here the first rule's)
    ('first_only', A, '    if (mesh.vertexCount == 0u) problems.push_back("the mesh has no vertices");',
     '    if (mesh.vertexCount == 0u) return {"the mesh has no vertices"};'),
    # Step 9, By hand
    ('twelve_copied', A, 'columnMajor[c * 4 + r];   // row r, column c', 'columnMajor[r * 4 + c];   // row r, column c'),
    ('index_gt', A, 'desc.customIndex >= (1u << 24)', 'desc.customIndex > (1u << 24)'),
    ('flags_unchecked', A, ' || desc.flags > 0xFFu)', ')'),
    # Step 10, By hand
    ('one_too_far', H, '    return (value + alignment - 1u) & ~(alignment - 1u);',
     '    return (value + alignment) & ~(alignment - 1u);'),
    ('mask32', H, '    return (value + alignment - 1u) & ~(alignment - 1u);',
     '    return (value + alignment - 1u) & ~uint32_t(alignment - 1u);'),
]

_DECL = ('#include <vulkan/vulkan.h>\nnamespace FRG::RayTracing\n{\n'
         '[[nodiscard]] constexpr VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment) noexcept;\n')
_BODY = '\n{\n    return (value + alignment - 1u) & ~(alignment - 1u);\n}\n}\n'

COMPILES = [
    # Step 9, By hand: a uint32_t stored in the record's 24-bit and 8-bit fields: cl at TestEngine.bat's /W3 says
    # nothing (renders/clwarnings.out: /W4 nothing either)
    ('bitfield_quiet', '#include <vulkan/vulkan.h>\n#include <cstdint>\n'
     'void G(VkAccelerationStructureInstanceKHR& i, uint32_t v)\n{\n    i.instanceCustomIndex = v;\n'
     '    i.instanceShaderBindingTableRecordOffset = v;\n    i.mask = v;\n    i.flags = v;\n}\n', 'ok', ''),
    # Step 10, Also required: the definition without constexpr, then without noexcept
    ('not_constexpr', _DECL + 'VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment) noexcept' + _BODY,
     'error', 'error C2'),
    ('not_noexcept', _DECL + 'constexpr VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment)' + _BODY,
     'error', 'error C2'),
]
