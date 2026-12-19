# Lesson 151: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 151. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/PathTracing/Denoiser.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand: the gaps one more each pass
    ('gaps_plus_one', A, 'return 1u << iteration;', 'return iteration + 1u;'),
    # Step 8, By hand: outside the footprint, the edge's weight (the offsets clamped to -2 to 2)
    ('edge_weight_outside', A,
     '    if (dx < -2 || dx > 2 || dy < -2 || dy > 2) return 0.0f;         // outside the 5 x 5 footprint\n'
     '    return kB3Spline[size_t(dx + 2)] * kB3Spline[size_t(dy + 2)];',
     '    return kB3Spline[size_t(std::clamp(dx, -2, 2) + 2)] * kB3Spline[size_t(std::clamp(dy, -2, 2) + 2)];'),
    # Step 9, By hand: the depths' difference signed
    ('diff_signed', A, 'std::exp(-std::fabs(depthP - depthQ) /', 'std::exp(-(depthP - depthQ) /'),
    # Step 9, By hand: no floor
    ('no_floor', A, 'std::max(std::fabs(depthGradient) * pixelDistance, 1e-4f)', '(std::fabs(depthGradient) * pixelDistance)'),
    # Step 9, By hand: the gradient signed
    ('gradient_signed', A, 'std::max(std::fabs(depthGradient) * pixelDistance, 1e-4f)', 'std::max(depthGradient * pixelDistance, 1e-4f)'),
    # Step 9, By hand: sigma left out
    ('sigma_left_out', A, '/ (sigmaDepth * expected)', '/ expected'),
    # Step 9, By hand: the normal weight an absolute value
    ('normal_abs', A, 'std::pow(std::max(0.0f, facing), sigmaNormal)', 'std::pow(std::fabs(facing), sigmaNormal)'),
    # Step 9, By hand: no power
    ('normal_no_power', A, 'std::pow(std::max(0.0f, facing), sigmaNormal)', 'std::max(0.0f, facing)'),
    # Step 10, By hand: taps clamped to the edge, not skipped
    ('clamped', A,
     '                    if (qx < 0 || qy < 0 || qx >= int(width) || qy >= int(height)) continue;   // outside: skipped\n'
     '                    const size_t q = size_t(qy) * width + size_t(qx);',
     '                    const size_t q = size_t(std::clamp(qy, 0, int(height) - 1)) * width + size_t(std::clamp(qx, 0, int(width) - 1));'),
    # Step 10, By hand: the outside test one too far
    ('off_by_one', A, 'qx >= int(width) || qy >= int(height)) continue;', 'qx > int(width) || qy > int(height)) continue;'),
    # Step 10, By hand: the sum not divided by the weights
    ('not_divided', A, 'out[p] = sum / weights;', 'out[p] = sum;'),
    # Step 10, By hand: the guides ignored
    ('guides_ignored', A, 'if (guides)\n', 'if (false)\n'),
    # Step 10, By hand: the depth weight comparing a pixel with itself (Step 5's mistake)
    ('self_compared', A, 'DepthWeight(guides->depth[p], guides->depth[q],', 'DepthWeight(guides->depth[p], guides->depth[p],'),
    # Step 11, By hand: all 8 gaps filled
    ('all_gaps', A, 'for (uint32_t i = 0; i < plan.iterations; ++i)', 'for (uint32_t i = 0; i < 8u; ++i)'),
    # Step 11, By hand: the pixels counted in 32 bits
    ('pixels32', A, 'const uint64_t pixels = uint64_t(extent.width) * extent.height;', 'const uint64_t pixels = extent.width * extent.height;'),
]

COMPILES = [
    # Step 8, Also required: ATrousWeight defined without the header's noexcept
    ('weight_no_noexcept',
     '#include <PathTracing/Denoiser.hpp>\nnamespace FRG::PathTracing\n{\nfloat ATrousWeight(int dx, int dy) { return float(dx + dy); }\n}\n',
     'error', "error C2382: 'FRG::PathTracing::ATrousWeight': redefinition; different exception specifications"),
    # Step 9, Also required: std::max given a float and a double
    ('max_float_double',
     '#include <algorithm>\n#include <cmath>\nfloat Expected(float gradient, float distance) { return std::max(std::fabs(gradient) * distance, 1e-4); }\n',
     'error', "error C2672: 'std::max': no matching overloaded function found"),
    # Step 10, Also required: a write into the span of const float
    ('write_into_in',
     '#include <span>\nvoid Pass(std::span<const float> in, std::span<float> out) { in[0] = out[0]; }\n',
     'error', "error C3892: 'in': assignment to const-qualified variable of type 'std::span<const float,18446744073709551615>'"),
]
