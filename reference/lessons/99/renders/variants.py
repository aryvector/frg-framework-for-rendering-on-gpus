# Lesson 99: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 99. Each wrong version is one change to the answer's PipelineVariants.cpp.
A = 'answer:src/Shaders/PipelineVariants.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 6, By hand
    ('mutual_twice', A,
     '            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && (i < j || !both))',
     '            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && (both || !both))'),
    ('one_way_never', A,
     '            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && (i < j || !both))',
     '            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && i < j)'),
    ('needs_any', A,
     '        if ((key & features[i].needs) != features[i].needs) return false;',
     '        if (features[i].needs != 0u && (key & features[i].needs) == 0u) return false;'),
    # Step 7, By hand
    ('one_pass', A, '                key &= ~(1u << i);\n                changed = true;', '                key &= ~(1u << i);'),
    ('canonical_checked', A,
     '        if (IsValidKey(features, key)) build.push_back(Canonical(features, key));',
     '        if (IsValidKey(features, Canonical(features, key))) build.push_back(Canonical(features, key));'),
    ('one_pass_last_first', A,
     '        for (uint32_t i = 0; i < features.size(); ++i)\n        {\n            const uint32_t with = features[i].onlyWith;\n'
     '            if (FeatureOn(key, i) && with != 0u && (key & with) != with)\n            {\n                key &= ~(1u << i);\n'
     '                changed = true;',
     '        for (uint32_t i = uint32_t(features.size()); i-- > 0;)\n        {\n            const uint32_t with = features[i].onlyWith;\n'
     '            if (FeatureOn(key, i) && with != 0u && (key & with) != with)\n            {\n                key &= ~(1u << i);'),
    ('count_from_1', A,
     '    for (uint64_t key = 0u; key < (uint64_t{1} << features.size()); ++key)\n        if (IsValidKey',
     '    for (uint64_t key = 1u; key < (uint64_t{1} << features.size()); ++key)\n        if (IsValidKey'),
    # Step 8, By hand
    ('ids_from_1', A,
     '        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});',
     '        s.entries.push_back({i + 1u, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});'),
    ('bool_offsets', A,
     '        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});',
     '        s.entries.push_back({i, i, sizeof(VkBool32)});'),
    ('bit_in_place', A,
     '        s.data.push_back(FeatureOn(key, i) ? VK_TRUE : VK_FALSE);',
     '        s.data.push_back(key & (1u << i));'),
    ('only_on', A,
     '        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});',
     '        if (FeatureOn(key, i)) s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});'),
]

COMPILES = [
    # Step 6, Also required: the definition without the header's noexcept
    ('noexcept_dropped',
     '#include <Shaders/PipelineVariants.hpp>\nnamespace FRG::Shaders\n{\n'
     'bool IsValidKey(const std::vector<Feature>& features, uint32_t key)\n{\n'
     '    return features.size() > 0u && key == 0u;\n}\n}\n',
     'error', "error C2382: 'FRG::Shaders::IsValidKey': redefinition; different exception specifications"),
    # Step 8, Also required: the offset, a size_t, narrowed to a uint32_t inside braces, with no cast: cl says nothing
    ('narrowing_silent',
     '#include <vulkan/vulkan.h>\n#include <vector>\n'
     'int main()\n{\n    std::vector<VkSpecializationMapEntry> entries;\n'
     '    for (uint32_t i = 0; i < 8; ++i) entries.push_back({i, i * sizeof(VkBool32), sizeof(VkBool32)});\n'
     '    return static_cast<int>(entries.size());\n}\n',
     'ok', ''),
]
