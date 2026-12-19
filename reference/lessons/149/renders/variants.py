# Lesson 149: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 149. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/PathTracing/ReservoirValidation.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 1: "not finite" asked by comparing with a large number
    ('nan_by_comparison', A, '!std::isfinite(r.contributionWeight) || !std::isfinite(r.weightSum)',
     'r.contributionWeight > 1e30f || r.weightSum > 1e30f'),
    # Step 8, By hand 2: firstBad set for every bad reservoir
    ('last_bad', A, 'if (health.bad == 0u) health.firstBad = i;', 'health.firstBad = i;'),
    # Step 8, By hand 3: the light asked about whatever W is
    ('light_without_w', A, 'if (r.contributionWeight > 0.0f && r.sample >= lightCount)', 'if (r.sample >= lightCount)'),
    # Step 8, By hand 4: a count at the cap counted as over it
    ('cap_at', A, 'if (r.count > countCap)', 'if (r.count >= countCap)'),
    # Step 9, By hand 1: the summed squares divided by n
    ('divide_by_n', A, 'std::sqrt(squares / double(renderMeans.size() - 1u))', 'std::sqrt(squares / double(renderMeans.size()))'),
    # Step 9, By hand 2: only a standard error of exactly 0 is no spread
    ('no_tolerance', A, 'if (e.standardError <= tiny)', 'if (e.standardError <= 0.0)'),
    # Step 9, By hand 3: the sign of z decides significance
    ('sign_decides', A, 'e.significant = std::fabs(e.z) > threshold;', 'e.significant = e.z > threshold;'),
    # Step 10, By hand 1: no step back
    ('no_step_back', A, '    while (n > 2u && double(n - 1u) >= needed * (1.0 - 1e-12)) --n;   // 22,500.000000000007 is 22,500\n', ''),
    # Step 10, By hand 2: at least 1
    ('at_least_1', A, 'return std::max(n, 2u);', 'return std::max(n, 1u);'),
    # Step 10, By hand 3: no check for a bias of 0
    ('no_zero_check', A, '    if (bias == 0.0) return UINT32_MAX;\n', ''),
    # Step 10, Also required: at most one render taken off
    ('if_not_while', A, '    while (n > 2u && double(n - 1u)', '    if (n > 2u && double(n - 1u)'),
]

COMPILES = [
    # Step 10, Also required: RendersToDetect defined without the header's noexcept
    ('noexcept_dropped',
     '#include <PathTracing/ReservoirValidation.hpp>\nnamespace FRG::PathTracing\n{\n'
     'uint32_t RendersToDetect(double bias, double perRenderSpread, double threshold)\n'
     '{\n    return 0u;\n}\n}\n',
     'error', "error C2382: 'FRG::PathTracing::RendersToDetect': redefinition; different exception specifications"),
]
