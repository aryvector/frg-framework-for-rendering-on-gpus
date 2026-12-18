# Lesson 129: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 129. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/RayTracing/ShadowRays.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 2: the steps added to the bits whatever the coordinate's sign
    ('sign_ignored', A, 'uint32_t(p[k] < 0.0f ? -of : of)', 'uint32_t(of)'),
    # Step 8, By hand 1: the count of steps rounded, not truncated
    ('rounded', A, 'const int32_t of = int32_t(kOffsetIntScale * n[k]);',
     'const int32_t of = int32_t(std::lround(kOffsetIntScale * n[k]));'),
    # Step 9, By hand 1: the lift tried at the power itself, not just under it
    ('lift_at_power', A, 'OffsetLift(std::nextafter(2.0f * p, 0.0f)) < gap', 'OffsetLift(2.0f * p) < gap'),
    # Step 9, By hand 2: the zero test asked the other way round
    ('nan_slips', A, '    if (!(kOffsetFloatScale < gap)) return 0.0f;', '    if (gap <= kOffsetFloatScale) return 0.0f;'),
    # Step 10, By hand 1: the direction and the distance taken from p
    ('dir_from_p', A, '    const Vec3 d{light[0] - ray.origin[0], light[1] - ray.origin[1], light[2] - ray.origin[2]};',
     '    const Vec3 d = toLight;'),
]

COMPILES = []
