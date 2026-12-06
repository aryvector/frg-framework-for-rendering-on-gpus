# Lesson 17: the page blocks that are not run, the wrong versions its By-hand answers describe, and what the compiler
# says about the lines the page says it refuses or warns about. Read by frgtools/traces.py 17.
# Each wrong version is one change to the lesson's answer (C8); most are mutations.py's mistakes, made in the answer.
A = 'answer:src/Shaders/SpirvReflection.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    ('facts_no_case0', A,
     '    case 0: facts.stage = ShaderStage::Vertex; break;\n',
     ''),
    ('split_from_word4', A,
     'size_t at = 5u;',
     'size_t at = 4u;'),
    ('split_zero_ends', A,
     'return Error(ErrorCode::InvalidSpirv, "an instruction with a word count of 0, at word " + std::to_string(at));',
     'break;'),
    ('split_without_first', A,
     'module.subspan(at, wordCount)',
     'module.subspan(at + 1u, wordCount - 1u)'),
    ('string_highest_first', A,
     '(words[at] >> (8 * byte))',
     '(words[at] >> (8 * (3 - byte)))'),
    ('string_at_not_first', A,
     "                ++at;                                           // the word holding the 0 is the string's last",
     "                if (byte > 0) ++at;                                           // the word holding the 0 is the string's last"),
    ('facts_name_word3', A,
     '                size_t at = 2u;',
     '                size_t at = 3u;'),
    ('facts_no_literal_zero', A,
     'w.size() >= 4u ? w[3] : 1u;',
     'w.size() >= 4u ? w[3] : 0u;'),
    ('facts_localsize_when_met', A,
     '                localSizeIds = {w[3], w[4], w[5]};\n                localSizeFromIds = true;',
     '                for (size_t k = 0; k < 3u; ++k) { const auto c = facts.constants.find(w[3 + k]); facts.localSize[k] = c != facts.constants.end() ? c->second : 1u; }'),
    ('size_depth_2', A,
     'if (depth > 32u)',
     'if (depth > 2u)'),
    ('size_last_member', A,
     'end = std::max(end, offset + SpirvSizeOf(facts, o[member], stride, depth + 1u));',
     'end = offset + SpirvSizeOf(facts, o[member], stride, depth + 1u);'),
    ('size_stride_not_passed', A,
     'end = std::max(end, offset + SpirvSizeOf(facts, o[member], stride, depth + 1u));',
     'end = std::max(end, offset + SpirvSizeOf(facts, o[member], 0u, depth + 1u));'),
    ('descriptor_any_class_by_type', A,
     'if (storageClass != 0u)',
     'if (false)'),
    ('descriptor_sampled_from_format', A,
     'const bool storage = o[5] == 2u;',
     'const bool storage = o[6] == 2u;'),
    ('reflect_pointer_operand0', A,
     '? pointer->operands[1] : 0u;',
     '? pointer->operands[0] : 0u;'),
    ('reflect_builtin_only', A,
     'HasDecoration(facts, variable.id, 11u) || !HasDecoration(facts, variable.id, 30u)',
     'HasDecoration(facts, variable.id, 11u)'),
    ('reflect_location0_none', A,
     'HasDecoration(facts, variable.id, 11u) || !HasDecoration(facts, variable.id, 30u)',
     'HasDecoration(facts, variable.id, 11u) || Decoration(facts, variable.id, 30u) == 0u'),
    ('reflect_not_sorted', A,
     'std::sort(result.bindings.begin()',
     'if (false) std::sort(result.bindings.begin()'),
    ('stages_over_outputs', A,
     'for (const ReflectedIoVariable& input : consumer.inputs)\n    {\n        const auto output = std::find_if(producer.outputs.begin(), producer.outputs.end(),',
     'for (const ReflectedIoVariable& input : producer.outputs)\n    {\n        const auto output = std::find_if(consumer.inputs.begin(), consumer.inputs.end(),'),
]

H = '#include <Shaders/SpirvReflection.hpp>\nusing namespace FRG::Shaders;\n'
COMPILES = [
    # Step 9: the opcode narrowed inside braces: cl refuses a uint32_t variable there, and lets `word & 0xFFFFu`
    # through (no warning at /W3), as the page says
    ('opcode_narrowing_variable', H + 'SpirvInstruction f(std::span<const uint32_t> m) { uint32_t opcode = m[0] & 0xFFFFu; return SpirvInstruction{opcode, m}; }\n',
     'error', "error C2397: conversion from 'uint32_t' to 'uint16_t' requires a narrowing conversion"),
    ('opcode_narrowing_masked', H + 'SpirvInstruction f(std::span<const uint32_t> m) { uint32_t word = m[0]; return SpirvInstruction{word & 0xFFFFu, m}; }\n',
     'ok', ''),
    # Not quoted on the page: the maintainer's backing for "the C++ standard forbids that too" (N4861 [dcl.init.aggr]
    # 4.2 and [dcl.init.list] 7.4: not a constant expression), from a compiler that follows the rule
    ('opcode_narrowing_clang', H + 'SpirvInstruction f(std::span<const uint32_t> m) { uint32_t word = m[0]; return SpirvInstruction{word & 0xFFFFu, m}; }\n',
     'error', 'non-constant-expression cannot be narrowed', 'clang++'),
    # Step 9: a function whose result is a Result can return an Error
    ('return_error_ok', '#include <Core/Result.hpp>\nusing namespace FRG::Core;\nResult<int> f() { return Error(ErrorCode::InvalidSpirv, "x"); }\n',
     'ok', ''),
    # Step 11, By hand: a number where ReadSpirvString wants a size_t&
    ('string_at_number', H + 'std::string f(std::span<const uint32_t> w) { return ReadSpirvString(w, 2); }\n',
     'error', "error C2664: 'std::string FRG::Shaders::ReadSpirvString("),
    ('string_at_number_words', H + 'std::string f(std::span<const uint32_t> w) { return ReadSpirvString(w, 2); }\n',
     'error', "cannot convert argument 2 from 'int' to 'size_t &'"),
    # Step 12: the default arguments written again on the definition
    ('default_repeated', '#include <Shaders/SpirvReflection.hpp>\nnamespace FRG::Shaders {\n'
     'uint32_t SpirvSizeOf(const SpirvFacts&, uint32_t, uint32_t matrixStride = 0u, uint32_t depth = 0u) { return matrixStride + depth; }\n}\n',
     'error', "error C2572: 'FRG::Shaders::SpirvSizeOf': redefinition of default argument"),
]
