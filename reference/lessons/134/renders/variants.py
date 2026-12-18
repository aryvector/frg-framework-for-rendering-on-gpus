# Lesson 134: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 134. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/PathTracing/PathTracer.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 1: right made the other way round
    ('right_swapped', A, 'Normalize(Cross(camera.forward, camera.up))', 'Normalize(Cross(camera.up, camera.forward))'),
    # Step 8, By hand 4: right never made unit length
    ('right_unnorm', A, 'Normalize(Cross(camera.forward, camera.up))', 'Cross(camera.forward, camera.up)'),
    # Step 8, By hand 2: the tangent of the whole field
    ('tan_whole', A, 'camera.verticalFovDegrees * 3.14159265358979f / 360.0f', 'camera.verticalFovDegrees * 3.14159265358979f / 180.0f'),
    # Step 8, By hand 3: the width over the height in integers
    ('aspect_int', A, ' * t * float(extent.width) / float(extent.height);', ' * t * float(extent.width / extent.height);'),
    # Step 9, By hand 1: the emission added after the albedo
    ('emission_after', A,
     '        radiance = Add(radiance, Multiply(throughput, steps[i].emission));\n        throughput = Multiply(throughput, steps[i].albedo);',
     '        throughput = Multiply(throughput, steps[i].albedo);\n        radiance = Add(radiance, Multiply(throughput, steps[i].emission));'),
    # Step 9, By hand 3: no case for an albedo of 1
    ('no_one_case', A, 'albedo[k] == 1.0f ? emission[k] * steps', 'false ? emission[k] * steps'),
    # Step 9, By hand 4: the count's 1 added in 32 bits
    ('count32', A, 'std::min<size_t>(steps.size(), size_t(maxBounces) + 1u);', 'std::min<size_t>(steps.size(), size_t(maxBounces + 1u));'),
    # Step 10, By hand 1: the rays counted in 32 bits
    ('rays32', A, 'plan.maxRaysPerFrame = uint64_t(extent.width) * extent.height * samplesPerPixel * (uint64_t(maxBounces) + 1u);',
     'plan.maxRaysPerFrame = extent.width * extent.height * samplesPerPixel * (maxBounces + 1u);'),
    # Step 10, By hand 2: the bytes counted in 32 bits
    ('bytes32', A, 'plan.accumulationBytes = uint64_t(extent.width) * extent.height * 16u;', 'plan.accumulationBytes = extent.width * extent.height * 16u;'),
    # Step 10, By hand 3: the bracket's 1 added in 32 bits
    ('bounces32', A, 'samplesPerPixel * (uint64_t(maxBounces) + 1u);', 'samplesPerPixel * uint64_t(maxBounces + 1u);'),
]

COMPILES = [
    # Steps 8 to 10, Also required: a definition without the noexcept its declaration has
    ('noexcept_left_out', 'int Twice(int x) noexcept;\nint Twice(int x) { return 2 * x; }\n', 'error',
     "error C2382: 'Twice': redefinition; different exception specifications"),
]
