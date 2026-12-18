# Lesson 139: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 139. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/PathTracing/Random.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 2: the shift by the top 5 bits plus 4
    ('shift27', A, '    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;',
     '    const uint32_t word = ((state >> ((state >> 27u) + 4u)) ^ state) * 277803737u;'),
    # Step 8, By hand 3: an auto state, 2891336453 without its u
    ('state_auto', A, '    const uint32_t state = input * 747796405u + 2891336453u;',
     '    const auto state = input * 747796405u + 2891336453;'),
    # Step 9, By hand 1: the old state permuted
    ('old_permuted', A,
     '    rng.state = rng.state * 747796405u + 2891336453u;                                 // advance first\n'
     '    const uint32_t word = ((rng.state >> ((rng.state >> 28u) + 4u)) ^ rng.state) * 277803737u;',
     '    const uint32_t old = rng.state;\n'
     '    rng.state = rng.state * 747796405u + 2891336453u;\n'
     '    const uint32_t word = ((old >> ((old >> 28u) + 4u)) ^ old) * 277803737u;'),
    # Step 9, By hand 2: NextFloat that does not move the stream on
    ('nextfloat_stuck', A, '    return ToUnitFloat(NextUint(rng));', '    return ToUnitFloat(PcgHash(rng.state));'),
    # Step 10, By hand 1: the frame XORed in unhashed
    ('frame_unhashed', A, 'return Rng{PcgHash((y * width + x) ^ PcgHash(frame))};', 'return Rng{PcgHash((y * width + x) ^ frame)};'),
    # Step 10, By hand 2: each seed compared with the first
    ('against_first', A, 'repeated += sorted[i] == sorted[i - 1];', 'repeated += sorted[i] == sorted[0];'),
]

COMPILES = [
    # Step 8, Also required: PcgHash defined without the header's noexcept
    ('pcghash_no_noexcept',
     '#include <PathTracing/Random.hpp>\nnamespace FRG::PathTracing\n{\nuint32_t PcgHash(uint32_t input) { return input; }\n}\n',
     'error', "error C2382: 'FRG::PathTracing::PcgHash': redefinition; different exception specifications"),
    # Step 8, Also required: the auto state of By hand 3, with TestEngine.bat's /W3
    ('state_auto_warns',
     '#include <cstdint>\nuint32_t Hash(uint32_t input)\n{\n    const auto state = input * 747796405u + 2891336453;\n'
     '    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;\n    return (word >> 22u) ^ word;\n}\n',
     'warning', "warning C4244: 'initializing': conversion from '__int64' to 'const uint32_t', possible loss of data"),
    # Step 10, By hand 4: the caller's seeds sorted in place
    ('sorted_in_place',
     '#include <algorithm>\n#include <cstdint>\n#include <span>\n'
     'void Count(std::span<const uint32_t> seeds) { std::sort(seeds.begin(), seeds.end()); }\n',
     'error', "error C3892: '_First': assignment to const-qualified variable of type 'const _BidIt'"),
]
