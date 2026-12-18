# Lesson 133: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 133. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/RayTracing/TraceBudget.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 1: "no line" decided by the spread of the ray counts, not by comparing them
    ('spread', A,
     '    bool twoCounts = false;\n    for (const CostSample& s : samples) twoCounts = twoCounts || s.rays != samples.front().rays;\n'
     '    if (!twoCounts) return std::nullopt;',
     '    const bool twoCounts = [&] { double m = 0.0, v = 0.0; for (const CostSample& s : samples) m += s.rays / 1e6; '
     'm /= double(samples.size());\n        for (const CostSample& s : samples) v += (s.rays / 1e6 - m) * (s.rays / 1e6 - m); '
     'return v > 0.0; }();\n    if (!twoCounts) return std::nullopt;'),
    # Step 8, By hand 3: the prediction not kept from going below 0
    ('negative_allowed', A, '    return ms > 0.0 ? ms : 0.0;', '    return ms;'),
    # Step 9, By hand 1: the product taken in 32 bits
    ('product32', A, '    return w * h * option.raysPerPixel;', '    return uint32_t(w) * uint32_t(h) * option.raysPerPixel;'),
    # Step 9, By hand 2: the fixed cost paid by an option that traces nothing
    ('fixed_when_off', A, '    return (rays > 0u ? PredictMs(cost, double(rays)) : 0.0) + option.extraMs;',
     '    return PredictMs(cost, double(rays)) + option.extraMs;'),
    # Step 10, By hand 1: each effect in turn takes its option of the most quality a millisecond that still fits
    ('best_ratio_first', A, '    std::vector<uint32_t> at(effects.size(), 0u), best;\n',
     '    {\n        std::vector<uint32_t> greedy;\n        double left = budgetMs;\n'
     '        for (const std::vector<EffectOption>& e : effects)\n        {\n            uint32_t pick = 0u;\n'
     '            double ratio = -1.0;\n            for (uint32_t i = 0u; i < e.size(); ++i)\n            {\n'
     '                const double m = OptionMs(e[i], cost, width, height), r = m > 0.0 ? e[i].quality / m : 0.0;\n'
     '                if (m <= left + 1e-9 && r > ratio) { ratio = r; pick = i; }\n            }\n'
     '            greedy.push_back(pick);\n            left -= OptionMs(e[pick], cost, width, height);\n        }\n'
     '        if (left < -1e-9) return std::nullopt;\n        return greedy;\n    }\n'
     '    std::vector<uint32_t> at(effects.size(), 0u), best;\n'),
    # Step 10, By hand 2: of equal combinations, the later list kept
    ('last_of_equals', A, '(sameQuality && sameMs && at < best)', '(sameQuality && sameMs && at > best)'),
    # Step 10's table: the best list returned even when nothing fitted
    ('none_fits_empty', A, '    if (!found) return std::nullopt;\n', ''),
]

COMPILES = []
