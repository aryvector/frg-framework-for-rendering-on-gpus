# Lesson 49: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 49. Each wrong version is one change to the lesson's answer (answer/src/Formats/Formats.cpp); most
# are mutations.py's mistakes, made in the answer.
A = 'answer:src/Formats/Formats.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9
    ('unorm_over_2b', A,
     'static_cast<double>((uint64_t{1} << bits) - 1u));\n}',
     'static_cast<double>(uint64_t{1} << bits));\n}'),
    ('unorm_truncated', A,
     'return static_cast<uint32_t>(std::floor(f * static_cast<double>((uint64_t{1} << bits) - 1u) + 0.5));',
     'return static_cast<uint32_t>(f * static_cast<double>((uint64_t{1} << bits) - 1u));'),
    ('unorm_no_nan', A,
     '    if (std::isnan(value))\n        return 0u;\n    const double f',
     '    const double f'),
    ('snorm_no_max', A,
     'return static_cast<float>(std::max(static_cast<double>(value) / static_cast<double>((int64_t{1} << (bits - 1u)) - 1), -1.0));',
     'return static_cast<float>(static_cast<double>(value) / static_cast<double>((int64_t{1} << (bits - 1u)) - 1));'),
    ('snorm_times_2b', A,
     '* static_cast<double>((int64_t{1} << (bits - 1u)) - 1);',
     '* static_cast<double>(int64_t{1} << (bits - 1u));'),
    ('snorm_no_nan', A,
     '    if (std::isnan(value))\n        return 0;\n    const double r',
     '    const double r'),
    # Step 10
    ('small_bias_16', A,
     'const int bias = static_cast<int>(1u << (exponentBits - 1u)) - 1;\n    const bool negative',
     'const int bias = static_cast<int>(1u << (exponentBits - 1u));\n    const bool negative'),
    ('small_denormal_as_normal', A,
     'v = std::ldexp(mantissa / scale, 1 - bias);',
     'v = std::ldexp(1.0 + mantissa / scale, 1 - bias);'),
    ('small_no_carry', A,
     'static_cast<uint64_t>(std::nearbyint((fraction * 2.0 - 1.0) * scale));',
     'std::min(static_cast<uint64_t>(std::nearbyint((fraction * 2.0 - 1.0) * scale)), static_cast<uint64_t>(scale) - 1u);'),
    ('small_truncated', A,
     'static_cast<uint64_t>(std::nearbyint((fraction * 2.0 - 1.0) * scale));',
     'static_cast<uint64_t>(std::floor((fraction * 2.0 - 1.0) * scale));'),
    ('small_sign_by_less', A,
     '(hasSign && std::signbit(value))',
     '(hasSign && value < 0.0f)'),
    # Step 11
    ('packed_first_low', A,
     '        for (uint32_t i = format.componentCount; i-- > 0u;)',
     '        for (uint32_t i = 0; i < format.componentCount; ++i)'),
    ('read_big_endian', A,
     '<< (8u * i);\n    return v;',
     '<< (8u * (count - 1u - i));\n    return v;'),
    ('offset_not_moved', A,
     '        out[i] = ReadLittle(texel, at, count);\n        at += count;',
     '        out[i] = ReadLittle(texel, at, count);'),
    # Step 12
    ('slot_by_position', A,
     '        t.rgba[Slot(c.name)] = x;',
     '        t.rgba[i] = x;'),
    ('all_four_entries', A,
     'for (uint32_t i = 0; i < f->componentCount; ++i)\n    {\n        const FormatComponent& c = f->components[i];\n        const uint64_t v = raw[i];',
     'for (uint32_t i = 0; i < 4u; ++i)\n    {\n        const FormatComponent& c = f->components[i];\n        const uint64_t v = raw[i];'),
    ('unorm_through_float', A,
     'case NumericFormat::Unorm: x = static_cast<double>(v) / static_cast<double>(Mask(c.bits)); break;',
     'case NumericFormat::Unorm: x = UnormToFloat(static_cast<uint32_t>(v), c.bits); break;'),
    ('sint_not_extended', A,
     'case NumericFormat::Sint: x = static_cast<double>(SignExtend(v, c.bits)); break;',
     'case NumericFormat::Sint: x = static_cast<double>(v); break;'),
    ('fixed_point_let_through', A,
     '    if (f->format == VK_FORMAT_R16G16_S10_5_NV)',
     '    if (false)'),
    ('any_x_is_padding', A,
     '    for (size_t i = 0; i + 2 < name.size(); ++i)',
     '    if (name.find(\'X\', 10) != std::string::npos)\n'
     '        return Error(ErrorCode::NotSupported, name + " pads its components");\n'
     '    for (size_t i = 0; i + 2 < name.size(); ++i)'),
    # Step 13
    ('encode_by_position', A,
     'const double x = value.rgba[Slot(c.name)];',
     'const double x = value.rgba[i];'),
    ('uint_no_clamp', A,
     'case NumericFormat::Uint: v = std::isnan(x) ? 0u : static_cast<uint64_t>(std::clamp(std::nearbyint(x), 0.0, top)); break;',
     'case NumericFormat::Uint: v = std::isnan(x) ? 0u : static_cast<uint64_t>(std::nearbyint(std::max(x, 0.0))); break;'),
    ('packed_no_mask', A,
     'word |= (raw[i] & Mask(f->components[i].bits)) << shift;',
     'word |= raw[i] << shift;'),
]
