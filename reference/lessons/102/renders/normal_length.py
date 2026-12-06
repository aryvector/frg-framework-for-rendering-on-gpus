#!/usr/bin/env python3
"""Lesson 102, Step 11's first rule: how long is the dome's normal, (2 x 6 x local / 14^2, 1), when it is not
normalized, and what does (N . H) to the 32nd become? Worked out as street.frag does (check_figures.py's stones), at
every pixel's shading point (its fragment area's centre, diagrams.py's street_code), and at the checked pixel.
    python3 normal_length.py > normal_length.out"""
import math, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from diagrams import street_code, LAMP  # noqa: E402
from check_figures import unit, HEIGHT  # noqa: E402


def normal(p):
    """The stone's normal at p before normalize, or None on the ground between the stones."""
    row = math.floor(p[1] / 32)
    q = (p[0] + (row % 2) * 16, p[1])
    cell = (math.floor(q[0] / 32), math.floor(q[1] / 32))
    local = (q[0] - (cell[0] + 0.5) * 32, q[1] - (cell[1] + 0.5) * 32)
    if local[0] ** 2 + local[1] ** 2 >= 14 * 14:
        return None
    return [2 * 6 * local[0] / 196, 2 * 6 * local[1] / 196, 1]


def point(x, y):
    code = street_code(x // 8, y // 8)
    w, h = 1 << ((code >> 2) & 3), 1 << (code & 3)
    return ((math.floor((x + 0.5) / w) + 0.5) * w, (math.floor((y + 0.5) / h) + 0.5) * h)


def at(p):
    n = normal(p)
    l = unit([LAMP[0] - p[0], LAMP[1] - p[1], HEIGHT])
    h = unit([l[0], l[1], l[2] + 1])
    nh = sum(a * b for a, b in zip(n, h))
    return math.sqrt(sum(c * c for c in n)), nh


def main():
    longest = max(math.sqrt(sum(c * c for c in n)) for y in range(512) for x in range(512)
                  if (n := normal(point(x, y))) is not None)
    print(f'the longest normal at any pixel\'s shading point, not normalized: {longest:.2f}')
    print(f'the longest it can be, at the dome\'s rim (local 14 long): {math.sqrt(1 + (12 * 14 / 196) ** 2):.2f}')
    p = point(385, 357)
    length, nh = at(p)
    print(f'pixel (385, 357), shaded at ({p[0]:g}, {p[1]:g}): the normal {length:.2f} long, N . H {nh:.2f}, '
          f'to the 32nd {nh ** 32:.0f}')
    n = unit(normal(p))
    l = unit([LAMP[0] - p[0], LAMP[1] - p[1], HEIGHT])
    h = unit([l[0], l[1], l[2] + 1])
    nh = sum(a * b for a, b in zip(n, h))
    print(f'the same pixel with the normal normalized: N . H {nh:.2f}, to the 32nd {nh ** 32:.2f}')


if __name__ == '__main__':
    main()
