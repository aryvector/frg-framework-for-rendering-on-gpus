# Lesson 144: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 144. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/PathTracing/LowDiscrepancy.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 1: the two halves never swapped
    ('halves', A, '    return (x >> 16u) | (x << 16u);                                // halves', '    return x;'),
    # Step 8, By hand 2: dimension 0 the index itself
    ('dim0_index', A, '    return ReverseBits(i);                                         // the van der Corput sequence',
     '    return i;'),
    # Step 9, By hand 1: OR, not XOR
    ('or_not_xor', A, '        if (i & 1u) result ^= v;', '        if (i & 1u) result |= v;'),
    # Step 9, By hand 2: the direction number an int
    ('v_int', A, '    uint32_t result = 0u, v = 1u << 31u;', '    uint32_t result = 0u;\n    auto v = 1 << 31;'),
    # Step 9, By hand 3: the next direction number by v >>= 1
    ('v_shift', A, 'i >>= 1u, v ^= v >> 1u)', 'i >>= 1u, v >>= 1u)'),
    # Step 10, By hand 1: no reversal first
    ('no_first_reversal', A, "    x = ReverseBits(x);                                            // the fraction's top bit is now bit 0\n", ''),
    # Step 10, By hand 2: an odd constant
    ('odd_constant', A, '    x ^= x * 0x6c50b47cu;', '    x ^= x * 0x6c50b47du;'),
    # Step 10, By hand 3: the seed never added
    ('seed_not_added', A, '    x += seed;                                                     // the Laine-Karras permutation: even constants only\n', ''),
    # Step 11, By hand 1: no check of its own for no points
    ('no_points', A, '    if (n == 0u || (n & (n - 1u)) != 0u) return false;', '    if ((n & (n - 1u)) != 0u) return false;'),
    # Step 11, By hand 2: the last grid skipped
    ('last_grid_skipped', A, '    for (uint32_t a = 0u; a <= k; ++a)', '    for (uint32_t a = 0u; a < k; ++a)'),
    # Step 11, By hand 4: cells rounded to the nearest
    ('rounded', A,
     '            const uint64_t column = uint64_t(double(p[0]) * double(1u << a));\n'
     '            const uint64_t row = uint64_t(double(p[1]) * double(1u << (k - a)));',
     '            const uint64_t column = uint64_t(double(p[0]) * double(1u << a) + 0.5);\n'
     '            const uint64_t row = uint64_t(double(p[1]) * double(1u << (k - a)) + 0.5);'),
]

COMPILES = [
    # Step 8, Also required: ReverseBits defined without the header's noexcept
    ('reverse_no_noexcept',
     '#include <PathTracing/LowDiscrepancy.hpp>\nnamespace FRG::PathTracing\n{\nuint32_t ReverseBits(uint32_t x) { return x; }\n}\n',
     'error', "error C2382: 'FRG::PathTracing::ReverseBits': redefinition; different exception specifications"),
    # Step 11, Also required: IsStratified defined with noexcept, which the header does not declare
    ('stratified_noexcept',
     '#include <PathTracing/LowDiscrepancy.hpp>\nnamespace FRG::PathTracing\n{\n'
     'bool IsStratified(std::span<const Point2> points) noexcept { return points.empty(); }\n}\n',
     'error', "error C2382: 'FRG::PathTracing::IsStratified': redefinition; different exception specifications"),
    # Step 11, By hand 3: a uint32_t column shifted by the constant 32
    ('shift_by_32', '#include <cstdint>\nuint64_t Key(uint32_t column, uint32_t row) { return column << 32 | row; }\n',
     'warning', "warning C4293: '<<': shift count negative or too big, undefined behavior"),
]
