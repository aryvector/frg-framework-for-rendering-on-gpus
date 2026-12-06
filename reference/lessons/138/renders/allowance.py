"""Lesson 138, Step 10: does any test tell a relative allowance of 1e-12 from an absolute one?
FramesToReach and ExpectedNoise as the answer computes them, in Python's float (IEEE double, as C++'s double), once with
'at most target x (1 + 1e-12)' and once with 'at most target + 1e-12', on every input frg/tests/Test138Accumulation.cpp
gives FramesToReach.
    python3 allowance.py > allowance.out"""
import math

def expected_noise(sigma, s, frames):
    return math.inf if frames == 0 or s == 0 else sigma / math.sqrt(float(frames) * float(s))

def frames_to_reach(sigma, s, target, reaches):
    ratio = sigma / target
    est = ratio * ratio / float(s)
    n = 1 if est <= 1.0 else int(math.ceil(est))
    while n > 1 and reaches(expected_noise(sigma, s, n - 1), target):
        n -= 1
    return n

relative = lambda noise, target: noise <= target * (1.0 + 1e-12)
absolute = lambda noise, target: noise <= target + 1e-12
cases = [(0.298, 4, 1.0 / 255.0), (0.298, 4, 0.5), (0.0, 4, 0.01), (0.298, 4, 0.01), (0.9, 4, 0.03), (0.9, 1, 0.03), (1.8, 8, 0.03)]
for sigma, s, target in cases:
    r = frames_to_reach(sigma, s, target, relative); a = frames_to_reach(sigma, s, target, absolute)
    print(f'FramesToReach({sigma}, {s}, {target:.6g}): relative {r}, absolute {a}, {"same" if r == a else "DIFFERENT"}')
