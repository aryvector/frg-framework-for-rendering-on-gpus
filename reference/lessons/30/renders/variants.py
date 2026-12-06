# Lesson 30: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl (MSVC
# 19.51, TestEngine.bat's flags) says about the lines the page says it refuses. Read by frgtools/traces.py 30.
# Each wrong version is one change to the lesson's answer (C8); most are mutations.py's mistakes, made in the answer.
A = 'answer:src/Descriptors/DescriptorSetLayout.cpp'
P = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'

NOT_CODE = {
    '#version 450': 'GLSL: renders/compare_fill.py compiles the same text (renders/fill.comp) and finds the tests\' '
                    'words, make.out line 30',
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 10
    ('req_count_forgotten', A,
     'const uint32_t total = binding.count * setCount;',
     'const uint32_t total = setCount;'),
    ('req_per_binding', A,
     'if (same != requirements.end())',
     'if (false)'),
    ('req_zero_kept', A,
     'if (total == 0u)',
     'if (false)'),
    # Step 11
    ('add_braces', A,
     '    DescriptorBinding added;\n    added.binding = binding;\n    added.type = type;\n    added.stages = stages;\n'
     '    added.count = count;\n    desc_.bindings.push_back(std::move(added));\n',
     '    desc_.bindings.push_back(DescriptorBinding{binding, type, stages, count});\n'),
    ('set_flags_first', A,
     'last->flags = flags;',
     'desc_.bindings.front().flags = flags;'),
    ('last_no_assert', A,
     'AssertionFailed("a binding added first", std::string(what) + " called before any AddBinding");',
     '(void)what;'),
    ('addflags_replace', A,
     'DescriptorSetLayoutBuilder::AddFlags(VkDescriptorSetLayoutCreateFlags flags)\n{\n    desc_.flags |= flags;',
     'DescriptorSetLayoutBuilder::AddFlags(VkDescriptorSetLayoutCreateFlags flags)\n{\n    desc_.flags = flags;'),
    # Step 12
    ('always_chain', A,
     'out.info.pNext = anyFlags ? static_cast<void*>(&out.flagsInfo) : yours;',
     'out.info.pNext = &out.flagsInfo; (void)anyFlags;'),
    ('flags_only_some', A,
     'out.bindingFlags.push_back(b.flags);',
     'if (b.flags != 0u) out.bindingFlags.push_back(b.flags);'),
    ('data_always', A,
     'b.immutableSamplers.empty() ? nullptr : b.immutableSamplers.data()',
     'b.immutableSamplers.data()'),
    ('not_cleared', A,
     '    out.bindings.clear();\n    out.bindingFlags.clear();\n',
     ''),
    # Step 13
    ('twice_from_zero', A,
     'for (size_t j = i + 1;',
     'for (size_t j = 0;'),
    ('highest_last', A,
     'highest = std::max(highest, b.binding);',
     'highest = b.binding;'),
    ('name_by_index', A,
     'const std::string name = "binding " + std::to_string(b.binding);',
     'const std::string name = "binding " + std::to_string(i);'),
    # Step 14
    ('no_validate', A,
     'if (const auto problems = ValidateDescriptorSetLayout(desc_); !problems.empty())',
     'if (const auto problems = std::vector<std::string>{}; !problems.empty())'),
    ('messages_left_out', A,
     '"the descriptor set layout is not valid:" + all',
     '"the descriptor set layout is not valid"'),
    ('bindings_not_kept', A,
     '    layout.bindings_ = desc_.bindings;',
     '   '),
    # Step 15
    ('add_always', A,
     'if (same != desc_.bindings.end())',
     'if (false)'),
    ('set_ignored', A,
     'if (reflected.set != set)',
     'if (false)'),
    ('stage_compute', A,
     'const VkShaderStageFlags stage = ToVulkan(reflection.stage);',
     'const VkShaderStageFlags stage = VK_SHADER_STAGE_COMPUTE_BIT;'),
    # Step 16
    ('put_first', P,
     'desc_.setLayouts.push_back(layout);',
     'desc_.setLayouts.insert(desc_.setLayouts.begin(), layout);'),
    ('null_handle', P,
     'return AddDescriptorSetLayout(layout.Handle());',
     'return AddDescriptorSetLayout(VkDescriptorSetLayout{VK_NULL_HANDLE});'),
    # Step 17
    ('no_multiply', A,
     'sizes.push_back(VkDescriptorPoolSize{perSet.type, perSet.count * desc.setsPerPool});',
     'sizes.push_back(VkDescriptorPoolSize{perSet.type, perSet.count});'),
    ('clear_every', A,
     'if (!replacedDefaults_)',
     'if (true)'),
    ('add_twice', A,
     'r.count = count;',
     'r.count += count;'),
    ('store_zero', A,
     'AssertionFailed("sets per pool > 0", "a descriptor pool of 0 sets");\n        return *this;',
     'AssertionFailed("sets per pool > 0", "a descriptor pool of 0 sets");'),
    # Step 18
    ('only_sets', A,
     'if ((used == usedInPool_[pool].end() ? 0u : used->second) + count > budget[type])',
     'if ((used == usedInPool_[pool].end() ? 0u : used->second) + count > budget[type] && false)'),
    ('never_count', A,
     '    ++setsInPool_[currentPool_];\n    for (const auto& [type, count] : need)\n        usedInPool_[currentPool_][type] += count;\n',
     ''),
    ('no_impossible', A,
     'if (count > budget[type])',
     'if (false)'),
    ('maxsets_plus', A,
     'info.maxSets = desc_.setsPerPool;',
     'info.maxSets = desc_.setsPerPool + 1u;'),
    # Step 19
    ('counts_kept', A,
     '    std::fill(setsInPool_.begin(), setsInPool_.end(), 0u);     // the allocator\'s counts go back with the pools\n'
     '    for (auto& used : usedInPool_)\n        used.clear();\n',
     ''),
    ('current_kept', A,
     '    currentPool_ = 0u;\n}',
     '}'),
    ('first_only', A,
     '    for (const auto& pool : pools_)\n        vkResetDescriptorPool(device_->Handle(), pool.Get(), 0u);\n',
     '    if (!pools_.empty())\n        vkResetDescriptorPool(device_->Handle(), pools_[0].Get(), 0u);\n'),
    ('destroyed', A,
     '    for (const auto& pool : pools_)\n        vkResetDescriptorPool(device_->Handle(), pool.Get(), 0u);\n',
     '    pools_.clear();\n    setsInPool_.clear();\n    usedInPool_.clear();\n'),
    # Added after the review (G1): a wrong version for each CHECK no other version broke, six of them mutations.py's
    ('name_lost', A,                    # Step 11; mutations.py "11 builder: SetDebugName keeps nothing"
     'desc_.debugName = std::move(name);',
     '(void)name;'),
    ('samplers_null', A,                # Step 12: immutable samplers never pointed at
     'binding.pImmutableSamplers = b.immutableSamplers.empty() ? nullptr : b.immutableSamplers.data();',
     'binding.pImmutableSamplers = nullptr;'),
    ('never_chain', A,                  # Step 12: the flags structure never chained
     'out.info.pNext = anyFlags ? static_cast<void*>(&out.flagsInfo) : yours;',
     'out.info.pNext = yours; (void)anyFlags;'),
    ('chain_lost', A,                   # Step 12; mutations.py "12 assembly: your chain lost behind the flags"
     'out.flagsInfo.pNext = yours;',
     'out.flagsInfo.pNext = nullptr;'),
    ('layout_flags_left_out', A,        # Step 12; mutations.py "12 assembly: the layout's flags left out (passes)"
     'out.info.flags = desc.flags;',
     'out.info.flags = 0u;'),
    ('defaults_kept', A,                # Step 17; mutations.py "17 builder: the defaults kept"
     '        desc_.perSet.clear();                                   // the first call replaces the defaults\n',
     ''),
    ('pool_addflags_replace', A,        # Step 17; mutations.py "17 builder: AddFlags replaces (passes)"
     'DescriptorAllocatorBuilder::AddFlags(VkDescriptorPoolCreateFlags flags)\n{\n    desc_.flags |= flags;',
     'DescriptorAllocatorBuilder::AddFlags(VkDescriptorPoolCreateFlags flags)\n{\n    desc_.flags = flags;'),
    ('zero_sets_taken', A,              # Step 18; mutations.py "18 create: 0 sets per pool taken"
     'if (desc.setsPerPool == 0u)',
     'if (false)'),
    ('eager_pool', A,                   # Step 18: Create makes the first pool at once
     '    allocator.desc_ = desc;                                     // pools are made when the first set needs one\n',
     '    allocator.desc_ = desc;\n'
     '    {\n'
     '        const std::vector<VkDescriptorPoolSize> sizes = MakeDescriptorPoolSizes(desc);\n'
     '        VkDescriptorPoolCreateInfo info{};\n'
     '        info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;\n'
     '        info.maxSets = desc.setsPerPool;\n'
     '        info.poolSizeCount = static_cast<uint32_t>(sizes.size());\n'
     '        info.pPoolSizes = sizes.data();\n'
     '        VkDescriptorPool pool = VK_NULL_HANDLE;\n'
     '        vkCreateDescriptorPool(device.Handle(), &info, nullptr, &pool);\n'
     '        allocator.pools_.emplace_back(pool, PoolDeleter{device.Handle()});\n'
     '        allocator.setsInPool_.push_back(0u);\n'
     '        allocator.usedInPool_.emplace_back();\n'
     '    }\n'),
    # Added after the review (G1, second part): the CHECKs left that test the learner's code
    ('req_sets_forgotten', A,           # Step 10: setCount not multiplied in
     'const uint32_t total = binding.count * setCount;',
     'const uint32_t total = binding.count; (void)setCount;'),
    ('req_empty_entry', A,              # Step 10: the list made with one entry already in it
     '    std::vector<PoolRequirement> requirements;\n',
     '    std::vector<PoolRequirement> requirements(1);\n'),
    ('stages_dropped', A,               # Step 11: AddBinding leaves the stages 0
     'added.stages = stages;',
     '(void)stages;'),
    ('samplers_dropped', A,             # Step 11: SetImmutableSamplers keeps nothing
     'last->immutableSamplers = std::move(samplers);',
     '(void)samplers;'),
    ('ext_dropped', A,                  # Step 11: the set layout builder's AddExtensionStruct keeps nothing
     'DescriptorSetLayoutBuilder::AddExtensionStruct(void* structure)\n{\n    AppendExtensionStruct(desc_.extensionStructs, structure);',
     'DescriptorSetLayoutBuilder::AddExtensionStruct(void* structure)\n{\n    (void)structure;'),
    ('pool_flags_dropped', A,           # Step 17: the pool builder's AddFlags keeps nothing
     'DescriptorAllocatorBuilder::AddFlags(VkDescriptorPoolCreateFlags flags)\n{\n    desc_.flags |= flags;',
     'DescriptorAllocatorBuilder::AddFlags(VkDescriptorPoolCreateFlags flags)\n{\n    (void)flags;'),
    ('pool_ext_dropped', A,             # Step 17: the pool builder's AddExtensionStruct keeps nothing
     'DescriptorAllocatorBuilder::AddExtensionStruct(void* structure)\n{\n    AppendExtensionStruct(desc_.extensionStructs, structure);',
     'DescriptorAllocatorBuilder::AddExtensionStruct(void* structure)\n{\n    (void)structure;'),
]

