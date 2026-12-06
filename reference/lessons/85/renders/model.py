#!/usr/bin/env python3
"""A model of Lesson 85's two scenes on the CPU, written apart from the apps: each README's objects from the seed
(PCG32, as Common/CpuRandom.hpp does it), each camera's matrix, its planes, and the test of a bounding sphere against
them; then the same scene under each wrong test. It prints how many objects each test keeps, and which objects a
wrong test loses or gains.     python3 model.py > model.out

Floats are numpy float32 where the apps' are float; the matrices and the tests are in double, so an object whose sphere
only just touches a plane could come out differently on a GPU. None here does: the nearest is printed."""
import math
import numpy as np

f32 = np.float32
M64 = (1 << 64) - 1


class CpuRandom:
    """Common/CpuRandom.hpp: PCG32."""
    def __init__(self, seed, stream=0xda3e39cb94b95bdb):
        self.state = 0
        self.inc = ((stream << 1) | 1) & M64
        self.next()
        self.state = (self.state + seed) & M64
        self.next()

    def next(self):
        old = self.state
        self.state = (old * 6364136223846793005 + self.inc) & M64
        x = (((old >> 18) ^ old) >> 27) & 0xFFFFFFFF
        r = old >> 59
        return ((x >> r) | (x << ((-r) & 31))) & 0xFFFFFFFF

    def uniform(self): return f32(self.next() >> 8) * f32(1.0 / 16777216.0)
    def range(self, lo, hi): return f32(lo) + (f32(hi) - f32(lo)) * self.uniform()

    def below(self, bound):
        threshold = ((1 << 32) - bound) % bound
        while True:
            r = self.next()
            if r >= threshold: return r % bound


def perspective(fovy, aspect, near, far):
    """Common::Perspective: glm::perspectiveRH_ZO with y turned over."""
    t = math.tan(fovy / 2)
    m = np.zeros((4, 4))
    m[0, 0] = 1 / (aspect * t); m[1, 1] = -1 / t; m[2, 2] = far / (near - far); m[3, 2] = -1
    m[2, 3] = -(far * near) / (far - near)
    return m


def look_at(eye, at, up=(0, 1, 0)):
    eye = np.array(eye, float); at = np.array(at, float)
    f = at - eye; f /= np.linalg.norm(f)
    s = np.cross(f, up); s /= np.linalg.norm(s)
    u = np.cross(s, f)
    m = np.eye(4)
    m[0, :3] = s; m[1, :3] = u; m[2, :3] = -f
    m[0, 3] = -s @ eye; m[1, 3] = -u @ eye; m[2, 3] = f @ eye
    return m


def planes(m, which, scaled=True):
    """The planes of the volume -w <= x <= w, -w <= y <= w, 0 <= z <= w, each from its inequality: l(eft), r(ight),
    t(op), b(ottom), z (0 <= z), w (z <= w)."""
    rows = {'l': m[3] + m[0], 'r': m[3] - m[0], 't': m[3] + m[1], 'b': m[3] - m[1], 'z': m[2], 'w': m[3] - m[2]}
    return [rows[k] / (np.linalg.norm(rows[k][:3]) if scaled else 1.0) for k in which]


def kept(spheres, pl, radius=1.0):
    return [i for i, (c, r) in enumerate(spheres) if all(p[:3] @ np.array(c) + p[3] >= -r * radius for p in pl)]


def nearest(spheres, pl):
    """The sphere whose verdict is closest to the other one: how far its nearest plane is from deciding otherwise."""
    return min(((abs(min(p[:3] @ np.array(c) + p[3] + r for p in pl)), i) for i, (c, r) in enumerate(spheres)))


def numbers(xs): return ' '.join(str(x) for x in xs) if xs else 'none'


def belt(seed=85):
    """Apps/85a/README.md, MakeBelt: the centre and the radius of rocks 0 to 511."""
    rocks = [((4.79, 3.076, 21.048), 0.14), ((4.623, 3.279, 20.43), 0.22), ((-46.002, 13.64, -12.518), 0.6)]
    rnd = CpuRandom(seed)
    while len(rocks) < 512:
        angle = rnd.range(0.0, 2.0 * 3.14159265358979323846)
        ring = rnd.range(13.0, 21.0); y = rnd.range(-0.7, 0.7); radius = rnd.range(0.12, 0.5)
        rnd.below(3); rnd.below(4)   # its shape and its tint
        rocks.append(((float(ring * f32(math.cos(angle))), float(y), float(ring * f32(math.sin(angle)))), float(radius)))
    return rocks


def forest(seed=85):
    """Apps/85b/README.md, MakeForest: the bounding sphere of trees 0 to 511 (its middle, 0.6 of its height)."""
    trees = []
    rnd = CpuRandom(seed)
    while len(trees) < 512:
        x = rnd.range(-150.0, 150.0); z = rnd.range(-150.0, 150.0); h = rnd.range(7.0, 15.0)
        rnd.range(0.6, 1.1); rnd.below(3)   # its spread and its species
        dz = z - f32(70.0)
        if x * x + dz * dz < f32(144.0): continue
        trees.append(((float(x), float(h) / 2, float(z)), 0.6 * float(h)))
    return trees


def report(name, things, spheres, m, right, wrong):
    pl = planes(m, right)
    k = kept(spheres, pl)
    print(f'{name}: the sphere against the planes keeps {len(k)} of {len(spheres)} {things}')
    gap, who = nearest(spheres, pl)
    print(f'    the closest verdict: {things[:-1]} {who}, {gap:.4f} from the other one')
    for words, which, radius, scaled in wrong:
        other = kept(spheres, planes(m, which, scaled), radius)
        lost, gained = sorted(set(k) - set(other)), sorted(set(other) - set(k))
        print(f'    {words}: {len(other)}; lost: {numbers(lost)}; gained: {numbers(gained) if len(gained) <= 16 else len(gained)}')
    return k


# App A: the belt. Five planes: with depth clamp on, nothing is clipped at the near plane (0 <= z), so it is not tested.
a = perspective(math.radians(50), 512 / 480, 2.0, 48.0) @ look_at((6, 3, 22), (-9, -1.5, 2))
report('App A', 'rocks', belt(), a, 'lrtbw', [
    ('the centre alone (radius 0)', 'lrtbw', 0.0, True),
    ('twice the radius', 'lrtbw', 2.0, True),
    ('the planes not scaled', 'lrtbw', 1.0, False),
    ('the near plane tested too', 'lrtbwz', 1.0, True),
    ('the far plane not tested', 'lrtb', 1.0, True),
    ('no test', '', 1.0, True),
])
# App B: the forest. Depth reversed: Common::Perspective given the far plane where the near one goes, and the other
# way round. The volume's six inequalities are the same; 0 <= z is the far plane now, and z <= w the near one.
b = perspective(math.radians(50), 1.0, 500.0, 0.1) @ look_at((0, 14, 70), (0, 9, 10))
for d in (0.1, 500.0):
    clip = b @ np.array([0, 14, 70, 1.0]) + b @ np.array([0, -5 / math.hypot(5, 60) * d, -60 / math.hypot(5, 60) * d, 0.0])
    print(f'App B: the depth of a point {d} in front of the camera: {abs(clip[2] / clip[3]):.6f}')
report('App B', 'trees', forest(), b, 'lrtbzw', [
    ('the centre alone (radius 0)', 'lrtbzw', 0.0, True),
    ('no test', '', 1.0, True),
])