H = '#include <Descriptors/DescriptorSetLayout.hpp>\n'
COMPILES = [
    # Step 11: the braces put stages in count and count in stages, and cl says nothing
    ('braces_silent', H + 'using namespace FRG::Descriptors;\n'
     'DescriptorBinding Make(uint32_t binding, VkDescriptorType type, VkShaderStageFlags stages, uint32_t count)\n'
     '{ return DescriptorBinding{binding, type, stages, count}; }\n',
     'ok', ''),
    # Step 11: AppendExtensionStruct without Devices/FeatureChain.hpp (the answer's other includes all there)
    ('no_featurechain', H + '#include <Devices/Device.hpp>\n#include <Core/Log.hpp>\n#include <Shaders/SpirvReflection.hpp>\n'
     'using namespace FRG::Core;\nusing namespace FRG::Devices;\nusing namespace FRG::Shaders;\n'
     'namespace FRG::Descriptors {\n'
     'DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddExtensionStruct(void* structure)\n'
     '{ AppendExtensionStruct(desc_.extensionStructs, structure); return *this; }\n}\n',
     'error', "error C3861: 'AppendExtensionStruct': identifier not found"),
    # Step 11's reminder: a string_view has no +
    ('string_view_plus', '#include <string>\n#include <string_view>\n'
     'std::string Called(std::string_view what) { return what + " called"; }\n',
     'error', "error C2676: binary '+': 'std::string_view' does not define this operator or a conversion to a type "
              "acceptable to the predefined operator"),
    # Step 14: a handle through static_cast
    ('static_cast_handle', H + 'uint64_t AsNumber(VkDescriptorSetLayout handle) { return static_cast<uint64_t>(handle); }\n',
     'error', "error C2440: 'static_cast': cannot convert from 'VkDescriptorSetLayout' to 'uint64_t'"),
    # Step 14: device.Handle() without Devices/Device.hpp
    ('no_device_hpp', H + '#include <Devices/FeatureChain.hpp>\n#include <Core/Log.hpp>\n#include <Shaders/SpirvReflection.hpp>\n'
     'VkDevice HandleOf(const FRG::Devices::Device& device) { return device.Handle(); }\n',
     'error', "error C2027: use of undefined type 'FRG::Devices::Device'"),
    # Step 15: a ReflectionResult's members without Shaders/SpirvReflection.hpp
    ('no_reflection_hpp', H + '#include <Devices/Device.hpp>\n#include <Devices/FeatureChain.hpp>\n#include <Core/Log.hpp>\n'
     'size_t CountOf(const FRG::Shaders::ReflectionResult& r) { return r.bindings.size(); }\n',
     'error', "error C2027: use of undefined type 'FRG::Shaders::ReflectionResult'"),
    # Step 18: LogCategory() in DescriptorAllocator, which declares none
    ('allocator_logcategory', H + '#include <Devices/Device.hpp>\n#include <Core/Log.hpp>\n'
     'using namespace FRG::Core;\nnamespace FRG::Descriptors {\n'
     'Result<DescriptorAllocator> DescriptorAllocator::Create(const Devices::Device& device, const DescriptorPoolDesc& desc)\n'
     '{\n    (void)device; (void)desc;\n    Error error(ErrorCode::InvalidArgument, "a descriptor pool of 0 sets");\n'
     '    LogError() << LogCategory() << error << End();\n    return error;\n}\n}\n',
     'error', "error C3861: 'LogCategory': identifier not found"),
    # Step 18's reminder: operator[] on a const map
    ('const_map_index', H + '#include <map>\n'
     'uint32_t Need(const std::map<VkDescriptorType, uint32_t>& need) { return need[VK_DESCRIPTOR_TYPE_SAMPLER]; }\n',
     'error', "error C2678: binary '[': no operator found which takes a left-hand operand of type 'const std::map<VkDescriptorType,uint32_t,"),
]
